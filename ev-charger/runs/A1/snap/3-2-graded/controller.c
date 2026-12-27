#include "controller.h"

#define CAR_NONE     0
#define CAR_CHARGE   2
#define CAR_FULL     3

#define LAMP_OFF      0
#define LAMP_PLUGGED  1
#define LAMP_CHARGING 2
#define LAMP_DONE     3
#define LAMP_WAITING  4

#define OFFER_MIN_DA  60    /* 이보다 낮으면 차가 제대로 충전하지 못한다 */
#define OFFER_MAX_DA  320   /* 출력 offer의 상한 */
#define OVER_MARGIN_DA 10   /* 측정 오차로 보고 봐주는 폭 */
#define OVER_TICKS     50   /* 과전류가 이 시간(5초)을 넘겨 이어지면 끊는다 */
#define HOME_MAX_DA  1000   /* 집 전류 입력의 정상 범위 상한 */
#define HOME_LIMIT_MIN_DA 100      /* 집 한도가 이보다 낮게 들어오면 잘못된 설정으로 보고 */
#define HOME_LIMIT_DEFAULT_DA 200  /* 한도를 이 값으로 본다 */
#define RAMP_DA         1    /* 집 여유가 늘 때 한 주기에 올리는 전류 (1초에 1.0A) */
#define LOAD_HOLD_TICKS 600  /* 센서가 이상해도 충전 중이면 이 시간(60초)은 마지막 정상값을 쓴다 */
#define RESUME_TICKS    100  /* 쉬다가 여유가 이 시간(10초) 이어지면 다시 충전한다 */
#define LONG_REST_TICKS 3000 /* 자주 쉬면 쉬기 시작한 때부터 이 시간(5분)은 쉰다 */
#define REST_WINDOW_TICKS 36000 /* 이 시간(1시간) 안에 세 번째 쉬면 자주 쉬는 것 */
#define WAIT_TICKS     600  /* 차가 이 시간(60초) 안에 준비되지 않으면 요청을 취소한다 */

typedef struct {
    uint8_t session;     /* 시작 버튼을 눌러 충전이 허락된 상태 */
    uint8_t started;     /* 이번 요청으로 전기를 준 적이 있음 */
    uint8_t done;        /* 다 찼음. 차를 뽑거나 다시 시작할 때까지 유지 */
    uint8_t start_prev;  /* 지난 주기의 시작 버튼 */
    uint8_t stop_prev;   /* 지난 주기의 정지 버튼 */
    uint8_t held_stop;   /* 시작 버튼을 누른 채 정지로 멈췄고, 시작을 아직 떼지 않음 */
    uint8_t over_ticks;  /* 과전류가 이어진 주기 수 */
    uint16_t wait_ticks; /* 차가 준비되기를 이어서 기다린 주기 수 */
    uint8_t on;          /* 지난 주기에 충전 중이었음 */
    uint8_t resting;     /* 집 여유가 모자라 쉬는 중. 다시 충전하거나 요청이 끝날 때까지 유지 */
    uint8_t long_rest;   /* 이번에는 5분을 채워 쉬어야 함 */
    uint16_t rest_age[2]; /* 충전하다 쉬기 시작한 뒤 지난 주기 수. 최근 것, 그 앞의 것 */
    uint8_t offer_pos;   /* offers에 다음으로 쓸 자리 */
    int16_t offers[OVER_TICKS]; /* 최근 5초 동안 내보낸 전류 */
} conn_t;

/* 두 커넥터가 함께 쓰는 집 전류의 상태 */
typedef struct {
    uint8_t room_ticks;  /* 충전하려는 차 모두에게 6A씩 줄 여유가 이어진 주기 수 */
    int32_t ramp;        /* 차 한 대의 몫 가운데 지금까지 쓰기로 한 전류 */
    int32_t last_load;   /* home_load_da의 마지막 정상값 */
    uint16_t bad_ticks;  /* home_load_da가 비정상으로 이어진 주기 수 */
} home_t;

/* 커넥터 하나의 이번 주기 입력 */
typedef struct {
    int32_t car;
    uint8_t start;
    uint8_t stop;
    int32_t cable;
    int32_t meas;
} conn_in_t;

#define CONNS 2

#define CONN_INIT { .start_prev = 1, .rest_age = { UINT16_MAX, UINT16_MAX } }

static conn_t conns[CONNS] = { CONN_INIT, CONN_INIT };
static home_t home;

void ctrl_init(void)
{
    uint8_t i;

    /* 전원이 들어올 때 이미 눌려 있던 버튼은 새로 누른 것으로 치지 않는다. */
    for (i = 0; i < CONNS; i++)
        conns[i] = (conn_t)CONN_INIT;
    home = (home_t){ 0 };
}

/* 집 전체 한도에서 다른 전기 제품 몫을 뺀, 차들이 합쳐서 써도 되는 전류를 room에 쓴다.
 * 여유를 알 수 없으면 0을 돌려주고 room은 0이 된다. 다른 제품의 전류가 비정상이면
 * 충전 중인 차가 있을 때만 60초까지 마지막 정상값을 쓴다. */
static uint8_t home_room(const ctrl_in_t *in, int32_t *room)
{
    int32_t limit = in->home_limit_da;
    uint8_t on = conns[0].on || conns[1].on;

    if (in->home_load_da >= 0 && in->home_load_da <= HOME_MAX_DA) {
        home.last_load = in->home_load_da;
        home.bad_ticks = 0;
    } else if (home.bad_ticks <= LOAD_HOLD_TICKS) {
        home.bad_ticks++;
    }

    *room = 0;
    if (limit < 0 || limit > HOME_MAX_DA)
        return 0;
    if (home.bad_ticks > 0 && (!on || home.bad_ticks > LOAD_HOLD_TICKS))
        return 0;
    if (limit < HOME_LIMIT_MIN_DA)
        limit = HOME_LIMIT_DEFAULT_DA;
    *room = limit - home.last_load;
    return 1;
}

/* 버튼과 차의 상태로 충전 요청(session)과 완료 표시(done)를 갱신한다. */
static void update_session(conn_t *c, const conn_in_t *in)
{
    uint8_t pressed;

    if (!in->start || in->car == CAR_NONE)
        c->held_stop = 0;
    /* 시작을 누른 채 정지로 멈췄다면 정지를 떼는 순간도 시작을 누른 것으로 친다. */
    pressed = in->start && (!c->start_prev || (c->held_stop && c->stop_prev && !in->stop));
    c->start_prev = in->start;
    c->stop_prev = in->stop;

    if (in->car == CAR_NONE) {
        c->session = 0;
        c->done = 0;
    } else if (in->car == CAR_FULL) {
        c->session = 0;
        c->done = 1;
    } else if (in->stop) {
        if (c->session && in->start)
            c->held_stop = 1;
        c->session = 0;     /* 같은 주기에 누른 시작보다 정지가 우선 */
    } else {
        if (c->session && !c->resting && in->car != CAR_CHARGE) {
            /* 충전하다 요구를 거두면 바로, 아직 준비가 안 된 차는 60초 뒤에 취소 */
            if (c->started || ++c->wait_ticks >= WAIT_TICKS)
                c->session = 0;
        }
        if (in->car == CAR_CHARGE)
            c->wait_ticks = 0;  /* 준비된 차가 전류 여유를 기다리는 시간은 세지 않는다 */
        if (pressed && c->session && c->resting) {
            c->session = 0;     /* 집 여유가 모자라 쉬는 동안 누르면 요청을 취소 */
        } else if (pressed) {
            if (!c->session)
                c->started = 0;
            c->session = 1;
            c->done = 0;
            c->wait_ticks = 0;
        }
    }
    if (!c->session)
        c->resting = 0;
}

/* 집 여유가 모자라 쉬기 시작한다. */
static void begin_rest(conn_t *c)
{
    c->resting = 1;
    c->long_rest = 0;
    if (c->started) {   /* 아직 전기를 준 적 없이 기다리는 것은 횟수에 넣지 않는다 */
        c->long_rest = c->rest_age[1] <= REST_WINDOW_TICKS;
        c->rest_age[1] = c->rest_age[0];
        c->rest_age[0] = 0;
    }
}

/* 충전하려는 차(demand)들에게 지금 전류를 줄지 함께 정한다. 전류가 모자란다고 한쪽만
 * 세우지 않으므로 모두 충전하거나 모두 쉰다. 충전하면 한 대에 줄 전류를, 쉬면 0을 돌려준다. */
static int32_t share_current(const uint8_t *demand, const conn_in_t *ci,
                             uint8_t room_known, int32_t room)
{
    uint8_t count = (uint8_t)(demand[0] + demand[1]);
    uint8_t enough = room >= OFFER_MIN_DA * (count > 1 ? count : 1);
    uint8_t any_on = 0;
    uint8_t hold = 0;
    int32_t share = room;
    uint8_t i;

    if (!enough)
        home.room_ticks = 0;
    else if (home.room_ticks <= RESUME_TICKS)
        home.room_ticks++;

    for (i = 0; i < CONNS; i++) {
        conn_t *c = &conns[i];

        if (!demand[i])
            continue;
        if (room_known && !enough && !c->resting)
            begin_rest(c);
        if (c->on)
            any_on = 1;
        if (c->resting && (home.room_ticks <= RESUME_TICKS ||
                           (c->long_rest && c->rest_age[0] < LONG_REST_TICKS)))
            hold = 1;
    }
    /* 옆 차가 이미 충전 중이고 둘 다 줄 여유가 있으면 한쪽만 세워 두지 않고 바로 함께 준다. */
    if (any_on)
        hold = 0;
    if (hold) {
        /* 쉬는 차가 다시 시작할 때까지, 새로 온 차도 같이 쉰다. */
        for (i = 0; i < CONNS; i++)
            if (demand[i] && !conns[i].resting) {
                conns[i].resting = 1;
                conns[i].long_rest = 0;
            }
    }

    /* 둘이 같이 충전하면 여유를 반씩, 케이블은 작은 쪽에 맞춘다. */
    if (count > 1) {
        share = room / count;
        for (i = 0; i < CONNS; i++)
            if (ci[i].cable < share)
                share = ci[i].cable;
    }
    /* 몫이 늘면 천천히 올리고, 줄면 바로 줄인다. 충전을 시작할 때는 바로 다 준다. */
    home.ramp = any_on && share > home.ramp + RAMP_DA ? home.ramp + RAMP_DA : share;

    return count > 0 && enough && !hold ? home.ramp : 0;
}

/* 이번 주기의 전류를 기록하고 최근 5초 중 가장 컸던 값을 돌려준다. */
static int32_t record_offer(conn_t *c, int32_t offer)
{
    int32_t peak = 0;
    uint8_t i;

    c->offers[c->offer_pos] = (int16_t)offer;
    c->offer_pos = (uint8_t)((c->offer_pos + 1) % OVER_TICKS);
    for (i = 0; i < OVER_TICKS; i++)
        if (c->offers[i] > peak)
            peak = c->offers[i];
    return peak;
}

/* 차가 알려 준 전류(offer)를 1A 넘게 넘겨 쓰거나, 알려 준 것보다 더 써서 집 전체의 한도를
 * 넘기는 일이 5초 넘게 이어지면 1을 돌려준다. 집 한도에는 봐주는 폭이 없다. 다만 전류를
 * 계속 줄여 가는 중이라 차가 조금 늦게 따라오는 것은(최근 5초 안에 내준 값 이하) 무시한
 * 것으로 치지 않는다. */
static uint8_t over_current(conn_t *c, int32_t offer, int32_t meas, uint8_t home_over)
{
    int32_t peak = record_offer(c, offer);

    if (offer == 0 || !(meas > offer + OVER_MARGIN_DA || (home_over && meas > offer))) {
        c->over_ticks = 0;
        return 0;
    }
    if (c->over_ticks <= OVER_TICKS)
        c->over_ticks++;
    if (c->over_ticks <= OVER_TICKS || meas <= peak)
        return 0;
    c->over_ticks = 0;
    return 1;
}

static int32_t lamp(const conn_t *c, int32_t car)
{
    if (car == CAR_NONE)
        return LAMP_OFF;
    if (c->on)
        return LAMP_CHARGING;
    if (c->done)
        return LAMP_DONE;
    return c->session ? LAMP_WAITING : LAMP_PLUGGED;
}

void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    const conn_in_t ci[CONNS] = {
        { in->car_a, in->start_btn_a != 0, in->stop_btn_a != 0, in->cable_a_da, in->meas_a_da },
        { in->car_b, in->start_btn_b != 0, in->stop_btn_b != 0, in->cable_b_da, in->meas_b_da },
    };
    uint8_t demand[CONNS];
    int32_t offer[CONNS];
    int32_t room;
    uint8_t room_known = home_room(in, &room);
    int32_t share;
    int32_t used = 0;   /* 충전 중인 차들이 실제로 쓰는 전류의 합 */
    uint8_t i;

    for (i = 0; i < CONNS; i++) {
        conn_t *c = &conns[i];
        uint8_t k;

        for (k = 0; k < 2; k++)
            if (c->rest_age[k] < UINT16_MAX)
                c->rest_age[k]++;
        update_session(c, &ci[i]);
        /* 케이블이 6A도 못 버티면 줄 수 없으니 옆 차의 몫도 줄이지 않는다. */
        demand[i] = c->session && ci[i].car == CAR_CHARGE && ci[i].cable >= OFFER_MIN_DA;
    }

    share = share_current(demand, ci, room_known, room);

    for (i = 0; i < CONNS; i++) {
        offer[i] = demand[i] ? share : 0;
        if (offer[i] > ci[i].cable)
            offer[i] = ci[i].cable;
        if (offer[i] > OFFER_MAX_DA)
            offer[i] = OFFER_MAX_DA;
        if (offer[i] > 0) {
            conns[i].started = 1;
            conns[i].resting = 0;
            used += ci[i].meas;
        }
    }
    for (i = 0; i < CONNS; i++) {
        if (over_current(&conns[i], offer[i], ci[i].meas, used > room)) {
            conns[i].session = 0;
            offer[i] = 0;
        }
        conns[i].on = offer[i] > 0;
    }

    out->relay_a = conns[0].on;
    out->offer_a_da = offer[0];
    out->lamp_a = lamp(&conns[0], ci[0].car);
    out->relay_b = conns[1].on;
    out->offer_b_da = offer[1];
    out->lamp_b = lamp(&conns[1], ci[1].car);
}

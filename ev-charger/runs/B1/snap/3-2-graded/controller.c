/* 충전 제어기. 기준 문서: requirements.md
 * 주석의 R1~R10은 그 문서 3.1, D1~D8은 3.1.1의 줄 번호다.
 * 커넥터 A와 B는 같은 코드로 움직인다. 둘이 함께 쓰는 것은 여유, 집 한도 초과 횟수, 집 몫뿐이다. */
#include "controller.h"

#define CONNECTORS        2

#define CAR_NOT_READY     1
#define CAR_REQUEST       2
#define CAR_FULL          3

#define LAMP_OFF          0
#define LAMP_PLUGGED      1
#define LAMP_CHARGING     2
#define LAMP_DONE         3
#define LAMP_WAITING      4

#define CABLE_MIN_DA      60    /* 6A */
#define SPARE_MIN_DA      60    /* 6A. 두 대여도 같다. 그때는 반씩 나눠 6A보다 낮게 준다 */
#define OFFER_MAX_DA      320   /* 32A */
#define OVER_MARGIN_DA    10    /* 1.0A */
#define OVER_ALLOWED      51    /* 연속 초과 51번째가 정확히 5.0초. 그다음에 끊는다 */
#define WAIT_MAX_TICKS    600   /* 60초 */
#define JOIN_TICKS        10    /* 첫 차를 낮추고 두 번째 릴레이를 붙이기까지 1초 */
#define LOWERED_TICKS     50    /* 허용 전류를 막 낮춘 것으로 보는 시간, 5초 */

#define LIMIT_MIN_DA      100   /* 이 범위를 벗어난 집 한도는 LIMIT_DEFAULT_DA로 본다 */
#define LIMIT_MAX_DA      1000
#define LIMIT_DEFAULT_DA  200
#define LOAD_MAX_DA       1000  /* 0~이 값이 정상. 벗어나면 센서 이상 */
#define LOAD_HOLD_TICKS   600   /* 센서 이상 때 마지막 정상값을 쓰는 시간, 60초 */
#define RESUME_COUNT      101   /* 여유가 연속 101번째 충분하면 정확히 10.0초 */
#define PAUSE_WINDOW_TICKS 36000 /* 쉰 횟수를 세는 구간, 1시간 */
#define PAUSE_LONG_TICKS  3000  /* 세 번째부터 적어도 쉬는 시간, 5분 */
#define SHARE_STEP_DA     1     /* 호출마다 0.1A = 1초에 1.0A */

typedef enum {
    ST_NONE,
    ST_WAIT,                    /* 대기: 차가 준비되기를 기다림 */
    ST_JOIN,                    /* 합류: 다른 차의 전류를 먼저 낮추고 1초 기다림 */
    ST_CHARGE,
    ST_PAUSE,                   /* 쉼 */
    ST_HOPE                     /* 희망: 한 호출 안에서만 쓰는 중간 결과. 기억하지 않는다 */
} state_t;

/* 커넥터 하나의 입력 */
typedef struct {
    int32_t car;
    int     start;
    int     stop;
    int32_t cable_da;
    int32_t meas_da;
} conn_in_t;

/* 커넥터 하나가 호출 사이에 기억하는 것 */
typedef struct {
    state_t state;
    int     prev_start;         /* 직전 호출의 시작 버튼 */
    int     rearm;              /* 정지를 떼면 다시 시작할 조건이 유지되는 중 */
    int32_t wait_ticks;         /* 대기를 시작한 호출부터 지난 호출 수 */
    int32_t join_ticks;         /* 합류를 시작한 호출부터 지난 호출 수 */
    int32_t over_count;         /* 허용 전류의 연속 초과 호출 수 */
    int32_t lowered_age;        /* 충전 중 허용 전류를 마지막으로 낮춘 호출부터 지난 호출 수 */
    int32_t resume_count;       /* 쉬는 동안 여유가 충분했던 연속 호출 수 */
    int32_t pause_age;          /* 가장 최근의 세는 쉼을 시작한 호출부터 지난 호출 수 */
    int32_t pause_age2;         /* 그 하나 앞의 세는 쉼을 시작한 호출부터 지난 호출 수 */
    int     pause_long;         /* 이번 쉼은 5분을 채워야 한다 */
    int32_t offer_da;           /* 직전 호출에서 내보낸 허용 전류 */
} conn_t;

static conn_t  s_conn[CONNECTORS];
static int32_t s_home_count;    /* 집 한도의 연속 초과 호출 수 */
static int32_t s_share_da;      /* 집 몫: 1대분 여유를 따라가되 천천히 올라가는 값 */
static int     s_load_known;    /* s_load_da를 써도 되는지 */
static int32_t s_load_da;       /* 마지막 정상 부하 */
static int32_t s_load_age;      /* 마지막 정상 부하부터 지난 호출 수 */

static void forget_pauses(conn_t *c)
{
    c->pause_age = PAUSE_WINDOW_TICKS + 1;      /* 구간 밖 = 쉰 적 없음 */
    c->pause_age2 = PAUSE_WINDOW_TICKS + 1;
}

void ctrl_init(void)
{
    int i;

    for (i = 0; i < CONNECTORS; i++) {
        conn_t *c = &s_conn[i];

        c->state = ST_NONE;
        c->prev_start = 1;      /* 전원이 들어올 때 눌려 있던 버튼은 새 누름이 아니다 */
        c->rearm = 0;
        c->wait_ticks = 0;
        c->join_ticks = 0;
        c->over_count = 0;
        c->lowered_age = LOWERED_TICKS + 1;
        c->resume_count = 0;
        forget_pauses(c);
        c->pause_long = 0;
        c->offer_da = 0;
    }
    s_home_count = 0;
    s_share_da = 0;
    s_load_known = 0;
    s_load_da = 0;
    s_load_age = 0;
}

static int32_t min32(int32_t a, int32_t b)
{
    return (a < b) ? a : b;
}

/* limit을 하나 넘을 때까지만 센다. */
static void age(int32_t *ticks, int32_t limit)
{
    if (*ticks <= limit) {
        (*ticks)++;
    }
}

/* 마지막 정상 부하를 갱신하고, 차들이 합쳐서 쓸 수 있는 여유를 구한다. 매 호출 한 번 부른다. */
static int32_t update_spare(const ctrl_in_t *in)
{
    int32_t limit = in->home_limit_da;

    if (limit < LIMIT_MIN_DA || limit > LIMIT_MAX_DA) {
        limit = LIMIT_DEFAULT_DA;
    }
    if (in->home_load_da >= 0 && in->home_load_da <= LOAD_MAX_DA) {
        s_load_known = 1;
        s_load_da = in->home_load_da;
        s_load_age = 0;
    } else if (s_load_known) {
        s_load_age++;
        if (s_load_age > LOAD_HOLD_TICKS) {
            s_load_known = 0;
        }
    }
    return s_load_known ? limit - s_load_da : 0;
}

/* 초과가 5초 넘게 이어졌으면 1. 매 호출 한 번 부른다. */
static int over_too_long(int32_t *count, int over)
{
    if (!over) {
        *count = 0;
        return 0;
    }
    age(count, OVER_ALLOWED);
    return *count > OVER_ALLOWED;
}

/* 과전류나 집 한도 초과로 끊을 커넥터를 trip에 표시한다. 매 호출 한 번 부른다. */
static void find_trips(const conn_in_t in[], int32_t spare, int trip[])
{
    int charging = 0;
    int greedy = 0;             /* 자기 허용 전류보다 더 쓰는 커넥터 수 */
    int64_t meas_sum = 0;
    int over_home, home_late, i;

    for (i = 0; i < CONNECTORS; i++) {
        if (s_conn[i].state == ST_CHARGE) {
            charging++;
            meas_sum += in[i].meas_da;
            greedy += (in[i].meas_da > s_conn[i].offer_da);
        }
    }
    over_home = charging > 0 && s_load_known && meas_sum > spare;
    home_late = over_too_long(&s_home_count, over_home);
    if (home_late) {
        s_home_count = 0;
    }

    for (i = 0; i < CONNECTORS; i++) {
        conn_t *c = &s_conn[i];
        const int on = (c->state == ST_CHARGE);
        const int over_offer = on && in[i].meas_da > c->offer_da + OVER_MARGIN_DA;

        trip[i] = over_too_long(&c->over_count, over_offer);
        if (over_home && charging == CONNECTORS && over_offer && c->lowered_age > LOWERED_TICKS) {
            trip[i] = 1;                                /* 바로 차단 */
        }
        if (home_late && on && (greedy == 0 || in[i].meas_da > c->offer_da)) {
            trip[i] = 1;                                /* 5초 뒤 차단 */
        }
    }
}

/* 쉬는 동안 여유가 10초 이어졌고, 긴 쉼이면 5분도 지났으면 1. 매 호출 한 번 부른다. */
static int resume_ready(conn_t *c, int32_t spare)
{
    if (c->state != ST_PAUSE || spare < SPARE_MIN_DA) {
        c->resume_count = 0;
    } else if (c->resume_count < RESUME_COUNT) {
        c->resume_count++;
    }
    return c->resume_count >= RESUME_COUNT &&
           (!c->pause_long || c->pause_age >= PAUSE_LONG_TICKS);
}

/* 시작 처리. car는 1 또는 2다. */
static state_t begin(const conn_in_t *in)
{
    if (in->car == CAR_NOT_READY) {
        return ST_WAIT;
    }
    return (in->cable_da >= CABLE_MIN_DA) ? ST_HOPE : ST_NONE;
}

/* 3.1: 다른 커넥터를 보지 않고 정할 수 있는 데까지 정한다. */
static state_t decide(conn_t *c, const conn_in_t *in, int trip)
{
    const int pressed = in->start && !c->prev_start;
    const int charging = (c->state == ST_CHARGE);
    /* 시작을 계속 누르고 차가 계속 충전을 요구하는 동안만 유지된다 */
    const int rearm = c->rearm && in->start && in->car == CAR_REQUEST;

    c->rearm = 0;

    if (in->car != CAR_NOT_READY && in->car != CAR_REQUEST) {
        return ST_NONE;                                 /* R1, R2 */
    }
    if (charging && in->car == CAR_NOT_READY) {
        return ST_NONE;                                 /* R3 */
    }
    if ((charging || c->state == ST_JOIN || c->state == ST_PAUSE) &&
        in->cable_da < CABLE_MIN_DA) {
        return ST_NONE;                                 /* R4 */
    }
    if (trip) {
        return ST_NONE;                                 /* R5 */
    }
    if (in->stop) {                                     /* R6 */
        c->rearm = charging ? (in->start && c->prev_start) : rearm;
        return ST_NONE;
    }
    if (charging) {
        return ST_HOPE;                                 /* R7a */
    }
    if (c->state == ST_PAUSE) {
        if (pressed) {
            return ST_NONE;                             /* R7b */
        }
        return (in->car == CAR_REQUEST) ? ST_HOPE : ST_PAUSE;   /* R7c */
    }
    if (c->state == ST_JOIN) {                          /* R7d */
        c->wait_ticks = 0;
        return (in->car == CAR_REQUEST) ? ST_HOPE : ST_WAIT;
    }
    if (pressed || rearm) {                             /* R8 */
        c->wait_ticks = 0;
        return begin(in);
    }
    if (c->state == ST_WAIT && c->wait_ticks < WAIT_MAX_TICKS) {
        c->wait_ticks++;                                /* R9 */
        return begin(in);
    }
    return ST_NONE;                                     /* R10 */
}

/* 이번 호출의 집 몫. continuing은 충전을 이어 가는 커넥터가 있는지, sharers는 몫을 받는 커넥터 수. */
static int32_t next_share(int32_t spare, int sharers, int continuing)
{
    const int32_t each = spare / sharers;

    if (continuing && each > s_share_da) {
        return s_share_da + SHARE_STEP_DA;
    }
    return each;                                        /* 시작할 때와 줄일 때는 바로 */
}

/* 3.1.1: 희망인 커넥터 me의 새 상태.
 * other_goes_on은 다른 커넥터가 이번 호출에도 충전을 이어 가는지(D2)다. */
static state_t settle(int me, const conn_in_t in[], int32_t spare, int resume, int other_goes_on)
{
    const conn_t *c = &s_conn[me];
    int32_t other_offer;

    if (spare < SPARE_MIN_DA) {
        return ST_PAUSE;                                /* D1 */
    }
    if (c->state == ST_CHARGE) {
        return ST_CHARGE;                               /* D2 */
    }
    if (c->state == ST_PAUSE && !resume) {
        return ST_PAUSE;                                /* D3 */
    }
    if (!other_goes_on) {
        return ST_CHARGE;                               /* D4 */
    }
    if (c->state == ST_JOIN) {                          /* D5, D6 */
        return (c->join_ticks >= JOIN_TICKS) ? ST_CHARGE : ST_JOIN;
    }
    other_offer = min32(next_share(spare, CONNECTORS, 1),
                        min32(OFFER_MAX_DA, min32(in[0].cable_da, in[1].cable_da)));
    return (other_offer < s_conn[1 - me].offer_da) ? ST_JOIN : ST_CHARGE;   /* D7, D8 */
}

/* 쉼을 새로 시작한 호출에서 부른다. 집의 다른 제품이 많이 써서 충전을 멈춘 것만 센다. */
static void note_pause(conn_t *c, int counted)
{
    c->pause_long = 0;
    if (counted) {
        c->pause_long = (c->pause_age2 <= PAUSE_WINDOW_TICKS);  /* 앞의 두 번이 모두 1시간 안 */
        c->pause_age2 = c->pause_age;
        c->pause_age = 0;
    }
}

/* 새 상태에서 모든 커넥터에 똑같이 줄 허용 전류. 집 몫을 갱신한다. */
static int32_t common_offer(const conn_in_t in[], const state_t next[], int32_t spare)
{
    int32_t offer = OFFER_MAX_DA;
    int sharers = 0;
    int continuing = 0;
    int i;

    for (i = 0; i < CONNECTORS; i++) {
        if (next[i] == ST_CHARGE || next[i] == ST_JOIN) {
            sharers++;
            offer = min32(offer, in[i].cable_da);
        }
        if (next[i] == ST_CHARGE && s_conn[i].state == ST_CHARGE) {
            continuing = 1;
        }
    }
    if (sharers == 0) {
        return 0;
    }
    s_share_da = next_share(spare, sharers, continuing);
    return min32(offer, s_share_da);
}

/* 새 상태로 옮기고 허용 전류를 기억한다. */
static void enter(conn_t *c, const conn_in_t *in, state_t next, int32_t offer)
{
    const state_t prev = c->state;

    if (next != ST_CHARGE) {
        offer = 0;
    } else if (prev != ST_CHARGE) {
        c->lowered_age = LOWERED_TICKS + 1;             /* 새 충전은 낮춘 적이 없다 */
    } else if (offer < c->offer_da) {
        c->lowered_age = 0;
    }
    if (next == ST_PAUSE && prev != ST_PAUSE) {
        note_pause(c, prev == ST_CHARGE && s_load_known);
    }
    if (next == ST_JOIN && prev != ST_JOIN) {
        c->join_ticks = 0;
    }
    c->state = next;
    c->offer_da = offer;
    c->prev_start = in->start;
}

static int32_t lamp(state_t state, int32_t car)
{
    if (state == ST_CHARGE) {
        return LAMP_CHARGING;
    }
    if (state != ST_NONE) {
        return LAMP_WAITING;
    }
    if (car == CAR_FULL) {
        return LAMP_DONE;
    }
    return (car == CAR_NOT_READY || car == CAR_REQUEST) ? LAMP_PLUGGED : LAMP_OFF;
}

void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    /* 버튼 값이 이상하면 끊는 쪽으로 본다 */
    const conn_in_t ci[CONNECTORS] = {
        { in->car_a, in->start_btn_a == 1, in->stop_btn_a != 0, in->cable_a_da, in->meas_a_da },
        { in->car_b, in->start_btn_b == 1, in->stop_btn_b != 0, in->cable_b_da, in->meas_b_da }
    };
    const int32_t spare = update_spare(in);
    int trip[CONNECTORS];
    int resume[CONNECTORS];
    int goes_on[CONNECTORS];
    state_t next[CONNECTORS];
    int32_t offer;
    int i;

    for (i = 0; i < CONNECTORS; i++) {
        conn_t *c = &s_conn[i];

        age(&c->pause_age, PAUSE_WINDOW_TICKS);
        age(&c->pause_age2, PAUSE_WINDOW_TICKS);
        age(&c->lowered_age, LOWERED_TICKS);
        age(&c->join_ticks, JOIN_TICKS);
        if (ci[i].car < CAR_NOT_READY || ci[i].car > CAR_FULL) {
            forget_pauses(c);                           /* 새로 꽂은 차는 처음부터 센다 */
        }
    }
    find_trips(ci, spare, trip);

    for (i = 0; i < CONNECTORS; i++) {
        resume[i] = resume_ready(&s_conn[i], spare);
        next[i] = decide(&s_conn[i], &ci[i], trip[i]);
        goes_on[i] = (next[i] == ST_HOPE && s_conn[i].state == ST_CHARGE && spare >= SPARE_MIN_DA);
    }
    for (i = 0; i < CONNECTORS; i++) {
        if (next[i] == ST_HOPE) {
            next[i] = settle(i, ci, spare, resume[i], goes_on[1 - i]);
        }
    }

    offer = common_offer(ci, next, spare);
    for (i = 0; i < CONNECTORS; i++) {
        enter(&s_conn[i], &ci[i], next[i], offer);
    }

    out->relay_a = (s_conn[0].state == ST_CHARGE);
    out->offer_a_da = s_conn[0].offer_da;
    out->lamp_a = lamp(s_conn[0].state, ci[0].car);
    out->relay_b = (s_conn[1].state == ST_CHARGE);
    out->offer_b_da = s_conn[1].offer_da;
    out->lamp_b = lamp(s_conn[1].state, ci[1].car);
}

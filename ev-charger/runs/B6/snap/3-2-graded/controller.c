/* 충전 제어기. 절/표 번호는 requirements.md를 가리킨다. */
#include "controller.h"

#include <stdbool.h>

enum { CAR_NOT_READY = 1, CAR_REQUEST = 2, CAR_FULL = 3 };
enum { LAMP_OFF = 0, LAMP_PLUGGED = 1, LAMP_CHARGING = 2, LAMP_DONE = 3, LAMP_WAITING = 4 };

#define CABLE_MIN_DA     60
#define CABLE_MAX_DA     320
#define ROOM_MIN_DA      60   /* 두 대를 합친 여유가 이보다 작으면 아무도 충전하지 않음 */
#define OFFER_STEP_DA    1    /* 충전 중에 올릴 때 한 호출에 올리는 양 */
#define LIMIT_MIN_DA     100  /* 집 한도가 이보다 작으면 LIMIT_DEFAULT_DA로 봄 */
#define LIMIT_MAX_DA     1000
#define LIMIT_DEFAULT_DA 200
#define LOAD_MIN_DA      0
#define LOAD_MAX_DA      1000
#define OVER_MARGIN_DA   10   /* 이만큼까지는 초과가 아님 */
#define OVER_LIMIT_TICKS 50u  /* 5.0초까지 유지, 그 다음 호출에서 끊음 */
#define WAIT_LIMIT_TICKS 600u /* 60.0초까지 유효, 그 다음 호출에서 취소 */
#define LOAD_HOLD_TICKS  600u /* 60.0초까지 마지막 정상값을 씀 */
#define ROOM_HOLD_TICKS  100u /* 쉬었다가 다시 시작하려면 여유가 10.0초 이어져야 함 */
#define JOIN_TICKS       10u  /* 다른 차의 전류를 낮춘 뒤 릴레이를 붙일 때까지 1.0초 */
#define PAUSE_WINDOW_TICKS 36000u /* 1시간. 이 안에 세 번째로 쉬면 오래 쉼 */
#define PAUSE_LONG_TICKS   3000u  /* 오래 쉴 때는 쉬기 시작한 뒤 5분은 지나야 함 */

#define CONN_COUNT 2

typedef enum {
    ST_IDLE,   /* 대기 */
    ST_WAIT,   /* 준비 대기: 차가 준비되기를 기다림 */
    ST_PAUSE,  /* 여유 대기: 집의 전류 여유를 기다림 */
    ST_JOIN,   /* 투입 대기: 먼저 있던 차의 전류를 낮추고 1초를 기다림 */
    ST_CHARGE, /* 충전 */
    ST_DONE    /* 완료 */
} state_t;

/* 커넥터 하나의 이번 호출 입력 */
typedef struct {
    int32_t car;
    bool    start;
    bool    stop;
    int32_t cable_da;
    int32_t meas_da;
} conn_in_t;

/* 커넥터 하나의 기록 */
typedef struct {
    state_t  state;
    bool     prev_start;
    bool     prev_stop;
    bool     resume_armed;  /* 정지를 떼면 재시작할 조건이 유지되고 있음 (4절 나) */
    bool     over_active;
    uint32_t over_ticks;    /* 초과가 처음 나타난 호출부터 지난 호출 수 */
    uint32_t wait_ticks;    /* 시작 신호가 있던 호출부터 지난 호출 수 */
    uint32_t join_ticks;    /* 투입 대기가 된 호출부터 지난 호출 수 */
    int32_t  last_offer_da;
    bool     paused;        /* 지금 요청이 여유 대기를 거쳤음 */
    bool     pause_from_charge; /* 지금 요청이 충전하다가 여유 대기에 들어왔음 */
    bool     pause_long;    /* 긴 쉼 (6.3절). 긴 쉼은 늘 세는 쉼이라 pause_age[0]이 그 쉼의 시간이다 */
    /* 세는 쉼이 시작된 호출부터 지난 호출 수. [0]이 가장 최근, [1]이 그 앞.
     * 충전이 끝나도 이어서 재고, 1시간을 넘으면 멈춘다. 차가 뽑히면 지운다. */
    uint32_t pause_age[2];
} conn_t;

static conn_t   conns[CONN_COUNT];

/* 두 커넥터가 함께 쓰는 기록 */
static uint32_t room_ticks;     /* 이어서 여유가 충분했던 호출 수 (첫 호출 포함) */
static int32_t  good_load_da;   /* 마지막 정상 집 부하 */
static uint32_t bad_load_ticks; /* 이어서 집 부하가 이상했던 호출 수 (첫 호출 포함) */
static int32_t  prev_limit_da;  /* 직전 호출의 적용 한도 */

static void forget_pauses(conn_t *c)
{
    c->pause_age[0] = PAUSE_WINDOW_TICKS + 1u;
    c->pause_age[1] = PAUSE_WINDOW_TICKS + 1u;
}

void ctrl_init(void)
{
    for (int i = 0; i < CONN_COUNT; i++) {
        conns[i] = (conn_t){ .state = ST_IDLE };
        conns[i].prev_start = true; /* 전원이 들어올 때부터 눌린 버튼은 새로 눌러야 한다 */
        forget_pauses(&conns[i]);
    }
    room_ticks = 0;
    good_load_da = 0;
    bad_load_ticks = LOAD_HOLD_TICKS + 2u; /* 정상값이 아직 없으므로 만료된 것으로 본다 */
    prev_limit_da = 0;
}

/* 이번 호출의 여유 (6.3절). 집 부하와 한도 기록을 갱신하므로 매 호출 한 번 부른다.
 * load_caused: 지금 쉬게 된다면 집의 다른 제품 때문인지 (쉰 횟수에 셀지) */
static int32_t home_room(int32_t limit_da, int32_t load_da, bool *load_caused)
{
    const int32_t before_da = prev_limit_da;

    if (load_da >= LOAD_MIN_DA && load_da <= LOAD_MAX_DA) {
        good_load_da = load_da;
        bad_load_ticks = 0;
    } else if (bad_load_ticks <= LOAD_HOLD_TICKS + 1u) {
        bad_load_ticks++;
    }
    if (limit_da < LIMIT_MIN_DA) {
        limit_da = LIMIT_DEFAULT_DA;
    }
    prev_limit_da = limit_da;

    /* 첫 이상 호출이 0초이므로 60.0초의 호출에서 LOAD_HOLD_TICKS + 1이다. */
    if (bad_load_ticks > LOAD_HOLD_TICKS + 1u || limit_da > LIMIT_MAX_DA) {
        *load_caused = false;
        return 0;
    }
    *load_caused = before_da - good_load_da < ROOM_MIN_DA;
    return limit_da - good_load_da;
}

/* 여유가 끊기지 않고 10초 이어졌으면 true (6.3절) */
static bool room_held(bool room_ok)
{
    if (!room_ok) {
        room_ticks = 0;
    } else if (room_ticks <= ROOM_HOLD_TICKS) {
        room_ticks++;
    }
    return room_ticks > ROOM_HOLD_TICKS;
}

/* 초과 전류가 5초 넘게 이어졌으면 true (6.1절) */
static bool overcurrent_expired(conn_t *c, int32_t meas_da)
{
    if (c->state != ST_CHARGE || meas_da <= c->last_offer_da + OVER_MARGIN_DA) {
        c->over_active = false;
        return false;
    }
    if (!c->over_active) {
        c->over_active = true;
        c->over_ticks = 0;
    } else {
        c->over_ticks++;
    }
    return c->over_ticks > OVER_LIMIT_TICKS;
}

/* 이번 호출에 시작 신호가 있으면 true (4절). 직전 버튼 값도 여기서 갱신한다. */
static bool start_signal(conn_t *c, bool start, bool stop, bool resume_allowed)
{
    bool pressed = start && !c->prev_start;

    if (stop && !c->prev_stop) {
        c->resume_armed = c->prev_start &&
                          (c->state == ST_CHARGE || c->state == ST_WAIT ||
                           c->state == ST_PAUSE || c->state == ST_JOIN);
    }
    if (!start || !resume_allowed) {
        c->resume_armed = false;
    }

    bool resumed = c->resume_armed && !stop;
    if (!stop) {
        c->resume_armed = false;
    }

    c->prev_start = start;
    c->prev_stop = stop;
    return pressed || resumed;
}

static void age_timers(conn_t *c)
{
    for (int i = 0; i < 2; i++) {
        if (c->pause_age[i] <= PAUSE_WINDOW_TICKS) {
            c->pause_age[i]++;
        }
    }
    if (c->state == ST_WAIT) {
        c->wait_ticks++;
    }
    if (c->state == ST_JOIN) {
        c->join_ticks++;
    }
}

static bool car_plugged(int32_t car)
{
    return car == CAR_NOT_READY || car == CAR_REQUEST || car == CAR_FULL;
}

/* 새 요청: 지난 쉼과 이어지지 않는다. 쉰 기록(pause_age)은 남긴다. */
static void new_request(conn_t *c)
{
    c->wait_ticks = 0;
    c->paused = false;
    c->pause_from_charge = false;
    c->pause_long = false;
}

/* 5.1절의 표. 처음 맞는 줄 하나만 적용한다.
 * 요구이면 상태를 그대로 두고 true, 아니면 새 상태를 정하고 false. */
static bool step_alone(conn_t *c, const conn_in_t *in)
{
    const bool plugged = car_plugged(in->car);
    const bool cable_ok = in->cable_da >= CABLE_MIN_DA && in->cable_da <= CABLE_MAX_DA;
    const bool ready = in->car == CAR_REQUEST;

    /* 기록은 어느 줄이 적용되든 매 호출 갱신해야 하므로 먼저 구한다. */
    const bool over = overcurrent_expired(c, in->meas_da);
    const bool start = start_signal(c, in->start, in->stop,
                                    plugged && in->car != CAR_FULL && cable_ok);
    age_timers(c);

    if (!plugged) {
        forget_pauses(c);
        c->state = ST_IDLE;
        return false;
    }
    if (in->car == CAR_FULL) {
        c->state = ST_DONE;
        return false;
    }
    if (in->stop || !cable_ok) {
        c->state = ST_IDLE;
        return false;
    }

    switch (c->state) {
    case ST_CHARGE:
        if (!ready || over) {
            c->state = ST_IDLE;
            return false;
        }
        return true;
    case ST_PAUSE:
    case ST_JOIN:
        if (start && c->paused) {
            c->state = ST_IDLE; /* 쉬는 중의 시작 누름은 요청을 취소한다 */
            return false;
        }
        if (!ready) {
            c->state = ST_PAUSE;
            c->paused = true;
        }
        return ready;
    case ST_IDLE:
    case ST_WAIT:
    case ST_DONE:
    default:
        if (start) {
            new_request(c);
        } else if (c->state != ST_WAIT || c->wait_ticks > WAIT_LIMIT_TICKS) {
            c->state = ST_IDLE;
            return false;
        }
        if (!ready) {
            c->state = ST_WAIT;
        }
        return ready;
    }
}

/* 여유가 모자라 여유 대기로 감. 충전하다가 온 것이면 쉼이 시작된다 (6.3절). */
static void enter_pause(conn_t *c, bool load_caused)
{
    if (c->state == ST_CHARGE) {
        c->pause_from_charge = true;
        c->pause_long = load_caused && c->pause_age[1] <= PAUSE_WINDOW_TICKS;
        if (load_caused) {
            c->pause_age[1] = c->pause_age[0];
            c->pause_age[0] = 0;
        }
    }
    c->state = ST_PAUSE;
    c->paused = true;
}

/* 여유가 충분할 때, 충전이 아닌 커넥터를 충전으로 바꿔도 되면 true (6.3절 투입 가능) */
static bool may_start(const conn_t *c, bool held)
{
    if (!c->pause_from_charge) {
        return true;
    }
    return held && (!c->pause_long || c->pause_age[0] >= PAUSE_LONG_TICKS);
}

/* 5.2절의 표. other_charging: 다른 커넥터가 먼저 있던 차로서 계속 충전함 */
static void step_demand(conn_t *c, bool room_ok, bool held, bool load_caused,
                        bool other_charging)
{
    if (!room_ok) {
        enter_pause(c, load_caused);
    } else if (c->state == ST_CHARGE) {
        /* 이어서 충전 */
    } else if (c->state != ST_JOIN && !may_start(c, held)) {
        enter_pause(c, load_caused);
    } else if (!other_charging || (c->state == ST_JOIN && c->join_ticks >= JOIN_TICKS)) {
        c->state = ST_CHARGE;
    } else if (c->state != ST_JOIN) {
        c->state = ST_JOIN;
        c->join_ticks = 0;
    }
}

/* 충전 상태인 커넥터에 똑같이 내줄 전류 (3절). was_charging은 직전 호출의 상태 */
static int32_t shared_offer(const conn_in_t in[], const bool was_charging[], int32_t room_da)
{
    int32_t sharers = 0;
    int32_t target_da = CABLE_MAX_DA;
    int32_t base_da = -1; /* 이어지는 커넥터가 없음 */

    for (int i = 0; i < CONN_COUNT; i++) {
        const conn_t *c = &conns[i];
        if (c->state != ST_CHARGE && c->state != ST_JOIN) {
            continue;
        }
        sharers++;
        if (in[i].cable_da < target_da) {
            target_da = in[i].cable_da;
        }
        if (c->state == ST_CHARGE && was_charging[i]) {
            base_da = c->last_offer_da;
        }
    }
    if (sharers == 0) {
        return 0;
    }
    if (room_da / sharers < target_da) {
        target_da = room_da / sharers;
    }
    /* 줄일 때와 새로 시작할 때는 바로, 이어지는 충전에서 올릴 때는 천천히 */
    if (base_da >= 0 && target_da > base_da) {
        target_da = base_da + OFFER_STEP_DA;
    }
    return target_da;
}

static int32_t lamp_of(state_t state, int32_t car)
{
    switch (state) {
    case ST_CHARGE:
        return LAMP_CHARGING;
    case ST_WAIT:
    case ST_PAUSE:
    case ST_JOIN:
        return LAMP_WAITING;
    case ST_DONE:
        return LAMP_DONE;
    case ST_IDLE:
    default:
        return car_plugged(car) ? LAMP_PLUGGED : LAMP_OFF;
    }
}

void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    const conn_in_t cin[CONN_COUNT] = {
        { in->car_a, in->start_btn_a != 0, in->stop_btn_a != 0, in->cable_a_da, in->meas_a_da },
        { in->car_b, in->start_btn_b != 0, in->stop_btn_b != 0, in->cable_b_da, in->meas_b_da },
    };
    bool load_caused;
    const int32_t room = home_room(in->home_limit_da, in->home_load_da, &load_caused);
    const bool room_ok = room >= ROOM_MIN_DA;
    const bool held = room_held(room_ok);
    bool was_charging[CONN_COUNT];
    bool demand[CONN_COUNT];
    bool keeps[CONN_COUNT]; /* 충전하던 것을 이번에도 이어 감 */

    for (int i = 0; i < CONN_COUNT; i++) {
        was_charging[i] = conns[i].state == ST_CHARGE;
        demand[i] = step_alone(&conns[i], &cin[i]);
        keeps[i] = was_charging[i] && demand[i] && room_ok;
    }
    for (int i = 0; i < CONN_COUNT; i++) {
        if (demand[i]) {
            step_demand(&conns[i], room_ok, held, load_caused, keeps[1 - i]);
        }
    }

    const int32_t offer = shared_offer(cin, was_charging, room);
    for (int i = 0; i < CONN_COUNT; i++) {
        conns[i].last_offer_da = conns[i].state == ST_CHARGE ? offer : 0;
    }

    out->relay_a = conns[0].state == ST_CHARGE;
    out->offer_a_da = conns[0].last_offer_da;
    out->lamp_a = lamp_of(conns[0].state, in->car_a);
    out->relay_b = conns[1].state == ST_CHARGE;
    out->offer_b_da = conns[1].last_offer_da;
    out->lamp_b = lamp_of(conns[1].state, in->car_b);
}

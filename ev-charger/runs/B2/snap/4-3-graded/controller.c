/* 충전 제어기 (커넥터 A, B). 동작 기준은 requirements.md.
 * 주석의 "n번"은 그 5절의 처리 순서, "Rn"은 2절의 요구사항 번호이다.
 * "임시 Wn"은 9절의 답을 기다리는 임시 결정이다.
 * 요청 4의 구현 뒤 받은 신고로 바뀐 것은 문서보다 우선한다:
 *   - "예약 대기"에서 정지를 누르면 다가올 예약 시간을 한 번 건너뛴다 ("예약 신고 1").
 *   - "예약 대기"에서 예약을 끄면 시작 버튼을 누른 것처럼 바로 시작한다 ("예약 신고 2"). */
#include "controller.h"

#include <stdbool.h>

#define OFFER_MAX_DA      320  /* 내보내는 전류의 상한, 0.1A. 집 전체 한도와 별개로 항상 적용한다 */
#define OFFER_MIN_DA       60  /* 이보다 낮게는 충전하지 않는다, 0.1A */
#define RISE_STEP_DA        1  /* 여유가 늘 때 한 주기에 올리는 양, 0.1A (1초에 1.0A) */
#define OVER_MARGIN_DA     10  /* 내준 전류보다 이만큼까지 더 쓰는 것은 괜찮다, 0.1A */
#define OVER_LIMIT_TICKS   50  /* 첫 초과 주기를 0으로 세어 여기까지 허용 (5초) */
#define WAIT_LIMIT_TICKS  600  /* 시작 요청 주기를 0으로 세어 여기까지 기다림 (60초) */

#define LIMIT_MIN_DA            100  /* 집 한도가 이 범위 밖이면 이상값으로 본다, 0.1A */
#define LIMIT_MAX_DA           1000
#define LIMIT_DEFAULT_DA        200  /* 집 한도가 이상값일 때 대신 쓰는 한도, 0.1A */
#define LOAD_MIN_DA               0  /* 집 사용량이 이 범위 밖이면 센서 이상으로 본다, 0.1A */
#define LOAD_MAX_DA            1000
#define LOAD_HOLD_TICKS         600  /* 센서 이상 때 마지막 정상값을 쓰는 시간 (60초) */
#define RESUME_TICKS            100  /* 쉬다가 이으려면 여유가 이어져야 하는 시간 (10초) */
#define LONG_REST_TICKS        3000  /* 긴 쉼의 최소 시간 (5분) */
#define REST_WINDOW_TICKS     36000  /* 쉰 횟수를 세는 기간 (1시간) */
#define LONG_REST_COUNT           3  /* 기간 안에 이만큼 쉬었으면 긴 쉼 */
#define SPLIT_MIN_DA            120  /* 함께 이을 때 여유가 이보다 적으면 차례를 두지 않는다, 0.1A (R25) */
#define JOIN_TICKS               10  /* 먼저 충전하던 쪽을 낮춘 뒤 새 릴레이를 붙이기까지 (1초, R22) */
#define START_ORDER_TICKS       290  /* 함께 시작할 때 B의 순서 대기. 합류 대기를 더해 30초 (R24) */
#define RESUME_ORDER_TICKS       90  /* 함께 이을 때 B의 순서 대기. 합류 대기를 더해 10초 (R25) */
#define REFILL_ORDER_TICKS     5990  /* 재충전 대기의 순서 대기. 합류 대기를 더해 10분 (R26) */
#define DAY_MIN              1440  /* 하루, 분. 시각은 0 이상이고 이보다 작아야 한다 */
#define GRACE_JOIN_TICKS         10  /* 합류로 낮춘 뒤 즉시 끊지 않는 시간 (1초, R23) */
#define GRACE_HOME_TICKS         50  /* 집의 여유가 줄어 낮춘 뒤 즉시 끊지 않는 시간 (5초, R23) */

enum { CAR_NONE = 0, CAR_NOT_READY = 1, CAR_REQUEST = 2, CAR_FULL = 3 };
enum { CONN_A, CONN_B, CONN_COUNT };

typedef enum {
    ST_EMPTY,     /* 차 없음 */
    ST_PLUGGED,   /* 꽂힘 */
    ST_SCHEDULED, /* 예약 대기: 예약 시간 밖이라 시작 시각을 기다림 (R28) */
    ST_CHARGING,  /* 충전 중 */
    ST_DONE,      /* 완료 */
    ST_WAITING,   /* 기다림: 차의 준비를 기다림 */
    ST_RESTING,   /* 쉼: 집의 여유를 기다림 */
    ST_ORDERED,   /* 순서 대기: 함께 시작하거나 잇는 A 다음 차례(B에만 생김), 또는 재충전 대기 */
    ST_JOINING    /* 합류 대기: 다른 쪽의 전류를 낮추고 1초를 기다림 */
} state_t;

/* "순서 대기"로 들어간 까닭 */
typedef enum {
    ORDER_START,   /* 함께 시작함 (R24) */
    ORDER_RESUME,  /* 함께 이음 (R25) */
    ORDER_REFILL   /* 재충전 대기 */
} order_t;

/* 이번 주기의 시각과 예약 설정의 관계 (4절 예약) */
typedef enum {
    SCHED_OFF,      /* 예약이 꺼져 있음 */
    SCHED_INSIDE,   /* 예약 시간 안 */
    SCHED_OUTSIDE,  /* 예약 시간 밖 */
    SCHED_INVALID   /* 시각이나 설정이 이상함. 시간 밖처럼 충전하지 않는다 */
} sched_t;

/* 커넥터 하나의 이번 주기 입력 */
typedef struct {
    int32_t car;
    bool    start;
    bool    stop;
    int32_t cable_da;
    int32_t meas_da;
    sched_t sched;
} conn_in_t;

/* 커넥터마다 따로 기억하는 것. 지난 시간은 모두 필요한 만큼만 세고 멈추므로
 * 오래 켜 두어도 넘치지 않는다. */
typedef struct {
    state_t state;
    bool    prev_start;     /* 지난 주기에 시작 버튼이 눌려 있었는가 */
    bool    prev_stop;      /* 지난 주기에 정지 버튼이 눌려 있었는가 */
    bool    restart_armed;  /* 재시작 표시 (R11) */
    bool    sched_done;     /* 예약 마침 표시: 이번 예약 시간에는 자동으로 시작하지 않는다 (R30) */
    bool    sched_skip;     /* 다가올 예약 시간을 건너뛴다 (예약 신고 1) */
    bool    requested;      /* 이번 주기에 시작 요청을 받아 "기다림"으로 갔는가 */
    int32_t wait_ticks;     /* "기다림": 시작 요청 뒤 지난 주기 수. WAIT_LIMIT_TICKS를 넘으면 멈춤 */
    int32_t turn_ticks;     /* "순서 대기"나 "합류 대기"로 들어간 뒤 지난 주기 수 */
    order_t order;          /* "순서 대기"로 들어간 까닭 */
    bool    was_full;       /* 꽂힌 차가 다 찬 뒤 아직 다시 충전하지 않았는가 */
    int32_t refill_ticks;   /* 재충전 대기의 남은 주기 수. 기다리다 쉬어도 이어서 센다 */
    int32_t over_ticks;     /* 끊김 없이 이어진 초과 주기 수 (첫 초과 주기가 1) */
    int32_t grace_ticks;    /* 전류를 막 낮춘 직후로 보는 남은 주기 수 (R23) */
    int32_t last_offer_da;  /* 직전 주기에 내보낸 전류. 0이면 충전 중이 아니었음 */
    int32_t good_ticks;     /* 쉬는 동안 여유가 끊김 없이 이어진 주기 수 (첫 주기가 1) */
    int32_t rest_ticks;     /* 쉬기 시작한 뒤 지난 주기 수 */
    bool    long_rest;      /* 이번 쉼이 긴 쉼인가 */
    /* 쉰 기록: 여유가 모자라 충전을 쉰 뒤 지난 주기 수. [0]이 가장 최근이고,
     * REST_WINDOW_TICKS를 넘은 값은 기록이 없는 것과 같다. */
    int32_t rest_age[LONG_REST_COUNT];
} conn_t;

static conn_t  conns[CONN_COUNT];
static int32_t home_cap_da;    /* 집의 여유에 따른 한 대의 상한. 충전 중에는 천천히만 오른다 */
static int32_t last_sharers;   /* 직전 주기에 전류를 나누던 커넥터 수 */
static bool    same_request;   /* 두 커넥터의 마지막 시작 요청이 같은 주기였는가 (R24) */
static int32_t load_da;        /* 집 사용량의 마지막 정상값 */
static int32_t load_age;       /* 그 뒤 지난 주기 수. LOAD_HOLD_TICKS를 넘으면 쓸 수 없음 */

/* limit보다 하나 큰 값에서 멈추는 증가 */
static int32_t tick_up(int32_t ticks, int32_t limit)
{
    return (ticks <= limit) ? ticks + 1 : ticks;
}

static int32_t min_da(int32_t a, int32_t b)
{
    return (a < b) ? a : b;
}

static void clear_rest_history(conn_t *c)
{
    for (int i = 0; i < LONG_REST_COUNT; i++) {
        c->rest_age[i] = REST_WINDOW_TICKS + 1;
    }
}

void ctrl_init(void)
{
    for (int i = 0; i < CONN_COUNT; i++) {
        conns[i] = (conn_t){ .state = ST_EMPTY };
        conns[i].prev_start = true;  /* 전원이 들어오기 전부터 누르고 있던 시작은 무시한다 */
        conns[i].prev_stop = true;
        clear_rest_history(&conns[i]);
    }
    home_cap_da = 0;
    last_sharers = 0;
    same_request = false;
    load_da = 0;
    load_age = LOAD_HOLD_TICKS + 1;  /* 정상값을 받은 적 없음 */
}

/* 0번: 센서의 마지막 정상값과 그 뒤 지난 시간을 갱신한다. */
static void update_load(int32_t home_load_da)
{
    if (home_load_da >= LOAD_MIN_DA && home_load_da <= LOAD_MAX_DA) {
        load_da = home_load_da;
        load_age = 0;
    } else {
        load_age = tick_up(load_age, LOAD_HOLD_TICKS);
    }
}

static bool load_known(void)
{
    return load_age <= LOAD_HOLD_TICKS;
}

/* 충전기가 쓸 수 있는 전류. 음수일 수 있다. */
static int32_t spare_da(int32_t home_limit_da)
{
    if (!load_known()) {
        return 0;
    }
    const bool limit_ok = home_limit_da >= LIMIT_MIN_DA && home_limit_da <= LIMIT_MAX_DA;
    return (limit_ok ? home_limit_da : LIMIT_DEFAULT_DA) - load_da;
}

static bool is_minute(int32_t min)
{
    return min >= 0 && min < DAY_MIN;
}

/* 0번: 지금이 예약 시간 안인가. 시작 시각의 1분은 들어가고 끝 시각의 1분은 들어가지 않는다. */
static sched_t sched_of(int32_t on, int32_t now, int32_t start, int32_t end)
{
    if (on == 0) {
        return SCHED_OFF;
    }
    if (!is_minute(now) || !is_minute(start) || !is_minute(end)) {
        return SCHED_INVALID;
    }
    /* 시작과 끝이 같으면 언제나 시간 밖이다 (임시 W9) */
    const bool inside = (start <= end) ? (now >= start && now < end)
                                       : (now >= start || now < end);
    return inside ? SCHED_INSIDE : SCHED_OUTSIDE;
}

/* 충전 요청을 끝낸다. 예약 시간 안이면 그 시간에는 저절로 다시 시작하지 않는다 (R30). */
static void end_request(conn_t *c, sched_t sched)
{
    c->state = ST_PLUGGED;
    if (sched == SCHED_INSIDE) {
        c->sched_done = true;
    }
}

static void begin_request(conn_t *c)
{
    c->state = ST_WAITING;
    c->wait_ticks = 0;
    c->requested = true;
}

/* "쉼"으로 들어간다. 긴 쉼인지는 여기서 한 번만 정한다 (4절). */
static void enter_rest(conn_t *c)
{
    const bool from_charging = (c->state == ST_CHARGING);

    if (from_charging && load_known()) {  /* 센서 이상으로 쉰 것은 세지 않는다 */
        for (int i = LONG_REST_COUNT - 1; i > 0; i--) {
            c->rest_age[i] = c->rest_age[i - 1];
        }
        c->rest_age[0] = 0;
    }
    c->long_rest = from_charging && c->rest_age[LONG_REST_COUNT - 1] <= REST_WINDOW_TICKS;
    c->good_ticks = 0;
    c->rest_ticks = 0;
    c->state = ST_RESTING;
}

/* 초과 사용을 재고, 충전을 끝내야 하는지 돌려준다 (R8, R23). 측정값은 직전에 내준
 * 전류의 결과이므로 직전 출력과 비교한다. home_over는 직전 주기에 둘 다 충전 중이었고
 * 이번에 집 전체 전류가 한도를 넘었는지이다. */
static bool update_overuse(conn_t *c, int32_t meas_da, bool home_over)
{
    const bool over = c->last_offer_da > 0 && meas_da > c->last_offer_da + OVER_MARGIN_DA;
    const bool in_grace = c->grace_ticks > 0;

    c->over_ticks = over ? c->over_ticks + 1 : 0;
    if (in_grace) {
        c->grace_ticks--;
    }
    return c->over_ticks > OVER_LIMIT_TICKS + 1 || (over && home_over && !in_grace);
}

/* 1~6번: 커넥터 하나를 자기 입력만으로 처리한다. */
static void update_conn(conn_t *c, const conn_in_t *in, bool overused)
{
    c->requested = false;

    /* 예약을 기다리던 중에 예약이 꺼졌는가 (예약 신고 2). 정지로 취소한 예약은 되살리지 않는다 */
    const bool released = c->state == ST_SCHEDULED && in->sched == SCHED_OFF &&
                          !c->sched_done && !c->sched_skip;

    /* 0번: 값이 잠깐 이상해진 것(SCHED_INVALID)으로는 끄지 않는다 */
    if (in->sched == SCHED_OFF || in->sched == SCHED_OUTSIDE) {
        c->sched_done = false;
    }
    if (in->sched == SCHED_INSIDE && c->sched_skip) {
        c->sched_done = true;  /* 건너뛸 예약 시간이 되었다 */
    }
    if (in->sched == SCHED_OFF || in->sched == SCHED_INSIDE) {
        c->sched_skip = false;
    }

    /* 1, 2번 */
    if (in->car != CAR_NOT_READY && in->car != CAR_REQUEST) {
        c->restart_armed = false;
        if (in->car == CAR_FULL) {
            c->state = ST_DONE;
            c->was_full = true;
            if (in->sched == SCHED_INSIDE) {
                c->sched_done = true;
            }
        } else {
            c->was_full = false;
            c->sched_done = false;
            c->sched_skip = false;
            c->state = ST_EMPTY;
            clear_rest_history(c);  /* 다음에 꽂히는 차는 다른 차로 본다 */
        }
        return;
    }

    /* 3번: 예약 시간 밖에서는 버튼과 관계없이 충전하지 않는다 (R28) */
    if (in->sched == SCHED_OUTSIDE || in->sched == SCHED_INVALID) {
        /* 예약 시간 안에서부터 계속 누르고 있던 정지는 다음 예약에 영향을 주지 않는다 */
        if (in->stop && !c->prev_stop) {
            c->sched_skip = true;
        }
        c->state = ST_SCHEDULED;
        c->restart_armed = false;
        return;
    }
    if (c->state == ST_EMPTY || c->state == ST_DONE || c->state == ST_SCHEDULED) {
        c->state = ST_PLUGGED;
    }

    /* 4번: 충전을 멈춘 경우에만 재시작을 기억하고, 시작을 떼면 잊는다 */
    if (in->stop) {
        if (c->state == ST_CHARGING) {
            c->restart_armed = true;
        }
        if (!in->start) {
            c->restart_armed = false;
        }
        end_request(c, in->sched);
        return;
    }

    /* 5번 */
    const bool request = in->start && (!c->prev_start || c->restart_armed);
    c->restart_armed = false;
    if (c->state == ST_WAITING) {
        c->wait_ticks = tick_up(c->wait_ticks, WAIT_LIMIT_TICKS);
    } else if (request && c->state == ST_RESTING) {
        end_request(c, in->sched);  /* 쉬는 중에 누른 시작은 취소이다 (R19) */
    } else if (request && c->state == ST_PLUGGED) {
        begin_request(c);
    }
    const bool auto_start = released || (in->sched == SCHED_INSIDE && !c->sched_done);
    if (c->state == ST_PLUGGED && auto_start && in->cable_da >= OFFER_MIN_DA) {
        begin_request(c);  /* 예약의 자동 시작 (R27), 기다리던 예약을 끔 (예약 신고 2) */
    }

    /* 6번 */
    if (c->state == ST_PLUGGED) {
        return;
    }
    if (in->cable_da < OFFER_MIN_DA) {
        end_request(c, in->sched);
    } else if (c->state == ST_WAITING) {
        /* 예약이 켜져 있으면 끝 시각까지 기다린다 (임시 W2) */
        if (in->sched == SCHED_OFF && c->wait_ticks > WAIT_LIMIT_TICKS) {
            c->state = ST_PLUGGED;
        }
    } else if (c->state == ST_CHARGING) {
        if (in->car == CAR_NOT_READY || overused) {
            end_request(c, in->sched);
        }
    } else if (c->state != ST_RESTING && in->car == CAR_NOT_READY) {
        enter_rest(c);  /* 순서 대기, 합류 대기 */
    }
}

/* 시작하거나 이을 조건을 자기 것만으로는 다 갖췄는가. 여유가 6A 이상일 때만 부른다. */
static bool is_ready(const conn_t *c, int32_t car)
{
    if (car != CAR_REQUEST) {
        return false;
    }
    /* 여유의 첫 주기가 0초이므로 good_ticks는 하나 더 많다 */
    return c->state == ST_WAITING ||
           (c->state == ST_RESTING && c->good_ticks > RESUME_TICKS &&
            (!c->long_rest || c->rest_ticks >= LONG_REST_TICKS));
}

static void enter_turn(conn_t *c, state_t turn)
{
    c->state = turn;
    c->turn_ticks = 0;
}

/* "순서 대기"를 마치고 합류할 때가 되었는가 */
static bool order_done(const conn_t *c, int32_t spare)
{
    switch (c->order) {
    case ORDER_REFILL: return c->refill_ticks == 0;
    case ORDER_RESUME: return c->turn_ticks >= RESUME_ORDER_TICKS || spare < SPLIT_MIN_DA;
    case ORDER_START:
    default:           return c->turn_ticks >= START_ORDER_TICKS;
    }
}

static void enter_order(conn_t *c, order_t order)
{
    c->order = order;
    enter_turn(c, ST_ORDERED);
}

/* 7번의 라~바: 차례를 기다리는 커넥터 */
static void update_turn(conn_t *c, bool other_charging, int32_t spare)
{
    c->turn_ticks++;
    if (!other_charging) {
        c->state = ST_CHARGING;  /* 먼저 충전하던 쪽이 끝났으므로 더 기다릴 까닭이 없다 */
    } else if (c->state == ST_JOINING) {
        if (c->turn_ticks >= JOIN_TICKS) {
            c->state = ST_CHARGING;
        }
    } else if (order_done(c, spare)) {
        enter_turn(c, ST_JOINING);
    }
}

/* 7번의 아: 두 커넥터가 같은 주기에 시작하거나 잇게 됨. A가 먼저이다.
 * 다만 재충전 대기 중에 함께 쉬었던 쪽은 남은 시간을 마저 기다린다. */
static void start_both(int32_t spare)
{
    conn_t *a = &conns[CONN_A];
    conn_t *b = &conns[CONN_B];
    const bool both_waiting = a->state == ST_WAITING && b->state == ST_WAITING;
    const bool both_resting = a->state == ST_RESTING && b->state == ST_RESTING;

    if (a->refill_ticks > 0) {
        b->state = ST_CHARGING;
        enter_order(a, ORDER_REFILL);
        return;
    }
    a->state = ST_CHARGING;
    if (b->refill_ticks > 0) {
        enter_order(b, ORDER_REFILL);
    } else if (both_resting && spare < SPLIT_MIN_DA) {
        b->state = ST_CHARGING;
    } else if (both_resting || (both_waiting && same_request)) {
        enter_order(b, both_resting ? ORDER_RESUME : ORDER_START);
    } else {
        enter_turn(b, ST_JOINING);
    }
}

/* 7번: 두 커넥터가 모두 6번까지 마친 뒤 여유에 따라 쉬고, 시작하고, 잇는다. */
static void update_together(const conn_in_t in[CONN_COUNT], int32_t spare)
{
    const bool enough = spare >= OFFER_MIN_DA;
    bool charging[CONN_COUNT];
    bool ready[CONN_COUNT];

    for (int i = 0; i < CONN_COUNT; i++) {
        conn_t *c = &conns[i];
        if (c->refill_ticks > 0) {
            c->refill_ticks--;
        }
        if (c->state == ST_RESTING) {
            c->rest_ticks = tick_up(c->rest_ticks, LONG_REST_TICKS);
            c->good_ticks = enough ? tick_up(c->good_ticks, RESUME_TICKS) : 0;
        }
    }

    if (!enough) {
        for (int i = 0; i < CONN_COUNT; i++) {
            conn_t *c = &conns[i];
            const bool requested = c->state == ST_CHARGING || c->state == ST_WAITING ||
                                   c->state == ST_ORDERED || c->state == ST_JOINING;
            if (requested && in[i].car == CAR_REQUEST) {
                enter_rest(c);
            }
        }
        return;
    }

    /* 한쪽의 처리 결과가 다른 쪽의 판단을 바꾸지 않도록 먼저 모두 구해 둔다 */
    for (int i = 0; i < CONN_COUNT; i++) {
        charging[i] = (conns[i].state == ST_CHARGING);
        ready[i] = is_ready(&conns[i], in[i].car);
    }
    if (ready[CONN_A] && ready[CONN_B]) {
        start_both(spare);
        return;
    }
    for (int i = 0; i < CONN_COUNT; i++) {
        conn_t *c = &conns[i];
        const bool other_charging = charging[CONN_COUNT - 1 - i];
        if (c->state == ST_ORDERED || c->state == ST_JOINING) {
            update_turn(c, other_charging, spare);
        } else if (ready[i] && other_charging) {
            if (c->state == ST_WAITING && c->was_full) {
                c->refill_ticks = REFILL_ORDER_TICKS;
            }
            if (c->refill_ticks > 0) {
                enter_order(c, ORDER_REFILL);
            } else {
                enter_turn(c, ST_JOINING);
            }
        } else if (ready[i]) {
            c->state = ST_CHARGING;
        }
    }
}

/* 4절: 충전 중인 커넥터에 똑같이 줄 전류. 충전 중인 커넥터가 없으면 쓰이지 않는다. */
static int32_t shared_offer(const conn_in_t in[CONN_COUNT], int32_t spare)
{
    int32_t sharers = 0;
    int32_t cable_da = OFFER_MAX_DA;
    const conn_t *kept = 0;  /* 직전 주기에도 충전 중이던 커넥터 */

    for (int i = 0; i < CONN_COUNT; i++) {
        const conn_t *c = &conns[i];
        if (c->state == ST_CHARGING || c->state == ST_JOINING) {
            sharers++;
            cable_da = min_da(cable_da, in[i].cable_da);
        }
        if (c->state == ST_CHARGING && c->last_offer_da > 0) {
            kept = c;
        }
    }

    if (sharers > 0) {
        int32_t cap = min_da(spare / sharers, OFFER_MAX_DA);
        if (kept != 0) {
            /* 여유가 줄면 바로 낮추고, 늘면 조금씩 올린다. 혼자 남으면 받던 전류에서 올린다. */
            const bool left_alone = last_sharers > sharers;
            cap = min_da(cap, (left_alone ? kept->last_offer_da : home_cap_da) + RISE_STEP_DA);
        }
        home_cap_da = cap;
    }
    last_sharers = sharers;
    return min_da(home_cap_da, cable_da);
}

/* 전류를 막 낮춘 직후를 정한다 (4절 즉시 끊기의 가~다). 충전 중인 커넥터에만 부른다. */
static void update_grace(conn_t *c, const conn_t *other, int32_t offer)
{
    const bool joining = (other->state == ST_JOINING);

    if (c->last_offer_da == 0) {
        c->grace_ticks = 0;  /* 새로 시작하거나 이음 */
    }
    if (joining && other->turn_ticks == 0) {
        c->grace_ticks = GRACE_JOIN_TICKS;
    } else if (offer < c->last_offer_da && c->over_ticks == 0) {
        c->grace_ticks = joining ? GRACE_JOIN_TICKS : GRACE_HOME_TICKS;
    }
}

/* 3절의 표시등 값 */
static int32_t lamp_of(state_t s)
{
    switch (s) {
    case ST_PLUGGED:  return 1;
    case ST_CHARGING: return 2;
    case ST_DONE:     return 3;
    case ST_SCHEDULED:  /* 임시 W3 */
    case ST_WAITING:
    case ST_RESTING:
    case ST_ORDERED:
    case ST_JOINING:  return 4;
    case ST_EMPTY:
    default:          return 0;
    }
}

void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    const conn_in_t cin[CONN_COUNT] = {
        { in->car_a, in->start_btn_a != 0, in->stop_btn_a != 0, in->cable_a_da, in->meas_a_da,
          sched_of(in->sched_on_a, in->clock_min, in->sched_start_a_min, in->sched_end_a_min) },
        { in->car_b, in->start_btn_b != 0, in->stop_btn_b != 0, in->cable_b_da, in->meas_b_da,
          sched_of(in->sched_on_b, in->clock_min, in->sched_start_b_min, in->sched_end_b_min) },
    };

    update_load(in->home_load_da);
    const int32_t spare = spare_da(in->home_limit_da);

    const bool home_over = conns[CONN_A].last_offer_da > 0 && conns[CONN_B].last_offer_da > 0 &&
                           load_known() && (int64_t)in->meas_a_da + in->meas_b_da > spare;

    for (int i = 0; i < CONN_COUNT; i++) {
        conn_t *c = &conns[i];
        for (int k = 0; k < LONG_REST_COUNT; k++) {
            c->rest_age[k] = tick_up(c->rest_age[k], REST_WINDOW_TICKS);
        }
        const bool overused = update_overuse(c, cin[i].meas_da, home_over);
        update_conn(c, &cin[i], overused);
        c->prev_start = cin[i].start;  /* 8번 */
        c->prev_stop = cin[i].stop;
    }
    if (conns[CONN_A].requested || conns[CONN_B].requested) {
        same_request = conns[CONN_A].requested && conns[CONN_B].requested;
    }
    update_together(cin, spare);

    const int32_t shared = shared_offer(cin, spare);
    int32_t offer[CONN_COUNT] = { 0 };
    for (int i = 0; i < CONN_COUNT; i++) {
        conn_t *c = &conns[i];
        if (c->state != ST_ORDERED && c->state != ST_RESTING) {
            c->refill_ticks = 0;  /* 대기를 마쳤거나 요청이 취소됨 */
        }
        if (c->state == ST_CHARGING) {
            c->was_full = false;
            offer[i] = shared;
            update_grace(c, &conns[CONN_COUNT - 1 - i], shared);
        }
        c->last_offer_da = offer[i];
    }

    out->relay_a = (offer[CONN_A] > 0) ? 1 : 0;
    out->offer_a_da = offer[CONN_A];
    out->lamp_a = lamp_of(conns[CONN_A].state);
    out->relay_b = (offer[CONN_B] > 0) ? 1 : 0;
    out->offer_b_da = offer[CONN_B];
    out->lamp_b = lamp_of(conns[CONN_B].state);
}

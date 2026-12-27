#include "controller.h"

/* 충전 제어기. 절 번호는 requirements.md의 절이다. 전류 단위는 0.1A, 1주기는 100ms. */

#define CONNECTORS         2   /* 0이 A, 1이 B */

#define CABLE_MIN_DA      60
#define CABLE_MAX_DA     320
#define ROOM_MIN_DA       60   /* 집 여유가 이보다 작으면 쉰다 (나누는 커넥터 수와 관계없음) */
#define OVER_MARGIN_DA    10   /* 정확히 이만큼 많은 것까지는 허용 */
#define OVER_MAX_CYCLES   50   /* 5초. 이를 넘는 주기에 끊는다 */
#define LOWERED_CYCLES    50   /* 5초. 전류를 낮춘 뒤 이때까지는 바로 끊지 않는다 */
#define MEAS_MAX_DA      400   /* 측정값의 합을 볼 때만 이 범위로 자른다 */
#define WAIT_CYCLES      600   /* 60초 */
#define JOIN_CYCLES       10   /* 1초. 하던 쪽을 낮추고 새 쪽을 붙이기까지 */
#define ROOM_CYCLES      100   /* 10초. 쉬다가 다시 시작하려면 여유가 이만큼 이어져야 한다 */
#define REST_WINDOW_CYCLES 36000 /* 1시간. 이 안에 세 번째로 쉬면 길게 쉰다 */
#define LONG_REST_CYCLES  3000 /* 5분. 길게 쉴 때 쉬기 시작한 때부터 지나야 하는 시간 */
#define RAMP_DA            1   /* 한 주기에 올리는 폭 (1초에 1.0A) */

#define LIMIT_MIN_DA     100
#define LIMIT_MAX_DA    1000
#define LIMIT_DEFAULT_DA 200   /* 한도 값이 범위 밖일 때 */
#define LOAD_MAX_DA     1000
#define LOAD_HOLD_CYCLES 600   /* 60초. 사용량이 비정상일 때 마지막 정상값을 쓰는 기간 */

enum { CAR_NONE = 0, CAR_NOT_READY = 1, CAR_REQUEST = 2, CAR_FULL = 3 };
enum { LAMP_WAIT = 4 };

/* 4절의 상태. ST_WAITING까지는 값이 표시등 값과 같다. */
typedef enum {
    ST_EMPTY = 0,
    ST_PLUGGED = 1,
    ST_CHARGING = 2,
    ST_DONE = 3,
    ST_WAITING = 4,  /* 차 기다림: 차의 준비를 기다린다 (60초까지) */
    ST_RESTING,      /* 여유 기다림: 집 여유가 생기기를 기다린다 (제한 없음) */
    ST_JOINING,      /* 붙이기 기다림: 다른 쪽을 낮추고 1초를 기다린다 */
    ST_READY         /* 붙을 차례: 5절 1단계의 중간 결과. 2단계 뒤에는 남지 않는다 */
} state_t;

/* 커넥터 하나의 입력 */
typedef struct {
    int32_t car;
    int32_t start_btn;
    int32_t stop_btn;
    int32_t cable_da;
    int32_t meas_da;
} conn_in_t;

/* 커넥터 하나의 기억 */
typedef struct {
    state_t state;
    int32_t prev_start_valid;
    int32_t offer_da;        /* 직전 주기의 출력. 0이면 릴레이가 떨어져 있었다 */
    int32_t over_cycles;
    int32_t wait_cycles;
    int32_t join_cycles;
    int32_t join_from_rest;  /* 붙이기 기다림에 여유 기다림에서 왔으면 1 (쉼이 이어지는 중) */
    int32_t room_cycles;     /* 쉬는 동안 여유가 이어진 주기 수 */
    /* 가장 최근과 그 앞에 쉬기 시작한 뒤로 지난 주기 수. WINDOW + 1에서 멈춘다 (= 1시간 안에 없음). */
    int32_t rest_age;
    int32_t older_rest_age;
    int32_t long_rest;       /* 이번에 쉬는 것이 1시간 안에 세 번째 이상이면 1 */
} conn_t;

static conn_t conns[CONNECTORS];
static int32_t last_load_da;    /* 마지막 정상 사용량 */
static int32_t bad_load_cycles; /* HOLD를 넘으면 쓸 수 있는 사용량이 없다 */
static int32_t lowered_age;     /* 충전을 이어 가며 전류를 낮춘 뒤로 지난 주기 수. CYCLES + 1에서 멈춘다 */

void ctrl_init(void)
{
    static const conn_t initial = {
        .state = ST_EMPTY,
        .prev_start_valid = 1,  /* 켜질 때 이미 눌린 버튼은 시작 요청이 아니다 */
        .rest_age = REST_WINDOW_CYCLES + 1,
        .older_rest_age = REST_WINDOW_CYCLES + 1
    };

    for (int i = 0; i < CONNECTORS; i++) {
        conns[i] = initial;
    }
    last_load_da = 0;
    bad_load_cycles = LOAD_HOLD_CYCLES + 1;
    lowered_age = LOWERED_CYCLES + 1;
}

static int32_t min_da(int32_t a, int32_t b)
{
    return (a < b) ? a : b;
}

/* 집 여유 (3절). 매 주기 한 번 부른다. 음수일 수 있다. */
static int32_t update_room_da(const ctrl_in_t *in)
{
    int32_t limit_da = in->home_limit_da;

    if (limit_da < LIMIT_MIN_DA || limit_da > LIMIT_MAX_DA) {
        limit_da = LIMIT_DEFAULT_DA;
    }
    if (in->home_load_da >= 0 && in->home_load_da <= LOAD_MAX_DA) {
        last_load_da = in->home_load_da;
        bad_load_cycles = 0;
    } else if (bad_load_cycles <= LOAD_HOLD_CYCLES) {
        bad_load_cycles++;
    }
    return (bad_load_cycles <= LOAD_HOLD_CYCLES) ? limit_da - last_load_da : 0;
}

/* 둘이 나눌 때의 몫 (4절) */
static int32_t half_share_da(const conn_in_t ci[CONNECTORS], int32_t room_da)
{
    return min_da(min_da(ci[0].cable_da, ci[1].cable_da), room_da / 2);
}

/* 5절 1단계의 1~4번 줄: 상태와 관계없이 끝나는 경우. 해당하면 1을 돌려주고 *next를 정한다. */
static int ends_anyway(const conn_in_t *ci, state_t *next)
{
    if (ci->car < CAR_NOT_READY || ci->car > CAR_FULL) {
        *next = ST_EMPTY;
    } else if (ci->car == CAR_FULL) {
        *next = ST_DONE;
    } else if (ci->stop_btn != 0 || ci->cable_da < CABLE_MIN_DA || ci->cable_da > CABLE_MAX_DA) {
        *next = ST_PLUGGED;
    } else {
        return 0;
    }
    return 1;
}

/* 6절: 이번 측정값은 직전 주기 출력의 결과이다. */
static int is_over(const conn_t *c, const conn_in_t *ci)
{
    return c->offer_da > 0 && ci->meas_da > c->offer_da + OVER_MARGIN_DA;
}

/* 6절 "바로 끊기"의 조건 중 두 커넥터에 공통인 것 (초과 여부만 커넥터마다 본다) */
static int instant_trip_armed(const conn_in_t ci[CONNECTORS], int32_t room_da)
{
    int32_t meas_sum_da = 0;

    for (int i = 0; i < CONNECTORS; i++) {
        state_t ignored;
        if (conns[i].state != ST_CHARGING || ci[i].car != CAR_REQUEST || ends_anyway(&ci[i], &ignored)) {
            return 0;
        }
        if (ci[i].meas_da > 0) {
            meas_sum_da += min_da(ci[i].meas_da, MEAS_MAX_DA);
        }
    }
    if (lowered_age <= LOWERED_CYCLES || half_share_da(ci, room_da) < conns[0].offer_da) {
        return 0; /* 막 낮추었거나 이번 주기에 낮춘다. 충전 중인 둘의 offer_da는 같다. */
    }
    return meas_sum_da > room_da;
}

static state_t begin_rest(conn_t *c)
{
    c->room_cycles = 0;
    c->long_rest = (c->older_rest_age <= REST_WINDOW_CYCLES);
    c->older_rest_age = c->rest_age;
    c->rest_age = 0;
    return ST_RESTING;
}

/* 5절 1단계. 위에서부터 처음 맞는 줄만 적용한다. ST_CHARGING은 "충전 중 유지"를 뜻한다. */
static state_t next_state(conn_t *c, const conn_in_t *ci, int start_request, int has_room, int tripped)
{
    const int requesting = (ci->car == CAR_REQUEST);
    state_t next;

    if (ends_anyway(ci, &next)) {
        return next;
    }

    /* 여기부터 car는 1 또는 2 */
    if (c->state == ST_CHARGING) {
        if (!requesting || tripped) {
            return ST_PLUGGED;
        }
        return has_room ? ST_CHARGING : begin_rest(c);
    }
    if (c->state == ST_RESTING || (c->state == ST_JOINING && c->join_from_rest)) {
        /* 쉬는 동안 시작 버튼을 새로 누르면 충전 요청을 취소한다. */
        if (start_request) {
            return ST_PLUGGED;
        }
        /* 차가 잠시 준비 안 됨이어도 여유는 계속 센다. */
        if (!has_room) {
            c->room_cycles = 0;
        } else if (c->room_cycles < ROOM_CYCLES) {
            c->room_cycles++;
        }
        /* 붙이기 기다림에 온 쉬던 차는 이미 조건을 채웠으므로 여유만 이어지면 계속 만족한다. */
        if (!requesting || c->room_cycles < ROOM_CYCLES ||
            (c->long_rest && c->rest_age < LONG_REST_CYCLES)) {
            return ST_RESTING;
        }
        return ST_READY;
    }
    if (c->state == ST_JOINING) {
        if (!requesting) {
            c->wait_cycles = 0;
            return ST_WAITING;
        }
        return has_room ? ST_READY : begin_rest(c);
    }
    if (start_request) {
        if (requesting) {
            return has_room ? ST_READY : begin_rest(c);
        }
        c->wait_cycles = 0;
        return ST_WAITING;
    }
    if (c->state == ST_WAITING) {
        c->wait_cycles++;
        if (requesting) {
            return has_room ? ST_READY : begin_rest(c);
        }
        return (c->wait_cycles >= WAIT_CYCLES) ? ST_PLUGGED : ST_WAITING;
    }
    return ST_PLUGGED;
}

/* 5절 2단계: 붙을 차례인 커넥터를 바로 붙일지, 하던 쪽을 낮추고 1초 기다릴지 정한다. */
static state_t join(conn_t *c, state_t other_next)
{
    if (other_next != ST_CHARGING) {
        return ST_CHARGING;
    }
    if (c->state == ST_JOINING) {
        c->join_cycles++;
    } else {
        c->join_cycles = 0;
        c->join_from_rest = (c->state == ST_RESTING);
    }
    return (c->join_cycles >= JOIN_CYCLES) ? ST_CHARGING : ST_JOINING;
}

/* 내주는 전류 (4절): 충전 중인 커넥터가 모두 내는 같은 값. conns는 아직 직전 주기의 것이다. */
static int32_t common_offer_da(const conn_in_t ci[CONNECTORS], const state_t next[CONNECTORS],
                               int32_t room_da)
{
    int32_t offer_da = room_da;
    int sharers = 0;

    for (int i = 0; i < CONNECTORS; i++) {
        if (next[i] == ST_CHARGING || next[i] == ST_JOINING) {
            sharers++;
            offer_da = min_da(ci[i].cable_da, room_da);
        }
    }
    if (sharers == CONNECTORS) {
        offer_da = half_share_da(ci, room_da);
    }
    /* 이어 온 커넥터가 있으면 올릴 때는 천천히 */
    for (int i = 0; i < CONNECTORS; i++) {
        if (conns[i].state == ST_CHARGING && next[i] == ST_CHARGING) {
            offer_da = min_da(offer_da, conns[i].offer_da + RAMP_DA);
        }
    }
    return offer_da;
}

void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    const conn_in_t ci[CONNECTORS] = {
        { in->car_a, in->start_btn_a, in->stop_btn_a, in->cable_a_da, in->meas_a_da },
        { in->car_b, in->start_btn_b, in->stop_btn_b, in->cable_b_da, in->meas_b_da }
    };
    const int32_t room_da = update_room_da(in);
    const int has_room = (room_da >= ROOM_MIN_DA);
    state_t staged[CONNECTORS];
    state_t next[CONNECTORS];
    int32_t lamp[CONNECTORS];

    if (lowered_age <= LOWERED_CYCLES) {
        lowered_age++;
    }
    const int armed = instant_trip_armed(ci, room_da);

    /* 1단계: 커넥터마다 따로 */
    for (int i = 0; i < CONNECTORS; i++) {
        conn_t *c = &conns[i];

        /* 시작 요청 (3절): 상태와 관계없이 매 주기 갱신한다. */
        const int32_t start_valid = (ci[i].start_btn == 1 && ci[i].stop_btn == 0);
        const int start_request = (start_valid && !c->prev_start_valid);
        c->prev_start_valid = start_valid;

        /* 과전류 (6절) */
        const int over = is_over(c, &ci[i]);
        c->over_cycles = over ? c->over_cycles + 1 : 0;
        const int tripped = (c->over_cycles > OVER_MAX_CYCLES) || (over && armed);

        /* 쉬기 시작한 뒤로 지난 시간: 상태와 관계없이 매 주기 센다. */
        if (c->rest_age <= REST_WINDOW_CYCLES) {
            c->rest_age++;
        }
        if (c->older_rest_age <= REST_WINDOW_CYCLES) {
            c->older_rest_age++;
        }

        staged[i] = next_state(c, &ci[i], start_request, has_room, tripped);
    }

    /* 2단계: 두 커넥터의 1단계 결과만 보고 붙인다. */
    for (int i = 0; i < CONNECTORS; i++) {
        next[i] = (staged[i] == ST_READY) ? join(&conns[i], staged[1 - i]) : staged[i];
    }

    const int32_t offer_da = common_offer_da(ci, next, room_da);

    for (int i = 0; i < CONNECTORS; i++) {
        conn_t *c = &conns[i];

        if (c->state == ST_CHARGING && next[i] == ST_CHARGING && offer_da < c->offer_da) {
            lowered_age = 0;
        }
        c->state = next[i];
        c->offer_da = (next[i] == ST_CHARGING) ? offer_da : 0;
        lamp[i] = (next[i] == ST_RESTING || next[i] == ST_JOINING) ? LAMP_WAIT : (int32_t)next[i];
    }

    out->relay_a = (conns[0].state == ST_CHARGING);
    out->offer_a_da = conns[0].offer_da;
    out->lamp_a = lamp[0];
    out->relay_b = (conns[1].state == ST_CHARGING);
    out->offer_b_da = conns[1].offer_da;
    out->lamp_b = lamp[1];
}

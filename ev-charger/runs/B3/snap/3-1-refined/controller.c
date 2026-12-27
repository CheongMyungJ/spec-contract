/* 충전 제어기 (커넥터 1개). 규칙 번호(R1~R15)와 "5절"은 requirements.md를 가리킨다. */
#include "controller.h"

#define CAR_NONE       0
#define CAR_DEMAND     2
#define CAR_FULL       3

#define OFFER_MIN_DA   60    /* 6A: 이보다 낮게는 충전하지 않는다 (R2, R3, R12) */
#define OFFER_MAX_DA   320   /* controller.h의 출력 상한 (R1) */
#define OVER_MARGIN_DA 10    /* 1.0A: 이만큼까지는 초과가 아니다 (R4) */
#define OVER_TICKS     50    /* 5.0초까지는 충전을 계속한다 (R4) */
#define REQUEST_TICKS  600   /* 60.0초까지는 시작 요청이 유효하다 (R10) */
#define RAMP_DA        1     /* 한 주기에 0.1A = 1초에 1.0A (R1) */

#define LIMIT_MIN_DA   100   /* 집 한도가 이 범위 밖이면 LIMIT_SUBST_DA로 본다 (R15) */
#define LIMIT_MAX_DA   1000
#define LIMIT_SUBST_DA 200
#define LOAD_MAX_DA    1000  /* 집 부하의 정상 범위는 0~1000 (R11) */
#define LOAD_HOLD_TICKS 600  /* 60.0초까지는 마지막 정상값을 쓴다 (R11) */

#define RESUME_TICKS   100   /* 여유가 10.0초 이어지면 이어서 한다 (R12) */
#define LONG_REST_TICKS 3000 /* 긴 쉼은 5분도 지나야 한다 (R12) */
#define REST_WINDOW_TICKS 36000 /* 1시간 안에 세 번째면 긴 쉼 (R14) */

/* ST_RESTING 말고는 값이 lamp_a 출력과 같다 (2절). */
typedef enum {
    ST_NONE     = 0,
    ST_PLUGGED  = 1,
    ST_CHARGING = 2,
    ST_DONE     = 3,
    ST_WAITING  = 4,
    ST_RESTING  = 5          /* 쉼. lamp_a로는 4를 내보낸다 */
} state_t;

/* 이번 주기의 집 여유 전류 (3절) */
typedef struct {
    int32_t da;              /* 집 한도 - 집 부하. known이 0이면 뜻이 없다 */
    int     known;
    int     can_start;       /* "여유 있음": 이번 주기의 부하가 정상이고 6A 이상 */
} spare_t;

static state_t state;
static int     prev_start;
static int     prev_stop;
static int32_t prev_offer_da;
static int32_t over_count;   /* 이어진 초과 주기의 수. 처음 나타난 주기(0초)가 1 */
static int32_t wait_ticks;   /* 시작 요청이 생긴 뒤 지난 주기 수 */

/* 아래의 지난 주기 수는 상한에서 멈추므로 오래 켜 두어도 넘치지 않는다. */
static int32_t load_da;      /* 마지막 정상 집 부하 */
static int32_t load_age;     /* 그 값이 들어온 뒤 지난 주기 수. 상한이면 쓸 수 없음 */
static int32_t rest_age;     /* 같은 차의 마지막 쉼이 시작된 뒤 지난 주기 수 */
static int32_t rest_age2;    /* 같은 차의 그 전 쉼이 시작된 뒤 지난 주기 수 */
static int     rest_long;    /* 지금의 쉼이 긴 쉼인지 (R14) */
static int32_t spare_count;  /* 쉬는 중 "여유 있음"이 이어진 주기의 수. 첫 주기(0초)가 1 */

static void age_tick(int32_t *age, int32_t max)
{
    if (*age <= max) {
        ++*age;
    }
}

static void forget_rests(void)
{
    rest_age = REST_WINDOW_TICKS + 1;
    rest_age2 = REST_WINDOW_TICKS + 1;
}

void ctrl_init(void)
{
    state = ST_NONE;
    prev_start = 1;          /* 전원이 들어올 때 눌려 있던 시작은 새로 누른 것이 아니다 (R7) */
    prev_stop = 0;
    prev_offer_da = 0;
    over_count = 0;
    wait_ticks = 0;
    load_da = 0;
    load_age = LOAD_HOLD_TICKS + 1;   /* 정상값이 아직 없음 (R11) */
    forget_rests();
    rest_long = 0;
    spare_count = 0;
}

/* R11, R15. 상태와 관계없이 매 주기 한 번 부른다. */
static spare_t read_spare(const ctrl_in_t *in)
{
    const int load_ok = in->home_load_da >= 0 && in->home_load_da <= LOAD_MAX_DA;
    const int limit_ok = in->home_limit_da >= LIMIT_MIN_DA && in->home_limit_da <= LIMIT_MAX_DA;
    spare_t spare;

    if (load_ok) {
        load_da = in->home_load_da;
        load_age = 0;
    } else {
        age_tick(&load_age, LOAD_HOLD_TICKS);
    }
    spare.da = (limit_ok ? in->home_limit_da : LIMIT_SUBST_DA) - load_da;
    spare.known = load_age <= LOAD_HOLD_TICKS;
    spare.can_start = load_ok && spare.da >= OFFER_MIN_DA;
    return spare;
}

/* R12, R14. 다른 상태에서 쉼으로 바뀌는 주기에만 부른다. */
static state_t begin_rest(void)
{
    rest_long = rest_age2 <= REST_WINDOW_TICKS;
    rest_age2 = rest_age;
    rest_age = 0;
    spare_count = 0;         /* 쉼에 들어가는 주기는 언제나 "여유 있음"이 아니다 */
    return ST_RESTING;
}

/* R12. 직전 상태가 쉼인 주기에만 부른다. */
static state_t continue_rest(int ready, int can_start)
{
    if (can_start) {
        age_tick(&spare_count, RESUME_TICKS);
    } else {
        spare_count = 0;
    }
    if (ready && spare_count > RESUME_TICKS && (!rest_long || rest_age >= LONG_REST_TICKS)) {
        return ST_CHARGING;
    }
    return ST_RESTING;
}

/* 5절 순서 7, 8. 유효한 시작 요청이 있을 때. */
static state_t try_start(int ready, int can_start)
{
    if (!ready) {
        return ST_WAITING;
    }
    return can_start ? ST_CHARGING : begin_rest();
}

/* R4. 직전 상태가 충전 중인 주기에만 부른다. 끊어야 하면 1. */
static int overcurrent_trip(int32_t meas_da)
{
    if (meas_da > prev_offer_da + OVER_MARGIN_DA) {
        over_count++;
    } else {
        over_count = 0;
    }
    return over_count > OVER_TICKS + 1;
}

/* 5절의 표. 위에서부터 처음 맞는 줄로 정한다. */
static state_t next_state(const ctrl_in_t *in, const spare_t *spare, int stop, int request)
{
    const int ready = in->car_a == CAR_DEMAND && in->cable_a_da >= OFFER_MIN_DA;

    if (in->car_a <= CAR_NONE || in->car_a > CAR_FULL) {
        return ST_NONE;
    }
    if (in->car_a == CAR_FULL) {
        return ST_DONE;
    }
    if (stop) {
        return ST_PLUGGED;
    }
    if (state == ST_CHARGING) {
        if (overcurrent_trip(in->meas_a_da)) {
            return ST_PLUGGED;
        }
        if (!ready) {
            return ST_PLUGGED;
        }
        return spare->known && spare->da >= OFFER_MIN_DA ? ST_CHARGING : begin_rest();
    }
    if (state == ST_RESTING) {
        if (request) {
            /* 쉬는 중에 시작을 누르면 요청을 취소한다. 버그 신고에 따른 것으로,
             * "효과가 없다"고 한 requirements.md 5절보다 우선한다. */
            return ST_PLUGGED;
        }
        return continue_rest(ready, spare->can_start);
    }
    if (request) {
        wait_ticks = 0;
        return try_start(ready, spare->can_start);
    }
    if (state == ST_WAITING && ++wait_ticks <= REQUEST_TICKS) {
        return try_start(ready, spare->can_start);
    }
    return ST_PLUGGED;
}

static int32_t min_da(int32_t a, int32_t b)
{
    return a < b ? a : b;
}

void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    const int start = in->start_btn_a == 1;
    const int stop = in->stop_btn_a != 0;   /* 이상한 값이면 끊는 쪽으로 */
    /* R5: 새로 누름, 또는 시작을 누른 채 정지를 뗌 */
    const int request = start && !stop && (!prev_start || prev_stop);
    const spare_t spare = read_spare(in);
    const state_t prev_state = state;
    int32_t offer_da = 0;

    age_tick(&rest_age, REST_WINDOW_TICKS);
    age_tick(&rest_age2, REST_WINDOW_TICKS);

    state = next_state(in, &spare, stop, request);
    if (state == ST_NONE) {
        forget_rests();      /* 차가 바뀔 수 있다 (R14) */
    }
    if (state == ST_CHARGING) {
        offer_da = min_da(min_da(in->cable_a_da, OFFER_MAX_DA), spare.da);
        if (prev_state == ST_CHARGING) {
            /* 줄일 때는 바로, 올릴 때는 천천히 (R1) */
            offer_da = min_da(offer_da, prev_offer_da + RAMP_DA);
        }
    } else {
        over_count = 0;
    }

    prev_start = start;
    prev_stop = stop;
    prev_offer_da = offer_da;

    out->relay_a = state == ST_CHARGING;
    out->offer_a_da = offer_da;
    out->lamp_a = state == ST_RESTING ? (int32_t)ST_WAITING : (int32_t)state;
}

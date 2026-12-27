/* 충전 제어기 (커넥터 A). 동작 기준은 requirements.md, 주석의 "n번"은 그 5절의 처리 순서.
 * 이후 버그 신고로 바뀐 두 가지는 문서보다 우선한다:
 *   - 충전 중 집의 여유가 늘면 한꺼번에 올리지 않고 1초에 1.0A씩 올린다.
 *   - 쉬는 동안 시작 버튼을 새로 누르면 충전 요청을 취소한다. */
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

enum { CAR_NONE = 0, CAR_NOT_READY = 1, CAR_REQUEST = 2, CAR_FULL = 3 };

typedef enum {
    ST_EMPTY,     /* 차 없음 */
    ST_PLUGGED,   /* 꽂힘 */
    ST_CHARGING,  /* 충전 중 */
    ST_DONE,      /* 완료 */
    ST_WAITING,   /* 기다림: 차의 준비를 기다림 */
    ST_RESTING    /* 쉼: 집의 여유를 기다림 */
} state_t;

static state_t state;
static bool    prev_start;     /* 지난 주기에 시작 버튼이 눌려 있었는가 */
static bool    restart_armed;  /* 재시작 표시 (R11) */
static int32_t wait_ticks;     /* 시작 요청 뒤 지난 주기 수 */
static int32_t over_ticks;     /* 끊김 없이 이어진 초과 주기 수 (첫 초과 주기가 1) */
static int32_t home_cap_da;    /* 집의 여유에 따른 상한. 충전 중에는 천천히만 오른다 */
static int32_t last_offer_da;  /* 직전 주기에 내보낸 전류. 0이면 충전 중이 아니었음 */

/* 아래의 지난 시간은 모두 필요한 만큼만 세고 멈추므로 오래 켜 두어도 넘치지 않는다. */
static int32_t load_da;        /* 집 사용량의 마지막 정상값 */
static int32_t load_age;       /* 그 뒤 지난 주기 수. LOAD_HOLD_TICKS를 넘으면 쓸 수 없음 */
static int32_t good_ticks;     /* 쉬는 동안 여유가 끊김 없이 이어진 주기 수 (첫 주기가 1) */
static int32_t rest_ticks;     /* 쉬기 시작한 뒤 지난 주기 수 */
static bool    long_rest;      /* 이번 쉼이 긴 쉼인가 */
/* 쉰 기록: 여유가 모자라 충전을 쉰 뒤 지난 주기 수. [0]이 가장 최근이고,
 * REST_WINDOW_TICKS를 넘은 값은 기록이 없는 것과 같다. */
static int32_t rest_age[LONG_REST_COUNT];

/* limit보다 하나 큰 값에서 멈추는 증가 */
static int32_t tick_up(int32_t ticks, int32_t limit)
{
    return (ticks <= limit) ? ticks + 1 : ticks;
}

static void clear_rest_history(void)
{
    for (int i = 0; i < LONG_REST_COUNT; i++) {
        rest_age[i] = REST_WINDOW_TICKS + 1;
    }
}

void ctrl_init(void)
{
    state = ST_EMPTY;
    prev_start = true;  /* 전원이 들어오기 전부터 누르고 있던 시작은 무시한다 */
    restart_armed = false;
    wait_ticks = 0;
    over_ticks = 0;
    home_cap_da = 0;
    last_offer_da = 0;
    load_da = 0;
    load_age = LOAD_HOLD_TICKS + 1;  /* 정상값을 받은 적 없음 */
    good_ticks = 0;
    rest_ticks = 0;
    long_rest = false;
    clear_rest_history();
}

/* 0번: 센서의 마지막 정상값을 갱신하고 이번 주기의 여유를 구한다. 음수일 수 있다. */
static int32_t update_spare(const ctrl_in_t *in)
{
    if (in->home_load_da >= LOAD_MIN_DA && in->home_load_da <= LOAD_MAX_DA) {
        load_da = in->home_load_da;
        load_age = 0;
    } else {
        load_age = tick_up(load_age, LOAD_HOLD_TICKS);
    }
    if (load_age > LOAD_HOLD_TICKS) {
        return 0;
    }

    const bool limit_ok = in->home_limit_da >= LIMIT_MIN_DA && in->home_limit_da <= LIMIT_MAX_DA;
    return (limit_ok ? in->home_limit_da : LIMIT_DEFAULT_DA) - load_da;
}

/* "쉼"으로 들어간다. 긴 쉼인지는 여기서 한 번만 정한다 (4절). */
static void enter_rest(bool from_charging)
{
    if (from_charging && load_age <= LOAD_HOLD_TICKS) {  /* 센서 이상으로 쉰 것은 세지 않는다 */
        for (int i = LONG_REST_COUNT - 1; i > 0; i--) {
            rest_age[i] = rest_age[i - 1];
        }
        rest_age[0] = 0;
    }
    long_rest = from_charging && rest_age[LONG_REST_COUNT - 1] <= REST_WINDOW_TICKS;
    good_ticks = 0;
    rest_ticks = 0;
    state = ST_RESTING;
}

/* 1~6번: 이번 주기의 입력으로 상태를 정한다. */
static void update_state(const ctrl_in_t *in, bool start, int32_t spare)
{
    /* 1, 2번 */
    if (in->car_a != CAR_NOT_READY && in->car_a != CAR_REQUEST) {
        restart_armed = false;
        if (in->car_a == CAR_FULL) {
            state = ST_DONE;
        } else {
            state = ST_EMPTY;
            clear_rest_history();  /* 다음에 꽂히는 차는 다른 차로 본다 */
        }
        return;
    }

    /* 3번 */
    if (state == ST_EMPTY || state == ST_DONE) {
        state = ST_PLUGGED;
    }

    /* 4번: 충전을 멈춘 경우에만 재시작을 기억하고, 시작을 떼면 잊는다 */
    if (in->stop_btn_a != 0) {
        if (state == ST_CHARGING) {
            restart_armed = true;
        }
        if (!start) {
            restart_armed = false;
        }
        state = ST_PLUGGED;
        return;
    }

    /* 5번 */
    const bool request = start && (!prev_start || restart_armed);
    restart_armed = false;
    if (state == ST_RESTING && request) {
        state = ST_PLUGGED;  /* 쉬는 중에 누른 시작은 취소이다. 다시 충전하려면 또 눌러야 한다 */
        return;
    }
    if (state == ST_WAITING) {
        wait_ticks++;
    } else if (state == ST_PLUGGED && request) {
        state = ST_WAITING;
        wait_ticks = 0;
    }

    /* 6번 */
    const bool enough = spare >= OFFER_MIN_DA;
    if (state == ST_PLUGGED) {
        return;
    }
    if (in->cable_a_da < OFFER_MIN_DA) {
        state = ST_PLUGGED;
    } else if (state == ST_WAITING) {
        if (wait_ticks > WAIT_LIMIT_TICKS) {
            state = ST_PLUGGED;
        } else if (in->car_a == CAR_REQUEST) {
            if (enough) {
                state = ST_CHARGING;
            } else {
                enter_rest(false);
            }
        }
    } else if (state == ST_CHARGING) {
        if (in->car_a == CAR_NOT_READY || over_ticks > OVER_LIMIT_TICKS + 1) {
            state = ST_PLUGGED;
        } else if (!enough) {
            enter_rest(true);
        }
    } else {  /* ST_RESTING. 여유의 첫 주기가 0초이므로 good_ticks는 하나 더 많다 */
        rest_ticks = tick_up(rest_ticks, LONG_REST_TICKS);
        good_ticks = enough ? tick_up(good_ticks, RESUME_TICKS) : 0;
        if (in->car_a == CAR_REQUEST && good_ticks > RESUME_TICKS &&
            (!long_rest || rest_ticks >= LONG_REST_TICKS)) {
            state = ST_CHARGING;
        }
    }
}

/* 3절의 표시등 값 */
static int32_t lamp_of(state_t s)
{
    switch (s) {
    case ST_PLUGGED:  return 1;
    case ST_CHARGING: return 2;
    case ST_DONE:     return 3;
    case ST_WAITING:
    case ST_RESTING:  return 4;
    case ST_EMPTY:
    default:          return 0;
    }
}

void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    const bool start = (in->start_btn_a != 0);
    const int32_t spare = update_spare(in);

    for (int i = 0; i < LONG_REST_COUNT; i++) {
        rest_age[i] = tick_up(rest_age[i], REST_WINDOW_TICKS);
    }

    /* 측정값은 직전에 내준 전류의 결과이므로 직전 출력과 비교한다 (4절) */
    if (last_offer_da > 0 && in->meas_a_da > last_offer_da + OVER_MARGIN_DA) {
        over_ticks++;
    } else {
        over_ticks = 0;
    }

    update_state(in, start, spare);
    prev_start = start;  /* 7번 */

    int32_t offer = 0;
    if (state == ST_CHARGING) {
        /* 여유가 줄면 바로 낮추고, 충전 중에 늘면 조금씩 올린다.
         * 충전을 시작하거나 잇는 주기에는 바로 여유까지 준다. */
        int32_t cap = (spare < OFFER_MAX_DA) ? spare : OFFER_MAX_DA;
        if (last_offer_da > 0 && cap > home_cap_da + RISE_STEP_DA) {
            cap = home_cap_da + RISE_STEP_DA;
        }
        home_cap_da = cap;
        offer = (in->cable_a_da < cap) ? in->cable_a_da : cap;
    }
    last_offer_da = offer;

    out->relay_a = (state == ST_CHARGING) ? 1 : 0;
    out->offer_a_da = offer;
    out->lamp_a = lamp_of(state);
}

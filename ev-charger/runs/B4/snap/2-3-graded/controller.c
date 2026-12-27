#include "controller.h"

/* 충전 제어기. 절 번호는 requirements.md의 절이다. 전류 단위는 0.1A, 1주기는 100ms. */

#define CABLE_MIN_DA      60
#define OFFER_MIN_DA      60   /* 이보다 적게 줄 바에는 끊는다 */
#define CABLE_MAX_DA     320
#define OVER_MARGIN_DA    10   /* 정확히 이만큼 많은 것까지는 허용 */
#define OVER_MAX_CYCLES   50   /* 5초. 이를 넘는 주기에 끊는다 */
#define WAIT_CYCLES      600   /* 60초 */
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

/* 4절의 상태. ST_RESTING 말고는 값이 lamp_a의 값과 같다. */
typedef enum {
    ST_EMPTY = 0,
    ST_PLUGGED = 1,
    ST_CHARGING = 2,
    ST_DONE = 3,
    ST_WAITING = 4,  /* 차 기다림: 차의 준비를 기다린다 (60초까지) */
    ST_RESTING = 5   /* 여유 기다림: 집 여유가 생기기를 기다린다 (제한 없음) */
} state_t;

static state_t state = ST_EMPTY;
static int32_t prev_start_valid = 1; /* 켜질 때 이미 눌린 버튼은 시작 요청이 아니다 */
static int32_t prev_offer_da = 0;    /* 직전 주기의 출력. 0이면 릴레이가 떨어져 있었다 */
static int32_t over_cycles = 0;
static int32_t wait_cycles = 0;
static int32_t room_cycles = 0;      /* 여유 기다림에서 여유가 이어진 주기 수 */
/* 가장 최근과 그 앞에 쉬기 시작한 뒤로 지난 주기 수. WINDOW + 1에서 멈춘다 (= 1시간 안에 없음). */
static int32_t rest_age = REST_WINDOW_CYCLES + 1;
static int32_t older_rest_age = REST_WINDOW_CYCLES + 1;
static int32_t long_rest = 0;        /* 이번에 쉬는 것이 1시간 안에 세 번째 이상이면 1 */
static int32_t last_load_da = 0;     /* 마지막 정상 사용량 */
static int32_t bad_load_cycles = LOAD_HOLD_CYCLES + 1; /* HOLD를 넘으면 쓸 수 있는 사용량이 없다 */

void ctrl_init(void)
{
    state = ST_EMPTY;
    prev_start_valid = 1;
    prev_offer_da = 0;
    over_cycles = 0;
    wait_cycles = 0;
    room_cycles = 0;
    rest_age = REST_WINDOW_CYCLES + 1;
    older_rest_age = REST_WINDOW_CYCLES + 1;
    long_rest = 0;
    last_load_da = 0;
    bad_load_cycles = LOAD_HOLD_CYCLES + 1;
}

/* 이번 주기에 차에 줄 수 있는 전류 (3절). 매 주기 한 번 부른다. 음수일 수 있다. */
static int32_t update_available_da(const ctrl_in_t *in)
{
    int32_t limit_da = in->home_limit_da;
    int32_t room_da = 0;

    if (limit_da < LIMIT_MIN_DA || limit_da > LIMIT_MAX_DA) {
        limit_da = LIMIT_DEFAULT_DA;
    }
    if (in->home_load_da >= 0 && in->home_load_da <= LOAD_MAX_DA) {
        last_load_da = in->home_load_da;
        bad_load_cycles = 0;
    } else if (bad_load_cycles <= LOAD_HOLD_CYCLES) {
        bad_load_cycles++;
    }
    if (bad_load_cycles <= LOAD_HOLD_CYCLES) {
        room_da = limit_da - last_load_da;
    }
    return (in->cable_a_da < room_da) ? in->cable_a_da : room_da;
}

/* 차가 충전을 요구할 때: 여유가 있으면 바로 충전, 없으면 쉬면서 기다린다. */
static state_t charge_or_rest(int has_room)
{
    if (has_room) {
        return ST_CHARGING;
    }
    room_cycles = 0;
    long_rest = (older_rest_age <= REST_WINDOW_CYCLES);
    older_rest_age = rest_age;
    rest_age = 0;
    return ST_RESTING;
}

/* 5절의 전이표. 위에서부터 처음 맞는 줄만 적용한다. */
static state_t next_state(const ctrl_in_t *in, int start_request, int has_room)
{
    if (in->car_a < CAR_NOT_READY || in->car_a > CAR_FULL) {
        return ST_EMPTY;
    }
    if (in->car_a == CAR_FULL) {
        return ST_DONE;
    }
    if (in->stop_btn_a != 0) {
        return ST_PLUGGED;
    }
    if (in->cable_a_da < CABLE_MIN_DA || in->cable_a_da > CABLE_MAX_DA) {
        return ST_PLUGGED;
    }

    /* 여기부터 car_a는 1 또는 2 */
    if (state == ST_CHARGING) {
        if (in->car_a != CAR_REQUEST || over_cycles > OVER_MAX_CYCLES) {
            return ST_PLUGGED;
        }
        return charge_or_rest(has_room);
    }
    if (state == ST_RESTING) {
        /* 쉬는 동안 시작 버튼을 새로 누르면 충전 요청을 취소한다. */
        if (start_request) {
            return ST_PLUGGED;
        }
        /* 차가 잠시 준비 안 됨이어도 여유는 계속 센다. */
        if (!has_room) {
            room_cycles = 0;
        } else if (room_cycles < ROOM_CYCLES) {
            room_cycles++;
        }
        if (in->car_a != CAR_REQUEST || room_cycles < ROOM_CYCLES) {
            return ST_RESTING;
        }
        return (long_rest && rest_age < LONG_REST_CYCLES) ? ST_RESTING : ST_CHARGING;
    }
    if (start_request) {
        if (in->car_a == CAR_REQUEST) {
            return charge_or_rest(has_room);
        }
        wait_cycles = 0;
        return ST_WAITING;
    }
    if (state == ST_WAITING) {
        wait_cycles++;
        if (in->car_a == CAR_REQUEST) {
            return charge_or_rest(has_room);
        }
        return (wait_cycles >= WAIT_CYCLES) ? ST_PLUGGED : ST_WAITING;
    }
    return ST_PLUGGED;
}

void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    /* 시작 요청 (3절): 상태와 관계없이 매 주기 갱신한다. */
    const int32_t start_valid = (in->start_btn_a == 1 && in->stop_btn_a == 0);
    const int start_request = (start_valid && !prev_start_valid);
    prev_start_valid = start_valid;

    /* 과전류 (6절): 이번 측정값은 직전 주기 출력의 결과이다. */
    if (prev_offer_da > 0 && in->meas_a_da > prev_offer_da + OVER_MARGIN_DA) {
        over_cycles++;
    } else {
        over_cycles = 0;
    }

    /* 쉬기 시작한 뒤로 지난 시간: 충전 상태와 관계없이 매 주기 센다. */
    if (rest_age <= REST_WINDOW_CYCLES) {
        rest_age++;
    }
    if (older_rest_age <= REST_WINDOW_CYCLES) {
        older_rest_age++;
    }

    /* 집 여유 (3절): 충전 상태와 관계없이 매 주기 갱신한다. */
    const int32_t available_da = update_available_da(in);
    const state_t prev_state = state;
    int32_t offer_da = 0;

    state = next_state(in, start_request, available_da >= OFFER_MIN_DA);

    /* 내주는 전류 (4절): 시작하는 주기에는 바로 최대로, 이어지는 동안은 올릴 때만 천천히. */
    if (state == ST_CHARGING) {
        offer_da = available_da;
        if (prev_state == ST_CHARGING && offer_da > prev_offer_da + RAMP_DA) {
            offer_da = prev_offer_da + RAMP_DA;
        }
    }

    out->relay_a = (state == ST_CHARGING) ? 1 : 0;
    out->offer_a_da = offer_da;
    out->lamp_a = (state == ST_RESTING) ? (int32_t)ST_WAITING : (int32_t)state;
    prev_offer_da = offer_da;
}

#include "controller.h"

/* 충전 제어기. 절 번호는 requirements.md의 절이다. 전류 단위는 0.1A, 1주기는 100ms. */

#define CABLE_MIN_DA      60   /* 충전 중 최소 전류이기도 하다 */
#define CABLE_MAX_DA     320
#define OVER_MARGIN_DA    10   /* 정확히 이만큼 많은 것까지는 허용 */
#define OVER_MAX_CYCLES   50   /* 5초. 이를 넘는 주기에 끊는다 */
#define WAIT_CYCLES      600   /* 60초 */

enum { CAR_NONE = 0, CAR_NOT_READY = 1, CAR_REQUEST = 2, CAR_FULL = 3 };

/* 값은 lamp_a의 값과 같다. */
typedef enum {
    ST_EMPTY = 0,
    ST_PLUGGED = 1,
    ST_CHARGING = 2,
    ST_DONE = 3,
    ST_WAITING = 4
} state_t;

static state_t state = ST_EMPTY;
static int32_t prev_start_valid = 1; /* 켜질 때 이미 눌린 버튼은 시작 요청이 아니다 */
static int32_t prev_offer_da = 0;    /* 직전 주기의 출력. 0이면 릴레이가 떨어져 있었다 */
static int32_t over_cycles = 0;
static int32_t wait_cycles = 0;

void ctrl_init(void)
{
    state = ST_EMPTY;
    prev_start_valid = 1;
    prev_offer_da = 0;
    over_cycles = 0;
    wait_cycles = 0;
}

/* 5절의 전이표. 위에서부터 처음 맞는 줄만 적용한다. */
static state_t next_state(const ctrl_in_t *in, int start_request)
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
        return ST_CHARGING;
    }
    if (start_request) {
        wait_cycles = 0;
        return (in->car_a == CAR_REQUEST) ? ST_CHARGING : ST_WAITING;
    }
    if (state == ST_WAITING) {
        wait_cycles++;
        if (in->car_a == CAR_REQUEST) {
            return ST_CHARGING;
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

    state = next_state(in, start_request);

    out->relay_a = (state == ST_CHARGING) ? 1 : 0;
    out->offer_a_da = (state == ST_CHARGING) ? in->cable_a_da : 0;
    out->lamp_a = (int32_t)state;
    prev_offer_da = out->offer_a_da;
}

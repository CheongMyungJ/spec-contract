/* 충전 제어기 (커넥터 A). 동작 기준은 requirements.md, 주석의 "n번"은 그 5절의 처리 순서. */
#include "controller.h"

#include <stdbool.h>

#define OFFER_MAX_DA      320  /* 내보내는 전류의 상한, 0.1A. 설치 장소 한도가 생기면 여기를 바꾼다 */
#define OFFER_MIN_DA       60  /* 이보다 낮게는 충전하지 않는다, 0.1A */
#define OVER_MARGIN_DA     10  /* 내준 전류보다 이만큼까지 더 쓰는 것은 괜찮다, 0.1A */
#define OVER_LIMIT_TICKS   50  /* 첫 초과 주기를 0으로 세어 여기까지 허용 (5초) */
#define WAIT_LIMIT_TICKS  600  /* 시작 요청 주기를 0으로 세어 여기까지 기다림 (60초) */

enum { CAR_NONE = 0, CAR_NOT_READY = 1, CAR_REQUEST = 2, CAR_FULL = 3 };

/* 값은 lamp_a의 값과 같다. */
typedef enum {
    ST_EMPTY    = 0,
    ST_PLUGGED  = 1,
    ST_CHARGING = 2,
    ST_DONE     = 3,
    ST_WAITING  = 4
} state_t;

static state_t state;
static bool    prev_start;     /* 지난 주기에 시작 버튼이 눌려 있었는가 */
static bool    restart_armed;  /* 재시작 표시 (R11) */
static int32_t wait_ticks;     /* 시작 요청 뒤 지난 주기 수 */
static int32_t over_ticks;     /* 끊김 없이 이어진 초과 주기 수 (첫 초과 주기가 1) */
static int32_t last_offer_da;  /* 직전 주기에 내보낸 전류. 0이면 충전 중이 아니었음 */

void ctrl_init(void)
{
    state = ST_EMPTY;
    prev_start = true;  /* 전원이 들어오기 전부터 누르고 있던 시작은 무시한다 */
    restart_armed = false;
    wait_ticks = 0;
    over_ticks = 0;
    last_offer_da = 0;
}

/* 1~6번: 이번 주기의 입력으로 상태를 정한다. */
static void update_state(const ctrl_in_t *in, bool start)
{
    /* 1, 2번 */
    if (in->car_a != CAR_NOT_READY && in->car_a != CAR_REQUEST) {
        state = (in->car_a == CAR_FULL) ? ST_DONE : ST_EMPTY;
        restart_armed = false;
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
    if (state == ST_WAITING) {
        wait_ticks++;
    } else if (state == ST_PLUGGED && request) {
        state = ST_WAITING;
        wait_ticks = 0;
    }

    /* 6번 */
    if (state == ST_WAITING) {
        if (in->cable_a_da < OFFER_MIN_DA || wait_ticks > WAIT_LIMIT_TICKS) {
            state = ST_PLUGGED;
        } else if (in->car_a == CAR_REQUEST) {
            state = ST_CHARGING;
        }
    } else if (state == ST_CHARGING) {
        if (in->cable_a_da < OFFER_MIN_DA || in->car_a == CAR_NOT_READY ||
            over_ticks > OVER_LIMIT_TICKS + 1) {
            state = ST_PLUGGED;
        }
    }
}

void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    const bool start = (in->start_btn_a != 0);

    /* 측정값은 직전에 내준 전류의 결과이므로 직전 출력과 비교한다 (4절) */
    if (last_offer_da > 0 && in->meas_a_da > last_offer_da + OVER_MARGIN_DA) {
        over_ticks++;
    } else {
        over_ticks = 0;
    }

    update_state(in, start);
    prev_start = start;  /* 7번 */

    int32_t offer = 0;
    if (state == ST_CHARGING) {
        offer = (in->cable_a_da < OFFER_MAX_DA) ? in->cable_a_da : OFFER_MAX_DA;
    }
    last_offer_da = offer;

    out->relay_a = (state == ST_CHARGING) ? 1 : 0;
    out->offer_a_da = offer;
    out->lamp_a = (int32_t)state;
}

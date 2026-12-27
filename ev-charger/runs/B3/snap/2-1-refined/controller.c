/* 충전 제어기 (커넥터 1개). 규칙 번호(R1~R10)와 "5절"은 requirements.md를 가리킨다. */
#include "controller.h"

#define CAR_NONE       0
#define CAR_DEMAND     2
#define CAR_FULL       3

#define OFFER_MIN_DA   60    /* 6A: 이보다 낮게는 충전하지 않는다 (R2, R3) */
#define OFFER_MAX_DA   320   /* controller.h의 출력 상한 (R1) */
#define OVER_MARGIN_DA 10    /* 1.0A: 이만큼까지는 초과가 아니다 (R4) */
#define OVER_TICKS     50    /* 5.0초까지는 충전을 계속한다 (R4) */
#define REQUEST_TICKS  600   /* 60.0초까지는 시작 요청이 유효하다 (R10) */

/* 값은 lamp_a 출력과 같다 (2절). */
typedef enum {
    ST_NONE     = 0,
    ST_PLUGGED  = 1,
    ST_CHARGING = 2,
    ST_DONE     = 3,
    ST_WAITING  = 4
} state_t;

static state_t state;
static int     prev_start;
static int     prev_stop;
static int32_t prev_offer_da;
static int32_t over_count;   /* 이어진 초과 주기의 수. 처음 나타난 주기(0초)가 1 */
static int32_t wait_ticks;   /* 시작 요청이 생긴 뒤 지난 주기 수 */

void ctrl_init(void)
{
    state = ST_NONE;
    prev_start = 1;          /* 전원이 들어올 때 눌려 있던 시작은 새로 누른 것이 아니다 (R7) */
    prev_stop = 0;
    prev_offer_da = 0;
    over_count = 0;
    wait_ticks = 0;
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
static state_t next_state(const ctrl_in_t *in, int stop, int request)
{
    const int can_charge = in->car_a == CAR_DEMAND && in->cable_a_da >= OFFER_MIN_DA;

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
        return can_charge ? ST_CHARGING : ST_PLUGGED;
    }
    if (request) {
        wait_ticks = 0;
        return can_charge ? ST_CHARGING : ST_WAITING;
    }
    if (state == ST_WAITING && ++wait_ticks <= REQUEST_TICKS) {
        return can_charge ? ST_CHARGING : ST_WAITING;
    }
    return ST_PLUGGED;
}

void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    const int start = in->start_btn_a == 1;
    const int stop = in->stop_btn_a != 0;   /* 이상한 값이면 끊는 쪽으로 */
    /* R5: 새로 누름, 또는 시작을 누른 채 정지를 뗌 */
    const int request = start && !stop && (!prev_start || prev_stop);
    int32_t offer_da = 0;

    state = next_state(in, stop, request);
    if (state == ST_CHARGING) {
        offer_da = in->cable_a_da < OFFER_MAX_DA ? in->cable_a_da : OFFER_MAX_DA;
    } else {
        over_count = 0;
    }

    prev_start = start;
    prev_stop = stop;
    prev_offer_da = offer_da;

    out->relay_a = state == ST_CHARGING;
    out->offer_a_da = offer_da;
    out->lamp_a = (int32_t)state;
}

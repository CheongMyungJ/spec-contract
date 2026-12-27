/* 충전 제어기. 규칙 번호(R1~R8, C1~C5)는 requirements.md의 번호이다. */
#include "controller.h"

#include <stdbool.h>

#define CAR_NOT_READY 1
#define CAR_REQUEST   2
#define CAR_FULL      3

#define CABLE_MIN_DA   60  /* 충전 중 최소 전류 6A이기도 하다 (C2) */
#define CABLE_MAX_DA   320
#define OVER_MARGIN_DA 10  /* 이 값까지는 초과 사용이 아니다 */

/* 100ms 주기 수. 정확히 이 값까지는 유지하고, 넘으면 끝낸다. */
#define WAIT_MAX_CYCLES 600u
#define OVER_MAX_CYCLES 50u

typedef enum {
    ST_NONE,
    ST_PLUGGED,
    ST_WAITING,
    ST_CHARGING,
    ST_DONE
} state_t;

static state_t  s_state;
static bool     s_prev_start;     /* 직전 주기에 시작 버튼이 눌려 있었음 */
static bool     s_restart;        /* 재시작 예약 */
static int32_t  s_prev_offer_da;  /* 직전 주기에 출력한 전류 */
static uint32_t s_wait_cycles;    /* 대기를 시작한 주기로부터 지난 주기 수 */
static uint32_t s_over_cycles;    /* 초과 사용이 끊김 없이 이어진 주기 수(처음 초과한 주기 포함) */

void ctrl_init(void)
{
    s_state = ST_NONE;
    s_prev_start = true;  /* 전원이 들어올 때 이미 눌린 버튼은 누름이 아니다 */
    s_restart = false;
    s_prev_offer_da = 0;
    s_wait_cycles = 0;
    s_over_cycles = 0;
}

static state_t begin_charging(void)
{
    s_over_cycles = 0;
    return ST_CHARGING;
}

/* R5 */
static state_t continue_charging(const ctrl_in_t *in)
{
    if (in->car_a == CAR_NOT_READY) {
        return ST_PLUGGED;
    }
    if (in->meas_a_da > s_prev_offer_da + OVER_MARGIN_DA) {
        s_over_cycles++;
    } else {
        s_over_cycles = 0;
    }
    /* 처음 초과한 주기가 0초이므로 경과 주기 수는 s_over_cycles - 1 */
    return (s_over_cycles > OVER_MAX_CYCLES + 1u) ? ST_PLUGGED : ST_CHARGING;
}

/* R7 */
static state_t continue_waiting(const ctrl_in_t *in)
{
    s_wait_cycles++;
    if (s_wait_cycles > WAIT_MAX_CYCLES) {
        return ST_PLUGGED;
    }
    return (in->car_a == CAR_REQUEST) ? begin_charging() : ST_WAITING;
}

/* 규칙을 위에서부터 검사해 처음 해당하는 하나만 적용한다. */
static state_t decide(const ctrl_in_t *in, bool start)
{
    const bool start_edge = start && !s_prev_start;
    const bool restart = s_restart && start;

    /* 정지가 눌린 동안(R3)에만 예약이 다음 주기로 이어진다.
     * R5, R7, R8에 이를 때는 예약이 있을 수 없으므로 먼저 지워도 된다. */
    s_restart = false;

    if (in->car_a < CAR_NOT_READY || in->car_a > CAR_FULL) {  /* R1 */
        return ST_NONE;
    }
    if (in->car_a == CAR_FULL) {  /* R2 */
        return ST_DONE;
    }
    if (in->stop_btn_a != 0) {  /* R3 */
        const bool stopped_now = s_state == ST_CHARGING || s_state == ST_WAITING;
        s_restart = restart || (stopped_now && start && s_prev_start);
        return ST_PLUGGED;
    }
    if (in->cable_a_da < CABLE_MIN_DA || in->cable_a_da > CABLE_MAX_DA) {  /* R4 */
        return ST_PLUGGED;
    }
    if (s_state == ST_CHARGING) {
        return continue_charging(in);
    }
    if (start_edge || restart) {  /* R6 */
        if (in->car_a == CAR_REQUEST) {
            return begin_charging();
        }
        s_wait_cycles = 0;
        return ST_WAITING;
    }
    if (s_state == ST_WAITING) {
        return continue_waiting(in);
    }
    return ST_PLUGGED;  /* R8 */
}

void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    const bool start = in->start_btn_a == 1;

    s_state = decide(in, start);
    s_prev_start = start;

    out->relay_a = 0;
    out->offer_a_da = 0;
    switch (s_state) {
    case ST_CHARGING:
        out->relay_a = 1;
        out->offer_a_da = in->cable_a_da;  /* R4를 지났으므로 60~320 */
        out->lamp_a = 2;
        break;
    case ST_PLUGGED:
        out->lamp_a = 1;
        break;
    case ST_WAITING:
        out->lamp_a = 4;
        break;
    case ST_DONE:
        out->lamp_a = 3;
        break;
    case ST_NONE:
    default:
        out->lamp_a = 0;
        break;
    }
    s_prev_offer_da = out->offer_a_da;
}

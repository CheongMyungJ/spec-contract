/* 충전 제어기. 절/표 번호는 requirements.md를 가리킨다. */
#include "controller.h"

#include <stdbool.h>

enum { CAR_NOT_READY = 1, CAR_REQUEST = 2, CAR_FULL = 3 };
enum { LAMP_OFF = 0, LAMP_PLUGGED = 1, LAMP_CHARGING = 2, LAMP_DONE = 3, LAMP_WAITING = 4 };

#define CABLE_MIN_DA     60
#define CABLE_MAX_DA     320
#define OVER_MARGIN_DA   10   /* 이만큼까지는 초과가 아님 */
#define OVER_LIMIT_TICKS 50u  /* 5.0초까지 유지, 그 다음 호출에서 끊음 */
#define WAIT_LIMIT_TICKS 600u /* 60.0초까지 유효, 그 다음 호출에서 취소 */

typedef enum { ST_IDLE, ST_WAIT, ST_CHARGE, ST_DONE } state_t;

static state_t  state;
static bool     prev_start;
static bool     prev_stop;
static bool     resume_armed; /* 정지를 떼면 재시작할 조건이 유지되고 있음 (4절 나) */
static bool     over_active;
static uint32_t over_ticks;   /* 초과가 처음 나타난 호출부터 지난 호출 수 */
static uint32_t wait_ticks;   /* 시작 신호가 있던 호출부터 지난 호출 수 */
static int32_t  last_offer_da;

void ctrl_init(void)
{
    state = ST_IDLE;
    prev_start = true; /* 전원이 들어올 때부터 눌린 버튼은 새로 눌러야 한다 */
    prev_stop = false;
    resume_armed = false;
    over_active = false;
    over_ticks = 0;
    wait_ticks = 0;
    last_offer_da = 0;
}

/* 초과 전류가 5초 넘게 이어졌으면 true (6.1절) */
static bool overcurrent_expired(int32_t meas_da)
{
    if (state != ST_CHARGE || meas_da <= last_offer_da + OVER_MARGIN_DA) {
        over_active = false;
        return false;
    }
    if (!over_active) {
        over_active = true;
        over_ticks = 0;
    } else {
        over_ticks++;
    }
    return over_ticks > OVER_LIMIT_TICKS;
}

/* 이번 호출에 시작 신호가 있으면 true (4절). 직전 버튼 값도 여기서 갱신한다. */
static bool start_signal(bool start, bool stop, bool resume_allowed)
{
    bool pressed = start && !prev_start;

    if (stop && !prev_stop) {
        resume_armed = prev_start && (state == ST_CHARGE || state == ST_WAIT);
    }
    if (!start || !resume_allowed) {
        resume_armed = false;
    }

    bool resumed = resume_armed && !stop;
    if (!stop) {
        resume_armed = false;
    }

    prev_start = start;
    prev_stop = stop;
    return pressed || resumed;
}

void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    const int32_t car = in->car_a;
    const int32_t cable = in->cable_a_da;
    const bool stop = in->stop_btn_a != 0;
    const bool plugged = car == CAR_NOT_READY || car == CAR_REQUEST || car == CAR_FULL;
    const bool cable_ok = cable >= CABLE_MIN_DA && cable <= CABLE_MAX_DA;

    /* 기록은 어느 줄이 적용되든 매 호출 갱신해야 하므로 먼저 구한다. */
    const bool over = overcurrent_expired(in->meas_a_da);
    const bool start = start_signal(in->start_btn_a != 0, stop,
                                    plugged && car != CAR_FULL && cable_ok);
    const state_t ready_state = (car == CAR_REQUEST) ? ST_CHARGE : ST_WAIT;

    if (state == ST_WAIT) {
        wait_ticks++;
    }

    /* 5절의 표. 처음 맞는 줄 하나만 적용한다. */
    if (!plugged) {
        state = ST_IDLE;
    } else if (car == CAR_FULL) {
        state = ST_DONE;
    } else if (stop || !cable_ok) {
        state = ST_IDLE;
    } else if (state == ST_CHARGE) {
        if (car != CAR_REQUEST || over) {
            state = ST_IDLE;
        }
    } else if (start) {
        state = ready_state;
        wait_ticks = 0;
    } else if (state == ST_WAIT && wait_ticks <= WAIT_LIMIT_TICKS) {
        state = ready_state;
    } else {
        state = ST_IDLE;
    }

    out->relay_a = 0;
    out->offer_a_da = 0;
    switch (state) {
    case ST_CHARGE:
        out->relay_a = 1;
        out->offer_a_da = cable;
        out->lamp_a = LAMP_CHARGING;
        break;
    case ST_WAIT:
        out->lamp_a = LAMP_WAITING;
        break;
    case ST_DONE:
        out->lamp_a = LAMP_DONE;
        break;
    case ST_IDLE:
    default:
        out->lamp_a = plugged ? LAMP_PLUGGED : LAMP_OFF;
        break;
    }
    last_offer_da = out->offer_a_da;
}

/* 전기차 충전기 제어기 (커넥터 1개). 요구사항: spec/docs/specs/EVC-CON.md */
#include "controller.h"
#include <stdbool.h>

enum { CAR_NONE = 0, CAR_NOT_READY = 1, CAR_REQUEST = 2, CAR_FULL = 3 };
enum { LAMP_DARK = 0, LAMP_PLUGGED = 1, LAMP_CHARGING = 2, LAMP_DONE = 3, LAMP_WAITING = 4 };

#define OVER_MARGIN_DA    10   /* 내준 전류보다 1.0A 넘게 많으면 과전류 */
#define OVER_LIMIT_STEPS  50   /* 5초. 이를 넘긴 주기에 끊는다 */
#define WAIT_LIMIT_STEPS  600  /* 60초. 이를 넘긴 주기에 신청을 취소한다 */

/* 모두 직전 주기가 끝났을 때의 값 */
typedef struct {
    bool session;       /* 충전 신청이 살아 있다 */
    bool relay;         /* 릴레이가 붙어 있다 */
    bool start_held;    /* 시작 버튼이 눌려 있었다 */
    bool stopped;       /* 충전 중에 정지로 멈췄고 정지 버튼이 아직 눌려 있다 */
    int32_t offer_da;   /* 내준 전류 */
    int32_t over_count; /* 과전류가 이어진 주기 수 */
    int32_t wait_count; /* 시작한 뒤 기다린 주기 수 */
} state_t;

/* 전원이 들어올 때 이미 눌려 있던 시작 버튼은 시작이 아니므로 start_held는 참으로 둔다. */
static const state_t INITIAL = { .start_held = true };
static state_t s = { .start_held = true };

/* limit을 넘긴 뒤에는 더 세지 않는다 (넘침 방지). */
static int32_t count_up(int32_t count, int32_t limit)
{
    return count > limit ? count : count + 1;
}

void ctrl_init(void)
{
    s = INITIAL;
}

void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    const state_t prev = s;
    const bool start = in->start_btn_a != 0;
    const bool stop = in->stop_btn_a != 0;
    const bool can_charge = in->car_a == CAR_NOT_READY || in->car_a == CAR_REQUEST;

    /* 새로 눌렀거나, 충전 중에 정지로 멈췄다가 시작 버튼이 눌린 채 정지 버튼을 뗐다. */
    const bool start_press = start && !stop && (!prev.start_held || prev.stopped);

    /* EVC-006 */
    const bool over = prev.relay && in->meas_a_da > prev.offer_da + OVER_MARGIN_DA;
    s.over_count = over ? count_up(prev.over_count, OVER_LIMIT_STEPS) : 0;
    const bool over_trip = s.over_count > OVER_LIMIT_STEPS;

    /* EVC-021 */
    const bool waiting = prev.session && !prev.relay && !start_press;
    s.wait_count = waiting ? count_up(prev.wait_count, WAIT_LIMIT_STEPS) : 0;
    const bool wait_over = s.wait_count > WAIT_LIMIT_STEPS;

    /* EVC-002~005, 007, 020, 022: 끝내는 조건이 시작보다 우선한다.
     * 단, 차가 멈춘 바로 그 주기에 새로 시작했으면 새 신청으로 받는다. */
    const bool car_paused = prev.relay && in->car_a == CAR_NOT_READY && !start_press;
    s.session = (prev.session || start_press)
             && can_charge && !stop && !over_trip && !wait_over && !car_paused;

    /* EVC-010~013, 019 */
    s.relay = s.session && in->car_a == CAR_REQUEST;
    s.offer_da = s.relay ? in->cable_a_da : 0;

    /* EVC-023, 001 */
    s.stopped = stop && can_charge && (prev.stopped || (prev.relay && !over_trip));
    s.start_held = start;

    out->relay_a = s.relay ? 1 : 0;
    out->offer_a_da = s.offer_da;

    /* EVC-014~018 */
    if (in->car_a == CAR_FULL) {
        out->lamp_a = LAMP_DONE;
    } else if (!can_charge) {
        out->lamp_a = LAMP_DARK;
    } else if (s.relay) {
        out->lamp_a = LAMP_CHARGING;
    } else if (s.session) {
        out->lamp_a = LAMP_WAITING;
    } else {
        out->lamp_a = LAMP_PLUGGED;
    }
}

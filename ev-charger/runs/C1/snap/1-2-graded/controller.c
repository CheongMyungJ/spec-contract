/* 커넥터 하나의 충전 제어. 요구사항: spec/docs/specs/EVC-CHG.md (CHG-xxx) */
#include "controller.h"

#include <stdbool.h>

enum { CAR_NONE = 0, CAR_NOT_READY = 1, CAR_REQUEST = 2, CAR_FULL = 3 };
enum { LAMP_DARK = 0, LAMP_PLUGGED = 1, LAMP_CHARGING = 2, LAMP_DONE = 3, LAMP_WAITING = 4 };

#define STEP_MS         100
#define WAIT_LIMIT_MS   60000 /* 차가 준비되기를 기다리는 시간 */
#define OVER_LIMIT_MS   5000  /* 초과 전류를 봐주는 시간. 넘으면 끊는다 */
#define OVER_MARGIN_DA  10    /* 허용 전류보다 이만큼까지 많은 것은 괜찮다 */

/* 다음 주기까지 기억하는 값. 이름은 spec/docs/dictionary.md와 같다. */
typedef struct {
    bool relay;
    int32_t offer_da;
    int32_t lamp;
    bool pending;         /* 차가 준비되기를 기다리는 시작 요청이 있음 */
    int32_t wait_ms;      /* 그 요청을 받은 뒤 흐른 시간 */
    int32_t over_ms;      /* 초과 전류가 끊이지 않고 이어진 시간 */
    bool start_held;      /* 직전 주기의 버튼 값 */
    bool stop_held;
    bool hold_live;       /* 누르고 있는 시작을 정지를 떼는 순간 쓸 수 있음 */
    bool need_press;      /* 초과 전류나 준비 안 됨으로 끊겨, 정지를 뗀 뒤 새로 눌러야 함 */
} state_t;

/* CHG-016. start_held가 참이라 전원이 들어올 때 눌려 있던 시작은 새로 누른 것이 아니다.
 * ctrl_init 전에 ctrl_step이 불려도 같은 상태이도록 정적 초깃값으로도 쓴다. */
#define STATE_INIT { .lamp = LAMP_DARK, .start_held = true }

static state_t s = STATE_INIT;

void ctrl_init(void)
{
    static const state_t init = STATE_INIT;
    s = init;
}

static int32_t lamp_for(int32_t car, bool relay, bool pending, int32_t prev_lamp)
{
    switch (car) {
    case CAR_FULL:
        return LAMP_DONE;                                   /* CHG-011 */
    case CAR_REQUEST:
        return relay ? LAMP_CHARGING : LAMP_PLUGGED;        /* CHG-012, 027 */
    case CAR_NOT_READY:
        if (pending) {
            return LAMP_WAITING;                            /* CHG-013 */
        }
        return prev_lamp == LAMP_DONE ? LAMP_DONE : LAMP_PLUGGED; /* CHG-014, 015 */
    default:
        return LAMP_DARK;                                   /* CHG-010 */
    }
}

void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    const state_t p = s; /* 직전 주기의 값 */
    const int32_t car = in->car_a;
    const bool start = in->start_btn_a != 0;
    const bool stop = in->stop_btn_a != 0;
    const bool not_ready = car == CAR_NOT_READY;
    const bool plugged_not_full = not_ready || car == CAR_REQUEST;

    /* 초과 전류 (CHG-025, 026). 측정값은 직전 주기에 허용한 전류와 견준다. */
    const bool over_draw = p.relay && in->meas_a_da > p.offer_da + OVER_MARGIN_DA;
    s.over_ms = over_draw ? p.over_ms + STEP_MS : 0;
    const bool over_cut = s.over_ms > OVER_LIMIT_MS;

    /* 시작 요청: 새로 눌렀거나, 정지로 멈춘 뒤 계속 누른 채 정지를 막 떼었다. */
    const bool start_press = start && !p.start_held;
    const bool start_req = start && !stop && !over_cut &&
                           (start_press || (p.stop_held && p.hold_live));

    /* 정지 버튼이 아닌 까닭으로 이번 주기에 끝났는지. 정지가 함께 눌려 있어도 같다. */
    const bool wait_due = p.pending && p.wait_ms + STEP_MS >= WAIT_LIMIT_MS;
    const bool cut_other = over_cut || (not_ready && p.relay && !start_req);
    const bool ended_other = cut_other || (not_ready && wait_due && !start_req);

    /* 릴레이와 허용 전류 (CHG-001, 003~009, 017, 018) */
    s.relay = car == CAR_REQUEST && !stop && !over_cut &&
              (start_req || p.relay || p.pending);
    s.offer_da = s.relay ? in->cable_a_da : 0;

    /* 준비되지 않은 차의 시작 요청 기억 (CHG-003, 020~024) */
    s.pending = not_ready && !stop && (start_req || (p.pending && !wait_due));
    s.wait_ms = (s.pending && !start_req) ? p.wait_ms + STEP_MS : 0;

    /* 누르고 있는 시작을 정지를 떼는 순간 쓸 수 있는지 (CHG-028, 029) */
    const bool usable_press = start_press && !(stop && p.need_press);
    s.hold_live = start && plugged_not_full && !ended_other &&
                  (usable_press || p.hold_live);

    /* 새로 눌러야 하는 상태 (CHG-030~032) */
    if (cut_other) {
        s.need_press = true;
    } else if (start_req || !plugged_not_full) {
        s.need_press = false;
    }

    s.lamp = lamp_for(car, s.relay, s.pending, p.lamp);
    s.start_held = start; /* CHG-002 */
    s.stop_held = stop;   /* CHG-019 */

    out->relay_a = s.relay ? 1 : 0;
    out->offer_a_da = s.offer_da;
    out->lamp_a = s.lamp;
}

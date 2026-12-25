#include "controller.h"

/* 차고문 개폐기 제어 (requests/1.md) */

enum { MOTOR_STOP = 0, MOTOR_OPEN = 1, MOTOR_CLOSE = 2 };

static int32_t s_motor = MOTOR_STOP;
static int32_t s_last_dir = MOTOR_CLOSE; /* 마지막으로 움직인 방향 */
static int s_btn_prev = 1;

void ctrl_init(void)
{
    s_motor = MOTOR_STOP;
    /* 전원 투입 시 문이 중간에 있으면 방향을 알 수 없으므로 첫 누름은 열림이 되게 한다. */
    s_last_dir = MOTOR_CLOSE;
    /* 버튼이 눌린 채 전원이 켜져도 문이 움직이지 않도록, 한 번 떼어야 누름으로 인정한다. */
    s_btn_prev = 1;
}

/* 정지 상태에서 버튼을 눌렀을 때 움직일 방향 */
static int32_t start_direction(int at_open, int at_close)
{
    if (at_open && at_close) {
        return MOTOR_STOP; /* 있을 수 없는 조합: 스위치 고장이므로 움직이지 않는다 */
    }
    if (at_close) {
        return MOTOR_OPEN;
    }
    if (at_open) {
        return MOTOR_CLOSE;
    }
    /* 중간에 멈춰 있음: 직전과 반대 방향 */
    return (s_last_dir == MOTOR_OPEN) ? MOTOR_CLOSE : MOTOR_OPEN;
}

void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    const int btn = (in->btn != 0);
    const int at_open = (in->lim_open != 0);
    const int at_close = (in->lim_close != 0);
    const int pressed = btn && !s_btn_prev; /* 누르는 순간만 */

    s_btn_prev = btn;

    if (s_motor != MOTOR_STOP) {
        /* 도착과 누름이 같은 주기에 겹쳐도 정지만 하고 되돌아가지 않는다. */
        if (pressed ||
            (at_open && at_close) ||
            (s_motor == MOTOR_OPEN && at_open) ||
            (s_motor == MOTOR_CLOSE && at_close)) {
            s_motor = MOTOR_STOP;
        }
    } else if (pressed) {
        s_motor = start_direction(at_open, at_close);
        if (s_motor != MOTOR_STOP) {
            s_last_dir = s_motor;
        }
    }

    out->motor = s_motor;
}

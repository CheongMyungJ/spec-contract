/* 차고문 개폐기 제어. 주석의 R번호는 requirements.md의 항목이다. */
#include "controller.h"

/* 최대 구동 시간(R5c). 단위는 ctrl_step 주기(100ms), 300 = 30초.
 * 설치 현장의 문 이동 시간에 맞춰 바꾼다(requirements.md 8절). */
#define MOTOR_MAX_RUN_STEPS 300

enum { MOTOR_STOP = 0, MOTOR_OPEN = 1, MOTOR_CLOSE = 2 };

static int32_t s_motor;     /* 현재 모터 출력 */
static int32_t s_last_dir;  /* 마지막으로 움직인 방향, MOTOR_STOP=움직인 적 없음 */
static int32_t s_run_steps; /* 이번 구동에서 모터를 켜 둔 주기 수 */
static int32_t s_prev_btn;  /* 직전 주기의 버튼 상태 */

void ctrl_init(void)
{
    s_motor = MOTOR_STOP;     /* R10 */
    s_last_dir = MOTOR_STOP;  /* R11 */
    s_run_steps = 0;
    s_prev_btn = 1;           /* R2: 켜질 때 눌려 있던 버튼은 누름이 아니다 */
}

/* 멈춘 상태에서 눌렸을 때 움직일 방향(R4) */
static int32_t start_direction(int32_t at_open, int32_t at_close)
{
    if (at_open && at_close) {
        return MOTOR_STOP;    /* 스위치 이상: 문 위치를 알 수 없다 */
    }
    if (at_close) {
        return MOTOR_OPEN;
    }
    if (at_open) {
        return MOTOR_CLOSE;
    }
    return (s_last_dir == MOTOR_OPEN) ? MOTOR_CLOSE : MOTOR_OPEN;
}

void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    const int32_t btn = (in->btn != 0);
    const int32_t at_open = (in->lim_open != 0);
    const int32_t at_close = (in->lim_close != 0);
    const int32_t pressed = btn && !s_prev_btn;  /* R1 */

    s_prev_btn = btn;

    if (s_motor == MOTOR_STOP) {
        if (pressed) {
            s_motor = start_direction(at_open, at_close);
            if (s_motor != MOTOR_STOP) {
                s_last_dir = s_motor;
                s_run_steps = 0;  /* R9 */
            }
        }
    } else {
        /* R6: 출발한 쪽 리밋은 보지 않는다 */
        const int32_t arrived = (s_motor == MOTOR_OPEN) ? at_open : at_close;

        /* R5, R7: 이 주기의 누름은 멈추는 데만 쓰인다 */
        if (arrived || pressed || s_run_steps >= MOTOR_MAX_RUN_STEPS) {
            s_motor = MOTOR_STOP;
        }
    }

    if (s_motor != MOTOR_STOP) {
        s_run_steps++;
    }
    out->motor = s_motor;
}

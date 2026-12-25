/* 차고문 개폐기 제어. 요구사항: spec/docs/specs/DOOR.md (주석의 번호는 DOOR-xxx) */
#include "controller.h"

#define MOTOR_STOP  0
#define MOTOR_OPEN  1
#define MOTOR_CLOSE 2

/* 한 방향으로 쉬지 않고 구동할 수 있는 최대 주기 수. 300 x 100ms = 30초.
 * 측정값이 아닌 임시 값이다(D-001). 실제 문의 이동 시간을 재서 맞출 것. */
#define RUN_LIMIT 300

/* 경고음 길이. 10 x 100ms = 1초 (023) */
#define BUZZ_TIME 10

static int32_t motor = MOTOR_STOP;    /* 직전 주기의 출력 */
static int32_t last_dir = MOTOR_STOP; /* 마지막 구동 방향. MOTOR_STOP이면 구동한 적 없음 */
static int32_t run_count = 0;         /* 같은 방향으로 연속 구동한 주기 수 */
static int32_t btn_prev = 1;          /* 켜질 때 이미 눌린 버튼은 새 누름이 아니다 (019) */
static int32_t buzz_left = 0;         /* 경고음을 울릴 남은 주기 수. 이번 주기 포함 */

void ctrl_init(void)
{
    motor = MOTOR_STOP;
    last_dir = MOTOR_STOP;
    run_count = 0;
    btn_prev = 1;
    buzz_left = 0;
}

/* 멈춘 문을 새로 눌렀을 때 움직일 방향. 두 리밋이 함께 들어온 경우는 부르기 전에 걸러진다. */
static int32_t start_direction(int32_t lim_open, int32_t lim_close)
{
    if (lim_close) {
        return MOTOR_OPEN;                                      /* 001 */
    }
    if (lim_open) {
        return MOTOR_CLOSE;                                     /* 002 */
    }
    /* 중간: 직전과 반대 방향. 구동한 적이 없으면 연다 (003~005) */
    return (last_dir == MOTOR_OPEN) ? MOTOR_CLOSE : MOTOR_OPEN;
}

void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    const int32_t btn = (in->btn != 0);
    const int32_t lim_open = (in->lim_open != 0);
    const int32_t lim_close = (in->lim_close != 0);
    const int32_t beam = (in->beam_blocked != 0);
    const int32_t press = btn && !btn_prev;
    const int32_t motor_prev = motor;

    btn_prev = btn;                                             /* 019 */
    if (buzz_left > 0) {
        buzz_left--;                                            /* 024. 문의 움직임과 무관 */
    }

    if (lim_open && lim_close) {
        motor = MOTOR_STOP;                                     /* 009 */
    } else if (motor == MOTOR_STOP) {
        if (press) {
            motor = start_direction(lim_open, lim_close);
            if (motor == MOTOR_CLOSE && beam) {
                motor = MOTOR_STOP;                             /* 022 */
                buzz_left = BUZZ_TIME;                          /* 023 */
            }
        }                                                       /* 아니면 정지 유지 (011) */
    } else if (press                                            /* 006. 감지보다 앞선다 */
               || (motor == MOTOR_OPEN && lim_open)             /* 007 */
               || (motor == MOTOR_CLOSE && lim_close)) {        /* 008 */
        motor = MOTOR_STOP;
    } else if (motor == MOTOR_CLOSE && beam) {
        /* 제한 시간보다 앞선다. 아직 열린 끝이면 더 열 곳이 없으므로 멈춘다 */
        motor = lim_open ? MOTOR_STOP : MOTOR_OPEN;             /* 021, 020 */
    } else if (run_count >= RUN_LIMIT) {
        motor = MOTOR_STOP;                                     /* 010 */
    }                                                           /* 아니면 구동 유지 (012, 013) */

    if (motor == MOTOR_STOP) {
        run_count = 0;                                          /* 018. last_dir은 유지 (016) */
    } else {
        if (motor_prev != MOTOR_STOP && motor_prev != motor) {
            run_count = 0;                                      /* 026: 방향이 바뀌면 다시 1부터 */
        }
        run_count++;                                            /* 017 */
        last_dir = motor;                                       /* 014, 015 */
    }

    out->motor = motor;
    out->buzzer = (buzz_left > 0);                              /* 025 */
}

/* 차고문 개폐기 제어. 주석의 R번호는 requirements.md의 항목이다. */
#include "controller.h"

/* 최대 구동 시간(R5c). 단위는 ctrl_step 주기(100ms), 300 = 30초.
 * 여기까지는 정상이고 넘으면 고장이다(R34). 현장에서 늘리지 않는다(requirements.md 8절). */
#define MOTOR_MAX_RUN_STEPS 300

/* 고장을 풀기 위해 버튼을 누르고 있어야 하는 시간(R36). 단위는 ctrl_step 주기(100ms), 50 = 5초. */
#define FAULT_RESET_STEPS 50

/* 누름을 거절했을 때(R12 감지, R25 외출 잠금, R35 고장) 경고음 길이(R16). 단위는 ctrl_step 주기(100ms), 10 = 1초. */
#define BUZZER_STEPS 10

/* 자동 닫힘(R23). 단위는 ctrl_step 주기(100ms).
 * 완전히 열린 채 AUTO_CLOSE_WAIT_STEPS가 지나면 AUTO_CLOSE_WARN_STEPS 동안 예고하고 닫는다. */
#define AUTO_CLOSE_WAIT_STEPS 3000  /* 대기 5분 */
#define AUTO_CLOSE_WARN_STEPS 50    /* 예고 경고음 5초 */

/* 차고 조명(R33). 단위는 ctrl_step 주기(100ms). */
#define LIGHT_HOLD_STEPS 600        /* 문이 멈춘 뒤 켜 두는 시간 1분 */
#define LIGHT_BLINK_ON_STEPS 10     /* 예고 중 깜빡임: 켜는 시간 1초 */
#define LIGHT_BLINK_OFF_STEPS 10    /* 예고 중 깜빡임: 끄는 시간 1초 */

enum { MOTOR_STOP = 0, MOTOR_OPEN = 1, MOTOR_CLOSE = 2 };

static int32_t s_motor;     /* 현재 모터 출력 */
static int32_t s_last_dir;  /* 마지막으로 움직인 방향, MOTOR_STOP=움직인 적 없음 */
static int32_t s_run_steps; /* 이번 구동에서 모터를 켜 둔 주기 수 */
static int32_t s_prev_btn;  /* 직전 주기의 버튼 상태 */
static int32_t s_buzz_steps; /* 거절 경고음을 더 울릴 주기 수, 0=꺼짐 */
static int32_t s_open_steps; /* 직전 주기까지 이어진 열림 대기 주기 수(R20) */
static int32_t s_warning;    /* 직전 주기에 자동 닫힘 예고음을 울렸으면 1(R21) */
static int32_t s_light_steps; /* 멈춘 뒤 조명을 더 켜 둘 주기 수(R29), 0=꺼짐 */
static int32_t s_fault;      /* 고장 상태이면 1(R34) */
static int32_t s_reset_steps; /* 고장 상태에서 새로 누른 뒤 이어진 주기 수, 0=재고 있지 않음(R36) */

void ctrl_init(void)
{
    s_motor = MOTOR_STOP;     /* R10 */
    s_last_dir = MOTOR_STOP;  /* R11 */
    s_run_steps = 0;
    s_prev_btn = 1;           /* R2: 켜질 때 눌려 있던 버튼은 누름이 아니다 */
    s_buzz_steps = 0;         /* R10 */
    s_open_steps = 0;         /* R10 */
    s_warning = 0;
    s_light_steps = 0;        /* R10 */
    s_fault = 0;              /* R10 */
    s_reset_steps = 0;
}

/* 이번 주기부터 dir 방향으로 새로 움직이기 시작한다 */
static void start_motor(int32_t dir)
{
    s_motor = dir;
    s_last_dir = dir;
    s_run_steps = 0;          /* R9 */
    s_buzz_steps = 0;         /* R17 */
}

/* 최대 구동 시간을 넘어 멈추고 고장 상태가 된다(R34). 방향 기억은 그대로 둔다 */
static void enter_fault(void)
{
    s_motor = MOTOR_STOP;
    s_fault = 1;
    s_reset_steps = 0;        /* R36: 이미 눌려 있던 버튼은 세지 않는다 */
}

/* 고장 상태의 한 주기(R35, R36). 버튼은 고장을 푸는 데만 쓰인다 */
static void step_fault(int32_t btn, int32_t pressed)
{
    if (!btn) {
        s_reset_steps = 0;
    } else if (pressed) {
        s_buzz_steps = BUZZER_STEPS;
        s_reset_steps = 1;    /* 누른 주기가 0번째 */
    } else if (s_reset_steps > 0) {
        /* 이번 주기는 누른 뒤 s_reset_steps번째다 */
        if (s_reset_steps >= FAULT_RESET_STEPS) {
            s_fault = 0;
            s_reset_steps = 0;
        } else {
            s_reset_steps++;
        }
    }
}

/* 멈춘 상태에서 눌렸을 때 움직일 방향(R4). 외출 잠금 중의 열기 거절(R25)은 호출한 쪽에서 한다 */
static int32_t start_direction(int32_t at_open, int32_t at_close, int32_t locked)
{
    if (at_open && at_close) {
        return MOTOR_STOP;    /* 스위치 이상: 문 위치를 알 수 없다 */
    }
    if (at_close) {
        return MOTOR_OPEN;
    }
    if (at_open || locked) {
        return MOTOR_CLOSE;   /* R24: 잠금 중에는 중간에 멈춘 문도 닫기만 한다 */
    }
    return (s_last_dir == MOTOR_OPEN) ? MOTOR_CLOSE : MOTOR_OPEN;
}

/* 이번 주기의 모터와 예고 여부를 정한 뒤 조명을 정한다(R28의 순서대로).
 * warn_step은 예고 중일 때 예고 첫 주기를 0으로 센 번호다. */
static int32_t update_light(int32_t was_moving, int32_t was_warning, int32_t warn_step)
{
    if (s_motor != MOTOR_STOP) {
        s_light_steps = 0;    /* R29: 다음에 멈출 때 새로 잰다 */
        return 1;
    }
    if (s_warning) {          /* R30 */
        return warn_step % (LIGHT_BLINK_ON_STEPS + LIGHT_BLINK_OFF_STEPS) < LIGHT_BLINK_ON_STEPS;
    }
    if (was_warning) {
        s_light_steps = 0;    /* R31: 예고 취소. 다시 움직이거나 예고할 때까지 끈다 */
    } else if (was_moving) {
        s_light_steps = LIGHT_HOLD_STEPS;  /* R29: 멈춘 주기가 0번째 */
    }
    if (s_light_steps > 0) {
        s_light_steps--;
        return 1;
    }
    return 0;
}

void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    const int32_t btn = (in->btn != 0);
    const int32_t at_open = (in->lim_open != 0);
    const int32_t at_close = (in->lim_close != 0);
    const int32_t blocked = (in->beam_blocked != 0);
    const int32_t locked = (in->lock_sw != 0);   /* R27: 기억하지 않고 매 주기 읽는다 */
    const int32_t pressed = btn && !s_prev_btn;  /* R1 */

    /* R19: 모터가 멈춰 있을 때 열림 대기가 되는 입력 조건 */
    const int32_t open_clear = at_open && !at_close && !blocked;
    const int32_t was_warning = s_warning;
    const int32_t was_moving = (s_motor != MOTOR_STOP);
    int32_t warn_step = 0;

    s_prev_btn = btn;
    s_warning = 0;

    if (s_fault) {
        step_fault(btn, pressed);
    } else if (s_motor == MOTOR_STOP) {
        /* R21의 순서대로 판단한다 */
        if (was_warning && pressed) {
            s_open_steps = 0;  /* 자동 닫힘 취소: 이 주기부터 새로 센다 */
        } else if (pressed) {
            const int32_t dir = start_direction(at_open, at_close, locked);

            if ((dir == MOTOR_CLOSE && blocked) || (dir == MOTOR_OPEN && locked)) {
                /* R12: 감지 중 닫기 거절, R25: 잠금 중 열기 거절. 방향 기억은 그대로 */
                s_buzz_steps = BUZZER_STEPS;
            } else if (dir != MOTOR_STOP) {
                start_motor(dir);
            }
        } else if (open_clear) {
            /* 이번 주기는 열림 대기 s_open_steps번째(0부터)다 */
            if (s_open_steps >= AUTO_CLOSE_WAIT_STEPS + AUTO_CLOSE_WARN_STEPS) {
                start_motor(MOTOR_CLOSE);
            } else if (s_open_steps >= AUTO_CLOSE_WAIT_STEPS) {
                s_warning = 1;
                warn_step = s_open_steps - AUTO_CLOSE_WAIT_STEPS;
            }
        }
    } else {
        /* R6: 출발한 쪽 리밋은 보지 않는다 */
        const int32_t arrived = (s_motor == MOTOR_OPEN) ? at_open : at_close;
        /* R5c: 이번 주기는 움직이기 시작한 뒤 s_run_steps번째(0부터)다 */
        const int32_t overrun = (s_run_steps > MOTOR_MAX_RUN_STEPS);

        /* R8, R14의 순서대로 판단한다. R7: 누름은 멈추는 데만 쓰인다 */
        if (arrived) {
            s_motor = MOTOR_STOP;       /* 끝까지 갔으면 시간을 넘었어도 고장이 아니다 */
        } else if (s_motor == MOTOR_CLOSE && blocked && !at_open) {
            start_motor(MOTOR_OPEN);    /* 겹친 누름과 시간 초과보다 우선한다 */
        } else if (overrun) {
            enter_fault();
        } else if (pressed || (s_motor == MOTOR_CLOSE && blocked)) {
            s_motor = MOTOR_STOP;       /* 이미 열린 위치에서 감지되면 다시 열지 않고 멈춘다 */
        }
    }

    if (s_motor != MOTOR_STOP) {
        s_run_steps++;
    }
    /* R20: 이번 주기의 모터 출력까지 보고 열림 대기를 세거나 버린다 */
    if (s_motor == MOTOR_STOP && !s_fault && open_clear) {
        s_open_steps++;
    } else {
        s_open_steps = 0;
    }
    out->motor = s_motor;
    out->light = update_light(was_moving, was_warning, warn_step);
    out->fault_led = s_fault;  /* R37 */
    out->buzzer = (s_buzz_steps > 0 || s_warning);  /* R18 */
    if (s_buzz_steps > 0) {
        s_buzz_steps--;
    }
}

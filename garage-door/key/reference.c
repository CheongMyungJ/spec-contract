/*
 * 차고문 개폐기 제어 로직 - 기준 구현
 *
 * ctrl_step()은 100ms마다 한 번 불린다 (1틱 = 100ms).
 * CTRL_STAGE(1~6)까지의 요청만 반영해 컴파일된다.
 */
#include "controller.h"

#ifndef CTRL_STAGE
#define CTRL_STAGE 6
#endif

#define TICKS_PER_SEC 10

/* motor 출력값이자 이동 상태 */
enum { MOTOR_STOP = 0, MOTOR_OPEN = 1, MOTOR_CLOSE = 2 };

#if CTRL_STAGE >= 2
#define BEEP_TICKS (1 * TICKS_PER_SEC)
#endif

#if CTRL_STAGE >= 6
#define AUTO_WAIT_TICKS (300 * TICKS_PER_SEC)
#elif CTRL_STAGE >= 3
#define AUTO_WAIT_TICKS (180 * TICKS_PER_SEC)
#endif

#if CTRL_STAGE >= 3
#define AUTO_WARN_TICKS (5 * TICKS_PER_SEC)
#endif

#if CTRL_STAGE >= 5
#define LIGHT_HOLD_TICKS (60 * TICKS_PER_SEC)
#define BLINK_HALF_TICKS (1 * TICKS_PER_SEC)
#endif

#if CTRL_STAGE >= 6
#define RUN_LIMIT_TICKS (30 * TICKS_PER_SEC)
#define FAULT_CLEAR_TICKS (5 * TICKS_PER_SEC)
#endif

typedef struct {
    int32_t motor;       /* 현재 이동 상태 */
    int32_t last_dir;    /* 마지막으로 움직인 방향 */
    int32_t prev_btn;    /* 직전 틱의 버튼 값 */
#if CTRL_STAGE >= 2
    int32_t beep_left;   /* 거부 경고음의 남은 틱 */
#endif
#if CTRL_STAGE >= 3
    int32_t open_ticks;  /* 완전히 열린 채 멈춰 있던 틱 (경고 시간 포함) */
#endif
#if CTRL_STAGE >= 5
    int32_t light_left;  /* 멈춘 뒤 조명을 유지할 남은 틱 */
#endif
#if CTRL_STAGE >= 6
    int32_t run_ticks;   /* 같은 방향으로 연속해서 움직인 틱 */
    int32_t fault;       /* 1 = 고장 상태 */
    int32_t hold_ticks;  /* 고장 뒤 새로 누른 버튼의 유지 틱 */
#endif
} state_t;

static state_t s;

void ctrl_init(void)
{
    s.motor = MOTOR_STOP;
    /* 위치를 모르는 채 중간에서 켜지면 첫 버튼에 열리도록 한다. */
    s.last_dir = MOTOR_CLOSE;
    /* 전원을 켤 때 이미 눌려 있던 버튼은 새로 누른 것으로 보지 않는다. */
    s.prev_btn = 1;
#if CTRL_STAGE >= 2
    s.beep_left = 0;
#endif
#if CTRL_STAGE >= 3
    s.open_ticks = 0;
#endif
#if CTRL_STAGE >= 5
    s.light_left = 0;
#endif
#if CTRL_STAGE >= 6
    s.run_ticks = 0;
    s.fault = 0;
    s.hold_ticks = 0;
#endif
}

static void start_move(int32_t dir)
{
    s.motor = dir;
    s.last_dir = dir;
#if CTRL_STAGE >= 3
    s.open_ticks = 0;
#endif
#if CTRL_STAGE >= 6
    s.run_ticks = 0;
#endif
}

static void stop_move(void)
{
    s.motor = MOTOR_STOP;
}

#if CTRL_STAGE >= 2
/* 버튼을 받아들이지 않았음을 짧은 경고음으로 알린다. */
static void refuse_press(void)
{
    s.beep_left = BEEP_TICKS;
}
#endif

#if CTRL_STAGE >= 3
static int auto_warning_active(void)
{
    return s.motor == MOTOR_STOP && s.open_ticks >= AUTO_WAIT_TICKS;
}
#endif

/* 멈춰 있을 때 버튼을 누르면 어느 쪽으로 가야 하는지 정한다. */
static int32_t next_direction(const ctrl_in_t *in)
{
    if (in->lim_close) {
        return MOTOR_OPEN;
    }
    if (in->lim_open) {
        return MOTOR_CLOSE;
    }
#if CTRL_STAGE >= 4
    /* 잠금 중에는 중간에 선 문을 닫는 쪽으로만 움직인다. */
    if (in->lock_sw) {
        return MOTOR_CLOSE;
    }
#endif
    return (s.last_dir == MOTOR_OPEN) ? MOTOR_CLOSE : MOTOR_OPEN;
}

/* 움직이는 중의 처리: 리밋 > 장애물 > 버튼 > 시간 초과 순서 */
static void step_moving(const ctrl_in_t *in, int press)
{
    if (s.motor == MOTOR_OPEN && in->lim_open) {
        stop_move();
        return;
    }
    if (s.motor == MOTOR_CLOSE && in->lim_close) {
        stop_move();
        return;
    }
#if CTRL_STAGE >= 2
    /* 안전 동작이므로 잠금 여부와 상관없이 다시 연다. */
    if (s.motor == MOTOR_CLOSE && in->beam_blocked) {
        start_move(MOTOR_OPEN);
        return;
    }
#endif
    if (press) {
        stop_move();
        return;
    }
#if CTRL_STAGE >= 6
    s.run_ticks++;
    if (s.run_ticks > RUN_LIMIT_TICKS) {
        stop_move();
        s.fault = 1;
        s.hold_ticks = 0;
    }
#endif
}

/* 멈춰 있을 때 버튼을 누른 경우의 처리 */
static void handle_idle_press(const ctrl_in_t *in)
{
    int32_t dir;

#if CTRL_STAGE >= 3
    /* 자동 닫힘 경고 중의 버튼은 "닫지 말라"는 뜻이다. */
    if (auto_warning_active()) {
        s.open_ticks = 0;
        return;
    }
#endif

    dir = next_direction(in);

#if CTRL_STAGE >= 2
    if (dir == MOTOR_CLOSE && in->beam_blocked) {
        refuse_press();
        return;
    }
#endif
#if CTRL_STAGE >= 4
    if (dir == MOTOR_OPEN && in->lock_sw) {
        refuse_press();
        return;
    }
#endif
    start_move(dir);
}

#if CTRL_STAGE >= 3
/* 완전히 열린 채 방치된 문을 경고 뒤에 닫는다. */
static void step_auto_close(const ctrl_in_t *in)
{
    if (!in->lim_open || in->beam_blocked) {
        s.open_ticks = 0;
        return;
    }
    s.open_ticks++;
    if (s.open_ticks >= AUTO_WAIT_TICKS + AUTO_WARN_TICKS) {
        start_move(MOTOR_CLOSE);
    }
}
#endif

static void step_idle(const ctrl_in_t *in, int press)
{
#if CTRL_STAGE >= 3
    /* 감지 중이면 경고부터 취소하고 버튼을 본다. */
    if (in->beam_blocked) {
        s.open_ticks = 0;
    }
#endif
    if (press) {
        handle_idle_press(in);
        return;
    }
#if CTRL_STAGE >= 3
    step_auto_close(in);
#endif
}

#if CTRL_STAGE >= 6
/* 고장 중에는 움직이지 않고, 버튼을 길게 눌러 해제하는 것만 받는다. */
static void step_fault(const ctrl_in_t *in, int press)
{
    s.open_ticks = 0;
    if (press) {
        refuse_press();
        s.hold_ticks = 1;
    } else if (!in->btn) {
        s.hold_ticks = 0;
    } else if (s.hold_ticks > 0) {
        s.hold_ticks++;
    }
    if (s.hold_ticks >= FAULT_CLEAR_TICKS) {
        s.fault = 0;
        s.hold_ticks = 0;
    }
}
#endif

#if CTRL_STAGE >= 2
static int32_t buzzer_output(void)
{
    int32_t on = 0;

    if (s.beep_left > 0) {
        s.beep_left--;
        on = 1;
    }
#if CTRL_STAGE >= 3
    if (auto_warning_active()) {
        on = 1;
    }
#endif
    return on;
}
#endif

#if CTRL_STAGE >= 5
static int32_t light_output(void)
{
    if (s.motor != MOTOR_STOP) {
        s.light_left = LIGHT_HOLD_TICKS;
        return 1;
    }
    if (auto_warning_active()) {
        /* 켜짐부터 시작해 1초 간격으로 깜빡인다. */
        int32_t warn_ticks = s.open_ticks - AUTO_WAIT_TICKS;

        s.light_left = 0;
        return (warn_ticks / BLINK_HALF_TICKS) % 2 == 0;
    }
    if (s.light_left > 0) {
        s.light_left--;
        return 1;
    }
    return 0;
}
#endif

void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    int press = in->btn && !s.prev_btn;

    s.prev_btn = in->btn;

#if CTRL_STAGE >= 6
    if (s.fault) {
        step_fault(in, press);
    } else
#endif
    if (s.motor != MOTOR_STOP) {
        step_moving(in, press);
    } else {
        step_idle(in, press);
    }

    out->motor = s.motor;
#if CTRL_STAGE >= 2
    out->buzzer = buzzer_output();
#endif
#if CTRL_STAGE >= 5
    out->light = light_output();
#endif
#if CTRL_STAGE >= 6
    out->fault_led = s.fault;
#endif
}

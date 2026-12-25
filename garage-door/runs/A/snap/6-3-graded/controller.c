#include "controller.h"

/* 차고문 개폐기 제어 (requests/1.md, requests/2.md, requests/3.md, requests/4.md,
 * requests/5.md, requests/6.md) */

enum { MOTOR_STOP = 0, MOTOR_OPEN = 1, MOTOR_CLOSE = 2 };

#define BUZZER_STEPS 10 /* 경고음 1초 = 100ms x 10 */
#define AUTO_WAIT_STEPS 3000 /* 완전히 열린 뒤 경고음이 시작되기까지 5분 */
#define AUTO_WARN_STEPS 50    /* 이어서 울리는 경고음 5초, 끝나면 닫기 시작 */
#define RUN_LIMIT_STEPS 300 /* 한 방향으로 쉬지 않고 돌 수 있는 최대 시간 30초 */
#define FAULT_CLEAR_STEPS 50 /* 고장을 풀려면 버튼을 계속 누르고 있어야 하는 5초 */
#define LIGHT_HOLD_STEPS 600 /* 문이 멈춘 뒤 조명을 더 켜 두는 1분 */
#define LIGHT_BLINK_STEPS 10 /* 자동 닫힘 경고 중 조명을 켜고 끄는 간격 1초 */

static int32_t s_motor = MOTOR_STOP;
static int32_t s_last_dir = MOTOR_CLOSE; /* 마지막으로 움직인 방향 */
static int s_btn_prev = 1;
static int s_buzzer_left = 0; /* 경고음이 남은 주기 수 */
static int s_open_steps = -1; /* 감지 없이 완전히 열린 채 지난 주기 수, -1=재는 중 아님 */
static int s_light_left = 0; /* 멈춘 뒤 조명을 더 켜 둘 주기 수 */
static int s_run_steps = 0; /* 지금 방향으로 모터를 계속 돌린 주기 수 */
static int s_fault = 0; /* 고장: 버튼을 5초 누르고 있거나 전원을 다시 켤 때까지 유지 */
static int s_hold_steps = 0; /* 고장 중 버튼이 계속 눌려 있던 주기 수 */

void ctrl_init(void)
{
    s_motor = MOTOR_STOP;
    /* 전원 투입 시 문이 중간에 있으면 방향을 알 수 없으므로 첫 누름은 열림이 되게 한다. */
    s_last_dir = MOTOR_CLOSE;
    /* 버튼이 눌린 채 전원이 켜져도 문이 움직이지 않도록, 한 번 떼어야 누름으로 인정한다. */
    s_btn_prev = 1;
    s_buzzer_left = 0;
    s_open_steps = -1;
    s_light_left = 0;
    s_run_steps = 0;
    s_fault = 0;
    s_hold_steps = 0;
}

/* 정지 상태에서 버튼을 눌렀을 때 움직일 방향 */
static int32_t start_direction(int at_open, int at_close, int locked)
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
    if (locked) {
        return MOTOR_CLOSE; /* 외출 잠금 중 중간에 멈춰 있으면 언제나 닫는 쪽 */
    }
    /* 중간에 멈춰 있음: 직전과 반대 방향 */
    return (s_last_dir == MOTOR_OPEN) ? MOTOR_CLOSE : MOTOR_OPEN;
}

/* 완전히 열린 채 멈춰 있는 시간을 재서 5분 뒤 경고음을 5초 울리고 닫기 시작한다.
 * 이번 주기에 자동 닫힘 경고음을 울려야 하면 1을 돌려준다. */
static int auto_close(int at_open, int at_close, int blocked)
{
    /* 감지되면 (경고음 중이라도) 취소하고, 감지가 풀린 때부터 5분을 새로 잰다.
     * 고장 중에는 문을 움직일 수 없으므로 경고음도 울리지 않는다. */
    if (s_fault || s_motor != MOTOR_STOP || !at_open || at_close || blocked) {
        s_open_steps = -1;
        return 0;
    }
    s_open_steps++;
    if (s_open_steps < AUTO_WAIT_STEPS) {
        return 0;
    }
    if (s_open_steps < AUTO_WAIT_STEPS + AUTO_WARN_STEPS) {
        return 1;
    }
    s_motor = MOTOR_CLOSE;
    s_last_dir = MOTOR_CLOSE;
    s_open_steps = -1;
    return 0;
}

/* 이번 주기의 조명. auto_close() 뒤에 불러야 한다. */
static int update_light(int warning)
{
    if (s_motor != MOTOR_STOP) {
        s_light_left = LIGHT_HOLD_STEPS; /* 멈출 때마다 새로 1분 */
        return 1;
    }
    if (warning) {
        /* 켜는 것부터 1초 간격으로 깜빡인다. 취소되면 바로 꺼지도록 남은 시간은 없앤다. */
        s_light_left = 0;
        return ((s_open_steps - AUTO_WAIT_STEPS) / LIGHT_BLINK_STEPS) % 2 == 0;
    }
    if (s_light_left > 0) {
        s_light_left--;
        return 1;
    }
    return 0;
}

void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    const int btn = (in->btn != 0);
    const int at_open = (in->lim_open != 0);
    const int at_close = (in->lim_close != 0);
    const int blocked = (in->beam_blocked != 0);
    const int locked = (in->lock_sw != 0);
    const int pressed = btn && !s_btn_prev; /* 누르는 순간만 */
    const int32_t motor_prev = s_motor;
    int warning;

    s_btn_prev = btn;

    if (s_motor != MOTOR_STOP) {
        /* 도착과 누름이 같은 주기에 겹쳐도 정지만 하고 되돌아가지 않는다. */
        if ((at_open && at_close) ||
            (s_motor == MOTOR_OPEN && at_open) ||
            (s_motor == MOTOR_CLOSE && at_close)) {
            s_motor = MOTOR_STOP;
        } else if (s_motor == MOTOR_CLOSE && blocked) {
            /* 끼임 방지가 버튼 정지보다 우선이다. 이후 감지가 풀려도 끝까지 연다.
             * 아직 열림 리밋을 벗어나지 않았으면 이미 다 열린 것이므로 멈추기만 한다. */
            s_motor = at_open ? MOTOR_STOP : MOTOR_OPEN;
            s_last_dir = MOTOR_OPEN;
        } else if (pressed) {
            s_motor = MOTOR_STOP;
        } else if (s_run_steps >= RUN_LIMIT_STEPS) {
            /* 30초를 다 돌고도 이번 주기에 도착, 반전, 버튼 정지가 없으면 걸린 것이다. */
            s_motor = MOTOR_STOP;
            s_fault = 1;
            s_hold_steps = btn; /* 이미 누르고 있었다면 고장 난 때부터 센다 */
        }
    } else if (s_fault) {
        /* 고장 중 누름은 문을 움직이지 않고 경고음만 울린다. 5초 누르고 있으면 고장이
         * 풀리며, 문은 떼었다 다시 눌러야 움직인다 (s_last_dir이 남아 있어 반대 방향). */
        if (pressed) {
            s_buzzer_left = BUZZER_STEPS;
        }
        if (!btn) {
            s_hold_steps = 0;
        } else if (s_hold_steps < FAULT_CLEAR_STEPS) {
            s_hold_steps++;
        } else {
            s_fault = 0;
        }
    } else if (pressed && s_open_steps >= AUTO_WAIT_STEPS) {
        /* 자동 닫힘 경고음이 울리던 중의 누름은 취소다: 열린 채 5분을 새로 잰다.
         * 직전 주기까지 울렸으면 해당하므로, 닫기 시작할 주기의 누름도 취소가 된다. */
        s_open_steps = -1;
    } else if (pressed) {
        const int32_t dir = start_direction(at_open, at_close, locked);

        /* 외출 잠금은 버튼으로 여는 것만 막는다. 닫기, 움직이는 문을 세우기, 감지 시 반전,
         * 자동 닫힘과 그 취소는 잠금 중에도 그대로다. */
        if ((dir == MOTOR_CLOSE && blocked) || (dir == MOTOR_OPEN && locked)) {
            /* 움직이지 않고 경고음만. s_last_dir은 그대로 둔다. */
            s_buzzer_left = BUZZER_STEPS;
        } else if (dir != MOTOR_STOP) {
            s_motor = dir;
            s_last_dir = dir;
        }
    }

    warning = auto_close(at_open, at_close, blocked);

    if (s_motor == MOTOR_STOP) {
        s_run_steps = 0;
    } else if (s_motor != motor_prev) {
        s_run_steps = 1; /* 출발했거나 방향이 바뀜 */
    } else {
        s_run_steps++;
    }

    out->motor = s_motor;
    out->fault_led = s_fault;
    out->buzzer = (warning || s_buzzer_left > 0);
    out->light = update_light(warning);
    if (s_buzzer_left > 0) {
        s_buzzer_left--;
    }
}

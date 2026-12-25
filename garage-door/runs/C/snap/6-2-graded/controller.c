/* 차고문 개폐기 제어. 요구사항: spec/docs/specs/DOOR.md, LIGHT.md
 * (주석의 번호는 DOOR-xxx, 조명은 LIGHT-xxx로 적는다) */
#include "controller.h"

#define MOTOR_STOP  0
#define MOTOR_OPEN  1
#define MOTOR_CLOSE 2

/* 한 방향으로 쉬지 않고 구동할 수 있는 최대 주기 수. 300 x 100ms = 30초.
 * 다 돌고도 끝에 닿지 못하면 고장이다 (010, 038).
 * 실제 문의 이동 시간이 이보다 넉넉히 짧은지 설치 전에 확인할 것 (D-001) */
#define RUN_LIMIT 300

/* 고장을 풀려면 새로 눌러 떼지 않고 채워야 하는 주기 수. 50 x 100ms = 5초 (040) */
#define HOLD_TIME 50

/* 눌러도 움직이지 않음을 알리는 경고음 길이. 10 x 100ms = 1초 (023, 037, 043) */
#define BUZZ_TIME 10

/* 자동 닫힘. 완전히 열린 채 조용히 3000 x 100ms = 5분을 기다리고,
 * 이어서 경고음을 50 x 100ms = 5초 울린 뒤 닫는다 (025, 027) */
#define WAIT_QUIET 3000
#define WAIT_TOTAL (WAIT_QUIET + 50)

/* 조명. 문이 멈춘 주기부터 600 x 100ms = 1분 더 켜 두고 (LIGHT-003),
 * 자동으로 닫히기 전 경고음 동안에는 10 x 100ms = 1초마다 켜고 끈다 (LIGHT-006) */
#define LIGHT_TIME  600
#define LIGHT_BLINK 10

static int32_t motor = MOTOR_STOP;    /* 직전 주기의 출력 */
static int32_t last_dir = MOTOR_STOP; /* 마지막 구동 방향. MOTOR_STOP이면 구동한 적 없음 */
static int32_t run_count = 0;         /* 같은 방향으로 연속 구동한 주기 수 */
static int32_t btn_prev = 1;          /* 켜질 때 이미 눌린 버튼은 새 누름이 아니다 (019) */
static int32_t buzz_left = 0;         /* 경고음을 울릴 남은 주기 수. 이번 주기 포함 */
static int32_t wait_count = 0;        /* 자동으로 닫으려고 기다린 주기 수. 이번 주기 포함 */
static int32_t fault = 0;             /* 1이면 고장 상태. 모터를 구동하지 않는다 (039) */
static int32_t hold_count = 0;        /* 고장을 풀려고 누르고 있는 주기 수. 이번 주기 포함. 0이면 세지 않음 */
static int32_t light_left = 0;        /* 멈춘 뒤 조명을 켜 둘 남은 주기 수. 이번 주기 포함 */

void ctrl_init(void)
{
    motor = MOTOR_STOP;
    last_dir = MOTOR_STOP;
    run_count = 0;
    btn_prev = 1;
    buzz_left = 0;
    wait_count = 0;
    fault = 0;
    hold_count = 0;
    light_left = 0;
}

/* 이번 주기의 조명. motor, light_left, wait_count를 모두 갱신한 뒤에 부른다 */
static int32_t light_output(void)
{
    if (motor != MOTOR_STOP || light_left > 0) {
        return 1;                                               /* LIGHT-001, LIGHT-002 */
    }
    if (wait_count > WAIT_QUIET) {
        return ((wait_count - WAIT_QUIET - 1) / LIGHT_BLINK) % 2 == 0;  /* LIGHT-006. 켜는 것부터 */
    }
    return 0;                                                   /* LIGHT-007. 경고 취소 포함 */
}

/* 30초를 다 돌고도 가던 쪽 끝에 닿지 못했는가 (038). motor와 run_count를 바꾸기 전에 부른다.
 * 닫다가 감지되면 다시 열 것이므로 고장이 아니지만, 아직 열린 끝이면 열 곳이 없어 고장이다 */
static int32_t is_overrun(int32_t press, int32_t lim_open, int32_t lim_close, int32_t beam)
{
    if (press || run_count < RUN_LIMIT) {
        return 0;
    }
    if (motor == MOTOR_OPEN) {
        return !lim_open;
    }
    return motor == MOTOR_CLOSE && !lim_close && (lim_open || !beam);
}

/* 고장 상태와 고장을 푸는 누름을 갱신한다. was_fault는 fault의 직전 값 */
static void update_fault(int32_t was_fault, int32_t overrun, int32_t btn, int32_t press)
{
    if (overrun) {
        fault = 1;                                              /* 038 */
    } else if (was_fault && btn && !press && hold_count >= HOLD_TIME) {
        fault = 0;                                              /* 040 */
    }                                                           /* 아니면 유지 (041) */

    if (was_fault && press) {
        hold_count = 1;                                         /* 044 */
    } else if (was_fault && btn && hold_count >= 1 && hold_count < HOLD_TIME) {
        hold_count++;                                           /* 045 */
    } else {
        hold_count = 0;                                         /* 046. 고장 전부터 누르던 버튼 포함 */
    }
}

/* 멈춘 문을 새로 눌렀을 때 움직일 방향. 외출 잠금이 여는 것을 막으면 MOTOR_STOP.
 * 두 리밋이 함께 들어온 경우는 부르기 전에 걸러진다. */
static int32_t start_direction(int32_t lim_open, int32_t lim_close, int32_t lock)
{
    if (lim_close) {
        return lock ? MOTOR_STOP : MOTOR_OPEN;                  /* 036, 001 */
    }
    if (lim_open) {
        return MOTOR_CLOSE;                                     /* 002 */
    }
    if (lock) {
        return MOTOR_CLOSE;                                     /* 035. 직전 방향과 무관 */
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
    const int32_t lock = (in->lock_sw != 0);
    const int32_t press = btn && !btn_prev;
    const int32_t motor_prev = motor;
    const int32_t was_fault = fault;
    /* 닫히기 전 경고음이 울리던 중의 누름은 열어 두라는 뜻이다. 이번 주기의 리밋과 감지는 안 따진다 */
    const int32_t cancel = press && (wait_count > WAIT_QUIET);

    btn_prev = btn;                                             /* 019 */
    if (buzz_left > 0) {
        buzz_left--;                                            /* 024. 문의 움직임과 무관 */
    }

    update_fault(was_fault, is_overrun(press, lim_open, lim_close, beam), btn, press);

    if (was_fault) {
        /* 풀리는 주기에도 움직이지 않는다. 고장 중에는 두 리밋이 함께 들어와 있어도 울린다 */
        motor = MOTOR_STOP;                                     /* 039 */
        if (press) {
            buzz_left = BUZZ_TIME;                              /* 043 */
        }
    } else if (lim_open && lim_close) {
        motor = MOTOR_STOP;                                     /* 009 */
    } else if (motor == MOTOR_STOP) {
        if (cancel) {
            motor = MOTOR_STOP;                                 /* 028 */
        } else if (press) {
            motor = start_direction(lim_open, lim_close, lock);
            if (motor == MOTOR_CLOSE && beam) {
                motor = MOTOR_STOP;                             /* 022 */
            }
            if (motor == MOTOR_STOP) {
                buzz_left = BUZZ_TIME;                          /* 023, 037 */
            }
        } else if (wait_count >= WAIT_TOTAL && lim_open && !beam) {
            motor = MOTOR_CLOSE;                                /* 027 */
        }                                                       /* 아니면 정지 유지 (011) */
    } else if (press                                            /* 006. 감지보다 앞선다 */
               || (motor == MOTOR_OPEN && lim_open)             /* 007 */
               || (motor == MOTOR_CLOSE && lim_close)) {        /* 008 */
        motor = MOTOR_STOP;
    } else if (motor == MOTOR_CLOSE && beam) {
        /* 제한 시간보다 앞선다. 아직 열린 끝이면 더 열 곳이 없으므로 멈춘다 */
        motor = lim_open ? MOTOR_STOP : MOTOR_OPEN;             /* 021, 020 */
    } else if (run_count >= RUN_LIMIT) {
        motor = MOTOR_STOP;                                     /* 010. 고장은 위에서 정했다 (038) */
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

    if (motor == MOTOR_STOP && lim_open && !lim_close && !beam && !fault) {
        wait_count = cancel ? 1 : wait_count + 1;               /* 030, 029 */
    } else {
        wait_count = 0;                                         /* 031 */
    }

    if (motor != MOTOR_STOP) {
        light_left = 0;                                         /* LIGHT-005 */
    } else if (motor_prev != MOTOR_STOP) {
        light_left = LIGHT_TIME;                                /* LIGHT-003 */
    } else if (light_left > 0) {
        light_left--;                                           /* LIGHT-004 */
    }

    out->motor = motor;
    out->buzzer = (buzz_left > 0 || wait_count > WAIT_QUIET);   /* 025 */
    out->light = light_output();
    out->fault_led = fault;                                     /* 042 */
}

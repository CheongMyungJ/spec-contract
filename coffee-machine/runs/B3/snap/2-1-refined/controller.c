/* 전자동 커피머신 제어기. 괄호 안 번호는 requirements.md의 항목 번호다. */
#include "controller.h"

/* 시간은 모두 100ms 주기 수, 온도는 0.1℃, 유량은 0.1mL 단위 */
#define TEMP_READY          930   /* 준비가 되는 온도, 히터를 끄는 온도 */
#define TEMP_HEATER_ON      920   /* 이 온도 미만이면 히터를 켠다 */
#define TEMP_READY_LOST     880   /* 이 온도 미만이면 준비를 잃는다 */
#define GRIND_CYCLES        70
#define RELEASE_CYCLES      20
#define BREW_VOLUME         400

/* 이상 감지 수치(6장): 시제품 측정 뒤 조정할 값 */
#define FAULT_NO_FLOW_CYCLES  100
#define FAULT_BREW_CYCLES     600
#define FAULT_MOTOR_CYCLES    150
#define FAULT_TEMP_HIGH       1100
#define FAULT_TEMP_LOW        (-50)
#define FAULT_TEMP_CYCLES     10
#define FAULT_PREHEAT_CYCLES  6000

enum { ST_OFF = 0, ST_PREHEAT = 1, ST_READY = 2, ST_BUSY = 3 };
enum { MOTOR_STOP = 0, MOTOR_PRESS = 1, MOTOR_HOME = 2 };

typedef enum {
    STAGE_HOMING,   /* 0 원위치 대기 */
    STAGE_GRIND,    /* A 분쇄 */
    STAGE_RAISE,    /* B 올림 */
    STAGE_BREW,     /* C 추출 */
    STAGE_RELEASE,  /* D 압력 빼기 */
    STAGE_RETURN    /* E 원위치 */
} stage_t;

typedef struct {
    int32_t state;
    stage_t stage;          /* ST_BUSY일 때만 의미가 있다 */
    int32_t stage_cycles;   /* 현재 단계를 출력한 주기 수 */
    int32_t volume;         /* 추출 누적 유량 */
    int32_t no_flow_cycles;
    int32_t homing;         /* 켤 때의 원위치 복귀 중 (5장) */
    int32_t off_reserved;   /* 끝나면 끄기 (2.7) */
    int32_t aborting;       /* 중단 절차 (6.8) */
    int32_t heater;
    int32_t motor;          /* 직전 주기의 모터 출력 */
    int32_t motor_cycles;   /* 같은 방향으로 연속 출력한 주기 수 */
    int32_t bad_temp_cycles;
    int32_t preheat_cycles; /* 예열 중을 연속 출력한 주기 수 */
} machine_t;

/* 0으로 채운 상태가 꺼짐이다. 직전 버튼 값은 꺼져도 유지한다. */
static machine_t m;
static int32_t prev_power = 1;
static int32_t prev_espresso = 1;

static void turn_off(void)
{
    static const machine_t off = { 0 };
    m = off;
}

static void turn_on(const ctrl_in_t *in)
{
    turn_off();
    m.state = ST_PREHEAT;
    m.homing = !in->unit_at_home;
    m.heater = in->boiler_temp_dc < TEMP_READY;   /* 3.3 */
}

static void enter_stage(stage_t stage)
{
    m.stage = stage;
    m.stage_cycles = 0;
    if (stage == STAGE_BREW) {
        m.volume = 0;
        m.no_flow_cycles = 0;
    }
}

/* 중단 절차를 시작한다 (6.8). 이미 진행 중이면 아무것도 바꾸지 않는다. */
static void start_abort(void)
{
    if (m.aborting) {
        return;
    }
    m.aborting = 1;
    if (m.stage == STAGE_GRIND) {
        enter_stage(STAGE_RAISE);
    } else if (m.stage == STAGE_BREW) {
        enter_stage(STAGE_RELEASE);
    }
}

/* 이상 감지 (6장). 즉시 끄기가 중단 절차보다 우선한다. */
static void check_faults(const ctrl_in_t *in)
{
    int32_t temp = in->boiler_temp_dc;
    int32_t bad_temp;
    int32_t abort_cup = 0;

    if (temp >= FAULT_TEMP_HIGH || temp <= FAULT_TEMP_LOW) {
        m.bad_temp_cycles++;
    } else {
        m.bad_temp_cycles = 0;
    }
    bad_temp = m.bad_temp_cycles >= FAULT_TEMP_CYCLES;

    if (in->unit_at_home && in->unit_at_press) {                   /* 6.4 */
        turn_off();
        return;
    }
    if (m.motor_cycles >= FAULT_MOTOR_CYCLES &&                    /* 6.3 */
        !(m.motor == MOTOR_PRESS ? in->unit_at_press : in->unit_at_home)) {
        turn_off();
        return;
    }
    if (m.state == ST_PREHEAT && temp < TEMP_READY &&              /* 6.6 */
        m.preheat_cycles >= FAULT_PREHEAT_CYCLES) {
        turn_off();
        return;
    }
    if (bad_temp) {                                                /* 6.5 */
        if (m.state != ST_BUSY || m.stage == STAGE_HOMING) {
            turn_off();
            return;
        }
        abort_cup = 1;
    }
    if (m.state == ST_BUSY && m.stage == STAGE_BREW) {
        /* 직전 주기에도 펌프가 켜져 있었으므로 이번 유량을 더한다 (4.3) */
        m.volume += in->flow_dml;
        m.no_flow_cycles = in->flow_dml == 0 ? m.no_flow_cycles + 1 : 0;
        if (m.no_flow_cycles >= FAULT_NO_FLOW_CYCLES ||            /* 6.1 */
            (m.stage_cycles >= FAULT_BREW_CYCLES &&                /* 6.2 */
             m.volume < BREW_VOLUME)) {
            abort_cup = 1;
        }
    }
    if (abort_cup) {
        start_abort();
    }
}

static void finish_cup(const ctrl_in_t *in)
{
    if (m.off_reserved || m.aborting) {
        turn_off();
    } else {
        m.state = in->boiler_temp_dc >= TEMP_READY_LOST ? ST_READY : ST_PREHEAT;
    }
}

/* 끝난 단계를 같은 주기에 다음 단계로 넘긴다. 새로 들어간 단계의 조건이
 * 이미 만족되어 있으면 그 단계도 바로 넘어간다 (4.2). */
static void advance_cup(const ctrl_in_t *in)
{
    if (m.stage == STAGE_HOMING && in->unit_at_home) {
        enter_stage(STAGE_GRIND);
    }
    if (m.stage == STAGE_GRIND && m.stage_cycles >= GRIND_CYCLES) {
        enter_stage(STAGE_RAISE);
    }
    if (m.stage == STAGE_RAISE && in->unit_at_press) {
        enter_stage(m.aborting ? STAGE_RELEASE : STAGE_BREW);
    }
    if (m.stage == STAGE_BREW && m.volume >= BREW_VOLUME) {
        enter_stage(STAGE_RELEASE);
    }
    if (m.stage == STAGE_RELEASE && m.stage_cycles >= RELEASE_CYCLES) {
        enter_stage(STAGE_RETURN);
    }
    if (m.stage == STAGE_RETURN && in->unit_at_home) {
        finish_cup(in);
    }
}

static void advance_state(const ctrl_in_t *in, int32_t espresso_pressed)
{
    if (in->unit_at_home) {
        m.homing = 0;
    }
    if (m.state == ST_PREHEAT) {
        if (in->boiler_temp_dc >= TEMP_READY) {
            m.state = ST_READY;
        }
    } else if (m.state == ST_READY) {
        if (in->boiler_temp_dc < TEMP_READY_LOST) {
            m.state = ST_PREHEAT;
        } else if (espresso_pressed) {
            m.state = ST_BUSY;
            m.homing = 0;   /* 남은 복귀는 원위치 대기 단계가 이어받는다 (5.3) */
            enter_stage(STAGE_HOMING);
            advance_cup(in);
        }
    } else if (m.state == ST_BUSY) {
        advance_cup(in);
    }
}

static void update_heater(int32_t temp)
{
    if (m.state == ST_OFF || m.aborting || temp >= TEMP_READY) {
        m.heater = 0;
    } else if (temp < TEMP_HEATER_ON) {
        m.heater = 1;
    }
}

/* 상태에서 출력을 만들고, 출력한 주기 수를 센다. */
static void write_outputs(ctrl_out_t *out)
{
    int32_t busy = m.state == ST_BUSY;
    int32_t motor = MOTOR_STOP;

    if (busy && m.stage == STAGE_RAISE) {
        motor = MOTOR_PRESS;
    } else if (m.homing ||
               (busy && (m.stage == STAGE_HOMING || m.stage == STAGE_RETURN))) {
        motor = MOTOR_HOME;
    }

    out->machine_state = m.state;
    out->heater_on = m.heater;
    out->grinder_on = busy && m.stage == STAGE_GRIND;
    out->unit_motor = motor;
    out->pump_on = busy && m.stage == STAGE_BREW;
    out->valve_brew = out->pump_on;

    if (motor != m.motor) {
        m.motor_cycles = 0;
    }
    if (motor != MOTOR_STOP) {
        m.motor_cycles++;
    }
    m.motor = motor;
    m.preheat_cycles = m.state == ST_PREHEAT ? m.preheat_cycles + 1 : 0;
    if (busy) {
        m.stage_cycles++;
    }
}

void ctrl_init(void)
{
    turn_off();
    prev_power = 1;      /* 전원이 들어올 때 눌려 있던 버튼은 무시한다 (1.3) */
    prev_espresso = 1;
}

void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    int32_t power_pressed = in->btn_power && !prev_power;
    int32_t espresso_pressed = in->btn_espresso && !prev_espresso && !power_pressed;
    int32_t just_on = 0;

    prev_power = in->btn_power;
    prev_espresso = in->btn_espresso;

    if (power_pressed) {
        if (m.state == ST_OFF) {
            turn_on(in);
            just_on = 1;
        } else if (m.state == ST_BUSY) {
            m.off_reserved = 1;
        } else {
            turn_off();
        }
    }
    if (m.state != ST_OFF) {
        check_faults(in);
    }
    if (m.state != ST_OFF && !just_on) {   /* 켜진 주기에는 예열 중을 유지한다 (2.2) */
        advance_state(in, espresso_pressed);
    }
    update_heater(in->boiler_temp_dc);
    write_outputs(out);
}

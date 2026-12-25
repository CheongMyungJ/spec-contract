/* 전자동 커피머신 제어. 주석의 번호는 requirements.md의 절 번호다. */
#include "controller.h"
#include <stdbool.h>

/* 시간 (100ms 주기 수) */
#define GRIND_CYCLES            70   /* 7초 */
#define PRESSURE_RELEASE_CYCLES 20   /* 2초 */

/* 온도 (0.1℃) */
#define TEMP_TARGET_DC          930  /* 이상이면 히터 끔, 예열 완료 */
#define TEMP_REHEAT_DC          920  /* 미만이면 히터 다시 켬 */
#define TEMP_READY_MIN_DC       880  /* 미만이면 예열 중으로 */

/* 추출량 (0.1mL) */
#define BREW_VOLUME_DML         400

/* 이상 판정값: 실제 기기에서 확인할 것 (7.3) */
#define FAULT_TEMP_HIGH_DC      1100
#define FAULT_TEMP_LOW_DC       0
#define FAULT_MOTOR_CYCLES      100  /* 10초 */
#define FAULT_NO_FLOW_CYCLES    50   /* 5초 */
#define FAULT_BREW_CYCLES       600  /* 60초 */

typedef enum { ST_OFF = 0, ST_PREHEAT = 1, ST_READY = 2, ST_BUSY = 3 } state_t;
enum { MOTOR_STOP = 0, MOTOR_PRESS = 1, MOTOR_HOME = 2 };

typedef enum {
    BREW_WAIT_UNIT,          /* 유닛 정리가 끝나 원위치에 오기를 기다림 */
    BREW_GRIND, BREW_PRESS, BREW_EXTRACT, BREW_RELEASE, BREW_RETURN
} brew_step_t;

typedef enum { CLEAN_IDLE, CLEAN_RELEASE, CLEAN_PRESS, CLEAN_RETURN } clean_step_t;

static struct {
    state_t state;
    brew_step_t brew;        /* ST_BUSY에서만 의미 있음 */
    clean_step_t clean;      /* 예열, 준비, BREW_WAIT_UNIT에서 진행 */
    int32_t timer;           /* 분쇄, 압력 빼기에서 지난 주기 수 */
    int32_t volume_dml;      /* 추출 누적 유량 */
    int32_t extract_cycles;  /* 이번 주기 전까지 추출 펌프를 돌린 주기 수 */
    int32_t no_flow_cycles;  /* 유량 0이 이어진 주기 수 */
    int32_t motor_cycles;    /* 유닛 모터를 last_motor 방향으로 이어서 돌린 주기 수 */
    int32_t last_motor;      /* 직전 주기 출력 */
    bool last_heater;        /* 직전 주기 출력 */
    bool off_reserved;       /* 끄기 예약 (6.2) */
    bool grounds_left;       /* 원두 남음 (3.4) */
    bool pressure_left;      /* 펌프를 돌린 뒤 아직 압력을 빼지 않음 */
    bool prev_power;
    bool prev_espresso;
} s;

void ctrl_init(void)
{
    s.state = ST_OFF;
    s.brew = BREW_GRIND;
    s.clean = CLEAN_IDLE;
    s.timer = 0;
    s.volume_dml = 0;
    s.extract_cycles = 0;
    s.no_flow_cycles = 0;
    s.motor_cycles = 0;
    s.last_motor = MOTOR_STOP;
    s.last_heater = false;
    s.off_reserved = false;
    s.grounds_left = false;
    s.pressure_left = false;
    /* 첫 주기에 이미 눌려 있으면 누름으로 치지 않는다 (1.2) */
    s.prev_power = true;
    s.prev_espresso = true;
}

static void enter_state(state_t next)
{
    s.state = next;
    if (next == ST_OFF) {
        s.clean = CLEAN_IDLE;
        s.off_reserved = false;
    }
}

static bool is_extracting(void)
{
    return s.state == ST_BUSY && s.brew == BREW_EXTRACT;
}

/* 추출에 들어간 다음 주기부터 불린다 (5.2) */
static void measure_flow(const ctrl_in_t *in)
{
    s.extract_cycles++;
    if (in->flow_dml > 0) {
        s.volume_dml += in->flow_dml;
        s.no_flow_cycles = 0;
    } else {
        s.no_flow_cycles++;
    }
}

/* 7.1 */
static bool fault_detected(const ctrl_in_t *in)
{
    if (in->boiler_temp_dc >= FAULT_TEMP_HIGH_DC ||
        in->boiler_temp_dc <= FAULT_TEMP_LOW_DC) {
        return true;
    }
    if (s.motor_cycles >= FAULT_MOTOR_CYCLES) {
        if (s.last_motor == MOTOR_PRESS && !in->unit_at_press) {
            return true;
        }
        if (s.last_motor == MOTOR_HOME && !in->unit_at_home) {
            return true;
        }
    }
    if (is_extracting()) {
        if (s.no_flow_cycles >= FAULT_NO_FLOW_CYCLES) {
            return true;
        }
        if (s.extract_cycles >= FAULT_BREW_CYCLES &&
            s.volume_dml < BREW_VOLUME_DML) {
            return true;
        }
    }
    return false;
}

/* 진행 중인 유닛 정리를 한 주기 진행한다. 끝나면 CLEAN_IDLE이 된다. */
static void advance_cleaning(const ctrl_in_t *in)
{
    if (s.clean == CLEAN_RELEASE) {
        if (s.timer < PRESSURE_RELEASE_CYCLES) {
            s.timer++;
            return;
        }
        s.pressure_left = false;
        s.clean = CLEAN_RETURN;
    }
    if (s.clean == CLEAN_PRESS && in->unit_at_press) {
        s.clean = CLEAN_RETURN;
    }
    if (s.clean == CLEAN_RETURN && in->unit_at_home) {
        s.clean = CLEAN_IDLE;
    }
}

/* 유닛 정리(3.3)를 한 주기 진행하고, 진행 중인 것이 없으면 할 일을 고른다.
 * 남은 원두 버리기는 예열 중이거나 다른 정리에 이어서만 시작한다. */
static void run_cleaning(const ctrl_in_t *in)
{
    const bool may_dump = s.state == ST_PREHEAT || s.clean != CLEAN_IDLE;

    advance_cleaning(in);
    if (s.clean != CLEAN_IDLE) {
        return;
    }
    if (!in->unit_at_home) {
        /* 뺄 압력이 없으면 세워 두지 않고 바로 돌린다 */
        s.clean = s.pressure_left ? CLEAN_RELEASE : CLEAN_RETURN;
        s.timer = 0;
        advance_cleaning(in);
    } else if (s.grounds_left && may_dump) {
        s.clean = CLEAN_PRESS;
        advance_cleaning(in);
    }
}

/* 준비 여부는 온도만으로 정한다. 유닛 정리는 준비가 된 뒤에도 이어진다. */
static void run_preheat(const ctrl_in_t *in)
{
    run_cleaning(in);
    if (in->boiler_temp_dc >= TEMP_TARGET_DC) {
        enter_state(ST_READY);
    }
}

static void start_grind_if_unit_ready(void)
{
    if (s.clean == CLEAN_IDLE) {
        s.brew = BREW_GRIND;
        s.timer = 1;             /* 이번 주기가 분쇄 첫 주기 */
        s.grounds_left = true;
    }
}

static void run_ready(const ctrl_in_t *in, bool espresso_pressed)
{
    run_cleaning(in);
    if (in->boiler_temp_dc < TEMP_READY_MIN_DC) {
        enter_state(ST_PREHEAT);
    } else if (espresso_pressed) {
        enter_state(ST_BUSY);
        s.brew = BREW_WAIT_UNIT;
        start_grind_if_unit_ready();
    }
}

/* 조건이 참이 된 주기에 바로 다음 단계로 넘어간다 (5.1). */
static void run_brew(const ctrl_in_t *in)
{
    if (s.brew == BREW_WAIT_UNIT) {
        run_cleaning(in);
        start_grind_if_unit_ready();
        return;
    }
    if (s.brew == BREW_GRIND) {
        if (s.timer < GRIND_CYCLES) {
            s.timer++;
            return;
        }
        s.brew = BREW_PRESS;
    }
    if (s.brew == BREW_PRESS) {
        if (in->unit_at_press) {
            s.brew = BREW_EXTRACT;
            s.volume_dml = 0;
            s.extract_cycles = 0;
            s.no_flow_cycles = 0;
            s.pressure_left = true;
        }
        return;
    }
    if (s.brew == BREW_EXTRACT) {
        if (s.volume_dml >= BREW_VOLUME_DML) {
            s.brew = BREW_RELEASE;
            s.timer = 1;         /* 펌프를 멈춘 주기가 첫 주기 */
        }
        return;
    }
    if (s.brew == BREW_RELEASE) {
        if (s.timer < PRESSURE_RELEASE_CYCLES) {
            s.timer++;
            return;
        }
        s.pressure_left = false;
        s.brew = BREW_RETURN;
    }
    if (in->unit_at_home) {      /* 한 잔 끝 (5.3) */
        if (s.off_reserved) {
            enter_state(ST_OFF);
        } else if (in->boiler_temp_dc >= TEMP_READY_MIN_DC) {
            enter_state(ST_READY);
        } else {
            enter_state(ST_PREHEAT);
        }
    }
}

/* 4장 */
static bool heater_output(int32_t temp_dc)
{
    if (s.state == ST_OFF || temp_dc >= TEMP_TARGET_DC) {
        return false;
    }
    if (s.state == ST_PREHEAT || temp_dc < TEMP_REHEAT_DC) {
        return true;
    }
    return s.last_heater;
}

static void write_outputs(const ctrl_in_t *in, ctrl_out_t *out)
{
    int32_t motor = MOTOR_STOP;

    out->machine_state = (int32_t)s.state;
    out->heater_on = heater_output(in->boiler_temp_dc) ? 1 : 0;
    out->grinder_on = 0;
    out->pump_on = 0;
    out->valve_brew = 0;

    if (s.state == ST_BUSY) {
        switch (s.brew) {
        case BREW_WAIT_UNIT:
            break;
        case BREW_GRIND:
            out->grinder_on = 1;
            break;
        case BREW_PRESS:
            motor = MOTOR_PRESS;
            break;
        case BREW_EXTRACT:
            out->pump_on = 1;
            out->valve_brew = 1;
            break;
        case BREW_RELEASE:
            break;
        case BREW_RETURN:
            motor = MOTOR_HOME;
            break;
        }
    }
    if (s.clean == CLEAN_PRESS) {
        motor = MOTOR_PRESS;
    } else if (s.clean == CLEAN_RETURN) {
        motor = MOTOR_HOME;
    }
    out->unit_motor = motor;

    if (motor == MOTOR_STOP) {
        s.motor_cycles = 0;
    } else if (motor == s.last_motor) {
        s.motor_cycles++;
    } else {
        s.motor_cycles = 1;
    }
    s.last_motor = motor;
    s.last_heater = out->heater_on != 0;
}

/* 이번 주기의 상태를 정한다 (1.3) */
static void update_state(const ctrl_in_t *in, bool power_pressed, bool espresso_pressed)
{
    if (power_pressed) {
        if (s.state == ST_BUSY) {
            s.off_reserved = true;
        } else {
            enter_state(s.state == ST_OFF ? ST_PREHEAT : ST_OFF);
            return;
        }
    }
    if (s.state == ST_OFF) {
        return;
    }
    if (is_extracting()) {
        measure_flow(in);
    }
    if (fault_detected(in)) {
        enter_state(ST_OFF);
        return;
    }
    switch (s.state) {
    case ST_PREHEAT:
        run_preheat(in);
        break;
    case ST_READY:
        run_ready(in, espresso_pressed);
        break;
    case ST_BUSY:
        run_brew(in);
        break;
    case ST_OFF:
        break;
    }
}

void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    const bool power = in->btn_power != 0;
    const bool espresso = in->btn_espresso != 0;
    const bool power_pressed = power && !s.prev_power;
    const bool espresso_pressed = espresso && !s.prev_espresso;

    s.prev_power = power;
    s.prev_espresso = espresso;

    /* 유닛이 원위치 방향으로 돌아 도착했으면 원두를 버린 것이다 (3.4).
     * 같은 주기에 꺼지더라도 반영되도록 먼저 처리한다. */
    if (s.last_motor == MOTOR_HOME && in->unit_at_home) {
        s.grounds_left = false;
        s.pressure_left = false;
    }

    update_state(in, power_pressed, espresso_pressed);
    write_outputs(in, out);
}

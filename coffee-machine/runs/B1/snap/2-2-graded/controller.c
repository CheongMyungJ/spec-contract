/* 전자동 커피머신 제어. 주석의 번호는 requirements.md의 절 번호다. */
#include "controller.h"
#include <stdbool.h>

/* 시간 (100ms 주기 수) */
#define GRIND_CYCLES            70   /* 7초 */
#define PRESSURE_RELEASE_CYCLES 20   /* 2초 */
#define STEAM_READY_CYCLES      1800 /* 3분 */
#define STEAM_CYCLES            1200 /* 120초 */

/* 온도 (0.1℃) */
#define TEMP_TARGET_DC          930  /* 이상이면 히터 끔, 예열 완료 */
#define TEMP_REHEAT_DC          920  /* 미만이면 히터 다시 켬 */
#define TEMP_READY_MIN_DC       880  /* 미만이면 예열 중으로 */
#define TEMP_STEAM_DC           1300 /* 이상이면 스팀 준비, 히터 끔 */
#define TEMP_STEAM_REHEAT_DC    1290 /* 스팀 준비/분출에서 미만이면 히터 다시 켬 */
#define TEMP_COOLED_DC          950  /* 이하이면 다 식음 */
#define TEMP_HOT_BOOT_DC        1000 /* 전기가 들어올 때 이상이면 식혀야 함 (4.5) */

/* 물의 양 (0.1mL) */
#define BREW_VOLUME_DML         400
#define HOT_WATER_VOLUME_DML    2000

/* 이상 판정값: 실제 기기에서 확인할 것 (7.3) */
#define FAULT_TEMP_HIGH_DC      1100
#define FAULT_TEMP_HIGH_STEAM_DC 1500 /* "식힘 필요"가 있을 때 */
#define FAULT_TEMP_LOW_DC       0
#define FAULT_MOTOR_CYCLES      100  /* 10초 */
#define FAULT_NO_FLOW_CYCLES    50   /* 5초 */
#define FAULT_BREW_CYCLES       600  /* 60초 */
#define FAULT_HOT_WATER_CYCLES  3000 /* 300초 */
#define COOL_NO_FLOW_CYCLES     50   /* 5초: 식히기에서 물을 포기함 (5.6) */

typedef enum {
    ST_OFF, ST_PREHEAT, ST_READY, ST_BREW,
    ST_HOT_WATER, ST_STEAM_HEAT, ST_STEAM_READY, ST_STEAM, ST_COOL
} state_t;
enum { MOTOR_STOP = 0, MOTOR_PRESS = 1, MOTOR_HOME = 2 };

typedef enum {
    BREW_WAIT_UNIT,          /* 유닛 정리가 끝나 원위치에 오기를 기다림 */
    BREW_GRIND, BREW_PRESS, BREW_EXTRACT, BREW_RELEASE, BREW_RETURN
} brew_step_t;

typedef enum { CLEAN_IDLE, CLEAN_RELEASE, CLEAN_PRESS, CLEAN_RETURN } clean_step_t;

static struct {
    state_t state;
    brew_step_t brew;        /* ST_BREW에서만 의미 있음 */
    clean_step_t clean;      /* 꺼짐과 분쇄 이후를 뺀 모든 상태에서 진행 */
    int32_t timer;           /* 분쇄, 압력 빼기에서 지난 주기 수 */
    int32_t steam_timer;     /* 스팀 준비, 스팀 분출에서 지난 주기 수 (정리와 겹치므로 따로 둔다) */
    int32_t volume_dml;      /* 추출, 온수 누적 유량 */
    int32_t pump_cycles;     /* 이번 주기 전까지 펌프를 이어서 돌린 주기 수 */
    int32_t no_flow_cycles;  /* 유량 0이 이어진 주기 수 */
    int32_t motor_cycles;    /* 유닛 모터를 last_motor 방향으로 이어서 돌린 주기 수 */
    int32_t last_motor;      /* 직전 주기 출력 */
    bool last_heater;        /* 직전 주기 출력 */
    bool off_reserved;       /* 끄기 예약 (6.2) */
    bool grounds_left;       /* 원두 남음 (3.4) */
    bool pressure_left;      /* 펌프를 돌린 뒤 아직 압력을 빼지 않음 */
    bool cooling_needed;     /* 식힘 필요 (4.5) */
    bool cool_water_failed;  /* 이번 식히기에서 물이 안 나와 멈춤 (5.6) */
    bool first_cycle;        /* ctrl_init 뒤 아직 한 주기도 돌지 않음 */
    bool prev_power;
    bool prev_espresso;
    bool prev_hot_water;
    bool prev_steam;
} s;

/* 이번 주기에 새로 눌린 버튼 */
typedef struct { bool power, espresso, hot_water, steam; } pressed_t;

void ctrl_init(void)
{
    s.state = ST_OFF;
    s.brew = BREW_GRIND;
    s.clean = CLEAN_IDLE;
    s.timer = 0;
    s.steam_timer = 0;
    s.volume_dml = 0;
    s.pump_cycles = 0;
    s.no_flow_cycles = 0;
    s.motor_cycles = 0;
    s.last_motor = MOTOR_STOP;
    s.last_heater = false;
    s.off_reserved = false;
    s.grounds_left = false;
    s.pressure_left = false;
    s.cooling_needed = false;
    s.cool_water_failed = false;
    s.first_cycle = true;
    /* 첫 주기에 이미 눌려 있으면 누름으로 치지 않는다 (1.2) */
    s.prev_power = true;
    s.prev_espresso = true;
    s.prev_hot_water = true;
    s.prev_steam = true;
}

static void enter_state(state_t next)
{
    s.state = next;
    if (next == ST_OFF) {
        s.clean = CLEAN_IDLE;
        s.off_reserved = false;
    }
}

/* 음료가 끝났거나 다 식었을 때 (5.3, 5.5, 5.6) */
static void enter_ready_or_preheat(const ctrl_in_t *in)
{
    enter_state(in->boiler_temp_dc >= TEMP_READY_MIN_DC ? ST_READY : ST_PREHEAT);
}

static bool is_extracting(void)
{
    return s.state == ST_BREW && s.brew == BREW_EXTRACT;
}

static bool is_steam_state(void)
{
    return s.state == ST_STEAM_HEAT || s.state == ST_STEAM_READY || s.state == ST_STEAM;
}

static bool is_pumping(void)
{
    return is_extracting() || s.state == ST_HOT_WATER ||
           (s.state == ST_COOL && !s.cool_water_failed);
}

/* 펌프를 켜는 주기에 부른다 */
static void reset_flow(void)
{
    s.volume_dml = 0;
    s.pump_cycles = 0;
    s.no_flow_cycles = 0;
}

static void enter_cooling(void)
{
    enter_state(ST_COOL);
    s.cool_water_failed = false;
    reset_flow();
}

/* 펌프를 켠 다음 주기부터 불린다 (5.2) */
static void measure_flow(const ctrl_in_t *in)
{
    s.pump_cycles++;
    if (in->flow_dml > 0) {
        s.volume_dml += in->flow_dml;
        s.no_flow_cycles = 0;
    } else {
        s.no_flow_cycles++;
    }
}

/* 물이 안 나오거나, 제한 시간 동안 돌려도 양이 모자람 */
static bool pour_failed(int32_t limit_cycles, int32_t target_dml)
{
    return s.no_flow_cycles >= FAULT_NO_FLOW_CYCLES ||
           (s.pump_cycles >= limit_cycles && s.volume_dml < target_dml);
}

/* 7.1 */
static bool fault_detected(const ctrl_in_t *in)
{
    const int32_t temp_high =
        s.cooling_needed ? FAULT_TEMP_HIGH_STEAM_DC : FAULT_TEMP_HIGH_DC;

    if (in->boiler_temp_dc >= temp_high ||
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
        return pour_failed(FAULT_BREW_CYCLES, BREW_VOLUME_DML);
    }
    if (s.state == ST_HOT_WATER) {
        return pour_failed(FAULT_HOT_WATER_CYCLES, HOT_WATER_VOLUME_DML);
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

/* 준비 여부는 온도(와 식힘 필요)만으로 정한다. 유닛 정리는 준비가 된 뒤에도 이어진다. */
static void run_preheat(const ctrl_in_t *in)
{
    run_cleaning(in);
    if (s.cooling_needed) {
        enter_cooling();
    } else if (in->boiler_temp_dc >= TEMP_TARGET_DC) {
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

static void run_ready(const ctrl_in_t *in, const pressed_t *pressed)
{
    run_cleaning(in);
    if (in->boiler_temp_dc < TEMP_READY_MIN_DC) {
        enter_state(ST_PREHEAT);
    } else if (pressed->espresso) {
        enter_state(ST_BREW);
        s.brew = BREW_WAIT_UNIT;
        start_grind_if_unit_ready();
    } else if (pressed->hot_water) {
        enter_state(ST_HOT_WATER);
        reset_flow();
    } else if (pressed->steam) {
        enter_state(ST_STEAM_HEAT);
        s.cooling_needed = true;
    }
}

/* 5.4 */
static void run_hot_water(const ctrl_in_t *in, bool hot_water_pressed)
{
    run_cleaning(in);
    if (hot_water_pressed || s.volume_dml >= HOT_WATER_VOLUME_DML) {
        enter_ready_or_preheat(in);
    }
}

/* 스팀 끝내기 (5.5) */
static void finish_steam(const ctrl_in_t *in)
{
    if (in->boiler_temp_dc > TEMP_COOLED_DC) {
        enter_cooling();
    } else {
        s.cooling_needed = false;
        enter_ready_or_preheat(in);
    }
}

/* 스팀 데우기, 스팀 준비, 스팀 분출 (5.5). 버튼 누름이 다른 사건보다 먼저다. */
static void run_steam(const ctrl_in_t *in, bool steam_pressed)
{
    run_cleaning(in);
    if (s.state == ST_STEAM_HEAT) {
        if (steam_pressed) {
            finish_steam(in);
        } else if (in->boiler_temp_dc >= TEMP_STEAM_DC) {
            enter_state(ST_STEAM_READY);
            s.steam_timer = 1;   /* 이번 주기가 첫 주기 */
        }
    } else if (s.state == ST_STEAM_READY) {
        if (steam_pressed) {
            enter_state(ST_STEAM);
            s.steam_timer = 1;
        } else if (s.steam_timer >= STEAM_READY_CYCLES) {
            finish_steam(in);
        } else {
            s.steam_timer++;
        }
    } else {
        if (steam_pressed || s.steam_timer >= STEAM_CYCLES) {
            finish_steam(in);
        } else {
            s.steam_timer++;
        }
    }
}

/* 5.6 */
static void run_cooling(const ctrl_in_t *in)
{
    run_cleaning(in);
    if (in->boiler_temp_dc <= TEMP_COOLED_DC) {
        enter_ready_or_preheat(in);
    } else if (s.no_flow_cycles >= COOL_NO_FLOW_CYCLES) {
        s.cool_water_failed = true;  /* 물 없이 저절로 식기를 기다린다 */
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
            reset_flow();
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
        } else {
            enter_ready_or_preheat(in);
        }
    }
}

/* 온도가 on_below 미만이면 켜고 off_at 이상이면 끈다. 그 사이는 직전 출력을 유지한다. */
static bool thermostat(int32_t temp_dc, int32_t on_below, int32_t off_at)
{
    if (temp_dc >= off_at) {
        return false;
    }
    return temp_dc < on_below || s.last_heater;
}

/* 4.1 */
static bool heater_output(int32_t temp_dc)
{
    switch (s.state) {
    case ST_PREHEAT:
        return thermostat(temp_dc, TEMP_TARGET_DC, TEMP_TARGET_DC);
    case ST_READY:
    case ST_BREW:
    case ST_HOT_WATER:
        return thermostat(temp_dc, TEMP_REHEAT_DC, TEMP_TARGET_DC);
    case ST_STEAM_HEAT:
        return thermostat(temp_dc, TEMP_STEAM_DC, TEMP_STEAM_DC);
    case ST_STEAM_READY:
    case ST_STEAM:
        return thermostat(temp_dc, TEMP_STEAM_REHEAT_DC, TEMP_STEAM_DC);
    case ST_OFF:
    case ST_COOL:
        break;
    }
    return false;
}

/* 2장의 표 */
static void write_state_display(ctrl_out_t *out)
{
    out->machine_state = 3;
    out->service_state = 0;
    switch (s.state) {
    case ST_OFF:         out->machine_state = 0; break;
    case ST_PREHEAT:     out->machine_state = 1; break;
    case ST_READY:       out->machine_state = 2; break;
    case ST_BREW:        break;
    case ST_HOT_WATER:   out->service_state = 1; break;
    case ST_STEAM_HEAT:  out->service_state = 2; break;
    case ST_STEAM_READY: out->service_state = 3; break;
    case ST_STEAM:       out->service_state = 4; break;
    case ST_COOL:        out->service_state = 5; break;
    }
}

static void write_outputs(const ctrl_in_t *in, ctrl_out_t *out)
{
    const bool pumping = is_pumping();
    int32_t motor = MOTOR_STOP;

    write_state_display(out);
    out->heater_on = heater_output(in->boiler_temp_dc) ? 1 : 0;
    out->grinder_on = 0;
    out->pump_on = pumping ? 1 : 0;
    out->valve_brew = is_extracting() ? 1 : 0;
    out->valve_hot_water = (pumping && !is_extracting()) ? 1 : 0;
    out->valve_steam = s.state == ST_STEAM ? 1 : 0;

    if (s.state == ST_BREW) {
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
static void update_state(const ctrl_in_t *in, const pressed_t *pressed)
{
    if (pressed->power) {
        if (s.state == ST_BREW) {
            s.off_reserved = true;
        } else {
            enter_state(s.state == ST_OFF ? ST_PREHEAT : ST_OFF);
            return;
        }
    }
    if (s.state == ST_OFF) {
        return;
    }
    if (is_pumping()) {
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
        run_ready(in, pressed);
        break;
    case ST_BREW:
        run_brew(in);
        break;
    case ST_HOT_WATER:
        run_hot_water(in, pressed->hot_water);
        break;
    case ST_STEAM_HEAT:
    case ST_STEAM_READY:
    case ST_STEAM:
        run_steam(in, pressed->steam);
        break;
    case ST_COOL:
        run_cooling(in);
        break;
    case ST_OFF:
        break;
    }
}

/* 상태가 바뀌기 전, 꺼짐에서도 매 주기 먼저 한다 (1.3) */
static void update_memory(const ctrl_in_t *in)
{
    /* 유닛이 원위치 방향으로 돌아 도착했으면 원두를 버린 것이다 (3.4) */
    if (s.last_motor == MOTOR_HOME && in->unit_at_home) {
        s.grounds_left = false;
        s.pressure_left = false;
    }
    /* 4.5 */
    if (s.first_cycle && in->boiler_temp_dc >= TEMP_HOT_BOOT_DC) {
        s.cooling_needed = true;
    } else if (!is_steam_state() && in->boiler_temp_dc <= TEMP_COOLED_DC) {
        s.cooling_needed = false;
    }
    s.first_cycle = false;
}

/* 직전 주기 0, 이번 주기 1이면 누름 (1.2) */
static bool detect_press(int32_t button, bool *prev)
{
    const bool now = button != 0;
    const bool pressed = now && !*prev;

    *prev = now;
    return pressed;
}

void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    pressed_t pressed;

    pressed.power = detect_press(in->btn_power, &s.prev_power);
    pressed.espresso = detect_press(in->btn_espresso, &s.prev_espresso);
    pressed.hot_water = detect_press(in->btn_hot_water, &s.prev_hot_water);
    pressed.steam = detect_press(in->btn_steam, &s.prev_steam);

    update_memory(in);
    update_state(in, &pressed);
    write_outputs(in, out);
}

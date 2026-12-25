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

/* 물의 양 (0.1mL) */
#define BREW_VOLUME_DML         400
#define HOT_WATER_VOLUME_DML    2000

/* 물통, 찌꺼기통 (8장) */
#define TANK_LOW_ML             100  /* 미만이면 물 부족 */
#define GROUNDS_FULL_CUPS       10   /* 이상이면 찌꺼기 가득 */
#define GROUNDS_EMPTIED_CYCLES  50   /* 5초: 이상 뺐다 끼우면 비운 것 */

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
    int32_t timer;           /* 분쇄, 압력 빼기에서 지난 주기 수 (멈춘 주기는 빼고) */
    int32_t steam_timer;     /* 스팀 준비, 스팀 분출에서 지난 주기 수 (정리와 겹치므로 따로 둔다) */
    int32_t volume_dml;      /* 추출, 온수 누적 유량 */
    int32_t pump_cycles;     /* 이번 추출, 온수, 식히기에서 펌프를 돌린 주기 수 */
    int32_t no_flow_cycles;  /* 유량 0이 이어진 주기 수 */
    int32_t motor_cycles;    /* 유닛 모터를 last_motor 방향으로 이어서 돌린 주기 수 */
    int32_t cups;            /* 찌꺼기 잔 수 (8.4) */
    int32_t grounds_absent_cycles; /* 찌꺼기통이 빠져 있던 주기 수. 5초에서 멈춘다 */
    int32_t last_motor;      /* 직전 주기 출력 */
    bool last_pump;          /* 직전 주기 출력 */
    bool last_heater;        /* 직전 주기 출력 */
    bool off_reserved;       /* 끄기 예약 (6.2) */
    bool grounds_left;       /* 원두 남음 (3.4) */
    bool pressure_left;      /* 펌프를 돌린 뒤 아직 압력을 빼지 않음 */
    bool cooling_needed;     /* 식힘 필요 (4.5) */
    bool cool_water_failed;  /* 이번 식히기에서 물이 안 나와 멈춤 (5.6) */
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
    s.cups = 0;
    s.grounds_absent_cycles = 0;
    s.last_motor = MOTOR_STOP;
    s.last_pump = false;
    s.last_heater = false;
    s.off_reserved = false;
    s.grounds_left = false;
    s.pressure_left = false;
    s.cooling_needed = false;
    s.cool_water_failed = false;
    /* 첫 주기에 이미 눌려 있으면 누름으로 치지 않는다 (1.2) */
    s.prev_power = true;
    s.prev_espresso = true;
    s.prev_hot_water = true;
    s.prev_steam = true;
}

/* 8.1 */
static bool water_low(const ctrl_in_t *in)
{
    return !in->tank_present || in->tank_level_ml < TANK_LOW_ML;
}

static bool tray_problem(const ctrl_in_t *in)
{
    return !in->tray_present || in->tray_full;
}

static bool grounds_full(void)
{
    return s.cups >= GROUNDS_FULL_CUPS;
}

static void enter_state(state_t next)
{
    /* 분쇄를 시작한 잔은 어떻게 끝나든 한 잔으로 센다 (8.4) */
    if (s.state == ST_BREW && s.brew != BREW_WAIT_UNIT) {
        s.cups++;
    }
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

/* 커피를 만들다가 물받이나 찌꺼기통이 빠져 멈춘 주기인지 (8.3) */
static bool is_brew_paused(const ctrl_in_t *in)
{
    return s.state == ST_BREW && (!in->tray_present || !in->grounds_present);
}

/* 이번 주기에 펌프를 켤지 */
static bool is_pumping(const ctrl_in_t *in)
{
    if (s.state == ST_COOL) {
        return !s.cool_water_failed && !water_low(in) && !tray_problem(in);  /* 5.6 */
    }
    return s.state == ST_HOT_WATER || (is_extracting() && !is_brew_paused(in));
}

/* 추출, 온수, 식히기를 시작하는 주기에 부른다 */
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

/* flow_dml은 직전 100ms의 양이므로 직전 주기에 펌프를 켰을 때만 센다 (5.2, 7.1) */
static void measure_flow(const ctrl_in_t *in)
{
    if (!s.last_pump) {
        s.no_flow_cycles = 0;
        return;
    }
    s.pump_cycles++;
    if (in->flow_dml > 0) {
        s.volume_dml += in->flow_dml;
        s.no_flow_cycles = 0;
    } else {
        s.no_flow_cycles++;
    }
}

/* 추출이나 온수에서 물이 바닥남 (7.1). 이상이 아니라 8.3대로 끝낸다. */
static bool water_ran_out(const ctrl_in_t *in)
{
    return s.no_flow_cycles >= FAULT_NO_FLOW_CYCLES && water_low(in);
}

/* 물이 안 나오거나, 제한 시간 동안 돌려도 양이 모자람 */
static bool pour_failed(const ctrl_in_t *in, int32_t limit_cycles, int32_t target_dml)
{
    if (!in->tank_present || water_ran_out(in)) {
        return false;
    }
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
        return pour_failed(in, FAULT_BREW_CYCLES, BREW_VOLUME_DML);
    }
    if (s.state == ST_HOT_WATER) {
        return pour_failed(in, FAULT_HOT_WATER_CYCLES, HOT_WATER_VOLUME_DML);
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
 * 찌꺼기통이 빠져 있는 동안에는 그대로 멈춰 둔다 (8.5). */
static void run_cleaning(const ctrl_in_t *in)
{
    if (!in->grounds_present) {
        return;
    }
    advance_cleaning(in);
    if (s.clean != CLEAN_IDLE) {
        return;
    }
    if (!in->unit_at_home) {
        /* 뺄 압력이 없으면 세워 두지 않고 바로 돌린다 */
        s.clean = s.pressure_left ? CLEAN_RELEASE : CLEAN_RETURN;
        s.timer = 0;
        advance_cleaning(in);
    } else if (s.grounds_left) {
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

/* 버튼을 받는 조건은 8.2 */
static void run_ready(const ctrl_in_t *in, const pressed_t *pressed)
{
    const bool water_allowed = !water_low(in) && !tray_problem(in);
    const bool brew_allowed = water_allowed && !grounds_full() && in->grounds_present;

    run_cleaning(in);
    if (in->boiler_temp_dc < TEMP_READY_MIN_DC) {
        enter_state(ST_PREHEAT);
    } else if (pressed->espresso && brew_allowed) {
        enter_state(ST_BREW);
        s.brew = BREW_WAIT_UNIT;
        start_grind_if_unit_ready();
    } else if (pressed->hot_water && water_allowed) {
        enter_state(ST_HOT_WATER);
        reset_flow();
    } else if (pressed->steam) {
        enter_state(ST_STEAM_HEAT);
        s.cooling_needed = true;
    }
}

/* 5.4, 8.3 */
static void run_hot_water(const ctrl_in_t *in, bool hot_water_pressed)
{
    run_cleaning(in);
    if (hot_water_pressed || s.volume_dml >= HOT_WATER_VOLUME_DML ||
        !in->tank_present || !in->tray_present || water_ran_out(in)) {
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
    } else if (s.no_flow_cycles >= COOL_NO_FLOW_CYCLES &&
               !water_low(in) && !tray_problem(in)) {
        s.cool_water_failed = true;  /* 물 없이 저절로 식기를 기다린다 */
    }
}

/* 한 잔이 끝나거나 취소가 끝남 (5.3) */
static void finish_brew(const ctrl_in_t *in)
{
    if (s.off_reserved) {
        enter_state(ST_OFF);
    } else {
        enter_ready_or_preheat(in);
    }
}

/* 물통이 빠졌거나 물이 바닥남 (8.3) */
static bool brew_must_cancel(const ctrl_in_t *in)
{
    switch (s.brew) {
    case BREW_WAIT_UNIT:
    case BREW_GRIND:
    case BREW_PRESS:
        return !in->tank_present;
    case BREW_EXTRACT:
        return !in->tank_present || water_ran_out(in);
    case BREW_RELEASE:
    case BREW_RETURN:
        break;               /* 물을 더 쓰지 않는다 */
    }
    return false;
}

/* 취소: 유닛을 원위치로 돌릴 단계로 보내거나, 돌릴 것이 없으면 바로 끝낸다 (8.3) */
static void cancel_brew(const ctrl_in_t *in)
{
    if (s.brew == BREW_WAIT_UNIT) {
        run_cleaning(in);        /* 정리는 다음 상태에서도 이어진다 */
        finish_brew(in);
    } else if (s.brew == BREW_GRIND) {
        finish_brew(in);         /* 갈린 원두는 다음 주기부터 유닛 정리로 버린다 */
    } else if (s.brew == BREW_PRESS) {
        s.brew = BREW_RETURN;
    } else {
        s.brew = BREW_RELEASE;
        s.timer = 0;
    }
}

/* 조건이 참이 된 주기에 바로 다음 단계로 넘어간다 (5.1). */
static void run_brew(const ctrl_in_t *in)
{
    if (brew_must_cancel(in)) {
        cancel_brew(in);
        if (s.state != ST_BREW) {
            return;
        }
    }
    if (is_brew_paused(in)) {
        return;
    }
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
        if (s.volume_dml < BREW_VOLUME_DML) {
            return;
        }
        s.brew = BREW_RELEASE;   /* 펌프를 멈춘 이번 주기가 첫 주기 */
        s.timer = 0;
    }
    if (s.brew == BREW_RELEASE) {
        if (s.timer < PRESSURE_RELEASE_CYCLES) {
            s.timer++;
            return;
        }
        s.pressure_left = false;
        s.brew = BREW_RETURN;
    }
    if (in->unit_at_home) {
        finish_brew(in);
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

/* 8.1 */
static void write_service_lamps(const ctrl_in_t *in, ctrl_out_t *out)
{
    const bool on = s.state != ST_OFF;

    out->need_water = (on && water_low(in)) ? 1 : 0;
    out->need_tray = (on && tray_problem(in)) ? 1 : 0;
    out->need_grounds = (on && grounds_full()) ? 1 : 0;
}

/* 한 잔 만들기나 유닛 정리에서 유닛 모터를 돌릴 방향 */
static int32_t motor_output(const ctrl_in_t *in)
{
    if (is_brew_paused(in)) {
        return MOTOR_STOP;
    }
    if (s.state == ST_BREW && s.brew == BREW_PRESS) {
        return MOTOR_PRESS;
    }
    if (s.state == ST_BREW && s.brew == BREW_RETURN) {
        return MOTOR_HOME;
    }
    if (!in->grounds_present) {
        return MOTOR_STOP;       /* 정리를 멈춰 둔다 (8.5) */
    }
    if (s.clean == CLEAN_PRESS) {
        return MOTOR_PRESS;
    }
    return s.clean == CLEAN_RETURN ? MOTOR_HOME : MOTOR_STOP;
}

static void write_outputs(const ctrl_in_t *in, ctrl_out_t *out)
{
    const bool pumping = is_pumping(in);
    const bool grinding = s.state == ST_BREW && s.brew == BREW_GRIND && !is_brew_paused(in);
    const int32_t motor = motor_output(in);

    write_state_display(out);
    write_service_lamps(in, out);
    out->heater_on = heater_output(in->boiler_temp_dc) ? 1 : 0;
    out->grinder_on = grinding ? 1 : 0;
    out->unit_motor = motor;
    out->pump_on = pumping ? 1 : 0;
    out->valve_brew = (pumping && is_extracting()) ? 1 : 0;
    out->valve_hot_water = (pumping && !is_extracting()) ? 1 : 0;
    out->valve_steam = s.state == ST_STEAM ? 1 : 0;

    if (motor == MOTOR_STOP) {
        s.motor_cycles = 0;
    } else if (motor == s.last_motor) {
        s.motor_cycles++;
    } else {
        s.motor_cycles = 1;
    }
    s.last_motor = motor;
    s.last_pump = pumping;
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
    measure_flow(in);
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
    /* 식힘 필요 (4.5, bugs/2.md 1). 커피용 가열은 93.0℃에서 멈추므로, 켰을 때 95.0℃를
     * 넘으면 스팀으로 데워진 것이다. 전에 스팀을 썼는지는 정전 등으로 모를 수 있어
     * 기억에 기대지 않고 온도로 정한다. 과열 판정(7.1)보다 먼저 해야 한다. */
    if (s.state == ST_PREHEAT && in->boiler_temp_dc > TEMP_COOLED_DC) {
        s.cooling_needed = true;
    } else if (!is_steam_state() && in->boiler_temp_dc <= TEMP_COOLED_DC) {
        s.cooling_needed = false;
    }
    /* 찌꺼기통을 5초 이상 뺐다가 끼우면 비운 것이다 (8.4) */
    if (!in->grounds_present) {
        if (s.grounds_absent_cycles < GROUNDS_EMPTIED_CYCLES) {
            s.grounds_absent_cycles++;
        }
    } else {
        if (s.grounds_absent_cycles >= GROUNDS_EMPTIED_CYCLES) {
            s.cups = 0;
        }
        s.grounds_absent_cycles = 0;
    }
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

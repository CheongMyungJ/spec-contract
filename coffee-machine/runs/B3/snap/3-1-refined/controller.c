/* 전자동 커피머신 제어기. 괄호 안 번호는 requirements.md의 항목 번호다. */
#include "controller.h"

/* 시간은 모두 100ms 주기 수, 온도는 0.1℃, 유량은 0.1mL 단위 */
#define TEMP_READY          930   /* 준비가 되는 온도, 히터를 끄는 온도 */
#define TEMP_HEATER_ON      920   /* 이 온도 미만이면 히터를 켠다 */
#define TEMP_READY_LOST     880   /* 이 온도 미만이면 준비를 잃는다 */
#define GRIND_CYCLES        70
#define RELEASE_CYCLES      20
#define BREW_VOLUME         400
#define HOT_WATER_VOLUME    2000
#define TEMP_COOL_DONE      950   /* 이 온도보다 높으면 추출 온도로 식힌다 */
#define TEMP_STEAM          1300  /* 스팀 준비가 되는 온도, 스팀 중 히터를 끄는 온도 */
#define TEMP_STEAM_HOLD     1290  /* 스팀 준비·분출 중 이 온도 미만이면 히터를 켠다 */
#define STEAM_READY_CYCLES  1800
#define STEAM_ON_CYCLES     1200

/* 이상 감지 수치(6장): 시제품 측정 뒤 조정할 값 */
#define FAULT_NO_FLOW_CYCLES  100
#define FAULT_BREW_CYCLES     600
#define FAULT_MOTOR_CYCLES    150
#define FAULT_TEMP_HIGH       1500
#define FAULT_TEMP_LOW        (-50)
#define FAULT_TEMP_CYCLES     10
#define FAULT_PREHEAT_CYCLES  6000
#define FAULT_HOT_WATER_CYCLES   3000
#define FAULT_STEAM_HEAT_CYCLES  6000

typedef enum {
    ST_OFF,
    ST_PREHEAT,
    ST_READY,
    ST_CUP,         /* 에스프레소 만드는 중 (4장) */
    ST_HOT_WATER,   /* 온수 나오는 중 (7장) */
    ST_STEAM_HEAT,  /* 스팀 데우는 중 (8장) */
    ST_STEAM_READY, /* 스팀 준비 */
    ST_STEAM_ON,    /* 스팀 분출 중 */
    ST_COOLING      /* 추출 온도로 식히는 중 (9장) */
} state_t;

/* 상태별 표시 값 (2장) */
static const struct { int32_t machine, service; } display[] = {
    [ST_OFF]         = { 0, 0 },
    [ST_PREHEAT]     = { 1, 0 },
    [ST_READY]       = { 2, 0 },
    [ST_CUP]         = { 3, 0 },
    [ST_HOT_WATER]   = { 3, 1 },
    [ST_STEAM_HEAT]  = { 3, 2 },
    [ST_STEAM_READY] = { 3, 3 },
    [ST_STEAM_ON]    = { 3, 4 },
    [ST_COOLING]     = { 1, 5 }
};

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
    state_t state;
    int32_t state_cycles;   /* 현재 상태를 연속 출력한 주기 수 */
    stage_t stage;          /* ST_CUP일 때만 의미가 있다 */
    int32_t stage_cycles;   /* 현재 단계를 출력한 주기 수 */
    int32_t volume;         /* 추출·온수 누적 유량 */
    int32_t no_flow_cycles;
    int32_t pump;           /* 직전 주기의 펌프 출력 */
    int32_t cool_no_water;  /* 물이 없어 저절로 식는 중 (9.5) */
    int32_t homing;         /* 켤 때의 원위치 복귀 중 (5장) */
    int32_t off_reserved;   /* 끝나면 끄기 (2.7) */
    int32_t aborting;       /* 중단 절차 (6.8) */
    int32_t heater;
    int32_t motor;          /* 직전 주기의 모터 출력 */
    int32_t motor_cycles;   /* 같은 방향으로 연속 출력한 주기 수 */
    int32_t bad_temp_cycles;
} machine_t;

/* 0으로 채운 상태가 꺼짐이다. 직전 버튼 값은 꺼져도 유지한다. */
static machine_t m;
static int32_t prev_power = 1;
static int32_t prev_espresso = 1;
static int32_t prev_hot_water = 1;
static int32_t prev_steam = 1;

/* 이번 주기에 새로 눌린 버튼 */
typedef struct {
    int32_t espresso, hot_water, steam;
} pressed_t;

static void turn_off(void)
{
    static const machine_t off = { 0 };
    m = off;
}

static void enter_state(state_t state)
{
    m.state = state;
    m.state_cycles = 0;
    if (state == ST_HOT_WATER || state == ST_COOLING) {
        m.volume = 0;
        m.no_flow_cycles = 0;
        m.cool_no_water = 0;
    }
}

/* 추출이나 온수가 끝나거나 다 식었을 때의 다음 상태 (4.4, 7.5, 9.3) */
static void enter_idle(int32_t temp)
{
    enter_state(temp >= TEMP_READY_LOST ? ST_READY : ST_PREHEAT);
}

/* 스팀이 끝났을 때의 다음 상태 (8.4) */
static void end_steam(int32_t temp)
{
    if (temp > TEMP_COOL_DONE) {
        enter_state(ST_COOLING);
    } else {
        enter_idle(temp);
    }
}

static void turn_on(const ctrl_in_t *in)
{
    turn_off();
    enter_state(in->boiler_temp_dc > TEMP_COOL_DONE ? ST_COOLING : ST_PREHEAT);   /* 9.2 */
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
        m.state_cycles >= FAULT_PREHEAT_CYCLES) {
        turn_off();
        return;
    }
    if (m.state == ST_STEAM_HEAT && temp < TEMP_STEAM &&           /* 6.14 */
        m.state_cycles >= FAULT_STEAM_HEAT_CYCLES) {
        turn_off();
        return;
    }
    if (bad_temp) {                                                /* 6.5 */
        if (m.state != ST_CUP || m.stage == STAGE_HOMING) {
            turn_off();
            return;
        }
        abort_cup = 1;
    }
    if (m.pump) {
        /* 유량은 펌프를 켠 다음 주기의 값부터 센다 (4.3, 7.2, 9.4) */
        int32_t no_flow;

        m.no_flow_cycles = in->flow_dml == 0 ? m.no_flow_cycles + 1 : 0;
        no_flow = m.no_flow_cycles >= FAULT_NO_FLOW_CYCLES;        /* 6.1 */
        if (m.state == ST_COOLING) {
            m.cool_no_water = no_flow;                             /* 9.5 */
        } else {
            m.volume += in->flow_dml;
            if (m.state == ST_HOT_WATER) {
                if (no_flow ||
                    (m.state_cycles >= FAULT_HOT_WATER_CYCLES &&   /* 6.13 */
                     m.volume < HOT_WATER_VOLUME)) {
                    turn_off();
                    return;
                }
            } else if (no_flow ||
                       (m.stage_cycles >= FAULT_BREW_CYCLES &&     /* 6.2 */
                        m.volume < BREW_VOLUME)) {
                abort_cup = 1;
            }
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
        enter_idle(in->boiler_temp_dc);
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

/* 받지 않는 상태에서 눌린 버튼은 그냥 버려진다 (1.4, 2.9). */
static void advance_state(const ctrl_in_t *in, const pressed_t *pressed)
{
    int32_t temp = in->boiler_temp_dc;

    if (in->unit_at_home) {
        m.homing = 0;
    }
    switch (m.state) {
    case ST_OFF:
        break;
    case ST_PREHEAT:
        if (temp >= TEMP_READY) {
            enter_state(ST_READY);
        }
        break;
    case ST_READY:
        if (temp < TEMP_READY_LOST) {
            enter_state(ST_PREHEAT);
        } else if (pressed->espresso) {
            enter_state(ST_CUP);
            m.homing = 0;   /* 남은 복귀는 원위치 대기 단계가 이어받는다 (5.3) */
            enter_stage(STAGE_HOMING);
            advance_cup(in);
        } else if (pressed->hot_water) {
            enter_state(ST_HOT_WATER);
        } else if (pressed->steam) {
            enter_state(ST_STEAM_HEAT);
        }
        break;
    case ST_CUP:
        advance_cup(in);
        break;
    case ST_HOT_WATER:
        if (pressed->hot_water || m.volume >= HOT_WATER_VOLUME) {
            enter_idle(temp);
        }
        break;
    case ST_STEAM_HEAT:
        if (pressed->steam) {   /* 온도 도달과 겹치면 취소가 우선 (8.2) */
            end_steam(temp);
        } else if (temp >= TEMP_STEAM) {
            enter_state(ST_STEAM_READY);
        }
        break;
    case ST_STEAM_READY:
        if (pressed->steam) {   /* 제한 시간과 겹치면 분출이 우선 (8.2) */
            enter_state(ST_STEAM_ON);
        } else if (m.state_cycles >= STEAM_READY_CYCLES) {
            end_steam(temp);
        }
        break;
    case ST_STEAM_ON:
        if (pressed->steam || m.state_cycles >= STEAM_ON_CYCLES) {
            end_steam(temp);
        }
        break;
    case ST_COOLING:
        if (pressed->steam) {   /* 9.6 */
            enter_state(ST_STEAM_HEAT);
        } else if (temp <= TEMP_COOL_DONE) {
            enter_idle(temp);
        }
        break;
    }
}

/* on_below 미만이면 켜고 off_at 이상이면 끈다. 그 사이면 직전 출력을 유지한다. */
static void regulate(int32_t temp, int32_t on_below, int32_t off_at)
{
    if (temp >= off_at) {
        m.heater = 0;
    } else if (temp < on_below) {
        m.heater = 1;
    }
}

static void update_heater(int32_t temp)
{
    if (m.state == ST_OFF || m.state == ST_COOLING || m.aborting) {
        m.heater = 0;
    } else if (m.state == ST_STEAM_HEAT) {
        regulate(temp, TEMP_STEAM, TEMP_STEAM);
    } else if (m.state == ST_STEAM_READY || m.state == ST_STEAM_ON) {
        regulate(temp, TEMP_STEAM_HOLD, TEMP_STEAM);
    } else {
        regulate(temp, TEMP_HEATER_ON, TEMP_READY);
    }
}

/* 상태에서 출력을 만들고, 출력한 주기 수를 센다. */
static void write_outputs(ctrl_out_t *out)
{
    int32_t cup = m.state == ST_CUP;
    int32_t motor = MOTOR_STOP;

    if (cup && m.stage == STAGE_RAISE) {
        motor = MOTOR_PRESS;
    } else if (m.homing ||
               (cup && (m.stage == STAGE_HOMING || m.stage == STAGE_RETURN))) {
        motor = MOTOR_HOME;
    }

    out->machine_state = display[m.state].machine;
    out->service_state = display[m.state].service;
    out->heater_on = m.heater;
    out->grinder_on = cup && m.stage == STAGE_GRIND;
    out->unit_motor = motor;
    out->valve_brew = cup && m.stage == STAGE_BREW;
    out->valve_hot_water = m.state == ST_HOT_WATER ||
                           (m.state == ST_COOLING && !m.cool_no_water);
    out->valve_steam = m.state == ST_STEAM_ON;
    out->pump_on = out->valve_brew || out->valve_hot_water;

    if (motor != m.motor) {
        m.motor_cycles = 0;
    }
    if (motor != MOTOR_STOP) {
        m.motor_cycles++;
    }
    m.motor = motor;
    m.pump = out->pump_on;
    if (m.state_cycles < INT32_MAX) {   /* 준비와 식히는 중은 끝없이 이어질 수 있다 */
        m.state_cycles++;
    }
    if (cup) {
        m.stage_cycles++;
    }
}

void ctrl_init(void)
{
    turn_off();
    prev_power = 1;      /* 전원이 들어올 때 눌려 있던 버튼은 무시한다 (1.3) */
    prev_espresso = 1;
    prev_hot_water = 1;
    prev_steam = 1;
}

void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    int32_t power_pressed = in->btn_power && !prev_power;
    pressed_t pressed;
    int32_t just_on = 0;

    /* 전원 버튼과 같은 주기에 눌린 버튼은 버린다 (1.5) */
    pressed.espresso = in->btn_espresso && !prev_espresso && !power_pressed;
    pressed.hot_water = in->btn_hot_water && !prev_hot_water && !power_pressed;
    pressed.steam = in->btn_steam && !prev_steam && !power_pressed;

    prev_power = in->btn_power;
    prev_espresso = in->btn_espresso;
    prev_hot_water = in->btn_hot_water;
    prev_steam = in->btn_steam;

    if (power_pressed) {
        if (m.state == ST_OFF) {
            turn_on(in);
            just_on = 1;
        } else if (m.state == ST_CUP) {
            m.off_reserved = 1;
        } else {
            turn_off();
        }
    }
    if (m.state != ST_OFF) {
        check_faults(in);
    }
    if (m.state != ST_OFF && !just_on) {   /* 켜진 주기의 상태를 유지한다 (2.2, 9.3) */
        advance_state(in, &pressed);
    }
    update_heater(in->boiler_temp_dc);
    write_outputs(out);
}

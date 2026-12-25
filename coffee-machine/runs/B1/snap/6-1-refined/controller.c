/* 전자동 커피머신 제어. 주석의 번호는 requirements.md의 절 번호다. */
#include "controller.h"
#include <stdbool.h>

/* 시간 (100ms 주기 수) */
#define GRIND_WEAK_CYCLES       50   /* 5초 */
#define GRIND_NORMAL_CYCLES     70   /* 7초 */
#define GRIND_STRONG_CYCLES     90   /* 9초 */
#define GRIND_TWO_CUP_CYCLES    100  /* 10초: 추출 유닛에 들어가는 한도이기도 하다 */
#define PRESSURE_RELEASE_CYCLES 20   /* 2초 */
#define STEAM_READY_CYCLES      1800 /* 3분 */
#define STEAM_CYCLES            1200 /* 120초 */
#define SHORT_WATER_LAMP_CYCLES 50   /* 5초: 아메리카노 총량이 모자랄 때의 표시 (8.1) */
#define OFF_RINSE_WAIT_CYCLES   600  /* 60초: 끌 때 헹굴 수 있기를 기다리는 한도 (5.7) */
#define AUTO_OFF_CYCLES         18000 /* 30분: 쓰지 않으면 끈다 (6.3) */

/* 온도 (0.1℃) */
#define TEMP_TARGET_DC          930  /* 이상이면 히터 끔, 예열 완료 */
#define TEMP_REHEAT_DC          920  /* 미만이면 히터 다시 켬 */
#define TEMP_READY_MIN_DC       880  /* 미만이면 예열 중으로 */
#define TEMP_STEAM_DC           1300 /* 이상이면 스팀 준비, 히터 끔 */
#define TEMP_STEAM_REHEAT_DC    1290 /* 스팀 준비/분출에서 미만이면 히터 다시 켬 */
#define TEMP_COOLED_DC          950  /* 이하이면 다 식음 */
#define TEMP_RINSE_SKIP_DC      600  /* 켠 순간 이상이면 켤 때 헹굼을 생략 (5.7) */

/* 물의 양 (0.1mL). 추출량과 아메리카노의 온수량은 한 잔 기준이고 2잔이면 두 배다. */
#define BREW_VOLUME_DML         400
#define AMERICANO_WATER_DML     1200
#define HOT_WATER_VOLUME_DML    2000
#define RINSE_VOLUME_DML        300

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
#define FAULT_BREW_CYCLES       600  /* 60초, 한 잔 기준 */
#define FAULT_AMERICANO_WATER_CYCLES 1800 /* 180초, 한 잔 기준 */
#define FAULT_HOT_WATER_CYCLES  3000 /* 300초 */
#define FAULT_RINSE_CYCLES      450  /* 45초 */
#define COOL_NO_FLOW_CYCLES     50   /* 5초: 식히기에서 물을 포기함 (5.6) */

typedef enum {
    ST_OFF, ST_PREHEAT, ST_READY, ST_BREW,
    ST_HOT_WATER, ST_STEAM_HEAT, ST_STEAM_READY, ST_STEAM, ST_COOL,
    ST_START_RINSE_WAIT, ST_START_RINSE,              /* 켤 때 헹굼 대기, 켤 때 헹굼 */
    ST_OFF_COOL, ST_OFF_RINSE_WAIT, ST_OFF_RINSE      /* 끄는 중 (6.1) */
} state_t;
enum { MOTOR_STOP = 0, MOTOR_PRESS = 1, MOTOR_HOME = 2 };

typedef enum {
    BREW_WAIT_UNIT,          /* 유닛 정리가 끝나 원위치에 오기를 기다림 */
    BREW_GRIND, BREW_PRESS, BREW_EXTRACT, BREW_RELEASE,
    BREW_RETURN              /* 유닛 복귀. 아메리카노는 온수 더하기도 함께 한다 (5.1 ⑤, ⑥) */
} brew_step_t;

typedef enum { CLEAN_IDLE, CLEAN_RELEASE, CLEAN_PRESS, CLEAN_RETURN } clean_step_t;

static struct {
    state_t state;
    brew_step_t brew;        /* ST_BREW에서만 의미 있음 */
    bool americano;          /* 만드는 커피가 아메리카노 */
    bool water_due;          /* 아메리카노의 온수를 아직 다 내보내지 않음. 취소하면 지운다 */
    bool unit_returned;      /* BREW_RETURN에서 유닛이 원위치에 옴 */
    int32_t cups_making;     /* 만드는 잔 수, 1 또는 2 */
    int32_t grind_cycles;    /* 이 커피의 분쇄 시간 */
    int32_t short_water_lamp; /* 총량 부족 표시가 남은 주기 수 (8.1) */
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
    int32_t rinse_dml;       /* 헹굼 누적 유량. 대기했다가 이어 해도 유지한다 (5.7) */
    int32_t rinse_pump_cycles; /* 헹굼에서 펌프를 돌린 주기 수 */
    int32_t rinse_wait_cycles; /* 끌 때 헹굼 대기에서 지난 주기 수 */
    int32_t idle_cycles;     /* 쓰지 않은 시간 (6.3) */
    bool start_rinse_due;    /* 켤 때 헹굼 남음 (5.7) */
    bool coffee_brewed;      /* 커피 뽑음 (5.7) */
    bool been_ready;         /* 켠 뒤 한 번이라도 준비가 됨 (6.3) */
    bool off_reserved;       /* 끄기 예약 (6.2) */
    bool grounds_left;       /* 원두 남음 (3.4) */
    bool pressure_left;      /* 펌프를 돌린 뒤 아직 압력을 빼지 않음 */
    bool cooling_needed;     /* 식힘 필요 (4.5) */
    bool cool_water_failed;  /* 이번 식히기에서 물이 안 나와 멈춤 (5.6) */
    bool prev_power;
    bool prev_espresso;
    bool prev_americano;
    bool prev_hot_water;
    bool prev_steam;
} s;

/* 이번 주기에 새로 눌린 버튼 */
typedef struct { bool power, espresso, americano, hot_water, steam; } pressed_t;

void ctrl_init(void)
{
    s.state = ST_OFF;
    s.brew = BREW_GRIND;
    s.americano = false;
    s.water_due = false;
    s.unit_returned = false;
    s.cups_making = 1;
    s.grind_cycles = 0;
    s.short_water_lamp = 0;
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
    s.rinse_dml = 0;
    s.rinse_pump_cycles = 0;
    s.rinse_wait_cycles = 0;
    s.idle_cycles = 0;
    s.start_rinse_due = false;
    s.coffee_brewed = false;
    s.been_ready = false;
    s.off_reserved = false;
    s.grounds_left = false;
    s.pressure_left = false;
    s.cooling_needed = false;
    s.cool_water_failed = false;
    /* 첫 주기에 이미 눌려 있으면 누름으로 치지 않는다 (1.2) */
    s.prev_power = true;
    s.prev_espresso = true;
    s.prev_americano = true;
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
    /* 분쇄를 시작한 커피는 어떻게 끝나든 만들려던 잔 수만큼 센다 (8.4) */
    if (s.state == ST_BREW && s.brew != BREW_WAIT_UNIT) {
        s.cups += s.cups_making;
    }
    s.state = next;
    if (next == ST_OFF) {
        s.clean = CLEAN_IDLE;
        s.off_reserved = false;
        s.short_water_lamp = 0;
        s.start_rinse_due = false;
        s.coffee_brewed = false;
        s.been_ready = false;
    } else if (next == ST_READY) {
        s.been_ready = true;
    }
}

static bool is_rinsing(void)
{
    return s.state == ST_START_RINSE || s.state == ST_OFF_RINSE;
}

static bool is_cooling(void)
{
    return s.state == ST_COOL || s.state == ST_OFF_COOL;
}

/* 끄는 중 (6.1) */
static bool is_shutting_down(void)
{
    return s.state == ST_OFF_COOL || s.state == ST_OFF_RINSE_WAIT || s.state == ST_OFF_RINSE;
}

/* 찌꺼기통이 없어 유닛 정리를 못 하므로 유닛을 원위치에 둘 수 없음 (5.7) */
static bool unit_cleaning_blocked(const ctrl_in_t *in)
{
    return !in->grounds_present &&
           (!in->unit_at_home || s.grounds_left || s.clean != CLEAN_IDLE);
}

/* 헹굼을 시작하거나 이어서 할 수 있는 조건 (5.7) */
static bool can_rinse(const ctrl_in_t *in)
{
    return !water_low(in) && !tray_problem(in) && !unit_cleaning_blocked(in);
}

/* 헹굴 수 있으면 rinse로, 없으면 wait로 */
static void enter_rinse_or_wait(const ctrl_in_t *in, state_t rinse, state_t wait)
{
    enter_state(can_rinse(in) ? rinse : wait);
    s.no_flow_cycles = 0;        /* 식히기에서 세던 것을 잇지 않는다 */
    s.rinse_wait_cycles = 0;
}

/* 준비가 된다. 켤 때 헹굼이 남아 있으면 그것을 먼저 한다 (2장). */
static void enter_ready(const ctrl_in_t *in)
{
    if (s.start_rinse_due) {
        enter_rinse_or_wait(in, ST_START_RINSE, ST_START_RINSE_WAIT);
    } else {
        enter_state(ST_READY);
    }
}

/* 음료나 켤 때 헹굼이 끝났거나 다 식었을 때 (5.3, 5.5, 5.6) */
static void enter_ready_or_preheat(const ctrl_in_t *in)
{
    if (in->boiler_temp_dc >= TEMP_READY_MIN_DC) {
        enter_ready(in);
    } else {
        enter_state(ST_PREHEAT);
    }
}

static bool is_extracting(void)
{
    return s.state == ST_BREW && s.brew == BREW_EXTRACT;
}

/* 아메리카노에 온수를 더하는 중 (5.1 ⑥) */
static bool is_adding_water(void)
{
    return s.state == ST_BREW && s.brew == BREW_RETURN && s.water_due;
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
    if (is_cooling()) {
        return !s.cool_water_failed && !water_low(in) && !tray_problem(in);  /* 5.6 */
    }
    if (is_rinsing()) {
        /* 유닛이 원위치에 있고 정리할 것이 없을 때만 흘린다 (5.7) */
        return in->unit_at_home && s.clean == CLEAN_IDLE && !s.grounds_left;
    }
    return s.state == ST_HOT_WATER ||
           ((is_extracting() || is_adding_water()) && !is_brew_paused(in));
}

/* 추출, 온수(아메리카노의 온수 포함), 식히기를 시작하는 주기에 부른다 */
static void reset_flow(void)
{
    s.volume_dml = 0;
    s.pump_cycles = 0;
    s.no_flow_cycles = 0;
}

/* next는 식히기 또는 끌 때 식히기 */
static void enter_cooling(state_t next)
{
    enter_state(next);
    s.cool_water_failed = false;
    reset_flow();
}

/* flow_dml은 직전 100ms의 양이므로 직전 주기에 펌프를 켰을 때만 센다 (5.2, 7.1) */
static void measure_flow(const ctrl_in_t *in)
{
    const int32_t flow_dml = in->flow_dml > 0 ? in->flow_dml : 0;

    if (!s.last_pump) {
        s.no_flow_cycles = 0;
        return;
    }
    /* 여기서 상태는 아직 직전 주기의 것이다 */
    if (is_rinsing()) {
        s.rinse_pump_cycles++;
        s.rinse_dml += flow_dml;
    } else {
        s.pump_cycles++;
        s.volume_dml += flow_dml;
    }
    if (flow_dml > 0) {
        s.no_flow_cycles = 0;
    } else {
        s.no_flow_cycles++;
    }
}

/* 추출, 온수, 헹굼에서 물이 바닥남 (7.1). 이상이 아니라 8.3대로 끝낸다. */
static bool water_ran_out(const ctrl_in_t *in)
{
    return s.no_flow_cycles >= FAULT_NO_FLOW_CYCLES && water_low(in);
}

/* 물이 안 나오거나, 펌프를 제한 시간 동안 돌렸는데도(timed_out) 양이 모자람 */
static bool pour_failed(const ctrl_in_t *in, bool timed_out, bool short_volume)
{
    if (!in->tank_present || water_ran_out(in)) {
        return false;
    }
    return s.no_flow_cycles >= FAULT_NO_FLOW_CYCLES ||
           (timed_out && short_volume);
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
        return pour_failed(in, s.pump_cycles >= FAULT_BREW_CYCLES * s.cups_making,
                           s.volume_dml < BREW_VOLUME_DML * s.cups_making);
    }
    if (is_adding_water()) {
        return pour_failed(in, s.pump_cycles >= FAULT_AMERICANO_WATER_CYCLES * s.cups_making,
                           s.volume_dml < AMERICANO_WATER_DML * s.cups_making);
    }
    if (s.state == ST_HOT_WATER) {
        return pour_failed(in, s.pump_cycles >= FAULT_HOT_WATER_CYCLES,
                           s.volume_dml < HOT_WATER_VOLUME_DML);
    }
    if (is_rinsing()) {
        return pour_failed(in, s.rinse_pump_cycles >= FAULT_RINSE_CYCLES,
                           s.rinse_dml < RINSE_VOLUME_DML);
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

static void reset_rinse_flow(void)
{
    s.rinse_dml = 0;
    s.rinse_pump_cycles = 0;
}

/* 꺼짐에서 전원 버튼을 누름 (3.1, 5.7) */
static void power_on(const ctrl_in_t *in)
{
    enter_state(ST_PREHEAT);
    s.start_rinse_due = in->boiler_temp_dc < TEMP_RINSE_SKIP_DC;
    reset_rinse_flow();
}

/* "끄기" (6.1): 커피를 뽑았으면 필요할 때 식히고, 헹군 다음 꺼진다 */
static void begin_shutdown(const ctrl_in_t *in)
{
    s.off_reserved = false;
    reset_rinse_flow();
    if (!s.coffee_brewed) {
        enter_state(ST_OFF);
    } else if (s.cooling_needed && in->boiler_temp_dc > TEMP_COOLED_DC) {
        enter_cooling(ST_OFF_COOL);
    } else {
        enter_rinse_or_wait(in, ST_OFF_RINSE, ST_OFF_RINSE_WAIT);
    }
}

/* 준비 여부는 온도(와 식힘 필요)만으로 정한다. 유닛 정리는 준비가 된 뒤에도 이어진다. */
static void run_preheat(const ctrl_in_t *in)
{
    run_cleaning(in);
    if (s.cooling_needed) {
        enter_cooling(ST_COOL);
    } else if (in->boiler_temp_dc >= TEMP_TARGET_DC) {
        enter_ready(in);
    }
}

/* 5.1의 표 */
static int32_t grind_cycles_for(int32_t cups, int32_t strength)
{
    if (cups == 2) {
        return GRIND_TWO_CUP_CYCLES;
    }
    switch (strength) {
    case 1:  return GRIND_WEAK_CYCLES;
    case 3:  return GRIND_STRONG_CYCLES;
    default: return GRIND_NORMAL_CYCLES;
    }
}

/* 농도는 버튼을 누른 때가 아니라 분쇄를 시작하는 주기에 읽는다 (5.1) */
static void start_grind_if_unit_ready(const ctrl_in_t *in)
{
    if (s.clean == CLEAN_IDLE) {
        s.brew = BREW_GRIND;
        s.timer = 1;             /* 이번 주기가 분쇄 첫 주기 */
        s.grind_cycles = grind_cycles_for(s.cups_making, in->strength);
        s.grounds_left = true;
    }
}

static void start_brew(const ctrl_in_t *in, bool americano, int32_t cups)
{
    enter_state(ST_BREW);
    s.brew = BREW_WAIT_UNIT;
    s.americano = americano;
    s.water_due = americano;
    s.unit_returned = false;
    s.cups_making = cups;
    start_grind_if_unit_ready(in);
}

/* 버튼을 받는 조건은 8.2 */
static void run_ready(const ctrl_in_t *in, const pressed_t *pressed)
{
    const bool water_allowed = !water_low(in) && !tray_problem(in);
    const bool brew_allowed = water_allowed && !grounds_full() && in->grounds_present;
    const int32_t cups = in->two_cup_sw ? 2 : 1;
    const bool americano_water_enough =
        in->tank_level_ml * 10 >= (BREW_VOLUME_DML + AMERICANO_WATER_DML) * cups;

    run_cleaning(in);
    if (in->boiler_temp_dc < TEMP_READY_MIN_DC) {
        enter_state(ST_PREHEAT);
        return;
    }
    if (pressed->espresso && brew_allowed) {
        start_brew(in, false, cups);
        return;
    }
    if (pressed->americano && in->tank_present && !americano_water_enough) {
        s.short_water_lamp = SHORT_WATER_LAMP_CYCLES;  /* 8.1 */
    }
    if (pressed->americano && brew_allowed && americano_water_enough) {
        start_brew(in, true, cups);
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
        enter_cooling(ST_COOL);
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

/* 식히기 (5.6)와 끌 때 식히기 (6.1) */
static void run_cooling(const ctrl_in_t *in)
{
    run_cleaning(in);
    if (in->boiler_temp_dc <= TEMP_COOLED_DC) {
        if (s.state == ST_OFF_COOL) {
            enter_rinse_or_wait(in, ST_OFF_RINSE, ST_OFF_RINSE_WAIT);
        } else {
            enter_ready_or_preheat(in);
        }
    } else if (s.no_flow_cycles >= COOL_NO_FLOW_CYCLES &&
               !water_low(in) && !tray_problem(in)) {
        s.cool_water_failed = true;  /* 물 없이 저절로 식기를 기다린다 */
    }
}

/* 켤 때 헹굼 대기 (5.7). 시간제한은 없다. */
static void run_start_rinse_wait(const ctrl_in_t *in)
{
    run_cleaning(in);
    if (in->boiler_temp_dc < TEMP_READY_MIN_DC) {
        enter_state(ST_PREHEAT);
    } else if (can_rinse(in)) {
        enter_rinse_or_wait(in, ST_START_RINSE, ST_START_RINSE_WAIT);
    }
}

/* 끌 때 헹굼 대기 (5.7). 60초가 되는 주기에도 헹굴 수 있으면 헹군다. */
static void run_off_rinse_wait(const ctrl_in_t *in)
{
    run_cleaning(in);
    s.rinse_wait_cycles++;
    if (can_rinse(in)) {
        enter_rinse_or_wait(in, ST_OFF_RINSE, ST_OFF_RINSE_WAIT);
    } else if (s.rinse_wait_cycles >= OFF_RINSE_WAIT_CYCLES) {
        enter_state(ST_OFF);
    }
}

/* 두 헹굼 (5.7, 8.3) */
static void run_rinse(const ctrl_in_t *in)
{
    const bool starting = s.state == ST_START_RINSE;

    run_cleaning(in);
    if (s.rinse_dml >= RINSE_VOLUME_DML) {
        if (starting) {
            s.start_rinse_due = false;
            enter_ready_or_preheat(in);
        } else {
            enter_state(ST_OFF);
        }
    } else if (!in->tank_present || !in->tray_present || water_ran_out(in) ||
               unit_cleaning_blocked(in)) {
        /* 이때는 can_rinse도 거짓이므로 대기로 간다 */
        enter_rinse_or_wait(in, s.state, starting ? ST_START_RINSE_WAIT : ST_OFF_RINSE_WAIT);
    }
}

/* 커피가 끝나거나 취소가 끝남 (5.3) */
static void finish_brew(const ctrl_in_t *in)
{
    if (s.off_reserved) {
        begin_shutdown(in);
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
        /* 아메리카노의 온수가 남지 않았으면 물을 더 쓰지 않는다 */
        return s.water_due && (!in->tank_present || water_ran_out(in));
    }
    return false;
}

/* 취소: 유닛을 원위치로 돌릴 단계로 보내거나, 돌릴 것이 없으면 바로 끝낸다 (8.3).
 * 온수를 지우므로 취소한 커피를 다시 취소하지 않는다. */
static void cancel_brew(const ctrl_in_t *in)
{
    s.water_due = false;
    if (s.brew == BREW_WAIT_UNIT) {
        run_cleaning(in);        /* 정리는 다음 상태에서도 이어진다 */
        finish_brew(in);
    } else if (s.brew == BREW_GRIND) {
        finish_brew(in);         /* 갈린 원두는 다음 주기부터 유닛 정리로 버린다 */
    } else if (s.brew == BREW_PRESS) {
        s.brew = BREW_RETURN;
    } else if (s.brew == BREW_EXTRACT) {
        s.brew = BREW_RELEASE;
        s.timer = 0;
    } else if (s.brew == BREW_RETURN && s.unit_returned) {
        finish_brew(in);
    }
    /* 압력 빼기나 복귀 중이면 온수만 빼고 하던 대로 마친다 */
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
        start_grind_if_unit_ready(in);
        return;
    }
    if (s.brew == BREW_GRIND) {
        if (s.timer < s.grind_cycles) {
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
            s.coffee_brewed = true;
        }
        return;
    }
    if (s.brew == BREW_EXTRACT) {
        if (s.volume_dml < BREW_VOLUME_DML * s.cups_making) {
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
        if (s.water_due) {
            reset_flow();        /* 온수 더하기도 이번 주기에 시작한다 */
        }
    }
    /* 복귀와 온수 더하기는 서로 기다리지 않고, 둘 다 끝나면 커피가 끝난다 */
    if (in->unit_at_home) {
        s.unit_returned = true;
    }
    if (s.water_due && s.volume_dml >= AMERICANO_WATER_DML * s.cups_making) {
        s.water_due = false;
    }
    if (s.unit_returned && !s.water_due) {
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
    case ST_START_RINSE_WAIT:
    case ST_START_RINSE:
    case ST_OFF_RINSE_WAIT:
    case ST_OFF_RINSE:
        return thermostat(temp_dc, TEMP_REHEAT_DC, TEMP_TARGET_DC);
    case ST_STEAM_HEAT:
        return thermostat(temp_dc, TEMP_STEAM_DC, TEMP_STEAM_DC);
    case ST_STEAM_READY:
    case ST_STEAM:
        return thermostat(temp_dc, TEMP_STEAM_REHEAT_DC, TEMP_STEAM_DC);
    case ST_OFF:
    case ST_COOL:
    case ST_OFF_COOL:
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
    case ST_COOL:
    case ST_OFF_COOL:    out->service_state = 5; break;
    case ST_START_RINSE_WAIT: out->machine_state = 1; break;
    case ST_START_RINSE:
    case ST_OFF_RINSE_WAIT:
    case ST_OFF_RINSE:   break;
    }
}

/* 8.1 */
static void write_service_lamps(const ctrl_in_t *in, ctrl_out_t *out)
{
    const bool on = s.state != ST_OFF;

    out->need_water = (on && (water_low(in) || s.short_water_lamp > 0)) ? 1 : 0;
    out->need_tray = (on && tray_problem(in)) ? 1 : 0;
    out->need_grounds = (on && grounds_full()) ? 1 : 0;
    if (s.short_water_lamp > 0) {
        s.short_water_lamp--;
    }
}

/* 커피 만들기나 유닛 정리에서 유닛 모터를 돌릴 방향 */
static int32_t motor_output(const ctrl_in_t *in)
{
    if (is_brew_paused(in)) {
        return MOTOR_STOP;
    }
    if (s.state == ST_BREW && s.brew == BREW_PRESS) {
        return MOTOR_PRESS;
    }
    if (s.state == ST_BREW && s.brew == BREW_RETURN) {
        return s.unit_returned ? MOTOR_STOP : MOTOR_HOME;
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
    const bool to_brew_side = is_extracting() || is_rinsing();
    const int32_t motor = motor_output(in);

    write_state_display(out);
    write_service_lamps(in, out);
    out->drink_type = s.state != ST_BREW ? 0 : (s.americano ? 2 : 1);
    out->rinse_active = is_rinsing() ? 1 : 0;
    out->heater_on = heater_output(in->boiler_temp_dc) ? 1 : 0;
    out->grinder_on = grinding ? 1 : 0;
    out->unit_motor = motor;
    out->pump_on = pumping ? 1 : 0;
    out->valve_brew = (pumping && to_brew_side) ? 1 : 0;
    out->valve_hot_water = (pumping && !to_brew_side) ? 1 : 0;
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
    /* 오래 쓰지 않은 것도 전원 버튼을 누른 것으로 본다 (6.3). 끄는 중의 누름은 무시한다. */
    if ((pressed->power || s.idle_cycles >= AUTO_OFF_CYCLES) && !is_shutting_down()) {
        if (s.state == ST_BREW) {
            s.off_reserved = true;
        } else if (s.state == ST_OFF) {
            power_on(in);
            return;
        } else {
            begin_shutdown(in);
            if (s.state != ST_OFF) {
                run_cleaning(in);    /* 하던 정리를 끊지 않는다 (3.3) */
            }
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
    case ST_OFF_COOL:
        run_cooling(in);
        break;
    case ST_START_RINSE_WAIT:
        run_start_rinse_wait(in);
        break;
    case ST_OFF_RINSE_WAIT:
        run_off_rinse_wait(in);
        break;
    case ST_START_RINSE:
    case ST_OFF_RINSE:
        run_rinse(in);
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
    /* 쓰지 않은 시간 (6.3). 처음 준비가 된 뒤, 커피, 온수, 스팀을 쓰지 않는 동안만 센다.
     * 여기서 상태는 직전 주기의 것이다. */
    if (s.been_ready &&
        (s.state == ST_READY || s.state == ST_PREHEAT || s.state == ST_COOL)) {
        s.idle_cycles++;
    } else {
        s.idle_cycles = 0;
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
    pressed.americano = detect_press(in->btn_americano, &s.prev_americano);
    pressed.hot_water = detect_press(in->btn_hot_water, &s.prev_hot_water);
    pressed.steam = detect_press(in->btn_steam, &s.prev_steam);

    update_memory(in);
    update_state(in, &pressed);
    write_outputs(in, out);
}

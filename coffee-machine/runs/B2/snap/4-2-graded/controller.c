/* 전자동 커피머신 제어. 기준 문서: requirements.md */
#include "controller.h"

/* ---- 조정값 (시간은 100ms 주기 수, 온도는 0.1℃, 물의 양은 0.1mL) ---- */
#define TICKS_PER_SEC        10
#define TEMP_TARGET_DC       930   /* 이상이면 히터 끔, 예열 완료 */
#define TEMP_HEATER_ON_DC    920   /* 미만이면 히터 켬 */
#define TEMP_READY_MIN_DC    880   /* 미만이면 준비 해제 */
#define GRIND_WEAK_TICKS     (5 * TICKS_PER_SEC)  /* 농도 1단 */
#define GRIND_NORMAL_TICKS   (7 * TICKS_PER_SEC)  /* 농도 2단 */
#define GRIND_STRONG_TICKS   (9 * TICKS_PER_SEC)  /* 농도 3단 */
#define GRIND_TWO_CUP_TICKS  (10 * TICKS_PER_SEC) /* 2잔. 유닛에 들어가는 최대량 */
#define BREW_VOLUME_DML      400   /* 한 잔 */
#define AMERICANO_WATER_DML  1200  /* 한 잔 */
#define AMERICANO_TANK_ML    160   /* 한 잔. 아메리카노 시작에 필요한 물 */
#define WATER_NOTICE_TICKS   (5 * TICKS_PER_SEC) /* 아메리카노 물 모자람 표시 */
#define RELEASE_TICKS        (2 * TICKS_PER_SEC)
#define HOT_WATER_VOLUME_DML 2000
#define TEMP_STEAM_DC        1300  /* 이상이면 히터 끔, 스팀 준비 */
#define TEMP_STEAM_ON_DC     1290  /* 스팀 중 미만이면 히터 켬 */
#define TEMP_COOL_END_DC     950   /* 이하이면 식히기 끝 */
#define STEAM_READY_TICKS    (180 * TICKS_PER_SEC)
#define STEAM_FLOW_TICKS     (120 * TICKS_PER_SEC)
#define TANK_LOW_ML          100   /* 미만이면 물 부족 */
#define GROUNDS_FULL_CUPS    10    /* 이만큼 쌓이면 찌꺼기통 비우기 */
#define GROUNDS_EMPTY_TICKS  (5 * TICKS_PER_SEC) /* 이만큼 빠져 있었으면 비운 것 */
/* 아래 한도는 실측 근거가 없다. 실제 기기에서 확인할 것. */
#define TEMP_OVERHEAT_DC     1100
#define TEMP_OVERHEAT_STEAM_DC 1450 /* 스팀 동작 중과 식히는 중 */
#define HEATER_LIMIT_TICKS   (300 * TICKS_PER_SEC)
#define UNIT_LIMIT_TICKS     (10 * TICKS_PER_SEC)
#define NO_FLOW_LIMIT_TICKS  (5 * TICKS_PER_SEC)
#define PUMP_LIMIT_TICKS     (60 * TICKS_PER_SEC) /* 한 잔 추출 */
#define AMERICANO_LIMIT_TICKS (72 * TICKS_PER_SEC) /* 한 잔 아메리카노 온수 */
#define HOT_WATER_LIMIT_TICKS (120 * TICKS_PER_SEC)

/* machine_state 출력값과 같다. */
enum { ST_OFF = 0, ST_PREHEAT = 1, ST_READY = 2, ST_BUSY = 3, ST_FAULT = 4 };

/* service_state 출력값과 같다. SV_COOL은 ST_PREHEAT, 나머지는 ST_BUSY에서 쓴다. */
enum { SV_NONE = 0, SV_HOT_WATER = 1, SV_STEAM_HEAT = 2, SV_STEAM_READY = 3,
       SV_STEAM_FLOW = 4, SV_COOL = 5 };

enum { MOTOR_STOP = 0, MOTOR_PRESS = 1, MOTOR_HOME = 2 };

/* drink_type 출력값과 같다. */
enum { DRINK_NONE = 0, DRINK_ESPRESSO = 1, DRINK_AMERICANO = 2 };

/* 한 음료의 단계. ST_BUSY와, ST_FAULT에서 유닛을 비우는 동안 쓴다. */
typedef enum {
    STEP_NONE,
    STEP_WAIT_HOME,         /* 분쇄 전에 유닛이 원위치에 오기를 기다림 */
    STEP_GRIND, STEP_PRESS, STEP_BREW, STEP_RELEASE,
    STEP_HOME               /* 아메리카노는 이 단계에서 온수도 함께 낸다. */
} brew_step_t;

typedef struct {
    int32_t state;
    brew_step_t step;
    int32_t step_ticks;     /* 이 단계로 지낸 주기 수. 분쇄, 추출, 원위치는
                             * 그라인더나 펌프를 실제로 돌린 주기만 센다. */
    int32_t cancelled;      /* 취소된 음료: 물을 내리지 않고 유닛만 비움 */
    int32_t drink;          /* 만드는 음료. 이상이 되면 지운다. */
    /* 아래 넷은 음료를 시작할 때 정하고, 이상으로 유닛을 비우는 동안에도 쓴다. */
    int32_t servings;       /* 1잔 또는 2잔 */
    int32_t grind_ticks;    /* 분쇄할 시간. 그라인더를 처음 돌릴 때 정하며 그 전에는 0 */
    int32_t purging;        /* 분쇄 전에 남은 가루를 비우는 중 */
    int32_t unit_done;      /* STEP_HOME에서 유닛이 원위치에 와 찌꺼기를 버렸음 */
    int32_t residue;        /* 걸림 때문에 유닛에 가루가 남아 있음. 꺼도 유지한다. */
    int32_t service;
    int32_t service_ticks;  /* 이 service의 출력을 낸 주기 수 */
    int32_t cool_dry;       /* 이번 식히기에서 물이 안 나와 펌프를 멈춤 */
    int32_t volume_dml;     /* 이번 추출, 아메리카노 온수 또는 온수의 유량 합계 */
    int32_t no_flow_ticks;  /* 유량 0이 이어진 주기 수 */
    int32_t heated;         /* 이번 예열에서 목표 온도에 닿은 적이 있음 */
    int32_t off_pending;    /* 잔을 다 만들거나 유닛을 다 비우면 끔 */
    int32_t heater;         /* 직전 히터 출력 */
    int32_t heater_ticks;   /* 현재 예열/준비/스팀 데우기에서 히터가 이어서 켜진 주기 수 */
    int32_t motor;          /* 직전 유닛 모터 출력 */
    int32_t motor_ticks;    /* 모터가 같은 방향으로 이어서 돈 주기 수 */
    int32_t pump;           /* 직전 펌프 출력 */
    int32_t cups;           /* 찌꺼기통에 쌓인 잔 수 */
    int32_t grounds_out_ticks; /* 찌꺼기통이 이어서 빠져 있는 주기 수 */
    int32_t water_notice_ticks; /* 아메리카노 물 모자람 표시가 남은 주기 수 */
    int32_t prev_power;
    int32_t prev_espresso;
    int32_t prev_americano;
    int32_t prev_hot_water;
    int32_t prev_steam;
} ctrl_t;

/* 이번 주기에 새로 눌린 버튼 */
typedef struct {
    int power, espresso, americano, hot_water, steam;
} press_t;

static ctrl_t s;

static void enter_step(brew_step_t step)
{
    s.step = step;
    s.step_ticks = 0;
}

static void enter_state(int32_t state)
{
    s.state = state;
    s.heater_ticks = 0;
    s.heated = 0;
    s.off_pending = 0;
    s.cancelled = 0;
    s.drink = DRINK_NONE;
    s.service = SV_NONE;
    enter_step(STEP_NONE);
}

static void enter_service(int32_t service)
{
    enter_state(service == SV_COOL ? ST_PREHEAT : ST_BUSY);
    s.service = service;
    s.service_ticks = 0;
    s.cool_dry = 0;
    s.volume_dml = 0;
    s.no_flow_ticks = 0;
}

/* 온도만으로 준비인지 예열인지 정한다. */
static void enter_idle(int32_t temp)
{
    enter_state(temp >= TEMP_READY_MIN_DC ? ST_READY : ST_PREHEAT);
}

static void end_steam(int32_t temp)
{
    if (temp > TEMP_COOL_END_DC)
        enter_service(SV_COOL);
    else
        enter_idle(temp);
}

static int water_low(const ctrl_in_t *in)
{
    return !in->tank_present || in->tank_level_ml < TANK_LOW_ML;
}

static int tray_bad(const ctrl_in_t *in)
{
    return !in->tray_present || in->tray_full;
}

/* 커피를 만들거나 유닛을 비우는 중에 받을 통이 빠져 있어 멈춰야 함 */
static int cup_held(const ctrl_in_t *in)
{
    return s.step != STEP_NONE && (!in->tray_present || !in->grounds_present);
}

/* 찌꺼기통이 빠진 시간을 재고, 비웠으면 잔 수를 지운다. 꺼져 있어도 한다. */
static void track_grounds(const ctrl_in_t *in)
{
    if (!in->grounds_present) {
        if (s.grounds_out_ticks < GROUNDS_EMPTY_TICKS)
            s.grounds_out_ticks++;
        return;
    }
    if (s.grounds_out_ticks >= GROUNDS_EMPTY_TICKS)
        s.cups = 0;
    s.grounds_out_ticks = 0;
}

static int unit_jammed(const ctrl_in_t *in)
{
    if (s.motor_ticks < UNIT_LIMIT_TICKS)
        return 0;
    return (s.motor == MOTOR_PRESS && !in->unit_at_press) ||
           (s.motor == MOTOR_HOME && !in->unit_at_home);
}

/* 직전 주기에 펌프를 돌렸으면 직전 100ms의 유량을 더한다. */
static void measure_flow(const ctrl_in_t *in)
{
    if (!s.pump)
        return;
    if (in->flow_dml > 0) {
        if (s.service != SV_COOL)   /* 식히는 물은 양을 재지 않는다. */
            s.volume_dml += in->flow_dml;
        s.no_flow_ticks = 0;
    } else {
        s.no_flow_ticks++;
    }
}

/* 아메리카노 온수를 내는 단계인지 본다. 다 냈거나 잠시 멈췄어도 1이다. */
static int in_americano_water(void)
{
    return s.step == STEP_HOME && s.drink == DRINK_AMERICANO &&
           !s.cancelled && !s.purging;
}

/* 지금 재고 있는 물의 목표량. 양을 재는 중이 아니면 0 */
static int32_t water_target(void)
{
    if (s.service == SV_HOT_WATER)
        return HOT_WATER_VOLUME_DML;
    if (s.step == STEP_BREW)
        return BREW_VOLUME_DML * s.servings;
    if (in_americano_water())
        return AMERICANO_WATER_DML * s.servings;
    return 0;
}

static int water_failed(void)
{
    int32_t ticks = s.step_ticks;
    int32_t limit;

    if (s.volume_dml >= water_target())
        return 0;
    if (s.service == SV_HOT_WATER) {
        ticks = s.service_ticks;
        limit = HOT_WATER_LIMIT_TICKS;
    } else if (s.step == STEP_BREW) {
        limit = PUMP_LIMIT_TICKS * s.servings;
    } else {
        limit = AMERICANO_LIMIT_TICKS * s.servings;
    }
    return s.no_flow_ticks >= NO_FLOW_LIMIT_TICKS || ticks >= limit;
}

/* 물통이나 물받이 때문에 커피나 온수를 취소해야 하는지 본다.
 * 목표량을 다 내보냈으면 취소가 아니라 평소대로 끝난 것이다. */
static int must_cancel(const ctrl_in_t *in)
{
    int ran_dry = s.no_flow_ticks >= NO_FLOW_LIMIT_TICKS && water_low(in);

    if (s.service == SV_HOT_WATER)
        return s.volume_dml < water_target() &&
               (!in->tank_present || !in->tray_present || ran_dry);
    if (s.state != ST_BUSY || s.service != SV_NONE || s.cancelled)
        return 0;
    if (s.step == STEP_BREW || in_americano_water())
        return s.volume_dml < water_target() && (!in->tank_present || ran_dry);
    /* 앞으로 물을 쓸 단계가 남아 있을 때만 취소한다. */
    return !in->tank_present &&
           (s.purging || s.step == STEP_WAIT_HOME || s.step == STEP_GRIND ||
            s.step == STEP_PRESS ||
            (s.step == STEP_RELEASE && s.drink == DRINK_AMERICANO));
}

/* 분쇄를 시작한 음료를 찌꺼기통 잔 수에 더한다. */
static void count_cups(void)
{
    if (s.step >= STEP_GRIND && !s.purging && !s.unit_done)
        s.cups += s.servings;
}

/* STEP_HOME에서 유닛이 원위치에 왔다. */
static void drop_grounds(void)
{
    count_cups();
    s.unit_done = 1;
}

/* 이상을 판정한다. 이번 주기에 판정됐으면 1을 돌려준다. */
static int check_faults(const ctrl_in_t *in)
{
    brew_step_t step = s.step;
    int32_t ticks = s.step_ticks;
    int32_t overheat = s.service >= SV_STEAM_HEAT ? TEMP_OVERHEAT_STEAM_DC
                                                  : TEMP_OVERHEAT_DC;

    if (s.state == ST_OFF)
        return 0;

    /* 걸림은 비우기를 금지하므로 다른 이상과 겹치면 걸림을 따른다. */
    if (unit_jammed(in)) {
        count_cups();           /* 원위치까지 끝내지 못하므로 지금 센다. */
        if (s.motor == MOTOR_PRESS)
            s.residue = 1;      /* 압착 위치까지 못 간 가루는 떨어지지 않는다. */
        enter_state(ST_FAULT);
        return 1;
    }
    if (s.state == ST_FAULT)
        return 0;

    if (in->boiler_temp_dc < overheat &&
        s.heater_ticks < HEATER_LIMIT_TICKS &&
        (!water_failed() || must_cancel(in)))
        return 0;

    if (step == STEP_HOME && !s.unit_done && in->unit_at_home)
        drop_grounds();
    enter_state(ST_FAULT);
    /* 만들던 중이면 유닛을 비울 단계를 정한다. */
    if (step == STEP_WAIT_HOME || (step == STEP_HOME && s.unit_done)) {
        enter_step(STEP_NONE);  /* 비울 것이 없다. */
    } else if (step == STEP_GRIND) {
        enter_step(STEP_PRESS);
    } else if (step == STEP_BREW) {
        enter_step(STEP_RELEASE);
    } else {
        s.step = step;
        s.step_ticks = ticks;
    }
    return 1;
}

/* 단계를 진행한다. 이미 끝난 단계는 출력을 내지 않고 넘어간다.
 * 마지막 단계까지 끝나면 1을 돌려준다. */
static int advance_steps(const ctrl_in_t *in)
{
    int discard = s.state == ST_FAULT || s.cancelled;   /* 유닛만 비우고 끝냄 */

    if (s.step == STEP_WAIT_HOME && in->unit_at_home) {
        /* 남은 가루 위에 더 갈면 넘치므로 먼저 비운다. */
        s.purging = s.residue;
        enter_step(s.purging ? STEP_PRESS : STEP_GRIND);
    }
    if (s.step == STEP_GRIND && s.grind_ticks > 0 && s.step_ticks >= s.grind_ticks)
        enter_step(STEP_PRESS);
    if (s.step == STEP_PRESS && in->unit_at_press) {
        s.residue = 0;
        enter_step(discard || s.purging ? STEP_RELEASE : STEP_BREW);
        s.volume_dml = 0;
        s.no_flow_ticks = 0;
    }
    if (s.step == STEP_BREW && s.volume_dml >= water_target())
        enter_step(STEP_RELEASE);
    if (s.step == STEP_RELEASE && s.step_ticks >= RELEASE_TICKS) {
        enter_step(STEP_HOME);
        s.volume_dml = 0;       /* 아메리카노 온수는 새로 잰다. */
        s.no_flow_ticks = 0;
    }
    if (s.step != STEP_HOME)
        return 0;

    if (s.purging && !discard) {
        if (in->unit_at_home) { /* 다 비웠으니 이제 분쇄한다. */
            s.purging = 0;
            enter_step(STEP_GRIND);
        }
        return 0;
    }
    if (!s.unit_done && in->unit_at_home)
        drop_grounds();
    if (!s.unit_done || s.volume_dml < water_target())
        return 0;
    enter_step(STEP_NONE);
    return 1;
}

/* 준비 상태에서 커피를 시작한다. */
static void start_drink(const ctrl_in_t *in, int32_t drink)
{
    enter_state(ST_BUSY);
    s.drink = drink;
    s.servings = in->two_cup_sw ? 2 : 1;
    s.grind_ticks = 0;
    s.purging = 0;
    s.unit_done = 0;
    enter_step(STEP_WAIT_HOME);
    (void)advance_steps(in);
}

/* 지금 분쇄를 시작한다면 갈 시간 */
static int32_t choose_grind_ticks(const ctrl_in_t *in)
{
    if (s.servings == 2)
        return GRIND_TWO_CUP_TICKS;
    if (in->strength == 1)
        return GRIND_WEAK_TICKS;
    if (in->strength == 3)
        return GRIND_STRONG_TICKS;
    return GRIND_NORMAL_TICKS;  /* 다이얼 값이 잘못돼도 보통으로 */
}

/* 만들던 음료를 취소하고 유닛을 비울 단계로 간다. 비울 것이 없으면 음료가 끝난다.
 * 압착, 압력 빼기, 원위치와 남은 가루 비우기는 하던 단계를 이어서 한다. */
static void cancel_cup(void)
{
    s.cancelled = 1;
    if (s.step == STEP_WAIT_HOME)
        enter_step(STEP_NONE);
    else if (s.step == STEP_GRIND)
        enter_step(STEP_PRESS);
    else if (s.step == STEP_BREW)
        enter_step(STEP_RELEASE);
}

/* 온수, 스팀, 식히기를 진행한다. 그 동작의 버튼이 온도·시간·유량보다 앞선다. */
static void update_service(const ctrl_in_t *in, const press_t *press)
{
    int32_t temp = in->boiler_temp_dc;

    if (press->power) {
        enter_state(ST_OFF);
        return;
    }

    switch (s.service) {
    case SV_HOT_WATER:
        if (press->hot_water || s.volume_dml >= water_target() ||
            must_cancel(in))
            enter_idle(temp);
        break;

    case SV_STEAM_HEAT:
        if (press->steam)
            end_steam(temp);
        else if (temp >= TEMP_STEAM_DC)
            enter_service(SV_STEAM_READY);
        break;

    case SV_STEAM_READY:
        if (press->steam)
            enter_service(SV_STEAM_FLOW);
        else if (s.service_ticks >= STEAM_READY_TICKS)
            end_steam(temp);
        break;

    case SV_STEAM_FLOW:
        if (press->steam || s.service_ticks >= STEAM_FLOW_TICKS)
            end_steam(temp);
        break;

    default: /* SV_COOL */
        if (press->steam)
            enter_service(SV_STEAM_HEAT);
        else if (temp <= TEMP_COOL_END_DC)
            enter_idle(temp);
        else if (s.no_flow_ticks >= NO_FLOW_LIMIT_TICKS &&
                 !water_low(in) && !tray_bad(in))
            s.cool_dry = 1;     /* 물 없이 저절로 식기를 기다린다. */
        break;
    }
}

static void update_state(const ctrl_in_t *in, const press_t *press)
{
    int32_t temp = in->boiler_temp_dc;
    int water_ok = !water_low(in) && !tray_bad(in);
    int coffee_ok = water_ok && in->grounds_present && s.cups < GROUNDS_FULL_CUPS;
    int americano_short = !in->tank_present ||
        in->tank_level_ml < AMERICANO_TANK_ML * (in->two_cup_sw ? 2 : 1);

    if (s.service != SV_NONE) {
        update_service(in, press);
        return;
    }

    switch (s.state) {
    case ST_OFF:
        if (press->power) {
            /* 스팀 뒤에 껐다 켜서 식히기를 건너뛰지 못하게 한다. */
            if (temp > TEMP_COOL_END_DC)
                enter_service(SV_COOL);
            else
                enter_state(ST_PREHEAT);
        }
        break;

    case ST_PREHEAT:
        if (press->power)
            enter_state(ST_OFF);
        else if (s.heated || temp >= TEMP_TARGET_DC)
            enter_state(ST_READY);
        break;

    case ST_READY:
        if (press->power) {
            enter_state(ST_OFF);
        } else if (temp < TEMP_READY_MIN_DC) {
            enter_state(ST_PREHEAT);
        } else if (press->espresso && coffee_ok) {
            start_drink(in, DRINK_ESPRESSO);
        } else if (press->americano && coffee_ok && !americano_short) {
            start_drink(in, DRINK_AMERICANO);
        } else {
            if (press->americano && americano_short)
                s.water_notice_ticks = WATER_NOTICE_TICKS;
            /* 막힌 버튼은 누르지 않은 것으로 보고 다음 버튼을 본다. */
            if (press->hot_water && water_ok)
                enter_service(SV_HOT_WATER);
            else if (press->steam)
                enter_service(SV_STEAM_HEAT);
        }
        break;

    case ST_BUSY:
        if (press->power)
            s.off_pending = 1;
        if (must_cancel(in))
            cancel_cup();
        if (advance_steps(in) || s.step == STEP_NONE) {
            if (s.off_pending)
                enter_state(ST_OFF);
            else
                enter_idle(temp);
        }
        break;

    default: /* ST_FAULT */
        if (press->power)
            s.off_pending = 1;
        if (s.step != STEP_NONE)
            (void)advance_steps(in);
        if (s.step == STEP_NONE && s.off_pending)
            enter_state(ST_OFF);
        break;
    }
}

/* entered_heating: 이번 주기에 예열 또는 스팀 데우기를 시작했음 */
static int32_t decide_heater(int32_t temp, int entered_heating)
{
    int steam = s.service >= SV_STEAM_HEAT && s.service <= SV_STEAM_FLOW;

    if (s.state == ST_OFF || s.state == ST_FAULT || s.service == SV_COOL ||
        temp >= (steam ? TEMP_STEAM_DC : TEMP_TARGET_DC))
        return 0;
    if (entered_heating || temp < (steam ? TEMP_STEAM_ON_DC : TEMP_HEATER_ON_DC))
        return 1;
    return s.heater;
}

void ctrl_init(void)
{
    static const ctrl_t zero;

    s = zero;
    /* 처음부터 눌려 있던 버튼은 누름으로 치지 않는다. */
    s.prev_power = 1;
    s.prev_espresso = 1;
    s.prev_americano = 1;
    s.prev_hot_water = 1;
    s.prev_steam = 1;
}

void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    static const ctrl_out_t all_off;
    int32_t old_state = s.state;
    int32_t old_service = s.service;
    press_t press;
    int faulted;

    press.power = in->btn_power && !s.prev_power;
    press.espresso = in->btn_espresso && !s.prev_espresso;
    press.americano = in->btn_americano && !s.prev_americano;
    press.hot_water = in->btn_hot_water && !s.prev_hot_water;
    press.steam = in->btn_steam && !s.prev_steam;
    s.prev_power = in->btn_power;
    s.prev_espresso = in->btn_espresso;
    s.prev_americano = in->btn_americano;
    s.prev_hot_water = in->btn_hot_water;
    s.prev_steam = in->btn_steam;

    /* 상태와 단계 */
    track_grounds(in);
    measure_flow(in);
    faulted = check_faults(in);
    if (!faulted)
        update_state(in, &press);
    if (s.state == ST_PREHEAT && s.service == SV_NONE &&
        in->boiler_temp_dc >= TEMP_TARGET_DC)
        s.heated = 1;
    if (s.state == ST_OFF)
        s.water_notice_ticks = 0;

    /* 출력. 이상이 판정된 주기에는 모두 끄고, 비우기 동작은 다음 주기부터 한다. */
    *out = all_off;
    out->machine_state = s.state;
    out->service_state = s.service;
    out->drink_type = s.drink;
    out->heater_on = decide_heater(in->boiler_temp_dc,
        (s.state == ST_PREHEAT && old_state != ST_PREHEAT) ||
        (s.service == SV_STEAM_HEAT && old_service != SV_STEAM_HEAT));
    if (!faulted && !cup_held(in)) {
        out->grinder_on = s.step == STEP_GRIND;
        out->valve_brew = s.step == STEP_BREW;
        out->valve_hot_water = s.service == SV_HOT_WATER ||
            (s.service == SV_COOL && !s.cool_dry && !water_low(in) && !tray_bad(in)) ||
            (in_americano_water() && s.volume_dml < water_target());
        out->pump_on = out->valve_brew || out->valve_hot_water;
        out->valve_steam = s.service == SV_STEAM_FLOW;
        if (s.step == STEP_PRESS)
            out->unit_motor = MOTOR_PRESS;
        else if ((s.step == STEP_HOME && !s.unit_done) || s.step == STEP_WAIT_HOME ||
                 ((s.state == ST_PREHEAT || s.state == ST_READY ||
                   s.service != SV_NONE) && !in->unit_at_home))
            out->unit_motor = MOTOR_HOME;
    }
    if (s.state != ST_OFF) {    /* 표시등은 이상 상태에서도 켠다. */
        out->need_water = water_low(in) || s.water_notice_ticks > 0;
        out->need_tray = tray_bad(in);
        out->need_grounds = s.cups >= GROUNDS_FULL_CUPS;
    }

    /* 다음 주기에 쓸 시간 */
    if (s.water_notice_ticks > 0)
        s.water_notice_ticks--;
    if (out->grinder_on && s.grind_ticks == 0)
        s.grind_ticks = choose_grind_ticks(in);
    if (s.step == STEP_GRIND)
        s.step_ticks += out->grinder_on;
    else if (s.step == STEP_BREW || s.step == STEP_HOME)
        s.step_ticks += out->pump_on;
    else if (s.step != STEP_NONE)
        s.step_ticks++;
    if (!out->pump_on)
        s.no_flow_ticks = 0;
    if (s.service != SV_NONE)
        s.service_ticks++;
    if (out->heater_on && (s.state == ST_PREHEAT || s.state == ST_READY ||
                           s.service == SV_STEAM_HEAT))
        s.heater_ticks++;
    else
        s.heater_ticks = 0;
    if (out->unit_motor != s.motor)
        s.motor_ticks = 0;
    if (out->unit_motor != MOTOR_STOP)
        s.motor_ticks++;
    s.heater = out->heater_on;
    s.pump = out->pump_on;
    s.motor = out->unit_motor;
}

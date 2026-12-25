/* 전자동 커피머신 제어기. 요구사항: spec/docs (괄호 안은 요구사항 ID) */
#include "controller.h"

#define TICK_MS            100   /* ctrl_step 호출 간격 */

#define TEMP_TARGET_DC     930   /* 준비 표시, 히터 끄는 온도 */
#define TEMP_HEAT_ON_DC    920   /* 이 온도 미만이면 히터를 켠다 */
#define TEMP_COOLED_DC     880   /* 이 온도 미만이면 준비를 거둔다 */
#define TEMP_BREW_MAX_DC   950   /* 스팀 뒤나 켤 때 이 온도를 넘으면 식힌다 */
#define TEMP_STEAM_DC      1300  /* 스팀 준비 표시, 히터 끄는 온도 */
#define TEMP_STEAM_ON_DC   1290  /* 스팀 유지 중 이 온도 미만이면 히터를 켠다 */
#define TEMP_FAULT_HIGH_DC 1100  /* 이 온도 이상이면 이상 */
#define TEMP_FAULT_HOT_DC  1500  /* 스팀, 식히기, 꺼진 동안의 과열 한도 */
#define TEMP_FAULT_LOW_DC  0     /* 이 온도 이하이면 이상 */

#define GRIND_WEAK_MS      5000
#define GRIND_NORMAL_MS    7000  /* 다이얼 값이 1~3이 아닐 때도 쓴다 */
#define GRIND_STRONG_MS    9000
#define GRIND_TWO_CUP_MS   10000 /* 2잔. 추출 유닛에 들어가는 한도이기도 하다 */
#define REST_MS            2000  /* 압력이 빠지는 시간 */
#define BREW_LIMIT_MS      60000 /* 물이 나오지 않을 때의 한 잔 추출 한도. 2잔은 두 배 */
#define MOVE_LIMIT_MS      10000 /* 유닛 걸림 판정 */
#define SHOT_DML           400   /* 한 잔 40.0mL. 2잔은 두 배 */
#define POUR_DML           1200  /* 아메리카노 한 잔에 더하는 온수 120.0mL. 2잔은 두 배 */
#define POUR_LIMIT_MS      120000 /* 아메리카노 한 잔의 온수 시간 한도. 2잔은 두 배 */
#define AMERICANO_ML       160   /* 아메리카노 한 잔에 드는 물. 2잔은 두 배 */
#define NOTICE_MS          5000  /* 아메리카노에 쓸 물이 모자랄 때 물 보충 표시를 켜 두는 시간 */

#define HOT_WATER_DML      2000   /* 온수 200.0mL */
#define HOT_WATER_LIMIT_MS 120000
#define NO_WATER_MS        5000   /* 유량 0이 이만큼 이어지면 물이 없다고 본다 */
#define STEAM_HEAT_LIMIT_MS  300000
#define STEAM_READY_LIMIT_MS 180000
#define STEAM_ON_LIMIT_MS    120000

#define TEMP_RINSE_DC      600    /* 켠 순간 이 온도 미만이면 예열 뒤에 헹군다 */
#define RINSE_DML          300    /* 헹구는 물 30.0mL */
#define RINSE_DML_MAX      320    /* 양을 저장하는 상한. 재는 데는 영향이 없다 */
#define RINSE_LIMIT_MS     60000  /* 헹굼 한도이자, 끄기 전에 헹굴 수 있기를 기다리는 한도 */
#define IDLE_OFF_MS        1800000 /* 30분 동안 쓰지 않으면 끈다 */

#define TANK_LOW_ML        100   /* 이 양 미만이면 물 보충 표시 */
#define GROUNDS_CUPS       10    /* 이만큼 쌓이면 찌꺼기통 비우기 표시 */
#define GROUNDS_OUT_MS     5000  /* 이만큼 이어서 뺐다가 끼우면 비운 것으로 본다 */

enum { ST_OFF = 0, ST_HEATING = 1, ST_READY = 2, ST_BUSY = 3 };
enum {  /* service_state */
    SV_NONE = 0, SV_HOT_WATER = 1, SV_STEAM_HEAT = 2,
    SV_STEAM_READY = 3, SV_STEAM_ON = 4, SV_COOL = 5
};
enum { MOTOR_STOP = 0, MOTOR_PRESS = 1, MOTOR_HOME = 2 };
enum { DRINK_NONE = 0, DRINK_ESPRESSO = 1, DRINK_AMERICANO = 2 };

/* 아메리카노에 더할 온수 */
typedef enum {
    POUR_NONE,  /* 에스프레소이거나, 다 내보냈거나, 취소됨 */
    POUR_WAIT,  /* 추출이 끝나기를 기다림 */
    POUR_ON     /* 내보내는 중. 통이 빠져 멈춘 동안도 든다 */
} pour_t;

typedef enum {
    PH_IDLE,       /* 만들지 않음 */
    PH_WAIT_HOME,  /* 분쇄 전 원위치 대기 */
    PH_GRIND,
    PH_PRESS,      /* 압착 위치로 이동 */
    PH_BREW,
    PH_REST,       /* 압력 빼기 */
    PH_RETURN      /* 원위치로 복귀. 아메리카노이면 온수도 내보낸다 */
} phase_t;

/* 자동 헹굼 */
typedef enum {
    RN_NONE,         /* 헹굼과 관계없음 */
    RN_DUE,          /* 켤 때 헹굼을 하기로 하고 예열이 끝나기를 기다림 */
    RN_START_WAIT,   /* 예열은 끝났고 물, 물받이, 유닛 위치가 갖춰지기를 기다림 */
    RN_START_RINSE,  /* 켤 때 헹구는 중 */
    RN_OFF_COOL,     /* 끄기 전에 헹구려고 식히는 중 */
    RN_OFF_WAIT,     /* 끄기 전에 물, 물받이, 유닛 위치가 갖춰지기를 기다림 */
    RN_OFF_RINSE     /* 끄기 전에 헹구는 중 */
} rinse_t;

/* 이번 주기에 새로 눌린 버튼 */
typedef struct {
    int power;
    int espresso;   /* 물통, 물받이, 찌꺼기통에 막힌 버튼은 누르지 않은 것으로 본다 (SUP-007) */
    int americano;  /* 물이 음료 한 번 분량보다 적어도 막힌다 (SUP-011) */
    int hot_water;  /* 온수를 멈출 때도 쓰므로 막힘은 시작할 때 따로 본다 (SUP-008) */
    int steam;
} press_t;

/* 직전 주기의 값 */
static struct {
    int32_t state;
    int32_t heater;
    int32_t motor;
    phase_t phase;
    int32_t grinder;
    int32_t valve_brew;
    int32_t phase_ms;     /* 지금 단계에서 지난 시간. 멈춰 있던 분쇄와 추출은 세지 않는다 */
    int32_t water_dml;    /* 이번 추출에서 내린 물 */
    int32_t move_ms;      /* 유닛 모터를 같은 방향으로 켠 시간 */
    int32_t pump_off_ms;  /* 추출이나 헹굼이 멈춘 뒤 지난 시간. 꺼진 동안에도 잰다 */
    int32_t off_pending;  /* 이번 잔 뒤에 꺼질 예정 */
    int32_t service;
    int32_t service_ms;     /* service가 지금 값이 된 주기부터 지난 시간 */
    int32_t hot_water_dml;  /* 이번 온수에서 내보낸 물 */
    int32_t flush_dry;      /* 이번 식히기에서 물이 나오지 않는다고 판단함 */
    int32_t valve_hot;
    int32_t dry_ms;         /* 온수나 헹굼 물을 내보내는데 유량 0이 이어진 시간 */
    int32_t drink;          /* 지금 만드는 음료. 물통이 빠져 취소되면 바로 0 */
    int32_t two_cup;        /* 주문을 받은 주기의 2잔 스위치 */
    int32_t grind_ms;       /* 이번 음료에 쓸 원두의 양 (가는 시간) */
    int32_t bean_ms;        /* 유닛에 든 원두의 양 (간 시간). 꺼진 동안에도 유지한다 */
    pour_t pour;
    int32_t pour_dml;       /* 이번 아메리카노에 더한 온수 */
    int32_t pour_ms;        /* 아메리카노 온수 밸브가 열려 있던 시간 */
    int32_t notice_ms;      /* 물이 모자라 켠 물 보충 표시를 더 켜 둘 시간 */
    int32_t cup_ground;     /* 지금 만드는 음료에서 원두를 썼음 */
    int32_t grounds_count;  /* 찌꺼기통을 비운 뒤 원두를 쓴 잔 수. 꺼진 동안에도 유지한다 */
    int32_t grounds_out_ms; /* 찌꺼기통이 빠진 채 이어진 시간. 꺼진 동안에도 잰다 */
    rinse_t rinse;
    int32_t rinse_ms;       /* rinse가 지금 값이 된 주기부터 지난 시간 */
    int32_t rinse_dml;      /* 이번 헹굼에서 흘린 물 */
    int32_t coffee_made;    /* 켠 뒤로 커피를 추출하려고 추출 밸브를 연 적이 있음 */
    int32_t ready_seen;     /* 켠 뒤로 준비가 된 적이 있음 */
    int32_t idle_ms;        /* 준비가 된 뒤 아무것도 쓰지 않은 시간 */
    int32_t power_seen;
    int32_t espresso_seen;
    int32_t americano_seen;
    int32_t hot_water_seen;
    int32_t steam_seen;
} s;

/* 지금 만드는 음료의 잔 수 */
static int32_t cups(void)
{
    return s.two_cup ? 2 : 1;
}

static int32_t add_tick(int32_t ms, int32_t limit)
{
    return (ms >= limit - TICK_MS) ? limit : ms + TICK_MS;
}

/* 지금 상태로 limit만큼 지났는가 */
static int service_timeout(int32_t limit)
{
    return s.service_ms + TICK_MS >= limit;
}

static int no_water(const ctrl_in_t *in)
{
    return in->flow_dml == 0 && s.dry_ms + TICK_MS >= NO_WATER_MS;
}

static int water_low(const ctrl_in_t *in)
{
    return !in->tank_present || in->tank_level_ml < TANK_LOW_ML;
}

/* 100mL 이상 남았지만 아메리카노를 만들기에는 모자란가 */
static int americano_short(const ctrl_in_t *in)
{
    return !water_low(in) &&
           in->tank_level_ml < (in->two_cup_sw ? 2 * AMERICANO_ML : AMERICANO_ML);
}

static int tray_bad(const ctrl_in_t *in)
{
    return !in->tray_present || in->tray_full;
}

/* 5초 이상 빠져 있던 찌꺼기통을 이번 주기에 끼웠는가 */
static int bin_emptied(const ctrl_in_t *in)
{
    return in->grounds_present && s.grounds_out_ms >= GROUNDS_OUT_MS;
}

static int grounds_bad(const ctrl_in_t *in)
{
    return !in->grounds_present ||
           (s.grounds_count >= GROUNDS_CUPS && !bin_emptied(in));
}

/* 커피를 만드는 중 그라인더, 펌프, 유닛 모터를 멈추고 기다리는 조건.
   물받이가 가득 찬 것은 들지 않는다 */
static int brew_hold(const ctrl_in_t *in)
{
    return !in->tray_present || !in->grounds_present;
}

/* 지금 단계에서 지난 시간. 멈춰 있던 분쇄와 추출의 주기는 더하지 않는다 (BREW-020) */
static int32_t step_time(void)
{
    if ((s.phase == PH_GRIND && !s.grinder) ||
        (s.phase == PH_BREW && !s.valve_brew)) {
        return s.phase_ms;
    }
    return add_tick(s.phase_ms, 2 * BREW_LIMIT_MS);
}

/* 이번 추출에서 정한 양을 다 내렸는가 */
static int brew_full(const ctrl_in_t *in)
{
    return s.phase == PH_BREW && s.valve_brew &&
           s.water_dml + in->flow_dml >= cups() * SHOT_DML;
}

/* 물 없음(SAFE-004)이나 압착 위치 이탈(SAFE-005)로 추출이 끝나는가 */
static int brew_fail(const ctrl_in_t *in)
{
    return s.phase == PH_BREW && !brew_full(in) &&
           (step_time() >= cups() * BREW_LIMIT_MS ||
            (!in->unit_at_press && !brew_hold(in)));
}

/* 아메리카노 온수가 정한 양, 시간 한도, 물 없음으로 끝나는가 */
static int pour_done(const ctrl_in_t *in)
{
    return s.pour == POUR_ON &&
           ((s.valve_hot &&
             (s.pour_dml + in->flow_dml >= cups() * POUR_DML ||
              s.pour_ms + TICK_MS >= cups() * POUR_LIMIT_MS)) ||
            no_water(in));
}

/* 추출이나 온수가 남았는데 물통이 빠졌는가. 다시 끼워도 잇지 않는다 */
static int drink_cancel(const ctrl_in_t *in)
{
    return !in->tank_present &&
           (s.phase == PH_WAIT_HOME || s.phase == PH_GRIND ||
            s.phase == PH_PRESS || s.phase == PH_BREW || s.pour != POUR_NONE);
}

/* 유닛 복귀와 온수가 모두 끝났는가 */
static int cup_done(const ctrl_in_t *in)
{
    return s.phase == PH_RETURN && in->unit_at_home &&
           (s.pour == POUR_NONE || pour_done(in) || !in->tank_present);
}

/* 헹구는 물을 흘리는 단계인가 */
static int rinsing(rinse_t rinse)
{
    return rinse == RN_START_RINSE || rinse == RN_OFF_RINSE;
}

/* 헹구기 시작할 수 있는가. 찌꺼기통은 관계없다 */
static int rinse_ok(const ctrl_in_t *in)
{
    return !water_low(in) && !tray_bad(in) && in->unit_at_home;
}

/* 헹굼이 끝나는가. 도중에 문제가 생겨도 끝난 것으로 보고 잇지 않는다 (RIN-004, 009) */
static int rinse_done(const ctrl_in_t *in)
{
    return rinsing(s.rinse) &&
           (s.rinse_dml + in->flow_dml >= RINSE_DML ||
            !in->tank_present || !in->tray_present || !in->unit_at_home ||
            no_water(in) || s.rinse_ms + TICK_MS >= RINSE_LIMIT_MS);
}

/* 과열 한도는 직전 주기의 상태로 고른다 (SAFE-001) */
static int32_t fault_high(void)
{
    if (s.state == ST_OFF ||
        (s.service != SV_NONE && s.service != SV_HOT_WATER)) {
        return TEMP_FAULT_HOT_DC;
    }
    return TEMP_FAULT_HIGH_DC;
}

/* 안전 정지 조건 (SAFE-001, 002, 006, 007) */
static int safety_stop(const ctrl_in_t *in)
{
    if (in->boiler_temp_dc >= fault_high() ||
        in->boiler_temp_dc <= TEMP_FAULT_LOW_DC) {
        return 1;
    }
    if (in->unit_at_home && in->unit_at_press) {
        return 1;
    }
    if (s.service == SV_STEAM_HEAT && service_timeout(STEAM_HEAT_LIMIT_MS) &&
        in->boiler_temp_dc <= TEMP_BREW_MAX_DC) {
        return 1;  /* 300초를 데워도 오르지 않음 */
    }
    return s.move_ms + TICK_MS >= MOVE_LIMIT_MS &&
           ((s.motor == MOTOR_PRESS && !in->unit_at_press) ||
            (s.motor == MOTOR_HOME && !in->unit_at_home));
}

/* 안전 정지와 끄기가 아닐 때의 다음 온수/스팀 상태 */
static int32_t next_service(const ctrl_in_t *in, const press_t *press)
{
    const int32_t temp = in->boiler_temp_dc;
    const int32_t steam_end = temp > TEMP_BREW_MAX_DC ? SV_COOL : SV_NONE;

    switch (s.service) {
    case SV_HOT_WATER:
        return (s.hot_water_dml + in->flow_dml >= HOT_WATER_DML ||
                press->hot_water || service_timeout(HOT_WATER_LIMIT_MS) ||
                no_water(in) || !in->tank_present || !in->tray_present) ? SV_NONE : SV_HOT_WATER;
    case SV_STEAM_HEAT:
        if (press->steam || service_timeout(STEAM_HEAT_LIMIT_MS)) {
            return steam_end;
        }
        return temp >= TEMP_STEAM_DC ? SV_STEAM_READY : SV_STEAM_HEAT;
    case SV_STEAM_READY:
        if (press->steam) {
            return SV_STEAM_ON;
        }
        if (service_timeout(STEAM_READY_LIMIT_MS)) {
            return steam_end;
        }
        /* 식어도 준비 표시는 두고 히터만 다시 켠다 (SVC-014) */
        return SV_STEAM_READY;
    case SV_STEAM_ON:
        return (press->steam || service_timeout(STEAM_ON_LIMIT_MS))
                   ? steam_end : SV_STEAM_ON;
    case SV_COOL:
        /* 물이 없다고 판단한 뒤에는 다시 데우지 않는다 (SVC-017) */
        if (press->steam && !s.flush_dry && !no_water(in)) {
            return SV_STEAM_HEAT;
        }
        return steam_end;
    default:
        break;
    }
    if (s.state == ST_OFF) {
        /* 뜨거운 채로 켜면 먼저 식힌다 (SVC-018) */
        return press->power ? steam_end : SV_NONE;
    }
    if (s.state == ST_READY && !press->espresso && !press->americano) {
        if (press->hot_water && !water_low(in) && !tray_bad(in)) {
            return SV_HOT_WATER;
        }
        if (press->steam) {
            return SV_STEAM_HEAT;
        }
    }
    return SV_NONE;
}

/* 안전 정지와 끄기가 아닐 때의 다음 기기 상태 */
static int32_t next_state(const ctrl_in_t *in, const press_t *press, int32_t service)
{
    const int32_t temp = in->boiler_temp_dc;

    if (service != SV_NONE) {
        return ST_BUSY;
    }
    switch (s.state) {
    case ST_OFF:
        if (!press->power) {
            return ST_OFF;
        }
        return temp >= TEMP_TARGET_DC ? ST_READY : ST_HEATING;
    case ST_HEATING:
        return temp >= TEMP_TARGET_DC ? ST_READY : ST_HEATING;
    case ST_READY:
        if (press->espresso || press->americano) {
            return ST_BUSY;
        }
        break;
    default:
        if (s.phase != PH_IDLE && !cup_done(in)) {
            return ST_BUSY;  /* 만들던 음료는 끝낸다 (BREW-022) */
        }
        break;
    }
    return temp < TEMP_COOLED_DC ? ST_HEATING : ST_READY;
}

/* 30분 동안 쓰지 않아 끌 때인가. 같은 주기에 받는 주문이 있으면 주문을 따른다 */
static int auto_off(const ctrl_in_t *in, const press_t *press)
{
    if ((s.state != ST_HEATING && s.state != ST_READY) || s.rinse != RN_NONE ||
        !s.ready_seen || s.idle_ms + TICK_MS < IDLE_OFF_MS) {
        return 0;
    }
    return !(s.state == ST_READY &&
             (press->espresso || press->americano || press->steam ||
              (press->hot_water && !water_low(in) && !tray_bad(in))));
}

/* 이번 주기에 끄기 시작하는가. 헹굴 것이 있으면 헹군 뒤에 꺼진다 */
static int off_request(const ctrl_in_t *in, const press_t *press)
{
    if (s.phase != PH_IDLE) {
        /* 커피는 음료가 끝난 뒤에 끈다 (BREW-014) */
        return cup_done(in) && (s.off_pending || press->power);
    }
    if (s.state == ST_OFF || s.rinse == RN_OFF_COOL ||
        s.rinse == RN_OFF_WAIT || s.rinse == RN_OFF_RINSE) {
        return 0;  /* 꺼져 있거나 이미 끄는 중 */
    }
    return press->power || auto_off(in, press);
}

/* 안전 정지가 아닐 때의 다음 헹굼 단계. off = 이번 주기에 끄기 시작함 */
static rinse_t next_rinse(const ctrl_in_t *in, const press_t *press, int off)
{
    const int32_t temp = in->boiler_temp_dc;

    /* 유닛에 원두가 남아 있으면 적시지 않으려고 헹구지 않는다 */
    if ((off && s.coffee_made && s.bean_ms == 0) ||
        ((s.rinse == RN_OFF_COOL || s.rinse == RN_OFF_WAIT) && !press->power)) {
        /* 온수나 스팀을 쓰던 뜨거운 물은 식힌 뒤에 흘린다 (RIN-005) */
        if (s.service != SV_NONE && temp > TEMP_BREW_MAX_DC) {
            return RN_OFF_COOL;
        }
        if (rinse_ok(in)) {
            return RN_OFF_RINSE;
        }
        return (s.rinse == RN_OFF_WAIT && s.rinse_ms + TICK_MS >= RINSE_LIMIT_MS)
                   ? RN_NONE : RN_OFF_WAIT;
    }
    if (s.rinse == RN_OFF_RINSE) {
        return rinse_done(in) ? RN_NONE : RN_OFF_RINSE;  /* 전원 버튼도 무시한다 */
    }
    if (s.state == ST_OFF) {
        return (press->power && temp < TEMP_RINSE_DC) ? RN_DUE : RN_NONE;
    }
    if (off) {
        return RN_NONE;
    }
    switch (s.rinse) {
    case RN_START_RINSE:
        return rinse_done(in) ? RN_NONE : RN_START_RINSE;
    case RN_DUE:
        if (temp < TEMP_TARGET_DC) {
            return RN_DUE;
        }
        if (s.bean_ms > 0) {
            return RN_NONE;
        }
        break;
    case RN_START_WAIT:
        if (temp < TEMP_COOLED_DC) {
            return RN_DUE;  /* 식었으면 다시 데운 뒤 헹군다 (RIN-001) */
        }
        break;
    default:
        return RN_NONE;
    }
    return rinse_ok(in) ? RN_START_RINSE : RN_START_WAIT;
}

/* 헹굼 단계에서의 기기 상태. RN_NONE에는 쓰지 않는다 */
static int32_t rinse_state(rinse_t rinse)
{
    return (rinse == RN_DUE || rinse == RN_START_WAIT) ? ST_HEATING : ST_BUSY;
}

static phase_t next_phase(const ctrl_in_t *in, int32_t state, int32_t service,
                          rinse_t rinse)
{
    if (state != ST_BUSY || service != SV_NONE || rinse != RN_NONE) {
        return PH_IDLE;
    }
    if (s.state != ST_BUSY) {
        return in->unit_at_home ? PH_GRIND : PH_WAIT_HOME;
    }
    if (!in->tank_present) {
        /* 물통이 빠지면 취소한다. 추출 중이었으면 압력부터 뺀다 (SUP-009, 010) */
        if (s.phase == PH_BREW) {
            return PH_REST;
        }
        if (s.phase != PH_REST) {
            return PH_RETURN;
        }
    }
    switch (s.phase) {
    case PH_WAIT_HOME:
        return in->unit_at_home ? PH_GRIND : PH_WAIT_HOME;
    case PH_GRIND:
        return s.bean_ms >= s.grind_ms ? PH_PRESS : PH_GRIND;
    case PH_PRESS:
        return in->unit_at_press ? PH_BREW : PH_PRESS;
    case PH_BREW:
        return (brew_full(in) || brew_fail(in)) ? PH_REST : PH_BREW;
    case PH_REST:
        return step_time() >= REST_MS ? PH_RETURN : PH_REST;
    default:
        return s.phase;
    }
}

/* 이번 음료에 쓸 원두의 양. 처음 갈기 시작하는 주기의 농도로 정한다 (BREW-028) */
static int32_t next_grind_ms(const ctrl_in_t *in, phase_t phase, int32_t two_cup)
{
    if (phase != PH_GRIND) {
        return 0;
    }
    if (s.cup_ground) {
        return s.grind_ms;
    }
    if (two_cup) {
        return GRIND_TWO_CUP_MS;
    }
    return in->strength == 1 ? GRIND_WEAK_MS :
           in->strength == 3 ? GRIND_STRONG_MS : GRIND_NORMAL_MS;
}

/* 유닛에 든 원두. 유닛이 원위치를 벗어나면 돌아올 때 떨어진다 (BREW-033) */
static int32_t next_bean_ms(const ctrl_in_t *in, phase_t phase, int32_t grinder)
{
    if (grinder) {
        return add_tick(s.bean_ms, GRIND_TWO_CUP_MS);
    }
    return (phase != PH_GRIND && !in->unit_at_home) ? 0 : s.bean_ms;
}

static int32_t next_drink(const ctrl_in_t *in, const press_t *press, phase_t phase)
{
    if (phase == PH_IDLE || drink_cancel(in)) {
        return DRINK_NONE;
    }
    if (s.phase == PH_IDLE) {
        return press->espresso ? DRINK_ESPRESSO : DRINK_AMERICANO;
    }
    return s.drink;
}

/* 온수는 유닛을 원위치로 돌리기 시작할 때 함께 시작한다 (BREW-029) */
static pour_t next_pour(const ctrl_in_t *in, phase_t phase, int32_t drink)
{
    if (phase == PH_IDLE || drink_cancel(in) || brew_fail(in) || pour_done(in)) {
        return POUR_NONE;
    }
    if (s.phase == PH_IDLE) {
        return drink == DRINK_AMERICANO ? POUR_WAIT : POUR_NONE;
    }
    return (s.pour == POUR_WAIT && phase == PH_RETURN) ? POUR_ON : s.pour;
}

static int32_t next_heater(int32_t temp, int32_t state, int32_t service)
{
    if (service == SV_COOL) {
        return 0;
    }
    if (service == SV_STEAM_HEAT) {
        return temp < TEMP_STEAM_DC;
    }
    if (service == SV_STEAM_READY || service == SV_STEAM_ON) {
        if (temp >= TEMP_STEAM_DC) {
            return 0;
        }
        return temp < TEMP_STEAM_ON_DC ? 1 : s.heater;
    }
    if (state == ST_OFF || temp >= TEMP_TARGET_DC) {
        return 0;
    }
    if (temp < TEMP_HEAT_ON_DC || s.state == ST_OFF) {
        return 1;  /* 켤 때는 92.0~93.0℃에서도 바로 데운다 (PWR-012) */
    }
    return s.heater;
}

static int32_t next_motor(const ctrl_in_t *in, int32_t state, int32_t service,
                          phase_t phase, rinse_t rinse)
{
    if (phase == PH_PRESS) {
        return (in->unit_at_press || brew_hold(in)) ? MOTOR_STOP : MOTOR_PRESS;
    }
    if (state == ST_HEATING || state == ST_READY || service != SV_NONE ||
        rinse != RN_NONE ||
        ((phase == PH_WAIT_HOME || phase == PH_RETURN) && !brew_hold(in))) {
        /* 압력이 빠지기 전에는 움직이지 않는다 (BREW-017) */
        if (!in->unit_at_home && s.pump_off_ms >= REST_MS) {
            return MOTOR_HOME;
        }
    }
    return MOTOR_STOP;
}

void ctrl_init(void)
{
    s.state = ST_OFF;
    s.heater = 0;
    s.motor = MOTOR_STOP;
    s.phase = PH_IDLE;
    s.grinder = 0;
    s.valve_brew = 0;
    s.phase_ms = 0;
    s.water_dml = 0;
    s.move_ms = 0;
    s.pump_off_ms = REST_MS;
    s.off_pending = 0;
    s.service = SV_NONE;
    s.service_ms = 0;
    s.hot_water_dml = 0;
    s.flush_dry = 0;
    s.valve_hot = 0;
    s.dry_ms = 0;
    s.drink = DRINK_NONE;
    s.two_cup = 0;
    s.grind_ms = 0;
    s.bean_ms = 0;
    s.pour = POUR_NONE;
    s.pour_dml = 0;
    s.pour_ms = 0;
    s.notice_ms = 0;
    s.cup_ground = 0;
    s.grounds_count = 0;
    s.grounds_out_ms = 0;
    s.rinse = RN_NONE;
    s.rinse_ms = 0;
    s.rinse_dml = 0;
    s.coffee_made = 0;
    s.ready_seen = 0;
    s.idle_ms = 0;
    /* 처음부터 눌려 있던 버튼은 누른 것으로 치지 않는다 (IF-002) */
    s.power_seen = 1;
    s.espresso_seen = 1;
    s.americano_seen = 1;
    s.hot_water_seen = 1;
    s.steam_seen = 1;
}

void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    const int coffee_ok = !water_low(in) && !tray_bad(in) && !grounds_bad(in);
    const int americano = in->btn_americano && !s.americano_seen;
    const press_t press = {
        in->btn_power && !s.power_seen,
        in->btn_espresso && !s.espresso_seen && coffee_ok,
        americano && coffee_ok && !americano_short(in),
        in->btn_hot_water && !s.hot_water_seen,
        in->btn_steam && !s.steam_seen
    };

    /* 이번 주기의 값을 모두 직전 값으로 정한 뒤 한꺼번에 바꾼다. */
    const int fault = safety_stop(in);
    const int off = off_request(in, &press);
    const rinse_t rinse = fault ? RN_NONE : next_rinse(in, &press, off);
    /* 끄는 중에 더 헹굴 것이 없으면 꺼진다 */
    const int stop = fault ||
                     (rinse == RN_NONE &&
                      (off || s.rinse == RN_OFF_COOL || s.rinse == RN_OFF_WAIT ||
                       s.rinse == RN_OFF_RINSE));
    const int32_t service = rinse == RN_OFF_COOL ? SV_COOL :
                            (stop || rinse != RN_NONE) ? SV_NONE :
                            next_service(in, &press);
    const int32_t state = stop ? ST_OFF :
                          rinse != RN_NONE ? rinse_state(rinse) :
                          next_state(in, &press, service);
    const phase_t phase = next_phase(in, state, service, rinse);
    const int32_t heater = next_heater(in->boiler_temp_dc, state, service);
    const int32_t motor = next_motor(in, state, service, phase, rinse);
    const int32_t drink = next_drink(in, &press, phase);
    const pour_t pour = next_pour(in, phase, drink);
    const int32_t two_cup = phase == PH_IDLE ? 0 :
                            s.phase == PH_IDLE ? in->two_cup_sw != 0 : s.two_cup;
    const int32_t grind_ms = next_grind_ms(in, phase, two_cup);
    /* 유닛에 남은 원두가 있으면 그만큼 덜 간다 (BREW-015) */
    const int32_t grinder = phase == PH_GRIND && !brew_hold(in) && s.bean_ms < grind_ms;
    const int32_t brew = (phase == PH_BREW && !brew_hold(in)) || rinsing(rinse);
    const int still_rinsing = rinsing(rinse) && rinsing(s.rinse);
    /* 물이 나오지 않으면 이번 식히기에서는 다시 흘리지 않는다 (SVC-032) */
    const int32_t flush_dry = service == SV_COOL && s.service == SV_COOL &&
                              (s.flush_dry || no_water(in));
    /* 물통이나 물받이 문제로 멈춘 물은 문제가 없어지면 다시 흘린다 (SVC-024) */
    const int32_t flush = service == SV_COOL && !flush_dry &&
                          !water_low(in) && !tray_bad(in);
    const int32_t valve_hot = service == SV_HOT_WATER || flush ||
                              (pour == POUR_ON && !brew_hold(in));

    /* 아메리카노에 쓸 물이 모자라면 5초를 채워 알린다 (SUP-012) */
    if (s.state == ST_READY && americano && americano_short(in) &&
        !press.espresso && !fault && !off) {
        s.notice_ms = NOTICE_MS;
    } else if (state == ST_OFF || s.notice_ms <= TICK_MS) {
        s.notice_ms = 0;
    } else {
        s.notice_ms -= TICK_MS;
    }

    /* 원두를 쓴 음료는 끝나거나 끊긴 주기에 잔 수만큼 센다 (SUP-005, 006) */
    if (bin_emptied(in)) {
        s.grounds_count = 0;
    }
    if (s.cup_ground && phase == PH_IDLE) {
        s.grounds_count += cups();
        if (s.grounds_count > GROUNDS_CUPS) {
            s.grounds_count = GROUNDS_CUPS;
        }
    }
    s.cup_ground = phase != PH_IDLE && (s.cup_ground || grinder || phase == PH_PRESS);
    s.grounds_out_ms = in->grounds_present
                           ? 0 : add_tick(s.grounds_out_ms, GROUNDS_OUT_MS);

    s.off_pending = phase != PH_IDLE && s.phase != PH_IDLE &&
                    (s.off_pending || press.power);
    /* 펌프를 켠 첫 주기의 유량은 이번 추출의 물이 아니다 (BREW-021) */
    if (phase != PH_BREW || s.phase != PH_BREW) {
        s.water_dml = 0;
    } else if (s.valve_brew) {
        s.water_dml += in->flow_dml;
    }
    /* 온수도 멈춰 있던 동안은 양과 시간을 세지 않는다 (BREW-030, 031) */
    if (pour != POUR_ON || s.pour != POUR_ON) {
        s.pour_dml = 0;
        s.pour_ms = 0;
    } else if (s.valve_hot) {
        s.pour_dml += in->flow_dml;
        s.pour_ms = add_tick(s.pour_ms, 2 * POUR_LIMIT_MS);
    }
    s.phase_ms = (phase == s.phase) ? step_time() : 0;
    s.move_ms = (motor != MOTOR_STOP && motor == s.motor)
                    ? add_tick(s.move_ms, MOVE_LIMIT_MS) : 0;
    s.pump_off_ms = brew ? 0 : add_tick(s.pump_off_ms, REST_MS);
    s.hot_water_dml = (service == SV_HOT_WATER && s.service == SV_HOT_WATER)
                          ? s.hot_water_dml + in->flow_dml : 0;
    s.dry_ms = (((valve_hot && s.valve_hot) || still_rinsing) && in->flow_dml == 0)
                   ? add_tick(s.dry_ms, NO_WATER_MS) : 0;
    s.service_ms = (service == s.service)
                       ? add_tick(s.service_ms, STEAM_HEAT_LIMIT_MS) : 0;
    /* 펌프를 켠 첫 주기의 유량은 이번 헹굼의 물이 아니다 (RIN-014) */
    s.rinse_dml = still_rinsing ? s.rinse_dml + in->flow_dml : 0;
    if (s.rinse_dml > RINSE_DML_MAX) {
        s.rinse_dml = RINSE_DML_MAX;
    }
    s.rinse_ms = (rinse == s.rinse) ? add_tick(s.rinse_ms, RINSE_LIMIT_MS) : 0;
    s.coffee_made = state != ST_OFF && s.state != ST_OFF &&
                    (s.coffee_made || (phase == PH_BREW && brew));
    /* 처음 예열하는 시간은 세지 않고, 동작이 끝난 주기부터 다시 잰다 (RIN-018) */
    s.idle_ms = ((state == ST_HEATING || state == ST_READY) &&
                 (s.state == ST_HEATING || s.state == ST_READY) && s.ready_seen)
                    ? add_tick(s.idle_ms, IDLE_OFF_MS) : 0;
    s.ready_seen = state != ST_OFF && (s.ready_seen || state == ST_READY);
    s.power_seen = in->btn_power != 0;
    s.espresso_seen = in->btn_espresso != 0;
    s.americano_seen = in->btn_americano != 0;
    s.hot_water_seen = in->btn_hot_water != 0;
    s.steam_seen = in->btn_steam != 0;
    s.service = service;
    s.flush_dry = flush_dry;
    s.valve_hot = valve_hot;
    s.state = state;
    s.bean_ms = next_bean_ms(in, phase, grinder);
    s.grind_ms = grind_ms;
    s.two_cup = two_cup;
    s.drink = drink;
    s.pour = pour;
    s.phase = phase;
    s.rinse = rinse;
    s.grinder = grinder;
    s.valve_brew = brew;
    s.heater = heater;
    s.motor = motor;

    out->machine_state = state;
    out->heater_on = heater;
    out->grinder_on = grinder;
    out->unit_motor = motor;
    out->pump_on = brew || valve_hot;
    out->valve_brew = brew;
    out->valve_hot_water = valve_hot;
    out->valve_steam = (service == SV_STEAM_ON);
    out->service_state = service;
    out->need_water = state != ST_OFF && (water_low(in) || s.notice_ms > 0);
    out->need_tray = state != ST_OFF && tray_bad(in);
    out->need_grounds = state != ST_OFF && s.grounds_count >= GROUNDS_CUPS;
    out->drink_type = drink;
    out->rinse_active = rinsing(rinse);
}

/* 전자동 커피머신 제어기. 요구사항: spec/docs (괄호 안은 요구사항 ID) */
#include "controller.h"

#define TICK_MS            100   /* ctrl_step 호출 간격 */

#define TEMP_TARGET_DC     930   /* 준비 표시, 히터 끄는 온도 */
#define TEMP_HEAT_ON_DC    920   /* 이 온도 미만이면 히터를 켠다 */
#define TEMP_COOLED_DC     880   /* 이 온도 미만이면 준비를 거둔다 */
#define TEMP_BREW_MAX_DC   950   /* 스팀 뒤나 켤 때 이 온도를 넘으면 식힌다 */
#define TEMP_STEAM_DC      1300  /* 스팀 준비 표시, 히터 끄는 온도 */
#define TEMP_STEAM_ON_DC   1290  /* 스팀 유지 중 이 온도 미만이면 히터를 켠다 */
#define TEMP_OVERHEAT_DC   1450  /* 이 온도를 넘으면 과열 */
#define TEMP_RELEASE_DC    1300  /* 과열은 이 온도 이하에서만 해제한다 */
#define TEMP_SENSOR_MAX_DC 1600  /* 이 온도를 넘으면 센서 고장 */
#define TEMP_SENSOR_MIN_DC 0     /* 이 온도 이하이면 센서 고장 */

#define GRIND_WEAK_MS      5000
#define GRIND_NORMAL_MS    7000  /* 다이얼 값이 1~3이 아닐 때도 쓴다 */
#define GRIND_STRONG_MS    9000
#define GRIND_TWO_CUP_MS   10000 /* 2잔. 추출 유닛에 들어가는 한도이기도 하다 */
#define REST_MS            2000  /* 압력이 빠지는 시간 */
#define BREW_LIMIT_MS      60000 /* 물이 조금씩만 나올 때의 한 잔 추출 한도. 2잔은 두 배 */
#define MOVE_LIMIT_MS      8000  /* 유닛을 목표로 보내는 한 번의 시도 */
#define BACK_MS            1000  /* 닿지 못했을 때 반대쪽으로 빼는 시간 */
#define BACK_TRIES         2     /* 이만큼 빼고 다시 보내도 닿지 못하면 유닛 걸림 */
#define SHOT_DML           400   /* 한 잔 40.0mL. 2잔은 두 배 */
#define POUR_DML           1200  /* 아메리카노 한 잔에 더하는 온수 120.0mL. 2잔은 두 배 */
#define POUR_LIMIT_MS      120000 /* 아메리카노 한 잔의 온수 시간 한도. 2잔은 두 배 */
#define AMERICANO_ML       160   /* 아메리카노 한 잔에 드는 물. 2잔은 두 배 */
#define NOTICE_MS          5000  /* 아메리카노에 쓸 물이 모자랄 때 물 보충 표시를 켜 두는 시간 */

#define HOT_WATER_DML      2000   /* 온수 200.0mL */
#define HOT_WATER_LIMIT_MS 120000
#define NO_FLOW_MS         3000   /* 펌프를 돌리는데 유량 0이 이만큼 이어지면 급수 이상 */
#define STEAM_HEAT_LIMIT_MS  300000
#define STEAM_READY_LIMIT_MS 180000
#define STEAM_ON_LIMIT_MS    120000

#define TEMP_RINSE_DC      600    /* 켠 순간 이 온도 미만이면 예열 뒤에 헹군다 */
#define RINSE_DML          300    /* 헹구는 물 30.0mL */
#define RINSE_DML_MAX      320    /* 양을 저장하는 상한. 재는 데는 영향이 없다 */
#define RINSE_LIMIT_MS     60000  /* 헹굼 한도이자, 끄기 전에 헹굴 수 있기를 기다리는 한도 */
#define IDLE_OFF_MS        1800000 /* 30분 동안 쓰지 않으면 끈다 */

#define FROTH_MS           20000   /* 한 잔의 우유 거품 */
#define MILK_GAP_MS        3000    /* 2잔의 두 거품 사이에 쉬는 시간 */
#define MILK_HEAT_LIMIT_MS 300000  /* 우유용 스팀을 데우는 한도 */
#define MILK_HALT_LIMIT_MS 180000  /* 통이 빠져 멈춘 우유 거품을 기다리는 한도 */
#define WASH_MS            15000   /* 우유 라인 세척 */
#define MILK_DIRTY_MS      600000  /* 라떼가 끝나고 이만큼 안 씻으면 세척 표시를 켜고 라떼를 막는다 */
#define MILK_STALE_MS      1200000 /* 이만큼 지났으면 이미 시작한 라떼에도 우유를 내지 않는다 */

#define LOAD_HEATER_W      1300
#define LOAD_GRINDER_W     250
#define LOAD_UNIT_MOTOR_W  200   /* 어느 방향이든 같다 */
#define LOAD_PUMP_W        60
#define HEATER_OFF_MS      1000  /* 절전일 때 히터가 이만큼 꺼져 있어야 그라인더와 유닛 모터를 돌린다 */

#define DESCALE_DUE_DML    500000  /* 펌프로 내보낸 물이 50.0L이면 석회 제거 표시 */
#define DESCALE_HOLD_MS    3000    /* 버튼을 이만큼 누르고 있으면 석회 제거를 시작한다 */
#define DESCALE_DOSE_DML   1000    /* 한 번에 내보내는 세정액 100.0mL */
#define DESCALE_DOSES      4
#define DESCALE_SOAK_MS    300000  /* 세정액을 담가 두는 시간 */
#define DESCALE_FLUSH_DML  3000    /* 새 물로 헹구는 양 300.0mL */
#define DESCALE_DML_MAX    3020    /* 양을 저장하는 상한. 재는 데는 영향이 없다 */
#define DESCALE_FLUSH_LIMIT_MS 360000   /* 헹구는 물을 내보내는 시간 한도 */
#define DESCALE_WAIT_LIMIT_MS  1800000  /* 새 물을 기다리는 한도 */
#define TEMP_DESCALE_DC    600     /* 석회 제거 중 히터 끄는 온도 */
#define TEMP_DESCALE_ON_DC 580     /* 석회 제거 중 이 온도 미만이면 히터를 켠다 */

#define QUEUE_GAP_MS       5000    /* 앞 음료가 끝나고 다음 예약을 시작하기까지. 컵을 바꾸는 시간 */
#define QUEUE_WAIT_MS      180000  /* 차례에 막힌 예약을 기다리는 한도 */

#define TANK_LOW_ML        100   /* 이 양 미만이면 물 보충 표시 */
#define GROUNDS_CUPS       10    /* 이만큼 쌓이면 찌꺼기통 비우기 표시 */
#define GROUNDS_OUT_MS     5000  /* 이만큼 이어서 뺐다가 끼우면 비운 것으로 본다 */

enum { ST_OFF = 0, ST_HEATING = 1, ST_READY = 2, ST_BUSY = 3 };
enum {  /* service_state */
    SV_NONE = 0, SV_HOT_WATER = 1, SV_STEAM_HEAT = 2,
    SV_STEAM_READY = 3, SV_STEAM_ON = 4, SV_COOL = 5
};
enum { MOTOR_STOP = 0, MOTOR_PRESS = 1, MOTOR_HOME = 2 };
enum {  /* fault_code. 1~3은 기기를 멈추고, 4는 커피와 유닛만 막는다 */
    FC_NONE = 0, FC_SENSOR = 1, FC_OVERHEAT = 2, FC_NO_FLOW = 3, FC_JAM = 4
};
enum { GOAL_NONE = 0, GOAL_PRESS = 1, GOAL_HOME = 2 };  /* 유닛을 보내려는 위치 */
enum { DRINK_NONE = 0, DRINK_ESPRESSO = 1, DRINK_AMERICANO = 2 };

/* 예약한 음료 */
typedef enum { ORD_NONE, ORD_ESPRESSO, ORD_AMERICANO, ORD_LATTE } order_t;

typedef struct {
    order_t kind;
    int32_t two_cup;   /* 예약 버튼을 누른 주기의 2잔 스위치 */
    int32_t strength;  /* 예약 버튼을 누른 주기의 농도 1~3 */
} order_slot_t;

/* 이번 주기의 예약 판단 */
typedef struct {
    int on;       /* 직전 주기에 예약이 있었음 */
    int stuck;    /* 차례가 되었는데 물이나 통 때문에 막혀 기다림 */
    int is_short; /* 먼저 만들 아메리카노에 쓸 물이 모자람 */
    int expire;   /* 막힌 채 3분이 지남 */
    int drop;     /* 우유 때문에 만들 수 없는 라떼 예약을 지움 */
    int go;       /* 먼저 한 예약을 시작함 */
    int lock;     /* 예약이 기다리므로 온수, 스팀, 우유 세척 버튼을 받지 않음 */
} queue_plan_t;

/* 아메리카노에 더할 온수 */
typedef enum {
    POUR_NONE,  /* 에스프레소이거나, 다 내보냈거나, 취소됨 */
    POUR_WAIT,  /* 추출이 끝나기를 기다림 */
    POUR_ON     /* 내보내는 중. 통이 빠져 멈춘 동안도 든다 */
} pour_t;

/* 우유 라인의 단계 */
typedef enum {
    MK_NONE,   /* 할 일이 없음 */
    MK_WAIT,   /* 라떼의 추출이 끝나기를 기다림 */
    MK_HEAT,   /* 스팀 온도로 데우는 중 */
    MK_FROTH,  /* 우유 거품. 통이 빠져 멈춘 동안도 든다 */
    MK_GAP,    /* 2잔의 두 거품 사이에 쉬는 중 */
    MK_WASH    /* 우유 라인 세척. 라떼와 관계없다 */
} milk_t;

/* 우유 라인의 위생 상태 */
typedef enum {
    ML_CLEAN,   /* 씻은 뒤로 우유가 지나가지 않음 */
    ML_IN_USE,  /* 지금 만드는 라떼에서 우유가 지나감 */
    ML_DIRTY    /* 라떼가 끝나고 아직 씻지 않음 */
} milk_line_t;

typedef enum {
    PH_IDLE,       /* 만들지 않음 */
    PH_WAIT_HOME,  /* 분쇄 전 원위치 대기 */
    PH_GRIND,
    PH_PRESS,      /* 압착 위치로 이동 */
    PH_BREW,
    PH_REST,       /* 압력 빼기 */
    PH_RETURN      /* 원위치로 복귀. 아메리카노이면 온수, 라떼이면 우유도 내보낸다 */
} phase_t;

/* 자동 헹굼 */
typedef enum {
    RN_NONE,         /* 헹굼과 관계없음 */
    RN_DUE,          /* 켤 때 헹굼을 하기로 하고 예열이 끝나기를 기다림 */
    RN_START_COOL,   /* 켤 때 헹구기 전에 난 고장을 뜨거운 채 해제해 식히는 중 */
    RN_START_WAIT,   /* 예열은 끝났고 물, 물받이, 유닛 위치가 갖춰지기를 기다림 */
    RN_START_RINSE,  /* 켤 때 헹구는 중 */
    RN_OFF_COOL,     /* 끄기 전에 헹구려고 식히는 중 */
    RN_OFF_WAIT,     /* 끄기 전에 물, 물받이, 유닛 위치가 갖춰지기를 기다림 */
    RN_OFF_RINSE     /* 끄기 전에 헹구는 중 */
} rinse_t;

/* 석회 제거의 단계. 값은 descale_state와 같다. 고장으로 멈추거나 꺼진 동안에도 유지한다 */
typedef enum {
    DS_NONE = 0,
    DS_DOSE = 1,   /* 세정액 100mL를 내보내는 중 */
    DS_SOAK = 2,   /* 5분 담가 두는 중 */
    DS_WATER = 3,  /* 새 물을 기다리는 중 */
    DS_FLUSH = 4   /* 새 물 300mL로 헹구는 중 */
} descale_t;

/* 이번 주기의 석회 제거 판단 */
typedef struct {
    descale_t next;  /* 이번 주기의 단계 */
    int pending;     /* 직전 주기에 덜 끝나 있었음. 꺼져 있거나 고장으로 멈춘 때도 든다 */
    int run;         /* 이번 주기에 시작하거나 계속하거나 이음 */
    int done;        /* 헹굼까지 끝남 */
    int idle_off;    /* 새 물을 30분 기다려 꺼짐 (DSC-015) */
    int rinse;       /* 덜 끝난 채 식은 기기를 켜서 켤 때 헹굼을 미뤘음 (DSC-023) */
    int32_t dml;     /* 직전 주기의 단계에서 지금까지 내보낸 양 */
    int32_t ms;      /* 직전 주기의 단계에서 지금까지 지난 시간 */
} descale_plan_t;

/* 이번 주기에 새로 눌린 버튼과 받은 주문. 커피는 막히면 받지 않는다 */
typedef struct {
    int power;
    int espresso;   /* 이번 주기에 시작할 주문. 예약이 있으면 버튼이 아니라 예약의 차례가 정한다 */
    int americano;
    int latte;
    int hot_water;  /* 온수를 멈추는 버튼. 예약이나 막힘과 관계없다 */
    int steam;      /* 스팀을 다음 단계로 넘기거나 멈추는 버튼. 예약과 관계없다 */
    int hot_water_start;  /* 온수를 시작하는 버튼 (SVC-001) */
    int steam_start;      /* 스팀을 시작하는 버튼 (SVC-002, 016) */
    int wash;       /* 식히는 중에는 기억하므로 막힘은 시작할 때 따로 본다 (MILK-016, 019) */
} press_t;

/* 이번 주기의 고장 판단 */
typedef struct {
    int32_t code;     /* 이번 주기의 고장 번호 */
    int hard;         /* 기기를 멈추는 고장(1~3)이 떠 있음 */
    int off;          /* 안전 정지나 고장 중 끄기로 바로 꺼짐 (SAFE-006, 007, FLT-010) */
    int release_hot;  /* 1~3을 해제했는데 아직 뜨거움 (FLT-012) */
    int return_wait;  /* 취소한 커피의 유닛이 돌아오기를 기다림 (FLT-014) */
} fault_t;

/* 직전 주기의 값 */
static struct {
    int32_t state;
    int32_t heater_off_ms;  /* 히터가 꺼진 뒤 지난 시간. 꺼진 동안이나 절전이 아닐 때도 잰다 */
    int32_t heat_want;      /* 절전 때문에 끄지 않았다면 히터가 켜져 있을지 */
    int32_t motor;
    phase_t phase;
    int32_t grinder;
    int32_t valve_brew;
    int32_t phase_ms;     /* 지금 단계에서 지난 시간. 멈춰 있던 분쇄와 추출은 세지 않는다 */
    int32_t water_dml;    /* 이번 추출에서 내린 물 */
    int32_t move_ms;      /* 유닛을 보내는 지금 시도나 빼는 동작에서 지난 시간 */
    int32_t pump_off_ms;  /* 추출이나 헹굼이 멈춘 뒤 지난 시간. 꺼진 동안에도 잰다 */
    int32_t off_pending;  /* 이번 잔 뒤에 꺼질 예정 */
    int32_t service;
    int32_t service_ms;     /* service가 지금 값이 된 주기부터 지난 시간 */
    int32_t hot_water_dml;  /* 이번 온수에서 내보낸 물 */
    int32_t valve_hot;
    int32_t pump;
    int32_t dry_ms;         /* 펌프를 돌리는데 유량 0이 이어진 시간 */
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
    int32_t fault;          /* 고장 번호. 꺼진 동안에도 유지한다 */
    int32_t return_wait;    /* 고장으로 취소한 커피의 유닛이 돌아오기를 기다림 */
    int32_t rinse_owed;     /* 유닛 걸림으로 건너뛴 켤 때 헹굼이 남음 */
    int32_t unit_goal;
    int32_t unit_back;      /* 목표에 닿지 못해 반대쪽으로 빼는 중 */
    int32_t unit_tries;     /* 지금 목표로 보내면서 뺀 횟수 */
    int32_t unit_paused;    /* 통이 빠졌거나 절전으로 히터가 꺼지기를 기다려 이동을 멈춤 */
    int32_t unit_hold;      /* 통이 빠진 채 고장을 해제해, 끼울 때까지 유닛을 멈춰 둠 */
    int32_t latte;          /* 라떼를 만드는 중. 물통이 빠져 취소되면 바로 0 */
    milk_t milk;
    int32_t milk_ms;        /* milk가 지금 값이 된 주기부터 지난 시간. 멈춰 있던 거품은 세지 않는다 */
    int32_t milk_count;     /* 2잔에서 첫 거품을 끝냈음 */
    int32_t milk_halt_ms;   /* 통이 빠져 거품이 이어서 멈춰 있는 시간 */
    int32_t valve_milk;
    milk_line_t milk_line;  /* 꺼진 동안에도 유지한다 */
    int32_t milk_dirty_ms;  /* 라떼가 끝난 뒤 씻지 않고 지난 시간. 꺼진 동안에도 잰다.
                               절전인 라떼가 우유를 다 낸 뒤 통이 빠져 멈춘 시간도 넣는다 */
    int32_t wash_wait;      /* 식히는 중에 누른 우유 세척 버튼을 기억함 */
    int32_t idle_cool;      /* 쓰지 않은 시간으로 치는 식히기 (라떼 뒤, 고장 해제 뒤) */
    descale_t descale;
    int32_t descale_ms;     /* 지금 단계에서 지난 시간. 멈추거나 꺼진 동안은 세지 않는다 */
    int32_t descale_dml;    /* 지금 단계에서 내보낸 물 */
    int32_t descale_count;  /* 내보내고 담가 두기를 마친 횟수 */
    int32_t descale_swap;   /* 새 물을 기다리는 동안 물통이 빠진 적이 있음 */
    int32_t descale_rinse;  /* 석회 제거가 끝나면 미룬 켤 때 헹굼을 해야 함 */
    int32_t descale_hold_ms;    /* 준비 상태에서 석회 제거 버튼을 이어서 누른 시간 */
    int32_t descale_total_dml;  /* 석회 제거 뒤로 펌프가 내보낸 물. 꺼진 동안에도 유지한다 */
    order_slot_t queue[2];  /* 예약. 앞에서부터 채운다 */
    int32_t queue_ms;       /* 앞 음료가 끝났거나 막힘, 고장, 온수, 스팀, 세척이 끝난 뒤 지난 시간 */
    int32_t queue_wait_ms;  /* 시작할 차례가 된 예약이 막혀 기다린 시간 */
    int32_t bin_ok_ms;      /* 물받이와 찌꺼기통 문제가 없어진 뒤 지난 시간. 문제가 있으면 -TICK_MS */
    int32_t cup_strength;   /* 예약으로 시작한 음료의 농도 1~3. 0이면 다이얼을 따른다 */
    int32_t cancel_seen;
    int32_t descale_seen;
    int32_t latte_seen;
    int32_t milk_clean_seen;
    int32_t power_seen;
    int32_t espresso_seen;
    int32_t americano_seen;
    int32_t hot_water_seen;
    int32_t steam_seen;
    int32_t ack_seen;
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

static int water_low(const ctrl_in_t *in)
{
    return !in->tank_present || in->tank_level_ml < TANK_LOW_ML;
}

/* 100mL 이상 남았지만 아메리카노를 만들기에는 모자란가 */
static int americano_short(const ctrl_in_t *in, int two_cup)
{
    return !water_low(in) &&
           in->tank_level_ml < (two_cup ? 2 * AMERICANO_ML : AMERICANO_ML);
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

/* 시간 한도(SAFE-004)나 압착 위치 이탈(SAFE-005)로 추출이 끝나는가 */
static int brew_fail(const ctrl_in_t *in)
{
    return s.phase == PH_BREW && !brew_full(in) &&
           (step_time() >= cups() * BREW_LIMIT_MS ||
            (!in->unit_at_press && !brew_hold(in)));
}

/* 아메리카노 온수가 정한 양이나 시간 한도로 끝나는가 */
static int pour_done(const ctrl_in_t *in)
{
    return s.pour == POUR_ON &&
           s.valve_hot &&
           (s.pour_dml + in->flow_dml >= cups() * POUR_DML ||
            s.pour_ms + TICK_MS >= cups() * POUR_LIMIT_MS);
}

/* 추출이나 온수가 남았는데 물통이 빠졌는가. 다시 끼워도 잇지 않는다 */
static int drink_cancel(const ctrl_in_t *in)
{
    return !in->tank_present &&
           (s.phase == PH_WAIT_HOME || s.phase == PH_GRIND ||
            s.phase == PH_PRESS || s.phase == PH_BREW || s.pour != POUR_NONE);
}

/* 우유 라인의 지금 단계에서 지난 시간. 멈춰 있던 거품의 주기는 더하지 않는다 (MILK-023) */
static int32_t milk_time(void)
{
    if (s.milk == MK_FROTH && !s.valve_milk) {
        return s.milk_ms;
    }
    return add_tick(s.milk_ms, MILK_HEAT_LIMIT_MS);
}

static int froth_done(void)
{
    return s.milk == MK_FROTH && milk_time() >= FROTH_MS;
}

/* 라떼가 끝난 뒤 limit만큼 씻지 않았는가 */
static int milk_unwashed(int32_t limit)
{
    return s.milk_line == ML_DIRTY && s.milk_dirty_ms + TICK_MS >= limit;
}

/* 라떼의 우유 단계가 끝나는가. 다 냈거나, 더 낼 수 없다 (MILK-008) */
static int milk_end(const ctrl_in_t *in)
{
    const int hot = in->boiler_temp_dc >= TEMP_STEAM_DC;

    switch (s.milk) {
    case MK_HEAT:
        return milk_unwashed(MILK_STALE_MS) ||
               (hot ? !in->milk_present : milk_time() >= MILK_HEAT_LIMIT_MS);
    case MK_FROTH:
        return milk_unwashed(MILK_STALE_MS) || !in->milk_present ||
               (froth_done() && (!s.two_cup || s.milk_count)) ||
               (!s.valve_milk && brew_hold(in) &&
                s.milk_halt_ms + TICK_MS >= MILK_HALT_LIMIT_MS);
    case MK_GAP:
        return !in->milk_present;
    default:
        return 0;
    }
}

/* 15초를 다 씻었는가. 같은 주기에 멈추거나 꺼져도 씻은 것이다 */
static int wash_done(void)
{
    return s.milk == MK_WASH && milk_time() >= WASH_MS;
}

/* 유닛 복귀와 온수, 우유가 모두 끝났는가 */
static int cup_done(const ctrl_in_t *in)
{
    return s.phase == PH_RETURN && in->unit_at_home &&
           (s.pour == POUR_NONE || pour_done(in) || !in->tank_present) &&
           (s.milk == MK_NONE || milk_end(in));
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

/* 헹굼이 끝나는가. 도중에 통이나 유닛 문제가 생겨도 끝난 것으로 보고 잇지 않는다 (RIN-004, 009) */
static int rinse_done(const ctrl_in_t *in)
{
    return rinsing(s.rinse) &&
           (s.rinse_dml + in->flow_dml >= RINSE_DML ||
            !in->tank_present || !in->tray_present || !in->unit_at_home ||
            s.rinse_ms + TICK_MS >= RINSE_LIMIT_MS);
}

/* 고장 번호 없이 바로 꺼지는 조건 (SAFE-006, 007) */
static int safety_stop(const ctrl_in_t *in)
{
    if (in->unit_at_home && in->unit_at_press) {
        return 1;
    }
    return ((s.service == SV_STEAM_HEAT && service_timeout(STEAM_HEAT_LIMIT_MS)) ||
            (s.milk == MK_HEAT && milk_time() >= MILK_HEAT_LIMIT_MS)) &&
           in->boiler_temp_dc <= TEMP_BREW_MAX_DC;  /* 300초를 데워도 오르지 않음 */
}

static int is_hard(int32_t code)
{
    return code == FC_SENSOR || code == FC_OVERHEAT || code == FC_NO_FLOW;
}

static int sensor_bad(int32_t temp)
{
    return temp <= TEMP_SENSOR_MIN_DC || temp > TEMP_SENSOR_MAX_DC;
}

/* 두 번 빼고 다시 보낸 8초에도 목표에 닿지 못했는가 */
static int unit_jam(const ctrl_in_t *in)
{
    return !s.unit_back && s.unit_tries >= BACK_TRIES && !s.unit_paused &&
           s.move_ms + TICK_MS >= MOVE_LIMIT_MS &&
           ((s.unit_goal == GOAL_PRESS && !in->unit_at_press) ||
            (s.unit_goal == GOAL_HOME && !in->unit_at_home));
}

/* 확인 버튼으로 고장이 해제되는가. 원인이 남았을 때 누른 것은 기억하지 않는다 */
static int fault_clear(const ctrl_in_t *in, int ack)
{
    switch (s.fault) {
    case FC_SENSOR:
        return ack && !sensor_bad(in->boiler_temp_dc);
    case FC_OVERHEAT:
        return ack && in->boiler_temp_dc <= TEMP_RELEASE_DC;
    case FC_NO_FLOW:
    case FC_JAM:
        return ack;
    default:
        return 0;
    }
}

/* 이번 주기의 고장 번호. scan = 고장을 새로 찾는 때 (켜져 있거나 켜는 주기).
   겹치면 작은 번호를 띄우고, 이미 띄운 1~3은 해제할 때까지 바꾸지 않는다 */
static int32_t next_fault(const ctrl_in_t *in, int scan, int clear)
{
    if (is_hard(s.fault) && !clear) {
        return s.fault;
    }
    if (scan) {
        if (sensor_bad(in->boiler_temp_dc)) {
            return FC_SENSOR;
        }
        if (in->boiler_temp_dc > TEMP_OVERHEAT_DC) {
            return FC_OVERHEAT;
        }
        if (s.pump && in->flow_dml == 0 && s.dry_ms + TICK_MS >= NO_FLOW_MS) {
            return FC_NO_FLOW;
        }
        if (unit_jam(in)) {
            return FC_JAM;
        }
    }
    return clear ? FC_NONE : s.fault;
}

/* 멈추거나 끄거나 헹구지 않을 때의 다음 온수/스팀 상태 */
static int32_t next_service(const ctrl_in_t *in, const press_t *press,
                            const fault_t *fault)
{
    const int32_t temp = in->boiler_temp_dc;
    const int32_t steam_end = temp > TEMP_BREW_MAX_DC ? SV_COOL : SV_NONE;

    switch (s.service) {
    case SV_HOT_WATER:
        return (s.hot_water_dml + in->flow_dml >= HOT_WATER_DML ||
                press->hot_water || service_timeout(HOT_WATER_LIMIT_MS) ||
                !in->tank_present || !in->tray_present) ? SV_NONE : SV_HOT_WATER;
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
        if (press->steam_start && s.rinse != RN_START_COOL) {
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
    if (fault->release_hot) {
        return SV_COOL;
    }
    if (s.latte && (cup_done(in) || fault->code == FC_JAM)) {
        return steam_end;  /* 라떼 뒤에도 스팀 뒤처럼 식힌다 (MILK-010) */
    }
    if (s.state == ST_READY && !press->espresso && !press->americano && !press->latte) {
        if (press->hot_water_start) {
            return SV_HOT_WATER;
        }
        if (press->steam_start) {
            return SV_STEAM_HEAT;
        }
    }
    return SV_NONE;
}

/* 멈추거나 끄거나 헹구지 않을 때의 다음 기기 상태 */
static int32_t next_state(const ctrl_in_t *in, const press_t *press,
                          const fault_t *fault, int32_t service, int wash, int skip)
{
    const int32_t temp = in->boiler_temp_dc;

    if (service != SV_NONE || wash) {
        return ST_BUSY;
    }
    switch (s.state) {
    case ST_OFF:
        if (!press->power) {
            return ST_OFF;
        }
        return temp >= TEMP_TARGET_DC ? ST_READY : ST_HEATING;
    case ST_HEATING:
        if (skip) {
            break;
        }
        /* 취소한 커피의 유닛이 돌아온 뒤에 준비가 된다 (FLT-015) */
        return (temp >= TEMP_TARGET_DC && !fault->return_wait) ? ST_READY : ST_HEATING;
    case ST_READY:
        if (press->espresso || press->americano || press->latte) {
            return ST_BUSY;
        }
        break;
    default:
        if (s.phase != PH_IDLE && !cup_done(in) && fault->code != FC_JAM) {
            return ST_BUSY;  /* 만들던 음료는 끝낸다 (BREW-022) */
        }
        if (fault->return_wait) {
            return ST_HEATING;  /* 해제한 뒤 식히기가 끝나도 유닛을 기다린다 (SVC-007) */
        }
        break;
    }
    return temp < TEMP_COOLED_DC ? ST_HEATING : ST_READY;
}

/* 버튼을 3.0초 누르고 있는 주기에 물과 물받이도 갖춰지고 예약이 없는가. 찌꺼기통과 유닛
   걸림은 관계없다. 이때 막혔으면 뗐다가 다시 눌러야 한다 (DSC-003, 004) */
static int descale_order(const ctrl_in_t *in)
{
    return in->btn_descale && s.descale_hold_ms == DESCALE_HOLD_MS &&
           !water_low(in) && !tray_bad(in) && s.queue[0].kind == ORD_NONE;
}

/* 30분 동안 쓰지 않아 끌 때인가. 같은 주기에 받는 주문이 있으면 주문을 따른다 */
static int auto_off(const ctrl_in_t *in, const press_t *press, int hard)
{
    if ((s.state != ST_HEATING && s.state != ST_READY && !s.idle_cool) ||
        !s.ready_seen || s.idle_ms + TICK_MS < IDLE_OFF_MS) {
        return 0;
    }
    if (hard) {
        return 1;
    }
    if (s.idle_cool) {
        return !press->steam_start;  /* 식히는 중에는 스팀만 다시 시작할 수 있다 */
    }
    return !(s.state == ST_READY &&
             (press->espresso || press->americano || press->latte || press->steam_start ||
              press->hot_water_start || descale_order(in) ||
              (press->wash && !water_low(in) && !tray_bad(in))));
}

/* 이번 주기에 끄기 시작하는가. 헹굴 것이 있으면 헹군 뒤에 꺼진다 */
static int off_request(const ctrl_in_t *in, const press_t *press, int idle_off)
{
    if (s.phase != PH_IDLE) {
        /* 커피는 음료가 끝난 뒤에 끈다 (BREW-014) */
        return cup_done(in) && (s.off_pending || press->power);
    }
    if (s.descale != DS_NONE) {
        return 0;  /* 석회 제거 중에는 전원 버튼도 무시한다. 고장 중에는 fault_off가 정한다 */
    }
    if (s.state == ST_OFF || s.rinse == RN_OFF_COOL ||
        s.rinse == RN_OFF_WAIT || s.rinse == RN_OFF_RINSE) {
        return 0;  /* 꺼져 있거나 이미 끄는 중 */
    }
    return press->power || idle_off;
}

/* 켤 때 헹굴 차례인가. 예열이 끝났거나, 해제한 뒤 식히기가 끝났다 */
static int start_heated(const ctrl_in_t *in, const fault_t *fault, int off)
{
    const int32_t temp = in->boiler_temp_dc;

    if (off || fault->off || fault->hard || fault->release_hot) {
        return 0;
    }
    return (s.rinse == RN_DUE && s.bean_ms == 0 && temp >= TEMP_TARGET_DC) ||
           (s.rinse == RN_START_WAIT && temp >= TEMP_COOLED_DC) ||
           (s.rinse == RN_START_COOL && temp <= TEMP_BREW_MAX_DC);
}

/* 유닛 걸림으로 건너뛴 헹굼을 할 차례인가 (RIN-024). 물이나 통에 문제가 있으면 미룬다 */
static int owed_rinse(const ctrl_in_t *in, const fault_t *fault, int off)
{
    return s.rinse_owed && s.rinse == RN_NONE && s.descale == DS_NONE && !off && !fault->off &&
           fault->code == FC_NONE && !fault->release_hot &&
           (s.state == ST_HEATING || s.state == ST_READY) &&
           !water_low(in) && !tray_bad(in) && in->grounds_present;
}

/* 하던 석회 제거를 계속할 때의 다음 단계 */
static descale_t descale_step(const ctrl_in_t *in, int32_t dml, int32_t ms)
{
    switch (s.descale) {
    case DS_DOSE:
        return dml >= DESCALE_DOSE_DML ? DS_SOAK : DS_DOSE;
    case DS_SOAK:
        if (ms < DESCALE_SOAK_MS) {
            return DS_SOAK;
        }
        return s.descale_count >= DESCALE_DOSES - 1 ? DS_WATER : DS_DOSE;
    case DS_WATER:
        /* 이 단계에서 물통을 뺐다가 끼워야 새 물로 본다 (DSC-009) */
        return (s.descale_swap && !water_low(in) && !tray_bad(in)) ? DS_FLUSH : DS_WATER;
    default:
        /* 시간 안에 다 헹구지 못하면 새 물부터 다시 한다 (DSC-011) */
        return ms >= DESCALE_FLUSH_LIMIT_MS ? DS_WATER : DS_FLUSH;
    }
}

/* 석회 제거를 시작하거나 잇거나 끝낼지 정한다. 헹굼 300mL를 다 내보내야만 끝나고,
   그 밖에 멈추거나 꺼진 때는 단계를 그대로 기억한다 (DSC-012, 013) */
static descale_plan_t plan_descale(const ctrl_in_t *in, const press_t *press,
                                   const fault_t *fault, int off, int owed)
{
    descale_plan_t d = {DS_NONE, 0, 0, 0, 0, 0, 0, 0};
    const int can_run = !fault->off && !fault->hard;

    if (s.descale == DS_NONE) {
        d.run = can_run && s.state == ST_READY && descale_order(in) && !off && !owed &&
                !press->power && !press->espresso && !press->americano &&
                !press->latte && !press->hot_water_start && !press->steam_start && !press->wash;
        d.next = d.run ? DS_DOSE : DS_NONE;
        return d;
    }
    d.pending = 1;
    d.next = s.descale;
    d.dml = s.descale_dml;
    d.ms = s.descale_ms;
    if ((s.descale == DS_DOSE || s.descale == DS_FLUSH) && s.valve_hot) {
        d.dml += in->flow_dml;
    }
    if (s.descale == DS_FLUSH ? s.valve_hot
                              : s.descale != DS_DOSE && s.state == ST_BUSY) {
        d.ms = add_tick(d.ms, DESCALE_WAIT_LIMIT_MS);
    }
    d.rinse = s.state != ST_OFF ? s.descale_rinse :
              press->power && !fault->off && s.bean_ms == 0 &&
              in->boiler_temp_dc < TEMP_RINSE_DC;
    if (!can_run || (s.state == ST_OFF && !press->power)) {
        return d;
    }
    if (s.descale == DS_FLUSH && d.dml >= DESCALE_FLUSH_DML) {
        d.done = 1;
        d.next = DS_NONE;
        return d;
    }
    d.next = descale_step(in, d.dml, d.ms);
    if (d.next == DS_WATER && s.descale == DS_WATER && s.state != ST_OFF &&
        d.ms >= DESCALE_WAIT_LIMIT_MS) {
        d.idle_off = 1;
    } else {
        d.run = 1;
    }
    return d;
}

/* 석회 제거 물을 내보내는가. 세정액은 물통이 100mL 밑이 되면 내보내던 중에도 멈췄다가
   채우면 남은 양을 잇는다 (요청 9의 신고 1). 새 물 헹굼은 시작할
   때만 100mL 이상이어야 하고, 내보내던 것은 물이 적어도 잇는다 (DSC-022) */
static int descale_pump(const ctrl_in_t *in, const descale_plan_t *d)
{
    return d->run && (d->next == DS_DOSE || d->next == DS_FLUSH) &&
           in->tank_present && !tray_bad(in) &&
           (!water_low(in) ||
            (d->next == DS_FLUSH && s.descale == DS_FLUSH &&
             (s.valve_hot || s.descale_dml > 0)));
}

/* 석회 제거의 양, 시간, 횟수를 기록한다. state는 이번 주기의 기기 상태 */
static void record_descale(const ctrl_in_t *in, const descale_plan_t *d, int32_t state)
{
    const int same = d->next == s.descale;

    /* 펌프가 도는 모든 동작의 물을 센다 (DSC-001) */
    if (d->done) {
        s.descale_total_dml = 0;
    } else if (s.pump) {
        s.descale_total_dml += in->flow_dml;
        if (s.descale_total_dml > DESCALE_DUE_DML) {
            s.descale_total_dml = DESCALE_DUE_DML;
        }
    }
    if (state == ST_READY && s.state == ST_READY && in->btn_descale &&
        (s.descale_hold_ms > 0 || !s.descale_seen)) {
        s.descale_hold_ms = add_tick(s.descale_hold_ms, DESCALE_HOLD_MS + TICK_MS);
    } else {
        s.descale_hold_ms = 0;
    }
    if (d->next != DS_DOSE && d->next != DS_SOAK) {
        s.descale_count = 0;
    } else if (s.descale == DS_SOAK && d->next == DS_DOSE) {
        s.descale_count++;
    }
    s.descale_dml = (same && (d->next == DS_DOSE || d->next == DS_FLUSH)) ? d->dml : 0;
    if (s.descale_dml > DESCALE_DML_MAX) {
        s.descale_dml = DESCALE_DML_MAX;
    }
    /* 새 물 기다리기만 꺼지면 처음부터 다시 센다 (DSC-010, 017) */
    s.descale_ms = (same && d->next != DS_NONE &&
                    !(d->next == DS_WATER && state == ST_OFF)) ? d->ms : 0;
    s.descale_swap = state != ST_OFF && d->next == DS_WATER &&
                     (!in->tank_present || s.descale_swap);
    s.descale_rinse = state != ST_OFF && !d->done && d->rinse;
    s.descale_seen = in->btn_descale != 0;
    s.descale = d->next;
}

/* 바로 꺼지지 않을 때의 다음 헹굼 단계. off = 이번 주기에 끄기 시작함,
   skip = 유닛 걸림으로 켤 때 헹굼을 건너뜀 */
static rinse_t next_rinse(const ctrl_in_t *in, const press_t *press,
                          const fault_t *fault, int off, int skip)
{
    const int32_t temp = in->boiler_temp_dc;

    if (fault->hard) {
        /* 켤 때 헹구기 전이면 해제한 뒤 다시 데워 헹군다. 헹구던 중이면 끝난 것으로 본다 */
        if (s.rinse == RN_DUE || s.rinse == RN_START_WAIT || s.rinse == RN_START_COOL ||
            (s.state == ST_OFF && press->power && temp < TEMP_RINSE_DC)) {
            return RN_DUE;
        }
        return RN_NONE;
    }
    /* 유닛에 원두가 남아 있으면 적시지 않으려고 헹구지 않는다 */
    if ((off && s.coffee_made && s.bean_ms == 0) ||
        ((s.rinse == RN_OFF_COOL || s.rinse == RN_OFF_WAIT) && !press->power)) {
        /* 온수나 스팀, 라떼를 쓰던 뜨거운 물은 식힌 뒤에 흘린다 (RIN-005) */
        if ((s.service != SV_NONE || s.latte) && temp > TEMP_BREW_MAX_DC) {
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
    if (off || skip) {
        return RN_NONE;
    }
    if (owed_rinse(in, fault, off)) {
        return RN_START_WAIT;
    }
    if (start_heated(in, fault, off)) {
        return rinse_ok(in) ? RN_START_RINSE : RN_START_WAIT;
    }
    switch (s.rinse) {
    case RN_START_RINSE:
        return rinse_done(in) ? RN_NONE : RN_START_RINSE;
    case RN_DUE:
        if (temp < TEMP_TARGET_DC) {
            return RN_DUE;
        }
        /* 유닛에 원두가 남아 있으면 헹구지 않는다 */
        return s.bean_ms == 0 ? RN_START_COOL : RN_NONE;
    case RN_START_WAIT:
        /* 식었으면 다시 데운 뒤 헹군다 (RIN-001) */
        return temp < TEMP_COOLED_DC ? RN_DUE : RN_START_COOL;
    case RN_START_COOL:
        return RN_START_COOL;
    default:
        return RN_NONE;
    }
}

/* 헹굼 단계에서의 기기 상태. RN_NONE에는 쓰지 않는다 */
static int32_t rinse_state(rinse_t rinse)
{
    return (rinse == RN_DUE || rinse == RN_START_WAIT) ? ST_HEATING : ST_BUSY;
}

/* other = 커피가 아닌 우유 세척이나 석회 제거를 함 */
static phase_t next_phase(const ctrl_in_t *in, int32_t state, int32_t service,
                          rinse_t rinse, int other)
{
    if (other || state != ST_BUSY || service != SV_NONE || rinse != RN_NONE) {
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

/* 이번 음료에 쓸 원두의 양. 처음 갈기 시작하는 주기의 농도로 정하고, 예약으로 시작한
   음료는 예약할 때의 농도를 쓴다 (BREW-028) */
static int32_t next_grind_ms(int32_t strength, phase_t phase, int32_t two_cup)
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
    return strength == 1 ? GRIND_WEAK_MS :
           strength == 3 ? GRIND_STRONG_MS : GRIND_NORMAL_MS;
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
        return press->espresso ? DRINK_ESPRESSO :
               press->americano ? DRINK_AMERICANO : DRINK_NONE;  /* 라떼는 0 */
    }
    return s.drink;
}

static int32_t next_latte(const ctrl_in_t *in, const press_t *press, phase_t phase)
{
    if (phase == PH_IDLE || drink_cancel(in)) {
        return 0;
    }
    return s.phase == PH_IDLE ? !press->espresso && !press->americano : s.latte;
}

/* 우유 세척을 시작하는가. off = 이번 주기에 끄기 시작함 (MILK-016) */
static int wash_start(const ctrl_in_t *in, const press_t *press,
                      const fault_t *fault, int off, int owed)
{
    if (off || fault->off || fault->hard || water_low(in) || tray_bad(in)) {
        return 0;
    }
    if (s.state == ST_READY) {
        return press->wash && !press->espresso && !press->americano &&
               !press->latte && !press->hot_water_start && !press->steam_start && !owed;
    }
    /* 식히는 중에 누른 것은 다 식은 주기에 씻는다 */
    return s.service == SV_COOL && s.rinse == RN_NONE &&
           (s.wash_wait || press->wash) && !press->steam_start &&
           in->boiler_temp_dc <= TEMP_BREW_MAX_DC;
}

/* 세척을 이어 가는가. 물통이나 물받이가 빠지면 끊고 다시 끼워도 잇지 않는다 (MILK-017) */
static int wash_stay(const ctrl_in_t *in, const fault_t *fault, int off)
{
    return s.milk == MK_WASH && !wash_done() && in->tank_present &&
           in->tray_present && !off && !fault->off && !fault->hard;
}

static milk_t next_milk(const ctrl_in_t *in, phase_t phase, int32_t latte, int wash)
{
    if (phase == PH_IDLE) {
        return wash ? MK_WASH : MK_NONE;
    }
    if (drink_cancel(in) || brew_fail(in) || milk_end(in)) {
        return MK_NONE;
    }
    if (s.phase == PH_IDLE) {
        return latte ? MK_WAIT : MK_NONE;
    }
    switch (s.milk) {
    case MK_WAIT:
        /* 유닛을 원위치로 돌리기 시작할 때 함께 데운다 (MILK-004) */
        return phase == PH_RETURN ? MK_HEAT : MK_WAIT;
    case MK_HEAT:
        return in->boiler_temp_dc >= TEMP_STEAM_DC ? MK_FROTH : MK_HEAT;
    case MK_FROTH:
        return froth_done() ? MK_GAP : MK_FROTH;
    case MK_GAP:
        return milk_time() >= MILK_GAP_MS ? MK_FROTH : MK_GAP;
    default:
        return s.milk;
    }
}

/* 우유 밸브가 한 번이라도 열린 라떼는 취소되어도 씻어야 한다 (MILK-020) */
static milk_line_t next_milk_line(int32_t latte, int frothing)
{
    if (latte && (s.milk_line == ML_IN_USE || frothing)) {
        return ML_IN_USE;
    }
    if (wash_done()) {
        return ML_CLEAN;
    }
    return s.milk_line == ML_IN_USE ? ML_DIRTY : s.milk_line;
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

/* 절전 때문에 끄지 않는다면 히터를 켤지. 고장 1~3에는 쓰지 않는다 */
static int32_t next_heat_want(int32_t temp, int32_t state, int32_t service, milk_t milk,
                              const descale_plan_t *descale)
{
    const int steam = service == SV_STEAM_HEAT || service == SV_STEAM_READY ||
                      service == SV_STEAM_ON ||
                      milk == MK_HEAT || milk == MK_FROTH || milk == MK_GAP;

    if (descale->run) {
        return temp < TEMP_DESCALE_ON_DC || (temp < TEMP_DESCALE_DC && s.heat_want);
    }
    if (state == ST_OFF || service == SV_COOL ||
        temp >= (steam ? TEMP_STEAM_DC : TEMP_TARGET_DC)) {
        return 0;
    }
    /* 스팀 온도로 데우는 중이거나, 켜거나 고장을 해제하거나 석회 제거가 끝날 때는 조금만 식었어도 바로 데운다 (PWR-012) */
    if (service == SV_STEAM_HEAT || milk == MK_HEAT ||
        s.state == ST_OFF || is_hard(s.fault) || descale->done ||
        temp < (steam ? TEMP_STEAM_ON_DC : TEMP_HEAT_ON_DC)) {
        return 1;
    }
    return s.heat_want;  /* 절전으로 껐던 히터도 이어서 데운다 (PSV-003) */
}

/* 절전인 라떼는 우유를 다 낼 때까지 유닛을 그대로 둔다. 이미 돌아가던 유닛은 끝까지 보낸다 (FLT-016) */
static int latte_keep(const ctrl_in_t *in, phase_t phase, milk_t milk)
{
    return in->power_save_sw && phase == PH_RETURN &&
           (milk == MK_HEAT || milk == MK_FROTH || milk == MK_GAP) &&
           !(s.unit_goal == GOAL_HOME && !s.unit_paused);
}

/* 유닛을 원위치로 보내기 전에 압력이 빠지기를 기다리는가. 절전이면 이때도 히터를 끈다 (PSV-001) */
static int home_wait(const ctrl_in_t *in, int32_t state, int32_t code, int unit_hold)
{
    return (state == ST_HEATING || state == ST_READY) && code == FC_NONE &&
           !in->unit_at_home && !unit_hold && s.pump_off_ms < REST_MS;
}

/* 유닛을 보낼 위치 (FLT-016). 고장이면 움직이지 않는다 */
static int32_t next_goal(const ctrl_in_t *in, int32_t code, int32_t state,
                         int32_t service, phase_t phase, rinse_t rinse, int other,
                         int keep)
{
    if (code != FC_NONE) {
        return GOAL_NONE;
    }
    if (phase == PH_PRESS) {
        return in->unit_at_press ? GOAL_NONE : GOAL_PRESS;
    }
    if (keep) {
        return GOAL_NONE;
    }
    if (state == ST_HEATING || state == ST_READY || service != SV_NONE ||
        rinse != RN_NONE || other || phase == PH_WAIT_HOME || phase == PH_RETURN) {
        /* 압력이 빠지기 전에는 움직이지 않는다 (BREW-017) */
        if (!in->unit_at_home && s.pump_off_ms >= REST_MS) {
            return GOAL_HOME;
        }
    }
    return GOAL_NONE;
}

/* 유닛 모터를 정하고 시도, 빼기, 멈춤을 기록한다 (FLT-017~019, SAFE-003) */
static int32_t move_unit(const ctrl_in_t *in, int32_t goal, int paused)
{
    /* 통이 빠졌거나 절전으로 멈췄다가 이어 가면 그 동작을 처음부터 다시 잰다 */
    const int32_t time = s.unit_paused ? 0 : s.move_ms + TICK_MS;

    if (goal == GOAL_NONE || goal != s.unit_goal) {
        s.unit_back = 0;
        s.unit_tries = 0;
        s.move_ms = 0;
    } else if (s.unit_back && time >= BACK_MS) {
        s.unit_back = 0;
        s.move_ms = 0;
    } else if (!s.unit_back && s.unit_tries < BACK_TRIES && time >= MOVE_LIMIT_MS) {
        s.unit_back = 1;
        s.unit_tries++;
        s.move_ms = 0;
    } else {
        s.move_ms = paused ? 0 : time;
    }
    s.unit_goal = goal;
    s.unit_paused = paused;

    if (goal == GOAL_NONE || paused) {
        return MOTOR_STOP;
    }
    if (!s.unit_back) {
        return goal == GOAL_PRESS ? MOTOR_PRESS : MOTOR_HOME;
    }
    /* 빼다가 반대쪽 끝에 닿으면 모터만 멈추고 1초를 채운다 */
    if (goal == GOAL_PRESS) {
        return in->unit_at_home ? MOTOR_STOP : MOTOR_HOME;
    }
    return in->unit_at_press ? MOTOR_STOP : MOTOR_PRESS;
}

/* 물받이와 찌꺼기통 문제가 없어진 뒤 지난 시간. 없어진 주기에 0이다 */
static int32_t bin_ok_time(const ctrl_in_t *in)
{
    return (tray_bad(in) || grounds_bad(in)) ? -TICK_MS : add_tick(s.bin_ok_ms, QUEUE_GAP_MS);
}

/* 예약의 차례와 막힘을 판단한다. ready = 고장이 없고 전원, 취소 버튼이나 안전 정지도 없음 */
static queue_plan_t plan_queue(const ctrl_in_t *in, int32_t code, int ready)
{
    const order_slot_t *head = &s.queue[0];
    queue_plan_t q = {0, 0, 0, 0, 0, 0, 0};
    int turn;
    int blocked;

    if (head->kind == ORD_NONE) {
        return q;
    }
    turn = s.state == ST_READY && s.fault == FC_NONE && code == FC_NONE &&
           s.queue_ms + TICK_MS >= QUEUE_GAP_MS;
    q.on = 1;
    q.is_short = head->kind == ORD_AMERICANO && americano_short(in, head->two_cup);
    blocked = water_low(in) || tray_bad(in) || grounds_bad(in) || q.is_short;
    q.stuck = code == FC_NONE && blocked && (turn || s.queue_wait_ms > 0);
    q.expire = q.stuck && s.queue_wait_ms >= QUEUE_WAIT_MS;
    q.drop = turn && head->kind == ORD_LATTE &&
             (!in->milk_present || milk_unwashed(MILK_DIRTY_MS));
    /* 물만 모자라 기다렸으면 채운 주기에 바로 시작한다 (요청 10의 신고 1). 물받이나 찌꺼기통
       때문이었으면 그것이 풀린 때부터 5초를 다시 센다. 건너뛴 헹굼이 먼저다 */
    q.go = turn && ready && !q.drop && !blocked && !s.rinse_owed &&
           (s.queue_wait_ms == 0 || bin_ok_time(in) >= QUEUE_GAP_MS);
    q.lock = code == FC_NONE && !q.stuck;
    return q;
}

/* 예약을 지우고, 당기고, 새로 받는다 (QUE-002, 003). fresh = 이번 주기에 누른 만들 수 있는
   커피. 음료를 시작한 버튼도 들지만 그때는 예약하는 조건에 맞지 않는다 */
static void update_queue(const ctrl_in_t *in, const queue_plan_t *q, order_t fresh, int clear)
{
    static const order_slot_t empty = {ORD_NONE, 0, 0};
    /* 라떼가 끝나 식히기 시작하는 주기는 이미 식히는 중으로 본다 */
    const int latte_cooling = s.latte && cup_done(in) && in->boiler_temp_dc > TEMP_BREW_MAX_DC;
    const int add = fresh != ORD_NONE && s.queue[1].kind == ORD_NONE &&
                    ((s.phase != PH_IDLE && !s.off_pending && !latte_cooling) ||
                     (q->on && s.state == ST_READY));

    if (clear) {
        s.queue[0] = empty;
        s.queue[1] = empty;
        return;
    }
    if (q->go || q->drop) {
        s.queue[0] = s.queue[1];
        s.queue[1] = empty;
    }
    if (add) {
        order_slot_t *slot = &s.queue[s.queue[0].kind == ORD_NONE ? 0 : 1];

        slot->kind = fresh;
        slot->two_cup = in->two_cup_sw != 0;
        slot->strength = (in->strength >= 1 && in->strength <= 3) ? in->strength : 2;
    }
}

/* 5초와 3분을 잰다 (QUE-005, 006). 예약을 고친 뒤, 다른 직전 값을 바꾸기 전에 부른다 */
static void time_queue(const ctrl_in_t *in, const queue_plan_t *q, phase_t phase)
{
    const int waiting = s.queue[0].kind != ORD_NONE;
    const int in_use = (s.service != SV_NONE && s.service != SV_COOL) || s.milk == MK_WASH;

    s.queue_ms = (waiting && phase == PH_IDLE && s.phase == PH_IDLE && s.fault == FC_NONE &&
                  !in_use)
                     ? add_tick(s.queue_ms, QUEUE_GAP_MS) : 0;
    s.bin_ok_ms = bin_ok_time(in);
    /* 막혔던 것이 풀린 주기. 통 문제가 풀린 지 5초가 안 됐으면 그때부터 센다 */
    if (s.queue_wait_ms > 0 && !q->stuck && s.queue_ms > s.bin_ok_ms) {
        s.queue_ms = s.bin_ok_ms > 0 ? s.bin_ok_ms : 0;
    }
    s.queue_wait_ms = (waiting && q->stuck) ? add_tick(s.queue_wait_ms, QUEUE_WAIT_MS) : 0;
}

void ctrl_init(void)
{
    int i;


    s.state = ST_OFF;
    s.heater_off_ms = HEATER_OFF_MS;  /* 켜자마자 유닛을 돌릴 수 있다 (IF-002) */
    s.heat_want = 0;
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
    s.valve_hot = 0;
    s.pump = 0;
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
    s.fault = FC_NONE;
    s.return_wait = 0;
    s.rinse_owed = 0;
    s.unit_goal = GOAL_NONE;
    s.unit_back = 0;
    s.unit_tries = 0;
    s.unit_paused = 0;
    s.unit_hold = 0;
    s.latte = 0;
    s.milk = MK_NONE;
    s.milk_ms = 0;
    s.milk_count = 0;
    s.milk_halt_ms = 0;
    s.valve_milk = 0;
    s.milk_line = ML_CLEAN;
    s.milk_dirty_ms = 0;
    s.wash_wait = 0;
    s.idle_cool = 0;
    s.descale = DS_NONE;
    s.descale_ms = 0;
    s.descale_dml = 0;
    s.descale_count = 0;
    s.descale_swap = 0;
    s.descale_rinse = 0;
    s.descale_hold_ms = 0;
    s.descale_total_dml = 0;
    for (i = 0; i < 2; i++) {
        s.queue[i].kind = ORD_NONE;
        s.queue[i].two_cup = 0;
        s.queue[i].strength = 0;
    }
    s.queue_ms = 0;
    s.queue_wait_ms = 0;
    s.bin_ok_ms = QUEUE_GAP_MS;
    s.cup_strength = 0;
    /* 처음부터 눌려 있던 버튼은 누른 것으로 치지 않는다 (IF-002) */
    s.power_seen = 1;
    s.espresso_seen = 1;
    s.americano_seen = 1;
    s.hot_water_seen = 1;
    s.steam_seen = 1;
    s.ack_seen = 1;
    s.latte_seen = 1;
    s.milk_clean_seen = 1;
    s.descale_seen = 1;
    s.cancel_seen = 1;
}

void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    const int power = in->btn_power && !s.power_seen;
    const int ack = in->btn_ack && !s.ack_seen;
    const int americano = in->btn_americano && !s.americano_seen;

    /* 이번 주기의 값을 모두 직전 값으로 정한 뒤 한꺼번에 바꾼다. */
    const int safety = safety_stop(in);
    const int clear = fault_clear(in, ack);
    const int32_t code = next_fault(in, s.state != ST_OFF || (power && !safety), clear);
    const int hard = is_hard(code);
    const int coffee_ok = !water_low(in) && !tray_bad(in) && !grounds_bad(in) &&
                          code == FC_NONE;
    const int cancel = in->btn_cancel && !s.cancel_seen;
    /* 이번 주기에 새로 누른, 지금 만들 수 있는 커피. 막힌 버튼은 누르지 않은 것으로 본다
       (SUP-007, 011, MILK-002) */
    const order_t fresh =
        !coffee_ok ? ORD_NONE :
        in->btn_espresso && !s.espresso_seen ? ORD_ESPRESSO :
        americano && !americano_short(in, in->two_cup_sw) ? ORD_AMERICANO :
        in->btn_latte && !s.latte_seen && in->milk_present &&
            !milk_unwashed(MILK_DIRTY_MS) ? ORD_LATTE : ORD_NONE;
    const queue_plan_t queue = plan_queue(in, code, !power && !cancel && !safety);
    /* 예약이 있으면 누른 커피는 바로 시작하지 않고 줄을 선다 */
    const order_t order = queue.go ? s.queue[0].kind : queue.on ? ORD_NONE : fresh;
    const int hot_water = in->btn_hot_water && !s.hot_water_seen;
    const int steam = in->btn_steam && !s.steam_seen;
    const press_t press = {
        power,
        order == ORD_ESPRESSO,
        order == ORD_AMERICANO,
        order == ORD_LATTE,
        hot_water,
        steam,
        hot_water && !water_low(in) && !tray_bad(in) && !queue.lock,
        steam && !queue.lock,
        in->btn_milk_clean && !s.milk_clean_seen && !queue.lock
    };
    const int idle_off = auto_off(in, &press, hard);
    /* 고장이 있으면 헹구거나 식히지 않고 바로 끈다. 이미 끄는 중이었어도 같다 */
    const int fault_off = s.state != ST_OFF && (s.fault != FC_NONE || code != FC_NONE) &&
                          (power || idle_off || s.off_pending ||
                           s.rinse == RN_OFF_COOL || s.rinse == RN_OFF_WAIT ||
                           s.rinse == RN_OFF_RINSE);
    const fault_t fault = {
        code,
        hard,
        safety || fault_off,
        s.state == ST_HEATING && is_hard(s.fault) && !hard && !safety && !fault_off &&
            s.descale == DS_NONE && in->boiler_temp_dc > TEMP_BREW_MAX_DC,
        !in->unit_at_home && code != FC_JAM &&
            (s.return_wait || (s.phase != PH_IDLE && hard))
    };
    const int off = off_request(in, &press, idle_off);
    /* 유닛이 걸려 헹굴 수 없으면 건너뛰고 준비로 간다 (RIN-021) */
    const int skip = start_heated(in, &fault, off) && code == FC_JAM && !in->unit_at_home;
    const int owed = owed_rinse(in, &fault, off);
    const descale_plan_t descale = plan_descale(in, &press, &fault, off, owed);
    /* 세정액이 남은 동안에는 추출 쪽으로 물을 흘리지 않는다. 미룬 켤 때 헹굼은
       석회 제거가 끝난 주기에 예정한다 (DSC-021, 023) */
    const rinse_t rinse = fault.off ? RN_NONE :
                          !descale.pending ? next_rinse(in, &press, &fault, off, skip) :
                          !(descale.done && descale.rinse) ? RN_NONE :
                          in->boiler_temp_dc > TEMP_BREW_MAX_DC ? RN_START_COOL : RN_DUE;
    const int wash = wash_start(in, &press, &fault, off, owed) || wash_stay(in, &fault, off);
    const int other = wash || descale.run;
    /* 끄는 중에 더 헹굴 것이 없으면 꺼진다 */
    const int stop = fault.off || descale.idle_off ||
                     (rinse == RN_NONE &&
                      (off || s.rinse == RN_OFF_COOL || s.rinse == RN_OFF_WAIT ||
                       s.rinse == RN_OFF_RINSE));
    const int32_t service = (rinse == RN_OFF_COOL || rinse == RN_START_COOL) ? SV_COOL :
                            (stop || hard || rinse != RN_NONE) ? SV_NONE :
                            descale.done ? (in->boiler_temp_dc > TEMP_BREW_MAX_DC ? SV_COOL : SV_NONE) :
                            (descale.pending || descale.run) ? SV_NONE :
                            next_service(in, &press, &fault);
    const int32_t state = stop ? ST_OFF :
                          hard ? (s.state != ST_OFF || power ? ST_HEATING : ST_OFF) :
                          descale.run ? ST_BUSY :
                          rinse != RN_NONE ? rinse_state(rinse) :
                          /* 끝났을 때 93.0도가 안 되면 88.0도 이상이어도 다시 데운다 (DSC-014) */
                          (descale.done && in->boiler_temp_dc < TEMP_TARGET_DC) ? ST_HEATING :
                          next_state(in, &press, &fault, service, wash, skip);
    const phase_t phase = next_phase(in, state, service, rinse, other);
    const int32_t latte = next_latte(in, &press, phase);
    const milk_t milk = next_milk(in, phase, latte, wash);
    /* 물받이나 찌꺼기통이 빠지면 우유와 스팀도 멈췄다가 끼우면 잇는다 (MILK-009) */
    const int frothing = milk == MK_FROTH && !brew_hold(in);
    const int32_t valve_milk = frothing || milk == MK_WASH;
    const int32_t goal = next_goal(in, code, state, service, phase, rinse, other,
                                   latte_keep(in, phase, milk));
    /* 통이 빠진 채 고장을 해제했으면 끼울 때까지 유닛을 멈춰 둔다 (FLT-021) */
    const int unit_hold = brew_hold(in) && (clear || s.unit_hold);
    const int move_ready = goal != GOAL_NONE &&
                           !(phase != PH_IDLE && brew_hold(in)) && !unit_hold;
    /* 절전이면 히터가 1초 꺼진 뒤에 돌리기 시작한다. 이미 돌던 것은 계속 돌린다 (PSV-P2) */
    const int heater_recent = in->power_save_sw && s.heater_off_ms < HEATER_OFF_MS;
    const int paused = goal != GOAL_NONE &&
                       (!move_ready || (heater_recent && s.motor == MOTOR_STOP));
    const int32_t drink = next_drink(in, &press, phase);
    const pour_t pour = next_pour(in, phase, drink);
    const int32_t two_cup = phase == PH_IDLE ? 0 :
                            s.phase != PH_IDLE ? s.two_cup :
                            queue.go ? s.queue[0].two_cup : in->two_cup_sw != 0;
    const int32_t cup_strength = phase == PH_IDLE ? 0 :
                                 s.phase != PH_IDLE ? s.cup_strength :
                                 queue.go ? s.queue[0].strength : 0;
    const int32_t grind_ms = next_grind_ms(cup_strength ? cup_strength : in->strength,
                                           phase, two_cup);
    /* 유닛에 남은 원두가 있으면 그만큼 덜 간다 (BREW-015) */
    const int grind_ready = phase == PH_GRIND && !brew_hold(in) && s.bean_ms < grind_ms;
    const int32_t grinder = grind_ready && !(heater_recent && !s.grinder);
    /* 절전이면 그라인더나 유닛 모터가 돌거나 돌기를 기다리는 동안 히터를 끈다 (PSV-001) */
    const int heat_hold = in->power_save_sw &&
                          (grind_ready || move_ready || home_wait(in, state, code, unit_hold));
    const int32_t heat_want = hard ? 0 : next_heat_want(in->boiler_temp_dc, state, service, milk,
                                                          &descale);
    const int32_t heater = heat_want && !heat_hold;
    const int32_t brew = (phase == PH_BREW && !brew_hold(in)) || rinsing(rinse);
    const int still_rinsing = rinsing(rinse) && rinsing(s.rinse);
    /* 물통이나 물받이 문제로 멈춘 물은 문제가 없어지면 다시 흘린다 (SVC-024) */
    const int32_t flush = service == SV_COOL && !water_low(in) && !tray_bad(in);
    const int32_t valve_hot = service == SV_HOT_WATER || flush || wash ||
                              descale_pump(in, &descale) ||
                              (pour == POUR_ON && !brew_hold(in));
    const int32_t pump = brew || valve_hot;
    /* 라떼 뒤나 고장을 해제한 뒤의 식히기는 쓰지 않은 시간에 넣는다 (MILK-026) */
    const int32_t idle_cool = service == SV_COOL && rinse == RN_NONE &&
                              (s.latte || fault.release_hot || s.idle_cool);
    const int32_t idle = state == ST_HEATING || state == ST_READY || idle_cool;
    const int32_t was_idle = s.state == ST_HEATING || s.state == ST_READY || s.idle_cool;
    const milk_line_t milk_line = next_milk_line(latte, frothing);
    int32_t motor;

    update_queue(in, &queue, fresh,
                 cancel || power || idle_off || queue.expire || state == ST_OFF);
    time_queue(in, &queue, phase);

    /* 아메리카노에 쓸 물이 모자라면 5초를 채워 알린다 (SUP-012) */
    if (s.state == ST_READY && americano && americano_short(in, in->two_cup_sw) &&
        !press.espresso && !fault.off && !hard && !off) {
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
    motor = move_unit(in, goal, paused);
    s.pump_off_ms = brew ? 0 : add_tick(s.pump_off_ms, REST_MS);
    s.hot_water_dml = (service == SV_HOT_WATER && s.service == SV_HOT_WATER)
                          ? s.hot_water_dml + in->flow_dml : 0;
    /* 물이 조금이라도 흐르거나 펌프가 멈추면 처음부터 다시 잰다 */
    s.dry_ms = (pump && s.pump && in->flow_dml == 0)
                   ? add_tick(s.dry_ms, NO_FLOW_MS) : 0;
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
    /* 처음 예열하는 시간은 세지 않고, 동작이 끝난 주기부터 다시 잰다.
       켤 때 헹굼을 뒤늦게 하는 동안은 세지 않고 멈춰 둔다 (RIN-018) */
    if (idle && was_idle && s.ready_seen && !owed) {
        s.idle_ms = add_tick(s.idle_ms, IDLE_OFF_MS);
    } else if (!s.ready_seen || state == ST_OFF ||
               !(owed || rinse == RN_START_COOL || rinse == RN_START_RINSE ||
                 s.rinse == RN_START_COOL || s.rinse == RN_START_RINSE)) {
        s.idle_ms = 0;
    }
    s.ready_seen = state != ST_OFF && (s.ready_seen || state == ST_READY);
    s.milk_ms = (milk == s.milk && milk != MK_NONE && milk != MK_WAIT) ? milk_time() : 0;
    s.milk_count = milk == MK_GAP || (milk == MK_FROTH && s.milk_count);
    s.milk_halt_ms = (milk == MK_FROTH && s.milk == MK_FROTH && !valve_milk && !s.valve_milk)
                         ? add_tick(s.milk_halt_ms, MILK_HALT_LIMIT_MS) : 0;
    if ((milk_line == ML_DIRTY && s.milk_line == ML_DIRTY) ||
        (milk_line == ML_IN_USE && s.milk_line == ML_IN_USE && in->power_save_sw &&
         phase == PH_RETURN && milk == MK_NONE && brew_hold(in))) {
        s.milk_dirty_ms = add_tick(s.milk_dirty_ms, MILK_STALE_MS);
    } else if (milk_line == ML_CLEAN || s.milk_line != ML_IN_USE) {
        s.milk_dirty_ms = 0;  /* 우유가 새로 지나가기 시작했거나 씻었음 (MILK-021) */
    }
    /* 다시 데우거나 끄거나 고장이 나면 잊는다 (MILK-019) */
    s.wash_wait = service == SV_COOL && s.service == SV_COOL &&
                  rinse == RN_NONE && s.rinse == RN_NONE && (s.wash_wait || press.wash);
    s.milk_line = milk_line;
    s.valve_milk = valve_milk;
    s.milk = milk;
    s.latte = latte;
    s.idle_cool = idle_cool;
    s.rinse_owed = state != ST_OFF &&
                   (skip || (s.state != ST_OFF && s.rinse_owed && !owed));
    record_descale(in, &descale, state);
    s.return_wait = state != ST_OFF && fault.return_wait;
    s.fault = code;
    s.unit_hold = unit_hold;
    s.power_seen = in->btn_power != 0;
    s.espresso_seen = in->btn_espresso != 0;
    s.americano_seen = in->btn_americano != 0;
    s.hot_water_seen = in->btn_hot_water != 0;
    s.steam_seen = in->btn_steam != 0;
    s.ack_seen = in->btn_ack != 0;
    s.cancel_seen = in->btn_cancel != 0;
    s.latte_seen = in->btn_latte != 0;
    s.milk_clean_seen = in->btn_milk_clean != 0;
    s.service = service;
    s.valve_hot = valve_hot;
    s.pump = pump;
    s.state = state;
    s.bean_ms = next_bean_ms(in, phase, grinder);
    s.grind_ms = grind_ms;
    s.two_cup = two_cup;
    s.cup_strength = cup_strength;
    s.drink = drink;
    s.pour = pour;
    s.phase = phase;
    s.rinse = rinse;
    s.grinder = grinder;
    s.valve_brew = brew;
    s.heater_off_ms = heater ? 0 : add_tick(s.heater_off_ms, HEATER_OFF_MS);
    s.heat_want = heat_want;
    s.motor = motor;

    out->machine_state = state;
    out->heater_on = heater;
    out->grinder_on = grinder;
    out->unit_motor = motor;
    out->pump_on = pump;
    out->valve_brew = brew;
    out->valve_hot_water = valve_hot;
    out->valve_steam = service == SV_STEAM_ON || frothing;
    out->service_state = service;
    out->need_water = state != ST_OFF && (water_low(in) || s.notice_ms > 0 ||
                                           /* 예약한 아메리카노가 물을 기다림 (SUP-001) */
                                           (queue.stuck && queue.is_short &&
                                            s.queue[0].kind != ORD_NONE));
    out->need_tray = state != ST_OFF && tray_bad(in);
    out->need_grounds = state != ST_OFF && s.grounds_count >= GROUNDS_CUPS;
    out->drink_type = drink;
    out->rinse_active = rinsing(rinse);
    out->fault_code = code;
    out->valve_milk = valve_milk;
    out->milk_state = milk == MK_HEAT ? 1 : (milk == MK_FROTH || milk == MK_GAP) ? 2 :
                      milk == MK_WASH ? 3 : 0;
    out->need_milk_clean = state != ST_OFF && !latte && milk_line == ML_DIRTY &&
                           s.milk_dirty_ms >= MILK_DIRTY_MS;
    out->latte_active = latte;
    out->need_descale = state != ST_OFF && s.descale_total_dml >= DESCALE_DUE_DML;
    out->descale_state = state != ST_OFF ? (int32_t)descale.next : DS_NONE;
    out->queue_count = (s.queue[0].kind != ORD_NONE) + (s.queue[1].kind != ORD_NONE);
    out->load_w = (heater ? LOAD_HEATER_W : 0) + (grinder ? LOAD_GRINDER_W : 0) +
                  (motor != MOTOR_STOP ? LOAD_UNIT_MOTOR_W : 0) + (pump ? LOAD_PUMP_W : 0);
}

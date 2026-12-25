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
#define RINSE_VOLUME_DML     300
#define TEMP_RINSE_SKIP_DC   600   /* 켤 때 이 온도 이상이면 켜기 헹굼 생략 */
#define SHUTDOWN_WAIT_TICKS  (60 * TICKS_PER_SEC) /* 끌 때 물통·물받이를 기다리는 한도 */
#define AUTO_OFF_TICKS       (30 * 60 * TICKS_PER_SEC)
#define TEMP_SENSOR_MIN_DC   0     /* 이하이면 온도 센서 고장 */
#define TEMP_SENSOR_MAX_DC   1600  /* 초과이면 온도 센서 고장 */
#define TEMP_OVERHEAT_DC     1450  /* 초과이면 과열 */
#define TEMP_OVERHEAT_CLEAR_DC 1300 /* 과열은 이 온도 이하로 식어야 해제 */
#define NO_FLOW_LIMIT_TICKS  (3 * TICKS_PER_SEC)
#define UNIT_TRY_TICKS       (8 * TICKS_PER_SEC) /* 유닛을 한 번에 돌리는 한도 */
#define UNIT_BACK_TICKS      (1 * TICKS_PER_SEC) /* 못 갔을 때 반대쪽으로 빼는 시간 */
#define UNIT_BACK_MAX        2     /* 이만큼 되빼도 못 가면 걸림 */
#define MILK_FOAM_TICKS      (20 * TICKS_PER_SEC) /* 한 잔의 우유 거품 */
#define MILK_REST_TICKS      (3 * TICKS_PER_SEC)  /* 2잔에서 두 거품 사이 */
#define MILK_WASH_TICKS      (15 * TICKS_PER_SEC)
#define MILK_DIRTY_TICKS     (10 * 60 * TICKS_PER_SEC) /* 라떼 뒤 이만큼 안 씻으면 세척 필요 */
#define SAVE_WAIT_TICKS      (1 * TICKS_PER_SEC) /* 절전: 히터를 끄고 모터를 돌리기까지 */
#define DESCALE_DUE_DML      500000 /* 펌프로 이만큼(50L) 내보내면 석회 제거 표시 */
#define DESCALE_HOLD_TICKS   (3 * TICKS_PER_SEC) /* 석회 제거 버튼을 누르고 있을 시간 */
#define DESCALE_DOSE_DML     1000  /* 세정액을 한 번에 내보내는 양 */
#define DESCALE_SOAK_TICKS   (5 * 60 * TICKS_PER_SEC)
#define DESCALE_ROUNDS       4     /* 내보내고 담가 두는 횟수 */
#define DESCALE_RINSE_DML    3000
#define DESCALE_WAIT_TICKS   (30 * 60 * TICKS_PER_SEC) /* 새 물이나 물통·물받이를 기다리는 한도 */
#define TEMP_DESCALE_OFF_DC  600   /* 석회 제거 중 이상이면 히터 끔 */
#define TEMP_DESCALE_ON_DC   580   /* 석회 제거 중 미만이면 히터 켬 */
#define QUEUE_MAX            2     /* 커피 예약 한도 */
#define QUEUE_GAP_TICKS      (5 * TICKS_PER_SEC) /* 앞의 음료가 끝나고 예약을 시작하기까지 */
#define QUEUE_BLOCK_TICKS    (180 * TICKS_PER_SEC) /* 막힌 예약을 기다리는 한도 */
#define HEATER_W             1300
#define GRINDER_W            250
#define UNIT_MOTOR_W         200
#define PUMP_W               60
/* 아래 한도는 실측 근거가 없다. 실제 기기에서 확인할 것. */
#define HEATER_LIMIT_TICKS   (300 * TICKS_PER_SEC)

/* ST_FAULT(1~3번 고장으로 모두 멈춤)는 machine_state에 1로 내고, 나머지는 그대로 낸다. */
enum { ST_OFF = 0, ST_PREHEAT = 1, ST_READY = 2, ST_BUSY = 3, ST_FAULT = 4 };

/* service_state 출력값과 같다. SV_COOL은 ST_PREHEAT, 나머지는 ST_BUSY에서 쓴다.
 * SV_MILK_WASH와 SV_DESCALE은 안에서만 쓰고 service_state에는 0을 낸다. 대신
 * milk_state에 3, descale_state에 진행 단계를 낸다. */
enum { SV_NONE = 0, SV_HOT_WATER = 1, SV_STEAM_HEAT = 2, SV_STEAM_READY = 3,
       SV_STEAM_FLOW = 4, SV_COOL = 5, SV_MILK_WASH = 6,
       SV_DESCALE = 7 };

enum { MOTOR_STOP = 0, MOTOR_PRESS = 1, MOTOR_HOME = 2 };

/* drink_type 출력값과 같다. 라떼만 drink_type에 0, latte_active에 1을 낸다. */
enum { DRINK_NONE = 0, DRINK_ESPRESSO = 1, DRINK_AMERICANO = 2, DRINK_LATTE = 3 };

/* milk_state 출력값 */
enum { MILK_NONE = 0, MILK_HEATING = 1, MILK_FOAMING = 2, MILK_WASHING = 3 };

/* fault_code 출력값과 같다. */
enum { FAULT_NONE = 0, FAULT_SENSOR = 1, FAULT_OVERHEAT = 2, FAULT_WATER = 3,
       FAULT_JAM = 4 };

/* 헹굼의 진행. 켤 때와 끌 때 모두 ST_BUSY에서 쓴다. */
enum { RINSE_NONE = 0, RINSE_WAIT_HOME, RINSE_FLOW };

/* 석회 제거의 단계. descale_state 출력값과 같다. */
enum { DESCALE_NONE = 0, DESCALE_DOSE = 1, DESCALE_SOAK = 2, DESCALE_FRESH = 3,
       DESCALE_RINSE = 4 };

#define IDLE_NOT_COUNTING    (-1)
#define STRENGTH_DIAL        0     /* 농도를 분쇄가 시작될 때 다이얼에서 읽음 */
#define MILK_CLEAN           (-1)

/* 한 음료의 단계. ST_BUSY에서 쓴다. */
typedef enum {
    STEP_NONE,
    STEP_WAIT_HOME,         /* 분쇄 전에 유닛이 원위치에 오기를 기다림. 절전이면
                             * 그라인더를 돌릴 수 있을 때까지의 대기도 포함한다. */
    STEP_GRIND, STEP_PRESS, STEP_BREW, STEP_RELEASE,
    STEP_HOME,              /* 아메리카노는 이 단계에서 온수도 함께 낸다. */
    STEP_MILK_HEAT, STEP_MILK_FOAM  /* 라떼의 우유 단계. 유닛과 펌프는 쓰지 않는다.
                                     * milk_first이면 STEP_HOME보다 먼저 한다. */
} brew_step_t;

/* 커피 예약 한 건. 잔 수와 농도는 버튼을 누른 주기의 값이다. */
typedef struct {
    int32_t drink;
    int32_t servings;
    int32_t strength;       /* 1~3 */
} order_t;

typedef struct {
    int32_t state;
    brew_step_t step;
    int32_t step_ticks;     /* 이 단계로 지낸 주기 수. 분쇄는 그라인더를 실제로
                             * 돌린 주기만 센다. */
    int32_t cancelled;      /* 취소된 음료: 물을 내리지 않고 유닛만 비움 */
    int32_t drink;          /* 만드는 음료 */
    /* 아래 다섯은 음료를 시작할 때 정한다. */
    int32_t servings;       /* 1잔 또는 2잔 */
    int32_t strength;       /* 예약된 커피의 농도. 바로 시작했으면 STRENGTH_DIAL */
    int32_t grind_ticks;    /* 분쇄할 시간. 그라인더를 처음 돌릴 때 정하며 그 전에는 0 */
    int32_t purging;        /* 분쇄 전에 남은 가루를 비우는 중 */
    int32_t unit_done;      /* STEP_HOME에서 유닛이 원위치에 와 찌꺼기를 버렸음 */
    int32_t milk_first;     /* 절전 라떼: 유닛을 압착 위치에 둔 채 우유 단계를 먼저 함.
                             * 우유 단계에 들어갈 때 정하고 음료가 끝나면 지운다. */
    /* 고장으로 중단된 커피가 유닛에 남긴 것. 꺼도 유지한다. */
    int32_t residue;        /* 압착 전의 가루. 다음 커피에서 먼저 비운다. */
    int32_t debris;         /* 원위치로 돌리면 떨어질 찌꺼기 */
    int32_t debris_wait_ticks; /* 압력이 빠지도록 유닛을 세워 둘 남은 주기 수 */
    /* 고장. 확인 버튼으로 해제할 때까지, 꺼도 유지한다. */
    int32_t fault;          /* 1~3번 고장 번호, 없으면 FAULT_NONE */
    int32_t jam;            /* 4번 유닛 걸림 */
    int32_t fault_unheated; /* 예열이 끝나기 전에 난 고장: 해제할 때 목표 온도로 준비를 정함 */
    int32_t rinse_undecided; /* 켤 때 센서 고장이라 켜기 헹굼을 할지 못 정함 */
    int32_t service;
    int32_t service_ticks;  /* 이 service의 출력을 낸 주기 수 */
    int32_t rinse;
    int32_t rinse_due;      /* 켜기 헹굼이 남아 있음 */
    int32_t brewed;         /* 켠 뒤로 추출을 시작한 적이 있음 */
    int32_t closing;        /* 끄기 처리 중: 식히기, 물통·물받이 기다리기, 헹굼 */
    int32_t closing_wait_ticks; /* 끄기 처리에서 막혀서 기다린 주기 수 */
    int32_t idle_ticks;     /* 아무도 쓰지 않은 주기 수. 세지 않을 때는 IDLE_NOT_COUNTING */
    int32_t used;           /* 처음 준비가 되었거나 동작을 했음. 켜기 헹굼이 막혀
                             * 기다리면 지워, 준비가 될 때 새로 세게 한다. */
    int32_t volume_dml;     /* 이번 추출, 아메리카노 온수, 온수 또는 헹굼의 유량 합계 */
    int32_t no_flow_ticks;  /* 펌프가 도는데 유량 0이 이어진 주기 수 */
    int32_t heated;         /* 이번 예열에서 목표 온도에 닿은 적이 있음 */
    int32_t off_pending;    /* 잔을 다 만들면 끔 */
    int32_t heater;         /* 직전 히터 판단. 절전 때문에 끈 것은 반영하지 않는다. */
    int32_t heater_off_ticks; /* 히터 출력이 이어서 0인 주기 수. SAVE_WAIT_TICKS까지만 셈 */
    int32_t grinder;        /* 직전 그라인더 출력 */
    int32_t unit_motor;     /* 직전 유닛 모터 출력 */
    int32_t heater_ticks;   /* 현재 예열/준비/스팀 데우기에서 히터가 이어서 켜진 주기 수 */
    int32_t move_target;    /* 유닛을 보내는 방향. 보내는 중이 아니면 MOTOR_STOP */
    int32_t move_ticks;     /* 이번 시도 또는 이번 되빼기의 주기 수 */
    int32_t move_backs;     /* 되빼기를 시작한 횟수 */
    int32_t move_backing;   /* 되빼는 중 */
    int32_t move_back_end;  /* 되빼다가 반대쪽 끝에 닿아 나머지를 기다림 */
    int32_t pump;           /* 직전 펌프 출력 */
    int32_t cups;           /* 찌꺼기통에 쌓인 잔 수 */
    int32_t grounds_out_ticks; /* 찌꺼기통이 이어서 빠져 있는 주기 수 */
    int32_t water_notice_ticks; /* 아메리카노 물 모자람 표시가 남은 주기 수 */
    int32_t milk_ticks;     /* 우유를 낸 마지막 라떼가 끝난 뒤의 주기 수. 씻었으면
                             * MILK_CLEAN. 꺼도 유지한다. */
    int32_t milk_used;      /* 만들고 있는 라떼가 우유를 냈음 */
    int32_t wash_booked;    /* 다 식으면 우유 라인을 씻음 */
    int32_t pumped_dml;     /* 펌프로 내보낸 누적량. DESCALE_DUE_DML까지만 센다. */
    int32_t warmed;         /* 켠 뒤로 목표 온도에 닿은 적이 있음 */
    int32_t descale_hold_ticks; /* 준비 상태에서 석회 제거 버튼을 누르고 있는 주기 수 */
    /* 세정액 잠금과 진행 기억. descale이 DESCALE_NONE이 아니면 기기 안에 세정액이
     * 남았을 수 있다. 꺼도, 고장이 나도 유지하고 새 물로 다 헹궈야만 지운다.
     * 이 동안 켜져 있으면 항상 SV_DESCALE이거나 ST_FAULT이다. */
    int32_t descale;        /* 지금 단계 */
    int32_t descale_round;  /* 몇 번째 내보내기·담가 두기인지, 1부터 */
    int32_t descale_dml;    /* 이번 내보내기나 헹굼의 유량 합계 */
    int32_t descale_soak_ticks; /* 이번에 담가 둔 주기 수 */
    int32_t descale_tank_out; /* DESCALE_FRESH에서 물통을 뺐음. 꺼짐이나 고장이면 지운다. */
    int32_t descale_wait_ticks; /* 사람을 기다린 주기 수. 안 기다리면 IDLE_NOT_COUNTING */
    /* 커피 예약. 고장이 나도 유지하고 꺼지면 지운다. */
    order_t queue[QUEUE_MAX]; /* 먼저 만들 것부터 */
    int32_t queue_count;
    int32_t queue_gap_ticks; /* 앞의 동작이 끝나거나 고장이 풀린 뒤의 주기 수.
                              * QUEUE_GAP_TICKS까지만 센다. */
    int32_t queue_block_ticks; /* 첫 예약이 막혀서 기다린 주기 수. 막히지 않았으면
                                * IDLE_NOT_COUNTING */
    int32_t prev_power;
    int32_t prev_espresso;
    int32_t prev_americano;
    int32_t prev_hot_water;
    int32_t prev_steam;
    int32_t prev_ack;
    int32_t prev_latte;
    int32_t prev_milk_clean;
    int32_t prev_descale;
    int32_t prev_cancel;
} ctrl_t;

/* 이번 주기에 새로 눌린 버튼 */
typedef struct {
    int power, espresso, americano, latte, hot_water, steam, milk_clean, ack, cancel;
    int descale;            /* 석회 제거 버튼을 누른 지 이번 주기에 3초가 되었음 */
} press_t;

static ctrl_t s;

static void enter_step(brew_step_t step)
{
    s.step = step;
    s.step_ticks = 0;
}

static void clear_queue(void)
{
    s.queue_count = 0;
    s.queue_block_ticks = IDLE_NOT_COUNTING;
}

/* 예약이 남아 있어 커피 말고 다른 동작을 새로 시작하는 버튼을 무시해야 함.
 * 걸림이 있으면 예약이 언제 시작될지 모르므로 다른 동작은 받는다. */
static int queue_holds_buttons(void)
{
    return s.queue_count > 0 && !s.jam;
}

static void enter_state(int32_t state)
{
    s.state = state;
    s.heated = 0;
    s.off_pending = 0;
    s.cancelled = 0;
    s.drink = DRINK_NONE;
    s.milk_first = 0;
    s.service = SV_NONE;
    s.rinse = RINSE_NONE;
    enter_step(STEP_NONE);
    if (state == ST_OFF || state == ST_FAULT) {
        s.wash_booked = 0;
        s.descale_tank_out = 0;
    }
    if (state == ST_OFF) {
        clear_queue();
        s.warmed = 0;
        s.rinse_due = 0;
        s.brewed = 0;
        s.closing = 0;
        s.used = 0;
    }
}

static void enter_service(int32_t service)
{
    enter_state(service == SV_COOL ? ST_PREHEAT : ST_BUSY);
    s.service = service;
    s.service_ticks = 0;
    s.volume_dml = 0;
}

static int in_steam(void)
{
    return s.service >= SV_STEAM_HEAT && s.service <= SV_STEAM_FLOW;
}

/* 라떼의 우유 단계 */
static int in_milk_step(void)
{
    return s.step == STEP_MILK_HEAT || s.step == STEP_MILK_FOAM;
}

static int32_t milk_state(void)
{
    if (s.service == SV_MILK_WASH)
        return MILK_WASHING;
    if (s.step == STEP_MILK_HEAT)
        return MILK_HEATING;
    return s.step == STEP_MILK_FOAM ? MILK_FOAMING : MILK_NONE;
}

/* 우유 거품을 내고 있음. 2잔의 두 거품 사이에 쉬는 동안은 0이다. */
static int foam_flowing(void)
{
    return s.step == STEP_MILK_FOAM &&
           (s.step_ticks < MILK_FOAM_TICKS ||
            s.step_ticks >= MILK_FOAM_TICKS + MILK_REST_TICKS);
}

static int water_low(const ctrl_in_t *in)
{
    return !in->tank_present || in->tank_level_ml < TANK_LOW_ML;
}

static int tray_bad(const ctrl_in_t *in)
{
    return !in->tray_present || in->tray_full;
}

/* 커피나 온수를 시작하거나 식히는 물을 흘릴 수 없음 */
static int water_blocked(const ctrl_in_t *in)
{
    return water_low(in) || tray_bad(in);
}

static int32_t descale_target(void)
{
    return s.descale == DESCALE_RINSE ? DESCALE_RINSE_DML : DESCALE_DOSE_DML;
}

/* 석회 제거에서 물을 내보내는 단계임. 잠시 멈췄어도 1이다. */
static int descale_pouring(void)
{
    return s.service == SV_DESCALE &&
           (s.descale == DESCALE_DOSE || s.descale == DESCALE_RINSE);
}

/* 석회 제거의 물을 멈추고 기다려야 함. 물받이 만수는 세정액을 내보낼 때만
 * 보고, 새 물로 헹굴 때는 끝까지 한다. */
static int descale_held(const ctrl_in_t *in)
{
    return water_low(in) || !in->tray_present ||
           (s.descale == DESCALE_DOSE && in->tray_full);
}

/* 커피를 시작할 수 없음. 종류와 관계없는 조건 가운데 유닛 걸림은 빼고 본다. */
static int coffee_blocked(const ctrl_in_t *in)
{
    return water_blocked(in) || !in->grounds_present || s.cups >= GROUNDS_FULL_CUPS;
}

static int latte_blocked(const ctrl_in_t *in)
{
    return !in->milk_present || s.milk_ticks >= MILK_DIRTY_TICKS;
}

/* 물통의 물이 아메리카노를 만들기에 모자람 */
static int americano_short(const ctrl_in_t *in, int32_t servings)
{
    return !in->tank_present || in->tank_level_ml < AMERICANO_TANK_ML * servings;
}

/* 떨어질 찌꺼기가 있는데 받을 통이 빠져 있음 */
static int debris_held(const ctrl_in_t *in)
{
    return s.debris && (!in->tray_present || !in->grounds_present);
}

/* 헹굼을 시작할 수 없음. 유닛을 원위치로 돌릴 수 없을 때도 포함한다. */
static int rinse_blocked(const ctrl_in_t *in)
{
    return water_blocked(in) || debris_held(in);
}

/* 커피를 만들거나 유닛을 비우는 중에 받을 통이 빠져 있어 멈춰야 함 */
static int cup_held(const ctrl_in_t *in)
{
    return s.step != STEP_NONE && !in_milk_step() &&
           (!in->tray_present || !in->grounds_present);
}

/* 멈춰 있던 모터를 이번 주기에 돌리기 시작해도 됨 */
static int motor_may_start(const ctrl_in_t *in)
{
    return !in->power_save_sw || s.heater_off_ticks >= SAVE_WAIT_TICKS;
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

static int unit_arrived(const ctrl_in_t *in, int32_t target)
{
    return target == MOTOR_PRESS ? in->unit_at_press : in->unit_at_home;
}

static int unit_jammed(const ctrl_in_t *in)
{
    return s.move_target != MOTOR_STOP && !s.move_backing &&
           s.move_backs >= UNIT_BACK_MAX && s.move_ticks >= UNIT_TRY_TICKS &&
           !unit_arrived(in, s.move_target);
}

/* 직전 주기에 펌프를 돌렸으면 직전 100ms의 유량을 더한다. */
static void measure_flow(const ctrl_in_t *in)
{
    if (!s.pump)
        return;
    if (in->flow_dml > 0) {
        s.pumped_dml += in->flow_dml;
        if (s.pumped_dml > DESCALE_DUE_DML)
            s.pumped_dml = DESCALE_DUE_DML;
        if (s.service == SV_DESCALE)
            s.descale_dml += in->flow_dml;
        else if (s.service != SV_COOL)  /* 식히는 물은 양을 재지 않는다. */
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
    if (s.rinse == RINSE_FLOW)
        return RINSE_VOLUME_DML;
    if (s.step == STEP_BREW)
        return BREW_VOLUME_DML * s.servings;
    if (in_americano_water())
        return AMERICANO_WATER_DML * s.servings;
    return 0;
}

/* 물통이나 물받이 때문에 커피, 온수, 헹굼, 우유 세척을 취소해야 하는지 본다.
 * 목표량을 다 내보냈으면 취소가 아니라 평소대로 끝난 것이다. */
static int must_cancel(const ctrl_in_t *in)
{
    if (s.rinse == RINSE_WAIT_HOME)
        return !in->tank_present || !in->tray_present || debris_held(in);
    if (s.service == SV_MILK_WASH)
        return !in->tank_present || !in->tray_present;
    if (s.service == SV_HOT_WATER || s.rinse == RINSE_FLOW)
        return s.volume_dml < water_target() &&
               (!in->tank_present || !in->tray_present);
    if (s.state != ST_BUSY || s.service != SV_NONE || s.cancelled)
        return 0;
    if (s.step == STEP_BREW || in_americano_water())
        return s.volume_dml < water_target() && !in->tank_present;
    /* 앞으로 물을 쓸 단계가 남아 있을 때만 취소한다. */
    return !in->tank_present &&
           (s.purging || s.step == STEP_WAIT_HOME || s.step == STEP_GRIND ||
            s.step == STEP_PRESS ||
            (s.step == STEP_RELEASE && s.drink == DRINK_AMERICANO));
}

/* 급수 이상인지 본다. 목표량 도달과, 같은 주기에 물을 멈출 이유가 앞선다. */
static int water_failed(const ctrl_in_t *in)
{
    if (s.no_flow_ticks < NO_FLOW_LIMIT_TICKS)
        return 0;
    if (s.service == SV_COOL)
        return !water_blocked(in);
    if (s.service == SV_MILK_WASH)
        return !must_cancel(in);
    if (s.service == SV_DESCALE)
        return descale_pouring() && s.descale_dml < descale_target() &&
               !descale_held(in);
    return s.volume_dml < water_target() && !must_cancel(in);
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

/* 온도만으로 정해지는 고장 번호 */
static int32_t temp_fault(int32_t temp)
{
    if (temp <= TEMP_SENSOR_MIN_DC || temp > TEMP_SENSOR_MAX_DC)
        return FAULT_SENSOR;
    return temp > TEMP_OVERHEAT_DC ? FAULT_OVERHEAT : FAULT_NONE;
}

/* 만들던 커피가 고장으로 중단됐다. 잔 수를 세고 유닛에 남은 것을 기억한다. */
static void abandon_cup(const ctrl_in_t *in)
{
    count_cups();
    if (s.jam && s.step == STEP_PRESS && !in->unit_at_home && !in->unit_at_press) {
        /* 압착하러 가다 걸렸다. 해제하고 원위치로 돌아가면 가루가 떨어진다. */
        s.residue = 0;
        s.debris = 1;
        s.debris_wait_ticks = 0;
    } else if (s.step == STEP_GRIND || (s.step == STEP_PRESS && !in->unit_at_press)) {
        s.residue = 1;
    } else if (s.step == STEP_PRESS || s.step == STEP_BREW || s.step == STEP_RELEASE) {
        s.residue = 0;
        s.debris = 1;
        s.debris_wait_ticks = RELEASE_TICKS;
    } else if ((s.step == STEP_HOME || in_milk_step()) && !s.unit_done &&
               !in->unit_at_home) {
        s.debris = 1;
        s.debris_wait_ticks = 0;
    }
}

/* 빈 유닛이 원위치에 있으니 분쇄로 간다. 절전이라 그라인더를 아직 돌릴 수 없으면
 * 간 원두가 없는 STEP_WAIT_HOME에서 기다린다. */
static void begin_grind(const ctrl_in_t *in)
{
    int wait = in->power_save_sw && (!motor_may_start(in) || cup_held(in));

    enter_step(wait ? STEP_WAIT_HOME : STEP_GRIND);
}

/* 유닛을 쓰는 단계(STEP_HOME까지)를 진행한다. 이미 끝난 단계는 출력을 내지 않고
 * 넘어간다. STEP_HOME까지 끝나면 1을 돌려준다. 절전 라떼는 압력을 뺀 뒤
 * STEP_MILK_HEAT로 가고 0을 돌려준다. */
static int advance_unit_steps(const ctrl_in_t *in)
{
    if (s.step == STEP_WAIT_HOME && in->unit_at_home) {
        /* 남은 가루 위에 더 갈면 넘치므로 먼저 비운다. */
        s.purging = s.residue;
        if (s.purging)
            enter_step(STEP_PRESS);
        else
            begin_grind(in);
    }
    if (s.step == STEP_GRIND && s.grind_ticks > 0 && s.step_ticks >= s.grind_ticks)
        enter_step(STEP_PRESS);
    if (s.step == STEP_PRESS && in->unit_at_press) {
        s.residue = 0;
        enter_step(s.cancelled || s.purging ? STEP_RELEASE : STEP_BREW);
        if (s.step == STEP_BREW)
            s.brewed = 1;
        s.volume_dml = 0;
    }
    if (s.step == STEP_BREW && s.volume_dml >= water_target())
        enter_step(STEP_RELEASE);
    if (s.step == STEP_RELEASE && s.step_ticks >= RELEASE_TICKS) {
        s.milk_first = in->power_save_sw && s.drink == DRINK_LATTE &&
                       !s.cancelled && !s.purging;
        enter_step(s.milk_first ? STEP_MILK_HEAT : STEP_HOME);
        s.volume_dml = 0;       /* 아메리카노 온수는 새로 잰다. */
    }
    if (s.step != STEP_HOME)
        return 0;

    if (s.purging && !s.cancelled) {
        if (in->unit_at_home) { /* 다 비웠으니 이제 분쇄한다. */
            s.purging = 0;
            begin_grind(in);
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

/* 라떼의 우유 단계를 진행한다. 끝났거나 우유통이 없으면 1을 돌려준다. */
static int advance_milk_steps(const ctrl_in_t *in)
{
    int32_t foam_ticks = s.servings == 2 ?
        2 * MILK_FOAM_TICKS + MILK_REST_TICKS : MILK_FOAM_TICKS;

    if (!in->milk_present)
        return 1;
    if (s.step == STEP_MILK_HEAT && in->boiler_temp_dc >= TEMP_STEAM_DC)
        enter_step(STEP_MILK_FOAM);
    return s.step == STEP_MILK_FOAM && s.step_ticks >= foam_ticks;
}

/* 음료의 단계를 진행한다. 음료가 끝나면 1을 돌려준다. 우유 단계를 거쳤으면
 * 뒤처리가 다르므로 after_milk로 알 수 있게 step과 milk_first를 그대로 남긴다. */
static int advance_steps(const ctrl_in_t *in)
{
    if (!in_milk_step()) {
        if (advance_unit_steps(in)) {
            if (s.drink != DRINK_LATTE || s.cancelled || s.milk_first)
                return 1;
            enter_step(STEP_MILK_HEAT);
        } else if (!in_milk_step()) {
            return 0;
        }
    }
    if (!advance_milk_steps(in))
        return 0;
    if (!s.milk_first)
        return 1;
    enter_step(STEP_HOME);      /* 이제 찌꺼기를 버린다. */
    return advance_unit_steps(in);
}

/* 우유 단계이거나 그 단계를 거친 라떼임. 보일러가 뜨거울 수 있다. */
static int after_milk(void)
{
    return in_milk_step() || s.milk_first;
}

static int32_t servings_selected(const ctrl_in_t *in)
{
    return in->two_cup_sw ? 2 : 1;
}

/* 준비 상태에서 커피를 시작한다. strength는 1~3 또는 STRENGTH_DIAL */
static void start_drink(const ctrl_in_t *in, int32_t drink, int32_t servings,
                        int32_t strength)
{
    enter_state(ST_BUSY);
    s.drink = drink;
    s.servings = servings;
    s.strength = strength;
    s.grind_ticks = 0;
    s.purging = 0;
    s.unit_done = 0;
    enter_step(STEP_WAIT_HOME);
    (void)advance_steps(in);
}

/* 준비 상태에서 누른 커피 버튼으로 바로 시작한다. 같은 주기에 누른 다른 커피 버튼은
 * 예약하지 않고 버린다. */
static void start_pressed(const ctrl_in_t *in, press_t *press, int32_t drink)
{
    press->espresso = press->americano = press->latte = 0;
    start_drink(in, drink, servings_selected(in), STRENGTH_DIAL);
}

/* 다이얼이 가리키는 농도. 값이 잘못되면 보통(2)으로 본다. */
static int32_t strength_selected(const ctrl_in_t *in)
{
    return in->strength == 1 || in->strength == 3 ? in->strength : 2;
}

/* 지금 분쇄를 시작한다면 갈 시간 */
static int32_t choose_grind_ticks(const ctrl_in_t *in)
{
    int32_t strength = s.strength != STRENGTH_DIAL ? s.strength : strength_selected(in);

    if (s.servings == 2)
        return GRIND_TWO_CUP_TICKS;
    if (strength == 1)
        return GRIND_WEAK_TICKS;
    return strength == 3 ? GRIND_STRONG_TICKS : GRIND_NORMAL_TICKS;
}

static void drop_first_order(void)
{
    int32_t i;

    s.queue_count--;
    for (i = 0; i < s.queue_count; i++)
        s.queue[i] = s.queue[i + 1];
}

/* 첫 예약이 물이 모자란 아메리카노임 */
static int first_order_short(const ctrl_in_t *in)
{
    return s.queue_count > 0 && s.queue[0].drink == DRINK_AMERICANO &&
           americano_short(in, s.queue[0].servings);
}

/* 예약된 커피를 시작하거나, 막혔으면 기다린다. 시간은 ctrl_step에서 세므로 한 주기에
 * 여러 번 불러도 된다. 막힌 시간은 차례가 되어야 세기 시작하고, 그 뒤 온도가 내려가
 * 예열 중이 되어도 이어서 센다. */
static void serve_queue(const ctrl_in_t *in)
{
    int idle = (s.state == ST_READY || s.state == ST_PREHEAT) && s.service == SV_NONE;
    int turn = s.state == ST_READY && s.queue_gap_ticks >= QUEUE_GAP_TICKS;
    order_t order;

    if (!idle || s.jam) {
        s.queue_block_ticks = IDLE_NOT_COUNTING;
        return;
    }
    if (!turn && s.queue_block_ticks == IDLE_NOT_COUNTING)
        return;
    while (turn && s.queue_count > 0 && s.queue[0].drink == DRINK_LATTE &&
           latte_blocked(in))
        drop_first_order();
    if (s.queue_count == 0) {
        s.queue_block_ticks = IDLE_NOT_COUNTING;
    } else if (coffee_blocked(in) || first_order_short(in)) {
        if (s.queue_block_ticks == IDLE_NOT_COUNTING)
            s.queue_block_ticks = 0;
        else if (s.queue_block_ticks >= QUEUE_BLOCK_TICKS)
            clear_queue();
    } else {
        s.queue_block_ticks = IDLE_NOT_COUNTING;
        if (turn) {
            order = s.queue[0];
            drop_first_order();
            start_drink(in, order.drink, order.servings, order.strength);
        }
    }
}

static void add_order(const ctrl_in_t *in, int32_t drink)
{
    order_t *order;

    if (s.queue_count >= QUEUE_MAX)
        return;
    order = &s.queue[s.queue_count++];
    order->drink = drink;
    order->servings = servings_selected(in);
    order->strength = strength_selected(in);
}

/* 이번 주기에 누른 커피 버튼을 예약한다. 이번 주기의 상태가 정해진 뒤에 부른다.
 * was_making: 이번 주기가 시작될 때 커피를 만들고 있었음 */
static void book_orders(const ctrl_in_t *in, const press_t *press, int was_making)
{
    int making = was_making || s.drink != DRINK_NONE;
    int waiting = s.queue_count > 0 && s.service == SV_NONE &&
                  (s.state == ST_READY || s.state == ST_PREHEAT);

    if (s.state == ST_OFF || s.state == ST_FAULT || s.off_pending || s.closing ||
        (!making && !waiting))
        return;
    if (press->espresso)
        add_order(in, DRINK_ESPRESSO);
    if (press->americano)
        add_order(in, DRINK_AMERICANO);
    if (press->latte)
        add_order(in, DRINK_LATTE);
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

/* 유닛이 원위치에 왔으면 헹굼 물을 흘리기 시작한다. */
static void advance_rinse(const ctrl_in_t *in)
{
    if (s.rinse != RINSE_WAIT_HOME || !in->unit_at_home)
        return;
    s.rinse = RINSE_FLOW;
    s.volume_dml = 0;
}

static void start_rinse(const ctrl_in_t *in)
{
    enter_state(ST_BUSY);
    s.rinse = RINSE_WAIT_HOME;
    advance_rinse(in);
}

static int rinse_finished(void)
{
    return s.rinse == RINSE_FLOW && s.volume_dml >= water_target();
}

/* 예열이 끝났으니 준비로 간다. 켜기 헹굼이 남아 있으면 먼저 헹구고, 막혔으면
 * 예열 중으로 기다린다. 걸림이 있으면 헹굴 수 없으므로 헹굼을 미룬다. */
static void enter_ready(const ctrl_in_t *in)
{
    if (!s.rinse_due || s.jam) {
        enter_state(ST_READY);
    } else if (!rinse_blocked(in)) {
        start_rinse(in);
    } else {
        enter_state(ST_PREHEAT);
        s.heated = 1;
    }
}

/* 동작이 끝난 뒤 온도에 따라 준비나 예열로 간다. */
static void enter_idle(const ctrl_in_t *in)
{
    if (in->boiler_temp_dc >= TEMP_READY_MIN_DC)
        enter_ready(in);
    else
        enter_state(ST_PREHEAT);
}

/* 스팀, 우유 단계 또는 식히기를 끝낸다. 뜨거우면 식히고, 아니면 예약된 우유 세척을
 * 하거나 준비나 예열로 간다. 막혀서 못 하는 예약은 버린다. */
static void leave_steam(const ctrl_in_t *in)
{
    int wash = s.wash_booked && !water_blocked(in);

    if (in->boiler_temp_dc > TEMP_COOL_END_DC) {
        enter_service(SV_COOL);
        return;
    }
    s.wash_booked = 0;
    if (wash)
        enter_service(SV_MILK_WASH);
    else
        enter_idle(in);
}

/* 켜기 헹굼이 막혀서 예열 중으로 기다리고 있음 */
static int waiting_to_rinse(void)
{
    return s.state == ST_PREHEAT && s.service == SV_NONE && s.rinse_due && s.heated;
}

/* 1~3번 고장으로 모든 동작을 멈춘다. */
static void enter_fault(int32_t fault)
{
    int unheated = s.state == ST_OFF ||
        (s.state == ST_PREHEAT && s.service == SV_NONE && !s.heated) ||
        (s.service == SV_DESCALE && !s.warmed);

    s.fault = fault;
    enter_state(ST_FAULT);
    s.fault_unheated = unheated;
}

/* 고장을 판정한다. 그 때문에 이번 주기의 상태가 정해졌으면 1을 돌려준다. */
static int check_faults(const ctrl_in_t *in)
{
    int32_t fault;
    int jammed;

    if (s.state == ST_OFF || s.state == ST_FAULT)
        return 0;

    fault = temp_fault(in->boiler_temp_dc);
    if (s.heater_ticks >= HEATER_LIMIT_TICKS)
        fault = FAULT_SENSOR;
    if (fault == FAULT_NONE && water_failed(in))
        fault = FAULT_WATER;
    jammed = unit_jammed(in);
    if (jammed)
        s.jam = 1;
    if (fault == FAULT_NONE && !jammed)
        return 0;

    abandon_cup(in);
    if (s.closing || s.off_pending) {
        s.fault = fault;
        enter_state(ST_OFF);
    } else if (fault != FAULT_NONE) {
        enter_fault(fault);
    } else if ((s.step != STEP_NONE && !in_milk_step()) || s.rinse != RINSE_NONE ||
               waiting_to_rinse()) {
        if (after_milk())
            leave_steam(in);
        else
            enter_idle(in);
    } else {
        return 0;               /* 걸림은 유닛을 쓰지 않는 동작을 막지 않는다. */
    }
    return 1;
}

/* 새 물로 다 헹궜으면 세정액 잠금을 푼다. 같은 주기의 고장과 전원 버튼보다 앞선다.
 * 다음 상태는 고장이 아니면 update_descale이 정한다. */
static void finish_descale(void)
{
    if (s.service != SV_DESCALE || s.descale != DESCALE_RINSE ||
        s.descale_dml < DESCALE_RINSE_DML)
        return;
    s.descale = DESCALE_NONE;
    s.pumped_dml = 0;
}

static void begin_dose(int32_t round)
{
    s.descale = DESCALE_DOSE;
    s.descale_round = round;
    s.descale_dml = 0;
}

/* 석회 제거의 단계를 진행한다. 사람을 너무 오래 기다렸으면 헹구지 않고 끈다. */
static void advance_descale(const ctrl_in_t *in)
{
    if (s.descale_wait_ticks != IDLE_NOT_COUNTING &&
        ++s.descale_wait_ticks >= DESCALE_WAIT_TICKS) {
        enter_state(ST_OFF);
        return;
    }

    switch (s.descale) {
    case DESCALE_DOSE:
        if (s.descale_dml >= DESCALE_DOSE_DML) {
            s.descale = DESCALE_SOAK;
            s.descale_soak_ticks = 0;
        }
        break;

    case DESCALE_SOAK:
        if (s.descale_soak_ticks < DESCALE_SOAK_TICKS)
            break;
        if (s.descale_round < DESCALE_ROUNDS) {
            begin_dose(s.descale_round + 1);
        } else {
            s.descale = DESCALE_FRESH;
            s.descale_tank_out = 0;
        }
        break;

    case DESCALE_FRESH:
        if (s.descale_tank_out && !water_blocked(in)) {
            s.descale = DESCALE_RINSE;
            s.descale_dml = 0;
        }
        break;

    default: /* DESCALE_RINSE. finish_descale이 끝낸다. */
        break;
    }
    if (s.descale == DESCALE_FRESH && !in->tank_present)
        s.descale_tank_out = 1;

    if (s.descale != DESCALE_FRESH && !(descale_pouring() && descale_held(in)))
        s.descale_wait_ticks = IDLE_NOT_COUNTING;
    else if (s.descale_wait_ticks == IDLE_NOT_COUNTING)
        s.descale_wait_ticks = 0;
}

/* 기억한 단계부터 석회 제거를 한다. 새로 시작할 때는 begin_dose를 먼저 부른다. */
static void run_descale(const ctrl_in_t *in)
{
    enter_service(SV_DESCALE);
    s.descale_wait_ticks = IDLE_NOT_COUNTING;
    advance_descale(in);
}

/* 확인 버튼. 1~3번을 해제해 이번 주기의 상태가 정해졌으면 1을 돌려준다. */
static int acknowledge(const ctrl_in_t *in)
{
    int32_t temp = in->boiler_temp_dc;

    if (s.state == ST_OFF) {    /* 꺼짐에서는 표시 중인 3번만 해제한다. */
        if (s.fault == FAULT_WATER)
            s.fault = FAULT_NONE;
        return 0;
    }
    if (s.state != ST_FAULT) {
        if (s.jam)
            s.queue_gap_ticks = 0;
        s.jam = 0;
        return 0;
    }
    if (temp_fault(temp) != FAULT_NONE) {
        s.fault = temp_fault(temp);
        return 0;
    }
    if (s.fault == FAULT_OVERHEAT && temp > TEMP_OVERHEAT_CLEAR_DC)
        return 0;
    s.fault = FAULT_NONE;
    if (s.rinse_undecided) {
        s.rinse_due = temp < TEMP_RINSE_SKIP_DC;
        s.rinse_undecided = 0;
    }
    if (s.descale != DESCALE_NONE)
        run_descale(in);
    else if (temp > TEMP_COOL_END_DC)
        enter_service(SV_COOL);
    else if (temp >= (s.fault_unheated ? TEMP_TARGET_DC : TEMP_READY_MIN_DC))
        enter_ready(in);
    else
        enter_state(ST_PREHEAT);
    return 1;
}

/* 켜기 헹굼을 진행한다. */
static void update_start_rinse(const ctrl_in_t *in, const press_t *press)
{
    if (press->power) {
        enter_state(ST_OFF);
    } else if (rinse_finished()) {
        s.rinse_due = 0;
        enter_idle(in);
    } else if (must_cancel(in)) {
        enter_state(ST_PREHEAT);
        s.heated = 1;           /* 다시 데우지 않고 막힘이 풀리면 헹군다. */
    } else {
        advance_rinse(in);
    }
}

/* 끄기 처리에서 막힌 주기를 센다. 한도를 다 기다렸으면 끄고 0을 돌려준다. */
static int keep_waiting(void)
{
    if (s.closing_wait_ticks >= SHUTDOWN_WAIT_TICKS) {
        enter_state(ST_OFF);
        return 0;
    }
    s.closing_wait_ticks++;
    return 1;
}

/* 끄기 처리를 진행한다: (식히기) -> (기다리기) -> 헹굼 -> 꺼짐 */
static void update_shutdown(const ctrl_in_t *in)
{
    if (s.service == SV_COOL && in->boiler_temp_dc > TEMP_COOL_END_DC) {
        if (water_blocked(in))
            (void)keep_waiting();
        return;
    }
    if (s.rinse != RINSE_NONE) {
        if (rinse_finished()) {
            enter_state(ST_OFF);
            return;
        }
        if (!must_cancel(in)) {
            advance_rinse(in);
            return;
        }
    }
    if (!rinse_blocked(in))
        start_rinse(in);
    else if (keep_waiting())
        enter_state(ST_BUSY);
}

/* 전원 버튼이나 자동 꺼짐으로 끄기 시작한다. */
static void begin_shutdown(const ctrl_in_t *in)
{
    if (!s.brewed || s.jam) {
        enter_state(ST_OFF);
        return;
    }
    s.wash_booked = 0;
    s.closing = 1;
    s.closing_wait_ticks = 0;
    if ((in_steam() || after_milk()) &&
        in->boiler_temp_dc > TEMP_COOL_END_DC)
        enter_service(SV_COOL);
    update_shutdown(in);
}

/* 온수, 스팀, 식히기, 우유 세척을 진행한다. 그 동작의 버튼이 온도·시간·유량보다 앞선다. */
static void update_service(const ctrl_in_t *in, const press_t *press)
{
    int32_t temp = in->boiler_temp_dc;

    if (press->power) {
        begin_shutdown(in);
        return;
    }

    switch (s.service) {
    case SV_HOT_WATER:
        if (press->hot_water || s.volume_dml >= water_target() ||
            must_cancel(in))
            enter_idle(in);
        break;

    case SV_STEAM_HEAT:
        if (press->steam)
            leave_steam(in);
        else if (temp >= TEMP_STEAM_DC)
            enter_service(SV_STEAM_READY);
        break;

    case SV_STEAM_READY:
        if (press->steam)
            enter_service(SV_STEAM_FLOW);
        else if (s.service_ticks >= STEAM_READY_TICKS)
            leave_steam(in);
        break;

    case SV_STEAM_FLOW:
        if (press->steam || s.service_ticks >= STEAM_FLOW_TICKS)
            leave_steam(in);
        break;

    case SV_MILK_WASH:
        if (s.service_ticks >= MILK_WASH_TICKS || must_cancel(in))
            enter_idle(in);
        break;

    default: /* SV_COOL */
        if (press->steam && !queue_holds_buttons()) {
            enter_service(SV_STEAM_HEAT);
            break;
        }
        if (press->milk_clean)
            s.wash_booked = 1;
        if (temp <= TEMP_COOL_END_DC)
            leave_steam(in);
        break;
    }
}

/* 석회 제거를 진행한다. 전원 버튼은 고장(걸림)이 있을 때만 받는다. */
static void update_descale(const ctrl_in_t *in, const press_t *press)
{
    if (press->power && s.jam)
        enter_state(ST_OFF);
    else if (s.descale != DESCALE_NONE)
        advance_descale(in);
    else if (in->boiler_temp_dc > TEMP_COOL_END_DC)
        enter_service(SV_COOL);
    else if (s.warmed || in->boiler_temp_dc >= TEMP_TARGET_DC)
        enter_idle(in);
    else                        /* 켠 뒤로 아직 예열을 마친 적이 없다. */
        enter_state(ST_PREHEAT);
}

/* 꺼짐에서 전원 버튼을 눌렀다. */
static void turn_on(const ctrl_in_t *in)
{
    int32_t temp = in->boiler_temp_dc;
    int32_t fault = s.fault != FAULT_NONE ? s.fault : temp_fault(temp);

    s.rinse_due = temp < TEMP_RINSE_SKIP_DC;
    s.rinse_undecided = temp_fault(temp) == FAULT_SENSOR;
    if (fault != FAULT_NONE)
        enter_fault(fault);
    else if (s.descale != DESCALE_NONE) /* 세정액이 남았으면 다른 일은 하지 않는다. */
        run_descale(in);
    else if (temp > TEMP_COOL_END_DC)   /* 껐다 켜서 식히기를 건너뛰지 못하게 한다. */
        enter_service(SV_COOL);
    else
        enter_state(ST_PREHEAT);
}

/* 준비 상태에서 누른 버튼으로 동작을 시작한다. 막힌 버튼은 누르지 않은 것으로 보고
 * 다음 버튼을 본다. 예약이 남아 있을 때의 커피 버튼은 book_orders가 받는다. */
static void start_by_button(const ctrl_in_t *in, press_t *press)
{
    int water_ok = !water_blocked(in);
    int queued = s.queue_count > 0;
    int coffee_ok = !queued && !s.jam && !coffee_blocked(in);
    int latte_ok = coffee_ok && !latte_blocked(in);
    int short_water = americano_short(in, servings_selected(in));

    if (queue_holds_buttons())
        return;
    /* 걸린 채 예약이 남아 있음: 커피 버튼을 예약하는 주기에는 뒤 순서의 버튼을 안 받는다. */
    if (queued && s.queue_count < QUEUE_MAX &&
        (press->espresso || press->americano || press->latte))
        return;
    if (press->espresso && coffee_ok) {
        start_pressed(in, press, DRINK_ESPRESSO);
        return;
    }
    if (press->americano && !queued && short_water)
        s.water_notice_ticks = WATER_NOTICE_TICKS;
    if (press->americano && coffee_ok && !short_water) {
        start_pressed(in, press, DRINK_AMERICANO);
    } else if (press->latte && latte_ok) {
        start_pressed(in, press, DRINK_LATTE);
    } else if (press->hot_water && water_ok) {
        enter_service(SV_HOT_WATER);
    } else if (press->steam) {
        enter_service(SV_STEAM_HEAT);
    } else if (press->milk_clean && water_ok) {
        enter_service(SV_MILK_WASH);
    } else if (press->descale && water_ok) {
        clear_queue();          /* 걸림이 있을 때만 예약이 남아 있을 수 있다. */
        begin_dose(1);
        run_descale(in);
    }
}

static void update_state(const ctrl_in_t *in, press_t *press)
{
    int32_t temp = in->boiler_temp_dc;

    if (s.closing) {            /* 끄는 중에는 모든 버튼을 무시한다. */
        update_shutdown(in);
        return;
    }
    if (s.rinse != RINSE_NONE) {
        update_start_rinse(in, press);
        return;
    }
    if (s.service == SV_DESCALE) {
        update_descale(in, press);
        return;
    }
    if (s.service != SV_NONE) {
        update_service(in, press);
        return;
    }

    switch (s.state) {
    case ST_OFF:
        if (press->power)
            turn_on(in);
        break;

    case ST_PREHEAT:
        if (press->power) {
            begin_shutdown(in);
        } else if (s.heated || temp >= TEMP_TARGET_DC) {
            enter_ready(in);
        }
        break;

    case ST_READY:
        if (press->power) {
            begin_shutdown(in);
        } else if (temp < TEMP_READY_MIN_DC) {
            enter_state(ST_PREHEAT);
        } else if (s.rinse_due && !s.jam) {
            enter_ready(in);    /* 걸림이 풀려 미룬 헹굼을 한다. */
        } else {
            serve_queue(in);
            if (s.state == ST_READY)
                start_by_button(in, press);
        }
        break;

    case ST_BUSY:
        if (press->power && s.jam) {    /* 우유 단계에서만 걸린 채 여기 온다. */
            enter_state(ST_OFF);
            break;
        }
        if (press->power)
            s.off_pending = 1;
        if (must_cancel(in))
            cancel_cup();
        if (advance_steps(in) || s.step == STEP_NONE) {
            if (s.off_pending)
                begin_shutdown(in);
            else if (after_milk())
                leave_steam(in);
            else
                enter_idle(in);
        }
        break;

    default: /* ST_FAULT */
        if (press->power)
            enter_state(ST_OFF);
        break;
    }
}

/* 커피, 온수, 스팀, 우유 세척, 석회 제거 중 하나를 하고 있음 */
static int in_use(void)
{
    return s.state == ST_BUSY && s.rinse == RINSE_NONE && !s.closing;
}

/* 이번 주기의 상태가 정해진 뒤 자동 꺼짐 시간을 멈추거나 새로 시작한다.
 * restart: 이번 주기에 동작이 끝났거나 고장 정지가 풀렸을 수 있음 */
static void update_idle(int restart)
{
    if (s.state == ST_OFF || s.state == ST_FAULT || s.closing) {
        s.idle_ticks = IDLE_NOT_COUNTING;
    } else if (in_use()) {
        s.idle_ticks = IDLE_NOT_COUNTING;
        s.used = 1;
    } else {
        int waiting = waiting_to_rinse();

        if (restart || (s.state == ST_READY && !s.used) ||
            (waiting && s.idle_ticks == IDLE_NOT_COUNTING))
            s.idle_ticks = 0;
        if (s.state == ST_READY)
            s.used = 1;
        else if (waiting)
            s.used = 0;
    }
}

/* 이번 주기에 유닛을 보낼 방향. 움직이면 안 되거나 움직일 일이 없으면 MOTOR_STOP */
static int32_t unit_target(const ctrl_in_t *in)
{
    if (s.state == ST_OFF || s.state == ST_FAULT || s.jam || cup_held(in) ||
        debris_held(in) || (s.debris && s.debris_wait_ticks > 0))
        return MOTOR_STOP;
    if (s.step == STEP_PRESS)
        return MOTOR_PRESS;
    if (s.step == STEP_NONE || s.step == STEP_WAIT_HOME ||
        (in_milk_step() && !s.milk_first) ||
        (s.step == STEP_HOME && !s.unit_done))
        return MOTOR_HOME;
    return MOTOR_STOP;
}

/* 유닛을 target으로 보내는 모터 출력을 정한다. 시간 안에 못 가면 되뺐다가 다시 보낸다.
 * 걸림은 unit_jammed가 다음 주기에 판정한다. 돌려야 하는데 절전 때문에 기다리는
 * 주기에는 0을 내고 시간을 세지 않는다. */
static int32_t drive_unit(const ctrl_in_t *in, int32_t target)
{
    if (target != MOTOR_STOP && unit_arrived(in, target))
        target = MOTOR_STOP;
    if (target != s.move_target) {
        s.move_target = target;
        s.move_ticks = 0;
        s.move_backs = 0;
        s.move_backing = 0;
    }
    if (target == MOTOR_STOP)
        return MOTOR_STOP;

    if (s.move_ticks >= (s.move_backing ? UNIT_BACK_TICKS : UNIT_TRY_TICKS)) {
        s.move_backing = !s.move_backing;
        s.move_ticks = 0;
        s.move_back_end = 0;
        s.move_backs += s.move_backing;
    }
    if (s.move_backing) {
        target = target == MOTOR_PRESS ? MOTOR_HOME : MOTOR_PRESS;
        if (unit_arrived(in, target))
            s.move_back_end = 1;
        if (s.move_back_end)
            target = MOTOR_STOP;
    }
    if (target != MOTOR_STOP && s.unit_motor == MOTOR_STOP && !motor_may_start(in))
        return MOTOR_STOP;
    s.move_ticks++;
    return target;
}

/* 이번 주기에 모터가 필요함. 절전 때문에 기다리는 중이거나 되빼다가 끝에 닿아
 * 멈춘 때도 포함한다. drive_unit 다음에 부른다. */
static int motor_needed(const ctrl_in_t *in)
{
    return s.move_target != MOTOR_STOP ||
           (!cup_held(in) && (s.step == STEP_GRIND ||
                              (s.step == STEP_WAIT_HOME && in->unit_at_home)));
}

static int32_t total_load(const ctrl_out_t *out)
{
    return (out->heater_on ? HEATER_W : 0) + (out->grinder_on ? GRINDER_W : 0) +
           (out->unit_motor != MOTOR_STOP ? UNIT_MOTOR_W : 0) +
           (out->pump_on ? PUMP_W : 0);
}

/* 온도에 따른 히터 판단. 절전 때문에 끄는 것은 ctrl_step에서 따로 한다.
 * entered_heating: 이번 주기에 예열, 스팀 데우기 또는 우유용 스팀 데우기를 시작했음 */
static int32_t decide_heater(int32_t temp, int entered_heating)
{
    int steam = in_steam() || in_milk_step();
    int descale = s.service == SV_DESCALE;
    int32_t off_dc = descale ? TEMP_DESCALE_OFF_DC : steam ? TEMP_STEAM_DC : TEMP_TARGET_DC;
    int32_t on_dc = descale ? TEMP_DESCALE_ON_DC :
                    steam ? TEMP_STEAM_ON_DC : TEMP_HEATER_ON_DC;

    if (s.state == ST_OFF || s.state == ST_FAULT || s.service == SV_COOL ||
        temp >= off_dc)
        return 0;
    if (entered_heating || temp < on_dc)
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
    s.prev_ack = 1;
    s.prev_latte = 1;
    s.prev_milk_clean = 1;
    s.prev_descale = 1;
    s.prev_cancel = 1;
    s.queue_block_ticks = IDLE_NOT_COUNTING;
    s.descale_wait_ticks = IDLE_NOT_COUNTING;
    s.milk_ticks = MILK_CLEAN;
    s.idle_ticks = IDLE_NOT_COUNTING;
    s.heater_off_ticks = SAVE_WAIT_TICKS;
}

void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    static const ctrl_out_t all_off;
    int32_t old_state = s.state;
    int32_t old_service = s.service;
    int32_t old_milk = milk_state();
    int32_t old_descale = s.service == SV_DESCALE ? s.descale : DESCALE_NONE;
    int old_jam = s.jam;
    int restart_idle = in_use() || s.state == ST_FAULT;
    int was_making = s.drink != DRINK_NONE;
    press_t press;

    press.power = in->btn_power && !s.prev_power;
    press.espresso = in->btn_espresso && !s.prev_espresso;
    press.americano = in->btn_americano && !s.prev_americano;
    press.hot_water = in->btn_hot_water && !s.prev_hot_water;
    press.steam = in->btn_steam && !s.prev_steam;
    press.ack = in->btn_ack && !s.prev_ack;
    press.latte = in->btn_latte && !s.prev_latte;
    press.milk_clean = in->btn_milk_clean && !s.prev_milk_clean;
    press.cancel = in->btn_cancel && !s.prev_cancel;
    if (press.cancel)           /* 같은 주기의 고장이나 다른 버튼과 관계없이 지운다. */
        clear_queue();
    /* 석회 제거 버튼은 준비 상태에서 새로 누른 것만, 계속 준비인 동안 센다. */
    if (!in->btn_descale || s.state != ST_READY || queue_holds_buttons())
        s.descale_hold_ticks = 0;
    else if (!s.prev_descale)
        s.descale_hold_ticks = 1;
    else if (s.descale_hold_ticks > 0 && s.descale_hold_ticks <= DESCALE_HOLD_TICKS)
        s.descale_hold_ticks++;
    press.descale = s.descale_hold_ticks == DESCALE_HOLD_TICKS;
    s.prev_power = in->btn_power;
    s.prev_espresso = in->btn_espresso;
    s.prev_americano = in->btn_americano;
    s.prev_hot_water = in->btn_hot_water;
    s.prev_steam = in->btn_steam;
    s.prev_ack = in->btn_ack;
    s.prev_latte = in->btn_latte;
    s.prev_milk_clean = in->btn_milk_clean;
    s.prev_descale = in->btn_descale;
    s.prev_cancel = in->btn_cancel;

    /* 오래 쓰지 않았으면 전원 버튼을 누른 것과 똑같이 한다. */
    if (s.idle_ticks != IDLE_NOT_COUNTING && ++s.idle_ticks >= AUTO_OFF_TICKS)
        press.power = 1;

    if (s.queue_gap_ticks < QUEUE_GAP_TICKS)
        s.queue_gap_ticks++;
    if (s.queue_block_ticks != IDLE_NOT_COUNTING)
        s.queue_block_ticks++;

    /* 상태와 단계 */
    track_grounds(in);
    measure_flow(in);
    if (s.milk_ticks != MILK_CLEAN && s.milk_ticks < MILK_DIRTY_TICKS)
        s.milk_ticks++;
    /* 시간을 다 채웠으면 이번 주기에 고장이나 취소가 겹쳐도 씻은 것이다. */
    if (s.service == SV_MILK_WASH && s.service_ticks >= MILK_WASH_TICKS)
        s.milk_ticks = MILK_CLEAN;
    finish_descale();
    if (in->unit_at_home)
        s.debris = 0;
    if (!check_faults(in)) {
        if (s.jam && !old_jam)
            press.ack = 0;      /* 판정된 주기의 확인은 받지 않는다. */
        if (press.power)
            clear_queue();
        /* 해제가 먼저이므로, 걸림을 해제한 주기의 커피 버튼은 받는다. */
        if (!press.ack || press.power || !acknowledge(in))
            update_state(in, &press);
    }
    if (restart_idle && !in_use())
        s.queue_gap_ticks = 0;  /* 동작이 끝났거나 고장 정지가 풀렸다. */
    serve_queue(in);            /* 이번 주기에 준비가 되었으면 바로 시작한다. */
    book_orders(in, &press, was_making);
    if (s.state == ST_PREHEAT && s.service == SV_NONE &&
        in->boiler_temp_dc >= TEMP_TARGET_DC)
        s.heated = 1;
    if (s.state != ST_OFF && temp_fault(in->boiler_temp_dc) == FAULT_NONE &&
        in->boiler_temp_dc >= TEMP_TARGET_DC)
        s.warmed = 1;
    if (milk_state() == MILK_FOAMING)
        s.milk_used = 1;
    if (s.milk_used && s.drink != DRINK_LATTE) {
        s.milk_used = 0;
        s.milk_ticks = 0;       /* 우유를 낸 라떼가 이번 주기에 끝났다. */
    }
    update_idle(restart_idle);
    if (s.state == ST_OFF)
        s.water_notice_ticks = 0;

    /* 출력 */
    *out = all_off;
    out->machine_state = s.state == ST_FAULT ? ST_PREHEAT : s.state;
    if (s.state != ST_OFF)
        out->fault_code = s.fault == FAULT_NONE && s.jam ? FAULT_JAM : s.fault;
    else if (s.fault == FAULT_WATER)
        out->fault_code = FAULT_WATER;
    out->service_state = s.service > SV_COOL ? SV_NONE : s.service;
    out->drink_type = s.drink == DRINK_LATTE ? DRINK_NONE : s.drink;
    out->latte_active = s.drink == DRINK_LATTE;
    out->milk_state = milk_state();
    out->descale_state = s.service == SV_DESCALE ? s.descale : DESCALE_NONE;
    out->rinse_active = s.rinse != RINSE_NONE;
    out->queue_count = s.queue_count;
    s.heater = decide_heater(in->boiler_temp_dc,
        (s.state == ST_PREHEAT && old_state != ST_PREHEAT) ||
        (s.service == SV_STEAM_HEAT && old_service != SV_STEAM_HEAT) ||
        (out->milk_state == MILK_HEATING && old_milk != MILK_HEATING));
    if (!cup_held(in)) {
        out->grinder_on = s.step == STEP_GRIND && (s.grinder || motor_may_start(in));
        out->valve_brew = s.step == STEP_BREW || s.rinse == RINSE_FLOW;
        out->valve_hot_water = s.service == SV_HOT_WATER ||
            s.service == SV_MILK_WASH ||
            (s.service == SV_COOL && !water_blocked(in)) ||
            (descale_pouring() && !descale_held(in)) ||
            (in_americano_water() && s.volume_dml < water_target());
        out->pump_on = out->valve_brew || out->valve_hot_water;
        out->valve_steam = s.service == SV_STEAM_FLOW || foam_flowing();
        out->valve_milk = s.service == SV_MILK_WASH || foam_flowing();
    }
    out->unit_motor = drive_unit(in, unit_target(in));
    out->heater_on = s.heater && !(in->power_save_sw && motor_needed(in));
    out->load_w = total_load(out);
    if (s.state != ST_OFF) {    /* 표시등은 고장 정지에서도 켠다. */
        out->need_water = water_low(in) || s.water_notice_ticks > 0 ||
            (s.queue_block_ticks != IDLE_NOT_COUNTING && first_order_short(in));
        out->need_tray = tray_bad(in);
        out->need_grounds = s.cups >= GROUNDS_FULL_CUPS;
        out->need_milk_clean = !out->latte_active && s.milk_ticks >= MILK_DIRTY_TICKS;
        out->need_descale = s.pumped_dml >= DESCALE_DUE_DML;
    }

    /* 다음 주기에 쓸 시간 */
    if (s.water_notice_ticks > 0)
        s.water_notice_ticks--;
    if (out->grinder_on && s.grind_ticks == 0)
        s.grind_ticks = choose_grind_ticks(in);
    if (s.step == STEP_GRIND)
        s.step_ticks += out->grinder_on;
    else if (s.step != STEP_NONE)
        s.step_ticks++;
    if (s.debris_wait_ticks > 0)
        s.debris_wait_ticks--;
    if (!out->pump_on)
        s.no_flow_ticks = 0;
    if (s.service != SV_NONE)
        s.service_ticks++;
    if (out->descale_state == DESCALE_SOAK)
        s.descale_soak_ticks++;
    if (!out->heater_on || s.state != old_state || s.service != old_service ||
        out->milk_state != old_milk || out->descale_state != old_descale)
        s.heater_ticks = 0;
    if (out->heater_on && (s.state == ST_PREHEAT || s.state == ST_READY ||
                           s.service == SV_STEAM_HEAT || s.service == SV_DESCALE ||
                           s.step == STEP_MILK_HEAT))
        s.heater_ticks++;
    if (out->heater_on)
        s.heater_off_ticks = 0;
    else if (s.heater_off_ticks < SAVE_WAIT_TICKS)
        s.heater_off_ticks++;
    s.grinder = out->grinder_on;
    s.unit_motor = out->unit_motor;
    s.pump = out->pump_on;
}

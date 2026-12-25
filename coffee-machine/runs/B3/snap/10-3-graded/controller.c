/* 전자동 커피머신 제어기. 괄호 안 번호는 requirements.md의 항목 번호다. */
#include "controller.h"

/* 시간은 모두 100ms 주기 수, 온도는 0.1℃, 유량은 0.1mL 단위 */
#define TEMP_READY          930   /* 준비가 되는 온도, 히터를 끄는 온도 */
#define TEMP_HEATER_ON      920   /* 이 온도 미만이면 히터를 켠다 */
#define TEMP_READY_LOST     880   /* 이 온도 미만이면 준비를 잃는다 */
#define RELEASE_CYCLES      20
#define HOT_WATER_VOLUME    2000
#define TEMP_COOL_DONE      950   /* 이 온도보다 높으면 추출 온도로 식힌다 */
#define TEMP_STEAM          1300  /* 스팀 준비가 되는 온도, 스팀 중 히터를 끄는 온도 */
#define TEMP_STEAM_HOLD     1290  /* 스팀 준비·분출 중 이 온도 미만이면 히터를 켠다 */
#define STEAM_READY_CYCLES  1800
#define STEAM_ON_CYCLES     1200
#define WATER_LOW_ML        100   /* 이 양 미만이면 물 보충 표시 */
#define WATER_HINT_CYCLES   50    /* 물이 모자라 아메리카노가 막혔음을 알리는 시간 (10.13) */
#define STRENGTH_DEFAULT    2     /* 다이얼 값이 1~3이 아닐 때 (4.8) */
#define GROUNDS_FULL_CUPS   10    /* 이 잔 수부터 찌꺼기통 비우기 표시 */
#define GROUNDS_EMPTY_CYCLES  50  /* 이만큼 뺐다 끼우면 비운 것으로 본다 */
#define COOL_RESUME_CYCLES  30    /* 통 문제가 풀린 뒤 식히는 물을 다시 흘릴 때까지 */
#define RINSE_VOLUME        300
#define TEMP_RINSE_SKIP     600   /* 켤 때 이 온도 이상이면 켤 때 헹굼을 생략한다 (12.6) */
#define CLOSE_WAIT_CYCLES   600   /* 끌 때 헹굼을 기다리는 최대 시간 (12.8) */
#define MILK_FOAM_CYCLES    200   /* 우유 거품을 내는 시간. 2잔은 두 번 (14.4) */
#define MILK_REST_CYCLES    30    /* 2잔의 두 거품 사이에 쉬는 시간 */
#define MILK_CLEAN_CYCLES   150   /* 우유 라인을 씻는 시간 (15.1) */
#define MILK_DIRTY_CYCLES   6000  /* 마지막 라떼 뒤 이만큼 지나면 세척 필요 (15.7) */
#define AUTO_OFF_CYCLES     18000 /* 쓰지 않거나 일시 정지된 채 이만큼 지나면 끈다 (13장) */

/* 석회 제거 (17장) */
#define DESCALE_DUE_VOLUME    500000  /* 펌프 누적량이 이만큼이면 표시를 켠다 (50L) */
#define DESCALE_HOLD_CYCLES   30      /* 버튼을 누르고 있어야 하는 시간 */
#define DESCALE_ROUNDS        4       /* 세정액을 내보내고 담그는 횟수 */
#define DESCALE_DOSE_VOLUME   1000    /* 한 번에 내보내는 세정액 */
#define DESCALE_SOAK_CYCLES   3000    /* 담가 두는 시간 */
#define DESCALE_FLUSH_VOLUME  3000    /* 새 물로 헹구는 양 */
#define DESCALE_WAIT_CYCLES   18000   /* 사람을 이만큼 기다리다 끈다 (17.13) */
#define TEMP_DESCALE          600     /* 석회 제거 중 히터를 끄는 온도 (3.9) */
#define TEMP_DESCALE_ON       580     /* 석회 제거 중 이 온도 미만이면 히터를 켠다 */

/* 커피 예약 (18장) */
#define QUEUE_MAX             2
#define QUEUE_DELAY_CYCLES    50      /* 앞의 음료가 끝난 뒤 컵을 바꿀 시간 (18.5) */
#define QUEUE_BLOCK_CYCLES    1800    /* 차례가 온 예약이 막힌 채 기다리는 최대 시간 (18.6) */

/* 이상 감지 수치(6장): 시제품 측정 뒤 조정할 값 */
#define FAULT_NO_FLOW_CYCLES  30    /* 펌프를 켰는데 이만큼 물이 전혀 안 흐르면 급수 이상 */
#define FAULT_TEMP_MIN        1     /* 이 온도 미만이면 센서 고장 */
#define FAULT_TEMP_HOT        1450  /* 이 온도보다 높으면 과열 */
#define FAULT_TEMP_MAX        1600  /* 이 온도보다 높으면 센서 고장 */
#define FAULT_TEMP_CYCLES     10
#define FAULT_HOT_CLEAR       1300  /* 과열은 이 온도 이하로 식어야 해제된다 */
#define FAULT_PREHEAT_CYCLES  6000
#define FAULT_STEAM_HEAT_CYCLES  6000
#define MOVE_CYCLES           80    /* 유닛이 목표 위치에 가야 하는 시간 (6.3) */
#define BACKOFF_CYCLES        10    /* 되빼는 시간 */
#define BACKOFF_COUNT         2     /* 되빼는 횟수 */
#define MOVE_TRY_CYCLES       (MOVE_CYCLES + BACKOFF_CYCLES)
#define FAULT_MOVE_CYCLES     (BACKOFF_COUNT * MOVE_TRY_CYCLES + MOVE_CYCLES)

/* 소비 전력, W (16장) */
#define LOAD_HEATER_W         1300
#define LOAD_GRINDER_W        250
#define LOAD_MOTOR_W          200
#define LOAD_PUMP_W           60
#define HEATER_REST_CYCLES    10    /* 절전에서 히터를 끄고 이만큼 지나야 그라인더·모터를 돌린다 (16.3) */

/* 고장 번호 (2장 fault_code) */
enum {
    FAULT_NONE = 0,
    FAULT_SENSOR = 1,
    FAULT_OVERHEAT = 2,
    FAULT_WATER = 3,
    FAULT_JAM = 4
};

/* 음료 종류. 에스프레소와 아메리카노는 drink_type 값과 같다 (2장). */
typedef enum { DRINK_NONE = 0, DRINK_ESPRESSO = 1, DRINK_AMERICANO = 2, DRINK_LATTE = 3 } drink_t;

/* 잔 수별 음료의 양 (4.8, 10.12) */
typedef struct {
    int32_t cups;
    int32_t brew_volume;        /* C 추출량 */
    int32_t add_volume;         /* F 온수량 (아메리카노) */
    int32_t americano_ml;       /* 아메리카노를 시작하는 데 필요한 물 */
} recipe_t;

static const recipe_t one_cup = { 1, 400, 1200, 160 };
static const recipe_t two_cups = { 2, 800, 2400, 320 };

/* 분쇄 주기 수 (4.8). 유닛에는 10초 분량까지만 들어간다. */
static const int32_t grind_by_strength[] = { 50, 70, 90 };   /* 농도 1~3, 1잔 */
#define GRIND_CYCLES_2CUP   100

/* 만들 커피 한 건. 예약에도 쓴다 (18.3) */
typedef struct {
    drink_t drink;
    const recipe_t *recipe;
    int32_t strength;           /* 예약한 농도 1~3. 0이면 분쇄가 시작될 때 다이얼을 읽는다 (4.8) */
} order_t;

typedef enum {
    ST_OFF,
    ST_PREHEAT,
    ST_READY,
    ST_CUP,         /* 커피 만드는 중 (4장). 라떼는 우유 단계로 이어진다 */
    ST_MILK_HEAT,   /* 라떼 G: 우유용 스팀 데우는 중 (14장) */
    ST_MILK_FOAM,   /* 라떼 H: 우유 거품 (14장) */
    ST_MILK_CLEAN,  /* 우유 세척 중 (15장) */
    ST_HOT_WATER,   /* 온수 나오는 중 (7장) */
    ST_STEAM_HEAT,  /* 스팀 데우는 중 (8장) */
    ST_STEAM_READY, /* 스팀 준비 */
    ST_STEAM_ON,    /* 스팀 분출 중 */
    ST_COOLING,     /* 추출 온도로 식히는 중 (9장). closing이면 끄기 전 식히기 (12.9) */
    ST_RINSE_WAIT,  /* 켤 때 헹굼을 시작하지 못해 기다리는 중 (12.6) */
    ST_RINSE,       /* 헹구는 중. closing이면 끌 때 헹굼 (12장) */
    ST_CLOSE_WAIT,  /* 끌 때 헹굼을 시작하지 못해 기다리는 중 (12.8) */
    ST_DESCALE,     /* 석회 제거 중 (17장). 단계는 descale에 있다 */
    ST_FAULT        /* 고장 정지 (6.20) */
} state_t;

/* 상태별 표시 값 (2장) */
static const struct { int32_t machine, service, milk; } display[] = {
    [ST_OFF]         = { 0, 0, 0 },
    [ST_PREHEAT]     = { 1, 0, 0 },
    [ST_READY]       = { 2, 0, 0 },
    [ST_CUP]         = { 3, 0, 0 },
    [ST_MILK_HEAT]   = { 3, 0, 1 },
    [ST_MILK_FOAM]   = { 3, 0, 2 },
    [ST_MILK_CLEAN]  = { 3, 0, 3 },
    [ST_HOT_WATER]   = { 3, 1, 0 },
    [ST_STEAM_HEAT]  = { 3, 2, 0 },
    [ST_STEAM_READY] = { 3, 3, 0 },
    [ST_STEAM_ON]    = { 3, 4, 0 },
    [ST_COOLING]     = { 1, 5, 0 },
    [ST_RINSE_WAIT]  = { 1, 0, 0 },
    [ST_RINSE]       = { 3, 0, 0 },
    [ST_CLOSE_WAIT]  = { 3, 0, 0 },
    [ST_DESCALE]     = { 3, 0, 0 },
    [ST_FAULT]       = { 1, 0, 0 }
};

enum { MOTOR_STOP = 0, MOTOR_PRESS = 1, MOTOR_HOME = 2 };

typedef enum {
    STAGE_HOMING,   /* 0 원위치 대기 */
    STAGE_PURGE,    /* 0 남은 가루를 빼내려고 올리는 중. 끝나면 STAGE_HOMING으로 내린다 (5.5) */
    STAGE_GRIND,    /* A 분쇄 */
    STAGE_RAISE,    /* B 올림 */
    STAGE_BREW,     /* C 추출 */
    STAGE_RELEASE,  /* D 압력 빼기 */
    STAGE_RETURN,   /* E 원위치. 아메리카노면 F 온수도 함께 진행한다 (adding) */
    STAGE_ADD_ONLY  /* E가 끝나고 F 온수만 남음 */
} stage_t;

typedef struct {
    state_t state;
    int32_t state_cycles;   /* 현재 상태를 연속 출력한 주기 수 */
    stage_t stage;          /* ST_CUP일 때만 의미가 있다 */
    int32_t stage_cycles;   /* 현재 단계를 출력한 주기 수. 일시 정지는 빼되 D는 넣는다 (4.7).
                             * 분쇄는 그라인더를 켠 주기만 센다 (4.1) */
    const recipe_t *recipe; /* 버튼을 받은 주기에 정한다. 음료를 만들 때만 쓴다 */
    drink_t drink;          /* 만드는 중이거나 마지막으로 만든 음료 */
    int32_t strength;       /* order_t의 strength와 같다 */
    int32_t add_due;        /* D가 끝나면 온수를 더해야 함. 취소되면 0 (4.5) */
    int32_t milk_due;       /* E가 끝나면 우유 단계로 가야 함. 취소되면 0 (4.5) */
    int32_t return_last;    /* 절전 라떼: 우유 단계를 먼저 하고 E를 맨 나중에 한다 */
    int32_t foamed;         /* 이 라떼에서 우유 밸브를 열었고 아직 우유 남음에 적지 않았음 (15.6) */
    int32_t adding;         /* F 온수 진행 중 (일시 정지 포함) */
    int32_t grind_cycles;   /* 분쇄가 시작될 때 정한 분쇄 시간 */
    int32_t ground;         /* 이 음료에서 그라인더를 켰고 아직 잔 수에 더하지 않았음 (10.7) */
    int32_t volume;         /* 추출·온수·헹굼 누적 유량 */
    int32_t no_flow_cycles;
    int32_t pump;           /* 직전 주기의 펌프 출력 */
    int32_t cool_blocked;   /* 물통·물받이 때문에 물을 멈춤 (9.8) */
    int32_t cool_clear_cycles;  /* 멈춘 뒤 통에 문제가 없는 연속 주기 수 */
    int32_t homing;         /* 켤 때나 고장 해제 때의 원위치 복귀 중 (5장) */
    int32_t purged;         /* 이 음료에서 남은 가루를 빼내려고 끝까지 올렸음 (5.5) */
    int32_t off_reserved;   /* 끝나면 끄기 (2.7) */
    int32_t clean_reserved; /* 다 식으면 우유 세척 (15.2) */
    int32_t rinse_due;      /* 켤 때 헹굼을 아직 마치지 않았음 (12.6) */
    int32_t rinse_undecided;    /* 고장 정지로 켜져 rinse_due를 해제할 때 정함 (2.2) */
    int32_t coffee_made;    /* 켠 뒤로 그라인더를 켠 음료가 있었음 (12.7) */
    int32_t closing;        /* 끄기 절차 중 (12.7) */
    int32_t idle_started;   /* 쓰지 않은 시간을 세기 시작했음 (13.1) */
    int32_t idle_cycles;    /* 쓰지 않은 주기 수 */
    int32_t pause_cycles;   /* 연속으로 일시 정지한 주기 수 (13.4) */
    int32_t heater;         /* 히터 요구. 절전이면 heater_on과 다를 수 있다 (3.8) */
    int32_t grinder;        /* 직전 주기의 그라인더 출력 */
    int32_t motor;          /* 직전 주기의 모터 출력 */
    int32_t moving;         /* 직전 주기에 유닛을 움직이는 중. 되빼다 끝에 닿아 잠시 멈춘 때도 1 (16.3) */
    int32_t move_target;    /* 유닛을 보내는 목표 (MOTOR_*). 되빼는 동안에도 같다 */
    int32_t move_cycles;    /* 같은 목표로 움직인 주기 수. 되빼기도 넣는다 (6.3) */
    int32_t bad_temp_cycles;
    int32_t hint_cycles;    /* 물이 모자라 막혔다는 표시의 남은 주기 수 (10.13) */
    int32_t hint_ml;        /* 막힌 음료에 필요한 물 */
    int32_t descale_hold;   /* 준비에서 석회 제거 버튼을 누르고 있는 주기 수. 0이면 세지 않는 중 (17.4) */
    int32_t descale_wait;   /* 석회 제거가 사람을 연속으로 기다린 주기 수 (17.13) */
    int32_t tank_removed;   /* 새 물을 기다리는 동안 물통을 뺐음 (17.8) */
    order_t queue[QUEUE_MAX];   /* 커피 예약. 먼저 누른 것이 앞 (18장) */
    int32_t queued;         /* 예약 건수 */
    int32_t queue_wait_cycles;  /* 식히는 중이 아닌 예약 대기의 연속 주기 수. 막힌 주기도 센다 (18.6) */
    int32_t queue_clear_cycles; /* 그중 막히지 않은 연속 주기 수 (18.5) */
    int32_t queue_settle_cycles;    /* 그중 물받이와 찌꺼기통에 문제가 없는 연속 주기 수. 물 부족은 보지 않는다 */
    int32_t queue_held;     /* 차례가 온 뒤 막힌 적이 있음 */
    int32_t queue_turn;     /* 첫 예약의 차례가 왔음 (18.6) */
    int32_t queue_block_cycles; /* 차례가 온 뒤 막힌 연속 주기 수 */
} machine_t;

/* 0으로 채운 상태가 꺼짐이다. 직전 버튼 값은 꺼져도 유지한다. */
static machine_t m;
static int32_t prev_power = 1;
static int32_t prev_espresso = 1;
static int32_t prev_americano = 1;
static int32_t prev_hot_water = 1;
static int32_t prev_steam = 1;
static int32_t prev_ack = 1;
static int32_t prev_latte = 1;
static int32_t prev_milk_clean = 1;
static int32_t prev_descale = 1;
static int32_t prev_cancel = 1;

/* 해제하지 않은 고장. 기기가 꺼져도 유지하고 서로 따로 기억한다 (6.22, 6.26). */
static int32_t stop_fault;   /* 정지 고장 1~3, 없으면 0 */
static int32_t jam_fault;    /* 걸림 고장 */

static int32_t powder_left;  /* 유닛에 간 가루가 남아 있음. 꺼져도 유지한다 (5.5) */

/* 찌꺼기통 기록. 기기가 꺼져도 유지한다 (10.9). */
static int32_t grounds_cups;
static int32_t grounds_out_cycles;   /* 통이 빠져 있는 연속 주기 수 */

/* heater_on이 0인 연속 주기 수. 기기가 꺼져 있어도 센다 (16.3). */
static int32_t heater_rest_cycles = HEATER_REST_CYCLES;

/* 우유 라인 기록. 기기가 꺼져도 유지하고, 정전되면 잊는다 (15.8, 15.9). */
static int32_t milk_left;            /* 우유 남음 (15.6) */
static int32_t milk_left_cycles;     /* 마지막 라떼가 끝난 주기를 1로 센 주기 수 */

/* 석회 제거 단계. 값은 descale_state와 같다 (17.5). */
typedef enum {
    DESCALE_NONE = 0,
    DESCALE_DOSE = 1,    /* 세정액 내보내기 */
    DESCALE_SOAK = 2,    /* 담금 */
    DESCALE_REFILL = 3,  /* 새 물 기다리기 */
    DESCALE_FLUSH = 4    /* 새 물로 헹구기 */
} descale_stage_t;

/* 석회 제거 진행 기록. stage가 DESCALE_NONE이 아니면 세정액이 남아 있는 것이며, 이때 기기는
 * 꺼짐, 고장 정지, 석회 제거 중 하나뿐이다. 꺼지거나 고장이 나도 유지한다 (17.10). */
static struct {
    descale_stage_t stage;
    int32_t round;          /* 몇 회째인지, 1부터 */
    int32_t volume;         /* 이 단계에서 내보낸 양 */
    int32_t soak_cycles;    /* 이번 회에 담금을 표시한 주기 수 */
} descale;

static int32_t pumped_volume;   /* 펌프 누적량. 꺼져도 유지한다 (17.1) */

/* 이번 주기에 새로 눌린 버튼. 석회 제거는 3초를 채운 주기에 1이다 (17.4). */
typedef struct {
    int32_t espresso, americano, latte, hot_water, steam, milk_clean, descale;
} pressed_t;

static int32_t water_low(const ctrl_in_t *in)          /* 10.1 */
{
    return !in->tank_present || in->tank_level_ml < WATER_LOW_ML;
}

static int32_t tray_bad(const ctrl_in_t *in)           /* 10.2 */
{
    return !in->tray_present || in->tray_full;
}

static int32_t water_allowed(const ctrl_in_t *in)      /* 10.5 온수·우유 세척, 9.8, 12장 */
{
    return !water_low(in) && !tray_bad(in);
}

static int32_t rinse_allowed(const ctrl_in_t *in)      /* 12.2 */
{
    return water_allowed(in) && in->unit_at_home && !jam_fault;
}

/* 물이 아니라 물받이나 찌꺼기통 때문에 커피가 막힘 */
static int32_t coffee_bins_bad(const ctrl_in_t *in)
{
    return tray_bad(in) || !in->grounds_present || grounds_cups >= GROUNDS_FULL_CUPS;
}

/* 10.5 커피 공통. 걸림 고장은 따로 본다 */
static int32_t coffee_tanks_ok(const ctrl_in_t *in)
{
    return !water_low(in) && !coffee_bins_bad(in);
}

static int32_t coffee_allowed(const ctrl_in_t *in)
{
    return coffee_tanks_ok(in) && !jam_fault;
}

/* 커피를 만드는 중. 라떼의 우유 단계도 넣는다 (2.7). */
static int32_t making_drink(void)
{
    return m.state == ST_CUP || m.state == ST_MILK_HEAT || m.state == ST_MILK_FOAM;
}

static int32_t making_latte(void)
{
    return making_drink() && m.drink == DRINK_LATTE;
}

/* 우유 세척 필요. 만들던 라떼가 끝날 때까지는 미룬다 (15.7). */
static int32_t milk_clean_needed(void)
{
    return milk_left && milk_left_cycles > MILK_DIRTY_CYCLES && !making_latte();
}

static int32_t milk_allowed(const ctrl_in_t *in)       /* 10.5 라떼 */
{
    return in->milk_present && !milk_clean_needed();
}

static const recipe_t *selected_recipe(const ctrl_in_t *in)
{
    return in->two_cup_sw ? &two_cups : &one_cup;
}

static int32_t americano_short(const ctrl_in_t *in)    /* 10.12 */
{
    return in->tank_level_ml < selected_recipe(in)->americano_ml;
}

/* 커피 예약이 남아 시작을 기다리는 중 (18.4). 식히는 중도 넣는다 */
static int32_t queue_waiting(void)
{
    return m.queued > 0 && display[m.state].machine != 0 && display[m.state].machine != 3 &&
           !stop_fault && !jam_fault;
}

static int32_t order_short(const ctrl_in_t *in, const order_t *order)   /* 10.12 */
{
    return order->drink == DRINK_AMERICANO &&
           in->tank_level_ml < order->recipe->americano_ml;
}

static int32_t order_blocked(const ctrl_in_t *in, const order_t *order) /* 18.6 막힘 */
{
    return !coffee_tanks_ok(in) || order_short(in, order);
}

/* 이번 단계에서 펌프로 내보낼 양. 펌프를 쓰지 않는 단계는 0 (17.5) */
static int32_t descale_target(void)
{
    return descale.stage == DESCALE_DOSE ? DESCALE_DOSE_VOLUME :
           descale.stage == DESCALE_FLUSH ? DESCALE_FLUSH_VOLUME : 0;
}

/* 석회 제거에서 내보낼 양이 남아 있음. 통 문제가 없으면 펌프를 켠다 (17.7). */
static int32_t descale_unfinished(void)
{
    return m.state == ST_DESCALE && descale.volume < descale_target();
}

static int32_t new_water_ready(const ctrl_in_t *in)    /* 17.8 */
{
    return m.tank_removed && !water_low(in);
}

/* 석회 제거가 사람을 기다리는 중 (17.13) */
static int32_t descale_waiting(const ctrl_in_t *in)
{
    if (m.state == ST_DESCALE && descale.stage == DESCALE_REFILL) {
        return !new_water_ready(in);
    }
    return descale_unfinished() && !water_allowed(in);
}

/* 일시 정지 (4.7) */
static int32_t cup_paused(const ctrl_in_t *in)
{
    return m.state == ST_CUP && (!in->tray_present || !in->grounds_present);
}

/* 통이 빠진 시간을 재고, 충분히 뺐다 끼웠으면 잔 수를 0으로 한다 (10.8). */
static void update_grounds(int32_t present)
{
    if (!present) {
        if (grounds_out_cycles < GROUNDS_EMPTY_CYCLES) {
            grounds_out_cycles++;
        }
    } else {
        if (grounds_out_cycles >= GROUNDS_EMPTY_CYCLES) {
            grounds_cups = 0;
        }
        grounds_out_cycles = 0;
    }
}

/* 원두를 간 음료의 잔 수를 한 번만 더한다 (10.7). */
static void count_cup(void)
{
    if (m.ground) {
        grounds_cups += m.recipe->cups;
        m.ground = 0;
    }
}

/* 거품을 낸 라떼가 어떻게든 끝나면 우유 남음을 기록하고 시간을 새로 센다 (15.6). */
static void record_milk(void)
{
    if (m.foamed) {
        milk_left = 1;
        milk_left_cycles = 1;
        m.foamed = 0;
    }
}

static void clear_milk(void)   /* 다 씻었거나 전원이 새로 들어옴 (15.5) */
{
    milk_left = 0;
    milk_left_cycles = 0;
}

/* 만들던 음료를 도중에 포기한다. 유닛이 원위치로 가기 전이면 가루가 남는다
 * (5.5, 10.7, 15.6). 상태를 바꾸기 전에 부른다. */
static void abandon_drink(void)
{
    record_milk();
    if (m.ground) {
        powder_left = 1;
    }
    count_cup();
}

/* 고장 기록은 지우지 않는다 (6.22). */
static void turn_off(void)
{
    static const machine_t off = { 0 };
    abandon_drink();
    m = off;
}

static void enter_state(state_t state)
{
    m.state = state;
    m.state_cycles = 0;
    m.pump = 0;   /* 이전 상태에서 흐른 물은 새 상태의 유량으로 세지 않는다 (12.1) */
    if (state == ST_HOT_WATER || state == ST_COOLING || state == ST_RINSE ||
        state == ST_MILK_CLEAN || state == ST_DESCALE) {
        m.volume = 0;
        m.no_flow_cycles = 0;
        m.cool_blocked = 0;
        m.cool_clear_cycles = 0;
    }
}

static void enter_descale_stage(descale_stage_t stage)
{
    descale.stage = stage;
    descale.volume = 0;
    descale.soak_cycles = 0;
    m.descale_wait = 0;
    m.tank_removed = 0;
}

static void start_descale(void)
{
    enter_state(ST_DESCALE);
    descale.round = 1;
    enter_descale_stage(DESCALE_DOSE);
}

/* 고장 해제나 다시 켜기로 하던 단계를 이어서 한다. 물통을 뺀 것은 다시 확인한다 (17.11, 17.8). */
static void resume_descale(void)
{
    enter_state(ST_DESCALE);
    m.descale_wait = 0;
    m.tank_removed = 0;
}

/* 대기 판정 (2.11의 2~4). 세척 예약이 있으면 먼저 씻되, 통 때문에 막히면 예약만
 * 지운다 (15.2). 예약은 식히는 중과 스팀에서만 남아 있을 수 있다. */
static void enter_idle(const ctrl_in_t *in)
{
    int32_t clean = m.clean_reserved && water_allowed(in);

    m.clean_reserved = 0;
    if (clean) {
        enter_state(ST_MILK_CLEAN);
        return;
    }
    if (m.rinse_due && !jam_fault) {
        enter_state(ST_PREHEAT);
    } else {
        enter_state(in->boiler_temp_dc >= TEMP_READY_LOST ? ST_READY : ST_PREHEAT);
    }
}

/* 스팀이나 라떼의 우유 단계가 끝났거나, 고장으로 취소되거나 해제됐을 때의 다음 상태 (8.4, 2.11) */
static void enter_idle_or_cool(const ctrl_in_t *in)
{
    if (in->boiler_temp_dc > TEMP_COOL_DONE) {
        enter_state(ST_COOLING);
    } else {
        enter_idle(in);
    }
}

/* 끌 때 헹굼을 시작하거나 기다린다 (12.8). */
static void start_close_rinse(const ctrl_in_t *in)
{
    m.closing = 1;
    enter_state(rinse_allowed(in) ? ST_RINSE : ST_CLOSE_WAIT);
}

/* 끄기 절차 (12.7) */
static void shut_down(const ctrl_in_t *in)
{
    m.clean_reserved = 0;
    m.queued = 0;   /* 18.9 */
    if (stop_fault || jam_fault || !m.coffee_made) {
        turn_off();
    } else if (in->boiler_temp_dc > TEMP_COOL_DONE) {
        m.closing = 1;
        if (m.state != ST_COOLING) {   /* 이미 식히는 중이면 이어 간다 (12.9) */
            enter_state(ST_COOLING);
        }
    } else {
        start_close_rinse(in);
    }
}

/* 켜지는 주기와 고장 정지가 해제되는 주기에 유닛을 원위치로 보내기 시작한다 (5장). */
static void start_homing(const ctrl_in_t *in)
{
    m.homing = !in->unit_at_home && !jam_fault;
}

static void turn_on(const ctrl_in_t *in)
{
    turn_off();
    if (stop_fault) {   /* 나머지는 해제할 때 정한다 (2.2) */
        enter_state(ST_FAULT);
        m.rinse_undecided = 1;
        return;
    }
    start_homing(in);
    m.rinse_due = in->boiler_temp_dc < TEMP_RINSE_SKIP;
    if (descale.stage != DESCALE_NONE) {   /* 온도와 상관없이 석회 제거부터 (17.11) */
        resume_descale();
        return;
    }
    enter_state(in->boiler_temp_dc > TEMP_COOL_DONE ? ST_COOLING : ST_PREHEAT);   /* 9.2 */
    m.heater = in->boiler_temp_dc < TEMP_READY;   /* 3.3 */
}

/* C나 F의 유량을 처음부터 잰다 (4.3, 6.10). */
static void start_volume(void)
{
    m.volume = 0;
    m.no_flow_cycles = 0;
}

static void enter_stage(stage_t stage)
{
    m.stage = stage;
    m.stage_cycles = 0;
    if (stage == STAGE_BREW) {
        start_volume();
    }
}

/* 정지 고장 (6.20) */
static void start_stop_fault(int32_t code)
{
    stop_fault = code;
    if (m.closing) {
        turn_off();
        return;
    }
    abandon_drink();
    enter_state(ST_FAULT);
    m.homing = 0;
    m.clean_reserved = 0;
    m.hint_cycles = 0;
    m.bad_temp_cycles = 0;
}

/* 걸림 고장이 난 주기의 상태를 정한다 (6.27). 하던 일을 취소했으면 1 */
static int32_t apply_jam(const ctrl_in_t *in)
{
    m.homing = 0;
    if (m.closing || (making_drink() && m.off_reserved)) {
        turn_off();
        return 1;
    }
    if (making_drink() || m.state == ST_RINSE || m.state == ST_RINSE_WAIT) {
        abandon_drink();
        enter_idle_or_cool(in);
        return 1;
    }
    return 0;
}

/* 온도 이상이 이어졌으면 고장 번호를 돌려준다 (6.19). */
static int32_t check_temp(int32_t temp)
{
    if (temp >= FAULT_TEMP_MIN && temp <= FAULT_TEMP_HOT) {
        m.bad_temp_cycles = 0;
        return FAULT_NONE;
    }
    if (++m.bad_temp_cycles < FAULT_TEMP_CYCLES) {
        return FAULT_NONE;
    }
    return temp < FAULT_TEMP_MIN || temp > FAULT_TEMP_MAX ? FAULT_SENSOR : FAULT_OVERHEAT;
}

/* 직전 주기에 펌프를 켰으면 유량을 더하고 급수 이상을 본다 (4.3, 6.1). */
static int32_t check_flow(const ctrl_in_t *in)
{
    if (!m.pump) {
        return FAULT_NONE;
    }
    if (in->flow_dml != 0) {
        m.no_flow_cycles = 0;
        if (m.state != ST_COOLING) {   /* 식히는 물은 양을 재지 않으며 끝이 없다 */
            m.volume += in->flow_dml;
        }
        return FAULT_NONE;
    }
    m.no_flow_cycles++;
    /* 물통이 빠졌으면 고장이 아니라 각 상태에서 펌프를 멈춘다. 석회 제거는 물이 모자라도
     * 같다 (6.1.2) */
    if (!in->tank_present || (m.state == ST_DESCALE && water_low(in))) {
        return FAULT_NONE;
    }
    return m.no_flow_cycles >= FAULT_NO_FLOW_CYCLES
           ? FAULT_WATER : FAULT_NONE;
}

static int32_t unit_jammed(const ctrl_in_t *in)
{
    if (in->unit_at_home && in->unit_at_press) {                   /* 6.4 */
        return 1;
    }
    return m.move_cycles >= FAULT_MOVE_CYCLES &&                   /* 6.3 */
           !(m.move_target == MOTOR_PRESS ? in->unit_at_press : in->unit_at_home);
}

/* 번호 없이 끄는 경우 (6.7) */
static int32_t must_give_up(const ctrl_in_t *in)
{
    int32_t temp = in->boiler_temp_dc;

    return (m.state == ST_PREHEAT && temp < TEMP_READY &&          /* 6.6 */
            m.state_cycles >= FAULT_PREHEAT_CYCLES) ||
           ((m.state == ST_STEAM_HEAT || m.state == ST_MILK_HEAT) &&   /* 6.14 */
            temp < TEMP_STEAM && m.state_cycles >= FAULT_STEAM_HEAT_CYCLES) ||
           (cup_paused(in) && m.pause_cycles >= AUTO_OFF_CYCLES) ||  /* 13.4 */
           (descale_waiting(in) && m.descale_wait >= DESCALE_WAIT_CYCLES);  /* 17.13 */
}

/* 이상 감지 (6장). 이 때문에 상태가 바뀌어 이번 주기에 더 진행하면 안 되면 1 */
static int32_t check_faults(const ctrl_in_t *in)
{
    int32_t temp_fault = check_temp(in->boiler_temp_dc);
    int32_t flow_fault = check_flow(in);
    int32_t new_jam = !jam_fault && unit_jammed(in);

    if (new_jam) {
        jam_fault = 1;   /* 정지 고장이 겹쳐도 따로 기억한다 (6.26) */
    }
    if (temp_fault || flow_fault) {
        start_stop_fault(temp_fault ? temp_fault : flow_fault);
        return 1;
    }
    if (must_give_up(in)) {
        turn_off();
        return 1;
    }
    return new_jam && apply_jam(in);
}

/* fault_code에 표시된 고장을 해제할 수 있는지 (6.21) */
static int32_t clear_allowed(int32_t temp)
{
    if (stop_fault == FAULT_SENSOR) {
        return temp >= FAULT_TEMP_MIN && temp <= FAULT_TEMP_MAX;
    }
    if (stop_fault == FAULT_OVERHEAT) {
        return temp >= FAULT_TEMP_MIN && temp <= FAULT_HOT_CLEAR;
    }
    return 1;
}

/* 확인 버튼 (6.21, 6.27). 상태를 새로 정해 이번 주기에 더 진행하면 안 되면 1 */
static int32_t handle_ack(const ctrl_in_t *in)
{
    int32_t temp = in->boiler_temp_dc;

    if (!clear_allowed(temp)) {
        return 0;
    }
    if (stop_fault) {
        stop_fault = FAULT_NONE;
    } else {
        jam_fault = 0;
    }
    if (m.state == ST_OFF) {
        return 0;
    }
    start_homing(in);
    if (m.state == ST_FAULT) {
        if (m.rinse_undecided) {
            m.rinse_undecided = 0;
            m.rinse_due = temp < TEMP_RINSE_SKIP;
        }
        if (descale.stage != DESCALE_NONE) {
            resume_descale();
        } else if (m.off_reserved) {
            shut_down(in);
        } else {
            enter_idle_or_cool(in);
        }
    } else if (m.state == ST_READY && m.rinse_due) {
        enter_state(ST_PREHEAT);   /* 미뤄 둔 켤 때 헹굼을 한다 */
    } else {
        return 0;
    }
    if (m.state == ST_PREHEAT) {
        m.heater = temp < TEMP_READY;   /* 3.3 */
    }
    return 1;
}

/* 우유 단계까지 간 라떼가 끝났다 (14.7). 절전이면 E까지 끝난 때다. */
static void finish_latte(const ctrl_in_t *in)
{
    record_milk();
    if (m.off_reserved) {
        shut_down(in);
    } else {
        enter_idle_or_cool(in);
    }
}

static void start_milk(void)
{
    m.milk_due = 0;
    enter_state(ST_MILK_HEAT);
}

/* 4장이 끝났다. 취소되지 않은 라떼는 우유 단계로 이어 간다 (4.9). */
static void finish_cup(const ctrl_in_t *in)
{
    if (m.milk_due) {
        start_milk();
    } else if (m.return_last) {   /* 우유 단계는 이미 끝났다 */
        finish_latte(in);
    } else if (m.off_reserved) {
        shut_down(in);
    } else {
        enter_idle(in);
    }
}

/* 1잔이면 한 번, 2잔이면 쉬었다가 한 번 더 낸다 (14.4). */
static int32_t foam_cycles(void)
{
    return m.recipe->cups > 1 ? 2 * MILK_FOAM_CYCLES + MILK_REST_CYCLES : MILK_FOAM_CYCLES;
}

/* 이번 주기에 우유와 스팀 밸브를 여는지 */
static int32_t foaming(void)
{
    return m.state == ST_MILK_FOAM &&
           (m.state_cycles < MILK_FOAM_CYCLES ||
            m.state_cycles >= MILK_FOAM_CYCLES + MILK_REST_CYCLES);
}

/* 끝난 단계를 같은 주기에 다음 단계로 넘긴다. 새로 들어간 단계의 조건이
 * 이미 만족되어 있으면 그 단계도 바로 넘어간다 (4.2). 일시 정지 중에도 조건을
 * 보며, 출력만 write_outputs에서 막는다 (4.7). */
static void advance_cup(const ctrl_in_t *in)
{
    if (m.stage == STAGE_HOMING && in->unit_at_home) {
        /* 남은 가루가 있으면 한 번 올렸다 내린 뒤 간다 (5.5) */
        enter_stage(powder_left && !m.purged ? STAGE_PURGE : STAGE_GRIND);
    }
    if (m.stage == STAGE_PURGE && in->unit_at_press) {
        m.purged = 1;
        enter_stage(STAGE_HOMING);
    }
    if (m.stage == STAGE_GRIND && m.ground && m.stage_cycles >= m.grind_cycles) {
        enter_stage(STAGE_RAISE);
    }
    if (m.stage == STAGE_RAISE && in->unit_at_press) {
        enter_stage(STAGE_BREW);
    }
    if (m.stage == STAGE_BREW) {
        /* 물통이 빠진 음료는 취소하고 온수와 우유도 더하지 않는다. 올리는 동안 물통이
         * 빠졌으면 추출을 건너뛴다 (4.5) */
        if (!in->tank_present) {
            m.add_due = 0;
            m.milk_due = 0;
            enter_stage(STAGE_RELEASE);
        } else if (m.volume >= m.recipe->brew_volume) {
            enter_stage(STAGE_RELEASE);
        }
    }
    if (m.stage == STAGE_RELEASE && m.stage_cycles >= RELEASE_CYCLES) {
        /* 절전 라떼는 유닛을 압착 위치에 둔 채 우유부터 데운다. 순서는 이때 한 번만 정한다 */
        if (m.milk_due && in->power_save_sw) {
            m.return_last = 1;
            start_milk();
            return;
        }
        enter_stage(STAGE_RETURN);
        if (m.add_due) {
            m.add_due = 0;
            m.adding = 1;
            start_volume();
        }
    }
    /* F는 E와 따로 끝난다. 물통이 빠지면 F만 끝낸다 (4.5) */
    if (m.adding && (m.volume >= m.recipe->add_volume || !in->tank_present)) {
        m.adding = 0;
    }
    if (m.stage == STAGE_RETURN && in->unit_at_home) {
        count_cup();
        enter_stage(STAGE_ADD_ONLY);
    }
    if (m.stage == STAGE_ADD_ONLY && !m.adding) {   /* 둘 다 끝남 (4.9) */
        finish_cup(in);
    }
}

/* 우유 단계가 끝났다. 절전 라떼는 이제 유닛을 원위치로 돌리고, 그것까지 해야 끝난다. */
static void finish_milk(const ctrl_in_t *in)
{
    if (m.return_last) {
        enter_state(ST_CUP);
        enter_stage(STAGE_RETURN);
        advance_cup(in);
    } else {
        finish_latte(in);
    }
}

static void start_cup(const ctrl_in_t *in, order_t order)
{
    enter_state(ST_CUP);
    m.homing = 0;   /* 남은 복귀는 원위치 대기 단계가 이어받는다 (5.3) */
    m.recipe = order.recipe;
    m.drink = order.drink;
    m.strength = order.strength;
    m.add_due = order.drink == DRINK_AMERICANO;
    m.milk_due = order.drink == DRINK_LATTE;
    m.return_last = 0;
    m.adding = 0;   /* 고장으로 취소된 음료의 값이 남아 있을 수 있다 */
    m.purged = 0;
    enter_stage(STAGE_HOMING);
    advance_cup(in);
}

/* 준비에서 이번 주기의 눌림으로 만들 음료 (1.5, 10.5) */
static drink_t requested_drink(const ctrl_in_t *in, const pressed_t *pressed)
{
    if (!coffee_allowed(in)) {
        return DRINK_NONE;
    }
    if (pressed->espresso) {
        return DRINK_ESPRESSO;
    }
    if (pressed->americano && !americano_short(in)) {
        return DRINK_AMERICANO;
    }
    return pressed->latte && milk_allowed(in) ? DRINK_LATTE : DRINK_NONE;
}

/* 이번 주기의 눌림으로 새로 시작할 상태. 없으면 ST_OFF (2.5, 2.9, 9.6, 10.5).
 * 식히는 중의 세척 예약은 시작이 아니다 (13.1). */
static state_t requested_start(const ctrl_in_t *in, const pressed_t *pressed)
{
    if (m.state == ST_READY && in->boiler_temp_dc >= TEMP_READY_LOST) {
        if (requested_drink(in, pressed) != DRINK_NONE) {
            return ST_CUP;
        }
        if (pressed->hot_water && water_allowed(in)) {
            return ST_HOT_WATER;
        }
        if (pressed->steam) {
            return ST_STEAM_HEAT;
        }
        if (pressed->milk_clean && water_allowed(in)) {
            return ST_MILK_CLEAN;
        }
        if (pressed->descale && water_allowed(in)) {
            return ST_DESCALE;
        }
    } else if (m.state == ST_COOLING && !m.closing && pressed->steam) {
        return ST_STEAM_HEAT;
    }
    return ST_OFF;
}

/* 석회 제거를 진행한다 (17.5). 통 문제로 멈추는 것은 write_outputs에서 한다 (17.7). */
static void advance_descale(const ctrl_in_t *in)
{
    switch (descale.stage) {
    case DESCALE_NONE:
        break;
    case DESCALE_DOSE:
        if (descale.volume >= DESCALE_DOSE_VOLUME) {
            enter_descale_stage(DESCALE_SOAK);
        }
        break;
    case DESCALE_SOAK:
        if (descale.soak_cycles >= DESCALE_SOAK_CYCLES) {
            if (descale.round < DESCALE_ROUNDS) {
                descale.round++;
                enter_descale_stage(DESCALE_DOSE);
            } else {
                enter_descale_stage(DESCALE_REFILL);
            }
        }
        break;
    case DESCALE_REFILL:
        if (new_water_ready(in)) {
            enter_descale_stage(DESCALE_FLUSH);
        }
        break;
    case DESCALE_FLUSH:
        if (descale.volume >= DESCALE_FLUSH_VOLUME) {   /* 17.9 */
            enter_descale_stage(DESCALE_NONE);
            pumped_volume = 0;
            enter_idle_or_cool(in);
        }
        break;
    }
}

/* 받지 않는 상태에서 눌린 버튼은 그냥 버려진다 (1.4, 2.9). */
static void advance_state(const ctrl_in_t *in, const pressed_t *pressed)
{
    int32_t temp = in->boiler_temp_dc;
    state_t start = requested_start(in, pressed);

    if (in->unit_at_home) {
        m.homing = 0;
    }
    switch (m.state) {
    case ST_OFF:
    case ST_FAULT:
        break;
    case ST_PREHEAT:
        if (temp >= TEMP_READY) {
            enter_state(!m.rinse_due || jam_fault ? ST_READY :
                        rinse_allowed(in) ? ST_RINSE : ST_RINSE_WAIT);
        }
        break;
    case ST_READY:
        if (temp < TEMP_READY_LOST) {
            enter_state(ST_PREHEAT);
        } else if (start == ST_CUP) {
            order_t order = { requested_drink(in, pressed), selected_recipe(in), 0 };
            start_cup(in, order);
        } else if (start == ST_DESCALE) {
            start_descale();
        } else if (start != ST_OFF) {
            enter_state(start);
        } else if (pressed->americano && americano_short(in) && !jam_fault) {   /* 10.13 */
            m.hint_cycles = WATER_HINT_CYCLES;
            m.hint_ml = selected_recipe(in)->americano_ml;
        }
        break;
    case ST_CUP:
        advance_cup(in);
        break;
    case ST_MILK_HEAT:
        if (temp >= TEMP_STEAM) {
            if (in->milk_present && in->tray_present) {
                enter_state(ST_MILK_FOAM);
                m.foamed = 1;
            } else {
                finish_milk(in);   /* 에스프레소만 남는다 (14.5) */
            }
        }
        break;
    case ST_MILK_FOAM:
        if (m.state_cycles >= foam_cycles() || !in->milk_present || !in->tray_present) {
            finish_milk(in);
        }
        break;
    case ST_MILK_CLEAN:
        if (m.state_cycles >= MILK_CLEAN_CYCLES) {   /* 통이 함께 빠져도 다 씻은 것 (15.5) */
            clear_milk();
            enter_idle(in);
        } else if (!in->tank_present || !in->tray_present) {   /* 15.4 */
            enter_idle(in);
        }
        break;
    case ST_HOT_WATER:
        if (pressed->hot_water || m.volume >= HOT_WATER_VOLUME ||
            !in->tank_present || !in->tray_present) {   /* 7.6 */
            enter_idle(in);
        }
        break;
    case ST_STEAM_HEAT:
        if (pressed->steam) {   /* 온도 도달과 겹치면 취소가 우선 (8.2) */
            enter_idle_or_cool(in);
        } else if (temp >= TEMP_STEAM) {
            enter_state(ST_STEAM_READY);
        }
        break;
    case ST_STEAM_READY:
        if (pressed->steam) {   /* 제한 시간과 겹치면 분출이 우선 (8.2) */
            enter_state(ST_STEAM_ON);
        } else if (m.state_cycles >= STEAM_READY_CYCLES) {
            enter_idle_or_cool(in);
        }
        break;
    case ST_STEAM_ON:
        if (pressed->steam || m.state_cycles >= STEAM_ON_CYCLES) {
            enter_idle_or_cool(in);
        }
        break;
    case ST_COOLING:
        if (start != ST_OFF) {   /* 9.6 */
            enter_state(start);
            break;
        }
        if (pressed->milk_clean && !m.closing) {   /* 온도보다 먼저 본다 (9.6) */
            m.clean_reserved = 1;
        }
        if (temp <= TEMP_COOL_DONE) {
            if (m.closing) {
                start_close_rinse(in);
            } else {
                enter_idle(in);
            }
        }
        break;
    case ST_RINSE_WAIT:
        if (rinse_allowed(in)) {
            enter_state(ST_RINSE);
        }
        break;
    case ST_RINSE:
        if (m.volume >= RINSE_VOLUME) {
            m.rinse_due = 0;
            if (m.closing) {
                turn_off();
            } else {
                enter_idle(in);
            }
        } else if (!in->tank_present || !in->tray_present) {   /* 12.5 */
            enter_state(m.closing ? ST_CLOSE_WAIT : ST_RINSE_WAIT);
        }
        break;
    case ST_DESCALE:
        advance_descale(in);
        break;
    case ST_CLOSE_WAIT:
        if (m.state_cycles >= CLOSE_WAIT_CYCLES) {   /* 막힘이 풀린 주기여도 끈다 */
            turn_off();
        } else if (rinse_allowed(in)) {
            enter_state(ST_RINSE);
        }
        break;
    }
}

/* 식히는 물을 통 상태에 따라 멈추고 다시 흘린다 (9.8). */
static void update_cooling(const ctrl_in_t *in)
{
    if (!water_allowed(in)) {
        m.cool_blocked = 1;
        m.cool_clear_cycles = 0;
    } else if (m.cool_blocked && ++m.cool_clear_cycles >= COOL_RESUME_CYCLES) {
        m.cool_blocked = 0;
        m.no_flow_cycles = 0;
    }
}

/* on_below 미만이면 켜고 off_at 이상이면 끈다. 그 사이면 직전 요구를 유지한다. */
static void regulate(int32_t temp, int32_t on_below, int32_t off_at)
{
    if (temp >= off_at) {
        m.heater = 0;
    } else if (temp < on_below) {
        m.heater = 1;
    }
}

/* 히터 요구를 정한다 (3장). 절전에 따라 끄는 것은 write_outputs에서 한다. */
static void update_heater(int32_t temp)
{
    if (m.state == ST_OFF || m.state == ST_FAULT || m.state == ST_COOLING || m.closing) {
        m.heater = 0;
    } else if (m.state == ST_DESCALE) {
        regulate(temp, TEMP_DESCALE_ON, TEMP_DESCALE);
    } else if (m.state == ST_STEAM_HEAT || m.state == ST_MILK_HEAT) {
        regulate(temp, TEMP_STEAM, TEMP_STEAM);
    } else if (m.state == ST_STEAM_READY || m.state == ST_STEAM_ON ||
               m.state == ST_MILK_FOAM) {
        regulate(temp, TEMP_STEAM_HOLD, TEMP_STEAM);
    } else {
        regulate(temp, TEMP_HEATER_ON, TEMP_READY);
    }
}

static int32_t valid_strength(int32_t strength)
{
    return strength < 1 || strength > 3 ? STRENGTH_DEFAULT : strength;
}

/* 1잔은 예약한 농도나, 예약이 아니면 분쇄가 시작되는 순간의 다이얼로 정한다 (4.8). */
static int32_t grind_time(int32_t dial)
{
    if (m.recipe->cups > 1) {
        return GRIND_CYCLES_2CUP;
    }
    return grind_by_strength[(m.strength ? m.strength : valid_strength(dial)) - 1];
}

/* 이번 주기에 커피 예약을 어떻게 할지 (18.5, 18.6) */
typedef struct {
    int32_t turn;       /* 차례가 왔음 */
    int32_t skip;       /* 만들 수 없어 지울 맨 앞 라떼의 수 */
    int32_t blocked;    /* 라떼를 지우고 남은 첫 예약이 막힘 */
    int32_t start;      /* 그 첫 예약을 시작함 */
} queue_plan_t;

/* waiting: 직전 주기에 예약 대기를 표시했음 */
static queue_plan_t plan_queue(const ctrl_in_t *in, int32_t waiting)
{
    queue_plan_t plan = { 0, 0, 0, 0 };
    int32_t ready = waiting && m.state == ST_READY && in->boiler_temp_dc >= TEMP_READY_LOST;
    int32_t due;

    if (m.queued == 0) {
        return plan;
    }
    plan.turn = m.queue_turn || (ready && m.queue_wait_cycles >= QUEUE_DELAY_CYCLES);
    /* 차례에 물이 모자라 기다렸으면 물을 채운 주기에 바로 만든다. 5초를 새로 세는 것은
     * 물받이와 찌꺼기통을 만졌을 때뿐이다 (bugs/10.md로 18.6을 바꿈) */
    due = ready && (m.queue_clear_cycles >= QUEUE_DELAY_CYCLES ||
                    (m.queue_held && m.queue_settle_cycles >= QUEUE_DELAY_CYCLES)) &&
          !order_blocked(in, &m.queue[0]);
    while (due && plan.skip < m.queued && m.queue[plan.skip].drink == DRINK_LATTE &&
           !milk_allowed(in)) {
        plan.skip++;
    }
    if (plan.skip < m.queued) {
        plan.blocked = order_blocked(in, &m.queue[plan.skip]);
        plan.start = due && !plan.blocked;
    }
    return plan;
}

/* 이번 주기의 눌림 중 예약할 커피를 고른다 (18.1, 18.2, 18.7). */
static drink_t requested_order(const pressed_t *pressed, int32_t waiting)
{
    int32_t open = (making_drink() && !m.off_reserved) || (waiting && m.state != ST_COOLING);

    if (!open || m.queued >= QUEUE_MAX) {
        return DRINK_NONE;
    }
    return pressed->espresso ? DRINK_ESPRESSO :
           pressed->americano ? DRINK_AMERICANO :
           pressed->latte ? DRINK_LATTE : DRINK_NONE;
}

/* 예약 대기에서 받지 않는 눌림을 버린다. 우유 세척은 받는다 (18.7). */
static void filter_waiting(const queue_plan_t *plan, pressed_t *pressed)
{
    pressed->espresso = 0;
    pressed->americano = 0;
    pressed->latte = 0;
    if (!plan->turn || !plan->blocked) {
        pressed->hot_water = 0;
        pressed->steam = 0;
    }
}

/* 맨 앞의 예약 n건을 뺀다. */
static void drop_orders(int32_t n)
{
    int32_t i;

    m.queued -= n;
    for (i = 0; i < m.queued; i++) {
        m.queue[i] = m.queue[i + n];
    }
}

/* 눌린 커피를 예약하고, 차례가 된 예약을 시작하거나 막힌 시간을 잰다. 시작했으면 1 */
static int32_t serve_queue(const ctrl_in_t *in, drink_t wanted, int32_t waiting)
{
    queue_plan_t plan;

    if (stop_fault || jam_fault) {   /* 18.10 */
        return 0;
    }
    if (wanted != DRINK_NONE) {
        order_t order = { wanted, selected_recipe(in), valid_strength(in->strength) };
        m.queue[m.queued++] = order;
    }
    plan = plan_queue(in, waiting);
    m.queue_turn = plan.turn;
    drop_orders(plan.skip);
    if (plan.start) {
        order_t order = m.queue[0];
        drop_orders(1);
        m.queue_turn = 0;
        m.queue_held = 0;
        m.queue_block_cycles = 0;
        start_cup(in, order);
        return 1;
    }
    if (!plan.turn || !plan.blocked) {
        m.queue_block_cycles = 0;
    } else if (m.queue_block_cycles >= QUEUE_BLOCK_CYCLES) {
        m.queued = 0;
    } else {
        m.queue_block_cycles++;
        m.queue_held = 1;
    }
    return 0;
}

/* 이번 주기에 표시한 예약 대기를 센다 (18.5, 18.6). */
static void count_queue(const ctrl_in_t *in)
{
    if (m.queued == 0 || stop_fault || jam_fault) {
        m.queue_turn = 0;
        m.queue_held = 0;
        m.queue_block_cycles = 0;
    }
    if (!queue_waiting() || m.state == ST_COOLING) {
        m.queue_wait_cycles = 0;
        m.queue_clear_cycles = 0;
        m.queue_settle_cycles = 0;
        return;
    }
    if (m.queue_wait_cycles < QUEUE_DELAY_CYCLES) {
        m.queue_wait_cycles++;
    }
    if (order_blocked(in, &m.queue[0])) {
        m.queue_clear_cycles = 0;
    } else if (m.queue_clear_cycles < QUEUE_DELAY_CYCLES) {
        m.queue_clear_cycles++;
    }
    if (coffee_bins_bad(in)) {
        m.queue_settle_cycles = 0;
    } else if (m.queue_settle_cycles < QUEUE_DELAY_CYCLES) {
        m.queue_settle_cycles++;
    }
}

static void handle_power(const ctrl_in_t *in)
{
    if (m.state == ST_DESCALE && !jam_fault) {   /* 고장이 떠 있을 때만 끈다 (17.12) */
        return;
    }
    if (m.state == ST_MILK_CLEAN && m.state_cycles >= MILK_CLEAN_CYCLES) {
        clear_milk();   /* 15초를 이미 다 흘렸으면 씻은 것이다 (15.5) */
    }
    if (making_drink()) {
        m.off_reserved = 1;
        m.queued = 0;   /* 18.9 */
    } else if (!m.closing) {
        shut_down(in);
    } else if (m.state == ST_COOLING) {   /* 그 밖의 끄기 절차 중에는 무시한다 (12.10) */
        turn_off();
    }
}

/* 쓰지 않은 시간과 일시 정지한 시간을 센다 (13장). */
static void count_idle(int32_t paused)
{
    switch (m.state) {
    case ST_CUP:
    case ST_MILK_HEAT:
    case ST_MILK_FOAM:
    case ST_MILK_CLEAN:
    case ST_HOT_WATER:
    case ST_STEAM_HEAT:
    case ST_STEAM_READY:
    case ST_STEAM_ON:
    case ST_DESCALE:
        m.idle_started = 1;
        m.idle_cycles = 0;
        break;
    case ST_FAULT:        /* 해제된 주기부터 새로 센다 (13.3) */
        m.idle_cycles = 0;
        break;
    case ST_RINSE_WAIT:   /* 자동으로 꺼지지 않는 대기 (12.6) */
        break;
    default:
        if (m.state == ST_READY) {
            m.idle_started = 1;
        }
        if (m.idle_started && m.idle_cycles < AUTO_OFF_CYCLES) {
            m.idle_cycles++;
        }
        break;
    }
    m.pause_cycles = paused ? m.pause_cycles + 1 : 0;
}

/* 유닛을 보낼 목표. 없으면 MOTOR_STOP */
static int32_t unit_target(const ctrl_in_t *in)
{
    if (jam_fault || cup_paused(in)) {
        return MOTOR_STOP;
    }
    if (m.homing) {
        return MOTOR_HOME;
    }
    if (m.state == ST_RINSE_WAIT || m.state == ST_CLOSE_WAIT) {
        return in->unit_at_home ? MOTOR_STOP : MOTOR_HOME;
    }
    if (m.state == ST_CUP) {
        if (m.stage == STAGE_RAISE || m.stage == STAGE_PURGE) {
            return MOTOR_PRESS;
        }
        if (m.stage == STAGE_HOMING || m.stage == STAGE_RETURN) {
            return MOTOR_HOME;
        }
    }
    return MOTOR_STOP;
}

/* 이번 주기에 출력한 석회 제거 단계를 센다. */
static void count_descale(const ctrl_in_t *in)
{
    if (descale.stage == DESCALE_SOAK) {
        descale.soak_cycles++;
    }
    m.descale_wait = descale_waiting(in) ? m.descale_wait + 1 : 0;
    if (descale.stage == DESCALE_REFILL && !in->tank_present) {
        m.tank_removed = 1;
    }
    if (!m.pump) {
        m.no_flow_cycles = 0;   /* 다시 켤 때 0부터 센다 (17.6) */
    }
}

/* 석회 제거 버튼을 준비에서 눌러 3초를 채웠으면 1. 채운 주기에 시작하지 못해도 다시
 * 눌러야 한다 (17.4). 예약 대기에서는 세지 않는다 (18.7). canceled: 같은 주기에 전원이나 확인 버튼이 눌림 */
static int32_t descale_held(int32_t button, int32_t canceled)
{
    if (!button || canceled || m.state != ST_READY || queue_waiting()) {
        m.descale_hold = 0;
    } else if (!prev_descale || m.descale_hold > 0) {
        m.descale_hold++;
    }
    if (m.descale_hold < DESCALE_HOLD_CYCLES) {
        return 0;
    }
    m.descale_hold = 0;
    return 1;
}

/* 멈춰 있던 그라인더나 모터를 이번 주기에 돌리기 시작해도 되는지 (16.3) */
static int32_t start_allowed(const ctrl_in_t *in)
{
    return !in->power_save_sw || heater_rest_cycles >= HEATER_REST_CYCLES;
}

/* 목표로 모터를 돌리고, 제때 못 가면 되뺐다가 다시 보낸다 (6.3). 절전 대기 중에는
 * 돌리지 않으며 움직인 시간으로도 세지 않는다 (16.3). */
static int32_t drive_motor(const ctrl_in_t *in)
{
    int32_t target = unit_target(in);
    int32_t backing;

    if (target != m.move_target) {
        m.move_target = target;
        m.move_cycles = 0;
    }
    m.moving = target != MOTOR_STOP && (m.moving || start_allowed(in));
    if (!m.moving) {
        return MOTOR_STOP;
    }
    backing = m.move_cycles % MOVE_TRY_CYCLES >= MOVE_CYCLES;
    m.move_cycles++;
    if (!backing) {
        return target;
    }
    /* 반대쪽 끝에 있으면 더 뺄 곳이 없다 (6.3.3) */
    if (target == MOTOR_PRESS) {
        return in->unit_at_home ? MOTOR_STOP : MOTOR_HOME;
    }
    return in->unit_at_press ? MOTOR_STOP : MOTOR_PRESS;
}

/* 켜 둔 부하의 소비 전력 합계 (16.7) */
static int32_t total_load(const ctrl_out_t *out)
{
    return (out->heater_on ? LOAD_HEATER_W : 0) +
           (out->grinder_on ? LOAD_GRINDER_W : 0) +
           (out->unit_motor != MOTOR_STOP ? LOAD_MOTOR_W : 0) +
           (out->pump_on ? LOAD_PUMP_W : 0);
}

/* 상태에서 출력을 만들고, 출력한 주기 수를 센다. */
static void write_outputs(const ctrl_in_t *in, ctrl_out_t *out)
{
    int32_t on = m.state != ST_OFF;
    int32_t cup = m.state == ST_CUP;
    int32_t paused = cup_paused(in);
    int32_t grinding = cup && !paused && m.stage == STAGE_GRIND;   /* 절전 대기도 넣는다 */

    out->machine_state = display[m.state].machine;
    out->service_state = display[m.state].service;
    out->grinder_on = grinding && (m.grinder || start_allowed(in));
    out->unit_motor = drive_motor(in);
    /* 절전이면 그라인더나 유닛을 돌리거나 돌리려고 기다리는 동안 히터를 끈다 (16.2) */
    out->heater_on = m.heater && !(in->power_save_sw &&
                                   (grinding || m.move_target != MOTOR_STOP));
    out->rinse_active = m.state == ST_RINSE;
    out->valve_brew = out->rinse_active ||
                      (cup && !paused && m.stage == STAGE_BREW);
    out->valve_hot_water = m.state == ST_HOT_WATER || m.state == ST_MILK_CLEAN ||
                           (cup && !paused && m.adding) ||
                           (descale_unfinished() && water_allowed(in)) ||
                           (m.state == ST_COOLING && !m.cool_blocked);
    out->valve_steam = m.state == ST_STEAM_ON || foaming();
    out->valve_milk = m.state == ST_MILK_CLEAN || foaming();
    out->pump_on = out->valve_brew || out->valve_hot_water;
    if (in->tank_level_ml >= m.hint_ml) {
        m.hint_cycles = 0;
    }
    out->need_water = on && (water_low(in) || m.hint_cycles > 0 ||
                             (queue_waiting() && order_short(in, &m.queue[0])));   /* 18.6 */
    out->need_tray = on && tray_bad(in);
    out->need_grounds = on && grounds_cups >= GROUNDS_FULL_CUPS;
    out->need_milk_clean = on && milk_clean_needed();
    out->drink_type = cup && m.drink != DRINK_LATTE ? (int32_t)m.drink : 0;
    out->latte_active = making_latte();
    out->milk_state = display[m.state].milk;
    out->need_descale = on && pumped_volume >= DESCALE_DUE_VOLUME;
    out->descale_state = m.state == ST_DESCALE ? (int32_t)descale.stage : 0;
    out->queue_count = m.queued;
    out->load_w = total_load(out);
    out->fault_code = stop_fault ? stop_fault : jam_fault ? FAULT_JAM : FAULT_NONE;

    if (m.hint_cycles > 0) {
        m.hint_cycles--;
    }
    if (out->grinder_on && !m.ground) {
        m.ground = 1;
        m.coffee_made = 1;
        m.grind_cycles = grind_time(in->strength);
    }
    m.grinder = out->grinder_on;
    m.motor = out->unit_motor;
    if (out->heater_on) {
        heater_rest_cycles = 0;
    } else if (heater_rest_cycles < HEATER_REST_CYCLES) {
        heater_rest_cycles++;
    }
    m.pump = out->pump_on;
    if (m.state_cycles < INT32_MAX) {   /* 준비와 식히는 중은 끝없이 이어질 수 있다 */
        m.state_cycles++;
    }
    if (m.stage == STAGE_GRIND ? out->grinder_on : cup && (!paused || m.stage == STAGE_RELEASE)) {
        m.stage_cycles++;
    }
    if (paused) {
        m.no_flow_cycles = 0;   /* 이어서 진행할 때 0부터 다시 센다 (4.7) */
    }
    if (m.state == ST_DESCALE) {
        count_descale(in);
    }
    count_queue(in);
    if (on) {
        count_idle(paused);
    }
}

void ctrl_init(void)
{
    turn_off();
    grounds_cups = 0;    /* turn_off가 바꿀 수 있는 기록은 그 뒤에 지운다 (10.11, 5.5) */
    powder_left = 0;
    stop_fault = FAULT_NONE;
    jam_fault = 0;
    grounds_out_cycles = 0;
    heater_rest_cycles = HEATER_REST_CYCLES;
    clear_milk();
    enter_descale_stage(DESCALE_NONE);
    pumped_volume = 0;
    prev_power = 1;      /* 전원이 들어올 때 눌려 있던 버튼은 무시한다 (1.3) */
    prev_espresso = 1;
    prev_americano = 1;
    prev_hot_water = 1;
    prev_steam = 1;
    prev_ack = 1;
    prev_latte = 1;
    prev_milk_clean = 1;
    prev_descale = 1;
    prev_cancel = 1;
}

void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    static const pressed_t none = { 0, 0, 0, 0, 0, 0, 0 };
    int32_t power_pressed = in->btn_power && !prev_power;
    int32_t ack_pressed = in->btn_ack && !prev_ack && (stop_fault || jam_fault);
    int32_t came_home = m.motor == MOTOR_HOME && in->unit_at_home;
    int32_t cancel_pressed = in->btn_cancel && !prev_cancel && m.queued > 0;   /* 18.8 */
    int32_t waiting;       /* 직전 주기에 예약 대기를 표시했음 */
    queue_plan_t plan;
    drink_t wanted;        /* 예약할 커피 */
    int32_t settled = 0;   /* 이번 주기의 상태가 정해져 더 진행하지 않음 (1.6) */
    pressed_t pressed;

    pressed.espresso = in->btn_espresso && !prev_espresso;
    pressed.americano = in->btn_americano && !prev_americano;
    pressed.latte = in->btn_latte && !prev_latte;
    pressed.hot_water = in->btn_hot_water && !prev_hot_water;
    pressed.steam = in->btn_steam && !prev_steam;
    pressed.milk_clean = in->btn_milk_clean && !prev_milk_clean;
    if (power_pressed) {
        ack_pressed = 0;
    }
    pressed.descale = descale_held(in->btn_descale, power_pressed || ack_pressed);
    if (power_pressed || ack_pressed || cancel_pressed) {   /* 함께 눌린 버튼은 버린다 (1.5, 18.8) */
        pressed = none;
    }
    if (cancel_pressed) {
        m.queued = 0;
    }

    prev_power = in->btn_power;
    prev_espresso = in->btn_espresso;
    prev_americano = in->btn_americano;
    prev_hot_water = in->btn_hot_water;
    prev_steam = in->btn_steam;
    prev_ack = in->btn_ack;
    prev_latte = in->btn_latte;
    prev_milk_clean = in->btn_milk_clean;
    prev_descale = in->btn_descale;
    prev_cancel = in->btn_cancel;

    update_grounds(in->grounds_present);
    if (milk_left && milk_left_cycles <= MILK_DIRTY_CYCLES) {   /* 꺼져 있어도 센다 (15.8) */
        milk_left_cycles++;
    }
    if (m.pump) {   /* 이번 주기에 상태가 바뀌거나 꺼져도 더한다 (17.1, 17.6) */
        if (pumped_volume < DESCALE_DUE_VOLUME) {
            pumped_volume += in->flow_dml;
        }
        if (m.state == ST_DESCALE) {
            descale.volume += in->flow_dml;
        }
    }
    waiting = queue_waiting();
    plan = plan_queue(in, waiting);
    wanted = requested_order(&pressed, waiting);
    if (wanted != DRINK_NONE || plan.start) {   /* 다른 눌림은 버린다 (18.7) */
        pressed = none;
    } else if (waiting) {
        filter_waiting(&plan, &pressed);
    }
    if (power_pressed) {
        if (m.state == ST_OFF) {
            turn_on(in);
            settled = 1;   /* 2.2, 9.3 */
        } else {
            handle_power(in);
        }
    } else if (m.idle_cycles >= AUTO_OFF_CYCLES && !m.closing &&
               m.state != ST_RINSE_WAIT && !plan.start &&
               requested_start(in, &pressed) == ST_OFF) {   /* 13.1 */
        pressed = none;   /* 전원 버튼처럼 같은 주기의 다른 눌림은 버린다 */
        wanted = DRINK_NONE;
        ack_pressed = 0;
        handle_power(in);
    }
    if (ack_pressed) {
        settled = handle_ack(in);
    }
    if (m.state != ST_OFF && m.state != ST_FAULT && check_faults(in)) {
        settled = 1;
    }
    if (came_home) {   /* 남은 가루는 원위치로 돌아오며 떨어진다 (5.5) */
        powder_left = 0;
    }
    if (!settled && !serve_queue(in, wanted, waiting)) {
        advance_state(in, &pressed);
    }
    if (m.state == ST_COOLING) {
        update_cooling(in);
    }
    update_heater(in->boiler_temp_dc);
    write_outputs(in, out);
}

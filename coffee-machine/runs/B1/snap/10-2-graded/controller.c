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
#define MILK_HEAT_LIMIT_CYCLES  3000 /* 5분: 우유용 데우기의 한도 (5.8). 실제 기기에서 확인할 것 (11장) */
#define MILK_FOAM_CYCLES        200  /* 20초: 우유 거품 한 번 */
#define MILK_FOAM_REST_CYCLES   30   /* 3초: 2잔의 두 거품 사이에 쉬는 시간 */
#define MILK_CLEAN_CYCLES       150  /* 15초: 우유 세척 (5.9) */
#define MILK_CLEAN_DUE_CYCLES   6000 /* 10분: 라떼가 끝나고 이만큼 안 씻으면 라떼를 막는다 (5.10) */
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

/* 고장 기준 (7.1~7.3) */
#define FAULT_SENSOR_LOW_DC     0    /* 이하이면 온도 센서 고장 */
#define FAULT_SENSOR_HIGH_DC    1600 /* 초과이면 온도 센서 고장 */
#define FAULT_OVERHEAT_DC       1450 /* 초과이면 과열 */
#define FAULT_OVERHEAT_CLEAR_DC 1300 /* 과열은 이하로 식어야 확인 버튼으로 풀린다 */
#define FAULT_NO_FLOW_CYCLES    30   /* 3초: 펌프를 돌리는데 물이 전혀 안 흐름 */
#define UNIT_MOVE_CYCLES        80   /* 8초: 이 안에 목표 위치에 가야 한다 */
#define UNIT_BACK_CYCLES        10   /* 1초: 못 가면 반대쪽으로 빼는 시간 */
#define UNIT_MAX_RETRIES        2    /* 뺐다가 다시 보내는 횟수 */

/* 물이 너무 느릴 때의 제한 (7.8). 고장이 아니다. 실제 기기에서 확인할 것 (11장) */
#define SLOW_BREW_CYCLES        600  /* 60초, 한 잔 기준 */
#define SLOW_AMERICANO_WATER_CYCLES 1800 /* 180초, 한 잔 기준 */
#define SLOW_HOT_WATER_CYCLES   3000 /* 300초 */
#define SLOW_RINSE_CYCLES       450  /* 45초 */

/* 석회 제거 (13장) */
#define DESCALE_DUE_DML         500000 /* 50L: 이만큼 내보냈으면 표시를 켠다 */
#define DESCALE_HOLD_CYCLES     30   /* 3초: 버튼을 이만큼 누르고 있으면 시작 */
#define DESCALE_POUR_DML        1000 /* 100mL: 한 번에 내보내는 세정액 */
#define DESCALE_SOAK_CYCLES     3000 /* 5분: 담가 두기 */
#define DESCALE_ROUNDS          4    /* 내보내기와 담가 두기를 되풀이하는 횟수 */
#define DESCALE_RINSE_DML       3000 /* 300mL: 새 물로 헹구기 */
#define TEMP_DESCALE_DC         600  /* 석회 제거 중: 이상이면 히터 끔 */
#define TEMP_DESCALE_REHEAT_DC  580  /* 석회 제거 중: 미만이면 히터 다시 켬 */

/* 음료 예약 (14장) */
#define QUEUE_MAX               2    /* 만드는 음료를 빼고 두 건 */
#define QUEUE_GAP_CYCLES        50   /* 5초: 앞의 음료가 끝나고 컵을 바꾸는 시간 */
#define QUEUE_BLOCK_LIMIT_CYCLES 1800 /* 3분: 차례가 되고도 이만큼 막혀 있으면 모두 지운다 */

/* 전력 (12장). 정격 W */
#define HEATER_W                1300
#define GRINDER_W               250
#define UNIT_MOTOR_W            200
#define PUMP_W                  60
#define POWER_SAVE_LIMIT_W      1400 /* 절전일 때의 합계 한도 */
#define HEATER_OFF_WAIT_CYCLES  10   /* 1초: 절전에서 히터가 꺼지고 이만큼 지나야 모터를 켠다 */

/* 절전에서는 히터를 그라인더나 유닛 모터와 함께 켜지 않는 것만으로 한도를 지킨다.
 * 정격이 바뀌어 이것이 깨지면 컴파일되지 않게 한다. */
typedef char power_save_limit_check[
    (HEATER_W + PUMP_W <= POWER_SAVE_LIMIT_W &&
     GRINDER_W + UNIT_MOTOR_W + PUMP_W <= POWER_SAVE_LIMIT_W) ? 1 : -1];

typedef enum {
    ST_OFF, ST_PREHEAT, ST_READY, ST_BREW,
    ST_HOT_WATER, ST_STEAM_HEAT, ST_STEAM_READY, ST_STEAM, ST_COOL,
    ST_MILK_CLEAN,                                    /* 우유 세척 (5.9) */
    ST_START_RINSE_WAIT, ST_START_RINSE,              /* 켤 때 헹굼 대기, 켤 때 헹굼 */
    ST_OFF_COOL, ST_OFF_RINSE_WAIT, ST_OFF_RINSE,     /* 끄는 중 (6.1) */
    /* 석회 제거 중 (13장): 세정액 내보내기, 담가 두기, 새 물 기다리기, 새 물로 헹구기 */
    ST_DESCALE_POUR, ST_DESCALE_SOAK, ST_DESCALE_WAIT, ST_DESCALE_RINSE,
    ST_FAULT                                          /* 정지 고장으로 모두 멈춤 (7.4) */
} state_t;
/* fault_code. 1~3은 정지 고장이다. */
enum { FAULT_NONE = 0, FAULT_SENSOR = 1, FAULT_OVERHEAT = 2, FAULT_WATER = 3, FAULT_UNIT_JAM = 4 };
enum { MOTOR_STOP = 0, MOTOR_PRESS = 1, MOTOR_HOME = 2 };

typedef enum {
    BREW_WAIT_UNIT,          /* 유닛 정리가 끝나 원위치에 오기를 기다림 */
    BREW_GRIND, BREW_PRESS, BREW_EXTRACT, BREW_RELEASE,
    BREW_RETURN,             /* 유닛 복귀. 아메리카노는 온수 더하기도 함께 한다 (5.1 ⑤, ⑥) */
    BREW_MILK_HEAT, BREW_MILK_FOAM /* 라떼의 우유 단계 (5.8) */
} brew_step_t;

typedef enum { DRINK_ESPRESSO, DRINK_AMERICANO, DRINK_LATTE } drink_t;

/* 음료 예약 한 건. 잔 수와 농도는 버튼을 누른 때의 값이다 (14.2) */
typedef struct {
    drink_t drink;
    int32_t cups;
    int32_t strength;        /* 1~3 */
} order_t;

typedef enum { CLEAN_IDLE, CLEAN_RELEASE, CLEAN_PRESS, CLEAN_RETURN } clean_step_t;

static struct {
    state_t state;
    brew_step_t brew;        /* ST_BREW에서만 의미 있음 */
    drink_t drink;           /* 만드는 커피. ST_BREW에서만 의미 있음 */
    bool water_due;          /* 아메리카노의 온수를 아직 다 내보내지 않음. 취소하면 지운다 */
    bool milk_due;           /* 라떼의 우유 단계를 아직 시작하지 않음. 취소하면 지운다 */
    bool unit_returned;      /* BREW_RETURN에서 유닛이 원위치에 옴 */
    int32_t cups_making;     /* 만드는 잔 수, 1 또는 2 */
    int32_t cups_due;        /* 커피가 끝날 때 찌꺼기 잔 수에 더할 수. 분쇄를 시작할 때 정한다 (8.4) */
    int32_t saved_strength;  /* 예약할 때 저장한 농도. 0이면 분쇄를 시작할 때 다이얼을 읽는다 */
    int32_t grind_cycles;    /* 이 커피의 분쇄 시간 */
    int32_t short_water_lamp; /* 총량 부족 표시가 남은 주기 수 (8.1) */
    clean_step_t clean;      /* 꺼짐, 고장, 분쇄 이후를 뺀 모든 상태에서 진행 */
    int32_t timer;           /* 분쇄, 압력 빼기, 우유 단계에서 지난 주기 수 (멈춘 주기는 빼고) */
    int32_t steam_timer;     /* 스팀 준비, 스팀 분출에서 지난 주기 수 (정리와 겹치므로 따로 둔다) */
    int32_t milk_clean_timer; /* 우유 세척에서 지난 주기 수 (정리와 겹치므로 따로 둔다) */
    int32_t volume_dml;      /* 추출, 온수 누적 유량 */
    int32_t pump_cycles;     /* 이번 추출, 온수에서 펌프를 돌린 주기 수 */
    int32_t no_flow_cycles;  /* 유량 0이 이어진 주기 수 */
    int32_t move_target;     /* 유닛을 보내는 방향. MOTOR_STOP이면 보내는 중이 아님 (7.3) */
    int32_t move_cycles;     /* 지금 구간(보내기 또는 빼기)에서 지난 주기 수 */
    int32_t move_retries;    /* 이번 이동에서 뺀 횟수 */
    bool move_backing;       /* 반대 방향으로 빼는 구간 */
    int32_t fault;           /* 정지 고장 번호. 꺼져도 기억한다 (7.7) */
    bool overheated;         /* 지금 정지 고장이 과열이거나 과열에서 번호가 바뀐 것 (7.6) */
    bool unit_jammed;        /* 유닛 걸림. 정지 고장과 따로 기억한다 (7.5) */
    bool show_fault_in_off;  /* 꺼짐 중 표시 (7.7) */
    bool brew_to_finish;     /* 고장으로 취소한 커피의 유닛을 해제 뒤 돌려놓아야 함 (7.6) */
    int32_t cups;            /* 찌꺼기 잔 수 (8.4) */
    int32_t grounds_absent_cycles; /* 찌꺼기통이 빠져 있던 주기 수. 5초에서 멈춘다 */
    int32_t last_fault_code; /* 직전 주기 출력 */
    bool last_homing;        /* 직전 주기에 유닛을 원위치로 보냄 (빼기는 제외) */
    bool last_pump;          /* 직전 주기 출력 */
    bool last_grinder;       /* 직전 주기 출력 */
    bool last_motor;         /* 직전 주기에 유닛 모터가 돎 (방향과 관계없이) */
    bool heater_demand;      /* 히터 요구 (4.1). 절전으로 히터를 꺼 둔 동안에도 유지한다 */
    int32_t heater_off_cycles; /* 히터가 꺼져 있던 주기 수. 1초에서 멈춘다 (12.2) */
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
    bool milk_left;          /* 우유 남음 (5.10) */
    int32_t milk_left_cycles; /* 우유가 남은 시간. 10분에서 멈춘다 */
    bool milk_clean_due;     /* 세척 필요: 표시를 켜고 라떼를 막는다 (5.10) */
    bool milk_clean_reserved; /* 세척 예약. ST_COOL에서만 선다 (5.9) */
    int32_t pumped_total_dml; /* 내보낸 물의 누적량. 50L에서 멈춘다 (13.1) */
    bool descaler_left;      /* 세정액 남음 (13.2). 있는 동안은 석회 제거, 고장, 꺼짐뿐이다 */
    state_t descale_step;    /* 하던 석회 제거 단계. 꺼짐과 고장 중에도 기억한다 (13.7) */
    int32_t descale_round;   /* 몇 번째 내보내기와 담가 두기인지, 1부터 */
    int32_t descale_soak_cycles; /* 담가 둔 주기 수 */
    bool descale_tank_removed; /* 물통 뺌 (13.5) */
    bool descale_held;       /* 유닛 걸림이 뜬 채 켜서 확인 버튼까지 멈춰 둠 (13.7) */
    bool descale_btn_holding; /* 준비에서 석회 제거 버튼을 누르고 있음 (13.3) */
    int32_t descale_btn_cycles; /* 누른 첫 주기 뒤로 지난 주기 수 */
    order_t queue[QUEUE_MAX]; /* 음료 예약. 0번이 맨 앞 (14장) */
    int32_t queue_count;
    int32_t queue_gap_cycles; /* 음료, 온수, 스팀, 우유 세척이 끝난 뒤 지난 주기 수. 5초에서 멈춘다 */
    int32_t queue_blocked_cycles; /* 차례가 되고도 막혀 있는 주기 수. 0이면 막히지 않음 (14.3) */
    bool prev_power;
    bool prev_espresso;
    bool prev_americano;
    bool prev_hot_water;
    bool prev_steam;
    bool prev_ack;
    bool prev_latte;
    bool prev_milk_clean;
    bool prev_descale;
    bool prev_cancel;
} s;

/* 이번 주기에 새로 눌린 버튼 */
typedef struct { bool power, espresso, americano, latte, hot_water, steam, milk_clean, descale, ack, cancel; } pressed_t;

void ctrl_init(void)
{
    s.state = ST_OFF;
    s.brew = BREW_GRIND;
    s.drink = DRINK_ESPRESSO;
    s.water_due = false;
    s.milk_due = false;
    s.unit_returned = false;
    s.cups_making = 1;
    s.cups_due = 0;
    s.saved_strength = 0;
    s.grind_cycles = 0;
    s.short_water_lamp = 0;
    s.clean = CLEAN_IDLE;
    s.timer = 0;
    s.steam_timer = 0;
    s.milk_clean_timer = 0;
    s.volume_dml = 0;
    s.pump_cycles = 0;
    s.no_flow_cycles = 0;
    s.move_target = MOTOR_STOP;
    s.move_cycles = 0;
    s.move_retries = 0;
    s.move_backing = false;
    s.fault = FAULT_NONE;
    s.overheated = false;
    s.unit_jammed = false;
    s.show_fault_in_off = false;
    s.brew_to_finish = false;
    s.cups = 0;
    s.grounds_absent_cycles = 0;
    s.last_fault_code = FAULT_NONE;
    s.last_homing = false;
    s.last_pump = false;
    s.last_grinder = false;
    s.last_motor = false;
    s.heater_demand = false;
    s.heater_off_cycles = HEATER_OFF_WAIT_CYCLES;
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
    s.milk_left = false;
    s.milk_left_cycles = 0;
    s.milk_clean_due = false;
    s.milk_clean_reserved = false;
    s.pumped_total_dml = 0;
    s.descaler_left = false;
    s.descale_step = ST_DESCALE_POUR;
    s.descale_round = 0;
    s.descale_soak_cycles = 0;
    s.descale_tank_removed = false;
    s.descale_held = false;
    s.descale_btn_holding = false;
    s.descale_btn_cycles = 0;
    s.queue_count = 0;
    s.queue_gap_cycles = QUEUE_GAP_CYCLES;
    s.queue_blocked_cycles = 0;
    /* 첫 주기에 이미 눌려 있으면 누름으로 치지 않는다 (1.2) */
    s.prev_power = true;
    s.prev_espresso = true;
    s.prev_americano = true;
    s.prev_hot_water = true;
    s.prev_steam = true;
    s.prev_ack = true;
    s.prev_latte = true;
    s.prev_milk_clean = true;
    s.prev_descale = true;
    s.prev_cancel = true;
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

/* 물을 흘릴 수 있음. 온수와 우유 세척의 시작 조건(8.2)이고 식히기에서도 본다 (5.6) */
static bool can_pour(const ctrl_in_t *in)
{
    return !water_low(in) && !tray_problem(in);
}

static bool grounds_full(void)
{
    return s.cups >= GROUNDS_FULL_CUPS;
}

/* 물, 물받이, 찌꺼기통 때문에 커피를 시작할 수 없음 (8.2). 유닛 걸림은 따로 본다. */
static bool brew_supplies_blocked(const ctrl_in_t *in)
{
    return !can_pour(in) || grounds_full() || !in->grounds_present;
}

/* 물통에 아메리카노의 총량이 있는지 (8.2) */
static bool americano_water_enough(const ctrl_in_t *in, int32_t cups)
{
    return in->tank_level_ml * 10 >= (BREW_VOLUME_DML + AMERICANO_WATER_DML) * cups;
}

/* 라떼에만 더 보는 조건 (8.2) */
static bool milk_usable(const ctrl_in_t *in)
{
    return in->milk_present && !s.milk_clean_due;
}

/* 그라인더나 유닛 모터를 이번 주기에 돌려도 되는지 (12.2). 절전에서는 히터가 꺼진 지
 * 1초가 지나야 새로 켤 수 있다. was_running이면 새로 켜는 것이 아니므로 이어서 돌린다. */
static bool may_run_motor(const ctrl_in_t *in, bool was_running)
{
    return !in->power_save_sw || was_running || s.heater_off_cycles >= HEATER_OFF_WAIT_CYCLES;
}

/* 유닛을 새로 보내기 시작한다 (7.3). 모터는 이어서 부르는 advance_move부터 센다. */
static void start_move(int32_t target)
{
    s.move_target = target;
    s.move_cycles = 0;
    s.move_retries = 0;
    s.move_backing = false;
}

static bool move_arrived(const ctrl_in_t *in)
{
    return s.move_target == MOTOR_PRESS ? in->unit_at_press != 0 : in->unit_at_home != 0;
}

/* 지금 구간의 시간을 다 썼으면 다음 구간(빼기 또는 다시 보내기)으로 바꾼다 */
static void switch_move_segment(const ctrl_in_t *in)
{
    if (s.move_backing) {
        if (s.move_cycles >= UNIT_BACK_CYCLES) {
            s.move_backing = false;
            s.move_cycles = 0;
        }
    } else if (s.move_cycles >= UNIT_MOVE_CYCLES && !move_arrived(in)) {
        s.move_backing = true;
        s.move_cycles = 0;
        s.move_retries++;
    }
}

/* 지금 구간에서 모터를 돌릴 방향. 빼는 중에 반대쪽 끝에 닿으면 세운다 (1.5, 7.3). */
static int32_t move_direction(const ctrl_in_t *in)
{
    if (!s.move_backing) {
        return s.move_target;
    }
    if (s.move_target == MOTOR_PRESS) {
        return in->unit_at_home ? MOTOR_STOP : MOTOR_HOME;
    }
    return in->unit_at_press ? MOTOR_STOP : MOTOR_PRESS;
}

/* 유닛 이동을 한 주기 진행한다. 목표에 도착했으면 이동을 끝내고 true.
 * 절전에서 히터가 꺼지기를 기다리는 주기는 이동 시간에 세지 않는다. */
static bool advance_move(const ctrl_in_t *in)
{
    switch_move_segment(in);
    if (!s.move_backing && move_arrived(in)) {
        s.move_target = MOTOR_STOP;
        return true;
    }
    if (move_direction(in) == MOTOR_STOP || may_run_motor(in, s.last_motor)) {
        s.move_cycles++;
    }
    return false;
}

/* 멈춘 주기에 부른다. 이어서 할 때 멈춘 구간을 처음부터 다시 센다 (7.3). */
static void pause_move(const ctrl_in_t *in)
{
    switch_move_segment(in);
    s.move_cycles = 0;
}

/* 두 번 다시 보냈는데도 목표에 못 감 (7.3) */
static bool move_failed(const ctrl_in_t *in)
{
    return s.move_target != MOTOR_STOP && !s.move_backing &&
           s.move_retries >= UNIT_MAX_RETRIES &&
           s.move_cycles >= UNIT_MOVE_CYCLES && !move_arrived(in);
}

/* 유닛을 그 자리에 두고 이동과 정리를 그만둔다 */
static void abandon_unit(void)
{
    s.move_target = MOTOR_STOP;
    s.clean = CLEAN_IDLE;
}

static bool is_steam_state(void)
{
    return s.state == ST_STEAM_HEAT || s.state == ST_STEAM_READY || s.state == ST_STEAM;
}

static void clear_queue(void)
{
    s.queue_count = 0;
    s.queue_blocked_cycles = 0;
}

static void enter_state(state_t next)
{
    /* 예약한 음료까지의 5초는 이것들이 끝난 때부터 센다 (14.3) */
    if (s.state == ST_BREW || s.state == ST_HOT_WATER || s.state == ST_MILK_CLEAN ||
        is_steam_state()) {
        s.queue_gap_cycles = 0;
    }
    /* 분쇄를 시작한 커피는 어떻게 끝나든 만들려던 잔 수만큼 한 번 센다 (8.4) */
    if (s.state == ST_BREW) {
        s.cups += s.cups_due;
        s.cups_due = 0;
    }
    s.milk_clean_reserved = false;   /* 식히기를 벗어나면 지운다 (5.9) */
    s.descale_btn_holding = false;   /* 준비를 벗어나면 다시 누르고 있어야 한다 (13.3) */
    s.state = next;
    if (next == ST_OFF || next == ST_FAULT) {
        abandon_unit();
        s.short_water_lamp = 0;
    }
    if (next == ST_OFF) {
        s.off_reserved = false;
        s.start_rinse_due = false;
        s.coffee_brewed = false;
        s.been_ready = false;
        s.brew_to_finish = false;
        s.descale_held = false;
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

/* 석회 제거 중 (13장) */
static bool is_descaling(void)
{
    return s.state == ST_DESCALE_POUR || s.state == ST_DESCALE_SOAK ||
           s.state == ST_DESCALE_WAIT || s.state == ST_DESCALE_RINSE;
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
    return !s.unit_jammed && can_pour(in) && !unit_cleaning_blocked(in);
}

/* 헹굴 수 있으면 rinse로, 없으면 wait로 */
static void enter_rinse_or_wait(const ctrl_in_t *in, state_t rinse, state_t wait)
{
    enter_state(can_rinse(in) ? rinse : wait);
    s.rinse_wait_cycles = 0;
}

/* 준비가 된다. 켤 때 헹굼이 남아 있으면 그것을 먼저 하되, 유닛 걸림이 있으면
 * 온수와 스팀을 쓸 수 있게 헹굼을 해제한 뒤로 미룬다 (2장). */
static void enter_ready(const ctrl_in_t *in)
{
    if (s.start_rinse_due && !s.unit_jammed) {
        enter_rinse_or_wait(in, ST_START_RINSE, ST_START_RINSE_WAIT);
    } else {
        enter_state(ST_READY);
    }
}

/* 음료나 켤 때 헹굼이 끝났거나 다 식었을 때 (5.3, 5.5, 5.6) */
static void enter_ready_or_preheat(const ctrl_in_t *in)
{
    if (s.cooling_needed) {
        enter_state(ST_COOL);    /* 뜨거운 채로 정지 고장을 해제한 뒤 */
    } else if (in->boiler_temp_dc >= TEMP_READY_MIN_DC) {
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

static bool is_milk_foaming(void)
{
    return s.state == ST_BREW && s.brew == BREW_MILK_FOAM;
}

/* 라떼의 우유 단계 (5.8) */
static bool is_milk_step(void)
{
    return is_milk_foaming() || (s.state == ST_BREW && s.brew == BREW_MILK_HEAT);
}

/* 커피를 만들다가 물받이나 찌꺼기통이 빠져 멈춘 주기인지 (8.3). 우유 단계는 멈추지 않는다. */
static bool is_brew_paused(const ctrl_in_t *in)
{
    return s.state == ST_BREW && !is_milk_step() && (!in->tray_present || !in->grounds_present);
}

/* 석회 제거에서 이번 주기에 물을 내보낼지 (13.4~13.7). 세정액은 100mL 밑이면 멈추고
 * 기다리지만, 새 물로 헹굴 때는 물통이 있는 한 계속한다. */
static bool is_descale_pumping(const ctrl_in_t *in)
{
    if (s.descale_held) {
        return false;
    }
    if (s.state == ST_DESCALE_POUR) {
        return can_pour(in) && s.volume_dml < DESCALE_POUR_DML;
    }
    return s.state == ST_DESCALE_RINSE && in->tank_present && !tray_problem(in) &&
           s.volume_dml < DESCALE_RINSE_DML;
}

/* 이번 주기에 펌프를 켤지 */
static bool is_pumping(const ctrl_in_t *in)
{
    if (is_cooling()) {
        return can_pour(in);     /* 5.6 */
    }
    if (is_rinsing()) {
        /* 유닛이 원위치에 있고 정리할 것이 없을 때만 흘린다 (5.7) */
        return in->unit_at_home && s.clean == CLEAN_IDLE && !s.grounds_left &&
               s.rinse_dml < RINSE_VOLUME_DML;
    }
    if (is_descaling()) {
        return is_descale_pumping(in);
    }
    return s.state == ST_HOT_WATER || s.state == ST_MILK_CLEAN ||
           ((is_extracting() || is_adding_water()) && !is_brew_paused(in));
}

/* 추출, 온수(아메리카노의 온수 포함), 석회 제거의 내보내기와 헹구기를 시작하는 주기에 부른다 */
static void reset_flow(void)
{
    s.volume_dml = 0;
    s.pump_cycles = 0;
}

/* flow_dml은 직전 100ms의 양이므로 직전 주기에 펌프를 켰을 때만 센다 (5.2, 7.2).
 * 상태가 바뀌기 전에, 즉 상태가 아직 직전 주기의 것일 때 부른다. */
static void measure_flow(const ctrl_in_t *in)
{
    const int32_t flow_dml = in->flow_dml > 0 ? in->flow_dml : 0;

    if (!s.last_pump) {
        s.no_flow_cycles = 0;
        return;
    }
    s.pumped_total_dml += flow_dml;
    if (s.pumped_total_dml > DESCALE_DUE_DML) {
        s.pumped_total_dml = DESCALE_DUE_DML;
    }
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

/* 제한 시간만큼 펌프를 돌렸는데도 양이 모자람 (7.8). 커피, 온수, 헹굼에서만 본다. */
static bool pouring_too_slow(void)
{
    if (is_extracting()) {
        return s.pump_cycles >= SLOW_BREW_CYCLES * s.cups_making &&
               s.volume_dml < BREW_VOLUME_DML * s.cups_making;
    }
    if (is_adding_water()) {
        return s.pump_cycles >= SLOW_AMERICANO_WATER_CYCLES * s.cups_making &&
               s.volume_dml < AMERICANO_WATER_DML * s.cups_making;
    }
    if (s.state == ST_HOT_WATER) {
        return s.pump_cycles >= SLOW_HOT_WATER_CYCLES && s.volume_dml < HOT_WATER_VOLUME_DML;
    }
    if (is_rinsing()) {
        return s.rinse_pump_cycles >= SLOW_RINSE_CYCLES && s.rinse_dml < RINSE_VOLUME_DML;
    }
    return false;
}

/* 온도로 정해지는 고장 (7.1) */
static int32_t temp_fault(int32_t temp_dc)
{
    if (temp_dc <= FAULT_SENSOR_LOW_DC || temp_dc > FAULT_SENSOR_HIGH_DC) {
        return FAULT_SENSOR;
    }
    return temp_dc > FAULT_OVERHEAT_DC ? FAULT_OVERHEAT : FAULT_NONE;
}

/* 정지 고장을 기억하거나, 번호를 바꾸거나, 지운다. 과열이 난 적이 있으면 번호가
 * 바뀌어도 지울 때까지 기억한다 (7.6). */
static void set_fault(int32_t fault)
{
    s.fault = fault;
    if (fault == FAULT_OVERHEAT) {
        s.overheated = true;
    } else if (fault == FAULT_NONE) {
        s.overheated = false;
    }
}

/* 이번 주기에 난 정지 고장. 겹치면 번호가 작은 것 (7.1) */
static int32_t stop_fault(const ctrl_in_t *in)
{
    const int32_t fault = temp_fault(in->boiler_temp_dc);

    if (fault != FAULT_NONE) {
        return fault;
    }
    /* 물통이 빠진 것은 고장이 아니라 8.3이나 5.6대로 한다 (7.2) */
    return in->tank_present && s.no_flow_cycles >= FAULT_NO_FLOW_CYCLES
           ? FAULT_WATER : FAULT_NONE;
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
        start_move(MOTOR_HOME);
    }
    if (s.clean == CLEAN_PRESS && advance_move(in)) {
        s.clean = CLEAN_RETURN;
        start_move(MOTOR_HOME);
    }
    if (s.clean == CLEAN_RETURN && advance_move(in)) {
        s.clean = CLEAN_IDLE;
    }
}

/* 유닛 정리(3.3)를 한 주기 진행하고, 진행 중인 것이 없으면 할 일을 고른다.
 * 찌꺼기통이 빠져 있는 동안에는 그대로 멈춰 두고 (8.5), 유닛 걸림이 있으면 하지 않는다. */
static void run_cleaning(const ctrl_in_t *in)
{
    if (s.unit_jammed) {
        return;
    }
    if (!in->grounds_present) {
        pause_move(in);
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
        start_move(s.pressure_left ? MOTOR_STOP : MOTOR_HOME);
        advance_cleaning(in);
    } else if (s.grounds_left) {
        s.clean = CLEAN_PRESS;
        start_move(MOTOR_PRESS);
        advance_cleaning(in);
    }
}

static void reset_rinse_flow(void)
{
    s.rinse_dml = 0;
    s.rinse_pump_cycles = 0;
}

static void enter_descale(state_t step)
{
    enter_state(step);
    s.descale_step = step;
}

/* 꺼지거나 정지 고장이 났던 석회 제거 단계를 남은 양이나 남은 시간부터 이어서 한다 (13.7) */
static void resume_descale(void)
{
    enter_descale(s.descale_step);
    if (s.state == ST_DESCALE_SOAK && !s.descale_held &&
        s.descale_soak_cycles < DESCALE_SOAK_CYCLES) {
        s.descale_soak_cycles++;     /* 이번 주기도 담가 둔 시간이다 */
    }
}

/* 꺼짐에서 전원 버튼을 누름 (3.1, 5.7, 13.7). 정지 고장이 남아 있거나 지금 온도가
 * 고장이면 히터를 한 번도 켜지 않고 바로 고장 상태가 된다. */
static void power_on(const ctrl_in_t *in)
{
    if (s.fault == FAULT_NONE) {
        set_fault(temp_fault(in->boiler_temp_dc));
    }
    if (s.fault != FAULT_NONE) {
        enter_state(ST_FAULT);
    } else if (s.descaler_left) {
        /* 새 물 기다리기는 유닛 걸림이 있어도 바로 이어서 한다 */
        s.descale_held = s.unit_jammed && s.descale_step != ST_DESCALE_WAIT;
        resume_descale();
        if (in->boiler_temp_dc > TEMP_COOLED_DC) {
            s.cooling_needed = true;
        }
    } else {
        enter_state(ST_PREHEAT);
    }
    s.start_rinse_due = in->boiler_temp_dc < TEMP_RINSE_SKIP_DC;
    reset_rinse_flow();
}

/* "끄기" (6.1): 커피를 뽑았으면 필요할 때 식히고, 헹군 다음 꺼진다. 고장이 있거나
 * 세정액이 남아 있으면 헹구지 않고 바로 꺼진다. */
static void begin_shutdown(const ctrl_in_t *in)
{
    s.off_reserved = false;
    reset_rinse_flow();
    if (s.fault != FAULT_NONE || s.unit_jammed || s.descaler_left || !s.coffee_brewed) {
        enter_state(ST_OFF);
    } else if (s.cooling_needed && in->boiler_temp_dc > TEMP_COOLED_DC) {
        enter_state(ST_OFF_COOL);
    } else {
        enter_rinse_or_wait(in, ST_OFF_RINSE, ST_OFF_RINSE_WAIT);
    }
}

/* 준비 여부는 온도(와 식힘 필요)만으로 정한다. 유닛 정리는 준비가 된 뒤에도 이어진다. */
static void run_preheat(const ctrl_in_t *in)
{
    run_cleaning(in);
    if (s.cooling_needed) {
        enter_state(ST_COOL);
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

/* 농도는 분쇄를 시작하는 주기에 읽되, 예약한 음료는 예약할 때 저장한 값을 쓴다 (5.1).
 * 절전에서 히터가 꺼지기를 기다리는 동안은 아직 유닛 기다리기 단계다 (12.4). */
static void start_grind_if_unit_ready(const ctrl_in_t *in)
{
    if (s.clean == CLEAN_IDLE && may_run_motor(in, s.last_grinder)) {
        s.brew = BREW_GRIND;
        s.timer = 1;             /* 이번 주기가 분쇄 첫 주기 */
        s.grind_cycles = grind_cycles_for(s.cups_making,
                                          s.saved_strength ? s.saved_strength : in->strength);
        s.grounds_left = true;
        s.cups_due = s.cups_making;
    }
}

/* saved_strength는 예약한 음료의 농도. 준비에서 바로 시작하는 커피는 0 */
static void start_brew(const ctrl_in_t *in, drink_t drink, int32_t cups, int32_t saved_strength)
{
    enter_state(ST_BREW);
    s.brew = BREW_WAIT_UNIT;
    s.drink = drink;
    s.water_due = drink == DRINK_AMERICANO;
    s.milk_due = drink == DRINK_LATTE;
    s.unit_returned = false;
    s.cups_making = cups;
    s.saved_strength = saved_strength;
    start_grind_if_unit_ready(in);
}

/* 준비에서, 또는 예약해 둔 것을 식히기가 끝날 때 (5.9) */
static void start_milk_clean(void)
{
    enter_state(ST_MILK_CLEAN);
    s.milk_clean_timer = 1;      /* 이번 주기가 첫 주기 */
}

/* 준비에서 석회 제거 버튼을 3초 누르고 있었는지 (13.3). 3초를 채운 주기에만 true이고,
 * 그때 시작하지 못하면 뗐다가 다시 눌러야 한다. */
static bool descale_hold_done(const ctrl_in_t *in, bool descale_pressed)
{
    if (descale_pressed) {
        s.descale_btn_holding = true;
        s.descale_btn_cycles = 0;
        return false;
    }
    if (!in->btn_descale) {
        s.descale_btn_holding = false;
    }
    if (!s.descale_btn_holding || ++s.descale_btn_cycles < DESCALE_HOLD_CYCLES) {
        return false;
    }
    s.descale_btn_holding = false;
    return true;
}

static void start_descale(void)
{
    enter_descale(ST_DESCALE_POUR);
    s.descaler_left = true;
    s.descale_round = 1;
    reset_flow();
}

static int32_t cups_selected(const ctrl_in_t *in)
{
    return in->two_cup_sw ? 2 : 1;
}

/* 맨 앞의 예약을 뺀다 */
static void drop_first_order(void)
{
    int32_t i;

    for (i = 1; i < s.queue_count; i++) {
        s.queue[i - 1] = s.queue[i];
    }
    s.queue_count--;
}

/* 자리가 없으면 무시한다 (14.2) */
static void add_order(const ctrl_in_t *in, drink_t drink)
{
    order_t *order;

    if (s.queue_count >= QUEUE_MAX) {
        return;
    }
    order = &s.queue[s.queue_count++];
    order->drink = drink;
    order->cups = cups_selected(in);
    order->strength = (in->strength >= 1 && in->strength <= 3) ? in->strength : 2;
}

static void ignore_coffee_buttons(pressed_t *pressed)
{
    pressed->espresso = false;
    pressed->americano = false;
    pressed->latte = false;
}

/* 맨 앞 예약이 아메리카노인데 물이 총량보다 적음 */
static bool first_order_short_of_water(const ctrl_in_t *in)
{
    return s.queue_count > 0 && s.queue[0].drink == DRINK_AMERICANO &&
           !americano_water_enough(in, s.queue[0].cups);
}

/* 맨 앞 예약이 "막힘"의 조건에 맞는지 (14.3) */
static bool first_order_blocked(const ctrl_in_t *in)
{
    return s.queue_count > 0 && (brew_supplies_blocked(in) || first_order_short_of_water(in));
}

/* 이번 주기에 음료 예약이 준비 상태에 미치는 영향 (14.3, 14.4) */
typedef enum {
    QUEUE_NONE,              /* 예약이 없음. 평소대로 한다 */
    QUEUE_HOLD,              /* 5초를 기다리는 등. 동작 버튼을 받지 않는다 */
    QUEUE_BLOCKED,           /* 5초가 지났지만 막힘. 온수, 스팀, 우유 세척은 받는다 */
    QUEUE_START              /* 맨 앞의 예약을 시작한다 */
} queue_action_t;

/* 음료 예약을 한 주기 진행한다 (14.3). 현재 상태에 따른 동작보다 먼저, 어느 상태에서든
 * 부른다. 막힌 시간은 상태가 바뀌어도 이어서 센다. */
static queue_action_t advance_queue(const ctrl_in_t *in, pressed_t *pressed)
{
    const bool gap_done = s.queue_gap_cycles >= QUEUE_GAP_CYCLES;
    const bool turn = s.state == ST_READY && in->boiler_temp_dc >= TEMP_READY_MIN_DC &&
                      gap_done && !s.unit_jammed;

    if (s.queue_count == 0) {
        return QUEUE_NONE;
    }
    /* 차례가 된 라떼에 우유통이 없거나 세척이 밀렸으면 그 예약만 지우고 다음 것을 본다 */
    while (turn && s.queue_count > 0 && s.queue[0].drink == DRINK_LATTE && !milk_usable(in)) {
        drop_first_order();
    }
    if (s.unit_jammed || !first_order_blocked(in)) {
        s.queue_blocked_cycles = 0;
    } else if (s.queue_blocked_cycles > 0 || turn) {
        s.queue_blocked_cycles++;
    }
    if (s.queue_blocked_cycles > QUEUE_BLOCK_LIMIT_CYCLES) {
        clear_queue();
        ignore_coffee_buttons(pressed);
        return QUEUE_NONE;
    }
    if (gap_done && (s.unit_jammed || s.queue_blocked_cycles > 0)) {
        return QUEUE_BLOCKED;
    }
    return turn && s.queue_count > 0 ? QUEUE_START : QUEUE_HOLD;
}

static void start_first_order(const ctrl_in_t *in)
{
    const order_t order = s.queue[0];

    drop_first_order();
    start_brew(in, order.drink, order.cups, order.strength);
}

/* 준비에서 커피 버튼으로 바로 시작한다 (8.2). 시작했으면 true. 음료 예약이 없을 때만 부른다. */
static bool start_pressed_coffee(const ctrl_in_t *in, const pressed_t *pressed)
{
    const int32_t cups = cups_selected(in);
    const bool brew_allowed = !brew_supplies_blocked(in) && !s.unit_jammed;
    const bool water_enough = americano_water_enough(in, cups);

    if (pressed->espresso && brew_allowed) {
        start_brew(in, DRINK_ESPRESSO, cups, 0);
        return true;
    }
    if (pressed->americano && in->tank_present && !water_enough) {
        s.short_water_lamp = SHORT_WATER_LAMP_CYCLES;  /* 8.1 */
    }
    if (pressed->americano && brew_allowed && water_enough) {
        start_brew(in, DRINK_AMERICANO, cups, 0);
        return true;
    }
    if (pressed->latte && brew_allowed && milk_usable(in)) {
        start_brew(in, DRINK_LATTE, cups, 0);
        return true;
    }
    return false;
}

/* 버튼을 받는 조건은 8.2, 순서는 1.6, 음료 예약이 있을 때는 14.4 */
static void run_ready(const ctrl_in_t *in, const pressed_t *pressed, queue_action_t queue)
{
    const bool water_allowed = can_pour(in);
    bool descale_requested = false;

    if (queue == QUEUE_NONE) {
        descale_requested = descale_hold_done(in, pressed->descale);
    } else {
        s.descale_btn_holding = false;   /* 예약이 있으면 세지 않는다 (13.3) */
    }
    run_cleaning(in);
    if (in->boiler_temp_dc < TEMP_READY_MIN_DC) {
        enter_state(ST_PREHEAT);
        return;
    }
    if (queue == QUEUE_START) {
        start_first_order(in);
        return;
    }
    if (queue == QUEUE_HOLD || (queue == QUEUE_NONE && start_pressed_coffee(in, pressed))) {
        return;
    }
    if (pressed->hot_water && water_allowed) {
        enter_state(ST_HOT_WATER);
        reset_flow();
    } else if (pressed->steam) {
        enter_state(ST_STEAM_HEAT);
        s.cooling_needed = true;
    } else if (pressed->milk_clean && water_allowed) {
        start_milk_clean();
    } else if (descale_requested && water_allowed) {
        start_descale();
    }
}

/* 석회 제거를 한 주기 진행한다 (13.4~13.6). 펌프를 켤지는 is_descale_pumping이 정한다. */
static void run_descale(const ctrl_in_t *in)
{
    run_cleaning(in);
    if (s.descale_held) {
        return;
    }
    if (s.state == ST_DESCALE_POUR) {
        if (s.volume_dml >= DESCALE_POUR_DML) {
            enter_descale(ST_DESCALE_SOAK);
            s.descale_soak_cycles = 1;   /* 이번 주기가 첫 주기 */
        }
    } else if (s.state == ST_DESCALE_SOAK) {
        if (s.descale_soak_cycles < DESCALE_SOAK_CYCLES) {
            s.descale_soak_cycles++;
        } else if (s.descale_round < DESCALE_ROUNDS) {
            s.descale_round++;
            enter_descale(ST_DESCALE_POUR);
            reset_flow();
        } else {
            enter_descale(ST_DESCALE_WAIT);
            /* 이 상태가 되기 전에 뺀 것은 치지 않는다. 세정액이 들어 있을 수 있다. */
            s.descale_tank_removed = !in->tank_present;
        }
    } else if (s.state == ST_DESCALE_WAIT) {
        if (s.descale_tank_removed && can_pour(in)) {
            s.descale_tank_removed = false;
            enter_descale(ST_DESCALE_RINSE);
            reset_flow();
        }
    } else if (s.volume_dml >= DESCALE_RINSE_DML) {
        s.descaler_left = false;
        s.pumped_total_dml = 0;
        enter_ready_or_preheat(in);
    }
}

/* 5.4, 8.3 */
static void run_hot_water(const ctrl_in_t *in, bool hot_water_pressed)
{
    run_cleaning(in);
    if (hot_water_pressed || s.volume_dml >= HOT_WATER_VOLUME_DML ||
        !in->tank_present || !in->tray_present || pouring_too_slow()) {
        enter_ready_or_preheat(in);
    }
}

/* 5.9, 8.3. 15초를 다 흘렸을 때만 씻은 것으로 친다. */
static void run_milk_clean(const ctrl_in_t *in)
{
    run_cleaning(in);
    if (s.milk_clean_timer >= MILK_CLEAN_CYCLES) {
        s.milk_left = false;
        s.milk_left_cycles = 0;
        s.milk_clean_due = false;
        enter_ready_or_preheat(in);
    } else if (!in->tank_present || !in->tray_present) {
        enter_ready_or_preheat(in);
    } else {
        s.milk_clean_timer++;
    }
}

/* 스팀 끝내기 (5.5) */
static void finish_steam(const ctrl_in_t *in)
{
    if (in->boiler_temp_dc > TEMP_COOLED_DC) {
        enter_state(ST_COOL);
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

/* 식히기 (5.6)와 끌 때 식히기 (6.1). 우유 세척 예약은 식히기에서만 받는다 (5.9). */
static void run_cooling(const ctrl_in_t *in, bool milk_clean_pressed)
{
    run_cleaning(in);
    if (s.state == ST_COOL && milk_clean_pressed) {
        s.milk_clean_reserved = true;
    }
    if (in->boiler_temp_dc <= TEMP_COOLED_DC) {
        if (s.state == ST_OFF_COOL) {
            enter_rinse_or_wait(in, ST_OFF_RINSE, ST_OFF_RINSE_WAIT);
        } else if (s.milk_clean_reserved && can_pour(in)) {
            start_milk_clean();
        } else {
            enter_ready_or_preheat(in);
        }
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
    if (s.rinse_dml >= RINSE_VOLUME_DML || pouring_too_slow()) {
        if (starting) {
            s.start_rinse_due = false;
            enter_ready_or_preheat(in);
        } else {
            enter_state(ST_OFF);
        }
    } else if (!in->tank_present || !in->tray_present || unit_cleaning_blocked(in)) {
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

/* 유닛을 원위치로 돌리는 단계로 간다. 이동은 run_brew가 같은 주기에 시작한다. */
static void begin_return(void)
{
    s.brew = BREW_RETURN;
    start_move(MOTOR_HOME);
}

/* 우유 단계를 끝낸다 (5.8). 95.0℃ 이하면 식힐 필요가 없다 (4.5). 절전이라 유닛을 아직
 * 돌려놓지 않았으면 이어서 돌리고, 아니면 라떼가 끝난다. */
static void finish_milk(const ctrl_in_t *in)
{
    if (in->boiler_temp_dc <= TEMP_COOLED_DC) {
        s.cooling_needed = false;
    }
    if (s.unit_returned) {
        finish_brew(in);
    } else {
        begin_return();
    }
}

/* 우유 단계를 시작한다. 우유통이 없으면 우유 단계를 하지 않기로 하고 false. */
static bool start_milk(const ctrl_in_t *in)
{
    s.milk_due = false;
    if (!in->milk_present) {
        return false;
    }
    s.brew = BREW_MILK_HEAT;
    s.timer = 1;                 /* 이번 주기가 첫 주기 */
    s.cooling_needed = true;
    return true;
}

/* 쉬는 시간을 합한 우유 거품 시간 */
static int32_t milk_foam_total_cycles(void)
{
    return s.cups_making == 2 ? 2 * MILK_FOAM_CYCLES + MILK_FOAM_REST_CYCLES : MILK_FOAM_CYCLES;
}

/* 이번 주기에 우유 밸브와 스팀 밸브를 열지. 2잔은 두 번 사이에 쉰다. */
static bool is_foam_flowing(void)
{
    return is_milk_foaming() &&
           (s.timer <= MILK_FOAM_CYCLES || s.timer > MILK_FOAM_CYCLES + MILK_FOAM_REST_CYCLES);
}

/* 우유용 데우기와 우유 거품 (5.8). 물통, 물받이, 찌꺼기통은 보지 않는다. */
static void run_milk(const ctrl_in_t *in)
{
    if (!in->milk_present) {
        finish_milk(in);
    } else if (s.brew == BREW_MILK_HEAT && in->boiler_temp_dc >= TEMP_STEAM_DC) {
        s.brew = BREW_MILK_FOAM;
        s.timer = 1;
        s.milk_left = true;
    } else if (s.timer >= (s.brew == BREW_MILK_HEAT ? MILK_HEAT_LIMIT_CYCLES
                                                    : milk_foam_total_cycles())) {
        finish_milk(in);
    } else {
        s.timer++;
    }
}

/* 물통이 빠졌거나 물이 너무 느림 (8.3, 7.8) */
static bool brew_must_cancel(const ctrl_in_t *in)
{
    switch (s.brew) {
    case BREW_WAIT_UNIT:
    case BREW_GRIND:
    case BREW_PRESS:
        return !in->tank_present;
    case BREW_EXTRACT:
        return !in->tank_present || pouring_too_slow();
    case BREW_RELEASE:
    case BREW_RETURN:
        /* 아메리카노의 온수가 남지 않았으면 물을 더 쓰지 않는다 */
        return s.water_due && (!in->tank_present || pouring_too_slow());
    case BREW_MILK_HEAT:
    case BREW_MILK_FOAM:
        break;
    }
    return false;
}

/* 취소: 유닛을 원위치로 돌릴 단계로 보내거나, 돌릴 것이 없으면 바로 끝낸다 (8.3).
 * 온수를 지우므로 취소한 커피를 다시 취소하지 않는다. 라떼의 우유 단계도 하지 않는다. */
static void cancel_brew(const ctrl_in_t *in)
{
    s.water_due = false;
    s.milk_due = false;
    if (s.brew == BREW_WAIT_UNIT) {
        run_cleaning(in);        /* 정리는 다음 상태에서도 이어진다 */
        finish_brew(in);
    } else if (s.brew == BREW_GRIND) {
        finish_brew(in);         /* 갈린 원두는 다음 주기부터 유닛 정리로 버린다 */
    } else if (s.brew == BREW_PRESS) {
        s.brew = BREW_RETURN;
        start_move(MOTOR_HOME);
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
    if (is_milk_step()) {
        run_milk(in);
        if (s.state != ST_BREW || is_milk_step()) {
            return;
        }
        /* 절전: 우유 단계가 끝난 이번 주기에 이어서 유닛을 돌려놓는다 */
    }
    if (brew_must_cancel(in)) {
        if (in->tank_present) {
            clear_queue();       /* 물이 너무 느림. 다음 음료도 원두만 버리게 된다 (14.5) */
        }
        cancel_brew(in);
        if (s.state != ST_BREW) {
            return;
        }
    }
    if (is_brew_paused(in)) {
        pause_move(in);
        return;
    }
    if (s.brew == BREW_WAIT_UNIT) {
        run_cleaning(in);
        start_grind_if_unit_ready(in);
        return;
    }
    if (s.brew == BREW_GRIND) {
        if (s.timer < s.grind_cycles) {
            if (may_run_motor(in, s.last_grinder)) {
                s.timer++;
            }
            return;
        }
        s.brew = BREW_PRESS;
        start_move(MOTOR_PRESS);
    }
    if (s.brew == BREW_PRESS) {
        if (advance_move(in)) {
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
        /* 절전 라떼는 유닛을 압착 위치에 둔 채 먼저 데워 우유 거품까지 내고, 유닛은 그 뒤에
         * 돌린다 (요청 8 뒤의 신고 1). 순서는 이 주기의 스위치로 정하고 도중에 바꾸지 않는다. */
        if (s.milk_due && in->power_save_sw && start_milk(in)) {
            return;
        }
        begin_return();
        if (s.water_due) {
            reset_flow();        /* 온수 더하기도 이번 주기에 시작한다 */
        }
    }
    /* 복귀와 온수 더하기는 서로 기다리지 않고, 둘 다 끝나면 커피가 끝난다 */
    if (!s.unit_returned && advance_move(in)) {
        s.unit_returned = true;
    }
    if (s.water_due && s.volume_dml >= AMERICANO_WATER_DML * s.cups_making) {
        s.water_due = false;
    }
    if (s.unit_returned && !s.water_due) {
        if (!s.milk_due || !start_milk(in)) {
            finish_brew(in);
        }
    }
}

/* 커피의 유닛이 원위치를 떠나 아직 돌아오지 않음 (② ~ ⑤, 절전 라떼의 우유 단계) */
static bool is_brew_unit_away(void)
{
    return s.state == ST_BREW &&
           (s.brew == BREW_PRESS || s.brew == BREW_EXTRACT || s.brew == BREW_RELEASE ||
            ((s.brew == BREW_RETURN || is_milk_step()) && !s.unit_returned));
}

/* 정지 고장이 남 (7.4) */
static void stop_for_fault(int32_t fault)
{
    set_fault(fault);
    s.queue_blocked_cycles = 0;  /* 고장 중에는 3분을 세지 않는다 (14.3) */
    if (is_shutting_down() || s.off_reserved) {
        s.show_fault_in_off = true;
        enter_state(ST_OFF);
        return;
    }
    s.brew_to_finish = is_brew_unit_away();
    enter_state(ST_FAULT);
}

/* 유닛 걸림이 남 (7.5). 커피만 막고, 유닛이 필요 없는 동작은 계속한다. */
static void block_coffee_for_jam(const ctrl_in_t *in)
{
    abandon_unit();
    s.queue_blocked_cycles = 0;
    if (is_shutting_down() || s.off_reserved) {
        s.show_fault_in_off = true;
        enter_state(ST_OFF);
    } else if (s.state == ST_BREW || s.state == ST_START_RINSE ||
               s.state == ST_START_RINSE_WAIT) {
        enter_ready_or_preheat(in);
    }
}

/* 고장 감지 (7.1). 이 주기에 더 할 동작이 없으면(상태가 바뀜) true. */
static bool handle_new_faults(const ctrl_in_t *in)
{
    const state_t before = s.state;
    const int32_t fault = stop_fault(in);
    const bool jam = move_failed(in);

    if (jam) {
        s.unit_jammed = true;    /* 정지 고장과 함께 나도 둘 다 기억한다 */
    }
    if (fault != FAULT_NONE) {
        stop_for_fault(fault);
    } else if (jam) {
        block_coffee_for_jam(in);
    }
    return s.state != before;
}

/* 과열이 난 뒤 아직 풀 수 있을 만큼 식지 않음. 과열이 나는 온도보다 낮은 데까지 식어야 한다. */
static bool overheat_not_cooled(const ctrl_in_t *in)
{
    return s.overheated && in->boiler_temp_dc > FAULT_OVERHEAT_CLEAR_DC;
}

/* 고장을 확인 버튼으로 모두 지웠으면 꺼짐 중 표시도 지운다 (7.7) */
static void forget_display_if_cleared(void)
{
    if (s.fault == FAULT_NONE && !s.unit_jammed) {
        s.show_fault_in_off = false;
    }
}

/* 꺼짐에서 확인 버튼을 누름 (7.6). 표시 중인 것 하나만 지운다. */
static void acknowledge_in_off(const ctrl_in_t *in)
{
    const int32_t now = temp_fault(in->boiler_temp_dc);

    if (overheat_not_cooled(in)) {
        return;
    }
    if (s.fault == FAULT_NONE) {
        s.unit_jammed = false;
    } else if (s.fault == FAULT_WATER || now == FAULT_NONE ||
               (s.fault == FAULT_SENSOR && now == FAULT_OVERHEAT)) {
        set_fault(FAULT_NONE);
    }
    forget_display_if_cleared();
}

/* 고장으로 취소한 커피의 유닛을 원위치로 돌리기 시작한다 (7.6) */
static void resume_brew_to_finish(const ctrl_in_t *in)
{
    s.water_due = false;
    s.milk_due = false;
    s.unit_returned = false;
    s.timer = 0;
    enter_state(ST_BREW);
    if (s.brew == BREW_EXTRACT || s.brew == BREW_RELEASE) {
        s.brew = BREW_RELEASE;
        if (!is_brew_paused(in)) {
            s.timer = 1;         /* 이번 주기가 첫 주기 */
        }
        return;
    }
    s.brew = BREW_RETURN;
    start_move(MOTOR_HOME);
    if (!is_brew_paused(in)) {
        s.unit_returned = advance_move(in);
    }
}

/* 고장 상태에서 확인 버튼을 누름 (7.6) */
static void acknowledge_stop_fault(const ctrl_in_t *in)
{
    const int32_t now = temp_fault(in->boiler_temp_dc);

    if (now != FAULT_NONE) {
        set_fault(now);           /* 아직 고장이다. 번호만 지금 것으로 바꾼다 */
        return;
    }
    if (overheat_not_cooled(in)) {
        return;
    }
    set_fault(FAULT_NONE);
    forget_display_if_cleared();
    if (in->boiler_temp_dc > TEMP_COOLED_DC) {
        s.cooling_needed = true;
    }
    if (s.descaler_left) {
        resume_descale();
    } else if (s.brew_to_finish && !s.unit_jammed) {
        resume_brew_to_finish(in);
    } else if (!s.cooling_needed && !s.been_ready) {
        enter_state(ST_PREHEAT);
    } else {
        enter_ready_or_preheat(in);
    }
}

/* 온도가 on_below 미만이면 켜고 off_at 이상이면 끈다. 그 사이는 직전 요구를 유지한다. */
static bool thermostat(int32_t temp_dc, int32_t on_below, int32_t off_at)
{
    if (temp_dc >= off_at) {
        return false;
    }
    return temp_dc < on_below || s.heater_demand;
}

/* 히터 요구 (4.1). 절전으로 히터를 꺼 두는지는 heater_must_yield가 정한다. */
static bool heater_wanted(int32_t temp_dc)
{
    if (is_milk_step()) {
        return thermostat(temp_dc, is_milk_foaming() ? TEMP_STEAM_REHEAT_DC : TEMP_STEAM_DC,
                          TEMP_STEAM_DC);
    }
    switch (s.state) {
    case ST_PREHEAT:
        return thermostat(temp_dc, TEMP_TARGET_DC, TEMP_TARGET_DC);
    case ST_READY:
    case ST_BREW:
    case ST_HOT_WATER:
    case ST_MILK_CLEAN:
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
    case ST_DESCALE_POUR:
    case ST_DESCALE_SOAK:
    case ST_DESCALE_WAIT:
    case ST_DESCALE_RINSE:
        return thermostat(temp_dc, TEMP_DESCALE_REHEAT_DC, TEMP_DESCALE_DC);
    case ST_OFF:
    case ST_COOL:
    case ST_OFF_COOL:
    case ST_FAULT:
        break;
    }
    return false;
}

/* 2장의 표 */
static void write_state_display(ctrl_out_t *out)
{
    out->machine_state = 3;
    out->service_state = 0;
    out->descale_state = 0;
    switch (s.state) {
    case ST_OFF:         out->machine_state = 0; break;
    case ST_PREHEAT:     out->machine_state = 1; break;
    case ST_READY:       out->machine_state = 2; break;
    case ST_BREW:
    case ST_MILK_CLEAN:  break;
    case ST_HOT_WATER:   out->service_state = 1; break;
    case ST_STEAM_HEAT:  out->service_state = 2; break;
    case ST_STEAM_READY: out->service_state = 3; break;
    case ST_STEAM:       out->service_state = 4; break;
    case ST_COOL:
    case ST_OFF_COOL:    out->service_state = 5; break;
    case ST_START_RINSE_WAIT: out->machine_state = 1; break;
    case ST_START_RINSE:
    case ST_OFF_RINSE_WAIT:
    case ST_OFF_RINSE:
    case ST_FAULT:       break;
    case ST_DESCALE_POUR:  out->descale_state = 1; break;
    case ST_DESCALE_SOAK:  out->descale_state = 2; break;
    case ST_DESCALE_WAIT:  out->descale_state = 3; break;
    case ST_DESCALE_RINSE: out->descale_state = 4; break;
    }
}

/* 2장 */
static void write_drink_display(ctrl_out_t *out)
{
    out->drink_type = 0;
    out->latte_active = 0;
    if (s.state == ST_BREW) {
        switch (s.drink) {
        case DRINK_ESPRESSO:  out->drink_type = 1; break;
        case DRINK_AMERICANO: out->drink_type = 2; break;
        case DRINK_LATTE:     out->latte_active = 1; break;
        }
    }
    if (s.state == ST_MILK_CLEAN) {
        out->milk_state = 3;
    } else if (is_milk_foaming()) {
        out->milk_state = 2;
    } else {
        out->milk_state = is_milk_step() ? 1 : 0;
    }
}

/* 2장, 7.7 */
static int32_t fault_code_output(void)
{
    if (s.state == ST_OFF && !s.show_fault_in_off) {
        return FAULT_NONE;
    }
    if (s.fault != FAULT_NONE) {
        return s.fault;
    }
    return s.unit_jammed ? FAULT_UNIT_JAM : FAULT_NONE;
}

/* 8.1, 5.10, 13.1 */
static void write_service_lamps(const ctrl_in_t *in, ctrl_out_t *out)
{
    const bool on = s.state != ST_OFF;

    out->need_water = (on && (water_low(in) || s.short_water_lamp > 0 ||
                              /* 차례가 된 아메리카노가 물 때문에 막힘 (14.3) */
                              (s.queue_blocked_cycles > 0 && first_order_short_of_water(in))))
                      ? 1 : 0;
    out->need_tray = (on && tray_problem(in)) ? 1 : 0;
    out->need_grounds = (on && grounds_full()) ? 1 : 0;
    out->need_milk_clean = (on && s.milk_clean_due) ? 1 : 0;
    out->need_descale = (on && s.pumped_total_dml >= DESCALE_DUE_DML) ? 1 : 0;
    if (s.short_water_lamp > 0) {
        s.short_water_lamp--;
    }
}

/* 유닛을 보내는 중임. 히터가 꺼지기를 기다리거나 빼다가 잠깐 세운 주기도 포함하고,
 * 커피가 일시 정지했거나 찌꺼기통이 없어 멈춘 동안(8.3, 8.5)은 뺀다. */
static bool is_unit_moving(const ctrl_in_t *in)
{
    return s.move_target != MOTOR_STOP && !is_brew_paused(in) && in->grounds_present;
}

/* 커피 만들기나 유닛 정리에서 유닛 모터를 돌릴 방향 */
static int32_t motor_output(const ctrl_in_t *in)
{
    return is_unit_moving(in) && may_run_motor(in, s.last_motor) ? move_direction(in) : MOTOR_STOP;
}

/* 분쇄 중이거나, 분쇄할 차례인데 히터가 꺼지기를 기다림 */
static bool is_grind_turn(const ctrl_in_t *in)
{
    return s.state == ST_BREW && !is_brew_paused(in) &&
           (s.brew == BREW_GRIND || (s.brew == BREW_WAIT_UNIT && s.clean == CLEAN_IDLE));
}

/* 이번 주기에는 유닛 정리를 하지 않았지만 다음 주기에 정리를 시작하며 모터를 켜게 됨
 * (12.3의 4). 정리를 한 주기에는 할 일이 남아 있으면 이미 시작했으므로 해당하지 않는다. */
static bool cleaning_starts_next(const ctrl_in_t *in)
{
    if (s.state == ST_OFF || s.state == ST_FAULT || s.state == ST_BREW ||
        s.unit_jammed || !in->grounds_present || s.clean != CLEAN_IDLE) {
        return false;
    }
    return in->unit_at_home ? s.grounds_left : !s.pressure_left;
}

/* 절전이면 그라인더와 유닛 모터가 히터보다 먼저다 (12.3) */
static bool heater_must_yield(const ctrl_in_t *in)
{
    return in->power_save_sw &&
           (is_unit_moving(in) || is_grind_turn(in) || cleaning_starts_next(in));
}

/* 12.1 */
static int32_t total_load_w(const ctrl_out_t *out)
{
    return (out->heater_on ? HEATER_W : 0) + (out->grinder_on ? GRINDER_W : 0) +
           (out->unit_motor != MOTOR_STOP ? UNIT_MOTOR_W : 0) + (out->pump_on ? PUMP_W : 0);
}

static void write_outputs(const ctrl_in_t *in, ctrl_out_t *out)
{
    const bool pumping = is_pumping(in);
    const bool grinding = s.brew == BREW_GRIND && is_grind_turn(in) &&
                          may_run_motor(in, s.last_grinder);
    const bool to_brew_side = is_extracting() || is_rinsing();
    const int32_t motor = motor_output(in);

    write_state_display(out);
    write_service_lamps(in, out);
    write_drink_display(out);
    out->rinse_active = is_rinsing() ? 1 : 0;
    s.heater_demand = heater_wanted(in->boiler_temp_dc);
    out->heater_on = (s.heater_demand && !heater_must_yield(in)) ? 1 : 0;
    out->grinder_on = grinding ? 1 : 0;
    out->unit_motor = motor;
    out->pump_on = pumping ? 1 : 0;
    out->valve_brew = (pumping && to_brew_side) ? 1 : 0;
    out->valve_hot_water = (pumping && !to_brew_side) ? 1 : 0;
    out->valve_steam = (s.state == ST_STEAM || is_foam_flowing()) ? 1 : 0;
    out->valve_milk = (s.state == ST_MILK_CLEAN || is_foam_flowing()) ? 1 : 0;

    out->queue_count = s.queue_count;
    out->fault_code = fault_code_output();
    out->load_w = total_load_w(out);

    s.last_fault_code = out->fault_code;
    s.last_homing = motor == MOTOR_HOME && !s.move_backing;
    s.last_pump = pumping;
    s.last_grinder = grinding;
    s.last_motor = motor != MOTOR_STOP;
    if (out->heater_on) {
        s.heater_off_cycles = 0;
    } else if (s.heater_off_cycles < HEATER_OFF_WAIT_CYCLES) {
        s.heater_off_cycles++;
    }
}

/* 음료 예약을 뺀 이번 주기의 동작을 하고 상태를 정한다 (1.3의 2~4) */
static void run_state(const ctrl_in_t *in, pressed_t *pressed)
{
    /* 석회 제거 중에는 고장 번호가 떠 있을 때만 전원 버튼을 받는다 (6.1) */
    const bool power = pressed->power && (!is_descaling() || s.unit_jammed);
    queue_action_t queue;
    bool ack;

    /* 오래 쓰지 않은 것도 전원 버튼을 누른 것으로 본다 (6.3). 끄는 중의 누름은 무시한다. */
    if ((power || s.idle_cycles >= AUTO_OFF_CYCLES) && !is_shutting_down()) {
        clear_queue();               /* 14.5 */
        if (s.state == ST_BREW) {
            s.off_reserved = true;
        } else if (s.state == ST_OFF) {
            power_on(in);
            return;
        } else {
            begin_shutdown(in);
            if (s.state != ST_OFF && !handle_new_faults(in)) {
                run_cleaning(in);    /* 하던 정리를 끊지 않는다 (3.3) */
            }
            return;
        }
    }
    /* 확인 버튼은 고장 번호가 이미 떠 있을 때만 받는다 (7.6) */
    ack = pressed->ack && s.last_fault_code != FAULT_NONE;
    if (s.state == ST_OFF) {
        if (ack) {
            acknowledge_in_off(in);
        }
        return;
    }
    if (s.state == ST_FAULT) {
        if (ack) {
            acknowledge_stop_fault(in);
        }
        return;
    }
    if (handle_new_faults(in)) {
        return;
    }
    if (ack) {                       /* 여기서 떠 있는 고장은 유닛 걸림뿐이다 */
        s.unit_jammed = false;
        s.descale_held = false;
        forget_display_if_cleared();
        ignore_coffee_buttons(pressed);
        if (s.state == ST_READY && s.start_rinse_due) {
            enter_ready(in);         /* 미뤄 둔 켤 때 헹굼 */
            run_cleaning(in);
            return;
        }
    }
    queue = advance_queue(in, pressed);
    switch (s.state) {
    case ST_PREHEAT:
        run_preheat(in);
        break;
    case ST_READY:
        run_ready(in, pressed, queue);
        break;
    case ST_BREW:
        run_brew(in);
        break;
    case ST_HOT_WATER:
        run_hot_water(in, pressed->hot_water);
        break;
    case ST_MILK_CLEAN:
        run_milk_clean(in);
        break;
    case ST_STEAM_HEAT:
    case ST_STEAM_READY:
    case ST_STEAM:
        run_steam(in, pressed->steam);
        break;
    case ST_COOL:
    case ST_OFF_COOL:
        run_cooling(in, pressed->milk_clean);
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
    case ST_DESCALE_POUR:
    case ST_DESCALE_SOAK:
    case ST_DESCALE_WAIT:
    case ST_DESCALE_RINSE:
        run_descale(in);
        break;
    case ST_OFF:
    case ST_FAULT:
        break;
    }
}

/* 이번 주기의 상태를 정하고, 그 뒤에 음료 예약을 받는다 (1.3) */
static void update_state(const ctrl_in_t *in, pressed_t *pressed)
{
    /* 예약을 받는 때는 주기를 시작할 때의 상태로 정한다 (14.2) */
    const bool queue_open = s.state == ST_BREW ||
                            (s.queue_count > 0 && (s.state == ST_READY || s.state == ST_PREHEAT));

    if (pressed->cancel) {
        clear_queue();
        if (queue_open) {
            ignore_coffee_buttons(pressed);
        }
    }
    run_state(in, pressed);
    if (!queue_open || s.off_reserved || s.state == ST_OFF || is_shutting_down() ||
        s.fault != FAULT_NONE || s.unit_jammed) {
        return;
    }
    if (pressed->espresso) {
        add_order(in, DRINK_ESPRESSO);
    }
    if (pressed->americano) {
        add_order(in, DRINK_AMERICANO);
    }
    if (pressed->latte) {
        add_order(in, DRINK_LATTE);
    }
}

/* 우유가 남은 시간과 세척 필요 (5.10). 상태는 직전 주기의 것이다. */
static void update_milk_memory(void)
{
    if (!s.milk_left || is_milk_foaming()) {
        s.milk_left_cycles = 0;
    } else if (s.milk_left_cycles < MILK_CLEAN_DUE_CYCLES) {
        s.milk_left_cycles++;
    }
    /* 10분이 되기 전에 시작한 라떼는 끝까지 만들고, 표시도 그 뒤에 정한다 */
    if (s.milk_left_cycles >= MILK_CLEAN_DUE_CYCLES &&
        !(s.state == ST_BREW && s.drink == DRINK_LATTE)) {
        s.milk_clean_due = true;
    }
}

/* 상태가 바뀌기 전, 꺼짐에서도 매 주기 먼저 한다 (1.3) */
static void update_memory(const ctrl_in_t *in)
{
    /* 유닛이 원위치 방향으로 돌아 도착했으면 원두를 버린 것이다 (3.4) */
    if (s.last_homing && in->unit_at_home) {
        s.grounds_left = false;
        s.pressure_left = false;
    }
    /* 식힘 필요 (4.5, bugs/2.md 1). 커피용 가열은 93.0℃에서 멈추므로, 켰을 때 95.0℃를
     * 넘으면 스팀으로 데워진 것이다. 전에 스팀을 썼는지는 정전 등으로 모를 수 있어
     * 기억에 기대지 않고 온도로 정한다. */
    if (s.state == ST_PREHEAT && in->boiler_temp_dc > TEMP_COOLED_DC) {
        s.cooling_needed = true;
    } else if (!is_steam_state() && !is_milk_step() && in->boiler_temp_dc <= TEMP_COOLED_DC) {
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
    /* 쓰지 않은 시간 (6.3). 처음 준비가 된 뒤, 커피, 온수, 스팀, 우유 세척, 석회 제거를
     * 쓰지 않는 동안만 센다. 새 물 기다리기는 준비가 된 적이 없어도 센다. 여기서 상태는
     * 직전 주기의 것이다. */
    if (s.state == ST_DESCALE_WAIT ||
        (s.been_ready &&
         (s.state == ST_READY || s.state == ST_PREHEAT || s.state == ST_COOL ||
          s.state == ST_FAULT))) {
        s.idle_cycles++;
    } else {
        s.idle_cycles = 0;
    }
    update_milk_memory();
    if (s.queue_gap_cycles < QUEUE_GAP_CYCLES) {
        s.queue_gap_cycles++;
    }
    /* 새 물을 기다리다 꺼졌거나 고장이 난 동안에 물통을 뺀 것도 친다 (13.5) */
    if (s.descaler_left && s.descale_step == ST_DESCALE_WAIT && !in->tank_present) {
        s.descale_tank_removed = true;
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
    pressed.latte = detect_press(in->btn_latte, &s.prev_latte);
    pressed.milk_clean = detect_press(in->btn_milk_clean, &s.prev_milk_clean);
    pressed.descale = detect_press(in->btn_descale, &s.prev_descale);
    pressed.cancel = detect_press(in->btn_cancel, &s.prev_cancel);
    pressed.ack = detect_press(in->btn_ack, &s.prev_ack);

    measure_flow(in);
    update_memory(in);
    update_state(in, &pressed);
    write_outputs(in, out);
}

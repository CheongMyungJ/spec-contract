#include "controller.h"

/* 시간 단위는 모두 제어 주기(100ms) */
#define TEMP_TARGET_DC     930  /* 히터 끔, 예열 완료 */
#define TEMP_REHEAT_DC     920  /* 이 밑으로 식으면 히터 다시 켬 */
#define TEMP_NOT_READY_DC  880  /* 이보다 식으면 준비 상태를 거둔다 */
#define TEMP_STEAM_DC      1300 /* 스팀 준비 완료, 히터 끔 */
#define TEMP_STEAM_REHEAT_DC 1290 /* 스팀을 유지하는 동안 이 밑이면 다시 켬 */
#define TEMP_COOLED_DC     950  /* 식히기는 여기까지 */
#define TEMP_TOO_HOT_DC    1000 /* 이보다 뜨거우면 이유와 무관하게 식힌 뒤 추출 */
#define TEMP_SENSOR_MIN_DC 0    /* 이 값 이하이면 센서 고장 */
#define TEMP_SENSOR_MAX_DC 1600 /* 이 값을 넘으면 센서 고장 */
#define TEMP_OVERHEAT_DC   1450 /* 이 값을 넘으면 과열 */
#define TEMP_OVERHEAT_CLEAR_DC 1300 /* 과열은 여기까지 식어야 해제할 수 있다 */
#define GRIND_WEAK_TICKS   50   /* 한 잔 분량의 분쇄 시간 */
#define GRIND_NORMAL_TICKS 70
#define GRIND_STRONG_TICKS 90
#define GRIND_MAX_TICKS    100  /* 추출 유닛에 한 번에 들어가는 원두 */
#define RELIEF_TICKS       20
#define ESPRESSO_DML       400  /* 한 잔 */
#define AMERICANO_WATER_DML 1200 /* 한 잔 */
#define HOT_WATER_DML      2000
#define MOVE_LIMIT_TICKS   80   /* 유닛이 이 안에 도착하지 않으면 뺐다가 다시 보낸다 */
#define BACK_OFF_TICKS     10   /* 반대쪽으로 빼는 시간 */
#define MOVE_RETRIES       2    /* 이만큼 다시 보내도 안 되면 걸린 것 */
#define NO_FLOW_TICKS      30   /* 펌프를 돌리는데 물이 이만큼 계속 안 흐르면 급수 이상 */
#define PUMP_LIMIT_TICKS   1200 /* 한 잔 */
#define HOT_WATER_LIMIT_TICKS 6000 /* 온수와 식히기 물에 함께 쓴다 */
#define STEAM_READY_LIMIT_TICKS 1800
#define STEAM_ON_LIMIT_TICKS 1200
#define TANK_MIN_ML        100  /* 이 밑이면 물 보충 */
#define WATER_SHORT_TICKS  50   /* 물이 모자라 음료를 거절했을 때 표시하는 시간 */
#define RINSE_DML          300
#define RINSE_LIMIT_TICKS  900
#define RINSE_SKIP_DC      600  /* 켤 때 이만큼 남아 있으면 헹구지 않는다 */
#define OFF_WAIT_TICKS     600  /* 끌 때 헹굴 수 있게 되기를 기다리는 시간 */
#define AUTO_OFF_TICKS     18000 /* 30분 */
#define GROUNDS_MAX_CUPS   10
#define GROUNDS_EMPTY_TICKS 50  /* 찌꺼기통을 이만큼 뺐다 끼우면 비운 것 */
#define MILK_FOAM_TICKS    200  /* 한 잔 */
#define MILK_REST_TICKS    30   /* 2잔이면 한 잔 분량을 내고 이만큼 쉰다 */
#define MILK_WAIT_LIMIT_TICKS 1800 /* 빠진 우유통을 스팀 온도로 기다리는 시간 */
#define MILK_CLEAN_TICKS   150
#define MILK_DIRTY_TICKS   6000 /* 마지막 라떼 뒤 10분 */
#define HEATER_OFF_TICKS   10   /* 절전: 히터가 꺼진 지 이만큼 지나야 그라인더/유닛 모터를 켠다 */
#define DESCALE_DUE_DML    500000 /* 펌프로 이만큼 내보내면 석회 제거 표시 */
#define DESCALE_HOLD_TICKS 30   /* 석회 제거 버튼을 이만큼 누르고 있으면 시작 */
#define DESCALE_CYCLES     4
#define DESCALE_DML        1000 /* 한 번에 내보내는 세정액 */
#define DESCALE_SOAK_TICKS 3000
#define DESCALE_RINSE_DML  3000
#define DESCALE_TEMP_DC    600  /* 석회 제거 중에 유지하는 온도. 히터 끔 */
#define DESCALE_REHEAT_DC  580  /* 석회 제거 중에 이 밑으로 식으면 히터 켬 */
#define QUEUE_MAX          2    /* 예약할 수 있는 음료 */
#define QUEUE_GAP_TICKS    50   /* 앞의 음료가 끝난 뒤 컵을 바꿀 시간 */
#define QUEUE_WATER_LIMIT_TICKS 1800 /* 차례가 된 예약이 물을 기다리는 시간 */
#define HEATER_W           1300
#define GRINDER_W          250
#define UNIT_MOTOR_W       200
#define PUMP_W             60

typedef enum {
    ST_OFF,
    ST_IDLE,    /* 원위치에서 쉬는 중 (예열/준비는 warm으로 구분) */
    ST_GRIND,
    ST_PRESS,   /* 압착 위치로. making이 아니면 남은 원두를 버리러 가는 중 */
    ST_PUMP,
    ST_RELIEF,  /* 압력이 빠지기를 기다림 */
    ST_HOME,    /* 유닛을 원위치로 */
    ST_ADDING,  /* 유닛은 돌아왔고 아메리카노 온수나 라떼 우유가 남음. service가 내보낸다 */
    ST_RINSE    /* 유닛을 원위치에 두고 추출 쪽을 헹구는 중 */
} state_t;

typedef enum {
    DRINK_NONE = 0,
    DRINK_ESPRESSO = 1,
    DRINK_AMERICANO = 2,
    DRINK_LATTE             /* 내부 구분용. drink_type이 아니라 latte_active로 표시한다 */
} drink_t;

/* 온수/스팀/우유. 유닛의 움직임(state_t)과 따로 진행된다. */
typedef enum {
    SV_NONE,
    SV_HOT_WATER,
    SV_STEAM_HEAT,
    SV_STEAM_READY,
    SV_STEAM_ON,
    SV_COOL,        /* 온수 노즐로 물을 흘려 보일러를 식히는 중 */
    SV_MILK_HEAT,   /* 라떼: 스팀 온도로 데우는 중 */
    SV_MILK_FOAM,   /* 라떼: 우유와 스팀을 내보내는 중. 잔 사이에는 닫고 쉰다 */
    SV_MILK_CLEAN
} service_t;

/* 석회 제거. DS_NONE이 아니면 보일러에 세정액이 남아 있는 것이므로, 새 물로 다 헹굴 때까지
 * 고장이 나거나 전원을 꺼도 DS_NONE으로 돌아가지 않는다. 값은 descale_state 표시와 같다. */
typedef enum {
    DS_NONE = 0,
    DS_PUMP = 1,
    DS_SOAK = 2,
    DS_WAIT_WATER = 3,
    DS_RINSE = 4
} descale_t;

typedef enum {
    FAULT_NONE = 0,
    FAULT_SENSOR = 1,
    FAULT_OVERHEAT = 2,
    FAULT_NO_FLOW = 3,
    FAULT_UNIT_JAM = 4
} fault_t;

static state_t state;
static int32_t ticks;          /* 현재 상태에 들어온 뒤 지난 주기 수 */
static int32_t move_retries;   /* ST_PRESS/ST_HOME에서 뺐다가 다시 보낸 횟수 */
static int32_t backing_off;    /* 1 = 걸린 유닛을 반대쪽으로 빼는 중 */
static int32_t back_off_stop;  /* 1 = 빼다가 반대쪽 끝에 닿으면 모터를 멈춤 */
static fault_t fault;          /* 확인 버튼으로만 해제된다. 전원을 꺼도 유지된다 */
static int32_t unit_jammed;    /* 유닛 걸림이 해제되지 않음. 다른 고장이 표시되는 동안에도 남는다 */
static service_t service;
static int32_t service_ticks;  /* 현재 service에 들어온 뒤 지난 주기 수 */
static int32_t too_hot;        /* 1 = 추출 온도로 식어야 함. 전원을 꺼도 유지된다 */
static int32_t steam_used;     /* 1 = 스팀 때문에 뜨거움. 전원을 꺼도 유지된다 */
static int32_t making;         /* 1 = 음료를 만드는 중 (RELIEF/HOME 구분용) */
static drink_t drink;          /* 만드는 음료. 잔 수와 함께 버튼을 누른 순간에 정해진다 */
static int32_t grind_ticks;    /* 이번 분쇄 시간. 분쇄를 시작하는 순간의 다이얼로 정한다 */
static int32_t cups;           /* 한 번에 추출하는 잔 수 */
static int32_t add_water_dml;  /* 추출을 마친 뒤 더할 온수 */
static int32_t foam_ticks;     /* 추출을 마친 뒤 우유 거품을 낼 시간. 내보낸 만큼 줄어든다 */
static int32_t milk_flowing;   /* SV_MILK_FOAM에서 밸브가 열려 있음. 0 = 쉬거나, 첫 거품 전에 우유통을 기다림 */
static int32_t milk_resting;   /* SV_MILK_FOAM에서 두 잔 사이에 쉬는 중 */
static int32_t milk_used;      /* 만드는 중이거나 막 끝난 라떼가 우유를 내보냈음 */
static int32_t milk_dirty;     /* 1 = 우유를 쓴 뒤 씻지 않음. 전원을 꺼도 유지된다 */
static int32_t milk_dirty_ticks; /* 그 라떼가 끝난 뒤 지난 주기 수. 꺼져 있어도 센다 */
static int32_t need_milk_clean; /* 씻을 때까지 라떼를 막는다 */
static int32_t clean_pending;  /* 식히는 중에 누른 우유 세척. 식어서 준비가 되면 시작한다 */
static int32_t hot_water_dml;  /* SV_HOT_WATER의 목표량 */
static int32_t warm;           /* 1 = 예열이 끝나 준비된 보일러 */
static int32_t start_at_home;  /* 원위치로 돌아오면 바로 분쇄 시작 */
static int32_t turning_off;    /* 하던 일(음료, 유닛 복귀, 헹굼)을 끝내고 꺼짐 */
static int32_t rinse_pending;  /* 켠 뒤의 헹굼을 아직 시작하지 않음 */
static int32_t coffee_made;    /* 켠 뒤로 커피를 추출한 적이 있어 끌 때 헹궈야 함 */
static int32_t off_wait_ticks; /* 끄는 중에 헹굴 수 없어 기다린 주기 수 */
static int32_t was_ready;      /* 켠 뒤로 준비가 된 적이 있음 */
static int32_t idle_ticks;     /* 아무도 쓰지 않은 주기 수 */
static int32_t volume_dml;
static int32_t pump_running;   /* 지난 주기의 펌프 출력 */
static int32_t no_flow_ticks;  /* 펌프를 돌리는데 물이 계속 안 흐른 주기 수 */
static int32_t since_pump;     /* 펌프가 멈춘 뒤 지난 주기 수 */
static int32_t heating;        /* 온도로 보아 데워야 함. 절전으로 히터를 잠시 꺼도 유지된다 */
static int32_t heater_off_ticks; /* 히터 출력이 꺼진 뒤 지난 주기 수. HEATER_OFF_TICKS까지 센다 */
static int32_t grinder_running; /* 지난 주기의 그라인더 출력 */
static int32_t motor_running;  /* 지난 주기의 유닛 모터 출력. 방향은 구분하지 않는다 */
static int32_t load_waiting;   /* 지난 주기에 절전 때문에 그라인더/유닛 모터를 켜지 못했음 */
static int32_t cool_flowing;   /* SV_COOL에서 물을 흘리는 중. 0 = 물 보충을 기다림 */
static int32_t paused;         /* 지난 주기에 통이 빠져 분쇄/추출을 멈춰 두었음 */
static int32_t water_ok;       /* 이번 주기의 물통/물받이 상태 */
static int32_t tray_ok;
static int32_t water_short_ticks; /* 거절한 음료의 물 보충 표시가 남은 주기 수 */
static int32_t water_short_ml; /* 그 음료에 필요한 물 */
static int32_t grounds_present;
static int32_t grounds_cups;   /* 찌꺼기통에 쌓인 잔 수. 전원을 꺼도 유지된다 */
static int32_t grounds_out_ticks; /* 찌꺼기통이 빠져 있은 주기 수 */
static int32_t puck;           /* 아직 통에 떨어지지 않은 원두의 잔 수. 전원을 꺼도 유지된다 */
static int32_t puck_moved;     /* 그 원두를 넣은 뒤 유닛이 원위치를 떠난 적이 있음 */
static descale_t descale;
static int32_t descale_hold_ticks; /* 준비 상태에서 버튼을 누르고 있은 주기 수. 0 = 누르기 시작하지 않음 */
static int32_t descale_ticks;  /* DS_SOAK에서 지난 주기 수 */
static int32_t descale_cycles; /* 세정액을 내보낸 횟수 */
static int32_t descale_dml;    /* 이번에 내보낸 세정액, 또는 지금까지 헹군 물 */
static int32_t descale_flowing; /* DS_PUMP에서 내보내는 중. 0 = 물통이나 물받이를 기다림 */
static int32_t descale_soaked; /* 네 번을 모두 마쳤음. 아니면 헹군 뒤에도 누적량을 지우지 않는다 */
static int32_t tank_swapped;   /* DS_WAIT_WATER가 된 뒤로 물통을 뺀 적이 있음 */
static int32_t pumped_dml;     /* 석회 제거를 마친 뒤로 펌프가 내보낸 물. 전원을 꺼도 유지된다 */
static drink_t queue_drink[QUEUE_MAX]; /* 만드는 중에 예약한 음료. [0]이 다음 차례 */
static int32_t queue_cups[QUEUE_MAX];  /* 버튼을 누른 순간의 잔 수 */
static int32_t queue_strength[QUEUE_MAX]; /* 버튼을 누른 순간의 다이얼 */
static int32_t queue_count;
static int32_t queue_water_ticks; /* 차례가 된 예약이 물이 모자라 기다린 주기 수 */
static int32_t queue_gap_ticks; /* 음료나 온수, 스팀이 끝난 뒤 지난 주기 수. QUEUE_GAP_TICKS까지 센다 */
static int32_t prev_power;
static int32_t prev_espresso;
static int32_t prev_americano;
static int32_t prev_hot_water;
static int32_t prev_steam;
static int32_t prev_ack;
static int32_t prev_latte;
static int32_t prev_milk_clean;
static int32_t prev_descale;
static int32_t prev_cancel;

static void enter(state_t next)
{
    state = next;
    ticks = 0;
    move_retries = 0;
    backing_off = 0;
}

static int temp_valid(int32_t t)
{
    return t > TEMP_SENSOR_MIN_DC && t <= TEMP_SENSOR_MAX_DC;
}

static int steam_active(void)
{
    return service == SV_STEAM_HEAT || service == SV_STEAM_READY ||
           service == SV_STEAM_ON;
}

static int milk_steaming(void)
{
    return service == SV_MILK_HEAT || service == SV_MILK_FOAM;
}

/* 보일러를 스팀 온도로 쓰는 중 */
static int at_steam_temp(void)
{
    return steam_active() || milk_steaming();
}

/* 꺼져 있는 동안에도 매 주기 부른다. */
static void update_supplies(const ctrl_in_t *in)
{
    water_ok = in->tank_present && in->tank_level_ml >= TANK_MIN_ML;
    tray_ok = in->tray_present && !in->tray_full;
    grounds_present = in->grounds_present != 0;

    if (in->tank_present && in->tank_level_ml >= water_short_ml) {
        water_short_ticks = 0;  /* 채웠으면 바로 끈다 */
    } else if (water_short_ticks > 0) {
        water_short_ticks--;
    }

    if (descale == DS_WAIT_WATER && !in->tank_present) {
        tank_swapped = 1;  /* 꺼져 있을 때 갈아도 똑같이 친다 */
    }

    if (!grounds_present) {
        if (grounds_out_ticks < GROUNDS_EMPTY_TICKS) {
            grounds_out_ticks++;
        }
    } else {
        if (grounds_out_ticks >= GROUNDS_EMPTY_TICKS) {
            grounds_cups = 0;
        }
        grounds_out_ticks = 0;
    }

    /* 유닛이 원위치로 돌아오면 찌꺼기가 떨어진다. 도중에 끈 잔은 다시 켜서
     * 유닛이 돌아올 때 센다. */
    if (puck && !in->unit_at_home) {
        puck_moved = 1;
    }
    if (puck && puck_moved && in->unit_at_home &&
        (state == ST_HOME || state == ST_IDLE || state == ST_OFF)) {
        grounds_cups += puck;
        puck = 0;
    }
}

static int grounds_full(void)
{
    return grounds_cups >= GROUNDS_MAX_CUPS;
}

/* 펌프로 물을 내보내는 일은 모두 아래 함수들로 막는다. 세정액이 남아 있으면 안 된다. */
static int hot_water_allowed(void)
{
    return descale == DS_NONE && water_ok && tray_ok;
}

/* 세척 물도 온수처럼 펌프로 내보내 물받이로 떨어진다. */
static int milk_clean_allowed(void)
{
    return hot_water_allowed();
}

/* 헹굼 물도 펌프로 내보내 물받이로 떨어진다. */
static int rinse_allowed(void)
{
    return descale == DS_NONE && water_ok && tray_ok;
}

static int coffee_allowed(void)
{
    return descale == DS_NONE && water_ok && tray_ok && grounds_present && !grounds_full();
}

static int latte_allowed(const ctrl_in_t *in)
{
    return coffee_allowed() && in->milk_present && !need_milk_clean;
}

/* 갈던 중에 멈춰 원두가 유닛에 남아 있다. 그 위에 또 갈면 넘치므로, 압착 위치까지
 * 갔다가 돌아와 버린다. 찌꺼기통이 없으면 끼울 때까지 미룬다(그동안 커피는 막혀 있다). */
static int need_purge(void)
{
    return puck && !puck_moved && grounds_present;
}

/* 모든 것을 멈춰야 하는 고장. 유닛 걸림은 커피만 막고 온수, 스팀, 히터는 그대로 쓴다. */
static int fault_stops_all(void)
{
    return fault != FAULT_NONE && fault != FAULT_UNIT_JAM;
}

/* 추출과 더할 온수에 쓸 물 */
static int32_t americano_water_ml(int32_t n)
{
    return (ESPRESSO_DML + AMERICANO_WATER_DML) * n / 10;
}

static int queue_water_short(const ctrl_in_t *in, int i)
{
    return !water_ok || (queue_drink[i] == DRINK_AMERICANO &&
                         in->tank_level_ml < americano_water_ml(queue_cups[i]));
}

/* 다음에 만들 예약의 자리. 우유통이 없으면 라떼는 건너뛰고,
 * 뒤의 커피를 시작할 때 예약에서 지운다. 뒤에 다른 커피가 없으면 우유통을 기다린다. */
static int queue_next(const ctrl_in_t *in)
{
    return queue_count > 1 && !in->milk_present &&
           queue_drink[0] == DRINK_LATTE && queue_drink[1] != DRINK_LATTE ? 1 : 0;
}

/* 다음 예약을 막는 것이 없어 온도와 시간만 맞으면 저절로 시작한다. 이동안은 준비가 아니다.
 * 막혀 있는 동안은 예약을 둔 채 온수, 스팀, 우유 세척을 쓸 수 있다. */
static int queue_waiting(const ctrl_in_t *in)
{
    int next = queue_next(in);

    if (queue_count == 0 || turning_off || clean_pending) {
        return 0;
    }
    if (queue_drink[next] == DRINK_LATTE) {
        return latte_allowed(in);
    }
    return coffee_allowed() && !queue_water_short(in, next);
}

static int32_t display_state(const ctrl_in_t *in)
{
    int jam = fault == FAULT_UNIT_JAM;

    if (state == ST_OFF) {
        return 0;
    }
    if (fault_stops_all()) {
        return 1;  /* 켜져 있지만 쓸 수 없음 */
    }
    if (descale != DS_NONE || making || (turning_off && !jam) || state == ST_RINSE ||
        (service != SV_NONE && service != SV_COOL)) {
        return 3;
    }
    if (jam) {
        /* 유닛이 필요한 정리와 헹굼, 끄기는 해제한 뒤로 미룬다 */
        return warm && !too_hot ? 2 : 1;
    }
    if (state == ST_PRESS || need_purge()) {
        return 1;
    }
    /* 켠 뒤의 헹굼을 마쳐야 준비다 */
    if (!warm || too_hot || rinse_pending) {
        return 1;
    }
    return queue_waiting(in) ? 3 : 2;  /* 곧 다음 예약을 시작한다 */
}

static int32_t display_service(void)
{
    if (fault_stops_all()) {
        return 0;
    }
    switch (service) {
    case SV_HOT_WATER:   return 1;
    case SV_STEAM_HEAT:  return 2;
    case SV_STEAM_READY: return 3;
    case SV_STEAM_ON:    return 4;
    case SV_COOL:        return 5;
    case SV_MILK_HEAT:
    case SV_MILK_FOAM:
    case SV_MILK_CLEAN:  return 0;  /* milk_state로 표시한다 */
    case SV_NONE:        break;
    }
    return state != ST_OFF && state != ST_RINSE && !making && descale == DS_NONE &&
           too_hot ? 5 : 0;
}

static void start_metering(void)
{
    volume_dml = 0;
}

/* 이번 주기의 유량을 더하고, 목표량을 채웠으면 1 */
static int metering_done(int32_t flow_dml, int32_t target_dml)
{
    volume_dml += flow_dml;
    return volume_dml >= target_dml;
}

/* 쉬는 중이거나 막 켰을 때 유닛을 원위치로. 펌프가 멈춘 지 2초가 안 됐으면
 * 남은 시간만 기다리고, 아니면 바로 움직인다. */
static void return_home(void)
{
    if (since_pump >= RELIEF_TICKS) {
        enter(ST_HOME);
    } else {
        enter(ST_RELIEF);
        ticks = since_pump;
    }
}

static int32_t grind_ticks_per_cup(int32_t strength)
{
    switch (strength) {
    case 1:  return GRIND_WEAK_TICKS;
    case 3:  return GRIND_STRONG_TICKS;
    default: return GRIND_NORMAL_TICKS;  /* 범위를 벗어난 값도 보통으로 */
    }
}

static int32_t cups_selected(const ctrl_in_t *in)
{
    return in->two_cup_sw ? 2 : 1;
}

/* 쓸 물이 모두 있는지. 모자라면 잠시 표시한다. */
static int water_enough(const ctrl_in_t *in, int32_t need_ml)
{
    if (in->tank_level_ml >= need_ml) {
        return 1;
    }
    if (water_ok) {  /* 아니면 물 보충 표시가 이미 켜져 있다 */
        water_short_ticks = WATER_SHORT_TICKS;
        water_short_ml = need_ml;
    }
    return 0;
}

/* 아메리카노는 추출과 온수에 쓸 물이 모두 있어야 시작한다. */
static int americano_water_enough(const ctrl_in_t *in, int32_t n)
{
    return water_enough(in, americano_water_ml(n));
}

static void start_order(drink_t type, int32_t n)
{
    making = 1;
    start_at_home = 1;
    drink = type;
    cups = n;
    add_water_dml = type == DRINK_AMERICANO ? AMERICANO_WATER_DML * cups : 0;
    foam_ticks = type == DRINK_LATTE ? MILK_FOAM_TICKS * cups : 0;
}

/* 지금 이 음료를 시작할 수 있는지. 아메리카노에 쓸 물이 모자라면 잠시 표시한다. */
static int drink_allowed(const ctrl_in_t *in, drink_t type, int32_t n)
{
    if (type == DRINK_LATTE) {
        return latte_allowed(in);
    }
    return coffee_allowed() &&
           (type != DRINK_AMERICANO || americano_water_enough(in, n));
}

/* 준비 상태에서처럼, 그 음료가 막혀 있을 때 누른 것은 받지 않는다. */
static void enqueue(drink_t type, const ctrl_in_t *in)
{
    if (queue_count < QUEUE_MAX && drink_allowed(in, type, cups_selected(in))) {
        queue_drink[queue_count] = type;
        queue_cups[queue_count] = cups_selected(in);
        queue_strength[queue_count] = in->strength;
        queue_count++;
        idle_ticks = 0;
    }
}

static void clear_queue(void)
{
    queue_count = 0;
    queue_water_ticks = 0;
}

static void remove_queued(int i)
{
    for (; i + 1 < queue_count; i++) {
        queue_drink[i] = queue_drink[i + 1];
        queue_cups[i] = queue_cups[i + 1];
        queue_strength[i] = queue_strength[i + 1];
    }
    queue_count--;
}

/* 취소 버튼. 고장으로 멈춰 있을 때도 받는다. */
static void cancel_queue(void)
{
    if (queue_count > 0) {
        clear_queue();
        idle_ticks = 0;
        water_short_ticks = 0;
    }
}

static void start_grind(int32_t strength)
{
    start_at_home = 0;
    grind_ticks = grind_ticks_per_cup(strength) * cups;
    if (grind_ticks > GRIND_MAX_TICKS) {
        grind_ticks = GRIND_MAX_TICKS;
    }
    puck = cups;
    puck_moved = 0;
    enter(ST_GRIND);
}

/* 더할 온수와 우유를 취소한다. 유닛은 하던 대로 원위치로 돌아간다. */
static void cancel_additions(void)
{
    add_water_dml = 0;
    foam_ticks = 0;
}

/* 고장으로 멈춘다. 해제하면 물을 다시 확인하고 남은 양부터 이어 간다. */
static void suspend_descale(void)
{
    descale_hold_ticks = 0;
    descale_flowing = 0;
    if (descale == DS_RINSE) {
        descale = DS_WAIT_WATER;
        tank_swapped = 1;
    }
}

/* 고장 때문에 도중에 전원을 끄면 세정액은 더 내보내지 않는다. 다시 켜면 새 물로 처음부터 헹군다. */
static void abort_descale(void)
{
    suspend_descale();
    descale_dml = 0;
    if (descale == DS_PUMP || descale == DS_SOAK) {
        descale = DS_WAIT_WATER;
        descale_soaked = 0;
        tank_swapped = 0;
    }
}

static void power_off(void)
{
    clear_queue();
    abort_descale();
    making = 0;
    drink = DRINK_NONE;
    cancel_additions();
    warm = 0;
    water_short_ticks = 0;
    start_at_home = 0;
    turning_off = 0;
    rinse_pending = 0;
    clean_pending = 0;
    service = SV_NONE;
    enter(ST_OFF);
}

static void enter_service(service_t next)
{
    service = next;
    service_ticks = 0;
    milk_flowing = 0;
    milk_resting = 0;
    start_metering();
}

static void start_hot_water(int32_t target_dml)
{
    enter_service(SV_HOT_WATER);
    hot_water_dml = target_dml;
}

static void start_rinse(void)
{
    rinse_pending = 0;
    start_metering();
    enter(ST_RINSE);
}

/* 켠 뒤의 헹굼을 지금 시작할지. 유닛이 원위치에 있을 때 부른다.
 * 물이나 물받이가 없으면 갖춰질 때까지 미룬다. */
static int rinse_due(int brew_temp_ok)
{
    return rinse_pending && rinse_allowed() && service == SV_NONE &&
           warm && !too_hot && brew_temp_ok;
}

/* 음료를 마쳤거나, 유닛이 원위치로 돌아왔다. */
static void finish(int warm_enough)
{
    if (turning_off) {
        if (!coffee_made) {
            power_off();
            return;
        }
        making = 0;
        drink = DRINK_NONE;
        enter(ST_IDLE);  /* 거기서 헹구고 끈다 */
        return;
    }
    if (making) {
        /* 음료를 만든 직후 조금 식은 정도면 바로 준비 */
        warm = warm_enough;
        making = 0;
        drink = DRINK_NONE;
        cancel_additions();
    }
    start_at_home = 0;
    enter(ST_IDLE);
}

static int cooled(int32_t temp)
{
    return temp_valid(temp) && temp <= TEMP_COOLED_DC;
}

static void start_cooling(int32_t temp)
{
    enter_service(cooled(temp) ? SV_NONE : SV_COOL);
    cool_flowing = water_ok;
}

/* 추출이 끝난 음료에 온수나 우유를 더하는 중 */
static int adding(void)
{
    return service == SV_HOT_WATER || milk_steaming();
}

/* 절전일 때 지금 그라인더나 유닛 모터를 켜기 시작하면 안 되면 1.
 * 이미 돌고 있던 것은 도중에 스위치를 켜도 멈추지 않고 히터만 끈다. */
static int must_wait_heater(const ctrl_in_t *in, int running)
{
    return in->power_save_sw && !running && heater_off_ticks < HEATER_OFF_TICKS;
}

/* 절전일 때 라떼는 우유 거품을 다 낼 때까지 유닛을 압착 위치에 둔다.
 * 유닛을 돌리면 히터를 꺼야 해서 데우기가 끊기기 때문이다. */
static int unit_waits_for_milk(const ctrl_in_t *in)
{
    return in->power_save_sw && state == ST_RELIEF && milk_steaming();
}

/* 유닛이 원위치에 있고 음료가 예약되어 있다. 절전으로 기다리는 동안은 아직 시작한 것이
 * 아니므로, 유닛을 기다릴 때처럼 다이얼을 바꾸거나 취소할 수 있다. */
static void begin_order(const ctrl_in_t *in, int warm_enough)
{
    if (!drink_allowed(in, drink, cups)) {
        finish(warm_enough);  /* 기다리는 사이 막혔으면 예약도 취소된다 */
    } else if (must_wait_heater(in, 0)) {
        enter(ST_IDLE);
    } else {
        start_grind(in->strength);
    }
}

/* 온도가 맞고 유닛도 원위치에 비어 있어 커피를 갈기 시작할 수 있다 */
static int brew_ready(const ctrl_in_t *in)
{
    return state == ST_IDLE && in->unit_at_home && !need_purge() && !making &&
           fault == FAULT_NONE && service == SV_NONE && !rinse_pending &&
           warm && !too_hot && temp_valid(in->boiler_temp_dc) &&
           in->boiler_temp_dc <= TEMP_TOO_HOT_DC;
}

static int queue_ready(const ctrl_in_t *in)
{
    return brew_ready(in) && queue_waiting(in);
}

/* 차례가 된 예약이 물을 너무 오래 기다렸으면, 물이 모자란 예약을 모두 지운다.
 * 세기 시작한 뒤에는 온수나 스팀을 써도 물을 채울 때까지 계속 센다. */
static void expire_queue(const ctrl_in_t *in)
{
    if (queue_count == 0 || !queue_water_short(in, queue_next(in))) {
        queue_water_ticks = 0;
        return;
    }
    if (queue_water_ticks == 0 && (!brew_ready(in) || queue_gap_ticks < QUEUE_GAP_TICKS)) {
        return;  /* 아직 차례가 아니다 */
    }
    if (++queue_water_ticks > QUEUE_WATER_LIMIT_TICKS) {
        for (int i = queue_count - 1; i >= 0; i--) {
            if (queue_water_short(in, i)) {
                remove_queued(i);
            }
        }
        queue_water_ticks = 0;
        water_short_ticks = 0;
    }
}

static void try_start_queued(const ctrl_in_t *in)
{
    int next;
    int32_t strength;

    expire_queue(in);
    next = queue_next(in);
    if (queue_count > 0 && queue_drink[next] == DRINK_AMERICANO) {
        /* 물이 모자라 기다리는 동안 계속 물 보충을 표시한다 */
        (void)americano_water_enough(in, queue_cups[next]);
    }
    if (!queue_ready(in) || queue_gap_ticks < QUEUE_GAP_TICKS || must_wait_heater(in, 0)) {
        return;
    }
    start_order(queue_drink[next], queue_cups[next]);
    strength = queue_strength[next];
    for (; next >= 0; next--) {
        remove_queued(next);  /* 건너뛴 라떼도 함께 지운다 */
    }
    idle_ticks = 0;
    start_grind(strength);
}

/* 만들던 것을 버리고 유닛을 멈춘다. 끄는 중이었는지, 켠 뒤의 헹굼이
 * 남았는지는 그대로 두어 해제한 뒤에 이어 간다. */
static void stop_unit(void)
{
    if (state == ST_RINSE && !turning_off) {
        rinse_pending = 1;  /* 마치지 못했으니 해제한 뒤 다시 헹군다 */
    }
    making = 0;
    drink = DRINK_NONE;
    start_at_home = 0;
    cancel_additions();
    water_short_ticks = 0;
    off_wait_ticks = 0;
    enter(ST_IDLE);
}

static void stop_all(void)
{
    stop_unit();
    clean_pending = 0;
    suspend_descale();
    enter_service(SV_NONE);
}

static void raise_fault(fault_t code)
{
    fault = code;
    idle_ticks = 0;
    if (code != FAULT_NO_FLOW) {
        clear_queue();  /* 급수 이상은 해제하면 예약을 이어서 만든다 */
    }
    stop_all();
}

/* 만들던 음료의 온수와 우유는 함께 버리고, 따로 쓰던 온수와 스팀, 식히기는 그대로 둔다. */
static void raise_unit_jam(int32_t temp)
{
    if (making && steam_used) {
        start_cooling(temp);  /* 라떼가 데워 놓은 보일러 */
    } else if (making) {
        enter_service(SV_NONE);
    }
    fault = FAULT_UNIT_JAM;
    unit_jammed = 1;
    idle_ticks = 0;
    clear_queue();
    stop_unit();
}

static void detect_faults(int32_t temp)
{
    if (state == ST_OFF || fault_stops_all()) {
        return;
    }
    if (!temp_valid(temp)) {
        raise_fault(FAULT_SENSOR);
    } else if (temp > TEMP_OVERHEAT_DC) {
        raise_fault(FAULT_OVERHEAT);
    } else if (no_flow_ticks >= NO_FLOW_TICKS) {
        int off_rinse = state == ST_RINSE && turning_off;

        raise_fault(FAULT_NO_FLOW);
        if (off_rinse) {
            power_off();  /* 고장은 꺼진 채로 남는다 */
        }
    }
}

/* 급수 이상과 유닛 걸림은 멈춘 채로는 알 수 없으므로, 해제하고 다시 움직여 본다. */
static int fault_cause_present(int32_t temp)
{
    return (fault == FAULT_SENSOR && !temp_valid(temp)) ||
           (fault == FAULT_OVERHEAT && temp > TEMP_OVERHEAT_CLEAR_DC);
}

/* 유닛이 아직 도착하지 않은 주기마다 부른다. 다시 보내도 안 되면 1 */
static int move_failed(int32_t at_opposite)
{
    if (backing_off) {
        if (ticks >= BACK_OFF_TICKS) {
            backing_off = 0;
            ticks = 0;
        }
        return 0;
    }
    if (ticks < MOVE_LIMIT_TICKS) {
        return 0;
    }
    if (move_retries >= MOVE_RETRIES) {
        return 1;
    }
    move_retries++;
    backing_off = 1;
    /* 출발한 자리에 붙어 있으면 스위치와 무관하게 1초 흔들어 준다 */
    back_off_stop = !at_opposite;
    ticks = 0;
    return 0;
}

static int32_t unit_motor_output(const ctrl_in_t *in)
{
    int pressing = state == ST_PRESS;
    int at_target = pressing ? in->unit_at_press : in->unit_at_home;
    int at_opposite = pressing ? in->unit_at_home : in->unit_at_press;

    if (state != ST_PRESS && state != ST_HOME) {
        return 0;
    }
    if (backing_off) {
        return at_opposite && back_off_stop ? 0 : pressing ? 2 : 1;
    }
    return at_target ? 0 : pressing ? 1 : 2;
}

/* 끄는 중이고 유닛은 원위치에 있다. 보일러가 식고 물과 물받이가 갖춰졌으면 헹군다. */
static void try_off_rinse(int32_t temp)
{
    if (rinse_allowed() && service == SV_NONE && (!too_hot || cooled(temp))) {
        start_rinse();
    }
}

/* 끄는 중에 헹굴 수 없는 채로 너무 오래 기다렸으면 1.
 * 물과 물받이가 있고 물을 흘려 식히는 중이면 세지 않는다. */
static int off_wait_expired(int32_t temp)
{
    int cannot_cool = service == SV_COOL ? !cool_flowing : too_hot && !cooled(temp);

    if (turning_off && !making && fault == FAULT_NONE && state != ST_RINSE &&
        (!rinse_allowed() || cannot_cool)) {
        off_wait_ticks++;
    } else {
        off_wait_ticks = 0;
    }
    return off_wait_ticks >= OFF_WAIT_TICKS;
}

/* 세정액을 내보내거나 담가 두는 동안(기다리는 동안도)은 전원 버튼을 무시한다. */
static int descale_ignores_off(void)
{
    return descale == DS_PUMP || descale == DS_SOAK;
}

/* 켜져 있을 때 전원 버튼을 눌렀거나 오래 쓰지 않았다.
 * 하던 일을 그대로 이어 가면 0, 이번 주기에 멈추었으면 1 */
static int request_off(const ctrl_in_t *in)
{
    clear_queue();  /* 만들던 음료까지만 만들고 끈다 */
    if (descale != DS_NONE) {
        power_off();  /* 세정액이 남아 있으니 추출 쪽을 헹구지 않는다 */
        return 1;
    }
    if (state == ST_GRIND) {
        turning_off = 1;  /* 만들던 음료는 끝낸다 */
        return 0;
    }
    if (turning_off && !making) {
        return 0;  /* 이미 끄는 중 */
    }
    if (!coffee_made) {
        power_off();
        return 1;
    }
    /* 하던 일을 멈추고, 유닛을 원위치로 돌려 헹군 뒤 끈다 */
    turning_off = 1;
    clean_pending = 0;
    making = 0;
    drink = DRINK_NONE;
    start_at_home = 0;
    cancel_additions();
    water_short_ticks = 0;
    if (!at_steam_temp() && !too_hot) {
        enter_service(SV_NONE);
    } else if (service != SV_COOL) {
        start_cooling(in->boiler_temp_dc);
    }
    if (in->unit_at_home) {
        enter(ST_IDLE);
        if (!need_purge()) {
            try_off_rinse(in->boiler_temp_dc);
        }
    } else if (state != ST_HOME) {
        return_home();
    }
    return 1;
}

static void update_service(const ctrl_in_t *in, int hot_water_edge, int steam_edge)
{
    int32_t temp = in->boiler_temp_dc;

    service_ticks++;
    switch (service) {
    case SV_NONE:
        service_ticks = 0;
        break;
    case SV_HOT_WATER:
        if (hot_water_edge || !in->tank_present ||
            metering_done(in->flow_dml, hot_water_dml) ||
            service_ticks >= HOT_WATER_LIMIT_TICKS) {
            enter_service(SV_NONE);
        }
        break;
    case SV_STEAM_HEAT:
        if (steam_edge) {
            start_cooling(temp);
        } else if (temp >= TEMP_STEAM_DC) {
            enter_service(SV_STEAM_READY);
        }
        break;
    case SV_STEAM_READY:
        if (steam_edge) {
            enter_service(SV_STEAM_ON);
        } else if (service_ticks >= STEAM_READY_LIMIT_TICKS) {
            start_cooling(temp);
        }
        break;
    case SV_STEAM_ON:
        if (steam_edge || service_ticks >= STEAM_ON_LIMIT_TICKS) {
            start_cooling(temp);
        }
        break;
    case SV_COOL:
        if (cooled(temp)) {
            enter_service(SV_NONE);
        } else if (!in->tank_present) {
            cool_flowing = 0;
        } else if (!cool_flowing) {
            /* 물이 없으면 펌프 없이 식히다가, 채워지면 흘리기 시작한다 */
            service_ticks = 0;
            cool_flowing = water_ok;
        } else if (service_ticks >= HOT_WATER_LIMIT_TICKS) {
            if (water_ok) {
                /* 물이 있는데도 안 되면 그만둔다. too_hot이 남아 저절로 식기를 기다린다 */
                enter_service(SV_NONE);
            } else {
                cool_flowing = 0;
            }
        }
        break;
    case SV_MILK_HEAT:
        if (temp >= TEMP_STEAM_DC) {
            enter_service(SV_MILK_FOAM);
            milk_flowing = in->milk_present != 0;
        }
        break;
    case SV_MILK_FOAM:
        if (milk_flowing) {
            foam_ticks--;
            if (foam_ticks <= 0 || !in->milk_present) {
                start_cooling(temp);  /* 우유통을 빼면 남은 거품은 버린다 */
            } else if (foam_ticks % MILK_FOAM_TICKS == 0) {
                milk_flowing = 0;
                milk_resting = 1;
                service_ticks = 0;
            }
        } else if (milk_resting) {
            if (!in->milk_present) {
                start_cooling(temp);
            } else if (service_ticks >= MILK_REST_TICKS) {
                milk_resting = 0;
                milk_flowing = 1;
            }
        } else if (in->milk_present) {
            milk_flowing = 1;
        } else if (service_ticks >= MILK_WAIT_LIMIT_TICKS) {
            start_cooling(temp);
        }
        break;
    case SV_MILK_CLEAN:
        if (service_ticks >= MILK_CLEAN_TICKS) {
            milk_dirty = 0;
            need_milk_clean = 0;
            enter_service(SV_NONE);
        } else if (!in->tank_present) {
            enter_service(SV_NONE);  /* 다 씻지 못했으니 씻은 것으로 치지 않는다 */
        }
        break;
    }
}

static void start_descale(void)
{
    clear_queue();  /* 막힌 채 남은 예약이 한참 뒤에 시작되지 않게 한다 */
    descale = DS_PUMP;
    descale_cycles = 0;
    descale_dml = 0;
    descale_flowing = 1;
    descale_soaked = 0;
    turning_off = 0;  /* 유닛 걸림 때문에 미뤄 둔 끄기는 거둔다 */
}

/* 준비 상태에서 누르기 시작해 준비 상태인 채로 3초를 채워야 한다.
 * 그때 막혀 있으면 다른 버튼처럼 무시하고, 다시 눌러야 한다. */
static void update_descale_button(const ctrl_in_t *in, int edge, int can_start)
{
    if (!in->btn_descale || !can_start || making || service != SV_NONE) {
        descale_hold_ticks = 0;
    } else if (edge || descale_hold_ticks > 0) {
        descale_hold_ticks++;
    }
    if (descale_hold_ticks >= DESCALE_HOLD_TICKS) {
        descale_hold_ticks = 0;
        /* 네 번 내보낼 세정액이 모두 있어야 시작한다 */
        if (water_enough(in, DESCALE_DML * DESCALE_CYCLES / 10) && hot_water_allowed()) {
            start_descale();
            idle_ticks = 0;
        }
    }
}

static void update_descale(const ctrl_in_t *in)
{
    switch (descale) {
    case DS_NONE:
        break;
    case DS_PUMP:
        if (!descale_flowing) {
            descale_flowing = water_ok && tray_ok;
            break;
        }
        descale_dml += in->flow_dml;
        if (descale_dml >= DESCALE_DML) {
            descale_flowing = 0;
            descale_cycles++;
            descale_ticks = 0;
            descale = DS_SOAK;
        } else if (!water_ok || !tray_ok) {
            descale_flowing = 0;  /* 풀리면 남은 양을 마저 내보낸다 */
        }
        break;
    case DS_SOAK:
        if (descale_ticks < DESCALE_SOAK_TICKS) {
            descale_ticks++;
        }
        if (descale_ticks < DESCALE_SOAK_TICKS) {
            break;
        }
        if (descale_cycles >= DESCALE_CYCLES) {
            descale = DS_WAIT_WATER;
            descale_dml = 0;
            descale_soaked = 1;
            tank_swapped = !in->tank_present;
        } else if (water_ok && tray_ok) {
            descale = DS_PUMP;
            descale_dml = 0;
            descale_flowing = 1;
        }
        break;
    case DS_WAIT_WATER:
        /* 남은 헹굼에 쓸 물이 모두 있어야 한다. 모자란 동안 계속 물 보충을 표시한다. */
        if (tank_swapped && water_ok &&
            water_enough(in, (DESCALE_RINSE_DML - descale_dml + 9) / 10) && tray_ok) {
            descale = DS_RINSE;
        }
        break;
    case DS_RINSE:
        descale_dml += in->flow_dml;
        if (descale_dml >= DESCALE_RINSE_DML) {
            descale = DS_NONE;
            if (descale_soaked) {
                pumped_dml = 0;
            }
        } else if (!in->tank_present) {
            descale = DS_WAIT_WATER;  /* 다시 끼우면 남은 양을 마저 헹군다 */
            tank_swapped = 1;
        }
        break;
    }
}

/* 꺼져 있는 동안에도 불러서, 껐다 켜도 뜨거운 보일러로 추출하지 않게 한다. */
static void update_too_hot(int32_t temp)
{
    if (at_steam_temp()) {
        too_hot = 1;
        steam_used = 1;
    } else if (temp_valid(temp)) {
        if (cooled(temp)) {
            too_hot = 0;
            steam_used = 0;
        } else if (temp > TEMP_TOO_HOT_DC && !making) {
            too_hot = 1;
        }
    }
}

/* 우유 라인이 씻지 않은 채 지난 시간. 꺼져 있거나 고장이어도 매 주기 부른다.
 * 새 라떼를 만드는 동안에는 표시를 미루고, 우유를 내보냈으면 끝난 때부터 다시 센다. */
static void update_milk_line(void)
{
    if (milk_flowing) {
        milk_used = 1;
        milk_dirty = 1;
    }
    if (milk_used) {
        milk_dirty_ticks = 0;
        milk_used = drink == DRINK_LATTE;
    } else if (milk_dirty && milk_dirty_ticks < MILK_DIRTY_TICKS) {
        milk_dirty_ticks++;
    }
    if (milk_dirty && milk_dirty_ticks >= MILK_DIRTY_TICKS &&
        drink != DRINK_LATTE && service != SV_MILK_CLEAN) {
        need_milk_clean = 1;
    }
}

/* 아무도 쓰지 않은 시간을 센다. 기기가 동작을 하는 동안은 쓰는 것으로 보고,
 * 사람이나 물, 온도를 기다리며 멈춰 있는 시간은 센다. 버튼은 실제로 무엇을
 * 시작하거나 멈췄을 때만 쓴 것이다. 켠 뒤 처음 준비가 되면 거기서부터 센다. */
static void update_idle(const ctrl_in_t *in, int steam_edge)
{
    int milk_waiting = (state == ST_ADDING || unit_waits_for_milk(in)) &&
                       milk_steaming() && !milk_flowing;
    int busy = (making && !paused && !milk_waiting) || state == ST_RINSE ||
               service == SV_HOT_WATER || service == SV_MILK_CLEAN || service == SV_STEAM_ON ||
               descale_flowing || descale == DS_RINSE ||
               (descale == DS_SOAK && descale_ticks < DESCALE_SOAK_TICKS);

    if (!was_ready && display_state(in) == 2) {
        was_ready = 1;
        idle_ticks = 0;
    }
    if (state == ST_OFF || busy || (steam_active() && steam_edge)) {
        idle_ticks = 0;
    } else {
        idle_ticks++;
    }
}

static void update_since_pump(void)
{
    if ((state == ST_PUMP && !paused) || state == ST_RINSE) {
        since_pump = 0;
    } else if (since_pump < RELIEF_TICKS) {
        since_pump++;
    }
}

static void power_on(const ctrl_in_t *in)
{
    int32_t temp = in->boiler_temp_dc;

    heating = 1;
    rinse_pending = !temp_valid(temp) || temp < RINSE_SKIP_DC;
    was_ready = 0;
    idle_ticks = 0;
    coffee_made = 0;
    if (steam_used) {
        start_cooling(temp);
    }
    /* 추출 도중 꺼졌을 수 있으므로 유닛부터 원위치로 돌린다 */
    if (in->unit_at_home || unit_jammed) {
        enter(ST_IDLE);
    } else {
        return_home();
    }
}

/* 모두 멈추는 고장이 난 동안 update_state 대신 부른다. 전원, 확인, 취소 버튼만 받는다. */
static void update_fault(const ctrl_in_t *in, int power_edge, int ack_edge, int cancel_edge)
{
    int cleared = 0;

    if (cancel_edge) {
        cancel_queue();
    }
    if (state != ST_OFF && (power_edge || ++idle_ticks >= AUTO_OFF_TICKS)) {
        power_off();  /* 펌프를 돌릴 수 없으니 헹구지 않고 바로 끈다 */
        return;
    }
    if (ack_edge && !fault_cause_present(in->boiler_temp_dc)) {
        fault = unit_jammed ? FAULT_UNIT_JAM : FAULT_NONE;
        idle_ticks = 0;
        cleared = 1;
    }
    if (state == ST_OFF) {
        if (power_edge) {
            power_on(in);
            if (!cleared) {
                stop_all();  /* 해제하지 않은 고장은 다시 켜도 남아 있다 */
            }
        }
    } else if (cleared && steam_used) {
        start_cooling(in->boiler_temp_dc);
    }
    /* 해제한 뒤의 유닛 복귀와 헹굼, 끄기는 ST_IDLE에서 이어 간다 */
}

static void clear_unit_jam(int32_t temp)
{
    fault = FAULT_NONE;
    unit_jammed = 0;
    idle_ticks = 0;
    if (turning_off && steam_active()) {
        start_cooling(temp);  /* 미뤄 둔 끄기를 이어 간다 */
    }
}

static void update_state(const ctrl_in_t *in, int power_edge, int espresso_edge,
                         int americano_edge, int hot_water_edge, int steam_edge,
                         int latte_edge, int milk_clean_edge, int descale_edge,
                         int ack_edge, int cancel_edge)
{
    int32_t temp = in->boiler_temp_dc;
    int jam = fault == FAULT_UNIT_JAM;  /* 이번 주기에 새로 걸린 것은 빼고 */
    int warm_enough = temp_valid(temp) && temp >= TEMP_NOT_READY_DC;
    /* 이미 준비로 표시된 상태에서 누른 것만 받는다. 유닛 위치와는 무관하다. */
    int brew_temp_ok = warm_enough && temp <= TEMP_TOO_HOT_DC;
    int can_start = display_state(in) == 2 && brew_temp_ok;

    update_idle(in, steam_edge);
    if (making || (service != SV_NONE && service != SV_COOL)) {
        queue_gap_ticks = 0;
    } else if (queue_gap_ticks < QUEUE_GAP_TICKS) {
        queue_gap_ticks++;
    }
    if (jam && ack_edge && state == ST_OFF) {
        clear_unit_jam(temp);
    }
    if (power_edge && !descale_ignores_off()) {
        if (state == ST_OFF) {
            power_on(in);
            return;
        }
        if (jam) {
            power_off();  /* 유닛을 돌려보낼 수 없으니 헹구지 않는다 */
            return;
        }
        if (request_off(in)) {
            return;
        }
    }

    if (!paused && !load_waiting && ticks < INT32_MAX) {
        ticks++;
    }

    if (state != ST_OFF && !making) {
        if (!warm_enough) {
            warm = 0;
        } else if (temp >= TEMP_TARGET_DC) {
            warm = 1;
        }
    }
    if (milk_clean_edge && display_service() == 5 && !turning_off && milk_clean_allowed()) {
        clean_pending = 1;
        idle_ticks = 0;
    }
    update_service(in, hot_water_edge, steam_edge);
    if (state != ST_OFF) {
        update_descale(in);
    }
    if (off_wait_expired(temp)) {
        power_off();  /* 헹구지 못하고 끈다 */
        return;
    }
    if (cancel_edge) {
        cancel_queue();
    } else if ((making || queue_count > 0) && !turning_off) {
        /* 예약이 있으면 만드는 중이 아니어도 그 뒤에 줄을 선다 */
        if (espresso_edge) {
            enqueue(DRINK_ESPRESSO, in);
        }
        if (americano_edge) {
            enqueue(DRINK_AMERICANO, in);
        }
        if (latte_edge) {
            enqueue(DRINK_LATTE, in);
        }
        espresso_edge = americano_edge = latte_edge = 0;
    }
    if (can_start) {
        if (clean_pending) {
            clean_pending = 0;
            if (milk_clean_allowed()) {  /* 식히는 사이 막혔으면 예약도 취소된다 */
                enter_service(SV_MILK_CLEAN);
            }
        } else if (espresso_edge && !jam && coffee_allowed()) {
            start_order(DRINK_ESPRESSO, cups_selected(in));
        } else if (americano_edge && !jam && americano_water_enough(in, cups_selected(in)) &&
                   coffee_allowed()) {
            start_order(DRINK_AMERICANO, cups_selected(in));
        } else if (hot_water_edge && hot_water_allowed()) {
            start_hot_water(HOT_WATER_DML);
        } else if (steam_edge) {
            enter_service(SV_STEAM_HEAT);
        } else if (latte_edge && !jam && latte_allowed(in)) {
            start_order(DRINK_LATTE, cups_selected(in));
        } else if (milk_clean_edge && milk_clean_allowed()) {
            enter_service(SV_MILK_CLEAN);
        }
        if (making || service != SV_NONE) {
            idle_ticks = 0;
        }
    }
    update_descale_button(in, descale_edge, can_start);

    switch (state) {
    case ST_OFF:
        break;
    case ST_IDLE:
        if (jam) {
            break;  /* 해제할 때까지 유닛을 움직이지 않는다 */
        }
        if (!in->unit_at_home) {
            return_home();
        } else if (need_purge()) {
            enter(ST_PRESS);
        } else if (turning_off) {
            if (coffee_made) {
                try_off_rinse(temp);
            } else {
                power_off();
            }
        } else if (rinse_due(brew_temp_ok)) {
            start_rinse();
        } else if (start_at_home) {
            begin_order(in, warm_enough);
        } else {
            try_start_queued(in);
        }
        break;
    case ST_GRIND:
        if (ticks >= grind_ticks) {
            enter(ST_PRESS);
        }
        break;
    case ST_PRESS:
        if (in->unit_at_press && !backing_off) {
            start_metering();
            if (!making) {
                enter(ST_HOME);  /* 돌아가면서 원두를 버린다 */
            } else if (in->tank_present) {
                coffee_made = 1;
                enter(ST_PUMP);
            } else {
                cancel_additions();
                enter(ST_RELIEF);
            }
        } else if (move_failed(in->unit_at_home)) {
            raise_unit_jam(temp);
        }
        break;
    case ST_PUMP:
        if (metering_done(in->flow_dml, ESPRESSO_DML * cups) ||
            !in->unit_at_press || !in->tank_present ||
            ticks >= PUMP_LIMIT_TICKS * cups) {
            if (volume_dml < ESPRESSO_DML * cups || !in->tank_present) {
                cancel_additions();  /* 제대로 못 뽑았으면 온수나 우유를 더하지 않는다 */
            }
            if (foam_ticks > 0) {
                enter_service(SV_MILK_HEAT);  /* 유닛이 돌아가는 동안 데운다 */
            }
            enter(ST_RELIEF);
        }
        break;
    case ST_RELIEF:
        if (ticks >= RELIEF_TICKS && !unit_waits_for_milk(in) && !must_wait_heater(in, 0)) {
            /* 아메리카노의 온수는 유닛이 돌아가는 동안 함께 내보낸다.
             * start_at_home이면 아직 시작하지 않은 음료다. */
            if (add_water_dml > 0 && !start_at_home) {
                if (in->tank_present) {
                    start_hot_water(add_water_dml);
                }
                add_water_dml = 0;
            }
            enter(ST_HOME);
        }
        break;
    case ST_HOME:
        if (in->unit_at_home && !backing_off) {
            if (start_at_home) {
                begin_order(in, warm_enough);
            } else if (making && adding()) {
                enter(ST_ADDING);  /* 온수나 우유가 끝나기를 기다린다 */
            } else {
                finish(warm_enough);
            }
        } else if (move_failed(in->unit_at_press)) {
            raise_unit_jam(temp);
        }
        break;
    case ST_ADDING:
        if (!adding()) {
            finish(warm_enough);
        }
        break;
    case ST_RINSE:
        /* 물통을 빼서 끝난 헹굼은 다시 하지 않는다 */
        if (metering_done(in->flow_dml, RINSE_DML) || !in->tank_present ||
            !in->unit_at_home || ticks >= RINSE_LIMIT_TICKS) {
            if (turning_off) {
                power_off();
            } else {
                enter(ST_IDLE);
            }
        }
        break;
    }

    if (state != ST_OFF && idle_ticks >= AUTO_OFF_TICKS) {
        idle_ticks = 0;
        if (descale_ignores_off()) {
            /* 전원 버튼처럼 무시하고, 막힌 것이 풀리기를 계속 기다린다 */
        } else if (jam) {
            power_off();
        } else {
            (void)request_off(in);  /* 전원 버튼을 누른 것과 같다 */
        }
    }
    if (jam && ack_edge && state != ST_OFF) {
        clear_unit_jam(temp);
    }
}

/* 분쇄 중 물받이가, 추출 중 찌꺼기통이 빠져 있으면 끼울 때까지 멈춰 둔다. */
static int must_pause(const ctrl_in_t *in)
{
    return (state == ST_GRIND && !in->tray_present) ||
           (state == ST_PUMP && !in->grounds_present);
}

static void update_heater(int32_t temp)
{
    int32_t target = at_steam_temp() ? TEMP_STEAM_DC : TEMP_TARGET_DC;
    int32_t reheat = at_steam_temp() ? TEMP_STEAM_REHEAT_DC : TEMP_REHEAT_DC;
    int preheating = !making && !warm;

    if (descale != DS_NONE) {
        target = DESCALE_TEMP_DC;
        reheat = DESCALE_REHEAT_DC;
        preheating = 0;  /* 추출 온도로는 석회 제거를 마친 뒤에 데운다 */
    }

    if (state == ST_OFF || fault_stops_all() || !temp_valid(temp) || temp >= target) {
        heating = 0;
    } else if (temp < reheat || service == SV_STEAM_HEAT ||
               service == SV_MILK_HEAT || preheating) {
        heating = 1;
    }
}

/* 그라인더나 유닛 모터를 돌리고 있거나 곧 돌릴 것이라, 절전이면 히터를 꺼야 한다.
 * 압력을 빼는 동안 미리 꺼서 유닛이 제때(아메리카노 온수와 동시에) 움직이게 한다. */
static int heater_must_yield(const ctrl_in_t *in)
{
    switch (state) {
    case ST_IDLE:
        return fault == FAULT_NONE && (start_at_home || need_purge() || !in->unit_at_home ||
               (queue_gap_ticks >= QUEUE_GAP_TICKS - HEATER_OFF_TICKS && queue_ready(in)));
    case ST_GRIND:
        return !paused;
    case ST_RELIEF:
        return ticks >= RELIEF_TICKS - HEATER_OFF_TICKS && !unit_waits_for_milk(in);
    case ST_PRESS:
    case ST_HOME:
        return backing_off || unit_motor_output(in) != 0;
    default:
        return 0;
    }
}

static int32_t display_milk(void)
{
    switch (service) {
    case SV_MILK_HEAT:  return 1;
    case SV_MILK_FOAM:  return milk_flowing ? 2 : 1;  /* 닫혀 있으면 스팀만 유지하는 중 */
    case SV_MILK_CLEAN: return 3;
    default:            return 0;
    }
}

void ctrl_init(void)
{
    fault = FAULT_NONE;
    unit_jammed = 0;
    descale = DS_NONE;
    descale_ticks = 0;
    descale_cycles = 0;
    descale_soaked = 0;
    tank_swapped = 0;
    pumped_dml = 0;
    pump_running = 0;
    no_flow_ticks = 0;
    back_off_stop = 0;
    power_off();
    start_metering();
    service_ticks = 0;
    grind_ticks = 0;
    cups = 1;
    coffee_made = 0;
    off_wait_ticks = 0;
    was_ready = 0;
    idle_ticks = 0;
    hot_water_dml = 0;
    too_hot = 0;
    steam_used = 0;
    since_pump = RELIEF_TICKS;
    heating = 0;
    heater_off_ticks = HEATER_OFF_TICKS;
    grinder_running = 0;
    motor_running = 0;
    load_waiting = 0;
    cool_flowing = 0;
    paused = 0;
    water_ok = 0;
    tray_ok = 0;
    water_short_ml = 0;
    grounds_present = 0;
    grounds_cups = 0;
    grounds_out_ticks = 0;
    puck = 0;
    puck_moved = 0;
    prev_power = 0;
    prev_espresso = 0;
    prev_americano = 0;
    prev_hot_water = 0;
    prev_steam = 0;
    prev_ack = 0;
    prev_latte = 0;
    prev_milk_clean = 0;
    prev_descale = 0;
    prev_cancel = 0;
    queue_gap_ticks = 0;
    milk_flowing = 0;
    milk_used = 0;
    milk_dirty = 0;
    milk_dirty_ticks = 0;
    need_milk_clean = 0;
}

void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    int power_edge = in->btn_power && !prev_power;
    int espresso_edge = in->btn_espresso && !prev_espresso;
    int americano_edge = in->btn_americano && !prev_americano;
    int hot_water_edge = in->btn_hot_water && !prev_hot_water;
    int steam_edge = in->btn_steam && !prev_steam;
    int ack_edge = in->btn_ack && !prev_ack;
    int latte_edge = in->btn_latte && !prev_latte;
    int milk_clean_edge = in->btn_milk_clean && !prev_milk_clean;
    int descale_edge = in->btn_descale && !prev_descale;
    int cancel_edge = in->btn_cancel && !prev_cancel;
    int nozzle_open;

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

    update_supplies(in);
    no_flow_ticks = pump_running && in->flow_dml <= 0 ? no_flow_ticks + 1 : 0;
    if (pumped_dml < DESCALE_DUE_DML) {
        pumped_dml += in->flow_dml;
    }
    update_since_pump();
    if (fault_stops_all()) {
        update_fault(in, power_edge, ack_edge, cancel_edge);
    } else {
        update_state(in, power_edge, espresso_edge, americano_edge, hot_water_edge,
                     steam_edge, latte_edge, milk_clean_edge, descale_edge, ack_edge,
                     cancel_edge);
    }
    /* 이번 주기에 켜졌거나 해제된 직후에도 출력을 내기 전에 확인한다 */
    detect_faults(in->boiler_temp_dc);
    paused = must_pause(in);
    update_too_hot(in->boiler_temp_dc);
    update_heater(in->boiler_temp_dc);
    update_milk_line();

    out->machine_state = display_state(in);
    out->heater_on = heating && !(in->power_save_sw && heater_must_yield(in));
    out->grinder_on = state == ST_GRIND && !paused;
    out->unit_motor = unit_motor_output(in);
    load_waiting = (out->grinder_on && must_wait_heater(in, grinder_running)) ||
                   (out->unit_motor && must_wait_heater(in, motor_running));
    if (load_waiting) {
        out->grinder_on = 0;
        out->unit_motor = 0;
    }
    grinder_running = out->grinder_on;
    motor_running = out->unit_motor != 0;
    if (out->heater_on) {
        heater_off_ticks = 0;
    } else if (heater_off_ticks < HEATER_OFF_TICKS) {
        heater_off_ticks++;
    }
    nozzle_open = service == SV_HOT_WATER || service == SV_MILK_CLEAN ||
                  (service == SV_COOL && cool_flowing) ||
                  descale_flowing || descale == DS_RINSE;
    out->valve_brew = (state == ST_PUMP && !paused) || state == ST_RINSE;
    out->pump_on = out->valve_brew || nozzle_open;
    pump_running = out->pump_on;
    out->valve_hot_water = nozzle_open;
    out->valve_steam = service == SV_STEAM_ON || milk_flowing;
    out->valve_milk = milk_flowing || service == SV_MILK_CLEAN;
    out->service_state = display_service();
    out->milk_state = display_milk();
    out->latte_active = drink == DRINK_LATTE;
    out->drink_type = drink == DRINK_LATTE ? 0 : (int32_t)drink;
    out->rinse_active = state == ST_RINSE;
    out->fault_code = (int32_t)fault;  /* 꺼져 있어도 해제할 때까지 보인다 */
    /* 꺼져 있으면 표시등도 끈다 */
    out->need_water = state != ST_OFF && (!water_ok || water_short_ticks > 0);
    out->queue_count = queue_count;
    out->need_tray = state != ST_OFF && !tray_ok;
    out->need_grounds = state != ST_OFF && grounds_full();
    out->need_milk_clean = state != ST_OFF && need_milk_clean;
    out->need_descale = state != ST_OFF && pumped_dml >= DESCALE_DUE_DML;
    out->descale_state = state == ST_OFF || fault_stops_all() ? 0 : (int32_t)descale;
    out->load_w = (out->heater_on ? HEATER_W : 0) + (out->grinder_on ? GRINDER_W : 0) +
                  (out->unit_motor ? UNIT_MOTOR_W : 0) + (out->pump_on ? PUMP_W : 0);
}

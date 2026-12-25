#include "controller.h"

/* 시간 단위는 모두 제어 주기(100ms) */
#define TEMP_TARGET_DC     930  /* 히터 끔, 예열 완료 */
#define TEMP_REHEAT_DC     920  /* 이 밑으로 식으면 히터 다시 켬 */
#define TEMP_NOT_READY_DC  880  /* 이보다 식으면 준비 상태를 거둔다 */
#define TEMP_STEAM_DC      1300 /* 스팀 준비 완료, 히터 끔 */
#define TEMP_STEAM_REHEAT_DC 1290 /* 스팀을 유지하는 동안 이 밑이면 다시 켬 */
#define TEMP_COOLED_DC     950  /* 식히기는 여기까지 */
#define TEMP_TOO_HOT_DC    1000 /* 이보다 뜨거우면 이유와 무관하게 식힌 뒤 추출 */
#define TEMP_SENSOR_MIN_DC (-100) /* 측정 범위 양 끝 값은 센서 고장으로 본다 */
#define TEMP_SENSOR_MAX_DC 2000
#define GRIND_TICKS        70
#define RELIEF_TICKS       20
#define ESPRESSO_DML       400
#define HOT_WATER_DML      2000
#define MOVE_LIMIT_TICKS   150  /* 유닛이 이 안에 도착하지 않으면 걸린 것 */
#define NO_FLOW_TICKS      100  /* 물이 이만큼 계속 안 흐르면 펌프 중단 */
#define PUMP_LIMIT_TICKS   1200
#define HOT_WATER_LIMIT_TICKS 6000 /* 온수와 식히기 물에 함께 쓴다 */
#define STEAM_READY_LIMIT_TICKS 1800
#define STEAM_ON_LIMIT_TICKS 1200
#define TANK_MIN_ML        100  /* 이 밑이면 물 보충 */
#define GROUNDS_MAX_CUPS   10
#define GROUNDS_EMPTY_TICKS 50  /* 찌꺼기통을 이만큼 뺐다 끼우면 비운 것 */

typedef enum {
    ST_OFF,
    ST_IDLE,    /* 원위치에서 쉬는 중 (예열/준비는 warm으로 구분) */
    ST_GRIND,
    ST_PRESS,
    ST_PUMP,
    ST_RELIEF,  /* 압력이 빠지기를 기다림 */
    ST_HOME     /* 유닛을 원위치로 */
} state_t;

/* 온수/스팀. 유닛의 움직임(state_t)과 따로 진행된다. */
typedef enum {
    SV_NONE,
    SV_HOT_WATER,
    SV_STEAM_HEAT,
    SV_STEAM_READY,
    SV_STEAM_ON,
    SV_COOL         /* 온수 노즐로 물을 흘려 보일러를 식히는 중 */
} service_t;

static state_t state;
static int32_t ticks;          /* 현재 상태에 들어온 뒤 지난 주기 수 */
static service_t service;
static int32_t service_ticks;  /* 현재 service에 들어온 뒤 지난 주기 수 */
static int32_t too_hot;        /* 1 = 추출 온도로 식어야 함. 전원을 꺼도 유지된다 */
static int32_t steam_used;     /* 1 = 스팀 때문에 뜨거움. 전원을 꺼도 유지된다 */
static int32_t making;         /* 1 = 한 잔을 만드는 중 (RELIEF/HOME 구분용) */
static int32_t warm;           /* 1 = 예열이 끝나 준비된 보일러 */
static int32_t start_at_home;  /* 원위치로 돌아오면 바로 분쇄 시작 */
static int32_t off_after_cup;  /* 이번 잔을 끝내고 꺼짐 */
static int32_t volume_dml;
static int32_t no_flow_ticks;
static int32_t since_pump;     /* 펌프가 멈춘 뒤 지난 주기 수 */
static int32_t heating;
static int32_t cool_flowing;   /* SV_COOL에서 물을 흘리는 중. 0 = 물 보충을 기다림 */
static int32_t paused;         /* 지난 주기에 통이 빠져 분쇄/추출을 멈춰 두었음 */
static int32_t water_ok;       /* 이번 주기의 물통/물받이 상태 */
static int32_t tray_ok;
static int32_t grounds_present;
static int32_t grounds_cups;   /* 찌꺼기통에 쌓인 잔 수. 전원을 꺼도 유지된다 */
static int32_t grounds_out_ticks; /* 찌꺼기통이 빠져 있은 주기 수 */
static int32_t puck;           /* 1 = 간 원두가 아직 통에 떨어지지 않음. 전원을 꺼도 유지된다 */
static int32_t prev_power;
static int32_t prev_espresso;
static int32_t prev_hot_water;
static int32_t prev_steam;

static void enter(state_t next)
{
    state = next;
    ticks = 0;
}

static int temp_valid(int32_t t)
{
    return t > TEMP_SENSOR_MIN_DC && t < TEMP_SENSOR_MAX_DC;
}

static int steam_active(void)
{
    return service == SV_STEAM_HEAT || service == SV_STEAM_READY ||
           service == SV_STEAM_ON;
}

/* 꺼져 있는 동안에도 매 주기 부른다. */
static void update_supplies(const ctrl_in_t *in)
{
    water_ok = in->tank_present && in->tank_level_ml >= TANK_MIN_ML;
    tray_ok = in->tray_present && !in->tray_full;
    grounds_present = in->grounds_present != 0;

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
    if (puck && in->unit_at_home &&
        (state == ST_HOME || state == ST_IDLE || state == ST_OFF)) {
        puck = 0;
        grounds_cups++;
    }
}

static int grounds_full(void)
{
    return grounds_cups >= GROUNDS_MAX_CUPS;
}

static int hot_water_allowed(void)
{
    return water_ok && tray_ok;
}

static int coffee_allowed(void)
{
    return water_ok && tray_ok && grounds_present && !grounds_full();
}

static int32_t display_state(void)
{
    if (state == ST_OFF) {
        return 0;
    }
    if (making || (service != SV_NONE && service != SV_COOL)) {
        return 3;
    }
    return warm && !too_hot ? 2 : 1;
}

static void start_metering(void)
{
    volume_dml = 0;
    no_flow_ticks = 0;
}

/* 이번 주기의 유량을 더하고, 목표량을 채웠거나 물이 안 나오면 1 */
static int metering_done(int32_t flow_dml, int32_t target_dml)
{
    volume_dml += flow_dml;
    no_flow_ticks = flow_dml > 0 ? 0 : no_flow_ticks + 1;
    return volume_dml >= target_dml || no_flow_ticks >= NO_FLOW_TICKS;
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

static void start_grind(void)
{
    start_at_home = 0;
    puck = 1;
    enter(ST_GRIND);
}

static void power_off(void)
{
    making = 0;
    warm = 0;
    start_at_home = 0;
    off_after_cup = 0;
    service = SV_NONE;
    enter(ST_OFF);
}

static void enter_service(service_t next)
{
    service = next;
    service_ticks = 0;
    start_metering();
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

static void update_service(const ctrl_in_t *in, int hot_water_edge, int steam_edge)
{
    int32_t temp = in->boiler_temp_dc;

    if (steam_active() && !temp_valid(temp)) {
        start_cooling(temp);  /* 온도를 모르면 스팀을 중단한다 */
        return;
    }
    service_ticks++;
    switch (service) {
    case SV_NONE:
        service_ticks = 0;
        break;
    case SV_HOT_WATER:
        if (hot_water_edge || !in->tank_present ||
            metering_done(in->flow_dml, HOT_WATER_DML) ||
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
        if (!temp_valid(temp)) {
            cool_flowing = 0;  /* 온도를 모르는 동안은 물을 멈추고 기다린다 */
        } else if (cooled(temp)) {
            enter_service(SV_NONE);
        } else if (!cool_flowing) {
            /* 물이 없으면 펌프 없이 식히다가, 채워지면 흘리기 시작한다 */
            service_ticks = 0;
            start_metering();
            cool_flowing = water_ok;
        } else if (metering_done(in->flow_dml, INT32_MAX) ||
                   service_ticks >= HOT_WATER_LIMIT_TICKS) {
            if (water_ok) {
                /* 물이 있는데도 안 되면 그만둔다. too_hot이 남아 저절로 식기를 기다린다 */
                enter_service(SV_NONE);
            } else {
                cool_flowing = 0;
            }
        }
        break;
    }
}

/* 꺼져 있는 동안에도 불러서, 껐다 켜도 뜨거운 보일러로 추출하지 않게 한다. */
static void update_too_hot(int32_t temp)
{
    if (steam_active()) {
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

static void update_state(const ctrl_in_t *in, int power_edge, int espresso_edge,
                         int hot_water_edge, int steam_edge)
{
    int32_t temp = in->boiler_temp_dc;
    int warm_enough = temp_valid(temp) && temp >= TEMP_NOT_READY_DC;
    /* 이미 준비로 표시된 상태에서 누른 것만 받는다. 유닛 위치와는 무관하다. */
    int can_start = display_state() == 2 && warm_enough && temp <= TEMP_TOO_HOT_DC;

    if (state == ST_PUMP && !paused) {
        since_pump = 0;
    } else if (since_pump < RELIEF_TICKS) {
        since_pump++;
    }

    if (power_edge) {
        if (state == ST_OFF) {
            heating = 1;
            if (steam_used) {
                start_cooling(temp);
            }
            /* 추출 도중 꺼졌을 수 있으므로 유닛부터 원위치로 돌린다 */
            if (in->unit_at_home) {
                enter(ST_IDLE);
            } else {
                return_home();
            }
            return;
        }
        if (state != ST_GRIND) {
            power_off();
            return;
        }
        off_after_cup = 1;  /* 분쇄 중이면 만들던 잔은 끝낸다 */
    }

    if (!paused && ticks < INT32_MAX) {
        ticks++;
    }

    if (state != ST_OFF && !making) {
        if (!warm_enough) {
            warm = 0;
        } else if (temp >= TEMP_TARGET_DC) {
            warm = 1;
        }
    }
    update_service(in, hot_water_edge, steam_edge);
    if (can_start) {
        if (espresso_edge && coffee_allowed()) {
            making = 1;
            start_at_home = 1;
        } else if (hot_water_edge && hot_water_allowed()) {
            enter_service(SV_HOT_WATER);
        } else if (steam_edge) {
            enter_service(SV_STEAM_HEAT);
        }
    }

    switch (state) {
    case ST_OFF:
        break;
    case ST_IDLE:
        if (!in->unit_at_home) {
            return_home();
        } else if (start_at_home) {
            start_grind();
        }
        break;
    case ST_GRIND:
        if (ticks >= GRIND_TICKS) {
            enter(ST_PRESS);
        }
        break;
    case ST_PRESS:
        if (in->unit_at_press) {
            start_metering();
            enter(in->tank_present ? ST_PUMP : ST_RELIEF);
        } else if (ticks >= MOVE_LIMIT_TICKS) {
            enter(ST_RELIEF);
        }
        break;
    case ST_PUMP:
        if (paused) {
            no_flow_ticks = -1;  /* 멈춰 둔 주기에 물이 안 흐른 것은 세지 않는다 */
        }
        if (metering_done(in->flow_dml, ESPRESSO_DML) || !in->unit_at_press ||
            !in->tank_present ||
            ticks >= PUMP_LIMIT_TICKS) {
            enter(ST_RELIEF);
        }
        break;
    case ST_RELIEF:
        if (ticks >= RELIEF_TICKS) {
            enter(ST_HOME);
        }
        break;
    case ST_HOME:
        if (in->unit_at_home) {
            if (start_at_home && coffee_allowed()) {
                start_grind();
            } else if (off_after_cup) {
                power_off();
            } else {
                if (making) {
                    /* 한 잔 직후 조금 식은 정도면 바로 준비 */
                    warm = warm_enough;
                    making = 0;
                }
                start_at_home = 0;  /* 기다리는 사이 막혔으면 예약을 취소한다 */
                enter(ST_IDLE);
            }
        } else if (ticks >= MOVE_LIMIT_TICKS) {
            /* 유닛이 걸림: 모터를 계속 돌리지 않고 끈다. 다시 켜면 재시도한다. */
            power_off();
        }
        break;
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
    int32_t target = steam_active() ? TEMP_STEAM_DC : TEMP_TARGET_DC;
    int32_t reheat = steam_active() ? TEMP_STEAM_REHEAT_DC : TEMP_REHEAT_DC;

    if (state == ST_OFF || !temp_valid(temp) || temp >= target) {
        heating = 0;
    } else if (temp < reheat || service == SV_STEAM_HEAT || (!making && !warm)) {
        heating = 1;
    }
}

static int32_t display_service(void)
{
    switch (service) {
    case SV_HOT_WATER:   return 1;
    case SV_STEAM_HEAT:  return 2;
    case SV_STEAM_READY: return 3;
    case SV_STEAM_ON:    return 4;
    case SV_COOL:        return 5;
    case SV_NONE:        break;
    }
    return state != ST_OFF && !making && too_hot ? 5 : 0;
}

void ctrl_init(void)
{
    power_off();
    start_metering();
    service_ticks = 0;
    too_hot = 0;
    steam_used = 0;
    since_pump = RELIEF_TICKS;
    heating = 0;
    cool_flowing = 0;
    paused = 0;
    water_ok = 0;
    tray_ok = 0;
    grounds_present = 0;
    grounds_cups = 0;
    grounds_out_ticks = 0;
    puck = 0;
    prev_power = 0;
    prev_espresso = 0;
    prev_hot_water = 0;
    prev_steam = 0;
}

void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    int power_edge = in->btn_power && !prev_power;
    int espresso_edge = in->btn_espresso && !prev_espresso;
    int hot_water_edge = in->btn_hot_water && !prev_hot_water;
    int steam_edge = in->btn_steam && !prev_steam;
    int nozzle_open;

    prev_power = in->btn_power;
    prev_espresso = in->btn_espresso;
    prev_hot_water = in->btn_hot_water;
    prev_steam = in->btn_steam;

    update_supplies(in);
    update_state(in, power_edge, espresso_edge, hot_water_edge, steam_edge);
    paused = must_pause(in);
    update_too_hot(in->boiler_temp_dc);
    update_heater(in->boiler_temp_dc);

    out->machine_state = display_state();
    out->heater_on = heating;
    out->grinder_on = state == ST_GRIND && !paused;
    out->unit_motor = 0;
    if (state == ST_PRESS && !in->unit_at_press) {
        out->unit_motor = 1;
    } else if (state == ST_HOME && !in->unit_at_home) {
        out->unit_motor = 2;
    }
    nozzle_open = service == SV_HOT_WATER ||
                  (service == SV_COOL && cool_flowing &&
                   temp_valid(in->boiler_temp_dc));
    out->pump_on = (state == ST_PUMP && !paused) || nozzle_open;
    out->valve_brew = state == ST_PUMP && !paused;
    out->valve_hot_water = nozzle_open;
    out->valve_steam = service == SV_STEAM_ON;
    out->service_state = display_service();
    /* 꺼져 있으면 표시등도 끈다 */
    out->need_water = state != ST_OFF && !water_ok;
    out->need_tray = state != ST_OFF && !tray_ok;
    out->need_grounds = state != ST_OFF && grounds_full();
}

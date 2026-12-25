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

#define GRIND_MS           7000
#define REST_MS            2000  /* 압력이 빠지는 시간 */
#define BREW_LIMIT_MS      60000 /* 물이 나오지 않을 때의 추출 한도 */
#define MOVE_LIMIT_MS      10000 /* 유닛 걸림 판정 */
#define SHOT_DML           400   /* 한 잔 40.0mL */

#define HOT_WATER_DML      2000   /* 온수 200.0mL */
#define HOT_WATER_LIMIT_MS 120000
#define NO_WATER_MS        5000   /* 유량 0이 이만큼 이어지면 물이 없다고 본다 */
#define STEAM_HEAT_LIMIT_MS  300000
#define STEAM_READY_LIMIT_MS 180000
#define STEAM_ON_LIMIT_MS    120000

#define TANK_LOW_ML        100   /* 이 양 미만이면 물 보충 표시 */
#define GROUNDS_CUPS       10    /* 이만큼 쌓이면 찌꺼기통 비우기 표시 */
#define GROUNDS_OUT_MS     5000  /* 이만큼 이어서 뺐다가 끼우면 비운 것으로 본다 */

enum { ST_OFF = 0, ST_HEATING = 1, ST_READY = 2, ST_BUSY = 3 };
enum {  /* service_state */
    SV_NONE = 0, SV_HOT_WATER = 1, SV_STEAM_HEAT = 2,
    SV_STEAM_READY = 3, SV_STEAM_ON = 4, SV_COOL = 5
};
enum { MOTOR_STOP = 0, MOTOR_PRESS = 1, MOTOR_HOME = 2 };

typedef enum {
    PH_IDLE,       /* 만들지 않음 */
    PH_WAIT_HOME,  /* 분쇄 전 원위치 대기 */
    PH_GRIND,
    PH_PRESS,      /* 압착 위치로 이동 */
    PH_BREW,
    PH_REST,       /* 압력 빼기 */
    PH_RETURN      /* 원위치로 복귀 */
} phase_t;

/* 이번 주기에 새로 눌린 버튼 */
typedef struct {
    int power;
    int espresso;   /* 물통, 물받이, 찌꺼기통에 막힌 버튼은 누르지 않은 것으로 본다 (SUP-007) */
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
    int32_t pump_off_ms;  /* 추출이 멈춘 뒤 지난 시간. 꺼진 동안에도 잰다 */
    int32_t off_pending;  /* 이번 잔 뒤에 꺼질 예정 */
    int32_t service;
    int32_t service_ms;     /* service가 지금 값이 된 주기부터 지난 시간 */
    int32_t hot_water_dml;  /* 이번 온수에서 내보낸 물 */
    int32_t flush_dry;      /* 이번 식히기에서 물이 나오지 않는다고 판단함 */
    int32_t valve_hot;
    int32_t dry_ms;         /* 온수 밸브를 연 채 유량 0이 이어진 시간 */
    int32_t cup_ground;     /* 지금 만드는 잔에서 원두를 갈았음 */
    int32_t grounds_count;  /* 찌꺼기통을 비운 뒤 원두를 간 잔 수. 꺼진 동안에도 유지한다 */
    int32_t grounds_out_ms; /* 찌꺼기통이 빠진 채 이어진 시간. 꺼진 동안에도 잰다 */
    int32_t power_seen;
    int32_t espresso_seen;
    int32_t hot_water_seen;
    int32_t steam_seen;
} s;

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
    return add_tick(s.phase_ms, BREW_LIMIT_MS);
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
    if (s.state == ST_READY && !press->espresso) {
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
        if (press->espresso) {
            return ST_BUSY;
        }
        break;
    default:
        if (s.service == SV_NONE &&
            !(s.phase == PH_RETURN && in->unit_at_home)) {
            return ST_BUSY;  /* 만들던 잔은 끝낸다 (BREW-022) */
        }
        break;
    }
    return temp < TEMP_COOLED_DC ? ST_HEATING : ST_READY;
}

/* 전원 버튼으로 이번 주기에 꺼지는가 */
static int power_off(const ctrl_in_t *in, const press_t *press)
{
    if (s.state == ST_BUSY && s.service == SV_NONE) {
        /* 커피는 잔이 끝난 뒤에 끈다 (BREW-014) */
        return s.phase == PH_RETURN && in->unit_at_home &&
               (s.off_pending || press->power);
    }
    return s.state != ST_OFF && press->power;
}

static phase_t next_phase(const ctrl_in_t *in, int32_t state, int32_t service)
{
    if (state != ST_BUSY || service != SV_NONE) {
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
        return step_time() >= GRIND_MS ? PH_PRESS : PH_GRIND;
    case PH_PRESS:
        return in->unit_at_press ? PH_BREW : PH_PRESS;
    case PH_BREW:
        /* 정한 양, 물 없음(SAFE-004), 압착 위치 이탈(SAFE-005) */
        return ((s.valve_brew && s.water_dml + in->flow_dml >= SHOT_DML) ||
                step_time() >= BREW_LIMIT_MS ||
                (!in->unit_at_press && !brew_hold(in))) ? PH_REST : PH_BREW;
    case PH_REST:
        return step_time() >= REST_MS ? PH_RETURN : PH_REST;
    default:
        return s.phase;
    }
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
                          phase_t phase)
{
    if (phase == PH_PRESS) {
        return (in->unit_at_press || brew_hold(in)) ? MOTOR_STOP : MOTOR_PRESS;
    }
    if (state == ST_HEATING || state == ST_READY || service != SV_NONE ||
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
    s.cup_ground = 0;
    s.grounds_count = 0;
    s.grounds_out_ms = 0;
    /* 처음부터 눌려 있던 버튼은 누른 것으로 치지 않는다 (IF-002) */
    s.power_seen = 1;
    s.espresso_seen = 1;
    s.hot_water_seen = 1;
    s.steam_seen = 1;
}

void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    const press_t press = {
        in->btn_power && !s.power_seen,
        in->btn_espresso && !s.espresso_seen &&
            !water_low(in) && !tray_bad(in) && !grounds_bad(in),
        in->btn_hot_water && !s.hot_water_seen,
        in->btn_steam && !s.steam_seen
    };

    /* 이번 주기의 값을 모두 직전 값으로 정한 뒤 한꺼번에 바꾼다. */
    const int stop = safety_stop(in) || power_off(in, &press);
    const int32_t service = stop ? SV_NONE : next_service(in, &press);
    const int32_t state = stop ? ST_OFF : next_state(in, &press, service);
    const phase_t phase = next_phase(in, state, service);
    const int32_t heater = next_heater(in->boiler_temp_dc, state, service);
    const int32_t motor = next_motor(in, state, service, phase);
    const int32_t grinder = phase == PH_GRIND && !brew_hold(in);
    const int32_t brew = phase == PH_BREW && !brew_hold(in);
    /* 물이 나오지 않으면 이번 식히기에서는 다시 흘리지 않는다 (SVC-032) */
    const int32_t flush_dry = service == SV_COOL && s.service == SV_COOL &&
                              (s.flush_dry || no_water(in));
    /* 물통이나 물받이 문제로 멈춘 물은 문제가 없어지면 다시 흘린다 (SVC-024) */
    const int32_t flush = service == SV_COOL && !flush_dry &&
                          !water_low(in) && !tray_bad(in);
    const int32_t valve_hot = service == SV_HOT_WATER || flush;

    /* 원두를 간 잔은 끝나거나 끊긴 주기에 센다 (SUP-005, 006) */
    if (bin_emptied(in)) {
        s.grounds_count = 0;
    }
    if (s.cup_ground && phase == PH_IDLE && s.grounds_count < GROUNDS_CUPS) {
        s.grounds_count++;
    }
    s.cup_ground = phase != PH_IDLE && (s.cup_ground || grinder);
    s.grounds_out_ms = in->grounds_present
                           ? 0 : add_tick(s.grounds_out_ms, GROUNDS_OUT_MS);

    s.off_pending = state == ST_BUSY && s.state == ST_BUSY &&
                    (s.off_pending || press.power);
    /* 펌프를 켠 첫 주기의 유량은 이번 추출의 물이 아니다 (BREW-021) */
    if (phase != PH_BREW || s.phase != PH_BREW) {
        s.water_dml = 0;
    } else if (s.valve_brew) {
        s.water_dml += in->flow_dml;
    }
    s.phase_ms = (phase == s.phase) ? step_time() : 0;
    s.move_ms = (motor != MOTOR_STOP && motor == s.motor)
                    ? add_tick(s.move_ms, MOVE_LIMIT_MS) : 0;
    s.pump_off_ms = brew ? 0 : add_tick(s.pump_off_ms, REST_MS);
    s.hot_water_dml = (service == SV_HOT_WATER && s.service == SV_HOT_WATER)
                          ? s.hot_water_dml + in->flow_dml : 0;
    s.dry_ms = (valve_hot && s.valve_hot && in->flow_dml == 0)
                   ? add_tick(s.dry_ms, NO_WATER_MS) : 0;
    s.service_ms = (service == s.service)
                       ? add_tick(s.service_ms, STEAM_HEAT_LIMIT_MS) : 0;
    s.power_seen = in->btn_power != 0;
    s.espresso_seen = in->btn_espresso != 0;
    s.hot_water_seen = in->btn_hot_water != 0;
    s.steam_seen = in->btn_steam != 0;
    s.service = service;
    s.flush_dry = flush_dry;
    s.valve_hot = valve_hot;
    s.state = state;
    s.phase = phase;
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
    out->need_water = state != ST_OFF && water_low(in);
    out->need_tray = state != ST_OFF && tray_bad(in);
    out->need_grounds = state != ST_OFF && s.grounds_count >= GROUNDS_CUPS;
}

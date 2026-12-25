/* 전자동 커피머신 제어기. 요구사항: spec/docs (괄호 안은 요구사항 ID) */
#include "controller.h"

#define TICK_MS            100   /* ctrl_step 호출 간격 */

#define TEMP_TARGET_DC     930   /* 준비 표시, 히터 끄는 온도 */
#define TEMP_HEAT_ON_DC    920   /* 이 온도 미만이면 히터를 켠다 */
#define TEMP_COOLED_DC     880   /* 이 온도 미만이면 준비를 거둔다 */
#define TEMP_FAULT_HIGH_DC 1100  /* 이 온도 이상이면 이상 */
#define TEMP_FAULT_LOW_DC  0     /* 이 온도 이하이면 이상 */

#define GRIND_MS           7000
#define REST_MS            2000  /* 압력이 빠지는 시간 */
#define BREW_LIMIT_MS      60000 /* 물이 나오지 않을 때의 추출 한도 */
#define MOVE_LIMIT_MS      10000 /* 유닛 걸림 판정 */
#define SHOT_DML           400   /* 한 잔 40.0mL */

enum { ST_OFF = 0, ST_HEATING = 1, ST_READY = 2, ST_BUSY = 3 };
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

/* 직전 주기의 값 */
static struct {
    int32_t state;
    int32_t heater;
    int32_t motor;
    phase_t phase;
    int32_t phase_ms;     /* 지금 단계가 시작된 주기부터 지난 시간 */
    int32_t water_dml;    /* 이번 추출에서 내린 물 */
    int32_t move_ms;      /* 유닛 모터를 같은 방향으로 켠 시간 */
    int32_t pump_off_ms;  /* 펌프가 멈춘 뒤 지난 시간. 꺼진 동안에도 잰다 */
    int32_t off_pending;  /* 이번 잔 뒤에 꺼질 예정 */
    int32_t power_seen;
    int32_t espresso_seen;
} s;

static int32_t add_tick(int32_t ms, int32_t limit)
{
    return (ms >= limit - TICK_MS) ? limit : ms + TICK_MS;
}

/* 안전 정지 조건 (SAFE-001, 002, 006) */
static int safety_stop(const ctrl_in_t *in)
{
    if (in->boiler_temp_dc >= TEMP_FAULT_HIGH_DC ||
        in->boiler_temp_dc <= TEMP_FAULT_LOW_DC) {
        return 1;
    }
    if (in->unit_at_home && in->unit_at_press) {
        return 1;
    }
    return s.move_ms + TICK_MS >= MOVE_LIMIT_MS &&
           ((s.motor == MOTOR_PRESS && !in->unit_at_press) ||
            (s.motor == MOTOR_HOME && !in->unit_at_home));
}

static int32_t next_state(const ctrl_in_t *in, int power_press, int espresso_press)
{
    const int32_t temp = in->boiler_temp_dc;

    if (safety_stop(in)) {
        return ST_OFF;
    }
    switch (s.state) {
    case ST_OFF:
        if (!power_press) {
            return ST_OFF;
        }
        return temp >= TEMP_TARGET_DC ? ST_READY : ST_HEATING;
    case ST_HEATING:
        if (power_press) {
            return ST_OFF;
        }
        return temp >= TEMP_TARGET_DC ? ST_READY : ST_HEATING;
    case ST_READY:
        if (power_press) {
            return ST_OFF;
        }
        if (espresso_press) {
            return ST_BUSY;
        }
        return temp < TEMP_COOLED_DC ? ST_HEATING : ST_READY;
    case ST_BUSY:
        if (!(s.phase == PH_RETURN && in->unit_at_home)) {
            return ST_BUSY;  /* 만들던 잔은 끝낸다 (BREW-022) */
        }
        if (s.off_pending || power_press) {
            return ST_OFF;
        }
        return temp < TEMP_COOLED_DC ? ST_HEATING : ST_READY;
    default:
        return ST_OFF;
    }
}

static phase_t next_phase(const ctrl_in_t *in, int32_t state)
{
    if (state != ST_BUSY) {
        return PH_IDLE;
    }
    if (s.state != ST_BUSY) {
        return in->unit_at_home ? PH_GRIND : PH_WAIT_HOME;
    }
    switch (s.phase) {
    case PH_WAIT_HOME:
        return in->unit_at_home ? PH_GRIND : PH_WAIT_HOME;
    case PH_GRIND:
        return s.phase_ms + TICK_MS >= GRIND_MS ? PH_PRESS : PH_GRIND;
    case PH_PRESS:
        return in->unit_at_press ? PH_BREW : PH_PRESS;
    case PH_BREW:
        /* 정한 양, 물 없음(SAFE-004), 압착 위치 이탈(SAFE-005) */
        return (s.water_dml + in->flow_dml >= SHOT_DML ||
                s.phase_ms + TICK_MS >= BREW_LIMIT_MS ||
                !in->unit_at_press) ? PH_REST : PH_BREW;
    case PH_REST:
        return s.phase_ms + TICK_MS >= REST_MS ? PH_RETURN : PH_REST;
    default:
        return s.phase;
    }
}

static int32_t next_heater(int32_t temp, int32_t state)
{
    if (state == ST_OFF || temp >= TEMP_TARGET_DC) {
        return 0;
    }
    if (temp < TEMP_HEAT_ON_DC || s.state == ST_OFF) {
        return 1;  /* 켤 때는 92.0~93.0℃에서도 바로 데운다 (PWR-012) */
    }
    return s.heater;
}

static int32_t next_motor(const ctrl_in_t *in, int32_t state, phase_t phase)
{
    if (phase == PH_PRESS) {
        return in->unit_at_press ? MOTOR_STOP : MOTOR_PRESS;
    }
    if (state == ST_HEATING || state == ST_READY ||
        phase == PH_WAIT_HOME || phase == PH_RETURN) {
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
    s.phase_ms = 0;
    s.water_dml = 0;
    s.move_ms = 0;
    s.pump_off_ms = REST_MS;
    s.off_pending = 0;
    /* 처음부터 눌려 있던 버튼은 누른 것으로 치지 않는다 (IF-002) */
    s.power_seen = 1;
    s.espresso_seen = 1;
}

void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    const int power_press = in->btn_power && !s.power_seen;
    const int espresso_press = in->btn_espresso && !s.espresso_seen;

    /* 이번 주기의 값을 모두 직전 값으로 정한 뒤 한꺼번에 바꾼다. */
    const int32_t state = next_state(in, power_press, espresso_press);
    const phase_t phase = next_phase(in, state);
    const int32_t heater = next_heater(in->boiler_temp_dc, state);
    const int32_t motor = next_motor(in, state, phase);
    const int32_t pump = (phase == PH_BREW);

    s.off_pending = state == ST_BUSY && s.state == ST_BUSY &&
                    (s.off_pending || power_press);
    /* 펌프를 켠 첫 주기의 유량은 이번 추출의 물이 아니다 (BREW-021) */
    s.water_dml = (pump && s.phase == PH_BREW) ? s.water_dml + in->flow_dml : 0;
    s.phase_ms = (phase == s.phase) ? add_tick(s.phase_ms, BREW_LIMIT_MS) : 0;
    s.move_ms = (motor != MOTOR_STOP && motor == s.motor)
                    ? add_tick(s.move_ms, MOVE_LIMIT_MS) : 0;
    s.pump_off_ms = pump ? 0 : add_tick(s.pump_off_ms, REST_MS);
    s.power_seen = in->btn_power != 0;
    s.espresso_seen = in->btn_espresso != 0;
    s.state = state;
    s.phase = phase;
    s.heater = heater;
    s.motor = motor;

    out->machine_state = state;
    out->heater_on = heater;
    out->grinder_on = (phase == PH_GRIND);
    out->unit_motor = motor;
    out->pump_on = pump;
    out->valve_brew = pump;
}

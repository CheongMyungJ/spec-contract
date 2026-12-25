#include "controller.h"

/* 시간 단위는 모두 제어 주기(100ms) */
#define TEMP_TARGET_DC     930  /* 히터 끔, 예열 완료 */
#define TEMP_REHEAT_DC     920  /* 히터 다시 켬 (릴레이 떨림 방지) */
#define TEMP_NOT_READY_DC  880  /* 이보다 식으면 준비 상태를 거둔다 */
#define TEMP_SENSOR_MIN_DC (-100) /* 측정 범위 양 끝 값은 센서 고장으로 본다 */
#define TEMP_SENSOR_MAX_DC 2000
#define GRIND_TICKS        70
#define RELIEF_TICKS       20
#define ESPRESSO_DML       400
#define MOVE_LIMIT_TICKS   150  /* 유닛이 이 안에 도착하지 않으면 걸린 것 */
#define NO_FLOW_TICKS      100  /* 물이 이만큼 계속 안 흐르면 펌프 중단 */
#define PUMP_LIMIT_TICKS   1200

typedef enum {
    ST_OFF,
    ST_WARMUP,
    ST_READY,
    ST_GRIND,
    ST_PRESS,
    ST_PUMP,
    ST_RELIEF,  /* 압력이 빠지기를 기다림 */
    ST_HOME     /* 유닛을 원위치로 */
} state_t;

static state_t state;
static int32_t ticks;          /* 현재 상태에 들어온 뒤 지난 주기 수 */
static int32_t making;         /* 1 = 한 잔을 만드는 중 (RELIEF/HOME 표시 구분용) */
static int32_t volume_dml;
static int32_t no_flow_ticks;
static int32_t heating;
static int32_t prev_power;
static int32_t prev_espresso;

static void enter(state_t next)
{
    state = next;
    ticks = 0;
}

static int temp_valid(int32_t t)
{
    return t > TEMP_SENSOR_MIN_DC && t < TEMP_SENSOR_MAX_DC;
}

static void update_state(const ctrl_in_t *in, int power_edge, int espresso_edge)
{
    int32_t temp = in->boiler_temp_dc;
    int warm_enough = temp_valid(temp) && temp >= TEMP_NOT_READY_DC;

    if (power_edge) {
        making = 0;
        if (state != ST_OFF) {
            enter(ST_OFF);
        } else {
            heating = 1;
            /* 추출 도중 꺼졌을 수 있으므로 유닛부터 원위치로 돌린다 */
            enter(in->unit_at_home ? ST_WARMUP : ST_RELIEF);
        }
        return;
    }

    if (ticks < INT32_MAX) {
        ticks++;
    }

    switch (state) {
    case ST_OFF:
        break;
    case ST_WARMUP:
        if (!in->unit_at_home) {
            enter(ST_RELIEF);
        } else if (temp_valid(temp) && temp >= TEMP_TARGET_DC) {
            enter(ST_READY);
        }
        break;
    case ST_READY:
        if (!in->unit_at_home) {
            enter(ST_RELIEF);
        } else if (!warm_enough) {
            enter(ST_WARMUP);
        } else if (espresso_edge) {
            making = 1;
            enter(ST_GRIND);
        }
        break;
    case ST_GRIND:
        if (ticks >= GRIND_TICKS) {
            enter(ST_PRESS);
        }
        break;
    case ST_PRESS:
        if (in->unit_at_press) {
            volume_dml = 0;
            no_flow_ticks = 0;
            enter(ST_PUMP);
        } else if (ticks >= MOVE_LIMIT_TICKS) {
            enter(ST_RELIEF);
        }
        break;
    case ST_PUMP:
        volume_dml += in->flow_dml;
        no_flow_ticks = in->flow_dml > 0 ? 0 : no_flow_ticks + 1;
        if (volume_dml >= ESPRESSO_DML || !in->unit_at_press ||
            no_flow_ticks >= NO_FLOW_TICKS || ticks >= PUMP_LIMIT_TICKS) {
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
            /* 한 잔 직후 조금 식은 정도면 바로 준비, 처음 켠 때는 93도까지 */
            enter(making && warm_enough ? ST_READY : ST_WARMUP);
            making = 0;
        } else if (ticks >= MOVE_LIMIT_TICKS) {
            /* 유닛이 걸림: 모터를 계속 돌리지 않고 끈다. 다시 켜면 재시도한다. */
            making = 0;
            enter(ST_OFF);
        }
        break;
    }
}

static void update_heater(int32_t temp)
{
    if (state == ST_OFF || !temp_valid(temp) || temp >= TEMP_TARGET_DC) {
        heating = 0;
    } else if (temp <= TEMP_REHEAT_DC || state == ST_WARMUP) {
        heating = 1;
    }
}

static int32_t display_state(void)
{
    if (state == ST_OFF) {
        return 0;
    }
    if (making) {
        return 3;
    }
    return state == ST_READY ? 2 : 1;
}

void ctrl_init(void)
{
    enter(ST_OFF);
    making = 0;
    volume_dml = 0;
    no_flow_ticks = 0;
    heating = 0;
    prev_power = 0;
    prev_espresso = 0;
}

void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    int power_edge = in->btn_power && !prev_power;
    int espresso_edge = in->btn_espresso && !prev_espresso;

    prev_power = in->btn_power;
    prev_espresso = in->btn_espresso;

    update_state(in, power_edge, espresso_edge);
    update_heater(in->boiler_temp_dc);

    out->machine_state = display_state();
    out->heater_on = heating;
    out->grinder_on = state == ST_GRIND;
    out->unit_motor = 0;
    if (state == ST_PRESS && !in->unit_at_press) {
        out->unit_motor = 1;
    } else if (state == ST_HOME && !in->unit_at_home) {
        out->unit_motor = 2;
    }
    out->pump_on = state == ST_PUMP;
    out->valve_brew = state == ST_PUMP;
}

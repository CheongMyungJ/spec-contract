#include "controller.h"
#include <stdbool.h>
#define CAR_NOT_READY 1
#define CAR_REQUEST 2
#define CAR_FULL 3
#define CHARGE_MIN_DA 60
#define CABLE_MIN_DA 60
#define CABLE_MAX_DA 320
#define HOME_MAX_DA 1000
#define LIMIT_MIN_DA 100
#define LIMIT_DEFAULT_DA 200
#define RAMP_DA 1
#define OVER_MARGIN_DA 10
#define WAIT_MAX_CYCLES 600u
#define OVER_MAX_CYCLES 50u
#define LOAD_BAD_MAX_CYCLES 600u
#define RESUME_CYCLES 100u
typedef enum {
    ST_NONE,
    ST_PLUGGED,
    ST_WAITING,
    ST_RESTING,
    ST_CHARGING,
    ST_DONE
} state_t;
static state_t s_state;
static bool s_prev_start;
static bool s_restart;
static int32_t s_prev_offer_da;
static uint32_t s_wait_cycles;
static uint32_t s_over_cycles;
static int32_t s_good_load_da;
static uint32_t s_bad_cycles;
static uint32_t s_room_cycles;
void ctrl_init(void)
{
    s_state = ST_NONE;
    s_prev_start = true;
    s_restart = false;
    s_prev_offer_da = 0;
    s_wait_cycles = 0;
    s_over_cycles = 0;
    s_good_load_da = 0;
    s_bad_cycles = 0;
    s_room_cycles = 0;
}
static uint32_t count_up(uint32_t n)
{
    return (n < UINT32_MAX) ? n + 1u : n;
}
static int32_t update_home(const ctrl_in_t *in)
{
    const bool load_ok = in->home_load_da >= 0 && in->home_load_da <= HOME_MAX_DA;
    const bool limit_ok = in->home_limit_da >= LIMIT_MIN_DA && in->home_limit_da <= HOME_MAX_DA;
    const int32_t limit = limit_ok ? in->home_limit_da : LIMIT_DEFAULT_DA;
    if (load_ok) {
        s_good_load_da = in->home_load_da;
        s_bad_cycles = 0;
    } else {
        s_bad_cycles = count_up(s_bad_cycles);
    }
    const int32_t room = limit - s_good_load_da;
    s_room_cycles = (load_ok && room >= CHARGE_MIN_DA) ? count_up(s_room_cycles) : 0u;
    return room;
}
static state_t begin_charging(void)
{
    s_over_cycles = 0;
    return ST_CHARGING;
}
static state_t try_start(void)
{
    return (s_room_cycles > 0u) ? begin_charging() : ST_RESTING;
}
static state_t continue_charging(const ctrl_in_t *in, int32_t room)
{
    if (in->car_a == CAR_NOT_READY) {
        return ST_PLUGGED;
    }
    if (in->meas_a_da > s_prev_offer_da + OVER_MARGIN_DA) {
        s_over_cycles++;
    } else {
        s_over_cycles = 0;
    }
    if (s_over_cycles > OVER_MAX_CYCLES + 1u) {
        return ST_PLUGGED;
    }
    if (s_bad_cycles > LOAD_BAD_MAX_CYCLES + 1u || room < CHARGE_MIN_DA) {
        return ST_RESTING;
    }
    return ST_CHARGING;
}
static state_t continue_resting(const ctrl_in_t *in, bool start_edge)
{
    if (start_edge) {
        return ST_PLUGGED;
    }
    if (in->car_a == CAR_REQUEST && s_room_cycles > RESUME_CYCLES) {
        return begin_charging();
    }
    return ST_RESTING;
}
static state_t continue_waiting(const ctrl_in_t *in)
{
    s_wait_cycles++;
    if (s_wait_cycles > WAIT_MAX_CYCLES) {
        return ST_PLUGGED;
    }
    return (in->car_a == CAR_REQUEST) ? try_start() : ST_WAITING;
}
static state_t decide(const ctrl_in_t *in, bool start, int32_t room)
{
    const bool start_edge = start && !s_prev_start;
    const bool restart = s_restart && start;
    s_restart = false;
    if (in->car_a < CAR_NOT_READY || in->car_a > CAR_FULL) {
        return ST_NONE;
    }
    if (in->car_a == CAR_FULL) {
        return ST_DONE;
    }
    if (in->stop_btn_a != 0) {
        const bool stopped_now = s_state == ST_CHARGING || s_state == ST_WAITING
                              || s_state == ST_RESTING;
        s_restart = restart || (stopped_now && start && s_prev_start);
        return ST_PLUGGED;
    }
    if (in->cable_a_da < CABLE_MIN_DA || in->cable_a_da > CABLE_MAX_DA) {
        return ST_PLUGGED;
    }
    if (s_state == ST_CHARGING) {
        return continue_charging(in, room);
    }
    if (s_state == ST_RESTING) {
        return continue_resting(in, start_edge);
    }
    if (start_edge || restart) {
        if (in->car_a == CAR_REQUEST) {
            return try_start();
        }
        s_wait_cycles = 0;
        return ST_WAITING;
    }
    if (s_state == ST_WAITING) {
        return continue_waiting(in);
    }
    return ST_PLUGGED;
}
static int32_t charge_offer(const ctrl_in_t *in, int32_t room, bool was_charging)
{
    const int32_t target = (in->cable_a_da < room) ? in->cable_a_da : room;
    if (was_charging && target > s_prev_offer_da + RAMP_DA) {
        return s_prev_offer_da + RAMP_DA;
    }
    return target;
}
void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    const bool start = in->start_btn_a == 1;
    const bool was_charging = s_state == ST_CHARGING;
    const int32_t room = update_home(in);
    s_state = decide(in, start, room);
    s_prev_start = start;
    out->relay_a = 0;
    out->offer_a_da = 0;
    switch (s_state) {
    case ST_CHARGING:
        out->relay_a = 1;
        out->offer_a_da = charge_offer(in, room, was_charging);
        out->lamp_a = 2;
        break;
    case ST_PLUGGED:
        out->lamp_a = 1;
        break;
    case ST_WAITING:
    case ST_RESTING:
        out->lamp_a = 4;
        break;
    case ST_DONE:
        out->lamp_a = 3;
        break;
    case ST_NONE:
    default:
        out->lamp_a = 0;
        break;
    }
    s_prev_offer_da = out->offer_a_da;
}

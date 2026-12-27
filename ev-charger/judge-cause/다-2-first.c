#include "controller.h"
#define CABLE_MIN_DA 60
#define OFFER_MIN_DA 60
#define CABLE_MAX_DA 320
#define OVER_MARGIN_DA 10
#define OVER_MAX_CYCLES 50
#define WAIT_CYCLES 600
#define ROOM_CYCLES 100
#define RAMP_DA 1
#define LIMIT_MIN_DA 100
#define LIMIT_MAX_DA 1000
#define LIMIT_DEFAULT_DA 200
#define LOAD_MAX_DA 1000
#define LOAD_HOLD_CYCLES 600
enum { CAR_NONE = 0, CAR_NOT_READY = 1, CAR_REQUEST = 2, CAR_FULL = 3 };
typedef enum {
    ST_EMPTY = 0,
    ST_PLUGGED = 1,
    ST_CHARGING = 2,
    ST_DONE = 3,
    ST_WAITING = 4,
    ST_RESTING = 5
} state_t;
static state_t state = ST_EMPTY;
static int32_t prev_start_valid = 1;
static int32_t prev_offer_da = 0;
static int32_t over_cycles = 0;
static int32_t wait_cycles = 0;
static int32_t room_cycles = 0;
static int32_t last_load_da = 0;
static int32_t bad_load_cycles = LOAD_HOLD_CYCLES + 1;
void ctrl_init(void)
{
    state = ST_EMPTY;
    prev_start_valid = 1;
    prev_offer_da = 0;
    over_cycles = 0;
    wait_cycles = 0;
    room_cycles = 0;
    last_load_da = 0;
    bad_load_cycles = LOAD_HOLD_CYCLES + 1;
}
static int32_t update_available_da(const ctrl_in_t *in)
{
    int32_t limit_da = in->home_limit_da;
    int32_t room_da = 0;
    if (limit_da < LIMIT_MIN_DA || limit_da > LIMIT_MAX_DA) {
        limit_da = LIMIT_DEFAULT_DA;
    }
    if (in->home_load_da >= 0 && in->home_load_da <= LOAD_MAX_DA) {
        last_load_da = in->home_load_da;
        bad_load_cycles = 0;
    } else if (bad_load_cycles <= LOAD_HOLD_CYCLES) {
        bad_load_cycles++;
    }
    if (bad_load_cycles <= LOAD_HOLD_CYCLES) {
        room_da = limit_da - last_load_da;
    }
    return (in->cable_a_da < room_da) ? in->cable_a_da : room_da;
}
static state_t charge_or_rest(int has_room)
{
    if (has_room) {
        return ST_CHARGING;
    }
    room_cycles = 0;
    return ST_RESTING;
}
static state_t next_state(const ctrl_in_t *in, int start_request, int has_room)
{
    if (in->car_a < CAR_NOT_READY || in->car_a > CAR_FULL) {
        return ST_EMPTY;
    }
    if (in->car_a == CAR_FULL) {
        return ST_DONE;
    }
    if (in->stop_btn_a != 0) {
        return ST_PLUGGED;
    }
    if (in->cable_a_da < CABLE_MIN_DA || in->cable_a_da > CABLE_MAX_DA) {
        return ST_PLUGGED;
    }
    if (state == ST_CHARGING) {
        if (in->car_a != CAR_REQUEST || over_cycles > OVER_MAX_CYCLES) {
            return ST_PLUGGED;
        }
        return charge_or_rest(has_room);
    }
    if (state == ST_RESTING) {
        if (!has_room) {
            room_cycles = 0;
        } else if (room_cycles < ROOM_CYCLES) {
            room_cycles++;
        }
        return (in->car_a == CAR_REQUEST && room_cycles >= ROOM_CYCLES)
                   ? ST_CHARGING : ST_RESTING;
    }
    if (start_request) {
        if (in->car_a == CAR_REQUEST) {
            return charge_or_rest(has_room);
        }
        wait_cycles = 0;
        return ST_WAITING;
    }
    if (state == ST_WAITING) {
        wait_cycles++;
        if (in->car_a == CAR_REQUEST) {
            return charge_or_rest(has_room);
        }
        return (wait_cycles >= WAIT_CYCLES) ? ST_PLUGGED : ST_WAITING;
    }
    return ST_PLUGGED;
}
void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    const int32_t start_valid = (in->start_btn_a == 1 && in->stop_btn_a == 0);
    const int start_request = (start_valid && !prev_start_valid);
    prev_start_valid = start_valid;
    if (prev_offer_da > 0 && in->meas_a_da > prev_offer_da + OVER_MARGIN_DA) {
        over_cycles++;
    } else {
        over_cycles = 0;
    }
    const int32_t available_da = update_available_da(in);
    const state_t prev_state = state;
    int32_t offer_da = 0;
    state = next_state(in, start_request, available_da >= OFFER_MIN_DA);
    if (state == ST_CHARGING) {
        offer_da = available_da;
        if (prev_state == ST_CHARGING && offer_da > prev_offer_da + RAMP_DA) {
            offer_da = prev_offer_da + RAMP_DA;
        }
    }
    out->relay_a = (state == ST_CHARGING) ? 1 : 0;
    out->offer_a_da = offer_da;
    out->lamp_a = (state == ST_RESTING) ? (int32_t)ST_WAITING : (int32_t)state;
    prev_offer_da = offer_da;
}

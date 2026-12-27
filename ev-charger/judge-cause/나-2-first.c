#include "controller.h"
#include <stdbool.h>
enum { CAR_NOT_READY = 1, CAR_REQUEST = 2, CAR_FULL = 3 };
enum { LAMP_OFF = 0, LAMP_PLUGGED = 1, LAMP_CHARGING = 2, LAMP_DONE = 3, LAMP_WAITING = 4 };
#define CABLE_MIN_DA 60
#define CABLE_MAX_DA 320
#define OFFER_MIN_DA 60
#define OFFER_STEP_DA 1
#define LIMIT_MIN_DA 100
#define LIMIT_MAX_DA 1000
#define LIMIT_DEFAULT_DA 200
#define LOAD_MIN_DA 0
#define LOAD_MAX_DA 1000
#define OVER_MARGIN_DA 10
#define OVER_LIMIT_TICKS 50u
#define WAIT_LIMIT_TICKS 600u
#define LOAD_HOLD_TICKS 600u
#define ROOM_HOLD_TICKS 100u
typedef enum {
    ST_IDLE,
    ST_WAIT,
    ST_PAUSE,
    ST_CHARGE,
    ST_DONE
} state_t;
static state_t state;
static bool prev_start;
static bool prev_stop;
static bool resume_armed;
static bool over_active;
static uint32_t over_ticks;
static uint32_t wait_ticks;
static int32_t last_offer_da;
static bool pause_from_charge;
static uint32_t room_ticks;
static int32_t good_load_da;
static uint32_t bad_load_ticks;
void ctrl_init(void)
{
    state = ST_IDLE;
    prev_start = true;
    prev_stop = false;
    resume_armed = false;
    over_active = false;
    over_ticks = 0;
    wait_ticks = 0;
    last_offer_da = 0;
    pause_from_charge = false;
    room_ticks = 0;
    good_load_da = 0;
    bad_load_ticks = LOAD_HOLD_TICKS + 2u;
}
static int32_t home_room(int32_t limit_da, int32_t load_da)
{
    if (load_da >= LOAD_MIN_DA && load_da <= LOAD_MAX_DA) {
        good_load_da = load_da;
        bad_load_ticks = 0;
    } else if (bad_load_ticks <= LOAD_HOLD_TICKS + 1u) {
        bad_load_ticks++;
    }
    if (bad_load_ticks > LOAD_HOLD_TICKS + 1u || limit_da > LIMIT_MAX_DA) {
        return 0;
    }
    if (limit_da < LIMIT_MIN_DA) {
        limit_da = LIMIT_DEFAULT_DA;
    }
    return limit_da - good_load_da;
}
static bool room_held(bool room_ok)
{
    if (!room_ok) {
        room_ticks = 0;
    } else if (room_ticks <= ROOM_HOLD_TICKS) {
        room_ticks++;
    }
    return room_ticks > ROOM_HOLD_TICKS;
}
static bool overcurrent_expired(int32_t meas_da)
{
    if (state != ST_CHARGE || meas_da <= last_offer_da + OVER_MARGIN_DA) {
        over_active = false;
        return false;
    }
    if (!over_active) {
        over_active = true;
        over_ticks = 0;
    } else {
        over_ticks++;
    }
    return over_ticks > OVER_LIMIT_TICKS;
}
static bool start_signal(bool start, bool stop, bool resume_allowed)
{
    bool pressed = start && !prev_start;
    if (stop && !prev_stop) {
        resume_armed = prev_start && (state == ST_CHARGE || state == ST_WAIT ||
                                      state == ST_PAUSE);
    }
    if (!start || !resume_allowed) {
        resume_armed = false;
    }
    bool resumed = resume_armed && !stop;
    if (!stop) {
        resume_armed = false;
    }
    prev_start = start;
    prev_stop = stop;
    return pressed || resumed;
}
void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    const int32_t car = in->car_a;
    const int32_t cable = in->cable_a_da;
    const bool stop = in->stop_btn_a != 0;
    const bool plugged = car == CAR_NOT_READY || car == CAR_REQUEST || car == CAR_FULL;
    const bool cable_ok = cable >= CABLE_MIN_DA && cable <= CABLE_MAX_DA;
    const bool over = overcurrent_expired(in->meas_a_da);
    const bool start = start_signal(in->start_btn_a != 0, stop,
                                    plugged && car != CAR_FULL && cable_ok);
    const int32_t room = home_room(in->home_limit_da, in->home_load_da);
    const bool room_ok = room >= OFFER_MIN_DA;
    const bool held = room_held(room_ok);
    const bool was_charging = state == ST_CHARGE;
    const state_t ready_state = (car != CAR_REQUEST) ? ST_WAIT
                              : room_ok ? ST_CHARGE : ST_PAUSE;
    if (state == ST_WAIT) {
        wait_ticks++;
    }
    if (!plugged) {
        state = ST_IDLE;
    } else if (car == CAR_FULL) {
        state = ST_DONE;
    } else if (stop || !cable_ok) {
        state = ST_IDLE;
    } else if (state == ST_CHARGE) {
        if (car != CAR_REQUEST || over) {
            state = ST_IDLE;
        } else if (!room_ok) {
            state = ST_PAUSE;
            pause_from_charge = true;
        }
    } else if (state == ST_PAUSE) {
        if (car == CAR_REQUEST && (pause_from_charge ? held : room_ok)) {
            state = ST_CHARGE;
        }
    } else if (start) {
        state = ready_state;
        wait_ticks = 0;
        pause_from_charge = false;
    } else if (state == ST_WAIT && wait_ticks <= WAIT_LIMIT_TICKS) {
        state = ready_state;
        pause_from_charge = false;
    } else {
        state = ST_IDLE;
    }
    out->relay_a = 0;
    out->offer_a_da = 0;
    switch (state) {
    case ST_CHARGE:
        out->relay_a = 1;
        out->offer_a_da = cable < room ? cable : room;
        if (was_charging && out->offer_a_da > last_offer_da) {
            out->offer_a_da = last_offer_da + OFFER_STEP_DA;
        }
        out->lamp_a = LAMP_CHARGING;
        break;
    case ST_WAIT:
    case ST_PAUSE:
        out->lamp_a = LAMP_WAITING;
        break;
    case ST_DONE:
        out->lamp_a = LAMP_DONE;
        break;
    case ST_IDLE:
    default:
        out->lamp_a = plugged ? LAMP_PLUGGED : LAMP_OFF;
        break;
    }
    last_offer_da = out->offer_a_da;
}

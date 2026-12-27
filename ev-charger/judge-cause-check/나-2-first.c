#include "controller.h"
#include <stdbool.h>
#define OFFER_MAX_DA 320
#define OFFER_MIN_DA 60
#define OVER_MARGIN_DA 10
#define OVER_LIMIT_TICKS 50
#define WAIT_LIMIT_TICKS 600
#define LIMIT_MIN_DA 100
#define LIMIT_MAX_DA 1000
#define LIMIT_DEFAULT_DA 200
#define LOAD_MIN_DA 0
#define LOAD_MAX_DA 1000
#define LOAD_HOLD_TICKS 600
#define RESUME_TICKS 100
#define LONG_REST_TICKS 3000
#define REST_WINDOW_TICKS 36000
#define LONG_REST_COUNT 3
enum { CAR_NONE = 0, CAR_NOT_READY = 1, CAR_REQUEST = 2, CAR_FULL = 3 };
typedef enum {
    ST_EMPTY,
    ST_PLUGGED,
    ST_CHARGING,
    ST_DONE,
    ST_WAITING,
    ST_RESTING
} state_t;
static state_t state;
static bool prev_start;
static bool restart_armed;
static int32_t wait_ticks;
static int32_t over_ticks;
static int32_t last_offer_da;
static int32_t load_da;
static int32_t load_age;
static int32_t good_ticks;
static int32_t rest_ticks;
static bool long_rest;
static int32_t rest_age[LONG_REST_COUNT];
static int32_t tick_up(int32_t ticks, int32_t limit)
{
    return (ticks <= limit) ? ticks + 1 : ticks;
}
static void clear_rest_history(void)
{
    for (int i = 0; i < LONG_REST_COUNT; i++) {
        rest_age[i] = REST_WINDOW_TICKS + 1;
    }
}
void ctrl_init(void)
{
    state = ST_EMPTY;
    prev_start = true;
    restart_armed = false;
    wait_ticks = 0;
    over_ticks = 0;
    last_offer_da = 0;
    load_da = 0;
    load_age = LOAD_HOLD_TICKS + 1;
    good_ticks = 0;
    rest_ticks = 0;
    long_rest = false;
    clear_rest_history();
}
static int32_t update_spare(const ctrl_in_t *in)
{
    if (in->home_load_da >= LOAD_MIN_DA && in->home_load_da <= LOAD_MAX_DA) {
        load_da = in->home_load_da;
        load_age = 0;
    } else {
        load_age = tick_up(load_age, LOAD_HOLD_TICKS);
    }
    if (load_age > LOAD_HOLD_TICKS) {
        return 0;
    }
    const bool limit_ok = in->home_limit_da >= LIMIT_MIN_DA && in->home_limit_da <= LIMIT_MAX_DA;
    return (limit_ok ? in->home_limit_da : LIMIT_DEFAULT_DA) - load_da;
}
static void enter_rest(bool from_charging)
{
    if (from_charging && load_age <= LOAD_HOLD_TICKS) {
        for (int i = LONG_REST_COUNT - 1; i > 0; i--) {
            rest_age[i] = rest_age[i - 1];
        }
        rest_age[0] = 0;
    }
    long_rest = from_charging && rest_age[LONG_REST_COUNT - 1] <= REST_WINDOW_TICKS;
    good_ticks = 0;
    rest_ticks = 0;
    state = ST_RESTING;
}
static void update_state(const ctrl_in_t *in, bool start, int32_t spare)
{
    if (in->car_a != CAR_NOT_READY && in->car_a != CAR_REQUEST) {
        restart_armed = false;
        if (in->car_a == CAR_FULL) {
            state = ST_DONE;
        } else {
            state = ST_EMPTY;
            clear_rest_history();
        }
        return;
    }
    if (state == ST_EMPTY || state == ST_DONE) {
        state = ST_PLUGGED;
    }
    if (in->stop_btn_a != 0) {
        if (state == ST_CHARGING) {
            restart_armed = true;
        }
        if (!start) {
            restart_armed = false;
        }
        state = ST_PLUGGED;
        return;
    }
    const bool request = start && (!prev_start || restart_armed);
    restart_armed = false;
    if (state == ST_WAITING) {
        wait_ticks++;
    } else if (state == ST_PLUGGED && request) {
        state = ST_WAITING;
        wait_ticks = 0;
    }
    const bool enough = spare >= OFFER_MIN_DA;
    if (state == ST_PLUGGED) {
        return;
    }
    if (in->cable_a_da < OFFER_MIN_DA) {
        state = ST_PLUGGED;
    } else if (state == ST_WAITING) {
        if (wait_ticks > WAIT_LIMIT_TICKS) {
            state = ST_PLUGGED;
        } else if (in->car_a == CAR_REQUEST) {
            if (enough) {
                state = ST_CHARGING;
            } else {
                enter_rest(false);
            }
        }
    } else if (state == ST_CHARGING) {
        if (in->car_a == CAR_NOT_READY || over_ticks > OVER_LIMIT_TICKS + 1) {
            state = ST_PLUGGED;
        } else if (!enough) {
            enter_rest(true);
        }
    } else {
        rest_ticks = tick_up(rest_ticks, LONG_REST_TICKS);
        good_ticks = enough ? tick_up(good_ticks, RESUME_TICKS) : 0;
        if (in->car_a == CAR_REQUEST && good_ticks > RESUME_TICKS &&
            (!long_rest || rest_ticks >= LONG_REST_TICKS)) {
            state = ST_CHARGING;
        }
    }
}
static int32_t lamp_of(state_t s)
{
    switch (s) {
    case ST_PLUGGED: return 1;
    case ST_CHARGING: return 2;
    case ST_DONE: return 3;
    case ST_WAITING:
    case ST_RESTING: return 4;
    case ST_EMPTY:
    default: return 0;
    }
}
void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    const bool start = (in->start_btn_a != 0);
    const int32_t spare = update_spare(in);
    for (int i = 0; i < LONG_REST_COUNT; i++) {
        rest_age[i] = tick_up(rest_age[i], REST_WINDOW_TICKS);
    }
    if (last_offer_da > 0 && in->meas_a_da > last_offer_da + OVER_MARGIN_DA) {
        over_ticks++;
    } else {
        over_ticks = 0;
    }
    update_state(in, start, spare);
    prev_start = start;
    int32_t offer = 0;
    if (state == ST_CHARGING) {
        offer = (in->cable_a_da < OFFER_MAX_DA) ? in->cable_a_da : OFFER_MAX_DA;
        if (offer > spare) {
            offer = spare;
        }
    }
    last_offer_da = offer;
    out->relay_a = (state == ST_CHARGING) ? 1 : 0;
    out->offer_a_da = offer;
    out->lamp_a = lamp_of(state);
}

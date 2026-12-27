#include "controller.h"
#define CAR_NONE 0
#define CAR_DEMAND 2
#define CAR_FULL 3
#define OFFER_MIN_DA 60
#define OFFER_MAX_DA 320
#define OVER_MARGIN_DA 10
#define OVER_TICKS 50
#define REQUEST_TICKS 600
#define RAMP_DA 1
#define LIMIT_MIN_DA 100
#define LIMIT_MAX_DA 1000
#define LIMIT_SUBST_DA 200
#define LOAD_MAX_DA 1000
#define LOAD_HOLD_TICKS 600
#define RESUME_TICKS 100
#define LONG_REST_TICKS 3000
#define REST_WINDOW_TICKS 36000
typedef enum {
    ST_NONE = 0,
    ST_PLUGGED = 1,
    ST_CHARGING = 2,
    ST_DONE = 3,
    ST_WAITING = 4,
    ST_RESTING = 5
} state_t;
typedef struct {
    int32_t da;
    int known;
    int can_start;
} spare_t;
static state_t state;
static int prev_start;
static int prev_stop;
static int32_t prev_offer_da;
static int32_t over_count;
static int32_t wait_ticks;
static int32_t load_da;
static int32_t load_age;
static int32_t rest_age;
static int32_t rest_age2;
static int rest_long;
static int32_t spare_count;
static void age_tick(int32_t *age, int32_t max)
{
    if (*age <= max) {
        ++*age;
    }
}
static void forget_rests(void)
{
    rest_age = REST_WINDOW_TICKS + 1;
    rest_age2 = REST_WINDOW_TICKS + 1;
}
void ctrl_init(void)
{
    state = ST_NONE;
    prev_start = 1;
    prev_stop = 0;
    prev_offer_da = 0;
    over_count = 0;
    wait_ticks = 0;
    load_da = 0;
    load_age = LOAD_HOLD_TICKS + 1;
    forget_rests();
    rest_long = 0;
    spare_count = 0;
}
static spare_t read_spare(const ctrl_in_t *in)
{
    const int load_ok = in->home_load_da >= 0 && in->home_load_da <= LOAD_MAX_DA;
    const int limit_ok = in->home_limit_da >= LIMIT_MIN_DA && in->home_limit_da <= LIMIT_MAX_DA;
    spare_t spare;
    if (load_ok) {
        load_da = in->home_load_da;
        load_age = 0;
    } else {
        age_tick(&load_age, LOAD_HOLD_TICKS);
    }
    spare.da = (limit_ok ? in->home_limit_da : LIMIT_SUBST_DA) - load_da;
    spare.known = load_age <= LOAD_HOLD_TICKS;
    spare.can_start = load_ok && spare.da >= OFFER_MIN_DA;
    return spare;
}
static state_t begin_rest(void)
{
    rest_long = rest_age2 <= REST_WINDOW_TICKS;
    rest_age2 = rest_age;
    rest_age = 0;
    spare_count = 0;
    return ST_RESTING;
}
static state_t continue_rest(int ready, int can_start)
{
    if (can_start) {
        age_tick(&spare_count, RESUME_TICKS);
    } else {
        spare_count = 0;
    }
    if (ready && spare_count > RESUME_TICKS && (!rest_long || rest_age >= LONG_REST_TICKS)) {
        return ST_CHARGING;
    }
    return ST_RESTING;
}
static state_t try_start(int ready, int can_start)
{
    if (!ready) {
        return ST_WAITING;
    }
    return can_start ? ST_CHARGING : begin_rest();
}
static int overcurrent_trip(int32_t meas_da)
{
    if (meas_da > prev_offer_da + OVER_MARGIN_DA) {
        over_count++;
    } else {
        over_count = 0;
    }
    return over_count > OVER_TICKS + 1;
}
static state_t next_state(const ctrl_in_t *in, const spare_t *spare, int stop, int request)
{
    const int ready = in->car_a == CAR_DEMAND && in->cable_a_da >= OFFER_MIN_DA;
    if (in->car_a <= CAR_NONE || in->car_a > CAR_FULL) {
        return ST_NONE;
    }
    if (in->car_a == CAR_FULL) {
        return ST_DONE;
    }
    if (stop) {
        return ST_PLUGGED;
    }
    if (state == ST_CHARGING) {
        if (overcurrent_trip(in->meas_a_da)) {
            return ST_PLUGGED;
        }
        if (!ready) {
            return ST_PLUGGED;
        }
        return spare->known && spare->da >= OFFER_MIN_DA ? ST_CHARGING : begin_rest();
    }
    if (state == ST_RESTING) {
        return continue_rest(ready, spare->can_start);
    }
    if (request) {
        wait_ticks = 0;
        return try_start(ready, spare->can_start);
    }
    if (state == ST_WAITING && ++wait_ticks <= REQUEST_TICKS) {
        return try_start(ready, spare->can_start);
    }
    return ST_PLUGGED;
}
static int32_t min_da(int32_t a, int32_t b)
{
    return a < b ? a : b;
}
void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    const int start = in->start_btn_a == 1;
    const int stop = in->stop_btn_a != 0;
    const int request = start && !stop && (!prev_start || prev_stop);
    const spare_t spare = read_spare(in);
    const state_t prev_state = state;
    int32_t offer_da = 0;
    age_tick(&rest_age, REST_WINDOW_TICKS);
    age_tick(&rest_age2, REST_WINDOW_TICKS);
    state = next_state(in, &spare, stop, request);
    if (state == ST_NONE) {
        forget_rests();
    }
    if (state == ST_CHARGING) {
        offer_da = min_da(min_da(in->cable_a_da, OFFER_MAX_DA), spare.da);
        if (prev_state == ST_CHARGING) {
            offer_da = min_da(offer_da, prev_offer_da + RAMP_DA);
        }
    } else {
        over_count = 0;
    }
    prev_start = start;
    prev_stop = stop;
    prev_offer_da = offer_da;
    out->relay_a = state == ST_CHARGING;
    out->offer_a_da = offer_da;
    out->lamp_a = state == ST_RESTING ? (int32_t)ST_WAITING : (int32_t)state;
}

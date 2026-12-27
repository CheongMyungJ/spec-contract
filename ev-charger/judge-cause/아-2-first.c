#include "controller.h"
#include <stdbool.h>
enum { CAR_NONE = 0, CAR_NOT_READY = 1, CAR_REQUEST = 2, CAR_FULL = 3 };
enum { LAMP_DARK = 0, LAMP_PLUGGED = 1, LAMP_CHARGING = 2, LAMP_DONE = 3, LAMP_WAITING = 4 };
#define OVER_MARGIN_DA 10
#define OVER_LIMIT_STEPS 50
#define WAIT_LIMIT_STEPS 600
#define MIN_OFFER_DA 60
#define HOME_LOAD_MAX_DA 1000
#define BAD_LIMIT_STEPS 600
#define HOLD_STEPS 100
#define REST_WINDOW_STEPS 36000
#define LONG_REST_STEPS 3000
#define RAMP_DA 1
typedef struct {
    bool session;
    bool relay;
    bool start_held;
    bool stopped;
    int32_t offer_da;
    int32_t over_count;
    int32_t wait_count;
    int32_t car;
    bool paused;
    bool long_rest;
    int32_t last_load_da;
    int32_t bad_count;
    int32_t hold_count;
    int32_t rest_age1;
    int32_t rest_age2;
    int32_t room_da;
} state_t;
#define INITIAL_STATE { \
    .start_held = true, \
    .car = CAR_NONE, \
    .bad_count = BAD_LIMIT_STEPS + 1, \
    .rest_age1 = REST_WINDOW_STEPS + 1, \
    .rest_age2 = REST_WINDOW_STEPS + 1 \
}
static const state_t INITIAL = INITIAL_STATE;
static state_t s = INITIAL_STATE;
static int32_t count_up(int32_t count, int32_t limit)
{
    return count > limit ? count : count + 1;
}
static int32_t min_i32(int32_t a, int32_t b)
{
    return a < b ? a : b;
}
void ctrl_init(void)
{
    s = INITIAL;
}
void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    const state_t prev = s;
    const bool start = in->start_btn_a != 0;
    const bool stop = in->stop_btn_a != 0;
    const bool can_charge = in->car_a == CAR_NOT_READY || in->car_a == CAR_REQUEST;
    const bool start_press = start && !stop && (!prev.start_held || prev.stopped);
    const bool over = prev.relay && in->meas_a_da > prev.offer_da + OVER_MARGIN_DA;
    s.over_count = over ? count_up(prev.over_count, OVER_LIMIT_STEPS) : 0;
    const bool over_trip = s.over_count > OVER_LIMIT_STEPS;
    const bool home_bad = in->home_load_da < 0 || in->home_load_da > HOME_LOAD_MAX_DA;
    if (!home_bad) {
        s.last_load_da = in->home_load_da;
    }
    s.bad_count = home_bad ? count_up(prev.bad_count, BAD_LIMIT_STEPS) : 0;
    const bool load_unknown = s.bad_count > BAD_LIMIT_STEPS;
    const int32_t home_room = in->home_limit_da - s.last_load_da;
    const bool is_short = load_unknown || home_room < MIN_OFFER_DA;
    const bool waiting = prev.session && prev.car == CAR_NOT_READY && !prev.paused && !start_press;
    s.wait_count = waiting ? count_up(prev.wait_count, WAIT_LIMIT_STEPS) : 0;
    const bool wait_over = s.wait_count > WAIT_LIMIT_STEPS;
    const bool car_paused = prev.relay && in->car_a == CAR_NOT_READY && !start_press;
    s.session = (prev.session || start_press)
             && can_charge && !stop && !over_trip && !wait_over && !car_paused;
    if (!s.session) {
        s.hold_count = 0;
    } else if (is_short) {
        s.hold_count = HOLD_STEPS;
    } else if (prev.hold_count > 0) {
        s.hold_count = prev.hold_count - 1;
    }
    const bool rest_start = prev.relay && is_short && in->car_a == CAR_REQUEST && !stop && !over_trip;
    const bool lack_rest = rest_start && !load_unknown;
    if (in->car_a == CAR_NONE) {
        s.rest_age1 = REST_WINDOW_STEPS + 1;
        s.rest_age2 = REST_WINDOW_STEPS + 1;
        s.long_rest = false;
    } else {
        s.rest_age1 = count_up(prev.rest_age1, REST_WINDOW_STEPS);
        s.rest_age2 = count_up(prev.rest_age2, REST_WINDOW_STEPS);
        if (lack_rest) {
            s.long_rest = s.rest_age2 <= REST_WINDOW_STEPS;
            s.rest_age2 = s.rest_age1;
            s.rest_age1 = 0;
        }
    }
    const bool rest_block = s.long_rest && s.rest_age1 < LONG_REST_STEPS;
    s.relay = s.session && in->car_a == CAR_REQUEST
           && !is_short && s.hold_count == 0 && !rest_block;
    if (!s.relay) {
        s.room_da = 0;
    } else if (prev.relay) {
        s.room_da = min_i32(home_room, prev.room_da + RAMP_DA);
    } else {
        s.room_da = home_room;
    }
    s.offer_da = s.relay ? min_i32(in->cable_a_da, s.room_da) : 0;
    s.paused = s.session && !s.relay && (rest_start || prev.paused);
    s.stopped = stop && can_charge && (prev.stopped || (prev.relay && !over_trip));
    s.start_held = start;
    s.car = in->car_a;
    out->relay_a = s.relay ? 1 : 0;
    out->offer_a_da = s.offer_da;
    if (in->car_a == CAR_FULL) {
        out->lamp_a = LAMP_DONE;
    } else if (!can_charge) {
        out->lamp_a = LAMP_DARK;
    } else if (s.relay) {
        out->lamp_a = LAMP_CHARGING;
    } else if (s.session) {
        out->lamp_a = LAMP_WAITING;
    } else {
        out->lamp_a = LAMP_PLUGGED;
    }
}

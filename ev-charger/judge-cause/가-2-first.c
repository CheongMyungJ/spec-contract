#include "controller.h"
#include <stdbool.h>
enum { CAR_NONE = 0, CAR_NOT_READY = 1, CAR_REQUEST = 2, CAR_FULL = 3 };
enum { LAMP_DARK = 0, LAMP_PLUGGED = 1, LAMP_CHARGING = 2, LAMP_DONE = 3, LAMP_WAITING = 4 };
#define STEP_MS 100
#define WAIT_LIMIT_MS 60000
#define OVER_LIMIT_MS 5000
#define OVER_MARGIN_DA 10
#define MIN_OFFER_DA 60
#define RAMP_DA 1
#define LOAD_MAX_DA 1000
#define BAD_LIMIT_MS 60000
#define BAD_NEVER_MS (BAD_LIMIT_MS + STEP_MS)
#define ROOM_HOLD_MS 10000
#define LONG_REST_MS 300000
#define REST_WINDOW_MS 3600000
#define REST_NEVER_MS (REST_WINDOW_MS + STEP_MS)
typedef struct {
    bool relay;
    int32_t offer_da;
    int32_t lamp;
    bool pending;
    int32_t wait_ms;
    int32_t over_ms;
    bool start_held;
    bool stop_held;
    bool hold_live;
    bool need_press;
    bool paused;
    bool been_on;
    bool long_rest;
    int32_t room_ms;
    int32_t last_load_da;
    int32_t bad_ms;
    int32_t pause_age_ms;
    int32_t prev_pause_age_ms;
} state_t;
#define STATE_INIT { .lamp = LAMP_DARK, .start_held = true, .bad_ms = BAD_NEVER_MS, \
                     .pause_age_ms = REST_NEVER_MS, .prev_pause_age_ms = REST_NEVER_MS }
static state_t s = STATE_INIT;
void ctrl_init(void)
{
    static const state_t init = STATE_INIT;
    s = init;
}
static int32_t min_i32(int32_t a, int32_t b)
{
    return a < b ? a : b;
}
static int32_t tick(int32_t ms, int32_t limit)
{
    return min_i32(ms + STEP_MS, limit);
}
static int32_t lamp_for(int32_t car, bool relay, bool waiting, int32_t prev_lamp)
{
    switch (car) {
    case CAR_FULL:
        return LAMP_DONE;
    case CAR_REQUEST:
        if (relay) {
            return LAMP_CHARGING;
        }
        return waiting ? LAMP_WAITING : LAMP_PLUGGED;
    case CAR_NOT_READY:
        if (waiting) {
            return LAMP_WAITING;
        }
        return prev_lamp == LAMP_DONE ? LAMP_DONE : LAMP_PLUGGED;
    default:
        return LAMP_DARK;
    }
}
void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    const state_t p = s;
    const int32_t car = in->car_a;
    const bool start = in->start_btn_a != 0;
    const bool stop = in->stop_btn_a != 0;
    const bool not_ready = car == CAR_NOT_READY;
    const bool plugged_not_full = not_ready || car == CAR_REQUEST;
    if (in->home_load_da >= 0 && in->home_load_da <= LOAD_MAX_DA) {
        s.last_load_da = in->home_load_da;
        s.bad_ms = 0;
    } else {
        s.bad_ms = tick(p.bad_ms, BAD_NEVER_MS);
    }
    const int32_t room_da = in->home_limit_da - s.last_load_da;
    const bool room_ok = s.bad_ms <= BAD_LIMIT_MS && room_da >= MIN_OFFER_DA;
    const bool over_draw = p.relay && in->meas_a_da > p.offer_da + OVER_MARGIN_DA;
    s.over_ms = over_draw ? p.over_ms + STEP_MS : 0;
    const bool over_cut = s.over_ms > OVER_LIMIT_MS;
    const bool start_press = start && !p.start_held;
    const bool start_req = start && !stop && !over_cut &&
                           (start_press || (p.stop_held && p.hold_live));
    s.room_ms = p.paused && room_ok ? tick(p.room_ms, ROOM_HOLD_MS) : 0;
    const bool resume_ok = room_ok && s.room_ms >= ROOM_HOLD_MS &&
                           (!p.long_rest || p.pause_age_ms + STEP_MS >= LONG_REST_MS);
    const bool rest_cancel = p.paused && (stop || (start_press && p.been_on));
    const bool wait_due = p.pending && p.wait_ms + STEP_MS >= WAIT_LIMIT_MS;
    const bool cut_other = over_cut || (not_ready && p.relay && !start_req);
    const bool ended_other = cut_other || (not_ready && wait_due && !start_req);
    const bool wants = car == CAR_REQUEST && !stop && !over_cut && !rest_cancel &&
                       (start_req || p.relay || p.pending || p.paused);
    s.relay = wants && (p.paused ? resume_ok : room_ok);
    s.paused = (wants && !s.relay) || (p.paused && not_ready && !rest_cancel);
    s.been_on = s.relay || (s.paused && p.been_on);
    s.offer_da = 0;
    if (s.relay) {
        s.offer_da = min_i32(in->cable_a_da, room_da);
        if (p.relay) {
            s.offer_da = min_i32(s.offer_da, p.offer_da + RAMP_DA);
        }
    }
    const bool charge_rest = s.paused && p.relay;
    if (car == CAR_NONE) {
        s.pause_age_ms = REST_NEVER_MS;
        s.prev_pause_age_ms = REST_NEVER_MS;
    } else if (charge_rest) {
        s.pause_age_ms = 0;
        s.prev_pause_age_ms = tick(p.pause_age_ms, REST_NEVER_MS);
    } else {
        s.pause_age_ms = tick(p.pause_age_ms, REST_NEVER_MS);
        s.prev_pause_age_ms = tick(p.prev_pause_age_ms, REST_NEVER_MS);
    }
    s.long_rest = charge_rest ? p.prev_pause_age_ms + STEP_MS <= REST_WINDOW_MS
                              : s.paused && p.paused && p.long_rest;
    s.pending = not_ready && !stop && !p.paused &&
                (start_req || (p.pending && !wait_due));
    s.wait_ms = (s.pending && !start_req) ? p.wait_ms + STEP_MS : 0;
    const bool usable_press = start_press && !(stop && p.need_press);
    s.hold_live = start && plugged_not_full && !ended_other && !rest_cancel &&
                  (usable_press || p.hold_live);
    if (cut_other) {
        s.need_press = true;
    } else if (start_req || !plugged_not_full) {
        s.need_press = false;
    }
    s.lamp = lamp_for(car, s.relay, s.pending || s.paused, p.lamp);
    s.start_held = start;
    s.stop_held = stop;
    out->relay_a = s.relay ? 1 : 0;
    out->offer_a_da = s.offer_da;
    out->lamp_a = s.lamp;
}

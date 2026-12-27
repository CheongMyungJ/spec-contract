#include "controller.h"
#include <stdbool.h>
enum { CAR_NONE = 0, CAR_NOT_READY = 1, CAR_WANTS = 2, CAR_FULL = 3 };
enum { LAMP_OFF = 0, LAMP_PLUGGED = 1, LAMP_CHARGING = 2, LAMP_DONE = 3, LAMP_WAITING = 4 };
#define OVER_MARGIN_DA 10
#define OVER_TRIP_STEPS 51
#define WAIT_OVER_STEPS 601
#define MIN_OFFER_DA 60
#define HOME_LOAD_MAX_DA 1000
#define BAD_OVER_STEPS 601
#define ROOM_BACK_STEPS 100
static struct {
    bool request;
    bool finished;
    bool start_seen;
    bool held_start;
    bool resting;
    bool relay;
    int32_t offer_da;
    int32_t over_count;
    int32_t wait_count;
    int32_t room_count;
    int32_t last_load_da;
    int32_t bad_count;
} s;
static int32_t count_up(int32_t count, int32_t limit)
{
    return (count < limit) ? count + 1 : limit;
}
void ctrl_init(void)
{
    s.request = false;
    s.finished = false;
    s.start_seen = true;
    s.held_start = false;
    s.resting = false;
    s.relay = false;
    s.offer_da = 0;
    s.over_count = 0;
    s.wait_count = 0;
    s.room_count = 0;
    s.last_load_da = 0;
    s.bad_count = BAD_OVER_STEPS;
}
void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    const int32_t car = in->car_a;
    const bool start = in->start_btn_a != 0;
    const bool stop = in->stop_btn_a != 0;
    const bool was_on = s.relay;
    const bool was_resting = s.resting;
    const bool start_press = start && !stop && (!s.start_seen || s.held_start);
    const bool home_ok = in->home_load_da >= 0 && in->home_load_da <= HOME_LOAD_MAX_DA;
    if (home_ok) {
        s.last_load_da = in->home_load_da;
        s.bad_count = 0;
    } else {
        s.bad_count = count_up(s.bad_count, BAD_OVER_STEPS);
    }
    const int32_t room_da =
        (s.bad_count < BAD_OVER_STEPS) ? in->home_limit_da - s.last_load_da : 0;
    const bool room_ok = room_da >= MIN_OFFER_DA;
    if (was_resting && home_ok && room_ok) {
        s.room_count = count_up(s.room_count, ROOM_BACK_STEPS);
    } else {
        s.room_count = 0;
    }
    if (was_on && in->meas_a_da > s.offer_da + OVER_MARGIN_DA) {
        s.over_count = count_up(s.over_count, OVER_TRIP_STEPS);
    } else {
        s.over_count = 0;
    }
    const bool over_trip = s.over_count >= OVER_TRIP_STEPS;
    if (s.request && !was_on && !was_resting && !start_press) {
        s.wait_count = count_up(s.wait_count, WAIT_OVER_STEPS);
    } else {
        s.wait_count = 0;
    }
    const bool wait_over = s.wait_count >= WAIT_OVER_STEPS;
    const bool blocked = car == CAR_NONE || car == CAR_FULL || stop || over_trip;
    const bool accepted = start_press && !blocked;
    const bool withdrawn = was_on && car == CAR_NOT_READY && !start_press;
    if (accepted) {
        s.request = true;
    } else if (blocked || withdrawn || wait_over) {
        s.request = false;
    }
    if (car == CAR_FULL) {
        s.finished = true;
    } else if (car == CAR_NONE || car == CAR_WANTS || accepted) {
        s.finished = false;
    }
    const bool power_ok = room_ok
                          && (!was_resting || start_press || s.room_count >= ROOM_BACK_STEPS);
    s.relay = s.request && car == CAR_WANTS && power_ok;
    if (s.relay) {
        s.offer_da = (in->cable_a_da < room_da) ? in->cable_a_da : room_da;
    } else {
        s.offer_da = 0;
    }
    s.resting = s.request && !s.relay && (car == CAR_WANTS || was_resting);
    int32_t lamp;
    if (car == CAR_NONE) {
        lamp = LAMP_OFF;
    } else if (s.finished) {
        lamp = LAMP_DONE;
    } else if (s.relay) {
        lamp = LAMP_CHARGING;
    } else if (s.request) {
        lamp = LAMP_WAITING;
    } else {
        lamp = LAMP_PLUGGED;
    }
    const bool stop_cut = was_on && stop && car == CAR_WANTS && !over_trip;
    s.held_start = stop && start && car != CAR_NONE && car != CAR_FULL
                   && (stop_cut || s.held_start);
    s.start_seen = start;
    out->relay_a = s.relay ? 1 : 0;
    out->offer_a_da = s.offer_da;
    out->lamp_a = lamp;
}

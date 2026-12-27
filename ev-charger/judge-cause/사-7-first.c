#include "controller.h"
#include <stdbool.h>
enum { CAR_NONE = 0, CAR_NOT_READY = 1, CAR_WANTS = 2, CAR_FULL = 3 };
enum { LAMP_OFF = 0, LAMP_PLUGGED = 1, LAMP_CHARGING = 2, LAMP_DONE = 3, LAMP_WAITING = 4 };
enum { CARD_MSG_NONE = 0, CARD_MSG_ACCEPTED = 1, CARD_MSG_REJECTED = 2 };
enum { FAULT_NONE = 0, FAULT_LEAK = 1, FAULT_HEAT = 2 };
enum { CONN_A = 0, CONN_B = 1, CONN_COUNT = 2 };
#define OVER_MARGIN_DA 10
#define OVER_TRIP_STEPS 51
#define WAIT_OVER_STEPS 601
#define MIN_OFFER_DA 60
#define MAX_OFFER_DA 320
#define RISE_DA 1
#define HOME_LOAD_MAX_DA 1000
#define BAD_OVER_STEPS 601
#define HOME_LIMIT_MIN_DA 100
#define HOME_LIMIT_DEFAULT_DA 200
#define ROOM_BACK_STEPS 100
#define LONG_REST_STEPS 3000
#define REST_WINDOW_STEPS 36000
#define REST_AGE_NONE (REST_WINDOW_STEPS + 1)
#define JOIN_STEPS 10
#define JOIN_RESUME_STEPS 100
#define JOIN_PRESS_STEPS 300
#define REFILL_STEPS 6000
#define CARD_NONE 0
#define CARD_MAX 50
#define CARD_AGE_OVER 6001
#define TEMP_FAULT_DC 900
#define TEMP_HOT_DC 800
#define TEMP_COOL_DC 750
#define FAULT_CLEAR_STEPS 601
#define FAULT_LATCH_COUNT 3
#define JOIN_RESUME_ROOM_DA 120
#define PAIR_DA 120
#define SUN_BACK_STEPS 600
#define BRIDGE_OVER_STEPS 6001
#define CARD_DAY_OVER 864001
typedef struct {
    bool request;
    bool finished;
    bool start_seen;
    bool resting;
    bool long_rest;
    bool relay;
    int32_t base_da;
    int32_t heat_cap_da;
    int32_t offer_da;
    int32_t over_count;
    int32_t obeyed_da;
    int32_t wait_count;
    int32_t join_left;
    bool was_full;
    int32_t refill_left;
    int32_t rest_age;
    int32_t prev_rest_age;
    bool window;
    bool skip;
    bool charged;
    bool awaiting;
    bool lock;
    int32_t user;
    bool need_tap;
    bool began;
    int32_t card_age;
    int32_t card_day;
    bool served;
    int32_t bridge;
    bool armed;
    int32_t sched_start_min;
    int32_t sched_end_min;
    int32_t fault;
    int32_t fault_left;
    int32_t fault_count;
    bool need_reset;
    bool hot;
} conn_t;
typedef struct {
    int32_t car;
    bool start;
    bool stop;
    int32_t cable_da;
    int32_t meas_da;
    bool sched_on;
    int32_t sched_start_min;
    int32_t sched_end_min;
    bool leak;
    int32_t temp_dc;
    bool solar_on;
    bool sun_on;
    bool closed;
    bool owner_here;
    bool release;
    bool grant;
    bool stop_ok;
    bool owner_stop;
    bool press;
    bool cancel;
    bool withdrawn;
    bool over_trip;
    bool able;
    bool sun_own;
    bool ready;
    bool can;
} cycle_t;
typedef struct {
    int32_t limit_da;
    int32_t last_load_da;
    int32_t bad_count;
    int32_t room_count;
    int32_t wide_count;
} home_t;
typedef struct {
    int32_t spare_da;
    int32_t pair_need_da;
    int32_t sun_count;
    int32_t pair_count;
} sun_t;
typedef struct {
    int32_t seen;
    int32_t msg;
} reader_t;
static conn_t conns[CONN_COUNT];
static home_t home;
static sun_t sun;
static reader_t reader;
static bool reset_seen;
static int32_t min_i32(int32_t a, int32_t b)
{
    return (a < b) ? a : b;
}
static int32_t max_i32(int32_t a, int32_t b)
{
    return (a > b) ? a : b;
}
static int32_t count_up(int32_t count, int32_t limit)
{
    return (count < limit) ? count + 1 : limit;
}
void ctrl_init(void)
{
    const conn_t first = {
        .start_seen = true,
        .rest_age = REST_AGE_NONE,
        .prev_rest_age = REST_AGE_NONE,
        .card_age = CARD_AGE_OVER,
        .card_day = CARD_DAY_OVER,
        .heat_cap_da = MAX_OFFER_DA,
    };
    conns[CONN_A] = first;
    conns[CONN_B] = first;
    home.limit_da = HOME_LIMIT_DEFAULT_DA;
    home.last_load_da = 0;
    home.bad_count = BAD_OVER_STEPS;
    home.room_count = 0;
    home.wide_count = 0;
    sun = (sun_t){0};
    reader.seen = CARD_NONE;
    reader.msg = CARD_MSG_NONE;
    reset_seen = true;
}
static int32_t update_home(const ctrl_in_t *in)
{
    const bool sensor_ok = in->home_load_da >= 0 && in->home_load_da <= HOME_LOAD_MAX_DA;
    home.limit_da = (in->home_limit_da < HOME_LIMIT_MIN_DA)
                    ? HOME_LIMIT_DEFAULT_DA : in->home_limit_da;
    if (sensor_ok) {
        home.last_load_da = in->home_load_da;
        home.bad_count = 0;
    } else {
        home.bad_count = count_up(home.bad_count, BAD_OVER_STEPS);
    }
    const int32_t room_da = (home.bad_count < BAD_OVER_STEPS)
                            ? home.limit_da - home.last_load_da : 0;
    if (sensor_ok && room_da >= MIN_OFFER_DA) {
        home.room_count = count_up(home.room_count, ROOM_BACK_STEPS);
    } else {
        home.room_count = 0;
    }
    home.wide_count = (sensor_ok && room_da >= PAIR_DA)
                      ? count_up(home.wide_count, SUN_BACK_STEPS) : 0;
    return room_da;
}
static void update_sun(int32_t spare_da, int32_t room_da)
{
    sun.spare_da = spare_da;
    sun.pair_need_da = min_i32(PAIR_DA, room_da);
    sun.sun_count = (spare_da >= MIN_OFFER_DA) ? count_up(sun.sun_count, SUN_BACK_STEPS) : 0;
    sun.pair_count = (room_da >= MIN_OFFER_DA && spare_da >= sun.pair_need_da)
                     ? count_up(sun.pair_count, SUN_BACK_STEPS) : 0;
}
static void update_fault(conn_t *c, const conn_t *prev, const cycle_t *now, bool reset_pressed)
{
    const bool overheated = now->temp_dc > TEMP_FAULT_DC;
    const bool hazard = now->leak || overheated;
    const bool reset_ok = prev->need_reset && reset_pressed && !hazard;
    if (reset_ok || (now->car == CAR_NONE && !prev->need_reset)) {
        c->fault_count = 0;
    } else if (hazard && prev->fault == FAULT_NONE && prev->relay) {
        c->fault_count = count_up(prev->fault_count, FAULT_LATCH_COUNT);
    }
    c->need_reset = !reset_ok && (prev->need_reset || c->fault_count >= FAULT_LATCH_COUNT);
    if (hazard) {
        c->fault_left = FAULT_CLEAR_STEPS;
    } else if (reset_ok) {
        c->fault_left = 0;
    } else {
        c->fault_left = max_i32(prev->fault_left - 1, 0);
    }
    if (now->leak) {
        c->fault = FAULT_LEAK;
    } else if (overheated) {
        c->fault = FAULT_HEAT;
    } else if (!c->need_reset && c->fault_left == 0) {
        c->fault = FAULT_NONE;
    }
    if (now->temp_dc > TEMP_HOT_DC) {
        c->hot = true;
    } else if (now->temp_dc < TEMP_COOL_DC) {
        c->hot = false;
    }
}
static bool in_window(const cycle_t *now, int32_t clock_min)
{
    if (!now->sched_on) {
        return false;
    }
    if (now->sched_start_min <= now->sched_end_min) {
        return clock_min >= now->sched_start_min && clock_min < now->sched_end_min;
    }
    return clock_min >= now->sched_start_min || clock_min < now->sched_end_min;
}
static bool update_over(conn_t *c, const conn_t *prev, const conn_t *other_prev,
                        int32_t meas_da, int32_t other_meas_da)
{
    if (prev->relay && meas_da > prev->offer_da + OVER_MARGIN_DA) {
        c->over_count = count_up(prev->over_count, OVER_TRIP_STEPS);
        c->obeyed_da = max_i32(prev->obeyed_da, prev->offer_da);
    } else {
        c->over_count = 0;
        c->obeyed_da = prev->offer_da;
    }
    const bool surge = prev->relay && other_prev->relay
                       && meas_da > c->obeyed_da + OVER_MARGIN_DA
                       && home.last_load_da + meas_da + other_meas_da > home.limit_da;
    return surge || c->over_count >= OVER_TRIP_STEPS;
}
static void read_controls(conn_t *c, const conn_t *prev, const conn_t *other_prev, cycle_t *now,
                          int32_t card, bool tapped)
{
    now->owner_here = prev->user != CARD_NONE && card == prev->user;
    now->release = tapped && now->owner_here && (prev->lock || prev->request);
    const bool used_by_other = other_prev->user == card
                               && (other_prev->lock || other_prev->request || other_prev->armed);
    now->grant = tapped && prev->user == CARD_NONE && now->car != CAR_NONE && !used_by_other;
    const bool anyone_stops = !prev->lock && !prev->began && c->fault == FAULT_NONE;
    now->stop_ok = now->stop && (now->owner_here || anyone_stops);
    now->owner_stop = prev->request
                      && (now->release || (now->stop_ok && (prev->lock || prev->began)));
    if (now->owner_stop) {
        c->card_age = CARD_AGE_OVER;
    } else if (now->grant || (tapped && now->owner_here)) {
        c->card_age = 0;
    } else {
        c->card_age = count_up(prev->card_age, CARD_AGE_OVER);
    }
    c->card_day = (now->grant || (tapped && now->owner_here))
                  ? 0 : count_up(prev->card_day, CARD_DAY_OVER);
    const bool fresh_press = now->start && !prev->start_seen;
    now->press = fresh_press && !now->stop
                 && !(prev->need_tap && c->card_age >= CARD_AGE_OVER);
    now->cancel = prev->resting && prev->fault == FAULT_NONE && c->fault == FAULT_NONE
                  && fresh_press;
    now->withdrawn = prev->relay && now->car == CAR_NOT_READY && !now->press;
}
static void update_skip(conn_t *c, const conn_t *prev, const cycle_t *now)
{
    c->charged = c->window && now->car != CAR_NONE && (prev->relay || prev->charged);
    const bool filled = c->charged && prev->request && now->car == CAR_FULL;
    const bool ended = !now->closed
                       && (now->over_trip || now->withdrawn || now->release || filled);
    const bool rescheduled = now->sched_start_min != prev->sched_start_min
                             || now->sched_end_min != prev->sched_end_min;
    const bool latch_miss = c->need_reset && c->window
                            && !(now->press && now->car != CAR_NONE && now->car != CAR_FULL)
                            && (prev->window ? prev->skip : !prev->request);
    if (now->stop_ok || now->cancel || latch_miss || ended) {
        c->skip = true;
    } else if (!now->sched_on || now->car == CAR_NONE || rescheduled
               || (now->press && now->car != CAR_FULL)
               || (prev->window && !c->window)) {
        c->skip = false;
    }
    c->sched_start_min = now->sched_start_min;
    c->sched_end_min = now->sched_end_min;
}
static bool day_over(const conn_t *c, const conn_t *prev, const cycle_t *now)
{
    return now->sun_on && sun.sun_count < SUN_BACK_STEPS
           && prev->request && !prev->relay && prev->join_left == 0
           && !prev->served && !prev->lock && !prev->began
           && c->card_day >= CARD_DAY_OVER;
}
static void update_user(conn_t *c, const conn_t *prev, const conn_t *other_prev,
                        const cycle_t *now, const cycle_t *other_now, int32_t card)
{
    const bool expired = c->card_age >= CARD_AGE_OVER && !prev->request && !prev->armed;
    const bool partner_left = prev->user == other_prev->user && !prev->request
                              && other_now->car == CAR_NONE;
    if (now->car == CAR_NONE || day_over(c, prev, now)) {
        c->user = CARD_NONE;
    } else if (prev->lock) {
        c->user = prev->user;
    } else if (expired || (prev->user != CARD_NONE && partner_left)) {
        c->user = CARD_NONE;
    } else if (now->grant) {
        c->user = card;
    }
}
static bool sched_arrived(const conn_t *c, const conn_t *prev, const cycle_t *now)
{
    return c->window && !prev->window && !c->skip && now->car != CAR_FULL;
}
static void choose_user(const conn_t prev[CONN_COUNT], const cycle_t now[CONN_COUNT])
{
    conn_t *const a = &conns[CONN_A];
    conn_t *const b = &conns[CONN_B];
    const bool shared = a->user != CARD_NONE && a->user == b->user
                        && !prev[CONN_A].lock && !prev[CONN_B].lock
                        && !prev[CONN_A].request && !prev[CONN_B].request;
    if (!shared) {
        return;
    }
    if (now[CONN_A].press
        || (!now[CONN_B].press && sched_arrived(a, &prev[CONN_A], &now[CONN_A]))) {
        b->user = CARD_NONE;
    } else if (now[CONN_B].press || sched_arrived(b, &prev[CONN_B], &now[CONN_B])) {
        a->user = CARD_NONE;
    }
}
static void update_request(conn_t *c, const conn_t *prev, const cycle_t *now, int32_t other_user)
{
    const bool own_card = c->user != CARD_NONE && c->user != other_user;
    c->armed = own_card && (prev->armed || prev->lock || (now->press && now->car != CAR_FULL));
    if (prev->request && !prev->relay && !prev->resting && prev->join_left == 0
        && !now->press && !c->window) {
        c->wait_count = count_up(prev->wait_count, WAIT_OVER_STEPS);
    } else {
        c->wait_count = 0;
    }
    const bool blocked = now->car == CAR_NONE || now->car == CAR_FULL
                         || now->stop_ok || now->over_trip || now->closed
                         || c->user == CARD_NONE || now->release;
    const bool accepted = now->press && !blocked && !now->cancel;
    const bool auto_start = c->window && !c->skip && now->car == CAR_WANTS && !prev->request
                            && own_card;
    const bool sched_off = prev->awaiting && !prev->resting && !now->sched_on
                           && now->car == CAR_WANTS && own_card;
    const bool wait_over = c->wait_count >= WAIT_OVER_STEPS;
    if (accepted || ((auto_start || sched_off) && !blocked)) {
        c->request = true;
    } else if (blocked || now->cancel || now->withdrawn || wait_over) {
        c->request = false;
    }
    c->need_tap = c->user != CARD_NONE && !c->request
                  && (prev->need_tap || now->owner_stop || now->release);
    if (now->car == CAR_FULL) {
        c->finished = true;
    } else if (now->car == CAR_NONE || now->car == CAR_WANTS || accepted) {
        c->finished = false;
    }
    if (now->car == CAR_FULL) {
        c->was_full = true;
    } else if (now->car == CAR_NONE || prev->relay) {
        c->was_full = false;
    }
}
static int32_t next_refill_left(int id, const conn_t prev[CONN_COUNT])
{
    const int other = CONN_COUNT - 1 - id;
    if (!conns[id].request || !conns[other].request || prev[id].relay) {
        return 0;
    }
    if (!prev[id].request && conns[id].was_full && prev[other].relay) {
        return REFILL_STEPS;
    }
    return max_i32(prev[id].refill_left - 1, 0);
}
static bool is_able(const conn_t *c, const conn_t *prev, const cycle_t *now, int32_t room_da)
{
    const bool rest_done = home.room_count >= ROOM_BACK_STEPS
                           && (!prev->long_rest || prev->rest_age + 1 >= LONG_REST_STEPS)
                           && (!now->sun_on || sun.sun_count >= SUN_BACK_STEPS);
    return c->fault == FAULT_NONE && c->request && now->car == CAR_WANTS && room_da >= MIN_OFFER_DA
           && (prev->relay || !prev->resting || rest_done);
}
static void update_bridge(int id, const conn_t prev[CONN_COUNT], cycle_t now[CONN_COUNT],
                          int32_t room_da)
{
    const int other = CONN_COUNT - 1 - id;
    conn_t *const c = &conns[id];
    bool pair = true;
    for (int i = 0; i < CONN_COUNT; i++) {
        pair = pair && now[i].sun_on && prev[i].relay && conns[i].request
               && now[i].car == CAR_WANTS && conns[i].fault == FAULT_NONE;
    }
    const bool tight = room_da < PAIR_DA && now[other].able && conns[other].refill_left == 0
                       && (!now[other].sun_on || prev[other].relay);
    const bool buying = now[id].sun_on && prev[id].relay && !tight
                        && sun.spare_da < (pair ? sun.pair_need_da : MIN_OFFER_DA);
    if (!c->request) {
        c->bridge = 0;
    } else if (buying) {
        c->bridge = count_up(prev[id].bridge, BRIDGE_OVER_STEPS);
    }
    now[id].sun_own = prev[id].relay && c->bridge < BRIDGE_OVER_STEPS && !tight;
    const bool sun_ok = !now[id].sun_on || now[id].sun_own
                        || (sun.spare_da >= MIN_OFFER_DA
                            && (prev[id].relay || sun.sun_count >= SUN_BACK_STEPS));
    now[id].ready = now[id].able && sun_ok;
}
static bool must_yield(int id, const conn_t prev[CONN_COUNT], const cycle_t now[CONN_COUNT],
                       int32_t room_da)
{
    const int other = CONN_COUNT - 1 - id;
    const bool fresh = prev[id].relay || !prev[id].resting;
    if (!now[other].sun_on || !now[other].ready) {
        return false;
    }
    if (!now[id].sun_on) {
        const bool room_enough = room_da >= PAIR_DA
                                 && (fresh || home.wide_count >= SUN_BACK_STEPS);
        return conns[other].refill_left == 0 && !room_enough;
    }
    const bool sun_enough = sun.spare_da >= sun.pair_need_da
                            && (fresh || sun.pair_count >= SUN_BACK_STEPS);
    if (sun_enough || now[id].sun_own) {
        return false;
    }
    if (id == CONN_A) {
        return prev[CONN_B].relay && (now[CONN_B].sun_own || !prev[CONN_A].relay);
    }
    return prev[CONN_A].relay || !prev[CONN_B].relay;
}
static int32_t next_join_left(int id, const conn_t prev[CONN_COUNT],
                              const cycle_t now[CONN_COUNT], int32_t room_da)
{
    const int other = CONN_COUNT - 1 - id;
    if (!now[CONN_A].can || !now[CONN_B].can || prev[id].relay) {
        return 0;
    }
    if (prev[other].relay) {
        return (prev[id].join_left > 0) ? prev[id].join_left - 1
                                        : max_i32(conns[id].refill_left, JOIN_STEPS);
    }
    if (conns[id].refill_left > 0) {
        return max_i32(conns[id].refill_left, JOIN_STEPS);
    }
    if (conns[other].refill_left > 0) {
        return 0;
    }
    if (id == CONN_A) {
        return 0;
    }
    if (now[CONN_A].press && now[CONN_B].press
        && !prev[CONN_A].resting && !prev[CONN_B].resting) {
        return JOIN_PRESS_STEPS;
    }
    return (room_da >= JOIN_RESUME_ROOM_DA) ? JOIN_RESUME_STEPS : 0;
}
static int32_t sun_limit(const cycle_t *now, bool split)
{
    if (!now->sun_on) {
        return MAX_OFFER_DA;
    }
    return min_i32(max_i32(split ? sun.spare_da / 2 : sun.spare_da, MIN_OFFER_DA), MAX_OFFER_DA);
}
static void update_base(const conn_t prev[CONN_COUNT], const cycle_t now[CONN_COUNT],
                          int32_t room_da)
{
    conn_t *const a = &conns[CONN_A];
    conn_t *const b = &conns[CONN_B];
    const bool a_joining = a->join_left > 0 && a->join_left <= JOIN_STEPS;
    const bool b_joining = b->join_left > 0 && b->join_left <= JOIN_STEPS;
    const bool shared = (a->relay && (b->relay || b_joining)) || (b->relay && a_joining);
    if (shared) {
        const bool sun_split = now[CONN_A].sun_on && now[CONN_B].sun_on;
        int32_t base_da = room_da / 2;
        for (int i = 0; i < CONN_COUNT; i++) {
            base_da = min_i32(base_da, min_i32(now[i].cable_da, sun_limit(&now[i], sun_split)));
            if (prev[i].relay) {
                base_da = min_i32(base_da, prev[i].base_da + RISE_DA);
            }
        }
        a->base_da = a->relay ? base_da : 0;
        b->base_da = b->relay ? base_da : 0;
        return;
    }
    for (int i = 0; i < CONN_COUNT; i++) {
        if (conns[i].relay) {
            const int32_t rise_da = prev[i].relay
                                    ? max_i32(prev[i].base_da + RISE_DA, MIN_OFFER_DA)
                                    : MAX_OFFER_DA;
            const int32_t cap_da = min_i32(min_i32(now[i].cable_da, room_da),
                                           sun_limit(&now[i], false));
            conns[i].base_da = min_i32(cap_da, rise_da);
        } else {
            conns[i].base_da = 0;
        }
    }
}
static void update_offer(conn_t *c, const conn_t *prev)
{
    if (!c->relay) {
        c->heat_cap_da = MAX_OFFER_DA;
    } else if (c->hot) {
        if (!prev->relay) {
            c->heat_cap_da = max_i32(c->base_da / 2, MIN_OFFER_DA);
        } else if (!prev->hot) {
            c->heat_cap_da = max_i32(prev->offer_da / 2, MIN_OFFER_DA);
        }
    } else {
        c->heat_cap_da = min_i32(prev->heat_cap_da + RISE_DA, MAX_OFFER_DA);
    }
    c->offer_da = min_i32(c->base_da, c->heat_cap_da);
}
static void update_rest(conn_t *c, const conn_t *prev, const cycle_t *now, bool load_short)
{
    c->resting = c->request && !c->relay
                 && (prev->resting || (now->car == CAR_WANTS && c->join_left == 0));
    if (now->car == CAR_NONE) {
        c->rest_age = REST_AGE_NONE;
        c->prev_rest_age = REST_AGE_NONE;
        c->long_rest = false;
        return;
    }
    const bool rest_start = c->resting && !prev->resting;
    const bool counted = rest_start && prev->relay && load_short;
    c->rest_age = count_up(prev->rest_age, REST_AGE_NONE);
    c->prev_rest_age = count_up(prev->prev_rest_age, REST_AGE_NONE);
    if (rest_start) {
        c->long_rest = counted && c->prev_rest_age <= REST_WINDOW_STEPS;
    }
    if (counted) {
        c->prev_rest_age = c->rest_age;
        c->rest_age = 0;
    }
}
static bool sched_pending(const conn_t *c, const cycle_t *now)
{
    return now->sched_on && now->sched_start_min != now->sched_end_min && !c->skip;
}
static bool is_awaiting(const conn_t *c, const cycle_t *now, int32_t other_user)
{
    return now->closed && sched_pending(c, now) && c->user != CARD_NONE && c->user != other_user
           && now->car != CAR_NONE && !c->finished;
}
static int32_t lamp_of(const conn_t *c, const cycle_t *now)
{
    if (now->car == CAR_NONE) {
        return LAMP_OFF;
    }
    if (c->finished) {
        return LAMP_DONE;
    }
    if (c->relay) {
        return LAMP_CHARGING;
    }
    return (c->request || c->lock || (c->armed && sched_pending(c, now))) ? LAMP_WAITING : LAMP_PLUGGED;
}
static void update_reader(int32_t card, bool accepted)
{
    if (card == CARD_NONE) {
        reader.msg = CARD_MSG_NONE;
    } else if (card != reader.seen) {
        reader.msg = accepted ? CARD_MSG_ACCEPTED : CARD_MSG_REJECTED;
    }
    reader.seen = card;
}
void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    const conn_t prev[CONN_COUNT] = { conns[CONN_A], conns[CONN_B] };
    const int32_t prev_limit_da = home.limit_da;
    cycle_t now[CONN_COUNT] = {
        { .car = in->car_a, .start = in->start_btn_a != 0, .stop = in->stop_btn_a != 0,
          .cable_da = in->cable_a_da, .meas_da = in->meas_a_da,
          .sched_on = in->sched_on_a != 0, .sched_start_min = in->sched_start_a_min,
          .sched_end_min = in->sched_end_a_min,
          .leak = in->leak_a != 0, .temp_dc = in->temp_a_dc,
          .solar_on = in->solar_on_a != 0 },
        { .car = in->car_b, .start = in->start_btn_b != 0, .stop = in->stop_btn_b != 0,
          .cable_da = in->cable_b_da, .meas_da = in->meas_b_da,
          .sched_on = in->sched_on_b != 0, .sched_start_min = in->sched_start_b_min,
          .sched_end_min = in->sched_end_b_min,
          .leak = in->leak_b != 0, .temp_dc = in->temp_b_dc,
          .solar_on = in->solar_on_b != 0 },
    };
    const int32_t card = in->card_id;
    const bool tapped = card > CARD_NONE && card <= CARD_MAX && card != reader.seen;
    const bool reset_pressed = in->reset_btn != 0 && !reset_seen;
    const int32_t room_da = update_home(in);
    update_sun(in->solar_spare_da, room_da);
    const bool load_short = home.bad_count < BAD_OVER_STEPS
                            && prev_limit_da - home.last_load_da < MIN_OFFER_DA;
    for (int i = 0; i < CONN_COUNT; i++) {
        const int other = CONN_COUNT - 1 - i;
        update_fault(&conns[i], &prev[i], &now[i], reset_pressed);
        conns[i].window = in_window(&now[i], in->clock_min);
        now[i].closed = now[i].sched_on && !conns[i].window;
        now[i].sun_on = now[i].solar_on && !conns[i].window;
        now[i].over_trip = update_over(&conns[i], &prev[i], &prev[other],
                                       now[i].meas_da, now[other].meas_da);
        read_controls(&conns[i], &prev[i], &prev[other], &now[i], card, tapped);
        update_skip(&conns[i], &prev[i], &now[i]);
        update_user(&conns[i], &prev[i], &prev[other], &now[i], &now[other], card);
    }
    choose_user(prev, now);
    for (int i = 0; i < CONN_COUNT; i++) {
        const int other = CONN_COUNT - 1 - i;
        update_request(&conns[i], &prev[i], &now[i], conns[other].user);
        now[i].able = is_able(&conns[i], &prev[i], &now[i], room_da);
    }
    for (int i = 0; i < CONN_COUNT; i++) {
        conns[i].refill_left = next_refill_left(i, prev);
    }
    for (int i = 0; i < CONN_COUNT; i++) {
        update_bridge(i, prev, now, room_da);
    }
    for (int i = 0; i < CONN_COUNT; i++) {
        now[i].can = now[i].ready && !must_yield(i, prev, now, room_da);
    }
    for (int i = 0; i < CONN_COUNT; i++) {
        conns[i].join_left = next_join_left(i, prev, now, room_da);
        conns[i].relay = now[i].can && conns[i].join_left == 0;
        conns[i].lock = conns[i].relay
                        || (prev[i].lock && !now[i].release && now[i].car != CAR_NONE
                            && conns[i].fault == FAULT_NONE);
        conns[i].began = conns[i].request && (conns[i].relay || prev[i].began);
        conns[i].served = conns[i].user != CARD_NONE && (conns[i].relay || prev[i].served);
    }
    update_base(prev, now, room_da);
    for (int i = 0; i < CONN_COUNT; i++) {
        update_offer(&conns[i], &prev[i]);
        update_rest(&conns[i], &prev[i], &now[i], load_short);
        conns[i].start_seen = now[i].start;
        conns[i].awaiting = is_awaiting(&conns[i], &now[i], conns[CONN_COUNT - 1 - i].user);
    }
    update_reader(card, tapped && (now[CONN_A].grant || now[CONN_B].grant
                                   || now[CONN_A].owner_here || now[CONN_B].owner_here));
    reset_seen = in->reset_btn != 0;
    out->relay_a = conns[CONN_A].relay ? 1 : 0;
    out->offer_a_da = conns[CONN_A].offer_da;
    out->lamp_a = lamp_of(&conns[CONN_A], &now[CONN_A]);
    out->relay_b = conns[CONN_B].relay ? 1 : 0;
    out->offer_b_da = conns[CONN_B].offer_da;
    out->lamp_b = lamp_of(&conns[CONN_B], &now[CONN_B]);
    out->card_msg = reader.msg;
    out->lock_a = conns[CONN_A].lock ? 1 : 0;
    out->user_a = conns[CONN_A].user;
    out->lock_b = conns[CONN_B].lock ? 1 : 0;
    out->user_b = conns[CONN_B].user;
    out->fault_a = conns[CONN_A].fault;
    out->need_reset_a = conns[CONN_A].need_reset ? 1 : 0;
    out->fault_b = conns[CONN_B].fault;
    out->need_reset_b = conns[CONN_B].need_reset ? 1 : 0;
}

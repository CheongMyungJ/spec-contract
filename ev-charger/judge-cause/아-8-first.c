#include "controller.h"
#include <stdbool.h>
enum { CAR_NONE = 0, CAR_NOT_READY = 1, CAR_REQUEST = 2, CAR_FULL = 3 };
enum { LAMP_DARK = 0, LAMP_PLUGGED = 1, LAMP_CHARGING = 2, LAMP_DONE = 3, LAMP_WAITING = 4 };
enum { MSG_SILENT = 0, MSG_ACCEPTED = 1, MSG_REJECTED = 2 };
enum { NO_FAULT = 0, FAULT_LEAK = 1, FAULT_HEAT = 2 };
enum { A = 0, B = 1, CONN_COUNT = 2 };
#define OVER_MARGIN_DA 10
#define OVER_LIMIT_STEPS 50
#define DROP_GRACE_STEPS 50
#define WAIT_LIMIT_STEPS 600
#define MIN_OFFER_DA 60
#define HOME_LIMIT_MIN_DA 100
#define HOME_LIMIT_ALT_DA 200
#define HOME_LOAD_MAX_DA 1000
#define BAD_LIMIT_STEPS 600
#define HOLD_STEPS 100
#define REST_WINDOW_STEPS 36000
#define LONG_REST_STEPS 3000
#define RAMP_DA 1
#define JOIN_STEPS 10
#define JOIN_REST_STEPS 100
#define JOIN_START_STEPS 300
#define REFILL_STEPS 6000
#define CARD_MAX 50
#define CARD_STEPS 6000
#define FAULT_TEMP_DC 900
#define FAULT_CLEAR_STEPS 600
#define FAULT_LIMIT 3
#define HOT_ON_DC 800
#define HOT_OFF_DC 750
#define HOT_CAP_NONE_DA 320
#define SUN_HOLD_STEPS 600
#define GRID_USE_STEPS 6000
#define SUN_LIMIT_NONE_DA 1000
#define PRIO_PAIR_DA 180
#define DAY_MIN 1440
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
    bool prio_btn;
} conn_in_t;
typedef struct {
    bool in_time;
    bool in_window;
    bool outside;
    bool upcoming;
} sched_t;
typedef struct {
    bool session;
    bool relay;
    bool start_held;
    int32_t offer_da;
    int32_t over_count;
    int32_t drop_age;
    int32_t wait_count;
    int32_t car;
    bool paused;
    bool long_rest;
    int32_t hold_count;
    int32_t rest_age1;
    int32_t rest_age2;
    int32_t room_da;
    bool new_start;
    bool was_full;
    int32_t yield_count;
    bool stop_held;
    bool sched_on;
    bool sched_seen;
    bool sched_skip;
    bool sched_armed;
    bool auto_req;
    bool lock;
    int32_t owner;
    bool owner_stop;
    bool owner_bar;
    bool sched_miss;
    bool guard;
    bool fault_keep;
    int32_t fault;
    int32_t fault_clear;
    int32_t fault_count;
    bool need_reset;
    bool hot;
    int32_t hot_lim_da;
    int32_t hot_cap_da;
    int32_t sun_hold;
    int32_t grid_use;
    int32_t session_min;
    bool behind;
    bool prio;
    bool prio_held;
    bool sched_out;
} conn_t;
typedef struct {
    conn_t c[CONN_COUNT];
    int32_t last_load_da;
    int32_t bad_count;
    bool both;
    int32_t join_wait;
    int32_t card_held;
    int32_t pend_card;
    int32_t pend_age;
    bool reset_held;
    int32_t clock_min;
} state_t;
typedef struct {
    int32_t now;
    bool unlock[CONN_COUNT];
    bool start[CONN_COUNT];
    bool take[CONN_COUNT];
} card_t;
typedef struct {
    bool press;
    bool auto_start;
    bool release;
} start_t;
typedef struct {
    bool take[CONN_COUNT];
    bool on[CONN_COUNT];
} prio_t;
typedef struct {
    int32_t limit_da;
    int32_t room_da;
    bool unknown;
    bool is_short;
} home_t;
typedef struct {
    int32_t spare_da;
    int32_t need_two_da;
    bool active[CONN_COUNT];
    bool in_window[CONN_COUNT];
} sun_t;
#define INITIAL_CONN { \
    .start_held = true, \
    .prio_held = true, \
    .drop_age = DROP_GRACE_STEPS + 1, \
    .car = CAR_NONE, \
    .rest_age1 = REST_WINDOW_STEPS + 1, \
    .rest_age2 = REST_WINDOW_STEPS + 1, \
    .hot_cap_da = HOT_CAP_NONE_DA \
}
#define INITIAL_STATE { \
    .c = { INITIAL_CONN, INITIAL_CONN }, \
    .bad_count = BAD_LIMIT_STEPS + 1, \
    .reset_held = true \
}
static const state_t INITIAL = INITIAL_STATE;
static state_t s = INITIAL_STATE;
static int32_t count_up(int32_t count, int32_t limit)
{
    return count > limit ? count : count + 1;
}
static int32_t count_down(int32_t count)
{
    return count > 0 ? count - 1 : 0;
}
static int32_t min_i32(int32_t a, int32_t b)
{
    return a < b ? a : b;
}
static int32_t max_i32(int32_t a, int32_t b)
{
    return a > b ? a : b;
}
static bool can_charge(int32_t car)
{
    return car == CAR_NOT_READY || car == CAR_REQUEST;
}
static bool home_wait(const conn_t *c)
{
    return c->hold_count > 0 || (c->long_rest && c->rest_age1 < LONG_REST_STEPS);
}
static bool rest_wait(const conn_t *c)
{
    return home_wait(c) || c->sun_hold > 0;
}
static sched_t get_sched(const conn_in_t *me, int32_t clock_min)
{
    const int32_t start = me->sched_start_min;
    const int32_t end = me->sched_end_min;
    const bool after = clock_min >= start;
    const bool before = clock_min < end;
    sched_t t;
    t.in_time = start <= end ? after && before : after || before;
    t.in_window = me->sched_on && t.in_time;
    t.outside = me->sched_on && !t.in_window;
    t.upcoming = t.outside && start != end;
    return t;
}
static void update_fault(const conn_t *p, const conn_in_t *me, bool reset_press, conn_t *c)
{
    const bool cause = me->leak || me->temp_dc > FAULT_TEMP_DC;
    const bool fresh = cause && p->fault == NO_FAULT;
    const bool reset_ok = reset_press && p->need_reset && !cause;
    if (me->car == CAR_NONE || reset_ok) {
        c->fault_count = 0;
    } else if (fresh) {
        c->fault_count = min_i32(p->fault_count + 1, FAULT_LIMIT);
    }
    c->need_reset = (fresh && c->fault_count == FAULT_LIMIT) || (p->need_reset && !reset_ok);
    if (cause) {
        c->fault_clear = FAULT_CLEAR_STEPS;
    } else {
        c->fault_clear = reset_ok ? 0 : count_down(p->fault_clear);
    }
    if (c->fault_clear == 0 && !c->need_reset) {
        c->fault = NO_FAULT;
    } else {
        c->fault = me->leak || p->fault == FAULT_LEAK ? FAULT_LEAK : FAULT_HEAT;
    }
}
static home_t update_home(const ctrl_in_t *in)
{
    home_t home;
    const bool bad = in->home_load_da < 0 || in->home_load_da > HOME_LOAD_MAX_DA;
    if (!bad) {
        s.last_load_da = in->home_load_da;
    }
    s.bad_count = bad ? count_up(s.bad_count, BAD_LIMIT_STEPS) : 0;
    home.limit_da = in->home_limit_da < HOME_LIMIT_MIN_DA ? HOME_LIMIT_ALT_DA : in->home_limit_da;
    home.room_da = home.limit_da - s.last_load_da;
    home.unknown = s.bad_count > BAD_LIMIT_STEPS;
    home.is_short = home.unknown || home.room_da < MIN_OFFER_DA;
    return home;
}
static bool is_registered(int32_t card_id)
{
    return card_id >= 1 && card_id <= CARD_MAX;
}
static bool stop_acts(const conn_t *p, const conn_in_t *me)
{
    return me->stop && !p->guard;
}
static card_t update_card(const state_t *prev, const conn_in_t in[CONN_COUNT], int32_t card_id, int32_t clock_min)
{
    card_t card;
    const bool tap = is_registered(card_id) && card_id != prev->card_held;
    for (int i = 0; i < CONN_COUNT; i++) {
        card.unlock[i] = tap && prev->c[i].guard && card_id == prev->c[i].owner;
    }
    const bool arm = tap && !card.unlock[A] && !card.unlock[B];
    if (arm) {
        card.now = card_id;
    } else if (prev->pend_age >= CARD_STEPS || (tap && card_id == prev->pend_card)) {
        card.now = 0;
    } else {
        card.now = prev->pend_card;
    }
    for (int i = 0; i < CONN_COUNT; i++) {
        const conn_in_t *me = &in[i];
        const conn_t *p = &prev->c[i];
        const bool car_ok = can_charge(me->car) || (me->car == CAR_FULL && get_sched(me, clock_min).outside);
        card.start[i] = card.now != 0 && me->start && !p->start_held && !stop_acts(p, me)
                     && (p->owner == 0 || p->owner == card.now) && !p->session && !p->guard && car_ok;
    }
    for (int i = 0; i < CONN_COUNT; i++) {
        const int other = 1 - i;
        const conn_in_t *me = &in[i];
        const conn_t *p = &prev->c[i];
        const int32_t other_owner = prev->c[other].owner;
        const bool got_ready = me->car == CAR_REQUEST && p->car != CAR_REQUEST;
        const bool only_mine = arm && (in[other].car == CAR_NONE || (other_owner != 0 && card_id != other_owner));
        card.take[i] = get_sched(me, clock_min).in_window && p->owner == 0 && card.now != 0 && can_charge(me->car)
                    && !p->session && !p->guard && !p->sched_skip && !p->sched_miss
                    && !stop_acts(p, me) && s.c[i].fault == NO_FAULT && !card.start[other]
                    && (!p->sched_seen || got_ready || only_mine);
    }
    const bool used = card.start[A] || card.start[B] || card.take[A] || card.take[B];
    s.card_held = card_id;
    s.pend_card = used ? 0 : card.now;
    s.pend_age = s.pend_card == 0 || arm ? 0 : count_up(prev->pend_age, CARD_STEPS - 1);
    return card;
}
static start_t get_start(const state_t *prev, const conn_in_t *me, const card_t *card, int32_t clock_min, int i)
{
    const conn_t *p = &prev->c[i];
    const sched_t sched = get_sched(me, clock_min);
    const bool unlock = card->unlock[i];
    const bool stop = stop_acts(p, me);
    const bool plugged = can_charge(me->car);
    start_t st;
    st.press = me->start && !p->start_held && !stop && !unlock
            && (card->start[i] || p->session || p->guard || p->fault_keep
                || (p->sched_miss && p->owner != 0));
    st.auto_start = card->take[i]
                 || (sched.in_window && p->owner != 0 && !p->sched_seen && !p->sched_skip && !p->session
                     && plugged && !stop && !unlock && !s.c[i].need_reset && !p->owner_bar && !p->sched_miss);
    st.release = p->sched_armed && !p->owner_stop && !me->sched_on && plugged && !stop && !unlock;
    return st;
}
static prio_t get_prio(const state_t *prev, const conn_in_t in[CONN_COUNT], const card_t *card,
                       const start_t start[CONN_COUNT])
{
    prio_t prio;
    bool ask[CONN_COUNT];
    for (int i = 0; i < CONN_COUNT; i++) {
        const conn_in_t *me = &in[i];
        const conn_t *p = &prev->c[i];
        const bool asleep = (p->sched_out || p->sched_skip) && p->owner != 0 && !p->owner_stop;
        ask[i] = me->prio_btn && !p->prio_held && can_charge(me->car) && !stop_acts(p, me) && !card->unlock[i]
              && (p->session || start[i].press || start[i].auto_start || asleep);
    }
    prio.take[A] = ask[A];
    prio.take[B] = ask[B] && !ask[A];
    prio.on[A] = prio.take[A] || (prev->c[A].prio && !prio.take[B]);
    prio.on[B] = prio.take[B] || (prev->c[B].prio && !prio.take[A]);
    return prio;
}
static void update_session(const state_t *prev, const conn_in_t in[CONN_COUNT], const home_t *home,
                           const card_t *card, const start_t *st, const prio_t *prio, int32_t clock_min, int i)
{
    const int other = 1 - i;
    const conn_in_t *me = &in[i];
    const conn_t *p = &prev->c[i];
    conn_t *c = &s.c[i];
    const bool plugged = can_charge(me->car);
    const sched_t sched = get_sched(me, clock_min);
    const bool unlock = card->unlock[i];
    const bool stop = stop_acts(p, me);
    const bool in_fault = c->fault != NO_FAULT;
    const bool start_press = st->press;
    const bool auto_start = st->auto_start;
    const bool start = start_press || auto_start || st->release || prio->take[i];
    const bool prio_on = prio->on[i];
    const bool over = p->relay && me->meas_da > p->offer_da + OVER_MARGIN_DA;
    c->over_count = over ? count_up(p->over_count, OVER_LIMIT_STEPS) : 0;
    const bool home_over = over && prev->c[other].relay && p->drop_age >= DROP_GRACE_STEPS
                        && s.last_load_da + me->meas_da + in[other].meas_da > home->limit_da;
    const bool over_trip = c->over_count > OVER_LIMIT_STEPS || home_over;
    c->auto_req = sched.in_window
               && (auto_start || (p->session && (p->auto_req || (p->prio && !p->sched_seen))));
    const bool waiting = p->session && p->car == CAR_NOT_READY && !p->paused && !start_press && !c->auto_req
                      && !in_fault;
    c->wait_count = waiting ? count_up(p->wait_count, WAIT_LIMIT_STEPS) : 0;
    const bool wait_over = c->wait_count > WAIT_LIMIT_STEPS;
    const int32_t session_min = min_i32(p->session_min + (clock_min - prev->clock_min + DAY_MIN) % DAY_MIN, DAY_MIN);
    const bool sun_expired = p->session && !p->guard && p->sun_hold > 0 && me->solar_on && !sched.in_window
                          && !prio_on && !start_press && session_min >= DAY_MIN;
    const bool car_paused = p->relay && me->car == CAR_NOT_READY && !start_press;
    const bool rest_cancel = p->paused && start_press && !in_fault;
    const bool sched_off = p->sched_on && !me->sched_on && !start && !prio_on;
    c->new_start = start && !p->session;
    c->session = (p->session || start)
              && plugged && !stop && !unlock && !over_trip && !wait_over && !car_paused && !rest_cancel
              && (!sched.outside || prio_on) && !sched_off && !sun_expired;
    c->session_min = c->session && p->session && !start_press ? session_min : 0;
    c->prio = c->session && prio_on;
    if (sun_expired) {
        c->fault_keep = false;
    }
    if (me->car == CAR_NONE || sun_expired || (stop && p->session && !me->sched_on)) {
        c->owner = 0;
    } else if (card->start[i] || card->take[i]) {
        c->owner = card->now;
    }
    c->owner_stop = !c->session && me->car != CAR_NONE && !card->start[i]
                 && ((unlock && p->session) || p->owner_stop);
    const bool idle = !c->session && me->car != CAR_NONE;
    c->owner_bar = idle && sched.in_time && ((unlock && p->session) || p->owner_bar);
    c->sched_miss = idle && ((sched.in_window && c->need_reset && !p->sched_seen && !p->sched_skip && !p->owner_bar)
                             || (sched.in_time && p->sched_miss));
    const bool skip_press = stop && !p->prio && (p->owner != 0 || card->now != 0)
                         && ((sched.upcoming && !p->stop_held) || (sched.in_window && !p->sched_seen));
    const bool skip_end = p->sched_seen && !sched.in_window;
    c->sched_skip = me->car != CAR_NONE
                 && (skip_press || (p->sched_skip && me->sched_on && !skip_end));
    c->sched_seen = sched.in_window && me->car != CAR_NONE;
    c->sched_armed = sched.upcoming && !c->sched_skip && c->owner != 0 && !c->session;
    c->sched_out = sched.outside;
    if (!c->session) {
        c->hold_count = 0;
    } else {
        c->hold_count = home->is_short ? HOLD_STEPS : count_down(p->hold_count);
    }
    const bool rest_start = p->relay && home->is_short && me->car == CAR_REQUEST && !unlock && !over_trip;
    const bool lack_rest = rest_start && !home->unknown;
    const bool new_beside = c->new_start && plugged
                         && prev->c[other].relay && in[other].car == CAR_REQUEST;
    if (me->car == CAR_NONE) {
        c->rest_age1 = REST_WINDOW_STEPS + 1;
        c->rest_age2 = REST_WINDOW_STEPS + 1;
        c->long_rest = false;
    } else {
        c->rest_age1 = count_up(p->rest_age1, REST_WINDOW_STEPS);
        c->rest_age2 = count_up(p->rest_age2, REST_WINDOW_STEPS);
        if (lack_rest) {
            c->long_rest = c->rest_age2 <= REST_WINDOW_STEPS;
            c->rest_age2 = c->rest_age1;
            c->rest_age1 = 0;
        } else if (new_beside) {
            c->long_rest = false;
        }
    }
    c->was_full = me->car == CAR_FULL || (p->was_full && me->car != CAR_NONE);
    if (!c->session || p->relay) {
        c->yield_count = 0;
    } else if (new_beside && c->was_full) {
        c->yield_count = REFILL_STEPS - JOIN_STEPS;
    } else {
        c->yield_count = count_down(p->yield_count);
    }
    const bool trip_rest = p->relay && in_fault && me->car == CAR_REQUEST && !unlock && !over_trip;
    c->paused = c->session && (rest_start || trip_rest || p->paused);
    c->start_held = me->start;
    c->prio_held = me->prio_btn;
    c->stop_held = me->stop;
    c->sched_on = me->sched_on;
    c->car = me->car;
}
static sun_t get_sun(const ctrl_in_t *in, const conn_in_t conn[CONN_COUNT], const prio_t *prio, const home_t *home)
{
    sun_t sun;
    sun.spare_da = in->solar_spare_da;
    sun.need_two_da = min_i32(2 * MIN_OFFER_DA, home->room_da);
    for (int i = 0; i < CONN_COUNT; i++) {
        sun.in_window[i] = get_sched(&conn[i], in->clock_min).in_window;
        sun.active[i] = conn[i].solar_on && !sun.in_window[i] && !prio->on[i];
    }
    return sun;
}
static bool sun_wants(const sun_t *sun, const home_t *home, int i)
{
    const conn_t *c = &s.c[i];
    return sun->active[i] && c->session && c->car == CAR_REQUEST && !home->is_short && !home_wait(c)
        && c->fault == NO_FAULT;
}
static bool sun_lacks(const conn_t *p, const sun_t *sun, bool pair, int i)
{
    return sun->active[i] && sun->spare_da < (pair ? sun->need_two_da : MIN_OFFER_DA)
        && (!p->relay || p->grid_use >= GRID_USE_STEPS);
}
static void update_sun(const state_t *prev, const sun_t *sun, const home_t *home)
{
    const bool pair_b = sun_wants(sun, home, A) && (prev->c[A].relay || !prev->c[B].relay);
    const bool lack_b = sun_lacks(&prev->c[B], sun, pair_b, B);
    const bool pair_a = sun_wants(sun, home, B) && prev->c[B].relay && !lack_b;
    const bool lack[CONN_COUNT] = { sun_lacks(&prev->c[A], sun, pair_a, A), lack_b };
    for (int i = 0; i < CONN_COUNT; i++) {
        const conn_t *p = &prev->c[i];
        conn_t *c = &s.c[i];
        if (!c->session || !sun->active[i]) {
            c->sun_hold = 0;
        } else {
            c->sun_hold = lack[i] ? SUN_HOLD_STEPS : count_down(p->sun_hold);
        }
        if (c->session && p->relay && lack[i] && c->car == CAR_REQUEST) {
            c->paused = true;
        }
    }
}
static void update_grid_use(const conn_t *p, const sun_t *sun, bool sun_split, int i)
{
    conn_t *c = &s.c[i];
    const bool buying = c->relay && sun->active[i]
                     && sun->spare_da < (sun_split ? sun->need_two_da : MIN_OFFER_DA);
    if (!c->session) {
        c->grid_use = 0;
    } else {
        c->grid_use = buying ? min_i32(p->grid_use + 1, GRID_USE_STEPS) : p->grid_use;
    }
}
static int32_t sun_limit(const sun_t *sun, bool sun_split, int i)
{
    if (!sun->active[i]) {
        return SUN_LIMIT_NONE_DA;
    }
    return max_i32(MIN_OFFER_DA, sun_split ? sun->spare_da / 2 : sun->spare_da);
}
static bool is_ready(const conn_t *c, const home_t *home)
{
    return c->session && c->car == CAR_REQUEST && !home->is_short && !rest_wait(c)
        && c->fault == NO_FAULT;
}
static bool has_turn(const conn_t *p, const sun_t *sun, const home_t *home, int i)
{
    const conn_t *c = &s.c[i];
    const bool sun_ok = !sun->active[i] || (p->sun_hold <= 1 && !sun_lacks(p, sun, false, i));
    return c->session && c->car == CAR_REQUEST && !home->is_short && c->fault == NO_FAULT
        && c->yield_count == 0 && !home_wait(c) && sun_ok;
}
static bool get_behind(const state_t *prev, const conn_in_t in[CONN_COUNT], const sun_t *sun, const home_t *home,
                       const prio_t *prio, int i)
{
    const int other = 1 - i;
    const conn_t *p = &prev->c[i];
    if (!s.c[i].session || !has_turn(&prev->c[other], sun, home, other)) {
        return false;
    }
    if (prio->on[other]) {
        const int32_t other_top = min_i32(in[other].cable_da, s.c[other].hot_lim_da);
        return home->room_da < PRIO_PAIR_DA && home->room_da - other_top < MIN_OFFER_DA;
    }
    return sun->active[other] && !sun->active[i] && !sun->in_window[i] && !prio->on[i]
        && home->room_da < 2 * MIN_OFFER_DA
        && (sun->spare_da >= MIN_OFFER_DA || (p->behind && prev->c[other].relay));
}
static void update_behind(const conn_t *p, bool behind, conn_t *c)
{
    c->behind = behind;
    if (behind) {
        c->hold_count = HOLD_STEPS;
        if (p->relay && c->car == CAR_REQUEST && c->fault == NO_FAULT) {
            c->paused = true;
        }
    }
}
static int32_t next_join_wait(const state_t *prev, bool both)
{
    const conn_t *a = &prev->c[A];
    const conn_t *b = &prev->c[B];
    if (!both || (a->relay && b->relay)) {
        return 0;
    }
    if (prev->both) {
        const bool new_prio = (s.c[A].prio && !a->prio) || (s.c[B].prio && !b->prio);
        return new_prio && prev->join_wait <= JOIN_STEPS ? JOIN_STEPS : count_down(prev->join_wait);
    }
    if (s.c[A].new_start && s.c[B].new_start) {
        return JOIN_START_STEPS;
    }
    return (a->paused || rest_wait(a)) && (b->paused || rest_wait(b)) ? JOIN_REST_STEPS : JOIN_STEPS;
}
static void update_hot(const conn_t *p, const conn_in_t *me, conn_t *c)
{
    c->hot = me->temp_dc > HOT_ON_DC || (me->temp_dc >= HOT_OFF_DC && p->hot);
    if (!c->hot) {
        c->hot_lim_da = p->relay ? min_i32(p->hot_cap_da + RAMP_DA, HOT_CAP_NONE_DA) : HOT_CAP_NONE_DA;
    } else if (p->hot) {
        c->hot_lim_da = p->hot_cap_da;
    } else {
        c->hot_lim_da = p->relay ? max_i32(p->offer_da / 2, MIN_OFFER_DA) : HOT_CAP_NONE_DA;
    }
}
static void update_hot_cap(const conn_in_t *me, conn_t *c)
{
    if (me->car == CAR_NONE || (!c->hot && !c->relay)) {
        c->hot_cap_da = HOT_CAP_NONE_DA;
    } else if (c->hot && c->relay && c->hot_lim_da == HOT_CAP_NONE_DA) {
        c->hot_cap_da = max_i32(min_i32(me->cable_da, c->room_da) / 2, MIN_OFFER_DA);
    } else {
        c->hot_cap_da = c->hot_lim_da;
    }
}
static void split_room(const conn_in_t in[CONN_COUNT], const int32_t sun_da[CONN_COUNT], int32_t room_da,
                       int32_t share_da[CONN_COUNT])
{
    if (!s.c[A].prio && !s.c[B].prio) {
        share_da[A] = min_i32(min_i32(room_da / 2, min_i32(in[A].cable_da, in[B].cable_da)),
                              min_i32(sun_da[A], sun_da[B]));
        share_da[B] = share_da[A];
        return;
    }
    const int lead = s.c[A].prio ? A : B;
    const int other = 1 - lead;
    int32_t top[CONN_COUNT];
    for (int i = 0; i < CONN_COUNT; i++) {
        top[i] = min_i32(min_i32(in[i].cable_da, s.c[i].hot_lim_da), sun_da[i]);
    }
    share_da[lead] = min_i32(top[lead], room_da - min_i32(room_da / 3, top[other]));
    share_da[other] = min_i32(top[other], room_da - share_da[lead]);
}
static int32_t climb(const conn_t *p, int32_t share_da)
{
    return p->relay ? min_i32(share_da, p->room_da + RAMP_DA) : share_da;
}
static void update_output(const state_t *prev, const conn_in_t *me, bool relay, bool split,
                          const int32_t share_da[CONN_COUNT], int i)
{
    const int other = 1 - i;
    const conn_t *p = &prev->c[i];
    const conn_t *q = &prev->c[other];
    conn_t *c = &s.c[i];
    c->relay = relay;
    if (!relay) {
        c->room_da = 0;
        c->offer_da = 0;
        c->drop_age = DROP_GRACE_STEPS + 1;
        update_hot_cap(me, c);
        return;
    }
    c->paused = false;
    c->was_full = false;
    int32_t room = climb(p, share_da[i]);
    if (split && s.c[other].prio) {
        const int32_t lead_room = climb(q, share_da[other]);
        if (lead_room < share_da[other]) {
            room = min_i32(room, max_i32(lead_room / 2, MIN_OFFER_DA));
        }
    } else if (!(split && c->prio) && s.both && q->relay) {
        room = min_i32(room, q->room_da + RAMP_DA);
    }
    if (!split && room < MIN_OFFER_DA) {
        room = MIN_OFFER_DA;
    }
    c->room_da = room;
    update_hot_cap(me, c);
    c->offer_da = min_i32(min_i32(me->cable_da, room), c->hot_cap_da);
    if (!p->relay) {
        c->drop_age = DROP_GRACE_STEPS + 1;
    } else {
        c->drop_age = c->offer_da < p->offer_da ? 0 : count_up(p->drop_age, DROP_GRACE_STEPS);
    }
}
static void update_lock(const state_t *prev, const conn_in_t *me, const card_t *card, int i)
{
    const conn_t *p = &prev->c[i];
    conn_t *c = &s.c[i];
    const bool plugged = c->car != CAR_NONE;
    const bool unlock = card->unlock[i];
    const bool stop_cancel = stop_acts(p, me) && p->session && !me->sched_on;
    c->lock = plugged && (c->relay || (p->lock && !unlock && c->fault == NO_FAULT));
    c->guard = c->lock || (c->session && p->guard);
    c->fault_keep = plugged && !c->lock && !unlock && !stop_cancel && (p->lock || c->fault_keep);
}
static int32_t lamp(const conn_t *c)
{
    if (c->car == CAR_FULL) {
        return LAMP_DONE;
    }
    if (!can_charge(c->car)) {
        return LAMP_DARK;
    }
    if (c->relay) {
        return LAMP_CHARGING;
    }
    return c->session || c->lock || c->sched_armed ? LAMP_WAITING : LAMP_PLUGGED;
}
static int32_t card_msg(int32_t card_id)
{
    if (card_id == 0) {
        return MSG_SILENT;
    }
    return is_registered(card_id) ? MSG_ACCEPTED : MSG_REJECTED;
}
void ctrl_init(void)
{
    s = INITIAL;
}
void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    const state_t prev = s;
    const conn_in_t conn[CONN_COUNT] = {
        { in->car_a, in->start_btn_a != 0, in->stop_btn_a != 0, in->cable_a_da, in->meas_a_da,
          in->sched_on_a != 0, in->sched_start_a_min, in->sched_end_a_min,
          in->leak_a != 0, in->temp_a_dc, in->solar_on_a != 0, in->prio_btn_a != 0 },
        { in->car_b, in->start_btn_b != 0, in->stop_btn_b != 0, in->cable_b_da, in->meas_b_da,
          in->sched_on_b != 0, in->sched_start_b_min, in->sched_end_b_min,
          in->leak_b != 0, in->temp_b_dc, in->solar_on_b != 0, in->prio_btn_b != 0 },
    };
    const bool reset_press = in->reset_btn != 0 && !prev.reset_held;
    s.reset_held = in->reset_btn != 0;
    s.clock_min = in->clock_min;
    update_fault(&prev.c[A], &conn[A], reset_press, &s.c[A]);
    update_fault(&prev.c[B], &conn[B], reset_press, &s.c[B]);
    const home_t home = update_home(in);
    const card_t card = update_card(&prev, conn, in->card_id, in->clock_min);
    const start_t start[CONN_COUNT] = {
        get_start(&prev, &conn[A], &card, in->clock_min, A),
        get_start(&prev, &conn[B], &card, in->clock_min, B),
    };
    const prio_t prio = get_prio(&prev, conn, &card, start);
    const sun_t sun = get_sun(in, conn, &prio, &home);
    for (int i = 0; i < CONN_COUNT; i++) {
        update_session(&prev, conn, &home, &card, &start[i], &prio, in->clock_min, i);
        update_hot(&prev.c[i], &conn[i], &s.c[i]);
    }
    const bool behind_a = get_behind(&prev, conn, &sun, &home, &prio, A);
    const bool behind_b = get_behind(&prev, conn, &sun, &home, &prio, B);
    update_behind(&prev.c[A], behind_a, &s.c[A]);
    update_behind(&prev.c[B], behind_b, &s.c[B]);
    update_sun(&prev, &sun, &home);
    const bool can_a = is_ready(&s.c[A], &home);
    const bool can_b = is_ready(&s.c[B], &home);
    const bool ready_a = can_a && !(can_b && s.c[A].yield_count > 0);
    const bool ready_b = can_b && !(can_a && s.c[B].yield_count > 0);
    s.both = ready_a && ready_b;
    s.join_wait = next_join_wait(&prev, s.both);
    const bool any_order = !s.both || s.join_wait == 0;
    const bool relay_a = ready_a && (any_order || prev.c[A].relay || !prev.c[B].relay);
    const bool relay_b = ready_b && (any_order || prev.c[B].relay);
    const bool split = s.both && s.join_wait <= JOIN_STEPS;
    const bool sun_split = split && sun.active[A] && sun.active[B];
    const int32_t sun_da[CONN_COUNT] = { sun_limit(&sun, sun_split, A), sun_limit(&sun, sun_split, B) };
    int32_t share_da[CONN_COUNT] = { min_i32(home.room_da, sun_da[A]), min_i32(home.room_da, sun_da[B]) };
    if (split) {
        split_room(conn, sun_da, home.room_da, share_da);
    }
    update_output(&prev, &conn[A], relay_a, split, share_da, A);
    update_output(&prev, &conn[B], relay_b, split, share_da, B);
    update_grid_use(&prev.c[A], &sun, sun_split, A);
    update_grid_use(&prev.c[B], &sun, sun_split, B);
    update_lock(&prev, &conn[A], &card, A);
    update_lock(&prev, &conn[B], &card, B);
    out->relay_a = s.c[A].relay ? 1 : 0;
    out->offer_a_da = s.c[A].offer_da;
    out->lamp_a = lamp(&s.c[A]);
    out->relay_b = s.c[B].relay ? 1 : 0;
    out->offer_b_da = s.c[B].offer_da;
    out->lamp_b = lamp(&s.c[B]);
    out->card_msg = card_msg(in->card_id);
    out->lock_a = s.c[A].lock ? 1 : 0;
    out->user_a = s.c[A].owner;
    out->lock_b = s.c[B].lock ? 1 : 0;
    out->user_b = s.c[B].owner;
    out->fault_a = s.c[A].fault;
    out->need_reset_a = s.c[A].need_reset ? 1 : 0;
    out->fault_b = s.c[B].fault;
    out->need_reset_b = s.c[B].need_reset ? 1 : 0;
    out->prio_a = s.c[A].prio ? 1 : 0;
    out->prio_b = s.c[B].prio ? 1 : 0;
}

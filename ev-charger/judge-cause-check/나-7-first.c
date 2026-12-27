#include "controller.h"
#include <stdbool.h>
#define OFFER_MAX_DA 320
#define OFFER_MIN_DA 60
#define RISE_STEP_DA 1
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
#define SPLIT_MIN_DA 120
#define JOIN_TICKS 10
#define START_ORDER_TICKS 290
#define RESUME_ORDER_TICKS 90
#define REFILL_ORDER_TICKS 5990
#define DAY_MIN 1440
#define GRACE_JOIN_TICKS 10
#define GRACE_HOME_TICKS 50
#define CARD_NONE 0
#define CARD_MIN 1
#define CARD_MAX 50
#define CARD_LIMIT_TICKS 6000
#define MSG_HOLD_TICKS 20
#define TEMP_FAULT_DC 900
#define TEMP_HOT_DC 800
#define TEMP_COOL_DC 750
#define FAULT_CLEAR_TICKS 600
#define FAULT_RESET_COUNT 3
#define SOLAR_VALID_MAX_DA 500
#define SOLAR_READY_TICKS 600
#define SOLAR_BOOST_TICKS 6000
enum { CAR_NONE = 0, CAR_NOT_READY = 1, CAR_REQUEST = 2, CAR_FULL = 3 };
enum { CONN_A, CONN_B, CONN_COUNT };
typedef enum {
    ST_EMPTY,
    ST_PLUGGED,
    ST_SCHEDULED,
    ST_CHARGING,
    ST_DONE,
    ST_WAITING,
    ST_RESTING,
    ST_ORDERED,
    ST_JOINING
} state_t;
typedef enum {
    ORDER_START,
    ORDER_RESUME,
    ORDER_REFILL
} order_t;
enum { MSG_NONE = 0, MSG_ACCEPTED = 1, MSG_REJECTED = 2 };
enum { FAULT_NONE = 0, FAULT_LEAK = 1, FAULT_HEAT = 2 };
typedef enum {
    SCHED_OFF,
    SCHED_INSIDE,
    SCHED_OUTSIDE,
    SCHED_INVALID
} sched_t;
typedef struct {
    int32_t car;
    bool start;
    bool stop;
    bool start_new;
    bool stop_new;
    bool released;
    int32_t cable_da;
    int32_t meas_da;
    bool leak;
    int32_t temp_dc;
    sched_t sched;
    bool solar;
} conn_in_t;
typedef struct {
    state_t state;
    bool prev_start;
    bool prev_stop;
    int32_t user;
    bool confirmed;
    int32_t user_ticks;
    bool locked;
    bool rejected;
    bool sched_done;
    bool sched_skip;
    bool requested;
    int32_t wait_ticks;
    int32_t turn_ticks;
    order_t order;
    bool was_full;
    int32_t refill_ticks;
    int32_t over_ticks;
    int32_t grace_ticks;
    int32_t fault;
    int32_t fault_count;
    bool need_reset;
    int32_t clear_ticks;
    bool stop_ignored;
    bool start_missed;
    sched_t last_sched;
    bool hot;
    bool hot_new;
    int32_t heat_cap_da;
    int32_t boost_ticks;
    int32_t last_offer_da;
    int32_t good_ticks;
    int32_t rest_ticks;
    bool long_rest;
    int32_t rest_age[LONG_REST_COUNT];
} conn_t;
static conn_t conns[CONN_COUNT];
static int32_t home_cap_da;
static int32_t last_shared_da;
static int32_t last_sharers;
static bool same_request;
static int32_t waiting_card;
static int32_t waiting_ticks;
static int32_t prev_card;
static bool prev_card_known;
static int32_t shown_msg;
static int32_t msg_ticks;
static bool prev_reset;
static int32_t load_da;
static int32_t load_age;
static int32_t sun_da;
static int32_t sun_one_ticks;
static int32_t sun_two_ticks;
static int32_t tick_up(int32_t ticks, int32_t limit)
{
    return (ticks <= limit) ? ticks + 1 : ticks;
}
static int32_t min_da(int32_t a, int32_t b)
{
    return (a < b) ? a : b;
}
static void clear_rest_history(conn_t *c)
{
    for (int i = 0; i < LONG_REST_COUNT; i++) {
        c->rest_age[i] = REST_WINDOW_TICKS + 1;
    }
}
void ctrl_init(void)
{
    for (int i = 0; i < CONN_COUNT; i++) {
        conns[i] = (conn_t){ .state = ST_EMPTY };
        conns[i].prev_start = true;
        conns[i].prev_stop = true;
        clear_rest_history(&conns[i]);
    }
    home_cap_da = 0;
    last_shared_da = 0;
    last_sharers = 0;
    same_request = false;
    waiting_card = CARD_NONE;
    waiting_ticks = 0;
    prev_card = CARD_NONE;
    prev_card_known = false;
    shown_msg = MSG_NONE;
    msg_ticks = 0;
    prev_reset = true;
    load_da = 0;
    load_age = LOAD_HOLD_TICKS + 1;
    sun_da = 0;
    sun_one_ticks = 0;
    sun_two_ticks = 0;
}
static void update_load(int32_t home_load_da)
{
    if (home_load_da >= LOAD_MIN_DA && home_load_da <= LOAD_MAX_DA) {
        load_da = home_load_da;
        load_age = 0;
    } else {
        load_age = tick_up(load_age, LOAD_HOLD_TICKS);
    }
}
static bool load_known(void)
{
    return load_age <= LOAD_HOLD_TICKS;
}
static int32_t spare_da(int32_t home_limit_da)
{
    if (!load_known()) {
        return 0;
    }
    const bool limit_ok = home_limit_da >= LIMIT_MIN_DA && home_limit_da <= LIMIT_MAX_DA;
    return (limit_ok ? home_limit_da : LIMIT_DEFAULT_DA) - load_da;
}
static int32_t sun_need_two(int32_t spare)
{
    const int32_t need = min_da(spare, 2 * OFFER_MIN_DA);
    return (need < OFFER_MIN_DA) ? OFFER_MIN_DA : need;
}
static void update_sun(int32_t solar_spare_da, int32_t spare)
{
    const bool valid = solar_spare_da >= 0 && solar_spare_da <= SOLAR_VALID_MAX_DA;
    sun_da = valid ? solar_spare_da : 0;
    sun_one_ticks = (sun_da >= OFFER_MIN_DA) ? tick_up(sun_one_ticks, SOLAR_READY_TICKS) : 0;
    sun_two_ticks = (sun_da >= sun_need_two(spare)) ? tick_up(sun_two_ticks, SOLAR_READY_TICKS) : 0;
}
static bool is_minute(int32_t min)
{
    return min >= 0 && min < DAY_MIN;
}
static sched_t sched_of(int32_t on, int32_t now, int32_t start, int32_t end)
{
    if (on == 0) {
        return SCHED_OFF;
    }
    if (!is_minute(now) || !is_minute(start) || !is_minute(end)) {
        return SCHED_INVALID;
    }
    const bool inside = (start <= end) ? (now >= start && now < end)
                                       : (now >= start || now < end);
    return inside ? SCHED_INSIDE : SCHED_OUTSIDE;
}
static void end_request(conn_t *c, sched_t sched)
{
    c->state = ST_PLUGGED;
    if (sched == SCHED_INSIDE) {
        c->sched_done = true;
    }
}
static void begin_request(conn_t *c)
{
    c->confirmed = true;
    c->state = ST_WAITING;
    c->wait_ticks = 0;
    c->boost_ticks = 0;
    c->requested = true;
}
static void clear_user(conn_t *c)
{
    c->user = CARD_NONE;
    c->confirmed = false;
    c->user_ticks = 0;
}
static void update_sched(conn_t *c, conn_in_t *in)
{
    in->released = c->state == ST_SCHEDULED && in->sched == SCHED_OFF &&
                   !c->sched_done && !c->sched_skip;
    if (in->sched == SCHED_OFF || in->sched == SCHED_OUTSIDE) {
        c->sched_done = false;
    }
    if (in->sched == SCHED_INSIDE && c->sched_skip) {
        c->sched_done = true;
    }
    if (in->sched == SCHED_OFF || in->sched == SCHED_INSIDE) {
        c->sched_skip = false;
    }
}
static bool car_present(int32_t car)
{
    return car >= CAR_NOT_READY && car <= CAR_FULL;
}
static void update_hot(conn_t *c, int32_t temp_dc)
{
    const bool was_hot = c->hot;
    if (temp_dc > TEMP_HOT_DC) {
        c->hot = true;
    } else if (temp_dc < TEMP_COOL_DC) {
        c->hot = false;
    }
    c->hot_new = c->hot && !was_hot;
}
static void update_fault(conn_t *c, const conn_in_t *in, bool reset_new)
{
    if (in->leak || in->temp_dc > TEMP_FAULT_DC) {
        if (c->fault == FAULT_NONE && car_present(in->car)) {
            c->fault_count++;
            c->need_reset = c->fault_count >= FAULT_RESET_COUNT;
        }
        c->fault = in->leak ? FAULT_LEAK : FAULT_HEAT;
        c->clear_ticks = 0;
    } else if (c->fault != FAULT_NONE) {
        if (c->need_reset) {
            if (reset_new) {
                c->fault = FAULT_NONE;
                c->fault_count = 0;
                c->need_reset = false;
            }
        } else if (c->clear_ticks >= FAULT_CLEAR_TICKS) {
            c->fault = FAULT_NONE;
        } else {
            c->clear_ticks++;
        }
    }
    if (!car_present(in->car) && !c->need_reset) {
        c->fault_count = 0;
    }
}
static void update_missed(conn_t *c, sched_t sched)
{
    if (!c->need_reset || sched == SCHED_OFF || sched == SCHED_OUTSIDE) {
        c->start_missed = false;
    } else if (sched == SCHED_INSIDE && c->last_sched == SCHED_OUTSIDE) {
        c->start_missed = true;
        c->sched_done = true;
    }
    if (sched != SCHED_INVALID) {
        c->last_sched = sched;
    }
}
static void update_fault_buttons(conn_t *c, conn_in_t *in)
{
    if (!in->stop) {
        c->stop_ignored = false;
    } else if (c->fault != FAULT_NONE) {
        c->stop_ignored = true;
    }
    if (c->fault != FAULT_NONE) {
        in->start_new = false;
    }
}
static void owner_stop(conn_t *c, conn_in_t *in)
{
    c->state = ST_PLUGGED;
    c->locked = false;
    if (in->sched == SCHED_INSIDE || in->sched == SCHED_INVALID) {
        c->sched_done = true;
    }
    if (in->sched == SCHED_OFF) {
        clear_user(c);
    }
    in->start_new = false;
    in->released = false;
}
static bool is_active(state_t s)
{
    return s == ST_CHARGING || s == ST_WAITING || s == ST_RESTING ||
           s == ST_ORDERED || s == ST_JOINING;
}
static bool stop_blocked(const conn_t *c)
{
    return c->state == ST_CHARGING || (c->stop_ignored && is_active(c->state));
}
static bool needs_card(const conn_t *c, const conn_in_t *in)
{
    return c->user == CARD_NONE && car_present(in->car);
}
static void expire_cards(void)
{
    if (waiting_card != CARD_NONE && ++waiting_ticks > CARD_LIMIT_TICKS) {
        waiting_card = CARD_NONE;
    }
    for (int i = 0; i < CONN_COUNT; i++) {
        conn_t *c = &conns[i];
        if (c->user != CARD_NONE && !c->confirmed && ++c->user_ticks > CARD_LIMIT_TICKS) {
            clear_user(c);
        }
    }
}
static void tap_card(conn_in_t in[CONN_COUNT], int32_t card)
{
    for (int i = 0; i < CONN_COUNT; i++) {
        conn_t *c = &conns[i];
        const int other = CONN_COUNT - 1 - i;
        if (c->user != card) {
            continue;
        }
        if (c->locked || is_active(c->state)) {
            owner_stop(c, &in[i]);
            return;
        }
        if (c->confirmed) {
            return;
        }
        if (!needs_card(&conns[other], &in[other])) {
            c->user_ticks = 0;
            return;
        }
        clear_user(c);
    }
    if (conns[CONN_A].user != CARD_NONE && conns[CONN_B].user != CARD_NONE) {
        return;
    }
    waiting_card = card;
    waiting_ticks = 0;
}
static int card_target(const conn_in_t in[CONN_COUNT])
{
    const bool need_a = needs_card(&conns[CONN_A], &in[CONN_A]);
    const bool need_b = needs_card(&conns[CONN_B], &in[CONN_B]);
    if (!need_a || !need_b) {
        return need_a ? CONN_A : (need_b ? CONN_B : CONN_COUNT);
    }
    for (int i = 0; i < CONN_COUNT; i++) {
        if (in[i].start_new && !in[i].stop &&
            (in[i].car != CAR_FULL || in[i].sched != SCHED_OFF)) {
            return i;
        }
    }
    for (int i = 0; i < CONN_COUNT; i++) {
        if (in[i].sched == SCHED_INSIDE && !conns[i].sched_done) {
            return i;
        }
    }
    return CONN_COUNT;
}
static void update_cards(conn_in_t in[CONN_COUNT], int32_t card)
{
    const bool registered = card >= CARD_MIN && card <= CARD_MAX;
    const bool tapped = registered && prev_card_known && card != prev_card;
    bool stopped = false;
    prev_card = card;
    prev_card_known = true;
    expire_cards();
    for (int i = 0; registered && i < CONN_COUNT; i++) {
        if (stop_blocked(&conns[i]) && conns[i].user == card && in[i].stop) {
            owner_stop(&conns[i], &in[i]);
            stopped = true;
        }
    }
    if (tapped && !stopped) {
        tap_card(in, card);
    }
    if (waiting_card != CARD_NONE) {
        const int target = card_target(in);
        if (target != CONN_COUNT) {
            conns[target].user = waiting_card;
            conns[target].confirmed = false;
            conns[target].user_ticks = waiting_ticks;
            waiting_card = CARD_NONE;
        }
    }
}
static int32_t update_msg(int32_t card, bool rejected)
{
    if (card != CARD_NONE) {
        shown_msg = (card >= CARD_MIN && card <= CARD_MAX) ? MSG_ACCEPTED : MSG_REJECTED;
        msg_ticks = MSG_HOLD_TICKS;
        return shown_msg;
    }
    if (rejected) {
        shown_msg = MSG_REJECTED;
        msg_ticks = MSG_HOLD_TICKS;
    }
    if (msg_ticks == 0) {
        return MSG_NONE;
    }
    msg_ticks--;
    return shown_msg;
}
static void enter_rest(conn_t *c)
{
    const bool from_charging = c->state == ST_CHARGING && c->fault == FAULT_NONE;
    if (from_charging && load_known()) {
        for (int i = LONG_REST_COUNT - 1; i > 0; i--) {
            c->rest_age[i] = c->rest_age[i - 1];
        }
        c->rest_age[0] = 0;
    }
    c->long_rest = from_charging && c->rest_age[LONG_REST_COUNT - 1] <= REST_WINDOW_TICKS;
    c->good_ticks = 0;
    c->rest_ticks = 0;
    c->state = ST_RESTING;
}
static void enter_sun_rest(conn_t *c)
{
    c->long_rest = false;
    c->good_ticks = RESUME_TICKS + 1;
    c->rest_ticks = 0;
    c->state = ST_RESTING;
}
static bool update_overuse(conn_t *c, int32_t meas_da, bool home_over)
{
    const bool over = c->last_offer_da > 0 && meas_da > c->last_offer_da + OVER_MARGIN_DA;
    const bool in_grace = c->grace_ticks > 0;
    c->over_ticks = over ? c->over_ticks + 1 : 0;
    if (in_grace) {
        c->grace_ticks--;
    }
    return c->over_ticks > OVER_LIMIT_TICKS + 1 || (over && home_over && !in_grace);
}
static void update_conn(conn_t *c, const conn_in_t *in, bool overused)
{
    c->requested = false;
    c->rejected = false;
    if (in->car != CAR_NOT_READY && in->car != CAR_REQUEST) {
        if (in->car == CAR_FULL) {
            c->state = ST_DONE;
            c->was_full = true;
            if (in->sched == SCHED_INSIDE) {
                c->sched_done = true;
            }
            if (in->sched != SCHED_OFF && in->start_new && c->user != CARD_NONE) {
                c->confirmed = true;
            }
        } else {
            c->was_full = false;
            if (!c->start_missed) {
                c->sched_done = false;
            }
            c->sched_skip = false;
            c->state = ST_EMPTY;
            clear_rest_history(c);
            clear_user(c);
            c->locked = false;
        }
        return;
    }
    if (in->sched == SCHED_OUTSIDE || in->sched == SCHED_INVALID) {
        if (in->stop_new) {
            c->sched_skip = true;
        } else if (in->start_new && !in->stop) {
            if (c->user != CARD_NONE) {
                c->confirmed = true;
                c->sched_skip = false;
            } else {
                c->rejected = true;
            }
        }
        c->state = ST_SCHEDULED;
        return;
    }
    if (c->state == ST_EMPTY || c->state == ST_DONE || c->state == ST_SCHEDULED) {
        c->state = ST_PLUGGED;
    }
    if (in->stop && !stop_blocked(c)) {
        end_request(c, in->sched);
        return;
    }
    if (c->state == ST_WAITING) {
        c->wait_ticks = tick_up(c->wait_ticks, WAIT_LIMIT_TICKS);
    } else if (in->start_new && c->state == ST_RESTING) {
        end_request(c, in->sched);
        return;
    } else if (in->start_new && c->state == ST_PLUGGED) {
        if (c->user != CARD_NONE) {
            begin_request(c);
        } else {
            c->rejected = true;
        }
    }
    const bool auto_start = in->released || (in->sched == SCHED_INSIDE && !c->sched_done);
    if (c->state == ST_PLUGGED && auto_start && c->user != CARD_NONE &&
        in->cable_da >= OFFER_MIN_DA) {
        begin_request(c);
    }
    if (c->state == ST_PLUGGED) {
        return;
    }
    const bool faulted = c->fault != FAULT_NONE;
    if (in->cable_da < OFFER_MIN_DA) {
        end_request(c, in->sched);
    } else if (c->state == ST_WAITING && in->sched == SCHED_OFF &&
               c->wait_ticks > WAIT_LIMIT_TICKS) {
        c->state = ST_PLUGGED;
    } else if ((c->state == ST_ORDERED || c->state == ST_JOINING) && in->car == CAR_NOT_READY) {
        enter_rest(c);
    } else if (!faulted && c->state == ST_CHARGING && (in->car == CAR_NOT_READY || overused)) {
        end_request(c, in->sched);
    } else if (faulted && (c->state == ST_CHARGING ||
                           (in->car == CAR_REQUEST && c->state != ST_RESTING))) {
        enter_rest(c);
    }
}
static bool sun_shared(const conn_in_t in[CONN_COUNT], int i)
{
    const int other = CONN_COUNT - 1 - i;
    return in[i].solar && in[other].solar && conns[other].state == ST_CHARGING;
}
static bool sun_lacking(const conn_in_t in[CONN_COUNT], int i, int32_t spare)
{
    return in[i].solar &&
           sun_da < (sun_shared(in, i) ? sun_need_two(spare) : OFFER_MIN_DA);
}
static bool sun_ready(const conn_in_t in[CONN_COUNT], int i)
{
    return !in[i].solar ||
           (sun_shared(in, i) ? sun_two_ticks : sun_one_ticks) > SOLAR_READY_TICKS;
}
static bool is_ready(const conn_t *c, int32_t car)
{
    if (car != CAR_REQUEST || c->fault != FAULT_NONE) {
        return false;
    }
    return c->state == ST_WAITING ||
           (c->state == ST_RESTING && c->good_ticks > RESUME_TICKS &&
            (!c->long_rest || c->rest_ticks >= LONG_REST_TICKS));
}
static void enter_turn(conn_t *c, state_t turn)
{
    c->state = turn;
    c->turn_ticks = 0;
}
static bool order_done(const conn_t *c, int32_t spare)
{
    switch (c->order) {
    case ORDER_REFILL: return c->refill_ticks == 0;
    case ORDER_RESUME: return c->turn_ticks >= RESUME_ORDER_TICKS || spare < SPLIT_MIN_DA;
    case ORDER_START:
    default: return c->turn_ticks >= START_ORDER_TICKS;
    }
}
static void enter_order(conn_t *c, order_t order)
{
    c->order = order;
    enter_turn(c, ST_ORDERED);
}
static void update_turn(conn_t *c, bool other_charging, int32_t spare)
{
    c->turn_ticks++;
    if (!other_charging) {
        c->state = ST_CHARGING;
    } else if (c->state == ST_JOINING) {
        if (c->turn_ticks >= JOIN_TICKS) {
            c->state = ST_CHARGING;
        }
    } else if (order_done(c, spare)) {
        enter_turn(c, ST_JOINING);
    }
}
static void start_both(int32_t spare)
{
    conn_t *a = &conns[CONN_A];
    conn_t *b = &conns[CONN_B];
    const bool both_waiting = a->state == ST_WAITING && b->state == ST_WAITING;
    const bool both_resting = a->state == ST_RESTING && b->state == ST_RESTING;
    if (a->refill_ticks > 0) {
        b->state = ST_CHARGING;
        enter_order(a, ORDER_REFILL);
        return;
    }
    a->state = ST_CHARGING;
    if (b->refill_ticks > 0) {
        enter_order(b, ORDER_REFILL);
    } else if (both_resting && spare < SPLIT_MIN_DA) {
        b->state = ST_CHARGING;
    } else if (both_resting || (both_waiting && same_request)) {
        enter_order(b, both_resting ? ORDER_RESUME : ORDER_START);
    } else {
        enter_turn(b, ST_JOINING);
    }
}
static void rest_without_sun(const conn_in_t in[CONN_COUNT], const bool charging[CONN_COUNT],
                             const bool lacking[CONN_COUNT], const bool sunny[CONN_COUNT])
{
    bool used_up[CONN_COUNT];
    for (int i = 0; i < CONN_COUNT; i++) {
        used_up[i] = charging[i] && lacking[i] && conns[i].boost_ticks >= SOLAR_BOOST_TICKS;
    }
    if (used_up[CONN_A] && used_up[CONN_B] && sun_da >= OFFER_MIN_DA) {
        used_up[CONN_A] = false;
    }
    for (int i = 0; i < CONN_COUNT; i++) {
        conn_t *c = &conns[i];
        if (in[i].car != CAR_REQUEST) {
            continue;
        }
        if (c->state == ST_WAITING && !sunny[i]) {
            if (c->was_full && charging[CONN_COUNT - 1 - i]) {
                c->refill_ticks = REFILL_ORDER_TICKS;
            }
            enter_sun_rest(c);
        } else if (used_up[i] ||
                   (lacking[i] && (c->state == ST_ORDERED || c->state == ST_JOINING))) {
            enter_sun_rest(c);
        }
    }
}
static void start_one(void)
{
    const bool a_refills = conns[CONN_A].refill_ticks > 0 && conns[CONN_B].refill_ticks == 0;
    conn_t *rests = &conns[a_refills ? CONN_A : CONN_B];
    conns[a_refills ? CONN_B : CONN_A].state = ST_CHARGING;
    if (rests->state != ST_RESTING) {
        enter_sun_rest(rests);
    }
}
static void update_together(const conn_in_t in[CONN_COUNT], int32_t spare)
{
    const bool enough = spare >= OFFER_MIN_DA;
    bool charging[CONN_COUNT];
    bool ready[CONN_COUNT];
    bool lacking[CONN_COUNT];
    bool sunny[CONN_COUNT];
    for (int i = 0; i < CONN_COUNT; i++) {
        conn_t *c = &conns[i];
        if (c->refill_ticks > 0) {
            c->refill_ticks--;
        }
        if (c->state == ST_RESTING) {
            c->rest_ticks = tick_up(c->rest_ticks, LONG_REST_TICKS);
            c->good_ticks = enough ? tick_up(c->good_ticks, RESUME_TICKS) : 0;
        }
    }
    if (!enough) {
        for (int i = 0; i < CONN_COUNT; i++) {
            conn_t *c = &conns[i];
            const bool requested = is_active(c->state) && c->state != ST_RESTING;
            if (requested && in[i].car == CAR_REQUEST) {
                enter_rest(c);
            }
        }
        return;
    }
    for (int i = 0; i < CONN_COUNT; i++) {
        charging[i] = (conns[i].state == ST_CHARGING);
        lacking[i] = sun_lacking(in, i, spare);
        sunny[i] = sun_ready(in, i);
        ready[i] = sunny[i] && is_ready(&conns[i], in[i].car);
    }
    rest_without_sun(in, charging, lacking, sunny);
    if (ready[CONN_A] && ready[CONN_B]) {
        if (in[CONN_A].solar && in[CONN_B].solar && sun_two_ticks <= SOLAR_READY_TICKS) {
            start_one();
        } else {
            start_both(spare);
        }
        return;
    }
    for (int i = 0; i < CONN_COUNT; i++) {
        conn_t *c = &conns[i];
        const bool other_charging = charging[CONN_COUNT - 1 - i];
        if (c->state == ST_ORDERED || c->state == ST_JOINING) {
            update_turn(c, other_charging, spare);
        } else if (ready[i] && other_charging) {
            if (c->state == ST_WAITING && c->was_full) {
                c->refill_ticks = REFILL_ORDER_TICKS;
            }
            if (c->refill_ticks > 0) {
                enter_order(c, ORDER_REFILL);
            } else {
                enter_turn(c, ST_JOINING);
            }
        } else if (ready[i]) {
            c->state = ST_CHARGING;
        }
    }
}
static void update_boost(const conn_in_t in[CONN_COUNT], int32_t spare)
{
    for (int i = 0; i < CONN_COUNT; i++) {
        conn_t *c = &conns[i];
        if (c->state == ST_CHARGING && c->boost_ticks < SOLAR_BOOST_TICKS &&
            sun_lacking(in, i, spare)) {
            c->boost_ticks++;
        }
    }
}
static int32_t shared_offer(const conn_in_t in[CONN_COUNT], int32_t spare)
{
    int32_t sharers = 0;
    int32_t solar_sharers = 0;
    int32_t cable_da = OFFER_MAX_DA;
    bool kept = false;
    for (int i = 0; i < CONN_COUNT; i++) {
        const conn_t *c = &conns[i];
        if (c->state == ST_CHARGING || c->state == ST_JOINING) {
            sharers++;
            solar_sharers += in[i].solar ? 1 : 0;
            cable_da = min_da(cable_da, in[i].cable_da);
        }
        if (c->state == ST_CHARGING && c->last_offer_da > 0) {
            kept = true;
        }
    }
    if (sharers > 0) {
        int32_t cap = min_da(spare / sharers, OFFER_MAX_DA);
        if (solar_sharers > 0) {
            const int32_t sun_share = sun_da / solar_sharers;
            cap = min_da(cap, (sun_share < OFFER_MIN_DA) ? OFFER_MIN_DA : sun_share);
        }
        if (kept) {
            const bool left_alone = last_sharers > sharers;
            cap = min_da(cap, (left_alone ? last_shared_da : home_cap_da) + RISE_STEP_DA);
        }
        home_cap_da = cap;
    }
    last_sharers = sharers;
    last_shared_da = min_da(home_cap_da, cable_da);
    return last_shared_da;
}
static int32_t half_da(int32_t da)
{
    return (da / 2 < OFFER_MIN_DA) ? OFFER_MIN_DA : da / 2;
}
static int32_t apply_heat(conn_t *c, int32_t shared)
{
    if (c->hot) {
        if (c->last_offer_da == 0) {
            c->heat_cap_da = half_da(shared);
        } else if (c->hot_new) {
            c->heat_cap_da = half_da(c->last_offer_da);
        }
    } else if (c->heat_cap_da > 0) {
        c->heat_cap_da = c->last_offer_da + RISE_STEP_DA;
        if (c->heat_cap_da >= shared) {
            c->heat_cap_da = 0;
        }
    }
    return (c->heat_cap_da > 0) ? min_da(shared, c->heat_cap_da) : shared;
}
static void update_grace(conn_t *c, const conn_t *other, int32_t offer)
{
    const bool joining = (other->state == ST_JOINING);
    if (c->last_offer_da == 0) {
        c->grace_ticks = 0;
    }
    if (joining && other->turn_ticks == 0) {
        c->grace_ticks = GRACE_JOIN_TICKS;
    } else if (offer < c->last_offer_da && c->over_ticks == 0) {
        c->grace_ticks = joining ? GRACE_JOIN_TICKS : GRACE_HOME_TICKS;
    }
}
static void finish_conn(conn_t *c, const conn_in_t *in)
{
    if (c->state == ST_CHARGING) {
        c->locked = true;
    }
    if (c->fault != FAULT_NONE) {
        c->locked = false;
    }
    if (in->sched == SCHED_OFF && !c->locked && c->confirmed &&
        (c->state == ST_PLUGGED || c->state == ST_DONE)) {
        c->confirmed = false;
        c->user_ticks = 0;
    }
    c->prev_start = in->start;
    c->prev_stop = in->stop;
}
static int32_t lamp_of(const conn_t *c)
{
    switch (c->state) {
    case ST_CHARGING: return 2;
    case ST_DONE: return 3;
    case ST_SCHEDULED: return (c->locked || c->confirmed) ? 4 : 1;
    case ST_WAITING:
    case ST_RESTING:
    case ST_ORDERED:
    case ST_JOINING: return 4;
    case ST_PLUGGED: return c->locked ? 4 : 1;
    case ST_EMPTY:
    default: return 0;
    }
}
void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    conn_in_t cin[CONN_COUNT] = {
        { .car = in->car_a, .start = in->start_btn_a != 0, .stop = in->stop_btn_a != 0,
          .cable_da = in->cable_a_da, .meas_da = in->meas_a_da,
          .leak = in->leak_a != 0, .temp_dc = in->temp_a_dc,
          .sched = sched_of(in->sched_on_a, in->clock_min,
                            in->sched_start_a_min, in->sched_end_a_min),
          .solar = in->solar_on_a != 0 && in->sched_on_a == 0 },
        { .car = in->car_b, .start = in->start_btn_b != 0, .stop = in->stop_btn_b != 0,
          .cable_da = in->cable_b_da, .meas_da = in->meas_b_da,
          .leak = in->leak_b != 0, .temp_dc = in->temp_b_dc,
          .sched = sched_of(in->sched_on_b, in->clock_min,
                            in->sched_start_b_min, in->sched_end_b_min),
          .solar = in->solar_on_b != 0 && in->sched_on_b == 0 },
    };
    update_load(in->home_load_da);
    const int32_t spare = spare_da(in->home_limit_da);
    update_sun(in->solar_spare_da, spare);
    const bool home_over = conns[CONN_A].last_offer_da > 0 && conns[CONN_B].last_offer_da > 0 &&
                           load_known() && (int64_t)in->meas_a_da + in->meas_b_da > spare;
    const bool reset = in->reset_btn != 0;
    const bool reset_new = reset && !prev_reset;
    prev_reset = reset;
    for (int i = 0; i < CONN_COUNT; i++) {
        cin[i].start_new = cin[i].start && !conns[i].prev_start;
        cin[i].stop_new = cin[i].stop && !conns[i].prev_stop;
        update_sched(&conns[i], &cin[i]);
        update_hot(&conns[i], cin[i].temp_dc);
        update_fault(&conns[i], &cin[i], reset_new);
        update_missed(&conns[i], cin[i].sched);
        update_fault_buttons(&conns[i], &cin[i]);
    }
    update_cards(cin, in->card_id);
    for (int i = 0; i < CONN_COUNT; i++) {
        conn_t *c = &conns[i];
        for (int k = 0; k < LONG_REST_COUNT; k++) {
            c->rest_age[k] = tick_up(c->rest_age[k], REST_WINDOW_TICKS);
        }
        const bool overused = update_overuse(c, cin[i].meas_da, home_over);
        update_conn(c, &cin[i], overused);
    }
    if (conns[CONN_A].requested || conns[CONN_B].requested) {
        same_request = conns[CONN_A].requested && conns[CONN_B].requested;
    }
    update_together(cin, spare);
    update_boost(cin, spare);
    const int32_t shared = shared_offer(cin, spare);
    int32_t offer[CONN_COUNT] = { 0 };
    for (int i = 0; i < CONN_COUNT; i++) {
        conn_t *c = &conns[i];
        if (c->state != ST_ORDERED && c->state != ST_RESTING) {
            c->refill_ticks = 0;
        }
        if (c->state == ST_CHARGING) {
            c->was_full = false;
            offer[i] = apply_heat(c, shared);
            update_grace(c, &conns[CONN_COUNT - 1 - i], offer[i]);
        } else {
            c->heat_cap_da = 0;
        }
        c->last_offer_da = offer[i];
        finish_conn(c, &cin[i]);
    }
    out->relay_a = (offer[CONN_A] > 0) ? 1 : 0;
    out->offer_a_da = offer[CONN_A];
    out->lamp_a = lamp_of(&conns[CONN_A]);
    out->lock_a = conns[CONN_A].locked ? 1 : 0;
    out->user_a = conns[CONN_A].user;
    out->fault_a = conns[CONN_A].fault;
    out->need_reset_a = conns[CONN_A].need_reset ? 1 : 0;
    out->relay_b = (offer[CONN_B] > 0) ? 1 : 0;
    out->offer_b_da = offer[CONN_B];
    out->lamp_b = lamp_of(&conns[CONN_B]);
    out->lock_b = conns[CONN_B].locked ? 1 : 0;
    out->user_b = conns[CONN_B].user;
    out->fault_b = conns[CONN_B].fault;
    out->need_reset_b = conns[CONN_B].need_reset ? 1 : 0;
    out->card_msg = update_msg(in->card_id, conns[CONN_A].rejected || conns[CONN_B].rejected);
}

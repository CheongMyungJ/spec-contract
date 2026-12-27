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
    int32_t cable_da;
    int32_t meas_da;
    sched_t sched;
} conn_in_t;
typedef struct {
    state_t state;
    bool prev_start;
    bool restart_armed;
    bool sched_done;
    bool requested;
    int32_t wait_ticks;
    int32_t turn_ticks;
    order_t order;
    bool was_full;
    int32_t refill_ticks;
    int32_t over_ticks;
    int32_t grace_ticks;
    int32_t last_offer_da;
    int32_t good_ticks;
    int32_t rest_ticks;
    bool long_rest;
    int32_t rest_age[LONG_REST_COUNT];
} conn_t;
static conn_t conns[CONN_COUNT];
static int32_t home_cap_da;
static int32_t last_sharers;
static bool same_request;
static int32_t load_da;
static int32_t load_age;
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
        clear_rest_history(&conns[i]);
    }
    home_cap_da = 0;
    last_sharers = 0;
    same_request = false;
    load_da = 0;
    load_age = LOAD_HOLD_TICKS + 1;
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
    c->state = ST_WAITING;
    c->wait_ticks = 0;
    c->requested = true;
}
static void enter_rest(conn_t *c)
{
    const bool from_charging = (c->state == ST_CHARGING);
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
    if (in->sched == SCHED_OFF || in->sched == SCHED_OUTSIDE) {
        c->sched_done = false;
    }
    if (in->car != CAR_NOT_READY && in->car != CAR_REQUEST) {
        c->restart_armed = false;
        if (in->car == CAR_FULL) {
            c->state = ST_DONE;
            c->was_full = true;
            if (in->sched == SCHED_INSIDE) {
                c->sched_done = true;
            }
        } else {
            c->was_full = false;
            c->sched_done = false;
            c->state = ST_EMPTY;
            clear_rest_history(c);
        }
        return;
    }
    if (in->sched == SCHED_OUTSIDE || in->sched == SCHED_INVALID) {
        c->state = ST_SCHEDULED;
        c->restart_armed = false;
        return;
    }
    if (c->state == ST_EMPTY || c->state == ST_DONE || c->state == ST_SCHEDULED) {
        c->state = ST_PLUGGED;
    }
    if (in->stop) {
        if (c->state == ST_CHARGING) {
            c->restart_armed = true;
        }
        if (!in->start) {
            c->restart_armed = false;
        }
        end_request(c, in->sched);
        return;
    }
    const bool request = in->start && (!c->prev_start || c->restart_armed);
    c->restart_armed = false;
    if (c->state == ST_WAITING) {
        c->wait_ticks = tick_up(c->wait_ticks, WAIT_LIMIT_TICKS);
    } else if (request && c->state == ST_RESTING) {
        end_request(c, in->sched);
    } else if (request && c->state == ST_PLUGGED) {
        begin_request(c);
    }
    if (c->state == ST_PLUGGED && in->sched == SCHED_INSIDE && !c->sched_done &&
        in->cable_da >= OFFER_MIN_DA) {
        begin_request(c);
    }
    if (c->state == ST_PLUGGED) {
        return;
    }
    if (in->cable_da < OFFER_MIN_DA) {
        end_request(c, in->sched);
    } else if (c->state == ST_WAITING) {
        if (in->sched == SCHED_OFF && c->wait_ticks > WAIT_LIMIT_TICKS) {
            c->state = ST_PLUGGED;
        }
    } else if (c->state == ST_CHARGING) {
        if (in->car == CAR_NOT_READY || overused) {
            end_request(c, in->sched);
        }
    } else if (c->state != ST_RESTING && in->car == CAR_NOT_READY) {
        enter_rest(c);
    }
}
static bool is_ready(const conn_t *c, int32_t car)
{
    if (car != CAR_REQUEST) {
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
static void update_together(const conn_in_t in[CONN_COUNT], int32_t spare)
{
    const bool enough = spare >= OFFER_MIN_DA;
    bool charging[CONN_COUNT];
    bool ready[CONN_COUNT];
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
            const bool requested = c->state == ST_CHARGING || c->state == ST_WAITING ||
                                   c->state == ST_ORDERED || c->state == ST_JOINING;
            if (requested && in[i].car == CAR_REQUEST) {
                enter_rest(c);
            }
        }
        return;
    }
    for (int i = 0; i < CONN_COUNT; i++) {
        charging[i] = (conns[i].state == ST_CHARGING);
        ready[i] = is_ready(&conns[i], in[i].car);
    }
    if (ready[CONN_A] && ready[CONN_B]) {
        start_both(spare);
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
static int32_t shared_offer(const conn_in_t in[CONN_COUNT], int32_t spare)
{
    int32_t sharers = 0;
    int32_t cable_da = OFFER_MAX_DA;
    const conn_t *kept = 0;
    for (int i = 0; i < CONN_COUNT; i++) {
        const conn_t *c = &conns[i];
        if (c->state == ST_CHARGING || c->state == ST_JOINING) {
            sharers++;
            cable_da = min_da(cable_da, in[i].cable_da);
        }
        if (c->state == ST_CHARGING && c->last_offer_da > 0) {
            kept = c;
        }
    }
    if (sharers > 0) {
        int32_t cap = min_da(spare / sharers, OFFER_MAX_DA);
        if (kept != 0) {
            const bool left_alone = last_sharers > sharers;
            cap = min_da(cap, (left_alone ? kept->last_offer_da : home_cap_da) + RISE_STEP_DA);
        }
        home_cap_da = cap;
    }
    last_sharers = sharers;
    return min_da(home_cap_da, cable_da);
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
static int32_t lamp_of(state_t s)
{
    switch (s) {
    case ST_PLUGGED: return 1;
    case ST_CHARGING: return 2;
    case ST_DONE: return 3;
    case ST_SCHEDULED:
    case ST_WAITING:
    case ST_RESTING:
    case ST_ORDERED:
    case ST_JOINING: return 4;
    case ST_EMPTY:
    default: return 0;
    }
}
void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    const conn_in_t cin[CONN_COUNT] = {
        { in->car_a, in->start_btn_a != 0, in->stop_btn_a != 0, in->cable_a_da, in->meas_a_da,
          sched_of(in->sched_on_a, in->clock_min, in->sched_start_a_min, in->sched_end_a_min) },
        { in->car_b, in->start_btn_b != 0, in->stop_btn_b != 0, in->cable_b_da, in->meas_b_da,
          sched_of(in->sched_on_b, in->clock_min, in->sched_start_b_min, in->sched_end_b_min) },
    };
    update_load(in->home_load_da);
    const int32_t spare = spare_da(in->home_limit_da);
    const bool home_over = conns[CONN_A].last_offer_da > 0 && conns[CONN_B].last_offer_da > 0 &&
                           load_known() && (int64_t)in->meas_a_da + in->meas_b_da > spare;
    for (int i = 0; i < CONN_COUNT; i++) {
        conn_t *c = &conns[i];
        for (int k = 0; k < LONG_REST_COUNT; k++) {
            c->rest_age[k] = tick_up(c->rest_age[k], REST_WINDOW_TICKS);
        }
        const bool overused = update_overuse(c, cin[i].meas_da, home_over);
        update_conn(c, &cin[i], overused);
        c->prev_start = cin[i].start;
    }
    if (conns[CONN_A].requested || conns[CONN_B].requested) {
        same_request = conns[CONN_A].requested && conns[CONN_B].requested;
    }
    update_together(cin, spare);
    const int32_t shared = shared_offer(cin, spare);
    int32_t offer[CONN_COUNT] = { 0 };
    for (int i = 0; i < CONN_COUNT; i++) {
        conn_t *c = &conns[i];
        if (c->state != ST_ORDERED && c->state != ST_RESTING) {
            c->refill_ticks = 0;
        }
        if (c->state == ST_CHARGING) {
            c->was_full = false;
            offer[i] = shared;
            update_grace(c, &conns[CONN_COUNT - 1 - i], shared);
        }
        c->last_offer_da = offer[i];
    }
    out->relay_a = (offer[CONN_A] > 0) ? 1 : 0;
    out->offer_a_da = offer[CONN_A];
    out->lamp_a = lamp_of(conns[CONN_A].state);
    out->relay_b = (offer[CONN_B] > 0) ? 1 : 0;
    out->offer_b_da = offer[CONN_B];
    out->lamp_b = lamp_of(conns[CONN_B].state);
}

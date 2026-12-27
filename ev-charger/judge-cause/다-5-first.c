#include "controller.h"
#define CONNECTORS 2
#define CABLE_MIN_DA 60
#define CABLE_MAX_DA 320
#define ROOM_MIN_DA 60
#define OVER_MARGIN_DA 10
#define OVER_MAX_CYCLES 50
#define LOWERED_CYCLES 50
#define MEAS_MAX_DA 400
#define WAIT_CYCLES 600
#define JOIN_CYCLES 10
#define REST_STAGGER_CYCLES 100
#define START_STAGGER_CYCLES 300
#define CUT_IN_CYCLES 6000
#define ROOM_CYCLES 100
#define REST_WINDOW_CYCLES 36000
#define LONG_REST_CYCLES 3000
#define RAMP_DA 1
#define MINUTE_MAX 1439
#define LIMIT_MIN_DA 100
#define LIMIT_MAX_DA 1000
#define LIMIT_DEFAULT_DA 200
#define LOAD_MAX_DA 1000
#define LOAD_HOLD_CYCLES 600
#define CARD_MAX 50
#define CARD_HOLD_CYCLES 6000
#define MSG_MIN_CYCLES 30
enum { CAR_NONE = 0, CAR_NOT_READY = 1, CAR_REQUEST = 2, CAR_FULL = 3 };
enum { LAMP_WAIT = 4 };
enum { MSG_NONE = 0, MSG_ACCEPTED = 1, MSG_REJECTED = 2 };
typedef enum {
    ST_EMPTY = 0,
    ST_PLUGGED = 1,
    ST_CHARGING = 2,
    ST_DONE = 3,
    ST_WAITING = 4,
    ST_SCHED_WAIT,
    ST_RESTING,
    ST_JOINING,
    ST_READY
} state_t;
typedef enum {
    WINDOW_OUT = 0,
    WINDOW_IN,
    WINDOW_UNKNOWN
} window_t;
typedef struct {
    int32_t car;
    int32_t start_btn;
    int32_t stop_btn;
    int32_t cable_da;
    int32_t meas_da;
    int32_t sched_on;
    window_t window;
    int stop;
    int start_request;
    int card_end;
    int authorized;
} conn_in_t;
typedef struct {
    state_t state;
    int32_t prev_start_valid;
    int32_t offer_da;
    int32_t over_cycles;
    int32_t wait_cycles;
    int32_t join_left;
    int32_t stagger_left;
    int32_t cut_in_left;
    int32_t was_full;
    int32_t join_from_rest;
    int32_t room_cycles;
    int32_t rest_age;
    int32_t older_rest_age;
    int32_t long_rest;
    int32_t auto_pending;
    int32_t skip_next;
    int32_t prev_stop;
    window_t last_window;
    int32_t charged;
    int32_t user;
    int32_t lock;
    int32_t recheck;
    int32_t recheck_left;
    int32_t owner_stopped;
} conn_t;
static conn_t conns[CONNECTORS];
static int32_t last_load_da;
static int32_t bad_load_cycles;
static int32_t lowered_age;
static int32_t prev_card;
static int32_t pending_card;
static int32_t pending_left;
static int32_t card_msg;
static int32_t msg_cycles;
void ctrl_init(void)
{
    static const conn_t initial = {
        .state = ST_EMPTY,
        .prev_start_valid = 1,
        .rest_age = REST_WINDOW_CYCLES + 1,
        .older_rest_age = REST_WINDOW_CYCLES + 1,
        .auto_pending = 0,
        .skip_next = 0,
        .prev_stop = 1,
        .last_window = WINDOW_IN,
        .user = 0,
        .lock = 0
    };
    for (int i = 0; i < CONNECTORS; i++) {
        conns[i] = initial;
    }
    last_load_da = 0;
    bad_load_cycles = LOAD_HOLD_CYCLES + 1;
    lowered_age = LOWERED_CYCLES + 1;
    prev_card = 0;
    pending_card = 0;
    pending_left = 0;
    card_msg = MSG_NONE;
    msg_cycles = MSG_MIN_CYCLES;
}
static int32_t min_da(int32_t a, int32_t b)
{
    return (a < b) ? a : b;
}
static int32_t max_i32(int32_t a, int32_t b)
{
    return (a > b) ? a : b;
}
static int32_t update_room_da(const ctrl_in_t *in)
{
    int32_t limit_da = in->home_limit_da;
    if (limit_da < LIMIT_MIN_DA || limit_da > LIMIT_MAX_DA) {
        limit_da = LIMIT_DEFAULT_DA;
    }
    if (in->home_load_da >= 0 && in->home_load_da <= LOAD_MAX_DA) {
        last_load_da = in->home_load_da;
        bad_load_cycles = 0;
    } else if (bad_load_cycles <= LOAD_HOLD_CYCLES) {
        bad_load_cycles++;
    }
    return (bad_load_cycles <= LOAD_HOLD_CYCLES) ? limit_da - last_load_da : 0;
}
static int is_minute(int32_t value)
{
    return value >= 0 && value <= MINUTE_MAX;
}
static window_t judge_window(int32_t now, int32_t start, int32_t end)
{
    int inside;
    if (!is_minute(now) || !is_minute(start) || !is_minute(end)) {
        return WINDOW_UNKNOWN;
    }
    if (start <= end) {
        inside = (now >= start && now < end);
    } else {
        inside = (now >= start || now < end);
    }
    return inside ? WINDOW_IN : WINDOW_OUT;
}
static int is_absent(const conn_in_t *ci)
{
    return ci->car < CAR_NOT_READY || ci->car > CAR_FULL;
}
static int is_cable_bad(const conn_in_t *ci)
{
    return ci->cable_da < CABLE_MIN_DA || ci->cable_da > CABLE_MAX_DA;
}
static int is_in_rest(const conn_t *c)
{
    return c->state == ST_RESTING || (c->state == ST_JOINING && c->join_from_rest);
}
static void clear_recheck(conn_t *c)
{
    c->recheck = 0;
    c->recheck_left = 0;
    c->owner_stopped = 0;
}
static void expire_cards(const conn_in_t ci[CONNECTORS])
{
    if (pending_left > 0) {
        pending_left--;
    }
    if (pending_left == 0) {
        pending_card = 0;
    }
    for (int i = 0; i < CONNECTORS; i++) {
        conn_t *c = &conns[i];
        if (c->recheck_left > 0) {
            c->recheck_left--;
        }
        if (is_absent(&ci[i])) {
            c->user = 0;
            c->lock = 0;
            clear_recheck(c);
        }
    }
}
static void retap(conn_t *c, conn_in_t *ci)
{
    const int active = c->state == ST_CHARGING || c->state == ST_WAITING ||
                       c->state == ST_RESTING || c->state == ST_JOINING;
    const int suspended = c->state == ST_SCHED_WAIT && c->lock && c->auto_pending;
    if (active || suspended) {
        ci->card_end = 1;
        c->lock = 0;
        c->recheck = 1;
        c->recheck_left = 0;
        c->owner_stopped = 1;
    } else if (c->lock) {
        c->lock = 0;
        c->recheck = 1;
        c->recheck_left = CARD_HOLD_CYCLES;
        c->owner_stopped = 0;
    } else if (c->recheck) {
        c->recheck_left = CARD_HOLD_CYCLES;
    }
}
static int32_t take_card(int32_t card, conn_in_t ci[CONNECTORS])
{
    if (card < 1 || card > CARD_MAX) {
        return MSG_REJECTED;
    }
    for (int i = 0; i < CONNECTORS; i++) {
        if (conns[i].user == card) {
            retap(&conns[i], &ci[i]);
            return MSG_ACCEPTED;
        }
    }
    if (conns[0].user != 0 && conns[1].user != 0) {
        return MSG_REJECTED;
    }
    pending_card = card;
    pending_left = CARD_HOLD_CYCLES;
    return MSG_ACCEPTED;
}
static void update_card_reader(int32_t card, conn_in_t ci[CONNECTORS])
{
    if (card != 0 && card != prev_card) {
        card_msg = take_card(card, ci);
        msg_cycles = 0;
    } else if (card == 0 && msg_cycles >= MSG_MIN_CYCLES) {
        card_msg = MSG_NONE;
    }
    if (msg_cycles < MSG_MIN_CYCLES) {
        msg_cycles++;
    }
    prev_card = card;
}
static void read_buttons(conn_t *c, conn_in_t *ci)
{
    ci->stop = (ci->stop_btn != 0 && !c->lock);
    const int32_t start_valid = (ci->start_btn == 1 && !ci->stop);
    ci->start_request = (start_valid && !c->prev_start_valid);
    c->prev_start_valid = start_valid;
}
static int is_startable(const conn_in_t *ci)
{
    return (ci->car == CAR_NOT_READY || ci->car == CAR_REQUEST) && !is_cable_bad(ci);
}
static int pick_card_owner(const conn_in_t ci[CONNECTORS])
{
    int target = -1;
    int targets = 0;
    for (int i = 0; i < CONNECTORS; i++) {
        if (ci[i].start_request && conns[i].user == 0 && is_startable(&ci[i])) {
            return i;
        }
    }
    for (int i = 0; i < CONNECTORS; i++) {
        if (conns[i].user == 0 && is_startable(&ci[i]) &&
            ci[i].sched_on != 0 && ci[i].window == WINDOW_IN) {
            target = i;
            targets++;
        }
    }
    return (targets == 1 && !ci[target].stop) ? target : -1;
}
static void authorize(conn_in_t ci[CONNECTORS])
{
    const int owner = (pending_card != 0) ? pick_card_owner(ci) : -1;
    if (owner >= 0) {
        conns[owner].user = pending_card;
        ci[owner].authorized = 1;
        pending_card = 0;
        pending_left = 0;
    }
}
static void check_recheck(conn_t *c, conn_in_t *ci)
{
    if (c->recheck && ci->start_request) {
        if (c->recheck_left > 0 && is_startable(ci)) {
            clear_recheck(c);
        } else {
            ci->start_request = 0;
        }
    }
}
static void update_auto_pending(conn_t *c, const conn_in_t *ci)
{
    const int entering = (ci->window == WINDOW_IN && c->last_window == WINDOW_OUT);
    const int before_window = (ci->window == WINDOW_OUT ||
                               (ci->window == WINDOW_UNKNOWN && c->last_window == WINDOW_OUT));
    if (c->user == 0) {
        c->skip_next = 0;
    } else if (before_window && c->state == ST_SCHED_WAIT && ci->stop && !c->prev_stop) {
        c->skip_next = 1;
    }
    c->prev_stop = (ci->stop_btn != 0);
    if (ci->window == WINDOW_OUT) {
        c->auto_pending = 0;
    } else if (is_absent(ci)) {
        c->auto_pending = 1;
    } else if (ci->stop || ci->card_end) {
        c->auto_pending = 0;
    } else if (entering) {
        c->auto_pending = !c->skip_next;
    }
    if (ci->authorized && ci->window != WINDOW_OUT) {
        c->auto_pending = 1;
    }
    if (entering) {
        c->skip_next = 0;
    }
    if (ci->window != WINDOW_UNKNOWN) {
        c->last_window = ci->window;
    }
}
static int is_auto_start(const conn_t *c, const conn_in_t *ci)
{
    if (c->user == 0) {
        return 0;
    }
    if (ci->sched_on == 0) {
        return c->state == ST_SCHED_WAIT && !c->owner_stopped &&
               ((c->last_window == WINDOW_OUT) ? !c->skip_next : c->auto_pending);
    }
    return c->auto_pending &&
           (c->state == ST_EMPTY || c->state == ST_PLUGGED || c->state == ST_DONE ||
            c->state == ST_SCHED_WAIT);
}
static int is_cancelled(const conn_t *c, const conn_in_t *ci)
{
    return is_in_rest(c) && c->charged && ci->start_request;
}
static void settle_auto_pending(conn_t *c, const conn_in_t *ci, state_t staged, int tripped)
{
    const int cancelled = is_cancelled(c, ci);
    if (staged == ST_SCHED_WAIT) {
        const int was_active = (c->state == ST_CHARGING || c->state == ST_WAITING ||
                                c->state == ST_RESTING || c->state == ST_JOINING);
        if (ci->window == WINDOW_UNKNOWN && was_active) {
            const int ended_too = ci->stop || ci->card_end || is_cable_bad(ci) || cancelled ||
                                  (c->state == ST_CHARGING && (ci->car != CAR_REQUEST || tripped));
            c->auto_pending = !ended_too;
        }
    } else if (staged == ST_PLUGGED && cancelled && !is_cable_bad(ci)) {
        c->auto_pending = 0;
    }
}
static int32_t half_share_da(const conn_in_t ci[CONNECTORS], int32_t room_da)
{
    return min_da(min_da(ci[0].cable_da, ci[1].cable_da), room_da / 2);
}
static int ends_anyway(const conn_t *c, const conn_in_t *ci, state_t *next)
{
    if (is_absent(ci)) {
        *next = ST_EMPTY;
    } else if (ci->car == CAR_FULL) {
        *next = ST_DONE;
    } else if (c->user != 0 && ci->sched_on != 0 && ci->window != WINDOW_IN) {
        *next = ST_SCHED_WAIT;
    } else if (c->user == 0 || ci->stop || ci->card_end || is_cable_bad(ci)) {
        *next = ST_PLUGGED;
    } else {
        return 0;
    }
    return 1;
}
static int is_over(const conn_t *c, const conn_in_t *ci)
{
    return c->offer_da > 0 && ci->meas_da > c->offer_da + OVER_MARGIN_DA;
}
static int instant_trip_armed(const conn_in_t ci[CONNECTORS], int32_t room_da)
{
    int32_t meas_sum_da = 0;
    for (int i = 0; i < CONNECTORS; i++) {
        state_t ignored;
        if (conns[i].state != ST_CHARGING || ci[i].car != CAR_REQUEST ||
            ends_anyway(&conns[i], &ci[i], &ignored)) {
            return 0;
        }
        if (ci[i].meas_da > 0) {
            meas_sum_da += min_da(ci[i].meas_da, MEAS_MAX_DA);
        }
    }
    if (lowered_age <= LOWERED_CYCLES || half_share_da(ci, room_da) < conns[0].offer_da) {
        return 0;
    }
    return meas_sum_da > room_da;
}
static state_t begin_rest(conn_t *c)
{
    c->stagger_left = 0;
    c->room_cycles = 0;
    c->long_rest = (c->older_rest_age <= REST_WINDOW_CYCLES);
    c->older_rest_age = c->rest_age;
    c->rest_age = 0;
    return ST_RESTING;
}
static state_t next_state(conn_t *c, const conn_in_t *ci, int auto_start, int other_charging,
                          int has_room, int tripped)
{
    const int requesting = (ci->car == CAR_REQUEST);
    state_t next;
    if (ends_anyway(c, ci, &next)) {
        return next;
    }
    if (c->state == ST_CHARGING) {
        if (!requesting || tripped) {
            return ST_PLUGGED;
        }
        return has_room ? ST_CHARGING : begin_rest(c);
    }
    if (is_in_rest(c)) {
        if (is_cancelled(c, ci)) {
            return ST_PLUGGED;
        }
        if (!has_room) {
            c->room_cycles = 0;
        } else if (c->room_cycles < ROOM_CYCLES) {
            c->room_cycles++;
        }
        if (!requesting || c->room_cycles < ROOM_CYCLES ||
            (c->long_rest && c->rest_age < LONG_REST_CYCLES)) {
            return ST_RESTING;
        }
        return ST_READY;
    }
    if (c->state == ST_JOINING) {
        if (!requesting) {
            c->wait_cycles = 0;
            return ST_WAITING;
        }
        return has_room ? ST_READY : begin_rest(c);
    }
    if (ci->start_request || auto_start) {
        c->cut_in_left = (c->was_full && other_charging) ? CUT_IN_CYCLES : 0;
        if (requesting) {
            return has_room ? ST_READY : begin_rest(c);
        }
        c->wait_cycles = 0;
        return ST_WAITING;
    }
    if (c->state == ST_WAITING) {
        if (c->wait_cycles < WAIT_CYCLES) {
            c->wait_cycles++;
        }
        if (requesting) {
            return has_room ? ST_READY : begin_rest(c);
        }
        return (c->wait_cycles >= WAIT_CYCLES && !(ci->sched_on != 0 && c->auto_pending))
                   ? ST_PLUGGED : ST_WAITING;
    }
    return ST_PLUGGED;
}
static int pick_later(const int started[CONNECTORS])
{
    if (conns[0].state == ST_RESTING && conns[1].state == ST_RESTING) {
        const int later = (conns[0].cut_in_left > 0 && conns[1].cut_in_left == 0) ? 0 : 1;
        conns[later].stagger_left = REST_STAGGER_CYCLES;
        return later;
    }
    if (started[0] && started[1]) {
        conns[1].stagger_left = START_STAGGER_CYCLES;
        return 1;
    }
    return -1;
}
static state_t join(conn_t *c)
{
    if (c->state == ST_JOINING) {
        c->join_left--;
    } else {
        c->join_left = max_i32(JOIN_CYCLES, max_i32(c->stagger_left, c->cut_in_left));
        c->join_from_rest = (c->state == ST_RESTING);
    }
    return (c->join_left <= 0) ? ST_CHARGING : ST_JOINING;
}
static int32_t common_offer_da(const conn_in_t ci[CONNECTORS], const state_t next[CONNECTORS],
                               int32_t room_da)
{
    int32_t offer_da = room_da;
    int sharers = 0;
    for (int i = 0; i < CONNECTORS; i++) {
        if (next[i] == ST_CHARGING ||
            (next[i] == ST_JOINING && conns[i].join_left <= JOIN_CYCLES)) {
            sharers++;
            offer_da = min_da(ci[i].cable_da, room_da);
        }
    }
    if (sharers == CONNECTORS) {
        offer_da = half_share_da(ci, room_da);
    }
    for (int i = 0; i < CONNECTORS; i++) {
        if (conns[i].state == ST_CHARGING && next[i] == ST_CHARGING) {
            offer_da = min_da(offer_da, conns[i].offer_da + RAMP_DA);
        }
    }
    return offer_da;
}
void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    conn_in_t ci[CONNECTORS] = {
        { .car = in->car_a, .start_btn = in->start_btn_a, .stop_btn = in->stop_btn_a,
          .cable_da = in->cable_a_da, .meas_da = in->meas_a_da, .sched_on = in->sched_on_a,
          .window = judge_window(in->clock_min, in->sched_start_a_min, in->sched_end_a_min) },
        { .car = in->car_b, .start_btn = in->start_btn_b, .stop_btn = in->stop_btn_b,
          .cable_da = in->cable_b_da, .meas_da = in->meas_b_da, .sched_on = in->sched_on_b,
          .window = judge_window(in->clock_min, in->sched_start_b_min, in->sched_end_b_min) }
    };
    const int32_t room_da = update_room_da(in);
    const int has_room = (room_da >= ROOM_MIN_DA);
    int started[CONNECTORS];
    state_t staged[CONNECTORS];
    state_t next[CONNECTORS];
    int32_t lamp[CONNECTORS];
    if (lowered_age <= LOWERED_CYCLES) {
        lowered_age++;
    }
    expire_cards(ci);
    update_card_reader(in->card_id, ci);
    for (int i = 0; i < CONNECTORS; i++) {
        read_buttons(&conns[i], &ci[i]);
    }
    authorize(ci);
    for (int i = 0; i < CONNECTORS; i++) {
        check_recheck(&conns[i], &ci[i]);
    }
    const int armed = instant_trip_armed(ci, room_da);
    for (int i = 0; i < CONNECTORS; i++) {
        conn_t *c = &conns[i];
        const int over = is_over(c, &ci[i]);
        c->over_cycles = over ? c->over_cycles + 1 : 0;
        const int tripped = (c->over_cycles > OVER_MAX_CYCLES) || (over && armed);
        if (c->rest_age <= REST_WINDOW_CYCLES) {
            c->rest_age++;
        }
        if (c->older_rest_age <= REST_WINDOW_CYCLES) {
            c->older_rest_age++;
        }
        if (c->stagger_left > 0) {
            c->stagger_left--;
        }
        if (c->cut_in_left > 0) {
            c->cut_in_left--;
        }
        update_auto_pending(c, &ci[i]);
        const int auto_start = is_auto_start(c, &ci[i]);
        if (auto_start) {
            clear_recheck(c);
        }
        started[i] = ci[i].start_request || auto_start;
        staged[i] = next_state(c, &ci[i], auto_start, conns[1 - i].state == ST_CHARGING,
                               has_room, tripped);
        settle_auto_pending(c, &ci[i], staged[i], tripped);
    }
    const int later = (staged[0] == ST_READY && staged[1] == ST_READY) ? pick_later(started) : -1;
    for (int i = 0; i < CONNECTORS; i++) {
        if (staged[i] != ST_READY) {
            next[i] = staged[i];
        } else if (i == later || staged[1 - i] == ST_CHARGING) {
            next[i] = join(&conns[i]);
        } else {
            next[i] = ST_CHARGING;
        }
    }
    const int32_t offer_da = common_offer_da(ci, next, room_da);
    for (int i = 0; i < CONNECTORS; i++) {
        conn_t *c = &conns[i];
        if (c->state == ST_CHARGING && next[i] == ST_CHARGING && offer_da < c->offer_da) {
            lowered_age = 0;
        }
        c->state = next[i];
        if (next[i] == ST_DONE) {
            c->was_full = 1;
        } else if (next[i] == ST_EMPTY || next[i] == ST_CHARGING) {
            c->was_full = 0;
        }
        if (next[i] == ST_CHARGING) {
            c->auto_pending = 0;
            c->charged = 1;
            c->lock = 1;
        } else if (next[i] <= ST_DONE || next[i] == ST_SCHED_WAIT) {
            c->charged = 0;
        }
        if (next[i] <= ST_DONE || next[i] == ST_SCHED_WAIT) {
            c->stagger_left = 0;
            c->cut_in_left = 0;
        }
        c->offer_da = (next[i] == ST_CHARGING) ? offer_da : 0;
        lamp[i] = (next[i] > ST_WAITING || (next[i] == ST_PLUGGED && c->lock)) ? LAMP_WAIT
                                                                             : (int32_t)next[i];
    }
    out->relay_a = (conns[0].state == ST_CHARGING);
    out->offer_a_da = conns[0].offer_da;
    out->lamp_a = lamp[0];
    out->relay_b = (conns[1].state == ST_CHARGING);
    out->offer_b_da = conns[1].offer_da;
    out->lamp_b = lamp[1];
    out->card_msg = card_msg;
    out->lock_a = conns[0].lock;
    out->user_a = conns[0].user;
    out->lock_b = conns[1].lock;
    out->user_b = conns[1].user;
}

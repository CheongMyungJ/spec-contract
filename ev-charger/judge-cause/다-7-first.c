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
#define SOLAR_MAX_DA 500
#define SOLAR_MIN_DA 60
#define SOLAR_PAIR_DA 120
#define BOOST_CYCLES 6000
#define SOLAR_CYCLES 600
#define TEMP_MIN_DC (-400)
#define TEMP_MAX_DC 1500
#define TEMP_FAULT_DC 900
#define TEMP_HOT_DC 800
#define TEMP_COOL_DC 750
#define HEALTHY_CYCLES 600
#define FAULTS_MAX 3
#define DERATE_MIN_DA 60
enum { CAR_NONE = 0, CAR_NOT_READY = 1, CAR_REQUEST = 2, CAR_FULL = 3 };
enum { LAMP_WAIT = 4 };
enum { MSG_NONE = 0, MSG_ACCEPTED = 1, MSG_REJECTED = 2 };
enum { FAULT_NONE = 0, FAULT_LEAK = 1, FAULT_HEAT = 2 };
typedef enum {
    ST_EMPTY = 0,
    ST_PLUGGED = 1,
    ST_CHARGING = 2,
    ST_DONE = 3,
    ST_WAITING = 4,
    ST_SCHED_WAIT,
    ST_RESTING,
    ST_JOINING,
    ST_FAULT_HOLD,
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
    int32_t leak;
    int32_t temp_dc;
    int32_t solar_on;
    window_t window;
    int solar;
    int solar_short;
    int home_room;
    int has_room;
    int reset_done;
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
    int32_t from_rest;
    int32_t room_cycles;
    int32_t solar_cycles;
    int32_t solar_rest;
    int32_t boost_cycles;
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
    int32_t fault;
    int32_t need_reset;
    int32_t fault_count;
    int32_t healthy_cycles;
    int32_t owner_guard;
    int32_t hot;
    int32_t derate_da;
    int32_t restoring;
} conn_t;
static conn_t conns[CONNECTORS];
static int32_t last_load_da;
static int32_t bad_load_cycles;
static int32_t lowered_age;
static int32_t prev_reset;
static int32_t prev_card;
static int32_t pending_card;
static int32_t pending_left;
static int32_t earlier_card;
static int32_t earlier_left;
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
    prev_reset = 1;
    prev_card = 0;
    pending_card = 0;
    pending_left = 0;
    earlier_card = 0;
    earlier_left = 0;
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
    return c->state == ST_RESTING ||
           ((c->state == ST_JOINING || c->state == ST_FAULT_HOLD) && c->from_rest);
}
static int is_active(state_t s)
{
    return s == ST_CHARGING || s == ST_WAITING || s == ST_RESTING || s == ST_JOINING ||
           s == ST_FAULT_HOLD;
}
static int is_ended(state_t s)
{
    return s == ST_EMPTY || s == ST_PLUGGED || s == ST_DONE || s == ST_SCHED_WAIT;
}
static void update_fault(conn_t *c, conn_in_t *ci, int reset_pressed)
{
    const int temp_ok = ci->temp_dc >= TEMP_MIN_DC && ci->temp_dc <= TEMP_MAX_DC;
    const int cause = (ci->leak != 0) ? FAULT_LEAK
                      : (!temp_ok || ci->temp_dc > TEMP_FAULT_DC) ? FAULT_HEAT
                                                                  : FAULT_NONE;
    if (is_absent(ci)) {
        c->fault_count = 0;
    }
    if (cause != FAULT_NONE) {
        if (c->fault == FAULT_NONE && c->state == ST_CHARGING && !is_absent(ci)) {
            c->fault_count++;
            if (c->fault_count >= FAULTS_MAX) {
                c->need_reset = 1;
            }
        }
        c->fault = cause;
        c->healthy_cycles = 0;
    } else if (c->need_reset) {
        if (reset_pressed) {
            c->fault = FAULT_NONE;
            c->need_reset = 0;
            c->fault_count = 0;
            ci->reset_done = 1;
        }
    } else if (c->fault != FAULT_NONE) {
        if (c->healthy_cycles >= HEALTHY_CYCLES) {
            c->fault = FAULT_NONE;
        } else {
            c->healthy_cycles++;
        }
    }
    if (c->fault != FAULT_NONE && c->lock) {
        c->lock = 0;
        if (is_active(c->state) || c->auto_pending) {
            c->owner_guard = 1;
        }
    }
    if (temp_ok && ci->temp_dc > TEMP_HOT_DC) {
        c->hot = 1;
    } else if (temp_ok && ci->temp_dc < TEMP_COOL_DC) {
        c->hot = 0;
    }
}
static void update_faults(int32_t reset_btn, conn_in_t ci[CONNECTORS])
{
    const int32_t reset = (reset_btn == 1);
    for (int i = 0; i < CONNECTORS; i++) {
        update_fault(&conns[i], &ci[i], reset && !prev_reset);
    }
    prev_reset = reset;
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
    if (earlier_left > 0) {
        earlier_left--;
    }
    if (earlier_left == 0) {
        earlier_card = 0;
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
    const int suspended = c->state == ST_SCHED_WAIT && c->lock && c->auto_pending;
    const int held_by_fault = (c->fault != FAULT_NONE && c->auto_pending) || c->owner_guard;
    if (is_active(c->state) || suspended || held_by_fault) {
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
    if (pending_card != card) {
        earlier_card = pending_card;
        earlier_left = pending_left;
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
    ci->stop = (ci->stop_btn != 0 && !c->lock && !c->owner_guard);
    const int32_t start_valid = (ci->start_btn == 1 && !ci->stop);
    ci->start_request = (start_valid && !c->prev_start_valid);
    c->prev_start_valid = start_valid;
}
static int is_startable(const conn_in_t *ci)
{
    return (ci->car == CAR_NOT_READY || ci->car == CAR_REQUEST) && !is_cable_bad(ci);
}
static int is_claiming(const conn_t *c, const conn_in_t *ci)
{
    return ci->start_request && c->user == 0 && is_startable(ci);
}
static int pick_card_owner(const conn_in_t ci[CONNECTORS])
{
    int target = -1;
    int targets = 0;
    for (int i = 0; i < CONNECTORS; i++) {
        if (is_claiming(&conns[i], &ci[i])) {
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
    if (pending_card != 0 && earlier_card != 0 &&
        is_claiming(&conns[0], &ci[0]) && is_claiming(&conns[1], &ci[1])) {
        conns[0].user = earlier_card;
        ci[0].authorized = 1;
        earlier_card = 0;
        earlier_left = 0;
    }
    const int owner = (pending_card != 0) ? pick_card_owner(ci) : -1;
    if (owner >= 0) {
        conns[owner].user = pending_card;
        ci[owner].authorized = 1;
        pending_card = 0;
        pending_left = 0;
        earlier_card = 0;
        earlier_left = 0;
    }
}
static void check_recheck(conn_t *c, conn_in_t *ci)
{
    if (c->recheck && ci->start_request) {
        if (c->fault == FAULT_NONE && c->recheck_left > 0 && is_startable(ci)) {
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
    const int reset_involved = (c->need_reset || ci->reset_done);
    if (reset_involved || ci->window == WINDOW_OUT) {
        c->auto_pending = 0;
    } else if (is_absent(ci)) {
        c->auto_pending = 1;
    } else if (ci->stop || ci->card_end) {
        c->auto_pending = 0;
    } else if (entering) {
        c->auto_pending = !c->skip_next;
    }
    if (ci->authorized && ci->window != WINDOW_OUT && !reset_involved) {
        c->auto_pending = 1;
    }
    if (entering) {
        c->skip_next = 0;
    }
    if (ci->window != WINDOW_UNKNOWN) {
        c->last_window = ci->window;
    }
}
static int is_schedule_dropped(const conn_t *c, const conn_in_t *ci)
{
    return c->user != 0 && ci->sched_on == 0 && c->state == ST_SCHED_WAIT && !c->owner_stopped &&
           ((c->last_window == WINDOW_OUT) ? !c->skip_next : c->auto_pending);
}
static int is_auto_start(const conn_t *c, const conn_in_t *ci)
{
    if (c->user == 0 || c->fault != FAULT_NONE || ci->reset_done) {
        return 0;
    }
    if (ci->sched_on == 0) {
        return is_schedule_dropped(c, ci);
    }
    return c->auto_pending && is_ended(c->state);
}
static int is_cancelled(const conn_t *c, const conn_in_t *ci)
{
    return c->fault == FAULT_NONE && c->state != ST_FAULT_HOLD && is_in_rest(c) && c->charged &&
           ci->start_request;
}
static void settle_auto_pending(conn_t *c, const conn_in_t *ci, state_t staged, int tripped)
{
    const int cancelled = is_cancelled(c, ci);
    if (staged == ST_SCHED_WAIT) {
        if (ci->window == WINDOW_UNKNOWN && is_active(c->state)) {
            const int ended_too = ci->stop || ci->card_end || is_cable_bad(ci) || cancelled ||
                                  c->need_reset ||
                                  (c->state == ST_CHARGING && (ci->car != CAR_REQUEST || tripped));
            c->auto_pending = !ended_too;
        }
    } else if (staged == ST_PLUGGED && cancelled && !is_cable_bad(ci)) {
        c->auto_pending = 0;
    }
}
static int32_t share_da_of(const conn_in_t ci[CONNECTORS], const int sharing[CONNECTORS],
                           int32_t room_da, int32_t spare_da)
{
    const int sharers = sharing[0] + sharing[1];
    int solar_sharers = 0;
    int32_t share_da = (sharers == CONNECTORS) ? room_da / 2 : room_da;
    for (int i = 0; i < CONNECTORS; i++) {
        if (sharing[i]) {
            share_da = min_da(share_da, ci[i].cable_da);
            solar_sharers += ci[i].solar;
        }
    }
    if (solar_sharers > 0) {
        share_da = min_da(share_da, max_i32(spare_da / solar_sharers, SOLAR_MIN_DA));
    }
    return share_da;
}
static int32_t solar_pair_need_da(int32_t room_da)
{
    return max_i32(min_da(SOLAR_PAIR_DA, room_da), SOLAR_MIN_DA);
}
static void judge_solar(conn_in_t ci[CONNECTORS], int32_t room_da, int32_t spare_da)
{
    int rear = -1;
    for (int i = 0; i < CONNECTORS; i++) {
        ci[i].solar = (ci[i].solar_on != 0 && !(ci[i].sched_on != 0 && ci[i].window == WINDOW_IN));
    }
    if (ci[0].solar && ci[1].solar) {
        if (conns[0].state == ST_CHARGING) {
            rear = 1;
        } else if (conns[1].state == ST_CHARGING) {
            rear = 0;
        }
    }
    for (int i = 0; i < CONNECTORS; i++) {
        const int32_t need_da = (i == rear) ? solar_pair_need_da(room_da) : SOLAR_MIN_DA;
        const int boost = (conns[i].state == ST_CHARGING && conns[i].boost_cycles < BOOST_CYCLES);
        ci[i].solar_short = (ci[i].solar && spare_da < need_da);
        ci[i].home_room = (room_da >= ROOM_MIN_DA);
        ci[i].has_room = (ci[i].home_room && (!ci[i].solar_short || boost));
    }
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
static int32_t continued_da(const conn_t *c, int32_t share_da)
{
    return min_da(share_da, c->offer_da + RAMP_DA);
}
static int32_t derate_limit_da(const conn_t *c, int32_t base_da)
{
    if (!c->hot) {
        return 0;
    }
    return (c->derate_da > 0) ? c->derate_da : max_i32(base_da / 2, DERATE_MIN_DA);
}
static int32_t apply_limit_da(int32_t value_da, int32_t limit_da)
{
    return (limit_da > 0) ? min_da(value_da, limit_da) : value_da;
}
static int instant_trip_armed(const conn_in_t ci[CONNECTORS], int32_t room_da, int32_t spare_da)
{
    static const int both[CONNECTORS] = { 1, 1 };
    const int32_t share_da = share_da_of(ci, both, room_da, spare_da);
    int32_t meas_sum_da = 0;
    if (lowered_age <= LOWERED_CYCLES) {
        return 0;
    }
    for (int i = 0; i < CONNECTORS; i++) {
        const conn_t *c = &conns[i];
        state_t ignored;
        if (c->state != ST_CHARGING || ci[i].car != CAR_REQUEST || c->fault != FAULT_NONE ||
            ends_anyway(c, &ci[i], &ignored)) {
            return 0;
        }
        if (apply_limit_da(continued_da(c, share_da), derate_limit_da(c, c->offer_da)) < c->offer_da) {
            return 0;
        }
        if (ci[i].meas_da > 0) {
            meas_sum_da += min_da(ci[i].meas_da, MEAS_MAX_DA);
        }
    }
    return meas_sum_da > room_da;
}
static state_t begin_rest(conn_t *c, int solar_rest, int solar_short)
{
    c->stagger_left = 0;
    c->room_cycles = 0;
    c->solar_cycles = solar_short ? 0 : SOLAR_CYCLES;
    c->solar_rest = solar_rest;
    c->long_rest = 0;
    if (!solar_rest) {
        c->long_rest = (c->older_rest_age <= REST_WINDOW_CYCLES);
        c->older_rest_age = c->rest_age;
        c->rest_age = 0;
    }
    return ST_RESTING;
}
static state_t ready_or_rest(conn_t *c, const conn_in_t *ci)
{
    return ci->has_room ? ST_READY : begin_rest(c, ci->home_room, ci->solar_short);
}
static void count_room(conn_t *c, const conn_in_t *ci)
{
    if (!ci->home_room) {
        c->room_cycles = 0;
    } else if (c->room_cycles < ROOM_CYCLES) {
        c->room_cycles++;
    }
    if (ci->solar_short) {
        c->solar_cycles = 0;
    } else if (c->solar_cycles < SOLAR_CYCLES) {
        c->solar_cycles++;
    }
}
static int can_resume(const conn_t *c, const conn_in_t *ci)
{
    if (c->solar_rest && !ci->solar) {
        return ci->home_room;
    }
    return c->room_cycles >= ROOM_CYCLES &&
           (!c->long_rest || c->rest_age >= LONG_REST_CYCLES) &&
           (!ci->solar || c->solar_cycles >= SOLAR_CYCLES);
}
static state_t next_in_fault(conn_t *c, const conn_in_t *ci)
{
    if (c->need_reset) {
        return ST_PLUGGED;
    }
    if (is_active(c->state)) {
        c->from_rest = is_in_rest(c);
        if (c->from_rest) {
            count_room(c, ci);
        }
        return ST_FAULT_HOLD;
    }
    if (is_schedule_dropped(c, ci)) {
        clear_recheck(c);
        c->from_rest = 0;
        return ST_FAULT_HOLD;
    }
    return ST_PLUGGED;
}
static state_t next_state(conn_t *c, const conn_in_t *ci, int auto_start, int other_charging,
                          int tripped)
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
    }
    if (c->fault != FAULT_NONE) {
        return next_in_fault(c, ci);
    }
    if (c->state == ST_CHARGING) {
        return ci->has_room ? ST_CHARGING : begin_rest(c, ci->home_room, ci->solar_short);
    }
    if (is_in_rest(c)) {
        if (is_cancelled(c, ci)) {
            return ST_PLUGGED;
        }
        count_room(c, ci);
        const int resumable = (c->state == ST_JOINING) ? ci->has_room : can_resume(c, ci);
        return (requesting && resumable) ? ST_READY : ST_RESTING;
    }
    if (c->state == ST_JOINING || c->state == ST_FAULT_HOLD) {
        if (!requesting) {
            c->wait_cycles = 0;
            return ST_WAITING;
        }
        return ready_or_rest(c, ci);
    }
    if (ci->start_request || auto_start) {
        c->cut_in_left = (c->was_full && other_charging) ? CUT_IN_CYCLES : 0;
        if (requesting) {
            return ready_or_rest(c, ci);
        }
        c->wait_cycles = 0;
        return ST_WAITING;
    }
    if (c->state == ST_WAITING) {
        if (c->wait_cycles < WAIT_CYCLES) {
            c->wait_cycles++;
        }
        if (requesting) {
            return ready_or_rest(c, ci);
        }
        return (c->wait_cycles >= WAIT_CYCLES && !(ci->sched_on != 0 && c->auto_pending))
                   ? ST_PLUGGED : ST_WAITING;
    }
    return ST_PLUGGED;
}
static int pick_later(const int started[CONNECTORS])
{
    if (is_in_rest(&conns[0]) && conns[0].state != ST_JOINING &&
        is_in_rest(&conns[1]) && conns[1].state != ST_JOINING) {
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
        c->from_rest = is_in_rest(c);
    }
    return (c->join_left <= 0) ? ST_CHARGING : ST_JOINING;
}
static void update_derating(conn_t *c, state_t next)
{
    if (next != ST_CHARGING) {
        c->restoring = 0;
    }
    if (is_ended(next)) {
        c->derate_da = 0;
    } else if (!c->hot && c->derate_da > 0) {
        c->derate_da = 0;
        c->restoring = (c->state == ST_CHARGING && next == ST_CHARGING);
    }
}
static void set_offers(const conn_in_t ci[CONNECTORS], const state_t next[CONNECTORS],
                       int32_t room_da, int32_t spare_da)
{
    int sharing[CONNECTORS];
    int continued[CONNECTORS];
    int32_t offer_da[CONNECTORS];
    for (int i = 0; i < CONNECTORS; i++) {
        sharing[i] = (next[i] == ST_CHARGING ||
                      (next[i] == ST_JOINING && conns[i].join_left <= JOIN_CYCLES));
    }
    const int32_t share_da = share_da_of(ci, sharing, room_da, spare_da);
    for (int i = 0; i < CONNECTORS; i++) {
        conn_t *c = &conns[i];
        continued[i] = (c->state == ST_CHARGING && next[i] == ST_CHARGING);
        update_derating(c, next[i]);
        if (continued[i]) {
            c->derate_da = derate_limit_da(c, c->offer_da);
            if (c->derate_da > 0) {
                c->restoring = 0;
            }
        }
    }
    for (int i = 0; i < CONNECTORS; i++) {
        conn_t *c = &conns[i];
        const conn_t *other = &conns[1 - i];
        int32_t value_da = share_da;
        if (next[i] != ST_CHARGING) {
            offer_da[i] = 0;
            continue;
        }
        if (continued[i]) {
            value_da = continued_da(c, share_da);
        } else {
            if (continued[1 - i] && other->derate_da == 0 && !other->restoring) {
                value_da = continued_da(other, share_da);
            }
            c->derate_da = derate_limit_da(c, value_da);
        }
        offer_da[i] = apply_limit_da(value_da, c->derate_da);
        if (continued[i] && offer_da[i] < c->offer_da) {
            lowered_age = 0;
        }
    }
    for (int i = 0; i < CONNECTORS; i++) {
        if (offer_da[i] == share_da || offer_da[i] == offer_da[1 - i]) {
            conns[i].restoring = 0;
        }
    }
    for (int i = 0; i < CONNECTORS; i++) {
        conns[i].offer_da = offer_da[i];
    }
}
static int32_t lamp_of(const conn_t *c)
{
    if (c->fault != FAULT_NONE) {
        return (c->state == ST_EMPTY || c->state == ST_DONE) ? (int32_t)c->state : ST_PLUGGED;
    }
    if (c->state > ST_WAITING || (c->state == ST_PLUGGED && c->lock)) {
        return LAMP_WAIT;
    }
    return (int32_t)c->state;
}
void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    conn_in_t ci[CONNECTORS] = {
        { .car = in->car_a, .start_btn = in->start_btn_a, .stop_btn = in->stop_btn_a,
          .cable_da = in->cable_a_da, .meas_da = in->meas_a_da, .sched_on = in->sched_on_a,
          .leak = in->leak_a, .temp_dc = in->temp_a_dc, .solar_on = in->solar_on_a,
          .window = judge_window(in->clock_min, in->sched_start_a_min, in->sched_end_a_min) },
        { .car = in->car_b, .start_btn = in->start_btn_b, .stop_btn = in->stop_btn_b,
          .cable_da = in->cable_b_da, .meas_da = in->meas_b_da, .sched_on = in->sched_on_b,
          .leak = in->leak_b, .temp_dc = in->temp_b_dc, .solar_on = in->solar_on_b,
          .window = judge_window(in->clock_min, in->sched_start_b_min, in->sched_end_b_min) }
    };
    const int32_t room_da = update_room_da(in);
    const int32_t spare_da = (in->solar_spare_da >= 0 && in->solar_spare_da <= SOLAR_MAX_DA)
                                 ? in->solar_spare_da : 0;
    int started[CONNECTORS];
    state_t staged[CONNECTORS];
    state_t next[CONNECTORS];
    if (lowered_age <= LOWERED_CYCLES) {
        lowered_age++;
    }
    update_faults(in->reset_btn, ci);
    expire_cards(ci);
    update_card_reader(in->card_id, ci);
    for (int i = 0; i < CONNECTORS; i++) {
        read_buttons(&conns[i], &ci[i]);
    }
    authorize(ci);
    for (int i = 0; i < CONNECTORS; i++) {
        check_recheck(&conns[i], &ci[i]);
    }
    judge_solar(ci, room_da, spare_da);
    const int armed = instant_trip_armed(ci, room_da, spare_da);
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
                               tripped);
        settle_auto_pending(c, &ci[i], staged[i], tripped);
    }
    if (staged[0] == ST_READY && staged[1] == ST_READY && ci[0].solar && ci[1].solar &&
        spare_da < solar_pair_need_da(room_da)) {
        staged[1] = is_in_rest(&conns[1]) ? ST_RESTING : begin_rest(&conns[1], 1, 1);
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
    set_offers(ci, next, room_da, spare_da);
    for (int i = 0; i < CONNECTORS; i++) {
        conn_t *c = &conns[i];
        c->state = next[i];
        if (next[i] == ST_DONE) {
            c->was_full = 1;
        } else if (next[i] == ST_EMPTY || next[i] == ST_CHARGING) {
            c->was_full = 0;
        }
        if (next[i] == ST_CHARGING) {
            c->auto_pending = 0;
            c->charged = 1;
            if (ci[i].solar_short) {
                c->boost_cycles++;
            }
            c->lock = 1;
        } else if (is_ended(next[i])) {
            c->charged = 0;
            c->boost_cycles = 0;
        }
        if (next[i] == ST_CHARGING || is_ended(next[i])) {
            c->stagger_left = 0;
            c->cut_in_left = 0;
        }
        if (c->lock || c->user == 0 || (is_ended(next[i]) && !c->auto_pending)) {
            c->owner_guard = 0;
        }
    }
    out->relay_a = (conns[0].state == ST_CHARGING);
    out->offer_a_da = conns[0].offer_da;
    out->lamp_a = lamp_of(&conns[0]);
    out->relay_b = (conns[1].state == ST_CHARGING);
    out->offer_b_da = conns[1].offer_da;
    out->lamp_b = lamp_of(&conns[1]);
    out->card_msg = card_msg;
    out->lock_a = conns[0].lock;
    out->user_a = conns[0].user;
    out->lock_b = conns[1].lock;
    out->user_b = conns[1].user;
    out->fault_a = conns[0].fault;
    out->need_reset_a = conns[0].need_reset;
    out->fault_b = conns[1].fault;
    out->need_reset_b = conns[1].need_reset;
}

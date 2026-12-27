#include "controller.h"
#define CONNECTORS 2
#define CAR_NOT_READY 1
#define CAR_REQUEST 2
#define CAR_FULL 3
#define LAMP_OFF 0
#define LAMP_PLUGGED 1
#define LAMP_CHARGING 2
#define LAMP_DONE 3
#define LAMP_WAITING 4
#define CABLE_MIN_DA 60
#define SPARE_MIN_DA 60
#define OFFER_MAX_DA 320
#define OVER_MARGIN_DA 10
#define OVER_ALLOWED 51
#define WAIT_MAX_TICKS 600
#define JOIN_TICKS 10
#define RESUME_GAP_TICKS 100
#define START_GAP_TICKS 300
#define YIELD_TICKS 6000
#define LOWERED_TICKS 50
#define LIMIT_MIN_DA 100
#define LIMIT_MAX_DA 1000
#define LIMIT_DEFAULT_DA 200
#define LOAD_MAX_DA 1000
#define LOAD_HOLD_TICKS 600
#define RESUME_COUNT 101
#define PAUSE_WINDOW_TICKS 36000
#define PAUSE_LONG_TICKS 3000
#define SHARE_STEP_DA 1
#define CARD_MAX 50
#define CARD_TICKS 6000
#define MSG_TICKS 30
#define MSG_NONE 0
#define MSG_ACCEPTED 1
#define MSG_REJECTED 2
#define FAULT_NONE 0
#define FAULT_LEAK 1
#define FAULT_HOT 2
#define TEMP_FAULT_DC 900
#define TEMP_HOT_DC 800
#define TEMP_COOL_DC 750
#define TEMP_MIN_DC (-400)
#define FAULT_CLEAR_COUNT 601
#define FAULT_MAX 3
#define HOT_CAP_MIN_DA 60
#define SUN_MIN_DA 60
#define SUN_MAX_DA 500
#define SUN_COUNT 601
#define BOOST_TICKS 6000
#define EXPIRE_TICKS 864000
#define DAY_MIN 1440
typedef enum {
    ST_NONE,
    ST_WAIT,
    ST_TURN,
    ST_JOIN,
    ST_CHARGE,
    ST_PAUSE,
    ST_HOPE
} state_t;
typedef enum {
    SCHED_OFF,
    SCHED_INSIDE,
    SCHED_AHEAD,
    SCHED_NEVER
} sched_t;
typedef struct {
    int32_t car;
    int start;
    int stop;
    int32_t cable_da;
    int32_t meas_da;
    int32_t clock_min;
    int32_t sched_on;
    int32_t sched_start_min;
    int32_t sched_end_min;
    int leak;
    int32_t temp_dc;
    int solar_on;
} conn_in_t;
typedef struct {
    state_t state;
    int prev_start;
    int prev_stop;
    int32_t wait_ticks;
    int32_t join_ticks;
    int32_t gap_left;
    int was_full;
    int32_t yield_left;
    int32_t over_count;
    int32_t lowered_age;
    int32_t resume_count;
    int32_t pause_age;
    int32_t pause_age2;
    int pause_long;
    int32_t offer_da;
    int skip;
    int sched_waiting;
    int released;
    int was_inside;
    int32_t was_start_min;
    int32_t was_end_min;
    int32_t user;
    int confirmed;
    int32_t auth_age;
    int auth_changed;
    int locked;
    int ending;
    int need_card;
    int need_ahead;
    int retapped;
    int32_t retap_age;
    int32_t fault;
    int32_t fault_count;
    int32_t clear_count;
    int need_reset;
    int reset_done;
    int ignore_start;
    int need_start;
    int start_ahead;
    int hot;
    int32_t hot_cap_da;
    int32_t tap_age;
    int charged;
    int expired;
    int solar;
    int sun_rest;
    int boosting;
    int32_t boost_ticks;
} conn_t;
static conn_t s_conn[CONNECTORS];
static int32_t s_home_count;
static int32_t s_share_da;
static int s_load_known;
static int32_t s_load_da;
static int32_t s_load_age;
static int s_card_known;
static int32_t s_prev_card;
static int32_t s_pending;
static int32_t s_pending_age;
static int s_prev_reset;
static int32_t s_sun_alone;
static int32_t s_sun_both;
static int32_t s_msg;
static int32_t s_msg_age;
static void forget_pauses(conn_t *c)
{
    c->pause_age = PAUSE_WINDOW_TICKS + 1;
    c->pause_age2 = PAUSE_WINDOW_TICKS + 1;
}
static void forget_card(conn_t *c)
{
    c->user = 0;
    c->confirmed = 0;
    c->auth_age = 0;
    c->need_card = 0;
    c->need_ahead = 0;
    c->retapped = 0;
    c->retap_age = 0;
    c->tap_age = 0;
    c->charged = 0;
}
void ctrl_init(void)
{
    int i;
    for (i = 0; i < CONNECTORS; i++) {
        conn_t *c = &s_conn[i];
        c->state = ST_NONE;
        c->prev_start = 1;
        c->prev_stop = 1;
        c->wait_ticks = 0;
        c->join_ticks = 0;
        c->gap_left = 0;
        c->was_full = 0;
        c->yield_left = 0;
        c->over_count = 0;
        c->lowered_age = LOWERED_TICKS + 1;
        c->resume_count = 0;
        forget_pauses(c);
        c->pause_long = 0;
        c->offer_da = 0;
        c->skip = 0;
        c->sched_waiting = 0;
        c->released = 0;
        c->was_inside = 0;
        c->was_start_min = 0;
        c->was_end_min = 0;
        forget_card(c);
        c->auth_changed = 0;
        c->locked = 0;
        c->ending = 0;
        c->fault = FAULT_NONE;
        c->fault_count = 0;
        c->clear_count = 0;
        c->need_reset = 0;
        c->reset_done = 0;
        c->ignore_start = 0;
        c->need_start = 0;
        c->start_ahead = 0;
        c->hot = 0;
        c->hot_cap_da = 0;
        c->expired = 0;
        c->solar = 0;
        c->sun_rest = 0;
        c->boosting = 0;
        c->boost_ticks = 0;
    }
    s_prev_reset = 1;
    s_sun_alone = 0;
    s_sun_both = 0;
    s_home_count = 0;
    s_share_da = 0;
    s_load_known = 0;
    s_load_da = 0;
    s_load_age = 0;
    s_card_known = 0;
    s_prev_card = 0;
    s_pending = 0;
    s_pending_age = 0;
    s_msg = MSG_NONE;
    s_msg_age = 0;
}
static int32_t min32(int32_t a, int32_t b)
{
    return (a < b) ? a : b;
}
static void count_down(int32_t *left)
{
    if (*left > 0) {
        (*left)--;
    }
}
static void age(int32_t *ticks, int32_t limit)
{
    if (*ticks <= limit) {
        (*ticks)++;
    }
}
static int is_plugged(int32_t car)
{
    return car >= CAR_NOT_READY && car <= CAR_FULL;
}
static int start_edge(const conn_t *c, const conn_in_t *in)
{
    return in->start && !c->prev_start && !c->ignore_start;
}
static int start_pressed(const conn_t *c, const conn_in_t *in)
{
    return start_edge(c, in) && !in->stop;
}
static int32_t hot_cap_of(int32_t offer_da)
{
    const int32_t half = offer_da / 2;
    return (half < HOT_CAP_MIN_DA) ? HOT_CAP_MIN_DA : half;
}
static void update_fault(conn_t *c, const conn_in_t *in, int reset_pressed)
{
    const int plugged = is_plugged(in->car);
    const int charging = (c->state == ST_CHARGE);
    const int was_faulty = (c->fault != FAULT_NONE);
    const int too_hot = in->temp_dc > TEMP_FAULT_DC || in->temp_dc < TEMP_MIN_DC;
    c->reset_done = 0;
    if (!plugged) {
        c->fault_count = 0;
    }
    if (in->leak || too_hot) {
        c->fault = in->leak ? FAULT_LEAK : FAULT_HOT;
        c->clear_count = 0;
        if (!was_faulty && charging && plugged) {
            c->fault_count++;
            if (c->fault_count >= FAULT_MAX) {
                c->need_reset = 1;
            }
        }
    } else if (c->need_reset) {
        if (reset_pressed) {
            c->fault = FAULT_NONE;
            c->fault_count = 0;
            c->need_reset = 0;
            c->reset_done = 1;
        }
    } else if (was_faulty) {
        c->clear_count++;
        if (c->clear_count >= FAULT_CLEAR_COUNT) {
            c->fault = FAULT_NONE;
        }
    }
    c->ignore_start = was_faulty || c->fault != FAULT_NONE;
    if (in->temp_dc > TEMP_HOT_DC) {
        if (!c->hot && charging) {
            c->hot_cap_da = hot_cap_of(c->offer_da);
        }
        c->hot = 1;
    } else if (in->temp_dc < TEMP_COOL_DC && in->temp_dc >= TEMP_MIN_DC) {
        c->hot = 0;
        c->hot_cap_da = 0;
    }
    if (!plugged) {
        c->hot_cap_da = 0;
    }
}
static int32_t update_spare(const ctrl_in_t *in)
{
    int32_t limit = in->home_limit_da;
    if (limit < LIMIT_MIN_DA || limit > LIMIT_MAX_DA) {
        limit = LIMIT_DEFAULT_DA;
    }
    if (in->home_load_da >= 0 && in->home_load_da <= LOAD_MAX_DA) {
        s_load_known = 1;
        s_load_da = in->home_load_da;
        s_load_age = 0;
    } else if (s_load_known) {
        s_load_age++;
        if (s_load_age > LOAD_HOLD_TICKS) {
            s_load_known = 0;
        }
    }
    return s_load_known ? limit - s_load_da : 0;
}
static int over_too_long(int32_t *count, int over)
{
    if (!over) {
        *count = 0;
        return 0;
    }
    age(count, OVER_ALLOWED);
    return *count > OVER_ALLOWED;
}
static void find_trips(const conn_in_t in[], int32_t spare, int trip[])
{
    int charging = 0;
    int greedy = 0;
    int64_t meas_sum = 0;
    int over_home, home_late, i;
    for (i = 0; i < CONNECTORS; i++) {
        if (s_conn[i].state == ST_CHARGE) {
            charging++;
            meas_sum += in[i].meas_da;
            greedy += (in[i].meas_da > s_conn[i].offer_da);
        }
    }
    over_home = charging > 0 && s_load_known && meas_sum > spare;
    home_late = over_too_long(&s_home_count, over_home);
    if (home_late) {
        s_home_count = 0;
    }
    for (i = 0; i < CONNECTORS; i++) {
        conn_t *c = &s_conn[i];
        const int on = (c->state == ST_CHARGE);
        const int over_offer = on && in[i].meas_da > c->offer_da + OVER_MARGIN_DA;
        trip[i] = over_too_long(&c->over_count, over_offer);
        if (over_home && charging == CONNECTORS && over_offer && c->lowered_age > LOWERED_TICKS) {
            trip[i] = 1;
        }
        if (home_late && on && (greedy == 0 || in[i].meas_da > c->offer_da)) {
            trip[i] = 1;
        }
    }
}
static int resume_ready(conn_t *c, int32_t spare)
{
    if (c->state != ST_PAUSE || spare < SPARE_MIN_DA) {
        c->resume_count = 0;
    } else if (c->resume_count < RESUME_COUNT) {
        c->resume_count++;
    }
    return c->resume_count >= RESUME_COUNT &&
           (!c->pause_long || c->pause_age >= PAUSE_LONG_TICKS);
}
static int is_time(int32_t min)
{
    return min >= 0 && min < DAY_MIN;
}
static int in_window(int32_t now, int32_t start, int32_t end)
{
    return (start <= end) ? (now >= start && now < end) : (now >= start || now < end);
}
static sched_t sched_of(const conn_in_t *in)
{
    if (!in->sched_on) {
        return SCHED_OFF;
    }
    if (!is_time(in->clock_min) || !is_time(in->sched_start_min) || !is_time(in->sched_end_min) ||
        in->sched_start_min == in->sched_end_min) {
        return SCHED_NEVER;
    }
    return in_window(in->clock_min, in->sched_start_min, in->sched_end_min) ? SCHED_INSIDE : SCHED_AHEAD;
}
static int32_t sun_need_both(int32_t spare)
{
    return 2 * min32(SUN_MIN_DA, spare / CONNECTORS);
}
static int32_t update_sun(int32_t solar_spare_da, int32_t spare)
{
    const int32_t sun = (solar_spare_da >= 0 && solar_spare_da <= SUN_MAX_DA) ? solar_spare_da : 0;
    if (sun < SUN_MIN_DA) {
        s_sun_alone = 0;
    } else if (s_sun_alone < SUN_COUNT) {
        s_sun_alone++;
    }
    if (sun < SUN_MIN_DA || sun < sun_need_both(spare)) {
        s_sun_both = 0;
    } else if (s_sun_both < SUN_COUNT) {
        s_sun_both++;
    }
    return sun;
}
static int is_expired(const conn_t *c, const conn_t *other)
{
    const int waiting_sun = s_sun_alone < SUN_COUNT ||
                            (other->solar && other->state == ST_CHARGE && s_sun_both < SUN_COUNT);
    return c->user != 0 && c->tap_age > EXPIRE_TICKS && !c->charged &&
           c->state == ST_PAUSE && c->solar && waiting_sun;
}
static void use_retap(conn_t *c)
{
    if (c->retapped) {
        c->need_card = 0;
        c->retapped = 0;
        c->tap_age = c->retap_age;
    }
}
static void authorize(conn_t *c, int32_t card, int32_t ticks)
{
    c->user = card;
    c->confirmed = 0;
    c->auth_age = ticks;
    c->auth_changed = 1;
    c->tap_age = ticks;
    c->charged = 0;
}
static void owner_card(conn_t *c)
{
    if (!c->confirmed) {
        c->auth_age = 0;
        c->tap_age = 0;
    } else if (c->locked || c->state != ST_NONE) {
        c->ending = 1;
    } else if (c->need_card) {
        c->retapped = 1;
        c->retap_age = 0;
    }
}
static void registered_card(int32_t card, const conn_in_t in[])
{
    conn_t *temporary = 0;
    int temporaries = 0;
    int vacant = 0;
    int i;
    for (i = 0; i < CONNECTORS; i++) {
        conn_t *c = &s_conn[i];
        if (c->user == card) {
            owner_card(c);
            return;
        }
        if (c->user == 0) {
            vacant += is_plugged(in[i].car);
        } else if (!c->confirmed) {
            temporary = c;
            temporaries++;
        }
    }
    if (vacant == 0 && temporaries == 1) {
        authorize(temporary, card, 0);
        if (s_pending == card) {
            s_pending = 0;
        }
    } else {
        s_pending = card;
        s_pending_age = 0;
    }
}
static conn_t *pending_target(const conn_in_t in[], const sched_t sched[])
{
    conn_t *pressed = 0;
    conn_t *planned = 0;
    conn_t *only = 0;
    int vacant = 0;
    int i;
    for (i = CONNECTORS - 1; i >= 0; i--) {
        conn_t *c = &s_conn[i];
        if (c->user != 0 || !is_plugged(in[i].car)) {
            continue;
        }
        vacant++;
        only = c;
        if (start_pressed(c, &in[i])) {
            pressed = c;
        }
        if (sched[i] == SCHED_INSIDE && in[i].car != CAR_FULL) {
            planned = c;
        }
    }
    if (vacant == 1) {
        return only;
    }
    return pressed ? pressed : planned;
}
static void update_cards(int32_t card, const conn_in_t in[], const sched_t sched[])
{
    const int tapped = s_card_known && card != 0 && card != s_prev_card;
    int i;
    age(&s_msg_age, MSG_TICKS);
    age(&s_pending_age, CARD_TICKS);
    if (s_pending_age > CARD_TICKS) {
        s_pending = 0;
    }
    for (i = 0; i < CONNECTORS; i++) {
        conn_t *c = &s_conn[i];
        c->auth_changed = 0;
        c->ending = 0;
        c->expired = 0;
        age(&c->tap_age, EXPIRE_TICKS);
        age(&c->auth_age, CARD_TICKS);
        age(&c->retap_age, CARD_TICKS);
        if (!is_plugged(in[i].car)) {
            forget_card(c);
            c->locked = 0;
            c->need_start = 0;
        } else if (c->user != 0 && !c->confirmed && c->auth_age > CARD_TICKS) {
            forget_card(c);
        } else if (is_expired(c, &s_conn[1 - i])) {
            forget_card(c);
            c->expired = 1;
        }
        if (c->retap_age > CARD_TICKS) {
            c->retapped = 0;
        }
    }
    if (tapped) {
        const int registered = (card >= 1 && card <= CARD_MAX);
        s_msg = registered ? MSG_ACCEPTED : MSG_REJECTED;
        s_msg_age = 0;
        if (registered) {
            registered_card(card, in);
        }
    } else if (s_msg_age >= MSG_TICKS && card == 0) {
        s_msg = MSG_NONE;
    }
    s_card_known = 1;
    s_prev_card = card;
    if (s_pending != 0) {
        conn_t *target = pending_target(in, sched);
        if (target) {
            authorize(target, s_pending, s_pending_age);
            s_pending = 0;
        }
    }
    for (i = 0; i < CONNECTORS; i++) {
        conn_t *c = &s_conn[i];
        if (c->user != 0 && start_pressed(c, &in[i])) {
            c->confirmed = 1;
            c->need_start = 0;
            use_retap(c);
        }
        if (c->auth_changed) {
            c->need_start = 0;
        }
        if (c->reset_done && is_plugged(in[i].car)) {
            c->need_start = 1;
            c->start_ahead = 0;
        }
    }
}
static void update_skip(conn_t *c, const conn_in_t *in, sched_t sched)
{
    const int plugged = (in->car == CAR_NOT_READY || in->car == CAR_REQUEST);
    c->released = (sched == SCHED_OFF && c->sched_waiting && c->user != 0);
    if (sched == SCHED_OFF) {
        c->skip = 0;
    } else if (sched == SCHED_INSIDE) {
        if (!is_plugged(in->car) || c->auth_changed) {
            c->skip = 0;
        }
    } else if (sched == SCHED_AHEAD) {
        if (c->was_inside && !in_window(in->clock_min, c->was_start_min, c->was_end_min)) {
            c->skip = 0;
        }
        if (plugged && start_pressed(c, in)) {
            c->skip = 0;
        }
        if (plugged && c->user != 0 && in->stop && !c->prev_stop) {
            c->skip = 1;
        }
        if (c->need_card) {
            c->need_ahead = 1;
        }
        if (c->need_start) {
            c->start_ahead = 1;
        }
    }
    if (sched == SCHED_INSIDE || sched == SCHED_AHEAD) {
        c->was_inside = (sched == SCHED_INSIDE);
        c->was_start_min = in->sched_start_min;
        c->was_end_min = in->sched_end_min;
    }
    c->sched_waiting = (sched == SCHED_AHEAD && plugged && c->user != 0 &&
                        !c->need_card && !c->need_start && !c->skip);
}
static state_t finish(conn_t *c, sched_t sched)
{
    if (sched == SCHED_INSIDE) {
        c->skip = 1;
    }
    return ST_NONE;
}
static state_t begin(const conn_in_t *in)
{
    if (in->car == CAR_NOT_READY) {
        return ST_WAIT;
    }
    return (in->cable_da >= CABLE_MIN_DA) ? ST_HOPE : ST_NONE;
}
static state_t decide(conn_t *c, const conn_in_t *in, sched_t sched, int trip, int *accepted)
{
    const int charging = (c->state == ST_CHARGE);
    const int planned = sched == SCHED_INSIDE && !c->skip && (!c->need_card || c->need_ahead) &&
                        (!c->need_start || c->start_ahead);
    *accepted = 0;
    if (!is_plugged(in->car)) {
        return ST_NONE;
    }
    if (in->car == CAR_FULL) {
        return finish(c, sched);
    }
    if (sched == SCHED_AHEAD || sched == SCHED_NEVER) {
        return ST_NONE;
    }
    if (charging && in->car == CAR_NOT_READY) {
        return finish(c, sched);
    }
    if ((charging || c->state == ST_TURN || c->state == ST_JOIN || c->state == ST_PAUSE) &&
        in->cable_da < CABLE_MIN_DA) {
        return finish(c, sched);
    }
    if (trip) {
        return finish(c, sched);
    }
    if (c->ending) {
        if (c->state != ST_NONE) {
            c->need_card = 1;
            c->need_ahead = 0;
            c->retapped = 0;
        }
        return finish(c, sched);
    }
    if (c->reset_done) {
        return ST_NONE;
    }
    if (c->expired) {
        return ST_NONE;
    }
    if (charging) {
        return ST_HOPE;
    }
    if (c->state == ST_PAUSE) {
        if (start_edge(c, in)) {
            return finish(c, sched);
        }
        return (in->car == CAR_REQUEST) ? ST_HOPE : ST_PAUSE;
    }
    if (c->state == ST_TURN || c->state == ST_JOIN) {
        c->wait_ticks = 0;
        return (in->car == CAR_REQUEST) ? ST_HOPE : ST_WAIT;
    }
    if (c->user != 0 && !c->need_card && start_pressed(c, in)) {
        state_t next = begin(in);
        c->wait_ticks = 0;
        *accepted = (next != ST_NONE);
        if (next != ST_NONE) {
            c->skip = 0;
        }
        return next;
    }
    if (c->state == ST_WAIT && c->wait_ticks < WAIT_MAX_TICKS) {
        c->wait_ticks++;
        return begin(in);
    }
    if (c->user != 0 && (planned || c->released)) {
        const state_t next = begin(in);
        if (c->state == ST_NONE) {
            c->wait_ticks = 0;
            *accepted = (next != ST_NONE);
        }
        return next;
    }
    return ST_NONE;
}
static int32_t next_share(int32_t spare, int sharers, int continuing)
{
    const int32_t each = spare / sharers;
    if (continuing && each > s_share_da) {
        return s_share_da + SHARE_STEP_DA;
    }
    return each;
}
static int depends_on_sun(const conn_t *c, state_t next, int32_t spare)
{
    return c->solar && next == ST_HOPE && c->fault == FAULT_NONE && spare >= SPARE_MIN_DA;
}
static int sun_continues(const conn_t *c, state_t next, int32_t spare)
{
    return depends_on_sun(c, next, spare) && c->state == ST_CHARGE && !c->sun_rest;
}
static void judge_continuing(const state_t next[], int32_t spare, int32_t sun)
{
    int mine[CONNECTORS], left[CONNECTORS];
    int count = 0;
    int i;
    for (i = 0; i < CONNECTORS; i++) {
        conn_t *c = &s_conn[i];
        c->sun_rest = 0;
        c->boosting = 0;
        mine[i] = depends_on_sun(c, next[i], spare) && c->state == ST_CHARGE;
        left[i] = c->boost_ticks < BOOST_TICKS;
        count += mine[i];
    }
    if (sun >= SUN_MIN_DA) {
        if (count < CONNECTORS || sun >= sun_need_both(spare)) {
            return;
        }
        if (!left[0] || !left[1]) {
            s_conn[left[1] ? 0 : 1].sun_rest = 1;
            return;
        }
    }
    for (i = 0; i < CONNECTORS; i++) {
        s_conn[i].boosting = mine[i] && left[i];
        s_conn[i].sun_rest = mine[i] && !left[i];
    }
}
static int sun_ready(int me, const state_t next[], int32_t spare)
{
    const int shared = sun_continues(&s_conn[1 - me], next[1 - me], spare);
    return !s_conn[me].solar || (shared ? s_sun_both : s_sun_alone) >= SUN_COUNT;
}
static int can_attach(const conn_t *c, state_t next, int32_t spare, int32_t sun, int resume)
{
    return next == ST_HOPE && c->fault == FAULT_NONE && spare >= SPARE_MIN_DA && c->state != ST_CHARGE &&
           (!c->solar || sun >= SUN_MIN_DA) && (c->state != ST_PAUSE || resume);
}
static void take_turns(const state_t next[], const int accepted[], const int resume[],
                       int32_t spare, int32_t sun, int ahead[])
{
    conn_t *a = &s_conn[0];
    conn_t *b = &s_conn[1];
    const int a_can = can_attach(a, next[0], spare, sun, resume[0]);
    const int b_can = can_attach(b, next[1], spare, sun, resume[1]);
    int i;
    for (i = 0; i < CONNECTORS; i++) {
        const int other_charging = (next[1 - i] == ST_HOPE && s_conn[1 - i].state == ST_CHARGE &&
                                    s_conn[1 - i].fault == FAULT_NONE && !s_conn[1 - i].sun_rest);
        if (accepted[i]) {
            s_conn[i].gap_left = 0;
            s_conn[i].yield_left = (s_conn[i].was_full && other_charging) ? YIELD_TICKS : 0;
        }
        ahead[i] = other_charging && spare >= SPARE_MIN_DA;
    }
    if (accepted[0] && accepted[1]) {
        b->gap_left = START_GAP_TICKS;
    }
    if (a->state == ST_PAUSE && b->state == ST_PAUSE && a_can && b_can && a->yield_left > 0) {
        a->gap_left = RESUME_GAP_TICKS;
    } else if (a->state == ST_PAUSE && a_can &&
               b->state == ST_PAUSE && (next[1] == ST_PAUSE || next[1] == ST_HOPE)) {
        b->gap_left = RESUME_GAP_TICKS;
    }
    if (a_can && b_can) {
        if (a->gap_left > 0 || a->yield_left > 0) {
            ahead[0] = 1;
        } else if (b->gap_left > 0 || b->yield_left > 0) {
            ahead[1] = 1;
        }
    }
}
static void judge_attaching(const state_t next[], const int resume[], const int ahead[],
                            int32_t spare, int32_t sun)
{
    const int both_short = sun < sun_need_both(spare);
    int rivals = 0;
    int i;
    for (i = 0; i < CONNECTORS; i++) {
        conn_t *c = &s_conn[i];
        if (!depends_on_sun(c, next[i], spare) || c->state == ST_CHARGE) {
            continue;
        }
        c->sun_rest = sun < SUN_MIN_DA ||
                      (both_short && sun_continues(&s_conn[1 - i], next[1 - i], spare));
        rivals += can_attach(c, next[i], spare, sun, resume[i]);
    }
    if (rivals == CONNECTORS && both_short) {
        s_conn[ahead[0] ? 0 : 1].sun_rest = 1;
    }
}
static int32_t sun_cap(const int sharing[], int32_t sun)
{
    int count = 0;
    int i;
    for (i = 0; i < CONNECTORS; i++) {
        if (sharing[i] && s_conn[i].boosting) {
            return SUN_MIN_DA;
        }
        count += (sharing[i] && s_conn[i].solar);
    }
    return (count > 0) ? sun / count : OFFER_MAX_DA;
}
static int32_t capped(const conn_t *c, int32_t offer)
{
    return (c->hot_cap_da > 0) ? min32(offer, c->hot_cap_da) : offer;
}
static state_t settle(int me, const conn_in_t in[], int32_t spare, int32_t sun, int resume, int other_ahead)
{
    static const int both[CONNECTORS] = { 1, 1 };
    const conn_t *c = &s_conn[me];
    const int32_t left = (c->gap_left > c->yield_left) ? c->gap_left : c->yield_left;
    const state_t hold = (c->state == ST_PAUSE) ? ST_PAUSE : ST_TURN;
    int32_t other_offer;
    if (c->fault != FAULT_NONE) {
        return ST_PAUSE;
    }
    if (spare < SPARE_MIN_DA) {
        return ST_PAUSE;
    }
    if (c->sun_rest) {
        return ST_PAUSE;
    }
    if (c->state == ST_CHARGE) {
        return ST_CHARGE;
    }
    if (c->state == ST_PAUSE && !resume) {
        return ST_PAUSE;
    }
    if (!other_ahead) {
        return ST_CHARGE;
    }
    if (c->state == ST_JOIN) {
        return (c->join_ticks >= JOIN_TICKS) ? ST_CHARGE : ST_JOIN;
    }
    if (left > JOIN_TICKS) {
        return hold;
    }
    other_offer = min32(next_share(spare, CONNECTORS, 1),
                        min32(OFFER_MAX_DA, min32(in[0].cable_da, in[1].cable_da)));
    other_offer = min32(other_offer, sun_cap(both, sun));
    if (capped(&s_conn[1 - me], other_offer) < s_conn[1 - me].offer_da) {
        return ST_JOIN;
    }
    return (left > 0) ? hold : ST_CHARGE;
}
static void note_pause(conn_t *c, int counted)
{
    c->pause_long = 0;
    if (counted) {
        c->pause_long = (c->pause_age2 <= PAUSE_WINDOW_TICKS);
        c->pause_age2 = c->pause_age;
        c->pause_age = 0;
    }
}
static int32_t common_offer(const conn_in_t in[], const state_t next[], int32_t spare, int32_t sun)
{
    int32_t offer = OFFER_MAX_DA;
    int sharing[CONNECTORS];
    int sharers = 0;
    int continuing = 0;
    int i;
    for (i = 0; i < CONNECTORS; i++) {
        sharing[i] = (next[i] == ST_CHARGE || next[i] == ST_JOIN);
        if (sharing[i]) {
            sharers++;
            offer = min32(offer, in[i].cable_da);
        }
        if (next[i] == ST_CHARGE && s_conn[i].state == ST_CHARGE) {
            continuing = 1;
        }
    }
    if (sharers == 0) {
        return 0;
    }
    s_share_da = next_share(spare, sharers, continuing);
    return min32(min32(offer, s_share_da), sun_cap(sharing, sun));
}
static void enter(conn_t *c, const conn_in_t *in, state_t next, int accepted, int32_t offer)
{
    const state_t prev = c->state;
    if (next == ST_CHARGE) {
        if (c->hot && c->hot_cap_da == 0) {
            c->hot_cap_da = hot_cap_of(offer);
        }
        offer = capped(c, offer);
    }
    if (next != ST_CHARGE) {
        offer = 0;
    } else if (prev != ST_CHARGE) {
        c->lowered_age = LOWERED_TICKS + 1;
    } else if (offer < c->offer_da) {
        c->lowered_age = 0;
    }
    if (next == ST_PAUSE && prev != ST_PAUSE) {
        note_pause(c, prev == ST_CHARGE && s_load_known && c->fault == FAULT_NONE && !c->sun_rest);
        c->gap_left = 0;
    }
    if (next == ST_CHARGE || next == ST_NONE) {
        c->gap_left = 0;
        c->yield_left = 0;
    }
    if (next == ST_CHARGE) {
        c->was_full = 0;
        c->charged = 1;
    }
    if (next == ST_NONE || accepted) {
        c->boost_ticks = 0;
    } else if (next == ST_CHARGE && c->boosting) {
        c->boost_ticks++;
    }
    if (next == ST_JOIN && prev != ST_JOIN) {
        c->join_ticks = 0;
    }
    if (accepted) {
        c->confirmed = 1;
        use_retap(c);
        c->need_card = 0;
        c->need_start = 0;
    }
    if (c->ending || c->fault != FAULT_NONE) {
        c->locked = 0;
    }
    if (next == ST_CHARGE) {
        c->locked = 1;
    }
    c->state = next;
    c->offer_da = offer;
    c->prev_start = in->start;
    c->prev_stop = in->stop;
}
static int32_t lamp(const conn_t *c, int32_t car, sched_t sched)
{
    if (c->state == ST_CHARGE) {
        return LAMP_CHARGING;
    }
    if (car == CAR_FULL) {
        return LAMP_DONE;
    }
    if (c->state != ST_NONE || c->locked) {
        return LAMP_WAITING;
    }
    if (!is_plugged(car)) {
        return LAMP_OFF;
    }
    return (sched == SCHED_AHEAD && c->confirmed) ? LAMP_WAITING : LAMP_PLUGGED;
}
void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    const conn_in_t ci[CONNECTORS] = {
        { in->car_a, in->start_btn_a == 1, in->stop_btn_a != 0, in->cable_a_da, in->meas_a_da,
          in->clock_min, in->sched_on_a, in->sched_start_a_min, in->sched_end_a_min,
          in->leak_a != 0, in->temp_a_dc, in->solar_on_a != 0 },
        { in->car_b, in->start_btn_b == 1, in->stop_btn_b != 0, in->cable_b_da, in->meas_b_da,
          in->clock_min, in->sched_on_b, in->sched_start_b_min, in->sched_end_b_min,
          in->leak_b != 0, in->temp_b_dc, in->solar_on_b != 0 }
    };
    const int reset = (in->reset_btn == 1);
    const int32_t spare = update_spare(in);
    const int32_t sun = update_sun(in->solar_spare_da, spare);
    sched_t sched[CONNECTORS];
    int trip[CONNECTORS];
    int resume[CONNECTORS];
    int accepted[CONNECTORS];
    int ahead[CONNECTORS];
    state_t next[CONNECTORS];
    int32_t offer;
    int i;
    for (i = 0; i < CONNECTORS; i++) {
        conn_t *c = &s_conn[i];
        age(&c->pause_age, PAUSE_WINDOW_TICKS);
        age(&c->pause_age2, PAUSE_WINDOW_TICKS);
        age(&c->lowered_age, LOWERED_TICKS);
        age(&c->join_ticks, JOIN_TICKS);
        count_down(&c->gap_left);
        count_down(&c->yield_left);
        if (!is_plugged(ci[i].car)) {
            forget_pauses(c);
            c->was_full = 0;
        } else if (ci[i].car == CAR_FULL) {
            c->was_full = 1;
        }
        update_fault(c, &ci[i], reset && !s_prev_reset);
    }
    s_prev_reset = reset;
    find_trips(ci, spare, trip);
    for (i = 0; i < CONNECTORS; i++) {
        sched[i] = sched_of(&ci[i]);
        s_conn[i].solar = ci[i].solar_on && sched[i] != SCHED_INSIDE;
    }
    update_cards(in->card_id, ci, sched);
    for (i = 0; i < CONNECTORS; i++) {
        update_skip(&s_conn[i], &ci[i], sched[i]);
        next[i] = decide(&s_conn[i], &ci[i], sched[i], trip[i], &accepted[i]);
    }
    judge_continuing(next, spare, sun);
    for (i = 0; i < CONNECTORS; i++) {
        resume[i] = resume_ready(&s_conn[i], spare) && sun_ready(i, next, spare);
    }
    take_turns(next, accepted, resume, spare, sun, ahead);
    judge_attaching(next, resume, ahead, spare, sun);
    for (i = 0; i < CONNECTORS; i++) {
        if (next[i] == ST_HOPE) {
            next[i] = settle(i, ci, spare, sun, resume[i], ahead[i]);
        } else if (next[i] == ST_WAIT && s_conn[i].fault != FAULT_NONE) {
            next[i] = ST_PAUSE;
        }
    }
    offer = common_offer(ci, next, spare, sun);
    for (i = 0; i < CONNECTORS; i++) {
        enter(&s_conn[i], &ci[i], next[i], accepted[i], offer);
    }
    out->relay_a = (s_conn[0].state == ST_CHARGE);
    out->offer_a_da = s_conn[0].offer_da;
    out->lamp_a = lamp(&s_conn[0], ci[0].car, sched[0]);
    out->relay_b = (s_conn[1].state == ST_CHARGE);
    out->offer_b_da = s_conn[1].offer_da;
    out->lamp_b = lamp(&s_conn[1], ci[1].car, sched[1]);
    out->card_msg = s_msg;
    out->lock_a = s_conn[0].locked;
    out->user_a = s_conn[0].user;
    out->lock_b = s_conn[1].locked;
    out->user_b = s_conn[1].user;
    out->fault_a = s_conn[0].fault;
    out->need_reset_a = s_conn[0].need_reset;
    out->fault_b = s_conn[1].fault;
    out->need_reset_b = s_conn[1].need_reset;
}

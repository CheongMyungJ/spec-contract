#include "controller.h"
#define CAR_NONE 0
#define CAR_CHARGE 2
#define CAR_FULL 3
#define LAMP_OFF 0
#define LAMP_PLUGGED 1
#define LAMP_CHARGING 2
#define LAMP_DONE 3
#define LAMP_WAITING 4
#define MSG_NONE 0
#define MSG_ACCEPTED 1
#define MSG_REJECTED 2
#define ROOM_MIN_DA 60
#define OFFER_MIN_DA 60
#define CABLE_MIN_DA 60
#define OFFER_MAX_DA 320
#define OVER_MARGIN_DA 10
#define OVER_TICKS 50
#define HOME_MAX_DA 1000
#define HOME_LIMIT_MIN_DA 100
#define HOME_LIMIT_DEFAULT_DA 200
#define RAMP_DA 1
#define LOAD_HOLD_TICKS 600
#define RESUME_TICKS 100
#define LONG_REST_TICKS 3000
#define REST_WINDOW_TICKS 36000
#define YIELD_TICKS 10
#define RESUME_GAP_TICKS 100
#define START_GAP_TICKS 300
#define REFILL_TICKS 6000
#define WAIT_TICKS 600
#define CARD_MAX 50
#define CARD_TICKS 6000
#define CARD_MSG_TICKS 20
#define CHOOSE_TICKS 300
#define FAULT_NONE 0
#define FAULT_LEAK 1
#define FAULT_HEAT 2
#define TEMP_FAULT_DC 900
#define TEMP_HOT_DC 800
#define TEMP_COOL_DC 750
#define FAULT_CLEAR_TICKS 600
#define FAULT_REPEATS 3
#define SUN_MIN_DA 60
#define SUN_MAX_DA 500
#define SUN_RESUME_TICKS 600
#define SUN_GRACE_TICKS 6000
#define CLOCK_BACK_MIN 60
#define PRIO_PARTS 3
#define CEDE_SUN 1
#define CEDE_PRIO 2
#define POWER_HOLD_TICKS 3000
#define POWER_GAP_TICKS 600
#define TEST_DA 60
#define TEST_TICKS 1200
#define DAY_MIN 1440
typedef struct {
    uint8_t session;
    uint8_t by_sched;
    uint8_t sched_used;
    uint8_t sched_prev;
    uint8_t open_prev;
    uint8_t sched_wait;
    uint8_t started;
    uint8_t done;
    uint8_t start_prev;
    uint8_t stop_prev;
    uint8_t held_stop;
    uint8_t over_ticks;
    uint16_t wait_ticks;
    uint8_t on;
    uint8_t resting;
    uint8_t long_rest;
    uint16_t rest_age[2];
    uint8_t was_full;
    uint16_t refill_wait;
    uint16_t gap_wait;
    uint8_t joining;
    uint8_t yield_wait;
    int32_t offer;
    uint8_t offer_pos;
    int16_t offers[OVER_TICKS];
    uint8_t user;
    uint8_t locked;
    uint8_t lost;
    uint8_t used;
    uint8_t resume_user;
    uint16_t movable;
    uint16_t choose_wait;
    uint32_t plug_age;
    uint8_t fault;
    uint8_t fault_prev;
    uint8_t fault_count;
    uint8_t need_reset;
    uint16_t fault_wait;
    uint8_t interrupted;
    uint8_t hot;
    int32_t hot_cap;
    uint8_t recovering;
    uint8_t solar;
    uint8_t sun_rest;
    uint16_t grid_ticks;
    int16_t begun_min;
    uint8_t ceded;
    uint8_t prio;
    uint8_t prio_prev;
    uint8_t resumed;
    uint16_t power_hold;
    uint8_t hold_user;
    int16_t extend_end;
    uint8_t test_prev;
    uint16_t test_left;
    uint8_t test_wait;
    uint8_t testing;
    uint8_t test_stop;
    uint8_t test_rest;
} conn_t;
typedef struct {
    uint8_t card;
    uint16_t left;
} pending_t;
#define CONNS 2
typedef struct {
    int32_t card_prev;
    uint8_t msg;
    uint8_t msg_ticks;
    pending_t pending[CONNS];
    uint8_t last;
} reader_t;
typedef struct {
    uint8_t room_ticks;
    int32_t ramp;
    int32_t last_load;
    uint8_t load_known;
    uint16_t bad_ticks;
    int32_t sun;
    uint16_t sun_ticks;
    int32_t sun_ramp;
    uint8_t pair_ticks;
    uint8_t cede_wait;
    uint8_t split;
} home_t;
typedef struct {
    int32_t car;
    uint8_t start;
    uint8_t stop;
    int32_t cable;
    int32_t meas;
    uint8_t leak;
    int32_t temp;
    uint8_t solar;
    uint8_t day_over;
    uint8_t sched;
    uint8_t sched_open;
    uint8_t sched_armed;
    int32_t sched_start;
    int32_t sched_end;
    uint8_t pressed;
    uint8_t stop_pressed;
    uint8_t prio;
    uint8_t prio_pressed;
    uint8_t test;
    uint8_t test_pressed;
} conn_in_t;
#define CONN_INIT { .start_prev = 1, .stop_prev = 1, .prio_prev = 1, .test_prev = 1, .extend_end = -1, \
                    .rest_age = { UINT16_MAX, UINT16_MAX } }
static conn_t conns[CONNS] = { CONN_INIT, CONN_INIT };
static home_t home;
static reader_t reader;
static uint8_t reset_prev = 1;
static int32_t clock_prev = -1;
static uint8_t booted;
void ctrl_init(void)
{
    uint8_t i;
    for (i = 0; i < CONNS; i++)
        conns[i] = (conn_t)CONN_INIT;
    home = (home_t){ 0 };
    reader = (reader_t){ 0 };
    reset_prev = 1;
    clock_prev = -1;
    booted = 0;
}
static void update_fault(conn_t *c, const conn_in_t *in, uint8_t reset_pressed)
{
    uint8_t cause = in->leak ? FAULT_LEAK : in->temp > TEMP_FAULT_DC ? FAULT_HEAT : FAULT_NONE;
    c->fault_prev = c->fault;
    if (in->car == CAR_NONE)
        c->fault_count = 0;
    if (cause != FAULT_NONE) {
        if (c->fault == FAULT_NONE && in->car != CAR_NONE && ++c->fault_count >= FAULT_REPEATS)
            c->need_reset = 1;
        if (c->fault == FAULT_NONE || cause == FAULT_LEAK)
            c->fault = cause;
        c->fault_wait = FAULT_CLEAR_TICKS;
    } else if (c->need_reset) {
        if (reset_pressed) {
            c->fault = FAULT_NONE;
            c->fault_count = 0;
            c->need_reset = 0;
        }
    } else if (c->fault == FAULT_LEAK && in->car != CAR_NONE && c->plug_age == 0) {
        c->fault = FAULT_NONE;
        c->fault_wait = 0;
    } else if (c->fault_wait > 0) {
        c->fault_wait--;
    } else {
        c->fault = FAULT_NONE;
    }
}
static int32_t half_offer(int32_t offer)
{
    return offer / 2 > OFFER_MIN_DA ? offer / 2 : OFFER_MIN_DA;
}
static void update_heat(conn_t *c, const conn_in_t *in)
{
    if (in->temp < TEMP_COOL_DC) {
        if (c->hot)
            c->recovering = 1;
        c->hot = 0;
        c->hot_cap = 0;
    } else if (in->temp > TEMP_HOT_DC && !c->hot) {
        c->hot = 1;
        c->recovering = 0;
        c->hot_cap = c->offer > 0 ? half_offer(c->offer) : 0;
    }
}
static int32_t recent_offer(const conn_t *c)
{
    int32_t peak = 0;
    uint8_t i;
    if (!c->on)
        return 0;
    for (i = 1; i <= YIELD_TICKS; i++) {
        int32_t offer = c->offers[(c->offer_pos + OVER_TICKS - i) % OVER_TICKS];
        if (offer > peak)
            peak = offer;
    }
    return peak;
}
static int32_t limit_heat(conn_t *c, const conn_t *other, int32_t room, int32_t offer)
{
    if (c->hot) {
        if (c->hot_cap == 0)
            c->hot_cap = half_offer(offer);
        if (offer > c->hot_cap)
            offer = c->hot_cap;
    }
    if (c->recovering) {
        int32_t top = c->offer + RAMP_DA;
        if (top > room - recent_offer(other))
            top = room - recent_offer(other);
        if (top < c->offer)
            top = c->offer;
        if (c->on && offer > top)
            offer = top;
        else
            c->recovering = 0;
    }
    return offer;
}
static uint8_t home_room(const ctrl_in_t *in, uint8_t on, int32_t *room)
{
    int32_t limit = in->home_limit_da;
    if (in->home_load_da >= 0 && in->home_load_da <= HOME_MAX_DA) {
        home.last_load = in->home_load_da;
        home.load_known = 1;
        home.bad_ticks = 0;
    } else if (home.bad_ticks <= LOAD_HOLD_TICKS) {
        home.bad_ticks++;
    }
    *room = 0;
    if (limit < 0 || limit > HOME_MAX_DA)
        return 0;
    if (home.bad_ticks > 0 && (!on || !home.load_known || home.bad_ticks > LOAD_HOLD_TICKS))
        return 0;
    if (limit < HOME_LIMIT_MIN_DA)
        limit = HOME_LIMIT_DEFAULT_DA;
    *room = limit - home.last_load;
    return 1;
}
static void update_sun(int32_t spare, const conn_in_t *ci)
{
    uint8_t was_on = 0;
    uint8_t i;
    home.sun = spare >= 0 && spare <= SUN_MAX_DA ? spare : 0;
    if (home.sun < SUN_MIN_DA)
        home.sun_ticks = 0;
    else if (home.sun_ticks <= SUN_RESUME_TICKS)
        home.sun_ticks++;
    for (i = 0; i < CONNS; i++) {
        conn_t *c = &conns[i];
        uint8_t solar = ci[i].solar && !ci[i].sched_open && !c->prio;
        if (c->solar && !solar)
            c->recovering = 1;
        was_on |= c->on && c->solar;
        c->solar = solar;
        if (!solar)
            c->grid_ticks = 0;
        else if (c->on && home.sun < SUN_MIN_DA && c->grid_ticks <= SUN_GRACE_TICKS)
            c->grid_ticks++;
    }
    if (!was_on)
        home.sun_ramp = SUN_MAX_DA;
}
static uint8_t wait_for_sun(conn_t *c)
{
    if (!c->solar)
        return 0;
    if (home.sun >= SUN_MIN_DA)
        return c->sun_rest && home.sun_ticks <= SUN_RESUME_TICKS;
    if (c->on && c->grid_ticks <= SUN_GRACE_TICKS)
        return 0;
    c->sun_rest = 1;
    c->grid_ticks = 0;
    return 1;
}
static int32_t sun_share(uint8_t both)
{
    int32_t total = home.sun > SUN_MIN_DA ? home.sun : SUN_MIN_DA;
    return both && conns[0].solar && conns[1].solar ? total / CONNS : total;
}
static uint8_t minute_ok(int32_t t)
{
    return t >= 0 && t < DAY_MIN;
}
static uint8_t clock_passed(int32_t mark, int32_t now)
{
    int32_t step;
    if (mark < 0 || clock_prev < 0 || !minute_ok(now) || now == clock_prev)
        return 0;
    step = (now - clock_prev + DAY_MIN) % DAY_MIN;
    return now == mark ||
           (step < DAY_MIN - CLOCK_BACK_MIN && (now - mark + DAY_MIN) % DAY_MIN < step);
}
static uint8_t in_window(int32_t start, int32_t end, int32_t t)
{
    return start < end ? t >= start && t < end : t >= start || t < end;
}
static uint8_t in_schedule(const conn_in_t *in, int32_t now)
{
    return in->sched_armed && minute_ok(now) && in_window(in->sched_start, in->sched_end, now);
}
static void read_schedule(conn_in_t *in, int32_t on, int32_t start, int32_t end, int32_t now)
{
    in->sched = on != 0;
    in->sched_armed = on != 0 && minute_ok(start) && minute_ok(end) && start != end;
    in->sched_start = start;
    in->sched_end = end;
    in->sched_open = in_schedule(in, now);
}
static void extend_schedule(conn_t *c, conn_in_t *in, int32_t now)
{
    if (c->extend_end < 0)
        return;
    if (!in->sched_armed || in->car == CAR_NONE || (!c->session && c->hold_user == 0) ||
        clock_passed(c->extend_end, now))
        c->extend_end = -1;
    else if (minute_ok(now))
        in->sched_open = 1;
}
static int32_t sched_left(const conn_t *c, const conn_in_t *in, int32_t now)
{
    int32_t left = in_schedule(in, now) ? (in->sched_end - now + DAY_MIN) % DAY_MIN : 0;
    int32_t extended = c->extend_end >= 0 ? (c->extend_end - now + DAY_MIN) % DAY_MIN : 0;
    return extended > left ? extended : left;
}
static void begin_session(conn_t *c, uint8_t by_sched)
{
    c->session = 1;
    c->used = 1;
    c->by_sched = by_sched;
    c->started = 0;
    c->done = 0;
    c->wait_ticks = 0;
    c->hot_cap = 0;
    c->grid_ticks = 0;
    c->begun_min = -1;
    c->refill_wait = c->was_full ? REFILL_TICKS : 0;
    if (c->power_hold > 0 && c->user == c->hold_user) {
        c->started = 1;
        c->interrupted = 1;
    } else if (!by_sched) {
        c->resumed = 0;
        c->power_hold = 0;
    }
}
typedef struct {
    int32_t lamp;
    int32_t user;
    int32_t prio;
    int32_t fault;
    int32_t need_reset;
} saved_t;
static void restore(conn_t *c, const conn_in_t *in, const saved_t *s, int32_t outage, int32_t now)
{
    uint8_t charging = s->lamp == LAMP_CHARGING;
    uint8_t in_sched = 0;
    uint8_t same_sched = 0;
    if (s->fault == FAULT_LEAK || s->fault == FAULT_HEAT || s->need_reset == 1) {
        c->need_reset = s->need_reset == 1;
        c->fault = s->fault == FAULT_HEAT ? FAULT_HEAT : FAULT_LEAK;
        c->fault_count = c->need_reset ? FAULT_REPEATS : 1;
        c->fault_wait = FAULT_CLEAR_TICKS;
    }
    if (in->car == CAR_NONE)
        return;
    c->plug_age = 1;
    if (in->sched_armed && minute_ok(now) && outage >= 0) {
        int32_t cut = ((now - outage) % DAY_MIN + DAY_MIN) % DAY_MIN;
        int32_t left;
        if (charging && (cut + 1) % DAY_MIN == in->sched_start)
            cut = in->sched_start;
        left = (in->sched_end - cut + DAY_MIN) % DAY_MIN;
        in_sched = in_window(in->sched_start, in->sched_end, cut);
        same_sched = in_sched && left > outage;
        if (in_sched && charging)
            c->extend_end = (int16_t)((now + left) % DAY_MIN);
    }
    if (s->lamp == LAMP_DONE) {
        c->done = 1;
        c->was_full = 1;
        c->sched_used = same_sched;
    }
    if (s->user < 1 || s->user > CARD_MAX)
        return;
    c->user = (uint8_t)s->user;
    c->used = 1;
    c->resumed = 1;
    c->power_hold = POWER_HOLD_TICKS;
    if (charging || s->lamp == LAMP_WAITING) {
        uint8_t waiting = !charging && in->sched_armed && !in_sched && s->prio != 1;
        c->session = charging || !in->sched || same_sched || s->prio == 1;
        c->by_sched = in->sched && s->prio != 1;
        c->prio = c->session && s->prio == 1;
        c->locked = !waiting;
        c->started = c->session;
        c->interrupted = c->session;
    } else {
        c->locked = s->lamp == LAMP_DONE || s->fault != FAULT_NONE;
        c->sched_used = same_sched;
    }
}
static void restore_all(const ctrl_in_t *in, const conn_in_t *ci)
{
    const saved_t saved[CONNS] = {
        { in->saved_lamp_a, in->saved_user_a, in->saved_prio_a, in->saved_fault_a, in->saved_need_reset_a },
        { in->saved_lamp_b, in->saved_user_b, in->saved_prio_b, in->saved_fault_b, in->saved_need_reset_b },
    };
    uint8_t i;
    for (i = 0; i < CONNS; i++)
        restore(&conns[i], &ci[i], &saved[i], in->outage_min, in->clock_min);
    if (conns[0].prio)
        conns[1].prio = 0;
    reader.card_prev = in->card_id;
}
static uint8_t wait_for_power(conn_t *c)
{
    if (c->power_hold > 0) {
        if (--c->power_hold == 0 && c->session && c->solar)
            c->sun_rest = 1;
        return 1;
    }
    return c->resumed && c->gap_wait > YIELD_TICKS;
}
static void read_buttons(conn_t *c, conn_in_t *in, uint8_t service)
{
    in->test_pressed = service && in->test && !c->test_prev && !in->stop;
    c->test_prev = in->test;
    if (!in->stop)
        c->test_stop = 0;
    else if (c->test_left > 0 || c->testing)
        c->test_stop = 1;
    if (c->test_stop) {
        c->test_left = 0;
        in->stop = 0;
    }
    in->stop_pressed = in->stop && !c->stop_prev;
    if (!in->start || in->car == CAR_NONE || c->locked)
        c->held_stop = 0;
    in->pressed = in->start && (!c->start_prev || (c->held_stop && c->stop_prev && !in->stop));
    c->start_prev = in->start;
    c->stop_prev = in->stop;
    in->prio_pressed = in->prio && !c->prio_prev;
    c->prio_prev = in->prio;
}
static void release(conn_t *c, const conn_in_t *in)
{
    c->hold_user = c->session && c->power_hold > 0 ? c->user : 0;
    c->resume_user = c->session && (in->sched_open || c->open_prev) ? c->user : 0;
    c->session = 0;
    c->held_stop = 0;
    c->sched_used = in->sched_open;
    c->user = 0;
    c->locked = 0;
    c->lost = 0;
    c->movable = 0;
    c->choose_wait = 0;
}
static void forget_pending(uint8_t slot)
{
    if (slot == 0)
        reader.pending[0] = reader.pending[1];
    reader.pending[1] = (pending_t){ 0 };
}
static void forget_card(uint8_t card)
{
    if (reader.pending[1].card == card)
        forget_pending(1);
    if (reader.pending[0].card == card)
        forget_pending(0);
}
static uint8_t tap_card(int32_t id, const conn_in_t *ci)
{
    uint8_t card;
    uint8_t mine = 0;
    uint8_t replug = 0;
    uint8_t i;
    if (id < 1 || id > CARD_MAX)
        return MSG_REJECTED;
    card = (uint8_t)id;
    for (i = 0; i < CONNS; i++)
        if (conns[i].locked && conns[i].user == card) {
            mine = 1;
            replug |= conns[i].lost;
        }
    if (mine) {
        for (i = 0; i < CONNS; i++)
            if (conns[i].user == card && (conns[i].locked || conns[i].session))
                release(&conns[i], &ci[i]);
        forget_card(card);
        if (!replug)
            return MSG_ACCEPTED;
    }
    if (!mine && conns[0].locked && conns[1].locked)
        return MSG_REJECTED;
    forget_card(card);
    reader.pending[1] = reader.pending[0];
    reader.pending[0] = (pending_t){ .card = card, .left = CARD_TICKS };
    return MSG_ACCEPTED;
}
static void read_card(int32_t id, const conn_in_t *ci)
{
    uint8_t i;
    for (i = CONNS; i-- > 0; )
        if (reader.pending[i].card != 0 && --reader.pending[i].left == 0)
            forget_pending(i);
    if (id != 0 && id != reader.card_prev) {
        reader.msg = tap_card(id, ci);
        if (reader.msg == MSG_ACCEPTED)
            reader.last = (uint8_t)id;
        reader.msg_ticks = CARD_MSG_TICKS;
    } else if (reader.msg_ticks > 0) {
        reader.msg_ticks--;
    }
    if (id == 0 && reader.msg_ticks == 0)
        reader.msg = MSG_NONE;
    reader.card_prev = id;
}
static uint8_t wants_card(const conn_t *c, const conn_in_t *in)
{
    if (c->user != 0 || in->car == CAR_NONE || in->stop)
        return 0;
    return (in->pressed && (in->sched ? in->sched_armed : in->car != CAR_FULL)) ||
           (in->prio_pressed && !c->need_reset && in->sched_armed && in->car != CAR_FULL);
}
static void assign_by_button(const conn_in_t *ci)
{
    uint8_t want[CONNS];
    uint8_t i;
    for (i = 0; i < CONNS; i++) {
        want[i] = wants_card(&conns[i], &ci[i]);
        if (want[i] && conns[i].hold_user != 0 &&
            (reader.pending[0].card == 0 || reader.last == conns[i].hold_user)) {
            conns[i].user = conns[i].hold_user;
            want[i] = 0;
        }
        if ((ci[i].pressed || ci[i].prio_pressed) && conns[i].user != 0) {
            conns[i].movable = 0;
            conns[i].choose_wait = 0;
            forget_card(conns[i].user);
        }
    }
    if (want[0] && want[1]) {
        conns[1].user = reader.pending[0].card;
        conns[0].user = reader.pending[1].card != 0 ? reader.pending[1].card : conns[1].user;
        forget_pending(1);
        forget_pending(0);
        return;
    }
    for (i = 0; i < CONNS; i++) {
        conn_t *other = &conns[1 - i];
        if (!want[i])
            continue;
        if (reader.pending[0].card != 0) {
            conns[i].user = reader.pending[0].card;
            forget_pending(0);
        } else if (other->movable > 0 && !other->locked) {
            conns[i].user = other->user;
            other->user = 0;
            other->session = 0;
            other->movable = 0;
            other->choose_wait = 0;
        }
    }
}
static void end_hold_user(conn_t *c, conn_in_t *in, int32_t now)
{
    if (c->hold_user == 0 || c->user == 0 || c->user == c->hold_user)
        return;
    c->hold_user = 0;
    c->extend_end = -1;
    in->sched_open = in_schedule(in, now);
}
static void assign_by_schedule(const conn_in_t *ci)
{
    while (reader.pending[0].card != 0) {
        conn_t *c = 0;
        const conn_t *other;
        uint8_t pick = 0;
        uint8_t i;
        for (i = 0; i < CONNS; i++)
            if (ci[i].car != CAR_NONE && ci[i].sched_armed && conns[i].user == 0 &&
                !conns[i].sched_used && !ci[i].stop &&
                (c == 0 || conns[i].plug_age < c->plug_age)) {
                c = &conns[i];
                pick = i;
            }
        if (c == 0)
            return;
        other = &conns[1 - pick];
        c->user = reader.pending[0].card;
        c->used = 0;
        c->movable = reader.pending[0].left;
        c->choose_wait = ci[pick].sched_open && other->user == 0 && ci[1 - pick].car != CAR_NONE ? CHOOSE_TICKS : 0;
        forget_pending(0);
    }
}
static void take_prio(conn_t *c)
{
    conns[0].prio = 0;
    conns[1].prio = 0;
    c->prio = 1;
}
static void update_session(conn_t *c, const conn_in_t *in)
{
    uint8_t closing = c->open_prev && !in->sched_open;
    uint8_t allowed;
    uint8_t pressed;
    uint8_t urgent;
    if (!in->sched || in->car == CAR_NONE) {
        c->resume_user = 0;
    } else if (closing) {
        if (c->user == 0 && c->resume_user != 0) {
            c->user = c->resume_user;
            c->used = 1;
            c->movable = 0;
        }
        c->resume_user = 0;
    }
    if (in->day_over && c->session && c->solar && c->sun_rest && !c->started && !c->locked) {
        c->session = 0;
        c->user = 0;
    }
    allowed = c->user != 0 && !c->lost;
    pressed = in->pressed && allowed && !in->stop;
    if (c->need_reset)
        c->prio = 0;
    urgent = in->prio_pressed && allowed && !c->need_reset && in->car != CAR_NONE && in->car != CAR_FULL &&
             (!in->stop || (c->locked && c->session));
    if (c->choose_wait > 0)
        c->choose_wait--;
    if (!in->sched)
        c->by_sched = 0;
    if (!in->sched || in->car == CAR_NONE || closing || (!c->sched_prev && !in->sched_open))
        c->sched_used = 0;
    if (in->car != CAR_NONE && in->sched_open && !c->open_prev && c->need_reset)
        c->sched_used = 1;
    if (urgent && !c->session && in->sched_armed)
        begin_session(c, 0);
    if (urgent && c->session) {
        take_prio(c);
        c->by_sched = 0;
        c->wait_ticks = 0;
        c->choose_wait = 0;
    }
    if (in->car == CAR_NONE) {
        c->session = 0;
        c->done = 0;
        c->was_full = 0;
        c->hot_cap = 0;
        if (c->fault || c->fault_prev)
            c->locked = 0;
        c->lost = c->locked;
        if (!c->locked)
            c->user = 0;
    } else if (in->car == CAR_FULL) {
        c->session = 0;
        c->done = 1;
        c->was_full = 1;
    } else if (in->sched && !in->sched_open && !c->prio) {
        c->session = 0;
        c->held_stop = 0;
        if (in->stop_pressed && in->sched_armed && !closing && c->user != 0 && !c->locked)
            c->sched_used = 1;
    } else if (in->stop && !c->locked) {
        if (c->user != 0)
            c->sched_used = in->sched_armed;
        if (c->session && in->start)
            c->held_stop = 1;
        c->session = 0;
    } else {
        if (in->sched_open && !c->sched_used && !c->session && allowed && c->choose_wait == 0)
            begin_session(c, 1);
        if (!in->sched && c->sched_wait && allowed)
            begin_session(c, 0);
        if (c->fault && c->session && c->started)
            c->interrupted = 1;
        if (c->session && !c->resting && !c->sun_rest && !c->fault && !c->interrupted && !c->testing &&
            in->car != CAR_CHARGE) {
            if (c->started || (!c->by_sched && ++c->wait_ticks >= WAIT_TICKS))
                c->session = 0;
        }
        if (in->car == CAR_CHARGE)
            c->wait_ticks = 0;
        if (pressed && c->session && (c->resting || c->sun_rest)) {
            c->session = 0;
            c->sched_used = in->sched_armed;
        } else if (pressed && c->session) {
            c->wait_ticks = 0;
        } else if (pressed) {
            begin_session(c, 0);
        }
        if (urgent && c->session)
            take_prio(c);
    }
    if (!c->session) {
        c->prio = 0;
        c->resting = 0;
        c->sun_rest = 0;
        c->interrupted = 0;
        c->refill_wait = 0;
        c->gap_wait = 0;
    }
    if (!c->session && !c->locked && !c->held_stop && !in->sched)
        c->user = 0;
    if (in->car == CAR_NONE || c->power_hold == 0)
        c->hold_user = 0;
    if ((c->user == 0 && c->hold_user == 0) || (!c->session && c->power_hold == 0)) {
        c->resumed = 0;
        c->power_hold = 0;
    }
    if (c->user == 0)
        c->movable = 0;
    if (c->user == 0 || c->sched_used)
        c->choose_wait = 0;
    if (c->movable > 0 && --c->movable == 0 && !c->used)
        c->user = 0;
    c->sched_prev = in->sched;
    c->open_prev = in->sched_open;
    c->sched_wait = in->sched_armed && !in->sched_open && in->car != CAR_NONE &&
                    !c->done && !c->sched_used && !c->prio;
}
static void begin_rest(conn_t *c)
{
    c->resting = 1;
    c->long_rest = 0;
    if (c->started && !c->sun_rest) {
        c->long_rest = c->rest_age[1] <= REST_WINDOW_TICKS;
        c->rest_age[1] = c->rest_age[0];
        c->rest_age[0] = 0;
    }
}
static int32_t pair_share(const conn_in_t *ci, int32_t room)
{
    int32_t share = room / CONNS;
    uint8_t i;
    for (i = 0; i < CONNS; i++)
        if (ci[i].cable < share)
            share = ci[i].cable;
    return share;
}
static uint8_t is_resuming(const conn_t *c)
{
    return c->started || c->resting || c->sun_rest;
}
static int32_t joint_share(const conn_in_t *ci, int32_t room)
{
    int32_t share = pair_share(ci, room);
    if ((conns[0].solar || conns[1].solar) && sun_share(1) < share)
        share = sun_share(1);
    return share;
}
static uint8_t any_prio(void)
{
    return conns[0].prio || conns[1].prio;
}
static int32_t conn_limit(const conn_t *c, const conn_in_t *in)
{
    int32_t limit = in->cable < OFFER_MAX_DA ? in->cable : OFFER_MAX_DA;
    if (c->solar && sun_share(1) < limit)
        limit = sun_share(1);
    if (c->hot && c->hot_cap > 0 && c->hot_cap < limit)
        limit = c->hot_cap;
    return limit;
}
static void joint_wants(const conn_in_t *ci, int32_t room, int32_t *want)
{
    uint8_t p = conns[1].prio ? 1 : 0;
    int32_t low;
    if (!any_prio()) {
        want[0] = want[1] = joint_share(ci, room);
        return;
    }
    low = conn_limit(&conns[1 - p], &ci[1 - p]);
    if (low > room / PRIO_PARTS)
        low = room / PRIO_PARTS;
    want[p] = conn_limit(&conns[p], &ci[p]);
    if (want[p] > room - low)
        want[p] = room - low;
    if (conns[p].hot && conns[p].hot_cap == 0 && want[p] > half_offer(want[p]))
        want[p] = half_offer(want[p]);
    want[1 - p] = conn_limit(&conns[1 - p], &ci[1 - p]);
    if (want[1 - p] > room - want[p])
        want[1 - p] = room - want[p];
}
static void update_cede(const uint8_t *demand, uint8_t *ready, const conn_in_t *ci, int32_t room)
{
    uint8_t prio = any_prio();
    uint8_t t = prio ? conns[1].prio : !conns[0].solar;
    conn_t *taker = &conns[t];
    conn_t *c = &conns[1 - t];
    uint8_t enough = room >= CONNS * ROOM_MIN_DA;
    uint8_t i;
    if (prio) {
        int32_t want[CONNS];
        joint_wants(ci, room, want);
        enough = want[1 - t] >= ROOM_MIN_DA;
    }
    if (!enough)
        home.pair_ticks = 0;
    else if (home.pair_ticks <= RESUME_TICKS)
        home.pair_ticks++;
    for (i = 0; i < CONNS; i++)
        if (conns[i].ceded == CEDE_PRIO && !(conns[1 - i].prio && ready[1 - i])) {
            conns[i].ceded = 0;
            conns[i].long_rest = 0;
        }
    taker->ceded = 0;
    if (!(prio || (taker->solar && !c->solar)) || !ready[t] || !demand[1 - t] ||
        c->refill_wait > YIELD_TICKS) {
        c->ceded = 0;
        home.cede_wait = 0;
        return;
    }
    if (room < ROOM_MIN_DA)
        return;
    if (c->ceded) {
        c->ceded = prio ? CEDE_PRIO : CEDE_SUN;
        if (home.pair_ticks > RESUME_TICKS && !(c->long_rest && c->rest_age[0] < LONG_REST_TICKS))
            c->ceded = 0;
    } else if (!enough && (prio || home.sun >= SUN_MIN_DA)) {
        c->ceded = prio ? CEDE_PRIO : CEDE_SUN;
        if (!c->resting)
            begin_rest(c);
        if (c->on && !taker->on) {
            home.cede_wait = YIELD_TICKS;
            taker->resting = 0;
        }
    }
    if (c->ceded)
        ready[1 - t] = 0;
    if (home.cede_wait > 0) {
        ready[t] = 0;
        home.cede_wait--;
    }
}
static uint8_t update_rest(const uint8_t *ready, uint8_t any_on, uint8_t room_known, int32_t room,
                           uint8_t testing)
{
    uint8_t enough = room >= ROOM_MIN_DA || (any_on && testing);
    uint8_t hold = 0;
    uint8_t i;
    if (!enough)
        home.room_ticks = 0;
    else if (home.room_ticks <= RESUME_TICKS)
        home.room_ticks++;
    for (i = 0; i < CONNS; i++) {
        conn_t *c = &conns[i];
        if (!ready[i])
            continue;
        if (room_known && !enough && !c->resting)
            begin_rest(c);
        if (c->resting && (home.room_ticks <= RESUME_TICKS ||
                           (c->long_rest && c->rest_age[0] < LONG_REST_TICKS)))
            hold = 1;
    }
    if (any_on)
        hold = 0;
    if (hold) {
        for (i = 0; i < CONNS; i++)
            if (ready[i] && !conns[i].resting) {
                conns[i].resting = 1;
                conns[i].long_rest = 0;
            }
    }
    return enough && !hold;
}
static void share_current(const uint8_t *demand, const conn_in_t *ci,
                          uint8_t room_known, int32_t room, uint8_t testing,
                          uint8_t *run, int32_t *want)
{
    uint8_t ready[CONNS];
    uint8_t joining[CONNS] = { 0, 0 };
    uint8_t any_on = 0;
    uint8_t both;
    uint8_t split;
    int32_t share = room;
    int32_t sun;
    uint8_t i;
    for (i = 0; i < CONNS; i++) {
        const conn_t *other = &conns[1 - i];
        run[i] = 0;
        if (!demand[1 - i] || !(other->started || other->resting))
            conns[i].refill_wait = 0;
        ready[i] = demand[i] && conns[i].refill_wait == 0;
    }
    update_cede(demand, ready, ci, room);
    for (i = 0; i < CONNS; i++)
        if (ready[i] && conns[i].on)
            any_on = 1;
    if (update_rest(ready, any_on, room_known, room, testing)) {
        if (any_on) {
            for (i = 0; i < CONNS; i++)
                run[i] = ready[i] && conns[i].on;
        } else {
            run[0] = ready[0];
            run[1] = ready[1] && !ready[0];
            if (ready[0] && ready[1])
                conns[1].gap_wait = is_resuming(&conns[0]) || is_resuming(&conns[1])
                                    ? RESUME_GAP_TICKS : START_GAP_TICKS;
        }
        for (i = 0; i < CONNS; i++) {
            conn_t *c = &conns[i];
            const conn_t *other = &conns[1 - i];
            if (!demand[i] || c->ceded || run[i] || !run[1 - i] ||
                c->gap_wait > YIELD_TICKS || c->refill_wait > YIELD_TICKS)
                continue;
            joint_wants(ci, room, want);
            if (!c->joining)
                c->yield_wait = other->offer > want[1 - i] ? YIELD_TICKS : 0;
            joining[i] = 1;
            if (c->gap_wait == 0 && c->refill_wait == 0 && c->yield_wait == 0)
                run[i] = 1;
            else if (c->yield_wait > 0)
                c->yield_wait--;
            break;
        }
    }
    both = (run[0] && run[1]) || joining[0] || joining[1];
    split = both && any_prio();
    if (both && !split)
        share = joint_share(ci, room);
    home.ramp = any_on && share > home.ramp + RAMP_DA ? home.ramp + RAMP_DA : share;
    sun = sun_share(both);
    home.sun_ramp = sun > home.sun_ramp + RAMP_DA ? home.sun_ramp + RAMP_DA : sun;
    if (run[0] && run[1] && !split && (conns[0].solar || conns[1].solar) && home.sun_ramp < home.ramp)
        home.ramp = home.sun_ramp;
    want[0] = want[1] = home.ramp;
    if (split) {
        joint_wants(ci, room, want);
        home.ramp = room;
    }
    for (i = 0; i < CONNS; i++) {
        if (split || home.split)
            conns[i].recovering = 1;
        if (split && run[i] && conns[i].prio && conns[i].hot && conns[i].hot_cap == 0)
            conns[i].hot_cap = want[i] > OFFER_MIN_DA ? want[i] : OFFER_MIN_DA;
        conns[i].joining = joining[i] && !run[i];
        if (conns[i].gap_wait > 0)
            conns[i].gap_wait--;
        if (conns[i].refill_wait > 0)
            conns[i].refill_wait--;
    }
    home.split = split;
}
static int32_t record_offer(conn_t *c, int32_t offer)
{
    int32_t peak = 0;
    uint8_t i;
    c->offers[c->offer_pos] = (int16_t)offer;
    c->offer_pos = (uint8_t)((c->offer_pos + 1) % OVER_TICKS);
    for (i = 0; i < OVER_TICKS; i++)
        if (c->offers[i] > peak)
            peak = c->offers[i];
    return peak;
}
static uint8_t over_current(conn_t *c, uint8_t run, int32_t offer, int32_t meas, uint8_t home_over, uint8_t grab)
{
    int32_t peak = record_offer(c, offer);
    if (!run || !(meas > offer + OVER_MARGIN_DA || (home_over && meas > offer))) {
        c->over_ticks = 0;
        return 0;
    }
    if (c->over_ticks <= OVER_TICKS)
        c->over_ticks++;
    if (!(grab && meas > peak + OVER_MARGIN_DA) &&
        (c->over_ticks <= OVER_TICKS || meas <= peak))
        return 0;
    c->over_ticks = 0;
    return 1;
}
static int32_t update_test(const conn_in_t *ci, uint8_t service, int32_t room)
{
    int32_t left = room;
    int32_t reserve = 0;
    uint8_t first;
    uint8_t i;
    uint8_t n;
    for (i = 0; i < CONNS; i++) {
        conn_t *c = &conns[i];
        if (!service || c->fault)
            c->test_left = 0;
        else if (ci[i].test_pressed && c->test_left == 0 && !c->on) {
            c->test_left = TEST_TICKS;
            c->test_wait = recent_offer(&conns[1 - i]) + TEST_DA > room ? YIELD_TICKS : 0;
        }
    }
    first = conns[1].test_left > 0 && conns[1].test_left < conns[0].test_left;
    for (n = 0; n < CONNS; n++) {
        conn_t *c;
        uint8_t was;
        i = n == 0 ? first : 1 - first;
        c = &conns[i];
        was = c->testing;
        if (left < TEST_DA)
            c->test_left = 0;
        c->testing = 0;
        if (c->test_left > 0) {
            left -= TEST_DA;
            reserve += TEST_DA;
            if (c->test_wait > 0) {
                c->test_wait--;
            } else {
                c->testing = 1;
                c->test_left--;
                if (was && ci[i].meas > TEST_DA + OVER_MARGIN_DA)
                    reserve += ci[i].meas - TEST_DA;
            }
        }
        if (c->testing) {
            c->test_rest = YIELD_TICKS;
            if (c->session && c->started)
                c->interrupted = 1;
        } else if (c->test_rest > 0) {
            c->test_rest--;
        }
    }
    return reserve;
}
static int32_t lamp(const conn_t *c, const conn_in_t *in)
{
    if (c->on || c->testing)
        return LAMP_CHARGING;
    if (c->done)
        return LAMP_DONE;
    if (c->locked && !c->fault)
        return LAMP_WAITING;
    if (in->car == CAR_NONE)
        return LAMP_OFF;
    return c->session || c->choose_wait > 0 ||
           (c->user != 0 && in->sched_armed && !in->sched_open) ? LAMP_WAITING : LAMP_PLUGGED;
}
void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    conn_in_t ci[CONNS] = {
        { .car = in->car_a, .start = in->start_btn_a != 0, .stop = in->stop_btn_a != 0,
          .cable = in->cable_a_da, .meas = in->meas_a_da,
          .leak = in->leak_a != 0, .temp = in->temp_a_dc,
          .solar = in->solar_on_a != 0, .prio = in->prio_btn_a != 0, .test = in->test_btn_a != 0 },
        { .car = in->car_b, .start = in->start_btn_b != 0, .stop = in->stop_btn_b != 0,
          .cable = in->cable_b_da, .meas = in->meas_b_da,
          .leak = in->leak_b != 0, .temp = in->temp_b_dc,
          .solar = in->solar_on_b != 0, .prio = in->prio_btn_b != 0, .test = in->test_btn_b != 0 },
    };
    uint8_t demand[CONNS];
    uint8_t run[CONNS];
    int32_t offer[CONNS];
    uint8_t cut[CONNS];
    uint8_t service = in->service_key == 1;
    uint8_t active = 0;
    int32_t room;
    int32_t car_room;
    int32_t reserve;
    uint8_t room_known;
    int32_t want[CONNS];
    uint8_t first;
    uint8_t reset_pressed = service && in->reset_btn && !reset_prev;
    int32_t used = 0;
    uint8_t i;
    uint8_t n;
    read_schedule(&ci[0], in->sched_on_a, in->sched_start_a_min, in->sched_end_a_min, in->clock_min);
    read_schedule(&ci[1], in->sched_on_b, in->sched_start_b_min, in->sched_end_b_min, in->clock_min);
    if (!booted && in->saved_ok == 1)
        restore_all(in, ci);
    booted = 1;
    for (i = 0; i < CONNS; i++)
        extend_schedule(&conns[i], &ci[i], in->clock_min);
    reset_prev = in->reset_btn != 0;
    for (i = 0; i < CONNS; i++) {
        update_fault(&conns[i], &ci[i], reset_pressed);
        update_heat(&conns[i], &ci[i]);
        read_buttons(&conns[i], &ci[i], service);
        active |= conns[i].on || conns[i].test_left > 0 || ci[i].test_pressed;
        if (ci[i].car == CAR_NONE)
            conns[i].plug_age = 0;
        else if (conns[i].plug_age < UINT32_MAX)
            conns[i].plug_age++;
    }
    room_known = home_room(in, active, &room);
    read_card(in->card_id, ci);
    assign_by_button(ci);
    assign_by_schedule(ci);
    for (i = 0; i < CONNS; i++)
        end_hold_user(&conns[i], &ci[i], in->clock_min);
    for (i = 0; i < CONNS; i++)
        if (conns[1 - i].user != 0 || ci[1 - i].car == CAR_NONE)
            conns[i].choose_wait = 0;
    first = ci[1].prio_pressed && !ci[0].prio_pressed;
    for (n = 0; n < CONNS; n++) {
        conn_t *c;
        uint8_t k;
        i = n == 0 ? first : 1 - first;
        c = &conns[i];
        if (i == 1 && ci[0].prio_pressed && conns[0].prio)
            ci[1].prio_pressed = 0;
        for (k = 0; k < 2; k++)
            if (c->rest_age[k] < UINT16_MAX)
                c->rest_age[k]++;
        ci[i].day_over = c->session && clock_passed(c->begun_min, in->clock_min);
        update_session(c, &ci[i]);
        if (c->session && c->begun_min < 0 && minute_ok(in->clock_min))
            c->begun_min = (int16_t)in->clock_min;
    }
    update_sun(in->solar_spare_da, ci);
    reserve = update_test(ci, service, room);
    car_room = room - reserve;
    if (reserve > 0 && car_room < 0)
        car_room = 0;
    for (i = 0; i < CONNS; i++) {
        conn_t *c = &conns[i];
        demand[i] = c->session && !c->fault && ci[i].car == CAR_CHARGE && ci[i].cable >= CABLE_MIN_DA;
        if (conns[i].test_left > 0 || conns[i].testing || conns[i].test_rest > 0 || conns[i].test_stop)
            demand[i] = 0;
        demand[i] = !wait_for_power(c) && demand[i] && !wait_for_sun(c);
    }
    if (demand[0] && demand[1] && conns[0].resumed && conns[1].resumed) {
        if (any_prio())
            demand[conns[0].prio ? 1 : 0] = 0;
        else if (ci[0].sched_open && ci[1].sched_open &&
                 sched_left(&conns[1], &ci[1], in->clock_min) < sched_left(&conns[0], &ci[0], in->clock_min))
            demand[0] = 0;
    }
    if (minute_ok(in->clock_min))
        clock_prev = in->clock_min;
    share_current(demand, ci, room_known, car_room, reserve > 0, run, want);
    first = conns[1].prio;
    for (n = 0; n < CONNS; n++) {
        i = n == 0 ? first : 1 - first;
        if (n > 0 && any_prio() && run[0] && run[1] && offer[first] < want[first]) {
            int32_t top = offer[first] / 2 > OFFER_MIN_DA ? offer[first] / 2 : OFFER_MIN_DA;
            if (want[i] > top)
                want[i] = top;
        }
        offer[i] = run[i] ? want[i] : 0;
        if (offer[i] > ci[i].cable)
            offer[i] = ci[i].cable;
        if (offer[i] > OFFER_MAX_DA)
            offer[i] = OFFER_MAX_DA;
        if (conns[i].solar && offer[i] > home.sun_ramp)
            offer[i] = home.sun_ramp;
        if (run[i]) {
            offer[i] = limit_heat(&conns[i], &conns[1 - i], car_room, offer[i]);
            conns[i].interrupted = 0;
            conns[i].started = 1;
            conns[i].resting = 0;
            conns[i].sun_rest = 0;
            conns[i].was_full = 0;
            if (ci[i].sched_open || !ci[i].sched)
                conns[i].sched_used = 1;
            used += ci[i].meas;
        }
        if (conns[i].testing)
            offer[i] = TEST_DA;
    }
    for (i = 0; i < CONNS; i++) {
        uint8_t grab = offer[1 - i] > 0 && ci[i].meas + offer[1 - i] > room;
        cut[i] = over_current(&conns[i], run[i], offer[i], ci[i].meas, used > car_room, grab);
    }
    for (i = 0; i < CONNS; i++) {
        if (cut[i]) {
            conns[i].session = 0;
            conns[i].prio = 0;
            run[i] = 0;
            offer[i] = 0;
        }
        conns[i].on = run[i];
        conns[i].offer = conns[i].testing ? 0 : offer[i];
        if (conns[i].on) {
            conns[i].locked = 1;
            if (conns[i].resumed && conns[1 - i].resumed)
                conns[1 - i].gap_wait = POWER_GAP_TICKS - 1;
            conns[i].resumed = 0;
        }
    }
    out->relay_a = conns[0].on || conns[0].testing;
    out->offer_a_da = offer[0];
    out->lamp_a = lamp(&conns[0], &ci[0]);
    out->relay_b = conns[1].on || conns[1].testing;
    out->offer_b_da = offer[1];
    out->lamp_b = lamp(&conns[1], &ci[1]);
    out->card_msg = reader.msg;
    out->lock_a = (conns[0].locked && !conns[0].fault) || conns[0].testing;
    out->user_a = conns[0].user;
    out->lock_b = (conns[1].locked && !conns[1].fault) || conns[1].testing;
    out->user_b = conns[1].user;
    out->fault_a = conns[0].fault;
    out->need_reset_a = conns[0].need_reset;
    out->fault_b = conns[1].fault;
    out->need_reset_b = conns[1].need_reset;
    out->prio_a = conns[0].prio;
    out->prio_b = conns[1].prio;
    out->service_on = service;
    out->test_on_a = conns[0].testing;
    out->test_on_b = conns[1].testing;
}

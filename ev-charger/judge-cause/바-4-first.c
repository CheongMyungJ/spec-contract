#include "controller.h"
#define CAR_NONE 0
#define CAR_DEMAND 2
#define CAR_FULL 3
#define OFFER_MIN_DA 60
#define OFFER_MAX_DA 320
#define OVER_MARGIN_DA 10
#define OVER_TICKS 50
#define REQUEST_TICKS 600
#define RAMP_DA 1
#define LIMIT_MIN_DA 100
#define LIMIT_MAX_DA 1000
#define LIMIT_SUBST_DA 200
#define LOAD_MAX_DA 1000
#define LOAD_HOLD_TICKS 600
#define RESUME_TICKS 100
#define LONG_REST_TICKS 3000
#define REST_WINDOW_TICKS 36000
#define JOIN_TICKS 10
#define TURN_TICKS 90
#define START_TURN_TICKS 290
#define REFILL_TICKS 5990
#define TURN_SPARE_DA 120
#define DAY_MIN 1440
typedef enum {
    ST_NONE = 0,
    ST_PLUGGED = 1,
    ST_CHARGING = 2,
    ST_DONE = 3,
    ST_WAITING = 4,
    ST_RESTING = 5
} state_t;
typedef struct {
    int32_t da;
    int known;
    int can_start;
} spare_t;
typedef enum {
    CAND_NO,
    CAND_CONTINUE,
    CAND_NEW,
    CAND_RESTED
} cand_t;
typedef enum {
    SCHED_OFF,
    SCHED_INSIDE,
    SCHED_OUTSIDE,
    SCHED_UNKNOWN
} sched_t;
typedef struct {
    int32_t car;
    int32_t start_btn;
    int32_t stop_btn;
    int32_t cable_da;
    int32_t meas_da;
    int32_t sched_on;
    int32_t sched_start_min;
    int32_t sched_end_min;
} conn_in_t;
typedef struct {
    state_t state;
    int prev_start;
    int prev_stop;
    int32_t offer_da;
    int32_t over_count;
    int32_t eased_ticks;
    int32_t wait_ticks;
    int32_t request_ticks;
    int32_t rest_age;
    int32_t rest_age2;
    int rest_long;
    int32_t spare_count;
    int joining;
    int32_t join_ticks;
    int refilled;
    int held;
    int32_t held_ticks;
    int sched_was_inside;
    int sched_due;
} conn_t;
enum { A, B, CONNS };
static conn_t conns[CONNS];
static int32_t load_da;
static int32_t load_age;
static int b_turn;
static int32_t b_turn_left;
static void age_tick(int32_t *age, int32_t max)
{
    if (*age <= max) {
        ++*age;
    }
}
static void forget_rests(conn_t *c)
{
    c->rest_age = REST_WINDOW_TICKS + 1;
    c->rest_age2 = REST_WINDOW_TICKS + 1;
}
void ctrl_init(void)
{
    int i;
    for (i = 0; i < CONNS; i++) {
        conn_t *c = &conns[i];
        c->state = ST_NONE;
        c->prev_start = 1;
        c->prev_stop = 0;
        c->offer_da = 0;
        c->over_count = 0;
        c->eased_ticks = OVER_TICKS + 1;
        c->wait_ticks = 0;
        c->request_ticks = 0;
        forget_rests(c);
        c->rest_long = 0;
        c->spare_count = 0;
        c->joining = 0;
        c->join_ticks = 0;
        c->refilled = 0;
        c->held = 0;
        c->held_ticks = 0;
        c->sched_was_inside = 0;
        c->sched_due = 0;
    }
    load_da = 0;
    load_age = LOAD_HOLD_TICKS + 1;
    b_turn = 0;
    b_turn_left = 0;
}
static spare_t read_spare(const ctrl_in_t *in)
{
    const int load_ok = in->home_load_da >= 0 && in->home_load_da <= LOAD_MAX_DA;
    const int limit_ok = in->home_limit_da >= LIMIT_MIN_DA && in->home_limit_da <= LIMIT_MAX_DA;
    spare_t spare;
    if (load_ok) {
        load_da = in->home_load_da;
        load_age = 0;
    } else {
        age_tick(&load_age, LOAD_HOLD_TICKS);
    }
    spare.da = (limit_ok ? in->home_limit_da : LIMIT_SUBST_DA) - load_da;
    spare.known = load_age <= LOAD_HOLD_TICKS;
    spare.can_start = load_ok && spare.da >= OFFER_MIN_DA;
    return spare;
}
static void begin_rest(conn_t *c)
{
    c->rest_long = c->rest_age2 <= REST_WINDOW_TICKS;
    c->rest_age2 = c->rest_age;
    c->rest_age = 0;
    c->spare_count = 0;
    c->state = ST_RESTING;
}
static int overcurrent_trip(conn_t *c, int32_t meas_da)
{
    if (meas_da > c->offer_da + OVER_MARGIN_DA) {
        c->over_count++;
    } else {
        c->over_count = 0;
    }
    return c->over_count > OVER_TICKS + 1;
}
static int trips_house(const conn_t *c, int32_t meas_da, int32_t other_meas_da, const spare_t *spare)
{
    return meas_da > c->offer_da + OVER_MARGIN_DA
        && c->eased_ticks > OVER_TICKS
        && spare->known
        && (int64_t)meas_da + other_meas_da > spare->da;
}
static int is_waiting(const conn_t *c)
{
    return c->state == ST_WAITING || c->state == ST_RESTING;
}
static int is_minute(int32_t t)
{
    return t >= 0 && t < DAY_MIN;
}
static sched_t read_sched(const conn_in_t *in, int32_t now)
{
    const int32_t start = in->sched_start_min;
    const int32_t end = in->sched_end_min;
    int inside;
    if (in->sched_on == 0) {
        return SCHED_OFF;
    }
    if (!is_minute(start) || !is_minute(end) || start == end) {
        return SCHED_OUTSIDE;
    }
    if (!is_minute(now)) {
        return SCHED_UNKNOWN;
    }
    if (start < end) {
        inside = now >= start && now < end;
    } else {
        inside = now >= start || now < end;
    }
    return inside ? SCHED_INSIDE : SCHED_OUTSIDE;
}
static int sched_request(conn_t *c, const conn_in_t *in, sched_t sched, int pressed)
{
    const int active = c->state == ST_CHARGING || is_waiting(c);
    const int was_inside = c->sched_was_inside;
    if (sched != SCHED_UNKNOWN) {
        c->sched_was_inside = sched == SCHED_INSIDE;
    }
    if (sched == SCHED_OFF || sched == SCHED_OUTSIDE) {
        c->sched_due = 0;
        return 0;
    }
    if (sched == SCHED_INSIDE ? !was_inside && !active : was_inside && active) {
        c->sched_due = 1;
    }
    if (in->car <= CAR_NONE || in->car > CAR_FULL) {
        c->sched_due = 1;
        return 0;
    }
    if (in->car == CAR_FULL || in->stop_btn != 0 || pressed) {
        c->sched_due = 0;
    }
    if (sched != SCHED_INSIDE || !c->sched_due) {
        return 0;
    }
    c->sched_due = 0;
    return 1;
}
static cand_t classify(conn_t *c, const conn_in_t *in, sched_t sched, int request, int house_trip)
{
    const int ready = in->car == CAR_DEMAND && in->cable_da >= OFFER_MIN_DA;
    if (in->car <= CAR_NONE || in->car > CAR_FULL) {
        c->state = ST_NONE;
        return CAND_NO;
    }
    if (in->car == CAR_FULL) {
        c->state = ST_DONE;
        return CAND_NO;
    }
    if (in->stop_btn != 0) {
        c->state = ST_PLUGGED;
        return CAND_NO;
    }
    if (sched == SCHED_OUTSIDE || sched == SCHED_UNKNOWN) {
        c->state = ST_PLUGGED;
        return CAND_NO;
    }
    if (c->state == ST_CHARGING) {
        if (overcurrent_trip(c, in->meas_da) || house_trip || !ready) {
            c->state = ST_PLUGGED;
            return CAND_NO;
        }
        return CAND_CONTINUE;
    }
    if (c->state == ST_RESTING) {
        if (request) {
            c->state = ST_PLUGGED;
            return CAND_NO;
        }
        return ready ? CAND_RESTED : CAND_NO;
    }
    if (request) {
        c->wait_ticks = 0;
        c->request_ticks = 0;
    } else if (c->state == ST_WAITING) {
        age_tick(&c->request_ticks, REFILL_TICKS);
        if (sched == SCHED_INSIDE || (c->held && ready)) {
            c->wait_ticks = 0;
        } else {
            age_tick(&c->wait_ticks, REQUEST_TICKS);
        }
        if (c->wait_ticks > REQUEST_TICKS && !(c->joining && ready)) {
            c->state = ST_PLUGGED;
            return CAND_NO;
        }
    } else {
        c->state = ST_PLUGGED;
        return CAND_NO;
    }
    c->state = ST_WAITING;
    return ready ? CAND_NEW : CAND_NO;
}
static int can_go(const conn_t *c, cand_t cand, const spare_t *spare)
{
    switch (cand) {
    case CAND_CONTINUE:
        return spare->known && spare->da >= OFFER_MIN_DA;
    case CAND_NEW:
        return spare->can_start;
    case CAND_RESTED:
        return c->spare_count > RESUME_TICKS
            && (!c->rest_long || c->rest_age >= LONG_REST_TICKS);
    default:
        return 0;
    }
}
static void join(conn_t *c, int was_joining)
{
    c->join_ticks = was_joining ? c->join_ticks + 1 : 0;
    if (c->join_ticks >= JOIN_TICKS) {
        c->state = ST_CHARGING;
    } else {
        c->joining = 1;
    }
}
static void update_hold(conn_t *c, cand_t cand, int other_continues)
{
    if (!is_waiting(c)) {
        c->held = 0;
    } else if (c->held) {
        age_tick(&c->held_ticks, REFILL_TICKS);
    } else if (c->refilled && cand == CAND_NEW && other_continues) {
        c->held = 1;
        c->held_ticks = c->request_ticks;
        c->wait_ticks = 0;
    }
}
static int is_holding(const conn_t *c)
{
    return c->held && c->held_ticks < REFILL_TICKS;
}
static void start_a_then_b(int32_t left)
{
    conns[A].state = ST_CHARGING;
    conns[B].held = 0;
    b_turn = 1;
    b_turn_left = left;
}
static void settle(const cand_t cand[CONNS], const int requested[CONNS], const spare_t *spare)
{
    int go[CONNS];
    int continues[CONNS];
    int was_joining[CONNS];
    int i;
    for (i = 0; i < CONNS; i++) {
        conn_t *c = &conns[i];
        go[i] = can_go(c, cand[i], spare);
        continues[i] = go[i] && cand[i] == CAND_CONTINUE;
        was_joining[i] = c->joining;
        c->joining = 0;
        if (cand[i] != CAND_NO && !go[i] && c->state != ST_RESTING) {
            begin_rest(c);
        }
    }
    if (!continues[A] || !is_waiting(&conns[B])) {
        b_turn = 0;
    }
    if (b_turn && b_turn_left > 0) {
        b_turn_left--;
    }
    update_hold(&conns[A], cand[A], continues[B]);
    if (!b_turn) {
        update_hold(&conns[B], cand[B], continues[A]);
    }
    if (go[A] && go[B]) {
        if (cand[A] == CAND_NEW && cand[B] == CAND_NEW && requested[A] && requested[B]) {
            start_a_then_b(START_TURN_TICKS);
            return;
        }
        if (cand[A] == CAND_RESTED && cand[B] == CAND_RESTED && spare->da >= TURN_SPARE_DA
            && !is_holding(&conns[A]) && !is_holding(&conns[B])) {
            start_a_then_b(TURN_TICKS);
            return;
        }
    }
    for (i = 0; i < CONNS; i++) {
        const int other = CONNS - 1 - i;
        if (!go[i] || cand[i] == CAND_CONTINUE) {
            continue;
        }
        if (is_holding(&conns[i]) && go[other] && !is_holding(&conns[other])) {
            continue;
        }
        if (!continues[other]) {
            conns[i].state = ST_CHARGING;
        } else if (!(i == B && b_turn && b_turn_left > 0)) {
            join(&conns[i], was_joining[i]);
        }
    }
}
static int32_t min_da(int32_t a, int32_t b)
{
    return a < b ? a : b;
}
static int32_t shared_offer(const conn_in_t in[CONNS], const cand_t cand[CONNS], int32_t spare_da)
{
    int32_t target = OFFER_MAX_DA;
    int32_t ceiling = OFFER_MAX_DA;
    int32_t n = 0;
    int i;
    for (i = 0; i < CONNS; i++) {
        const conn_t *c = &conns[i];
        if (c->state != ST_CHARGING && !c->joining) {
            continue;
        }
        n++;
        target = min_da(target, in[i].cable_da);
        if (c->state == ST_CHARGING && cand[i] == CAND_CONTINUE) {
            ceiling = min_da(ceiling, c->offer_da + RAMP_DA);
        }
    }
    if (n == 0) {
        return 0;
    }
    return min_da(min_da(target, spare_da / n), ceiling);
}
static void note_easing(conn_t *c, int32_t offer_da)
{
    age_tick(&c->eased_ticks, OVER_TICKS);
    if (offer_da < c->offer_da) {
        c->eased_ticks = 0;
    }
}
static int32_t lamp_of(state_t state)
{
    return state == ST_RESTING ? (int32_t)ST_WAITING : (int32_t)state;
}
void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    const conn_in_t cin[CONNS] = {
        { in->car_a, in->start_btn_a, in->stop_btn_a, in->cable_a_da, in->meas_a_da,
          in->sched_on_a, in->sched_start_a_min, in->sched_end_a_min },
        { in->car_b, in->start_btn_b, in->stop_btn_b, in->cable_b_da, in->meas_b_da,
          in->sched_on_b, in->sched_start_b_min, in->sched_end_b_min }
    };
    const spare_t spare = read_spare(in);
    const int both_charging = conns[A].state == ST_CHARGING && conns[B].state == ST_CHARGING;
    cand_t cand[CONNS];
    int requested[CONNS];
    int32_t offer_da;
    int i;
    for (i = 0; i < CONNS; i++) {
        conn_t *c = &conns[i];
        const int start = cin[i].start_btn == 1;
        const int stop = cin[i].stop_btn != 0;
        const sched_t sched = read_sched(&cin[i], in->clock_min);
        const int house_trip = both_charging
            && trips_house(c, cin[i].meas_da, cin[CONNS - 1 - i].meas_da, &spare);
        const int pressed = start && !stop && (!c->prev_start || c->prev_stop)
            && (sched == SCHED_OFF || sched == SCHED_INSIDE);
        requested[i] = sched_request(c, &cin[i], sched, pressed) || pressed;
        age_tick(&c->rest_age, REST_WINDOW_TICKS);
        age_tick(&c->rest_age2, REST_WINDOW_TICKS);
        if (!spare.can_start) {
            c->spare_count = 0;
        } else if (c->state == ST_RESTING) {
            age_tick(&c->spare_count, RESUME_TICKS);
        }
        cand[i] = classify(c, &cin[i], sched, requested[i], house_trip);
        if (c->state == ST_NONE) {
            forget_rests(c);
            c->refilled = 0;
        } else if (c->state == ST_DONE) {
            c->refilled = 1;
        }
        c->prev_start = start;
        c->prev_stop = stop;
    }
    settle(cand, requested, &spare);
    offer_da = shared_offer(cin, cand, spare.da);
    for (i = 0; i < CONNS; i++) {
        conn_t *c = &conns[i];
        if (c->state == ST_CHARGING) {
            note_easing(c, offer_da);
            c->offer_da = offer_da;
            c->refilled = 0;
        } else {
            c->offer_da = 0;
            c->over_count = 0;
            c->eased_ticks = OVER_TICKS + 1;
        }
    }
    out->relay_a = conns[A].state == ST_CHARGING;
    out->offer_a_da = conns[A].offer_da;
    out->lamp_a = lamp_of(conns[A].state);
    out->relay_b = conns[B].state == ST_CHARGING;
    out->offer_b_da = conns[B].offer_da;
    out->lamp_b = lamp_of(conns[B].state);
}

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
#define TURN_SPARE_DA 120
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
typedef struct {
    int32_t car;
    int32_t start_btn;
    int32_t stop_btn;
    int32_t cable_da;
    int32_t meas_da;
} conn_in_t;
typedef struct {
    state_t state;
    int prev_start;
    int prev_stop;
    int32_t offer_da;
    int32_t over_count;
    int32_t wait_ticks;
    int32_t rest_age;
    int32_t rest_age2;
    int rest_long;
    int32_t spare_count;
    int joining;
    int32_t join_ticks;
} conn_t;
enum { A, B, CONNS };
static conn_t conns[CONNS];
static int32_t load_da;
static int32_t load_age;
static int b_turn;
static int32_t b_turn_ticks;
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
        c->wait_ticks = 0;
        forget_rests(c);
        c->rest_long = 0;
        c->spare_count = 0;
        c->joining = 0;
        c->join_ticks = 0;
    }
    load_da = 0;
    load_age = LOAD_HOLD_TICKS + 1;
    b_turn = 0;
    b_turn_ticks = 0;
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
static cand_t classify(conn_t *c, const conn_in_t *in, int request)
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
    if (c->state == ST_CHARGING) {
        if (overcurrent_trip(c, in->meas_da) || !ready) {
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
    } else if (c->state == ST_WAITING) {
        age_tick(&c->wait_ticks, REQUEST_TICKS);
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
static void settle(const cand_t cand[CONNS], const spare_t *spare)
{
    int go[CONNS];
    int was_joining[CONNS];
    int i;
    for (i = 0; i < CONNS; i++) {
        conn_t *c = &conns[i];
        go[i] = can_go(c, cand[i], spare);
        was_joining[i] = c->joining;
        c->joining = 0;
        if (cand[i] != CAND_NO && !go[i] && c->state != ST_RESTING) {
            begin_rest(c);
        }
    }
    if (!(go[A] && cand[A] == CAND_CONTINUE) || conns[B].state != ST_RESTING) {
        b_turn = 0;
    }
    age_tick(&b_turn_ticks, TURN_TICKS);
    if (cand[A] == CAND_RESTED && cand[B] == CAND_RESTED && go[A] && go[B]
        && spare->da >= TURN_SPARE_DA) {
        conns[A].state = ST_CHARGING;
        b_turn = 1;
        b_turn_ticks = 0;
        return;
    }
    for (i = 0; i < CONNS; i++) {
        const int other = CONNS - 1 - i;
        if (!go[i] || cand[i] == CAND_CONTINUE) {
            continue;
        }
        if (!(go[other] && cand[other] == CAND_CONTINUE)) {
            conns[i].state = ST_CHARGING;
        } else if (!(i == B && b_turn && b_turn_ticks < TURN_TICKS)) {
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
static int32_t lamp_of(state_t state)
{
    return state == ST_RESTING ? (int32_t)ST_WAITING : (int32_t)state;
}
void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    const conn_in_t cin[CONNS] = {
        { in->car_a, in->start_btn_a, in->stop_btn_a, in->cable_a_da, in->meas_a_da },
        { in->car_b, in->start_btn_b, in->stop_btn_b, in->cable_b_da, in->meas_b_da }
    };
    const spare_t spare = read_spare(in);
    cand_t cand[CONNS];
    int32_t offer_da;
    int i;
    for (i = 0; i < CONNS; i++) {
        conn_t *c = &conns[i];
        const int start = cin[i].start_btn == 1;
        const int stop = cin[i].stop_btn != 0;
        const int request = start && !stop && (!c->prev_start || c->prev_stop);
        age_tick(&c->rest_age, REST_WINDOW_TICKS);
        age_tick(&c->rest_age2, REST_WINDOW_TICKS);
        if (!spare.can_start) {
            c->spare_count = 0;
        } else if (c->state == ST_RESTING) {
            age_tick(&c->spare_count, RESUME_TICKS);
        }
        cand[i] = classify(c, &cin[i], request);
        if (c->state == ST_NONE) {
            forget_rests(c);
        }
        c->prev_start = start;
        c->prev_stop = stop;
    }
    settle(cand, &spare);
    offer_da = shared_offer(cin, cand, spare.da);
    for (i = 0; i < CONNS; i++) {
        conn_t *c = &conns[i];
        if (c->state == ST_CHARGING) {
            c->offer_da = offer_da;
        } else {
            c->offer_da = 0;
            c->over_count = 0;
        }
    }
    out->relay_a = conns[A].state == ST_CHARGING;
    out->offer_a_da = conns[A].offer_da;
    out->lamp_a = lamp_of(conns[A].state);
    out->relay_b = conns[B].state == ST_CHARGING;
    out->offer_b_da = conns[B].offer_da;
    out->lamp_b = lamp_of(conns[B].state);
}

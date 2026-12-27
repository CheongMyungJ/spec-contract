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
typedef enum {
    ST_NONE,
    ST_WAIT,
    ST_JOIN,
    ST_CHARGE,
    ST_PAUSE,
    ST_HOPE
} state_t;
typedef struct {
    int32_t car;
    int start;
    int stop;
    int32_t cable_da;
    int32_t meas_da;
} conn_in_t;
typedef struct {
    state_t state;
    int prev_start;
    int rearm;
    int32_t wait_ticks;
    int32_t join_ticks;
    int32_t over_count;
    int32_t lowered_age;
    int32_t resume_count;
    int32_t pause_age;
    int32_t pause_age2;
    int pause_long;
    int32_t offer_da;
} conn_t;
static conn_t s_conn[CONNECTORS];
static int32_t s_home_count;
static int32_t s_share_da;
static int s_load_known;
static int32_t s_load_da;
static int32_t s_load_age;
static void forget_pauses(conn_t *c)
{
    c->pause_age = PAUSE_WINDOW_TICKS + 1;
    c->pause_age2 = PAUSE_WINDOW_TICKS + 1;
}
void ctrl_init(void)
{
    int i;
    for (i = 0; i < CONNECTORS; i++) {
        conn_t *c = &s_conn[i];
        c->state = ST_NONE;
        c->prev_start = 1;
        c->rearm = 0;
        c->wait_ticks = 0;
        c->join_ticks = 0;
        c->over_count = 0;
        c->lowered_age = LOWERED_TICKS + 1;
        c->resume_count = 0;
        forget_pauses(c);
        c->pause_long = 0;
        c->offer_da = 0;
    }
    s_home_count = 0;
    s_share_da = 0;
    s_load_known = 0;
    s_load_da = 0;
    s_load_age = 0;
}
static int32_t min32(int32_t a, int32_t b)
{
    return (a < b) ? a : b;
}
static void age(int32_t *ticks, int32_t limit)
{
    if (*ticks <= limit) {
        (*ticks)++;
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
static state_t begin(const conn_in_t *in)
{
    if (in->car == CAR_NOT_READY) {
        return ST_WAIT;
    }
    return (in->cable_da >= CABLE_MIN_DA) ? ST_HOPE : ST_NONE;
}
static state_t decide(conn_t *c, const conn_in_t *in, int trip)
{
    const int pressed = in->start && !c->prev_start;
    const int charging = (c->state == ST_CHARGE);
    const int rearm = c->rearm && in->start && in->car == CAR_REQUEST;
    c->rearm = 0;
    if (in->car != CAR_NOT_READY && in->car != CAR_REQUEST) {
        return ST_NONE;
    }
    if (charging && in->car == CAR_NOT_READY) {
        return ST_NONE;
    }
    if ((charging || c->state == ST_JOIN || c->state == ST_PAUSE) &&
        in->cable_da < CABLE_MIN_DA) {
        return ST_NONE;
    }
    if (trip) {
        return ST_NONE;
    }
    if (in->stop) {
        c->rearm = charging ? (in->start && c->prev_start) : rearm;
        return ST_NONE;
    }
    if (charging) {
        return ST_HOPE;
    }
    if (c->state == ST_PAUSE) {
        if (pressed) {
            return ST_NONE;
        }
        return (in->car == CAR_REQUEST) ? ST_HOPE : ST_PAUSE;
    }
    if (c->state == ST_JOIN) {
        c->wait_ticks = 0;
        return (in->car == CAR_REQUEST) ? ST_HOPE : ST_WAIT;
    }
    if (pressed || rearm) {
        c->wait_ticks = 0;
        return begin(in);
    }
    if (c->state == ST_WAIT && c->wait_ticks < WAIT_MAX_TICKS) {
        c->wait_ticks++;
        return begin(in);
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
static state_t settle(int me, const conn_in_t in[], int32_t spare, int resume, int other_goes_on)
{
    const conn_t *c = &s_conn[me];
    int32_t other_offer;
    if (spare < SPARE_MIN_DA) {
        return ST_PAUSE;
    }
    if (c->state == ST_CHARGE) {
        return ST_CHARGE;
    }
    if (c->state == ST_PAUSE && !resume) {
        return ST_PAUSE;
    }
    if (!other_goes_on) {
        return ST_CHARGE;
    }
    if (c->state == ST_JOIN) {
        return (c->join_ticks >= JOIN_TICKS) ? ST_CHARGE : ST_JOIN;
    }
    other_offer = min32(next_share(spare, CONNECTORS, 1),
                        min32(OFFER_MAX_DA, min32(in[0].cable_da, in[1].cable_da)));
    return (other_offer < s_conn[1 - me].offer_da) ? ST_JOIN : ST_CHARGE;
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
static int32_t common_offer(const conn_in_t in[], const state_t next[], int32_t spare)
{
    int32_t offer = OFFER_MAX_DA;
    int sharers = 0;
    int continuing = 0;
    int i;
    for (i = 0; i < CONNECTORS; i++) {
        if (next[i] == ST_CHARGE || next[i] == ST_JOIN) {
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
    return min32(offer, s_share_da);
}
static void enter(conn_t *c, const conn_in_t *in, state_t next, int32_t offer)
{
    const state_t prev = c->state;
    if (next != ST_CHARGE) {
        offer = 0;
    } else if (prev != ST_CHARGE) {
        c->lowered_age = LOWERED_TICKS + 1;
    } else if (offer < c->offer_da) {
        c->lowered_age = 0;
    }
    if (next == ST_PAUSE && prev != ST_PAUSE) {
        note_pause(c, prev == ST_CHARGE && s_load_known);
    }
    if (next == ST_JOIN && prev != ST_JOIN) {
        c->join_ticks = 0;
    }
    c->state = next;
    c->offer_da = offer;
    c->prev_start = in->start;
}
static int32_t lamp(state_t state, int32_t car)
{
    if (state == ST_CHARGE) {
        return LAMP_CHARGING;
    }
    if (state != ST_NONE) {
        return LAMP_WAITING;
    }
    if (car == CAR_FULL) {
        return LAMP_DONE;
    }
    return (car == CAR_NOT_READY || car == CAR_REQUEST) ? LAMP_PLUGGED : LAMP_OFF;
}
void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    const conn_in_t ci[CONNECTORS] = {
        { in->car_a, in->start_btn_a == 1, in->stop_btn_a != 0, in->cable_a_da, in->meas_a_da },
        { in->car_b, in->start_btn_b == 1, in->stop_btn_b != 0, in->cable_b_da, in->meas_b_da }
    };
    const int32_t spare = update_spare(in);
    int trip[CONNECTORS];
    int resume[CONNECTORS];
    int goes_on[CONNECTORS];
    state_t next[CONNECTORS];
    int32_t offer;
    int i;
    for (i = 0; i < CONNECTORS; i++) {
        conn_t *c = &s_conn[i];
        age(&c->pause_age, PAUSE_WINDOW_TICKS);
        age(&c->pause_age2, PAUSE_WINDOW_TICKS);
        age(&c->lowered_age, LOWERED_TICKS);
        age(&c->join_ticks, JOIN_TICKS);
        if (ci[i].car < CAR_NOT_READY || ci[i].car > CAR_FULL) {
            forget_pauses(c);
        }
    }
    find_trips(ci, spare, trip);
    for (i = 0; i < CONNECTORS; i++) {
        resume[i] = resume_ready(&s_conn[i], spare);
        next[i] = decide(&s_conn[i], &ci[i], trip[i]);
        goes_on[i] = (next[i] == ST_HOPE && s_conn[i].state == ST_CHARGE && spare >= SPARE_MIN_DA);
    }
    for (i = 0; i < CONNECTORS; i++) {
        if (next[i] == ST_HOPE) {
            next[i] = settle(i, ci, spare, resume[i], goes_on[1 - i]);
        }
    }
    offer = common_offer(ci, next, spare);
    for (i = 0; i < CONNECTORS; i++) {
        enter(&s_conn[i], &ci[i], next[i], offer);
    }
    out->relay_a = (s_conn[0].state == ST_CHARGE);
    out->offer_a_da = s_conn[0].offer_da;
    out->lamp_a = lamp(s_conn[0].state, ci[0].car);
    out->relay_b = (s_conn[1].state == ST_CHARGE);
    out->offer_b_da = s_conn[1].offer_da;
    out->lamp_b = lamp(s_conn[1].state, ci[1].car);
}

#include "controller.h"
#define CAR_NONE 0
#define CAR_CHARGE 2
#define CAR_FULL 3
#define LAMP_OFF 0
#define LAMP_PLUGGED 1
#define LAMP_CHARGING 2
#define LAMP_DONE 3
#define LAMP_WAITING 4
#define ROOM_MIN_DA 60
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
#define DAY_MIN 1440
typedef struct {
    uint8_t session;
    uint8_t by_sched;
    uint8_t sched_used;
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
} conn_t;
typedef struct {
    uint8_t room_ticks;
    int32_t ramp;
    int32_t last_load;
    uint16_t bad_ticks;
} home_t;
typedef struct {
    int32_t car;
    uint8_t start;
    uint8_t stop;
    int32_t cable;
    int32_t meas;
    uint8_t sched;
    uint8_t sched_open;
    uint8_t sched_armed;
} conn_in_t;
#define CONNS 2
#define CONN_INIT { .start_prev = 1, .rest_age = { UINT16_MAX, UINT16_MAX } }
static conn_t conns[CONNS] = { CONN_INIT, CONN_INIT };
static home_t home;
void ctrl_init(void)
{
    uint8_t i;
    for (i = 0; i < CONNS; i++)
        conns[i] = (conn_t)CONN_INIT;
    home = (home_t){ 0 };
}
static uint8_t home_room(const ctrl_in_t *in, int32_t *room)
{
    int32_t limit = in->home_limit_da;
    uint8_t on = conns[0].on || conns[1].on;
    if (in->home_load_da >= 0 && in->home_load_da <= HOME_MAX_DA) {
        home.last_load = in->home_load_da;
        home.bad_ticks = 0;
    } else if (home.bad_ticks <= LOAD_HOLD_TICKS) {
        home.bad_ticks++;
    }
    *room = 0;
    if (limit < 0 || limit > HOME_MAX_DA)
        return 0;
    if (home.bad_ticks > 0 && (!on || home.bad_ticks > LOAD_HOLD_TICKS))
        return 0;
    if (limit < HOME_LIMIT_MIN_DA)
        limit = HOME_LIMIT_DEFAULT_DA;
    *room = limit - home.last_load;
    return 1;
}
static uint8_t minute_ok(int32_t t)
{
    return t >= 0 && t < DAY_MIN;
}
static void read_schedule(conn_in_t *in, int32_t on, int32_t start, int32_t end, int32_t now)
{
    in->sched = on != 0;
    in->sched_armed = on != 0 && minute_ok(start) && minute_ok(end) && start != end;
    in->sched_open = in->sched_armed && minute_ok(now) &&
                     (start < end ? now >= start && now < end : now >= start || now < end);
}
static void begin_session(conn_t *c, uint8_t by_sched)
{
    c->session = 1;
    c->by_sched = by_sched;
    c->started = 0;
    c->done = 0;
    c->wait_ticks = 0;
    c->refill_wait = c->was_full ? REFILL_TICKS : 0;
}
static void update_session(conn_t *c, const conn_in_t *in)
{
    uint8_t pressed;
    if (!in->start || in->car == CAR_NONE)
        c->held_stop = 0;
    pressed = in->start && (!c->start_prev || (c->held_stop && c->stop_prev && !in->stop));
    c->start_prev = in->start;
    c->stop_prev = in->stop;
    if (!in->sched)
        c->by_sched = 0;
    if (!in->sched_open || in->car == CAR_NONE)
        c->sched_used = 0;
    if (in->car == CAR_NONE) {
        c->session = 0;
        c->done = 0;
        c->was_full = 0;
    } else if (in->car == CAR_FULL) {
        c->session = 0;
        c->done = 1;
        c->was_full = 1;
    } else if (in->sched && !in->sched_open) {
        c->session = 0;
        c->held_stop = 0;
    } else if (in->stop) {
        c->sched_used = in->sched_open;
        if (c->session && in->start)
            c->held_stop = 1;
        c->session = 0;
    } else {
        if (in->sched_open && !c->sched_used && !c->session)
            begin_session(c, 1);
        if (c->session && !c->resting && in->car != CAR_CHARGE) {
            if (c->started || (!c->by_sched && ++c->wait_ticks >= WAIT_TICKS))
                c->session = 0;
        }
        if (in->car == CAR_CHARGE)
            c->wait_ticks = 0;
        if (pressed && c->session && c->resting) {
            c->session = 0;
            c->sched_used = in->sched_open;
        } else if (pressed && c->session) {
            c->wait_ticks = 0;
        } else if (pressed) {
            begin_session(c, 0);
        }
    }
    if (!c->session) {
        c->resting = 0;
        c->refill_wait = 0;
        c->gap_wait = 0;
    }
}
static void begin_rest(conn_t *c)
{
    c->resting = 1;
    c->long_rest = 0;
    if (c->started) {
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
static uint8_t update_rest(const uint8_t *ready, uint8_t any_on, uint8_t room_known, int32_t room)
{
    uint8_t enough = room >= ROOM_MIN_DA;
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
static int32_t share_current(const uint8_t *demand, const conn_in_t *ci,
                             uint8_t room_known, int32_t room, uint8_t *run)
{
    uint8_t ready[CONNS];
    uint8_t joining[CONNS] = { 0, 0 };
    uint8_t any_on = 0;
    int32_t share = room;
    uint8_t i;
    for (i = 0; i < CONNS; i++) {
        const conn_t *other = &conns[1 - i];
        run[i] = 0;
        if (!demand[1 - i] || !(other->started || other->resting))
            conns[i].refill_wait = 0;
        ready[i] = demand[i] && conns[i].refill_wait == 0;
        if (ready[i] && conns[i].on)
            any_on = 1;
    }
    if (update_rest(ready, any_on, room_known, room)) {
        if (any_on) {
            for (i = 0; i < CONNS; i++)
                run[i] = ready[i] && conns[i].on;
        } else {
            run[0] = ready[0];
            run[1] = ready[1] && !ready[0];
            if (ready[0] && ready[1])
                conns[1].gap_wait = conns[0].resting || conns[0].started ||
                                    conns[1].resting || conns[1].started
                                    ? RESUME_GAP_TICKS : START_GAP_TICKS;
        }
        for (i = 0; i < CONNS; i++) {
            conn_t *c = &conns[i];
            const conn_t *other = &conns[1 - i];
            if (!demand[i] || run[i] || !run[1 - i] ||
                c->gap_wait > YIELD_TICKS || c->refill_wait > YIELD_TICKS)
                continue;
            if (!c->joining)
                c->yield_wait = other->offer > pair_share(ci, room) ? YIELD_TICKS : 0;
            joining[i] = 1;
            if (c->gap_wait == 0 && c->refill_wait == 0 && c->yield_wait == 0)
                run[i] = 1;
            else if (c->yield_wait > 0)
                c->yield_wait--;
            break;
        }
    }
    if ((run[0] && run[1]) || joining[0] || joining[1])
        share = pair_share(ci, room);
    home.ramp = any_on && share > home.ramp + RAMP_DA ? home.ramp + RAMP_DA : share;
    for (i = 0; i < CONNS; i++) {
        conns[i].joining = joining[i] && !run[i];
        if (conns[i].gap_wait > 0)
            conns[i].gap_wait--;
        if (conns[i].refill_wait > 0)
            conns[i].refill_wait--;
    }
    return home.ramp;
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
static uint8_t over_current(conn_t *c, int32_t offer, int32_t meas, uint8_t home_over, uint8_t grab)
{
    int32_t peak = record_offer(c, offer);
    if (offer == 0 || !(meas > offer + OVER_MARGIN_DA || (home_over && meas > offer))) {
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
static int32_t lamp(const conn_t *c, const conn_in_t *in)
{
    if (in->car == CAR_NONE)
        return LAMP_OFF;
    if (c->on)
        return LAMP_CHARGING;
    if (c->done)
        return LAMP_DONE;
    return c->session || (in->sched_armed && !in->sched_open) ? LAMP_WAITING : LAMP_PLUGGED;
}
void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    conn_in_t ci[CONNS] = {
        { .car = in->car_a, .start = in->start_btn_a != 0, .stop = in->stop_btn_a != 0,
          .cable = in->cable_a_da, .meas = in->meas_a_da },
        { .car = in->car_b, .start = in->start_btn_b != 0, .stop = in->stop_btn_b != 0,
          .cable = in->cable_b_da, .meas = in->meas_b_da },
    };
    uint8_t demand[CONNS];
    uint8_t run[CONNS];
    int32_t offer[CONNS];
    uint8_t cut[CONNS];
    int32_t room;
    uint8_t room_known = home_room(in, &room);
    int32_t share;
    int32_t used = 0;
    uint8_t i;
    read_schedule(&ci[0], in->sched_on_a, in->sched_start_a_min, in->sched_end_a_min, in->clock_min);
    read_schedule(&ci[1], in->sched_on_b, in->sched_start_b_min, in->sched_end_b_min, in->clock_min);
    for (i = 0; i < CONNS; i++) {
        conn_t *c = &conns[i];
        uint8_t k;
        for (k = 0; k < 2; k++)
            if (c->rest_age[k] < UINT16_MAX)
                c->rest_age[k]++;
        update_session(c, &ci[i]);
        demand[i] = c->session && ci[i].car == CAR_CHARGE && ci[i].cable >= CABLE_MIN_DA;
    }
    share = share_current(demand, ci, room_known, room, run);
    for (i = 0; i < CONNS; i++) {
        offer[i] = run[i] ? share : 0;
        if (offer[i] > ci[i].cable)
            offer[i] = ci[i].cable;
        if (offer[i] > OFFER_MAX_DA)
            offer[i] = OFFER_MAX_DA;
        if (offer[i] > 0) {
            conns[i].started = 1;
            conns[i].resting = 0;
            conns[i].was_full = 0;
            conns[i].sched_used = 1;
            used += ci[i].meas;
        }
    }
    for (i = 0; i < CONNS; i++) {
        uint8_t grab = offer[1 - i] > 0 && ci[i].meas + offer[1 - i] > room;
        cut[i] = over_current(&conns[i], offer[i], ci[i].meas, used > room, grab);
    }
    for (i = 0; i < CONNS; i++) {
        if (cut[i]) {
            conns[i].session = 0;
            offer[i] = 0;
        }
        conns[i].on = offer[i] > 0;
        conns[i].offer = offer[i];
    }
    out->relay_a = conns[0].on;
    out->offer_a_da = offer[0];
    out->lamp_a = lamp(&conns[0], &ci[0]);
    out->relay_b = conns[1].on;
    out->offer_b_da = offer[1];
    out->lamp_b = lamp(&conns[1], &ci[1]);
}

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
#define ROOM_CYCLES 100
#define REST_WINDOW_CYCLES 36000
#define LONG_REST_CYCLES 3000
#define RAMP_DA 1
#define LIMIT_MIN_DA 100
#define LIMIT_MAX_DA 1000
#define LIMIT_DEFAULT_DA 200
#define LOAD_MAX_DA 1000
#define LOAD_HOLD_CYCLES 600
enum { CAR_NONE = 0, CAR_NOT_READY = 1, CAR_REQUEST = 2, CAR_FULL = 3 };
enum { LAMP_WAIT = 4 };
typedef enum {
    ST_EMPTY = 0,
    ST_PLUGGED = 1,
    ST_CHARGING = 2,
    ST_DONE = 3,
    ST_WAITING = 4,
    ST_RESTING,
    ST_JOINING,
    ST_READY
} state_t;
typedef struct {
    int32_t car;
    int32_t start_btn;
    int32_t stop_btn;
    int32_t cable_da;
    int32_t meas_da;
} conn_in_t;
typedef struct {
    state_t state;
    int32_t prev_start_valid;
    int32_t offer_da;
    int32_t over_cycles;
    int32_t wait_cycles;
    int32_t join_cycles;
    int32_t join_from_rest;
    int32_t room_cycles;
    int32_t rest_age;
    int32_t older_rest_age;
    int32_t long_rest;
} conn_t;
static conn_t conns[CONNECTORS];
static int32_t last_load_da;
static int32_t bad_load_cycles;
static int32_t lowered_age;
void ctrl_init(void)
{
    static const conn_t initial = {
        .state = ST_EMPTY,
        .prev_start_valid = 1,
        .rest_age = REST_WINDOW_CYCLES + 1,
        .older_rest_age = REST_WINDOW_CYCLES + 1
    };
    for (int i = 0; i < CONNECTORS; i++) {
        conns[i] = initial;
    }
    last_load_da = 0;
    bad_load_cycles = LOAD_HOLD_CYCLES + 1;
    lowered_age = LOWERED_CYCLES + 1;
}
static int32_t min_da(int32_t a, int32_t b)
{
    return (a < b) ? a : b;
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
static int32_t half_share_da(const conn_in_t ci[CONNECTORS], int32_t room_da)
{
    return min_da(min_da(ci[0].cable_da, ci[1].cable_da), room_da / 2);
}
static int ends_anyway(const conn_in_t *ci, state_t *next)
{
    if (ci->car < CAR_NOT_READY || ci->car > CAR_FULL) {
        *next = ST_EMPTY;
    } else if (ci->car == CAR_FULL) {
        *next = ST_DONE;
    } else if (ci->stop_btn != 0 || ci->cable_da < CABLE_MIN_DA || ci->cable_da > CABLE_MAX_DA) {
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
        if (conns[i].state != ST_CHARGING || ci[i].car != CAR_REQUEST || ends_anyway(&ci[i], &ignored)) {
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
    c->room_cycles = 0;
    c->long_rest = (c->older_rest_age <= REST_WINDOW_CYCLES);
    c->older_rest_age = c->rest_age;
    c->rest_age = 0;
    return ST_RESTING;
}
static state_t next_state(conn_t *c, const conn_in_t *ci, int start_request, int has_room, int tripped)
{
    const int requesting = (ci->car == CAR_REQUEST);
    state_t next;
    if (ends_anyway(ci, &next)) {
        return next;
    }
    if (c->state == ST_CHARGING) {
        if (!requesting || tripped) {
            return ST_PLUGGED;
        }
        return has_room ? ST_CHARGING : begin_rest(c);
    }
    if (c->state == ST_RESTING || (c->state == ST_JOINING && c->join_from_rest)) {
        if (start_request) {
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
    if (start_request) {
        if (requesting) {
            return has_room ? ST_READY : begin_rest(c);
        }
        c->wait_cycles = 0;
        return ST_WAITING;
    }
    if (c->state == ST_WAITING) {
        c->wait_cycles++;
        if (requesting) {
            return has_room ? ST_READY : begin_rest(c);
        }
        return (c->wait_cycles >= WAIT_CYCLES) ? ST_PLUGGED : ST_WAITING;
    }
    return ST_PLUGGED;
}
static state_t join(conn_t *c, state_t other_next)
{
    if (other_next != ST_CHARGING) {
        return ST_CHARGING;
    }
    if (c->state == ST_JOINING) {
        c->join_cycles++;
    } else {
        c->join_cycles = 0;
        c->join_from_rest = (c->state == ST_RESTING);
    }
    return (c->join_cycles >= JOIN_CYCLES) ? ST_CHARGING : ST_JOINING;
}
static int32_t common_offer_da(const conn_in_t ci[CONNECTORS], const state_t next[CONNECTORS],
                               int32_t room_da)
{
    int32_t offer_da = room_da;
    int sharers = 0;
    for (int i = 0; i < CONNECTORS; i++) {
        if (next[i] == ST_CHARGING || next[i] == ST_JOINING) {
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
    const conn_in_t ci[CONNECTORS] = {
        { in->car_a, in->start_btn_a, in->stop_btn_a, in->cable_a_da, in->meas_a_da },
        { in->car_b, in->start_btn_b, in->stop_btn_b, in->cable_b_da, in->meas_b_da }
    };
    const int32_t room_da = update_room_da(in);
    const int has_room = (room_da >= ROOM_MIN_DA);
    state_t staged[CONNECTORS];
    state_t next[CONNECTORS];
    int32_t lamp[CONNECTORS];
    if (lowered_age <= LOWERED_CYCLES) {
        lowered_age++;
    }
    const int armed = instant_trip_armed(ci, room_da);
    for (int i = 0; i < CONNECTORS; i++) {
        conn_t *c = &conns[i];
        const int32_t start_valid = (ci[i].start_btn == 1 && ci[i].stop_btn == 0);
        const int start_request = (start_valid && !c->prev_start_valid);
        c->prev_start_valid = start_valid;
        const int over = is_over(c, &ci[i]);
        c->over_cycles = over ? c->over_cycles + 1 : 0;
        const int tripped = (c->over_cycles > OVER_MAX_CYCLES) || (over && armed);
        if (c->rest_age <= REST_WINDOW_CYCLES) {
            c->rest_age++;
        }
        if (c->older_rest_age <= REST_WINDOW_CYCLES) {
            c->older_rest_age++;
        }
        staged[i] = next_state(c, &ci[i], start_request, has_room, tripped);
    }
    for (int i = 0; i < CONNECTORS; i++) {
        next[i] = (staged[i] == ST_READY) ? join(&conns[i], staged[1 - i]) : staged[i];
    }
    const int32_t offer_da = common_offer_da(ci, next, room_da);
    for (int i = 0; i < CONNECTORS; i++) {
        conn_t *c = &conns[i];
        if (c->state == ST_CHARGING && next[i] == ST_CHARGING && offer_da < c->offer_da) {
            lowered_age = 0;
        }
        c->state = next[i];
        c->offer_da = (next[i] == ST_CHARGING) ? offer_da : 0;
        lamp[i] = (next[i] == ST_RESTING || next[i] == ST_JOINING) ? LAMP_WAIT : (int32_t)next[i];
    }
    out->relay_a = (conns[0].state == ST_CHARGING);
    out->offer_a_da = conns[0].offer_da;
    out->lamp_a = lamp[0];
    out->relay_b = (conns[1].state == ST_CHARGING);
    out->offer_b_da = conns[1].offer_da;
    out->lamp_b = lamp[1];
}

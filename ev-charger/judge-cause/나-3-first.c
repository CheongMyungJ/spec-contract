#include "controller.h"
#include <stdbool.h>
enum { CAR_NOT_READY = 1, CAR_REQUEST = 2, CAR_FULL = 3 };
enum { LAMP_OFF = 0, LAMP_PLUGGED = 1, LAMP_CHARGING = 2, LAMP_DONE = 3, LAMP_WAITING = 4 };
#define CABLE_MIN_DA 60
#define CABLE_MAX_DA 320
#define ROOM_MIN_DA 60
#define OFFER_STEP_DA 1
#define LIMIT_MIN_DA 100
#define LIMIT_MAX_DA 1000
#define LIMIT_DEFAULT_DA 200
#define LOAD_MIN_DA 0
#define LOAD_MAX_DA 1000
#define OVER_MARGIN_DA 10
#define OVER_LIMIT_TICKS 50u
#define WAIT_LIMIT_TICKS 600u
#define LOAD_HOLD_TICKS 600u
#define ROOM_HOLD_TICKS 100u
#define JOIN_TICKS 10u
#define PAUSE_WINDOW_TICKS 36000u
#define PAUSE_LONG_TICKS 3000u
#define CONN_COUNT 2
typedef enum {
    ST_IDLE,
    ST_WAIT,
    ST_PAUSE,
    ST_JOIN,
    ST_CHARGE,
    ST_DONE
} state_t;
typedef struct {
    int32_t car;
    bool start;
    bool stop;
    int32_t cable_da;
    int32_t meas_da;
} conn_in_t;
typedef struct {
    state_t state;
    bool prev_start;
    bool prev_stop;
    bool resume_armed;
    bool over_active;
    uint32_t over_ticks;
    uint32_t wait_ticks;
    uint32_t join_ticks;
    int32_t last_offer_da;
    bool paused;
    bool pause_from_charge;
    bool pause_long;
    uint32_t pause_age[2];
} conn_t;
static conn_t conns[CONN_COUNT];
static uint32_t room_ticks;
static int32_t good_load_da;
static uint32_t bad_load_ticks;
static int32_t prev_limit_da;
static void forget_pauses(conn_t *c)
{
    c->pause_age[0] = PAUSE_WINDOW_TICKS + 1u;
    c->pause_age[1] = PAUSE_WINDOW_TICKS + 1u;
}
void ctrl_init(void)
{
    for (int i = 0; i < CONN_COUNT; i++) {
        conns[i] = (conn_t){ .state = ST_IDLE };
        conns[i].prev_start = true;
        forget_pauses(&conns[i]);
    }
    room_ticks = 0;
    good_load_da = 0;
    bad_load_ticks = LOAD_HOLD_TICKS + 2u;
    prev_limit_da = 0;
}
static int32_t home_room(int32_t limit_da, int32_t load_da, bool *load_caused)
{
    const int32_t before_da = prev_limit_da;
    if (load_da >= LOAD_MIN_DA && load_da <= LOAD_MAX_DA) {
        good_load_da = load_da;
        bad_load_ticks = 0;
    } else if (bad_load_ticks <= LOAD_HOLD_TICKS + 1u) {
        bad_load_ticks++;
    }
    if (limit_da < LIMIT_MIN_DA) {
        limit_da = LIMIT_DEFAULT_DA;
    }
    prev_limit_da = limit_da;
    if (bad_load_ticks > LOAD_HOLD_TICKS + 1u || limit_da > LIMIT_MAX_DA) {
        *load_caused = false;
        return 0;
    }
    *load_caused = before_da - good_load_da < ROOM_MIN_DA;
    return limit_da - good_load_da;
}
static bool room_held(bool room_ok)
{
    if (!room_ok) {
        room_ticks = 0;
    } else if (room_ticks <= ROOM_HOLD_TICKS) {
        room_ticks++;
    }
    return room_ticks > ROOM_HOLD_TICKS;
}
static bool overcurrent_expired(conn_t *c, int32_t meas_da)
{
    if (c->state != ST_CHARGE || meas_da <= c->last_offer_da + OVER_MARGIN_DA) {
        c->over_active = false;
        return false;
    }
    if (!c->over_active) {
        c->over_active = true;
        c->over_ticks = 0;
    } else {
        c->over_ticks++;
    }
    return c->over_ticks > OVER_LIMIT_TICKS;
}
static bool start_signal(conn_t *c, bool start, bool stop, bool resume_allowed)
{
    bool pressed = start && !c->prev_start;
    if (stop && !c->prev_stop) {
        c->resume_armed = c->prev_start &&
                          (c->state == ST_CHARGE || c->state == ST_WAIT ||
                           c->state == ST_PAUSE || c->state == ST_JOIN);
    }
    if (!start || !resume_allowed) {
        c->resume_armed = false;
    }
    bool resumed = c->resume_armed && !stop;
    if (!stop) {
        c->resume_armed = false;
    }
    c->prev_start = start;
    c->prev_stop = stop;
    return pressed || resumed;
}
static void age_timers(conn_t *c)
{
    for (int i = 0; i < 2; i++) {
        if (c->pause_age[i] <= PAUSE_WINDOW_TICKS) {
            c->pause_age[i]++;
        }
    }
    if (c->state == ST_WAIT) {
        c->wait_ticks++;
    }
    if (c->state == ST_JOIN) {
        c->join_ticks++;
    }
}
static bool car_plugged(int32_t car)
{
    return car == CAR_NOT_READY || car == CAR_REQUEST || car == CAR_FULL;
}
static void new_request(conn_t *c)
{
    c->wait_ticks = 0;
    c->paused = false;
    c->pause_from_charge = false;
    c->pause_long = false;
}
static bool step_alone(conn_t *c, const conn_in_t *in)
{
    const bool plugged = car_plugged(in->car);
    const bool cable_ok = in->cable_da >= CABLE_MIN_DA && in->cable_da <= CABLE_MAX_DA;
    const bool ready = in->car == CAR_REQUEST;
    const bool over = overcurrent_expired(c, in->meas_da);
    const bool start = start_signal(c, in->start, in->stop,
                                    plugged && in->car != CAR_FULL && cable_ok);
    age_timers(c);
    if (!plugged) {
        forget_pauses(c);
        c->state = ST_IDLE;
        return false;
    }
    if (in->car == CAR_FULL) {
        c->state = ST_DONE;
        return false;
    }
    if (in->stop || !cable_ok) {
        c->state = ST_IDLE;
        return false;
    }
    switch (c->state) {
    case ST_CHARGE:
        if (!ready || over) {
            c->state = ST_IDLE;
            return false;
        }
        return true;
    case ST_PAUSE:
    case ST_JOIN:
        if (start && c->paused) {
            c->state = ST_IDLE;
            return false;
        }
        if (!ready) {
            c->state = ST_PAUSE;
            c->paused = true;
        }
        return ready;
    case ST_IDLE:
    case ST_WAIT:
    case ST_DONE:
    default:
        if (start) {
            new_request(c);
        } else if (c->state != ST_WAIT || c->wait_ticks > WAIT_LIMIT_TICKS) {
            c->state = ST_IDLE;
            return false;
        }
        if (!ready) {
            c->state = ST_WAIT;
        }
        return ready;
    }
}
static void enter_pause(conn_t *c, bool load_caused)
{
    if (c->state == ST_CHARGE) {
        c->pause_from_charge = true;
        c->pause_long = load_caused && c->pause_age[1] <= PAUSE_WINDOW_TICKS;
        if (load_caused) {
            c->pause_age[1] = c->pause_age[0];
            c->pause_age[0] = 0;
        }
    }
    c->state = ST_PAUSE;
    c->paused = true;
}
static bool may_start(const conn_t *c, bool held)
{
    if (!c->pause_from_charge) {
        return true;
    }
    return held && (!c->pause_long || c->pause_age[0] >= PAUSE_LONG_TICKS);
}
static void step_demand(conn_t *c, bool room_ok, bool held, bool load_caused,
                        bool other_charging)
{
    if (!room_ok) {
        enter_pause(c, load_caused);
    } else if (c->state == ST_CHARGE) {
    } else if (c->state != ST_JOIN && !may_start(c, held)) {
        enter_pause(c, load_caused);
    } else if (!other_charging || (c->state == ST_JOIN && c->join_ticks >= JOIN_TICKS)) {
        c->state = ST_CHARGE;
    } else if (c->state != ST_JOIN) {
        c->state = ST_JOIN;
        c->join_ticks = 0;
    }
}
static int32_t shared_offer(const conn_in_t in[], const bool was_charging[], int32_t room_da)
{
    int32_t sharers = 0;
    int32_t target_da = CABLE_MAX_DA;
    int32_t base_da = -1;
    for (int i = 0; i < CONN_COUNT; i++) {
        const conn_t *c = &conns[i];
        if (c->state != ST_CHARGE && c->state != ST_JOIN) {
            continue;
        }
        sharers++;
        if (in[i].cable_da < target_da) {
            target_da = in[i].cable_da;
        }
        if (c->state == ST_CHARGE && was_charging[i]) {
            base_da = c->last_offer_da;
        }
    }
    if (sharers == 0) {
        return 0;
    }
    if (room_da / sharers < target_da) {
        target_da = room_da / sharers;
    }
    if (base_da >= 0 && target_da > base_da) {
        target_da = base_da + OFFER_STEP_DA;
    }
    return target_da;
}
static int32_t lamp_of(state_t state, int32_t car)
{
    switch (state) {
    case ST_CHARGE:
        return LAMP_CHARGING;
    case ST_WAIT:
    case ST_PAUSE:
    case ST_JOIN:
        return LAMP_WAITING;
    case ST_DONE:
        return LAMP_DONE;
    case ST_IDLE:
    default:
        return car_plugged(car) ? LAMP_PLUGGED : LAMP_OFF;
    }
}
void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    const conn_in_t cin[CONN_COUNT] = {
        { in->car_a, in->start_btn_a != 0, in->stop_btn_a != 0, in->cable_a_da, in->meas_a_da },
        { in->car_b, in->start_btn_b != 0, in->stop_btn_b != 0, in->cable_b_da, in->meas_b_da },
    };
    bool load_caused;
    const int32_t room = home_room(in->home_limit_da, in->home_load_da, &load_caused);
    const bool room_ok = room >= ROOM_MIN_DA;
    const bool held = room_held(room_ok);
    bool was_charging[CONN_COUNT];
    bool demand[CONN_COUNT];
    bool keeps[CONN_COUNT];
    for (int i = 0; i < CONN_COUNT; i++) {
        was_charging[i] = conns[i].state == ST_CHARGE;
        demand[i] = step_alone(&conns[i], &cin[i]);
        keeps[i] = was_charging[i] && demand[i] && room_ok;
    }
    for (int i = 0; i < CONN_COUNT; i++) {
        if (demand[i]) {
            step_demand(&conns[i], room_ok, held, load_caused, keeps[1 - i]);
        }
    }
    const int32_t offer = shared_offer(cin, was_charging, room);
    for (int i = 0; i < CONN_COUNT; i++) {
        conns[i].last_offer_da = conns[i].state == ST_CHARGE ? offer : 0;
    }
    out->relay_a = conns[0].state == ST_CHARGE;
    out->offer_a_da = conns[0].last_offer_da;
    out->lamp_a = lamp_of(conns[0].state, in->car_a);
    out->relay_b = conns[1].state == ST_CHARGE;
    out->offer_b_da = conns[1].last_offer_da;
    out->lamp_b = lamp_of(conns[1].state, in->car_b);
}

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
#define TURN_RESUME_TICKS 100u
#define TURN_START_TICKS 300u
#define TURN_REFILL_TICKS 6000u
#define PAUSE_WINDOW_TICKS 36000u
#define PAUSE_LONG_TICKS 3000u
#define ROOM_TURN_DA 120
#define DAY_MINUTES 1440
#define CONN_COUNT 2
typedef enum {
    ST_IDLE,
    ST_WAIT,
    ST_PAUSE,
    ST_TURN,
    ST_JOIN,
    ST_BOOK,
    ST_CHARGE,
    ST_DONE
} state_t;
typedef enum {
    WIN_INVALID,
    WIN_NONE,
    WIN_OUT,
    WIN_IN
} window_t;
typedef struct {
    int32_t car;
    bool start;
    bool stop;
    int32_t cable_da;
    int32_t meas_da;
    bool sched_on;
    window_t window;
} conn_in_t;
typedef struct {
    bool accepted;
    bool fresh;
} request_t;
typedef struct {
    state_t state;
    bool prev_start;
    bool prev_stop;
    bool resume_armed;
    bool over_active;
    uint32_t over_ticks;
    uint32_t wait_ticks;
    bool wait_unlimited;
    uint32_t join_ticks;
    uint32_t turn_left;
    bool was_full;
    int32_t last_offer_da;
    int32_t cut_from_da;
    uint32_t cut_ticks;
    bool paused;
    bool pause_from_charge;
    bool booked;
    bool window_done;
    bool skip_next;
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
        conns[i].window_done = true;
        forget_pauses(&conns[i]);
    }
    room_ticks = 0;
    good_load_da = 0;
    bad_load_ticks = LOAD_HOLD_TICKS + 2u;
    prev_limit_da = 0;
}
static bool minute_ok(int32_t minute)
{
    return minute >= 0 && minute < DAY_MINUTES;
}
static window_t window_of(int32_t now, int32_t start, int32_t end)
{
    if (!minute_ok(now) || !minute_ok(start) || !minute_ok(end)) {
        return WIN_INVALID;
    }
    if (start == end) {
        return WIN_NONE;
    }
    const bool inside = start < end ? (now >= start && now < end)
                                    : (now >= start || now < end);
    return inside ? WIN_IN : WIN_OUT;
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
static bool overload(const conn_t *c, int32_t meas_da, bool sum_over)
{
    int32_t allowed_da = c->last_offer_da;
    if (c->cut_from_da > allowed_da) {
        allowed_da = c->cut_from_da;
    }
    return sum_over && meas_da > allowed_da + OVER_MARGIN_DA;
}
static void record_offer(conn_t *c, int32_t offer_da)
{
    c->cut_ticks++;
    if (offer_da == 0 || c->cut_ticks > OVER_LIMIT_TICKS) {
        c->cut_from_da = 0;
    }
    if (offer_da != 0 && offer_da < c->last_offer_da) {
        if (c->last_offer_da > c->cut_from_da) {
            c->cut_from_da = c->last_offer_da;
        }
        c->cut_ticks = 0;
    }
    c->last_offer_da = offer_da;
}
static bool start_signal(conn_t *c, bool start, bool stop, bool resume_allowed)
{
    const bool pressed = start && !c->prev_start;
    if (stop && !c->prev_stop) {
        c->resume_armed = c->prev_start &&
                          (c->state == ST_CHARGE || c->state == ST_WAIT ||
                           c->state == ST_PAUSE || c->state == ST_TURN ||
                           c->state == ST_JOIN);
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
    if (c->turn_left > 0) {
        c->turn_left--;
    }
}
static bool car_plugged(int32_t car)
{
    return car == CAR_NOT_READY || car == CAR_REQUEST || car == CAR_FULL;
}
static void new_request(conn_t *c, bool booking)
{
    c->booked = booking || (c->state == ST_WAIT && c->booked);
    c->wait_ticks = 0;
    c->turn_left = 0;
    c->paused = false;
    c->pause_from_charge = false;
    c->pause_long = false;
}
static void update_booking(conn_t *c, const conn_in_t *in, bool cable_ok)
{
    if (in->window == WIN_IN) {
        if (c->skip_next || in->stop || in->car == CAR_FULL) {
            c->window_done = true;
        }
        c->skip_next = false;
        return;
    }
    if (in->window != WIN_INVALID) {
        c->window_done = false;
    }
    if (c->state == ST_BOOK && in->car != CAR_FULL && cable_ok && in->stop) {
        c->skip_next = true;
    }
}
static bool step_table(conn_t *c, const conn_in_t *in, bool overloaded, request_t *req)
{
    const bool plugged = car_plugged(in->car);
    const bool cable_ok = in->cable_da >= CABLE_MIN_DA && in->cable_da <= CABLE_MAX_DA;
    const bool ready = in->car == CAR_REQUEST;
    const bool over = overcurrent_expired(c, in->meas_da) || overloaded;
    const bool pressed = in->start && !c->prev_start;
    const bool start = start_signal(c, in->start, in->stop,
                                    plugged && in->car != CAR_FULL && cable_ok);
    age_timers(c);
    *req = (request_t){ false, false };
    if (!plugged) {
        forget_pauses(c);
        c->was_full = false;
        c->window_done = false;
        c->skip_next = false;
        c->state = ST_IDLE;
        return false;
    }
    update_booking(c, in, cable_ok);
    const bool booking = in->sched_on && in->window == WIN_IN && !c->window_done;
    if (booking || c->wait_unlimited) {
        c->wait_ticks = 0;
    }
    c->wait_unlimited = booking;
    if (in->car == CAR_FULL) {
        c->was_full = true;
        c->state = ST_DONE;
        return false;
    }
    if (in->stop || !cable_ok) {
        c->state = ST_IDLE;
        return false;
    }
    if (in->sched_on && in->window != WIN_IN) {
        c->state = ST_BOOK;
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
    case ST_TURN:
    case ST_JOIN:
        if (start && c->paused) {
            c->window_done = c->window_done || in->window == WIN_IN;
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
    case ST_BOOK:
    case ST_DONE:
    default:
        {
            const bool auto_start = booking && c->state != ST_WAIT;
            if (start || auto_start) {
                new_request(c, auto_start);
                req->accepted = true;
                req->fresh = pressed || auto_start;
            } else if (c->state != ST_WAIT || c->wait_ticks > WAIT_LIMIT_TICKS) {
                c->state = ST_IDLE;
                return false;
            }
        }
        if (!ready) {
            c->state = ST_WAIT;
        }
        return ready;
    }
}
static bool step_alone(conn_t *c, const conn_in_t *in, bool overloaded, request_t *req)
{
    const bool was_charging = c->state == ST_CHARGE;
    const bool demand = step_table(c, in, overloaded, req);
    if (was_charging && !demand && in->window == WIN_IN && car_plugged(in->car)) {
        c->window_done = true;
    }
    return demand;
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
static bool needs_hold(const conn_t *c)
{
    return c->pause_from_charge || (c->booked && c->paused);
}
static bool may_start(const conn_t *c, bool held)
{
    if (!needs_hold(c)) {
        return true;
    }
    return held && (!c->pause_long || c->pause_age[0] >= PAUSE_LONG_TICKS);
}
static void set_turns(const bool was_charging[], const bool demand[], const request_t req[],
                      int32_t room_da, bool held)
{
    conn_t *const a = &conns[0];
    conn_t *const b = &conns[1];
    for (int i = 0; i < CONN_COUNT; i++) {
        conn_t *c = &conns[i];
        const int other = 1 - i;
        if (req[i].accepted && c->was_full && was_charging[other] && demand[other]) {
            c->turn_left = TURN_REFILL_TICKS;
        } else if (!demand[other] && conns[other].state != ST_PAUSE) {
            c->turn_left = 0;
        }
    }
    if (room_da < ROOM_MIN_DA || !demand[0] || !demand[1] || was_charging[0] || was_charging[1]) {
        return;
    }
    if (req[0].fresh && req[1].fresh) {
        b->turn_left = TURN_START_TICKS;
    } else if (a->state == ST_PAUSE && needs_hold(a) && may_start(a, held) &&
               b->state == ST_PAUSE && needs_hold(b) && may_start(b, held)) {
        a->turn_left = 0;
        b->turn_left = room_da >= ROOM_TURN_DA ? TURN_RESUME_TICKS : 0u;
    }
}
static void step_demand(conn_t *c, bool room_ok, bool held, bool load_caused,
                        bool other_charging)
{
    if (!room_ok) {
        enter_pause(c, load_caused);
    } else if (c->state == ST_CHARGE) {
    } else if (c->state != ST_JOIN && !may_start(c, held)) {
        enter_pause(c, load_caused);
    } else if (c->state != ST_JOIN && c->turn_left > (other_charging ? JOIN_TICKS : 0u)) {
        c->state = ST_TURN;
    } else if (!other_charging || (c->state == ST_JOIN && c->join_ticks >= JOIN_TICKS)) {
        c->state = ST_CHARGE;
        c->was_full = false;
        c->turn_left = 0;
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
static int32_t lamp_of(const conn_t *c, const conn_in_t *in)
{
    switch (c->state) {
    case ST_BOOK:
        return in->window == WIN_OUT && !c->skip_next ? LAMP_WAITING : LAMP_PLUGGED;
    case ST_CHARGE:
        return LAMP_CHARGING;
    case ST_WAIT:
    case ST_PAUSE:
    case ST_TURN:
    case ST_JOIN:
        return LAMP_WAITING;
    case ST_DONE:
        return LAMP_DONE;
    case ST_IDLE:
    default:
        return car_plugged(in->car) ? LAMP_PLUGGED : LAMP_OFF;
    }
}
void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    const conn_in_t cin[CONN_COUNT] = {
        { in->car_a, in->start_btn_a != 0, in->stop_btn_a != 0, in->cable_a_da, in->meas_a_da,
          in->sched_on_a != 0,
          window_of(in->clock_min, in->sched_start_a_min, in->sched_end_a_min) },
        { in->car_b, in->start_btn_b != 0, in->stop_btn_b != 0, in->cable_b_da, in->meas_b_da,
          in->sched_on_b != 0,
          window_of(in->clock_min, in->sched_start_b_min, in->sched_end_b_min) },
    };
    bool load_caused;
    const int32_t room = home_room(in->home_limit_da, in->home_load_da, &load_caused);
    const bool room_ok = room >= ROOM_MIN_DA;
    const bool held = room_held(room_ok);
    const bool sum_over = conns[0].state == ST_CHARGE && conns[1].state == ST_CHARGE &&
                          (int64_t)cin[0].meas_da + cin[1].meas_da > room;
    bool was_charging[CONN_COUNT];
    request_t req[CONN_COUNT];
    bool demand[CONN_COUNT];
    bool keeps[CONN_COUNT];
    for (int i = 0; i < CONN_COUNT; i++) {
        was_charging[i] = conns[i].state == ST_CHARGE;
        demand[i] = step_alone(&conns[i], &cin[i],
                               overload(&conns[i], cin[i].meas_da, sum_over), &req[i]);
        keeps[i] = was_charging[i] && demand[i] && room_ok;
    }
    set_turns(was_charging, demand, req, room, held);
    for (int i = 0; i < CONN_COUNT; i++) {
        if (demand[i]) {
            step_demand(&conns[i], room_ok, held, load_caused, keeps[1 - i]);
        }
    }
    const int32_t offer = shared_offer(cin, was_charging, room);
    for (int i = 0; i < CONN_COUNT; i++) {
        record_offer(&conns[i], conns[i].state == ST_CHARGE ? offer : 0);
    }
    out->relay_a = conns[0].state == ST_CHARGE;
    out->offer_a_da = conns[0].last_offer_da;
    out->lamp_a = lamp_of(&conns[0], &cin[0]);
    out->relay_b = conns[1].state == ST_CHARGE;
    out->offer_b_da = conns[1].last_offer_da;
    out->lamp_b = lamp_of(&conns[1], &cin[1]);
}

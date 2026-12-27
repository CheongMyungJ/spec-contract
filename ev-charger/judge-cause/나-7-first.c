#include "controller.h"
#include <stdbool.h>
enum { CAR_NOT_READY = 1, CAR_REQUEST = 2, CAR_FULL = 3 };
enum { MSG_NONE = 0, MSG_ACCEPTED = 1, MSG_REJECTED = 2 };
enum { FAULT_NONE = 0, FAULT_LEAK = 1, FAULT_HEAT = 2 };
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
#define SOLAR_MIN_DA 60
#define SOLAR_MAX_DA 500
#define SUN_HOLD_TICKS 600u
#define BRIDGE_LIMIT_TICKS 6000u
#define DAY_MINUTES 1440
#define CARD_NONE 0
#define CARD_MAX 50
#define CARD_VALID_TICKS 6000u
#define MSG_HOLD_TICKS 30u
#define TEMP_FAULT_DC 900
#define TEMP_SENSOR_MIN_DC (-400)
#define TEMP_HOT_DC 800
#define TEMP_COOL_DC 750
#define DERATE_MIN_DA 60
#define FAULT_CLEAR_TICKS 600u
#define FAULT_COUNT_MAX 3u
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
    bool leak;
    int32_t temp_dc;
    bool solar;
} conn_in_t;
typedef struct {
    int32_t room_da;
    bool room_ok;
    bool room_held;
    bool pair_held;
    bool load_pause;
    bool load_yield;
    int32_t spare_da;
    bool sun_ok;
    bool sun_held;
} supply_t;
typedef struct {
    bool card_stop;
    bool pressed;
    bool resumed;
    bool auto_start;
    bool released;
} event_t;
typedef struct {
    bool accepted;
    bool fresh;
} request_t;
typedef struct {
    state_t state;
    bool prev_start;
    bool prev_stop;
    bool stop_void;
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
    bool waited_room;
    bool pause_from_charge;
    bool booked;
    bool window_done;
    bool skip_next;
    bool awaiting_window;
    bool pause_long;
    uint32_t pause_age[2];
    int32_t user;
    bool confirmed;
    uint32_t user_age;
    int32_t booking_card;
    bool locked;
    bool prev_in_window;
    int32_t fault;
    uint32_t fault_count;
    uint32_t clear_ticks;
    bool need_reset;
    bool reset_block;
    bool hot;
    int32_t derate_da;
    uint32_t bridge_ticks;
    bool sun_blocked;
    bool yielding;
} conn_t;
static conn_t conns[CONN_COUNT];
static uint32_t room_ticks;
static uint32_t pair_ticks;
static uint32_t sun_ticks;
static int32_t prev_room_da;
static int32_t good_load_da;
static uint32_t bad_load_ticks;
static int32_t prev_limit_da;
static int32_t waiting_card;
static uint32_t waiting_age;
static int32_t prev_card;
static int32_t card_msg;
static uint32_t msg_left;
static int32_t common_da;
static bool prev_reset;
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
        conns[i].prev_in_window = true;
        forget_pauses(&conns[i]);
    }
    waiting_card = CARD_NONE;
    waiting_age = 0;
    prev_card = CARD_NONE;
    card_msg = MSG_NONE;
    msg_left = 0;
    room_ticks = 0;
    pair_ticks = 0;
    sun_ticks = 0;
    prev_room_da = 0;
    good_load_da = 0;
    bad_load_ticks = LOAD_HOLD_TICKS + 2u;
    prev_limit_da = 0;
    common_da = 0;
    prev_reset = true;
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
static bool held_for(uint32_t *ticks, bool ok, uint32_t hold)
{
    if (!ok) {
        *ticks = 0;
    } else if (*ticks <= hold) {
        (*ticks)++;
    }
    return *ticks > hold;
}
static void read_room(int32_t limit_da, int32_t load_da, supply_t *s)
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
        s->room_da = 0;
        s->load_pause = false;
        s->load_yield = false;
        return;
    }
    s->room_da = limit_da - good_load_da;
    s->load_pause = before_da - good_load_da < ROOM_MIN_DA;
    s->load_yield = before_da - good_load_da < ROOM_TURN_DA && prev_room_da >= ROOM_TURN_DA;
}
static supply_t read_supply(const ctrl_in_t *in)
{
    supply_t s;
    read_room(in->home_limit_da, in->home_load_da, &s);
    prev_room_da = s.room_da;
    s.room_ok = s.room_da >= ROOM_MIN_DA;
    s.room_held = held_for(&room_ticks, s.room_ok, ROOM_HOLD_TICKS);
    s.pair_held = held_for(&pair_ticks, s.room_da >= ROOM_TURN_DA, ROOM_HOLD_TICKS);
    s.spare_da = in->solar_spare_da;
    if (s.spare_da < 0 || s.spare_da > SOLAR_MAX_DA) {
        s.spare_da = 0;
    }
    s.sun_ok = s.spare_da >= SOLAR_MIN_DA;
    s.sun_held = held_for(&sun_ticks, s.sun_ok, SUN_HOLD_TICKS);
    return s;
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
static bool cable_ok(int32_t cable_da)
{
    return cable_da >= CABLE_MIN_DA && cable_da <= CABLE_MAX_DA;
}
static void step_fault(conn_t *c, const conn_in_t *in, bool reset_pressed)
{
    int32_t cause = FAULT_NONE;
    if (in->leak) {
        cause = FAULT_LEAK;
    } else if (in->temp_dc > TEMP_FAULT_DC || in->temp_dc < TEMP_SENSOR_MIN_DC) {
        cause = FAULT_HEAT;
    }
    if (!car_plugged(in->car)) {
        c->fault_count = 0;
    }
    if (cause != FAULT_NONE) {
        if (c->fault == FAULT_NONE && car_plugged(in->car)) {
            c->fault_count++;
            c->need_reset = c->fault_count >= FAULT_COUNT_MAX;
        }
        c->fault = cause;
        c->clear_ticks = 0;
    } else if (c->need_reset) {
        if (reset_pressed) {
            c->need_reset = false;
            c->fault_count = 0;
            c->fault = FAULT_NONE;
        }
    } else if (c->fault != FAULT_NONE && ++c->clear_ticks > FAULT_CLEAR_TICKS) {
        c->fault = FAULT_NONE;
    }
    if (c->fault != FAULT_NONE) {
        c->locked = false;
    }
}
static int32_t derated(int32_t offer_da)
{
    return offer_da / 2 > DERATE_MIN_DA ? offer_da / 2 : DERATE_MIN_DA;
}
static void step_heat(conn_t *c, const conn_in_t *in)
{
    if (in->temp_dc > TEMP_HOT_DC) {
        if (!c->hot && c->state == ST_CHARGE) {
            c->derate_da = derated(c->last_offer_da);
        }
        c->hot = true;
    } else if (in->temp_dc < TEMP_COOL_DC) {
        c->hot = false;
    }
    if (!c->hot || !car_plugged(in->car)) {
        c->derate_da = 0;
    }
}
static bool is_waiting(state_t state)
{
    return state == ST_WAIT || state == ST_PAUSE || state == ST_TURN || state == ST_JOIN;
}
static void new_request(conn_t *c, bool booking)
{
    c->booked = booking || (c->state == ST_WAIT && c->booked);
    c->wait_ticks = 0;
    c->turn_left = 0;
    c->paused = false;
    c->waited_room = false;
    c->pause_from_charge = false;
    c->pause_long = false;
    c->bridge_ticks = 0;
    c->yielding = false;
}
static void update_booking(conn_t *c, const conn_in_t *in)
{
    const bool valid_stop = in->stop && !c->stop_void;
    if (in->window == WIN_IN) {
        if (c->skip_next || valid_stop || in->car == CAR_FULL) {
            c->window_done = true;
        }
        c->skip_next = false;
        return;
    }
    if (in->window != WIN_INVALID) {
        c->window_done = false;
    }
    if (c->state == ST_BOOK && in->car != CAR_FULL && cable_ok(in->cable_da) && valid_stop) {
        c->skip_next = true;
    }
}
static void update_reset_block(conn_t *c, const conn_in_t *in)
{
    if (in->window == WIN_IN) {
        if (c->need_reset && !c->prev_in_window) {
            c->reset_block = true;
        }
    } else if (in->window != WIN_INVALID) {
        c->reset_block = false;
    }
    if (!c->need_reset && !car_plugged(in->car)) {
        c->reset_block = false;
    }
}
static void begin_conn(conn_t *c, const conn_in_t *in)
{
    c->stop_void = in->stop && (c->stop_void || c->state == ST_CHARGE);
    update_reset_block(c, in);
    if (car_plugged(in->car)) {
        update_booking(c, in);
        return;
    }
    c->was_full = false;
    c->window_done = false;
    c->skip_next = false;
    c->user = CARD_NONE;
    c->confirmed = false;
    c->booking_card = CARD_NONE;
    c->locked = false;
}
static bool booking_live(const conn_t *c, const conn_in_t *in)
{
    return in->sched_on && in->window == WIN_IN && !c->window_done;
}
static void set_user(conn_t *c, int32_t card, uint32_t age)
{
    c->user = card;
    c->confirmed = false;
    c->user_age = age;
    if (waiting_card == card) {
        waiting_card = CARD_NONE;
    }
}
static void confirm_user(int i, int32_t card)
{
    conn_t *c = &conns[i];
    conn_t *other = &conns[1 - i];
    c->user = card;
    c->confirmed = true;
    c->booking_card = card;
    if (other->booking_card == card) {
        other->booking_card = CARD_NONE;
    }
    if (other->user == card && !other->confirmed) {
        other->user = CARD_NONE;
    }
    if (waiting_card == card) {
        waiting_card = CARD_NONE;
    }
}
static void expire_cards(void)
{
    for (int i = 0; i < CONN_COUNT; i++) {
        conn_t *c = &conns[i];
        if (c->user != CARD_NONE && !c->confirmed && ++c->user_age > CARD_VALID_TICKS) {
            c->user = CARD_NONE;
        }
    }
    if (waiting_card != CARD_NONE && ++waiting_age > CARD_VALID_TICKS) {
        waiting_card = CARD_NONE;
    }
}
static bool owner_card(conn_t *c, const conn_in_t *in)
{
    c->locked = false;
    if (!in->sched_on) {
        c->booking_card = CARD_NONE;
    }
    if (c->state == ST_CHARGE || is_waiting(c->state)) {
        c->user = CARD_NONE;
        c->confirmed = false;
        if (in->window == WIN_IN) {
            c->window_done = true;
        }
        return true;
    }
    if (!in->sched_on) {
        c->confirmed = false;
        c->user_age = 0;
    }
    return false;
}
static bool car_without_user(int i, const conn_in_t in[])
{
    return car_plugged(in[i].car) && conns[i].user == CARD_NONE;
}
static int32_t present_card(int32_t card, const conn_in_t in[], event_t ev[])
{
    int unconfirmed = 0;
    int last = 0;
    if (card < 1 || card > CARD_MAX) {
        return MSG_REJECTED;
    }
    for (int i = 0; i < CONN_COUNT; i++) {
        if (conns[i].confirmed && conns[i].user == card) {
            ev[i].card_stop = owner_card(&conns[i], &in[i]);
            return MSG_ACCEPTED;
        }
    }
    for (int i = 0; i < CONN_COUNT; i++) {
        if (conns[i].user == CARD_NONE || conns[i].confirmed) {
            continue;
        }
        if (conns[i].user == card) {
            conns[i].user_age = 0;
            return MSG_ACCEPTED;
        }
        unconfirmed++;
        last = i;
    }
    if (unconfirmed == 1 && !car_without_user(0, in) && !car_without_user(1, in)) {
        set_user(&conns[last], card, 0);
    } else {
        waiting_card = card;
        waiting_age = 0;
    }
    return MSG_ACCEPTED;
}
static void step_card_reader(int32_t card, const conn_in_t in[], event_t ev[])
{
    if (card != CARD_NONE) {
        if (card != prev_card) {
            card_msg = present_card(card, in, ev);
        }
        msg_left = MSG_HOLD_TICKS;
    } else if (msg_left > 0) {
        msg_left--;
    } else {
        card_msg = MSG_NONE;
    }
    prev_card = card;
}
static bool press_ok(const conn_t *c, const conn_in_t *in, const event_t *ev)
{
    return in->start && !c->prev_start && !in->stop && !ev->card_stop &&
           (in->car == CAR_NOT_READY || in->car == CAR_REQUEST) && cable_ok(in->cable_da);
}
static bool window_needs_card(const conn_t *c, const conn_in_t *in)
{
    return booking_live(c, in) && !c->prev_in_window && c->booking_card == CARD_NONE;
}
static void assign_waiting_card(const conn_in_t in[], const event_t ev[])
{
    const bool free_a = car_without_user(0, in);
    const bool free_b = car_without_user(1, in);
    int to;
    if (waiting_card == CARD_NONE || (!free_a && !free_b)) {
        return;
    }
    if (free_a != free_b) {
        to = free_a ? 0 : 1;
    } else if (window_needs_card(&conns[0], &in[0])) {
        to = 0;
    } else if (window_needs_card(&conns[1], &in[1])) {
        to = 1;
    } else if (press_ok(&conns[0], &in[0], &ev[0])) {
        to = 0;
    } else if (press_ok(&conns[1], &in[1], &ev[1])) {
        to = 1;
    } else {
        return;
    }
    set_user(&conns[to], waiting_card, waiting_age);
}
static bool resume_signal(conn_t *c, const conn_in_t *in, bool card_stop)
{
    if (in->stop && !c->prev_stop) {
        c->resume_armed = c->prev_start && is_waiting(c->state) && !card_stop;
    }
    if (!in->start || !car_plugged(in->car) || in->car == CAR_FULL || !cable_ok(in->cable_da)) {
        c->resume_armed = false;
    }
    const bool resumed = c->resume_armed && !in->stop;
    if (!in->stop) {
        c->resume_armed = false;
    }
    c->prev_start = in->start;
    c->prev_stop = in->stop;
    return resumed;
}
static void button_signals(int i, const conn_in_t *in, event_t *ev)
{
    conn_t *c = &conns[i];
    const bool pressed = press_ok(c, in, ev);
    const bool resumed = resume_signal(c, in, ev->card_stop);
    if (c->user == CARD_NONE) {
        return;
    }
    ev->pressed = pressed;
    ev->resumed = resumed;
    if (pressed || resumed) {
        confirm_user(i, c->user);
    }
}
static void booking_signals(int i, const conn_in_t *in, event_t *ev)
{
    const conn_t *c = &conns[i];
    const int32_t card = c->user != CARD_NONE ? c->user : c->booking_card;
    if (card == CARD_NONE || ev->card_stop || !car_plugged(in->car)) {
        return;
    }
    const bool due = booking_live(c, in) &&
                     (c->state == ST_IDLE || c->state == ST_BOOK || c->state == ST_DONE);
    ev->auto_start = due && !c->reset_block;
    ev->released = c->state == ST_BOOK && c->awaiting_window && !in->sched_on;
    if (due || ev->released) {
        confirm_user(i, card);
    }
}
static void step_cards(int32_t card, const conn_in_t in[], event_t ev[])
{
    for (int i = 0; i < CONN_COUNT; i++) {
        begin_conn(&conns[i], &in[i]);
    }
    expire_cards();
    step_card_reader(card, in, ev);
    assign_waiting_card(in, ev);
    for (int i = 0; i < CONN_COUNT; i++) {
        button_signals(i, &in[i], &ev[i]);
    }
    for (int i = 0; i < CONN_COUNT; i++) {
        booking_signals(i, &in[i], &ev[i]);
        conns[i].prev_in_window = in[i].window == WIN_IN;
    }
}
static bool step_table(conn_t *c, const conn_in_t *in, const event_t *ev, bool overloaded,
                       request_t *req)
{
    const bool ready = in->car == CAR_REQUEST;
    const bool over = overcurrent_expired(c, in->meas_da) || overloaded;
    age_timers(c);
    *req = (request_t){ false, false };
    if (!car_plugged(in->car)) {
        forget_pauses(c);
        c->state = ST_IDLE;
        return false;
    }
    const bool unlimited = booking_live(c, in) && !c->reset_block;
    if (unlimited || c->wait_unlimited) {
        c->wait_ticks = 0;
    }
    c->wait_unlimited = unlimited;
    if (in->car == CAR_FULL) {
        c->was_full = true;
        c->state = ST_DONE;
        return false;
    }
    if (ev->card_stop || (in->stop && !c->stop_void) || !cable_ok(in->cable_da)) {
        c->state = ST_IDLE;
        return false;
    }
    if (in->sched_on && in->window != WIN_IN) {
        c->state = ST_BOOK;
        c->awaiting_window = in->window == WIN_OUT && !c->skip_next;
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
        if (ev->pressed && c->waited_room && c->fault == FAULT_NONE) {
            c->window_done = c->window_done || in->window == WIN_IN;
            c->state = ST_IDLE;
            return false;
        }
        if (!ready) {
            if (c->state != ST_PAUSE && c->fault == FAULT_NONE) {
                c->waited_room = true;
            }
            c->state = ST_PAUSE;
            c->paused = true;
        }
        return ready;
    case ST_IDLE:
    case ST_WAIT:
    case ST_BOOK:
    case ST_DONE:
    default:
        if (ev->pressed || ev->resumed || ev->auto_start || ev->released) {
            new_request(c, ev->auto_start);
            req->accepted = true;
            req->fresh = ev->pressed || ev->auto_start || ev->released;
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
static bool step_alone(conn_t *c, const conn_in_t *in, const event_t *ev, bool overloaded,
                       request_t *req)
{
    const bool was_charging = c->state == ST_CHARGE;
    const bool demand = step_table(c, in, ev, overloaded, req);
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
static bool room_waited(const conn_t *c, bool held)
{
    if (!needs_hold(c)) {
        return true;
    }
    return held && (!c->pause_long || c->pause_age[0] >= PAUSE_LONG_TICKS);
}
static bool may_start(const conn_t *c, bool held)
{
    return c->fault == FAULT_NONE && !c->sun_blocked && room_waited(c, held);
}
static bool one_at_a_time(const conn_in_t in[], int32_t room_da)
{
    return in[0].solar != in[1].solar && room_da < ROOM_TURN_DA;
}
static void step_sun(const conn_in_t in[], const bool was_charging[], const bool demand[],
                     const supply_t *s)
{
    for (int i = 0; i < CONN_COUNT; i++) {
        conn_t *c = &conns[i];
        const conn_t *other = &conns[1 - i];
        if (!in[i].solar) {
            c->sun_blocked = false;
        } else if (!was_charging[i]) {
            c->sun_blocked = !s->sun_held;
        } else {
            const bool hand_over = demand[i] && s->room_ok && one_at_a_time(in, s->room_da) &&
                                   demand[1 - i] && other->fault == FAULT_NONE &&
                                   (was_charging[1 - i] || other->state == ST_JOIN ||
                                    room_waited(other, s->room_held));
            c->sun_blocked = !s->sun_ok && (c->bridge_ticks >= BRIDGE_LIMIT_TICKS || hand_over);
        }
    }
}
static void set_turns(const conn_in_t in[], const bool was_charging[], const bool demand[],
                      const request_t req[], const supply_t *s, bool sun_waited)
{
    conn_t *const a = &conns[0];
    conn_t *const b = &conns[1];
    for (int i = 0; i < CONN_COUNT; i++) {
        conn_t *c = &conns[i];
        const int other = 1 - i;
        if (conns[other].fault != FAULT_NONE || conns[other].sun_blocked) {
            c->turn_left = 0;
        } else if (req[i].accepted && c->was_full && was_charging[other] && demand[other]) {
            c->turn_left = TURN_REFILL_TICKS;
        } else if (!demand[other] && conns[other].state != ST_PAUSE) {
            c->turn_left = 0;
        }
    }
    if (!s->room_ok || !demand[0] || !demand[1] || was_charging[0] || was_charging[1] ||
        a->fault != FAULT_NONE || b->fault != FAULT_NONE || a->sun_blocked || b->sun_blocked ||
        one_at_a_time(in, s->room_da)) {
        return;
    }
    if (req[0].fresh && req[1].fresh) {
        b->turn_left = TURN_START_TICKS;
    } else if (a->state == ST_PAUSE && may_start(a, s->room_held) &&
               b->state == ST_PAUSE && may_start(b, s->room_held) &&
               (sun_waited || (needs_hold(a) && needs_hold(b)))) {
        const bool enough = s->room_da >= ROOM_TURN_DA &&
                            !(in[0].solar && in[1].solar && s->spare_da < ROOM_TURN_DA);
        a->turn_left = 0;
        b->turn_left = enough ? TURN_RESUME_TICKS : 0u;
    }
}
static bool must_yield(int i, const conn_in_t in[], const bool was_charging[], const bool demand[],
                       const supply_t *s)
{
    const conn_t *sun = &conns[1 - i];
    return !in[i].solar && demand[0] && demand[1] && s->room_ok && one_at_a_time(in, s->room_da) &&
           sun->fault == FAULT_NONE && !sun->sun_blocked &&
           (was_charging[1 - i] || sun->state == ST_JOIN ||
            (may_start(sun, s->room_held) && sun->turn_left == 0));
}
static void step_yield(conn_t *c, bool yields, bool sun_keeps, const supply_t *s)
{
    if (yields) {
        c->yielding = true;
    } else if (!sun_keeps || c->state != ST_PAUSE ||
               (needs_hold(c) ? s->pair_held : s->room_da >= ROOM_TURN_DA)) {
        c->yielding = false;
    }
}
typedef struct {
    bool yields;
    bool yield_counts;
    bool other_charging;
    bool solo;
} peer_t;
static void step_demand(conn_t *c, const supply_t *s, const peer_t *peer)
{
    const uint32_t turn_end = peer->other_charging && !peer->solo ? JOIN_TICKS : 0u;
    if (c->fault != FAULT_NONE) {
        enter_pause(c, false);
    } else if (!s->room_ok) {
        enter_pause(c, s->load_pause);
        c->waited_room = true;
    } else if (c->sun_blocked) {
        enter_pause(c, false);
        c->waited_room = true;
    } else if (peer->yields) {
        enter_pause(c, peer->yield_counts);
        c->waited_room = true;
    } else if (c->state == ST_CHARGE) {
    } else if (c->state != ST_JOIN && (c->yielding || !may_start(c, s->room_held))) {
        enter_pause(c, false);
        c->waited_room = true;
    } else if (c->state != ST_JOIN && c->turn_left > turn_end) {
        c->state = ST_TURN;
    } else if (!peer->other_charging || (c->state == ST_JOIN && c->join_ticks >= JOIN_TICKS)) {
        c->state = ST_CHARGE;
        c->was_full = false;
        c->waited_room = false;
        c->turn_left = 0;
    } else if (c->state != ST_JOIN) {
        c->state = ST_JOIN;
        c->join_ticks = 0;
    }
}
static void count_bridge(conn_t *c, bool solar, bool sun_ok)
{
    if (solar && !sun_ok && c->state == ST_CHARGE) {
        c->bridge_ticks++;
    }
}
static int32_t shared_offer(const conn_in_t in[], const bool was_charging[], const supply_t *s)
{
    int32_t sharers = 0;
    int32_t solar_sharers = 0;
    int32_t target_da = CABLE_MAX_DA;
    int32_t base_da = -1;
    for (int i = 0; i < CONN_COUNT; i++) {
        const conn_t *c = &conns[i];
        if (c->state != ST_CHARGE && c->state != ST_JOIN) {
            continue;
        }
        sharers++;
        if (in[i].solar) {
            solar_sharers++;
        }
        if (in[i].cable_da < target_da) {
            target_da = in[i].cable_da;
        }
        if (c->state == ST_CHARGE && was_charging[i]) {
            base_da = common_da;
        }
    }
    if (sharers == 0) {
        return 0;
    }
    if (s->room_da / sharers < target_da) {
        target_da = s->room_da / sharers;
    }
    if (solar_sharers > 0) {
        const int32_t usable_da = s->sun_ok ? s->spare_da : SOLAR_MIN_DA;
        if (usable_da / solar_sharers < target_da) {
            target_da = usable_da / solar_sharers;
        }
    }
    if (base_da >= 0 && target_da > base_da) {
        target_da = base_da + OFFER_STEP_DA;
    }
    return target_da;
}
static int32_t conn_offer(conn_t *c, bool was_charging)
{
    int32_t offer_da = common_da;
    if (c->hot && c->derate_da == 0) {
        c->derate_da = derated(common_da);
    }
    if (c->derate_da != 0 && offer_da > c->derate_da) {
        offer_da = c->derate_da;
    }
    if (was_charging && offer_da > c->last_offer_da + OFFER_STEP_DA) {
        offer_da = c->last_offer_da + OFFER_STEP_DA;
    }
    return offer_da;
}
static int32_t lamp_of(const conn_t *c, int32_t car)
{
    if (c->locked && c->state != ST_CHARGE && c->state != ST_DONE) {
        return LAMP_WAITING;
    }
    switch (c->state) {
    case ST_BOOK:
        return c->awaiting_window && c->booking_card != CARD_NONE ? LAMP_WAITING : LAMP_PLUGGED;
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
        return car_plugged(car) ? LAMP_PLUGGED : LAMP_OFF;
    }
}
static bool solar_applies(bool solar_on, bool sched_on, window_t window)
{
    return solar_on && !(sched_on && window == WIN_IN);
}
void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    const window_t win_a = window_of(in->clock_min, in->sched_start_a_min, in->sched_end_a_min);
    const window_t win_b = window_of(in->clock_min, in->sched_start_b_min, in->sched_end_b_min);
    const conn_in_t cin[CONN_COUNT] = {
        { in->car_a, in->start_btn_a != 0, in->stop_btn_a != 0, in->cable_a_da, in->meas_a_da,
          in->sched_on_a != 0, win_a, in->leak_a != 0, in->temp_a_dc,
          solar_applies(in->solar_on_a != 0, in->sched_on_a != 0, win_a) },
        { in->car_b, in->start_btn_b != 0, in->stop_btn_b != 0, in->cable_b_da, in->meas_b_da,
          in->sched_on_b != 0, win_b, in->leak_b != 0, in->temp_b_dc,
          solar_applies(in->solar_on_b != 0, in->sched_on_b != 0, win_b) },
    };
    const supply_t supply = read_supply(in);
    const bool sum_over = conns[0].state == ST_CHARGE && conns[1].state == ST_CHARGE &&
                          (int64_t)cin[0].meas_da + cin[1].meas_da > supply.room_da;
    const bool sun_waited = conns[0].sun_blocked && conns[1].sun_blocked;
    bool was_charging[CONN_COUNT];
    event_t ev[CONN_COUNT] = { { false, false, false, false, false },
                               { false, false, false, false, false } };
    request_t req[CONN_COUNT];
    bool demand[CONN_COUNT];
    bool yields[CONN_COUNT];
    bool keeps[CONN_COUNT];
    const bool reset_pressed = in->reset_btn != 0 && !prev_reset;
    prev_reset = in->reset_btn != 0;
    for (int i = 0; i < CONN_COUNT; i++) {
        step_fault(&conns[i], &cin[i], reset_pressed);
        step_heat(&conns[i], &cin[i]);
    }
    step_cards(in->card_id, cin, ev);
    for (int i = 0; i < CONN_COUNT; i++) {
        was_charging[i] = conns[i].state == ST_CHARGE;
        demand[i] = step_alone(&conns[i], &cin[i], &ev[i],
                               overload(&conns[i], cin[i].meas_da, sum_over), &req[i]);
    }
    step_sun(cin, was_charging, demand, &supply);
    set_turns(cin, was_charging, demand, req, &supply, sun_waited);
    for (int i = 0; i < CONN_COUNT; i++) {
        yields[i] = must_yield(i, cin, was_charging, demand, &supply);
        keeps[i] = was_charging[i] && demand[i] && supply.room_ok && !yields[i] &&
                   conns[i].fault == FAULT_NONE && !conns[i].sun_blocked;
    }
    for (int i = 0; i < CONN_COUNT; i++) {
        const int other = 1 - i;
        const peer_t peer = {
            .yields = yields[i],
            .yield_counts = was_charging[other] && supply.load_yield,
            .other_charging = keeps[other],
            .solo = one_at_a_time(cin, supply.room_da),
        };
        step_yield(&conns[i], yields[i], !cin[i].solar && cin[other].solar && keeps[other],
                   &supply);
        if (demand[i]) {
            step_demand(&conns[i], &supply, &peer);
        }
    }
    common_da = shared_offer(cin, was_charging, &supply);
    for (int i = 0; i < CONN_COUNT; i++) {
        count_bridge(&conns[i], cin[i].solar, supply.sun_ok);
        record_offer(&conns[i], conns[i].state == ST_CHARGE ? conn_offer(&conns[i], was_charging[i])
                                                            : 0);
        if (conns[i].state == ST_CHARGE) {
            conns[i].locked = true;
        }
    }
    out->relay_a = conns[0].state == ST_CHARGE;
    out->offer_a_da = conns[0].last_offer_da;
    out->lamp_a = lamp_of(&conns[0], in->car_a);
    out->relay_b = conns[1].state == ST_CHARGE;
    out->offer_b_da = conns[1].last_offer_da;
    out->lamp_b = lamp_of(&conns[1], in->car_b);
    out->card_msg = card_msg;
    out->lock_a = conns[0].locked;
    out->user_a = conns[0].user;
    out->lock_b = conns[1].locked;
    out->user_b = conns[1].user;
    out->fault_a = conns[0].fault;
    out->need_reset_a = conns[0].need_reset;
    out->fault_b = conns[1].fault;
    out->need_reset_b = conns[1].need_reset;
}

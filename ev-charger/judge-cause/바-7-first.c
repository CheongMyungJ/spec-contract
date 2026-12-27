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
#define REFILL_DONE_TICKS 6000
#define TURN_SPARE_DA 120
#define SOLAR_MAX_DA 500
#define SOLAR_RESUME_TICKS 600
#define TOPUP_TICKS 6000
#define SOLAR_WAIT_TICKS 864000
#define DAY_MIN 1440
#define CARD_MAX 50
#define CARD_TICKS 6000
#define CARD_MSG_TICKS 30
#define TEMP_FAULT_DC 900
#define TEMP_HOT_DC 800
#define TEMP_COOL_DC 750
#define TEMP_MIN_DC (-400)
#define FAULT_CLEAR_TICKS 600
#define FAULT_LIMIT 3
#define FAULT_NONE 0
#define FAULT_LEAK 1
#define FAULT_HEAT 2
#define MSG_NONE 0
#define MSG_ACCEPTED 1
#define MSG_REJECTED 2
enum { A, B, CONNS };
typedef enum {
    ST_NONE = 0,
    ST_PLUGGED = 1,
    ST_CHARGING = 2,
    ST_DONE = 3,
    ST_WAITING = 4,
    ST_RESTING = 5,
    ST_FAULT = 6
} state_t;
typedef enum {
    CARRY_NONE,
    CARRY_START,
    CARRY_REST
} carry_t;
typedef enum {
    FAULT_SAME,
    FAULT_BEGAN,
    FAULT_CLEARED,
    FAULT_RESET
} fault_event_t;
typedef struct {
    int32_t da;
    int known;
    int can_start;
} spare_t;
typedef struct {
    int on[CONNS];
    int32_t da;
    int enough_two;
} solar_t;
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
    SCHED_UNKNOWN,
    SCHED_NEVER
} sched_t;
typedef enum {
    AUTH_NONE,
    AUTH_TEMP,
    AUTH_FIRM,
    AUTH_SCHED
} auth_t;
typedef struct {
    int32_t car;
    int32_t start_btn;
    int32_t stop_btn;
    int32_t cable_da;
    int32_t meas_da;
    int32_t sched_on;
    int32_t sched_start_min;
    int32_t sched_end_min;
    int32_t leak;
    int32_t temp_dc;
    int32_t solar_on;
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
    int rest_solar;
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
    int sched_ahead;
    int sched_skip;
    int sched_expecting;
    int32_t user;
    auth_t auth;
    int32_t auth_ticks;
    int rearmed;
    int32_t user_age;
    int charged;
    int locked;
    int32_t fault;
    int32_t clear_count;
    int32_t fault_count;
    int need_reset;
    carry_t carry;
    int guarded;
    int hot;
    int became_hot;
    int32_t cap_da;
    int topping;
    int32_t topup_ticks;
} conn_t;
static conn_t conns[CONNS];
static int32_t common_da;
static int prev_reset;
static int32_t load_da;
static int32_t load_age;
static int32_t solar_ticks;
static int32_t solar_two_ticks;
static int b_turn;
static int32_t b_turn_left;
static int32_t prev_card;
static int32_t pending_card;
static int32_t pending_ticks;
static int32_t card_msg;
static int32_t card_msg_left;
static void age_tick(int32_t *age, int32_t max)
{
    if (*age <= max) {
        ++*age;
    }
}
static int32_t min_da(int32_t a, int32_t b)
{
    return a < b ? a : b;
}
static void forget_rests(conn_t *c)
{
    c->rest_age = REST_WINDOW_TICKS + 1;
    c->rest_age2 = REST_WINDOW_TICKS + 1;
}
static void clear_auth(conn_t *c)
{
    c->user = 0;
    c->auth = AUTH_NONE;
    c->auth_ticks = 0;
    c->rearmed = 0;
    c->user_age = 0;
    c->charged = 0;
    c->sched_skip = 0;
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
        c->rest_solar = 0;
        c->spare_count = 0;
        c->joining = 0;
        c->join_ticks = 0;
        c->refilled = 0;
        c->held = 0;
        c->held_ticks = 0;
        c->sched_was_inside = 0;
        c->sched_due = 0;
        c->sched_ahead = 0;
        c->sched_expecting = 0;
        clear_auth(c);
        c->locked = 0;
        c->fault = FAULT_NONE;
        c->clear_count = 0;
        c->fault_count = 0;
        c->need_reset = 0;
        c->carry = CARRY_NONE;
        c->guarded = 0;
        c->hot = 0;
        c->became_hot = 0;
        c->cap_da = 0;
        c->topping = 0;
        c->topup_ticks = 0;
    }
    common_da = 0;
    prev_reset = 1;
    load_da = 0;
    load_age = LOAD_HOLD_TICKS + 1;
    solar_ticks = 0;
    solar_two_ticks = 0;
    b_turn = 0;
    b_turn_left = 0;
    prev_card = 0;
    pending_card = 0;
    pending_ticks = 0;
    card_msg = MSG_NONE;
    card_msg_left = 0;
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
static solar_t read_solar(int32_t solar_da, const conn_in_t in[CONNS], const sched_t sched[CONNS],
                          const spare_t *spare)
{
    solar_t solar;
    int i;
    for (i = 0; i < CONNS; i++) {
        solar.on[i] = in[i].solar_on != 0 && sched[i] != SCHED_INSIDE;
    }
    solar.da = solar_da >= 0 && solar_da <= SOLAR_MAX_DA ? solar_da : 0;
    solar.enough_two = spare->known && spare->da >= OFFER_MIN_DA
        && solar.da / 2 >= min_da(OFFER_MIN_DA, spare->da / 2);
    if (solar.da >= OFFER_MIN_DA) {
        age_tick(&solar_ticks, SOLAR_RESUME_TICKS);
    } else {
        solar_ticks = 0;
    }
    if (solar.enough_two) {
        age_tick(&solar_two_ticks, SOLAR_RESUME_TICKS);
    } else {
        solar_two_ticks = 0;
    }
    return solar;
}
static void begin_rest(conn_t *c, int for_solar)
{
    c->rest_solar = for_solar;
    if (!for_solar) {
        c->rest_long = c->rest_age2 <= REST_WINDOW_TICKS;
        c->rest_age2 = c->rest_age;
        c->rest_age = 0;
    }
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
        return SCHED_NEVER;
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
static int no_car(const conn_in_t *in)
{
    return in->car <= CAR_NONE || in->car > CAR_FULL;
}
static int can_request(const conn_in_t *in)
{
    return !no_car(in) && in->car != CAR_FULL;
}
static void update_hot(conn_t *c, int32_t temp_dc)
{
    const int was_hot = c->hot;
    if (temp_dc > TEMP_HOT_DC) {
        c->hot = 1;
    } else if (temp_dc >= TEMP_MIN_DC && temp_dc < TEMP_COOL_DC) {
        c->hot = 0;
    }
    c->became_hot = c->hot && !was_hot;
}
static int32_t fault_cause(const conn_in_t *in)
{
    if (in->leak != 0) {
        return FAULT_LEAK;
    }
    return in->temp_dc > TEMP_FAULT_DC || in->temp_dc < TEMP_MIN_DC ? FAULT_HEAT : FAULT_NONE;
}
static fault_event_t update_fault(conn_t *c, const conn_in_t *in, int reset_pressed)
{
    const int32_t cause = fault_cause(in);
    const int began = c->fault == FAULT_NONE && cause != FAULT_NONE;
    fault_event_t event;
    if (no_car(in)) {
        c->fault_count = 0;
    } else if (began) {
        c->fault_count++;
    }
    if (cause != FAULT_NONE) {
        c->fault = cause;
        c->clear_count = 0;
        if (!began) {
            return FAULT_SAME;
        }
        c->need_reset = c->fault_count >= FAULT_LIMIT;
        if (c->locked && !c->need_reset && (c->state == ST_CHARGING || is_waiting(c))) {
            c->guarded = 1;
        }
        c->locked = 0;
        return FAULT_BEGAN;
    }
    if (c->fault == FAULT_NONE) {
        return FAULT_SAME;
    }
    age_tick(&c->clear_count, FAULT_CLEAR_TICKS);
    if (c->need_reset) {
        if (!reset_pressed) {
            return FAULT_SAME;
        }
        c->fault_count = 0;
        event = FAULT_RESET;
    } else {
        if (c->clear_count <= FAULT_CLEAR_TICKS) {
            return FAULT_SAME;
        }
        event = FAULT_CLEARED;
    }
    c->fault = FAULT_NONE;
    c->need_reset = 0;
    c->state = c->carry == CARRY_REST ? ST_RESTING : ST_PLUGGED;
    return event;
}
static void expire_cards(const conn_in_t in[CONNS])
{
    int i;
    for (i = 0; i < CONNS; i++) {
        conn_t *c = &conns[i];
        if (c->user != 0) {
            age_tick(&c->user_age, SOLAR_WAIT_TICKS);
        }
        if (no_car(&in[i])) {
            clear_auth(c);
            c->locked = 0;
            c->guarded = 0;
        } else if (c->auth == AUTH_TEMP || c->rearmed) {
            age_tick(&c->auth_ticks, CARD_TICKS);
            if (c->auth_ticks > CARD_TICKS) {
                if (c->auth == AUTH_TEMP) {
                    clear_auth(c);
                } else {
                    c->rearmed = 0;
                }
            }
        }
    }
    if (pending_card != 0) {
        age_tick(&pending_ticks, CARD_TICKS);
        if (pending_ticks > CARD_TICKS) {
            pending_card = 0;
        }
    }
}
static void end_by_owner(conn_t *c, int sched_on)
{
    c->locked = 0;
    c->guarded = 0;
    c->carry = CARRY_NONE;
    c->state = ST_PLUGGED;
    if (sched_on) {
        c->auth = AUTH_SCHED;
        c->rearmed = 0;
    } else {
        clear_auth(c);
    }
}
static int32_t take_card(int32_t card, const conn_in_t in[CONNS], int ended[CONNS])
{
    int i;
    if (card < 1 || card > CARD_MAX) {
        return MSG_REJECTED;
    }
    for (i = 0; i < CONNS; i++) {
        conn_t *c = &conns[i];
        if (c->user != card) {
            continue;
        }
        if (c->locked || c->guarded) {
            end_by_owner(c, in[i].sched_on != 0);
            ended[i] = 1;
        } else if (c->auth == AUTH_TEMP) {
            c->auth_ticks = 0;
            c->user_age = 0;
        } else if (c->auth == AUTH_SCHED) {
            c->rearmed = 1;
            c->auth_ticks = 0;
        }
        return MSG_ACCEPTED;
    }
    if (conns[A].user != 0 && conns[B].user != 0) {
        return MSG_REJECTED;
    }
    pending_card = card;
    pending_ticks = 0;
    return MSG_ACCEPTED;
}
static void read_card(int32_t card, const conn_in_t in[CONNS], int ended[CONNS])
{
    if (card != 0) {
        if (card != prev_card) {
            card_msg = take_card(card, in, ended);
        }
        card_msg_left = CARD_MSG_TICKS;
    } else if (card_msg_left > 0) {
        card_msg_left--;
    } else {
        card_msg = MSG_NONE;
    }
    prev_card = card;
}
static int pending_owner(const conn_in_t in[CONNS], const sched_t sched[CONNS], const int pressed[CONNS])
{
    const int bare_a = conns[A].user == 0 && !no_car(&in[A]);
    const int bare_b = conns[B].user == 0 && !no_car(&in[B]);
    int due[CONNS];
    int i;
    if (!bare_a && !bare_b) {
        return CONNS;
    }
    if (bare_a != bare_b) {
        return bare_a ? A : B;
    }
    for (i = 0; i < CONNS; i++) {
        due[i] = sched[i] == SCHED_INSIDE && can_request(&in[i]) && in[i].stop_btn == 0
            && conns[i].fault == FAULT_NONE;
    }
    if (due[A] != due[B]) {
        return due[A] ? A : B;
    }
    if (pressed[A]) {
        return A;
    }
    return pressed[B] ? B : CONNS;
}
static void expire_solar_wait(conn_t *c, int solar_on)
{
    if (solar_on && c->state == ST_RESTING && !c->charged && c->user_age > SOLAR_WAIT_TICKS) {
        clear_auth(c);
        c->state = ST_PLUGGED;
    }
}
static void update_skip(conn_t *c, const conn_in_t *in, sched_t sched)
{
    c->sched_ahead = sched == SCHED_OUTSIDE || (sched == SCHED_UNKNOWN && !c->sched_was_inside);
    if (sched == SCHED_OFF) {
        c->sched_skip = 0;
    } else if (c->sched_ahead && c->user != 0 && in->stop_btn != 0 && !c->prev_stop) {
        c->sched_skip = 1;
    }
}
static void update_due(conn_t *c, const conn_in_t *in, sched_t sched, int pressed, int fresh, int ended)
{
    const int active = c->state == ST_CHARGING || is_waiting(c) || c->carry != CARRY_NONE;
    const int was_inside = c->sched_was_inside;
    if (sched != SCHED_UNKNOWN) {
        c->sched_was_inside = sched == SCHED_INSIDE;
    }
    if (sched != SCHED_INSIDE && sched != SCHED_UNKNOWN) {
        c->sched_due = 0;
        return;
    }
    if (sched == SCHED_INSIDE && !was_inside) {
        if (!active && !c->sched_skip) {
            c->sched_due = 1;
        }
        c->sched_skip = 0;
    } else if (sched == SCHED_UNKNOWN && was_inside && active) {
        c->sched_due = 1;
    }
    if (no_car(in)) {
        c->sched_due = 1;
        return;
    }
    if (fresh) {
        c->sched_due = 1;
    }
    if (in->car == CAR_FULL || in->stop_btn != 0 || ended || pressed) {
        c->sched_due = 0;
    }
}
static int update_request(conn_t *c, const conn_in_t *in, sched_t sched, int pressed, int fresh, int ended,
                          fault_event_t event)
{
    const int in_time = sched == SCHED_OFF || sched == SCHED_INSIDE;
    const int allowed = c->user != 0 && can_request(in) && in->stop_btn == 0 && !ended;
    const int resumed = event == FAULT_CLEARED && c->carry == CARRY_START && allowed && in_time;
    const int button = pressed && c->user != 0 && (c->auth != AUTH_SCHED || c->rearmed);
    const int button_request = button && in_time;
    int request = button_request || resumed;
    update_skip(c, in, sched);
    update_due(c, in, sched, request, fresh, ended);
    if (c->need_reset || event == FAULT_RESET) {
        c->sched_due = 0;
    }
    if (allowed && sched == SCHED_INSIDE && c->sched_due && c->fault == FAULT_NONE) {
        c->sched_due = 0;
        request = 1;
    }
    if (request || button) {
        c->auth = AUTH_FIRM;
        c->rearmed = 0;
    }
    return request;
}
static int schedule_dropped(const conn_t *c, const conn_in_t *in, sched_t sched, int ended, fault_event_t event)
{
    return sched == SCHED_OFF && c->sched_expecting && c->user != 0 && can_request(in)
        && in->stop_btn == 0 && !ended && !c->need_reset && event != FAULT_RESET;
}
static cand_t classify(conn_t *c, const conn_in_t *in, sched_t sched, int request, int house_trip)
{
    const int ready = in->car == CAR_DEMAND && in->cable_da >= OFFER_MIN_DA;
    if (no_car(in)) {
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
    if (sched != SCHED_OFF && sched != SCHED_INSIDE) {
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
        age_tick(&c->request_ticks, REFILL_DONE_TICKS);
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
static void update_carry(conn_t *c, const conn_in_t *in, sched_t sched, int began, int house_trip)
{
    if (began) {
        conn_t trial = *c;
        const cand_t cand = classify(&trial, in, sched, 0, house_trip);
        if (trial.state == ST_RESTING) {
            c->carry = CARRY_REST;
        } else if (cand != CAND_NO || trial.state == ST_WAITING) {
            c->carry = CARRY_START;
        } else {
            c->carry = CARRY_NONE;
        }
    }
    if (c->need_reset || c->user == 0 || !can_request(in) || in->stop_btn != 0
        || (sched != SCHED_OFF && sched != SCHED_INSIDE)) {
        c->carry = CARRY_NONE;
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
        age_tick(&c->held_ticks, REFILL_DONE_TICKS);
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
static void go_continuing(const cand_t cand[CONNS], const spare_t *spare, const solar_t *solar, int go[CONNS])
{
    const int house_ok = spare->known && spare->da >= OFFER_MIN_DA;
    int needy[CONNS];
    int i;
    for (i = 0; i < CONNS; i++) {
        go[i] = house_ok && cand[i] == CAND_CONTINUE;
        needy[i] = go[i] && solar->on[i];
        conns[i].topping = 0;
    }
    if (solar->da >= OFFER_MIN_DA) {
        int spent_a;
        if (!needy[A] || !needy[B] || solar->enough_two) {
            return;
        }
        spent_a = conns[A].topup_ticks >= TOPUP_TICKS;
        if (conns[B].topup_ticks >= TOPUP_TICKS) {
            go[B] = 0;
            return;
        }
        if (spent_a) {
            go[A] = 0;
            return;
        }
    }
    for (i = 0; i < CONNS; i++) {
        if (needy[i]) {
            go[i] = conns[i].topup_ticks < TOPUP_TICKS;
            conns[i].topping = go[i];
        }
    }
}
static int can_begin(conn_t *c, cand_t cand, const spare_t *spare, const solar_t *solar, int solar_on, int second)
{
    int house_ok;
    int solar_ok = 1;
    if (cand == CAND_NEW) {
        house_ok = spare->can_start;
        if (solar_on) {
            solar_ok = solar->da >= OFFER_MIN_DA && (!second || solar->enough_two);
        }
    } else {
        house_ok = c->rest_solar ? spare->can_start
            : c->spare_count > RESUME_TICKS && (!c->rest_long || c->rest_age >= LONG_REST_TICKS);
        if (solar_on) {
            solar_ok = solar_ticks > SOLAR_RESUME_TICKS && (!second || solar_two_ticks > SOLAR_RESUME_TICKS);
        }
        if (house_ok && !solar_ok) {
            c->rest_solar = 1;
        }
    }
    return house_ok && solar_ok;
}
static int pushes_other(int s, const int go[CONNS], const int continues[CONNS], const spare_t *spare,
                        const solar_t *solar)
{
    const conn_t *c = &conns[s];
    const int other = CONNS - 1 - s;
    if (!solar->on[s] || solar->on[other] || !go[s] || spare->da >= TURN_SPARE_DA || solar->da < OFFER_MIN_DA) {
        return 0;
    }
    return !(c->held && c->held_ticks < REFILL_DONE_TICKS && go[other]
             && (continues[other] || (is_holding(c) && !is_holding(&conns[other]))));
}
static void start_a_then_b(int32_t left)
{
    conns[A].state = ST_CHARGING;
    conns[B].held = 0;
    b_turn = 1;
    b_turn_left = left;
}
static void settle(const cand_t cand[CONNS], const int requested[CONNS], const spare_t *spare, const solar_t *solar)
{
    int go[CONNS];
    int continues[CONNS];
    int was_joining[CONNS];
    int pushed[CONNS] = { 0, 0 };
    int i;
    go_continuing(cand, spare, solar, go);
    for (i = 0; i < CONNS; i++) {
        continues[i] = go[i];
        was_joining[i] = conns[i].joining;
        conns[i].joining = 0;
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
    for (i = 0; i < CONNS; i++) {
        if (cand[i] == CAND_NEW || cand[i] == CAND_RESTED) {
            const int a_first = i == B && go[A] && !(is_holding(&conns[A]) && !is_holding(&conns[B]));
            const int second = solar->on[CONNS - 1 - i] && (continues[CONNS - 1 - i] || a_first);
            go[i] = can_begin(&conns[i], cand[i], spare, solar, solar->on[i], second);
        }
    }
    for (i = 0; i < CONNS; i++) {
        const int other = CONNS - 1 - i;
        if (pushes_other(i, go, continues, spare, solar)) {
            pushed[other] = 1;
            go[other] = 0;
            continues[other] = 0;
            conns[other].spare_count = 0;
        }
    }
    if (!continues[A]) {
        b_turn = 0;
    }
    for (i = 0; i < CONNS; i++) {
        if (cand[i] != CAND_NO && !go[i] && conns[i].state != ST_RESTING) {
            begin_rest(&conns[i], spare->can_start && !pushed[i]);
        }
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
static int32_t shared_offer(const conn_in_t in[CONNS], const cand_t cand[CONNS], int32_t spare_da,
                            const solar_t *solar)
{
    int32_t target = OFFER_MAX_DA;
    int32_t ceiling = OFFER_MAX_DA;
    int32_t n = 0;
    int32_t m = 0;
    int topping = 0;
    int i;
    for (i = 0; i < CONNS; i++) {
        const conn_t *c = &conns[i];
        if (c->state != ST_CHARGING && !c->joining) {
            continue;
        }
        n++;
        m += solar->on[i];
        topping = topping || c->topping;
        target = min_da(target, in[i].cable_da);
        if (c->state == ST_CHARGING && cand[i] == CAND_CONTINUE) {
            ceiling = common_da + RAMP_DA;
        }
    }
    if (n == 0) {
        return 0;
    }
    if (m > 0) {
        target = min_da(target, topping ? OFFER_MIN_DA : solar->da / m);
    }
    return min_da(min_da(target, spare_da / n), ceiling);
}
static int32_t cooled_offer(conn_t *c, int continues, int32_t shared_da)
{
    int32_t offer_da = shared_da;
    if (c->hot) {
        if (!continues || c->became_hot) {
            const int32_t half_da = (continues ? c->offer_da : shared_da) / 2;
            c->cap_da = half_da > OFFER_MIN_DA ? half_da : OFFER_MIN_DA;
        }
        return min_da(shared_da, c->cap_da);
    }
    if (c->cap_da != 0) {
        offer_da = min_da(shared_da, c->offer_da + RAMP_DA);
        if (offer_da == shared_da) {
            c->cap_da = 0;
        }
    }
    return offer_da;
}
static void note_easing(conn_t *c, int32_t offer_da)
{
    age_tick(&c->eased_ticks, OVER_TICKS);
    if (offer_da < c->offer_da) {
        c->eased_ticks = 0;
    }
}
static int32_t lamp_of(const conn_t *c, const conn_in_t *in)
{
    if (c->state == ST_FAULT) {
        return no_car(in) ? ST_NONE : in->car == CAR_FULL ? ST_DONE : ST_PLUGGED;
    }
    if (c->state == ST_RESTING || (c->locked && c->state == ST_PLUGGED)) {
        return ST_WAITING;
    }
    return (int32_t)c->state;
}
void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    conn_in_t cin[CONNS] = {
        { in->car_a, in->start_btn_a, in->stop_btn_a, in->cable_a_da, in->meas_a_da,
          in->sched_on_a, in->sched_start_a_min, in->sched_end_a_min, in->leak_a, in->temp_a_dc,
          in->solar_on_a },
        { in->car_b, in->start_btn_b, in->stop_btn_b, in->cable_b_da, in->meas_b_da,
          in->sched_on_b, in->sched_start_b_min, in->sched_end_b_min, in->leak_b, in->temp_b_dc,
          in->solar_on_b }
    };
    const spare_t spare = read_spare(in);
    const int both_charging = conns[A].state == ST_CHARGING && conns[B].state == ST_CHARGING;
    const int reset_pressed = in->reset_btn == 1 && !prev_reset;
    fault_event_t event[CONNS];
    int ended[CONNS] = { 0, 0 };
    int pressed[CONNS];
    int requested[CONNS];
    sched_t sched[CONNS];
    solar_t solar;
    cand_t cand[CONNS];
    int fresh = CONNS;
    int i;
    for (i = 0; i < CONNS; i++) {
        update_hot(&conns[i], cin[i].temp_dc);
        event[i] = update_fault(&conns[i], &cin[i], reset_pressed);
    }
    prev_reset = in->reset_btn == 1;
    expire_cards(cin);
    read_card(in->card_id, cin, ended);
    for (i = 0; i < CONNS; i++) {
        const conn_t *c = &conns[i];
        if (c->locked || c->guarded) {
            cin[i].stop_btn = 0;
        }
        sched[i] = read_sched(&cin[i], in->clock_min);
        pressed[i] = cin[i].start_btn == 1 && cin[i].stop_btn == 0
            && (!c->prev_start || c->prev_stop) && can_request(&cin[i]) && !ended[i]
            && c->fault == FAULT_NONE;
    }
    solar = read_solar(in->solar_spare_da, cin, sched, &spare);
    if (pending_card != 0) {
        fresh = pending_owner(cin, sched, pressed);
        if (fresh != CONNS) {
            conns[fresh].user = pending_card;
            conns[fresh].auth = AUTH_TEMP;
            conns[fresh].auth_ticks = pending_ticks;
            conns[fresh].user_age = pending_ticks;
            pending_card = 0;
        }
    }
    for (i = 0; i < CONNS; i++) {
        conn_t *c = &conns[i];
        int dropped;
        const int house_trip = both_charging
            && trips_house(c, cin[i].meas_da, cin[CONNS - 1 - i].meas_da, &spare);
        if (sched[i] == SCHED_OFF && c->auth == AUTH_SCHED) {
            clear_auth(c);
        }
        expire_solar_wait(c, solar.on[i]);
        requested[i] = update_request(c, &cin[i], sched[i], pressed[i], fresh == i, ended[i], event[i]);
        dropped = schedule_dropped(c, &cin[i], sched[i], ended[i], event[i]);
        if (dropped) {
            c->auth = AUTH_FIRM;
            c->rearmed = 0;
        }
        age_tick(&c->rest_age, REST_WINDOW_TICKS);
        age_tick(&c->rest_age2, REST_WINDOW_TICKS);
        if (!spare.can_start) {
            c->spare_count = 0;
        } else if (c->state == ST_RESTING || c->carry == CARRY_REST) {
            age_tick(&c->spare_count, RESUME_TICKS);
        }
        if (c->fault != FAULT_NONE) {
            update_carry(c, &cin[i], sched[i], event[i] == FAULT_BEGAN, house_trip);
            if (dropped) {
                c->carry = CARRY_START;
            }
            c->state = ST_FAULT;
            cand[i] = CAND_NO;
        } else {
            c->carry = CARRY_NONE;
            requested[i] = requested[i] || dropped;
            cand[i] = classify(c, &cin[i], sched[i], requested[i], house_trip);
        }
        if (no_car(&cin[i])) {
            forget_rests(c);
            c->refilled = 0;
        } else if (cin[i].car == CAR_FULL) {
            c->refilled = 1;
        }
        c->prev_start = cin[i].start_btn == 1;
        c->prev_stop = cin[i].stop_btn != 0;
    }
    settle(cand, requested, &spare, &solar);
    common_da = shared_offer(cin, cand, spare.da, &solar);
    for (i = 0; i < CONNS; i++) {
        conn_t *c = &conns[i];
        if (c->state == ST_CHARGING) {
            const int32_t offer_da = cooled_offer(c, cand[i] == CAND_CONTINUE, common_da);
            note_easing(c, offer_da);
            c->offer_da = offer_da;
            c->refilled = 0;
            c->charged = 1;
            c->locked = 1;
        } else {
            c->offer_da = 0;
            c->cap_da = 0;
            c->over_count = 0;
            c->eased_ticks = OVER_TICKS + 1;
        }
        if (c->state == ST_FAULT ? c->carry == CARRY_NONE : !is_waiting(c)) {
            c->guarded = 0;
        }
        if (c->topping) {
            c->topup_ticks++;
        } else if (c->state == ST_FAULT ? c->carry == CARRY_NONE : c->state != ST_CHARGING && !is_waiting(c)) {
            c->topup_ticks = 0;
        }
        c->sched_expecting = c->sched_ahead && !c->sched_skip
            && (c->state == ST_PLUGGED || (c->state == ST_FAULT && c->carry == CARRY_NONE));
    }
    out->relay_a = conns[A].state == ST_CHARGING;
    out->offer_a_da = conns[A].offer_da;
    out->lamp_a = lamp_of(&conns[A], &cin[A]);
    out->lock_a = conns[A].locked;
    out->user_a = conns[A].user;
    out->relay_b = conns[B].state == ST_CHARGING;
    out->offer_b_da = conns[B].offer_da;
    out->lamp_b = lamp_of(&conns[B], &cin[B]);
    out->lock_b = conns[B].locked;
    out->user_b = conns[B].user;
    out->card_msg = card_msg;
    out->fault_a = conns[A].fault;
    out->need_reset_a = conns[A].need_reset;
    out->fault_b = conns[B].fault;
    out->need_reset_b = conns[B].need_reset;
}

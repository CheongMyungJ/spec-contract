#include "controller.h"
#include <stdbool.h>
#define CAR_NOT_READY 1
#define CAR_REQUEST 2
#define CAR_FULL 3
#define CHARGE_MIN_DA 60
#define TURNS_MIN_DA 120
#define CABLE_MIN_DA 60
#define CABLE_MAX_DA 320
#define HOME_MAX_DA 1000
#define LIMIT_MIN_DA 100
#define LIMIT_DEFAULT_DA 200
#define RAMP_DA 1
#define OVER_MARGIN_DA 10
#define WAIT_MAX_CYCLES 600u
#define OVER_MAX_CYCLES 50u
#define LOAD_BAD_MAX_CYCLES 600u
#define RESUME_CYCLES 100u
#define REST_WINDOW_CYCLES 36000u
#define LONG_REST_CYCLES 3000u
#define TURN_CYCLES 100u
#define JOIN_CYCLES 10u
#define YIELD_TOGETHER_CYCLES 300u
#define YIELD_REFILL_CYCLES 6000u
#define LOWERED_CYCLES 51u
#define DAY_MIN 1440
#define CARD_NONE 0
#define CARD_MAX 50
#define CARD_HOLD_CYCLES 6000u
typedef enum {
    ST_NONE,
    ST_PLUGGED,
    ST_SCHEDULED,
    ST_WAITING,
    ST_RESTING,
    ST_TURN,
    ST_JOINING,
    ST_CHARGING,
    ST_DONE
} state_t;
typedef enum {
    SCHED_OFF,
    SCHED_INSIDE,
    SCHED_OUTSIDE,
    SCHED_EMPTY,
    SCHED_UNKNOWN
} sched_t;
typedef struct {
    int32_t car;
    bool start;
    bool stop;
    int32_t cable_da;
    int32_t meas_da;
    sched_t sched;
} port_in_t;
typedef struct {
    state_t state;
    bool prev_start;
    bool restart;
    int32_t prev_offer_da;
    uint32_t wait_cycles;
    uint32_t hold_cycles;
    uint32_t yield_left;
    bool was_full;
    bool requested;
    bool fresh;
    bool charged;
    bool no_auto;
    bool skip_next;
    int32_t user;
    bool locked;
    bool pulled;
    bool just_released;
    bool card_reset;
    uint32_t over_cycles;
    uint32_t lowered_age;
    uint32_t rest_age[2];
    bool long_rest;
} port_t;
typedef struct {
    int32_t room_da;
    bool over_limit;
} home_t;
enum { A, B, PORTS };
static port_t s_port[PORTS];
static int32_t s_good_load_da;
static uint32_t s_bad_cycles;
static uint32_t s_room_cycles;
static int32_t s_prev_card;
static int32_t s_held_card;
static uint32_t s_held_age;
static void forget_rests(port_t *p)
{
    p->rest_age[0] = UINT32_MAX;
    p->rest_age[1] = UINT32_MAX;
}
void ctrl_init(void)
{
    for (int i = 0; i < PORTS; i++) {
        s_port[i] = (port_t){
            .state = ST_NONE,
            .prev_start = true,
            .lowered_age = UINT32_MAX
        };
        forget_rests(&s_port[i]);
    }
    s_good_load_da = 0;
    s_bad_cycles = 0;
    s_room_cycles = 0;
    s_prev_card = CARD_NONE;
    s_held_card = CARD_NONE;
    s_held_age = 0;
}
static bool is_clock(int32_t min)
{
    return min >= 0 && min < DAY_MIN;
}
static sched_t judge_sched(int32_t on, int32_t now, int32_t start, int32_t end)
{
    if (on == 0) {
        return SCHED_OFF;
    }
    if (!is_clock(now) || !is_clock(start) || !is_clock(end)) {
        return SCHED_UNKNOWN;
    }
    if (start == end) {
        return SCHED_EMPTY;
    }
    const bool inside = (start < end) ? (now >= start && now < end)
                                      : (now >= start || now < end);
    return inside ? SCHED_INSIDE : SCHED_OUTSIDE;
}
static bool is_active(state_t state)
{
    return state == ST_CHARGING || state == ST_WAITING || state == ST_RESTING
        || state == ST_TURN || state == ST_JOINING;
}
static uint32_t count_up(uint32_t n)
{
    return (n < UINT32_MAX) ? n + 1u : n;
}
static home_t update_home(const ctrl_in_t *in)
{
    const bool load_ok = in->home_load_da >= 0 && in->home_load_da <= HOME_MAX_DA;
    const bool limit_ok = in->home_limit_da >= LIMIT_MIN_DA && in->home_limit_da <= HOME_MAX_DA;
    const int32_t limit = limit_ok ? in->home_limit_da : LIMIT_DEFAULT_DA;
    home_t home;
    if (load_ok) {
        s_good_load_da = in->home_load_da;
        s_bad_cycles = 0;
    } else {
        s_bad_cycles = count_up(s_bad_cycles);
    }
    home.room_da = limit - s_good_load_da;
    home.over_limit = s_port[A].state == ST_CHARGING && s_port[B].state == ST_CHARGING
                   && (int64_t)in->meas_a_da + in->meas_b_da > home.room_da;
    s_room_cycles = (load_ok && home.room_da >= CHARGE_MIN_DA) ? count_up(s_room_cycles) : 0u;
    return home;
}
static bool is_cable_ok(int32_t cable_da)
{
    return cable_da >= CABLE_MIN_DA && cable_da <= CABLE_MAX_DA;
}
static bool is_start_edge(const port_t *p, const port_in_t *in)
{
    return in->start && !p->prev_start;
}
static bool is_authorized(const port_t *p)
{
    return p->user != CARD_NONE && !p->pulled;
}
static bool is_registered(int32_t card)
{
    return card > CARD_NONE && card <= CARD_MAX;
}
static int32_t card_msg_of(int32_t card)
{
    if (card == CARD_NONE) {
        return 0;
    }
    return is_registered(card) ? 1 : 2;
}
static void reset_auto(port_t *p)
{
    p->no_auto = false;
    p->skip_next = false;
    p->card_reset = true;
}
static void release_port(port_t *p)
{
    reset_auto(p);
    p->user = CARD_NONE;
    p->locked = false;
    p->pulled = false;
    p->restart = false;
    p->just_released = true;
    p->state = ST_PLUGGED;
}
static void tap_card(int32_t card)
{
    for (int i = 0; i < PORTS; i++) {
        port_t *p = &s_port[i];
        if (p->user == card) {
            if (p->locked) {
                release_port(p);
            } else {
                reset_auto(p);
            }
            return;
        }
    }
    s_held_card = card;
    s_held_age = 0;
    for (int i = 0; i < PORTS; i++) {
        s_port[i].just_released = false;
    }
}
static bool can_take_card(const port_t *p, const port_in_t *in, bool with_button)
{
    if (p->user != CARD_NONE || in->stop || !is_cable_ok(in->cable_da)
        || (in->car != CAR_NOT_READY && in->car != CAR_REQUEST)) {
        return false;
    }
    if (with_button) {
        return is_start_edge(p, in) && in->sched != SCHED_EMPTY && in->sched != SCHED_UNKNOWN;
    }
    return in->sched == SCHED_INSIDE && !p->just_released;
}
static void use_held_card(const port_in_t in[PORTS], bool with_button)
{
    for (int i = 0; i < PORTS && s_held_card != CARD_NONE; i++) {
        port_t *p = &s_port[i];
        if (can_take_card(p, &in[i], with_button)) {
            reset_auto(p);
            p->user = s_held_card;
            p->just_released = false;
            s_held_card = CARD_NONE;
        }
    }
}
static void handle_card(int32_t card, const port_in_t in[PORTS])
{
    for (int i = 0; i < PORTS; i++) {
        s_port[i].card_reset = false;
    }
    s_held_age = count_up(s_held_age);
    if (card != s_prev_card && is_registered(card)) {
        tap_card(card);
    }
    s_prev_card = card;
    if (s_held_age > CARD_HOLD_CYCLES) {
        s_held_card = CARD_NONE;
    }
    use_held_card(in, true);
    use_held_card(in, false);
}
static void update_ages(port_t *p)
{
    p->rest_age[0] = count_up(p->rest_age[0]);
    p->rest_age[1] = count_up(p->rest_age[1]);
    p->lowered_age = count_up(p->lowered_age);
    p->hold_cycles = count_up(p->hold_cycles);
    if (p->yield_left > 0u) {
        p->yield_left--;
    }
}
static state_t begin_charging(port_t *p)
{
    p->over_cycles = 0;
    p->lowered_age = UINT32_MAX;
    return ST_CHARGING;
}
static state_t begin_resting(port_t *p)
{
    p->long_rest = false;
    return ST_RESTING;
}
static state_t begin_resting_no_room(port_t *p)
{
    p->long_rest = p->rest_age[1] <= REST_WINDOW_CYCLES;
    p->rest_age[1] = p->rest_age[0];
    p->rest_age[0] = 0;
    return ST_RESTING;
}
static state_t try_start(port_t *p)
{
    return (s_room_cycles > 0u) ? begin_charging(p) : begin_resting(p);
}
static state_t continue_charging(port_t *p, const port_in_t *in, const home_t *home)
{
    if (in->car == CAR_NOT_READY) {
        return ST_PLUGGED;
    }
    const bool over = in->meas_da > p->prev_offer_da + OVER_MARGIN_DA;
    p->over_cycles = over ? count_up(p->over_cycles) : 0u;
    if (p->over_cycles > OVER_MAX_CYCLES + 1u) {
        return ST_PLUGGED;
    }
    if (over && home->over_limit && p->lowered_age > LOWERED_CYCLES) {
        return ST_PLUGGED;
    }
    if (s_bad_cycles > LOAD_BAD_MAX_CYCLES + 1u) {
        return begin_resting(p);
    }
    if (home->room_da < CHARGE_MIN_DA) {
        return begin_resting_no_room(p);
    }
    return ST_CHARGING;
}
static state_t continue_resting(port_t *p, const port_in_t *in, bool start_edge)
{
    if (start_edge && p->charged) {
        return ST_PLUGGED;
    }
    const bool rested = !p->long_rest || p->rest_age[0] >= LONG_REST_CYCLES;
    if (in->car == CAR_REQUEST && s_room_cycles > RESUME_CYCLES && rested) {
        return begin_charging(p);
    }
    return ST_RESTING;
}
static state_t continue_waiting(port_t *p, const port_in_t *in)
{
    p->wait_cycles = count_up(p->wait_cycles);
    if (in->sched == SCHED_OFF && p->wait_cycles > WAIT_MAX_CYCLES) {
        return ST_PLUGGED;
    }
    return (in->car == CAR_REQUEST) ? try_start(p) : ST_WAITING;
}
static state_t decide(port_t *p, const port_in_t *in, const home_t *home)
{
    const bool start_edge = is_start_edge(p, in);
    const bool restart = p->restart && in->start;
    const bool sched_dropped = in->sched == SCHED_OFF && p->state == ST_SCHEDULED && !p->skip_next;
    state_t next;
    if (in->sched == SCHED_INSIDE && p->skip_next) {
        p->no_auto = true;
        p->skip_next = false;
    }
    const bool auto_start = (in->sched == SCHED_INSIDE && !p->no_auto) || sched_dropped;
    p->restart = false;
    p->requested = false;
    p->fresh = false;
    if (in->car < CAR_NOT_READY || in->car > CAR_FULL) {
        forget_rests(p);
        p->pulled = p->locked;
        p->just_released = false;
        return ST_NONE;
    }
    if (in->car == CAR_FULL) {
        p->no_auto = true;
        return ST_DONE;
    }
    if (in->stop && (!p->locked || p->state == ST_SCHEDULED)) {
        p->restart = restart || (is_active(p->state) && in->start && p->prev_start);
        p->no_auto = true;
        if (p->state == ST_SCHEDULED && in->sched != SCHED_INSIDE) {
            p->skip_next = true;
        }
        return (p->locked && in->sched == SCHED_OUTSIDE) ? ST_SCHEDULED : ST_PLUGGED;
    }
    if (!is_cable_ok(in->cable_da)) {
        p->no_auto = p->no_auto || is_active(p->state);
        return ST_PLUGGED;
    }
    if (in->sched != SCHED_OFF && in->sched != SCHED_INSIDE) {
        return (in->sched == SCHED_OUTSIDE && is_authorized(p)) ? ST_SCHEDULED : ST_PLUGGED;
    }
    if (p->state == ST_CHARGING || p->state == ST_RESTING) {
        next = (p->state == ST_CHARGING) ? continue_charging(p, in, home)
                                         : continue_resting(p, in, start_edge);
        p->no_auto = p->no_auto || next == ST_PLUGGED;
        return next;
    }
    if (p->state == ST_TURN || p->state == ST_JOINING) {
        return (in->car == CAR_REQUEST) ? try_start(p) : begin_resting(p);
    }
    if (is_authorized(p)
        && (start_edge || restart || (auto_start && p->state != ST_WAITING))) {
        p->requested = true;
        p->charged = false;
        p->fresh = start_edge || auto_start;
        p->yield_left = 0;
        if (in->car == CAR_REQUEST) {
            return try_start(p);
        }
        p->wait_cycles = 0;
        return ST_WAITING;
    }
    if (p->state == ST_WAITING) {
        return continue_waiting(p, in);
    }
    return ST_PLUGGED;
}
static void release_auto(port_t *p, sched_t sched, state_t next)
{
    const bool window_open = sched == SCHED_INSIDE || sched == SCHED_UNKNOWN;
    if (!window_open || p->requested || p->card_reset || next == ST_NONE) {
        p->no_auto = false;
    }
    if (sched == SCHED_OFF || next == ST_NONE) {
        p->skip_next = false;
    }
}
static int32_t split_room(const port_in_t in[PORTS], const bool share[PORTS], int32_t room_da)
{
    int32_t result = (share[A] && share[B]) ? room_da / 2 : room_da;
    for (int i = 0; i < PORTS; i++) {
        if (share[i] && in[i].cable_da < result) {
            result = in[i].cable_da;
        }
    }
    return result;
}
static state_t yield_turn(port_t *p)
{
    if (p->state != ST_TURN) {
        p->hold_cycles = TURN_CYCLES;
    }
    return ST_TURN;
}
static state_t join(port_t *p, const port_t *kept, const port_in_t in[PORTS], int32_t room_da)
{
    static const bool both[PORTS] = {true, true};
    if (p->yield_left > 0u) {
        return yield_turn(p);
    }
    if (p->state == ST_TURN && p->hold_cycles < TURN_CYCLES) {
        return ST_TURN;
    }
    if (p->state == ST_JOINING) {
        return (p->hold_cycles < JOIN_CYCLES) ? ST_JOINING : ST_CHARGING;
    }
    if (split_room(in, both, room_da) < kept->prev_offer_da) {
        p->hold_cycles = 0;
        return ST_JOINING;
    }
    return ST_CHARGING;
}
static void yield_refill(const state_t next[PORTS])
{
    for (int i = 0; i < PORTS; i++) {
        const int other = PORTS - 1 - i;
        if (s_port[i].requested && s_port[i].was_full
            && next[other] == ST_CHARGING && s_port[other].state == ST_CHARGING) {
            s_port[i].yield_left = YIELD_REFILL_CYCLES;
        }
    }
}
static void start_together(state_t next[PORTS], int32_t room_da)
{
    if (s_port[A].fresh && s_port[B].fresh) {
        s_port[B].yield_left = YIELD_TOGETHER_CYCLES;
    }
    if (s_port[A].yield_left > 0u) {
        next[A] = yield_turn(&s_port[A]);
        return;
    }
    if (s_port[B].yield_left > 0u) {
        next[B] = yield_turn(&s_port[B]);
    }
    if (s_port[A].state == ST_RESTING && s_port[B].state == ST_RESTING
        && room_da >= TURNS_MIN_DA) {
        s_port[B].hold_cycles = 0;
        next[B] = ST_TURN;
    }
}
static void stagger(state_t next[PORTS], const port_in_t in[PORTS], int32_t room_da)
{
    yield_refill(next);
    if (next[A] != ST_CHARGING || next[B] != ST_CHARGING) {
        return;
    }
    const bool a_kept = s_port[A].state == ST_CHARGING;
    const bool b_kept = s_port[B].state == ST_CHARGING;
    if (!a_kept && !b_kept) {
        start_together(next, room_da);
    } else if (!a_kept) {
        next[A] = join(&s_port[A], &s_port[B], in, room_da);
    } else if (!b_kept) {
        next[B] = join(&s_port[B], &s_port[A], in, room_da);
    }
}
static int32_t common_offer(const state_t next[PORTS], const port_in_t in[PORTS], int32_t room_da)
{
    bool share[PORTS];
    for (int i = 0; i < PORTS; i++) {
        share[i] = next[i] == ST_CHARGING || next[i] == ST_JOINING;
    }
    if (!share[A] && !share[B]) {
        return 0;
    }
    int32_t offer = split_room(in, share, room_da);
    for (int i = 0; i < PORTS; i++) {
        const bool kept = next[i] == ST_CHARGING && s_port[i].state == ST_CHARGING;
        if (kept && offer > s_port[i].prev_offer_da + RAMP_DA) {
            offer = s_port[i].prev_offer_da + RAMP_DA;
        }
    }
    return offer;
}
static void settle_lock(port_t *p, sched_t sched, state_t next)
{
    if (next == ST_CHARGING) {
        p->locked = true;
    }
    const bool ended = sched == SCHED_OFF && !p->restart && (next == ST_PLUGGED || next == ST_DONE);
    if (!p->locked && (next == ST_NONE || ended)) {
        p->user = CARD_NONE;
    }
}
static void commit(port_t *p, state_t next, int32_t offer_da, bool start)
{
    if (p->state == ST_CHARGING && next == ST_CHARGING && offer_da < p->prev_offer_da) {
        p->lowered_age = 0;
    }
    if (next == ST_DONE) {
        p->was_full = true;
    } else if (next == ST_NONE || next == ST_CHARGING) {
        p->was_full = false;
    }
    if (next == ST_CHARGING) {
        p->charged = true;
    }
    if (!is_active(next) || next == ST_CHARGING) {
        p->yield_left = 0;
    }
    p->state = next;
    p->prev_offer_da = offer_da;
    p->prev_start = start;
}
static int32_t lamp_of(state_t state, bool locked)
{
    switch (state) {
    case ST_PLUGGED:
        return locked ? 4 : 1;
    case ST_CHARGING:
        return 2;
    case ST_DONE:
        return 3;
    case ST_SCHEDULED:
    case ST_WAITING:
    case ST_RESTING:
    case ST_TURN:
    case ST_JOINING:
        return 4;
    case ST_NONE:
    default:
        return locked ? 4 : 0;
    }
}
void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    const port_in_t pin[PORTS] = {
        {in->car_a, in->start_btn_a == 1, in->stop_btn_a != 0, in->cable_a_da, in->meas_a_da,
         judge_sched(in->sched_on_a, in->clock_min, in->sched_start_a_min, in->sched_end_a_min)},
        {in->car_b, in->start_btn_b == 1, in->stop_btn_b != 0, in->cable_b_da, in->meas_b_da,
         judge_sched(in->sched_on_b, in->clock_min, in->sched_start_b_min, in->sched_end_b_min)}
    };
    state_t next[PORTS];
    handle_card(in->card_id, pin);
    const home_t home = update_home(in);
    for (int i = 0; i < PORTS; i++) {
        update_ages(&s_port[i]);
        next[i] = decide(&s_port[i], &pin[i], &home);
        release_auto(&s_port[i], pin[i].sched, next[i]);
    }
    stagger(next, pin, home.room_da);
    const int32_t offer = common_offer(next, pin, home.room_da);
    for (int i = 0; i < PORTS; i++) {
        settle_lock(&s_port[i], pin[i].sched, next[i]);
        commit(&s_port[i], next[i], (next[i] == ST_CHARGING) ? offer : 0, pin[i].start);
    }
    out->relay_a = (next[A] == ST_CHARGING) ? 1 : 0;
    out->offer_a_da = s_port[A].prev_offer_da;
    out->lamp_a = lamp_of(next[A], s_port[A].locked);
    out->lock_a = s_port[A].locked ? 1 : 0;
    out->user_a = s_port[A].user;
    out->relay_b = (next[B] == ST_CHARGING) ? 1 : 0;
    out->offer_b_da = s_port[B].prev_offer_da;
    out->lamp_b = lamp_of(next[B], s_port[B].locked);
    out->lock_b = s_port[B].locked ? 1 : 0;
    out->user_b = s_port[B].user;
    out->card_msg = card_msg_of(in->card_id);
}

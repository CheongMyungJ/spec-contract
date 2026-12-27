#include "controller.h"
#include <stdbool.h>
enum { CAR_NONE = 0, CAR_NOT_READY = 1, CAR_REQUEST = 2, CAR_FULL = 3 };
enum { MSG_NONE = 0, MSG_ACCEPTED = 1, MSG_REFUSED = 2 };
enum { FAULT_NONE = 0, FAULT_LEAK = 1, FAULT_HOT = 2 };
enum { LAMP_DARK = 0, LAMP_PLUGGED = 1, LAMP_CHARGING = 2, LAMP_DONE = 3, LAMP_WAITING = 4 };
#define STEP_MS 100
#define WAIT_LIMIT_MS 60000
#define OVER_LIMIT_MS 5000
#define OVER_MARGIN_DA 10
#define MIN_OFFER_DA 60
#define RAMP_DA 1
#define LIMIT_MIN_DA 100
#define LIMIT_FALLBACK_DA 200
#define LOAD_MAX_DA 1000
#define BAD_LIMIT_MS 60000
#define BAD_NEVER_MS (BAD_LIMIT_MS + STEP_MS)
#define ROOM_HOLD_MS 10000
#define LONG_REST_MS 300000
#define REST_WINDOW_MS 3600000
#define REST_NEVER_MS (REST_WINDOW_MS + STEP_MS)
#define LOWER_LIMIT_MS 5000
#define LOWER_NEVER_MS (LOWER_LIMIT_MS + STEP_MS)
#define JOIN_MS 1000
#define JOIN_LATE_MS 10000
#define JOIN_PRESS_MS 30000
#define REFILL_MS 600000
#define CARD_NONE 0
#define CARD_FIRST 1
#define CARD_LAST 50
#define CARD_WAIT_MS 600000
#define CARD_OFF_MS 1000
#define FAULT_TEMP_DC 900
#define HOT_ON_DC 800
#define HOT_OFF_DC 750
#define FAULT_CLEAR_MS 60000
#define FAULT_LIMIT 3
#define NO_CAP_DA 320
#define PAIR_ROOM_DA (2 * MIN_OFFER_DA)
#define SUN_HOLD_MS 60000
#define SHORT_LIMIT_MS 600000
#define SHORT_OVER_MS (SHORT_LIMIT_MS + STEP_MS)
#define DAY_MIN 1440
#define PRIO_ROOM_DA (3 * MIN_OFFER_DA)
#define PRIO_JOIN_MS 1000
#define SETTLE_MS 1000
#define EVEN_NEVER_MS (SETTLE_MS + STEP_MS)
#define BACK_NEVER_MS (-STEP_MS)
#define BACK_HOLD_MS 300000
#define BACK_MAX_MS 600000
#define BACK_GAP_MS 60000
#define OUTAGE_DAYS_MIN 10080
#define CLOCK_BACK_MIN 720
enum { CONN_A = 0, CONN_B = 1, CONN_COUNT = 2 };
#define FOR_EACH_CONN(k) for (int k = CONN_A; k < CONN_COUNT; k++)
typedef struct {
    bool relay;
    int32_t offer_da;
    int32_t lamp;
    bool pending;
    int32_t wait_ms;
    int32_t over_ms;
    bool start_held;
    bool stop_held;
    bool hold_live;
    bool need_press;
    bool paused;
    bool been_on;
    bool long_rest;
    int32_t room_ms;
    int32_t pause_age_ms;
    int32_t prev_pause_age_ms;
    int32_t join_left_ms;
    bool been_full;
    int32_t refill_left_ms;
    int32_t lower_age_ms;
    bool skip;
    bool was_open;
    bool sched_hold;
    int32_t user;
    int32_t owner;
    bool lock;
    bool stopped;
    int32_t fault;
    int32_t clear_ms;
    int32_t fault_count;
    bool need_reset;
    bool missed;
    bool hot;
    int32_t hot_cap_da;
    bool heat_low;
    int32_t short_ms;
    int32_t sun_ms;
    bool sun_only;
    int32_t auth_age_min;
    bool prio;
    bool prio_held;
    bool back;
    int32_t extra_min;
    int32_t sched_start_min;
    int32_t sched_end_min;
} conn_state_t;
typedef struct {
    conn_state_t c[CONN_COUNT];
    int32_t last_load_da;
    int32_t bad_ms;
    int32_t card_held;
    int32_t card_off_ms;
    int32_t card_wait;
    int32_t card_age_ms;
    int32_t card_clock;
    int32_t card_msg;
    int32_t clock_held;
    bool reset_held;
    int32_t even_ms;
    int32_t back_age_ms;
    int32_t gap_left_ms;
} state_t;
typedef struct {
    bool on;
    int32_t start_min;
    int32_t end_min;
} sched_t;
typedef struct {
    int32_t lamp;
    int32_t user;
    bool prio;
    int32_t fault;
    bool need_reset;
} saved_t;
typedef struct {
    int32_t car;
    bool start;
    bool stop;
    int32_t cable_da;
    int32_t meas_da;
    bool leak;
    int32_t temp_dc;
    bool solar_on;
    bool prio_btn;
    bool sun_mode;
    bool expire;
    bool start_bind;
    int32_t bind_age_min;
    int32_t clock_step_min;
    bool sun_enough;
    int32_t short_now_ms;
    bool yield;
    bool give;
    int32_t share_da;
    bool go_ok;
    bool miss_now;
    sched_t set;
    bool sched;
    bool open;
    bool closed;
    bool at_start;
    bool start_press;
    bool start_use;
    int32_t held_user;
    bool card_stop;
    bool card_ok;
    bool sched_off;
    bool start_req;
    bool over_cut;
    bool pre_wait;
    bool back_hold;
    bool rest_cancel;
    bool auto_start;
    bool want;
    bool ready;
    bool stay;
    bool join_hold;
} conn_now_t;
static bool starts_new(const conn_now_t *n)
{
    return n->start_press || n->auto_start || n->sched_off;
}
typedef struct {
    int32_t limit_da;
    int32_t room_da;
    bool room_ok;
    int32_t spare_da;
    bool spare_ok;
    bool prio_one;
    bool even_hold;
} home_t;
#define CONN_INIT { .lamp = LAMP_DARK, .start_held = true, .prio_held = true, \
                    .lower_age_ms = LOWER_NEVER_MS, .pause_age_ms = REST_NEVER_MS, \
                    .prev_pause_age_ms = REST_NEVER_MS, .hot_cap_da = NO_CAP_DA }
#define STATE_INIT { .c = { CONN_INIT, CONN_INIT }, .bad_ms = BAD_NEVER_MS, .reset_held = true, \
                     .even_ms = EVEN_NEVER_MS, .back_age_ms = BACK_NEVER_MS }
static state_t s = STATE_INIT;
void ctrl_init(void)
{
    static const state_t init = STATE_INIT;
    s = init;
}
static int32_t min_i32(int32_t a, int32_t b)
{
    return a < b ? a : b;
}
static int32_t max_i32(int32_t a, int32_t b)
{
    return a > b ? a : b;
}
static int32_t tick(int32_t ms, int32_t limit)
{
    return min_i32(ms + STEP_MS, limit);
}
static int32_t lamp_for(int32_t car, bool relay, bool waiting, int32_t prev_lamp)
{
    switch (car) {
    case CAR_FULL:
        return LAMP_DONE;
    case CAR_REQUEST:
        if (relay) {
            return LAMP_CHARGING;
        }
        return waiting ? LAMP_WAITING : LAMP_PLUGGED;
    case CAR_NOT_READY:
        if (waiting) {
            return LAMP_WAITING;
        }
        return prev_lamp == LAMP_DONE ? LAMP_DONE : LAMP_PLUGGED;
    default:
        return LAMP_DARK;
    }
}
static bool in_window(int32_t clock_min, int32_t start_min, int32_t end_min)
{
    const bool after_start = clock_min >= start_min;
    const bool before_end = clock_min < end_min;
    return start_min <= end_min ? after_start && before_end : after_start || before_end;
}
static bool sched_window(const sched_t *set, int32_t clock_min)
{
    return in_window(clock_min, set->start_min, set->end_min);
}
static int32_t minutes_until(int32_t from_min, int32_t to_min)
{
    return (to_min + DAY_MIN - from_min) % DAY_MIN;
}
static bool same_slot(const sched_t *set, int32_t cut_min, int32_t outage_min)
{
    return set->on && sched_window(set, cut_min) && outage_min < minutes_until(cut_min, set->end_min);
}
static void restore(conn_state_t *c, const saved_t *sv, const sched_t *set, int32_t cut_min, int32_t outage_min)
{
    const bool healthy = sv->fault == FAULT_NONE && !sv->need_reset;
    const bool has_user = sv->user != CARD_NONE;
    const bool live = has_user && (sv->lamp == LAMP_CHARGING || sv->lamp == LAMP_WAITING);
    const bool was_charging = live && sv->lamp == LAMP_CHARGING && healthy;
    const bool done = sv->lamp == LAMP_DONE;
    const bool same = same_slot(set, cut_min, outage_min);
    c->user = sv->user;
    c->owner = sv->user;
    c->back = live;
    c->paused = live;
    c->been_on = was_charging;
    c->lock = was_charging || (done && has_user && healthy);
    c->prio = live && sv->prio && !sv->need_reset;
    c->need_reset = sv->need_reset;
    c->fault = sv->fault == FAULT_NONE && sv->need_reset ? FAULT_LEAK : sv->fault;
    c->fault_count = sv->need_reset ? FAULT_LIMIT : sv->fault != FAULT_NONE ? 1 : 0;
    c->lamp = done ? LAMP_DONE : LAMP_DARK;
    c->been_full = done;
    c->missed = has_user && sv->lamp == LAMP_PLUGGED && same;
    c->skip = has_user && (sv->lamp == LAMP_PLUGGED || done) && same;
    c->was_open = set->on && sched_window(set, cut_min);
    c->extra_min = was_charging && c->was_open ? minutes_until(cut_min, set->end_min) : 0;
}
static void restore_all(const ctrl_in_t *in, const conn_now_t n[CONN_COUNT])
{
    const saved_t saved[CONN_COUNT] = {
        { in->saved_lamp_a, in->saved_user_a, in->saved_prio_a != 0, in->saved_fault_a, in->saved_need_reset_a != 0 },
        { in->saved_lamp_b, in->saved_user_b, in->saved_prio_b != 0, in->saved_fault_b, in->saved_need_reset_b != 0 },
    };
    const int32_t cut_min = (in->clock_min + OUTAGE_DAYS_MIN - in->outage_min) % DAY_MIN;
    FOR_EACH_CONN(k) {
        restore(&s.c[k], &saved[k], &n[k].set, cut_min, in->outage_min);
    }
    s.c[CONN_B].prio = s.c[CONN_B].prio && !s.c[CONN_A].prio;
    s.clock_held = cut_min;
}
static void find_window(const conn_state_t *p, conn_state_t *c, conn_now_t *n, int32_t clock_min,
                        bool was_in, bool first)
{
    const sched_t *set = &n->set;
    const bool window = sched_window(set, clock_min);
    const bool same_set = first || (set->start_min == p->sched_start_min && set->end_min == p->sched_end_min);
    const bool live = p->relay || p->pending || p->paused || p->join_left_ms > 0;
    const int32_t step_min = first || n->clock_step_min > CLOCK_BACK_MIN ? 0 : n->clock_step_min;
    n->sched = set->on && set->start_min != set->end_min;
    c->extra_min = n->sched && same_set && n->car != CAR_NONE && live
                       ? max_i32(p->extra_min - step_min, 0) : 0;
    c->sched_start_min = set->start_min;
    c->sched_end_min = set->end_min;
    n->open = set->on && (window || c->extra_min > 0);
    n->at_start = set->on && window && !was_in;
}
static void update_fault(const conn_state_t *p, conn_state_t *c, const conn_now_t *n, bool reset_press)
{
    const bool cause = n->leak || n->temp_dc > FAULT_TEMP_DC;
    const bool shown = p->fault != FAULT_NONE;
    const bool fault_new = cause && !shown;
    const bool fault_end = shown && !cause &&
                           (p->need_reset ? reset_press : p->clear_ms >= FAULT_CLEAR_MS);
    if (cause) {
        c->fault = n->leak ? FAULT_LEAK : FAULT_HOT;
    } else if (fault_end) {
        c->fault = FAULT_NONE;
    }
    c->clear_ms = cause || c->fault == FAULT_NONE ? 0 : tick(p->clear_ms, FAULT_CLEAR_MS);
    if (p->need_reset) {
        c->fault_count = fault_end ? 0 : p->fault_count;
    } else if (n->car == CAR_NONE) {
        c->fault_count = 0;
    } else if (fault_new) {
        c->fault_count = min_i32(p->fault_count + 1, FAULT_LIMIT);
    }
    c->need_reset = fault_new ? n->car != CAR_NONE && p->fault_count + 1 >= FAULT_LIMIT
                              : p->need_reset && !fault_end;
    c->hot = n->temp_dc > HOT_ON_DC || (p->hot && n->temp_dc >= HOT_OFF_DC);
}
static void read_buttons(const conn_state_t *p, conn_now_t *n)
{
    n->expire = p->auth_age_min >= DAY_MIN && n->solar_on && !n->set.on;
    n->stop = n->stop && !p->lock;
    n->start_press = n->start && !p->start_held;
    n->start_use = n->start && !n->stop && (n->start_press || (p->stop_held && p->hold_live));
    const bool in_use = p->lock || p->pending || p->paused || p->join_left_ms > 0 || p->hold_live ||
                        p->sched_hold || p->missed;
    n->held_user = n->car != CAR_NONE && !n->expire && in_use ? p->user : CARD_NONE;
}
static bool plugged_not_full(int32_t car)
{
    return car == CAR_NOT_READY || car == CAR_REQUEST;
}
static void bind_cards(const state_t *p, conn_now_t n[CONN_COUNT], int32_t card)
{
    const int32_t held_a = n[CONN_A].held_user;
    const int32_t held_b = n[CONN_B].held_user;
    const bool tap = card != CARD_NONE && card != p->card_held;
    const bool registered = card >= CARD_FIRST && card <= CARD_LAST;
    const bool in_use = card == held_a || card == held_b;
    const bool has_free = held_a == CARD_NONE || held_b == CARD_NONE;
    const bool fresh = tap && registered && !in_use && has_free;
    const int32_t live = fresh ? card : p->card_wait;
    const int32_t clock = s.clock_held;
    const int32_t live_min = fresh ? 0 : (clock + DAY_MIN - p->card_clock) % DAY_MIN;
    bool used = false;
    FOR_EACH_CONN(k) {
        n[k].start_bind = live != CARD_NONE && n[k].held_user == CARD_NONE && !n[k].expire &&
                          n[k].start_use && plugged_not_full(n[k].car);
        n[k].bind_age_min = live_min;
        used = used || n[k].start_bind;
    }
    const bool by_start = used;
    bool card_bound = false;
    FOR_EACH_CONN(k) {
        const conn_state_t *pc = &p->c[k];
        conn_state_t *c = &s.c[k];
        const bool sched_free = n[k].held_user == CARD_NONE && !n[k].start_bind && n[k].open &&
                                !n[k].expire && !pc->skip && plugged_not_full(n[k].car) && !n[k].stop;
        const bool owner_bind = sched_free && pc->owner != CARD_NONE &&
                                (!pc->stopped || n[k].at_start);
        const bool card_bind = sched_free && !owner_bind && !pc->stopped && live != CARD_NONE &&
                               !by_start && !card_bound;
        card_bound = card_bound || card_bind;
        used = used || card_bind || (owner_bind && pc->owner == live);
        n[k].card_stop = tap && card == n[k].held_user && (pc->lock || pc->been_on);
        if (n[k].card_stop) {
            c->user = CARD_NONE;
        } else if (n[k].held_user != CARD_NONE) {
            c->user = n[k].held_user;
        } else if (n[k].start_bind || card_bind) {
            c->user = live;
        } else {
            c->user = owner_bind ? pc->owner : CARD_NONE;
        }
        if (n[k].car == CAR_NONE || n[k].expire) {
            c->owner = CARD_NONE;
        } else if (c->user != CARD_NONE) {
            c->owner = c->user;
        }
        c->stopped = n[k].card_stop ||
                     (pc->stopped && n[k].car != CAR_NONE && c->user == CARD_NONE);
    }
    const bool due = !fresh && p->card_age_ms + STEP_MS >= CARD_WAIT_MS;
    const bool keep = live != CARD_NONE && !used && !due;
    s.card_wait = keep ? live : CARD_NONE;
    s.card_age_ms = keep && !fresh ? p->card_age_ms + STEP_MS : 0;
    s.card_clock = !keep ? 0 : fresh ? clock : p->card_clock;
    FOR_EACH_CONN(k) {
        n[k].card_ok = !n[k].expire &&
                       (s.c[k].user != CARD_NONE || (keep && (!fresh || n[k].start_press)));
    }
    if (card == CARD_NONE) {
        s.card_msg = MSG_NONE;
    } else if (tap || p->card_msg == MSG_NONE) {
        s.card_msg = registered && (has_free || in_use) ? MSG_ACCEPTED : MSG_REFUSED;
    }
    const bool still_held = card == CARD_NONE && p->card_held != CARD_NONE &&
                            p->card_off_ms + STEP_MS < CARD_OFF_MS;
    s.card_held = still_held ? p->card_held : card;
    s.card_off_ms = still_held ? p->card_off_ms + STEP_MS : 0;
}
static void decide_prio(const state_t *p, conn_now_t n[CONN_COUNT])
{
    bool take[CONN_COUNT];
    bool keep[CONN_COUNT];
    FOR_EACH_CONN(k) {
        const conn_state_t *pc = &p->c[k];
        const bool press = n[k].prio_btn && !pc->prio_held;
        const bool can = plugged_not_full(n[k].car) && n[k].held_user != CARD_NONE &&
                         !s.c[k].need_reset && !n[k].card_stop && !n[k].stop;
        const bool live = pc->relay || pc->pending || pc->paused || pc->join_left_ms > 0;
        take[k] = press && !pc->prio && can && !pc->stop_held && (live || pc->sched_hold);
        keep[k] = pc->prio && !press && can && live;
    }
    s.c[CONN_A].prio = take[CONN_A] || (keep[CONN_A] && !take[CONN_B]);
    s.c[CONN_B].prio = (take[CONN_B] || keep[CONN_B]) && !take[CONN_A];
    FOR_EACH_CONN(k) {
        s.c[k].prio_held = n[k].prio_btn;
        n[k].closed = n[k].set.on && !n[k].open && !s.c[k].prio;
        n[k].sun_mode = n[k].solar_on && !n[k].open && !s.c[k].prio;
    }
}
static int32_t pair_sun_cap(const conn_now_t n[CONN_COUNT], int32_t spare_da)
{
    const bool a = n[CONN_A].sun_mode;
    const bool b = n[CONN_B].sun_mode;
    if (!a && !b) {
        return NO_CAP_DA;
    }
    return max_i32(a && b ? spare_da / 2 : spare_da, MIN_OFFER_DA);
}
static home_t update_home(const ctrl_in_t *in, const state_t *p)
{
    if (in->home_load_da >= 0 && in->home_load_da <= LOAD_MAX_DA) {
        s.last_load_da = in->home_load_da;
        s.bad_ms = 0;
    } else {
        s.bad_ms = tick(p->bad_ms, BAD_NEVER_MS);
    }
    home_t h;
    h.limit_da = in->home_limit_da < LIMIT_MIN_DA ? LIMIT_FALLBACK_DA : in->home_limit_da;
    h.room_da = h.limit_da - s.last_load_da;
    h.room_ok = s.bad_ms <= BAD_LIMIT_MS && h.room_da >= MIN_OFFER_DA;
    h.spare_da = in->solar_spare_da;
    h.spare_ok = h.spare_da >= MIN_OFFER_DA;
    h.prio_one = s.c[CONN_A].prio != s.c[CONN_B].prio;
    s.even_ms = h.prio_one ? 0 : tick(p->even_ms, EVEN_NEVER_MS);
    h.even_hold = !h.prio_one && s.even_ms <= SETTLE_MS;
    return h;
}
static int32_t sun_cap(const conn_now_t *n, int32_t spare_da)
{
    return n->sun_mode ? max_i32(spare_da, MIN_OFFER_DA) : NO_CAP_DA;
}
static int32_t heat_top(const conn_state_t *p, const conn_state_t *c, int32_t car)
{
    if (!c->hot || car == CAR_NONE) {
        return NO_CAP_DA;
    }
    if (p->hot_cap_da < NO_CAP_DA) {
        return p->hot_cap_da;
    }
    return p->relay ? max_i32(p->offer_da / 2, MIN_OFFER_DA) : NO_CAP_DA;
}
static int32_t cap_of(const state_t *p, const conn_now_t n[CONN_COUNT], const home_t *h, int k)
{
    return min_i32(min_i32(n[k].cable_da, sun_cap(&n[k], h->spare_da)),
                   heat_top(&p->c[k], &s.c[k], n[k].car));
}
static int32_t join_cap(const state_t *p, const home_t *h, int k)
{
    if (p->c[k].relay || !p->c[!k].relay) {
        return NO_CAP_DA;
    }
    return max_i32(h->room_da - p->c[!k].offer_da, MIN_OFFER_DA);
}
static void find_shares(const state_t *p, conn_now_t n[CONN_COUNT], const home_t *h)
{
    if (!h->prio_one) {
        const int32_t pair_da = min_i32(min_i32(n[CONN_A].cable_da, n[CONN_B].cable_da),
                                        min_i32(h->room_da / 2, pair_sun_cap(n, h->spare_da)));
        n[CONN_A].share_da = pair_da;
        n[CONN_B].share_da = pair_da;
        return;
    }
    const int k = s.c[CONN_A].prio ? CONN_A : CONN_B;
    const conn_state_t *pc = &p->c[k];
    const int32_t cap_da = cap_of(p, n, h, k);
    const int32_t other_cap_da = cap_of(p, n, h, !k);
    const int32_t top_da = min_i32(cap_da, h->room_da - min_i32(other_cap_da, h->room_da / 3));
    const int32_t now_da = pc->relay ? min_i32(top_da, pc->offer_da) : top_da;
    const int32_t half_da = now_da == cap_da ? NO_CAP_DA : max_i32(now_da / 2, MIN_OFFER_DA);
    const int32_t rest_da = min_i32(min_i32(other_cap_da, h->room_da - top_da), half_da);
    n[k].share_da = min_i32(top_da, join_cap(p, h, k));
    n[!k].share_da = min_i32(rest_da, join_cap(p, h, !k));
}
static bool just_lowered(const conn_state_t *p)
{
    return p->relay && p->lower_age_ms + STEP_MS <= LOWER_LIMIT_MS;
}
static void find_over_cut(const state_t *p, conn_now_t n[CONN_COUNT], const home_t *h)
{
    const bool both_on = p->c[CONN_A].relay && p->c[CONN_B].relay;
    const bool over_home = s.last_load_da + n[CONN_A].meas_da + n[CONN_B].meas_da > h->limit_da;
    FOR_EACH_CONN(k) {
        const conn_state_t *pc = &p->c[k];
        const bool over_draw = pc->relay && n[k].meas_da > pc->offer_da + OVER_MARGIN_DA;
        s.c[k].over_ms = over_draw ? pc->over_ms + STEP_MS : 0;
        n[k].over_cut = s.c[k].over_ms > OVER_LIMIT_MS ||
                        (over_draw && both_on && over_home && !just_lowered(pc) &&
                         pc->offer_da <= n[k].share_da);
    }
}
static void decide_want(const conn_state_t *p, conn_state_t *c, conn_now_t *n)
{
    const bool has_card = c->user != CARD_NONE;
    n->sched_off = p->sched_hold && (!n->set.on || (c->prio && !p->prio)) && !p->stop_held;
    n->start_req = has_card && !n->stop && !n->over_cut && !n->closed &&
                   (n->start_use || n->sched_off);
    n->pre_wait = p->paused || p->join_left_ms > 0;
    n->back_hold = p->back && s.back_age_ms < BACK_HOLD_MS;
    n->miss_now = n->at_start && p->need_reset && !p->relay && c->need_reset &&
                  c->fault != FAULT_NONE && has_card;
    n->rest_cancel = n->card_stop || n->miss_now || (p->paused && n->stop) ||
                     (n->pre_wait && p->been_on && n->start_press && !p->back);
    n->auto_start = has_card && n->open && n->car == CAR_REQUEST && !p->skip && !n->stop &&
                    !p->stop_held && !n->over_cut && !n->rest_cancel;
    n->want = n->car == CAR_REQUEST && !n->stop && !n->over_cut && !n->rest_cancel && !n->expire && !n->closed &&
              (n->start_req || n->auto_start || p->relay || p->pending || n->pre_wait);
    const bool restart = n->start_req || (n->auto_start && p->refill_left_ms == 0);
    if (restart && !n->pre_wait && p->been_full) {
        c->refill_left_ms = REFILL_MS;
    } else {
        c->refill_left_ms = p->refill_left_ms > STEP_MS ? p->refill_left_ms - STEP_MS : 0;
    }
}
static bool long_rest_done(const conn_state_t *p)
{
    return !p->long_rest || p->pause_age_ms + STEP_MS >= LONG_REST_MS;
}
static bool candidate(const conn_state_t *p, const conn_state_t *c, const conn_now_t *n, bool room_ok)
{
    const bool rested = room_ok && p->room_ms + STEP_MS >= ROOM_HOLD_MS &&
                        (c->prio || c->sun_ms >= SUN_HOLD_MS) && long_rest_done(p);
    return n->want && c->fault == FAULT_NONE && !n->back_hold && (!p->paused || rested);
}
static void decide_ready(const state_t *p, conn_now_t n[CONN_COUNT], const home_t *h)
{
    const bool sun_both = n[CONN_A].sun_mode && n[CONN_B].sun_mode;
    const bool spare_two = h->spare_da >= min_i32(h->room_da, PAIR_ROOM_DA);
    bool cand[CONN_COUNT];
    FOR_EACH_CONN(k) {
        const conn_state_t *pc = &p->c[k];
        conn_state_t *c = &s.c[k];
        const bool other_uses = p->c[!k].relay && n[!k].want && s.c[!k].fault == FAULT_NONE;
        const bool a_first = k == CONN_B && !pc->relay && cand[CONN_A];
        const bool rival = sun_both && (other_uses || a_first);
        n[k].sun_enough = h->spare_ok && (!rival || spare_two);
        c->sun_ms = pc->paused && n[k].sun_enough ? tick(pc->sun_ms, SUN_HOLD_MS) : 0;
        const bool lack = pc->relay && n[k].sun_mode && !n[k].sun_enough;
        n[k].short_now_ms = lack ? tick(pc->short_ms, SHORT_OVER_MS) : pc->short_ms;
        cand[k] = candidate(pc, c, &n[k], h->room_ok);
    }
    FOR_EACH_CONN(k) {
        const conn_state_t *pc = &p->c[k];
        conn_state_t *c = &s.c[k];
        const bool b_ends = k == CONN_A && h->spare_ok && n[CONN_B].short_now_ms > SHORT_LIMIT_MS;
        const bool sun_ok = !n[k].sun_mode || n[k].sun_enough ||
                            (pc->relay && (n[k].short_now_ms <= SHORT_LIMIT_MS || b_ends));
        n[k].yield = !c->prio && !n[k].sun_mode && h->room_ok && h->room_da < PAIR_ROOM_DA && h->spare_ok &&
                     n[!k].sun_mode && cand[!k] &&
                     (p->c[!k].relay || s.c[!k].refill_left_ms == 0 || !pc->relay);
        n[k].give = s.c[!k].prio && !c->prio && cand[!k] && h->room_ok &&
                    h->room_da < min_i32(PRIO_ROOM_DA, cap_of(p, n, h, !k) + MIN_OFFER_DA);
        const bool gives_way = n[k].yield || n[k].give;
        n[k].go_ok = h->room_ok && c->fault == FAULT_NONE && sun_ok && !gives_way && !n[k].back_hold;
        c->room_ms = pc->paused && h->room_ok && !gives_way ? tick(pc->room_ms, ROOM_HOLD_MS) : 0;
        const bool rest_done = c->room_ms >= ROOM_HOLD_MS && long_rest_done(pc) &&
                               (!n[k].sun_mode || c->sun_ms >= SUN_HOLD_MS);
        n[k].ready = n[k].want && n[k].go_ok && (!pc->paused || rest_done);
        n[k].stay = n[k].ready && pc->relay;
    }
}
static bool b_first(const conn_now_t n[CONN_COUNT])
{
    const sched_t *a = &n[CONN_A].set;
    const sched_t *b = &n[CONN_B].set;
    if (s.c[CONN_A].prio || s.c[CONN_B].prio) {
        return s.c[CONN_B].prio;
    }
    return b->on && (!a->on || minutes_until(s.clock_held, b->end_min) < minutes_until(s.clock_held, a->end_min));
}
static void decide_join(const state_t *p, conn_now_t n[CONN_COUNT], const home_t *h)
{
    const conn_state_t *pa = &p->c[CONN_A];
    const conn_state_t *pb = &p->c[CONN_B];
    const bool both_ready = n[CONN_A].ready && n[CONN_B].ready;
    const bool join_late = both_ready && h->room_da >= PAIR_ROOM_DA && pa->paused && pb->paused;
    const bool join_press = both_ready && starts_new(&n[CONN_A]) && starts_new(&n[CONN_B]) &&
                            !pa->relay && !pb->relay && !n[CONN_A].pre_wait && !n[CONN_B].pre_wait;
    const int32_t gap_ms = max_i32(p->gap_left_ms - STEP_MS, 0);
    bool new_here[CONN_COUNT];
    bool refill[CONN_COUNT];
    FOR_EACH_CONN(k) {
        const conn_state_t *pc = &p->c[k];
        const conn_state_t *po = &p->c[!k];
        const bool other_resumes = n[!k].ready && po->paused && po->been_on;
        new_here[k] = n[k].ready && !pc->relay && pc->join_left_ms == 0;
        refill[k] = new_here[k] && s.c[k].refill_left_ms > 0 && (n[!k].stay || other_resumes);
    }
    const bool back_both = pa->back && pb->back && new_here[CONN_A] && new_here[CONN_B] &&
                           !refill[CONN_A] && !refill[CONN_B];
    const int first = b_first(n) ? CONN_B : CONN_A;
    FOR_EACH_CONN(k) {
        const conn_state_t *pc = &p->c[k];
        const conn_state_t *po = &p->c[!k];
        const bool other_stays = n[!k].stay;
        const bool join_back = pc->back && new_here[k] && !refill[k] &&
                               (back_both ? k != first : n[!k].ready && !refill[!k] && gap_ms > 0);
        const bool join_new = refill[k] ||
                              (new_here[k] && other_stays &&
                               (po->offer_da > n[!k].share_da || just_lowered(po)));
        const bool join_keep = n[k].ready && pc->join_left_ms > STEP_MS && other_stays;
        const bool after_a = k == CONN_B && !n[CONN_A].join_hold;
        int32_t left_ms = 0;
        if (join_back) {
            left_ms = back_both ? BACK_GAP_MS : max_i32(gap_ms, JOIN_MS);
        } else if (join_new) {
            left_ms = s.c[k].refill_left_ms > JOIN_MS ? s.c[k].refill_left_ms : JOIN_MS;
        } else if (after_a && (join_late || join_press)) {
            left_ms = join_late ? JOIN_LATE_MS : JOIN_PRESS_MS;
            s.c[k].refill_left_ms = 0;
        } else if (join_keep) {
            left_ms = pc->join_left_ms - STEP_MS;
        }
        if (s.c[k].prio && !join_back && !(join_keep && pc->back)) {
            left_ms = min_i32(left_ms, PRIO_JOIN_MS);
        }
        s.c[k].join_left_ms = left_ms;
        n[k].join_hold = left_ms > 0;
    }
}
static void decide_relay(const conn_state_t *p, conn_state_t *c, const conn_now_t *n)
{
    c->relay = n->ready && !n->join_hold;
    c->paused = (n->want && !n->ready) ||
                (n->pre_wait && n->car == CAR_NOT_READY && !n->stop && !n->rest_cancel &&
                 !n->expire && !n->closed);
    c->lock = n->car != CAR_NONE && !n->card_stop && c->fault == FAULT_NONE &&
              (c->relay || p->lock);
    c->been_on = c->relay || ((c->paused || n->join_hold) && p->been_on);
}
static void update_gap(const state_t *p)
{
    const bool back_on = (p->c[CONN_A].back && s.c[CONN_A].relay) || (p->c[CONN_B].back && s.c[CONN_B].relay);
    s.gap_left_ms = back_on ? BACK_GAP_MS : max_i32(p->gap_left_ms - STEP_MS, 0);
}
static void decide_offer(const state_t *p, const conn_now_t n[CONN_COUNT], const home_t *h)
{
    bool sharing = true;
    int32_t pair_da = n[CONN_A].share_da;
    FOR_EACH_CONN(k) {
        const conn_state_t *pc = &p->c[k];
        const int32_t left_ms = s.c[k].join_left_ms;
        sharing = sharing && (s.c[k].relay || (left_ms > 0 && left_ms <= JOIN_MS));
        if (pc->relay && !pc->heat_low) {
            const bool hold = h->even_hold && pc->offer_da >= MIN_OFFER_DA;
            pair_da = min_i32(pair_da, pc->offer_da + (hold ? 0 : RAMP_DA));
        }
        if (h->even_hold && left_ms == 0) {
            pair_da = min_i32(pair_da, join_cap(p, h, k));
        }
    }
    const bool prio_split = sharing && h->prio_one;
    const bool both_were_on = p->c[CONN_A].relay && p->c[CONN_B].relay;
    FOR_EACH_CONN(k) {
        const conn_state_t *pc = &p->c[k];
        const conn_state_t *po = &p->c[!k];
        conn_state_t *c = &s.c[k];
        const int32_t level_da = prio_split ? n[k].share_da
                                 : sharing ? pair_da
                                            : min_i32(min_i32(n[k].cable_da, h->room_da),
                                                      sun_cap(&n[k], h->spare_da));
        c->hot_cap_da = heat_top(pc, c, n[k].car);
        if (c->relay && !pc->relay && c->hot && c->hot_cap_da == NO_CAP_DA) {
            c->hot_cap_da = max_i32(level_da / 2, MIN_OFFER_DA);
        }
        c->offer_da = 0;
        c->lower_age_ms = LOWER_NEVER_MS;
        c->heat_low = false;
        if (!c->relay) {
            continue;
        }
        c->offer_da = min_i32(level_da, c->hot_cap_da);
        if (pc->relay) {
            const bool hold_up = prio_split && both_were_on && pc->offer_da >= MIN_OFFER_DA &&
                                 (po->offer_da > n[!k].share_da ||
                                  po->lower_age_ms + STEP_MS < SETTLE_MS);
            c->offer_da = min_i32(c->offer_da, pc->offer_da + (hold_up ? 0 : RAMP_DA));
            c->lower_age_ms = c->offer_da < pc->offer_da ? 0
                                                         : tick(pc->lower_age_ms, LOWER_NEVER_MS);
        }
        const bool at_hot_cap = c->offer_da == c->hot_cap_da;
        c->heat_low = (c->offer_da < level_da && (at_hot_cap || pc->heat_low)) ||
                      (prio_split && c->hot && at_hot_cap);
    }
}
static void count_rests(const conn_state_t *p, conn_state_t *c, const conn_now_t *n, bool room_ok)
{
    const bool charge_rest = c->paused && p->relay && (!room_ok || n->yield || n->give);
    if (n->car == CAR_NONE) {
        c->pause_age_ms = REST_NEVER_MS;
        c->prev_pause_age_ms = REST_NEVER_MS;
    } else if (charge_rest) {
        c->pause_age_ms = 0;
        c->prev_pause_age_ms = tick(p->pause_age_ms, REST_NEVER_MS);
    } else {
        c->pause_age_ms = tick(p->pause_age_ms, REST_NEVER_MS);
        c->prev_pause_age_ms = tick(p->prev_pause_age_ms, REST_NEVER_MS);
    }
    c->long_rest = charge_rest ? p->prev_pause_age_ms + STEP_MS <= REST_WINDOW_MS
                               : c->paused && p->paused && p->long_rest;
}
static void remember_buttons(const conn_state_t *p, conn_state_t *c, const conn_now_t *n)
{
    const bool not_ready = n->car == CAR_NOT_READY;
    const bool plugged = plugged_not_full(n->car);
    const bool wait_due = p->pending && p->wait_ms + STEP_MS >= WAIT_LIMIT_MS;
    const bool cut_other = n->over_cut || (not_ready && p->relay && !n->start_req);
    const bool ended_other = cut_other || n->closed || (not_ready && wait_due && !n->start_req);
    c->pending = not_ready && !n->stop && !n->card_stop && !n->expire && !n->closed &&
                 !n->pre_wait &&
                 (n->start_req || (p->pending && !wait_due));
    c->wait_ms = (c->pending && !n->start_req) ? p->wait_ms + STEP_MS : 0;
    const bool usable_press = n->start_press && !(n->stop && p->need_press);
    c->hold_live = n->start && plugged && n->card_ok && !ended_other && !n->rest_cancel &&
                   (usable_press || p->hold_live);
    if (cut_other) {
        c->need_press = true;
    } else if (n->start_req || n->auto_start || !plugged) {
        c->need_press = false;
    }
    c->been_full = n->car == CAR_FULL || (p->been_full && n->car != CAR_NONE && !c->relay);
    if (!c->pending && !c->paused && !n->join_hold) {
        c->refill_left_ms = 0;
    }
    c->start_held = n->start;
    c->stop_held = n->stop;
}
static void remember_skip(const conn_state_t *p, conn_state_t *c, const conn_now_t *n)
{
    const bool known = c->user != CARD_NONE || p->owner != CARD_NONE;
    const bool ended = c->stopped ||
                       (known && (n->stop || n->over_cut || n->rest_cancel || n->car == CAR_FULL ||
                                  (n->car == CAR_NOT_READY && p->relay)));
    if (!n->sched || n->car == CAR_NONE) {
        c->skip = false;
    } else if (n->open) {
        c->skip = p->skip || ended;
    } else if (known && n->stop && !p->stop_held) {
        c->skip = true;
    } else if (p->was_open || (n->start_press && !n->stop)) {
        c->skip = false;
    }
    c->was_open = n->open;
}
static void remember_missed(const conn_state_t *p, conn_state_t *c, const conn_now_t *n)
{
    c->missed = n->miss_now || (p->missed && n->open && plugged_not_full(n->car) &&
                                c->user != CARD_NONE && !c->relay && !n->stop);
}
static void remember_sun(const conn_state_t *p, conn_state_t *c, const conn_now_t *n)
{
    c->short_ms = c->been_on ? n->short_now_ms : 0;
    const bool sun_wait = n->sun_mode && (!n->sun_enough || (p->paused && c->sun_ms < SUN_HOLD_MS));
    c->sun_only = (n->start_bind || p->sun_only) && c->user != CARD_NONE && !c->been_on &&
                  n->solar_on && !c->prio && !n->set.on &&
                  (c->pending || n->join_hold || (c->paused && sun_wait));
    if (!c->sun_only) {
        c->auth_age_min = 0;
    } else {
        c->auth_age_min = n->start_bind ? n->bind_age_min
                                        : min_i32(p->auth_age_min + n->clock_step_min, DAY_MIN);
    }
}
static void remember_back(const conn_state_t *p, conn_state_t *c)
{
    c->back = p->back && !c->relay && c->user != CARD_NONE &&
              (c->pending || c->paused || c->join_left_ms > 0 ||
               (c->sched_hold && s.back_age_ms < BACK_HOLD_MS));
}
static bool may_wait(const conn_state_t *p, const conn_state_t *c, const conn_now_t *n)
{
    return !c->relay &&
           (n->car == CAR_REQUEST || (n->car == CAR_NOT_READY && p->lamp != LAMP_DONE));
}
void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    conn_now_t n[CONN_COUNT] = {
        { .car = in->car_a, .start = in->start_btn_a != 0, .stop = in->stop_btn_a != 0,
          .cable_da = in->cable_a_da, .meas_da = in->meas_a_da,
          .leak = in->leak_a != 0, .temp_dc = in->temp_a_dc, .solar_on = in->solar_on_a != 0,
          .prio_btn = in->prio_btn_a != 0,
          .set = { in->sched_on_a != 0, in->sched_start_a_min, in->sched_end_a_min } },
        { .car = in->car_b, .start = in->start_btn_b != 0, .stop = in->stop_btn_b != 0,
          .cable_da = in->cable_b_da, .meas_da = in->meas_b_da,
          .leak = in->leak_b != 0, .temp_dc = in->temp_b_dc, .solar_on = in->solar_on_b != 0,
          .prio_btn = in->prio_btn_b != 0,
          .set = { in->sched_on_b != 0, in->sched_start_b_min, in->sched_end_b_min } },
    };
    const bool first = s.back_age_ms < 0;
    const bool restored = first && in->saved_ok != 0;
    if (restored) {
        restore_all(in, n);
    }
    const state_t p = s;
    s.back_age_ms = tick(p.back_age_ms, BACK_MAX_MS);
    FOR_EACH_CONN(k) {
        n[k].clock_step_min = minutes_until(p.clock_held, in->clock_min);
        const bool was_in = restored ? same_slot(&n[k].set, p.clock_held, in->outage_min)
                                     : sched_window(&n[k].set, p.clock_held);
        find_window(&p.c[k], &s.c[k], &n[k], in->clock_min, was_in, first);
    }
    s.clock_held = in->clock_min;
    const bool reset_press = in->reset_btn != 0 && !p.reset_held;
    s.reset_held = in->reset_btn != 0;
    FOR_EACH_CONN(k) {
        update_fault(&p.c[k], &s.c[k], &n[k], reset_press);
        read_buttons(&p.c[k], &n[k]);
    }
    bind_cards(&p, n, in->card_id);
    decide_prio(&p, n);
    const home_t home = update_home(in, &p);
    find_shares(&p, n, &home);
    find_over_cut(&p, n, &home);
    FOR_EACH_CONN(k) {
        decide_want(&p.c[k], &s.c[k], &n[k]);
    }
    decide_ready(&p, n, &home);
    decide_join(&p, n, &home);
    FOR_EACH_CONN(k) {
        decide_relay(&p.c[k], &s.c[k], &n[k]);
    }
    update_gap(&p);
    decide_offer(&p, n, &home);
    FOR_EACH_CONN(k) {
        conn_state_t *c = &s.c[k];
        count_rests(&p.c[k], c, &n[k], home.room_ok);
        remember_buttons(&p.c[k], c, &n[k]);
        remember_skip(&p.c[k], c, &n[k]);
        remember_missed(&p.c[k], c, &n[k]);
        remember_sun(&p.c[k], c, &n[k]);
        const bool can_wait = may_wait(&p.c[k], c, &n[k]);
        c->sched_hold = can_wait && n[k].sched && !c->skip &&
                        (c->user != CARD_NONE || c->owner != CARD_NONE);
        remember_back(&p.c[k], c);
        const bool waiting = c->pending || c->paused || n[k].join_hold || c->sched_hold ||
                             (can_wait && c->lock);
        c->lamp = lamp_for(n[k].car, c->relay, waiting, p.c[k].lamp);
    }
    out->relay_a = s.c[CONN_A].relay ? 1 : 0;
    out->offer_a_da = s.c[CONN_A].offer_da;
    out->lamp_a = s.c[CONN_A].lamp;
    out->relay_b = s.c[CONN_B].relay ? 1 : 0;
    out->offer_b_da = s.c[CONN_B].offer_da;
    out->lamp_b = s.c[CONN_B].lamp;
    out->card_msg = s.card_msg;
    out->lock_a = s.c[CONN_A].lock ? 1 : 0;
    out->user_a = s.c[CONN_A].user;
    out->lock_b = s.c[CONN_B].lock ? 1 : 0;
    out->user_b = s.c[CONN_B].user;
    out->fault_a = s.c[CONN_A].fault;
    out->need_reset_a = s.c[CONN_A].need_reset ? 1 : 0;
    out->fault_b = s.c[CONN_B].fault;
    out->need_reset_b = s.c[CONN_B].need_reset ? 1 : 0;
    out->prio_a = s.c[CONN_A].prio ? 1 : 0;
    out->prio_b = s.c[CONN_B].prio ? 1 : 0;
}

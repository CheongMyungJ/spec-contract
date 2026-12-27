#include "controller.h"
#include <stdbool.h>
enum { CAR_NONE = 0, CAR_NOT_READY = 1, CAR_REQUEST = 2, CAR_FULL = 3 };
enum { MSG_NONE = 0, MSG_ACCEPTED = 1, MSG_REFUSED = 2 };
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
#define JOIN_LATE_ROOM_DA (2 * MIN_OFFER_DA)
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
} conn_state_t;
typedef struct {
    conn_state_t c[CONN_COUNT];
    int32_t last_load_da;
    int32_t bad_ms;
    int32_t card_held;
    int32_t card_off_ms;
    int32_t card_wait;
    int32_t card_age_ms;
    int32_t card_msg;
    int32_t clock_held;
} state_t;
typedef struct {
    int32_t car;
    bool start;
    bool stop;
    int32_t cable_da;
    int32_t meas_da;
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
    int32_t pair_share_da;
} home_t;
#define CONN_INIT { .lamp = LAMP_DARK, .start_held = true, \
                    .lower_age_ms = LOWER_NEVER_MS, .pause_age_ms = REST_NEVER_MS, \
                    .prev_pause_age_ms = REST_NEVER_MS }
#define STATE_INIT { .c = { CONN_INIT, CONN_INIT }, .bad_ms = BAD_NEVER_MS }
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
static void find_window(conn_now_t *n, bool on, int32_t start_min, int32_t end_min,
                        int32_t clock_min, int32_t prev_clock_min)
{
    const bool window = in_window(clock_min, start_min, end_min);
    n->sched = on && start_min != end_min;
    n->open = on && window;
    n->closed = on && !window;
    n->at_start = n->open && !in_window(prev_clock_min, start_min, end_min);
}
static void read_buttons(const conn_state_t *p, conn_now_t *n)
{
    n->stop = n->stop && !p->lock;
    n->start_press = n->start && !p->start_held;
    n->start_use = n->start && !n->stop && (n->start_press || (p->stop_held && p->hold_live));
    const bool in_use = p->lock || p->pending || p->paused || p->join_left_ms > 0 || p->hold_live ||
                        p->sched_hold;
    n->held_user = n->car != CAR_NONE && in_use ? p->user : CARD_NONE;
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
    bool start_bind[CONN_COUNT];
    bool used = false;
    FOR_EACH_CONN(k) {
        start_bind[k] = !used && live != CARD_NONE && n[k].held_user == CARD_NONE &&
                        n[k].start_use && plugged_not_full(n[k].car);
        used = used || start_bind[k];
    }
    const bool by_start = used;
    bool card_bound = false;
    FOR_EACH_CONN(k) {
        const conn_state_t *pc = &p->c[k];
        conn_state_t *c = &s.c[k];
        const bool sched_free = n[k].held_user == CARD_NONE && !start_bind[k] && n[k].open &&
                                !pc->skip && plugged_not_full(n[k].car) && !n[k].stop;
        const bool owner_bind = sched_free && pc->owner != CARD_NONE &&
                                (!pc->stopped || n[k].at_start);
        const bool card_bind = sched_free && !owner_bind && !pc->stopped && live != CARD_NONE &&
                               !by_start && !card_bound;
        card_bound = card_bound || card_bind;
        used = used || card_bind || (owner_bind && pc->owner == live);
        n[k].card_stop = tap && card == n[k].held_user && pc->lock;
        if (n[k].card_stop) {
            c->user = CARD_NONE;
        } else if (n[k].held_user != CARD_NONE) {
            c->user = n[k].held_user;
        } else if (start_bind[k] || card_bind) {
            c->user = live;
        } else {
            c->user = owner_bind ? pc->owner : CARD_NONE;
        }
        if (n[k].car == CAR_NONE) {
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
    FOR_EACH_CONN(k) {
        n[k].card_ok = s.c[k].user != CARD_NONE || (keep && (!fresh || n[k].start_press));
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
    h.pair_share_da = min_i32(min_i32(in->cable_a_da, in->cable_b_da), h.room_da / 2);
    return h;
}
static bool just_lowered(const conn_state_t *p)
{
    return p->relay && p->lower_age_ms + STEP_MS <= LOWER_LIMIT_MS;
}
static void find_over_cut(const state_t *p, conn_now_t n[CONN_COUNT], int32_t limit_da)
{
    const bool both_on = p->c[CONN_A].relay && p->c[CONN_B].relay;
    const bool over_home = s.last_load_da + n[CONN_A].meas_da + n[CONN_B].meas_da > limit_da;
    FOR_EACH_CONN(k) {
        const conn_state_t *pc = &p->c[k];
        const bool over_draw = pc->relay && n[k].meas_da > pc->offer_da + OVER_MARGIN_DA;
        s.c[k].over_ms = over_draw ? pc->over_ms + STEP_MS : 0;
        n[k].over_cut = s.c[k].over_ms > OVER_LIMIT_MS ||
                        (over_draw && both_on && over_home && !just_lowered(pc));
    }
}
static void decide_want(const conn_state_t *p, conn_state_t *c, conn_now_t *n, bool room_ok)
{
    const bool has_card = c->user != CARD_NONE;
    n->sched_off = p->sched_hold && !n->open && !n->closed && !p->stop_held;
    n->start_req = has_card && !n->stop && !n->over_cut && !n->closed &&
                   (n->start_use || n->sched_off);
    n->pre_wait = p->paused || p->join_left_ms > 0;
    n->rest_cancel = n->card_stop || (p->paused && n->stop) ||
                     (n->pre_wait && p->been_on && n->start_press);
    n->auto_start = has_card && n->open && n->car == CAR_REQUEST && !p->skip && !n->stop &&
                    !p->stop_held && !n->over_cut && !n->rest_cancel;
    n->want = n->car == CAR_REQUEST && !n->stop && !n->over_cut && !n->rest_cancel && !n->closed &&
              (n->start_req || n->auto_start || p->relay || p->pending || n->pre_wait);
    c->room_ms = p->paused && room_ok ? tick(p->room_ms, ROOM_HOLD_MS) : 0;
    const bool resume_ok = c->room_ms >= ROOM_HOLD_MS &&
                           (!p->long_rest || p->pause_age_ms + STEP_MS >= LONG_REST_MS);
    n->ready = n->want && room_ok && (!p->paused || resume_ok);
    n->stay = n->ready && p->relay;
    const bool restart = n->start_req || (n->auto_start && p->refill_left_ms == 0);
    if (restart && !n->pre_wait && p->been_full) {
        c->refill_left_ms = REFILL_MS;
    } else {
        c->refill_left_ms = p->refill_left_ms > STEP_MS ? p->refill_left_ms - STEP_MS : 0;
    }
}
static void decide_join(const state_t *p, conn_now_t n[CONN_COUNT], const home_t *h)
{
    const conn_state_t *pa = &p->c[CONN_A];
    const conn_state_t *pb = &p->c[CONN_B];
    const bool both_ready = n[CONN_A].ready && n[CONN_B].ready;
    const bool join_late = both_ready && h->room_da >= JOIN_LATE_ROOM_DA && pa->paused && pb->paused;
    const bool join_press = both_ready && starts_new(&n[CONN_A]) && starts_new(&n[CONN_B]) &&
                            !pa->relay && !pb->relay && !n[CONN_A].pre_wait && !n[CONN_B].pre_wait;
    FOR_EACH_CONN(k) {
        const conn_state_t *pc = &p->c[k];
        const conn_state_t *po = &p->c[!k];
        const bool other_stays = n[!k].stay;
        const bool other_resumes = n[!k].ready && po->paused && po->been_on;
        const bool new_here = n[k].ready && !pc->relay && pc->join_left_ms == 0;
        const bool refill = s.c[k].refill_left_ms > 0 && (other_stays || other_resumes);
        const bool join_new = new_here &&
                              (refill || (other_stays && (po->offer_da > h->pair_share_da ||
                                                          just_lowered(po))));
        const bool join_keep = n[k].ready && pc->join_left_ms > STEP_MS && other_stays;
        const bool after_a = k == CONN_B && !n[CONN_A].join_hold;
        int32_t left_ms = 0;
        if (join_new) {
            left_ms = s.c[k].refill_left_ms > JOIN_MS ? s.c[k].refill_left_ms : JOIN_MS;
        } else if (after_a && (join_late || join_press)) {
            left_ms = join_late ? JOIN_LATE_MS : JOIN_PRESS_MS;
            s.c[k].refill_left_ms = 0;
        } else if (join_keep) {
            left_ms = pc->join_left_ms - STEP_MS;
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
                 !n->closed);
    c->lock = n->car != CAR_NONE && !n->card_stop && (c->relay || p->lock);
    c->been_on = c->relay || ((c->paused || n->join_hold) && p->been_on);
}
static void decide_offer(const state_t *p, const conn_now_t n[CONN_COUNT], const home_t *h)
{
    bool sharing = true;
    int32_t pair_da = h->pair_share_da;
    FOR_EACH_CONN(k) {
        const int32_t left_ms = s.c[k].join_left_ms;
        sharing = sharing && (s.c[k].relay || (left_ms > 0 && left_ms <= JOIN_MS));
        if (p->c[k].relay) {
            pair_da = min_i32(pair_da, p->c[k].offer_da + RAMP_DA);
        }
    }
    FOR_EACH_CONN(k) {
        const conn_state_t *pc = &p->c[k];
        conn_state_t *c = &s.c[k];
        c->offer_da = 0;
        c->lower_age_ms = LOWER_NEVER_MS;
        if (!c->relay) {
            continue;
        }
        c->offer_da = sharing ? pair_da : min_i32(n[k].cable_da, h->room_da);
        if (pc->relay) {
            c->offer_da = min_i32(c->offer_da, pc->offer_da + RAMP_DA);
            c->lower_age_ms = c->offer_da < pc->offer_da ? 0
                                                         : tick(pc->lower_age_ms, LOWER_NEVER_MS);
        }
    }
}
static void count_rests(const conn_state_t *p, conn_state_t *c, int32_t car)
{
    const bool charge_rest = c->paused && p->relay;
    if (car == CAR_NONE) {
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
    c->pending = not_ready && !n->stop && !n->card_stop && !n->closed && !n->pre_wait &&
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
static bool may_wait(const conn_state_t *p, const conn_state_t *c, const conn_now_t *n)
{
    return !c->relay &&
           (n->car == CAR_REQUEST || (n->car == CAR_NOT_READY && p->lamp != LAMP_DONE));
}
void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    const state_t p = s;
    conn_now_t n[CONN_COUNT] = {
        { .car = in->car_a, .start = in->start_btn_a != 0, .stop = in->stop_btn_a != 0,
          .cable_da = in->cable_a_da, .meas_da = in->meas_a_da },
        { .car = in->car_b, .start = in->start_btn_b != 0, .stop = in->stop_btn_b != 0,
          .cable_da = in->cable_b_da, .meas_da = in->meas_b_da },
    };
    find_window(&n[CONN_A], in->sched_on_a != 0, in->sched_start_a_min, in->sched_end_a_min,
                in->clock_min, p.clock_held);
    find_window(&n[CONN_B], in->sched_on_b != 0, in->sched_start_b_min, in->sched_end_b_min,
                in->clock_min, p.clock_held);
    s.clock_held = in->clock_min;
    FOR_EACH_CONN(k) {
        read_buttons(&p.c[k], &n[k]);
    }
    bind_cards(&p, n, in->card_id);
    const home_t home = update_home(in, &p);
    find_over_cut(&p, n, home.limit_da);
    FOR_EACH_CONN(k) {
        decide_want(&p.c[k], &s.c[k], &n[k], home.room_ok);
    }
    decide_join(&p, n, &home);
    FOR_EACH_CONN(k) {
        decide_relay(&p.c[k], &s.c[k], &n[k]);
    }
    decide_offer(&p, n, &home);
    FOR_EACH_CONN(k) {
        conn_state_t *c = &s.c[k];
        count_rests(&p.c[k], c, n[k].car);
        remember_buttons(&p.c[k], c, &n[k]);
        remember_skip(&p.c[k], c, &n[k]);
        const bool can_wait = may_wait(&p.c[k], c, &n[k]);
        c->sched_hold = can_wait && n[k].sched && !c->skip &&
                        (c->user != CARD_NONE || c->owner != CARD_NONE);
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
}

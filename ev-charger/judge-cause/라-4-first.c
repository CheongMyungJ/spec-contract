#include "controller.h"
#include <stdbool.h>
enum { CAR_NONE = 0, CAR_NOT_READY = 1, CAR_REQUEST = 2, CAR_FULL = 3 };
enum { LAMP_OFF = 0, LAMP_PLUGGED = 1, LAMP_CHARGING = 2, LAMP_DONE = 3, LAMP_WAITING = 4 };
#define OVER_MARGIN_DA 10
#define OVER_LIMIT 50
#define WAIT_LIMIT 600
#define MIN_OFFER_DA 60
#define HOME_LOAD_MAX 1000
#define LIMIT_MIN_DA 100
#define LIMIT_SUBST_DA 200
#define BAD_LIMIT 600
#define RESUME_CYCLES 100
#define LONG_REST 3000
#define HOUR 36000
#define JOIN_CYCLES 10
#define RESUME_GAP 100
#define GAP_ROOM_DA 120
#define START_GAP 300
#define REFILL_WAIT 6000
#define RAMP_DA 1
typedef enum {
    S_IDLE,
    S_WAITING,
    S_QUEUED,
    S_JOINING,
    S_CHARGING,
    S_DONE,
    S_PAUSED
} session_t;
typedef struct {
    int32_t car;
    bool start_btn;
    bool stop;
    int32_t cable_da;
    int32_t meas_da;
    bool sched_on;
    bool sched_empty;
    bool sched_window;
} conn_in_t;
typedef struct {
    session_t session;
    bool start_seen;
    int32_t over_cnt;
    int32_t wait_cnt;
    int32_t join_cnt;
    int32_t hold_cnt;
    int32_t resume_cnt;
    int32_t offered_da;
    int32_t follow_da;
    int32_t rest_age1;
    int32_t rest_age2;
    bool long_rest;
    bool was_full;
    bool sched_spent;
    bool sched_prev;
} conn_t;
typedef struct {
    bool load_ok;
    bool known;
    int32_t room_da;
    bool enough;
} home_t;
typedef struct {
    bool plugged;
    bool sched_open;
    bool sched_block;
    bool sched_live;
    bool off;
    bool start_sig;
    bool overcut;
    bool stay;
    bool power_ok;
    bool resume_ok;
    bool enter;
    int32_t hold_left;
    bool later;
    session_t attached;
} judge_t;
static conn_t conn_a;
static conn_t conn_b;
static int32_t home_last_da;
static int32_t home_bad_cnt;
static int32_t home_share_da;
static int32_t count_up(int32_t cnt, int32_t max)
{
    return (cnt < max) ? cnt + 1 : max;
}
static int32_t min_i32(int32_t a, int32_t b)
{
    return (a < b) ? a : b;
}
static int32_t max_i32(int32_t a, int32_t b)
{
    return (a > b) ? a : b;
}
static void conn_init(conn_t *c)
{
    c->session = S_IDLE;
    c->start_seen = true;
    c->over_cnt = 0;
    c->wait_cnt = 0;
    c->join_cnt = 0;
    c->hold_cnt = 0;
    c->resume_cnt = 0;
    c->offered_da = 0;
    c->follow_da = 0;
    c->rest_age1 = HOUR + 1;
    c->rest_age2 = HOUR + 1;
    c->long_rest = false;
    c->was_full = false;
    c->sched_spent = false;
    c->sched_prev = false;
}
void ctrl_init(void)
{
    conn_init(&conn_a);
    conn_init(&conn_b);
    home_last_da = 0;
    home_bad_cnt = BAD_LIMIT + 1;
    home_share_da = 0;
}
static home_t read_home(int32_t load_da, int32_t limit_in_da)
{
    const int32_t limit_da = (limit_in_da < LIMIT_MIN_DA) ? LIMIT_SUBST_DA : limit_in_da;
    home_t h;
    h.load_ok = load_da >= 0 && load_da <= HOME_LOAD_MAX;
    if (h.load_ok) {
        home_last_da = load_da;
        home_bad_cnt = 0;
    } else {
        home_bad_cnt = count_up(home_bad_cnt, BAD_LIMIT + 1);
    }
    h.known = home_bad_cnt <= BAD_LIMIT;
    h.room_da = limit_da - home_last_da;
    h.enough = h.room_da >= MIN_OFFER_DA;
    return h;
}
static bool start_ask(const conn_in_t *x)
{
    return x->start_btn && !x->stop;
}
static bool in_window(int32_t now, int32_t start, int32_t end)
{
    if (start <= end) {
        return now >= start && now < end;
    }
    return now >= start || now < end;
}
static judge_t judge_start(const conn_t *c, const conn_in_t *x)
{
    judge_t j = { 0 };
    const bool press = start_ask(x) && !c->start_seen;
    j.plugged = x->car == CAR_NOT_READY || x->car == CAR_REQUEST;
    j.sched_open = x->sched_on && x->sched_window;
    j.sched_block = x->sched_on && !x->sched_window;
    j.sched_live = j.sched_open && !c->sched_spent && !x->stop;
    j.off = x->stop || j.sched_block;
    j.start_sig = (press && !j.sched_block)
                  || (j.sched_live && (c->session == S_IDLE || c->session == S_DONE));
    return j;
}
static void count_times(conn_t *c, const conn_in_t *x, const judge_t *j, const home_t *h)
{
    const bool over = x->meas_da > c->offered_da + OVER_MARGIN_DA;
    c->over_cnt = (c->session == S_CHARGING && over)
                      ? count_up(c->over_cnt, OVER_LIMIT + 1) : 0;
    c->wait_cnt = (c->session == S_WAITING && !j->start_sig)
                      ? count_up(c->wait_cnt, WAIT_LIMIT + 1) : 0;
    c->resume_cnt = (c->session == S_PAUSED && h->load_ok && h->enough)
                      ? count_up(c->resume_cnt, RESUME_CYCLES) : 0;
    c->join_cnt = (c->session == S_JOINING)
                      ? count_up(c->join_cnt, JOIN_CYCLES) : 0;
    if (c->session != S_CHARGING) {
        c->follow_da = 0;
    } else if (!over) {
        c->follow_da = c->offered_da;
    } else {
        c->follow_da = max_i32(c->follow_da, c->offered_da);
    }
}
static bool is_burst(const conn_t *c, const conn_in_t *x, const conn_t *other,
                     const conn_in_t *other_x, const judge_t *other_j, const home_t *h)
{
    return c->session == S_CHARGING && other->session == S_CHARGING
           && other_x->car == CAR_REQUEST && !other_j->off
           && x->meas_da > c->follow_da + OVER_MARGIN_DA
           && x->meas_da + other_x->meas_da > h->room_da;
}
static void judge_stay(judge_t *j, const conn_t *c, const conn_in_t *x)
{
    j->overcut = c->over_cnt > OVER_LIMIT;
    j->stay = c->session == S_CHARGING && x->car == CAR_REQUEST && !j->off && !j->overcut;
}
static void judge_enter(judge_t *j, const conn_t *c, const conn_in_t *x, const home_t *h,
                        bool other_stays)
{
    const bool last_usable =
        h->known && (c->session == S_CHARGING || c->session == S_JOINING || other_stays);
    const bool wait_over = c->wait_cnt > WAIT_LIMIT && !j->sched_live;
    const bool requested = j->start_sig || c->session == S_JOINING || c->session == S_QUEUED
                           || (c->session == S_WAITING && !wait_over);
    const bool new_request =
        c->session == S_IDLE || c->session == S_DONE || c->session == S_WAITING;
    const bool refill = c->was_full && other_stays && j->start_sig && j->plugged
                        && new_request && c->hold_cnt <= 1;
    j->power_ok = h->enough && (h->load_ok || last_usable);
    j->resume_ok = c->resume_cnt >= RESUME_CYCLES
                   && (!c->long_rest || c->rest_age1 + 1 >= LONG_REST);
    j->enter = x->car == CAR_REQUEST && !j->off && !j->overcut && c->session != S_CHARGING
               && ((c->session == S_PAUSED) ? (j->resume_ok && !j->start_sig)
                                            : (j->power_ok && requested));
    j->hold_left = refill ? REFILL_WAIT : max_i32(c->hold_cnt - 1, 0);
}
static int32_t judge_turns(judge_t *ja, judge_t *jb, int32_t room_da)
{
    const bool both_rested = conn_a.session == S_PAUSED && conn_b.session == S_PAUSED;
    const bool both_low = both_rested && room_da < GAP_ROOM_DA;
    const bool due_a = ja->hold_left > 0 && (conn_a.was_full || !both_low);
    const bool due_b = jb->hold_left > 0 && (conn_b.was_full || !both_low);
    int32_t gap = 0;
    if (ja->start_sig && jb->start_sig) {
        gap = START_GAP;
    } else if (both_rested && !both_low) {
        gap = RESUME_GAP;
    }
    if (ja->enter && jb->enter) {
        ja->later = due_a && !due_b;
        jb->later = !ja->later && (due_b || gap > 0);
    }
    return gap;
}
static session_t attach(const conn_t *c, const judge_t *j, bool other_stays)
{
    const bool blocked = other_stays && c->join_cnt < JOIN_CYCLES;
    if (j->later || (blocked && j->hold_left > JOIN_CYCLES)) {
        return (c->session == S_PAUSED) ? S_PAUSED : S_QUEUED;
    }
    return blocked ? S_JOINING : S_CHARGING;
}
static session_t next_session(const conn_t *c, const conn_in_t *x, const judge_t *j)
{
    if (x->car == CAR_FULL) {
        return S_DONE;
    }
    if (!j->plugged || j->off) {
        return S_IDLE;
    }
    if (j->enter) {
        return j->attached;
    }
    if (c->session == S_PAUSED) {
        return j->start_sig ? S_IDLE : S_PAUSED;
    }
    if (j->stay) {
        return j->power_ok ? S_CHARGING : S_PAUSED;
    }
    if (j->start_sig) {
        return (x->car == CAR_NOT_READY || j->overcut) ? S_WAITING : S_PAUSED;
    }
    if (c->session == S_WAITING && (c->wait_cnt <= WAIT_LIMIT || j->sched_live)) {
        return (x->car == CAR_NOT_READY) ? S_WAITING : S_PAUSED;
    }
    if (c->session == S_QUEUED || c->session == S_JOINING) {
        return S_PAUSED;
    }
    return S_IDLE;
}
static void settle_turn(conn_t *c, const judge_t *j, int32_t car, session_t other, int32_t gap)
{
    const bool pending = c->session != S_IDLE && c->session != S_DONE
                         && c->session != S_CHARGING;
    const bool other_active = other != S_IDLE && other != S_DONE && other != S_WAITING;
    if (!pending || !other_active) {
        c->hold_cnt = 0;
    } else {
        c->hold_cnt = j->later ? max_i32(j->hold_left, gap) : j->hold_left;
    }
    if (car == CAR_FULL) {
        c->was_full = true;
    } else if (car == CAR_NONE || c->session == S_CHARGING) {
        c->was_full = false;
    }
}
static void track_schedule(conn_t *c, const conn_in_t *x, const judge_t *j, session_t prev)
{
    const bool window_ended = c->sched_prev && !x->sched_window;
    const bool stopped = j->plugged && x->stop;
    const bool finished = x->car == CAR_FULL || j->overcut
                          || (prev == S_PAUSED && j->start_sig)
                          || (prev == S_CHARGING && x->car == CAR_NOT_READY);
    c->sched_spent = x->sched_on && x->car != CAR_NONE
                     && ((c->sched_spent && !window_ended) || stopped
                         || (j->sched_open && finished));
    c->sched_prev = j->sched_open;
}
static void track_rests(conn_t *c, int32_t car, session_t prev, bool home_known)
{
    const bool home_rest = prev == S_CHARGING && c->session == S_PAUSED && home_known;
    c->rest_age1 = count_up(c->rest_age1, HOUR + 1);
    c->rest_age2 = count_up(c->rest_age2, HOUR + 1);
    if (home_rest) {
        c->long_rest = c->rest_age2 <= HOUR;
        c->rest_age2 = c->rest_age1;
        c->rest_age1 = 0;
    } else if (c->session != S_PAUSED) {
        c->long_rest = false;
    }
    if (car == CAR_NONE) {
        c->rest_age1 = HOUR + 1;
        c->rest_age2 = HOUR + 1;
    }
}
static bool uses_share(session_t s)
{
    return s == S_CHARGING || s == S_JOINING;
}
static void update_share(session_t prev_a, session_t prev_b, int32_t room_da)
{
    const session_t a = conn_a.session;
    const session_t b = conn_b.session;
    const bool split = uses_share(a) && uses_share(b);
    const bool was_split = uses_share(prev_a) && uses_share(prev_b);
    const bool keep_any = (prev_a == S_CHARGING && a == S_CHARGING)
                          || (prev_b == S_CHARGING && b == S_CHARGING);
    const int32_t max_da = split ? room_da / 2 : room_da;
    int32_t base_da = home_share_da;
    if (was_split && !split) {
        base_da = min_i32(base_da, max_i32(conn_a.offered_da, conn_b.offered_da));
    }
    if (a != S_CHARGING && b != S_CHARGING) {
        home_share_da = 0;
    } else if (!keep_any) {
        home_share_da = max_da;
    } else {
        home_share_da = min_i32(max_da, base_da + RAMP_DA);
    }
}
static int32_t lamp_for(const conn_t *c, const conn_in_t *x, const judge_t *j)
{
    const bool sched_wait = j->plugged && j->sched_block && !x->sched_empty && !c->sched_spent;
    switch (c->session) {
    case S_CHARGING: return LAMP_CHARGING;
    case S_WAITING:
    case S_QUEUED:
    case S_JOINING:
    case S_PAUSED: return LAMP_WAITING;
    case S_DONE: return LAMP_DONE;
    case S_IDLE:
    default:
        if (x->car == CAR_NONE) {
            return LAMP_OFF;
        }
        return sched_wait ? LAMP_WAITING : LAMP_PLUGGED;
    }
}
void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    const conn_in_t xa = {
        in->car_a, in->start_btn_a != 0, in->stop_btn_a != 0, in->cable_a_da, in->meas_a_da,
        in->sched_on_a != 0, in->sched_start_a_min == in->sched_end_a_min,
        in_window(in->clock_min, in->sched_start_a_min, in->sched_end_a_min)
    };
    const conn_in_t xb = {
        in->car_b, in->start_btn_b != 0, in->stop_btn_b != 0, in->cable_b_da, in->meas_b_da,
        in->sched_on_b != 0, in->sched_start_b_min == in->sched_end_b_min,
        in_window(in->clock_min, in->sched_start_b_min, in->sched_end_b_min)
    };
    const session_t prev_a = conn_a.session;
    const session_t prev_b = conn_b.session;
    judge_t ja = judge_start(&conn_a, &xa);
    judge_t jb = judge_start(&conn_b, &xb);
    const home_t home = read_home(in->home_load_da, in->home_limit_da);
    count_times(&conn_a, &xa, &ja, &home);
    count_times(&conn_b, &xb, &jb, &home);
    const bool burst_a = is_burst(&conn_a, &xa, &conn_b, &xb, &jb, &home);
    const bool burst_b = is_burst(&conn_b, &xb, &conn_a, &xa, &ja, &home);
    if (burst_a) {
        conn_a.over_cnt = OVER_LIMIT + 1;
    }
    if (burst_b) {
        conn_b.over_cnt = OVER_LIMIT + 1;
    }
    judge_stay(&ja, &conn_a, &xa);
    judge_stay(&jb, &conn_b, &xb);
    judge_enter(&ja, &conn_a, &xa, &home, jb.stay);
    judge_enter(&jb, &conn_b, &xb, &home, ja.stay);
    const int32_t gap = judge_turns(&ja, &jb, home.room_da);
    ja.attached = attach(&conn_a, &ja, jb.stay);
    jb.attached = attach(&conn_b, &jb, ja.stay);
    const session_t next_a = next_session(&conn_a, &xa, &ja);
    const session_t next_b = next_session(&conn_b, &xb, &jb);
    conn_a.session = next_a;
    conn_b.session = next_b;
    settle_turn(&conn_a, &ja, xa.car, next_b, gap);
    settle_turn(&conn_b, &jb, xb.car, next_a, gap);
    track_schedule(&conn_a, &xa, &ja, prev_a);
    track_schedule(&conn_b, &xb, &jb, prev_b);
    track_rests(&conn_a, xa.car, prev_a, home.known);
    track_rests(&conn_b, xb.car, prev_b, home.known);
    update_share(prev_a, prev_b, home.room_da);
    const int32_t thin_da = min_i32(xa.cable_da, xb.cable_da);
    const int32_t cable_a_da = uses_share(next_b) ? thin_da : xa.cable_da;
    const int32_t cable_b_da = uses_share(next_a) ? thin_da : xb.cable_da;
    conn_a.offered_da = (next_a == S_CHARGING) ? min_i32(cable_a_da, home_share_da) : 0;
    conn_b.offered_da = (next_b == S_CHARGING) ? min_i32(cable_b_da, home_share_da) : 0;
    out->relay_a = (next_a == S_CHARGING) ? 1 : 0;
    out->offer_a_da = conn_a.offered_da;
    out->lamp_a = lamp_for(&conn_a, &xa, &ja);
    out->relay_b = (next_b == S_CHARGING) ? 1 : 0;
    out->offer_b_da = conn_b.offered_da;
    out->lamp_b = lamp_for(&conn_b, &xb, &jb);
    conn_a.start_seen = start_ask(&xa);
    conn_b.start_seen = start_ask(&xb);
}

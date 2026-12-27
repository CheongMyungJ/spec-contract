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
#define CARD_MAX 50
#define CARD_LIMIT 6000
#define MSG_CYCLES 30
#define RAMP_DA 1
#define FAULT_TEMP_DC 900
#define HOT_ON_DC 800
#define HOT_OFF_DC 750
#define SAFE_CYCLES 600
#define FAULT_LIMIT 3
#define NO_HEAT_LIM_DA 320
#define SUN_TWO_DA 120
#define SUN_CYCLES 600
#define SUN_LOW_LIMIT 6000
#define DAY_CYCLES 864000
#define NO_SUN_CAP_DA 320
enum { FAULT_NONE = 0, FAULT_LEAK = 1, FAULT_OVERHEAT = 2 };
enum { MSG_NONE = 0, MSG_ACCEPTED = 1, MSG_REJECTED = 2 };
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
    bool stop_btn;
    int32_t cable_da;
    int32_t meas_da;
    bool sched_on;
    bool sched_empty;
    bool sched_window;
    bool leak;
    int32_t temp_dc;
    bool solar_on;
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
    bool sched_ready;
    int32_t user;
    int32_t auth_cnt;
    bool booked;
    bool locked;
    bool self_stop;
    int32_t tap_age;
    int32_t fault;
    bool need_reset;
    int32_t fault_cnt;
    int32_t safe_cnt;
    bool fault_rest;
    bool sched_miss;
    bool hot;
    int32_t heat_lim_da;
    int32_t sun_low_cnt;
    bool ran;
    int32_t day_cnt;
} conn_t;
typedef struct {
    int32_t seen;
    int32_t pend;
    int32_t pend_cnt;
    int32_t msg;
    int32_t msg_cnt;
} reader_t;
typedef struct {
    bool load_ok;
    bool known;
    int32_t room_da;
    bool enough;
} home_t;
typedef struct {
    int32_t spare_da;
    bool one;
    bool two;
    bool one_long;
    bool two_long;
} sun_t;
typedef struct {
    bool faulted;
    bool miss_new;
    bool plugged;
    bool release;
    bool stop;
    bool own_stop;
    bool ask;
    bool press;
    bool auth_held;
    int32_t auth_age;
    bool auth_live;
    bool auth_keep;
    bool need_card;
    bool recard_ok;
    bool sched_open;
    bool sched_block;
    bool sched_live;
    bool sched_due;
    bool solar;
    int32_t day_age;
    bool sun_expire;
    bool off;
    bool start_sig;
    bool overcut;
    bool wants_on;
    bool sun_user;
    bool sun_ready;
    bool sun_over;
    bool solar_ok;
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
static reader_t reader;
static bool reset_seen;
static int32_t home_last_da;
static int32_t home_bad_cnt;
static int32_t home_share_da;
static int32_t solar_cap_da;
static int32_t sun_cnt;
static int32_t sun_two_cnt;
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
    c->sched_ready = false;
    c->user = 0;
    c->auth_cnt = 0;
    c->booked = false;
    c->locked = false;
    c->self_stop = false;
    c->tap_age = CARD_LIMIT + 1;
    c->fault = FAULT_NONE;
    c->need_reset = false;
    c->fault_cnt = 0;
    c->safe_cnt = SAFE_CYCLES + 1;
    c->fault_rest = false;
    c->sched_miss = false;
    c->hot = true;
    c->heat_lim_da = NO_HEAT_LIM_DA;
    c->sun_low_cnt = 0;
    c->ran = false;
    c->day_cnt = 0;
}
void ctrl_init(void)
{
    conn_init(&conn_a);
    conn_init(&conn_b);
    reset_seen = true;
    reader.seen = 0;
    reader.pend = 0;
    reader.pend_cnt = 0;
    reader.msg = MSG_NONE;
    reader.msg_cnt = MSG_CYCLES;
    home_last_da = 0;
    home_bad_cnt = BAD_LIMIT + 1;
    home_share_da = 0;
    solar_cap_da = NO_SUN_CAP_DA;
    sun_cnt = 0;
    sun_two_cnt = 0;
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
static sun_t read_sun(int32_t spare_da)
{
    sun_t s;
    s.spare_da = spare_da;
    s.one = spare_da >= MIN_OFFER_DA;
    s.two = spare_da >= SUN_TWO_DA;
    sun_cnt = s.one ? count_up(sun_cnt, SUN_CYCLES) : 0;
    sun_two_cnt = s.two ? count_up(sun_two_cnt, SUN_CYCLES) : 0;
    s.one_long = sun_cnt >= SUN_CYCLES;
    s.two_long = sun_two_cnt >= SUN_CYCLES;
    return s;
}
static bool in_window(int32_t now, int32_t start, int32_t end)
{
    if (start <= end) {
        return now >= start && now < end;
    }
    return now >= start || now < end;
}
static bool in_solar_mode(const conn_in_t *x)
{
    return x->solar_on && !(x->sched_on && x->sched_window);
}
static bool is_active(session_t s)
{
    return s != S_IDLE && s != S_DONE;
}
static bool track_fault(conn_t *c, const conn_in_t *x, bool reset)
{
    const bool overheat = x->temp_dc > FAULT_TEMP_DC;
    const bool cause = x->leak || overheat;
    const bool had_fault = c->fault != FAULT_NONE;
    c->safe_cnt = cause ? 0 : count_up(c->safe_cnt, SAFE_CYCLES + 1);
    const bool ended = had_fault && !cause
                       && (c->need_reset ? reset : c->safe_cnt > SAFE_CYCLES);
    const bool faulted = cause || (had_fault && !ended);
    if (c->need_reset) {
        c->fault_cnt = ended ? 0 : c->fault_cnt;
    } else if (x->car == CAR_NONE) {
        c->fault_cnt = 0;
    } else if (cause && !had_fault) {
        c->fault_cnt = count_up(c->fault_cnt, FAULT_LIMIT);
    }
    c->need_reset = faulted && c->fault_cnt >= FAULT_LIMIT;
    if (!faulted) {
        c->fault = FAULT_NONE;
    } else if (cause) {
        c->fault = x->leak ? FAULT_LEAK : FAULT_OVERHEAT;
    }
    return faulted;
}
static judge_t judge_inputs(conn_t *c, const conn_in_t *x, const conn_t *other,
                            const conn_in_t *other_x, const sun_t *sun, bool reset,
                            int32_t card, bool tap)
{
    judge_t j = { 0 };
    const bool owner = card != 0 && card == c->user;
    const bool had_fault = c->fault != FAULT_NONE;
    const bool other_on_sun = in_solar_mode(other_x) && other->session == S_CHARGING
                              && other_x->car == CAR_REQUEST;
    j.faulted = track_fault(c, x, reset);
    j.sched_open = x->sched_on && x->sched_window;
    j.sched_block = x->sched_on && !x->sched_window;
    j.miss_new = c->need_reset && j.sched_open && !c->sched_prev;
    c->sched_miss = j.sched_open
                    && (j.miss_new || (c->sched_miss && (c->need_reset || x->car != CAR_NONE)));
    j.plugged = x->car == CAR_NOT_READY || x->car == CAR_REQUEST;
    j.release = tap && owner
                && (c->locked || ((had_fault || c->fault_rest) && is_active(c->session)));
    j.stop = x->stop_btn && (c->session != S_CHARGING || owner);
    j.own_stop = j.release || (x->stop_btn && (c->locked || c->fault_rest) && owner);
    j.ask = x->start_btn && !j.stop;
    j.press = j.ask && !c->start_seen && !j.faulted;
    j.sched_live = j.sched_open && !c->sched_spent && !c->sched_miss && !j.stop && !j.release;
    j.sched_due = j.sched_live && !c->sched_prev;
    j.auth_held = c->booked || c->locked || is_active(c->session);
    j.solar = in_solar_mode(x);
    j.day_age = (tap && owner && !j.auth_held) ? 0 : count_up(c->day_cnt, DAY_CYCLES + 1);
    j.sun_expire = c->session == S_PAUSED && j.solar && !c->ran && j.day_age > DAY_CYCLES
                   && (!sun->one_long || (other_on_sun && !sun->two_long));
    j.off = j.stop || j.release || j.miss_new || j.sched_block
            || j.sun_expire;
    j.auth_age = (j.auth_held || (tap && owner)) ? 0 : count_up(c->auth_cnt, CARD_LIMIT + 1);
    j.auth_live = c->user != 0 && x->car != CAR_NONE && (!j.release || c->booked)
                  && j.auth_age <= CARD_LIMIT && !j.sun_expire;
    return j;
}
static bool needs_card(const judge_t *j, const conn_in_t *x, const judge_t *other_j, int32_t other_car)
{
    const bool only_one = other_car == CAR_NONE || other_j->auth_live;
    return (j->plugged || (x->car == CAR_FULL && (x->sched_on || only_one))) && !j->auth_live;
}
static void judge_recard(conn_t *c, judge_t *j, int32_t card, bool tap)
{
    if (j->own_stop) {
        c->tap_age = CARD_LIMIT + 1;
    } else if (tap && card == c->user) {
        c->tap_age = 0;
    } else {
        c->tap_age = count_up(c->tap_age, CARD_LIMIT + 1);
    }
    j->recard_ok = !c->self_stop || c->tap_age <= CARD_LIMIT || is_active(c->session);
}
static void set_user(conn_t *c, const judge_t *j, bool bind, int32_t card, int32_t age)
{
    if (j->auth_keep) {
        c->auth_cnt = j->auth_age;
        c->day_cnt = j->day_age;
    } else {
        c->user = bind ? card : 0;
        c->auth_cnt = bind ? age : 0;
        c->day_cnt = bind ? age : 0;
    }
}
static void update_msg(int32_t card, bool tap, bool accepted)
{
    reader.msg_cnt = tap ? 0 : count_up(reader.msg_cnt, MSG_CYCLES);
    if (tap) {
        reader.msg = accepted ? MSG_ACCEPTED : MSG_REJECTED;
    } else if (card == 0 && reader.msg_cnt >= MSG_CYCLES) {
        reader.msg = MSG_NONE;
    }
}
static void assign_card(judge_t *ja, judge_t *jb, int32_t card, bool tap)
{
    const bool owner = card == conn_a.user || card == conn_b.user;
    const bool is_new = tap && card >= 1 && card <= CARD_MAX && !owner
                        && (conn_a.user == 0 || conn_b.user == 0
                            || ja->auth_held != jb->auth_held);
    const int32_t age = is_new ? 0 : count_up(reader.pend_cnt, CARD_LIMIT + 1);
    const int32_t pend = is_new ? card : (age <= CARD_LIMIT) ? reader.pend : 0;
    const bool swap_a = is_new && ja->auth_live && !ja->auth_held && !jb->need_card;
    const bool swap_b = is_new && jb->auth_live && !jb->auth_held && !ja->need_card;
    const bool first_a = ja->press || (ja->sched_due && !jb->press);
    const bool first_b = !first_a && (jb->press || jb->sched_due);
    const bool bind_a = pend != 0 && (swap_a || (ja->need_card && (!jb->need_card || first_a)));
    const bool bind_b = pend != 0 && (swap_b || (jb->need_card && (!ja->need_card || first_b)));
    update_msg(card, tap, is_new || owner);
    ja->auth_keep = ja->auth_live && !swap_a;
    jb->auth_keep = jb->auth_live && !swap_b;
    set_user(&conn_a, ja, bind_a, pend, age);
    set_user(&conn_b, jb, bind_b, pend, age);
    reader.pend = (bind_a || bind_b) ? 0 : pend;
    reader.pend_cnt = (reader.pend == 0) ? 0 : age;
    reader.seen = card;
}
static void judge_start(judge_t *j, const conn_t *c, const conn_in_t *x)
{
    const bool released = c->sched_ready && !x->sched_on && !j->stop;
    j->start_sig = c->user != 0 && !j->release
                   && ((j->press && !j->sched_block && j->recard_ok)
                       || (j->sched_live && !is_active(c->session)) || released);
}
static void count_times(conn_t *c, const conn_in_t *x, const judge_t *j)
{
    const bool over = x->meas_da > c->offered_da + OVER_MARGIN_DA;
    c->over_cnt = (c->session == S_CHARGING && over)
                      ? count_up(c->over_cnt, OVER_LIMIT + 1) : 0;
    c->wait_cnt = (c->session == S_WAITING && !j->start_sig)
                      ? count_up(c->wait_cnt, WAIT_LIMIT + 1) : 0;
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
           && other_x->car == CAR_REQUEST && !other_j->off && !other_j->faulted
           && x->meas_da > c->follow_da + OVER_MARGIN_DA
           && x->meas_da + other_x->meas_da > h->room_da;
}
static void judge_wants(judge_t *j, const conn_t *c, const conn_in_t *x)
{
    j->overcut = c->over_cnt > OVER_LIMIT;
    j->wants_on = c->session == S_CHARGING && x->car == CAR_REQUEST && !j->off && !j->overcut
                  && !j->faulted;
    j->sun_user = j->wants_on && j->solar;
}
static void judge_sun(judge_t *j, conn_t *c, const sun_t *sun, bool other_sun_user)
{
    const bool low = !sun->one || (other_sun_user && !sun->two);
    const bool low_on = c->session == S_CHARGING && j->solar && low;
    if (c->session != S_PAUSED && c->session != S_QUEUED && c->session != S_JOINING
        && c->session != S_CHARGING) {
        c->sun_low_cnt = 0;
    } else if (low_on) {
        c->sun_low_cnt = count_up(c->sun_low_cnt, SUN_LOW_LIMIT + 1);
    }
    j->sun_over = low_on && c->sun_low_cnt > SUN_LOW_LIMIT;
    j->sun_ready = !j->solar || (sun->one_long && (!other_sun_user || sun->two_long));
}
static void judge_stay(judge_t *j, conn_t *c, const home_t *h, bool keep_last)
{
    const bool home_ok = h->load_ok && h->enough;
    j->solar_ok = (c->session == S_CHARGING) ? (!j->sun_over || keep_last) : j->sun_ready;
    j->stay = j->wants_on && j->solar_ok;
    if (!home_ok) {
        c->resume_cnt = 0;
    } else if (c->session == S_PAUSED) {
        c->resume_cnt = count_up(c->resume_cnt, RESUME_CYCLES);
    } else {
        c->resume_cnt = j->solar_ok ? 0 : RESUME_CYCLES;
    }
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
    j->power_ok = !j->faulted && j->solar_ok && h->enough && (h->load_ok || last_usable);
    j->resume_ok = !j->faulted && c->resume_cnt >= RESUME_CYCLES && j->sun_ready
                   && (!c->long_rest || c->rest_age1 + 1 >= LONG_REST);
    j->enter = x->car == CAR_REQUEST && !j->off && !j->overcut && c->session != S_CHARGING
               && ((c->session == S_PAUSED) ? (j->resume_ok && !j->start_sig)
                                            : (j->power_ok && requested));
    j->hold_left = refill ? REFILL_WAIT : max_i32(c->hold_cnt - 1, 0);
}
static int32_t judge_turns(judge_t *ja, judge_t *jb, int32_t room_da, const sun_t *sun)
{
    const bool both_rested = conn_a.session == S_PAUSED && conn_b.session == S_PAUSED;
    const bool sun_one = ja->solar && jb->solar && !sun->two;
    const bool both_low = both_rested && room_da < GAP_ROOM_DA && !sun_one;
    const bool due_a = ja->hold_left > 0 && (conn_a.was_full || !both_low);
    const bool due_b = jb->hold_left > 0 && (conn_b.was_full || !both_low);
    int32_t gap = 0;
    if (ja->start_sig && jb->start_sig) {
        gap = START_GAP;
    } else if (sun_one || (both_rested && !both_low)) {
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
    if (c->session == S_CHARGING && x->car == CAR_REQUEST && !j->overcut) {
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
    const bool booked_again = j->sched_block && j->press;
    const bool finished = j->release || x->car == CAR_FULL || j->overcut
                          || (prev == S_PAUSED && j->start_sig)
                          || (prev == S_CHARGING && x->car == CAR_NOT_READY);
    c->sched_spent = x->sched_on && c->user != 0
                     && ((c->sched_spent && !window_ended && !booked_again)
                         || (j->plugged && j->stop) || (j->sched_open && finished));
    c->sched_prev = j->sched_open;
    c->sched_ready = c->session == S_IDLE && j->plugged && j->sched_block && !x->sched_empty
                     && !c->sched_spent && c->user != 0;
}
static void track_auth(conn_t *c, const conn_in_t *x, const judge_t *j)
{
    const bool charging = c->session == S_CHARGING;
    const bool fault_unlock = j->faulted && c->locked;
    const bool forget_stop = j->miss_new && !c->fault_rest;
    c->locked = x->car != CAR_NONE && !j->release && !j->faulted
                && (c->locked || charging);
    c->booked = (j->auth_keep && (c->booked || (x->sched_on && j->auth_held)))
                || (x->sched_on && c->user != 0 && (j->press || is_active(c->session)));
    c->self_stop = j->auth_keep && !charging && (j->own_stop || (c->self_stop && !forget_stop));
    c->fault_rest = j->auth_keep && !charging && (c->fault_rest || fault_unlock);
    c->ran = charging || (j->auth_keep && c->ran);
}
static void track_rests(conn_t *c, int32_t car, bool faulted, session_t prev, const home_t *h)
{
    const bool home_rest = prev == S_CHARGING && c->session == S_PAUSED && h->known
                           && !h->enough && !faulted;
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
static bool keeps_any(session_t prev_a, session_t prev_b)
{
    return (prev_a == S_CHARGING && conn_a.session == S_CHARGING)
           || (prev_b == S_CHARGING && conn_b.session == S_CHARGING);
}
static void update_share(session_t prev_a, session_t prev_b, int32_t room_da)
{
    const session_t a = conn_a.session;
    const session_t b = conn_b.session;
    const bool split = uses_share(a) && uses_share(b);
    const bool was_split = uses_share(prev_a) && uses_share(prev_b);
    const int32_t max_da = split ? room_da / 2 : room_da;
    int32_t base_da = home_share_da;
    if (was_split && !split) {
        base_da = min_i32(base_da, max_i32(conn_a.offered_da, conn_b.offered_da));
    }
    if (a != S_CHARGING && b != S_CHARGING) {
        home_share_da = 0;
    } else if (!keeps_any(prev_a, prev_b)) {
        home_share_da = max_da;
    } else {
        home_share_da = min_i32(max_da, base_da + RAMP_DA);
    }
}
static void update_solar_cap(session_t prev_a, session_t prev_b, bool solar_a, bool solar_b,
                             int32_t spare_da)
{
    const bool draw_a = solar_a && uses_share(conn_a.session);
    const bool draw_b = solar_b && uses_share(conn_b.session);
    int32_t max_da = NO_SUN_CAP_DA;
    if (draw_a || draw_b) {
        max_da = max_i32((draw_a && draw_b) ? spare_da / 2 : spare_da, MIN_OFFER_DA);
        max_da = min_i32(max_da, NO_SUN_CAP_DA);
    }
    if (conn_a.session != S_CHARGING && conn_b.session != S_CHARGING) {
        solar_cap_da = NO_SUN_CAP_DA;
    } else if (!keeps_any(prev_a, prev_b)) {
        solar_cap_da = max_da;
    } else {
        solar_cap_da = min_i32(max_da, solar_cap_da + RAMP_DA);
    }
}
static void update_heat(conn_t *c, const conn_in_t *x, session_t prev, int32_t cool_da)
{
    const bool was_hot = c->hot;
    const bool charging = c->session == S_CHARGING;
    c->hot = x->temp_dc > HOT_ON_DC || (was_hot && x->temp_dc >= HOT_OFF_DC);
    if (x->car == CAR_NONE) {
        c->heat_lim_da = NO_HEAT_LIM_DA;
    } else if (c->hot) {
        if (was_hot && c->heat_lim_da < NO_HEAT_LIM_DA) {
            return;
        }
        if (prev == S_CHARGING || charging) {
            const int32_t given_da = (prev == S_CHARGING) ? c->offered_da : cool_da;
            c->heat_lim_da = max_i32(MIN_OFFER_DA, given_da / 2);
        } else {
            c->heat_lim_da = NO_HEAT_LIM_DA;
        }
    } else if (prev == S_CHARGING && charging) {
        c->heat_lim_da = min_i32(c->heat_lim_da + RAMP_DA, NO_HEAT_LIM_DA);
    } else {
        c->heat_lim_da = NO_HEAT_LIM_DA;
    }
}
static int32_t lamp_for(const conn_t *c, int32_t car)
{
    switch (c->session) {
    case S_CHARGING: return LAMP_CHARGING;
    case S_WAITING:
    case S_QUEUED:
    case S_JOINING:
    case S_PAUSED: return LAMP_WAITING;
    case S_DONE: return LAMP_DONE;
    case S_IDLE:
    default:
        if (car == CAR_NONE) {
            return LAMP_OFF;
        }
        return (c->locked || (c->sched_ready && c->booked)) ? LAMP_WAITING : LAMP_PLUGGED;
    }
}
void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    const conn_in_t xa = {
        in->car_a, in->start_btn_a != 0, in->stop_btn_a != 0, in->cable_a_da, in->meas_a_da,
        in->sched_on_a != 0, in->sched_start_a_min == in->sched_end_a_min,
        in_window(in->clock_min, in->sched_start_a_min, in->sched_end_a_min),
        in->leak_a != 0, in->temp_a_dc, in->solar_on_a != 0
    };
    const conn_in_t xb = {
        in->car_b, in->start_btn_b != 0, in->stop_btn_b != 0, in->cable_b_da, in->meas_b_da,
        in->sched_on_b != 0, in->sched_start_b_min == in->sched_end_b_min,
        in_window(in->clock_min, in->sched_start_b_min, in->sched_end_b_min),
        in->leak_b != 0, in->temp_b_dc, in->solar_on_b != 0
    };
    const session_t prev_a = conn_a.session;
    const session_t prev_b = conn_b.session;
    const int32_t card = in->card_id;
    const bool tap = card != 0 && card != reader.seen;
    const bool reset = in->reset_btn != 0 && !reset_seen;
    const home_t home = read_home(in->home_load_da, in->home_limit_da);
    const sun_t sun = read_sun(in->solar_spare_da);
    judge_t ja = judge_inputs(&conn_a, &xa, &conn_b, &xb, &sun, reset, card, tap);
    judge_t jb = judge_inputs(&conn_b, &xb, &conn_a, &xa, &sun, reset, card, tap);
    ja.need_card = needs_card(&ja, &xa, &jb, xb.car);
    jb.need_card = needs_card(&jb, &xb, &ja, xa.car);
    judge_recard(&conn_a, &ja, card, tap);
    judge_recard(&conn_b, &jb, card, tap);
    assign_card(&ja, &jb, card, tap);
    judge_start(&ja, &conn_a, &xa);
    judge_start(&jb, &conn_b, &xb);
    count_times(&conn_a, &xa, &ja);
    count_times(&conn_b, &xb, &jb);
    const bool burst_a = is_burst(&conn_a, &xa, &conn_b, &xb, &jb, &home);
    const bool burst_b = is_burst(&conn_b, &xb, &conn_a, &xa, &ja, &home);
    if (burst_a) {
        conn_a.over_cnt = OVER_LIMIT + 1;
    }
    if (burst_b) {
        conn_b.over_cnt = OVER_LIMIT + 1;
    }
    judge_wants(&ja, &conn_a, &xa);
    judge_wants(&jb, &conn_b, &xb);
    judge_sun(&ja, &conn_a, &sun, jb.sun_user);
    judge_sun(&jb, &conn_b, &sun, ja.sun_user);
    judge_stay(&ja, &conn_a, &home, jb.sun_over && sun.one);
    judge_stay(&jb, &conn_b, &home, false);
    judge_enter(&ja, &conn_a, &xa, &home, jb.stay);
    judge_enter(&jb, &conn_b, &xb, &home, ja.stay);
    const int32_t gap = judge_turns(&ja, &jb, home.room_da, &sun);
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
    track_auth(&conn_a, &xa, &ja);
    track_auth(&conn_b, &xb, &jb);
    track_rests(&conn_a, xa.car, ja.faulted, prev_a, &home);
    track_rests(&conn_b, xb.car, jb.faulted, prev_b, &home);
    update_share(prev_a, prev_b, home.room_da);
    update_solar_cap(prev_a, prev_b, ja.solar, jb.solar, sun.spare_da);
    const int32_t even_da = min_i32(home_share_da, solar_cap_da);
    const int32_t thin_da = min_i32(xa.cable_da, xb.cable_da);
    const int32_t cable_a_da = uses_share(next_b) ? thin_da : xa.cable_da;
    const int32_t cable_b_da = uses_share(next_a) ? thin_da : xb.cable_da;
    const int32_t cool_a_da = min_i32(cable_a_da, even_da);
    const int32_t cool_b_da = min_i32(cable_b_da, even_da);
    update_heat(&conn_a, &xa, prev_a, cool_a_da);
    update_heat(&conn_b, &xb, prev_b, cool_b_da);
    conn_a.offered_da = (next_a == S_CHARGING) ? min_i32(cool_a_da, conn_a.heat_lim_da) : 0;
    conn_b.offered_da = (next_b == S_CHARGING) ? min_i32(cool_b_da, conn_b.heat_lim_da) : 0;
    out->relay_a = (next_a == S_CHARGING) ? 1 : 0;
    out->offer_a_da = conn_a.offered_da;
    out->lamp_a = lamp_for(&conn_a, xa.car);
    out->lock_a = conn_a.locked ? 1 : 0;
    out->user_a = conn_a.user;
    out->relay_b = (next_b == S_CHARGING) ? 1 : 0;
    out->offer_b_da = conn_b.offered_da;
    out->lamp_b = lamp_for(&conn_b, xb.car);
    out->lock_b = conn_b.locked ? 1 : 0;
    out->user_b = conn_b.user;
    out->card_msg = reader.msg;
    out->fault_a = conn_a.fault;
    out->need_reset_a = conn_a.need_reset ? 1 : 0;
    out->fault_b = conn_b.fault;
    out->need_reset_b = conn_b.need_reset ? 1 : 0;
    conn_a.start_seen = ja.ask;
    conn_b.start_seen = jb.ask;
    reset_seen = in->reset_btn != 0;
}

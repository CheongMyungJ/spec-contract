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
#define DAY_MIN 1440
#define PRIO_TWO_DA 180
#define BACK_WAIT 3000
#define BACK_GAP 600
#define OUTAGE_DAYS 11520
#define TEST_DA 60
#define TEST_CYCLES 1200
#define TEST_TWO_DA 120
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
    bool prio_btn;
    int32_t end_min;
    bool cut_window;
    int32_t cut_left_min;
    int32_t outage_min;
    int32_t saved_lamp;
    int32_t saved_user;
    bool saved_prio;
    int32_t saved_fault;
    bool saved_need_reset;
    bool test_btn;
} conn_in_t;
typedef struct {
    bool cut_open;
    bool same_open;
    bool card;
    bool skip;
    bool session;
    bool lock;
    bool reset;
} back_t;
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
    int32_t day_min;
    int32_t yield_cnt;
    bool prio;
    bool prio_seen;
    bool prio_lead;
    bool cut_rest;
    int32_t ext_left;
    bool cut_wait;
    bool test_seen;
    bool test_on;
    int32_t test_wait;
    int32_t test_left;
} conn_t;
typedef struct {
    int32_t seen;
    int32_t pend;
    int32_t pend_cnt;
    int32_t pend_min;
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
    back_t back;
    bool faulted;
    bool miss_new;
    bool plugged;
    bool release;
    bool stop;
    bool own_stop;
    bool ask;
    bool press;
    bool cut_hold;
    bool cut_again;
    bool test_try;
    bool test_busy;
    bool test_shut;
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
    bool prio_new;
    bool prio_now;
    int32_t own_cap_da;
    bool prio_room;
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
static int32_t clock_seen;
static int32_t home_last_da;
static int32_t home_bad_cnt;
static int32_t home_share_da;
static int32_t low_share_da;
static int32_t solar_cap_da;
static int32_t sun_cnt;
static int32_t on_cnt;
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
    c->day_min = 0;
    c->yield_cnt = 0;
    c->prio = false;
    c->prio_seen = true;
    c->prio_lead = false;
    c->cut_rest = false;
    c->ext_left = 0;
    c->cut_wait = false;
    c->test_seen = true;
    c->test_on = false;
    c->test_wait = 0;
    c->test_left = 0;
}
void ctrl_init(void)
{
    conn_init(&conn_a);
    conn_init(&conn_b);
    reset_seen = true;
    reader.seen = 0;
    reader.pend = 0;
    reader.pend_cnt = 0;
    reader.pend_min = 0;
    clock_seen = 0;
    reader.msg = MSG_NONE;
    reader.msg_cnt = MSG_CYCLES;
    home_last_da = 0;
    home_bad_cnt = BAD_LIMIT + 1;
    home_share_da = 0;
    low_share_da = 0;
    solar_cap_da = NO_SUN_CAP_DA;
    sun_cnt = 0;
    sun_two_cnt = 0;
    on_cnt = 0;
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
static int32_t minutes_until(int32_t now, int32_t end)
{
    return end - now + ((end <= now) ? DAY_MIN : 0);
}
static int32_t minutes_passed(int32_t now)
{
    return (now >= clock_seen) ? now - clock_seen : now + DAY_MIN - clock_seen;
}
static bool is_active(session_t s)
{
    return s != S_IDLE && s != S_DONE;
}
static back_t judge_back(const conn_in_t *x, bool power_back)
{
    const bool was_active = x->saved_lamp == LAMP_CHARGING || x->saved_lamp == LAMP_WAITING;
    const bool was_done = x->saved_lamp == LAMP_DONE;
    back_t b;
    b.cut_open = power_back && x->sched_on && x->cut_window;
    b.same_open = b.cut_open && x->outage_min < x->cut_left_min;
    b.card = power_back && x->car != CAR_NONE && x->saved_user != 0;
    b.skip = b.card && x->sched_on && x->outage_min < x->cut_left_min
             && (x->saved_lamp == LAMP_PLUGGED || (b.cut_open && was_done));
    b.session = b.card && (was_active || (x->sched_on && x->sched_window && !b.skip));
    b.lock = b.card && (x->saved_lamp == LAMP_CHARGING
                        || (was_done && x->saved_fault == FAULT_NONE));
    b.reset = power_back && x->saved_need_reset;
    return b;
}
static void track_extension(conn_t *c, const conn_in_t *x, const back_t *b, int32_t passed_min)
{
    if (b->card && b->cut_open && !b->reset
        && (x->saved_lamp == LAMP_CHARGING || x->saved_lamp == LAMP_WAITING)) {
        c->ext_left = x->cut_left_min;
    } else if (x->sched_on && (is_active(c->session) || c->cut_wait)) {
        c->ext_left = max_i32(c->ext_left - passed_min, 0);
    } else {
        c->ext_left = 0;
    }
}
static bool track_fault(conn_t *c, const conn_in_t *x, bool reset, bool back)
{
    const bool overheat = x->temp_dc > FAULT_TEMP_DC;
    const bool cause = x->leak || overheat;
    const bool had_fault = c->fault != FAULT_NONE;
    c->safe_cnt = cause ? 0 : count_up(c->safe_cnt, SAFE_CYCLES + 1);
    const bool ended = had_fault && !cause
                       && (c->need_reset ? reset : c->safe_cnt > SAFE_CYCLES);
    const bool faulted = cause || back || (had_fault && !ended);
    if (back) {
        c->fault = x->saved_fault;
        c->fault_cnt = FAULT_LIMIT;
    } else if (c->need_reset) {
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
static judge_t judge_buttons(conn_t *c, const conn_in_t *x, const back_t *back, bool reset,
                             int32_t card, bool tap)
{
    judge_t j = { .back = *back };
    const bool owner = card != 0 && card == c->user;
    const bool had_fault = c->fault != FAULT_NONE;
    j.faulted = track_fault(c, x, reset, back->reset);
    j.plugged = x->car == CAR_NOT_READY || x->car == CAR_REQUEST;
    j.release = tap && owner
                && (c->locked || ((had_fault || c->fault_rest) && is_active(c->session)));
    j.stop = x->stop_btn && (c->session != S_CHARGING || owner);
    j.own_stop = j.release || (x->stop_btn && (c->locked || c->fault_rest) && owner);
    j.ask = x->start_btn && !j.stop;
    j.press = j.ask && !c->start_seen && !j.faulted;
    j.cut_hold = c->cut_rest || (c->cut_wait && on_cnt <= BACK_WAIT);
    return j;
}
static bool can_test(const judge_t *j, const conn_t *c, const conn_in_t *x, const home_t *h,
                     bool service)
{
    const bool pressed = x->test_btn && !c->test_seen;
    return service && (pressed || c->test_wait > 0 || c->test_left > 1)
           && c->session != S_CHARGING && !x->stop_btn && !j->faulted && h->known && h->enough;
}
static void judge_tests(judge_t *ja, judge_t *jb, const conn_in_t *xa, const conn_in_t *xb,
                        const home_t *h, bool service)
{
    const bool one_only = h->room_da < TEST_TWO_DA;
    ja->test_try = can_test(ja, &conn_a, xa, h, service);
    jb->test_try = can_test(jb, &conn_b, xb, h, service);
    const bool clash = one_only && ja->test_try && jb->test_try;
    const bool b_first = conn_b.test_left > 1
                         && (conn_a.test_left <= 1 || conn_b.test_left < conn_a.test_left);
    ja->test_busy = ja->test_try && !(clash && b_first);
    jb->test_busy = jb->test_try && !(clash && !b_first);
    ja->test_shut = conn_a.test_on || ja->test_busy || (jb->test_busy && one_only);
    jb->test_shut = conn_b.test_on || jb->test_busy || (ja->test_busy && one_only);
}
static void run_test(conn_t *c, const conn_in_t *x, const judge_t *j, bool other_stays)
{
    const bool running = c->test_left > 1;
    c->test_on = j->test_busy && (running || !other_stays || c->test_wait >= JOIN_CYCLES);
    c->test_wait = (j->test_busy && !c->test_on) ? count_up(c->test_wait, JOIN_CYCLES) : 0;
    if (!c->test_on) {
        c->test_left = 0;
    } else {
        c->test_left = running ? c->test_left - 1 : TEST_CYCLES;
    }
    c->test_seen = x->test_btn;
}
static bool is_prio_press(const judge_t *j, const conn_t *c, const conn_in_t *x)
{
    return x->prio_btn && !c->prio_seen && !j->faulted && !j->stop && j->recard_ok
           && (is_active(c->session) || (c->sched_ready && c->booked));
}
static void judge_prio(judge_t *ja, judge_t *jb, const conn_in_t *xa, const conn_in_t *xb)
{
    ja->prio_new = is_prio_press(ja, &conn_a, xa);
    jb->prio_new = is_prio_press(jb, &conn_b, xb);
    ja->prio_now = !conn_a.need_reset
                   && (ja->prio_new || (conn_a.prio && !jb->prio_new)
                       || (ja->back.session && xa->saved_prio));
    jb->prio_now = !conn_b.need_reset && !ja->prio_now
                   && (jb->prio_new || (conn_b.prio && !ja->prio_new)
                       || (jb->back.session && xb->saved_prio));
}
static void judge_modes(judge_t *j, conn_t *c, const conn_in_t *x)
{
    const bool extended = c->ext_left > 0;
    j->sched_open = x->sched_on && x->sched_window;
    j->sched_block = x->sched_on && !x->sched_window && !j->prio_now && !extended;
    j->miss_new = c->need_reset && j->sched_open && !c->sched_prev && !j->back.same_open;
    c->sched_miss = j->sched_open
                    && (j->miss_new || (c->sched_miss && (c->need_reset || x->car != CAR_NONE)));
    j->sched_live = j->sched_open && !c->sched_spent && !j->back.skip && !c->sched_miss
                    && !j->stop && !j->release;
    j->sched_due = j->sched_live && !c->sched_prev;
    j->solar = x->solar_on && !j->sched_open && !j->prio_now && !extended;
}
static void judge_auth(judge_t *j, const conn_t *c, const conn_in_t *x, const judge_t *other_j,
                       const conn_t *other, const conn_in_t *other_x, const sun_t *sun,
                       int32_t card, bool tap, int32_t passed_min)
{
    const bool owner_tap = tap && card == c->user;
    const bool other_on_sun = other_j->solar && other->session == S_CHARGING
                              && other_x->car == CAR_REQUEST;
    j->auth_held = c->booked || c->locked || is_active(c->session);
    j->day_age = (owner_tap && !j->auth_held) ? 0 : min_i32(c->day_min + passed_min, DAY_MIN);
    j->sun_expire = c->session == S_PAUSED && j->solar && !c->ran && j->day_age >= DAY_MIN
                    && (!sun->one_long || (other_on_sun && !sun->two_long));
    j->off = j->stop || j->release || j->miss_new || j->sched_block
             || j->sun_expire;
    j->auth_age = (j->auth_held || owner_tap) ? 0 : count_up(c->auth_cnt, CARD_LIMIT + 1);
    j->auth_live = c->user != 0 && x->car != CAR_NONE
                   && (!j->release || c->booked || j->cut_hold)
                   && j->auth_age <= CARD_LIMIT && !j->sun_expire;
}
static bool needs_card(const judge_t *j, const conn_in_t *x, const judge_t *other_j, int32_t other_car)
{
    const bool only_one = other_car == CAR_NONE || other_j->auth_live;
    return (j->plugged || (x->car == CAR_FULL && (x->sched_on || only_one))) && !j->auth_live;
}
static void judge_recard(conn_t *c, judge_t *j, int32_t card, bool tap)
{
    if (j->own_stop && !(j->release && j->cut_hold)) {
        c->tap_age = CARD_LIMIT + 1;
    } else if (tap && card == c->user) {
        c->tap_age = 0;
    } else {
        c->tap_age = count_up(c->tap_age, CARD_LIMIT + 1);
    }
    j->recard_ok = !c->self_stop || c->tap_age <= CARD_LIMIT || is_active(c->session);
}
static void set_user(conn_t *c, const conn_in_t *x, const judge_t *j, bool bind, int32_t card,
                     int32_t age, int32_t age_min)
{
    if (j->back.card) {
        c->user = x->saved_user;
        c->auth_cnt = 0;
        c->day_min = 0;
    } else if (j->auth_keep) {
        c->auth_cnt = j->auth_age;
        c->day_min = j->day_age;
    } else {
        c->user = bind ? card : 0;
        c->auth_cnt = bind ? age : 0;
        c->day_min = bind ? age_min : 0;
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
static void assign_card(judge_t *ja, judge_t *jb, const conn_in_t *xa, const conn_in_t *xb,
                        int32_t card, bool tap, int32_t passed_min)
{
    const bool owner = card == conn_a.user || card == conn_b.user;
    const bool is_new = tap && card >= 1 && card <= CARD_MAX && !owner
                        && (conn_a.user == 0 || conn_b.user == 0
                            || ja->auth_held != jb->auth_held);
    const int32_t age = is_new ? 0 : count_up(reader.pend_cnt, CARD_LIMIT + 1);
    const int32_t age_min = is_new ? 0 : min_i32(reader.pend_min + passed_min, DAY_MIN);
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
    set_user(&conn_a, xa, ja, bind_a, pend, age, age_min);
    set_user(&conn_b, xb, jb, bind_b, pend, age, age_min);
    reader.pend = (bind_a || bind_b) ? 0 : pend;
    reader.pend_cnt = (reader.pend == 0) ? 0 : age;
    reader.pend_min = (reader.pend == 0) ? 0 : age_min;
    reader.seen = card;
}
static void judge_start(judge_t *j, const conn_t *c, const conn_in_t *x)
{
    const bool released = c->sched_ready && !x->sched_on && !j->stop;
    const bool cut_paused = c->session == S_PAUSED && c->cut_rest;
    j->start_sig = c->user != 0 && !j->release && !j->back.session
                   && ((j->press && !j->sched_block && j->recard_ok && !cut_paused)
                       || (j->sched_live && !is_active(c->session)) || released
                       || (j->prio_new && j->prio_now && c->session == S_IDLE));
    j->cut_again = j->cut_hold && !is_active(c->session) && j->start_sig && j->press;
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
    if (!home_ok || j->test_shut) {
        c->resume_cnt = 0;
    } else if (c->session == S_PAUSED) {
        c->resume_cnt = count_up(c->resume_cnt, RESUME_CYCLES);
    } else {
        c->resume_cnt = (j->solar_ok && !j->cut_again) ? 0 : RESUME_CYCLES;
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
    const bool back_wait = on_cnt <= BACK_WAIT;
    const bool cut_wait = back_wait && (c->cut_rest || c->cut_wait) && c->session != S_CHARGING;
    j->power_ok = !j->faulted && !cut_wait && !j->test_shut && j->solar_ok && h->enough
                  && (h->load_ok || last_usable);
    j->resume_ok = !j->faulted && !(back_wait && c->cut_rest) && c->resume_cnt >= RESUME_CYCLES && j->sun_ready
                   && (!c->long_rest || c->rest_age1 + 1 >= LONG_REST);
    j->enter = x->car == CAR_REQUEST && !j->off && !j->overcut && c->session != S_CHARGING
               && ((c->session == S_PAUSED) ? (j->resume_ok && !j->start_sig)
                                            : (j->power_ok && requested));
    j->hold_left = refill ? REFILL_WAIT : max_i32(c->hold_cnt - 1, 0);
}
static bool is_hot(const conn_t *c, const conn_in_t *x)
{
    return x->temp_dc > HOT_ON_DC || (c->hot && x->temp_dc >= HOT_OFF_DC);
}
static void judge_room(judge_t *j, const conn_t *c, const conn_in_t *x, int32_t room_da)
{
    int32_t heat_da = NO_HEAT_LIM_DA;
    if (c->session == S_CHARGING) {
        heat_da = (is_hot(c, x) && c->hot) ? c->heat_lim_da
                                           : min_i32(c->heat_lim_da + RAMP_DA, NO_HEAT_LIM_DA);
    }
    j->own_cap_da = min_i32(x->cable_da, heat_da);
    j->prio_room = room_da >= PRIO_TWO_DA || room_da - j->own_cap_da >= MIN_OFFER_DA;
}
static void yield_to(judge_t *j, conn_t *c, const judge_t *other_j, const conn_t *other,
                     const home_t *h, const sun_t *sun)
{
    const bool both_rested = c->session == S_PAUSED && other->session == S_PAUSED;
    const bool in_turn = other_j->enter
                         && (other_j->hold_left == 0 || other->join_cnt >= JOIN_CYCLES
                             || (both_rested && !other->was_full));
    const bool other_takes = (other_j->stay && other_j->power_ok) || in_turn;
    const bool to_sun = !j->solar && other_j->solar && !j->sched_open && !j->prio_now
                        && c->ext_left == 0;
    const bool may_yield = other_j->prio_now || to_sun;
    const bool short_room = other_j->prio_now
                                ? !other_j->prio_room
                                : (to_sun && h->room_da < GAP_ROOM_DA && sun->one_long);
    if (short_room && other_takes && h->enough) {
        c->yield_cnt = RESUME_CYCLES;
    } else if (!may_yield || !other_takes || c->session != S_PAUSED) {
        c->yield_cnt = 0;
    } else {
        c->yield_cnt = max_i32(c->yield_cnt - 1, 0);
    }
    if (c->yield_cnt > 0) {
        j->stay = false;
        j->power_ok = false;
        j->enter = false;
        if (c->session != S_PAUSED && h->load_ok && !j->test_shut) {
            c->resume_cnt = RESUME_CYCLES;
        }
    }
}
static bool is_back_first(const judge_t *j, const conn_t *c, const conn_in_t *x,
                          const judge_t *other_j, const conn_t *other, const conn_in_t *other_x)
{
    const int32_t end = (c->ext_left > 0) ? c->ext_left - x->outage_min : x->end_min;
    const int32_t other_end =
        (other->ext_left > 0) ? other->ext_left - other_x->outage_min : other_x->end_min;
    return j->prio_now
           || (!other_j->prio_now && x->sched_on && (!other_x->sched_on || end < other_end));
}
static bool is_both_cut(const judge_t *ja, const judge_t *jb)
{
    return conn_a.cut_rest && conn_b.cut_rest
           && (conn_a.session == S_PAUSED || conn_a.session == S_WAITING)
           && (conn_b.session == S_PAUSED || conn_b.session == S_WAITING)
           && !(ja->start_sig && jb->start_sig);
}
static int32_t judge_turns(judge_t *ja, judge_t *jb, int32_t room_da, const sun_t *sun,
                           bool both_cut, bool back_b_first)
{
    const bool both_rested = conn_a.session == S_PAUSED && conn_b.session == S_PAUSED;
    const bool sun_one = ja->solar && jb->solar && !sun->two;
    const bool both_low = both_rested && room_da < GAP_ROOM_DA && !sun_one
                          && !both_cut;
    const bool due_a = ja->hold_left > 0 && (conn_a.was_full || !both_low);
    const bool due_b = jb->hold_left > 0 && (conn_b.was_full || !both_low);
    int32_t gap = 0;
    if (ja->start_sig && jb->start_sig) {
        gap = START_GAP;
    } else if (sun_one || both_cut || (both_rested && !both_low)) {
        gap = RESUME_GAP;
    }
    if (ja->enter && jb->enter) {
        ja->later = (due_a && !due_b) || (both_cut && back_b_first);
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
    if (j->back.session) {
        return S_PAUSED;
    }
    if (c->session == S_PAUSED) {
        return j->start_sig ? S_IDLE : S_PAUSED;
    }
    if (c->session == S_CHARGING && x->car == CAR_REQUEST && !j->overcut) {
        return j->power_ok ? S_CHARGING : S_PAUSED;
    }
    if (j->start_sig) {
        return ((x->car == CAR_NOT_READY && !j->cut_again) || j->overcut) ? S_WAITING : S_PAUSED;
    }
    if (c->session == S_WAITING && (c->wait_cnt <= WAIT_LIMIT || j->sched_live)) {
        return (x->car == CAR_NOT_READY) ? S_WAITING : S_PAUSED;
    }
    if (c->session == S_QUEUED || c->session == S_JOINING) {
        return S_PAUSED;
    }
    return S_IDLE;
}
static void settle_turn(conn_t *c, const judge_t *j, int32_t car, session_t other, int32_t gap,
                        bool back_gap)
{
    const bool pending = c->session != S_IDLE && c->session != S_DONE
                         && c->session != S_CHARGING;
    const bool other_active = other != S_IDLE && other != S_DONE && other != S_WAITING;
    if (!pending || !other_active) {
        c->hold_cnt = 0;
    } else {
        c->hold_cnt = j->later ? max_i32(j->hold_left, gap) : j->hold_left;
        if (back_gap) {
            c->hold_cnt = max_i32(c->hold_cnt, BACK_GAP);
        }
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
                     && (j->back.skip || (c->sched_spent && !window_ended && !booked_again)
                         || (j->plugged && j->stop) || (j->sched_open && finished));
    c->sched_prev = j->sched_open;
    c->sched_ready = c->session == S_IDLE && j->plugged && x->sched_on && !x->sched_window
                     && !x->sched_empty && !c->sched_spent && c->user != 0;
}
static void track_cut(conn_t *c, const conn_in_t *x, const judge_t *j)
{
    const bool pending = is_active(c->session) && c->session != S_CHARGING;
    c->cut_rest = (j->back.card || j->cut_hold)
                  && (pending || (c->sched_ready && on_cnt < BACK_WAIT));
    c->cut_wait = on_cnt <= BACK_WAIT && x->car != CAR_NONE && (c->cut_rest || c->cut_wait);
}
static void track_auth(conn_t *c, const conn_in_t *x, const judge_t *j)
{
    const bool charging = c->session == S_CHARGING;
    const bool fault_unlock = j->faulted && c->locked;
    const bool forget_stop = j->miss_new && !c->fault_rest;
    const bool maybe_stopped = j->back.skip && j->back.cut_open && !j->back.reset
                               && x->saved_lamp == LAMP_PLUGGED;
    c->locked = x->car != CAR_NONE && !j->release && !j->faulted
                && (c->locked || j->back.lock || charging);
    c->booked = (j->auth_keep && (c->booked || (x->sched_on && j->auth_held)))
                || (x->sched_on && c->user != 0
                    && (j->press || j->back.card || is_active(c->session)));
    c->self_stop = maybe_stopped || (j->auth_keep && !charging
                                     && (j->own_stop || (c->self_stop && !forget_stop)));
    c->fault_rest = !charging && ((j->auth_keep && (c->fault_rest || fault_unlock))
                                  || (j->back.session && j->faulted));
    c->ran = charging || j->back.card || (j->auth_keep && c->ran);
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
static int32_t last_offer_da(void)
{
    return min_i32(home_share_da, max_i32(conn_a.offered_da, conn_b.offered_da));
}
static void update_even_share(session_t prev_a, session_t prev_b, int32_t room_da, bool split,
                              int32_t base_da)
{
    const int32_t max_da = split ? room_da / 2 : room_da;
    low_share_da = 0;
    if (conn_a.session != S_CHARGING && conn_b.session != S_CHARGING) {
        home_share_da = 0;
    } else if (!keeps_any(prev_a, prev_b)) {
        home_share_da = max_da;
    } else {
        home_share_da = min_i32(max_da, base_da + RAMP_DA);
    }
}
static void update_prio_share(int32_t room_da, int32_t lead_cap_da, int32_t low_cable_da,
                              int32_t low_sun_da, bool lead_keeps, bool low_keeps,
                              int32_t lead_base_da, int32_t low_base_da)
{
    const int32_t third_da = room_da / 3;
    const int32_t spare_da = room_da - lead_cap_da;
    const int32_t lead_max_da =
        room_da - min_i32(third_da, min_i32(low_cable_da, low_sun_da));
    int32_t low_max_da;
    home_share_da = lead_keeps ? min_i32(lead_max_da, lead_base_da + RAMP_DA) : lead_max_da;
    if (home_share_da >= lead_cap_da) {
        low_max_da = spare_da;
    } else {
        low_max_da = min_i32(max_i32(third_da, spare_da),
                             max_i32(home_share_da / 2, min_i32(low_base_da, MIN_OFFER_DA)));
    }
    low_max_da = min_i32(low_max_da, low_sun_da);
    low_share_da = low_keeps ? min_i32(low_max_da, low_base_da + RAMP_DA) : low_max_da;
}
static void update_share(session_t prev_a, session_t prev_b, const judge_t *ja, const judge_t *jb,
                         const conn_in_t *xa, const conn_in_t *xb, const home_t *h, const sun_t *sun)
{
    const int32_t test_da = (ja->test_busy ? TEST_DA : 0) + (jb->test_busy ? TEST_DA : 0);
    const bool split = uses_share(conn_a.session) && uses_share(conn_b.session);
    const bool was_split = uses_share(prev_a) && uses_share(prev_b);
    const bool keeps_a = prev_a == S_CHARGING && conn_a.session == S_CHARGING;
    const bool keeps_b = prev_b == S_CHARGING && conn_b.session == S_CHARGING;
    const bool lead_a = split && conn_a.prio && ja->prio_room;
    const bool lead_b = split && conn_b.prio && jb->prio_room;
    const bool was_lead = conn_a.prio_lead || conn_b.prio_lead;
    const bool low_rises = (conn_a.prio_lead && !lead_a && keeps_b)
                           || (conn_b.prio_lead && !lead_b && keeps_a);
    int32_t base_da = home_share_da;
    if (low_rises) {
        base_da = low_share_da;
    } else if ((was_split && !split) || ((lead_a || lead_b) && !was_lead)) {
        base_da = last_offer_da();
    }
    if (lead_a || lead_b) {
        const bool same_lead = (lead_a && conn_a.prio_lead) || (lead_b && conn_b.prio_lead);
        const judge_t *lead_j = lead_a ? ja : jb;
        const judge_t *low_j = lead_a ? jb : ja;
        const conn_in_t *low_x = lead_a ? xb : xa;
        const int32_t low_sun_da =
            low_j->solar ? max_i32(sun->spare_da, MIN_OFFER_DA) : NO_SUN_CAP_DA;
        update_prio_share(h->room_da, lead_j->own_cap_da, low_x->cable_da, low_sun_da,
                          lead_a ? keeps_a : keeps_b, lead_a ? keeps_b : keeps_a, base_da,
                          same_lead ? low_share_da : last_offer_da());
    } else {
        update_even_share(prev_a, prev_b, h->room_da - test_da, split, base_da);
    }
    conn_a.prio_lead = lead_a;
    conn_b.prio_lead = lead_b;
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
    if ((conn_a.session != S_CHARGING && conn_b.session != S_CHARGING)
        || conn_a.prio_lead || conn_b.prio_lead) {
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
    c->hot = is_hot(c, x);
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
    const int32_t outage_min = (in->saved_ok != 0) ? in->outage_min : 0;
    const int32_t cut_min = (in->clock_min + OUTAGE_DAYS - outage_min) % DAY_MIN;
    const conn_in_t xa = {
        in->car_a, in->start_btn_a != 0, in->stop_btn_a != 0, in->cable_a_da, in->meas_a_da,
        in->sched_on_a != 0, in->sched_start_a_min == in->sched_end_a_min,
        in_window(in->clock_min, in->sched_start_a_min, in->sched_end_a_min),
        in->leak_a != 0, in->temp_a_dc, in->solar_on_a != 0, in->prio_btn_a != 0,
        minutes_until(in->clock_min, in->sched_end_a_min),
        in_window(cut_min, in->sched_start_a_min, in->sched_end_a_min),
        minutes_until(cut_min, in->sched_end_a_min), outage_min,
        in->saved_lamp_a, in->saved_user_a, in->saved_prio_a != 0, in->saved_fault_a,
        in->saved_need_reset_a != 0, in->test_btn_a != 0
    };
    const conn_in_t xb = {
        in->car_b, in->start_btn_b != 0, in->stop_btn_b != 0, in->cable_b_da, in->meas_b_da,
        in->sched_on_b != 0, in->sched_start_b_min == in->sched_end_b_min,
        in_window(in->clock_min, in->sched_start_b_min, in->sched_end_b_min),
        in->leak_b != 0, in->temp_b_dc, in->solar_on_b != 0, in->prio_btn_b != 0,
        minutes_until(in->clock_min, in->sched_end_b_min),
        in_window(cut_min, in->sched_start_b_min, in->sched_end_b_min),
        minutes_until(cut_min, in->sched_end_b_min), outage_min,
        in->saved_lamp_b, in->saved_user_b, in->saved_prio_b != 0, in->saved_fault_b,
        in->saved_need_reset_b != 0, in->test_btn_b != 0
    };
    const session_t prev_a = conn_a.session;
    const session_t prev_b = conn_b.session;
    const int32_t card = in->card_id;
    const bool power_back = in->saved_ok != 0 && on_cnt == 0;
    const back_t back_a = judge_back(&xa, power_back);
    const back_t back_b = judge_back(&xb, power_back);
    const bool tap = card != 0 && card != reader.seen && !back_a.card && !back_b.card;
    const bool service = in->service_key != 0;
    const bool reset = service && in->reset_btn != 0 && !reset_seen;
    const home_t home = read_home(in->home_load_da, in->home_limit_da);
    const int32_t passed_min = minutes_passed(in->clock_min);
    const sun_t sun = read_sun(in->solar_spare_da);
    on_cnt = count_up(on_cnt, BACK_WAIT + 1);
    judge_t ja = judge_buttons(&conn_a, &xa, &back_a, reset, card, tap);
    judge_t jb = judge_buttons(&conn_b, &xb, &back_b, reset, card, tap);
    judge_tests(&ja, &jb, &xa, &xb, &home, service);
    track_extension(&conn_a, &xa, &back_a, passed_min);
    track_extension(&conn_b, &xb, &back_b, passed_min);
    judge_recard(&conn_a, &ja, card, tap);
    judge_recard(&conn_b, &jb, card, tap);
    judge_prio(&ja, &jb, &xa, &xb);
    judge_modes(&ja, &conn_a, &xa);
    judge_modes(&jb, &conn_b, &xb);
    judge_auth(&ja, &conn_a, &xa, &jb, &conn_b, &xb, &sun, card, tap, passed_min);
    judge_auth(&jb, &conn_b, &xb, &ja, &conn_a, &xa, &sun, card, tap, passed_min);
    ja.need_card = needs_card(&ja, &xa, &jb, xb.car);
    jb.need_card = needs_card(&jb, &xb, &ja, xa.car);
    assign_card(&ja, &jb, &xa, &xb, card, tap, passed_min);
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
    judge_room(&ja, &conn_a, &xa, home.room_da);
    judge_room(&jb, &conn_b, &xb, home.room_da);
    yield_to(&ja, &conn_a, &jb, &conn_b, &home, &sun);
    yield_to(&jb, &conn_b, &ja, &conn_a, &home, &sun);
    ja.stay = ja.stay && !ja.test_shut;
    jb.stay = jb.stay && !jb.test_shut;
    const bool both_cut = is_both_cut(&ja, &jb);
    const int32_t gap = judge_turns(&ja, &jb, home.room_da, &sun, both_cut,
                                    is_back_first(&jb, &conn_b, &xb, &ja, &conn_a, &xa));
    ja.attached = attach(&conn_a, &ja, jb.stay);
    jb.attached = attach(&conn_b, &jb, ja.stay);
    const session_t next_a = next_session(&conn_a, &xa, &ja);
    const session_t next_b = next_session(&conn_b, &xb, &jb);
    conn_a.session = next_a;
    conn_b.session = next_b;
    conn_a.prio = ja.prio_now && is_active(next_a);
    conn_b.prio = jb.prio_now && is_active(next_b);
    run_test(&conn_a, &xa, &ja, jb.stay);
    run_test(&conn_b, &xb, &jb, ja.stay);
    settle_turn(&conn_a, &ja, xa.car, next_b, gap, both_cut && next_b == S_CHARGING);
    settle_turn(&conn_b, &jb, xb.car, next_a, gap, both_cut && next_a == S_CHARGING);
    track_schedule(&conn_a, &xa, &ja, prev_a);
    track_schedule(&conn_b, &xb, &jb, prev_b);
    const bool keep_a = ja.release && ja.plugged && conn_a.cut_wait && on_cnt < BACK_WAIT;
    const bool keep_b = jb.release && jb.plugged && conn_b.cut_wait && on_cnt < BACK_WAIT;
    track_cut(&conn_a, &xa, &ja);
    track_cut(&conn_b, &xb, &jb);
    track_auth(&conn_a, &xa, &ja);
    track_auth(&conn_b, &xb, &jb);
    track_rests(&conn_a, xa.car, ja.faulted, prev_a, &home);
    track_rests(&conn_b, xb.car, jb.faulted, prev_b, &home);
    update_share(prev_a, prev_b, &ja, &jb, &xa, &xb, &home, &sun);
    update_solar_cap(prev_a, prev_b, ja.solar, jb.solar, sun.spare_da);
    const bool by_prio = conn_a.prio_lead || conn_b.prio_lead;
    const int32_t thin_da = min_i32(xa.cable_da, xb.cable_da);
    const int32_t cable_a_da = (uses_share(next_b) && !by_prio) ? thin_da : xa.cable_da;
    const int32_t cable_b_da = (uses_share(next_a) && !by_prio) ? thin_da : xb.cable_da;
    const int32_t share_a_da = conn_b.prio_lead ? low_share_da : home_share_da;
    const int32_t share_b_da = conn_a.prio_lead ? low_share_da : home_share_da;
    const int32_t cool_a_da = min_i32(cable_a_da, min_i32(share_a_da, solar_cap_da));
    const int32_t cool_b_da = min_i32(cable_b_da, min_i32(share_b_da, solar_cap_da));
    update_heat(&conn_a, &xa, prev_a, cool_a_da);
    update_heat(&conn_b, &xb, prev_b, cool_b_da);
    conn_a.offered_da = (next_a == S_CHARGING) ? min_i32(cool_a_da, conn_a.heat_lim_da) : 0;
    conn_b.offered_da = (next_b == S_CHARGING) ? min_i32(cool_b_da, conn_b.heat_lim_da) : 0;
    out->relay_a = (next_a == S_CHARGING || conn_a.test_on) ? 1 : 0;
    out->offer_a_da = conn_a.test_on ? TEST_DA : conn_a.offered_da;
    out->lamp_a = lamp_for(&conn_a, xa.car);
    out->lock_a = conn_a.locked ? 1 : 0;
    out->user_a = conn_a.user;
    out->relay_b = (next_b == S_CHARGING || conn_b.test_on) ? 1 : 0;
    out->offer_b_da = conn_b.test_on ? TEST_DA : conn_b.offered_da;
    out->lamp_b = lamp_for(&conn_b, xb.car);
    out->lock_b = conn_b.locked ? 1 : 0;
    out->user_b = conn_b.user;
    out->card_msg = reader.msg;
    out->fault_a = conn_a.fault;
    out->need_reset_a = conn_a.need_reset ? 1 : 0;
    out->fault_b = conn_b.fault;
    out->need_reset_b = conn_b.need_reset ? 1 : 0;
    out->prio_a = conn_a.prio ? 1 : 0;
    out->prio_b = conn_b.prio ? 1 : 0;
    out->service_on = service ? 1 : 0;
    out->test_on_a = conn_a.test_on ? 1 : 0;
    out->test_on_b = conn_b.test_on ? 1 : 0;
    conn_a.start_seen = ja.ask && !keep_a;
    conn_b.start_seen = jb.ask && !keep_b;
    conn_a.prio_seen = xa.prio_btn;
    conn_b.prio_seen = xb.prio_btn;
    reset_seen = in->reset_btn != 0;
    clock_seen = in->clock_min;
}

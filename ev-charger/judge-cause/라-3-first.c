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
#define RAMP_DA 1
typedef enum {
    S_IDLE,
    S_WAITING,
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
} conn_in_t;
typedef struct {
    session_t session;
    bool start_seen;
    int32_t over_cnt;
    int32_t wait_cnt;
    int32_t join_cnt;
    int32_t resume_cnt;
    int32_t offered_da;
    int32_t rest_age1;
    int32_t rest_age2;
    bool long_rest;
} conn_t;
typedef struct {
    bool load_ok;
    bool known;
    int32_t room_da;
    bool enough;
} home_t;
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
    c->resume_cnt = 0;
    c->offered_da = 0;
    c->rest_age1 = HOUR + 1;
    c->rest_age2 = HOUR + 1;
    c->long_rest = false;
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
static bool start_press(const conn_t *c, const conn_in_t *x)
{
    return start_ask(x) && !c->start_seen;
}
static void count_times(conn_t *c, const conn_in_t *x, const home_t *h)
{
    const bool over = x->meas_da > c->offered_da + OVER_MARGIN_DA;
    c->over_cnt = (c->session == S_CHARGING && over)
                      ? count_up(c->over_cnt, OVER_LIMIT + 1) : 0;
    c->wait_cnt = (c->session == S_WAITING && !start_press(c, x))
                      ? count_up(c->wait_cnt, WAIT_LIMIT + 1) : 0;
    c->resume_cnt = (c->session == S_PAUSED && h->load_ok && h->enough)
                      ? count_up(c->resume_cnt, RESUME_CYCLES) : 0;
    c->join_cnt = (c->session == S_JOINING)
                      ? count_up(c->join_cnt, JOIN_CYCLES) : 0;
}
static bool wants_to_stay(const conn_t *c, const conn_in_t *x)
{
    return c->session == S_CHARGING && x->car == CAR_REQUEST && !x->stop
           && c->over_cnt <= OVER_LIMIT;
}
static bool resume_ok(const conn_t *c)
{
    return c->resume_cnt >= RESUME_CYCLES
           && (!c->long_rest || c->rest_age1 + 1 >= LONG_REST);
}
static session_t next_session(const conn_t *c, const conn_in_t *x, const home_t *h,
                              bool other_stays)
{
    const bool overcut = c->over_cnt > OVER_LIMIT;
    const bool press = start_press(c, x);
    const bool last_usable =
        h->known && (c->session == S_CHARGING || c->session == S_JOINING || other_stays);
    const bool power_ok = h->enough && (h->load_ok || last_usable);
    const bool clear =
        c->session == S_CHARGING || !other_stays || c->join_cnt >= JOIN_CYCLES;
    const session_t attach = clear ? S_CHARGING : S_JOINING;
    const session_t supplied = power_ok ? attach : S_PAUSED;
    if (x->car == CAR_FULL) {
        return S_DONE;
    }
    if ((x->car != CAR_NOT_READY && x->car != CAR_REQUEST) || x->stop) {
        return S_IDLE;
    }
    if (c->session == S_PAUSED) {
        if (press) {
            return S_IDLE;
        }
        return (x->car == CAR_REQUEST && resume_ok(c)) ? attach : S_PAUSED;
    }
    if (press) {
        return (x->car == CAR_REQUEST && !overcut) ? supplied : S_WAITING;
    }
    if (c->session == S_WAITING && c->wait_cnt <= WAIT_LIMIT) {
        return (x->car == CAR_REQUEST) ? supplied : S_WAITING;
    }
    if (c->session == S_JOINING) {
        return (x->car == CAR_REQUEST) ? supplied : S_PAUSED;
    }
    if (c->session == S_CHARGING && x->car == CAR_REQUEST && !overcut) {
        return supplied;
    }
    return S_IDLE;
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
static int32_t lamp_for(session_t session, int32_t car)
{
    switch (session) {
    case S_CHARGING: return LAMP_CHARGING;
    case S_WAITING:
    case S_JOINING:
    case S_PAUSED: return LAMP_WAITING;
    case S_DONE: return LAMP_DONE;
    case S_IDLE:
    default: return (car == CAR_NONE) ? LAMP_OFF : LAMP_PLUGGED;
    }
}
void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    const conn_in_t xa = { in->car_a, in->start_btn_a != 0, in->stop_btn_a != 0,
                           in->cable_a_da, in->meas_a_da };
    const conn_in_t xb = { in->car_b, in->start_btn_b != 0, in->stop_btn_b != 0,
                           in->cable_b_da, in->meas_b_da };
    const session_t prev_a = conn_a.session;
    const session_t prev_b = conn_b.session;
    const home_t home = read_home(in->home_load_da, in->home_limit_da);
    count_times(&conn_a, &xa, &home);
    count_times(&conn_b, &xb, &home);
    const bool stay_a = wants_to_stay(&conn_a, &xa);
    const bool stay_b = wants_to_stay(&conn_b, &xb);
    const session_t next_a = next_session(&conn_a, &xa, &home, stay_b);
    const session_t next_b = next_session(&conn_b, &xb, &home, stay_a);
    conn_a.session = next_a;
    conn_b.session = next_b;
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
    out->lamp_a = lamp_for(next_a, xa.car);
    out->relay_b = (next_b == S_CHARGING) ? 1 : 0;
    out->offer_b_da = conn_b.offered_da;
    out->lamp_b = lamp_for(next_b, xb.car);
    conn_a.start_seen = start_ask(&xa);
    conn_b.start_seen = start_ask(&xb);
}

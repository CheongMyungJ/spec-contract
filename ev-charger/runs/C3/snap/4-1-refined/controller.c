/* 커넥터 A, B 충전 제어. 요구사항: spec/docs/specs/CHG-A.md, CHG-B.md, CHG-AB.md
   요구사항과 다르게 bugs/3.md의 신고를 따른 곳은 '신고 3-번호'로 적었다
   괄호 안은 요구사항 번호. 커넥터마다의 것은 A의 번호로 적었고 B는 거기에 100을 더한 번호이다 */
#include "controller.h"

#include <stdbool.h>

/* controller.h의 car_a, car_b */
enum { CAR_NONE = 0, CAR_NOT_READY = 1, CAR_REQUEST = 2, CAR_FULL = 3 };

/* controller.h의 lamp_a, lamp_b */
enum { LAMP_OFF = 0, LAMP_PLUGGED = 1, LAMP_CHARGING = 2, LAMP_DONE = 3, LAMP_WAITING = 4 };

#define OVER_MARGIN_DA 10   /* 내준 전류보다 이만큼(1.0A) 넘게 크면 과전류 */
#define OVER_LIMIT     50   /* 과전류를 참는 주기 수 (5초) */
#define WAIT_LIMIT     600  /* 시작을 기억하는 주기 수 (60초) */
#define MIN_OFFER_DA   60    /* 차가 충전할 수 있는 최소 전류 (6.0A) */
#define HOME_LOAD_MAX  1000  /* 집 전류 측정값의 정상 범위는 0~이 값 */
#define LIMIT_MIN_DA   100   /* 집 한도가 이보다(10.0A) 작게 들어오면 */
#define LIMIT_SUBST_DA 200   /* 이 값(20.0A)으로 본다 */
#define BAD_LIMIT      600   /* 마지막 정상값을 믿는 주기 수 (60초) */
#define RESUME_CYCLES  100   /* 다시 붙이기 전에 여유가 이어져야 하는 주기 수 (10초) */
#define LONG_REST      3000  /* 1시간 안에 세 번째 쉼부터 채워야 하는 주기 수 (5분) */
#define HOUR           36000 /* 1시간 */
#define JOIN_CYCLES    10    /* 상대를 낮추고 붙기까지 기다리는 주기 수 (1초) */
#define RESUME_GAP     100   /* 함께 쉬던 둘이 이어 갈 때 먼저 붙은 쪽과의 간격 (10초) */
#define START_GAP      300   /* 두 시작을 함께 눌렀을 때 A와 B의 간격 (30초) */
#define REFILL_WAIT    6000  /* 다 찼던 차가 충전 중인 상대에 끼어들기까지 (10분) */
#define RAMP_DA        1     /* 여유가 늘 때 한 주기에 올리는 전류 (1초에 1.0A) */

typedef enum {
    S_IDLE,
    S_WAITING,  /* 시작을 받고 차가 준비되기를 기다림 (60초) */
    S_QUEUED,   /* 상대가 충전하는 동안 차례를 기다림. 상대의 전류는 아직 낮추지 않는다 */
    S_JOINING,  /* 충전 중인 상대의 전류를 낮추고 붙기를 기다림 (1초) */
    S_CHARGING,
    S_DONE,
    S_PAUSED    /* 집에 전류 여유가 생기기를 기다리며 쉼 (제한 없음) */
} session_t;

/* 커넥터 하나의 이번 주기 입력 */
typedef struct {
    int32_t car;
    bool    start_btn;
    bool    stop;
    int32_t cable_da;
    int32_t meas_da;
} conn_in_t;

/* 커넥터 하나의 저장값 */
typedef struct {
    session_t session;
    bool      start_seen; /* 직전 주기에 시작 요청이 있었는지 */
    int32_t   over_cnt;   /* 과전류가 이어진 주기 수 */
    int32_t   wait_cnt;   /* 마지막 시작 신호부터 지난 주기 수 */
    int32_t   join_cnt;   /* 상대를 낮추고 기다린 주기 수 */
    int32_t   hold_cnt;   /* 충전 중인 상대 옆에 붙기까지 남은 주기 수. 0이면 제한 없음 */
    int32_t   resume_cnt; /* 쉬는 동안 여유가 이어진 주기 수 */
    int32_t   offered_da; /* 직전 주기에 차에 내준 전류 */
    int32_t   follow_da;  /* 차가 마지막으로 지킨 전류. 줄이라고 한 뒤 5초를 봐줄 때의 기준 */
    int32_t   rest_age1;  /* 집 사정으로 쉬기 시작한 가장 최근 일부터 지난 주기 수 */
    int32_t   rest_age2;  /* 두 번째로 최근 일부터 지난 주기 수 */
    bool      long_rest;  /* 지금의 쉼이 5분을 채워야 하는지 */
    bool      was_full;   /* 다 찬 뒤 뽑지도 다시 충전하지도 않은 차인지 */
} conn_t;

/* 이번 주기의 집 전류 사정 */
typedef struct {
    bool    load_ok; /* 이번 측정값이 정상인지 */
    bool    known;   /* 60초 안에 정상값이 있었는지 */
    int32_t room_da; /* 집에 남는 전류. 음수일 수 있다 */
    bool    enough;  /* 남는 전류가 6.0A 이상인지. 두 대가 함께 써도 합쳐서 6.0A이다 */
} home_t;

static conn_t  conn_a;
static conn_t  conn_b;
static int32_t home_last_da;  /* 가장 최근의 정상인 집 전류 측정값 */
static int32_t home_bad_cnt;  /* 정상 측정값이 없는 채 이어진 주기 수 */
static int32_t home_share_da; /* 충전하는 커넥터 하나가 집에서 쓰기로 한 전류 (케이블 한계 적용 전) */

/* cnt + 1. max에서 멈춘다 */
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
    c->start_seen = true; /* 전원이 들어올 때 이미 눌려 있는 버튼은 시작이 아니다 (CHG-019) */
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
}

void ctrl_init(void)
{
    conn_init(&conn_a);
    conn_init(&conn_b);
    home_last_da = 0;
    home_bad_cnt = BAD_LIMIT + 1; /* 아직 정상값을 받은 적이 없다 */
    home_share_da = 0;
}

/* 집 전류 (CHG-038, 039). 이상값으로는 계산하지 않는다 */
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

/* 정지가 눌린 동안은 요청이 없는 것으로 보므로, 시작을 누른 채 정지를 떼면 시작 신호가 된다 */
static bool start_ask(const conn_in_t *x)
{
    return x->start_btn && !x->stop;
}

static bool start_press(const conn_t *c, const conn_in_t *x)
{
    return start_ask(x) && !c->start_seen;
}

/* 시간 세기. session은 아직 직전 주기의 값이다 */
static void count_times(conn_t *c, const conn_in_t *x, const home_t *h)
{
    const bool over = x->meas_da > c->offered_da + OVER_MARGIN_DA;

    c->over_cnt = (c->session == S_CHARGING && over)
                      ? count_up(c->over_cnt, OVER_LIMIT + 1) : 0;    /* CHG-020 */
    c->wait_cnt = (c->session == S_WAITING && !start_press(c, x))
                      ? count_up(c->wait_cnt, WAIT_LIMIT + 1) : 0;    /* CHG-025 */
    c->resume_cnt = (c->session == S_PAUSED && h->load_ok && h->enough)
                      ? count_up(c->resume_cnt, RESUME_CYCLES) : 0;   /* CHG-033 */
    c->join_cnt = (c->session == S_JOINING)
                      ? count_up(c->join_cnt, JOIN_CYCLES) : 0;       /* CHG-048 */
    if (c->hold_cnt > 0) {
        c->hold_cnt--;
    }
    if (c->session != S_CHARGING) {
        c->follow_da = 0;
    } else if (!over) {
        c->follow_da = c->offered_da;
    } else {
        c->follow_da = max_i32(c->follow_da, c->offered_da);
    }
}

/* 두 대가 충전하는 중에 이 차가 제 몫을 넘겨 써서, 상대가 제 몫을 쓰면 집 한도를 넘게 되는지.
   이때는 5초를 봐주지 않는다 (신고 3-3). 방금 줄이라고 한 전류를 아직 따라오는 중이거나,
   6A보다 낮게 알렸는데 차가 줄일 수 있는 최소인 6A를 쓰는 것은 지금까지처럼 5초를 봐준다 */
static bool breaks_home_limit(const conn_t *c, const conn_in_t *x,
                              const conn_t *other, const conn_in_t *other_x, const home_t *h)
{
    const bool both = c->session == S_CHARGING && other->session == S_CHARGING
                      && other_x->car == CAR_REQUEST && !other_x->stop;

    return both
           && x->meas_da > max_i32(c->follow_da, MIN_OFFER_DA) + OVER_MARGIN_DA
           && x->meas_da + other->offered_da > h->room_da + OVER_MARGIN_DA;
}

/* 직전부터 충전 중이고, 집 사정만 되면 계속 충전할 것인지 */
static bool wants_to_stay(const conn_t *c, const conn_in_t *x)
{
    return c->session == S_CHARGING && x->car == CAR_REQUEST && !x->stop
           && c->over_cnt <= OVER_LIMIT;
}

/* 쉬던 충전을 이어도 되는지. rest_age1은 아직 직전 주기의 값이다 */
static bool resume_ok(const conn_t *c)
{
    return c->resume_cnt >= RESUME_CYCLES
           && (!c->long_rest || c->rest_age1 + 1 >= LONG_REST);
}

/* 다 찼던 차의 시작을 새로 받을 때 상대가 충전 중이면 10분을 기다리게 한다 (신고 3-4) */
static void hold_refill(conn_t *c, const conn_in_t *x, bool other_stays)
{
    const bool new_request =
        c->session == S_IDLE || c->session == S_DONE || c->session == S_WAITING;

    if (new_request && start_press(c, x) && c->was_full && other_stays && c->hold_cnt == 0) {
        c->hold_cnt = REFILL_WAIT;
    }
}

/* 집 사정은 될 때 전기를 붙이는 순서. 상대가 충전 중이면 남은 차례를 기다리고,
   마지막 1초는 상대를 먼저 낮추고 기다렸다가 붙는다 (CHG-043, 044) */
static session_t attach(const conn_t *c, bool other_stays)
{
    if (c->session == S_CHARGING || !other_stays || c->join_cnt >= JOIN_CYCLES) {
        return S_CHARGING;
    }
    return (c->hold_cnt > JOIN_CYCLES) ? S_QUEUED : S_JOINING;
}

/* 이번 주기의 session. other_stays는 상대 커넥터의 wants_to_stay */
static session_t next_session(const conn_t *c, const conn_in_t *x, const home_t *h,
                              bool other_stays)
{
    const bool overcut = c->over_cnt > OVER_LIMIT;
    const bool press = start_press(c, x);

    /* 새로 시작할 때는 이번 측정값이 정상이어야 한다. 이미 충전하거나 붙으려는 중이거나
       상대가 충전 중이면 60초까지 마지막 정상값을 쓴다 */
    const bool last_usable =
        h->known && (c->session == S_CHARGING || c->session == S_JOINING || other_stays);
    const bool power_ok = h->enough && (h->load_ok || last_usable);

    const session_t attached = attach(c, other_stays);
    const session_t supplied = power_ok ? attached : S_PAUSED;

    if (x->car == CAR_FULL) {
        return S_DONE;                                   /* CHG-005 */
    }
    if ((x->car != CAR_NOT_READY && x->car != CAR_REQUEST) || x->stop) {
        return S_IDLE;                                   /* CHG-006, 007 */
    }
    if (c->session == S_PAUSED) {
        if (press) {
            return S_IDLE;                               /* CHG-036 */
        }
        return (x->car == CAR_REQUEST && resume_ok(c) && attached != S_QUEUED)
                   ? attached : S_PAUSED;                /* CHG-029~031 */
    }
    if (press) {                                         /* CHG-001, 002, 026 */
        return (x->car == CAR_REQUEST && !overcut) ? supplied : S_WAITING;
    }
    if (c->session == S_WAITING && c->wait_cnt <= WAIT_LIMIT) { /* CHG-003, 004, 024, 027 */
        return (x->car == CAR_REQUEST) ? supplied : S_WAITING;
    }
    if (c->session == S_QUEUED || c->session == S_JOINING) {                       /* CHG-044~046 */
        return (x->car == CAR_REQUEST) ? supplied : S_PAUSED;
    }
    if (c->session == S_CHARGING && x->car == CAR_REQUEST && !overcut) {
        return supplied;                                 /* CHG-008, 022, 023, 028, 051 */
    }
    return S_IDLE;                                       /* CHG-009 */
}

/* 충전하던 쪽이 없는데 둘이 같은 주기에 붙으려 할 때 한쪽을 뒤로 미룬다.
   이미 차례를 기다리던 쪽이 있으면 그쪽이, 아니면 B가 나중이다.
   시작을 함께 누른 것도, 함께 쉬다가 잇는 것도 아니면 지금까지처럼 함께 붙는다 */
static void take_turns(session_t *next_a, session_t *next_b, bool both_pressed)
{
    const bool both_attach = *next_a == S_CHARGING && *next_b == S_CHARGING
                             && conn_a.session != S_CHARGING && conn_b.session != S_CHARGING;
    const bool both_rested = conn_a.session == S_PAUSED && conn_b.session == S_PAUSED;
    const bool a_later = conn_a.hold_cnt > 0 && conn_b.hold_cnt == 0;
    conn_t *later = a_later ? &conn_a : &conn_b;
    session_t *later_next = a_later ? next_a : next_b;
    int32_t gap = 0;

    if (!both_attach) {
        return;
    }
    if (both_pressed) {
        gap = START_GAP;                                 /* 신고 3-2 */
    } else if (both_rested) {
        gap = RESUME_GAP;                                /* 신고 3-1 */
    }
    later->hold_cnt = max_i32(later->hold_cnt, gap);
    if (later->hold_cnt > 0) {
        *later_next = (later->session == S_PAUSED) ? S_PAUSED : S_QUEUED;
    }
}

/* 차례와 다 찬 기록을 정리한다. 기다릴 까닭이 없어진 차례는 지운다 */
static void settle_turn(conn_t *c, int32_t car, session_t other)
{
    const bool pending = c->session != S_IDLE && c->session != S_DONE
                         && c->session != S_CHARGING;
    const bool other_active = other != S_IDLE && other != S_DONE && other != S_WAITING;

    if (!pending || !other_active) {
        c->hold_cnt = 0;
    }
    if (car == CAR_FULL) {
        c->was_full = true;
    } else if (car == CAR_NONE || c->session == S_CHARGING) {
        c->was_full = false;
    }
}

/* 쉼의 기록 (CHG-040~042). 충전하다가 집에 남는 전류가 모자라 쉰 것만 센다 */
static void track_rests(conn_t *c, int32_t car, session_t prev, bool home_known)
{
    const bool home_rest = prev == S_CHARGING && c->session == S_PAUSED && home_known;

    c->rest_age1 = count_up(c->rest_age1, HOUR + 1);
    c->rest_age2 = count_up(c->rest_age2, HOUR + 1);

    if (home_rest) {
        c->long_rest = c->rest_age2 <= HOUR; /* 두 번 전의 쉼이 1시간 안이면 이번이 세 번째 */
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

/* 전류를 나눠 쓰는 상태인지. 붙기를 기다리는 동안에도 상대는 이미 절반으로 낮춘다 */
static bool uses_share(session_t s)
{
    return s == S_CHARGING || s == S_JOINING;
}

/* 커넥터 하나의 몫. 줄일 때는 바로, 충전 중에 늘릴 때는 조금씩 (CHG-037).
   offered_da는 아직 직전 주기의 값이다 */
static void update_share(session_t prev_a, session_t prev_b, int32_t room_da)
{
    const session_t a = conn_a.session;
    const session_t b = conn_b.session;
    const bool split = uses_share(a) && uses_share(b);
    const bool was_split = uses_share(prev_a) && uses_share(prev_b);
    const bool keep_any = (prev_a == S_CHARGING && a == S_CHARGING)
                          || (prev_b == S_CHARGING && b == S_CHARGING);
    const int32_t max_da = split ? room_da / 2 : room_da; /* 충전 중이면 room_da는 60 이상이다 */
    int32_t base_da = home_share_da;

    if (was_split && !split) {
        /* 작은 케이블에 묶여 있던 쪽이 혼자가 되면 실제로 내주던 전류부터 올린다 */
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
    case S_QUEUED:
    case S_JOINING:
    case S_PAUSED:   return LAMP_WAITING;
    case S_DONE:     return LAMP_DONE;
    case S_IDLE:
    default:         return (car == CAR_NONE) ? LAMP_OFF : LAMP_PLUGGED;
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
    const bool cut_a = breaks_home_limit(&conn_a, &xa, &conn_b, &xb, &home);
    const bool cut_b = breaks_home_limit(&conn_b, &xb, &conn_a, &xa, &home);
    if (cut_a) {
        conn_a.over_cnt = OVER_LIMIT + 1;
    }
    if (cut_b) {
        conn_b.over_cnt = OVER_LIMIT + 1;
    }

    /* 둘 다 상대의 직전 값만 보고 정한 뒤에, 함께 붙으려 하면 순서를 정하고 한꺼번에 바꾼다 */
    const bool stay_a = wants_to_stay(&conn_a, &xa);
    const bool stay_b = wants_to_stay(&conn_b, &xb);
    hold_refill(&conn_a, &xa, stay_b);
    hold_refill(&conn_b, &xb, stay_a);
    session_t next_a = next_session(&conn_a, &xa, &home, stay_b);
    session_t next_b = next_session(&conn_b, &xb, &home, stay_a);
    take_turns(&next_a, &next_b, start_press(&conn_a, &xa) && start_press(&conn_b, &xb));
    conn_a.session = next_a;
    conn_b.session = next_b;
    settle_turn(&conn_a, xa.car, next_b);
    settle_turn(&conn_b, xb.car, next_a);

    track_rests(&conn_a, xa.car, prev_a, home.known);
    track_rests(&conn_b, xb.car, prev_b, home.known);
    update_share(prev_a, prev_b, home.room_da);

    /* 나눠 쓰면 작은 케이블에 맞춘다 (CHG-011~013, 034, 050) */
    const int32_t thin_da = min_i32(xa.cable_da, xb.cable_da);
    const int32_t cable_a_da = uses_share(next_b) ? thin_da : xa.cable_da;
    const int32_t cable_b_da = uses_share(next_a) ? thin_da : xb.cable_da;
    conn_a.offered_da = (next_a == S_CHARGING) ? min_i32(cable_a_da, home_share_da) : 0;
    conn_b.offered_da = (next_b == S_CHARGING) ? min_i32(cable_b_da, home_share_da) : 0;

    out->relay_a = (next_a == S_CHARGING) ? 1 : 0;                /* CHG-010 */
    out->offer_a_da = conn_a.offered_da;
    out->lamp_a = lamp_for(next_a, xa.car);                       /* CHG-014~018, 035, 047 */
    out->relay_b = (next_b == S_CHARGING) ? 1 : 0;
    out->offer_b_da = conn_b.offered_da;
    out->lamp_b = lamp_for(next_b, xb.car);

    conn_a.start_seen = start_ask(&xa);                           /* CHG-019 */
    conn_b.start_seen = start_ask(&xb);
}

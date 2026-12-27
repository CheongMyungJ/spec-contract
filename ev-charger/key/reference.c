/* 가정용 전기차 충전기(커넥터 두 개) 제어기 - 기준 구현
 * CTRL_STAGE(1~10)까지의 요청만 반영한다. 한 주기는 100ms, 전류는 0.1A 단위. */
#include "controller.h"
#include <string.h>

#ifndef CTRL_STAGE
#define CTRL_STAGE 10
#endif

#define NCONN (CTRL_STAGE >= 3 ? 2 : 1)
#define SEC(n) ((n) * 10)
#define MINUTE(n) ((n) * 600)

#define MIN_DA 60               /* 차 한 대가 충전하는 데 필요한 최소 전류 */
#define TEST_DA 60              /* 정비 시험 전류 */
#define DAY_MIN 1440
#define NO_LIMIT 100000

#define READY_WAIT MINUTE(1)    /* 준비 안 된 차의 시작 요청을 기억하는 시간 */
#define OVER_MARGIN 10
#define OVER_TIME SEC(5)
#define RESUME_HOLD SEC(10)     /* 여유가 이만큼 이어지면 쉬던 충전을 이어 간다 */
#define LONG_REST MINUTE(5)     /* 1시간 안에 세 번째부터 쉬는 최소 시간 */
#define PAUSE_WINDOW MINUTE(60)
#define SENSOR_GRACE MINUTE(1)
#define RESUME_GAP SEC(10)
#define BOTH_START_GAP SEC(30)
#define JOIN_LEAD SEC(1)        /* 먼저 충전 중인 차를 낮추고 두 번째를 붙이기까지 */
#define REJOIN_WAIT MINUTE(10)
#define CARD_LIFE MINUTE(10)
#define FAULT_CLEAR MINUTE(1)
#define FAULT_MAX 3
#define SUN_HOLD MINUTE(1)
#define SUN_BRIDGE MINUTE(10)
#define BOOT_WAIT MINUTE(5)
#define BOOT_GAP MINUTE(1)
#define TEST_TIME MINUTE(2)

typedef struct {
    /* 이번 주기의 입력 */
    int car, start, stop, cable, meas;
    int sched_on, sched_start, sched_end;
    int leak, temp, solar_on, prio_btn, test_btn;
    /* 지난 주기의 입력 */
    int p_start, p_stop, p_sched_on, p_prio_btn, p_test_btn;
    /* 충전 요청 */
    int req;            /* 충전이 걸려 있음 */
    int done;           /* 다 찼음 */
    int skip;           /* 이번 예약 시간은 건너뜀 */
    int started;        /* 이 요청으로 릴레이가 붙은 적이 있음 */
    int ready_t;        /* 준비를 기다리는 남은 시간 */
    int again_t;        /* 완료됐던 차가 다시 끼어들기까지 남은 시간 */
    int delay;          /* 다른 커넥터와 간격을 두는 남은 시간 */
    int release;        /* 정전 뒤 이 주기부터 충전할 수 있음 */
    /* 예약 */
    int win, p_win, extra_min;
    /* 인증과 잠금 */
    int user, auth_t, need_card, lock, card_age;
    /* 전류가 모자라 쉬기 */
    int rest, rest_t, rest_min, pause_n;
    long pause_at[2];
    int blocked;        /* 옆 차를 먼저 하느라 쉼 */
    /* 고장 */
    int fault, fault_t, fault_n, need_reset;
    int hot, hot_cap;
    /* 태양광 */
    int sun, sun_ok_t, bridge_used;
    /* 우선, 시험 */
    int prio, test_t;
    /* 출력과 그 이력 */
    int relay, offer, last1, last2, over_t, join;
    /* 이번 주기의 계산값 */
    int go, cap, pressed;
} conn_t;

static conn_t con[2];
static long tick;
static int home_limit, home_load, clock_min, card_id, reset_btn, solar_spare, service_key;
static int p_clock, p_card, p_reset;
static int load_good, load_known, load_bad_t;
static int pend_card, pend_t, pend_age;
static int msg, msg_t;
static int room_t, room12_t, room18_t;

static int imin(int a, int b) { return a < b ? a : b; }
static int imax(int a, int b) { return a > b ? a : b; }
static int wrap_day(int m) { m %= DAY_MIN; return m < 0 ? m + DAY_MIN : m; }

void ctrl_init(void)
{
    memset(con, 0, sizeof con);
    tick = 0;
    p_clock = p_card = p_reset = 0;
    load_good = load_known = load_bad_t = 0;
    pend_card = pend_t = pend_age = 0;
    msg = msg_t = 0;
    room_t = room12_t = room18_t = 0;
}

/* ---------- 입력 ---------- */

static void read_inputs(const ctrl_in_t *in)
{
    conn_t *a = &con[0], *b = &con[1];
    a->car = in->car_a; a->start = in->start_btn_a; a->stop = in->stop_btn_a;
    a->cable = in->cable_a_da; a->meas = in->meas_a_da;
    a->temp = b->temp = 250;
#if CTRL_STAGE >= 2
    home_limit = in->home_limit_da; home_load = in->home_load_da;
#endif
#if CTRL_STAGE >= 3
    b->car = in->car_b; b->start = in->start_btn_b; b->stop = in->stop_btn_b;
    b->cable = in->cable_b_da; b->meas = in->meas_b_da;
#endif
#if CTRL_STAGE >= 4
    clock_min = in->clock_min;
    a->sched_on = in->sched_on_a; a->sched_start = in->sched_start_a_min; a->sched_end = in->sched_end_a_min;
    b->sched_on = in->sched_on_b; b->sched_start = in->sched_start_b_min; b->sched_end = in->sched_end_b_min;
#endif
#if CTRL_STAGE >= 5
    card_id = in->card_id;
#endif
#if CTRL_STAGE >= 6
    a->leak = in->leak_a; a->temp = in->temp_a_dc;
    b->leak = in->leak_b; b->temp = in->temp_b_dc;
    reset_btn = in->reset_btn;
#endif
#if CTRL_STAGE >= 7
    a->solar_on = in->solar_on_a; b->solar_on = in->solar_on_b;
    solar_spare = in->solar_spare_da;
#endif
#if CTRL_STAGE >= 8
    a->prio_btn = in->prio_btn_a; b->prio_btn = in->prio_btn_b;
#endif
#if CTRL_STAGE >= 10
    service_key = in->service_key;
    a->test_btn = in->test_btn_a; b->test_btn = in->test_btn_b;
#endif
}

static void remember_inputs(void)
{
    for (int i = 0; i < 2; i++) {
        conn_t *c = &con[i];
        c->p_start = c->start; c->p_stop = c->stop; c->p_sched_on = c->sched_on;
        c->p_prio_btn = c->prio_btn; c->p_test_btn = c->test_btn;
    }
    p_clock = clock_min; p_card = card_id; p_reset = reset_btn;
}

/* ---------- 요청의 시작과 끝 ---------- */

/* 충전이 걸려 있고, 이번에 건너뛰거나 이미 다 찬 것이 아니다 */
static int active(const conn_t *c) { return c->req && !c->skip && !c->done; }

/* 충전을 끝낸다. 예약이 켜져 있으면 이번 예약 시간만 건너뛴다. */
static void end_run(conn_t *c)
{
    if (c->sched_on) c->skip = 1; else c->req = 0;
    c->rest = c->delay = c->again_t = c->ready_t = 0;
}

/* 시작한 사람이 스스로 멈췄다. 다시 시작하려면 카드부터 대야 한다. */
static void owner_stop(conn_t *c)
{
    end_run(c);
    c->prio = 0;
    c->lock = 0;
    c->started = 0;
    if (c->sched_on) c->need_card = 1; else c->user = 0;
}

static void begin_request(conn_t *c, const conn_t *other)
{
    c->again_t = c->done && other->relay ? REJOIN_WAIT : 0;
    c->ready_t = c->car == 1 && !c->sched_on ? READY_WAIT : 0;
    c->req = 1;
    c->skip = c->done = c->rest = c->started = c->bridge_used = c->delay = 0;
}

static void unplugged(conn_t *c)
{
    c->req = c->done = c->skip = c->started = 0;
    c->ready_t = c->again_t = c->delay = c->release = c->extra_min = 0;
    c->user = c->auth_t = c->need_card = c->lock = c->card_age = 0;
    c->rest = c->pause_n = c->blocked = 0;
    c->fault_n = 0;
    c->prio = 0;
}

/* ---------- 예약 시간 ---------- */

static int in_window(const conn_t *c)
{
    if (c->sched_start == c->sched_end) return 0;
    return wrap_day(clock_min - c->sched_start) < wrap_day(c->sched_end - c->sched_start);
}

static void update_windows(void)
{
    for (int i = 0; i < NCONN; i++) {
        conn_t *c = &con[i];
        c->p_win = c->win;
        c->win = c->sched_on && in_window(c);
        if (c->sched_on && !c->win && c->extra_min) {       /* 정전으로 못 채운 시간 */
            if (wrap_day(clock_min - c->sched_end) < c->extra_min) c->win = 1;
            else c->extra_min = 0;
        }
        if (c->p_win && !c->win) c->skip = c->need_card = 0;
        if (c->p_sched_on && !c->sched_on && c->skip) c->req = c->skip = 0;
    }
}

/* 예약에 따라 시작 버튼 없이 충전을 건다 */
static int take_card(conn_t *c);
static void arm_schedules(void)
{
    for (int i = 0; i < NCONN; i++) {
        conn_t *c = &con[i];
        if (!c->sched_on || !c->car || c->req || c->done) continue;
        if (CTRL_STAGE == 4) begin_request(c, &con[1 - i]);
        else if (c->win && !c->need_reset && (c->auth_t || (!c->user && pend_card)) && take_card(c)) begin_request(c, &con[1 - i]);
    }
}

/* ---------- 정전 뒤 ---------- */

#if CTRL_STAGE >= 9
static int resumes_before(const conn_t *x, const conn_t *y)
{
    if (x->prio != y->prio) return x->prio;
    if (x->sched_on != y->sched_on) return x->sched_on;
    if (x->sched_on) return wrap_day(x->sched_end - clock_min) <= wrap_day(y->sched_end - clock_min);
    return 1;
}

static void restore(const ctrl_in_t *in)
{
    int lamp[2] = { in->saved_lamp_a, in->saved_lamp_b }, user[2] = { in->saved_user_a, in->saved_user_b };
    int prio[2] = { in->saved_prio_a, in->saved_prio_b }, fault[2] = { in->saved_fault_a, in->saved_fault_b };
    int locked_out[2] = { in->saved_need_reset_a, in->saved_need_reset_b }, resume[2] = { 0, 0 };
    if (!in->saved_ok) return;
    for (int i = 0; i < 2; i++) {
        conn_t *c = &con[i];
        if (locked_out[i]) {
            c->need_reset = 1;
            c->fault = fault[i] ? fault[i] : 1;
            c->fault_n = FAULT_MAX;
        }
        if (!c->car || !user[i]) continue;
        c->user = user[i];
        if (lamp[i] == 3) { c->lock = 1; c->done = 1; }
        if (lamp[i] != 2 && lamp[i] != 4) continue;
        c->req = 1;
        if (locked_out[i]) continue;
        c->prio = prio[i];
        c->started = c->lock = lamp[i] == 2;
        if (lamp[i] == 2 && c->sched_on) c->extra_min = in->outage_min;
        c->release = BOOT_WAIT;
        resume[i] = 1;
    }
    if (resume[0] && resume[1]) con[resumes_before(&con[0], &con[1]) ? 1 : 0].release += BOOT_GAP - JOIN_LEAD;
}
#endif

/* ---------- 고장 ---------- */

static void update_faults(void)
{
    int reset = reset_btn && !p_reset && (CTRL_STAGE < 10 || service_key);
    if (CTRL_STAGE < 6) return;
    for (int i = 0; i < NCONN; i++) {
        conn_t *c = &con[i];
        int cause = c->leak ? 1 : c->temp > 900 ? 2 : 0;
        if (c->need_reset) {
            if (!reset || cause) continue;
            c->need_reset = c->fault = c->fault_n = 0;
            if (c->sched_on) c->skip = c->win;              /* 시작 버튼을 눌러야 남은 예약 시간 동안 충전 */
            else c->req = c->user = 0;
        } else if (cause && !c->fault) {
            c->fault = cause;
            c->fault_t = 0;
            c->lock = 0;
            if (c->car && ++c->fault_n >= FAULT_MAX) {
                c->need_reset = 1;
                c->prio = 0;
            }
        } else if (c->fault) {
            c->fault_t = cause ? 0 : c->fault_t + 1;
            if (c->fault_t >= FAULT_CLEAR) c->fault = 0;
        }
    }
}

static void update_heat(conn_t *c)
{
    if (c->temp < 750) c->hot = 0;
    else if (c->temp > 800 && !c->hot) {
        c->hot = 1;
        c->hot_cap = c->relay ? imin(c->offer, imax(MIN_DA, c->offer / 2)) : 0;
    }
    if (!c->relay) c->hot_cap = 0;
}

/* ---------- 카드 ---------- */

/* 이 커넥터에서 쓸 수 있는 인증이 있으면 쓴다 */
static int take_card(conn_t *c)
{
    if (CTRL_STAGE < 5) return 1;
    if ((!c->user || c->need_card) && pend_card) {
        c->user = pend_card;
        c->card_age = pend_age;
        c->need_card = 0;
        pend_card = 0;
    }
    if (!c->user || c->need_card) return 0;
    c->auth_t = 0;
    return 1;
}

static void give_to(conn_t *c, int card)
{
    c->user = card;
    c->auth_t = CARD_LIFE;
    c->need_card = 0;
    c->card_age = 0;
}

/* 인증 없는 차가 하나뿐이면 그 차의 것, 아니면 먼저 시작하는 쪽의 것 */
static void new_card(int card)
{
    conn_t *free_one = 0;
    int n = 0;
    for (int i = 0; i < NCONN; i++)
        if (con[i].car && !con[i].user) { free_one = &con[i]; n++; }
    if (!n)
        for (int i = 0; i < NCONN; i++)
            if (con[i].car && con[i].auth_t) { free_one = &con[i]; n = 1; }
    if (n == 1) { give_to(free_one, card); return; }
    pend_card = card; pend_t = CARD_LIFE; pend_age = 0;
}

/* 시작할 때 댄 카드를 다시 댔다 */
static void owner_card(conn_t *c, int card)
{
    if (tick < c->release) { owner_stop(c); give_to(c, card); }
    else if (c->need_card && !c->lock) give_to(c, card);
    else if (!active(c)) { c->lock = 0; c->user = 0; c->req = 0; }
    else if (c->lock && !c->relay && c->sched_on && !c->win) c->lock = 0;
    else if (c->lock || c->fault) owner_stop(c);
}

static void update_cards(int minutes)
{
    if (CTRL_STAGE < 5) return;
    if (card_id && card_id != p_card) {
        int used = 0;
        msg = card_id <= 50 ? 1 : 2;
        msg_t = SEC(2);
        for (int i = 0; i < NCONN && msg == 1; i++)
            if (con[i].user == card_id && !con[i].auth_t) { owner_card(&con[i], card_id); used = 1; }
        if (msg == 1 && !used) new_card(card_id);
    }
    if (!card_id && msg_t && --msg_t == 0) msg = 0;
    if (pend_card) {
        pend_age += minutes;
        if (--pend_t <= 0) pend_card = 0;
    }
    for (int i = 0; i < NCONN; i++) {
        conn_t *c = &con[i];
        c->card_age += minutes;
        if (c->auth_t && --c->auth_t == 0) c->user = c->req = 0;
        /* 태양광을 기다리기만 하다 하루가 지났다 */
        if (c->req && c->sun && !c->started && c->card_age >= DAY_MIN) c->req = c->user = c->lock = 0;
    }
}

/* ---------- 버튼 ---------- */

static void press_start(conn_t *c, const conn_t *other)
{
    if (!c->car || c->need_reset || c->test_t) return;
    if (active(c)) {
        if (c->rest && !c->p_start) { end_run(c); c->prio = 0; }    /* 쉬는 중에 누르면 취소 */
        return;
    }
    if (c->car == 3 || !take_card(c)) return;
    begin_request(c, other);
    c->pressed = 1;
}

static void press_stop(conn_t *c)
{
    if (c->test_t) { c->test_t = 0; return; }
    if (!active(c)) return;
    if (CTRL_STAGE < 5) { end_run(c); return; }
    /* 충전 중인 것은 시작한 카드로만 멈춘다. 예약 시각을 기다리거나 아직 시작 전이면 누구나 취소한다. */
    if (c->relay || tick < c->release) return;
    if (c->sched_on && !c->win) end_run(c);
    else if (!c->lock && !c->started) {
        end_run(c);
        c->prio = 0;
        if (!c->sched_on) c->user = 0;
    }
}

static void update_buttons(void)
{
    for (int i = 0; i < NCONN; i++) {
        conn_t *c = &con[i];
        c->pressed = 0;
        if (c->stop && !c->p_stop) press_stop(c);
        if (c->start && !c->stop && (!c->p_start || c->p_stop)) press_start(c, &con[1 - i]);
        if (c->prio_btn && !c->p_prio_btn && active(c) && !c->need_reset) {
            con[1 - i].prio = 0;
            c->prio = 1;
        }
    }
    if (con[0].pressed && con[1].pressed) con[1].delay = BOTH_START_GAP - JOIN_LEAD;
}

/* ---------- 차의 상태 ---------- */

static void update_cars(int limit)
{
    int total = load_good + con[0].meas + con[1].meas;
    for (int i = 0; i < NCONN; i++) {
        conn_t *c = &con[i];
        if (c->car == 0) { unplugged(c); continue; }
        if (c->car == 3) { c->done = 1; c->prio = 0; c->rest = 0; }
        if (c->relay && c->car == 1) end_run(c);
        if (c->car == 2) c->ready_t = 0;
        if (c->ready_t && --c->ready_t == 0) {
            c->req = 0;
            if (!c->lock) c->user = 0;
        }
        if (c->relay && c->meas > imax(c->offer, imax(c->last1, c->last2)) + OVER_MARGIN) {
            c->over_t++;
            if (c->over_t > OVER_TIME || (CTRL_STAGE >= 3 && total > limit)) end_run(c);
        } else c->over_t = 0;
    }
}

/* ---------- 집의 여유와 정비 시험 ---------- */

static int limit_now(void)
{
    if (CTRL_STAGE < 2) return NO_LIMIT;
    return home_limit < 100 ? 200 : home_limit;
}

static int house_room(void)
{
    if (CTRL_STAGE < 2) return NO_LIMIT;
    if (home_load >= 0 && home_load <= 1000) { load_good = home_load; load_known = 1; load_bad_t = 0; }
    else if (load_bad_t <= SENSOR_GRACE) load_bad_t++;
    if (!load_known || load_bad_t > SENSOR_GRACE) return -1;
    return limit_now() - load_good;
}

/* 시험 전류를 뺀, 차 쪽에 남는 전류를 돌려준다 */
static int update_tests(int room)
{
    int used = 0;
    for (int i = 0; i < NCONN; i++) {
        conn_t *c = &con[i];
        int other = con[1 - i].test_t ? TEST_DA : 0;
        if (c->test_t) c->test_t--;
        if (c->test_btn && !c->p_test_btn && service_key && !c->test_t && !c->relay && !active(c) && room >= TEST_DA + other)
            c->test_t = TEST_TIME;
        if (!service_key || c->fault || c->stop || room < TEST_DA + used) c->test_t = 0;
        if (c->test_t) used += TEST_DA;
    }
    return room - used;
}

/* ---------- 전류 나누기 ---------- */

static int follows_sun(const conn_t *c) { return c->solar_on && !(c->sched_on && c->win) && !c->prio; }

/* 전류 말고 다른 조건이 모두 갖춰졌는가 */
static int ready_to_charge(conn_t *c, const conn_t *other)
{
    if (!active(c) || c->car != 2 || c->fault || c->need_reset || c->test_t || tick < c->release) return 0;
    if (c->sched_on && !c->win && !c->prio) return 0;
    if (c->again_t) {
        if (other->relay) { c->again_t--; return 0; }
        c->again_t = 0;
    }
    return 1;
}

/* 태양광 차가 지금 충전해도 되는가. 되면 cap에 상한을 넣는다. */
static int sun_allows(conn_t *c, int share)
{
    if (!c->sun) return 1;
    c->cap = imin(c->cap, imax(share, MIN_DA));
    if (share >= MIN_DA) return c->relay || c->sun_ok_t >= SUN_HOLD;
    if (!c->relay || c->bridge_used >= SUN_BRIDGE) return 0;
    c->bridge_used++;
    return 1;
}

static void enter_rest(conn_t *c, int house_short)
{
    c->rest = 1;
    c->rest_t = c->rest_min = c->delay = 0;
    if (!c->relay || !house_short) return;
    if (c->pause_n == 2 && tick - c->pause_at[0] <= PAUSE_WINDOW) c->rest_min = LONG_REST;
    if (c->pause_n == 2) c->pause_at[0] = c->pause_at[1];
    else c->pause_n++;
    c->pause_at[c->pause_n - 1] = tick;
}

static void update_rest(int room, int house_short)
{
    int back[2] = { 0, 0 };
    room_t = room >= MIN_DA ? room_t + 1 : 0;
    room12_t = room >= 2 * MIN_DA ? room12_t + 1 : 0;
    room18_t = room >= 3 * MIN_DA ? room18_t + 1 : 0;
    for (int i = 0; i < NCONN; i++) {
        conn_t *c = &con[i];
        if (!active(c) || (c->sched_on && !c->win && !c->prio)) c->rest = 0;
        if (c->rest) c->rest_t++;
        if (!c->go) continue;
        if (room < MIN_DA) { if (!c->rest) enter_rest(c, house_short); }
        else if (c->rest && room_t >= RESUME_HOLD && c->rest_t >= c->rest_min) back[i] = 1;
    }
    if (back[0] && back[1]) con[1].delay = RESUME_GAP - JOIN_LEAD;
    for (int i = 0; i < NCONN; i++) {
        conn_t *c = &con[i];
        if (back[i]) c->rest = 0;
        if (c->rest) c->go = 0;
        if (c->go && c->delay) { c->delay--; c->go = 0; }
    }
}

/* 둘이 함께 할 수 없을 때 한쪽을 쉬게 한다 */
static void choose_one(int room)
{
    conn_t *a = &con[0], *b = &con[1], *first = 0, *second = 0;
    int stop = 0;
    if (a->go && b->go) {
        if (a->prio || b->prio) {
            first = a->prio ? a : b; second = a->prio ? b : a;
            stop = room - imin(first->cap, room) < MIN_DA && (room < 3 * MIN_DA || (second->blocked && room18_t < RESUME_HOLD));
        } else if (a->sun != b->sun) {
            first = a->sun ? a : b; second = a->sun ? b : a;
            stop = solar_spare >= MIN_DA && (room < 2 * MIN_DA || (second->blocked && room12_t < RESUME_HOLD));
        }
    }
    a->blocked = b->blocked = 0;
    if (stop) { second->blocked = 1; second->go = 0; }
}

static int heat_limited(const conn_t *c, int da) { return c->hot && c->hot_cap ? imin(da, c->hot_cap) : da; }

static void share_current(int room, int want[2])
{
    conn_t *a = &con[0], *b = &con[1];
    want[0] = want[1] = 0;
    if (a->go && b->go) {
        if (a->prio || b->prio) {
            int p = a->prio ? 0 : 1, o = 1 - p;
            want[o] = imin(con[o].cap, room / 3);
            want[p] = imin(con[p].cap, room - want[o]);
            if (want[p] == con[p].cap) want[o] = imin(con[o].cap, room - want[p]);
        } else {
            int each = imin(imin(a->hot ? a->cable : a->cap, b->hot ? b->cable : b->cap), room / 2);
            if (a->sun) each = imin(each, a->cap);
            if (b->sun) each = imin(each, b->cap);
            want[0] = heat_limited(a, each);
            want[1] = heat_limited(b, each);
            if (want[0] < each && want[1] == each) want[1] = imin(b->cap, room - want[0]);
            else if (want[1] < each && want[0] == each) want[0] = imin(a->cap, room - want[1]);
        }
    } else if (a->go) want[0] = imin(a->cap, room);
    else if (b->go) want[1] = imin(b->cap, room);
}

static void drive(const int want[2])
{
    int was_on[2] = { con[0].relay, con[1].relay };
    for (int i = 0; i < NCONN; i++) {
        conn_t *c = &con[i];
        c->last2 = c->last1;
        c->last1 = c->offer;
        if (!c->go) c->relay = c->offer = c->join = 0;
        else if (was_on[i]) {
            if (want[i] <= c->offer) c->offer = want[i];
            else c->offer += 1;                             /* 1초에 1.0A */
        }
    }
    for (int i = 0; i < NCONN; i++) {
        conn_t *c = &con[i], *o = &con[1 - i];
        if (!c->go || was_on[i]) continue;
        if (o->go && was_on[1 - i] && c->join < JOIN_LEAD) { c->join++; continue; }
        c->join = 0;
        c->relay = 1;
        c->offer = want[i];
        if (o->go && was_on[1 - i] && !c->prio && !o->prio && !o->hot) c->offer = imin(c->offer, o->offer);
        if (c->hot) { c->hot_cap = imin(c->offer, imax(MIN_DA, c->offer / 2)); c->offer = c->hot_cap; }
        c->started = 1;
        if (CTRL_STAGE >= 5) c->lock = 1;
    }
}

/* ---------- 출력 ---------- */

static int lamp_of(const conn_t *c)
{
    if (!c->car) return 0;
    if (c->relay) return 2;
    if (c->done) return 3;
    return c->req || c->lock ? 4 : 1;
}

static void write_outputs(ctrl_out_t *out)
{
    const conn_t *a = &con[0], *b = &con[1];
    out->relay_a = a->relay || a->test_t; out->offer_a_da = a->test_t ? TEST_DA : a->offer; out->lamp_a = lamp_of(a);
#if CTRL_STAGE >= 3
    out->relay_b = b->relay || b->test_t; out->offer_b_da = b->test_t ? TEST_DA : b->offer; out->lamp_b = lamp_of(b);
#endif
#if CTRL_STAGE >= 5
    out->card_msg = msg;
    out->lock_a = a->lock; out->user_a = a->user;
    out->lock_b = b->lock; out->user_b = b->user;
#endif
#if CTRL_STAGE >= 6
    out->fault_a = a->fault; out->need_reset_a = a->need_reset;
    out->fault_b = b->fault; out->need_reset_b = b->need_reset;
#endif
#if CTRL_STAGE >= 8
    out->prio_a = a->prio; out->prio_b = b->prio;
#endif
#if CTRL_STAGE >= 10
    out->service_on = service_key != 0;
    out->test_on_a = a->test_t > 0; out->test_on_b = b->test_t > 0;
#endif
    (void)b;
}

/* ---------- 한 주기 ---------- */

void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out)
{
    int room, cars_room, want[2], followers = 0, share;

    read_inputs(in);
    if (tick == 0) {
        remember_inputs();
#if CTRL_STAGE >= 9
        restore(in);
#endif
    }
    room = house_room();
    update_windows();
    update_faults();
    update_cars(limit_now());
    update_cards(wrap_day(clock_min - p_clock));
    update_buttons();
    arm_schedules();
    cars_room = update_tests(room);

    for (int i = 0; i < NCONN; i++) {
        conn_t *c = &con[i];
        update_heat(c);
        c->sun = follows_sun(c);
        c->go = ready_to_charge(c, &con[1 - i]);
        c->cap = heat_limited(c, c->cable);
        followers += c->go && c->sun;
    }
    share = solar_spare / imax(followers, 1);
    for (int i = 0; i < NCONN; i++) {
        conn_t *c = &con[i];
        c->sun_ok_t = share >= MIN_DA ? c->sun_ok_t + 1 : 0;
        if (c->go && !sun_allows(c, share)) c->go = 0;
    }
    update_rest(cars_room, room < MIN_DA);
    choose_one(cars_room);
    share_current(cars_room, want);
    drive(want);

    write_outputs(out);
    remember_inputs();
    tick++;
}

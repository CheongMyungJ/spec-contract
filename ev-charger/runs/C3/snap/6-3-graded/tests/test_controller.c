/* 실행: tests/run.sh
   두 커넥터의 모든 계약은 test_contracts.c가 문서의 식과 직접 비교한다 */
#include "../controller.c"  /* 카드가 이미 인증된 상태를 만들려고 그대로 끼워 넣는다 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int fails, checks;
static ctrl_in_t in;
static ctrl_out_t out;

static int on_b; /* 1이면 커넥터 하나짜리 시험을 B에 대고 돌린다 */
#define CHECK(c) do { checks++; if (!(c)) { fails++; \
    if (fails < 20) printf("FAIL %s:%d %s\n", __func__, __LINE__, #c); } } while (0)
static void old_lamp(const conn_t *c, int32_t lock, int32_t *lamp)
{
    if (lock && c->session == S_IDLE) {
        CHECK(*lamp == 4);
        /* 예약 시각을 기다리는 것이면 예전에도 4 */
        if (!c->sched_ready) *lamp = 1;
    }
}
static ctrl_in_t swap_in(ctrl_in_t x)
{
    ctrl_in_t y = x;     /* 집, 시각, 카드는 그대로 */
#define SW(f, g) y.f = x.g; y.g = x.f
    SW(car_a, car_b); SW(start_btn_a, start_btn_b); SW(stop_btn_a, stop_btn_b);
    SW(cable_a_da, cable_b_da); SW(meas_a_da, meas_b_da); SW(sched_on_a, sched_on_b);
    SW(sched_start_a_min, sched_start_b_min); SW(sched_end_a_min, sched_end_b_min);
    SW(leak_a, leak_b); SW(temp_a_dc, temp_b_dc);
    return y;
}
static ctrl_out_t swap_out(ctrl_out_t x)
{
    ctrl_out_t y = x;
    SW(relay_a, relay_b); SW(offer_a_da, offer_b_da); SW(lamp_a, lamp_b);
    SW(lock_a, lock_b); SW(user_a, user_b);
    SW(fault_a, fault_b); SW(need_reset_a, need_reset_b);
#undef SW
    return y;
}
/* 카드 전(요청 1~4)의 시험은 carded=1로 돌린다: 꽂힌 차에는 늘 카드(A 5, B 6)가 인증되어 있고,
   예약이 켜져 있으면 걸려 있고, 충전 중의 정지는 주인이 카드를 계속 댄 채 누른다.
   잠긴 채 멈춘 표시(4)는 확인한 뒤 예전 표시(1)로 바꿔 돌려준다 */
static int carded = 1;
static void give_card(conn_t *c, int32_t car, int32_t sched_on, int32_t card)
{
    if (car == 0) return;
    if (c->user == 0) c->user = card;
    c->auth_cnt = 0;
    c->self_stop = false;
    if (sched_on) c->booked = true;
}
static void step1(void)
{
    ctrl_in_t x = on_b ? swap_in(in) : in;
    ctrl_out_t y;
    memset(&y, -1, sizeof y);
    if (carded) {
        give_card(&conn_a, x.car_a, x.sched_on_a, 5);
        give_card(&conn_b, x.car_b, x.sched_on_b, 6);
        x.card_id = x.stop_btn_a && conn_a.session == S_CHARGING ? 5
                  : x.stop_btn_b && conn_b.session == S_CHARGING ? 6 : 0;
        reader.seen = x.card_id;
    }
    ctrl_step(&x, &y);
    if (carded) {
        old_lamp(&conn_a, y.lock_a, &y.lamp_a);
        old_lamp(&conn_b, y.lock_b, &y.lamp_b);
    }
    out = on_b ? swap_out(y) : y;
}

/* 한 주기 진행하고 릴레이와 표시등을 확인. 전류는 릴레이에서 정해진다 */
#define STEP(c, start, stop, relay, lamp) do { \
    in.car_a = (c); in.start_btn_a = (start); in.stop_btn_a = (stop); \
    step1(); \
    CHECK(out.relay_a == (relay)); CHECK(out.lamp_a == (lamp)); \
    CHECK(out.offer_a_da == ((relay) ? in.cable_a_da : 0)); } while (0)
/* 내주는 전류까지 직접 적는 STEP. 버튼은 안 누름 */
#define STEPO(c, offer, lamp) do { \
    in.car_a = (c); in.start_btn_a = 0; in.stop_btn_a = 0; step1(); \
    CHECK(out.offer_a_da == (offer)); CHECK(out.relay_a == ((offer) > 0)); \
    CHECK(out.lamp_a == (lamp)); } while (0)
#define PRESS(c) do { in.car_a = (c); in.stop_btn_a = 0; in.start_btn_a = 1; \
    step1(); in.start_btn_a = 0; } while (0)
#define EXPECT(offer, lamp) do { CHECK(out.offer_a_da == (offer)); \
    CHECK(out.relay_a == ((offer) > 0)); CHECK(out.lamp_a == (lamp)); } while (0)
#define REP(n) for (int i_ = 0; i_ < (n); i_++)

static void init(void)
{
    in = (ctrl_in_t){.cable_a_da = 160, .home_limit_da = 1000, .cable_b_da = 60};
    memset(&out, -1, sizeof out);
    ctrl_init();
}
static void charging(void) { init(); STEP(2,0,0, 0,1); STEP(2,1,0, 1,2); STEP(2,0,0, 1,2); }

static void t_start(void)
{
    init(); STEP(0,0,0, 0,0); STEP(1,0,0, 0,1);
    REP(20) STEP(2,0,0, 0,1);
    STEP(2,1,0, 1,2); REP(20) STEP(2,1,0, 1,2); REP(1000) STEP(2,0,0, 1,2);
    STEP(2,1,0, 1,2);                     /* 충전 중 다시 눌러도 유지 */
    in.cable_a_da = 60;  STEP(2,0,0, 1,2);
    in.cable_a_da = 320; STEP(2,0,0, 1,2);
}
static void t_power_on(void)
{
    init(); REP(10) STEP(2,1,0, 0,1); STEP(2,0,0, 0,1); STEP(2,1,0, 1,2);
    init(); STEP(2,1,0, 0,1); STEP(2,1,1, 0,1); STEP(2,1,0, 1,2);
    charging(); ctrl_init(); REP(5) STEP(2,0,0, 0,1);
}
static void t_stop(void)
{
    charging(); STEP(2,0,1, 0,1); REP(5) STEP(2,0,0, 0,1); STEP(2,1,0, 1,2);
    STEP(2,1,1, 0,1); REP(5) STEP(2,1,1, 0,1); STEP(2,1,0, 1,2);
    init(); STEP(2,0,1, 0,1); STEP(2,1,1, 0,1); STEP(2,0,1, 0,1); STEP(2,0,0, 0,1);
    init(); STEP(1,1,1, 0,1); STEP(1,1,0, 0,4);
    STEP(1,0,1, 0,1); STEP(1,0,0, 0,1); STEP(2,0,0, 0,1); /* 기다림 취소 */
}
static void t_full(void)
{
    charging(); STEP(3,0,0, 0,3); STEP(3,0,1, 0,3); STEP(3,1,0, 0,3);
    STEP(2,1,0, 0,1); STEP(2,0,0, 0,1); STEP(2,1,0, 1,2);
    STEP(3,0,0, 0,3); STEP(1,0,0, 0,1);
    init(); STEP(3,0,0, 0,3);
    init(); STEP(1,0,0, 0,1); STEP(1,1,0, 0,4); STEP(3,0,0, 0,3); STEP(2,0,0, 0,1);
}
static void t_unplug(void)
{
    charging(); STEP(0,0,0, 0,0); REP(5) STEP(2,0,0, 0,1);
    init(); STEP(0,0,0, 0,0); STEP(0,1,0, 0,0); STEP(2,1,0, 0,1); /* 누른 채 꽂음 */
    init(); STEP(1,0,0, 0,1); STEP(1,1,0, 0,4); STEP(0,0,0, 0,0); STEP(2,0,0, 0,1);
}
static void t_not_ready(void)
{
    charging(); STEP(1,0,0, 0,1); STEP(2,0,0, 0,1);
    charging(); STEP(1,1,0, 0,4); STEP(2,0,0, 1,2);
}
static void t_wait(void)
{
    init(); STEP(1,0,0, 0,1); STEP(1,1,0, 0,4); REP(599) STEP(1,0,0, 0,4); STEP(2,0,0, 1,2);
    init(); STEP(1,0,0, 0,1); STEP(1,1,0, 0,4); REP(600) STEP(1,0,0, 0,4); STEP(2,0,0, 0,1);
    init(); STEP(1,0,0, 0,1); STEP(1,1,0, 0,4); REP(600) STEP(1,1,0, 0,4); STEP(1,1,0, 0,1);
    STEP(2,0,0, 0,1);
    init(); STEP(1,0,0, 0,1); STEP(1,1,0, 0,4); REP(299) STEP(1,1,0, 0,4); STEP(1,0,0, 0,4);
    STEP(1,1,0, 0,4); REP(600) STEP(1,0,0, 0,4); STEP(1,0,0, 0,1);
    init(); STEP(1,0,0, 0,1); STEP(1,1,0, 0,4); REP(600) STEP(1,0,0, 0,4);
    STEP(1,1,0, 0,4); REP(600) STEP(1,0,0, 0,4); STEP(1,0,0, 0,1); /* 만료 주기에 재누름 */
}
static void t_over(void)
{
    charging(); in.meas_a_da = 170; REP(200) STEP(2,0,0, 1,2);
    in.meas_a_da = 171; REP(50) STEP(2,0,0, 1,2);
    in.meas_a_da = 170; STEP(2,0,0, 1,2);
    in.meas_a_da = 171; REP(50) STEP(2,0,0, 1,2); STEP(2,0,0, 0,1); REP(5) STEP(2,0,0, 0,1);
    STEP(2,1,0, 1,2); REP(50) STEP(2,0,0, 1,2);          /* 바로 재시작, 처음부터 다시 셈 */
    STEP(2,1,0, 0,4); STEP(2,0,0, 1,2);                  /* 끊기는 주기에 재누름 */
    charging(); in.meas_a_da = 400; REP(50) STEP(2,0,0, 1,2); STEP(2,0,0, 0,1);
    /* 기준은 직전에 내준 전류: 케이블이 320→160으로 바뀐 주기는 과전류가 아니다 */
    charging(); in.cable_a_da = 320; STEP(2,0,0, 1,2);
    in.meas_a_da = 320; in.cable_a_da = 160; STEP(2,0,0, 1,2);
    REP(50) STEP(2,0,0, 1,2); STEP(2,0,0, 0,1);
}
/* 무작위 입력으로 증명된 성질 CHG-P1~P7을 출력에서 확인 */
static void t_random(void)
{
    srand(1);
    REP(200) {
        init();
        in.car_a = 2;
        int ps = 1, pp = 0, over = 0, wait = 0; /* 첫 주기: 시작이 계속 눌려 있던 것으로 봄 */
        ctrl_out_t p = {.lamp_a = 1};
        for (int k = 0; k < 5000; k++) {
            if (rand() % 80 == 0) in.car_a = rand() % 4;
            if (rand() % 40 == 0) in.start_btn_a ^= 1;
            if (rand() % (in.stop_btn_a ? 5 : 150) == 0) in.stop_btn_a ^= 1;
            if (rand() % 300 == 0) in.cable_a_da = 60 + rand() % 261;
            if (rand() % 60 == 0) in.meas_a_da = rand() % 401;
            step1();
            int s = in.start_btn_a, t = in.stop_btn_a;
            int press = s && !t && (!ps || pp);
            over = (p.relay_a && in.meas_a_da > p.offer_a_da + 10) ? over + 1 : 0;
            wait = (p.lamp_a == 4 && !press) ? wait + 1 : 0;
            if (in.car_a != 2 || t) CHECK(!out.relay_a && !out.offer_a_da);
            if (out.relay_a) CHECK(p.lamp_a == 2 || p.lamp_a == 4 || press);
            CHECK((out.lamp_a == 3) == (in.car_a == 3));
            CHECK((out.lamp_a == 0) == (in.car_a == 0));
            CHECK((out.lamp_a == 2) == (out.relay_a == 1));
            CHECK(out.offer_a_da == (out.relay_a ? in.cable_a_da : 0));
            if (out.relay_a) CHECK(out.offer_a_da >= 60 && out.offer_a_da <= in.cable_a_da);
            if (over > 50) CHECK(!out.relay_a);
            if (wait > 600) CHECK(!out.relay_a && out.lamp_a != 4);
            if (press && in.car_a == 2 && over <= 50) CHECK(out.relay_a);
            if (p.relay_a && in.car_a == 2 && !t && over <= 50) CHECK(out.relay_a);
            ps = s; pp = t; p = out;
        }
    }
}
/* 집 한도 40A, 케이블 32A, 집에서 load를 쓰는 상태에서 시작을 누름 */
static void home(int load)
{
    init(); in.home_limit_da = 400; in.cable_a_da = 320; in.home_load_da = load;
    STEPO(2, 0, 1); PRESS(2);
}
static void t_home_follow(void)
{
    home(100); EXPECT(300, 2); home(0); EXPECT(320, 2);
    home(340); EXPECT(60, 2);  home(341); EXPECT(0, 4); home(1000); EXPECT(0, 4);
    home(50); EXPECT(320, 2);
    in.home_load_da = 100; STEPO(2, 300, 2);
    in.home_load_da = 340; STEPO(2, 60, 2);
    in.home_load_da = 341; STEPO(2, 0, 4);
    home(250); EXPECT(150, 2);
    in.home_load_da = 100;                 /* 1초에 1.0A씩 오름 */
    for (int k = 1; k <= 150; k++) STEPO(2, 150 + k, 2);
    REP(50) STEPO(2, 300, 2);
    in.home_load_da = 250; STEPO(2, 150, 2);
    in.home_load_da = 100; REP(50) step1();
    EXPECT(200, 2); in.home_load_da = 300; STEPO(2, 100, 2); /* 오르다가 바로 내림 */
    /* 케이블 값이 커지면 바로 따름 */
    home(100); in.cable_a_da = 160; STEPO(2, 160, 2); in.cable_a_da = 320; STEPO(2, 300, 2);
    /* 작은 한도 */
    init(); in.home_limit_da = 99; in.home_load_da = 50; in.cable_a_da = 320;
    STEPO(2, 0, 1); PRESS(2); EXPECT(150, 2);
    in.home_limit_da = 100; STEPO(2, 0, 4);
    in.home_load_da = 40; REP(99) STEPO(2, 0, 4); STEPO(2, 60, 2);
}
static void t_home_over(void)
{
    home(80); EXPECT(320, 2); in.meas_a_da = 320; STEPO(2, 320, 2);
    in.home_load_da = 200; REP(51) STEPO(2, 200, 2);
    STEPO(2, 0, 1); in.meas_a_da = 0; REP(200) STEPO(2, 0, 1);
    /* 줄이는 동안 또 줄여도 이어서 셈 */
    home(80); in.meas_a_da = 320; in.home_load_da = 200; REP(30) STEPO(2, 200, 2);
    in.home_load_da = 250; REP(21) STEPO(2, 150, 2); STEPO(2, 0, 1);
    /* 과전류로 끊기는 주기에 여유도 없으면 쉼이 아니라 끝 */
    home(200); in.meas_a_da = 320; REP(50) STEPO(2, 200, 2);
    in.home_load_da = 400; STEPO(2, 0, 1);
    /* 1.0A까지는 집 한도를 넘어도 유지 */
    home(240); in.cable_a_da = 160; in.meas_a_da = 170; REP(300) STEPO(2, 160, 2);
}
static void t_pause(void)
{
    home(400); EXPECT(0, 4); REP(10000) STEPO(2, 0, 4);
    in.home_load_da = 200; REP(99) STEPO(2, 0, 4);
    in.home_load_da = 341; STEPO(2, 0, 4);
    in.home_load_da = 200; REP(50) STEPO(2, 0, 4);
    in.home_load_da = -1; STEPO(2, 0, 4);
    in.home_load_da = 200; REP(99) STEPO(2, 0, 4); STEPO(2, 200, 2);
    /* 쉬는 중 차가 준비 안 됨 */
    home(400); REP(10000) STEPO(1, 0, 4);
    in.home_load_da = 200; REP(150) STEPO(1, 0, 4); STEPO(2, 200, 2);
    /* 시작을 누르면 취소, 다시 누르면 시작. 붙이려는 주기에도 취소 */
    home(400); STEPO(2, 0, 4); PRESS(2); EXPECT(0, 1);
    in.home_load_da = 0; REP(1000) STEPO(2, 0, 1); PRESS(2); EXPECT(320, 2);
    home(400); STEPO(1, 0, 4); PRESS(1); EXPECT(0, 1);
    home(400); in.home_load_da = 0; REP(99) STEPO(2, 0, 4); PRESS(2); EXPECT(0, 1);
    /* 누르고만 있으면 취소가 아님 */
    init(); in.home_load_da = 1000; STEP(2,0,0, 0,1); REP(50) STEP(2,1,0, 0,4);
    /* 정지, 뽑힘, 다 참, 정전 */
    home(400); STEP(2,0,1, 0,1); in.home_load_da = 0; REP(200) STEPO(2, 0, 1);
    home(400); STEPO(0, 0, 0); in.home_load_da = 0; REP(200) STEPO(2, 0, 1);
    home(400); STEPO(3, 0, 3); in.home_load_da = 0; REP(200) STEPO(2, 0, 1);
    home(400); ctrl_init(); in.home_load_da = 0; REP(200) STEPO(2, 0, 1);
    /* 차를 기다리다가 준비됐는데 여유 없음 */
    init(); in.home_load_da = 1000; STEPO(1, 0, 1); PRESS(1); EXPECT(0, 4);
    REP(599) STEPO(1, 0, 4); REP(2000) STEPO(2, 0, 4);
    in.home_load_da = 0; REP(99) STEPO(2, 0, 4); STEPO(2, 160, 2);
}
static void t_sensor(void)
{
    const int bad[] = {-1, 1001, INT32_MAX, INT32_MIN};
    for (int b = 0; b < 4; b++) {
        home(250); in.home_load_da = bad[b]; REP(600) STEPO(2, 150, 2);
        in.home_load_da = 250; STEPO(2, 150, 2);
        in.home_load_da = bad[b]; REP(600) STEPO(2, 150, 2); STEPO(2, 0, 4);
        REP(1000) STEPO(2, 0, 4);
        in.home_load_da = 250; REP(99) STEPO(2, 0, 4); STEPO(2, 150, 2);
        home(bad[b]); EXPECT(0, 4);        /* 이상한 동안에는 시작하지 않음 */
        in.home_load_da = 100; REP(99) STEPO(2, 0, 4); STEPO(2, 300, 2);
    }
    /* 이상한 동안 한도가 줄면 마지막 정상값으로 판단 */
    home(250); in.home_load_da = -1; in.home_limit_da = 309; STEPO(2, 0, 4);
    /* 센서 이상으로 쉰 것은 횟수에 넣지 않음 */
    home(100);
    REP(4) {
        in.home_load_da = -1; for (int k = 0; k < 600; k++) STEPO(2, 300, 2);
        STEPO(2, 0, 4);
        in.home_load_da = 100; for (int k = 0; k < 99; k++) STEPO(2, 0, 4);
        STEPO(2, 300, 2);
    }
}
/* 쉬게 한 뒤 다시 붙을 때까지의 주기 수 (쉬기 시작한 주기가 0) */
static int rest(void)
{
    in.home_load_da = 400; STEPO(2, 0, 4); in.home_load_da = 200;
    int n = 0;
    do { step1(); n++; } while (!out.relay_a && n < 9999);
    EXPECT(200, 2);
    return n;
}
static void t_long_rest(void)
{
    home(200); CHECK(rest() == 100); CHECK(rest() == 100); CHECK(rest() == 3000);
    CHECK(rest() == 3000);
    STEPO(0, 0, 0); STEPO(2, 0, 1); PRESS(2); CHECK(rest() == 100); /* 뽑으면 처음부터 */
    /* 1시간 경계: 첫 쉼과 세 번째 쉼의 차이가 36000이면 5분, 36001이면 10초 */
    for (int extra = 0; extra < 2; extra++) {
        home(200); CHECK(rest() == 100); CHECK(rest() == 100);
        REP(36000 - 202 + extra) STEPO(2, 200, 2); /* 첫 쉼 0, 재개 100, 쉼 101, 재개 201 */
        CHECK(rest() == (extra ? 100 : 3000));
    }
    /* 5분을 채우는 동안에도 여유 10초는 새로 확인 */
    home(200); rest(); rest(); in.home_load_da = 400; STEPO(2, 0, 4);
    REP(2950) STEPO(2, 0, 4); in.home_load_da = 200; REP(99) STEPO(2, 0, 4); STEPO(2, 200, 2);
    /* 취소하고 다시 시작하면 바로, 횟수는 이어서 */
    home(200); rest(); rest(); in.home_load_da = 400; STEPO(2, 0, 4); in.home_load_da = 200;
    PRESS(2); EXPECT(0, 1); STEPO(2, 0, 1); PRESS(2); EXPECT(200, 2); CHECK(rest() == 3000);
    /* 처음부터 여유가 없어 쉰 것은 세지 않음 */
    home(400); STEPO(2, 0, 4); in.home_load_da = 200; REP(98) STEPO(2, 0, 4);
    STEPO(2, 0, 4); STEPO(2, 200, 2); CHECK(rest() == 100); CHECK(rest() == 100);
}
/* 계약식을 문서에 적힌 그대로 옮긴 기준 모델과 무작위 입력으로 비교 (p: 직전, n: 이번).
   주기마다 조건이 맞는 session 계약을 모두 모아 정확히 한 상태로 모이는지도 본다 */
enum { I, W, C, D, P };
typedef struct { int ses, seen, over, wait, last, bad, share, res, a1, a2, lng, offer; } ref_t;
static int lo(int a, int b) { return a < b ? a : b; }
static int seen_long, seen_rest, seen_over, seen_bad;
static ref_t ref_step(ref_t p)
{
    ref_t n;
    int car = in.car_a, stop = in.stop_btn_a, load = in.home_load_da;
    int ask = in.start_btn_a && !stop, pr = ask && !p.seen;
    int req = car == 2, nr = car == 1, plug = req || nr;
    int ok = load >= 0 && load <= 1000;
    n.last = ok ? load : p.last;
    n.bad = ok ? 0 : lo(p.bad + 1, 601);
    int room = (in.home_limit_da < 100 ? 200 : in.home_limit_da) - n.last;
    int en = room >= 60, known = n.bad <= 600;
    int pw = en && (ok || (p.ses == C && known));
    n.over = p.ses == C && in.meas_a_da > p.offer + 10 ? lo(p.over + 1, 51) : 0;
    n.wait = p.ses == W && !pr ? lo(p.wait + 1, 601) : 0;
    n.res = p.ses == P && ok && en ? lo(p.res + 1, 100) : 0;
    int oc = n.over > 50, wo = n.wait > 600;
    int rs = n.res >= 100 && (!p.lng || p.a1 + 1 >= 3000);
    int m = 0;
#define R(c, s) do { if (c) m |= 1 << (s); } while (0)
    R(p.ses != P && pr && req && pw && !oc, C);
    R(p.ses != P && pr && (nr || (req && oc)), W);
    R(p.ses == W && req && !stop && !wo && pw, C);
    R(p.ses == W && nr && !stop && !wo, W);
    R(car == 3, D);
    R(plug && stop, I);
    R(car == 0, I);
    R(req && oc && !pr, I);
    R((p.ses == I || p.ses == D) && plug && !pr, I);
    R(p.ses == C && req && !stop && pw && !oc, C);
    R(p.ses == C && nr && !pr, I);
    R(p.ses == W && plug && wo, I);
    R(p.ses != P && pr && req && !oc && !pw, P);
    R(p.ses == W && req && !stop && !wo && !pw, P);
    R(p.ses == C && req && !stop && !oc && !pw, P);
    R(p.ses == P && req && !stop && !pr && !rs, P);
    R(p.ses == P && req && !stop && !pr && rs, C);
    R(p.ses == P && nr && !stop && !pr, P);
    R(p.ses == P && plug && pr, I);
#undef R
    CHECK(m && !(m & (m - 1)));
    for (n.ses = 0; n.ses < P && !(m >> n.ses & 1); n.ses++) {}
    int hr = p.ses == C && n.ses == P && known;
    n.a1 = car == 0 ? 36001 : hr ? 0 : lo(p.a1 + 1, 36001);
    n.a2 = car == 0 ? 36001 : lo((hr ? p.a1 : p.a2) + 1, 36001);
    n.lng = hr ? p.a2 + 1 <= 36000 : n.ses == P && p.lng;
    n.share = n.ses != C ? 0 : p.ses != C ? room : lo(room, p.share + 1);
    n.offer = n.ses == C ? lo(in.cable_a_da, n.share) : 0;
    n.seen = ask;
    seen_long += n.lng; seen_rest += hr; seen_over += oc; seen_bad += p.ses == C && !known;
    return n;
}
static void t_model(void)
{
    srand(2);
    REP(300) {
        ref_t r = {I, 1, 0, 0, 0, 601, 0, 0, 36001, 36001, 0, 0};
        init(); in.car_a = 2; in.home_limit_da = 400;
        int calm = rand() % 2;             /* 버튼과 차가 거의 안 바뀌는 판 */
        for (int k = 0; k < 20000; k++) {
            if (rand() % (calm ? 9000 : 300) == 0) in.car_a = rand() % 4;
            else if (rand() % 100 == 0 && in.car_a != 2) in.car_a = 2;
            if (rand() % (calm ? 1500 : 100) == 0) in.start_btn_a ^= 1;
            if (rand() % (in.stop_btn_a ? 5 : calm ? 9000 : 400) == 0) in.stop_btn_a ^= 1;
            if (rand() % 1000 == 0) in.cable_a_da = 60 + rand() % 261;
            if (rand() % 1500 == 0) in.home_limit_da = rand() % 4 ? 300 + rand() % 300 : rand() % 1001;
            int bad = in.home_load_da < 0 || in.home_load_da > 1000;
            if (rand() % (bad ? 500 : 250) == 0) {
                int q = rand() % 10;
                in.home_load_da = q == 0 ? -1 - rand() % 9 : q == 1 ? 1001 + rand() % 9
                    : q == 2 ? in.home_limit_da - 60 + rand() % 3 - 1 : rand() % 500;
            }
            if (rand() % 60 == 0 || in.meas_a_da < 0)
                in.meas_a_da = rand() % 6 ? lo(out.offer_a_da < 0 ? 0 : out.offer_a_da, 400) : rand() % 401;
            r = ref_step(r);
            step1();
            static const int lamp[] = {1, 4, 2, 3, 4};
            CHECK(out.relay_a == (r.ses == C));
            CHECK(out.offer_a_da == r.offer);
            CHECK(out.lamp_a == (in.car_a == 0 ? 0 : lamp[r.ses]));
            /* 목적 그 자체: 집 한도, 케이블, 6A (CHG-P6, P7, P9) */
            if (out.relay_a) {
                CHECK(out.offer_a_da >= 60 && out.offer_a_da <= in.cable_a_da);
                if (in.home_load_da >= 0 && in.home_load_da <= 1000)
                    CHECK(out.offer_a_da + in.home_load_da
                          <= (in.home_limit_da < 100 ? 200 : in.home_limit_da));
            }
        }
    }
    printf("model coverage: rest %d, long %d, overcut %d, sensor-out %d\n",
           seen_rest, seen_long, seen_over, seen_bad);
    CHECK(seen_rest && seen_long && seen_over && seen_bad);
}
/* ---- 두 커넥터 ---- */
#define TWO(oa, la, ob, lb) do { step1(); \
    CHECK(out.offer_a_da == (oa)); CHECK(out.relay_a == ((oa) > 0)); CHECK(out.lamp_a == (la)); \
    CHECK(out.offer_b_da == (ob)); CHECK(out.relay_b == ((ob) > 0)); CHECK(out.lamp_b == (lb)); \
    in.start_btn_a = in.start_btn_b = 0; } while (0)

/* 두 차가 꽂혀 있고 A만 충전 중 */
static void a_alone(int limit, int load)
{
    init(); in.cable_a_da = in.cable_b_da = 320; in.home_limit_da = limit; in.home_load_da = load;
    in.car_a = in.car_b = 2;
    TWO(0, 1, 0, 1); in.start_btn_a = 1; step1(); in.start_btn_a = 0;
}
/* 둘 다 충전 중. 전류는 room의 절반 */
static void both(int limit, int load)
{
    a_alone(limit, load); in.start_btn_b = 1;
    REP(11) { step1(); in.start_btn_b = 0; }
    int half = lo((limit - load) / 2, lo(in.cable_a_da, in.cable_b_da));
    CHECK(out.relay_a && out.relay_b && out.offer_a_da == half && out.offer_b_da == half);
}
static void t_join(void)
{
    for (int m = 0; m <= 80; m += 80) { /* A가 실제로 줄였는지는 보지 않는다 */
        a_alone(400, 320); EXPECT(80, 2); in.meas_a_da = m; in.start_btn_b = 1;
        REP(10) TWO(40, 2, 0, 4);
        REP(20) TWO(40, 2, 40, 2);
    }
    a_alone(400, 0); in.start_btn_b = 1; REP(10) TWO(200, 2, 0, 4); TWO(200, 2, 200, 2);
    /* 낮출 필요가 없어도 1초 */
    a_alone(1000, 0); in.start_btn_b = 1; REP(10) TWO(320, 2, 0, 4); TWO(320, 2, 320, 2);
    /* 기다리는 중: 상대 정지, 자기 정지, 자기 취소 아님(다시 누름), 준비 안 됨, 여유 없음, 뽑힘, 다 참 */
    a_alone(400, 320); in.start_btn_b = 1; REP(5) TWO(40, 2, 0, 4);
    in.stop_btn_a = 1; TWO(0, 1, 80, 2);
    a_alone(400, 320); in.start_btn_b = 1; REP(5) TWO(40, 2, 0, 4);
    in.stop_btn_b = 1; TWO(41, 2, 0, 1); in.stop_btn_b = 0; REP(50) step1(); TWO(80, 2, 0, 1);
    a_alone(400, 320); in.start_btn_b = 1; REP(5) TWO(40, 2, 0, 4);
    in.start_btn_b = 1; REP(5) TWO(40, 2, 0, 4); TWO(40, 2, 40, 2);
    a_alone(400, 320); in.start_btn_b = 1; REP(5) TWO(40, 2, 0, 4);
    in.car_b = 1; TWO(41, 2, 0, 4); REP(10000) step1(); TWO(80, 2, 0, 4);
    in.car_b = 2; REP(10) TWO(40, 2, 0, 4); TWO(40, 2, 40, 2);
    a_alone(400, 320); in.start_btn_b = 1; REP(5) TWO(40, 2, 0, 4);
    in.home_load_da = 341; TWO(0, 4, 0, 4);
    a_alone(400, 320); in.start_btn_b = 1; REP(5) TWO(40, 2, 0, 4); in.car_b = 0; TWO(41, 2, 0, 0);
    a_alone(400, 320); in.start_btn_b = 1; REP(5) TWO(40, 2, 0, 4); in.car_b = 3; TWO(41, 2, 0, 3);
    /* 같은 주기에 함께 시작하면 실제 A가 먼저 (t_report_order) */
    init(); in.cable_a_da = in.cable_b_da = 320; in.home_limit_da = 400; in.car_a = in.car_b = 2;
    TWO(0, 1, 0, 1); in.start_btn_a = in.start_btn_b = 1; TWO(on_b ? 0 : 320, on_b ? 4 : 2, on_b ? 320 : 0, on_b ? 2 : 4);
    /* 오르는 중에 붙으면 같은 값에서 함께 오른다 */
    a_alone(400, 330); in.home_load_da = 0; for (int k = 1; k <= 30; k++) TWO(70 + k, 2, 0, 1);
    in.start_btn_b = 1; for (int k = 1; k <= 10; k++) TWO(100 + k, 2, 0, 4);
    for (int k = 11; k <= 100; k++) TWO(100 + k, 2, 100 + k, 2);
    TWO(200, 2, 200, 2);
}
static void t_split(void)
{
    both(400, 0); in.home_load_da = 99; TWO(150, 2, 150, 2);
    in.home_load_da = 0; TWO(151, 2, 151, 2);
    both(400, 0); in.home_load_da = 290; TWO(55, 2, 55, 2);
    in.home_load_da = 340; TWO(30, 2, 30, 2); in.home_load_da = 341; TWO(0, 4, 0, 4);
    in.home_load_da = 340; REP(99) TWO(0, 4, 0, 4);
    REP(101) step1(); TWO(30, 2, 30, 2);
    /* 한쪽이 끝나면 남은 쪽이 조금씩 오른다 */
    both(400, 0); in.car_b = 3; for (int k = 1; k <= 120; k++) TWO(200 + k, 2, 0, 3);
    TWO(320, 2, 0, 3);
    both(400, 320); in.stop_btn_b = 1; for (int k = 1; k <= 40; k++) TWO(40 + k, 2, 0, 1);
    REP(5) TWO(80, 2, 0, 1);
    both(400, 320); in.home_load_da = 0; TWO(41, 2, 41, 2); TWO(42, 2, 42, 2);
    /* 케이블이 다르면 작은 쪽. 상대가 끝나면 실제로 내주던 값부터 오른다 */
    both(600, 0); in.cable_b_da = 160; REP(5) TWO(160, 2, 160, 2);
    in.car_b = 0; TWO(161, 2, 0, 0); TWO(162, 2, 0, 0);
    /* 과전류는 커넥터마다 */
    both(400, 320); in.meas_a_da = 51; in.meas_b_da = 50; TWO(0, 1, 41, 2);
    /* 실제 합이 한도 안이면 5초 */
    both(400, 320); in.meas_a_da = 51; in.meas_b_da = 29; REP(50) TWO(40, 2, 40, 2);
    TWO(0, 1, 41, 2);
    /* 6A보다 낮게 받는 차라고 따로 봐주지 않는다 (D-105) */
    both(400, 320); in.meas_a_da = in.meas_b_da = 40; TWO(40, 2, 40, 2);
    in.meas_a_da = in.meas_b_da = 60; REP(5) TWO(0, 1, 0, 1);
    /* 차가 준비 안 됨으로 바뀌면 그 차만 끝 */
    both(400, 320); in.car_a = 1; TWO(0, 1, 41, 2); in.car_a = 2; TWO(0, 1, 42, 2);
}
static void t_two_sensor(void)
{
    /* 상대가 충전 중이면 마지막 정상값으로 붙는다. 60초를 넘으면 함께 쉰다 */
    a_alone(400, 100); in.home_load_da = -1; REP(99) step1();
    in.start_btn_b = 1; REP(10) TWO(150, 2, 0, 4); REP(491) TWO(150, 2, 150, 2);
    TWO(0, 4, 0, 4);
    in.start_btn_a = 1; TWO(0, 1, 0, 4); TWO(0, 1, 0, 4);
    in.start_btn_a = 1; TWO(0, 4, 0, 4);  /* 아무도 충전하지 않으면 새로 시작하지 않는다 */
    /* 쉬던 차의 10초는 센서가 이상한 동안 세지 않는다 */
    in.home_load_da = 100; REP(99) TWO(0, 4, 0, 4);
    in.home_load_da = -1; TWO(0, 4, 0, 4);
    in.home_load_da = 100; REP(99) TWO(0, 4, 0, 4);
    REP(101) step1(); TWO(150, 2, 150, 2);
}
/* A는 세 번째 쉼, B는 첫 번째 쉼 */
static void t_two_rest(void)
{
    both(400, 200); in.stop_btn_b = 1; step1(); in.stop_btn_b = 0;
    REP(2) {
        in.home_load_da = 400; TWO(0, 4, 0, 1); in.home_load_da = 200;
        for (int k = 0; k < 99; k++) TWO(0, 4, 0, 1);
        TWO(200, 2, 0, 1);
    }
    in.start_btn_b = 1; REP(10) TWO(100, 2, 0, 4); TWO(100, 2, 100, 2);
    in.home_load_da = 400; TWO(0, 4, 0, 4); in.home_load_da = 200;
    REP(99) TWO(0, 4, 0, 4);
    REP(2900) TWO(0, 4, 200, 2);          /* B 먼저. A는 5분을 채움 */
    REP(10) TWO(0, 4, 100, 2);            /* 3000주기째부터 1초 */
    TWO(100, 2, 100, 2);
    /* A가 5분을 채우는 중에도 B는 시작을 누르면 바로 */
    in.stop_btn_b = 1; TWO(101, 2, 0, 1); in.stop_btn_b = 0;
    in.home_load_da = 400; TWO(0, 4, 0, 1); in.home_load_da = 340; REP(5) TWO(0, 4, 0, 1);
    in.start_btn_b = 1; TWO(0, 4, 60, 2);
    /* 함께 쉬다가 A만 취소하면 B는 혼자 이어 감 */
    both(400, 200); in.home_load_da = 400; TWO(0, 4, 0, 4); in.start_btn_a = 1; TWO(0, 1, 0, 4);
    in.home_load_da = 340; REP(99) TWO(0, 1, 0, 4); TWO(0, 1, 60, 2);
}
/* bugs/3.md 1, 2: 겹칠 때는 실제 A가 먼저라 on_b=0으로만 돌린다 */
static void rest_together(int long_a)
{
    init(); in.cable_a_da = in.cable_b_da = 320; in.home_limit_da = 400; in.car_a = in.car_b = 2;
    if (long_a) {
        in.home_load_da = 100; step1(); in.start_btn_a = 1; TWO(300, 2, 0, 1);
        REP(2) { in.home_load_da = 400; TWO(0, 4, 0, 1); in.home_load_da = 100;
            for (int k = 0; k < 100; k++) step1(); CHECK(out.relay_a); }
        in.start_btn_b = 1; REP(11) TWO(150, 2, out.relay_b ? 150 : out.offer_b_da, out.lamp_b);
    } else {
        in.home_load_da = 100; TWO(0, 1, 0, 1); in.start_btn_b = 1; TWO(0, 1, 300, 2);
        in.start_btn_a = 1; REP(10) TWO(0, 4, 150, 2); TWO(150, 2, 150, 2);
    }
    in.home_load_da = 400; TWO(0, 4, 0, 4); REP(50) TWO(0, 4, 0, 4);
    in.home_load_da = 100; REP(99) TWO(0, 4, 0, 4);
}
static void t_report_order(void)
{
    /* 1: B, A 순서로 시작했어도 A 먼저, 10초 뒤 B. 마지막 1초는 A를 낮추고 기다림 */
    rest_together(0); REP(90) TWO(300, 2, 0, 4); REP(10) TWO(150, 2, 0, 4); REP(5) TWO(150, 2, 150, 2);
    /* 그사이 A가 끝나면 B는 바로 */
    rest_together(0); REP(20) TWO(300, 2, 0, 4); in.car_a = 3; TWO(0, 3, 300, 2);
    /* 그사이 B의 취소, 정지, 다시 모자람 */
    rest_together(0); REP(20) TWO(300, 2, 0, 4); in.start_btn_b = 1; REP(200) TWO(300, 2, 0, 1);
    rest_together(0); REP(20) TWO(300, 2, 0, 4); in.stop_btn_b = 1; TWO(300, 2, 0, 1);
    rest_together(0); REP(20) TWO(300, 2, 0, 4); in.home_load_da = 400; TWO(0, 4, 0, 4);
    in.home_load_da = 100; REP(99) TWO(0, 4, 0, 4); REP(90) TWO(300, 2, 0, 4);
    REP(10) TWO(150, 2, 0, 4); TWO(150, 2, 150, 2);
    /* A의 차가 준비 안 됐거나 5분을 채우는 중이면 B가 혼자 바로 */
    rest_together(0); in.car_a = 1; TWO(0, 4, 300, 2);
    in.car_a = 2; REP(10) TWO(0, 4, 150, 2); TWO(150, 2, 150, 2);
    rest_together(1); REP(500) TWO(0, 4, 300, 2);
    /* 2: 두 시작을 함께 */
    for (int c = 0; c < 6; c++) {
        init(); in.cable_a_da = in.cable_b_da = 320; in.home_limit_da = 400; in.car_a = in.car_b = 2;
        TWO(0, 1, 0, 1); in.start_btn_a = in.start_btn_b = 1;
        REP(100) TWO(320, 2, 0, 4);
        if (c == 0) { REP(190) TWO(320, 2, 0, 4); REP(10) TWO(200, 2, 0, 4); TWO(200, 2, 200, 2); }
        if (c == 1) { in.stop_btn_a = 1; TWO(0, 1, 320, 2); }
        if (c == 2) { in.stop_btn_b = 1; TWO(320, 2, 0, 1); in.stop_btn_b = 0; REP(400) TWO(320, 2, 0, 1); }
        if (c == 3) { in.start_btn_b = 1; REP(190) TWO(320, 2, 0, 4); REP(10) step1(); TWO(200, 2, 200, 2); }
        if (c == 4) { in.car_b = 1; REP(50) TWO(320, 2, 0, 4); in.car_b = 2; REP(140) TWO(320, 2, 0, 4);
            REP(10) TWO(200, 2, 0, 4); TWO(200, 2, 200, 2); } /* 30초는 그대로 */
        if (c == 5) { in.home_load_da = 400; TWO(0, 4, 0, 4); in.home_load_da = 0;
            for (int k = 0; k < 99; k++) TWO(0, 4, 0, 4);
            TWO(320, 2, 0, 4); }
    }
    /* 누른 때는 다르고 두 차가 우연히 같은 주기에 준비되면 지금까지처럼 함께 */
    init(); in.cable_a_da = in.cable_b_da = 320; in.home_limit_da = 400; in.car_a = in.car_b = 1;
    TWO(0, 1, 0, 1); in.start_btn_a = 1; TWO(0, 4, 0, 1); in.start_btn_b = 1; TWO(0, 4, 0, 4);
    in.car_a = in.car_b = 2; TWO(200, 2, 200, 2);
    /* 한 주기라도 다르면 지금까지처럼 1초 */
    init(); in.cable_a_da = in.cable_b_da = 320; in.home_limit_da = 400; in.car_a = in.car_b = 2;
    TWO(0, 1, 0, 1); in.start_btn_b = 1; TWO(0, 1, 320, 2);
    in.start_btn_a = 1; REP(10) TWO(0, 4, 200, 2); TWO(200, 2, 200, 2);
}
/* bugs/3.md 3, 4: 어느 커넥터에서나 같다 */
static void t_report_over(void)
{
    both(400, 0); in.meas_a_da = in.meas_b_da = 200; REP(20) TWO(200, 2, 200, 2);
    in.meas_b_da = 250; TWO(201, 2, 0, 1); TWO(202, 2, 0, 1);
    /* A가 덜 써서 실제 합이 한도 안이면 5초 (D-133) */
    both(400, 0); in.meas_a_da = 50; in.meas_b_da = 250; REP(50) TWO(200, 2, 200, 2); TWO(201, 2, 0, 1);
    both(400, 0); in.meas_a_da = 200; in.meas_b_da = 210; REP(200) TWO(200, 2, 200, 2); in.meas_b_da = 211; TWO(201, 2, 0, 1);
    both(400, 0); in.meas_a_da = in.meas_b_da = 250; TWO(0, 1, 0, 1);
    /* 집 한도를 넘지 않는 초과는 5초 */
    both(600, 0); in.cable_a_da = in.cable_b_da = 160; REP(3) TWO(160, 2, 160, 2);
    in.meas_b_da = 250; REP(50) TWO(160, 2, 160, 2); TWO(160, 2, 0, 1);
    /* 줄이라고 한 전류를 따라오는 중이면 5초. B가 붙어도, 집에서 더 써도 */
    a_alone(400, 0); in.meas_a_da = 320; in.start_btn_b = 1;
    REP(10) TWO(200, 2, 0, 4); REP(41) TWO(200, 2, 200, 2); TWO(0, 1, 201, 2);
    both(400, 0); in.meas_a_da = in.meas_b_da = 200; step1();
    in.home_load_da = 200; REP(51) TWO(100, 2, 100, 2); TWO(0, 1, 0, 1);
    /* 따라 줄인 뒤 다시 넘기면 바로 */
    both(400, 0); in.meas_a_da = 100; in.meas_b_da = 200; step1(); in.home_load_da = 200; REP(20) TWO(100, 2, 100, 2);
    in.meas_b_da = 100; TWO(100, 2, 100, 2); in.meas_b_da = 200; TWO(101, 2, 0, 1);
}
static void refill(void)          /* A는 다 찼고 B가 혼자 충전 중, A의 차가 다시 요구함 */
{
    both(400, 0); in.car_a = 3; REP(200) step1(); TWO(0, 3, 320, 2);
    in.car_a = 2; REP(20) TWO(0, 1, 320, 2);
}
static void t_report_refill(void)
{
    refill(); in.start_btn_a = 1; REP(5990) TWO(0, 4, 320, 2);
    REP(10) TWO(0, 4, 200, 2); REP(5) TWO(200, 2, 200, 2);
    /* 한 번 다시 충전한 뒤에는 보통 때와 같다 */
    in.stop_btn_a = 1; step1(); in.stop_btn_a = 0; step1(); in.start_btn_a = 1;
    REP(10) TWO(0, 4, 200, 2); TWO(200, 2, 200, 2);
    /* B가 끝나면 바로 */
    refill(); in.start_btn_a = 1; REP(1000) TWO(0, 4, 320, 2); in.car_b = 3; TWO(320, 2, 0, 3);
    /* 정지로 취소하고 다시 누르면 처음부터 10분 */
    refill(); in.start_btn_a = 1; REP(1000) TWO(0, 4, 320, 2); in.stop_btn_a = 1; TWO(0, 1, 320, 2);
    in.stop_btn_a = 0; TWO(0, 1, 320, 2); in.start_btn_a = 1; REP(5990) TWO(0, 4, 320, 2);
    /* 기다리는 중에 다시 눌러도 늘거나 취소되지 않음 */
    refill(); in.start_btn_a = 1; REP(1000) TWO(0, 4, 320, 2); in.start_btn_a = 1;
    REP(4990) TWO(0, 4, 320, 2); REP(10) TWO(0, 4, 200, 2); TWO(200, 2, 200, 2);
    /* 함께 쉬어도 B가 먼저 잇고, A는 누른 때부터 10분 */
    refill(); in.start_btn_a = 1; REP(1000) TWO(0, 4, 320, 2); in.home_load_da = 400; TWO(0, 4, 0, 4);
    in.home_load_da = 0; REP(99) TWO(0, 4, 0, 4); REP(4890) TWO(0, 4, 320, 2);
    REP(10) TWO(0, 4, 200, 2); TWO(200, 2, 200, 2);
    /* 차를 바꿔 꽂으면 보통 때와 같다. B가 충전 중이 아니면 바로 */
    refill(); in.car_a = 0; TWO(0, 0, 320, 2); in.car_a = 2; TWO(0, 1, 320, 2); in.start_btn_a = 1;
    REP(10) TWO(0, 4, 200, 2); TWO(200, 2, 200, 2);
    refill(); in.car_b = 3; TWO(0, 1, 0, 3); in.start_btn_a = 1; TWO(320, 2, 0, 3);
    /* 준비 안 된 동안 눌러도 누른 때부터 10분 */
    refill(); in.car_a = 1; TWO(0, 1, 320, 2); in.start_btn_a = 1; REP(100) TWO(0, 4, 320, 2);
    in.car_a = 2; REP(5890) TWO(0, 4, 320, 2); REP(10) TWO(0, 4, 200, 2); TWO(200, 2, 200, 2);
    /* 준비 안 된 차로 거듭 누르면 차례는 그대로 줄고, 다 줄어든 주기에 누른 시작은 새로 10분을 센다 */
    refill(); in.car_a = 1; TWO(0, 1, 320, 2);
    for (int k = 0; k <= 6000; k++) { in.start_btn_a = k % 500 == 0; TWO(0, 4, 320, 2); }
    in.car_a = 2; REP(5989) { TWO(0, 4, 320, 2); } REP(10) { TWO(0, 4, 200, 2); } TWO(200, 2, 200, 2);
}
/* 신고로 바뀐 순서와 관계없이 늘 지켜야 하는 것 */
static void t_two_random(void)
{
    srand(3);
    REP(200) {
        init(); in.cable_a_da = in.cable_b_da = 320; in.home_limit_da = 400; in.car_a = in.car_b = 2;
        ctrl_out_t p = {.lamp_a = 1, .lamp_b = 1};
        for (int k = 0; k < 10000; k++) {
            if (rand() % 1500 == 0) in.car_a = rand() % 4;
            if (rand() % 1500 == 0) in.car_b = rand() % 4;
            if (rand() % 40 == 0) in.start_btn_a ^= 1;
            if (rand() % 40 == 0) in.start_btn_b = rand() % 3 ? in.start_btn_a : !in.start_btn_b;
            in.stop_btn_a = rand() % 1500 == 0;
            in.stop_btn_b = !in.stop_btn_a && rand() % 1500 == 0; /* 댈 수 있는 카드는 하나 */
            if (rand() % 1000 == 0) in.cable_a_da = 60 + rand() % 261;
            if (rand() % 1000 == 0) in.cable_b_da = 60 + rand() % 261;
            if (rand() % 300 == 0) in.home_load_da = rand() % 420;
            in.meas_a_da = p.offer_a_da + (rand() % 2000 ? 0 : 60);
            in.meas_b_da = p.offer_b_da + (rand() % 2000 ? 0 : 60);
            step1();
            CHECK(!(in.stop_btn_a && out.relay_a) && !(in.stop_btn_b && out.relay_b));
            CHECK((in.car_a == 2 || !out.relay_a) && (in.car_b == 2 || !out.relay_b));
            CHECK(out.offer_a_da <= in.cable_a_da && out.offer_b_da <= in.cable_b_da);
            CHECK(out.relay_a == (out.lamp_a == 2) && out.relay_b == (out.lamp_b == 2));
            if (out.relay_a || out.relay_b)
                CHECK(out.offer_a_da + out.offer_b_da + in.home_load_da <= in.home_limit_da);
            if (out.relay_a && out.relay_b) CHECK(out.offer_a_da == out.offer_b_da && out.offer_a_da >= 30);
            if (p.relay_a && !out.relay_a && in.car_a == 2 && !in.stop_btn_a
                && in.meas_a_da <= p.offer_a_da + 10)
                CHECK(in.home_limit_da - in.home_load_da < 60); /* 다른 까닭 없이는 안 끊김 */
            p = out;
        }
    }
}
/* ---- 예약 ---- */
/* 예약 23시~7시, 한도 40A, 케이블 32A, 상대 커넥터는 비어 있음 */
static void sched(int clock)
{
    init(); in.cable_a_da = in.cable_b_da = 320; in.home_limit_da = 400;
    in.sched_on_a = 1; in.sched_start_a_min = 1380; in.sched_end_a_min = 420;
    in.clock_min = clock;
}
#define AT(t) (in.clock_min = (t))
static void t_sched(void)
{
    /* 시각이 되면 버튼 없이 바로, 끝 시각에 바로 끊고 다음 날 다시. 이틀을 1분씩 */
    sched(720); in.home_load_da = 100;
    for (int m = 0; m < 2880; m++) {
        AT((720 + m) % 1440);
        const int inside = in.clock_min >= 1380 || in.clock_min < 420;
        REP(3) { STEPO(2, inside ? 300 : 0, inside ? 2 : 4); }
    }
    /* 시간 밖의 시작은 충전도 기억도 하지 않는다 */
    sched(720); STEPO(2, 0, 4); PRESS(2); EXPECT(0, 4); STEPO(2, 0, 4);
    /* 시간 밖에서 시작을 누른 채 정지를 떼도 충전하지 않는다. 새로 누른 것이라 건너뛰기는 지운다 (D-143) */
    sched(720); in.car_a = 2; in.start_btn_a = in.stop_btn_a = 1; step1(); EXPECT(0, 1);
    in.stop_btn_a = 0; step1(); EXPECT(0, 4);
    /* 버튼으로 시작한 것도 끝 시각에 끊는다. 충전 중 예약을 켜면 시간 밖은 바로 끊긴다 */
    sched(500); in.sched_on_a = 0; STEPO(2, 0, 1); PRESS(2); EXPECT(320, 2);
    in.sched_on_a = 1; STEPO(2, 0, 4);
    /* 예약으로 충전 중 예약을 끄면 이어 간다 */
    sched(1380); STEPO(2, 320, 2); in.sched_on_a = 0; AT(420); STEPO(2, 320, 2);
    /* 같은 날 안의 예약과 경계, 두 시각이 같은 예약 */
    sched(599); in.sched_start_a_min = 600; in.sched_end_a_min = 700; STEPO(2, 0, 4);
    AT(600); STEPO(2, 320, 2); AT(699); STEPO(2, 320, 2); AT(700); STEPO(2, 0, 4);
    sched(1380); in.sched_end_a_min = 1380; STEPO(2, 0, 1); PRESS(2); EXPECT(0, 1);
    /* 표시: 준비 안 됨, 다 참, 없음 */
    sched(720); STEPO(1, 0, 4); STEPO(3, 0, 3); STEPO(0, 0, 0);
    /* 전원이 예약 시간에 들어오거나 예약 시간에 꽂아도 바로 */
    sched(120); STEPO(2, 320, 2);
    sched(120); STEPO(0, 0, 0); STEPO(2, 320, 2);
    /* 시작 시각에 차가 준비 안 됐으면 예약 시간이 끝날 때까지 기다린다 */
    sched(1380); REP(10000) { STEPO(1, 0, 4); } STEPO(2, 320, 2);
}
static void t_sched_skip(void)
{
    /* 예약 시간에 정지하면 그 밤은 저절로 시작하지 않고, 시작은 받고, 다음 날은 다시 저절로 */
    sched(1380); STEPO(2, 320, 2); AT(120); in.stop_btn_a = 1; step1(); EXPECT(0, 1);
    in.stop_btn_a = 0; REP(1000) { STEPO(2, 0, 1); }
    PRESS(2); EXPECT(320, 2); STEPO(2, 320, 2); AT(420); STEPO(2, 0, 4); AT(1380); STEPO(2, 320, 2);
    /* 기다리는 동안 정지하면 다가오는 한 번만 건너뛴다 */
    sched(1200); STEPO(2, 0, 4); in.stop_btn_a = 1; step1(); EXPECT(0, 1);
    in.stop_btn_a = 0; STEPO(2, 0, 1); AT(1380); REP(700) { STEPO(2, 0, 1); } AT(419); STEPO(2, 0, 1);
    AT(420); STEPO(2, 0, 4); AT(1379); STEPO(2, 0, 4); AT(1380); STEPO(2, 320, 2);
    /* 건너뛰기로 한 뒤 뽑았다 꽂거나 예약을 껐다 켜면 지워진다 */
    sched(1200); in.stop_btn_a = 1; in.car_a = 2; step1(); STEPO(0, 0, 0); STEPO(2, 0, 4);
    AT(1380); STEPO(2, 320, 2);
    sched(120); in.stop_btn_a = 1; in.car_a = 2; step1(); STEPO(2, 0, 1);
    in.sched_on_a = 0; STEPO(2, 0, 1); in.sched_on_a = 1; STEPO(2, 320, 2);
    /* 차가 요구를 거두거나 다 차면 그 밤은 끝. 다음 날은 다시 */
    for (int c = 1; c <= 3; c += 2) {
        sched(1380); STEPO(2, 320, 2); STEPO(c, 0, c); REP(700) { STEPO(2, 0, 1); }
        AT(420); STEPO(2, 0, 4); AT(1380); STEPO(2, 320, 2);
    }
    /* 과전류로 끊겨도 같다 */
    sched(1380); STEPO(2, 320, 2); in.meas_a_da = 331; REP(50) { STEPO(2, 320, 2); }
    STEPO(2, 0, 1); in.meas_a_da = 0; REP(700) { STEPO(2, 0, 1); }
    /* 쉬는 중에 누르면 취소, 한 번 더 누르면 충전 */
    sched(1380); in.home_load_da = 350; REP(5) { STEPO(2, 0, 4); } PRESS(2); EXPECT(0, 1);
    in.home_load_da = 0; REP(700) { STEPO(2, 0, 1); } PRESS(2); EXPECT(320, 2);
}
/* 요청 4 뒤의 신고 1: 예약 시각을 기다리던 차의 예약을 끄면 버튼 없이 바로 충전한다 */
static void t_sched_off(void)
{
    sched(720); REP(5) { STEPO(2, 0, 4); } in.sched_on_a = 0; REP(700) { STEPO(2, 320, 2); }
    /* 보통 충전과 같다: 정지하면 끝, 예약을 다시 켜면 끊고, 또 끄면 또 충전 */
    in.stop_btn_a = 1; step1(); EXPECT(0, 1); STEPO(2, 0, 1); REP(50) { STEPO(2, 0, 1); }
    in.sched_on_a = 1; STEPO(2, 0, 4); in.sched_on_a = 0; STEPO(2, 320, 2);
    in.sched_on_a = 1; STEPO(2, 0, 4); in.sched_on_a = 0; STEPO(2, 320, 2);
    /* 끝 시각에 끊겨 다음 예약을 기다리던 차도 */
    sched(419); STEPO(2, 320, 2); AT(420); STEPO(2, 0, 4); in.sched_on_a = 0; STEPO(2, 320, 2);
    /* 기다리던 것이 아니면 그대로: 건너뛰기로 함, 예약 시간이 없음, 다 참, 정지를 누르고 있음 */
    sched(720); in.car_a = 2; in.stop_btn_a = 1; step1(); STEPO(2, 0, 1);
    in.sched_on_a = 0; REP(50) { STEPO(2, 0, 1); }
    sched(720); in.sched_end_a_min = 1380; STEPO(2, 0, 1); in.sched_on_a = 0; REP(50) { STEPO(2, 0, 1); }
    sched(720); STEPO(3, 0, 3); in.sched_on_a = 0; STEPO(3, 0, 3); REP(50) { STEPO(2, 0, 1); }
    sched(720); STEPO(2, 0, 4); in.sched_on_a = 0; in.stop_btn_a = 1; step1(); EXPECT(0, 1);
    REP(50) { STEPO(2, 0, 1); }
    /* 바로 충전할 수 없으면 시작을 누른 때와 같다: 여유 없음, 준비 안 됨 60초, 옆 차 충전 중 1초 */
    sched(720); in.home_load_da = 341; STEPO(2, 0, 4); in.sched_on_a = 0; REP(50) { STEPO(2, 0, 4); }
    in.home_load_da = 200; REP(99) { STEPO(2, 0, 4); } STEPO(2, 200, 2);
    sched(720); STEPO(1, 0, 4); in.sched_on_a = 0; REP(601) { STEPO(1, 0, 4); } STEPO(1, 0, 1);
    sched(720); in.car_a = in.car_b = 2; TWO(0, 4, 0, 1); in.start_btn_b = 1; TWO(0, 4, 320, 2);
    in.sched_on_a = 0; REP(10) { TWO(0, 4, 200, 2); } TWO(200, 2, 200, 2);
}
static void t_sched_10min(void)
{
    /* 집 한도가 먼저. 여유가 10초 이어지면 시작한다. 센서 이상도 같다 */
    sched(1379); in.home_load_da = 400; STEPO(2, 0, 4); AT(1380); REP(5800) { STEPO(2, 0, 4); }
    in.home_load_da = 200; REP(99) { STEPO(2, 0, 4); } STEPO(2, 200, 2);
    sched(1379); in.home_load_da = -1; STEPO(2, 0, 4); AT(1380); REP(100) { STEPO(2, 0, 4); }
    in.home_load_da = 0; REP(99) { STEPO(2, 0, 4); } STEPO(2, 320, 2);
    /* 쉬다가 끝 시각이 되면 그만둔다 */
    sched(1380); in.home_load_da = 400; STEPO(2, 0, 4); AT(420); STEPO(2, 0, 4);
    in.home_load_da = 0; REP(300) { STEPO(2, 0, 4); }
    /* 옆 차가 보통으로 충전 중이면 1초 뒤 */
    sched(1379); in.car_a = in.car_b = 2; TWO(0, 4, 0, 1); in.start_btn_b = 1; TWO(0, 4, 320, 2);
    AT(1380); REP(10) { TWO(0, 4, 200, 2); } TWO(200, 2, 200, 2);
    AT(420); TWO(0, 4, 201, 2);  /* 끝 시각에는 예약을 켠 쪽만 끊긴다 */
    /* 다 찼던 차가 꽂힌 채 시작 시각이 되면 충전 중인 옆 차에 10분 뒤 */
    sched(720); in.car_b = 2; STEPO(3, 0, 3); in.start_btn_b = 1; TWO(0, 3, 320, 2);
    in.car_a = 2; TWO(0, 4, 320, 2); AT(1380);
    REP(5990) { TWO(0, 4, 320, 2); } REP(10) { TWO(0, 4, 200, 2); } TWO(200, 2, 200, 2);
}
/* 겹칠 때는 실제 A가 먼저라 on_b=0으로만 돌린다 */
static void t_turns(void)
{
    /* 두 예약의 시작 시각이 같으면 A가 바로, B는 30초 뒤 */
    sched(1379); in.sched_on_b = 1; in.sched_start_b_min = 1380; in.sched_end_b_min = 420;
    in.car_a = in.car_b = 2; TWO(0, 4, 0, 4); AT(1380);
    REP(290) { TWO(320, 2, 0, 4); } REP(10) { TWO(200, 2, 0, 4); } TWO(200, 2, 200, 2);
    AT(420); TWO(0, 4, 0, 4);
    /* 함께 쉬던 둘: 12A 이상이면 A 먼저, 작으면 둘 다 바로 */
    static const int room[] = { 60, 119, 120 };
    for (int i = 0; i < 3; i++) {
        both(400, 0); in.home_load_da = 400; TWO(0, 4, 0, 4); in.home_load_da = 400 - room[i];
        REP(99) { TWO(0, 4, 0, 4); }
        if (room[i] < 120) { TWO(room[i] / 2, 2, room[i] / 2, 2); }
        else { REP(90) { TWO(120, 2, 0, 4); } REP(10) { TWO(60, 2, 0, 4); } TWO(60, 2, 60, 2); }
    }
    /* 30초를 기다리던 중에 함께 쉬었어도 조금만 남으면 둘 다 바로 */
    init(); in.cable_a_da = in.cable_b_da = 320; in.home_limit_da = 400; in.car_a = in.car_b = 2;
    TWO(0, 1, 0, 1); in.start_btn_a = in.start_btn_b = 1; REP(20) { TWO(320, 2, 0, 4); }
    in.home_load_da = 400; TWO(0, 4, 0, 4); in.home_load_da = 340; REP(99) { TWO(0, 4, 0, 4); }
    TWO(30, 2, 30, 2);
}
/* ---- 카드와 잠금 (요청 5) ---- 여기부터는 carded=0, 카드를 실제로 댄다 */
/* 두 차, 한도 40A, 집 10A, 케이블 32A */
static void fresh(int car_a, int car_b)
{
    init(); in.cable_a_da = in.cable_b_da = 320; in.home_limit_da = 400; in.home_load_da = 100;
    in.car_a = car_a; in.car_b = car_b; step1();
}
static void run(int n) { while (n-- > 0) step1(); }
static void tap(int card) { in.card_id = card; step1(); in.card_id = 0; }  /* 한 주기 댄다 */
static void press_a(void) { in.start_btn_a = 1; step1(); in.start_btn_a = 0; }
static void press_b(void) { in.start_btn_b = 1; step1(); in.start_btn_b = 0; }
static void stop_a(void) { in.stop_btn_a = 1; step1(); in.stop_btn_a = 0; }
#define ST(relay, lamp, lock, user) do { CHECK(out.relay_a == (relay)); CHECK(out.lamp_a == (lamp)); \
    CHECK(out.lock_a == (lock)); CHECK(out.user_a == (user)); \
    CHECK((out.offer_a_da > 0) == (relay)); } while (0)
static void night(int clock)       /* 예약 23시~7시, 옆은 비어 있음 */
{
    fresh(0, 0); in.sched_on_a = 1; in.sched_start_a_min = 1380; in.sched_end_a_min = 420;
    in.clock_min = clock; in.car_a = 2; step1();
}
static void t_card_start(void)
{
    fresh(2, 0); ST(0, 1, 0, 0); press_a(); ST(0, 1, 0, 0); run(1);     /* 버튼만으로는 안 됨 */
    in.card_id = 5; run(5); in.card_id = 0; step1(); ST(0, 1, 0, 5); CHECK(out.user_b == 0);
    press_a(); ST(1, 2, 1, 5); run(1000); ST(1, 2, 1, 5);
    static const int bad[] = { 99, 51, 98 };
    for (int i = 0; i < 3; i++) {
        fresh(2, 0); tap(bad[i]); CHECK(out.card_msg == 2); press_a(); ST(0, 1, 0, 0);
    }
    fresh(2, 0); tap(50); press_a(); ST(1, 2, 1, 50);
    fresh(2, 0); in.start_btn_a = 1; run(3); tap(5); run(3); ST(0, 1, 0, 5);  /* 먼저 누른 시작 */
    in.start_btn_a = 0; step1(); press_a(); ST(1, 2, 1, 5);
    fresh(2, 0); in.card_id = 5; in.start_btn_a = 1; step1(); ST(1, 2, 1, 5); /* 같은 주기 */
    /* 전원이 들어올 때 이미 대고 있던 카드도 본다. 정전되면 잊는다 */
    init(); in.car_a = 2; in.card_id = 5; step1(); ST(0, 1, 0, 5);
    fresh(2, 0); tap(5); press_a(); ctrl_init(); step1(); ST(0, 1, 0, 0); press_a(); ST(0, 1, 0, 0);
}
static void t_card_10min(void)
{
    for (int sch = 0; sch < 2; sch++) {
        for (int late = 0; late < 2; late++) {
            fresh(2, 0); tap(5); run(5999 + late); ST(0, 1, 0, 5);
            press_a(); if (late) { ST(0, 1, 0, 0); } else { ST(1, 2, 1, 5); }
        }
        if (sch) { night(720); } else { fresh(2, 0); }
        tap(5); run(4999); tap(5); run(6000); ST(0, 1, 0, 5); step1(); ST(0, 1, 0, 0);
    }
    /* 카드만 댄 예약은 지워지고, 시작까지 누르면 남는다 */
    night(1200); tap(5); ST(0, 1, 0, 5); run(6001); AT(1380); run(10); ST(0, 1, 0, 0);
    night(1200); tap(5); press_a(); ST(0, 4, 0, 5); run(20000); ST(0, 4, 0, 5);
    AT(1380); step1(); ST(1, 2, 1, 5);
    night(1375); tap(5); run(3000); AT(1380); step1(); ST(1, 2, 1, 5); /* 10분 안에 시각이 됨 */
    night(1375); AT(1380); press_a(); run(100); ST(0, 1, 0, 0);        /* 카드 없는 차 */
    tap(5); ST(1, 2, 1, 5);                                            /* 예약 시간 안에 댐 */
    /* 받아 둔 카드도 10분 */
    for (int late = 0; late < 2; late++) {
        fresh(2, 2); tap(5); run(5999 + late); ST(0, 1, 0, 0); press_a();
        if (late) { ST(0, 1, 0, 0); } else { ST(1, 2, 1, 5); }
    }
    /* 충전 전에 취소된 요청의 카드는 그때부터 10분 */
    fresh(1, 0); tap(5); press_a(); ST(0, 4, 0, 5); run(601); ST(0, 1, 0, 5);
    run(5999); ST(0, 1, 0, 5); run(3); ST(0, 1, 0, 0);
}
static void t_card_stop(void)
{
    /* 남의 정지와 카드는 듣지 않는다 */
    static const int other[] = { 0, 6, 99 };
    for (int i = 0; i < 3; i++) {
        fresh(2, 0); tap(5); press_a(); in.card_id = other[i]; in.stop_btn_a = 1;
        REP(100) { step1(); ST(1, 2, 1, 5); }
    }
    /* 주인이 다시 대면 끊고 푼다 */
    fresh(2, 0); tap(5); press_a(); run(10); in.card_id = 5; step1(); ST(0, 1, 0, 0);
    CHECK(out.card_msg == 1); run(5); in.card_id = 0; step1(); press_a(); ST(0, 1, 0, 0);
    /* 댄 채 시작하고 계속 대고 있으면 그대로. 뗐다 대면 끊김 */
    fresh(2, 0); in.card_id = 5; step1(); press_a(); REP(100) { step1(); ST(1, 2, 1, 5); }
    in.card_id = 0; run(5); ST(1, 2, 1, 5); tap(5); ST(0, 1, 0, 0);
    /* 댄 채 정지: 끊기만 하고 잠금은 그대로. 시작만으로는 안 되고 한 번 풀고 다시 대야 함 */
    fresh(2, 0); in.card_id = 5; step1(); press_a(); stop_a(); ST(0, 4, 1, 5);
    run(3); press_a(); ST(0, 4, 1, 5); in.card_id = 0; step1(); press_a(); ST(0, 4, 1, 5);
    step1(); tap(5); ST(0, 1, 0, 0); step1(); tap(5); press_a(); ST(1, 2, 1, 5);
    /* 시작을 누른 채 정지를 떼도 같다 */
    fresh(2, 0); in.card_id = 5; step1(); press_a(); step1(); in.start_btn_a = 1; stop_a();
    ST(0, 4, 1, 5); run(5); ST(0, 4, 1, 5);
    /* 충전하기 전에 기다리는 동안의 정지는 누구나 */
    fresh(1, 0); tap(5); press_a(); ST(0, 4, 0, 5); stop_a(); ST(0, 1, 0, 5);
    fresh(2, 0); in.home_load_da = 400; tap(5); press_a(); ST(0, 4, 0, 5); stop_a(); ST(0, 1, 0, 5);
    in.home_load_da = 0; run(300); ST(0, 1, 0, 5);
    /* 충전하다 쉬는 중에도 누구나. 주인이 멈춘 것이 아니므로 시작만 눌러도 다시 충전 */
    fresh(2, 0); tap(5); press_a(); in.home_load_da = 400; step1(); ST(0, 4, 1, 5);
    stop_a(); ST(0, 4, 1, 5); in.home_load_da = 0; run(300); ST(0, 4, 1, 5); press_a(); ST(1, 2, 1, 5);
    /* 쉬는 중에 누른 시작은 지금처럼 취소 */
    in.home_load_da = 400; step1(); press_a(); in.home_load_da = 0; run(300); ST(0, 4, 1, 5);
    /* 쉬는 중에 주인이 대면 풀린다 */
    press_a(); in.home_load_da = 400; step1(); tap(5); ST(0, 1, 0, 0);
    /* 충전을 기다리는 중에 다시 댄 카드는 아무 일도 없다 */
    fresh(1, 0); tap(5); press_a(); step1(); tap(5); ST(0, 4, 0, 5); in.car_a = 2; step1(); ST(1, 2, 1, 5);
}
static void t_card_lock(void)
{
    /* 다 참: 완료 표시, 잠금 그대로. 다시 요구해도 잠긴 동안은 4 */
    fresh(2, 0); tap(5); press_a(); in.car_a = 3; run(9000); ST(0, 3, 1, 5); tap(99); ST(0, 3, 1, 5);
    in.car_a = 2; step1(); ST(0, 4, 1, 5); in.car_a = 1; step1(); ST(0, 4, 1, 5);
    in.car_a = 3; step1(); tap(5); ST(0, 3, 0, 0); in.car_a = 2; step1(); ST(0, 1, 0, 0);
    /* 잠긴 동안 댄 다른 카드는 받아 두었다가, 풀린 뒤 그 차가 카드를 기다리면 그 차 것 (D-171) */
    fresh(2, 0); tap(5); press_a(); tap(6); ST(1, 2, 1, 5); CHECK(out.card_msg == 1);
    step1(); tap(5); ST(0, 1, 0, 6); press_a(); ST(1, 2, 1, 6);
    /* 차가 요구를 멈춤, 과전류. 카드 없이 시작만 눌러도 다시 충전 */
    fresh(2, 0); tap(5); press_a(); in.car_a = 1; step1(); ST(0, 4, 1, 5); in.car_a = 2; run(7000);
    ST(0, 4, 1, 5); press_a(); ST(1, 2, 1, 5);
    in.meas_a_da = 400; run(51); ST(0, 4, 1, 5); in.meas_a_da = 0; run(100); ST(0, 4, 1, 5);
    /* 차 없음이면 바로 끊고 풀고 잊는다 */
    press_a(); ST(1, 2, 1, 5); in.car_a = 0; step1(); ST(0, 0, 0, 0);
    in.car_a = 2; step1(); press_a(); ST(0, 1, 0, 0);
    /* 한 번도 충전하지 않았으면 잠기지 않는다 */
    fresh(2, 0); in.home_load_da = 400; tap(5); press_a(); run(100); ST(0, 4, 0, 5);
}
static void t_card_pair(void)
{
    /* 둘 다 기다리면 시작을 누른 쪽. 한 장은 한 커넥터에만 */
    fresh(2, 2); tap(5); CHECK(out.user_a == 0 && out.user_b == 0 && out.card_msg == 1);
    press_b(); CHECK(out.user_b == 5 && out.relay_b && out.lock_b); ST(0, 1, 0, 0);
    press_a(); ST(0, 1, 0, 0);
    step1(); tap(5); CHECK(!out.relay_b && !out.lock_b && out.user_b == 0); ST(0, 1, 0, 0);
    /* 여러 장이면 마지막 것만 */
    fresh(2, 2); tap(5); step1(); tap(6); press_a(); ST(1, 2, 1, 6); press_b();
    CHECK(out.user_b == 0 && !out.relay_b);
    /* 한 대뿐이면 시작 전까지 바뀌고, 시작 뒤에는 그대로 */
    fresh(2, 0); tap(6); step1(); tap(5); ST(0, 1, 0, 5); press_a(); tap(7); ST(1, 2, 1, 5);
    /* 카드를 기다리는 다른 차가 있으면 나중 카드는 그 차 것 */
    fresh(2, 0); tap(5); in.car_b = 2; tap(6); ST(0, 1, 0, 5); CHECK(out.user_b == 6);
    step1(); tap(7); CHECK(out.user_a == 5 && out.user_b == 6 && out.card_msg == 2); /* 어느 쪽인지 모름 */
    press_a(); tap(7); CHECK(out.user_a == 5 && out.user_b == 7 && out.card_msg == 1);
    press_b(); run(10); CHECK(out.relay_a && out.relay_b && out.lock_a && out.lock_b);
    /* 둘 다 충전 중: 7은 쓰는 카드, 8은 거절, 5는 A만 멈춤 */
    tap(8); CHECK(out.card_msg == 2 && out.relay_a && out.relay_b);
    step1(); tap(5); ST(0, 1, 0, 0); CHECK(out.relay_b && out.lock_b && out.user_b == 7);
    /* 꽂기 전에 댄 카드는 꽂은 차 것 */
    fresh(0, 0); tap(5); CHECK(out.card_msg == 1); run(100); in.car_a = 2; step1(); ST(0, 1, 0, 5);
    press_a(); ST(1, 2, 1, 5);
    /* 두 차가 카드를 기다릴 때 예약 시각이 먼저 되면 그 커넥터 */
    fresh(2, 2); in.sched_on_a = 1; in.sched_start_a_min = 1380; in.sched_end_a_min = 420;
    AT(1375); tap(5); run(2999); ST(0, 1, 0, 0); AT(1380); step1(); ST(1, 2, 1, 5);
    CHECK(out.user_b == 0 && !out.relay_b);
}
static void t_card_night(void)
{
    /* 새벽에 주인이 대면 그 밤은 끝, 다음 밤은 카드와 버튼 없이 */
    night(1300); tap(5); press_a(); AT(1380); step1(); ST(1, 2, 1, 5); AT(120); run(10);
    tap(5); ST(0, 1, 0, 5); run(7000); ST(0, 1, 0, 5); press_a(); ST(0, 1, 0, 5); /* 시작만으로는 안 됨 */
    AT(420); step1(); ST(0, 4, 0, 5); AT(1380); step1(); ST(1, 2, 1, 5);
    /* 다시 대고 10분 안에 누른 시작은 받는다 */
    for (int late = 0; late < 2; late++) {
        AT(120); step1(); tap(5); ST(0, 1, 0, 5); step1(); tap(5); run(5999 + late); ST(0, 1, 0, 5);
        press_a(); if (late) { ST(0, 1, 0, 5); } else { ST(1, 2, 1, 5); }
    }
    /* 끝 시각에 끊겨도 잠긴 채. 아침에 대면 잠금만 풀리고 그 밤에 다시 */
    night(1380); tap(5); ST(1, 2, 1, 5); AT(420); step1(); ST(0, 4, 1, 5); AT(480); step1();
    tap(5); ST(0, 4, 0, 5); run(7000); AT(1380); step1(); ST(1, 2, 1, 5);
    /* 예약 시각을 기다릴 때의 정지는 누구나, 다가오는 한 번만 */
    night(1200); tap(5); press_a(); stop_a(); ST(0, 1, 0, 5); AT(1380); run(9000); ST(0, 1, 0, 5);
    AT(420); step1(); ST(0, 4, 0, 5); AT(1380); step1(); ST(1, 2, 1, 5);
    /* 건너뛰기로 한 뒤 시각 전에 다시 누르면 그날 밤 충전 */
    night(1200); tap(5); press_a(); stop_a(); AT(1300); step1(); press_a(); ST(0, 4, 0, 5);
    AT(1380); step1(); ST(1, 2, 1, 5);
    /* 신고 4-1: 카드를 댄 차만 */
    night(720); tap(5); press_a(); in.sched_on_a = 0; step1(); ST(1, 2, 1, 5);
    night(720); in.sched_on_a = 0; run(100); ST(0, 1, 0, 0);
    night(720); tap(5); press_a(); stop_a(); in.sched_on_a = 0; run(100); ST(0, 1, 0, 5);
    /* 다 찬 채 예약을 걸 수 있다 */
    night(720); in.car_a = 3; step1(); tap(5); press_a(); ST(0, 3, 0, 5); in.car_a = 2; step1();
    ST(0, 4, 0, 5); AT(1380); step1(); ST(1, 2, 1, 5);
    /* 뽑으면 예약용 인증도 지워진다 */
    night(720); tap(5); press_a(); in.car_a = 0; step1(); ST(0, 0, 0, 0); in.car_a = 2; AT(1380);
    run(10); ST(0, 1, 0, 0);
}
static void t_card_msg(void)
{
    for (int c = 5; c <= 99; c += 94) {
        const int m = c == 5 ? 1 : 2;
        fresh(2, 0); CHECK(out.card_msg == 0); tap(c); CHECK(out.card_msg == m);
        REP(29) { step1(); CHECK(out.card_msg == m); }
        step1(); CHECK(out.card_msg == 0);
        in.card_id = c; REP(100) { step1(); CHECK(out.card_msg == m); }
        in.card_id = 0; step1(); CHECK(out.card_msg == 0);
    }
}
/* 한 장으로 두 시작이 겹치면 실제 A이다. on_b=0으로만 돌린다 */
static void t_card_tie(void)
{
    fresh(2, 2); tap(5); in.start_btn_b = 1; press_a(); ST(1, 2, 1, 5); CHECK(out.user_b == 0);
}
/* ---- 고장과 과열 (요청 6) ---- */
#define FT(fault, reset) do { CHECK(out.fault_a == (fault)); CHECK(out.need_reset_a == (reset)); } while (0)
static void charge_a(int car_b)    /* 5번 카드로 A가 충전 중 */
{
    fresh(2, car_b); tap(5); press_a(); in.temp_a_dc = in.temp_b_dc = 250; run(1); ST(1, 2, 1, 5);
}
static void charge_ab(void)        /* 둘 다 200씩 */
{
    fresh(2, 2); in.home_load_da = 0; tap(5); press_a(); tap(6); press_b(); run(400);
    CHECK(out.offer_a_da == 200 && out.offer_b_da == 200);
}
static void leak(void) { in.leak_a = 1; step1(); in.leak_a = 0; }  /* 다음 step1이 0번째 */
static void reset(void) { in.reset_btn = 1; step1(); in.reset_btn = 0; }
static void three(void)            /* 누설 세 번 */
{
    charge_a(0);
    REP(2) { leak(); FT(1, 0); ST(0, 4, 0, 5); run(700); FT(0, 0); ST(1, 2, 1, 5); }
    leak(); FT(1, 1); ST(0, 4, 0, 5);
}
static void t_fault(void)
{
    charge_a(0); in.temp_a_dc = 900; run(1); FT(0, 0); ST(1, 2, 1, 5);
    in.temp_a_dc = 901; run(1); FT(2, 0); ST(0, 4, 0, 5);
    in.leak_a = 1; run(1); FT(1, 0); in.leak_a = 0; run(1); FT(2, 0);
    in.temp_a_dc = 250; run(600); FT(2, 0); ST(0, 4, 0, 5); run(1); FT(0, 0); ST(1, 2, 1, 5);
    /* 300번째에 다시 새면 처음부터 다시 세고, 새 고장으로 치지 않는다 */
    charge_a(0); leak(); run(300); leak(); run(600); FT(1, 0); run(1); FT(0, 0); ST(1, 2, 1, 5);
    leak(); FT(1, 0);
    /* 옆 커넥터는 그대로, 붙을 때는 1초를 더 기다린다 */
    charge_ab(); leak(); ST(0, 4, 0, 5);
    CHECK(out.relay_b == 1 && out.fault_b == 0 && out.lock_b == 1 && out.offer_b_da == 201);
    run(610); ST(0, 4, 0, 5); CHECK(out.relay_b == 1); run(1); ST(1, 2, 1, 5);
    CHECK(out.offer_a_da == 200 && out.offer_b_da == 200);
    /* A가 고장으로 끊기는 주기에는 혼자 남는 B의 초과를 5초 봐준다 */
    charge_ab(); in.meas_a_da = 200; in.meas_b_da = 250; leak(); CHECK(out.relay_a == 0 && out.relay_b == 1);
    /* 고장 중에 누른 시작은 버린다 */
    fresh(2, 0); tap(5); in.leak_a = 1; press_a(); FT(1, 0); ST(0, 1, 0, 5);
    in.leak_a = 0; run(1000); FT(0, 0); ST(0, 1, 0, 5); press_a(); ST(1, 2, 1, 5);
    /* 빈 커넥터의 고장, 고장 중에 차를 뺌 */
    fresh(0, 0); REP(5) { leak(); FT(1, 0); run(601); FT(0, 0); }
    charge_a(0); leak(); in.car_a = 0; run(1); FT(1, 0); ST(0, 0, 0, 0);
    in.car_a = 2; run(700); FT(0, 0); ST(0, 1, 0, 0);
    /* 고장은 1시간 안의 쉼으로 세지 않는다 */
    charge_a(0); leak(); run(601); leak(); run(601); ST(1, 2, 1, 5);
    in.home_load_da = 400; run(1); ST(0, 4, 1, 5); in.home_load_da = 100; run(99); ST(0, 4, 1, 5);
    run(1); ST(1, 2, 1, 5);
    /* 다 찬 차 */
    charge_a(0); in.car_a = 3; run(1); leak(); FT(1, 0); ST(0, 3, 0, 5);
}
static void t_fault_reset(void)
{
    three(); run(100000); FT(1, 1); ST(0, 4, 0, 5); reset(); FT(0, 0); ST(1, 2, 1, 5);
    leak(); FT(1, 0); run(601); ST(1, 2, 1, 5);          /* 리셋 뒤는 다시 첫 번째 */
    /* 원인이 있으면 안 풀리고, 누른 채 원인이 없어져도 안 풀린다 */
    three(); in.leak_a = 1; reset(); FT(1, 1); run(1); in.reset_btn = 1; run(1); in.leak_a = 0;
    run(50); FT(1, 1); in.reset_btn = 0; run(1); FT(1, 1); reset(); FT(0, 0);
    /* 차를 뽑으면 두 번까지는 지워지고, 리셋을 기다리는 중이면 그대로 */
    charge_a(0); REP(2) { leak(); run(700); }
    in.car_a = 0; run(1); in.car_a = 2; run(1); REP(2) { leak(); FT(1, 0); run(700); }
    leak(); FT(1, 1);
    in.car_a = 0; run(700); FT(1, 1); in.car_a = 2; run(700); FT(1, 1); reset(); FT(0, 0);
    /* 세 번 미만에서는 리셋으로 1분을 줄이지 못한다 */
    charge_a(0); leak(); run(10); reset(); FT(1, 0);
    /* 전원을 켤 때부터 눌린 버튼은 리셋이 아님. 두 커넥터를 한 번에, 원인이 있는 쪽은 남김 */
    charge_ab();
    REP(3) { in.leak_b = 1; leak(); in.leak_b = 0; if (i_ < 2) run(1500); }
    FT(1, 1); CHECK(out.need_reset_b == 1); in.leak_b = 1; reset(); FT(0, 0); CHECK(out.need_reset_b == 1);
    in.leak_b = 0; run(1); reset(); CHECK(out.need_reset_b == 0 && out.fault_b == 0);
}
static void t_fault_stop(void)
{
    /* 고장 중 주인이 카드를 댄 채 정지로 그만두면 카드를 다시 대야 시작한다. 카드를 새로 대면
       그때 이미 취소되고(신고 6-1), 충전할 때부터 대고 있었으면 인증은 남는다 */
    charge_a(0); leak(); in.card_id = 5; run(1); stop_a(); ST(0, 1, 0, 0); in.card_id = 0;
    run(700); FT(0, 0); ST(0, 1, 0, 0); press_a(); ST(0, 1, 0, 0);
    tap(5); press_a(); ST(1, 2, 1, 5);
    fresh(2, 0); in.card_id = 5; run(1); press_a(); ST(1, 2, 1, 5); leak(); stop_a(); ST(0, 1, 0, 5);
    in.card_id = 0; run(700); FT(0, 0); ST(0, 1, 0, 5); press_a(); ST(0, 1, 0, 5);
    tap(5); press_a(); ST(1, 2, 1, 5);
    /* 카드 없이 누른 정지는 요청만 지운다 */
    charge_a(0); leak(); stop_a(); ST(0, 1, 0, 5); run(700); ST(0, 1, 0, 5); press_a(); ST(1, 2, 1, 5);
}
/* 신고 6-1: 고장으로 끊겨 기다리는 사이에 시작한 카드를 대면 충전이 취소된다 */
static void t_report_fault_card(void)
{
    for (int k = 0; k < 3; k++) {                        /* 누설, 과열, 원인이 아직 있을 때 */
        charge_a(0); in.leak_a = k != 1; in.temp_a_dc = k == 1 ? 901 : 250; run(1); ST(0, 4, 0, 5);
        if (k < 2) { in.leak_a = 0; in.temp_a_dc = 250; run(300); }
        tap(5); FT(k == 1 ? 2 : 1, 0); ST(0, 1, 0, 0); CHECK(out.card_msg == 1);
        in.leak_a = 0; run(2000); FT(0, 0); ST(0, 1, 0, 0); press_a(); ST(0, 1, 0, 0);
        run(1); tap(5); ST(0, 1, 0, 5); press_a(); ST(1, 2, 1, 5);
    }
    /* 다른 카드는 취소하지 못하고, 시작할 때부터 계속 대고 있는 것도 취소가 아니다 */
    charge_a(0); leak(); run(300); tap(6); run(1); tap(99); run(297); ST(0, 4, 0, 5); run(1); ST(1, 2, 1, 5);
    fresh(2, 0); in.card_id = 5; run(1); press_a(); leak(); run(601); ST(1, 2, 1, 5); in.card_id = 0;
    /* 리셋을 기다리는 중 */
    three(); run(10); tap(5); FT(1, 1); ST(0, 1, 0, 0); reset(); FT(0, 0); run(500); ST(0, 1, 0, 0);
    /* 옆 차는 그대로 */
    charge_ab(); leak(); run(10); tap(5); ST(0, 1, 0, 0); run(1000); ST(0, 1, 0, 0);
    CHECK(out.relay_b == 1 && out.user_b == 6);
    /* 예약: 이번 밤은 취소, 카드를 또 대고 시작하면 충전, 안 하면 다음 날 저절로 */
    for (int k = 0; k < 2; k++) {
        night(1380); tap(5); run(1); ST(1, 2, 1, 5); leak(); run(300); tap(5); ST(0, 1, 0, 5);
        run(700); FT(0, 0); ST(0, 1, 0, 5); press_a(); ST(0, 1, 0, 5);
        if (k == 0) { tap(5); press_a(); ST(1, 2, 1, 5); continue; }
        in.clock_min = 420; run(1); in.clock_min = 1380; run(1); ST(1, 2, 1, 5);
    }
    /* 한 번도 충전하지 않은 차는 전과 같다 */
    fresh(2, 0); in.home_load_da = 400; tap(5); press_a(); leak(); tap(5); ST(0, 4, 0, 5);
}
static void t_fault_sched(void)
{
    /* 시작 시각에 고장이면 풀린 뒤 저절로 시작 */
    night(720); tap(5); press_a(); in.leak_a = 1; in.clock_min = 1380; run(1); ST(0, 4, 0, 5);
    in.leak_a = 0; run(600); ST(0, 4, 0, 5); run(1); ST(1, 2, 1, 5);
    /* 끝 시각이 지나면 풀려도 충전하지 않는다 */
    leak(); in.clock_min = 420; run(700); FT(0, 0); ST(0, 4, 0, 5);
    for (int k = 0; k < 3; k++) {
        night(720); tap(5); press_a();
        REP(3) { leak(); if (i_ < 2) run(700); }
        FT(1, 1); run(1);
        if (k == 0) {                                    /* 시작 시각 앞에 리셋 */
            in.clock_min = 1379; reset(); FT(0, 0); in.clock_min = 1380; run(1); ST(1, 2, 1, 5);
            continue;
        }
        in.clock_min = 1380; run(1); in.clock_min = 1400; reset(); FT(0, 0); run(100); ST(0, 1, 0, 5);
        if (k == 1) { press_a(); ST(1, 2, 1, 5); continue; }
        in.clock_min = 419; run(1); ST(0, 1, 0, 5); in.clock_min = 420; run(1);
        in.clock_min = 1380; run(1); ST(1, 2, 1, 5);
    }
    /* 충전하다 리셋을 기다리는 동안 예약 시간이 되면 남은 요청도 지운다 */
    three(); in.sched_start_a_min = 1380; in.sched_end_a_min = 420; in.sched_on_a = 1;
    in.clock_min = 1390; run(1); ST(0, 1, 0, 5); reset(); FT(0, 0); run(200); ST(0, 1, 0, 5);
    press_a(); ST(1, 2, 1, 5);
}
static void heat_from(int load)    /* 혼자 충전, 한도 100A */
{
    fresh(2, 0); in.home_limit_da = 1000; in.home_load_da = load; tap(5); press_a();
}
static void t_heat(void)
{
    heat_from(0); in.temp_a_dc = 800; run(5); CHECK(out.offer_a_da == 320);
    in.temp_a_dc = 801; run(1); CHECK(out.offer_a_da == 160 && out.relay_a == 1);
    in.temp_a_dc = 900; run(500); CHECK(out.offer_a_da == 160 && out.fault_a == 0);
    in.temp_a_dc = 750; run(500); CHECK(out.offer_a_da == 160);
    in.temp_a_dc = 749; run(1); CHECK(out.offer_a_da == 161);
    run(99); CHECK(out.offer_a_da == 260); run(60); CHECK(out.offer_a_da == 320);
    static const int half[][2] = { { 100, 60 }, { 131, 65 }, { 121, 60 }, { 60, 60 } };
    for (int k = 0; k < 4; k++) {
        heat_from(1000 - half[k][0]); CHECK(out.offer_a_da == half[k][0]);
        in.temp_a_dc = 801; run(20); CHECK(out.offer_a_da == half[k][1]);
    }
    /* 충전 전부터 뜨거움. 뜨거운 채 쉬었다 이어도 상한은 그대로 */
    fresh(2, 0); in.home_limit_da = 1000; in.home_load_da = 0; in.temp_a_dc = 801; tap(5); press_a();
    CHECK(out.offer_a_da == 160);
    in.home_load_da = 1000; run(1); in.home_load_da = 0; run(100); CHECK(out.offer_a_da == 160);
    /* 뜨거운 쪽만 낮추고, 남는 전류를 옆에 더 주지도 않는다 */
    charge_ab(); in.temp_a_dc = 801; run(1); CHECK(out.offer_a_da == 100 && out.offer_b_da == 200);
    run(500); CHECK(out.offer_a_da == 100 && out.offer_b_da == 200);
    in.home_load_da = 250; run(1); CHECK(out.offer_a_da == 75 && out.offer_b_da == 75);
    /* 둘이 40씩이면 더 낮추지 않는다 */
    charge_ab(); in.home_load_da = 320; run(1); in.temp_a_dc = 801; run(5);
    CHECK(out.offer_a_da == 40 && out.offer_b_da == 40);
    /* 켤 때 75도 이상이면 식을 때까지 뜨거운 것으로 본다 */
    init(); in.cable_a_da = 320; in.car_a = 2; in.temp_a_dc = 780; run(1); tap(5); press_a();
    CHECK(out.offer_a_da == 160);
}
/* 인자 0이나 1을 주면 그 커넥터의 시험만 돌린다. 없으면 모두 */
int main(int argc, char **argv)
{
    const int only = argc > 1 ? atoi(argv[1]) : -1;
    for (on_b = 0; on_b < 2; on_b++) {
        if (only >= 0 && only != on_b) continue;
        carded = 1;
        t_start(); t_power_on(); t_stop(); t_full(); t_unplug();
        t_not_ready(); t_wait(); t_over(); t_random();
        t_home_follow(); t_home_over(); t_pause(); t_sensor(); t_long_rest(); t_model();
        t_join(); t_split(); t_two_sensor(); t_two_rest();
        t_report_over(); t_report_refill(); t_two_random();
        t_sched(); t_sched_skip(); t_sched_off(); t_sched_10min();
        carded = 0;
        t_card_start(); t_card_10min(); t_card_stop(); t_card_lock(); t_card_pair();
        t_card_night(); t_card_msg();
        t_fault(); t_fault_reset(); t_fault_stop(); t_report_fault_card(); t_fault_sched(); t_heat();
    }
    on_b = 0;
    if (only != 1) { t_card_tie(); carded = 1; t_report_order(); t_turns(); }
    printf("%d checks, %d failures\n", checks, fails);
    return fails != 0;
}

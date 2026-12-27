/* cc -std=c99 -Wall -Wextra -I.. test_controller.c ../controller.c && ./a.out */
#include "controller.h"
#include <stdio.h>
#include <stdlib.h>

static int fails, checks;
static ctrl_in_t in;
static ctrl_out_t out;

#define CHECK(c) do { checks++; if (!(c)) { fails++; \
    if (fails < 20) printf("FAIL %s:%d %s\n", __func__, __LINE__, #c); } } while (0)
/* 한 주기 진행하고 릴레이와 표시등을 확인. 전류는 릴레이에서 정해진다 */
#define STEP(c, start, stop, relay, lamp) do { \
    in.car_a = (c); in.start_btn_a = (start); in.stop_btn_a = (stop); \
    ctrl_step(&in, &out); \
    CHECK(out.relay_a == (relay)); CHECK(out.lamp_a == (lamp)); \
    CHECK(out.offer_a_da == ((relay) ? in.cable_a_da : 0)); } while (0)
/* 내주는 전류까지 직접 적는 STEP. 버튼은 안 누름 */
#define STEPO(c, offer, lamp) do { \
    in.car_a = (c); in.start_btn_a = 0; in.stop_btn_a = 0; ctrl_step(&in, &out); \
    CHECK(out.offer_a_da == (offer)); CHECK(out.relay_a == ((offer) > 0)); \
    CHECK(out.lamp_a == (lamp)); } while (0)
#define PRESS(c) do { in.car_a = (c); in.stop_btn_a = 0; in.start_btn_a = 1; \
    ctrl_step(&in, &out); in.start_btn_a = 0; } while (0)
#define EXPECT(offer, lamp) do { CHECK(out.offer_a_da == (offer)); \
    CHECK(out.relay_a == ((offer) > 0)); CHECK(out.lamp_a == (lamp)); } while (0)
#define REP(n) for (int i_ = 0; i_ < (n); i_++)

static void init(void)
{
    in = (ctrl_in_t){0, 0, 0, 160, 0, 1000, 0};
    out = (ctrl_out_t){-1, -1, -1};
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
        ctrl_out_t p = {0, 0, 1};
        for (int k = 0; k < 5000; k++) {
            if (rand() % 80 == 0) in.car_a = rand() % 4;
            if (rand() % 40 == 0) in.start_btn_a ^= 1;
            if (rand() % (in.stop_btn_a ? 5 : 150) == 0) in.stop_btn_a ^= 1;
            if (rand() % 300 == 0) in.cable_a_da = 60 + rand() % 261;
            if (rand() % 60 == 0) in.meas_a_da = rand() % 401;
            ctrl_step(&in, &out);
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
    in.home_load_da = 100; REP(50) ctrl_step(&in, &out);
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
    do { ctrl_step(&in, &out); n++; } while (!out.relay_a && n < 9999);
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
            ctrl_step(&in, &out);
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
int main(void)
{
    t_start(); t_power_on(); t_stop(); t_full(); t_unplug();
    t_not_ready(); t_wait(); t_over(); t_random();
    t_home_follow(); t_home_over(); t_pause(); t_sensor(); t_long_rest(); t_model();
    printf("%d checks, %d failures\n", checks, fails);
    return fails != 0;
}

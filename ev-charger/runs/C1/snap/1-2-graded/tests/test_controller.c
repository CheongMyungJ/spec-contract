/* 실행: cc -std=c99 -Wall -Wextra -Werror -I. tests/test_controller.c -o /tmp/t && /tmp/t
 * 내부 상태의 계약도 확인하려고 controller.c를 직접 포함한다. */
#include "../controller.c"

#include <stdio.h>
#include <stdlib.h>

static int fails;
static const char *name = "";
#define CHECK(c) do { if (!(c)) { if (fails++ < 20) \
    printf("FAIL %s:%d %s\n", name, __LINE__, #c); } } while (0)
#define IMP(a, b) CHECK(!(a) || (b))

/* ---- 계약: 문서의 식을 그대로 옮겨 한 단계마다 대조 ---- */
static void contracts(state_t p, ctrl_in_t i, ctrl_out_t o)
{
    bool B = i.start_btn_a, X = i.stop_btn_a;
    bool NR = i.car_a == 1, RQ = i.car_a == 2, PNF = NR || RQ;
    bool OD = p.relay && i.meas_a_da > p.offer_da + 10;
    bool OC = s.over_ms > 5000;
    bool SP = B && !p.start_held;
    bool SR = B && !X && !OC && (SP || (p.stop_held && p.hold_live));
    bool WD = p.pending && p.wait_ms + 100 >= 60000;
    bool EO = OC || (NR && (p.relay || WD) && !SR);
    bool CO = OC || (NR && p.relay && !SR);
    bool UP = SP && !(X && p.need_press);
    bool R = o.relay_a == 1;
    CHECK(R == s.relay && (o.relay_a == 0 || R));
    CHECK(o.offer_a_da == s.offer_da && o.lamp_a == s.lamp);
    IMP(SR && RQ, R);                                             /* 001 */
    CHECK(s.start_held == B); CHECK(s.stop_held == X);            /* 002 019 */
    IMP(X, !R && !s.pending);                                     /* 003 */
    IMP(OC, !R);                                                  /* 004 */
    IMP(!RQ, !R);                                                 /* 005 */
    IMP(p.relay && RQ && !X && !OC, R);                           /* 006 */
    IMP(R, o.offer_a_da == i.cable_a_da && o.offer_a_da >= 60);   /* 007 009 */
    IMP(!R, o.offer_a_da == 0);                                   /* 008 */
    IMP(i.car_a == 0, o.lamp_a == 0);                             /* 010 */
    IMP(i.car_a == 3, o.lamp_a == 3);                             /* 011 */
    IMP(R, o.lamp_a == 2);                                        /* 012 */
    IMP(s.pending, o.lamp_a == 4);                                /* 013 */
    IMP(NR && !s.pending && p.lamp == 3, o.lamp_a == 3);          /* 014 */
    IMP(NR && !s.pending && p.lamp != 3, o.lamp_a == 1);          /* 015 */
    IMP(!SR && !p.relay && !p.pending, !R);                       /* 017 */
    IMP(p.pending && RQ && !X, R);                                /* 018 */
    IMP(SR && NR, s.pending && s.wait_ms == 0);                   /* 020 */
    IMP(p.pending && NR && !X && !SR && !WD,
        s.pending && s.wait_ms == p.wait_ms + 100);               /* 021 */
    IMP(WD && NR && !SR, !s.pending);                             /* 022 */
    IMP(!NR || (!SR && !p.pending), !s.pending);                  /* 023 */
    IMP(!s.pending, s.wait_ms == 0);                              /* 024 */
    CHECK(s.over_ms == (OD ? p.over_ms + 100 : 0));               /* 025 026 */
    IMP(RQ && !R, o.lamp_a == 1);                                 /* 027 */
    IMP(B && PNF && !EO && (UP || p.hold_live), s.hold_live);     /* 028 */
    IMP(!B || !PNF || EO || (!UP && !p.hold_live), !s.hold_live); /* 029 */
    IMP(CO, s.need_press);                                        /* 030 */
    IMP(!CO && (SR || !PNF), !s.need_press);                      /* 031 */
    IMP(!CO && !SR && PNF, s.need_press == p.need_press);         /* 032 */
    /* 성질 P3, P9, P10, P11, P13, P14 (나머지는 위 계약과 같은 말) */
    IMP(R && !p.relay, B || p.lamp == 4);
    IMP(p.stop_held && R, B);
    IMP(o.lamp_a == 4, s.wait_ms < 60000);
    IMP(!SP && !p.hold_live && !p.pending && !p.relay, !R && !s.pending && !s.hold_live);
    IMP(s.need_press, !s.hold_live);
    IMP(p.need_press && p.stop_held && R, SP);
}

/* ---- 시나리오 도우미 ---- */
static int cable, meas;
static ctrl_out_t o;
static void step(int car, int start, int stop)
{
    ctrl_in_t i = { car, start, stop, cable, meas };
    state_t p = s;
    ctrl_step(&i, &o);
    contracts(p, i, o);
}
static void run(int n, int car, int start, int stop) { while (n-- > 0) step(car, start, stop); }
static void begin(const char *n) { name = n; cable = 200; meas = 0; ctrl_init(); step(0, 0, 0); }
#define OUT(r, a, l) CHECK(o.relay_a == (r) && o.offer_a_da == (a) && o.lamp_a == (l))
static void charge(int hold) { step(2, 0, 0); step(2, 1, 0); OUT(1, 200, 2); step(2, hold, 0); OUT(1, 200, 2); }
static void overcut(int hold) { meas = 211; run(50, 2, hold, 0); OUT(1, 200, 2); step(2, hold, 0); OUT(0, 0, 1); meas = 0; }

static void scenarios(void)
{
    begin("기본"); OUT(0, 0, 0); step(1, 0, 0); OUT(0, 0, 1); run(20, 2, 0, 0); OUT(0, 0, 1);
    charge(0); run(1000, 2, 0, 0); OUT(1, 200, 2); step(3, 0, 0); OUT(0, 0, 3);
    step(1, 0, 0); OUT(0, 0, 3); step(1, 1, 0); OUT(0, 0, 4); step(1, 0, 1); OUT(0, 0, 1);
    step(3, 0, 0); step(2, 0, 0); OUT(0, 0, 1); step(0, 0, 0); OUT(0, 0, 0);

    begin("케이블"); charge(0);
    cable = 60; step(2, 0, 0); OUT(1, 60, 2); cable = 320; step(2, 0, 0); OUT(1, 320, 2);
    meas = 30; run(200, 2, 0, 0); OUT(1, 320, 2);

    begin("정지"); charge(0); step(2, 0, 1); OUT(0, 0, 1); step(2, 1, 1); OUT(0, 0, 1);
    step(2, 0, 1); run(10, 2, 0, 0); OUT(0, 0, 1);
    begin("시작 누른 채 정지"); charge(1); run(5, 2, 1, 1); OUT(0, 0, 1); step(2, 1, 0); OUT(1, 200, 2);
    begin("시작 누른 채 정지, 준비 안 됨"); charge(1); step(2, 1, 1); step(1, 1, 1); step(1, 1, 0); OUT(0, 0, 4);
    begin("정지 중 새 시작"); step(2, 0, 1); step(2, 1, 1); OUT(0, 0, 1); step(2, 1, 0); OUT(1, 200, 2);

    begin("기다림"); step(1, 1, 0); OUT(0, 0, 4); run(599, 1, 0, 0); OUT(0, 0, 4);
    step(1, 0, 0); OUT(0, 0, 1); run(5, 2, 0, 0); OUT(0, 0, 1);
    begin("60.0초에 준비"); step(1, 1, 0); run(599, 1, 0, 0); step(2, 0, 0); OUT(1, 200, 2);
    begin("다시 눌러 새로 셈"); step(1, 1, 0); run(300, 1, 0, 0); step(1, 1, 0); run(599, 1, 0, 0); OUT(0, 0, 4);
    step(1, 0, 0); OUT(0, 0, 1);
    begin("기다리다 뺌"); step(1, 1, 0); step(0, 0, 0); OUT(0, 0, 0); step(1, 0, 0); OUT(0, 0, 1); step(2, 0, 0); OUT(0, 0, 1);
    begin("기다리다 정지"); step(1, 1, 0); step(1, 0, 1); OUT(0, 0, 1); step(2, 0, 0); OUT(0, 0, 1);
    begin("취소 뒤 정지 떼기"); step(1, 1, 0); run(600, 1, 1, 0); OUT(0, 0, 1); step(2, 1, 1); step(2, 1, 0); OUT(0, 0, 1);
    step(2, 0, 1); step(2, 1, 1); step(2, 1, 0); OUT(1, 200, 2);

    begin("꽂기 전 누름"); step(0, 1, 0); OUT(0, 0, 0); run(3, 2, 1, 0); OUT(0, 0, 1);
    begin("다 찬 차"); step(3, 1, 0); OUT(0, 0, 3); step(3, 0, 0); step(2, 0, 0); OUT(0, 0, 1);

    begin("준비 안 됨으로 끊김"); charge(1); step(1, 1, 0); OUT(0, 0, 1); step(2, 1, 0); OUT(0, 0, 1);
    step(2, 1, 1); step(2, 1, 0); OUT(0, 0, 1); step(2, 0, 0); step(2, 1, 0); OUT(1, 200, 2);

    begin("초과 전류"); charge(0); overcut(0); run(10, 2, 0, 0); OUT(0, 0, 1);
    step(2, 1, 0); OUT(1, 200, 2); overcut(1);
    step(2, 1, 1); step(2, 1, 0); OUT(0, 0, 1);
    run(6000, 2, 0, 0); step(2, 0, 1); step(2, 1, 1); step(2, 1, 0); OUT(0, 0, 1);
    step(2, 0, 0); step(2, 1, 0); OUT(1, 200, 2); step(2, 1, 1); step(2, 1, 0); OUT(1, 200, 2);
    begin("초과 아님"); charge(0); meas = 210; run(500, 2, 0, 0); OUT(1, 200, 2);
    for (int k = 0; k < 5; k++) { meas = 211; run(49, 2, 0, 0); meas = 210; step(2, 0, 0); OUT(1, 200, 2); }
    meas = 211; run(50, 2, 0, 0); OUT(1, 200, 2); step(2, 0, 0); OUT(0, 0, 1);

    begin("재기동"); charge(1); ctrl_init(); run(3, 2, 1, 0); OUT(0, 0, 1); step(2, 0, 0); step(2, 1, 0); OUT(1, 200, 2);
    ctrl_init(); step(2, 1, 1); step(2, 1, 0); OUT(0, 0, 1);
}

/* 입력이 한동안 이어지는 무작위 실행. 드문 상태도 지났는지 센다. */
static void fuzz(void)
{
    long cut = 0, due = 0, need = 0;
    name = "무작위"; srand(1); ctrl_init();
    int car = 0, a = 0, x = 0;
    cable = 200; meas = 0;
    for (long n = 0; n < 5000000; n++) {
        if (rand() % (n / 1000000 % 2 ? 600 : 150) == 0) car = rand() % 4;
        if (rand() % 40 == 0) a = !a;
        if (rand() % (x ? 10 : 200) == 0) x = !x;
        if (rand() % 500 == 0) cable = 60 + rand() % 261;
        if (rand() % 60 == 0) { meas = cable + 9 + rand() % 4; if (meas > 400) meas = 400; }
        if (n / 1000000 % 2) { if (rand() % 100) a = 0; if (rand() % 50) x = 0; }
        state_t p = s;
        step(car, a, x);
        cut += s.over_ms > 5000; due += p.wait_ms == 59900; need += s.need_press && x && a;
        if (rand() % 100000 == 0) ctrl_init();
    }
    CHECK(cut > 100 && due > 10 && need > 100);
    printf("무작위 500만 주기: 초과 차단 %ld, 60초 도달 %ld, 새로 눌러야 하는 상태의 동시 누름 %ld\n", cut, due, need);
}

int main(void)
{
    scenarios();
    fuzz();
    if (fails) printf("실패 %d건\n", fails); else puts("모두 통과");
    return fails != 0;
}

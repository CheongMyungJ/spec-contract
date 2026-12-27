/* 실행: cc -std=c99 -Wall -Wextra -Werror -I. tests/test_controller.c -o /tmp/t && /tmp/t
 * 내부 상태의 계약도 확인하려고 controller.c를 직접 포함한다. */
#include "../controller.c"

#include <stdio.h>
#include <stdlib.h>

static int fails;
static const char *name = "";
#define CHECK(c) do { if (!(c)) { if (fails++ < 20) \
    printf("FAIL %s:%d %s\n", name, __LINE__, #c); } } while (0)
#define MIN(a, b) ((a) < (b) ? (a) : (b))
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
    bool LO = i.home_load_da >= 0 && i.home_load_da <= 1000;
    int HL = i.home_limit_da < 100 ? 200 : i.home_limit_da; /* 버그 신고: 10A 미만은 20A로 봄 */
    int room = HL - s.last_load_da;
    bool RO = s.bad_ms <= 60000 && room >= 60;
    bool RC = p.paused && (X || (SP && p.been_on));
    bool RES = RO && s.room_ms >= 10000 && (!p.long_rest || p.pause_age_ms + 100 >= 300000);
    bool RS = !p.paused && RQ && !X && !OC && (SR || p.relay || p.pending) && !RO;
    bool RK = p.paused && !RC && ((RQ && !RES) || NR);
    bool CR = s.paused && !p.paused && p.relay;
    bool Z = s.paused;
    CHECK(R == s.relay && (o.relay_a == 0 || R));
    CHECK(o.offer_a_da == s.offer_da && o.lamp_a == s.lamp);
    IMP(SR && RQ && RO && !p.paused, R);                                             /* 001 */
    CHECK(s.start_held == B); CHECK(s.stop_held == X);            /* 002 019 */
    IMP(X, !R && !s.pending);                                     /* 003 */
    IMP(OC, !R);                                                  /* 004 */
    IMP(!RQ, !R);                                                 /* 005 */
    IMP(p.relay && RQ && RO && !X && !OC, R);                           /* 006 */
    IMP(R && !p.relay, o.offer_a_da == MIN(i.cable_a_da, room));  /* 007 */
    IMP(R && p.relay, o.offer_a_da ==
        MIN(i.cable_a_da, MIN(room, p.offer_da + 1)));            /* 050 */
    IMP(R, o.offer_a_da >= 60);                                   /* 009 */
    IMP(!R, o.offer_a_da == 0);                                   /* 008 */
    IMP(i.car_a == 0, o.lamp_a == 0);                             /* 010 */
    IMP(i.car_a == 3, o.lamp_a == 3);                             /* 011 */
    IMP(R, o.lamp_a == 2);                                        /* 012 */
    IMP(s.pending || Z, o.lamp_a == 4);                                /* 013 */
    IMP(NR && !s.pending && !Z && p.lamp == 3, o.lamp_a == 3);          /* 014 */
    IMP(NR && !s.pending && !Z && p.lamp != 3, o.lamp_a == 1);          /* 015 */
    IMP(!SR && !p.relay && !p.pending && !p.paused, !R);                       /* 017 */
    IMP(p.pending && RQ && !X && RO, R);                                /* 018 */
    IMP(SR && NR && !p.paused, s.pending && s.wait_ms == 0);                   /* 020 */
    IMP(p.pending && NR && !X && !SR && !WD,
        s.pending && s.wait_ms == p.wait_ms + 100);               /* 021 */
    IMP(WD && NR && !SR, !s.pending);                             /* 022 */
    IMP(!NR || p.paused || Z || (!SR && !p.pending), !s.pending);                  /* 023 */
    IMP(!s.pending, s.wait_ms == 0);                              /* 024 */
    CHECK(s.over_ms == (OD ? p.over_ms + 100 : 0));               /* 025 026 */
    IMP(RQ && !R && !Z, o.lamp_a == 1);                                 /* 027 */
    IMP(B && PNF && !EO && !RC && (UP || p.hold_live), s.hold_live);     /* 028 */
    IMP(!B || !PNF || EO || RC || (!UP && !p.hold_live), !s.hold_live); /* 029 */
    IMP(CO, s.need_press);                                        /* 030 */
    IMP(!CO && (SR || !PNF), !s.need_press);                      /* 031 */
    IMP(!CO && !SR && PNF, s.need_press == p.need_press);         /* 032 */
    IMP(!RO, !R);                                                 /* 033 */
    IMP(RS, Z);                                                   /* 034 */
    IMP(p.paused && RQ && !RC && RES, R);                         /* 035 */
    IMP(OC || R || X || (!RS && !RK), !Z);                        /* 036 */
    IMP(R, s.last_load_da + o.offer_a_da <= HL);                  /* 037 */
    IMP(LO, s.last_load_da == i.home_load_da && s.bad_ms == 0);   /* 039 */
    IMP(!LO, s.last_load_da == p.last_load_da &&
        s.bad_ms == MIN(p.bad_ms + 100, 60100));                  /* 040 */
    CHECK(s.room_ms == (p.paused && RO ? MIN(p.room_ms + 100, 10000) : 0)); /* 041 042 */
    IMP(CR, s.pause_age_ms == 0 && s.prev_pause_age_ms == MIN(p.pause_age_ms + 100, 3600100) &&
        s.long_rest == (p.prev_pause_age_ms + 100 <= 3600000));   /* 043 */
    IMP(!CR && i.car_a != 0, s.pause_age_ms == MIN(p.pause_age_ms + 100, 3600100) &&
        s.prev_pause_age_ms == MIN(p.prev_pause_age_ms + 100, 3600100)); /* 044 */
    IMP(Z && p.paused, s.long_rest == p.long_rest);               /* 045 */
    IMP(!Z || (!p.paused && !p.relay), !s.long_rest);             /* 046 */
    CHECK(s.been_on == (R || (Z && p.been_on)));                  /* 047 */
    IMP(RK, Z);                                                   /* 048 */
    IMP(p.paused && (!RES || RC), !R);                            /* 049 */
    IMP(i.car_a == 0, s.pause_age_ms == 3600100 && s.prev_pause_age_ms == 3600100); /* 051 */
    /* 성질 P1, P18, P20, P22 */
    IMP(p.relay && RQ && !X && !OC, R || Z);
    IMP((p.lamp == 2 || p.lamp == 4) && RQ && !X && !SP && !OC, o.lamp_a == 2 || o.lamp_a == 4);
    IMP(p.paused && PNF && !X && !SP, Z || R);
    IMP(p.paused && p.been_on && SP, !R && !s.pending && !Z && !s.hold_live);
    /* 성질 P3, P9, P10, P11, P13, P14 (나머지는 위 계약과 같은 말) */
    IMP(R && !p.relay, B || p.lamp == 4);
    IMP(p.stop_held && R, B);
    IMP(o.lamp_a == 4, s.wait_ms < 60000);
    IMP(!SP && !p.hold_live && !p.pending && !p.paused && !p.relay, !R && !s.pending && !Z && !s.hold_live);
    IMP(s.need_press, !s.hold_live);
    IMP(p.need_press && p.stop_held && R, SP);
}

/* ---- 시나리오 도우미 ---- */
static int cable, meas, limit, load;
static ctrl_out_t o;
static void step(int car, int start, int stop)
{
    ctrl_in_t i = { car, start, stop, cable, meas, limit, load };
    state_t p = s;
    ctrl_step(&i, &o);
    contracts(p, i, o);
}
static void run(int n, int car, int start, int stop) { while (n-- > 0) step(car, start, stop); }
static void begin(const char *n) { name = n; cable = 200; meas = 0; limit = 1000; load = 0; ctrl_init(); step(0, 0, 0); }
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
    cable = 60; step(2, 0, 0); OUT(1, 60, 2); cable = 320; step(2, 0, 0); OUT(1, 61, 2); run(259, 2, 0, 0); OUT(1, 320, 2);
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

/* 요청 2: 집 한도 500, 케이블 320, 집 전류 l에서 시작 */
static void home(const char *n, int l)
{
    begin(n); cable = 320; limit = 500; load = l;
    step(2, 0, 0); step(2, 1, 0); step(2, 0, 0);
}
/* 충전 중인 차를 쉬게 했다가 ms 뒤까지 여유 있게 둔다 */
static void rest_for(int cycles) { load = 441; step(2, 0, 0); OUT(0, 0, 4); load = 440; run(cycles - 1, 2, 0, 0); }

static void home_scenarios(void)
{
    static const int bad[] = { -1, 1001, INT32_MIN, INT32_MAX };

    home("집 전류에 맞춤", 100); OUT(1, 320, 2);
    load = 300; step(2, 0, 0); OUT(1, 200, 2);
    load = 100; step(2, 0, 0); OUT(1, 201, 2); run(9, 2, 0, 0); OUT(1, 210, 2);
    run(109, 2, 0, 0); OUT(1, 319, 2); step(2, 0, 0); OUT(1, 320, 2); run(9, 2, 0, 0); OUT(1, 320, 2);
    limit = 160; step(2, 0, 0); OUT(1, 60, 2); limit = 159; step(2, 0, 0); OUT(0, 0, 4);

    home("쉬었다 잇기", 440); OUT(1, 60, 2); load = 441; step(2, 0, 0); OUT(0, 0, 4); run(6000, 2, 0, 0); OUT(0, 0, 4);
    load = 440; run(99, 2, 0, 0); OUT(0, 0, 4); load = 441; step(2, 0, 0);
    load = 440; run(99, 2, 0, 0); OUT(0, 0, 4); load = 200; step(2, 0, 0); OUT(1, 300, 2);

    home("처음부터 여유 없음", 441); OUT(0, 0, 4); step(1, 0, 0); OUT(0, 0, 4); run(1000, 1, 0, 0); OUT(0, 0, 4);
    load = 440; run(50, 2, 0, 0); step(2, 1, 0); OUT(0, 0, 4); run(48, 2, 1, 0); OUT(0, 0, 4); step(2, 0, 0); OUT(1, 60, 2);
    home("준비 안 됨 동안에도 셈", 441); load = 440; run(100, 1, 0, 0); OUT(0, 0, 4); step(2, 0, 0); OUT(1, 60, 2);
    home("기다리던 차가 준비됐는데 여유 없음", 500); step(0, 0, 0); step(1, 1, 0); OUT(0, 0, 4);
    step(2, 0, 0); OUT(0, 0, 4); run(700, 1, 0, 0); OUT(0, 0, 4); load = 0; run(100, 2, 0, 0); OUT(1, 320, 2);

    home("쉬다 정지", 441); step(2, 0, 1); OUT(0, 0, 1); load = 0; run(200, 2, 0, 0); OUT(0, 0, 1);
    home("쉬다 시작 누른 채 정지", 441); step(2, 1, 0); step(2, 1, 1); load = 0; run(200, 2, 1, 0); OUT(0, 0, 1);
    home("충전하다 쉬는 중 시작", 0); load = 441; step(2, 0, 0); load = 440; step(2, 1, 0); OUT(0, 0, 1);
    step(2, 1, 1); run(200, 2, 1, 0); OUT(0, 0, 1); step(2, 0, 0); step(2, 1, 0); OUT(1, 60, 2);
    for (int c = 0; c <= 3; c += 3) {
        home("쉬다 빠짐, 다 참", 441); step(c, 0, 0); OUT(0, 0, c); load = 0; run(200, 2, 0, 0); OUT(0, 0, 1);
    }

    for (int k = 0; k < 4; k++) {
        home("센서 이상", 300); OUT(1, 200, 2); load = bad[k]; run(600, 2, 0, 0); OUT(1, 200, 2);
        step(2, 0, 0); OUT(0, 0, 4); run(1000, 2, 0, 0); OUT(0, 0, 4);
        load = 300; run(99, 2, 0, 0); OUT(0, 0, 4); step(2, 0, 0); OUT(1, 200, 2);
        load = bad[k]; run(600, 2, 0, 0); load = 0; step(2, 0, 0); load = bad[k]; run(600, 2, 0, 0); OUT(1, 320, 2);
        name = "켜진 뒤 정상값 없음"; ctrl_init(); step(2, 0, 0); step(2, 1, 0); OUT(0, 0, 4);
        run(700, 2, 0, 0); OUT(0, 0, 4); load = 0; run(100, 2, 0, 0); OUT(1, 320, 2);
    }

    home("줄이라는데 안 줄임", 100); load = 300; meas = 320; step(2, 0, 0); OUT(1, 200, 2);
    run(50, 2, 0, 0); OUT(1, 200, 2); load = 441; step(2, 0, 0); OUT(0, 0, 1);
    home("초과 중 허용이 또 내려감", 100); load = 300; meas = 320; run(31, 2, 0, 0); load = 400; run(20, 2, 0, 0); OUT(1, 100, 2);
    step(2, 0, 0); OUT(0, 0, 1);

    home("세 번째 쉼은 5분", 0); rest_for(12000); OUT(1, 60, 2); rest_for(12000); OUT(1, 60, 2);
    rest_for(3000); OUT(0, 0, 4); step(2, 0, 0); OUT(1, 60, 2); run(15000, 2, 0, 0);
    rest_for(3000); OUT(0, 0, 4); step(2, 0, 0); OUT(1, 60, 2);
    home("딱 1시간", 0); rest_for(12000); rest_for(24000); rest_for(200); OUT(0, 0, 4);
    home("1시간 넘음", 0); rest_for(12000); rest_for(24001); rest_for(200); OUT(1, 60, 2);
    home("차를 바꿈", 0); rest_for(12000); rest_for(6000); step(0, 0, 0); step(2, 1, 0); rest_for(200); OUT(1, 60, 2);
    home("5분 쉬다 취소", 0); rest_for(1000); rest_for(1000); rest_for(200); OUT(0, 0, 4);
    step(2, 0, 1); load = 441; step(2, 1, 0); OUT(0, 0, 4); load = 440; run(100, 2, 0, 0); OUT(1, 60, 2);
}

/* 버그 신고: 집 한도가 10.0A보다 작으면 20A로 본다 */
static void limit_scenarios(void)
{
    static const int low[] = { 50, 0, 99 };
    for (int k = 0; k < 3; k++) {
        home("작은 한도, 충전 중", 0); limit = 200; step(2, 0, 0); OUT(1, 200, 2);
        limit = low[k]; for (int n = 0; n < 1000; n++) { step(2, 0, 0); OUT(1, 200, 2); }
        load = 140; step(2, 0, 0); OUT(1, 60, 2); load = 141; step(2, 0, 0); OUT(0, 0, 4);
        load = 0; run(99, 2, 0, 0); OUT(0, 0, 4); step(2, 0, 0); OUT(1, 200, 2);
        begin("작은 한도에서 시작"); cable = 320; limit = low[k]; step(2, 0, 0); step(2, 1, 0); OUT(1, 200, 2);
        cable = 160; step(2, 0, 0); OUT(1, 160, 2);
    }
    home("한도 경계", 0); limit = 100; run(200, 2, 0, 0); OUT(1, 100, 2);
    limit = 99; step(2, 0, 0); OUT(1, 101, 2); run(99, 2, 0, 0); OUT(1, 200, 2); run(50, 2, 0, 0); OUT(1, 200, 2);
    limit = 100; step(2, 0, 0); OUT(1, 100, 2);
}

/* 입력이 한동안 이어지는 무작위 실행. 드문 상태도 지났는지 센다. */
static void fuzz(void)
{
    long cut = 0, due = 0, need = 0, resume = 0, longr = 0, stale = 0;
    name = "무작위"; srand(1); ctrl_init();
    int car = 0, a = 0, x = 0;
    cable = 200; meas = 0; limit = 500; load = 0;
    for (long n = 0; n < 5000000; n++) {
        if (rand() % (n / 1000000 % 2 ? 600 : 150) == 0) car = rand() % 4;
        if (rand() % 40 == 0) a = !a;
        if (rand() % (x ? 10 : 200) == 0) x = !x;
        if (rand() % 500 == 0) cable = 60 + rand() % 261;
        if (rand() % 60 == 0) { meas = cable + 9 + rand() % 4; if (meas > 400) meas = 400; }
        if (n / 1000000 % 2) { if (rand() % 100) a = 0; if (rand() % 50) x = 0; }
        if (rand() % 3000 == 0) limit = rand() % 3 ? rand() % 1001 : 95 + rand() % 10;
        const int32_t held = load;
        if (rand() % 300 == 0) load = MIN(limit, 940) - 60 + rand() % 9 - 4 > 0 ? limit - 60 + rand() % 9 - 4 : 0;
        if (rand() % 300 == 0) load = rand() % 1001;
        if (rand() % 300 == 0) load = 0;
        if (rand() % 20000 == 0) load = rand() % 2 ? INT32_MIN : INT32_MAX;
        if ((held < 0 || held > 1000) && rand() % 900) load = held; /* 센서 이상은 오래 이어짐 */
        if (n / 1000000 == 3) { /* 오래 꽂아 두고 여유만 오르내림 */
            car = 2; x = 0; a = n % 5000 == 0; limit = 500; meas = 0;
            if (n % 700 == 0) load = 441; else if (n % 700 == 20) load = 100;
        }
        state_t p = s;
        step(car, a, x);
        resume += p.paused && s.relay; longr += p.long_rest && s.relay; stale += s.bad_ms == 60000;
        cut += s.over_ms > 5000; due += p.wait_ms == 59900; need += s.need_press && x && a;
        if (rand() % 100000 == 0) ctrl_init();
    }
    CHECK(cut > 100 && due > 10 && need > 100 && resume > 100 && longr > 10 && stale > 10);
    printf("무작위 500만 주기: 초과 차단 %ld, 60초 도달 %ld, 새로 눌러야 하는 상태의 동시 누름 %ld, 이음 %ld (5분 쉰 뒤 %ld), 센서 60초 %ld\n",
           cut, due, need, resume, longr, stale);
}

int main(void)
{
    scenarios();
    home_scenarios();
    limit_scenarios();
    fuzz();
    if (fails) printf("실패 %d건\n", fails); else puts("모두 통과");
    return fails != 0;
}

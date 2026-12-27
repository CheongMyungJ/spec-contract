/* 실행 (ctrl 폴더에서):
 *   cc -std=c99 -Wall -Wextra -I. tests/test_controller.c -o /tmp/t && /tmp/t
 * 내부 기억값의 계약도 확인하려고 controller.c를 직접 포함한다. */
#include "../controller.c"
#include <stdio.h>
#include <stdlib.h>

static int checks, fails;
#define CHECK(c) do { checks++; if (!(c)) { if (fails++ < 20) \
    printf("FAIL %s:%d %s\n", __func__, __LINE__, #c); } } while (0)

static ctrl_in_t in;
static ctrl_out_t o;
static void step(int car, int start, int stop)
{
    in.car_a = car; in.start_btn_a = start; in.stop_btn_a = stop;
    ctrl_step(&in, &o);
}
static void reset(void) { ctrl_init(); in.cable_a_da = 160; in.meas_a_da = 0;
    in.home_limit_da = 1000; in.home_load_da = 400; }
#define OUT(r, of, l) CHECK(o.relay_a == (r) && o.offer_a_da == (of) && o.lamp_a == (l))
static void charging(void) { reset(); step(2,0,0); OUT(0,0,1); step(2,1,0); OUT(1,160,2); }

static void test_basic(void)
{
    static const int cables[] = {60, 160, 320};
    charging(); step(2,0,0); OUT(1,160,2);
    for (int i = 0; i < 3; i++) { in.cable_a_da = cables[i]; step(2,0,0); OUT(1,cables[i],2); }
    step(3,0,0); OUT(0,0,3); step(2,0,0); OUT(0,0,1); step(2,1,0); CHECK(o.relay_a);
    step(0,0,0); OUT(0,0,0); step(2,0,0); OUT(0,0,1);
    /* 꽂기 전에 누른 시작은 기억하지 않는다 */
    reset(); step(0,0,0); step(0,1,0); step(2,1,0); OUT(0,0,1);
    /* 충전한 적 없어도 다 찼으면 완료 */
    reset(); step(0,0,0); step(3,0,0); OUT(0,0,3); step(3,1,0); OUT(0,0,3);
}
static void test_power_on_held(void)
{
    reset(); step(2,1,0); OUT(0,0,1); step(2,1,1); OUT(0,0,1); step(2,1,0); OUT(0,0,1);
    step(2,0,0); step(2,1,0); OUT(1,160,2);
    ctrl_init(); step(2,0,0); OUT(0,0,1); /* 충전 중 정전 */
}
static void test_stop(void)
{
    charging(); step(2,0,1); OUT(0,0,1); step(2,0,0); OUT(0,0,1);
    charging(); step(2,1,1); OUT(0,0,1); step(2,1,1); OUT(0,0,1); step(2,1,0); OUT(1,160,2);
    charging(); step(2,1,1); step(1,1,0); OUT(0,0,4);           /* 떼는 때 준비 안 됨 */
    charging(); step(2,1,1); step(0,1,1); step(2,1,0); OUT(0,0,1); /* 사이에 뽑음 */
    charging(); step(2,1,1); step(3,1,1); step(2,1,0); OUT(0,0,1); /* 사이에 다 참 */
    reset(); step(1,0,0); step(1,1,0); OUT(0,0,4); step(1,1,1); OUT(0,0,1); step(2,1,0); OUT(0,0,1);
}
static void test_wait(void)
{
    for (int n = 600; n <= 601; n++) {
        reset(); step(1,0,0); step(1,1,0); OUT(0,0,4);
        for (int i = 1; i < n; i++) { step(1,0,0); OUT(0,0,4); }
        step(2,0,0);
        if (n == 600) OUT(1,160,2); else OUT(0,0,1);
    }
    reset(); step(1,0,0); step(1,1,0);
    for (int i = 0; i < 600; i++) step(1,1,0);
    OUT(0,0,4); step(1,1,0); OUT(0,0,1);
    /* 다시 누르면 처음부터 센다 */
    reset(); step(1,0,0); step(1,1,0);
    for (int i = 0; i < 500; i++) step(1,0,0);
    step(1,1,0);
    for (int i = 0; i < 600; i++) { step(1,0,0); OUT(0,0,4); }
    step(1,0,0); OUT(0,0,1);
    reset(); step(1,0,0); step(1,1,0); step(0,0,0); OUT(0,0,0); step(2,0,0); OUT(0,0,1);
    reset(); step(1,0,0); step(1,1,0); step(3,0,0); OUT(0,0,3); step(2,0,0); OUT(0,0,1);
}
static void test_pause(void)
{
    charging(); step(1,0,0); OUT(0,0,1); step(2,0,0); OUT(0,0,1);
    charging(); step(2,0,0); step(1,1,0); OUT(0,0,4); step(2,0,0); OUT(1,160,2);
}
static void test_over(void)
{
    charging(); in.meas_a_da = 170;
    for (int i = 0; i < 200; i++) { step(2,0,0); OUT(1,160,2); }
    in.meas_a_da = 171;
    for (int i = 0; i < 50; i++) { step(2,0,0); OUT(1,160,2); }
    in.meas_a_da = 170; step(2,0,0); OUT(1,160,2);
    in.meas_a_da = 171;
    for (int i = 0; i < 50; i++) { step(2,0,0); OUT(1,160,2); }
    step(2,0,0); OUT(0,0,1);
    step(2,1,0); OUT(1,160,2);
    for (int i = 0; i < 50; i++) step(2,0,0);
    step(2,1,0); OUT(0,0,1);              /* 끊기는 주기의 시작은 버린다 */
    step(2,1,0); OUT(0,0,1);
    /* 케이블 값이 줄어든 주기에는 직전에 내준 값과 비교한다 */
    charging(); in.meas_a_da = 160; in.cable_a_da = 100; step(2,0,0); OUT(1,100,2);
    CHECK(s.over_count == 0); step(2,0,0); CHECK(s.over_count == 1);
}

static void home(int cable, int limit, int load)
{ reset(); in.cable_a_da = cable; in.home_limit_da = limit; in.home_load_da = load; step(2,0,0); step(2,1,0); }
static void load(int v) { in.home_load_da = v; step(2,0,0); }
static void run(int car, int n, int r, int l)
{ for (int i = 0; i < n; i++) { step(car,0,0); CHECK(o.relay_a == r && o.lamp_a == l); } }

static void test_home_offer(void)
{
    static const int c[][2] = {{100,300},{80,320},{0,320},{340,60}};
    for (int i = 0; i < 4; i++) { home(320, 400, c[i][0]); OUT(1,c[i][1],2); }
    home(320, 400, 100); load(200); OUT(1,200,2); load(340); OUT(1,60,2); load(341); OUT(0,0,4);
    home(320, 400, 200);
    for (int i = 1; i <= 100; i++) { load(100); OUT(1,200 + i,2); }
    load(100); OUT(1,300,2);
    home(320, 400, 200); for (int i = 0; i < 9; i++) load(100);
    load(250); OUT(1,150,2); load(100); OUT(1,151,2);
    in.home_limit_da = 350; load(250); OUT(1,100,2);
}
static void test_home_rest(void)
{
    home(320, 400, 100); load(341); OUT(0,0,4);
    in.home_load_da = 100; run(2, 99, 0, 4); step(2,0,0); OUT(1,300,2);
    load(341); in.home_load_da = 100; run(2, 50, 0, 4); load(341);
    in.home_load_da = 100; run(2, 99, 0, 4); step(2,0,0); OUT(1,300,2);
    /* 처음부터 모자라면 기한 없이 기다렸다가 이어서 한다 */
    home(320, 400, 350); OUT(0,0,4); CHECK(!s.paused); run(2, 36000, 0, 4);
    in.home_load_da = 100; run(2, 99, 0, 4); step(2,0,0); OUT(1,300,2);
    /* 충전한 적 없는 신청은 차를 60초만 기다린다 */
    home(320, 400, 350); run(1, 601, 0, 4); step(1,0,0); OUT(0,0,1);
    /* 쉬는 중에는 차가 준비 안 됨이어도 신청을 살려 둔다 */
    home(320, 400, 100); load(341); run(1, 36000, 0, 4);
    in.home_load_da = 100; run(1, 200, 0, 4); step(2,0,0); OUT(1,300,2);
    /* 모자람과 차의 멈춤이 겹치면 끝낸다 */
    home(320, 400, 100); in.home_load_da = 341; step(1,0,0); OUT(0,0,1);
    /* 정지하고 새로 시작하면 남은 10초는 없다.  */
    home(320, 400, 100); load(341); in.home_load_da = 100; run(2, 30, 0, 4);
    step(2,0,1); OUT(0,0,1); step(2,0,0); step(2,1,0); OUT(1,300,2);
    /* 쉬는 중에 시작을 누른 채 정지했다 떼면 시작하지 않는다 */
    home(320, 400, 100); load(341); in.home_load_da = 100; step(2,1,1); step(2,1,0); OUT(0,0,1);
    /* 쉬는 중에 다 차거나 뽑음 */
    home(320, 400, 100); load(341); step(3,0,0); OUT(0,0,3); load(100); OUT(0,0,1);
    home(320, 400, 100); load(341); step(0,0,0); OUT(0,0,0); load(100); OUT(0,0,1);
}
/* 버그 신고 1, 2: 집 한도 입력이 10.0A보다 작으면 20.0A로 본다 */
static void test_low_limit(void)
{
    static const int low[] = {0, 50, 59, 60, 99};
    for (int i = 0; i < 5; i++) {
        home(320, low[i], 0); OUT(1,200,2);
        home(320, 200, 0); in.home_limit_da = low[i];
        for (int k = 0; k < 300; k++) { step(2,0,0); OUT(1,200,2); }
        load(140); OUT(1,60,2); load(141); OUT(0,0,4);
        home(160, low[i], 0); OUT(1,160,2);
    }
    home(320, 100, 0); OUT(1,100,2); run(2, 300, 1, 2); OUT(1,100,2);
    in.home_limit_da = 99;
    for (int k = 1; k <= 100; k++) { step(2,0,0); OUT(1,100 + k,2); }
    step(2,0,0); OUT(1,200,2); in.home_limit_da = 100; step(2,0,0); OUT(1,100,2);
    home(320, 100, 41); OUT(0,0,4);
}
/* 버그 신고 3: 충전하다가 쉬는 중에 시작 버튼을 누르면 취소한다 */
static void test_rest_cancel(void)
{
    for (int car = 1; car <= 2; car++) for (int back = 0; back <= 99; back += 33) {
        home(320, 400, 100); load(341); run(car, 20, 0, 4);
        if (back) { in.home_load_da = 100; run(car, back, 0, 4); }  /* 여유가 돌아온 뒤 10초 사이도 쉬는 중 */
        step(car,1,0); OUT(0,0,1); in.home_load_da = 100;
        for (int k = 0; k < 300; k++) { step(2,1,0); OUT(0,0,1); }  /* 계속 누르고 있어도 */
        run(2, 4000, 0, 1);
        step(2,1,0); OUT(1,300,2);                                  /* 새로 시작하면 충전 */
    }
    /* 충전 시작 때부터 계속 눌려 있던 버튼은 새로 누른 것이 아니다 */
    home(320, 400, 100); in.home_load_da = 341; step(2,1,0); OUT(0,0,4); step(2,1,0); OUT(0,0,4);
    in.home_load_da = 100; for (int k = 0; k < 99; k++) { step(2,1,0); OUT(0,0,4); } step(2,1,0); OUT(1,300,2);
    /* 충전한 적 없이 기다리는 신청은 다시 눌러도 그대로이다 */
    home(320, 400, 350); step(2,0,0); step(2,1,0); OUT(0,0,4); in.home_load_da = 100; run(2, 99, 0, 4); step(2,0,0); OUT(1,300,2);
}
static void test_sensor(void)
{
    static const int bad[] = {-1, 1001, INT32_MIN, INT32_MAX};
    for (int i = 0; i < 4; i++) {
        home(320, 400, 200); in.home_load_da = bad[i];
        for (int k = 0; k < 600; k++) { step(2,0,0); OUT(1,200,2); }
        step(2,0,0); OUT(0,0,4); run(1, 1000, 0, 4); CHECK(s.rest_age1 == 36001);
        in.home_load_da = 200; run(2, 99, 0, 4); step(2,0,0); OUT(1,200,2);
        home(320, 400, bad[i]); OUT(0,0,4); run(2, 700, 0, 4);
    }
    home(320, 400, 100); step(2,0,1); in.home_load_da = -1; run(2, 298, 0, 1);
    step(2,1,0); OUT(1,300,2);                   /* 60초 안의 새 시작 */
    in.home_limit_da = 350; step(2,0,0); OUT(1,250,2); /* 센서가 이상해도 한도는 따라간다 */
}
/* 충전 중에서 시작해 모자라 쉬고 10초 뒤 다시 충전. 101주기 */
static void short_rest(void) { load(341); OUT(0,0,4); in.home_load_da = 100; run(2, 99, 0, 4); step(2,0,0); OUT(1,300,2); }
static void test_long_rest(void)
{
    home(320, 400, 100); short_rest(); run(2, 600, 1, 2); short_rest(); run(2, 600, 1, 2);
    load(341); OUT(0,0,4); in.home_load_da = 100; run(2, 2999, 0, 4); step(2,0,0); OUT(1,300,2);
    /* 5분 중에 정지했다 새로 시작해도 기다린다 */
    load(341); in.home_load_da = 100; run(2, 1000, 0, 4); step(2,0,1); step(2,0,0);
    step(2,1,0); OUT(0,0,4); run(2, 1996, 0, 4); step(2,0,0); OUT(1,300,2);
    /* 첫 쉼에서 정확히 1시간이면 세 번째, 넘으면 아니다 */
    for (int gap = 36000; gap <= 36001; gap++) {
        home(320, 400, 100); short_rest(); short_rest(); run(2, gap - 202 + 0, 1, 2);
        CHECK(s.rest_age2 == gap - 1);
        if (gap == 36001) short_rest();
        else { load(341); in.home_load_da = 100; run(2, 2999, 0, 4); step(2,0,0); OUT(1,300,2); }
    }
    /* 차를 뽑으면 지운다 */
    home(320, 400, 100); short_rest(); short_rest(); step(0,0,0); step(2,0,0); step(2,1,0); short_rest();
    /* 센서 때문에 쉰 것은 세지 않는다 */
    home(320, 400, 100); short_rest(); short_rest();
    in.home_load_da = -1; run(2, 600, 1, 2); run(2, 1, 0, 4); in.home_load_da = 100; run(2, 99, 0, 4); step(2,0,0); OUT(1,300,2);
    load(341); in.home_load_da = 100; run(2, 2999, 0, 4); step(2,0,0); OUT(1,300,2);
}
static void test_home_over(void)
{
    home(320, 400, 80); in.meas_a_da = 320; load(200); OUT(1,200,2);
    for (int i = 0; i < 50; i++) { step(2,0,0); OUT(1,200,2); }
    step(2,0,0); OUT(0,0,1); in.meas_a_da = 0; run(2, 200, 0, 1); step(2,1,0); OUT(1,200,2);
    home(320, 400, 80); load(200); in.meas_a_da = 210; run(2, 200, 1, 2);
    /* 줄이는 중에 또 줄어도 이어서 센다 */
    home(320, 400, 80); in.meas_a_da = 320; load(200); run(2, 25, 1, 2); in.home_load_da = 250;
    run(2, 25, 1, 2); run(2, 1, 0, 1);
}

/* 임의 입력에서 문서의 계약과 성질 전부를 확인한다. */
static void test_random(void)
{
    long relays = 0, trips = 0, expiries = 0, resumes = 0, rests = 0, longs = 0, ups = 0, blinds = 0, autos = 0, cancels = 0;
    srand(1);
    for (int run = 0; run < 300; run++) {
        reset(); in.car_a = in.start_btn_a = in.stop_btn_a = 0;
        int rate = run % 3 == 0 ? 3 : run % 3 == 1 ? 40 : 700;
        bool pstop = false; int pcar = 0;
        bool calm = run % 2; /* 차와 버튼은 드물게, 집 전류는 자주 바뀐다 */
        for (int i = 0; i < 10000; i++) {
            if (rand() % (calm ? 3000 : rate) == 0) in.car_a = rand() % 4;
            if (rand() % (calm ? 3000 : rate) == 0) in.start_btn_a = rand() % 2;
            if (rand() % (calm ? 3000 : rate) == 0) in.stop_btn_a = rand() % 4 == 0;
            if (rand() % rate == 0) in.cable_a_da = 60 + rand() % 261;
            if (rand() % rate == 0) in.meas_a_da = calm ? 0 : rand() % 401;
            if (rand() % (rate * 10) == 0) in.home_limit_da = rand() % 4 ? 400 : rand() % 1001;
            if (rand() % (rate * 4) == 0) in.home_load_da = rand() % 8 == 0 ? (rand() % 2 ? -1 - rand() % 9 : 1001 + rand() % 9)
                                                      : rand() % 3 ? rand() % 401 : 335 + rand() % 10;
            state_t p = s;
            ctrl_step(&in, &o);
            int car = in.car_a, R = o.relay_a, F = o.offer_a_da, L = o.lamp_a;
            bool st = in.start_btn_a, sp = in.stop_btn_a, plug = car == 1 || car == 2;
            bool press = st && !sp && (!p.start_held || p.stopped);
            bool ov = p.relay && in.meas_a_da > p.offer_da + 10;
            int oc = ov ? (p.over_count + 1 < 51 ? p.over_count + 1 : 51) : 0;
            int wc = p.session && pcar == 1 && !p.paused && !press ? (p.wait_count + 1 < 601 ? p.wait_count + 1 : 601) : 0;
            bool trip = oc > 50;
            int H = in.home_load_da, lim = in.home_limit_da < 100 ? 200 : in.home_limit_da;
            bool hb = H < 0 || H > 1000;
#define MIN(a,b) ((a) < (b) ? (a) : (b))
            int ll = hb ? p.last_load_da : H, bc = hb ? MIN(p.bad_count + 1, 601) : 0;
            bool sh = bc > 600 || lim - ll < 60, ok = !hb && lim - H >= 60, cancel = p.paused && press;
            cancels += cancel;
            bool rs = p.relay && sh && car == 2 && !sp && !trip, lack = rs && bc <= 600;
            bool block = s.long_rest && s.rest_age1 < 3000;
            CHECK(s.last_load_da == ll && s.bad_count == bc);               /* 028 029 */
            CHECK(s.hold_count == (!s.session ? 0 : sh ? 100 : p.hold_count > 0 ? p.hold_count - 1 : 0)); /* 026 027 */
            CHECK(s.rest_age1 == (car == 0 ? 36001 : lack ? 0 : MIN(p.rest_age1 + 1, 36001)));  /* 030 */
            CHECK(s.rest_age2 == (car == 0 ? 36001 : MIN((lack ? p.rest_age1 : p.rest_age2) + 1, 36001))); /* 031 */
            CHECK(s.long_rest == (car != 0 && (lack ? p.rest_age2 < 36000 : p.long_rest))); /* 032 */
            CHECK(s.paused == (s.session && !R && (rs || p.paused)));       /* 033 034 */
            CHECK(s.room_da == (!R ? 0 : p.relay ? MIN(lim - ll, p.room_da + 1) : lim - ll)); /* 035 036 */
            CHECK(F <= in.cable_a_da);                                      /* P4 */
            CHECK(!(F > 0 && !hb) || H + F <= lim);                         /* P11 */
            CHECK(!(F > 0) || (bc <= 600 && ll + F <= lim));                /* P17 */
            CHECK(!R || F == in.cable_a_da || ll + F == lim || (p.relay && F == p.room_da + 1)); /* P13 */
            CHECK(!(p.relay && car == 2 && !sp && ok && !trip) || R);       /* P14 */
            CHECK(!(p.session && !cancel && pcar == 2 && car == 2 && !sp && !trip) || s.session); /* P15 */
            CHECK(!(p.session && !p.relay && s.session && car == 2 && ok && !R)
                  || s.hold_count < p.hold_count || block);                 /* P16 */
            CHECK(!(p.paused && !cancel && plug && !sp) || s.session);                 /* P18 */
            rests += lack; longs += lack && s.long_rest; ups += p.relay && R && F == p.offer_da + 1;
            blinds += rs && !lack; autos += p.paused && R; pcar = car;
            CHECK(s.start_held == st);                                      /* 001 */
            CHECK(cancel ? !s.session : (!(press && plug && !trip) || s.session));                /* 002 */
            CHECK(!sp || (!s.session && !R && F == 0));                     /* 003 P2 */
            CHECK(plug || !s.session);                                      /* 004 005 */
            CHECK(s.over_count == oc && s.wait_count == wc);                /* 006 021 */
            CHECK(!(trip || wc > 600) || !s.session);                       /* 007 022 */
            CHECK(R == (s.session && car == 2 && !sh && s.hold_count == 0 && !block) && s.relay == R);          /* 010 019 */
            CHECK(F == (R ? MIN(in.cable_a_da, s.room_da) : 0) && s.offer_da == F);         /* 011 013 P4 */
            CHECK(F == 0 || F >= 60);                                       /* 012 P6 */
            CHECK(L == (car == 0 ? 0 : car == 3 ? 3 : R ? 2 : s.session ? 4 : 1)); /* 014-018 P7 */
            CHECK(!(p.relay && car == 1 && !press) || !s.session);          /* 020 */
            CHECK(s.stopped == (sp && plug && (p.stopped || (p.relay && !trip)))); /* 023 */
            /* 언급이 없으면 신청은 이전 값 유지 */
            CHECK(cancel || (press && plug && !trip) || sp || !plug || trip || wc > 600
                  || (p.relay && car == 1) || s.session == p.session);
            CHECK(!(pstop && !st) || !R);                                   /* P1 */
            CHECK(!(R && !p.relay) || (car == 2 && (press || (p.session && wc <= 600)))); /* P3 */
            CHECK(!(p.relay && p.over_count >= 50 && ov) || !R);            /* P5 */
            CHECK(!(press && !cancel && car == 2 && !trip && ok && p.hold_count == 0 && !block) || (R && F > 0));           /* P8 */
            CHECK(!(p.relay && !R && !sh && !press) || !s.session);                /* P9 */
            CHECK(!(R && !p.relay && p.start_held && !p.session) || (p.stopped && !sp)); /* P10 */
            relays += R; trips += trip; expiries += wc > 600; resumes += R && p.stopped;
            pstop = sp;
        }
    }
    printf("random: relay %ld, trip %ld, expiry %ld, resume %ld\n", relays, trips, expiries, resumes);
    printf("random: rest %ld, long %ld, ramp %ld, sensor rest %ld, auto resume %ld\n", rests, longs, ups, blinds, autos);
    CHECK(relays && trips && expiries && resumes && rests && longs && ups && blinds && autos && cancels);
}

int main(void)
{
    test_basic(); test_power_on_held(); test_stop(); test_wait(); test_pause(); test_over();
    test_home_offer(); test_home_rest(); test_low_limit(); test_rest_cancel(); test_sensor(); test_long_rest(); test_home_over(); test_random();
    printf("%d checks, %d failures\n", checks, fails);
    return fails != 0;
}

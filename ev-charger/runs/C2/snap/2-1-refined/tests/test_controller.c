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
static void reset(void) { ctrl_init(); in.cable_a_da = 160; in.meas_a_da = 0; }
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

/* 임의 입력에서 문서의 계약과 성질 전부를 확인한다. */
static void test_random(void)
{
    long relays = 0, trips = 0, expiries = 0, resumes = 0;
    srand(1);
    for (int run = 0; run < 300; run++) {
        reset(); in.car_a = in.start_btn_a = in.stop_btn_a = 0;
        int rate = run % 3 == 0 ? 3 : run % 3 == 1 ? 40 : 700;
        bool pstop = false;
        for (int i = 0; i < 10000; i++) {
            if (rand() % rate == 0) in.car_a = rand() % 4;
            if (rand() % rate == 0) in.start_btn_a = rand() % 2;
            if (rand() % rate == 0) in.stop_btn_a = rand() % 4 == 0;
            if (rand() % rate == 0) in.cable_a_da = 60 + rand() % 261;
            if (rand() % rate == 0) in.meas_a_da = rand() % 401;
            state_t p = s;
            ctrl_step(&in, &o);
            int car = in.car_a, R = o.relay_a, F = o.offer_a_da, L = o.lamp_a;
            bool st = in.start_btn_a, sp = in.stop_btn_a, plug = car == 1 || car == 2;
            bool press = st && !sp && (!p.start_held || p.stopped);
            bool ov = p.relay && in.meas_a_da > p.offer_da + 10;
            int oc = ov ? (p.over_count + 1 < 51 ? p.over_count + 1 : 51) : 0;
            int wc = p.session && !p.relay && !press ? (p.wait_count + 1 < 601 ? p.wait_count + 1 : 601) : 0;
            bool trip = oc > 50;
            CHECK(s.start_held == st);                                      /* 001 */
            CHECK(!(press && plug && !trip) || s.session);                  /* 002 */
            CHECK(!sp || (!s.session && !R && F == 0));                     /* 003 P2 */
            CHECK(plug || !s.session);                                      /* 004 005 */
            CHECK(s.over_count == oc && s.wait_count == wc);                /* 006 021 */
            CHECK(!(trip || wc > 600) || !s.session);                       /* 007 022 */
            CHECK(R == (s.session && car == 2) && s.relay == R);            /* 010 019 */
            CHECK(F == (R ? in.cable_a_da : 0) && s.offer_da == F);         /* 011 013 P4 */
            CHECK(F == 0 || F >= 60);                                       /* 012 P6 */
            CHECK(L == (car == 0 ? 0 : car == 3 ? 3 : R ? 2 : s.session ? 4 : 1)); /* 014-018 P7 */
            CHECK(!(p.relay && car == 1 && !press) || !s.session);          /* 020 */
            CHECK(s.stopped == (sp && plug && (p.stopped || (p.relay && !trip)))); /* 023 */
            /* 언급이 없으면 신청은 이전 값 유지 */
            CHECK((press && plug && !trip) || sp || !plug || trip || wc > 600
                  || (p.relay && car == 1) || s.session == p.session);
            CHECK(!(pstop && !st) || !R);                                   /* P1 */
            CHECK(!(R && !p.relay) || (car == 2 && (press || (p.session && wc <= 600)))); /* P3 */
            CHECK(!(p.relay && p.over_count >= 50 && ov) || !R);            /* P5 */
            CHECK(!(press && car == 2 && !trip) || (R && F > 0));           /* P8 */
            CHECK(!(p.relay && !R && !press) || !s.session);                /* P9 */
            CHECK(!(R && !p.relay && p.start_held && !p.session) || (p.stopped && !sp)); /* P10 */
            relays += R; trips += trip; expiries += wc > 600; resumes += R && p.stopped;
            pstop = sp;
        }
    }
    printf("random: relay %ld, trip %ld, expiry %ld, resume %ld\n", relays, trips, expiries, resumes);
    CHECK(relays && trips && expiries && resumes);
}

int main(void)
{
    test_basic(); test_power_on_held(); test_stop(); test_wait(); test_pause(); test_over(); test_random();
    printf("%d checks, %d failures\n", checks, fails);
    return fails != 0;
}

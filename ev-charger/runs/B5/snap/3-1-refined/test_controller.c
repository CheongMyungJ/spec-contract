/* 빌드와 실행: cc -std=c99 -Wall -Wextra controller.c test_controller.c -o /tmp/t && /tmp/t
 * ex 번호는 requirements.md 6장의 번호이다. */
#include "controller.h"
#include <stdio.h>
#include <stdlib.h>

static ctrl_in_t in;
static int fails, checks;

static void reset(void)
{
    ctrl_out_t o;
    in = (ctrl_in_t){0, 0, 0, 200, 0, 1000, 0};
    ctrl_init();
    ctrl_step(&in, &o);
}

static void check(int line, int n, int relay, int offer, int lamp)
{
    for (int i = 0; i < n; i++) {
        ctrl_out_t o = {-1, -1, -1};
        ctrl_step(&in, &o);
        checks++;
        if (o.relay_a != relay || o.offer_a_da != offer || o.lamp_a != lamp) {
            printf("FAIL line %d cycle %d: %d/%d/%d, want %d/%d/%d\n", line, i,
                   (int)o.relay_a, (int)o.offer_a_da, (int)o.lamp_a, relay, offer, lamp);
            fails++;
            return;
        }
    }
}
#define NONE(n) check(__LINE__, n, 0, 0, 0)
#define PLUG(n) check(__LINE__, n, 0, 0, 1)
#define CHG(n, a) check(__LINE__, n, 1, a, 2)
#define DONE(n) check(__LINE__, n, 0, 0, 3)
#define WAIT(n) check(__LINE__, n, 0, 0, 4)

/* 시작을 누른 채 충전 중(ex3) / 뗀 뒤 충전 중(ex4) */
static void charging_held(void) { reset(); in.car_a = 2; in.start_btn_a = 1; CHG(1, 200); }
static void charging(void) { charging_held(); in.start_btn_a = 0; CHG(3, 200); }
/* 누른 주기가 0초인 대기 */
static void waiting(void) { reset(); in.car_a = 1; in.start_btn_a = 1; WAIT(1); in.start_btn_a = 0; }

static void examples(void)
{
    /* 1, 2 */
    reset(); in.start_btn_a = 1; NONE(2); in.car_a = 2; PLUG(5);
    /* 5 */
    charging(); in.stop_btn_a = 1; PLUG(3); in.stop_btn_a = 0; PLUG(3);
    /* 6 */
    charging_held(); in.stop_btn_a = 1; PLUG(5); in.stop_btn_a = 0; CHG(3, 200);
    /* 7 */
    charging_held(); in.stop_btn_a = 1; PLUG(2); in.start_btn_a = 0; PLUG(2);
    in.stop_btn_a = 0; PLUG(3);
    /* 7 변형: 뗐다가 다시 눌러도 예약은 살아나지 않는다 */
    charging_held(); in.stop_btn_a = 1; PLUG(2); in.start_btn_a = 0; PLUG(1);
    in.start_btn_a = 1; PLUG(2); in.stop_btn_a = 0; PLUG(3);
    /* 8 */
    reset(); in.car_a = 2; PLUG(1); in.start_btn_a = in.stop_btn_a = 1; PLUG(2);
    in.stop_btn_a = 0; PLUG(3);
    /* 8 변형: 충전 중에 동시에 누름 */
    charging(); in.start_btn_a = in.stop_btn_a = 1; PLUG(2); in.stop_btn_a = 0; PLUG(3);
    /* 9 */
    charging(); in.stop_btn_a = 1; PLUG(2); in.start_btn_a = 1; PLUG(2);
    in.stop_btn_a = 0; PLUG(3);
    /* 10, 11 */
    charging(); in.car_a = 3; DONE(3); in.car_a = 2; PLUG(3); in.start_btn_a = 1; CHG(1, 200);
    /* 12 */
    charging(); in.car_a = 3; DONE(1); in.car_a = 0; NONE(2);
    /* 13, 정지가 눌려 있어도 완료 */
    reset(); in.car_a = 3; DONE(2); in.stop_btn_a = 1; DONE(1);
    /* 14, 15 */
    waiting(); WAIT(599); in.car_a = 2; CHG(2, 200);
    /* 16 */
    waiting(); WAIT(600); in.car_a = 2; PLUG(3);
    waiting(); WAIT(600); PLUG(1); in.car_a = 2; PLUG(3);
    /* 17 */
    waiting(); WAIT(1); in.stop_btn_a = 1; PLUG(1); in.stop_btn_a = 0; PLUG(1);
    in.car_a = 2; PLUG(3);
    /* 18 */
    charging(); in.car_a = 1; PLUG(2); in.car_a = 2; PLUG(3);
    /* 19 */
    charging(); in.car_a = 0; NONE(1); in.car_a = 2; PLUG(3);
    /* 20, 21 */
    reset(); in.car_a = 2; in.start_btn_a = 1; in.cable_a_da = 60; CHG(2, 60);
    reset(); in.car_a = 2; in.start_btn_a = 1; in.cable_a_da = 59; PLUG(2);
    in.cable_a_da = 200; PLUG(2);
    /* 상한 */
    reset(); in.car_a = 2; in.start_btn_a = 1; in.cable_a_da = 320; CHG(2, 320);
    in.cable_a_da = 321; PLUG(1);
    /* 22, 23 */
    charging(); in.cable_a_da = 130; CHG(2, 130);
    charging(); in.cable_a_da = 50; PLUG(1); in.cable_a_da = 200; PLUG(3);
    /* 24 */
    in = (ctrl_in_t){2, 1, 0, 200, 0, 1000, 0}; ctrl_init(); PLUG(3);
    in.start_btn_a = 0; PLUG(1); in.start_btn_a = 1; CHG(1, 200);
    /* 25 */
    charging(); in.meas_a_da = 210; CHG(200, 200);
    /* 26, 27 */
    charging(); in.meas_a_da = 211; CHG(51, 200); PLUG(2);
    in.start_btn_a = 1; CHG(1, 200); CHG(51, 200); PLUG(1);
    /* 28 */
    charging(); in.meas_a_da = 211; CHG(50, 200); in.meas_a_da = 210; CHG(1, 200);
    in.meas_a_da = 211; CHG(51, 200); PLUG(1);
    /* 29 */
    waiting(); in.start_btn_a = 1; WAIT(300); in.stop_btn_a = 1; PLUG(4);
    in.stop_btn_a = 0; WAIT(601); PLUG(1);
}

static void extras(void)
{
    /* 케이블이 내려간 주기의 측정값은 직전 출력(200)과 비교한다 */
    charging(); in.cable_a_da = 100; in.meas_a_da = 205; CHG(1, 100); CHG(51, 100); PLUG(1);
    /* 대기 중 다시 누르면 60초를 새로 잰다. 601주기째의 새 누름은 새 요청이다 */
    waiting(); WAIT(500); in.start_btn_a = 1; WAIT(1); in.start_btn_a = 0; WAIT(600); PLUG(1);
    waiting(); WAIT(600); in.start_btn_a = 1; WAIT(601); PLUG(1);
    /* 이전 충전의 초과 기록은 새 충전으로 넘어가지 않는다 */
    charging_held(); in.meas_a_da = 211; CHG(40, 200); in.stop_btn_a = 1; PLUG(1);
    in.stop_btn_a = 0; CHG(1, 200); CHG(51, 200); PLUG(1);
    /* 범위 밖 car는 차 없음 */
    charging(); in.car_a = 4; NONE(1); in.car_a = -1; NONE(1); in.car_a = 2; PLUG(1);
    /* 예약은 R1, R2, R4에서 사라진다 */
    for (int k = 0; k < 3; k++) {
        charging_held(); in.stop_btn_a = 1; PLUG(1);
        if (k == 0) { in.car_a = 0; NONE(1); }
        if (k == 1) { in.car_a = 3; DONE(1); }
        if (k == 2) { in.stop_btn_a = 0; in.cable_a_da = 59; PLUG(1); }
        in.car_a = 2; in.cable_a_da = 200; PLUG(1); in.stop_btn_a = 0; PLUG(2);
    }
    /* 정지 중 케이블이 잠시 비정상이어도 R3이 먼저이므로 예약은 남는다 */
    charging_held(); in.stop_btn_a = 1; in.cable_a_da = 0; PLUG(2);
    in.cable_a_da = 200; PLUG(1); in.stop_btn_a = 0; CHG(1, 200);
    /* 완료 중 누른 시작은 기억하지 않는다 */
    reset(); in.car_a = 3; DONE(1); in.start_btn_a = 1; DONE(1); in.car_a = 2; PLUG(2);
}

/* 한도 lim, 사용량 load에서 시작을 누르기 직전 */
static void home(int lim, int load) { reset(); in.car_a = 2; in.home_limit_da = lim; in.home_load_da = load; }
#define PRESS() (in.start_btn_a = 1)
#define RELEASE() (in.start_btn_a = 0)
static void ramp(int line, int from, int to) { for (int a = from; a <= to; a++) check(line, 1, 1, a, 2); }
#define RAMP(from, to) ramp(__LINE__, from, to)
static void ex30(void) { home(300, 150); PRESS(); CHG(1, 150); RELEASE(); CHG(1, 150); }
static void ex35(void) { home(300, 250); PRESS(); WAIT(1); RELEASE(); WAIT(5); }

static void home_examples(void)
{
    /* 31 */
    ex30(); in.home_load_da = 50; RAMP(151, 200); CHG(50, 200);
    /* 32, 33, 34 */
    ex30(); in.home_load_da = 240; CHG(3, 60); in.home_load_da = 241; WAIT(700);
    in.home_load_da = 240; WAIT(100); CHG(5, 60);
    ex30(); in.home_load_da = 241; WAIT(700); in.home_load_da = 240; WAIT(99);
    in.home_load_da = 241; WAIT(1); in.home_load_da = 240; WAIT(100); CHG(5, 60);
    /* 35 */
    ex35(); in.home_load_da = 100; WAIT(100); CHG(3, 200);
    /* 36, 52 */
    ex35(); in.home_load_da = 100; WAIT(30); PRESS(); PLUG(200); RELEASE(); PLUG(1); PRESS(); CHG(2, 200);
    /* 36 변형: 10초를 채운 바로 그 주기에 눌러도 취소가 우선 */
    ex35(); in.home_load_da = 100; WAIT(100); PRESS(); PLUG(200);
    /* 37 */
    home(300, 250); in.car_a = 1; PRESS(); WAIT(1); RELEASE(); WAIT(599); in.car_a = 2; WAIT(300);
    in.home_load_da = 100; WAIT(100); CHG(2, 200);
    /* 38, 39, 40 */
    ex35(); in.stop_btn_a = 1; PLUG(2); in.stop_btn_a = 0; PLUG(1); in.home_load_da = 100; PLUG(200);
    ex35(); in.car_a = 0; NONE(1); in.car_a = 2; PLUG(1); in.home_load_da = 100; PLUG(200);
    ex35(); in.car_a = 3; DONE(2);
    /* 41, 42 */
    ex35(); in.car_a = 1; WAIT(700); in.home_load_da = 100; WAIT(150); in.car_a = 2; CHG(2, 200);
    ex35(); in.car_a = 1; WAIT(700); in.home_load_da = 100; WAIT(30); in.car_a = 2; WAIT(70); CHG(2, 200);
    /* 43, 44 */
    for (int k = 0; k < 2; k++) {
        ex30(); in.home_load_da = k ? 1001 : -1; CHG(601, 150); WAIT(700);
        in.home_load_da = 150; WAIT(100); CHG(2, 150);
    }
    /* 43 변형: 한 주기라도 정상이면 다시 잰다 */
    ex30(); in.home_load_da = -1; CHG(601, 150); in.home_load_da = 150; CHG(1, 150);
    in.home_load_da = -1; CHG(601, 150); WAIT(1);
    /* 45, 46 */
    ex30(); in.home_load_da = -1; CHG(300, 150); in.home_load_da = 200; CHG(2, 100);
    ex30(); in.home_load_da = -1; CHG(5, 150); in.home_limit_da = 250; CHG(2, 100);
    /* 47 */
    home(300, -1); PRESS(); WAIT(1); RELEASE(); WAIT(20); in.home_load_da = 100; WAIT(100); CHG(2, 200);
    /* 47 변형: 직전에 정상값이 있었어도 시작하지 않는다 */
    home(300, 100); PLUG(3); in.home_load_da = -1; PRESS(); WAIT(5);
    /* 48, 49 */
    home(300, 100); PRESS(); in.meas_a_da = 200; CHG(5, 200); in.home_load_da = 150; CHG(52, 150); PLUG(2);
    home(300, 100); PRESS(); in.meas_a_da = 200; CHG(5, 200); in.home_load_da = 150; CHG(20, 150);
    in.meas_a_da = 160; CHG(200, 150);
    /* 50 */
    home(300, 100); PRESS(); in.meas_a_da = 210; CHG(200, 200);
    /* 51 */
    home(300, 100); PRESS(); CHG(3, 200); in.home_load_da = 200; CHG(1, 100); in.home_load_da = 100;
    RAMP(101, 200); CHG(5, 200);
    /* 53, 54, 55 */
    ex35(); PRESS(); PLUG(1); RELEASE(); in.home_load_da = 100; PLUG(200);
    ex35(); in.car_a = 1; WAIT(2); PRESS(); PLUG(2);
    home(300, 250); PRESS(); WAIT(300); in.home_load_da = 100; WAIT(100); CHG(2, 200);
    /* 56, 60 */
    home(100, 0); in.cable_a_da = 320; PRESS(); CHG(3, 100); in.home_limit_da = 99; RAMP(101, 200); CHG(3, 200);
    /* 57 */
    static const int bad[] = {99, 0, -1, 1001, INT32_MIN, INT32_MAX};
    for (int k = 0; k < 6; k++) { home(bad[k], 0); in.cable_a_da = 320; PRESS(); CHG(2, 200); }
    /* 58, 59 */
    home(0, 141); in.cable_a_da = 320; PRESS(); WAIT(2);
    home(300, 50); in.cable_a_da = 320; PRESS(); CHG(2, 250); in.home_limit_da = 0; CHG(700, 150);

    /* 케이블 값이 커져도 0.1A씩 */
    charging(); in.cable_a_da = 130; CHG(1, 130); in.cable_a_da = 200; RAMP(131, 200);
    /* 쉼에서 시작을 누른 채 정지: 떼는 주기에 새 요청이며 10초를 기다리지 않는다 */
    home(300, 250); PRESS(); WAIT(3); in.stop_btn_a = 1; PLUG(2); in.home_load_da = 100; PLUG(1);
    in.stop_btn_a = 0; CHG(1, 200);
    /* 쉼에서 케이블 비정상이면 끝 */
    ex35(); in.cable_a_da = 59; PLUG(1); in.cable_a_da = 200; in.home_load_da = 0; PLUG(200);
    /* 초과로 끊는 주기에 여유도 모자라면 종료가 우선 */
    charging(); in.meas_a_da = 211; CHG(51, 200); in.home_load_da = 1000; PLUG(2);
    /* 쉼에서 이어 하면 이전 초과 기록은 버린다 */
    home(300, 100); PRESS(); CHG(1, 200); in.meas_a_da = 211; CHG(40, 200); in.home_load_da = 300; WAIT(1);
    in.home_load_da = 100; WAIT(100); CHG(52, 200); PLUG(1);
}

/* 충전 중 여유가 low주기 동안 모자랐다가 돌아옴. 쉬기 시작한 주기에서 off주기 뒤 충전 */
static void dip(int line, int low, int off)
{
    in.home_load_da = 250; check(line, low, 0, 0, 4);
    in.home_load_da = 100; check(line, off - low, 0, 0, 4); check(line, 1, 1, 200, 2);
}
#define DIP(low, off) dip(__LINE__, low, off)
static void start100(void) { home(300, 100); PRESS(); CHG(1, 200); RELEASE(); }

static void long_rest(void)
{
    /* 세 번째는 쉬기 시작한 때부터 정확히 5분. 네 번째도 1시간 안에 세 번째이면 같다 */
    start100(); DIP(20, 120); DIP(20, 120); DIP(20, 3000); DIP(20, 3000);
    /* 5분이 지났어도 여유는 10초 이어져야 한다 */
    start100(); DIP(20, 120); DIP(20, 120); DIP(2950, 3050); DIP(4000, 4100);
    /* 1시간 경계: 첫 쉼에서 정확히 36000주기 뒤는 1시간 안, 36001주기 뒤는 밖 */
    start100(); DIP(20, 120); DIP(20, 120); CHG(36000 - 242, 200); DIP(20, 3000);
    start100(); DIP(20, 120); DIP(20, 120); CHG(36001 - 242, 200); DIP(20, 120); DIP(20, 120); DIP(20, 3000);
    /* 처음부터 여유가 없던 쉼과 센서 이상으로 쉰 것은 세지 않고, 10초면 이어 간다 */
    ex35(); in.home_load_da = 100; WAIT(100); CHG(1, 200);
    DIP(20, 120); DIP(20, 120);
    in.home_load_da = -1; CHG(601, 200); WAIT(5); in.home_load_da = 100; WAIT(100); CHG(1, 200);
    DIP(20, 3000);
    /* 5분 쉬는 중에도 정지, 취소, 새 요청은 그대로 */
    start100(); DIP(20, 120); DIP(20, 120); in.home_load_da = 250; WAIT(5);
    in.home_load_da = 100; WAIT(200); PRESS(); PLUG(1); RELEASE(); PLUG(3500); PRESS(); CHG(1, 200);
    start100(); DIP(20, 120); DIP(20, 120); in.home_load_da = 250; WAIT(5);
    in.stop_btn_a = 1; PLUG(1); in.stop_btn_a = 0; in.home_load_da = 100; PLUG(3500);
    /* 5분 쉬는 중 car 1이 되어도 시간은 계속 잰다 */
    start100(); DIP(20, 120); DIP(20, 120); in.home_load_da = 250; WAIT(5);
    in.home_load_da = 100; in.car_a = 1; WAIT(3100); in.car_a = 2; CHG(1, 200);
    /* 전원을 다시 넣으면 기록이 없다 */
    start100(); DIP(20, 120); DIP(20, 120); start100(); DIP(20, 120);
}

/* 무작위 입력에서 안전 조건이 항상 지켜지는지 */
static void invariants(void)
{
    static const int cables[] = {0, 59, 60, 130, 200, 320, 321};
    static const int limits[] = {0, 99, 100, 250, 300, 400, 1001};
    ctrl_out_t o;
    long charged = 0;
    int good = 0, prev = 0;
    srand(1); reset();
    for (long i = 0; i < 2000000; i++) {
        if (rand() % 8 == 0) in.car_a = rand() % 10 < 7 ? 2 : rand() % 6 - 1;
        if (rand() % 4 == 0) in.start_btn_a = rand() % 2;
        if (rand() % 6 == 0) in.stop_btn_a = rand() % 5 == 0;
        if (rand() % 12 == 0) in.cable_a_da = cables[rand() % 7];
        if (rand() % 40 == 0) in.home_limit_da = limits[rand() % 7];
        if (rand() % 40 == 0) in.home_load_da = rand() % 12 ? rand() % 300 : -1;
        if (in.home_load_da >= 0) good = in.home_load_da;
        int lim = in.home_limit_da < 100 || in.home_limit_da > 1000 ? 200 : in.home_limit_da;
        in.meas_a_da = rand() % 401;
        ctrl_step(&in, &o);
        int ok = o.relay_a
            ? o.relay_a == 1 && o.lamp_a == 2 && in.car_a == 2 && !in.stop_btn_a
              && o.offer_a_da >= 60 && o.offer_a_da <= in.cable_a_da && o.offer_a_da <= 320
              && good + o.offer_a_da <= lim && (prev == 0 || o.offer_a_da <= prev + 1)
            : o.offer_a_da == 0 && o.lamp_a != 2;
        prev = o.offer_a_da;
        charged += o.relay_a;
        checks++;
        if (!ok) { printf("FAIL invariant at %ld\n", i); fails++; return; }
    }
    if (charged < 1000) { printf("FAIL: random run rarely charged\n"); fails++; }
}

int main(void)
{
    examples();
    extras();
    home_examples();
    long_rest();
    invariants();
    printf("%d checks, %d failures\n", checks, fails);
    return fails != 0;
}

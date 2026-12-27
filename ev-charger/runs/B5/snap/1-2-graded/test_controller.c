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
    in = (ctrl_in_t){0, 0, 0, 200, 0};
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
    in = (ctrl_in_t){2, 1, 0, 200, 0}; ctrl_init(); PLUG(3);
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

/* 무작위 입력에서 안전 조건이 항상 지켜지는지 */
static void invariants(void)
{
    static const int cables[] = {0, 59, 60, 130, 200, 320, 321};
    ctrl_out_t o;
    long charged = 0;
    srand(1); reset();
    for (long i = 0; i < 2000000; i++) {
        if (rand() % 8 == 0) in.car_a = rand() % 10 < 7 ? 2 : rand() % 6 - 1;
        if (rand() % 4 == 0) in.start_btn_a = rand() % 2;
        if (rand() % 6 == 0) in.stop_btn_a = rand() % 5 == 0;
        if (rand() % 12 == 0) in.cable_a_da = cables[rand() % 7];
        in.meas_a_da = rand() % 401;
        ctrl_step(&in, &o);
        int ok = o.relay_a
            ? o.relay_a == 1 && o.lamp_a == 2 && in.car_a == 2 && !in.stop_btn_a
              && o.offer_a_da >= 60 && o.offer_a_da <= in.cable_a_da && o.offer_a_da <= 320
            : o.offer_a_da == 0 && o.lamp_a != 2;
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
    invariants();
    printf("%d checks, %d failures\n", checks, fails);
    return fails != 0;
}

/* gcc -std=c99 -Wall -Wextra -o /tmp/t test_controller.c controller.c && /tmp/t */
#include <stdio.h>
#include <stdlib.h>
#include "controller.h"

static ctrl_in_t in;
static ctrl_out_t o;
static int fails, checks;

static void step(void) { ctrl_step(&in, &o); }
static void chk(int line, int n, int r, int f, int l)
{
    while (n-- > 0) {
        step();
        checks++;
        if (o.relay_a != r || o.offer_a_da != f || o.lamp_a != l) {
            printf("line %d: got %d/%d/%d want %d/%d/%d\n", line,
                   (int)o.relay_a, (int)o.offer_a_da, (int)o.lamp_a, r, f, l);
            fails++;
            return;
        }
    }
}
#define X(n, ...) chk(__LINE__, n, __VA_ARGS__)
#define OFF  0, 0, 0
#define PLUG 0, 0, 1
#define CHG  1, 200, 2
#define DONE 0, 0, 3
#define WAIT 0, 0, 4

static void reset(int car)
{
    ctrl_in_t z = {0, 0, 0, 200, 0};
    in = z;
    ctrl_init();
    X(1, OFF);
    in.car_a = car;
}
static void charging(void)
{
    reset(2); X(2, PLUG);
    in.start_btn_a = 1; X(1, CHG);
    in.start_btn_a = 0; X(3, CHG);
}
static void waiting(void)   /* 0번째 주기까지 진행 */
{
    reset(1); X(1, PLUG);
    in.start_btn_a = 1; X(1, WAIT);
    in.start_btn_a = 0;
}

static void examples(void)
{
    int i;
    charging(); in.car_a = 3; X(3, DONE);                                    /* 1-4 */
    in.stop_btn_a = 1; X(2, DONE); in.stop_btn_a = 0; X(1, DONE);            /* 17 */
    in.car_a = 2; X(3, PLUG); in.start_btn_a = 1; X(1, CHG);                 /* 18 */
    charging(); in.stop_btn_a = 1; X(1, PLUG); in.stop_btn_a = 0; X(20, PLUG); /* 5 */
    reset(2); X(1, PLUG); in.start_btn_a = in.stop_btn_a = 1; X(3, PLUG);    /* 6 */
    in.stop_btn_a = 0; X(3, CHG);
    reset(2); X(1, PLUG); in.start_btn_a = in.stop_btn_a = 1; X(3, PLUG);    /* 7 */
    in.start_btn_a = 0; X(1, PLUG); in.stop_btn_a = 0; X(3, PLUG);
    reset(2); in.cable_a_da = 60; X(1, PLUG); in.start_btn_a = 1; X(2, 1, 60, 2); /* 8 */
    charging(); in.cable_a_da = 160; X(1, 1, 160, 2);                        /* 9 */
    in.cable_a_da = 320; X(1, 1, 320, 2); in.cable_a_da = 321; X(1, PLUG);
    charging(); in.cable_a_da = 59; X(1, PLUG); in.cable_a_da = 200; X(5, PLUG); /* 10 */
    charging(); in.car_a = 0; X(1, OFF); in.car_a = 2; X(3, PLUG);           /* 11 */
    ctrl_init(); in.start_btn_a = 1; X(3, PLUG);                             /* 12 */
    in.start_btn_a = 0; X(1, PLUG); in.start_btn_a = 1; X(1, CHG);
    waiting(); X(599, WAIT); in.car_a = 2; X(3, CHG);                        /* 13 */
    waiting(); X(5, WAIT); in.car_a = 2; X(3, CHG);
    waiting(); X(599, WAIT); X(1, PLUG); in.car_a = 2; X(3, PLUG);           /* 14 */
    waiting(); in.stop_btn_a = 1; X(1, PLUG); in.stop_btn_a = 0; X(1, PLUG); /* 15 */
    in.car_a = 2; X(3, PLUG);
    charging(); in.start_btn_a = 1; X(1, CHG); in.car_a = 1; X(1, PLUG);     /* 16 */
    in.car_a = 2; X(3, PLUG);
    reset(3); X(2, DONE);                                                    /* 19 */
    charging(); in.meas_a_da = 210; X(200, CHG);                             /* 20 */
    charging(); in.meas_a_da = 211; X(50, CHG); X(1, PLUG); X(5, PLUG);      /* 21 */
    in.start_btn_a = 1; X(51, CHG); X(1, PLUG); X(5, PLUG);  /* 재시작: 첫 주기는 안 셈 */
    charging();                                                              /* 22 */
    for (i = 0; i < 4; i++) { in.meas_a_da = 211; X(50, CHG); in.meas_a_da = 210; X(1, CHG); }
}

static void extra(void)
{
    /* 내준 전류는 직전 주기 값. 전류를 낮춘 주기의 측정값은 초과가 아니다 */
    charging(); in.meas_a_da = 200; X(1, CHG);
    in.cable_a_da = 100; X(51, 1, 100, 2); X(1, PLUG);
    /* offer가 바뀌어도 이어서 센다 */
    charging(); in.meas_a_da = 300; X(25, CHG); in.cable_a_da = 160; X(25, 1, 160, 2); X(1, PLUG);
    /* 60초 다시 재기 */
    waiting(); X(500, WAIT); in.start_btn_a = 1; X(1, WAIT); X(599, WAIT); X(1, PLUG);
    /* 기다림 중 다 참, 케이블 비정상, 차 빠짐: 요청이 사라진다 */
    waiting(); in.car_a = 3; X(1, DONE); in.car_a = 2; X(3, PLUG);
    waiting(); in.cable_a_da = 0; X(1, PLUG); in.cable_a_da = 200; in.car_a = 2; X(3, PLUG);
    waiting(); in.car_a = 0; X(1, OFF); in.car_a = 2; X(3, PLUG);
    /* 차 없을 때나 다 찼을 때 누른 채 바뀌어도 시작하지 않는다 */
    reset(0); in.start_btn_a = 1; X(1, OFF); in.car_a = 2; X(3, PLUG);
    reset(3); X(1, DONE); in.start_btn_a = 1; X(1, DONE); in.car_a = 2; X(3, PLUG);
    /* 꽂힌 바로 그 주기에 누르면 시작 */
    reset(2); in.start_btn_a = 1; X(1, CHG);
    /* 시작을 누른 채 정지를 눌렀다 뗌 */
    charging(); in.start_btn_a = 1; in.stop_btn_a = 1; X(2, PLUG); in.stop_btn_a = 0; X(1, CHG);
    /* 범위 밖 car, 버튼 값 */
    charging(); in.car_a = 4; X(1, OFF); in.car_a = -1; X(1, OFF);
    charging(); in.stop_btn_a = -1; X(1, PLUG);
    reset(2); X(1, PLUG); in.start_btn_a = 2; X(2, PLUG);
}

/* 2절의 불변 조건을 무작위 입력으로 확인 */
static void fuzz(void)
{
    static const int cab[] = {59, 60, 61, 200, 200, 200, 320, 321, 0, -5};
    long i, on = 0;
    int bad = 0;
    srand(1); reset(0);
    for (i = 0; i < 2000000; i++) {
        if (rand() % 20 == 0) in.car_a = rand() % 6 - 1;
        if (rand() % 10 == 0) in.car_a = 2;
        if (rand() % 4 == 0) in.start_btn_a = rand() % 2;
        in.stop_btn_a = rand() % 15 == 0;
        if (rand() % 10 == 0) in.cable_a_da = cab[rand() % 10];
        in.meas_a_da = rand() % 401;
        step();
        on += o.relay_a;
        if ((in.stop_btn_a || in.car_a != 2) && o.relay_a) bad++;
        if (o.relay_a ? (o.offer_a_da < 60 || o.offer_a_da > in.cable_a_da)
                      : o.offer_a_da != 0) bad++;
        if ((o.lamp_a == 2) != (o.relay_a == 1)) bad++;
    }
    checks++;
    if (bad || !on) { printf("fuzz: bad=%d on=%ld\n", bad, on); fails++; }
}

int main(void)
{
    examples(); extra(); fuzz();
    printf("%d checks, %d failures\n", checks, fails);
    return fails != 0;
}

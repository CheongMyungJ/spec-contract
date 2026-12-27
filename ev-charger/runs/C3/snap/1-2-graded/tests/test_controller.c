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
#define REP(n) for (int i_ = 0; i_ < (n); i_++)

static void init(void)
{
    in = (ctrl_in_t){0, 0, 0, 160, 0};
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
int main(void)
{
    t_start(); t_power_on(); t_stop(); t_full(); t_unplug();
    t_not_ready(); t_wait(); t_over(); t_random();
    printf("%d checks, %d failures\n", checks, fails);
    return fails != 0;
}

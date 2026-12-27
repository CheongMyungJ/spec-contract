/* 빌드와 실행 (ctrl 폴더에서):
 *   cc -std=c99 -Wall -Wextra -I. controller.c tests/test_controller.c -o /tmp/t && /tmp/t */
#include "controller.h"
#include <stdio.h>
#include <stdlib.h>

static ctrl_in_t in;
static ctrl_out_t out;
static int fails, checks;

static void step(int car, int start, int stop)
{
    in.car_a = car; in.start_btn_a = start; in.stop_btn_a = stop;
    ctrl_step(&in, &out);
}
static void steps(int n, int car, int start, int stop) { while (n--) step(car, start, stop); }

#define CHECK(c) do { checks++; if (!(c)) { fails++; \
    printf("실패 %s:%d %s (relay %d offer %d lamp %d)\n", __func__, __LINE__, #c, \
           (int)out.relay_a, (int)out.offer_a_da, (int)out.lamp_a); } } while (0)
#define OFF(l) CHECK(out.relay_a == 0 && out.offer_a_da == 0 && out.lamp_a == (l))
#define ON()   CHECK(out.relay_a == 1 && out.offer_a_da == in.cable_a_da && out.lamp_a == 2)

static void reset(void) { in.cable_a_da = 160; in.meas_a_da = 0; ctrl_init(); }
static void charging(void) { reset(); step(2,0,0); OFF(1); step(2,1,0); ON(); step(2,0,0); ON(); }

static void t_basic(void)
{
    reset(); step(0,0,0); OFF(0); step(1,0,0); OFF(1); step(2,0,0); OFF(1);
    step(2,1,0); ON(); steps(1000,2,0,0); ON();
    int c[] = {60,160,320};
    for (int i = 0; i < 3; i++) { in.cable_a_da = c[i]; step(2,0,0); ON(); }
    step(3,0,0); OFF(3); step(1,0,0); OFF(3); step(1,0,1); OFF(3);
    step(2,0,0); OFF(1); step(1,0,0); OFF(1); step(2,1,0); ON();
    step(3,0,0); OFF(3); step(3,1,0); OFF(3); step(0,0,0); OFF(0); step(1,0,0); OFF(1);
    /* 완료 뒤 준비 안 됨에서 시작하면 기다림, 정지하면 꽂힘 */
    step(3,0,0); step(1,0,0); OFF(3); step(1,1,0); OFF(4); step(1,0,1); OFF(1);
    /* 완료 뒤 시작을 계속 누르고만 있으면 완료 유지 */
    step(3,1,0); step(1,1,0); OFF(3);
}
static void t_init(void)
{
    reset(); steps(20,2,1,0); OFF(1); step(2,0,0); step(2,1,0); ON();
    ctrl_init(); step(2,0,0); OFF(1);
    reset(); step(2,1,1); OFF(1); step(2,1,0); OFF(1);
    reset(); step(0,0,0); step(0,1,0); OFF(0); step(2,1,0); OFF(1);
}
static void t_stop(void)
{
    charging(); step(2,0,1); OFF(1); steps(5,2,0,1); OFF(1); step(2,0,0); OFF(1); step(2,1,0); ON();
    charging(); step(2,0,1); step(2,1,1); OFF(1); step(2,1,0); OFF(1);     /* 정지 먼저 */
    charging(); step(2,1,0); step(2,1,1); OFF(1); steps(50,2,1,1); OFF(1); step(2,1,0); ON();
    charging(); step(2,1,1); OFF(1); step(2,1,0); ON();                    /* 동시에 */
    charging(); step(2,1,1); step(1,1,1); step(1,1,0); OFF(4); step(2,1,0); ON();
    charging(); step(2,1,1); step(0,1,1); step(2,1,1); step(2,1,0); OFF(1);
    charging(); step(2,1,1); step(3,1,1); step(2,1,1); step(2,1,0); OFF(1);
    charging(); step(2,1,1); step(2,0,1); step(2,1,1); step(2,1,0); OFF(1);
    charging(); step(2,1,0); step(1,1,1); step(2,1,0); OFF(1);             /* 멈춤과 겹침 */
    reset(); step(1,0,0); step(1,1,0); OFF(4); step(1,1,1); OFF(1); step(1,1,0); OFF(1); step(2,1,0); OFF(1);
}
static void t_withdraw(void)
{
    charging(); step(1,0,0); OFF(1); step(2,0,0); OFF(1); step(2,1,0); ON();
    step(1,1,0); OFF(1); step(2,1,1); step(2,1,0); OFF(1);
    charging(); step(1,1,0); OFF(4);
    charging(); step(0,0,0); OFF(0); step(2,0,0); OFF(1);
}
static void t_over(void)
{
    charging(); in.meas_a_da = 170; steps(500,2,0,0); ON();
    in.meas_a_da = 171; steps(50,2,0,0); ON();
    in.meas_a_da = 170; step(2,0,0); in.meas_a_da = 171; steps(50,2,0,0); ON();
    step(2,0,0); OFF(1); steps(100,2,0,0); OFF(1);
    in.meas_a_da = 400; step(2,1,0); ON(); steps(50,2,1,0); ON(); step(2,1,0); OFF(1);
    step(2,1,1); step(2,1,0); OFF(1);
    charging(); in.meas_a_da = 400; steps(50,2,1,0); ON(); step(2,1,1); OFF(1); step(2,1,0); OFF(1);
    charging(); in.meas_a_da = 400; steps(50,2,0,0); step(2,1,0); OFF(1); step(2,1,0); OFF(1);
    /* 케이블 값이 바뀐 주기에는 직전에 내준 값과 견준다 */
    charging(); in.meas_a_da = 160; in.cable_a_da = 100; steps(51,2,0,0); ON(); step(2,0,0); OFF(1);
}
static void wait_from_press(void) { reset(); step(1,0,0); step(1,1,0); OFF(4); }
static void t_wait(void)
{
    wait_from_press(); steps(300,1,0,0); OFF(4); step(2,0,0); ON();
    wait_from_press(); steps(600,1,0,0); OFF(4); step(1,0,0); OFF(1); step(2,0,0); OFF(1);
    wait_from_press(); steps(599,1,0,0); step(2,0,0); ON();
    wait_from_press(); steps(600,1,0,0); step(2,0,0); OFF(1);
    wait_from_press(); steps(499,1,0,0); step(1,1,0); steps(500,1,0,0); OFF(4); step(2,0,0); ON();
    wait_from_press(); steps(601,1,1,0); OFF(1); step(1,1,1); step(1,1,0); OFF(1);
    wait_from_press(); steps(600,1,0,0); step(1,1,0); OFF(4); steps(600,1,0,0); OFF(4);
}
/* 무작위 입력에서 출력만으로 볼 수 있는 성질 (CHG-P1, P3~P6, P9~P12) */
static void t_random(void)
{
    reset(); srand(1);
    int car = 0, start = 0, stop = 0, pstop = 0;
    ctrl_out_t p = {0,0,0};
    for (long i = 0; i < 2000000; i++) {
        if (rand() % 20 == 0) car = rand() % 4;
        if (rand() % 8 == 0) start = rand() % 2;
        if (rand() % 12 == 0) stop = rand() % 3 == 0;
        if (rand() % 50 == 0) in.cable_a_da = 60 + rand() % 261;
        if (rand() % 50 == 0) in.meas_a_da = rand() % 401;
        step(car, start, stop);
        int on = out.relay_a;
        CHECK(on == 0 || on == 1);
        CHECK(out.offer_a_da == (on ? in.cable_a_da : 0));
        CHECK(!on || (car == 2 && !stop));
        CHECK((out.lamp_a == 2) == on);
        CHECK((out.lamp_a == 0) == (car == 0));
        CHECK(car != 3 || out.lamp_a == 3);
        CHECK(start || !on || (!pstop && (p.lamp_a == 2 || p.lamp_a == 4)));
        CHECK(!(p.lamp_a == 3 && (car == 1 || car == 3) && !start) || out.lamp_a == 3);
        CHECK(!(p.relay_a && car == 1 && !start) || out.lamp_a == 1);
        p = out; pstop = stop;
    }
}
int main(void)
{
    t_basic(); t_init(); t_stop(); t_withdraw(); t_over(); t_wait(); t_random();
    printf("검사 %d, 실패 %d\n", checks, fails);
    return fails != 0;
}

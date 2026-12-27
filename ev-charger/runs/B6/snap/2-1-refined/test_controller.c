/* gcc -std=c99 -Wall -Wextra controller.c test_controller.c -o t && ./t */
#include "controller.h"
#include <stdio.h>
#include <stdlib.h>

static int fails, checks;
static const char *name;
static int cable, meas, stepno;

static void T(const char *n) { name = n; ctrl_init(); cable = 200; meas = 0; stepno = 0; }

/* n번 같은 입력을 넣고 매번 lamp(및 그에 따른 relay/offer)를 확인 */
static void S(int n, int car, int start, int stop, int lamp)
{
    while (n--) {
        ctrl_in_t i = { car, start, stop, cable, meas };
        ctrl_out_t o = { -1, -1, -1 };
        int r = lamp == 2, of = r ? cable : 0;
        ctrl_step(&i, &o);
        stepno++; checks++;
        if (o.relay_a != r || o.offer_a_da != of || o.lamp_a != lamp) {
            fails++;
            printf("FAIL %s #%d: %d/%d/%d, expected %d/%d/%d\n", name, stepno,
                   (int)o.relay_a, (int)o.offer_a_da, (int)o.lamp_a, r, of, lamp);
        }
    }
}
static void charging(const char *n) { T(n); S(1,0,0,0,0); S(1,2,0,0,1); S(1,2,1,0,2); S(1,2,0,0,2); }
static void done(const char *n) { charging(n); S(1,3,0,0,3); }
static void waiting(const char *n) { T(n); S(1,1,0,0,1); S(1,1,1,0,4); }

static void examples(void)
{
    done("T1");
    charging("T2"); S(1,2,0,1,1); S(1,2,0,0,1);
    charging("T3"); S(1,2,1,0,2); S(1,2,1,1,1); S(1,2,1,0,2);
    charging("T4"); S(1,2,0,1,1); S(1,2,1,1,1); S(1,2,1,0,1);
    T("T5"); S(1,2,0,0,1); S(1,2,1,1,1); S(1,2,1,0,1);
    waiting("T6"); S(1,1,0,0,4); S(1,2,0,0,2);
    waiting("T7"); S(599,1,0,0,4); S(1,2,0,0,2);
    waiting("T8"); S(600,1,0,0,4); S(2,2,0,0,1);
    charging("T9"); S(1,1,0,0,1); S(1,2,0,0,1); S(1,2,1,0,2);
    charging("T10"); S(1,0,0,0,0); S(1,2,0,0,1);
    charging("T11"); cable=130; S(1,2,0,0,2); cable=60; S(1,2,0,0,2); cable=59; S(1,2,0,0,1); cable=200; S(1,2,0,0,1);
    charging("T12"); meas=210; S(100,2,0,0,2);
    charging("T13"); meas=211; S(51,2,0,0,2); S(1,2,0,0,1); meas=0; S(1,2,0,0,1);
    charging("T14"); meas=211; S(51,2,0,0,2); meas=210; S(1,2,0,0,2); meas=211; S(51,2,0,0,2);
    done("T15"); S(1,3,0,0,3); S(1,2,0,0,1); S(1,2,1,0,2);
    T("T16"); S(1,2,1,0,1); S(1,2,0,0,1); S(1,2,1,0,2);
    T("T17"); S(1,0,0,0,0); S(1,0,1,0,0); S(1,2,1,0,1);
    T("T18"); S(1,0,0,0,0); S(1,3,0,0,3); S(1,3,1,0,3); S(1,2,0,0,1);
    charging("T19"); S(1,2,0,1,1); S(1,3,0,1,3); S(1,3,0,0,3);
    done("T20"); S(1,2,0,0,1); S(1,3,0,0,3);
    charging("T21"); meas=211; S(51,2,1,0,2); S(1,2,1,0,1); meas=0; S(1,2,1,1,1); S(1,2,1,0,1);
    charging("T22"); S(1,2,1,0,2); S(1,2,1,1,1); S(1,3,1,1,3); S(1,2,1,1,1); S(1,2,1,0,1);
    waiting("T23"); S(1,1,1,1,1); S(1,1,1,0,4); S(1,2,1,0,2);
    done("T24"); S(1,0,0,0,0); S(1,2,0,0,1);
}

static void extra(void)
{
    waiting("새 누름은 60초를 다시 잰다"); S(500,1,0,0,4); S(1,1,1,0,4); S(600,1,0,0,4); S(1,1,0,0,1);
    waiting("601번 뒤의 새 누름은 유효"); S(600,1,0,0,4); S(1,2,1,0,2);
    waiting("재시작도 60초를 다시 잰다"); S(500,1,1,0,4); S(1,1,1,1,1); S(1,1,1,0,4); S(600,1,1,0,4); S(1,1,1,0,1);
    charging("충전이 끝나는 호출의 누름은 버림"); S(1,1,1,0,1); S(1,1,1,0,1);
    charging("정지 중 시작을 뗐다 누름"); S(1,2,1,0,2); S(1,2,1,1,1); S(1,2,0,1,1); S(1,2,1,1,1); S(1,2,1,0,1);
    charging("정지를 떼는 호출의 새 누름"); S(1,2,0,1,1); S(1,2,1,0,2);
    charging("정지와 시작이 같은 호출"); S(1,2,1,1,1); S(1,2,1,0,1);
    charging("정지 중 케이블 이상"); S(1,2,1,0,2); S(1,2,1,1,1); cable=0; S(1,2,1,1,1); cable=200; S(2,2,1,0,1);
    charging("정지 중 차 빠짐"); S(1,2,1,0,2); S(1,2,1,1,1); S(1,0,1,1,0); S(1,2,1,1,1); S(1,2,1,0,1);
    charging("떼는 호출에 케이블 이상"); S(1,2,1,0,2); S(1,2,1,1,1); cable=321; S(1,2,1,0,1); cable=200; S(1,2,1,0,1);
    charging("재시작은 되풀이해도 된다"); S(1,2,1,0,2); S(9,2,1,1,1); S(1,2,1,0,2); S(1,2,1,1,1); S(1,2,1,0,2);
    charging("정의되지 않은 차 상태"); S(1,4,0,0,0); S(1,-1,0,0,0); S(1,2,0,0,1);
    charging("케이블 경계"); cable=320; S(1,2,0,0,2); cable=321; S(1,2,0,0,1);
    waiting("케이블 이상이면 준비 대기 취소"); cable=59; S(1,1,0,0,1); cable=200; S(1,2,0,0,1);
    charging("직전 출력과 비교"); meas=211; S(51,2,0,0,2); cable=320; S(1,2,0,0,1);
    charging("끊긴 뒤 초과 시간 초기화"); meas=300; S(40,2,0,0,2); S(1,2,0,1,1); S(1,2,1,0,2); S(51,2,0,0,2); S(1,2,0,0,1);
    charging("init이 모두 초기화"); ctrl_init(); S(3,2,1,0,1);
    charging("버튼은 0이 아니면 눌림"); S(1,2,0,7,1); S(1,2,5,0,2);
}

/* 무작위 입력에서 2절의 S1~S5 */
static void invariants(void)
{
    static const int cars[] = {2,2,2,2,2,2,1,3,0,7}, cabs[] = {200,200,200,60,320,130,59,321,0,-5};
    ctrl_in_t i = { 2, 0, 0, 200, 0 };
    long on = 0;
    srand(1); ctrl_init();
    for (long k = 0; k < 2000000; k++) {
        ctrl_out_t o;
        if (rand()%20 == 0) i.car_a = cars[rand()%10];
        if (rand()%5 == 0) i.start_btn_a = rand()%2;
        if (rand()%8 == 0) i.stop_btn_a = rand()%4 == 0;
        if (rand()%20 == 0) i.cable_a_da = cabs[rand()%10];
        if (rand()%60 == 0) i.meas_a_da = rand()%401;
        ctrl_step(&i, &o);
        on += o.relay_a; checks++;
        int bad = (i.stop_btn_a && (o.relay_a || o.offer_a_da))
            || (o.offer_a_da > 0 && o.offer_a_da > i.cable_a_da)
            || (o.relay_a && (o.offer_a_da < 60 || o.offer_a_da > 320 || i.car_a != 2))
            || (!o.relay_a && o.offer_a_da) || (o.lamp_a == 2) != (o.relay_a == 1)
            || (i.car_a == 3) != (o.lamp_a == 3);
        if (bad) { fails++; printf("FAIL invariant #%ld\n", k); return; }
    }
    if (on < 1000) { fails++; puts("FAIL invariant: 충전이 거의 없음"); }
}

int main(void)
{
    examples(); extra(); invariants();
    printf("%d checks, %d failures\n", checks, fails);
    return fails != 0;
}

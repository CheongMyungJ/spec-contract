/* 빌드: gcc -std=c99 -Wall -Wextra -o /tmp/t controller.c test_controller.c && /tmp/t */
#include <stdio.h>
#include <stdlib.h>
#include "controller.h"

static int fails, checks;
static const char *name;
static int cable, meas;

/* 같은 입력을 n주기 넣고 매 주기 (offer, lamp)를 확인한다. relay는 lamp==2와 같아야 한다. */
static void run_(int line, int n, int car, int start, int stop, int offer, int lamp)
{
    for (int i = 0; i < n; i++) {
        ctrl_in_t in = { car, start, stop, cable, meas };
        ctrl_out_t o = { -1, -1, -1 };
        ctrl_step(&in, &o);
        checks++;
        if (o.relay_a != (lamp == 2) || o.offer_a_da != offer || o.lamp_a != lamp) {
            printf("FAIL %s line %d cycle %d: got (%d,%d,%d) want (%d,%d,%d)\n", name, line, i,
                   (int)o.relay_a, (int)o.offer_a_da, (int)o.lamp_a, lamp == 2, offer, lamp);
            fails++;
            return;
        }
    }
}
#define R(...) run_(__LINE__, __VA_ARGS__)
static void begin(const char *n) { name = n; cable = 200; meas = 0; ctrl_init(); }
static void charge(const char *n) { begin(n); R(1,2,0,0,0,1); R(1,2,1,0,200,2); R(1,2,0,0,200,2); }

static void examples(void)
{
    begin("T1"); R(1,0,0,0,0,0); R(1,2,0,0,0,1); R(1,2,1,0,200,2); R(1,2,0,0,200,2); R(1,3,0,0,0,3); R(1,0,0,0,0,0);
    charge("T2"); R(1,2,0,1,0,1); R(5,2,0,0,0,1);
    begin("T3"); R(1,2,0,0,0,1); R(1,2,1,1,0,1); R(1,2,1,0,200,2);
    begin("T4"); R(1,2,0,0,0,1); R(9,2,1,0,200,2); R(3,2,1,1,0,1); R(1,2,1,0,200,2);
    begin("T5"); R(1,1,0,0,0,1); R(1,1,1,0,0,4); R(1,1,0,0,0,4); R(1,2,0,0,200,2);
    begin("T6"); R(1,1,0,0,0,1); R(1,1,1,0,0,4); R(599,1,0,0,0,4); R(1,2,0,0,200,2);
    begin("T7"); R(1,1,0,0,0,1); R(1,1,1,0,0,4); R(600,1,0,0,0,4); R(1,1,0,0,0,1); R(3,2,0,0,0,1);
    begin("T7b 601주기 뒤 준비됨"); R(1,1,0,0,0,1); R(1,1,1,0,0,4); R(600,1,0,0,0,4); R(3,2,0,0,0,1);
    charge("T8"); R(1,1,0,0,0,1); R(1,2,0,0,0,1); R(1,2,1,0,200,2);
    charge("T9"); meas=211; R(51,2,0,0,200,2); R(1,2,0,0,0,1); meas=0; R(1,2,0,0,0,1); R(1,2,1,0,200,2);
    charge("T10"); meas=210; R(500,2,0,0,200,2);
    charge("T11"); meas=211; R(50,2,0,0,200,2); meas=210; R(1,2,0,0,200,2); meas=211; R(50,2,0,0,200,2);
    begin("T12"); R(1,3,0,0,0,3); R(1,2,0,0,0,1); R(1,2,1,0,200,2);
    charge("T13"); cable=60; R(1,2,0,0,60,2); cable=59; R(1,2,0,0,0,1); cable=320; R(3,2,0,0,0,1);
    begin("T14"); R(1,0,0,0,0,0); R(1,0,1,0,0,0); R(3,2,1,0,0,1);
    begin("T15"); R(3,2,1,0,0,1); R(1,2,0,0,0,1); R(1,2,1,0,200,2);
}

static void extras(void)
{
    charge("케이블 상한"); cable=400; R(2,2,0,0,320,2); cable=320; R(1,2,0,0,320,2);
    charge("과전류 뒤 누르고 있던 시작"); meas=300; R(51,2,1,0,200,2); R(9,2,1,0,0,1); R(1,2,1,1,0,1); R(1,2,1,0,200,2);
    charge("과전류: 새 충전에서 시간 지움"); meas=300; R(40,2,0,0,200,2); R(1,2,0,1,0,1); R(1,2,1,0,200,2); R(51,2,0,0,200,2); R(1,2,0,0,0,1);
    charge("과전류: 직전 주기 허용값과 비교"); meas=205; R(1,2,0,0,200,2); cable=100; R(1,2,0,0,100,2); R(51,2,0,0,100,2); R(1,2,0,0,0,1);
    charge("과전류 51주기 뒤에 다 참"); meas=300; R(51,2,0,0,200,2); R(1,3,0,0,0,3);
    begin("기다림 중 정지"); R(1,1,0,0,0,1); R(1,1,1,0,0,4); R(1,1,0,1,0,1); R(3,2,0,0,0,1);
    begin("기다림 중 뽑기"); R(1,1,0,0,0,1); R(1,1,1,0,0,4); R(1,0,0,0,0,0); R(3,2,0,0,0,1);
    begin("기다림 중 다 참"); R(1,1,0,0,0,1); R(1,1,1,0,0,4); R(1,3,0,0,0,3); R(3,2,0,0,0,1);
    begin("다시 누르면 60초 새로"); R(1,1,0,0,0,1); R(1,1,1,0,0,4); R(500,1,0,0,0,4); R(1,1,1,0,0,4); R(600,1,0,0,0,4); R(1,1,0,0,0,1);
    begin("누르고 있으면 연장 안 됨"); R(1,1,0,0,0,1); R(601,1,1,0,0,4); R(3,2,1,0,0,1);
    begin("601주기 뒤 새로 누름"); R(1,1,0,0,0,1); R(1,1,1,0,0,4); R(600,1,0,0,0,4); R(1,2,1,0,200,2);
    begin("작은 케이블은 기다림"); cable=59; R(1,2,0,0,0,1); R(1,2,1,0,0,4); cable=60; R(1,2,0,0,60,2);
    charge("끝나는 주기에 누른 시작은 버림"); R(1,1,1,0,0,1); R(3,2,1,0,0,1);
    begin("다 찬 차에 정지·시작"); R(1,3,0,1,0,3); R(1,3,1,0,0,3); R(3,2,1,0,0,1);
    charge("범위 밖 car"); R(1,7,0,0,0,0); R(1,-1,0,0,0,0); R(2,2,0,0,0,1);
    charge("충전 중 재초기화"); ctrl_init(); R(3,2,0,0,0,1);
}

/* 무작위 입력에서 안전 조건이 항상 지켜지는지 본다. */
static void invariants(void)
{
    ctrl_in_t in = { 0, 0, 0, 200, 0 };
    ctrl_out_t o;
    name = "무작위"; srand(1); ctrl_init();
    for (long i = 0; i < 2000000; i++) {
        if (rand() % 20 == 0) in.car_a = rand() % 8 ? 1 + rand() % 2 : rand() % 6 - 1;
        if (rand() % 10 == 0) in.start_btn_a = rand() % 2;
        if (rand() % 20 == 0) in.stop_btn_a = rand() % 4 == 0;
        if (rand() % 30 == 0) in.cable_a_da = 40 + rand() % 320;
        if (rand() % 30 == 0) in.meas_a_da = rand() % 401;
        ctrl_step(&in, &o);
        checks++;
        int ok = o.relay_a == (o.lamp_a == 2) && o.lamp_a >= 0 && o.lamp_a <= 4;
        if (o.relay_a) ok = ok && in.car_a == 2 && !in.stop_btn_a && o.offer_a_da >= 60
                            && o.offer_a_da <= 320 && o.offer_a_da <= in.cable_a_da;
        else ok = ok && o.offer_a_da == 0;
        if (!ok) { printf("FAIL 무작위 %ld\n", i); fails++; return; }
    }
}

int main(void)
{
    examples(); extras(); invariants();
    printf("%d checks, %d failures\n", checks, fails);
    return fails != 0;
}

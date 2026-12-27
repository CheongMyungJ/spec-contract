/* 빌드: gcc -std=c99 -Wall -Wextra -o /tmp/t controller.c test_controller.c && /tmp/t */
#include <stdio.h>
#include <stdlib.h>
#include "controller.h"

static int fails, checks;
static const char *name;
static int cable, meas, lim, load;

/* 같은 입력을 n주기 넣고 매 주기 (offer, lamp)를 확인한다. relay는 lamp==2와 같아야 한다. */
static void run_(int line, int n, int car, int start, int stop, int offer, int lamp)
{
    for (int i = 0; i < n; i++) {
        ctrl_in_t in = { car, start, stop, cable, meas, lim, load };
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
static void begin(const char *n) { name = n; cable = 200; meas = 0; lim = 1000; load = 0; ctrl_init(); }
static void charge(const char *n) { begin(n); R(1,2,0,0,0,1); R(1,2,1,0,200,2); R(1,2,0,0,200,2); }

/* 충전 중 허용 전류가 한 주기에 1씩 from에서 to까지 오른다. */
static void ramp(int from, int to) { for (int a = from; a <= to; a++) R(1,2,0,0,a,2); }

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
    charge("케이블 상한"); cable=400; ramp(201,320); R(2,2,0,0,320,2); cable=320; R(1,2,0,0,320,2);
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

/* 한도 300으로 충전 중에 쉬었다가 n주기 만에 이어서 한다. n주기를 쓴다. */
static void rest(int n)
{
    load=250; R(1,2,0,0,0,4); load=0; R(n-1,2,0,0,0,4); R(1,2,0,0,200,2);
}

static void examples2(void)
{
    charge("T16"); lim=300; load=100; R(1,2,0,0,200,2); load=150; R(1,2,0,0,150,2); load=240; R(1,2,0,0,60,2); load=241; R(1,2,0,0,0,4); load=400; R(1,2,0,0,0,4);
    begin("T17"); lim=300; load=250; R(1,2,0,0,0,1); R(1,2,1,0,0,4); R(700,2,0,0,0,4); load=200; R(100,2,0,0,0,4); R(1,2,0,0,100,2);
    begin("T18"); lim=300; load=250; R(1,1,0,0,0,1); R(1,1,1,0,0,4); R(299,1,0,0,0,4); R(401,2,0,0,0,4); load=200; R(100,2,0,0,0,4); R(1,2,0,0,100,2);
    charge("T19"); lim=300; load=250; R(1,2,0,0,0,4); R(1,2,0,1,0,1); load=0; R(200,2,0,0,0,1); R(1,2,1,0,200,2);
    charge("T20"); lim=300; load=250; R(1,2,0,0,0,4); load=0; R(701,1,0,0,0,4); R(1,2,0,0,200,2);
    charge("T21"); load=-1; R(600,2,0,0,200,2); R(1,2,0,0,0,4); load=0; R(100,2,0,0,0,4); R(1,2,0,0,200,2);
    charge("T22"); lim=300; load=100; meas=200; R(9,2,0,0,200,2); load=150; R(52,2,0,0,150,2); R(1,2,0,0,0,1);
    charge("T23"); lim=300; load=100; meas=200; R(9,2,0,0,200,2); load=150; R(52,2,0,0,150,2); meas=160; R(300,2,0,0,150,2);
    charge("T24"); lim=300; load=100; meas=210; R(500,2,0,0,200,2);
    charge("T25"); lim=300; load=250; R(1,2,0,0,0,4); R(1,3,0,0,0,3); load=0; R(200,2,0,0,0,1);
    charge("T26"); lim=300; load=241; R(1,2,0,0,0,4); load=240; R(100,2,0,0,0,4); load=241; R(1,2,0,0,0,4); load=240; R(100,2,0,0,0,4); R(1,2,0,0,60,2);
    charge("T27"); lim=300; rest(101); rest(101); load=250; R(10,2,0,0,0,4); load=0; R(2990,2,0,0,0,4); R(1,2,0,0,200,2);
    charge("T28"); lim=300; rest(101); rest(101); load=250; R(2950,2,0,0,0,4); load=0; R(100,2,0,0,0,4); R(1,2,0,0,200,2);
    begin("T29"); load=-1; R(1,2,0,0,0,1); R(1,2,1,0,0,4); R(700,2,0,0,0,4); load=0; R(100,2,0,0,0,4); R(1,2,0,0,200,2);
    begin("T30"); lim=300; load=200; R(1,2,0,0,0,1); R(1,2,1,0,100,2); load=100; ramp(101,200); R(1,2,0,0,200,2); load=150; R(1,2,0,0,150,2);
    charge("T31"); lim=300; load=100; R(1,2,0,0,200,2); load=1001; R(300,2,0,0,200,2); load=150; R(1,2,0,0,150,2);
    begin("T32"); R(1,2,0,0,0,1); load=-1; R(1,2,1,0,0,4); load=0; R(100,2,0,0,0,4); R(1,2,0,0,200,2);
    begin("T33"); cable=320; lim=99; R(1,2,0,0,0,1); R(1,2,1,0,200,2); lim=100; R(1,2,0,0,100,2); lim=0; ramp(101,200); R(1,2,0,0,200,2);
    charge("T34"); lim=0; load=140; R(1,2,0,0,60,2); load=141; R(1,2,0,0,0,4);
    begin("T35"); cable=320; R(1,2,0,0,0,1); R(1,2,1,0,320,2); lim=1001; R(1,2,0,0,200,2);
    begin("T36"); cable=320; R(1,2,0,0,0,1); R(1,2,1,0,320,2); R(1,2,0,0,320,2);
    charge("T37"); cable=320; ramp(201,320); R(1,2,0,0,320,2);
}

/* 쉼 세 번. 첫 쉼 시작부터 세 번째 쉼 시작까지 gap주기. 세 번째 쉼이 긴 쉼이어야 하는지 확인한다. */
static void window(const char *n, int gap, int is_long)
{
    charge(n); lim=300; rest(101); R(gap - 204,2,0,0,200,2); rest(101);
    rest(is_long ? 3000 : 101);
}

static void extras2(void)
{
    window("정확히 1시간은 긴 쉼", 36000, 1);
    window("1시간을 넘으면 보통 쉼", 36001, 0);
    charge("네 번째도 긴 쉼"); lim=300; rest(101); rest(101); rest(3000); rest(3000);
    charge("오래 지나면 다시 보통 쉼"); lim=300; rest(101); rest(101); rest(3000); R(40000,2,0,0,200,2); rest(101); rest(101); rest(3000);
    charge("차를 뽑으면 지움"); lim=300; rest(101); rest(101); R(1,0,0,0,0,0); R(1,2,0,0,0,1); R(1,2,1,0,200,2); rest(101); rest(101); rest(3000);
    charge("정지와 완료로는 안 지움"); lim=300; rest(101); R(1,2,0,1,0,1); R(1,2,1,0,200,2); rest(101); R(1,3,0,0,0,3); R(1,2,0,0,0,1); R(1,2,1,0,200,2); rest(3000);
    charge("init은 지움"); lim=300; rest(101); rest(101); ctrl_init(); R(1,2,0,0,0,1); R(1,2,1,0,200,2); rest(101);
    charge("긴 쉼도 정지 후 시작이면 바로"); lim=300; rest(101); rest(101); load=250; R(1,2,0,0,0,4); load=0; R(1,2,0,1,0,1); R(1,2,1,0,200,2);
    begin("여유 없이 시작한 쉼도 셈"); lim=300; load=250; R(1,2,0,0,0,1);
        for (int i = 0; i < 2; i++) { R(1,2,1,0,0,4); R(1,2,0,1,0,1); }
        R(1,2,1,0,0,4); load=0; R(2999,2,0,0,0,4); R(1,2,0,0,200,2);
    charge("신고: 쉬는 중 시작은 취소"); lim=300; load=250; R(9,2,0,0,0,4); R(1,2,1,0,0,1); R(9,2,1,0,0,1); load=0; R(4000,2,0,0,0,1); R(1,2,1,0,200,2);
    begin("신고: 시작부터 쉰 경우도 취소"); lim=300; load=250; R(1,2,0,0,0,1); R(9,2,1,0,0,4); R(9,2,0,0,0,4); R(1,2,1,0,0,1); load=0; R(500,2,0,0,0,1);
    charge("신고: 여유가 돌아와 10초를 재는 중에도 취소"); lim=300; load=250; R(1,2,0,0,0,4); load=0; R(50,2,0,0,0,4); R(1,2,1,0,0,1); R(500,2,0,0,0,1);
    charge("신고: 이어서 하려던 주기에 눌러도 취소"); lim=300; load=250; R(1,2,0,0,0,4); load=0; R(100,2,0,0,0,4); R(1,2,1,0,0,1); R(500,2,0,0,0,1);
    charge("신고: 쉬는 중 차가 요구를 거둔 때도 취소"); lim=300; load=250; R(1,2,0,0,0,4); R(1,1,0,0,0,4); R(1,1,1,0,0,1); load=0; R(500,2,0,0,0,1);
    charge("신고: 취소 뒤 여유 없이 다시 누르면 새 요청"); lim=300; load=250; R(1,2,0,0,0,4); R(1,2,1,0,0,1); R(1,2,0,0,0,1); R(1,2,1,0,0,4); load=0; R(100,2,0,0,0,4); R(1,2,0,0,200,2);
    charge("누른 채 쉼에 들어가면 취소 아님"); lim=300; R(5,2,1,0,200,2); load=250; R(9,2,1,0,0,4); load=0; R(100,2,1,0,0,4); R(1,2,1,0,200,2);
    charge("쉬는 중 케이블 미달"); lim=300; load=250; R(1,2,0,0,0,4); load=0; cable=59; R(300,2,0,0,0,4); cable=60; R(1,2,0,0,60,2);
    charge("쉬는 중 뽑기"); lim=300; load=250; R(1,2,0,0,0,4); load=0; R(1,0,0,0,0,0); R(200,2,0,0,0,1);
    charge("쉬는 중 이상값은 10초를 끊음"); lim=300; load=250; R(1,2,0,0,0,4); load=0; R(100,2,0,0,0,4); load=-1; R(1,2,0,0,0,4); load=0; R(100,2,0,0,0,4); R(1,2,0,0,200,2);
    charge("요구 거둠과 여유 부족이 함께"); lim=300; load=250; R(1,1,0,0,0,1); load=0; R(200,2,0,0,0,1);
    charge("과전류와 여유 부족이 함께"); lim=300; meas=300; R(51,2,0,0,200,2); load=250; R(1,2,0,0,0,1);
    charge("이상값 중 한도 변경"); load=100; R(1,2,0,0,200,2); load=INT32_MIN; lim=250; R(1,2,0,0,150,2); lim=159; R(1,2,0,0,0,4);
    charge("극단값"); load=INT32_MAX; lim=INT32_MIN; R(1,2,0,0,200,2); lim=INT32_MAX; R(1,2,0,0,200,2);
    begin("차가 없을 때의 정상값도 기억"); load=0; R(1,0,0,0,0,0); load=-1; R(1,1,0,0,0,1); R(1,2,1,0,0,4);
    begin("기다림 600주기 뒤 여유 없음은 쉼"); lim=300; load=250; R(1,1,0,0,0,1); R(1,1,1,0,0,4); R(599,1,0,0,0,4); R(700,2,0,0,0,4); load=0; R(100,2,0,0,0,4); R(1,2,0,0,200,2);
    begin("기다림 601주기 뒤는 취소"); lim=300; load=250; R(1,1,0,0,0,1); R(1,1,1,0,0,4); R(600,1,0,0,0,4); R(3,2,0,0,0,1);
    charge("이어서 할 때 바로 최대"); lim=300; load=240; R(1,2,0,0,60,2); load=241; R(1,2,0,0,0,4); load=0; R(100,2,0,0,0,4); R(1,2,0,0,200,2);
    begin("정상값 없이 한도만 있음"); load=1001; R(1,2,0,0,0,1); R(1,2,1,0,0,4); R(300,2,0,0,0,4);
}

/* 무작위 입력에서 안전 조건이 항상 지켜지는지 본다. */
static void invariants(void)
{
    ctrl_in_t in = { 0, 0, 0, 200, 0, 300, 0 };
    ctrl_out_t o;
    int prev = 0, good = 0;
    long good_at = -1, charged = 0, rested = 0;
    name = "무작위"; srand(1); ctrl_init();
    for (long i = 0; i < 2000000; i++) {
        if (rand() % 20 == 0) in.car_a = rand() % 8 ? 1 + rand() % 2 : rand() % 6 - 1;
        if (rand() % 10 == 0) in.start_btn_a = rand() % 2;
        if (rand() % 20 == 0) in.stop_btn_a = rand() % 4 == 0;
        if (rand() % 30 == 0) in.cable_a_da = 40 + rand() % 320;
        if (rand() % 30 == 0) in.meas_a_da = rand() % 401;
        if (rand() % 100 == 0) in.home_limit_da = rand() % 5 ? 150 + rand() % 400 : rand() % 1300 - 100;
        if (rand() % 100 == 0) in.home_load_da = rand() % 5 ? rand() % 250 : rand() % 1300 - 150;
        if (in.home_load_da >= 0 && in.home_load_da <= 1000) { good = in.home_load_da; good_at = i; }
        int limit = in.home_limit_da < 100 || in.home_limit_da > 1000 ? 200 : in.home_limit_da;
        int target = limit - good;
        if (target > 320) target = 320;
        if (target > in.cable_a_da) target = in.cable_a_da;
        ctrl_step(&in, &o);
        checks++;
        int ok = o.relay_a == (o.lamp_a == 2) && o.lamp_a >= 0 && o.lamp_a <= 4;
        if (o.relay_a) ok = ok && in.car_a == 2 && !in.stop_btn_a && o.offer_a_da >= 60
                            && o.offer_a_da <= 320 && good_at >= 0 && i - good_at <= 600 && (prev || good_at == i)
                            && o.offer_a_da == (prev && target > prev ? prev + 1 : target);
        else ok = ok && o.offer_a_da == 0;
        if (!ok) { printf("FAIL 무작위 %ld\n", i); fails++; return; }
        prev = o.offer_a_da; charged += o.relay_a; rested += o.lamp_a == 4;
    }
    if (charged < 10000 || rested < 10000) { printf("FAIL 무작위: 충전 %ld, 기다림 %ld\n", charged, rested); fails++; }
}

int main(void)
{
    examples(); extras(); examples2(); extras2(); invariants();
    printf("%d checks, %d failures\n", checks, fails);
    return fails != 0;
}

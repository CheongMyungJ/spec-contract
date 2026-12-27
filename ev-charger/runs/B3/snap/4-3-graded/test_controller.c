/* 빌드: gcc -std=c99 -Wall -Wextra -Wno-missing-field-initializers -o /tmp/t controller.c test_controller.c && /tmp/t */
#include <stdio.h>
#include <stdlib.h>
#include "controller.h"

static int fails, checks;
static const char *name;
static int cable, meas, lim, load;
static int on_b;   /* 1이면 커넥터 하나짜리 시험을 B에 대고 돌린다 */

static ctrl_in_t swap_in(ctrl_in_t i)
{
    ctrl_in_t s = { i.car_b, i.start_btn_b, i.stop_btn_b, i.cable_b_da, i.meas_b_da, i.home_limit_da, i.home_load_da,
                    i.car_a, i.start_btn_a, i.stop_btn_a, i.cable_a_da, i.meas_a_da, i.clock_min,
                    i.sched_on_b, i.sched_start_b_min, i.sched_end_b_min, i.sched_on_a, i.sched_start_a_min, i.sched_end_a_min };
    return s;
}
static ctrl_out_t swap_out(ctrl_out_t o)
{
    ctrl_out_t s = { o.relay_b, o.offer_b_da, o.lamp_b, o.relay_a, o.offer_a_da, o.lamp_a };
    return s;
}
static void step(const ctrl_in_t *in, ctrl_out_t *o)
{
    ctrl_in_t s = on_b ? swap_in(*in) : *in;
    ctrl_step(&s, o);
    if (on_b) *o = swap_out(*o);
}

/* 같은 입력을 n주기 넣고 매 주기 (offer, lamp)를 확인한다. relay는 lamp==2와 같아야 한다. */
static void run_(int line, int n, int car, int start, int stop, int offer, int lamp)
{
    for (int i = 0; i < n; i++) {
        ctrl_in_t in = { car, start, stop, cable, meas, lim, load, 0, 0, 0, 200, 0 };
        ctrl_out_t o = { -1, -1, -1, -1, -1, -1 };
        step(&in, &o);
        checks++;
        if (o.relay_a != (lamp == 2) || o.offer_a_da != offer || o.lamp_a != lamp
            || o.relay_b || o.offer_b_da || o.lamp_b) {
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
    begin("T49"); lim=300; load=250; R(1,2,0,0,0,1); R(1,2,1,0,0,4); load=0; R(100,2,0,0,0,4); R(1,2,1,0,0,1); R(300,2,0,0,0,1);
    charge("T51"); lim=300; R(3,2,1,0,200,2); load=250; R(1,2,1,0,0,4); load=0; R(100,2,1,0,0,4); R(1,2,1,0,200,2);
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
    ctrl_in_t in = { 0, 0, 0, 200, 0, 300, 0, 0, 0, 0, 200, 0 };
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
        step(&in, &o);
        checks++;
        int ok = !o.relay_b && !o.offer_b_da && !o.lamp_b && o.relay_a == (o.lamp_a == 2) && o.lamp_a >= 0 && o.lamp_a <= 4;
        if (o.relay_a) ok = ok && in.car_a == 2 && !in.stop_btn_a && o.offer_a_da >= 60
                            && o.offer_a_da <= 320 && good_at >= 0 && i - good_at <= 600 && (prev || good_at == i)
                            && o.offer_a_da == (prev && target > prev ? prev + 1 : target);
        else ok = ok && o.offer_a_da == 0;
        if (!ok) { printf("FAIL 무작위 %ld\n", i); fails++; return; }
        prev = o.offer_a_da; charged += o.relay_a; rested += o.lamp_a == 4;
    }
    if (charged < 10000 || rested < 10000) { printf("FAIL 무작위: 충전 %ld, 기다림 %ld\n", charged, rested); fails++; }
}

/* ---- 커넥터 두 개 ---- */
static ctrl_in_t D;          /* 다음 주기에 넣을 입력 */

/* D를 n주기 넣고 매 주기 두 커넥터의 (offer, lamp)를 확인한다. */
static void two(int line, int n, int oa, int la, int ob, int lb)
{
    for (int i = 0; i < n; i++) {
        ctrl_out_t o = { -1, -1, -1, -1, -1, -1 };
        step(&D, &o);
        checks++;
        if (o.relay_a != (la == 2) || o.offer_a_da != oa || o.lamp_a != la
            || o.relay_b != (lb == 2) || o.offer_b_da != ob || o.lamp_b != lb) {
            printf("FAIL %s%s line %d cycle %d: got (%d,%d,%d)/(%d,%d,%d) want (%d,%d)/(%d,%d)\n", name, on_b ? " [바꿈]" : "",
                   line, i, (int)o.relay_a, (int)o.offer_a_da, (int)o.lamp_a, (int)o.relay_b, (int)o.offer_b_da, (int)o.lamp_b,
                   oa, la, ob, lb);
            fails++;
            return;
        }
    }
}
#define W(...) two(__LINE__, __VA_ARGS__)
#define SA D.start_btn_a
#define SB D.start_btn_b
#define LOAD D.home_load_da
#define LIM D.home_limit_da

static void begin2(const char *n, int limit, int ld)
{
    ctrl_in_t z = { 2, 0, 0, 200, 0, 0, 0, 2, 0, 0, 200, 0 };
    ctrl_out_t o;
    name = n; D = z; LIM = limit; LOAD = ld; ctrl_init(); step(&D, &o);
}
/* A만 충전 중 */
static void a_on(const char *n, int limit, int ld)
{
    ctrl_out_t o;
    begin2(n, limit, ld); SA = 1; step(&D, &o); SA = 0;
}
/* 둘 다 충전 중 (A가 먼저, B가 합류) */
static void both(const char *n, int limit, int ld)
{
    ctrl_out_t o;
    a_on(n, limit, ld); SB = 1; step(&D, &o); SB = 0;
    for (int i = 0; i < 10; i++) step(&D, &o);
}
static void both_rest(const char *n) { begin2(n, 300, 250); SA = SB = 1; W(1,0,4,0,4); SA = SB = 0; W(1,0,4,0,4); }

/* A와 B를 바꿔도 같은 결과가 나와야 하는 시험 */
static void pairs(void)
{
    begin2("T38", 1000, 0); D.car_a = 0; W(1,0,0,0,1); SB=1; W(1,0,0,200,2); SB=0; D.car_b=3; W(1,0,0,0,3);
    a_on("T39", 300, 100); W(1,200,2,0,1); SB=1; W(1,100,2,0,4); SB=0; W(9,100,2,0,4); W(1,100,2,100,2);
        D.stop_btn_b=1; W(1,101,2,0,1); D.stop_btn_b=0; W(1,102,2,0,1);
    begin2("T40", 1000, 0); D.cable_a_da=320; D.cable_b_da=160; SA=1; W(1,320,2,0,1); SA=0; SB=1; W(1,160,2,0,4); SB=0; W(9,160,2,0,4); W(3,160,2,160,2);
    both("T41", 300, 100); W(1,100,2,100,2); LOAD=101; W(1,99,2,99,2);
    both("T42", 300, 100); LOAD=181; W(1,59,2,59,2); LOAD=240; W(1,30,2,30,2); LOAD=241; W(1,0,4,0,4); LOAD=240; W(100,0,4,0,4); W(1,30,2,30,2);
    a_on("T43", 300, 200); W(1,100,2,0,1); SB=1; W(10,50,2,0,4); SB=0; W(1,50,2,50,2); D.stop_btn_b=1; W(1,51,2,0,1);
    a_on("T44", 300, 200); LIM=1000; W(1,101,2,0,1); SB=1; for (int i=0;i<10;i++) W(1,102+i,2,0,4);
        SB=0; for (int i=112;i<=200;i++) W(1,i,2,i,2); W(5,200,2,200,2);
    a_on("T45", 300, 0); D.car_b=1;
        for (int i=0;i<2;i++) { LOAD=250; W(1,0,4,0,1); LOAD=0; W(100,0,4,0,1); W(1,200,2,0,1); }
        LOAD=250; D.car_b=2; W(1,0,4,0,1); LOAD=0; W(200,0,4,0,1); SB=1; W(1,0,4,200,2); SB=0; W(2798,0,4,200,2); W(10,0,4,150,2); W(1,150,2,150,2);
    a_on("T46", 300, 100); LOAD=-1; SB=1; W(1,200,2,0,4); SB=0; LOAD=100; W(100,200,2,0,4); W(10,100,2,0,4); W(1,100,2,100,2);
    both("T47", 300, 100); D.meas_a_da=111; W(51,100,2,100,2); W(1,0,1,101,2);
    begin2("T48", 300, 250); D.car_b=0; SA=1; W(1,0,4,0,0); SA=0; W(1,0,4,0,0); SA=1; W(1,0,1,0,0); SA=0; LOAD=0; W(700,0,1,0,0); SA=1; W(1,200,2,0,0);
    both_rest("T50"); SA=1; W(1,0,1,0,4); SA=0; LOAD=200; W(100,0,1,0,4); W(1,0,1,100,2);
    a_on("T54", 300, 100); SB=1; W(1,100,2,0,4); SB=0; W(4,100,2,0,4); SB=1; W(1,100,2,0,4); SB=0; W(4,100,2,0,4); W(1,100,2,100,2);
    a_on("T55", 300, 200); SB=1; W(5,50,2,0,4); LOAD=241; W(1,0,4,0,4);
    both("T57", 300, 200); D.meas_a_da=61; W(51,50,2,50,2); W(1,0,1,51,2); D.car_b=1; W(1,0,1,0,1);
    both("T58", 300, 200); LOAD=100; for (int i=51;i<=100;i++) W(1,i,2,i,2); W(3,100,2,100,2);

    a_on("합류 중 앞 차가 끝나면 바로", 300, 100); SB=1; W(5,100,2,0,4); D.car_a=3; W(1,0,3,200,2);
    a_on("합류 중 정지하면 앞 차는 천천히 오름", 300, 100); SB=1; W(5,100,2,0,4); SB=0; D.stop_btn_b=1; W(1,101,2,0,1); D.stop_btn_b=0; W(1,102,2,0,1);
        SB=1; W(1,100,2,0,4); W(9,100,2,0,4); W(1,100,2,100,2);
    a_on("합류 중 준비 안 됨: 0초부터 다시", 300, 100); SB=1; W(5,100,2,0,4); D.car_b=1; W(1,101,2,0,4); D.car_b=2; W(10,100,2,0,4); W(1,100,2,100,2);
    a_on("앞 차가 시작을 눌러도 효과 없음", 300, 100); SB=1; W(5,100,2,0,4); SA=1; W(5,100,2,0,4); W(1,100,2,100,2);
    a_on("60초 직전에 합류를 시작하면 취소 안 됨", 300, 100); D.car_b=1; SB=1; W(1,200,2,0,4); SB=0; W(599,200,2,0,4); D.car_b=2; W(10,100,2,0,4); W(1,100,2,100,2);
    a_on("60초를 넘은 합류 중 준비 안 됨이면 취소", 300, 100); D.car_b=1; SB=1; W(1,200,2,0,4); SB=0; W(599,200,2,0,4); D.car_b=2; W(3,100,2,0,4); D.car_b=1; W(1,101,2,0,1); D.car_b=2; W(1,102,2,0,1);
    a_on("60초를 넘으면 합류 안 함", 300, 100); D.car_b=1; SB=1; W(1,200,2,0,4); SB=0; W(600,200,2,0,4); D.car_b=2; W(3,200,2,0,1);
    a_on("쉬던 쪽 합류 중 시작은 취소", 300, 100); LOAD=-1; SB=1; W(1,200,2,0,4); SB=0; LOAD=100; W(100,200,2,0,4); W(4,100,2,0,4); SB=1; W(1,101,2,0,1); SB=0; for (int i=102;i<=200;i++) W(1,i,2,0,1); W(200,200,2,0,1);
    a_on("합류 중 센서 이상: 새 차만 쉬고 앞 차는 계속", 300, 100); SB=1; W(5,100,2,0,4); LOAD=-1; W(1,101,2,0,4);
    a_on("다 찬 차와 안 꽂은 차는 몫이 없음", 300, 100); D.car_b=3; W(3,200,2,0,3); D.car_b=0; W(3,200,2,0,0);
    both("덜 써도 똑같이", 300, 100); D.meas_a_da=20; D.meas_b_da=100; W(200,100,2,100,2);
    both("케이블이 줄면 둘 다 바로", 1000, 0); D.cable_b_da=80; W(1,80,2,80,2); D.cable_b_da=59; W(1,81,2,0,1);
    begin2("새 시작과 이어서 함이 같은 주기", 300, 250); SA=1; W(1,0,4,0,1); SA=0; LOAD=0; W(100,0,4,0,1); SB=1; W(1,150,2,150,2);
    both("한쪽이 끝나는 주기에 다른 쪽이 새로 시작", 300, 100); D.stop_btn_b=1; W(1,101,2,0,1); D.stop_btn_b=0; D.car_a=0; SB=1; W(1,0,0,200,2);
    both("둘 다 센서 이상 60초 뒤 쉼", 300, 100); LOAD=2000; W(600,100,2,100,2); W(1,0,4,0,4);
    both("한쪽 정지는 다른 쪽을 끊지 않음", 300, 100); D.stop_btn_a=1; W(1,0,1,101,2); D.stop_btn_a=0; W(1,0,1,102,2);
}

/* bugs/3.md의 2, 3번. A와 B를 바꿔도 같아야 한다. */
static void reports3(void)
{
    both("신고 3-2", 400, 0); D.meas_a_da=D.meas_b_da=200; W(100,200,2,200,2); D.meas_b_da=250; W(1,200,2,0,1); D.meas_b_da=0; W(200,200,2,0,1);
        SB=1; W(10,200,2,0,4); W(1,200,2,200,2);
    both("T61", 400, 0); D.meas_a_da=D.meas_b_da=200; W(9,200,2,200,2); D.meas_b_da=250; W(1,200,2,0,1); D.meas_b_da=0; W(9,200,2,0,1);
    both("T62", 400, 0); D.meas_a_da=200; D.meas_b_da=210; W(500,200,2,200,2); D.meas_b_da=211; W(1,200,2,0,1);
    both("T63", 400, 0); D.meas_a_da=D.meas_b_da=200; W(9,200,2,200,2); LOAD=200; W(52,100,2,100,2); W(1,0,1,0,1);
    both("T84", 400, 0); D.meas_a_da=150; D.meas_b_da=250; W(51,200,2,200,2); W(1,200,2,0,1);
    both("한도를 0.1A 넘으면 바로", 400, 0); D.meas_a_da=151; D.meas_b_da=250; W(1,200,2,0,1);
    both("신고 3-2 둘 다", 400, 0); D.meas_a_da=D.meas_b_da=250; W(1,0,1,0,1);
    both("한도에 여유가 있으면 5초", 1000, 0); D.meas_b_da=250; W(51,200,2,200,2); W(1,200,2,0,1);
    both("센서 이상 중에는 마지막 정상 부하로", 500, 100); D.meas_a_da=200; D.meas_b_da=200; LOAD=-1; W(9,200,2,200,2); D.meas_b_da=211; W(1,200,2,0,1);
    a_on("T85", 300, 100); D.car_b=0; D.meas_a_da=250; W(51,200,2,0,0); W(1,0,1,0,0);
    a_on("옆 차가 합류 중이면 한 대", 300, 100); D.meas_a_da=250; SB=1; W(10,100,2,0,4);
    both("줄인 직후에 또 줄이면 다시 셈", 400, 0); D.meas_a_da=D.meas_b_da=100; LOAD=200; W(30,100,2,100,2); LOAD=220; W(1,90,2,90,2);
        D.meas_b_da=101; W(20,90,2,90,2); D.meas_b_da=100; W(1,90,2,90,2); D.meas_b_da=101; W(30,90,2,90,2); W(1,91,2,0,1);
    both("줄인 뒤 51주기까지는 봐줌", 400, 0); LOAD=200; W(30,100,2,100,2); D.meas_a_da=100; D.meas_b_da=250; W(22,100,2,100,2); W(1,101,2,0,1);
    a_on("앞 차가 늦게 줄여도 합류 뒤 5초까지", 300, 100); D.meas_a_da=200; SB=1; W(10,100,2,0,4); W(42,100,2,100,2); W(1,0,1,101,2);

#define REFILL(n) both(n, 400, 0); D.car_a=3; W(1,0,3,200,2); W(50,0,3,200,2); D.car_a=2; W(1,0,1,200,2)
    REFILL("신고 3-3"); SA=1; W(1,0,4,200,2); SA=0; W(5989,0,4,200,2); LIM=300; W(10,0,4,150,2); W(1,150,2,150,2);
    REFILL("10분 중 B가 끝나면 바로"); SA=1; W(100,0,4,200,2); D.car_b=3; W(1,200,2,0,3);
    REFILL("10분 중 정지"); SA=1; W(100,0,4,200,2); SA=0; D.stop_btn_a=1; W(1,0,1,200,2); D.stop_btn_a=0; W(6100,0,1,200,2);
        SA=1; W(6000,0,4,200,2); W(1,200,2,200,2);
    REFILL("10분 중 다시 눌러도 그대로"); SA=1; W(100,0,4,200,2); SA=0; W(1,0,4,200,2); SA=1; W(5899,0,4,200,2); W(1,200,2,200,2);
    REFILL("10분 중 잠깐 준비 안 됨"); SA=1; W(3000,0,4,200,2); D.car_a=1; W(100,0,4,200,2); D.car_a=2; W(2900,0,4,200,2); W(1,200,2,200,2);
    REFILL("10분 중 준비 안 됨이 60초를 넘음"); SA=1; W(3000,0,4,200,2); D.car_a=1; W(600,0,4,200,2); W(1,0,1,200,2);
    REFILL("10분 중 함께 쉬면 B가 먼저 이어서 함"); SA=1; W(1000,0,4,200,2); LOAD=350; W(1,0,4,0,4); LOAD=0; W(100,0,4,0,4); W(4899,0,4,200,2); W(1,200,2,200,2);
    REFILL("준비된 주기부터 60초를 다시 셈"); D.car_a=1; SA=1; W(501,0,4,200,2); D.car_a=2; W(1,0,4,200,2); D.car_a=1; W(600,0,4,200,2); W(1,0,1,200,2);
    REFILL("센서가 이상할 때 눌러도 10분"); LOAD=-1; SA=1; W(1,0,4,200,2); LOAD=0; W(5999,0,4,200,2); W(1,200,2,200,2);
    REFILL("차를 뽑았다 꽂으면 1초"); D.car_a=0; W(1,0,0,200,2); D.car_a=2; W(1,0,1,200,2); SA=1; W(10,0,4,200,2); W(1,200,2,200,2);
    REFILL("다시 충전한 뒤에는 1초"); D.car_b=1; W(1,0,1,0,1); SA=1; W(1,200,2,0,1); SA=0; D.car_b=2; SB=1; W(10,200,2,0,4); W(1,200,2,200,2);
        SB=0; D.stop_btn_a=1; W(1,0,1,200,2); D.stop_btn_a=0; SA=1; W(10,0,4,200,2); W(1,200,2,200,2);
}

/* bugs/3.md의 1번. 언제나 A가 먼저다. */
static void report3_1(void)
{
    begin2("신고 3-1", 300, 0); SA=SB=1; W(1,200,2,0,4); SA=SB=0; W(289,200,2,0,4); W(10,150,2,0,4); W(1,150,2,150,2);
    begin2("신고 3-1 여유 10A", 300, 200); SA=SB=1; W(290,100,2,0,4); W(10,50,2,0,4); W(1,50,2,50,2);
    begin2("30초 중 A가 끝나면 B를 바로", 300, 0); SA=SB=1; W(100,200,2,0,4); D.car_a=3; W(1,0,3,200,2);
    begin2("30초 중 B 정지", 300, 0); SA=SB=1; W(100,200,2,0,4); D.stop_btn_b=1; W(1,200,2,0,1); D.stop_btn_b=0; W(10,150,2,0,4); W(1,150,2,150,2);
    begin2("한 주기 차이로 누르면 1초", 300, 0); SA=1; W(1,200,2,0,1); SB=1; W(10,150,2,0,4); W(1,150,2,150,2);
    begin2("다 찼던 B도 함께 누르면 30초", 300, 0); D.car_b=3; W(1,0,1,0,3); D.car_b=2; W(1,0,1,0,1); SA=SB=1; W(290,200,2,0,4); W(10,150,2,0,4); W(1,150,2,150,2);
    begin2("함께 준비되면 함께 (누른 때가 다름)", 300, 0); D.car_a=D.car_b=1; SA=1; W(1,0,4,0,1); SB=1; W(1,0,4,0,4); D.car_a=D.car_b=2; W(1,150,2,150,2);
}

/* R17은 언제나 A가 먼저이므로 바꿔서 돌리지 않는다. */
static void turns(void)
{
    both_rest("T52"); LOAD=180; W(100,0,4,0,4); W(90,120,2,0,4); W(10,60,2,0,4); W(5,60,2,60,2);
    both_rest("T53"); LOAD=180; W(100,0,4,0,4); W(50,120,2,0,4); D.stop_btn_a=1; W(1,0,1,120,2);
    both_rest("T56"); LOAD=180; W(100,0,4,0,4); W(50,120,2,0,4); LOAD=200; W(40,100,2,0,4); W(10,50,2,0,4); W(1,50,2,50,2);
    both_rest("119면 함께"); LOAD=181; W(100,0,4,0,4); W(1,59,2,59,2);
    both_rest("순서 중 A가 다 참"); LOAD=180; W(100,0,4,0,4); W(20,120,2,0,4); D.car_a=3; W(1,0,3,120,2);
    both_rest("순서 중 여유 없음"); LOAD=180; W(100,0,4,0,4); W(20,120,2,0,4); LOAD=241; W(1,0,4,0,4);
        LOAD=180; W(100,0,4,0,4); W(90,120,2,0,4); W(10,60,2,0,4); W(1,60,2,60,2);
    both_rest("순서 중 B 취소 뒤 새 시작은 1초"); LOAD=180; W(100,0,4,0,4); W(20,120,2,0,4); SB=1; W(1,120,2,0,1); SB=0; W(1,120,2,0,1); SB=1; W(10,60,2,0,4); W(1,60,2,60,2);
    both_rest("순서 중 B가 잠깐 준비 안 됨: 9초보다 이르지 않음"); LOAD=180; W(100,0,4,0,4); W(20,120,2,0,4); D.car_b=1; W(20,120,2,0,4); D.car_b=2; W(50,120,2,0,4); W(10,60,2,0,4); W(1,60,2,60,2);
    both_rest("순서 중 B가 9초 뒤에 준비됨"); LOAD=180; W(100,0,4,0,4); D.car_b=1; W(1,120,2,0,4); W(150,120,2,0,4); D.car_b=2; W(10,60,2,0,4); W(1,60,2,60,2);
    both_rest("순서 중 센서 이상이면 B는 10초를 다시"); LOAD=180; W(100,0,4,0,4); W(20,120,2,0,4); LOAD=-1; W(1,120,2,0,4); LOAD=180; W(100,120,2,0,4); W(10,60,2,0,4); W(1,60,2,60,2);
    both_rest("A가 끝나면 순서도 없어짐"); LOAD=180; W(100,0,4,0,4); W(20,120,2,0,4); D.car_b=1; W(1,120,2,0,4); D.stop_btn_a=1; W(1,0,1,0,4);
        D.stop_btn_a=0; SA=1; W(1,120,2,0,4); SA=0; D.car_b=2; W(10,60,2,0,4); W(1,60,2,60,2);
    both_rest("B만 갈 수 있으면 B 먼저"); D.car_a=1; LOAD=180; W(100,0,4,0,4); W(1,0,4,120,2); D.car_a=2; W(10,0,4,60,2); W(1,60,2,60,2);
}

/* ---- 예약 ---- */
#define T D.clock_min
#define CAR D.car_a
#define STOP D.stop_btn_a
#define ON D.sched_on_a
#define A1(n, o, l) W(n, o, l, 0, 0)     /* B는 차가 없음 */

/* A만 있고 A의 예약은 23:00~07:00. ctrl_init 직후로 둔다. */
static void night(const char *n, int limit, int ld, int clock, int car)
{
    ctrl_in_t z = { 0, 0, 0, 200, 0, 0, 0, 0, 0, 0, 200, 0, 0, 1, 1380, 420, 0, 0, 0 };
    name = n; D = z; LIM = limit; LOAD = ld; T = clock; CAR = car; ctrl_init();
}

static void sched(void)
{
    night("T66", 1000, 0, 1379, 2); A1(9,0,1); T=1380; A1(1,200,2); T=1439; A1(1,200,2); T=0; A1(1,200,2); T=419; A1(9,200,2); T=420; A1(9,0,1);
    night("T67", 1000, 0, 539, 2); D.sched_start_a_min=540; D.sched_end_a_min=1020; A1(1,0,1); T=540; A1(1,200,2); T=1019; A1(1,200,2); T=1020; A1(1,0,1); T=0; A1(1,0,1);
    night("T68", 1000, 0, 720, 2); A1(1,0,1); SA=1; A1(1,0,1); SA=0; A1(1000,0,1); T=1380; A1(1,200,2);
    night("T69", 1000, 0, 720, 2); ON=0; A1(1,0,1); SA=1; A1(1,200,2); SA=0; ON=1; A1(1,0,1); ON=0; A1(9,200,2); /* 신고 4-2가 T69의 마지막 출력을 바꿈 */
    night("T70", 1000, 0, 1380, 0); A1(9,0,0); T=60; CAR=2; A1(1,200,2);
    night("T71", 1000, 0, 1379, 1); A1(1,0,1); T=1380; A1(7001,0,4); CAR=2; A1(1,200,2);
    night("T72", 1000, 0, 1380, 2); A1(1,200,2); STOP=1; A1(1,0,1); STOP=0; A1(1000,0,1); SA=1; A1(1,200,2); SA=0; STOP=1; A1(1,0,1); STOP=0; T=420; A1(1,0,1); T=1380; A1(1,200,2);
    night("T73", 300, 250, 1379, 2); A1(1,0,1); T=1380; A1(7001,0,4); LOAD=100; A1(100,0,4); A1(1,200,2);
    night("T74", 300, 250, 419, 2); A1(9,0,4); T=420; A1(1,0,1); LOAD=0; A1(1000,0,1);
    night("T75", 300, 250, 1380, 2); A1(9,0,4); SA=1; A1(1,0,1); SA=0; LOAD=0; A1(1000,0,1);
    night("T76", 1000, 0, 120, 2); A1(1,200,2);
    night("T77", 1000, 0, 1379, 2); D.sched_end_a_min=1380; A1(1,0,1); T=1380; A1(1,0,1); SA=1; A1(1,0,1);
    night("T78", 1000, 0, 1380, 2); A1(1,200,2); T=1440; A1(1,0,1); T=-1; A1(1,0,1); T=1381; A1(1,200,2);
    night("T79", 1000, 0, 1379, 3); A1(1,0,3); T=1380; A1(1,0,3); CAR=2; A1(1000,0,1); SA=1; A1(1,200,2);
    night("T81", 300, 100, 419, 2); A1(1,200,2); D.car_b=2; W(1,200,2,0,1); SB=1; W(10,100,2,0,4); W(1,100,2,100,2); T=420; W(1,0,1,101,2);
    night("T82", 1000, 0, 1380, 2); A1(1,200,2); ON=0; A1(1,200,2); T=420; A1(1,200,2);
    night("T83", 1000, 0, 1380, 2); A1(1,200,2); D.meas_a_da=211; A1(51,200,2); A1(1,0,1); D.meas_a_da=0; A1(1000,0,1);
    night("T86", 1000, 0, 1380, 2); A1(1,200,2); STOP=1; A1(1,0,1); STOP=0; T=1440; A1(1,0,1); T=1381; A1(1000,0,1);

    night("신고 4-1", 1000, 0, 720, 2); A1(9,0,1); STOP=1; A1(5,0,1); STOP=0; A1(20,0,1); T=1379; A1(9,0,1); T=1380; A1(1000,0,1); T=0; A1(9,0,1); T=419; A1(9,0,1); T=420; A1(9,0,1); T=720; A1(9,0,1); T=1379; A1(9,0,1); T=1380; A1(9,200,2); T=420; A1(1,0,1); T=1380; A1(1,200,2);
    night("건너뛰는 밤에도 시작 버튼은 들음", 1000, 0, 720, 2); STOP=1; A1(1,0,1); STOP=0; T=1380; A1(9,0,1); SA=1; A1(1,200,2);
    night("두 번 눌러도 하룻밤", 1000, 0, 720, 2); for (int i=0;i<2;i++) { STOP=1; A1(1,0,1); STOP=0; A1(1,0,1); } T=1380; A1(9,0,1); T=420; A1(1,0,1); T=1380; A1(1,200,2);
    night("준비 전인 차도 건너뜀", 1000, 0, 720, 1); STOP=1; A1(1,0,1); STOP=0; T=1380; A1(9,0,1); CAR=2; A1(9,0,1);
    night("정지 뒤 다시 꽂으면 그날 밤 시작", 1000, 0, 720, 2); STOP=1; A1(1,0,1); STOP=0; CAR=0; A1(1,0,0); CAR=2; A1(1,0,1); T=1380; A1(1,200,2);
    night("건너뛰는 밤에 다시 꽂음", 1000, 0, 720, 2); STOP=1; A1(1,0,1); STOP=0; T=1380; A1(9,0,1); CAR=0; A1(1,0,0); CAR=2; A1(1,200,2);
    night("차가 없을 때의 정지는 건너뛰기 아님", 1000, 0, 720, 0); STOP=1; A1(1,0,0); STOP=0; CAR=2; A1(1,0,1); T=1380; A1(1,200,2);
    night("밤부터 누르던 정지는 다음 밤과 무관", 1000, 0, 419, 2); A1(1,200,2); STOP=1; A1(1,0,1); T=420; A1(9,0,1); STOP=0; A1(1,0,1); T=1380; A1(1,200,2);
    night("정지 뒤 시각을 잠깐 모름", 1000, 0, 720, 2); STOP=1; A1(1,0,1); STOP=0; T=-1; A1(1,0,1); T=1380; A1(9,0,1);
    night("시각 모름 중 기다리다 정지", 1000, 0, 720, 2); A1(1,0,1); T=-1; STOP=1; A1(1,0,1); STOP=0; T=1380; A1(9,0,1); T=420; A1(1,0,1); T=1380; A1(1,200,2);
    night("신고 4-2", 1000, 0, 720, 2); A1(20,0,1); ON=0; A1(100,200,2); STOP=1; A1(1,0,1); STOP=0; A1(9,0,1);
    night("정지한 뒤 예약을 끄면 시작 안 함", 1000, 0, 720, 2); STOP=1; A1(1,0,1); STOP=0; A1(1,0,1); ON=0; A1(100,0,1); SA=1; A1(1,200,2);
    night("정지를 누른 채 예약을 끔", 1000, 0, 720, 2); A1(1,0,1); STOP=1; ON=0; A1(1,0,1); STOP=0; A1(9,0,1);
    night("준비 전인 차의 예약을 끄면 60초", 1000, 0, 720, 1); A1(9,0,1); ON=0; A1(601,0,4); A1(1,0,1); CAR=2; A1(1,0,1);
    night("준비 전인 차의 예약을 끈 뒤 준비됨", 1000, 0, 720, 1); A1(9,0,1); ON=0; A1(300,0,4); CAR=2; A1(1,200,2);
    night("다 찬 차의 예약을 끔", 1000, 0, 720, 3); A1(9,0,3); ON=0; A1(1,0,3); CAR=2; A1(9,0,1);
    night("예약을 끈 뒤 꽂은 차", 1000, 0, 720, 0); A1(9,0,0); ON=0; CAR=2; A1(9,0,1);
    night("여유 없이 예약을 끔", 300, 250, 720, 2); A1(9,0,1); ON=0; A1(9,0,4); LOAD=100; A1(100,0,4); A1(1,200,2);
    night("예약 시간 안에 정지한 뒤 끔", 1000, 0, 1380, 2); A1(1,200,2); STOP=1; A1(1,0,1); STOP=0; A1(1,0,1); ON=0; A1(9,0,1);
    night("오지 않는 예약을 끔", 1000, 0, 720, 2); D.sched_end_a_min=1380; A1(9,0,1); ON=0; A1(9,0,1);
    night("옆 차가 충전 중일 때 예약을 끔", 300, 100, 720, 2); D.car_b=2; W(1,0,1,0,1); SB=1; W(1,0,1,200,2); ON=0; W(10,0,4,100,2); W(1,100,2,100,2);
    night("날마다 되풀이", 1000, 0, 0, 2); for (int d=0;d<3;d++) for (int m=0;m<1440;m++) { T=m; if (m<420||m>=1380) A1(3,200,2); else A1(3,0,1); }
    night("밖에서 누르고 있던 시작", 1000, 0, 1379, 2); SA=1; A1(9,0,1); T=1380; A1(1,200,2); STOP=1; A1(1,0,1); STOP=0; A1(1,200,2);
    night("밖에서 기다림이 끝남", 1000, 0, 419, 1); A1(9,0,4); T=420; A1(1,0,1); CAR=2; A1(9,0,1); CAR=3; A1(1,0,3); CAR=0; A1(1,0,0);
    night("시작 시각에 정지를 누르고 있음", 1000, 0, 1379, 2); STOP=1; A1(1,0,1); T=1380; A1(1,0,1); STOP=0; A1(1000,0,1); CAR=0; STOP=1; A1(1,0,0); STOP=0; CAR=2; A1(1,200,2);
    night("차가 없을 때 누른 시작", 1000, 0, 1380, 0); SA=1; A1(1,0,0); SA=0; A1(1,0,0); CAR=2; A1(1,200,2);
    night("바꿔 꽂음", 1000, 0, 1380, 2); A1(1,200,2); CAR=3; A1(9,0,3); CAR=2; A1(9,0,1); CAR=0; A1(1,0,0); CAR=1; A1(1,0,4); CAR=2; A1(1,200,2);
    night("차가 요구를 거둠", 1000, 0, 1380, 2); A1(1,200,2); CAR=1; A1(1,0,1); CAR=2; A1(1000,0,1);
    night("예약 시간 중 예약을 켬", 1000, 0, 60, 2); ON=0; A1(9,0,1); ON=1; A1(1,200,2);
    night("켤 때 이미 충전 중", 1000, 0, 60, 2); ON=0; A1(1,0,1); SA=1; A1(1,200,2); SA=0; ON=1; A1(9,200,2); STOP=1; A1(1,0,1); STOP=0; A1(9,0,1);
    night("켤 때 쉬는 중", 300, 250, 60, 2); ON=0; A1(1,0,1); SA=1; A1(1,0,4); SA=0; ON=1; A1(1,0,4); LOAD=0; A1(100,0,4); A1(1,200,2);
    night("기다리는 중 예약을 끔", 1000, 0, 60, 1); A1(2000,0,4); ON=0; A1(600,0,4); A1(1,0,1);
    night("버튼으로 생긴 요청도 60초 없음", 1000, 0, 60, 2); A1(1,200,2); STOP=1; A1(1,0,1); STOP=0; CAR=1; A1(1,0,1); SA=1; A1(1,0,4); SA=0; A1(3000,0,4); CAR=2; A1(1,200,2);
    night("이상한 설정값은 밖", 1000, 0, 60, 2); D.sched_start_a_min=-1; A1(1,0,1); D.sched_start_a_min=1440; A1(1,0,1); D.sched_start_a_min=1380; D.sched_end_a_min=1440; A1(1,0,1); D.sched_end_a_min=INT32_MIN; SA=1; A1(1,0,1);
    night("켜짐 값이 이상하면 켜진 것", 1000, 0, 720, 2); ON=2; SA=1; A1(1,0,1); SA=0; A1(1,0,1); SA=1; A1(1,0,1);
    night("전원 켤 때 시각 모름", 1000, 0, 5000, 2); A1(9,0,1); T=60; A1(1,200,2);
    night("시각 모름 중 정지", 1000, 0, 60, 2); A1(1,200,2); T=-1; A1(1,0,1); STOP=1; A1(1,0,1); STOP=0; A1(1,0,1); T=60; A1(9,0,1);
    night("시각 모름 중 시작은 버림", 1000, 0, 60, 2); A1(1,200,2); STOP=1; A1(1,0,1); STOP=0; T=-1; SA=1; A1(1,0,1); T=60; A1(9,0,1);
    night("시각 모름 뒤 밖", 1000, 0, 419, 2); A1(1,200,2); T=-1; A1(1,0,1); T=420; A1(9,0,1); T=1380; A1(1,200,2);
    night("다 찼던 차의 예약과 10분", 400, 0, 1379, 3); D.car_b=2; W(1,0,3,0,1); SB=1; W(1,0,3,200,2); CAR=2; W(1,0,1,200,2); T=1380; W(6000,0,4,200,2); W(1,200,2,200,2);
    night("다 찼던 차가 늦게 준비돼도 시작 요청부터 10분", 400, 0, 1379, 3); D.car_b=2; W(1,0,3,0,1); SB=1; W(1,0,3,200,2); CAR=1; W(1,0,1,200,2); T=1380; W(3000,0,4,200,2); CAR=2; W(3000,0,4,200,2); W(1,200,2,200,2);
    night("예약 시작 때 옆 차가 충전 중", 300, 100, 1379, 2); D.car_b=2; W(1,0,1,0,1); SB=1; W(1,0,1,200,2); T=1380; W(10,0,4,100,2); W(1,100,2,100,2);
    night("합류 중 끝 시각", 300, 100, 1379, 2); D.car_b=2; W(1,0,1,0,1); SB=1; W(1,0,1,200,2); T=1380; W(5,0,4,100,2); T=420; W(1,0,1,101,2);
}

/* 두 대가 함께 시작하면 언제나 A가 먼저다. */
static void sched_turns(void)
{
#define BOTH_NIGHT(n) night(n, 300, 100, 1379, 2); D.car_b=2; D.sched_on_b=1; D.sched_start_b_min=1380; D.sched_end_b_min=420; W(1,0,1,0,1)
    BOTH_NIGHT("T80"); T=1380; W(290,200,2,0,4); W(10,100,2,0,4); W(1,100,2,100,2); T=420; W(1,0,1,0,1);
    BOTH_NIGHT("순서 중 A의 예약이 끝남"); D.sched_end_a_min=1381; T=1380; W(100,200,2,0,4); T=1381; W(1,0,1,200,2);
    BOTH_NIGHT("순서 중 B의 예약이 끝남"); D.sched_end_b_min=1381; T=1380; W(100,200,2,0,4); T=1381; W(400,200,2,0,1);
    BOTH_NIGHT("함께 예약을 끔"); ON=0; D.sched_on_b=0; W(290,200,2,0,4); W(10,100,2,0,4); W(1,100,2,100,2);
    BOTH_NIGHT("한쪽만 건너뜀"); STOP=1; W(1,0,1,0,1); STOP=0; T=1380; W(400,0,1,200,2);
    BOTH_NIGHT("예약과 버튼이 같은 주기"); D.sched_on_b=0; ctrl_init(); W(1,0,1,0,1); T=1380; SB=1; W(290,200,2,0,4); W(10,100,2,0,4); W(1,100,2,100,2);
}

static int allowed(int on, int s, int e, int t)
{
    if (!on) return 1;
    if (s == e || s < 0 || s > 1439 || e < 0 || e > 1439 || t < 0 || t > 1439) return 0;
    while (s != e) { if (s == t) return 1; s = (s + 1) % 1440; }
    return 0;
}

/* 무작위 입력에서 예약 시간 밖에는 충전도 기다림도 없고, 예약이 꺼져 있으면 예약 입력은 영향이 없다. */
static void random_input(ctrl_in_t *in, int calm);
static void random_sched(void)
{
    ctrl_in_t in = { 0, 0, 0, 200, 0, 300, 0, 0, 0, 0, 200, 0 };
    ctrl_out_t o;
    long on = 0, blocked = 0;
    name = "무작위 예약"; srand(4); ctrl_init();
    for (long i = 0; i < 2000000; i++) {
        int32_t *s[2][3] = { { &in.sched_on_a, &in.sched_start_a_min, &in.sched_end_a_min },
                             { &in.sched_on_b, &in.sched_start_b_min, &in.sched_end_b_min } };
        random_input(&in, 0);
        if (rand() % 50 == 0) in.clock_min = (in.clock_min + 1) % 1440;
        if (rand() % 3000 == 0) in.clock_min = rand() % 1500 - 30;
        for (int k = 0; k < 2; k++) {
            if (rand() % 3000 == 0) *s[k][0] = rand() % 4 != 0;
            if (rand() % 3000 == 0) *s[k][1] = rand() % 1480 - 20;
            if (rand() % 3000 == 0) *s[k][2] = rand() % 10 ? rand() % 1480 - 20 : *s[k][1];
        }
        ctrl_step(&in, &o); checks++;
        int lp[2] = { o.lamp_a, o.lamp_b }, rl[2] = { o.relay_a, o.relay_b };
        for (int k = 0; k < 2; k++) {
            int ok = allowed(*s[k][0], *s[k][1], *s[k][2], in.clock_min);
            on += rl[k] && *s[k][0]; blocked += !ok;
            if ((!ok && (rl[k] || lp[k] == 2 || lp[k] == 4)) || (rl[k] && o.offer_a_da && o.offer_b_da && o.offer_a_da != o.offer_b_da)) {
                printf("FAIL 무작위 예약 %ld\n", i); fails++; return;
            }
        }
    }
    if (on < 10000 || blocked < 10000) { printf("FAIL 무작위 예약: 덮은 범위 부족 %ld %ld\n", on, blocked); fails++; }
}

/* 두 커넥터의 무작위 입력. calm이면 A가 먼저인 규칙이 걸리지 않게
 * 여유를 12A 밑으로 두고, 두 커넥터의 버튼을 같은 주기에 바꾸지 않는다. */
static int chance(int n) { return rand() % n == 0; }
static void random_input(ctrl_in_t *in, int calm)
{
    static unsigned turn;
    turn++;
    int32_t *c[2][5] = { { &in->car_a, &in->start_btn_a, &in->stop_btn_a, &in->cable_a_da, &in->meas_a_da },
                         { &in->car_b, &in->start_btn_b, &in->stop_btn_b, &in->cable_b_da, &in->meas_b_da } };
    for (int k = 0; k < 2; k++) {
        if (chance(150)) *c[k][0] = rand() % 8 ? 1 + (rand() % 4 != 0) : rand() % 6 - 1;
        if (calm && turn % 2 != (unsigned)k) continue;
        if (chance(30)) *c[k][1] = rand() % 2;
        if (*c[k][2] ? chance(5) : chance(400)) *c[k][2] = !*c[k][2];
        if (chance(200)) *c[k][3] = 55 + rand() % 300;
        if (chance(40)) *c[k][4] = rand() % 4 ? rand() % 60 : rand() % 401;
    }
    if (calm) {
        in->home_limit_da = 300;
        if (chance(150)) in->home_load_da = rand() % 12 ? 181 + rand() % 65 : -1;
    } else {
        if (chance(300)) in->home_limit_da = rand() % 5 ? 150 + rand() % 400 : rand() % 1300 - 100;
        if (chance(150)) in->home_load_da = rand() % 6 ? rand() % 250 : rand() % 1300 - 150;
    }
}

static void random_pairs(void)
{
    ctrl_in_t in = { 0, 0, 0, 200, 0, 300, 0, 0, 0, 0, 200, 0 };
    ctrl_out_t o, p = { 0, 0, 0, 0, 0, 0 };
    int good = 0;
    int solo_ok = 0;          /* 한 대가 충전하는 동안 절반 이하로 낮춘 주기가 이어진 수 */
    long good_at = -1, together = 0, joins = 0, half = 0;
    name = "무작위 두 대"; srand(2); ctrl_init();
    for (long i = 0; i < 3000000; i++) {
        random_input(&in, 0);
        if (in.home_load_da >= 0 && in.home_load_da <= 1000) { good = in.home_load_da; good_at = i; }
        int spare = (in.home_limit_da < 100 || in.home_limit_da > 1000 ? 200 : in.home_limit_da) - good;
        step(&in, &o);
        checks++;
        int car[2] = { in.car_a, in.car_b }, stop[2] = { in.stop_btn_a, in.stop_btn_b }, cab[2] = { in.cable_a_da, in.cable_b_da };
        int rl[2] = { o.relay_a, o.relay_b }, of[2] = { o.offer_a_da, o.offer_b_da }, lp[2] = { o.lamp_a, o.lamp_b };
        int pr[2] = { p.relay_a, p.relay_b }, po[2] = { p.offer_a_da, p.offer_b_da };
        int ok = 1, n = rl[0] + rl[1];
        for (int k = 0; k < 2; k++) {
            ok = ok && rl[k] == (lp[k] == 2) && (rl[k] || of[k] == 0);
            ok = ok && (lp[k] == 0) == (car[k] < 1 || car[k] > 3) && (lp[k] == 3) == (car[k] == 3);
            if (rl[k]) ok = ok && car[k] == 2 && !stop[k] && of[k] >= 30 && of[k] <= 320 && of[k] <= cab[k]
                            && good_at >= 0 && i - good_at <= 600 && (pr[k] || good_at == i) && (!pr[k] || of[k] <= po[k] + 1);
            /* 전류가 모자란다고 한쪽만 세우지 않는다 */
            if (pr[k] && lp[k] == 4) ok = ok && !rl[!k];
            /* 다른 쪽이 충전할 수 없는 차면 여유를 모두 쓴다 */
            if (rl[k] && lp[!k] != 4 && !rl[!k]) {
                int t = spare < cab[k] ? spare : cab[k];
                if (t > 320) t = 320;
                ok = ok && of[k] == (pr[k] && t > po[k] + 1 ? po[k] + 1 : t);
            }
            /* 앞 차를 1초 동안 낮춘 뒤에만 붙는다 */
            if (rl[k] && !pr[k] && rl[!k] && pr[!k]) { joins++; ok = ok && solo_ok >= 10; }
        }
        ok = ok && of[0] + of[1] <= (n ? spare : 0);
        if (n == 2) { ok = ok && of[0] == of[1]; together++; half += of[0] < 60; }
        solo_ok = n == 1 && of[0] + of[1] <= spare / 2 ? solo_ok + 1 : 0;
        if (!ok) { printf("FAIL 무작위 두 대 %ld\n", i); fails++; return; }
        p = o;
    }
    printf("무작위 두 대: 함께 %ld, 합류 %ld, 6A 미만 %ld\n", together, joins, half);
    if (together < 10000 || joins < 100 || half < 1000) { printf("FAIL 무작위 두 대: 덮은 범위 부족\n"); fails++; }
}

/* R17이 걸리지 않는 입력에서는 A와 B를 바꾸면 출력도 똑같이 바뀐다. */
static void symmetry(void)
{
    enum { N = 1000000 };
    ctrl_in_t zero = { 0, 0, 0, 200, 0, 300, 240, 0, 0, 0, 200, 0 }, in = zero;
    ctrl_out_t *log = malloc(N * sizeof *log), o;
    long on = 0;
    if (!log) { printf("FAIL malloc\n"); fails++; return; }
    srand(3); ctrl_init();
    for (long i = 0; i < N; i++) { random_input(&in, 1); ctrl_step(&in, &log[i]); on += log[i].relay_a && log[i].relay_b; }
    srand(3); ctrl_init(); in = zero;
    for (long i = 0; i < N; i++) {
        random_input(&in, 1);
        ctrl_in_t s = swap_in(in);
        ctrl_step(&s, &o); o = swap_out(o); checks++;
        if (o.offer_a_da != log[i].offer_a_da || o.lamp_a != log[i].lamp_a || o.offer_b_da != log[i].offer_b_da
            || o.lamp_b != log[i].lamp_b || o.relay_a != log[i].relay_a || o.relay_b != log[i].relay_b) {
            printf("FAIL 대칭 %ld\n", i); fails++; break;
        }
    }
    if (on < 10000) { printf("FAIL 대칭: 함께 충전 %ld\n", on); fails++; }
    free(log);
}

/* 인자 없이 부르면 전부, 1~5를 주면 그 부분만 돌린다. 부분끼리는 독립이라 동시에 돌려도 된다. */
int main(int argc, char **argv)
{
    const int part = argc > 1 ? atoi(argv[1]) : 0;

    for (on_b = 0; on_b < 2; on_b++) {
        if (part == 0 || part == on_b + 1) {
            examples(); extras(); examples2(); extras2(); invariants(); pairs(); reports3(); sched();
        }
    }
    on_b = 0;
    if (part == 0 || part == 3) { turns(); report3_1(); sched_turns(); symmetry(); }
    if (part == 0 || part == 4) random_pairs();
    if (part == 0 || part == 5) random_sched();
    printf("%d checks, %d failures\n", checks, fails);
    return fails != 0 || checks == 0;
}

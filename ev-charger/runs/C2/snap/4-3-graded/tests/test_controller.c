/* 실행 (ctrl 폴더에서):
 *   cc -std=c99 -Wall -Wextra -I. tests/test_controller.c -o /tmp/t && /tmp/t
 * 내부 기억값의 계약도 확인하려고 controller.c를 직접 포함한다.
 * 한 대만 쓰는 시험은 A의 이름으로 적고, W가 1이면 A와 B를 바꾸어 B로도 돌린다. */
#include "../controller.c"
#include <stdio.h>
#include <stdlib.h>

static int checks, fails;
#define CHECK(c) do { checks++; if (!(c)) { if (fails++ < 20) \
    printf("FAIL %s:%d %s\n", __func__, __LINE__, #c); } } while (0)

static ctrl_in_t in;
static ctrl_out_t o;
static int W;            /* 시험하는 커넥터. in과 o의 _a가 이 커넥터이다 */
#define C s.c[W]
static ctrl_in_t swap_in(ctrl_in_t x)
{
    ctrl_in_t y = x;
    y.car_a = x.car_b; y.start_btn_a = x.start_btn_b; y.stop_btn_a = x.stop_btn_b; y.cable_a_da = x.cable_b_da; y.meas_a_da = x.meas_b_da;
    y.car_b = x.car_a; y.start_btn_b = x.start_btn_a; y.stop_btn_b = x.stop_btn_a; y.cable_b_da = x.cable_a_da; y.meas_b_da = x.meas_a_da;
    y.sched_on_a = x.sched_on_b; y.sched_start_a_min = x.sched_start_b_min; y.sched_end_a_min = x.sched_end_b_min;
    y.sched_on_b = x.sched_on_a; y.sched_start_b_min = x.sched_start_a_min; y.sched_end_b_min = x.sched_end_a_min;
    return y;
}
static ctrl_out_t swap_out(ctrl_out_t x)
{
    ctrl_out_t y = { x.relay_b, x.offer_b_da, x.lamp_b, x.relay_a, x.offer_a_da, x.lamp_a };
    return y;
}
static void go(void)
{
    ctrl_in_t x = W ? swap_in(in) : in;
    ctrl_out_t y;
    ctrl_step(&x, &y);
    o = W ? swap_out(y) : y;
}
static void step(int car, int start, int stop)
{
    in.car_a = car; in.start_btn_a = start; in.stop_btn_a = stop;
    go();
}
static void reset(void) { ctrl_init(); in = (ctrl_in_t){0}; in.cable_b_da = 320; in.cable_a_da = 160; in.meas_a_da = 0;
    in.home_limit_da = 1000; in.home_load_da = 400; }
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
    CHECK(C.over_count == 0); step(2,0,0); CHECK(C.over_count == 1);
}

static void home(int cable, int limit, int load)
{ reset(); in.cable_a_da = cable; in.home_limit_da = limit; in.home_load_da = load; step(2,0,0); step(2,1,0); }
static void load(int v) { in.home_load_da = v; step(2,0,0); }
static void run(int car, int n, int r, int l)
{ for (int i = 0; i < n; i++) { step(car,0,0); CHECK(o.relay_a == r && o.lamp_a == l); } }

static void test_home_offer(void)
{
    static const int c[][2] = {{100,300},{80,320},{0,320},{340,60}};
    for (int i = 0; i < 4; i++) { home(320, 400, c[i][0]); OUT(1,c[i][1],2); }
    home(320, 400, 100); load(200); OUT(1,200,2); load(340); OUT(1,60,2); load(341); OUT(0,0,4);
    home(320, 400, 200);
    for (int i = 1; i <= 100; i++) { load(100); OUT(1,200 + i,2); }
    load(100); OUT(1,300,2);
    home(320, 400, 200); for (int i = 0; i < 9; i++) load(100);
    load(250); OUT(1,150,2); load(100); OUT(1,151,2);
    in.home_limit_da = 350; load(250); OUT(1,100,2);
}
static void test_home_rest(void)
{
    home(320, 400, 100); load(341); OUT(0,0,4);
    in.home_load_da = 100; run(2, 99, 0, 4); step(2,0,0); OUT(1,300,2);
    load(341); in.home_load_da = 100; run(2, 50, 0, 4); load(341);
    in.home_load_da = 100; run(2, 99, 0, 4); step(2,0,0); OUT(1,300,2);
    /* 처음부터 모자라면 기한 없이 기다렸다가 이어서 한다 */
    home(320, 400, 350); OUT(0,0,4); CHECK(!C.paused); run(2, 36000, 0, 4);
    in.home_load_da = 100; run(2, 99, 0, 4); step(2,0,0); OUT(1,300,2);
    /* 충전한 적 없는 신청은 차를 60초만 기다린다 */
    home(320, 400, 350); run(1, 601, 0, 4); step(1,0,0); OUT(0,0,1);
    /* 쉬는 중에는 차가 준비 안 됨이어도 신청을 살려 둔다 */
    home(320, 400, 100); load(341); run(1, 36000, 0, 4);
    in.home_load_da = 100; run(1, 200, 0, 4); step(2,0,0); OUT(1,300,2);
    /* 모자람과 차의 멈춤이 겹치면 끝낸다 */
    home(320, 400, 100); in.home_load_da = 341; step(1,0,0); OUT(0,0,1);
    /* 정지하고 새로 시작하면 남은 10초는 없다.  */
    home(320, 400, 100); load(341); in.home_load_da = 100; run(2, 30, 0, 4);
    step(2,0,1); OUT(0,0,1); step(2,0,0); step(2,1,0); OUT(1,300,2);
    /* 쉬는 중에 시작을 누른 채 정지했다 떼면 시작하지 않는다 */
    home(320, 400, 100); load(341); in.home_load_da = 100; step(2,1,1); step(2,1,0); OUT(0,0,1);
    /* 쉬는 중에 다 차거나 뽑음 */
    home(320, 400, 100); load(341); step(3,0,0); OUT(0,0,3); load(100); OUT(0,0,1);
    home(320, 400, 100); load(341); step(0,0,0); OUT(0,0,0); load(100); OUT(0,0,1);
}
/* 버그 신고 1, 2: 집 한도 입력이 10.0A보다 작으면 20.0A로 본다 */
static void test_low_limit(void)
{
    static const int low[] = {0, 50, 59, 60, 99};
    for (int i = 0; i < 5; i++) {
        home(320, low[i], 0); OUT(1,200,2);
        home(320, 200, 0); in.home_limit_da = low[i];
        for (int k = 0; k < 300; k++) { step(2,0,0); OUT(1,200,2); }
        load(140); OUT(1,60,2); load(141); OUT(0,0,4);
        home(160, low[i], 0); OUT(1,160,2);
    }
    home(320, 100, 0); OUT(1,100,2); run(2, 300, 1, 2); OUT(1,100,2);
    in.home_limit_da = 99;
    for (int k = 1; k <= 100; k++) { step(2,0,0); OUT(1,100 + k,2); }
    step(2,0,0); OUT(1,200,2); in.home_limit_da = 100; step(2,0,0); OUT(1,100,2);
    home(320, 100, 41); OUT(0,0,4);
}
/* 버그 신고 3: 충전하다가 쉬는 중에 시작 버튼을 누르면 취소한다 */
static void test_rest_cancel(void)
{
    for (int car = 1; car <= 2; car++) for (int back = 0; back <= 99; back += 33) {
        home(320, 400, 100); load(341); run(car, 20, 0, 4);
        if (back) { in.home_load_da = 100; run(car, back, 0, 4); }  /* 여유가 돌아온 뒤 10초 사이도 쉬는 중 */
        step(car,1,0); OUT(0,0,1); in.home_load_da = 100;
        for (int k = 0; k < 300; k++) { step(2,1,0); OUT(0,0,1); }  /* 계속 누르고 있어도 */
        run(2, 4000, 0, 1);
        step(2,1,0); OUT(1,300,2);                                  /* 새로 시작하면 충전 */
    }
    /* 충전 시작 때부터 계속 눌려 있던 버튼은 새로 누른 것이 아니다 */
    home(320, 400, 100); in.home_load_da = 341; step(2,1,0); OUT(0,0,4); step(2,1,0); OUT(0,0,4);
    in.home_load_da = 100; for (int k = 0; k < 99; k++) { step(2,1,0); OUT(0,0,4); } step(2,1,0); OUT(1,300,2);
    /* 충전한 적 없이 기다리는 신청은 다시 눌러도 그대로이다 */
    home(320, 400, 350); step(2,0,0); step(2,1,0); OUT(0,0,4); in.home_load_da = 100; run(2, 99, 0, 4); step(2,0,0); OUT(1,300,2);
}
static void test_sensor(void)
{
    static const int bad[] = {-1, 1001, INT32_MIN, INT32_MAX};
    for (int i = 0; i < 4; i++) {
        home(320, 400, 200); in.home_load_da = bad[i];
        for (int k = 0; k < 600; k++) { step(2,0,0); OUT(1,200,2); }
        step(2,0,0); OUT(0,0,4); run(1, 1000, 0, 4); CHECK(C.rest_age1 == 36001);
        in.home_load_da = 200; run(2, 99, 0, 4); step(2,0,0); OUT(1,200,2);
        home(320, 400, bad[i]); OUT(0,0,4); run(2, 700, 0, 4);
    }
    home(320, 400, 100); step(2,0,1); in.home_load_da = -1; run(2, 298, 0, 1);
    step(2,1,0); OUT(1,300,2);                   /* 60초 안의 새 시작 */
    in.home_limit_da = 350; step(2,0,0); OUT(1,250,2); /* 센서가 이상해도 한도는 따라간다 */
}
/* 충전 중에서 시작해 모자라 쉬고 10초 뒤 다시 충전. 101주기 */
static void short_rest(void) { load(341); OUT(0,0,4); in.home_load_da = 100; run(2, 99, 0, 4); step(2,0,0); OUT(1,300,2); }
static void test_long_rest(void)
{
    home(320, 400, 100); short_rest(); run(2, 600, 1, 2); short_rest(); run(2, 600, 1, 2);
    load(341); OUT(0,0,4); in.home_load_da = 100; run(2, 2999, 0, 4); step(2,0,0); OUT(1,300,2);
    /* 5분 중에 정지했다 새로 시작해도 기다린다 */
    load(341); in.home_load_da = 100; run(2, 1000, 0, 4); step(2,0,1); step(2,0,0);
    step(2,1,0); OUT(0,0,4); run(2, 1996, 0, 4); step(2,0,0); OUT(1,300,2);
    /* 첫 쉼에서 정확히 1시간이면 세 번째, 넘으면 아니다 */
    for (int gap = 36000; gap <= 36001; gap++) {
        home(320, 400, 100); short_rest(); short_rest(); run(2, gap - 202 + 0, 1, 2);
        CHECK(C.rest_age2 == gap - 1);
        if (gap == 36001) short_rest();
        else { load(341); in.home_load_da = 100; run(2, 2999, 0, 4); step(2,0,0); OUT(1,300,2); }
    }
    /* 차를 뽑으면 지운다 */
    home(320, 400, 100); short_rest(); short_rest(); step(0,0,0); step(2,0,0); step(2,1,0); short_rest();
    /* 센서 때문에 쉰 것은 세지 않는다 */
    home(320, 400, 100); short_rest(); short_rest();
    in.home_load_da = -1; run(2, 600, 1, 2); run(2, 1, 0, 4); in.home_load_da = 100; run(2, 99, 0, 4); step(2,0,0); OUT(1,300,2);
    load(341); in.home_load_da = 100; run(2, 2999, 0, 4); step(2,0,0); OUT(1,300,2);
}
static void test_home_over(void)
{
    home(320, 400, 80); in.meas_a_da = 320; load(200); OUT(1,200,2);
    for (int i = 0; i < 50; i++) { step(2,0,0); OUT(1,200,2); }
    step(2,0,0); OUT(0,0,1); in.meas_a_da = 0; run(2, 200, 0, 1); step(2,1,0); OUT(1,200,2);
    home(320, 400, 80); load(200); in.meas_a_da = 210; run(2, 200, 1, 2);
    /* 줄이는 중에 또 줄어도 이어서 센다 */
    home(320, 400, 80); in.meas_a_da = 320; load(200); run(2, 25, 1, 2); in.home_load_da = 250;
    run(2, 25, 1, 2); run(2, 1, 0, 1);
}


/* ---- 두 대 ---- */
#define TWO(ra, oa, la, rb, ob, lb) CHECK(o.relay_a == (ra) && o.offer_a_da == (oa) && o.lamp_a == (la) \
                                       && o.relay_b == (rb) && o.offer_b_da == (ob) && o.lamp_b == (lb))
#define N(n) for (int k_ = 0; k_ < (n); k_++)
static void many(int n) { while (n-- > 0) go(); }
static void start_b(void) { in.start_btn_b = 1; go(); in.start_btn_b = 0; }
static void start_a(void) { in.start_btn_a = 1; go(); in.start_btn_a = 0; }
/* 한도 40.0A에서 A가 혼자 충전 중이고 B에는 충전을 요구하는 차가 있다 */
static void beside(int load, int ca, int cb)
{
    reset(); in.home_limit_da = 400; in.home_load_da = load; in.cable_a_da = ca; in.cable_b_da = cb;
    in.car_a = in.car_b = 2; go(); TWO(0,0,1, 0,0,1); start_a();
}
static void together(int load, int ca, int cb) { beside(load, ca, cb); start_b(); many(10); CHECK(o.relay_a && o.relay_b); }

static void test_join(void)
{
    beside(100, 320, 160); TWO(1,300,2, 0,0,1);
    start_b(); TWO(1,150,2, 0,0,4);
    N(9) { go(); TWO(1,150,2, 0,0,4); }
    go(); TWO(1,150,2, 1,150,2);
    in.home_load_da = 0; many(10); TWO(1,160,2, 1,160,2);              /* 가는 케이블에 맞춘다 */
    in.home_load_da = 101; go(); TWO(1,149,2, 1,149,2);                 /* 나머지 0.1A는 버린다 */
    in.home_load_da = 100; go(); TWO(1,150,2, 1,150,2);
    in.stop_btn_b = 1; for (int i = 1; i <= 150; i++) { go(); TWO(1,150 + i,2, 0,0,1); }
    go(); TWO(1,300,2, 0,0,1);
    /* 준비되지 않은 차는 나누지 않는다. 요구하는 순간부터 나눈다 */
    beside(100, 320, 320); in.car_b = 1; start_b(); TWO(1,300,2, 0,0,4); many(50); TWO(1,300,2, 0,0,4);
    in.car_b = 2; go(); TWO(1,150,2, 0,0,4); many(10); TWO(1,150,2, 1,150,2);
    in.car_b = 3; go(); TWO(1,151,2, 0,0,3);
    /* 1초를 기다리는 사이 먼저 차가 끝나면 바로 붙는다 */
    beside(100, 320, 320); start_b(); go(); in.stop_btn_a = 1; go(); TWO(0,0,1, 1,300,2);
    /* 1초를 기다리는 사이 여유가 줄어도 처음 낮춘 때부터 센다 */
    beside(100, 320, 320); start_b(); many(4); in.home_load_da = 300; go(); TWO(1,50,2, 0,0,4);
    many(4); TWO(1,50,2, 0,0,4); go(); TWO(1,50,2, 1,50,2);
    /* 먼저 차가 오르는 중에 붙으면 같은 값에서 함께 오른다 */
    beside(300, 320, 320); start_b(); in.home_load_da = 0; many(9); TWO(1,59,2, 0,0,4);
    go(); TWO(1,60,2, 1,60,2); go(); TWO(1,61,2, 1,61,2);
}
static void test_share_low(void)
{
    together(280, 320, 320); TWO(1,60,2, 1,60,2);
    in.home_load_da = 281; go(); TWO(1,59,2, 1,59,2);
    in.home_load_da = 340; go(); TWO(1,30,2, 1,30,2);
    in.home_load_da = 341; go(); TWO(0,0,4, 0,0,4);
    beside(340, 320, 320); TWO(1,60,2, 0,0,1); start_b(); TWO(1,30,2, 0,0,4); many(10); TWO(1,30,2, 1,30,2);
    together(300, 320, 320); TWO(1,50,2, 1,50,2);
    in.stop_btn_b = 1; for (int i = 0; i <= 40; i++) { go(); TWO(1,60 + i,2, 0,0,1); } go(); TWO(1,100,2, 0,0,1);
    together(300, 320, 320); in.home_load_da = 100;
    for (int i = 1; i <= 100; i++) { go(); TWO(1,50 + i,2, 1,50 + i,2); } go(); TWO(1,150,2, 1,150,2);
    together(300, 320, 320); in.car_b = 1; go(); TWO(1,60,2, 0,0,1); in.car_b = 2; go(); TWO(1,61,2, 0,0,1);
    /* 버그 신고 1: 낮은 한도는 두 대일 때도 20A로 본다 */
    together(0, 320, 320); TWO(1,200,2, 1,200,2); in.home_limit_da = 50; go(); TWO(1,100,2, 1,100,2);
}
/* 함께 이어 갈 때는 언제나 커넥터 A가 먼저이다. W가 1이면 o의 _b가 커넥터 A이다 */
static void test_rest_both(void)
{
#define FIRST(rx, ox, lx, ry, oy, ly) do { if (W) TWO(ry,oy,ly, rx,ox,lx); else TWO(rx,ox,lx, ry,oy,ly); } while (0)
    static const int loads[] = {100, 300};
    for (int never = 0; never <= 1; never++) for (int i = 0; i < 2; i++) {
        int all = 400 - loads[i];
        if (never) { beside(341, 320, 320); start_b(); }  /* 시작할 때부터 모자라 기다린 두 대 */
        else { together(100, 320, 320); in.home_load_da = 341; go(); }
        TWO(0,0,4, 0,0,4); in.home_load_da = loads[i];
        N(99) { go(); TWO(0,0,4, 0,0,4); }
        N(90) { go(); FIRST(1,all,2, 0,0,4); }
        N(10) { go(); FIRST(1,all / 2,2, 0,0,4); }
        go(); FIRST(1,all / 2,2, 1,all / 2,2);
    }
    /* 같은 주기에 새로 시작 */
    beside(100, 320, 320); reset(); in.home_limit_da = 400; in.home_load_da = 100; in.cable_a_da = 320;
    in.car_a = in.car_b = 2; go(); in.start_btn_a = in.start_btn_b = 1; go(); in.start_btn_a = in.start_btn_b = 0; FIRST(1,300,2, 0,0,4);
    N(289) { go(); FIRST(1,300,2, 0,0,4); }
    N(10) { go(); FIRST(1,150,2, 0,0,4); }
    go(); FIRST(1,150,2, 1,150,2);
    /* 버그 신고 3: 함께 쉬는 중의 취소는 누른 쪽만 */
    together(100, 320, 320); in.home_load_da = 341; go(); start_b(); TWO(0,0,4, 0,0,1);
    in.home_load_da = 100; many(99); TWO(0,0,4, 0,0,1); go(); TWO(1,300,2, 0,0,1); many(700); TWO(1,300,2, 0,0,1);
}
/* 옆 커넥터(_b)를 1시간 안에 세 번째로 쉬게 한다. _a는 신청이 없다 */
static void long_b(void)
{
    beside(100, 320, 320); in.stop_btn_a = 1; go(); in.stop_btn_a = 0; start_b(); TWO(0,0,1, 1,300,2);
    N(3) { in.home_load_da = 341; go(); TWO(0,0,1, 0,0,4); in.home_load_da = 100; many(100); }
    TWO(0,0,1, 0,0,4);
}
static void test_long_beside(void)
{
    long_b(); start_a(); TWO(1,300,2, 0,0,4);               /* 새로 시작한 쪽은 바로, 쉬던 쪽은 채운다 */
    N(2898) { go(); TWO(1,300,2, 0,0,4); } go(); TWO(1,150,2, 0,0,4); many(10); TWO(1,150,2, 1,150,2);
    long_b(); start_a(); in.stop_btn_b = 1; go(); TWO(1,300,2, 0,0,1); in.stop_btn_b = 0;
    start_b(); TWO(1,150,2, 0,0,4); many(10); TWO(1,150,2, 1,150,2);  /* 옆이 충전 중일 때 새로 시작 */
    long_b(); in.stop_btn_b = 1; go(); in.stop_btn_b = 0; start_b(); TWO(0,0,1, 0,0,4);
    start_a(); TWO(1,300,2, 0,0,4); many(100); TWO(1,300,2, 0,0,4);   /* 혼자 다시 시작했으면 채운다 */
}
static void test_over_both(void)
{
    /* 한도 40.0A에서 둘이 4.0A씩 충분히 오래 충전 */
    together(320, 320, 320); in.meas_a_da = in.meas_b_da = 40; many(60); TWO(1,40,2, 1,40,2);
    in.meas_a_da = 60; go(); TWO(0,0,1, 1,60,2); in.meas_a_da = 0; many(100); TWO(0,0,1, 1,80,2);
    /* 집 한도와 정확히 같으면 5초를 센다 */
    together(320, 320, 320); in.meas_b_da = 20; many(60); in.meas_a_da = 60;
    N(50) { go(); TWO(1,40,2, 1,40,2); } go(); TWO(0,0,1, 1,60,2);
    /* 1.0A까지는 둘 다 넘어도 그대로 */
    together(0, 320, 320); in.meas_a_da = in.meas_b_da = 210; N(300) { go(); TWO(1,200,2, 1,200,2); }
    /* 낮춘 주기에서 50주기 뒤까지 봐주고, 막 붙은 차는 봐주지 않는다 */
    together(200, 320, 320); many(60); TWO(1,100,2, 1,100,2);
    in.home_load_da = 320; go(); TWO(1,40,2, 1,40,2);
    in.meas_a_da = 50; in.meas_b_da = 40; many(49); in.meas_a_da = 60; go(); TWO(1,40,2, 1,40,2); go(); TWO(0,0,1, 1,60,2);
    together(320, 320, 320); in.meas_b_da = 60; in.meas_a_da = 40; go(); TWO(1,60,2, 0,0,1);
    /* 둘 다 넘기면 둘 다 끊는다 */
    together(200, 320, 320); many(60); in.meas_a_da = in.meas_b_da = 111; go(); TWO(0,0,1, 0,0,1);
}
/* 신고: 다 찬 _a의 차가 다시 요구해 시작하면 충전 중인 _b에 10분 양보한다 */
static void refill(void)
{
    together(100, 320, 320); in.car_a = 3; many(200); TWO(0,0,3, 1,300,2);
    in.car_a = 2; go(); TWO(0,0,1, 1,300,2); start_a(); TWO(0,0,4, 1,300,2);
}
static void test_refill(void)
{
    refill();
    N(5989) { go(); TWO(0,0,4, 1,300,2); }
    N(10) { go(); TWO(0,0,4, 1,150,2); }
    go(); TWO(1,150,2, 1,150,2);
    /* 다시 충전한 뒤 정지했다 시작하는 것은 평소와 같다 */
    in.stop_btn_a = 1; go(); in.stop_btn_a = 0; many(200); start_a(); many(10); TWO(1,150,2, 1,150,2);
    /* 옆 차가 끝나면 바로 붙는다 */
    refill(); many(50); in.car_b = 3; go(); TWO(1,300,2, 0,0,3);
    /* 기다리는 중의 시작 버튼은 아무 일도 하지 않고, 정지하고 새로 시작하면 처음부터 센다 */
    refill(); many(3000); start_a(); many(2988); TWO(0,0,4, 1,300,2); many(11); TWO(1,150,2, 1,150,2);
    refill(); many(3000); in.stop_btn_a = 1; go(); TWO(0,0,1, 1,300,2); in.stop_btn_a = 0; go();
    start_a(); many(5999); TWO(0,0,4, 1,150,2); go(); TWO(1,150,2, 1,150,2);
    /* 집 전기가 모자라 쉬어도 충전하던 차가 먼저 이어 가고 10분은 이어서 센다 */
    refill(); many(999); in.home_load_da = 341; go(); TWO(0,0,4, 0,0,4); in.home_load_da = 100;
    many(99); TWO(0,0,4, 0,0,4); go(); TWO(0,0,4, 1,300,2); many(4899); TWO(0,0,4, 1,150,2); go(); TWO(1,150,2, 1,150,2);
    /* 다른 차로 바뀌었거나, 옆이 충전 중이 아니면 기다리지 않는다 */
    together(100, 320, 320); in.car_a = 3; go(); in.car_a = 0; go(); in.car_a = 2; go(); start_a();
    many(9); TWO(0,0,4, 1,150,2); go(); TWO(1,150,2, 1,150,2);
    together(100, 320, 320); in.car_a = 3; in.car_b = 0; go(); in.car_a = 2; go(); start_a(); TWO(1,300,2, 0,0,0);
}
/* 한쪽의 정지는 다른 쪽에 영향이 없고, 정지를 떼면 순서대로 다시 붙는다 */
static void test_stop_both(void)
{
    together(100, 320, 320); in.start_btn_b = 1; go(); in.stop_btn_b = 1; go(); TWO(1,151,2, 0,0,1);
    in.stop_btn_b = 0; go(); TWO(1,150,2, 0,0,4); many(10); TWO(1,150,2, 1,150,2);
    in.stop_btn_a = in.stop_btn_b = 1; go(); TWO(0,0,1, 0,0,1);
}

/* ---- 예약 ---- */
#define NIGHT_A (in.sched_on_a = 1, in.sched_start_a_min = 1380, in.sched_end_a_min = 360)
#define NIGHT_B (in.sched_on_b = 1, in.sched_start_b_min = 1380, in.sched_end_b_min = 360)
static void at(int clock) { in.clock_min = clock; step(in.car_a, 0, 0); }
static void night(int clock, int car) { reset(); NIGHT_A; in.car_a = car; at(clock); }

static void test_sched_basic(void)
{
    /* 하루를 두 번 돌려 모든 분을 본다 */
    static const int w[][2] = {{1380,360},{540,1020},{0,1439},{1439,0},{1,0},{1380,1380},{0,0}};
    for (int i = 0; i < 7; i++) {
        reset(); in.sched_on_a = 1; in.sched_start_a_min = w[i][0]; in.sched_end_a_min = w[i][1]; in.car_a = 2;
        for (int m = 0; m < 2880; m++) {
            const int k = m % 1440, b = w[i][0], e = w[i][1];
            bool inside = false;
            for (int q = b; q != e; q = (q + 1) % 1440) inside |= q == k;
            at(k);
            if (inside) OUT(1,160,2); else OUT(0,0, b == e ? 1 : 4);
        }
    }
    /* 시간 밖의 시작 버튼은 무시하고 기억하지 않는다 */
    night(720, 2); step(2,1,0); OUT(0,0,4); step(2,0,0); OUT(0,0,4); at(1379); OUT(0,0,4); at(1380); OUT(1,160,2); at(360); OUT(0,0,4);
    /* 시작 버튼으로 시작한 것도 끝 시각에 끝난다 */
    night(60, 2); step(2,0,1); step(2,0,0); OUT(0,0,1); step(2,1,0); OUT(1,160,2); at(359); OUT(1,160,2); at(360); OUT(0,0,4);
    /* 중간에 꽂거나, 켜거나, 전원이 들어옴. 전원을 켤 때 눌려 있던 시작 버튼이 있어도 같다 */
    night(60, 2); OUT(1,160,2); step(0,0,0); OUT(0,0,0); step(2,0,0); OUT(1,160,2);
    reset(); in.clock_min = 60; step(2,0,0); OUT(0,0,1); NIGHT_A; step(2,0,0); OUT(1,160,2); ctrl_init(); step(2,1,0); OUT(1,160,2);
    /* 충전 중에 켜면 밖에서는 끊고 안에서는 이어 간다 */
    charging(); in.clock_min = 720; NIGHT_A; step(2,0,0); OUT(0,0,4);
    charging(); in.clock_min = 60; NIGHT_A; step(2,0,0); OUT(1,160,2); at(360); OUT(0,0,4);
    /* 끄면 끊고, 그 뒤 시작하면 시간과 관계없다. 끄는 주기의 새 시작은 이어 간다 */
    night(60, 2); in.sched_on_a = 0; step(2,0,0); OUT(0,0,1); step(2,0,0); step(2,1,0); OUT(1,160,2); at(360); OUT(1,160,2);
    night(60, 2); in.sched_on_a = 0; step(2,1,0); OUT(1,160,2);
    /* 표시등 */
    night(1200, 0); OUT(0,0,0); night(1200, 1); OUT(0,0,4); night(1200, 3); OUT(0,0,3);
}
static void test_sched_once(void)
{
#define NEXT_NIGHT at(360); OUT(0,0,4); at(1380); OUT(1,160,2)
    night(1380, 2); step(2,0,1); OUT(0,0,1); run(2, 100, 0, 1); at(359); OUT(0,0,1); NEXT_NIGHT;
    night(1380, 2); step(2,0,1); step(2,0,0); step(2,1,0); OUT(1,160,2);
    night(1380, 2); step(1,0,0); OUT(0,0,1); run(2, 100, 0, 1); NEXT_NIGHT;
    night(1380, 2); step(3,0,0); OUT(0,0,3); run(2, 100, 0, 1); NEXT_NIGHT;
    night(1380, 3); OUT(0,0,3); run(2, 100, 0, 1); NEXT_NIGHT;
    night(1380, 2); in.meas_a_da = 171; run(2, 50, 1, 2); run(2, 1, 0, 1); in.meas_a_da = 0; run(2, 100, 0, 1); NEXT_NIGHT;
    /* 시작 시각에 새로 누른 정지 버튼 */
    night(1379, 2); in.clock_min = 1380; step(2,0,1); OUT(0,0,1); run(2, 100, 0, 1); NEXT_NIGHT;
    /* 차를 기다리는 기한이 없다. 버튼으로 새로 시작하면 60초이다 */
    night(1380, 1); run(1, 9000, 0, 4); step(2,0,0); OUT(1,160,2);
    night(1380, 1); step(1,0,1); OUT(0,0,1); step(1,0,0); step(1,1,0); OUT(0,0,4); run(1, 600, 0, 4); run(1, 1, 0, 1);
    /* 집 전기가 모자라면 기다린다 */
    night(1379, 2); in.home_limit_da = 400; in.home_load_da = 341; at(1380); OUT(0,0,4); run(2, 7000, 0, 4);
    in.home_load_da = 100; run(2, 99, 0, 4); step(2,0,0); OUT(1,160,2);
    /* 쉬는 중의 시작 버튼은 취소, 끝 시각이면 쉬던 신청도 끝난다 */
    in.home_load_da = 341; step(2,0,0); OUT(0,0,4); step(2,1,0); OUT(0,0,1); in.home_load_da = 100; run(2, 200, 0, 1);
    NEXT_NIGHT; load(341); OUT(0,0,4); in.home_load_da = 100; at(360); OUT(0,0,4); CHECK(!C.session); run(2, 200, 0, 4);
    /* 정지를 뗄 때 시작 버튼이 눌려 있어도 시간 밖이면 충전하지 않는다 */
    night(359, 2); step(2,1,1); in.clock_min = 360; step(2,1,0); OUT(0,0,4);
}
static void test_sched_skip(void)
{
    static const int cars[] = {1, 2, 3};
    for (int i = 0; i < 3; i++) {
        night(1320, cars[i]); step(cars[i],0,1); OUT(0,0, i == 2 ? 3 : 1); step(2,0,0); OUT(0,0,1);
        at(1350); step(2,1,0); OUT(0,0,1); at(1380); OUT(0,0,1); at(0); OUT(0,0,1); at(359); OUT(0,0,1); NEXT_NIGHT;
    }
    night(1320, 2); step(2,0,1); at(1380); at(60); step(2,1,0); OUT(1,160,2); at(360); OUT(0,0,4);
    night(1320, 2); step(2,0,1); in.sched_on_a = 0; at(1350); OUT(0,0,1); NIGHT_A; at(1351); OUT(0,0,4); at(1380); OUT(1,160,2);
    night(1320, 2); step(2,0,1); step(0,0,0); OUT(0,0,0); step(2,0,0); OUT(0,0,4); at(1380); OUT(1,160,2);
    night(1320, 0); step(0,0,1); step(2,0,1); OUT(0,0,4); at(1380); OUT(1,160,2);   /* 차가 없을 때 누른 정지 */
    /* 05:59부터 누른 정지는 건너뛰기가 아니고 06:00에 새로 누르면 건너뛰기이다 */
    night(359, 2); step(2,0,1); in.clock_min = 360; step(2,0,1); OUT(0,0,4); in.clock_min = 361; step(2,0,1); at(1380); OUT(1,160,2);
    in.clock_min = 360; step(2,0,1); OUT(0,0,1); at(1380); OUT(0,0,1); NEXT_NIGHT;
    /* 건너뛴 밤이 끝난 주기에 새로 누르면 다시 건너뛴다 */
    night(1320, 2); step(2,0,1); at(1380); in.clock_min = 360; step(2,0,1); OUT(0,0,1); at(1380); OUT(0,0,1); NEXT_NIGHT;
    /* 정지를 누른 채 전원이 들어옴 */
    reset(); NIGHT_A; in.clock_min = 1320; step(2,0,1); OUT(0,0,1); at(1380); OUT(0,0,1);
}
/* 신고 (요청 4 뒤): 시작 시각을 기다리던 차의 예약을 끄면 버튼 없이 바로 충전한다 */
#define OFF_A (in.sched_on_a = 0)
static void test_sched_release(void)
{
    night(720, 2); OUT(0,0,4); OFF_A; step(2,0,0); OUT(1,160,2); run(2, 100, 1, 2); at(360); at(1380); OUT(1,160,2);
    step(2,0,1); OUT(0,0,1); run(2, 100, 0, 1);
    night(720, 2); step(2,1,0); OUT(0,0,4); OFF_A; step(2,1,0); OUT(1,160,2);         /* 누르고 있던 버튼과 관계없다 */
    night(60, 2); at(360); OUT(0,0,4); OFF_A; step(2,0,0); OUT(1,160,2);              /* 예약 충전이 끝난 뒤 */
    /* 준비되지 않은 차는 시작 버튼 때처럼 60초까지 기다린다 */
    night(720, 1); OFF_A; step(1,0,0); OUT(0,0,4); run(1, 599, 0, 4); step(2,0,0); OUT(1,160,2);
    night(720, 1); OFF_A; step(1,0,0); run(1, 600, 0, 4); run(1, 1, 0, 1);
    /* 집 전기가 모자라면 기다린다 */
    night(720, 2); in.home_limit_da = 400; in.home_load_da = 341; OFF_A; step(2,0,0); OUT(0,0,4);
    in.home_load_da = 100; run(2, 99, 0, 4); step(2,0,0); OUT(1,160,2);
    /* 기다리던 차가 아니면 시작하지 않는다 */
    night(720, 2); step(2,0,1); step(2,0,0); OUT(0,0,1); OFF_A; step(2,0,0); OUT(0,0,1); run(2, 100, 0, 1); /* 건너뛰기 */
    night(720, 2); OFF_A; step(2,0,1); OUT(0,0,1); run(2, 100, 0, 1);                 /* 정지 버튼과 함께 */
    night(720, 0); OFF_A; step(0,0,0); OUT(0,0,0); step(2,0,0); OUT(0,0,1);
    night(720, 0); OFF_A; step(2,0,0); OUT(0,0,1);                                    /* 끄는 주기에 꽂음 */
    night(720, 3); OFF_A; step(3,0,0); OUT(0,0,3); step(2,0,0); OUT(0,0,1);
    night(720, 2); in.sched_end_a_min = 1380; step(2,0,0); OUT(0,0,1); OFF_A; step(2,0,0); OUT(0,0,1); /* 올 예약이 없음 */
    /* 예약 시간 안에서 끄면 전처럼 끝낸다. 전기나 차를 기다리던 중이어도 같다 */
    night(60, 2); OFF_A; step(2,0,0); OUT(0,0,1); run(2, 100, 0, 1);
    night(60, 1); OUT(0,0,4); OFF_A; step(1,0,0); OUT(0,0,1); step(2,0,0); OUT(0,0,1);
    /* 두 대: 충전 중인 옆 차에 1초 뒤, 함께 끄면 A 다음 30초 뒤 */
    beside(100, 320, 320); NIGHT_B; in.clock_min = 720; go(); in.sched_on_b = 0; go(); TWO(1,150,2, 0,0,4);
    many(9); TWO(1,150,2, 0,0,4); go(); TWO(1,150,2, 1,150,2);
    reset(); in.home_limit_da = 400; in.home_load_da = 100; in.cable_a_da = 320; in.car_a = in.car_b = 2;
    NIGHT_A; NIGHT_B; in.clock_min = 720; go(); in.sched_on_a = in.sched_on_b = 0; go(); FIRST(1,300,2, 0,0,4);
    many(299); FIRST(1,150,2, 0,0,4); go(); TWO(1,150,2, 1,150,2);
}
static void test_sched_both(void)
{
    reset(); in.home_limit_da = 400; in.home_load_da = 100; in.cable_a_da = 320; in.car_a = in.car_b = 2;
    NIGHT_A; NIGHT_B; in.clock_min = 1379; go(); TWO(0,0,4, 0,0,4);
    in.clock_min = 1380; go(); FIRST(1,300,2, 0,0,4);
    N(289) { go(); FIRST(1,300,2, 0,0,4); } N(10) { go(); FIRST(1,150,2, 0,0,4); } go(); TWO(1,150,2, 1,150,2);
    in.sched_end_b_min = 120; in.clock_min = 120; go(); TWO(1,151,2, 0,0,4);
    /* 예약 없이 충전 중인 옆 차에 끼어든다 */
    beside(100, 320, 320); NIGHT_B; in.clock_min = 1379; go(); TWO(1,300,2, 0,0,4);
    in.clock_min = 1380; go(); TWO(1,150,2, 0,0,4); many(9); TWO(1,150,2, 0,0,4); go(); TWO(1,150,2, 1,150,2);
    /* 다 찼던 차는 예약이어도 10분 양보한다 */
    together(100, 320, 320); in.car_a = 3; NIGHT_A; in.clock_min = 1379; many(200); in.car_a = 2; go(); TWO(0,0,4, 1,300,2);
    in.clock_min = 1380; go(); TWO(0,0,4, 1,300,2); CHECK(C.yield_count == 5990);
    many(5989); TWO(0,0,4, 1,300,2); many(10); TWO(0,0,4, 1,150,2); go(); TWO(1,150,2, 1,150,2);
}

/* ---- 문서의 계약식을 그대로 옮긴 것. 구현의 결과를 매 주기 비교한다 ---- */
#define MIN(a,b) ((a) < (b) ? (a) : (b))
#define MAX(a,b) ((a) > (b) ? (a) : (b))
typedef struct { int car, st, sp, cable, meas, on, b, e; } ci_t;
typedef struct { int R, F, L; } co_t;
static bool m_wait(const conn_t *c) { return c->hold_count > 0 || (c->long_rest && c->rest_age1 < 3000); }
static bool m_ready(const conn_t *c, int car, bool sh) { return c->session && car == 2 && !sh && !m_wait(c); }
static long n_relay, n_trip, n_hometrip, n_both, n_low, n_joined, n_longs, n_beside, n_cancel, n_resume, n_expire, n_blind, n_join100, n_join300, n_yield, n_auto, n_skip, n_out, n_rel;

static int prev_lamp[2];       /* 직전 주기의 표시등 */
static void contracts(const state_t *p, const ctrl_in_t *x, const ctrl_out_t *y)
{
    const ci_t I[2] = {{x->car_a, x->start_btn_a, x->stop_btn_a, x->cable_a_da, x->meas_a_da,
                        x->sched_on_a, x->sched_start_a_min, x->sched_end_a_min},
                       {x->car_b, x->start_btn_b, x->stop_btn_b, x->cable_b_da, x->meas_b_da,
                        x->sched_on_b, x->sched_start_b_min, x->sched_end_b_min}};
    const co_t O[2] = {{y->relay_a, y->offer_a_da, y->lamp_a}, {y->relay_b, y->offer_b_da, y->lamp_b}};
    const int H = x->home_load_da, lim = x->home_limit_da < 100 ? 200 : x->home_limit_da;
    const bool hb = H < 0 || H > 1000;
    const int ll = hb ? p->last_load_da : H, bc = hb ? MIN(p->bad_count + 1, 601) : 0;
    const int room = lim - ll;
    const bool sh = bc > 600 || room < 60, ok = !hb && room >= 60;
    CHECK(s.last_load_da == ll && s.bad_count == bc);                                   /* 028 029 */
    /* 신고: 다 찼던 차의 새 시작은 양보하고, 같은 주기의 새 시작은 30초 간격이다 */
    bool fresh[2], can[2], rdy[2], win[2], aut[2], rel[2]; int yield[2];
    for (int i = 0; i < 2; i++) {
        const conn_t *q = &p->c[i];
        fresh[i] = I[i].st && !I[i].sp && (!q->start_held || q->stopped) && !q->session;
        const int t = x->clock_min;
        win[i] = I[i].on && (I[i].b <= I[i].e ? I[i].b <= t && t < I[i].e : t >= I[i].b || t < I[i].e);
        aut[i] = win[i] && !q->sched_seen && !q->sched_skip && !q->session && (I[i].car == 1 || I[i].car == 2) && !I[i].sp;
        /* 신고: 직전에 기다리는 중이던(신청 없이 표시등 4) 차의 예약을 끔 */
        rel[i] = q->sched_on && !I[i].on && prev_lamp[i] == 4 && !q->session && (I[i].car == 1 || I[i].car == 2) && !I[i].sp;
        fresh[i] = fresh[i] || aut[i] || rel[i]; n_auto += aut[i]; n_rel += rel[i];
        can[i] = m_ready(&s.c[i], I[i].car, sh);
        yield[i] = !s.c[i].session ? 0 : fresh[i] && q->was_full && p->c[1 - i].relay && I[1 - i].car == 2 ? 5990
                 : MAX(q->yield_count - 1, 0);
        n_yield += yield[i] == 5990;
    }
    for (int i = 0; i < 2; i++) {
        rdy[i] = can[i] && !(can[1 - i] && yield[i] > 0);
        CHECK(s.c[i].was_full == (I[i].car == 3 || (p->c[i].was_full && I[i].car != 0 && !s.c[i].relay)));
        CHECK(s.c[i].yield_count == (s.c[i].relay ? 0 : yield[i]));
    }
    const bool both = rdy[0] && rdy[1];
    CHECK(s.both == both);                                                              /* 038 039 */
    const conn_t *pa = &p->c[0], *pb = &p->c[1];
    const int jw = !both || (pa->relay && pb->relay) ? 0 : p->both ? MAX(p->join_wait - 1, 0)
                 : fresh[0] && fresh[1] ? 300
                 : (pa->paused || m_wait(pa)) && (pb->paused || m_wait(pb)) ? 100 : 10;
    CHECK(s.join_wait == jw);                                                           /* 041 */
    const bool split = both && jw <= 10;
    const int share = split ? MIN(room / 2, MIN(I[0].cable, I[1].cable)) : room;
    const bool may[2] = {!both || jw == 0 || pa->relay || !pb->relay, !both || jw == 0 || pb->relay};

    for (int i = 0; i < 2; i++) {
        const conn_t *c = &s.c[i], *q = &p->c[i], *r = &p->c[1 - i];
        const ci_t *n = &I[i];
        const int car = n->car, R = O[i].R, F = O[i].F;
        const bool plug = car == 1 || car == 2;
        const bool press = n->st && !n->sp && (!q->start_held || q->stopped);
        const bool ov = q->relay && n->meas > q->offer_da + 10;
        const int oc = ov ? MIN(q->over_count + 1, 51) : 0;
        const bool hov = ov && r->relay && q->drop_age >= 50 && ll + n->meas + I[1 - i].meas > lim;
        const bool trip = oc > 50 || hov;
        const bool areq = aut[i] || (q->auto_req && q->session);
        const bool sout = n->on && !win[i], swait = sout && n->b != n->e, soff = q->sched_on && !n->on && !press && !rel[i];
        const bool skp = swait && n->sp && !q->stop_held;
        const bool skip = car != 0 && (skp || (q->sched_skip && n->on && !(q->sched_seen && !win[i])));
        CHECK(c->auto_req == areq && c->stop_held == (n->sp != 0) && c->sched_on == (n->on != 0)); /* 051 053 */
        CHECK(c->sched_skip == skip && c->sched_seen == (win[i] && car != 0));          /* 052 046 */
        CHECK(!sout || (!R && !F && !c->session));                                      /* 044 P26 */
        CHECK(!(aut[i] || rel[i]) || c->session);                                                   /* 043 */
        CHECK(!(win[i] && car == 2 && ok && (c->session || (!q->session && !q->sched_seen && !q->sched_skip && !n->sp)))
              || R || c->hold_count > 0 || (c->long_rest && c->rest_age1 < 3000)
              || (O[1 - i].R && (jw > 0 || yield[i] > 0)));                             /* P27 */
        CHECK(!((q->sched_seen || q->sched_skip) && !q->session && !press) || !R);      /* P28 P29 */
        n_skip += skip && win[i]; n_out += sout && q->relay;
        const int wc = q->session && q->car == 1 && !q->paused && !press && !areq ? MIN(q->wait_count + 1, 601) : 0;
        const bool cancel = q->paused && press;
        const bool rs = q->relay && sh && car == 2 && !n->sp && !trip, lack = rs && bc <= 600;
        const bool beside_ = fresh[i] && plug && r->relay && I[1 - i].car == 2;
        const bool block = c->long_rest && c->rest_age1 < 3000;
        const bool off = n->sp || !plug || trip || (q->relay && car == 1 && !press) || wc > 600 || cancel || sout || soff;
        CHECK(c->start_held == (n->st != 0) && c->car == car);                          /* 001 */
        CHECK(!(press && plug && !trip && !cancel && !sout) || c->session);                      /* 002 */
        CHECK(!off || !c->session);                                                     /* 003-005 007 020 022 037 */
        CHECK(off || press || aut[i] || rel[i] || c->session == q->session);                                /* 언급이 없으면 유지 */
        CHECK(c->over_count == oc && c->wait_count == wc);                              /* 006 021 */
        CHECK(R == (rdy[i] && may[i]) && c->relay == R);                                /* 010 019 */
        const int want = MIN(share, MAX(split ? 0 : 60, MIN(q->relay ? q->room_da + 1 : share,
                                                            both && r->relay ? r->room_da + 1 : share)));
        CHECK(c->room_da == (R ? want : 0));                                            /* 035 036 */
        CHECK(F == (R ? MIN(n->cable, c->room_da) : 0) && c->offer_da == F);            /* 011 013 */
        CHECK(!(R && !split) || F >= 60);                                               /* 012 */
        CHECK(O[i].L == (car == 0 ? 0 : car == 3 ? 3 : R ? 2 : c->session || (swait && !skip) ? 4 : 1));    /* 014-018 */
        CHECK(c->stopped == (n->sp && plug && (q->stopped || (q->relay && !trip))));    /* 023 */
        CHECK(c->hold_count == (!c->session ? 0 : sh ? 100 : MAX(q->hold_count - 1, 0))); /* 026 027 */
        CHECK(c->rest_age1 == (car == 0 ? 36001 : lack ? 0 : MIN(q->rest_age1 + 1, 36001))); /* 030 */
        CHECK(c->rest_age2 == (car == 0 ? 36001 : MIN((lack ? q->rest_age1 : q->rest_age2) + 1, 36001))); /* 031 */
        CHECK(c->long_rest == (car != 0 && !beside_ && (lack ? q->rest_age2 < 36000 : q->long_rest))); /* 032 */
        CHECK(c->paused == (c->session && !R && (rs || q->paused)));                    /* 033 034 */
        CHECK(c->drop_age == (!R || !q->relay ? 51 : F < q->offer_da ? 0 : MIN(q->drop_age + 1, 51))); /* 042 */
        /* 성질 */
        CHECK(F <= n->cable && (F == 0 || F >= 60 || (split && F >= 30)));              /* P4 P6 */
        CHECK(!(press && !sout && car == 2 && ok && !both && !yield[i] && q->hold_count == 0 && !block && !q->paused && !trip) || R); /* P8 */
        CHECK(!(q->relay && car == 2 && ok && !n->sp && !trip && !sout && !soff) || R);                   /* P14 */
        CHECK(!(q->session && !q->relay && c->session && car == 2 && ok && !R) || c->hold_count < q->hold_count
              || block || yield[i] > 0 || (both && !p->both) || jw < p->join_wait);                     /* P16 */
        CHECK(!(R && !q->relay && r->relay && O[1 - i].R) || (p->both && p->join_wait == 1)); /* P22 */
        n_relay += R; n_trip += oc > 50; n_hometrip += hov && oc <= 50; n_low += R && F < 60;
        n_joined += R && !q->relay && r->relay && O[1 - i].R; n_longs += lack && c->long_rest;
        n_beside += beside_ && q->long_rest; n_cancel += cancel; n_resume += q->paused && R;
        n_expire += wc > 600; n_blind += rs && !lack;
    }
    CHECK(!(O[0].F || O[1].F) || (bc <= 600 && ll + O[0].F + O[1].F <= lim));           /* P11 P17 */
    CHECK(!(O[0].R && O[1].R) || (O[0].F == O[1].F && both && jw == 0));                /* P19 P23 */
    CHECK(!both || ((O[0].R || O[1].R) && (jw > 0 || (O[0].R && O[1].R))));             /* P24 */
    prev_lamp[0] = O[0].L; prev_lamp[1] = O[1].L;
    n_both += O[0].R && O[1].R; n_join100 += jw == 100; n_join300 += jw == 300;
}
static void test_random(void)
{
    srand(1);
    for (int run = 0; run < 400; run++) {
        reset(); prev_lamp[0] = prev_lamp[1] = 0;
        const int rate = run % 3 == 0 ? 3 : run % 3 == 1 ? 40 : 700;
        const int slow = run % 2 ? 3000 : rate;      /* 홀수 번째는 차와 버튼이 드물게 바뀐다 */
        const int obey = run % 4 != 0;               /* 대개 차는 내준 전류를 대체로 지킨다 */
        for (int i = 0; i < 10000; i++) {
#define SOME(n) (rand() % (n) == 0)
            if (SOME(slow)) in.car_a = SOME(3) ? rand() % 4 : 2;
            if (SOME(slow)) in.car_b = SOME(3) ? rand() % 4 : 2;
            in.start_btn_a = SOME(slow) ? !in.start_btn_a : in.start_btn_a;
            in.start_btn_b = SOME(slow) ? !in.start_btn_b : in.start_btn_b;
            if (SOME(slow)) in.stop_btn_a = SOME(4);
            if (SOME(slow)) in.stop_btn_b = SOME(4);
            if (SOME(rate * 5)) in.cable_a_da = 60 + rand() % 261;
            if (SOME(rate * 5)) in.cable_b_da = 60 + rand() % 261;
            if (obey) {
                in.meas_a_da = MIN(400, s.c[0].offer_da + (SOME(300) ? 11 + rand() % 20 : rand() % 11));
                in.meas_b_da = MIN(400, s.c[1].offer_da + (SOME(300) ? 11 + rand() % 20 : rand() % 11));
            } else {
                if (SOME(rate)) in.meas_a_da = rand() % 401;
                if (SOME(rate)) in.meas_b_da = rand() % 401;
            }
            if (SOME(rate * 10)) in.home_limit_da = rand() % 4 ? 400 : rand() % 1001;
            if (SOME(rate * 4)) in.home_load_da = SOME(8) ? (SOME(2) ? -1 - rand() % 9 : 1001 + rand() % 9)
                                                : rand() % 3 ? rand() % 401 : 335 + rand() % 10;
            if (run % 5 > 1) {                           /* 다섯 중 셋은 예약을 쓴다. 시계는 빠르게 간다 */
                if (SOME(run % 5 == 2 ? 3 : 20)) in.clock_min = (in.clock_min + 1) % 1440;
                if (SOME(slow * 5)) in.sched_on_a = !SOME(3);
                if (SOME(slow * 5)) in.sched_on_b = !SOME(3);
                if (SOME(2000)) { in.sched_start_a_min = rand() % 1440; in.sched_end_a_min = rand() % 1440; }
                if (SOME(2000)) { in.sched_start_b_min = SOME(2) ? in.sched_start_a_min : rand() % 1440;
                                  in.sched_end_b_min = SOME(8) ? in.sched_start_b_min : rand() % 1440; }
            }
            const state_t p = s;
            ctrl_step(&in, &o);
            contracts(&p, &in, &o);
        }
    }
    printf("random: relay %ld both %ld low %ld joined %ld join10s %ld join30s %ld yield %ld trip %ld hometrip %ld\n",
           n_relay, n_both, n_low, n_joined, n_join100, n_join300, n_yield, n_trip, n_hometrip);
    printf("random: long %ld beside %ld cancel %ld resume %ld expire %ld sensor %ld\n",
           n_longs, n_beside, n_cancel, n_resume, n_expire, n_blind);
    printf("random: auto %ld skip %ld out %ld release %ld\n", n_auto, n_skip, n_out, n_rel);
    CHECK(n_auto && n_rel && n_skip && n_out && n_relay && n_both && n_low && n_joined && n_join100 && n_join300 && n_yield && n_trip && n_hometrip
          && n_longs && n_beside && n_cancel && n_resume && n_expire && n_blind);
}

int main(void)
{
    for (W = 0; W < 2; W++) {
        test_basic(); test_power_on_held(); test_stop(); test_wait(); test_pause(); test_over();
        test_home_offer(); test_home_rest(); test_low_limit(); test_rest_cancel(); test_sensor(); test_long_rest(); test_home_over();
        test_join(); test_share_low(); test_rest_both(); test_long_beside(); test_over_both(); test_stop_both(); test_refill();
        test_sched_basic(); test_sched_once(); test_sched_skip(); test_sched_release(); test_sched_both();
    }
    W = 0;
    test_random();
    printf("%d checks, %d failures\n", checks, fails);
    return fails != 0;
}

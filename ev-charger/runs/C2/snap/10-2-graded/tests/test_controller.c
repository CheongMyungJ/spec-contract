/* 실행 (ctrl 폴더에서):
 *   cc -std=c99 -Wall -Wextra -I. tests/test_controller.c -o /tmp/t && /tmp/t
 * 내부 기억값도 확인하려고 controller.c를 직접 포함한다. 문서의 계약식 전부는 tests/check_contracts.py가 확인한다.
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
/* 리셋 버튼은 정비 열쇠를 돌린 동안에만 듣는다 */
#define RESET(v) (in.reset_btn = in.service_key = (v))
static ctrl_in_t swap_in(ctrl_in_t x)
{
    ctrl_in_t y = x;
    y.car_a = x.car_b; y.start_btn_a = x.start_btn_b; y.stop_btn_a = x.stop_btn_b; y.cable_a_da = x.cable_b_da; y.meas_a_da = x.meas_b_da;
    y.car_b = x.car_a; y.start_btn_b = x.start_btn_a; y.stop_btn_b = x.stop_btn_a; y.cable_b_da = x.cable_a_da; y.meas_b_da = x.meas_a_da;
    y.sched_on_a = x.sched_on_b; y.sched_start_a_min = x.sched_start_b_min; y.sched_end_a_min = x.sched_end_b_min;
    y.sched_on_b = x.sched_on_a; y.sched_start_b_min = x.sched_start_a_min; y.sched_end_b_min = x.sched_end_a_min;
    y.leak_a = x.leak_b; y.temp_a_dc = x.temp_b_dc; y.leak_b = x.leak_a; y.temp_b_dc = x.temp_a_dc;
    y.solar_on_a = x.solar_on_b; y.solar_on_b = x.solar_on_a; y.prio_btn_a = x.prio_btn_b; y.prio_btn_b = x.prio_btn_a;
    y.saved_lamp_a = x.saved_lamp_b; y.saved_lamp_b = x.saved_lamp_a;
    y.saved_user_a = x.saved_user_b; y.saved_user_b = x.saved_user_a;
    y.saved_prio_a = x.saved_prio_b; y.saved_prio_b = x.saved_prio_a;
    y.saved_fault_a = x.saved_fault_b; y.saved_fault_b = x.saved_fault_a;
    y.saved_need_reset_a = x.saved_need_reset_b; y.saved_need_reset_b = x.saved_need_reset_a;
    y.test_btn_a = x.test_btn_b; y.test_btn_b = x.test_btn_a;
    return y;
}
static ctrl_out_t swap_out(ctrl_out_t x)
{
    ctrl_out_t y = { x.relay_b, x.offer_b_da, x.lamp_b, x.relay_a, x.offer_a_da, x.lamp_a,
                     x.card_msg, x.lock_b, x.user_b, x.lock_a, x.user_a,
                     x.fault_b, x.need_reset_b, x.fault_a, x.need_reset_a, x.prio_b, x.prio_a,
                     x.service_on, x.test_on_b, x.test_on_a };
    return y;
}
/* 카드가 주제가 아닌 시험을 짧게 적기 위한 것. auto_card가 1이면 사람이 필요한 카드를 함께 댄다.
 * 시작 버튼을 새로 누르는 주기에는 시작할 카드를, 잠긴 커넥터의 "정지"에는 버튼과 함께 시작한 카드를 대고 다음 주기에 뗀다. */
static int auto_card;
static void help(ctrl_in_t *x)
{
    const int st[2] = {x->start_btn_a, x->start_btn_b}, sp[2] = {x->stop_btn_a, x->stop_btn_b};
    x->card_id = 0;
    for (int i = 1; i >= 0; i--) {
        const conn_t *c = &s.c[i];
        const bool begin = st[i] && !c->start_held && !c->session && !c->lock;
        if (begin || (sp[i] && !c->stop_held && c->lock)) { x->card_id = c->owner ? c->owner : 7 + i; s.card_held = 0; }
    }
}
static void go(void)
{
    ctrl_in_t x = W ? swap_in(in) : in;
    if (auto_card) help(&x);
    ctrl_out_t y;
    ctrl_step(&x, &y);
    o = W ? swap_out(y) : y;
}
static void step(int car, int start, int stop)
{
    in.car_a = car; in.start_btn_a = start; in.stop_btn_a = stop;
    go();
}
static void reset(void) { ctrl_init(); auto_card = 1; in = (ctrl_in_t){0}; in.cable_b_da = 320; in.cable_a_da = 160; in.meas_a_da = 0;
    in.home_limit_da = 1000; in.home_load_da = 400; in.temp_a_dc = in.temp_b_dc = 250; }
#define OUT(r, of, l) CHECK(o.relay_a == (r) && o.offer_a_da == (of) && o.lamp_a == (l))
static void charging(void) { reset(); step(2,0,0); OUT(0,0,1); step(2,1,0); OUT(1,160,2); }

static void test_basic(void)
{
    static const int cables[] = {60, 160, 320};
    charging(); step(2,0,0); OUT(1,160,2);
    for (int i = 0; i < 3; i++) { in.cable_a_da = cables[i]; step(2,0,0); OUT(1,cables[i],2); }
    step(3,0,0); OUT(0,0,3); step(2,0,0); OUT(0,0,4); step(2,1,0); CHECK(o.relay_a);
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
    charging(); step(2,1,1); OUT(0,0,1); step(2,1,1); OUT(0,0,1); step(2,1,0); OUT(0,0,1); /* 누른 채로는 다시 시작하지 않는다 */
    charging(); step(2,1,1); step(1,1,0); OUT(0,0,1);           /* 떼는 때 준비 안 됨 */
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
    charging(); step(1,0,0); OUT(0,0,4); step(2,0,0); OUT(0,0,4);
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
    step(2,0,0); OUT(0,0,4);
    step(2,1,0); OUT(1,160,2);
    for (int i = 0; i < 50; i++) step(2,0,0);
    step(2,1,0); OUT(0,0,4);              /* 끊기는 주기의 시작은 버린다 */
    step(2,1,0); OUT(0,0,4);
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
    home(320, 400, 100); in.home_load_da = 341; step(1,0,0); OUT(0,0,4);
    /* 정지하고 새로 시작하면 남은 10초는 없다.  */
    home(320, 400, 100); load(341); in.home_load_da = 100; run(2, 30, 0, 4);
    step(2,0,1); OUT(0,0,1); step(2,0,0); step(2,1,0); OUT(1,300,2);
    /* 쉬는 중에 시작을 누른 채 정지했다 떼면 시작하지 않는다 */
    home(320, 400, 100); load(341); in.home_load_da = 100; step(2,1,1); step(2,1,0); OUT(0,0,1);
    /* 쉬는 중에 다 차거나 뽑음 */
    home(320, 400, 100); load(341); step(3,0,0); OUT(0,0,3); load(100); OUT(0,0,4);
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
        step(car,1,0); OUT(0,0,4); in.home_load_da = 100;
        for (int k = 0; k < 300; k++) { step(2,1,0); OUT(0,0,4); }  /* 계속 누르고 있어도 */
        run(2, 4000, 0, 4);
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
    step(2,0,0); OUT(0,0,4); in.meas_a_da = 0; run(2, 200, 0, 4); step(2,1,0); OUT(1,200,2);
    home(320, 400, 80); load(200); in.meas_a_da = 210; run(2, 200, 1, 2);
    /* 줄이는 중에 또 줄어도 이어서 센다 */
    home(320, 400, 80); in.meas_a_da = 320; load(200); run(2, 25, 1, 2); in.home_load_da = 250;
    run(2, 25, 1, 2); run(2, 1, 0, 4);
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
    together(300, 320, 320); in.car_b = 1; go(); TWO(1,60,2, 0,0,4); in.car_b = 2; go(); TWO(1,61,2, 0,0,4);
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
    together(100, 320, 320); many(60); in.meas_a_da = in.meas_b_da = 400; go(); TWO(0,0,4, 0,0,4); in.meas_a_da = in.meas_b_da = 0; go(); in.start_btn_a = in.start_btn_b = 1; go(); in.start_btn_a = in.start_btn_b = 0; FIRST(1,300,2, 0,0,4);
    N(289) { go(); FIRST(1,300,2, 0,0,4); }
    N(10) { go(); FIRST(1,150,2, 0,0,4); }
    go(); FIRST(1,150,2, 1,150,2);
    /* 버그 신고 3: 함께 쉬는 중의 취소는 누른 쪽만 */
    together(100, 320, 320); in.home_load_da = 341; go(); start_b(); TWO(0,0,4, 0,0,4);
    in.home_load_da = 100; many(99); TWO(0,0,4, 0,0,4); go(); TWO(1,300,2, 0,0,4); many(700); TWO(1,300,2, 0,0,4);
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
    in.meas_a_da = 60; go(); TWO(0,0,4, 1,60,2); in.meas_a_da = 0; many(100); TWO(0,0,4, 1,80,2);
    /* 집 한도와 정확히 같으면 5초를 센다 */
    together(320, 320, 320); in.meas_b_da = 20; many(60); in.meas_a_da = 60;
    N(50) { go(); TWO(1,40,2, 1,40,2); } go(); TWO(0,0,4, 1,60,2);
    /* 1.0A까지는 둘 다 넘어도 그대로 */
    together(0, 320, 320); in.meas_a_da = in.meas_b_da = 210; N(300) { go(); TWO(1,200,2, 1,200,2); }
    /* 낮춘 주기에서 50주기 뒤까지 봐주고, 막 붙은 차는 봐주지 않는다 */
    together(200, 320, 320); many(60); TWO(1,100,2, 1,100,2);
    in.home_load_da = 320; go(); TWO(1,40,2, 1,40,2);
    in.meas_a_da = 50; in.meas_b_da = 40; many(49); in.meas_a_da = 60; go(); TWO(1,40,2, 1,40,2); go(); TWO(0,0,4, 1,60,2);
    together(320, 320, 320); in.meas_b_da = 60; in.meas_a_da = 40; go(); TWO(1,60,2, 0,0,4);
    /* 둘 다 넘기면 둘 다 끊는다 */
    together(200, 320, 320); many(60); in.meas_a_da = in.meas_b_da = 111; go(); TWO(0,0,4, 0,0,4);
}
/* 신고: 다 찬 _a의 차가 다시 요구해 시작하면 충전 중인 _b에 10분 양보한다 */
static void refill(void)
{
    together(100, 320, 320); in.car_a = 3; many(200); TWO(0,0,3, 1,300,2);
    in.car_a = 2; go(); TWO(0,0,4, 1,300,2); start_a(); TWO(0,0,4, 1,300,2);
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
    in.stop_btn_b = 0; go(); TWO(1,152,2, 0,0,1); in.start_btn_b = 0; go(); start_b(); TWO(1,150,2, 0,0,4); many(10); TWO(1,150,2, 1,150,2);
    in.stop_btn_a = 1; go(); TWO(0,0,1, 1,151,2); in.stop_btn_b = 1; go(); TWO(0,0,1, 0,0,1);
}

/* ---- 예약 ---- */
#define NIGHT_A (in.sched_on_a = 1, in.sched_start_a_min = 1380, in.sched_end_a_min = 360)
#define NIGHT_B (in.sched_on_b = 1, in.sched_start_b_min = 1380, in.sched_end_b_min = 360)
static void at(int clock) { in.clock_min = clock; step(in.car_a, 0, 0); }
/* 낮 12시에 카드를 등록해 두고 clock이 된 때 */
static void night(int clock, int car) { reset(); NIGHT_A; in.car_a = car; at(720); if (car) step(car,1,0); at(clock); }

static void test_sched_basic(void)
{
    /* 하루를 두 번 돌려 모든 분을 본다 */
    static const int w[][2] = {{1380,360},{540,1020},{0,1439},{1439,0},{1,0},{1380,1380},{0,0}};
    for (int i = 0; i < 7; i++) {
        reset(); in.sched_on_a = 1; in.sched_start_a_min = w[i][0]; in.sched_end_a_min = w[i][1]; in.car_a = 2;
        at(w[i][1]); step(2,1,0); CHECK(!o.relay_a && o.user_a == 7 + W);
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
    night(60, 2); OUT(1,160,2); step(0,0,0); OUT(0,0,0); step(2,0,0); OUT(0,0,1);
    reset(); in.clock_min = 60; step(2,0,0); OUT(0,0,1); NIGHT_A; step(2,0,0); OUT(0,0,1);
    charging(); step(2,0,1); in.clock_min = 60; NIGHT_A; step(2,0,0); OUT(1,160,2); ctrl_init(); step(2,0,0); OUT(0,0,1);
    /* 충전 중에 켜면 밖에서는 끊고 안에서는 이어 간다 */
    charging(); in.clock_min = 720; NIGHT_A; step(2,0,0); OUT(0,0,4);
    charging(); in.clock_min = 60; NIGHT_A; step(2,0,0); OUT(1,160,2); at(360); OUT(0,0,4);
    /* 끄면 끊고, 그 뒤 시작하면 시간과 관계없다. 끄는 주기의 새 시작은 이어 간다 */
    night(60, 2); in.sched_on_a = 0; step(2,0,0); OUT(0,0,4); step(2,0,0); step(2,1,0); OUT(1,160,2); at(360); OUT(1,160,2);
    night(60, 2); in.sched_on_a = 0; step(2,1,0); OUT(1,160,2);
    /* 표시등 */
    night(1200, 0); OUT(0,0,0); night(1200, 1); OUT(0,0,4); night(1200, 3); OUT(0,0,3);
}
static void test_sched_once(void)
{
#define NEXT_NIGHT at(360); OUT(0,0,4); at(1380); OUT(1,160,2)
    night(1380, 2); step(2,0,1); OUT(0,0,1); run(2, 100, 0, 1); at(359); OUT(0,0,1); NEXT_NIGHT;
    night(1380, 2); step(2,0,1); step(2,0,0); step(2,1,0); OUT(1,160,2);
    night(1380, 2); step(1,0,0); OUT(0,0,4); run(2, 100, 0, 4); NEXT_NIGHT;
    night(1380, 2); step(3,0,0); OUT(0,0,3); run(2, 100, 0, 4); NEXT_NIGHT;
    night(1380, 3); OUT(0,0,3); run(2, 100, 0, 1); NEXT_NIGHT;
    night(1380, 2); in.meas_a_da = 171; run(2, 50, 1, 2); run(2, 1, 0, 4); in.meas_a_da = 0; run(2, 100, 0, 4); NEXT_NIGHT;
    /* 시작 시각에 새로 누른 정지 버튼 */
    night(1379, 2); in.clock_min = 1380; step(2,0,1); OUT(0,0,1); run(2, 100, 0, 1); NEXT_NIGHT;
    /* 차를 기다리는 기한이 없다. 버튼으로 새로 시작하면 60초이다 */
    night(1380, 1); run(1, 9000, 0, 4); step(2,0,0); OUT(1,160,2);
    night(1380, 1); step(1,0,1); OUT(0,0,1); step(1,0,0); step(1,1,0); OUT(0,0,4); run(1, 600, 0, 4); run(1, 1, 0, 1);
    /* 집 전기가 모자라면 기다린다 */
    night(1379, 2); in.home_limit_da = 400; in.home_load_da = 341; at(1380); OUT(0,0,4); run(2, 7000, 0, 4);
    in.home_load_da = 100; run(2, 99, 0, 4); step(2,0,0); OUT(1,160,2);
    /* 쉬는 중의 시작 버튼은 취소, 끝 시각이면 쉬던 신청도 끝난다 */
    in.home_load_da = 341; step(2,0,0); OUT(0,0,4); step(2,1,0); OUT(0,0,4); in.home_load_da = 100; run(2, 200, 0, 4);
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
    night(1320, 2); step(2,0,1); step(0,0,0); OUT(0,0,0); step(2,0,0); OUT(0,0,1); at(1380); OUT(0,0,1);
    /* 차가 없을 때나 카드가 등록되지 않았을 때 누른 정지는 건너뛰기가 아니다 */
    night(1320, 0); step(0,0,1); step(2,0,1); OUT(0,0,1); step(2,0,0); step(2,0,1); step(2,0,0); step(2,1,0); OUT(0,0,4); at(1380); OUT(1,160,2);
    /* 05:59부터 누른 정지는 건너뛰기가 아니고 06:00에 새로 누르면 건너뛰기이다 */
    night(359, 2); step(2,0,1); in.clock_min = 360; step(2,0,1); OUT(0,0,4); in.clock_min = 361; step(2,0,1); at(1380); OUT(1,160,2);
    at(360); step(2,0,1); OUT(0,0,4); step(2,0,0); step(2,0,1); OUT(0,0,1); at(1380); OUT(0,0,1); NEXT_NIGHT;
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
    night(60, 2); OFF_A; step(2,0,0); OUT(0,0,4); run(2, 100, 0, 4);
    night(60, 1); OUT(0,0,4); OFF_A; step(1,0,0); OUT(0,0,1); step(2,0,0); OUT(0,0,1);
    /* 두 대: 충전 중인 옆 차에 1초 뒤, 함께 끄면 A 다음 30초 뒤 */
    beside(100, 320, 320); NIGHT_B; in.clock_min = 720; go(); start_b(); go(); in.sched_on_b = 0; go(); TWO(1,150,2, 0,0,4);
    many(9); TWO(1,150,2, 0,0,4); go(); TWO(1,150,2, 1,150,2);
    reset(); in.home_limit_da = 400; in.home_load_da = 100; in.cable_a_da = 320; in.car_a = in.car_b = 2;
    NIGHT_A; NIGHT_B; in.clock_min = 720; go(); start_a(); start_b(); go(); in.sched_on_a = in.sched_on_b = 0; go(); FIRST(1,300,2, 0,0,4);
    many(299); FIRST(1,150,2, 0,0,4); go(); TWO(1,150,2, 1,150,2);
}
static void test_sched_both(void)
{
    reset(); in.home_limit_da = 400; in.home_load_da = 100; in.cable_a_da = 320; in.car_a = in.car_b = 2;
    NIGHT_A; NIGHT_B; in.clock_min = 1379; go(); start_a(); start_b(); go(); TWO(0,0,4, 0,0,4);
    in.clock_min = 1380; go(); FIRST(1,300,2, 0,0,4);
    N(289) { go(); FIRST(1,300,2, 0,0,4); } N(10) { go(); FIRST(1,150,2, 0,0,4); } go(); TWO(1,150,2, 1,150,2);
    in.sched_end_b_min = 120; in.clock_min = 120; go(); TWO(1,151,2, 0,0,4);
    /* 예약 없이 충전 중인 옆 차에 끼어든다 */
    beside(100, 320, 320); NIGHT_B; in.clock_min = 1379; go(); start_b(); go(); TWO(1,300,2, 0,0,4);
    in.clock_min = 1380; go(); TWO(1,150,2, 0,0,4); many(9); TWO(1,150,2, 0,0,4); go(); TWO(1,150,2, 1,150,2);
    /* 다 찼던 차는 예약이어도 10분 양보한다 */
    together(100, 320, 320); in.car_a = 3; NIGHT_A; in.clock_min = 1379; many(200); in.car_a = 2; go(); TWO(0,0,4, 1,300,2);
    in.clock_min = 1380; go(); TWO(0,0,4, 1,300,2); CHECK(C.yield_count == 5990);
    many(5989); TWO(0,0,4, 1,300,2); many(10); TWO(0,0,4, 1,150,2); go(); TWO(1,150,2, 1,150,2);
}

/* ---- 카드와 잠금. 카드를 그때그때 직접 댄다 ---- */
#define LOCKED(l, u) CHECK(o.lock_a == (l) && o.user_a == (u))
static void card(int id, int start, int stop) { in.card_id = id; step(in.car_a, start, stop); }
static void fresh(int car) { reset(); auto_card = 0; in.car_a = car; card(0,0,0); }
static void owned(void) { fresh(2); card(7,0,0); card(0,0,0); card(0,1,0); OUT(1,160,2); LOCKED(1,7); card(0,0,0); }

static void test_card_start(void)
{
    fresh(2); card(0,1,0); OUT(0,0,1); LOCKED(0,0);                              /* 카드 없음 */
    fresh(2); card(99,0,0); CHECK(o.card_msg == 2); card(99,1,0); OUT(0,0,1); LOCKED(0,0);
    fresh(2); card(51,0,0); CHECK(o.card_msg == 2); card(50,0,0); CHECK(o.card_msg == 1); card(1,0,0); CHECK(o.card_msg == 1);
    card(0,0,0); CHECK(o.card_msg == 0); card(0,1,0); OUT(1,160,2); LOCKED(1,1);
    fresh(2); card(7,0,0); LOCKED(0,0); card(99,0,0); card(0,1,0); LOCKED(1,7);    /* 99는 앞 카드를 지우지 않는다 */
    fresh(2); card(7,0,0); card(8,0,0); card(0,1,0); LOCKED(1,8);
    fresh(2); card(0,1,0); card(7,1,0); OUT(0,0,1); card(0,0,0); card(0,1,0); LOCKED(1,7); /* 버튼 다음 카드 */
    /* 10분 */
    for (int n = 6000; n <= 6001; n++) for (int hold = 0; hold <= 1; hold++) {
        fresh(2); card(7,0,0); for (int i = 1; i < n; i++) card(hold ? 7 : 0,0,0);
        card(0,1,0); if (n == 6000) LOCKED(1,7); else { OUT(0,0,1); LOCKED(0,0); }
    }
    fresh(2); card(7,0,0); N(5000) card(0,0,0); card(7,0,0); N(5999) card(0,0,0); card(0,1,0); LOCKED(1,7);
    /* 60초가 지나 취소되면 카드를 다시 대야 하고, 다른 카드로는 안 된다 */
    fresh(1); card(7,1,0); OUT(0,0,4); LOCKED(0,7); N(601) card(0,0,0); OUT(0,0,1); LOCKED(0,7);
    in.car_a = 2; card(0,1,0); OUT(0,0,1); card(8,0,0); card(0,1,0); OUT(0,0,1); LOCKED(0,7); card(7,0,0); card(0,1,0); OUT(1,160,2);
    /* 기다리는 신청은 누구나 취소할 수 있고 등록도 지워진다 */
    fresh(1); card(7,1,0); card(0,0,1); OUT(0,0,1); LOCKED(0,0); in.car_a = 2; card(0,0,0); card(0,1,0); OUT(0,0,1);
    /* 전원이 들어올 때 대고 있던 카드는 그때 댄 것이다 */
    reset(); auto_card = 0; in.car_a = 2; card(7,0,0); card(0,1,0); LOCKED(1,7); ctrl_init(); card(0,0,0); OUT(0,0,1); LOCKED(0,0);
}
static void test_card_lock(void)
{
    owned(); card(0,0,1); OUT(1,160,2); LOCKED(1,7); card(0,1,1); OUT(1,160,2); card(8,0,0); OUT(1,160,2); card(99,0,1); OUT(1,160,2);
    card(0,0,0); card(7,0,0); OUT(0,0,1); LOCKED(0,7); card(0,1,0); OUT(0,0,1);     /* 푼 카드로는 시작하지 못한다 */
    card(7,0,0); card(0,1,0); OUT(1,160,2); LOCKED(1,7);
    fresh(2); card(7,1,0); OUT(1,160,2); N(100) card(7,0,0); OUT(1,160,2); card(0,0,0); card(7,0,0); OUT(0,0,1); /* 계속 대고 있기 */
    owned(); card(7,1,0); OUT(0,0,1); LOCKED(0,7);                                  /* 푸는 주기의 시작 버튼 */
    /* 다 차면 완료로 표시하되 잠겨 있다 */
    owned(); in.car_a = 3; card(0,0,0); OUT(0,0,3); LOCKED(1,7); in.car_a = 2; card(0,0,1); OUT(0,0,4); LOCKED(1,7);
    card(7,0,0); OUT(0,0,1); LOCKED(0,7);
    owned(); in.car_a = 0; card(0,0,0); OUT(0,0,0); LOCKED(0,0); in.car_a = 2; card(0,1,0); OUT(0,0,1);
    /* 끊겨 잠긴 채이면 카드 없이 시작 버튼만으로, 정지 버튼과 함께라도 다시 시작한다 */
    owned(); in.car_a = 1; card(0,0,0); OUT(0,0,4); LOCKED(1,7); in.car_a = 2; card(0,0,0); OUT(0,0,4); card(0,1,1); OUT(1,160,2);
    /* 쉬는 동안 정지 버튼은 듣지 않고 주인의 카드로 끝낸다 */
    owned(); in.home_limit_da = 400; in.home_load_da = 341; card(0,0,1); OUT(0,0,4); LOCKED(1,7); CHECK(C.paused);
    in.home_load_da = 100; N(99) card(0,0,1); OUT(0,0,4); card(0,0,1); OUT(1,160,2);
    in.home_load_da = 341; card(0,0,0); card(7,0,0); OUT(0,0,1); LOCKED(0,7);
    /* 한 번도 통하지 않았으면 잠기지 않고, 카드를 다시 대도 취소가 아니다 */
    fresh(2); in.home_limit_da = 400; in.home_load_da = 341; card(7,1,0); OUT(0,0,4); LOCKED(0,7); card(0,0,0); card(7,0,0); OUT(0,0,4);
    /* 그렇게 대 둔 카드도, 충전이 시작된 뒤 같은 카드로 풀면 함께 없어진다 */
    in.home_load_da = 100; N(100) card(0,0,0); OUT(1,160,2); LOCKED(1,7); card(7,0,0); OUT(0,0,1); card(0,0,0); card(0,1,0); OUT(0,0,1);
}
static void test_card_two(void)
{
    /* 카드 한 번에 시작 한 번. 0.1초라도 어긋나면 나중 것은 시작하지 않는다 */
    fresh(2); in.car_b = 2; card(7,0,0); card(0,1,0); LOCKED(1,7); in.start_btn_b = 1; card(0,0,0); CHECK(!o.relay_b && !o.user_b && o.lamp_b == 1);
    fresh(2); in.car_b = 2; in.cable_b_da = 160; card(7,0,0); in.start_btn_b = 1; card(0,1,0);
    /* 신고 2: 함께 누르면 둘 다 그 카드로 시작한다. 커넥터 A가 바로, B는 30초 뒤이다 */
    CHECK(o.user_a == 7 && o.user_b == 7); FIRST(1,160,2, 0,0,4); in.start_btn_b = 0;
    N(299) { card(0,0,0); FIRST(1,160,2, 0,0,4); } card(0,0,0); TWO(1,160,2, 1,160,2);
    in.start_btn_b = 1; card(7,0,0); TWO(0,0,1, 0,0,1); in.start_btn_b = 0; card(0,0,0); in.start_btn_b = 1; card(0,1,0); TWO(0,0,1, 0,0,1);
    /* A를 충전 중인 카드를 B에 쓰려고 대면 A가 멈춘다 */
    owned(); in.car_b = 2; card(7,0,0); OUT(0,0,1); in.start_btn_b = 1; card(0,0,0); CHECK(!o.relay_b && !o.user_b);
    /* A를 예약에 등록한 카드로 B도 시작하면 한 번에 둘 다 멈춘다 */
    fresh(2); in.car_b = 2; NIGHT_A; in.clock_min = 720; card(7,0,0); card(0,1,0); OUT(0,0,4); LOCKED(0,7);
    card(7,0,0); in.start_btn_b = 1; card(0,0,0); CHECK(o.relay_b && o.user_b == 7); in.clock_min = 1380; N(11) card(0,0,0);
    CHECK(o.relay_a && o.relay_b); card(7,0,0); TWO(0,0,1, 0,0,1); CHECK(!o.lock_a && !o.lock_b);
}
/* 신고 1, 3: 버튼 없이 카드만 대 둔 예약 */
static void test_card_claim(void)
{
    /* 22:55에 대고 23:00에 시작. 옆 차(예약 없음)는 시작하지 않는다. 10분이 지난 카드는 쓰지 못한다 */
    for (int n = 3000; n <= 6001; n += n == 3000 ? 3000 : 1) {
        fresh(2); in.car_b = 2; NIGHT_A; in.clock_min = 1375; card(4,0,0); N(n - 1) card(0,0,0); TWO(0,0,1, 0,0,1); LOCKED(0,0);
        in.clock_min = 1380; card(0,0,0);
        if (n <= 6000) { TWO(1,160,2, 0,0,1); LOCKED(1,4); CHECK(s.pend_card == 0); } else { TWO(0,0,1, 0,0,1); LOCKED(0,0); }
    }
    card(99,0,0); OUT(0,0,1);
    /* 주인의 카드로 멈추면 그 밤에는 다시 시작하지 않는다 */
    fresh(2); NIGHT_A; in.clock_min = 1379; card(4,0,0); in.clock_min = 1380; card(4,0,0); OUT(1,160,2); card(0,0,0);
    card(4,0,0); OUT(0,0,1); card(0,0,0); card(4,0,0); N(50) card(0,0,0); OUT(0,0,1); LOCKED(0,4);
    /* 예약 시간 안에 새로 꽂은 차. 카드는 꽂기 전이나 준비되기 전에 댄다. 준비가 60초보다 늦어도 된다 */
    for (int before = 0; before <= 1; before++) {
        fresh(0); NIGHT_A; in.clock_min = 1410; card(before ? 7 : 0,0,0); card(0,0,0);
        in.car_a = 1; card(0,0,0); OUT(0,0, before ? 4 : 1); if (!before) card(7,0,0);
        N(1000) { card(0,0,0); }
        in.car_a = 2; card(0,0,0); OUT(1,160,2); LOCKED(1,7); in.clock_min = 360; card(0,0,0); CHECK(!o.relay_a);
    }
    fresh(0); NIGHT_A; in.clock_min = 1410; card(7,0,0); in.car_a = 2; card(0,0,0); OUT(1,160,2); LOCKED(1,7);
    /* 카드가 없으면 시작하지 않는다. 준비된 채 꽂혀 있던 차는 옆에 카드 없는 차가 없으면 카드만 대도 시작한다 */
    fresh(0); NIGHT_A; in.clock_min = 1410; in.car_a = 1; card(0,0,0); in.car_a = 2; N(20) card(0,0,0); OUT(0,0,1);
    card(7,0,0); OUT(1,160,2); LOCKED(1,7);
    fresh(2); in.car_b = 2; NIGHT_A; in.clock_min = 1410; card(0,0,0); card(7,0,0); N(20) card(0,0,0); OUT(0,0,1); card(0,1,0); OUT(1,160,2);
    fresh(2); in.car_b = 2; in.start_btn_b = 1; card(8,0,0); in.start_btn_b = 0; NIGHT_A; in.clock_min = 1410; card(0,0,0);
    card(7,0,0); LOCKED(0,7); CHECK(o.user_b == 8 && o.lamp_a == 4);
    /* 카드만 대 둔 채 정지 버튼을 눌러도 건너뛴다 */
    fresh(2); NIGHT_A; in.clock_min = 1375; card(7,0,0); card(0,0,1); in.clock_min = 1380; card(0,0,0); OUT(0,0,1); LOCKED(0,0);
    /* 시작 버튼이 예약보다 먼저 카드를 쓰고, 두 예약이 함께이면 둘 다 쓴다 */
    fresh(2); in.car_b = 2; NIGHT_A; in.clock_min = 1379; card(7,0,0); in.clock_min = 1380; in.start_btn_b = 1; card(0,0,0);
    CHECK(o.user_b == 7 && o.relay_b); LOCKED(0,0);
    fresh(2); in.car_b = 2; in.cable_b_da = 160; NIGHT_A; NIGHT_B; in.clock_min = 1379; card(7,0,0); in.clock_min = 1380; card(0,0,0); FIRST(1,160,2, 0,0,4);
    CHECK(o.user_a == 7 && o.user_b == 7); N(299) card(0,0,0); FIRST(1,160,2, 0,0,4); card(0,0,0); TWO(1,160,2, 1,160,2);
    /* 등록된 커넥터는 등록된 카드로 시작하고 대 둔 카드는 남는다 */
    fresh(2); NIGHT_A; in.clock_min = 1379; card(7,1,0); card(8,0,0); in.clock_min = 1380; card(0,0,0); LOCKED(1,7); CHECK(s.pend_card == 8);
}
static void test_card_sched(void)
{
    /* 등록하지 않으면 예약이어도 충전하지 않는다 */
    fresh(2); NIGHT_A; in.clock_min = 1320; card(0,0,0); OUT(0,0,1); in.clock_min = 1380; card(0,0,0); OUT(0,0,1);
    /* 주인이 멈춰도 다음 날 저절로 충전한다. 낮에 예약을 끄면 멈춘 차는 시작하지 않고 풀기만 한 차는 시작한다 */
    for (int stop = 0; stop <= 1; stop++) for (int off = 0; off <= 1; off++) {
        fresh(2); NIGHT_A; in.clock_min = 720; card(7,1,0); in.clock_min = 1380; card(0,0,0); OUT(1,160,2); LOCKED(1,7);
        if (stop) { card(7,0,0); OUT(0,0,1); }
        in.clock_min = 360; card(0,0,0); OUT(0,0,4); LOCKED(!stop,7);
        if (!stop) { card(7,0,0); OUT(0,0,4); LOCKED(0,7); }
        in.clock_min = 720; card(0,0,0);
        if (off) { in.sched_on_a = 0; card(0,0,0); if (stop) OUT(0,0,1); else OUT(1,160,2); }
        else { in.clock_min = 1380; card(0,0,0); OUT(1,160,2); LOCKED(1,7); }
    }
    /* 예약을 기다리는 차의 등록은 남이 바꾸지 못하고 그 카드는 옆에 쓸 수 있다 */
    fresh(2); in.car_b = 2; NIGHT_A; in.clock_min = 720; card(7,1,0); card(8,0,0); card(8,1,0); LOCKED(0,7);
    in.start_btn_b = 1; card(0,0,0); CHECK(o.relay_b && o.user_b == 8);
    /* 예약 시간 안에 통한 적 없는 신청을 정지로 취소하면 등록은 남는다 */
    fresh(1); NIGHT_A; in.clock_min = 720; card(7,1,0); in.clock_min = 1380; card(0,0,0); OUT(0,0,4); card(0,0,1); OUT(0,0,1); LOCKED(0,7);
    /* 다 찬 차는 예약 시간 밖에서만 등록한다 */
    fresh(3); card(7,1,0); LOCKED(0,0); NIGHT_A; in.clock_min = 60; card(0,0,0); card(0,1,0); LOCKED(0,0);
    card(0,0,0); in.clock_min = 720; card(0,1,0); LOCKED(0,7); OUT(0,0,3);
    /* 잠긴 채 끝 시각을 지나면 정지 버튼은 건너뛰기도 하지 않는다 */
    owned(); NIGHT_A; in.clock_min = 720; card(0,0,1); OUT(0,0,4); LOCKED(1,7); in.clock_min = 1380; card(0,0,0); OUT(1,160,2);
}

/* ---- 고장과 뜨거움 ---- */
#define FAULT(f, n) CHECK(o.fault_a == (f) && o.need_reset_a == (n))
static void idle(int n) { while (n-- > 0) card(0,0,0); }
/* 누설을 한 주기 주고 없앤다. 반환할 때 고장 표시는 599주기 남아 있다 */
static void leak(void) { in.leak_a = 1; card(0,0,0); in.leak_a = 0; }
static void third(void)
{
    leak(); FAULT(1,0); idle(700); FAULT(0,0); leak(); FAULT(1,0); idle(700); FAULT(0,0); leak(); FAULT(1,1);
}
static void test_fault_basic(void)
{
    owned(); in.leak_a = 1; card(0,0,0); OUT(0,0,4); LOCKED(0,7); FAULT(1,0); CHECK(!o.fault_b && !o.need_reset_b);
    idle(3000); FAULT(1,0); in.leak_a = 0; N(599) { card(0,0,0); OUT(0,0,4); LOCKED(0,7); FAULT(1,0); }
    card(0,0,0); OUT(1,160,2); LOCKED(1,7); FAULT(0,0);
    /* 정확히 90.0도는 고장이 아니다. 식기를 기다리는 사이 다시 넘으면 처음부터 센다 */
    owned(); in.temp_a_dc = 900; card(0,0,0); CHECK(o.relay_a); FAULT(0,0); in.temp_a_dc = 901; card(0,0,0); OUT(0,0,4); LOCKED(0,7); FAULT(2,0);
    in.temp_a_dc = 900; idle(500); in.temp_a_dc = 901; idle(1); in.temp_a_dc = 900; idle(599); FAULT(2,0); idle(1); FAULT(0,0); OUT(1,80,2); CHECK(C.fault_count == 1);
    /* 과열 중 누설이 더해지면 누설로 바뀐다 */
    owned(); in.temp_a_dc = 950; idle(1); FAULT(2,0); leak(); FAULT(1,0); idle(1); FAULT(1,0); CHECK(C.fault_count == 1);
    /* 차가 없거나 충전하지 않아도 표시한다 */
    fresh(0); leak(); FAULT(1,0); OUT(0,0,0); CHECK(C.fault_count == 0);
    fresh(2); leak(); FAULT(1,0); card(7,1,0); OUT(0,0,4); LOCKED(0,7); idle(598); OUT(0,0,4); idle(1); OUT(1,160,2);
    /* 고장 중에 차가 준비 안 됨으로 바뀌어도 이어 간다 */
    owned(); leak(); in.car_a = 1; idle(5000); OUT(0,0,4); FAULT(0,0); in.car_a = 2; idle(1); OUT(1,160,2);
    /* 집 전기가 모자라면 풀린 채 기다린다 */
    owned(); leak(); in.home_limit_da = 400; in.home_load_da = 341; idle(700); OUT(0,0,4); LOCKED(0,7); FAULT(0,0);
    in.home_load_da = 100; idle(99); LOCKED(0,7); idle(1); OUT(1,160,2); LOCKED(1,7);
}
static void test_fault_guard(void)
{
    /* 남의 정지 버튼과 카드와 시작 버튼은 듣지 않는다. 주인의 카드는 듣는다 */
    owned(); leak(); card(0,0,1); card(8,0,0); card(0,1,0); idle(596); OUT(0,0,4); idle(1); OUT(1,160,2); LOCKED(1,7);
    owned(); leak(); card(7,0,0); OUT(0,0,1); idle(700); OUT(0,0,1); LOCKED(0,7); card(0,1,0); OUT(0,0,1); card(7,0,0); card(0,1,0); OUT(1,160,2);
    /* 다 찬 뒤에는 카드 없이 시작 버튼만. 정지 버튼은 누구나 */
    owned(); leak(); in.car_a = 3; idle(700); OUT(0,0,3); LOCKED(0,7); in.car_a = 2; card(0,1,1); OUT(0,0,1); idle(1); card(0,1,0); OUT(1,160,2); LOCKED(1,7);
    /* 뽑으면 끝이다 */
    owned(); leak(); in.car_a = 0; idle(1); LOCKED(0,0); FAULT(1,0); in.car_a = 2; idle(700); OUT(0,0,1); card(0,1,0); OUT(0,0,1);
    /* 고장 중에 예약 시간이 끝나면 다음 날 저절로 */
    owned(); NIGHT_A; in.clock_min = 359; idle(1); CHECK(o.relay_a); leak(); in.clock_min = 360; idle(700); OUT(0,0,4); LOCKED(0,7);
    in.clock_min = 1380; idle(1); OUT(1,160,2); LOCKED(1,7);
}
static void test_fault_reset(void)
{
    owned(); third(); idle(36000); FAULT(1,1); OUT(0,0,4); LOCKED(0,7);
    RESET(1); idle(1); RESET(0); FAULT(0,0); OUT(1,160,2); LOCKED(1,7); CHECK(C.fault_count == 0);
    leak(); FAULT(1,0); idle(700); OUT(1,160,2);                                    /* 리셋한 뒤에는 처음부터 센다 */
    /* 원인이 남아 있으면 듣지 않고, 누른 채 있던 것도 듣지 않는다 */
    owned(); third(); in.leak_a = 1; RESET(1); idle(1); FAULT(1,1); in.leak_a = 0; idle(700); FAULT(1,1);
    RESET(0); idle(1); RESET(1); idle(1); FAULT(0,0); OUT(1,160,2);
    /* 세 번째가 아닌 고장의 1분은 리셋으로 줄지 않는다. 미리 누르고 있던 버튼도 듣지 않는다 */
    owned(); leak(); RESET(1); idle(1); FAULT(1,0); idle(598); FAULT(1,0); idle(1); FAULT(0,0);
    leak(); idle(700); leak(); idle(10); FAULT(1,1);
    /* 차를 뽑으면 횟수는 지워지지만 멈춤은 남는다 */
    owned(); leak(); idle(700); leak(); idle(700); in.car_a = 0; idle(1); in.car_a = 2; leak(); FAULT(1,0);
    owned(); third(); in.car_a = 0; idle(700); FAULT(1,1); in.car_a = 2; card(7,1,0); idle(700); FAULT(1,1); OUT(0,0,4);
    RESET(1); idle(1); OUT(1,160,2); FAULT(0,0);
    ctrl_init(); idle(1); FAULT(0,0); OUT(0,0,1);
    /* 리셋을 기다리는 동안 시작 시각이 지나면 시작 버튼을 눌러야 한다. 그날을 놓쳐도 다음 날은 저절로 */
    for (int k = 0; k < 3; k++) {
        fresh(2); NIGHT_A; in.clock_min = 1200; card(7,1,0); third(); idle(700);
        if (k == 2) { RESET(1); idle(1); in.clock_min = 1380; idle(1); OUT(1,160,2); continue; }
        in.clock_min = 1380; idle(1); in.clock_min = 1410; RESET(1); idle(1); FAULT(0,0); OUT(0,0,1);
        in.sched_on_a = 0; idle(1); in.sched_on_a = 1; idle(100); OUT(0,0,1);
        if (k == 0) { card(0,1,0); OUT(1,160,2); LOCKED(1,7); }
        else { in.clock_min = 360; idle(1); OUT(0,0,4); in.clock_min = 1380; idle(1); OUT(1,160,2); }
    }
    /* 카드가 등록되지 않은 차는 카드와 시작 버튼이 모두 필요하다 */
    fresh(2); NIGHT_A; in.clock_min = 1200; third(); in.clock_min = 1380; idle(700); RESET(1); idle(1); FAULT(0,0); RESET(0);
    card(0,1,0); OUT(0,0,1); card(7,0,0); idle(5); OUT(0,0,1); card(0,1,0); OUT(1,160,2);
}
static void test_owner_bar(void)
{
    fresh(2); NIGHT_A; in.clock_min = 1379; card(7,1,0); in.clock_min = 1380; idle(1); in.clock_min = 60; card(7,0,0); OUT(0,0,1);
    in.sched_on_a = 0; idle(5); in.sched_on_a = 1; idle(5); OUT(0,0,1); in.clock_min = 359; idle(1); OUT(0,0,1);
    in.clock_min = 360; idle(1); OUT(0,0,4); in.clock_min = 1380; idle(1); OUT(1,160,2);
}
static void test_fault_two(void)
{
    /* 고장 난 쪽만 끊기고 옆은 여유를 다 쓴다. 돌아올 때는 1초 뒤에 끼어든다 */
    together(100, 320, 320); in.leak_a = 1; go(); TWO(0,0,4, 1,151,2); CHECK(o.fault_a == 1 && o.fault_b == 0 && !o.lock_a && o.lock_b);
    in.leak_a = 0; many(599); TWO(0,0,4, 1,300,2); go(); TWO(0,0,4, 1,150,2); CHECK(o.fault_a == 0 && !o.lock_a);
    many(9); TWO(0,0,4, 1,150,2); go(); TWO(1,150,2, 1,150,2); CHECK(o.lock_a);
    /* 함께 고장 났다 돌아오면 커넥터 A가 먼저, B는 10초 뒤 */
    together(100, 320, 320); in.leak_a = in.leak_b = 1; go(); TWO(0,0,4, 0,0,4); in.leak_a = in.leak_b = 0; many(599); TWO(0,0,4, 0,0,4);
    go(); FIRST(1,300,2, 0,0,4); many(99); FIRST(1,150,2, 0,0,4); go(); TWO(1,150,2, 1,150,2);
    /* 리셋 버튼 하나가 두 커넥터에 듣는다 */
    together(100, 320, 320); N(3) { in.leak_a = in.leak_b = 1; go(); in.leak_a = in.leak_b = 0; many(800); }
    CHECK(o.need_reset_a && o.need_reset_b); RESET(1); go(); CHECK(!o.fault_a && !o.fault_b); FIRST(1,300,2, 0,0,4);
}
static void test_hot(void)
{
#define TEMP(v) do { in.temp_a_dc = (v); step(2,0,0); } while (0)
    home(320, 400, 80); TEMP(800); OUT(1,320,2); TEMP(801); OUT(1,160,2); TEMP(850); OUT(1,160,2); TEMP(760); OUT(1,160,2); TEMP(750); OUT(1,160,2);
    for (int i = 1; i <= 160; i++) { TEMP(749); OUT(1,160 + i,2); }
    TEMP(760); OUT(1,320,2); TEMP(801); OUT(1,160,2);
    load(300); OUT(1,100,2); load(80); CHECK(o.offer_a_da == 101);                  /* 뜨거워도 집 한도는 그대로 지킨다 */
    home(100, 400, 0); TEMP(801); OUT(1,60,2);                                      /* 6A까지만 */
    home(170, 400, 0); TEMP(801); OUT(1,85,2);
    /* 낮춘 뒤 5초는 과전류를 봐준다 */
    home(320, 400, 80); in.meas_a_da = 320; TEMP(801); for (int i = 0; i < 50; i++) { TEMP(801); CHECK(o.relay_a); } TEMP(801); OUT(0,0,4);
    /* 90도로 바로 뛰어 끊긴 뒤 85도에서 이어 가거나, 뜨거운 채 새로 시작한다 */
    home(320, 400, 80); TEMP(901); OUT(0,0,4); in.temp_a_dc = 850; run(2, 599, 0, 4); step(2,0,0); OUT(1,160,2);
    reset(); in.home_load_da = 0; in.cable_a_da = 320; TEMP(850); step(2,1,0); OUT(1,160,2);
    /* 두 대이면 뜨거운 쪽만 */
    together(100, 320, 320); in.temp_a_dc = 801; go(); TWO(1,75,2, 1,150,2); many(500); TWO(1,75,2, 1,150,2);
    in.temp_a_dc = 749; go(); TWO(1,76,2, 1,150,2); many(74); TWO(1,150,2, 1,150,2);
    together(300, 320, 320); in.temp_a_dc = 801; go(); TWO(1,50,2, 1,50,2);
}

/* ---- 태양광 ---- */
/* 집 여유 30.0A, 케이블 32.0A, A만 태양광 모드 */
static void sunny(int spare)
{ reset(); in.home_limit_da = 400; in.home_load_da = 100; in.cable_a_da = 320; in.solar_on_a = 1; in.solar_spare_da = spare; step(2,0,0); }
static void sun(int v) { in.solar_spare_da = v; step(2,0,0); }
static void test_sun_alone(void)
{
    sunny(100); step(2,1,0); OUT(1,100,2); sun(80); OUT(1,80,2); sun(0); OUT(1,60,2);
    for (int i = 1; i <= 140; i++) { sun(200); OUT(1,60 + i,2); }
    sun(200); OUT(1,200,2); sun(500); for (int i = 0; i < 200; i++) step(2,0,0);
    OUT(1,300,2);                                                       /* 집 한도가 먼저다 */
    sunny(60); step(2,1,0); OUT(1,60,2); sunny(59); step(2,1,0); OUT(0,0,4); CHECK(!o.lock_a);
    /* 모드가 꺼져 있으면 태양광을 보지 않는다. 충전 중 끄면 집 여유까지 오른다 */
    sunny(0); in.solar_on_a = 0; step(2,1,0); OUT(1,300,2);
    sunny(100); step(2,1,0); in.solar_on_a = 0; step(2,0,0); OUT(1,101,2);
}
static void test_sun_budget(void)
{
    sunny(100); step(2,1,0); in.solar_spare_da = 59; run(2, 6000, 1, 2); CHECK(o.offer_a_da == 60);
    step(2,0,0); OUT(0,0,4); CHECK(o.lock_a && C.paused);
    /* 쉬는 동안 차가 잠들어도 이어 간다. 다 쓴 뒤에는 바로 끊긴다 */
    run(1, 2000, 0, 4); in.solar_spare_da = 60; run(2, 599, 0, 4); step(2,0,0); OUT(1,60,2); sun(59); OUT(0,0,4);
    /* 멈추고 새로 시작하면 다시 10분 */
    step(2,0,1); step(2,0,0); in.solar_spare_da = 60; step(2,1,0); OUT(1,60,2); in.solar_spare_da = 0; run(2, 6000, 1, 2); step(2,0,0); OUT(0,0,4);
    /* 쉬는 중의 시작 버튼은 취소이다 */
    in.solar_spare_da = 200; step(2,1,0); OUT(0,0,4); CHECK(o.lock_a); run(2, 1000, 0, 4); step(2,1,0); OUT(1,200,2);
    /* 중간에 해가 나도 새로 세지 않는다 */
    sunny(100); step(2,1,0); in.solar_spare_da = 0; run(2, 5000, 1, 2); in.solar_spare_da = 100; run(2, 36000, 1, 2);
    in.solar_spare_da = 0; run(2, 1000, 1, 2); step(2,0,0); OUT(0,0,4);
}
static void test_sun_wait(void)
{
    sunny(0); step(2,1,0); OUT(0,0,4); run(2, 100, 0, 4); in.solar_spare_da = 60; run(2, 599, 0, 4); step(2,0,0); OUT(1,60,2);
    sunny(0); step(2,1,0); in.solar_spare_da = 60; run(2, 599, 0, 4); sun(59); in.solar_spare_da = 60; run(2, 599, 0, 4); step(2,0,0); OUT(1,60,2);
    sunny(0); step(2,1,0); in.solar_on_a = 0; step(2,0,0); OUT(1,300,2);
    sunny(0); step(2,1,0); step(2,0,1); OUT(0,0,1);                     /* 충전한 적이 없으면 정지 버튼으로 취소된다 */
    sunny(0); step(2,1,0); run(1, 601, 0, 4); step(1,0,0); OUT(0,0,1);  /* 잠든 채 60초가 지나면 취소 */
}
static void test_sun_sched(void)
{
    /* 예약 시간 안에는 태양광과 관계없고, 밖에는 남는 전기가 많아도 충전하지 않는다 */
    sunny(500); in.sched_on_a = 1; in.sched_start_a_min = 1380; in.sched_end_a_min = 360; in.clock_min = 720;
    step(2,1,0); OUT(0,0,4); run(2, 700, 0, 4); in.solar_spare_da = 0; in.clock_min = 1380; step(2,0,0); OUT(1,300,2); CHECK(C.grid_use == 0);
    run(2, 7000, 1, 2); in.clock_min = 360; in.solar_spare_da = 500; step(2,0,0); OUT(0,0,4);
    /* 기다리던 예약을 끄면 태양광을 기다린다 */
    in.solar_spare_da = 0; step(2,0,0); in.sched_on_a = 0; step(2,0,0); OUT(0,0,4); run(2, 1000, 0, 4);
    in.solar_spare_da = 100; run(2, 599, 0, 4); step(2,0,0); OUT(1,100,2);
}
/* A와 B가 함께 충전하고 있다 */
static void sun_both(int spare, int solar_b)
{
    together(100, 320, 320); in.solar_on_a = 1; in.solar_on_b = solar_b; in.solar_spare_da = spare; go();
}
static void test_sun_two(void)
{
    /* A만 태양광 모드이면 B도 A에 맞춘다. A가 쉬면 B는 여유를 다 쓴다 */
    sun_both(80, 0); TWO(1,80,2, 1,80,2); many(500); TWO(1,80,2, 1,80,2);
    in.solar_spare_da = 0; go(); TWO(1,60,2, 1,60,2); many(5999); TWO(1,60,2, 1,60,2); go(); TWO(0,0,4, 1,61,2);
    many(300); TWO(0,0,4, 1,300,2);
    in.solar_spare_da = 80; many(599); TWO(0,0,4, 1,300,2); go(); TWO(0,0,4, 1,80,2); many(10); TWO(1,80,2, 1,80,2);
    /* B가 예약 시간 안이어도 A에 맞춘다 */
    together(100, 320, 320); in.solar_on_a = in.solar_on_b = 1; in.solar_spare_da = 80;
    in.sched_on_b = 1; in.sched_start_b_min = 600; in.sched_end_b_min = 900; in.clock_min = 720; go(); TWO(1,80,2, 1,80,2);
}
static void test_sun_pair(void)
{
    sun_both(200, 1); TWO(1,100,2, 1,100,2); in.solar_spare_da = 120; go(); TWO(1,60,2, 1,60,2); CHECK(C.grid_use == 0);
    in.solar_spare_da = 80; N(6000) { go(); TWO(1,60,2, 1,60,2); }
    /* 진짜 커넥터 B가 쉬고 A가 남는 전기를 쓴다 */
    go(); FIRST(1,61,2, 0,0,4); many(100); FIRST(1,80,2, 0,0,4);
    in.solar_spare_da = 120; many(599); FIRST(1,120,2, 0,0,4); go(); FIRST(1,60,2, 0,0,4); many(10); TWO(1,60,2, 1,60,2);
    /* 먼저 충전하던 쪽을 비키게 하지 않는다 */
    sunny(80); in.car_b = 2; in.cable_b_da = 320; in.solar_on_b = 1; go(); step(2,1,0); TWO(1,80,2, 0,0,1);
    in.start_btn_a = 0; go(); in.start_btn_b = 1; go(); TWO(1,80,2, 0,0,4); in.start_btn_b = 0; many(3000); TWO(1,80,2, 0,0,4);
    /* 먼저 쓰던 쪽이 다 차면 60초 뒤에 이어받는다 */
    in.car_a = 3; many(599); CHECK(!o.relay_b); go(); CHECK(o.relay_b && o.offer_b_da == 80);
    /* 함께 시작하면 A만 */
    sunny(80); in.car_b = 2; in.cable_b_da = 320; in.solar_on_b = 1; go(); in.start_btn_a = in.start_btn_b = 1; go(); FIRST(1,80,2, 0,0,4);
}
static void test_skip_held(void)
{
    /* 시작 시각에 정지 버튼을 누르고 있으면 이번 예약을 건너뛴다 */
    fresh(2); NIGHT_A; in.clock_min = 1379; card(0,0,1); card(7,0,1); in.clock_min = 1380; card(0,0,1); idle(5);
    in.car_a = 1; idle(5); in.car_a = 2; idle(5); OUT(0,0,1); in.clock_min = 360; idle(1); OUT(0,0,1);
}

/* 태양광을 기다리기만 한 신청은 clock_min으로 24시간 뒤에 카드 등록까지 지운다 */
static void noon(int spare)
{
    fresh(2); in.home_limit_da = 400; in.home_load_da = 100; in.solar_on_a = 1; in.solar_spare_da = spare; in.clock_min = 720;
    card(3,0,0); card(0,1,0); card(0,0,0);
}
static void clock_run(int minutes) { while (minutes-- > 0) { in.clock_min = (in.clock_min + 1) % 1440; idle(3); } }
static void test_sun_expire(void)
{
    noon(0); OUT(0,0,4); LOCKED(0,3); clock_run(1439); CHECK(in.clock_min == 719); OUT(0,0,4); LOCKED(0,3);
    in.clock_min = 720; idle(1); OUT(0,0,1); LOCKED(0,0);
    in.solar_spare_da = 200; idle(2000); OUT(0,0,1); card(0,1,0); OUT(0,0,1); idle(1); card(3,1,0); OUT(1,160,2);
    /* 시각이 건너뛰어도 같다. 11:59에 해가 나면 충전한다 */
    noon(0); in.clock_min = 719; idle(5); LOCKED(0,3); in.clock_min = 725; idle(1); LOCKED(0,0);
    noon(0); in.clock_min = 719; in.solar_spare_da = 100; idle(600); OUT(1,100,2); in.clock_min = 720; idle(5); OUT(1,100,2); LOCKED(1,3);
    /* 한 번이라도 충전한 신청은 며칠이고 남는다 */
    noon(100); OUT(1,100,2); in.solar_spare_da = 0; idle(6100); OUT(0,0,4); clock_run(3000); OUT(0,0,4); LOCKED(1,3);
    in.solar_spare_da = 100; idle(600); OUT(1,100,2);
    /* 집 전기가 모자라 기다린 것은 지우지 않는다 */
    noon(0); in.solar_on_a = 0; in.home_load_da = 390; idle(1); clock_run(3000); OUT(0,0,4); LOCKED(0,3);
    noon(0); in.solar_spare_da = 200; in.home_load_da = 390; idle(700); clock_run(3000); OUT(0,0,4); LOCKED(0,3);
    /* 고장으로 풀린 채 다 찬 뒤 새로 건 신청도 지우고, 그 뒤 버튼만으로는 시작하지 못한다 */
    noon(100); leak(); in.car_a = 3; idle(700); in.car_a = 2; in.solar_spare_da = 0; card(0,1,0); idle(700); OUT(0,0,4); LOCKED(0,3);
    clock_run(1440); LOCKED(0,0); in.solar_spare_da = 200; card(0,1,0); OUT(0,0,1);
}
/* 집 여유가 12A보다 작으면 태양광 차가 다 받고 보통 차는 쉰다. 여기서는 A가 보통 차, B가 태양광 차 */
static void test_sun_first(void)
{
    together(100, 320, 320); in.solar_on_b = 1; in.solar_spare_da = 400; go(); TWO(1,150,2, 1,150,2);
    in.home_load_da = 280; go(); TWO(1,60,2, 1,60,2);
    in.home_load_da = 300; go(); TWO(0,0,4, 1,61,2); CHECK(o.lock_a); many(39); TWO(0,0,4, 1,100,2);
    N(3000) { go(); TWO(0,0,4, 1,100,2); }
    in.solar_spare_da = 80; go(); TWO(0,0,4, 1,80,2); in.solar_spare_da = 0; many(500); TWO(0,0,4, 1,60,2); in.solar_spare_da = 400; many(50); TWO(0,0,4, 1,100,2);
    /* 여유가 12A가 되면 10초 뒤에 이어 간다 */
    in.home_load_da = 280; many(99); CHECK(!o.relay_a); go(); TWO(0,0,4, 1,60,2); many(10); TWO(1,60,2, 1,60,2);
    /* 태양광 차가 끝나면 보통 차가 여유를 다 받는다 */
    in.home_load_da = 300; go(); CHECK(!o.relay_a); in.car_b = 3; many(99); CHECK(!o.relay_a); go(); CHECK(o.relay_a && o.offer_a_da == 100);
    /* 보통 차가 혼자 충전하던 중에 태양광 차를 시작하는 때와 그 반대 */
    beside(300, 320, 320); in.solar_on_b = 1; in.solar_spare_da = 400; start_b(); TWO(0,0,4, 1,100,2); many(700); TWO(0,0,4, 1,100,2);
    sunny(400); in.home_load_da = 300; in.car_b = 2; in.cable_b_da = 320; go(); start_a(); TWO(1,100,2, 0,0,1); start_b(); many(700); TWO(1,100,2, 0,0,4);
    /* 둘 다 보통이거나 둘 다 태양광 모드이거나 보통 차가 예약 시간 안이면 전처럼 반씩 */
    for (int k = 0; k < 3; k++) {
        together(300, 320, 320); in.solar_spare_da = 400; in.solar_on_b = k > 0; in.solar_on_a = k == 1;
        if (k == 2) { in.sched_on_a = 1; in.sched_start_a_min = 600; in.sched_end_a_min = 900; in.clock_min = 720; }
        go(); TWO(1,50,2, 1,50,2); many(500); TWO(1,50,2, 1,50,2);
    }
}

/* 우선 충전 */
#define PRIO(a, b) CHECK(o.prio_a == (a) && o.prio_b == (b))
static void prio_a(void) { in.prio_btn_a = 1; go(); in.prio_btn_a = 0; }
static void prio_b(void) { in.prio_btn_b = 1; go(); in.prio_btn_b = 0; }
static void test_prio_split(void)
{
    together(100, 320, 320); TWO(1,150,2, 1,150,2); prio_a(); PRIO(1,0); TWO(1,151,2, 1,75,2);
    for (int i = 2; i <= 50; i++) { go(); TWO(1,150+i,2, 1,(150+i)/2,2); }
    many(100); TWO(1,200,2, 1,100,2);
    prio_b(); PRIO(0,1); TWO(1,60,2, 1,101,2); many(99); TWO(1,100,2, 1,200,2); many(50); TWO(1,100,2, 1,200,2);
    /* 다 차면 풀리고 옆이 천천히 오른다. 옛 우선은 돌아오지 않는다 */
    in.car_b = 3; go(); PRIO(0,0); TWO(1,101,2, 0,0,3); many(300); OUT(1,300,2);
    in.car_b = 2; start_b(); PRIO(0,0);
    /* 오르는 동안에도 옆을 6A 밑으로 낮추지 않는다 */
    together(200, 320, 320); prio_a(); TWO(1,101,2, 1,60,2);
    N(33) { go(); CHECK(o.offer_b_da >= 60); }
    TWO(1,134,2, 1,66,2);
    /* 같은 주기에 누르면 A가 먼저이다 */
    together(100, 320, 320); in.prio_btn_a = in.prio_btn_b = 1; go(); PRIO(!W, W);
}
static void test_prio_limits(void)
{
    together(0, 160, 320); prio_a(); many(300); TWO(1,160,2, 1,240,2);
    together(100, 320, 60); prio_a(); many(300); TWO(1,240,2, 1,60,2);
    /* 뜨거운 우선 차의 나머지는 옆이 받고, 식으면 되돌아온다 */
    together(100, 320, 320); prio_a(); many(100); in.temp_a_dc = 801; go(); CHECK(o.offer_a_da == 100); many(200); TWO(1,100,2, 1,200,2);
    in.temp_a_dc = 749; many(300); TWO(1,200,2, 1,100,2);
    /* 옆 차가 태양광 모드이면 그 몫까지만 받고, 우선 차는 태양광에 묶이지 않는다 */
    together(100, 320, 320); in.solar_on_a = in.solar_on_b = 1; in.solar_spare_da = 80; many(50); prio_a(); many(300); TWO(1,220,2, 1,80,2);
}
static void test_prio_yield(void)
{
    /* 10A: 급한 차가 다 받는다 */
    together(300, 320, 320); TWO(1,50,2, 1,50,2); prio_b(); TWO(0,0,4, 1,60,2); CHECK(o.lock_a); many(40); TWO(0,0,4, 1,100,2);
    many(500); prio_a(); PRIO(1,0); TWO(0,0,4, 1,100,2); many(98); CHECK(!o.relay_a); go(); TWO(1,100,2, 0,0,4);
    in.car_a = 3; many(99); CHECK(!o.relay_b); go(); TWO(0,0,3, 1,100,2);
    /* 17A와 18A의 경계 */
    together(100, 320, 320); prio_b(); in.home_load_da = 220; many(200); TWO(1,60,2, 1,120,2);
    in.home_load_da = 221; go(); CHECK(!o.relay_a); many(200); TWO(0,0,4, 1,179,2);
    in.home_load_da = 220; many(300); TWO(1,60,2, 1,120,2);
    /* 못 받고 남는 것이 6A 이상이면 옆이 쓴다 */
    together(230, 320, 80); prio_b(); many(200); TWO(1,90,2, 1,80,2);
    together(230, 320, 110); prio_b(); many(200); TWO(1,60,2, 1,110,2);
    together(230, 320, 120); prio_b(); many(200); TWO(0,0,4, 1,120,2);
    /* 밀려 쉰 것은 1시간에 세 번에 넣지 않는다: 네 번 밀려도 10초 뒤에 이어 간다 */
    together(100, 320, 320); prio_b();
    N(4) { in.home_load_da = 300; go(); CHECK(!o.relay_a); in.home_load_da = 100; many(109); CHECK(!o.relay_a); go(); CHECK(o.relay_a && o.relay_b); }
    /* 우선은 태양광보다 먼저이다 */
    together(300, 320, 320); in.solar_on_b = 1; in.solar_spare_da = 400; go(); CHECK(!o.relay_a && o.relay_b); many(50); TWO(0,0,4, 1,100,2);
    prio_b(); TWO(0,0,4, 1,100,2); many(200); TWO(0,0,4, 1,100,2);
    prio_a(); many(99); TWO(1,100,2, 0,0,4);
}
static void test_prio_join(void)
{
    /* 혼자이면 우선은 표시일 뿐이고, 옆이 붙을 때 10A로 붙는다 */
    beside(100, 320, 320); prio_a(); OUT(1,300,2); start_b(); TWO(1,200,2, 0,0,4); many(9); CHECK(!o.relay_b); go(); TWO(1,200,2, 1,100,2);
    /* 붙기 직전에 누르면 1초를 새로 기다린다 */
    beside(100, 320, 320); start_b(); TWO(1,150,2, 0,0,4); go(); prio_b(); PRIO(0,1); TWO(1,100,2, 0,0,4);
    many(9); CHECK(!o.relay_b); go(); TWO(1,100,2, 1,200,2);
    /* 다 찼던 차는 우선을 걸어도 10분을 기다렸다가 끼어든다 */
    beside(100, 320, 320); in.car_b = 3; go(); in.car_b = 2; start_b(); prio_b(); PRIO(0,1);
    many(5900); CHECK(!o.relay_b && o.relay_a); many(200); CHECK(o.relay_b && o.prio_b);
}
static void test_prio_on_off(void)
{
    /* 전원이 들어올 때 눌려 있던 것과 충전을 걸기 전에 누른 것은 듣지 않는다 */
    reset(); in.prio_btn_a = 1; step(2,0,0); step(2,1,0); PRIO(0,0); in.prio_btn_a = 0; go(); prio_a(); PRIO(1,0); go(); PRIO(1,0); prio_a(); PRIO(1,0);
    fresh(2); prio_a(); PRIO(0,0); card(7,0,0); card(0,0,0); prio_a(); PRIO(0,0); OUT(0,0,1); card(0,1,0); PRIO(0,0); OUT(1,160,2);
    fresh(0); prio_a(); PRIO(0,0);
    /* 주인이 카드로 멈추면 풀린다. 고장으로 쉬는 동안에는 남는다 */
    owned(); prio_a(); card(7,0,0); PRIO(0,0); OUT(0,0,1); card(0,0,0); prio_a(); PRIO(0,0); OUT(0,0,1);
    owned(); prio_a(); leak(); PRIO(1,0); OUT(0,0,4); idle(700); PRIO(1,0); OUT(1,160,2);
    owned(); prio_a(); in.car_a = 0; idle(1); PRIO(0,0); in.car_a = 2; idle(1); PRIO(0,0);
    /* 시작과 함께 누른 것은 듣고, 정지와 함께 누른 것은 듣지 않는다 */
    reset(); step(2,0,0); in.prio_btn_a = 1; step(2,1,0); PRIO(1,0); OUT(1,160,2);
    reset(); step(1,0,0); step(1,1,0); in.prio_btn_a = 1; step(1,0,1); PRIO(0,0); OUT(0,0,1);
}
static void test_prio_sched(void)
{
    for (int k = 0; k < 2; k++) {
        night(720, 2); OUT(0,0,4); in.solar_on_a = k; prio_a(); PRIO(1,0); OUT(1,160,2); CHECK(o.lock_a);
        at(721); OUT(1,160,2); in.car_a = 3; at(722); PRIO(0,0); in.car_a = 2; many(20); OUT(0,0,4); at(1380); OUT(1,160,2);
    }
    /* 우선으로 충전하는 채 예약 시간을 지나고, 예약을 꺼도 이어 간다 */
    night(720, 2); prio_a(); at(1380); OUT(1,160,2); at(360); OUT(1,160,2); PRIO(1,0); in.sched_on_a = 0; go(); OUT(1,160,2);
    /* 건너뛰기로 한 차도 듣는다 */
    night(720, 2); step(2,0,1); OUT(0,0,1); go(); step(2,0,0); prio_a(); PRIO(1,0); OUT(1,160,2);
    /* 옆으로 옮겨 가면 예약 시간 밖인 차는 잠긴 채 다시 기다린다 */
    night(720, 2); in.car_b = 2; in.cable_b_da = 320; prio_a(); start_b(); many(20); CHECK(o.relay_a && o.relay_b);
    prio_b(); PRIO(0,1); CHECK(!o.relay_a && o.lamp_a == 4 && o.lock_a && o.relay_b); at(1380); many(20); CHECK(o.relay_a);
    /* 주인이 카드로 멈춘 차는 버튼만으로는 충전하지 않는다 */
    night(1380, 2); OUT(1,160,2); step(2,0,1); CHECK(!o.relay_a); step(2,0,0); at(720); OUT(0,0,4); prio_a(); PRIO(0,0); OUT(0,0,4);
}
/* 세 번째 고장으로 리셋을 기다리게 되면 우선이 풀린다 */
static void prio_third(void) { leak(); PRIO(1,0); idle(700); leak(); PRIO(1,0); idle(700); PRIO(1,0); CHECK(o.relay_a); leak(); }
static void test_prio_reset(void)
{
    owned(); prio_a(); prio_third(); PRIO(0,0); CHECK(o.need_reset_a && o.fault_a == 1 && !o.lock_a); OUT(0,0,4);
    idle(700); PRIO(0,0); RESET(1); idle(1); RESET(0); PRIO(0,0); CHECK(!o.need_reset_a); OUT(1,160,2); idle(50); PRIO(0,0);
    prio_a(); PRIO(1,0);
    /* 그 주기에 누르고 있거나 새로 눌러도 걸리지 않는다 */
    owned(); leak(); idle(700); leak(); idle(700); in.prio_btn_a = 1; leak(); PRIO(0,0); idle(5); PRIO(0,0); in.prio_btn_a = 0;
    /* 우선으로 예약 시간 밖에 충전하던 차는 리셋한 뒤 예약 시각을 기다린다 */
    night(720, 2); auto_card = 0; prio_a(); prio_third(); PRIO(0,0); idle(700); RESET(1); idle(1); RESET(0); idle(20); OUT(0,0,4); at(1380); OUT(1,160,2);
    /* 해가 모자라면 태양광을 기다린다 */
    noon(0); prio_a(); prio_third(); PRIO(0,0); idle(700); RESET(1); idle(1); RESET(0); idle(20); OUT(0,0,4);
    /* 옆 차의 우선은 그대로이다 */
    together(100, 320, 320); prio_b(); N(3) { in.leak_a = 1; go(); in.leak_a = 0; many(700); } CHECK(o.need_reset_a); PRIO(0,1);
}
static void test_prio_wait(void)
{
    /* 해를 기다리던 차는 바로 충전한다 */
    noon(0); OUT(0,0,4); prio_a(); PRIO(1,0); CHECK(o.relay_a); many(7000); CHECK(o.relay_a);
    /* 집 전기가 모자란 뒤의 10초는 우선이 걸려도 기다린다 */
    owned(); in.home_load_da = 990; go(); prio_a(); PRIO(1,0); OUT(0,0,4); in.home_load_da = 100; many(99); OUT(0,0,4); go(); OUT(1,160,2);
}

/* 정전 뒤 이어서 하기. off로 정전 직전의 기록을 만들고 on(n)으로 켠 뒤 n주기를 지난다. 첫 주기가 1번째이다 */
static void off(int lamp, int user)
{ reset(); auto_card = 0; in.home_limit_da = 400; in.home_load_da = 100; in.car_a = 2; in.cable_a_da = 320; in.saved_ok = 1; in.saved_lamp_a = lamp; in.saved_user_a = user; }
static void off2(void) { off(2, 7); in.car_b = 2; in.saved_lamp_b = 2; in.saved_user_b = 8; }
static void tap(int id) { in.card_id = id; go(); in.card_id = 0; }
/* n주기 동안 릴레이가 r이다 */
static void hold(int n, int r) { while (n-- > 0) { go(); CHECK(o.relay_a == r); } }
#define ON5() do { hold(3000, 0); go(); CHECK(o.relay_a); } while (0)

static void test_outage_basic(void)
{
    off(2, 7); go(); OUT(0,0,4); LOCKED(1,7); hold(2999, 0); OUT(0,0,4); go(); OUT(1,300,2);
    off(4, 7); go(); OUT(0,0,4); LOCKED(0,7); hold(2999, 0); go(); OUT(1,300,2); CHECK(o.lock_a);
    /* 이을 것이 없는 기록 */
    for (int k = 0; k < 5; k++) {
        off(k == 2 ? 2 : k == 1 ? 0 : k, k == 2 ? 0 : 7);
        if (k == 0) { in.saved_lamp_a = 2; in.saved_ok = 0; }
        if (k == 4) { in.saved_lamp_a = 2; in.car_a = 0; }
        go(); LOCKED(0,0); if (k == 4) in.car_a = 2;
        hold(6100, 0); OUT(0,0,1);
    }
    /* 켜진 뒤 바뀐 기록은 읽지 않는다 */
    off(0, 0); go(); in.saved_lamp_a = 2; in.saved_user_a = 7; in.saved_need_reset_a = 1; hold(3100, 0); LOCKED(0,0); CHECK(!o.need_reset_a);
    /* 켤 때 다 찬 차도 잠가 두고 카드를 대야 풀린다 */
    off(2, 7); in.car_a = 3; go(); OUT(0,0,3); LOCKED(1,7); hold(3100, 0); tap(7); LOCKED(0,7);
    /* 차가 늦게 준비되어도 취소하지 않는다 */
    off(2, 7); in.car_a = 1; hold(6000, 0); OUT(0,0,4); in.car_a = 2; go(); OUT(1,300,2);
    /* 이어서 한 뒤에 쉬는 것은 전과 같다 */
    off(2, 7); ON5(); in.home_load_da = 350; hold(20, 0); in.home_load_da = 100; hold(99, 0); go(); CHECK(o.relay_a);
    /* 켜질 때부터 집 전기가 모자라면 돌아온 지 10초에 붙는다 */
    off(2, 7); in.home_load_da = 350; hold(5000, 0); in.home_load_da = 100; hold(99, 0); go(); CHECK(o.relay_a);
    /* 새로 시작한 차는 5분을 기다리지 않는다 */
    off(2, 7); in.car_b = 2; many(600); tap(8); start_b(); CHECK(o.relay_b); hold(2398, 0); go(); CHECK(!o.relay_a); many(10); CHECK(o.relay_a && o.relay_b);
}
static void test_outage_buttons(void)
{
    /* 묶인 차는 기다리는 동안 시작 버튼과 정지 버튼을 무시한다. 5분 뒤 쉬는 중의 시작 버튼은 취소이다 */
    off(2, 7); hold(100, 0); in.start_btn_a = 1; hold(3, 0); in.start_btn_a = 0; OUT(0,0,4); in.stop_btn_a = 1; hold(3, 0); in.stop_btn_a = 0; OUT(0,0,4);
    hold(2894, 0); go(); CHECK(o.relay_a); in.home_load_da = 350; hold(5, 0); start_a(); go(); in.home_load_da = 100; hold(200, 0);
    /* 주인이 카드를 대고 시작 버튼을 누르면 5분에 충전한다 */
    off(2, 7); hold(1200, 0); tap(7); OUT(0,0,1); LOCKED(0,7); go(); start_a(); OUT(0,0,4); hold(1797, 0); go(); CHECK(o.relay_a);
    off(2, 7); hold(2900, 0); tap(7); hold(199, 0); start_a(); CHECK(o.relay_a);
    off(2, 7); hold(1200, 0); tap(7); hold(5999, 0); start_a(); CHECK(o.relay_a);
    off(2, 7); hold(1200, 0); tap(7); hold(6000, 0); start_a(); CHECK(!o.relay_a);
    /* 다른 카드는 듣지 않고, 차를 바꾸면 다시 시작할 수 없다 */
    off(2, 7); hold(100, 0); tap(9); LOCKED(1,7); OUT(0,0,4);
    off(2, 7); hold(1200, 0); tap(7); in.car_a = 0; go(); in.car_a = 2; go(); start_a(); hold(3000, 0); OUT(0,0,1);
    /* 우선이 걸렸던 차는 다시 시작해도 우선이다 */
    off(2, 7); NIGHT_A; in.saved_prio_a = 1; in.clock_min = 720; go(); PRIO(1,0); tap(7); PRIO(0,0); go(); start_a(); PRIO(1,0); hold(2996, 0); go(); CHECK(o.relay_a);
    /* 카드 하나로 두 대를 다시 시작한다 */
    off2(); in.saved_user_b = 7; many(600); tap(7); CHECK(!o.lock_a && !o.lock_b); start_a(); go(); start_b(); CHECK(o.lamp_a == 4 && o.lamp_b == 4);
    many(2396); CHECK(!o.relay_a && !o.relay_b); many(601); CHECK(o.relay_a && o.relay_b);
}
/* 이어서 하는 순서. first가 1이면 b가 5분, a가 6분이다 */
static void order(int b_first)
{
    many(3000); CHECK(!o.relay_a && !o.relay_b);
    many(1); CHECK(o.relay_a == !b_first && o.relay_b == b_first);
    many(589); CHECK((b_first ? o.offer_b_da : o.offer_a_da) == 300);
    many(1); CHECK((b_first ? o.offer_b_da : o.offer_a_da) == (o.prio_a || o.prio_b ? 200 : 150));
    many(9); CHECK(o.relay_a == !b_first && o.relay_b == b_first);
    many(1); CHECK(o.relay_a && o.relay_b);
}
static void test_outage_two(void)
{
    off2(); order(W);        /* 둘 다 예약이 없으면 A가 먼저이다 */
    off2(); in.saved_prio_b = 1; order(1);
    off2(); in.saved_prio_a = 1; order(0);
    off2(); in.saved_prio_a = in.saved_prio_b = 1; go(); PRIO(0,0);
    off2(); in.clock_min = 60; in.sched_on_b = 1; in.sched_start_b_min = 1380; in.sched_end_b_min = 360; order(1);
    off2(); in.clock_min = 60; in.sched_on_b = 1; in.sched_start_b_min = 1380; in.sched_end_b_min = 360; NIGHT_A; in.sched_end_a_min = 420; order(1);
    /* 한쪽 차가 없으면 남은 쪽이 5분이다 */
    off2(); in.car_a = 0; many(3000); CHECK(!o.relay_b); go(); CHECK(o.relay_b);
}
static void outage_night(int lamp, int clock, int minutes) { off(lamp, 7); NIGHT_A; in.clock_min = clock; in.outage_min = minutes; }
/* 충전 중에 예약 시각과 관계없이 이어지다가 end에 끊긴다 */
static void until(int clock, int end)
{ for (; clock != end; clock = (clock + 1) % 1440) { in.clock_min = clock; hold(5, 1); } in.clock_min = end; hold(20, 0); }
static void test_outage_sched(void)
{
    outage_night(2, 240, 120); ON5(); until(245, 480); OUT(0,0,4);
    outage_night(2, 420, 120); ON5(); until(425, 480); in.clock_min = 1380; go(); CHECK(o.relay_a);
    outage_night(2, 420, 120); ON5(); in.clock_min = 450; go(); tap(7); LOCKED(0,7); hold(20, 0); start_a(); hold(200, 0);
    /* 하루가 넘는 정전 */
    outage_night(2, 420, 1440 + 120); ON5(); until(425, 480);
    /* 늦춘 끝까지 5분이 남지 않으면 다음 예약을 기다린다 */
    outage_night(2, 719, 360); in.outage_min = 361; hold(100, 0); in.clock_min = 721; hold(3500, 0); OUT(0,0,4); in.clock_min = 1380; go(); CHECK(o.relay_a);
    /* 예약이 꺼져 있으면 계속한다 */
    off(2, 7); in.outage_min = 120; in.clock_min = 420; ON5(); for (int m = 421; m != 420; m = (m + 1) % 1440) { in.clock_min = m; hold(2, 1); }
}
static void test_outage_sched_wait(void)
{
    /* 예약 시각을 기다리던 차 */
    outage_night(4, 1290, 30); go(); OUT(0,0,4); LOCKED(0,7); hold(3200, 0); in.clock_min = 1380; go(); CHECK(o.relay_a);
    outage_night(4, 1400, 30); go(); LOCKED(0,7); hold(2999, 0); go(); CHECK(o.relay_a); until(1405, 360);   /* 끝은 늦추지 않는다 */
    /* 누구나 정지 버튼으로 한 번 건너뛴다 */
    outage_night(4, 1290, 30); many(10); in.stop_btn_a = 1; go(); in.stop_btn_a = 0; OUT(0,0,1); in.clock_min = 1380; hold(3500, 0); in.clock_min = 360; go(); in.clock_min = 1380; go(); CHECK(o.relay_a);
    outage_night(4, 1400, 30); many(10); in.stop_btn_a = 1; go(); in.stop_btn_a = 0; OUT(0,0,1); hold(3500, 0); in.clock_min = 360; go(); in.clock_min = 1380; go(); CHECK(o.relay_a);
    outage_night(4, 1400, 30); in.stop_btn_a = 1; go(); in.stop_btn_a = 0; hold(3500, 0); OUT(0,0,1);
    /* 언제 끊겼는지 알 수 없는 긴 정전 */
    outage_night(2, 60, 10000); go(); LOCKED(1,7); hold(2999, 0); go(); CHECK(o.relay_a); until(65, 360);
    outage_night(2, 720, 10000); go(); LOCKED(1,7); hold(3500, 0); in.clock_min = 1380; go(); CHECK(o.relay_a);
}
static void test_outage_fault(void)
{
    for (int car = 0; car < 3; car += 2) for (int f = 1; f < 3; f++) {
        off(4, 7); in.car_a = car; in.saved_need_reset_a = 1; in.saved_fault_a = f; in.saved_prio_a = 1; RESET(1);
        go(); RESET(0); hold(6500, 0); CHECK(o.need_reset_a && o.fault_a == f && !o.lock_a && !o.prio_a && o.lamp_a == (car ? 4 : 0));
        RESET(1); go(); RESET(0); CHECK(!o.need_reset_a && o.fault_a == 0 && o.relay_a == (car != 0));
    }
    /* 기다리는 동안 고장이 나면 풀고, 원인이 없어지면 이어서 한다 */
    off(2, 7); hold(100, 0); leak(); CHECK(o.fault_a == 1 && !o.lock_a && o.user_a == 7); idle(2899); CHECK(!o.relay_a); go(); CHECK(o.relay_a && o.lock_a);
    /* 켤 때부터 새는 커넥터는 잠그지 않는다 */
    off(2, 7); in.leak_a = 1; go(); LOCKED(0,7); OUT(0,0,4); CHECK(o.fault_a == 1);
}
static void test_outage_sun(void)
{
    /* 해가 모자라면 보태지 않고 기다리고, 나면 60초 뒤에 이어서 한다 */
    off(2, 7); in.solar_on_a = 1; hold(4000, 0); OUT(0,0,4); in.solar_spare_da = 80; hold(599, 0); go(); OUT(1,80,2); in.solar_spare_da = 0; go(); OUT(0,0,4);
    off(2, 7); in.solar_on_a = 1; in.solar_spare_da = 80; ON5(); OUT(1,80,2);
}

/* 정비 모드. 집 한도 40.0A이고 room은 충전기 몫이다. 손으로 카드를 댄다 */
#define TEST(a, b) CHECK(o.test_on_a == (a) && o.test_on_b == (b))
#define SIX() CHECK(o.test_on_a && o.relay_a && o.offer_a_da == 60)
static void svc(int car_a, int room) { reset(); auto_card = 0; in.car_a = car_a; in.home_limit_da = 400; in.home_load_da = 400 - room; in.service_key = 1; in.cable_a_da = 320; go(); }
static void test_a(void) { in.test_btn_a = 1; go(); in.test_btn_a = 0; }
static void press_a(void) { in.start_btn_a = 1; go(); in.start_btn_a = 0; }
static void press_b(void) { in.start_btn_b = 1; go(); in.start_btn_b = 0; }
static void guest_b(void) { in.car_b = 2; tap(8); go(); press_b(); idle(1); CHECK(o.relay_b && o.user_b == 8); }
static void full_test(void) { SIX(); for (int i = 1; i < 1200; i++) { go(); SIX(); } go(); TEST(0,0); }
static void test_svc_basic(void)
{
    /* 차 상태와 관계없이 바로 6A가 정확히 2분. 누른 채여도 한 번이다. 표시등과 잠금은 그대로이다 */
    for (int car = 0; car < 4; car++) {
        svc(car, 300); CHECK(o.service_on); const int l = o.lamp_a; test_a(); CHECK(o.lamp_a == l && !o.lock_a && !o.user_a); full_test(); CHECK(!o.relay_a && !o.offer_a_da);
        in.test_btn_a = 1; go(); full_test(); hold(50, 0);
    }
    /* 시험 중에 다시 눌러도 늘지 않는다 */
    svc(0, 300); test_a(); for (int i = 1; i < 1200; i++) { in.test_btn_a = i % 100 == 0; go(); SIX(); } go(); TEST(0,0);
    /* 열쇠 없이는 안 되고, 되돌리면 바로 끊는다 */
    svc(0, 300); in.service_key = 0; test_a(); TEST(0,0); CHECK(!o.service_on); svc(0, 300); test_a(); in.service_key = 0; go(); TEST(0,0); CHECK(!o.relay_a);
    in.service_key = 1; hold(20, 0);
    /* 켤 때 눌려 있던 버튼은 누른 것이 아니다 */
    svc(0, 300); ctrl_init(); in.test_btn_a = 1; hold(5, 0);
    /* 끊는 것은 정지 버튼, 고장, 6A가 안 되는 몫. 원인이 없어져도 저절로 다시 나가지 않는다 */
    for (int k = 0; k < 4; k++) {
        svc(0, 300); test_a(); many(100); SIX();
        if (k == 0) in.stop_btn_a = 1; else if (k == 1) in.leak_a = 1; else if (k == 2) in.temp_a_dc = 901; else in.home_load_da = 341;
        go(); TEST(0,0); CHECK(!o.relay_a && o.offer_a_da == 0);
        in.stop_btn_a = in.leak_a = 0; in.temp_a_dc = 250; in.home_load_da = 100; hold(700, 0);
    }
    svc(0, 60); test_a(); full_test(); svc(0, 59); test_a(); TEST(0,0);
    /* 과전류로는 끊지 않는다. 뜨거워도 6A이다 */
    svc(2, 300); in.meas_a_da = 200; in.temp_a_dc = 850; test_a(); full_test();
    /* 센서가 이상해도 60초까지는 이어 간다 */
    svc(0, 300); test_a(); in.home_load_da = -1; many(600); SIX(); go(); TEST(0,0);
    /* 충전 중인 커넥터는 시험하지 않는다 */
    svc(2, 300); tap(7); go(); press_a(); OUT(1,300,2); test_a(); TEST(0,0); OUT(1,300,2);
}
static void test_svc_beside(void)
{
    /* 옆 차는 바로 6A를 내주고 계속 충전한다 */
    svc(0, 300); guest_b(); CHECK(o.offer_b_da == 300); test_a(); SIX(); CHECK(o.offer_b_da == 240);
    for (int i = 1; i < 1200; i++) { go(); SIX(); CHECK(o.relay_b && o.offer_b_da == 240); } many(100); TEST(0,0); CHECK(o.offer_b_da == 300);
    svc(0, 120); guest_b(); test_a(); for (int i = 0; i < 1100; i++) { SIX(); CHECK(o.relay_b && o.offer_b_da == 60); go(); }
    /* 몫이 12A보다 작으면 시험하는 동안만 쉬고 10초 뒤에 이어 간다. 여러 번 시험해도 길게 쉬지 않는다 */
    svc(0, 110); guest_b();
    for (int k = 0; k < 5; k++) {
        test_a(); for (int i = 1; i < 1200; i++) { SIX(); CHECK(!o.relay_b && o.lamp_b == 4 && o.lock_b); go(); }
        SIX(); go(); TEST(0,0); many(98); CHECK(!o.relay_b); many(2); CHECK(o.relay_b && o.offer_b_da == 110);
    }
    /* 우선이 걸린 옆 차는 6A를 뺀 나머지를 모두 받는다 */
    svc(0, 150); guest_b(); prio_b(); PRIO(0,1); test_a(); SIX(); CHECK(o.offer_b_da == 90);
    /* 두 시험을 함께: 12A면 둘 다, 모자라면 하던 쪽, 함께 누르면 A */
    svc(0, 120); in.test_btn_b = 1; test_a(); TEST(1,1);
    svc(0, 119); test_a(); in.test_btn_b = 1; go(); in.test_btn_b = 0; TEST(1,0);
    svc(0, 119); in.test_btn_b = 1; go(); in.test_btn_b = 0; TEST(0,1); test_a(); TEST(0,1);
}
static void test_svc_wait(void)
{
    /* 기다리던 신청은 시험과 정지 버튼 뒤에도 남는다 */
    svc(1, 300); tap(7); go(); press_a(); OUT(0,0,4); test_a(); in.car_a = 2; for (int i = 0; i < 700; i++) { SIX(); CHECK(o.lamp_a == 4); go(); }
    in.stop_btn_a = 1; go(); TEST(0,0); OUT(0,0,4); CHECK(o.user_a == 7); hold(20, 0); in.stop_btn_a = 0; go(); OUT(1,300,2); LOCKED(1,7);
    /* 기다리던 예약은 정지 버튼으로 한 번 건너뛴다 */
    svc(2, 300); NIGHT_A; in.clock_min = 1300; in.service_key = 0; go(); tap(7); go(); press_a(); in.service_key = 1; OUT(0,0,4); test_a(); SIX();
    in.stop_btn_a = 1; go(); in.stop_btn_a = 0; TEST(0,0); in.service_key = 0; go(); in.clock_min = 1380; hold(50, 0);
    in.clock_min = 360; go(); in.clock_min = 1380; go(); CHECK(o.relay_a);
    /* 정지하지 않으면 예약이 그대로이다. 시험 중에 시작 시각이 되면 끝난 뒤 시작한다 */
    svc(2, 300); NIGHT_A; in.clock_min = 1300; in.service_key = 0; go(); tap(7); go(); press_a(); in.service_key = 1; test_a(); in.clock_min = 1380; go(); for (int i = 2; i < 1200; i++) { SIX(); go(); } SIX(); go(); CHECK(o.relay_a && !o.test_on_a && o.offer_a_da == 300);
}
static void test_svc_charge(void)
{
    /* 카드 없이 시작한다. 정지 버튼은 누구나 듣고, 열쇠를 되돌리면 끝나며, 잠금이 풀린다 */
    svc(2, 300); press_a(); OUT(1,300,2); LOCKED(1,0); many(50); in.stop_btn_a = 1; go(); in.stop_btn_a = 0; OUT(0,0,1); LOCKED(0,0); hold(50, 0);
    press_a(); OUT(1,300,2); in.service_key = 0; go(); OUT(0,0,1); LOCKED(0,0); in.service_key = 1; hold(50, 0);
    svc(2, 300); in.service_key = 0; press_a(); OUT(0,0,1);
    /* 예약 시간 밖에도 된다. 그 뒤 예약은 남는다 */
    svc(2, 300); NIGHT_A; in.clock_min = 1300; go(); tap(7); in.service_key = 0; go(); press_a(); OUT(0,0,4); LOCKED(0,7);
    in.service_key = 1; go(); press_a(); OUT(1,300,2); in.service_key = 0; go(); OUT(0,0,4); LOCKED(0,7); in.clock_min = 1380; go(); OUT(1,300,2); LOCKED(1,7);
    /* 정비 충전 중에 시작 시각이 되었으면 열쇠를 되돌린 뒤 예약으로 이어 간다 */
    svc(2, 300); NIGHT_A; in.clock_min = 1300; go(); tap(7); in.service_key = 0; go(); press_a(); in.service_key = 1; go(); press_a(); in.clock_min = 1380; many(50); CHECK(o.relay_a);
    in.service_key = 0; many(3); CHECK(o.relay_a && o.user_a == 7 && o.lock_a); in.stop_btn_a = 1; many(5); CHECK(o.relay_a);
    /* 손님이 카드로 시작한 충전은 정비 모드여도 정지 버튼을 듣지 않는다 */
    svc(2, 300); tap(7); go(); press_a(); go(); in.stop_btn_a = 1; hold(20, 1); in.service_key = 0; hold(20, 1);
}
static void test_svc_reset(void)
{
    owned(); third(); idle(700); in.reset_btn = 1; idle(1); in.reset_btn = 0; CHECK(o.need_reset_a);     /* 열쇠 없이 */
    in.reset_btn = 1; idle(1); in.service_key = 1; idle(5); CHECK(o.need_reset_a);                       /* 누른 채 열쇠를 돌림 */
    in.reset_btn = 0; idle(1); test_a(); TEST(0,0);                                                      /* 리셋을 기다리면 시험하지 않는다 */
    in.reset_btn = 1; idle(1); CHECK(!o.need_reset_a && !o.fault_a); OUT(1,160,2);
    /* 시험 중에 난 고장도 센다 */
    svc(0, 300); in.car_a = 2; for (int k = 0; k < 3; k++) { test_a(); SIX(); leak(); TEST(0,0); many(700); } CHECK(o.need_reset_a);
}

int main(void)
{
    for (W = 0; W < 2; W++) {
        test_basic(); test_power_on_held(); test_stop(); test_wait(); test_pause(); test_over();
        test_home_offer(); test_home_rest(); test_low_limit(); test_rest_cancel(); test_sensor(); test_long_rest(); test_home_over();
        test_join(); test_share_low(); test_rest_both(); test_long_beside(); test_over_both(); test_stop_both(); test_refill();
        test_sched_basic(); test_sched_once(); test_sched_skip(); test_sched_release(); test_sched_both();
        test_card_start(); test_card_lock(); test_card_two(); test_card_claim(); test_card_sched();
        test_fault_basic(); test_fault_guard(); test_fault_reset(); test_owner_bar(); test_fault_two(); test_hot();
        test_sun_alone(); test_sun_budget(); test_sun_wait(); test_sun_sched(); test_sun_two(); test_sun_pair(); test_skip_held(); test_sun_expire(); test_sun_first();
        test_prio_split(); test_prio_limits(); test_prio_yield(); test_prio_join(); test_prio_on_off(); test_prio_sched(); test_prio_wait(); test_prio_reset();
        test_outage_basic(); test_outage_buttons(); test_outage_two(); test_outage_sched(); test_outage_sched_wait(); test_outage_fault(); test_outage_sun();
        test_svc_basic(); test_svc_beside(); test_svc_wait(); test_svc_charge(); test_svc_reset();
    }
    printf("%d checks, %d failures\n", checks, fails);
    return fails != 0;
}

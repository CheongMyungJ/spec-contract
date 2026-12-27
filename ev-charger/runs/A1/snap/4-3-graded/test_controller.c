/* gcc -std=c99 -Wall -Wextra -o test_controller test_controller.c controller.c && ./test_controller */
#include <stdio.h>
#include <stdlib.h>
#include "controller.h"

static int fails, checks;
static ctrl_out_t o;
static int hlimit = 1000, hload = 0;   /* 집 한도와 다른 전기 제품의 전류 */

static int side;   /* 한 대 시험을 A(0)와 B(1)에서 똑같이 돌린다. o는 시험하는 쪽을 A 자리에 둔다 */

static void step(int car, int start, int stop, int cable, int meas)
{
    ctrl_in_t in = { 0 };
    in.home_limit_da = hlimit; in.home_load_da = hload;
    in.cable_a_da = in.cable_b_da = 200;
    if (side == 0) {
        in.car_a = car; in.start_btn_a = start; in.stop_btn_a = stop;
        in.cable_a_da = cable; in.meas_a_da = meas;
    } else {
        in.car_b = car; in.start_btn_b = start; in.stop_btn_b = stop;
        in.cable_b_da = cable; in.meas_b_da = meas;
    }
    ctrl_step(&in, &o);
    if (side == 1) {
        ctrl_out_t t = { o.relay_b, o.offer_b_da, o.lamp_b, o.relay_a, o.offer_a_da, o.lamp_a };
        o = t;
    }
    if (o.relay_b || o.offer_b_da || o.lamp_b) { fails++; printf("idle side active\n"); }
}
static void expect(int line, int relay, int offer, int lamp)
{
    checks++;
    if (o.relay_a != relay || o.offer_a_da != offer || o.lamp_a != lamp) {
        fails++;
        printf("line %d: got %d/%d/%d want %d/%d/%d\n", line, (int)o.relay_a,
               (int)o.offer_a_da, (int)o.lamp_a, relay, offer, lamp);
    }
}
#define T(car, st, sp, cab, meas, r, of, l) \
    do { step(car, st, sp, cab, meas); expect(__LINE__, r, of, l); } while (0)

#define N(n, car, st, sp, cab, meas, r, of, l) \
    do { int n_; for (n_ = 0; n_ < (n); n_++) T(car, st, sp, cab, meas, r, of, l); } while (0)

static void begin(void) { ctrl_init(); T(0,0,0,200,0, 0,0,0); }
static void charge(void) { begin(); T(2,0,0,200,0, 0,0,1); T(2,1,0,200,0, 1,200,2); T(2,0,0,200,190, 1,200,2); }

static void single(void)
{
    int i;
    hlimit = 1000; hload = 0;
    /* 정상 충전, 완료, 완료 유지, 뽑기, 다음 차 */
    charge();
    T(3,0,0,200,0, 0,0,3); T(2,0,0,200,0, 0,0,3); T(1,0,0,200,0, 0,0,3);
    T(2,1,0,200,0, 1,200,2);
    T(0,0,0,200,0, 0,0,0); T(2,0,0,200,0, 0,0,1);
    /* 정지: 즉시, 떼어도 재시작 없음, 다시 누르면 시작 */
    charge();
    T(2,0,1,200,190, 0,0,1); T(2,0,0,200,0, 0,0,1); T(2,1,0,200,0, 1,200,2);
    /* 시작을 누른 채 정지 */
    T(2,1,1,200,0, 0,0,1); T(2,1,1,200,0, 0,0,1); T(2,1,0,200,0, 1,200,2);
    T(2,1,1,200,0, 0,0,1); T(2,1,0,200,0, 1,200,2); T(2,0,0,200,0, 1,200,2);
    /* 정지 중에 시작을 뗐거나, 정지로 멈춘 것이 아니면 정지를 떼도 시작하지 않음 */
    T(2,1,1,200,0, 0,0,1); T(2,0,1,200,0, 0,0,1); T(2,0,0,200,0, 0,0,1);
    T(2,1,1,200,0, 0,0,1); T(2,1,0,200,0, 0,0,1);
    /* 준비 안 된 차: 기다렸다 시작, 도중 준비 해제, 기다리는 중 정지 */
    begin();
    T(1,1,0,160,0, 0,0,4); T(1,0,0,160,0, 0,0,4); T(2,0,0,160,0, 1,160,2);
    /* 충전 중 요구를 거두면 바로 취소, 다시 눌러야 시작 */
    T(1,0,0,160,0, 0,0,1); T(2,0,0,160,0, 0,0,1); T(2,1,0,160,0, 1,160,2);
    T(2,0,0,50,0, 0,0,4); T(1,0,0,160,0, 0,0,1); T(2,0,0,160,0, 0,0,1);
    /* 기다리는 중 정지 */
    T(1,1,0,160,0, 0,0,4); T(1,0,1,160,0, 0,0,1); T(2,0,0,160,0, 0,0,1);
    /* 60초 안에 준비되면 충전, 넘으면 취소, 다시 누르면 새로 60초 */
    begin();
    T(1,1,0,160,0, 0,0,4);
    for (i = 0; i < 599; i++) T(1,0,0,160,0, 0,0,4);
    T(2,0,0,160,0, 1,160,2);
    begin();
    T(1,1,0,160,0, 0,0,4);
    for (i = 0; i < 599; i++) T(1,0,0,160,0, 0,0,4);
    for (i = 0; i < 50; i++) T(1,0,0,160,0, 0,0,1);
    T(2,0,0,160,0, 0,0,1); T(1,1,0,160,0, 0,0,4);
    for (i = 0; i < 599; i++) T(1,0,0,160,0, 0,0,4);
    T(2,0,0,160,0, 1,160,2);
    /* 꽂기 전부터, 전원 켜기 전부터 누르고 있던 버튼 */
    begin();
    T(0,1,0,200,0, 0,0,0); T(2,1,0,200,0, 0,0,1);
    ctrl_init(); T(2,1,0,200,0, 0,0,1); T(2,0,0,200,0, 0,0,1); T(2,1,0,200,0, 1,200,2);
    /* 케이블 한계 */
    T(2,0,0,60,0, 1,60,2); T(2,0,0,320,0, 1,320,2); T(2,0,0,400,0, 1,320,2);
    T(2,0,0,59,0, 0,0,4); T(2,0,0,130,0, 1,130,2);
    /* 과전류: 5초 넘게 이어지면 끊고 저절로 재시작하지 않음 */
    charge();
    for (i = 0; i < 50; i++) T(2,0,0,200,211, 1,200,2);
    T(2,0,0,200,210, 1,200,2);
    for (i = 0; i < 50; i++) T(2,0,0,200,211, 1,200,2);
    T(2,0,0,200,211, 0,0,1); T(2,0,0,200,0, 0,0,1); T(2,1,0,200,0, 1,200,2);
    charge();
    for (i = 0; i < 50; i++) T(2,0,0,320,331, 1,320,2);
    T(2,0,0,320,331, 0,0,1);
    /* 집 한도: 바로 줄이고 1초에 1A씩 올림, 6A 경계 */
    charge(); hlimit = 300;
    hload = 99;  T(2,0,0,200,200, 1,200,2);
    hload = 101; T(2,0,0,200,200, 1,199,2);
    hload = 240; T(2,0,0,200,199, 1,60,2);
    hload = 0;   for (i = 1; i <= 140; i++) T(2,0,0,200,60, 1,60 + i,2);
    N(20, 2,0,0,200,200, 1,200,2);
    begin(); hload = 100; T(2,1,0,320,0, 1,200,2);
    hload = 0; for (i = 1; i <= 100; i++) T(2,0,0,320,200, 1,200 + i,2);
    N(20, 2,0,0,320,300, 1,300,2);
    /* 쉬었다가 여유가 10초 이어지면 다시. 8초만 돌아오면 처음부터 다시 잰다 */
    hload = 241; N(2000, 2,0,0,320,0, 0,0,4);
    hload = 240; N(80, 2,0,0,320,0, 0,0,4);
    hload = 241; N(30, 2,0,0,320,0, 0,0,4);
    hload = 240; N(100, 2,0,0,320,0, 0,0,4); T(2,0,0,320,0, 1,60,2);
    /* 쉬는 중 정지, 다 참 */
    hload = 300; T(2,0,0,200,0, 0,0,4); T(2,0,1,200,0, 0,0,1);
    hload = 0; N(200, 2,0,0,200,0, 0,0,1); T(2,1,0,200,0, 1,200,2);
    begin(); T(2,1,0,200,0, 1,200,2);
    hload = 300; T(2,0,0,200,0, 0,0,4); T(3,0,0,200,0, 0,0,3); hload = 0; N(200, 2,0,0,200,0, 0,0,3);
    /* 쉬는 중 시작 버튼은 취소, 다시 누르면 새 요청 */
    T(2,1,0,200,0, 1,200,2); hload = 300; N(10, 2,0,0,200,0, 0,0,4);
    T(2,1,0,200,0, 0,0,1); hload = 0; N(200, 2,1,0,200,0, 0,0,1); T(2,0,0,200,0, 0,0,1);
    T(2,1,0,200,0, 1,200,2);
    /* 쉬는 중 요구를 거뒀다가 1분 넘어 다시 요구하면 이어 감 */
    begin(); T(2,1,0,200,0, 1,200,2); hload = 300; N(10, 2,0,0,200,0, 0,0,4);
    N(700, 1,0,0,200,0, 0,0,4); hload = 0; N(50, 1,0,0,200,0, 0,0,4);
    N(50, 2,0,0,200,0, 0,0,4); T(2,0,0,200,0, 1,200,2);
    T(1,0,0,200,0, 0,0,1); T(2,0,0,200,0, 0,0,1);
    /* 처음 시작할 때 여유가 없어도 같다 */
    begin(); hload = 300; T(2,1,0,200,0, 0,0,4); N(2000, 2,0,0,200,0, 0,0,4);
    hload = 200; N(100, 2,0,0,200,0, 0,0,4); T(2,0,0,200,0, 1,100,2);
    /* 1시간 안에 세 번째부터는 쉬기 시작한 때부터 5분 */
    begin(); hload = 0; T(2,1,0,200,0, 1,200,2);
    for (i = 0; i < 2; i++) {
        hload = 300; N(20, 2,0,0,200,0, 0,0,4);
        hload = 0; N(100, 2,0,0,200,0, 0,0,4); N(50, 2,0,0,200,0, 1,200,2);
    }
    hload = 300; N(20, 2,0,0,200,0, 0,0,4);
    hload = 0; N(2980, 2,0,0,200,0, 0,0,4); T(2,0,0,200,0, 1,200,2);
    /* 네 번째도 5분, 5분이 지나도 여유는 10초 이어져야 함 */
    hload = 300; N(2950, 2,0,0,200,0, 0,0,4);
    hload = 0; N(100, 2,0,0,200,0, 0,0,4); T(2,0,0,200,0, 1,200,2);
    /* 1시간이 지나면 다시 10초 */
    N(36000, 2,0,0,200,0, 1,200,2);
    hload = 300; N(20, 2,0,0,200,0, 0,0,4);
    hload = 0; N(100, 2,0,0,200,0, 0,0,4); T(2,0,0,200,0, 1,200,2);
    /* 센서 이상: 60초까지 마지막 정상값, 그 뒤 쉬고, 정상값이 돌아오면 이어 감 */
    begin(); hload = 200; T(2,1,0,200,0, 1,100,2);
    hload = 1200; N(600, 2,0,0,200,0, 1,100,2); N(300, 2,0,0,200,0, 0,0,4);
    hload = 200; T(2,0,0,200,0, 1,100,2);
    hload = -2147483647 - 1; T(2,0,0,200,0, 1,100,2); hload = 2147483647; T(2,0,0,200,0, 1,100,2);
    /* 이상한 채로는 새로 시작하지 않음 */
    T(2,0,1,200,0, 0,0,1); T(2,1,0,200,0, 0,0,4); hload = 200; T(2,0,0,200,0, 1,100,2);
    /* 집 한도가 10A보다 낮게 들어오면 20A로 봄 */
    begin(); hload = 0; hlimit = 300; T(2,1,0,320,0, 1,300,2);
    hlimit = 50; T(2,0,0,320,0, 1,200,2); hlimit = 0; T(2,0,0,320,0, 1,200,2);
    hlimit = 100; N(20, 2,0,0,320,0, 1,100,2);
    hlimit = 99; for (i = 1; i <= 100; i++) T(2,0,0,320,0, 1,100 + i,2);
    N(20, 2,0,0,320,0, 1,200,2);
    /* 줄였는데 차가 5초 넘게 안 따라오면 끊고 저절로 재시작하지 않음 */
    hlimit = 1000; hload = 0; charge(); hlimit = 300; hload = 200;
    for (i = 0; i < 50; i++) T(2,0,0,200,101, 1,100,2);
    T(2,0,0,200,101, 0,0,1); hload = 0; T(2,0,0,200,0, 0,0,1);
    /* 5초 안에 따라오면 계속 */
    T(2,1,0,200,0, 1,200,2); hload = 200;
    for (i = 0; i < 50; i++) T(2,0,0,200,200, 1,100,2);
    for (i = 0; i < 100; i++) T(2,0,0,200,100, 1,100,2);
    /* 다른 제품이 서서히 늘어 차가 3초씩 늦게 따라와도 끊지 않음 */
    hlimit = 400; hload = 80; begin(); T(2,1,0,320,0, 1,320,2);
    for (i = 1; i <= 260; i++) {
        hload = 80 + i;
        T(2,0,0,320, i < 30 ? 320 : 350 - i, 1,320 - i,2);
    }
    hlimit = 1000; hload = 0;
    /* 무작위 입력에서 항상 지켜야 할 것. 집 전류는 가끔만 바꿔 충전이 이어지게 한다. */
    {
        int good = 0, bad = 0, on = 0, prev = 0, prev_cab = 0, charged = 0;
        srand(1); ctrl_init();
        for (i = 0; i < 3000000; i++) {
            int car = rand()%300 ? 2 : rand()%4, stop = rand()%300 == 0;
            int cab = i % 1000 ? prev_cab : rand()%340, eff;
            if (rand()%200 == 0) hlimit = rand()%1001;
            if (rand()%100 == 0) hload = rand()%500 - 20;
            if (hload < 0) bad++; else { bad = 0; good = hload; }
            eff = (hlimit < 100 ? 200 : hlimit) - good;
            step(car, rand()%20 == 0, stop, cab, rand()%401);
            checks++; charged += o.relay_a;
            if (o.relay_a ? (stop || car != 2 || o.offer_a_da < 60 || o.offer_a_da > cab ||
                             o.offer_a_da > 320 || o.lamp_a != 2 || o.offer_a_da > eff ||
                             bad > 600 || (bad && !on) ||
                             (on && cab == prev_cab && o.offer_a_da > prev + 1))
                          : (o.offer_a_da != 0 || o.lamp_a == 2)) { fails++; printf("random %d\n", i); break; }
            on = o.relay_a; prev = o.offer_a_da; prev_cab = cab;
        }
        printf("random: charging %d of %d\n", charged, i);
    }
}

/* ---- 두 대 ---- */
static ctrl_in_t d;
/* n주기 동안 매번 A와 B의 전류, 표시등을 확인한다. 버튼은 첫 주기에만 눌린다. */
static void two(int line, int n, int oa, int la, int ob, int lb)
{
    int i;
    for (i = 0; i < n; i++) {
        ctrl_step(&d, &o);
        checks++;
        if (o.relay_a != (oa > 0) || o.offer_a_da != oa || o.lamp_a != la ||
            o.relay_b != (ob > 0) || o.offer_b_da != ob || o.lamp_b != lb) {
            fails++;
            printf("line %d+%d: got %d/%d %d/%d want %d/%d %d/%d\n", line, i, (int)o.offer_a_da,
                   (int)o.lamp_a, (int)o.offer_b_da, (int)o.lamp_b, oa, la, ob, lb);
            return;
        }
        d.start_btn_a = d.start_btn_b = d.stop_btn_a = d.stop_btn_b = 0;
    }
}
#define W(n, oa, la, ob, lb) two(__LINE__, n, oa, la, ob, lb)
static void two_begin(int limit, int load, int ca, int cb)
{
    ctrl_in_t z = { 0 };
    ctrl_init(); d = z;
    d.home_limit_da = limit; d.home_load_da = load; d.cable_a_da = ca; d.cable_b_da = cb;
    W(1, 0,0, 0,0);
    d.car_a = d.car_b = 2;
    W(1, 0,1, 0,1);
}

/* A, B 순서로 충전을 시작해 둘 다 share로 충전하는 상태까지 간다 */
static void both_on(int limit, int load, int alone, int share)
{
    two_begin(limit, load, 320, 320);
    d.start_btn_a = 1; W(5, alone,2, 0,1);
    d.start_btn_b = 1; W(10, share,2, 0,4); W(5, share,2, share,2);
}

static void pair(void)
{
    int i;
    /* 신고 1: 여유 10A면 5A씩 계속. 6A까지는 나눠 쓰고 그 밑이면 함께 쉼 */
    both_on(400, 0, 320, 200);
    d.home_load_da = 300; W(300, 50,2, 50,2);
    d.home_load_da = 340; W(300, 30,2, 30,2);
    d.home_load_da = 341; W(30, 0,4, 0,4);
    /* 신고 2 + 떠나면 1초에 1A씩 오름 */
    both_on(300, 0, 300, 150);
    d.home_load_da = 101; W(20, 99,2, 99,2);
    d.home_load_da = 0; for (i = 1; i <= 51; i++) W(1, 99+i,2, 99+i,2);
    d.stop_btn_b = 1; for (i = 1; i <= 150; i++) W(1, 150+i,2, 0,1);
    W(20, 300,2, 0,1);
    /* 줄일 것이 없으면 바로 붙고, 올리는 도중이라도 전류는 같다 */
    d.home_load_da = 200; W(5, 100,2, 0,1); d.home_load_da = 0; W(1, 101,2, 0,1);
    d.start_btn_b = 1; W(1, 102,2, 102,2); W(1, 103,2, 103,2);
    d.car_a = 3; W(1, 0,3, 104,2);
    /* 붙기 직전에 취소하면 남은 차는 다시 오름, 먼저 차가 떠나면 바로 시작 */
    two_begin(300, 0, 320, 320); d.start_btn_b = 1; W(5, 0,1, 300,2);
    d.start_btn_a = 1; W(5, 0,4, 150,2); d.stop_btn_a = 1; W(1, 0,1, 151,2);
    d.start_btn_a = 1; W(3, 0,4, 150,2); d.car_b = 0; W(5, 300,2, 0,0);
    /* 케이블은 작은 쪽. 작은 쪽이 떠나면 천천히 오름 */
    two_begin(1000, 0, 320, 160);
    d.start_btn_a = 1; W(5, 320,2, 0,1); d.start_btn_b = 1; W(10, 160,2, 0,4); W(5, 160,2, 160,2);
    d.car_b = 0; for (i = 1; i <= 160; i++) W(1, 160+i,2, 0,0);
    W(20, 320,2, 0,0);
    /* 신고 3: B, A 순서로 시작했어도 A 먼저, 10초 뒤 B */
    two_begin(300, 0, 320, 320);
    d.start_btn_b = 1; W(5, 0,1, 300,2); d.start_btn_a = 1; W(10, 0,4, 150,2); W(5, 150,2, 150,2);
    d.home_load_da = 250; W(50, 0,4, 0,4);
    d.home_load_da = 0; W(100, 0,4, 0,4); W(90, 300,2, 0,4); W(10, 150,2, 0,4); W(20, 150,2, 150,2);
    /* B를 기다리는 동안 다시 모자라면 처음부터, 취소도 됨 */
    d.home_load_da = 250; W(50, 0,4, 0,4); d.home_load_da = 0; W(100, 0,4, 0,4); W(50, 300,2, 0,4);
    d.home_load_da = 250; W(3000, 0,4, 0,4); d.home_load_da = 0; W(100, 0,4, 0,4); W(50, 300,2, 0,4);
    d.start_btn_b = 1; W(200, 300,2, 0,1);
    /* A만 5분을 채워야 해도 새로 온 차는 함께 기다림 */
    d.home_load_da = 250; W(10, 0,4, 0,1); d.home_load_da = 0; d.start_btn_b = 1; W(2989, 0,4, 0,4);
    W(1, 0,4, 0,4); W(90, 300,2, 0,4); W(10, 150,2, 0,4); W(5, 150,2, 150,2);
    /* 신고 4: 같은 순간에 누르면 A 바로, B는 30초 뒤 */
    two_begin(300, 0, 320, 320);
    d.start_btn_a = d.start_btn_b = 1; W(290, 300,2, 0,4); W(10, 150,2, 0,4); W(20, 150,2, 150,2);
    /* 그 사이 A가 멈추면 B가 바로 */
    two_begin(300, 0, 320, 320);
    d.start_btn_a = d.start_btn_b = 1; W(50, 300,2, 0,4); d.stop_btn_a = 1; W(5, 0,1, 300,2);
    /* 신고 5: 옆 차 몫까지 쓰면 그 차만 바로. A의 측정값과 무관 */
    both_on(400, 0, 320, 200);
    d.meas_a_da = d.meas_b_da = 200; W(100, 200,2, 200,2);
    d.meas_b_da = 250; W(1, 200,2, 0,1); for (i = 1; i <= 50; i++) W(1, 200+i,2, 0,1);
    both_on(400, 0, 320, 200);
    /* 막 줄인 차가 늦게 따라오는 것은 줄인 때부터 5초까지 (이미 15주기 지남) */
    d.meas_a_da = 250; W(34, 200,2, 200,2); W(1, 0,1, 200,2);
    both_on(400, 0, 320, 200);
    d.meas_a_da = 250; W(30, 200,2, 200,2); d.meas_a_da = 200; W(60, 200,2, 200,2);
    /* 집 여유가 넉넉하면 5초 */
    two_begin(1000, 0, 320, 320); d.start_btn_a = 1; W(5, 320,2, 0,1); d.start_btn_b = 1; W(5, 320,2, 320,2);
    d.meas_b_da = 331; W(50, 320,2, 320,2); W(5, 320,2, 0,1);
    /* 신고 6: 다 찼던 차는 10분 뒤 끼어듦. 옆 차가 없으면 바로 */
    for (side = 0; side < 2; side++) {
        two_begin(300, 0, 320, 320);
        d.start_btn_a = 1; W(5, 300,2, 0,1); d.start_btn_b = 1; W(10, 150,2, 0,4); W(5, 150,2, 150,2);
        if (side == 0) {
            d.car_a = 3; for (i = 1; i <= 150; i++) W(1, 0,3, 150+i,2);
            d.car_a = 2; W(50, 0,3, 300,2);
            d.start_btn_a = 1; W(5990, 0,4, 300,2); W(10, 0,4, 150,2); W(20, 150,2, 150,2);
            /* 끼어든 뒤 멈췄다 다시 누르면 평소대로 */
            d.stop_btn_a = 1; W(1, 0,1, 151,2); d.start_btn_a = 1; W(10, 0,4, 150,2); W(1, 150,2, 150,2);
            /* 기다리는 중 멈췄다 눌러도 10분, B가 쉬었다 이어 가도 순서는 그대로 */
            d.car_a = 3; for (i = 1; i <= 150; i++) W(1, 0,3, 150+i,2);
            d.car_a = 2; d.start_btn_a = 1; W(100, 0,4, 300,2); d.stop_btn_a = 1; W(1, 0,1, 300,2);
            d.start_btn_a = 1; W(100, 0,4, 300,2);
            d.home_load_da = 250; W(50, 0,4, 0,4); d.home_load_da = 0; W(100, 0,4, 0,4);
            W(1000, 0,4, 300,2); d.car_b = 3; W(5, 300,2, 0,3);
        } else {
            d.car_b = 3; for (i = 1; i <= 150; i++) W(1, 150+i,2, 0,3);
            d.car_b = 2; d.start_btn_b = 1; W(5990, 300,2, 0,4); W(10, 150,2, 0,4); W(5, 150,2, 150,2);
            /* 새로 꽂은 차는 기다리지 않음 */
            d.car_b = 3; for (i = 1; i <= 150; i++) W(1, 150+i,2, 0,3);
            d.car_b = 0; W(1, 300,2, 0,0); d.car_b = 2; d.start_btn_b = 1; W(10, 150,2, 0,4); W(1, 150,2, 150,2);
            /* 둘 다 찼다가 같이 누르면 신고 4와 같다 */
            d.car_a = d.car_b = 3; W(5, 0,3, 0,3); d.car_a = d.car_b = 2; d.start_btn_a = d.start_btn_b = 1;
            W(290, 300,2, 0,4); W(10, 150,2, 0,4); W(5, 150,2, 150,2);
        }
    }
    /* 쉬는 동안 요구를 거둔 차가, 옆 차가 충전 중일 때 돌아오면 1초 뒤 함께 */
    two_begin(300, 0, 320, 320);
    d.start_btn_a = 1; W(5, 300,2, 0,1); d.home_load_da = 280; W(5, 0,4, 0,1);
    d.car_a = 1; W(5, 0,4, 0,1); d.home_load_da = 0; W(5, 0,4, 0,1);
    d.start_btn_b = 1; W(5, 0,4, 300,2); d.car_a = 2; W(10, 0,4, 150,2); W(5, 150,2, 150,2);
    /* 준비 안 된 차는 옆 차의 몫을 줄이지 않는다 */
    two_begin(300, 0, 320, 320); d.car_b = 1;
    d.start_btn_a = d.start_btn_b = 1; W(20, 300,2, 0,4); d.car_b = 2; W(10, 150,2, 0,4); W(5, 150,2, 150,2);
    /* 센서 이상: 함께 60초, 그 뒤 함께 쉬고 A부터 이어 감 */
    d.home_load_da = 1200; W(600, 150,2, 150,2); W(50, 0,4, 0,4);
    d.home_load_da = 0; W(90, 300,2, 0,4); W(10, 150,2, 0,4); W(5, 150,2, 150,2);
    /* 1A 안쪽으로 넘는 것은 전처럼 5초 */
    d.meas_a_da = 155; d.meas_b_da = 145; W(200, 150,2, 150,2);
    d.meas_b_da = 150; W(50, 150,2, 150,2); W(1, 0,1, 150,2);
    both_on(300, 0, 300, 150); W(60, 150,2, 150,2);
    d.meas_a_da = d.meas_b_da = 151; W(50, 150,2, 150,2); W(1, 0,1, 0,1);

    /* 무작위: 합은 집 여유 이하, 둘 다 켜지면 같은 전류, 동시에 붙지 않음,
     * 붙기 1초 전부터 옆 차는 줄어 있음 */
    {
        int good = 0, bad = 0, both = 0, pon = 0, joins = 0, one = 0, peff = 0, prev[2] = {0,0};
        srand(2); two_begin(300, 0, 320, 160);
        for (i = 0; i < 3000000; i++) {
            int eff, fail = 0, k;
            if (rand()%500 == 0) d.car_a = rand()%4 ? 2 : rand()%4;
            if (rand()%500 == 0) d.car_b = rand()%4 ? 2 : rand()%4;
            if (d.car_a == 0) d.cable_a_da = 60 + rand()%261;
            if (d.car_b == 0) d.cable_b_da = 60 + rand()%261;
            d.start_btn_a = rand()%300 == 0; d.start_btn_b = rand()%300 == 0;
            d.stop_btn_a = rand()%2000 == 0; d.stop_btn_b = rand()%2000 == 0;
            if (rand()%1000 == 0) d.home_limit_da = rand()%1001;
            if (rand()%300 == 0) d.home_load_da = rand()%400 - 20;
            d.meas_a_da = prev[0]; d.meas_b_da = prev[1];
            if (d.home_load_da < 0) bad++; else { bad = 0; good = d.home_load_da; }
            eff = (d.home_limit_da < 100 ? 200 : d.home_limit_da) - good;
            ctrl_step(&d, &o); checks++;
            for (k = 0; k < 2; k++) {
                int r = k ? o.relay_b : o.relay_a, of = k ? o.offer_b_da : o.offer_a_da;
                int cab = k ? d.cable_b_da : d.cable_a_da;
                if (r ? (of < 30 || of > cab || (k ? d.car_b : d.car_a) != 2 ||
                         (k ? d.stop_btn_b : d.stop_btn_a) || (prev[k] && of > prev[k] + 1))
                      : of != 0) fail = 1;
            }
            if (o.offer_a_da + o.offer_b_da > eff && (o.relay_a || o.relay_b)) fail = 2;
            if (o.relay_a && o.relay_b && o.offer_a_da != o.offer_b_da) fail = 3;
            if (o.relay_a && o.relay_b && !prev[0] && !prev[1]) fail = 4;
            if (o.relay_a && o.relay_b && (!prev[0] || !prev[1])) {
                joins++;
                if (eff == peff && (prev[0] ? prev[0] : prev[1]) > o.offer_a_da) fail = 6;
            }
            if ((o.relay_a && o.lamp_a != 2) || (o.relay_b && o.lamp_b != 2)) fail = 7;
            one = o.relay_a != o.relay_b && o.lamp_a != 1 && o.lamp_b != 1 &&
                  d.car_a == 2 && d.car_b == 2 ? one + 1 : 0;
            if (one > 6000) fail = 8;   /* 한쪽만 기다리는 것은 길어야 10분 */
            if ((o.relay_a || o.relay_b) && (bad > 600 || (bad && !pon))) fail = 5;
            if (fail) { fails++; printf("pair random %d: %d\n", i, fail); break; }
            both += o.relay_a && o.relay_b;
            peff = eff; pon = o.relay_a || o.relay_b; prev[0] = o.offer_a_da; prev[1] = o.offer_b_da;
        }
        printf("pair random: both charging %d of %d, %d joins\n", both, i, joins);
    }
}

/* ---- 예약 ---- */
static void sched(int which, int on, int s, int e)
{
    if (which == 0) { d.sched_on_a = on; d.sched_start_a_min = s; d.sched_end_a_min = e; }
    else            { d.sched_on_b = on; d.sched_start_b_min = s; d.sched_end_b_min = e; }
}
/* A만 23:00~06:00 예약, 22:59, 차 A는 car. B 자리는 비어 있음 */
static void night(int car)
{
    two_begin(300, 0, 320, 320);
    d.car_b = 0; d.car_a = car; sched(0, 1, 1380, 360); d.clock_min = 1379;
    W(5, 0,4, 0,0);
}
static void schedule(void)
{
    int i;
    /* 시작, 자정 넘김, 끝, 다음 날 다시 */
    night(2);
    d.clock_min = 1380; W(5, 300,2, 0,0); d.clock_min = 1439; W(5, 300,2, 0,0);
    d.clock_min = 0; W(5, 300,2, 0,0); d.clock_min = 359; W(5, 300,2, 0,0);
    d.clock_min = 360; W(700, 0,4, 0,0);
    d.start_btn_a = 1; W(700, 0,4, 0,0);     /* 시간 밖 버튼은 듣지 않음 */
    d.clock_min = 1380; W(5, 300,2, 0,0);
    /* 시간 안 정지는 그 밤 동안 유효, 버튼으로는 다시 시작, 끝 시각에 끝, 다음 날은 다시 예약대로 */
    d.stop_btn_a = 1; W(9000, 0,1, 0,0); d.clock_min = 100; d.start_btn_a = 1; W(5, 300,2, 0,0);
    d.stop_btn_a = 1; W(5, 0,1, 0,0);
    d.clock_min = 360; W(5, 0,4, 0,0); d.clock_min = 1380; W(5, 300,2, 0,0);
    /* 충전 중 요구를 거두면 버튼을 눌러야 */
    d.car_a = 1; W(5, 0,1, 0,0); d.car_a = 2; W(700, 0,1, 0,0); d.start_btn_a = 1; W(5, 300,2, 0,0);
    /* 다 차면 완료, 그 밤에는 저절로 다시 안 함, 다음 날에는 함 */
    d.car_a = 3; W(5, 0,3, 0,0); d.car_a = 2; W(700, 0,3, 0,0); d.clock_min = 360; W(5, 0,3, 0,0);
    d.clock_min = 1380; W(5, 300,2, 0,0);
    /* 다른 차로 바꿔 꽂으면 시간 안이면 바로 */
    d.car_a = 0; W(5, 0,0, 0,0); d.car_a = 2; W(5, 300,2, 0,0);
    /* 과전류로 끊으면 그 밤에는 다시 안 함 */
    d.meas_a_da = 320; W(50, 300,2, 0,0); W(1, 0,1, 0,0); d.meas_a_da = 0; W(700, 0,1, 0,0);
    /* 늦게 준비된 차도 충전. 버튼을 더 눌러도 같음 */
    night(1); d.clock_min = 1380; W(3000, 0,4, 0,0); d.start_btn_a = 1; W(2000, 0,4, 0,0);
    d.car_a = 2; W(5, 300,2, 0,0);
    /* 직접 다시 건 요청은 60초 뒤 취소 */
    night(1); d.clock_min = 1380; W(5, 0,4, 0,0); d.stop_btn_a = 1; W(5, 0,1, 0,0);
    d.start_btn_a = 1; W(600, 0,4, 0,0); W(5, 0,1, 0,0);
    /* 시작 때 이미 찬 차가 나중에 요구 */
    night(2); d.car_a = 3; d.clock_min = 1380; W(50, 0,3, 0,0); d.car_a = 2; W(5, 300,2, 0,0);
    /* 시작 순간에 버튼도 누름, 정지도 누름 */
    night(2); d.clock_min = 1380; d.start_btn_a = 1; W(5, 300,2, 0,0);
    night(2); d.clock_min = 1380; d.stop_btn_a = 1; W(700, 0,1, 0,0);
    /* 집 여유 부족: 쉬었다 10초 뒤, 쉬는 중 끝나면 끝. 쉬는 중 누르면 취소 */
    night(2); d.home_load_da = 300; d.clock_min = 1380; W(700, 0,4, 0,0);
    d.home_load_da = 0; W(100, 0,4, 0,0); W(5, 300,2, 0,0);
    d.home_load_da = 300; W(5, 0,4, 0,0); d.clock_min = 360; W(5, 0,4, 0,0);
    d.home_load_da = 0; W(300, 0,4, 0,0);
    d.home_load_da = 300; d.clock_min = 1380; W(5, 0,4, 0,0); d.start_btn_a = 1; W(5, 0,1, 0,0);
    d.home_load_da = 0; W(300, 0,1, 0,0);
    /* 켜고 끄기: 시간 밖에 켜면 바로 끊음, 끄면 평소대로 */
    two_begin(300, 0, 320, 320); d.clock_min = 720; d.start_btn_a = 1; W(5, 300,2, 0,1);
    sched(0, 1, 1380, 360); W(5, 0,4, 0,1); sched(0, 0, 1380, 360); W(5, 300,2, 0,1);
    d.stop_btn_a = 1; W(5, 0,1, 0,1);
    d.clock_min = 1400; W(5, 0,1, 0,1); sched(0, 1, 1380, 360); W(5, 300,2, 0,1);
    sched(0, 0, 1380, 360); d.clock_min = 720; W(5, 300,2, 0,1);
    /* 같은 날 예약, 시작=끝, 이상한 시각 */
    two_begin(300, 0, 320, 320); d.car_b = 0; sched(0, 1, 600, 601);
    d.clock_min = 599; W(5, 0,4, 0,0); d.clock_min = 600; W(5, 300,2, 0,0); d.clock_min = 601; W(5, 0,4, 0,0);
    sched(0, 1, 601, 601); d.start_btn_a = 1; W(5, 0,1, 0,0);
    sched(0, 1, 1380, 360); d.clock_min = 1440; W(5, 0,4, 0,0); d.clock_min = -1; W(5, 0,4, 0,0);
    sched(0, 1, -5, 360); d.clock_min = 10; W(5, 0,1, 0,0);
    /* 시간 안에 전원이 들어오면 충전 */
    ctrl_init(); sched(0, 1, 1380, 360); W(5, 300,2, 0,0);
    /* 두 대: 같은 시각이면 A 먼저 30초 뒤 B. 한쪽이 끝나면 옆 차는 천천히 오름 */
    two_begin(300, 0, 320, 320); d.clock_min = 1379; sched(0, 1, 1380, 360); sched(1, 1, 1380, 300);
    W(5, 0,4, 0,4); d.clock_min = 1380; W(290, 300,2, 0,4); W(10, 150,2, 0,4); W(5, 150,2, 150,2);
    d.clock_min = 300; for (i = 1; i <= 150; i++) W(1, 150+i,2, 0,4);
    d.clock_min = 360; W(5, 0,4, 0,4);
    /* 충전 중인 A에 예약한 B가 끼어듦. 버튼으로 건 A는 예약 시각과 무관 */
    two_begin(300, 0, 320, 320); d.clock_min = 1379; sched(1, 1, 1380, 360);
    d.start_btn_a = 1; W(5, 300,2, 0,4); d.clock_min = 1380; W(10, 150,2, 0,4); W(5, 150,2, 150,2);
    d.clock_min = 360; W(1, 151,2, 0,4);
    /* 다 찼던 차는 예약이라도 충전 중인 옆 차를 10분 기다림 */
    d.car_b = 3; W(1, 152,2, 0,3); d.car_b = 2; for (i = 153; i <= 300; i++) W(1, i,2, 0,3);
    d.clock_min = 1380; W(5990, 300,2, 0,4); W(10, 150,2, 0,4); W(5, 150,2, 150,2);

    /* 신고 4-1: 기다리는 중 정지는 다음 예약 시간만 건너뜀. 시간 안에서도 버튼은 들음 */
    night(2); d.clock_min = 720; W(5, 0,4, 0,0); d.stop_btn_a = 1; W(5, 0,4, 0,0);
    d.clock_min = 1380; W(9000, 0,1, 0,0); d.clock_min = 0; W(5, 0,1, 0,0);
    d.clock_min = 360; W(5, 0,4, 0,0); d.clock_min = 1380; W(5, 300,2, 0,0);
    night(2); d.stop_btn_a = 1; W(5, 0,4, 0,0); d.clock_min = 1380; W(5, 0,1, 0,0);
    d.start_btn_a = 1; W(5, 300,2, 0,0);
    /* 건너뛰기로 한 뒤 차를 바꾸거나 예약을 껐다 켜면 새로 */
    night(2); d.stop_btn_a = 1; W(5, 0,4, 0,0); d.car_a = 0; W(5, 0,0, 0,0); d.car_a = 2; W(5, 0,4, 0,0);
    d.clock_min = 1380; W(5, 300,2, 0,0);
    night(2); d.stop_btn_a = 1; W(5, 0,4, 0,0); sched(0, 0, 1380, 360); W(50, 0,1, 0,0);
    sched(0, 1, 1380, 360); W(5, 0,4, 0,0); d.clock_min = 1380; W(5, 300,2, 0,0);
    /* 시간 안에서 누른 정지를 끝 시각 넘겨 누르고 있어도 다음 밤은 그대로 */
    d.stop_btn_a = 1; W(1, 0,1, 0,0); d.stop_btn_a = 1; d.clock_min = 360; W(1, 0,4, 0,0);
    d.stop_btn_a = 1; W(5, 0,4, 0,0); d.clock_min = 1380; W(5, 300,2, 0,0);
    /* 버튼으로 충전하던 중 시간 밖에 예약을 켜도 그 밤 예약은 유효 */
    two_begin(300, 0, 320, 320); d.clock_min = 720; d.start_btn_a = 1; W(5, 300,2, 0,1);
    sched(0, 1, 1380, 360); W(5, 0,4, 0,1); d.clock_min = 1380; W(5, 300,2, 0,1);
    /* 신고 4-2: 기다리던 차의 예약을 끄면 바로. 준비 안 된 차는 60초까지, 다 찬 차는 그대로 */
    night(2); d.clock_min = 720; W(5, 0,4, 0,0); sched(0, 0, 1380, 360); W(50, 300,2, 0,0);
    night(1); sched(0, 0, 1380, 360); W(100, 0,4, 0,0); d.car_a = 2; W(5, 300,2, 0,0);
    night(1); sched(0, 0, 1380, 360); W(599, 0,4, 0,0); W(5, 0,1, 0,0);
    night(2); d.car_a = 3; W(5, 0,3, 0,0); d.car_a = 2; W(5, 0,3, 0,0); sched(0, 0, 1380, 360); W(50, 0,3, 0,0);
    night(2); d.car_a = 0; W(5, 0,0, 0,0); sched(0, 0, 1380, 360); W(5, 0,0, 0,0); d.car_a = 2; W(50, 0,1, 0,0);
    /* B도 같음 */
    two_begin(300, 0, 320, 320); d.clock_min = 720; sched(1, 1, 1380, 360); W(5, 0,1, 0,4);
    sched(1, 0, 1380, 360); W(5, 0,1, 300,2); sched(1, 1, 1380, 360); W(5, 0,1, 0,4);
    d.stop_btn_b = 1; W(5, 0,1, 0,4); d.clock_min = 1380; W(700, 0,1, 0,1);
    d.clock_min = 360; W(5, 0,1, 0,4); d.clock_min = 1380; W(5, 0,1, 300,2);

    /* 무작위(1분을 1초로 줄임): 시간 밖에는 절대 안 되고, 시간 안에서 정지, 취소, 차 변화 없이
     * 여유가 있으면 늦어도 10분 안에 한 번은 충전 */
    {
        int k, was[2] = {0,0}, n[2] = {0,0}, had[2] = {0,0}, ok[2] = {0,0}, okd = 0;
        srand(3); two_begin(400, 0, 320, 320);
        for (i = 0; i < 3000000; i++) {
            int fail = 0;
            if (i % 10 == 0) d.clock_min = (d.clock_min + 1) % 1440;
            if (rand()%3000 == 0) sched(0, rand()%4 != 0, rand()%1440, rand()%1440);
            if (rand()%3000 == 0) sched(1, rand()%4 != 0, rand()%1440, rand()%1440);
            if (rand()%2000 == 0) d.car_a = rand()%4;
            if (rand()%2000 == 0) d.car_b = rand()%4;
            if (rand()%5000 == 0) d.home_load_da = rand()%2 ? 0 : rand()%400;
            d.start_btn_a = rand()%3000 == 0; d.start_btn_b = rand()%3000 == 0;
            d.stop_btn_a = rand()%9000 == 0; d.stop_btn_b = rand()%9000 == 0;
            ctrl_step(&d, &o); checks++;
            for (k = 0; k < 2; k++) {
                int on = k ? d.sched_on_b : d.sched_on_a, s = k ? d.sched_start_b_min : d.sched_start_a_min;
                int e = k ? d.sched_end_b_min : d.sched_end_a_min, r = k ? o.relay_b : o.relay_a;
                int car = k ? d.car_b : d.car_a, oth = k ? o.relay_a : o.relay_b;
                int open = on && (d.clock_min - s + 1440) % 1440 < (e - s + 1440) % 1440;
                if (on && !open && r) fail = 1;
                if (!on || (was[k] && !open) || car == 0) had[k] = 0;
                was[k] = open;
                if ((k ? d.stop_btn_b : d.stop_btn_a) && on) had[k] = 1;
                if (open && ((k ? d.start_btn_b : d.start_btn_a) || r)) had[k] = 1;
                ok[k] = open && !had[k] && car == 2 && !oth && d.home_load_da <= 340;
                n[k] = ok[k] ? n[k] + 1 : 0;
                if (n[k] > 6000) fail = 2;
                if (n[k] > okd) okd = n[k];
            }
            if (fail) { fails++; printf("sched random %d: %d\n", i, fail); break; }
        }
        printf("sched random: longest wait %d ticks\n", okd);
    }
}

int main(void)
{
    for (side = 0; side < 2; side++)
        single();
    pair();
    schedule();
    printf("%d checks, %d failures\n", checks, fails);
    return fails != 0;
}

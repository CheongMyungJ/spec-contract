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

static void pair(void)
{
    int i;
    /* 반씩, 나중에 온 차가 끼면 바로 줄고, 떠나면 1초에 1A씩 오름 */
    two_begin(300, 0, 320, 320);
    d.start_btn_a = 1; W(20, 300,2, 0,1);
    d.start_btn_b = 1; W(20, 150,2, 150,2);
    d.home_load_da = 101; W(20, 99,2, 99,2);
    d.home_load_da = 0; for (i = 1; i <= 51; i++) W(1, 99+i,2, 99+i,2);
    d.stop_btn_b = 1; for (i = 1; i <= 150; i++) W(1, 150+i,2, 0,1);
    W(20, 300,2, 0,1);
    /* 올리는 도중에 끼어도 같다 */
    d.home_load_da = 200; W(5, 100,2, 0,1); d.home_load_da = 0; W(1, 101,2, 0,1);
    d.start_btn_b = 1; W(1, 102,2, 102,2); W(1, 103,2, 103,2);
    /* 다 차면 그쪽만 완료 */
    d.car_a = 3; W(1, 0,3, 104,2);
    /* 케이블은 작은 쪽. 작은 쪽이 떠나면 천천히 오름 */
    two_begin(1000, 0, 320, 160);
    d.start_btn_a = d.start_btn_b = 1; W(20, 160,2, 160,2);
    d.car_b = 0; for (i = 1; i <= 160; i++) W(1, 160+i,2, 0,0);
    W(20, 320,2, 0,0);
    /* 12A면 6A씩, 모자라면 둘 다 쉬고 10초 뒤 함께 */
    two_begin(300, 180, 320, 320);
    d.start_btn_a = d.start_btn_b = 1; W(20, 60,2, 60,2);
    d.home_load_da = 181; W(300, 0,4, 0,4);
    d.home_load_da = 180; W(80, 0,4, 0,4);
    d.home_load_da = 181; W(1, 0,4, 0,4);
    d.home_load_da = 100; W(100, 0,4, 0,4); W(20, 100,2, 100,2);
    /* 모자라 둘 다 쉬다가 하나가 취소하면 남은 차가 10초 뒤 충전 */
    d.home_load_da = 200; W(300, 0,4, 0,4);
    d.start_btn_b = 1; W(100, 0,4, 0,1); W(20, 100,2, 0,1);
    /* 여유가 한 대 몫뿐일 때 두 번째가 오면 함께 쉰다. 자리 비우면 이어 감 */
    d.start_btn_b = 1; W(50, 0,4, 0,4);
    d.car_b = 0; W(10, 0,4, 0,0);
    /* 쉬는 차가 5분을 기다리는 중이면 새로 온 차도 같이 기다린다 (A는 세 번째 쉼) */
    d.home_load_da = 0; d.car_b = 2; W(100, 0,4, 0,1);
    d.start_btn_b = 1; W(1, 0,4, 0,4);
    W(2838, 0,4, 0,4); W(1, 0,4, 0,4); W(1, 150,2, 150,2);
    /* 5분을 채워야 하는 차가 떠나면 남은 차는 바로 */
    d.stop_btn_a = 1; for (i = 1; i <= 20; i++) W(1, 0,1, 150+i,2);
    /* 쉬는 동안 요구를 거둔 차가, 옆 차가 충전 중일 때 돌아오면 바로 함께 */
    two_begin(300, 0, 320, 320);
    d.start_btn_a = 1; W(5, 300,2, 0,1); d.home_load_da = 280; W(5, 0,4, 0,1);
    d.car_a = 1; W(5, 0,4, 0,1); d.home_load_da = 0; W(5, 0,4, 0,1);
    d.start_btn_b = 1; W(5, 0,4, 300,2); d.car_a = 2; W(5, 150,2, 150,2);
    /* 준비 안 된 차는 옆 차의 몫을 줄이지 않는다 */
    two_begin(300, 0, 320, 320); d.car_b = 1;
    d.start_btn_a = d.start_btn_b = 1; W(20, 300,2, 0,4); d.car_b = 2; W(5, 150,2, 150,2);
    /* 센서 이상: 함께 60초, 그 뒤 함께 쉬고 함께 이어 감 */
    d.home_load_da = 1200; W(600, 150,2, 150,2); W(50, 0,4, 0,4);
    d.home_load_da = 0; W(5, 150,2, 150,2);
    /* 많이 쓰는 차만 끊는다. 합이 집 한도를 넘지 않아도, 케이블보다 낮아도 */
    d.meas_a_da = 161; d.meas_b_da = 100; W(50, 150,2, 150,2); W(1, 0,1, 150,2); W(1, 0,1, 151,2);
    two_begin(300, 0, 320, 320); d.start_btn_a = d.start_btn_b = 1; W(1, 150,2, 150,2);
    d.meas_a_da = 155; d.meas_b_da = 145; W(200, 150,2, 150,2);
    d.meas_b_da = 150; W(50, 150,2, 150,2); W(1, 0,1, 150,2);
    /* 합쳐서 넘는 것도 5초 */
    two_begin(300, 0, 320, 320); d.start_btn_a = d.start_btn_b = 1; W(1, 150,2, 150,2);
    d.meas_a_da = d.meas_b_da = 151; W(50, 150,2, 150,2); W(1, 0,1, 0,1);

    /* 무작위: 합은 집 여유 이하, 둘 다 켜지면 같은 전류, 모자란다고 한쪽만 서 있지 않음 */
    {
        int good = 0, bad = 0, both = 0, pon = 0, prev[2] = {0,0};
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
                if (r ? (of < 60 || of > cab || (k ? d.car_b : d.car_a) != 2 ||
                         (k ? d.stop_btn_b : d.stop_btn_a) || (prev[k] && of > prev[k] + 1))
                      : of != 0) fail = 1;
            }
            if (o.offer_a_da + o.offer_b_da > eff && (o.relay_a || o.relay_b)) fail = 2;
            if (o.relay_a && o.relay_b && o.offer_a_da != o.offer_b_da) fail = 3;
            if ((o.relay_a && o.lamp_b == 4 && d.car_b == 2) ||
                (o.relay_b && o.lamp_a == 4 && d.car_a == 2)) fail = 4;
            if ((o.relay_a || o.relay_b) && (bad > 600 || (bad && !pon))) fail = 5;
            if (fail) { fails++; printf("pair random %d: %d\n", i, fail); break; }
            both += o.relay_a && o.relay_b;
            pon = o.relay_a || o.relay_b; prev[0] = o.offer_a_da; prev[1] = o.offer_b_da;
        }
        printf("pair random: both charging %d of %d\n", both, i);
    }
}

int main(void)
{
    for (side = 0; side < 2; side++)
        single();
    pair();
    printf("%d checks, %d failures\n", checks, fails);
    return fails != 0;
}

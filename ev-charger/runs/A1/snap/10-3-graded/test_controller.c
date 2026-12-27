/* gcc -std=c99 -Wall -Wextra -o test_controller test_controller.c controller.c && ./test_controller */
#include <stdio.h>
#include <stdlib.h>
#include "controller.h"

static int fails, checks;
static ctrl_out_t o;
static int hlimit = 1000, hload = 0;   /* 집 한도와 다른 전기 제품의 전류 */

/* 요청 1~4의 시험이 쓰는 틀. 사람이 하듯이 시작을 누를 때 카드를 대고(A는 1번, B는 2번), 잠긴 뒤에는
 * 정지 버튼 대신 그 카드를 댄다. 예약을 켠 커넥터는 차를 꽂을 때 카드를 댄다. */
static int prev_card, both_card = 3, held_a, held_b;
static void people_step(ctrl_in_t *in)
{
    int ua = o.user_a, ub = o.user_b, id = 0;
    if (in->car_a == 0 && !o.lock_a) ua = 0;
    if (in->car_b == 0 && !o.lock_b) ub = 0;
    if (in->start_btn_a && in->start_btn_b && !ua && !ub) id = both_card;   /* 카드 하나로 둘 다 */
    else if (in->stop_btn_a && o.lock_a) { id = o.user_a; in->stop_btn_a = 0; }
    else if (in->stop_btn_b && o.lock_b) { id = o.user_b; in->stop_btn_b = 0; }
    else if (!in->car_a && o.lock_a) id = o.user_a;     /* 카드로 풀고 뽑는다 */
    else if (!in->car_b && o.lock_b) id = o.user_b;
    else if (in->car_a && !ua && in->start_btn_a && !held_a) id = 1;
    else if (in->car_b && !ub && in->start_btn_b && !held_b) id = 2;
    else if (in->car_a && !ua && in->sched_on_a) id = 1;
    else if (in->car_b && !ub && in->sched_on_b) id = 2;
    if (id && id == prev_card) {     /* 같은 카드를 다시 대려면 한 번 떼어야 한다. 시간은 흐르지 않게 다른 번호로 */
        id = id < 10 && !(id == o.user_a && o.lock_a) && !(id == o.user_b && o.lock_b) ? id + 10 : id;
    }
    held_a = in->start_btn_a; held_b = in->start_btn_b;
    in->card_id = id; prev_card = id;
    ctrl_step(in, &o);
}
/* 잠긴 동안은 '꽂혀 있음'이 나와야 할 자리에 '기다리는 중'이 나온다 */
#define SEEN(lock, l) ((lock) && (l) < 2 ? 4 : (l))

static void power_on(void) { ctrl_out_t z = { 0 }; ctrl_init(); o = z; }

static int side;   /* 한 대 시험을 A(0)와 B(1)에서 똑같이 돌린다. o는 시험하는 쪽을 A 자리에 둔다 */

static void swap_sides(void)
{
    ctrl_out_t t = { .relay_a = o.relay_b, .offer_a_da = o.offer_b_da, .lamp_a = o.lamp_b,
                     .lock_a = o.lock_b, .user_a = o.user_b, .relay_b = o.relay_a,
                     .offer_b_da = o.offer_a_da, .lamp_b = o.lamp_a, .lock_b = o.lock_a,
                     .user_b = o.user_a, .card_msg = o.card_msg };
    o = t;
}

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
    if (side == 1) swap_sides();
    people_step(&in);
    if (side == 1) swap_sides();
    if (o.relay_b || o.offer_b_da || o.lamp_b) { fails++; printf("idle side active\n"); }
}
static void expect(int line, int relay, int offer, int lamp)
{
    checks++;
    lamp = SEEN(o.lock_a, lamp);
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

static void begin(void) { power_on(); T(0,0,0,200,0, 0,0,0); }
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
    /* 신고 1-2는 충전을 시작하기 전에만 남는다. 시작한 뒤 카드로 멈추면 정지를 떼도 다시 시작하지 않는다 */
    T(2,1,0,200,0, 1,200,2); T(2,1,1,200,0, 0,0,1); T(2,1,1,200,0, 0,0,1); T(2,1,0,200,0, 0,0,1);
    T(2,0,0,200,0, 0,0,1);
    T(1,1,0,200,0, 0,0,4); T(1,1,1,200,0, 0,0,1); T(1,1,1,200,0, 0,0,1); T(1,1,0,200,0, 0,0,4);
    T(2,1,0,200,0, 1,200,2); T(2,0,0,200,0, 1,200,2);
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
    power_on(); T(2,1,0,200,0, 0,0,1); T(2,0,0,200,0, 0,0,1); T(2,1,0,200,0, 1,200,2);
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
    T(2,1,0,200,0, 0,0,4); hload = 0; N(200, 2,1,0,200,0, 0,0,4); T(2,0,0,200,0, 0,0,4);
    T(2,1,0,200,0, 1,200,2);
    begin(); hload = 300; T(2,1,0,200,0, 0,0,4); N(10, 2,0,0,200,0, 0,0,4);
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
        srand(1); power_on();
        for (i = 0; i < 3000000; i++) {
            int car = rand()%300 ? 2 : rand()%4, stop = rand()%300 == 0 && prev_card == 0;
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
                          : (o.offer_a_da != 0 || o.lamp_a == 2)) {
                fails++; printf("random %d: stop %d car %d cab %d eff %d bad %d on %d prev %d -> %d/%d/%d lock %d\n", i, stop, car, cab,
                                eff, bad, on, prev, (int)o.relay_a, (int)o.offer_a_da, (int)o.lamp_a, (int)o.lock_a); break; }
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
        people_step(&d);
        checks++;
        if (o.relay_a != (oa > 0) || o.offer_a_da != oa || o.lamp_a != SEEN(o.lock_a, la) ||
            o.relay_b != (ob > 0) || o.offer_b_da != ob || o.lamp_b != SEEN(o.lock_b, lb)) {
            fails++;
            printf("line %d+%d: got %d/%d %d/%d want %d/%d %d/%d\n", line, i, (int)o.offer_a_da,
                   (int)o.lamp_a, (int)o.offer_b_da, (int)o.lamp_b, oa, la, ob, lb);
            return;
        }
        d.start_btn_a = d.start_btn_b = d.stop_btn_a = d.stop_btn_b = 0;
    }
}
#define SKIP(n) do { int s_; for (s_ = 0; s_ < (n); s_++) people_step(&d); } while (0)
#define W(n, oa, la, ob, lb) two(__LINE__, n, oa, la, ob, lb)
static void two_begin(int limit, int load, int ca, int cb)
{
    ctrl_in_t z = { 0 };
    power_on(); d = z;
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
    d.stop_btn_b = 1; W(200, 300,2, 0,1);
    /* A만 5분을 채워야 해도 새로 온 차는 함께 기다림 */
    d.home_load_da = 250; W(10, 0,4, 0,1); d.home_load_da = 0; d.start_btn_b = 1; W(2989, 0,4, 0,4);
    W(1, 0,4, 0,4); W(90, 300,2, 0,4); W(10, 150,2, 0,4); W(5, 150,2, 150,2);
    /* 신고 4: 같은 순간에 누르면 A 바로, B는 30초 뒤 */
    two_begin(300, 0, 320, 320);
    d.start_btn_a = d.start_btn_b = 1; W(290, 300,2, 0,4); W(10, 150,2, 0,4); W(20, 150,2, 150,2);
    /* 그 사이 A가 멈추면 B가 바로 */
    two_begin(300, 0, 320, 320);
    d.card_id = 1; ctrl_step(&d, &o); prev_card = 1; both_card = 2;      /* A는 1번, B는 2번 카드 */
    d.start_btn_a = d.start_btn_b = 1; W(50, 300,2, 0,4); d.stop_btn_a = 1; W(5, 0,1, 300,2);
    both_card = 3;
    /* 카드 하나로 함께 걸었으면 그 카드로 함께 멈춤 */
    two_begin(300, 0, 320, 320);
    d.start_btn_a = d.start_btn_b = 1; W(50, 300,2, 0,4); d.stop_btn_a = 1; W(500, 0,1, 0,1);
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
            people_step(&d); checks++;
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
    d.clock_min = 360; SKIP(3); W(5, 0,4, 0,0); d.clock_min = 1380; W(5, 300,2, 0,0);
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
    d.home_load_da = 300; d.clock_min = 1380; W(5, 0,4, 0,0); d.stop_btn_a = 1; W(5, 0,1, 0,0);
    d.home_load_da = 0; W(300, 0,1, 0,0);
    /* 켜고 끄기: 시간 밖에 켜면 바로 끊음, 끄면 평소대로 */
    two_begin(300, 0, 320, 320); d.clock_min = 720; d.start_btn_a = 1; W(5, 300,2, 0,1);
    sched(0, 1, 1380, 360); W(5, 0,4, 0,1); sched(0, 0, 1380, 360); W(5, 300,2, 0,1);
    d.stop_btn_a = 1; W(5, 0,1, 0,1);
    d.clock_min = 1400; W(5, 0,1, 0,1); sched(0, 1, 1380, 360); W(299, 0,4, 0,1); W(5, 300,2, 0,1);
    sched(0, 0, 1380, 360); d.clock_min = 720; W(5, 300,2, 0,1);
    /* 같은 날 예약, 시작=끝, 이상한 시각 */
    two_begin(300, 0, 320, 320); d.car_b = 0; sched(0, 1, 600, 601);
    d.clock_min = 599; W(5, 0,4, 0,0); d.clock_min = 600; W(5, 300,2, 0,0); d.clock_min = 601; W(5, 0,4, 0,0);
    sched(0, 1, 601, 601); d.start_btn_a = 1; W(5, 0,1, 0,0);
    sched(0, 1, 1380, 360); d.clock_min = 1440; W(5, 0,4, 0,0); d.clock_min = -1; W(5, 0,4, 0,0);
    sched(0, 1, -5, 360); d.clock_min = 10; W(5, 0,1, 0,0);
    /* 시간 안에 전원이 들어오면 충전 */
    power_on(); sched(0, 1, 1380, 360); W(5, 300,2, 0,0);
    /* 두 대: 같은 시각이면 A 먼저 30초 뒤 B. 한쪽이 끝나면 옆 차는 천천히 오름 */
    two_begin(300, 0, 320, 320); d.clock_min = 1379; sched(0, 1, 1380, 360); sched(1, 1, 1380, 300);
    SKIP(3); W(5, 0,4, 0,4); d.clock_min = 1380; W(290, 300,2, 0,4); W(10, 150,2, 0,4); W(5, 150,2, 150,2);
    d.clock_min = 300; for (i = 1; i <= 150; i++) W(1, 150+i,2, 0,4);
    d.clock_min = 360; W(5, 0,4, 0,4);
    /* 충전 중인 A에 예약한 B가 끼어듦. 버튼으로 건 A는 예약 시각과 무관 */
    two_begin(300, 0, 320, 320); d.clock_min = 1379; sched(1, 1, 1380, 360);
    d.start_btn_a = 1; SKIP(3); W(5, 300,2, 0,4); d.clock_min = 1380; W(10, 150,2, 0,4); W(5, 150,2, 150,2);
    d.clock_min = 360; W(1, 151,2, 0,4);
    /* 다 찼던 차는 예약이라도 충전 중인 옆 차를 10분 기다림 */
    d.car_b = 3; W(1, 152,2, 0,3); d.car_b = 2; for (i = 153; i <= 300; i++) W(1, i,2, 0,3);
    d.clock_min = 1380; W(5990, 300,2, 0,4); W(10, 150,2, 0,4); W(5, 150,2, 150,2);

    /* 신고 4-1: 기다리는 중 정지는 다음 예약 시간만 건너뜀. 시간 안에서도 버튼은 들음 */
    night(2); d.clock_min = 720; W(5, 0,4, 0,0); d.start_btn_a = 1; W(5, 0,4, 0,0); d.stop_btn_a = 1; W(5, 0,4, 0,0);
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
    night(2); d.home_load_da = 300; d.clock_min = 1380; W(5, 0,4, 0,0);
    d.stop_btn_a = 1; W(1, 0,1, 0,0); d.stop_btn_a = 1; d.clock_min = 360; d.home_load_da = 0; W(1, 0,4, 0,0);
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
    two_begin(300, 0, 320, 320); d.clock_min = 720; sched(1, 1, 1380, 360); W(5, 0,1, 0,4);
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
            people_step(&d); checks++;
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

/* ---- 카드와 잠금(요청 5). 여기서는 틀을 거치지 않고 카드와 버튼을 그대로 넣는다 ---- */
static void raw(int n)      /* 버튼과 카드는 첫 주기에만 */
{
    int i;
    for (i = 0; i < n; i++) {
        ctrl_step(&d, &o);
        d.start_btn_a = d.start_btn_b = d.stop_btn_a = d.stop_btn_b = 0; d.card_id = 0;
    }
}
static void see(int line, int ra, int la, int ka, int ua, int rb, int lb, int kb, int ub)
{
    checks++;
    if (o.relay_a != ra || o.lamp_a != la || o.lock_a != ka || o.user_a != ua ||
        o.relay_b != rb || o.lamp_b != lb || o.lock_b != kb || o.user_b != ub) {
        fails++;
        printf("line %d: got A %d/%d/%d/%d B %d/%d/%d/%d\n", line, (int)o.relay_a, (int)o.lamp_a, (int)o.lock_a,
               (int)o.user_a, (int)o.relay_b, (int)o.lamp_b, (int)o.lock_b, (int)o.user_b);
    }
}
#define S(ra, la, ka, ua, rb, lb, kb, ub) see(__LINE__, ra, la, ka, ua, rb, lb, kb, ub)
#define MSG(m) do { checks++; if (o.card_msg != (m)) { fails++; printf("line %d: msg %d\n", __LINE__, (int)o.card_msg); } } while (0)
#define TAP(id, n) do { d.card_id = (id); raw(n); } while (0)
#define PA(n) do { d.start_btn_a = 1; raw(n); } while (0)
#define PB(n) do { d.start_btn_b = 1; raw(n); } while (0)
static void fresh(int ca, int cb)
{
    ctrl_in_t z = { 0 };
    ctrl_init(); d = z; d.home_limit_da = 400; d.cable_a_da = d.cable_b_da = 320;
    raw(1); d.car_a = ca; d.car_b = cb; raw(1);
}

static void cards(void)
{
    int i;
    /* 카드 없이, 등록 안 된 카드로는 안 됨 */
    fresh(2, 0); PA(20); S(0,1,0,0, 0,0,0,0); MSG(0);
    TAP(99, 1); MSG(2); PA(20); S(0,1,0,0, 0,0,0,0);
    TAP(51, 1); MSG(2); TAP(-1, 1); MSG(2); raw(30); MSG(0);
    /* 카드 + 버튼, 잠김, 정지 버튼과 남의 카드는 듣지 않음, 같은 카드로 멈추고 풀림 */
    TAP(7, 1); MSG(1); S(0,1,0,0, 0,0,0,0); raw(50); MSG(0); PA(1); S(1,2,1,7, 0,0,0,0);
    d.stop_btn_a = 1; raw(50); S(1,2,1,7, 0,0,0,0);
    d.stop_btn_a = d.start_btn_a = 1; raw(50); S(1,2,1,7, 0,0,0,0);
    TAP(8, 50); S(1,2,1,7, 0,0,0,0); TAP(99, 5); S(1,2,1,7, 0,0,0,0);
    TAP(7, 1); MSG(1); S(0,1,0,0, 0,0,0,0);
    /* 멈춘 카드는 남지 않음. 다만 8번은 아직 유효 */
    PA(5); S(1,2,1,8, 0,0,0,0); TAP(8, 5); PA(5); S(0,1,0,0, 0,0,0,0);
    /* 카드 한 번에 한 번만 */
    fresh(2, 2); TAP(7, 5); PA(5); S(1,2,1,7, 0,1,0,0); PB(50); S(1,2,1,7, 0,1,0,0);
    TAP(8, 5); PB(20); S(1,2,1,7, 1,2,1,8); TAP(9, 1); MSG(2); TAP(8, 1); S(1,2,1,7, 0,1,0,0);
    /* 10분 */
    fresh(2, 0); TAP(7, 5999); PA(1); S(1,2,1,7, 0,0,0,0);
    fresh(2, 0); TAP(7, 6000); PA(5); S(0,1,0,0, 0,0,0,0);
    /* 다시 대면 새로 10분. 계속 대고 있는 것은 한 번 */
    fresh(2, 0); TAP(7, 5000); TAP(7, 5000); PA(1); S(1,2,1,7, 0,0,0,0);
    fresh(2, 0); for (i = 0; i < 100; i++) { d.card_id = 7; d.start_btn_a = i == 50; raw(1); } S(1,2,1,7, 0,0,0,0);
    /* 다 참: 잠긴 채 완료, 카드를 대면 풀림 */
    d.car_a = 3; raw(5); S(0,3,1,7, 0,0,0,0); TAP(8, 5); S(0,3,1,7, 0,0,0,0); TAP(7, 1); S(0,3,0,0, 0,0,0,0);
    d.car_a = 0; raw(1); S(0,0,0,0, 0,0,0,0);
    /* 요구를 거둠, 과전류: 잠긴 채 기다리는 중. 그 카드로 인증된 동안은 버튼으로 다시 시작 */
    fresh(2, 0); TAP(7, 1); PA(5); d.car_a = 1; raw(5); S(0,4,1,7, 0,0,0,0); d.car_a = 2; raw(50); S(0,4,1,7, 0,0,0,0);
    d.start_btn_a = d.stop_btn_a = 1; raw(5); S(0,4,1,7, 0,0,0,0); PA(5); S(1,2,1,7, 0,0,0,0);
    d.meas_a_da = 340; raw(60); S(0,4,1,7, 0,0,0,0); d.meas_a_da = 0;
    /* 쉬는 동안 정지 버튼으로 남이 취소할 수 없음 */
    PA(5); d.home_load_da = 400; raw(5); S(0,4,1,7, 0,0,0,0); d.stop_btn_a = 1; raw(5);
    d.home_load_da = 0; raw(110); S(1,2,1,7, 0,0,0,0);
    d.home_load_da = 400; raw(5); TAP(7, 1); S(0,1,0,0, 0,0,0,0); d.home_load_da = 0; raw(200); S(0,1,0,0, 0,0,0,0);
    /* 잠긴 채 차 신호가 없어지면 끊고 잠금 유지, 돌아와도 카드 전에는 충전 안 함 */
    fresh(2, 0); TAP(7, 1); PA(5); d.car_a = 0; raw(5); S(0,4,1,7, 0,0,0,0); d.car_a = 2; PA(50); S(0,4,1,7, 0,0,0,0);
    TAP(7, 5); S(0,1,0,0, 0,0,0,0); TAP(7, 1); PA(1); S(1,2,1,7, 0,0,0,0);
    /* 시작 전에는 잠기지 않고, 정지 버튼은 누구나, 취소되면 카드도 없던 것 */
    fresh(1, 0); TAP(7, 1); PA(5); S(0,4,0,7, 0,0,0,0); d.stop_btn_a = 1; raw(5); S(0,1,0,0, 0,0,0,0);
    d.car_a = 2; PA(5); S(0,1,0,0, 0,0,0,0);
    fresh(1, 0); TAP(7, 1); PA(700); S(0,1,0,0, 0,0,0,0);
    /* 차가 없거나 다 찬 차에 누른 버튼은 카드를 쓰지 않음 */
    fresh(0, 3); TAP(7, 1); PA(5); PB(5); S(0,0,0,0, 0,3,0,0); d.car_a = 2; raw(1); PA(1); S(1,2,1,7, 0,3,0,0);
    /* 두 사람이 차례로 대고 누름 */
    fresh(2, 2); TAP(7, 5); TAP(8, 5); PB(5); S(0,1,0,0, 1,2,1,8); PA(20); S(1,2,1,7, 1,2,1,8);
    fresh(2, 2); TAP(7, 5); TAP(8, 5); d.start_btn_a = d.start_btn_b = 1; raw(5); S(1,2,1,7, 0,4,0,8);
    /* 같은 카드로 두 대를 함께 */
    fresh(2, 2); TAP(7, 5); d.start_btn_a = d.start_btn_b = 1; raw(320); S(1,2,1,7, 1,2,1,7); TAP(7, 1); S(0,1,0,0, 0,1,0,0);

    /* 예약: 카드 없이는 안 됨, 카드를 대면 버튼 없이 그 시각에. 밤이 끝나도 잠긴 채 다음 밤에 또 */
    fresh(2, 0); sched(0, 1, 1380, 360); d.clock_min = 1000; raw(5); S(0,1,0,0, 0,0,0,0);
    d.clock_min = 1380; PA(700); S(0,1,0,0, 0,0,0,0); d.clock_min = 1000; raw(5);
    TAP(7, 1); S(0,4,0,7, 0,0,0,0); PA(9000); d.clock_min = 1380; raw(1); S(1,2,1,7, 0,0,0,0);
    d.clock_min = 360; raw(9000); S(0,4,1,7, 0,0,0,0);
    d.stop_btn_a = 1; raw(5);   /* 잠긴 남의 예약은 정지 버튼으로 건너뛰게 할 수 없음 */
    d.clock_min = 1380; raw(1); S(1,2,1,7, 0,0,0,0);
    TAP(7, 700); S(0,1,0,0, 0,0,0,0); TAP(7, 5); S(0,1,0,0, 0,0,0,0); PA(1); S(1,2,1,7, 0,0,0,0);
    /* 시간 안에 와서 대면 바로. 카드 뒤에 버튼을 눌러도, 먼저 대고 꽂아도 같음 */
    fresh(2, 0); sched(0, 1, 1380, 360); d.clock_min = 1400; raw(5); TAP(7, 1); S(1,2,1,7, 0,0,0,0);
    fresh(2, 0); sched(0, 1, 1380, 360); d.clock_min = 1000; TAP(7, 5); PA(9000); S(0,4,0,7, 0,0,0,0);
    d.clock_min = 1380; raw(1); S(1,2,1,7, 0,0,0,0);
    fresh(0, 0); sched(0, 1, 1380, 360); d.clock_min = 1000; TAP(7, 5); d.car_a = 2; raw(1); S(0,4,0,7, 0,0,0,0);
    d.car_a = 0; raw(1); d.car_a = 2; raw(1); S(0,1,0,0, 0,0,0,0);
    /* 옆 커넥터에 쓰려던 카드는 버튼으로 옮겨 감 */
    fresh(2, 2); sched(0, 1, 1380, 360); d.clock_min = 1000; TAP(7, 5000); S(0,4,0,7, 0,1,0,0);
    PB(1); S(0,1,0,0, 1,2,1,7); d.clock_min = 1380; raw(700); S(0,1,0,0, 1,2,1,7);
    fresh(2, 2); sched(0, 1, 1380, 360); d.clock_min = 1400; TAP(7, 100); S(0,4,0,7, 0,1,0,0);
    PB(1); S(0,1,0,0, 1,2,1,7);
    fresh(2, 2); sched(0, 1, 1380, 360); d.clock_min = 1400; TAP(7, 299); S(0,4,0,7, 0,1,0,0); raw(1); S(1,2,1,7, 0,1,0,0);
    fresh(2, 2); sched(0, 1, 1380, 360); d.clock_min = 1000; TAP(7, 5); PA(5); PB(5); S(0,4,0,7, 0,1,0,0);
    fresh(2, 2); sched(0, 1, 1380, 360); d.clock_min = 1000; TAP(7, 5); PA(6005); PB(5); S(0,4,0,7, 0,1,0,0);
    /* 둘 다 예약이면 나중에 꽂은 쪽부터. 버튼으로 고를 수도 있음 */
    fresh(0, 2); raw(50); d.car_a = 2; sched(0, 1, 1380, 360); sched(1, 1, 1380, 360); d.clock_min = 1000;
    TAP(7, 5); S(0,4,0,7, 0,1,0,0); TAP(8, 5); S(0,4,0,7, 0,4,0,8);
    d.clock_min = 1380; raw(1); S(1,2,1,7, 0,4,0,8); raw(320); S(1,2,1,7, 1,2,1,8);

    /* 무작위: 등록된 카드 없이는 충전하지 않고, 잠금은 그 카드를 새로 대야만 풀리며, 잠긴 동안 표시등은 2, 3, 4.
     * 충전은 버튼으로 멈추지 않는다 */
    {
        int k, pc = 0, on[2] = {0,0}, lk[2] = {0,0}, us[2] = {0,0}, last[51], opens = 0;
        srand(4); fresh(2, 2);
        for (i = 0; i <= 50; i++) last[i] = -100000000;
        for (i = 0; i < 5000000; i++) {
            int fail = 0, tap;
            if (rand()%2000 == 0) d.car_a = rand()%3 ? 2 : rand()%4;
            if (rand()%2000 == 0) d.car_b = rand()%3 ? 2 : rand()%4;
            if (rand()%5000 == 0) d.clock_min = rand()%1440;
            if (rand()%20000 == 0) sched(0, rand()%2, 1380, 360);
            if (rand()%20000 == 0) sched(1, rand()%2, 600, 1200);
            if (rand()%3000 == 0) d.home_load_da = rand()%3 ? 0 : rand()%450;
            d.start_btn_a = rand()%500 == 0; d.start_btn_b = rand()%500 == 0;
            d.stop_btn_a = rand()%500 == 0; d.stop_btn_b = rand()%500 == 0;
            d.card_id = rand()%1500 ? 0 : rand()%5 ? 1 + rand()%4 : 99;
            tap = d.card_id != pc && d.card_id != 0 ? d.card_id : 0; pc = d.card_id;
            if (tap && tap <= 50) last[tap] = i;
            ctrl_step(&d, &o); checks++;
            for (k = 0; k < 2; k++) {
                int r = k ? o.relay_b : o.relay_a, l = k ? o.lock_b : o.lock_a, u = k ? o.user_b : o.user_a;
                int la = k ? o.lamp_b : o.lamp_a, car = k ? d.car_b : d.car_a;
                int so = k ? !d.sched_on_b || (d.clock_min >= 600 && d.clock_min < 1200)
                           : !d.sched_on_a || d.clock_min >= 1380 || d.clock_min < 360;
                if (r && (!l || u < 1 || u > 50 || !so || car != 2)) fail = 1;
                if (l && la < 2) fail = 2;
                if (car == 3 && la != 3) fail = 8;
                if (lk[k] && !l && tap != us[k]) fail = 3;
                /* 푼 바로 그 주기에 다른 카드로 새로 시작할 수는 있다 */
                if (lk[k] && l && (tap == us[k]) != (u != us[k])) fail = 4;
                if (!l && u == 0 && la == 4) fail = 5;
                if (u && !us[k] && i - last[u] >= 6000) fail = 6;
                if (on[k] && !r && tap != us[k] && so && car == 2 && d.home_load_da <= 340) fail = 7;
                opens += lk[k] && !l;
                on[k] = r; lk[k] = l; us[k] = u;
            }
            if (fail) { fails++; printf("card random %d: %d\n", i, fail); break; }
        }
        printf("card random: %d unlocks\n", opens);
    }
}

/* ---- 요청 5 뒤에 받은 신고 1~8 ---- */
static void reports(void)
{
    int i;
    /* 1, 4: 다 차면 잠긴 채로도 완료. 차 상태가 바뀌거나 카드로 풀어도 꽂혀 있는 동안 유지 */
    fresh(2, 0); TAP(7, 5); PA(50); d.car_a = 3;
    for (i = 0; i < 700; i++) { raw(1); S(0,3,1,7, 0,0,0,0); }
    d.car_a = 2; raw(700); S(0,3,1,7, 0,0,0,0); d.car_a = 1; raw(5); S(0,3,1,7, 0,0,0,0);
    TAP(7, 5); S(0,3,0,0, 0,0,0,0);
    /* 7 */
    fresh(0, 2); TAP(7, 5); PB(50); d.car_b = 3; raw(1); S(0,0,0,0, 0,3,1,7);
    /* 6 */
    fresh(2, 0); TAP(7, 5); PA(50); d.home_load_da = 400; raw(20); S(0,4,1,7, 0,0,0,0);
    d.car_a = 3; raw(1); S(0,3,1,7, 0,0,0,0);
    /* 5: 취소돼도 잠금은 카드로만 풀림. 다시 누르면 새 요청 */
    fresh(2, 0); TAP(7, 5); PA(50); d.home_load_da = 400; raw(20); PA(20); d.home_load_da = 0;
    for (i = 0; i < 700; i++) { raw(1); S(0,4,1,7, 0,0,0,0); }
    PA(1); S(1,2,1,7, 0,0,0,0);
    /* 2: 버튼을 안 누르면 예약이라도 10분. 그 뒤 옆에서 쓸 수도 없음 */
    fresh(2, 0); sched(0, 1, 1380, 360); d.clock_min = 1140; TAP(7, 5999); S(0,4,0,7, 0,0,0,0); raw(1); S(0,1,0,0, 0,0,0,0);
    d.clock_min = 1380; for (i = 0; i < 700; i++) { raw(1); S(0,1,0,0, 0,0,0,0); }
    fresh(2, 2); sched(0, 1, 1380, 360); d.clock_min = 1140; TAP(7, 6000); PB(5); S(0,1,0,0, 0,1,0,0);
    /* 버튼을 눌렀으면 계속 유효 */
    fresh(2, 0); sched(0, 1, 1380, 360); d.clock_min = 1140; TAP(7, 5998); PA(9000);
    d.clock_min = 1380; raw(1); S(1,2,1,7, 0,0,0,0);
    /* 10분 안에 예약이 시작됐으면 여유나 차를 기다리느라 10분을 넘겨도 유효 */
    fresh(2, 0); sched(0, 1, 1380, 360); d.clock_min = 1379; d.home_load_da = 400; TAP(7, 100);
    d.clock_min = 1380; raw(7000); S(0,4,0,7, 0,0,0,0); d.home_load_da = 0; raw(105); S(1,2,1,7, 0,0,0,0);
    /* 3: 옆에 예약 없는 차가 있어도. 시각이 바로 넘어가거나 실제로 5분이 지나거나 */
    for (i = 1; i <= 3000; i += 2999) {
        fresh(2, 2); sched(1, 1, 1380, 360); d.clock_min = 1375; TAP(4, i); d.clock_min = 1380; raw(1);
        S(0,1,0,0, 1,2,1,4);
    }
    /* 8: 그날 밤은 카드 없이 버튼으로도 안 됨, 다음 날 저절로 */
    fresh(2, 0); sched(0, 1, 1380, 360); d.clock_min = 1200; TAP(7, 5); PA(5); d.clock_min = 1380; raw(50);
    TAP(7, 1); S(0,1,0,0, 0,0,0,0); raw(7000); PA(50); d.clock_min = 100; raw(700); S(0,1,0,0, 0,0,0,0);
    d.clock_min = 360; raw(9000); S(0,4,0,7, 0,0,0,0); d.clock_min = 1380; raw(1); S(1,2,1,7, 0,0,0,0);
    /* 멈춘 뒤 차를 뽑으면 다음 차는 카드부터 */
    TAP(7, 5); d.car_a = 0; raw(5); d.car_a = 2; raw(5); d.clock_min = 360; raw(5); d.clock_min = 1380; raw(50);
    S(0,1,0,0, 0,0,0,0);
    /* 멈춘 그날 밤 다른 사람이 이어 쓰면 그 사람 것 */
    fresh(2, 0); sched(0, 1, 1380, 360); d.clock_min = 1380; TAP(7, 5); TAP(7, 5); TAP(8, 5); PA(5);
    S(1,2,1,8, 0,0,0,0); d.clock_min = 360; raw(5); S(0,4,1,8, 0,0,0,0);
}

/* ---- 고장과 과열(요청 6) ---- */
static void flt(int line, int fa, int na, int fb, int nb)
{
    checks++;
    if (o.fault_a != fa || o.need_reset_a != na || o.fault_b != fb || o.need_reset_b != nb) {
        fails++;
        printf("line %d: fault A %d/%d B %d/%d\n", line, (int)o.fault_a, (int)o.need_reset_a, (int)o.fault_b, (int)o.need_reset_b);
    }
}
#define F(fa, na, fb, nb) flt(__LINE__, fa, na, fb, nb)
static void off(int line, int a, int b)
{
    checks++;
    if (o.offer_a_da != a || o.offer_b_da != b) {
        fails++; printf("line %d: offer %d %d want %d %d\n", line, (int)o.offer_a_da, (int)o.offer_b_da, a, b);
    }
}
#define O(a, b) off(__LINE__, a, b)
static void charging_a(void) { fresh(2, 0); TAP(7, 5); PA(50); S(1,2,1,7, 0,0,0,0); O(320,0); }
static void charging_ab(void)
{
    fresh(2, 2); TAP(7, 5); PA(50); TAP(8, 5); PB(50); S(1,2,1,7, 1,2,1,8); O(200,200);
}
static void leak_once(void) { d.leak_a = 1; raw(1); d.leak_a = 0; raw(600); }

static void faults(void)
{
    int i, n;
    /* 바로 끊고 풀고, 원인이 없어진 뒤 1분에 이어서 충전하고 다시 잠금 */
    charging_a(); d.leak_a = 1; raw(1); S(0,4,0,7, 0,0,0,0); F(1,0,0,0); O(0,0);
    raw(3000); F(1,0,0,0); d.leak_a = 0; raw(600); S(0,4,0,7, 0,0,0,0); F(1,0,0,0);
    raw(1); S(1,2,1,7, 0,0,0,0); F(0,0,0,0); O(320,0);
    /* 90.0도는 고장이 아님. 1분 안에 다시 생기면 같은 고장이고 처음부터 잰다 */
    charging_a(); d.temp_a_dc = 900; raw(50); S(1,2,1,7, 0,0,0,0); F(0,0,0,0);
    for (i = 0; i < 5; i++) { d.temp_a_dc = 901; raw(1); F(2,0,0,0); S(0,4,0,7, 0,0,0,0); d.temp_a_dc = 700; raw(500); F(2,0,0,0); }
    raw(100); F(2,0,0,0); raw(1); F(0,0,0,0); O(320,0);
    /* 90도 밑이지만 아직 뜨거우면 끊기 전의 절반으로 */
    charging_a(); d.temp_a_dc = 950; raw(5); d.temp_a_dc = 850; raw(601); O(160,0); d.temp_a_dc = 760; raw(50); O(160,0);
    /* 누설과 과열이 겹치면 누설 */
    charging_a(); d.temp_a_dc = 950; raw(1); F(2,0,0,0); d.leak_a = 1; raw(1); F(1,0,0,0); d.leak_a = 0; raw(700); F(1,0,0,0);
    /* 세 번째에는 리셋까지. 두 번째까지 리셋 버튼은 아무 일도 안 함 */
    charging_a(); leak_once(); raw(50); S(1,2,1,7, 0,0,0,0);
    d.leak_a = 1; raw(1); d.leak_a = 0; raw(10); F(1,0,0,0); d.service_key = d.reset_btn = 1; raw(1); d.service_key = d.reset_btn = 0; F(1,0,0,0); raw(589); F(1,0,0,0);
    raw(50); F(0,0,0,0); S(1,2,1,7, 0,0,0,0);
    d.leak_a = 1; raw(1); F(1,1,0,0);
    d.service_key = d.reset_btn = 1; raw(5); F(1,1,0,0); d.leak_a = 0; raw(5); F(1,1,0,0);  /* 원인이 있을 때 누른 것은 무효 */
    d.service_key = d.reset_btn = 0; raw(9000); F(1,1,0,0); S(0,4,0,7, 0,0,0,0);
    d.service_key = d.reset_btn = 1; raw(1); F(0,0,0,0); S(1,2,1,7, 0,0,0,0); d.service_key = d.reset_btn = 0;
    /* 리셋하면 새로 센다 */
    leak_once(); raw(5); leak_once(); raw(5); F(0,0,0,0); leak_once(); raw(5); F(1,1,0,0);
    /* 커넥터마다 따로 세고, 차가 없을 때 난 것은 세지 않음 */
    fresh(0, 2); for (i = 0; i < 4; i++) { leak_once(); raw(5); F(0,0,0,0); }
    d.car_a = 2; leak_once(); raw(5); leak_once(); raw(5); d.leak_b = 1; d.leak_a = 1; raw(1); F(1,1,1,0);
    d.leak_a = d.leak_b = 0; raw(601); F(1,1,0,0);
    /* 신고 6-1: 차를 뽑았다 꽂으면 새로 셈. 카드로 풀고 뽑거나, 고장으로 풀렸을 때 뽑거나 */
    for (n = 0; n < 2; n++) {
        charging_a(); leak_once(); raw(5); leak_once(); if (n == 0) { raw(5); TAP(7, 5); }
        d.car_a = 0; raw(20); d.car_a = 2; raw(20); TAP(7, 5); PA(5); S(1,2,1,7, 0,0,0,0);
        d.leak_a = 1; raw(1); F(1,0,0,0); d.leak_a = 0; raw(601); F(0,0,0,0); S(1,2,1,7, 0,0,0,0);
        leak_once(); F(1,0,0,0); raw(5); leak_once(); F(1,1,0,0);
        /* 이미 멈춘 것은 차를 바꿔도 리셋까지 그대로 */
        d.car_a = 0; raw(20); d.car_a = 2; raw(700); F(1,1,0,0);
        d.service_key = d.reset_btn = 1; raw(1); d.service_key = d.reset_btn = 0; F(0,0,0,0);
    }
    /* 신고 7-1: 고장 표시 중에 뽑고 바로 다시 꽂아도 새로 충전. 그 뒤의 누설은 첫 번째 */
    charging_a(); leak_once(); raw(5); d.leak_a = 1; raw(10); d.leak_a = 0; raw(20); F(1,0,0,0);
    d.car_a = 0; raw(20); F(1,0,0,0); S(0,0,0,0, 0,0,0,0); d.car_a = 2; raw(1); F(0,0,0,0); S(0,1,0,0, 0,0,0,0);
    TAP(7, 5); PA(5); S(1,2,1,7, 0,0,0,0);
    leak_once(); F(1,0,0,0); raw(5); S(1,2,1,7, 0,0,0,0); leak_once(); F(1,0,0,0); raw(5); leak_once(); F(1,1,0,0);
    /* 리셋을 기다리는 것, 누설이 아직 있는 것, 과열은 다시 꽂아도 그대로 */
    d.car_a = 0; raw(20); d.car_a = 2; raw(5); F(1,1,0,0);
    charging_a(); d.leak_a = 1; raw(5); d.car_a = 0; raw(5); d.car_a = 2; raw(5); F(1,0,0,0); d.leak_a = 0; raw(600); F(1,0,0,0); raw(1); F(0,0,0,0);
    charging_a(); d.temp_a_dc = 910; raw(5); d.temp_a_dc = 700; d.car_a = 0; raw(5); d.car_a = 2; raw(5); F(2,0,0,0);
    /* 신고 8-1: 다시 잠긴 뒤 뽑힌 차도, 잠갔던 카드를 한 번 대고 시작을 누르면 새로 충전. 꽂기 전에 대도 같음 */
    for (n = 0; n < 2; n++) {
        charging_a(); leak_once(); raw(5); leak_once(); raw(5); S(1,2,1,7, 0,0,0,0);
        d.car_a = 0; raw(20); S(0,4,1,7, 0,0,0,0); if (n) TAP(7, 5);
        d.car_a = 2; raw(5); if (!n) { PA(5); S(0,4,1,7, 0,0,0,0); TAP(8, 5); S(0,4,1,7, 0,0,0,0); TAP(7, 1); MSG(1); }
        S(0,1,0,0, 0,0,0,0); raw(5); PA(5); S(1,2,1,7, 0,0,0,0);
        leak_once(); F(1,0,0,0); raw(5); S(1,2,1,7, 0,0,0,0); leak_once(); F(1,0,0,0); raw(5); leak_once(); F(1,1,0,0);
    }
    /* 차가 그대로면 카드는 전처럼 멈추기만 함 */
    charging_a(); leak_once(); raw(5); TAP(7, 5); PA(20); S(0,1,0,0, 0,0,0,0);
    /* 신고 6-2: 리셋을 기다리는 사이 시작된 예약 시간에는 저절로 안 함. 버튼은 카드 없이 들음 */
    for (n = 0; n < 4; n++) {
        fresh(2, 0); sched(0, 1, 1380, 360); d.clock_min = 1380; TAP(7, 5); S(1,2,1,7, 0,0,0,0);
        leak_once(); raw(5); leak_once(); raw(5); leak_once(); F(1,1,0,0);
        if (n == 3) {   /* 같은 밤에 리셋하면 전처럼 이어 감 */
            d.service_key = d.reset_btn = 1; raw(1); d.service_key = d.reset_btn = 0; S(1,2,1,7, 0,0,0,0); continue;
        }
        d.clock_min = 720; raw(50);
        if (n == 2) {   /* 예약 시각 전에 리셋하면 예약대로 */
            d.service_key = d.reset_btn = 1; raw(1); d.service_key = d.reset_btn = 0; raw(50); S(0,4,1,7, 0,0,0,0);
            d.clock_min = 1380; raw(1); S(1,2,1,7, 0,0,0,0); continue;
        }
        d.clock_min = 1380; raw(50); d.clock_min = 1385; raw(5); d.service_key = d.reset_btn = 1; raw(1); d.service_key = d.reset_btn = 0; F(0,0,0,0);
        for (i = 0; i < 7000; i++) { raw(1); S(0,4,1,7, 0,0,0,0); }
        if (n == 0) { PA(1); S(1,2,1,7, 0,0,0,0); }
        d.clock_min = 360; raw(5); S(0,4,1,7, 0,0,0,0); d.clock_min = 1380; raw(1); S(1,2,1,7, 0,0,0,0);  /* 다음 밤은 저절로 */
    }
    /* 1분짜리 고장 중에 예약 시간이 시작되면 풀린 뒤 저절로 */
    fresh(2, 0); sched(0, 1, 1380, 360); d.clock_min = 1379; TAP(7, 5); d.leak_a = 1; raw(1); d.leak_a = 0; d.clock_min = 1380;
    raw(600); S(0,4,0,7, 0,0,0,0); raw(1); S(1,2,1,7, 0,0,0,0);
    /* 고장 중에 차를 빼면 카드도 요청도 없던 것 */
    charging_a(); d.leak_a = 1; raw(5); d.car_a = 0; raw(5); S(0,0,0,0, 0,0,0,0); d.car_a = 2; d.leak_a = 0; PA(700); S(0,1,0,0, 0,0,0,0);
    charging_a(); leak_once(); F(1,0,0,0); d.car_a = 0; raw(1); S(0,0,0,0, 0,0,0,0); F(0,0,0,0);
    /* 고장 중에 카드로 멈추면 이어 가지 않음. 정지 버튼은 여전히 안 들음 */
    charging_a(); d.leak_a = 1; raw(5); d.stop_btn_a = 1; raw(1); TAP(8, 1); d.leak_a = 0; raw(605); S(1,2,1,7, 0,0,0,0);
    d.leak_a = 1; raw(5); TAP(7, 1); S(0,1,0,0, 0,0,0,0); d.leak_a = 0; raw(700); S(0,1,0,0, 0,0,0,0);
    /* 끊겨서 차가 요구를 거뒀다가 돌아와도 이어 감. 돌아온 뒤 스스로 거두면 취소 */
    charging_a(); d.leak_a = 1; raw(5); d.car_a = 1; raw(5); d.leak_a = 0; raw(700); S(0,4,1,7, 0,0,0,0);
    d.car_a = 2; raw(1); S(1,2,1,7, 0,0,0,0); d.car_a = 1; raw(1); d.car_a = 2; raw(50); S(0,4,1,7, 0,0,0,0);
    /* 다 찬 뒤 고장: 풀렸다가 원래대로 */
    charging_a(); d.car_a = 3; raw(5); d.leak_a = 1; raw(1); S(0,3,0,7, 0,0,0,0); d.leak_a = 0; raw(601); S(0,3,1,7, 0,0,0,0);
    /* 쉬는 중 고장, 고장 중 예약 시간 끝 */
    charging_a(); d.home_load_da = 400; raw(5); d.leak_a = 1; raw(1); S(0,4,0,7, 0,0,0,0); d.leak_a = 0; raw(700);
    S(0,4,1,7, 0,0,0,0); d.home_load_da = 0; raw(101); S(1,2,1,7, 0,0,0,0);
    fresh(2, 0); sched(0, 1, 1380, 360); d.clock_min = 1380; TAP(7, 5); S(1,2,1,7, 0,0,0,0);
    d.leak_a = 1; raw(5); d.leak_a = 0; d.clock_min = 360; raw(700); S(0,4,1,7, 0,0,0,0); d.clock_min = 1380; raw(1); S(1,2,1,7, 0,0,0,0);
    /* 두 대: 옆 차는 계속하고 천천히 오름. 돌아올 때는 옆 차를 1초 먼저 줄임 */
    charging_ab(); d.leak_a = 1; raw(1); S(0,4,0,7, 1,2,1,8); O(0,201); d.leak_a = 0; raw(600); O(0,320);
    raw(1); O(0,200); F(0,0,0,0); raw(9); O(0,200); raw(1); O(200,200); S(1,2,1,7, 1,2,1,8);
    charging_ab(); d.leak_a = d.leak_b = 1; raw(5); d.leak_a = d.leak_b = 0; raw(596); O(0,0); raw(5); O(320,0); raw(100); O(200,200);

    /* 80도: 그때 주던 전류의 절반, 75도 밑이면 1초에 1A씩 되돌림 */
    charging_a(); d.temp_a_dc = 800; raw(5); O(320,0); d.temp_a_dc = 801; raw(1); O(160,0); S(1,2,1,7, 0,0,0,0);
    d.temp_a_dc = 750; raw(500); O(160,0); d.temp_a_dc = 749; raw(1); O(161,0); raw(9); O(170,0); raw(200); O(320,0); F(0,0,0,0);
    /* 되돌리는 중에 다시 뜨거워지면 그때의 절반 */
    d.temp_a_dc = 810; raw(5); O(160,0); d.temp_a_dc = 700; raw(40); O(200,0); d.temp_a_dc = 810; raw(5); O(100,0);
    /* 줄인 동안 집 여유가 더 줄면 그만큼, 늘어도 절반까지만 */
    d.home_load_da = 320; raw(1); O(80,0); d.home_load_da = 0; raw(300); O(100,0);
    /* 6A 밑으로는 줄이지 않음 */
    charging_a(); d.home_load_da = 300; raw(1); O(100,0); d.temp_a_dc = 850; raw(1); O(60,0);
    /* 뜨거운 채로 시작 */
    fresh(2, 0); d.temp_a_dc = 850; raw(5); TAP(7, 5); PA(1); O(160,0); d.temp_a_dc = 700; raw(200); O(320,0);
    /* 뜨거운 쪽만. 양쪽 다 뜨거우면 각자 */
    charging_ab(); d.temp_a_dc = 850; raw(300); O(100,200); S(1,2,1,7, 1,2,1,8); d.temp_b_dc = 850; raw(1); O(100,100);
    d.temp_a_dc = 700; raw(200); O(200,100);
    charging_ab(); d.temp_b_dc = 850; raw(300); O(200,100); d.temp_b_dc = 700; raw(200); O(200,200);
    /* 줄였는데 차가 안 따라오면 5초 뒤 끊음 */
    charging_a(); d.meas_a_da = 320; d.temp_a_dc = 850; raw(50); O(160,0); raw(1); O(0,0);
    /* B도 A와 같다 */
    charging_ab(); d.temp_b_dc = 901; raw(1); F(0,0,2,0); S(1,2,1,7, 0,4,0,8); O(201,0);

    /* 무작위 */
    n = 0; srand(5); fresh(2, 2);
    {
        int k, cnt[2] = {0,0}, pf[2] = {0,0}, clr[2] = {0,0}, nr[2] = {0,0}, pr = 0, prev[2] = {0,0}, hot[2] = {0,0}, pcar[2] = {2,2}, leakf[2] = {0,0};
        for (i = 0; i < 5000000; i++) {
            int fail = 0, rp;
            if (rand()%3000 == 0) d.car_a = rand()%3 ? 2 : rand()%4;
            if (rand()%3000 == 0) d.car_b = rand()%3 ? 2 : rand()%4;
            if (rand()%3000 == 0) d.home_load_da = rand()%3 ? 0 : rand()%450;
            d.start_btn_a = rand()%300 == 0; d.start_btn_b = rand()%300 == 0;
            d.card_id = rand()%500 ? 0 : 1 + rand()%4;
            d.leak_a = d.leak_a ? rand()%50 != 0 : rand()%20000 == 0; d.leak_b = d.leak_b ? rand()%50 != 0 : rand()%20000 == 0;
            if (rand()%1000 == 0) { int w = rand()%4 ? 280 : 350; d.temp_a_dc = 600 + rand()%w; }
            if (rand()%1000 == 0) { int w = rand()%4 ? 280 : 350; d.temp_b_dc = 600 + rand()%w; }
            d.service_key = 1; d.reset_btn = rand()%1000 == 0; rp = d.reset_btn && !pr; pr = d.reset_btn;
            ctrl_step(&d, &o); checks++;
            for (k = 0; k < 2; k++) {
                int cause = k ? d.leak_b || d.temp_b_dc > 900 : d.leak_a || d.temp_a_dc > 900, t = k ? d.temp_b_dc : d.temp_a_dc;
                int f = k ? o.fault_b : o.fault_a, q = k ? o.need_reset_b : o.need_reset_a, r = k ? o.relay_b : o.relay_a;
                int l = k ? o.lock_b : o.lock_a, of = k ? o.offer_b_da : o.offer_a_da, wf;
                clr[k] = cause ? 0 : clr[k] + 1;
                if (!cause && !nr[k] && leakf[k] && !pcar[k] && (k ? d.car_b : d.car_a)) pf[k] = 0;
                pcar[k] = k ? d.car_b : d.car_a; leakf[k] = f == 1;
                wf = cause || (pf[k] && (nr[k] ? !rp : clr[k] <= 600));
                if ((k ? d.car_b : d.car_a) == 0) cnt[k] = nr[k] ? 3 : 0;
                else if (wf && !pf[k]) cnt[k]++;
                if (cnt[k] >= 3 && wf) nr[k] = 1;
                if (!wf && nr[k]) nr[k] = cnt[k] = 0;
                if ((f != 0) != wf || q != nr[k]) fail = 1;
                if (f && (r || l || of)) fail = 2;
                if (r && !l) fail = 3;
                if (t > 800 && !hot[k] && prev[k] && of > prev[k]/2 && of > 60) fail = 4;
                hot[k] = t > 800 || (hot[k] && t >= 750);
                if (r && prev[k] && of > prev[k] + 1) fail = 5;
                if (r && of < 30) fail = 6;
                pf[k] = wf; prev[k] = of; n += r;
            }
            if ((o.relay_a || o.relay_b) && o.offer_a_da + o.offer_b_da > 400 - d.home_load_da) fail = 7;
            if (o.relay_a && o.relay_b && !hot[0] && !hot[1] && o.offer_a_da != o.offer_b_da &&
                o.offer_a_da < 60) fail = 8;
            if (fail) { fails++; printf("fault random %d: %d\n", i, fail); break; }
        }
    }
    printf("fault random: %d charging\n", n);
}

/* ---- 태양광(요청 7) ---- */
static void solar_a(int spare)
{
    fresh(2, 0); d.solar_on_a = 1; d.solar_spare_da = spare; TAP(7, 5); PA(1);
}
static void solar_ab(int sa, int sb, int spare)     /* A, B 순서로 붙인다 */
{
    fresh(2, 2); d.solar_on_a = sa; d.solar_on_b = sb; d.solar_spare_da = spare;
    TAP(7, 5); PA(50); TAP(8, 5); PB(50); S(1,2,1,7, 1,2,1,8);
}
static void solar(void)
{
    int i, n = 0;
    /* 남는 만큼만. 줄면 바로, 늘면 1초에 1A. 집 한도와 케이블도 지킨다 */
    solar_a(150); S(1,2,1,7, 0,0,0,0); O(150,0); raw(100); O(150,0);
    d.solar_spare_da = 100; raw(1); O(100,0); d.solar_spare_da = 200; raw(1); O(101,0); raw(98); O(199,0); raw(50); O(200,0);
    d.home_load_da = 300; raw(1); O(100,0); d.home_load_da = 0; raw(200); O(200,0);
    d.cable_a_da = 130; raw(1); O(130,0); d.cable_a_da = 320; d.solar_spare_da = 500; raw(400); O(320,0);
    /* 모드가 꺼져 있으면 태양광과 상관없음 */
    fresh(2, 0); TAP(7, 5); PA(1); O(320,0);
    /* 처음부터 모자라면 기다림. 60초 이어져야 시작, 중간에 끊기면 다시 잼 */
    solar_a(59); S(0,4,0,7, 0,0,0,0); O(0,0); raw(8000); S(0,4,0,7, 0,0,0,0);
    d.solar_spare_da = 60; raw(500); d.solar_spare_da = 59; raw(1); d.solar_spare_da = 60; raw(600); O(0,0); raw(1); O(60,0); S(1,2,1,7, 0,0,0,0);
    /* 충전하다 모자라면 정확히 10분 6A */
    solar_a(150); d.solar_spare_da = 0;
    for (i = 0; i < 6000; i++) { raw(1); O(60,0); }
    S(1,2,1,7, 0,0,0,0); raw(1); O(0,0); S(0,4,1,7, 0,0,0,0);
    raw(5000); O(0,0); d.solar_spare_da = 200; raw(600); O(0,0); raw(1); O(200,0);
    /* 멈췄다 다시 시작했으면 새로 10분. 여러 번 되풀이돼도 돌아올 때는 60초 */
    for (n = 0; n < 4; n++) {
        d.solar_spare_da = 30; raw(6000); O(60,0); raw(1); O(0,0); d.solar_spare_da = 200; raw(601); O(200,0);
    }
    /* 구름이 지나가면 1초에 1A씩. 잠깐 비친 것으로는 10분이 새로 시작되지 않음 */
    d.solar_spare_da = 0; raw(3000); O(60,0); d.solar_spare_da = 200; raw(10); O(70,0); d.solar_spare_da = 0; raw(3000); O(60,0); raw(1); O(0,0);
    solar_a(150); d.solar_spare_da = 0; raw(3000); d.solar_spare_da = 200; raw(900); O(200,0); d.solar_spare_da = 0; raw(3000); O(60,0); raw(1); O(0,0);
    /* 기다리는 동안: 요구를 거뒀다 돌아와도 이어 감, 다 차면 완료, 버튼은 취소, 카드는 풀기 */
    d.car_a = 1; raw(900); d.solar_spare_da = 200; raw(700); O(0,0); d.car_a = 2; raw(1); O(200,0);
    d.solar_spare_da = 0; raw(6001); O(0,0); d.car_a = 3; raw(1); S(0,3,1,7, 0,0,0,0);
    solar_a(150); d.solar_spare_da = 0; raw(6001); PA(1); d.solar_spare_da = 200; raw(700); O(0,0); PA(1); O(200,0);
    d.solar_spare_da = 0; raw(6001); TAP(7, 1); S(0,1,0,0, 0,0,0,0); d.solar_spare_da = 200; raw(700); O(0,0);
    /* 태양광으로 기다린 것은 집 여유로 쉰 횟수에 넣지 않음. 집 여유 규칙은 그대로 */
    solar_a(150);
    for (n = 0; n < 2; n++) { d.solar_spare_da = 0; raw(6001); O(0,0); d.solar_spare_da = 150; raw(601); O(150,0); }
    for (n = 0; n < 2; n++) { d.home_load_da = 400; raw(20); O(0,0); d.home_load_da = 0; raw(100); O(0,0); raw(1); O(150,0); }
    /* 이상한 입력은 남는 것이 없는 것으로 */
    solar_a(501); O(0,0); solar_a(-1); O(0,0); solar_a(150); d.solar_spare_da = 9999; raw(1); O(60,0);
    /* 모드를 켜면 바로 줄고, 끄면 천천히 오름. 기다리던 차는 끄면 바로 */
    charging_a(); d.solar_spare_da = 100; d.solar_on_a = 1; raw(1); O(100,0); d.solar_on_a = 0; raw(1); O(101,0); raw(400); O(320,0);
    solar_a(0); O(0,0); d.solar_on_a = 0; raw(1); O(320,0);
    /* 예약 시간에는 태양광과 상관없이, 시간 밖에는 태양광이 남아도 안 됨 */
    fresh(2, 0); sched(0, 1, 1380, 360); d.solar_on_a = 1; d.solar_spare_da = 300; d.clock_min = 720; TAP(7, 5); PA(300); O(0,0);
    d.solar_spare_da = 0; d.clock_min = 1380; raw(1); O(320,0); raw(7000); O(320,0);
    d.clock_min = 360; raw(1); O(0,0); d.solar_spare_da = 300; raw(300); O(0,0);
    /* 고장, 과열과 함께 */
    solar_a(200); d.temp_a_dc = 850; raw(50); O(100,0); d.temp_a_dc = 700; raw(1); O(101,0); raw(200); O(200,0);
    d.leak_a = 1; raw(1); O(0,0); d.leak_a = 0; d.solar_spare_da = 0; raw(700); S(0,4,1,7, 0,0,0,0); d.solar_spare_da = 200; raw(601); O(200,0);

    /* 두 대: 같이 충전하면 작은 쪽인 태양광에 맞춰 똑같이 */
    solar_ab(1, 0, 100); O(100,100); solar_ab(0, 1, 100); O(100,100); solar_ab(1, 0, 300); O(200,200);
    /* 모자란 차만 기다리고, 옆 차는 천천히 혼자 몫으로. 돌아올 때는 옆 차를 1초 먼저 줄임 */
    solar_ab(1, 0, 100); d.solar_spare_da = 0; raw(6000); O(60,60); raw(1); O(0,61); S(0,4,1,7, 1,2,1,8); raw(300); O(0,320);
    d.solar_spare_da = 100; raw(600); O(0,320); raw(1); O(0,100); raw(9); O(0,100); raw(1); O(100,100);
    /* 처음부터 모자란 A가 B를 막지 않음 */
    fresh(2, 2); d.solar_on_a = 1; TAP(7, 5); TAP(8, 5); d.start_btn_b = 1; PA(1); S(0,4,0,7, 1,2,1,8); O(0,320);
    /* 둘 다 태양광: 합쳐서 남는 만큼, 똑같이. 보탤 때도 합쳐서 6A */
    solar_ab(1, 1, 300); O(150,150); d.solar_spare_da = 100; raw(1); O(50,50);
    d.solar_spare_da = 0; raw(6000); O(30,30); raw(1); O(0,0); S(0,4,1,7, 0,4,1,8);
    d.solar_spare_da = 300; raw(601); O(300,0); raw(90); O(150,0); raw(9); O(150,0); raw(1); O(150,150);
    d.car_b = 3; raw(1); O(151,0); raw(200); O(300,0);

    /* 신고 7-2: 5분 + 해 1분 넘게 + 5분. 짧은 구름 여러 번도 합쳐서 */
    solar_a(150); for (n = 0; n < 10; n++) { d.solar_spare_da = 0; raw(600); O(60,0); d.solar_spare_da = 150; raw(5000); O(150,0); }
    d.solar_spare_da = 0; raw(1); O(0,0);
    /* 신고 7-3: 하루가 지나도록 충전하지 못하면 카드를 잊음 */
    for (n = 0; n < 3; n++) {
        fresh(2, 0); d.solar_on_a = 1; d.clock_min = 720; TAP(3, 5); PA(5); S(0,4,0,3, 0,0,0,0);
        if (n == 0) for (i = 721; i < 720 + 1440; i++) { d.clock_min = i % 1440; raw(600); }
        if (n == 1) { d.clock_min = 1200; raw(5); d.clock_min = 100; raw(5); d.clock_min = 719; raw(5); }
        if (n == 2) { d.clock_min = 719; raw(5); }
        S(0,4,0,3, 0,0,0,0); d.clock_min = n == 1 ? 721 : 720; raw(1); S(0,1,0,0, 0,0,0,0);
        d.solar_spare_da = 300; raw(1000); S(0,1,0,0, 0,0,0,0); PA(5); S(0,1,0,0, 0,0,0,0); TAP(3, 5); PA(1); S(1,2,1,3, 0,0,0,0);
    }
    /* 11:59에는 유효. 충전한 적이 있거나 태양광 모드가 아니면 잊지 않음 */
    fresh(2, 0); d.solar_on_a = 1; d.clock_min = 720; TAP(3, 5); PA(5); d.clock_min = 60; raw(5); d.clock_min = 719; d.solar_spare_da = 300; raw(601); S(1,2,1,3, 0,0,0,0);
    d.solar_spare_da = 0; raw(6001); d.clock_min = 720; raw(5); S(0,4,1,3, 0,0,0,0); d.solar_spare_da = 300; raw(601); S(1,2,1,3, 0,0,0,0);
    fresh(2, 0); d.home_load_da = 400; d.clock_min = 720; TAP(3, 5); PA(5); d.clock_min = 60; raw(5); d.clock_min = 720; raw(5); S(0,4,0,3, 0,0,0,0);
    /* 신고 7-4: 여유가 12A보다 적으면 태양광 쪽에 다 주고 보통 차는 쉼. 어느 순서로 걸어도 */
    solar_ab(0, 1, 400); O(200,200); d.home_load_da = 300; raw(1); O(0,100); S(0,4,1,7, 1,2,1,8); raw(3000); O(0,100);
    d.home_load_da = 281; raw(300); O(0,119); d.home_load_da = 280; raw(100); O(0,120); raw(1); O(0,60); raw(9); O(0,60); raw(1); O(60,60);
    fresh(2, 2); d.solar_on_b = 1; d.solar_spare_da = 400; d.home_load_da = 300; TAP(7, 5); PA(50); O(100,0); TAP(8, 5); PB(1); O(0,0); raw(9); O(0,0); raw(1); O(0,100); raw(500); O(0,100);
    fresh(2, 2); d.solar_on_b = 1; d.solar_spare_da = 400; d.home_load_da = 300; TAP(8, 5); PB(50); O(0,100); TAP(7, 5); PA(50); O(0,100); S(0,4,0,7, 1,2,1,8);
    d.car_b = 3; raw(1); O(100,0); S(1,2,1,7, 0,3,1,8);
    /* 양보하는 동안의 구름: 그대로 버티다 태양광 쪽이 멈추면 보통 차가 이어받음. 여유가 아주 없으면 함께 쉼 */
    solar_ab(1, 0, 400); d.home_load_da = 300; raw(5); O(100,0); d.solar_spare_da = 0; raw(6000); O(60,0); raw(1); O(0,100);
    d.solar_spare_da = 400; raw(600); O(0,100); raw(1); O(0,0); raw(10); O(100,0);
    d.home_load_da = 350; raw(20); O(0,0); d.home_load_da = 300; raw(100); O(0,0); raw(1); O(100,0);
    /* 보통 두 대, 태양광 두 대는 그대로 5A씩 */
    solar_ab(0, 0, 400); d.home_load_da = 300; raw(5); O(50,50); solar_ab(1, 1, 400); d.home_load_da = 300; raw(5); O(50,50);
    /* 신고 7-5: 태양광이 8A면 둘 다 8A. 변하면 함께 */
    fresh(2, 2); d.solar_on_b = 1; d.home_load_da = 80; d.solar_spare_da = 80; TAP(7, 5); PA(50); O(320,0); TAP(8, 5); PB(1); O(80,0); raw(10); O(80,80); raw(500); O(80,80);
    d.solar_spare_da = 120; raw(10); O(90,90); raw(100); O(120,120); d.car_b = 3; raw(1); O(121,0);
    /* 태양광 쪽이 올라가는 중에 보통 차가 붙어도 같음 */
    fresh(2, 2); d.solar_on_b = 1; d.solar_spare_da = 60; TAP(8, 5); PB(50); d.solar_spare_da = 300; raw(2); O(0,62); TAP(7, 1); PA(1); O(64,64); raw(300); O(200,200);

    /* 무작위: 태양광 상한, 보태는 시간, 집 한도, 증가 속도, 동등 */
    n = 0; srand(9); fresh(2, 2);
    {
        int k, sh = 0, buy[2] = {0,0}, on[2] = {0,0}, pof[2] = {0,0}, bought = 0;
        for (i = 0; i < 5000000; i++) {
            int fail = 0, tot = 0, lim[2], both, re[2], of[2];
            if (rand()%4000 == 0) d.car_a = rand()%3 ? 2 : rand()%4;
            if (rand()%4000 == 0) d.car_b = rand()%3 ? 2 : rand()%4;
            if (rand()%4000 == 0) d.home_load_da = rand()%3 ? 0 : rand()%450;
            if (rand()%2000 == 0) d.solar_spare_da = rand()%2 ? rand()%80 : rand()%520 - 10;
            if (rand()%20000 == 0) d.solar_on_a = rand()%3 > 0;
            if (rand()%20000 == 0) d.solar_on_b = rand()%3 > 0;
            if (rand()%30000 == 0) sched(rand()%2, rand()%2, 600, 700);
            if (rand()%5000 == 0) d.clock_min = 550 + rand()%200;
            d.start_btn_a = rand()%300 == 0; d.start_btn_b = rand()%300 == 0;
            d.card_id = rand()%800 ? 0 : 1 + rand()%4;
            ctrl_step(&d, &o); checks++;
            sh = d.solar_spare_da < 0 || d.solar_spare_da > 500 ? 0 : d.solar_spare_da;
            re[0] = o.relay_a; re[1] = o.relay_b; of[0] = o.offer_a_da; of[1] = o.offer_b_da;
            for (k = 0; k < 2; k++) {
                int son = k ? d.sched_on_b : d.sched_on_a, open = son && d.clock_min >= 600 && d.clock_min < 700;
                if (re[k] && son && !open) fail = 1;
                lim[k] = (k ? d.solar_on_b : d.solar_on_a) && !open;
                if (re[k] && lim[k]) { tot += of[k]; if (sh < 60 && !on[k]) fail = 2; }
                if (re[k] && on[k] && of[k] > pof[k] + 1) fail = 3;
                if (re[k] != (of[k] > 0) || (re[k] && of[k] < 30)) fail = 4;
                n += re[k];
            }
            if (tot > (sh < 60 ? 60 : sh)) fail = 5;
            for (k = 0; k < 2; k++) {
                buy[k] = !re[k] ? 0 : buy[k] + (lim[k] && sh < 60);
                if (buy[k] > 6000 && lim[k] && sh < 60) fail = 6;
                if (!lim[k]) buy[k] = 0;
            }
            bought += tot > 0 && sh < 60;
            both = re[0] && re[1];
            if (both && lim[0] == lim[1] && lim[0] && of[0] != of[1]) fail = 7;
            if (both && lim[0] != lim[1] && of[0] != of[1] && on[0] + on[1] < 2) fail = 9;
            if (both && lim[0] != lim[1] && sh >= 60 && 400 - d.home_load_da < 120) fail = 10;
            if ((re[0] || re[1]) && of[0] + of[1] > 400 - d.home_load_da) fail = 8;
            for (k = 0; k < 2; k++) { on[k] = re[k]; pof[k] = of[k]; }
            if (fail) { fails++; printf("solar random %d: %d (%d %d)\n", i, fail, of[0], of[1]); break; }
        }
        printf("solar random: %d charging, %d on bought power\n", n, bought);
    }
}

/* ---- 우선 충전(요청 8) ---- */
#define PRA(n) do { d.prio_btn_a = 1; raw(1); d.prio_btn_a = 0; raw((n) - 1); } while (0)
#define PRB(n) do { d.prio_btn_b = 1; raw(1); d.prio_btn_b = 0; raw((n) - 1); } while (0)
#define P(a, b) do { checks++; if (o.prio_a != (a) || o.prio_b != (b)) { fails++; \
    printf("line %d: prio %d/%d\n", __LINE__, (int)o.prio_a, (int)o.prio_b); } } while (0)
static void night_a(int now)    /* A에 23:00~06:00 예약 */
{
    fresh(2, 0); d.clock_min = now; sched(0, 1, 1380, 360); raw(1); TAP(7, 5);
}
static void prio(void)
{
    int i;
    /* 두 배로 나눔. 옆 차를 먼저 줄이고 1초 뒤부터 천천히 올린다. 떼거나 다시 눌러도 그대로 */
    charging_ab(); raw(300); O(200,200); P(0,0);
    PRA(1); P(1,0); O(200,100); raw(9); O(200,100); raw(1); O(201,100); raw(300); O(267,133); P(1,0);
    PRA(100); O(267,133); P(1,0);
    /* B를 누르면 옮겨 감. 함께 누르면 A. 한쪽이 다 차면 남은 차가 다 받음 */
    PRB(1); P(0,1); O(66,133); raw(300); O(133,267);
    d.prio_btn_b = 1; PRA(1); d.prio_btn_b = 0; P(1,0); O(133,66); raw(300); O(267,133);
    d.car_b = 3; raw(1); P(1,0); O(267,0); raw(300); O(320,0);
    d.car_a = 3; raw(1); P(0,0); O(0,0); d.car_a = 2; raw(100); P(0,0); O(0,0);
    /* B도 같음. 케이블이나 온도 때문에 못 받는 것은 옆 차에 */
    charging_ab(); PRB(300); O(133,267); d.cable_b_da = 100; raw(300); O(300,100);
    d.cable_b_da = 320; raw(400); O(133,267); d.temp_b_dc = 810; raw(1); O(133,133);
    raw(300); O(267,133); d.temp_b_dc = 749; raw(400); O(133,267);
    d.cable_a_da = 80; raw(300); O(80,320); d.home_load_da = 100; raw(100); O(80,220);
    /* 둘 다 6A를 못 받으면 우선 쪽이 다 받음 */
    d.cable_a_da = 320; d.home_load_da = 300; raw(100); O(0,100); d.home_load_da = 341; raw(1); O(0,0); P(0,1);
    /* 나중에 온 차, 나중에 붙는 우선 차 */
    charging_a(); PRA(5); O(320,0); d.car_b = 2; TAP(8, 5); PB(1); O(267,0); raw(9); O(267,0); raw(1); O(267,133);
    charging_a(); d.car_b = 2; TAP(8, 5); d.start_btn_b = 1; PRB(1); P(0,1); O(133,0); raw(10); O(133,267);
    /* 뜨거운 채로 시작 */
    charging_a(); d.car_b = 2; d.temp_b_dc = 820; TAP(8, 5); d.start_btn_b = 1; PRB(300); O(267,133);
    /* 카드나 충전 요청이 없으면 듣지 않음 */
    fresh(2, 0); PRA(10); P(0,0); O(0,0); TAP(7, 5); PRA(10); P(0,0); O(0,0); PA(1); O(320,0); P(0,0);
    fresh(3, 0); TAP(7, 5); PRA(10); P(0,0); S(0,3,0,0, 0,0,0,0);
    fresh(1, 0); TAP(7, 5); PA(5); PRA(1); P(1,0); raw(700); P(0,0); S(0,1,0,0, 0,0,0,0);
    /* 켜지기 전부터 눌려 있던 버튼은 무시 */
    ctrl_init(); d.prio_btn_a = 1; d.car_a = 2; raw(1); TAP(7, 5); PA(5); P(0,0); d.prio_btn_a = 0; raw(1); PRA(1); P(1,0);
    /* 멈추기: 카드, 뽑기, 요구 거두기, 과전류 */
    charging_a(); PRA(5); d.stop_btn_a = 1; raw(5); P(1,0); TAP(7, 1); P(0,0); S(0,1,0,0, 0,0,0,0);
    charging_a(); PRA(5); d.car_a = 1; raw(1); P(0,0); d.car_a = 2; raw(5); O(0,0);
    charging_a(); PRA(5); d.meas_a_da = 340; raw(60); P(0,0); O(0,0);
    /* 고장은 우선을 풀지 않음 */
    charging_a(); PRA(5); leak_once(); raw(5); P(1,0); O(320,0);
    /* 예약: 시간 밖에서도 바로, 시작과 끝 시각을 넘겨서도 계속 */
    night_a(1140); O(0,0); PRA(1); P(1,0); O(320,0);
    d.clock_min = 1380; raw(50); O(320,0); d.clock_min = 360; raw(50); O(320,0); P(1,0);
    d.car_a = 3; raw(1); P(0,0); d.car_a = 2; raw(50); O(0,0);
    /* 예약 시간 밖에서 끝나면 예약이 되살아남 */
    night_a(1140); PRA(50); d.car_a = 1; raw(1); P(0,0); d.car_a = 2; raw(500); O(0,0); d.clock_min = 1380; raw(1); O(320,0); P(0,0);
    /* 우선으로 걸었지만 아직 못 받는 차를 정지하면 그날 밤은 건너뜀 */
    night_a(1140); d.home_load_da = 400; PRA(5); P(1,0); O(0,0); d.stop_btn_a = 1; raw(1); P(0,0); d.home_load_da = 0;
    d.clock_min = 1380; raw(300); O(0,0); d.clock_min = 360; raw(5); d.clock_min = 1380; raw(1); O(320,0);
    /* 예약 시간 안에서 카드로 멈추면 다음 날 다시 */
    night_a(1380); O(320,0); PRA(5); P(1,0); TAP(7, 5); O(0,0); d.clock_min = 360; raw(5); O(0,0); d.clock_min = 1380; raw(1); O(320,0);
    /* 우선 중에 예약을 꺼도 그대로 */
    night_a(1140); PRA(50); d.sched_on_a = 0; raw(50); P(1,0); O(320,0);
    /* 옆 예약에 맡겨진 카드를 우선 버튼으로 가져옴 */
    fresh(2, 0); d.clock_min = 1140; sched(0, 1, 1380, 360); sched(1, 1, 1380, 360); raw(5); d.car_b = 2; raw(1);
    TAP(7, 5); S(0,1,0,0, 0,4,0,7); PRA(1); S(1,2,1,7, 0,1,0,0); P(1,0);
    /* 태양광: 기다리던 차가 바로, 충전 중이면 천천히 */
    solar_a(0); O(0,0); PRA(1); O(320,0); P(1,0);
    solar_a(150); PRA(1); O(151,0); raw(300); O(320,0); d.solar_spare_da = 0; raw(7000); O(320,0);
    /* 옆 차는 태양광 모드 그대로. 우선 차가 나머지를 다 받음 */
    solar_ab(0, 1, 80); PRA(400); O(320,80); d.solar_spare_da = 500; raw(400); O(267,133);
    solar_ab(1, 1, 200); O(100,100); PRB(400); O(133,267); d.solar_spare_da = 0; raw(6100); O(0,320);
    /* 양보하고 쉬던 보통 차 */
    fresh(2, 2); d.solar_on_b = 1; d.solar_spare_da = 300; d.home_load_da = 300; TAP(7, 5); PA(50); TAP(8, 5); PB(700);
    O(0,100); PRA(1); O(0,0); raw(9); O(0,0); raw(1); O(100,0); raw(5000); O(100,0);
    /* 신고 8-1: 15A면 우선 쪽이 다 받고 옆 차는 풀릴 때까지 쉼. 풀리면 바로 이어 감 */
    charging_ab(); d.home_load_da = 250; raw(100); O(75,75); PRA(1); O(76,0); S(1,2,1,7, 0,4,1,8);
    raw(74); O(150,0); raw(20000); O(150,0); d.car_a = 3; raw(2); O(0,150); P(0,0);
    /* 여러 번 옮겨도 마지막에 누른 쪽이 1초 뒤에 이어받고, 풀리면 5분을 채우지 않고 이어 감 */
    charging_ab(); d.home_load_da = 250; raw(100);
    for (i = 0; i < 4; i++) { PRA(100); O(150,0); P(1,0); PRB(100); O(0,150); P(0,1); }
    d.car_b = 3; raw(2); O(150,0);
    /* 경계 18A. 여유가 10초 돌아오면 다시 2:1. 케이블이 작아 남으면 옆 차도 충전 */
    charging_ab(); d.home_load_da = 220; PRA(300); O(120,60); d.home_load_da = 221; raw(1); O(120,0); raw(300); O(179,0);
    d.home_load_da = 220; raw(95); O(180,0); raw(100); O(120,60);
    charging_ab(); d.home_load_da = 250; d.cable_a_da = 80; PRA(300); O(80,70);
    /* 쉬던 옆 차가 나중에 와도 우선 쪽은 그대로 */
    charging_a(); d.home_load_da = 250; PRA(100); d.car_b = 2; TAP(8, 5); PB(500); O(150,0); S(1,2,1,7, 0,4,0,8);
    /* 신고 8-2: 우선을 뺏긴 차는 예약과 태양광 설정이 되살아남 */
    fresh(2, 2); d.clock_min = 1140; sched(0, 1, 1380, 360); raw(1); TAP(7, 5); PRA(50); O(320,0); TAP(8, 5); PB(50); O(267,133);
    PRB(1); P(0,1); O(0,133); raw(300); O(0,320); d.clock_min = 1380; raw(100); O(133,267);
    solar_ab(1, 0, 80); PRA(400); O(267,133); PRB(400); O(80,320);
    /* 요청이 없는 쪽을 누르면 옮겨 가지 않음 */
    charging_a(); PRA(5); d.car_b = 2; PRB(5); P(1,0); O(320,0);
    /* 신고 8-3: 세 번째 고장이면 풀림. 그동안 눌러도 안 걸리고, 리셋하면 우선 없이 이어 감 */
    charging_ab(); PRA(300); leak_once(); raw(5); P(1,0); leak_once(); raw(5); P(1,0);
    d.leak_a = 1; raw(1); flt(__LINE__, 1, 1, 0, 0); P(0,0); d.leak_a = 0; raw(700); PRA(5); P(0,0);
    d.service_key = d.reset_btn = 1; raw(1); d.service_key = d.reset_btn = 0; raw(400); O(200,200); P(0,0);
    /* 무작위 */
    {
        int both = 0, on[2] = {0,0}, pof[2] = {0,0}, hot[2] = {0,0}, k, hist[2][10] = {{0}};
        srand(8); fresh(2, 2); d.clock_min = 550;
        for (i = 0; i < 4000000; i++) {
            int re[2], of[2], pr[2], cab[2], us[2], fail = 0, room, j, cabch = 0;
            if (rand()%4000 == 0) d.car_a = rand()%4 ? 2 : rand()%4;
            if (rand()%4000 == 0) d.car_b = rand()%4 ? 2 : rand()%4;
            if (rand()%4000 == 0) d.home_load_da = rand()%2 ? 0 : rand()%360;
            if (rand()%4000 == 0) d.solar_spare_da = rand()%500;
            if (rand()%9000 == 0) d.solar_on_a = rand()%2;
            if (rand()%9000 == 0) d.solar_on_b = rand()%2;
            if (rand()%9000 == 0) sched(rand()%2, rand()%2, 600, 700);
            if (rand()%5000 == 0) d.clock_min = 550 + rand()%200;
            if (rand()%9000 == 0) { d.cable_a_da = 60 + rand()%261; cabch = 1; }
            if (rand()%9000 == 0) { d.cable_b_da = 60 + rand()%261; cabch = 1; }
            if (rand()%3000 == 0) d.temp_a_dc = 600 + rand()%290;
            if (rand()%3000 == 0) d.temp_b_dc = 600 + rand()%290;
            d.start_btn_a = rand()%300 == 0; d.start_btn_b = rand()%300 == 0;
            d.leak_a = rand()%9000 == 0; d.leak_b = rand()%9000 == 0; d.service_key = 1; d.reset_btn = rand()%2000 == 0;
            d.prio_btn_a = rand()%900 == 0; d.prio_btn_b = rand()%900 == 0;
            d.card_id = rand()%900 ? 0 : 1 + rand()%4;
            /* 카드로 멈춘 바로 그 주기에 새로 걸면 새 충전이라 1초에 1A 규칙을 볼 수 없으므로 겹치지 않게 한다 */
            if (d.card_id) d.prio_btn_a = d.prio_btn_b = d.start_btn_a = d.start_btn_b = 0;
            ctrl_step(&d, &o); checks++;
            if (cabch) for (k = 0; k < 2; k++) for (j = 0; j < 10; j++) hist[k][j] = 0;
            re[0] = o.relay_a; re[1] = o.relay_b; of[0] = o.offer_a_da; of[1] = o.offer_b_da;
            pr[0] = o.prio_a; pr[1] = o.prio_b; us[0] = o.user_a; us[1] = o.user_b;
            cab[0] = d.cable_a_da; cab[1] = d.cable_b_da; room = 400 - d.home_load_da;
            if ((re[0] || re[1]) && of[0] + of[1] > room) fail = 1;
            for (k = 0; k < 2; k++) {
                int temp = k ? d.temp_b_dc : d.temp_a_dc, car = k ? d.car_b : d.car_a;
                int son = k ? d.sched_on_b : d.sched_on_a, open = d.clock_min >= 600 && d.clock_min < 700;
                if (temp > 800) hot[k] = 1; else if (temp < 750) hot[k] = 0;
                if (pr[k] && (!us[k] || car == 0 || car == 3)) fail = 2;
                if (re[k] != (of[k] > 0) || of[k] > cab[k]) fail = 3;
                if (re[k] && on[k] && !cabch && of[k] > pof[k] + 1) fail = 4;
                if (re[k] && son && !open && !pr[k]) fail = 5;
                if (re[k] && (k ? d.solar_on_b : d.solar_on_a) && !(son && open) && !pr[k] &&
                    of[k] > (d.solar_spare_da > 60 ? d.solar_spare_da : 60)) fail = 6;
                /* 옆 차가 1초 늦게 줄여도 집 한도를 넘지 않게 올린다 */
                if (pr[0] != pr[1] && re[0] && re[1] && on[0] && on[1] && of[k] > pof[k])
                    for (j = 0; j < 10; j++) if (of[k] + hist[1-k][j] > room) fail = 7;
            }
            if (re[0] && re[1]) {
                int p = pr[1];
                both++;
                if (pr[0] != pr[1] && of[p] < 2 * of[1-p] && of[p] < cab[p] && !hot[p] && of[1-p] > 60) fail = 8;
            }
            if (pr[0] && pr[1]) fail = 9;
            if ((pr[0] && o.need_reset_a) || (pr[1] && o.need_reset_b)) fail = 10;
            if (re[0] && re[1] && (pr[0] || pr[1]) && (of[0] < 60 || of[1] < 60)) fail = 11;
            for (k = 0; k < 2; k++) { hist[k][i % 10] = re[k] ? of[k] : 0; on[k] = re[k]; pof[k] = of[k]; }
            if (fail) { fails++; printf("prio random %d: %d (%d %d) prio %d %d room %d\n", i, fail, of[0], of[1], pr[0], pr[1], room); break; }
        }
        printf("prio random: %d both charging\n", both);
    }
}

/* ---- 정전(요청 9) ---- */
/* 지금 출력을 기록으로 남기고 min분 정전됐다가 다시 켠다. 시계도 그만큼 간다. 첫 주기는 아직 돌리지 않는다 */
static void outage(int min)
{
    d.saved_ok = 1; d.outage_min = min; d.clock_min = (d.clock_min + min) % 1440;
    d.saved_lamp_a = o.lamp_a; d.saved_user_a = o.user_a; d.saved_prio_a = o.prio_a;
    d.saved_fault_a = o.fault_a; d.saved_need_reset_a = o.need_reset_a;
    d.saved_lamp_b = o.lamp_b; d.saved_user_b = o.user_b; d.saved_prio_b = o.prio_b;
    d.saved_fault_b = o.fault_b; d.saved_need_reset_b = o.need_reset_b;
    ctrl_init();
}
static void leak3(void) { leak_once(); raw(5); leak_once(); raw(5); d.leak_a = 1; raw(1); d.leak_a = 0; raw(700); }

static void power(void)
{
    int i;
    /* 한 대: 첫 주기부터 잠기고 기다리는 중, 정확히 5분 뒤 시작. 멈출 수 있는 것은 그 카드뿐 */
    charging_a(); outage(60); raw(1); S(0,4,1,7, 0,0,0,0); raw(2999); S(0,4,1,7, 0,0,0,0); raw(1); S(1,2,1,7, 0,0,0,0); O(320,0);
    charging_a(); outage(60); raw(100); d.stop_btn_a = 1; raw(5); PA(5); TAP(9, 5); S(0,4,1,7, 0,0,0,0); raw(2885); O(0,0); raw(1); O(320,0);
    charging_a(); outage(60); raw(100); TAP(7, 1); S(0,1,0,0, 0,0,0,0); raw(7000); O(0,0);
    /* 멈춘 뒤 새로 걸면 바로 */
    charging_a(); outage(60); raw(100); TAP(7, 5); TAP(8, 5); PA(1); S(1,2,1,8, 0,0,0,0);
    /* 전원이 들어올 때 이미 대고 있던 카드는 멈추지 않음 */
    charging_a(); outage(60); d.card_id = 7; raw(1); S(0,4,1,7, 0,0,0,0);
    /* 두 대: 1분 간격. A가 먼저, B가 우선이면 B가 먼저 */
    charging_ab(); outage(60); raw(3000); O(0,0); raw(1); O(320,0); raw(580); O(320,0); raw(19); O(200,0); raw(1); O(200,200);
    charging_ab(); PRB(300); O(133,267); outage(5); raw(3000); O(0,0); P(0,1); raw(1); O(0,320); raw(599); S(0,4,1,7, 1,2,1,8); raw(1); S(1,2,1,7, 1,2,1,8); P(0,1);
    /* 먼저 붙은 차가 금방 끝나도 간격은 지킴 (줄일 전류가 없으면 1초까지 당겨질 수 있음) */
    charging_ab(); outage(60); raw(3101); O(320,0); d.car_a = 3; raw(480); O(0,0); raw(20); O(0,320);
    /* A가 아직 준비되지 않으면 B는 5분에, A는 준비되면. 60초가 지나도 취소되지 않음 */
    charging_ab(); outage(60); d.car_a = 1; raw(3001); O(0,320); raw(5000); S(0,4,1,7, 1,2,1,8); d.car_a = 2; raw(12); O(200,200);
    /* 여유가 없으면 쉬다가, 돌아오면 1분 간격 */
    charging_ab(); outage(60); d.home_load_da = 400; raw(4000); O(0,0); d.home_load_da = 0; raw(100); O(0,0); raw(1); O(320,0); raw(599); O(200,0); raw(1); O(200,200);
    /* 새로 온 차는 기다리지 않음 */
    charging_a(); outage(60); d.car_b = 2; raw(5); TAP(8, 5); PB(1); O(0,320); raw(2995); O(0,200); raw(10); O(200,200);
    /* 기록이 없거나 깨졌거나 차를 뺐으면 이어서 하지 않음 */
    charging_a(); outage(60); d.saved_ok = 0; raw(7000); S(0,1,0,0, 0,0,0,0);
    charging_a(); outage(60); d.saved_user_a = 51; raw(7000); S(0,1,0,0, 0,0,0,0);
    charging_a(); outage(60); d.car_a = 0; raw(5); S(0,0,0,0, 0,0,0,0); d.car_a = 2; raw(7000); S(0,1,0,0, 0,0,0,0);
    /* 이어서 하는 것은 한 번뿐 */
    charging_a(); outage(60); raw(3001); TAP(7, 7000); S(0,1,0,0, 0,0,0,0);
    /* 5분을 기다리는 사이에 또 정전 */
    charging_a(); outage(60); raw(500); outage(3); raw(3000); O(0,0); raw(1); O(320,0);
    /* 다 찬 차와 안 건 차 */
    charging_a(); d.car_a = 3; raw(5); outage(60); raw(1); S(0,3,1,7, 0,0,0,0); d.car_a = 2; raw(7000); S(0,3,1,7, 0,0,0,0); TAP(7, 1); S(0,3,0,0, 0,0,0,0);
    charging_a(); outage(60); d.car_a = 3; raw(7000); S(0,3,1,7, 0,0,0,0);
    fresh(2, 0); outage(60); raw(7000); S(0,1,0,0, 0,0,0,0);
    /* 고장: 원인이 없어지고 1분 뒤에 풀리고 5분에 이어 감. 리셋 대기는 그대로, 리셋하면 카드 없이 */
    charging_a(); leak_once(); d.leak_a = 1; raw(1); d.leak_a = 0; outage(60); raw(1); F(1,0,0,0); S(0,4,0,7, 0,0,0,0); raw(599); F(1,0,0,0); raw(1); F(0,0,0,0); S(0,4,1,7, 0,0,0,0); raw(2399); O(0,0); raw(1); O(320,0);
    charging_a(); leak3(); outage(60); raw(1); F(1,1,0,0); raw(20000); F(1,1,0,0); O(0,0); d.service_key = d.reset_btn = 1; raw(1); d.service_key = d.reset_btn = 0; F(0,0,0,0); raw(5); O(320,0);
    charging_a(); leak3(); outage(60); d.service_key = d.reset_btn = 1; raw(5); F(1,1,0,0); d.service_key = d.reset_btn = 0; raw(1); d.service_key = d.reset_btn = 1; raw(1); d.service_key = d.reset_btn = 0; F(0,0,0,0);
    raw(2993); O(0,0); raw(1); O(320,0);
    fresh(2, 0); d.saved_ok = 1; d.saved_need_reset_a = 1; d.saved_fault_a = 2; ctrl_init(); d.car_a = 0; raw(700); F(2,1,0,0); d.car_a = 2; raw(5); F(2,1,0,0);
    /* 예약: 01:00~02:00 정전이면 06:00이 아니라 07:00까지. 다음 날은 원래대로 */
    night_a(1380); d.clock_min = 60; raw(5); outage(60); raw(3000); O(0,0); raw(1); O(320,0);
    d.clock_min = 360; raw(5); O(320,0); d.clock_min = 419; raw(5); O(320,0); d.clock_min = 420; raw(1); O(0,0);
    raw(500); O(0,0); d.clock_min = 1380; raw(1); O(320,0); d.clock_min = 359; raw(5); O(320,0); d.clock_min = 360; raw(1); O(0,0);
    /* 끝 시각이 지나서 들어와도 남아 있던 한 시간을 채움 (05:00~09:00 정전, 10:00까지) */
    night_a(1380); d.clock_min = 300; raw(5); outage(240); raw(3001); O(320,0); d.clock_min = 599; raw(5); O(320,0); d.clock_min = 600; raw(1); O(0,0);
    /* 늘어난 시간은 그 충전만: 카드로 멈추거나 다 차거나 뽑으면 끝 */
    night_a(1380); d.clock_min = 300; raw(5); outage(240); raw(3001); TAP(7, 5); TAP(7, 5); PA(5); raw(500); O(0,0); S(0,4,0,7, 0,0,0,0); d.clock_min = 1380; raw(1); O(320,0);
    night_a(1380); d.clock_min = 300; raw(5); outage(240); raw(3001); d.car_a = 3; raw(5); d.car_a = 2; PA(50); O(0,0);
    /* 며칠 정전: 25시간이면 다음 날 밤 예약 안 */
    night_a(1380); raw(5); outage(1500); raw(3001); O(320,0); d.clock_min = 360; raw(5); O(320,0); d.clock_min = 420; raw(1); O(0,0);
    /* 낮에 예약을 기다리던 차: 낮에는 안 하고 밤에 카드 없이. 잠기지 않음 */
    night_a(1140); S(0,4,0,7, 0,0,0,0); outage(30); raw(7000); S(0,4,0,7, 0,0,0,0); d.clock_min = 1380; raw(1); O(320,0);
    d.clock_min = 360; raw(5); O(0,0);
    /* 기다리던 사이에 예약 시각이 되면 5분 뒤에. 전기를 못 받던 차의 끝 시각은 늘지 않음 */
    night_a(1140); outage(300); raw(3000); O(0,0); raw(1); O(320,0); d.clock_min = 360; raw(1); O(0,0);
    /* 충전하고 끝난 밤, 다 찬 차: 그날 밤은 다시 안 하고 다음 밤에 */
    night_a(1380); d.car_a = 3; raw(5); outage(10); d.car_a = 2; raw(7000); O(0,0); d.clock_min = 360; raw(5); d.clock_min = 1380; raw(1); O(320,0);
    /* 리셋 대기 중 정전, 다음 예약 시간 안에서 리셋: 저절로는 안 하고 시작 버튼으로 */
    night_a(1380); leak3(); d.clock_min = 360; raw(5); outage(1080); raw(4000); F(1,1,0,0); d.service_key = d.reset_btn = 1; raw(1); d.service_key = d.reset_btn = 0; raw(500); O(0,0); PA(1); O(320,0);
    /* 우선: 예약 시간 밖에서도 이어 감 */
    night_a(1140); PRA(50); outage(60); raw(3001); O(320,0); P(1,0);
    /* 태양광: 해가 있으면 5분에, 없으면 60초 이어질 때까지. 남는 것까지만 */
    solar_a(100); raw(5); outage(60); raw(3000); O(0,0); raw(1); O(100,0);
    solar_a(100); raw(5); outage(60); d.solar_spare_da = 0; raw(9000); S(0,4,1,7, 0,0,0,0); d.solar_spare_da = 100; raw(600); O(0,0); raw(1); O(100,0);
    /* 신고 1~8의 시나리오는 정전 뒤에도 그대로: 과전류 */
    charging_a(); outage(60); raw(3001); d.meas_a_da = 340; raw(50); O(320,0); raw(1); O(0,0); raw(7000); O(0,0);

    /* 신고 9-1: 둘 다 예약이면 먼저 끝나는 차부터 1분 간격. 끝이 같으면 A, 우선이 걸리면 우선부터 */
    for (i = 0; i < 6; i++) {
        /* 0 B가 먼저 끝남, 1 A가 먼저 끝남, 2 같음, 3 A가 우선, 4 끝 시각을 넘겨 들어옴, 5 B만 예약 */
        int bfirst = i == 0 || i == 4;
        fresh(2, 2); d.clock_min = 1380;
        TAP(7, 5); PA(50); TAP(8, 5); PB(50); O(200,200);
        if (i != 5) sched(0, 1, 1380, i == 1 ? 240 : i == 2 ? 300 : 360);
        sched(1, 1, 1380, 300); raw(5);
        if (i == 3) PRA(50);
        d.clock_min = 120; raw(5); outage(i == 4 ? 300 : 30);
        raw(3000); O(0,0); raw(1); O(bfirst ? 0 : 320, bfirst ? 320 : 0); raw(599);
        checks++; if (o.relay_a + o.relay_b != 1) { fails++; printf("line %d: gap %d\n", __LINE__, i); }
        raw(1); checks++; if (o.relay_a + o.relay_b != 2) { fails++; printf("line %d: gap %d\n", __LINE__, i); }
    }
    /* 신고 9-2: 기다리는 동안 시작한 카드를 대고 시작을 눌러도 5분에 시작. 같은 주기, 두 번 대기, 차가 늦게 준비됨 */
    charging_a(); outage(60); raw(100); TAP(7, 20); S(0,1,0,0, 0,0,0,0); PA(1); S(0,4,0,7, 0,0,0,0); raw(2879); O(0,0); raw(1); S(1,2,1,7, 0,0,0,0);
    charging_a(); outage(60); raw(100); d.start_btn_a = 1; TAP(7, 1); S(0,4,0,7, 0,0,0,0); raw(2899); O(0,0); raw(1); O(320,0);
    charging_a(); outage(60); raw(100); TAP(7, 20); TAP(7, 20); PA(2860); O(0,0); raw(1); O(320,0);
    charging_a(); outage(60); raw(100); PA(20); TAP(7, 20); PA(20); TAP(7, 20); PA(2820); O(0,0); raw(1); O(320,0);
    charging_a(); outage(60); d.car_a = 1; raw(100); TAP(7, 20); PA(2000); d.car_a = 2; raw(880); O(0,0); raw(1); O(320,0);
    /* 옆에 쓸 카드를 먼저 댔어도 마지막에 댄 카드로 */
    charging_a(); outage(60); raw(100); TAP(8, 20); TAP(7, 20); PA(1); S(0,4,0,7, 0,0,0,0);
    /* 두 대 간격도 그대로 */
    charging_ab(); outage(60); raw(100); TAP(7, 20); PA(2880); O(0,0); raw(1); O(320,0); raw(599); O(200,0); raw(1); O(200,200);
    /* 대기만 하고 누르지 않으면 멈춘 것. 5분이 지난 뒤의 버튼도, 뽑았다 꽂은 차의 버튼도 듣지 않음 */
    charging_a(); outage(60); raw(100); TAP(7, 3500); S(0,1,0,0, 0,0,0,0); PA(500); S(0,1,0,0, 0,0,0,0);
    charging_a(); outage(60); raw(100); TAP(7, 20); d.car_a = 0; raw(5); d.car_a = 2; raw(5); PA(4000); S(0,1,0,0, 0,0,0,0);
    /* 예약: 시간 안, 늦춘 시간. 늦춘 시간은 다른 카드에는 주지 않음 */
    night_a(1380); raw(5); outage(60); raw(100); TAP(7, 20); PA(2880); O(0,0); raw(1); O(320,0);
    night_a(1380); d.clock_min = 300; raw(5); outage(240); raw(100); TAP(7, 20); PA(2880); O(0,0); raw(1); O(320,0); d.clock_min = 600; raw(1); O(0,0);
    night_a(1380); d.clock_min = 300; raw(5); outage(240); raw(100); TAP(7, 20); TAP(8, 5);
    for (i = 0; i < 4000; i++) { if (i == 0) d.start_btn_a = 1; raw(1); O(0,0); }
    night_a(1380); d.clock_min = 300; raw(5); outage(240); raw(100); TAP(7, 4000); S(0,4,0,7, 0,0,0,0); d.clock_min = 1380; raw(1); O(320,0);

    /* 무작위: 임의의 상태에서 정전시키고 켠 뒤 10분을 본다 */
    {
        int n, k, resumed = 0;
        srand(9);
        for (n = 0; n < 1500; n++) {
            int chg[2], nr[2], us[2], onat[2] = {-1,-1}, begin_, now0, so[2], win = 0, fail = 0;
            fresh(2, 2); d.clock_min = rand()%1440;
            if (rand()%2) sched(0, 1, rand()%1440, rand()%1440);
            if (rand()%2) sched(1, 1, rand()%1440, rand()%1440);
            for (i = 0; i < 3000; i++) {
                d.card_id = rand()%200 ? 0 : 1 + rand()%4;
                d.start_btn_a = rand()%100 == 0; d.start_btn_b = rand()%100 == 0;
                d.prio_btn_a = rand()%1500 == 0; d.prio_btn_b = rand()%1500 == 0;
                d.leak_a = rand()%2500 == 0; d.leak_b = rand()%2500 == 0;
                if (rand()%3000 == 0) d.car_a = rand()%4;
                if (rand()%300 == 0) d.clock_min = (d.clock_min + 1) % 1440;
                ctrl_step(&d, &o);
            }
            d.prio_btn_a = d.prio_btn_b = d.leak_a = d.leak_b = 0; d.start_btn_a = d.start_btn_b = 0; d.card_id = 0;
            chg[0] = o.lamp_a == 2; chg[1] = o.lamp_b == 2; nr[0] = o.need_reset_a; nr[1] = o.need_reset_b;
            us[0] = o.user_a; us[1] = o.user_b; so[0] = d.sched_on_a && !o.prio_a; so[1] = d.sched_on_b && !o.prio_b;
            begin_ = d.clock_min;
            outage(rand()%3 ? rand()%600 : rand()%10001); now0 = d.clock_min;
            for (i = 0; i < 6100; i++) {
                int re[2];
                d.clock_min = (now0 + i / 600) % 1440;
                ctrl_step(&d, &o); checks++;
                re[0] = o.relay_a; re[1] = o.relay_b;
                if (o.need_reset_a != nr[0] || o.need_reset_b != nr[1]) fail = 1;
                if (o.offer_a_da + o.offer_b_da > 400) fail = 2;
                for (k = 0; k < 2; k++) {
                    int st = k ? d.sched_start_b_min : d.sched_start_a_min, en = k ? d.sched_end_b_min : d.sched_end_a_min;
                    int len = (en - st + 1440) % 1440, in_ = (d.clock_min - st + 1440) % 1440 < len;
                    int left = len - (begin_ - st + 1440) % 1440;       /* 정전 때 남아 있던 시간 */
                    int ok = !so[k] || in_ || (chg[k] && left > i / 600);
                    if (re[k] && (i < 3000 || !us[k] || !ok)) fail = 3;
                    if (re[k] && onat[k] < 0) onat[k] = i;
                    if (i == 6000 && chg[k] && ok && !re[k]) fail = 4;
                }
                if (onat[0] >= 0 && onat[1] >= 0 && abs(onat[0] - onat[1]) < 600) fail = 5;
                if (fail) { fails++; printf("power random %d/%d: %d\n", n, i, fail); break; }
            }
            resumed += onat[0] >= 0; win += onat[1] >= 0; resumed += win;
        }
        printf("power random: %d resumed\n", resumed);
    }
}

/* ---- 정비 모드(요청 10) ---- */
static void svc(int line, int s, int a, int b)
{
    checks++;
    if (o.service_on != s || o.test_on_a != a || o.test_on_b != b) {
        fails++; printf("line %d: service %d/%d/%d\n", line, (int)o.service_on, (int)o.test_on_a, (int)o.test_on_b);
    }
}
#define V(s, a, b) svc(__LINE__, s, a, b)
#define TA(n) do { d.test_btn_a = 1; raw(1); d.test_btn_a = 0; raw((n) - 1); } while (0)
#define TB(n) do { d.test_btn_b = 1; raw(1); d.test_btn_b = 0; raw((n) - 1); } while (0)
#define KEY() do { d.service_key = 1; raw(1); } while (0)
static void service(void)
{
    int i, n = 0, cust = 0;
    /* 차, 카드, 케이블 상태와 상관없이 정확히 2분. 끝나면 잠금도 풀림 */
    for (i = 0; i < 4; i++) {
        fresh(i, 0); if (i == 0) d.cable_a_da = 0;
        d.sched_on_a = i == 1; d.sched_start_a_min = 100; d.sched_end_a_min = 200; d.clock_min = 720; d.solar_on_a = 1;
        KEY(); V(1,0,0); TA(1); V(1,1,0); O(60,0); S(1,2,1,0, 0,0,0,0);
        raw(1199); V(1,1,0); O(60,0); raw(1); V(1,0,0); O(0,0); checks++;
        if (o.lock_a || o.user_a || o.relay_a || o.fault_a) { fails++; printf("after test %d\n", i); }
    }
    /* 열쇠 없이는 안 됨. 열쇠보다 먼저 누르고 있던 버튼도. 열쇠를 돌려놓으면 끝 */
    fresh(0, 0); TA(5); V(0,0,0); d.test_btn_a = 1; raw(5); KEY(); raw(5); V(1,0,0); O(0,0);
    d.test_btn_a = 0; raw(1); TA(100); V(1,1,0); d.service_key = 0; raw(1); V(0,0,0); O(0,0); KEY(); raw(50); O(0,0);
    /* 누르고 있어도, 도중에 또 눌러도 2분 */
    fresh(0, 0); KEY(); d.test_btn_a = 1; raw(500); d.test_btn_a = 0; raw(1); TA(699); O(60,0); raw(1); O(0,0);
    /* 정지: 바로 끝남. 누른 동안은 시작도 안 됨. 다른 커넥터의 정지는 상관없음 */
    fresh(0, 0); KEY(); TA(10); d.stop_btn_b = 1; raw(5); d.stop_btn_b = 0; O(60,0);
    d.stop_btn_a = 1; ctrl_step(&d, &o); O(0,0); V(1,0,0); d.test_btn_a = 1; ctrl_step(&d, &o); O(0,0);
    d.stop_btn_a = 0; d.test_btn_a = 0; raw(50); O(0,0); TA(1); O(60,0);
    /* 고장: 바로 끊고 저절로 잇지 않음. 고장 중에는 시작 안 됨 */
    fresh(2, 0); KEY(); TA(10); d.leak_a = 1; raw(1); O(0,0); S(0,1,0,0, 0,0,0,0); F(1,0,0,0); TA(2); O(0,0);
    d.leak_a = 0; raw(700); O(0,0); TA(1); O(60,0); d.temp_a_dc = 901; raw(1); O(0,0); F(2,0,0,0);
    /* 80도를 넘어도, 계측기가 더 써도 그대로 */
    fresh(0, 0); KEY(); d.temp_a_dc = 850; TA(600); O(60,0); d.meas_a_da = 90; raw(600); O(60,0); raw(1); O(0,0);
    /* 여유: 6A면 되고 5.9A면 바로 끊고 안 나감. 돌아와도 저절로 안 함 */
    fresh(0, 0); KEY(); d.home_load_da = 340; TA(10); O(60,0); d.home_load_da = 341; raw(1); O(0,0); TA(2); O(0,0);
    d.home_load_da = 0; raw(300); O(0,0);
    /* 센서 이상: 마지막 정상값으로 60초 */
    fresh(0, 0); KEY(); d.home_load_da = 1200; TA(100); O(60,0); raw(499); O(60,0); raw(5); O(0,0); TA(1); O(0,0);
    fresh(0, 0); d.service_key = 1; d.home_load_da = 1200; ctrl_init(); raw(1); TA(5); O(0,0);
    /* 둘 다 시험. 6A뿐이면 먼저 시작한 쪽만 */
    fresh(0, 0); KEY(); TA(10); TB(10); O(60,60); d.home_load_da = 340; raw(1); O(60,0); TB(2); O(60,0);
    fresh(0, 0); KEY(); TB(10); TA(10); O(60,60); d.home_load_da = 340; raw(1); O(0,60);

    /* 옆에서 충전 중: 같은 주기에 줄이고 바로 시작. 끝나면 천천히 되돌림 */
    fresh(2, 0); d.home_load_da = 100; TAP(7, 5); PA(50); O(300,0); KEY(); TB(1); O(240,60); V(1,0,1);
    S(1,2,1,7, 1,2,1,0); raw(1199); O(240,60); raw(1); O(241,0); raw(100); O(300,0);
    /* 도중에 멈추면 옆 차는 천천히 되돌림 */
    fresh(2, 0); d.home_load_da = 100; TAP(7, 5); PA(50); KEY(); TB(5); d.stop_btn_b = 1; raw(1); d.stop_btn_b = 0; raw(100); O(300,0); V(1,0,0);
    /* 줄일 것이 없으면 바로 */
    charging_a(); KEY(); TB(1); O(320,60);
    /* 신고 10-1: 남는 것이 6A가 안 되면 옆 차는 시험하는 동안 쉬고, 끝나면 10초 뒤에 이어 감 */
    charging_a(); KEY(); d.home_load_da = 300; raw(5); O(100,0);
    for (i = 0; i < 5; i++) {   /* 되풀이해도 자주 쉬는 것으로 치지 않음 */
        TB(1); O(0,60); S(0,4,1,7, 1,2,1,0); raw(1199); O(0,60); raw(100); O(0,0); raw(1); O(100,0); S(1,2,1,7, 0,0,0,0);
    }
    TB(100); d.stop_btn_b = 1; raw(1); d.stop_btn_b = 0; O(0,0); raw(100); O(100,0);
    /* 경계: 남는 것이 6.0A면 이어 가고 5.9A면 쉼 */
    charging_a(); KEY(); d.home_load_da = 280; TB(1); O(60,60); d.home_load_da = 281; raw(1); O(0,60);
    /* 신고 10-2, 10-3: 바로 6A가 나가고 옆 차는 나머지로. 2분 내내 */
    charging_a(); KEY(); d.home_load_da = 200; raw(50); O(200,0); TB(1); O(140,60); for (i = 1; i < 1200; i++) { raw(1); O(140,60); } raw(1); O(141,0);
    charging_a(); PRA(5); KEY(); d.home_load_da = 250; raw(50); O(150,0); TB(1); O(90,60); P(1,0); for (i = 1; i < 1200; i++) { raw(1); O(90,60); }
    /* A와 B를 바꿔도 같음. 차가 줄인 전류를 1초 늦게 따라와도 끊지 않음 */
    fresh(0, 2); TAP(7, 5); PB(50); KEY(); d.home_load_da = 200; d.meas_b_da = 200; raw(50); TA(10); O(60,140); d.meas_b_da = 140; raw(500); O(60,140);
    /* 계측기가 더 쓰면 옆 차를 줄여 한도를 지킴 */
    charging_a(); KEY(); TB(5); d.meas_b_da = 160; raw(1); O(240,60);
    /* 우선: 셈에 안 넣고, 우선도 안 풀림 */
    charging_a(); PRA(5); KEY(); d.home_load_da = 250; TB(20); O(90,60); P(1,0);
    /* 충전 중인 커넥터의 시험 버튼은 안 들음. 손님은 정비 모드에서도 카드가 있어야 하고 정지로 못 멈춤 */
    charging_a(); KEY(); TA(5); V(1,0,0); O(320,0); d.stop_btn_a = 1; raw(5); O(320,0);
    fresh(2, 0); KEY(); PA(5); O(0,0);
    /* 시험하는 사이에 옆 차가 충전을 시작 */
    fresh(2, 0); KEY(); TB(5); TAP(7, 5); PA(1); O(320,60); d.home_load_da = 100; raw(1); O(240,60);
    /* 새로 시작할 차는 시험 몫을 빼고 6A가 안 되면 쉬었다가 시험 뒤에 */
    fresh(2, 0); KEY(); d.home_load_da = 300; TB(5); TAP(7, 5); PA(1000); O(0,60); raw(400); O(100,0);

    /* 쉬던 손님의 커넥터를 시험: 시험 뒤에 손님 충전이 이어짐, 정지는 시험만 멈춤 */
    charging_a(); d.home_load_da = 400; raw(5); S(0,4,1,7, 0,0,0,0); KEY(); d.home_load_da = 0; TA(1); O(60,0);
    d.car_a = 1; raw(1199); O(60,0); d.car_a = 2; raw(1); O(0,0); raw(20); O(320,0); S(1,2,1,7, 0,0,0,0);
    charging_a(); d.home_load_da = 400; raw(5); KEY(); d.home_load_da = 0; TA(200); d.stop_btn_a = 1;
    for (i = 0; i < 30; i++) { ctrl_step(&d, &o); O(0,0); }
    d.stop_btn_a = 0; raw(20); O(320,0);
    /* 예약을 기다리던 차: 시험을 정지로 멈춰도 그날 밤 예약은 그대로 */
    night_a(1140); S(0,4,0,7, 0,0,0,0); KEY(); TA(50); S(1,2,1,7, 0,0,0,0); d.stop_btn_a = 1; raw(5); d.stop_btn_a = 0; raw(20);
    S(0,4,0,7, 0,0,0,0); d.service_key = 0; d.clock_min = 1380; raw(1); O(320,0);
    /* 다 찬 차: 끝나면 다시 완료 */
    charging_a(); d.car_a = 3; raw(5); KEY(); TA(1200); O(60,0); raw(1); S(0,3,1,7, 0,0,0,0);
    /* 정전: 시험은 이어 하지 않음 */
    fresh(2, 0); KEY(); TA(50); outage(5); raw(6500); O(0,0);

    /* 리셋은 정비 모드에서만. 먼저 누르고 있다가 열쇠를 돌린 것도 아님 */
    charging_a(); leak3(); d.reset_btn = 1; raw(20); F(1,1,0,0); KEY(); raw(5); F(1,1,0,0); TA(2); O(0,0);
    d.reset_btn = 0; raw(1); d.reset_btn = 1; raw(1); F(0,0,0,0); d.reset_btn = 0;

    /* 무작위. B의 손님 차는 시험 몫을 뺀 여유가 6A 이상인 동안 끊기지 않고, A의 시험은 정해진 이유로만 끝난다 */
    srand(10);
    for (n = 0; n < 60; n++) {
        int left = 0, pt = 0, lowb = 0, wasb = 0, room;
        fresh(rand()%4, 2); d.service_key = 1; TAP(8, 5); PB(5);
        for (i = 0; i < 20000; i++) {
            int fail = 0, ok, press;
            if (rand()%700 == 0) d.home_load_da = rand()%4 ? rand()%341 : 330 + rand()%20;
            if (rand()%500 == 0) d.car_a = rand()%4;
            if (rand()%2000 == 0) d.service_key = rand()%4 != 0;
            if (rand()%500 == 0) { d.temp_a_dc = 600 + rand()%310; d.temp_b_dc = 600 + rand()%300; }
            d.leak_a = rand()%3000 == 0; d.stop_btn_a = rand()%2000 == 0;
            d.test_btn_a = rand()%300 == 0; press = d.test_btn_a && !pt; pt = d.test_btn_a;
            d.start_btn_a = rand()%400 == 0; d.card_id = rand()%300 ? 0 : 1 + rand()%3;
            d.prio_btn_a = rand()%3000 == 0;
            ok = d.service_key && !d.stop_btn_a; room = 400 - d.home_load_da;
            { int was_on = o.relay_a && !o.test_on_a;
              ctrl_step(&d, &o); checks++;
              ok = ok && !o.fault_a && room >= 60;
              if (!ok) left = 0;
              else if (press && !left && !was_on) left = 1200; }
            if (left && !o.test_on_a) fail = 1;
            else if (left) { left--; if (o.offer_a_da != 60 || !o.relay_a) fail = 2; }
            else if (o.test_on_a) fail = 3;
            if ((o.relay_a ? o.offer_a_da : 0) + (o.relay_b ? o.offer_b_da : 0) > room && (o.relay_a || o.relay_b)) fail = 4;
            lowb = room < 60 || (o.test_on_a && room < 120) ? 3100 : lowb ? lowb - 1 : 0;
            /* 옆 손님(A)의 우선에 양보하는 것은 시험과 상관없다 */
            if (wasb && !o.relay_b && room >= (o.test_on_a ? 120 : 60) && !o.prio_a) fail = 6;    /* 충전 중이던 차가 끊겼음 */
            wasb = o.relay_b;
            if (o.prio_a) lowb = 3100;
            if (o.relay_b && o.test_on_a && o.offer_b_da < 60) fail = 7;
            if (!o.relay_b && !lowb) fail = 5;
            if (o.test_on_a && o.relay_b) cust++;
            if (fail) { fails++; printf("service random %d/%d: %d\n", n, i, fail); break; }
        }
    }
    printf("service random: %d testing beside a customer\n", cust);
}

/* 인자로 묶음 번호(0~10)를 주면 그것만 돌린다. 묶음끼리는 서로 기대지 않으므로 동시에 돌려도 된다. */
int main(int argc, char **argv)
{
    int only = argc > 1 ? atoi(argv[1]) : -1;
#define GROUP(n) if (only < 0 || only == (n))
    GROUP(0) { side = 0; single(); }
    GROUP(1) { side = 1; single(); }
    GROUP(2) pair();
    GROUP(3) schedule();
    GROUP(4) cards();
    GROUP(5) reports();
    GROUP(6) faults();
    GROUP(7) solar();
    GROUP(8) prio();
    GROUP(9) power();
    GROUP(10) service();
    printf("%d checks, %d failures\n", checks, fails);
    return fails != 0;
}

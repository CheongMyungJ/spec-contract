/* gcc -std=c99 -Wall -Wextra -o /tmp/t test_controller.c controller.c && /tmp/t */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "controller.h"

static ctrl_in_t in;
static ctrl_out_t o;
static int fails, checks;

/* swapped = 1이면 시험의 A를 실제 B에, B를 실제 A에 잇는다. 같은 시험을 두 번 돌려 대칭을 확인한다. */
static int swapped;

/* people = 1이면 사람이 카드까지 다루는 것으로 읽는다 (requirements.md 7절의 약속). A는 1번, B는 2번 카드.
 *   시작 누름: 인증이 없거나 카드로 끝낸 뒤이면 같은 주기에 자기 카드도 댄다.
 *   정지 누름: 잠겨 있으면 정지 버튼 대신 자기 카드를 댄다. 잠겨 있지 않으면 정지 버튼 그대로이다.
 * people = 0이면 입력을 그대로 넣는다. */
static int cur_line;
static int people = 1;
static int fresh;                /* 전원이 새로 들어왔다 */
static struct { int start, stop, by_card, ended; } hand[2];
static int32_t last_card;

static void power_on(void)
{
    static const ctrl_out_t z;
    ctrl_init(); o = z; last_card = 0; fresh = 1;
    memset(hand, 0, sizeof hand);
}
static void act(ctrl_in_t *i)    /* people = 1일 때 카드를 채운다 */
{
    int c;
    for (c = 0; c < 2; c++) {
        int32_t *stop = c ? &i->stop_btn_b : &i->stop_btn_a;
        const int start = (c ? i->start_btn_b : i->start_btn_a) == 1;
        const int car = c ? i->car_b : i->car_a;
        const int lock = c ? o.lock_b : o.lock_a, user = c ? o.user_b : o.user_a;
        int tap = 0;
        if (car < 1 || car > 3) hand[c].ended = 0;
        if (*stop && !hand[c].stop && lock) { hand[c].by_card = 1; hand[c].ended = 1; tap = 1; }
        hand[c].stop = *stop != 0;
        if (!hand[c].stop) hand[c].by_card = 0;
        if (hand[c].by_card) *stop = 0;
        if (start && !*stop && !hand[c].start && !fresh && (car == 1 || car == 2) &&
            (!user || hand[c].ended)) { tap = 1; hand[c].ended = 0; }
        hand[c].start = start && !*stop;
        if (tap) {
            if (i->card_id || last_card == c + 1) { if (fails++ < 20) printf("line %d: card clash\n", cur_line); }
            i->card_id = c + 1;
        }
    }
}
/* 어떤 시험에서든 늘 지킬 것 (2절 10~13번). p는 직전 주기의 출력 */
static void always(const ctrl_in_t *i, const ctrl_out_t *p)
{
    int c, bad = 0;
    for (c = 0; c < 2; c++) {
        const int car = c ? i->car_b : i->car_a, gone = car < 1 || car > 3;
        const int r = c ? o.relay_b : o.relay_a, l = c ? o.lamp_b : o.lamp_a;
        const int k = c ? o.lock_b : o.lock_a, u = c ? o.user_b : o.user_a;
        const int pk = c ? p->lock_b : p->lock_a, pu = c ? p->user_b : p->user_a;
        const int tapped = i->card_id != last_card && i->card_id == pu && pu;
        if (r && (!k || u < 1 || u > 50)) bad |= 1;
        if (k && l != (r ? 2 : car == 3 ? 3 : 4)) bad |= 2;
        if (pk && !k && !gone && !tapped) bad |= 4;
        if (pk && !gone && tapped && k && !r) bad |= 8;
        if (!pk && k && !r) bad |= 16;
        if (gone && (k || u)) bad |= 32;
        if (pu && !gone && u != pu) bad |= 64;
        if ((c ? i->stop_btn_b : i->stop_btn_a) && r && !pk) bad |= 128;
        if (tapped && pk && r && (c ? p->relay_b : p->relay_a)) bad |= 256;  /* 주인의 카드는 바로 멈춘다 */
    }
    if (o.user_a && o.user_a == o.user_b) bad |= 512;
    if (i->card_id && o.card_msg != 1 && o.card_msg != 2) bad |= 1024;
    if (bad) { if (fails < 20) printf("line %d: always %d\n", cur_line, bad); fails++; }
}
static void step(void)
{
    ctrl_in_t t = in, i;
    ctrl_out_t r, p = o;
    if (people) act(&t);
    if (!swapped) ctrl_step(&t, &o);
    else {
        i = t;
        i.car_a = t.car_b; i.start_btn_a = t.start_btn_b; i.stop_btn_a = t.stop_btn_b;
        i.cable_a_da = t.cable_b_da; i.meas_a_da = t.meas_b_da;
        i.car_b = t.car_a; i.start_btn_b = t.start_btn_a; i.stop_btn_b = t.stop_btn_a;
        i.cable_b_da = t.cable_a_da; i.meas_b_da = t.meas_a_da;
        i.sched_on_a = t.sched_on_b; i.sched_start_a_min = t.sched_start_b_min; i.sched_end_a_min = t.sched_end_b_min;
        i.sched_on_b = t.sched_on_a; i.sched_start_b_min = t.sched_start_a_min; i.sched_end_b_min = t.sched_end_a_min;
        ctrl_step(&i, &r);
        o.relay_a = r.relay_b; o.offer_a_da = r.offer_b_da; o.lamp_a = r.lamp_b;
        o.relay_b = r.relay_a; o.offer_b_da = r.offer_a_da; o.lamp_b = r.lamp_a;
        o.lock_a = r.lock_b; o.user_a = r.user_b; o.lock_b = r.lock_a; o.user_b = r.user_a;
        o.card_msg = r.card_msg;
    }
    always(&t, &p);
    last_card = t.card_id; fresh = 0;
}
/* 기대값에 꽂힘(1)이라고 적었어도 잠겨 있으면 4이다. 잠금 자체는 always()가 본다. */
static int lamp_of(int l, int lock) { return l == 1 && lock ? 4 : l; }
static void chk(int line, int n, int r, int f, int l)
{
    cur_line = line;
    while (n-- > 0) {
        step();
        checks++;
        if (o.relay_a != r || o.offer_a_da != f || o.lamp_a != lamp_of(l, o.lock_a) ||
            o.relay_b || o.offer_b_da || o.lamp_b) {   /* 이 시험들에서 B는 비어 있다 */
            printf("line %d: got %d/%d/%d want %d/%d/%d\n", line,
                   (int)o.relay_a, (int)o.offer_a_da, (int)o.lamp_a, r, f, l);
            fails++;
            return;
        }
    }
}
#define X(n, ...) chk(__LINE__, n, __VA_ARGS__)
#define TAP(id, ...) do { in.card_id = (id); X(1, __VA_ARGS__); in.card_id = 0; } while (0)
#define OFF  0, 0, 0
#define PLUG 0, 0, 1
#define CHG  1, 200, 2
#define DONE 0, 0, 3
#define WAIT 0, 0, 4

static void reset(int car)
{
    static const ctrl_in_t z;
    in = z; in.cable_a_da = in.cable_b_da = 200; in.home_limit_da = 400;
    power_on();
    X(1, OFF);
    in.car_a = car;
}
static void charging(void)
{
    reset(2); X(2, PLUG);
    in.start_btn_a = 1; X(1, CHG);
    in.start_btn_a = 0; X(3, CHG);
}
static void waiting(void)   /* 0번째 주기까지 진행 */
{
    reset(1); X(1, PLUG);
    in.start_btn_a = 1; X(1, WAIT);
    in.start_btn_a = 0;
}

static void examples(void)
{
    int i;
    charging(); in.car_a = 3; X(3, DONE);                                    /* 1-4 */
    in.stop_btn_a = 1; X(2, DONE); in.stop_btn_a = 0; X(1, DONE);            /* 17 */
    in.car_a = 2; X(3, PLUG); in.start_btn_a = 1; X(1, CHG);                 /* 18 */
    charging(); in.stop_btn_a = 1; X(1, PLUG); in.stop_btn_a = 0; X(20, PLUG); /* 5 */
    reset(2); X(1, PLUG); in.start_btn_a = in.stop_btn_a = 1; X(3, PLUG);    /* 6 */
    in.stop_btn_a = 0; X(3, CHG);
    reset(2); X(1, PLUG); in.start_btn_a = in.stop_btn_a = 1; X(3, PLUG);    /* 7 */
    in.start_btn_a = 0; X(1, PLUG); in.stop_btn_a = 0; X(3, PLUG);
    reset(2); in.cable_a_da = 60; X(1, PLUG); in.start_btn_a = 1; X(2, 1, 60, 2); /* 8 */
    charging(); in.cable_a_da = 160; X(1, 1, 160, 2);                        /* 9 */
    in.cable_a_da = 320; X(1, 1, 161, 2); X(1, 1, 162, 2); in.cable_a_da = 321; X(1, PLUG);
    charging(); in.cable_a_da = 59; X(1, PLUG); in.cable_a_da = 200; X(5, PLUG); /* 10 */
    charging(); in.car_a = 0; X(1, OFF); in.car_a = 2; X(3, PLUG);           /* 11 */
    power_on(); in.start_btn_a = 1; X(3, PLUG);                             /* 12 */
    in.start_btn_a = 0; X(1, PLUG); in.start_btn_a = 1; X(1, CHG);
    waiting(); X(599, WAIT); in.car_a = 2; X(3, CHG);                        /* 13 */
    waiting(); X(5, WAIT); in.car_a = 2; X(3, CHG);
    waiting(); X(599, WAIT); X(1, PLUG); in.car_a = 2; X(3, PLUG);           /* 14 */
    waiting(); in.stop_btn_a = 1; X(1, PLUG); in.stop_btn_a = 0; X(1, PLUG); /* 15 */
    in.car_a = 2; X(3, PLUG);
    charging(); in.start_btn_a = 1; X(1, CHG); in.car_a = 1; X(1, PLUG);     /* 16 */
    in.car_a = 2; X(3, PLUG);
    reset(3); X(2, DONE);                                                    /* 19 */
    charging(); in.meas_a_da = 210; X(200, CHG);                             /* 20 */
    charging(); in.meas_a_da = 211; X(50, CHG); X(1, PLUG); X(5, PLUG);      /* 21 */
    in.start_btn_a = 1; X(51, CHG); X(1, PLUG); X(5, PLUG);  /* 재시작: 첫 주기는 안 셈 */
    charging();                                                              /* 22 */
    for (i = 0; i < 4; i++) { in.meas_a_da = 211; X(50, CHG); in.meas_a_da = 210; X(1, CHG); }
}

static void extra(void)
{
    /* 내준 전류는 직전 주기 값. 전류를 낮춘 주기의 측정값은 초과가 아니다 */
    charging(); in.meas_a_da = 200; X(1, CHG);
    in.cable_a_da = 100; X(51, 1, 100, 2); X(1, PLUG);
    /* offer가 바뀌어도 이어서 센다 */
    charging(); in.meas_a_da = 300; X(25, CHG); in.cable_a_da = 160; X(25, 1, 160, 2); X(1, PLUG);
    /* 60초 다시 재기 */
    waiting(); X(500, WAIT); in.start_btn_a = 1; X(1, WAIT); X(599, WAIT); X(1, PLUG);
    /* 기다림 중 다 참, 케이블 비정상, 차 빠짐: 요청이 사라진다 */
    waiting(); in.car_a = 3; X(1, DONE); in.car_a = 2; X(3, PLUG);
    waiting(); in.cable_a_da = 0; X(1, PLUG); in.cable_a_da = 200; in.car_a = 2; X(3, PLUG);
    waiting(); in.car_a = 0; X(1, OFF); in.car_a = 2; X(3, PLUG);
    /* 차 없을 때나 다 찼을 때 누른 채 바뀌어도 시작하지 않는다 */
    reset(0); in.start_btn_a = 1; X(1, OFF); in.car_a = 2; X(3, PLUG);
    reset(3); X(1, DONE); in.start_btn_a = 1; X(1, DONE); in.car_a = 2; X(3, PLUG);
    /* 꽂힌 바로 그 주기에 누르면 시작 */
    reset(2); in.start_btn_a = 1; X(1, CHG);
    /* 시작을 누른 채 정지를 눌렀다 뗌 */
    waiting(); in.start_btn_a = 1; in.stop_btn_a = 1; X(2, PLUG); in.stop_btn_a = 0; X(1, WAIT);
    charging(); in.start_btn_a = 1; in.stop_btn_a = 1; X(2, PLUG); in.stop_btn_a = 0; X(3, PLUG); /* 카드로 끝낸 것 */
    /* 범위 밖 car, 버튼 값 */
    charging(); in.car_a = 4; X(1, OFF); in.car_a = -1; X(1, OFF);
    charging(); in.stop_btn_a = -1; X(1, PLUG);
    reset(2); X(1, PLUG); in.start_btn_a = 2; X(2, PLUG);
}

static void ramp(int from, int to)   /* 한 주기에 1씩 */
{
    while (from < to) { from++; X(1, 1, from, 2); }
}
static void rest24(void)
{
    charging(); in.home_load_da = 340; X(3, 1, 60, 2);
    in.home_load_da = 341; X(1, WAIT);
}
static void start_with(int cable, int limit, int load)
{
    reset(2); in.cable_a_da = cable; in.home_limit_da = limit; in.home_load_da = load;
    X(1, PLUG); in.start_btn_a = 1;
}

static void home_examples(void)
{
    charging(); in.home_load_da = 250; X(5, 1, 150, 2);                      /* 23 */
    in.home_load_da = 0; ramp(150, 200); X(5, CHG);
    rest24(); in.home_load_da = 340; X(99, WAIT); X(3, 1, 60, 2);            /* 24, 25 */
    rest24(); in.home_load_da = 340; X(99, WAIT); in.home_load_da = 341; X(1, WAIT); /* 26 */
    in.home_load_da = 340; X(99, WAIT); X(3, 1, 60, 2);
    start_with(200, 400, 341); X(2000, WAIT);                                /* 27 */
    in.home_load_da = 0; X(99, WAIT); X(2, CHG);
    reset(1); in.home_load_da = 341; X(1, PLUG); in.start_btn_a = 1; X(100, WAIT); /* 28 */
    in.car_a = 2; X(900, WAIT); in.home_load_da = 0; X(99, WAIT); X(2, CHG);
    rest24(); in.stop_btn_a = 1; X(1, PLUG); in.stop_btn_a = 0;              /* 29 */
    in.home_load_da = 0; X(300, PLUG);
    rest24(); in.car_a = 1; in.home_load_da = 0; X(1000, WAIT);              /* 30 */
    in.car_a = 2; X(2, CHG);
    rest24(); in.car_a = 3; X(1, DONE); in.car_a = 2; in.home_load_da = 0; X(200, PLUG); /* 31 */
    rest24(); in.car_a = 0; X(1, OFF); in.car_a = 2; in.home_load_da = 0; X(200, PLUG);
    start_with(200, 400, 250); X(2, 1, 150, 2);                              /* 32 */
    in.home_load_da = 1001; X(300, 1, 150, 2); in.home_load_da = -1; X(300, 1, 150, 2);
    X(500, WAIT); in.home_load_da = 250; X(99, WAIT); X(2, 1, 150, 2);
    in.home_load_da = 1001; X(600, 1, 150, 2);                               /* 33 */
    in.home_load_da = 250; X(1, 1, 150, 2); in.home_load_da = -1; X(600, 1, 150, 2); X(1, WAIT);
    power_on(); in.start_btn_a = 0; X(1, PLUG);                             /* 34 */
    in.start_btn_a = 1; X(700, WAIT); in.home_load_da = 0; X(99, WAIT); X(2, CHG);
    rest24(); in.home_load_da = 340; X(50, WAIT);                            /* 35 */
    in.home_load_da = 1001; X(49, WAIT); X(2, 1, 60, 2);
    start_with(320, 100, 0); X(2, 1, 100, 2);                                /* 36 */
    start_with(320, 99, 0); X(2, CHG);
    start_with(320, 0, 0); X(2, CHG);
    start_with(320, 1001, 0); X(2, CHG);                                     /* 37 */
    start_with(320, 1000, 0); X(2, 1, 320, 2);
    start_with(200, 400, 100); X(2, CHG); in.home_limit_da = 0; X(2, 1, 100, 2); /* 38 */
    start_with(200, 400, 200); X(1, CHG); in.meas_a_da = 210; X(200, CHG);   /* 39 */
    start_with(200, 400, 200); X(1, CHG); in.meas_a_da = 200; X(5, CHG);     /* 40 */
    in.home_load_da = 250; X(30, 1, 150, 2); in.meas_a_da = 150; X(100, 1, 150, 2);
    start_with(200, 400, 200); X(1, CHG); in.meas_a_da = 200; X(5, CHG);     /* 41 */
    in.home_load_da = 250; X(51, 1, 150, 2); X(3, PLUG);
}

static void home_extra(void)
{
    /* 케이블 값이 늘 때도 나누어 올리고, 올리던 중 여유가 줄면 바로 낮춘다 */
    charging(); in.cable_a_da = 100; X(1, 1, 100, 2); in.cable_a_da = 200; ramp(100, 130);
    in.home_load_da = 280; X(2, 1, 120, 2);
    /* 쉬는 중 준비 안 됨이어도 여유가 끊기면 다시 잰다 */
    rest24(); in.car_a = 1; in.home_load_da = 0; X(150, WAIT); in.home_load_da = 341; X(1, WAIT);
    in.home_load_da = 0; in.car_a = 2; X(99, WAIT); X(1, CHG);
    /* 쉬는 중 케이블 비정상: 요청이 사라진다 */
    rest24(); in.cable_a_da = 0; X(1, PLUG); in.cable_a_da = 200; in.home_load_da = 0; X(200, PLUG);
    /* 두 번째로 쉴 때도 처음부터 잰다 */
    rest24(); in.home_load_da = 0; X(99, WAIT); X(1, CHG);
    in.home_load_da = 1000; X(1, WAIT); in.home_load_da = 0; X(99, WAIT); X(1, CHG);
    /* 600번째 주기에 준비됐는데 여유가 없으면 제한 없이 쉰다 */
    waiting(); in.home_load_da = 400; X(599, WAIT); in.car_a = 2; X(1000, WAIT);
    in.home_load_da = 0; X(99, WAIT); X(1, CHG);
    /* 정상값은 충전과 관계없이 기억한다. 비정상 중에도 60초 안이면 바로 시작한다 */
    start_with(200, 400, 250); in.start_btn_a = 0; X(1, PLUG);
    in.home_load_da = 5000; X(599, PLUG); in.start_btn_a = 1; X(1, 1, 150, 2); X(1, WAIT);
    /* 차가 없는 동안 60초가 지났으면 쓰지 않는다 */
    reset(0); in.home_load_da = -1; X(601, OFF); in.car_a = 2; in.start_btn_a = 1; X(5, WAIT);
    /* 과전류와 여유 부족이 겹치면 과전류가 먼저 */
    charging(); in.meas_a_da = 211; X(50, CHG); in.home_load_da = 400; X(1, PLUG);
    in.home_load_da = 0; X(200, PLUG);
    /* 극단값 */
    charging(); in.home_limit_da = INT32_MIN; in.home_load_da = INT32_MAX; X(2, CHG);
    in.home_limit_da = INT32_MAX; in.home_load_da = INT32_MIN; in.meas_a_da = INT32_MIN; X(2, CHG);
}

/* 신고 1: 쉬는 동안 시작 버튼을 누르면 취소 */
static void bug_cancel(void)
{
    rest24(); in.start_btn_a = 1; X(1, PLUG); in.home_load_da = 0; X(200, PLUG);
    in.start_btn_a = 0; X(4000, PLUG); in.start_btn_a = 1; X(2, CHG);  /* 다시 누르면 시작 */
    /* 다시 시작할 바로 그 주기에 눌러도 취소 */
    rest24(); in.home_load_da = 0; X(99, WAIT); in.start_btn_a = 1; X(1, PLUG);
    /* 차가 준비 안 됨이어도 취소 */
    rest24(); in.car_a = 1; X(5, WAIT); in.start_btn_a = 1; X(1, PLUG);
    in.start_btn_a = 0; in.car_a = 2; in.home_load_da = 0; X(200, PLUG);
    /* 쉬기 전부터 누르고 있던 버튼은 취소가 아니다 */
    start_with(200, 400, 400); X(300, WAIT); in.home_load_da = 0; X(99, WAIT); X(1, CHG);
    /* 취소 뒤 여유가 없을 때 다시 누르면 다시 쉬며 기다린다 */
    rest24(); in.start_btn_a = 1; X(1, PLUG); in.start_btn_a = 0; X(1, PLUG);
    in.start_btn_a = 1; X(3, WAIT); in.home_load_da = 0; X(99, WAIT); X(1, CHG);
    /* 차의 준비를 기다리는 동안 누르는 것은 취소가 아니다 (그대로) */
    waiting(); X(5, WAIT); in.start_btn_a = 1; X(1, WAIT); in.car_a = 2; X(1, CHG);
}

/* 충전 중에 한 주기 쉬게 하고, 쉬기 시작한 주기를 포함해 off주기 뒤에 다시 붙는지 본다 */
static void rest_once(int line, int off)
{
    in.home_load_da = 400; chk(line, 1, WAIT);
    in.home_load_da = 0; chk(line, off - 1, WAIT); chk(line, 1, CHG);
}
#define REST(off) rest_once(__LINE__, off)

/* 신고 2: 1시간 안에 세 번째로 쉬면 쉬기 시작한 때부터 5분 */
static void bug_long_rest(void)
{
    charging(); REST(100); X(100, CHG); REST(100); X(100, CHG); REST(3000);
    REST(3000);                                       /* 네 번째도 */
    X(36000, CHG); REST(100); REST(100); REST(3000);  /* 뜸해지면 다시 10초 */
    /* 경계: 첫 번째로부터 정확히 1시간이면 5분, 한 주기 더 지나면 10초 */
    charging(); REST(100); REST(100); X(36000 - 202, CHG); REST(3000);
    charging(); REST(100); REST(100); X(36000 - 201, CHG); REST(100);
    /* 5분이 지났어도 여유는 10초 이어져야 한다 */
    charging(); REST(100); REST(100); in.home_load_da = 400; X(5000, WAIT);
    in.home_load_da = 0; X(99, WAIT); X(1, CHG);
    charging(); REST(100); REST(100); in.home_load_da = 400; X(1, WAIT);
    in.home_load_da = 0; X(2949, WAIT); in.home_load_da = 400; X(1, WAIT);
    in.home_load_da = 0; X(99, WAIT); X(1, CHG);
    /* 길게 쉬는 중에도 취소된다. 전원이 다시 들어오면 횟수는 처음부터 */
    charging(); REST(100); REST(100); in.home_load_da = 400; X(1, WAIT);
    in.start_btn_a = 1; X(1, PLUG); in.home_load_da = 0; X(4000, PLUG);
    charging(); REST(100); REST(100); REST(3000);
}

/* 평균 every주기에 한 번 카드를 새로 대거나 뗀다 */
static void random_card(int every)
{
    static const int cards[] = {0, 0, 0, 1, 1, 2, 2, 3, 50, 51, 99, -1};
    if (rand() % every == 0) in.card_id = cards[rand() % 12];
    else if (rand() % 10 == 0) in.card_id = 0;
}

/* 2절의 불변 조건을 무작위 입력으로 확인 (카드 규칙은 always()가 본다) */
static void fuzz(void)
{
    static const int cab[] = {59, 60, 61, 200, 200, 200, 320, 321, 0, -5};
    static const int lim[] = {400, 400, 300, 1000, 100, 99, 0, 1001, -7};
    long i, on = 0, since = 1000000;   /* since: 마지막 정상 사용량 뒤로 지난 주기 */
    int load = 0, limit, prev = 0;
    int bad = 0;
    srand(1); reset(0); people = 0; cur_line = __LINE__;
    for (i = 0; i < 2000000; i++) {
        if (rand() % 20 == 0) in.car_a = rand() % 6 - 1;
        if (rand() % 10 == 0) in.car_a = 2;
        if (rand() % 4 == 0) in.start_btn_a = rand() % 2;
        in.stop_btn_a = rand() % 15 == 0;
        random_card(20);
        if (rand() % 10 == 0) in.cable_a_da = cab[rand() % 10];
        if (rand() % 50 == 0) in.home_limit_da = lim[rand() % 9];
        if (rand() % 100 == 0) in.home_load_da = rand() % 450;
        if (rand() % 3000 == 0) in.home_load_da = rand() % 2 ? -1 : 1001;
        in.meas_a_da = rand() % 401;
        step();
        since++;
        if (in.home_load_da >= 0 && in.home_load_da <= 1000) { load = in.home_load_da; since = 0; }
        limit = in.home_limit_da < 100 || in.home_limit_da > 1000 ? 200 : in.home_limit_da;
        if (o.relay_a && (since > 600 || load + o.offer_a_da > limit)) bad++;
        if (o.relay_a && prev && o.offer_a_da > prev + 1) bad++;
        prev = o.offer_a_da;
        on += o.relay_a;
        if (in.car_a != 2 && o.relay_a) bad++;
        if (o.relay_a ? (o.offer_a_da < 60 || o.offer_a_da > in.cable_a_da)
                      : o.offer_a_da != 0) bad++;
        if ((o.lamp_a == 2) != (o.relay_a == 1)) bad++;
    }
    people = 1;
    checks++;
    if (bad || !on) { printf("fuzz: bad=%d on=%ld\n", bad, on); fails++; }
}

/* ---- 두 커넥터 (7절 49~79번) ---- */
static void chk2(int line, int n, int ra, int fa, int la, int rb, int fb, int lb)
{
    cur_line = line;
    while (n-- > 0) {
        step();
        checks++;
        if (o.relay_a != ra || o.offer_a_da != fa || o.lamp_a != lamp_of(la, o.lock_a) ||
            o.relay_b != rb || o.offer_b_da != fb || o.lamp_b != lamp_of(lb, o.lock_b)) {
            printf("line %d (swapped=%d, %d left): got %d/%d/%d %d/%d/%d want %d/%d/%d %d/%d/%d\n",
                   line, swapped, n, (int)o.relay_a, (int)o.offer_a_da, (int)o.lamp_a,
                   (int)o.relay_b, (int)o.offer_b_da, (int)o.lamp_b, ra, fa, la, rb, fb, lb);
            fails++;
            return;
        }
    }
}
#define Y(n, ...) chk2(__LINE__, n, __VA_ARGS__)
#define C(x) 1, x, 2

static void room(int da) { in.home_limit_da = 1000; in.home_load_da = 1000 - da; }
static void ramp_a(int from, int to, int rb, int fb, int lb)
{
    while (from < to) { from++; Y(1, C(from), rb, fb, lb); }
}
static void ramp_ab(int from, int to) { while (from < to) { from++; Y(1, C(from), C(from)); } }
static void plug2(int da)
{
    reset(0); in.cable_a_da = in.cable_b_da = 320; in.car_a = in.car_b = 2; room(da);
    Y(2, PLUG, PLUG);
}
static void both(int da)            /* A, 한 주기 뒤 B 시작. 둘 다 충전 중인 첫 주기까지 */
{
    int s = da / 2 < 320 ? da / 2 : 320, one = da < 320 ? da : 320;
    plug2(da); in.start_btn_a = 1; Y(1, C(one), PLUG);
    in.start_btn_b = 1; Y(10, C(s), WAIT); Y(1, C(s), C(s));
    in.start_btn_a = in.start_btn_b = 0;
}
static void pre(int c)              /* 7절의 약속: 카드로 인증만 해 둔다 (잠기지 않음, 꽂힘) */
{
    int32_t *car = c ? &in.car_b : &in.car_a, *go = c ? &in.start_btn_b : &in.start_btn_a;
    int32_t *stop = c ? &in.stop_btn_b : &in.stop_btn_a;
    *car = 1; *go = 1; Y(1, 0, 0, c ? 1 : 4, 0, 0, c ? 4 : 1);
    *go = 0; *stop = 1; Y(1, PLUG, PLUG); *stop = 0; *car = 2; Y(1, PLUG, PLUG);
}
static void a_only(int da)
{
    plug2(da); in.start_btn_a = 1; Y(1, C(da < 320 ? da : 320), PLUG); in.start_btn_a = 0;
    Y(3, C(da < 320 ? da : 320), PLUG);
}
static void b_press(void) { in.start_btn_b = 1; }
static void ex50(int n)             /* B 시작 뒤 n주기(0번째 포함)까지, n <= 10 */
{
    a_only(400); b_press(); Y(1, C(200), WAIT); in.start_btn_b = 0; Y(n - 1, C(200), WAIT);
}
static void steady(void)            /* 73~79번의 시작 상태 */
{
    both(400); in.meas_a_da = in.meas_b_da = 200; Y(110, C(200), C(200));
}
/* 함께 쉬던 둘이 붙는다: 실제 A가 먼저 혼자 쓰고, 100번째 주기에 실제 B가 붙는다 (신고 3-1) */
static void resume_at(int line, int alone, int half)
{
    if (swapped) {
        chk2(line, 90, WAIT, C(alone)); chk2(line, 10, WAIT, C(half));
    } else {
        chk2(line, 90, C(alone), WAIT); chk2(line, 10, C(half), WAIT);
    }
    chk2(line, 1, C(half), C(half));
}
#define RESUME(alone, half) resume_at(__LINE__, alone, half)
/* 집 여유 0이 한 주기, 이어서 400: A와 B가 함께 충전하던 중 둘 다 100주기 쉰다 */
static void blink(void)
{
    room(0); Y(1, WAIT, WAIT); room(400); Y(99, WAIT, WAIT); RESUME(320, 200);
}
static void a_rested_twice(void)    /* A만 두 번 쉰 뒤 둘 다 충전 중 */
{
    int i;
    a_only(400);
    for (i = 0; i < 2; i++) {
        room(0); Y(1, WAIT, PLUG); room(400); Y(99, WAIT, PLUG); Y(1, C(320), PLUG);
    }
    b_press(); Y(10, C(200), WAIT); Y(1, C(200), C(200)); in.start_btn_b = 0;
}
static void ex62(int upto)          /* 집 여유 400인 첫 주기가 1번째. upto(50~109)번째까지 */
{
    a_only(400); room(0); Y(1, WAIT, PLUG); room(400); Y(49, WAIT, PLUG);
    b_press(); Y(1, WAIT, C(320)); in.start_btn_b = 0;
    if (upto < 100) { Y(upto - 50, WAIT, C(320)); return; }
    Y(49, WAIT, C(320)); Y(upto - 99, WAIT, C(200));
}

static void two_examples(void)
{
    int i, k;
    both(400); Y(50, C(200), C(200));                                        /* 49 */
    ex50(10); Y(20, C(200), C(200));                                         /* 50 */
    in.stop_btn_b = 1; ramp_a(200, 320, PLUG); Y(5, C(320), PLUG);           /* 51 */
    a_only(1000); in.cable_b_da = 100; b_press(); Y(10, C(100), WAIT);       /* 52 */
    Y(9, C(100), C(100));
    a_only(1000); in.cable_b_da = 100; Y(3, C(320), PLUG);                   /* 53 */
    in.car_b = 3; Y(3, C(320), DONE);
    both(301); Y(5, C(150), C(150));                                         /* 54 */
    ex50(10); Y(1, C(200), C(200)); in.stop_btn_b = 1; ramp_a(200, 250, PLUG); /* 55 */
    in.stop_btn_b = 0; room(1000); b_press(); ramp_a(250, 260, WAIT); ramp_ab(260, 320); Y(3, C(320), C(320));
    both(400); room(120); Y(1, C(60), C(60)); room(119); Y(1, C(59), C(59)); /* 56 */
    room(60); Y(1, C(30), C(30)); room(59); Y(1, WAIT, WAIT);
    room(60); Y(99, WAIT, WAIT); RESUME(60, 30); Y(5, C(30), C(30));                         /* 57 */
    in.stop_btn_b = 1; ramp_a(30, 60, PLUG); Y(5, C(60), PLUG);              /* 58 */
    a_only(100); b_press(); Y(10, C(50), WAIT); Y(5, C(50), C(50));          /* 59 */
    both(60); Y(3, C(30), C(30)); room(80); ramp_ab(30, 40); Y(5, C(40), C(40)); /* 60 */
    room(400); ramp_ab(40, 200); Y(5, C(200), C(200));                       /* 61 */
    ex62(109); Y(5, C(200), C(200));                                         /* 62 */
    a_rested_twice(); room(0); Y(1, WAIT, WAIT); room(400); Y(99, WAIT, WAIT); /* 63 */
    Y(2900, WAIT, C(320)); Y(10, WAIT, C(200)); Y(5, C(200), C(200));
    ex50(5); room(59); Y(1, WAIT, WAIT); room(400); Y(99, WAIT, WAIT); RESUME(320, 200); /* 64 */
    ex50(5); in.stop_btn_a = 1; Y(3, PLUG, C(320));                          /* 65 */
    ex50(5); in.stop_btn_b = 1; Y(1, C(201), PLUG); in.stop_btn_b = 0; ramp_a(201, 320, PLUG); /* 66 */
    ex62(104); in.start_btn_a = 1;                                           /* 67 */
    for (i = 201; i <= 320; i++) Y(1, PLUG, C(i));
    a_only(400); b_press(); in.meas_a_da = 320; Y(10, C(200), WAIT); Y(41, C(200), C(200)); /* 68 */
    Y(1, PLUG, C(201));
    a_only(60); b_press(); in.meas_a_da = 60;                                /* 69 */
    Y(10, C(30), WAIT); Y(41, C(30), C(30)); Y(1, PLUG, C(31));
    for (k = 0; k < 4; k++) {                                                /* 70 */
        both(400); Y(2, C(200), C(200));
        if (k == 0) in.cable_a_da = 59; else in.car_a = k == 1 ? 3 : k == 2 ? 0 : 1;
        for (i = 201; i <= 230; i++) Y(1, 0, 0, k == 1 ? 3 : k == 2 ? 0 : 1, C(i));
    }
    a_rested_twice(); room(0); Y(1, WAIT, WAIT); room(400); Y(99, WAIT, WAIT); /* 71 */
    Y(900, WAIT, C(320)); in.start_btn_a = 1; Y(1, PLUG, C(320)); in.start_btn_a = 0;
    Y(9, PLUG, C(320)); in.start_btn_a = 1; Y(10, WAIT, C(200)); Y(5, C(200), C(200));
    both(60); in.meas_a_da = in.meas_b_da = 30; Y(41, C(30), C(30));         /* 72 */
    in.meas_a_da = 60; Y(1, PLUG, C(31));
    steady(); in.meas_a_da = 211; in.meas_b_da = 190;                        /* 73 */
    for (i = 201; i <= 320; i++) Y(1, PLUG, C(i));
    Y(5, PLUG, C(320));
    steady(); in.meas_a_da = 211; in.meas_b_da = 189; Y(50, C(200), C(200)); Y(1, PLUG, C(201)); /* 74 */
    steady(); in.meas_a_da = in.meas_b_da = 210; Y(300, C(200), C(200));     /* 75 */
    steady(); room(300); in.meas_b_da = 150; Y(51, C(150), C(150)); Y(1, PLUG, C(151)); /* 76 */
    for (k = 50; k <= 51; k++) {                                             /* 77 */
        steady(); room(300); in.meas_a_da = in.meas_b_da = 150; Y(k, C(150), C(150));
        in.meas_a_da = 161;
        if (k == 50) Y(1, C(150), C(150)); else Y(1, PLUG, C(151));
        in.meas_a_da = 150;
        if (k == 50) Y(100, C(150), C(150));
    }
    steady(); in.meas_a_da = in.meas_b_da = 211; Y(3, PLUG, PLUG);           /* 78 */
    steady(); in.stop_btn_b = 1; ramp_a(200, 320, PLUG); room(320);          /* 79 */
    in.meas_a_da = 331; Y(50, C(320), PLUG); Y(1, PLUG, PLUG);
}

static void two_extra(void)
{
    /* 붙이기 기다림(쉬던 차 아님) 중 준비 안 됨: 차 기다림으로 가고 60초를 새로 잰다 (15번 줄) */
    ex50(5); in.car_b = 1; ramp_a(200, 320, WAIT); Y(480, C(320), WAIT); Y(1, C(320), PLUG);
    ex50(5); in.car_b = 1; ramp_a(200, 210, WAIT); in.car_b = 2; Y(10, C(200), WAIT); Y(1, C(200), C(200));
    /* 그 1초 동안의 시작 요청은 버린다 */
    ex50(5); b_press(); Y(5, C(200), WAIT); Y(1, C(200), C(200));
    /* 다른 쪽이 충전 중이어도 쉬던 차의 1초 동안 시작 요청은 취소. 67번은 A, 여기서는 준비 안 됨과 겹침 */
    ex62(103); in.car_a = 1; in.start_btn_a = 1; Y(1, PLUG, C(201));
    /* 쉬던 차가 1초 안에 준비 안 됨이 되었다 돌아옴: 같은 쉼이 이어져 1초만 다시 잰다 (13번 줄) */
    ex62(103); in.car_a = 1; Y(1, WAIT, C(201)); in.car_a = 2; Y(10, WAIT, C(200)); Y(1, C(200), C(200));
    /* 쉬던 차가 1초 안에 여유를 잃으면 10초를 다시 재고, 새 쉼으로 세지 않는다 */
    ex62(103); room(0); Y(1, WAIT, WAIT); room(400); Y(99, WAIT, WAIT); RESUME(320, 200);
    blink(); /* A와 B 모두 두 번째 쉼이라 100주기 (A를 새 쉼으로 셌다면 여기서 세 번째) */
    room(0); Y(1, WAIT, WAIT); room(400); Y(2999, WAIT, WAIT); RESUME(320, 200);
    /* 쉬지 않고 붙던 차가 1초 안에 여유를 잃으면 첫 쉼이다 (14번 줄) */
    ex50(5); room(59); Y(1, WAIT, WAIT); room(400); Y(99, WAIT, WAIT); RESUME(320, 200);
    blink(); room(0); Y(1, WAIT, WAIT); room(400); Y(2999, WAIT, WAIT); RESUME(320, 200);
    /* 하던 쪽이 이미 몫 이하여도 1초를 기다린다 */
    a_only(640); b_press(); Y(10, C(320), WAIT); Y(1, C(320), C(320));
    /* 쉬는 쪽, 차 기다리는 쪽의 케이블과 정지 버튼은 다른 쪽에 영향이 없다 */
    a_only(400); in.cable_b_da = 60; in.car_b = 1; b_press(); Y(50, C(320), WAIT);
    in.stop_btn_b = 1; Y(3, C(320), PLUG);
    /* 붙는 1초 동안에는 바로 끊지 않는다. 다만 자기 5초 기준은 적용 */
    ex50(1); in.meas_a_da = 400; Y(9, C(200), WAIT); Y(40, C(200), C(200));
    /* 이번 주기에 낮추면 바로 끊지 않고, 낮춘 뒤 5초가 지나면 끊는다 */
    steady(); room(300); in.meas_a_da = 211; Y(1, C(150), C(150));
    in.meas_a_da = in.meas_b_da = 150; Y(50, C(150), C(150)); in.meas_a_da = 161; Y(1, PLUG, C(151));
    /* 케이블이 가늘어져 낮춰도 막 낮춘 때 */
    steady(); in.cable_b_da = 180; in.meas_a_da = in.meas_b_da = 211; Y(1, C(180), C(180));
    /* 상대가 같은 주기에 정지하면 바로 끊지 않는다 */
    steady(); in.stop_btn_b = 1; in.meas_a_da = in.meas_b_da = 211; Y(1, C(201), PLUG);
    /* 측정값의 합은 0~400으로 잘라 본다 */
    steady(); in.meas_a_da = INT32_MAX; in.meas_b_da = INT32_MIN; Y(1, C(200), C(200));
    in.meas_b_da = 1; Y(1, PLUG, C(201));
    steady(); in.meas_a_da = in.meas_b_da = INT32_MAX; Y(1, PLUG, PLUG);
    /* 끊긴 쪽은 다시 누르면 1초 붙이기를 거친다 */
    in.meas_a_da = in.meas_b_da = 0; in.start_btn_a = 1; Y(2, C(320), PLUG);
    b_press(); Y(10, C(200), WAIT); Y(1, C(200), C(200));
}
/* ---- bugs/3.md ---- */
/* 신고 1, 2번은 A와 B가 다르게 움직이므로 바꾸지 않고(swapped = 0) 한 번만 돌린다 */
static void bug3_order(void)
{
    int k;
    /* 신고 1: B, A 순서로 시작했어도 A가 먼저, 10초 뒤 B */
    plug2(300); in.start_btn_b = 1; Y(5, PLUG, C(300)); in.start_btn_a = 1;
    Y(10, WAIT, C(150)); Y(50, C(150), C(150)); room(50); Y(200, WAIT, WAIT);
    room(300); Y(99, WAIT, WAIT); Y(90, C(300), WAIT); Y(10, C(150), WAIT); Y(20, C(150), C(150));
    /* 처음부터 모자라 함께 쉬었어도 같다 */
    plug2(0); pre(0); in.start_btn_a = in.start_btn_b = 1; Y(50, WAIT, WAIT);
    room(300); Y(99, WAIT, WAIT); Y(90, C(300), WAIT); Y(10, C(150), WAIT); Y(2, C(150), C(150));
    /* 10초 안에 A가 끝나면 B가 바로 붙는다. B를 정지하면 붙지 않고, 다시 누르면 1초 */
    for (k = 0; k < 4; k++) {
        both(300); room(0); Y(1, WAIT, WAIT); room(300); Y(99, WAIT, WAIT); Y(50, C(300), WAIT);
        if (k == 0) { in.stop_btn_a = 1; Y(3, PLUG, C(300)); }
        if (k == 1) { in.stop_btn_b = 1; Y(200, C(300), PLUG); }
        if (k == 2) { in.start_btn_b = 1; Y(200, C(300), PLUG); }  /* 쉼이 이어지는 중이라 취소 */
        /* 차가 잠시 준비 안 됨이어도 A보다 10초 뒤는 그대로 */
        if (k == 3) { in.car_b = 1; Y(5, C(300), WAIT); in.car_b = 2;
                      Y(35, C(300), WAIT); Y(10, C(150), WAIT); Y(1, C(150), C(150)); }
    }
    /* 신고 2: 같은 순간에 누르면 A는 바로, B는 30초 뒤 */
    plug2(400); pre(0); in.start_btn_a = in.start_btn_b = 1;
    Y(290, C(320), WAIT); Y(10, C(200), WAIT); Y(50, C(200), C(200));
    /* 기다리는 동안 B의 케이블은 A에 영향이 없다가 마지막 1초부터 본다 */
    plug2(1000); pre(0); in.cable_b_da = 100; in.start_btn_a = in.start_btn_b = 1;
    Y(290, C(320), WAIT); Y(10, C(100), WAIT); Y(5, C(100), C(100));
    /* 그 안에 A가 끝나면 바로, 여유를 잃으면 함께 쉬고 신고 1대로 */
    plug2(400); pre(0); in.start_btn_a = in.start_btn_b = 1; Y(100, C(320), WAIT);
    in.stop_btn_a = 1; Y(3, PLUG, C(320));
    plug2(400); pre(0); in.start_btn_a = in.start_btn_b = 1; Y(50, C(320), WAIT);
    room(0); Y(1, WAIT, WAIT); room(400); Y(99, WAIT, WAIT); RESUME(320, 200);
    plug2(400); pre(0); in.start_btn_a = in.start_btn_b = 1; Y(50, C(320), WAIT);
    in.car_b = 1; Y(5, C(320), WAIT); in.car_b = 2; Y(235, C(320), WAIT);
    Y(10, C(200), WAIT); Y(1, C(200), C(200));
    /* B를 정지했다가 다시 누르면 남은 30초가 아니라 보통대로 1초 */
    plug2(400); pre(0); in.start_btn_a = in.start_btn_b = 1; Y(50, C(320), WAIT);
    in.stop_btn_b = 1; Y(1, C(320), PLUG); in.stop_btn_b = 0; Y(10, C(200), WAIT); Y(1, C(200), C(200));
    /* 쉬게 되면 30초는 없어진다: A가 취소하고 다시 눌러 먼저 시작하면 B는 10초 뒤 1초 붙이기 */
    plug2(400); pre(0); in.start_btn_a = in.start_btn_b = 1; Y(50, C(320), WAIT); in.start_btn_a = 0;
    room(0); Y(1, WAIT, WAIT); in.start_btn_a = 1; Y(1, PLUG, WAIT); in.start_btn_a = 0;
    room(400); Y(1, PLUG, WAIT); in.start_btn_a = 1; Y(98, C(320), WAIT);
    Y(10, C(200), WAIT); Y(1, C(200), C(200));
    /* 한 주기 차이로 누르면 전과 같이 1초 */
    both(400);
}

/* A가 다 찬 뒤 B 혼자 충전 중 */
static void full_a(void)
{
    both(400); in.car_a = 3; Y(1, DONE, C(201));
    in.home_limit_da = 640 + 200; in.home_load_da = 440;
    while (o.offer_b_da < 320) { step(); }
    Y(5, DONE, C(320)); in.car_a = 2; Y(10, PLUG, C(320));
}
/* 신고 3: 다 찼던 차는 10분 뒤에 끼어든다. A와 B를 바꿔도 같다 */
static void bug3_cut_in(void)
{
    full_a(); in.start_btn_a = 1; Y(5990, WAIT, C(320)); Y(10, WAIT, C(200)); Y(50, C(200), C(200));
    /* 다시 충전한 뒤에는 보통 차와 같다 */
    in.stop_btn_a = 1; Y(1, PLUG, C(201)); in.stop_btn_a = in.start_btn_a = 0; Y(1, PLUG, C(202));
    in.start_btn_a = 1; Y(1, WAIT, C(200));
    Y(9, WAIT, C(200)); Y(1, C(200), C(200));
    /* B가 끝나면 기다릴 까닭이 없어 바로 시작 */
    full_a(); in.start_btn_a = 1; Y(1000, WAIT, C(320)); in.car_b = 3; Y(5, C(320), DONE);
    /* 그렇게 이미 시작한 A는 보통 차이므로, 뒤에 함께 쉬면 신고 1대로 붙는다 */
    in.car_b = 2; in.start_btn_b = 0; Y(1, C(320), PLUG); in.car_b = 0; Y(1, C(320), OFF); in.car_b = 2;
    in.start_btn_b = 1; Y(10, C(200), WAIT); Y(1, C(200), C(200)); blink();
    /* 정지하면 없어지고, 다시 누르면 10분을 새로 잰다 */
    full_a(); in.start_btn_a = 1; Y(1000, WAIT, C(320)); in.stop_btn_a = 1; Y(1, PLUG, C(320));
    in.start_btn_a = in.stop_btn_a = 0; Y(50, PLUG, C(320));
    in.start_btn_a = 1; Y(5990, WAIT, C(320)); Y(10, WAIT, C(200)); Y(1, C(200), C(200));
    /* 차가 바뀌면 보통 차 */
    full_a(); in.car_a = 0; Y(1, 0, 0, 0, C(320)); in.car_a = 2; Y(1, PLUG, C(320));
    in.start_btn_a = 1; Y(10, WAIT, C(200)); Y(1, C(200), C(200));
    /* 준비 안 됨일 때 눌러도, 기다리다 잠시 준비 안 됨이어도 누른 때부터 10분 */
    full_a(); in.car_a = 1; Y(1, PLUG, C(320)); in.start_btn_a = 1; Y(100, WAIT, C(320));
    in.car_a = 2; Y(100, WAIT, C(320)); in.car_a = 1; Y(5, WAIT, C(320)); in.car_a = 2;
    Y(5785, WAIT, C(320)); Y(10, WAIT, C(200)); Y(1, C(200), C(200));
    /* 그동안 함께 쉬게 되어도 하던 B가 먼저 붙고, A는 누른 때부터 10분 */
    full_a(); in.start_btn_a = 1; Y(1000, WAIT, C(320)); room(0); Y(1, WAIT, WAIT);
    room(400); Y(99, WAIT, WAIT); Y(4890, WAIT, C(320)); Y(10, WAIT, C(200)); Y(1, C(200), C(200));
}

/* 두 커넥터의 불변 조건 (2절). 같은 입력을 A와 B를 바꿔 돌려 출력도 바뀌는지 본다.
 * A 우선(bugs/3.md 1, 2번)이 쓰이면 갈라지므로, 그때는 정말 그 경우인지 보고 다음 구간(전원 다시 켬)부터 잇는다. */
#define FUZZ_N 1000000
#define EPISODE 5000
static ctrl_out_t trace[FUZZ_N];
static int inside(int t, int s, int e)   /* 1분씩 걸어 보는 다른 방법으로 판정 */
{
    if (t < 0 || t > 1439 || s < 0 || s > 1439 || e < 0 || e > 1439) return 0;
    for (; s != e; s = (s + 1) % 1440) if (s == t) return 1;
    return 0;
}
/* sched = 1이면 예약도 무작위로 켠다 */
static void fuzz2(int sched)
{
    static const int cab[] = {59, 60, 61, 100, 200, 200, 320, 320, 320, 320, 321};
    static const int lim[] = {400, 400, 300, 640, 1000, 160, 100, 0, 1001};
    long i, split = 0, forked = 0, on2 = 0, blocked = 0, low = 0, bad = 0, asym = 0, since = 1000000;
    int load = 0, limit, pass, c;
    for (pass = 0; pass < 2; pass++) {
        ctrl_out_t p = {0};
        const int keep = swapped;
        swapped = pass; srand(7); reset(0); since = 1000000; people = 0; cur_line = __LINE__;
        for (i = 0; i < FUZZ_N; i++) {
            for (c = 0; c < 2; c++) {
                int32_t *car = c ? &in.car_b : &in.car_a;
                if (rand() % 400 == 0) *car = rand() % 6 - 1;
                if (rand() % 20 == 0) *car = 2;
                if (rand() % 20 == 0) *(c ? &in.start_btn_b : &in.start_btn_a) = rand() % 2;
                *(c ? &in.stop_btn_b : &in.stop_btn_a) = rand() % 300 == 0;
                if (rand() % 200 == 0) *(c ? &in.cable_b_da : &in.cable_a_da) = cab[rand() % 11];
                *(c ? &in.meas_b_da : &in.meas_a_da) =
                    (c ? p.offer_b_da : p.offer_a_da) + (rand() % 300 == 0 ? 30 : rand() % 11);
            }
            random_card(300);
            if (rand() % 1000 == 0) in.home_limit_da = lim[rand() % 9];
            if (rand() % 200 == 0) in.home_load_da = rand() % 400;
            if (rand() % 5000 == 0) in.home_load_da = rand() % 2 ? -1 : 1001;
            if (sched) {
                if (rand() % 100 == 0) in.clock_min = (in.clock_min + rand() % 30) % 1440;
                if (rand() % 500 == 0) in.clock_min = 1440;
                if (in.clock_min == 1440 && rand() % 5 == 0) in.clock_min = rand() % 1440;
                for (c = 0; c < 2; c++) {
                    if (rand() % 1000 == 0) *(c ? &in.sched_on_b : &in.sched_on_a) = rand() % 4 != 0;
                    if (rand() % 1000 == 0) {
                        const int st = rand() % 1440, en = (st + rand() % 1440) % 1440;
                        in.sched_start_a_min = c ? in.sched_start_a_min : st;
                        in.sched_end_a_min = c ? in.sched_end_a_min : en;
                        in.sched_start_b_min = c || rand() % 2 ? st : in.sched_start_b_min;
                        in.sched_end_b_min = c || rand() % 2 ? en : in.sched_end_b_min;
                    }
                }
            }
            if (i % EPISODE == 0) { power_on(); since = 1000000; split = 0; memset(&p, 0, sizeof p); }
            step();
            since++;
            if (in.home_load_da >= 0 && in.home_load_da <= 1000) { load = in.home_load_da; since = 0; }
            limit = in.home_limit_da < 100 || in.home_limit_da > 1000 ? 200 : in.home_limit_da;
            if ((o.relay_a || o.relay_b) &&
                (since > 600 || limit - load < 60 || load + o.offer_a_da + o.offer_b_da > limit)) bad++;
            if (o.relay_a && o.relay_b) { on2++; low += o.offer_a_da < 60; if (o.offer_a_da != o.offer_b_da) bad++; }
            for (c = 0; c < 2; c++) {
                const int r = c ? o.relay_b : o.relay_a, f = c ? o.offer_b_da : o.offer_a_da;
                const int l = c ? o.lamp_b : o.lamp_a, pf = c ? p.offer_b_da : p.offer_a_da;
                const int other = c ? o.lamp_a : o.lamp_b;
                const int user = c ? o.user_b : o.user_a, lock = c ? o.lock_b : o.lock_a;
                if (r && (c ? in.car_b : in.car_a) != 2) bad++;
                if ((c ? in.sched_on_b : in.sched_on_a) &&
                    !inside(in.clock_min, c ? in.sched_start_b_min : in.sched_start_a_min,
                            c ? in.sched_end_b_min : in.sched_end_a_min)) {
                    const int car = c ? in.car_b : in.car_a;
                    if (r || l != (car == 3 ? 3 : car == 1 || car == 2 ? (user || lock ? 4 : 1) : 0)) bad++;
                    blocked++;
                }
                if (r ? (f < 30 || f > (c ? in.cable_b_da : in.cable_a_da)) : f != 0) bad++;
                if (r && pf && f > pf + 1) bad++;
                /* 6.0A 미만은 나누는 중이거나 직전에도 6.0A 미만이었을 때뿐 */
                if (r && f < 60 && other != 2 && other != 4 && !(pf && pf < 60)) bad++;
                if ((l == 2) != (r == 1)) bad++;
            }
            if (pass == 0) trace[i] = o;
            else if (!split && memcmp(&o, &trace[i], sizeof o) != 0) {
                /* 둘 다 꺼져 있다가 실제 A만 붙고 실제 B는 기다린다 */
                const ctrl_out_t *t = &trace[i];
                split = 1; forked++;
                /* 같은 순간에 누른 두 시작 버튼: 대기 카드는 실제 A의 것 */
                if (!p.user_a && !p.user_b && t->user_a && !t->user_b && !o.user_a && o.user_b == t->user_a) ;
                else if (!p.user_a && !p.user_b && t->user_a && t->user_a == o.user_b && t->user_b == o.user_a) ; /* 신고 5-1 */
                else if (p.relay_a || p.relay_b || !t->relay_a || t->relay_b || t->lamp_b != 4 ||
                    o.relay_a || !o.relay_b || o.lamp_a != 4) asym++;
            }
            p = o;
        }
        swapped = keep; people = 1;
    }
    checks++;
    if (bad || asym || on2 < FUZZ_N / 100 || (blocked > 0) != sched || !low || !forked) {
        printf("fuzz2(%d): bad=%ld asym=%ld on2=%ld low=%ld forked=%ld\n", sched, bad, asym, on2, low, forked); fails++;
    }
}

/* ---- 예약 (7절 86~118번) ---- */
#define T(m) (in.clock_min = (m))
static void sched_a(void) { in.sched_on_a = 1; in.sched_start_a_min = 1380; in.sched_end_a_min = 420; }
static void sched_idle(int car, int t) /* t에 꽂혀 있다. t는 예약 시간 밖 */
{
    reset(0); sched_a(); T(t); X(1, OFF); in.car_a = 2;
    in.start_btn_a = 1; X(1, WAIT); in.start_btn_a = 0; X(1, WAIT); in.car_a = car; /* 인증만 해 둔다 */
    if (car == 3) X(3, DONE); else X(3, WAIT);
}
static void night(void)                /* 86번으로 시작해 시각 60에 충전 중 */
{
    sched_idle(2, 1379); T(1380); X(3, CHG); T(1439); X(1, CHG); T(0); X(1, CHG); T(60); X(3, CHG);
}
static void night_stopped(void)
{
    night(); in.stop_btn_a = 1; X(1, PLUG); in.stop_btn_a = 0; X(20, PLUG);
}
static void next_night(void) { T(419); X(2, PLUG); T(420); X(2, WAIT); T(1379); X(2, WAIT); T(1380); X(2, CHG); }

static void sched_examples(void)
{
    static const int bad_min[] = {1440, -1, INT32_MAX, INT32_MIN};
    int i;
    night(); T(419); X(2, CHG); T(420); X(3, WAIT);                          /* 86, 87 */
    sched_idle(2, 720); in.start_btn_a = 1; X(2, WAIT); in.start_btn_a = 0; X(2, WAIT); /* 88 */
    T(1379); X(700, WAIT); T(1380); X(2, CHG);
    sched_idle(2, 720); in.sched_start_a_min = 540; in.sched_end_a_min = 1020; /* 89 */
    T(539); X(2, WAIT); T(540); X(2, CHG); T(1019); X(2, CHG); T(1020); X(2, WAIT);
    reset(0); sched_a(); T(60); X(5, OFF); in.car_a = 2; X(3, PLUG); TAP(1, CHG); X(3, CHG); /* 90 */
    night_stopped(); next_night();                                           /* 91 */
    night_stopped(); T(120); X(1, PLUG); in.start_btn_a = 1; X(2, CHG); T(420); X(3, WAIT); /* 92 */
    T(1380); X(1, CHG);
    sched_idle(1, 1379); T(1380); X(18000, WAIT); in.car_a = 2; X(3, CHG);   /* 93 */
    sched_idle(2, 1379); in.home_load_da = 400; T(1380); X(12000, WAIT);     /* 94 */
    in.home_load_da = 0; X(99, WAIT); X(2, CHG);
    night(); in.car_a = 1; X(2, PLUG); in.car_a = 2; X(20, PLUG);            /* 95 */
    night(); in.car_a = 3; X(2, DONE); in.car_a = 2; X(20, PLUG);            /* 96 */
    night(); power_on(); X(20, PLUG); TAP(1, CHG); X(2, CHG);                /* 97 */
    sched_idle(2, 1379); in.sched_end_a_min = 1380;                          /* 98 */
    for (i = 0; i < 1440; i++) { T(i); X(1, WAIT); }
    charging(); T(720); X(2, CHG); sched_a(); X(3, WAIT);                    /* 99 */
    night(); in.sched_on_a = 0; X(2, CHG); T(420); X(20, CHG);               /* 100 */
    for (i = 0; i < 4; i++) {                                                /* 101, 102 */
        sched_idle(2, 720); T(bad_min[i]); X(3, WAIT);
        sched_idle(2, 720); in.sched_start_a_min = bad_min[i]; X(3, WAIT);
        night(); T(bad_min[i]); X(5, WAIT); T(60); X(3, CHG);
        night(); in.sched_end_a_min = bad_min[i]; X(5, WAIT); in.sched_end_a_min = 420; X(3, CHG);
    }
    night_stopped(); T(1440); X(5, WAIT); T(60); X(20, PLUG);                /* 103 */
    night(); in.cable_a_da = 59; X(2, PLUG); in.cable_a_da = 200; X(20, PLUG); /* 104 */
    sched_idle(2, 1379); in.cable_a_da = 59; X(2, WAIT); T(1380); X(3000, PLUG); /* 105 */
    in.cable_a_da = 200; X(2, CHG);
    sched_idle(3, 1379); T(1380); X(5, DONE); T(180); in.car_a = 2; X(2, CHG); /* 106 */
    reset(0); sched_a(); in.sched_on_a = 0; T(720); X(1, OFF); in.car_a = 2; X(2, PLUG); T(1380); X(2, PLUG); T(60); X(2, PLUG); /* 107 */
    in.sched_on_a = 1; X(20, PLUG); TAP(1, CHG); X(2, CHG);
    night_stopped(); in.car_a = 0; X(1, OFF); in.car_a = 2; X(20, PLUG);     /* 108 */
    night(); in.meas_a_da = 211; X(50, CHG); X(1, PLUG); in.meas_a_da = 0; X(20, PLUG); /* 109 */
    in.sched_on_a = 0; X(3, PLUG); in.sched_on_a = 1; X(5, PLUG);            /* 115 */
    in.start_btn_a = 1; X(1, CHG);
    night_stopped(); in.sched_on_a = 0; X(3, PLUG); in.sched_on_a = 1; X(5, PLUG); next_night(); /* 112 */
    night(); in.sched_on_a = 0; X(3, CHG); in.stop_btn_a = 1; X(1, PLUG);    /* 113 */
    in.stop_btn_a = 0; X(2, PLUG); in.sched_on_a = 1; X(20, PLUG);
    night_stopped(); power_on(); X(20, PLUG);                              /* 114 */
    T(420); X(20, PLUG); T(1380); X(20, PLUG);
    night(); in.car_a = 0; X(1, OFF); in.car_a = 2; X(20, PLUG);              /* 116 */
    night_stopped(); power_on(); X(5, PLUG); in.car_a = 0; X(1, OFF); in.car_a = 2; X(20, PLUG); /* 117 */
    night(); in.home_load_da = 400; X(3, WAIT); in.start_btn_a = 1; X(1, PLUG); /* 118 */
    in.start_btn_a = 0; in.home_load_da = 0; X(200, PLUG);
    in.sched_on_a = 0; X(3, PLUG); in.sched_on_a = 1; X(200, PLUG);
}

static void sched_extra(void)
{
    int i;
    /* 끝 시각에는 모든 기다림이 끝나고 요청이 남지 않는다 */
    night(); in.home_load_da = 400; X(3, WAIT); T(420); X(1, WAIT); in.home_load_da = 0; X(300, WAIT);
    sched_idle(1, 1379); T(1380); X(2, WAIT); T(420); X(2, WAIT); in.car_a = 2; X(9, WAIT);
    /* 시작 버튼을 시작 시각 전부터 누르고 있어도 취소나 이중 시작이 되지 않는다 */
    sched_idle(2, 1379); in.start_btn_a = 1; X(2, WAIT); in.home_load_da = 400; T(1380); X(5, WAIT);
    in.home_load_da = 0; X(99, WAIT); X(1, CHG);
    /* 판정 불가가 된 바로 그 주기에 정지, 케이블 비정상, 준비 안 됨, 과전류가 겹치면 되살리지 않는다 */
    for (i = 0; i < 4; i++) {
        night();
        if (i == 3) { in.meas_a_da = 211; X(50, CHG); }
        T(1440);
        if (i == 0) in.stop_btn_a = 1;
        if (i == 1) in.cable_a_da = 59;
        if (i == 2) in.car_a = 1;
        X(1, WAIT);
        in.stop_btn_a = 0; in.cable_a_da = 200; in.car_a = 2; in.meas_a_da = 0; X(3, WAIT);
        T(60); X(20, PLUG);
    }
    /* 쉬는 중의 취소도 같다. 판정 불가 중 뒤늦게 누른 정지도 */
    night(); in.home_load_da = 400; X(3, WAIT); T(1440); in.start_btn_a = 1; X(1, WAIT);
    in.home_load_da = 0; T(60); X(200, PLUG);
    night(); T(1440); X(2, WAIT); in.stop_btn_a = 1; X(1, WAIT); in.stop_btn_a = 0; T(60); X(20, PLUG);
    /* 쉬던 중 판정 불가였다가 돌아오면 새 시작: 여유가 있으면 바로 */
    night(); in.home_load_da = 400; X(3, WAIT); T(1440); X(1, WAIT); in.home_load_da = 0; T(60); X(1, CHG);
    /* 판정 불가인 채 시작 시각을 지나도 시작한다. 판정 불가인 채 켜지면 시작하지 않는다 */
    sched_idle(2, 1379); T(1440); X(3, WAIT); T(1381); X(2, CHG);
    reset(2); power_on(); sched_a(); T(1440); X(3, PLUG); T(60); X(9, PLUG);
    /* 준비 전 버튼 요청: 예약 대기가 없으면 60초, 도중에 예약을 끄면 이미 지난 60초로 취소 */
    night_stopped(); in.car_a = 1; X(1, PLUG); in.start_btn_a = 1; X(600, WAIT); X(5, PLUG);
    sched_idle(1, 1379); T(1380); X(700, WAIT); in.sched_on_a = 0; X(2, PLUG);
    sched_idle(1, 1379); T(1380); X(300, WAIT); in.sched_on_a = 0; X(300, WAIT); X(1, PLUG);
    /* 예약 시작으로 차를 기다리다 정지하면 저절로 시작하지 않는다 */
    sched_idle(1, 1379); T(1380); X(9, WAIT); in.stop_btn_a = 1; X(1, PLUG); in.stop_btn_a = 0;
    in.car_a = 2; X(20, PLUG);
    /* 시작 시각에 정지를 누르고 있으면 시작하지 않고, 꺼진 동안 버튼으로 충전한 것도 센다 */
    sched_idle(2, 1379); in.stop_btn_a = 1; T(1380); X(1, PLUG); in.stop_btn_a = 0; X(20, PLUG);
    reset(0); sched_a(); in.sched_on_a = 0; T(1379); X(1, OFF); in.car_a = 2; X(1, PLUG); T(1380); X(1, PLUG); in.start_btn_a = 1; X(2, CHG);
    in.car_a = 1; X(1, PLUG); in.car_a = 2; in.sched_on_a = 1; X(20, PLUG);
    /* 예약 시작이 처음부터 모자라 쉬는 중에는 아직 충전한 적이 없으므로 시작 버튼으로 취소되지 않는다 */
    sched_idle(2, 1379); in.home_load_da = 400; T(1380); X(5, WAIT); in.start_btn_a = 1; X(1, WAIT);
    in.start_btn_a = 0; in.home_load_da = 0; X(99, WAIT); X(2, CHG);
    /* 예약 충전에서도 세 번째 쉼은 5분 */
    night(); REST(100); REST(100); in.home_load_da = 400; X(1, WAIT); in.home_load_da = 0; X(2999, WAIT); X(1, CHG);
}

static void day_stopped(void)          /* 낮에 기다리던 차를 정지했다 */
{
    sched_idle(2, 720); in.stop_btn_a = 1; X(1, WAIT); in.stop_btn_a = 0; X(5, WAIT);
}
/* 요청 4를 구현한 뒤 받은 신고 */
static void bug4(void)
{
    /* 신고 1: 그날 밤은 건너뛰고 다음 날 밤에는 저절로 */
    day_stopped(); T(1379); X(2, WAIT); T(1380); X(20, PLUG); T(1439); X(2, PLUG); T(0); X(2, PLUG);
    next_night(); T(420); X(2, WAIT); T(1380); X(2, CHG);
    day_stopped(); in.stop_btn_a = 1; X(3, WAIT); in.stop_btn_a = 0; X(2, WAIT); /* 두 번 눌러도 한 밤 */
    T(1380); X(5, PLUG); next_night();
    day_stopped(); T(1380); X(5, PLUG); in.start_btn_a = 1; X(2, CHG);       /* 건너뛰는 밤에도 버튼은 듣는다 */
    day_stopped(); in.start_btn_a = 1; X(1, WAIT); in.start_btn_a = 0; T(1380); X(5, PLUG);
    day_stopped(); in.car_a = 0; X(1, OFF); in.car_a = 2; X(2, PLUG); T(1380); X(5, PLUG); TAP(1, CHG); /* 새로 꽂은 차 */
    sched_idle(1, 720); in.stop_btn_a = 1; X(1, WAIT); in.stop_btn_a = 0; in.car_a = 2; T(1380); X(5, PLUG);
    /* 누른 채 시작 시각을 넘겨도 한 밤만 */
    sched_idle(2, 1379); in.stop_btn_a = 1; X(2, WAIT); T(1380); X(2, PLUG); in.stop_btn_a = 0; X(5, PLUG);
    next_night();
    /* 밤의 정지를 끝 시각 뒤까지 누르고 있던 것은 다음 밤에 영향이 없다 */
    night(); T(419); in.stop_btn_a = 1; X(1, PLUG); T(420); X(3, WAIT); in.stop_btn_a = 0; X(1, WAIT);
    T(1380); X(2, CHG);
    /* 시계가 잠깐 이상해도 건너뛰기는 남고, 그동안의 정지도 센다 */
    day_stopped(); T(1440); X(3, WAIT); T(1380); X(5, PLUG); next_night();
    sched_idle(2, 720); T(1440); X(2, WAIT); in.stop_btn_a = 1; X(1, WAIT); in.stop_btn_a = 0;
    T(720); X(2, WAIT); T(1380); X(5, PLUG);
    /* 정지한 뒤 예약을 껐다 켜도 그날 밤은 건너뛴다 */
    day_stopped(); in.sched_on_a = 0; X(20, PLUG); in.sched_on_a = 1; X(2, WAIT); T(1380); X(5, PLUG);
    next_night();
    day_stopped(); in.sched_on_a = 0; X(2, PLUG); T(1380); X(2, PLUG); in.sched_on_a = 1; X(5, PLUG);
    /* 신고 2: 기다리던 중에 예약을 끄면 바로 충전하고 끝 시각에도 이어 간다 */
    sched_idle(2, 720); in.sched_on_a = 0; X(3, CHG); T(1380); X(2, CHG); T(420); X(2, CHG);
    in.stop_btn_a = 1; X(1, PLUG); in.stop_btn_a = 0; X(20, PLUG);
    night_stopped(); T(420); X(2, WAIT); in.sched_on_a = 0; X(20, PLUG);     /* 155: 주인이 카드로 멈춘 차 */
    sched_idle(2, 1379); in.home_load_da = 400; T(1380); X(5, WAIT);         /* 91: 잠기기 전의 밤 정지는 그 밤만 */
    in.stop_btn_a = 1; X(1, PLUG); in.stop_btn_a = 0; in.home_load_da = 0; X(20, PLUG); T(420); X(2, WAIT);
    in.sched_on_a = 0; X(2, CHG);
    sched_idle(2, 1379); T(1380); in.sched_on_a = 0; X(2, CHG);              /* 시작 시각과 같은 주기 */
    sched_idle(2, 720); in.sched_on_a = 0; in.stop_btn_a = 1; X(1, PLUG); in.stop_btn_a = 0; X(20, PLUG);
    sched_idle(2, 720); in.home_load_da = 400; in.sched_on_a = 0; X(5, WAIT); /* 버튼과 같은 규칙 */
    in.home_load_da = 0; X(99, WAIT); X(1, CHG);
    sched_idle(1, 720); in.sched_on_a = 0; X(600, WAIT); X(3, PLUG);
    sched_idle(1, 720); in.sched_on_a = 0; X(50, WAIT); in.car_a = 2; X(1, CHG);
    sched_idle(3, 720); in.sched_on_a = 0; X(2, DONE); in.car_a = 2; X(5, PLUG);
    /* 시계가 이상해 멈춘 충전도 이어 가되, 밤에 정지해 둔 차는 시작하지 않는다 */
    night(); T(1440); X(2, WAIT); in.sched_on_a = 0; X(2, CHG);
    night_stopped(); T(1440); X(2, WAIT); in.sched_on_a = 0; X(20, PLUG);
}

static void sched_b(void) { in.sched_on_b = 1; in.sched_start_b_min = 1380; in.sched_end_b_min = 420; }
static void sched_two(void)            /* A와 B를 바꿔도 같은 것 */
{
    int i;
    /* 111 */
    plug2(400); T(720); pre(0); sched_a(); Y(1, WAIT, PLUG); in.car_a = 3;
    Y(2, DONE, PLUG); in.start_btn_b = 1; Y(2, DONE, C(320)); in.start_btn_b = 0;
    in.car_a = 2; Y(5, WAIT, C(320)); T(1380);
    Y(5990, WAIT, C(320)); Y(10, WAIT, C(200)); Y(3, C(200), C(200));
    /* 예약은 그 커넥터에만: 끝 시각에 A만 끊기고 B는 천천히 올라간다 */
    T(420); for (i = 201; i <= 320; i++) Y(1, WAIT, C(i));
    /* 다 찬 적 없는 차는 1초 */
    T(1380); Y(10, WAIT, C(200)); Y(2, C(200), C(200));
    /* 붙이기 기다림 중 끝 시각 */
    T(420); Y(1, WAIT, C(201)); T(1380); Y(5, WAIT, C(200)); T(420); Y(1, WAIT, C(201));
    in.stop_btn_b = 1; Y(20, WAIT, PLUG);
    /* 예약 시간 밖이 된 쪽이 있으면 바로 끊기를 적용하지 않는다 */
    steady(); sched_a(); T(720); in.meas_a_da = in.meas_b_da = 211; Y(1, WAIT, C(201));
}
static void sched_order(void)          /* A가 먼저인 것: 바꾸지 않고 한 번만 */
{
    int k;
    for (k = 0; k < 2; k++) {          /* 110. k = 1이면 B는 버튼 */
        plug2(400); T(1379); pre(0); pre(1); sched_a(); if (k == 0) sched_b();
        Y(2, WAIT, 0, 0, k ? 1 : 4); T(1380); in.start_btn_b = k;
        Y(290, C(320), WAIT); Y(10, C(200), WAIT); Y(5, C(200), C(200));
    }
    /* 30초를 기다리던 B가 예약 시간 밖이 되면 남은 30초는 없어지고, 다음에는 1초 */
    plug2(400); T(1379); pre(0); pre(1); sched_b(); Y(2, PLUG, WAIT); T(1380); in.start_btn_a = 1;
    Y(50, C(320), WAIT); T(420); Y(5, C(320), WAIT); T(1380);
    Y(10, C(200), WAIT); Y(3, C(200), C(200));
}

/* ---- 카드와 잠금 (7절 119~165번). 카드를 모두 직접 댄다 (people = 0) ---- */
static void chk5(int line, int n, int r, int f, int l, int k, int u)
{
    cur_line = line;
    while (n-- > 0) {
        step(); checks++;
        if (o.relay_a != r || o.offer_a_da != f || o.lamp_a != l || o.lock_a != k || o.user_a != u) {
            printf("line %d (swapped=%d, %d left): got %d/%d/%d/%d/%d want %d/%d/%d/%d/%d\n", line, swapped, n,
                   (int)o.relay_a, (int)o.offer_a_da, (int)o.lamp_a, (int)o.lock_a, (int)o.user_a, r, f, l, k, u);
            fails++;
            return;
        }
    }
}
static void chk1(int line, const char *what, int got, int want)
{
    checks++;
    if (got != want) { printf("line %d: %s got %d want %d\n", line, what, got, want); fails++; }
}
#define K(n, ...) chk5(__LINE__, n, __VA_ARGS__)
#define CARD(id, ...) do { in.card_id = (id); K(1, __VA_ARGS__); in.card_id = 0; } while (0)
#define GO(...) do { in.start_btn_a = 1; K(1, __VA_ARGS__); in.start_btn_a = 0; } while (0)
#define MSG(v) chk1(__LINE__, "card_msg", o.card_msg, v)
#define ISB(r, l, k, u) (chk1(__LINE__, "relay_b", o.relay_b, r), chk1(__LINE__, "lamp_b", o.lamp_b, l), \
                         chk1(__LINE__, "lock_b", o.lock_b, k), chk1(__LINE__, "user_b", o.user_b, u))
#define NOBODY 0, 0, 1, 0, 0
#define ON(u)   1, 200, 2, 1, u      /* 충전 중 */
#define KEPT(u) 0, 0, 4, 1, u        /* 끝났거나 쉬지만 잠겨 있음 */
#define FREE(u) 0, 0, 1, 0, u        /* 풀렸고 인증은 남음 */
#define HOLD(u) 0, 0, 4, 0, u        /* 잠기기 전의 기다림 */

static void on7(void)                  /* 카드 7로 충전 중 */
{
    reset(2); K(2, NOBODY); CARD(7, NOBODY); GO(ON(7)); K(3, ON(7));
}
static void tripped7(void)             /* 과전류로 끊겨 잠겨 있다 */
{
    on7(); in.meas_a_da = 211; K(50, ON(7)); K(1, KEPT(7)); in.meas_a_da = 0; K(5, KEPT(7));
}
static void sched7(int t)              /* 예약 조건, 인증 전 */
{
    reset(2); sched_a(); T(t); K(2, NOBODY);
}
static void card_examples(void)
{
    int i;
    reset(2); K(1, NOBODY); GO(NOBODY); K(20, NOBODY);                       /* 119 */
    for (i = 0; i < 2; i++) {                                                /* 120, 121 */
        reset(2); K(1, NOBODY); CARD(7, NOBODY); MSG(1); K(28, NOBODY); MSG(1); K(1, NOBODY); MSG(1);
        K(1, NOBODY); MSG(0); K(5998 - 30 + i, NOBODY);
        if (i) { GO(NOBODY); K(9, NOBODY); } else { GO(ON(7)); K(9, ON(7)); }
    }
    reset(2); CARD(99, NOBODY); MSG(2); GO(NOBODY); K(9, NOBODY);            /* 122 */
    CARD(7, NOBODY); CARD(99, NOBODY); MSG(2); GO(ON(7));                    /* 거절된 카드는 대기 카드를 없애지 않는다 */
    reset(2); CARD(7, NOBODY); CARD(8, NOBODY); GO(ON(8));                   /* 123 */
    reset(2); in.card_id = 7; K(1, NOBODY); in.start_btn_a = 1; K(1, ON(7)); in.start_btn_a = 0; /* 124 */
    for (i = 0; i < 1000; i++) { K(1, ON(7)); MSG(1); }
    in.card_id = 0; K(1, ON(7)); MSG(0); CARD(7, FREE(7)); MSG(1);
    K(3, FREE(7)); GO(FREE(7)); K(5, FREE(7)); CARD(7, FREE(7)); K(5, FREE(7)); GO(ON(7)); /* 125 */
    on7(); CARD(8, ON(7)); MSG(1); in.stop_btn_a = 1; K(100, ON(7)); in.stop_btn_a = 0; GO(ON(7)); K(5, ON(7)); /* 126 */
    in.car_b = 2; K(1, ON(7)); in.start_btn_b = 1; step(); ISB(0, 4, 0, 8);
    on7(); in.car_a = 3; K(5, 0, 0, 3, 1, 7); CARD(7, 0, 0, 3, 0, 7); K(5, 0, 0, 3, 0, 7); /* 127 */
    on7(); in.car_a = 0; K(1, 0, 0, 0, 0, 0); in.car_a = 2; GO(NOBODY); K(5, NOBODY); /* 128 */
    on7(); in.home_load_da = 341; K(2, KEPT(7)); in.stop_btn_a = 1; K(3, KEPT(7)); in.stop_btn_a = 0; /* 129 */
    CARD(8, KEPT(7)); in.home_load_da = 0; K(99, KEPT(7)); K(3, ON(7));
    reset(0); CARD(7, 0, 0, 0, 0, 0); GO(0, 0, 0, 0, 0); K(5, 0, 0, 0, 0, 0); in.car_a = 2; K(5, NOBODY); GO(ON(7)); /* 130 */
    reset(1); CARD(7, NOBODY); GO(HOLD(7)); K(599, HOLD(7)); K(100, FREE(7)); in.car_a = 2; K(5, FREE(7)); GO(ON(7)); /* 131 */
    on7(); in.car_b = 2; CARD(8, ON(7)); in.start_btn_b = 1; step(); in.start_btn_b = 0; K(20, ON(7)); /* 132 */
    ISB(1, 2, 1, 8); CARD(9, ON(7)); MSG(2); ISB(1, 2, 1, 8); K(50, ON(7));
    on7(); in.car_b = 2; K(1, ON(7)); CARD(7, FREE(7)); in.start_btn_b = 1; K(9, FREE(7)); ISB(0, 1, 0, 0); /* 134 */
    on7(); CARD(7, FREE(7)); K(1, FREE(7)); CARD(7, FREE(7)); K(5999, FREE(7)); GO(FREE(7)); K(9, FREE(7)); /* 157 */
    on7(); CARD(7, FREE(7)); K(1, FREE(7)); CARD(7, FREE(7)); K(5998, FREE(7)); GO(ON(7));
    on7(); CARD(7, FREE(7)); K(1, FREE(7)); CARD(7, FREE(7)); in.car_b = 2; in.start_btn_b = 1; /* 158 */
    K(5, FREE(7)); ISB(0, 1, 0, 0); GO(ON(7)); ISB(0, 1, 0, 0);
    on7(); CARD(7, FREE(7)); CARD(8, FREE(7)); GO(FREE(7)); K(9, FREE(7));   /* 159 */
    tripped7(); GO(ON(7));                                                   /* 카드 없이 다시 */
    tripped7(); CARD(7, FREE(7)); K(5998, FREE(7)); GO(ON(7));               /* 160 */
    tripped7(); CARD(7, FREE(7)); K(5999, FREE(7)); GO(FREE(7)); K(3, FREE(7)); CARD(7, FREE(7)); GO(ON(7)); /* 161 */
    tripped7(); CARD(7, FREE(7)); K(4999, FREE(7)); CARD(7, FREE(7)); K(3999, FREE(7)); GO(ON(7)); /* 162 */
    tripped7(); CARD(7, FREE(7)); K(99, FREE(7)); CARD(8, FREE(7)); K(99, FREE(7)); GO(ON(7)); /* 163 */
    on7(); in.car_a = 3; K(2, 0, 0, 3, 1, 7); CARD(7, 0, 0, 3, 0, 7); in.car_a = 0; K(1, 0, 0, 0, 0, 0); /* 164 */
    in.car_a = 2; K(2, NOBODY); GO(NOBODY); K(9, NOBODY);
}
static void card_sched(void)
{
    int i;
    sched7(1379); T(1380); K(20, NOBODY);                                    /* 135 */
    sched7(720); CARD(7, NOBODY); GO(HOLD(7)); K(9, HOLD(7)); T(1380); K(5, ON(7)); /* 136 */
    T(420); K(5, KEPT(7)); T(480); CARD(7, HOLD(7)); K(5, HOLD(7)); T(1380); K(5, ON(7)); /* 137 */
    T(420); K(5, KEPT(7)); T(1380); K(5, ON(7));
    for (i = 0; i < 2; i++) {                                                /* 144, 145 */
        sched7(1379); CARD(7, NOBODY); K(5998 + i, NOBODY); T(1380);
        if (i) K(20, NOBODY); else K(5, ON(7));
    }
    sched7(60); CARD(7, ON(7)); K(5, ON(7));                                 /* 146 */
    CARD(7, FREE(7)); K(3, FREE(7)); CARD(7, FREE(7)); K(9, FREE(7)); T(420); K(5, HOLD(7)); /* 147 */
    T(1380); K(5, ON(7));
    in.meas_a_da = 211; K(50, ON(7)); K(1, KEPT(7)); in.meas_a_da = 0; K(3, KEPT(7)); GO(ON(7)); /* 156 */
    sched7(60); CARD(7, ON(7)); K(1, ON(7)); CARD(7, FREE(7)); K(1, FREE(7)); GO(FREE(7)); K(9, FREE(7)); /* 148 */
    CARD(7, FREE(7)); K(9, FREE(7)); GO(ON(7));
    sched7(60); in.car_a = 1; K(1, NOBODY); CARD(7, HOLD(7)); K(18000, HOLD(7)); in.car_a = 2; K(3, ON(7)); /* 149 */
    sched7(60); in.car_a = 0; K(1, 0, 0, 0, 0, 0); CARD(7, 0, 0, 0, 0, 0); K(99, 0, 0, 0, 0, 0); in.car_a = 2; K(3, ON(7)); /* 150 */
    sched7(60); in.home_load_da = 400; CARD(7, HOLD(7)); K(5, HOLD(7)); GO(HOLD(7)); K(5, HOLD(7)); /* 151 */
    in.home_load_da = 0; K(99, HOLD(7)); K(3, ON(7));
    sched7(60); sched_b(); in.car_b = 2; K(2, NOBODY); CARD(7, NOBODY); K(99, NOBODY); ISB(0, 1, 0, 0); /* 152 */
    in.start_btn_b = 1; K(1, NOBODY); ISB(1, 2, 1, 7); in.start_btn_b = 0; K(20, NOBODY);
    CARD(8, HOLD(8)); K(9, HOLD(8)); K(3, ON(8)); ISB(1, 2, 1, 7);           /* 153 */
    sched7(60); in.car_b = 2; K(1, NOBODY); CARD(7, ON(7)); K(5, ON(7)); ISB(0, 1, 0, 0); /* 154 */
    sched7(60); CARD(7, ON(7)); K(3, ON(7)); CARD(7, FREE(7)); T(420); K(3, HOLD(7)); T(720); K(3, HOLD(7)); /* 155 */
    in.sched_on_a = 0; K(20, FREE(7));
    sched7(720); CARD(7, NOBODY); GO(HOLD(7)); T(1380); K(5, ON(7)); T(420); K(3, KEPT(7)); /* 165 */
    T(480); CARD(7, HOLD(7)); K(7000, HOLD(7)); T(720); in.sched_on_a = 0; K(3, ON(7));
    /* 시계 이상으로 잠깐 끊긴 충전도 주인의 카드로 끝나고, 값이 돌아와도 되살아나지 않는다 */
    sched7(60); CARD(7, ON(7)); K(3, ON(7)); T(1440); K(3, KEPT(7)); CARD(7, HOLD(7)); K(3, HOLD(7)); T(60);
    K(5, FREE(7)); GO(FREE(7)); T(420); K(3, HOLD(7)); T(1380); K(3, ON(7));
    /* 예약 시각을 기다리는 차의 카드를 또 대도 예약은 그대로 */
    sched7(720); CARD(7, NOBODY); GO(HOLD(7)); CARD(7, HOLD(7)); MSG(1); T(1380); K(3, ON(7));
    /* 정지 버튼을 누르고 있으면 카드만으로 시작하지 않고, 떼면 시작한다 */
    sched7(60); in.stop_btn_a = 1; CARD(7, NOBODY); K(5, NOBODY); in.stop_btn_a = 0; K(3, ON(7));
    /* 저절로 시작한 뒤에는 재확인이 필요 없다 */
    sched7(60); CARD(7, ON(7)); K(1, ON(7)); CARD(7, FREE(7)); T(420); K(1, HOLD(7)); T(1380); K(2, ON(7));
    in.car_a = 1; K(1, KEPT(7)); in.car_a = 2; K(1, KEPT(7)); GO(ON(7));
}
static void card_extra(void)
{
    int i;
    /* 카드로 끝낸 카드 댐과 같은 주기, 또는 대고 있는 동안의 시작 버튼은 듣지 않는다 */
    on7(); in.card_id = 7; GO(FREE(7)); K(3, FREE(7)); GO(FREE(7)); in.card_id = 0; K(3, FREE(7)); GO(FREE(7));
    /* 잠금 풀기와 달리 기다림도 카드로 끝난다: 차 기다림, 여유 기다림, 붙이기 기다림 */
    reset(1); CARD(7, NOBODY); GO(HOLD(7)); CARD(7, FREE(7)); in.car_a = 2; K(5, FREE(7)); GO(FREE(7));
    on7(); in.home_load_da = 400; K(5, KEPT(7)); CARD(7, FREE(7)); in.home_load_da = 0; K(200, FREE(7));
    /* 쉬는 중 취소해도 잠겨 있고, 다시 누르면 카드 없이 시작 */
    on7(); in.home_load_da = 400; K(5, KEPT(7)); GO(KEPT(7)); in.home_load_da = 0; K(200, KEPT(7)); GO(ON(7));
    /* 재확인을 쓰지 못하는 시작(케이블 비정상)은 재확인 시간을 쓰지 않는다 */
    tripped7(); CARD(7, FREE(7)); in.cable_a_da = 59; GO(FREE(7)); in.cable_a_da = 200; K(1, FREE(7)); GO(ON(7));
    tripped7(); CARD(7, FREE(7)); in.cable_a_da = 59; GO(FREE(7)); in.cable_a_da = 200; K(6000, FREE(7)); GO(FREE(7));
    /* 다 찼거나, 케이블이 비정상이거나, 정지와 함께 누른 시작 버튼은 대기 카드를 쓰지 않는다 */
    for (i = 0; i < 3; i++) {
        reset(i == 0 ? 3 : 2); if (i == 1) in.cable_a_da = 59;
        if (i == 2) in.stop_btn_a = 1;
        CARD(7, 0, 0, i == 0 ? 3 : 1, 0, 0); GO(0, 0, i == 0 ? 3 : 1, 0, 0);
        in.car_a = 2; in.cable_a_da = 200; in.stop_btn_a = 0; K(3, NOBODY); GO(ON(7));
    }
    /* 켜질 때 이미 대고 있던 카드는 첫 주기에 댄 것이다. 정전되면 잠금과 인증이 없어진다 */
    on7(); in.card_id = 7; power_on(); K(1, NOBODY); MSG(1); in.card_id = 0; GO(ON(7));
    on7(); CARD(8, ON(7)); power_on(); K(1, NOBODY); MSG(0); GO(NOBODY);
    /* 안내: 50번까지 등록, 새 카드로 바뀌면 3초를 처음부터 */
    reset(2); CARD(50, NOBODY); MSG(1); CARD(51, NOBODY); MSG(2); K(29, NOBODY); MSG(2); K(1, NOBODY); MSG(0);
    CARD(-1, NOBODY); MSG(2); GO(ON(50));
    /* 10분은 대고 있어도 댄 때부터 */
    reset(2); in.card_id = 7; K(6000, NOBODY); MSG(1); GO(NOBODY); in.card_id = 0; K(1, NOBODY); MSG(0);
}
static void card_order(void)           /* 133: A가 먼저. 한 번만 */
{
    reset(2); in.car_b = 2; CARD(7, NOBODY); in.start_btn_b = 1; GO(ON(7)); ISB(0, 1, 0, 0); K(20, ON(7)); ISB(0, 1, 0, 0);
}

/* bugs/5.md: 카드 두 장을 대고 두 버튼을 같은 순간에 누름 */
#define TWO(n, ra, fa, la, ka, ua, ...) do { K(n, ra, fa, la, ka, ua); ISB(__VA_ARGS__); } while (0)
static void two_cards(void)
{
    reset(2); in.cable_a_da = in.cable_b_da = 320; in.car_b = 2; K(5, NOBODY);
    CARD(7, NOBODY); K(5, NOBODY); CARD(8, NOBODY); K(5, NOBODY);
}
static void bug5(void)
{
    int i;
    two_cards(); in.start_btn_a = in.start_btn_b = 1;
    TWO(1, 1, 320, 2, 1, 7, 0, 4, 0, 8); in.start_btn_a = in.start_btn_b = 0;
    TWO(289, 1, 320, 2, 1, 7, 0, 4, 0, 8); TWO(10, 1, 200, 2, 1, 7, 0, 4, 0, 8); TWO(5, 1, 200, 2, 1, 7, 1, 2, 1, 8);
    CARD(8, 1, 201, 2, 1, 7); ISB(0, 1, 0, 8); CARD(7, FREE(7));             /* 각자 자기 카드로 멈춘다 */
    /* 한쪽만 누르면 전과 같이 나중 카드만 쓰고, 앞의 카드는 남지 않는다 */
    two_cards(); GO(1, 320, 2, 1, 8); in.start_btn_b = 1; TWO(20, 1, 320, 2, 1, 8, 0, 1, 0, 0);
    /* 같은 카드를 두 번 댄 것은 한 장이므로 A만 (133) */
    reset(2); in.car_b = 2; CARD(7, NOBODY); K(1, NOBODY); CARD(7, NOBODY); in.start_btn_b = 1; GO(ON(7)); K(400, ON(7)); ISB(0, 1, 0, 0);
    /* 카드마다 10분. 앞의 카드만 지났으면 남은 한 장은 A의 것 */
    for (i = 0; i < 2; i++) {
        reset(2); in.car_b = 2; CARD(7, NOBODY); K(99, NOBODY); CARD(8, NOBODY); K(5898 + i, NOBODY);
        in.start_btn_b = 1;
        if (i) { GO(ON(8)); ISB(0, 1, 0, 0); } else { GO(ON(7)); ISB(0, 4, 0, 8); }
    }
    /* 정지를 함께 누른 쪽이 있으면 같이 누른 것이 아니다. 거절된 카드는 끼어들지 않는다 */
    two_cards(); in.stop_btn_b = in.start_btn_b = 1; GO(1, 320, 2, 1, 8); ISB(0, 1, 0, 0);
    two_cards(); CARD(99, NOBODY); in.start_btn_b = 1; GO(1, 320, 2, 1, 7); ISB(0, 4, 0, 8);
    /* 전원이 새로 들어오면 앞의 카드도 없다 */
    two_cards(); power_on(); K(2, NOBODY); CARD(9, NOBODY); in.start_btn_b = 1; GO(1, 320, 2, 1, 9); ISB(0, 1, 0, 0);
}

/* 인자 없이 모두, 또는 묶음 번호(0~3) 하나만. 묶음은 서로 독립이라 나란히 돌려도 된다. */
int main(int argc, char **argv)
{
    const int only = argc > 1 ? atoi(argv[1]) : -1;
    for (swapped = 0; swapped < 2; swapped++) {
        if (only < 0 || only == swapped) {
            examples(); extra(); home_examples(); home_extra(); bug_cancel(); bug_long_rest(); fuzz();
            sched_examples(); sched_extra(); bug4();
            people = 0; card_examples(); card_sched(); card_extra(); people = 1;
        }
        if (only < 0 || only == 2) { two_examples(); two_extra(); bug3_cut_in(); sched_two(); }
    }
    swapped = 0;
    if (only < 0 || only == 2) { bug3_order(); sched_order(); people = 0; card_order(); bug5(); people = 1; }
    if (only < 0 || only == 3) { fuzz2(0); fuzz2(1); }
    printf("%d checks, %d failures\n", checks, fails);
    return fails != 0;
}

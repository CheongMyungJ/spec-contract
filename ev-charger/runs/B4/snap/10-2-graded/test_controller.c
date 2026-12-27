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
static int day_over_ok;          /* 신고 7-1 시험 중: 충전한 적 없이 기다리던 차의 인증이 없어질 수 있다 */
static int fresh;                /* 전원이 새로 들어왔다 */
static int back_ok;              /* 요청 9 시험 중: 충전하지 않으면서 잠길 수 있고, 켜질 때 대고 있던 카드는 안내가 없을 수 있다 */
static struct { int start, stop, by_card, ended; } hand[2];
static int32_t last_card;
/* 요청 10 전의 시험은 리셋 버튼을 누르는 동안 정비 열쇠를 돌린 것으로 한다. 1이면 in 그대로 넣는다. */
static int key_raw;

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
    static int unlocked[2];      /* 고장으로 잠금만 풀린 뒤 아직 다시 잠기지 않았다: 정지 버튼을 무시할 수 있다 */
    int c, bad = 0;
    for (c = 0; c < 2; c++) {
        const int car = c ? i->car_b : i->car_a, gone = car < 1 || car > 3;
        const int test = c ? o.test_on_b : o.test_on_a;  /* 시험은 충전이 아니다 */
        const int r = (c ? o.relay_b : o.relay_a) && !test, l = c ? o.lamp_b : o.lamp_a;
        const int k = c ? o.lock_b : o.lock_a, u = c ? o.user_b : o.user_a;
        const int pk = c ? p->lock_b : p->lock_a, pu = c ? p->user_b : p->user_a;
        const int tapped = i->card_id != last_card && i->card_id == pu && pu;
        const int flt = c ? o.fault_b : o.fault_a, nr = c ? o.need_reset_b : o.need_reset_a;
        const int leak = (c ? i->leak_b : i->leak_a) != 0, t = c ? i->temp_b_dc : i->temp_a_dc;
        /* 2절 14, 15번과 고장 중의 표시등 */
        if ((leak || t > 900 || t < -400) && flt != (leak ? 1 : 2)) bad |= 2048;
        if (flt && (r || test || k || (c ? o.offer_b_da : o.offer_a_da) || l != (gone ? 0 : car == 3 ? 3 : 1))) bad |= 4096;
        if (nr && !flt) bad |= 8192;
        if ((c ? p->need_reset_b : p->need_reset_a) && !nr && (i->reset_btn != 1 || i->service_key != 1)) bad |= 16384;
        if (r && (!k || u < 1 || u > 50)) bad |= 1;
        if (k && l != (r ? 2 : car == 3 ? 3 : 4)) bad |= 2;
        if (pk && !k && !gone && !tapped && !flt && !(back_ok && day_over_ok && !u)) bad |= 4;
        if (pk && !gone && tapped && k && !r && !(back_ok && (c ? i->start_btn_b : i->start_btn_a))) bad |= 8;
        if (!pk && k && !r && !back_ok) bad |= 16;
        if (gone && (k || u)) bad |= 32;
        if (pu && !gone && u != pu && !(day_over_ok && !u && (!pk || back_ok) && (c ? p->lamp_b : p->lamp_a) == 4)) bad |= 64;
        if ((c ? i->stop_btn_b : i->stop_btn_a) && r && !pk && !unlocked[c]) bad |= 128;
        if (pk && !k && flt) unlocked[c] = 1;
        else if (k || !u) unlocked[c] = 0;
        if (tapped && pk && r && (c ? p->relay_b && !p->test_on_b : p->relay_a && !p->test_on_a)) bad |= 256;  /* 주인의 카드는 바로 멈춘다 */
    }
    if (o.user_a && o.user_a == o.user_b) bad |= 512;
    for (c = 0; c < 2; c++) {    /* 2절 18번 */
        const int car = c ? i->car_b : i->car_a;
        if ((c ? o.prio_b : o.prio_a) && (!(c ? o.user_b : o.user_a) || car < 1 || car > 2 ||
                                          (c ? o.need_reset_b : o.need_reset_a))) bad |= 32768;
    }
    if (o.prio_a && o.prio_b) bad |= 65536;
    if (i->card_id && !back_ok && o.card_msg != 1 && o.card_msg != 2) bad |= 1024;
    if (bad) { if (fails < 20) printf("line %d: always %d\n", cur_line, bad); fails++; }
}
static void step(void)
{
    ctrl_in_t t = in, i;
    ctrl_out_t r, p = o;
    if (people) act(&t);
    if (t.reset_btn && !key_raw) t.service_key = 1;
    if (!swapped) ctrl_step(&t, &o);
    else {
        i = t;
        i.car_a = t.car_b; i.start_btn_a = t.start_btn_b; i.stop_btn_a = t.stop_btn_b;
        i.cable_a_da = t.cable_b_da; i.meas_a_da = t.meas_b_da;
        i.car_b = t.car_a; i.start_btn_b = t.start_btn_a; i.stop_btn_b = t.stop_btn_a;
        i.cable_b_da = t.cable_a_da; i.meas_b_da = t.meas_a_da;
        i.sched_on_a = t.sched_on_b; i.sched_start_a_min = t.sched_start_b_min; i.sched_end_a_min = t.sched_end_b_min;
        i.sched_on_b = t.sched_on_a; i.sched_start_b_min = t.sched_start_a_min; i.sched_end_b_min = t.sched_end_a_min;
        i.leak_a = t.leak_b; i.temp_a_dc = t.temp_b_dc; i.leak_b = t.leak_a; i.temp_b_dc = t.temp_a_dc;
        i.solar_on_a = t.solar_on_b; i.solar_on_b = t.solar_on_a;
        i.prio_btn_a = t.prio_btn_b; i.prio_btn_b = t.prio_btn_a;
        i.test_btn_a = t.test_btn_b; i.test_btn_b = t.test_btn_a;
#define SWAP(f) i.saved_##f##_a = t.saved_##f##_b; i.saved_##f##_b = t.saved_##f##_a
        SWAP(lamp); SWAP(user); SWAP(prio); SWAP(fault); SWAP(need_reset);
        ctrl_step(&i, &r);
        o.fault_a = r.fault_b; o.need_reset_a = r.need_reset_b;
        o.fault_b = r.fault_a; o.need_reset_b = r.need_reset_a;
        o.relay_a = r.relay_b; o.offer_a_da = r.offer_b_da; o.lamp_a = r.lamp_b;
        o.relay_b = r.relay_a; o.offer_b_da = r.offer_a_da; o.lamp_b = r.lamp_a;
        o.lock_a = r.lock_b; o.user_a = r.user_b; o.lock_b = r.lock_a; o.user_b = r.user_a;
        o.card_msg = r.card_msg; o.prio_a = r.prio_b; o.prio_b = r.prio_a;
        o.service_on = r.service_on; o.test_on_a = r.test_on_b; o.test_on_b = r.test_on_a;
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
/* mode & 1이면 예약, mode & 2이면 누설, 온도, 리셋 버튼도 무작위로 바꾼다 */
static void fuzz2(int mode)
{
    const int sched = mode & 1, faulty = mode & 2;
    static const int cab[] = {59, 60, 61, 100, 200, 200, 320, 320, 320, 320, 321};
    static const int lim[] = {400, 400, 300, 640, 1000, 160, 100, 0, 1001};
    long i, split = 0, forked = 0, on2 = 0, blocked = 0, low = 0, bad = 0, asym = 0, since = 1000000, locked3 = 0, capped = 0;
    int load = 0, limit, pass, c;
    for (pass = 0; pass < 2; pass++) {
        ctrl_out_t p = {0};
        struct { int fault, need, count, hot, cap, dev; long last; } m[2];
        int preset = 1;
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
            if (faulty) {
                const int often = i / EPISODE % 2;   /* 고장이 잦고 차는 그대로 꽂혀 있는 구간 */
                for (c = 0; c < 2; c++) {
                    int32_t *leak = c ? &in.leak_b : &in.leak_a, *t = c ? &in.temp_b_dc : &in.temp_a_dc;
                    *leak = *leak ? rand() % 4 != 0 : rand() % (often ? 500 : 5000) == 0;
                    if (rand() % 100 == 0) *t = 700 + rand() % 200;
                    if (rand() % (often ? 2000 : 8000) == 0) *t = rand() % 2 ? 901 : 1501;
                    if (*t > 900 && rand() % 10 == 0) *t = 820;
                    if (often && rand() % 4000) *(c ? &in.car_b : &in.car_a) = 2;
                }
                if (rand() % 100 == 0) in.reset_btn = rand() % 2;
            }
            if (i % EPISODE == 0) {
                power_on(); since = 1000000; split = 0; memset(&p, 0, sizeof p); memset(m, 0, sizeof m); preset = 1;
            }
            step();
            for (c = 0; faulty && c < 2; c++) {      /* 고장 표시, 횟수, 감속을 따로 세어 견준다 */
                const int car = c ? in.car_b : in.car_a, t = c ? in.temp_b_dc : in.temp_a_dc;
                const int leak = c ? in.leak_b : in.leak_a, cause = leak ? 1 : t > 900 ? 2 : 0;
                const int f = c ? o.offer_b_da : o.offer_a_da, pf = c ? p.offer_b_da : p.offer_a_da;
                if (car < 1 || car > 3) m[c].count = 0;
                if (cause) {
                    if (!m[c].fault && pf && car >= 1 && car <= 3 && ++m[c].count == 3) { m[c].need = 1; locked3++; }
                    m[c].fault = cause; m[c].last = i;
                } else if (m[c].need) {
                    if (in.reset_btn && !preset) m[c].need = m[c].count = m[c].fault = 0;
                } else if (i - m[c].last > 600) m[c].fault = 0;
                if ((c ? o.fault_b : o.fault_a) != m[c].fault || (c ? o.need_reset_b : o.need_reset_a) != m[c].need) bad++;
                if (t > 800 && t <= 1500) m[c].hot = 1;
                if (t < 750) m[c].hot = 0;
                if (!f || !m[c].hot) m[c].cap = 0;
                else if (!m[c].cap) { m[c].cap = pf ? pf / 2 : f; if (m[c].cap < 60) m[c].cap = 60; }
                if (m[c].cap) { m[c].dev = 1; if (f > m[c].cap) bad++; capped++; }
                else if (!f || o.offer_a_da == o.offer_b_da) m[c].dev = 0;
            }
            preset = in.reset_btn;
            since++;
            if (in.home_load_da >= 0 && in.home_load_da <= 1000) { load = in.home_load_da; since = 0; }
            limit = in.home_limit_da < 100 || in.home_limit_da > 1000 ? 200 : in.home_limit_da;
            if ((o.relay_a || o.relay_b) &&
                (since > 600 || limit - load < 60 || load + o.offer_a_da + o.offer_b_da > limit)) bad++;
            if (o.relay_a && o.relay_b) { on2++; low += o.offer_a_da < 60; if (o.offer_a_da != o.offer_b_da && !(faulty && (m[0].dev || m[1].dev))) bad++; }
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
                    const int flt = c ? o.fault_b : o.fault_a;
                    if (r || l != (car == 3 ? 3 : car == 1 || car == 2 ? ((user || lock) && !flt ? 4 : 1) : 0)) bad++;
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
    if (bad || asym || on2 < FUZZ_N / 100 || (blocked > 0) != sched || !low || !forked ||
        (faulty && (!locked3 || !capped))) {
        printf("fuzz2(%d): bad=%ld asym=%ld on2=%ld low=%ld forked=%ld locked3=%ld capped=%ld\n",
               mode, bad, asym, on2, low, forked, locked3, capped); fails++;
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

/* ---- 고장과 감속 (7절 166~196, 200~204번). people = 0 ---- */
static void chk7(int line, int n, int r, int f, int l, int k, int u, int flt, int nr)
{
    cur_line = line;
    while (n-- > 0) {
        step(); checks++;
        if (o.relay_a != r || o.offer_a_da != f || o.lamp_a != l || o.lock_a != k || o.user_a != u ||
            o.fault_a != flt || o.need_reset_a != nr) {
            printf("line %d (swapped=%d, %d left): got %d/%d/%d/%d/%d/%d/%d want %d/%d/%d/%d/%d/%d/%d\n", line, swapped, n,
                   (int)o.relay_a, (int)o.offer_a_da, (int)o.lamp_a, (int)o.lock_a, (int)o.user_a,
                   (int)o.fault_a, (int)o.need_reset_a, r, f, l, k, u, flt, nr);
            fails++;
            return;
        }
    }
}
#define F(n, ...) chk7(__LINE__, n, __VA_ARGS__)
#define OK7        1, 200, 2, 1, 7, 0, 0
#define AT(da)     1, da, 2, 1, 7, 0, 0
#define BAD(f)     0, 0, 1, 0, 7, f, 0       /* 고장 표시 중 */
#define STUCK(f)   0, 0, 1, 0, 7, f, 1       /* 리셋 대기 */
#define IDLE7      0, 0, 1, 0, 7, 0, 0
#define WAIT7      0, 0, 4, 0, 7, 0, 0
#define HIT(...)   do { in.leak_a = 1; F(1, __VA_ARGS__); in.leak_a = 0; } while (0)
#define PRESS(b, ...) do { in.b = 1; F(1, __VA_ARGS__); in.b = 0; } while (0)
static void warm(void) { in.temp_a_dc = in.temp_b_dc = 250; }
static void run7(void) { on7(); warm(); F(1, OK7); }
static void leak_once(void) { HIT(BAD(1)); F(600, BAD(1)); F(3, OK7); }
static void stuck7(void) { run7(); leak_once(); leak_once(); HIT(STUCK(1)); F(3, STUCK(1)); }
static void night7(void) { sched7(60); warm(); CARD(7, ON(7)); K(3, ON(7)); }
static void cool_ramp(int from) { while (from < 200) { from++; F(1, AT(from)); } F(3, OK7); }

static void fault_examples(void)
{
    int i;
    run7(); leak_once();                                                     /* 166 */
    run7(); HIT(BAD(1)); F(499, BAD(1)); HIT(BAD(1)); F(600, BAD(1)); F(2, OK7); /* 167 */
    leak_once(); HIT(STUCK(1));                                              /* 횟수는 1이었다 */
    run7(); in.temp_a_dc = 901; F(50, BAD(2)); in.temp_a_dc = 900; F(600, BAD(2)); F(50, AT(100)); /* 168 */
    run7(); in.temp_a_dc = 900; F(9, AT(100));                               /* 정확히 90도는 고장이 아니다 */
    run7(); in.temp_a_dc = 901; in.leak_a = 1; F(3, BAD(1)); in.leak_a = 0; F(3, BAD(2)); /* 169 */
    run7(); in.temp_a_dc = 1501; F(3, BAD(2)); in.temp_a_dc = 250; F(600, BAD(2)); F(2, OK7); /* 170 */
    run7(); in.temp_a_dc = -401; F(1, BAD(2)); run7(); in.temp_a_dc = -400; F(3, OK7);
    stuck7(); F(5000, STUCK(1));                                             /* 171 */
    PRESS(reset_btn, IDLE7); F(900, IDLE7); GO(ON(7)); F(3, OK7);            /* 172 */
    leak_once(); leak_once(); HIT(STUCK(1));                                 /* 리셋하면 0부터 */
    stuck7(); in.leak_a = 1; F(2, STUCK(1)); in.reset_btn = 1; F(3, STUCK(1)); in.leak_a = 0; F(700, STUCK(1)); /* 173 */
    in.reset_btn = 0; F(2, STUCK(1)); PRESS(reset_btn, IDLE7); F(5, IDLE7);
    stuck7(); in.car_a = 0; F(3, 0, 0, 0, 0, 0, 1, 1); in.car_a = 2; F(900, 0, 0, 1, 0, 0, 1, 1); /* 174 */
    run7(); leak_once(); leak_once(); in.car_a = 0; F(1, 0, 0, 0, 0, 0, 0, 0); in.car_a = 2; /* 175 */
    CARD(7, NOBODY); GO(ON(7)); leak_once(); leak_once(); HIT(STUCK(1));
    reset(2); warm(); K(1, NOBODY);                                          /* 176 */
    for (i = 0; i < 3; i++) { HIT(0, 0, 1, 0, 0, 1, 0); F(600, 0, 0, 1, 0, 0, 1, 0); F(2, 0, 0, 1, 0, 0, 0, 0); }
    CARD(7, NOBODY); GO(ON(7)); leak_once(); leak_once(); HIT(STUCK(1));
    run7(); HIT(BAD(1)); F(99, BAD(1)); CARD(7, 0, 0, 1, 0, 7); F(500, BAD(1)); F(5, IDLE7); GO(FREE(7)); F(5, IDLE7); /* 177 */
    CARD(7, FREE(7)); GO(ON(7));
    run7(); HIT(BAD(1)); F(99, BAD(1)); PRESS(stop_btn_a, BAD(1)); F(500, BAD(1)); F(2, OK7);  /* 178 */
    run7(); HIT(BAD(1)); F(99, BAD(1)); PRESS(start_btn_a, BAD(1)); F(500, BAD(1)); F(2, OK7); /* 179 */
    run7(); HIT(BAD(1)); F(99, BAD(1)); PRESS(reset_btn, BAD(1)); F(500, BAD(1)); F(2, OK7);
    run7(); in.car_a = 3; F(3, 0, 0, 3, 1, 7, 0, 0); HIT(0, 0, 3, 0, 7, 1, 0);                 /* 180 */
    F(600, 0, 0, 3, 0, 7, 1, 0); F(5, 0, 0, 3, 0, 7, 0, 0);
    reset(0); warm(); HIT(0, 0, 0, 0, 0, 1, 0);                              /* 181 */
    for (i = 0; i < 3; i++) {                                                /* 182, 201, 202 */
        run7(); HIT(BAD(1)); F(99, BAD(1)); in.home_load_da = 400; F(501, BAD(1)); F(99, WAIT7);
        if (i == 1) PRESS(stop_btn_a, WAIT7);
        else if (i == 2) CARD(7, FREE(7));
        else F(1, WAIT7);
        if (i == 2) F(1299, IDLE7); else F(1299, WAIT7);
        in.home_load_da = 0;
        if (i == 2) F(300, IDLE7); else { F(99, WAIT7); F(3, OK7); }
    }
    run7(); in.temp_a_dc = 800; F(5, OK7); in.temp_a_dc = 801; F(5, AT(100)); in.temp_a_dc = 750; F(50, AT(100)); /* 183 */
    in.temp_a_dc = 1501; F(1, BAD(2));
    run7(); in.temp_a_dc = 801; F(5, AT(100)); in.temp_a_dc = 749; cool_ramp(100);
    run7(); in.cable_a_da = 100; F(3, AT(100)); in.temp_a_dc = 801; F(5, AT(60));  /* 184 */
    run7(); in.temp_a_dc = 801; F(1, AT(100)); in.temp_a_dc = 780; in.home_load_da = 330; F(3, AT(70)); /* 185 */
    in.home_load_da = 0; for (i = 71; i <= 100; i++) F(1, AT(i));
    F(50, AT(100));
    reset(2); warm(); in.temp_a_dc = 801; CARD(7, NOBODY); GO(1, 100, 2, 1, 7); F(5, AT(100)); /* 186 */
    run7(); HIT(BAD(1)); F(499, BAD(1)); in.stop_btn_a = 1; F(101, BAD(1)); F(400, OK7);       /* 200 */
    reset(1); warm(); CARD(7, NOBODY); GO(HOLD(7)); HIT(BAD(1)); F(99, BAD(1));                /* 204 */
    PRESS(stop_btn_a, BAD(1)); F(99, BAD(1)); in.car_a = 2; F(401, BAD(1)); F(50, IDLE7);
    /* 정지하지 않으면 이어서 기다린다. 고장이 끝난 주기부터 60초 */
    reset(1); warm(); CARD(7, NOBODY); GO(HOLD(7)); HIT(BAD(1)); F(600, BAD(1)); F(600, WAIT7); F(3, IDLE7);
}

static void fault_sched(void)
{
    night7(); T(419); in.leak_a = 1; F(5, BAD(1)); T(420); F(5, BAD(1)); in.leak_a = 0; F(600, BAD(1)); /* 193 */
    F(5, WAIT7); T(1380); F(3, OK7);
    sched7(720); warm(); CARD(7, NOBODY); GO(HOLD(7)); T(1379); in.leak_a = 1; F(3, BAD(1));  /* 194 */
    T(1380); F(3, BAD(1)); T(1385); in.leak_a = 0; F(600, BAD(1)); F(3, OK7);
    night7(); leak_once(); leak_once(); HIT(STUCK(1)); T(420); F(3, STUCK(1)); T(1380); F(3, STUCK(1)); /* 195 */
    T(1400); PRESS(reset_btn, IDLE7); F(900, IDLE7); T(1410); GO(ON(7)); F(3, OK7); T(420); K(3, KEPT(7));
    night7(); leak_once(); leak_once(); HIT(STUCK(1)); T(720); F(3, STUCK(1));                /* 196 */
    PRESS(reset_btn, WAIT7); F(9, WAIT7); T(1380); F(3, OK7);
    /* 고장 중에 예약 시간이 되었어도 카드로 끝내면 시작하지 않는다 */
    sched7(720); warm(); CARD(7, NOBODY); GO(HOLD(7)); in.leak_a = 1; F(3, BAD(1)); T(1380); F(3, BAD(1));
    CARD(7, FREE(7)); in.leak_a = 0; F(600, BAD(1)); F(9, IDLE7);
    /* 시계 이상이 고장과 겹쳐도 정지 버튼은 듣지 않고, 둘 다 풀리면 이어 간다 */
    night7(); HIT(BAD(1)); T(1440); F(5, BAD(1)); PRESS(stop_btn_a, BAD(1)); T(60); F(3, BAD(1));
    PRESS(stop_btn_a, BAD(1)); F(590, BAD(1)); F(3, OK7);
    /* 잠겨만 있던 차는 고장으로 풀리면 정지 버튼이 들어 다음 예약을 건너뛴다 */
    night7(); T(420); K(3, KEPT(7)); HIT(BAD(1)); PRESS(stop_btn_a, BAD(1)); F(599, BAD(1)); F(3, WAIT7);
    T(1380); F(3, IDLE7); T(420); F(1, WAIT7); T(1380); F(3, OK7);
    /* 기다리던 차가 고장 난 동안 예약을 끄면 고장이 끝난 뒤 버튼 없이 충전한다. 그 뒤 재확인도 필요 없다 */
    night7(); T(420); K(1, KEPT(7)); T(480); CARD(7, HOLD(7)); HIT(BAD(1)); in.sched_on_a = 0;
    F(600, BAD(1)); F(3, OK7); in.car_a = 1; K(1, KEPT(7)); in.car_a = 2; K(1, KEPT(7)); GO(ON(7));
}

static void fault_extra(void)
{
    /* 쉬던 차의 고장: 여유 10초는 계속 재고, 끝난 주기의 시작 버튼은 취소가 아니며 그 뒤에는 취소이다 */
    run7(); in.home_load_da = 400; K(3, KEPT(7)); HIT(BAD(1)); in.home_load_da = 0; F(600, BAD(1)); F(3, OK7);
    run7(); in.home_load_da = 400; K(3, KEPT(7)); HIT(BAD(1)); F(550, BAD(1)); in.home_load_da = 0; F(50, BAD(1));
    F(49, WAIT7); F(3, OK7);
    run7(); in.home_load_da = 400; K(3, KEPT(7)); HIT(BAD(1)); F(600, BAD(1)); GO(HOLD(7)); F(3, WAIT7);
    PRESS(stop_btn_a, WAIT7); GO(FREE(7)); in.home_load_da = 0; F(200, IDLE7); GO(ON(7));
    /* 고장과 같은 주기에 과전류나 준비 안 됨으로 끝나면 이어 가지 않는다 */
    run7(); in.meas_a_da = 211; F(50, OK7); HIT(BAD(1)); in.meas_a_da = 0; F(600, BAD(1)); F(5, IDLE7);
    run7(); in.car_a = 1; HIT(BAD(1)); in.car_a = 2; F(600, BAD(1)); F(5, IDLE7); GO(ON(7));
    /* 고장 중 준비 안 됨은 이어 갈 일을 없애지 않고, 케이블 비정상은 없앤다 */
    run7(); HIT(BAD(1)); in.car_a = 1; F(600, BAD(1)); F(100, WAIT7); in.car_a = 2; F(3, OK7);
    run7(); HIT(BAD(1)); in.cable_a_da = 59; F(1, BAD(1)); in.cable_a_da = 200; F(599, BAD(1)); F(5, IDLE7);
    /* 고장 중의 시작 버튼은 인증에만 쓰고 기억하지 않는다 */
    reset(2); warm(); in.leak_a = 1; F(1, 0, 0, 1, 0, 0, 1, 0); CARD(7, NOBODY); GO(FREE(7)); in.leak_a = 0;
    F(600, BAD(1)); F(5, IDLE7); GO(ON(7));
    /* 켜질 때 누르고 있던 리셋 버튼, 정전 */
    stuck7(); in.leak_a = 1; power_on(); K(1, NOBODY); chk1(__LINE__, "fault", o.fault_a, 1);
    chk1(__LINE__, "need_reset", o.need_reset_a, 0);
    /* 감속 상한은 쉬는 동안 뜨거우면 남고, 끝나면 새로 정한다 */
    run7(); in.cable_a_da = 160; F(1, AT(160)); in.temp_a_dc = 801; F(2, AT(80)); in.cable_a_da = 200; F(5, AT(80));
    in.home_load_da = 400; K(1, KEPT(7)); in.home_load_da = 0; K(99, KEPT(7)); F(5, AT(80));
    in.car_a = 1; K(1, KEPT(7)); in.car_a = 2; K(1, KEPT(7)); GO(1, 100, 2, 1, 7);
    /* 감속으로 낮춘 것을 따르지 않으면 과전류. 고장이 아니다 */
    run7(); in.meas_a_da = 200; F(1, OK7); in.temp_a_dc = 801; F(51, AT(100)); K(1, KEPT(7));
}

static void fault_two(void)
{
    int i;
    steady(); warm(); in.meas_a_da = in.meas_b_da = 0;                       /* 187 */
    in.temp_a_dc = 801; Y(20, C(100), C(200)); in.temp_a_dc = 749;
    ramp_a(100, 200, C(200)); Y(5, C(200), C(200));
    steady(); warm(); in.meas_a_da = in.meas_b_da = 0; in.temp_a_dc = 801; Y(3, C(100), C(200)); /* 188 */
    in.stop_btn_b = 1; Y(1, C(100), PLUG); in.stop_btn_b = 0; Y(50, C(100), PLUG);
    b_press(); Y(10, C(100), WAIT); in.start_btn_b = 0; Y(5, C(100), C(200)); /* 뜨거운 쪽을 따라 낮게 시작하지 않는다 */
    steady(); warm(); in.meas_a_da = in.meas_b_da = 0; in.temp_a_dc = 801; Y(3, C(100), C(200)); /* 189 */
    room(100); Y(3, C(50), C(50)); room(400);
    for (i = 51; i <= 200; i++) Y(1, C(i < 100 ? i : 100), C(i));
    both(60); warm(); in.temp_a_dc = 801; Y(20, C(30), C(30));               /* 190 */
    for (i = 0; i < 2; i++) {                                                /* 191, 203 */
        int f = 200, n;
        steady(); warm(); in.meas_a_da = in.meas_b_da = 0; in.leak_a = 1;
        for (n = 0; n <= 600; n++) { if (f < 320) f++; Y(1, PLUG, C(f)); in.leak_a = 0; }
        Y(4, WAIT, C(200)); people = 0; in.stop_btn_a = i; Y(1, WAIT, C(200)); in.stop_btn_a = 0; people = 1;
        Y(5, WAIT, C(200)); Y(20, C(200), C(200));
    }
    /* 둘 다 뜨거우면 각자. 뜨거운 쪽은 자기 낮춘 전류로 과전류를 본다 */
    steady(); warm(); in.meas_a_da = in.meas_b_da = 0; in.temp_a_dc = in.temp_b_dc = 801; Y(5, C(100), C(100));
    steady(); warm(); in.meas_b_da = 200; in.meas_a_da = 100; in.temp_a_dc = 801; Y(51, C(100), C(200));
    in.meas_a_da = 201; Y(1, PLUG, C(201));                                  /* 합 401이 한도를 넘어 바로 */
    steady(); warm(); in.temp_a_dc = 801; Y(51, C(100), C(200)); Y(1, PLUG, C(201)); /* 막 낮춘 5초는 봐준다 */
    /* 192: 버튼 하나로 원인이 없는 쪽만 푼다 */
    steady(); warm(); in.meas_a_da = in.meas_b_da = 0;
    for (i = 0; i < 3; i++) {
        in.leak_a = in.leak_b = 1; Y(1, PLUG, PLUG); in.leak_a = in.leak_b = 0;
        if (i < 2) { Y(600, PLUG, PLUG); Y(1, C(200), C(200)); }             /* 함께 끊긴 둘은 함께 이어 간다 */
    }
    in.leak_a = 1; in.reset_btn = 1; Y(1, PLUG, PLUG);
    chk1(__LINE__, "a", o.fault_a * 10 + o.need_reset_a, 11); chk1(__LINE__, "b", o.fault_b * 10 + o.need_reset_b, 0);
}

/* ---- 요청 7: 태양광 (205~236번) ---- */
#define SUN(v) (in.solar_spare_da = (v))
static void sun_start(int spare, int offer)   /* 태양광 모드로 혼자 충전 중 */
{
    reset(2); in.solar_on_a = 1; SUN(spare); X(1, PLUG);
    in.start_btn_a = 1; X(1, 1, offer, 2); in.start_btn_a = 0; X(3, 1, offer, 2);
}
static void sun_spent(void)                   /* 207번: 10분을 다 쓰고 쉬는 중 */
{
    sun_start(100, 100); SUN(59); X(6000, 1, 60, 2); X(5, WAIT);
}
static void solar_examples(void)
{
    int i;
    sun_start(100, 100);                                                     /* 205 */
    reset(2); in.solar_on_a = 1; SUN(59); X(1, PLUG); in.start_btn_a = 1; X(2000, WAIT); /* 206 */
    SUN(60); X(599, WAIT); X(3, 1, 60, 2);
    sun_spent();                                                             /* 207 */
    SUN(120); X(599, WAIT); X(5, 1, 120, 2); SUN(59); X(3, WAIT);            /* 209 */
    sun_start(100, 100); SUN(59); X(3000, 1, 60, 2); SUN(60); X(1, 1, 60, 2); /* 208 */
    SUN(59); X(3000, 1, 60, 2); X(3, WAIT);
    sun_spent(); SUN(60); X(599, WAIT); SUN(59); X(1, WAIT); SUN(60); X(599, WAIT); X(1, 1, 60, 2); /* 210 */
    sun_spent(); in.stop_btn_a = 1; X(1, PLUG); in.stop_btn_a = 0; X(1, PLUG); SUN(100); X(1, PLUG); /* 211 */
    in.start_btn_a = 1; X(2, 1, 100, 2); SUN(59); X(6000, 1, 60, 2); X(2, WAIT);
    sun_start(100, 100); SUN(300); ramp(100, 200); X(5, CHG);                /* 212 */
    SUN(150); X(1, 1, 150, 2);                                               /* 줄면 그 주기에 */
    reset(2); in.solar_on_a = 1; SUN(150); in.home_load_da = 300; in.start_btn_a = 1; X(2, 1, 100, 2); /* 213 */
    sun_start(100, 100); in.home_load_da = 341; X(1, WAIT); in.home_load_da = 0; X(99, WAIT); X(2, 1, 100, 2); /* 214 */
    for (i = 0; i < 2; i++) { sun_start(100, 100); SUN(i ? -1 : 501); X(6000, 1, 60, 2); X(2, WAIT); } /* 215 */
    sun_start(500, 200);
    sun_spent(); in.start_btn_a = 1; X(1, WAIT); in.start_btn_a = 0; SUN(100); X(2000, WAIT); /* 216 */
    sun_spent(); in.solar_on_a = 0; X(3, CHG);                               /* 217 */
    sun_spent(); in.home_load_da = 400; X(5, WAIT); in.solar_on_a = 0; X(5, WAIT); in.home_load_da = 0; X(3, CHG); /* 218 */
    charging(); in.solar_on_a = 1; X(6000, 1, 60, 2); X(3, WAIT);            /* 219 */
    sun_start(100, 100); in.leak_a = 1; X(1, PLUG); in.leak_a = 0; SUN(59); X(600, PLUG); /* 220 */
    X(1399, WAIT); SUN(100); X(599, WAIT); X(3, 1, 100, 2);
    sun_spent(); for (i = 0; i < 4; i++) { SUN(100); X(599, WAIT); X(2, 1, 100, 2); SUN(0); X(1, WAIT); } /* 221 */
    /* 태양광 쉼은 집 여유 때문에 쉰 횟수에 끼지 않는다: 집 1, 2회째는 100, 3회째는 3000주기 */
    SUN(100); X(599, WAIT);
    for (i = 0; i < 3; i++) {
        X(1, 1, 100, 2); in.home_load_da = 400; X(1, WAIT); in.home_load_da = 0; X(i < 2 ? 99 : 2999, WAIT);
        if (i == 0) { X(1, 1, 100, 2); SUN(0); X(1, WAIT); SUN(100); X(599, WAIT); }
    }
    X(1, 1, 100, 2);
    /* 집 때문에 쉬는 중 태양광이 모자랐으면 60초, 태양광 모드를 꺼도 10초는 기다린다 */
    sun_start(100, 100); in.home_load_da = 400; X(1, WAIT); in.home_load_da = 0; X(50, WAIT);
    SUN(0); X(1, WAIT); SUN(100); X(599, WAIT); X(1, 1, 100, 2);
    in.home_load_da = 400; X(1, WAIT); in.home_load_da = 0; in.solar_on_a = 0; X(99, WAIT); X(1, CHG);
    /* 쉬거나 고장 나거나 모드를 껐다 켜도 보탠 시간은 이어서 센다 */
    sun_start(100, 100); SUN(0); X(3000, 1, 60, 2); in.solar_on_a = 0; X(1, 1, 61, 2);
    in.solar_on_a = 1; X(1000, 1, 60, 2); SUN(100); X(1, 1, 61, 2); in.leak_a = 1; X(1, PLUG); in.leak_a = 0;
    X(600, PLUG); X(1, 1, 100, 2); SUN(0); X(2000, 1, 60, 2); X(1, WAIT);
}
static void solar_sched(void)
{
    sched7(720); in.solar_on_a = 1; CARD(7, NOBODY); GO(HOLD(7)); SUN(200); K(900, HOLD(7)); /* 222, 223 */
    SUN(0); T(1380); K(7000, ON(7)); T(420); K(3, KEPT(7));
    /* 예약 시간 안에서 예약을 끄면 그때부터 태양광 적용. 쉬다가 다시 켜면 바로 충전 */
    T(1380); K(1, ON(7)); in.sched_on_a = 0; K(6000, 1, 60, 2, 1, 7); K(9, KEPT(7)); in.sched_on_a = 1; K(2, ON(7));
    /* 예약 시각을 기다리던 중 예약을 껐는데 태양광이 모자라면 쉰다 */
    sched7(720); in.solar_on_a = 1; CARD(7, NOBODY); GO(HOLD(7)); in.sched_on_a = 0; K(9, HOLD(7));
    SUN(100); K(599, HOLD(7)); K(1, 1, 100, 2, 1, 7);
}
static void sun2(int a, int b, int spare)     /* 집 여유 400, 둘 다 1 / 200 / 2였다가 태양광 모드 */
{
    steady(); in.meas_a_da = in.meas_b_da = 0; in.solar_on_a = a; in.solar_on_b = b; SUN(spare);
}
static void solar_one(void)                   /* 231~236: A만 태양광 */
{
    int i;
    sun2(1, 0, 80); Y(5, C(80), C(80)); SUN(0); Y(6000, C(60), C(60));       /* 231, 232 */
    for (i = 61; i <= 320; i++) Y(1, WAIT, C(i));
    Y(5, WAIT, C(320));
    SUN(80); Y(599, WAIT, C(320));                               /* 다시 붙기: 1초 */
    Y(10, WAIT, C(80)); Y(3, C(80), C(80));
    plug2(400); in.solar_on_a = 1; SUN(80); in.start_btn_b = 1; Y(3, PLUG, C(320)); in.start_btn_b = 0; /* 233 */
    in.start_btn_a = 1; Y(10, WAIT, C(80)); Y(3, C(80), C(80));
    plug2(400); in.solar_on_a = 1; SUN(80); in.start_btn_a = 1; Y(3, C(80), PLUG); in.start_btn_a = 0; /* 234 */
    in.start_btn_b = 1; Y(10, C(80), WAIT); Y(3, C(80), C(80));
    sun2(1, 0, 80); Y(1, C(80), C(80)); in.solar_on_a = 0;                   /* 235 */
    for (i = 81; i <= 200; i++) Y(1, C(i), C(i));
    Y(3, C(200), C(200));
    sun2(1, 0, 80); Y(1, C(80), C(80)); room(100); Y(3, C(80), WAIT);       /* 236, 신고 7-2 */
    /* 태양광 몫으로 낮춘 주기도 막 낮춘 때이다 */
    steady(); in.meas_a_da = 211; in.meas_b_da = 200; in.solar_on_a = 1; SUN(80); Y(1, C(80), C(80));
    /* 뜨거운 쪽이 태양광이어도 따로 낮춘다 */
    sun2(1, 0, 160); warm(); Y(1, C(160), C(160)); in.temp_a_dc = 801; Y(3, C(80), C(160));
}
static void solar_both(void)                  /* 224~230 */
{
    int i;
    sun2(1, 1, 200); Y(3, C(100), C(100)); SUN(120); Y(3, C(60), C(60));     /* 224, 225 */
    SUN(119); Y(6000, C(60), C(60));
    for (i = 61; i <= 119; i++) Y(1, C(i), WAIT);
    Y(3, C(119), WAIT);
    in.stop_btn_a = 1; Y(1, PLUG, WAIT); in.stop_btn_a = 0;                  /* 끝난 뒤부터 60초 */
    Y(598, PLUG, WAIT); Y(1, PLUG, WAIT); Y(1, PLUG, C(119));
    for (i = 0; i < 3; i++) {                                                /* 226~228 */
        const int f[] = {100, 140, 120};
        int n;
        sun2(1, 1, 120); Y(1, C(60), C(60)); SUN(59); Y(6000, C(60), C(60)); Y(3, WAIT, WAIT);
        SUN(f[i]); Y(599, WAIT, WAIT);
        if (i == 0) { Y(2000, C(100), WAIT); continue; }
        for (n = 600; n < 690; n++) Y(1, C(f[i]), WAIT);
        Y(10, C(f[i] / 2), WAIT); Y(3, C(f[i] / 2), C(f[i] / 2));
    }
    sun2(1, 1, 100); room(100); Y(7000, C(50), C(50));                       /* 229 */
    plug2(400); in.solar_on_a = in.solar_on_b = 1; SUN(80); in.start_btn_b = 1; Y(3, PLUG, C(80)); /* 230 */
    in.start_btn_b = 0; in.start_btn_a = 1; Y(2000, WAIT, C(80));
    /* 2단계 0번 줄: 예약 시작이 아니라 둘이 같은 주기에 준비됨 */
    plug2(400); in.solar_on_a = in.solar_on_b = 1; SUN(100); in.car_a = in.car_b = 1;
    in.start_btn_a = 1; Y(1, WAIT, PLUG); in.start_btn_b = 1; Y(1, WAIT, WAIT);
    in.car_a = in.car_b = 2; Y(700, C(100), WAIT);
    SUN(120); for (i = 101; i <= 120; i++) Y(1, C(i), WAIT);
    Y(579, C(120), WAIT); Y(10, C(60), WAIT); Y(3, C(60), C(60));            /* 120의 600번째부터 1초 뒤 */
}

/* bugs 7-1: 해가 모자라 한 번도 충전하지 못하면 24시간 뒤 인증이 없어진다 */
static void sun_day(int from)                 /* 낮 12시에 카드 3번으로 걸고 다음 날 from시까지 */
{
    int m;
    reset(2); warm(); in.solar_on_a = 1; T(720); CARD(3, NOBODY); GO(HOLD(3));
    for (m = 721; m <= from; m++) { T(m % 1440); K(2, HOLD(3)); }
}
static void bug7_day(void)
{
    day_over_ok = 1;
    sun_day(2159); K(700, HOLD(3)); T(720); K(3, NOBODY); SUN(200); K(700, NOBODY);
    in.start_btn_a = 1; K(3, NOBODY); in.start_btn_a = 0;                    /* 버튼만으로는 안 된다 */
    CARD(3, NOBODY); GO(ON(3));
    /* 시계가 크게 뛰거나 잠깐 이상해도 같다 */
    sun_day(720); T(1439); K(2, HOLD(3)); T(1440); K(2, HOLD(3)); T(0); K(2, HOLD(3)); T(719); K(2, HOLD(3));
    T(725); K(2, NOBODY);
    /* 기다리는 동안 누른 시작 버튼은 24시간을 새로 재지 않는다 */
    sun_day(900); GO(HOLD(3)); T(719); K(1, HOLD(3)); T(720); K(1, NOBODY);
    /* 카드로 끝내고 다시 걸면 그 카드를 댄 때부터 */
    sun_day(900); CARD(3, FREE(3)); K(1, FREE(3)); CARD(3, FREE(3)); GO(HOLD(3)); T(720); K(2, HOLD(3));
    T(899); K(1, HOLD(3)); T(900); K(1, NOBODY);
    /* 24시간 전에 충전했으면 그대로이고, 잠긴 채 쉬어도 그대로 */
    sun_day(2000); SUN(100); K(599, HOLD(3)); K(1, 1, 100, 2, 1, 3); SUN(0); K(6000, 1, 60, 2, 1, 3);
    T(719); K(2, KEPT(3)); T(720); K(2, KEPT(3)); T(700); K(2, KEPT(3)); T(1300); K(2, KEPT(3));
    /* 집 여유만 모자라 기다리는 차는 태양광 모드여도, 일반 차여도 그대로 */
    { int i; for (i = 0; i < 2; i++) {
        reset(2); warm(); in.solar_on_a = i; SUN(200); in.home_load_da = 400; T(720); CARD(3, NOBODY); GO(HOLD(3));
        T(719); K(1, HOLD(3)); T(720); K(1, HOLD(3)); T(719); K(1, HOLD(3)); in.home_load_da = 0; K(99, HOLD(3)); K(1, ON(3));
    } }
    day_over_ok = 0;
}
/* 신고 7-2: 집 여유가 12A보다 작으면 태양광이 충분한 B가 다 받고 일반 차 A는 쉰다 */
static void bug7_yield(void)
{
    int i;
    plug2(100); in.solar_on_b = 1; SUN(300); in.start_btn_a = 1; Y(5, C(100), PLUG); /* A가 하던 중 */
    in.start_btn_b = 1; Y(2000, WAIT, C(100));
    room(119); for (i = 101; i <= 119; i++) Y(1, WAIT, C(i));
    room(120); Y(99, WAIT, C(120)); Y(10, WAIT, C(60)); Y(3, C(60), C(60));  /* 12A면 다시 똑같이 */
    plug2(100); in.solar_on_b = 1; SUN(300); in.start_btn_b = 1; Y(5, PLUG, C(100)); /* B가 하던 중 */
    in.start_btn_a = 1; Y(500, WAIT, C(100));
    in.stop_btn_b = 1; Y(99, WAIT, PLUG); Y(2, C(100), PLUG);                /* B가 끝나면 10초 뒤 */
    sun2(0, 1, 300); Y(1, C(200), C(200)); room(100); Y(500, WAIT, C(100));  /* 함께 충전하던 중 */
    room(59); Y(1, WAIT, WAIT); room(100); Y(99, WAIT, WAIT); Y(300, WAIT, C(100));
    sun2(0, 1, 60); room(100); Y(500, WAIT, C(60));
    sun2(0, 1, 59); Y(1, C(60), C(60)); room(100); Y(500, C(50), C(50));     /* 태양광 부족: 전과 같다 */
    plug2(100); in.solar_on_b = 1; SUN(300); in.car_b = 3; in.start_btn_a = 1; Y(5, C(100), DONE); /* 다 찼던 차 */
    in.car_b = 2; Y(1, C(100), PLUG); in.start_btn_b = 1; Y(5990, C(100), WAIT); Y(10, C(50), WAIT); Y(9, WAIT, C(100));
}

static void fuzz_solar(void)
{
    static const int sun[] = {0, 59, 60, 80, 119, 120, 200, 500, 501};
    long i, bad = 0, boosted = 0, on2 = 0, spent = 0;
    long used[2] = {0, 0};
    int c;
    ctrl_out_t p;
    srand(11); reset(2); people = 0; in.car_b = 2; cur_line = __LINE__;
    for (i = 0; i < FUZZ_N; i++) {
        const int calm = i / 30000 % 2;           /* 흐리고 사람이 드물게 오는 구간: 10분을 다 쓰게 한다 */
        int applied[2], f[2], sum = 0, spare, room_da;
        for (c = 0; c < 2; c++) {
            if (rand() % 20000 == 0) *(c ? &in.car_b : &in.car_a) = rand() % 4;
            if (rand() % 200 == 0) *(c ? &in.car_b : &in.car_a) = 2;
            *(c ? &in.start_btn_b : &in.start_btn_a) = rand() % (calm ? 3000 : 1000) == 0;
            if (rand() % 5000 == 0) *(c ? &in.solar_on_b : &in.solar_on_a) = rand() % 4 != 0;
            if (rand() % 9000 == 0) *(c ? &in.sched_on_b : &in.sched_on_a) = rand() % 3 == 0;
            *(c ? &in.leak_b : &in.leak_a) = rand() % 30000 == 0;
        }
        in.reset_btn = rand() % 5000 == 0;
        in.sched_start_a_min = 0; in.sched_end_a_min = 700; in.sched_start_b_min = 300; in.sched_end_b_min = 1000;
        if (rand() % 50 == 0) in.clock_min = (in.clock_min + 1) % 1440;
        if (!calm || rand() % 20 == 0) random_card(500); else in.card_id = 0;
        if (rand() % 700 == 0) SUN(sun[rand() % (calm ? 4 : 9)]);
        if (rand() % 2000 == 0) in.home_load_da = rand() % 4 ? rand() % 300 : 330 + rand() % 20;
        p = o; step();
        spare = in.solar_spare_da > 500 ? 0 : in.solar_spare_da; room_da = 400 - in.home_load_da;
        f[0] = o.offer_a_da; f[1] = o.offer_b_da;
        for (c = 0; c < 2; c++) {
            const int st = c ? 300 : 0, en = c ? 1000 : 700;
            applied[c] = (c ? in.solar_on_b : in.solar_on_a) &&
                !((c ? in.sched_on_b : in.sched_on_a) && in.clock_min >= st && in.clock_min < en);
            if (applied[c]) sum += f[c];
        }
        if (f[0] && f[1] && applied[0] != applied[1] && spare >= 60 && room_da < 120) bad++;   /* 신고 7-2 */
        if (f[0] + f[1] > room_da) bad++;
        if (f[0] && f[1]) { on2++; if (f[0] != f[1]) bad++; }
        for (c = 0; c < 2; c++) {
            const int pf = c ? p.offer_b_da : p.offer_a_da, l = c ? o.lamp_b : o.lamp_a, u = c ? o.user_b : o.user_a;
            if (!u) used[c] = 0;                      /* 인증이 없어졌으면 새 충전 */
            if (applied[c] && f[c] && spare < 60) {
                used[c]++; boosted++;
                if (!pf || f[c] > 60) bad++;          /* 보탬은 하던 충전에만, 6.0A까지 */
            }
            /* 충전이 끝났거나 새로 걸었다 */
            if ((l != 2 && l != 4 && !(c ? o.fault_b : o.fault_a)) || (!pf && (c ? in.start_btn_b : in.start_btn_a)) ||
                ((c ? in.sched_on_b : in.sched_on_a) && !inside(in.clock_min, c ? 300 : 0, c ? 1000 : 700))) used[c] = 0;
            if (used[c] > 6000) bad++;
            spent += used[c] == 6000;
        }
        if (sum > spare && spare >= 60 && !(f[0] == 60 && f[1] == 60) && !(f[0] < 60 && f[1] < 60)) bad++;
    }
    checks++; people = 1;
    if (bad || !boosted || !on2 || !spent) { printf("fuzz_solar: bad=%ld boosted=%ld on2=%ld spent=%ld\n", bad, boosted, on2, spent); fails++; }
}

/* ---- 요청 8: 우선 (243~272번) ---- */
static int want_pa, want_pb;                  /* 기대하는 prio_a, prio_b */
static void chkp(int line, int n, int ra, int fa, int la, int rb, int fb, int lb)
{
    while (n-- > 0) {
        chk2(line, 1, ra, fa, la, rb, fb, lb);
        if (o.prio_a != want_pa || o.prio_b != want_pb) {
            printf("line %d (swapped=%d, %d left): prio %d %d want %d %d\n", line, swapped, n,
                   (int)o.prio_a, (int)o.prio_b, want_pa, want_pb);
            fails++;
            return;
        }
    }
}
#define P(n, ...) chkp(__LINE__, n, __VA_ARGS__)
#define PRIO(a, b) (want_pa = (a), want_pb = (b))
static void press_a(void) { in.prio_btn_a = 1; PRIO(1, 0); }
static void press_b(void) { in.prio_btn_b = 1; PRIO(0, 1); }
static void loose(void) { in.prio_btn_a = in.prio_btn_b = 0; }
static void duo(int da)                       /* 둘 다 da/2로 10초 넘게 충전 중 */
{
    const int s = da / 2 < 320 ? da / 2 : 320;
    PRIO(0, 0); both(da); warm(); P(110, C(s), C(s));
}
static void climb(void)                       /* 243번 */
{
    int i;
    for (i = 0; i <= 66; i++) {
        const int a = 201 + i, b = a / 2 < 133 ? a / 2 : 133;
        P(1, C(a), C(b)); loose();
    }
    P(20, C(267), C(133));
}
static void prio_steady(void) { duo(400); press_a(); climb(); }
static void yielding(int da)                  /* A가 우선이라 혼자 da, B는 양보하느라 쉼 */
{
    int i;
    duo(da); press_a();
    for (i = da / 2 + 1; i <= da; i++) { P(1, C(i), WAIT); loose(); }
    P(5, C(da), WAIT);
}
static void sun_yield(void)                   /* 239번: B는 태양광, A는 양보하느라 쉼 */
{
    PRIO(0, 0); a_only(100); warm(); in.solar_on_b = 1; SUN(300);
    in.start_btn_b = 1; P(5, WAIT, C(100)); in.start_btn_b = 0;
}
static void prio_two(void)
{
    int i;
    prio_steady(); in.car_a = 3; PRIO(0, 0);                                 /* 243, 244 */
    for (i = 134; i <= 320; i++) P(1, DONE, C(i));
    P(3, DONE, C(320));
    a_only(400); warm(); press_a(); P(1, C(320), PLUG); loose();             /* 245 */
    in.start_btn_b = 1; P(10, C(267), WAIT); P(20, C(267), C(133));
    PRIO(0, 0); plug2(400); warm(); in.start_btn_b = 1; P(4, PLUG, C(320)); in.start_btn_b = 0; /* 246 */
    in.start_btn_a = 1; P(5, WAIT, C(200)); press_a(); P(10, WAIT, C(133)); P(20, C(267), C(133));
    /* 붙기로 한 바로 그 주기에 눌러도 하던 쪽을 낮추고 1초를 지킨다 */
    PRIO(0, 0); plug2(400); warm(); in.start_btn_b = 1; P(4, PLUG, C(320)); in.start_btn_b = 0;
    in.start_btn_a = 1; P(10, WAIT, C(200)); press_a(); P(10, WAIT, C(133)); P(3, C(267), C(133));
    /* 하던 쪽에 우선이 걸려도 1초를 다시 잰다. 새 쪽은 절반으로 붙는다 */
    PRIO(0, 0); a_only(400); warm(); in.start_btn_b = 1; P(5, C(200), WAIT); press_a();
    for (i = 201; i <= 210; i++) P(1, C(i), WAIT);
    P(1, C(211), C(105));
    duo(400); in.cable_a_da = 100; P(3, C(100), C(100)); press_a();          /* 247 */
    for (i = 101; i <= 300; i++) P(1, C(100), C(i));
    P(3, C(100), C(300));
    prio_steady(); in.temp_a_dc = 801;                                       /* 248, 249 */
    for (i = 134; i <= 267; i++) P(1, C(133), C(i));
    P(3, C(133), C(267)); in.temp_a_dc = 749;
    for (i = 134; i <= 267; i++) P(1, C(i), C(400 - i));
    P(3, C(267), C(133));
    yielding(120);                                                           /* 250 */
    in.stop_btn_a = 1; PRIO(0, 0); P(99, PLUG, WAIT); P(3, PLUG, C(120));    /* A가 끝난 뒤 10초 */
    prio_steady(); room(60); P(1, C(60), WAIT); room(59); P(1, WAIT, WAIT);  /* 251 */
    room(400); P(99, WAIT, WAIT); P(90, C(320), WAIT); P(10, C(267), WAIT); P(20, C(267), C(133));
    prio_steady(); press_b();                                                /* 252 */
    for (i = 134; i <= 267; i++) P(1, C(i / 2 < 133 ? i / 2 : 133), C(i));
    P(3, C(133), C(267));
    duo(400); in.solar_on_b = 1; SUN(80); P(3, C(80), C(80)); press_a();     /* 253 */
    for (i = 81; i <= 320; i++) P(1, C(i), C(i < 120 ? 60 : i / 2 < 80 ? i / 2 : 80));
    P(3, C(320), C(80));
    sun_yield(); press_a(); P(300, C(100), WAIT);                            /* 254 */
    prio_steady(); in.leak_a = 1; i = 134; P(1, PLUG, C(134)); in.leak_a = 0; /* 255 */
    for (i = 135; i <= 320; i++) P(1, PLUG, C(i));
    P(600 - 186, PLUG, C(320)); P(10, WAIT, C(133)); P(3, C(267), C(133));
    duo(180); press_a(); for (i = 91; i <= 120; i++) P(1, C(i), C(60));      /* 262 */
    P(5, C(120), C(60));
    room(179); P(1, C(121), WAIT); room(180);                                /* 263 */
    for (i = 122; i <= 180; i++) P(1, C(i), WAIT);
    P(40, C(180), WAIT); P(10, C(120), WAIT); P(3, C(120), C(60));
    duo(170); in.cable_a_da = 100; P(3, C(85), C(85)); press_a();            /* 264 */
    for (i = 86; i <= 99; i++) P(1, C(i), C(60));
    for (i = 61; i <= 70; i++) P(1, C(100), C(i));
    P(3, C(100), C(70));
    yielding(170); in.temp_a_dc = 801; P(110, C(85), WAIT); P(3, C(85), C(85)); /* 265 */
    in.temp_a_dc = 749; P(1, C(86), WAIT);                                   /* 식으면 다시 양보 */
    yielding(100); press_b(); P(300, WAIT, C(100));                          /* 266 */
    in.car_b = 3; PRIO(0, 0); P(99, WAIT, DONE); P(2, C(100), DONE);
    /* 269: 다 찼던 차는 우선이어도 10분 */
    PRIO(0, 0); a_only(100); warm(); in.start_btn_b = 1; P(10, C(50), WAIT); P(1, C(50), C(50)); in.start_btn_b = 0;
    in.car_a = 3; for (i = 51; i <= 100; i++) P(1, DONE, C(i));
    in.car_a = 2; P(3, PLUG, C(100)); in.start_btn_a = 1; P(1, WAIT, C(100)); press_a();
    P(5999, WAIT, C(100)); P(300, C(100), WAIT);
    /* 270: 옮겨 가면 예약이 다시 적용된다. A는 예약 시간 밖에 우선으로 충전 중 */
    PRIO(0, 0); duo(400); T(720); press_a(); P(1, C(201), C(100)); loose(); sched_a();
    for (i = 202; i <= 267; i++) P(1, C(i), C(i / 2 < 133 ? i / 2 : 133));
    press_b(); for (i = 134; i <= 320; i++) P(1, WAIT, C(i));
    P(3, WAIT, C(320));
}
static void prio_rests(void)                  /* 271, 272: 양보는 쉰 횟수에 넣지 않는다 */
{
    int i, k;
    yielding(100);
    for (k = 0; k < 3; k++) {                 /* 여유가 잠깐 늘어 붙었다가 다시 양보 */
        room(180); for (i = 101; i <= 180; i++) P(1, C(i), WAIT);
        P(19, C(180), WAIT); P(10, C(120), WAIT); P(3, C(120), C(60));
        room(100); P(5, C(100), WAIT);
    }
    in.stop_btn_a = 1; PRIO(0, 0); P(99, PLUG, WAIT); P(3, PLUG, C(100));
    for (k = 0; k < 2; k++) { room(59); P(1, PLUG, WAIT); room(100); P(99, PLUG, WAIT); P(2, PLUG, C(100)); }
    room(59); P(1, PLUG, WAIT); room(100); P(2999, PLUG, WAIT); P(1, PLUG, C(100)); /* 진짜 세 번째 */
    /* 태양광 차에 양보한 것도 세지 않는다 */
    PRIO(0, 0); a_only(100); warm(); in.solar_on_b = 1; SUN(300);
    for (k = 0; k < 4; k++) {
        in.start_btn_b = 1; P(3, WAIT, C(100)); in.start_btn_b = 0;
        in.stop_btn_b = 1; P(99, WAIT, PLUG); P(3, C(100), PLUG); in.stop_btn_b = 0;
    }
    /* 우선인 차가 쉰 뒤의 10초와 5분은 줄지 않는다. 우선은 남는다 */
    a_only(400); warm(); press_a(); P(1, C(320), PLUG); loose();
    for (k = 0; k < 3; k++) { room(59); P(1, WAIT, PLUG); room(400); P(k < 2 ? 99 : 2999, WAIT, PLUG); P(1, C(320), PLUG); }
    /* 집 여유가 모자라 쉬는 차에 우선을 걸어도 10초는 기다린다 */
    PRIO(0, 0); a_only(400); warm(); room(59); P(1, WAIT, PLUG); room(400); P(50, WAIT, PLUG);
    press_a(); P(49, WAIT, PLUG); P(1, C(320), PLUG);
    /* 양보하느라 쉬던 차에 우선이 걸려도 집 여유 6A는 있어야 한다. 돌아오면 바로 */
    yielding(100); room(59); P(5, WAIT, WAIT); press_b(); P(3, WAIT, WAIT); loose();
    room(60); P(2, WAIT, C(60));
}
static void prio_more(void)
{
    int i, k;
    /* 다 차기 전에 풀리는 때: 카드, 차 빠짐, 과전류, 준비 안 됨, 케이블, 세 번째 고장 */
    for (k = 0; k < 5; k++) {
        prio_steady(); PRIO(0, 0);
        if (k == 0) in.stop_btn_a = 1;
        if (k == 1) in.car_a = 0;
        if (k == 2) in.car_a = 1;
        if (k == 3) in.cable_a_da = 0;
        if (k == 4) { PRIO(1, 0); in.meas_a_da = 278; P(50, C(267), C(133)); PRIO(0, 0); }
        P(1, 0, 0, k == 1 ? 0 : 1, C(134));
    }
    a_only(400); warm(); press_a(); P(1, C(320), PLUG); loose();
    for (k = 0; k < 3; k++) {
        in.leak_a = 1; if (k == 2) PRIO(0, 0);
        P(1, PLUG, PLUG); in.leak_a = 0; if (k < 2) { P(600, PLUG, PLUG); P(1, C(320), PLUG); }
    }
    press_a(); PRIO(0, 0); P(3, PLUG, PLUG);                                 /* 리셋 대기 중에는 안 걸린다 */
    /* 6절 바로 끊기: 나눈 값이 달라도 자기 값보다 1.0A 넘게 많고 합이 한도를 넘은 쪽만. 낮춘 뒤 5초는 봐준다 */
    prio_steady(); in.meas_a_da = 267; in.meas_b_da = 144; P(1, C(268), PLUG); P(1, C(269), PLUG);
    prio_steady(); in.meas_a_da = 250; in.meas_b_da = 150; P(50, C(267), C(133)); P(1, C(268), PLUG); /* 합이 한도와 같다 */
    duo(400); in.meas_a_da = in.meas_b_da = 200; press_a(); for (i = 201; i <= 250; i++) P(1, C(i), C(i / 2));
    P(1, C(251), C(125)); P(1, C(252), PLUG);                                /* 5초 기준은 그대로 */
    /* 고장 쉼 중에 걸면 이어 갈 때 우선이다. 끝난 고장에는 버튼이 필요 없다 */
    PRIO(0, 0); a_only(400); warm(); in.leak_a = 1; P(1, PLUG, PLUG); in.leak_a = 0; press_a();
    P(600, PLUG, PLUG); P(3, C(320), PLUG);
    /* 충전을 걸지 않은 차의 누름은 다른 쪽에서 옮겨 오지 않고, 계속 누르고 있어도 나중에 걸리지 않는다 */
    PRIO(0, 0); a_only(400); warm(); press_a(); P(1, C(320), PLUG); loose();
    in.prio_btn_b = 1; P(3, C(320), PLUG); in.start_btn_b = 1; P(10, C(267), WAIT); P(20, C(267), C(133));
    /* 우선 버튼은 1만 눌림이다 */
    duo(400); in.prio_btn_a = 2; P(5, C(200), C(200)); in.prio_btn_a = -1; P(5, C(200), C(200));
    /* 다른 쪽이 뜨거우면 그쪽이 못 받는 것은 우선인 쪽이 받는다 */
    prio_steady(); in.temp_b_dc = 801;
    for (i = 268; i <= 320; i++) P(1, C(i), C(66));
    P(3, C(320), C(66)); in.temp_b_dc = 749;                         /* 식으면 돌려준다 */
    for (i = 67; i <= 133; i++) P(1, C(267), C(i));
    P(3, C(267), C(133));
}
static void prio_order(void)                  /* A가 먼저인 것: 바꾸지 않고 한 번만 */
{
    int i;
    duo(400); in.prio_btn_b = 1; press_a(); climb();                         /* 267 */
    in.prio_btn_a = in.prio_btn_b = 1; P(3, C(267), C(133));
    duo(400); press_b(); /* B가 우선일 때 둘 다 누르면 A로 */
    for (i = 201; i <= 206; i++) { P(1, C(i / 2), C(i)); loose(); }
    in.prio_btn_b = 1; press_a(); P(1, C(104), C(60)); P(1, C(105), C(60));
    /* 268 */
    duo(400); press_b(); for (i = 201; i <= 267; i++) P(1, C(i / 2 < 133 ? i / 2 : 133), C(i));
    room(0); P(3, WAIT, WAIT); room(400); P(99, WAIT, WAIT); P(90, WAIT, C(320)); P(10, WAIT, C(267)); P(3, C(133), C(267));
    /* 함께 충전할 수 없으면 우선인 B가 먼저이고 A는 계속 양보한다 */
    room(0); P(1, WAIT, WAIT); room(100); P(99, WAIT, WAIT); P(500, WAIT, C(100));
    /* 같은 순간에 시작하면 우선인 B도 30초 뒤이고, 그때 A가 양보한다. 둘 다 예약을 기다리던 중
     * A는 예약을 끄고 B는 우선을 누른다 */
    for (i = 0; i < 2; i++) {
        PRIO(0, 0); plug2(i ? 400 : 100); warm(); sched_a(); sched_b(); T(720);
        in.start_btn_a = 1; P(1, WAIT, PLUG); in.start_btn_b = 1; P(2, WAIT, WAIT);
        in.sched_on_a = 0; press_b();
        if (i == 0) { P(300, C(100), WAIT); P(300, WAIT, C(100)); }
        else { P(290, C(320), WAIT); P(10, C(133), WAIT); P(3, C(133), C(267)); }
    }
}
static void chkq(int line, int n, int r, int f, int l, int p) /* A만 쓴다 */
{
    while (n-- > 0) {
        chk(line, 1, r, f, l);
        if (o.prio_a != p) { printf("line %d (swapped=%d): prio %d want %d\n", line, swapped, (int)o.prio_a, p); fails++; return; }
    }
}
#define Q(n, ...) chkq(__LINE__, n, __VA_ARGS__)
#define PUSH(...) do { in.prio_btn_a = 1; Q(1, __VA_ARGS__); in.prio_btn_a = 0; Q(1, __VA_ARGS__); } while (0)
static void noon(int car)                     /* 예약 조건, 시각 720 */
{
    reset(car); sched_a(); T(720); Q(1, PLUG, 0); in.start_btn_a = 1; Q(1, WAIT, 0); in.start_btn_a = 0; Q(3, WAIT, 0);
}
static void prio_one(void)
{
    noon(2); PUSH(CHG, 1); T(420); Q(3, CHG, 1); T(1380); Q(2, CHG, 1); T(420); Q(3, CHG, 1); /* 256 */
    in.car_a = 3; Q(1, DONE, 0); in.car_a = 2; Q(2, WAIT, 0);                /* 다 차면 풀리고 예약이 돌아온다 */
    noon(2); PUSH(CHG, 1); in.stop_btn_a = 1; Q(1, WAIT, 0); in.stop_btn_a = 0; Q(3, WAIT, 0); /* 257 */
    PUSH(WAIT, 0); T(1380); Q(3, CHG, 0);
    noon(2); in.stop_btn_a = 1; Q(1, WAIT, 0); in.stop_btn_a = 0; Q(1, WAIT, 0); PUSH(WAIT, 0); /* 258 */
    sun_spent(); PUSH(CHG, 1); Q(7000, CHG, 1);                              /* 259 */
    reset(2); in.start_btn_a = 1; in.stop_btn_a = 1; Q(2, PLUG, 0); in.stop_btn_a = in.start_btn_a = 0; PUSH(PLUG, 0); /* 260 */
    in.start_btn_a = 1; Q(3, CHG, 0);
    charging(); PUSH(CHG, 1); PUSH(CHG, 1); PUSH(CHG, 1);                    /* 261 */
    /* 켜질 때부터 눌려 있던 버튼은 누른 것이 아니다 */
    reset(2); in.prio_btn_a = 1; power_on(); in.start_btn_a = 0; Q(1, PLUG, 0); in.start_btn_a = 1; Q(3, CHG, 0);
    in.prio_btn_a = 0; Q(1, CHG, 0); in.prio_btn_a = 1; Q(1, CHG, 1);
    /* 예약 시각을 기다리던, 준비 안 된 차: 60초만 기다리고 풀리며 예약으로 돌아간다 */
    noon(1); PUSH(WAIT, 1); Q(598, WAIT, 1); Q(1, WAIT, 0); in.car_a = 2; Q(5, WAIT, 0); T(1380); Q(1, CHG, 0);
    /* 예약 시간 안에 준비를 기다리던 차는 우선을 눌러도 60초로 끝나지 않는다 */
    noon(1); T(1380); Q(700, WAIT, 0); PUSH(WAIT, 1); Q(700, WAIT, 1); in.car_a = 2; Q(2, CHG, 1);
    /* 시각이 이상해 끊긴 충전도 우선으로 잇는다 */
    noon(2); T(1380); Q(2, CHG, 0); T(-1); Q(2, WAIT, 0); PUSH(CHG, 1); Q(3, CHG, 1);
    /* 우선으로 예약 시간 밖에 충전하다 쉬는 중에 취소하면 예약 기다림 */
    noon(2); PUSH(CHG, 1); in.home_load_da = 400; Q(1, WAIT, 1); in.start_btn_a = 1; Q(1, WAIT, 0);
    in.home_load_da = 0; Q(200, WAIT, 0); T(1380); Q(1, CHG, 0);
}
/* 오래 두어 안정된 뒤: 6A 이상, 두 배 이상, 여유를 다 씀. 집 여유와 케이블, 온도를 모두 바꿔 본다 */
static void prio_sweep(void)
{
    static const int cab[] = {60, 61, 100, 160, 320};
    int da, a, b, hot, bad = 0;
    for (da = 60; da <= 700; da += da < 200 ? 7 : 47) for (a = 0; a < 5; a++) for (b = 0; b < 5; b++) for (hot = 0; hot < 2; hot++) {
        int f, g, capa = cab[a];
        PRIO(0, 0); plug2(da); warm(); in.cable_a_da = cab[a]; in.cable_b_da = cab[b];
        in.start_btn_a = 1; step(); in.start_btn_b = 1; step(); in.prio_btn_a = 1; step(); loose();
        for (f = 0; f < 400; f++) step();
        if (hot) { in.temp_a_dc = 801; capa = o.offer_a_da / 2 > 60 ? o.offer_a_da / 2 : 60; for (f = 0; f < 500; f++) step(); }
        f = o.offer_a_da; g = o.offer_b_da;
        checks++;
        if (!o.prio_a || f < 60 || f > capa || (g && g < 60) || f + g > da) bad++;
        else if (g ? (f < 2 * g && f != capa) : (da >= 180 || da - capa >= 60)) bad++;
        else if (g ? (da - f - g > 1 && !(f == capa && g == cab[b])) : f != (da < capa ? da : capa)) bad++;
        if (bad) { printf("sweep: room %d cable %d/%d hot %d got %d %d\n", da, cab[a], cab[b], hot, f, g); fails++; return; }
    }
}
static void fuzz_prio(void)
{
    static const int cab[] = {60, 80, 130, 200, 320, 320};
    static const int sun[] = {0, 59, 60, 80, 120, 200, 500};
    long i, bad = 0, both_on = 0, twice = 0, out = 0, moved = 0;
    int c, warm_age[2] = {0, 0};
    ctrl_out_t p;
    srand(21); reset(2); warm(); people = 0; in.car_b = 2; cur_line = __LINE__;
    for (i = 0; i < FUZZ_N; i++) {
        int f[2], pr[2], r = 0, room_da;
        for (c = 0; c < 2; c++) {
            if (rand() % 6000 == 0) *(c ? &in.car_b : &in.car_a) = rand() % 4;
            if (rand() % 100 == 0) *(c ? &in.car_b : &in.car_a) = 2;
            *(c ? &in.start_btn_b : &in.start_btn_a) = rand() % 300 == 0;
            *(c ? &in.stop_btn_b : &in.stop_btn_a) = rand() % 3000 == 0;
            *(c ? &in.prio_btn_b : &in.prio_btn_a) = rand() % 1500 == 0;
            if (rand() % 5000 == 0) *(c ? &in.solar_on_b : &in.solar_on_a) = rand() % 3 == 0;
            if (rand() % 5000 == 0) *(c ? &in.sched_on_b : &in.sched_on_a) = rand() % 3 == 0;
            if (rand() % 3000 == 0) *(c ? &in.cable_b_da : &in.cable_a_da) = cab[rand() % 6];
            if (rand() % 4000 == 0) *(c ? &in.temp_b_dc : &in.temp_a_dc) = rand() % 3 ? 250 : 801;
            *(c ? &in.leak_b : &in.leak_a) = rand() % 20000 == 0;
            warm_age[c] = (c ? in.temp_b_dc : in.temp_a_dc) > 800 ? 0 : warm_age[c] + 1;
        }
        in.reset_btn = rand() % 3000 == 0;
        in.sched_start_a_min = 0; in.sched_end_a_min = 700; in.sched_start_b_min = 300; in.sched_end_b_min = 1000;
        if (rand() % 100 == 0) in.clock_min = (in.clock_min + 1) % 1440;
        random_card(700);
        if (rand() % 1000 == 0) SUN(sun[rand() % 7]);
        if (rand() % 1000 == 0) room(rand() % 3 ? 60 + rand() % 160 : 50 + rand() % 600);
        p = o; step();
        room_da = 1000 - in.home_load_da; if (in.home_limit_da != 1000) room_da = in.home_limit_da - in.home_load_da;
        f[0] = o.offer_a_da; f[1] = o.offer_b_da; pr[0] = o.prio_a; pr[1] = o.prio_b;
        if ((f[0] || f[1]) && f[0] + f[1] > room_da) bad++;
        moved += (p.prio_a && pr[1]) || (p.prio_b && pr[0]);
        for (c = 0; c < 2; c++) {
            const int pf = c ? p.offer_b_da : p.offer_a_da, m = in.clock_min;
            const int off = (c ? in.sched_on_b : in.sched_on_a) && !(c ? m >= 300 && m < 1000 : m < 700);
            if (f[c] > (c ? in.cable_b_da : in.cable_a_da) || (pf && f[c] > pf + 1)) bad++;
            if (f[c] && off) { if (pr[c]) out++; else bad++; }               /* 2절 9번 */
            if (f[c] && f[c] < 60 && (pr[0] || pr[1]) && (!pf || pf >= 60)) bad++; /* 우선 때문에 6A 밑으로 내리지 않는다 */
            if (pr[c]) r = c + 1;
        }
        if (f[0] && f[1]) {
            both_on++;
            if (r) {
                const int hi = f[r - 1], lo = f[2 - r];
                if (hi >= 2 * lo) twice++;
                else if (hi != (r == 1 ? in.cable_a_da : in.cable_b_da) && warm_age[r - 1] > 330 && lo > 60) bad++;
            } else if (f[0] != f[1] && warm_age[0] > 330 && warm_age[1] > 330 && i > 400) {
                bad++;
            }
        }
    }
    checks++; people = 1;
    if (bad || !both_on || !twice || !out || !moved) {
        printf("fuzz_prio: bad=%ld both=%ld twice=%ld out=%ld moved=%ld\n", bad, both_on, twice, out, moved); fails++;
    }
}

/* ---- 요청 9: 정전 뒤 복귀. 괄호 안은 requirements.md 7절의 번호 ---- */
static int now_n;                /* 다음에 부를 주기의 번호 */
typedef struct { int r, f, l, lock, user; } want_t;
static void back(void)           /* 273번 앞의 조건. 전원이 들어온 직후 */
{
    static const ctrl_in_t z;
    in = z; in.cable_a_da = in.cable_b_da = 200; in.home_limit_da = 400;
    in.car_a = 2; in.saved_ok = 1; in.saved_user_a = 7; in.saved_lamp_a = 2;
    power_on(); now_n = 0;
}
static void outage(int minute, int cut_min)
{
    in.sched_on_a = 1; in.sched_start_a_min = 1380; in.sched_end_a_min = 420;
    in.clock_min = minute; in.outage_min = cut_min;
}
static void back2(void)          /* 290번 앞의 조건 */
{
    back(); in.cable_a_da = in.cable_b_da = 320; in.car_b = 2; in.saved_lamp_b = 2; in.saved_user_b = 8;
}
/* now_n이 end가 될 때까지 돌리며 A(c = 0)나 B(c = 1)를 본다 */
static int off(int c, want_t w, int prio)
{
    return (c ? o.relay_b : o.relay_a) != w.r || (c ? o.offer_b_da : o.offer_a_da) != w.f ||
           (c ? o.lamp_b : o.lamp_a) != w.l || (c ? o.lock_b : o.lock_a) != w.lock ||
           (c ? o.user_b : o.user_a) != w.user || (c ? o.prio_b : o.prio_a) != prio;
}
static void until(int line, int end, want_t a, int pa, const want_t *b, int pb)
{
    cur_line = line;
    while (now_n < end) {
        step(); checks++;
        if (off(0, a, pa) || (b && off(1, *b, pb))) {
            printf("line %d (swapped %d) cycle %d: A %d/%d/%d/%d/%d/%d B %d/%d/%d/%d/%d/%d\n", line, swapped, now_n,
                   (int)o.relay_a, (int)o.offer_a_da, (int)o.lamp_a, (int)o.lock_a, (int)o.user_a, (int)o.prio_a,
                   (int)o.relay_b, (int)o.offer_b_da, (int)o.lamp_b, (int)o.lock_b, (int)o.user_b, (int)o.prio_b);
            fails++; now_n = end; return;
        }
        now_n++;
    }
}
static const want_t HOLD = {0, 0, 4, 1, 7}, RUN = {1, 200, 2, 1, 7}, FREE = {0, 0, 1, 0, 7}, NONE = {0, 0, 1, 0, 0},
                    HOLD8 = {0, 0, 4, 1, 8}, LOOSE = {0, 0, 4, 0, 7};
#define U(end, w)      until(__LINE__, end, w, 0, NULL, 0)
#define UP(end, w, p)  until(__LINE__, end, w, p, NULL, 0)
#define U2(end, a, pa, b, pb) do { const want_t wb_ = b; until(__LINE__, end, a, pa, &wb_, pb); } while (0)
#define CHG_AT(da, user) ((want_t){1, da, 2, 1, user})
#define ONCE(field, v, w, p) do { in.field = (v); UP(now_n + 1, w, p); in.field = 0; } while (0)

static void back_one(void)
{
    static const want_t gone = {0, 0, 0, 0, 0}, full = {0, 0, 3, 1, 7};
    int i;
    back(); U(3000, HOLD); U(3100, RUN);                                     /* 273 */
    back(); U(1000, HOLD); ONCE(start_btn_a, 1, HOLD, 0); U(3000, HOLD); U(3010, RUN); /* 274 */
    back(); U(500, HOLD); ONCE(stop_btn_a, 1, HOLD, 0); U(3000, HOLD); U(3010, RUN);
    back(); U(1000, HOLD); ONCE(card_id, 7, FREE, 0); U(12000, FREE);          /* 275 */
    back(); in.card_id = 7; U(3000, HOLD); U(3100, RUN);                     /* 276 */
    in.card_id = 0; U(3101, RUN); ONCE(card_id, 7, FREE, 0); U(3200, FREE);
    back(); in.card_id = 9; U(3000, HOLD); U(3100, RUN);
    back(); in.saved_ok = 0; U(4000, NONE);                                  /* 277 */
    back(); in.saved_ok = 2; U(4000, NONE);
    back(); in.car_a = 0; U(1, gone); in.car_a = 2; U(4000, NONE);           /* 278 */
    back(); in.saved_lamp_a = 4; U(3000, HOLD); U(3100, RUN);                /* 279 */
    back(); in.home_load_da = 400; U(4000, HOLD); in.home_load_da = 0; U(4099, HOLD); U(4200, RUN); /* 280 */
    back(); in.solar_on_a = 1; U(4000, HOLD); in.solar_spare_da = 100; U(4599, HOLD); U(4700, CHG_AT(100, 7)); /* 281 */
    back(); in.car_a = 1; U(5000, HOLD); in.car_a = 2; U(5010, RUN);         /* 282 */
    back(); in.saved_lamp_a = 3; in.car_a = 3; U(4000, full);                /* 283 */
    /* 읽는 것은 첫 주기뿐이다 */
    back(); U(1, HOLD); in.saved_ok = 0; in.saved_user_a = 9; in.saved_lamp_a = 0; U(3000, HOLD); U(3010, RUN);
    /* 범위 밖의 기록, 두 커넥터에 같은 카드 */
    back(); in.saved_user_a = 51; U(3100, NONE);
    back(); in.saved_lamp_a = 5; U(3100, NONE);
    back(); in.saved_user_b = 7; U(3100, NONE);
    back(); in.saved_prio_a = 2; U(3000, HOLD); U(3010, RUN);
    /* 전류를 못 쓰는 차: 케이블 비정상은 끝난 것이다 */
    back(); in.cable_a_da = 0; U(1, HOLD); in.cable_a_da = 200; U(3100, HOLD);
    /* 집 여유가 돌아오기 전에 시작 버튼: 충전하던 차는 취소, 기다리던 차는 그대로 */
    for (i = 0; i < 2; i++) {
        back(); in.saved_lamp_a = i ? 4 : 2; in.home_load_da = 400; U(3500, HOLD); ONCE(start_btn_a, 1, HOLD, 0);
        in.home_load_da = 0; U(3600, HOLD); U(3700, i ? RUN : HOLD);
    }
    /* 새로 건 차는 기다리지 않는다 */
    back(); in.saved_lamp_a = 0; U(100, NONE); ONCE(card_id, 3, NONE, 0); ONCE(start_btn_a, 1, CHG_AT(200, 3), 0);
    /* 태양광: 정전된 시간도 24시간에 넣는다. 충전하던 차는 제한이 없다 */
    day_over_ok = 1;
    for (i = 0; i < 3; i++) {
        back(); in.saved_lamp_a = i ? 4 : 2; in.solar_on_a = 1; in.outage_min = i == 1 ? 1440 : 1430;
        U(3001, HOLD); U(3002, i == 1 ? NONE : HOLD);
        if (i == 2) { in.clock_min = 9; U(3010, HOLD); in.clock_min = 10; U(3020, NONE); }
        if (i == 0) { in.clock_min = 1000; U(3010, HOLD); in.clock_min = 900; U(3020, HOLD); }
    }
    day_over_ok = 0;
}
static void back_sched(void)
{
    back(); outage(240, 60); U(3000, HOLD); U(3001, RUN); in.clock_min = 420; U(3100, RUN); /* 284 */
    in.clock_min = 479; U(3200, RUN); in.clock_min = 480; U(3300, HOLD);
    in.clock_min = 1380; U(3310, RUN); in.clock_min = 420; U(3320, HOLD);    /* 다음 날은 원래대로 */
    back(); outage(450, 60); U(3000, HOLD); U(3010, RUN); in.clock_min = 479; U(3100, RUN); /* 285 */
    in.clock_min = 480; U(3200, HOLD);
    back(); outage(1378, 58); in.saved_lamp_a = 4; U(1200, HOLD); in.clock_min = 1380; U(3000, HOLD); /* 286 */
    U(3010, RUN); in.clock_min = 420; U(3020, HOLD);
    back(); outage(120, 60); in.saved_lamp_a = 1; U(10, FREE); ONCE(start_btn_a, 1, FREE, 0); U(100, FREE); /* 287 */
    in.clock_min = 420; U(200, LOOSE); in.clock_min = 1380; U(210, RUN);
    /* 한낮에 돌아와도 남았던 만큼 충전한다. 며칠이어도 같다 */
    back(); outage(720, 720 + 2 * 1440 + 60); U(3000, HOLD); U(3010, RUN); in.clock_min = 1199; U(3020, RUN);
    in.clock_min = 1200; U(3030, HOLD);
    /* 정전된 시간이나 기록이 이상하면, 또는 기다리던 차이면 늘리지 않는다 */
    back(); outage(450, 10001); U(3100, HOLD);
    back(); outage(450, -1); U(3100, HOLD);
    back(); outage(450, 60); in.saved_lamp_a = 4; U(3100, HOLD);
    /* 설정을 바꾸면 늘린 것은 없어진다 */
    back(); outage(450, 60); U(3000, HOLD); U(3010, RUN); in.sched_end_a_min = 421; U(3020, HOLD);
    in.sched_end_a_min = 420; U(3030, HOLD);
    /* 첫 정상 시각부터 잰다 */
    back(); outage(-1, 60); U(3500, HOLD); in.clock_min = 450; U(3510, RUN); in.clock_min = 480; U(3520, HOLD);
    /* 정전된 때가 예약 끝 시각이면 남은 것이 없다 */
    back(); outage(480, 60); U(3100, HOLD);
    back(); outage(480, 61); U(3000, HOLD); U(3010, RUN); in.clock_min = 481; U(3020, HOLD);
}
static void back_fault(void)
{
    int i;
#define FLT(f, n) do { checks++; if (o.fault_a != (f) || o.need_reset_a != (n)) { \
        printf("line %d: fault %d/%d\n", __LINE__, (int)o.fault_a, (int)o.need_reset_a); fails++; } } while (0)
    back(); in.saved_lamp_a = 1; in.saved_fault_a = 1; in.saved_need_reset_a = 1; U(36000, FREE); FLT(1, 1); /* 288 */
    ONCE(reset_btn, 1, FREE, 0); FLT(0, 0); U(36100, FREE); ONCE(start_btn_a, 1, RUN, 0); U(36200, RUN);
    back(); in.saved_lamp_a = 1; in.saved_fault_a = 1; U(600, FREE); FLT(1, 0); U(601, LOOSE); FLT(0, 0); /* 289 */
    U(3000, LOOSE); U(3010, RUN);
    /* 고장으로 멈춘 차: 정지와 시작 버튼은 무시하고, 고장 횟수는 1에서 이어진다 */
    back(); in.saved_lamp_a = 1; in.saved_fault_a = 2; U(100, FREE); FLT(2, 0);
    ONCE(stop_btn_a, 1, FREE, 0); ONCE(start_btn_a, 1, FREE, 0); U(600, FREE); U(700, LOOSE);
    ONCE(stop_btn_a, 1, LOOSE, 0); U(3000, LOOSE); U(3010, RUN);
    for (i = 0; i < 2; i++) {
        ONCE(leak_a, 1, FREE, 0); FLT(1, i); U(now_n + 600, FREE);
        if (i == 0) U(now_n + 5, RUN);
    }
    U(now_n + 5000, FREE); FLT(1, 1);
    /* 고장 중에 카드를 대고 시작 버튼 */
    back(); in.saved_lamp_a = 1; in.saved_fault_a = 1; U(100, FREE); ONCE(card_id, 7, FREE, 0); ONCE(start_btn_a, 1, FREE, 0);
    ONCE(stop_btn_a, 1, FREE, 0); U(600, FREE); U(3000, LOOSE); U(3010, RUN);
    /* 리셋을 기다리면 저장된 고장 표시가 0이어도 표시한다. 차를 뽑아도 남는다 */
    back(); in.saved_need_reset_a = 1; in.saved_lamp_a = 1; U(5, FREE); FLT(1, 1);
    in.car_a = 0; U(10, ((want_t){0, 0, 0, 0, 0})); FLT(1, 1);
    /* 켤 때 원인이 있고, 5분 뒤에 없어진다 */
    back(); in.leak_a = 1; U(4000, FREE); in.leak_a = 0; U(4600, FREE); U(4610, RUN);
}
static void back_two(void)
{
    int i;
    back2(); U2(3000, HOLD, 0, HOLD8, 0); U2(3590, CHG_AT(320, 7), 0, HOLD8, 0);   /* 290 */
    U2(3600, CHG_AT(200, 7), 0, HOLD8, 0); U2(3700, CHG_AT(200, 7), 0, CHG_AT(200, 8), 0);
    for (i = 0; i < 5; i++) {    /* 291, 293~295: B가 먼저 */
        const int p = i == 0;
        back2(); in.saved_prio_b = p;
        if (i >= 1) {
            outage(240, 60); in.sched_on_b = 1; in.sched_start_b_min = 1380; in.sched_end_b_min = 360;
            if (i == 2) in.sched_on_a = 0;
            if (i == 3) { in.clock_min = 1400; in.outage_min = 10; in.sched_end_a_min = 60; in.sched_end_b_min = 1430; }
            if (i == 4) { in.saved_prio_a = 1; in.saved_prio_b = 0; }
        }
        if (i == 4) {                                                        /* 296: A가 먼저 */
            U2(3000, HOLD, 1, HOLD8, 0); U2(3590, CHG_AT(320, 7), 1, HOLD8, 0); U2(3600, CHG_AT(267, 7), 1, HOLD8, 0);
            U2(3700, CHG_AT(267, 7), 1, CHG_AT(133, 8), 0);
            continue;
        }
        U2(3000, HOLD, 0, HOLD8, p); U2(3590, HOLD, 0, CHG_AT(320, 8), p); U2(3600, HOLD, 0, CHG_AT(p ? 267 : 200, 8), p);
        U2(3700, CHG_AT(p ? 133 : 200, 7), 0, CHG_AT(p ? 267 : 200, 8), p);
    }
    back2(); in.car_a = 1; U2(3000, HOLD, 0, HOLD8, 0); U2(3100, HOLD, 0, CHG_AT(320, 8), 0); in.car_a = 2; /* 292 */
    U2(3590, HOLD, 0, CHG_AT(320, 8), 0); U2(3600, HOLD, 0, CHG_AT(200, 8), 0); U2(3610, CHG_AT(200, 7), 0, CHG_AT(200, 8), 0);
    /* 먼저 붙은 쪽이 끝나면 1분을 기다리지 않는다 */
    back2(); in.saved_prio_b = 1; U2(3000, HOLD, 0, HOLD8, 1); U2(3200, HOLD, 0, CHG_AT(320, 8), 1);
    in.car_b = 3; { static const want_t f8 = {0, 0, 3, 1, 8}; U2(3210, CHG_AT(320, 7), 0, f8, 0); }
    /* 함께 충전할 수 없는 여유: 우선인 쪽만 이어 간다. 늦게 온 우선은 1분 뒤에 이어받는다 */
    back2(); in.home_load_da = 300; in.saved_prio_b = 1; U2(3000, HOLD, 0, HOLD8, 1); U2(4500, HOLD, 0, CHG_AT(100, 8), 1);
    back2(); in.home_load_da = 300; in.saved_prio_b = 1; in.car_b = 1; U2(3000, HOLD, 0, HOLD8, 1);
    U2(3100, CHG_AT(100, 7), 0, HOLD8, 1); in.car_b = 2; U2(3600, CHG_AT(100, 7), 0, HOLD8, 1); U2(3700, HOLD, 0, CHG_AT(100, 8), 1);
    /* 여유 10A, 늦게 온 태양광 차도 1분을 지킨 뒤 이어받는다 */
    back2(); in.home_load_da = 300; in.solar_on_b = 1; in.solar_spare_da = 300; in.car_b = 1; U2(3000, HOLD, 0, HOLD8, 0);
    U2(3100, CHG_AT(100, 7), 0, HOLD8, 0); in.car_b = 2; U2(3590, CHG_AT(100, 7), 0, HOLD8, 0); U2(3600, CHG_AT(50, 7), 0, HOLD8, 0);
    U2(3700, HOLD, 0, CHG_AT(100, 8), 0);
    /* 복귀 중 멈춘 쪽도 다시 걸면 간격을 지킨다 */
    back2(); U2(1000, HOLD, 0, HOLD8, 0); ONCE(card_id, 7, FREE, 0); U2(3000, FREE, 0, HOLD8, 0);
    U2(3200, FREE, 0, CHG_AT(320, 8), 0); ONCE(start_btn_a, 1, HOLD, 0); U2(3590, HOLD, 0, CHG_AT(320, 8), 0);
    U2(3600, HOLD, 0, CHG_AT(200, 8), 0); U2(3610, CHG_AT(200, 7), 0, CHG_AT(200, 8), 0);
}
static void back_card(void)
{
    back(); U(1000, HOLD); ONCE(card_id, 7, FREE, 0); U(1100, FREE); ONCE(start_btn_a, 1, HOLD, 0); U(3000, HOLD); U(3010, RUN); /* 297 */
    back(); U(1000, HOLD); ONCE(card_id, 7, FREE, 0); U(4000, FREE); ONCE(start_btn_a, 1, RUN, 0); U(4010, RUN); /* 298 */
    back(); U(1000, HOLD); ONCE(card_id, 7, FREE, 0); U(7000, FREE); ONCE(start_btn_a, 1, FREE, 0); U(7100, FREE); /* 299 */
    ONCE(card_id, 7, FREE, 0); ONCE(start_btn_a, 1, RUN, 0);
    back(); U(1000, HOLD); ONCE(card_id, 7, FREE, 0); U(6999, FREE); ONCE(start_btn_a, 1, RUN, 0);
    back(); U(1000, HOLD); ONCE(card_id, 7, FREE, 0); U(6000, FREE); ONCE(card_id, 7, FREE, 0); U(11000, FREE); ONCE(start_btn_a, 1, RUN, 0);
    back(); outage(240, 60); U(1000, HOLD); ONCE(card_id, 7, FREE, 0); U(1100, FREE); ONCE(start_btn_a, 1, HOLD, 0); /* 300 */
    U(3000, HOLD); in.clock_min = 479; U(3010, RUN); in.clock_min = 480; U(3020, HOLD);
    back(); in.reset_btn = 1; U(100, NONE); in.reset_btn = 0; ONCE(card_id, 3, NONE, 0); ONCE(start_btn_a, 1, CHG_AT(200, 3), 0); /* 301 */
    back(); in.saved_lamp_a = 1; U(1000, FREE); ONCE(card_id, 7, FREE, 0); U(1100, FREE); ONCE(start_btn_a, 1, RUN, 0); /* 302 */
    back(); in.saved_prio_a = 1; UP(1000, HOLD, 1); ONCE(card_id, 7, FREE, 0); U(1100, FREE); ONCE(start_btn_a, 1, HOLD, 0); /* 303 */
    U(3000, HOLD); U(3010, RUN);
    back(); in.saved_prio_a = 1; UP(1000, HOLD, 1); ONCE(card_id, 7, FREE, 0); ONCE(prio_btn_a, 1, FREE, 0); U(1100, FREE); /* 304 */
    ONCE(start_btn_a, 1, HOLD, 0); U(1200, HOLD); ONCE(prio_btn_a, 1, HOLD, 1); UP(3000, HOLD, 1); UP(3010, RUN, 1);
    back(); outage(720, 60); in.saved_prio_a = 1; UP(1000, HOLD, 1); ONCE(card_id, 7, LOOSE, 0); U(1100, LOOSE); /* 305 */
    ONCE(start_btn_a, 1, HOLD, 0); U(4000, HOLD); ONCE(prio_btn_a, 1, RUN, 1); UP(4010, RUN, 1);
    back(); outage(720, 60); in.saved_prio_a = 1; UP(1000, HOLD, 1); ONCE(card_id, 7, LOOSE, 0); U(1100, LOOSE);
    ONCE(start_btn_a, 1, HOLD, 0); U(2000, HOLD); ONCE(prio_btn_a, 1, HOLD, 1); UP(3000, HOLD, 1); UP(3010, RUN, 1);
    /* 카드와 시작 버튼을 같은 주기에: 그대로 복귀 대기, 우선만 풀린다 */
    back(); in.saved_prio_a = 1; UP(1000, HOLD, 1); in.card_id = 7; ONCE(start_btn_a, 1, HOLD, 0); in.card_id = 0;
    checks++; if (o.card_msg != 1) { printf("line %d: card_msg\n", __LINE__); fails++; }
    U(3000, HOLD); U(3010, RUN);
    /* 충전하던 차였다는 것도 되돌린다: 집 여유로 쉬는 중의 시작 버튼은 취소 */
    back(); U(1000, HOLD); ONCE(card_id, 7, FREE, 0); ONCE(start_btn_a, 1, HOLD, 0); in.home_load_da = 400; U(3500, HOLD);
    ONCE(start_btn_a, 1, HOLD, 0); in.home_load_da = 0; U(3800, HOLD);
}
/* 아무 때나 정전된다. 방해하는 것이 없으면 이어 가던 차는 5분 뒤부터, 늦어도 10분 안에 충전한다 */
static void fuzz_back(void)
{
    int round, k, c, resumed = 0, both = 0, bad = 0;
    srand(99); reset(2); cur_line = __LINE__;
    for (round = 0; round < 400; round++) {
        ctrl_out_t cut;
        int first[2] = {-1, -1}, go[2];
        const int life = rand() % 9000;
        for (k = 0; k < life; k++) {     /* 평소: 아무거나 누른다 */
            for (c = 0; c < 2; c++) {
                int32_t *car = c ? &in.car_b : &in.car_a;
                if (rand() % 3000 == 0) *car = rand() % 4;
                if (rand() % 100 == 0 && *car != 3) *car = 2;
                *(c ? &in.start_btn_b : &in.start_btn_a) = rand() % 200 == 0;
                *(c ? &in.stop_btn_b : &in.stop_btn_a) = rand() % 2000 == 0;
                *(c ? &in.prio_btn_b : &in.prio_btn_a) = rand() % 2000 == 0;
                *(c ? &in.leak_b : &in.leak_a) = rand() % 8000 == 0;
            }
            if (rand() % 3000 == 0) in.home_load_da = rand() % 380;
            if (rand() % 3000 == 0) in.home_load_da = 0;
            in.reset_btn = rand() % 2000 == 0;
            in.card_id = in.card_id ? 0 : rand() % 400 == 0 ? 1 + rand() % 4 : 0;
            step();
            if (o.offer_a_da + o.offer_b_da > 400 - in.home_load_da && (o.relay_a || o.relay_b)) bad++;
        }
        cut = o;
        in.saved_ok = 1; in.outage_min = rand() % 3000;
        in.saved_lamp_a = cut.lamp_a; in.saved_user_a = cut.user_a; in.saved_prio_a = cut.prio_a;
        in.saved_fault_a = cut.fault_a; in.saved_need_reset_a = cut.need_reset_a;
        in.saved_lamp_b = cut.lamp_b; in.saved_user_b = cut.user_b; in.saved_prio_b = cut.prio_b;
        in.saved_fault_b = cut.fault_b; in.saved_need_reset_b = cut.need_reset_b;
        in.card_id = in.start_btn_a = in.start_btn_b = in.stop_btn_a = in.stop_btn_b = in.reset_btn = 0;
        in.prio_btn_a = in.prio_btn_b = in.leak_a = in.leak_b = 0;
        if (in.car_a) in.car_a = in.car_a == 3 ? 3 : 2;
        if (in.car_b) in.car_b = in.car_b == 3 ? 3 : 2;
        in.home_load_da = rand() % 220;
        power_on();
        go[0] = cut.user_a && in.car_a == 2 && !cut.need_reset_a && (cut.relay_a || cut.lamp_a == 4 || (cut.fault_a && cut.lamp_a == 1));
        go[1] = cut.user_b && in.car_b == 2 && !cut.need_reset_b && (cut.relay_b || cut.lamp_b == 4 || (cut.fault_b && cut.lamp_b == 1));
        for (k = 0; k <= 6000; k++) {
            step(); checks++;
            if (o.relay_a && first[0] < 0) first[0] = k;
            if (o.relay_b && first[1] < 0) first[1] = k;
            if (k == 0 && (o.need_reset_a != cut.need_reset_a || o.need_reset_b != cut.need_reset_b)) bad++;
        }
        for (c = 0; c < 2; c++) {
            const int want = !go[c] ? -1 : !go[1 - c] ? 3000 :
                             (cut.prio_b ? c == 1 : c == 0) ? 3000 : 3600;
            if (first[c] != want) { if (bad < 5) printf("fuzz_back round %d conn %d: %d want %d\n", round, c, first[c], want); bad++; }
            resumed += go[c];
        }
        both += go[0] && go[1];
    }
    checks++;
    if (bad || !resumed || !both) { printf("fuzz_back: bad=%d resumed=%d both=%d\n", bad, resumed, both); fails++; }
}

/* ---- 정비 모드와 시험 (7절 306~330번). people = 0 ---- */
static int svc_n;                /* 상황의 일이 일어난 주기가 0번째 */
static void svc(int room)
{
    static const ctrl_in_t z;
    in = z; in.cable_a_da = in.cable_b_da = 320; in.home_limit_da = 400; in.home_load_da = 400 - room;
    in.temp_a_dc = in.temp_b_dc = 250; in.service_key = 1;
    power_on(); step(); step(); svc_n = 0;
}
static int same_a(int r, int f, int l, int t) { return o.relay_a == r && o.offer_a_da == f && o.lamp_a == l && o.test_on_a == t; }
static int same_b(int r, int f, int l) { return o.relay_b == r && o.offer_b_da == f && o.lamp_b == l; }
static void chkv(int line, int upto, int two, int r, int f, int l, int t, int rb, int fb, int lb)
{
    cur_line = line;
    for (; svc_n <= upto; svc_n++) {
        step(); checks++;
        in.test_btn_a = in.test_btn_b = 0;
        if (!same_a(r, f, l, t) || (two && !same_b(rb, fb, lb))) {
            printf("line %d (swapped=%d, n=%d): got %d/%d/%d/%d %d/%d/%d\n", line, swapped, svc_n, (int)o.relay_a,
                   (int)o.offer_a_da, (int)o.lamp_a, (int)o.test_on_a, (int)o.relay_b, (int)o.offer_b_da, (int)o.lamp_b);
            fails++; svc_n = upto + 1;
            return;
        }
    }
}
/* n번째 주기까지 */
#define V(n, ...)  chkv(__LINE__, n, 0, __VA_ARGS__, 0, 0, 0)
#define V2(n, ...) chkv(__LINE__, n, 1, __VA_ARGS__)
#define T1(l) 1, 60, l, 1
#define T0(l) 0, 0, l, 0
#define OKAY(c) do { checks++; if (!(c)) { printf("line %d (swapped=%d): %s\n", __LINE__, swapped, #c); fails++; } } while (0)

static void svc_one(void)
{
    svc(400); in.test_btn_a = 1; V(1199, T1(0)); V(1400, T0(0));             /* 306 */
    svc(400); in.service_key = 0; in.test_btn_a = 1; V(5, T0(0)); OKAY(!o.service_on); /* 307 */
    in.test_btn_a = 1; V(6, T0(0)); in.test_btn_a = 1; in.service_key = 1; V(50, T0(0)); OKAY(o.service_on);
    svc(400); in.test_btn_a = 1; V(499, T1(0)); in.service_key = 0; V(500, T0(0)); OKAY(!o.service_on); /* 308 */
    in.service_key = 1; V(700, T0(0));
    svc(400); in.test_btn_a = 1; V(499, T1(0)); in.stop_btn_a = 1; V(500, T0(0)); in.stop_btn_a = 0; /* 309 */
    V(999, T0(0)); in.test_btn_a = 1; V(2199, T1(0)); V(2300, T0(0));
    svc(400); in.test_btn_a = 1; V(499, T1(0)); in.leak_a = 1; V(500, T0(0)); in.leak_a = 0; /* 310 */
    V(599, T0(0)); in.test_btn_a = 1; V(1099, T0(0)); OKAY(o.fault_a == 1); V(1100, T0(0)); V(1101, T0(0)); OKAY(!o.fault_a); V(1200, T0(0));
    svc(60); in.test_btn_a = 1; V(499, T1(0)); in.home_load_da++; V(500, T0(0)); in.home_load_da--; V(700, T0(0)); /* 311 */
    svc(59); in.test_btn_a = 1; V(0, T0(0)); in.home_load_da = 0; V(100, T0(0));                 /* 312 */
    svc(400); in.meas_a_da = 400; in.test_btn_a = 1; V(1199, T1(0)); V(1300, T0(0));            /* 313 */
    svc(400); in.car_a = 2; step(); in.cable_a_da = 0; in.test_btn_a = 1; V(1199, T1(1)); V(1300, T0(1)); /* 314 */
    svc(400); while (svc_n < 3000) { in.test_btn_a = 1; if (svc_n < 1200) V(svc_n, T1(0)); else V(svc_n, T0(0)); } /* 315 */
    /* 끊지 않는 것: 차 상태, 온도 80도 초과, 태양광, 다른 쪽의 정지와 고장, 집 사용량 이상 60초까지 */
    svc(400); in.test_btn_a = 1; V(9, T1(0)); in.car_a = 2; V(19, T1(1)); in.car_a = 3; V(29, T1(3)); in.car_a = 0; V(39, T1(0));
    in.temp_a_dc = 900; in.solar_on_a = 1; in.stop_btn_b = 1; in.leak_b = 1; V(99, T1(0)); in.home_load_da = -1; V(699, T1(0)); V(710, T0(0));
    svc(400); in.test_btn_a = 1; V(9, T1(0)); in.temp_a_dc = 1501; V(10, T0(0)); OKAY(o.fault_a == 2);
    /* 정지 버튼을 누르고 있으면 시작하지 않고, 그 누름은 버린다. 끝나는 주기의 누름도 버린다 */
    svc(400); in.stop_btn_a = in.test_btn_a = 1; V(3, T0(0)); in.stop_btn_a = 0; V(9, T0(0));
    in.test_btn_a = 1; V(1209, T1(0)); in.test_btn_a = 1; V(1300, T0(0)); in.test_btn_a = 1; V(1400, T1(0));
}
static void svc_card(void)
{
    int i;
    svc(400); in.car_a = 2; in.card_id = 7; step(); in.card_id = 0; in.start_btn_a = 1; step(); in.start_btn_a = 0; /* 316 */
    OKAY(o.relay_a && o.user_a == 7);
    in.test_btn_a = 1; V(5, 1, 320, 2, 0);                                   /* 충전 중에는 시험하지 않는다 */
    in.car_a = 3; V(6, T0(3)); svc_n = 0;
    in.test_btn_a = 1; V(499, T1(3)); in.stop_btn_a = 1; V(500, T0(3)); in.stop_btn_a = 0; V(600, T0(3)); OKAY(o.lock_a && o.user_a == 7);
    in.test_btn_a = 1; V(610, T1(3)); in.card_id = 7; V(620, T1(3)); OKAY(!o.lock_a && o.user_a == 7); in.card_id = 0; V(700, T1(3));
    for (i = 0; i < 4; i++) {                                                /* 317~319 */
        svc(400); in.cable_a_da = 200; in.car_a = 2; in.sched_on_a = 1; in.sched_start_a_min = 1380; in.sched_end_a_min = 420;
        in.clock_min = i ? 1380 : 700; step(); in.card_id = 7; step(); in.card_id = 0;
        if (i == 0) {
            step(); in.start_btn_a = 1; step(); in.start_btn_a = 0;
            in.test_btn_a = 1; V(50, T0(4)); in.stop_btn_a = 1; V(51, T0(4)); in.stop_btn_a = 0; V(52, T0(4));
            in.test_btn_a = 1; V(100, T1(4)); in.stop_btn_a = 1; V(101, T0(4)); in.stop_btn_a = 0; /* 정지해 둔 예약 차는 시험한다 */
            in.clock_min = 1380; V(200, T0(1)); in.clock_min = 420; V(201, T0(4)); in.clock_min = 1380; V(205, 1, 200, 2, 0);
            continue;
        }
        OKAY(o.relay_a);
        in.card_id = 7; step(); in.card_id = 0; step(); in.card_id = 7; step(); in.card_id = 0; OKAY(!o.relay_a && !o.lock_a);
        in.clock_min = 420; step(); in.clock_min = 1379; step(); OKAY(o.lamp_a == 4 && !o.lock_a);
        in.test_btn_a = 1; V(599, T1(4)); in.clock_min = 1380;
        if (i == 1) { V(1199, T1(1)); V(1200, T0(1)); V(1300, 1, 200, 2, 0); continue; }
        V(699, T1(1)); in.stop_btn_a = 1; V(700, T0(1));
        if (i == 3) V(750, T0(1));                                           /* 누르고 있는 동안은 기다린다 */
        in.stop_btn_a = 0; V(800, 1, 200, 2, 0);
    }
    /* 시험 중의 시작 버튼은 버리고, 대기 카드는 남는다 */
    svc(400); in.car_a = 2; step(); in.card_id = 7; step(); in.card_id = 0; in.test_btn_a = in.start_btn_a = 1; V(9, T1(1)); in.start_btn_a = 0;
    V(1199, T1(1)); in.start_btn_a = 1; V(1205, T0(1)); in.start_btn_a = 0; V(1206, T0(1)); in.start_btn_a = 1; V(1210, 1, 320, 2, 0);
    /* 정비 모드에서도 보통 충전에는 카드가 있어야 한다 */
    svc(400); in.car_a = 2; step(); in.start_btn_a = 1; V(10, T0(1));
}
static void svc_beside(int room, int prio)  /* B가 전체 여유를 혼자 쓰며 충전 중 */
{
    int i;
    svc(room); in.car_b = 2; in.card_id = 8; step(); in.card_id = 0; in.start_btn_b = 1; step(); in.start_btn_b = 0;
    if (prio) { in.prio_btn_b = 1; step(); in.prio_btn_b = 0; }
    for (i = 0; i < 400; i++) step();
    OKAY(o.offer_b_da == (room < 320 ? room : 320) && o.prio_b == prio);
    in.test_btn_a = 1; svc_n = 0;
}
static void svc_climb(int from, int to) { while (from < to) { from++; V2(svc_n, T0(0), 1, from, 2); } }
static void svc_two(void)
{
    int i;
    for (i = 0; i < 2; i++) { svc_beside(300, i); V2(1199, T1(0), 1, 240, 2); svc_climb(240, 300); V2(1300, T0(0), 1, 300, 2); } /* 320, 321 */
    svc_beside(120, 0); V2(1199, T1(0), 1, 60, 2); svc_climb(60, 120); V2(1300, T0(0), 1, 120, 2);   /* 322 */
    svc_beside(100, 0);                                                                         /* 323 */
    for (i = 0; i < 4; i++) {
        svc_n = 0; in.test_btn_a = 1; V2(1199, T1(0), 0, 0, 4); OKAY(o.lock_b); V2(1298, T0(0), 0, 0, 4); V2(1400, T0(0), 1, 100, 2);
    }
    /* 시험 때문에 쉰 것은 "1시간 안에 세 번"에 들어가지 않는다: 집 때문에 쉰 두 번째까지는 10초 */
    for (i = 0; i < 3; i++) {
        in.home_load_da = 400; svc_n = 0; V2(9, T0(0), 0, 0, 4); in.home_load_da = 300;
        if (i < 2) { V2(108, T0(0), 0, 0, 4); V2(200, T0(0), 1, 100, 2); } else { V2(2999, T0(0), 0, 0, 4); V2(3100, T0(0), 1, 100, 2); }
    }
    svc_beside(100, 0); V2(299, T1(0), 0, 0, 4); in.home_load_da = 200; V2(398, T1(0), 0, 0, 4); /* 324 */
    V2(1199, T1(0), 1, 140, 2); svc_climb(140, 200); V2(1300, T0(0), 1, 200, 2);
    svc_beside(300, 0); in.meas_b_da = 300; V2(50, T1(0), 1, 240, 2); V2(1199, T1(0), 0, 0, 4); V2(1300, T0(0), 0, 0, 4); /* 325 */
    svc(400); in.car_b = 2; in.card_id = 8; step(); in.card_id = 0; in.test_btn_a = 1; V2(9, T1(0), 0, 0, 1); /* 시험 중에 옆 차가 시작 */
    in.start_btn_b = 1; V2(20, T1(0), 1, 320, 2); in.home_load_da = 200; V2(30, T1(0), 1, 140, 2);
    if (swapped) return;                                                     /* 같은 순간에는 A가 남는다 */
    svc(120); in.test_btn_a = in.test_btn_b = 1; V2(499, T1(0), 1, 60, 0); OKAY(o.test_on_b); /* 326 */
    in.home_load_da++; V2(1199, T1(0), 0, 0, 0); V2(1300, T0(0), 0, 0, 0);
    svc(119); in.test_btn_a = in.test_btn_b = 1; V2(1199, T1(0), 0, 0, 0); V2(1300, T0(0), 0, 0, 0); /* 327 */
}
static void svc_reset(void)
{
    svc(119); in.test_btn_b = 1; V2(99, T0(0), 1, 60, 0); in.test_btn_a = 1; V2(1199, T0(0), 1, 60, 0); V2(1300, T0(0), 0, 0, 0); /* 328 */
    key_raw = 1;
    stuck7(); in.reset_btn = 1; F(5, STUCK(1)); in.service_key = 1; F(5, STUCK(1)); in.reset_btn = 0; F(2, STUCK(1)); /* 329 */
    in.reset_btn = 1; F(3, IDLE7);
    back_ok = 1; back(); in.reset_btn = 1; U(3000, HOLD); U(3010, RUN);              /* 330 */
    /* 정지해 둔 복귀 차를 시험하는 중에 예약 시간이 되고 5분이 지나도, 시험이 끝날 때까지는 충전하지 않는다 */
    back(); in.saved_lamp_a = 1; in.saved_fault_a = 1; in.sched_on_a = 1; in.sched_start_a_min = 1380; in.sched_end_a_min = 420;
    in.clock_min = 700; in.service_key = 1;
    for (svc_n = 0; svc_n < 4200; svc_n++) {
        in.stop_btn_a = svc_n == 700; in.test_btn_a = svc_n == 2950;
        if (svc_n == 2960) in.clock_min = 1380;
        step();
        if (svc_n >= 2950 && svc_n < 4150 && !(o.test_on_a && o.offer_a_da == 60 && o.lamp_a != 2 && !o.lock_a)) break;
        if (svc_n == 4150 && (o.relay_a || o.test_on_a)) break;
    }
    OKAY(svc_n == 4200);
    back_ok = 0;
    key_raw = 0;
}

/* 무작위: 시험은 규칙에 적은 까닭으로만 끝나고, 옆 차를 포함해 집 한도를 지키며, 시험하는 커넥터는 충전하지 않는다. */
static void fuzz_svc(void)
{
    int round, n, c, tests = 0, beside = 0, natural = 0, bad = 0;
    srand(10);
    for (round = 0; round < 300; round++) {
        int age[2] = { 0, 0 }, was[2] = { 0, 0 }, tb[2] = { 0, 0 }, tail[2] = { 0, 0 };
        const int calm = round % 2;
        svc(100 + rand() % 300); in.home_limit_da = 400;
        for (n = 0; n < 4000; n++) {
            int allow[2], total;
#define R(m) (rand() % (m) == 0)
            in.card_id = R(40) ? 1 + rand() % 4 : 0;
            in.start_btn_a = R(60); in.start_btn_b = R(60);
            in.test_btn_a = R(80); in.test_btn_b = R(80);
            in.stop_btn_a = R(calm ? 5000 : 500); in.stop_btn_b = R(calm ? 5000 : 500);
            in.prio_btn_a = R(300); in.prio_btn_b = R(300); in.reset_btn = R(200);
            in.leak_a = R(calm ? 9000 : 900); in.leak_b = R(calm ? 9000 : 900);
            if (R(calm ? 9000 : 900)) in.service_key = 0; else if (R(50)) in.service_key = 1;
            if (R(300)) in.home_load_da = rand() % (calm ? 281 : 400);
            if (R(500)) in.car_a = rand() % 4;
            if (R(500)) in.car_b = rand() % 4;
            if (R(400)) in.cable_a_da = rand() % 330;
            if (R(700)) { in.sched_on_a = rand() % 2; in.sched_start_a_min = rand() % 1440; in.sched_end_a_min = rand() % 1440; }
            if (R(700)) in.solar_on_b = rand() % 2;
            if (R(200)) in.solar_spare_da = rand() % 400;
            if (R(50)) in.clock_min = (in.clock_min + rand() % 60) % 1440;
            if (R(700)) in.temp_a_dc = 700 + rand() % 150;
            step(); checks++;
            total = in.home_limit_da - in.home_load_da;
            for (c = 0; c < 2; c++) {
                const int t = c ? o.test_on_b : o.test_on_a, r = c ? o.relay_b : o.relay_a, f = c ? o.offer_b_da : o.offer_a_da;
                const int press = c ? in.test_btn_b : in.test_btn_a;
                allow[c] = in.service_key == 1 && !(c ? in.stop_btn_b : in.stop_btn_a) && !(c ? o.fault_b : o.fault_a) && total >= 60;
                if (t && (!r || f != 60 || !allow[c])) bad |= 1;
                if (was[c] && !t && ++age[c] < 1200 && allow[c] && !(total < 120 && (c ? o.test_on_a : o.test_on_b))) bad |= 2;
                else if (was[c] && t && ++age[c] >= 1200) bad |= 4;
                if (was[c] && !t) { if (age[c] == 1200) natural++; if (r) bad |= 8; }
                if (!was[c] && t) { age[c] = 0; tests++; if (!press || tb[c] || tail[c]) bad |= 16; }
                if (t && (c ? o.relay_a && !o.test_on_a : o.relay_b && !o.test_on_b)) beside++;
                tail[c] = r && !t;           /* 충전 중이던 커넥터에서 바로 시험이 시작될 수 없다 */
                tb[c] = press; was[c] = t;
            }
            if (o.relay_a + o.relay_b && o.offer_a_da + o.offer_b_da > total) bad |= 32;
            if (o.service_on != (in.service_key == 1)) bad |= 64;
            if (bad) { printf("fuzz_svc round %d cycle %d: %d\n", round, n, bad); fails++; return; }
        }
    }
    checks++;
    if (tests < 100 || natural < 20 || beside < 1000) { printf("fuzz_svc: tests=%d natural=%d beside=%d\n", tests, natural, beside); fails++; }
}

/* 인자 없이 모두, 또는 묶음 번호(0~8) 하나만. 묶음은 서로 독립이라 나란히 돌려도 된다. */
int main(int argc, char **argv)
{
    const int only = argc > 1 ? atoi(argv[1]) : -1;
    for (swapped = 0; swapped < 2; swapped++) {
        if (only < 0 || only == swapped) {
            examples(); extra(); home_examples(); home_extra(); bug_cancel(); bug_long_rest(); fuzz();
            sched_examples(); sched_extra(); bug4();
            people = 0; card_examples(); card_sched(); card_extra();
            fault_examples(); fault_sched(); fault_extra();
            solar_sched(); bug7_day(); people = 1; solar_examples();
        }
        if (only < 0 || only == 2) { two_examples(); two_extra(); bug3_cut_in(); sched_two(); fault_two(); solar_one(); bug7_yield(); }
        if (only < 0 || only == 6) { prio_two(); prio_rests(); prio_more(); prio_one(); prio_sweep(); }
        if (only < 0 || only == 7) {
            people = 0; back_ok = 1; back_one(); back_sched(); back_fault(); back_card();
            if (!swapped) { back_two(); fuzz_back(); }
            people = 1; back_ok = 0;
        }
        if (only < 0 || only == 8) { people = 0; svc_one(); svc_card(); svc_two(); if (!swapped) { svc_reset(); key_raw = 1; fuzz_svc(); key_raw = 0; } people = 1; }
    }
    swapped = 0;
    if (only < 0 || only == 2) { bug3_order(); sched_order(); people = 0; card_order(); bug5(); people = 1;
                                solar_both(); fuzz_solar(); }
    if (only < 0 || only == 6) { prio_order(); fuzz_prio(); }
    if (only < 0 || only == 3) { fuzz2(0); fuzz2(1); }
    if (only < 0 || only == 4) fuzz2(2);
    if (only < 0 || only == 5) fuzz2(3);
    printf("%d checks, %d failures\n", checks, fails);
    return fails != 0;
}

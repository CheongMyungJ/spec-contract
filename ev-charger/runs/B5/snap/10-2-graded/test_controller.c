/* 빌드와 실행: cc -std=c99 -Wall -Wextra controller.c test_controller.c -o /tmp/t && /tmp/t
 * 인자 0, 1, 2, 3과 4(정전), 5와 6(정비 모드)을 주면 그 부분만 돈다(서로 독립이라 동시에 돌릴 수 있다). 없으면 전부 돈다.
 * ex 번호는 requirements.md 6장의 번호이다. */
#include "controller.h"
#include <stdio.h>
#include <stdlib.h>

static ctrl_in_t in;
static int fails, checks;
static int swapped;  /* 1이면 A와 B를 맞바꿔 부른다. 규칙이 같으므로 결과도 같아야 한다 */
/* 1이면 인증이 없는 커넥터의 시작을 누를 때 A는 카드 1, B는 카드 2를 같은 주기에 댄다 (6장의 약속) */
static int autocard = 1;
/* 1이면 리셋 버튼을 누르는 동안 정비 열쇠를 돌린다 (6장 "리셋에 관한 약속") */
static int autokey = 1;
static ctrl_in_t last_in;
static ctrl_out_t last;

static void boot(void)
{
    ctrl_init();
    last = (ctrl_out_t){0};
    last_in = (ctrl_in_t){.start_btn_a = 1, .start_btn_b = 1};
}

/* 한 커넥터에서 언제나 지켜져야 하는 카드와 잠금의 규칙 */
static int port_ok(int relay, int offer, int lamp, int lock, int user, int was_lock, int was_user, int tapped,
                   int fault, int need_reset, int cause, int restarted, int car, int test, int was_test, int key)
{
    if (test)  /* 시험 중 (3장) */
        return test == 1 && key && relay == 1 && offer == 60 && lamp == (car >= 1 && car <= 3 ? 2 : 0) && lock == 1
            && user == 0 && fault == 0 && need_reset == 0 && !cause;
    if (car < 1 || car > 3) {  /* 차를 뽑은 주기에 인증과 잠금이 끝난다 (S10) */
        return relay == 0 && offer == 0 && lamp == 0 && lock == 0 && user == 0 && (fault != 0) >= (cause || need_reset);
    }
    if (fault) {  /* 끊기고 풀려 있으며 기다리는 중으로 보이지 않는다 */
        return relay == 0 && offer == 0 && lock == 0 && (lamp == 0 || lamp == 1 || lamp == 3)
            && (fault == 1 || fault == 2) && (need_reset == 0 || need_reset == 1);
    }
    if (cause || need_reset) return 0;
    return (relay == 0 || (relay == 1 && lock == 1)) && (lamp == 2) == relay && (relay || offer == 0)
        && (lock == 0 || lock == 1) && user >= 0 && user <= 50 && (!lock || ((user || key) && lamp >= 2 && lamp <= 4))
        && (!was_lock || was_test || !was_user || (tapped == was_user ? !lock || user != was_user || restarted : lock && user == was_user));
}

#define BAD(leak, temp) ((leak) != 0 || (temp) > 900 || (temp) < -400)

/* 남의 카드가 대기 중일 때 풀면서 같은 주기에 시작을 누름: 풀린 뒤 바로 다시 잠긴다 */
#define RESTARTED(was_on, on, btn, was_btn) (!(was_on) && (on) && (btn) == 1 && (was_btn) != 1)

static void step(const ctrl_in_t *i, ctrl_out_t *o)
{
    ctrl_in_t c = *i;
    if (autocard && c.card_id == 0) {
        if (c.start_btn_a == 1 && last_in.start_btn_a != 1 && last.user_a == 0) c.card_id = 1;
        else if (c.start_btn_b == 1 && last_in.start_btn_b != 1 && last.user_b == 0) c.card_id = 2;
    }
    if (autokey && c.reset_btn == 1) c.service_key = 1;
    if (!swapped) {
        ctrl_step(&c, o);
    } else {
        ctrl_in_t si = {c.car_b, c.start_btn_b, c.stop_btn_b, c.cable_b_da, c.meas_b_da,
                        c.home_limit_da, c.home_load_da,
                        c.car_a, c.start_btn_a, c.stop_btn_a, c.cable_a_da, c.meas_a_da, c.clock_min,
                        c.sched_on_b, c.sched_start_b_min, c.sched_end_b_min,
                        c.sched_on_a, c.sched_start_a_min, c.sched_end_a_min, c.card_id,
                        c.leak_b, c.temp_b_dc, c.leak_a, c.temp_a_dc, c.reset_btn,
                        c.solar_on_b, c.solar_on_a, c.solar_spare_da, c.prio_btn_b, c.prio_btn_a,
                        c.saved_ok, c.outage_min,
                        c.saved_lamp_b, c.saved_user_b, c.saved_prio_b, c.saved_fault_b, c.saved_need_reset_b,
                        c.saved_lamp_a, c.saved_user_a, c.saved_prio_a, c.saved_fault_a, c.saved_need_reset_a,
                        c.service_key, c.test_btn_b, c.test_btn_a};
        ctrl_out_t so;
        ctrl_step(&si, &so);
        *o = (ctrl_out_t){so.relay_b, so.offer_b_da, so.lamp_b, so.relay_a, so.offer_a_da, so.lamp_a,
                          so.card_msg, so.lock_b, so.user_b, so.lock_a, so.user_a,
                          so.fault_b, so.need_reset_b, so.fault_a, so.need_reset_a, so.prio_b, so.prio_a,
                          so.service_on, so.test_on_b, so.test_on_a};
    }
    const int tapped = c.card_id != last_in.card_id ? c.card_id : 0;
    const int msg = c.card_id == 0 ? 0 : c.card_id >= 1 && c.card_id <= 50 ? 1 : 2;
    if (!port_ok(o->relay_a, o->offer_a_da, o->lamp_a, o->lock_a, o->user_a, last.lock_a, last.user_a, tapped,
                 o->fault_a, o->need_reset_a, BAD(c.leak_a, c.temp_a_dc),
                 RESTARTED(last.relay_a, o->relay_a, c.start_btn_a, last_in.start_btn_a), c.car_a, o->test_on_a, last.test_on_a, c.service_key == 1)
        || !port_ok(o->relay_b, o->offer_b_da, o->lamp_b, o->lock_b, o->user_b, last.lock_b, last.user_b, tapped,
                    o->fault_b, o->need_reset_b, BAD(c.leak_b, c.temp_b_dc),
                    RESTARTED(last.relay_b, o->relay_b, c.start_btn_b, last_in.start_btn_b), c.car_b, o->test_on_b, last.test_on_b, c.service_key == 1)
        || o->card_msg != msg || o->service_on != (c.service_key == 1)
        || (o->prio_a != 0 && o->prio_a != 1) || (o->prio_b != 0 && o->prio_b != 1) || (o->prio_a && o->prio_b)
        || (o->prio_a && (o->need_reset_a || !(o->user_a || o->service_on))) || (o->prio_b && (o->need_reset_b || !(o->user_b || o->service_on)))) {
        if (fails++ < 20) printf("FAIL card/lock rule after %d checks (swap %d)\n", checks, swapped);
    }
    last = *o;
    last_in = c;
}

static void reset(void)
{
    ctrl_out_t o;
    in = (ctrl_in_t){.cable_a_da = 200, .cable_b_da = 200, .home_limit_da = 1000,
                     .temp_a_dc = 250, .temp_b_dc = 250};
    boot();
    step(&in, &o);
}

static void check(int line, int n, int relay, int offer, int lamp)
{
    for (int i = 0; i < n; i++) {
        ctrl_out_t o;
        step(&in, &o);
        checks++;
        if (o.relay_a != relay || o.offer_a_da != offer || o.lamp_a != lamp
            || o.relay_b != 0 || o.offer_b_da != 0 || o.lamp_b != 0) {
            printf("FAIL line %d cycle %d: %d/%d/%d, want %d/%d/%d\n", line, i,
                   (int)o.relay_a, (int)o.offer_a_da, (int)o.lamp_a, relay, offer, lamp);
            fails++;
            return;
        }
    }
}
#define NONE(n) check(__LINE__, n, 0, 0, 0)
#define PLUG(n) check(__LINE__, n, 0, 0, 1)
#define CHG(n, a) check(__LINE__, n, 1, a, 2)
#define DONE(n) check(__LINE__, n, 0, 0, 3)
#define WAIT(n) check(__LINE__, n, 0, 0, 4)
/* 카드 c를 대고 있는 동안 stmt를 하고 뗀다 */
#define TAP(c, stmt) do { in.card_id = (c); stmt; in.card_id = 0; } while (0)
/* 잠긴 A의 카드 해제 */
#define REL() TAP(1, PLUG(1))

/* 시작을 누른 채 충전 중(ex3) / 뗀 뒤 충전 중(ex4) */
static void charging_held(void) { reset(); in.car_a = 2; in.start_btn_a = 1; CHG(1, 200); }
static void charging(void) { charging_held(); in.start_btn_a = 0; CHG(3, 200); }
/* 누른 주기가 0초인 대기 */
static void waiting_held(void) { reset(); in.car_a = 1; in.start_btn_a = 1; WAIT(1); }
static void waiting(void) { waiting_held(); in.start_btn_a = 0; }

static void examples(void)
{
    /* 1, 2 */
    reset(); in.start_btn_a = 1; NONE(2); in.car_a = 2; PLUG(5);
    /* 5 */
    charging(); in.stop_btn_a = 1; CHG(3, 200); in.stop_btn_a = 0; CHG(3, 200); REL(); PLUG(3);
    /* 6 */
    charging_held(); in.stop_btn_a = 1; CHG(5, 200); in.stop_btn_a = 0; CHG(3, 200);
    /* 7 */
    waiting_held(); in.stop_btn_a = 1; PLUG(2); in.start_btn_a = 0; PLUG(2);
    in.stop_btn_a = 0; PLUG(3); in.car_a = 2; PLUG(3);
    /* 7 변형: 뗐다가 다시 눌러도 재시작 예약은 살아나지 않는다 */
    waiting_held(); in.stop_btn_a = 1; PLUG(2); in.start_btn_a = 0; PLUG(1);
    in.start_btn_a = 1; PLUG(2); in.stop_btn_a = 0; PLUG(3);
    /* 8 */
    reset(); in.car_a = 2; PLUG(1); in.start_btn_a = in.stop_btn_a = 1; PLUG(2);
    in.stop_btn_a = 0; PLUG(3);
    /* 8 변형: 대기 중에 동시에 누름 */
    waiting(); WAIT(1); in.start_btn_a = in.stop_btn_a = 1; PLUG(2); in.stop_btn_a = 0; PLUG(3);
    /* 9 */
    waiting(); in.stop_btn_a = 1; PLUG(2); in.start_btn_a = 1; PLUG(2);
    in.stop_btn_a = 0; PLUG(3);
    /* 10, 11 */
    charging(); in.car_a = 3; DONE(3); in.car_a = 2; WAIT(3); in.start_btn_a = 1; CHG(1, 200);
    /* 12 */
    charging(); in.car_a = 3; DONE(1); TAP(1, DONE(1)); DONE(1); in.car_a = 0; NONE(2);
    /* 13, 정지가 눌려 있어도 완료 */
    reset(); in.car_a = 3; DONE(2); in.stop_btn_a = 1; DONE(1);
    /* 14, 15 */
    waiting(); WAIT(599); in.car_a = 2; CHG(2, 200);
    /* 16 */
    waiting(); WAIT(600); in.car_a = 2; PLUG(3);
    waiting(); WAIT(600); PLUG(1); in.car_a = 2; PLUG(3);
    /* 17 */
    waiting(); WAIT(1); in.stop_btn_a = 1; PLUG(1); in.stop_btn_a = 0; PLUG(1);
    in.car_a = 2; PLUG(3);
    /* 18 */
    charging(); in.car_a = 1; WAIT(2); in.car_a = 2; WAIT(3);
    /* 19 */
    charging(); in.car_a = 0; NONE(1); in.car_a = 2; PLUG(3); in.start_btn_a = 1; CHG(3, 200);
    /* 20, 21 */
    reset(); in.car_a = 2; in.start_btn_a = 1; in.cable_a_da = 60; CHG(2, 60);
    reset(); in.car_a = 2; in.start_btn_a = 1; in.cable_a_da = 59; PLUG(2);
    in.cable_a_da = 200; PLUG(2);
    /* 상한 */
    reset(); in.car_a = 2; in.start_btn_a = 1; in.cable_a_da = 320; CHG(2, 320);
    in.cable_a_da = 321; WAIT(1);
    /* 22, 23 */
    charging(); in.cable_a_da = 130; CHG(2, 130);
    charging(); in.cable_a_da = 50; WAIT(1); in.cable_a_da = 200; WAIT(3);
    in.start_btn_a = 1; CHG(2, 200);
    /* 24 */
    reset(); in.car_a = 2; in.start_btn_a = 1; boot(); PLUG(3);
    in.start_btn_a = 0; PLUG(1); in.start_btn_a = 1; CHG(1, 200);
    /* 25 */
    charging(); in.meas_a_da = 210; CHG(200, 200);
    /* 26, 27 */
    charging(); in.meas_a_da = 211; CHG(51, 200); WAIT(2);
    in.start_btn_a = 1; CHG(1, 200); CHG(51, 200); WAIT(1);
    /* 28 */
    charging(); in.meas_a_da = 211; CHG(50, 200); in.meas_a_da = 210; CHG(1, 200);
    in.meas_a_da = 211; CHG(51, 200); WAIT(1);
    /* 29 */
    waiting(); in.start_btn_a = 1; WAIT(300); in.stop_btn_a = 1; PLUG(4);
    in.stop_btn_a = 0; WAIT(601); PLUG(1);
}

static void extras(void)
{
    /* 케이블이 내려간 주기의 측정값은 직전 출력(200)과 비교한다 */
    charging(); in.cable_a_da = 100; in.meas_a_da = 205; CHG(1, 100); CHG(51, 100); WAIT(1);
    /* 대기 중 다시 누르면 60초를 새로 잰다. 601주기째의 새 누름은 새 요청이다 */
    waiting(); WAIT(500); in.start_btn_a = 1; WAIT(1); in.start_btn_a = 0; WAIT(600); PLUG(1);
    waiting(); WAIT(600); in.start_btn_a = 1; WAIT(601); PLUG(1);
    /* 이전 충전의 초과 기록은 새 충전으로 넘어가지 않는다 */
    charging(); in.meas_a_da = 211; CHG(40, 200); in.car_a = 1; WAIT(1);
    in.car_a = 2; in.start_btn_a = 1; CHG(1, 200); CHG(51, 200); WAIT(1);
    /* 범위 밖 car는 차 없음 */
    charging(); in.car_a = 4; NONE(1); in.car_a = -1; NONE(1); in.car_a = 2; PLUG(1);
    /* 예약은 R1, R2, R4에서 사라진다 */
    for (int k = 0; k < 3; k++) {
        waiting_held(); in.stop_btn_a = 1; PLUG(1);
        if (k == 0) { in.car_a = 0; NONE(1); }
        if (k == 1) { in.car_a = 3; DONE(1); }
        if (k == 2) { in.stop_btn_a = 0; in.cable_a_da = 59; PLUG(1); }
        in.car_a = 2; in.cable_a_da = 200; PLUG(1); in.stop_btn_a = 0; PLUG(2);
    }
    /* 정지 중 케이블이 잠시 비정상이어도 R3이 먼저이므로 예약은 남는다 */
    waiting_held(); in.stop_btn_a = 1; in.cable_a_da = 0; PLUG(2);
    in.cable_a_da = 200; in.car_a = 2; PLUG(1); in.stop_btn_a = 0; CHG(1, 200);
    /* 완료 중 누른 시작은 기억하지 않는다 */
    reset(); in.car_a = 3; DONE(1); in.start_btn_a = 1; DONE(1); in.car_a = 2; PLUG(2);
}

/* 한도 lim, 사용량 load에서 시작을 누르기 직전 */
static void home(int lim, int load) { reset(); in.car_a = 2; in.home_limit_da = lim; in.home_load_da = load; }
#define PRESS() (in.start_btn_a = 1)
#define RELEASE() (in.start_btn_a = 0)
static void ramp(int line, int from, int to) { for (int a = from; a <= to; a++) check(line, 1, 1, a, 2); }
#define RAMP(from, to) ramp(__LINE__, from, to)
static void ex30(void) { home(300, 150); PRESS(); CHG(1, 150); RELEASE(); CHG(1, 150); }
static void ex35(void) { home(300, 250); PRESS(); WAIT(1); RELEASE(); WAIT(5); }

static void home_examples(void)
{
    /* 31 */
    ex30(); in.home_load_da = 50; RAMP(151, 200); CHG(50, 200);
    /* 32, 33, 34 */
    ex30(); in.home_load_da = 240; CHG(3, 60); in.home_load_da = 241; WAIT(700);
    in.home_load_da = 240; WAIT(100); CHG(5, 60);
    ex30(); in.home_load_da = 241; WAIT(700); in.home_load_da = 240; WAIT(99);
    in.home_load_da = 241; WAIT(1); in.home_load_da = 240; WAIT(100); CHG(5, 60);
    /* 35 */
    ex35(); in.home_load_da = 100; WAIT(100); CHG(3, 200);
    /* 36 */
    ex35(); in.home_load_da = 100; WAIT(30); PRESS(); WAIT(70); CHG(2, 200);
    /* 36 변형: 10초를 채운 바로 그 주기에 눌러도 무시 */
    ex35(); in.home_load_da = 100; WAIT(100); PRESS(); CHG(2, 200);
    /* 52. 충전하다가 쉬는 중이면 취소. 10초를 채운 주기에 눌러도 취소가 우선 */
    ex30(); in.home_load_da = 250; WAIT(5); PRESS(); WAIT(1); RELEASE(); in.home_load_da = 100; WAIT(200); PRESS(); CHG(2, 200);
    ex30(); in.home_load_da = 250; WAIT(5); in.home_load_da = 100; WAIT(100); PRESS(); WAIT(200);
    /* 37 */
    home(300, 250); in.car_a = 1; PRESS(); WAIT(1); RELEASE(); WAIT(599); in.car_a = 2; WAIT(300);
    in.home_load_da = 100; WAIT(100); CHG(2, 200);
    /* 38, 39, 40 */
    ex35(); in.stop_btn_a = 1; PLUG(2); in.stop_btn_a = 0; PLUG(1); in.home_load_da = 100; PLUG(200);
    ex35(); in.car_a = 0; NONE(1); in.car_a = 2; PLUG(1); in.home_load_da = 100; PLUG(200);
    ex35(); in.car_a = 3; DONE(2);
    /* 41, 42 */
    ex35(); in.car_a = 1; WAIT(700); in.home_load_da = 100; WAIT(150); in.car_a = 2; CHG(2, 200);
    ex35(); in.car_a = 1; WAIT(700); in.home_load_da = 100; WAIT(30); in.car_a = 2; WAIT(70); CHG(2, 200);
    /* 43, 44 */
    for (int k = 0; k < 2; k++) {
        ex30(); in.home_load_da = k ? 1001 : -1; CHG(601, 150); WAIT(700);
        in.home_load_da = 150; WAIT(100); CHG(2, 150);
    }
    /* 43 변형: 한 주기라도 정상이면 다시 잰다 */
    ex30(); in.home_load_da = -1; CHG(601, 150); in.home_load_da = 150; CHG(1, 150);
    in.home_load_da = -1; CHG(601, 150); WAIT(1);
    /* 45, 46 */
    ex30(); in.home_load_da = -1; CHG(300, 150); in.home_load_da = 200; CHG(2, 100);
    ex30(); in.home_load_da = -1; CHG(5, 150); in.home_limit_da = 250; CHG(2, 100);
    /* 47 */
    home(300, -1); PRESS(); WAIT(1); RELEASE(); WAIT(20); in.home_load_da = 100; WAIT(100); CHG(2, 200);
    /* 47 변형: 직전에 정상값이 있었어도 시작하지 않는다 */
    home(300, 100); PLUG(3); in.home_load_da = -1; PRESS(); WAIT(5);
    /* 48, 49 */
    home(300, 100); PRESS(); in.meas_a_da = 200; CHG(5, 200); in.home_load_da = 150; CHG(52, 150); WAIT(2);
    home(300, 100); PRESS(); in.meas_a_da = 200; CHG(5, 200); in.home_load_da = 150; CHG(20, 150);
    in.meas_a_da = 160; CHG(200, 150);
    /* 50 */
    home(300, 100); PRESS(); in.meas_a_da = 210; CHG(200, 200);
    /* 51 */
    home(300, 100); PRESS(); CHG(3, 200); in.home_load_da = 200; CHG(1, 100); in.home_load_da = 100;
    RAMP(101, 200); CHG(5, 200);
    /* 53, 54, 55 */
    ex35(); PRESS(); WAIT(1); RELEASE(); in.home_load_da = 100; WAIT(100); CHG(2, 200);
    ex35(); in.car_a = 1; WAIT(2); PRESS(); WAIT(2); in.home_load_da = 100; WAIT(200); in.car_a = 2; CHG(2, 200);
    home(300, 250); PRESS(); WAIT(300); in.home_load_da = 100; WAIT(100); CHG(2, 200);
    /* 56, 60 */
    home(100, 0); in.cable_a_da = 320; PRESS(); CHG(3, 100); in.home_limit_da = 99; RAMP(101, 200); CHG(3, 200);
    /* 57 */
    static const int bad[] = {99, 0, -1, 1001, INT32_MIN, INT32_MAX};
    for (int k = 0; k < 6; k++) { home(bad[k], 0); in.cable_a_da = 320; PRESS(); CHG(2, 200); }
    /* 58, 59 */
    home(0, 141); in.cable_a_da = 320; PRESS(); WAIT(2);
    home(300, 50); in.cable_a_da = 320; PRESS(); CHG(2, 250); in.home_limit_da = 0; CHG(700, 150);

    /* 케이블 값이 커져도 0.1A씩 */
    charging(); in.cable_a_da = 130; CHG(1, 130); in.cable_a_da = 200; RAMP(131, 200);
    /* 쉼에서 시작을 누른 채 정지: 떼는 주기에 새 요청이며 10초를 기다리지 않는다 */
    home(300, 250); PRESS(); WAIT(3); in.stop_btn_a = 1; PLUG(2); in.home_load_da = 100; PLUG(1);
    in.stop_btn_a = 0; CHG(1, 200);
    /* 쉼에서 케이블 비정상이면 끝 */
    ex35(); in.cable_a_da = 59; PLUG(1); in.cable_a_da = 200; in.home_load_da = 0; PLUG(200);
    /* 초과로 끊는 주기에 여유도 모자라면 종료가 우선 */
    charging(); in.meas_a_da = 211; CHG(51, 200); in.home_load_da = 1000; WAIT(2); in.home_load_da = 0; WAIT(200);
    /* 쉼에서 이어 하면 이전 초과 기록은 버린다 */
    home(300, 100); PRESS(); CHG(1, 200); in.meas_a_da = 211; CHG(40, 200); in.home_load_da = 300; WAIT(1);
    in.home_load_da = 100; WAIT(100); CHG(52, 200); WAIT(1);
}

/* 충전 중 여유가 low주기 동안 모자랐다가 돌아옴. 쉬기 시작한 주기에서 off주기 뒤 충전 */
static void dip(int line, int low, int off)
{
    in.home_load_da = 250; check(line, low, 0, 0, 4);
    in.home_load_da = 100; check(line, off - low, 0, 0, 4); check(line, 1, 1, 200, 2);
}
#define DIP(low, off) dip(__LINE__, low, off)
static void start100(void) { home(300, 100); PRESS(); CHG(1, 200); RELEASE(); }

static void long_rest(void)
{
    /* 세 번째는 쉬기 시작한 때부터 정확히 5분. 네 번째도 1시간 안에 세 번째이면 같다 */
    start100(); DIP(20, 120); DIP(20, 120); DIP(20, 3000); DIP(20, 3000);
    /* 5분이 지났어도 여유는 10초 이어져야 한다 */
    start100(); DIP(20, 120); DIP(20, 120); DIP(2950, 3050); DIP(4000, 4100);
    /* 1시간 경계: 첫 쉼에서 정확히 36000주기 뒤는 1시간 안, 36001주기 뒤는 밖 */
    start100(); DIP(20, 120); DIP(20, 120); CHG(36000 - 242, 200); DIP(20, 3000);
    start100(); DIP(20, 120); DIP(20, 120); CHG(36001 - 242, 200); DIP(20, 120); DIP(20, 120); DIP(20, 3000);
    /* 처음부터 여유가 없던 쉼과 센서 이상으로 쉰 것은 세지 않고, 10초면 이어 간다 */
    ex35(); in.home_load_da = 100; WAIT(100); CHG(1, 200);
    DIP(20, 120); DIP(20, 120);
    in.home_load_da = -1; CHG(601, 200); WAIT(5); in.home_load_da = 100; WAIT(100); CHG(1, 200);
    DIP(20, 3000);
    /* 63. 5분 쉬는 중에도 취소하고 새로 요청할 수 있다. 정지는 듣지 않는다 */
    start100(); DIP(20, 120); DIP(20, 120); in.home_load_da = 250; WAIT(5);
    in.home_load_da = 100; WAIT(200); PRESS(); WAIT(1); RELEASE(); WAIT(3500); PRESS(); CHG(1, 200);
    start100(); DIP(20, 120); DIP(20, 120); in.home_load_da = 250; WAIT(5);
    in.stop_btn_a = 1; WAIT(1); in.stop_btn_a = 0; in.home_load_da = 100; WAIT(2994); CHG(1, 200);
    /* 카드 해제로는 기록을 지우지 않는다 */
    start100(); DIP(20, 120); DIP(20, 120); REL(); PLUG(1); PRESS(); CHG(1, 200); RELEASE(); DIP(20, 3000);
    /* 잠긴 채 차를 뽑으면 지운다 (86) */
    start100(); DIP(20, 120); DIP(20, 120); in.car_a = 0; NONE(1); in.car_a = 2; PLUG(2);
    PRESS(); CHG(1, 200); RELEASE(); DIP(20, 120);
    /* 5분 쉬는 중 car 1이 되어도 시간은 계속 잰다 */
    start100(); DIP(20, 120); DIP(20, 120); in.home_load_da = 250; WAIT(5);
    in.home_load_da = 100; in.car_a = 1; WAIT(3100); in.car_a = 2; CHG(1, 200);
    /* 전원을 다시 넣으면 기록이 없다 */
    start100(); DIP(20, 120); DIP(20, 120); start100(); DIP(20, 120);
}

/* 무작위 입력에서 안전 조건이 항상 지켜지는지 */
static void invariants(void)
{
    static const int cables[] = {0, 59, 60, 130, 200, 320, 321};
    static const int limits[] = {0, 99, 100, 250, 300, 400, 1001};
    ctrl_out_t o;
    long charged = 0;
    int good = 0, prev = 0, user = 0;
    srand(1); reset();
    for (long i = 0; i < 2000000; i++) {
        if (rand() % 8 == 0) in.car_a = rand() % 10 < 7 ? 2 : rand() % 6 - 1;
        if (rand() % 4 == 0) in.start_btn_a = rand() % 2;
        if (rand() % 6 == 0) in.stop_btn_a = rand() % 5 == 0;
        if (rand() % 12 == 0) in.cable_a_da = cables[rand() % 7];
        if (rand() % 40 == 0) in.home_limit_da = limits[rand() % 7];
        if (rand() % 40 == 0) in.home_load_da = rand() % 12 ? rand() % 300 : -1;
        if (in.home_load_da >= 0) good = in.home_load_da;
        int lim = in.home_limit_da < 100 || in.home_limit_da > 1000 ? 200 : in.home_limit_da;
        in.meas_a_da = rand() % 401;
        in.card_id = rand() % 30 ? 0 : rand() % 3;
        step(&in, &o);
        int ok = o.relay_a
            ? o.relay_a == 1 && o.lamp_a == 2 && in.car_a == 2
              && o.offer_a_da >= 60 && o.offer_a_da <= in.cable_a_da && o.offer_a_da <= 320
              && good + o.offer_a_da <= lim && (prev == 0 || o.user_a != user || o.offer_a_da <= prev + 1)
            : o.offer_a_da == 0 && o.lamp_a != 2;
        prev = o.offer_a_da;
        user = o.user_a;  /* 해제한 주기에 대기 카드로 바로 시작하면 새 충전이다 */
        charged += o.relay_a;
        checks++;
        if (!ok) { printf("FAIL invariant at %ld\n", i); fails++; return; }
    }
    if (charged < 1000) { printf("FAIL: random run rarely charged\n"); fails++; }
}

/* ---- 두 대 (ex 64~103) ---- */

/* n주기 동안 두 커넥터의 전류와 표시등. relay는 표시등 2와 같아야 한다 */
static void check2(int line, int n, int oa, int la, int ob, int lb)
{
    for (int i = 0; i < n; i++) {
        ctrl_out_t o;
        step(&in, &o);
        checks++;
        if (o.offer_a_da != oa || o.lamp_a != la || o.relay_a != (la == 2)
            || o.offer_b_da != ob || o.lamp_b != lb || o.relay_b != (lb == 2)) {
            printf("FAIL line %d cycle %d (swap %d): A %d/%d/%d B %d/%d/%d, want A %d/%d B %d/%d\n",
                   line, i, swapped, (int)o.relay_a, (int)o.offer_a_da, (int)o.lamp_a,
                   (int)o.relay_b, (int)o.offer_b_da, (int)o.lamp_b, oa, la, ob, lb);
            fails++;
            return;
        }
    }
}
#define T(n, oa, la, ob, lb) check2(__LINE__, n, oa, la, ob, lb)
/* 한 주기에 0.1A씩 오름. 충전 중이 아닌 쪽의 표시등은 la, lb로 준다 */
static void ramp2(int line, int from, int to, int la, int lb)
{
    for (int a = from; a <= to; a++) check2(line, 1, la == 2 ? a : 0, la, lb == 2 ? a : 0, lb);
}
#define R2(from, to, la, lb) ramp2(__LINE__, from, to, la, lb)

static void two(int load) { reset(); in.car_a = in.car_b = 2; in.home_limit_da = 300; in.home_load_da = load; }
/* A 혼자 충전 중 */
static void a_only(int load, int amps) { two(load); in.start_btn_a = 1; T(1, amps, 2, 0, 1); in.start_btn_a = 0; T(3, amps, 2, 0, 1); }
static void both150(void) { a_only(0, 200); in.start_btn_b = 1; T(10, 150, 2, 0, 4); in.start_btn_b = 0; T(70, 150, 2, 150, 2); }
static void meas(int a, int b) { in.meas_a_da = a; in.meas_b_da = b; }

static void two_examples(void)
{
    /* 64, 65 */
    both150();
    a_only(0, 200); in.cable_b_da = 100; in.start_btn_b = 1; T(10, 100, 2, 0, 4); T(5, 100, 2, 100, 2);
    /* 66, 77, 80 */
    both150(); TAP(1, R2(151, 200, 1, 2)); T(5, 0, 1, 200, 2);
    both150(); in.car_b = 3; R2(151, 200, 2, 3); T(5, 200, 2, 0, 3);
    both150(); in.cable_b_da = 50; R2(151, 200, 2, 4); in.cable_b_da = 200; T(5, 200, 2, 0, 4);
    /* 67, 68, 69 */
    both150(); in.home_load_da = 1; T(3, 149, 2, 149, 2);
    both150(); in.home_load_da = 180; T(3, 60, 2, 60, 2); in.home_load_da = 181; T(3, 59, 2, 59, 2);
    in.home_load_da = 240; T(3, 30, 2, 30, 2); in.home_load_da = 241; T(700, 0, 4, 0, 4);
    in.home_load_da = 240; T(100, 0, 4, 0, 4); T(3, 30, 2, 30, 2);
    /* 84. 도중에 혼자 남아도 6A 아래에서 천천히 올린다 */
    in.home_load_da = 0; R2(31, 150, 2, 2); T(3, 150, 2, 150, 2);
    in.home_load_da = 240; T(1, 30, 2, 30, 2); in.home_load_da = 0; TAP(2, R2(31, 200, 2, 1));
    /* 70 */
    a_only(200, 100); in.start_btn_b = 1; T(10, 50, 2, 0, 4); T(190, 50, 2, 50, 2);
    TAP(2, R2(51, 100, 2, 1)); T(3, 100, 2, 0, 1);
    /* 71 */
    two(0); in.cable_a_da = 100; in.start_btn_a = 1; T(3, 100, 2, 0, 1); in.start_btn_b = 1; T(3, 100, 2, 100, 2);
    /* 72 */
    a_only(0, 200); meas(200, 0); in.start_btn_b = 1; T(10, 150, 2, 0, 4); T(42, 150, 2, 150, 2);
    R2(151, 200, 4, 2);
    /* 73 */
    two(200); in.start_btn_a = 1; T(2, 100, 2, 0, 1); in.home_load_da = 0; T(1, 101, 2, 0, 1);
    in.start_btn_b = 1; R2(102, 150, 2, 2); T(3, 150, 2, 150, 2);
    /* 75 */
    a_only(0, 200); in.home_load_da = -1; in.start_btn_b = 1; T(50, 200, 2, 0, 4);
    in.home_load_da = 0; T(100, 200, 2, 0, 4); T(10, 150, 2, 0, 4); T(3, 150, 2, 150, 2);
    /* 79 */
    two(250); in.start_btn_a = 1; T(3, 0, 4, 0, 1); in.car_a = 1; in.home_load_da = 0; T(200, 0, 4, 0, 1);
    in.start_btn_b = 1; T(3, 0, 4, 200, 2);
    /* 81 */
    both150(); meas(160, 160); T(300, 150, 2, 150, 2);
    /* 82, 83, 87 */
    a_only(0, 200); in.start_btn_b = 1; T(3, 150, 2, 0, 4); in.start_btn_b = 0; T(2, 150, 2, 0, 4);
    in.start_btn_b = 1; T(5, 150, 2, 0, 4); T(3, 150, 2, 150, 2);
    a_only(0, 200); in.start_btn_b = 1; T(3, 150, 2, 0, 4); TAP(1, T(3, 0, 1, 200, 2));
    a_only(0, 200); in.start_btn_b = 1; T(5, 150, 2, 0, 4); in.home_load_da = 100;
    T(5, 100, 2, 0, 4); T(3, 100, 2, 100, 2);
    /* 85 */
    both150(); in.home_load_da = 200; T(1, 50, 2, 50, 2); meas(0, 61); T(51, 50, 2, 50, 2);
    R2(51, 100, 2, 4); T(3, 100, 2, 0, 4);
    /* 88, 100, 89, 93 */
    both150(); meas(150, 150); T(5, 150, 2, 150, 2); meas(150, 161); R2(151, 200, 2, 4);
    both150(); meas(150, 150); in.home_load_da = -1; T(5, 150, 2, 150, 2); meas(150, 161); R2(151, 200, 2, 4);
    both150(); meas(139, 161); T(51, 150, 2, 150, 2); R2(151, 200, 2, 4);
    both150(); meas(161, 161); T(2, 0, 4, 0, 4);
    /* 90, 91, 92 */
    both150(); meas(150, 150); T(5, 150, 2, 150, 2); in.home_load_da = 100; T(1, 100, 2, 100, 2);
    meas(100, 150); T(51, 100, 2, 100, 2); T(1, 101, 2, 0, 4);
    both150(); meas(150, 150); in.home_load_da = 100; T(1, 100, 2, 100, 2);
    meas(100, 100); T(51, 100, 2, 100, 2); meas(100, 111); T(1, 101, 2, 0, 4);
    both150(); meas(150, 150); in.home_load_da = 100; T(1, 100, 2, 100, 2);
    meas(100, 100); T(19, 100, 2, 100, 2); meas(100, 111); T(32, 100, 2, 100, 2); T(1, 101, 2, 0, 4);
    /* 즉시 차단되는 주기에 전류도 낮아진다면: 낮추는 것은 다음 주기부터의 이야기이므로 끊는다 */
    both150(); meas(150, 161); in.home_load_da = 20; T(1, 151, 2, 0, 4);
    both150(); in.start_btn_b = 1; T(1, 150, 2, 150, 2);
    /* 홀수로 남는 0.1A는 쓰지 않는다 */
    in.home_load_da = 101; T(3, 99, 2, 99, 2);
    /* 버튼은 자기 커넥터에만. 정지는 어느 쪽에도 듣지 않고, 해제한 뒤에는 다시 합류한다 */
    in.start_btn_a = 1; in.home_load_da = 100; T(1, 100, 2, 100, 2); in.stop_btn_a = in.stop_btn_b = 1; T(3, 100, 2, 100, 2);
    in.stop_btn_a = in.stop_btn_b = in.start_btn_b = 0; TAP(2, T(1, 101, 2, 0, 1)); T(1, 102, 2, 0, 1);
    in.start_btn_b = 1; T(10, 100, 2, 0, 4); T(2, 100, 2, 100, 2);
}

/* 합류 대기 중 정지, 완료, 뽑힘, 케이블 비정상, 요구를 거둠 */
static void joining_ends(void)
{
    a_only(0, 200); in.start_btn_b = 1; T(3, 150, 2, 0, 4); in.stop_btn_b = 1; R2(151, 155, 2, 1);
    in.stop_btn_b = 0; T(10, 150, 2, 0, 4); T(2, 150, 2, 150, 2);
    a_only(0, 200); in.start_btn_b = 1; T(3, 150, 2, 0, 4); in.car_b = 3; R2(151, 155, 2, 3);
    a_only(0, 200); in.start_btn_b = 1; T(3, 150, 2, 0, 4); in.car_b = 0; R2(151, 155, 2, 0);
    a_only(0, 200); in.start_btn_b = 1; T(3, 150, 2, 0, 4); in.cable_b_da = 59; R2(151, 155, 2, 1);
    /* car 1이 되면 보통 쉼. 여유는 이미 10초 이상 확인됐으므로 car 2가 되면 새로 합류 */
    a_only(0, 200); T(100, 200, 2, 0, 1); in.start_btn_b = 1; T(3, 150, 2, 0, 4);
    in.car_b = 1; R2(151, 155, 2, 4); in.car_b = 2; T(10, 150, 2, 0, 4); T(2, 150, 2, 150, 2);
    /* 합류 대기에서 쉰 것은 몇 번이어도 세지 않으므로 5분을 기다리지 않는다 */
    a_only(0, 200); T(100, 200, 2, 0, 1); in.start_btn_b = 1; T(3, 150, 2, 0, 4);
    for (int k = 0; k < 4; k++) { in.car_b = 1; T(1, 151, 2, 0, 4); in.car_b = 2; T(3, 150, 2, 0, 4); }
    T(7, 150, 2, 0, 4); T(2, 150, 2, 150, 2);
}

/* 사용량 250이 20주기, 이후 back. 쉬기 시작한 주기에서 off주기 뒤가 다음 주기이다 */
static void both_dip(int line, int back, int off)
{
    in.home_load_da = 250; check2(line, 20, 0, 4, 0, 4);
    in.home_load_da = back; check2(line, off - 20, 0, 4, 0, 4);
}

static void two_rests(void)
{
    /* 74, 78, 86: 세 번째 쉼은 커넥터마다 따로 */
    for (int k = 0; k < 3; k++) {
        a_only(100, 200);
        for (int d = 0; d < 2; d++) {
            in.home_load_da = 250; T(20, 0, 4, 0, 1); in.home_load_da = 100; T(100, 0, 4, 0, 1); T(1, 200, 2, 0, 1);
        }
        if (k == 0) {
            in.home_load_da = 250; T(20, 0, 4, 0, 1); in.home_load_da = 100; T(600, 0, 4, 0, 1);
            in.start_btn_b = 1; T(2380, 0, 4, 200, 2); T(10, 0, 4, 100, 2); T(3, 100, 2, 100, 2);
        } else if (k == 1) {
            in.start_btn_b = 1; T(10, 100, 2, 0, 4); in.start_btn_b = 0; T(5, 100, 2, 100, 2);
            in.home_load_da = 250; T(20, 0, 4, 0, 4); in.home_load_da = 100; T(100, 0, 4, 0, 4);
            T(2880, 0, 4, 200, 2); T(10, 0, 4, 100, 2); T(3, 100, 2, 100, 2);
        } else {
            in.car_a = 0; T(1, 0, 0, 0, 1); in.car_a = 2; T(2, 0, 1, 0, 1);
            in.start_btn_a = 1; T(2, 200, 2, 0, 1);
            in.home_load_da = 250; T(20, 0, 4, 0, 1); in.home_load_da = 100; T(100, 0, 4, 0, 1); T(1, 200, 2, 0, 1);
        }
    }
}

/* 함께 재개하는 첫 주기 직전 (76). 늘 A가 먼저이므로 맞바꾸지 않는다 */
static void resume(int load)
{
    two(241); in.start_btn_a = 1; T(1, 0, 4, 0, 1); in.start_btn_b = 1; T(1, 0, 4, 0, 4); in.start_btn_a = in.start_btn_b = 0; T(5, 0, 4, 0, 4);
    in.home_load_da = load; T(100, 0, 4, 0, 4);
}

static void turns(void)
{
    /* 76, 94, 95 */
    resume(0); T(100, 200, 2, 0, 4); T(10, 150, 2, 0, 4); T(3, 150, 2, 150, 2);
    resume(180); T(100, 120, 2, 0, 4); T(10, 60, 2, 0, 4); T(3, 60, 2, 60, 2);
    resume(181); T(3, 59, 2, 59, 2);
    /* 96, 97, 98 */
    resume(0); T(30, 200, 2, 0, 4); TAP(1, T(3, 0, 1, 200, 2));
    resume(0); T(30, 200, 2, 0, 4); in.home_load_da = 200; T(70, 100, 2, 0, 4); T(10, 50, 2, 0, 4); T(3, 50, 2, 50, 2);
    resume(0); T(30, 200, 2, 0, 4); in.home_load_da = 241; T(5, 0, 4, 0, 4); in.home_load_da = 0;
    T(100, 0, 4, 0, 4); T(100, 200, 2, 0, 4); T(10, 150, 2, 0, 4); T(3, 150, 2, 150, 2);
    /* 99 */
    both150();
    for (int k = 0; k < 3; k++) {
        both_dip(__LINE__, 0, k < 2 ? 120 : 3000);
        T(100, 200, 2, 0, 4); T(10, 150, 2, 0, 4); T(3, 150, 2, 150, 2);
    }
    /* 101, 102, 103 */
    two(241); in.cable_a_da = 100; in.start_btn_a = 1; T(1, 0, 4, 0, 1); in.start_btn_b = 1; T(5, 0, 4, 0, 4);
    in.home_load_da = 0; T(100, 0, 4, 0, 4); T(100, 100, 2, 0, 4); T(3, 100, 2, 100, 2);
    resume(0); T(100, 200, 2, 0, 4); T(3, 150, 2, 0, 4); TAP(1, T(3, 0, 1, 200, 2));
    resume(0); T(20, 200, 2, 0, 4); in.start_btn_b = 1; T(80, 200, 2, 0, 4); T(10, 150, 2, 0, 4); T(3, 150, 2, 150, 2);
    /* 순서 대기에서 다시 쉰 것은 세지 않는다: A는 세 번째라 5분, B는 두 번째라 10초 */
    both150();
    both_dip(__LINE__, 0, 120); T(30, 200, 2, 0, 4);
    both_dip(__LINE__, 0, 120); T(100, 200, 2, 0, 4); T(10, 150, 2, 0, 4); T(3, 150, 2, 150, 2);
    in.home_load_da = 250; T(20, 0, 4, 0, 4); in.home_load_da = 0; T(100, 0, 4, 0, 4);
    T(2880, 0, 4, 200, 2); T(10, 0, 4, 150, 2); T(3, 150, 2, 150, 2);
    /* 재개되는 바로 그 주기에 눌러도 충전한 적이 없으므로 무시한다 (R5a) */
    resume(0); in.start_btn_b = 1; T(100, 200, 2, 0, 4); T(10, 150, 2, 0, 4); T(3, 150, 2, 150, 2);
    /* 순서 대기 중 정지(시작을 누른 채)했다 떼면 새 요청이므로 순서를 기다리지 않고 합류 */
    resume(0); T(1, 200, 2, 0, 4); in.start_btn_b = 1; T(20, 200, 2, 0, 4); in.stop_btn_b = 1; T(2, 200, 2, 0, 1);
    in.stop_btn_b = 0; T(10, 150, 2, 0, 4); T(3, 150, 2, 150, 2);
}

/* 두 대 무작위: C1~C8이 항상 지켜지는지 */
static void invariants2(void)
{
    static const int cables[] = {59, 60, 130, 200, 320, 321};
    ctrl_out_t o, p = {0};
    long both = 0, joined = 0;
    int good = 0;
    srand(2); reset();
    for (long i = 0; i < 3000000; i++) {
        if (rand() % 100 == 0) in.car_a = rand() % 10 < 9 ? 2 : rand() % 6 - 1;
        if (rand() % 100 == 0) in.car_b = rand() % 10 < 9 ? 2 : rand() % 6 - 1;
        if (rand() % 20 == 0) in.start_btn_a = rand() % 2;
        if (rand() % 20 == 0) in.start_btn_b = rand() % 2;
        in.stop_btn_a = rand() % 200 == 0;
        in.stop_btn_b = rand() % 200 == 0;
        if (rand() % 200 == 0) in.cable_a_da = cables[rand() % 6];
        if (rand() % 200 == 0) in.cable_b_da = cables[rand() % 6];
        if (rand() % 500 == 0) in.home_limit_da = 90 + rand() % 500;
        if (rand() % 150 == 0) in.home_load_da = rand() % 12 ? rand() % 300 : -1;
        if (in.home_load_da >= 0) good = in.home_load_da;
        int room = (in.home_limit_da < 100 ? 200 : in.home_limit_da) - good;
        in.meas_a_da = p.offer_a_da + rand() % 12; in.meas_b_da = p.offer_b_da + rand() % 12;
        in.card_id = rand() % 100 ? 0 : rand() % 4 ? 1 + rand() % 3 : 99;
        step(&in, &o);
        int a = o.relay_a, b = o.relay_b, oa = o.offer_a_da, ob = o.offer_b_da;
        int ok = (a || oa == 0) && (b || ob == 0) && (o.lamp_a == 2) == a && (o.lamp_b == 2) == b
            && (!a || (in.car_a == 2 && oa >= 30 && oa <= in.cable_a_da))
            && (!b || (in.car_b == 2 && ob >= 30 && ob <= in.cable_b_da))
            && (!(a || b) || (room >= 60 && oa + ob <= room))
            && (!(a && b) || oa == ob)
            && (!(a && p.relay_a && o.user_a == p.user_a) || oa <= p.offer_a_da + 1)
            && (!(b && p.relay_b && o.user_b == p.user_b) || ob <= p.offer_b_da + 1);
        joined += a && b && p.relay_a != p.relay_b;
        both += a && b;
        p = o; checks++;
        if (!ok) { printf("FAIL invariant2 at %ld (swap %d)\n", i, swapped); fails++; return; }
    }
    if (both < 1000 || joined < 100) { printf("FAIL: random run rarely shared\n"); fails++; }
}

/* 신고 D1: 두 시작을 같은 주기에 누르면 A는 바로, B는 30초 뒤(A를 낮추고 1초 뒤에 켜짐) */
static void press_together(int load)
{
    /* 104: 둘 다 충전하다 요구를 거둬 끊김. 인증이 남아 있으므로 함께 누를 수 있다 */
    ctrl_out_t o;
    two(load); in.start_btn_a = 1; step(&in, &o); in.start_btn_b = 1;
    for (int i = 0; i < 20; i++) step(&in, &o);
    in.start_btn_a = in.start_btn_b = 0; in.car_a = in.car_b = 1; T(2, 0, 4, 0, 4);
    in.car_a = in.car_b = 2; T(2, 0, 4, 0, 4); in.start_btn_a = in.start_btn_b = 1;
}
static void bug_together(void)
{
    press_together(0); T(5, 200, 2, 0, 4); in.start_btn_a = in.start_btn_b = 0;
    T(295, 200, 2, 0, 4); T(10, 150, 2, 0, 4); T(5, 150, 2, 150, 2);
    /* 여유가 12A 미만이어도 같다. 낮출 것이 없으면 정확히 30초 뒤 */
    press_together(200); in.home_load_da = 220; T(300, 80, 2, 0, 4); T(10, 40, 2, 0, 4); T(3, 40, 2, 40, 2);
    press_together(0); in.cable_a_da = 100; T(300, 100, 2, 0, 4); T(3, 100, 2, 100, 2);
    /* 한 주기라도 다르게 누르면 기존대로 1초 */
    two(0); in.start_btn_a = 1; T(1, 200, 2, 0, 1); in.start_btn_b = 1; T(10, 150, 2, 0, 4); T(3, 150, 2, 150, 2);
    two(0); in.start_btn_b = 1; T(1, 0, 1, 200, 2); in.start_btn_a = 1; T(10, 0, 4, 150, 2); T(3, 150, 2, 150, 2);
    /* 기다리는 동안 A가 끝나면 바로, B를 다시 누르는 것은 무시, B의 정지는 무시, B 카드 해제는 취소 */
    press_together(0); T(50, 200, 2, 0, 4); in.car_a = 3; T(3, 0, 3, 200, 2);
    press_together(0); T(50, 200, 2, 0, 4); TAP(1, T(3, 0, 1, 200, 2));
    press_together(0); T(50, 200, 2, 0, 4); in.start_btn_b = 0; T(1, 200, 2, 0, 4); in.start_btn_b = 1;
    T(249, 200, 2, 0, 4); T(10, 150, 2, 0, 4); T(3, 150, 2, 150, 2);
    press_together(0); T(50, 200, 2, 0, 4); in.start_btn_b = 0; in.stop_btn_b = 1; T(1, 200, 2, 0, 4);
    in.stop_btn_b = 0; TAP(2, T(1, 200, 2, 0, 1)); T(400, 200, 2, 0, 1); in.start_btn_b = 1; T(10, 150, 2, 0, 4); T(3, 150, 2, 150, 2);
    /* 센서가 잠깐 이상해도 30초보다 먼저 켜지 않는다 */
    press_together(0); T(20, 200, 2, 0, 4); in.home_load_da = -1; T(1, 200, 2, 0, 4); in.home_load_da = 0;
    T(279, 200, 2, 0, 4); T(10, 150, 2, 0, 4); T(3, 150, 2, 150, 2);
    /* 한쪽만 준비된 경우는 준비된 쪽이 바로 시작하고, 나중 쪽은 기존대로 합류 */
    press_together(0); in.car_a = 1; T(5, 0, 4, 200, 2); in.car_a = 2; T(10, 0, 4, 150, 2); T(3, 150, 2, 150, 2);
}

/* A는 다 찼고 B만 충전 중. A가 다시 요구한 상태 */
static void refill(void)
{
    both150(); in.car_a = 3; R2(151, 200, 3, 2); T(20, 0, 3, 200, 2); in.car_a = 2; T(5, 0, 4, 200, 2);
}
/* 신고 D2: 10분 기다린 뒤 B를 낮추고 1초 뒤에 켜짐. A와 B를 맞바꿔도 같다 */
static void bug_refill(void)
{
    refill(); in.start_btn_a = 1; T(5, 0, 4, 200, 2); in.start_btn_a = 0; T(5995, 0, 4, 200, 2);
    T(10, 0, 4, 150, 2); T(5, 150, 2, 150, 2);
    /* 다시 충전한 뒤의 해제와 시작은 다 찬 뒤가 아니다 */
    TAP(1, T(1, 0, 1, 151, 2)); T(1, 0, 1, 152, 2); in.start_btn_a = 1; T(10, 0, 4, 150, 2); T(3, 150, 2, 150, 2);
    /* 낮출 것이 없으면 정확히 10분 */
    refill(); in.cable_b_da = 100; in.start_btn_a = 1; T(6000, 0, 4, 100, 2); T(3, 100, 2, 100, 2);
    /* 끝나기 직전에 잠깐 쉬었다 돌아와도 더 늦어지지 않는다 */
    refill(); in.start_btn_a = 1; T(5950, 0, 4, 200, 2); in.car_a = 1; T(30, 0, 4, 200, 2); in.car_a = 2;
    T(20, 0, 4, 200, 2); T(10, 0, 4, 150, 2); T(3, 150, 2, 150, 2);
    /* B가 끝나면 바로 */
    refill(); in.start_btn_a = 1; T(100, 0, 4, 200, 2); in.car_b = 3; T(3, 200, 2, 0, 3);
    /* B가 충전 중이 아니면 바로 */
    refill(); TAP(2, T(1, 0, 4, 0, 1)); in.start_btn_a = 1; T(3, 200, 2, 0, 1);
    /* 차를 뽑았다 꽂으면 새 차이므로 기존대로 1초 */
    refill(); in.car_a = 0; T(1, 0, 0, 200, 2); in.car_a = 2; T(2, 0, 1, 200, 2); in.start_btn_a = 1; T(10, 0, 4, 150, 2); T(3, 150, 2, 150, 2);
    /* 카드 해제로 취소. 다시 누르면 10분을 새로 잰다 */
    refill(); in.start_btn_a = 1; T(100, 0, 4, 200, 2); in.start_btn_a = 0; TAP(1, T(1, 0, 1, 200, 2));
    T(3, 0, 1, 200, 2); in.start_btn_a = 1; T(6000, 0, 4, 200, 2); T(10, 0, 4, 150, 2); T(1, 150, 2, 150, 2);
    /* 준비 전에 눌렀어도, 도중에 차가 요구를 거뒀거나 함께 쉬었어도 누른 때부터 10분 */
    refill(); in.car_a = 1; in.start_btn_a = 1; T(100, 0, 4, 200, 2); in.car_a = 2; T(900, 0, 4, 200, 2);
    in.car_a = 1; T(50, 0, 4, 200, 2); in.car_a = 2; T(950, 0, 4, 200, 2);
    in.home_load_da = 250; T(20, 0, 4, 0, 4); in.home_load_da = 0; T(100, 0, 4, 0, 4);
    T(3880, 0, 4, 200, 2); T(10, 0, 4, 150, 2); T(3, 150, 2, 150, 2);
}

/* ---- 예약 (ex 108~136) ---- */

/* 1380~420분 예약을 켜고 낮에 인증만 해 둔 A. 시각은 now */
static void sched(int now)
{
    reset(); in.car_a = 2; in.home_limit_da = 300; in.clock_min = 720;
    in.sched_on_a = 1; in.sched_start_a_min = 1380; in.sched_end_a_min = 420;
    in.start_btn_a = 1; WAIT(1); in.start_btn_a = 0; in.clock_min = now;
}
static void sched_on(void) { sched(1379); WAIT(3); in.clock_min = 1380; CHG(3, 200); }
/* 저절로 시작하지 않다가 다음 시작 시각에는 시작 (135) */
#define NEXT_NIGHT() do { in.clock_min = 419; WAIT(700); in.clock_min = 420; WAIT(3); \
    in.clock_min = 1379; WAIT(3); in.clock_min = 1380; CHG(3, 200); } while (0)
#define PRESS_AGAIN() do { WAIT(700); PRESS(); CHG(2, 200); RELEASE(); CHG(700, 200); } while (0)

static void sched_examples(void)
{
    /* 108, 109, 110 */
    sched_on(); in.clock_min = 1439; CHG(3, 200); in.clock_min = 0; CHG(3, 200); in.clock_min = 419; CHG(3, 200);
    in.clock_min = 420; WAIT(700); in.clock_min = 1380; CHG(3, 200);
    /* 111 */
    sched(59); in.sched_start_a_min = 60; in.sched_end_a_min = 300; WAIT(2); in.clock_min = 60; CHG(2, 200);
    in.clock_min = 299; CHG(2, 200); in.clock_min = 300; WAIT(2);
    /* 112. 시작을 계속 누르고 있어도 같다 */
    sched(720); WAIT(1); PRESS(); WAIT(5); RELEASE(); WAIT(700); PRESS(); WAIT(2); in.clock_min = 1380; CHG(2, 200);
    /* 113 */
    charging(); in.clock_min = 720; CHG(1, 200); in.sched_on_a = 1; in.sched_start_a_min = 1380; in.sched_end_a_min = 420; WAIT(3);
    /* 114, 129, 115 */
    sched(1379); in.home_load_da = 250; WAIT(2); in.clock_min = 1380; WAIT(9000); in.home_load_da = 100; WAIT(100); CHG(2, 200);
    for (int k = 0; k < 4; k++) {
        if (k & 1) { sched(1379); in.home_load_da = 250; WAIT(2); in.clock_min = 1380; WAIT(5); }
        else { sched_on(); in.home_load_da = 250; WAIT(5); }
        PRESS(); WAIT(2); RELEASE(); in.home_load_da = 100;
        if (k & 1) { WAIT(100); CHG(2, 200); continue; }
        if (k & 2) NEXT_NIGHT(); else PRESS_AGAIN();
    }
    /* 116, 136 */
    sched(1379); in.car_a = 1; WAIT(2); in.clock_min = 1380; WAIT(72000); in.car_a = 2; CHG(2, 200);
    sched_on(); in.car_a = 1; WAIT(2);
    PRESS(); WAIT(1); RELEASE(); WAIT(6000); in.car_a = 2; CHG(2, 200);
    /* 117, 118, 121, 122, 130과 각각의 135 */
    for (int k = 0; k < 10; k++) {
        sched_on();
        switch (k / 2) {
        case 0: in.car_a = 1; WAIT(3000); in.car_a = 2; break;
        case 1: in.stop_btn_a = 1; CHG(3, 200); in.stop_btn_a = 0; CHG(3, 200); continue;
        case 2: in.meas_a_da = 211; CHG(51, 200); WAIT(1); in.meas_a_da = 0; break;
        case 3: in.car_a = 3; DONE(3000); in.car_a = 2; break;
        default: in.cable_a_da = 50; WAIT(3); in.cable_a_da = 200; break;
        }
        if (k & 1) NEXT_NIGHT(); else PRESS_AGAIN();
    }
    /* 충전 전(풀려 있음)에 정지: 이번 예약 시간에는 저절로 시작하지 않는다 */
    sched(1380); in.car_a = 1; WAIT(2); in.stop_btn_a = 1; PLUG(2); in.stop_btn_a = 0; PLUG(2); in.car_a = 2; PLUG(700);
    PRESS(); CHG(2, 200); RELEASE();
    /* 123 */
    sched(1379); in.sched_end_a_min = 1380; PLUG(2); in.clock_min = 1380; PLUG(2); PRESS(); PLUG(2); in.clock_min = 0; PLUG(2);
    /* 124. 세 값 어느 것이든 */
    for (int k = 0; k < 6; k++) {
        int32_t *v = k % 3 == 0 ? &in.clock_min : k % 3 == 1 ? &in.sched_start_a_min : &in.sched_end_a_min;
        sched_on(); const int32_t old = *v; *v = k < 3 ? -1 : 1440; WAIT(3); *v = old; CHG(2, 200);
        /* 시각을 모르는 동안에도 끊긴 것은 잊지 않는다 */
        in.car_a = 1; WAIT(1); in.car_a = 2; *v = -1; WAIT(2); *v = old; WAIT(5);
    }
    /* 125 */
    sched_on(); in.sched_on_a = 0; CHG(3, 200); in.clock_min = 420; CHG(700, 200);
    /* 끄면 60초를 이미 넘긴 대기는 취소, 예약 대기는 꽂힘 */
    sched(1380); in.car_a = 1; WAIT(601); in.sched_on_a = 0; PLUG(2);
    sched(1380); in.car_a = 1; WAIT(301); in.sched_on_a = 0; WAIT(300); PLUG(1);
    sched(720); WAIT(2); in.sched_on_a = 0; CHG(2, 200);
    /* 131 */
    sched(1379); in.cable_a_da = 50; PLUG(2); in.clock_min = 1380; PLUG(3000); in.cable_a_da = 200; CHG(2, 200);
    /* sched_on이 1이 아닌 값이어도 켜짐 */
    sched(720); in.sched_on_a = -1; WAIT(2);
    /* 시작을 누른 채 정지: 시간 안이면 떼는 주기에 시작, 끝 시각을 지나면 사라짐 */
    sched(1380); in.car_a = 1; PRESS(); WAIT(2); in.stop_btn_a = 1; PLUG(2); in.stop_btn_a = 0; WAIT(1);
    in.stop_btn_a = 1; PLUG(1); in.clock_min = 420; PLUG(1); in.stop_btn_a = 0; WAIT(3);
    /* 시간 밖에서 다 찬 차: 완료 표시. 시작 시각 전에 다시 요구하면 예약대로 */
    sched(720); in.car_a = 3; DONE(2); in.car_a = 2; WAIT(1); in.clock_min = 1380; CHG(1, 200);
    /* 끝 시각과 여유 부족이 겹친 것은 세지 않는다 */
    sched_on(); in.home_load_da = 100; CHG(1, 200); DIP(20, 120); DIP(20, 120);
    in.home_load_da = 250; in.clock_min = 420; WAIT(1); in.home_load_da = 100; in.clock_min = 1380; CHG(1, 200);
    DIP(20, 3000);
}

static void sched_b(void) { in.sched_on_b = 1; in.sched_start_b_min = 1380; in.sched_end_b_min = 420; }
static void sched_a(void) { in.sched_on_a = 1; in.sched_start_a_min = 1380; in.sched_end_a_min = 420; }
static void sched_two(void)
{
    /* 127, 128 (A와 B를 바꿔 적음) */
    a_only(0, 200); in.clock_min = 1379; sched_b(); T(1, 200, 2, 0, 1);
    in.start_btn_b = 1; T(3, 200, 2, 0, 4); in.start_btn_b = 0;
    in.clock_min = 1380; T(10, 150, 2, 0, 4); T(3, 150, 2, 150, 2); in.clock_min = 420; R2(151, 200, 2, 4); T(3, 200, 2, 0, 4);
    /* 134 */
    refill(); in.clock_min = 1379; in.sched_on_a = 1; in.sched_start_a_min = 1380; in.sched_end_a_min = 420; T(3, 0, 4, 200, 2);
    in.clock_min = 1380; T(6000, 0, 4, 200, 2); T(10, 0, 4, 150, 2); T(3, 150, 2, 150, 2);
    /* 기다리는 동안 끝 시각이 되면 끝, 다음 시작 시각에 새로 10분 */
    refill(); in.clock_min = 1380; in.sched_on_a = 1; in.sched_start_a_min = 1380; in.sched_end_a_min = 420;
    T(3000, 0, 4, 200, 2); in.clock_min = 420; T(3000, 0, 4, 200, 2); in.clock_min = 1380; T(6000, 0, 4, 200, 2); T(10, 0, 4, 150, 2);
    T(1, 150, 2, 150, 2);
}
/* 낮에 둘 다 인증해 둠 */
static void day_two(void)
{
    two(0); in.clock_min = 720; sched_a(); sched_b();
    in.start_btn_a = 1; T(1, 0, 4, 0, 1); in.start_btn_b = 1; T(1, 0, 4, 0, 4); in.start_btn_a = in.start_btn_b = 0;
}
/* 126. 늘 A가 먼저이므로 맞바꾸지 않는다 */
static void sched_together(void)
{
    for (int k = 0; k < 3; k++) {
        /* 둘 다 예약 / A는 같은 주기에 버튼 / B는 같은 주기에 버튼 */
        two(0); in.clock_min = 1379;
        if (k != 2) sched_b();
        if (k != 1) { in.sched_on_a = 1; in.sched_start_a_min = 1380; in.sched_end_a_min = 420; }
        if (k != 1) { in.start_btn_a = 1; T(1, 0, 4, 0, 1); in.start_btn_a = 0; }
        if (k != 2) { in.start_btn_b = 1; T(1, 0, k == 1 ? 1 : 4, 0, 4); in.start_btn_b = 0; }
        in.clock_min = 1380; in.start_btn_a = k == 1; in.start_btn_b = k == 2;
        T(300, 200, 2, 0, 4); T(10, 150, 2, 0, 4); T(3, 150, 2, 150, 2);
    }
    /* 먼저 충전하던 A의 끝 시각이 되면 기다리던 B를 바로 켠다 */
    day_two(); in.sched_end_b_min = 500; in.clock_min = 419;
    T(50, 200, 2, 0, 4); in.clock_min = 420; T(3, 0, 4, 200, 2);
    /* 두 예약을 같은 주기에 꺼도 함께 시작한 것이다 */
    day_two(); T(3, 0, 4, 0, 4); in.sched_on_a = in.sched_on_b = 0; T(300, 200, 2, 0, 4); T(10, 150, 2, 0, 4); T(3, 150, 2, 150, 2);
}

/* 신고 S1: 예약 대기 중 정지하면 그날 밤은 건너뛰고 다음 날 밤에 시작 */
#define SKIP_NIGHT() do { in.clock_min = 1379; WAIT(3); in.clock_min = 1380; PLUG(3); in.clock_min = 0; PLUG(700); \
    in.clock_min = 419; PLUG(3); in.clock_min = 420; WAIT(3); } while (0)
static void day_stop(void) { sched(720); WAIT(3); in.stop_btn_a = 1; PLUG(2); in.stop_btn_a = 0; WAIT(3); }
static void bug_skip(void)
{
    day_stop(); SKIP_NIGHT(); in.clock_min = 1380; CHG(3, 200); in.clock_min = 420; WAIT(2); in.clock_min = 1380; CHG(1, 200);
    /* 여러 번 눌러도 한 번만 건너뛴다. 낮의 시작 누름은 여전히 무시 */
    day_stop(); in.stop_btn_a = 1; PLUG(1); in.stop_btn_a = 0; PRESS(); WAIT(2); RELEASE(); SKIP_NIGHT(); in.clock_min = 1380; CHG(1, 200);
    /* 건너뛴 밤에도 시작을 누르면 충전하고, 다음 밤은 정상 */
    day_stop(); in.clock_min = 1380; PLUG(3); PRESS(); CHG(2, 200); RELEASE(); in.clock_min = 420; WAIT(1); in.clock_min = 1380; CHG(1, 200);
    /* 시각을 잠깐 모르거나 차가 준비되지 않았어도 잊지 않는다 */
    day_stop(); in.clock_min = -1; PLUG(3); in.clock_min = 720; WAIT(1); in.car_a = 1; WAIT(1); in.car_a = 2; SKIP_NIGHT(); in.clock_min = 1380; CHG(1, 200);
    /* 낮부터 시작 시각을 지나서까지 누르고 있어도, 시작 시각에 눌러도 한 번 */
    sched(1379); WAIT(1); in.stop_btn_a = 1; PLUG(2); in.clock_min = 1380; PLUG(2); in.stop_btn_a = 0; PLUG(2); in.clock_min = 420; WAIT(1); in.clock_min = 1380; CHG(1, 200);
    sched(1379); WAIT(1); in.stop_btn_a = 1; in.clock_min = 1380; PLUG(2); in.stop_btn_a = 0; PLUG(2); in.clock_min = 420; WAIT(1); in.clock_min = 1380; CHG(1, 200);
    /* 밤에 누른 정지를 끝 시각 뒤까지 누르고 있던 것은 다음 밤과 관계없다 */
    sched(1380); in.car_a = 1; WAIT(2); in.stop_btn_a = 1; PLUG(1); in.car_a = 2; in.clock_min = 420; PLUG(3); in.stop_btn_a = 0; WAIT(1); in.clock_min = 1380; CHG(1, 200);
    /* 차를 뽑으면 새 차 */
    day_stop(); in.car_a = 0; NONE(1); in.car_a = 2; PLUG(1); PRESS(); WAIT(1); in.clock_min = 1380; CHG(1, 200);
    /* 정지한 차는 예약을 꺼도 저절로 시작하지 않는다. 다시 켜면 새 예약 */
    day_stop(); in.sched_on_a = 0; PLUG(700); in.sched_on_a = 1; PLUG(1); PRESS(); WAIT(1); in.clock_min = 1380; CHG(1, 200);
}
/* 신고 S2: 예약 대기 중 예약을 끄면 바로 충전 */
static void bug_drop(void)
{
    sched(720); WAIT(3); in.sched_on_a = 0; CHG(700, 200); REL(); PLUG(5);
    /* 여유가 없으면 쉬고, 준비가 안 됐으면 60초 대기. 정지와 겹치면 정지 우선 */
    sched(720); in.home_load_da = 250; WAIT(3); in.sched_on_a = 0; WAIT(3); in.home_load_da = 100; WAIT(100); CHG(1, 200);
    sched(720); in.car_a = 1; WAIT(3); in.sched_on_a = 0; WAIT(601); PLUG(1);
    sched(720); WAIT(3); in.sched_on_a = 0; in.stop_btn_a = 1; PLUG(1); in.stop_btn_a = 0; PLUG(5);
    /* 다른 차가 충전 중이면 기존대로 합류 */
    a_only(0, 200); in.clock_min = 720; sched_b(); in.start_btn_b = 1; T(3, 200, 2, 0, 4); in.start_btn_b = 0; in.sched_on_b = 0; T(10, 150, 2, 0, 4); T(3, 150, 2, 150, 2);
}

/* 무작위: 예약이 켜진 커넥터는 예약 시간 밖에 절대 충전하지 않고, 전류 조건도 지켜진다 */
static int may_charge(int on, int s, int e)
{
    if (!on) return 1;
    if (in.clock_min < 0 || in.clock_min > 1439 || s < 0 || s > 1439 || e < 0 || e > 1439) return 0;
    for (int m = s; m != e; m = (m + 1) % 1440) if (m == in.clock_min) return 1;
    return 0;
}
static void invariants_sched(void)
{
    static const int mins[] = {-1, 0, 5, 10, 1435, 1439, 1440};
    ctrl_out_t o;
    long charged = 0;
    int clock = 0, good = 0;
    srand(3); reset(); in.home_limit_da = 300;
    for (long i = 0; i < 2000000; i++) {
        if (i % 50 == 0) clock = clock == 15 ? 1430 : (clock + 1) % 1440;
        in.clock_min = rand() % 300 ? clock : mins[rand() % 7];
        if (rand() % 2000 == 0) in.sched_on_a = rand() % 3;
        if (rand() % 2000 == 0) in.sched_on_b = rand() % 3;
        if (rand() % 1000 == 0) in.sched_start_a_min = mins[rand() % 7];
        if (rand() % 1000 == 0) in.sched_end_a_min = mins[rand() % 7];
        if (rand() % 1000 == 0) in.sched_start_b_min = mins[rand() % 7];
        if (rand() % 1000 == 0) in.sched_end_b_min = mins[rand() % 7];
        if (rand() % 100 == 0) in.car_a = rand() % 10 < 9 ? 2 : rand() % 4;
        if (rand() % 100 == 0) in.car_b = rand() % 10 < 9 ? 2 : rand() % 4;
        if (rand() % 20 == 0) in.start_btn_a = rand() % 2;
        if (rand() % 20 == 0) in.start_btn_b = rand() % 2;
        in.stop_btn_a = rand() % 300 == 0; in.stop_btn_b = rand() % 300 == 0;
        if (rand() % 300 == 0) in.home_load_da = rand() % 12 ? rand() % 270 : -1;
        if (in.home_load_da >= 0) good = in.home_load_da;
        in.card_id = rand() % 60 ? 0 : 1 + rand() % 3;
        step(&in, &o); checks++;
        charged += (o.relay_a && in.sched_on_a) + (o.relay_b && in.sched_on_b);
        if ((o.relay_a && !may_charge(in.sched_on_a, in.sched_start_a_min, in.sched_end_a_min))
            || (o.relay_b && !may_charge(in.sched_on_b, in.sched_start_b_min, in.sched_end_b_min))
            || ((o.relay_a || o.relay_b) && good + o.offer_a_da + o.offer_b_da > 300)
            || (o.relay_a && in.car_a != 2) || (o.relay_b && in.car_b != 2)) {
            printf("FAIL invariant_sched at %ld (swap %d)\n", i, swapped); fails++; return;
        }
    }
    if (charged < 1000) { printf("FAIL: random run rarely charged on schedule\n"); fails++; }
}

/* ---- 카드와 잠금 (ex 119, 120, 132, 133, 137~168). 카드는 모두 직접 댄다 ---- */

typedef struct { int offer, lamp, lock, user; } want_t;
static void check5(int line, int n, want_t a, want_t b)
{
    for (int i = 0; i < n; i++) {
        ctrl_out_t o;
        step(&in, &o); checks++;
        if (o.offer_a_da != a.offer || o.lamp_a != a.lamp || o.lock_a != a.lock || o.user_a != a.user
            || o.offer_b_da != b.offer || o.lamp_b != b.lamp || o.lock_b != b.lock || o.user_b != b.user) {
            printf("FAIL line %d cycle %d (swap %d): A %d/%d/%d/%d B %d/%d/%d/%d\n", line, i, swapped,
                   (int)o.offer_a_da, (int)o.lamp_a, (int)o.lock_a, (int)o.user_a,
                   (int)o.offer_b_da, (int)o.lamp_b, (int)o.lock_b, (int)o.user_b);
            fails++;
            return;
        }
    }
}
/* 전류, 표시등, 잠금, 인증 카드. K는 A만(B는 차 없음), K2는 둘 다 */
#define K(n, oa, la, ka, ua) check5(__LINE__, n, (want_t){oa, la, ka, ua}, (want_t){0, 0, 0, 0})
#define K2(n, oa, la, ka, ua, ob, lb, kb, ub) check5(__LINE__, n, (want_t){oa, la, ka, ua}, (want_t){ob, lb, kb, ub})
#define BTN(b, stmt) do { in.b = 1; stmt; in.b = 0; } while (0)
static void base(void) { reset(); in.car_a = 2; in.home_limit_da = 300; K(1, 0, 1, 0, 0); }
static void a_on(void) { base(); TAP(1, K(1, 0, 1, 0, 0)); BTN(start_btn_a, K(1, 200, 2, 1, 1)); K(1, 200, 2, 1, 1); }

static void card_examples(void)
{
    /* 137, 138, 139, 140 */
    base(); BTN(start_btn_a, K(1, 0, 1, 0, 0)); TAP(1, K(3, 0, 1, 0, 0)); K(3, 0, 1, 0, 0);
    static const int bad[] = {99, 51, -1, INT32_MIN, INT32_MAX};
    for (int k = 0; k < 5; k++) { base(); TAP(bad[k], K(5, 0, 1, 0, 0)); BTN(start_btn_a, K(2, 0, 1, 0, 0)); }
    base(); TAP(50, K(1, 0, 1, 0, 0)); K(5999, 0, 1, 0, 0); BTN(start_btn_a, K(1, 200, 2, 1, 50));
    base(); TAP(1, K(6001, 0, 1, 0, 0)); BTN(start_btn_a, K(3, 0, 1, 0, 0));
    /* 같은 카드를 다시 대면 10분을 새로 잰다. 등록되지 않은 카드는 대기 카드를 바꾸지 않는다 */
    base(); TAP(1, K(50, 0, 1, 0, 0)); K(5000, 0, 1, 0, 0); TAP(1, K(1, 0, 1, 0, 0)); K(5000, 0, 1, 0, 0);
    TAP(99, K(1, 0, 1, 0, 0)); BTN(start_btn_a, K(1, 200, 2, 1, 1));
    /* 차가 없을 때 대고 꽂은 뒤 눌러도 된다. 쓰지 못한 누름은 카드를 쓰지 않는다 */
    reset(); in.home_limit_da = 300; TAP(1, K(1, 0, 0, 0, 0)); BTN(start_btn_a, K(1, 0, 0, 0, 0)); in.car_a = 2; K(1, 0, 1, 0, 0);
    in.cable_a_da = 59; BTN(start_btn_a, K(1, 0, 1, 0, 0)); in.cable_a_da = 200; in.car_a = 3; BTN(start_btn_a, K(1, 0, 3, 0, 0));
    in.car_a = 2; in.stop_btn_a = 1; BTN(start_btn_a, K(1, 0, 1, 0, 0)); in.stop_btn_a = 0; K(1, 0, 1, 0, 0); BTN(start_btn_a, K(1, 200, 2, 1, 1));
    /* 141 */
    a_on(); in.car_b = 2; TAP(2, K2(1, 200, 2, 1, 1, 0, 1, 0, 0)); BTN(stop_btn_a, K2(20, 200, 2, 1, 1, 0, 1, 0, 0));
    BTN(start_btn_b, K2(10, 150, 2, 1, 1, 0, 4, 0, 2)); K2(3, 150, 2, 1, 1, 150, 2, 1, 2);
    /* 146 */
    TAP(3, K2(3, 150, 2, 1, 1, 150, 2, 1, 2)); TAP(99, K2(3, 150, 2, 1, 1, 150, 2, 1, 2));
    /* 142 */
    a_on(); TAP(1, K(5, 0, 1, 0, 0)); BTN(start_btn_a, K(5, 0, 1, 0, 0)); TAP(1, K(1, 0, 1, 0, 0)); BTN(start_btn_a, K(1, 200, 2, 1, 1));
    /* 143 */
    a_on(); in.car_a = 3; K(3, 0, 3, 1, 1); TAP(2, K(1, 0, 3, 1, 1)); TAP(1, K(1, 0, 3, 0, 0)); K(2, 0, 3, 0, 0);
    /* 145 */
    a_on(); in.car_b = 2; TAP(1, K2(1, 0, 1, 0, 0, 0, 1, 0, 0)); BTN(start_btn_b, K2(3, 0, 1, 0, 0, 0, 1, 0, 0));
    /* 147 */
    base(); TAP(1, K(1, 0, 1, 0, 0)); TAP(2, K(1, 0, 1, 0, 0)); BTN(start_btn_a, K(1, 200, 2, 1, 2)); TAP(1, K(2, 200, 2, 1, 2)); TAP(2, K(1, 0, 1, 0, 0));
    /* 148 */
    a_on(); in.home_load_da = 250; K(5, 0, 4, 1, 1); BTN(stop_btn_a, K(5, 0, 4, 1, 1)); in.home_load_da = 100; K(100, 0, 4, 1, 1); K(1, 200, 2, 1, 1);
    in.home_load_da = 250; BTN(stop_btn_a, K(5, 0, 4, 1, 1)); BTN(start_btn_a, K(1, 0, 4, 1, 1)); in.home_load_da = 100; K(300, 0, 4, 1, 1);
    /* 쉬는 동안 카드 해제 */
    a_on(); in.home_load_da = 250; K(5, 0, 4, 1, 1); TAP(1, K(1, 0, 1, 0, 0)); in.home_load_da = 0; K(200, 0, 1, 0, 0);
    /* 149 */
    base(); in.home_load_da = 250; TAP(1, K(1, 0, 1, 0, 0)); BTN(start_btn_a, K(1, 0, 4, 0, 1)); TAP(1, K(3, 0, 4, 0, 1)); BTN(stop_btn_a, K(1, 0, 1, 0, 0));
    /* 충전을 시작하지 못하고 60초가 지나면 인증도 끝. 시작을 누른 채 정지한 동안은 남는다 */
    base(); in.car_a = 1; TAP(1, K(1, 0, 1, 0, 0)); in.start_btn_a = 1; K(5, 0, 4, 0, 1); in.stop_btn_a = 1; K(5, 0, 1, 0, 1);
    in.stop_btn_a = 0; K(601, 0, 4, 0, 1); K(2, 0, 1, 0, 0);
    /* 150 */
    reset(); in.car_a = 2; in.home_limit_da = 300; in.card_id = 1; boot(); K(20, 0, 1, 0, 0); BTN(start_btn_a, K(1, 200, 2, 1, 1));
    /* 157. 차를 뽑으면 인증이 끝난다 */
    a_on(); in.car_a = 0; K(1, 0, 0, 0, 0); in.car_a = 2; K(1, 0, 1, 0, 0); BTN(start_btn_a, K(2, 0, 1, 0, 0));
    TAP(1, K(1, 0, 1, 0, 0)); BTN(start_btn_a, K(1, 200, 2, 1, 1));
    /* 남의 카드가 대기 중일 때 해제와 시작 누름이 같은 주기이면 버튼이 그 카드를 쓴다 */
    a_on(); TAP(3, K(1, 200, 2, 1, 1)); TAP(1, BTN(start_btn_a, K(1, 200, 2, 1, 3)));
    /* 카드 없이 다시 누르기 (R6): 누가 눌러도 인증이 남아 있다 */
    a_on(); in.car_a = 1; K(2, 0, 4, 1, 1); BTN(start_btn_a, K(2, 0, 4, 1, 1)); BTN(stop_btn_a, K(2, 0, 4, 1, 1)); in.car_a = 2; K(1, 200, 2, 1, 1);
}

/* 예약을 켠 A, 인증 없음 */
static void noon(int now) { base(); sched_a(); in.clock_min = now; K(1, 0, 1, 0, 0); }
static void ex151(void) { noon(720); TAP(1, K(1, 0, 1, 0, 0)); BTN(start_btn_a, K(1, 0, 4, 0, 1)); K(3, 0, 4, 0, 1); }
static void ex153(void) { ex151(); BTN(stop_btn_a, K(2, 0, 1, 0, 1)); K(2, 0, 4, 0, 1); }
static void night_on(void) { in.clock_min = 1379; K(1, 0, 4, 0, 1); in.clock_min = 1380; K(3, 200, 2, 1, 1); }

static void card_sched(void)
{
    /* 151, 159, 152 */
    ex151(); night_on(); in.clock_min = 420; K(3, 0, 4, 1, 1); in.clock_min = 1380; K(3, 200, 2, 1, 1);
    noon(720); BTN(start_btn_a, K(1, 0, 1, 0, 0)); in.clock_min = 1380; K(5, 0, 1, 0, 0);
    /* 153, 154, 155 */
    ex153(); in.clock_min = 1380; K(700, 0, 1, 0, 1); in.clock_min = 420; K(2, 0, 4, 0, 1); in.clock_min = 1380; K(1, 200, 2, 1, 1);
    ex151(); in.sched_on_a = 0; K(1, 200, 2, 1, 1);
    ex153(); in.sched_on_a = 0; K(5, 0, 1, 0, 0);
    /* 156 */
    ex151(); night_on(); in.clock_min = 420; K(3, 0, 4, 1, 1); BTN(stop_btn_a, K(3, 0, 4, 1, 1)); K(3, 0, 4, 1, 1);
    in.clock_min = 1380; K(700, 0, 4, 1, 1); in.clock_min = 420; K(3, 0, 4, 1, 1); in.clock_min = 1380; K(1, 200, 2, 1, 1);
    /* 156 변형: 시작 시각이 된 주기에 처음 눌러도 이번 예약을 건너뛴다. 예약을 꺼도 시작하지 않는다 */
    in.clock_min = 420; K(3, 0, 4, 1, 1); in.clock_min = 1380; BTN(stop_btn_a, K(3, 0, 4, 1, 1)); K(300, 0, 4, 1, 1);
    in.clock_min = 420; K(1, 0, 4, 1, 1); BTN(stop_btn_a, K(1, 0, 4, 1, 1)); in.sched_on_a = 0; K(3, 0, 4, 1, 1); BTN(start_btn_a, K(1, 200, 2, 1, 1));
    /* 158 */
    noon(720); TAP(1, K(1, 0, 1, 0, 0)); K(5999, 0, 1, 0, 0); in.clock_min = 1380; K(1, 200, 2, 1, 1);
    noon(720); TAP(1, K(1, 0, 1, 0, 0)); K(6000, 0, 1, 0, 0); in.clock_min = 1380; K(3, 0, 1, 0, 0);
    /* 160, 161 */
    ex151(); TAP(1, K(3, 0, 4, 0, 1)); night_on();
    ex153(); TAP(1, K(3, 0, 4, 0, 1)); night_on();
    /* 건너뛴 밤 안에 다시 대도 살아난다 */
    ex153(); in.clock_min = 1380; K(5, 0, 1, 0, 1); TAP(1, K(1, 200, 2, 1, 1));
    /* 재확인과 정지가 같은 주기이면 자동 시작 멈춤은 지우는 것이 우선한다 (4.0절) */
    ex151(); in.car_a = 1; in.clock_min = 1380; K(2, 0, 4, 0, 1); TAP(1, BTN(stop_btn_a, K(1, 0, 1, 0, 1))); K(2, 0, 4, 0, 1);
    /* 119, 120, 133: 예약 시간 안에는 카드만 댄다 */
    noon(120); K(600, 0, 1, 0, 0); TAP(1, K(1, 200, 2, 1, 1)); boot(); K(3, 0, 1, 0, 0); TAP(1, K(1, 200, 2, 1, 1));
    /* 먼저 대고 차를 꽂아도, 케이블이 나중에 정상이 되어도 바로 */
    noon(120); in.car_a = 0; TAP(1, K(1, 0, 0, 0, 0)); in.car_a = 2; in.cable_a_da = 50; K(2, 0, 1, 0, 0); in.cable_a_da = 200; K(1, 200, 2, 1, 1);
    /* 132 */
    in.car_a = 0; K(2, 0, 0, 0, 0); in.car_a = 2; K(5, 0, 1, 0, 0); in.clock_min = 420; K(2, 0, 1, 0, 0); in.clock_min = 1380; K(2, 0, 1, 0, 0);
    TAP(1, K(1, 200, 2, 1, 1));
    /* 162. 카드 3을 다시 대면 그때는 쓴다 */
    TAP(3, K(1, 200, 2, 1, 1)); K(600, 200, 2, 1, 1); TAP(1, K(1, 0, 1, 0, 0)); K(20, 0, 1, 0, 0); TAP(3, K(1, 200, 2, 1, 3));
    /* 164 */
    noon(120); in.car_a = 1; TAP(1, K(1, 0, 4, 0, 1)); K(6000, 0, 4, 0, 1); in.car_a = 2; K(1, 200, 2, 1, 1);
    /* 166 */
    noon(120); in.home_load_da = 250; TAP(1, K(1, 0, 4, 0, 1)); K(19, 0, 4, 0, 1); BTN(start_btn_a, K(1, 0, 4, 0, 1)); in.home_load_da = 100;
    K(100, 0, 4, 0, 1); K(1, 200, 2, 1, 1);
    /* 167, 168 */
    ex151(); night_on(); in.clock_min = 420; K(1, 0, 4, 1, 1); in.home_load_da = 250; in.clock_min = 1380; K(5, 0, 4, 1, 1);
    BTN(start_btn_a, K(1, 0, 4, 1, 1)); in.home_load_da = 100; K(100, 0, 4, 1, 1); K(1, 200, 2, 1, 1);
    in.home_load_da = 250; K(5, 0, 4, 1, 1); BTN(start_btn_a, K(1, 0, 4, 1, 1)); in.home_load_da = 100; K(700, 0, 4, 1, 1);
    /* 시작 = 끝, 시각 불명에서는 버튼으로도 인증되지 않는다 */
    noon(720); in.sched_end_a_min = 1380; TAP(1, K(1, 0, 1, 0, 0)); BTN(start_btn_a, K(1, 0, 1, 0, 0));
    in.sched_end_a_min = 420; in.clock_min = -1; BTN(start_btn_a, K(1, 0, 1, 0, 0)); in.clock_min = 720; K(1, 0, 1, 0, 0); BTN(start_btn_a, K(1, 0, 4, 0, 1));
}

/* 신고 S2: 예약 시간에 충전하다 카드로 멈추면 그날 밤은 끝, 다음 날 시작 시각에 저절로 시작 */
static void night_stop(void) { ex151(); night_on(); TAP(1, K(2, 0, 1, 0, 0)); }
static void bug_night_stop(void)
{
    night_stop(); BTN(stop_btn_a, K(2, 0, 1, 0, 0)); BTN(start_btn_a, K(700, 0, 1, 0, 0)); in.clock_min = 0; K(700, 0, 1, 0, 0);
    in.clock_min = 420; K(700, 0, 4, 0, 1); night_on(); in.clock_min = 420; K(1, 0, 4, 1, 1);
    /* 버튼 없이 카드로 시작한 충전, 충전하다가 쉬는 중에 멈춘 것도 같다 */
    noon(120); TAP(1, K(1, 200, 2, 1, 1)); in.home_load_da = 250; K(5, 0, 4, 1, 1); TAP(1, K(1, 0, 1, 0, 0)); in.home_load_da = 0; K(200, 0, 1, 0, 0);
    in.clock_min = 420; K(2, 0, 4, 0, 1); night_on();
    /* 시각을 잠깐 몰라도 잊지 않는다 */
    night_stop(); in.clock_min = -1; K(2, 0, 1, 0, 0); in.clock_min = 1380; K(5, 0, 1, 0, 0); in.clock_min = 420; K(1, 0, 4, 0, 1); night_on();
    /* 그날 밤 카드를 다시 대면 기존대로 충전. 다른 사람의 카드도 쓸 수 있고 그 뒤에는 그 사람 것이다 */
    night_stop(); K(1, 0, 1, 0, 0); TAP(1, K(2, 200, 2, 1, 1));
    night_stop(); TAP(3, K(2, 200, 2, 1, 3)); in.clock_min = 420; K(2, 0, 4, 1, 3);
    /* 차를 뽑거나 예약을 끄면 잊는다 */
    night_stop(); in.car_a = 0; K(1, 0, 0, 0, 0); in.car_a = 2; K(1, 0, 1, 0, 0); in.clock_min = 420; K(2, 0, 1, 0, 0); in.clock_min = 1380; K(5, 0, 1, 0, 0);
    night_stop(); in.sched_on_a = 0; K(5, 0, 1, 0, 0); in.sched_on_a = 1; in.clock_min = 420; K(2, 0, 1, 0, 0);
    /* 낮에 잠금만 푼 것과 다 찬 뒤 푼 것은 충전을 멈춘 것이 아니므로 기존대로 다시 인증해야 한다 */
    ex151(); night_on(); in.clock_min = 420; K(2, 0, 4, 1, 1); TAP(1, K(2, 0, 1, 0, 0)); in.clock_min = 1380; K(5, 0, 1, 0, 0);
    ex151(); night_on(); in.car_a = 3; K(1, 0, 3, 1, 1); TAP(1, K(2, 0, 3, 0, 0)); in.car_a = 2; in.clock_min = 420; K(2, 0, 1, 0, 0);
}

/* A와 B가 함께 채우면 A에 쓰므로 맞바꾸지 않는다 */
static void card_order(void)
{
    /* 144는 신고 S1로 바뀜: 카드 한 장으로 둘 다, B는 30초 뒤 */
    base(); in.car_b = 2; TAP(1, K2(1, 0, 1, 0, 0, 0, 1, 0, 0)); in.start_btn_a = in.start_btn_b = 1;
    K2(300, 200, 2, 1, 1, 0, 4, 0, 1); in.start_btn_a = in.start_btn_b = 0; K2(10, 150, 2, 1, 1, 0, 4, 0, 1); K2(3, 150, 2, 1, 1, 150, 2, 1, 1);
    TAP(1, K2(3, 0, 1, 0, 0, 0, 1, 0, 0));  /* 같은 카드로 둘 다 풀린다 */
    /* 190: 기다리는 동안 대면 둘 다 끝난다. 집 여유가 없어 함께 쉬는 중에 대도 같다 */
    base(); in.car_b = 2; TAP(1, K2(1, 0, 1, 0, 0, 0, 1, 0, 0)); BTN(start_btn_a, BTN(start_btn_b, K2(1, 200, 2, 1, 1, 0, 4, 0, 1)));
    TAP(1, K2(1, 0, 1, 0, 0, 0, 1, 0, 0)); K2(700, 0, 1, 0, 0, 0, 1, 0, 0);
    base(); in.car_b = 2; TAP(1, K2(1, 0, 1, 0, 0, 0, 1, 0, 0)); BTN(start_btn_a, BTN(start_btn_b, K2(1, 200, 2, 1, 1, 0, 4, 0, 1)));
    in.home_load_da = 250; K2(3, 0, 4, 1, 1, 0, 4, 0, 1); TAP(1, K2(1, 0, 1, 0, 0, 0, 1, 0, 0)); in.home_load_da = 0; K2(400, 0, 1, 0, 0, 0, 1, 0, 0);
    /* 한 주기라도 다르게 누르면 카드 한 장으로 한쪽만 */
    base(); in.car_b = 2; TAP(1, K2(1, 0, 1, 0, 0, 0, 1, 0, 0)); BTN(start_btn_a, K2(1, 200, 2, 1, 1, 0, 1, 0, 0)); BTN(start_btn_b, K2(400, 200, 2, 1, 1, 0, 1, 0, 0));
    /* 한쪽만 쓸 수 있으면 그쪽만 */
    base(); in.car_b = 2; in.cable_b_da = 50; TAP(1, K2(1, 0, 1, 0, 0, 0, 1, 0, 0)); BTN(start_btn_a, BTN(start_btn_b, K2(3, 200, 2, 1, 1, 0, 1, 0, 0)));
    /* 163 */
    noon(120); sched_b(); in.car_b = 2; TAP(1, K2(1, 200, 2, 1, 1, 0, 1, 0, 0)); TAP(2, K2(10, 150, 2, 1, 1, 0, 4, 0, 2)); K2(3, 150, 2, 1, 1, 150, 2, 1, 2);
    /* 165 */
    noon(1375); sched_b(); in.car_b = 2; TAP(1, K2(1, 0, 1, 0, 0, 0, 1, 0, 0)); K2(1200, 0, 1, 0, 0, 0, 1, 0, 0); TAP(2, K2(1, 0, 1, 0, 0, 0, 1, 0, 0));
    K2(1800, 0, 1, 0, 0, 0, 1, 0, 0); in.clock_min = 1380; K2(50, 200, 2, 1, 2, 0, 1, 0, 0);
    TAP(1, K2(10, 150, 2, 1, 2, 0, 4, 0, 1)); K2(3, 150, 2, 1, 2, 150, 2, 1, 1);
    /* 버튼을 누른 쪽이 예약 시간 안인 A보다 먼저 쓴다 */
    noon(720); in.car_b = 2; TAP(1, K2(1, 0, 1, 0, 0, 0, 1, 0, 0)); in.clock_min = 1380; BTN(start_btn_b, K2(3, 0, 1, 0, 0, 200, 2, 1, 1));
}

/* ---- 고장과 과열 (ex 170~197) ---- */

typedef struct { int offer, lamp, lock, user, fault, need; } wantf_t;
static void check7(int line, int n, wantf_t a, wantf_t b)
{
    for (int i = 0; i < n; i++) {
        ctrl_out_t o;
        step(&in, &o); checks++;
        if (o.offer_a_da != a.offer || o.lamp_a != a.lamp || o.lock_a != a.lock || o.user_a != a.user
            || o.fault_a != a.fault || o.need_reset_a != a.need
            || o.offer_b_da != b.offer || o.lamp_b != b.lamp || o.lock_b != b.lock || o.user_b != b.user
            || o.fault_b != b.fault || o.need_reset_b != b.need) {
            printf("FAIL line %d cycle %d (swap %d): A %d/%d/%d/%d/%d/%d B %d/%d/%d/%d/%d/%d\n", line, i, swapped,
                   (int)o.offer_a_da, (int)o.lamp_a, (int)o.lock_a, (int)o.user_a, (int)o.fault_a, (int)o.need_reset_a,
                   (int)o.offer_b_da, (int)o.lamp_b, (int)o.lock_b, (int)o.user_b, (int)o.fault_b, (int)o.need_reset_b);
            fails++;
            return;
        }
    }
}
/* 전류, 표시등, 잠금, 인증 카드, 고장 표시, 리셋 대기. K와 K2는 고장 표시를 보지 않는다 */
#define F(n, ...) check7(__LINE__, n, (wantf_t){__VA_ARGS__}, (wantf_t){0, 0, 0, 0, 0, 0})
#define W(...) (wantf_t){__VA_ARGS__}
#define F2(n, a, b) check7(__LINE__, n, a, b)
#define ON 200, 2, 1, 1, 0, 0

static void leak(int n, int user) { in.leak_a = 1; F(n, 0, 1, 0, user, 1, 0); in.leak_a = 0; F(600, 0, 1, 0, user, 1, 0); }
/* 충전 중 고장과 회복 두 번 뒤 셋째 고장 */
static void third(void)
{
    leak(10, 1); F(5, ON); leak(1, 1); F(5, ON);
    in.leak_a = 1; F(5, 0, 1, 0, 1, 1, 1); in.leak_a = 0;
}
static void ex174(void)  /* 두 대가 각 150으로 충전 중 */
{
    a_on(); in.car_b = 2; TAP(2, F2(1, W(ON), W(0, 1, 0, 0, 0, 0)));
    BTN(start_btn_b, F2(10, W(150, 2, 1, 1, 0, 0), W(0, 4, 0, 2, 0, 0))); F2(3, W(150, 2, 1, 1, 0, 0), W(150, 2, 1, 2, 0, 0));
}

static void fault_examples(void)
{
    /* 170, 177 */
    a_on(); leak(10, 1); F(3, ON);
    a_on(); in.leak_a = 1; F(1, 0, 1, 0, 1, 1, 0); in.leak_a = 0; F(300, 0, 1, 0, 1, 1, 0); leak(1, 1); F(1, ON);
    leak(1, 1); F(1, ON); in.leak_a = 1; F(1, 0, 1, 0, 1, 1, 1);
    /* 171, 센서 고장 */
    a_on(); in.temp_a_dc = 900; F(3, 100, 2, 1, 1, 0, 0); in.temp_a_dc = 901; F(3, 0, 1, 0, 1, 2, 0);
    in.temp_a_dc = 900; F(600, 0, 1, 0, 1, 2, 0); F(1, 100, 2, 1, 1, 0, 0);
    a_on(); in.temp_a_dc = -400; F(3, ON); in.temp_a_dc = -401; F(1, 0, 1, 0, 1, 2, 0); in.temp_a_dc = 250; F(600, 0, 1, 0, 1, 2, 0); F(1, ON);
    /* 172. 더 뜨거워져도 다시 절반으로 낮추지 않는다 */
    a_on(); in.temp_a_dc = 800; F(3, ON); in.temp_a_dc = 801; F(3, 100, 2, 1, 1, 0, 0); in.temp_a_dc = 890; F(3, 100, 2, 1, 1, 0, 0);
    in.temp_a_dc = 750; F(3, 100, 2, 1, 1, 0, 0); in.temp_a_dc = 801; F(3, 100, 2, 1, 1, 0, 0);
    in.temp_a_dc = 749; for (int a = 101; a <= 200; a++) F(1, a, 2, 1, 1, 0, 0);
    F(3, ON);
    /* 되돌리는 도중 다시 뜨거워지면 그때 주던 전류의 절반 */
    in.temp_a_dc = 801; F(1, 100, 2, 1, 1, 0, 0); in.temp_a_dc = 749; for (int a = 101; a <= 140; a++) F(1, a, 2, 1, 1, 0, 0);
    in.temp_a_dc = 801; F(3, 70, 2, 1, 1, 0, 0);
    /* 173 */
    a_on(); in.home_load_da = 200; F(1, 100, 2, 1, 1, 0, 0); in.temp_a_dc = 801; F(3, 60, 2, 1, 1, 0, 0);
    /* 과열 상한이 있는 채 집 여유가 더 줄고 늘기 */
    a_on(); in.temp_a_dc = 801; F(1, 100, 2, 1, 1, 0, 0); in.home_load_da = 230; F(2, 70, 2, 1, 1, 0, 0);
    in.home_load_da = 0; for (int a = 71; a <= 100; a++) F(1, a, 2, 1, 1, 0, 0);
    F(100, 100, 2, 1, 1, 0, 0);
    /* 낮춘 전류를 차가 따르지 않으면 5초 규칙 */
    a_on(); in.meas_a_da = 200; in.temp_a_dc = 801; F(52, 100, 2, 1, 1, 0, 0); F(1, 0, 4, 1, 1, 0, 0);
    /* 쉼을 거쳐도 상한은 남고, 새로 시작하면 새로 정한다 */
    a_on(); in.temp_a_dc = 801; F(1, 100, 2, 1, 1, 0, 0); in.home_load_da = 250; F(1, 0, 4, 1, 1, 0, 0); in.home_load_da = 0; F(100, 0, 4, 1, 1, 0, 0);
    F(2, 100, 2, 1, 1, 0, 0); in.car_a = 1; F(1, 0, 4, 1, 1, 0, 0); in.car_a = 2; in.home_load_da = 120; BTN(start_btn_a, F(1, 90, 2, 1, 1, 0, 0));
    /* 174. 두 대가 60씩일 때와 30씩일 때는 그대로 */
    ex174(); in.temp_a_dc = 801; F2(3, W(75, 2, 1, 1, 0, 0), W(150, 2, 1, 2, 0, 0));
    in.temp_a_dc = 749; for (int a = 76; a <= 150; a++) F2(1, W(a, 2, 1, 1, 0, 0), W(150, 2, 1, 2, 0, 0));
    in.home_load_da = 180; in.temp_a_dc = 801; F2(3, W(60, 2, 1, 1, 0, 0), W(60, 2, 1, 2, 0, 0));
    in.home_load_da = 240; F2(3, W(30, 2, 1, 1, 0, 0), W(30, 2, 1, 2, 0, 0));
    /* 뜨거운 A가 낮은 채 B만 오른다 */
    ex174(); in.temp_a_dc = 801; in.home_load_da = 100; F2(1, W(75, 2, 1, 1, 0, 0), W(100, 2, 1, 2, 0, 0));
    in.home_load_da = 0; for (int b = 101; b <= 150; b++) F2(1, W(75, 2, 1, 1, 0, 0), W(b, 2, 1, 2, 0, 0));
    /* 뜨거운 A만 남으면 A는 상한, B만 남으면 200까지 */
    in.car_b = 0; F2(60, W(75, 2, 1, 1, 0, 0), W(0, 0, 0, 0, 0, 0));
    /* 175 */
    a_on(); in.temp_a_dc = 801; F(1, 100, 2, 1, 1, 0, 0); in.car_b = 2; TAP(2, F2(1, W(100, 2, 1, 1, 0, 0), W(0, 1, 0, 0, 0, 0)));
    BTN(start_btn_b, F2(3, W(100, 2, 1, 1, 0, 0), W(150, 2, 1, 2, 0, 0)));
    /* 176 */
    ex174(); in.leak_a = 1; F2(1, W(0, 1, 0, 1, 1, 0), W(151, 2, 1, 2, 0, 0)); in.leak_a = 0;
    for (int b = 152; b <= 200; b++) F2(1, W(0, 1, 0, 1, 1, 0), W(b, 2, 1, 2, 0, 0));
    F2(551, W(0, 1, 0, 1, 1, 0), W(200, 2, 1, 2, 0, 0)); F2(10, W(0, 4, 0, 1, 0, 0), W(150, 2, 1, 2, 0, 0)); F2(3, W(150, 2, 1, 1, 0, 0), W(150, 2, 1, 2, 0, 0));
    /* 둘째 고장이 순서를 기다리는 중에 난 것은 세지 않는다. 세 번째 충전 중 고장만 리셋 대기 */
    in.leak_a = 1; F2(1, W(0, 1, 0, 1, 1, 0), W(151, 2, 1, 2, 0, 0)); in.leak_a = 0;
    { ctrl_out_t o; for (int i = 0; i < 602; i++) step(&in, &o); }
    F2(1, W(0, 4, 0, 1, 0, 0), W(150, 2, 1, 2, 0, 0)); in.leak_a = 1; F2(1, W(0, 1, 0, 1, 1, 0), W(151, 2, 1, 2, 0, 0));
    /* 178, 179 */
    a_on(); third(); F(6000, 0, 1, 0, 1, 1, 1); BTN(reset_btn, F(1, ON)); leak(1, 1); F(1, ON); leak(1, 1); F(1, ON);
    a_on(); third(); in.leak_a = 1; in.reset_btn = 1; F(3, 0, 1, 0, 1, 1, 1); in.leak_a = 0; F(700, 0, 1, 0, 1, 1, 1);
    in.reset_btn = 0; F(1, 0, 1, 0, 1, 1, 1); in.reset_btn = 1; F(1, ON); in.reset_btn = 0;
    /* 정지는 리셋을 기다리는 동안에도 듣지 않고, 리셋은 보통 고장을 줄이거나 횟수를 지우지 않는다 */
    a_on(); third(); BTN(stop_btn_a, F(3, 0, 1, 0, 1, 1, 1)); BTN(reset_btn, F(1, ON));
    a_on(); in.leak_a = 1; F(1, 0, 1, 0, 1, 1, 0); in.leak_a = 0; F(100, 0, 1, 0, 1, 1, 0); BTN(reset_btn, F(1, 0, 1, 0, 1, 1, 0)); F(499, 0, 1, 0, 1, 1, 0); F(1, ON);
    leak(1, 1); F(1, ON); in.leak_a = 1; F(1, 0, 1, 0, 1, 1, 1);
    /* 180 */
    a_on(); in.leak_a = 1; F(1, 0, 1, 0, 1, 1, 0); in.car_a = 0; F(1, 0, 0, 0, 0, 1, 0); in.car_a = 2; in.leak_a = 0; F(600, 0, 1, 0, 0, 1, 0); F(300, 0, 1, 0, 0, 0, 0);
    /* 고장과 차 뽑힘이 같은 주기: 세지 않고 모두 지운다 */
    a_on(); in.leak_a = 1; in.car_a = 0; F(1, 0, 0, 0, 0, 1, 0);
    /* 181 */
    a_on(); in.leak_a = 1; F(1, 0, 1, 0, 1, 1, 0); in.leak_a = 0; BTN(stop_btn_a, F(3, 0, 1, 0, 1, 1, 0)); F(597, 0, 1, 0, 1, 1, 0); F(1, ON);
    in.leak_a = 1; F(1, 0, 1, 0, 1, 1, 0); in.leak_a = 0; TAP(2, F(1, 0, 1, 0, 1, 1, 0)); TAP(1, F(1, 0, 1, 0, 0, 1, 0)); F(598, 0, 1, 0, 0, 1, 0); F(50, 0, 1, 0, 0, 0, 0);
    /* 고장이 난 주기에 댄 카드도 같다 */
    a_on(); in.leak_a = 1; TAP(1, F(1, 0, 1, 0, 0, 1, 0)); in.leak_a = 0;
    /* 고장 중 인증하지 않고, 대기 카드는 남아 고장 뒤에 쓸 수 있다 */
    TAP(3, F(1, 0, 1, 0, 0, 1, 0)); BTN(start_btn_a, F(599, 0, 1, 0, 0, 1, 0)); F(1, 0, 1, 0, 0, 0, 0); BTN(start_btn_a, F(1, 200, 2, 1, 3, 0, 0));
    /* 182 */
    a_on(); in.temp_a_dc = 950; F(10, 0, 1, 0, 1, 2, 0); in.temp_a_dc = 850; F(600, 0, 1, 0, 1, 2, 0); F(3, 100, 2, 1, 1, 0, 0);
    /* 183 */
    base(); in.temp_a_dc = 850; TAP(1, F(1, 0, 1, 0, 0, 0, 0)); BTN(start_btn_a, F(3, 100, 2, 1, 1, 0, 0)); in.temp_a_dc = 740; F(1, 101, 2, 1, 1, 0, 0);
    /* 184 */
    a_on(); in.temp_a_dc = 950; F(2, 0, 1, 0, 1, 2, 0); in.leak_a = 1; F(2, 0, 1, 0, 1, 1, 0); in.leak_a = 0; F(2, 0, 1, 0, 1, 1, 0); in.temp_a_dc = 250; F(600, 0, 1, 0, 1, 1, 0);
    /* 185 */
    a_on(); leak(1, 1); F(1, ON); leak(1, 1); F(1, ON); in.car_a = 0; F(1, 0, 0, 0, 0, 0, 0); in.car_a = 2; F(1, 0, 1, 0, 0, 0, 0);
    TAP(1, F(1, 0, 1, 0, 0, 0, 0)); BTN(start_btn_a, F(1, ON)); leak(1, 1); F(1, ON);
    /* 카드 해제로는 횟수를 지우지 않는다 */
    leak(1, 1); F(1, ON); TAP(1, F(1, 0, 1, 0, 0, 0, 0)); F(1, 0, 1, 0, 0, 0, 0); TAP(1, F(1, 0, 1, 0, 0, 0, 0)); BTN(start_btn_a, F(1, ON)); in.leak_a = 1; F(1, 0, 1, 0, 1, 1, 1);
    /* 186 */
    a_on(); third(); in.car_a = 0; F(3, 0, 0, 0, 0, 1, 1); in.car_a = 2; F(700, 0, 1, 0, 0, 1, 1); BTN(reset_btn, F(3, 0, 1, 0, 0, 0, 0));
    /* 187 */
    base(); for (int k = 0; k < 4; k++) { leak(3, 0); F(3, 0, 1, 0, 0, 0, 0); }
    /* 188 */
    a_on(); in.leak_a = 1; F(1, 0, 1, 0, 1, 1, 0); in.leak_a = 0; in.home_load_da = 250; F(600, 0, 1, 0, 1, 1, 0); F(2, 0, 4, 0, 1, 0, 0);
    BTN(stop_btn_a, F(2, 0, 4, 0, 1, 0, 0)); TAP(1, F(2, 0, 1, 0, 0, 0, 0)); in.home_load_da = 0; F(200, 0, 1, 0, 0, 0, 0);
    /* 189, 195 */
    a_on(); in.car_a = 3; F(2, 0, 3, 1, 1, 0, 0); in.leak_a = 1; F(1, 0, 3, 0, 1, 1, 0); in.leak_a = 0; F(600, 0, 3, 0, 1, 1, 0); F(3, 0, 3, 0, 1, 0, 0);
    a_on(); in.leak_a = 1; F(2, 0, 1, 0, 1, 1, 0); in.car_a = 3; F(2, 0, 3, 0, 1, 1, 0); in.leak_a = 0; F(600, 0, 3, 0, 1, 1, 0); F(3, 0, 3, 0, 1, 0, 0);
    /* 차가 없을 때의 고장, 전원이 들어올 때의 고장. 이미 눌린 리셋은 누름이 아니다 */
    reset(); in.leak_a = 1; F(2, 0, 0, 0, 0, 1, 0); in.reset_btn = 1; boot(); F(2, 0, 0, 0, 0, 1, 0);
    /* 대기 중 고장: 풀려 있으므로 정지로 취소된다. 아니면 고장이 끝난 때부터 60초를 다시 잰다 */
    base(); in.car_a = 1; TAP(1, F(1, 0, 1, 0, 0, 0, 0)); BTN(start_btn_a, F(1, 0, 4, 0, 1, 0, 0)); F(500, 0, 4, 0, 1, 0, 0);
    leak(1, 1); F(601, 0, 4, 0, 1, 0, 0); F(1, 0, 1, 0, 0, 0, 0);
    base(); in.home_load_da = 250; TAP(1, F(1, 0, 1, 0, 0, 0, 0)); BTN(start_btn_a, F(1, 0, 4, 0, 1, 0, 0));
    in.leak_a = 1; F(1, 0, 1, 0, 1, 1, 0); BTN(stop_btn_a, F(1, 0, 1, 0, 0, 1, 0)); in.leak_a = 0; in.home_load_da = 0; F(600, 0, 1, 0, 0, 1, 0); F(5, 0, 1, 0, 0, 0, 0);
}

/* bugs/6.md 1번과 S10: 차를 뽑으면 인증과 잠금이 끝나고, 카드를 한 번 대고 시작을 누르면 된다 */
static void pulled(void) { a_on(); in.car_a = 0; F(3, 0, 0, 0, 0, 0, 0); in.car_a = 2; F(3, 0, 1, 0, 0, 0, 0); }
static void bug_replug(void)
{
    a_on(); leak(5, 1); F(3, ON); leak(5, 1); F(3, ON);
    in.car_a = 0; F(3, 0, 0, 0, 0, 0, 0); in.car_a = 2; F(3, 0, 1, 0, 0, 0, 0);
    TAP(1, F(2, 0, 1, 0, 0, 0, 0)); F(3, 0, 1, 0, 0, 0, 0); BTN(start_btn_a, F(3, ON)); leak(5, 1); F(3, ON);
    leak(5, 1); F(3, ON); in.leak_a = 1; F(1, 0, 1, 0, 1, 1, 1);
    /* 댄 주기에 누름 */
    pulled(); TAP(1, BTN(start_btn_a, F(1, ON)));
    /* 196: 뽑은 바로 그 주기, 또는 그 뒤에 댄 카드는 대기 카드이다 */
    a_on(); in.car_a = 0; TAP(1, F(1, 0, 0, 0, 0, 0, 0)); in.car_a = 2; F(1, 0, 1, 0, 0, 0, 0); BTN(start_btn_a, F(1, ON));
    a_on(); in.car_a = 0; F(1, 0, 0, 0, 0, 0, 0); TAP(1, F(3, 0, 0, 0, 0, 0, 0)); in.car_a = 2; F(1, 0, 1, 0, 0, 0, 0); BTN(start_btn_a, F(1, ON));
    /* 197, 10분 */
    pulled(); TAP(3, F(1, 0, 1, 0, 0, 0, 0)); BTN(start_btn_a, F(1, 200, 2, 1, 3, 0, 0));
    pulled(); TAP(1, F(6001, 0, 1, 0, 0, 0, 0)); BTN(start_btn_a, F(3, 0, 1, 0, 0, 0, 0));
    /* 보통 카드이므로 다른 커넥터에도 쓸 수 있다 */
    pulled(); in.car_b = 2; TAP(1, F2(1, W(0, 1, 0, 0, 0, 0), W(0, 1, 0, 0, 0, 0))); BTN(start_btn_b, F2(3, W(0, 1, 0, 0, 0, 0), W(200, 2, 1, 1, 0, 0)));
}

/* ---- 태양광 (ex 198~220) ---- */

#define SUN(v) (in.solar_spare_da = (v))
static void sun_base(int spare) { base(); in.solar_on_a = 1; SUN(spare); }
static void press_a(int offer, int lamp) { TAP(1, K(1, 0, 1, 0, 0)); BTN(start_btn_a, K(1, offer, lamp, offer > 0, 1)); }
static void sun_on(int spare, int offer) { sun_base(spare); press_a(offer, 2); }  /* 198: sun_on(100, 100) */
static void up(int line, int from, int to) { for (int a = from; a <= to; a++) check5(line, 1, (want_t){a, 2, 1, 1}, (want_t){0, 0, 0, 0}); }
#define UP(from, to) up(__LINE__, from, to)

static void solar_one(void)
{
    /* 198, 199 */
    sun_on(100, 100); K(700, 100, 2, 1, 1);
    sun_base(59); K(700, 0, 1, 0, 0); press_a(0, 4); K(700, 0, 4, 0, 1); SUN(60); K(599, 0, 4, 0, 1); SUN(59); K(1, 0, 4, 0, 1); SUN(60); K(600, 0, 4, 0, 1); K(3, 60, 2, 1, 1);
    /* 200 */
    sun_on(100, 100); SUN(130); UP(101, 130); K(5, 130, 2, 1, 1); SUN(80); K(3, 80, 2, 1, 1);
    /* 201, 206. 정지와 남의 카드는 듣지 않는다 */
    sun_on(100, 100); SUN(59); K(6000, 60, 2, 1, 1); K(5, 0, 4, 1, 1); BTN(stop_btn_a, K(1, 0, 4, 1, 1)); SUN(100); K(600, 0, 4, 1, 1); K(5, 100, 2, 1, 1);
    SUN(59); K(3, 0, 4, 1, 1); in.solar_on_a = 0; K(2, 200, 2, 1, 1);
    /* 202, 203: 해가 다시 나도, 껐다 켜도 보탠 시간은 이어 센다 */
    sun_on(100, 100); SUN(59); K(3000, 60, 2, 1, 1); SUN(100); UP(61, 100); K(10, 100, 2, 1, 1); SUN(59); K(3000, 60, 2, 1, 1); K(1, 0, 4, 1, 1);
    sun_on(100, 100); SUN(0); K(3000, 60, 2, 1, 1); SUN(100); UP(61, 100); K(72000, 100, 2, 1, 1); in.solar_on_a = 0; UP(101, 200);
    in.solar_on_a = 1; SUN(59); K(3000, 60, 2, 1, 1); K(1, 0, 4, 1, 1);
    TAP(1, K(1, 0, 1, 0, 0)); K(1, 0, 1, 0, 0); SUN(100); press_a(100, 2); SUN(59); K(6000, 60, 2, 1, 1); K(1, 0, 4, 1, 1);
    /* 쉬는 중 시작을 누르면 취소, 다시 누르면 새 요청으로 바로 */
    SUN(100); K(5, 0, 4, 1, 1); BTN(start_btn_a, K(1, 0, 4, 1, 1)); K(700, 0, 4, 1, 1); BTN(start_btn_a, K(1, 100, 2, 1, 1)); SUN(0); K(6000, 60, 2, 1, 1); K(1, 0, 4, 1, 1);
    /* 204, 205 */
    sun_base(200); in.home_load_da = 200; press_a(100, 2); K(5, 100, 2, 1, 1);
    sun_on(100, 100); SUN(59); K(50, 60, 2, 1, 1); in.home_load_da = 250; K(20, 0, 4, 1, 1); in.home_load_da = 0; K(700, 0, 4, 1, 1); SUN(60); K(600, 0, 4, 1, 1); K(1, 60, 2, 1, 1);
    /* 집 여유로 쉬는 동안에도 태양광의 60초는 흐른다 */
    sun_on(100, 100); K(700, 100, 2, 1, 1); in.home_load_da = 250; K(20, 0, 4, 1, 1); in.home_load_da = 0; K(100, 0, 4, 1, 1); K(1, 100, 2, 1, 1);
    /* 207 */
    a_on(); SUN(0); in.solar_on_a = 7; K(6000, 60, 2, 1, 1); K(1, 0, 4, 1, 1);
    /* 208 */
    static const int bad[] = {-1, 501, INT32_MIN, INT32_MAX};
    for (int k = 0; k < 4; k++) { sun_on(100, 100); SUN(bad[k]); K(6000, 60, 2, 1, 1); K(1, 0, 4, 1, 1); }
    sun_on(500, 200);
    /* 209 */
    sun_on(100, 100); SUN(0); K(6000, 60, 2, 1, 1);
    for (int k = 0; k < 4; k++) { SUN(0); K(5, 0, 4, 1, 1); SUN(100); K(600, 0, 4, 1, 1); K(5, 100, 2, 1, 1); }
    /* 210 */
    sun_base(100); in.temp_a_dc = 850; press_a(60, 2); sun_base(160); in.temp_a_dc = 850; press_a(80, 2);
    /* 211 */
    ex151(); in.solar_on_a = 1; SUN(200); K(700, 0, 4, 0, 1); SUN(0); in.clock_min = 1380; K(7000, 200, 2, 1, 1); in.clock_min = 420; SUN(200); K(700, 0, 4, 1, 1);
    /* 대기에서 준비됨: 태양광이 있으면 바로, 없으면 쉼 */
    sun_base(100); in.car_a = 1; press_a(0, 4); in.car_a = 2; K(1, 100, 2, 1, 1);
    /* 고장 뒤: 60초 동안 충분했으면 끝난 주기에 바로. 모자라면 보탬이 남아도 쉰다 */
    sun_on(100, 100); leak(1, 1); F(2, 100, 2, 1, 1, 0, 0); SUN(0); F(10, 60, 2, 1, 1, 0, 0); leak(1, 1); F(50, 0, 4, 0, 1, 0, 0);
    SUN(100); F(600, 0, 4, 0, 1, 0, 0); F(1, 100, 2, 1, 1, 0, 0); SUN(0); F(5990, 60, 2, 1, 1, 0, 0); F(1, 0, 4, 1, 1, 0, 0);
}

/* A 혼자 충전 중(da)인 데 B가 꽂힌 상태. sb는 B의 태양광 모드 */
static void sun_two(int spare, int da, int sb)
{
    sun_on(spare, da); in.car_b = 2; in.solar_on_b = sb; TAP(2, K2(1, da, 2, 1, 1, 0, 1, 0, 0));
}
static void sun_both(void)  /* 212 */
{
    sun_two(200, 200, 1); BTN(start_btn_b, K2(10, 100, 2, 1, 1, 0, 4, 0, 2)); K2(3, 100, 2, 1, 1, 100, 2, 1, 2);
}
static void solar_two(void)
{
    /* 212, 213 */
    sun_both(); SUN(100); K2(6000, 60, 2, 1, 1, 60, 2, 1, 2);
#define B_RESTS(a) K2(1, a, 2, 1, 1, 0, 4, 1, 2)
    if (!swapped) {  /* 가릴 수 없으면 B가 쉰다 */
        for (int a = 61; a <= 100; a++) B_RESTS(a);
        B_RESTS(100); SUN(200); for (int a = 101; a <= 200; a++) B_RESTS(a);
        K2(500, 200, 2, 1, 1, 0, 4, 1, 2); K2(10, 100, 2, 1, 1, 0, 4, 1, 2); K2(5, 100, 2, 1, 1, 100, 2, 1, 2);
        SUN(119); B_RESTS(101);  /* 둘 다 다 썼으므로 바로 */
    }
    /* 한쪽만 다 썼으면 그쪽이 쉰다 */
    sun_on(100, 100); SUN(0); K(3000, 60, 2, 1, 1); SUN(200); UP(61, 200); in.car_b = 2; in.solar_on_b = 1; TAP(2, K2(1, 200, 2, 1, 1, 0, 1, 0, 0));
    BTN(start_btn_b, K2(10, 100, 2, 1, 1, 0, 4, 0, 2)); K2(1, 100, 2, 1, 1, 100, 2, 1, 2); SUN(119); K2(3000, 60, 2, 1, 1, 60, 2, 1, 2); K2(1, 0, 4, 1, 1, 61, 2, 1, 2);
    /* 214, 215 */
    sun_two(80, 80, 0); BTN(start_btn_b, K2(5, 80, 2, 1, 1, 80, 2, 1, 2)); SUN(0); K2(6000, 60, 2, 1, 1, 60, 2, 1, 2);
    for (int b = 61; b <= 200; b++) K2(1, 0, 4, 1, 1, b, 2, 1, 2);
    SUN(100); K2(600, 0, 4, 1, 1, 200, 2, 1, 2); K2(10, 0, 4, 1, 1, 100, 2, 1, 2); K2(3, 100, 2, 1, 1, 100, 2, 1, 2);
    /* 216 */
    sun_two(100, 100, 1); BTN(start_btn_b, K2(1200, 100, 2, 1, 1, 0, 4, 0, 2)); TAP(1, K2(3, 0, 1, 0, 0, 100, 2, 1, 2));
    /* 218 */
    sun_two(200, 200, 1); in.home_load_da = 200; BTN(start_btn_b, K2(10, 50, 2, 1, 1, 0, 4, 0, 2)); K2(3, 50, 2, 1, 1, 50, 2, 1, 2);
    SUN(100); K2(7000, 50, 2, 1, 1, 50, 2, 1, 2); SUN(99); K2(6000, 50, 2, 1, 1, 50, 2, 1, 2);
    if (!swapped) { for (int a = 51; a <= 99; a++) B_RESTS(a); B_RESTS(99); }
    /* 집 여유가 홀수(101)이면 두 대분은 100이므로 남는 전류 100은 모자란 것이 아니다 */
    sun_both(); in.home_load_da = 199; SUN(100); K2(6100, 50, 2, 1, 1, 50, 2, 1, 2);
    /* 219. 함께 재개하면 A 먼저, B는 10초 뒤 (J1) */
    sun_both(); SUN(0); K2(6000, 60, 2, 1, 1, 60, 2, 1, 2); K2(5, 0, 4, 1, 1, 0, 4, 1, 2);
    if (!swapped) { SUN(200); K2(600, 0, 4, 1, 1, 0, 4, 1, 2); K2(100, 200, 2, 1, 1, 0, 4, 1, 2); K2(10, 100, 2, 1, 1, 0, 4, 1, 2); K2(1, 100, 2, 1, 1, 100, 2, 1, 2); }
    /* 합류를 기다리는 중 모자라지면 나중 차가 쉬고 앞차는 남는 만큼 받는다 */
    sun_two(200, 200, 1); BTN(start_btn_b, K2(3, 100, 2, 1, 1, 0, 4, 0, 2)); SUN(119); K2(1, 101, 2, 1, 1, 0, 4, 0, 2); SUN(120);
    for (int a = 102; a <= 120; a++) K2(1, a, 2, 1, 1, 0, 4, 0, 2);
    K2(581, 120, 2, 1, 1, 0, 4, 0, 2); K2(10, 60, 2, 1, 1, 0, 4, 0, 2); K2(1, 60, 2, 1, 1, 60, 2, 1, 2);
    /* 220 */
    ex151(); night_on(); in.clock_min = 120; in.solar_on_a = 1; in.solar_on_b = 1; in.car_b = 2; SUN(80); TAP(2, K2(1, 200, 2, 1, 1, 0, 1, 0, 0));
    BTN(start_btn_b, K2(10, 80, 2, 1, 1, 0, 4, 0, 2)); K2(3, 80, 2, 1, 1, 80, 2, 1, 2);
}
/* bugs/7.md 1번: 태양광 요청이 한 번도 충전하지 못한 채 24시간이 되면 카드가 끝난다 */
static void noon_wait(int solar) { base(); in.solar_on_a = solar; in.home_load_da = solar ? 0 : 250; in.clock_min = 720; TAP(3, K(1, 0, 1, 0, 0)); BTN(start_btn_a, K(1, 0, 4, 0, 3)); }
static void clock_to(int line, int from, int to, want_t a)
{
    for (int m = from; ; m = (m + 1) % 1440) { in.clock_min = m; check5(line, 2, a, (want_t){0, 0, 0, 0}); if (m == to) return; }
}
static void bug_solar_day(void)
{
    const want_t wait3 = {0, 4, 0, 3};
    noon_wait(1); clock_to(__LINE__, 720, 719, wait3); in.clock_min = 720; K(20, 0, 1, 0, 0); SUN(200); K(1300, 0, 1, 0, 0);
    BTN(start_btn_a, K(3, 0, 1, 0, 0)); TAP(3, K(1, 0, 1, 0, 0)); BTN(start_btn_a, K(3, 200, 2, 1, 3));
    /* 시각이 건너뛰어도, 끝나기 직전에 해가 나면 충전하고 그 뒤에는 끝나지 않는다 */
    noon_wait(1); in.clock_min = 719; K(700, 0, 4, 0, 3); SUN(100); K(600, 0, 4, 0, 3); K(5, 100, 2, 1, 3); in.clock_min = 720; K(5, 100, 2, 1, 3);
    noon_wait(1); in.clock_min = 700; K(3, 0, 4, 0, 3); in.clock_min = -1; K(3, 0, 4, 0, 3); in.clock_min = 740; K(3, 0, 1, 0, 0);
    /* 끝난 주기에 댄 카드는 새 카드이다. 끝난 뒤 다시 걸면 새로 24시간 */
    noon_wait(1); in.clock_min = 719; K(1, 0, 4, 0, 3); in.clock_min = 720; TAP(3, K(1, 0, 1, 0, 0)); BTN(start_btn_a, K(1, 0, 4, 0, 3)); in.clock_min = 719; K(5, 0, 4, 0, 3); in.clock_min = 720; K(1, 0, 1, 0, 0);
    /* 한 번이라도 충전한 차(S5)와 보통 차, 예약을 기다리는 차는 그대로 */
    sun_on(100, 100); SUN(0); K(6000, 60, 2, 1, 1); clock_to(__LINE__, 0, 1439, (want_t){0, 4, 1, 1}); clock_to(__LINE__, 0, 5, (want_t){0, 4, 1, 1}); SUN(100); K(600, 0, 4, 1, 1); K(1, 100, 2, 1, 1);
    noon_wait(0); clock_to(__LINE__, 720, 719, wait3); clock_to(__LINE__, 720, 900, wait3); in.home_load_da = 0; K(100, 0, 4, 0, 3); K(1, 200, 2, 1, 3);
    ex151(); in.solar_on_a = 1; in.sched_start_a_min = 700; in.sched_end_a_min = 710; in.car_a = 1; clock_to(__LINE__, 720, 719, (want_t){0, 4, 0, 1}); clock_to(__LINE__, 720, 800, (want_t){0, 4, 0, 1});
    /* 낮을 여러 번 보낸 예약을 끄면 그때부터 24시간 */
    in.car_a = 2; in.sched_on_a = 0; K(5, 0, 4, 0, 1); in.clock_min = 799; K(5, 0, 4, 0, 1); in.clock_min = 800; K(5, 0, 1, 0, 0);
}

/* bugs/7.md 2번: 집 여유가 12A 미만이면 해가 충분한 태양광 차 B가 다 받고 보통 차 A는 쉰다 */
static void tight(void) { base(); in.home_limit_da = 400; in.home_load_da = 300; in.car_b = 2; in.solar_on_b = 1; SUN(300); K2(1, 0, 1, 0, 0, 0, 1, 0, 0); }
#define SUN_FIRST(n, b) K2(n, 0, 4, 1, 1, b, 2, 1, 2)
static void tight_on(void)
{
    tight(); TAP(1, K2(1, 0, 1, 0, 0, 0, 1, 0, 0)); BTN(start_btn_a, K2(5, 100, 2, 1, 1, 0, 1, 0, 0));
    TAP(2, K2(1, 100, 2, 1, 1, 0, 1, 0, 0)); BTN(start_btn_b, SUN_FIRST(700, 100));
}
static void bug_solar_first(void)
{
    tight_on(); SUN(100); SUN_FIRST(5, 100); SUN(80); SUN_FIRST(5, 80); SUN(300);
    for (int b = 81; b <= 100; b++) SUN_FIRST(1, b);
    TAP(2, K2(3, 100, 2, 1, 1, 0, 1, 0, 0));  /* B가 끝나면 A가 바로 */
    /* B가 먼저 있던 때 */
    tight(); TAP(2, K2(1, 0, 1, 0, 0, 0, 1, 0, 0)); BTN(start_btn_b, K2(5, 0, 1, 0, 0, 100, 2, 1, 2));
    TAP(1, K2(1, 0, 1, 0, 0, 100, 2, 1, 2)); BTN(start_btn_a, K2(1500, 0, 4, 0, 1, 100, 2, 1, 2));
    /* 여유가 12A 이상으로 10초 이어지면 전처럼 함께. 잠깐이면 아니다. 다시 모자라면 그 주기에 A가 쉰다 */
    in.home_load_da = 280; for (int b = 101; b <= 120; b++) K2(1, 0, 4, 0, 1, b, 2, 1, 2);
    in.home_load_da = 281; K2(3, 0, 4, 0, 1, 119, 2, 1, 2); in.home_load_da = 280; K2(100, 0, 4, 0, 1, 120, 2, 1, 2);
    K2(10, 0, 4, 0, 1, 60, 2, 1, 2); K2(5, 60, 2, 1, 1, 60, 2, 1, 2);
    in.home_load_da = 281; SUN_FIRST(1, 61);
    /* 쉰 것은 1시간 안의 세 번째 쉼에 세지 않는다 */
    for (int k = 0; k < 4; k++) {
        ctrl_out_t o; in.home_load_da = 200; for (int i = 0; i < 300; i++) step(&in, &o);
        K2(3, 100, 2, 1, 1, 100, 2, 1, 2); in.home_load_da = 300; SUN_FIRST(20, 100);
    }
    /* 구름: 1분까지는 A가 돌아오지 않고, 넘으면 전처럼 반씩. 해가 나면 다시 B가 다 받는다 */
    tight_on(); SUN(0); SUN_FIRST(600, 60); SUN(300); for (int b = 61; b <= 100; b++) SUN_FIRST(1, b);
    SUN(0); SUN_FIRST(600, 60); K2(10, 0, 4, 1, 1, 50, 2, 1, 2); K2(300, 50, 2, 1, 1, 50, 2, 1, 2); SUN(300); SUN_FIRST(1, 51);
    /* 집 여유가 6A도 안 되었다가 돌아오면 B만 */
    tight_on(); in.home_load_da = 350; K2(20, 0, 4, 1, 1, 0, 4, 1, 2); in.home_load_da = 300; K2(100, 0, 4, 1, 1, 0, 4, 1, 2); SUN_FIRST(300, 100);
    /* 둘을 같은 주기에 눌러도 B가 바로 */
    tight(); TAP(1, K2(1, 0, 1, 0, 0, 0, 1, 0, 0)); BTN(start_btn_a, BTN(start_btn_b, K2(400, 0, 4, 0, 1, 100, 2, 1, 1)));
    /* 다 찬 뒤 다시 거는 B는 전처럼 10분을 양보한다 */
    tight_on(); in.car_b = 3; K2(5, 100, 2, 1, 1, 0, 3, 1, 2); in.car_b = 2; K2(5, 100, 2, 1, 1, 0, 4, 1, 2); BTN(start_btn_b, K2(6000, 100, 2, 1, 1, 0, 4, 1, 2)); SUN_FIRST(5, 100);
    /* 예약 시간 안인 A는 쉬게 하지 않고 전처럼 반씩 */
    tight(); sched_a(); in.clock_min = 120; TAP(1, K2(3, 100, 2, 1, 1, 0, 1, 0, 0)); TAP(2, K2(1, 100, 2, 1, 1, 0, 1, 0, 0));
    BTN(start_btn_b, K2(10, 50, 2, 1, 1, 0, 4, 0, 2)); K2(500, 50, 2, 1, 1, 50, 2, 1, 2);
}
static void solar_order(void)  /* 맞바꾸지 않는다. 217 */
{
    sun_base(100); in.car_b = 2; in.solar_on_b = 1; TAP(1, K2(1, 0, 1, 0, 0, 0, 1, 0, 0)); BTN(start_btn_a, BTN(start_btn_b, K2(700, 100, 2, 1, 1, 0, 4, 0, 1)));
    /* 두 대분이 있으면 D1대로 30초 뒤 */
    sun_base(200); in.car_b = 2; in.solar_on_b = 1; TAP(1, K2(1, 0, 1, 0, 0, 0, 1, 0, 0));
    BTN(start_btn_a, BTN(start_btn_b, K2(300, 200, 2, 1, 1, 0, 4, 0, 1))); K2(10, 100, 2, 1, 1, 0, 4, 0, 1); K2(1, 100, 2, 1, 1, 100, 2, 1, 1);
}

/* 무작위: 상한, 보탬 10분, 두 대의 전류를 출력만 보고 따로 계산해 확인한다 */
static void invariants_solar(void)
{
    ctrl_out_t o, p = {0};
    long both = 0, boosted = 0, spent = 0;
    int boost[2] = {0, 0};  /* 요청이 바뀌는 것을 출력으로 알 수 있도록 누름과 카드 때 0으로 한다(느슨한 쪽) */
    srand(5); reset(); in.home_limit_da = 300; SUN(200);
    for (long i = 0; i < 4000000; i++) {
        if (rand() % 20000 == 0) in.car_a = rand() % 4; else if (rand() % 500 == 0) in.car_a = 2;
        if (rand() % 20000 == 0) in.car_b = rand() % 4; else if (rand() % 500 == 0) in.car_b = 2;
        in.start_btn_a = rand() % 6000 == 0; in.start_btn_b = rand() % 6000 == 0;
        in.card_id = rand() % 6000 ? 0 : 1 + rand() % 3;
        if (rand() % 15000 == 0) in.solar_on_a = rand() % 4 != 0;
        if (rand() % 15000 == 0) in.solar_on_b = rand() % 4 != 0;
        if (rand() % 2000 == 0) SUN(rand() % 3 ? rand() % 250 : rand() % 60);
        if (rand() % 8000 == 0) in.home_load_da = rand() % 4 ? rand() % 120 : rand() % 270;
        step(&in, &o); checks++;
        const int room = 300 - in.home_load_da, two = o.relay_a && o.relay_b;
        const int sa = o.relay_a && in.solar_on_a, sb = o.relay_b && in.solar_on_b;
        const int pair = room >= 120 ? 120 : room / 2 * 2;
        const int need = sa && sb ? pair : 60, lacking = in.solar_spare_da < need;
        const int sum = o.offer_a_da * sa + o.offer_b_da * sb;
        if (in.start_btn_a || in.card_id) boost[0] = 0;
        if (in.start_btn_b || in.card_id) boost[1] = 0;
        int ok = !two || o.offer_a_da == o.offer_b_da;
        ok = ok && o.offer_a_da + o.offer_b_da <= (o.relay_a || o.relay_b ? room : 0);
        if (sa || sb) ok = ok && (lacking ? sum <= 60 * (sa + sb) : sum <= in.solar_spare_da);
        if (sa && !p.relay_a) ok = ok && in.solar_spare_da >= 60;
        if (sb && !p.relay_b) ok = ok && in.solar_spare_da >= 60;
        if (two && sa != sb && room < 120) ok = ok && in.solar_spare_da < 60;  /* bugs/7.md 2번 */
        if (sa && sb && !(p.relay_a && p.relay_b)) ok = ok && !lacking;
        if (sa && lacking) { ok = ok && ++boost[0] <= 6000; boosted++; }
        if (sb && lacking) { ok = ok && ++boost[1] <= 6000; boosted++; }
        spent += boost[0] == 6000 || boost[1] == 6000;
        both += sa && sb;
        p = o;
        if (!ok) { printf("FAIL invariant_solar at %ld (swap %d)\n", i, swapped); fails++; return; }
    }
    if (both < 1000 || boosted < 1000 || spent < 1) { printf("FAIL: random solar rarely exercised\n"); fails++; }
}

/* 예약과 고장 */
static void fault_sched(void)
{
    /* 191 */
#define NIGHT_THIRD() do { ex151(); night_on(); in.clock_min = 120; F(1, ON); third(); F(700, 0, 1, 0, 1, 1, 1); } while (0)
#define OVER_NIGHT() do { NIGHT_THIRD(); in.clock_min = 420; F(3, 0, 1, 0, 1, 1, 1); in.clock_min = 1380; F(3, 0, 1, 0, 1, 1, 1); in.clock_min = 1410; } while (0)
    NIGHT_THIRD(); in.clock_min = 180; BTN(reset_btn, F(3, ON));
    /* 192 */
    OVER_NIGHT(); BTN(reset_btn, F(50, 0, 1, 0, 1, 0, 0)); TAP(1, F(1, 0, 1, 0, 0, 0, 0));
    OVER_NIGHT(); BTN(reset_btn, F(50, 0, 1, 0, 1, 0, 0)); BTN(start_btn_a, F(3, ON));
    /* 193 */
    NIGHT_THIRD(); in.clock_min = 720; BTN(reset_btn, F(3, 0, 4, 0, 1, 0, 0)); in.clock_min = 1380; F(3, ON);
    /* 194 */
    OVER_NIGHT(); BTN(reset_btn, F(5, 0, 1, 0, 1, 0, 0)); in.clock_min = 420; F(3, 0, 4, 0, 1, 0, 0); in.clock_min = 1380; F(3, ON);
    /* 시작 시각과 리셋이 같은 주기이면 저절로. 시각 불명이 끼어도 시작 시각이 지난 것이다 */
    NIGHT_THIRD(); in.clock_min = 1379; F(1, 0, 1, 0, 1, 1, 1); in.clock_min = 1380; BTN(reset_btn, F(1, ON));
    NIGHT_THIRD(); in.clock_min = 1379; F(1, 0, 1, 0, 1, 1, 1); in.clock_min = -1; F(1, 0, 1, 0, 1, 1, 1); in.clock_min = 1380; F(1, 0, 1, 0, 1, 1, 1); BTN(reset_btn, F(5, 0, 1, 0, 1, 0, 0));
    /* 리셋 대기 중 차를 바꿔 꽂으면 카드와 시작이 모두 필요하다. 카드만으로는 안 된다 */
    OVER_NIGHT(); in.car_a = 0; F(1, 0, 0, 0, 0, 1, 1); in.car_a = 2; F(1, 0, 1, 0, 0, 1, 1); BTN(reset_btn, F(1, 0, 1, 0, 0, 0, 0));
    TAP(2, F(5, 0, 1, 0, 0, 0, 0)); BTN(start_btn_a, F(1, 200, 2, 1, 2, 0, 0));
    /* 보통 고장은 예약 시간이 지나면 예약 대기로, 시작 시각을 넘기면 저절로 이어진다 */
    ex151(); night_on(); in.leak_a = 1; F(1, 0, 1, 0, 1, 1, 0); in.clock_min = 420; in.leak_a = 0; F(600, 0, 1, 0, 1, 1, 0); F(1, 0, 4, 0, 1, 0, 0); in.clock_min = 1380; F(1, ON);
    ex151(); in.leak_a = 1; F(1, 0, 1, 0, 1, 1, 0); in.leak_a = 0; in.clock_min = 1380; F(600, 0, 1, 0, 1, 1, 0); F(1, ON);
    /* 고장 중 카드로 멈춘 예약 충전도 끝 시각에 되살아난다 */
    ex151(); night_on(); in.leak_a = 1; F(1, 0, 1, 0, 1, 1, 0); in.leak_a = 0; TAP(1, F(1, 0, 1, 0, 0, 1, 0)); F(599, 0, 1, 0, 0, 1, 0); F(5, 0, 1, 0, 0, 0, 0);
    in.clock_min = 420; F(2, 0, 4, 0, 1, 0, 0); in.clock_min = 1380; F(1, ON);
    /* 고장 중 정지로 건너뛴 예약은 고장 중에 예약을 꺼도 되살아나지 않는다 */
    ex151(); in.leak_a = 1; F(1, 0, 1, 0, 1, 1, 0); BTN(stop_btn_a, F(1, 0, 1, 0, 1, 1, 0)); F(1, 0, 1, 0, 1, 1, 0); in.sched_on_a = 0; F(1, 0, 1, 0, 0, 1, 0); in.leak_a = 0; F(600, 0, 1, 0, 0, 1, 0); F(5, 0, 1, 0, 0, 0, 0);
    /* 정지하지 않았으면 고장이 끝난 뒤 바로 시작 */
    ex151(); in.leak_a = 1; F(1, 0, 1, 0, 1, 1, 0); in.sched_on_a = 0; F(1, 0, 1, 0, 1, 1, 0); in.leak_a = 0; F(600, 0, 1, 0, 1, 1, 0); F(1, ON);
}

/* 원인, 횟수, 온도까지 섞은 무작위: 고장이면 끊고 풀림, 셋째 고장이면 리셋까지 유지, 전류 규칙 */
static void invariants_fault(void)
{
    static const int temps[] = {250, 749, 750, 800, 801, 850, 900, 901, -401};
    ctrl_out_t o, p = {0};
    long resets = 0, both = 0, hot = 0;
    int count[2] = {0, 0}, prev_btn = 1, clear[2] = {0, 0};
    srand(4); reset(); in.home_limit_da = 300;
    for (long i = 0; i < 6000000; i++) {
        if (rand() % 20000 == 0) in.car_a = rand() % 4;
        else if (rand() % 500 == 0) in.car_a = 2;
        if (rand() % 20000 == 0) in.car_b = rand() % 4;
        else if (rand() % 500 == 0) in.car_b = 2;
        in.start_btn_a = rand() % 300 == 0; in.start_btn_b = rand() % 300 == 0;
        in.stop_btn_a = rand() % 2000 == 0; in.stop_btn_b = rand() % 2000 == 0;
        in.card_id = rand() % 3000 ? 0 : 1 + rand() % 3;
        in.leak_a = rand() % 3000 == 0; in.leak_b = rand() % 3000 == 0;
        if (rand() % 1000 == 0) in.temp_a_dc = temps[rand() % (rand() % 4 ? 7 : 9)];
        if (rand() % 1000 == 0) in.temp_b_dc = temps[rand() % (rand() % 4 ? 7 : 9)];
        if (rand() % 1000 == 0) in.home_load_da = rand() % 270;
        in.reset_btn = rand() % 1000 == 0;
        if (in.reset_btn) in.start_btn_a = in.start_btn_b = 0;  /* 정비 충전은 따로 시험한다 */
        step(&in, &o); checks++;
        const int bad[2] = {BAD(in.leak_a, in.temp_a_dc), BAD(in.leak_b, in.temp_b_dc)};
        const int car[2] = {in.car_a, in.car_b};
        const int f[2] = {o.fault_a, o.fault_b}, pf[2] = {p.fault_a, p.fault_b};
        const int nr[2] = {o.need_reset_a, o.need_reset_b}, pnr[2] = {p.need_reset_a, p.need_reset_b};
        const int on[2] = {p.relay_a, p.relay_b};
        const int press = in.reset_btn && !prev_btn;
        int ok = o.offer_a_da + o.offer_b_da + in.home_load_da <= 300;
        for (int k = 0; k < 2; k++) {
            clear[k] = bad[k] ? 0 : clear[k] + 1;
            int want_f, want_nr = pnr[k];
            if (bad[k]) {
                want_f = 1;
                if (!pf[k] && on[k] && car[k] != 0 && ++count[k] == 3) want_nr = 1;
            } else if (!pf[k]) {
                want_f = 0;
            } else if (pnr[k]) {
                want_f = !press;
                if (press) { want_nr = 0; count[k] = 0; resets++; }
            } else {
                want_f = clear[k] <= 600;
            }
            if (car[k] == 0) count[k] = 0;
            ok = ok && (f[k] != 0) == want_f && nr[k] == want_nr;
        }
        ok = ok && (!(o.relay_a && p.relay_a) || o.offer_a_da <= p.offer_a_da + 1)
                && (!(o.relay_b && p.relay_b) || o.offer_b_da <= p.offer_b_da + 1)
                && (in.temp_a_dc <= 800 || !o.relay_a || o.offer_a_da <= 100)
                && (in.temp_b_dc <= 800 || !o.relay_b || o.offer_b_da <= 100);
        both += o.relay_a && o.relay_b; hot += o.relay_a && in.temp_a_dc > 800;
        p = o; prev_btn = in.reset_btn;
        if (!ok) { printf("FAIL invariant_fault at %ld (swap %d)\n", i, swapped); fails++; return; }
    }
    if (resets < 10 || both < 1000 || hot < 1000) { printf("FAIL: random faults rarely exercised\n"); fails++; }
}

/* A와 B의 셋째 고장을 리셋 한 번으로 함께 푼다. 함께 이어 하면 A 먼저, B는 10초 뒤 (J1) */
static void fault_both(void)
{
    ex174();
    for (int k = 0; k < 3; k++) {
        ctrl_out_t o;
        in.leak_a = in.leak_b = 1; F2(1, W(0, 1, 0, 1, 1, k == 2), W(0, 1, 0, 2, 1, k == 2)); in.leak_a = in.leak_b = 0;
        F2(600, W(0, 1, 0, 1, 1, k == 2), W(0, 1, 0, 2, 1, k == 2));
        if (k == 2) in.reset_btn = 1;
        F2(100, W(ON), W(0, 4, 0, 2, 0, 0)); F2(10, W(150, 2, 1, 1, 0, 0), W(0, 4, 0, 2, 0, 0));
        step(&in, &o); F2(2, W(150, 2, 1, 1, 0, 0), W(150, 2, 1, 2, 0, 0));
    }
}

/* ---- 우선 충전 (ex 229~256) ---- */

typedef struct { int offer, lamp, prio; } wantp_t;
static void check_p(int line, int n, wantp_t a, wantp_t b)
{
    for (int i = 0; i < n; i++) {
        ctrl_out_t o;
        step(&in, &o); checks++;
        if (o.offer_a_da != a.offer || o.lamp_a != a.lamp || o.prio_a != a.prio || o.relay_a != (a.lamp == 2)
            || o.offer_b_da != b.offer || o.lamp_b != b.lamp || o.prio_b != b.prio || o.relay_b != (b.lamp == 2)) {
            printf("FAIL line %d cycle %d (swap %d): A %d/%d/%d B %d/%d/%d\n", line, i, swapped,
                   (int)o.offer_a_da, (int)o.lamp_a, (int)o.prio_a, (int)o.offer_b_da, (int)o.lamp_b, (int)o.prio_b);
            fails++;
            return;
        }
    }
}
#define P(n, oa, la, pa, ob, lb, pb) check_p(__LINE__, n, (wantp_t){oa, la, pa}, (wantp_t){ob, lb, pb})
#define SKIP(n) do { ctrl_out_t o_; for (int k_ = 0; k_ < (n); k_++) step(&in, &o_); } while (0)
#define PRIO_A(stmt) BTN(prio_btn_a, stmt)
#define PRIO_B(stmt) BTN(prio_btn_b, stmt)

/* 둘 다 충전 중. 전류가 자리를 잡을 때까지 돌린다 */
static void pair_on(int load)
{
    base(); in.home_load_da = load; in.car_b = 2;
    TAP(1, SKIP(1)); BTN(start_btn_a, SKIP(1)); TAP(2, SKIP(1)); BTN(start_btn_b, SKIP(1)); SKIP(200);
}
/* 229 */
static void prio_on(void)
{
    pair_on(0); P(1, 150, 2, 0, 150, 2, 0);
    PRIO_A(P(1, 151, 2, 1, 75, 2, 0));
    for (int a = 152; a <= 200; a++) P(1, a, 2, 1, a < 200 ? a / 2 : 100, 2, 0);
    P(5, 200, 2, 1, 100, 2, 0);
}
static void a_waits_refill(void)  /* 106: A는 다 찬 뒤이고 B 혼자 충전 중 */
{
    pair_on(0); in.car_a = 3; SKIP(100); in.car_a = 2; SKIP(5);
    TAP(1, SKIP(1)); SKIP(1); TAP(1, SKIP(1));  /* 풀고 다시 댐 */
    P(1, 0, 1, 0, 200, 2, 0);
}
static void night_two(void)  /* A는 낮에 우선으로, B는 보통으로 함께 충전 중 */
{
    ex151(); PRIO_A(P(1, 200, 2, 1, 0, 0, 0)); in.car_b = 2; TAP(2, P(1, 200, 2, 1, 0, 1, 0));
    BTN(start_btn_b, P(3, 200, 2, 1, 100, 2, 0));
}

static void prio_two(void)
{
    prio_on();
    /* 230 */
    in.car_a = 3; P(1, 0, 3, 0, 101, 2, 0); SKIP(98); P(3, 0, 3, 0, 200, 2, 0);
    /* 231 */
    prio_on(); PRIO_A(P(1, 101, 2, 0, 101, 2, 0)); for (int a = 102; a <= 150; a++) P(1, a, 2, 0, a, 2, 0);
    P(5, 150, 2, 0, 150, 2, 0);
    /* 232 */
    prio_on(); PRIO_B(P(1, 60, 2, 0, 101, 2, 1));
    for (int b = 102; b <= 200; b++) P(1, b < 120 ? 60 : b == 200 ? 100 : b / 2, 2, 0, b, 2, 1);
    /* 233 */
    pair_on(0); in.cable_a_da = 100; SKIP(1); P(1, 100, 2, 0, 100, 2, 0);
    PRIO_A(P(1, 100, 2, 1, 101, 2, 0)); SKIP(98); P(3, 100, 2, 1, 200, 2, 0);
    /* 234 */
    prio_on(); in.temp_a_dc = 801; P(1, 100, 2, 1, 101, 2, 0); SKIP(98); P(3, 100, 2, 1, 200, 2, 0);
    in.temp_a_dc = 749; P(1, 101, 2, 1, 60, 2, 0); for (int a = 102; a <= 200; a++) P(1, a, 2, 1, a < 120 ? 60 : a == 200 ? 100 : a / 2, 2, 0);
    /* 뜨거운 A의 우선을 풀면 B의 전류에서 이어 간다 (과열 상한이 있는 쪽은 보지 않는다) */
    in.temp_a_dc = 801; P(1, 100, 2, 1, 101, 2, 0); SKIP(98); PRIO_A(P(3, 100, 2, 0, 150, 2, 0));
    /* 235 */
    pair_on(120); P(1, 90, 2, 0, 90, 2, 0); PRIO_A(P(1, 91, 2, 1, 60, 2, 0)); SKIP(28); P(50, 120, 2, 1, 60, 2, 0);
    /* 236 */
    pair_on(121); PRIO_A(P(1, 90, 2, 1, 0, 4, 0)); SKIP(88); P(50, 179, 2, 1, 0, 4, 0);
    in.home_load_da = 120; P(100, 180, 2, 1, 0, 4, 0); P(10, 120, 2, 1, 0, 4, 0); P(3, 120, 2, 1, 60, 2, 0);
    in.home_load_da = 121; P(1, 121, 2, 1, 0, 4, 0);
    /* 237 */
    pair_on(140); in.cable_a_da = 100; P(1, 80, 2, 0, 80, 2, 0); PRIO_A(P(1, 81, 2, 1, 60, 2, 0)); SKIP(18); P(200, 100, 2, 1, 60, 2, 0);
    pair_on(141); in.cable_a_da = 100; P(1, 79, 2, 0, 79, 2, 0); PRIO_A(P(1, 80, 2, 1, 0, 4, 0)); SKIP(200); P(1, 100, 2, 1, 0, 4, 0);
    /* 238 */
    a_on(); in.car_b = 2; TAP(2, SKIP(1)); PRIO_B(BTN(start_btn_b, P(1, 100, 2, 0, 0, 4, 1))); P(9, 100, 2, 0, 0, 4, 1); P(3, 100, 2, 0, 200, 2, 1);
    /* 239 */
    a_on(); in.car_b = 2; PRIO_A(TAP(2, P(1, 200, 2, 1, 0, 1, 0))); BTN(start_btn_b, P(3, 200, 2, 1, 100, 2, 0));
    /* 240 */
    a_waits_refill(); BTN(start_btn_a, P(1000, 0, 4, 0, 200, 2, 0)); PRIO_A(P(1, 0, 4, 1, 200, 2, 0)); P(4999, 0, 4, 1, 200, 2, 0);
    P(10, 0, 4, 1, 100, 2, 0); P(3, 200, 2, 1, 100, 2, 0);
    /* 좁은 집이어도 10분 동안은 옆 차가 하던 대로이고, 그 뒤 옆 차가 쉰다 */
    a_waits_refill(); in.home_load_da = 150; BTN(start_btn_a, PRIO_A(P(1, 0, 4, 1, 150, 2, 0))); P(5999, 0, 4, 1, 150, 2, 0); P(3, 150, 2, 1, 0, 4, 0);
    /* 241 */
    prio_on(); in.leak_a = 1; P(1, 0, 1, 1, 101, 2, 0); in.leak_a = 0; SKIP(599); P(1, 0, 1, 1, 200, 2, 0);
    P(10, 0, 4, 1, 100, 2, 0); P(3, 200, 2, 1, 100, 2, 0);
    /* 고장 중에도 옮겨 간다. 두 고장 중에 다시 걸 수도 있다 */
    in.leak_a = 1; P(1, 0, 1, 1, 101, 2, 0); PRIO_B(P(1, 0, 1, 0, 102, 2, 1)); PRIO_A(P(1, 0, 1, 1, 103, 2, 0));
    /* 242 */
    a_on(); in.car_b = 2; in.solar_on_b = 1; SUN(80); PRIO_A(TAP(2, P(1, 200, 2, 1, 0, 1, 0))); BTN(start_btn_b, P(3, 200, 2, 1, 80, 2, 0));
    SUN(0); P(6000, 200, 2, 1, 60, 2, 0); P(3, 200, 2, 1, 0, 4, 0);
    /* 243 */
    tight(); TAP(1, SKIP(1)); BTN(start_btn_a, SKIP(1)); TAP(2, SKIP(1)); BTN(start_btn_b, P(1, 0, 4, 0, 100, 2, 0)); SKIP(700);
    PRIO_A(P(3, 100, 2, 1, 0, 4, 0)); SKIP(700); PRIO_A(P(1, 0, 4, 0, 100, 2, 0));
    /* 252 */
    pair_on(0); in.home_load_da = 250; P(1, 0, 4, 0, 0, 4, 0); PRIO_B(P(5, 0, 4, 0, 0, 4, 1)); in.home_load_da = 0;
    P(100, 0, 4, 0, 0, 4, 1); P(100, 0, 4, 0, 200, 2, 1); P(3, 100, 2, 0, 200, 2, 1);
    /* 253 */
    night_two(); PRIO_B(P(1, 0, 4, 0, 101, 2, 1)); SKIP(98); P(3, 0, 4, 0, 200, 2, 1); in.clock_min = 1380; P(3, 100, 2, 0, 200, 2, 1);
    /* 254 */
    a_on(); leak(5, 1); SKIP(1); leak(5, 1); SKIP(1); in.car_b = 2; TAP(2, SKIP(1)); BTN(start_btn_b, SKIP(1)); SKIP(100);
    PRIO_A(SKIP(1)); SKIP(100); P(1, 200, 2, 1, 100, 2, 0);
    in.leak_a = 1; P(1, 0, 1, 0, 101, 2, 0); in.leak_a = 0; SKIP(100); PRIO_A(P(1, 0, 1, 0, 200, 2, 0)); P(700, 0, 1, 0, 200, 2, 0);
    BTN(reset_btn, P(1, 0, 4, 0, 150, 2, 0)); P(9, 0, 4, 0, 150, 2, 0); P(3, 150, 2, 0, 150, 2, 0);
    /* 256 */
    a_on(); in.car_b = 2; PRIO_A(P(1, 200, 2, 1, 0, 1, 0)); PRIO_B(P(1, 200, 2, 1, 0, 1, 0)); P(1, 200, 2, 1, 0, 1, 0);
    /* 우선이던 A와 함께 누르면 B로 옮기고, B의 누름이 무시되면 풀리기만 한다 */
    prio_on(); PRIO_A(PRIO_B(P(1, 60, 2, 0, 101, 2, 1)));
    a_on(); in.car_b = 2; PRIO_A(P(1, 200, 2, 1, 0, 1, 0)); SKIP(1); PRIO_A(PRIO_B(P(3, 200, 2, 0, 0, 1, 0)));
    /* 뜨거운 채 새로 들어온 B: 목표값 100의 절반(60 이상)이 상한이고 남는 전류는 A가 이미 다 받는다 */
    a_on(); in.car_b = 2; in.temp_b_dc = 850; PRIO_A(TAP(2, SKIP(1))); BTN(start_btn_b, P(3, 200, 2, 1, 60, 2, 0));
    /* 순서 대기 중 우선이 되면 남은 10초를 기다리지 않고, 1초는 지킨다 */
    pair_on(0); in.home_load_da = 250; SKIP(5); in.home_load_da = 0; SKIP(101);
    if (!swapped) { P(1, 200, 2, 0, 0, 4, 0); PRIO_B(P(10, 100, 2, 0, 0, 4, 1)); P(3, 100, 2, 0, 200, 2, 1); }
}

static void prio_one(void)
{
    /* 244, 245. 건너뛰기가 있어도 시작한다 */
    ex151(); PRIO_A(P(2, 200, 2, 1, 0, 0, 0)); in.clock_min = 1380; P(3, 200, 2, 1, 0, 0, 0); in.clock_min = 420; P(3, 200, 2, 1, 0, 0, 0);
    in.clock_min = 1440; P(3, 200, 2, 1, 0, 0, 0); in.clock_min = 720; SKIP(1); PRIO_A(P(1, 0, 4, 0, 0, 0, 0)); P(700, 0, 4, 0, 0, 0, 0);
    in.clock_min = 1380; P(3, 200, 2, 0, 0, 0, 0);
    ex151(); BTN(stop_btn_a, SKIP(1)); SKIP(2); PRIO_A(P(3, 200, 2, 1, 0, 0, 0)); SKIP(1); PRIO_A(P(1, 0, 4, 0, 0, 0, 0)); in.clock_min = 1380; P(1, 200, 2, 0, 0, 0, 0);
    /* 예약 시간 안에 풀면 그대로 이어진다 */
    ex151(); PRIO_A(SKIP(1)); in.clock_min = 1400; SKIP(1); PRIO_A(P(3, 200, 2, 0, 0, 0, 0)); in.clock_min = 420; P(1, 0, 4, 0, 0, 0, 0);
    /* 낮에 다 채운 차가 다시 요구하면 다음 시작 시각에 저절로, 예약 시간 안에 다 찼으면 그날 밤은 아니다 */
    ex151(); PRIO_A(SKIP(3)); in.car_a = 3; P(2, 0, 3, 0, 0, 0, 0); in.car_a = 2; P(3, 0, 4, 0, 0, 0, 0); in.clock_min = 1380; P(1, 200, 2, 0, 0, 0, 0);
    ex151(); PRIO_A(SKIP(3)); in.clock_min = 1380; SKIP(3); in.car_a = 3; P(2, 0, 3, 0, 0, 0, 0); in.car_a = 2; P(700, 0, 4, 0, 0, 0, 0);
    /* 우선이어도 예약 켜짐이면 준비되기를 60초 넘게 기다린다. 예약이 없으면 60초이고 우선도 풀린다 */
    ex151(); in.car_a = 1; PRIO_A(P(700, 0, 4, 1, 0, 0, 0)); in.car_a = 2; P(1, 200, 2, 1, 0, 0, 0);
    base(); in.car_a = 1; TAP(1, SKIP(1)); BTN(start_btn_a, SKIP(1)); PRIO_A(P(600, 0, 4, 1, 0, 0, 0)); P(1, 0, 1, 0, 0, 0, 0);
    /* 예약 시간 안에 우선으로 충전하다 카드로 멈추면 끝 시각에 인증이 되살아난다 */
    ex151(); PRIO_A(SKIP(1)); in.clock_min = 1400; SKIP(1); TAP(1, P(1, 0, 1, 0, 0, 0, 0)); P(700, 0, 1, 0, 0, 0, 0);
    in.clock_min = 420; P(1, 0, 4, 0, 0, 0, 0); in.clock_min = 1380; P(1, 200, 2, 0, 0, 0, 0);
    /* 246 */
    sun_on(100, 100); SUN(59); K(6000, 60, 2, 1, 1); K(5, 0, 4, 1, 1); PRIO_A(P(1, 200, 2, 1, 0, 0, 0)); SKIP(1); PRIO_A(P(1, 0, 4, 0, 0, 0, 0));
    /* 247 */
    base(); PRIO_A(P(1, 0, 1, 0, 0, 0, 0)); TAP(1, SKIP(1)); PRIO_A(P(1, 0, 1, 0, 0, 0, 0)); BTN(start_btn_a, P(3, 200, 2, 0, 0, 0, 0));
    reset(); in.car_a = 2; in.home_limit_da = 300; in.prio_btn_a = 1; boot(); SKIP(1); TAP(1, SKIP(1)); BTN(start_btn_a, P(3, 200, 2, 0, 0, 0, 0));
    /* 248 */
    a_on(); PRIO_A(P(5, 200, 2, 1, 0, 0, 0)); TAP(1, P(1, 0, 1, 0, 0, 0, 0));
    a_on(); PRIO_A(SKIP(5)); in.car_a = 0; P(1, 0, 0, 0, 0, 0, 0);
    a_on(); PRIO_A(SKIP(5)); in.car_a = 1; P(1, 0, 4, 0, 0, 0, 0); PRIO_A(P(1, 0, 4, 0, 0, 0, 0)); in.car_a = 2; BTN(start_btn_a, P(1, 200, 2, 0, 0, 0, 0));
    /* 249 */
    base(); in.home_load_da = 250; TAP(1, SKIP(1)); BTN(start_btn_a, SKIP(1)); PRIO_A(P(1, 0, 4, 1, 0, 0, 0)); in.home_load_da = 0; P(100, 0, 4, 1, 0, 0, 0); P(1, 200, 2, 1, 0, 0, 0);
    /* 세 번째 쉼의 5분은 우선이어도 그대로 */
    a_on(); PRIO_A(SKIP(1));
    for (int k = 0; k < 3; k++) { in.home_load_da = 250; P(1, 0, 4, 1, 0, 0, 0); in.home_load_da = 0; P(k < 2 ? 100 : 2999, 0, 4, 1, 0, 0, 0); P(1, 200, 2, 1, 0, 0, 0); }
    /* 집 한도와 케이블 */
    in.home_load_da = 170; P(1, 130, 2, 1, 0, 0, 0); in.cable_a_da = 100; P(1, 100, 2, 1, 0, 0, 0); in.cable_a_da = 59; P(1, 0, 4, 0, 0, 0, 0);
}

/* 맞바꾸지 않는다. 250, 251, 255 */
static void prio_order(void)
{
    for (int load = 0; load <= 150; load += 150) {
        const int alone = load ? 150 : 200;
        base(); in.home_load_da = load; in.car_b = 2; TAP(1, SKIP(1));
        PRIO_B(BTN(start_btn_a, BTN(start_btn_b, P(1, alone, 2, 0, 0, 4, 1)))); P(299, alone, 2, 0, 0, 4, 1);
        if (load) { P(3, 0, 4, 0, 150, 2, 1); } else { P(10, 100, 2, 0, 0, 4, 1); P(3, 100, 2, 0, 200, 2, 1); }
    }
    pair_on(0); PRIO_A(PRIO_B(P(1, 151, 2, 1, 75, 2, 0)));
}

/* 무작위: 집 한도, 두 배, 6A, 우선의 배타, 예약 시간과 태양광. 식은 뒤 되돌리는 동안을 빼려고 온도는 따로 섞는다 */
static void invariants_prio(int with_temp)
{
    ctrl_out_t o, p = {0};
    long both = 0, moved = 0, outside = 0, narrow = 0;
    srand(8 + with_temp); reset(); in.home_limit_da = 300; in.clock_min = 700;
    in.sched_start_a_min = in.sched_start_b_min = 1380; in.sched_end_a_min = in.sched_end_b_min = 420;
    for (long i = 0; i < 4000000; i++) {
        if (rand() % 20000 == 0) in.car_a = rand() % 4; else if (rand() % 500 == 0) in.car_a = 2;
        if (rand() % 20000 == 0) in.car_b = rand() % 4; else if (rand() % 500 == 0) in.car_b = 2;
        in.start_btn_a = rand() % 300 == 0; in.start_btn_b = rand() % 300 == 0;
        in.stop_btn_a = rand() % 4000 == 0; in.stop_btn_b = rand() % 4000 == 0;
        in.prio_btn_a = rand() % 1500 == 0; in.prio_btn_b = rand() % 1500 == 0;
        in.card_id = rand() % 4000 ? 0 : 1 + rand() % 3;
        in.leak_a = rand() % 20000 == 0; in.leak_b = rand() % 20000 == 0; in.reset_btn = rand() % 1000 == 0;
        if (rand() % 1000 == 0) in.home_load_da = rand() % 270;
        if (rand() % 3000 == 0) in.solar_spare_da = rand() % 200;
        if (rand() % 20000 == 0) in.solar_on_a = rand() % 2;
        if (rand() % 20000 == 0) in.solar_on_b = rand() % 2;
        if (rand() % 20000 == 0) in.sched_on_a = rand() % 2;
        if (rand() % 20000 == 0) in.sched_on_b = rand() % 2;
        if (rand() % 5000 == 0) in.cable_a_da = 60 + rand() % 200;
        if (rand() % 5000 == 0) in.cable_b_da = 60 + rand() % 200;
        if (with_temp && rand() % 2000 == 0) in.temp_a_dc = rand() % 2 ? 250 : 850;
        if (with_temp && rand() % 2000 == 0) in.temp_b_dc = rand() % 2 ? 250 : 850;
        if (rand() % 100 == 0) in.clock_min = (in.clock_min + 1) % 1440;
        if (in.reset_btn) in.start_btn_a = in.start_btn_b = 0;
        step(&in, &o); checks++;
        const int out = in.clock_min >= 420 && in.clock_min < 1380, room = 300 - in.home_load_da;
        const int two = o.relay_a && o.relay_b;
        int ok = !(o.relay_a || o.relay_b) || o.offer_a_da + o.offer_b_da <= room;
        ok = ok && o.offer_a_da <= in.cable_a_da && o.offer_b_da <= in.cable_b_da;
        ok = ok && !(o.relay_a && in.sched_on_a && out && !o.prio_a) && !(o.relay_b && in.sched_on_b && out && !o.prio_b);
        ok = ok && !(o.prio_a && (in.car_a == 3 || in.car_a == 0)) && !(o.prio_b && (in.car_b == 3 || in.car_b == 0));
        ok = ok && (!(o.relay_a && p.relay_a) || o.offer_a_da <= p.offer_a_da + 1)
                && (!(o.relay_b && p.relay_b) || o.offer_b_da <= p.offer_b_da + 1);
        /* 태양광 적용인 차는 남는 전류나 6A까지만 */
        if (o.relay_a && in.solar_on_a && !o.prio_a && !(in.sched_on_a && !out))
            ok = ok && o.offer_a_da <= (in.solar_spare_da > 60 ? in.solar_spare_da : 60);
        if (o.relay_b && in.solar_on_b && !o.prio_b && !(in.sched_on_b && !out))
            ok = ok && o.offer_b_da <= (in.solar_spare_da > 60 ? in.solar_spare_da : 60);
        if (two && (o.prio_a || o.prio_b)) {
            const int hi = o.prio_a ? o.offer_a_da : o.offer_b_da, lo = o.prio_a ? o.offer_b_da : o.offer_a_da;
            const int cap = o.prio_a ? in.cable_a_da : in.cable_b_da;
            const int low_was = o.prio_a ? (p.relay_b ? p.offer_b_da : 60) : (p.relay_a ? p.offer_a_da : 60);
            both++; narrow += room < 200;
            ok = ok && lo >= (low_was < 60 ? low_was : 60) && hi >= 30;
            if (!with_temp) ok = ok && (hi >= 2 * lo || lo <= 60 || hi == cap);
        }
        moved += (p.prio_a && o.prio_b) || (p.prio_b && o.prio_a);
        outside += (o.relay_a && in.sched_on_a && out) || (o.relay_b && in.sched_on_b && out);
        p = o;
        if (!ok) { printf("FAIL invariant_prio at %ld (swap %d): %d/%d %d/%d\n", i, swapped, (int)o.offer_a_da, (int)o.prio_a, (int)o.offer_b_da, (int)o.prio_b); fails++; return; }
    }
    if (both < 1000 || moved < 10 || outside < 1000 || narrow < 100) { printf("FAIL: random prio rarely exercised\n"); fails++; }
}

/* ---- 정전 (4.9절). 전원이 들어오기 직전까지 준비하고, 첫 step이 첫 주기이다 ---- */
#define FO(n, oa, la, ka, ua, fa, na) check_f(__LINE__, n, oa, la, ka, ua, fa, na)
static void check_f(int line, int n, int offer, int lamp, int lock, int user, int fault, int need)
{
    for (int i = 0; i < n; i++) {
        ctrl_out_t o;
        step(&in, &o); checks++;
        if (o.offer_a_da != offer || o.lamp_a != lamp || o.lock_a != lock || o.user_a != user
            || o.fault_a != fault || o.need_reset_a != need) {
            printf("FAIL line %d cycle %d (swap %d): %d/%d/%d/%d/%d/%d\n", line, i, swapped, (int)o.offer_a_da,
                   (int)o.lamp_a, (int)o.lock_a, (int)o.user_a, (int)o.fault_a, (int)o.need_reset_a);
            fails++; return;
        }
    }
}
static void power(void)
{
    in = (ctrl_in_t){.car_a = 2, .cable_a_da = 200, .cable_b_da = 200, .home_limit_da = 300,
                     .temp_a_dc = 250, .temp_b_dc = 250, .saved_ok = 1, .outage_min = 60,
                     .saved_lamp_a = 2, .saved_user_a = 1};
    boot();
}
static void power_night(int now, int outage, int lamp)
{
    power(); in.sched_on_a = 1; in.sched_start_a_min = 1380; in.sched_end_a_min = 420;
    in.clock_min = now; in.outage_min = outage; in.saved_lamp_a = lamp;
}
static void power_two(void) { power(); in.car_b = 2; in.saved_lamp_b = 2; in.saved_user_b = 2; }

static void outage_one(void)
{
    /* 257, 258, 269, 281 */
    power(); K(3000, 0, 4, 1, 1); K(5, 200, 2, 1, 1);
    power(); K(1000, 0, 4, 1, 1); BTN(start_btn_a, K(2, 0, 4, 1, 1)); BTN(stop_btn_a, K(2, 0, 4, 1, 1)); K(1996, 0, 4, 1, 1); K(5, 200, 2, 1, 1);
    power(); in.saved_lamp_a = 4; K(3000, 0, 4, 1, 1); K(5, 200, 2, 1, 1);
    power(); in.outage_min = 10000; K(3000, 0, 4, 1, 1); K(5, 200, 2, 1, 1);
    /* 259, 278 */
    power(); K(1000, 0, 4, 1, 1); TAP(1, K(1, 0, 1, 0, 0)); K(5000, 0, 1, 0, 0);
    power(); K(1000, 0, 4, 1, 1); TAP(1, K(1, 0, 1, 0, 0)); K(99, 0, 1, 0, 0); BTN(start_btn_a, K(1, 0, 4, 0, 1)); K(1899, 0, 4, 0, 1); K(5, 200, 2, 1, 1);
    power(); K(1000, 0, 4, 1, 1); TAP(1, K(1, 0, 1, 0, 0)); K(5, 0, 1, 0, 0); TAP(1, K(1, 0, 1, 0, 0)); K(93, 0, 1, 0, 0); BTN(start_btn_a, K(1, 0, 4, 0, 1)); K(1899, 0, 4, 0, 1); K(5, 200, 2, 1, 1);
    power(); K(1000, 0, 4, 1, 1); TAP(1, BTN(start_btn_a, K(1, 0, 4, 0, 1))); K(1999, 0, 4, 0, 1); K(5, 200, 2, 1, 1);
    /* 다른 사람의 카드를 새로 대도 5분은 지킨다. 5분 뒤에 누르면 바로이고 10분이 지나면 카드가 없다 */
    power(); K(10, 0, 4, 1, 1); TAP(1, K(1, 0, 1, 0, 0)); TAP(5, K(1, 0, 1, 0, 0)); BTN(start_btn_a, K(1, 0, 4, 0, 5)); K(2987, 0, 4, 0, 5); K(5, 200, 2, 1, 5);
    power(); K(1000, 0, 4, 1, 1); TAP(1, K(1, 0, 1, 0, 0)); K(5999, 0, 1, 0, 0); BTN(start_btn_a, K(1, 200, 2, 1, 1));
    power(); K(1000, 0, 4, 1, 1); TAP(1, K(1, 0, 1, 0, 0)); K(6000, 0, 1, 0, 0); BTN(start_btn_a, K(3, 0, 1, 0, 0));
    /* 260: 기록이 없거나 깨짐. 바로 시작한다 */
    for (int k = 0; k < 7; k++) {
        power();
        if (k == 0) in.saved_ok = 0; else if (k == 1) in.saved_lamp_a = 5; else if (k == 2) in.saved_user_a = 51;
        else if (k == 3) in.saved_prio_a = 2; else if (k == 4) in.saved_fault_a = 3; else if (k == 5) in.saved_need_reset_a = 2;
        else in.saved_lamp_a = 0;
        K(5, 0, 1, 0, 0); TAP(1, K(1, 0, 1, 0, 0)); BTN(start_btn_a, K(3, 200, 2, 1, 1));
    }
    /* 깨진 기록이어도 리셋 대기는 남는다. 차가 없어도 남는다 */
    power(); in.saved_need_reset_a = 1; in.saved_lamp_a = 9; FO(1000, 0, 1, 0, 0, 1, 1); BTN(reset_btn, FO(1, 0, 1, 0, 0, 0, 0));
    power(); in.saved_need_reset_a = 1; in.saved_fault_a = 2; in.car_a = 0; FO(1000, 0, 0, 0, 0, 2, 1); in.car_a = 2; FO(10, 0, 1, 0, 0, 2, 1); BTN(reset_btn, FO(1, 0, 1, 0, 0, 0, 0));
    /* 첫 주기에만 읽는다. 다 찬 차는 새로 시작하면 바로 */
    power(); in.saved_lamp_a = 3; K(5, 0, 1, 0, 0); in.saved_lamp_a = 2; K(5, 0, 1, 0, 0); TAP(1, BTN(start_btn_a, K(2, 200, 2, 1, 1)));
    /* 261~264 */
    power(); in.car_a = 0; K(1, 0, 0, 0, 0); in.car_a = 2; K(3500, 0, 1, 0, 0);
    power(); in.car_a = 3; K(10, 0, 3, 1, 1);
    power(); in.car_a = 1; K(10000, 0, 4, 1, 1); in.car_a = 2; K(3, 200, 2, 1, 1);
    power(); in.home_load_da = 250; K(8000, 0, 4, 1, 1); in.home_load_da = 100; K(100, 0, 4, 1, 1); K(3, 200, 2, 1, 1);
    /* 265 */
    power(); in.saved_prio_a = 1; P(3000, 0, 4, 1, 0, 0, 0); P(3, 200, 2, 1, 0, 0, 0);
    /* 266 */
    power(); in.solar_on_a = 1; K(4000, 0, 4, 1, 1); in.solar_spare_da = 100; K(600, 0, 4, 1, 1); K(3, 100, 2, 1, 1);
    power(); in.solar_on_a = 1; in.solar_spare_da = 100; K(3000, 0, 4, 1, 1); K(3, 100, 2, 1, 1); in.solar_spare_da = 59; K(6000, 60, 2, 1, 1); K(3, 0, 4, 1, 1);
    /* 272, 273 */
    power(); in.saved_lamp_a = 1; in.saved_fault_a = 1; in.saved_need_reset_a = 1; FO(6000, 0, 1, 0, 1, 1, 1); BTN(reset_btn, FO(1, 200, 2, 1, 1, 0, 0));
    power(); in.saved_lamp_a = 1; in.saved_fault_a = 1; in.saved_need_reset_a = 1; FO(1000, 0, 1, 0, 1, 1, 1); BTN(reset_btn, FO(1, 0, 4, 0, 1, 0, 0)); FO(1999, 0, 4, 0, 1, 0, 0); FO(1, 200, 2, 1, 1, 0, 0);
    power(); in.saved_lamp_a = 1; in.saved_fault_a = 2; FO(600, 0, 1, 0, 1, 2, 0); FO(2400, 0, 4, 0, 1, 0, 0); FO(3, 200, 2, 1, 1, 0, 0);
    /* 고장 횟수는 0부터: 첫째와 둘째는 저절로 풀린다 */
    for (int k = 0; k < 3; k++) { in.leak_a = 1; FO(1, 0, 1, 0, 1, 1, k == 2); in.leak_a = 0; FO(600, 0, 1, 0, 1, 1, k == 2); if (k < 2) FO(1, 200, 2, 1, 1, 0, 0); }
}

static void outage_sched(void)
{
    for (int lamp = 2; lamp <= 4; lamp += 2) {  /* 267, 268, 279 */
        power_night(240, 120, lamp); K(3000, 0, 4, 1, 1); K(3, 200, 2, 1, 1); in.clock_min = 420; K(3, 200, 2, 1, 1);
        in.clock_min = 539; K(3, 200, 2, 1, 1); in.clock_min = 540; K(3, 0, 4, 1, 1); in.clock_min = 1380; K(3, 200, 2, 1, 1);
        in.clock_min = 420; K(3, 0, 4, 1, 1);
        power_night(480, 360, lamp); K(3000, 0, 4, 1, 1); K(3, 200, 2, 1, 1); in.clock_min = 779; K(3, 200, 2, 1, 1); in.clock_min = 780; K(3, 0, 4, 1, 1);
    }
    /* 270 */
    power_night(720, 60, 4); K(3500, 0, 4, 1, 1); in.clock_min = 1380; K(3, 200, 2, 1, 1);
    power_night(120, 240, 4); K(3000, 0, 4, 1, 1); K(3, 200, 2, 1, 1); in.clock_min = 420; K(3, 0, 4, 1, 1);
    /* 5분 안에 시작 시각이 되어도 5분을 채운다 */
    power_night(1379, 60, 4); K(100, 0, 4, 1, 1); in.clock_min = 1380; K(2900, 0, 4, 1, 1); K(3, 200, 2, 1, 1);
    /* 271. 정전 중에 시작 시각이 지났으면 5분 뒤 시작한다 */
    power_night(180, 60, 1); K(4000, 0, 1, 0, 1); in.clock_min = 420; K(3, 0, 4, 0, 1); in.clock_min = 1380; K(3, 200, 2, 1, 1);
    power_night(180, 240, 1); K(3000, 0, 4, 0, 1); K(3, 200, 2, 1, 1);
    /* 280. 카드만 대면 연장은 10분 뒤 없어진다 */
    power_night(480, 360, 2); K(1000, 0, 4, 1, 1); TAP(1, BTN(start_btn_a, K(1, 0, 4, 0, 1))); K(1999, 0, 4, 0, 1); K(3, 200, 2, 1, 1); in.clock_min = 780; K(3, 0, 4, 1, 1);
    power_night(480, 360, 2); K(1000, 0, 4, 1, 1); TAP(1, K(1, 0, 1, 0, 0)); K(6000, 0, 1, 0, 0); SKIP(1); K(3, 0, 4, 0, 1); in.clock_min = 1380; K(3, 200, 2, 1, 1);
    /* 다른 카드로 인증하면 없어진다 */
    power_night(480, 360, 2); K(10, 0, 4, 1, 1); TAP(1, K(1, 0, 1, 0, 0)); TAP(5, SKIP(1)); SKIP(1); K(5000, 0, 4, 0, 5);
    /* 설정이 바뀌면 그 주기에 없어진다. 되돌려도 살아나지 않는다 */
    power_night(480, 360, 2); K(3000, 0, 4, 1, 1); K(3, 200, 2, 1, 1); in.sched_end_a_min = 421; K(1, 0, 4, 1, 1); in.sched_end_a_min = 420; K(3, 0, 4, 1, 1);
    /* 연장 중에 다 차면 없어진다 */
    power_night(480, 360, 2); K(3000, 0, 4, 1, 1); K(3, 200, 2, 1, 1); in.car_a = 3; K(1, 0, 3, 1, 1); in.car_a = 2; K(3, 0, 4, 1, 1);
    /* 시각을 1200주기(2분) 뒤에 알게 됨 */
    power_night(-1, 360, 2); K(1200, 0, 4, 1, 1); in.clock_min = 480; K(1800, 0, 4, 1, 1); K(3, 200, 2, 1, 1); in.clock_min = 779; K(3, 200, 2, 1, 1); in.clock_min = 780; K(3, 0, 4, 1, 1);
    power_night(-1, 60, 1); K(4000, 0, 1, 0, 1); in.clock_min = 180; K(500, 0, 1, 0, 1); in.clock_min = 420; K(3, 0, 4, 0, 1);
    /* 리셋을 기다리는 동안 시작 시각이 지났으면 시작 버튼을 눌러야 한다 (F6) */
    power_night(1400, 60, 1); in.saved_fault_a = 1; in.saved_need_reset_a = 1; FO(4000, 0, 1, 0, 1, 1, 1); BTN(reset_btn, FO(1, 0, 1, 0, 1, 0, 0)); FO(3000, 0, 1, 0, 1, 0, 0); BTN(start_btn_a, FO(3, 200, 2, 1, 1, 0, 0));
    power_night(180, 60, 1); in.saved_fault_a = 1; in.saved_need_reset_a = 1; FO(4000, 0, 1, 0, 1, 1, 1); BTN(reset_btn, FO(1, 200, 2, 1, 1, 0, 0));
    /* 1분짜리 고장도 연장한다 */
    power_night(480, 360, 1); in.saved_fault_a = 2; FO(600, 0, 1, 0, 1, 2, 0); FO(2400, 0, 4, 0, 1, 0, 0); FO(3, 200, 2, 1, 1, 0, 0); in.clock_min = 780; FO(3, 0, 4, 1, 1, 0, 0);
}

static void outage_two(void)
{
    /* 275 */
    power_two(); in.saved_prio_b = 1; P(3000, 0, 4, 0, 0, 4, 1); P(600, 0, 4, 0, 200, 2, 1); P(5, 100, 2, 0, 200, 2, 1);
    /* 276 */
    power_two(); in.car_a = 1; P(3000, 0, 4, 0, 0, 4, 0); P(300, 0, 4, 0, 200, 2, 0); in.car_a = 2; P(300, 0, 4, 0, 200, 2, 0); P(10, 0, 4, 0, 150, 2, 0); P(5, 150, 2, 0, 150, 2, 0);
    /* 282, 283 */
    for (int k = 0; k < 2; k++) {
        power_two(); in.clock_min = 240; in.sched_on_a = k == 0; in.sched_start_a_min = 1380; in.sched_end_a_min = 420;
        in.sched_on_b = 1; in.sched_start_b_min = 1320; in.sched_end_b_min = k ? 420 : 300;
        P(3000, 0, 4, 0, 0, 4, 0); P(600, 0, 4, 0, 200, 2, 0); P(10, 0, 4, 0, 150, 2, 0); P(5, 150, 2, 0, 150, 2, 0);
    }
    /* 먼저 쪽이 1분 안에 다 차도 1분을 채운다 */
    power_two(); in.car_b = 1; P(3000, 0, 4, 0, 0, 4, 0); P(100, 200, 2, 0, 0, 4, 0); in.car_a = 3; in.car_b = 2; P(500, 0, 3, 0, 0, 4, 0); P(3, 0, 3, 0, 200, 2, 0);
    /* 새로 온 옆 차는 기다리지 않는다 */
    power(); SKIP(10); in.car_b = 2; TAP(2, BTN(start_btn_b, P(3, 0, 4, 0, 200, 2, 0)));
}

/* 맞바꾸지 않는다. 274, 277 */
static void outage_order(void)
{
    power_two(); P(3000, 0, 4, 0, 0, 4, 0); P(600, 200, 2, 0, 0, 4, 0); P(10, 150, 2, 0, 0, 4, 0); P(5, 150, 2, 0, 150, 2, 0);
    power_two(); in.home_load_da = 250; P(8000, 0, 4, 0, 0, 4, 0); in.home_load_da = 0; P(100, 0, 4, 0, 0, 4, 0);
    P(600, 200, 2, 0, 0, 4, 0); P(10, 150, 2, 0, 0, 4, 0); P(5, 150, 2, 0, 150, 2, 0);
    /* 집 여유가 12A 미만이어도 함께 켜지 않는다 */
    power_two(); in.home_load_da = 200; P(3000, 0, 4, 0, 0, 4, 0); P(600, 100, 2, 0, 0, 4, 0); P(10, 50, 2, 0, 0, 4, 0); P(5, 50, 2, 0, 50, 2, 0);
    /* 둘 다 우선인 기록은 A만 */
    power_two(); in.saved_prio_a = in.saved_prio_b = 1; P(3000, 0, 4, 1, 0, 4, 0); P(3, 200, 2, 1, 0, 4, 0);
}

/* 무작위 예약과 정전: 이틀 동안 분마다, 예약 시간이거나 (끝 시각 + 정전 시간) 전일 때만 충전한다 */
static void outage_model(void)
{
    int extended = 0;
    srand(9);
    for (int k = 0; k < 4000; k++) {
        const int start = rand() % 1440, now = rand() % 1440, outage = rand() % (k % 4 ? 1440 : 10001);
        const int end = (start + 1 + rand() % 1439) % 1440, len = (end - start + 1440) % 1440;
        const int into = ((now - outage - start) % 1440 + 1440) % 1440;  /* 정전된 때, 시작부터 지난 분 */
        const int left = into < len ? len - into : 0;
        power_night(now, outage, 2 + 2 * (rand() % 2)); in.sched_start_a_min = start; in.sched_end_a_min = end;
        for (int t = 0; t < 2880; t++) {
            ctrl_out_t o;
            in.clock_min = (now + t) % 1440;
            if (t == 0) { SKIP(3000); }
            step(&in, &o); checks++;
            const int real = (now + t - start + 1440) % 1440 < len;
            extended += !real && t < left;
            if (o.relay_a != (real || t < left)) {
                printf("FAIL outage model %d min %d: %d~%d now %d outage %d\n", k, t, start, end, now, outage); fails++; return;
            }
        }
    }
    if (extended < 1000) { printf("FAIL: extension rarely exercised\n"); fails++; }
}

/* 무작위 입력 중 아무 때나 정전: 직전 출력을 기록으로 넣고, 복귀 뒤의 간격과 다시 시작하는 때를 본다 */
static void outage_random(void)
{
    ctrl_out_t o;
    int seen[3] = {0};
    srand(10); reset();
    for (int k = 0; k < 1500; k++) {
        in.home_limit_da = 300;
        in.sched_start_a_min = in.sched_start_b_min = 1380; in.sched_end_a_min = 420; in.sched_end_b_min = 300;
        for (int i = 0; i < 6000; i++) {
            if (rand() % 1500 == 0) in.car_a = rand() % 4; else if (rand() % 300 == 0) in.car_a = 2;
            if (rand() % 1500 == 0) in.car_b = rand() % 4; else if (rand() % 300 == 0) in.car_b = 2;
            in.start_btn_a = rand() % 200 == 0; in.start_btn_b = rand() % 200 == 0;
            in.stop_btn_a = rand() % 2000 == 0; in.stop_btn_b = rand() % 2000 == 0;
            in.prio_btn_a = rand() % 1500 == 0; in.prio_btn_b = rand() % 1500 == 0;
            in.card_id = rand() % 500 ? 0 : 1 + rand() % 3;
            in.leak_a = rand() % 3000 == 0; in.leak_b = rand() % 3000 == 0; in.reset_btn = rand() % 3000 == 0;
            if (rand() % 1000 == 0) in.home_load_da = rand() % 270;
            if (rand() % 3000 == 0) in.solar_spare_da = rand() % 200;
            if (rand() % 9000 == 0) in.solar_on_a = rand() % 2;
            if (rand() % 9000 == 0) in.sched_on_a = rand() % 2;
            if (rand() % 9000 == 0) in.sched_on_b = rand() % 2;
            if (rand() % 300 == 0) in.clock_min = rand() % 50 ? (in.clock_min + 1) % 1440 : -1;
            if (in.reset_btn) in.start_btn_a = in.start_btn_b = 0;
            step(&in, &o); checks++;
            if (o.offer_a_da + o.offer_b_da > 300 - in.home_load_da && (o.relay_a || o.relay_b)) { printf("FAIL outage limit %d\n", k); fails++; return; }
        }
        in.saved_ok = 1; in.outage_min = rand() % 600;
        in.saved_lamp_a = o.lamp_a; in.saved_user_a = o.user_a; in.saved_prio_a = o.prio_a;
        in.saved_fault_a = o.fault_a; in.saved_need_reset_a = o.need_reset_a;
        in.saved_lamp_b = o.lamp_b; in.saved_user_b = o.user_b; in.saved_prio_b = o.prio_b;
        in.saved_fault_b = o.fault_b; in.saved_need_reset_b = o.need_reset_b;
        in.start_btn_a = in.start_btn_b = in.stop_btn_a = in.stop_btn_b = in.prio_btn_a = in.prio_btn_b = 0;
        in.card_id = in.leak_a = in.leak_b = in.reset_btn = in.home_load_da = in.solar_on_a = 0;
        if (in.clock_min < 0) in.clock_min = 0;
        if (k % 2) in.sched_on_a = in.sched_on_b = 0;
        const ctrl_out_t was = o;
        int on_a = -1, on_b = -1;
        boot();
        for (int i = 0; i < 6000; i++) {
            step(&in, &o); checks++;
            if (o.relay_a && on_a < 0) on_a = i;
            if (o.relay_b && on_b < 0) on_b = i;
            if (o.need_reset_a != was.need_reset_a || o.need_reset_b != was.need_reset_b) { printf("FAIL reset lost %d\n", k); fails++; return; }
        }
        const int go_a = in.car_a == 2 && !was.need_reset_a && !in.sched_on_a && (was.lamp_a == 2 || was.lamp_a == 4 || (was.fault_a && was.user_a && was.lamp_a == 1));
        const int go_b = in.car_b == 2 && !was.need_reset_b && !in.sched_on_b && (was.lamp_b == 2 || was.lamp_b == 4 || (was.fault_b && was.user_b && was.lamp_b == 1));
        const int gap = on_a > on_b ? on_a - on_b : on_b - on_a;
        seen[0] += go_a != go_b; seen[1] += go_a && go_b; seen[2] += was.need_reset_a || was.need_reset_b;
        if ((on_a >= 0 && on_a < 3000) || (on_b >= 0 && on_b < 3000) || (on_a >= 0 && on_b >= 0 && gap < 600)
            || (go_a && on_a < 0) || (go_b && on_b < 0) || (go_a && go_b && gap > 610)) {
            printf("FAIL outage random %d (swap %d): on %d %d, lamp %d %d\n", k, swapped, on_a, on_b, (int)was.lamp_a, (int)was.lamp_b); fails++; return;
        }
    }
    if (seen[0] < 50 || seen[1] < 50 || seen[2] < 20) { printf("FAIL: outage rarely exercised %d %d %d\n", seen[0], seen[1], seen[2]); fails++; }
}

/* ---- 정비 모드 (4.10절). 커넥터마다 {offer, lamp, lock, user, test_on}. relay는 offer > 0과 같아야 한다 ---- */
typedef struct { int offer, lamp, lock, user, test; } wants_t;
static void check_s(int line, int n, wants_t a, const wants_t *b)
{
    for (int i = 0; i < n; i++) {
        ctrl_out_t o;
        step(&in, &o); checks++;
        const wants_t ga = {o.offer_a_da, o.lamp_a, o.lock_a, o.user_a, o.test_on_a};
        const wants_t gb = {o.offer_b_da, o.lamp_b, o.lock_b, o.user_b, o.test_on_b};
#define SAME(x, y) ((x).offer == (y).offer && (x).lamp == (y).lamp && (x).lock == (y).lock && (x).user == (y).user && (x).test == (y).test)
        if (!SAME(ga, a) || (b && !SAME(gb, *b)) || o.relay_a != (ga.offer > 0) || o.relay_b != (gb.offer > 0)) {
            printf("FAIL line %d cycle %d (swap %d): %d/%d/%d/%d/%d %d/%d/%d/%d/%d\n", line, i, swapped,
                   ga.offer, ga.lamp, ga.lock, ga.user, ga.test, gb.offer, gb.lamp, gb.lock, gb.user, gb.test);
            fails++; return;
        }
    }
}
#define S(n, ...) check_s(__LINE__, n, (wants_t){__VA_ARGS__}, NULL)
#define S2(n, a, b) check_s(__LINE__, n, a, &(wants_t)b)
#define X(...) ((wants_t){__VA_ARGS__})
#define XT {60, 2, 1, 0, 1}   /* 시험 중 */
#define XP {0, 1, 0, 0, 0}    /* 꽂힘 */
#define TESTING 60, 2, 1, 0, 1
#define IDLE 0, 1, 0, 0, 0
#define KEY(k) (in.service_key = (k))
static void need(int line, int f, int nr)
{
    checks++;
    if (last.fault_a != f || last.need_reset_a != nr) {
        printf("FAIL line %d (swap %d): fault %d need %d\n", line, swapped, (int)last.fault_a, (int)last.need_reset_a); fails++;
    }
}
#define NEED(f, nr) need(__LINE__, f, nr)

static void sbase(void) { reset(); in.car_a = 2; in.home_limit_da = 300; KEY(1); S(1, IDLE); }
/* 시험을 막 시작함(0주기) */
static void testing(void) { sbase(); BTN(test_btn_a, S(1, TESTING)); }
static void free_on(void) { sbase(); BTN(start_btn_a, S(1, 200, 2, 1, 0, 0)); }

static void service_tests(void)
{
    /* 284. 계속 누르고 있어도, 표시등은 다 찬 차여도 2 */
    sbase(); in.test_btn_a = 1; S(1200, TESTING); S(1300, IDLE);
    sbase(); in.car_a = 3; S(1, 0, 3, 0, 0, 0); BTN(test_btn_a, S(1200, TESTING)); S(3, 0, 3, 0, 0, 0);
    /* 끝나는 주기에 누른 것은 이미 시험 중이라 무시, 그다음 새로 누르면 처음부터 */
    testing(); S(1199, TESTING); BTN(test_btn_a, S(2, IDLE)); S(1, IDLE); BTN(test_btn_a, S(1200, TESTING)); S(2, IDLE);
    /* 285, 열쇠 값이 1이 아니면 정비 모드가 아님 */
    sbase(); KEY(0); in.test_btn_a = 1; S(3, IDLE); KEY(1); S(5, IDLE); in.test_btn_a = 0; S(1, IDLE); BTN(test_btn_a, S(1200, TESTING)); S(1, IDLE);
    sbase(); KEY(2); BTN(test_btn_a, S(3, IDLE)); BTN(start_btn_a, S(3, IDLE));
    /* 286 */
    testing(); S(99, TESTING); BTN(test_btn_a, S(1, TESTING)); TAP(1, S(1, TESTING)); BTN(start_btn_a, S(1, TESTING));
    S(1097, TESTING); S(1, IDLE); BTN(start_btn_a, S(3, 200, 2, 1, 1, 0));
    /* 287 */
    testing(); S(50, TESTING); BTN(stop_btn_a, S(2, IDLE)); S(50, IDLE);
    testing(); S(50, TESTING); BTN(stop_btn_b, S(5, TESTING));
    testing(); S(50, TESTING); KEY(0); S(1, IDLE); KEY(1); S(50, IDLE);
    testing(); S(50, TESTING); in.leak_a = 1; S(1, IDLE); NEED(1, 0); in.leak_a = 0; BTN(test_btn_a, S(1, IDLE)); S(599, IDLE); NEED(1, 0);
    S(1, IDLE); NEED(0, 0); BTN(test_btn_a, S(1200, TESTING)); S(1, IDLE);
    testing(); in.temp_a_dc = 850; S(100, TESTING); in.temp_a_dc = 900; S(5, TESTING); in.temp_a_dc = 901; S(1, IDLE); NEED(2, 0);
    /* 288 */
    sbase();
    for (int k = 0; k < 4; k++) {
        BTN(test_btn_a, S(5, TESTING)); in.leak_a = 1; S(1, IDLE); in.leak_a = 0; S(600, IDLE); NEED(1, 0); S(1, IDLE); NEED(0, 0);
    }
    /* 289, 290 */
    testing(); in.home_load_da = 240; S(20, TESTING); in.home_load_da = 241; S(1, IDLE); in.home_load_da = 0; S(1300, IDLE);
    sbase(); in.home_load_da = 241; in.test_btn_a = 1; S(3, IDLE); in.home_load_da = 0; S(200, IDLE);
    sbase(); in.home_load_da = 240; BTN(test_btn_a, S(1200, TESTING)); S(1, IDLE);
    /* 291 */
    sbase(); in.car_a = 0; in.cable_a_da = 0; S(1, 0, 0, 0, 0, 0); BTN(test_btn_a, S(1200, 60, 0, 1, 0, 1)); S(3, 0, 0, 0, 0, 0);
    /* 꽂혀 있는데 케이블이 비정상이면 시작하지 않음 */
    sbase(); in.cable_a_da = 59; BTN(test_btn_a, S(3, IDLE)); in.cable_a_da = 60; BTN(test_btn_a, S(3, IDLE)); S(1, IDLE);
    sbase(); in.cable_a_da = 60; BTN(test_btn_a, S(1200, TESTING)); S(1, IDLE);
    /* 292 */
    ex151(); KEY(1); BTN(test_btn_a, S(3, 0, 4, 0, 1, 0)); S(3, 0, 4, 0, 1, 0);
    /* 다 찼지만 아직 잠긴 커넥터 */
    a_on(); in.car_a = 3; S(1, 0, 3, 1, 1, 0); KEY(1); BTN(test_btn_a, S(3, 0, 3, 1, 1, 0));
    /* 293 */
    sbase(); in.home_load_da = 1001; BTN(test_btn_a, S(3, IDLE));
    testing(); in.home_load_da = 1001; S(1199, TESTING); S(1, IDLE);
    /* 294 */
    testing(); in.meas_a_da = 200; S(1199, TESTING); S(1, IDLE);
    testing(); in.cable_a_da = 59; S(1199, TESTING); S(1, IDLE);
    testing(); S(9, TESTING); in.car_a = 0; S(500, 60, 0, 1, 0, 1); in.car_a = 2; S(690, TESTING); S(1, IDLE);
    /* 시작과 시험, 정지와 시험을 같은 주기에 */
    sbase(); in.test_btn_a = 1; BTN(start_btn_a, S(3, 200, 2, 1, 0, 0)); in.test_btn_a = 0;
    sbase(); in.test_btn_a = 1; BTN(stop_btn_a, S(3, IDLE)); S(3, IDLE); in.test_btn_a = 0;
    /* 295 */
    a_on(); in.reset_btn = 0;
    for (int k = 0; k < 3; k++) { in.leak_a = 1; S(1, 0, 1, 0, 1, 0); in.leak_a = 0; NEED(1, k == 2); if (k < 2) { S(600, 0, 1, 0, 1, 0); S(1, 200, 2, 1, 1, 0); } }
    BTN(reset_btn, S(3, 0, 1, 0, 1, 0); NEED(1, 1); KEY(1); S(3, 0, 1, 0, 1, 0); NEED(1, 1)); S(1, 0, 1, 0, 1, 0);
    KEY(0); BTN(reset_btn, S(1, 0, 1, 0, 1, 0)); S(1, 0, 1, 0, 1, 0); NEED(1, 1);
    KEY(1); BTN(reset_btn, S(1, 200, 2, 1, 1, 0)); NEED(0, 0);
    /* 296. 전원이 들어올 때 이미 눌린 시험 버튼은 누름이 아님 */
    sbase(); in.saved_ok = 1; in.saved_lamp_a = 2; in.test_btn_a = 1; boot(); S(4000, IDLE); in.test_btn_a = 0;
}

/* 옆 차가 있을 때. A는 카드 1로 200을 받고 있다 */
static void guest(int load) { a_on(); in.car_b = 2; in.home_load_da = load; SKIP(150); KEY(1); }
#define ACHG(a) X(a, 2, 1, 1, 0)
#define AREST X(0, 4, 1, 1, 0)
static void service_charging(void)
{
    /* 297 */
    guest(0); BTN(test_btn_b, S2(1200, ACHG(200), XT)); S2(3, ACHG(200), XP);
    /* 298 */
    guest(50); BTN(test_btn_b, S2(1200, ACHG(190), XT)); for (int a = 191; a <= 200; a++) S2(1, ACHG(a), XP); S2(5, ACHG(200), XP);
    /* 299 */
    guest(50); BTN(test_btn_b, S2(1, ACHG(190), XT)); in.home_load_da = 180; S2(5, ACHG(60), XT); in.home_load_da = 181; S2(200, AREST, XT);
    in.home_load_da = 100; S2(100, AREST, XT); S2(3, ACHG(140), XT);
    /* 300, 시험하는 동안 A의 정지 버튼은 듣지 않는다. 세 번 되풀이해도 긴 쉼이 아님(4.3절) */
    guest(200);
    for (int k = 0; k < 4; k++) { BTN(test_btn_b, S2(1200, AREST, XT)); S2(3, ACHG(100), XP); }
    guest(200); BTN(test_btn_b, S2(5, AREST, XT)); BTN(stop_btn_a, S2(5, AREST, XT)); BTN(stop_btn_b, S2(1, ACHG(100), XP));
    /* 그 사이 집 여유가 6A 미만이 되면 시험도 끝난다 */
    guest(200); BTN(test_btn_b, S2(5, AREST, XT)); in.home_load_da = 241; S2(5, AREST, XP); in.home_load_da = 200; S2(100, AREST, XP); S2(1, ACHG(100), XP);
    /* 301 */
    base(); in.car_b = 2; in.home_load_da = 200; KEY(1); BTN(test_btn_b, S2(5, X(IDLE), XT)); TAP(1, S2(1, X(IDLE), XT));
    BTN(start_btn_a, S2(1, X(0, 4, 0, 1, 0), XT)); S2(1193, X(0, 4, 0, 1, 0), XT); S2(3, ACHG(100), XP);
    /* 시험 중 집 여유 120 이상이면 새 차가 바로 시작 */
    base(); in.car_b = 2; in.home_load_da = 180; KEY(1); BTN(test_btn_b, S2(5, X(IDLE), XT)); TAP(1, S2(1, X(IDLE), XT)); BTN(start_btn_a, S2(1, ACHG(60), XT));
    /* 302 */
    guest(0); PRIO_A(SKIP(1)); BTN(test_btn_b, S2(1200, ACHG(200), XT)); checks++; if (!last.prio_a) { printf("FAIL prio lost\n"); fails++; }
    guest(200); PRIO_A(SKIP(1)); BTN(test_btn_b, S2(1200, AREST, XT)); S2(1, ACHG(100), XP); checks++; if (!last.prio_a) { printf("FAIL prio lost\n"); fails++; }
    /* 313 */
    sbase(); in.car_b = 2; BTN(test_btn_b, S2(10, X(IDLE), XT)); BTN(test_btn_a, S2(5, X(TESTING), XT)); in.home_load_da = 180; S2(5, X(TESTING), XT);
    in.home_load_da = 181; S2(1, X(IDLE), XT); in.home_load_da = 0; S2(1179, X(IDLE), XT); S2(1, X(IDLE), XP);
    /* 옆이 시험 중이고 120 미만이면 시작하지 않음 */
    sbase(); in.car_b = 2; in.home_load_da = 181; BTN(test_btn_b, S2(10, X(IDLE), XT)); BTN(test_btn_a, S2(5, X(IDLE), XT));
    /* 옆 시험이 정지로 끝나는 주기에 누르면 시작 */
    S2(1, X(IDLE), XT);
    BTN(stop_btn_b, BTN(test_btn_a, S2(1, X(TESTING), XP)));
    /* 314 */
    guest(50); in.meas_a_da = 200; BTN(test_btn_b, S2(1200, ACHG(190), XT));
    guest(50); in.meas_a_da = 201; BTN(test_btn_b, S2(52, ACHG(190), XT)); S2(5, AREST, XT); BTN(start_btn_a, S2(1, ACHG(190), XT));
    /* 태양광 상한에서는 시험 전류를 빼지 않음 */
    guest(0); in.solar_on_a = 1; in.solar_spare_da = 100; S2(100, ACHG(100), XP); BTN(test_btn_b, S2(1200, ACHG(100), XT));
    /* 옆 차의 고장은 시험과 관계없음 */
    guest(0); BTN(test_btn_b, S2(5, ACHG(200), XT)); in.leak_a = 1; S2(1, X(0, 1, 0, 1, 0), XT); in.leak_a = 0; S2(600, X(0, 1, 0, 1, 0), XT); S2(1, ACHG(200), XT);

    /* 304 */
    free_on(); BTN(stop_btn_a, S(2, IDLE)); S(5, IDLE);
    free_on(); in.start_btn_a = 1; S(1, 200, 2, 1, 0, 0); BTN(stop_btn_a, S(1, IDLE)); S(5, IDLE); in.start_btn_a = 0;
    /* 대기 중 누른 채 정지: 재시작 예약 없음 */
    sbase(); in.car_a = 1; in.start_btn_a = 1; S(2, 0, 4, 0, 0, 0); BTN(stop_btn_a, S(1, IDLE)); S(5, IDLE); in.start_btn_a = 0;
    /* 305 */
    free_on(); KEY(0); S(1, IDLE); KEY(1); S(20, IDLE);
    /* 306 */
    free_on(); in.car_a = 3; S(3, 0, 3, 0, 0, 0); in.car_a = 2; S(3, IDLE);
    free_on(); in.car_a = 0; S(3, 0, 0, 0, 0, 0); in.car_a = 2; S(3, IDLE);
    free_on(); in.car_a = 1; S(3, IDLE); in.car_a = 2; S(3, IDLE);
    /* 307, 끝난 뒤 그 카드로 시작 */
    free_on(); TAP(1, S(3, 200, 2, 1, 0, 0)); S(3, 200, 2, 1, 0, 0); BTN(stop_btn_a, S(1, IDLE)); BTN(start_btn_a, S(3, 200, 2, 1, 1, 0));
    /* 쉬는 동안에도 잠겨 있고 정지가 듣는다 */
    free_on(); in.home_load_da = 241; S(5, 0, 4, 1, 0, 0); in.home_load_da = 0; S(100, 0, 4, 1, 0, 0); S(3, 200, 2, 1, 0, 0);
    free_on(); in.home_load_da = 241; S(5, 0, 4, 1, 0, 0); BTN(stop_btn_a, S(1, IDLE)); in.home_load_da = 0; S(200, IDLE);
    free_on(); in.home_load_da = 241; S(5, 0, 4, 1, 0, 0); KEY(0); S(1, IDLE); in.home_load_da = 0; S(200, IDLE);
    /* 대기 60초 */
    sbase(); in.car_a = 1; in.sched_on_a = 1; in.sched_start_a_min = 1380; in.sched_end_a_min = 420; in.clock_min = 720;
    BTN(start_btn_a, S(601, 0, 4, 0, 0, 0)); S(3, IDLE);
    /* 310, 셋째 고장도 센다 */
    free_on(); in.leak_a = 1; S(1, IDLE); in.leak_a = 0; S(600, IDLE); S(3, 200, 2, 1, 0, 0);
    free_on(); in.leak_a = 1; S(1, IDLE); in.leak_a = 0; S(50, IDLE); BTN(stop_btn_a, S(1, IDLE)); S(800, IDLE);
    free_on(); in.leak_a = 1; S(1, IDLE); in.leak_a = 0; KEY(0); S(1, IDLE); KEY(1); S(800, IDLE);
    free_on(); for (int k = 0; k < 3; k++) { in.leak_a = 1; S(1, IDLE); in.leak_a = 0; if (k < 2) { S(600, IDLE); S(1, 200, 2, 1, 0, 0); } }
    NEED(1, 1); S(1000, IDLE); NEED(1, 1); BTN(reset_btn, S(1, 200, 2, 1, 0, 0));
    /* 311, 312 */
    free_on(); BTN(test_btn_a, S(3, 200, 2, 1, 0, 0));
    sbase(); TAP(1, S(1, IDLE)); BTN(start_btn_a, S(1, 200, 2, 1, 1, 0)); BTN(stop_btn_a, S(3, 200, 2, 1, 1, 0)); KEY(0); S(5, 200, 2, 1, 1, 0);
    TAP(1, S(3, IDLE));
    /* 카드 없는 정비 충전도 보통 차처럼 옆 시험에 나눠 준다. 우선도 걸리고 열쇠를 되돌리면 풀린다 */
    free_on(); in.car_b = 2; in.home_load_da = 200; SKIP(1); BTN(test_btn_b, S2(1200, X(0, 4, 1, 0, 0), XT)); S2(1, X(100, 2, 1, 0, 0), XP);
    free_on(); PRIO_A(S(1, 200, 2, 1, 0, 0)); checks++; if (!last.prio_a) { printf("FAIL no prio\n"); fails++; }
    KEY(0); S(1, IDLE); checks++; if (last.prio_a) { printf("FAIL prio kept\n"); fails++; }
    /* 태양광 모드는 정비 충전에도 적용 */
    sbase(); in.solar_on_a = 1; in.solar_spare_da = 100; BTN(start_btn_a, S(3, 100, 2, 1, 0, 0)); BTN(stop_btn_a, S(1, IDLE)); in.solar_spare_da = 0; BTN(start_btn_a, S(3, 0, 4, 0, 0, 0));
}

static void nights(int clock) { in.sched_on_a = 1; in.sched_start_a_min = 1380; in.sched_end_a_min = 420; in.clock_min = clock; }
static void service_sched(void)
{
    /* 308 */
    for (int k = 0; k < 2; k++) {
        sbase(); nights(k ? 9999 : 720); BTN(start_btn_a, S(3, 200, 2, 1, 0, 0)); BTN(stop_btn_a, S(1, IDLE)); S(3, IDLE);
        KEY(0); BTN(start_btn_a, S(3, IDLE));
    }
    /* 309 */
    ex151(); KEY(1); BTN(start_btn_a, S(3, 200, 2, 1, 1, 0)); BTN(stop_btn_a, S(3, 200, 2, 1, 1, 0)); KEY(0); S(3, 0, 4, 1, 1, 0);
    in.clock_min = 1380; S(3, 200, 2, 1, 1, 0); in.clock_min = 420; S(3, 0, 4, 1, 1, 0);
    /* 정지로 건너뛰기로 한 예약은 정비 충전을 거쳐도 건너뛴다(밤 전에, 그리고 밤이 된 뒤 열쇠를 되돌림) */
    for (int k = 0; k < 2; k++) {
        ex151(); BTN(stop_btn_a, SKIP(2)); SKIP(2); KEY(1); BTN(start_btn_a, S(3, 200, 2, 1, 1, 0));
        if (k == 0) { KEY(0); S(3, 0, 4, 1, 1, 0); in.clock_min = 1380; S(5, 0, 4, 1, 1, 0); }
        else { in.clock_min = 1380; S(3, 200, 2, 1, 1, 0); KEY(0); S(3, 200, 2, 1, 1, 0); }
        in.clock_min = 420; S(3, 0, 4, 1, 1, 0); in.clock_min = 1380; S(3, 200, 2, 1, 1, 0);
    }
    /* 정비 충전인 채 밤이 다 지나도 건너뛰기는 그 밤에 쓰여, 다음 밤에는 저절로 충전한다 */
    ex151(); BTN(stop_btn_a, SKIP(2)); SKIP(2); KEY(1); BTN(start_btn_a, S(3, 200, 2, 1, 1, 0)); in.clock_min = 1380; S(3, 200, 2, 1, 1, 0);
    in.clock_min = 420; S(3, 200, 2, 1, 1, 0); KEY(0); S(3, 0, 4, 1, 1, 0); in.clock_min = 1380; S(3, 200, 2, 1, 1, 0);
    /* 정비 충전이 손님 예약 중에 끝 시각을 지나면, 열쇠를 되돌릴 때 끊긴다. 손님의 예약 충전은 정비 모드여도 끝 시각에 끝난다 */
    ex151(); in.clock_min = 1380; S(1, 200, 2, 1, 1, 0); KEY(1); S(5, 200, 2, 1, 1, 0); in.clock_min = 420; S(5, 0, 4, 1, 1, 0);
    BTN(start_btn_a, S(3, 200, 2, 1, 1, 0)); KEY(0); S(1, 0, 4, 1, 1, 0);
    /* 예약 시간 안의 시험: 끝난 다음 주기에 대기 카드로 저절로 시작 */
    sbase(); nights(0); BTN(test_btn_a, S(5, TESTING)); TAP(1, S(1, TESTING)); S(1194, TESTING); S(1, IDLE); S(3, 200, 2, 1, 1, 0);
    /* 예약 연장, 되살릴 카드: 밤에 멈춘 사람의 커넥터를 시험해도 다음 날 예약은 살아 있음 */
    ex151(); in.clock_min = 1380; S(1, 200, 2, 1, 1, 0); TAP(1, S(1, IDLE)); KEY(1); BTN(test_btn_a, S(3, TESTING)); in.clock_min = 420; S(1197, TESTING);
    S(1, IDLE); S(1, 0, 4, 0, 1, 0); KEY(0); in.clock_min = 1380; S(3, 200, 2, 1, 1, 0);
}

static void service_edges(void)
{
    /* 같은 주기에 카드를 떼며(해제) 시험을 누르면 쉬는 커넥터이므로 시험 */
    a_on(); KEY(1); TAP(1, BTN(test_btn_a, S(1, TESTING)));
    /* 같은 주기에 카드를 해제하며 시작하면 카드 없는 정비 충전 */
    a_on(); KEY(1); TAP(1, BTN(start_btn_a, S(3, 200, 2, 1, 0, 0)));
    /* 두 시작을 함께: B는 30초 양보 */
    sbase(); in.car_b = 2; BTN(start_btn_a, BTN(start_btn_b, SKIP(1))); SKIP(400);
    checks++; if (last.offer_a_da != 150 || last.offer_b_da != 150 || last.user_a || last.user_b) { printf("FAIL both free\n"); fails++; }
    /* 정전 뒤 5분은 정비 충전으로도 줄지 않고, 시험은 바로 된다 */
    power(); in.home_load_da = 0; in.saved_user_a = 0; KEY(1); S(5, IDLE); BTN(test_btn_a, S(1200, TESTING)); S(1, IDLE);
    /* 카드 없는 정비 충전은 정전 뒤 이어 하지 않음 */
    power(); in.saved_user_a = 0; KEY(1); S(4000, IDLE);
    /* 리셋 대기 중에는 시작도 시험도 안 됨 */
    power(); in.saved_user_a = 0; in.saved_lamp_a = 1; in.saved_fault_a = 1; in.saved_need_reset_a = 1; KEY(1);
    S(700, IDLE); BTN(test_btn_a, S(1, IDLE)); BTN(start_btn_a, S(1, IDLE)); NEED(1, 1); BTN(reset_btn, S(1, IDLE)); NEED(0, 0); BTN(test_btn_a, S(1, TESTING));
}

/* A와 B를 바꾸면 달라지는 것. 303: 함께 누르면 A만, 함께 하다 모자라지면 B를 끝낸다 */
static void service_order(void)
{
    for (int load = 180; load <= 181; load++) {
        sbase(); in.car_b = 2; in.home_load_da = load; BTN(test_btn_a, BTN(test_btn_b, SKIP(1)));
        if (load == 180) { S2(1199, X(TESTING), XT); S2(1, X(IDLE), XP); } else { S2(1199, X(TESTING), XP); S2(1, X(IDLE), XP); }
    }
    sbase(); in.car_b = 2; BTN(test_btn_a, BTN(test_btn_b, S2(5, X(TESTING), XT))); in.home_load_da = 181; S2(1, X(TESTING), XP);
}

/* 무작위: 시험은 정한 이유로만 끊기고, 집 한도를 지키며, 옆 차는 여유가 있는 한 시험 때문에 끊기지 않는다 */
static void invariants_service(void)
{
    ctrl_out_t o, p = {0};
    ctrl_in_t q;
    long tests = 0, full = 0, beside = 0, freed = 0, resets = 0, yielded = 0;
    int age[2] = {0, 0}, good = 0;
    srand(11 + swapped); reset(); q = in; in.home_limit_da = 300; in.clock_min = 700;
    in.sched_start_a_min = in.sched_start_b_min = 1380; in.sched_end_a_min = in.sched_end_b_min = 420;
    for (long i = 0; i < 4000000; i++) {
        if (rand() % 8000 == 0) in.service_key = rand() % 4 > 0;
        if (rand() % 20000 == 0) in.car_a = rand() % 4; else if (rand() % 1000 == 0) in.car_a = 2;
        if (rand() % 20000 == 0) in.car_b = rand() % 4; else if (rand() % 1000 == 0) in.car_b = 2;
        in.start_btn_a = rand() % 3000 == 0; in.start_btn_b = rand() % 3000 == 0;
        in.stop_btn_a = rand() % 4000 == 0; in.stop_btn_b = rand() % 4000 == 0;
        in.test_btn_a = rand() % 1000 == 0; in.test_btn_b = rand() % 1000 == 0;
        in.prio_btn_a = rand() % 5000 == 0; in.prio_btn_b = rand() % 5000 == 0;
        in.card_id = rand() % 2000 ? 0 : 1 + rand() % 3;
        in.leak_a = rand() % 8000 == 0; in.leak_b = rand() % 8000 == 0; in.reset_btn = rand() % 2000 == 0;
        if (rand() % 1500 == 0) in.home_load_da = rand() % 20 ? rand() % 250 : 1001;
        if (rand() % 3000 == 0) in.solar_spare_da = rand() % 300;
        if (rand() % 20000 == 0) in.solar_on_a = rand() % 2;
        if (rand() % 20000 == 0) in.solar_on_b = rand() % 2;
        if (rand() % 20000 == 0) in.sched_on_a = rand() % 2;
        if (rand() % 20000 == 0) in.sched_on_b = rand() % 2;
        if (rand() % 5000 == 0) in.cable_a_da = 50 + rand() % 200;
        if (rand() % 5000 == 0) in.cable_b_da = 50 + rand() % 200;
        if (rand() % 50 == 0) in.clock_min = (in.clock_min + 1) % 1440;
        step(&in, &o); checks++;
        const int load_ok = in.home_load_da <= 1000;
        if (load_ok) good = in.home_load_da;
        const int room = 300 - good, key = in.service_key, out = in.clock_min >= 420 && in.clock_min < 1380;
        const int t[2] = {o.test_on_a, o.test_on_b}, pt[2] = {p.test_on_a, p.test_on_b};
        const int on[2] = {o.relay_a, o.relay_b}, pon[2] = {p.relay_a, p.relay_b};
        const int offer[2] = {o.offer_a_da, o.offer_b_da}, poffer[2] = {p.offer_a_da, p.offer_b_da};
        const int user[2] = {o.user_a, o.user_b}, puser[2] = {p.user_a, p.user_b};
        const int lamp[2] = {p.lamp_a, p.lamp_b}, stop[2] = {in.stop_btn_a, in.stop_btn_b};
        const int fault[2] = {o.fault_a, o.fault_b}, prio[2] = {o.prio_a, o.prio_b};
        const int nr[2] = {o.need_reset_a, o.need_reset_b}, pnr[2] = {p.need_reset_a, p.need_reset_b};
        const int car[2] = {in.car_a, in.car_b}, cable[2] = {in.cable_a_da, in.cable_b_da};
        const int sched[2] = {in.sched_on_a, in.sched_on_b}, solar[2] = {in.solar_on_a, in.solar_on_b};
        const int start[2] = {in.start_btn_a, in.start_btn_b};
        const int edge[2] = {in.test_btn_a && !q.test_btn_a, in.test_btn_b && !q.test_btn_b};
        int keep[2], ok = !(on[0] || on[1]) || offer[0] + offer[1] <= room;
        for (int k = 0; k < 2; k++) keep[k] = pt[k] && key && !stop[k] && !fault[k] && age[k] + 1 < 1200 && room >= 60;
        if (keep[0] && keep[1] && room < 120) {
            const int late = age[0] == age[1] ? (swapped ? 0 : 1) : (age[0] < age[1] ? 0 : 1);
            keep[late] = 0;
        }
        for (int k = 0; k < 2; k++) {
            const int j = 1 - k;
            if (pt[k]) {
                ok = ok && t[k] == keep[k];
                full += !t[k] && age[k] + 1 == 1200;
            } else {
                const int may = edge[k] && key && !stop[k] && !fault[k] && load_ok && room >= 60 + 60 * keep[j]
                             && (car[k] == 0 || cable[k] >= 60) && user[k] == 0;
                /* 요청이 없음이 확실함 */
                const int sure = may && puser[k] == 0 && (lamp[k] == 0 || lamp[k] == 1 || lamp[k] == 3)
                              && !(p.fault_a && k == 0) && !(p.fault_b && k == 1) && !start[k] && (room >= 120 || !edge[j]);
                ok = ok && (!t[k] || may) && (!sure || t[k]);
                tests += t[k];
            }
            age[k] = t[k] ? (pt[k] ? age[k] + 1 : 0) : 0;
            /* 카드가 없거나 예약 시간 밖이면 정비 모드에서만 충전 */
            ok = ok && (!on[k] || key || (user[k] && (!sched[k] || !out || prio[k])));
            freed += on[k] && !t[k] && !user[k];
            if (on[k] && pon[k] && !t[k] && !pt[k] && user[k] && user[k] == puser[k]) ok = ok && offer[k] <= poffer[k] + 1;
            ok = ok && (t[k] || offer[k] <= cable[k]);
            /* 손님 차는 여유가 있는 한 옆의 시험 때문에 끊기지 않고, 그 사이이면 쉰다 */
            if (t[j] && pon[k] && !pt[k] && puser[k] && car[k] == 2 && cable[k] >= 60 && !in.card_id && !fault[k]
                && !sched[k] && !solar[k] && load_ok) {
                ok = ok && on[k] == (room >= 120); beside++; yielded += room < 120;
            }
            ok = ok && (!pnr[k] || nr[k] == !(key && in.reset_btn && !q.reset_btn && !(k ? in.leak_b : in.leak_a)));
            resets += pnr[k] && !nr[k];
        }
        p = o; q = in;
        if (!ok) { printf("FAIL invariant_service at %ld (swap %d): %d/%d %d/%d room %d\n", i, swapped, offer[0], t[0], offer[1], t[1], room); fails++; return; }
    }
    if (tests < 200 || full < 50 || beside < 1000 || yielded < 10 || freed < 1000 || resets < 5) {
        printf("FAIL: service rarely exercised %ld %ld %ld %ld %ld %ld\n", tests, full, beside, yielded, freed, resets); fails++;
    }
}

int main(int argc, char **argv)
{
    const int part = argc > 1 ? atoi(argv[1]) : -1;
    for (swapped = 0; swapped < 2; swapped++) {
        if (part >= 0 && part != swapped) continue;
        examples();
        extras();
        home_examples();
        long_rest();
        invariants();
        two_examples();
        joining_ends();
        two_rests();
        bug_refill();
        invariants2();
        sched_examples();
        sched_two();
        bug_skip();
        bug_drop();
        invariants_sched();
        autocard = 0;
        card_examples();
        card_sched();
        bug_night_stop();
        fault_examples();
        fault_sched();
        bug_replug();
        invariants_fault();
        solar_one();
        solar_two();
        bug_solar_day();
        bug_solar_first();
        invariants_solar();
        prio_two();
        prio_one();
        invariants_prio(0);
        invariants_prio(1);
        autocard = 1;
    }
    swapped = 0;
    if (part < 0 || part == 2) {
        turns();
        bug_together();
        sched_together();
        autocard = 0;
        card_order();
        fault_both();
        solar_order();
        prio_order();
    }
    if (part < 0 || part == 3 || part == 4) {
        autocard = 0;
        for (swapped = 0; swapped < 2; swapped++) {
            if (part >= 0 && part != 3 + swapped) continue;
            outage_one();
            outage_sched();
            outage_two();
            outage_model();
            outage_random();
        }
        swapped = 0;
        if (part != 4) outage_order();
    }
    if (part < 0 || part == 5 || part == 6) {
        autocard = autokey = 0;
        for (swapped = 0; swapped < 2; swapped++) {
            if (part >= 0 && part != 5 + swapped) continue;
            service_tests();
            service_charging();
            service_sched();
            service_edges();
            invariants_service();
        }
        swapped = 0;
        service_order();
    }
    printf("%d checks, %d failures\n", checks, fails);
    return fails != 0;
}

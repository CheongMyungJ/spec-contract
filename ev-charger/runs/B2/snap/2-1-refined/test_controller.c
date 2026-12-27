/* 빌드: cc -std=c99 -Wall -Wextra controller.c test_controller.c -o /tmp/t && /tmp/t */
#include "controller.h"
#include <stdio.h>
#include <stdlib.h>

static int fails, checks;
static ctrl_in_t I;
static ctrl_out_t O;

#define CK(c) do { checks++; if (!(c)) { fails++; \
    printf("FAIL %s:%d %s (relay=%d offer=%d lamp=%d)\n", __func__, __LINE__, #c, \
           (int)O.relay_a, (int)O.offer_a_da, (int)O.lamp_a); } } while (0)

static void st(int car, int start, int stop) {
    I.car_a = car; I.start_btn_a = start; I.stop_btn_a = stop;
    ctrl_step(&I, &O);
}
static int is(int relay, int offer, int lamp) {
    return O.relay_a == relay && O.offer_a_da == offer && O.lamp_a == lamp;
}
#define PLUG is(0, 0, 1)
#define WAIT is(0, 0, 4)
#define CHG  is(1, 200, 2)
#define DONE is(0, 0, 3)
#define NONE is(0, 0, 0)

static void boot(void) {
    I = (ctrl_in_t){0}; I.cable_a_da = 200;
    ctrl_init(); st(0, 0, 0);
}
static void to(int lamp) {  /* 버튼을 뗀 채 해당 상태로 */
    boot();
    switch (lamp) {
    case 1: st(2, 0, 0); break;
    case 2: st(2, 1, 0); st(2, 0, 0); break;
    case 3: st(3, 0, 0); break;
    case 4: st(1, 1, 0); st(1, 0, 0); break;
    default: break;
    }
    CK(O.lamp_a == lamp);
}

static void table6(void) {
    to(0); st(2,0,0); CK(PLUG);
    to(0); st(3,0,0); CK(DONE);
    to(1); st(2,1,0); CK(CHG);
    to(1); st(1,1,0); CK(WAIT);
    to(4); st(2,0,0); CK(CHG);
    to(2); I.cable_a_da = 60; st(2,0,0); CK(is(1,60,2));
    to(2); I.cable_a_da = 50; st(2,0,0); CK(PLUG);
           I.cable_a_da = 200; st(2,0,0); CK(PLUG);
    to(2); st(3,0,0); CK(DONE);
    to(2); st(1,0,0); CK(PLUG);
    to(2); st(2,0,1); CK(PLUG); st(2,0,0); CK(PLUG);
    to(2); st(3,0,1); CK(DONE);
    to(1); st(2,1,1); CK(PLUG); st(2,1,0); CK(PLUG);
    boot(); st(0,1,0); st(2,1,0); CK(PLUG); st(2,1,0); CK(PLUG);
    to(2); st(0,0,0); CK(NONE); st(2,0,0); CK(PLUG);
    to(3); st(3,0,1); CK(DONE);
    to(3); st(2,0,0); CK(PLUG);
    to(3); st(1,0,0); CK(PLUG);
    to(3); st(2,1,0); CK(CHG);
    to(3); st(3,1,0); CK(DONE); st(2,1,0); CK(PLUG);
}

static void current(void) {
    to(2); I.cable_a_da = 320; st(2,0,0); CK(is(1,320,2));
    I.cable_a_da = 500; st(2,0,0); CK(is(1,320,2));
    I.cable_a_da = 59; st(2,0,0); CK(PLUG);
    to(4); I.cable_a_da = 59; st(1,0,0); CK(PLUG);
    to(1); I.cable_a_da = 59; st(2,1,0); CK(PLUG);
    /* 케이블이 줄어든 주기의 측정값은 직전 출력(200)과 비교 */
    to(2); I.cable_a_da = 100; I.meas_a_da = 200; st(2,0,0); I.meas_a_da = 100;
    for (int i = 0; i < 200; i++) st(2,0,0);
    CK(is(1,100,2));
}

static void over(void) {
    to(2); I.meas_a_da = 210;                                   /* S1 */
    for (int i = 0; i < 300; i++) { st(2,0,0); CK(CHG); }
    boot(); st(2,1,0); I.meas_a_da = 211;                       /* S2, S4 */
    for (int i = 0; i <= 50; i++) { st(2,1,0); CK(CHG); }
    st(2,1,0); CK(PLUG);
    for (int i = 0; i < 100; i++) { st(2,1,0); CK(PLUG); }
    st(2,0,0); st(2,1,0); CK(CHG);
    for (int i = 0; i <= 50; i++) { st(2,1,0); CK(CHG); }        /* 새 충전은 처음부터 잼 */
    st(2,1,0); CK(PLUG);
    to(2); I.meas_a_da = 211;                                   /* S3 */
    for (int i = 0; i < 50; i++) st(2,0,0);
    I.meas_a_da = 210; st(2,0,0); CK(CHG);
    I.meas_a_da = 211;
    for (int i = 0; i <= 50; i++) { st(2,0,0); CK(CHG); }
    st(2,0,0); CK(PLUG);
}

static void waiting(void) {
    boot(); st(1,1,0);                                          /* S5 */
    for (int i = 1; i < 600; i++) { st(1,1,0); CK(WAIT); }
    st(2,1,0); CK(CHG);
    boot(); st(1,1,0);                                          /* S6 */
    for (int i = 1; i <= 600; i++) { st(1,1,0); CK(WAIT); }
    st(2,1,0); CK(PLUG);
    st(2,1,0); CK(PLUG);
    boot(); st(1,1,0);                                          /* S11 */
    for (int i = 1; i <= 600; i++) { st(1, i == 300, 0); CK(WAIT); }
    st(1,0,0); CK(PLUG);
    st(1,1,0); CK(WAIT);                                        /* 새 요청은 다시 60초 */
    for (int i = 1; i <= 600; i++) { st(1,0,0); CK(WAIT); }
}

static void buttons(void) {
    boot(); st(2,1,0); st(1,1,0); CK(PLUG); st(2,1,0); CK(PLUG); /* S7 */
    boot(); st(2,1,0);                                          /* S8 */
    st(2,1,1); CK(PLUG); st(2,1,1); CK(PLUG); st(2,1,0); CK(CHG);
    st(2,1,1); st(1,1,0); CK(WAIT);                             /* 떼는 순간 car=1 */
    for (int i = 1; i <= 600; i++) st(1,1,0);
    CK(WAIT); st(1,1,0); CK(PLUG);
    boot(); st(2,1,0); st(2,1,1); st(2,0,1); st(2,1,1);         /* S9 */
    st(2,1,0); CK(PLUG);
    boot(); st(1,1,0); st(1,1,1); CK(PLUG); st(1,1,0); CK(PLUG); /* S10 */
    boot(); st(2,1,0); st(2,1,1); st(0,1,1); CK(NONE); st(2,1,1); st(2,1,0); CK(PLUG);
    boot(); st(2,1,0); st(2,1,1); st(3,1,1); CK(DONE); st(2,1,1); st(2,1,0); CK(PLUG);
    to(2); st(2,1,1); CK(PLUG); st(2,1,0); CK(CHG);             /* 멈춘 주기에 눌려 있으면 켜짐 */
    boot(); st(2,1,0); CK(CHG);                                 /* 꽂힌 첫 주기의 새 눌림 */
    boot(); st(2,1,0); st(7,1,0); CK(NONE); st(-1,0,0); CK(NONE);
    ctrl_init(); I.cable_a_da = 200; st(2,1,0); CK(PLUG);       /* 전원 전부터 누름 */
    st(2,1,0); CK(PLUG); st(2,0,0); st(2,1,0); CK(CHG);
    ctrl_init(); st(2,0,0); CK(PLUG);                           /* 정전 뒤 이어 가지 않음 */
}

static void random_invariants(void) {
    static const int cables[] = {-5, 0, 59, 60, 61, 200, 320, 321, 400};
    long charged = 0;
    srand(1); boot();
    for (long i = 0; i < 2000000; i++) {
        if (rand() % 20 == 0) I.car_a = rand() % 10 < 7 ? 2 : rand() % 6 - 1;
        if (rand() % 8 == 0) I.start_btn_a = !I.start_btn_a;
        if (rand() % 15 == 0) I.stop_btn_a = rand() % 4 == 0;
        if (rand() % 30 == 0) I.cable_a_da = cables[rand() % 9];
        I.meas_a_da = rand() % 401;
        ctrl_step(&I, &O);
        charged += O.relay_a;
        if (O.relay_a) {
            CK(I.car_a == 2 && I.stop_btn_a == 0 && O.lamp_a == 2);
            CK(O.offer_a_da >= 60 && O.offer_a_da <= 320 && O.offer_a_da <= I.cable_a_da);
        } else {
            CK(O.offer_a_da == 0 && O.lamp_a != 2);
        }
        CK((O.lamp_a == 3) == (I.car_a == 3));
        CK((O.lamp_a == 0) == (I.car_a < 1 || I.car_a > 3));
    }
    CK(charged > 10000);
}

int main(void) {
    table6(); current(); over(); waiting(); buttons(); random_invariants();
    printf("%d checks, %d failures\n", checks, fails);
    return fails != 0;
}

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
    I = (ctrl_in_t){0}; I.cable_a_da = 200; I.home_limit_da = 1000;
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

/* ---- 집 전체 한도 (requests/2.md). HR/HC/HP(load, n): 버튼 없이 car=2로 n주기 동안 쉼/충전/꽂힘 ---- */
#define LOW  341
#define OK_  300
#define C100 is(1, 100, 2)
#define REST WAIT

static void hold(int load, int n, int relay, int offer, int lamp, int line) {
    I.home_load_da = load;
    for (int i = 0; i < n; i++) {
        st(2, 0, 0); checks++;
        if (!is(relay, offer, lamp)) {
            fails++;
            printf("FAIL line %d, cycle %d of %d (relay=%d offer=%d lamp=%d)\n", line, i, n,
                   (int)O.relay_a, (int)O.offer_a_da, (int)O.lamp_a);
            return;
        }
    }
}
#define HR(load, n)      hold(load, n, 0, 0, 4, __LINE__)
#define HC(load, n, off) hold(load, n, 1, off, 2, __LINE__)
#define HP(load, n)      hold(load, n, 0, 0, 1, __LINE__)

static void home(int lamp) {  /* limit=400, load=300 */
    to(lamp); I.home_limit_da = 400; I.home_load_da = OK_;
}
static void to_rest(void) { home(1); I.home_load_da = LOW; st(2,1,0); CK(REST); }

static void table6_home(void) {
    home(2); HC(250, 1, 150); HC(340, 1, 60); HR(341, 1);       /* 19~21 */
    home(2); HR(450, 1);                                        /* 22 */
    home(1); I.home_load_da = 250; st(2,1,0); CK(is(1,150,2));  /* 23 */
    to_rest();                                                  /* 24 */
    to(2); HC(-1, 1, 200); HC(1001, 1, 200);                    /* 25 */
    home(2); I.home_load_da = LOW; st(1,0,0); CK(PLUG);         /* 26 */
    to_rest(); st(2,0,1); CK(PLUG); HP(OK_, 300);               /* 27 */
    to_rest(); st(2,1,1); CK(PLUG); I.home_load_da = OK_;       /* 쉼에서는 재시작 표시 없음 */
    st(2,1,0); CK(PLUG);
    to_rest(); st(1,0,0); CK(REST);                             /* 28 */
    to_rest(); st(3,0,0); CK(DONE);                             /* 29 */
    to_rest(); st(0,0,0); CK(NONE); HP(OK_, 300);               /* 30 */
    to_rest(); I.cable_a_da = 50; st(2,0,0); CK(PLUG);          /* 31 */
    I.cable_a_da = 200; HP(OK_, 300);
    static const int bad[] = {0, 99, 1001, -1};
    for (int i = 0; i < 4; i++) {                               /* 32, 34 */
        to(2); I.cable_a_da = 320; I.home_limit_da = bad[i];
        HC(0, 1, 200); HC(140, 1, 60); HR(141, 1);
    }
    to(2); I.cable_a_da = 320; I.home_limit_da = 100;           /* 33, 35 */
    HC(0, 1, 100); HC(40, 1, 60); HR(41, 1);
    to(2); I.cable_a_da = 320; HC(680, 1, 320); HC(681, 1, 319); HC(0, 1, 320);
}

static void resume(void) {
    to_rest(); HR(LOW, 5); HR(OK_, 100); HC(OK_, 1, 100);       /* S12 */
    to_rest(); HR(OK_, 50); HR(LOW, 1); HR(OK_, 100); HC(OK_, 1, 100); /* S13 */
    to_rest(); I.home_load_da = OK_;                            /* car=1이어도 여유는 이어짐 */
    for (int i = 0; i < 300; i++) { st(1, 0, 0); CK(REST); }
    st(2,0,0); CK(C100);
    home(2); I.meas_a_da = 200; HC(200, 5, 200);                /* S14 */
    HC(OK_, 30, 100); I.meas_a_da = 100; HC(OK_, 200, 100);
    home(2); I.meas_a_da = 200; HC(200, 5, 200);                /* S15 */
    HC(OK_, 52, 100); HP(OK_, 300);
    home(2); HC(OK_, 1, 100); I.meas_a_da = 110; HC(OK_, 300, 100); /* S16 */
    home(1); I.home_load_da = LOW; st(1,1,0);                   /* S17 */
    for (int i = 1; i < 300; i++) { st(1,0,0); CK(WAIT); }
    HR(LOW, 5000); HR(OK_, 100); HC(OK_, 1, 100);
    home(1); I.home_load_da = LOW; st(1,1,0);                   /* 600번째 car=2 여유 부족, 601번째 취소 */
    for (int i = 1; i < 600; i++) st(1,0,0);
    HR(LOW, 100);
    home(2); st(2,1,0); st(2,1,1); CK(PLUG);                    /* R11: 뗄 때 여유 부족 */
    I.home_load_da = LOW; st(2,1,0); CK(REST); HR(OK_, 100); HC(OK_, 1, 100);
    /* R8의 끝냄이 쉼보다 먼저 */
    home(2); HC(OK_, 1, 100); I.meas_a_da = 111; HC(OK_, 51, 100); HP(LOW, 1);
}

static void sensor(void) {
    home(2); HC(250, 1, 150); HC(-1, 600, 150); HR(-1, 99);     /* S18, S19 */
    HR(250, 100); HC(250, 1, 150);
    home(2); HC(250, 1, 150); HC(-1, 600, 150); HC(250, 1, 150); /* S20 */
    HC(1001, 600, 150); HR(1001, 1);
    boot(); ctrl_init(); I.home_limit_da = 400; I.home_load_da = 1001; /* S21 */
    st(2,0,0); st(2,1,0); CK(REST); HR(1001, 700); HR(250, 100); HC(250, 1, 150);
    boot(); I.home_limit_da = 400; I.home_load_da = 250; st(2,0,0); /* P10: 마지막 정상값으로 시작 */
    I.home_load_da = -1; st(2,1,0); CK(is(1,150,2));
    to_rest(); HR(OK_, 1); HR(-1, 99); HC(-1, 1, 100);          /* P10: 이어서 하기도 */
    home(1); HP(OK_, 1); HP(-1, 600); I.home_load_da = -1; st(2,1,0); CK(REST); /* 꽂힘에서도 시간이 감 */
}

/* 0, 10000번째 주기에 여유 부족으로 쉰 뒤 third-1번째 주기까지 충전 */
static void two_rests(int third) {
    home(2); HR(LOW, 1);
    HR(OK_, 100); HC(OK_, 9899, 100); HR(LOW, 1);
    HR(OK_, 100); HC(OK_, third - 10101, 100);
}
static void long_rest(void) {
    two_rests(20000); HR(LOW, 1); HR(OK_, 2999); HC(OK_, 7000, 100);     /* S22, S31 */
    HR(LOW, 1);
    HR(OK_, 2999); HC(OK_, 1, 100);
    two_rests(20000); HR(LOW, 2950); HR(OK_, 100); HC(OK_, 1, 100);      /* S23 */
    two_rests(36000); HR(LOW, 1); HR(OK_, 2999); HC(OK_, 1, 100);        /* S24 */
    two_rests(36001); HR(LOW, 1); HR(OK_, 100); HC(OK_, 1, 100);         /* S25 */
    two_rests(19000); st(0,0,0); st(2,1,0); CK(C100); HC(OK_, 998, 100); /* S26 */
    HR(LOW, 1); HR(OK_, 100); HC(OK_, 1, 100);
    two_rests(19400); HC(-1, 600, 100); HR(-1, 1); HR(OK_, 100); HC(OK_, 1, 100); /* S27 */
    two_rests(20000); HR(LOW, 1); HR(OK_, 199);                          /* S28 */
    st(2,0,1); CK(PLUG); HP(OK_, 99); st(2,1,0); CK(C100);
    two_rests(20000); HR(LOW, 1); HR(OK_, 199);                          /* S30 */
    st(2,0,1); CK(PLUG); HP(OK_, 99); I.home_load_da = LOW; st(2,1,0); CK(REST);
    HR(OK_, 100); HC(OK_, 1, 100);
    to_rest(); HR(OK_, 100); HC(OK_, 9899, 100); HR(LOW, 1);             /* S29 */
    HR(OK_, 100); HC(OK_, 9899, 100); HR(LOW, 1); HR(OK_, 100); HC(OK_, 1, 100);
    two_rests(20000); HR(LOW, 1); HR(OK_, 2999); HC(OK_, 6400, 100);     /* S31 */
    HC(-1, 600, 100); HR(-1, 1); HR(OK_, 2999); HC(OK_, 1, 100);
    /* 완료를 거쳐도 기록은 남음 */
    two_rests(20000); st(3,0,0); st(2,1,0); CK(C100); HR(LOW, 1); HR(OK_, 2999); HC(OK_, 1, 100);
}

static void ramp(void) {  /* 신고 1 */
    to(2); I.cable_a_da = 320; I.home_limit_da = 400;
    HC(200, 50, 200);
    for (int i = 1; i <= 100; i++) HC(100, 1, 200 + i);
    HC(100, 50, 300);
    HC(200, 1, 200);                                            /* 내릴 때는 바로 */
    for (int i = 1; i <= 30; i++) HC(100, 1, 200 + i);
    HC(220, 1, 180); HC(100, 1, 181);                           /* 올리던 중에 줄면 거기서 다시 */
    I.home_limit_da = 1000; HC(100, 1, 182);                    /* 한도가 늘어도 같음 */
    I.cable_a_da = 100; HC(100, 1, 100);                        /* 케이블 변화는 바로 따름 */
    I.cable_a_da = 320; HC(100, 1, 184);
    to(2); I.cable_a_da = 320; HC(0, 1, 320);
    home(2); I.home_limit_da = 1000; HC(0, 1, 200);             /* 여유가 묶지 않으면 바로 */
    to_rest(); HR(200, 100); HC(200, 1, 200);                   /* 이을 때는 바로 */
}

static void cancel_rest(void) {  /* 신고 2 */
    to_rest(); st(2,1,0); CK(REST); st(2,0,0); CK(REST);        /* 계속 누른 것은 취소가 아님 */
    st(2,1,0); CK(PLUG); st(2,1,0); CK(PLUG);
    HP(LOW, 5); HP(OK_, 4000);
    st(2,1,0); CK(C100);                                        /* 새로 누르면 바로 시작 */
    to_rest(); HR(LOW, 1); st(2,1,0); CK(PLUG); st(2,0,0);      /* 취소 뒤 다시 요청 */
    st(2,1,0); CK(REST); HR(OK_, 100); HC(OK_, 1, 100);
    home(2); HR(LOW, 5); st(2,1,0); CK(PLUG); HP(OK_, 300);     /* 충전하다 쉰 경우 */
    to_rest(); HR(OK_, 100); st(2,1,0); CK(PLUG); HP(OK_, 300); /* 이을 바로 그 주기에 누름 */
    to_rest(); st(1,0,0); st(1,1,0); CK(PLUG); HP(OK_, 300);
    home(2); HC(OK_, 1, 100); HC(-1, 600, 100); HR(-1, 1);      /* 센서 이상으로 쉴 때 */
    st(2,1,0); CK(PLUG); HP(OK_, 300);
}

static void random_invariants(void) {
    static const int limits[] = {-1, 0, 99, 100, 200, 400, 400, 1000, 1001};
    long rested = 0;
    int last = 0, age = 601, cap = 0;
    static const int cables[] = {-5, 0, 59, 60, 61, 200, 320, 321, 400};
    long charged = 0;
    srand(1); boot();
    for (long i = 0; i < 2000000; i++) {
        if (rand() % 20 == 0) I.car_a = rand() % 10 < 7 ? 2 : rand() % 6 - 1;
        if (rand() % 8 == 0) I.start_btn_a = !I.start_btn_a;
        if (rand() % 15 == 0) I.stop_btn_a = rand() % 4 == 0;
        if (rand() % 30 == 0) I.cable_a_da = cables[rand() % 9];
        if (rand() % 100 == 0) I.home_limit_da = limits[rand() % 9];
        if (rand() % 100 == 0) I.home_load_da = rand() % 4 ? rand() % 400 : 1001;
        I.meas_a_da = rand() % 2 ? O.offer_a_da : rand() % 401;
        if (I.home_load_da >= 0 && I.home_load_da <= 1000) { last = I.home_load_da; age = 0; }
        else age++;
        int lim = I.home_limit_da >= 100 && I.home_limit_da <= 1000 ? I.home_limit_da : 200;
        int spare = age <= 600 ? lim - last : 0;
        int was = O.relay_a;
        ctrl_step(&I, &O);
        charged += O.relay_a;
        rested += O.lamp_a == 4 && I.car_a == 2;
        if (O.relay_a) {
            int want = spare < 320 ? spare : 320;
            cap = was && want > cap + 1 ? cap + 1 : want;
            CK(O.offer_a_da == (I.cable_a_da < cap ? I.cable_a_da : cap));
            CK(O.offer_a_da <= spare);
            CK(I.car_a == 2 && I.stop_btn_a == 0 && O.lamp_a == 2);
            CK(O.offer_a_da >= 60 && O.offer_a_da <= 320 && O.offer_a_da <= I.cable_a_da);
        } else {
            CK(O.offer_a_da == 0 && O.lamp_a != 2);
        }
        CK((O.lamp_a == 3) == (I.car_a == 3));
        CK((O.lamp_a == 0) == (I.car_a < 1 || I.car_a > 3));
    }
    CK(charged > 10000); CK(rested > 10000);
}

int main(void) {
    table6(); current(); over(); waiting(); buttons();
    table6_home(); resume(); sensor(); long_rest(); ramp(); cancel_rest(); random_invariants();
    printf("%d checks, %d failures\n", checks, fails);
    return fails != 0;
}

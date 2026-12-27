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

/* 한 커넥터 시험은 A와 B에 똑같이 돌린다. mirror이면 A에 적은 입출력을 B로 바꿔 넣는다. */
static int mirror;
static void run(void) {
    ctrl_in_t in = I;
    ctrl_out_t o;
    if (mirror) {
        in.car_a = I.car_b; in.start_btn_a = I.start_btn_b; in.stop_btn_a = I.stop_btn_b;
        in.cable_a_da = I.cable_b_da; in.meas_a_da = I.meas_b_da;
        in.car_b = I.car_a; in.start_btn_b = I.start_btn_a; in.stop_btn_b = I.stop_btn_a;
        in.cable_b_da = I.cable_a_da; in.meas_b_da = I.meas_a_da;
        in.sched_on_a = I.sched_on_b; in.sched_start_a_min = I.sched_start_b_min; in.sched_end_a_min = I.sched_end_b_min;
        in.sched_on_b = I.sched_on_a; in.sched_start_b_min = I.sched_start_a_min; in.sched_end_b_min = I.sched_end_a_min;
    }
    ctrl_step(&in, &o);
    O = o;
    if (mirror) {
        O.relay_a = o.relay_b; O.offer_a_da = o.offer_b_da; O.lamp_a = o.lamp_b;
        O.relay_b = o.relay_a; O.offer_b_da = o.offer_a_da; O.lamp_b = o.lamp_a;
    }
}
static void st(int car, int start, int stop) {
    I.car_a = car; I.start_btn_a = start; I.stop_btn_a = stop;
    run();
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
        run();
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

/* ---- 두 커넥터 (requests/3.md, requirements.md 7절 D1~D37) ----
 * two(): limit=400, load=0, 케이블 320. T(n, a, b, lamp_a, lamp_b): n주기 동안 출력이 같은지 본다.
 * meas는 따로 고정하지 않으면(-1) 직전 offer를 따른다. 새로 누를 버튼은 pa, pb에 적는다. */
static int fix_a = -1, fix_b = -1, pa, pb;

static void tick(void) {
    I.meas_a_da = fix_a >= 0 ? fix_a : O.offer_a_da;
    I.meas_b_da = fix_b >= 0 ? fix_b : O.offer_b_da;
    I.start_btn_a = pa; I.start_btn_b = pb; pa = pb = 0;
    run();
}
static void expect(int n, int a, int b, int la, int lb, int slope, int line) {
    for (int i = 0; i < n; i++) {
        tick(); checks++;
        int wa = a ? a + slope * i : 0, wb = b ? b + slope * i : 0;
        if (O.offer_a_da != wa || O.offer_b_da != wb || O.relay_a != (a > 0) ||
            O.relay_b != (b > 0) || O.lamp_a != la || O.lamp_b != lb) {
            fails++;
            printf("FAIL line %d, cycle %d of %d: %d/%d lamp %d/%d\n", line, i, n,
                   (int)O.offer_a_da, (int)O.offer_b_da, (int)O.lamp_a, (int)O.lamp_b);
            return;
        }
    }
}
#define T(n, a, b, la, lb) expect(n, a, b, la, lb, 0, __LINE__)
#define UP(n, a, b, la, lb) expect(n, a, b, la, lb, 1, __LINE__)
#define LOAD(x) (I.home_load_da = (x))

static void two(void) {  /* 둘 다 꽂힘 */
    I = (ctrl_in_t){0}; O = (ctrl_out_t){0}; fix_a = fix_b = -1; pa = pb = 0;
    I.home_limit_da = 400; I.cable_a_da = I.cable_b_da = 320;
    ctrl_init(); I.car_a = I.car_b = 2; T(1, 0, 0, 1, 1);
}
static void a_only(int load, int off) { two(); LOAD(load); pa = 1; T(30, off, 0, 2, 1); }
static void both(int load) {  /* 둘 다 충전 중, 다 오름 */
    two(); LOAD(load); pa = 1; tick(); pb = 1;
    for (int i = 0; i < 300; i++) tick();
    int s = (400 - load) / 2;
    T(1, s, s, 2, 2);
}
static void both_rest(void) { both(0); LOAD(341); T(20, 0, 0, 4, 4); }

static void sharing(void) {
    both(0);                                                               /* D1 */
    I.cable_a_da = 100; T(60, 100, 100, 2, 2);                             /* D2 */
    both(0); LOAD(99); T(60, 150, 150, 2, 2);                              /* D3 */
    LOAD(281); T(60, 59, 59, 2, 2); LOAD(340); T(60, 30, 30, 2, 2);        /* D4, D5 */
    LOAD(341); T(20, 0, 0, 4, 4);                                          /* D6 */
    LOAD(340); T(100, 0, 0, 4, 4); T(50, 30, 30, 2, 2);                    /* D20 */
    both(0); I.car_a = 3; UP(120, 0, 201, 3, 2); T(9, 0, 320, 3, 2);       /* D17 */
    both(0); I.stop_btn_a = 1; UP(120, 0, 201, 1, 2);
    both(0); I.car_b = 0; UP(120, 201, 0, 2, 0);
    both(0); I.cable_a_da = 100; T(5, 100, 100, 2, 2);                     /* D18 */
    I.car_a = 0; UP(220, 0, 101, 0, 2); T(9, 0, 320, 0, 2);
    both(300); I.car_a = 0; UP(50, 0, 51, 0, 2); T(9, 0, 100, 0, 2);       /* D19 */
}

static void joining(void) {
    a_only(0, 320); pb = 1; T(10, 200, 0, 2, 4); T(30, 200, 200, 2, 2);    /* D7 */
    a_only(0, 320); I.cable_b_da = 100; pb = 1;                            /* D8 */
    T(10, 100, 0, 2, 4); T(30, 100, 100, 2, 2);
    a_only(300, 100); pb = 1; T(10, 50, 0, 2, 4); T(30, 50, 50, 2, 2);     /* D9 */
    a_only(0, 320); pb = 1; T(5, 200, 0, 2, 4); I.car_a = 3; T(9, 0, 320, 3, 2); /* D10 */
    a_only(0, 320); pb = 1; T(5, 200, 0, 2, 4); pb = 1;                    /* D11 */
    T(5, 200, 0, 2, 4); T(9, 200, 200, 2, 2);
    a_only(0, 320); pb = 1; T(5, 200, 0, 2, 4);                            /* D12 */
    I.stop_btn_b = 1; UP(20, 201, 0, 2, 1); I.stop_btn_b = 0; UP(20, 221, 0, 2, 1);
    a_only(0, 320); pb = 1; T(5, 200, 0, 2, 4); LOAD(341); T(9, 0, 0, 4, 4); /* D13 */
    a_only(300, 100); LOAD(0); UP(10, 101, 0, 2, 1); pb = 1;               /* D15 */
    UP(10, 111, 0, 2, 4); UP(80, 121, 121, 2, 2); T(50, 200, 200, 2, 2);
    /* D22 */
    two(); LOAD(341); pa = 1; T(5, 0, 0, 4, 1); LOAD(0); T(50, 0, 0, 4, 1);
    pb = 1; T(50, 0, 320, 4, 2); T(10, 0, 200, 4, 2); T(9, 200, 200, 2, 2);
    /* D27 */
    two(); I.car_a = 1; pa = pb = 1; T(50, 0, 320, 4, 2);
    I.car_a = 2; T(10, 0, 200, 4, 2); T(9, 200, 200, 2, 2);
    /* D28 */
    two(); pb = 1; T(1, 0, 320, 1, 2); pa = 1; T(10, 0, 200, 4, 2); T(9, 200, 200, 2, 2);
    /* D35 */
    two(); I.car_a = I.car_b = 1; pb = 1; T(10, 0, 0, 1, 4); pa = 1; T(40, 0, 0, 4, 4);
    I.car_a = I.car_b = 2; T(10, 200, 0, 2, 4); T(9, 200, 200, 2, 2);
    /* 합류 대기 중 준비 안 됨: 쉼으로 가고 10초 뒤 다시 합류 */
    a_only(0, 320); pb = 1; T(5, 200, 0, 2, 4); I.car_b = 1; UP(5, 201, 0, 2, 4);
    I.car_b = 2; UP(95, 206, 0, 2, 4); T(10, 200, 0, 2, 4); T(9, 200, 200, 2, 2);
    /* 하나는 새로 시작, 하나는 쉬다가 이음이 같은 주기: B가 1초 뒤 */
    two(); LOAD(341); pa = 1; T(5, 0, 0, 4, 1); LOAD(0); T(100, 0, 0, 4, 1);
    pb = 1; T(10, 200, 0, 2, 4); T(9, 200, 200, 2, 2);
}

static void ordering(void) {
    two(); pa = pb = 1;                                                    /* D16 */
    T(290, 320, 0, 2, 4); T(10, 200, 0, 2, 4); T(50, 200, 200, 2, 2);
    two(); pa = pb = 1; T(100, 320, 0, 2, 4); I.stop_btn_a = 1; T(9, 0, 320, 1, 2); /* D25 */
    two(); pa = pb = 1; T(100, 320, 0, 2, 4); pb = 1;                      /* D26 */
    T(190, 320, 0, 2, 4); T(10, 200, 0, 2, 4); T(9, 200, 200, 2, 2);
    two(); pa = pb = 1; T(100, 320, 0, 2, 4);                              /* R24는 여유 12A 미만이어도 그대로 */
    LOAD(300); T(190, 100, 0, 2, 4); T(10, 50, 0, 2, 4); T(9, 50, 50, 2, 2);
    two(); pa = pb = 1; T(100, 320, 0, 2, 4); I.stop_btn_b = 1; T(5, 320, 0, 2, 1);
    I.stop_btn_b = 0; T(400, 320, 0, 2, 1);
    both_rest(); LOAD(0); T(100, 0, 0, 4, 4); T(90, 320, 0, 2, 4);         /* D24 */
    T(10, 200, 0, 2, 4); T(9, 200, 200, 2, 2);
    both_rest(); LOAD(281); T(100, 0, 0, 4, 4); T(9, 59, 59, 2, 2);        /* 여유 119 */
    both_rest(); LOAD(280); T(100, 0, 0, 4, 4); T(90, 120, 0, 2, 4);       /* 여유 120 */
    T(10, 60, 0, 2, 4); T(9, 60, 60, 2, 2);
    both_rest(); LOAD(0); T(100, 0, 0, 4, 4); T(20, 320, 0, 2, 4);         /* D37 */
    LOAD(300); T(10, 50, 0, 2, 4); T(9, 50, 50, 2, 2);
    two(); I.car_a = I.car_b = 1; pa = pb = 1; T(50, 0, 0, 4, 4);          /* D36 */
    I.car_a = I.car_b = 2; T(290, 320, 0, 2, 4); T(10, 200, 0, 2, 4); T(9, 200, 200, 2, 2);
    /* R11: 두 정지를 함께 떼면 같은 주기의 시작 요청 */
    both(0); pa = pb = 1; T(1, 200, 200, 2, 2);
    I.stop_btn_a = I.stop_btn_b = 1; pa = pb = 1; T(1, 0, 0, 1, 1);
    I.stop_btn_a = I.stop_btn_b = 0; pa = pb = 1; T(290, 320, 0, 2, 4);
}

static void two_rest_history(void) {
    /* D21: A만 세 번 쉼. A 혼자 두 번 쉰 뒤 B가 합류하고 함께 쉼 */
    a_only(0, 320);
    for (int k = 0; k < 2; k++) { LOAD(341); T(1, 0, 0, 4, 1); LOAD(0); T(100, 0, 0, 4, 1); T(9, 320, 0, 2, 1); }
    pb = 1; T(10, 200, 0, 2, 4); T(9, 200, 200, 2, 2);
    LOAD(341); T(1, 0, 0, 4, 4); LOAD(0); T(100, 0, 0, 4, 4); T(2899, 0, 320, 4, 2);
    T(10, 0, 200, 4, 2); T(9, 200, 200, 2, 2);
    /* D13: 합류 대기에서 쉰 B는 기록하지 않음. 그 뒤 두 번 더 쉬면 A만 긴 쉼 */
    a_only(0, 320); pb = 1; T(5, 200, 0, 2, 4); LOAD(341); T(1, 0, 0, 4, 4);
    for (int k = 0; k < 2; k++) {
        LOAD(340); T(100, 0, 0, 4, 4); T(9, 30, 30, 2, 2); LOAD(341); T(1, 0, 0, 4, 4);
    }
    LOAD(340); T(100, 0, 0, 4, 4); T(2899, 0, 60, 4, 2); T(10, 0, 30, 4, 2); T(9, 30, 30, 2, 2);
}

static void overuse_two(void) {
    a_only(0, 320); fix_a = 320; pb = 1;                                   /* D14 */
    T(10, 200, 0, 2, 4); T(1, 200, 200, 2, 2); UP(20, 0, 201, 1, 2);
    both(340); T(30, 30, 30, 2, 2); fix_a = 60; UP(9, 0, 31, 1, 2);        /* D23 */
    both(0); fix_a = fix_b = 210; T(300, 200, 200, 2, 2);                  /* D29 */
    fix_b = -1; fix_a = 211; UP(9, 0, 201, 1, 2);                          /* D30 */
    both(0); fix_a = 211; fix_b = 189; T(51, 200, 200, 2, 2);              /* 합이 딱 한도: R8만 */
    UP(9, 0, 201, 1, 2);
    both(0); fix_a = fix_b = 211; T(9, 0, 0, 1, 1);                        /* 둘 다 끝냄 */
    both(0); I.cable_a_da = 100; T(60, 100, 100, 2, 2);                    /* D31 */
    fix_a = 150; T(51, 100, 100, 2, 2); UP(9, 0, 101, 1, 2);
    both(0); LOAD(100); fix_a = 200; T(51, 150, 150, 2, 2); UP(9, 0, 151, 1, 2); /* D32 */
    both(0); LOAD(100); fix_a = 200; T(30, 150, 150, 2, 2);                /* D33 */
    fix_a = 150; T(200, 150, 150, 2, 2);
    both(0); LOAD(100); fix_a = 200; T(20, 150, 150, 2, 2);                /* D34 */
    LOAD(102); T(31, 149, 149, 2, 2); UP(9, 0, 150, 1, 2);
}

/* 신고: 다 찼던 차는 다른 쪽이 충전 중이면 누른 때부터 10분 뒤에 끼어든다 */
static void full_a(void) {  /* A는 다 찼고 B는 혼자 320으로 충전 중 */
    both(0); I.car_a = 3; for (int i = 0; i < 200; i++) tick();
    T(1, 0, 320, 3, 2); I.car_a = 2; T(20, 0, 320, 1, 2);
}
static void refill(void) {
    full_a(); pa = 1; T(5990, 0, 320, 4, 2); T(10, 0, 200, 4, 2); T(50, 200, 200, 2, 2);
    I.stop_btn_a = 1; UP(1, 0, 201, 1, 2); I.stop_btn_a = 0;               /* 다시 충전한 뒤에는 보통 합류 */
    LOAD(200); T(5, 0, 200, 1, 2); pa = 1; T(10, 0, 100, 4, 2); T(9, 100, 100, 2, 2);
    full_a(); pa = 1; T(3000, 0, 320, 4, 2); I.car_b = 3; T(9, 320, 0, 2, 3); /* B가 끝나면 바로 */
    full_a(); I.car_b = 3; T(5, 0, 0, 1, 3); pa = 1; T(9, 320, 0, 2, 3);   /* B가 충전 중이 아니면 바로 */
    full_a(); I.car_a = 0; T(1, 0, 320, 0, 2); I.car_a = 2; pa = 1;        /* 다른 차 */
    T(10, 0, 200, 4, 2); T(9, 200, 200, 2, 2);
    full_a(); pa = 1; T(1000, 0, 320, 4, 2); pa = 1; T(4990, 0, 320, 4, 2); T(10, 0, 200, 4, 2);
    full_a(); pa = 1; T(1000, 0, 320, 4, 2); I.stop_btn_a = 1; T(5, 0, 320, 1, 2); /* 취소하면 새로 잼 */
    I.stop_btn_a = 0; T(5, 0, 320, 1, 2); pa = 1; T(5990, 0, 320, 4, 2); T(10, 0, 200, 4, 2);
    full_a(); pa = 1; T(1000, 0, 320, 4, 2); I.car_a = 1; T(50, 0, 320, 4, 2); /* 준비 안 됨을 거쳐도 이어 잼 */
    I.car_a = 2; T(4940, 0, 320, 4, 2); T(10, 0, 200, 4, 2); T(9, 200, 200, 2, 2);
    static const int loads[] = {0, 300};                                    /* 함께 쉬었다 이어도 B가 먼저 */
    for (int k = 0; k < 2; k++) {
        int s = loads[k] ? 100 : 320, h = loads[k] ? 50 : 200;
        full_a(); pa = 1; T(1000, 0, 320, 4, 2); LOAD(341); T(20, 0, 0, 4, 4);
        LOAD(loads[k]); T(100, 0, 0, 4, 4); T(4870, 0, s, 4, 2); T(10, 0, h, 4, 2); T(9, h, h, 2, 2);
    }
    two(); pb = 1; T(5, 0, 320, 1, 2); pa = 1; T(10, 0, 200, 4, 2);        /* B가 다 찬 경우도 같음 */
    T(5, 200, 200, 2, 2); I.car_b = 3; UP(120, 201, 0, 2, 3); I.car_b = 2; T(5, 320, 0, 2, 1);
    pb = 1; T(5990, 320, 0, 2, 4); T(10, 200, 0, 2, 4); T(9, 200, 200, 2, 2);
}

/* 무작위 입력에서도 늘 지켜져야 하는 것 */
static void random_two(void) {
    static const int limits[] = {0, 100, 200, 400, 400, 640, 1000};
    static const int cables[] = {59, 60, 100, 200, 320, 320, 320};
    long together = 0, low = 0;
    int last = 0, age = 601;
    two(); srand(7);
    for (long i = 0; i < 3000000; i++) {
        ctrl_out_t p = O;
        if (rand() % 400 == 0) I.car_a = rand() % 4;
        if (rand() % 400 == 0) I.car_b = rand() % 4;
        if (I.car_a != 2 && rand() % 20 == 0) I.car_a = 2;
        if (I.car_b != 2 && rand() % 20 == 0) I.car_b = 2;
        if (rand() % 25 == 0) I.start_btn_a = !I.start_btn_a;
        if (rand() % 25 == 0) I.start_btn_b = !I.start_btn_b;
        I.stop_btn_a = rand() % 300 == 0; I.stop_btn_b = rand() % 300 == 0;
        if (rand() % 500 == 0) I.cable_a_da = cables[rand() % 7];
        if (rand() % 500 == 0) I.cable_b_da = cables[rand() % 7];
        if (rand() % 800 == 0) I.home_limit_da = limits[rand() % 7];
        if (rand() % 150 == 0) I.home_load_da = rand() % 10 ? rand() % 350 : -1;
        I.meas_a_da = O.offer_a_da + (rand() % 50 == 0 ? 60 : 0);
        I.meas_b_da = O.offer_b_da + (rand() % 50 == 0 ? 60 : 0);
        if (I.home_load_da >= 0) { last = I.home_load_da; age = 0; } else age++;
        int lim = I.home_limit_da >= 100 ? I.home_limit_da : 200;
        int spare = age <= 600 ? lim - last : 0;
        run();
        int a = O.offer_a_da, b = O.offer_b_da;
        CK((a + b == 0) || a + b <= spare);
        CK(!(a && b) || a == b);
        CK(!a || (a >= 30 && a <= 320 && a <= I.cable_a_da && I.car_a == 2 && !I.stop_btn_a));
        CK(!b || (b >= 30 && b <= 320 && b <= I.cable_b_da && I.car_b == 2 && !I.stop_btn_b));
        CK(O.relay_a == (a > 0) && O.relay_b == (b > 0));
        CK((O.lamp_a == 2) == (a > 0) && (O.lamp_b == 2) == (b > 0));
        CK(spare >= 60 || (O.lamp_a != 2 && O.lamp_b != 2));
        /* 릴레이가 함께 붙는 것은 12A 미만에서 함께 이을 때뿐 */
        CK(!(a && b && !p.relay_a && !p.relay_b) || (spare < 120 && p.lamp_a == 4 && p.lamp_b == 4));
        together += a && b; low += a && a < 60;
    }
    CK(together > 100000); CK(low > 1000);
}

/* ---- 예약 (requests/4.md, requirements.md 7절 E1~E22) ---- */
#define CLOCK(x) (I.clock_min = (x))
static void sched(int clock) {  /* A만 예약 23:00~06:00, B에는 차 없음 */
    I = (ctrl_in_t){0}; O = (ctrl_out_t){0}; fix_a = fix_b = -1; pa = pb = 0;
    I.home_limit_da = 400; I.cable_a_da = I.cable_b_da = 320; I.car_a = 2;
    I.sched_on_a = 1; I.sched_start_a_min = 1380; I.sched_end_a_min = 360; CLOCK(clock);
    ctrl_init();
}
static void b_manual(int car_a);
static void night(void) { sched(1400); T(5, 320, 0, 2, 0); }
static void next_night(void) {  /* 낮을 지나 다음 시작 시각에 자동으로 충전 */
    CLOCK(359); tick(); CLOCK(360); T(50, 0, 0, 4, 0); CLOCK(1379); T(5, 0, 0, 4, 0);
    CLOCK(1380); T(5, 320, 0, 2, 0);
}
static void skip_night(void) {  /* 낮에서 시작해 예약 시간 내내 충전하지 않음 */
    static const int in[] = {1380, 1439, 0, 359};
    CLOCK(1379); T(5, 0, 0, 4, 0);
    for (int i = 0; i < 4; i++) { CLOCK(in[i]); T(50, 0, 0, 1, 0); }
}
static void press_stop(void) { I.stop_btn_a = 1; tick(); I.stop_btn_a = 0; tick(); }

static void schedule_reports(void) {  /* A와 B에 똑같이 돌린다 */
    /* 신고 1 */
    sched(720); tick(); press_stop(); press_stop(); skip_night(); next_night(); next_night();
    sched(720); tick(); press_stop(); CLOCK(-1); T(5, 0, 0, 4, 0); CLOCK(720); skip_night(); next_night();
    sched(720); tick(); press_stop(); CLOCK(1380); T(5, 0, 0, 1, 0); pa = 1; T(5, 320, 0, 2, 0); /* 그 밤에 버튼은 됨 */
    next_night();
    sched(720); tick(); press_stop(); I.car_a = 0; tick(); I.car_a = 2; T(2, 0, 0, 4, 0); next_night(); /* 다른 차 */
    sched(720); tick(); press_stop(); I.car_a = 3; tick(); I.car_a = 2; skip_night(); next_night();
    sched(1379); tick(); I.stop_btn_a = 1; T(5, 0, 0, 4, 0); CLOCK(1380); T(5, 0, 0, 1, 0); /* 누른 채 시작 시각 */
    I.stop_btn_a = 0; T(50, 0, 0, 1, 0); next_night();
    night(); I.stop_btn_a = 1; T(5, 0, 0, 1, 0); CLOCK(360); T(5, 0, 0, 4, 0); /* 밤부터 누른 정지는 다음 밤과 무관 */
    I.stop_btn_a = 0; next_night();
    /* 신고 2 */
    sched(720); T(5, 0, 0, 4, 0); I.sched_on_a = 0; T(50, 320, 0, 2, 0);
    I.stop_btn_a = 1; T(1, 0, 0, 1, 0); I.stop_btn_a = 0; T(50, 0, 0, 1, 0);
    sched(720); T(5, 0, 0, 4, 0); I.sched_on_a = 0; LOAD(341); T(20, 0, 0, 4, 0);
    LOAD(0); T(100, 0, 0, 4, 0); T(5, 320, 0, 2, 0);
    sched(720); I.car_a = 1; T(5, 0, 0, 4, 0); I.sched_on_a = 0; T(601, 0, 0, 4, 0); T(5, 0, 0, 1, 0); /* R10 */
    sched(720); T(5, 0, 0, 4, 0); I.sched_on_a = 0; I.stop_btn_a = 1; T(1, 0, 0, 1, 0);
    I.stop_btn_a = 0; T(50, 0, 0, 1, 0);
    sched(720); tick(); press_stop(); I.sched_on_a = 0; T(50, 0, 0, 1, 0); /* 정지로 취소한 뒤에는 시작하지 않음 */
    night(); press_stop(); I.sched_on_a = 0; T(50, 0, 0, 1, 0);            /* 밤에 정지로 끝낸 것도 */
    night(); press_stop(); CLOCK(-1); T(2, 0, 0, 4, 0); I.sched_on_a = 0; T(50, 0, 0, 1, 0);
    b_manual(2); I.sched_on_a = 0; T(10, 0, 200, 4, 2); T(5, 200, 200, 2, 2); /* 옆 차가 충전 중이면 1초 뒤 */
}
static void b_manual(int car_a) {  /* 시작 전. A는 예약 대기, B는 예약 없이 혼자 충전 */
    sched(1379); I.car_a = car_a; I.car_b = 2; tick();
    pb = 1; T(9, 0, 320, car_a == 3 ? 3 : 4, 2);
}

static void schedule_one(void) {  /* A와 B에 똑같이 돌린다 */
    sched(1379); T(20, 0, 0, 4, 0); CLOCK(1380); T(20, 320, 0, 2, 0);      /* E1 */
    CLOCK(1439); T(5, 320, 0, 2, 0); CLOCK(0); T(5, 320, 0, 2, 0);
    CLOCK(359); T(5, 320, 0, 2, 0); CLOCK(360); T(50, 0, 0, 4, 0);
    CLOCK(1380); T(5, 320, 0, 2, 0);                                       /* 매일 되풀이 */
    sched(720); T(2, 0, 0, 4, 0); pa = 1; T(50, 0, 0, 4, 0);               /* E3 */
    I.stop_btn_a = 1; T(5, 0, 0, 4, 0); I.stop_btn_a = 0; skip_night(); next_night(); /* 신고 1 */
    night(); I.stop_btn_a = 1; T(1, 0, 0, 1, 0); I.stop_btn_a = 0;         /* E4 */
    T(700, 0, 0, 1, 0); next_night();
    night(); I.stop_btn_a = 1; tick(); I.stop_btn_a = 0; CLOCK(1420);      /* E5 */
    T(5, 0, 0, 1, 0); pa = 1; T(5, 320, 0, 2, 0); next_night();
    sched(1379); I.car_a = 1; T(5, 0, 0, 4, 0); CLOCK(1380);               /* E6 */
    T(7000, 0, 0, 4, 0); I.car_a = 2; T(5, 320, 0, 2, 0);
    sched(1379); T(5, 0, 0, 4, 0); CLOCK(1380); LOAD(341);                 /* E7 */
    T(9000, 0, 0, 4, 0); LOAD(0); T(100, 0, 0, 4, 0); T(5, 320, 0, 2, 0);
    sched(1380); LOAD(341); T(900, 0, 0, 4, 0); CLOCK(360);                /* E8 */
    T(5, 0, 0, 4, 0); LOAD(0); T(500, 0, 0, 4, 0);
    sched(720); I.sched_on_a = 0; T(2, 0, 0, 1, 0); pa = 1; T(5, 320, 0, 2, 0); /* E12 */
    I.sched_on_a = 1; T(50, 0, 0, 4, 0); I.sched_on_a = 0; T(50, 320, 0, 2, 0); /* 신고 2 */
    sched(100); T(5, 320, 0, 2, 0); I.sched_on_a = 0; T(5, 320, 0, 2, 0);  /* E13, E15 */
    CLOCK(360); T(50, 320, 0, 2, 0);
    sched(100); I.car_a = 0; T(5, 0, 0, 0, 0); I.car_a = 2; T(5, 320, 0, 2, 0); /* E14 */
    I.car_a = 0; T(5, 0, 0, 0, 0); I.car_a = 2; T(5, 320, 0, 2, 0);
    night(); I.car_a = 3; T(5, 0, 0, 3, 0); I.car_a = 2; T(50, 0, 0, 1, 0); next_night(); /* E16 */
    sched(1379); I.car_a = 3; T(5, 0, 0, 3, 0); I.car_a = 2; T(5, 0, 0, 4, 0); /* 낮에 다 찬 것은 마침이 아님 */
    CLOCK(1380); T(5, 320, 0, 2, 0);
    night(); LOAD(341); T(5, 0, 0, 4, 0); pa = 1; T(1, 0, 0, 1, 0);        /* E17 */
    LOAD(0); T(300, 0, 0, 1, 0); next_night();
    static const int bad[] = {-1, 1440};
    for (int k = 0; k < 2; k++) {                                          /* E18, E19 */
        night(); CLOCK(bad[k]); T(5, 0, 0, 4, 0); CLOCK(1400); T(5, 320, 0, 2, 0);
        I.sched_start_a_min = bad[k]; T(5, 0, 0, 4, 0); I.sched_start_a_min = 1380; T(5, 320, 0, 2, 0);
        I.sched_end_a_min = bad[k]; T(5, 0, 0, 4, 0); I.sched_end_a_min = 360; T(5, 320, 0, 2, 0);
        I.stop_btn_a = 1; tick(); I.stop_btn_a = 0; T(5, 0, 0, 1, 0);
        CLOCK(bad[k]); T(1, 0, 0, 4, 0); CLOCK(1400); T(50, 0, 0, 1, 0);
    }
    sched(539); I.sched_start_a_min = 540; I.sched_end_a_min = 1020;       /* E20 */
    T(5, 0, 0, 4, 0); CLOCK(540); T(5, 320, 0, 2, 0); CLOCK(1019); T(5, 320, 0, 2, 0);
    CLOCK(1020); T(5, 0, 0, 4, 0);
    for (int m = 0; m < 1440; m++) {                                       /* E21 */
        if (m == 0) { sched(0); I.sched_start_a_min = I.sched_end_a_min = 600; }
        CLOCK(m); T(1, 0, 0, 4, 0);
    }
    I.car_a = 3; T(1, 0, 0, 3, 0);
    night(); pa = 1; tick(); I.stop_btn_a = 1; pa = 1; T(1, 0, 0, 1, 0);   /* E22 */
    CLOCK(360); pa = 1; T(1, 0, 0, 4, 0); I.stop_btn_a = 0; pa = 1; T(1, 0, 0, 4, 0); pa = 1; T(5, 0, 0, 4, 0);
    night(); pa = 1; tick(); I.stop_btn_a = 1; pa = 1; T(1, 0, 0, 1, 0);   /* R11은 시간 안에서는 그대로 */
    I.stop_btn_a = 0; pa = 1; T(1, 320, 0, 2, 0);
    sched(1379); tick(); I.stop_btn_a = 1; CLOCK(1380); T(5, 0, 0, 1, 0);  /* 시작 시각에 정지가 눌려 있음 */
    I.stop_btn_a = 0; T(50, 0, 0, 1, 0); next_night();
    night(); I.car_a = 1; T(1, 0, 0, 1, 0); I.car_a = 2; T(50, 0, 0, 1, 0); next_night(); /* R9 */
    night(); I.cable_a_da = 50; T(1, 0, 0, 1, 0); I.cable_a_da = 320; T(50, 0, 0, 1, 0); next_night();
    sched(1400); I.cable_a_da = 50; T(5, 0, 0, 1, 0); I.cable_a_da = 320; T(5, 320, 0, 2, 0);
    night(); fix_a = 331; T(51, 320, 0, 2, 0); T(1, 0, 0, 1, 0); fix_a = -1; T(50, 0, 0, 1, 0); /* R8 */
    next_night();
    /* 기다리는 중 예약을 끔: 60초 전이면 마저 기다리고, 넘었으면 취소 */
    sched(1400); I.car_a = 1; T(100, 0, 0, 4, 0); I.sched_on_a = 0; T(501, 0, 0, 4, 0); T(5, 0, 0, 1, 0);
    sched(1400); I.car_a = 1; T(5000, 0, 0, 4, 0); I.sched_on_a = 0; T(5, 0, 0, 1, 0);
    /* 긴 쉼 중에 끝난 예약도 다음 시작 시각에는 바로 시작 (10분 이내) */
    night(); for (int k = 0; k < 2; k++) { LOAD(341); T(1, 0, 0, 4, 0); LOAD(0); T(100, 0, 0, 4, 0); T(5, 320, 0, 2, 0); }
    LOAD(341); T(1, 0, 0, 4, 0); LOAD(0); T(500, 0, 0, 4, 0); next_night();
}

static void schedule_two(void) {
    b_manual(2); CLOCK(1380); T(10, 0, 200, 4, 2); T(150, 200, 200, 2, 2); /* E10 */
    CLOCK(360); UP(20, 0, 201, 4, 2);                                      /* E2 */
    b_manual(3); I.car_a = 2; T(5, 0, 320, 4, 2); CLOCK(1380);             /* E11 */
    T(5990, 0, 320, 4, 2); T(10, 0, 200, 4, 2); T(5, 200, 200, 2, 2);
    for (int late = 0; late < 2; late++) {                                 /* E9. late: 오래 기다린 뒤 함께 준비됨 */
        sched(1379); I.car_b = 2; I.sched_on_b = 1; I.sched_start_b_min = 1380; I.sched_end_b_min = 360;
        T(5, 0, 0, 4, 4); CLOCK(1380);
        if (late) { I.car_a = I.car_b = 1; T(3000, 0, 0, 4, 4); I.car_a = I.car_b = 2; }
        T(290, 320, 0, 2, 4); T(10, 200, 0, 2, 4); T(5, 200, 200, 2, 2);
        CLOCK(360); T(50, 0, 0, 4, 4);
    }
    /* 요청 주기가 다르면 둘 다 60초를 넘겨 기다렸어도 30초가 아니라 1초 */
    sched(1380); I.car_a = I.car_b = 1; I.sched_on_b = 1; I.sched_start_b_min = 1381; I.sched_end_b_min = 360;
    T(600, 0, 0, 4, 4); CLOCK(1381); T(3000, 0, 0, 4, 4); I.car_a = I.car_b = 2;
    T(10, 200, 0, 2, 4); T(5, 200, 200, 2, 2);
    /* 합류 대기, 순서 대기 중에 B의 끝 시각이 됨 */
    for (int n = 100; n <= 295; n += 195) {
        sched(1400); I.car_b = 2; I.sched_on_b = 1; I.sched_start_b_min = 1380; I.sched_end_b_min = 1410;
        for (int i = 0; i < n; i++) tick();
        CLOCK(1410); tick(); CK(O.relay_a && !O.relay_b && O.lamp_b == 4);
        for (int i = 0; i < 400; i++) { tick(); CK(!O.relay_b); }
    }
}

/* 어떤 입력에서도 예약 시간 밖에서는 붙지 않는다 */
static int allowed(int on, int s, int e) {
    if (!on) return 1;
    int c = I.clock_min;
    if (c < 0 || c > 1439 || s < 0 || s > 1439 || e < 0 || e > 1439) return 0;
    int len = (e - s + 1440) % 1440;
    return (c - s + 1440) % 1440 < len;
}
static void random_sched(void) {
    long on = 0;
    sched(0); srand(11);
    for (long i = 0; i < 2000000; i++) {
        if (rand() % 20 == 0) I.clock_min = (I.clock_min + 1) % 1440;
        if (rand() % 3000 == 0) I.clock_min = rand() % 1442 - 1;
        if (rand() % 2000 == 0) I.sched_on_a = rand() % 4 != 0;
        if (rand() % 2000 == 0) I.sched_on_b = rand() % 4 != 0;
        if (rand() % 5000 == 0) { I.sched_start_a_min = rand() % 1442 - 1; I.sched_end_a_min = rand() % 1442 - 1; }
        if (rand() % 5000 == 0) { I.sched_start_b_min = rand() % 1442 - 1; I.sched_end_b_min = rand() % 1442 - 1; }
        if (rand() % 500 == 0) I.car_a = rand() % 4;
        if (rand() % 500 == 0) I.car_b = rand() % 4;
        if (I.car_a == 1 && rand() % 20 == 0) I.car_a = 2;
        if (I.car_b == 1 && rand() % 20 == 0) I.car_b = 2;
        if (rand() % 200 == 0) LOAD(rand() % 380);
        I.stop_btn_a = rand() % 500 == 0; I.stop_btn_b = rand() % 500 == 0;
        pa = rand() % 50 == 0; pb = rand() % 50 == 0;
        tick();
        CK(!O.relay_a || allowed(I.sched_on_a, I.sched_start_a_min, I.sched_end_a_min));
        CK(!O.relay_b || allowed(I.sched_on_b, I.sched_start_b_min, I.sched_end_b_min));
        CK(!O.relay_a || !O.relay_b || O.offer_a_da == O.offer_b_da);
        CK((!O.relay_a && !O.relay_b) || O.offer_a_da + O.offer_b_da <= 400 - I.home_load_da);
        on += O.relay_a && I.sched_on_a;
    }
    CK(on > 100000);
}

int main(void) {
    for (mirror = 0; mirror < 2; mirror++) {
        table6(); current(); over(); waiting(); buttons();
        table6_home(); resume(); sensor(); long_rest(); ramp(); cancel_rest(); random_invariants();
        schedule_one(); schedule_reports();
    }
    mirror = 0;
    sharing(); joining(); ordering(); two_rest_history(); overuse_two(); refill(); random_two();
    schedule_two(); random_sched();
    printf("%d checks, %d failures\n", checks, fails);
    return fails != 0;
}

/* 빌드: cc -std=c99 -Wall -Wextra controller.c test_controller.c -o /tmp/t && /tmp/t
 * 나눠서 함께: for p in 0 1 2 3 4 5 6 7 8 9 10 11 12 13; do /tmp/t $p & done; wait */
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
static int auto_key = 1;  /* 리셋을 누르는 동안 정비 열쇠를 돌려 둔다 (R70). 0이면 I.service_key 그대로 */
static void invariants(void);
static void run(void) {
    if (I.reset_btn && auto_key) I.service_key = 1; else if (auto_key) I.service_key = 0;
    ctrl_in_t in = I;
    ctrl_out_t o;
    if (mirror) {
        in.car_a = I.car_b; in.start_btn_a = I.start_btn_b; in.stop_btn_a = I.stop_btn_b;
        in.cable_a_da = I.cable_b_da; in.meas_a_da = I.meas_b_da;
        in.car_b = I.car_a; in.start_btn_b = I.start_btn_a; in.stop_btn_b = I.stop_btn_a;
        in.cable_b_da = I.cable_a_da; in.meas_b_da = I.meas_a_da;
        in.sched_on_a = I.sched_on_b; in.sched_start_a_min = I.sched_start_b_min; in.sched_end_a_min = I.sched_end_b_min;
        in.sched_on_b = I.sched_on_a; in.sched_start_b_min = I.sched_start_a_min; in.sched_end_b_min = I.sched_end_a_min;
        in.leak_a = I.leak_b; in.temp_a_dc = I.temp_b_dc; in.leak_b = I.leak_a; in.temp_b_dc = I.temp_a_dc;
        in.solar_on_a = I.solar_on_b; in.solar_on_b = I.solar_on_a;
        in.test_btn_a = I.test_btn_b; in.test_btn_b = I.test_btn_a;
        in.prio_btn_a = I.prio_btn_b; in.prio_btn_b = I.prio_btn_a;
        in.saved_lamp_a = I.saved_lamp_b; in.saved_lamp_b = I.saved_lamp_a;
        in.saved_user_a = I.saved_user_b; in.saved_user_b = I.saved_user_a;
        in.saved_prio_a = I.saved_prio_b; in.saved_prio_b = I.saved_prio_a;
        in.saved_fault_a = I.saved_fault_b; in.saved_fault_b = I.saved_fault_a;
        in.saved_need_reset_a = I.saved_need_reset_b; in.saved_need_reset_b = I.saved_need_reset_a;
    }
    ctrl_step(&in, &o);
    O = o;
    if (mirror) {
        O.relay_a = o.relay_b; O.offer_a_da = o.offer_b_da; O.lamp_a = o.lamp_b;
        O.relay_b = o.relay_a; O.offer_b_da = o.offer_a_da; O.lamp_b = o.lamp_a;
        O.lock_a = o.lock_b; O.user_a = o.user_b; O.lock_b = o.lock_a; O.user_b = o.user_a;
        O.fault_a = o.fault_b; O.need_reset_a = o.need_reset_b; O.fault_b = o.fault_a; O.need_reset_b = o.need_reset_a;
        O.test_on_a = o.test_on_b; O.test_on_b = o.test_on_a;
        O.prio_a = o.prio_b; O.prio_b = o.prio_a;
    }
    invariants();
}
static void st(int car, int start, int stop) {
    I.car_a = car; I.start_btn_a = start; I.stop_btn_a = stop;
    run();
}
#define PLUG is(0, 0, 1)
#define WAIT is(0, 0, 4)
#define CHG  is(1, 200, 2)
#define DONE is(0, 0, 3)
#define NONE is(0, 0, 0)
/* 모든 시험의 모든 주기에서: 잠금과 표시등의 관계 (4절 카드와 잠금, R36) */
static void invariants(void) {
    static int keyless_a, keyless_b;  /* 카드 없는 충전이 정전 기록에서 이어진 것일 수 있는가 (R77) */
    keyless_a = I.saved_ok == 1 && I.saved_lamp_a == 2 && !I.saved_user_a;
    keyless_b = I.saved_ok == 1 && I.saved_lamp_b == 2 && !I.saved_user_b;
    CK(O.service_on == (I.service_key != 0)); CK(!(O.test_on_a && O.test_on_b));
    if (O.test_on_a) CK(O.service_on && O.relay_a && O.offer_a_da == 60 && !O.fault_a && O.lock_a == (I.car_a >= 1 && I.car_a <= 3) && O.lamp_a == (O.lock_a ? I.car_a == 3 ? 3 : 4 : 0));
    else {
        CK(!O.relay_a || O.lock_a); CK(!O.lock_a || O.lamp_a >= 2); CK(O.relay_a == (O.lamp_a == 2));
        CK(!O.lock_a || O.user_a || O.service_on || keyless_a);
    }
    if (O.test_on_b) CK(O.service_on && O.relay_b && O.offer_b_da == 60 && !O.fault_b && O.lock_b == (I.car_b >= 1 && I.car_b <= 3) && O.lamp_b == (O.lock_b ? I.car_b == 3 ? 3 : 4 : 0));
    else {
        CK(!O.relay_b || O.lock_b); CK(!O.lock_b || O.lamp_b >= 2); CK(O.relay_b == (O.lamp_b == 2));
        CK(!O.lock_b || O.user_b || O.service_on || keyless_b);
    }
    CK(O.user_a == 0 || O.user_a != O.user_b);
    CK(!O.fault_a || (!O.relay_a && !O.lock_a)); CK(!O.fault_b || (!O.relay_b && !O.lock_b));
    CK(!O.need_reset_a || O.fault_a); CK(!O.need_reset_b || O.fault_b);
    CK(!O.prio_a || !O.prio_b); CK(!O.prio_a || ((O.user_a || O.service_on || keyless_a) && !O.need_reset_a && (O.lamp_a == 2 || O.lamp_a == 4)));
    CK(!O.prio_b || ((O.user_b || O.service_on || keyless_b) && !O.need_reset_b && (O.lamp_b == 2 || O.lamp_b == 4)));
    CK(O.user_a >= 0 && O.user_a <= 50 && O.user_b >= 0 && O.user_b <= 50);
}
/* 표에 1로 적은 "꽂힘"의 표시등은 잠겨 있으면 4이다 (R36) */
static int lk(int lamp, int lock) { return lamp == 1 && lock ? 4 : lamp; }
static int is(int relay, int offer, int lamp) {
    return O.relay_a == relay && O.offer_a_da == offer && O.lamp_a == lk(lamp, O.lock_a);
}
/* 다른 입력은 그대로 두고 카드를 한 주기 댔다 뗀다 */
static void tap(int card) { I.card_id = card; run(); I.card_id = 0; }
/* 본인의 카드로 멈추고, 카드를 다시 대어 "꽂힘"(잠기지 않음, 인증됨)으로 */
static void own_stop(void) { I.start_btn_a = I.stop_btn_a = 0; tap(5); CK(PLUG && !O.lock_a); run(); tap(5); CK(O.user_a == 5); }

static void boot(void) {
    I = (ctrl_in_t){0}; I.cable_a_da = 200; I.home_limit_da = 1000;
    ctrl_init(); st(0, 0, 0); tap(5);  /* 대기 카드 5: 차가 꽂히면 바로 인증됨 */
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
    CK(O.lamp_a == lk(lamp, O.lock_a));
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
    to(2); st(2,0,1); CK(CHG); st(2,0,0); CK(CHG);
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
    boot(); st(1,1,0); st(1,1,1); CK(PLUG); st(1,1,0); CK(PLUG); /* S10 */
    boot(); st(2,1,0); CK(CHG);                                 /* 꽂힌 첫 주기의 새 눌림 */
    boot(); st(2,1,0); st(7,1,0); CK(NONE); st(-1,0,0); CK(NONE);
    ctrl_init(); I.cable_a_da = 200; st(2,1,0); CK(PLUG);       /* 전원 전부터 누름 */
    tap(5); CK(PLUG); st(2,1,0); CK(PLUG); st(2,0,0); st(2,1,0); CK(CHG);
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
    /* R8의 끝냄이 쉼보다 먼저 */
    home(2); HC(OK_, 1, 100); I.meas_a_da = 111; HC(OK_, 51, 100); HP(LOW, 1);
}

static void sensor(void) {
    home(2); HC(250, 1, 150); HC(-1, 600, 150); HR(-1, 99);     /* S18, S19 */
    HR(250, 100); HC(250, 1, 150);
    home(2); HC(250, 1, 150); HC(-1, 600, 150); HC(250, 1, 150); /* S20 */
    HC(1001, 600, 150); HR(1001, 1);
    boot(); ctrl_init(); I.home_limit_da = 400; I.home_load_da = 1001; /* S21 */
    st(2,0,0); tap(5); st(2,1,0); CK(REST); HR(1001, 700); HR(250, 100); HC(250, 1, 150);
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
    two_rests(19000); st(0,0,0); tap(5); st(2,1,0); CK(C100); HC(OK_, 998, 100); /* S26 */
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
    HP(LOW, 5); HP(OK_, 4000);  /* 인증은 10분까지 남음 */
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
        I.card_id = rand() % 25 ? 0 : 5 + rand() % 2;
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
            CK(I.car_a == 2 && O.lamp_a == 2);
            CK(was || !I.stop_btn_a); CK(!I.stop_btn_a || I.card_id != O.user_a);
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
static int fix_a = -1, fix_b = -1, pa, pb, pc;  /* pc: 이번 주기에 댈 카드 */
static int prelock;  /* 1이면 두 커넥터를 잠근 채 시작한다 */

static void tick(void) {
    I.meas_a_da = fix_a >= 0 ? fix_a : O.offer_a_da;
    I.meas_b_da = fix_b >= 0 ? fix_b : O.offer_b_da;
    I.start_btn_a = pa; I.start_btn_b = pb; I.card_id = pc; pa = pb = pc = 0;
    run();
}
static void expect(int n, int a, int b, int la, int lb, int slope, int line) {
    for (int i = 0; i < n; i++) {
        tick(); checks++;
        int wa = a ? a + slope * i : 0, wb = b ? b + slope * i : 0;
        if (O.offer_a_da != wa || O.offer_b_da != wb || O.relay_a != (a > 0) ||
            O.relay_b != (b > 0) || O.lamp_a != lk(la, O.lock_a) || O.lamp_b != lk(lb, O.lock_b)) {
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
    I = (ctrl_in_t){0}; O = (ctrl_out_t){0}; fix_a = fix_b = -1; pa = pb = pc = 0;
    I.home_limit_da = 400; I.cable_a_da = I.cable_b_da = 320;
    ctrl_init(); I.car_a = 2; T(1, 0, 0, 1, 0); pc = 1; T(1, 0, 0, 1, 0);
    I.car_b = 2; pc = 2; T(1, 0, 0, 1, 1); CK(O.user_a == 1 && O.user_b == 2);
    if (prelock) {  /* 잠깐 충전하고 준비 안 됨으로 끝냄 */
        pa = 1; tick(); I.car_a = 1; tick(); pb = 1; tick(); I.car_b = 1; tick();
        CK(O.lock_a && O.lock_b); I.car_a = I.car_b = 2; T(2, 0, 0, 1, 1);
    }
}
/* 예약이 없을 때 본인 카드로 멈춘 뒤 다시 인증한다 */
static void reauth(int card) { tick(); pc = card; tick(); CK(O.user_a == card || O.user_b == card); }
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
    both(0); pc = 1; UP(120, 0, 201, 1, 2); CK(!O.lock_a && !O.user_a);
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
    two(); pa = pb = 1; T(100, 320, 0, 2, 4); pc = 1; T(9, 0, 320, 1, 2); /* D25 */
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
    pc = 1; UP(1, 0, 201, 1, 2);                                           /* 다시 충전한 뒤에는 보통 합류 */
    LOAD(200); T(5, 0, 200, 1, 2); reauth(1); pa = 1; T(10, 0, 100, 4, 2); T(9, 100, 100, 2, 2);
    full_a(); pa = 1; T(3000, 0, 320, 4, 2); I.car_b = 3; T(9, 320, 0, 2, 3); /* B가 끝나면 바로 */
    full_a(); I.car_b = 3; T(5, 0, 0, 1, 3); pa = 1; T(9, 320, 0, 2, 3);   /* B가 충전 중이 아니면 바로 */
    full_a(); I.car_a = 0; T(1, 0, 320, 0, 2); I.car_a = 2; pa = 1; pc = 1;        /* 다른 차 */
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
        I.card_id = rand() % 30 ? 0 : (rand() % 6 ? (O.user_a ? O.user_b ? 9 : 2 : 1) : 1 + rand() % 3);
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
        CK(!a || (a >= 30 && a <= 320 && a <= I.cable_a_da && I.car_a == 2 && (p.relay_a || !I.stop_btn_a)));
        CK(!b || (b >= 30 && b <= 320 && b <= I.cable_b_da && I.car_b == 2 && (p.relay_b || !I.stop_btn_b)));
        CK(O.relay_a == (a > 0) && O.relay_b == (b > 0));
        CK((O.lamp_a == 2) == (a > 0) && (O.lamp_b == 2) == (b > 0));
        CK(spare >= 60 || (O.lamp_a != 2 && O.lamp_b != 2));
        /* 릴레이가 함께 붙는 것은 12A 미만에서 함께 이을 때뿐 */
        CK(!(a && b && !p.relay_a && !p.relay_b) || (spare < 120 && p.lamp_a == 4 && p.lamp_b == 4));
        together += a && b; low += a && a < 60;
    }
    CK(together > 100000); CK(low > 1000);
}

/* ---- 예약 (requests/4.md, requirements.md 7절 E1~E22, "신고 1, 2"는 bugs/4.md) ---- */
#define CLOCK(x) (I.clock_min = (x))
static void sched(int clock) {  /* A만 예약 23:00~06:00, B에는 차 없음 */
    I = (ctrl_in_t){0}; O = (ctrl_out_t){0}; fix_a = fix_b = -1; pa = pb = pc = 0;
    I.home_limit_da = 400; I.cable_a_da = I.cable_b_da = 320; I.car_a = 2;
    I.sched_on_a = 1; I.sched_start_a_min = 1380; I.sched_end_a_min = 360; CLOCK(720);
    ctrl_init(); tick(); CK(O.lamp_a == 1); pc = 1; tick(); CK(O.user_a == 1 && O.lamp_a == 1);
    pa = 1; tick(); CK(O.lamp_a == 4); tick(); CK(!O.lock_a);  /* 걸어 둠 (E3) */
    CLOCK(clock);
}
static void own_stop_s(void) { pc = 1; tick(); CK(!O.relay_a && !O.lock_a && O.user_a == 1); }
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
    sched(720); tick(); press_stop(); I.car_a = 0; tick(); I.car_a = 2; pa = pc = 1; T(2, 0, 0, 4, 0); next_night(); /* 다른 차 */
    sched(720); tick(); press_stop(); I.car_a = 3; tick(); I.car_a = 2; skip_night(); next_night();
    sched(1379); tick(); I.stop_btn_a = 1; T(5, 0, 0, 4, 0); CLOCK(1380); T(5, 0, 0, 1, 0); /* 누른 채 시작 시각 */
    I.stop_btn_a = 0; T(50, 0, 0, 1, 0); next_night();
    night(); own_stop_s(); I.stop_btn_a = 1; T(5, 0, 0, 1, 0); CLOCK(360); T(5, 0, 0, 4, 0); /* 밤부터 누른 정지는 다음 밤과 무관 */
    I.stop_btn_a = 0; next_night();
    /* 신고 2 */
    sched(720); T(5, 0, 0, 4, 0); I.sched_on_a = 0; T(50, 320, 0, 2, 0);
    sched(720); T(5, 0, 0, 4, 0); I.sched_on_a = 0; LOAD(341); T(20, 0, 0, 4, 0);
    LOAD(0); T(100, 0, 0, 4, 0); T(5, 320, 0, 2, 0);
    sched(720); I.car_a = 1; T(5, 0, 0, 4, 0); I.sched_on_a = 0; T(601, 0, 0, 4, 0); T(5, 0, 0, 1, 0); /* R10 */
    sched(720); T(5, 0, 0, 4, 0); I.sched_on_a = 0; I.stop_btn_a = 1; T(1, 0, 0, 1, 0);
    I.stop_btn_a = 0; T(50, 0, 0, 1, 0);
    sched(720); tick(); press_stop(); I.sched_on_a = 0; T(50, 0, 0, 1, 0); /* 정지로 취소한 뒤에는 시작하지 않음 */
    night(); own_stop_s(); I.sched_on_a = 0; T(50, 0, 0, 1, 0);            /* 밤에 정지로 끝낸 것도 */
    night(); own_stop_s(); CLOCK(-1); T(2, 0, 0, 4, 0); I.sched_on_a = 0; T(50, 0, 0, 1, 0);
    b_manual(2); I.sched_on_a = 0; T(10, 0, 200, 4, 2); T(5, 200, 200, 2, 2); /* 옆 차가 충전 중이면 1초 뒤 */
}
static void b_manual(int car_a) {  /* 시작 전. A는 예약 대기, B는 예약 없이 혼자 충전 */
    sched(1379); I.car_a = car_a; I.car_b = 2; tick();
    pb = 1; pc = 2; T(9, 0, 320, car_a == 3 ? 3 : 4, 2);
}

static void schedule_one(void) {  /* A와 B에 똑같이 돌린다 */
    sched(1379); T(20, 0, 0, 4, 0); CLOCK(1380); T(20, 320, 0, 2, 0);      /* E1 */
    CLOCK(1439); T(5, 320, 0, 2, 0); CLOCK(0); T(5, 320, 0, 2, 0);
    CLOCK(359); T(5, 320, 0, 2, 0); CLOCK(360); T(50, 0, 0, 4, 0);
    CLOCK(1380); T(5, 320, 0, 2, 0);                                       /* 매일 되풀이 */
    sched(720); T(2, 0, 0, 4, 0); pa = 1; T(50, 0, 0, 4, 0);               /* E3 */
    I.stop_btn_a = 1; T(5, 0, 0, 4, 0); I.stop_btn_a = 0; skip_night(); next_night(); /* 신고 1 */
    night(); I.stop_btn_a = 1; T(5, 320, 0, 2, 0); I.stop_btn_a = 0; T(5, 320, 0, 2, 0); /* E4 */
    own_stop_s(); press_stop();                                            /* E5 */
    T(700, 0, 0, 1, 0); next_night();
    night(); own_stop_s(); CLOCK(1420);
    T(5, 0, 0, 1, 0); pa = 1; T(5, 320, 0, 2, 0); next_night();
    sched(1379); I.car_a = 1; T(5, 0, 0, 4, 0); CLOCK(1380);               /* E6 */
    T(7000, 0, 0, 4, 0); I.car_a = 2; T(5, 320, 0, 2, 0);
    sched(1379); T(5, 0, 0, 4, 0); CLOCK(1380); LOAD(341);                 /* E7 */
    T(9000, 0, 0, 4, 0); LOAD(0); T(100, 0, 0, 4, 0); T(5, 320, 0, 2, 0);
    sched(1380); LOAD(341); T(900, 0, 0, 4, 0); CLOCK(360);                /* E8 */
    T(5, 0, 0, 4, 0); LOAD(0); T(500, 0, 0, 4, 0);
    sched(720); press_stop(); I.sched_on_a = 0; T(2, 0, 0, 1, 0); pa = 1; T(5, 320, 0, 2, 0); /* E12 */
    I.sched_on_a = 1; T(50, 0, 0, 4, 0); I.sched_on_a = 0; T(50, 320, 0, 2, 0); /* 신고 2 */
    sched(100); T(5, 320, 0, 2, 0); I.sched_on_a = 0; T(5, 320, 0, 2, 0);  /* E13, E15 */
    CLOCK(360); T(50, 320, 0, 2, 0);
    sched(100); I.car_a = 0; T(5, 0, 0, 0, 0); I.car_a = 2; T(5, 0, 0, 1, 0); pc = 1; T(5, 320, 0, 2, 0); /* E14 */
    I.car_a = 0; T(5, 0, 0, 0, 0); pc = 1; T(5, 0, 0, 0, 0); I.car_a = 2; T(5, 320, 0, 2, 0);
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
        own_stop_s(); T(5, 0, 0, 1, 0);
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
    night(); pc = 1; I.stop_btn_a = 1; T(2, 0, 0, 1, 0);                   /* 정지를 누른 채의 시작은 버림 */
    CLOCK(360); pa = 1; T(1, 0, 0, 4, 0); I.stop_btn_a = 0; T(5, 0, 0, 4, 0);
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
        pc = 2; T(1, 0, 0, 4, 1); pb = 1; T(5, 0, 0, 4, 4); CLOCK(1380);
        if (late) { I.car_a = I.car_b = 1; T(3000, 0, 0, 4, 4); I.car_a = I.car_b = 2; }
        T(290, 320, 0, 2, 4); T(10, 200, 0, 2, 4); T(5, 200, 200, 2, 2);
        CLOCK(360); T(50, 0, 0, 4, 4);
    }
    /* 요청 주기가 다르면 둘 다 60초를 넘겨 기다렸어도 30초가 아니라 1초 */
    sched(1380); I.car_a = I.car_b = 1; I.sched_on_b = 1; I.sched_start_b_min = 1381; I.sched_end_b_min = 360;
    pc = 2; T(1, 0, 0, 4, 1); pb = 1; T(599, 0, 0, 4, 4); CLOCK(1381); T(3000, 0, 0, 4, 4); I.car_a = I.car_b = 2;
    T(10, 200, 0, 2, 4); T(5, 200, 200, 2, 2);
    /* 합류 대기, 순서 대기 중에 B의 끝 시각이 됨 */
    for (int n = 100; n <= 295; n += 195) {
        sched(1400); I.car_b = 2; I.sched_on_b = 1; I.sched_start_b_min = 1380; I.sched_end_b_min = 1410;
        CLOCK(1379); tick(); pc = 2; tick(); pb = 1; tick(); CLOCK(1400);
        for (int i = 0; i < n; i++) tick();
        CLOCK(1410); tick(); CK(O.relay_a && !O.relay_b && O.lamp_b == 4 && !O.lock_b);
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
        if (rand() % 60 == 0) pc = O.user_a ? O.user_b ? 1 + rand() % 3 : 2 : 1;
        tick();
        CK(!O.relay_a || allowed(I.sched_on_a, I.sched_start_a_min, I.sched_end_a_min));
        CK(!O.relay_b || allowed(I.sched_on_b, I.sched_start_b_min, I.sched_end_b_min));
        CK(!O.relay_a || !O.relay_b || O.offer_a_da == O.offer_b_da);
        CK((!O.relay_a && !O.relay_b) || O.offer_a_da + O.offer_b_da <= 400 - I.home_load_da);
        on += O.relay_a && I.sched_on_a;
    }
    CK(on > 100000);
}

/* ---- 카드와 잠금 (requests/5.md) ---- */
/* out(relay, offer, lamp, lock, user): A의 다섯 출력을 그대로 본다 */
static int out(int relay, int offer, int lamp, int lock, int user) {
    return O.relay_a == relay && O.offer_a_da == offer && O.lamp_a == lamp &&
           O.lock_a == lock && O.user_a == user;
}
#define MSG(n, m) do { for (int i_ = 0; i_ < (n); i_++) { tick(); CK(O.card_msg == (m)); } } while (0)

static void cards_one(void) {  /* 6절. A와 B에 똑같이 돌린다 */
    to(1); CK(out(0,0,1,0,5)); st(2,1,0); CK(out(1,200,2,1,5));            /* 3 */
    to(4); CK(out(0,0,4,0,5)); st(2,0,0); CK(out(1,200,2,1,5));            /* 4, 5 */
    to(2); I.cable_a_da = 50; st(2,0,0); CK(out(0,0,4,1,5));               /* 7 */
    I.cable_a_da = 200; st(2,1,0); CK(CHG);                                /* 잠긴 채 끝났으면 시작만 (X10) */
    to(2); st(3,0,0); CK(out(0,0,3,1,5)); st(3,0,1); CK(out(0,0,3,1,5));   /* 8, 11 */
    st(2,0,0); CK(out(0,0,4,1,5)); st(2,1,0); CK(CHG);                     /* 17 */
    to(2); st(1,0,0); CK(out(0,0,4,1,5));                                  /* 9 */
    to(2); for (int i = 0; i < 100; i++) { st(2,0,1); CK(out(1,200,2,1,5)); } /* 10, S8 */
    to(1); st(2,1,1); CK(out(0,0,1,0,5)); st(2,1,0); CK(PLUG);             /* 12 */
    to(2); st(0,0,0); CK(out(0,0,0,0,0)); st(2,1,0); CK(out(0,0,1,0,0));   /* 14, C9 */
    CK(O.card_msg == 2);
    home(2); HR(LOW, 1); CK(O.lock_a); st(2,0,1); CK(out(0,0,4,1,5)); HP(OK_, 300); /* 37, S9 */
    home(2); HR(LOW, 1); st(2,1,0); CK(out(0,0,4,1,5)); HP(OK_, 300);
    home(2); HR(LOW, 1); tap(5); CK(out(0,0,1,0,0)); HP(OK_, 300);         /* 쉬는 중에도 카드로 멈춤 */
    to_rest(); CK(!O.lock_a); st(2,1,0); st(2,0,0); st(2,1,0); CK(out(0,0,1,0,5)); /* 36 */
    to(2); tap(5); CK(out(0,0,1,0,0) && O.card_msg == 1);                  /* 39 */
    st(2,0,1); CK(PLUG); st(2,0,0); st(2,1,0); CK(out(0,0,1,0,0) && O.card_msg == 2); /* X2, C16 */
    to(2); tap(7); CK(CHG && O.user_a == 5 && O.card_msg == 1);            /* 40 */
    I.stop_btn_a = 1; tap(7); CK(CHG);                                     /* 남의 카드와 정지 */
    to(2); tap(99); CK(CHG && O.card_msg == 2); tap(-3); CK(CHG && O.card_msg == 2); /* 41 */
    to(2); st(3,0,0); for (int i = 0; i < 100; i++) st(3,0,0);
    tap(5); CK(out(0,0,3,0,0));                                            /* 42, C10 */
    to(1); I.card_id = 5; st(2,0,0); CK(O.user_a == 5);                    /* 대고 있는 채 시작, 정지 (C3, 44) */
    for (int i = 0; i < 1000; i++) { st(2,1,0); CK(CHG && O.card_msg == 1); }
    st(2,0,1); CK(out(0,0,1,0,0)); I.card_id = 0; st(2,0,0); CK(out(0,0,1,0,0));
    to(1); I.card_id = 5; st(2,1,0); I.card_id = 0; st(2,0,0); I.card_id = 5; st(2,0,0); /* 떼었다가 다시 */
    CK(out(0,0,1,0,0)); I.card_id = 0;
    to(2); own_stop(); st(2,1,0); CK(CHG);
    to(4); tap(5); CK(out(0,0,1,0,0));                                     /* 기다림에서 본인 카드 */
    to(2); I.card_id = 5; st(2,1,0); CK(out(0,0,1,0,0)); I.card_id = 0;    /* 같은 주기의 시작은 버림 */
    /* 10분 (R32) */
    for (int late = 0; late < 2; late++) {
        to(0); st(2,0,0); tap(5); CK(O.user_a == 5);
        for (int i = 1; i < 6000 + late; i++) { st(2,0,0); CK(O.user_a == 5); }
        st(2,1,0); CK(late ? out(0,0,1,0,0) && O.card_msg == 2 : out(1,200,2,1,5));
    }
    /* C11: 준비를 기다리다 취소된 때부터 다시 10분 */
    to(1); st(1,1,0); for (int i = 1; i <= 600; i++) { st(1,0,0); CK(out(0,0,4,0,5)); }
    for (int i = 0; i <= 6000; i++) { st(1,0,0); CK(out(0,0,1,0,5)); }
    st(1,0,0); CK(out(0,0,1,0,0));
    to(1); st(1,1,0); st(1,0,1); for (int i = 1; i < 6000; i++) st(1,0,0);
    st(1,1,0); CK(out(0,0,4,0,5));
    /* 잠긴 뒤에는 시간이 지나도 남음 */
    to(2); st(1,0,0); for (int i = 0; i < 20000; i++) st(2,0,0);
    CK(out(0,0,4,1,5)); st(2,1,0); CK(CHG);
    /* 전원이 나갔다 들어옴 (X6). 대고 있던 카드는 새로 댄 것이 아님 */
    ctrl_init(); I.card_id = 5; st(2,0,0); CK(out(0,0,1,0,0)); st(2,0,0); CK(out(0,0,1,0,0));
    I.card_id = 0; st(2,0,0); tap(5); CK(O.user_a == 5);
    /* 인증 전에 눌러 둔 시작은 무효 */
    ctrl_init(); st(2,0,0); st(2,1,0); CK(PLUG); tap(5); CK(out(0,0,1,0,5)); st(2,1,0); CK(PLUG);
    /* 안내 (C12) */
    boot(); for (int i = 0; i < 30; i++) st(0,0,0);
    CK(O.card_msg == 0); I.card_id = 99;
    for (int i = 0; i < 10; i++) { st(0,0,0); CK(O.card_msg == 2); }
    I.card_id = 0; for (int i = 0; i < 20; i++) { st(0,0,0); CK(O.card_msg == 2); }
    st(0,0,0); CK(O.card_msg == 0);
    ctrl_init(); st(2,0,0); for (int i = 0; i < 20; i++) { st(2,1,0); CK(O.card_msg == 2); }
    st(2,1,0); CK(O.card_msg == 0);
}

static void bare(void) {  /* 둘 다 꽂힘, 인증 없음 */
    I = (ctrl_in_t){0}; O = (ctrl_out_t){0}; fix_a = fix_b = -1; pa = pb = pc = 0;
    I.home_limit_da = 400; I.cable_a_da = I.cable_b_da = 320; I.car_a = I.car_b = 2;
    ctrl_init(); T(2, 0, 0, 1, 1);
}
#define USERS(a, b) CK(O.user_a == (a) && O.user_b == (b))

static void cards_two(void) {
    for (int late = 0; late < 2; late++) {                                 /* C1, C2 */
        bare(); pc = 5; for (int i = 0; i < 6000 + late; i++) { tick(); USERS(0, 0); }
        pa = 1; tick();
        if (late) { USERS(0, 0); CK(!O.relay_a && O.card_msg == 2); }
        else { USERS(5, 0); CK(O.relay_a && O.lock_a); }
    }
    bare(); pc = 5; tick(); pa = 1; tick(); pb = 1; T(5, 320, 0, 2, 1);    /* C4 */
    USERS(5, 0); CK(O.card_msg == 2);
    bare(); pc = 5; tick(); pb = 1; T(5, 0, 320, 1, 2); USERS(0, 5);       /* 먼저 누른 B로 */
    bare(); pc = 5; tick(); pa = pb = 1; T(5, 320, 0, 2, 1); USERS(5, 0);  /* C5 */
    bare(); pc = 5; tick(); pc = 7; tick(); pa = 1; T(5, 320, 0, 2, 1); USERS(7, 0); /* C6 */
    bare(); pc = 5; tick(); I.stop_btn_a = 1; pa = 1; tick(); USERS(0, 0); I.stop_btn_a = 0; /* 정지를 누른 채의 시작 */
    bare(); pc = 5; pa = 1; T(5, 320, 0, 2, 1);                            /* C7 */
    pc = 5; T(1, 0, 0, 1, 1); USERS(0, 0); pb = 1; T(3, 0, 0, 1, 1);
    bare(); pc = 5; pa = 1; tick(); pc = 7; tick(); USERS(5, 7); pb = 1; T(10, 200, 0, 2, 4); /* C8 */
    pc = 9; T(1, 200, 200, 2, 2); CK(O.card_msg == 1); USERS(5, 7); T(30, 200, 200, 2, 2);
    pc = 5; UP(5, 0, 201, 1, 2); USERS(0, 7);                              /* 대기 카드 9는 없었음 */
    bare(); I.car_b = 0; pc = 5; T(1, 0, 0, 1, 0); USERS(5, 0);            /* C13, C14 */
    I.car_b = 2; T(5, 0, 0, 1, 1); USERS(5, 0); pc = 5; tick(); USERS(0, 0);
    pb = 1; T(5, 0, 320, 1, 2); USERS(0, 5);
    bare(); I.car_b = 0; pc = 5; tick(); for (int i = 0; i < 5000; i++) tick(); /* 다시 대면 10분을 새로 */
    pc = 5; tick(); for (int i = 0; i < 6000; i++) tick();
    USERS(5, 0); tick(); USERS(0, 0);
    bare(); pc = 5; pa = 1; tick(); pc = 7; pb = 1; T(5, 200, 0, 2, 4);    /* C15 */
    I.stop_btn_b = 1; UP(5, 201, 0, 2, 1); USERS(5, 7); CK(!O.lock_b); I.stop_btn_b = 0;
    a_only(0, 320); pb = 1; T(5, 200, 0, 2, 4); pc = 2; UP(5, 201, 0, 2, 1); USERS(1, 0); CK(!O.lock_b); /* D12 */
    full_a(); pa = 1; T(1000, 0, 320, 4, 2); pc = 1; T(1, 0, 320, 1, 2); CK(!O.lock_a); /* D41 */
    reauth(1); pa = 1; T(5990, 0, 320, 4, 2); T(10, 0, 200, 4, 2); T(5, 200, 200, 2, 2);
    bare(); I.car_a = I.car_b = 0; pc = 5; T(6000, 0, 0, 0, 0); I.car_b = 2; T(1, 0, 0, 0, 1); USERS(0, 5); /* 미리 댄 카드 */
    T(1, 0, 0, 0, 1); USERS(0, 0);
    /* 다 찬 차의 시작은 예약이 켜져 있을 때만 카드를 가져감 */
    bare(); I.car_a = 3; tick(); pc = 5; tick(); pa = 1; tick(); USERS(0, 0);
    I.sched_on_a = 1; I.sched_start_a_min = 1380; I.sched_end_a_min = 360; CLOCK(720); tick(); pa = 1; tick(); USERS(5, 0);
    for (int i = 0; i < 7000; i++) tick();
    USERS(5, 0); I.car_a = 2; T(5, 0, 0, 4, 1); CLOCK(1380); T(5, 320, 0, 2, 1);
}

/* 인증되지 않은 A의 예약 */
static void sched_bare(int clock, int car_b) {
    bare(); I.car_b = car_b; I.sched_on_a = 1; I.sched_start_a_min = 1380; I.sched_end_a_min = 360;
    CLOCK(clock); T(2, 0, 0, 1, car_b ? 1 : 0);
}
static void cards_sched(void) {
    sched_bare(720, 0); pc = 1; T(5, 0, 0, 1, 0); USERS(1, 0); pa = 1; T(7000, 0, 0, 4, 0); /* E3 */
    CK(!O.lock_a); CLOCK(1380); T(5, 320, 0, 2, 0); CK(O.lock_a);
    sched_bare(720, 0); pa = 1; tick(); CK(O.card_msg == 2 && O.lamp_a == 1);
    I.stop_btn_a = 1; tick(); I.stop_btn_a = 0; I.sched_on_a = 0; T(20, 0, 0, 1, 0);
    sched_bare(100, 0); pc = 1; T(5, 320, 0, 2, 0);                        /* E14, E15 */
    sched_bare(720, 0); I.sched_on_a = 0; T(20, 0, 0, 1, 0);               /* E24 */
    sched(720); press_stop(); I.sched_on_a = 0; T(5995, 0, 0, 1, 0);       /* E25 */
    USERS(1, 0); T(10, 0, 0, 1, 0); USERS(0, 0);
    night(); CLOCK(360); T(5, 0, 0, 4, 0); CK(O.lock_a); press_stop();     /* E26 */
    CK(O.lock_a && O.lamp_a == 4); USERS(1, 0); CLOCK(1380); T(50, 0, 0, 1, 0); CK(O.lock_a);
    CLOCK(360); T(5, 0, 0, 4, 0); CLOCK(1380); T(5, 320, 0, 2, 0);
    sched_bare(1379, 0); CLOCK(1380); T(20, 0, 0, 1, 0);                   /* E27 */
    sched_bare(720, 0); pc = 1; for (int i = 0; i <= 6000; i++) { tick(); USERS(1, 0); } /* E28 */
    tick(); USERS(0, 0); CLOCK(1380); T(20, 0, 0, 1, 0);
    sched_bare(1375, 0); pc = 1; T(3000, 0, 0, 1, 0); CLOCK(1380); T(7000, 320, 0, 2, 0); /* E29 */
    sched_bare(1375, 2); pc = 1; T(3000, 0, 0, 1, 1); USERS(0, 0);         /* E30 */
    CLOCK(1380); T(5, 320, 0, 2, 1); USERS(1, 0);
    sched_bare(1375, 2); pc = 1; T(30, 0, 0, 1, 1); pb = 1; T(5, 0, 320, 1, 2); /* E31 */
    CLOCK(1380); T(50, 0, 320, 1, 2); USERS(0, 1);
    sched_bare(1400, 2); pc = 1; T(5, 320, 0, 2, 1);                       /* E32 */
    sched(720); press_stop(); CLOCK(800); pa = 1; T(5, 0, 0, 4, 0); CLOCK(1380); T(5, 320, 0, 2, 0); /* E33 */
    sched(800); pc = 1; T(5, 0, 0, 4, 0); USERS(1, 0); CLOCK(1380); T(5, 320, 0, 2, 0); /* E34 */
    CLOCK(360); tick(); CK(O.lock_a); pc = 1; T(5, 0, 0, 4, 0); CK(!O.lock_a); USERS(1, 0); next_night();
    night(); CLOCK(-1); T(5, 0, 0, 4, 0); pc = 1; T(5, 0, 0, 4, 0); CK(!O.lock_a); /* E35 */
    CLOCK(1410); T(50, 0, 0, 1, 0); next_night();
    night(); CLOCK(-1); tick(); pc = 1; I.sched_on_a = 0; T(50, 0, 0, 1, 0); USERS(0, 0); /* 카드와 예약 끄기가 같은 주기 */
    night(); I.car_a = 3; T(5, 0, 0, 3, 0); CK(O.lock_a); pc = 1; T(5, 0, 0, 3, 0); /* 다 찬 뒤 풀어도 다음 예약은 유효 */
    CK(!O.lock_a); USERS(1, 0); I.car_a = 2; T(5, 0, 0, 1, 0); next_night();
}

static void cards_corner(void) {
    /* 건너뛰기로 한 예약 시간에는 카드가 그 커넥터로 저절로 가지 않음 (작성자 17) */
    sched_bare(720, 2); press_stop(); CLOCK(1380); T(3, 0, 0, 1, 1); pc = 1; T(5, 0, 0, 1, 1); USERS(0, 0);
    pb = 1; T(5, 0, 320, 1, 2); USERS(0, 1);
    /* 본인 멈춤과 예약 끄기가 같은 주기이면, 대기 카드가 옮겨 와도 저절로 시작하지 않음 */
    night(); CLOCK(360); tick(); pc = 7; tick(); USERS(1, 0); tick();
    pc = 1; I.sched_on_a = 0; T(20, 0, 0, 1, 0); USERS(7, 0);
}

/* 무작위: 잠금은 본인 카드나 차 없음으로만 풀리고, 충전은 정해진 까닭으로만 끝난다 */
static void random_cards(void) {
    static const int ids[] = {1, 1, 2, 2, 3, 99};
    long unlocks = 0, starts = 0;
    int prev = 0;
    bare(); srand(5);
    I.sched_start_a_min = 600; I.sched_end_a_min = 700; I.sched_start_b_min = 650; I.sched_end_b_min = 640;
    for (long i = 0; i < 3000000; i++) {
        ctrl_out_t p = O;
        if (rand() % 100 == 0) I.clock_min = (I.clock_min + 1) % 1440;
        if (rand() % 5000 == 0) I.clock_min = rand() % 1442 - 1;
        if (rand() % 3000 == 0) I.sched_on_a = rand() % 2;
        if (rand() % 3000 == 0) I.sched_on_b = rand() % 2;
        if (rand() % 1000 == 0) I.car_a = rand() % 4;
        if (rand() % 1000 == 0) I.car_b = rand() % 4;
        if (rand() % 500 == 0) LOAD(rand() % 380);
        I.stop_btn_a = rand() % 60 == 0; I.stop_btn_b = rand() % 60 == 0;
        pa = rand() % 60 == 0; pb = rand() % 60 == 0;
        pc = rand() % 3 ? prev : (rand() % 40 ? 0 : ids[rand() % 6]);
        int card = pc, fresh = card >= 1 && card <= 50 && card != prev;
        prev = card;
        tick();
        struct { int l0, l1, u0, u1, r0, r1, car, stop, start, on; } c[2] = {
            {p.lock_a, O.lock_a, p.user_a, O.user_a, p.relay_a, O.relay_a, I.car_a, I.stop_btn_a, I.start_btn_a, I.sched_on_a},
            {p.lock_b, O.lock_b, p.user_b, O.user_b, p.relay_b, O.relay_b, I.car_b, I.stop_btn_b, I.start_btn_b, I.sched_on_b}};
        for (int k = 0; k < 2; k++) {
            int mine = c[k].u0 && card == c[k].u0;
            CK(!(c[k].l0 && !c[k].l1) || c[k].car == 0 || (mine && (fresh || c[k].stop)));
            CK(!(c[k].l0 && mine && fresh) || (!c[k].l1 && !c[k].r1));
            CK(!(c[k].l0 && c[k].l1) || c[k].u0 == c[k].u1);
            CK(!(c[k].r0 && mine && (fresh || c[k].stop)) || !c[k].r1);
            CK(c[k].car != 0 || (!c[k].l1 && !c[k].u1));
            CK(!(c[k].r1 && !c[k].r0) || !c[k].stop);
            /* 예약이 없고 여유가 있으면, 혼자 충전하는 차는 남이 멈출 수 없다 */
            if (c[k].r0 && !c[1 - k].r0 && c[k].car == 2 && !c[k].on && !mine && 400 - I.home_load_da >= 60)
                CK(c[k].r1);
            unlocks += c[k].l0 && !c[k].l1; starts += c[k].r1 && !c[k].r0;
        }
        CK(!card || O.card_msg == (card == 99 ? 2 : 1));
    }
    CK(unlocks > 1000); CK(starts > 1000);
}

/* ---- 고장과 과열 (requests/6.md, requirements.md 7절 F1~F39). A와 B에 똑같이 돌린다 ---- */
#define FT(f, r) CK(O.fault_a == (f) && O.need_reset_a == (r))
#define TF(n, a, b, la, lb, f, r) do { for (int i_ = 0; i_ < (n); i_++) { T(1, a, b, la, lb); FT(f, r); } } while (0)
static void fone(void) { two(); I.car_b = 0; pa = 1; T(5, 320, 0, 2, 0); }  /* A만 충전 중, B는 차 없음 */
static void leak(int n, int lamp) { I.leak_a = 1; TF(n, 0, 0, lamp, 0, 1, 0); I.leak_a = 0; }
static void f3(void) { fone(); leak(10, 4); CK(!O.lock_a && O.user_a == 1); }
static void f6(void) {  /* 세 번째 고장이 난 주기까지 (0, 10000, 20000번째 주기) */
    fone();
    for (int k = 0; k < 2; k++) {
        leak(1, 4); TF(600, 0, 0, 4, 0, 1, 0); TF(9399, 320, 0, 2, 0, 0, 0); CK(O.lock_a);
    }
    I.leak_a = 1; TF(1, 0, 0, 4, 0, 1, 1); I.leak_a = 0; CK(!O.lock_a);
}
static void press_reset(void) { I.reset_btn = 1; }
static void third_at(int clock) {  /* 예약이 걸린 채 clock에 세 번째 고장. 원인은 바로 없어짐 */
    sched(clock); tick();
    for (int k = 0; k < 3; k++) {
        I.leak_a = 1; tick(); FT(1, k == 2); I.leak_a = 0;
        for (int i = 0; i < 602; i++) tick();
        FT(k == 2, k == 2);
    }
}

static void faults(void) {
    fone(); I.temp_a_dc = 901; TF(1, 0, 0, 4, 0, 2, 0); CK(out(0,0,4,0,1));        /* F1 */
    I.temp_a_dc = 850; TF(600, 0, 0, 4, 0, 2, 0); TF(9, 160, 0, 2, 0, 0, 0);       /* F24 */
    fone(); I.temp_a_dc = 900; TF(9, 160, 0, 2, 0, 0, 0);                          /* F2 */
    f3(); TF(600, 0, 0, 4, 0, 1, 0); TF(9, 320, 0, 2, 0, 0, 0); CK(O.lock_a);      /* F3 */
    f3(); TF(290, 0, 0, 4, 0, 1, 0); leak(1, 4); TF(600, 0, 0, 4, 0, 1, 0);        /* F4 */
    TF(5, 320, 0, 2, 0, 0, 0); leak(1, 4);                                         /* 이것이 두 번째 */
    both(0); I.leak_a = 1; UP(1, 0, 201, 4, 2); I.leak_a = 0; CK(!O.lock_a && O.lock_b); /* F5 */
    UP(119, 0, 202, 4, 2); T(481, 0, 320, 4, 2); FT(1, 0);
    T(10, 0, 200, 4, 2); FT(0, 0); T(9, 200, 200, 2, 2); CK(O.lock_a);
    f6(); TF(9999, 0, 0, 4, 0, 1, 1); press_reset(); TF(1, 320, 0, 2, 0, 0, 0);    /* F6, F7 */
    CK(O.lock_a); I.reset_btn = 0;
    for (int k = 0; k < 2; k++) { leak(1, 4); TF(600, 0, 0, 4, 0, 1, 0); TF(5, 320, 0, 2, 0, 0, 0); }
    I.leak_a = 1; TF(1, 0, 0, 4, 0, 1, 1);
    press_reset(); TF(5, 0, 0, 4, 0, 1, 1); I.leak_a = 0; TF(700, 0, 0, 4, 0, 1, 1); /* F8 */
    I.reset_btn = 0; TF(1, 0, 0, 4, 0, 1, 1); press_reset(); TF(5, 320, 0, 2, 0, 0, 0);
    f3(); TF(90, 0, 0, 4, 0, 1, 0); press_reset(); TF(1, 0, 0, 4, 0, 1, 0);        /* F9 */
    I.reset_btn = 0; TF(509, 0, 0, 4, 0, 1, 0); TF(5, 320, 0, 2, 0, 0, 0);
    f3(); TF(90, 0, 0, 4, 0, 1, 0); I.stop_btn_a = 1; TF(5, 0, 0, 4, 0, 1, 0);     /* F10 */
    I.stop_btn_a = 0; TF(505, 0, 0, 4, 0, 1, 0); CK(O.user_a == 1); TF(5, 320, 0, 2, 0, 0, 0);
    f3(); TF(90, 0, 0, 4, 0, 1, 0); pc = 1; TF(1, 0, 0, 1, 0, 1, 0); CK(!O.user_a); /* F11 */
    TF(509, 0, 0, 1, 0, 1, 0); TF(50, 0, 0, 1, 0, 0, 0);
    f3(); TF(90, 0, 0, 4, 0, 1, 0); I.stop_btn_a = 1; TF(5, 0, 0, 4, 0, 1, 0);     /* 정지 중에 본인 카드 */
    pc = 1; TF(1, 0, 0, 1, 0, 1, 0); I.stop_btn_a = 0; TF(504, 0, 0, 1, 0, 1, 0); TF(50, 0, 0, 1, 0, 0, 0);
    f3(); TF(90, 0, 0, 4, 0, 1, 0); pa = 1; TF(510, 0, 0, 4, 0, 1, 0); TF(5, 320, 0, 2, 0, 0, 0); /* F12 */
    f3(); TF(90, 0, 0, 4, 0, 1, 0); I.car_a = 0; TF(510, 0, 0, 0, 0, 1, 0); CK(!O.user_a); /* F13 */
    TF(5, 0, 0, 0, 0, 0, 0);
    fone(); I.car_a = 3; tick(); CK(O.lock_a); leak(1, 3); CK(!O.lock_a);          /* F14 */
    TF(600, 0, 0, 3, 0, 1, 0); TF(5, 0, 0, 3, 0, 0, 0); CK(!O.lock_a);
    two(); I.car_a = I.car_b = 0; ctrl_init(); leak(3, 0);                         /* F15 */
    I.car_a = 2; TF(600, 0, 0, 1, 0, 1, 0); FT(1, 0); TF(5, 0, 0, 1, 0, 0, 0);     /* 이어지던 고장은 세지 않음 */
    for (int k = 0; k < 2; k++) { leak(1, 1); TF(600, 0, 0, 1, 0, 1, 0); T(3, 0, 0, 1, 0); }
    I.leak_a = 1; TF(1, 0, 0, 1, 0, 1, 1);
    fone(); I.temp_a_dc = 950; leak(10, 4); TF(10, 0, 0, 4, 0, 2, 0);              /* F16 */
    I.temp_a_dc = 0; TF(600, 0, 0, 4, 0, 2, 0); TF(5, 320, 0, 2, 0, 0, 0);
    f6(); I.car_a = 0; TF(5, 0, 0, 0, 0, 1, 1); CK(!O.user_a); I.car_a = 2; pc = 3; /* F27 */
    TF(1, 0, 0, 1, 0, 1, 1); pa = 1; TF(1000, 0, 0, 1, 0, 1, 1); press_reset(); TF(1, 0, 0, 1, 0, 0, 0);
    pa = 1; TF(5, 320, 0, 2, 0, 0, 0);
    /* F26: 두 번 고장 난 뒤 차를 바꾸면 처음부터 셈 */
    fone(); for (int k = 0; k < 2; k++) { leak(1, 4); TF(600, 0, 0, 4, 0, 1, 0); T(5, 320, 0, 2, 0); }
    I.car_a = 0; T(1, 0, 0, 0, 0); I.car_a = 2; pc = 1; T(1, 0, 0, 1, 0); pa = 1; T(5, 320, 0, 2, 0);
    leak(1, 4); TF(600, 0, 0, 4, 0, 1, 0); TF(5, 320, 0, 2, 0, 0, 0);
    /* F33: 누르고 있던 정지 */
    f3(); TF(90, 0, 0, 4, 0, 1, 0); I.stop_btn_a = 1; TF(510, 0, 0, 4, 0, 1, 0); TF(90, 320, 0, 2, 0, 0, 0);
    f3(); TF(90, 0, 0, 4, 0, 1, 0); LOAD(341); I.stop_btn_a = 1; TF(510, 0, 0, 4, 0, 1, 0); /* F34 */
    TF(90, 0, 0, 4, 0, 0, 0); I.stop_btn_a = 0; TF(100, 0, 0, 4, 0, 0, 0); I.stop_btn_a = 1; TF(1, 0, 0, 1, 0, 0, 0);
    LOAD(0); I.stop_btn_a = 0; TF(200, 0, 0, 1, 0, 0, 0);
    f6(); TF(100, 0, 0, 4, 0, 1, 1); I.stop_btn_a = 1; TF(3, 0, 0, 4, 0, 1, 1);    /* F35 */
    I.stop_btn_a = 0; TF(700, 0, 0, 4, 0, 1, 1); press_reset(); TF(5, 320, 0, 2, 0, 0, 0);
    fone(); I.car_a = 1; leak(10, 4); I.car_a = 2; TF(600, 0, 0, 4, 0, 1, 0); TF(5, 320, 0, 2, 0, 0, 0); /* F36 */
    f3(); TF(90, 0, 0, 4, 0, 1, 0); I.car_a = 3; TF(100, 0, 0, 3, 0, 1, 0);        /* F38 */
    I.car_a = 2; TF(410, 0, 0, 1, 0, 1, 0); TF(200, 0, 0, 1, 0, 0, 0);
    f3(); TF(90, 0, 0, 4, 0, 1, 0); I.cable_a_da = 50; TF(1, 0, 0, 1, 0, 1, 0);    /* F39 */
    I.cable_a_da = 320; TF(509, 0, 0, 1, 0, 1, 0); TF(200, 0, 0, 1, 0, 0, 0);
    /* 초과로 끊을 바로 그 주기에 고장 (작성자 25) */
    fone(); fix_a = 340; T(51, 320, 0, 2, 0); leak(1, 4); fix_a = -1; TF(600, 0, 0, 4, 0, 1, 0); T(5, 320, 0, 2, 0);
    /* 여유 부족과 겹친 고장은 쉰 기록이 아님: 뒤에 두 번 더 쉬어도 긴 쉼이 아님 */
    fone(); LOAD(341); leak(1, 4); LOAD(0); TF(600, 0, 0, 4, 0, 1, 0);
    for (int k = 0; k < 2; k++) { T(5, 320, 0, 2, 0); LOAD(341); T(1, 0, 0, 4, 0); LOAD(0); T(100, 0, 0, 4, 0); }
    T(5, 320, 0, 2, 0);
    /* 기다림 중의 고장: 60초 제한은 그대로 흐른다 */
    two(); I.car_b = 0; I.car_a = 1; pa = 1; T(1, 0, 0, 4, 0); I.leak_a = 1; T(600, 0, 0, 4, 0); T(1, 0, 0, 1, 0);
    /* 고장 중에 누른 시작은 카드가 없어도 안내하지 않는다 */
    bare(); I.leak_a = 1; tick(); pa = 1; tick(); CK(O.card_msg == 0);
    /* 리셋 한 번에 두 커넥터 */
    both(0);
    for (int k = 0; k < 3; k++) { I.leak_a = I.leak_b = 1; tick(); I.leak_a = I.leak_b = 0; for (int i = 0; i < 1000; i++) tick(); }
    CK(O.need_reset_a && O.need_reset_b); press_reset(); tick();
    CK(!O.need_reset_a && !O.need_reset_b && !O.fault_a && !O.fault_b && (O.relay_a || O.relay_b));
}

static void faults_sched(void) {
    sched(1379); tick(); I.leak_a = 1; tick(); CLOCK(1380); TF(5, 0, 0, 4, 0, 1, 0); /* F17 */
    I.leak_a = 0; TF(600, 0, 0, 4, 0, 1, 0); TF(5, 320, 0, 2, 0, 0, 0);
    I.leak_a = 1; tick(); CLOCK(360); I.leak_a = 0; tick(); CLOCK(361); for (int i = 0; i < 700; i++) tick();
    CK(out(0,0,4,0,1)); FT(0, 0); next_night();
    third_at(1300); T(2, 0, 0, 4, 0); CLOCK(1380); TF(5, 0, 0, 1, 0, 1, 1); CLOCK(1410); /* F28 */
    press_reset(); TF(100, 0, 0, 1, 0, 0, 0); CK(O.user_a == 1); I.reset_btn = 0; next_night();
    third_at(1300); CLOCK(1380); tick(); CLOCK(1410); press_reset(); tick(); I.reset_btn = 0; tick(); CLOCK(1420); /* F29. 정비 모드의 시작은 예약을 따지지 않으므로 열쇠를 되돌린 뒤 누른다 */
    pa = 1; TF(5, 320, 0, 2, 0, 0, 0); CLOCK(360); T(5, 0, 0, 4, 0);
    third_at(1300); CLOCK(1350); press_reset(); TF(5, 0, 0, 4, 0, 0, 0); CLOCK(1380); T(5, 320, 0, 2, 0); /* F30 */
    third_at(1400); CLOCK(1430); TF(2, 0, 0, 4, 0, 1, 1); press_reset(); TF(5, 320, 0, 2, 0, 0, 0); /* F31 */
    third_at(1300); CLOCK(1380); tick(); CLOCK(1390); I.car_a = 0; tick(); I.car_a = 2; pc = 3; tick(); /* F32 */
    CK(O.user_a == 3); CLOCK(1395); press_reset(); TF(50, 0, 0, 1, 0, 0, 0); pa = 1; T(5, 320, 0, 2, 0);
    third_at(1300); CLOCK(1380); tick(); I.car_a = 0; tick(); press_reset(); tick(); FT(0, 0);  /* 작성자 23 */
    I.car_a = 2; pc = 3; T(5, 320, 0, 2, 0);
    third_at(1300); CLOCK(-1); tick(); CLOCK(1385); TF(2, 0, 0, 1, 0, 1, 1); press_reset(); T(20, 0, 0, 1, 0); /* 시각이 잠깐 이상 */
    sched(1300); tick(); leak(1, 4); press_stop(); for (int i = 0; i < 700; i++) tick();        /* F37 */
    skip_night(); next_night();
}

static void heat(void) {
    fone(); I.temp_a_dc = 800; T(5, 320, 0, 2, 0); I.temp_a_dc = 801; T(50, 160, 0, 2, 0);       /* F18 */
    I.temp_a_dc = 750; T(50, 160, 0, 2, 0); I.temp_a_dc = 749; UP(160, 161, 0, 2, 0); T(9, 320, 0, 2, 0);
    both(0); I.temp_a_dc = 801; T(60, 100, 200, 2, 2);                                            /* F19 */
    I.car_b = 0; T(150, 100, 0, 2, 0); I.temp_a_dc = 0; UP(220, 101, 0, 2, 0); T(9, 320, 0, 2, 0);
    both(0); I.temp_a_dc = 801; T(5, 100, 200, 2, 2); I.car_a = 3; UP(120, 0, 201, 3, 2);
    both(0); I.temp_b_dc = 801; T(5, 200, 100, 2, 2); I.car_a = 3; T(5, 0, 100, 3, 2);
    fone(); LOAD(300); T(5, 100, 0, 2, 0); I.temp_a_dc = 801; T(9, 60, 0, 2, 0);                  /* F20 */
    both(340); I.temp_a_dc = 801; T(9, 30, 30, 2, 2);                                             /* F21 */
    fone(); I.temp_a_dc = 801; T(5, 160, 0, 2, 0); I.car_b = 2; T(1, 160, 0, 2, 1); pc = 2; tick(); /* F22 */
    pb = 1; T(10, 160, 0, 2, 4); T(30, 160, 200, 2, 2);
    two(); I.car_b = 0; I.temp_a_dc = 820; pa = 1; T(9, 160, 0, 2, 0);                            /* F23 */
    fone(); fix_a = 320; I.temp_a_dc = 801; TF(52, 160, 0, 2, 0, 0, 0); TF(9, 0, 0, 1, 0, 0, 0);  /* F25 */
    fone(); I.temp_a_dc = 801; T(5, 160, 0, 2, 0); LOAD(300); T(5, 100, 0, 2, 0);                 /* 열 상한은 그대로 */
    LOAD(0); UP(60, 101, 0, 2, 0); T(50, 160, 0, 2, 0);
    /* 뜨거워서 낮춘 뒤 5초는 즉시 끊지 않음 (R23): 집 사용량으로 한도를 넘긴 상태 */
    both(0); fix_a = 212; fix_b = 200; I.temp_a_dc = 801; T(1, 0, 201, 1, 2);
    both(0); I.temp_a_dc = 801; T(1, 100, 200, 2, 2); fix_a = 201; fix_b = 200; T(50, 100, 200, 2, 2);
    T(1, 0, 201, 1, 2);
}

/* 고장, 리셋 기다림, 잠금, 열 상한을 따로 만든 모형과 견준다 */
static void random_faults(void) {
    int f[2] = {0}, n[2] = {0}, r[2] = {0}, t[2] = {0}, hot[2] = {0}, cap[2] = {0}, pr = 1, resets = 0, heats = 0;
    bare(); ctrl_init(); srand(6);
    for (long i = 0; i < 4000000; i++) {
        ctrl_out_t p = O;
        int32_t *lk_[2] = {&I.leak_a, &I.leak_b}, *tp[2] = {&I.temp_a_dc, &I.temp_b_dc}, *car[2] = {&I.car_a, &I.car_b};
        for (int k = 0; k < 2; k++) {
            *lk_[k] = *lk_[k] ? rand() % 20 != 0 : rand() % 3000 == 0;
            if (rand() % 600 == 0) *tp[k] = rand() % 6 ? 700 + rand() % 200 : 895 + rand() % 12;
            if (rand() % 6000 == 0) *car[k] = rand() % 4;
            if (*car[k] != 2 && rand() % 300 == 0) *car[k] = 2;
        }
        I.reset_btn = rand() % 500 == 0 || (I.reset_btn && rand() % 5);
        if (rand() % 1000 == 0) LOAD(rand() % 360);
        I.stop_btn_a = rand() % 400 == 0; I.stop_btn_b = rand() % 400 == 0;
        pa = rand() % 100 == 0; pb = rand() % 100 == 0; pc = rand() % 100 ? 0 : 1 + rand() % 2;
        tick();
        int fo[2] = {O.fault_a, O.fault_b}, ro[2] = {O.need_reset_a, O.need_reset_b}, of[2] = {O.offer_a_da, O.offer_b_da};
        int po[2] = {p.offer_a_da, p.offer_b_da};
        for (int k = 0; k < 2; k++) {
            int in = *car[k] >= 1 && *car[k] <= 3, rn = I.reset_btn && !pr;
            if (*lk_[k] || *tp[k] > 900) {
                if (!f[k] && in && ++n[k] == 3) r[k] = 1;
                f[k] = *lk_[k] ? 1 : 2; t[k] = 0;
            } else if (f[k] && r[k]) { if (rn) { f[k] = n[k] = r[k] = 0; resets++; } }
            else if (f[k] && t[k]++ == 600) f[k] = 0;
            if (!in && !r[k]) n[k] = 0;
            CK(fo[k] == f[k] && ro[k] == r[k]);
            int was = hot[k];
            hot[k] = *tp[k] > 800 ? 1 : *tp[k] < 750 ? 0 : was;
            if (!of[k]) cap[k] = 0;
            else if (hot[k] && !was && po[k]) { cap[k] = po[k] / 2 < 60 ? 60 : po[k] / 2; heats++; }
            if (of[k] && hot[k] && cap[k]) CK(of[k] <= cap[k]);
            if (!hot[k]) cap[k] = 0;
            CK(!(po[k] && of[k]) || of[k] <= po[k] + 1);
        }
        CK(of[0] + of[1] <= 400 - I.home_load_da);
        CK(!of[0] || !of[1] || hot[0] || hot[1] || of[0] == of[1] || (po[0] != po[1]));
        pr = I.reset_btn;
    }
    CK(resets > 20); CK(heats > 100);
}

/* ---- 태양광 (requests/7.md, requirements.md 7절 G1~G31) ---- */
#define SUN(x) (I.solar_spare_da = (x))
/* 둘 다 꽂힘. A만 태양광 모드이고, 햇빛 s가 이미 60초 넘게 이어졌음 */
static void sun_two(int s) { two(); I.solar_on_a = 1; SUN(s); T(700, 0, 0, 1, 1); }
static void sun_a(int s) { sun_two(s); I.car_b = 0; pa = 1; T(5, s, 0, 2, 0); }  /* A만 충전 중 */
static void sun_b(void) {  /* 둘 다 충전 중, B는 태양광 모드가 아님 */
    sun_two(100); pa = 1; T(5, 100, 0, 2, 1); pb = 1; T(10, 100, 0, 2, 4); T(20, 100, 100, 2, 2);
}
static void solar_one(void) {  /* A와 B에 똑같이 돌린다 */
    sun_a(100); T(500, 100, 0, 2, 0); CK(O.lock_a);                              /* G1 */
    sun_two(59); I.car_b = 0; pa = 1; T(50, 0, 0, 4, 0); SUN(60); T(600, 0, 0, 4, 0); T(9, 60, 0, 2, 0);  /* G2 */
    sun_two(40); I.car_b = 0; SUN(100); T(200, 0, 0, 1, 0); pa = 1; T(400, 0, 0, 4, 0); T(9, 100, 0, 2, 0); /* G2-1 */
    sun_two(40); I.car_b = 0; SUN(100); T(595, 0, 0, 1, 0); pa = 1; T(5, 0, 0, 4, 0); T(9, 100, 0, 2, 0);   /* G2-2 */
    sun_two(40); I.car_b = 0; SUN(100); T(600, 0, 0, 1, 0); pa = 1; T(9, 100, 0, 2, 0);
    sun_two(40); I.car_b = 0; SUN(100); T(200, 0, 0, 1, 0); pa = 1; T(200, 0, 0, 4, 0);                     /* G2-3 */
    SUN(59); T(1, 0, 0, 4, 0); SUN(100); T(600, 0, 0, 4, 0); T(9, 100, 0, 2, 0);
    sun_a(100); SUN(150); UP(50, 101, 0, 2, 0); T(9, 150, 0, 2, 0);              /* G3 */
    sun_a(100); SUN(80); T(9, 80, 0, 2, 0);                                      /* G4 */
    static const int bad[] = {40, -1, 501};                                      /* G5, G25 */
    for (int k = 0; k < 3; k++) {
        sun_a(100); SUN(bad[k]); T(6000, 60, 0, 2, 0); T(9, 0, 0, 4, 0); CK(O.lock_a);
    }
    sun_a(100); SUN(40); T(3000, 60, 0, 2, 0); SUN(100); T(1, 61, 0, 2, 0);      /* G6 */
    SUN(40); T(3000, 60, 0, 2, 0); T(9, 0, 0, 4, 0);
    sun_a(100); SUN(40); T(6000, 60, 0, 2, 0); T(1000, 0, 0, 4, 0);              /* G7 */
    SUN(100); T(600, 0, 0, 4, 0); T(400, 100, 0, 2, 0); SUN(40); T(100, 0, 0, 4, 0);
    pc = 1; T(1, 0, 0, 1, 0); CK(!O.lock_a); SUN(100); T(700, 0, 0, 1, 0);       /* G8 */
    pc = 1; tick(); pa = 1; T(9, 100, 0, 2, 0); SUN(40); T(6000, 60, 0, 2, 0); T(9, 0, 0, 4, 0);
    sun_a(100); I.solar_on_a = 0; UP(220, 101, 0, 2, 0); T(9, 320, 0, 2, 0);     /* G9 */
    fone(); I.solar_on_a = 1; SUN(40); T(6000, 60, 0, 2, 0); T(9, 0, 0, 4, 0);   /* G10 */
    sun_two(40); I.car_b = 0; pa = 1; T(200, 0, 0, 4, 0); I.solar_on_a = 0; T(9, 320, 0, 2, 0); /* G11 */
    for (int k = 0; k < 2; k++) {                                                /* G12 */
        sun_a(100); SUN(40); T(6000, 60, 0, 2, 0); T(100, 0, 0, 4, 0);
        if (k) pa = 1; else I.stop_btn_a = 1;
        T(1, 0, 0, 1, 0); CK(O.lock_a); I.stop_btn_a = 0; SUN(100); T(900, 0, 0, 1, 0);
    }
    sun_b(); T(500, 100, 100, 2, 2);                                             /* G13 */
    SUN(40); T(6000, 60, 60, 2, 2); UP(260, 0, 61, 4, 2); T(9, 0, 320, 4, 2);    /* G14 */
    sun_two(100); pb = 1; T(5, 0, 320, 1, 2); pa = 1; T(10, 0, 100, 4, 2); T(9, 100, 100, 2, 2); /* G16 */
    /* 햇빛이 모자라도 태양광 모드가 아닌 쪽은 세우지 않고, 합류를 기다리는 중이면 A만 쉰다 */
    sun_two(100); pb = 1; T(5, 0, 320, 1, 2); pa = 1; T(5, 0, 100, 4, 2); SUN(59); UP(220, 0, 101, 4, 2);
    sun_a(100); LOAD(341); T(1, 0, 0, 4, 0); LOAD(0); T(100, 0, 0, 4, 0); T(9, 100, 0, 2, 0);    /* G24 */
    /* 햇빛으로 쉰 것은 쉰 기록에 넣지 않는다: 여유로 두 번, 햇빛으로 한 번 쉰 뒤 */
    sun_a(100);
    for (int k = 0; k < 2; k++) { LOAD(341); T(1, 0, 0, 4, 0); LOAD(0); T(100, 0, 0, 4, 0); T(50, 100, 0, 2, 0); }
    SUN(40); T(6000, 60, 0, 2, 0); T(100, 0, 0, 4, 0); SUN(100); T(600, 0, 0, 4, 0); T(9, 100, 0, 2, 0);
    LOAD(341); T(1, 0, 0, 4, 0); LOAD(0); T(2999, 0, 0, 4, 0); T(9, 100, 0, 2, 0);  /* 여유로 세 번째: 긴 쉼 */
    sun_a(100); SUN(40); LOAD(341); T(1, 0, 0, 4, 0); LOAD(0); T(900, 0, 0, 4, 0);  /* 쉬었다 이을 때는 보태지 않음 */
    sched(1400); I.solar_on_a = 1; T(500, 320, 0, 2, 0);                         /* G26, R54 */
    I.sched_on_a = 0; T(6000, 60, 0, 2, 0); T(9, 0, 0, 4, 0);                    /* G27 */
    sched(720); I.solar_on_a = 1; SUN(200); T(700, 0, 0, 4, 0); pa = 1; T(700, 0, 0, 4, 0);      /* G28 */
    CLOCK(1380); T(9, 320, 0, 2, 0); CLOCK(360); T(9, 0, 0, 4, 0);
    sched(720); I.solar_on_a = 1; T(9, 0, 0, 4, 0); I.sched_on_a = 0; T(700, 0, 0, 4, 0);        /* R40, R51 */
    SUN(80); T(600, 0, 0, 4, 0); T(9, 80, 0, 2, 0);
    sun_a(200); I.temp_a_dc = 801; T(9, 100, 0, 2, 0);                           /* G29 */
    sun_a(100); I.temp_a_dc = 801; T(9, 60, 0, 2, 0);
    sun_a(100); fix_a = 100; SUN(80); T(52, 80, 0, 2, 0); T(9, 0, 0, 1, 0);      /* G30 */
    sun_a(100); leak(10, 4); TF(290, 0, 0, 4, 0, 1, 0); SUN(40); TF(310, 0, 0, 4, 0, 1, 0);      /* G31 */
    TF(900, 0, 0, 4, 0, 0, 0); SUN(100); T(600, 0, 0, 4, 0); T(9, 100, 0, 2, 0);
    /* 다 찼던 차의 10분은 햇빛을 기다리는 동안에도 누른 때부터 잰다 (R26) */
    full_a(); I.solar_on_a = 1; SUN(40); pa = 1; T(1000, 0, 320, 4, 2); SUN(150);
    T(4990, 0, 320, 4, 2); T(10, 0, 150, 4, 2); T(9, 150, 150, 2, 2);
    /* 60초 제한은 햇빛을 기다리는 쉼에 없다. car=1인 동안에는 "기다림"이다 */
    sun_two(100); I.car_b = 0; I.car_a = 1; pa = 1; T(300, 0, 0, 4, 0); SUN(40); I.car_a = 2; T(5000, 0, 0, 4, 0);
    SUN(100); T(600, 0, 0, 4, 0); T(9, 100, 0, 2, 0);
    /* 모드를 껐다 켜도 보탠 시간은 이어진다 (Y4) */
    sun_a(100); SUN(40); T(4000, 60, 0, 2, 0); I.solar_on_a = 0; UP(50, 61, 0, 2, 0); I.solar_on_a = 1;
    T(2000, 60, 0, 2, 0); T(9, 0, 0, 4, 0);
}
static void solar_both(int s) {  /* 둘 다 태양광 모드로 충전 중 */
    sun_two(s); I.solar_on_b = 1; pa = 1; tick(); pb = 1;
    for (int i = 0; i < 300; i++) tick();
    T(1, s / 2, s / 2, 2, 2);
}
static void solar_two(void) {  /* A가 먼저인 것이 있어 뒤집지 않는다 */
    solar_both(200); T(700, 100, 100, 2, 2);                                     /* G17 */
    SUN(100); T(6000, 60, 60, 2, 2); UP(40, 61, 0, 2, 4); T(900, 100, 0, 2, 4);  /* G18 */
    solar_both(200); SUN(40); T(6000, 60, 60, 2, 2); T(9, 0, 0, 4, 4);           /* G19 */
    solar_both(200); SUN(119); T(6000, 60, 60, 2, 2); UP(9, 61, 0, 2, 4);
    solar_both(200); SUN(120); T(7000, 60, 60, 2, 2);
    sun_two(100); I.solar_on_b = 1; pa = 1; T(5, 100, 0, 2, 1); pb = 1; T(1000, 100, 0, 2, 4);   /* G20 */
    I.car_a = 3; T(9, 0, 100, 3, 2);
    sun_two(40); I.solar_on_b = 1; pa = pb = 1; T(50, 0, 0, 4, 4); SUN(100); T(600, 0, 0, 4, 4); /* G21 */
    T(400, 100, 0, 2, 4); SUN(200); UP(100, 101, 0, 2, 4); T(500, 200, 0, 2, 4); T(10, 100, 0, 2, 4); T(9, 100, 100, 2, 2);
    sun_two(40); I.solar_on_b = 1; pa = pb = 1; T(50, 0, 0, 4, 4); SUN(200); T(600, 0, 0, 4, 4); /* G22 */
    T(90, 200, 0, 2, 4); T(10, 100, 0, 2, 4); T(9, 100, 100, 2, 2);
    solar_both(200); LOAD(300); SUN(100); T(7000, 50, 50, 2, 2);                 /* G23 */
    SUN(99); T(6000, 50, 50, 2, 2); UP(9, 51, 0, 2, 4);                          /* 여유만큼은 있어야 한다 */
    sun_two(100); I.solar_on_b = 1; pa = pb = 1; T(900, 100, 0, 2, 4);           /* 함께 누르면 A만 */
    sun_two(200); I.solar_on_b = 1; pa = pb = 1; T(290, 200, 0, 2, 4); T(10, 100, 0, 2, 4); T(9, 100, 100, 2, 2);
    /* 한쪽이 먼저 10분을 다 쓰면 그쪽만 쉬고, 남은 쪽은 한 대 기준으로 본다 */
    sun_two(200); I.solar_on_b = 1; pa = 1; tick(); SUN(40); T(1000, 60, 0, 2, 1); SUN(200);
    UP(140, 61, 0, 2, 1); T(700, 200, 0, 2, 1); pb = 1; T(10, 100, 0, 2, 4); T(9, 100, 100, 2, 2);
    SUN(100); T(5000, 60, 60, 2, 2); UP(40, 0, 61, 4, 2); T(900, 0, 100, 4, 2);
    /* 합류 대기 중에 두 대 몫이 안 되면 새 쪽만 쉰다 */
    sun_two(200); I.solar_on_b = 1; pa = 1; T(5, 200, 0, 2, 1); pb = 1; T(5, 100, 0, 2, 4); SUN(119);
    UP(19, 101, 0, 2, 4); T(9, 119, 0, 2, 4);
    /* 햇빛이 줄어 낮춘 뒤 5초는 한도를 넘어도 즉시 끊지 않는다 (R23) */
    solar_both(300); LOAD(90); SUN(200); fix_a = 150; fix_b = 150; T(1, 100, 100, 2, 2);
    LOAD(110); T(50, 100, 100, 2, 2); T(1, 0, 0, 1, 1);
}
/* 요청 7의 신고 1: 한 번도 충전하지 못하고 햇빛을 기다린 카드는 24시간까지. A와 B에 똑같이 돌린다 */
static void sun_wait(int clock) {  /* clock에 카드를 대고 시작을 누름. 햇빛 없음 */
    I = (ctrl_in_t){0}; O = (ctrl_out_t){0}; fix_a = fix_b = -1; pa = pb = pc = 0;
    I.home_limit_da = 400; I.cable_a_da = I.cable_b_da = 320; I.car_a = 2; I.solar_on_a = 1; CLOCK(clock);
    ctrl_init(); tick(); pc = 3; tick(); CK(O.user_a == 3); pa = 1; T(5, 0, 0, 4, 0);
}
static void minutes(int from, int n) {  /* 1분에 3주기씩만 흐르게 하고 시각을 옮긴다 */
    for (int m = 0; m < n; m++) { CLOCK((from + m) % 1440); T(3, 0, 0, 4, 0); CK(O.user_a == 3); }
}
static void solar_report1(void) {
    sun_wait(720); minutes(720, 1440); CLOCK(720); T(20, 0, 0, 1, 0); CK(!O.user_a && !O.lock_a);
    SUN(100); T(1000, 0, 0, 1, 0); pc = 3; tick(); CK(O.user_a == 3); pa = 1; T(9, 100, 0, 2, 0);
    sun_wait(720); minutes(720, 1439); SUN(100); CLOCK(719); T(600, 0, 0, 4, 0); T(9, 100, 0, 2, 0);  /* 11:59 */
    CLOCK(720); T(50, 100, 0, 2, 0); CK(O.user_a == 3);
    sun_wait(720); minutes(720, 1439); SUN(100); CLOCK(719); T(599, 0, 0, 4, 0); CLOCK(720); T(9, 0, 0, 1, 0);
    sun_wait(720); CLOCK(1200); T(5, 0, 0, 4, 0); CLOCK(300); T(5, 0, 0, 4, 0); CLOCK(-1); T(5, 0, 0, 4, 0);
    CLOCK(719); T(5, 0, 0, 4, 0); CK(O.user_a == 3); CLOCK(721); T(5, 0, 0, 1, 0); CK(!O.user_a);
    sun_wait(-1); CLOCK(100); T(5, 0, 0, 4, 0); minutes(100, 1440); CLOCK(100); T(1, 0, 0, 1, 0);
    /* 취소하고 다시 걸면 그때부터 잰다 */
    sun_wait(720); minutes(720, 700); pa = 1; T(2, 0, 0, 1, 0); pa = 1; T(2, 0, 0, 4, 0);
    minutes(720 + 699, 1440); CLOCK(1419); T(1, 0, 0, 1, 0);
    /* 한 번이라도 충전했으면 전처럼 제한이 없다 */
    sun_wait(720); SUN(100); T(600, 0, 0, 4, 0); T(9, 100, 0, 2, 0); SUN(0); T(6000, 60, 0, 2, 0);
    minutes(720, 1440); minutes(720, 1440); CK(O.lock_a); SUN(100); T(600, 0, 0, 4, 0); T(9, 100, 0, 2, 0);
    /* 태양광 모드가 아니거나, 햇빛은 충분한데 집의 여유가 모자란 것이면 전과 같다 */
    sun_wait(720); I.solar_on_a = 0; LOAD(341); minutes(720, 1440); minutes(720, 1440); LOAD(0); T(100, 0, 0, 4, 0); T(9, 320, 0, 2, 0);
    sun_wait(720); SUN(100); LOAD(341); minutes(720, 1440); minutes(720, 10); LOAD(0); T(100, 0, 0, 4, 0); T(9, 100, 0, 2, 0);
}
/* 요청 7의 신고 2: 여유가 12A 미만이면 햇빛이 충분한 태양광 차가 다 받고 보통 차는 쉰다 */
static void solar_report2(void) {  /* B가 태양광 모드. A와 B에 똑같이 돌린다 */
#define RB(load) do { two(); I.solar_on_b = 1; SUN(400); LOAD(load); T(700, 0, 0, 1, 1); } while (0)
    RB(300); pa = 1; T(50, 100, 0, 2, 1); pb = 1; T(1, 0, 0, 4, 4); T(2000, 0, 100, 4, 2);  /* A가 먼저 */
    I.car_b = 3; T(100, 0, 0, 4, 3); T(9, 100, 0, 2, 3);                          /* B가 끝나면 A가 이음 */
    RB(300); pb = 1; T(50, 0, 100, 1, 2); pa = 1; T(2000, 0, 100, 4, 2);          /* B가 먼저 */
    LOAD(280); UP(20, 0, 101, 4, 2); T(80, 0, 120, 4, 2); T(10, 0, 60, 4, 2); T(500, 60, 60, 2, 2);  /* 12A */
    LOAD(281); UP(59, 0, 61, 4, 2); T(500, 0, 119, 4, 2);
    RB(300); pa = pb = 1; T(2000, 0, 100, 4, 2);                                  /* 함께 */
    RB(341); pa = pb = 1; T(50, 0, 0, 4, 4); LOAD(300); T(100, 0, 0, 4, 4); T(500, 0, 100, 4, 2);
    RB(0); pa = 1; T(50, 320, 0, 2, 1); pb = 1; T(10, 200, 0, 2, 4); T(50, 200, 200, 2, 2);
    LOAD(300); T(500, 0, 100, 4, 2);                                              /* 충전 중 여유가 줄어듦 */
    SUN(80); T(50, 0, 80, 4, 2);
    SUN(59); T(100, 0, 60, 4, 2); T(10, 0, 50, 4, 2); T(500, 50, 50, 2, 2);       /* 햇빛이 모자라면 전과 같음 */
    I.solar_on_b = 0; T(500, 50, 50, 2, 2);
    /* 예약 시간 안의 차는 양보하지 않는다 */
    RB(300); I.sched_on_a = 1; I.sched_end_a_min = 360; T(9, 100, 0, 2, 1); pb = 1; T(10, 50, 0, 2, 4); T(500, 50, 50, 2, 2);
    /* 다 찼던 태양광 차의 10분 동안은 보통 차가 계속하고, 다 찼던 보통 차의 10분은 누른 때부터 */
    RB(300); pa = 1; tick(); I.car_b = 3; T(5, 100, 0, 2, 3); I.car_b = 2; T(5, 100, 0, 2, 1);
    pb = 1; T(5990, 100, 0, 2, 4); T(1, 50, 0, 2, 4); T(1, 0, 0, 4, 4); T(500, 0, 100, 4, 2);
    RB(300); pb = 1; tick(); I.car_a = 3; T(5, 0, 100, 3, 2); I.car_a = 2; pa = 1; T(1000, 0, 100, 4, 2);
    LOAD(0); UP(220, 0, 101, 4, 2); T(4770, 0, 320, 4, 2); T(10, 0, 200, 4, 2); T(9, 200, 200, 2, 2);
}
/* 무작위 입력에서도 늘 지켜져야 하는 것 (R12, R20, R28, R50~R54) */
static void random_solar(void) {
    static const int suns[] = {-1, 0, 40, 59, 60, 100, 119, 120, 200, 320, 500, 501};
    long one = 0, two_on = 0, ends = 0;
    int run60 = 0, used[2] = {0, 0}, on_age[2] = {0, 0};
    two(); I.sched_start_a_min = I.sched_start_b_min = 1380; I.sched_end_a_min = I.sched_end_b_min = 360;
    srand(11);
    for (long i = 0; i < 6000000; i++) {
        const ctrl_out_t p = O;
        const int calm = (i / 20000) % 2;  /* 오래 이어지는 구간도 있게 한다 */
        if (rand() % (calm ? 9000 : 700) == 0) SUN(suns[rand() % 12]);
        if (rand() % 6000 == 0) I.solar_on_a = !I.solar_on_a;
        if (rand() % 6000 == 0) I.solar_on_b = !I.solar_on_b;
        if (rand() % 9000 == 0) I.sched_on_a = rand() % 4 == 0;
        if (rand() % 9000 == 0) I.sched_on_b = rand() % 4 == 0;
        if (rand() % 5000 == 0) CLOCK(rand() % 2 ? 720 : 1400);
        if (rand() % 5000 == 0) I.car_a = rand() % 4;
        if (rand() % 5000 == 0) I.car_b = rand() % 4;
        if (I.car_a != 2 && rand() % 50 == 0) I.car_a = 2;
        if (I.car_b != 2 && rand() % 50 == 0) I.car_b = 2;
        if (rand() % (calm ? 9000 : 1500) == 0) LOAD(rand() % 3 ? rand() % 200 : rand() % 400);
        I.leak_a = rand() % 20000 == 0; I.leak_b = rand() % 20000 == 0; I.reset_btn = rand() % 100 == 0;
        pa = O.lamp_a == 1 && rand() % 30 == 0; pb = O.lamp_b == 1 && rand() % 30 == 0;
        if (!O.user_a && rand() % 30 == 0) pc = O.user_b == 1 ? 2 : 1;
        else if (!O.user_b && rand() % 30 == 0) pc = O.user_a == 2 ? 1 : 2;
        tick();
        const int sun = I.solar_spare_da < 0 || I.solar_spare_da > 500 ? 0 : I.solar_spare_da;
        const int spare = 400 - I.home_load_da;
        run60 = sun >= 60 ? run60 + 1 : 0;
        const int on[2] = {I.solar_on_a && !I.sched_on_a, I.solar_on_b && !I.sched_on_b};
        const int of[2] = {O.offer_a_da, O.offer_b_da}, pf[2] = {p.offer_a_da, p.offer_b_da};
        const int lamp[2] = {O.lamp_a, O.lamp_b}, so[2] = {I.sched_on_a, I.sched_on_b};
        CK(of[0] + of[1] <= (spare > 0 ? spare : 0));
        CK(!of[0] || !of[1] || of[0] == of[1]);
        if (on[0] && on[1] && of[0] && of[1]) CK(of[0] + of[1] <= (sun > 120 ? sun : 120));
        for (int k = 0; k < 2; k++) {
            if (lamp[k] != 2 && lamp[k] != 4) used[k] = 0;
            if (so[k] && I.clock_min == 720) CK(!of[k]);
            on_age[k] = on[k] ? on_age[k] + 1 : 0;
            if (on[k] && of[k]) {
                CK(of[k] <= (sun > 60 ? sun : 60));
                /* 순서나 합류를 기다리던 중에 켠 모드는 60초를 보지 않는다. 켠 뒤 모자란 적만 없으면 된다 */
                if (sun >= 60 && spare < 120 && !on[1 - k] && !so[1 - k]) CK(!of[1 - k] || !pf[k]);
                CK(pf[k] || run60 > 600 || run60 >= on_age[k]);
                if (sun < 60) used[k]++;
                one++; two_on += on[1 - k] && of[1 - k];
            }
            if (!on[k]) used[k] = 0;  /* 새 요청을 겉에서 알 수 없는 경우를 피해 느슨하게 */
            CK(used[k] <= 6000);
            ends += on[k] && pf[k] && !of[k];
        }
    }
    CK(one > 100000); CK(two_on > 10000); CK(ends > 50);
}

/* ---- 우선 충전 (requests/8.md, requirements.md 7절 K1~K32) ---- */
#define PR(a, b) CK(O.prio_a == (a) && O.prio_b == (b))
/* 우선 버튼을 새로 누른 주기부터 본다. 뗄 때는 OFF */
#define PA (I.prio_btn_a = 1)
#define PB (I.prio_btn_b = 1)
#define OFF (I.prio_btn_a = I.prio_btn_b = 0)
#define SA(n, a, b) expect2(n, a, b, 1, 0, __LINE__)
/* n주기 동안 A는 da, B는 db씩 바뀌며 둘 다 충전 중 (한쪽이 0이면 쉼) */
static void expect2(int n, int a, int b, int da, int db, int line) {
    for (int i = 0; i < n; i++) {
        tick(); checks++;
        if (O.offer_a_da != a + da * i || O.offer_b_da != b + db * i) {
            fails++; printf("FAIL line %d, cycle %d of %d: %d/%d\n", line, i, n, (int)O.offer_a_da, (int)O.offer_b_da);
            return;
        }
    }
}
/* A가 1씩 오르고 B는 그 절반 */
static void half_up(int n, int a, int line) {
    for (int i = 0; i < n; i++) expect(1, a + i, (a + i) / 2, 2, 2, 0, line);
}
static void golden(void) {  /* 고른 상태: 267 / 133, A 우선 */
    both(0); PA; half_up(66, 201, __LINE__); T(50, 267, 133, 2, 2); OFF; T(1, 267, 133, 2, 2); PR(1, 0);
}
static void prio_day(void) {  /* K13: 예약 대기에서 우선 */
    sched(720); T(3, 0, 0, 4, 0); PA; T(1, 320, 0, 2, 0); PR(1, 0); CK(O.lock_a); OFF; T(5, 320, 0, 2, 0);
}
static void prio_one(void) {  /* A와 B에 똑같이 돌린다 */
    golden();                                                                       /* K1 */
    both(0); I.cable_a_da = 100; T(300, 100, 100, 2, 2); PA;                        /* K2 */
    expect2(200, 100, 101, 0, 1, __LINE__); T(50, 100, 300, 2, 2);
    both(0); I.cable_b_da = 100; T(300, 100, 100, 2, 2); PA; half_up(99, 101, __LINE__); /* K3 */
    SA(101, 200, 100); T(50, 300, 100, 2, 2);
    golden(); I.temp_a_dc = 801; expect2(134, 133, 134, 0, 1, __LINE__);            /* K4 */
    T(66, 133, 267, 2, 2); I.temp_a_dc = 749; expect2(133, 134, 266, 1, -1, __LINE__); T(50, 267, 133, 2, 2);
    golden(); I.temp_b_dc = 801; T(1, 268, 66, 2, 2); SA(52, 269, 66); T(9, 320, 66, 2, 2); /* 다른 쪽이 뜨거움 */
    both(300); PA; UP(50, 51, 0, 2, 4); T(50, 100, 0, 2, 4);                        /* K5 */
    golden(); LOAD(340); T(9, 60, 0, 2, 4); LOAD(341); T(9, 0, 0, 4, 4); PR(1, 0);  /* K6 */
    golden(); PB; T(1, 67, 134, 2, 2); PR(0, 1);                                    /* K8 */
    for (int i = 1; i < 133; i++) T(1, (134 + i) / 2, 134 + i, 2, 2);
    T(50, 133, 267, 2, 2);
    golden(); PA; T(1, 134, 134, 2, 2); PR(0, 0); UP(66, 135, 135, 2, 2); T(50, 200, 200, 2, 2); /* K9 */
    golden(); I.car_a = 3; UP(187, 0, 134, 3, 2); PR(0, 0); T(9, 0, 320, 3, 2);     /* K10 */
    golden(); I.leak_a = 1; T(1, 0, 134, 4, 2); I.leak_a = 0; UP(186, 0, 135, 4, 2); PR(1, 0); /* K11 */
    T(414, 0, 320, 4, 2); T(10, 0, 133, 4, 2); T(50, 267, 133, 2, 2); PR(1, 0);
    two(); PA; T(5, 0, 0, 1, 1); PR(0, 0); OFF; I.car_a = 3; tick(); PA; tick(); PR(0, 0);  /* K12 */
    two(); PA; pa = 1; tick(); PR(0, 0); CK(O.relay_a);                             /* 시작과 함께 누르면 무시 */
    prio_day(); I.car_a = 3; T(5, 0, 0, 3, 0); PR(0, 0); CK(O.user_a == 1);         /* K15 */
    I.car_a = 2; T(5, 0, 0, 4, 0); CLOCK(1380); T(5, 320, 0, 2, 0);
    prio_day(); own_stop_s(); CK(O.lamp_a == 4); PR(0, 0); CLOCK(1380); T(5, 320, 0, 2, 0);  /* K16 */
    prio_day(); PA; T(1, 0, 0, 4, 0); PR(0, 0); CK(O.lock_a); CLOCK(1380); T(5, 320, 0, 2, 0); /* K17 */
    prio_day(); I.meas_a_da = 0; fix_a = 340; T(51, 320, 0, 2, 0); T(1, 0, 0, 4, 0); PR(0, 0);  /* 초과로 끝남 */
    prio_day(); I.car_a = 1; T(5, 0, 0, 4, 0); PR(0, 0); I.car_a = 2; T(5, 0, 0, 4, 0);
    prio_day(); LOAD(341); T(5, 0, 0, 4, 0); PR(1, 0); I.stop_btn_a = 1; T(1, 0, 0, 4, 0); PR(0, 0); /* 쉬다가 정지 */
    I.stop_btn_a = 0; LOAD(0); T(200, 0, 0, 4, 0); CLOCK(1380); T(5, 320, 0, 2, 0);
    prio_day(); LOAD(341); T(5, 0, 0, 4, 0); LOAD(0); T(100, 0, 0, 4, 0); T(5, 320, 0, 2, 0); PR(1, 0);
    prio_day(); CLOCK(-1); T(5, 320, 0, 2, 0);                                      /* 시각을 몰라도 */
    sched(1400); T(5, 320, 0, 2, 0); CLOCK(100); PA; T(5, 320, 0, 2, 0); CLOCK(360); T(50, 320, 0, 2, 0);  /* K18 */
    I.car_a = 3; T(1, 0, 0, 3, 0);
    sched_bare(720, 0); pc = 1; tick(); PA; T(5, 0, 0, 1, 0); PR(0, 0); CK(O.user_a == 1);  /* K19 */
    sched(720); tick(); PA; I.stop_btn_a = 1; T(5, 0, 0, 4, 0); PR(0, 0);           /* 정지가 눌려 있음 */
    sched(720); tick(); press_stop(); PA; T(5, 320, 0, 2, 0); PR(1, 0);             /* 건너뛰기로 한 뒤 */
    sched(720); tick(); I.cable_a_da = 50; PA; T(5, 0, 0, 4, 0); PR(0, 0);
    sched(720); tick(); I.car_a = 1; PA; T(700, 0, 0, 4, 0); PR(1, 0); I.car_a = 2; T(5, 320, 0, 2, 0);
    sun_two(40); I.car_b = 0; pa = 1; T(20, 0, 0, 4, 0); PA; T(50, 320, 0, 2, 0); PR(1, 0);  /* K20 */
    OFF; tick(); PA; T(6000, 60, 0, 2, 0); T(5, 0, 0, 4, 0);                        /* 풀면 다시 햇빛을 본다 */
    two(); I.solar_on_b = 1; SUN(100); T(700, 0, 0, 1, 1); pa = 1; tick(); pb = 1; T(10, 100, 0, 2, 4); /* K21 */
    T(9, 100, 100, 2, 2); PA; half_up(99, 101, __LINE__); SA(101, 200, 100); T(50, 300, 100, 2, 2);
    SUN(40); T(1, 301, 60, 2, 2); SA(19, 302, 60); T(5980, 320, 60, 2, 2); T(5, 320, 0, 2, 4);  /* 보탠 시간은 다른 쪽만 */
    RB(300); pb = 1; T(5, 0, 100, 1, 2); pa = 1; T(50, 0, 100, 4, 2); PA;           /* K22 */
    T(100, 0, 100, 4, 2); T(1, 0, 0, 4, 4); T(50, 100, 0, 2, 4); PR(1, 0);
    full_a(); pa = 1; T(1000, 0, 320, 4, 2); PA; T(4990, 0, 320, 4, 2); PR(1, 0);   /* K23 */
    T(10, 0, 133, 4, 2); T(50, 267, 133, 2, 2);
    full_a(); LOAD(250); T(5, 0, 150, 1, 2); pa = 1; PA; tick(); OFF; tick(); PA; T(5988, 0, 150, 4, 2); /* 순서가 되면 양보 */
    T(1, 0, 0, 4, 4); T(50, 150, 0, 2, 4);
    golden(); LOAD(220); T(50, 120, 60, 2, 2);
    golden(); LOAD(221); T(200, 179, 0, 2, 4);     /* K24, K25 */
    LOAD(0); UP(100, 180, 0, 2, 4); T(10, 267, 0, 2, 4); T(50, 267, 133, 2, 2);
    a_only(250, 150); pb = 1; T(5, 75, 0, 2, 4); PB; T(1, 0, 0, 4, 4); T(50, 0, 150, 4, 2);  /* K26 */
    both(250); I.cable_a_da = 80; T(9, 75, 75, 2, 2); PA; UP(5, 76, 0, 2, 4); T(200, 80, 0, 2, 4);  /* K27 */
    fone(); leak(1, 4); TF(600, 0, 0, 4, 0, 1, 0); T(100, 320, 0, 2, 0);            /* K29 */
    leak(1, 4); PA; TF(5, 0, 0, 4, 0, 1, 0); PR(0, 0); OFF; TF(595, 0, 0, 4, 0, 1, 0);  /* 고장 중에는 무시 */
    T(5, 320, 0, 2, 0); PA; T(5, 320, 0, 2, 0); PR(1, 0); OFF;
    I.leak_a = 1; T(1, 0, 0, 4, 0); FT(1, 1); PR(0, 0); I.leak_a = 0; T(150, 0, 0, 4, 0);
    press_reset(); T(5, 320, 0, 2, 0); PR(0, 0);
    prio_day(); for (int k = 0; k < 2; k++) { leak(1, 4); T(600, 0, 0, 4, 0); PR(1, 0); T(5, 320, 0, 2, 0); }  /* K30 */
    I.leak_a = 1; T(1, 0, 0, 4, 0); FT(1, 1); PR(0, 0); CK(!O.lock_a); I.leak_a = 0; T(5, 0, 0, 4, 0);
    press_reset(); T(50, 0, 0, 4, 0); FT(0, 0); CLOCK(1380); T(5, 320, 0, 2, 0);
    prio_day(); I.car_b = 2; pc = 2; tick(); pb = 1; T(3, 267, 0, 2, 4); PB; T(1, 0, 320, 4, 2); PR(0, 1);  /* K31 */
    golden(); I.car_b = 3; tick(); PB; tick(); PR(1, 0);                            /* 무시되는 누름으로는 옮기지 않음 */
    golden(); I.car_a = 0; tick(); PR(0, 0); I.car_a = 2; tick(); PR(0, 0);
    /* 예약 시간 밖의 차가 이미 충전 중인 차에 합류 (K14) */
    two(); I.sched_on_a = 1; I.sched_start_a_min = 1380; I.sched_end_a_min = 360; CLOCK(720); tick(); pa = 1; pb = 1;
    T(5, 0, 320, 4, 2); PA; T(10, 0, 133, 4, 2); T(50, 267, 133, 2, 2); PR(1, 0);
    /* 첫 주기부터 눌려 있던 버튼은 무시 */
    two(); pa = 1; tick(); PA; tick(); tick(); PR(1, 0); T(9, 320, 0, 2, 1);
}
static void prio_two(void) {  /* A가 먼저인 것이 있어 뒤집지 않는다 */
    golden(); LOAD(341); T(9, 0, 0, 4, 4); LOAD(0); T(100, 0, 0, 4, 4);             /* K7 */
    T(90, 320, 0, 2, 4); T(10, 267, 0, 2, 4); T(50, 267, 133, 2, 2);
    both_rest(); PB; T(5, 0, 0, 4, 4); PR(0, 1); LOAD(0); T(100, 0, 0, 4, 4);       /* K7-1 */
    T(90, 0, 320, 4, 2); T(10, 0, 267, 4, 2); T(50, 133, 267, 2, 2);
    both_rest(); PB; tick(); LOAD(221); T(100, 0, 0, 4, 4); T(500, 0, 179, 4, 2);   /* 18A 미만이면 우선 쪽만 */
    two(); I.car_a = I.car_b = 1; pa = pb = 1; T(10, 0, 0, 4, 4); PB; T(40, 0, 0, 4, 4); PR(0, 1);  /* K28 */
    I.car_a = I.car_b = 2; T(290, 320, 0, 2, 4); T(10, 133, 0, 2, 4); T(50, 133, 267, 2, 2);
    both(0); PA; PB; T(1, 201, 100, 2, 2); PR(1, 0);                                /* K32 */
}
/* 무작위 입력에서도 늘 지켜져야 하는 것 (R12, R20, R28, R50, R58~R61) */
static void random_prio(void) {
    static const int cables[] = {60, 100, 160, 320, 320, 320}, temps[] = {250, 250, 250, 760, 810, 910};
    long split = 0, alone = 0, day = 0, dark = 0, slow = 0;
    two(); I.sched_start_a_min = I.sched_start_b_min = 1380; I.sched_end_a_min = I.sched_end_b_min = 360;
    srand(23);
    for (long i = 0; i < 6000000; i++) {
        const ctrl_out_t p = O;
        const int pcab[2] = {I.cable_a_da, I.cable_b_da};
        if (rand() % 1500 == 0) SUN(rand() % 3 ? 100 + rand() % 300 : 40);
        if (rand() % 6000 == 0) I.solar_on_a = rand() % 3 == 0;
        if (rand() % 6000 == 0) I.solar_on_b = rand() % 3 == 0;
        if (rand() % 6000 == 0) I.sched_on_a = rand() % 3 == 0;
        if (rand() % 6000 == 0) I.sched_on_b = rand() % 3 == 0;
        if (rand() % 4000 == 0) CLOCK(rand() % 2 ? 720 : 1400);
        if (rand() % 3000 == 0) I.car_a = rand() % 4;
        if (rand() % 3000 == 0) I.car_b = rand() % 4;
        if (I.car_a != 2 && rand() % 50 == 0) I.car_a = 2;
        if (I.car_b != 2 && rand() % 50 == 0) I.car_b = 2;
        if (rand() % 900 == 0) LOAD(rand() % 3 ? rand() % 200 : rand() % 400);
        if (rand() % 3000 == 0) I.cable_a_da = cables[rand() % 6];
        if (rand() % 3000 == 0) I.cable_b_da = cables[rand() % 6];
        if (rand() % 2000 == 0) I.temp_a_dc = temps[rand() % 6];
        if (rand() % 2000 == 0) I.temp_b_dc = temps[rand() % 6];
        I.leak_a = rand() % 20000 == 0; I.leak_b = rand() % 20000 == 0; I.reset_btn = rand() % 100 == 0;
        I.prio_btn_a = rand() % 1000 == 0; I.prio_btn_b = rand() % 1000 == 0;
        I.stop_btn_a = rand() % 5000 == 0; I.stop_btn_b = rand() % 5000 == 0;
        pa = O.lamp_a == 1 && rand() % 30 == 0; pb = O.lamp_b == 1 && rand() % 30 == 0;
        if (!O.user_a && rand() % 30 == 0) pc = O.user_b == 1 ? 2 : 1;
        else if (!O.user_b && rand() % 30 == 0) pc = O.user_a == 2 ? 1 : 2;
        tick();
        const int spare = 400 - I.home_load_da, sun = I.solar_spare_da > 60 ? I.solar_spare_da : 60;
        const int of[2] = {O.offer_a_da, O.offer_b_da}, pf[2] = {p.offer_a_da, p.offer_b_da};
        const int pr[2] = {O.prio_a, O.prio_b}, cable[2] = {I.cable_a_da, I.cable_b_da};
        const int temp[2] = {I.temp_a_dc, I.temp_b_dc}, car[2] = {I.car_a, I.car_b};
        const int so[2] = {I.sched_on_a, I.sched_on_b}, sol[2] = {I.solar_on_a, I.solar_on_b};
        CK(of[0] + of[1] <= (spare > 0 ? spare : 0));
        for (int k = 0; k < 2; k++) {
            CK(!of[k] || (of[k] >= 15 && of[k] <= cable[k]));
            /* 1초에 1.0A. 케이블이 바뀐 때와, 우선 나눔이 끝나 뜨거운 쪽이 상대에 맞춘 때(4절 이어받는 값)는 예외 */
            if (!((p.prio_a || p.prio_b) && !pr[0] && !pr[1] && temp[k] >= 750))
                CK(!of[k] || !pf[k] || of[k] <= pf[k] + 1 || cable[k] != pcab[k] || cable[1 - k] != pcab[1 - k]);
            if (so[k] && I.clock_min == 720 && !pr[k]) CK(!of[k]);
            if (sol[k] && !so[k] && !pr[k]) CK(of[k] <= sun);
            day += pr[k] && so[k] && I.clock_min == 720 && of[k]; dark += pr[k] && sol[k] && of[k] > sun;
            if (car[k] == 3 || car[k] == 0) CK(!pr[k]);
            if (!pr[k]) continue;
            if (of[k] && of[1 - k]) {
                CK(spare >= 180); split++; slow += of[1 - k] < 60;
                /* 케이블이나 온도(뜨겁거나, 식어서 되돌리는 중)에 막힌 때만 두 배가 안 될 수 있다 */
                if (temp[k] < 750 && of[k] < cable[k] && of[k] < 2 * of[1 - k]) CK(of[k] == pf[k] + 1);
                if (temp[0] == 250 && temp[1] == 250 && pf[k] == of[k] && pf[1 - k] == of[1 - k] && of[k] < cable[k])
                    CK(of[k] >= 2 * of[1 - k] && of[0] + of[1] >= (cable[k] < spare ? cable[k] : spare) - 1);
            }
            alone += of[k] && !of[1 - k] && spare < 180;
        }
    }
    CK(split > 100000); CK(alone > 10000); CK(day > 10000); CK(dark > 10000); CK(slow > 100);
}

/* ---- 정전 뒤 이어서 하기 (requests/9.md, requirements.md 7절 H1~H31) ----
 * power(): 기본 조건의 입력만 정한다. 고칠 값을 고친 뒤 on()으로 전원을 넣는다. at은 지금까지 지난 주기 수이다. */
static void power(void) {
    I = (ctrl_in_t){0}; O = (ctrl_out_t){0}; fix_a = fix_b = -1; pa = pb = pc = 0;
    I.home_limit_da = 400; I.cable_a_da = I.cable_b_da = 320; I.car_a = 2;
    I.sched_start_a_min = I.sched_start_b_min = 1380; I.sched_end_a_min = I.sched_end_b_min = 360;
    I.temp_a_dc = I.temp_b_dc = 250;
    I.saved_ok = 1; I.outage_min = 60; I.saved_lamp_a = 2; I.saved_user_a = 1;
}
static void on(void) { ctrl_init(); }
static void power2(void) { power(); I.car_b = 2; I.saved_lamp_b = 2; I.saved_user_b = 2; }
static void power_s(int clock, int outage) { power(); I.sched_on_a = 1; CLOCK(clock); I.outage_min = outage; }
#define LK(l, u) CK(O.lock_a == (l) && O.user_a == (u))
#define FT(f, r) CK(O.fault_a == (f) && O.need_reset_a == (r))
static void reset_once(void) { I.reset_btn = 1; tick(); I.reset_btn = 0; }

static void power_one(void) {  /* A와 B에 똑같이 돌린다 */
    power(); on(); T(1, 0, 0, 4, 0); LK(1, 1); T(2999, 0, 0, 4, 0); LK(1, 1); T(50, 320, 0, 2, 0);       /* H1 */
    power(); I.outage_min = 0; on(); T(3000, 0, 0, 4, 0); T(5, 320, 0, 2, 0);
    power(); I.outage_min = 10000; on(); T(3000, 0, 0, 4, 0); T(5, 320, 0, 2, 0);
    power_s(300, 180); on(); T(3000, 0, 0, 4, 0); T(5, 320, 0, 2, 0); CLOCK(360); T(5, 320, 0, 2, 0);    /* H6 */
    CLOCK(539); T(5, 320, 0, 2, 0); CLOCK(540); T(5, 0, 0, 4, 0); LK(1, 1);
    CLOCK(1379); T(5, 0, 0, 4, 0); CLOCK(1380); T(5, 320, 0, 2, 0); CLOCK(359); T(5, 320, 0, 2, 0);
    CLOCK(360); T(5, 0, 0, 4, 0);                                                                         /* 다음 날에는 늦추지 않음 */
    power_s(420, 300); on(); T(3000, 0, 0, 4, 0); T(5, 320, 0, 2, 0); CLOCK(659); T(5, 320, 0, 2, 0);    /* H7 */
    CLOCK(660); T(5, 0, 0, 4, 0);
    power_s(0, 120); I.saved_lamp_a = 4; on(); T(1, 0, 0, 4, 0); LK(0, 1); T(2999, 0, 0, 4, 0);          /* H8 */
    T(5, 320, 0, 2, 0); LK(1, 1); CLOCK(360); T(5, 0, 0, 4, 0);
    power_s(1379, 30); I.saved_lamp_a = 4; on(); T(600, 0, 0, 4, 0); CLOCK(1380); T(2400, 0, 0, 4, 0); T(5, 320, 0, 2, 0); /* H9 */
    power_s(480, 10); on(); T(3500, 0, 0, 4, 0); LK(1, 1); CLOCK(1380); T(5, 320, 0, 2, 0);              /* H10 */
    power_s(-1, 180); on(); T(1200, 0, 0, 4, 0); CLOCK(302); T(1800, 0, 0, 4, 0); T(5, 320, 0, 2, 0);    /* H11 */
    CLOCK(539); T(5, 320, 0, 2, 0); CLOCK(-1); T(5, 0, 0, 4, 0); CLOCK(539); T(101, 320, 0, 2, 0); CLOCK(540); T(5, 0, 0, 4, 0);
    power_s(720, 60); I.saved_prio_a = 1; on(); T(3000, 0, 0, 4, 0); PR(1, 0); T(5, 320, 0, 2, 0);       /* H12 */
    CLOCK(1380); T(5, 320, 0, 2, 0); CLOCK(360); T(5, 320, 0, 2, 0); PR(1, 0);
    power(); LOAD(341); on(); T(8000, 0, 0, 4, 0); LOAD(0); T(100, 0, 0, 4, 0); T(5, 320, 0, 2, 0);      /* H13 */
    power(); I.solar_on_a = 1; SUN(40); on(); T(9000, 0, 0, 4, 0); SUN(100); T(600, 0, 0, 4, 0); T(5, 100, 0, 2, 0); /* H14 */
    power(); I.solar_on_a = 1; SUN(100); on(); T(3000, 0, 0, 4, 0); T(5, 100, 0, 2, 0);
    power(); I.solar_on_a = 1; CLOCK(720); on(); T(10, 0, 0, 4, 0); CLOCK(719); T(10, 0, 0, 4, 0);        /* 24시간이 지나도 유효 */
    CLOCK(720); T(10, 0, 0, 4, 0); LK(1, 1);
    power(); I.car_a = 0; on(); T(1, 0, 0, 0, 0); LK(0, 0); I.car_a = 2; T(4000, 0, 0, 1, 0); LK(0, 0);   /* H15 */
    /* 차를 뽑았다가 새로 꽂으면 5분을 기다리지 않음 */
    power(); on(); T(100, 0, 0, 4, 0); I.car_a = 0; tick(); I.car_a = 2; pc = 3; T(1, 0, 0, 1, 0); pa = 1; T(5, 320, 0, 2, 0);
    power(); on(); T(1000, 0, 0, 4, 0); press_stop(); LK(1, 1); T(4000, 0, 0, 1, 0); LK(1, 1);           /* H16 */
    pa = 1; T(5, 320, 0, 2, 0);
    power(); on(); T(1000, 0, 0, 4, 0); press_stop(); T(498, 0, 0, 1, 0); pa = 1; T(1500, 0, 0, 4, 0); T(5, 320, 0, 2, 0); /* H18-5 */
    power(); on(); T(1000, 0, 0, 4, 0); pa = 1; T(2000, 0, 0, 4, 0); LK(1, 1); T(5, 320, 0, 2, 0);       /* H17 */
    power(); on(); T(1000, 0, 0, 4, 0); pc = 1; T(1, 0, 0, 1, 0); LK(0, 1); CK(O.lamp_a == 1);           /* H18 */
    T(6000, 0, 0, 1, 0); LK(0, 1); T(1, 0, 0, 1, 0); LK(0, 0); pa = 1; T(5, 0, 0, 1, 0);
    power(); on(); T(1000, 0, 0, 4, 0); pc = 1; T(200, 0, 0, 1, 0); pa = 1; T(1, 0, 0, 4, 0); LK(1, 1);  /* H18-1 */
    T(1799, 0, 0, 4, 0); T(5, 320, 0, 2, 0);
    power(); on(); T(1000, 0, 0, 4, 0); pc = 1; T(2200, 0, 0, 1, 0); pa = 1; T(5, 320, 0, 2, 0);         /* H18-2 */
    power(); on(); T(1000, 0, 0, 4, 0); pc = 1; T(6000, 0, 0, 1, 0); pa = 1; T(5, 320, 0, 2, 0);         /* 정확히 10분째 */
    power(); on(); T(1000, 0, 0, 4, 0); pc = 1; T(3000, 0, 0, 1, 0); pc = 1; T(6000, 0, 0, 1, 0); LK(0, 1); pa = 1; T(5, 320, 0, 2, 0); /* 다시 댐 */
    power(); on(); T(1000, 0, 0, 4, 0); pc = 1; T(5, 0, 0, 1, 0); press_stop(); T(5, 0, 0, 1, 0); LK(0, 1); /* 정지는 되돌릴 수 없는 취소 */
    pa = 1; T(1, 0, 0, 4, 0); LK(0, 1); T(1987, 0, 0, 4, 0); T(5, 320, 0, 2, 0);
    power(); on(); T(1000, 0, 0, 4, 0); pc = pa = 1; T(1, 0, 0, 4, 0); LK(1, 1);                          /* 카드와 시작을 함께 */
    power_s(300, 180); on(); T(1000, 0, 0, 4, 0); pc = 1; T(200, 0, 0, 1, 0); LK(0, 1); pa = 1;          /* H18-3 */
    T(1800, 0, 0, 4, 0); T(5, 320, 0, 2, 0); CLOCK(539); T(5, 320, 0, 2, 0); CLOCK(540); T(5, 0, 0, 4, 0);
    power_s(300, 180); on(); T(1000, 0, 0, 4, 0); pc = 1; T(6002, 0, 0, 1, 0); CLOCK(400); T(5, 0, 0, 4, 0); LK(0, 1); /* 되돌리지 않으면 연장도 없어짐 */
    power_s(720, 60); I.saved_prio_a = 1; on(); T(1000, 0, 0, 4, 0); pc = 1; T(1, 0, 0, 4, 0); PR(0, 0); LK(0, 1); /* H18-4 */
    T(199, 0, 0, 4, 0); pa = 1; T(1, 0, 0, 4, 0); PR(1, 0); LK(1, 1); T(1799, 0, 0, 4, 0); T(5, 320, 0, 2, 0);
    /* 보류 중에 예약 시작 시각이 되어 충전이 시작되면 카드는 다시 멈추는 데 쓰이고, 시작 버튼은 충전을 건드리지 않음 */
    power_s(1370, 60); I.saved_prio_a = 1; on(); T(1000, 0, 0, 4, 0); pc = 1; T(1000, 0, 0, 4, 0); CLOCK(1380);
    T(1000, 0, 0, 4, 0); T(5, 320, 0, 2, 0); pa = 1; T(5, 320, 0, 2, 0); pc = 1; T(5, 0, 0, 1, 0); LK(0, 1);
    power(); I.saved_lamp_a = 4; I.saved_fault_a = 1; I.saved_need_reset_a = 1; on(); T(1, 0, 0, 4, 0); FT(1, 1); /* H19 */
    T(9999, 0, 0, 4, 0); FT(1, 1); reset_once(); FT(0, 0); CK(O.offer_a_da == 320); T(5, 320, 0, 2, 0);
    power(); I.saved_lamp_a = 4; I.saved_fault_a = 1; I.saved_need_reset_a = 1; I.saved_prio_a = 1; on(); T(1000, 0, 0, 4, 0); PR(0, 0); /* H20 */
    reset_once(); FT(0, 0); T(1999, 0, 0, 4, 0); T(5, 320, 0, 2, 0);
    power(); I.saved_lamp_a = 0; I.saved_user_a = 0; I.saved_fault_a = 2; I.saved_need_reset_a = 1; I.car_a = 0; on(); /* H21 */
    T(5000, 0, 0, 0, 0); FT(2, 1); LK(0, 0); reset_once(); FT(0, 0);
    power_s(1420, 120); I.saved_lamp_a = 4; I.saved_fault_a = 1; I.saved_need_reset_a = 1; on(); T(4000, 0, 0, 1, 0); FT(1, 1); LK(0, 1); /* H22 */
    reset_once(); FT(0, 0); T(50, 0, 0, 1, 0); pa = 1; T(5, 320, 0, 2, 0); CLOCK(360); T(5, 0, 0, 4, 0); CLOCK(1380); T(5, 320, 0, 2, 0);
    power_s(1430, 30); I.saved_lamp_a = 4; I.saved_fault_a = 1; I.saved_need_reset_a = 1; on(); T(4000, 0, 0, 4, 0); /* 시작 시각 뒤에 정전 */
    reset_once(); T(5, 320, 0, 2, 0); CLOCK(389); T(5, 320, 0, 2, 0); CLOCK(390); T(5, 0, 0, 4, 0);
    power(); I.outage_min = -1; I.saved_fault_a = 1; I.saved_need_reset_a = 1; on(); T(5, 0, 0, 1, 0); FT(1, 1); LK(0, 0);
    power(); I.saved_lamp_a = 4; I.saved_fault_a = 2; on(); T(600, 0, 0, 4, 0); FT(2, 0); T(1, 0, 0, 4, 0); FT(0, 0); /* H23 */
    T(2399, 0, 0, 4, 0); T(5, 320, 0, 2, 0);
    power(); I.saved_ok = 0; I.saved_need_reset_a = I.saved_fault_a = 1; on(); T(4000, 0, 0, 1, 0); LK(0, 0); FT(0, 0); /* H24 */
    for (int l = 0; l < 4; l++) if (l != 2) { power(); I.saved_lamp_a = l; on(); T(4000, 0, 0, 1, 0); LK(0, 0); }
    power(); I.saved_user_a = 51; on(); T(4000, 0, 0, 1, 0);
    power(); I.outage_min = 10001; on(); T(4000, 0, 0, 1, 0);
    power(); on(); T(1000, 0, 0, 4, 0); I.leak_a = 1; T(1, 0, 0, 4, 0); FT(1, 0); LK(0, 1); I.leak_a = 0;  /* H28 */
    T(600, 0, 0, 4, 0); FT(1, 0); T(1, 0, 0, 4, 0); FT(0, 0); LK(0, 1); T(1398, 0, 0, 4, 0); T(5, 320, 0, 2, 0); LK(1, 1);
    power(); I.saved_lamp_a = 4; on(); T(1, 0, 0, 4, 0); LK(0, 1); T(2999, 0, 0, 4, 0); LK(0, 1); T(5, 320, 0, 2, 0); LK(1, 1); /* H29 */
    power(); I.saved_lamp_a = 4; on(); T(100, 0, 0, 4, 0); I.car_a = 0; T(1, 0, 0, 0, 0); LK(0, 0);       /* H30 */
    power(); I.car_a = 3; on(); T(5, 0, 0, 3, 0); LK(1, 1); pc = 1; T(5, 0, 0, 3, 0); LK(0, 0);          /* H31 */
    /* 우선 버튼이나 예약 끄기로도 5분을 건너뛰지 않음 */
    power_s(720, 10); on(); T(100, 0, 0, 4, 0); PA; T(2900, 0, 0, 4, 0); PR(1, 0); T(5, 320, 0, 2, 0);
    power_s(720, 10); on(); T(100, 0, 0, 4, 0); I.sched_on_a = 0; T(2900, 0, 0, 4, 0); T(5, 320, 0, 2, 0);
    power_s(720, 10); on(); T(100, 0, 0, 4, 0); press_stop(); CLOCK(1380); T(4000, 0, 0, 1, 0);           /* 건너뛰기 */
    power(); I.cable_a_da = 50; on(); T(5, 0, 0, 1, 0); I.cable_a_da = 320; T(4000, 0, 0, 1, 0);
    /* 하루가 넘는 정전: 02:00~다다음 날 05:00 */
    power_s(300, 1440 + 180); on(); T(3000, 0, 0, 4, 0); CLOCK(539); T(5, 320, 0, 2, 0); CLOCK(540); T(5, 0, 0, 4, 0);
}

static void power_two(void) {  /* A가 먼저인 것이 있어 뒤집지 않는다 */
    power2(); on(); T(3000, 0, 0, 4, 4); CK(O.lock_a && O.lock_b); T(590, 320, 0, 2, 4); T(10, 200, 0, 2, 4); T(9, 200, 200, 2, 2); /* H2 */
    power2(); LOAD(300); on(); T(3000, 0, 0, 4, 4); T(590, 100, 0, 2, 4); T(10, 50, 0, 2, 4); T(9, 50, 50, 2, 2); /* H3 */
    power2(); I.saved_prio_b = 1; on(); T(1, 0, 0, 4, 4); PR(0, 1); T(2999, 0, 0, 4, 4); T(590, 0, 320, 4, 2);    /* H4 */
    T(10, 0, 267, 4, 2); T(9, 133, 267, 2, 2);
    power2(); I.saved_prio_a = I.saved_prio_b = 1; on(); T(5, 0, 0, 4, 4); PR(1, 0);
    power2(); I.saved_prio_b = 1; LOAD(300); on(); T(3000, 0, 0, 4, 4); T(900, 0, 100, 4, 2);                     /* 우선 양보 */
    power2(); I.car_a = 1; on(); T(3000, 0, 0, 4, 4); T(100, 0, 320, 4, 2); I.car_a = 2; T(490, 0, 320, 4, 2);    /* H5 */
    T(10, 0, 200, 4, 2); T(9, 200, 200, 2, 2);
    power2(); I.sched_on_a = I.sched_on_b = 1; I.sched_end_b_min = 300; CLOCK(120); I.outage_min = 30; on();      /* H25 */
    T(3000, 0, 0, 4, 4); T(590, 0, 320, 4, 2); T(10, 0, 200, 4, 2); T(9, 200, 200, 2, 2);
    power2(); I.sched_on_b = 1; CLOCK(120); I.outage_min = 30; on(); T(3000, 0, 0, 4, 4); T(590, 0, 320, 4, 2);   /* H26 */
    T(10, 0, 200, 4, 2); T(9, 200, 200, 2, 2);
    power2(); I.sched_on_a = I.sched_on_b = 1; CLOCK(120); on(); T(3000, 0, 0, 4, 4); T(5, 320, 0, 2, 4);         /* 끝 시각이 같으면 A */
    power2(); I.sched_on_a = 1; I.saved_lamp_a = 4; CLOCK(720); I.outage_min = 10; on(); T(3000, 0, 0, 4, 4); T(700, 0, 320, 4, 2); /* H27 */
    power2(); I.saved_user_b = 1; on(); T(3000, 0, 0, 4, 1); CK(O.user_b == 0); T(900, 320, 0, 2, 1);             /* 같은 카드 */
    /* 되살리지 않은 쪽에 사람이 거는 충전은 기다리지 않음 */
    power2(); I.saved_lamp_b = 1; on(); T(10, 0, 0, 4, 1); pc = 2; tick(); pb = 1; T(2989, 0, 320, 4, 2); T(10, 0, 200, 4, 2); T(9, 200, 200, 2, 2);
    /* 먼저 시작한 쪽이 끝나도 1분은 지킴 */
    power2(); on(); T(3000, 0, 0, 4, 4); T(100, 320, 0, 2, 4); I.car_a = 3; T(500, 0, 0, 3, 4); T(5, 0, 320, 3, 2);
    /* 보류 중에 다른 쪽이 먼저 시작했으면 되돌린 뒤 1분을 지킴 */
    power2(); on(); T(2000, 0, 0, 4, 4); pc = 1; T(1000, 0, 0, 1, 4); T(200, 0, 320, 1, 2); pa = 1; T(390, 0, 320, 4, 2);
    T(10, 0, 200, 4, 2); T(9, 200, 200, 2, 2);
    /* 보류 중인 카드를 다시 대도 다른 커넥터로 옮기지 않음 */
    power(); I.car_b = 2; on(); T(100, 0, 0, 4, 1); pc = 1; T(5, 0, 0, 1, 1); pc = 1; T(5, 0, 0, 1, 1); CK(O.user_a == 1 && O.user_b == 0);
    /* 둘 다 태양광 모드이고 햇빛은 한 대 몫 */
    power2(); I.solar_on_a = I.solar_on_b = 1; SUN(100); on(); T(3000, 0, 0, 4, 4); T(900, 100, 0, 2, 4);
}

/* 정전이 되풀이되는 무작위 시험. 시계는 실제로 흐르고, 정전 직전의 출력을 saved_로 넣는다. */
static void random_power(void) {
    long revived = 0, on_time = 0, extended = 0, gaps = 0;
    srand(29);
    for (int trial = 0; trial < 900; trial++) {
        const int events = trial % 3;  /* 0이면 아무 일도 없음: 10분 안에 충전 중이어야 한다 (R68) */
        power2();
        int clock0 = rand() % 1440;
        I.sched_on_a = rand() % 2; I.sched_on_b = rand() % 2; I.sched_end_b_min = 300 + rand() % 200;
        for (int cut = 0; cut < 3; cut++) {
            const int out = rand() % 3 ? rand() % 300 : rand() % 3000;
            if (cut) {
                I.saved_lamp_a = O.lamp_a; I.saved_user_a = O.user_a; I.saved_prio_a = O.prio_a; I.saved_fault_a = O.fault_a; I.saved_need_reset_a = O.need_reset_a;
                I.saved_lamp_b = O.lamp_b; I.saved_user_b = O.user_b; I.saved_prio_b = O.prio_b; I.saved_fault_b = O.fault_b; I.saved_need_reset_b = O.need_reset_b;
            } else { I.saved_prio_a = rand() % 4 == 0; I.saved_prio_b = rand() % 4 == 0; }
            I.outage_min = out;
            const int lost = clock0; clock0 = (clock0 + out) % 1440;
            const int son[2] = {I.sched_on_a, I.sched_on_b}, end[2] = {I.sched_end_a_min, I.sched_end_b_min};
            const int slamp[2] = {I.saved_lamp_a, I.saved_lamp_b}, suser[2] = {I.saved_user_a, I.saved_user_b};
            int until[2], first[2] = {-1, -1}, fresh[2] = {0, 0}, len = 3000 + rand() % 9000;
            for (int k = 0; k < 2; k++) {
                const int in = lost >= 1380 || lost < end[k];
                until[k] = in ? (end[k] - lost + 1440) % 1440 : 0;  /* 전기가 들어온 때부터 늦춘 끝까지, 분 */
                revived += slamp[k] == 2;
            }
            O = (ctrl_out_t){0}; pa = pb = pc = 0; on();
            for (int i = 0; i < len; i++) {
                CLOCK((clock0 + i / 600) % 1440);
                if (events) {
                    if (rand() % 400 == 0) pa = 1;
                    if (rand() % 400 == 0) pb = 1;
                    if (rand() % 900 == 0) pc = 1 + rand() % 3;
                    I.stop_btn_a = rand() % 2500 == 0; I.stop_btn_b = rand() % 2500 == 0;
                    I.prio_btn_a = rand() % 2000 == 0; I.prio_btn_b = rand() % 2000 == 0; I.reset_btn = rand() % 1000 == 0;
                    I.leak_a = rand() % 5000 == 0; I.leak_b = rand() % 5000 == 0;
                    if (rand() % 6000 == 0) I.car_a = rand() % 4; else if (rand() % 300 == 0) I.car_a = 2;
                    if (rand() % 6000 == 0) I.car_b = rand() % 4; else if (rand() % 300 == 0) I.car_b = 2;
                    if (rand() % 2000 == 0) LOAD(rand() % 400);
                } else { I.car_a = I.car_b = 2; LOAD(0); I.leak_a = I.leak_b = 0; I.stop_btn_a = I.stop_btn_b = I.prio_btn_a = I.prio_btn_b = I.reset_btn = 0; }
                tick();
                const int rel[2] = {O.relay_a, O.relay_b}, pr[2] = {O.prio_a, O.prio_b}, car[2] = {I.car_a, I.car_b};
                CK(O.offer_a_da + O.offer_b_da <= (I.home_load_da < 400 ? 400 - I.home_load_da : 0));
                for (int k = 0; k < 2; k++) {
                    const int back = (slamp[k] == 2 || slamp[k] == 4) && !(k && suser[0] == suser[1]);
                    if (car[k] == 0 || car[k] == 3) fresh[k] = 1;  /* 그 뒤로는 사람이 새로 거는 충전 */
                    if (!rel[k]) continue;
                    CK(i >= 3000 || !back || fresh[k]);
                    if (first[k] < 0) {
                        first[k] = i;
                        if (!events && first[1 - k] >= 0) { CK(i - first[1 - k] >= 600 || i - first[1 - k] == 0 || !back || son[k]); gaps++; }
                    }
                    if (son[k] && !pr[k]) {  /* 예약 시간이거나 늦춘 시간 안 (R28, R65) */
                        const int in = I.clock_min >= 1380 || I.clock_min < end[k];
                        CK(in || i / 600 < until[k] || O.service_on); extended += !in;
                    }
                }
                if (!events && i == 6000) for (int k = 0; k < 2; k++) {
                    const int open = !son[k] || pr[k] || I.clock_min >= 1380 || I.clock_min < end[k];
                    if (slamp[k] == 2 && suser[k] && open) { CK(rel[k]); on_time++; }
                }
            }
            clock0 = (clock0 + len / 600) % 1440;
        }
    }
    CK(revived > 1000); CK(on_time > 200); CK(extended > 10000); CK(gaps > 100);
}

/* ---- 정비 모드 (requests/10.md, requirements.md 7절 I1~I36) ----
 * svc(b): 열쇠를 돌렸고 A는 인증 없는 "꽂힘". b이면 B가 카드 2로 충전 중 */
#define KEY(x) (I.service_key = (x))
#define ON(a, b) CK(O.test_on_a == (a) && O.test_on_b == (b))
#define TA (I.test_btn_a = 1)
#define TB (I.test_btn_b = 1)
/* 새로 누른 시험 버튼은 한 주기 뒤에 뗀다 */
#define S(n, a, b, la, lb) do { T(1, a, b, la, lb); I.test_btn_a = I.test_btn_b = 0; if ((n) > 1) T((n) - 1, a, b, la, lb); } while (0)
static void svc(int load, int b) {
    bare(); I.car_b = 0; tick(); LOAD(load);
    if (b) { I.car_b = 2; pb = 0; I.car_a = 0; tick(); pc = 2; tick(); pb = 1; tick(); I.car_a = 2; tick(); CK(O.user_b == 2 && O.user_a == 0 && O.relay_b); }
    KEY(1); tick(); CK(O.service_on && !O.test_on_a && O.lamp_a == 1);
}
static void svc_s(int clock, int card) {  /* A의 예약 23:00~06:00. card이면 걸어 둔 "예약 대기" */
    bare(); I.car_b = 0; I.sched_on_a = 1; I.sched_start_a_min = 1380; I.sched_end_a_min = 360; CLOCK(clock); tick();
    if (card) { pc = 1; tick(); pa = 1; tick(); }
    KEY(1); T(1, 0, 0, card ? 4 : 1, 0);
}
static void power_m(void) { power(); I.saved_user_a = 0; }

static void service_one(void) {  /* A와 B에 똑같이 돌린다 */
    auto_key = 0;
    svc(0, 0); TA; S(1200, 60, 0, 4, 0); ON(1, 0); LK(1, 0); T(5, 0, 0, 1, 0); ON(0, 0); LK(0, 0);        /* I1 */
    svc(0, 0); TA; T(1200, 60, 0, 4, 0); T(50, 0, 0, 1, 0);                                               /* 계속 눌러도 한 번 */
    svc(0, 0); KEY(0); TA; T(5, 0, 0, 1, 0); CK(!O.service_on); KEY(1); T(50, 0, 0, 1, 0);                 /* I2 */
    svc(0, 1); T(5, 0, 320, 1, 2); TA; S(1200, 60, 320, 4, 2); T(5, 0, 320, 1, 2);                        /* I3 */
    for (int prio = 0; prio < 2; prio++) {
        svc(200, 1); if (prio) { I.prio_btn_b = 1; tick(); I.prio_btn_b = 0; CK(O.prio_b); }
        T(5, 0, 200, 1, 2); TA; S(1200, 60, 140, 4, 2); UP(60, 0, 141, 1, 2); T(9, 0, 200, 1, 2);          /* I4, I5 */
    }
    svc(200, 1); fix_b = 200; TA; S(52, 60, 140, 4, 2); T(1148, 60, 0, 4, 1); T(5, 0, 0, 1, 1); CK(O.lock_b); /* I6 */
    svc(300, 1); for (int k = 0; k < 4; k++) {                                                             /* I7. 되풀이해도 긴 쉼이 아님 */
        T(5, 0, 100, 1, 2); TA; S(1200, 60, 0, 4, 4); CK(O.lock_b); T(100, 0, 0, 1, 4); T(5, 0, 100, 1, 2);
    }
    svc(280, 1); TA; S(1200, 60, 60, 4, 2); svc(281, 1); TA; S(1200, 60, 0, 4, 4);                        /* I7-1 */
    svc(200, 1); TA; S(500, 60, 140, 4, 2); LOAD(300); T(200, 60, 0, 4, 4); LOAD(200); T(100, 60, 0, 4, 4); T(9, 60, 140, 4, 2); /* I8 */
    svc(340, 0); TA; S(500, 60, 0, 4, 0); LOAD(341); T(5, 0, 0, 1, 0); LOAD(0); T(200, 0, 0, 1, 0);       /* I9 */
    svc(341, 0); TA; S(5, 0, 0, 1, 0);
    svc(0, 0); TA; S(500, 60, 0, 4, 0); I.stop_btn_a = 1; T(5, 0, 0, 1, 0); I.stop_btn_a = 0; T(50, 0, 0, 1, 0); /* I10 */
    TA; S(1200, 60, 0, 4, 0); T(5, 0, 0, 1, 0);
    svc(0, 0); I.stop_btn_a = 1; TA; T(5, 0, 0, 1, 0); I.stop_btn_a = 0; T(5, 0, 0, 1, 0);
    svc(0, 0); TA; S(500, 60, 0, 4, 0); I.leak_a = 1; T(1, 0, 0, 1, 0); FT(1, 0); LK(0, 0); I.leak_a = 0;
    T(5, 0, 0, 1, 0); TA; S(595, 0, 0, 1, 0); FT(1, 0); T(1, 0, 0, 1, 0); FT(0, 0); T(5, 0, 0, 1, 0); TA; S(9, 60, 0, 4, 0);
    I.temp_a_dc = 900; T(5, 60, 0, 4, 0); I.temp_a_dc = 901; T(1, 0, 0, 1, 0); FT(2, 0);
    svc(0, 1); TA; S(500, 60, 320, 4, 2); KEY(0); T(5, 0, 320, 1, 2); CK(!O.service_on); KEY(1); T(9, 0, 320, 1, 2); /* I11 */
    svc(0, 0); I.car_a = 0; tick(); TA; S(1200, 60, 0, 0, 0); T(5, 0, 0, 0, 0);                            /* I12 */
    svc(0, 0); TA; S(500, 60, 0, 4, 0); I.car_a = 0; T(700, 60, 0, 0, 0); LK(0, 0); T(5, 0, 0, 0, 0);     /* I13 */
    svc(0, 0); I.car_a = 3; tick(); TA; S(500, 60, 0, 3, 0); LK(1, 0); I.car_a = 2; T(700, 60, 0, 4, 0); T(5, 0, 0, 1, 0);
    svc(0, 0); I.cable_a_da = 0; TA; S(1200, 60, 0, 4, 0); T(5, 0, 0, 1, 0);                               /* I14 */
    svc(0, 0); fix_a = 200; TA; S(1200, 60, 0, 4, 0); T(5, 0, 0, 1, 0);
    svc(0, 1); TA; S(100, 60, 320, 4, 2); LOAD(-1); T(600, 60, 320, 4, 2); T(500, 60, 0, 4, 4); T(5, 0, 0, 1, 4); /* I15 */
    TA; S(1200, 60, 0, 4, 4); T(5, 0, 0, 1, 4);                                                            /* 센서 이상에서 시작 */
    svc_s(720, 1); TA; S(50, 0, 0, 4, 0);                                                                  /* I16 */
    svc_s(1379, 0); TA; S(100, 60, 0, 4, 0); pc = 1; T(400, 60, 0, 4, 0); LK(1, 1); CLOCK(1380);          /* I17 */
    T(700, 60, 0, 4, 0); T(5, 320, 0, 2, 0); LK(1, 1);
    svc_s(1379, 0); TA; S(100, 60, 0, 4, 0); pc = 1; T(400, 60, 0, 4, 0); CLOCK(1380); T(100, 60, 0, 4, 0); /* 시험의 정지는 예약을 취소하지 않음 */
    I.stop_btn_a = 1; T(5, 320, 0, 2, 0); I.stop_btn_a = 0; T(5, 320, 0, 2, 0);
    svc_s(1379, 0); TA; S(9, 60, 0, 4, 0); pc = 1; T(9, 60, 0, 4, 0); CLOCK(1380); T(9, 60, 0, 4, 0); pc = 1; T(9, 60, 0, 4, 0); /* 시험 중 본인의 카드 */
    CK(O.lock_a); T(1164, 60, 0, 4, 0); T(50, 0, 0, 1, 0); LK(0, 1);
    svc(0, 0); TA; S(100, 60, 0, 4, 0); pa = 1; T(100, 60, 0, 4, 0); CK(O.card_msg == 0); T(1000, 60, 0, 4, 0); T(9, 0, 0, 1, 0); /* 시작은 무시 */
    svc(0, 0); I.car_b = 0; TA; S(100, 60, 0, 4, 0); TB; S(1100, 60, 0, 4, 0); ON(1, 0); T(5, 0, 0, 1, 0); /* I20 */
    svc(0, 0); TA; S(100, 60, 0, 4, 0); pc = 1; T(100, 60, 0, 4, 0); LK(1, 1); pa = 1; T(1000, 60, 0, 4, 0); T(5, 0, 0, 1, 0); LK(0, 1); /* I21 */
    pa = 1; T(5, 320, 0, 2, 0);
    f6(); T(4999, 0, 0, 4, 0); I.reset_btn = 1; T(500, 0, 0, 4, 0); FT(1, 1); KEY(1); T(50, 0, 0, 4, 0); FT(1, 1); /* I22 */
    TA; S(5, 0, 0, 4, 0); I.reset_btn = 0; tick(); I.reset_btn = 1; T(1, 320, 0, 2, 0); FT(0, 0);
    svc(0, 0); pa = 1; T(500, 320, 0, 2, 0); LK(1, 0); ON(0, 0); KEY(0); pa = 1; T(1, 0, 0, 1, 0); LK(0, 0); CK(O.card_msg == 0); T(50, 0, 0, 1, 0); /* I23 */
    pa = 1; T(1, 0, 0, 1, 0); CK(O.card_msg == 2);
    svc(0, 0); pa = 1; T(500, 320, 0, 2, 0); I.stop_btn_a = 1; T(1, 0, 0, 1, 0); LK(0, 0); I.stop_btn_a = 0; T(50, 0, 0, 1, 0); /* I24 */
    svc(0, 0); pa = 1; T(500, 320, 0, 2, 0); I.car_a = 3; T(5, 0, 0, 3, 0); LK(0, 0);
    svc(0, 0); pa = 1; T(500, 320, 0, 2, 0); I.leak_a = 1; T(1, 0, 0, 4, 0); LK(0, 0); I.leak_a = 0; T(600, 0, 0, 4, 0); T(5, 320, 0, 2, 0); LK(1, 0);
    I.leak_a = 1; T(5, 0, 0, 4, 0); I.stop_btn_a = 1; T(5, 0, 0, 1, 0);                                    /* 고장 중에도 정지 */
    svc(0, 0); pa = 1; T(50, 320, 0, 2, 0); LOAD(341); T(50, 0, 0, 4, 0); LK(1, 0); pa = 1; T(5, 0, 0, 1, 0); LK(0, 0); /* R19 */
    svc_s(720, 1); pa = 1; T(500, 320, 0, 2, 0); LK(1, 1); KEY(0); T(5, 0, 0, 4, 0); LK(1, 1);           /* I25 */
    CLOCK(1380); T(5, 320, 0, 2, 0);
    svc_s(720, 1); pa = 1; T(50, 320, 0, 2, 0); pc = 1; T(50, 0, 0, 4, 0); LK(0, 1); next_night();        /* 본인의 카드로 멈춤 */
    svc_s(720, 0); pa = 1; T(50, 320, 0, 2, 0); LK(1, 0); KEY(0); T(5, 0, 0, 1, 0); LK(0, 0);
    svc_s(720, 0); pa = 1; I.solar_on_a = 1; SUN(100); T(600, 0, 0, 4, 0); T(5, 100, 0, 2, 0); SUN(40); T(1, 60, 0, 2, 0);    /* 시간 밖이면 태양광을 따름 */
    fone(); KEY(1); I.stop_btn_a = 1; T(50, 320, 0, 2, 0);                                                 /* I26 */
    svc(0, 0); pa = 1; T(100, 320, 0, 2, 0); pc = 5; T(50, 320, 0, 2, 0); LK(1, 0); I.car_b = 2; T(5, 320, 0, 2, 1); USERS(0, 5); /* I27 */
    svc(0, 0); pa = 1; T(100, 320, 0, 2, 0); TA; S(100, 320, 0, 2, 0); TB; S(1200, 320, 60, 2, 0); T(5, 320, 0, 2, 0); /* I28 */
    svc_s(1379, 0); CLOCK(1380); T(50, 0, 0, 1, 0);                                                        /* I29 */
    pa = 1; T(50, 320, 0, 2, 0); I.stop_btn_a = 1; T(1, 0, 0, 1, 0); I.stop_btn_a = 0; pc = 1; T(5, 320, 0, 2, 0); /* 예약 마침 표시를 켜지 않음 */
    power_m(); on(); T(3000, 0, 0, 4, 0); LK(1, 0); T(5, 320, 0, 2, 0); KEY(1); T(5, 320, 0, 2, 0); KEY(0); T(50, 320, 0, 2, 0); /* I30 */
    I.stop_btn_a = 1; T(5, 0, 0, 1, 0); LK(0, 0); I.stop_btn_a = 0; pa = 1; T(5, 0, 0, 1, 0);
    power_m(); I.sched_on_a = 1; CLOCK(720); on(); T(3000, 0, 0, 4, 0); T(50, 320, 0, 2, 0); CLOCK(1380); T(5, 320, 0, 2, 0); CLOCK(360); T(5, 320, 0, 2, 0); /* I31 */
    power_m(); on(); T(1000, 0, 0, 4, 0); press_stop(); LK(0, 0); T(4000, 0, 0, 1, 0);                    /* I33 */
    power_m(); I.car_a = 0; on(); T(5, 0, 0, 0, 0); LK(0, 0); I.car_a = 2; T(4000, 0, 0, 1, 0);           /* I34 */
    power_m(); I.saved_lamp_a = 4; on(); T(4000, 0, 0, 1, 0);                                              /* I35 */
    power_m(); I.saved_fault_a = 1; on(); T(4000, 0, 0, 1, 0);
    power_s(720, 10); KEY(1); on(); T(3000, 0, 0, 4, 0); T(50, 320, 0, 2, 0); KEY(0); T(5, 0, 0, 4, 0); LK(1, 1); /* I36 */
    power_s(720, 10); on(); T(4000, 0, 0, 4, 0); CLOCK(1380); T(5, 320, 0, 2, 0);
    power_s(-1, 10); KEY(1); on(); T(500, 0, 0, 4, 0); pc = 1; T(100, 0, 0, 4, 0); CLOCK(721); T(500, 0, 0, 4, 0); LK(0, 1); /* 카드로 멈춘 것을 되살리지 않음 */
    pa = 1; T(1900, 0, 0, 4, 0); T(5, 320, 0, 2, 0);
    auto_key = 1;
}
static void service_two(void) {
    auto_key = 0;
    for (int load = 0; load <= 300; load += 300) {                                                        /* I18, I19 */
        svc(load, 0); I.car_a = 0; tick(); I.car_b = 2; tick(); pc = 2; T(1, 0, 0, 0, 1); I.car_a = 2; tick(); USERS(0, 2);
        TA; S(100, 60, 0, 4, 1); pb = 1;
        if (load) { T(1100, 60, 0, 4, 4); T(100, 0, 0, 1, 4); T(5, 0, 100, 1, 2); }
        else { T(1100, 60, 320, 4, 2); T(5, 0, 320, 1, 2); }
    }
    svc(0, 0); TA; TB; S(1200, 60, 0, 4, 0); T(5, 0, 0, 1, 0);                                             /* 함께 누르면 A */
    svc(0, 0); I.stop_btn_a = 1; TA; TB; S(1200, 0, 60, 1, 0);
    power_m(); I.car_b = 2; I.saved_lamp_b = 2; on(); T(3000, 0, 0, 4, 4); CK(O.lock_a && O.lock_b);     /* I32 */
    T(590, 320, 0, 2, 4); T(10, 200, 0, 2, 4); T(9, 200, 200, 2, 2);
    auto_key = 1;
}
/* 무작위: 시험은 정지, 고장, 여유, 열쇠 말고는 2분을 채우고, 합은 여유를 넘지 않고, 카드와 예약 없이는 충전하지 않는다 */
static void random_service(void) {
    auto_key = 0;
    int full = 0, started = 0, cardless = 0, squeezed = 0;
    for (int seed = 0; seed < 60; seed++) {
        srand(9000 + seed); bare();
        I.sched_start_a_min = I.sched_start_b_min = 1380; I.sched_end_a_min = I.sched_end_b_min = 360;
        int left[2] = {0, 0}, pt[2] = {0, 0}, pk = 0;
        for (int i = 0; i < 100000; i++) {
            const ctrl_out_t p = O;
            I.clock_min = 1300 + i / 600 < 1440 ? 1300 + i / 600 : 1300 + i / 600 - 1440;
            if (rand() % (I.service_key ? 4000 : 2000) == 0) I.service_key = !I.service_key;
            if (rand() % 1500 == 0) LOAD(rand() % 3 ? rand() % 250 : rand() % 400);
            if (rand() % 5000 == 0) I.solar_on_a = rand() % 2;
            if (rand() % 5000 == 0) I.solar_on_b = rand() % 2;
            if (rand() % 1000 == 0) SUN(rand() % 300);
            if (rand() % 20000 == 0) I.sched_on_a = !I.sched_on_a;
            if (rand() % 20000 == 0) I.sched_on_b = !I.sched_on_b;
            if (rand() % 3000 == 0) I.car_a = rand() % 4; else if (rand() % 500 == 0) I.car_a = 2;
            if (rand() % 3000 == 0) I.car_b = rand() % 4; else if (rand() % 500 == 0) I.car_b = 2;
            I.leak_a = rand() % 8000 == 0; I.leak_b = rand() % 8000 == 0; I.reset_btn = rand() % 500 == 0;
            I.stop_btn_a = I.stop_btn_a ? rand() % 5 != 0 : rand() % 2000 == 0;
            I.stop_btn_b = I.stop_btn_b ? rand() % 5 != 0 : rand() % 2000 == 0;
            I.test_btn_a = rand() % 300 == 0; I.test_btn_b = rand() % 300 == 0;
            I.prio_btn_a = rand() % 2000 == 0; I.prio_btn_b = rand() % 2000 == 0;
            pa = rand() % 700 == 0; pb = rand() % 700 == 0; pc = rand() % 900 ? 0 : 1 + rand() % 3;
            tick();
            const int spare = 400 - I.home_load_da;
            const int t0[2] = {p.test_on_a, p.test_on_b}, t1[2] = {O.test_on_a, O.test_on_b}, r0[2] = {p.relay_a, p.relay_b}, r1[2] = {O.relay_a, O.relay_b};
            const int stop[2] = {I.stop_btn_a, I.stop_btn_b}, flt[2] = {O.fault_a, O.fault_b}, btn[2] = {I.test_btn_a, I.test_btn_b};
            const int user[2] = {O.user_a, O.user_b}, on_[2] = {I.sched_on_a, I.sched_on_b}, prio[2] = {O.prio_a, O.prio_b}, lp[2] = {p.lamp_a, p.lamp_b};
            const int need[2] = {p.need_reset_a, p.need_reset_b}, need1[2] = {O.need_reset_a, O.need_reset_b}, car[2] = {I.car_a, I.car_b}, of[2] = {O.offer_a_da, O.offer_b_da};
            const int cable[2] = {I.cable_a_da, I.cable_b_da};
            const int window = I.clock_min >= 1380 || I.clock_min < 360;
            CK(O.offer_a_da + O.offer_b_da <= (spare > 0 ? spare : 0));
            for (int k = 0; k < 2; k++) {
                const int ok = I.service_key && !stop[k] && !flt[k] && spare >= 60;
                if (t0[k]) {
                    const int go = ok && --left[k] > 0;
                    CK(t1[k] == go); full += !go && ok;
                } else if (t1[k]) { CK(ok && btn[k] && !pt[k] && (lp[k] != 2 || I.card_id || car[k] != 2 || !pk)); left[k] = 1200; started++; }
                else CK(!(ok && btn[k] && !pt[k] && lp[k] <= 1 && car[k] == 0 && !t1[1 - k]));  /* 빈 커넥터에서는 꼭 시작 */
                if (t1[k]) continue;
                if (r1[k]) {
                    CK(car[k] == 2 && of[k] <= cable[k]);
                    CK(user[k] || I.service_key); CK(!on_[k] || window || prio[k] || I.service_key);
                    cardless += !user[k];
                    if (t1[1 - k]) CK(spare >= 120 && of[k] <= spare - 60);
                }
                /* 여유가 12A 이상이면 시험을 시작했다고 옆 차가 끊기지 않음 */
                if (t1[1 - k] && !t0[1 - k] && r0[k] && !t0[k] && car[k] == 2 && !stop[k] && !flt[k] && !I.card_id && (I.service_key == pk)) {
                    if (spare >= 120 && !on_[k] && !(k ? I.solar_on_b : I.solar_on_a)) CK(r1[k]);
                    squeezed++;
                }
                CK(!(need[k] && !need1[k]) || (I.reset_btn && I.service_key));
            }
            pt[0] = I.test_btn_a; pt[1] = I.test_btn_b; pk = I.service_key;
        }
    }
    printf("service: %d started, %d full, %d cardless, %d squeezed\n", started, full, cardless, squeezed);
    CK(full > 200); CK(started > 1000); CK(cardless > 10000); CK(squeezed > 100);
    auto_key = 1;
}

/* 인자가 없으면 모두, 0~13이면 그 묶음만 돌린다. 묶음은 서로 독립이라 함께 돌려도 된다. */
int main(int argc, char **argv) {
    const int part = argc > 1 ? atoi(argv[1]) : -1;
#define PART(n) (part < 0 || part == (n))
    if (part > 13) { printf("no such part\n"); return 2; }
    for (mirror = 0; mirror < 2; mirror++) if (PART(mirror)) {
        table6(); current(); over(); waiting(); buttons();
        table6_home(); resume(); sensor(); long_rest(); ramp(); cancel_rest(); random_invariants();
        schedule_one(); schedule_reports(); cards_one();
        faults(); faults_sched(); heat(); solar_one(); solar_report1(); solar_report2();
    }
    mirror = 0;
    for (prelock = 0; prelock < 2; prelock++) if (PART(2 + prelock)) {
        sharing(); joining(); ordering(); two_rest_history(); overuse_two(); refill(); random_two();
    }
    prelock = 0;
    if (PART(4)) { schedule_two(); random_sched(); }
    if (PART(5)) { cards_two(); cards_sched(); cards_corner(); random_cards(); }
    if (PART(6)) random_faults();
    if (PART(7)) { solar_two(); random_solar(); }
    for (mirror = 0; mirror < 2; mirror++) if (PART(8)) prio_one();
    mirror = 0;
    if (PART(8)) prio_two();
    if (PART(9)) random_prio();
    for (mirror = 0; mirror < 2; mirror++) if (PART(10)) power_one();
    mirror = 0;
    if (PART(10)) power_two();
    if (PART(11)) random_power();
    for (mirror = 0; mirror < 2; mirror++) if (PART(12)) service_one();
    mirror = 0;
    if (PART(12)) service_two();
    if (PART(13)) random_service();
    printf("%d checks, %d failures\n", checks, fails);
    return fails != 0;
}

/* gcc -std=c99 -Wall -Wextra controller.c test_controller.c -o t && ./t */
#include "controller.h"
#include <stdio.h>
#include <stdlib.h>

static int fails, checks;
static const char *name;
static int cable, meas, limit, load, stepno;
static int swap; /* 1이면 A와 B의 입력과 출력을 바꾸어 넣는다 */
static int want; /* 충전 중 기대하는 offer. 0이면 cable */

static void T(const char *n) { name = n; ctrl_init(); cable = 200; meas = 0; limit = 1000; load = 0; want = 0; stepno = 0; }

static void step(const ctrl_in_t *i, ctrl_out_t *o)
{
    if (!swap) { ctrl_step(i, o); return; }
    ctrl_in_t j = { i->car_b, i->start_btn_b, i->stop_btn_b, i->cable_b_da, i->meas_b_da,
                    i->home_limit_da, i->home_load_da,
                    i->car_a, i->start_btn_a, i->stop_btn_a, i->cable_a_da, i->meas_a_da, i->clock_min,
                    i->sched_on_b, i->sched_start_b_min, i->sched_end_b_min,
                    i->sched_on_a, i->sched_start_a_min, i->sched_end_a_min };
    ctrl_out_t p = { -1, -1, -1, -1, -1, -1 };
    ctrl_step(&j, &p);
    *o = (ctrl_out_t){ p.relay_b, p.offer_b_da, p.lamp_b, p.relay_a, p.offer_a_da, p.lamp_a };
}

/* n번 같은 입력을 넣고 매번 lamp(및 그에 따른 relay/offer)를 확인 */
static void S(int n, int car, int start, int stop, int lamp)
{
    while (n--) {
        ctrl_in_t i = { car, start, stop, cable, meas, limit, load, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
        ctrl_out_t o = { -1, -1, -1, -1, -1, -1 };
        int r = lamp == 2, of = r ? (want ? want : cable) : 0;
        step(&i, &o);
        stepno++; checks++;
        if (o.relay_a != r || o.offer_a_da != of || o.lamp_a != lamp ||
            o.relay_b || o.offer_b_da || o.lamp_b) {
            fails++;
            printf("FAIL %s #%d: %d/%d/%d, expected %d/%d/%d\n", name, stepno,
                   (int)o.relay_a, (int)o.offer_a_da, (int)o.lamp_a, r, of, lamp);
        }
    }
}
static void charging(const char *n) { T(n); S(1,0,0,0,0); S(1,2,0,0,1); S(1,2,1,0,2); S(1,2,0,0,2); }
static void done(const char *n) { charging(n); S(1,3,0,0,3); }
static void waiting(const char *n) { T(n); S(1,1,0,0,1); S(1,1,1,0,4); }

static void examples(void)
{
    done("T1");
    charging("T2"); S(1,2,0,1,1); S(1,2,0,0,1);
    charging("T3"); S(1,2,1,0,2); S(1,2,1,1,1); S(1,2,1,0,2);
    charging("T4"); S(1,2,0,1,1); S(1,2,1,1,1); S(1,2,1,0,1);
    T("T5"); S(1,2,0,0,1); S(1,2,1,1,1); S(1,2,1,0,1);
    waiting("T6"); S(1,1,0,0,4); S(1,2,0,0,2);
    waiting("T7"); S(599,1,0,0,4); S(1,2,0,0,2);
    waiting("T8"); S(600,1,0,0,4); S(2,2,0,0,1);
    charging("T9"); S(1,1,0,0,1); S(1,2,0,0,1); S(1,2,1,0,2);
    charging("T10"); S(1,0,0,0,0); S(1,2,0,0,1);
    charging("T11"); cable=130; S(1,2,0,0,2); cable=60; S(1,2,0,0,2); cable=59; S(1,2,0,0,1); cable=200; S(1,2,0,0,1);
    charging("T12"); meas=210; S(100,2,0,0,2);
    charging("T13"); meas=211; S(51,2,0,0,2); S(1,2,0,0,1); meas=0; S(1,2,0,0,1);
    charging("T14"); meas=211; S(51,2,0,0,2); meas=210; S(1,2,0,0,2); meas=211; S(51,2,0,0,2);
    done("T15"); S(1,3,0,0,3); S(1,2,0,0,1); S(1,2,1,0,2);
    T("T16"); S(1,2,1,0,1); S(1,2,0,0,1); S(1,2,1,0,2);
    T("T17"); S(1,0,0,0,0); S(1,0,1,0,0); S(1,2,1,0,1);
    T("T18"); S(1,0,0,0,0); S(1,3,0,0,3); S(1,3,1,0,3); S(1,2,0,0,1);
    charging("T19"); S(1,2,0,1,1); S(1,3,0,1,3); S(1,3,0,0,3);
    done("T20"); S(1,2,0,0,1); S(1,3,0,0,3);
    charging("T21"); meas=211; S(51,2,1,0,2); S(1,2,1,0,1); meas=0; S(1,2,1,1,1); S(1,2,1,0,1);
    charging("T22"); S(1,2,1,0,2); S(1,2,1,1,1); S(1,3,1,1,3); S(1,2,1,1,1); S(1,2,1,0,1);
    waiting("T23"); S(1,1,1,1,1); S(1,1,1,0,4); S(1,2,1,0,2);
    done("T24"); S(1,0,0,0,0); S(1,2,0,0,1);
}

static void extra(void)
{
    waiting("새 누름은 60초를 다시 잰다"); S(500,1,0,0,4); S(1,1,1,0,4); S(600,1,0,0,4); S(1,1,0,0,1);
    waiting("601번 뒤의 새 누름은 유효"); S(600,1,0,0,4); S(1,2,1,0,2);
    waiting("재시작도 60초를 다시 잰다"); S(500,1,1,0,4); S(1,1,1,1,1); S(1,1,1,0,4); S(600,1,1,0,4); S(1,1,1,0,1);
    charging("충전이 끝나는 호출의 누름은 버림"); S(1,1,1,0,1); S(1,1,1,0,1);
    charging("정지 중 시작을 뗐다 누름"); S(1,2,1,0,2); S(1,2,1,1,1); S(1,2,0,1,1); S(1,2,1,1,1); S(1,2,1,0,1);
    charging("정지를 떼는 호출의 새 누름"); S(1,2,0,1,1); S(1,2,1,0,2);
    charging("정지와 시작이 같은 호출"); S(1,2,1,1,1); S(1,2,1,0,1);
    charging("정지 중 케이블 이상"); S(1,2,1,0,2); S(1,2,1,1,1); cable=0; S(1,2,1,1,1); cable=200; S(2,2,1,0,1);
    charging("정지 중 차 빠짐"); S(1,2,1,0,2); S(1,2,1,1,1); S(1,0,1,1,0); S(1,2,1,1,1); S(1,2,1,0,1);
    charging("떼는 호출에 케이블 이상"); S(1,2,1,0,2); S(1,2,1,1,1); cable=321; S(1,2,1,0,1); cable=200; S(1,2,1,0,1);
    charging("재시작은 되풀이해도 된다"); S(1,2,1,0,2); S(9,2,1,1,1); S(1,2,1,0,2); S(1,2,1,1,1); S(1,2,1,0,2);
    charging("정의되지 않은 차 상태"); S(1,4,0,0,0); S(1,-1,0,0,0); S(1,2,0,0,1);
    charging("케이블 경계"); cable=320; want=201; S(1,2,0,0,2); cable=321; S(1,2,0,0,1);
    waiting("케이블 이상이면 준비 대기 취소"); cable=59; S(1,1,0,0,1); cable=200; S(1,2,0,0,1);
    charging("직전 출력과 비교"); meas=211; S(51,2,0,0,2); cable=320; S(1,2,0,0,1);
    charging("끊긴 뒤 초과 시간 초기화"); meas=300; S(40,2,0,0,2); S(1,2,0,1,1); S(1,2,1,0,2); S(51,2,0,0,2); S(1,2,0,0,1);
    charging("init이 모두 초기화"); ctrl_init(); S(3,2,1,0,1);
    charging("버튼은 0이 아니면 눌림"); S(1,2,0,7,1); S(1,2,5,0,2);
}

/* 부하를 바꾸고 차 2로 n번. offer는 충전일 때의 기대값 */
static void L(int n, int ld, int offer, int lamp) { load = ld; want = offer; S(n,2,0,0,lamp); }
static void charging300(const char *n) { charging(n); limit = 300; }

/* 한도 300을 먼저 한 번 넣는다. 한도가 내려간 호출에 쉬면 세지 않기 때문이다 (답변 36) */
static void settled300(const char *n) { charging300(n); L(1,0,200,2); }

static void examples2(void)
{
    charging300("T25"); L(1,150,150,2); L(1,240,60,2); L(1,241,0,4);
    charging300("T26"); L(1,150,150,2); for (int k = 151; k <= 200; k++) L(1,100,k,2); L(5,100,200,2);
    charging300("T27"); L(1,241,0,4); L(100,240,0,4); L(1,240,60,2);
    charging300("T28"); L(1,241,0,4); L(100,240,0,4); L(1,241,0,4); L(100,240,0,4); L(1,240,60,2);
    T("T29"); limit=300; L(1,300,0,1); S(1,2,1,0,4); S(1000,2,0,0,4); L(1,100,200,2);
    charging300("T30"); L(1,150,150,2); L(601,-1,150,2); L(1,-1,0,4); L(100,150,0,4); L(1,150,150,2);
    charging300("T31"); L(1,150,150,2); L(601,1001,150,2); L(1,200,100,2); L(601,1001,100,2);
    T("T32"); L(1,-1,0,1); S(1,2,1,0,4); L(1,0,200,2);
    charging300("T33"); L(1,250,0,4); S(1,2,0,1,1); L(400,0,0,1);
    charging300("T34"); L(1,250,0,4); S(1,3,0,0,3);
    charging300("T35"); L(1,250,0,4); S(1000,1,0,0,4); load=100; S(200,1,0,0,4); L(1,100,200,2);
    charging300("T36"); L(1,250,0,4); load=100; S(50,1,0,0,4); L(50,100,0,4); L(1,100,200,2);
    charging300("T37"); meas=210; L(100,100,200,2);
    charging300("T38"); meas=211; L(51,100,200,2); L(1,100,0,1); meas=0; L(200,0,0,1);
    charging300("T39"); meas=200; L(1,100,200,2); L(52,150,150,2); L(1,150,0,1);
    charging300("T40"); load=250; S(1,2,1,0,4); S(1,2,1,1,1); S(1,2,1,0,4); load=240; want=60; S(1,2,1,0,2);
    T("T41"); limit=300; load=250; S(1,1,0,0,1); S(1,1,1,0,4); S(700,2,0,0,4); S(700,1,0,0,4); L(1,100,200,2);
    T("T42"); limit=300; L(1,150,0,1); load=-1; want=150; S(1,2,1,0,2);
    charging300("T43"); L(1,241,0,4); L(50,240,0,4); L(50,1001,0,4); L(1,1001,60,2);
    charging("T44"); limit=99; L(1,50,150,2); limit=100; L(1,40,60,2); limit=99; L(1,40,61,2); limit=100; L(1,41,0,4);
    charging("T45"); limit=0; L(1,140,60,2); L(1,141,0,4);
    T("T46"); limit=0; S(1,2,0,0,1); load=50; want=150; S(1,2,1,0,2);
    charging("T47"); limit=-1; L(1,50,150,2); limit=1001; L(1,50,0,4); limit=1000; L(100,50,0,4); L(1,50,200,2);
    charging300("T48"); L(1,241,0,4); S(1,2,1,0,1); L(400,0,0,1); want=200; S(1,2,1,0,2);
    settled300("T49"); for (int k = 0; k < 2; k++) { L(1,250,0,4); L(100,100,0,4); L(1,100,200,2); } L(1,250,0,4); L(2999,100,0,4); L(1,100,200,2);
    T("T50"); limit=300; L(1,250,0,1); S(1,2,1,0,4); S(1,2,0,0,4); S(1,2,1,0,1); L(400,0,0,1);
}

static void extra2(void)
{
    charging300("쉬는 중 정지 뒤 새 시작은 10초 없음"); L(1,250,0,4); S(1,2,0,1,1); load=100; want=200; S(1,2,1,0,2);
    charging300("여유 대기 중 케이블 이상"); L(1,250,0,4); cable=59; L(1,250,0,1); cable=200; L(200,0,0,1);
    charging300("여유 대기 중 차 빠짐"); L(1,250,0,4); S(1,0,0,0,0); L(200,0,0,1);
    waiting("준비 대기에서 여유 대기, 10초 없음"); limit=300; load=250; S(10,1,0,0,4); S(1,2,0,0,4); S(700,1,0,0,4); L(1,240,60,2);
    waiting("준비 대기 60.1초는 여유가 없어도 취소"); limit=300; load=250; S(600,1,0,0,4); S(1,2,0,0,1);
    charging300("처음 여유 대기 뒤 충전하다 쉬면 10초"); L(1,250,0,4); S(1,2,0,1,1); S(1,2,1,0,4); L(1,100,200,2); L(1,250,0,4); L(100,100,0,4); L(1,100,200,2);
    charging("케이블이 커져도 천천히"); cable=320; for (int k = 201; k <= 320; k++) { want=k; S(1,2,0,0,2); } S(5,2,0,0,2);
    charging("올리는 중에 케이블이 줄면 바로"); cable=320; want=201; S(1,2,0,0,2); cable=80; want=80; S(1,2,0,0,2); cable=320; want=81; S(1,2,0,0,2);
    charging300("초과와 여유 부족이 겹치면 끝남"); meas=211; L(51,100,200,2); L(1,250,0,1); L(200,0,0,1);
    charging300("이상 시간은 정상값에서 초기화"); L(601,-1,200,2); L(1,50,200,2); L(601,-1,200,2); L(1,-1,0,4);
    T("차가 없을 때도 이상 시간을 잰다"); limit=300; load=100; S(1,0,0,0,0); load=-1; S(601,0,0,0,0); S(1,2,0,0,1); S(1,2,1,0,4);
    charging300("이상값 중 한도 변경"); L(1,150,150,2); limit=250; L(1,-1,100,2); limit=300; L(1,-1,101,2);
    charging("init이 부하 기록도 초기화"); ctrl_init(); load=-1; S(1,2,0,0,1); S(1,2,1,0,4);
}

/* 충전 중에 dip번 여유가 모자랐다가 돌아와, 모두 off번 쉰 뒤 이어서 충전 */
static void P(int dip, int off) { L(dip,250,0,4); L(off-dip,100,0,4); L(1,100,200,2); }

static void reports(void)
{
    /* 신고 1: 쉬는 동안의 시작 누름은 취소 */
    settled300("쉬는 중 누름은 취소"); L(5,250,0,4); S(1,2,1,0,1); S(5,2,1,0,1); L(400,100,0,1); want=200; S(1,2,1,0,2);
    settled300("10초를 재는 중의 누름도 취소"); L(1,250,0,4); L(50,100,0,4); S(1,2,1,0,1); L(400,100,0,1);
    settled300("이어 갈 호출의 누름도 취소"); L(1,250,0,4); L(100,100,0,4); S(1,2,1,0,1); L(400,100,0,1);
    settled300("차 1로 쉬는 중의 누름도 취소"); L(1,250,0,4); S(1,1,1,0,1); L(400,100,0,1);
    T("처음 시작이 쉬는 중의 누름도 취소"); limit=300; L(1,250,0,1); S(3,2,1,0,4); S(1,2,0,0,4); S(1,2,1,0,1); L(400,100,0,1);
    settled300("취소 뒤 누른 채 정지를 떼도 시작 안 함"); L(1,250,0,4); S(1,2,1,0,1); S(1,2,1,1,1); load=0; S(200,2,1,0,1);
    settled300("쉬기 전부터 누르고 있던 것은 취소 아님"); S(1,2,1,0,2); load=250; S(5,2,1,0,4); load=100; S(100,2,1,0,4); want=200; S(1,2,1,0,2);

    /* 신고 2: 1시간 안에 세 번째부터는 쉬기 시작한 때부터 5분 */
    settled300("세 번째는 5분"); P(17,117); P(17,117); P(17,3000); P(17,3000);
    settled300("5분 직전에 여유가 돌아오면 10초도 채움"); P(1,101); P(1,101); P(2950,3050);
    settled300("5분 중 여유가 다시 모자람"); P(1,101); P(1,101); L(1,250,0,4); L(2900,100,0,4); L(50,250,0,4); L(100,100,0,4); L(1,100,200,2);
    settled300("첫 번째에서 정확히 1시간"); P(1,101); P(1,101); L(36000-204,100,200,2); P(1,3000);
    settled300("첫 번째에서 1시간 넘음"); P(1,101); P(1,101); L(36000-203,100,200,2); P(1,101); P(1,101); P(1,3000);
    settled300("5분 쉬는 중의 누름도 취소"); P(1,101); P(1,101); L(1,250,0,4); S(1,2,1,0,1); L(3100,100,0,1);
    settled300("5분 쉬다 취소한 뒤 새 시작은 바로"); P(1,101); P(1,101); L(1,250,0,4); S(1,2,1,0,1); load=100; S(1,2,0,0,1); want=200; S(1,2,1,0,2);
    settled300("처음 시작의 대기는 세지 않음"); L(1,250,0,4); S(1,2,0,1,1); S(1,2,1,0,4); L(1,100,200,2); P(1,101); P(1,3000);
    settled300("init이 쉰 기록도 초기화"); P(1,101); P(1,101); ctrl_init(); S(1,2,0,0,1); want=200; S(1,2,1,0,2); P(1,101); P(1,101); P(1,3000);
}

/* ---- 두 대 (T51부터) ---- */
static ctrl_in_t in2;

/* n번 넣고 두 쪽의 relay/offer/lamp를 확인. offer가 양수면 충전, 아니면 -lamp. 버튼은 한 번 넣고 뗀다 */
static void D(int n, int a, int b)
{
    while (n--) {
        ctrl_out_t o = { -1, -1, -1, -1, -1, -1 };
        step(&in2, &o);
        stepno++; checks++;
        int ra = a > 0, rb = b > 0;
        if (o.relay_a != ra || o.offer_a_da != (ra ? a : 0) || o.lamp_a != (ra ? 2 : -a) ||
            o.relay_b != rb || o.offer_b_da != (rb ? b : 0) || o.lamp_b != (rb ? 2 : -b)) {
            fails++;
            printf("FAIL %s%s #%d: %d/%d/%d %d/%d/%d, expected %d %d\n", name, swap ? " (swap)" : "", stepno,
                   (int)o.relay_a, (int)o.offer_a_da, (int)o.lamp_a,
                   (int)o.relay_b, (int)o.offer_b_da, (int)o.lamp_b, a, b);
        }
        in2.start_btn_a = in2.start_btn_b = in2.stop_btn_a = in2.stop_btn_b = 0;
    }
}
#define LIM  in2.home_limit_da
#define LOAD in2.home_load_da
#define CA   in2.car_a
#define CB   in2.car_b
static void GA(void) { in2.start_btn_a = 1; }
static void GB(void) { in2.start_btn_b = 1; }
static void XA(void) { in2.stop_btn_a = 1; }
static void XB(void) { in2.stop_btn_b = 1; }

static void both(const char *n)
{
    T(n); in2 = (ctrl_in_t){ .cable_a_da = 200, .cable_b_da = 200, .home_limit_da = 1000 };
    D(1,0,0); CA=CB=2; D(1,-1,-1);
    /* 함께 누르면 B가 30초 늦으므로(신고 3-2) 차례로 누른다 */
    GA(); D(1,200,-1); GB(); D(10,200,-4); D(1,200,200);
}
static void onlyA(const char *n)
{
    T(n); in2 = (ctrl_in_t){ .car_b = 2, .cable_a_da = 200, .cable_b_da = 200, .home_limit_da = 1000 };
    D(1,0,-1); CA=2; D(1,-1,-1); GA(); D(1,200,-1); D(1,200,-1);
}

static void examples3(void)
{
    int k;
    both("T51"); LIM=300; D(1,150,150); LOAD=1; D(1,149,149); LOAD=181; D(1,59,59); LOAD=240; D(1,30,30); LOAD=241; D(1,-4,-4);
    both("T52"); in2.cable_b_da=100; D(1,100,100); CB=0; D(1,101,0); D(1,102,0);
    both("T53"); LIM=300; D(1,150,150); XB(); D(1,151,-1); D(1,152,-1);
    onlyA("T54"); LIM=300; D(1,200,-1); GB(); D(1,150,-4); D(9,150,-4); D(1,150,150);
    onlyA("T55"); LOAD=900; D(1,100,-1); LOAD=0; D(1,101,-1); GB(); D(1,102,-4); for (k=103; k<=111; k++) D(1,k,-4); D(1,112,112); D(1,113,113);
    onlyA("T56"); LIM=300; LOAD=200; D(1,100,-1); GB(); D(1,50,-4); D(9,50,-4); D(1,50,50);
    both("T57"); LIM=300; LOAD=241; D(1,-4,-4); LOAD=240; D(100,-4,-4); D(1,30,30); /* 12A 미만이면 함께 (답변 51) */
    onlyA("T58"); LIM=300; LOAD=250; D(1,-4,-1); LOAD=0; GB(); D(1,-4,200); D(99,-4,200); D(1,-4,150); D(9,-4,150); D(1,150,150);
    both("T59"); in2.meas_a_da=211; D(51,200,200); D(1,-1,200);
    both("T60"); LIM=300; LOAD=250; D(1,-4,-4); CA=1; LOAD=200; D(100,-4,-4); D(1,-4,100); CA=2; D(1,-4,50); D(9,-4,50); D(1,50,50);
    both("T61"); CA=1; D(1,-1,200); GA(); D(1,-4,200); CA=2; in2.cable_b_da=59; D(1,200,-1);
    both("T62"); LIM=300; LOAD=240; D(1,30,30); XB(); D(1,31,-1); for (k=32; k<=59; k++) D(1,k,-1); D(1,60,-1); D(1,60,-1); LOAD=200; D(1,61,-1);
    both("T63"); LIM=300; LOAD=240; D(1,30,30); LOAD=0; for (k=31; k<=61; k++) D(1,k,k);
    onlyA("T64"); LIM=300; D(1,200,-1); GB(); D(1,150,-4); D(4,150,-4); GB(); D(1,150,-4); D(4,150,-4); D(1,150,150);
    both("T65"); LIM=300; LOAD=250; D(1,-4,-4); CA=1; LOAD=0; D(100,-4,-4); D(1,-4,200); CA=2; D(1,-4,150); GA(); D(1,-1,151); D(1,-1,152);
    onlyA("T66"); LIM=300; D(1,200,-1); GB(); D(1,150,-4); XA(); D(1,-1,200);
    both("T67"); LIM=300; LOAD=240; D(1,30,30); in2.meas_a_da=41; D(51,30,30); D(1,-1,31);
    onlyA("T68"); LIM=300; CB=0; D(1,200,0);
    for (k=0; k<2; k++) { LOAD=250; D(1,-4,0); LOAD=100; D(100,-4,0); D(1,200,0); }
    CA=0; D(1,0,0); CA=2; D(1,-1,0); GA(); D(1,200,0); LOAD=250; D(1,-4,0); LOAD=100; D(100,-4,0); D(1,200,0);
    onlyA("T69"); LIM=300; CB=0; D(1,200,0);
    for (k=0; k<3; k++) { LOAD=-1; D(601,200,0); D(1,-4,0); LOAD=100; D(100,-4,0); D(1,200,0); }
    onlyA("T70"); LIM=300; D(1,200,-1); GB(); D(1,150,-4); D(4,150,-4); LOAD=250; D(1,-4,-4); LOAD=0; D(1,-4,200); D(99,-4,200); D(1,-4,150); D(9,-4,150); D(1,150,150);
    onlyA("T71"); LIM=300; LOAD=100; CB=0; D(1,200,0);
    for (k=0; k<3; k++) { LIM=150; D(1,-4,0); LIM=300; D(100,-4,0); D(1,200,0); }
    onlyA("T72"); LIM=300; LOAD=100; CB=0; D(1,200,0);
    for (k=0; k<3; k++) { LIM=250; D(1,150,0); LOAD=200; D(1,-4,0); LIM=300; LOAD=100; D(k<2 ? 100 : 2999,-4,0); D(1,200,0); }
    both("T73"); LIM=300; LOAD=240; D(1,30,30); XB(); D(1,31,-1); LOAD=0; D(1,32,-1); GB(); D(1,33,-4); for (k=34; k<=42; k++) D(1,k,-4); D(1,43,43); D(1,44,44);
}

static void extra3(void)
{
    int k;
    onlyA("투입 대기 중 정지, 차 1, 차 빠짐, 다 참"); LIM=300;
    GB(); D(1,150,-4); XB(); D(1,151,-1);
    GB(); D(1,150,-4); D(5,150,-4); CB=1; D(1,151,-4); D(1,152,-4); CB=2; D(1,150,-4); D(9,150,-4); D(1,150,150);
    CB=3; D(1,151,-3); CB=2; D(1,152,-1); GB(); D(1,153,-4); CB=0; D(1,154,0);
    onlyA("투입 대기 중 케이블 이상"); LIM=300; GB(); D(1,150,-4); in2.cable_b_da=59; D(1,151,-1); in2.cable_b_da=200; D(1,152,-1);
    onlyA("차 1로 돌아온 투입 대기의 시작은 취소"); LIM=300; GB(); D(1,150,-4); CB=1; D(1,151,-4); CB=2; D(1,150,-4); GB(); D(1,151,-1);
    onlyA("시작을 누른 채 투입 대기 중 정지를 뗌"); LIM=300;
    GB(); D(1,150,-4); GB(); D(3,150,-4); /* 누름을 뗀 뒤라 재시작 없음 */ XB(); D(1,151,-1); D(1,152,-1);
    in2.start_btn_b=1; D(1,150,-4); in2.start_btn_b=1; in2.stop_btn_b=1; D(1,151,-1); in2.start_btn_b=1; D(1,150,-4); D(9,150,-4); D(1,150,150);
    onlyA("준비 대기에서 투입 대기"); LIM=300; CB=1; GB(); D(1,200,-4); D(599,200,-4); CB=2; D(1,150,-4); D(9,150,-4); D(1,150,150);
    onlyA("충전 중인 차가 다 차도 다른 차는 계속"); LIM=300; GB(); D(1,150,-4); D(9,150,-4); D(1,150,150); CA=3; D(1,-3,151);
    onlyA("작은 케이블은 투입 대기부터 적용"); in2.cable_b_da=80; D(1,200,-1); GB(); D(1,80,-4); D(9,80,-4); D(1,80,80);
    both("여유 119와 홀수"); LIM=300; LOAD=181; D(1,59,59); LOAD=179; D(1,60,60); LOAD=179; D(3,60,60);
    both("한쪽만 긴 쉼");
    LIM=300; XB(); D(1,200,-1);
    for (k=0; k<2; k++) { LOAD=250; D(1,-4,-1); LOAD=0; D(100,-4,-1); D(1,200,-1); }
    GB(); D(1,150,-4); D(9,150,-4); D(1,150,150);
    LOAD=250; D(1,-4,-4); LOAD=0; D(100,-4,-4); D(1,-4,200); D(2898,-4,200); D(1,-4,150); D(9,-4,150); D(1,150,150);
    for (int counted = 1; counted >= 0; counted--) {
        /* 한도와 부하가 한 호출에 함께 바뀜: 한도가 그대로였어도 쉬었을 때만 센다 */
        onlyA(counted ? "함께 바뀐 쉼을 셈" : "함께 바뀐 쉼을 세지 않음"); LIM=300; LOAD=100; D(1,200,-1);
        for (k=0; k<3; k++) {
            LIM=200; LOAD=counted ? 241 : 150; D(1,-4,-1);
            LIM=300; LOAD=100; D(counted && k==2 ? 2999 : 100,-4,-1); D(1,200,-1);
        }
    }
    onlyA("세지 않는 쉼은 앞서 두 번 쉬었어도 10초이고, 기록도 남기지 않음"); LIM=300; LOAD=100; D(1,200,-1);
    for (k=0; k<2; k++) { LOAD=250; D(1,-4,-1); LOAD=100; D(100,-4,-1); D(1,200,-1); }
    LIM=150; D(1,-4,-1); LIM=300; D(100,-4,-1); D(1,200,-1);
    LOAD=250; D(1,-4,-1); LOAD=100; D(2999,-4,-1); D(1,200,-1);
}

/* 요청 3 뒤의 신고. 1번과 2번은 A와 B가 다르게 움직이므로 바꾸어 돌리지 않는다 */
static void reports3_order(void)
{
    int k;
    /* 신고 3-1 */
    for (int bfirst = 0; bfirst < 2; bfirst++) {
        T("함께 쉬다가 A 먼저, 10초 뒤 B"); in2 = (ctrl_in_t){ .car_a=2, .car_b=2, .cable_a_da=200, .cable_b_da=200, .home_limit_da=300 };
        D(1,-1,-1);
        if (bfirst) { GB(); D(1,-1,200); GA(); D(1,-4,150); D(9,-4,150); }
        else        { GA(); D(1,200,-1); GB(); D(1,150,-4); D(9,150,-4); }
        D(1,150,150); LOAD=250; D(30,-4,-4); LOAD=0; D(100,-4,-4);
        D(90,200,-4); D(10,150,-4); D(5,150,150);
    }
    both("차례를 기다리다 A가 끝나면 B는 바로"); LIM=300; LOAD=250; D(1,-4,-4); LOAD=0; D(100,-4,-4); D(20,200,-4); XA(); D(1,-1,200);
    both("차례를 기다리는 중의 시작은 쉬던 요청을 취소"); LIM=300; LOAD=250; D(1,-4,-4); LOAD=0; D(100,-4,-4); D(20,200,-4); GB(); D(1,200,-1); D(200,200,-1);
    both("차례 중 다시 쉬면 처음부터 A 먼저"); LIM=300; LOAD=250; D(1,-4,-4); LOAD=0; D(100,-4,-4); D(20,200,-4); LOAD=250; D(1,-4,-4); LOAD=0; D(100,-4,-4); D(90,200,-4); D(10,150,-4); D(1,150,150);
    both("둘 다 긴 쉼이어도 A 먼저"); LIM=300; D(1,150,150);
    for (k=0; k<3; k++) { LOAD=250; D(1,-4,-4); LOAD=0; D(k<2 ? 100 : 2999,-4,-4); D(90,200,-4); D(10,150,-4); D(1,150,150); }
    /* 신고 3-2 */
    T("함께 누르면 B는 30초 뒤"); in2 = (ctrl_in_t){ .car_a=2, .car_b=2, .cable_a_da=200, .cable_b_da=200, .home_limit_da=300 };
    D(1,-1,-1); GA(); GB(); D(1,200,-4); D(100,200,-4); GB(); D(1,200,-4); D(188,200,-4); D(10,150,-4); D(5,150,150);
    T("30초 중 A 정지"); in2 = (ctrl_in_t){ .car_a=2, .car_b=2, .cable_a_da=200, .cable_b_da=200, .home_limit_da=300 };
    D(1,-1,-1); GA(); GB(); D(50,200,-4); XA(); D(1,-1,200);
    T("30초 중 B 정지"); in2 = (ctrl_in_t){ .car_a=2, .car_b=2, .cable_a_da=200, .cable_b_da=200, .home_limit_da=300 };
    D(1,-1,-1); GA(); GB(); D(50,200,-4); XB(); D(400,200,-1); GB(); D(10,150,-4); D(1,150,150);
    T("30초 중 여유가 모자람"); in2 = (ctrl_in_t){ .car_a=2, .car_b=2, .cable_a_da=200, .cable_b_da=200, .home_limit_da=300 };
    D(1,-1,-1); GA(); GB(); D(50,200,-4); LOAD=250; D(1,-4,-4); LOAD=0; D(100,-4,-4); D(139,200,-4); D(10,150,-4); D(1,150,150);
}

static void reports3(void)
{
    /* 신고 3-3 */
    both("합이 한도를 넘게 쓴 차만 바로 끊음"); LIM=400; in2.meas_a_da=in2.meas_b_da=200; D(60,200,200);
    in2.meas_b_da=250; D(1,200,-1); in2.meas_b_da=0; D(100,200,-1);
    both("1.0A까지는 바로 끊지 않음"); LIM=400; in2.meas_a_da=200; in2.meas_b_da=210; D(100,200,200); in2.meas_b_da=211; D(1,200,-1);
    both("합이 한도 안이면 5초"); LIM=400; in2.meas_a_da=150; in2.meas_b_da=250; D(51,200,200); D(1,200,-1);
    both("전류를 낮춘 직후에는 5초"); LIM=400; in2.meas_a_da=in2.meas_b_da=200; D(1,200,200); LOAD=100; D(52,150,150); D(1,-1,-1);
    both("낮춘 직후라도 낮추기 전보다 더 쓰면 바로"); LIM=400; in2.meas_a_da=in2.meas_b_da=200; D(1,200,200); LOAD=100; D(3,150,150); in2.meas_a_da=150; in2.meas_b_da=211; D(1,151,-1);
    onlyA("끼어든 차 때문에 줄이는 중이면 5초"); LIM=300; in2.meas_a_da=200; D(1,200,-1); GB(); D(10,150,-4); in2.meas_b_da=0; D(1,150,150); in2.meas_b_da=150; D(20,150,150); in2.meas_a_da=150; D(100,150,150);
    /* 신고 3-4 */
    for (int c = 0; c < 6; c++) {
        both("다 찼던 차는 10분 뒤 끼어듦"); LIM=400; CA=3; D(50,-3,200); CA=2; D(5,-1,200); GA(); D(1000,-4,200);
        if (c == 0) { GA(); D(4990,-4,200); LIM=300; D(10,-4,150); D(5,150,150); }        /* 누름은 무시 */
        if (c == 1) { XB(); D(1,200,-1); GB(); D(10,200,-4); D(1,200,200); }                /* B가 끝나면 바로 */
        if (c == 2) { LOAD=350; D(1,-4,-4); LOAD=0; D(100,-4,-4); D(4889,-4,200); D(10,-4,200); D(1,200,200); }
        if (c == 3) { XA(); D(1,-1,200); GA(); D(6000,-4,200); D(1,200,200);                /* 다시 누르면 다시 10분 */
                      XA(); D(1,-1,200); GA(); D(10,-4,200); D(1,200,200); }                /* 충전한 뒤에는 1초 */
        if (c == 4) { CA=0; D(1,0,200); CA=2; D(1,-1,200); GA(); D(10,-4,200); D(1,200,200); } /* 다른 차 */
        if (c == 5) { CA=1; D(10,-4,200); CA=2; D(4990,-4,200); D(1,200,200); }
    }
    both("혼자면 다 찼던 차도 바로"); CA=CB=3; D(1,-3,-3); CA=2; D(1,-1,-3); GA(); D(1,200,-3);
}

/* ---- 예약 (T80부터) ---- */
#define CLK  in2.clock_min
#define ONA  in2.sched_on_a
static void sched(const char *n, int car, int clk)
{
    T(n); in2 = (ctrl_in_t){ .car_a = car, .cable_a_da = 200, .cable_b_da = 200, .home_limit_da = 1000, .clock_min = clk,
                             .sched_on_a = 1, .sched_start_a_min = 1380, .sched_end_a_min = 420 };
}
static void sched2(const char *n, int clk)
{
    sched(n, 2, clk); CB = 2; LIM = 300;
    in2.sched_on_b = 1; in2.sched_start_b_min = 1380; in2.sched_end_b_min = 420;
}
/* 시각을 바꾸고 A만 한 번 확인 */
static void K(int clk, int a) { CLK = clk; D(1,a,0); }

static void examples4(void)
{
    sched("T80",0,1379); D(1,0,0); CA=2; D(1,-4,0); K(1380,200); K(1439,200); K(0,200); K(419,200); K(420,-4); K(1380,200);
    sched("T81",2,720); D(1,-4,0); GA(); D(1,-4,0); D(1,-4,0); CA=3; D(1,-3,0); CA=0; D(1,0,0);
    sched("T82",2,720); ONA=0; D(1,-1,0); GA(); D(1,200,0); ONA=1; D(1,-4,0); ONA=0; D(1,200,0); /* 끝 출력은 신고 4-1로 바뀜 */
    sched("T83",2,1379); D(1,-4,0); K(1380,200); XA(); D(1,-1,0); D(100,-1,0); GA(); D(1,200,0); K(420,-4); XA(); D(1,-1,0); D(1,-1,0); K(1380,-1); K(420,-4); K(1380,200);
    sched("T84",1,1379); D(1,-4,0); CLK=1380; D(6000,-4,0); CA=2; D(1,200,0);
    sched("T85",2,1379); LIM=300; LOAD=250; D(1,-4,0); CLK=1380; D(10000,-4,0); LOAD=100; D(100,-4,0); D(1,200,0);
    sched("T86",0,60); D(1,0,0); CA=2; D(1,200,0); XA(); D(1,-1,0); CA=0; D(1,0,0); CA=2; D(1,200,0);
    sched("T87",2,1379); D(1,-4,0); K(1380,200); CA=3; D(1,-3,0); CA=2; D(1,-1,0); K(420,-4); K(1380,200);
    sched("T88",2,1379); D(1,-4,0); K(1380,200); ONA=0; D(1,200,0); K(420,200);
    sched("T89",2,59); in2.sched_start_a_min=60; in2.sched_end_a_min=300; D(1,-4,0); K(60,200); K(299,200); K(300,-4);
    sched("T90",2,600); in2.sched_start_a_min=in2.sched_end_a_min=600; D(1,-1,0); GA(); D(1,-1,0);
    sched("T91",2,1379); D(1,-4,0); K(1380,200); K(1440,-1); K(1381,200); XA(); D(1,-1,0); K(-1,-1); K(1382,-1);
    sched("T92",2,1379); in2.cable_a_da=0; D(1,-1,0); K(1380,-1); in2.cable_a_da=200; D(1,200,0); in2.cable_a_da=0; D(1,-1,0); in2.cable_a_da=200; D(1,-1,0);
    sched("T94",2,60); D(1,-1,0); D(6000,-1,0); GA(); D(1,200,0); K(420,-4); K(1380,200);
    sched("T95",2,1379); D(1,-4,0); XA(); D(1,-1,0); D(1,-1,0); K(1380,-1); GA(); D(1,200,0); K(420,-4);
    sched("T96",2,1379); D(1,-4,0); K(1380,200); XA(); D(1,-1,0); ONA=0; D(1,-1,0); ONA=1; D(1,-1,0);
    sched("T97",2,1379); ONA=0; D(1,-1,0); K(1380,-1); ONA=1; D(1,200,0);
    sched("T98",2,1379); LIM=300; LOAD=250; D(1,-4,0); K(1380,-4); GA(); D(1,-1,0); LOAD=0; D(400,-1,0);
    sched("T99",2,1379); D(1,-4,0); K(1380,200); K(-1,-1); XA(); D(1,-1,0); K(1381,-1);
    sched("T100",2,1379); D(1,-4,0); XA(); K(1380,-1); XA(); K(420,-1); D(1,-4,0); K(1380,200);
    sched2("T103",1379); LOAD=250; D(1,-4,-4); CLK=1380; D(1,-4,-4); LOAD=181; D(100,-4,-4); D(1,59,59);
    both("T105"); LIM=300; LOAD=241; D(1,-4,-4); LOAD=181; D(100,-4,-4); D(1,59,59);
}
static void examples4_order(void)
{
    sched2("두 예약을 함께 끄면 함께 누른 것과 같음",720); D(5,-4,-4); in2.sched_on_a=in2.sched_on_b=0; D(290,200,-4); D(10,150,-4); D(1,150,150);
    sched2("T93",1379); D(1,-4,-4); CLK=1380; D(1,200,-4); D(289,200,-4); D(10,150,-4); D(1,150,150);
    sched2("T101",1379); LOAD=250; D(1,-4,-4); CLK=1380; D(1,-4,-4); LOAD=0; D(100,-4,-4); D(90,200,-4); D(10,150,-4); D(1,150,150);
    sched2("T102",1379); LOAD=250; D(1,-4,-4); CLK=1380; D(1,-4,-4); LOAD=180; D(100,-4,-4); D(90,120,-4); D(10,60,-4); D(1,60,60);
    both("T104"); LIM=300; LOAD=241; D(1,-4,-4); LOAD=180; D(100,-4,-4); D(90,120,-4); D(10,60,-4); D(1,60,60);
    /* A는 충전하다가 쉬고 B는 예약 요청 (답변 51) */
    sched2("한 대는 쉬는 중, 한 대는 예약 요청",1379); in2.sched_on_a=0; D(1,-1,-4); GA(); D(1,200,-4);
    LOAD=250; D(1,-4,-4); CLK=1380; D(5,-4,-4); LOAD=0; D(100,-4,-4); D(90,200,-4); D(10,150,-4); D(1,150,150);
    /* 30초 차례가 남았어도 함께 쉬다가 12A 미만으로 돌아오면 함께 */
    sched2("30초 차례 중 쉬다가 12A 미만",1379); D(1,-4,-4); CLK=1380; D(20,200,-4); LOAD=250; D(1,-4,-4); LOAD=200; D(100,-4,-4); D(1,50,50);
    sched2("예약과 시작 누름이 같은 호출",1379); in2.sched_on_b=0; D(1,-4,-1); CLK=1380; GB(); D(290,200,-4); D(10,150,-4); D(1,150,150);
}

/* 요청 4 뒤의 신고 1: 시작 시각을 기다리던 차의 예약을 끄면 바로 충전 */
static void reports4(void)
{
    sched("기다리던 예약을 끔",2,720); D(50,-4,0); ONA=0; D(100,200,0); XA(); D(1,-1,0); D(50,-1,0);
    sched("끄면서 시각 값도 지움",2,720); D(5,-4,0); ONA=0; in2.sched_start_a_min=in2.sched_end_a_min=0; D(5,200,0);
    sched("끄는 호출에 시작 시각이 됨",2,1379); D(5,-4,0); ONA=0; K(1380,200);
    sched("건너뛰기로 했으면 시작 안 함",2,720); D(5,-4,0); XA(); D(5,-1,0); ONA=0; D(50,-1,0);
    sched("끄는 호출에 정지",2,720); D(5,-4,0); ONA=0; XA(); D(50,-1,0);
    sched("예약 시간이 없던 예약을 끔",2,720); in2.sched_end_a_min=1380; D(5,-1,0); ONA=0; D(50,-1,0);
    sched("다 찬 차",3,720); D(5,-3,0); ONA=0; D(5,-3,0); CA=2; D(50,-1,0);
    sched("준비 안 된 차는 60초 기다림",1,720); D(5,-4,0); ONA=0; D(601,-4,0); D(1,-1,0);
    sched("준비 안 된 차가 준비됨",1,720); D(5,-4,0); ONA=0; D(50,-4,0); CA=2; D(1,200,0);
    sched("여유가 모자라면 기다림",2,720); LIM=300; LOAD=250; D(5,-4,0); ONA=0; D(50,-4,0); LOAD=0; D(1,200,0);
    sched("다시 켜면 끊음",2,720); D(5,-4,0); ONA=0; D(5,200,0); ONA=1; D(5,-4,0);
    sched2("옆 차가 충전 중이면 1초 뒤",720); in2.sched_on_b=0; D(1,-4,-1); GB(); D(5,-4,200); ONA=0; D(10,-4,150); D(5,150,150);
}

static void extra4(void)
{
    int k;
    sched("예약 준비 대기 중 끄면 60초를 새로 잼",1,1379); D(1,-4,0); CLK=1380; D(3000,-4,0); ONA=0; D(601,-4,0); D(1,-1,0);
    sched("끝난 예약에서 누른 시작은 60초",1,60); D(1,-1,0); GA(); D(601,-4,0); D(1,-1,0);
    sched("예약 준비 대기 중 누름도 예약 요청",1,1379); D(1,-4,0); CLK=1380; D(5,-4,0); GA(); D(700,-4,0);
    LIM=300; LOAD=250; CA=2; D(5,-4,0); LOAD=0; D(100,-4,0); D(1,200,0);
    sched("시작 시각에 여유가 막 돌아왔으면 바로",2,1379); LIM=300; LOAD=250; D(1,-4,0); LOAD=0; K(1380,200);
    sched("예약 요청이 쉬는 중 끝 시각",2,1379); LIM=300; D(1,-4,0); K(1380,200); LOAD=250; D(5,-4,0); K(420,-4); LOAD=0; D(200,-4,0); K(1380,200);
    sched("쉬는 중 케이블 이상은 다시 시작",2,1379); LIM=300; LOAD=250; D(1,-4,0); K(1380,-4); in2.cable_a_da=0; D(1,-1,0); LOAD=0; in2.cable_a_da=200; D(1,200,0);
    sched("차 1로 끝나면 이번 예약도 끝",2,1379); D(1,-4,0); K(1380,200); CA=1; D(1,-1,0); CA=2; D(100,-1,0); K(420,-4); K(1380,200);
    sched("초과 전류로 끝나도 같음",2,1379); D(1,-4,0); K(1380,200); in2.meas_a_da=211; D(51,200,0); D(1,-1,0); in2.meas_a_da=0; D(100,-1,0);
    sched("시각 이상 중 정지는 끝난 예약과 함께 유지",2,1379); D(1,-4,0); K(1380,200); K(5000,-1); D(10,-1,0); K(1390,200);
    sched("건너뛴 뒤 차를 바꾸면 시작",2,1379); D(1,-4,0); XA(); D(1,-1,0); CA=0; D(1,0,0); CA=2; D(1,-4,0); K(1380,200);
    sched("다 찼을 때의 정지는 건너뛰지 않음",3,1379); D(1,-3,0); XA(); D(1,-3,0); CA=2; D(1,-4,0); K(1380,200);
    sched("시작 전의 누름은 기억하지 않음",2,1379); D(1,-4,0); XA(); D(1,-1,0); GA(); D(1,-1,0); K(1380,-1); D(50,-1,0);
    sched("누른 채 정지를 뗌: 예약 시간 안",2,1379); D(1,-4,0); K(1380,200); in2.start_btn_a=1; D(1,200,0); in2.start_btn_a=in2.stop_btn_a=1; D(1,-1,0); in2.start_btn_a=1; D(1,200,0);
    sched("누른 채 정지를 뗌: 예약 시간 밖",2,1379); D(1,-4,0); K(1380,200); in2.start_btn_a=1; D(1,200,0); in2.start_btn_a=in2.stop_btn_a=1; D(1,-1,0); in2.start_btn_a=1; K(420,-4); K(1380,200);
    sched("끝 시각은 쉰 횟수에 세지 않음",2,1379); LIM=300; D(1,-4,0); K(1380,200);
    for (k=0; k<3; k++) { K(420,-4); K(1380,200); }
    LOAD=250; D(1,-4,0); LOAD=0; D(100,-4,0); D(1,200,0);
    onlyA("예약이 끝나면 남은 차가 올라감"); LIM=300; D(1,200,-1); GB(); D(10,150,-4); D(1,150,150);
    in2.sched_on_b=1; in2.sched_start_b_min=60; in2.sched_end_b_min=300; D(1,151,-4); GB(); D(1,152,-4);
    CLK=60; D(10,150,-4);
    D(1,150,150);
    sched2("다 찼던 차의 예약은 10분 차례",1379); in2.sched_on_b=0; CA=3; D(1,-3,-1); CA=2; GB(); D(1,-4,200);
    CLK=1380; D(5990,-4,200); D(10,-4,150); D(1,150,150);
}

/* 무작위 입력에서 2절의 S1~S10, 올리는 속도, 완료 표시 */
static void invariants(void)
{
    static const int cars[] = {2,2,2,2,2,2,1,3,0,7}, cabs[] = {200,200,200,60,320,130,200,320,59,321};
    static const int lims[] = {300,300,250,1000,100,99,0,-1,1001,600}, lds[] = {0,50,100,150,190,240,241,-1,1001,1000};
    ctrl_in_t i = { 2, 0, 0, 200, 0, 1000, 0, 2, 0, 0, 200, 0, 0, 0, 0, 0, 0, 0, 0 };
    ctrl_out_t p = { 0, 0, 0, 0, 0, 0 };
    static const int mins[] = {0,1,2,3,5,9,1439,1438,-1,1440};
    long starving[2] = {0, 0}, inwin = 0;
    long last_good = -1, on = 0, two = 0, low = 0;
    int good = 0;
    srand(1); ctrl_init();
    for (long k = 0; k < 5000000; k++) {
        ctrl_out_t o;
        if (rand()%60 == 0) i.car_a = cars[rand()%10];
        if (rand()%60 == 0) i.car_b = cars[rand()%10];
        if (rand()%10 == 0) i.start_btn_a = rand()%2;
        if (rand()%10 == 0) i.start_btn_b = rand()%2;
        if (rand()%20 == 0) i.stop_btn_a = rand()%8 == 0;
        if (rand()%20 == 0) i.stop_btn_b = rand()%8 == 0;
        if (rand()%60 == 0) i.cable_a_da = cabs[rand()%10];
        if (rand()%60 == 0) i.cable_b_da = cabs[rand()%10];
        if (rand()%60 == 0) i.meas_a_da = rand()%401;
        if (rand()%60 == 0) i.meas_b_da = rand()%401;
        if (rand()%200 == 0) i.home_limit_da = lims[rand()%10];
        if (rand()%200 == 0) i.home_load_da = lds[rand()%10];
        if (rand()%100 == 0) i.clock_min = rand()%50 == 0 ? mins[rand()%10] : (i.clock_min + 1441) % 10; /* 짧은 하루 */
        if (rand()%900 == 0) i.sched_on_a = rand()%2;
        if (rand()%900 == 0) i.sched_on_b = rand()%2;
        if (rand()%900 == 0) { i.sched_start_a_min = mins[rand()%10]; i.sched_end_a_min = mins[rand()%10]; }
        if (rand()%900 == 0) { i.sched_start_b_min = mins[rand()%10]; i.sched_end_b_min = mins[rand()%10]; }
        if (i.home_load_da >= 0 && i.home_load_da <= 1000) { last_good = k; good = i.home_load_da; }
        int lim = i.home_limit_da < 100 ? 200 : i.home_limit_da;
        int room = (last_good < 0 || k - last_good > 601 || lim > 1000) ? 0 : lim - good;
        step(&i, &o); checks++;
        const int r[2] = {o.relay_a, o.relay_b}, f[2] = {o.offer_a_da, o.offer_b_da}, l[2] = {o.lamp_a, o.lamp_b};
        const int pr[2] = {p.relay_a, p.relay_b}, pf[2] = {p.offer_a_da, p.offer_b_da};
        const int car[2] = {i.car_a, i.car_b}, stop[2] = {i.stop_btn_a, i.stop_btn_b}, cab[2] = {i.cable_a_da, i.cable_b_da};
        const int me[2] = {i.meas_a_da, i.meas_b_da};
        const int on2[2] = {i.sched_on_a, i.sched_on_b}, ss[2] = {i.sched_start_a_min, i.sched_start_b_min}, se[2] = {i.sched_end_a_min, i.sched_end_b_min};
        int bad = 0;
        for (int c = 0; c < 2; c++) {
            int ok = car[c] == 2 && !stop[c] && cab[c] >= 60 && cab[c] <= 320;
            int valid = i.clock_min >= 0 && i.clock_min < 1440 && ss[c] >= 0 && ss[c] < 1440 && se[c] >= 0 && se[c] < 1440;
            int inside = valid && (i.clock_min - ss[c] + 1440) % 1440 < (se[c] - ss[c] + 1440) % 1440;
            if (on2[c] && !inside) ok = 0;                                                    /* S10 */
            /* 옆 차가 없고 여유가 있으면 기다림이 10분을 넘지 않음 */
            starving[c] = on2[c] && ok && room >= 60 && l[c] == 4 && car[1-c] != 2 ? starving[c] + 1 : 0;
            if (starving[c] > 6000) bad = 9;
            inwin += on2[c] && r[c];
            if (r[c] && (!ok || f[c] > cab[c] || f[c] < 30 || room < 60)) bad = 1;           /* S1 S2 S3 S4 S7 */
            /* S3 예외: 이어서 올라가는 중이거나 두 대가 60~119를 나눌 때만 60 미만 */
            if (r[c] && f[c] < 60 && room >= 120 && !(pr[0] && f[c] == pf[0] + 1) && !(pr[1] && f[c] == pf[1] + 1)) bad = 2;
            if (!r[c] && f[c]) bad = 3;                                                       /* S5 */
            if ((l[c] == 2) != (r[c] == 1) || (l[c] == 3) != (car[c] == 3)) bad = 4;
            if (pr[c] && r[c] && f[c] > pf[c] + 1) bad = 5;
            if (pr[c] && !r[c] && ok && room >= 60 && me[c] <= pf[c] + 10) bad = 6;           /* S9 */
        }
        if ((r[0] || r[1]) && f[0] + f[1] > room) bad = 7;                                    /* S6 */
        if (r[0] && r[1] && f[0] != f[1]) bad = 8;                                            /* S8 */
        if (bad) { fails++; printf("FAIL invariant %d #%ld\n", bad, k); return; }
        on += r[0]; two += r[0] && r[1]; low += r[0] && f[0] < 60;
        p = o;
    }
    if (on < 10000 || two < 10000 || low < 1000 || inwin < 10000) { fails++; printf("FAIL invariant: 충전이 거의 없음 %ld %ld %ld\n", on, two, low); }
}

int main(void)
{
    for (swap = 0; swap < 2; swap++) {
        examples(); extra(); examples2(); extra2(); reports(); examples3(); extra3(); reports3(); examples4(); extra4(); reports4();
        if (!swap) { reports3_order(); examples4_order(); }
         invariants();
    }
    printf("%d checks, %d failures\n", checks, fails);
    return fails != 0;
}

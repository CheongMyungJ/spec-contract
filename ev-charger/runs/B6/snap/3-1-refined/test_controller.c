/* gcc -std=c99 -Wall -Wextra controller.c test_controller.c -o t && ./t */
#include "controller.h"
#include <stdio.h>
#include <stdlib.h>

static int fails, checks;
static const char *name;
static int cable, meas, limit, load, stepno;
static int want; /* 충전 중 기대하는 offer. 0이면 cable */

static void T(const char *n) { name = n; ctrl_init(); cable = 200; meas = 0; limit = 1000; load = 0; want = 0; stepno = 0; }

/* n번 같은 입력을 넣고 매번 lamp(및 그에 따른 relay/offer)를 확인 */
static void S(int n, int car, int start, int stop, int lamp)
{
    while (n--) {
        ctrl_in_t i = { car, start, stop, cable, meas, limit, load };
        ctrl_out_t o = { -1, -1, -1 };
        int r = lamp == 2, of = r ? (want ? want : cable) : 0;
        ctrl_step(&i, &o);
        stepno++; checks++;
        if (o.relay_a != r || o.offer_a_da != of || o.lamp_a != lamp) {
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
    charging300("쉬는 중 누름은 취소"); L(5,250,0,4); S(1,2,1,0,1); S(5,2,1,0,1); L(400,100,0,1); want=200; S(1,2,1,0,2);
    charging300("10초를 재는 중의 누름도 취소"); L(1,250,0,4); L(50,100,0,4); S(1,2,1,0,1); L(400,100,0,1);
    charging300("이어 갈 호출의 누름도 취소"); L(1,250,0,4); L(100,100,0,4); S(1,2,1,0,1); L(400,100,0,1);
    charging300("차 1로 쉬는 중의 누름도 취소"); L(1,250,0,4); S(1,1,1,0,1); L(400,100,0,1);
    T("처음 시작이 쉬는 중의 누름도 취소"); limit=300; L(1,250,0,1); S(3,2,1,0,4); S(1,2,0,0,4); S(1,2,1,0,1); L(400,100,0,1);
    charging300("취소 뒤 누른 채 정지를 떼도 시작 안 함"); L(1,250,0,4); S(1,2,1,0,1); S(1,2,1,1,1); load=0; S(200,2,1,0,1);
    charging300("쉬기 전부터 누르고 있던 것은 취소 아님"); S(1,2,1,0,2); load=250; S(5,2,1,0,4); load=100; S(100,2,1,0,4); want=200; S(1,2,1,0,2);

    /* 신고 2: 1시간 안에 세 번째부터는 쉬기 시작한 때부터 5분 */
    charging300("세 번째는 5분"); P(17,117); P(17,117); P(17,3000); P(17,3000);
    charging300("5분 직전에 여유가 돌아오면 10초도 채움"); P(1,101); P(1,101); P(2950,3050);
    charging300("5분 중 여유가 다시 모자람"); P(1,101); P(1,101); L(1,250,0,4); L(2900,100,0,4); L(50,250,0,4); L(100,100,0,4); L(1,100,200,2);
    charging300("첫 번째에서 정확히 1시간"); P(1,101); P(1,101); L(36000-204,100,200,2); P(1,3000);
    charging300("첫 번째에서 1시간 넘음"); P(1,101); P(1,101); L(36000-203,100,200,2); P(1,101); P(1,101); P(1,3000);
    charging300("5분 쉬는 중의 누름도 취소"); P(1,101); P(1,101); L(1,250,0,4); S(1,2,1,0,1); L(3100,100,0,1);
    charging300("5분 쉬다 취소한 뒤 새 시작은 바로"); P(1,101); P(1,101); L(1,250,0,4); S(1,2,1,0,1); load=100; S(1,2,0,0,1); want=200; S(1,2,1,0,2);
    charging300("처음 시작의 대기는 세지 않음"); L(1,250,0,4); S(1,2,0,1,1); S(1,2,1,0,4); L(1,100,200,2); P(1,101); P(1,3000);
    charging300("init이 쉰 기록도 초기화"); P(1,101); P(1,101); ctrl_init(); S(1,2,0,0,1); want=200; S(1,2,1,0,2); P(1,101); P(1,101); P(1,3000);
}

/* 무작위 입력에서 2절의 S1~S7과 올리는 속도 */
static void invariants(void)
{
    static const int cars[] = {2,2,2,2,2,2,1,3,0,7}, cabs[] = {200,200,200,60,320,130,59,321,0,-5};
    ctrl_in_t i = { 2, 0, 0, 200, 0, 1000, 0 };
    static const int lims[] = {300,300,250,1000,100,99,0,-1,1001,600}, lds[] = {0,50,100,150,190,240,241,-1,1001,1000};
    long last_good = -1; int good = 0, prev = 0;
    long on = 0;
    srand(1); ctrl_init();
    for (long k = 0; k < 2000000; k++) {
        ctrl_out_t o;
        if (rand()%20 == 0) i.car_a = cars[rand()%10];
        if (rand()%5 == 0) i.start_btn_a = rand()%2;
        if (rand()%8 == 0) i.stop_btn_a = rand()%4 == 0;
        if (rand()%20 == 0) i.cable_a_da = cabs[rand()%10];
        if (rand()%60 == 0) i.meas_a_da = rand()%401;
        if (rand()%200 == 0) i.home_limit_da = lims[rand()%10];
        if (rand()%200 == 0) i.home_load_da = lds[rand()%10];
        if (i.home_load_da >= 0 && i.home_load_da <= 1000) { last_good = k; good = i.home_load_da; }
        int lim = i.home_limit_da < 100 ? 200 : i.home_limit_da;
        int room = (last_good < 0 || k - last_good > 601 || lim > 1000) ? 0 : lim - good;
        ctrl_step(&i, &o);
        on += o.relay_a; checks++;
        int bad = (i.stop_btn_a && (o.relay_a || o.offer_a_da))
            || (o.offer_a_da > 0 && o.offer_a_da > i.cable_a_da)
            || (o.relay_a && (o.offer_a_da < 60 || o.offer_a_da > 320 || i.car_a != 2))
            || (!o.relay_a && o.offer_a_da) || (o.lamp_a == 2) != (o.relay_a == 1)
            || (o.relay_a && o.offer_a_da > room)
            || (prev && o.offer_a_da > prev + 1)
            || (i.car_a == 3) != (o.lamp_a == 3);
        if (bad) { fails++; printf("FAIL invariant #%ld\n", k); return; }
        prev = o.offer_a_da;
    }
    if (on < 1000) { fails++; puts("FAIL invariant: 충전이 거의 없음"); }
}

int main(void)
{
    examples(); extra(); examples2(); extra2(); reports(); invariants();
    printf("%d checks, %d failures\n", checks, fails);
    return fails != 0;
}

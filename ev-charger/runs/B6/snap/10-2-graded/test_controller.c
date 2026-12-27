/* gcc -std=c99 -Wall -Wextra controller.c test_controller.c -o t && ./t */
#include "controller.h"
#include <stdio.h>
#include <stdlib.h>

static int fails, checks;
static const char *name;
static int cable, meas, limit, load, stepno;
static int swap; /* 1이면 A와 B의 입력과 출력을 바꾸어 넣는다 */
static int want; /* 충전 중 기대하는 offer. 0이면 cable */

static ctrl_out_t last; /* 직전 출력 (바꾸기 전의 A, B 기준) */
static int prev_btn_a, prev_btn_b;
static int key;  /* 정비 열쇠. 리셋(R)은 그 호출에서만 열쇠도 함께 돌린다 */
static int tap;  /* S용: 이번 호출에만 대는 카드 */

static void bad(const char *what)
{
    fails++; printf("FAIL %s%s #%d: %s\n", name, swap ? " (swap)" : "", stepno, what);
}

static void T(const char *n)
{
    name = n; ctrl_init(); cable = 200; meas = 0; limit = 1000; load = 0; want = 0; stepno = 0;
    last = (ctrl_out_t){ .relay_a = 0 }; prev_btn_a = prev_btn_b = 1; tap = 0; key = 0;
}

static void step(const ctrl_in_t *i, ctrl_out_t *o)
{
    if (!swap) { ctrl_step(i, o); }
    else {
        ctrl_in_t j = { i->car_b, i->start_btn_b, i->stop_btn_b, i->cable_b_da, i->meas_b_da,
                        i->home_limit_da, i->home_load_da,
                        i->car_a, i->start_btn_a, i->stop_btn_a, i->cable_a_da, i->meas_a_da, i->clock_min,
                        i->sched_on_b, i->sched_start_b_min, i->sched_end_b_min,
                        i->sched_on_a, i->sched_start_a_min, i->sched_end_a_min, i->card_id,
                        i->leak_b, i->temp_b_dc, i->leak_a, i->temp_a_dc, i->reset_btn,
                        i->solar_on_b, i->solar_on_a, i->solar_spare_da, i->prio_btn_b, i->prio_btn_a,
                        i->saved_ok, i->outage_min,
                        i->saved_lamp_b, i->saved_user_b, i->saved_prio_b, i->saved_fault_b, i->saved_need_reset_b,
                        i->saved_lamp_a, i->saved_user_a, i->saved_prio_a, i->saved_fault_a, i->saved_need_reset_a,
                        i->service_key, i->test_btn_b, i->test_btn_a };
        ctrl_out_t p;
        ctrl_step(&j, &p);
        *o = (ctrl_out_t){ p.relay_b, p.offer_b_da, p.lamp_b, p.relay_a, p.offer_a_da, p.lamp_a, p.card_msg,
                           p.lock_b, p.user_b, p.lock_a, p.user_a,
                           p.fault_b, p.need_reset_b, p.fault_a, p.need_reset_a, p.prio_b, p.prio_a,
                           p.service_on, p.test_on_b, p.test_on_a };
    }
}

/* 9절의 "카드 읽는 법": 인증 없는 커넥터의 시작을 새로 누르는 호출에는 카드를 함께 댄다 (A는 1, B는 2) */
static void auto_card(ctrl_in_t *i)
{
    if (i->card_id == 0 && i->start_btn_a && !prev_btn_a && last.user_a == 0) i->card_id = 1;
    if (i->card_id == 0 && i->start_btn_b && !prev_btn_b && last.user_b == 0) i->card_id = 2;
}
static void after(const ctrl_in_t *i, const ctrl_out_t *o)
{
    prev_btn_a = i->start_btn_a; prev_btn_b = i->start_btn_b;
    /* 시험 중인 커넥터와 정비 모드의 카드 없는 충전은 S11의 예외 */
    if ((o->relay_a && !o->test_on_a && !(o->lock_a && (o->user_a || o->service_on))) ||
        (o->relay_b && !o->test_on_b && !(o->lock_b && (o->user_b || o->service_on)))) bad("S11");
    if ((o->lock_a && o->lamp_a < 2) || (o->lock_b && o->lamp_b < 2)) bad("S13");
    if (o->service_on != (i->service_key != 0) || (!o->service_on && (o->test_on_a || o->test_on_b))) bad("S24");
    if ((o->test_on_a && (!o->relay_a || o->offer_a_da != 60)) || (o->test_on_b && (!o->relay_b || o->offer_b_da != 60))) bad("S25");
    if ((o->fault_a && (o->relay_a || o->offer_a_da || o->lock_a)) ||
        (o->fault_b && (o->relay_b || o->offer_b_da || o->lock_b))) bad("S15");
    if ((o->need_reset_a && !o->fault_a) || (o->need_reset_b && !o->fault_b)) bad("S16");
    if ((o->prio_a && (!o->user_a || o->lamp_a % 2 || o->need_reset_a)) ||
        (o->prio_b && (!o->user_b || o->lamp_b % 2 || o->need_reset_b)) || (o->prio_a && o->prio_b)) bad("S22");
    last = *o;
}

/* n번 같은 입력을 넣고 매번 lamp(및 그에 따른 relay/offer)를 확인 */
static void S(int n, int car, int start, int stop, int lamp)
{
    while (n--) {
        ctrl_in_t i = { .car_a = car, .start_btn_a = start, .stop_btn_a = stop, .cable_a_da = cable, .meas_a_da = meas,
                        .home_limit_da = limit, .home_load_da = load, .card_id = tap };
        ctrl_out_t o;
        int r = lamp == 2, of = r ? (want ? want : cable) : 0;
        tap = 0;
        auto_card(&i); step(&i, &o);
        stepno++; checks++;
        if (o.relay_a != r || o.offer_a_da != of || o.lamp_a != lamp ||
            o.relay_b || o.offer_b_da || o.lamp_b || o.lock_b || o.user_b) {
            fails++;
            printf("FAIL %s #%d: %d/%d/%d, expected %d/%d/%d\n", name, stepno,
                   (int)o.relay_a, (int)o.offer_a_da, (int)o.lamp_a, r, of, lamp);
        }
        after(&i, &o);
    }
}
static void charging(const char *n) { T(n); S(1,0,0,0,0); S(1,2,0,0,1); S(1,2,1,0,2); S(1,2,0,0,2); }
static void done(const char *n) { charging(n); S(1,3,0,0,3); }
static void waiting(const char *n) { T(n); S(1,1,0,0,1); S(1,1,1,0,4); }

static void examples(void)
{
    done("T1");
    charging("T2"); S(1,2,0,1,2); S(1,2,0,0,2);
    charging("T3"); S(1,2,1,0,2); S(1,2,1,1,2); S(1,2,1,0,2);
    charging("T4"); S(1,2,0,1,2); S(1,2,1,1,2); S(1,2,1,0,2);
    T("T5"); S(1,2,0,0,1); S(1,2,1,1,1); S(1,2,1,0,1);
    waiting("T6"); S(1,1,0,0,4); S(1,2,0,0,2);
    waiting("T7"); S(599,1,0,0,4); S(1,2,0,0,2);
    waiting("T8"); S(600,1,0,0,4); S(2,2,0,0,1);
    charging("T9"); S(1,1,0,0,4); S(1,2,0,0,4); S(1,2,1,0,2);
    charging("T10"); S(1,0,0,0,0); S(1,2,0,0,1);
    charging("T11"); cable=130; S(1,2,0,0,2); cable=60; S(1,2,0,0,2); cable=59; S(1,2,0,0,4); cable=200; S(1,2,0,0,4);
    charging("T12"); meas=210; S(100,2,0,0,2);
    charging("T13"); meas=211; S(51,2,0,0,2); S(1,2,0,0,4); meas=0; S(1,2,0,0,4);
    charging("T14"); meas=211; S(51,2,0,0,2); meas=210; S(1,2,0,0,2); meas=211; S(51,2,0,0,2);
    done("T15"); S(1,3,0,0,3); S(1,2,0,0,4); S(1,2,1,0,2);
    T("T16"); S(1,2,1,0,1); S(1,2,0,0,1); S(1,2,1,0,2);
    T("T17"); S(1,0,0,0,0); S(1,0,1,0,0); S(1,2,1,0,1);
    T("T18"); S(1,0,0,0,0); S(1,3,0,0,3); S(1,3,1,0,3); S(1,2,0,0,1);
    charging("T19"); S(1,2,0,1,2); S(1,3,0,1,3); S(1,3,0,0,3);
    done("T20"); S(1,2,0,0,4); S(1,3,0,0,3);
    charging("T21"); meas=211; S(51,2,1,0,2); S(1,2,1,0,4); meas=0; S(1,2,1,1,4); S(1,2,1,0,4);
    charging("T22"); S(1,2,1,0,2); S(1,2,1,1,2); S(1,3,1,1,3); S(1,2,1,1,4); S(1,2,1,0,4);
    waiting("T23"); S(1,1,1,1,1); S(1,1,1,0,4); S(1,2,1,0,2);
    done("T24"); S(1,0,0,0,0); S(1,2,0,0,1);
}

static void extra(void)
{
    waiting("새 누름은 60초를 다시 잰다"); S(500,1,0,0,4); S(1,1,1,0,4); S(600,1,0,0,4); S(1,1,0,0,1);
    waiting("601번 뒤의 새 누름은 유효"); S(600,1,0,0,4); S(1,2,1,0,2);
    waiting("재시작도 60초를 다시 잰다"); S(500,1,1,0,4); S(1,1,1,1,1); S(1,1,1,0,4); S(600,1,1,0,4); S(1,1,1,0,1);
    charging("충전이 끝나는 호출의 누름은 버림"); S(1,1,1,0,4); S(1,1,1,0,4);
    waiting("정지 중 시작을 뗐다 누름"); S(1,1,1,1,1); S(1,1,0,1,1); S(1,1,1,1,1); S(1,1,1,0,1);
    waiting("정지를 떼는 호출의 새 누름"); S(1,1,0,0,4); S(1,1,0,1,1); S(1,1,1,0,4);
    waiting("정지와 시작이 같은 호출"); S(1,1,0,0,4); S(1,1,1,1,1); S(1,1,1,0,1);
    waiting("정지 중 케이블 이상"); S(1,1,1,1,1); cable=0; S(1,1,1,1,1); cable=200; S(2,1,1,0,1);
    waiting("정지 중 차 빠짐"); S(1,1,1,1,1); S(1,0,1,1,0); S(1,1,1,1,1); S(1,1,1,0,1);
    waiting("떼는 호출에 케이블 이상"); S(1,1,1,1,1); cable=321; S(1,1,1,0,1); cable=200; S(1,1,1,0,1);
    waiting("재시작은 되풀이해도 된다"); S(9,1,1,1,1); S(1,1,1,0,4); S(1,1,1,1,1); S(1,1,1,0,4); S(1,2,1,0,2);
    charging("정의되지 않은 차 상태"); S(1,4,0,0,0); S(1,-1,0,0,0); S(1,2,0,0,1);
    charging("케이블 경계"); cable=320; want=201; S(1,2,0,0,2); cable=321; S(1,2,0,0,4);
    waiting("케이블 이상이면 준비 대기 취소"); cable=59; S(1,1,0,0,1); cable=200; S(1,2,0,0,1);
    charging("직전 출력과 비교"); meas=211; S(51,2,0,0,2); cable=320; S(1,2,0,0,4);
    charging("끊긴 뒤 초과 시간 초기화"); meas=300; S(40,2,0,0,2); tap=1; S(1,2,0,0,1); S(1,2,0,0,1); S(1,2,1,0,2); S(51,2,0,0,2); S(1,2,0,0,4);
    charging("init이 모두 초기화"); T("init이 모두 초기화"); S(3,2,1,0,1);
    waiting("버튼은 0이 아니면 눌림"); S(1,1,0,7,1); S(1,1,5,0,4);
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
    charging300("T33"); L(1,250,0,4); S(1,2,0,1,4); L(400,0,0,4);
    charging300("T34"); L(1,250,0,4); S(1,3,0,0,3);
    charging300("T35"); L(1,250,0,4); S(1000,1,0,0,4); load=100; S(200,1,0,0,4); L(1,100,200,2);
    charging300("T36"); L(1,250,0,4); load=100; S(50,1,0,0,4); L(50,100,0,4); L(1,100,200,2);
    charging300("T37"); meas=210; L(100,100,200,2);
    charging300("T38"); meas=211; L(51,100,200,2); L(1,100,0,4); meas=0; L(200,0,0,4);
    charging300("T39"); meas=200; L(1,100,200,2); L(52,150,150,2); L(1,150,0,4);
    charging300("T40"); load=250; S(1,2,1,0,4); S(1,2,1,1,4); S(1,2,1,0,4); load=240; want=60; S(1,2,1,0,2);
    T("T41"); limit=300; load=250; S(1,1,0,0,1); S(1,1,1,0,4); S(700,2,0,0,4); S(700,1,0,0,4); L(1,100,200,2);
    T("T42"); limit=300; L(1,150,0,1); load=-1; want=150; S(1,2,1,0,2);
    charging300("T43"); L(1,241,0,4); L(50,240,0,4); L(50,1001,0,4); L(1,1001,60,2);
    charging("T44"); limit=99; L(1,50,150,2); limit=100; L(1,40,60,2); limit=99; L(1,40,61,2); limit=100; L(1,41,0,4);
    charging("T45"); limit=0; L(1,140,60,2); L(1,141,0,4);
    T("T46"); limit=0; S(1,2,0,0,1); load=50; want=150; S(1,2,1,0,2);
    charging("T47"); limit=-1; L(1,50,150,2); limit=1001; L(1,50,0,4); limit=1000; L(100,50,0,4); L(1,50,200,2);
    charging300("T48"); L(1,241,0,4); S(1,2,1,0,4); L(400,0,0,4); want=200; S(1,2,1,0,2);
    settled300("T49"); for (int k = 0; k < 2; k++) { L(1,250,0,4); L(100,100,0,4); L(1,100,200,2); } L(1,250,0,4); L(2999,100,0,4); L(1,100,200,2);
    T("T50"); limit=300; L(1,250,0,1); S(1,2,1,0,4); S(1,2,0,0,4); S(1,2,1,0,1); L(400,0,0,1);
}

static void extra2(void)
{
    charging300("쉬는 중 정지 뒤 새 시작은 10초 없음"); L(1,250,0,4); S(1,2,0,1,4); load=100; want=200; S(1,2,1,0,2);
    charging300("여유 대기 중 케이블 이상"); L(1,250,0,4); cable=59; L(1,250,0,4); cable=200; L(200,0,0,4);
    charging300("여유 대기 중 차 빠짐"); L(1,250,0,4); S(1,0,0,0,0); L(200,0,0,1);
    waiting("준비 대기에서 여유 대기, 10초 없음"); limit=300; load=250; S(10,1,0,0,4); S(1,2,0,0,4); S(700,1,0,0,4); L(1,240,60,2);
    waiting("준비 대기 60.1초는 여유가 없어도 취소"); limit=300; load=250; S(600,1,0,0,4); S(1,2,0,0,1);
    T("처음 여유 대기 뒤 충전하다 쉬면 10초"); limit=300; L(1,250,0,1); S(1,2,1,0,4); L(1,100,200,2); L(1,250,0,4); L(100,100,0,4); L(1,100,200,2);
    charging("케이블이 커져도 천천히"); cable=320; for (int k = 201; k <= 320; k++) { want=k; S(1,2,0,0,2); } S(5,2,0,0,2);
    charging("올리는 중에 케이블이 줄면 바로"); cable=320; want=201; S(1,2,0,0,2); cable=80; want=80; S(1,2,0,0,2); cable=320; want=81; S(1,2,0,0,2);
    charging300("초과와 여유 부족이 겹치면 끝남"); meas=211; L(51,100,200,2); L(1,250,0,4); L(200,0,0,4);
    charging300("이상 시간은 정상값에서 초기화"); L(601,-1,200,2); L(1,50,200,2); L(601,-1,200,2); L(1,-1,0,4);
    T("차가 없을 때도 이상 시간을 잰다"); limit=300; load=100; S(1,0,0,0,0); load=-1; S(601,0,0,0,0); S(1,2,0,0,1); S(1,2,1,0,4);
    charging300("이상값 중 한도 변경"); L(1,150,150,2); limit=250; L(1,-1,100,2); limit=300; L(1,-1,101,2);
    charging("init이 부하 기록도 초기화"); T("init이 부하 기록도 초기화"); load=-1; S(1,2,0,0,1); S(1,2,1,0,4);
}

/* 충전 중에 dip번 여유가 모자랐다가 돌아와, 모두 off번 쉰 뒤 이어서 충전 */
static void P(int dip, int off) { L(dip,250,0,4); L(off-dip,100,0,4); L(1,100,200,2); }

static void reports(void)
{
    /* 신고 1: 쉬는 동안의 시작 누름은 취소 */
    settled300("쉬는 중 누름은 취소"); L(5,250,0,4); S(1,2,1,0,4); S(5,2,1,0,4); L(400,100,0,4); want=200; S(1,2,1,0,2);
    settled300("10초를 재는 중의 누름도 취소"); L(1,250,0,4); L(50,100,0,4); S(1,2,1,0,4); L(400,100,0,4);
    settled300("이어 갈 호출의 누름도 취소"); L(1,250,0,4); L(100,100,0,4); S(1,2,1,0,4); L(400,100,0,4);
    settled300("차 1로 쉬는 중의 누름도 취소"); L(1,250,0,4); S(1,1,1,0,4); L(400,100,0,4);
    T("처음 시작이 쉬는 중의 누름도 취소"); limit=300; L(1,250,0,1); S(3,2,1,0,4); S(1,2,0,0,4); S(1,2,1,0,1); L(400,100,0,1);
    settled300("취소 뒤 누른 채 정지를 떼도 시작 안 함"); L(1,250,0,4); S(1,2,1,0,4); S(1,2,1,1,4); load=0; S(200,2,1,0,4);
    settled300("쉬기 전부터 누르고 있던 것은 취소 아님"); S(1,2,1,0,2); load=250; S(5,2,1,0,4); load=100; S(100,2,1,0,4); want=200; S(1,2,1,0,2);

    /* 신고 2: 1시간 안에 세 번째부터는 쉬기 시작한 때부터 5분 */
    settled300("세 번째는 5분"); P(17,117); P(17,117); P(17,3000); P(17,3000);
    settled300("5분 직전에 여유가 돌아오면 10초도 채움"); P(1,101); P(1,101); P(2950,3050);
    settled300("5분 중 여유가 다시 모자람"); P(1,101); P(1,101); L(1,250,0,4); L(2900,100,0,4); L(50,250,0,4); L(100,100,0,4); L(1,100,200,2);
    settled300("첫 번째에서 정확히 1시간"); P(1,101); P(1,101); L(36000-204,100,200,2); P(1,3000);
    settled300("첫 번째에서 1시간 넘음"); P(1,101); P(1,101); L(36000-203,100,200,2); P(1,101); P(1,101); P(1,3000);
    settled300("5분 쉬는 중의 누름도 취소"); P(1,101); P(1,101); L(1,250,0,4); S(1,2,1,0,4); L(3100,100,0,4);
    settled300("5분 쉬다 취소한 뒤 새 시작은 바로"); P(1,101); P(1,101); L(1,250,0,4); S(1,2,1,0,4); load=100; S(1,2,0,0,4); want=200; S(1,2,1,0,2);
    settled300("처음 시작의 대기는 세지 않음"); L(1,250,0,4); S(1,2,0,1,4); S(1,2,1,0,4); L(1,100,200,2); P(1,101); P(1,3000);
    settled300("init이 쉰 기록도 초기화"); P(1,101); P(1,101); T("init이 쉰 기록도 초기화"); limit=300; load=100; S(1,2,0,0,1); want=200; S(1,2,1,0,2); P(1,101); P(1,101); P(1,3000);
}

/* ---- 두 대 (T51부터) ---- */
static ctrl_in_t in2;

/* n번 넣고 두 쪽의 relay/offer/lamp를 확인. offer가 양수면 충전, 아니면 -lamp. 버튼은 한 번 넣고 뗀다 */
static void D(int n, int a, int b)
{
    while (n--) {
        ctrl_out_t o;
        auto_card(&in2); step(&in2, &o);
        stepno++; checks++;
        int ra = a > 0, rb = b > 0;
        if (o.relay_a != ra || o.offer_a_da != (ra ? a : 0) || o.lamp_a != (ra ? 2 : -a) ||
            o.relay_b != rb || o.offer_b_da != (rb ? b : 0) || o.lamp_b != (rb ? 2 : -b)) {
            fails++;
            printf("FAIL %s%s #%d: %d/%d/%d %d/%d/%d, expected %d %d\n", name, swap ? " (swap)" : "", stepno,
                   (int)o.relay_a, (int)o.offer_a_da, (int)o.lamp_a,
                   (int)o.relay_b, (int)o.offer_b_da, (int)o.lamp_b, a, b);
        }
        after(&in2, &o);
        in2.start_btn_a = in2.start_btn_b = in2.stop_btn_a = in2.stop_btn_b = in2.card_id = in2.reset_btn = in2.prio_btn_a = in2.prio_btn_b = in2.test_btn_a = in2.test_btn_b = 0;
        in2.service_key = key;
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
static void C(int card) { in2.card_id = card; }
static void KA(void) { C(1); } /* A 카드 */
static void KB(void) { C(2); } /* B 카드 */

static void both(const char *n)
{
    T(n); in2 = (ctrl_in_t){ .cable_a_da = 200, .cable_b_da = 200, .home_limit_da = 1000 };
    D(1,0,0); CA=CB=2; D(1,-1,-1);
    /* 함께 누르면 B가 30초 늦으므로(신고 3-2) 차례로 누른다 */
    GA(); D(1,200,-1); GB(); D(10,200,-4); D(1,200,200);
}
/* 둘 다 꽂혀 있고 A는 카드 1, B는 카드 2가 인증됨 (T75의 앞 네 호출) */
static void carded(const char *n)
{
    T(n); in2 = (ctrl_in_t){ .car_a = 2, .cable_a_da = 200, .cable_b_da = 200, .home_limit_da = 300 };
    D(1,-1,0); KA(); D(1,-1,0); CB=2; D(1,-1,-1); KB(); D(1,-1,-1);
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
    both("T53"); LIM=300; D(1,150,150); KB(); D(1,151,-1); D(1,152,-1);
    onlyA("T54"); LIM=300; D(1,200,-1); GB(); D(1,150,-4); D(9,150,-4); D(1,150,150);
    onlyA("T55"); LOAD=900; D(1,100,-1); LOAD=0; D(1,101,-1); GB(); D(1,102,-4); for (k=103; k<=111; k++) D(1,k,-4); D(1,112,112); D(1,113,113);
    onlyA("T56"); LIM=300; LOAD=200; D(1,100,-1); GB(); D(1,50,-4); D(9,50,-4); D(1,50,50);
    both("T57"); LIM=300; LOAD=241; D(1,-4,-4); LOAD=240; D(100,-4,-4); D(1,30,30); /* 12A 미만이면 함께 (답변 51) */
    onlyA("T58"); LIM=300; LOAD=250; D(1,-4,-1); LOAD=0; GB(); D(1,-4,200); D(99,-4,200); D(1,-4,150); D(9,-4,150); D(1,150,150);
    both("T59"); in2.meas_a_da=211; D(51,200,200); D(1,-4,200);
    both("T60"); LIM=300; LOAD=250; D(1,-4,-4); CA=1; LOAD=200; D(100,-4,-4); D(1,-4,100); CA=2; D(1,-4,50); D(9,-4,50); D(1,50,50);
    both("T61"); CA=1; D(1,-4,200); GA(); D(1,-4,200); CA=2; in2.cable_b_da=59; D(1,200,-4);
    both("T62"); LIM=300; LOAD=240; D(1,30,30); KB(); D(1,31,-1); for (k=32; k<=59; k++) D(1,k,-1); D(1,60,-1); D(1,60,-1); LOAD=200; D(1,61,-1);
    both("T63"); LIM=300; LOAD=240; D(1,30,30); LOAD=0; for (k=31; k<=61; k++) D(1,k,k);
    onlyA("T64"); LIM=300; D(1,200,-1); GB(); D(1,150,-4); D(4,150,-4); GB(); D(1,150,-4); D(4,150,-4); D(1,150,150);
    both("T65"); LIM=300; LOAD=250; D(1,-4,-4); CA=1; LOAD=0; D(100,-4,-4); D(1,-4,200); CA=2; D(1,-4,150); GA(); D(1,-4,151); D(1,-4,152);
    onlyA("T66"); LIM=300; D(1,200,-1); GB(); D(1,150,-4); KA(); D(1,-1,200);
    both("T67"); LIM=300; LOAD=240; D(1,30,30); in2.meas_a_da=41; D(51,30,30); D(1,-4,31);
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
    both("T73"); LIM=300; LOAD=240; D(1,30,30); KB(); D(1,31,-1); LOAD=0; D(1,32,-1); GB(); D(1,33,-4); for (k=34; k<=42; k++) D(1,k,-4); D(1,43,43); D(1,44,44);
}

static void extra3(void)
{
    int k;
    onlyA("투입 대기 중 정지, 차 1, 차 빠짐, 다 참"); LIM=300;
    GB(); D(1,150,-4); XB(); D(1,151,-1);
    GB(); D(1,150,-4); D(5,150,-4); CB=1; D(1,151,-4); D(1,152,-4); CB=2; D(1,150,-4); D(9,150,-4); D(1,150,150);
    CB=3; D(1,151,-3); CB=2; D(1,152,-4); GB(); D(1,153,-4); CB=0; D(1,154,0);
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
    LIM=300; KB(); D(1,200,-1);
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
    T("T74"); in2 = (ctrl_in_t){ .car_a=2, .car_b=2, .cable_a_da=200, .cable_b_da=200, .home_limit_da=300 };
    D(1,-1,-1); GB(); D(1,-1,200); GA(); D(1,-4,150); D(9,-4,150); D(1,150,150); LOAD=250; D(30,-4,-4); LOAD=0; D(100,-4,-4); D(90,200,-4); D(10,150,-4); D(1,150,150);
    carded("T75"); GA(); GB(); D(1,200,-4); D(289,200,-4); D(10,150,-4); D(1,150,150);
    carded("T76"); GA(); GB(); D(1,200,-4); D(49,200,-4); KA(); D(1,-1,200);
    /* 신고 3-1 */
    for (int bfirst = 0; bfirst < 2; bfirst++) {
        T("함께 쉬다가 A 먼저, 10초 뒤 B"); in2 = (ctrl_in_t){ .car_a=2, .car_b=2, .cable_a_da=200, .cable_b_da=200, .home_limit_da=300 };
        D(1,-1,-1);
        if (bfirst) { GB(); D(1,-1,200); GA(); D(1,-4,150); D(9,-4,150); }
        else        { GA(); D(1,200,-1); GB(); D(1,150,-4); D(9,150,-4); }
        D(1,150,150); LOAD=250; D(30,-4,-4); LOAD=0; D(100,-4,-4);
        D(90,200,-4); D(10,150,-4); D(5,150,150);
    }
    both("차례를 기다리다 A가 끝나면 B는 바로"); LIM=300; LOAD=250; D(1,-4,-4); LOAD=0; D(100,-4,-4); D(20,200,-4); KA(); D(1,-1,200);
    both("차례를 기다리는 중의 시작은 쉬던 요청을 취소"); LIM=300; LOAD=250; D(1,-4,-4); LOAD=0; D(100,-4,-4); D(20,200,-4); GB(); D(1,200,-4); D(200,200,-4);
    both("차례 중 다시 쉬면 처음부터 A 먼저"); LIM=300; LOAD=250; D(1,-4,-4); LOAD=0; D(100,-4,-4); D(20,200,-4); LOAD=250; D(1,-4,-4); LOAD=0; D(100,-4,-4); D(90,200,-4); D(10,150,-4); D(1,150,150);
    both("둘 다 긴 쉼이어도 A 먼저"); LIM=300; D(1,150,150);
    for (k=0; k<3; k++) { LOAD=250; D(1,-4,-4); LOAD=0; D(k<2 ? 100 : 2999,-4,-4); D(90,200,-4); D(10,150,-4); D(1,150,150); }
    /* 신고 3-2 */
    carded("함께 누르면 B는 30초 뒤"); GA(); GB(); D(1,200,-4); D(100,200,-4); GB(); D(1,200,-4); D(188,200,-4); D(10,150,-4); D(5,150,150);
    carded("30초 중 A 정지"); GA(); GB(); D(50,200,-4); KA(); D(1,-1,200);
    carded("30초 중 B 정지"); GA(); GB(); D(50,200,-4); XB(); D(400,200,-1); GB(); D(10,150,-4); D(1,150,150);
    carded("30초 중 여유가 모자람"); GA(); GB(); D(50,200,-4); LOAD=250; D(1,-4,-4); LOAD=0; D(100,-4,-4); D(139,200,-4); D(10,150,-4); D(1,150,150);
}

static void reports3(void)
{
    both("T77"); LIM=400; in2.meas_a_da=in2.meas_b_da=200; D(60,200,200); in2.meas_b_da=210; D(100,200,200); in2.meas_b_da=250; D(1,200,-4); in2.meas_b_da=0; D(1,200,-4);
    both("T78"); LIM=400; in2.meas_a_da=in2.meas_b_da=200; D(1,200,200); LOAD=100; D(52,150,150); D(1,-4,-4);
    both("T79"); LIM=400; CA=3; D(50,-3,200); CA=2; D(1,-4,200); GA(); D(1,-4,200); D(5999,-4,200); D(1,200,200);
    /* 신고 3-3 */
    both("합이 한도를 넘게 쓴 차만 바로 끊음"); LIM=400; in2.meas_a_da=in2.meas_b_da=200; D(60,200,200);
    in2.meas_b_da=250; D(1,200,-4); in2.meas_b_da=0; D(100,200,-4);
    both("1.0A까지는 바로 끊지 않음"); LIM=400; in2.meas_a_da=200; in2.meas_b_da=210; D(100,200,200); in2.meas_b_da=211; D(1,200,-4);
    both("합이 한도 안이면 5초"); LIM=400; in2.meas_a_da=150; in2.meas_b_da=250; D(51,200,200); D(1,200,-4);
    both("전류를 낮춘 직후에는 5초"); LIM=400; in2.meas_a_da=in2.meas_b_da=200; D(1,200,200); LOAD=100; D(52,150,150); D(1,-4,-4);
    both("낮춘 직후라도 낮추기 전보다 더 쓰면 바로"); LIM=400; in2.meas_a_da=in2.meas_b_da=200; D(1,200,200); LOAD=100; D(3,150,150); in2.meas_a_da=150; in2.meas_b_da=211; D(1,151,-4);
    onlyA("끼어든 차 때문에 줄이는 중이면 5초"); LIM=300; in2.meas_a_da=200; D(1,200,-1); GB(); D(10,150,-4); in2.meas_b_da=0; D(1,150,150); in2.meas_b_da=150; D(20,150,150); in2.meas_a_da=150; D(100,150,150);
    /* 신고 3-4 */
    for (int c = 0; c < 6; c++) {
        both("다 찼던 차는 10분 뒤 끼어듦"); LIM=400; CA=3; D(50,-3,200); CA=2; D(5,-4,200); GA(); D(1000,-4,200);
        if (c == 0) { GA(); D(4990,-4,200); LIM=300; D(10,-4,150); D(5,150,150); }        /* 누름은 무시 */
        if (c == 1) { KB(); D(1,200,-1); D(1,200,-1); GB(); D(10,200,-4); D(1,200,200); }                /* B가 끝나면 바로 */
        if (c == 2) { LOAD=350; D(1,-4,-4); LOAD=0; D(100,-4,-4); D(4889,-4,200); D(10,-4,200); D(1,200,200); }
        if (c == 3) { XA(); D(1,-4,200); GA(); D(6000,-4,200); D(1,200,200);                /* 다시 누르면 다시 10분 */
                      KA(); D(2,-1,200); GA(); D(10,-4,200); D(1,200,200); }                /* 충전한 뒤에는 1초 */
        if (c == 4) { CA=0; D(1,0,200); CA=2; D(1,-1,200); GA(); D(10,-4,200); D(1,200,200); } /* 다른 차 */
        if (c == 5) { CA=1; D(10,-4,200); CA=2; D(4990,-4,200); D(1,200,200); }
    }
    both("혼자면 다 찼던 차도 바로"); CA=CB=3; D(1,-3,-3); CA=2; D(1,-4,-3); GA(); D(1,200,-3);
}

/* ---- 예약 (T80부터) ---- */
#define CLK  in2.clock_min
#define ONA  in2.sched_on_a
static void sched(const char *n, int car, int clk)
{
    T(n); in2 = (ctrl_in_t){ .car_a = car, .cable_a_da = 200, .cable_b_da = 200, .home_limit_da = 1000, .clock_min = clk,
                             .sched_on_a = 1, .sched_start_a_min = 1380, .sched_end_a_min = 420 };
}
/* 예약 예시의 "앞 준비": 버튼 없이 한 번, 시작과 카드를 더해 한 번. 출력은 보지 않는다 */
static void prep(void)
{
    for (int k = 0; k < 3; k++) {
        ctrl_out_t o;
        if (k == 2 && !CB) break;
        if (k == 1) GA();
        if (k == 2) GB();
        auto_card(&in2); step(&in2, &o); stepno++; after(&in2, &o);
        in2.start_btn_a = in2.start_btn_b = in2.card_id = 0;
    }
}
static void bk(const char *n, int car, int clk) { sched(n, car, clk); prep(); }
static void sched2(const char *n, int clk)
{
    sched(n, 2, clk); CB = 2; LIM = 300;
    in2.sched_on_b = 1; in2.sched_start_b_min = 1380; in2.sched_end_b_min = 420;
}
static void bk2(const char *n, int clk) { sched2(n, clk); prep(); }
/* 시각을 바꾸고 A만 한 번 확인 */
static void K(int clk, int a) { CLK = clk; D(1,a,0); }

static void examples4(void)
{
    sched("T80",0,1379); D(1,0,0); CA=2; GA(); D(1,-4,0); K(1380,200); K(1439,200); K(0,200); K(419,200); K(420,-4); K(1380,200);
    bk("T81",2,720); D(1,-4,0); GA(); D(1,-4,0); D(1,-4,0); CA=3; D(1,-3,0); CA=0; D(1,0,0);
    sched("T82",2,720); ONA=0; D(1,-1,0); GA(); D(1,200,0); ONA=1; D(1,-4,0); ONA=0; D(1,200,0);
    bk("T83",2,1379); D(1,-4,0); K(1380,200); KA(); D(1,-1,0); D(100,-1,0); GA(); D(1,200,0); K(420,-4); XA(); D(1,-4,0); D(1,-4,0); K(1380,-4); K(420,-4); K(1380,200);
    bk("T84",1,1379); D(1,-4,0); CLK=1380; D(6000,-4,0); CA=2; D(1,200,0);
    sched("T85",2,1379); LIM=300; LOAD=250; prep(); D(1,-4,0); CLK=1380; D(10000,-4,0); LOAD=100; D(100,-4,0); D(1,200,0);
    sched("T86",0,60); D(1,0,0); CA=2; D(1,-1,0); KA(); D(1,200,0); D(1,200,0); KA(); D(1,-1,0); CA=0; D(1,0,0); CA=2; D(1,-1,0); KA(); D(1,200,0);
    bk("T87",2,1379); D(1,-4,0); K(1380,200); CA=3; D(1,-3,0); CA=2; D(1,-4,0); K(420,-4); K(1380,200);
    bk("T88",2,1379); D(1,-4,0); K(1380,200); ONA=0; D(1,200,0); K(420,200);
    sched("T89",2,59); in2.sched_start_a_min=60; in2.sched_end_a_min=300; prep(); D(1,-4,0); K(60,200); K(299,200); K(300,-4);
    sched("T90",2,600); in2.sched_start_a_min=in2.sched_end_a_min=600; prep(); D(1,-1,0); GA(); D(1,-1,0);
    bk("T91",2,1379); D(1,-4,0); K(1380,200); K(1440,-4); K(1381,200); KA(); D(1,-1,0); K(-1,-1); K(1382,-1);
    sched("T92",2,1379); in2.cable_a_da=0; prep(); D(1,-1,0); K(1380,-1); in2.cable_a_da=200; D(1,200,0); in2.cable_a_da=0; D(1,-4,0); in2.cable_a_da=200; D(1,-4,0);
    sched("T94",2,60); D(1,-1,0); D(6000,-1,0); GA(); D(1,200,0); K(420,-4); K(1380,200);
    bk("T95",2,1379); D(1,-4,0); XA(); D(1,-1,0); D(1,-1,0); K(1380,-1); GA(); D(1,200,0); K(420,-4);
    bk("T96",2,1379); D(1,-4,0); K(1380,200); KA(); D(1,-1,0); ONA=0; D(1,-1,0); ONA=1; D(1,-1,0);
    sched("T97",2,1379); ONA=0; D(1,-1,0); K(1380,-1); ONA=1; KA(); D(1,200,0);
    sched("T98",2,1379); LIM=300; LOAD=250; prep(); D(1,-4,0); K(1380,-4); GA(); D(1,-1,0); LOAD=0; D(400,-1,0);
    bk("T99",2,1379); D(1,-4,0); K(1380,200); K(-1,-4); XA(); D(1,-4,0); K(1381,-4);
    bk("T100",2,1379); D(1,-4,0); XA(); K(1380,-1); XA(); K(420,-1); D(1,-4,0); K(1380,200);
    sched2("T103",1379); LOAD=250; prep(); D(1,-4,-4); CLK=1380; D(1,-4,-4); LOAD=181; D(100,-4,-4); D(1,59,59);
    both("T105"); LIM=300; LOAD=241; D(1,-4,-4); LOAD=181; D(100,-4,-4); D(1,59,59);
}
static void examples4_order(void)
{
    bk2("두 예약을 함께 끄면 함께 누른 것과 같음",720); D(5,-4,-4); in2.sched_on_a=in2.sched_on_b=0; D(290,200,-4); D(10,150,-4); D(1,150,150);
    bk2("T93",1379); D(1,-4,-4); CLK=1380; D(1,200,-4); D(289,200,-4); D(10,150,-4); D(1,150,150);
    sched2("T101",1379); LOAD=250; prep(); D(1,-4,-4); CLK=1380; D(1,-4,-4); LOAD=0; D(100,-4,-4); D(90,200,-4); D(10,150,-4); D(1,150,150);
    sched2("T102",1379); LOAD=250; prep(); D(1,-4,-4); CLK=1380; D(1,-4,-4); LOAD=180; D(100,-4,-4); D(90,120,-4); D(10,60,-4); D(1,60,60);
    both("T104"); LIM=300; LOAD=241; D(1,-4,-4); LOAD=180; D(100,-4,-4); D(90,120,-4); D(10,60,-4); D(1,60,60);
    /* A는 충전하다가 쉬고 B는 예약 요청 (답변 51) */
    sched2("한 대는 쉬는 중, 한 대는 예약 요청",1379); in2.sched_on_a=0; D(1,-1,-1); GB(); D(1,-1,-4); GA(); D(1,200,-4);
    LOAD=250; D(1,-4,-4); CLK=1380; D(5,-4,-4); LOAD=0; D(100,-4,-4); D(90,200,-4); D(10,150,-4); D(1,150,150);
    /* 30초 차례가 남았어도 함께 쉬다가 12A 미만으로 돌아오면 함께 */
    bk2("30초 차례 중 쉬다가 12A 미만",1379); D(1,-4,-4); CLK=1380; D(20,200,-4); LOAD=250; D(1,-4,-4); LOAD=200; D(100,-4,-4); D(1,50,50);
    carded("예약과 시작 누름이 같은 호출"); CLK=1379; ONA=1; in2.sched_start_a_min=1380; in2.sched_end_a_min=420; D(1,-1,-1); CLK=1380; GB(); D(290,200,-4); D(10,150,-4); D(1,150,150);
}

/* 요청 4 뒤의 신고 1: 시작 시각을 기다리던 차의 예약을 끄면 바로 충전 */
static void reports4(void)
{
    bk("기다리던 예약을 끔",2,720); D(50,-4,0); ONA=0; D(100,200,0); KA(); D(1,-1,0); D(50,-1,0);
    bk("끄면서 시각 값도 지움",2,720); D(5,-4,0); ONA=0; in2.sched_start_a_min=in2.sched_end_a_min=0; D(5,200,0);
    bk("끄는 호출에 시작 시각이 됨",2,1379); D(5,-4,0); ONA=0; K(1380,200);
    bk("건너뛰기로 했으면 시작 안 함",2,720); D(5,-4,0); XA(); D(5,-1,0); ONA=0; D(50,-1,0);
    bk("끄는 호출에 정지",2,720); D(5,-4,0); ONA=0; XA(); D(50,-1,0);
    sched("예약 시간이 없던 예약을 끔",2,720); in2.sched_end_a_min=1380; prep(); D(5,-1,0); ONA=0; D(50,-1,0);
    bk("다 찬 차",3,720); D(5,-3,0); ONA=0; D(5,-3,0); CA=2; D(50,-1,0);
    bk("준비 안 된 차는 60초 기다림",1,720); D(5,-4,0); ONA=0; D(601,-4,0); D(1,-1,0);
    bk("준비 안 된 차가 준비됨",1,720); D(5,-4,0); ONA=0; D(50,-4,0); CA=2; D(1,200,0);
    sched("여유가 모자라면 기다림",2,720); LIM=300; LOAD=250; prep(); D(5,-4,0); ONA=0; D(50,-4,0); LOAD=0; D(1,200,0);
    bk("다시 켜면 끊음",2,720); D(5,-4,0); ONA=0; D(5,200,0); ONA=1; D(5,-4,0);
    sched2("옆 차가 충전 중이면 1초 뒤",720); in2.sched_on_b=0; prep(); D(5,-4,200); ONA=0; D(10,-4,150); D(5,150,150);
}

static void extra4(void)
{
    int k;
    bk("예약 준비 대기 중 끄면 60초를 새로 잼",1,1379); D(1,-4,0); CLK=1380; D(3000,-4,0); ONA=0; D(601,-4,0); D(1,-1,0);
    sched("끝난 예약에서 누른 시작은 60초",1,60); D(1,-1,0); GA(); D(601,-4,0); D(1,-1,0);
    bk("예약 준비 대기 중 누름도 예약 요청",1,1379); D(1,-4,0); CLK=1380; D(5,-4,0); GA(); D(700,-4,0);
    LIM=300; LOAD=250; CA=2; D(5,-4,0); LOAD=0; D(100,-4,0); D(1,200,0);
    bk("시작 시각에 여유가 막 돌아왔으면 바로",2,1379); LIM=300; LOAD=250; D(1,-4,0); LOAD=0; K(1380,200);
    bk("예약 요청이 쉬는 중 끝 시각",2,1379); LIM=300; D(1,-4,0); K(1380,200); LOAD=250; D(5,-4,0); K(420,-4); LOAD=0; D(200,-4,0); K(1380,200);
    sched("쉬는 중 케이블 이상은 다시 시작",2,1379); LIM=300; LOAD=250; prep(); D(1,-4,0); K(1380,-4); in2.cable_a_da=0; D(1,-1,0); LOAD=0; in2.cable_a_da=200; D(1,200,0);
    bk("차 1로 끝나면 이번 예약도 끝",2,1379); D(1,-4,0); K(1380,200); CA=1; D(1,-4,0); CA=2; D(100,-4,0); K(420,-4); K(1380,200);
    bk("초과 전류로 끝나도 같음",2,1379); D(1,-4,0); K(1380,200); in2.meas_a_da=211; D(51,200,0); D(1,-4,0); in2.meas_a_da=0; D(100,-4,0);
    bk("시각 이상 중 정지는 끝난 예약과 함께 유지",2,1379); D(1,-4,0); K(1380,200); K(5000,-4); D(10,-4,0); K(1390,200);
    bk("건너뛴 뒤 차를 바꾸면 시작",2,1379); D(1,-4,0); XA(); D(1,-1,0); CA=0; D(1,0,0); CA=2; D(1,-1,0); GA(); D(1,-4,0); K(1380,200);
    bk("다 찼을 때의 정지는 건너뛰지 않음",3,1379); D(1,-3,0); XA(); D(1,-3,0); CA=2; D(1,-1,0); GA(); D(1,-4,0); K(1380,200);
    bk("시작 전의 누름은 기억하지 않음",2,1379); D(1,-4,0); XA(); D(1,-1,0); GA(); D(1,-1,0); K(1380,-1); D(50,-1,0);
    bk("누른 채 정지를 뗌: 예약 시간 안",1,1379); D(1,-4,0); K(1380,-4); in2.start_btn_a=1; D(1,-4,0); in2.start_btn_a=in2.stop_btn_a=1; D(1,-1,0); in2.start_btn_a=1; D(1,-4,0); CA=2; D(1,200,0);
    bk("누른 채 정지를 뗌: 예약 시간 밖",1,1379); D(1,-4,0); K(1380,-4); in2.start_btn_a=1; D(1,-4,0); in2.start_btn_a=in2.stop_btn_a=1; D(1,-1,0); in2.start_btn_a=1; K(420,-4); CA=2; K(1380,200);
    bk("끝 시각은 쉰 횟수에 세지 않음",2,1379); LIM=300; D(1,-4,0); K(1380,200);
    for (k=0; k<3; k++) { K(420,-4); K(1380,200); }
    LOAD=250; D(1,-4,0); LOAD=0; D(100,-4,0); D(1,200,0);
    onlyA("예약이 끝나면 남은 차가 올라감"); LIM=300; D(1,200,-1); GB(); D(10,150,-4); D(1,150,150);
    in2.sched_on_b=1; in2.sched_start_b_min=60; in2.sched_end_b_min=300; D(1,151,-4); GB(); D(1,152,-4);
    CLK=60; D(10,150,-4);
    D(1,150,150);
    carded("다 찼던 차의 예약은 10분 차례"); CLK=1379; ONA=1; in2.sched_start_a_min=1380; in2.sched_end_a_min=420; CA=3; D(1,-3,-1); CA=2; GB(); D(1,-1,200);
    CLK=1380; D(5990,-4,200); D(10,-4,150); D(1,150,150);
}

/* ---- 카드와 잠금 (T106부터). 카드는 적은 대로만 댄다 ---- */
/* 한 번 넣고 A의 relay/offer/lamp/lock/user와, 음수가 아니면 안내를 확인. auto_card는 쓰지 않는다 */
static void E(int n, int a, int lock, int user, int msg)
{
    while (n--) {
        ctrl_out_t o;
        step(&in2, &o); stepno++; checks++;
        int ra = a > 0;
        if (o.relay_a != ra || o.offer_a_da != (ra ? a : 0) || o.lamp_a != (ra ? 2 : -a) || o.lock_a != lock ||
            (user >= 0 && o.user_a != user) || (msg >= 0 && o.card_msg != msg)) {
            fails++;
            printf("FAIL %s%s #%d: %d/%d/%d/%d/%d msg %d, expected %d/%d/%d msg %d\n", name, swap ? " (swap)" : "", stepno,
                   (int)o.relay_a, (int)o.offer_a_da, (int)o.lamp_a, (int)o.lock_a, (int)o.user_a, (int)o.card_msg, a, lock, user, msg);
        }
        after(&in2, &o);
        in2.start_btn_a = in2.start_btn_b = in2.stop_btn_a = in2.stop_btn_b = in2.card_id = in2.reset_btn = in2.prio_btn_a = in2.prio_btn_b = in2.test_btn_a = in2.test_btn_b = 0;
        in2.service_key = key;
    }
}
/* 직전 호출의 B 출력을 확인 */
static void B(int b, int lock, int user)
{
    checks++;
    if (last.relay_b != (b > 0) || last.offer_b_da != (b > 0 ? b : 0) || last.lamp_b != (b > 0 ? 2 : -b) ||
        last.lock_b != lock || last.user_b != user) bad("B 출력");
}
static void plain(const char *n, int car)
{
    T(n); in2 = (ctrl_in_t){ .car_a = car, .cable_a_da = 200, .cable_b_da = 200, .home_limit_da = 1000 };
}
static void card1(const char *n) { plain(n,0); E(1,0,0,0,0); CA=2; E(1,-1,0,0,0); C(1); E(1,-1,0,1,1); GA(); E(1,200,1,1,1); }

static void examples5(void)
{
    int k;
    plain("T106",2); E(1,-1,0,0,0); GA(); E(1,-1,0,0,0); C(99); E(1,-1,0,0,2); GA(); E(1,-1,0,0,2);
    plain("T107",2); E(1,-1,0,0,0); C(1); E(1,-1,0,1,1); GA(); E(1,200,1,1,1); C(1); E(1,-1,0,0,1); GA(); E(1,-1,0,0,1);
    plain("T108",2); E(1,-1,0,0,0); C(1); E(1,-1,0,1,1); E(5999,-1,0,1,-1); GA(); E(1,200,1,1,0);
    plain("T109",2); E(1,-1,0,0,0); C(1); E(1,-1,0,1,1); E(6000,-1,0,1,-1); GA(); E(1,-1,0,0,0);
    card1("T110"); XA(); E(1,200,1,1,1); C(2); E(1,200,1,1,1); C(99); E(1,200,1,1,2);
    card1("T111"); CA=3; E(1,-3,1,1,-1); C(2); E(1,-3,1,1,1); C(1); E(1,-3,0,1,1); CA=0; E(1,0,0,0,1);
    card1("T112"); LIM=300; LOAD=241; E(1,-4,1,1,-1); GA(); E(1,-4,1,1,-1); LOAD=0; E(200,-4,1,1,-1); GA(); E(1,200,1,1,0);
    card1("T113"); in2.meas_a_da=211; E(51,200,1,1,-1); E(1,-4,1,1,0); in2.meas_a_da=0; GA(); E(1,200,1,1,0);
    card1("T114"); CA=0; E(1,0,0,0,-1); CA=2; E(1,-1,0,0,-1); GA(); E(1,-1,0,0,-1);
    plain("T115",1); E(1,-1,0,0,0); C(1); E(1,-1,0,1,1); GA(); E(1,-4,0,1,1); C(1); E(1,-1,0,0,1); CA=2; E(1,-1,0,0,1);
    sched("T116",2,1379); E(1,-1,0,0,0); C(1); E(1,-1,0,1,1); GA(); E(1,-4,0,1,1); CLK=1380; E(1,200,1,1,1); CLK=420; E(1,-4,1,1,1); CLK=1380; E(1,200,1,1,1);
    sched("T117",2,1379); E(1,-1,0,0,0); CLK=1380; E(1,-1,0,0,0); ONA=0; E(1,-1,0,0,0);
    sched("T118",2,720); E(1,-1,0,0,0); C(1); E(1,-1,0,1,1); GA(); E(1,-4,0,1,1); ONA=0; E(1,200,1,1,1);
    plain("T120",2); CB=2; E(1,-1,0,0,0); B(-1,0,0); C(1); E(1,-1,0,0,1); B(-1,0,0); GA(); E(1,200,1,1,1); B(-1,0,0); C(1); E(1,-1,0,0,1); B(-1,0,0); GB(); E(1,-1,0,0,1); B(-1,0,0);
    sched("T121",2,1379); E(1,-1,0,0,0); C(1); E(1,-1,0,1,1); CLK=1380; E(1,200,1,1,1);
    sched("T123",2,1379); E(1,-1,0,0,0); C(1); E(1,-1,0,1,1); GA(); E(1,-4,0,1,1); CLK=1380; E(1,200,1,1,1); C(1); E(1,-1,0,0,1); CLK=420; E(1,-4,0,0,1); CLK=1380; E(1,200,1,1,1);
    plain("T124",0); E(1,0,0,0,0); C(1); E(1,0,0,0,1); CA=2; E(1,-1,0,1,1); GA(); E(1,200,1,1,1);
    plain("T125",0); E(1,0,0,0,0); for (k=0;k<50;k++) { C(99); E(1,0,0,0,2); } E(30,0,0,0,2); E(1,0,0,0,0);
    card1("T126"); XA(); LIM=1000; E(1,200,1,1,-1); LIM=300; LOAD=241; XA(); E(1,-4,1,1,-1); LOAD=0; for (k=0;k<100;k++) { XA(); E(1,-4,1,1,-1); } XA(); E(1,200,1,1,-1);
    card1("T127"); CA=3; E(1,-3,1,1,-1); C(1); E(1,-3,0,1,1); E(6000,-3,0,1,-1); E(1,-3,0,0,0); CA=2; E(1,-1,0,0,0); GA(); E(1,-1,0,0,0); C(1); E(1,-1,0,1,1); GA(); E(1,200,1,1,1);
    card1("T128"); CA=3; E(1,-3,1,1,-1); C(1); E(1,-3,0,1,1); CA=2; E(5999,-1,0,1,-1); GA(); E(1,200,1,1,0); E(6001,200,1,1,0);
    sched("T129",2,1379); E(1,-1,0,0,0); C(1); E(1,-1,0,1,1); GA(); E(1,-4,0,1,1); CLK=1380; E(1,200,1,1,1); CLK=420; E(1,-4,1,1,1); C(1); E(1,-4,0,1,1); E(6001,-4,0,1,-1); CLK=1380; E(1,200,1,1,0);
}
static void examples5_order(void)
{
    plain("T119",2); CB=2; E(1,-1,0,0,0); C(1); E(1,-1,0,0,1); B(-1,0,0); GA(); GB(); E(1,200,1,1,1); B(-1,0,0);
    sched2("T122",1379); E(1,-1,0,0,0); C(1); E(1,-1,0,0,1); B(-1,0,0); CLK=1380; E(1,200,1,1,1); B(-1,0,0);
}

static void extra5(void)
{
    int k;
    plain("카드와 시작이 같은 호출, 버튼이 먼저면 다시",2); E(1,-1,0,0,0); GA(); E(1,-1,0,0,0); C(1); in2.start_btn_a=1; E(1,-1,0,1,1); E(1,-1,0,1,1); GA(); E(1,200,1,1,1);
    plain("계속 대고 있는 카드는 한 번",2); E(1,-1,0,0,0); C(1); E(1,-1,0,1,1); C(1); GA(); E(1,200,1,1,1); for (k=0;k<100;k++) { C(1); E(1,200,1,1,1); }
    plain("같은 카드를 다시 대면 10분을 새로 잼",2); C(1); E(1,-1,0,1,1); E(5000,-1,0,1,-1); C(1); E(1,-1,0,1,1); E(6000,-1,0,1,-1); E(1,-1,0,0,0);
    plain("시작 전에 다른 카드를 대면 바뀜",2); C(1); E(1,-1,0,1,1); C(7); E(1,-1,0,7,1); GA(); E(1,200,1,7,1); C(1); E(1,200,1,7,1);
    plain("대기 카드의 10분은 처음 댄 때부터",0); C(1); E(1,0,0,0,1); E(5990,0,0,0,-1); CA=2; E(10,-1,0,1,-1); E(1,-1,0,0,0);
    plain("범위 밖 카드",2); C(51); E(1,-1,0,0,2); C(-1); E(1,-1,0,0,2); C(50); E(1,-1,0,50,1);
    card1("차가 빠지는 호출의 카드는 다음 차의 것"); CA=0; C(1); E(1,0,0,0,1); CA=2; E(1,-1,0,1,1);
    card1("충전 중 누른 정지는 끊긴 뒤에도 무효"); in2.stop_btn_a=1; in2.start_btn_a=1; E(1,200,1,1,-1); CA=1; XA(); E(1,-4,1,1,-1); CA=2; XA(); GA(); E(1,-4,1,1,-1); E(1,-4,1,1,-1); GA(); E(1,200,1,1,-1);
    card1("쉬는 중 주인 카드는 멈춤, 남의 카드는 아님"); LIM=300; LOAD=250; E(1,-4,1,1,-1); C(3); E(1,-4,1,1,1); C(1); E(1,-1,0,3,1); /* 기다리던 카드 3이 이어받음 */ LOAD=0; E(200,-1,0,3,-1);
    card1("쉬는 중 정지는 취소, 잠금은 남음"); LIM=300; LOAD=250; E(1,-4,1,1,-1); XA(); E(1,-4,1,1,-1); LOAD=0; E(200,-4,1,1,-1); C(1); E(1,-1,0,1,1);
    plain("누른 채 정지 중 카드로 풀고 떼면 다시 확정",1); C(1); E(1,-1,0,1,1); in2.start_btn_a=1; E(1,-4,0,1,1);
    in2.start_btn_a=in2.stop_btn_a=1; E(1,-1,0,1,1); in2.start_btn_a=in2.stop_btn_a=1; C(1); E(1,-1,0,1,1); in2.start_btn_a=1; E(1,-4,0,1,1); CA=2; E(7000,200,1,1,-1);
    plain("카드로 멈춘 호출의 정지는 재시작시키지 않음",1); C(1); E(1,-1,0,1,1); in2.start_btn_a=1; E(1,-4,0,1,1); in2.start_btn_a=in2.stop_btn_a=1; C(1); E(1,-1,0,0,1); in2.start_btn_a=1; E(5,-1,0,0,1);
    sched("확정 전 카드도 예약을 끄면 시작",2,720); C(1); E(1,-1,0,1,1); ONA=0; E(1,200,1,1,1);
    sched("카드 없이 누른 정지도 다음 예약을 건너뜀",2,720); E(1,-1,0,0,0); XA(); E(1,-1,0,0,0); C(1); E(1,-1,0,1,1); GA(); E(1,-1,0,1,1); CLK=1380; E(5,-1,0,1,1); CLK=420; E(1,-4,0,1,1); CLK=1380; E(1,200,1,1,1);
    sched("시작을 안 누른 예약 카드는 10분",2,720); C(1); E(1,-1,0,1,1); E(6000,-1,0,1,-1); E(1,-1,0,0,0); CLK=1380; E(5,-1,0,0,0);
    plain("대기 카드도 10분이 지나면 없어짐",0); C(1); E(1,0,0,0,1); E(6000,0,0,0,-1); E(1,0,0,0,0); CA=2; E(5,-1,0,0,0);
    /* 두 대 */
    plain("카드 한 장은 한 대만",2); CB=2; E(1,-1,0,0,0); C(1); GB(); E(1,-1,0,0,1); B(200,1,1); E(1,-1,0,0,1); GA(); E(1,-1,0,0,1); C(2); E(1,-1,0,2,1); GA(); E(1,-4,0,2,1); B(200,1,1); E(9,-4,0,2,-1); E(1,200,1,2,-1);
    sched("예약 카드를 다른 차에 쓰면 이 예약은 사라짐",2,1379); CB=2; C(1); E(1,-1,0,0,1); GA(); E(1,-4,0,1,1); CLK=1380; E(1,200,1,1,1); C(1); E(1,-1,0,0,1); E(1,-1,0,0,1);
    C(1); GB(); E(1,-1,0,0,1); B(200,1,1); CLK=420; E(1,-1,0,0,1); CLK=1380; E(1,-1,0,0,1);
    sched("예약 카드로 시작하면 같은 대기 카드는 없어짐",2,1379); CB=2; C(1); E(1,-1,0,0,1); GA(); E(1,-4,0,1,1); CLK=1380; E(1,200,1,1,1); C(1); E(1,-1,0,0,1); CLK=420; E(1,-4,0,0,1);
    C(1); E(1,-4,0,0,1); CLK=1380; E(1,200,1,1,1); B(-1,0,0); GB(); E(5,200,1,1,1); B(-1,0,0);
    sched("예약 카드로 시작하면 옆 차의 같은 카드도 없어짐",2,1379); C(1); E(1,-1,0,1,1); GA(); E(1,-4,0,1,1); CLK=1380; E(1,200,1,1,1); C(1); E(1,-1,0,0,1);
    CLK=420; C(2); E(1,-4,0,2,1); CB=2; E(1,-4,0,2,1); B(-1,0,0); E(5000,-4,0,2,-1); C(1); E(1,-4,0,2,1); B(-1,0,1); E(1100,-4,0,-1,-1); B(-1,0,1);
    CLK=1380; E(1,200,1,1,0); B(-1,0,0); GB(); E(5,200,1,1,0); B(-1,0,0);
    sched2("먼저 시작하는 예약이 카드를 가져감",1379); in2.sched_start_a_min=1381; C(1); E(1,-1,0,0,1); CLK=1380; E(1,-1,0,0,1); B(200,1,1);
    card1("init은 잠금과 카드를 모두 지움"); C(2); ctrl_init(); E(1,-1,0,2,1);
}

/* ---- 고장과 과열 (T130부터) ---- */
#define LEAK in2.leak_a
#define TEMP in2.temp_a_dc
static void R(void) { in2.reset_btn = in2.service_key = 1; }
/* A의 relay/offer/lamp/lock과 fault/need_reset */
static void F(int n, int a, int lock, int fault, int need)
{
    while (n--) {
        E(1, a, lock, -1, -1); checks++;
        if (last.fault_a != fault || last.need_reset_a != need) {
            fails++;
            printf("FAIL %s%s #%d: fault %d/%d, expected %d/%d\n", name, swap ? " (swap)" : "", stepno,
                   (int)last.fault_a, (int)last.need_reset_a, fault, need);
        }
    }
}
/* "고장 한 번": during는 고장 중의 표시등, back은 복귀한 호출의 기대값 */
static void once(int during, int back, int lock) { LEAK=1; F(1,during,0,1,0); LEAK=0; F(600,during,0,1,0); F(1,back,lock,0,0); }
static void prio_is(int u) { checks++; if (last.prio_a != u) bad("prio_a"); }
static void user_is(int u) { checks++; if (last.user_a != u) bad("user_a"); }

static void examples6(void)
{
    int k;
    card1("T130"); once(-4,200,1); user_is(1);
    card1("T131"); TEMP=900; F(1,100,1,0,0); TEMP=901; F(1,-4,0,2,0); TEMP=900; F(600,-4,0,2,0); F(1,100,1,0,0);
    card1("T132"); TEMP=800; F(1,200,1,0,0); TEMP=801; F(1,100,1,0,0); TEMP=750; F(1,100,1,0,0); TEMP=749; for (k=101;k<=200;k++) F(1,k,1,0,0); F(1,200,1,0,0);
    card1("T133"); LIM=300; LOAD=200; F(1,100,1,0,0); TEMP=801; F(1,60,1,0,0); LOAD=0; F(1,60,1,0,0); TEMP=749; F(1,61,1,0,0);
    card1("T134"); once(-4,200,1); once(-4,200,1); LEAK=1; F(1,-4,0,1,1); LEAK=0; F(6000,-4,0,1,1); R(); F(1,200,1,0,0);
    card1("T135"); once(-4,200,1); once(-4,200,1); LEAK=1; F(1,-4,0,1,1); R(); F(1,-4,0,1,1); LEAK=0; F(1,-4,0,1,1); R(); F(1,200,1,0,0);
    card1("T136"); LEAK=1; F(1,-4,0,1,0); LEAK=0; F(100,-4,0,1,0); once(-4,200,1);
    card1("T137"); LEAK=1; F(1,-4,0,1,0); XA(); F(1,-1,0,1,0); LEAK=0; F(600,-1,0,1,0); F(1,-1,0,0,0);
    card1("T138"); CA=3; F(1,-3,1,0,0); once(-3,-3,0);
    card1("T139"); LEAK=1; F(1,-4,0,1,0); CA=0; F(1,0,0,1,0); CA=2; F(1,-1,0,1,0); LEAK=0; F(600,-1,0,1,0); F(1,-1,0,0,0);
    both("T140"); LIM=300; D(1,150,150); in2.temp_b_dc=801; D(1,150,75); in2.temp_b_dc=749; D(1,150,76); D(1,150,77);
    both("T141"); LIM=300; D(1,150,150); LEAK=1; D(1,-4,151); LEAK=0; for (k=152;k<752;k++) D(1,-4,k<200?k:200); D(1,-4,150); D(9,-4,150); D(1,150,150);
    card1("T142"); once(-4,200,1); once(-4,200,1); CA=0; F(1,0,0,0,0); CA=2; F(1,-1,0,0,0); C(1); F(1,-1,0,0,0); GA(); F(1,200,1,0,0); LEAK=1; F(1,-4,0,1,0);
    card1("T143"); once(-4,200,1); once(-4,200,1); LEAK=1; F(1,-4,0,1,1); CA=0; LEAK=0; F(1,0,0,1,1); R(); F(1,0,0,0,0);
    plain("T144",0); F(1,0,0,0,0); for (k=0;k<3;k++) once(0,0,0); LEAK=1; F(1,0,0,1,0);
    sched("T145",2,1379); F(1,-1,0,0,0); C(1); F(1,-1,0,0,0); GA(); F(1,-4,0,0,0); once(-4,-4,0); once(-4,-4,0); LEAK=1; F(1,-4,0,1,1);
    LEAK=0; CLK=1380; F(1,-1,0,1,1); R(); F(1,-1,0,0,0); F(100,-1,0,0,0); GA(); F(1,200,1,0,0); CLK=420; F(1,-4,1,0,0); CLK=1380; F(1,200,1,0,0);
    sched("T146",2,1379); F(1,-1,0,0,0); C(1); F(1,-1,0,0,0); GA(); F(1,-4,0,0,0); CLK=1380; F(1,200,1,0,0); once(-4,200,1); once(-4,200,1); LEAK=1; F(1,-4,0,1,1); LEAK=0; F(1,-4,0,1,1); R(); F(1,200,1,0,0);
    card1("T147"); LEAK=1; F(1,-4,0,1,0); GA(); F(1,-4,0,1,0); LEAK=0; F(600,-4,0,1,0); F(1,200,1,0,0);
    card1("T148"); LEAK=1; F(1,-4,0,1,0); LEAK=0; F(600,-4,0,1,0); GA(); F(1,200,1,0,0);
    card1("T149"); LEAK=1; LIM=300; LOAD=250; F(1,-4,0,1,0); LEAK=0; F(600,-4,0,1,0); GA(); F(1,-4,0,0,0); F(1,-4,0,0,0); GA(); F(1,-1,0,0,0); LOAD=0; F(200,-1,0,0,0);
    card1("T150"); once(-4,200,1); once(-4,200,1); LEAK=1; F(1,-4,0,1,1); GA(); F(1,-4,0,1,1); LEAK=0; F(1,-4,0,1,1); R(); F(1,200,1,0,0);
}

static void extra6(void)
{
    int k;
    card1("온도 센서 이상과 누설 우선"); TEMP=-400; F(1,200,1,0,0); TEMP=-401; F(1,-4,0,2,0); LEAK=1; F(1,-4,0,1,0); TEMP=250; LEAK=0; F(600,-4,0,1,0); F(1,200,1,0,0);
    card1("원인이 바뀌어도 한 번으로 셈"); for (k=0;k<4;k++) { LEAK=1; F(1,-4,0,1,0); LEAK=0; F(300,-4,0,1,0); TEMP=901; F(1,-4,0,2,0); TEMP=250; F(300,-4,0,2,0); } F(300,-4,0,2,0); F(1,200,1,0,0);
    card1("전원부터 눌린 리셋, 리셋 대기 전의 리셋은 무시"); LEAK=1; F(1,-4,0,1,0); LEAK=0; R(); F(1,-4,0,1,0); F(599,-4,0,1,0); R(); F(1,200,1,0,0); once(-4,200,1); LEAK=1; F(1,-4,0,1,1);
    R(); F(1,-4,0,1,1); LEAK=0; R(); F(1,-4,0,1,1); F(1,-4,0,1,1); R(); F(1,200,1,0,0); once(-4,200,1); once(-4,200,1); LEAK=1; F(1,-4,0,1,1);
    card1("고장 나는 호출에 차 1이면 끝남"); LEAK=1; CA=1; F(1,-1,0,1,0); LEAK=0; CA=2; F(600,-1,0,1,0); F(100,-1,0,0,0);
    card1("고장 중 차 1은 요청이 남음"); LEAK=1; F(1,-4,0,1,0); LEAK=0; CA=1; F(600,-4,0,1,0); F(50,-4,0,0,0); GA(); F(1,-4,0,0,0); CA=2; F(1,200,1,0,0);
    card1("고장 중 주인 카드는 멈춤"); LEAK=1; F(1,-4,0,1,0); C(1); F(1,-1,0,1,0); user_is(0); LEAK=0; F(600,-1,0,1,0); F(50,-1,0,0,0);
    card1("고장 중 케이블 이상은 요청을 끝냄"); LEAK=1; F(1,-4,0,1,0); in2.cable_a_da=59; F(1,-1,0,1,0); in2.cable_a_da=200; LEAK=0; F(600,-1,0,1,0); F(50,-1,0,0,0);
    plain("고장 중에 시작을 누르면 복귀 뒤 시작",2); C(1); F(1,-1,0,0,0); LEAK=1; GA(); F(1,-4,0,1,0); LEAK=0; F(600,-4,0,1,0); F(1,200,1,0,0);
    card1("init은 고장을 지우고 원인이 있으면 다시 고장"); once(-4,200,1); once(-4,200,1); LEAK=1; F(1,-4,0,1,1); ctrl_init(); F(1,-1,0,1,0); ctrl_init(); LEAK=0; F(1,-1,0,0,0);
    settled300("고장은 쉰 횟수에 세지 않음"); in2 = (ctrl_in_t){ .car_a=2, .cable_a_da=200, .home_limit_da=300, .home_load_da=100 };
    once(-4,200,1); once(-4,200,1); LOAD=250; F(1,-4,1,0,0); LOAD=100; F(100,-4,1,0,0); F(1,200,1,0,0);
    card1("고장과 여유 부족이 같은 호출이면 세지 않고 짧은 쉼"); LIM=300; LOAD=100; F(1,200,1,0,0);
    for (k=0;k<2;k++) { LOAD=250; F(1,-4,1,0,0); LOAD=100; F(100,-4,1,0,0); F(1,200,1,0,0); }
    LOAD=250; LEAK=1; F(1,-4,0,1,0); LOAD=100; LEAK=0; F(600,-4,0,1,0); F(1,200,1,0,0);
    card1("쉬는 중에 고장 나도 여유를 기다린 기록은 남음"); LIM=300; LOAD=250; F(1,-4,1,0,0); LEAK=1; F(1,-4,0,1,0); GA(); F(1,-4,0,1,0); LEAK=0; F(600,-4,0,1,0); GA(); F(1,-1,0,0,0);
    card1("복귀할 때 여유는 10초 이어져 있어야 함"); LIM=300; LEAK=1; F(1,-4,0,1,0); LEAK=0; LOAD=250; F(590,-4,0,1,0); LOAD=100; F(10,-4,0,1,0); F(90,-4,0,0,0); F(1,200,1,0,0);
    sched("예약 시작이 고장으로 늦어짐",2,1379); C(1); F(1,-1,0,0,0); LEAK=1; F(1,-1,0,1,0); CLK=1380; F(5,-4,0,1,0); LEAK=0; F(600,-4,0,1,0); F(1,200,1,0,0);
    sched("고장 중에 끝 시각",2,1379); C(1); F(1,-1,0,0,0); CLK=1380; F(1,200,1,0,0); LEAK=1; F(1,-4,0,1,0); CLK=420; F(1,-4,0,1,0); LEAK=0; F(600,-4,0,1,0); F(5,-4,0,0,0); CLK=1380; F(1,200,1,0,0);
    sched("리셋이 막은 예약에서 리셋 전에 누른 시작은 리셋 뒤 충전",2,1379); C(1); F(1,-1,0,0,0); once(-1,-1,0); once(-1,-1,0); LEAK=1; F(1,-1,0,1,1); LEAK=0; CLK=1380; F(2,-1,0,1,1);
    GA(); F(1,-4,0,1,1); F(9000,-4,0,1,1); R(); F(1,200,1,0,0);
    sched("리셋이 막아도 인증은 확정되고, 새 차에도 남지 않음",2,1379); C(1); F(1,-1,0,0,0); once(-1,-1,0); once(-1,-1,0); LEAK=1; F(1,-1,0,1,1); LEAK=0; CLK=1380; F(7000,-1,0,1,1); user_is(1); R(); F(5,-1,0,0,0);
    CA=0; F(1,0,0,0,0); CA=2; C(1); F(1,200,1,0,0);
    /* 과열 */
    card1("또 절반으로 낮추지 않고 덜 뜨거워도 유지"); TEMP=801; F(5,100,1,0,0); TEMP=760; F(5,100,1,0,0); TEMP=880; F(5,100,1,0,0); LIM=300; LOAD=220; F(1,80,1,0,0); LOAD=0; for (k=81;k<=100;k++) F(1,k,1,0,0); F(5,100,1,0,0);
    card1("낮춤값은 쉬어도 남고 차를 빼면 없어짐"); TEMP=801; F(1,100,1,0,0); LIM=300; LOAD=250; F(1,-4,1,0,0); LOAD=0; F(100,-4,1,0,0); in2.cable_a_da=320; F(1,100,1,0,0);
    CA=0; F(1,0,0,0,0); CA=2; C(1); in2.start_btn_a=1; F(1,150,1,0,0);
    plain("뜨거운 채 시작",2); TEMP=850; F(1,-1,0,0,0); C(1); GA(); F(1,100,1,0,0); TEMP=749; F(1,101,1,0,0);
    card1("홀수의 절반은 버림"); LIM=300; LOAD=149; F(1,151,1,0,0); TEMP=801; F(1,75,1,0,0);
    card1("낮춘 전류를 따르지 않으면 5초 뒤 끊음"); in2.meas_a_da=200; TEMP=801; F(1,100,1,0,0); F(51,100,1,0,0); F(1,-4,1,0,0);
    both("두 대 중 뜨거운 쪽을 5초 봐줌"); LIM=400; in2.meas_a_da=in2.meas_b_da=200; D(5,200,200); in2.meas_a_da=210; TEMP=801; D(52,100,200); D(1,-4,200);
    both("6A 이하로 나누는 중이면 더 낮추지 않음"); LIM=300; LOAD=200; D(1,50,50); TEMP=801; D(5,50,50); LOAD=0; for (k=51;k<=60;k++) D(1,k,k); D(1,60,61); D(1,60,62);
    both("뜨거운 쪽만 남아도, 식은 뒤 끼어들어도"); LIM=300; D(1,150,150); TEMP=801; D(1,75,150); KB(); D(5,75,-1); GB(); D(10,75,-4); D(1,75,150); TEMP=700; D(1,76,150);
    /* 두 대의 고장 */
    onlyA("투입 대기 중 먼저 있던 차가 고장이면 바로"); LIM=300; GB(); D(3,150,-4); LEAK=1; D(1,-4,200);
    onlyA("투입 대기 중 자기 고장"); LIM=300; GB(); D(3,150,-4); in2.leak_b=1; D(1,151,-4); GB(); D(1,152,-4); in2.leak_b=0; for (k=153;k<752;k++) D(1,k<200?k:200,-4);
    D(1,200,-4); D(5,150,-4); GB(); D(1,150,-4); D(4,150,-4); D(1,150,150);
    both("다 찼던 차가 기다리던 옆 차가 고장이면 바로"); CA=3; D(1,-3,200); CA=2; GA(); D(50,-4,200); in2.leak_b=1; D(1,200,-4);
}
static void examples6_order(void)
{
    both("함께 고장 났다가 함께 복귀하면 A 먼저"); LIM=300; D(1,150,150); LEAK=in2.leak_b=1; D(1,-4,-4); LEAK=in2.leak_b=0; D(600,-4,-4); D(90,200,-4); D(10,150,-4); D(1,150,150);
    carded("30초를 기다리다 A가 고장이면 B는 바로"); GA(); GB(); D(50,200,-4); LEAK=1; D(1,-4,200);
    carded("A 고장 중에 함께 누르면 B는 바로"); LEAK=1; GA(); GB(); D(1,-4,200); LEAK=0; D(599,-4,200); D(1,-4,200); D(10,-4,150); D(1,150,150);
}

/* ---- 태양광 (T151부터) ---- */
#define SUN  in2.solar_spare_da
#define SA   in2.solar_on_a
#define SB   in2.solar_on_b
/* A만: B의 차는 없음 */
static void solo(const char *n) { T(n); in2 = (ctrl_in_t){ .car_a = 2, .cable_a_da = 200, .cable_b_da = 200, .home_limit_da = 1000 }; }
static void soloC(const char *n) { solo(n); D(1,-1,0); GA(); D(1,200,0); D(1,200,0); }
static void pairP(const char *n) { solo(n); CB = 2; LIM = 300; }

static void examples7(void)
{
    solo("T151"); SA=1; SUN=100; D(600,-1,0); GA(); D(1,100,0); SUN=59; D(6000,60,0); D(1,-4,0); SUN=60; D(600,-4,0); D(1,60,0); SUN=59; D(1,-4,0);
    solo("T152"); SA=1; SUN=59; D(1,-1,0); GA(); D(1,-4,0); SUN=60; D(600,-4,0); D(1,60,0);
    soloC("T153"); SA=1; SUN=80; D(1,80,0); SUN=90; D(1,81,0); SA=0; D(1,82,0);
    soloC("T154"); SA=1; SUN=60; D(1,60,0); SUN=59; D(3000,60,0); SUN=60; D(1000,60,0); SUN=59; D(3000,60,0); D(1,-4,0);
    soloC("T155"); SA=1; SUN=59; D(6000,60,0); D(1,-4,0); GA(); D(1,-4,0); SUN=60; D(600,-4,0); GA(); D(1,60,0); SUN=59; D(6000,60,0); D(1,-4,0);
    solo("T156"); SA=1; D(1,-1,0); GA(); D(1,-4,0); D(1,-4,0); GA(); D(1,-1,0); SUN=200; D(1000,-1,0);
    onlyA("T157"); LIM=300; SB=1; SUN=80; D(600,200,-1); GB(); D(1,80,-4); D(9,80,-4); D(1,80,80); SUN=59; D(6000,60,60); D(1,61,-4);
    both("T158"); SA=SB=1; SUN=160; D(1,80,80); SUN=100; D(1,50,50); SUN=0; D(6000,30,30); D(1,-4,-4); SUN=119; D(600,-4,-4); D(1,59,59);
    solo("T160"); SA=1; D(1,-1,0); KA(); D(1,-1,0); CB=2; D(1,-1,-1); KB(); D(1,-1,-1); GA(); GB(); D(1,-4,200);
    sched("T161",2,1379); SA=1; D(1,-1,0); GA(); D(1,-4,0); CLK=1380; D(1,200,0); CLK=420; D(1,-4,0); SUN=200; D(1000,-4,0);
    soloC("T162"); SA=1; SUN=160; D(1,160,0); in2.temp_a_dc=801; D(1,80,0); SUN=70; D(1,70,0); SUN=160; D(1,71,0); SUN=501; D(1,60,0);
    onlyA("T163"); SA=1; LIM=300; D(1,60,-1); GB(); D(1,60,-4); D(9,60,-4); D(1,60,60);
    soloC("T164"); SA=1; D(6000,60,0); D(1,-4,0); SA=0; D(1,200,0);
    onlyA("T165"); LIM=110; SB=1; SUN=80; D(600,110,-1); GB(); D(1,-4,80); LIM=130; D(100,-4,80); D(1,-4,65); D(9,-4,65); D(1,65,65);
    onlyA("T166"); LIM=110; SB=1; SUN=80; D(600,110,-1); GB(); D(1,-4,80); SUN=59; D(1,110,-4); D(1,110,-4);
    onlyA("T168"); LIM=110; SA=1; D(1,60,-1); D(1,60,-1); GB(); D(1,-4,110); SUN=80; D(600,-4,110); D(1,80,-4);
    onlyA("T169"); LIM=300; SA=1; D(1,60,-1); GB(); D(1,60,-4); D(9,60,-4); D(1,60,60); LIM=110; D(1,-4,61);
    sched("T170",2,1379); CB=2; LIM=110; SB=1; SUN=80; D(1,-1,-1); GA(); D(1,-4,-1); GB(); D(1,-4,-4); D(597,-4,-4); D(1,-4,80); CLK=1380; D(1,-4,80); SUN=59; D(1,110,-4);
}
static void examples7_order(void)
{
    both("T159"); SA=SB=1; D(6000,30,30); D(1,-4,-4); SUN=120; D(600,-4,-4); D(90,120,-4); D(10,60,-4); D(1,60,60);
    pairP("T167"); LIM=1000; SA=SB=1; D(1,-1,-1); GA(); D(1,-4,-1); GB(); D(1,-4,-4); SUN=120; D(600,-4,-4); D(90,120,-4); D(10,60,-4); D(1,60,60);
    /* 모드를 꺼서 함께 기다림이 끝나도 A 먼저. 한 대만 태양광이어도 여유가 12A 이상이면 같음 */
    pairP("함께 해를 기다리다 모드를 끔"); SA=SB=1; D(1,-1,-1); GA(); D(1,-4,-1); GB(); D(1,-4,-4); D(5,-4,-4); SA=SB=0; D(90,200,-4); D(10,150,-4); D(1,150,150);
    carded("태양광 둘이 함께 시작하면 30초"); SA=SB=1; SUN=160; D(600,-1,-1); GA(); GB(); D(290,160,-4); D(10,80,-4); D(1,80,80);
    carded("한 대만 태양광, 12A 미만이면 태양광 차가 바로"); LIM=110; SB=1; SUN=80; D(600,-1,-1); GA(); GB(); D(5,-4,80);
}

static void extra7(void)
{
    int k;
    solo("60초가 끊기면 다시 잼, 전원 직후부터 잼"); SA=1; GA(); D(1,-1,0); GA(); in2.start_btn_a=0; D(1,-1,0); GA(); SUN=60; D(599,-4,0); SUN=59; D(1,-4,0); SUN=500; D(600,-4,0); D(1,200,0);
    soloC("-1은 없는 것으로 봄"); SA=1; SUN=500; D(1,200,0); SUN=-1; D(1,60,0);
    soloC("태양광이 많아도 집 여유가 앞섬"); SA=1; SUN=300; LIM=300; LOAD=200; D(1,100,0); LOAD=241; D(1,-4,0); LOAD=100; D(598,-4,0); D(100,200,0);
    soloC("버티다 집 여유가 모자라 끊기면 해를 기다림"); SA=1; LIM=300; D(100,60,0); LOAD=250; D(1,-4,0); LOAD=0; D(500,-4,0); SUN=100; D(600,-4,0); D(1,100,0); SUN=0; D(5900,60,0); D(1,-4,0);
    soloC("버틴 시간은 모드를 껐다 켜도 이어짐"); SA=1; D(3000,60,0); SA=0; for (k=61;k<=70;k++) D(1,k,0); SA=1; D(3000,60,0); D(1,-4,0);
    solo("전류를 못 줄이면 5초 뒤 끝남"); D(1,-1,0); GA(); D(1,200,0); in2.meas_a_da=200; D(5,200,0); SA=1; D(52,60,0); D(1,-4,0); in2.meas_a_da=0; SUN=100; D(700,-4,0); GA(); D(1,100,0); SUN=0; D(6000,60,0); D(1,-4,0);
    soloC("고장 뒤에도 해가 이어져야"); SA=1; D(10,60,0); in2.leak_a=1; D(1,-4,0); in2.leak_a=0; D(601,-4,0); SUN=60; D(600,-4,0); D(1,60,0);
    soloC("해를 기다린 것은 쉰 횟수에 안 셈"); LIM=300; SA=1; D(6000,60,0); D(1,-4,0);
    for (k=0;k<3;k++) { SUN=100; D(600,-4,0); D(1,100,0); SUN=0; D(1,-4,0); }
    SUN=100; D(600,-4,0); D(1,100,0); LOAD=250; D(1,-4,0); LOAD=0; D(100,-4,0); D(1,100,0);
    soloC("해를 기다리는 중 차 1, 정지"); SA=1; D(6000,60,0); D(1,-4,0); CA=1; SUN=100; D(700,-4,0); CA=2; D(1,100,0); SUN=0; D(1,-4,0); XA(); D(1,-4,0); SUN=100; D(700,-4,0);

    /* 양보와 쉰 횟수 */
    onlyA("부하 때문에 양보한 쉼은 셈"); LIM=300; SB=1; SUN=100; D(600,200,-1); GB(); D(10,100,-4); D(1,100,100);
    for (k=0;k<3;k++) {
        LOAD=200; D(1,-4,100);                 /* 여유 100: 태양광 차가 다 받음 */
        LOAD=0; D(100,-4,100); if (k==2) D(2889+10,-4,100);
        D(10,-4,100); D(1,100,100);
    }
    onlyA("끼어들어 양보한 쉼은 안 셈"); LIM=110; SB=1; SUN=80; D(600,110,-1);
    for (k=0;k<4;k++) { GB(); D(1,-4,80); D(1,-4,80); KB(); D(1,110,-1); D(1,110,-1); }
    onlyA("한도가 내려가 양보한 쉼은 안 셈"); LIM=300; SB=1; SUN=100; D(600,200,-1); GB(); D(10,100,-4); D(1,100,100);
    for (k=0;k<3;k++) { LIM=110; D(1,-4,100); LIM=300; D(100,-4,100); D(10,-4,100); D(1,100,100); }
    both("이미 12A 미만일 때 옆 차가 태양광으로 바뀌어 양보한 쉼은 안 셈"); LIM=300; LOAD=190; SUN=80; D(1,55,55); D(100,55,55);
    for (k=0;k<4;k++) { SA=1; D(1,56,-4); SA=0; D(1,55,-4); D(9,55,-4); D(1,55,55); }
    onlyA("12A 이상이 끊기면 10초를 다시 잼"); LIM=110; SB=1; SUN=80; D(600,110,-1); GB(); D(1,-4,80); LIM=120; D(100,-4,80); LIM=119; D(1,-4,80); LIM=120; D(100,-4,80); D(10,-4,60); D(1,60,60);
    onlyA("충전한 적 없는 일반 차는 12A가 되면 바로"); LIM=110; SA=1; SUN=80; D(1,80,-1); GB(); D(5,80,-4); LIM=300; D(10,80,-4); D(1,80,80);
    onlyA("양보하는 중의 시작은 취소"); LIM=110; SB=1; SUN=80; D(600,110,-1); GB(); D(1,-4,80); GA(); D(1,-4,80); LIM=300; D(200,-4,80);
    onlyA("일반 차가 다 차거나 고장이면 넘기지 않음"); LIM=110; SA=1; CB=3; D(5,60,-3); CB=2; in2.leak_b=1; GB(); D(5,60,-4); in2.leak_b=0; D(600,60,-4); D(1,-4,110);
    onlyA("긴 쉼이 남은 일반 차에는 넘기지 않음"); CB=0; LIM=300; LOAD=100; D(1,200,0);
    for (k=0;k<2;k++) { LOAD=250; D(1,-4,0); LOAD=100; D(100,-4,0); D(1,200,0); }
    CB=2; SB=1; SUN=100; D(600,200,-1); GB(); D(10,100,-4); D(1,100,100); LOAD=250; D(1,-4,-4); LOAD=190; D(100,-4,-4); D(1,-4,100); SUN=0; D(2898,-4,60); D(1,110,-4);
    onlyA("태양광 차가 끝나면 양보하던 차는 바로"); LIM=110; SB=1; SUN=80; D(600,110,-1); GB(); D(1,-4,80); CB=3; D(1,110,-3);
    both("다 찼던 태양광 차는 12A 미만이면 10분을 다 기다림"); D(100,200,200); LIM=110; D(1,55,55); SA=1; SUN=80; D(1,56,-4);
    CA=3; D(1,-3,110); CA=2; D(600,-4,110); GA(); D(6000,-4,110); D(1,80,-4);
}

/* 요청 7 뒤의 신고: 해가 모자라 한 번도 충전하지 못한 카드는 24시간 뒤 무효 */
static void sunwait(const char *n, int sun)
{
    solo(n); CLK=720; SA=1; SUN=sun; D(1,-1,0); C(3); GA(); D(1,-4,0); user_is(3);
}
static void day(int a, int b) /* 다음 날 11:59까지 1분씩 */
{
    for (int m = 721; m < 720+1440; m++) { CLK=m%1440; D(3,a,b); }
}
static void reports7(void)
{
    int k;
    sunwait("24시간 뒤 무효",0); day(-4,0); user_is(3); CLK=720; D(1,-1,0); user_is(0); SUN=200; D(1000,-1,0); user_is(0);
    C(3); D(1,-1,0); user_is(3); GA(); D(1,200,0);
    sunwait("시각이 건너뛰어도",0); CLK=1439; D(1,-4,0); CLK=0; D(1,-4,0); CLK=719; D(9,-4,0); CLK=-1; D(9,-4,0); user_is(3); CLK=725; D(1,-1,0); user_is(0);
    sunwait("11:59에는 해가 나면 충전",0); day(-4,0); SUN=100; D(600,-4,0); D(1,100,0); CLK=720; D(5,100,0); user_is(3); SUN=0; D(6000,60,0); D(1,-4,0); day(-4,0); CLK=720; D(1,-4,0); user_is(3);
    sunwait("12시에 해가 막 이어지면 충전",0); day(-4,0); SUN=100; D(600,-4,0); CLK=720; D(1,100,0); user_is(3);
    sunwait("다시 걸어도 카드를 댄 때부터",0); CLK=100; D(1,-4,0); GA(); D(1,-1,0); D(1,-1,0); GA(); D(1,-4,0); CLK=719; D(5,-4,0); user_is(3); CLK=720; D(1,-1,0); user_is(0);
    sunwait("취소하고 남은 인증도 없어짐",0); GA(); D(1,-4,0); in2.start_btn_a=0; D(1,-4,0); XA(); D(1,-1,0); user_is(3); CLK=719; D(1,-1,0); user_is(3); CLK=720; D(1,-1,0); user_is(0);
    solo("시작을 나중에 눌러도 카드를 댄 때부터"); CLK=720; SA=1; D(1,-1,0); C(3); D(1,-1,0); CLK=725; GA(); D(1,-4,0); CLK=719; D(2,-4,0); CLK=720; D(1,-1,0); user_is(0);
    solo("카드를 댄 때 시각이 잘못됐으면 올바른 시각부터"); CLK=600; SA=1; D(1,-1,0); CLK=-1; C(3); GA(); D(1,-4,0); CLK=720; D(1,-4,0); CLK=719; D(2,-4,0); user_is(3); CLK=720; D(1,-1,0); user_is(0);
    sunwait("우선이 걸려 있으면 24시간을 보지 않음",0); LIM=300; LOAD=250; in2.prio_btn_a=1; D(1,-4,0); day(-4,0); CLK=720; D(5,-4,0); user_is(3); in2.prio_btn_a=1; D(1,-4,0); user_is(3); D(1,-1,0); user_is(0);
    /* T184, T185 */
    solo("T184"); SA=1; CLK=720; E(1,-1,0,0,0); C(3); E(1,-1,0,3,1); CLK=725; GA(); E(1,-4,0,3,-1);
    for (k=726;k<720+1440;k++) { CLK=k%1440; E(1,-4,0,3,-1); } CLK=720; E(1,-1,0,0,0); SUN=200; E(1000,-1,0,0,0);
    solo("T185"); SA=1; SUN=200; LIM=300; LOAD=250; CLK=720; E(601,-1,0,0,0); C(3); E(1,-1,0,3,1); GA(); E(1,-4,0,3,-1);
    for (k=721;k<720+1440;k++) { CLK=k%1440; E(1,-4,0,3,-1); } CLK=720; E(1,-4,0,3,0); LOAD=0; E(1,200,1,3,0);
    solo("집 여유를 기다리는 것은 그대로"); CLK=720; LIM=300; LOAD=250; D(1,-1,0); C(3); GA(); D(1,-4,0); for (k=0;k<3;k++) { day(-4,0); CLK=720; D(1,-4,0); } user_is(3);
    LOAD=0; D(1,200,0);
    solo("집 여유와 해가 모두 모자라면 적용"); CLK=720; LIM=300; LOAD=250; SA=1; D(1,-1,0); C(3); GA(); D(1,-4,0); day(-4,0); CLK=720; D(1,-1,0); user_is(0);
    sunwait("해는 있는데 집 여유가 모자란 것도 그대로",0); LIM=300; LOAD=250; SUN=200; D(601,-4,0); day(-4,0); CLK=720; D(5,-4,0); user_is(3); LOAD=0; D(1,200,0);
    sunwait("무효가 된 뒤 예약을 켜도 시작 안 함",0); day(-4,0); CLK=720; D(1,-1,0); ONA=1; in2.sched_start_a_min=700; in2.sched_end_a_min=800; D(5,-1,0); user_is(0);
    soloC("충전했던 잠긴 차는 그대로"); CLK=720; CA=3; D(1,-3,0); CA=2; D(1,-4,0); SA=1; GA(); D(1,-4,0); day(-4,0); CLK=720; D(5,-4,0); user_is(1);
    solo("한쪽만 무효"); CLK=720; CB=2; D(1,-1,-1); SA=1; GB(); D(1,-1,200); C(3); GA(); D(1,-4,200); day(-4,200); CLK=720; D(1,-1,200); user_is(0);
}

/* ---- 우선 충전 (T171부터) ---- */
static void PA(void) { in2.prio_btn_a = 1; }
static void PB(void) { in2.prio_btn_b = 1; }
/* D와 같고, 우선이 걸린 쪽도 확인한다. pr: 0 없음, 1 A, 2 B */
static void Q(int n, int a, int b, int pr)
{
    while (n--) {
        D(1, a, b); checks++;
        if (last.prio_a != (pr == 1) || last.prio_b != (pr == 2)) {
            fails++; printf("FAIL %s%s #%d: prio %d %d, expected %d\n", name, swap ? " (swap)" : "", stepno, (int)last.prio_a, (int)last.prio_b, pr);
        }
    }
}

static void examples8(void)
{
    int k;
    both("T171"); LIM=300; Q(1,150,150,0); PA(); for (k=151;k<=200;k++) Q(1,k,k/2,1); Q(1,200,100,1);
    both("T172"); LIM=300; in2.cable_a_da=100; Q(1,100,100,0); PA(); for (k=101;k<=200;k++) Q(1,100,k,1); Q(1,100,200,1);
    onlyA("T173"); LIM=300; Q(1,200,-1,0); GB(); PB(); Q(10,100,-4,2); Q(1,100,200,2);
    sched("T174",2,720); Q(1,-1,0,0); GA(); Q(1,-4,0,0); PA(); Q(1,200,0,1); CLK=420; Q(1,200,0,1); CA=3; Q(1,-3,0,0); CA=2; Q(1,-4,0,0);
    solo("T175"); SA=1; Q(1,-1,0,0); GA(); Q(1,-4,0,0); PA(); Q(1,200,0,1); Q(1,200,0,1); PA(); Q(1,60,0,0);
    both("T176"); LIM=180; Q(1,90,90,0); PA(); for (k=91;k<=120;k++) Q(1,k,60,1); Q(1,120,60,1); LIM=179; Q(1,121,-4,1);
    solo("T177"); Q(1,-1,0,0); PA(); Q(1,-1,0,0); KA(); Q(1,-1,0,0); PA(); Q(1,-1,0,0); GA(); Q(1,200,0,0); PA(); Q(1,200,0,1);
    onlyA("T178"); LIM=110; SB=1; SUN=80; Q(600,110,-1,0); PA(); Q(1,110,-1,1); GB(); Q(1,110,-4,1); LIM=180; for (k=111;k<=120;k++) Q(1,k,-4,1); Q(1,120,60,1);
    both("T179"); LIM=300; Q(1,150,150,0); PA(); Q(1,151,75,1); PB(); Q(1,60,76,2);
    both("T180"); LIM=150; in2.cable_a_da=90; Q(1,75,75,0); PA(); for (k=76;k<=90;k++) Q(1,k,60,1); LOAD=1; Q(1,90,-4,1);
    both("T182"); LIM=300; LOAD=241; Q(1,-4,-4,0); PB(); Q(1,-4,-4,2); LOAD=0; Q(100,-4,-4,2); Q(90,-4,200,2); Q(10,-4,200,2); Q(1,100,200,2);
    card1("T183"); PA(); F(1,200,1,0,0); prio_is(1);
    for (k=0;k<2;k++) { LEAK=1; F(1,-4,0,1,0); prio_is(1); LEAK=0; F(600,-4,0,1,0); prio_is(1); F(1,200,1,0,0); prio_is(1); }
    LEAK=1; F(1,-4,0,1,1); prio_is(0); LEAK=0; PA(); F(1,-4,0,1,1); prio_is(0); R(); F(1,200,1,0,0); prio_is(0); PA(); F(1,200,1,0,0); prio_is(1);
}
static void examples8_order(void)
{
    carded("T181"); GA(); GB(); PB(); Q(1,200,-4,2); Q(289,200,-4,2); Q(10,100,-4,2); Q(1,100,200,2);
    both("A와 B를 함께 누르면 A"); LIM=300; Q(1,150,150,0); PA(); PB(); Q(1,151,75,1); Q(1,152,76,1); PA(); PB(); Q(1,60,77,2); Q(1,60,78,2); PA(); PB(); Q(1,61,60,1);
    carded("함께 시작하고 B가 우선, 18A 미만이면 30초 뒤 A가 쉼"); LIM=179; GA(); GB(); PB(); Q(300,179,-4,2); Q(1,-4,179,2);
    carded("30초는 나중에 우선을 걸어도 줄지 않음"); GA(); GB(); Q(100,200,-4,0); PB(); Q(190,200,-4,2); Q(10,100,-4,2); Q(1,100,200,2);
    both("함께 쉬다 이어 갈 때의 10초는 우선을 걸면 없어짐"); LIM=300; LOAD=241; Q(1,-4,-4,0); LOAD=0; Q(100,-4,-4,0); Q(20,200,-4,0); PB(); Q(10,100,-4,2); Q(1,100,200,2);
    bk2("예약 둘이 함께 시작, 우선 예약 차도 30초",1379); /* 우선이면 예약 시간 전에도 시작 */ PB(); Q(1,-4,200,2); CLK=1380; Q(10,-4,200,2); Q(1,100,200,2);
}

static void extra8(void)
{
    int k;
    /* 걸기와 풀기 */
    soloC("계속 누르는 것은 한 번, 다시 누르면 풀림"); for (k=0;k<5;k++) { PA(); Q(1,200,0,1); } Q(1,200,0,1); PA(); Q(1,200,0,0); PA(); Q(1,200,0,0); Q(1,200,0,0); PA(); Q(1,200,0,1);
    T("전원부터 눌린 우선 버튼"); in2=(ctrl_in_t){ .car_a=2, .cable_a_da=200, .cable_b_da=200, .home_limit_da=1000 }; PA(); GA(); Q(1,-1,0,0); D(1,-1,0); GA(); D(1,200,0); PA(); Q(1,200,0,1);
    soloC("카드로 멈추면 풀림"); PA(); Q(1,200,0,1); KA(); Q(1,-1,0,0); PA(); Q(1,-1,0,0);
    soloC("초과 전류로 풀림"); PA(); Q(1,200,0,1); in2.meas_a_da=211; Q(51,200,0,1); Q(1,-4,0,0);
    soloC("케이블 이상, 차 1, 차 0으로 풀림"); PA(); Q(1,200,0,1); in2.cable_a_da=59; Q(1,-4,0,0); in2.cable_a_da=200; GA(); PA(); Q(1,200,0,1); CA=1; Q(1,-4,0,0); CA=2; Q(1,-4,0,0); GA(); PA(); Q(1,200,0,1); CA=0; Q(1,0,0,0);
    soloC("쉬는 동안은 남고 취소하면 풀림"); PA(); Q(1,200,0,1); LIM=300; LOAD=250; Q(50,-4,0,1); GA(); Q(1,-4,0,0);
    soloC("쉬는 중 취소와 같은 호출의 우선은 버림"); LIM=300; LOAD=250; Q(5,-4,0,0); GA(); PA(); Q(1,-4,0,0); LOAD=0; Q(200,-4,0,0);
    soloC("우선 차도 10초를 채움"); PA(); Q(1,200,0,1); LIM=300; LOAD=250; Q(1,-4,0,1); LOAD=0; Q(100,-4,0,1); Q(1,200,0,1);
    soloC("우선 차도 세 번째는 5분"); LIM=300; Q(1,200,0,0); for (k=0;k<2;k++) { LOAD=250; Q(1,-4,0,0); LOAD=0; Q(100,-4,0,0); Q(1,200,0,0); }
    LOAD=250; Q(1,-4,0,0); LOAD=0; PA(); Q(2999,-4,0,1); Q(1,200,0,1);
    solo("준비 대기에서 걸면 60초를 새로 잼"); CA=1; D(1,-1,0); GA(); D(501,-4,0); PA(); Q(601,-4,0,1); Q(1,-1,0,0);
    solo("해를 기다리다 우선, 풀리면 버팀"); SA=1; D(1,-1,0); GA(); D(9,-4,0); PA(); Q(7000,200,0,1); PA(); Q(6000,60,0,0); Q(1,-4,0,0); PA(); Q(1,200,0,1);
    /* 예약 */
    bk("예약을 켜도 이어 가고, 풀면 끝남",2,720); PA(); Q(9,200,0,1); PA(); Q(1,-4,0,0); CLK=1380; Q(1,200,0,0);
    bk("우선으로 다 찬 뒤 다음 예약",2,720); PA(); Q(1,200,0,1); CA=3; Q(1,-3,0,0); CA=2; Q(1,-4,0,0); CLK=1380; Q(1,200,0,0);
    bk("우선으로 끝 시각을 넘김",2,1379); CLK=1380; Q(1,200,0,0); PA(); Q(1,200,0,1); CLK=420; Q(9,200,0,1); CLK=1380; Q(1,200,0,1); PA(); Q(1,200,0,0); CLK=420; Q(1,-4,0,0);
    bk("끝 시각과 같은 호출의 우선",2,1379); CLK=1380; Q(1,200,0,0); CLK=420; PA(); Q(1,200,0,1);
    bk("건너뛰기로 한 예약 대기에서도 시작",2,720); XA(); D(1,-1,0); D(1,-1,0); PA(); Q(1,200,0,1);
    bk("시각이 잘못돼도 시작",2,-1); PA(); Q(1,200,0,1);
    sched("확정되지 않은 인증도 예약 대기에서 시작",2,720); D(1,-1,0); KA(); D(1,-1,0); PA(); Q(1,200,0,1); Q(7000,200,0,1);
    sched("카드 없는 예약 대기의 우선은 버림",2,720); D(1,-1,0); PA(); Q(1,-1,0,0);
    bk("쉬는 우선을 정지로 끝내도 다음 예약은 그대로",2,720); LIM=300; LOAD=250; D(1,-4,0); PA(); Q(1,-4,0,1); XA(); Q(1,-4,0,0); XA(); Q(1,-1,0,0); XA(); Q(1,-1,0,0); D(1,-4,0); LOAD=0; CLK=1380; D(1,200,0);
    bk("우선 중 카드로 멈춰도 예약 카드는 남음",2,720); PA(); Q(1,200,0,1); KA(); Q(1,-4,0,0); user_is(0); CLK=1380; Q(1,200,0,0);
    bk("세 번째 고장이면 리셋해도 예약 대기",2,720); PA(); Q(1,200,0,1);
    for (k=0;k<2;k++) { LEAK=1; Q(1,-4,0,1); LEAK=0; Q(600,-4,0,1); Q(1,200,0,1); } LEAK=1; Q(1,-4,0,0); LEAK=0; R(); Q(5,-4,0,0); PA(); Q(1,200,0,1);
    bk("예약 시간 안의 준비 대기도 우선이면 60초",1,1379); CLK=1380; D(700,-4,0); PA(); Q(601,-4,0,1); Q(1,-1,0,0);
    /* 95번 (나) */
    bk("낮에 우선으로 충전하던 차는 옆 차가 누르면 끝남",2,720); LIM=300; PA(); Q(1,200,0,1); CB=2; D(1,200,-1); GB(); D(10,200,-4); D(1,200,100); PB(); Q(1,-4,101,2);
    /* 나누기 */
    both("다른 차 케이블이 작으면 우선 차가 더 받음"); LIM=300; in2.cable_a_da=320; in2.cable_b_da=70; D(1,70,70); PA(); for (k=71;k<=230;k++) Q(1,k,k<140?(k/2>60?k/2:60):70,1); Q(3,230,70,1);
    both("우선 차가 뜨거우면 남는 것은 다른 차"); LIM=300; D(1,150,150); PA(); Q(1,151,75,1); in2.temp_a_dc=801; for (k=76;k<=200;k++) Q(1,75,k,1); Q(2,75,200,1);
    in2.temp_a_dc=700; Q(1,76,60,1); Q(1,77,60,1);
    both("다른 차가 뜨거우면"); LIM=300; D(1,150,150); PA(); for (k=151;k<=200;k++) Q(1,k,k/2,1); in2.temp_b_dc=801; Q(1,200,60,1);
    onlyA("뜨거운 우선 차가 끼어듦"); LIM=300; in2.temp_b_dc=850; D(1,200,-1); GB(); PB(); Q(10,100,-4,2); for (k=101;k<=200;k++) Q(1,k,100,2); Q(2,200,100,2);
    both("우선이 풀리면 작은 쪽에서 똑같이"); LIM=300; D(1,150,150); PA(); Q(1,151,75,1); Q(1,152,76,1); PA(); Q(1,77,77,0); Q(1,78,78,0);
    both("태양광 옆 차는 해까지만, 우선 차는 맞추지 않음"); LIM=400; SB=1; SUN=80; D(1,80,80); PA(); for (k=81;k<=200;k++) Q(1,k,k<160?(k/2>60?k/2:60):80,1); SUN=0; Q(6000,200,60,1); Q(1,200,-4,1);
    both("태양광 쪽이 우선이면 해를 보지 않음"); LIM=400; SA=1; SUN=80; D(1,80,80); PA(); for (k=81;k<=200;k++) Q(1,k,k/2>60?k/2:60,1);
    onlyA("일반 차에 넘김은 우선이어도 그대로"); LIM=110; SA=1; D(5,60,-1); GB(); PB(); Q(1,-4,110,2);
    /* 다른 차의 양보 */
    onlyA("18A 미만에서 우선이 끼어들면 바로 바뀜"); LIM=179; D(1,179,-1); GB(); PB(); Q(1,-4,179,2); LIM=180; Q(100,-4,180,2);
    onlyA("충전하다 양보한 차는 10초 뒤"); LIM=179; D(1,179,-1); GB(); PB(); Q(1,-4,179,2); LIM=200; for (k=0;k<100;k++) Q(1,-4,180+k>200?200:180+k,2); Q(10,-4,134,2); Q(1,66,134,2);
    onlyA("10초가 끊기면 다시"); LIM=170; D(1,170,-1); GB(); PB(); Q(1,-4,170,2); LIM=180; for (k=171;k<271;k++) Q(1,-4,k>180?180:k,2); LIM=170; Q(1,-4,170,2); LIM=180; for (k=171;k<271;k++) Q(1,-4,k>180?180:k,2); Q(10,-4,120,2); Q(1,60,120,2);
    onlyA("우선이 풀리면 양보하던 차는 1초 뒤"); LIM=170; D(100,170,-1); GB(); PB(); Q(5,-4,170,2); PB(); Q(10,-4,85,0); Q(1,85,85,0);
    onlyA("우선 차가 다 차면 바로"); LIM=170; D(100,170,-1); GB(); PB(); Q(5,-4,170,2); CB=3; Q(1,170,-3,0);
    onlyA("양보하는 중의 시작은 취소"); LIM=170; D(1,170,-1); GB(); PB(); Q(5,-4,170,2); GA(); Q(1,-4,170,2); LIM=1000; for (k=171;k<=200;k++) Q(1,-4,k,2); Q(200,-4,200,2);
    both("부하 때문에 우선 차에 양보한 쉼은 셈"); LIM=300; D(1,150,150); PA(); for (k=151;k<=200;k++) Q(1,k,k/2,1);
    for (k=0;k<3;k++) {
        LOAD=150; Q(1,150,-4,1); LOAD=0; for (int m=151;m<251;m++) Q(1,m>200?200:m,-4,1);
        if (k==2) Q(2899,200,-4,1);
        Q(10,200,-4,1); Q(1,200,100,1);
    }
    both("한도 때문에 우선 차에 양보한 쉼은 안 셈"); LIM=300; D(1,150,150); PA(); for (k=151;k<=200;k++) Q(1,k,k/2,1);
    for (k=0;k<4;k++) { LIM=150; Q(1,150,-4,1); LIM=300; for (int m=151;m<251;m++) Q(1,m>200?200:m,-4,1); Q(10,200,-4,1); Q(1,200,100,1); }
    onlyA("다 찼던 우선 차도 10분"); GB(); D(10,200,-4); D(1,200,200); CB=3; D(1,200,-3); CB=2; LIM=300; GB(); PB(); Q(5990,200,-4,2); Q(10,100,-4,2); Q(1,100,200,2);
    both("우선 차가 고장이면 다른 차는 혼자처럼"); LIM=170; D(100,85,85); PA(); Q(1,86,-4,1); LEAK=1; Q(1,-4,170,1); LEAK=0; Q(600,-4,170,1); Q(1,170,-4,1);
}

/* 무작위 입력에서 2절의 S1~S22, 고장 횟수와 복귀, 올리는 속도, 완료 표시 */
/* ---- 정전 뒤 이어서 충전 (T186부터) ---- */
#define OUT in2.outage_min
#define NIGHT() (in2.sched_on_a = 1, in2.sched_start_a_min = 1380, in2.sched_end_a_min = 420)
#define NIGHTB(e) (in2.sched_on_b = 1, in2.sched_start_b_min = 1380, in2.sched_end_b_min = (e))
/* "A 기록" */
static void recA(const char *n)
{
    solo(n); in2.saved_ok = 1; in2.saved_lamp_a = 2; in2.saved_user_a = 1; OUT = 120;
}
/* "A와 B 기록", 둘 다 차 2, 한도 300 */
static void recAB(const char *n)
{
    recA(n); CB = 2; LIM = 300; in2.saved_lamp_b = 2; in2.saved_user_b = 2;
}
static void locks(int a, int b) { checks++; if (last.lock_a != a || last.lock_b != b) bad("lock"); }

static void examples9(void)
{
    recA("T186"); E(3000,-4,1,1,0); E(1,200,1,1,0);
    recA("T188"); NIGHT(); CLK=300; E(3000,-4,1,1,0); E(1,200,1,1,0); CLK=420; E(1,200,1,1,0); CLK=539; E(1,200,1,1,0); CLK=540; E(1,-4,1,1,0); CLK=1380; E(1,200,1,1,0);
    recA("T189"); OUT=480; NIGHT(); CLK=840; E(3000,-4,1,1,0); E(1,200,1,1,0); CLK=899; E(1,200,1,1,0); CLK=900; E(1,-4,1,1,0);
    recA("T190"); in2.saved_lamp_a=1; E(1,-1,0,0,0); GA(); E(6001,-1,0,0,0);
    recA("T190 기록 없음"); in2.saved_ok=0; E(1,-1,0,0,0); GA(); E(6001,-1,0,0,0);
    recA("T191"); E(1,-4,1,1,0); XA(); E(6001,-4,1,1,0); GA(); E(1,200,1,1,0);
    recA("T192"); E(1,-4,1,1,0); GA(); E(2999,-4,1,1,0); E(1,200,1,1,0);
    recA("T193"); E(1,-4,1,1,0); C(1); E(1,-1,0,1,1); GA(); E(2998,-4,0,1,-1); E(1,200,1,1,0);
    recA("T195"); SA=1; E(6001,-4,1,1,0); SUN=100; E(600,-4,1,1,0); E(1,100,1,1,0); SUN=59; E(1,-4,1,1,0);
    recA("T196"); in2.saved_prio_a=1; NIGHT(); CLK=720; Q(3000,-4,0,1); Q(1,200,0,1);
    recA("T197"); in2.saved_lamp_a=4; in2.saved_fault_a=1; in2.saved_need_reset_a=1; F(6001,-1,0,1,1); user_is(1); R(); F(101,-1,0,0,0); GA(); F(1,200,1,0,0); user_is(1);
    recA("T198"); CA=0; E(1,0,0,0,0); CA=2; E(6001,-1,0,0,0);
    recA("T199"); E(1,-4,1,1,0); C(1); E(6001,-1,0,1,-1); E(1,-1,0,0,0);
    recA("T200"); in2.saved_lamp_a=4; E(3000,-4,1,1,0); E(1,200,1,1,0);
    recA("T201"); in2.saved_lamp_a=4; NIGHT(); CLK=720; E(6001,-4,1,1,0); CLK=1380; E(1,200,1,1,0); CLK=420; E(1,-4,1,1,0);
    recA("T202"); in2.saved_lamp_a=4; NIGHT(); CLK=1378; E(1200,-4,1,1,0); CLK=1380; E(1800,-4,1,1,0); E(1,200,1,1,0);
    recAB("T203"); NIGHT(); NIGHTB(360); CLK=300; D(3000,-4,-4); D(590,-4,200); D(10,-4,150); D(1,150,150);
    recA("T204"); in2.saved_lamp_a=4; OUT=180; NIGHT(); CLK=60; E(3000,-4,1,1,0); E(1,200,1,1,0); CLK=420; E(1,-4,1,1,0);
    recA("T205"); in2.saved_lamp_a=4; NIGHT(); CLK=480; E(3000,-4,1,1,0); E(1,200,1,1,0); CLK=539; E(1,200,1,1,0); CLK=540; E(1,-4,1,1,0);
    recA("T206"); NIGHT(); CLK=480; E(1,-4,1,1,0); C(1); E(1,-1,0,1,1); GA(); E(2998,-4,0,1,-1); E(1,200,1,1,0); CLK=540; E(1,-4,1,1,0);
    recA("T207"); E(1,-4,1,1,0); XA(); E(1,-4,1,1,0); GA(); E(2998,-4,1,1,0); E(1,200,1,1,0);
    recA("T208"); E(1,-4,1,1,0); XA(); E(1,-4,1,1,0); C(2); E(1,-4,1,1,1); C(1); E(1,-1,0,1,1);
    recA("T209"); E(1,-4,1,1,0); LEAK=1; E(1,-4,0,1,0); LEAK=0; E(2998,-4,0,1,0); E(1,200,1,1,0);
    recA("T210"); OUT=10; NIGHT(); CLK=490; E(6001,-4,1,1,0); CLK=1380; E(1,200,1,1,0);
}

static void extra9(void)
{
    /* 두 대의 순서와 간격 */
    recAB("우선이 예약보다 먼저"); NIGHT(); CLK=300; in2.saved_prio_b=1; Q(3000,-4,-4,2); Q(590,-4,200,2); Q(10,-4,200,2); Q(1,100,200,2);
    recAB("한쪽만 예약이면 예약이 먼저"); NIGHTB(420); CLK=300; D(3000,-4,-4); D(590,-4,200); D(10,-4,150); D(1,150,150);
    recAB("먼저 하는 쪽이 준비 안 되면 기다리지 않음"); CA=1; D(3000,-4,-4); D(590,-4,200); CA=2; D(10,-4,150); D(1,150,150);
    recAB("한 대만 양보: 태양광 차가 먼저"); NIGHT(); CLK=300; SB=1; SUN=80; LIM=110; D(3000,-4,-4); D(700,-4,80); LIM=300; D(110,-4,80); D(1,80,80);
    /* 복구 대상이 아닌 옆 차 */
    recA("옆 차는 평소처럼 바로"); CB=2; LIM=300; D(1,-4,-1); C(2); GB(); D(2989,-4,200); D(10,-4,150); D(1,150,150);
    recA("옆 차가 투입 대기 중 끝나도 5분"); CB=2; LIM=300; D(1,-4,-1); C(2); GB(); D(2989,-4,200); D(3,-4,150); CB=3; D(7,-4,-3); D(1,200,-3);
    recA("우선 차도 5분 전에는 옆 차를 세우지 않음"); CB=2; LIM=150; in2.saved_prio_a=1; D(1,-4,-1); C(2); GB(); D(2999,-4,150); D(1,150,-4);
    /* 연장 */
    recA("시작 1분 전으로 보이는 정전"); OUT=61; NIGHT(); in2.sched_end_a_min=1400; CLK=0; E(3000,-4,1,1,0); E(1,200,1,1,0); CLK=19; E(1,200,1,1,0); CLK=20; E(1,-4,1,1,0);
    recA("정전 시간이 이상하면 연장 없음"); OUT=10001; NIGHT(); CLK=480; E(3001,-4,1,1,0);
    recA("하루 넘는 정전"); OUT=1560; NIGHT(); CLK=480; E(3000,-4,1,1,0); E(1,200,1,1,0); CLK=540; E(1,-4,1,1,0);
    recA("예약을 끄면 연장도 없어짐"); NIGHT(); CLK=480; E(3000,-4,1,1,0); E(1,200,1,1,0); ONA=0; E(1,200,1,1,0); ONA=1; E(1,-4,1,1,0);
    recA("끝 시각을 바꾸면 연장도 없어짐"); NIGHT(); CLK=480; E(3000,-4,1,1,0); E(1,200,1,1,0); in2.sched_end_a_min=430; E(1,-4,1,1,0);
    recA("멈추면 연장도 없어짐"); NIGHT(); CLK=480; E(3000,-4,1,1,0); E(1,200,1,1,0); C(1); E(1,-1,0,0,1); C(0); E(1,-4,0,0,1); C(1); GA(); E(1,-4,0,1,1); E(9,-4,0,1,1);
    recA("연장 시간에는 태양광을 안 봄"); NIGHT(); SA=1; CLK=480; E(3000,-4,1,1,0); E(1,200,1,1,0);
    recA("시각이 이상하면 기다렸다가 정함"); NIGHT(); CLK=-1; E(6000,-4,1,1,0); CLK=490; E(1,200,1,1,0); CLK=539; E(1,200,1,1,0); CLK=540; E(1,-4,1,1,0);
    recA("시각이 이상해도 우선은 이어 감"); in2.saved_prio_a=1; NIGHT(); CLK=-1; Q(3000,-4,0,1); Q(1,200,0,1); PA(); Q(1,-4,0,0); Q(200,-4,0,0);
    recA("우선이 풀린 뒤의 연장"); in2.saved_prio_a=1; NIGHT(); CLK=480; Q(3000,-4,0,1); Q(1,200,0,1); PA(); Q(1,200,0,0); CLK=540; Q(1,-4,0,0);
    recA("예약 시간 안에서 끝나면 다시 시작 안 함"); NIGHT(); CLK=60; E(3000,-4,1,1,0); E(1,200,1,1,0); CA=1; E(1,-4,1,1,0); CA=2; E(50,-4,1,1,0);
    /* 보관한 요청 */
    recA("보관: 우선도 되돌림"); in2.saved_prio_a=1; Q(1,-4,0,1); C(1); Q(1,-1,0,0); GA(); Q(2998,-4,0,1); Q(1,200,0,1);
    recA("보관: 5분이 지나 시작하면 바로"); E(1,-4,1,1,0); C(1); E(4000,-1,0,1,-1); GA(); E(1,200,1,1,0);
    recA("보관: 정지로 지워짐"); NIGHT(); CLK=480; E(1,-4,1,1,0); C(1); E(1,-1,0,1,1); XA(); E(1,-1,0,1,1); GA(); E(3100,-4,0,1,-1);
    recA("보관: 다른 카드로는 못 되돌림"); NIGHT(); CLK=480; E(1,-4,1,1,0); C(1); E(1,-1,0,1,1); C(3); E(1,-4,0,3,1); C(1); E(1,-4,0,1,1); GA(); E(3100,-4,0,1,-1);
    recA("보관: 다시 카드"); E(1,-4,1,1,0); C(1); E(2,-1,0,1,1); GA(); E(1,-4,0,1,1); C(1); E(2,-1,0,1,1); GA(); E(2994,-4,0,1,-1); E(1,200,1,1,0);
    /* 그 밖 */
    recA("차 1이어도 요청은 남음"); CA=1; E(7000,-4,1,1,0); CA=2; E(1,200,1,1,0);
    recA("다 찬 차"); CA=3; E(1,-3,1,1,0); C(1); E(1,-3,0,1,1);
    recA("케이블 이상이면 요청이 끝남"); in2.cable_a_da=59; E(1,-4,1,1,0); in2.cable_a_da=200; E(3100,-4,1,1,0);
    recA("5분 전에 정지, 누르고 있던 시작"); in2.start_btn_a=1; E(1,-4,1,1,0); E(2999,-4,1,1,0); E(1,200,1,1,0);
    recA("고장 중에 5분이 지남"); E(2700,-4,1,1,0); LEAK=1; E(1,-4,0,1,0); LEAK=0; E(600,-4,0,1,0); E(1,200,1,1,0);
    recA("원인이 남은 리셋 대기"); in2.saved_need_reset_a=1; in2.saved_fault_a=2; LEAK=1; F(1,-1,0,1,1); LEAK=0; F(1,-1,0,1,1); R(); F(1,-1,0,0,0); C(1); E(1,-1,0,1,1);
    recA("리셋 대기, 차 없음, 종류 이상"); in2.saved_need_reset_a=1; CA=0; F(1,0,0,2,1); user_is(0); CA=2; F(700,-1,0,2,1);
    recA("기록은 첫 호출에만 읽음"); in2.saved_ok=0; E(1,-1,0,0,0); in2.saved_ok=1; E(3100,-1,0,0,0);
    recA("충전한 뒤에는 평소처럼"); E(3000,-4,1,1,0); E(1,200,1,1,0); C(1); E(1,-1,0,0,1); C(0); E(1,-1,0,0,1); C(1); E(1,-1,0,1,1); GA(); E(1,200,1,1,1);
    recA("해를 기다리다 정전된 차의 24시간"); in2.saved_lamp_a=4; SA=1; CLK=720; E(1,-4,1,1,0); day(-4,0); CLK=720; E(1,-4,1,0,0); C(2); E(1,-4,1,2,1); C(1); E(1,-1,0,1,1);
}

static void examples9_order(void)
{
    /* A가 먼저인 것은 B의 끝 시각이 같거나 둘 다 예약이 없을 때뿐이다: 바꾸면 답이 달라진다 */
    recAB("T187"); D(3000,-4,-4); locks(1,1); D(590,200,-4); D(10,150,-4); D(1,150,150);
    recAB("T194"); LOAD=250; D(3601,-4,-4); LOAD=0; D(100,-4,-4); D(590,200,-4); D(10,150,-4); D(1,150,150);
    recAB("먼저 붙은 차가 곧 끝나도 1분"); D(3000,-4,-4); D(100,200,-4); CA=3; D(500,-3,-4); D(1,-3,200);
    recAB("투입 대기 중 먼저 있던 차가 끝나도 1분"); D(3000,-4,-4); D(590,200,-4); D(5,150,-4); CA=3; D(5,-3,-4); D(1,-3,200);
    recAB("여유가 모자라 늦어져도 1분, 그동안 시작을 눌러도 취소 아님"); LOAD=250; D(3100,-4,-4); LOAD=0; D(100,-4,-4); D(5,200,-4); GB(); D(585,200,-4); D(10,150,-4); D(1,150,150);
    recAB("같은 카드 번호면 A만"); in2.saved_user_b=1; D(1,-4,-1); locks(1,0); D(2999,-4,-1); D(1,200,-1);
    recAB("둘 다 우선이면 A만"); in2.saved_prio_a=in2.saved_prio_b=1; Q(1,-4,-4,1);
    recAB("끝 시각이 같으면 A"); NIGHT(); NIGHTB(420); CLK=300; D(3000,-4,-4); D(590,200,-4); D(10,150,-4); D(1,150,150);
}

/* ---- 정비 모드와 시험 (T211부터) ---- */
static void KEY(int k) { key = in2.service_key = k; }
static void TA(void) { in2.test_btn_a = 1; }
static void TB(void) { in2.test_btn_b = 1; }
/* 입력을 그대로 넣고 A의 relay/offer/lamp/lock/user/test_on을 확인. 음수는 보지 않는다 */
static void X(int n, int relay, int offer, int lamp, int lock, int user, int test)
{
    while (n--) {
        ctrl_out_t o;
        step(&in2, &o); stepno++; checks++;
        if (o.relay_a != relay || o.offer_a_da != offer || (lamp >= 0 && o.lamp_a != lamp) ||
            (lock >= 0 && o.lock_a != lock) || (user >= 0 && o.user_a != user) || o.test_on_a != test) {
            fails++;
            printf("FAIL %s%s #%d: %d/%d/%d/%d/%d/%d, expected %d/%d/%d/%d/%d/%d\n", name, swap ? " (swap)" : "", stepno,
                   (int)o.relay_a, (int)o.offer_a_da, (int)o.lamp_a, (int)o.lock_a, (int)o.user_a, (int)o.test_on_a,
                   relay, offer, lamp, lock, user, test);
        }
        after(&in2, &o);
        in2.start_btn_a = in2.start_btn_b = in2.stop_btn_a = in2.stop_btn_b = in2.card_id = in2.reset_btn = in2.prio_btn_a = in2.prio_btn_b = in2.test_btn_a = in2.test_btn_b = 0;
        in2.service_key = key;
    }
}
static void OFF(int n) { X(n,0,0,-1,-1,-1,0); }
static void ON(int n)  { X(n,1,60,-1,-1,-1,1); }
static void BT(int relay, int offer, int lamp, int test)
{
    checks++;
    if (last.relay_b != relay || last.offer_b_da != offer || last.lamp_b != lamp || last.test_on_b != test) bad("B 출력");
}
static void bench(const char *n) { plain(n,2); KEY(1); OFF(1); }

static void examples10(void)
{
    int k;
    bench("T211"); TA(); ON(1); ON(1199); OFF(1);
    plain("T212",2); OFF(1); TA(); OFF(1); TA(); KEY(1); OFF(1); OFF(1); TA(); ON(1);
    plain("T212 계속 누름",2); OFF(1); TA(); OFF(1); TA(); KEY(1); OFF(1); TA(); OFF(1); OFF(1); TA(); ON(1);
    bench("T213"); TA(); ON(1); XA(); OFF(1); OFF(100);
    bench("T214"); LIM=300; TA(); ON(1); LOAD=240; ON(1); LOAD=241; OFF(1); LOAD=0; OFF(200); TA(); ON(1);
    onlyA("T215"); LIM=240; KEY(1); X(1,1,200,2,1,1,0); BT(0,0,1,0); TB(); for (k=0;k<1200;k++) { X(1,1,180,2,1,1,0); BT(1,60,2,1); } X(1,1,181,2,1,1,0); BT(0,0,1,0);
    bench("T216"); TA(); ON(1); LEAK=1; F(1,-1,0,1,0); LEAK=0; F(600,-1,0,1,0); F(1,-1,0,0,0);
    card1("T217"); KEY(1); TA(); X(1,1,200,2,1,1,0);
    card1("T218"); once(-4,200,1); once(-4,200,1); LEAK=1; F(1,-4,0,1,1); LEAK=0; F(1,-4,0,1,1);
    in2.reset_btn=1; F(1,-4,0,1,1); in2.reset_btn=1; KEY(1); F(1,-4,0,1,1); F(1,-4,0,1,1); in2.reset_btn=1; F(1,200,1,0,0);
    onlyA("T219"); LIM=110; KEY(1); X(101,1,110,2,1,1,0); TB(); for (k=0;k<1200;k++) { X(1,0,0,4,1,1,0); BT(1,60,2,1); } X(1,1,110,2,1,1,0); BT(0,0,1,0);
    bench("T220"); TA(); ON(1); in2.meas_a_da=400; ON(1199); OFF(1);
    bench("T221"); TA(); ON(1); KEY(0); OFF(1); KEY(1); OFF(1);
    plain("T222",2); KEY(1); in2.solar_on_a=1; OFF(1); C(1); OFF(1); GA(); OFF(1); TA(); OFF(1); XA(); OFF(1); TA(); ON(1);
    plain("T223",0); KEY(1); X(1,0,0,0,0,0,0); TA(); X(1,1,60,0,0,0,1); CA=2; X(1,1,60,2,1,0,1); CA=3; X(1,1,60,3,1,0,1); CA=0; in2.cable_a_da=0; X(1,1,60,0,0,0,1); XA(); X(1,0,0,0,0,0,0);
    bench("T224"); GA(); X(2,1,200,2,1,0,0); KEY(0); X(1,0,0,1,0,0,0); GA(); X(1,0,0,1,0,0,0);
    bench("T225"); GA(); X(1,1,200,2,1,0,0); XA(); X(1,0,0,1,0,0,0); X(1,0,0,1,0,0,0);
    sched("T226",2,720); X(1,0,0,1,0,0,0); C(1); X(1,0,0,1,0,1,0); KEY(1); GA(); X(1,1,200,2,1,1,0); KEY(0); X(1,0,0,4,1,1,0); CLK=1380; X(1,1,200,2,1,1,0);
    bench("T227"); GA(); X(1,1,200,2,1,0,0); CA=3; X(1,0,0,3,0,0,0); C(1); X(1,0,0,3,0,1,0);
}

static void extra10(void)
{
    int k;
    /* 시험의 시작과 끝 */
    bench("시험 중의 누름은 시간을 늘리지 않음"); TA(); ON(600); TA(); ON(600); TA(); OFF(2); TA(); ON(1200); OFF(1);
    bench("다 찬 차도 시험함"); CA=3; X(1,0,0,3,0,0,0); TA(); X(1,1,60,3,1,0,1); XA(); X(1,0,0,3,0,0,0);
    bench("정지를 누르고 있으면 시작하지 않음"); XA(); TA(); OFF(1); OFF(5);
    bench("리셋 대기와 1분 동안에는 시험하지 않음"); LEAK=1; OFF(1); LEAK=0; TA(); OFF(1); OFF(598); TA(); OFF(1); TA(); OFF(1); OFF(1); TA(); ON(1);
    bench("여유 60과 59"); LIM=300; LOAD=241; TA(); OFF(1); LOAD=240; OFF(3); TA(); ON(1);
    bench("부하 센서 이상은 60초까지"); TA(); ON(1); LOAD=-1; ON(601); OFF(1);
    bench("뜨거워도 90도까지는 시험을 이어 감"); in2.temp_a_dc=801; TA(); ON(1); in2.temp_a_dc=900; ON(9); in2.temp_a_dc=901; OFF(1);
    bench("온도와 상관없이 60"); TA(); ON(1); in2.temp_a_dc=850; in2.solar_on_a=1; ON(100);
    plain("첫 호출부터 누른 시험 버튼",2); KEY(1); TA(); OFF(1); TA(); OFF(1); OFF(1); TA(); ON(1);
    plain("기다리는 차는 시험하지 않음",2); KEY(1); LIM=300; LOAD=250; OFF(1); C(1); GA(); X(1,0,0,4,0,1,0); TA(); OFF(1); LOAD=0; X(1,1,200,2,1,1,0);
    sched("예약을 걸어 둔 차는 시험하지 않음",2,720); KEY(1); OFF(1); TA(); ON(1); XA(); X(1,0,0,1,0,0,0); KEY(0); C(1); OFF(1); GA(); X(1,0,0,4,0,1,0); KEY(1); TA(); OFF(1); XA(); X(1,0,0,1,0,1,0); TA(); OFF(1); CA=0; OFF(1); TA(); ON(1);

    /* 두 커넥터를 함께 시험 */
    bench("함께 시험"); LIM=120; TA(); ON(1); TB(); ON(1); BT(1,60,0,1); LIM=119; ON(1); BT(0,0,0,0); LIM=120; ON(5); BT(0,0,0,0); TB(); ON(1); BT(1,60,0,1); XA(); OFF(1); BT(1,60,0,1);
    LIM=100; OFF(1); BT(1,60,0,1); TA(); OFF(1); BT(1,60,0,1);
    bench("나중에 시작한 쪽이 끝남"); LIM=120; TB(); OFF(1); BT(1,60,0,1); TA(); ON(1); LIM=119; OFF(1); BT(1,60,0,1);
    bench("한쪽이 끝난 호출에 옆이 시작"); LIM=100; TA(); ON(1200); TB(); OFF(1); BT(1,60,0,1);

    /* 시험하는 커넥터의 카드, 잠금, 요청 */
    bench("시험 중의 시작은 시험이 끝나면"); C(1); X(1,0,0,1,0,1,0); TA(); X(1,1,60,2,1,1,1); GA(); X(1,1,60,2,1,1,1); GA(); X(1198,1,60,2,1,1,1); X(1,1,200,2,1,1,0);
    bench("정지로 끝낸 시험은 요청을 취소하지 않음"); C(1); OFF(1); TA(); ON(1); GA(); ON(1); for (k=0;k<50;k++) { XA(); X(1,0,0,4,0,1,0); } X(1,1,200,2,1,1,0);
    bench("시작을 누른 채 시험을 정지해도 되살리기가 겹치지 않음"); C(1); OFF(1); TA(); ON(1); GA(); ON(1); GA(); XA(); X(1,0,0,4,0,1,0); GA(); X(1,1,200,2,1,1,0);
    card1("시험 중에 카드로 풀기"); CA=3; X(1,0,0,3,1,1,0); KEY(1); TA(); X(1,1,60,3,1,1,1); C(1); X(1,1,60,3,1,1,1); XA(); X(1,0,0,3,0,1,0);
    card1("잠긴 차는 시험이 끝나도 잠겨 있음"); CA=1; X(1,0,0,4,1,1,0); KEY(1); TA(); X(1,1,60,2,1,1,1); XA(); X(1,0,0,4,1,1,0);
    sched("시험 중에 온 예약",2,1379); C(1); X(1,0,0,1,0,1,0); KEY(1); TA(); X(1,1,60,2,1,1,1); CLK=1380; X(1199,1,60,2,1,1,1); X(1,1,200,2,1,1,0);
    sched("시험을 끝낸 정지는 예약을 끝내지 않음",2,1379); OFF(100); C(1); OFF(1); KEY(1); TA(); ON(1); CLK=1380; ON(1); XA(); X(1,0,0,4,0,1,0); XA(); X(1,0,0,4,0,1,0); X(1,1,200,2,1,1,0);
    sched("시험을 끝낸 정지를 누른 채 시작 시각",2,1379); OFF(100); C(1); OFF(1); KEY(1); TA(); ON(1); XA(); OFF(1); CLK=1380; XA(); X(1,0,0,4,0,1,0); X(1,1,200,2,1,1,0);
    recA("복구 시간에도 시험함"); E(1,-4,1,1,-1); XA(); E(1,-4,1,1,-1); KEY(1); TA(); X(1,1,60,2,1,1,1); X(1199,1,60,2,1,1,1); X(1,0,0,4,1,1,0);
    GA(); X(1,0,0,4,1,1,0); X(3000-1204,0,0,4,1,1,0); X(1,1,200,2,1,1,0);

    /* 옆에서 충전하는 차 */
    onlyA("여유 120이면 옆 차를 6A로"); LIM=120; KEY(1); X(1,1,120,2,1,1,0); TB(); X(1,1,60,2,1,1,0); BT(1,60,2,1); LIM=119; X(1,0,0,4,1,1,0); BT(1,60,2,1);
    LIM=120; X(100,0,0,4,1,1,0); X(1,1,60,2,1,1,0); BT(1,60,2,1); LIM=59+41; X(1,0,0,4,1,1,0); XB(); X(1,1,100,2,1,1,0); BT(0,0,1,0);
    onlyA("낮출 필요가 없으면 그대로"); KEY(1); TB(); X(1200,1,200,2,1,1,0); BT(1,60,2,1); X(1,1,200,2,1,1,0); BT(0,0,1,0);
    onlyA("옆 차가 따르지 않으면 끝남"); LIM=240; in2.meas_a_da=200; KEY(1); X(1,1,200,2,1,1,0); TB(); X(1,1,180,2,1,1,0); X(50,1,180,2,1,1,0); X(1,1,180,2,1,1,0); X(1,0,0,4,1,1,0); BT(1,60,2,1);
    onlyA("시험 때문에 쉰 것은 세지 않음"); LIM=110; KEY(1); X(101,1,110,2,1,1,0); for (k=0;k<5;k++) { TB(); X(10,0,0,4,1,1,0); XB(); X(1,1,110,2,1,1,0); X(5,1,110,2,1,1,0); }
    LOAD=51; X(1,0,0,4,1,1,0); LOAD=0; X(100,0,0,4,1,1,0); X(1,1,110,2,1,1,0);
    onlyA("우선 차 옆의 시험"); LIM=200; KEY(1); in2.prio_btn_a=1; X(1,1,200,2,1,1,0); TB(); X(1,1,140,2,1,1,0); BT(1,60,2,1);
    onlyA("태양광 차 옆의 시험"); LIM=300; KEY(1); in2.solar_on_a=1; in2.solar_spare_da=80; X(1,1,80,2,1,1,0); TB(); X(1200,1,80,2,1,1,0); BT(1,60,2,1); X(1,1,80,2,1,1,0);
    onlyA("한 대만 태양광이어도 시험 커넥터에 양보하지 않음"); LIM=150; KEY(1); in2.solar_on_b=1; in2.solar_spare_da=100; X(700,1,150,2,1,1,0); C(2); X(1,1,150,2,1,1,0); TB(); X(1,1,90,2,1,1,0); GB(); X(1,1,90,2,1,1,0); BT(1,60,2,1);
    carded("시험하는 쪽은 함께 시작에 안 듦"); KEY(1); TA(); ON(1); BT(0,0,1,0); GA(); GB(); ON(1); BT(1,200,2,0); XA(); X(1,0,0,4,0,1,0); BT(1,200,2,0); X(10,0,0,4,0,1,0); BT(1,150,2,0); X(1,1,150,2,1,1,0);

    /* 정비 모드의 시작 버튼 */
    bench("정비 충전 중에 댄 카드는 묶이지 않음"); GA(); X(1,1,200,2,1,0,0); C(5); X(1,1,200,2,1,0,0); XA(); X(1,0,0,1,0,0,0); X(1,0,0,1,0,5,0);
    bench("정비 충전은 쉬는 중에도 정지로 끝남"); LIM=300; GA(); X(1,1,200,2,1,0,0); LOAD=250; X(1,0,0,4,1,0,0); XA(); X(1,0,0,1,0,0,0); LOAD=0; X(300,0,0,1,0,0,0);
    bench("정비 충전은 쉬다가 이어 감"); LIM=300; GA(); X(1,1,200,2,1,0,0); LOAD=250; X(1,0,0,4,1,0,0); LOAD=0; X(100,0,0,4,1,0,0); X(1,1,200,2,1,0,0); LOAD=250; X(1,0,0,4,1,0,0); KEY(0); X(1,0,0,1,0,0,0);
    bench("정비 충전의 초과 전류"); GA(); X(1,1,200,2,1,0,0); in2.meas_a_da=211; X(51,1,200,2,1,0,0); X(1,0,0,1,0,0,0);
    bench("정비 충전의 고장"); GA(); X(1,1,200,2,1,0,0); LEAK=1; X(1,0,0,4,0,0,0); LEAK=0; X(600,0,0,4,0,0,0); X(1,1,200,2,1,0,0);
    bench("정비 충전의 60초"); CA=1; OFF(1); GA(); X(1,0,0,4,0,0,0); X(600,0,0,4,0,0,0); X(1,0,0,1,0,0,0);
    bench("정비 충전에는 우선이 없음"); GA(); X(1,1,200,2,1,0,0); PA(); X(1,1,200,2,1,0,0); prio_is(0);
    bench("시작을 누른 채 정지해도 다시 시작하지 않음"); LIM=300; LOAD=250; GA(); X(1,0,0,4,0,0,0); GA(); X(1,0,0,4,0,0,0); GA(); XA(); X(1,0,0,1,0,0,0); GA(); LOAD=0; X(1,0,0,1,0,0,0); X(1,0,0,1,0,0,0);
    bench("카드가 있으면 정지로 안 끝나고 열쇠를 돌려도 이어 감"); C(1); OFF(1); GA(); X(1,1,200,2,1,1,0); XA(); X(1,1,200,2,1,1,0); KEY(0); X(5,1,200,2,1,1,0); C(1); X(1,0,0,1,0,0,0);
    sched("정비 충전은 예약 시간을 넘겨 이어 감",2,1379); KEY(1); OFF(1); GA(); X(1,1,200,2,1,0,0); CLK=1380; X(1,1,200,2,1,0,0); CLK=420; X(1,1,200,2,1,0,0); KEY(0); X(1,0,0,1,0,0,0);
    sched("예약으로 충전하던 차는 정비 모드여도 끝 시각에 끝남",2,1379); C(1); OFF(1); GA(); OFF(1); CLK=1380; X(1,1,200,2,1,1,0); KEY(1); X(1,1,200,2,1,1,0); CLK=420; X(1,0,0,4,1,1,0);
    sched("정비 충전 뒤에도 손님 예약은 그대로",2,1379); OFF(100); C(1); OFF(1); GA(); OFF(1); CLK=1380; X(1,1,200,2,1,1,0); C(1); X(1,0,0,1,0,0,0);
    CLK=420; X(1,0,0,4,0,0,0); KEY(1); GA(); X(1,1,200,2,1,0,0); CLK=1380; X(1,1,200,2,1,0,0); XA(); X(1,0,0,1,0,0,0); XA(); X(1,0,0,4,0,1,0); X(1,1,200,2,1,1,0);
    onlyA("정비 충전도 전류를 똑같이 나눔"); LIM=300; KEY(1); GB(); X(10,1,150,2,1,1,0); X(1,1,150,2,1,1,0); BT(1,150,2,0); if (last.user_b || !last.lock_b) bad("정비 충전 B"); XB(); X(1,1,151,2,1,1,0); BT(0,0,1,0);
}

/* 정비 모드를 섞은 아무 입력. 시험은 출력과 입력만으로 만든 모형으로 확인한다 */
static void service_fuzz(void)
{
    static const int cars[] = {2,2,2,2,2,1,3,0}, lims[] = {300,240,180,179,120,119,100,1000}, lds[] = {0,0,0,30,60,61,150,-1};
    static const int clk[] = {0,1,2,3,4,5}, cards[] = {1,2,3,99}, cabs[] = {200,320,100,60,0};
    long full = 0, tests = 0, beside = 0, paused = 0, bare = 0, cut = 0;
    for (int run = 0; run < 1500; run++) {
        ctrl_in_t i = { .car_a = 2, .car_b = 2, .cable_a_da = 200, .cable_b_da = 200, .home_limit_da = 300, .service_key = 1, .sched_start_a_min = 1, .sched_end_a_min = 3, .sched_start_b_min = 2, .sched_end_b_min = 5 };
        ctrl_out_t p = { .relay_a = 0 };
        long left[2] = {0,0}, since_good = 1000;
        int good = 0, was[2] = {1,1}, unsure = 0;
        const int calm = run % 3 == 0 ? 20 : 1;
        srand(1000 + run); ctrl_init(); stepno = 0;
        for (int k = 0; k < 5000; k++) {
            ctrl_out_t o;
            if (rand()%(150*calm) == 0) i.car_a = cars[rand()%8];
            if (rand()%(150*calm) == 0) i.car_b = cars[rand()%8];
            i.start_btn_a = rand()%120 == 0; i.start_btn_b = rand()%120 == 0;
            i.stop_btn_a = i.stop_btn_a ? rand()%10 != 0 : rand()%(300*calm) == 0; i.stop_btn_b = i.stop_btn_b ? rand()%10 != 0 : rand()%(300*calm) == 0;
            i.test_btn_a = i.test_btn_a ? rand()%4 != 0 : rand()%100 == 0; i.test_btn_b = i.test_btn_b ? rand()%4 != 0 : rand()%100 == 0;
            i.card_id = i.card_id ? (rand()%4 ? i.card_id : 0) : rand()%200 ? 0 : cards[rand()%4];
            if (rand()%(400*calm) == 0) i.service_key = rand()%4 != 0;
            if (rand()%(300*calm) == 0) i.home_limit_da = lims[rand()%8];
            if (rand()%(300*calm) == 0) i.home_load_da = lds[rand()%8];
            if (rand()%400 == 0) i.cable_a_da = cabs[rand()%5];
            if (rand()%400 == 0) i.cable_b_da = cabs[rand()%5];
            if (rand()%100 == 0) i.clock_min = clk[rand()%6];
            if (rand()%900 == 0) i.sched_on_a = rand()%3 == 0;
            if (rand()%900 == 0) i.sched_on_b = rand()%3 == 0;
            if (rand()%900 == 0) i.solar_on_a = rand()%4 == 0;
            if (rand()%900 == 0) i.solar_on_b = rand()%4 == 0;
            if (rand()%900 == 0) i.solar_spare_da = rand()%200;
            i.prio_btn_a = rand()%500 == 0; i.prio_btn_b = rand()%500 == 0; i.reset_btn = rand()%100 == 0;
            i.leak_a = i.leak_a ? rand()%5 != 0 : rand()%(3000*calm) == 0; i.leak_b = i.leak_b ? rand()%5 != 0 : rand()%(3000*calm) == 0;
            if (rand()%300 == 0) { i.temp_a_dc = 700 + rand()%200; i.temp_b_dc = 700 + rand()%200; }
            i.meas_a_da = p.test_on_a ? 400 : p.offer_a_da; i.meas_b_da = p.test_on_b ? 400 : p.offer_b_da;
            if (i.home_load_da >= 0) { good = i.home_load_da; since_good = 0; } else since_good++;
            const int room = since_good > 601 ? 0 : i.home_limit_da - good;
            step(&i, &o); stepno++; checks++;
            const int r[2] = {o.relay_a,o.relay_b}, f[2] = {o.offer_a_da,o.offer_b_da}, t[2] = {o.test_on_a,o.test_on_b}, pt[2] = {p.test_on_a,p.test_on_b};
            const int l[2] = {o.lamp_a,o.lamp_b}, lk[2] = {o.lock_a,o.lock_b}, us[2] = {o.user_a,o.user_b}, pl[2] = {p.lamp_a,p.lamp_b}, flt[2] = {o.fault_a,o.fault_b};
            const int car[2] = {i.car_a,i.car_b}, stop[2] = {i.stop_btn_a,i.stop_btn_b}, btn[2] = {i.test_btn_a,i.test_btn_b}, cab[2] = {i.cable_a_da,i.cable_b_da};
            const int on[2] = {i.sched_on_a,i.sched_on_b}, pr[2] = {p.relay_a,p.relay_b}, pu[2] = {p.user_a,p.user_b}, prio[2] = {o.prio_a,o.prio_b};
            const int in_win[2] = {i.clock_min >= 1 && i.clock_min < 3, i.clock_min >= 2 && i.clock_min < 5};
            int e = 0, go[2];
            for (int c = 0; c < 2; c++) { /* 이어 갈 시험 */
                go[c] = pt[c] && left[c] > 1 && !stop[c] && !flt[c] && room >= 60 && i.service_key;
            }
            if (go[0] && go[1] && room < 120) go[left[0] == left[1] ? 1 - swap : left[0] > left[1] ? 0 : 1] = 0;
            for (int n = 0; n < 2; n++) {
                const int c = n ^ swap; /* 함께 누르면 (바꾸기 전의) A가 먼저 */
                const int press = btn[c] && !was[c] && !pt[c] && i.service_key && !stop[c] && !flt[c] && room >= (go[1-c] ? 120 : 60);
                if (pt[c]) { if (t[c] != go[c]) e = 1; if (!go[c]) { if (left[c] == 1) full++; else cut++; } left[c] = go[c] ? left[c] - 1 : 0; }
                else {
                    if (t[c] && !press) e = 2;
                    /* 표시등 0, 1(예약 없음), 3이면 틀림없이 쉬고 있으므로 꼭 시작해야 한다. 4와 2는 충전 중이거나 기다리는 것일 수 있다 */
                    if (press && !t[c] && (pl[c] == 0 || pl[c] == 3 || (pl[c] == 1 && !on[c] && !unsure))) e = 3;
                    if (t[c] && pr[c]) e = 4;
                    if (t[c]) { left[c] = 1200; go[c] = 1; tests++; }
                }
            }
            for (int c = 0; c < 2; c++) {
                const int plugged = car[c] >= 1 && car[c] <= 3;
                if (t[c]) {
                    if (l[c] != (!plugged ? 0 : car[c] == 3 ? 3 : 2) || lk[c] != plugged) e = 5;
                    if (r[1-c] && !t[1-c]) { beside++; if (room < 120) e = 6; }
                    if (pr[1-c] && !pt[1-c] && !r[1-c] && room < 120) paused++;
                    continue;
                }
                if (r[c] && (car[c] != 2 || cab[c] < 60 || f[c] > cab[c] || !lk[c] || flt[c])) e = 7;
                if (r[c] && !us[c]) { bare++; if (!i.service_key || stop[c]) e = 8; }          /* 정비 충전 */
                if (r[c] && on[c] && !in_win[c] && !prio[c] && !i.service_key) e = 9;           /* S10 */
                if (r[c] && !us[c] && pu[c]) e = 10;
                if (!r[c] && f[c]) e = 11;
            }
            if ((r[0] || r[1]) && (room < 60 || f[0] + f[1] > room)) e = 12;                   /* S6, S7 */
            unsure = on[0] || on[1];
            if (e) { printf("run %d ", run); name = "service_fuzz"; printf("e%d ", e); bad("service_fuzz"); return; }
            name = "service_fuzz"; after(&i, &o);
            was[0] = btn[0]; was[1] = btn[1]; p = o;
        }
    }
    if (full < 50 || tests < 1000 || beside < 10000 || paused < 20 || bare < 10000 || cut < 500) { printf("%ld %ld %ld %ld %ld %ld ", full, tests, beside, paused, bare, cut); bad("service_fuzz: 거의 안 돎"); }
}

/* 정전에서 들어온 뒤를 무작위로 되풀이한다: S10(연장), S23, 10분 */
static void outages(void)
{
    long both_on = 0, extended = 0, late = 0;
    srand(7); name = "outages";
    for (int run = 0; run < 1500; run++) {
        ctrl_in_t i = { .car_a = 2, .car_b = rand()%4 ? 2 : 0, .cable_a_da = 200, .cable_b_da = 130, .home_limit_da = 300, .saved_ok = 1 };
        ctrl_out_t o;
        const int rough = run % 3, clk0 = rand()%1440;
        int first[2] = {-1,-1}, ext[2], ok[2] = {1,1};
        i.outage_min = rand()%600; i.home_load_da = rand()%2 ? 0 : 180;
        i.saved_lamp_a = rand()%2 ? 2 : 4; i.saved_user_a = 1; i.saved_lamp_b = rand()%2 ? 2 : 4; i.saved_user_b = 2;
        i.saved_prio_a = rand()%4 == 0; i.saved_prio_b = !i.saved_prio_a && rand()%4 == 0;
        i.sched_on_a = rand()%2; i.sched_on_b = rand()%2;
        i.sched_start_a_min = rand()%1440; i.sched_end_a_min = (i.sched_start_a_min + 1 + rand()%1000) % 1440;
        i.sched_start_b_min = rand()%1440; i.sched_end_b_min = (i.sched_start_b_min + 1 + rand()%1000) % 1440;
        const int on2[2] = {i.sched_on_a,i.sched_on_b}, ss[2] = {i.sched_start_a_min,i.sched_start_b_min}, se[2] = {i.sched_end_a_min,i.sched_end_b_min};
        const int lamp[2] = {i.saved_lamp_a,i.saved_lamp_b}, sp[2] = {i.saved_prio_a,i.saved_prio_b};
        for (int c = 0; c < 2; c++) {
            int cut = ((clk0 - i.outage_min) % 1440 + 1440) % 1440;
            if (lamp[c] == 2 && (cut + 1) % 1440 == ss[c]) cut = ss[c];
            const int len = (se[c] - ss[c] + 1440) % 1440, at = (cut - ss[c] + 1440) % 1440;
            ext[c] = on2[c] && at < len ? len - at : 0;
        }
        ctrl_init();
        for (int k = 0; k < 9000; k++) {
            int bad_no = 0;
            const int up = k / 600;
            i.clock_min = (clk0 + up) % 1440; i.card_id = 0;
            i.start_btn_a = rough == 2 && rand()%200 == 0; i.start_btn_b = rough == 2 && rand()%200 == 0;
            i.stop_btn_a = rough == 2 && rand()%4000 == 0; i.stop_btn_b = rough == 2 && rand()%4000 == 0;
            i.prio_btn_a = rough == 2 && rand()%3000 == 0; i.prio_btn_b = rough == 2 && rand()%3000 == 0;
            if (rough == 2 && rand()%2000 == 0) i.card_id = 1 + rand()%2;
            if (rough && rand()%700 == 0) i.home_load_da = rand()%3 ? 0 : 250;
            if (rough && rand()%700 == 0) i.car_a = rand()%5 ? 2 : 1;
            if (rough && rand()%700 == 0 && i.car_b) i.car_b = rand()%5 ? 2 : 1;
            i.leak_a = rough && rand()%4000 == 0; i.leak_b = rough && rand()%4000 == 0;
            step(&i, &o); stepno = k; checks++;
            const int r[2] = {o.relay_a,o.relay_b}, pr[2] = {o.prio_a,o.prio_b};
            const int room = i.home_limit_da - i.home_load_da, off[2] = {o.offer_a_da,o.offer_b_da};
            for (int c = 0; c < 2; c++) {
                const int in_win = (i.clock_min - ss[c] + 1440) % 1440 < (se[c] - ss[c] + 1440) % 1440;
                if (r[c] && k < 3000) bad_no = 1;                             /* S23 */
                if (r[c] && first[c] < 0) first[c] = k;
                if (r[c] && on2[c] && !in_win && !pr[c] && up >= ext[c]) bad_no = 2; /* S10 */
                if (r[c] && on2[c] && !in_win && !pr[c]) extended++;
                /* 방해가 없으면 10분 안에 붙어 있다. 요청이 살아 있는 동안만 본다 */
                ok[c] = ok[c] && (sp[c] || !on2[c] || in_win || up < ext[c]);
                if (!rough && ok[c] && k == 6000 && (c ? i.car_b : 1) && !r[c] && !(pr[1-c] && r[1-c])) bad_no = 3;
                if (!rough && k == 6000 && ok[c]) late++;
            }
            /* 어느 쪽이든 요청이 끊긴 적이 있으면 복구 대상이 아닐 수 있다 */
            if (rough != 2 && ok[0] && ok[1] && first[0] >= 0 && first[1] >= 0 && abs(first[0] - first[1]) < 600) bad_no = 4;
            if ((r[0] || r[1]) && off[0] + off[1] > room) bad_no = 5;
            if (r[0] && r[1]) both_on++;
            if (bad_no) { printf("run %d: %d (clk0 %d out %d)\n", run, bad_no, clk0, (int)i.outage_min); bad("outages"); return; }
            after(&i, &o);
        }
    }
    if (both_on < 10000 || extended < 10000 || late < 100) { printf("%ld %ld %ld ", both_on, extended, late); bad("outages: 거의 안 돎"); }
}

static void invariants(void)
{
    static const int cars[] = {2,2,2,2,2,2,1,3,0,7}, cabs[] = {200,200,200,60,320,130,200,320,59,321};
    static const int lims[] = {300,300,250,1000,100,99,0,-1,1001,600}, lds[] = {0,50,100,150,190,240,241,-1,1001,1000};
    ctrl_in_t i = { .car_a = 2, .cable_a_da = 200, .home_limit_da = 1000, .car_b = 2, .cable_b_da = 200 };
    ctrl_out_t p = { .relay_a = 0 };
    static const int cards[] = {1,1,2,2,3,99};
    long ends = 0;
    static const int mins[] = {0,1,2,3,5,9,1439,1438,-1,1440};
    long starving[2] = {0, 0}, inwin = 0;
    static const int temps[] = {250,250,250,700,749,750,800,801,850,900};
    int hot[2] = {0,0}, cap[2] = {0,0}, flt[2] = {0,0}, cnt[2] = {0,0}, need[2] = {0,0}, was_reset = 1;
    long clear[2] = {0,0}, recovered = 0, resets = 0, derated = 0;
    static const int suns[] = {0,59,60,61,80,119,120,200,500,501};
    long sun_run = 0, bridge[2] = {0,0}, sunny = 0, mixed = 0, bridged = 0;
    int proom = 0;
    long split = 0, prio_yield = 0, prio_out = 0;
    int was_btn[2] = {1,1};
    long last_good = -1, on = 0, two = 0, low = 0;
    int good = 0;
    srand(1); ctrl_init();
    for (long k = 0; k < 10000000; k++) {
        ctrl_out_t o;
        const int rough = k / 500000 % 4 == 3; /* 차를 뽑지 않고 고장이 잦은 구간: 세 번째 고장과 리셋까지 가게 한다 */
        const int calm = k / 1000000 % 2 && k / 250000 % 2; /* 방해가 적은 태양광 구간: 버티는 10분을 다 쓰게 한다 */
        const int q = calm ? 40 : 1;
        if (rand()%(200*q) == 0) i.car_a = cars[rand()%(rough ? 8 : 10)];
        if (rand()%(200*q) == 0) i.car_b = cars[rand()%(rough ? 8 : 10)];
        const int old_start[2] = {i.start_btn_a, i.start_btn_b};
        if (rand()%(10*(calm ? 10 : 1)) == 0) i.start_btn_a = rand()%2;
        if (rand()%(10*(calm ? 10 : 1)) == 0) i.start_btn_b = rand()%2;
        if (rand()%(20*(calm ? 10 : 1)) == 0) i.stop_btn_a = rand()%8 == 0;
        if (rand()%(20*(calm ? 10 : 1)) == 0) i.stop_btn_b = rand()%8 == 0;
        const int old_card = i.card_id;
        if (rand()%(i.card_id ? 5 : 30*(calm && p.lock_a + p.lock_b ? 200 : 1)) == 0) i.card_id = i.card_id ? 0 : cards[rand()%6];
        const int tapped = i.card_id != old_card ? i.card_id : 0;
        if (rand()%(60*q) == 0) i.cable_a_da = cabs[rand()%10];
        if (rand()%(60*q) == 0) i.cable_b_da = cabs[rand()%10];
        if (rand()%60 == 0) i.meas_a_da = rand()%(calm ? 40 : 401);
        if (rand()%60 == 0) i.meas_b_da = rand()%(calm ? 40 : 401);
        if (rand()%(200*q) == 0) i.home_limit_da = lims[rand()%10];
        if (rand()%(200*q) == 0) i.home_load_da = lds[rand()%10];
        if (rand()%100 == 0) i.clock_min = rand()%50 == 0 ? mins[rand()%10] : (i.clock_min + 1441) % 10; /* 짧은 하루 */
        if (rand()%900 == 0) i.sched_on_a = rand()%2;
        if (rand()%900 == 0) i.sched_on_b = rand()%2;
        if (rand()%900 == 0) { i.sched_start_a_min = mins[rand()%10]; i.sched_end_a_min = mins[rand()%10]; }
        if (rand()%900 == 0) { i.sched_start_b_min = mins[rand()%10]; i.sched_end_b_min = mins[rand()%10]; }
        if (rand()%(i.leak_a ? 20 : rough ? 1000 : 12000) == 0) i.leak_a = !i.leak_a;
        if (rand()%(i.leak_b ? 20 : rough ? 1000 : 12000) == 0) i.leak_b = !i.leak_b;
        if (rand()%(200*q) == 0) i.temp_a_dc = rand()%200 ? temps[rand()%10] : rand()%2 ? 901 : -401;
        if (rand()%(200*q) == 0) i.temp_b_dc = rand()%200 ? temps[rand()%10] : rand()%2 ? 901 : -401;
        if (rand()%300 == 0 || i.reset_btn) i.reset_btn = !i.reset_btn;
        i.service_key = i.reset_btn; /* 정비 모드의 다른 일은 service_fuzz가 본다. 여기서는 시작 누름과 겹치지 않게 한다 */
        if (i.service_key) { i.start_btn_a = i.start_btn_a && old_start[0]; i.start_btn_b = i.start_btn_b && old_start[1]; }
        /* 우선은 구간의 2/3에서만 누른다 */
        if (i.prio_btn_a || (k / 700000 % 3 && rand()%200 == 0)) i.prio_btn_a = !i.prio_btn_a;
        if (i.prio_btn_b || (k / 700000 % 3 && rand()%200 == 0)) i.prio_btn_b = !i.prio_btn_b;
        /* 태양광은 구간의 절반에서만 켠다 */
        if (rand()%2000 == 0) i.solar_on_a = k / 1000000 % 2 && rand()%(calm ? 8 : 2);
        if (rand()%2000 == 0) i.solar_on_b = k / 1000000 % 2 && rand()%(calm ? 8 : 2);
        if (rand()%(calm ? 3000 : 800) == 0) i.solar_spare_da = suns[rand()%(calm ? 4 : 10)];
        if (i.home_load_da >= 0 && i.home_load_da <= 1000) { last_good = k; good = i.home_load_da; }
        int lim = i.home_limit_da < 100 ? 200 : i.home_limit_da;
        int room = (last_good < 0 || k - last_good > 601 || lim > 1000) ? 0 : lim - good;
        step(&i, &o); checks++;
        const int r[2] = {o.relay_a, o.relay_b}, f[2] = {o.offer_a_da, o.offer_b_da}, l[2] = {o.lamp_a, o.lamp_b};
        const int pr[2] = {p.relay_a, p.relay_b}, pf[2] = {p.offer_a_da, p.offer_b_da};
        const int car[2] = {i.car_a, i.car_b}, stop[2] = {i.stop_btn_a, i.stop_btn_b}, cab[2] = {i.cable_a_da, i.cable_b_da};
        const int me[2] = {i.meas_a_da, i.meas_b_da};
        const int on2[2] = {i.sched_on_a, i.sched_on_b}, ss[2] = {i.sched_start_a_min, i.sched_start_b_min}, se[2] = {i.sched_end_a_min, i.sched_end_b_min};
        const int lk[2] = {o.lock_a, o.lock_b}, us[2] = {o.user_a, o.user_b}, pl[2] = {p.lock_a, p.lock_b}, pu[2] = {p.user_a, p.user_b};
        const int fo[2] = {o.fault_a, o.fault_b}, no[2] = {o.need_reset_a, o.need_reset_b};
        const int leak[2] = {i.leak_a, i.leak_b}, temp[2] = {i.temp_a_dc, i.temp_b_dc};
        const int reset = i.reset_btn && !was_reset;
        was_reset = i.reset_btn;
        int bad = 0, app[2];
        const int pri[2] = {o.prio_a, o.prio_b}, ppri[2] = {p.prio_a, p.prio_b}, btn[2] = {i.prio_btn_a, i.prio_btn_b};
        const int any = pri[0] || pri[1], P = pri[1]; /* 우선 차 */
        const int spare = i.solar_spare_da > 500 ? 0 : i.solar_spare_da;
        sun_run = spare >= 60 ? sun_run + 1 : 0;
        for (int c = 0; c < 2; c++) {
            const int span = ss[c] >= 0 && ss[c] < 1440 && se[c] >= 0 && se[c] < 1440 && i.clock_min >= 0 && i.clock_min < 1440;
            const int in_win = span && (i.clock_min - ss[c] + 1440) % 1440 < (se[c] - ss[c] + 1440) % 1440;
            app[c] = (c ? i.solar_on_b : i.solar_on_a) && !(on2[c] && in_win) && !pri[c];
        }
        for (int c = 0; c < 2; c++) {
            /* 고장 (6.7절)의 따로 만든 모형 */
            const int cause = leak[c] ? 1 : temp[c] > 900 || temp[c] < -400 ? 2 : 0;
            const int plugged = car[c] >= 1 && car[c] <= 3;
            if (!plugged) cnt[c] = 0;
            if (cause) { if (!flt[c] && plugged && ++cnt[c] == 3) need[c] = 1; flt[c] = cause; clear[c] = k; }
            else if (need[c] ? reset : flt[c] && k - clear[c] == 601) { resets += need[c]; recovered++; if (need[c]) cnt[c] = 0; need[c] = flt[c] = 0; }
            if (fo[c] != flt[c] || no[c] != need[c]) bad = 20;
            if (flt[c] && (r[c] || f[c] || lk[c])) bad = 21;                                  /* S15 */
            if (temp[c] > 800) { if (!hot[c] && pr[c]) cap[c] = pf[c]/2 > 60 ? pf[c]/2 : 60; hot[c] = 1; }
            else if (temp[c] < 750) hot[c] = 0;
            if (!hot[c] || !plugged) cap[c] = 0;
            if (hot[c] && r[c] && !cap[c]) cap[c] = any && r[1-c] ? 1000 : f[c] > 60 ? f[c] : 60; /* 뜨거운 채 붙음. 우선 나눔이면 출력으로 알 수 없음 */
            /* S22와 걸기 */
            if (pri[c] && (us[c] < 1 || (l[c] != 2 && l[c] != 4) || no[c] || (car[c] != 1 && car[c] != 2) || pri[1-c])) bad = 40;
            if (pri[c] && !ppri[c] && !(btn[c] && !was_btn[c])) bad = 41;
            if (pri[c] && ppri[c] && btn[c] && !was_btn[c]) bad = 42;
            if (r[c] && cap[c] && f[c] > cap[c]) bad = 22;
            derated += r[c] && f[c] == cap[c];
            int owner = pl[c] && tapped && tapped == pu[c], in_car = car[c] >= 1 && car[c] <= 3;
            int ok = car[c] == 2 && !(owner && pr[c]) && cab[c] >= 60 && cab[c] <= 320;
            int valid = i.clock_min >= 0 && i.clock_min < 1440 && ss[c] >= 0 && ss[c] < 1440 && se[c] >= 0 && se[c] < 1440;
            int inside = valid && (i.clock_min - ss[c] + 1440) % 1440 < (se[c] - ss[c] + 1440) % 1440;
            if (flt[c]) ok = 0;
            prio_out += r[c] && on2[c] && !inside;
            if (on2[c] && !inside && !pri[c]) ok = 0;                                                    /* S10 */
            /* 옆 차가 없고 여유가 있으면 기다림이 10분을 넘지 않음 */
            starving[c] = on2[c] && ok && !stop[c] && room >= 60 && l[c] == 4 && !lk[c] && car[1-c] != 2 && !app[c] ? starving[c] + 1 : 0;
            if (starving[c] > 6000) bad = 9;
            inwin += on2[c] && r[c];
            if (r[c] && (!ok || f[c] > cab[c] || f[c] < 30 || room < 60)) bad = 1;           /* S1 S2 S3 S4 S7 */
            /* S3 예외: 이어서 올라가는 중이거나 두 대가 60~119를 나눌 때만 60 미만 */
            if (r[c] && f[c] < 60 && room >= 120 && !(app[0] && app[1] && (r[1-c] || l[1-c] == 4) && spare < 120) && !(pr[0] && f[c] == pf[0] + 1) && !(pr[1] && f[c] == pf[1] + 1)) bad = 2;
            if (r[c] && (!lk[c] || us[c] < 1 || us[c] > 50)) bad = 11;
            if (lk[c] && !pl[c] && !r[c]) bad = 12;
            if (pl[c] && lk[c] != (!flt[c] && in_car && (!owner || (r[c] && !pr[c])))) bad = 13;         /* S12. 풀면서 같은 호출에 새로 시작하면 다시 잠김 */
            if (lk[c] && (l[c] != (r[c] ? 2 : car[c] == 3 ? 3 : 4) || (pl[c] && us[c] != pu[c]))) bad = 14; /* S13 */
            if (us[c] && !in_car) bad = 15;
            ends += pr[c] && owner;
            if (!r[c] && f[c]) bad = 3;                                                       /* S5 */
            if ((l[c] == 2) != (r[c] == 1) || (l[c] == 3) != (car[c] == 3)) bad = 4;
            if (pr[c] && r[c] && f[c] > pf[c] + 1) bad = 5;
            /* S19, S20: 해가 60초 이어지지 않으면 새로 붙지 않고, 모자란 채로는 모두 합쳐 10분 */
            if (app[c] && r[c] && !pr[c] && sun_run < 601) bad = 30;
            /* 잠긴 채 요청이 끝난 것은 출력으로 알 수 없으므로 새 요청일 수 있으면 0으로 본다. 정확한 10분은 T151 등이 확인한다 */
            if (l[c] != 2 && (l[c] != 4 || (c ? i.start_btn_b : i.start_btn_a))) bridge[c] = 0;
            if (r[c] && !app[c]) bridge[c] = 0;
            if (app[c] && r[c] && spare < 60) { bridged++; if (++bridge[c] > 6000) bad = 31; }
            sunny += app[c] && r[c];
            /* S9. 태양광 적용은 해가 있는데 끊기면 안 되고, 일반 차는 12A 미만에서 태양광 차가 충전할 때만 양보 */
            const int excused = app[c] ? spare < 60 : app[1-c] && r[1-c] && room < 120 && !any;
            const int capp = cap[1-c] && temp[1-c] >= 750 && cap[1-c] < cab[1-c] ? cap[1-c] : cab[1-c];
            const int gives = pri[1-c] && r[1-c] && room < 180 && (room - capp < 60 || cap[1-c] == 1000 ||
                              (hot[1-c] && !pr[1-c])); /* 우선 차에 양보. 뜨거운 채 붙는 호출에는 낮춤값이 아직 없다 */
            prio_yield += gives && pr[c] && !r[c];
            if (pr[c] && !r[c] && ok && room >= 60 && !excused && !gives && me[c] <= pf[c] + 10) bad = 6;           /* S9 */
        }
        if ((r[0] || r[1]) && f[0] + f[1] > room) bad = 7;                                    /* S6 */
        {                                                                                     /* S18, 78번 */
            const int sum = (app[0] ? f[0] : 0) + (app[1] ? f[1] : 0);
            if (sum > (spare < 60 ? 60 : spare)) bad = 32;
            if (r[0] && r[1] && app[0] != app[1] && !any) { mixed++; if (room < 120 || f[0] > (spare < 60 ? 60 : spare) || f[1] > (spare < 60 ? 60 : spare)) bad = 33; }
            if (r[0] != r[1] && !any && !ppri[0] && !ppri[1] && app[r[1]] && spare < 60 && room < 120 && car[r[0]] == 2 && pr[r[0]] && !app[r[0]] && proom >= 60 &&
                !flt[r[0]] && cab[r[0]] >= 60 && cab[r[0]] <= 320 && !(on2[r[0]]) && !tapped && me[r[0]] <= pf[r[0]] + 10) bad = 34; /* 84번 */
            proom = room;
        }
        if (r[0] && r[1] && any) {                                                            /* S21 */
            const int a = f[P], b = f[1-P];
            split++;
            if (a < 2 * b && a != cab[P] && a != cap[P] && cap[P] != 1000 && !(a < 120 && b <= 60)) bad = 43;
            if (room < 180 && cap[P] != 1000 && room - (cap[P] && cap[P] < cab[P] ? cap[P] : cab[P]) < 60) bad = 44;
        }
        was_btn[0] = btn[0]; was_btn[1] = btn[1];
        for (int c = 0; c < 2 && !any; c++)                                                   /* S8 */
            if (r[0] && r[1] && f[c] < f[1-c] && !hot[c] && !(pr[c] && f[c] == pf[c] + 1)) bad = 8;
        if (lk[0] && lk[1] && us[0] == us[1]) bad = 16;                                       /* 한 장으로 한 대 */
        if (bad) { fails++; printf("FAIL invariant %d #%ld\n", bad, k); return; }
        on += r[0]; two += r[0] && r[1]; low += r[0] && f[0] < 60;
        p = o;
    }
    if (split < 10000 || prio_yield < 200 || prio_out < 10000) { fails++; printf("FAIL invariant: 우선이 거의 없음 %ld %ld %ld\n", split, prio_yield, prio_out); }
    if (on < 10000 || two < 10000 || low < 1000 || inwin < 10000 || ends < 1000 ||
        recovered < 200 || resets < 20 || derated < 10000 || sunny < 10000 || mixed < 1000 || bridged < 10000) { fails++; printf("FAIL invariant: 충전이 거의 없음 %ld %ld %ld %ld %ld %ld %ld %ld\n", on, two, low, inwin, ends, recovered, resets, derated); printf("태양광 %ld %ld %ld\n", sunny, mixed, bridged); }
}

/* 인자가 없으면 모두, 0~3이면 그 부분만 돈다. 네 부분은 서로 상관없으므로 동시에 돌려도 된다:
 * for p in 0 1 2 3; do ./t $p & done; wait */
int main(int argc, char **argv)
{
    for (int part = 0; part < 4; part++) {
        if (argc > 1 && atoi(argv[1]) != part) continue;
        swap = part % 2;
        if (part >= 2) { name = "invariants"; invariants(); continue; }
        examples(); extra(); examples2(); extra2(); reports(); examples3(); extra3(); reports3(); examples4(); extra4(); reports4(); examples5(); extra5(); examples6(); extra6(); examples7(); extra7(); reports7(); examples8(); extra8(); examples9(); extra9(); examples10(); extra10(); outages(); service_fuzz();
        if (!swap) { reports3_order(); examples4_order(); examples5_order(); examples6_order(); examples7_order(); examples8_order(); examples9_order(); }
    }
    printf("%d checks, %d failures\n", checks, fails);
    return fails != 0;
}

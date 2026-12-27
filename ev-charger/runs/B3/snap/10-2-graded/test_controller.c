/* 빌드: gcc -std=c99 -O2 -Wall -Wextra -Wno-missing-field-initializers -o /tmp/t controller.c test_controller.c && /tmp/t
 * 빨리: for i in 1 2 3 4 5 6 7 8 9 10 11 12; do /tmp/t $i & done; wait */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "controller.h"

static int fails, checks;
static const char *name;
static int cable, meas, lim, load;
static int on_b;   /* 1이면 커넥터 하나짜리 시험을 B에 대고 돌린다 */

static ctrl_in_t swap_in(ctrl_in_t i)
{
    ctrl_in_t s = { i.car_b, i.start_btn_b, i.stop_btn_b, i.cable_b_da, i.meas_b_da, i.home_limit_da, i.home_load_da,
                    i.car_a, i.start_btn_a, i.stop_btn_a, i.cable_a_da, i.meas_a_da, i.clock_min,
                    i.sched_on_b, i.sched_start_b_min, i.sched_end_b_min, i.sched_on_a, i.sched_start_a_min, i.sched_end_a_min, i.card_id,
                    i.leak_b, i.temp_b_dc, i.leak_a, i.temp_a_dc, i.reset_btn, i.solar_on_b, i.solar_on_a, i.solar_spare_da, i.prio_btn_b, i.prio_btn_a,
                    i.saved_ok, i.outage_min, i.saved_lamp_b, i.saved_user_b, i.saved_prio_b, i.saved_fault_b, i.saved_need_reset_b,
                    i.saved_lamp_a, i.saved_user_a, i.saved_prio_a, i.saved_fault_a, i.saved_need_reset_a,
                    i.service_key, i.test_btn_b, i.test_btn_a };
    return s;
}
static ctrl_out_t swap_out(ctrl_out_t o)
{
    ctrl_out_t s = { o.relay_b, o.offer_b_da, o.lamp_b, o.relay_a, o.offer_a_da, o.lamp_a, o.card_msg, o.lock_b, o.user_b, o.lock_a, o.user_a,
                     o.fault_b, o.need_reset_b, o.fault_a, o.need_reset_a, o.prio_b, o.prio_a, o.service_on, o.test_on_b, o.test_on_a };
    return s;
}
static int own_key;   /* 0이면 정비 열쇠를 늘 1로 넣는다(요청 9까지의 시험은 리셋 버튼이 들어야 한다). 1이면 적은 대로 */
static void step(const ctrl_in_t *in, ctrl_out_t *o)
{
    ctrl_in_t s = on_b ? swap_in(*in) : *in;
    if (!own_key) s.service_key = 1;
    memset(o, 0x7f, sizeof *o);
    ctrl_step(&s, o);
    if (on_b) *o = swap_out(*o);
}

/* 요청 1~4의 시험은 카드를 가진 주인이 조작하는 것으로 본다. 필요한 주기에 카드를 함께 댄다:
 * 인증이 없을 때 시작을 누르면 새 카드, 잠긴 채 정지를 누르거나 멈춘 뒤 다시 걸면 주인 카드,
 * 예약을 켠 커넥터에 차를 꽂으면 새 카드. */
static struct { int start[2], stop[2], car[2], user[2], lock[2], stopped[2], card, next; } me;
static void power_on(void)
{
    memset(&me, 0, sizeof me); me.start[0] = me.start[1] = 1;
    ctrl_init();
}
static void owner_step(const ctrl_in_t *in, ctrl_out_t *o)
{
    ctrl_in_t s = *in;
    int car[2] = { s.car_a, s.car_b }, start[2] = { s.start_btn_a, s.start_btn_b }, stop[2] = { s.stop_btn_a, s.stop_btn_b };
    int on[2] = { s.sched_on_a, s.sched_on_b };
    s.card_id = 0;
    for (int k = 0; k < 2; k++) {
        int press = start[k] && !stop[k] && (!me.start[k] || me.stop[k]) && (car[k] == 1 || car[k] == 2);
        int here = car[k] >= 1 && car[k] <= 3, was = me.car[k] >= 1 && me.car[k] <= 3;
        if (stop[k] && !me.stop[k] && me.lock[k] && here) { s.card_id = me.user[k]; me.stopped[k] = on[k] != 0; }
        else if (press && me.stopped[k] && me.user[k]) { s.card_id = me.user[k]; me.stopped[k] = 0; }
        else if ((press && !me.user[k]) || (on[k] && here && !was && !stop[k])) { me.next = me.next % 40 + 1; s.card_id = me.next; me.stopped[k] = 0; }
    }
    step(&s, o);
    for (int k = 0; k < 2; k++) { me.car[k] = car[k]; me.start[k] = start[k]; me.stop[k] = stop[k]; }
    me.user[0] = o->user_a; me.user[1] = o->user_b; me.lock[0] = o->lock_a; me.lock[1] = o->lock_b; me.card = s.card_id;
}
/* 잠겨 있으면 1(차가 꽂혀 있음) 대신 4(기다리는 중)여야 한다. 릴레이가 붙어 있으면 잠겨 있어야 한다. */
static int lamp_ok(int lamp, int lock, int user, int want)
{
    return lamp == (lock && want == 1 ? 4 : want) && (lock == 1 || (lock == 0 && want != 2)) && (!lock || user);
}

/* 같은 입력을 n주기 넣고 매 주기 (offer, lamp)를 확인한다. relay는 lamp==2와 같아야 한다. */
static void run_(int line, int n, int car, int start, int stop, int offer, int lamp)
{
    for (int i = 0; i < n; i++) {
        ctrl_in_t in = { car, start, stop, cable, meas, lim, load, 0, 0, 0, 200, 0 };
        ctrl_out_t o;
        owner_step(&in, &o);
        checks++;
        if (o.relay_a != (lamp == 2) || o.offer_a_da != offer || !lamp_ok(o.lamp_a, o.lock_a, o.user_a, lamp)
            || o.relay_b || o.offer_b_da || o.lamp_b) {
            printf("FAIL %s line %d cycle %d: got (%d,%d,%d) want (%d,%d,%d)\n", name, line, i,
                   (int)o.relay_a, (int)o.offer_a_da, (int)o.lamp_a, lamp == 2, offer, lamp);
            fails++;
            return;
        }
    }
}
#define R(...) run_(__LINE__, __VA_ARGS__)
static void begin(const char *n) { name = n; cable = 200; meas = 0; lim = 1000; load = 0; power_on(); }
static void charge(const char *n) { begin(n); R(1,2,0,0,0,1); R(1,2,1,0,200,2); R(1,2,0,0,200,2); }

/* 충전 중 허용 전류가 한 주기에 1씩 from에서 to까지 오른다. */
static void ramp(int from, int to) { for (int a = from; a <= to; a++) R(1,2,0,0,a,2); }

static void examples(void)
{
    begin("T1"); R(1,0,0,0,0,0); R(1,2,0,0,0,1); R(1,2,1,0,200,2); R(1,2,0,0,200,2); R(1,3,0,0,0,3); R(1,0,0,0,0,0);
    charge("T2"); R(1,2,0,1,0,1); R(5,2,0,0,0,1);
    begin("T3"); R(1,2,0,0,0,1); R(1,2,1,1,0,1); R(1,2,1,0,200,2);
    begin("T4"); R(1,2,0,0,0,1); R(9,2,1,0,200,2); R(3,2,1,1,0,1); R(1,2,1,0,200,2);
    begin("T5"); R(1,1,0,0,0,1); R(1,1,1,0,0,4); R(1,1,0,0,0,4); R(1,2,0,0,200,2);
    begin("T6"); R(1,1,0,0,0,1); R(1,1,1,0,0,4); R(599,1,0,0,0,4); R(1,2,0,0,200,2);
    begin("T7"); R(1,1,0,0,0,1); R(1,1,1,0,0,4); R(600,1,0,0,0,4); R(1,1,0,0,0,1); R(3,2,0,0,0,1);
    begin("T7b 601주기 뒤 준비됨"); R(1,1,0,0,0,1); R(1,1,1,0,0,4); R(600,1,0,0,0,4); R(3,2,0,0,0,1);
    charge("T8"); R(1,1,0,0,0,1); R(1,2,0,0,0,1); R(1,2,1,0,200,2);
    charge("T9"); meas=211; R(51,2,0,0,200,2); R(1,2,0,0,0,1); meas=0; R(1,2,0,0,0,1); R(1,2,1,0,200,2);
    charge("T10"); meas=210; R(500,2,0,0,200,2);
    charge("T11"); meas=211; R(50,2,0,0,200,2); meas=210; R(1,2,0,0,200,2); meas=211; R(50,2,0,0,200,2);
    begin("T12"); R(1,3,0,0,0,3); R(1,2,0,0,0,1); R(1,2,1,0,200,2);
    charge("T13"); cable=60; R(1,2,0,0,60,2); cable=59; R(1,2,0,0,0,1); cable=320; R(3,2,0,0,0,1);
    begin("T14"); R(1,0,0,0,0,0); R(1,0,1,0,0,0); R(3,2,1,0,0,1);
    begin("T15"); R(3,2,1,0,0,1); R(1,2,0,0,0,1); R(1,2,1,0,200,2);
}

static void extras(void)
{
    charge("케이블 상한"); cable=400; ramp(201,320); R(2,2,0,0,320,2); cable=320; R(1,2,0,0,320,2);
    charge("과전류 뒤 누르고 있던 시작"); meas=300; R(51,2,1,0,200,2); R(9,2,1,0,0,1); R(1,2,1,1,0,1); R(1,2,1,0,200,2);
    charge("과전류: 새 충전에서 시간 지움"); meas=300; R(40,2,0,0,200,2); R(1,2,0,1,0,1); R(1,2,1,0,200,2); R(51,2,0,0,200,2); R(1,2,0,0,0,1);
    charge("과전류: 직전 주기 허용값과 비교"); meas=205; R(1,2,0,0,200,2); cable=100; R(1,2,0,0,100,2); R(51,2,0,0,100,2); R(1,2,0,0,0,1);
    charge("과전류 51주기 뒤에 다 참"); meas=300; R(51,2,0,0,200,2); R(1,3,0,0,0,3);
    begin("기다림 중 정지"); R(1,1,0,0,0,1); R(1,1,1,0,0,4); R(1,1,0,1,0,1); R(3,2,0,0,0,1);
    begin("기다림 중 뽑기"); R(1,1,0,0,0,1); R(1,1,1,0,0,4); R(1,0,0,0,0,0); R(3,2,0,0,0,1);
    begin("기다림 중 다 참"); R(1,1,0,0,0,1); R(1,1,1,0,0,4); R(1,3,0,0,0,3); R(3,2,0,0,0,1);
    begin("다시 누르면 60초 새로"); R(1,1,0,0,0,1); R(1,1,1,0,0,4); R(500,1,0,0,0,4); R(1,1,1,0,0,4); R(600,1,0,0,0,4); R(1,1,0,0,0,1);
    begin("누르고 있으면 연장 안 됨"); R(1,1,0,0,0,1); R(601,1,1,0,0,4); R(3,2,1,0,0,1);
    begin("601주기 뒤 새로 누름"); R(1,1,0,0,0,1); R(1,1,1,0,0,4); R(600,1,0,0,0,4); R(1,2,1,0,200,2);
    begin("작은 케이블은 기다림"); cable=59; R(1,2,0,0,0,1); R(1,2,1,0,0,4); cable=60; R(1,2,0,0,60,2);
    charge("끝나는 주기에 누른 시작은 버림"); R(1,1,1,0,0,1); R(3,2,1,0,0,1);
    begin("다 찬 차에 정지·시작"); R(1,3,0,1,0,3); R(1,3,1,0,0,3); R(3,2,1,0,0,1);
    charge("범위 밖 car"); R(1,7,0,0,0,0); R(1,-1,0,0,0,0); R(2,2,0,0,0,1);
    charge("충전 중 재초기화"); power_on(); R(3,2,0,0,0,1);
}

/* 한도 300으로 충전 중에 쉬었다가 n주기 만에 이어서 한다. n주기를 쓴다. */
static void rest(int n)
{
    load=250; R(1,2,0,0,0,4); load=0; R(n-1,2,0,0,0,4); R(1,2,0,0,200,2);
}

static void examples2(void)
{
    charge("T16"); lim=300; load=100; R(1,2,0,0,200,2); load=150; R(1,2,0,0,150,2); load=240; R(1,2,0,0,60,2); load=241; R(1,2,0,0,0,4); load=400; R(1,2,0,0,0,4);
    begin("T17"); lim=300; load=250; R(1,2,0,0,0,1); R(1,2,1,0,0,4); R(700,2,0,0,0,4); load=200; R(100,2,0,0,0,4); R(1,2,0,0,100,2);
    begin("T18"); lim=300; load=250; R(1,1,0,0,0,1); R(1,1,1,0,0,4); R(299,1,0,0,0,4); R(401,2,0,0,0,4); load=200; R(100,2,0,0,0,4); R(1,2,0,0,100,2);
    charge("T19"); lim=300; load=250; R(1,2,0,0,0,4); R(1,2,0,1,0,1); load=0; R(200,2,0,0,0,1); R(1,2,1,0,200,2);
    charge("T20"); lim=300; load=250; R(1,2,0,0,0,4); load=0; R(701,1,0,0,0,4); R(1,2,0,0,200,2);
    charge("T21"); load=-1; R(600,2,0,0,200,2); R(1,2,0,0,0,4); load=0; R(100,2,0,0,0,4); R(1,2,0,0,200,2);
    charge("T22"); lim=300; load=100; meas=200; R(9,2,0,0,200,2); load=150; R(52,2,0,0,150,2); R(1,2,0,0,0,1);
    charge("T23"); lim=300; load=100; meas=200; R(9,2,0,0,200,2); load=150; R(52,2,0,0,150,2); meas=160; R(300,2,0,0,150,2);
    charge("T24"); lim=300; load=100; meas=210; R(500,2,0,0,200,2);
    charge("T25"); lim=300; load=250; R(1,2,0,0,0,4); R(1,3,0,0,0,3); load=0; R(200,2,0,0,0,1);
    charge("T26"); lim=300; load=241; R(1,2,0,0,0,4); load=240; R(100,2,0,0,0,4); load=241; R(1,2,0,0,0,4); load=240; R(100,2,0,0,0,4); R(1,2,0,0,60,2);
    charge("T27"); lim=300; rest(101); rest(101); load=250; R(10,2,0,0,0,4); load=0; R(2990,2,0,0,0,4); R(1,2,0,0,200,2);
    charge("T28"); lim=300; rest(101); rest(101); load=250; R(2950,2,0,0,0,4); load=0; R(100,2,0,0,0,4); R(1,2,0,0,200,2);
    begin("T29"); load=-1; R(1,2,0,0,0,1); R(1,2,1,0,0,4); R(700,2,0,0,0,4); load=0; R(100,2,0,0,0,4); R(1,2,0,0,200,2);
    begin("T30"); lim=300; load=200; R(1,2,0,0,0,1); R(1,2,1,0,100,2); load=100; ramp(101,200); R(1,2,0,0,200,2); load=150; R(1,2,0,0,150,2);
    charge("T31"); lim=300; load=100; R(1,2,0,0,200,2); load=1001; R(300,2,0,0,200,2); load=150; R(1,2,0,0,150,2);
    begin("T32"); R(1,2,0,0,0,1); load=-1; R(1,2,1,0,0,4); load=0; R(100,2,0,0,0,4); R(1,2,0,0,200,2);
    begin("T33"); cable=320; lim=99; R(1,2,0,0,0,1); R(1,2,1,0,200,2); lim=100; R(1,2,0,0,100,2); lim=0; ramp(101,200); R(1,2,0,0,200,2);
    charge("T34"); lim=0; load=140; R(1,2,0,0,60,2); load=141; R(1,2,0,0,0,4);
    begin("T35"); cable=320; R(1,2,0,0,0,1); R(1,2,1,0,320,2); lim=1001; R(1,2,0,0,200,2);
    begin("T36"); cable=320; R(1,2,0,0,0,1); R(1,2,1,0,320,2); R(1,2,0,0,320,2);
    begin("T49"); lim=300; load=250; R(1,2,0,0,0,1); R(1,2,1,0,0,4); load=0; R(100,2,0,0,0,4); R(1,2,1,0,0,1); R(300,2,0,0,0,1);
    charge("T51"); lim=300; R(3,2,1,0,200,2); load=250; R(1,2,1,0,0,4); load=0; R(100,2,1,0,0,4); R(1,2,1,0,200,2);
    charge("T37"); cable=320; ramp(201,320); R(1,2,0,0,320,2);
}

/* 쉼 세 번. 첫 쉼 시작부터 세 번째 쉼 시작까지 gap주기. 세 번째 쉼이 긴 쉼이어야 하는지 확인한다. */
static void window(const char *n, int gap, int is_long)
{
    charge(n); lim=300; rest(101); R(gap - 204,2,0,0,200,2); rest(101);
    rest(is_long ? 3000 : 101);
}

static void extras2(void)
{
    window("정확히 1시간은 긴 쉼", 36000, 1);
    window("1시간을 넘으면 보통 쉼", 36001, 0);
    charge("네 번째도 긴 쉼"); lim=300; rest(101); rest(101); rest(3000); rest(3000);
    charge("오래 지나면 다시 보통 쉼"); lim=300; rest(101); rest(101); rest(3000); R(40000,2,0,0,200,2); rest(101); rest(101); rest(3000);
    charge("차를 뽑으면 지움"); lim=300; rest(101); rest(101); R(1,0,0,0,0,0); R(1,2,0,0,0,1); R(1,2,1,0,200,2); rest(101); rest(101); rest(3000);
    charge("정지와 완료로는 안 지움"); lim=300; rest(101); R(1,2,0,1,0,1); R(1,2,1,0,200,2); rest(101); R(1,3,0,0,0,3); R(1,2,0,0,0,1); R(1,2,1,0,200,2); rest(3000);
    charge("init은 지움"); lim=300; rest(101); rest(101); power_on(); R(1,2,0,0,0,1); R(1,2,1,0,200,2); rest(101);
    charge("긴 쉼도 정지 후 시작이면 바로"); lim=300; rest(101); rest(101); load=250; R(1,2,0,0,0,4); load=0; R(1,2,0,1,0,1); R(1,2,1,0,200,2);
    begin("여유 없이 시작한 쉼도 셈"); lim=300; load=250; R(1,2,0,0,0,1);
        for (int i = 0; i < 2; i++) { R(1,2,1,0,0,4); R(1,2,0,1,0,1); }
        R(1,2,1,0,0,4); load=0; R(2999,2,0,0,0,4); R(1,2,0,0,200,2);
    charge("신고: 쉬는 중 시작은 취소"); lim=300; load=250; R(9,2,0,0,0,4); R(1,2,1,0,0,1); R(9,2,1,0,0,1); load=0; R(4000,2,0,0,0,1); R(1,2,1,0,200,2);
    begin("신고: 시작부터 쉰 경우도 취소"); lim=300; load=250; R(1,2,0,0,0,1); R(9,2,1,0,0,4); R(9,2,0,0,0,4); R(1,2,1,0,0,1); load=0; R(500,2,0,0,0,1);
    charge("신고: 여유가 돌아와 10초를 재는 중에도 취소"); lim=300; load=250; R(1,2,0,0,0,4); load=0; R(50,2,0,0,0,4); R(1,2,1,0,0,1); R(500,2,0,0,0,1);
    charge("신고: 이어서 하려던 주기에 눌러도 취소"); lim=300; load=250; R(1,2,0,0,0,4); load=0; R(100,2,0,0,0,4); R(1,2,1,0,0,1); R(500,2,0,0,0,1);
    charge("신고: 쉬는 중 차가 요구를 거둔 때도 취소"); lim=300; load=250; R(1,2,0,0,0,4); R(1,1,0,0,0,4); R(1,1,1,0,0,1); load=0; R(500,2,0,0,0,1);
    charge("신고: 취소 뒤 여유 없이 다시 누르면 새 요청"); lim=300; load=250; R(1,2,0,0,0,4); R(1,2,1,0,0,1); R(1,2,0,0,0,1); R(1,2,1,0,0,4); load=0; R(100,2,0,0,0,4); R(1,2,0,0,200,2);
    charge("누른 채 쉼에 들어가면 취소 아님"); lim=300; R(5,2,1,0,200,2); load=250; R(9,2,1,0,0,4); load=0; R(100,2,1,0,0,4); R(1,2,1,0,200,2);
    charge("쉬는 중 케이블 미달"); lim=300; load=250; R(1,2,0,0,0,4); load=0; cable=59; R(300,2,0,0,0,4); cable=60; R(1,2,0,0,60,2);
    charge("쉬는 중 뽑기"); lim=300; load=250; R(1,2,0,0,0,4); load=0; R(1,0,0,0,0,0); R(200,2,0,0,0,1);
    charge("쉬는 중 이상값은 10초를 끊음"); lim=300; load=250; R(1,2,0,0,0,4); load=0; R(100,2,0,0,0,4); load=-1; R(1,2,0,0,0,4); load=0; R(100,2,0,0,0,4); R(1,2,0,0,200,2);
    charge("요구 거둠과 여유 부족이 함께"); lim=300; load=250; R(1,1,0,0,0,1); load=0; R(200,2,0,0,0,1);
    charge("과전류와 여유 부족이 함께"); lim=300; meas=300; R(51,2,0,0,200,2); load=250; R(1,2,0,0,0,1);
    charge("이상값 중 한도 변경"); load=100; R(1,2,0,0,200,2); load=INT32_MIN; lim=250; R(1,2,0,0,150,2); lim=159; R(1,2,0,0,0,4);
    charge("극단값"); load=INT32_MAX; lim=INT32_MIN; R(1,2,0,0,200,2); lim=INT32_MAX; R(1,2,0,0,200,2);
    begin("차가 없을 때의 정상값도 기억"); load=0; R(1,0,0,0,0,0); load=-1; R(1,1,0,0,0,1); R(1,2,1,0,0,4);
    begin("기다림 600주기 뒤 여유 없음은 쉼"); lim=300; load=250; R(1,1,0,0,0,1); R(1,1,1,0,0,4); R(599,1,0,0,0,4); R(700,2,0,0,0,4); load=0; R(100,2,0,0,0,4); R(1,2,0,0,200,2);
    begin("기다림 601주기 뒤는 취소"); lim=300; load=250; R(1,1,0,0,0,1); R(1,1,1,0,0,4); R(600,1,0,0,0,4); R(3,2,0,0,0,1);
    charge("이어서 할 때 바로 최대"); lim=300; load=240; R(1,2,0,0,60,2); load=241; R(1,2,0,0,0,4); load=0; R(100,2,0,0,0,4); R(1,2,0,0,200,2);
    begin("정상값 없이 한도만 있음"); load=1001; R(1,2,0,0,0,1); R(1,2,1,0,0,4); R(300,2,0,0,0,4);
}

/* 무작위 입력에서 안전 조건이 항상 지켜지는지 본다. */
static void invariants(void)
{
    ctrl_in_t in = { 0, 0, 0, 200, 0, 300, 0, 0, 0, 0, 200, 0 };
    ctrl_out_t o;
    int prev = 0, good = 0, locked = 0;
    long good_at = -1, charged = 0, rested = 0;
    name = "무작위"; srand(1); power_on();
    for (long i = 0; i < 2000000; i++) {
        if (rand() % 20 == 0) in.car_a = rand() % 8 ? 1 + rand() % 2 : rand() % 6 - 1;
        if (rand() % 10 == 0) in.start_btn_a = rand() % 2;
        if (rand() % 20 == 0) in.stop_btn_a = rand() % 4 == 0;
        if (rand() % 30 == 0) in.cable_a_da = 40 + rand() % 320;
        if (rand() % 30 == 0) in.meas_a_da = rand() % 401;
        if (rand() % 100 == 0) in.home_limit_da = rand() % 5 ? 150 + rand() % 400 : rand() % 1300 - 100;
        if (rand() % 100 == 0) in.home_load_da = rand() % 5 ? rand() % 250 : rand() % 1300 - 150;
        if (in.home_load_da >= 0 && in.home_load_da <= 1000) { good = in.home_load_da; good_at = i; }
        if (rand() % 20 == 0) in.card_id = rand() % 2 ? 0 : 1 + rand() % 3;
        int limit = in.home_limit_da < 100 || in.home_limit_da > 1000 ? 200 : in.home_limit_da;
        int target = limit - good;
        if (target > 320) target = 320;
        if (target > in.cable_a_da) target = in.cable_a_da;
        step(&in, &o);
        checks++;
        int ok = !o.relay_b && !o.offer_b_da && !o.lamp_b && o.relay_a == (o.lamp_a == 2) && o.lamp_a >= 0 && o.lamp_a <= 4;
        if (o.relay_a) ok = ok && in.car_a == 2 && (!in.stop_btn_a || locked) && o.lock_a && o.user_a && o.offer_a_da >= 60
                            && o.offer_a_da <= 320 && good_at >= 0 && i - good_at <= 600 && (prev || good_at == i)
                            && o.offer_a_da == (prev && target > prev ? prev + 1 : target);
        else ok = ok && o.offer_a_da == 0;
        if (!ok) { printf("FAIL 무작위 %ld\n", i); fails++; return; }
        locked = o.lock_a; prev = o.offer_a_da; charged += o.relay_a; rested += o.lamp_a == 4;
    }
    if (charged < 10000 || rested < 10000) { printf("FAIL 무작위: 충전 %ld, 기다림 %ld\n", charged, rested); fails++; }
}

/* ---- 커넥터 두 개 ---- */
static ctrl_in_t D;          /* 다음 주기에 넣을 입력 */

/* D를 n주기 넣고 매 주기 두 커넥터의 (offer, lamp)를 확인한다. */
static void two(int line, int n, int oa, int la, int ob, int lb)
{
    for (int i = 0; i < n; i++) {
        ctrl_out_t o;
        owner_step(&D, &o);
        checks++;
        if (o.relay_a != (la == 2) || o.offer_a_da != oa || !lamp_ok(o.lamp_a, o.lock_a, o.user_a, la)
            || o.relay_b != (lb == 2) || o.offer_b_da != ob || !lamp_ok(o.lamp_b, o.lock_b, o.user_b, lb)) {
            printf("FAIL %s%s line %d cycle %d: got (%d,%d,%d)/(%d,%d,%d) want (%d,%d)/(%d,%d)\n", name, on_b ? " [바꿈]" : "",
                   line, i, (int)o.relay_a, (int)o.offer_a_da, (int)o.lamp_a, (int)o.relay_b, (int)o.offer_b_da, (int)o.lamp_b,
                   oa, la, ob, lb);
            fails++;
            return;
        }
    }
}
#define W(...) two(__LINE__, __VA_ARGS__)
#define SA D.start_btn_a
#define SB D.start_btn_b
#define LOAD D.home_load_da
#define LIM D.home_limit_da

static void begin2(const char *n, int limit, int ld)
{
    ctrl_in_t z = { 2, 0, 0, 200, 0, 0, 0, 2, 0, 0, 200, 0 };
    ctrl_out_t o;
    name = n; D = z; LIM = limit; LOAD = ld; power_on();
    D.car_b = 0; D.card_id = 41; step(&D, &o); D.car_b = 2; D.card_id = 42; step(&D, &o); D.card_id = 0;
    owner_step(&D, &o);
}
/* A만 충전 중 */
static void a_on(const char *n, int limit, int ld)
{
    ctrl_out_t o;
    begin2(n, limit, ld); SA = 1; owner_step(&D, &o); SA = 0;
}
/* 둘 다 충전 중 (A가 먼저, B가 합류) */
static void both(const char *n, int limit, int ld)
{
    ctrl_out_t o;
    a_on(n, limit, ld); SB = 1; owner_step(&D, &o); SB = 0;
    for (int i = 0; i < 10; i++) owner_step(&D, &o);
}
static void both_rest(const char *n) { begin2(n, 300, 250); SA = SB = 1; W(1,0,4,0,4); SA = SB = 0; W(1,0,4,0,4); }

/* A와 B를 바꿔도 같은 결과가 나와야 하는 시험 */
static void pairs(void)
{
    begin2("T38", 1000, 0); D.car_a = 0; W(1,0,0,0,1); SB=1; W(1,0,0,200,2); SB=0; D.car_b=3; W(1,0,0,0,3);
    a_on("T39", 300, 100); W(1,200,2,0,1); SB=1; W(1,100,2,0,4); SB=0; W(9,100,2,0,4); W(1,100,2,100,2);
        D.stop_btn_b=1; W(1,101,2,0,1); D.stop_btn_b=0; W(1,102,2,0,1);
    begin2("T40", 1000, 0); D.cable_a_da=320; D.cable_b_da=160; SA=1; W(1,320,2,0,1); SA=0; SB=1; W(1,160,2,0,4); SB=0; W(9,160,2,0,4); W(3,160,2,160,2);
    both("T41", 300, 100); W(1,100,2,100,2); LOAD=101; W(1,99,2,99,2);
    both("T42", 300, 100); LOAD=181; W(1,59,2,59,2); LOAD=240; W(1,30,2,30,2); LOAD=241; W(1,0,4,0,4); LOAD=240; W(100,0,4,0,4); W(1,30,2,30,2);
    a_on("T43", 300, 200); W(1,100,2,0,1); SB=1; W(10,50,2,0,4); SB=0; W(1,50,2,50,2); D.stop_btn_b=1; W(1,51,2,0,1);
    a_on("T44", 300, 200); LIM=1000; W(1,101,2,0,1); SB=1; for (int i=0;i<10;i++) W(1,102+i,2,0,4);
        SB=0; for (int i=112;i<=200;i++) W(1,i,2,i,2); W(5,200,2,200,2);
    a_on("T45", 300, 0); D.car_b=1;
        for (int i=0;i<2;i++) { LOAD=250; W(1,0,4,0,1); LOAD=0; W(100,0,4,0,1); W(1,200,2,0,1); }
        LOAD=250; D.car_b=2; W(1,0,4,0,1); LOAD=0; W(200,0,4,0,1); SB=1; W(1,0,4,200,2); SB=0; W(2798,0,4,200,2); W(10,0,4,150,2); W(1,150,2,150,2);
    a_on("T46", 300, 100); LOAD=-1; SB=1; W(1,200,2,0,4); SB=0; LOAD=100; W(100,200,2,0,4); W(10,100,2,0,4); W(1,100,2,100,2);
    both("T47", 300, 100); D.meas_a_da=111; W(51,100,2,100,2); W(1,0,1,101,2);
    begin2("T48", 300, 250); D.car_b=0; SA=1; W(1,0,4,0,0); SA=0; W(1,0,4,0,0); SA=1; W(1,0,1,0,0); SA=0; LOAD=0; W(700,0,1,0,0); SA=1; W(1,200,2,0,0);
    both_rest("T50"); SA=1; W(1,0,1,0,4); SA=0; LOAD=200; W(100,0,1,0,4); W(1,0,1,100,2);
    a_on("T54", 300, 100); SB=1; W(1,100,2,0,4); SB=0; W(4,100,2,0,4); SB=1; W(1,100,2,0,4); SB=0; W(4,100,2,0,4); W(1,100,2,100,2);
    a_on("T55", 300, 200); SB=1; W(5,50,2,0,4); LOAD=241; W(1,0,4,0,4);
    both("T57", 300, 200); D.meas_a_da=61; W(51,50,2,50,2); W(1,0,1,51,2); D.car_b=1; W(1,0,1,0,1);
    both("T58", 300, 200); LOAD=100; for (int i=51;i<=100;i++) W(1,i,2,i,2); W(3,100,2,100,2);

    a_on("합류 중 앞 차가 끝나면 바로", 300, 100); SB=1; W(5,100,2,0,4); D.car_a=3; W(1,0,3,200,2);
    a_on("합류 중 정지하면 앞 차는 천천히 오름", 300, 100); SB=1; W(5,100,2,0,4); SB=0; D.stop_btn_b=1; W(1,101,2,0,1); D.stop_btn_b=0; W(1,102,2,0,1);
        SB=1; W(1,100,2,0,4); W(9,100,2,0,4); W(1,100,2,100,2);
    a_on("합류 중 준비 안 됨: 0초부터 다시", 300, 100); SB=1; W(5,100,2,0,4); D.car_b=1; W(1,101,2,0,4); D.car_b=2; W(10,100,2,0,4); W(1,100,2,100,2);
    a_on("앞 차가 시작을 눌러도 효과 없음", 300, 100); SB=1; W(5,100,2,0,4); SA=1; W(5,100,2,0,4); W(1,100,2,100,2);
    a_on("60초 직전에 합류를 시작하면 취소 안 됨", 300, 100); D.car_b=1; SB=1; W(1,200,2,0,4); SB=0; W(599,200,2,0,4); D.car_b=2; W(10,100,2,0,4); W(1,100,2,100,2);
    a_on("60초를 넘은 합류 중 준비 안 됨이면 취소", 300, 100); D.car_b=1; SB=1; W(1,200,2,0,4); SB=0; W(599,200,2,0,4); D.car_b=2; W(3,100,2,0,4); D.car_b=1; W(1,101,2,0,1); D.car_b=2; W(1,102,2,0,1);
    a_on("60초를 넘으면 합류 안 함", 300, 100); D.car_b=1; SB=1; W(1,200,2,0,4); SB=0; W(600,200,2,0,4); D.car_b=2; W(3,200,2,0,1);
    a_on("쉬던 쪽 합류 중 시작은 취소", 300, 100); LOAD=-1; SB=1; W(1,200,2,0,4); SB=0; LOAD=100; W(100,200,2,0,4); W(4,100,2,0,4); SB=1; W(1,101,2,0,1); SB=0; for (int i=102;i<=200;i++) W(1,i,2,0,1); W(200,200,2,0,1);
    a_on("합류 중 센서 이상: 새 차만 쉬고 앞 차는 계속", 300, 100); SB=1; W(5,100,2,0,4); LOAD=-1; W(1,101,2,0,4);
    a_on("다 찬 차와 안 꽂은 차는 몫이 없음", 300, 100); D.car_b=3; W(3,200,2,0,3); D.car_b=0; W(3,200,2,0,0);
    both("덜 써도 똑같이", 300, 100); D.meas_a_da=20; D.meas_b_da=100; W(200,100,2,100,2);
    both("케이블이 줄면 둘 다 바로", 1000, 0); D.cable_b_da=80; W(1,80,2,80,2); D.cable_b_da=59; W(1,81,2,0,1);
    begin2("새 시작과 이어서 함이 같은 주기", 300, 250); SA=1; W(1,0,4,0,1); SA=0; LOAD=0; W(100,0,4,0,1); SB=1; W(1,150,2,150,2);
    both("한쪽이 끝나는 주기에 다른 쪽이 새로 시작", 300, 100); D.stop_btn_b=1; W(1,101,2,0,1); D.stop_btn_b=0; D.car_a=0; SB=1; W(1,0,0,200,2);
    both("둘 다 센서 이상 60초 뒤 쉼", 300, 100); LOAD=2000; W(600,100,2,100,2); W(1,0,4,0,4);
    both("한쪽 정지는 다른 쪽을 끊지 않음", 300, 100); D.stop_btn_a=1; W(1,0,1,101,2); D.stop_btn_a=0; W(1,0,1,102,2);
}

/* bugs/3.md의 2, 3번. A와 B를 바꿔도 같아야 한다. */
static void reports3(void)
{
    both("신고 3-2", 400, 0); D.meas_a_da=D.meas_b_da=200; W(100,200,2,200,2); D.meas_b_da=250; W(1,200,2,0,1); D.meas_b_da=0; W(200,200,2,0,1);
        SB=1; W(10,200,2,0,4); W(1,200,2,200,2);
    both("T61", 400, 0); D.meas_a_da=D.meas_b_da=200; W(9,200,2,200,2); D.meas_b_da=250; W(1,200,2,0,1); D.meas_b_da=0; W(9,200,2,0,1);
    both("T62", 400, 0); D.meas_a_da=200; D.meas_b_da=210; W(500,200,2,200,2); D.meas_b_da=211; W(1,200,2,0,1);
    both("T63", 400, 0); D.meas_a_da=D.meas_b_da=200; W(9,200,2,200,2); LOAD=200; W(52,100,2,100,2); W(1,0,1,0,1);
    both("T84", 400, 0); D.meas_a_da=150; D.meas_b_da=250; W(51,200,2,200,2); W(1,200,2,0,1);
    both("한도를 0.1A 넘으면 바로", 400, 0); D.meas_a_da=151; D.meas_b_da=250; W(1,200,2,0,1);
    both("신고 3-2 둘 다", 400, 0); D.meas_a_da=D.meas_b_da=250; W(1,0,1,0,1);
    both("한도에 여유가 있으면 5초", 1000, 0); D.meas_b_da=250; W(51,200,2,200,2); W(1,200,2,0,1);
    both("센서 이상 중에는 마지막 정상 부하로", 500, 100); D.meas_a_da=200; D.meas_b_da=200; LOAD=-1; W(9,200,2,200,2); D.meas_b_da=211; W(1,200,2,0,1);
    a_on("T85", 300, 100); D.car_b=0; D.meas_a_da=250; W(51,200,2,0,0); W(1,0,1,0,0);
    a_on("옆 차가 합류 중이면 한 대", 300, 100); D.meas_a_da=250; SB=1; W(10,100,2,0,4);
    both("줄인 직후에 또 줄이면 다시 셈", 400, 0); D.meas_a_da=D.meas_b_da=100; LOAD=200; W(30,100,2,100,2); LOAD=220; W(1,90,2,90,2);
        D.meas_b_da=101; W(20,90,2,90,2); D.meas_b_da=100; W(1,90,2,90,2); D.meas_b_da=101; W(30,90,2,90,2); W(1,91,2,0,1);
    both("줄인 뒤 51주기까지는 봐줌", 400, 0); LOAD=200; W(30,100,2,100,2); D.meas_a_da=100; D.meas_b_da=250; W(22,100,2,100,2); W(1,101,2,0,1);
    a_on("앞 차가 늦게 줄여도 합류 뒤 5초까지", 300, 100); D.meas_a_da=200; SB=1; W(10,100,2,0,4); W(42,100,2,100,2); W(1,0,1,101,2);

#define REFILL(n) both(n, 400, 0); D.car_a=3; W(1,0,3,200,2); W(50,0,3,200,2); D.car_a=2; W(1,0,1,200,2)
    REFILL("신고 3-3"); SA=1; W(1,0,4,200,2); SA=0; W(5989,0,4,200,2); LIM=300; W(10,0,4,150,2); W(1,150,2,150,2);
    REFILL("10분 중 B가 끝나면 바로"); SA=1; W(100,0,4,200,2); D.car_b=3; W(1,200,2,0,3);
    REFILL("10분 중 정지"); SA=1; W(100,0,4,200,2); SA=0; D.stop_btn_a=1; W(1,0,1,200,2); D.stop_btn_a=0; W(6100,0,1,200,2);
        SA=1; W(6000,0,4,200,2); W(1,200,2,200,2);
    REFILL("10분 중 다시 눌러도 그대로"); SA=1; W(100,0,4,200,2); SA=0; W(1,0,4,200,2); SA=1; W(5899,0,4,200,2); W(1,200,2,200,2);
    REFILL("10분 중 잠깐 준비 안 됨"); SA=1; W(3000,0,4,200,2); D.car_a=1; W(100,0,4,200,2); D.car_a=2; W(2900,0,4,200,2); W(1,200,2,200,2);
    REFILL("10분 중 준비 안 됨이 60초를 넘음"); SA=1; W(3000,0,4,200,2); D.car_a=1; W(600,0,4,200,2); W(1,0,1,200,2);
    REFILL("10분 중 함께 쉬면 B가 먼저 이어서 함"); SA=1; W(1000,0,4,200,2); LOAD=350; W(1,0,4,0,4); LOAD=0; W(100,0,4,0,4); W(4899,0,4,200,2); W(1,200,2,200,2);
    REFILL("준비된 주기부터 60초를 다시 셈"); D.car_a=1; SA=1; W(501,0,4,200,2); D.car_a=2; W(1,0,4,200,2); D.car_a=1; W(600,0,4,200,2); W(1,0,1,200,2);
    REFILL("센서가 이상할 때 눌러도 10분"); LOAD=-1; SA=1; W(1,0,4,200,2); LOAD=0; W(5999,0,4,200,2); W(1,200,2,200,2);
    REFILL("차를 뽑았다 꽂으면 1초"); D.car_a=0; W(1,0,0,200,2); D.car_a=2; W(1,0,1,200,2); SA=1; W(10,0,4,200,2); W(1,200,2,200,2);
    REFILL("다시 충전한 뒤에는 1초"); D.car_b=1; W(1,0,1,0,1); SA=1; W(1,200,2,0,1); SA=0; D.car_b=2; SB=1; W(10,200,2,0,4); W(1,200,2,200,2);
        SB=0; D.stop_btn_a=1; W(1,0,1,200,2); D.stop_btn_a=0; SA=1; W(10,0,4,200,2); W(1,200,2,200,2);
}

/* bugs/3.md의 1번. 언제나 A가 먼저다. */
static void report3_1(void)
{
    begin2("신고 3-1", 300, 0); SA=SB=1; W(1,200,2,0,4); SA=SB=0; W(289,200,2,0,4); W(10,150,2,0,4); W(1,150,2,150,2);
    begin2("신고 3-1 여유 10A", 300, 200); SA=SB=1; W(290,100,2,0,4); W(10,50,2,0,4); W(1,50,2,50,2);
    begin2("30초 중 A가 끝나면 B를 바로", 300, 0); SA=SB=1; W(100,200,2,0,4); D.car_a=3; W(1,0,3,200,2);
    begin2("30초 중 B 정지", 300, 0); SA=SB=1; W(100,200,2,0,4); D.stop_btn_b=1; W(1,200,2,0,1); D.stop_btn_b=0; W(10,150,2,0,4); W(1,150,2,150,2);
    begin2("한 주기 차이로 누르면 1초", 300, 0); SA=1; W(1,200,2,0,1); SB=1; W(10,150,2,0,4); W(1,150,2,150,2);
    begin2("다 찼던 B도 함께 누르면 30초", 300, 0); D.car_b=3; W(1,0,1,0,3); D.car_b=2; W(1,0,1,0,1); SA=SB=1; W(290,200,2,0,4); W(10,150,2,0,4); W(1,150,2,150,2);
    begin2("함께 준비되면 함께 (누른 때가 다름)", 300, 0); D.car_a=D.car_b=1; SA=1; W(1,0,4,0,1); SB=1; W(1,0,4,0,4); D.car_a=D.car_b=2; W(1,150,2,150,2);
}

/* R17은 언제나 A가 먼저이므로 바꿔서 돌리지 않는다. */
static void turns(void)
{
    both_rest("T52"); LOAD=180; W(100,0,4,0,4); W(90,120,2,0,4); W(10,60,2,0,4); W(5,60,2,60,2);
    both_rest("T53"); LOAD=180; W(100,0,4,0,4); W(50,120,2,0,4); D.stop_btn_a=1; W(1,0,1,120,2);
    both_rest("T56"); LOAD=180; W(100,0,4,0,4); W(50,120,2,0,4); LOAD=200; W(40,100,2,0,4); W(10,50,2,0,4); W(1,50,2,50,2);
    both_rest("119면 함께"); LOAD=181; W(100,0,4,0,4); W(1,59,2,59,2);
    both_rest("순서 중 A가 다 참"); LOAD=180; W(100,0,4,0,4); W(20,120,2,0,4); D.car_a=3; W(1,0,3,120,2);
    both_rest("순서 중 여유 없음"); LOAD=180; W(100,0,4,0,4); W(20,120,2,0,4); LOAD=241; W(1,0,4,0,4);
        LOAD=180; W(100,0,4,0,4); W(90,120,2,0,4); W(10,60,2,0,4); W(1,60,2,60,2);
    both_rest("순서 중 B 취소 뒤 새 시작은 1초"); LOAD=180; W(100,0,4,0,4); W(20,120,2,0,4); SB=1; W(1,120,2,0,1); SB=0; W(1,120,2,0,1); SB=1; W(10,60,2,0,4); W(1,60,2,60,2);
    both_rest("순서 중 B가 잠깐 준비 안 됨: 9초보다 이르지 않음"); LOAD=180; W(100,0,4,0,4); W(20,120,2,0,4); D.car_b=1; W(20,120,2,0,4); D.car_b=2; W(50,120,2,0,4); W(10,60,2,0,4); W(1,60,2,60,2);
    both_rest("순서 중 B가 9초 뒤에 준비됨"); LOAD=180; W(100,0,4,0,4); D.car_b=1; W(1,120,2,0,4); W(150,120,2,0,4); D.car_b=2; W(10,60,2,0,4); W(1,60,2,60,2);
    both_rest("순서 중 센서 이상이면 B는 10초를 다시"); LOAD=180; W(100,0,4,0,4); W(20,120,2,0,4); LOAD=-1; W(1,120,2,0,4); LOAD=180; W(100,120,2,0,4); W(10,60,2,0,4); W(1,60,2,60,2);
    both_rest("A가 끝나면 순서도 없어짐"); LOAD=180; W(100,0,4,0,4); W(20,120,2,0,4); D.car_b=1; W(1,120,2,0,4); D.stop_btn_a=1; W(1,0,1,0,4);
        D.stop_btn_a=0; SA=1; W(1,120,2,0,4); SA=0; D.car_b=2; W(10,60,2,0,4); W(1,60,2,60,2);
    both_rest("B만 갈 수 있으면 B 먼저"); D.car_a=1; LOAD=180; W(100,0,4,0,4); W(1,0,4,120,2); D.car_a=2; W(10,0,4,60,2); W(1,60,2,60,2);
}

/* ---- 예약 ---- */
#define T D.clock_min
#define CAR D.car_a
#define STOP D.stop_btn_a
#define ON D.sched_on_a
#define A1(n, o, l) W(n, o, l, 0, 0)     /* B는 차가 없음 */

/* 예약 시간이 오지 않는 설정에서 카드 41을 대고 시작을 눌러 A의 인증을 확정한다. */
static void confirm_a(void)
{
    ctrl_in_t s = D;
    ctrl_out_t o;
    s.sched_on_a = 1; s.sched_end_a_min = s.sched_start_a_min; s.car_a = 1; s.car_b = 0; s.card_id = 41; step(&s, &o);
    s.card_id = 0; s.start_btn_a = 1; step(&s, &o);
    me.user[0] = o.user_a; me.car[0] = 1;
    if (o.user_a != 41 || o.lock_a) { printf("FAIL %s: 확정 준비\n", name); fails++; }
}

/* A만 있고 A의 예약은 23:00~07:00. ctrl_init 직후로 둔다. */
static void night(const char *n, int limit, int ld, int clock, int car)
{
    ctrl_in_t z = { 0, 0, 0, 200, 0, 0, 0, 0, 0, 0, 200, 0, 0, 1, 1380, 420, 0, 0, 0 };
    name = n; D = z; LIM = limit; LOAD = ld; T = clock; CAR = car; power_on();
    if (car) confirm_a();
}

static void sched(void)
{
    night("T66", 1000, 0, 1379, 2); A1(9,0,1); T=1380; A1(1,200,2); T=1439; A1(1,200,2); T=0; A1(1,200,2); T=419; A1(9,200,2); T=420; A1(9,0,1);
    night("T67", 1000, 0, 539, 2); D.sched_start_a_min=540; D.sched_end_a_min=1020; A1(1,0,1); T=540; A1(1,200,2); T=1019; A1(1,200,2); T=1020; A1(1,0,1); T=0; A1(1,0,1);
    night("T68", 1000, 0, 720, 2); A1(1,0,1); SA=1; A1(1,0,1); SA=0; A1(1000,0,1); T=1380; A1(1,200,2);
    night("T69", 1000, 0, 720, 2); ON=0; A1(1,0,1); SA=1; A1(1,200,2); SA=0; ON=1; A1(1,0,1); ON=0; A1(9,200,2); /* 신고 4-2가 T69의 마지막 출력을 바꿈 */
    night("T70", 1000, 0, 1380, 0); A1(9,0,0); T=60; CAR=2; A1(1,200,2);
    night("T71", 1000, 0, 1379, 1); A1(1,0,1); T=1380; A1(7001,0,4); CAR=2; A1(1,200,2);
    night("T72", 1000, 0, 1380, 2); A1(1,200,2); STOP=1; A1(1,0,1); STOP=0; A1(1000,0,1); SA=1; A1(1,200,2); SA=0; A1(1,200,2); STOP=1; A1(1,0,1); STOP=0; T=420; A1(1,0,1); T=1380; A1(1,200,2);
    night("T73", 300, 250, 1379, 2); A1(1,0,1); T=1380; A1(7001,0,4); LOAD=100; A1(100,0,4); A1(1,200,2);
    night("T74", 300, 250, 419, 2); A1(9,0,4); T=420; A1(1,0,1); LOAD=0; A1(1000,0,1);
    night("T75", 300, 250, 1380, 2); A1(9,0,4); SA=1; A1(1,0,1); SA=0; LOAD=0; A1(1000,0,1);
    night("T76", 1000, 0, 120, 2); A1(1,200,2);
    night("T77", 1000, 0, 1379, 2); D.sched_end_a_min=1380; A1(1,0,1); T=1380; A1(1,0,1); SA=1; A1(1,0,1);
    night("T78", 1000, 0, 1380, 2); A1(1,200,2); T=1440; A1(1,0,1); T=-1; A1(1,0,1); T=1381; A1(1,200,2);
    night("T79", 1000, 0, 1379, 3); A1(1,0,3); T=1380; A1(1,0,3); CAR=2; A1(1000,0,1); SA=1; A1(1,200,2);
    night("T81", 300, 100, 419, 2); A1(1,200,2); D.car_b=2; W(1,200,2,0,1); SB=1; W(10,100,2,0,4); W(1,100,2,100,2); T=420; W(1,0,1,101,2);
    night("T82", 1000, 0, 1380, 2); A1(1,200,2); ON=0; A1(1,200,2); T=420; A1(1,200,2);
    night("T83", 1000, 0, 1380, 2); A1(1,200,2); D.meas_a_da=211; A1(51,200,2); A1(1,0,1); D.meas_a_da=0; A1(1000,0,1);
    night("T86", 1000, 0, 1380, 2); A1(1,200,2); STOP=1; A1(1,0,1); STOP=0; T=1440; A1(1,0,1); T=1381; A1(1000,0,1);

    night("신고 4-1", 1000, 0, 720, 2); A1(9,0,1); STOP=1; A1(5,0,1); STOP=0; A1(20,0,1); T=1379; A1(9,0,1); T=1380; A1(1000,0,1); T=0; A1(9,0,1); T=419; A1(9,0,1); T=420; A1(9,0,1); T=720; A1(9,0,1); T=1379; A1(9,0,1); T=1380; A1(9,200,2); T=420; A1(1,0,1); T=1380; A1(1,200,2);
    night("건너뛰는 밤에도 시작 버튼은 들음", 1000, 0, 720, 2); STOP=1; A1(1,0,1); STOP=0; T=1380; A1(9,0,1); SA=1; A1(1,200,2);
    night("두 번 눌러도 하룻밤", 1000, 0, 720, 2); for (int i=0;i<2;i++) { STOP=1; A1(1,0,1); STOP=0; A1(1,0,1); } T=1380; A1(9,0,1); T=420; A1(1,0,1); T=1380; A1(1,200,2);
    night("준비 전인 차도 건너뜀", 1000, 0, 720, 1); STOP=1; A1(1,0,1); STOP=0; T=1380; A1(9,0,1); CAR=2; A1(9,0,1);
    night("정지 뒤 다시 꽂으면 그날 밤 시작", 1000, 0, 720, 2); STOP=1; A1(1,0,1); STOP=0; CAR=0; A1(1,0,0); CAR=2; A1(1,0,1); T=1380; A1(1,200,2);
    night("건너뛰는 밤에 다시 꽂음", 1000, 0, 720, 2); STOP=1; A1(1,0,1); STOP=0; T=1380; A1(9,0,1); CAR=0; A1(1,0,0); CAR=2; A1(1,200,2);
    night("차가 없을 때의 정지는 건너뛰기 아님", 1000, 0, 720, 0); STOP=1; A1(1,0,0); STOP=0; CAR=2; A1(1,0,1); T=1380; A1(1,200,2);
    night("밤부터 누르던 정지는 다음 밤과 무관", 1000, 0, 419, 2); A1(1,200,2); STOP=1; A1(1,0,1); T=420; A1(9,0,1); STOP=0; A1(1,0,1); T=1380; A1(1,200,2);
    night("정지 뒤 시각을 잠깐 모름", 1000, 0, 720, 2); STOP=1; A1(1,0,1); STOP=0; T=-1; A1(1,0,1); T=1380; A1(9,0,1);
    night("시각 모름 중 기다리다 정지", 1000, 0, 720, 2); A1(1,0,1); T=-1; STOP=1; A1(1,0,1); STOP=0; T=1380; A1(9,0,1); T=420; A1(1,0,1); T=1380; A1(1,200,2);
    night("신고 4-2", 1000, 0, 720, 2); A1(20,0,1); ON=0; A1(100,200,2); STOP=1; A1(1,0,1); STOP=0; A1(9,0,1);
    night("정지한 뒤 예약을 끄면 시작 안 함", 1000, 0, 720, 2); STOP=1; A1(1,0,1); STOP=0; A1(1,0,1); ON=0; A1(100,0,1); SA=1; A1(1,200,2);
    night("정지를 누른 채 예약을 끔", 1000, 0, 720, 2); A1(1,0,1); STOP=1; ON=0; A1(1,0,1); STOP=0; A1(9,0,1);
    night("준비 전인 차의 예약을 끄면 60초", 1000, 0, 720, 1); A1(9,0,1); ON=0; A1(601,0,4); A1(1,0,1); CAR=2; A1(1,0,1);
    night("준비 전인 차의 예약을 끈 뒤 준비됨", 1000, 0, 720, 1); A1(9,0,1); ON=0; A1(300,0,4); CAR=2; A1(1,200,2);
    night("다 찬 차의 예약을 끔", 1000, 0, 720, 3); A1(9,0,3); ON=0; A1(1,0,3); CAR=2; A1(9,0,1);
    night("예약을 끈 뒤 꽂은 차", 1000, 0, 720, 0); A1(9,0,0); ON=0; CAR=2; A1(9,0,1);
    night("여유 없이 예약을 끔", 300, 250, 720, 2); A1(9,0,1); ON=0; A1(9,0,4); LOAD=100; A1(100,0,4); A1(1,200,2);
    night("예약 시간 안에 정지한 뒤 끔", 1000, 0, 1380, 2); A1(1,200,2); STOP=1; A1(1,0,1); STOP=0; A1(1,0,1); ON=0; A1(9,0,1);
    night("오지 않는 예약을 끔", 1000, 0, 720, 2); D.sched_end_a_min=1380; A1(9,0,1); ON=0; A1(9,0,1);
    night("옆 차가 충전 중일 때 예약을 끔", 300, 100, 720, 2); D.car_b=2; W(1,0,1,0,1); SB=1; W(1,0,1,200,2); ON=0; W(10,0,4,100,2); W(1,100,2,100,2);
    night("날마다 되풀이", 1000, 0, 0, 2); for (int d=0;d<3;d++) for (int m=0;m<1440;m++) { T=m; if (m<420||m>=1380) A1(3,200,2); else A1(3,0,1); }
    night("밖에서 누르고 있던 시작", 1000, 0, 1379, 2); SA=1; A1(9,0,1); T=1380; A1(1,200,2); STOP=1; A1(2,0,1); STOP=0; A1(1,200,2);
    night("밖에서 기다림이 끝남", 1000, 0, 419, 1); A1(9,0,4); T=420; A1(1,0,1); CAR=2; A1(9,0,1); CAR=3; A1(1,0,3); CAR=0; A1(1,0,0);
    night("시작 시각에 정지를 누르고 있음", 1000, 0, 1379, 2); STOP=1; A1(1,0,1); T=1380; A1(1,0,1); STOP=0; A1(1000,0,1); CAR=0; STOP=1; A1(1,0,0); STOP=0; CAR=2; A1(1,200,2);
    night("차가 없을 때 누른 시작", 1000, 0, 1380, 0); SA=1; A1(1,0,0); SA=0; A1(1,0,0); CAR=2; A1(1,200,2);
    night("바꿔 꽂음", 1000, 0, 1380, 2); A1(1,200,2); CAR=3; A1(9,0,3); CAR=2; A1(9,0,1); CAR=0; A1(1,0,0); CAR=1; A1(1,0,4); CAR=2; A1(1,200,2);
    night("차가 요구를 거둠", 1000, 0, 1380, 2); A1(1,200,2); CAR=1; A1(1,0,1); CAR=2; A1(1000,0,1);
    night("예약 시간 중 예약을 켬", 1000, 0, 60, 2); ON=0; A1(9,0,1); ON=1; A1(1,200,2);
    night("켤 때 이미 충전 중", 1000, 0, 60, 2); ON=0; A1(1,0,1); SA=1; A1(1,200,2); SA=0; ON=1; A1(9,200,2); STOP=1; A1(1,0,1); STOP=0; A1(9,0,1);
    night("켤 때 쉬는 중", 300, 250, 60, 2); ON=0; A1(1,0,1); SA=1; A1(1,0,4); SA=0; ON=1; A1(1,0,4); LOAD=0; A1(100,0,4); A1(1,200,2);
    night("기다리는 중 예약을 끔", 1000, 0, 60, 1); A1(2000,0,4); ON=0; A1(600,0,4); A1(1,0,1);
    night("버튼으로 생긴 요청도 60초 없음", 1000, 0, 60, 2); A1(1,200,2); STOP=1; A1(1,0,1); STOP=0; CAR=1; A1(1,0,1); SA=1; A1(1,0,4); SA=0; A1(3000,0,4); CAR=2; A1(1,200,2);
    night("이상한 설정값은 밖", 1000, 0, 60, 2); D.sched_start_a_min=-1; A1(1,0,1); D.sched_start_a_min=1440; A1(1,0,1); D.sched_start_a_min=1380; D.sched_end_a_min=1440; A1(1,0,1); D.sched_end_a_min=INT32_MIN; SA=1; A1(1,0,1);
    night("켜짐 값이 이상하면 켜진 것", 1000, 0, 720, 2); ON=2; SA=1; A1(1,0,1); SA=0; A1(1,0,1); SA=1; A1(1,0,1);
    night("전원 켤 때 시각 모름", 1000, 0, 5000, 2); A1(9,0,1); T=60; A1(1,200,2);
    night("시각 모름 중 정지", 1000, 0, 60, 2); A1(1,200,2); T=-1; A1(1,0,1); STOP=1; A1(1,0,1); STOP=0; A1(1,0,1); T=60; A1(9,0,1);
    night("시각 모름 중 시작은 버림", 1000, 0, 60, 2); A1(1,200,2); STOP=1; A1(1,0,1); STOP=0; T=-1; SA=1; A1(1,0,1); T=60; A1(9,0,1);
    night("시각 모름 뒤 밖", 1000, 0, 419, 2); A1(1,200,2); T=-1; A1(1,0,1); T=420; A1(9,0,1); T=1380; A1(1,200,2);
    night("다 찼던 차의 예약과 10분", 400, 0, 1379, 3); D.car_b=2; W(1,0,3,0,1); SB=1; W(1,0,3,200,2); CAR=2; W(1,0,1,200,2); T=1380; W(6000,0,4,200,2); W(1,200,2,200,2);
    night("다 찼던 차가 늦게 준비돼도 시작 요청부터 10분", 400, 0, 1379, 3); D.car_b=2; W(1,0,3,0,1); SB=1; W(1,0,3,200,2); CAR=1; W(1,0,1,200,2); T=1380; W(3000,0,4,200,2); CAR=2; W(3000,0,4,200,2); W(1,200,2,200,2);
    night("예약 시작 때 옆 차가 충전 중", 300, 100, 1379, 2); D.car_b=2; W(1,0,1,0,1); SB=1; W(1,0,1,200,2); T=1380; W(10,0,4,100,2); W(1,100,2,100,2);
    night("합류 중 끝 시각", 300, 100, 1379, 2); D.car_b=2; W(1,0,1,0,1); SB=1; W(1,0,1,200,2); T=1380; W(5,0,4,100,2); T=420; W(1,0,1,101,2);
}

/* 두 대가 함께 시작하면 언제나 A가 먼저다. */
static void sched_turns(void)
{
#define BOTH_NIGHT(n) night(n, 300, 100, 1379, 2); D.car_b=2; D.sched_on_b=1; D.sched_start_b_min=1380; D.sched_end_b_min=420; W(1,0,1,0,1)
    BOTH_NIGHT("T80"); T=1380; W(290,200,2,0,4); W(10,100,2,0,4); W(1,100,2,100,2); T=420; W(1,0,1,0,1);
    BOTH_NIGHT("순서 중 A의 예약이 끝남"); D.sched_end_a_min=1381; T=1380; W(100,200,2,0,4); T=1381; W(1,0,1,200,2);
    BOTH_NIGHT("순서 중 B의 예약이 끝남"); D.sched_end_b_min=1381; T=1380; W(100,200,2,0,4); T=1381; W(400,200,2,0,1);
    BOTH_NIGHT("함께 예약을 끔"); ON=0; D.sched_on_b=0; W(290,200,2,0,4); W(10,100,2,0,4); W(1,100,2,100,2);
    BOTH_NIGHT("한쪽만 건너뜀"); STOP=1; W(1,0,1,0,1); STOP=0; T=1380; W(400,0,1,200,2);
    night("예약과 버튼이 같은 주기", 300, 100, 1379, 2); D.car_b=2; D.card_id=42; { ctrl_out_t o; step(&D, &o); me.user[1] = o.user_b; } D.card_id=0; W(1,0,1,0,1); T=1380; SB=1; W(290,200,2,0,4); W(10,100,2,0,4); W(1,100,2,100,2);
}

static int allowed(int on, int s, int e, int t)
{
    if (!on) return 1;
    if (s == e || s < 0 || s > 1439 || e < 0 || e > 1439 || t < 0 || t > 1439) return 0;
    while (s != e) { if (s == t) return 1; s = (s + 1) % 1440; }
    return 0;
}

/* 무작위 입력에서 예약 시간 밖에는 충전도 기다림도 없고, 예약이 꺼져 있으면 예약 입력은 영향이 없다. */
static void random_input(ctrl_in_t *in, int calm);
static void random_sched(void)
{
    ctrl_in_t in = { 0, 0, 0, 200, 0, 300, 0, 0, 0, 0, 200, 0 };
    ctrl_out_t o;
    long on = 0, blocked = 0;
    name = "무작위 예약"; srand(4); power_on();
    for (long i = 0; i < 2000000; i++) {
        int32_t *s[2][3] = { { &in.sched_on_a, &in.sched_start_a_min, &in.sched_end_a_min },
                             { &in.sched_on_b, &in.sched_start_b_min, &in.sched_end_b_min } };
        random_input(&in, 0);
        if (rand() % 50 == 0) in.clock_min = (in.clock_min + 1) % 1440;
        if (rand() % 3000 == 0) in.clock_min = rand() % 1500 - 30;
        for (int k = 0; k < 2; k++) {
            if (rand() % 3000 == 0) *s[k][0] = rand() % 4 != 0;
            if (rand() % 3000 == 0) *s[k][1] = rand() % 1480 - 20;
            if (rand() % 3000 == 0) *s[k][2] = rand() % 10 ? rand() % 1480 - 20 : *s[k][1];
        }
        ctrl_step(&in, &o); checks++;
        int lp[2] = { o.lamp_a, o.lamp_b }, rl[2] = { o.relay_a, o.relay_b };
        for (int k = 0; k < 2; k++) {
            int ok = allowed(*s[k][0], *s[k][1], *s[k][2], in.clock_min);
            on += rl[k] && *s[k][0]; blocked += !ok;
            if ((!ok && (rl[k] || lp[k] == 2 || (lp[k] == 4 && !(k ? o.lock_b : o.lock_a)))) || (rl[k] && o.offer_a_da && o.offer_b_da && o.offer_a_da != o.offer_b_da)) {
                printf("FAIL 무작위 예약 %ld\n", i); fails++; return;
            }
        }
    }
    if (on < 10000 || blocked < 10000) { printf("FAIL 무작위 예약: 덮은 범위 부족 %ld %ld\n", on, blocked); fails++; }
}

/* 두 커넥터의 무작위 입력. calm이면 A가 먼저인 규칙이 걸리지 않게
 * 여유를 12A 밑으로 두고, 두 커넥터의 버튼을 같은 주기에 바꾸지 않는다. */
static int chance(int n) { return rand() % n == 0; }
static void random_input(ctrl_in_t *in, int calm)
{
    static unsigned turn;
    turn++;
    if (chance(40)) in->card_id = in->card_id || chance(3) ? 0 : chance(15) ? 99 : 1 + rand() % 8;
    int32_t *c[2][5] = { { &in->car_a, &in->start_btn_a, &in->stop_btn_a, &in->cable_a_da, &in->meas_a_da },
                         { &in->car_b, &in->start_btn_b, &in->stop_btn_b, &in->cable_b_da, &in->meas_b_da } };
    for (int k = 0; k < 2; k++) {
        if (chance(150)) *c[k][0] = rand() % 8 ? 1 + (rand() % 4 != 0) : rand() % 6 - 1;
        if (calm && turn % 2 != (unsigned)k) continue;
        if (chance(30)) *c[k][1] = rand() % 2;
        if (*c[k][2] ? chance(5) : chance(400)) *c[k][2] = !*c[k][2];
        if (chance(200)) *c[k][3] = 55 + rand() % 300;
        if (chance(40)) *c[k][4] = rand() % 4 ? rand() % 60 : rand() % 401;
    }
    if (calm) {
        in->home_limit_da = 300;
        if (chance(150)) in->home_load_da = rand() % 12 ? 181 + rand() % 65 : -1;
    } else {
        if (chance(300)) in->home_limit_da = rand() % 5 ? 150 + rand() % 400 : rand() % 1300 - 100;
        if (chance(150)) in->home_load_da = rand() % 6 ? rand() % 250 : rand() % 1300 - 150;
    }
}

static void random_pairs(void)
{
    ctrl_in_t in = { 0, 0, 0, 200, 0, 300, 0, 0, 0, 0, 200, 0 };
    ctrl_out_t o, p = { 0, 0, 0, 0, 0, 0 };
    int good = 0;
    int solo_ok = 0;          /* 한 대가 충전하는 동안 절반 이하로 낮춘 주기가 이어진 수 */
    long good_at = -1, together = 0, joins = 0, half = 0;
    name = "무작위 두 대"; srand(2); power_on();
    for (long i = 0; i < 3000000; i++) {
        random_input(&in, 0);
        if (in.home_load_da >= 0 && in.home_load_da <= 1000) { good = in.home_load_da; good_at = i; }
        int spare = (in.home_limit_da < 100 || in.home_limit_da > 1000 ? 200 : in.home_limit_da) - good;
        step(&in, &o);
        checks++;
        int car[2] = { in.car_a, in.car_b }, stop[2] = { in.stop_btn_a, in.stop_btn_b }, cab[2] = { in.cable_a_da, in.cable_b_da };
        int rl[2] = { o.relay_a, o.relay_b }, of[2] = { o.offer_a_da, o.offer_b_da }, lp[2] = { o.lamp_a, o.lamp_b };
        int pr[2] = { p.relay_a, p.relay_b }, po[2] = { p.offer_a_da, p.offer_b_da }, pl[2] = { p.lock_a, p.lock_b };
        int ok = 1, n = rl[0] + rl[1];
        for (int k = 0; k < 2; k++) {
            ok = ok && rl[k] == (lp[k] == 2) && (rl[k] || of[k] == 0);
            ok = ok && (lp[k] == 0) == (car[k] < 1 || car[k] > 3) && (lp[k] == 3) == (car[k] == 3);
            if (rl[k]) ok = ok && car[k] == 2 && (!stop[k] || pl[k]) && of[k] >= 30 && of[k] <= 320 && of[k] <= cab[k]
                            && good_at >= 0 && i - good_at <= 600 && (pr[k] || good_at == i) && (!pr[k] || of[k] <= po[k] + 1);
            /* 전류가 모자란다고 한쪽만 세우지 않는다 */
            if (pr[k] && lp[k] == 4 && spare < 60) ok = ok && !rl[!k];
            /* 다른 쪽이 충전할 수 없는 차면 여유를 모두 쓴다 */
            if (rl[k] && (lp[!k] != 4 || car[!k] != 2) && !rl[!k]) {
                int t = spare < cab[k] ? spare : cab[k];
                if (t > 320) t = 320;
                ok = ok && of[k] == (pr[k] && t > po[k] + 1 ? po[k] + 1 : t);
            }
            /* 앞 차를 1초 동안 낮춘 뒤에만 붙는다 */
            if (rl[k] && !pr[k] && rl[!k] && pr[!k]) { joins++; ok = ok && solo_ok >= 10; }
        }
        ok = ok && of[0] + of[1] <= (n ? spare : 0);
        if (n == 2) { ok = ok && of[0] == of[1]; together++; half += of[0] < 60; }
        solo_ok = n == 1 && of[0] + of[1] <= spare / 2 ? solo_ok + 1 : 0;
        if (!ok) { printf("FAIL 무작위 두 대 %ld\n", i); fails++; return; }
        p = o;
    }
    printf("무작위 두 대: 함께 %ld, 합류 %ld, 6A 미만 %ld\n", together, joins, half);
    if (together < 10000 || joins < 100 || half < 1000) { printf("FAIL 무작위 두 대: 덮은 범위 부족\n"); fails++; }
}

/* R17이 걸리지 않는 입력에서는 A와 B를 바꾸면 출력도 똑같이 바뀐다. */
static void symmetry(void)
{
    enum { N = 1000000 };
    ctrl_in_t zero = { 0, 0, 0, 200, 0, 300, 240, 0, 0, 0, 200, 0 }, in = zero;
    ctrl_out_t *log = malloc(N * sizeof *log), o;
    long on = 0;
    if (!log) { printf("FAIL malloc\n"); fails++; return; }
    srand(3); power_on();
    for (long i = 0; i < N; i++) { random_input(&in, 1); ctrl_step(&in, &log[i]); on += log[i].relay_a && log[i].relay_b; }
    srand(3); power_on(); in = zero;
    for (long i = 0; i < N; i++) {
        random_input(&in, 1);
        ctrl_in_t s = swap_in(in);
        ctrl_step(&s, &o); o = swap_out(o); checks++;
        if (o.offer_a_da != log[i].offer_a_da || o.lamp_a != log[i].lamp_a || o.offer_b_da != log[i].offer_b_da
            || o.lamp_b != log[i].lamp_b || o.lock_a != log[i].lock_a || o.lock_b != log[i].lock_b
            || o.user_a != log[i].user_a || o.user_b != log[i].user_b || o.card_msg != log[i].card_msg || o.relay_a != log[i].relay_a || o.relay_b != log[i].relay_b) {
            printf("FAIL 대칭 %ld\n", i); fails++; break;
        }
    }
    if (on < 10000) { printf("FAIL 대칭: 함께 충전 %ld\n", on); fails++; }
    free(log);
}

/* ---- 카드와 잠금 (T90~T118). 카드는 적은 대로만 댄다 ---- */
static ctrl_out_t last;
static void kstep(int line, int n, int ra, int la, int ka, int ua, int m)
{
    for (int i = 0; i < n; i++) {
        step(&D, &last); checks++;
        if (last.relay_a != ra || (la >= 0 && last.lamp_a != la) || last.lock_a != ka || last.user_a != ua || last.card_msg != m
            || (last.offer_a_da != 0) != ra) {
            printf("FAIL %s%s line %d cycle %d: got (%d,%d,%d,%d,%d) want (%d,%d,%d,%d,%d)\n", name, on_b ? " [바꿈]" : "", line, i,
                   (int)last.relay_a, (int)last.lamp_a, (int)last.lock_a, (int)last.user_a, (int)last.card_msg, ra, la, ka, ua, m);
            fails++; return;
        }
    }
}
#define K(...) kstep(__LINE__, __VA_ARGS__)
#define CARD D.card_id
static void kbegin(const char *n, int on, int clock)
{
    ctrl_in_t z = { 2, 0, 0, 200, 0, 1000, 0, 0, 0, 0, 200, 0, 0, on, 1380, 420, 0, 1380, 420, 0 };
    name = n; D = z; T = clock; power_on();
}
/* A를 카드 7로 충전 중으로 만든다. 안내는 꺼진 뒤다 */
static void kcharge(const char *n, int on, int clock)
{
    kbegin(n, on, clock); step(&D, &last); CARD=7; SA=1; step(&D, &last); CARD=0; SA=0;
    for (int i = 0; i < 40; i++) step(&D, &last);
    K(1,1,2,1,7,0);
}

static void cards(void)
{
    kbegin("T90",0,0); K(1,0,1,0,0,0); CARD=7; K(1,0,1,0,7,1); CARD=0; K(30,0,1,0,7,1); K(1,0,1,0,7,0); SA=1; K(1,1,2,1,7,0); SA=0; K(1,1,2,1,7,0); CARD=7; K(1,0,1,0,0,1); CARD=0; K(30,0,1,0,0,1); K(1,0,1,0,0,0);
    kbegin("T91",0,0); K(1,0,1,0,0,0); SA=1; K(1,0,1,0,0,0); SA=0; K(9,0,1,0,0,0);
    kbegin("T92",0,0); K(1,0,1,0,0,0); CARD=99; K(1,0,1,0,0,2); CARD=0; SA=1; K(1,0,1,0,0,2);
    kbegin("T93",0,0); K(1,0,1,0,0,0); CARD=7; K(1,0,1,0,7,1); CARD=0; K(30,0,1,0,7,1); K(5969,0,1,0,7,0); SA=1; K(1,1,2,1,7,0);
    kbegin("T94",0,0); K(1,0,1,0,0,0); CARD=7; K(1,0,1,0,7,1); CARD=0; K(30,0,1,0,7,1); K(5970,0,1,0,7,0); SA=1; K(1,0,1,0,0,0);
    kcharge("T95",0,0); CARD=8; K(1,1,2,1,7,1); CARD=0; SA=1; K(1,1,2,1,7,1); SA=0; STOP=1; K(1,1,2,1,7,1); STOP=0; D.car_b=2; K(1,1,2,1,7,1); if (last.user_b != 8) { printf("FAIL T95 대기 카드\n"); fails++; }
    kbegin("T96",0,0); K(1,0,1,0,0,0); CARD=7; K(1,0,1,0,7,1); SA=1; K(1,1,2,1,7,1); K(100,1,2,1,7,1);
    kcharge("T97",0,0); CARD=7; K(1,0,1,0,0,1); CARD=0; SA=1; K(1,0,1,0,0,1);
    kcharge("T98",0,0); LIM=300; LOAD=250; K(1,0,4,1,7,0); SA=1; K(1,0,4,1,7,0); SA=0; LOAD=0; K(1000,0,4,1,7,0); SA=1; K(1,1,2,1,7,0);
    kcharge("T99",0,0); LIM=300; LOAD=250; K(1,0,4,1,7,0); STOP=1; K(1,0,4,1,7,0); STOP=0; LOAD=0; K(100,0,4,1,7,0); K(1,1,2,1,7,0);
    kcharge("T100",0,0); CAR=0; K(1,0,0,0,0,0); CAR=2; K(1,0,1,0,0,0); SA=1; K(1,0,1,0,0,0);
    kcharge("T101",0,0); power_on(); K(1,0,1,0,0,0); SA=1; K(1,0,1,0,0,0);
    kcharge("T102",0,0); CAR=3; K(1,0,3,1,7,0); CARD=7; K(1,0,3,0,0,1);
    kbegin("T103",1,1375); K(1,0,1,0,0,0); CARD=7; K(1,0,1,0,7,1); CARD=0; K(30,0,1,0,7,1); K(2969,0,1,0,7,0); T=1380; K(1,1,2,1,7,0);
    kbegin("T104",1,1300); K(1,0,1,0,0,0); CARD=7; K(1,0,1,0,7,1); CARD=0; K(30,0,1,0,7,1); K(5970,0,1,0,7,0); K(1,0,1,0,0,0); T=1380; K(9,0,1,0,0,0);
    kbegin("T105",1,1400); K(1,0,1,0,0,0); CARD=7; K(1,1,2,1,7,1);
    kbegin("T106",1,720); K(1,0,1,0,0,0); CARD=7; K(1,0,1,0,7,1); CARD=0; SA=1; K(1,0,1,0,7,1); SA=0; K(29,0,1,0,7,1); K(6971,0,1,0,7,0); T=1380; K(1,1,2,1,7,0);
    kbegin("T107",0,0); K(1,0,1,0,0,0); CARD=7; K(1,0,1,0,7,1); CARD=0; K(30,0,1,0,7,1); K(4969,0,1,0,7,0); CARD=7; K(1,0,1,0,7,1); CARD=0; K(30,0,1,0,7,1); K(4969,0,1,0,7,0); SA=1; K(1,1,2,1,7,0);
    kcharge("T108",1,1400); CARD=7; K(1,0,1,0,7,1); CARD=0; STOP=1; K(1,0,1,0,7,1); STOP=0; K(29,0,1,0,7,1); K(971,0,1,0,7,0); T=420; K(1,0,1,0,7,0); T=1380; K(1,1,2,1,7,0);
    kcharge("T114",1,1400); CARD=7; K(1,0,1,0,7,1); CARD=0; SA=1; K(1,0,1,0,7,1); SA=0; CARD=7; K(1,0,1,0,7,1); CARD=0; K(30,0,1,0,7,1); K(70,0,1,0,7,0); SA=1; K(1,1,2,1,7,0);
    kcharge("T115",1,1400); CARD=7; K(1,0,1,0,7,1); CARD=0; K(1,0,1,0,7,1); CARD=7; K(1,0,1,0,7,1); CARD=0; K(30,0,1,0,7,1); K(5970,0,1,0,7,0); SA=1; K(1,0,1,0,7,0); SA=0; T=420; K(1,0,1,0,7,0); T=1380; K(1,1,2,1,7,0);
    kcharge("T115b 6000주기 뒤는 됨",1,1400); CARD=7; K(1,0,1,0,7,1); CARD=0; K(1,0,1,0,7,1); CARD=7; K(1,0,1,0,7,1); CARD=0; K(30,0,1,0,7,1); K(5969,0,1,0,7,0); SA=1; K(1,1,2,1,7,0);
    kcharge("T116",1,1400); CARD=7; K(1,0,1,0,7,1); CARD=0; K(30,0,1,0,7,1); K(970,0,1,0,7,0); T=720; K(1,0,1,0,7,0); ON=0; K(1,0,1,0,0,0); SA=1; K(1,0,1,0,0,0);

    kbegin("차보다 카드 먼저",0,0); CAR=0; CARD=7; K(1,0,0,0,0,1); CARD=0; K(30,0,0,0,0,1); K(5969,0,0,0,0,0); CAR=2; K(1,0,1,0,7,0); K(1,0,1,0,0,0);
    kbegin("카드 먼저 10분 지남",0,0); CAR=0; CARD=7; K(1,0,0,0,0,1); CARD=0; K(30,0,0,0,0,1); K(5970,0,0,0,0,0); CAR=2; K(3,0,1,0,0,0);
    kbegin("누른 채 카드",0,0); K(1,0,1,0,0,0); SA=1; K(1,0,1,0,0,0); CARD=7; K(5,0,1,0,7,1); SA=0; K(1,0,1,0,7,1); SA=1; K(1,1,2,1,7,1);
    kbegin("범위 밖 카드",0,0); CARD=51; K(2,0,1,0,0,2); CARD=-3; K(2,0,1,0,0,2); CARD=50; K(1,0,1,0,50,1); CARD=0; K(30,0,1,0,50,1); K(1,0,1,0,50,0);
    kbegin("시작 전 정지는 인증을 남김",0,0); CAR=1; K(1,0,1,0,0,0); CARD=7; SA=1; K(1,0,4,0,7,1); SA=0; CARD=0; STOP=1; K(1,0,1,0,7,1); STOP=0; K(29,0,1,0,7,1); K(7000,0,1,0,7,0); CAR=2; SA=1; K(1,1,2,1,7,0);
    kbegin("기다리는 중 같은 카드는 취소 아님",0,0); CAR=1; K(1,0,1,0,0,0); CARD=7; SA=1; K(1,0,4,0,7,1); CARD=0; K(1,0,4,0,7,1); CARD=7; K(1,0,4,0,7,1); CAR=2; K(1,1,2,1,7,1);
    kcharge("저절로 끝난 뒤 버튼만으로",0,0); CAR=1; K(1,0,4,1,7,0); CAR=2; STOP=1; K(9,0,4,1,7,0); STOP=0; SA=1; K(1,1,2,1,7,0);
    kcharge("정지를 누른 채 주인 카드",0,0); STOP=1; K(9,1,2,1,7,0); CARD=7; K(1,0,1,0,0,1); STOP=0; SA=1; K(1,0,1,0,0,1);
    kcharge("쉬는 중 주인 카드",0,0); LIM=300; LOAD=250; K(1,0,4,1,7,0); CARD=7; K(1,0,1,0,0,1); LOAD=0; K(200,0,1,0,0,1);
    kcharge("끝 시각 뒤 잠긴 채 낮의 정지는 건너뛰기 아님",1,419); T=420; K(1,0,4,1,7,0); STOP=1; K(1,0,4,1,7,0); STOP=0; T=1380; K(1,1,2,1,7,0);
    kcharge("끝 시각 뒤 주인이 풀어도 다음 밤 시작",1,419); T=420; K(1,0,4,1,7,0); CARD=7; K(1,0,1,0,7,1); CARD=0; K(30,0,1,0,7,1); T=1380; K(1,1,2,1,7,0);
    kcharge("멈춘 뒤 낮에 다시 걸고 예약을 끔",1,419); CARD=7; K(1,0,1,0,7,1); CARD=0; T=420; K(1,0,1,0,7,1); CARD=7; K(1,0,1,0,7,1); SA=1; K(1,0,1,0,7,1); ON=0; K(1,1,2,1,7,1);
    kcharge("멈춘 뒤 카드만 대고 예약을 끔",1,419); CARD=7; K(1,0,1,0,7,1); CARD=0; T=420; K(1,0,1,0,7,1); CARD=7; K(1,0,1,0,7,1); ON=0; K(9,0,1,0,0,1);
    kbegin("카드만 대고 예약을 끔",1,720); CARD=7; K(1,0,1,0,7,1); ON=0; K(1,1,2,1,7,1);
    kbegin("인증 없이 예약을 끔",1,720); K(9,0,1,0,0,0); ON=0; K(9,0,1,0,0,0);
    kbegin("인증 없는 예약",1,1379); K(1,0,1,0,0,0); T=1380; K(7000,0,1,0,0,0); CARD=7; K(1,1,2,1,7,1);
    kbegin("정지를 누른 채 카드",1,1400); STOP=1; CARD=7; K(1,0,1,0,7,1); STOP=0; K(9,0,1,0,7,1); SA=1; K(1,1,2,1,7,1);
    kcharge("같은 주기에 카드와 시작이면 끝",0,0); CARD=7; SA=1; K(9,0,1,0,0,1);
    kcharge("대기 카드가 있을 때 주인 카드와 시작",0,0); CARD=8; K(1,1,2,1,7,1); CARD=7; SA=1; K(9,0,1,0,8,1); SA=0; K(1,0,1,0,8,1); SA=1; K(1,1,2,1,8,1);
    kcharge("한쪽을 끝내도 다른 쪽은 그대로",0,0); D.car_b=2; CARD=8; SB=1; K(1,1,2,1,7,1); SB=0; CARD=0; K(20,1,2,1,7,1); CARD=9; K(1,1,2,1,7,2); CARD=8; K(1,1,2,1,7,1);
        if (last.relay_b || last.lock_b || last.user_b) { printf("FAIL B 끝내기\n"); fails++; }
}

static void pstep(int line, int n, int ra, int ka, int ua, int rb, int kb, int ub)
{
    for (int i = 0; i < n; i++) {
        step(&D, &last); checks++;
        if (last.relay_a != ra || last.lock_a != ka || last.user_a != ua || last.relay_b != rb || last.lock_b != kb || last.user_b != ub) {
            printf("FAIL %s line %d cycle %d: got (%d,%d,%d)/(%d,%d,%d)\n", name, line, i, (int)last.relay_a, (int)last.lock_a, (int)last.user_a,
                   (int)last.relay_b, (int)last.lock_b, (int)last.user_b);
            fails++; return;
        }
    }
}
#define P(...) pstep(__LINE__, __VA_ARGS__)
static void card_pairs(void)
{
#define TWO(n, a, b, t) kbegin(n, a, t); D.sched_on_b=b; D.car_b=2; P(1,0,0,0,0,0,0)
    TWO("T109",0,0,0); CARD=7; P(1,0,0,0,0,0,0); CARD=0; SB=1; P(1,0,0,0,1,1,7);
    TWO("T110",1,0,1375); CARD=7; P(1,0,0,0,0,0,0); CARD=0; T=1380; P(1,1,1,7,0,0,0);
    TWO("T111",0,0,0); CARD=7; SA=1; P(1,1,1,7,0,0,0); SA=0; CARD=8; P(1,1,1,7,0,0,8); CARD=0; SB=1; P(10,1,1,7,0,0,8); P(1,1,1,7,1,1,8);
    TWO("T112",0,0,0); CARD=7; SA=1; P(1,1,1,7,0,0,0); SA=0; CARD=8; SB=1; P(10,1,1,7,0,0,8); P(1,1,1,7,1,1,8); SB=0; CARD=0; CAR=D.car_b=1; P(1,0,1,7,0,1,8);
        CAR=D.car_b=2; P(1,0,1,7,0,1,8); SA=SB=1; P(300,1,1,7,0,1,8); P(1,1,1,7,1,1,8);
    TWO("T113",0,0,0); CARD=7; P(1,0,0,0,0,0,0); CARD=0; SA=SB=1; P(1,1,1,7,0,0,0);
    TWO("T117",1,1,1400); CARD=7; P(1,0,0,0,0,0,0); CARD=0; P(100,0,0,0,0,0,0); SB=1; P(1,0,0,0,1,1,7);
    TWO("T118",1,1,1375); CARD=7; P(1,0,0,0,0,0,0); CARD=0; P(2999,0,0,0,0,0,0); T=1380; P(3001,0,0,0,0,0,0); SA=1; P(1,0,0,0,0,0,0);
    TWO("나중 카드가 유효",0,0,0); CARD=7; P(1,0,0,0,0,0,0); CARD=8; P(1,0,0,0,0,0,0); SA=1; P(1,1,1,8,0,0,0);
    TWO("예약 시간 밖 버튼으로 확정",1,1,720); CARD=7; P(1,0,0,0,0,0,0); SB=1; P(1,0,0,0,0,0,7); SB=0; P(7000,0,0,0,0,0,7); T=1380; P(1,0,0,0,1,1,7);
    TWO("한쪽이 뽑히면 남은 차의 것",0,0,0); CARD=7; P(1,0,0,0,0,0,0); D.car_b=0; P(1,0,0,7,0,0,0);
    TWO("한 카드로 두 대는 안 됨",0,0,0); CARD=7; SA=1; P(1,1,1,7,0,0,0); CARD=0; SB=1; P(5,1,1,7,0,0,0);
}

/* 인증과 잠금은 정해진 까닭으로만 바뀌고, 잠긴 동안의 정지 버튼은 결과를 바꾸지 않는다. */
static void random_cards(void)
{
    enum { N = 2000000 };
    ctrl_in_t in = { 0, 0, 0, 200, 0, 300, 0, 0, 0, 0, 200, 0, 1400, 0, 1380, 420, 0, 1390, 400, 0 };
    ctrl_in_t *log = malloc(N * sizeof *log);
    ctrl_out_t *res = malloc(N * sizeof *res), p, o;
    long begun = 0, ended = 0, held = 0;
    name = "무작위 카드"; srand(7); ctrl_init(); memset(&p, 0, sizeof p);
    if (!log || !res) { printf("FAIL malloc\n"); fails++; return; }
    int pcard = 0;
    for (long i = 0; i < N; i++) {
        random_input(&in, 0);
        if (chance(100)) in.clock_min = (in.clock_min + 1) % 1440;
        if (chance(4000)) in.clock_min = rand() % 1500 - 30;
        if (chance(5000)) in.sched_on_a = !in.sched_on_a;
        if (chance(5000)) in.sched_on_b = !in.sched_on_b;
        ctrl_step(&in, &o); checks++;
        int car[2] = { in.car_a, in.car_b }, on[2] = { in.sched_on_a, in.sched_on_b }, tap = in.card_id != pcard ? in.card_id : 0;
        int stop[2] = { in.stop_btn_a, in.stop_btn_b };
        int rl[2] = { o.relay_a, o.relay_b }, lk[2] = { o.lock_a, o.lock_b }, us[2] = { o.user_a, o.user_b }, lp[2] = { o.lamp_a, o.lamp_b };
        int pl[2] = { p.lock_a, p.lock_b }, pu[2] = { p.user_a, p.user_b };
        int ok = !us[0] || us[0] != us[1];
        for (int k = 0; k < 2; k++) {
            int gone = car[k] < 1 || car[k] > 3, own = pl[k] && tap && tap == pu[k];
            ok = ok && (!rl[k] || lk[k]) && (!lk[k] || (us[k] >= 1 && us[k] <= 50));
            if (lk[k]) ok = ok && lp[k] == (rl[k] ? 2 : car[k] == 3 ? 3 : 4);
            if (gone) ok = ok && !lk[k] && !us[k];
            if (own) ok = ok && !rl[k] && !lk[k] && (gone || !on[k] ? us[k] != pu[k] : us[k] == pu[k]);
            if (pl[k] && !gone && !own) ok = ok && lk[k] && us[k] == pu[k];
            if (!pl[k] && lk[k]) { ok = ok && rl[k] && !stop[k]; begun++; }
            ended += own; held += pl[k] && stop[k] && rl[k];
        }
        if (tap) ok = ok && o.card_msg == (tap < 1 || tap > 50 ? 2 : o.card_msg == 2 ? 2 : 1);
        if (!ok) { printf("FAIL 무작위 카드 %ld\n", i); fails++; goto end; }
        log[i] = in; res[i] = o;
        /* 두 번째 실행에서는 잠긴 동안의 정지를 뺀다 */
        for (int k = 0; k < 2; k++) if (pl[k] && lk[k]) *(k ? &log[i].stop_btn_b : &log[i].stop_btn_a) = 0;
        p = o; pcard = in.card_id;
    }
    ctrl_init();
    for (long i = 0; i < N; i++) {
        ctrl_step(&log[i], &o); checks++;
        if (memcmp(&o, &res[i], sizeof o)) { printf("FAIL 잠긴 동안의 정지가 영향을 줌 %ld\n", i); fails++; break; }
    }
    printf("무작위 카드: 시작 %ld, 주인이 끝냄 %ld, 잠긴 채 정지 %ld\n", begun, ended, held);
    if (begun < 1000 || ended < 1000 || held < 1000) { printf("FAIL 무작위 카드: 덮은 범위 부족\n"); fails++; }
end:
    free(log); free(res);
}

/* ---- 고장과 온도 (T119~T145) ---- */
#define LEAK D.leak_a
#define TEMP D.temp_a_dc
#define RST D.reset_btn
/* A의 (relay, offer, lamp, lock, fault, need_reset) */
static void fstep(int line, int n, int ra, int oa, int la, int ka, int fa, int na)
{
    for (int i = 0; i < n; i++) {
        step(&D, &last); checks++;
        if (last.relay_a != ra || last.offer_a_da != oa || last.lamp_a != la || last.lock_a != ka || last.fault_a != fa || last.need_reset_a != na
            || last.fault_b || last.need_reset_b) {
            printf("FAIL %s%s line %d cycle %d: got (%d,%d,%d,%d,%d,%d) want (%d,%d,%d,%d,%d,%d)\n", name, on_b ? " [바꿈]" : "", line, i,
                   (int)last.relay_a, (int)last.offer_a_da, (int)last.lamp_a, (int)last.lock_a, (int)last.fault_a, (int)last.need_reset_a, ra, oa, la, ka, fa, na);
            fails++; return;
        }
    }
}
#define F(...) fstep(__LINE__, __VA_ARGS__)
/* 두 대의 (relay, offer, lamp, lock, fault) */
static void gstep(int line, int n, int ra, int oa, int la, int ka, int fa, int rb, int ob, int lb, int kb, int fb)
{
    for (int i = 0; i < n; i++) {
        step(&D, &last); checks++;
        if (last.relay_a != ra || last.offer_a_da != oa || last.lamp_a != la || last.lock_a != ka || last.fault_a != fa
            || last.relay_b != rb || last.offer_b_da != ob || last.lamp_b != lb || last.lock_b != kb || last.fault_b != fb) {
            printf("FAIL %s%s line %d cycle %d: got (%d,%d,%d,%d,%d)/(%d,%d,%d,%d,%d)\n", name, on_b ? " [바꿈]" : "", line, i,
                   (int)last.relay_a, (int)last.offer_a_da, (int)last.lamp_a, (int)last.lock_a, (int)last.fault_a,
                   (int)last.relay_b, (int)last.offer_b_da, (int)last.lamp_b, (int)last.lock_b, (int)last.fault_b);
            fails++; return;
        }
    }
}
#define G(...) gstep(__LINE__, __VA_ARGS__)
#define ON200 F(1,1,200,2,1,0,0)
static void fcharge(const char *n, int on, int clock) { kcharge(n, on, clock); TEMP = D.temp_b_dc = 250; ON200; }
/* 충전 중 누설이 한 번 났다가 저절로 풀려 이어진다 */
static void once(void) { LEAK=1; F(1,0,0,1,0,1,0); LEAK=0; F(600,0,0,1,0,1,0); ON200; }
static void both7(const char *n, int limit, int ld)
{
    int share = (limit - ld) / 2 < 200 ? (limit - ld) / 2 : 200;
    kcharge(n, 0, 0); TEMP = D.temp_b_dc = 250; LIM=limit; LOAD=ld; D.car_b=2; CARD=8; SB=1;
    for (int i = 0; i < 11; i++) { step(&D, &last); SB=0; CARD=0; }
    G(1,1,share,2,1,0,1,share,2,1,0);
}

static void faults(void)
{
    fcharge("T119",0,0); LEAK=1; F(1,0,0,1,0,1,0); LEAK=0; F(600,0,0,1,0,1,0); ON200;
    fcharge("T120",0,0); TEMP=900; F(1,1,100,2,1,0,0); TEMP=901; F(1,0,0,1,0,2,0); TEMP=900; F(600,0,0,1,0,2,0); F(1,1,100,2,1,0,0);
    fcharge("T121",0,0); LEAK=1; F(1,0,0,1,0,1,0); LEAK=0; F(500,0,0,1,0,1,0); LEAK=1; F(1,0,0,1,0,1,0); LEAK=0; F(600,0,0,1,0,1,0); ON200;
    fcharge("T122",0,0); once(); once(); LEAK=1; F(1,0,0,1,0,1,1); LEAK=0; F(7000,0,0,1,0,1,1); RST=1; F(1,0,0,1,0,0,0); RST=0; F(1000,0,0,1,0,0,0); SA=1; ON200;
    fcharge("T123",0,0); once(); once(); LEAK=1; F(1,0,0,1,0,1,1); RST=1; F(1,0,0,1,0,1,1); LEAK=0; F(1,0,0,1,0,1,1); RST=0; F(1,0,0,1,0,1,1); RST=1; F(1,0,0,1,0,0,0);
    fcharge("T124",0,0); LEAK=1; F(1,0,0,1,0,1,0); CAR=0; F(1,0,0,0,0,1,0); CAR=2; LEAK=0; F(600,0,0,1,0,1,0); F(9,0,0,1,0,0,0);
    fcharge("T125",0,0); LEAK=1; F(1,0,0,1,0,1,0); STOP=1; F(1,0,0,1,0,1,0); STOP=0; LEAK=0; F(600,0,0,1,0,1,0); ON200;
    fcharge("T126",0,0); LEAK=1; F(1,0,0,1,0,1,0); CARD=7; F(1,0,0,1,0,1,0); CARD=0; LEAK=0; F(600,0,0,1,0,1,0); F(9,0,0,1,0,0,0);
    fcharge("T127",0,0); CAR=3; F(1,0,0,3,1,0,0); LEAK=1; F(1,0,0,3,0,1,0); LEAK=0; F(600,0,0,3,0,1,0); F(9,0,0,3,0,0,0);
    fcharge("T128",0,0); TEMP=800; ON200; TEMP=801; F(1,1,100,2,1,0,0); TEMP=850; F(1,1,100,2,1,0,0); TEMP=750; F(1,1,100,2,1,0,0); TEMP=749; for (int i=101;i<=200;i++) F(1,1,i,2,1,0,0); F(9,1,200,2,1,0,0);
    fcharge("T129",0,0); LIM=300; LOAD=200; F(1,1,100,2,1,0,0); TEMP=801; F(9,1,60,2,1,0,0);
    fcharge("T130",0,0); LIM=300; LOAD=100; ON200; TEMP=801; F(1,1,100,2,1,0,0); LOAD=220; F(1,1,80,2,1,0,0); LOAD=100; for (int i=81;i<=100;i++) F(1,1,i,2,1,0,0); F(50,1,100,2,1,0,0);
    kbegin("T131",0,0); TEMP=850; CARD=7; F(1,0,0,1,0,0,0); SA=1; F(1,1,100,2,1,0,0);
    kbegin("T132",1,1379); F(1,0,0,1,0,0,0); CARD=7; SA=1; F(1,0,0,1,0,0,0); SA=CARD=0; LEAK=1; F(1,0,0,1,0,1,0); T=1380; F(1,0,0,1,0,1,0); LEAK=0; F(600,0,0,1,0,1,0); ON200;
    fcharge("T133",1,419); LEAK=1; F(1,0,0,1,0,1,0); LEAK=0; T=420; F(600,0,0,1,0,1,0); F(9,0,0,1,0,0,0);
    fcharge("T134",0,0); LEAK=1; TEMP=901; F(1,0,0,1,0,1,0); LEAK=0; F(1,0,0,1,0,2,0); TEMP=250; F(1,0,0,1,0,2,0);
    fcharge("T137",0,0); once(); once(); CAR=0; F(1,0,0,0,0,0,0); CAR=2; CARD=7; F(1,0,0,1,0,0,0); SA=1; ON200; LEAK=1; F(1,0,0,1,0,1,0);
    fcharge("T138",0,0); once(); once(); LEAK=1; F(1,0,0,1,0,1,1); CAR=0; LEAK=0; F(7000,0,0,0,0,1,1); CAR=2; F(1,0,0,1,0,1,1); RST=1; F(1,0,0,1,0,0,0);
#define TWICE_IDLE for (int i=0;i<2;i++) { LEAK=1; F(1,0,0,1,0,1,0); LEAK=0; F(600,0,0,1,0,1,0); F(1,0,0,1,0,0,0); }
    kbegin("T139",1,1379); F(1,0,0,1,0,0,0); CARD=7; SA=1; F(1,0,0,1,0,0,0); SA=CARD=0; TWICE_IDLE LEAK=1; F(1,0,0,1,0,1,1); LEAK=0; T=1380; F(1,0,0,1,0,1,1); T=1400; RST=1; F(1,0,0,1,0,0,0); RST=0; F(1000,0,0,1,0,0,0); SA=1; ON200; SA=0; T=420; F(1,0,0,4,1,0,0); T=1380; ON200;
    kbegin("T140",1,720); F(1,0,0,1,0,0,0); CARD=7; SA=1; F(1,0,0,1,0,0,0); SA=CARD=0; TWICE_IDLE LEAK=1; F(1,0,0,1,0,1,1); LEAK=0; RST=1; F(1,0,0,1,0,0,0); RST=0; T=1380; ON200;
#define NO_ROOM(n) fcharge(n,0,0); LIM=300; LOAD=100; ON200; LEAK=1; F(1,0,0,1,0,1,0); LEAK=0; LOAD=250; F(600,0,0,1,0,1,0); F(1,0,0,4,0,0,0)
    NO_ROOM("T141"); STOP=1; F(1,0,0,4,0,0,0); STOP=0; LOAD=100; F(100,0,0,4,0,0,0); ON200;
    NO_ROOM("T142"); CARD=7; F(1,0,0,1,0,0,0); CARD=0; LOAD=100; F(1000,0,0,1,0,0,0);
    fcharge("T143",0,0); TEMP=-400; ON200; TEMP=-401; F(1,0,0,1,0,2,0);
    kbegin("T144",0,0); CAR=0; for (int i=0;i<3;i++) { LEAK=1; F(1,0,0,0,0,1,0); LEAK=0; F(600,0,0,0,0,1,0); F(1,0,0,0,0,0,0); } CAR=2; CARD=7; F(1,0,0,1,0,0,0); SA=1; ON200; LEAK=1; F(1,0,0,1,0,1,0);
    kbegin("T145",0,0); CAR=1; CARD=7; F(1,0,0,1,0,0,0); CARD=0; SA=1; F(1,0,0,4,0,0,0); SA=0; LEAK=1; F(1,0,0,1,0,1,0); CARD=7; F(1,0,0,1,0,1,0); CARD=0; LEAK=0; F(600,0,0,1,0,1,0); F(1,0,0,4,0,0,0); CAR=2; ON200;
    both7("T135",400,0); TEMP=801; G(1,1,100,2,1,0,1,200,2,1,0); TEMP=749; for (int i=101;i<=200;i++) G(1,1,i,2,1,0,1,200,2,1,0);
    both7("T136",300,100); LEAK=1; G(1,0,0,1,0,1,1,101,2,1,0); LEAK=0; for (int i=102;i<=200;i++) G(1,0,0,1,0,1,1,i,2,1,0); G(501,0,0,1,0,1,1,200,2,1,0); G(10,0,0,4,0,0,1,100,2,1,0); G(1,1,100,2,1,0,1,100,2,1,0);

    kbegin("시작 전 고장 중 정지는 취소",0,0); CAR=1; F(1,0,0,1,0,0,0); CARD=7; SA=1; F(1,0,0,4,0,0,0); CARD=SA=0; LEAK=1; F(1,0,0,1,0,1,0); STOP=1; F(1,0,0,1,0,1,0); STOP=LEAK=0; CAR=2; F(600,0,0,1,0,1,0); F(9,0,0,1,0,0,0);
    fcharge("고장 때부터 누른 시작은 안 들음",0,0); CAR=1; F(1,0,0,4,1,0,0); CAR=2; LEAK=1; F(1,0,0,1,0,1,0); LEAK=0; SA=1; F(600,0,0,1,0,1,0); F(9,0,0,1,0,0,0); SA=0; F(1,0,0,1,0,0,0); SA=1; ON200;
    NO_ROOM("고장 뒤 쉼에서 시작은 취소"); SA=1; F(1,0,0,1,0,0,0); SA=0; LOAD=0; F(500,0,0,1,0,0,0);
    fcharge("쉬다 고장: 10초는 고장 중에도 잼",0,0); LIM=300; LOAD=250; F(1,0,0,4,1,0,0); LEAK=1; F(1,0,0,1,0,1,0); LEAK=0; LOAD=100; F(600,0,0,1,0,1,0); ON200;
    fcharge("쉬다 고장: 풀린 뒤 여유 없으면 쉼",0,0); LIM=300; LOAD=250; F(1,0,0,4,1,0,0); LEAK=1; F(1,0,0,1,0,1,0); LEAK=0; F(600,0,0,1,0,1,0); F(9,0,0,4,0,0,0); LOAD=100; F(100,0,0,4,0,0,0); ON200;
    fcharge("과전류로 끝날 주기의 고장은 이어 가지 않음",0,0); D.meas_a_da=211; F(51,1,200,2,1,0,0); LEAK=1; F(1,0,0,1,0,1,0); LEAK=0; D.meas_a_da=0; F(600,0,0,1,0,1,0); F(9,0,0,1,0,0,0);
    fcharge("고장 난 주기에 주인 카드",0,0); LEAK=1; CARD=7; F(1,0,0,1,0,1,0); LEAK=CARD=0; F(600,0,0,1,0,1,0); F(9,0,0,1,0,0,0);
    fcharge("리셋을 누르고 있던 것과 두 번 난 뒤의 리셋",0,0); once(); RST=1; F(9,1,200,2,1,0,0); RST=0; once(); LEAK=1; F(1,0,0,1,0,1,1); LEAK=0; RST=1; F(1,0,0,1,0,0,0); SA=1; ON200; RST=SA=0; once(); once(); LEAK=1; F(1,0,0,1,0,1,1);
    fcharge("리셋과 시작을 함께",0,0); once(); once(); LEAK=1; F(1,0,0,1,0,1,1); LEAK=0; RST=SA=1; ON200;
    kbegin("기다리다 고장 중 예약을 끔",1,720); F(1,0,0,1,0,0,0); CARD=7; SA=1; F(1,0,0,1,0,0,0); CARD=SA=0; LEAK=1; F(3,0,0,1,0,1,0); ON=0; F(1,0,0,1,0,1,0); LEAK=0; F(600,0,0,1,0,1,0); ON200;
    kbegin("리셋 대기 중 예약을 끔",1,720); F(1,0,0,1,0,0,0); CARD=7; SA=1; F(1,0,0,1,0,0,0); CARD=SA=0; TWICE_IDLE LEAK=1; F(1,0,0,1,0,1,1); LEAK=0; ON=0; RST=1; F(9,0,0,1,0,0,0);
    fcharge("고장 중 시각 모름은 돌아오면 다시 시작",1,1400); LEAK=1; F(1,0,0,1,0,1,0); LEAK=0; T=1440; F(1,0,0,1,0,1,0); T=1401; F(599,0,0,1,0,1,0); ON200;
    fcharge("낮춘 뒤 차가 안 줄이면 과전류",0,0); D.meas_a_da=200; ON200; TEMP=801; F(52,1,100,2,1,0,0); F(1,0,0,4,1,0,0);
    fcharge("센서 이상은 뜨거움을 바꾸지 않음",0,0); TEMP=850; F(1,1,100,2,1,0,0); TEMP=-401; F(1,0,0,1,0,2,0); TEMP=760; F(600,0,0,1,0,2,0); F(9,1,100,2,1,0,0);
    fcharge("되돌리다 다시 뜨거움",0,0); TEMP=850; F(1,1,100,2,1,0,0); TEMP=700; for (int i=101;i<=140;i++) F(1,1,i,2,1,0,0); TEMP=801; F(9,1,70,2,1,0,0);
    both7("한도를 넘겨도 뜨거워 막 낮춘 쪽은 5초",400,0); D.meas_a_da=D.meas_b_da=200; LOAD=20; TEMP=801; G(52,1,95+5,2,1,0,1,190,2,1,0); G(1,0,0,4,1,0,1,191,2,1,0);
    both7("낮은 전류에서 뜨거우면 그대로",300,200); TEMP=801; G(9,1,50,2,1,0,1,50,2,1,0); LOAD=0; for (int i=51;i<=150;i++) G(1,1,i<60?i:60,2,1,0,1,i,2,1,0);
}

/* 함께 고장이 풀리면 A가 먼저다. 리셋은 두 커넥터에 각각 적용된다. */
static void fault_turns(void)
{
    both7("함께 풀림",300,100); LEAK=D.leak_b=1; G(1,0,0,1,0,1,0,0,1,0,1); LEAK=D.leak_b=0; G(600,0,0,1,0,1,0,0,1,0,1);
        G(290,1,200,2,1,0,0,0,4,0,0); G(10,1,100,2,1,0,0,0,4,0,0); G(1,1,100,2,1,0,1,100,2,1,0);
    both7("쉬다 함께 풀림",300,100); LOAD=250; G(1,0,0,4,1,0,0,0,4,1,0); LEAK=D.leak_b=1; G(1,0,0,1,0,1,0,0,1,0,1); LEAK=D.leak_b=0; LOAD=100; G(600,0,0,1,0,1,0,0,1,0,1);
        G(90,1,200,2,1,0,0,0,4,0,0); G(10,1,100,2,1,0,0,0,4,0,0); G(1,1,100,2,1,0,1,100,2,1,0);
    both7("순서 중 A 고장이면 B가 바로",300,100); LEAK=D.leak_b=1; G(1,0,0,1,0,1,0,0,1,0,1); LEAK=D.leak_b=0; G(600,0,0,1,0,1,0,0,1,0,1); G(50,1,200,2,1,0,0,0,4,0,0); LEAK=1; G(1,0,0,1,0,1,1,200,2,1,0);
}

/* 고장의 언제나 성립해야 하는 것을 따로 만든 간단한 모형과 견준다. */
static void random_faults(void)
{
    enum { N = 2000000 };
    ctrl_in_t in = { 0, 0, 0, 200, 0, 300, 0, 0, 0, 0, 200, 0, 1400, 0, 1380, 420, 0, 1390, 400, 0, 0, 250, 0, 250, 0 };
    ctrl_out_t o, p;
    int fault[2] = {0,0}, count[2] = {0,0}, need[2] = {0,0}, clear[2] = {0,0}, hot[2] = {0,0}, preset = 1;
    long seen = 0, resets = 0, autos = 0, resumed = 0, eased = 0;
    name = "무작위 고장"; srand(11); ctrl_init(); memset(&p, 0, sizeof p);
    for (long i = 0; i < N; i++) {
        const int32_t was_car[2] = { in.car_a, in.car_b };
        random_input(&in, 0);
        in.car_a = was_car[0]; in.car_b = was_car[1];     /* 차는 아래에서 더 드물게 바꾼다 */
        in.meas_a_da = in.meas_b_da = 0;
        for (int k = 0; k < 2; k++) {
            int32_t *car = k ? &in.car_b : &in.car_a, *leak = k ? &in.leak_b : &in.leak_a, *temp = k ? &in.temp_b_dc : &in.temp_a_dc;
            if (*car == 0 ? chance(100) : *car != 2 && chance(200)) *car = 2;
            else if (chance(4000)) *car = rand() % 6 - 1;
            *leak = *leak ? !chance(20) : chance(3000);
            /* 충전 중인 때가 많게: 주인 카드는 드물게만 대고, 안 하고 있으면 카드와 시작을 넣는다 */
            if (in.card_id && in.card_id == (k ? p.user_b : p.user_a) && !chance(200)) in.card_id = 0;
            if (!(k ? p.lock_b : p.lock_a) && !(k ? p.fault_b : p.fault_a) && chance(200)) {
                *(k ? &in.stop_btn_b : &in.stop_btn_a) = 0;
                *(k ? &in.start_btn_b : &in.start_btn_a) = !*(k ? &in.start_btn_b : &in.start_btn_a);
                if (!(k ? p.user_b : p.user_a)) in.card_id = 10 + k;
            }
            if (chance(700)) *temp = chance(6) ? (chance(2) ? 901 : -401) : 700 + rand() % 200;
        }
        in.service_key = 1; in.reset_btn = in.reset_btn ? !chance(5) : chance(900);
        if (chance(100)) in.clock_min = (in.clock_min + 1) % 1440;
        if (chance(5000)) in.sched_on_a = !in.sched_on_a;
        ctrl_step(&in, &o); checks++;
        int car[2] = { in.car_a, in.car_b }, leak[2] = { in.leak_a, in.leak_b }, temp[2] = { in.temp_a_dc, in.temp_b_dc };
        int rl[2] = { o.relay_a, o.relay_b }, of[2] = { o.offer_a_da, o.offer_b_da }, lk[2] = { o.lock_a, o.lock_b }, lp[2] = { o.lamp_a, o.lamp_b };
        int fo[2] = { o.fault_a, o.fault_b }, nr[2] = { o.need_reset_a, o.need_reset_b }, us[2] = { o.user_a, o.user_b };
        int prl[2] = { p.relay_a, p.relay_b }, pof[2] = { p.offer_a_da, p.offer_b_da }, ok = 1;
        for (int k = 0; k < 2; k++) if (car[k] < 0 || car[k] > 3) car[k] = 0;   /* 범위 밖은 차 없음 */
        for (int k = 0; k < 2; k++) {
            int cause = leak[k] ? 1 : temp[k] > 900 || temp[k] < -400 ? 2 : 0, was = hot[k];
            if (temp[k] > 800) hot[k] = 1; else if (temp[k] >= -400 && temp[k] < 750) hot[k] = 0;
            if (cause) {
                if (!fault[k]) { seen++; clear[k] = 0; if (car[k]) need[k] = ++count[k] == 3; }
                fault[k] = cause; clear[k] = 0;
            } else if (fault[k]) {
                clear[k]++;
                if (need[k] ? in.reset_btn && !preset : clear[k] == 601) {
                    if (need[k]) { resets++; count[k] = 0; } else { autos++; resumed += rl[k]; }
                    fault[k] = need[k] = 0;
                }
            }
            if (!car[k]) count[k] = 0;
            ok = ok && fo[k] == fault[k] && nr[k] == need[k] && (!rl[k] || (lk[k] && us[k] && car[k] == 2)) && !!of[k] == rl[k];
            if (fault[k]) ok = ok && !rl[k] && !lk[k] && lp[k] == (car[k] == 0 ? 0 : car[k] == 3 ? 3 : 1);
            if (rl[k] && prl[k] && hot[k] && !was) { ok = ok && of[k] <= (pof[k] / 2 > 60 ? pof[k] / 2 : 60); eased++; }
            if (rl[k] && prl[k]) ok = ok && of[k] <= pof[k] + 1;
            if (rl[k] && hot[k]) ok = ok && of[k] <= 160;
        }
        /* 뜨거워서 낮추거나 되돌리는 쪽만 옆보다 낮다 */
        int limit = in.home_limit_da < 100 || in.home_limit_da > 1000 ? 200 : in.home_limit_da;
        if (in.home_load_da >= 0 && in.home_load_da <= 1000 && (rl[0] || rl[1])) ok = ok && of[0] + of[1] + in.home_load_da <= limit;
        if (!ok) { printf("FAIL 무작위 고장 %ld: 차 %d/%d 출력 (%d,%d,%d,%d,%d,%d)/(%d,%d,%d,%d,%d,%d) 모형 (%d,%d)/(%d,%d)\n", i, car[0], car[1],
            rl[0], of[0], lp[0], lk[0], fo[0], nr[0], rl[1], of[1], lp[1], lk[1], fo[1], nr[1], fault[0], need[0], fault[1], need[1]); fails++; return; }
        p = o; preset = in.reset_btn;
    }
    printf("무작위 고장: 고장 %ld, 저절로 풀림 %ld(바로 충전 %ld), 리셋 %ld, 낮춤 %ld\n", seen, autos, resumed, resets, eased);
    if (seen < 200 || autos < 100 || resumed < 100 || resets < 20 || eased < 200) { printf("FAIL 무작위 고장: 덮은 범위 부족\n"); fails++; }
}

/* ---- 태양광 (T146~T167) ---- */
#define SUN D.solar_spare_da
#define MODE D.solar_on_a
#define S1(n, offer, lamp) W(n, offer, lamp, 0, 0)
/* A만 태양광 모드이고 B에 차가 없다. 꽂힌 채 한 주기를 보낸다 */
static void sun1(const char *n, int sun)
{
    begin2(n, 1000, 0); D.car_b = 0; MODE = 1; SUN = sun; S1(1,0,1);
}
static void sun1_on(const char *n, int sun) { sun1(n, sun); SA=1; S1(1, sun < 200 ? sun : 200, 2); SA=0; }
/* 두 대 모두 충전 중. 모드는 붙은 뒤에 켜고 전류가 자리 잡을 때까지 돌린다 */
static void sun2(const char *n, int limit, int ld, int on_a, int on_b_, int sun, int each)
{
    both(n, limit, ld); D.solar_on_a = on_a; D.solar_on_b = on_b_; SUN = sun;
    for (int i = 0; i < 300; i++) { ctrl_out_t o; owner_step(&D, &o); }
    W(1,each,2,each,2);
}

static void solar_one(void)
{
    sun1("T146",150); SA=1; S1(1,150,2); SA=0; SUN=100; S1(1,100,2); SUN=150; for (int i=101;i<=150;i++) S1(1,i,2); S1(20,150,2);
    sun1("T147",59); SA=1; S1(1,0,4); SA=0; S1(700,0,4); SUN=60; S1(600,0,4); S1(1,60,2);
    sun1_on("T148",150); SUN=30; S1(6000,60,2); S1(1,0,4); SUN=150; S1(600,0,4); S1(1,150,2);
        SUN=59; S1(1,0,4); SUN=150; S1(600,0,4); S1(1,150,2); SUN=59; S1(1,0,4); SUN=150; S1(600,0,4); S1(1,150,2);   /* T158 */
        D.car_a=1; S1(1,0,1); D.car_a=2; SA=1; S1(1,150,2); SA=0; SUN=0; S1(6000,60,2); S1(1,0,4);
    sun1_on("T149",100); SUN=0; S1(2000,60,2); SUN=100; for (int i=61;i<=100;i++) S1(1,i,2); S1(960,100,2); SUN=0; S1(4000,60,2); S1(1,0,4);
    sun1("T150",300); D.cable_a_da=320; LIM=300; D.home_load_da=100; SA=1; S1(1,200,2); SA=0; S1(600,200,2); D.home_load_da=241; S1(1,0,4);
        D.home_load_da=100; S1(100,0,4); S1(1,200,2);        /* 태양광은 계속 충분했으므로 10초만 */
    begin2("T151",1000,0); D.car_b=0; S1(0,0,0); D.sched_on_a=1; D.sched_start_a_min=1380; D.sched_end_a_min=420; T=1379; MODE=1; SUN=0; S1(1,0,1); T=1380; S1(7000,200,2); T=420; S1(1,0,1);
    begin2("T152",1000,0); D.car_b=0; D.sched_on_a=1; D.sched_start_a_min=1380; D.sched_end_a_min=420; T=720; MODE=1; SUN=200; S1(1,0,1); SA=1; S1(1,0,1); SA=0; S1(1000,0,1);
    sun1_on("T153",100); MODE=0; for (int i=101;i<=200;i++) S1(1,i,2); MODE=1; SUN=0; S1(1,60,2);
        S1(2999,60,2); MODE=0; for (int i=61;i<=200;i++) S1(1,i,2); S1(60,200,2); MODE=1; S1(3000,60,2); S1(1,0,4);   /* 껐다 켜도 이어서 셈 */
    sun1_on("T154",100); SUN=501; S1(1,60,2); SUN=-1; S1(1,60,2); SUN=100; S1(1,61,2);
    sun1_on("T155",150); D.temp_a_dc=801; S1(1,75,2); SUN=70; S1(1,70,2); D.temp_a_dc=749; SUN=150; S1(1,71,2);
    sun1("T156",0); SA=1; S1(1,0,4); SA=0; S1(5,0,4); MODE=0; S1(1,200,2);
    sun1("T157",0); LIM=300; D.home_load_da=100; SA=1; S1(1,0,4); SA=0; D.home_load_da=250; S1(5,0,4); MODE=0; S1(5,0,4); D.home_load_da=100; S1(1,200,2);
    sun1("T165",59); SA=1; S1(1,0,4); SA=0; S1(3,0,4); SA=1; S1(1,0,1); SA=0; SUN=200; S1(1000,0,1);
    sun1("60초는 끊기면 처음부터",0); SA=1; S1(1,0,4); SA=0; SUN=60; S1(600,0,4); SUN=59; S1(1,0,4); SUN=60; S1(600,0,4); S1(1,60,2);
    sun1("집 쉼에서 모드를 끄면 10초",200); LIM=300; D.home_load_da=250; SA=1; S1(1,0,4); SA=0; MODE=0; D.home_load_da=100; S1(100,0,4); S1(1,200,2);
    sun1("집 쉼이 태양광 쉼으로 바뀜",0); LIM=300; D.home_load_da=250; SA=1; S1(1,0,4); SA=0; D.home_load_da=100; S1(101,0,4); D.home_load_da=250; S1(1,0,4); MODE=0; D.home_load_da=100; S1(1,200,2);
    sun1_on("고장 뒤에도 보탠 시간은 이어서 셈",100); SUN=0; S1(3000,60,2); D.leak_a=1; S1(1,0,1); D.leak_a=0; SUN=100; S1(600,0,1); S1(1,100,2); SUN=0; S1(3000,60,2); S1(1,0,4);
}

static void solar_two(void)
{
    sun2("T159",400,100,1,0,100,100); SUN=0; W(6000,60,2,60,2); for (int i=61;i<=200;i++) W(1,0,4,i,2);
        SUN=100; W(600,0,4,200,2); W(10,0,4,100,2); W(5,100,2,100,2);
    sun2("T160",1000,0,1,1,200,100); SUN=80; W(6000,60,2,60,2); for (int i=61;i<=80;i++) W(1,i,2,0,4); W(30,80,2,0,4);
        SUN=120; for (int i=81;i<=120;i++) W(1,i,2,0,4); W(560,120,2,0,4); W(10,60,2,0,4); W(5,60,2,60,2);
    begin2("T161",1000,0); D.solar_on_a=D.solar_on_b=1; SUN=200; SA=1; W(1,200,2,0,1); SA=0; SB=1; W(1,100,2,0,4); SB=0; W(9,100,2,0,4); W(1,100,2,100,2); D.stop_btn_b=1; W(1,101,2,0,1);
    begin2("T162",300,200); MODE=1; SUN=0; SA=1; W(1,0,4,0,1); SA=0; SB=1; W(1,0,4,100,2); SB=0; SUN=80; W(600,0,4,100,2); W(1,80,2,0,4); D.car_a=3; W(100,0,3,0,4); W(1,0,3,100,2);
    sun2("T163",400,100,1,0,100,100); D.home_load_da=300; W(1,100,2,0,4); D.home_load_da=100; W(110,100,2,0,4); W(1,100,2,100,2);
        D.home_load_da=300; SUN=80; W(1,80,2,0,4); SUN=0; W(100,60,2,0,4); W(10,50,2,0,4); W(5,50,2,50,2); SUN=80; W(1,51,2,0,4);   /* T164 */
    begin2("두 태양광 차를 함께 시작, 한 대 몫뿐",1000,0); D.solar_on_a=D.solar_on_b=1; SUN=100; SA=SB=1; W(1,100,2,0,4); SA=SB=0; W(1000,100,2,0,4); D.car_a=3; W(1,0,3,100,2);
    begin2("두 태양광 차를 함께 시작, 두 대 몫",1000,0); D.solar_on_a=D.solar_on_b=1; SUN=150; SA=SB=1; W(1,150,2,0,4); SA=SB=0; W(289,150,2,0,4); W(10,75,2,0,4); W(5,75,2,75,2);
    sun2("둘 다 태양광, 해가 없음",1000,0,1,1,0,60); W(6000-301,60,2,60,2); W(1,0,4,0,4); SUN=80; W(600,0,4,0,4); W(200,80,2,0,4);
    sun2("집 여유 반 몫을 태양광이 채움",300,200,1,1,100,50); W(7000,50,2,50,2); SUN=99; W(6000,49+1,2,50,2);
    sun2("집 여유가 6A 밑이면 바로 쉼",400,100,1,1,300,150); W(300,150,2,150,2); D.home_load_da=341; W(1,0,4,0,4); D.home_load_da=100; W(100,0,4,0,4); W(500,200,2,0,4); W(10,150,2,0,4); W(1,150,2,150,2);   /* B는 두 대에 충분함이 60초 이어져야 한다 */
    begin2("다 찼던 태양광 차는 10분 뒤에 밀어냄",300,200); D.car_a=3; MODE=1; SUN=100; SB=1; W(1,0,3,100,2); SB=0; D.car_a=2; SA=1; W(1,0,4,100,2); SA=0; W(5989,0,4,100,2); W(10,0,4,50,2); W(1,100,2,0,4);
    begin2("밀린 차가 예약 중이어도 같음",300,200); MODE=1; SUN=100; D.sched_on_b=1; D.sched_start_b_min=0; D.sched_end_b_min=600; D.car_b=0; T=30; W(1,0,1,0,0); D.car_b=2; W(1,0,1,100,2); SA=1; W(1,100,2,0,4);
}

/* R47. 카드는 적은 대로만 댄다 */
static void solar_day(void)
{
    kbegin("T166",0,0); MODE=1; K(1,0,1,0,0,0); CARD=7; K(1,0,1,0,7,1); CARD=0; SA=1; K(1,0,4,0,7,1); SA=0; K(29,0,4,0,7,1); K(864000-30,0,4,0,7,0); K(1,0,1,0,0,0);
    kbegin("다시 댄 때부터 24시간",0,0); MODE=1; K(1,0,1,0,0,0); CARD=7; K(1,0,1,0,7,1); CARD=0; K(30,0,1,0,7,1); K(970,0,1,0,7,0); CARD=7; K(1,0,1,0,7,1); CARD=0; SA=1; K(1,0,4,0,7,1); SA=0; K(29,0,4,0,7,1); K(500,0,4,0,7,0);
        CARD=7; K(1,0,4,0,7,1); CARD=0; K(30,0,4,0,7,1); K(864000-561,0,4,0,7,0); K(1,0,1,0,0,0);
    kcharge("T167",0,0); MODE=1; K(6000,1,2,1,7,0); K(900001,0,4,1,7,0);
    kbegin("태양광이 아닌 쉼은 제한 없음",0,0); LIM=300; D.home_load_da=250; K(1,0,1,0,0,0); CARD=7; SA=1; K(1,0,4,0,7,1); CARD=SA=0; K(30,0,4,0,7,1); K(900000,0,4,0,7,0); MODE=1; K(1,0,1,0,0,0);
}

/* 신고 7-1. 24시간을 clock_min으로 잰다. from 다음 분부터 to까지 1분에 n주기씩 보낸다 */
static void clock_to(int line, int to, int n, int lamp, int lock)
{
    while (T != to) { T = (T + 1) % 1440; kstep(line, n, 0, lamp, lock, 3, 0); }
}
#define TO(...) clock_to(__LINE__, __VA_ARGS__)
static void solar_clock(void)
{
#define NOON(n) kbegin(n,0,720); MODE=1; SUN=0; K(1,0,1,0,0,0); CARD=3; SA=1; K(1,0,4,0,3,1); CARD=SA=0; K(30,0,4,0,3,1); K(1,0,4,0,3,0)
    NOON("신고 7-1"); TO(719,10,4,0); K(500,0,4,0,3,0); T=720; K(1,0,1,0,0,0); SUN=200; K(1000,0,1,0,0,0);
        CARD=3; SA=1; K(1,1,2,1,3,1);
    NOON("신고 7-1: 시각이 건너뜀"); T=1380; K(1,0,4,0,3,0); T=360; K(1,0,4,0,3,0); T=719; K(1,0,4,0,3,0); T=725; K(1,0,1,0,0,0);
    NOON("신고 7-1: 시각이 잠깐 이상함"); TO(900,3,4,0); T=-1; K(50,0,4,0,3,0); T=1440; K(50,0,4,0,3,0); T=910; K(1,0,4,0,3,0); TO(719,3,4,0); T=720; K(1,0,1,0,0,0);
    NOON("신고 7-1: 그 전에 해가 나면 충전"); TO(660,3,4,0); SUN=100; K(600,0,4,0,3,0); K(1,1,2,1,3,0);
        SUN=0; K(6000,1,2,1,3,0); K(1,0,4,1,3,0); TO(659,2,4,1); TO(658,2,4,1);     /* 충전한 적이 있으면 제한 없음 */
    kbegin("신고 7-1: 시작이 아니라 카드를 댄 때부터",0,720); MODE=1; SUN=0; K(1,0,1,0,0,0); CARD=3; K(1,0,1,0,3,1); CARD=0; K(30,0,1,0,3,1); K(1,0,1,0,3,0); TO(725,600,1,0); SA=1; K(1,0,4,0,3,0); SA=0; TO(719,2,4,0); T=720; K(1,0,1,0,0,0);
    kbegin("신고 7-1: 차보다 카드를 먼저 댐",0,720); CAR=0; MODE=1; SUN=0; CARD=3; K(1,0,0,0,0,1); CARD=0; K(30,0,0,0,0,1); T=725; K(1,0,0,0,0,0); CAR=2; SA=1; K(1,0,4,0,3,0); SA=0; TO(719,2,4,0); T=720; K(1,0,1,0,0,0);
}

/* 태양광의 언제나 성립해야 하는 것을 따로 만든 간단한 모형과 견준다. */
static void random_solar(void)
{
    ctrl_in_t in = { 0, 0, 0, 200, 0, 300, 0, 0, 0, 0, 200, 0 };
    ctrl_out_t o, p;
    long bought[2] = {0,0}, topped = 0, begun = 0, resumed = 0, alone = 0, together = 0, spent = 0;
    int run = 0, press[2] = {0,0};
    name = "무작위 태양광"; srand(13); power_on(); memset(&p, 0, sizeof p);
    for (long i = 0; i < 4000000; i++) {
        const ctrl_in_t was = in;
        random_input(&in, 0);
        in.meas_a_da = in.meas_b_da = 0;
        if (!chance(20)) {       /* 10분을 다 쓸 만큼 충전이 이어지게 차, 버튼, 케이블을 드물게 바꾼다 */
            in.car_a = was.car_a; in.start_btn_a = was.start_btn_a; in.stop_btn_a = was.stop_btn_a; in.cable_a_da = was.cable_a_da;
            in.car_b = was.car_b; in.start_btn_b = was.start_btn_b; in.stop_btn_b = was.stop_btn_b; in.cable_b_da = was.cable_b_da;
        }
        if (in.stop_btn_a && !chance(10)) in.stop_btn_a = 0;
        if (in.stop_btn_b && !chance(10)) in.stop_btn_b = 0;
        if (!chance(20)) { in.home_load_da = was.home_load_da; in.home_limit_da = was.home_limit_da; }
        if (!p.relay_a && p.lamp_a != 3 && chance(p.lamp_a == 4 && !p.lock_a ? 3000 : 700)) in.start_btn_a = 1;   /* 멈춰 있으면 다시 건다 */
        if (!p.relay_b && p.lamp_b != 3 && chance(p.lamp_b == 4 && !p.lock_b ? 3000 : 700)) in.start_btn_b = 1;
        for (int k = 0; k < 2; k++) if ((k ? in.car_b : in.car_a) == 1 && !chance(20)) *(k ? &in.car_b : &in.car_a) = 2;
        if (in.start_btn_a && !chance(4)) in.start_btn_a = 0;
        if (in.start_btn_b && !chance(4)) in.start_btn_b = 0;
        if (chance(1500)) in.solar_spare_da = chance(12) ? (chance(2) ? -1 : 501) : chance(3) ? rand() % 60 : 50 + rand() % 350;
        if (chance(20000)) in.solar_on_a = !in.solar_on_a;
        if (chance(20000)) in.solar_on_b = !in.solar_on_b;
        owner_step(&in, &o); checks++;
        int sun = in.solar_spare_da < 0 || in.solar_spare_da > 500 ? 0 : in.solar_spare_da;
        int spare = (in.home_limit_da < 100 || in.home_limit_da > 1000 ? 200 : in.home_limit_da) - in.home_load_da;
        int load_ok = in.home_load_da >= 0 && in.home_load_da <= 1000;
        int on[2] = { in.solar_on_a, in.solar_on_b }, rl[2] = { o.relay_a, o.relay_b }, of[2] = { o.offer_a_da, o.offer_b_da };
        int prl[2] = { p.relay_a, p.relay_b }, lp[2] = { o.lamp_a, o.lamp_b }, st[2] = { in.start_btn_a, in.start_btn_b };
        int ok = 1, sum = 0;
        run = sun >= 60 ? run + 1 : 0;
        for (int k = 0; k < 2; k++) if (on[k] && rl[k]) sum += of[k];
        for (int k = 0; k < 2; k++) {
            if (!rl[k] && st[k]) press[k] = 1;
            /* 떨어져 있을 때 새로 누르면 쉼을 취소하거나 새로 거는 것이므로 앞 충전은 끝났다 */
            if (!prl[k] && st[k] && !(k ? was.start_btn_b : was.start_btn_a)) bought[k] = 0;
            if (lp[k] < 2 || lp[k] == 3) bought[k] = 0;
            if (lp[k] == 4 && !(k ? o.lock_b : o.lock_a)) bought[k] = 0;
            if (!on[k] || !rl[k]) continue;
            if (sum > sun) { topped++; ok = ok && of[k] <= 60 && prl[k] && ++bought[k] <= 6000; }
            if (!prl[k]) { begun++; ok = ok && sun >= 60; if (!press[k] && !st[k]) resumed++; }
            if (prl[k] == 0 && lp[k] == 2 && (k ? p.lock_b : p.lock_a) && !st[k] && !press[k]) ok = ok && run >= 601;
        }
        for (int k = 0; k < 2; k++) if (prl[k] && !rl[k] && lp[k] == 4 && on[k] && sun < 60 && load_ok && spare >= 60) spent++;
        if (rl[0] && rl[1]) { together++; ok = ok && of[0] == of[1]; }
        if (load_ok && spare >= 60 && spare < 120 && sun >= 60 && on[0] != on[1] && rl[on[1]]) { alone++; ok = ok && !rl[on[0]]; }
        if (load_ok) ok = ok && of[0] + of[1] <= (spare > 0 ? spare : 0);
        for (int k = 0; k < 2; k++) if (rl[k]) ok = ok && of[k] >= 30 && (!load_ok || spare >= 60);
        if (!ok) { printf("FAIL 무작위 태양광 %ld: 모드 %d/%d 태양광 %d 여유 %d 출력 (%d,%d)/(%d,%d) 보탬 %ld/%ld run %d\n", i, on[0], on[1], sun, spare, of[0], lp[0], of[1], lp[1], bought[0], bought[1], run); fails++; return; }
        for (int k = 0; k < 2; k++) if (rl[k]) press[k] = 0;
        p = o;
    }
    printf("무작위 태양광: 보탬 %ld, 시작 %ld(이어서 %ld), 다 써서 쉼 %ld, 먼저 %ld, 함께 %ld\n", topped, begun, resumed, spent, alone, together);
    if (topped < 10000 || begun < 100 || resumed < 10 || spent < 20 || alone < 1000 || together < 10000) { printf("FAIL 무작위 태양광: 덮은 범위 부족\n"); fails++; }
}

/* ---- 우선 충전 (T169~T190) ---- */
#define PA D.prio_btn_a
#define PB D.prio_btn_b
/* 두 대의 (relay, offer, lamp, prio). n주기 모두 같아야 한다 */
static void qstep(int line, int n, int ra, int oa, int la, int pa, int rb, int ob, int lb, int pb)
{
    for (int i = 0; i < n; i++) {
        owner_step(&D, &last); checks++;
        if (last.relay_a != ra || last.offer_a_da != oa || last.lamp_a != la || last.prio_a != pa
            || last.relay_b != rb || last.offer_b_da != ob || last.lamp_b != lb || last.prio_b != pb) {
            printf("FAIL %s%s line %d cycle %d: got (%d,%d,%d,%d)/(%d,%d,%d,%d) want (%d,%d,%d,%d)/(%d,%d,%d,%d)\n", name, on_b ? " [바꿈]" : "", line, i,
                   (int)last.relay_a, (int)last.offer_a_da, (int)last.lamp_a, (int)last.prio_a,
                   (int)last.relay_b, (int)last.offer_b_da, (int)last.lamp_b, (int)last.prio_b, ra, oa, la, pa, rb, ob, lb, pb);
            fails++; return;
        }
    }
}
#define Q(...) qstep(__LINE__, __VA_ARGS__)
/* 확인하지 않고 n주기를 보낸다. 우선 버튼은 첫 주기만 누른다 */
static void go(int n) { while (n-- > 0) { owner_step(&D, &last); PA = PB = 0; } }
/* A에 우선이 걸려 둘 다 충전 중이고 전류가 자리 잡음 */
static void prio2(const char *n, int limit, int ca, int cb) { both(n, limit, 0); D.cable_a_da = ca; D.cable_b_da = cb; go(300); PA = 1; go(400); }
static void night_a(void) { D.sched_on_a = 1; D.sched_start_a_min = 1380; D.sched_end_a_min = 420; T = 720; }
/* A는 예약을 기다리고 B는 충전 중 */
static void night2(const char *n, int limit)
{
    begin2(n, limit, 0); D.cable_a_da = D.cable_b_da = 320; night_a(); go(1); SA = 1; go(1); SA = 0; SB = 1; go(1); SB = 0;
    Q(1,0,0,1,0,1,limit < 320 ? limit : 320,2,0);
}

/* A, B를 바꾸어도 같아야 하는 것 */
static void prio_two(void)
{
    both("T169",300,0); Q(1,1,150,2,0,1,150,2,0); PA=1; Q(1,1,151,2,1,1,75,2,0); PA=0; Q(1,1,152,2,1,1,76,2,0); go(47); Q(1,1,200,2,1,1,100,2,0); Q(50,1,200,2,1,1,100,2,0); D.car_a=3; Q(1,0,0,3,0,1,101,2,0); go(98); Q(5,0,0,3,0,1,200,2,0);
    both("T170",400,0); D.cable_a_da=D.cable_b_da=320; Q(1,1,200,2,0,1,200,2,0); PA=1; Q(1,1,201,2,1,1,100,2,0); go(65); Q(9,1,267,2,1,1,133,2,0);
    both("T171",300,0); D.cable_a_da=100; Q(1,1,100,2,0,1,100,2,0); PA=1; Q(1,1,100,2,1,1,101,2,0); go(98); Q(9,1,100,2,1,1,200,2,0);
    prio2("T172",300,200,200); Q(1,1,200,2,1,1,100,2,0); D.temp_a_dc=801; Q(1,1,100,2,1,1,101,2,0); go(98); Q(9,1,100,2,1,1,200,2,0); D.temp_a_dc=749; Q(1,1,101,2,1,1,60,2,0); go(98); Q(9,1,200,2,1,1,100,2,0);
    both("T173",180,0); PA=1; Q(1,1,91,2,1,1,60,2,0); PA=0; go(28); Q(1,1,120,2,1,1,60,2,0); LIM=179; for (int i=121;i<=179;i++) Q(1,1,i,2,1,0,0,4,0); Q(41,1,179,2,1,0,0,4,0);
        LIM=180; Q(100,1,180,2,1,0,0,4,0); Q(10,1,120,2,1,0,0,4,0); Q(9,1,120,2,1,1,60,2,0);
    prio2("T174",300,200,200); PB=1; Q(1,1,60,2,0,1,101,2,1); PB=0; go(98); Q(9,1,100,2,0,1,200,2,1);
    begin2("T175",300,0); D.cable_a_da=D.cable_b_da=320; SA=1; go(1); SA=0; PA=1; go(1); Q(1,1,300,2,1,0,0,1,0); SB=1; Q(1,1,200,2,1,0,0,4,0); SB=0; Q(9,1,200,2,1,0,0,4,0); Q(9,1,200,2,1,1,100,2,0);
    night2("T176",300); PA=1; Q(1,0,0,4,1,1,100,2,0); PA=0; Q(9,0,0,4,1,1,100,2,0); Q(9,1,200,2,1,1,100,2,0);
    night2("T177",150); PA=1; Q(1,1,150,2,1,0,0,4,0); PA=0; Q(500,1,150,2,1,0,0,4,0);
    both("T178",400,0); D.cable_a_da=D.cable_b_da=320; D.solar_on_b=1; SUN=100; go(5); Q(1,1,100,2,0,1,100,2,0); PA=1; Q(1,1,101,2,1,1,60,2,0); go(198); Q(9,1,300,2,1,1,100,2,0);
        SUN=0; Q(1,1,301,2,1,1,60,2,0); go(5999-1); Q(1,1,320,2,1,1,60,2,0); Q(1,1,320,2,1,0,0,4,0);   /* 옆 차의 보탠 시간은 그대로 센다 */
    both("T179",300,0); D.solar_on_a=D.solar_on_b=1; SUN=120; go(5); Q(1,1,60,2,0,1,60,2,0); PA=1; Q(1,1,61,2,1,1,60,2,0); go(138); Q(9,1,200,2,1,1,100,2,0);
    both("T187",300,0); PA=1; go(100); night_a(); Q(1,1,200,2,1,1,100,2,0); PB=1; Q(1,0,0,4,0,1,101,2,1); PB=0; go(98); Q(9,0,0,4,0,1,200,2,1); T=1380; Q(10,0,0,4,0,1,200,2,1); Q(9,1,100,2,0,1,200,2,1);
    both("T188",170,0); D.cable_a_da=100; Q(1,1,85,2,0,1,85,2,0); PA=1; Q(1,1,86,2,1,1,60,2,0); go(13); Q(1,1,100,2,1,1,61,2,0); go(8); Q(1,1,100,2,1,1,70,2,0); LIM=159; Q(9,1,100,2,1,0,0,4,0);

    /* 밀려난 뒤와 돌아오기 */
    prio2("여유가 줄면 바로 내림",300,200,200); LIM=240; Q(1,1,160,2,1,1,80,2,0); LIM=300; Q(1,1,161,2,1,1,80,2,0);
    prio2("집 여유가 6A 밑이면 둘 다 쉼",300,200,200); LIM=100; D.home_load_da=41; Q(9,0,0,4,1,0,0,4,0);
    prio2("옆 차만 뜨거움",300,320,200); Q(1,1,200,2,1,1,100,2,0); D.temp_b_dc=801; Q(1,1,201,2,1,1,60,2,0); go(38); Q(9,1,240,2,1,1,60,2,0); D.temp_b_dc=749; Q(1,1,200,2,1,1,61,2,0); go(38); Q(9,1,200,2,1,1,100,2,0);
    prio2("우선 차가 다 차면 밀렸던 옆 차는 10초 뒤",150,200,200); Q(1,1,150,2,1,0,0,4,0); D.car_a=3; Q(100,0,0,3,0,0,0,4,0); Q(9,0,0,3,0,1,150,2,0);
    begin2("뜨거운 우선 차가 붙음",300,0); D.temp_a_dc=801; SB=1; go(1); SB=0; D.car_a=1; SA=1; go(1); SA=0; PA=1; go(1); D.car_a=2; Q(10,0,0,4,1,1,100,2,0); Q(1,1,100,2,1,1,101,2,0); go(98); Q(9,1,100,2,1,1,200,2,0);
    prio2("우선 차가 쉬는 동안은 옆 차가 다 씀",300,200,200); D.solar_on_b=1; SUN=100; go(100); D.car_a=1; Q(1,0,0,4,0,1,100,2,0);
    both("밀린 태양광 차의 보탠 시간은 세지 않음",400,0); D.solar_on_b=1; SUN=0; go(1000); PA=1; go(1); LIM=170; go(3000); Q(1,1,170,2,1,0,0,4,0);
        LIM=400; SUN=100; go(700); Q(1,1,200,2,1,1,100,2,0); SUN=0; go(4998); Q(1,1,200,2,1,1,60,2,0); Q(1,1,200,2,1,0,0,4,0);
}

/* A가 먼저인 규칙이 있는 것과 커넥터 이름이 정해진 것 */
static void prio_turns(void)
{
    both("T189",300,0); PA=PB=1; Q(1,1,151,2,1,1,75,2,0); Q(1,1,152,2,1,1,76,2,0);
    prio2("B에 걸려 있어도 함께 누르면 A",300,200,200); PB=1; go(200); PA=PB=1; Q(1,1,101,2,1,1,60,2,0);
    begin2("T190",150,0); SA=SB=1; Q(1,1,150,2,0,0,0,4,0); SA=SB=0; Q(9,1,150,2,0,0,0,4,0); PB=1; Q(1,1,150,2,0,0,0,4,1); PB=0; Q(289,1,150,2,0,0,0,4,1); Q(9,0,0,4,0,1,150,2,1);
    begin2("30초 뒤 여유가 넉넉하면 합류",300,0); SA=SB=1; go(1); SA=SB=0; PB=1; go(1); go(287); Q(1,1,200,2,0,0,0,4,1); Q(10,1,100,2,0,0,0,4,1); Q(9,1,100,2,0,1,200,2,1);
    begin2("30초의 합류 중에 여유가 줄면 그만둠",300,0); SA=SB=1; go(1); SA=SB=0; PB=1; go(1); go(293); LIM=150; Q(1,1,101,2,0,0,0,4,1); Q(1,1,102,2,0,0,0,4,1); go(4); Q(1,0,0,4,0,1,150,2,1);
    begin2("다 찼던 우선 차도 10분은 기다림",150,0); D.car_a=3; SB=1; go(1); SB=0; D.car_a=2; SA=1; go(1); SA=0; PA=1; Q(1,0,0,4,1,1,150,2,0); PA=0; Q(5998,0,0,4,1,1,150,2,0); Q(9,1,150,2,1,0,0,4,0);
    both_rest("함께 쉬다가 여유가 적으면 우선만"); PB=1; go(1); LOAD=150; go(100); Q(9,0,0,4,0,1,150,2,1);
    both_rest("함께 쉬다가 여유가 넉넉하면 A 먼저"); PB=1; go(1); LOAD=0; go(100); Q(90,1,200,2,0,0,0,4,1); Q(10,1,100,2,0,0,0,4,1); Q(9,1,100,2,0,1,200,2,1);
}

/* A의 (relay, offer, lamp, prio). B에는 차가 없다 */
static void ystep(int line, int n, int ra, int oa, int la, int pa)
{
    for (int i = 0; i < n; i++) {
        step(&D, &last); checks++;
        if (last.relay_a != ra || last.offer_a_da != oa || last.lamp_a != la || last.prio_a != pa || last.prio_b) {
            printf("FAIL %s%s line %d cycle %d: got (%d,%d,%d,%d) want (%d,%d,%d,%d)\n", name, on_b ? " [바꿈]" : "", line, i,
                   (int)last.relay_a, (int)last.offer_a_da, (int)last.lamp_a, (int)last.prio_a, ra, oa, la, pa);
            fails++; return;
        }
    }
}
#define Y(...) ystep(__LINE__, __VA_ARGS__)
/* 카드 1로 확정하고 예약 시각을 기다리는 A */
static void waiting(const char *n) { kbegin(n,1,720); TEMP = 250; Y(1,0,0,1,0); CARD=1; SA=1; Y(1,0,0,1,0); CARD=0; SA=0; Y(40,0,0,1,0); }
static void urgent(const char *n) { waiting(n); PA=1; Y(1,1,200,2,1); PA=0; }
static void prio_one(void)
{
    urgent("T180"); T=1380; Y(5,1,200,2,1); T=420; Y(5,1,200,2,1); CAR=3; Y(1,0,0,3,0); CAR=2; Y(1000,0,0,4,0); T=1380; Y(1,1,200,2,0);
    kbegin("T181",0,720); MODE=1; SUN=0; Y(1,0,0,1,0); CARD=1; SA=1; Y(1,0,0,4,0); CARD=0; SA=0; Y(5,0,0,4,0); PA=1; Y(1,1,200,2,1);
    kbegin("T182",0,720); Y(1,0,0,1,0); CARD=1; Y(1,0,0,1,0); CARD=0; PA=1; Y(1,0,0,1,0); PA=0; SA=1; Y(1,1,200,2,0); SA=0; PA=1; Y(1,1,200,2,1); PA=0; Y(1,1,200,2,1); PA=1; Y(1,1,200,2,1);
    urgent("T183"); CARD=1; Y(1,0,0,1,0); CARD=0; PA=1; Y(1,0,0,1,0); PA=0; T=1380; Y(1,1,200,2,0);
    urgent("T184"); T=1400; Y(1,1,200,2,1); D.meas_a_da=211; Y(51,1,200,2,1); Y(1,0,0,4,0); D.meas_a_da=0; Y(1000,0,0,4,0); T=420; Y(1,0,0,4,0); T=1380; Y(1,1,200,2,0);
    urgent("T185"); for (int k=0;k<2;k++) { LEAK=1; Y(1,0,0,1,1); LEAK=0; Y(600,0,0,1,1); Y(1,1,200,2,1); } LEAK=1; Y(1,0,0,1,0); LEAK=0; Y(900,0,0,1,0); PA=1; Y(1,0,0,1,0);
    urgent("T186"); LIM=300; LOAD=100; Y(1,1,200,2,1); LOAD=250; Y(1,0,0,4,1); LOAD=100; Y(100,0,0,4,1); Y(1,1,200,2,1);

    kbegin("전원이 들어올 때 눌려 있던 우선은 아님",0,720); PA=1; CARD=1; SA=1; Y(1,0,0,1,0); SA=0; Y(1,0,0,1,0); SA=1; Y(9,1,200,2,0); PA=0; Y(1,1,200,2,0); PA=1; Y(1,1,200,2,1);
    kbegin("시작과 같은 주기의 우선은 버림",0,720); CARD=1; Y(1,0,0,1,0); SA=PA=1; Y(9,1,200,2,0);
    kbegin("카드만 댄 예약 차",1,720); CARD=1; Y(1,0,0,1,0); PA=1; Y(1,0,0,1,0);
    waiting("예약 시간 밖의 우선, 준비 안 됨"); CAR=1; PA=1; Y(1,0,0,4,1); PA=0; Y(3000,0,0,4,1); CAR=2; Y(1,1,200,2,1);
    waiting("예약을 켜지 않은 차는 60초"); ON=0; CAR=1; Y(1,0,0,4,0); PA=1; Y(600,0,0,4,1); Y(1,0,0,1,0);
    waiting("우선을 푼 정지는 건너뛰기가 아님"); CAR=1; PA=1; Y(1,0,0,4,1); PA=0; STOP=1; Y(5,0,0,1,0); STOP=0; CAR=2; Y(5,0,0,1,0); T=1380; Y(1,1,200,2,0);
    waiting("건너뛰기는 우선이 걸리면 지움"); STOP=1; Y(1,0,0,1,0); STOP=0; Y(1,0,0,1,0); PA=1; Y(1,1,200,2,1); PA=0; CAR=1; Y(1,0,0,4,0); CAR=2; Y(1,0,0,4,0); T=1380; Y(1,1,200,2,0);
    waiting("정지와 우선을 함께 누르면 정지"); STOP=PA=1; Y(1,0,0,1,0); STOP=0; Y(9,0,0,1,0); T=1380; Y(9,0,0,1,0);
    urgent("시각을 몰라도 우선"); T=-1; Y(9,1,200,2,1); ON=0; Y(9,1,200,2,1); ON=1; Y(9,1,200,2,1);
    waiting("시각을 모를 때 우선"); T=-1; Y(1,0,0,1,0); PA=1; Y(1,1,200,2,1);
    urgent("쉬는 중에 시작을 누르면 우선도 풀림"); LIM=100; LOAD=90; Y(1,0,0,4,1); SA=1; Y(1,0,0,4,0); SA=0; LOAD=0; Y(200,0,0,4,0);
    urgent("차를 뽑으면 풀림"); CAR=0; Y(1,0,0,0,0); CAR=2; PA=1; Y(9,0,0,1,0);
    urgent("고장 중에는 새로 걸리지 않음"); CARD=1; Y(1,0,0,1,0); CARD=0; Y(1,0,0,1,0); CARD=1; SA=1; Y(1,0,0,1,0); LEAK=1; PA=1; Y(1,0,0,1,0);
}

/* 우선일 때 언제나 성립해야 하는 것을 따로 만든 간단한 모형과 견준다. */
static void random_prio(void)
{
    ctrl_in_t in = { 0, 0, 0, 200, 0, 300, 0, 0, 0, 0, 200, 0 };
    ctrl_out_t o, p;
    long set = 0, moved = 0, split = 0, twice = 0, alone = 0, off_hours = 0, pushed = 0, low = 0;
    name = "무작위 우선"; srand(29); power_on(); memset(&p, 0, sizeof p);
    in.temp_a_dc = in.temp_b_dc = 250;
    for (long i = 0; i < 4000000; i++) {
        ctrl_in_t was = in;
        random_input(&in, 0);
        if (!chance(6)) { in.car_a = was.car_a; in.car_b = was.car_b; in.stop_btn_a = was.stop_btn_a; in.stop_btn_b = was.stop_btn_b; in.cable_a_da = was.cable_a_da; in.cable_b_da = was.cable_b_da;
                          in.home_limit_da = was.home_limit_da; in.home_load_da = was.home_load_da; }
        if (!chance(2000)) in.meas_a_da = in.meas_b_da = 0;
        for (int k = 0; k < 2; k++) {   /* 충전이 이어지도록 드물게만 멈추고, 멈춰 있으면 다시 건다 */
            int32_t *car = k ? &in.car_b : &in.car_a, *sb = k ? &in.start_btn_b : &in.start_btn_a;
            if (*car != 2 && chance(200)) *car = 2;
            *sb = !(k ? p.relay_b : p.relay_a) && chance((k ? p.lamp_b : p.lamp_a) == 4 ? 1500 : 100);
        }
        in.service_key = 1; in.reset_btn = chance(500);
        in.prio_btn_a = in.prio_btn_a ? !chance(5) : chance(700);
        in.prio_btn_b = in.prio_btn_b ? !chance(5) : chance(700);
        if (chance(300)) in.clock_min = (in.clock_min + 1) % 1440;
        if (chance(20000)) in.clock_min = rand() % 1500 - 30;
        if (chance(30000)) { in.sched_on_a = !in.sched_on_a; in.sched_start_a_min = rand() % 1440; in.sched_end_a_min = rand() % 1440; }
        if (chance(30000)) { in.sched_on_b = !in.sched_on_b; in.sched_start_b_min = rand() % 1440; in.sched_end_b_min = rand() % 1440; }
        if (chance(1500)) in.solar_spare_da = rand() % 350;
        if (chance(20000)) in.solar_on_a = !in.solar_on_a;
        if (chance(20000)) in.solar_on_b = !in.solar_on_b;
        if (chance(2000)) in.temp_a_dc = chance(8) ? 901 : rand() % 3 ? 250 : 700 + rand() % 200;
        if (chance(2000)) in.temp_b_dc = chance(8) ? 901 : rand() % 3 ? 250 : 700 + rand() % 200;
        owner_step(&in, &o); checks++;
        int car[2] = { in.car_a, in.car_b }, pr[2] = { o.prio_a, o.prio_b }, pp[2] = { p.prio_a, p.prio_b }, rl[2] = { o.relay_a, o.relay_b }, pl[2] = { p.relay_a, p.relay_b };
        int of[2] = { o.offer_a_da, o.offer_b_da }, po[2] = { p.offer_a_da, p.offer_b_da }, us[2] = { o.user_a, o.user_b }, nr[2] = { o.need_reset_a, o.need_reset_b };
        int cb[2] = { in.cable_a_da, in.cable_b_da }, hot[2] = { in.temp_a_dc >= 750, in.temp_b_dc >= 750 }, btn[2] = { in.prio_btn_a && !was.prio_btn_a, in.prio_btn_b && !was.prio_btn_b };
        int open[2] = { allowed(in.sched_on_a, in.sched_start_a_min, in.sched_end_a_min, in.clock_min), allowed(in.sched_on_b, in.sched_start_b_min, in.sched_end_b_min, in.clock_min) };
        int load_ok = in.home_load_da >= 0 && in.home_load_da <= 1000;
        int spare = (in.home_limit_da < 100 || in.home_limit_da > 1000 ? 200 : in.home_limit_da) - in.home_load_da;
        int ok = !(pr[0] && pr[1]);
        for (int k = 0; k < 2; k++) {
            int q = 1 - k, top = cb[k] < 320 ? cb[k] : 320;
            if (pr[k]) ok = ok && us[k] && (car[k] == 1 || car[k] == 2) && !nr[k] && (pp[k] || btn[k]);
            if (pr[k] && !pp[k]) { set++; moved += pp[q]; }
            if (rl[k] && !open[k]) { ok = ok && pr[k]; off_hours++; }
            if (rl[k] && pl[k]) ok = ok && of[k] <= po[k] + 1;
            if (rl[k]) ok = ok && of[k] <= cb[k];
            if (pr[k] && rl[k] && rl[q]) {
                split++;
                if (of[k] < top && !hot[k]) {
                    ok = ok && (of[k] >= 2 * of[q] || of[q] <= 60);
                    twice += of[k] >= 2 * of[q]; low += of[k] < 2 * of[q];
                }
                /* 옆 차가 받을 6A도 없으면 우선 차만 충전한다 */
                if (load_ok && !hot[k]) ok = ok && (spare >= 180 || spare - top >= 60);
            }
            if (pr[k] && rl[k] && !rl[q]) alone++;
            pushed += pr[k] && rl[k] && !rl[q] && pl[q];
        }
        if (rl[0] && rl[1] && !pr[0] && !pr[1] && !hot[0] && !hot[1]) ok = ok && (of[0] == of[1] || of[0] == po[0] + 1 || of[1] == po[1] + 1);
        if (load_ok) ok = ok && of[0] + of[1] <= (spare > 0 ? spare : 0);
        if (!ok) { printf("FAIL 무작위 우선 %ld: 여유 %d 케이블 %d/%d 출력 (%d,%d,%d)/(%d,%d,%d) 직전 %d,%d\n", i, spare, cb[0], cb[1], rl[0], of[0], pr[0], rl[1], of[1], pr[1], po[0], po[1]); fails++; return; }
        p = o;
    }
    printf("무작위 우선: 걺 %ld(옮김 %ld), 나눔 %ld(두 배 %ld, 올라가는 중 %ld), 혼자 %ld, 밀어냄 %ld, 예약 밖 %ld\n", set, moved, split, twice, low, alone, pushed, off_hours);
    if (set < 300 || moved < 50 || split < 10000 || twice < 5000 || alone < 5000 || pushed < 20 || off_hours < 5000) { printf("FAIL 무작위 우선: 덮은 범위 부족\n"); fails++; }
}

/* ---- 정전 뒤 이어서 하기 (R54~R61, T191~T211) ---- */
static void ostep(int line, int n, int relay, int offer, int lamp, int lock, int user, int fault, int need)
{
    for (int i = 0; i < n; i++) {
        ctrl_out_t o;
        step(&D, &o); last = o; checks++;
        if (o.relay_a != relay || o.offer_a_da != offer || o.lamp_a != lamp || o.lock_a != lock || o.user_a != user || o.fault_a != fault || o.need_reset_a != need) {
            printf("FAIL %s line %d cycle %d (B=%d): got (%d,%d,%d,%d,%d,%d,%d) want (%d,%d,%d,%d,%d,%d,%d)\n", name, line, i, on_b, (int)o.relay_a, (int)o.offer_a_da, (int)o.lamp_a, (int)o.lock_a,
                   (int)o.user_a, (int)o.fault_a, (int)o.need_reset_a, relay, offer, lamp, lock, user, fault, need);
            fails++; return;
        }
    }
}
#define O(...) ostep(__LINE__, __VA_ARGS__)
static void wstep(int line, int n, int ra, int oa, int la, int rb, int ob, int lb)
{
    for (int i = 0; i < n; i++) {
        ctrl_out_t o;
        step(&D, &o); last = o; checks++;
        if (o.relay_a != ra || o.offer_a_da != oa || o.lamp_a != la || o.relay_b != rb || o.offer_b_da != ob || o.lamp_b != lb) {
            printf("FAIL %s line %d cycle %d: got (%d,%d,%d)/(%d,%d,%d) want (%d,%d,%d)/(%d,%d,%d)\n", name, line, i, (int)o.relay_a, (int)o.offer_a_da, (int)o.lamp_a,
                   (int)o.relay_b, (int)o.offer_b_da, (int)o.lamp_b, ra, oa, la, rb, ob, lb);
            fails++; return;
        }
    }
}
#define W2(...) wstep(__LINE__, __VA_ARGS__)
static void obegin(const char *n, int on, int clock, int lamp, int user, int outage)
{
    kbegin(n, on, clock); D.temp_a_dc = D.temp_b_dc = 250;
    D.saved_ok = 1; D.outage_min = outage; D.saved_lamp_a = lamp; D.saved_user_a = user;
}
static void obegin2(const char *n, int clock, int outage)
{
    obegin(n, 0, clock, 2, 7, outage); D.car_b = 2; D.home_limit_da = 300; D.saved_lamp_b = 2; D.saved_user_b = 8;
}
static void outage_one(void)
{
    obegin("T191",0,0,2,7,120); O(3000,0,0,4,1,7,0,0); O(1,1,200,2,1,7,0,0);
    obegin("T193",1,180,2,7,120); O(2999,0,0,4,1,7,0,0); T=185; O(1,0,0,4,1,7,0,0); O(1,1,200,2,1,7,0,0); T=420; O(1,1,200,2,1,7,0,0); T=539; O(1,1,200,2,1,7,0,0); T=540; O(1,0,0,4,1,7,0,0); T=1380; O(1,1,200,2,1,7,0,0); T=420; O(1,0,0,4,1,7,0,0);
    obegin("T194",1,450,2,7,60); O(2999,0,0,4,1,7,0,0); T=455; O(1,0,0,4,1,7,0,0); O(1,1,200,2,1,7,0,0); T=479; O(1,1,200,2,1,7,0,0); T=480; O(1,0,0,4,1,7,0,0);
    obegin("T195",1,1410,1,7,60); O(3000,0,0,4,0,7,0,0); O(1,1,200,2,1,7,0,0); T=420; O(1,0,0,4,1,7,0,0);
    obegin("T196",1,130,1,7,10); O(7000,0,0,1,0,7,0,0); SA=1; O(1,0,0,1,0,7,0,0); SA=0; T=420; O(1,0,0,1,0,7,0,0); T=1380; O(1,1,200,2,1,7,0,0);
    obegin("T197",0,0,1,7,0); D.saved_fault_a=1; D.saved_need_reset_a=1; O(7001,0,0,1,0,7,1,1); D.reset_btn=1; O(1,0,0,1,0,7,0,0); D.reset_btn=0; O(7000,0,0,1,0,7,0,0); SA=1; O(1,1,200,2,1,7,0,0);
    obegin("T198",0,0,1,7,0); D.saved_fault_a=1; O(600,0,0,1,0,7,1,0); O(2400,0,0,4,0,7,0,0); O(1,1,200,2,1,7,0,0);
    obegin("T199",0,0,3,7,0); CAR=3; O(1,0,0,3,1,7,0,0); CAR=2; O(7000,0,0,4,1,7,0,0); CARD=7; O(1,0,0,1,0,0,0,0);
    obegin("T200",0,0,2,7,0); LIM=300; LOAD=250; O(7001,0,0,4,1,7,0,0); LOAD=100; O(100,0,0,4,1,7,0,0); O(1,1,200,2,1,7,0,0);
    obegin("T201",0,0,2,7,0); MODE=1; SUN=0; O(7001,0,0,4,1,7,0,0); SUN=200; O(600,0,0,4,1,7,0,0); O(1,1,200,2,1,7,0,0);
    obegin("T202",0,0,2,7,0); O(1000,0,0,4,1,7,0,0); SA=1; O(1,0,0,4,1,7,0,0); SA=0; O(1999,0,0,4,1,7,0,0); O(1,1,200,2,1,7,0,0);
    obegin("T203",0,0,2,7,0); O(1000,0,0,4,1,7,0,0); CARD=7; O(1,0,0,1,0,7,0,0); CARD=0; O(6000,0,0,1,0,7,0,0); O(1,0,0,1,0,0,0,0);
    obegin("T206",0,0,2,7,0); O(1000,0,0,4,1,7,0,0); CARD=7; O(1,0,0,1,0,7,0,0); CARD=0; SA=1; O(1,0,0,4,1,7,0,0); SA=0; O(1998,0,0,4,1,7,0,0); O(1,1,200,2,1,7,0,0);
    obegin("T207",0,0,2,7,0); STOP=1; O(100,0,0,4,1,7,0,0); O(1,0,0,1,0,0,0,0); STOP=0; O(3000,0,0,1,0,0,0,0);
    obegin("T204",0,0,2,7,0); CAR=1; O(5000,0,0,4,1,7,0,0); CAR=2; O(1,1,200,2,1,7,0,0);
    obegin("T205",0,0,2,7,0); CAR=0; O(1,0,0,0,0,0,0,0); CAR=2; O(7000,0,0,1,0,0,0,0);

    obegin("기록 없음",0,0,2,7,0); D.saved_ok=0; O(4000,0,0,1,0,0,0,0);
    obegin("기록 없는 고장",0,0,1,7,0); D.saved_ok=0; D.saved_fault_a=1; D.saved_need_reset_a=1; O(10,0,0,1,0,0,0,0);
    obegin("범위 밖 카드",0,0,2,51,0); O(4000,0,0,1,0,0,0,0);
    obegin("기다리던 차도 이어 감",0,0,4,7,0); O(3000,0,0,4,1,7,0,0); O(1,1,200,2,1,7,0,0);
    obegin("예약 없는 표시등 1",0,0,1,7,0); O(4000,0,0,1,0,0,0,0);
    obegin("리셋 대기, 고장 기록 0, 카드 없음",0,0,1,0,0); D.saved_need_reset_a=1; O(5000,0,0,1,0,0,1,1); D.temp_a_dc=901; O(1,0,0,1,0,0,2,1);
    obegin("리셋 대기, 차 없음",0,0,0,0,0); CAR=0; D.saved_fault_a=2; D.saved_need_reset_a=1; O(5000,0,0,0,0,0,2,1);
    obegin("되살린 고장의 횟수는 1",0,0,2,7,0); D.saved_fault_a=2; O(600,0,0,1,0,7,2,0); O(1,0,0,4,0,7,0,0); LEAK=1; O(1,0,0,1,0,7,1,0); LEAK=0; O(600,0,0,1,0,7,1,0); O(1,0,0,4,0,7,0,0); LEAK=1; O(1,0,0,1,0,7,1,1); LEAK=0; O(4000,0,0,1,0,7,1,1);
    obegin("되살린 고장의 원인이 남음",0,0,1,7,0); D.saved_fault_a=1; LEAK=1; O(4000,0,0,1,0,7,1,0); LEAK=0; O(600,0,0,1,0,7,1,0); O(1,1,200,2,1,7,0,0);
    obegin("보호 표시: 남의 정지는 듣지 않음",0,0,1,7,0); D.saved_fault_a=1; O(100,0,0,1,0,7,1,0); STOP=1; O(100,0,0,1,0,7,1,0); STOP=0; O(400,0,0,1,0,7,1,0); STOP=1; O(100,0,0,4,0,7,0,0); STOP=0; O(2300,0,0,4,0,7,0,0); O(1,1,200,2,1,7,0,0);
    obegin("기다리는 중 새 고장",0,0,2,7,0); O(100,0,0,4,1,7,0,0); LEAK=1; O(1,0,0,1,0,7,1,0); LEAK=0; O(600,0,0,1,0,7,1,0); O(2299,0,0,4,0,7,0,0); O(1,1,200,2,1,7,0,0);
    obegin("첫 주기에 새 고장",0,0,2,7,0); LEAK=1; O(1,0,0,1,0,7,1,0); LEAK=0; STOP=1; O(600,0,0,1,0,7,1,0); STOP=0; O(2399,0,0,4,0,7,0,0); O(1,1,200,2,1,7,0,0);
    obegin("다 차면 끝남",0,0,2,7,0); O(100,0,0,4,1,7,0,0); CAR=3; O(1,0,0,3,1,7,0,0); CAR=2; O(5000,0,0,4,1,7,0,0); SA=1; O(1,1,200,2,1,7,0,0);
    obegin("붙은 뒤에는 원래 규칙",0,0,2,7,0); O(3000,0,0,4,1,7,0,0); O(1,1,200,2,1,7,0,0); CARD=7; O(1,0,0,1,0,0,0,0);
    obegin("5분 뒤 여유를 기다리는 중 시작은 취소",0,0,2,7,0); LIM=100; LOAD=90; O(3100,0,0,4,1,7,0,0); SA=1; O(1,0,0,4,1,7,0,0); SA=0; LOAD=0; O(1000,0,0,4,1,7,0,0);
    obegin("5분 되는 주기의 시작",0,0,2,7,0); O(2999,0,0,4,1,7,0,0); SA=1; O(1,0,0,4,1,7,0,0); SA=0; O(1,1,200,2,1,7,0,0);
    obegin("켤 때부터 눌린 시작",0,0,2,7,0); SA=1; O(3000,0,0,4,1,7,0,0); O(1,1,200,2,1,7,0,0);
    obegin("다른 카드는 끝내지 못함",0,0,2,7,0); O(9,0,0,4,1,7,0,0); CARD=8; O(1,0,0,4,1,7,0,0); CARD=0; O(2990,0,0,4,1,7,0,0); O(1,1,200,2,1,7,0,0);

    obegin("카드와 시작을 함께",0,0,2,7,0); O(9,0,0,4,1,7,0,0); CARD=7; SA=1; O(1,0,0,4,1,7,0,0); CARD=0; SA=0; O(2990,0,0,4,1,7,0,0); O(1,1,200,2,1,7,0,0);
    obegin("5분 지나 되돌리면 바로",0,0,2,7,0); O(2900,0,0,4,1,7,0,0); CARD=7; O(1,0,0,1,0,7,0,0); CARD=0; O(1000,0,0,1,0,7,0,0); SA=1; O(1,1,200,2,1,7,0,0);
    obegin("카드 뒤 정지면 되돌리지 않음",0,0,2,7,0); O(100,0,0,4,1,7,0,0); CARD=7; O(1,0,0,1,0,7,0,0); CARD=0; STOP=1; O(1,0,0,1,0,7,0,0); STOP=0; O(10,0,0,1,0,7,0,0); SA=1; O(1,1,200,2,1,7,0,0);
    obegin("연장 시간에 되돌림",1,430,2,7,60); O(100,0,0,4,1,7,0,0); CARD=7; O(1,0,0,1,0,7,0,0); CARD=0; T=431; O(100,0,0,1,0,7,0,0); SA=1; O(1,0,0,4,1,7,0,0); SA=0; O(2798,0,0,4,1,7,0,0); O(1,1,200,2,1,7,0,0); T=479; O(1,1,200,2,1,7,0,0); T=480; O(1,0,0,4,1,7,0,0);
    obegin("연장 시간이 끝난 뒤에는 되돌리지 않음",1,430,2,7,60); O(100,0,0,4,1,7,0,0); CARD=7; O(1,0,0,1,0,7,0,0); CARD=0; T=480; O(9,0,0,1,0,7,0,0); SA=1; O(1,0,0,1,0,7,0,0); SA=0; O(4000,0,0,1,0,7,0,0); T=1380; O(1,1,200,2,1,7,0,0);
    obegin("예약 차에 카드만 대면 다음 예약에",1,180,2,7,60); O(100,0,0,4,1,7,0,0); CARD=7; O(1,0,0,1,0,7,0,0); CARD=0; O(6500,0,0,1,0,7,0,0); SA=1; O(1,0,0,1,0,7,0,0); SA=0; T=420; O(1,0,0,1,0,7,0,0); T=1380; O(1,1,200,2,1,7,0,0);
    obegin("보호 표시도 되돌림",0,0,2,7,0); D.saved_fault_a=1; O(700-100,0,0,1,0,7,1,0); O(1,0,0,4,0,7,0,0); CARD=7; O(1,0,0,1,0,7,0,0); CARD=0; SA=1; O(1,0,0,4,0,7,0,0); SA=0; STOP=1; O(9,0,0,4,0,7,0,0); STOP=0; O(2388,0,0,4,0,7,0,0); O(1,1,200,2,1,7,0,0);

    obegin("정전 때 예약 밖, 지금도 밖",1,720,1,7,60); O(4000,0,0,1,0,7,0,0); T=1380; O(1,1,200,2,1,7,0,0);
    obegin("5분 안에 예약 시작",1,1378,1,7,60); O(1200,0,0,1,0,7,0,0); T=1380; O(1800,0,0,4,0,7,0,0); O(1,1,200,2,1,7,0,0);
    obegin("예약 밖에 잠겨 있던 차",1,720,4,7,60); O(4000,0,0,4,1,7,0,0); T=1380; O(1,1,200,2,1,7,0,0);
    obegin("다음 날 예약으로 넘어감",1,1400,1,7,1430); O(3000,0,0,4,0,7,0,0); O(1,1,200,2,1,7,0,0); T=420; O(1,0,0,4,1,7,0,0);
    obegin("다 찼던 차, 같은 예약 시간",1,180,3,7,10); O(4000,0,0,4,1,7,0,0); T=420; O(1,0,0,4,1,7,0,0); T=1380; O(1,1,200,2,1,7,0,0);
    obegin("남은 예약이 5분 이하",1,430,2,7,14); O(600,0,0,4,1,7,0,0); T=434; O(600,0,0,4,1,7,0,0); T=435; O(4000,0,0,4,1,7,0,0);
    obegin("며칠 정전",1,720,2,7,2880+540); O(3000,0,0,4,1,7,0,0); O(1,1,200,2,1,7,0,0); T=959; O(1,1,200,2,1,7,0,0); T=960; O(1,0,0,4,1,7,0,0); T=1379; O(1,0,0,4,1,7,0,0); T=1380; O(1,1,200,2,1,7,0,0); T=419; O(1,1,200,2,1,7,0,0); T=420; O(1,0,0,4,1,7,0,0);
    obegin("시각 모름이면 미룸",1,-1,2,7,120); O(1200,0,0,4,1,7,0,0); T=182; O(1800,0,0,4,1,7,0,0); O(1,1,200,2,1,7,0,0); T=539; O(1,1,200,2,1,7,0,0); T=540; O(1,0,0,4,1,7,0,0);
    obegin("미루는 중 10분 뒤 시각이 돌아옴",1,-1,2,7,120); O(6000,0,0,4,1,7,0,0); T=190; O(1,1,200,2,1,7,0,0);
    obegin("미루는 중 카드와 시작",1,-1,2,7,120); O(9,0,0,4,1,7,0,0); CARD=7; O(1,0,0,1,0,7,0,0); CARD=0; SA=1; O(1,0,0,4,1,7,0,0); SA=0; O(100,0,0,4,1,7,0,0); T=180; O(2889,0,0,4,1,7,0,0); O(1,1,200,2,1,7,0,0);
    obegin("기다리는 중 시각이 이상해짐",1,430,2,7,60); O(100,0,0,4,1,7,0,0); T=-1; O(100,0,0,4,1,7,0,0); T=431; O(2800,0,0,4,1,7,0,0); O(1,1,200,2,1,7,0,0); T=2000; O(1,0,0,4,1,7,0,0); T=470; O(1,1,200,2,1,7,0,0); T=480; O(1,0,0,4,1,7,0,0);
    obegin("미루는 중 예약을 끔",1,-1,2,7,120); O(100,0,0,4,1,7,0,0); ON=0; O(2900,0,0,4,1,7,0,0); O(1,1,200,2,1,7,0,0);
    obegin("미루는 중 고장",1,-1,2,7,120); O(100,0,0,4,1,7,0,0); LEAK=1; O(1,0,0,1,0,7,1,0); LEAK=0; T=180; O(600,0,0,1,0,7,1,0); O(2299,0,0,4,0,7,0,0); O(1,1,200,2,1,7,0,0);
    obegin("우선은 예약과 시각에 상관없이",1,-1,2,7,120); D.saved_prio_a=1; O(3000,0,0,4,1,7,0,0); O(1,1,200,2,1,7,0,0); if (!last.prio_a) { printf("FAIL %s\n", name); fails++; }
    obegin("기다리는 중 우선",1,430,2,7,60); O(100,0,0,4,1,7,0,0); PA=1; O(2900,0,0,4,1,7,0,0); O(1,1,200,2,1,7,0,0); T=480; O(9,1,200,2,1,7,0,0);
    obegin("미루는 중 우선도 5분",1,-1,2,7,60); O(100,0,0,4,1,7,0,0); PA=1; O(2900,0,0,4,1,7,0,0); O(1,1,200,2,1,7,0,0);
    obegin("카드와 시작이면 우선도 되돌림",0,0,2,7,0); D.saved_prio_a=1; O(9,0,0,4,1,7,0,0); CARD=7; O(1,0,0,1,0,7,0,0); CARD=0; SA=1; O(1,0,0,4,1,7,0,0); SA=0; if (!last.prio_a) { printf("FAIL %s\n", name); fails++; }
    obegin("예약 시간 안에는 태양광과 상관없음",1,180,2,7,60); MODE=1; SUN=0; O(3000,0,0,4,1,7,0,0); O(1,1,200,2,1,7,0,0); T=479; O(1,1,200,2,1,7,0,0); T=480; O(1,0,0,4,1,7,0,0);
    obegin("정지를 도중에 떼면 풀리지 않음",0,0,2,7,0); STOP=1; O(50,0,0,4,1,7,0,0); STOP=0; O(1,0,0,4,1,7,0,0); STOP=1; O(2949,0,0,4,1,7,0,0); O(1,1,200,2,1,7,0,0);
    obegin("카드를 풀어도 리셋 대기는 남음",0,0,1,7,0); D.saved_fault_a=1; D.saved_need_reset_a=1; STOP=1; O(100,0,0,1,0,7,1,1); O(200,0,0,1,0,0,1,1);
    obegin("새 카드는 5분을 기다리지 않음",0,0,1,0,0); O(9,0,0,1,0,0,0,0); CARD=9; SA=1; O(1,1,200,2,1,9,0,0);
    /* 태양광 차의 24시간: 되살린 인증에는 적용하지 않는다 */
    obegin("24시간 없음",0,0,2,7,0); MODE=1; SUN=0; O(870000,0,0,4,1,7,0,0);
}
static void outage_two(void)
{
    obegin2("T192",0,0); W2(3000,0,0,4,0,0,4); W2(590,1,200,2,0,0,4); W2(10,1,150,2,0,0,4); W2(9,1,150,2,1,150,2);
    obegin2("T208",0,0); D.saved_prio_b=1; W2(3000,0,0,4,0,0,4); W2(600,0,0,4,1,200,2); W2(1,1,100,2,1,200,2);
    obegin2("T209",1410,10); D.sched_on_a=D.sched_on_b=1; D.sched_end_b_min=60; W2(3000,0,0,4,0,0,4); W2(590,0,0,4,1,200,2); W2(10,0,0,4,1,150,2); W2(1,1,150,2,1,150,2);
    obegin2("T210",180,10); D.sched_on_b=1; W2(3000,0,0,4,0,0,4); W2(590,0,0,4,1,200,2); W2(10,0,0,4,1,150,2); W2(1,1,150,2,1,150,2);
    obegin2("T211",330,90); D.sched_on_a=D.sched_on_b=1; D.sched_end_a_min=360; D.sched_end_b_min=300; W2(3000,0,0,4,0,0,4); W2(590,1,200,2,0,0,4); W2(10,1,150,2,0,0,4); W2(1,1,150,2,1,150,2);
    obegin2("먼저인 쪽이 준비 안 됨",0,0); D.car_a=1; W2(3000,0,0,4,0,0,4); W2(100,0,0,4,1,200,2); D.car_a=2; W2(490,0,0,4,1,200,2); W2(10,0,0,4,1,150,2); W2(1,1,150,2,1,150,2);
    obegin2("먼저 붙은 쪽이 끝나도 1분",0,0); W2(3000,0,0,4,0,0,4); W2(100,1,200,2,0,0,4); D.car_a=3; W2(500,0,0,3,0,0,4); W2(1,0,0,3,1,200,2);
    obegin2("합류 중에 끝나도 1분",0,0); W2(3000,0,0,4,0,0,4); W2(590,1,200,2,0,0,4); W2(5,1,150,2,0,0,4); D.car_a=3; W2(5,0,0,3,0,0,4); W2(1,0,0,3,1,200,2);
    obegin2("여유 12A 미만도 1분",0,0); D.home_limit_da=100; W2(3000,0,0,4,0,0,4); W2(590,1,100,2,0,0,4); W2(10,1,50,2,0,0,4); W2(1,1,50,2,1,50,2);
    obegin2("뒤 차의 시작 버튼",0,0); W2(3000,0,0,4,0,0,4); D.start_btn_b=1; W2(1,1,200,2,0,0,4); D.start_btn_b=0; W2(589,1,200,2,0,0,4); W2(10,1,150,2,0,0,4); W2(1,1,150,2,1,150,2);
    obegin2("뒤 차의 카드와 시작",0,0); W2(3000,0,0,4,0,0,4); W2(100,1,200,2,0,0,4); CARD=8; W2(1,1,200,2,0,0,1); CARD=0; D.start_btn_b=1; W2(1,1,200,2,0,0,4); D.start_btn_b=0; W2(488,1,200,2,0,0,4); W2(10,1,150,2,0,0,4); W2(1,1,150,2,1,150,2);
    obegin2("기록의 카드가 같으면 B는 없음",0,0); D.saved_user_b=7; W2(3000,0,0,4,0,0,1); W2(700,1,200,2,0,0,1);
    obegin2("기록의 우선이 둘 다 1이면 A",0,0); D.saved_prio_a=D.saved_prio_b=1; W2(3000,0,0,4,0,0,4); W2(9,1,200,2,0,0,4);
    obegin2("새로 온 B는 바로",0,0); D.saved_user_b=0; W2(9,0,0,4,0,0,1); CARD=9; D.start_btn_b=1; W2(1,0,0,4,1,200,2); CARD=0; D.start_btn_b=0; W2(2980,0,0,4,1,200,2); W2(10,0,0,4,1,150,2); W2(1,1,150,2,1,150,2);
    obegin2("우선 차가 밀어내는 것은 300초부터",0,0); D.home_limit_da=150; D.saved_user_b=0; D.saved_prio_a=1; W2(9,0,0,4,0,0,1); CARD=9; D.start_btn_b=1; W2(1,0,0,4,1,150,2); CARD=0; D.start_btn_b=0; W2(2990,0,0,4,1,150,2); W2(1,1,150,2,0,0,4);
    obegin2("태양광 차 둘, 한 대분",330,90); D.sched_on_a=D.sched_on_b=0; D.solar_on_a=D.solar_on_b=1; D.solar_spare_da=80; W2(3000,0,0,4,0,0,4); W2(1000,1,80,2,0,0,4);
}

/* 정전을 끼워 넣은 무작위 시험. 직전 출력을 기록으로 되돌려 넣고 안전 조건을 확인한다. */
static void random_outage(void)
{
    ctrl_in_t in = { 2, 0, 0, 200, 0, 300, 0, 2, 0, 0, 200, 0 };
    ctrl_out_t o, p;
    long cuts = 0, back[2] = { 0, 0 }, gap = 0, kept = 0, late = 0;
    int plain = 0;             /* 정전 뒤로 예약, 태양광, 우선이 없고 두 대분의 여유가 있었는지 */
    int t = 0, age = 0, on1 = -1, rec[2] = { 0, 0 }, len = 20000;
    name = "무작위 정전"; srand(31); memset(&p, 0, sizeof p); in.temp_a_dc = in.temp_b_dc = 250; ctrl_init();
    for (long i = 0; i < 6000000; i++, t++) {
        if (t == len) {             /* 정전 */
            ctrl_init(); t = 0; on1 = -1; cuts++; len = chance(3) ? 500 + rand() % 4000 : 5000 + rand() % 9000;
            in.saved_ok = !chance(10); in.outage_min = chance(4) ? rand() % 3000 : rand() % 300;
            in.saved_lamp_a = p.lamp_a; in.saved_user_a = p.user_a; in.saved_prio_a = p.prio_a; in.saved_fault_a = p.fault_a; in.saved_need_reset_a = p.need_reset_a;
            in.saved_lamp_b = p.lamp_b; in.saved_user_b = p.user_b; in.saved_prio_b = p.prio_b; in.saved_fault_b = p.fault_b; in.saved_need_reset_b = p.need_reset_b;
            in.clock_min = (in.clock_min + in.outage_min) % 1440;
            plain = 1; rec[0] = in.saved_ok && p.relay_a; rec[1] = in.saved_ok && p.relay_b;
        }
        if (++age % 600 == 0) in.clock_min = (in.clock_min + 1) % 1440;
        in.car_a = chance(20000) ? rand() % 4 : in.car_a != 2 && chance(500) ? 2 : in.car_a;
        in.car_b = chance(20000) ? rand() % 4 : in.car_b != 2 && chance(500) ? 2 : in.car_b;
        in.start_btn_a = chance(800); in.start_btn_b = chance(800); in.stop_btn_a = chance(9000); in.stop_btn_b = chance(9000);
        in.card_id = in.card_id ? 0 : chance(p.user_a && p.user_b ? 20000 : 300) ? 1 + rand() % 6 : 0;
        in.prio_btn_a = chance(20000); in.prio_btn_b = chance(20000); in.service_key = 1; in.reset_btn = chance(3000);
        in.leak_a = chance(12000); in.leak_b = chance(12000);
        if (chance(8000)) in.home_load_da = rand() % 300;
        if (chance(1000)) in.home_load_da = rand() % 150;
        if (chance(60000)) { in.sched_on_a = !in.sched_on_a; in.sched_start_a_min = rand() % 1440; in.sched_end_a_min = rand() % 1440; }
        if (chance(60000)) { in.sched_on_b = !in.sched_on_b; in.sched_start_b_min = rand() % 1440; in.sched_end_b_min = rand() % 1440; }
        if (chance(60000)) in.solar_on_a = !in.solar_on_a;
        if (chance(20000)) in.solar_spare_da = rand() % 300;
        ctrl_step(&in, &o); checks++;
        plain = plain && !in.sched_on_a && !in.sched_on_b && !in.solar_on_a && !o.prio_a && !o.prio_b && in.home_load_da <= 180;
        int rl[2] = { o.relay_a, o.relay_b }, pl[2] = { t ? p.relay_a : 0, t ? p.relay_b : 0 }, lk[2] = { o.lock_a, o.lock_b }, us[2] = { o.user_a, o.user_b };
        int fl[2] = { o.fault_a, o.fault_b }, nr[2] = { o.need_reset_a, o.need_reset_b }, of[2] = { o.offer_a_da, o.offer_b_da }, lm[2] = { o.lamp_a, o.lamp_b }, cr[2] = { in.car_a, in.car_b };
        int ok = of[0] + of[1] <= (300 - in.home_load_da > 0 ? 300 - in.home_load_da : 0) && !(o.prio_a && o.prio_b);
        for (int k = 0; k < 2; k++) {
            ok = ok && (!rl[k] || (lk[k] && lm[k] == 2 && of[k] >= 30)) && (rl[k] || !of[k]) && (!lk[k] || us[k]) && (!lk[k] || lm[k] == 2 || lm[k] == 4 || cr[k] == 3);
            ok = ok && (!fl[k] || (!rl[k] && !lk[k])) && (!nr[k] || fl[k]);
            if (t == 0 && in.saved_ok && (k ? in.saved_need_reset_b : in.saved_need_reset_a)) { ok = ok && nr[k]; kept++; }
            /* 충전하던 차는 카드를 다시 대거나 차가 바뀌거나 정지가 듣기 전에는 5분 안에 붙지 않는다 */
            if (rec[k] && (in.card_id || cr[k] != 2 || (k ? in.stop_btn_b : in.stop_btn_a) || (t >= 2990 && (k ? in.start_btn_b : in.start_btn_a)) || fl[k])) rec[k] = 0;
            if (rec[k] && rl[k] && !pl[k]) {
                ok = ok && t >= 3000; back[k]++;
                if (on1 >= 0 && !(k ? in.sched_on_b : in.sched_on_a)) {   /* 다음 예약으로 시작한 것은 이어서 하는 것이 아니다 */ ok = ok && t - on1 >= 600; gap++; }
                on1 = t; rec[k] = 0;
                if (plain) { ok = ok && t <= 3600; late++; }      /* 늦어도 6분 (R58, R59) */
            }
            if (rec[k] && plain) ok = ok && t < 3600;
        }
        if (!ok) { printf("FAIL 무작위 정전 %ld (t=%d): (%d,%d,%d,잠금 %d,카드 %d,고장 %d)/(%d,%d,%d,잠금 %d,카드 %d,고장 %d)\n", i, t, rl[0], of[0], lm[0], lk[0], us[0], fl[0], rl[1], of[1], lm[1], lk[1], us[1], fl[1]); fails++; return; }
        p = o;
    }
    printf("무작위 정전: %ld번, 이어 감 A %ld B %ld, 1분 간격 확인 %ld, 리셋 대기 유지 %ld, 6분 안 %ld\n", cuts, back[0], back[1], gap, kept, late);
    if (back[0] < 20 || back[1] < 20 || gap < 5 || kept < 1 || late < 5) { printf("FAIL 무작위 정전: 덮은 범위 부족\n"); fails++; }
}

/* ---- 정비 모드 (T212~T229). 열쇠와 카드는 적은 대로만 넣는다 ---- */
#define KEY D.service_key
#define TA D.test_btn_a
#define TB D.test_btn_b
#define CARB D.car_b
/* A와 B의 (offer, lamp, lock, test). relay는 offer가 있을 때만 1이다 */
static void zstep(int line, int n, int oa, int la, int ka, int ta, int ob, int lb, int kb, int tb)
{
    for (int i = 0; i < n; i++) {
        step(&D, &last); checks++;
        if (last.relay_a != (oa > 0) || last.offer_a_da != oa || last.lamp_a != la || last.lock_a != ka || last.test_on_a != ta
            || last.relay_b != (ob > 0) || last.offer_b_da != ob || last.lamp_b != lb || last.lock_b != kb || last.test_on_b != tb
            || last.service_on != (KEY == 1)) {
            printf("FAIL %s%s line %d cycle %d: got (%d,%d,%d,%d,%d)/(%d,%d,%d,%d,%d) want (%d,%d,%d,%d)/(%d,%d,%d,%d)\n", name, on_b ? " [바꿈]" : "", line, i,
                   (int)last.relay_a, (int)last.offer_a_da, (int)last.lamp_a, (int)last.lock_a, (int)last.test_on_a,
                   (int)last.relay_b, (int)last.offer_b_da, (int)last.lamp_b, (int)last.lock_b, (int)last.test_on_b, oa, la, ka, ta, ob, lb, kb, tb);
            fails++; return;
        }
    }
}
#define Z(...) zstep(__LINE__, __VA_ARGS__)
#define ZA(n, o, l, k, t) Z(n, o, l, k, t, 0, 0, 0, 0)
#define TESTA(...) TA = 1; Z(1, __VA_ARGS__); TA = 0
static void zbegin(const char *n, int limit, int ld, int car)
{
    kbegin(n, 0, 720); KEY = 1; LIM = limit; LOAD = ld; CAR = car; TEMP = D.temp_b_dc = 250; ZA(1, 0, car == 2 ? 1 : car, 0, 0);
}
/* A는 비어 있고 B는 카드 8로 충전 중. 케이블 200 */
static void zguest(const char *n, int limit, int ld)
{
    const int o = limit - ld < 200 ? limit - ld : 200;
    zbegin(n, limit, ld, 0); CARB = 2; Z(1,0,0,0,0,0,1,0,0); CARD = 8; SB = 1; Z(1,0,0,0,0,o,2,1,0); CARD = SB = 0; Z(40,0,0,0,0,o,2,1,0);
}
/* B는 예약 23:00~07:00을 기다린다. 시각 1379 */
static void zsched(const char *n, int limit, int ld)
{
    zbegin(n, limit, ld, 0); CARB = 2; D.sched_on_b = 1; T = 1379; CARD = 8; SB = 1; Z(1,0,0,0,0,0,1,0,0); CARD = SB = 0; Z(5,0,0,0,0,0,1,0,0);
}

static void service_examples(void)
{
    zbegin("T212",1000,0,0); TA=1; ZA(1,60,0,0,1); TA=0; ZA(1199,60,0,0,1); ZA(5,0,0,0,0);
    zbegin("T213",1000,0,0); KEY=0; ZA(1,0,0,0,0); TA=1; ZA(1,0,0,0,0); KEY=1; ZA(1,0,0,0,0); TA=0; ZA(1,0,0,0,0); TA=1; ZA(1,60,0,0,1); TA=0; KEY=0; ZA(1,0,0,0,0); KEY=1; ZA(5,0,0,0,0);
    zbegin("T214",1000,0,0); TA=1; ZA(1,60,0,0,1); TA=0; STOP=1; ZA(1,0,0,0,0); TA=1; ZA(1,0,0,0,0); TA=0; STOP=0; ZA(1,0,0,0,0); TA=1; ZA(1,60,0,0,1);
    zbegin("T215",1000,0,0); TA=1; ZA(1,60,0,0,1); TA=0; LEAK=1; ZA(1,0,0,0,0); LEAK=0; ZA(599,0,0,0,0); TA=1; ZA(1,0,0,0,0); TA=0; ZA(1,0,0,0,0); TA=1; ZA(1,60,0,0,1);
    zbegin("T216",300,240,0); TA=1; ZA(1,60,0,0,1); TA=0; LOAD=241; ZA(1,0,0,0,0); LOAD=240; ZA(1,0,0,0,0); LOAD=241; TA=1; ZA(1,0,0,0,0); TA=0; LOAD=240; ZA(5,0,0,0,0);
    zguest("T217",300,100); TA=1; Z(1,60,0,0,1,140,2,1,0); TA=0; Z(1199,60,0,0,1,140,2,1,0); for (int a=141; a<=200; a++) Z(1,0,0,0,0,a,2,1,0); Z(5,0,0,0,0,200,2,1,0);
    zguest("T218",300,180); TA=1; Z(1,60,0,0,1,60,2,1,0); TA=0; LOAD=181; Z(1199,60,0,0,1,0,4,1,0); Z(1,0,0,0,0,119,2,1,0); TA=1; Z(1,60,0,0,1,0,4,1,0);
    zbegin("T219",300,200,0); CARB=2; TA=1; Z(1,60,0,0,1,0,1,0,0); TA=0; CARD=8; SB=1; Z(1,60,0,0,1,0,4,0,0); CARD=SB=0; Z(1198,60,0,0,1,0,4,0,0); Z(1,0,0,0,0,100,2,1,0);
    zbegin("T220",1000,0,2); ON=1; T=1379; CARD=7; ZA(1,0,1,0,0); CARD=0; TA=1; ZA(1,60,2,1,1); TA=0; ZA(599,60,2,1,1); T=1380; ZA(600,60,2,1,1); ZA(1,0,4,0,0); ZA(5,200,2,1,0);
    zguest("T221",150,0); PB=1; Z(1,0,0,0,0,150,2,1,0); PB=0; TA=1; Z(1,60,0,0,1,90,2,1,0); TA=0; LIM=119; Z(5,60,0,0,1,0,4,1,0); checks++; if (!last.prio_b) { printf("FAIL T221 우선이 풀림\n"); fails++; }
    if (!on_b) {    /* 함께 시작하면 A가 남으므로 두 쪽을 바꿀 수 없다 */
    zbegin("T222",300,180,0); TA=TB=1; Z(1,60,0,0,1,60,0,0,1); TA=TB=0; LOAD=181; Z(5,60,0,0,1,0,0,0,0); LOAD=241; Z(1,0,0,0,0,0,0,0,0);
    }
    zbegin("T223",1000,0,2); for (int i=0;i<2;i++) { LEAK=1; F(1,0,0,1,0,1,0); LEAK=0; F(600,0,0,1,0,1,0); F(1,0,0,1,0,0,0); } LEAK=1; F(1,0,0,1,0,1,1); LEAK=0; KEY=0; F(1,0,0,1,0,1,1); RST=1; F(1,0,0,1,0,1,1); KEY=1; F(1,0,0,1,0,1,1); RST=0; F(1,0,0,1,0,1,1); RST=1; F(1,0,0,1,0,0,0);
    zbegin("T224",1000,0,2); ON=1; CARD=7; SA=1; ZA(1,0,1,0,0); CARD=SA=0; TA=1; ZA(1,0,1,0,0); TA=0; ZA(5,0,1,0,0); CAR=0; ZA(1,0,0,0,0); TA=1; ZA(1,60,0,0,1);
    zbegin("T225",1000,0,3); TA=1; ZA(1,60,3,1,1); TA=0; CAR=0; ZA(1,60,0,0,1); CAR=1; ZA(1,60,2,1,1); CAR=2; ZA(1,60,2,1,1); CAR=7; ZA(1,60,0,0,1);
    zbegin("T226",300,200,2); TA=1; ZA(1,60,2,1,1); TA=0; D.meas_a_da=200; ZA(1199,60,2,1,1); ZA(1,0,1,0,0);
    zsched("T227",300,200); T=1380; TA=1; Z(1,60,0,0,1,0,4,0,0); TA=0; Z(1199,60,0,0,1,0,4,0,0); Z(1,0,0,0,0,100,2,1,0); TA=1; Z(1,60,0,0,1,0,4,1,0);
    kbegin("T228",0,720); KEY=1; LIM=300; LOAD=200; CAR=0; CARB=2; TEMP=D.temp_b_dc=250; D.saved_ok=1; D.saved_lamp_b=2; D.saved_user_b=8; Z(2990,0,0,0,0,0,4,1,0); TA=1; Z(1,60,0,0,1,0,4,1,0); TA=0; Z(1199,60,0,0,1,0,4,1,0); Z(1,0,0,0,0,100,2,1,0);
    zsched("T229",300,250); T=1380; Z(5950,0,0,0,0,0,4,0,0); LOAD=200; TA=1; Z(1,60,0,0,1,0,4,0,0); TA=0; Z(1199,60,0,0,1,0,4,0,0); Z(1,0,0,0,0,100,2,1,0);
}

static void service_extras(void)
{
    zbegin("다시 눌러도 2분 그대로",1000,0,0); TA=1; ZA(1,60,0,0,1); TA=0; ZA(600,60,0,0,1); TA=1; ZA(1,60,0,0,1); TA=0; ZA(598,60,0,0,1); ZA(1,0,0,0,0);
    zbegin("끝나는 주기에 새로 누름",1000,0,0); TA=1; ZA(1,60,0,0,1); TA=0; ZA(1199,60,0,0,1); TA=1; ZA(1,60,0,0,1); TA=0; ZA(1199,60,0,0,1); ZA(1,0,0,0,0);
    zbegin("누르고 켠 시험 버튼",1000,0,0); power_on(); TA=1; ZA(5,0,0,0,0); TA=0; ZA(1,0,0,0,0); TA=1; ZA(1,60,0,0,1);
    zbegin("시험 중 정전",1000,0,0); TA=1; ZA(5,60,0,0,1); TA=0; power_on(); ZA(5,0,0,0,0);
    zbegin("열쇠 2는 아님",1000,0,0); KEY=2; TA=1; ZA(5,0,0,0,0);
    zbegin("예약 밖, 인증 없는 차",1000,0,2); ON=1; ZA(1,0,1,0,0); TA=1; ZA(1,60,2,1,1);
    zbegin("80도 넘음, 케이블 60, 해 없음",1000,0,2); TEMP=850; D.cable_a_da=60; MODE=1; TA=1; ZA(1,60,2,1,1); TA=0; TEMP=900; ZA(1,60,2,1,1); TEMP=901; ZA(1,0,1,0,0);
    zbegin("센서 이상 60초",300,100,0); TA=1; ZA(1,60,0,0,1); TA=0; LOAD=-1; ZA(600,60,0,0,1); ZA(1,0,0,0,0); TA=1; ZA(1,0,0,0,0);
    zbegin("센서 이상 중에 시작",300,100,0); LOAD=1001; ZA(10,0,0,0,0); TA=1; ZA(1,60,0,0,1); TA=0; ZA(589,60,0,0,1); ZA(1,0,0,0,0);
    zbegin("먼저 시작한 B가 남음",300,180,0); TB=1; Z(1,0,0,0,0,60,0,0,1); TB=0; TA=1; Z(1,60,0,0,1,60,0,0,1); TA=0; LOAD=181; Z(1198,0,0,0,0,60,0,0,1); Z(1,0,0,0,0,0,0,0,0);
    zbegin("둘째 시험은 12A부터",300,181,0); TB=1; Z(1,0,0,0,0,60,0,0,1); TB=0; TA=1; Z(1,0,0,0,0,60,0,0,1); TA=0; LOAD=180; Z(1,0,0,0,0,60,0,0,1); TA=1; Z(1,60,0,0,1,60,0,0,1);
    zbegin("옆의 정지와 고장",1000,0,0); TA=1; Z(1,60,0,0,1,0,0,0,0); TA=0; D.stop_btn_b=1; Z(5,60,0,0,1,0,0,0,0); D.leak_b=1; Z(5,60,0,0,1,0,0,0,0);
    /* 시험하는 동안 건 충전 */
    zbegin("시험 중에 건 충전",1000,0,2); TA=1; ZA(1,60,2,1,1); TA=0; CARD=7; SA=1; ZA(1,60,2,1,1); CARD=SA=0; ZA(1198,60,2,1,1); ZA(1,0,4,0,0); ZA(5,200,2,1,0);
    zbegin("시험을 끝낸 정지는 요청을 지우지 않음",1000,0,2); TA=1; ZA(1,60,2,1,1); TA=0; CARD=7; SA=1; ZA(1,60,2,1,1); CARD=SA=0; STOP=1; ZA(1,0,4,0,0); ZA(5,200,2,1,0); STOP=0; ZA(5,200,2,1,0);
    zbegin("떼었다 다시 누른 정지는 들음",1000,0,2); TA=1; ZA(1,60,2,1,1); TA=0; CAR=1; CARD=7; SA=1; ZA(1,60,2,1,1); CARD=SA=0; STOP=1; ZA(9,0,4,0,0); STOP=0; ZA(1,0,4,0,0); STOP=1; ZA(1,0,1,0,0); STOP=0; CAR=2; ZA(5,0,1,0,0);
    zbegin("60초는 시험이 끝난 뒤부터",1000,0,1); TA=1; ZA(1,60,2,1,1); TA=0; CARD=7; SA=1; ZA(1,60,2,1,1); CARD=SA=0; ZA(1198,60,2,1,1); ZA(600,0,4,0,0); ZA(1,0,1,0,0);
    zbegin("시험을 끝낸 정지로 예약을 건너뛰지 않음",1000,0,2); ON=1; T=720; CARD=7; ZA(1,0,1,0,0); CARD=0; TA=1; ZA(1,60,2,1,1); TA=0; SA=1; ZA(1,60,2,1,1); SA=0; STOP=1; ZA(3,0,1,0,0); STOP=0; ZA(3,0,1,0,0); T=1380; ZA(1,200,2,1,0);
    /* 손님 카드로 잠긴 채 끝난 커넥터 */
#define FULL(n) zbegin(n,1000,0,2); CARD=7; SA=1; ZA(1,200,2,1,0); CARD=SA=0; ZA(40,200,2,1,0); CAR=1; ZA(1,0,4,1,0); CAR=2; ZA(1,0,4,1,0)
    FULL("잠긴 차를 시험하고 정지"); TA=1; ZA(1,60,2,1,1); TA=0; STOP=1; ZA(5,0,4,1,0); STOP=0; ZA(5,0,4,1,0);
    FULL("시험 중에 댄 주인 카드"); TA=1; ZA(1,60,2,1,1); TA=0; CARD=7; ZA(1,60,2,1,1); CARD=0; ZA(1198,60,2,1,1); ZA(1,0,1,0,0);
    FULL("시험 중 고장은 잠금을 모두 풂"); TA=1; ZA(1,60,2,1,1); TA=0; LEAK=1; ZA(1,0,1,0,0); LEAK=0; ZA(700,0,1,0,0);
    FULL("충전 중인 커넥터는 시험 안 함"); SA=1; ZA(1,200,2,1,0); SA=0; TA=1; ZA(1,200,2,1,0); TA=0; ZA(300,200,2,1,0); TA=1; CAR=1; ZA(1,0,4,1,0);
    /* 옆의 손님 차 */
    zguest("따라 줄이지 않는 옆 차",300,100); D.meas_b_da=200; TA=1; Z(1,60,0,0,1,140,2,1,0); TA=0; Z(51,60,0,0,1,140,2,1,0); Z(1,60,0,0,1,0,4,1,0);
    zguest("시험으로 쉰 것은 세지 않음",300,200); for (int i=0;i<4;i++) { TA=1; Z(1,60,0,0,1,0,4,1,0); TA=0; Z(1199,60,0,0,1,0,4,1,0); Z(5,0,0,0,0,100,2,1,0); } LOAD=250; Z(1,0,0,0,0,0,4,1,0); LOAD=200; Z(100,0,0,0,0,0,4,1,0); Z(1,0,0,0,0,100,2,1,0);
    zguest("집 여유도 모자랐으면 10초",300,200); TA=1; Z(1,60,0,0,1,0,4,1,0); TA=0; LOAD=250; Z(1,0,0,0,0,0,4,1,0); LOAD=200; Z(100,0,0,0,0,0,4,1,0); Z(1,0,0,0,0,100,2,1,0);
    zguest("시험 중에 채운 10초",300,200); LOAD=250; Z(1,0,0,0,0,0,4,1,0); LOAD=200; TA=1; Z(1,60,0,0,1,0,4,1,0); TA=0; Z(1199,60,0,0,1,0,4,1,0); Z(1,0,0,0,0,100,2,1,0);
    zguest("시험 중 여유가 늘면 바로 이어 감",300,200); TA=1; Z(1,60,0,0,1,0,4,1,0); TA=0; LOAD=150; Z(5,60,0,0,1,90,2,1,0);
    zguest("쉬는 중의 시작은 취소",300,200); TA=1; Z(1,60,0,0,1,0,4,1,0); TA=0; SB=1; Z(1,60,0,0,1,0,4,1,0); SB=0; Z(1198,60,0,0,1,0,4,1,0); Z(100,0,0,0,0,0,4,1,0);
    zguest("태양광 옆 차",300,100); D.solar_on_b=1; SUN=80; Z(1,0,0,0,0,80,2,1,0); TA=1; Z(1,60,0,0,1,80,2,1,0); TA=0; LOAD=180; Z(1,60,0,0,1,60,2,1,0); LOAD=100; for (int a=61;a<=80;a++) Z(1,60,0,0,1,a,2,1,0); SUN=50; Z(5,60,0,0,1,60,2,1,0);
    zbegin("시험 중 옆 차는 1초 없이",300,100,2); CARB=2; TA=1; Z(1,60,2,1,1,0,1,0,0); TA=0; CARD=7; SA=1; Z(1,60,2,1,1,0,1,0,0); CARD=SA=0; Z(5,60,2,1,1,0,1,0,0); CARD=8; SB=1; Z(1,60,2,1,1,140,2,1,0); CARD=SB=0; Z(1192,60,2,1,1,140,2,1,0); Z(1,0,4,0,0,141,2,1,0); Z(10,0,4,0,0,100,2,1,0); Z(1,100,2,1,0,100,2,1,0);
}

/* 시험의 시작과 끝을 따로 셈한 것과 견주고, 한도와 출력의 약속, 옆 차가 이어지는지를 본다. */
static void random_service(void)
{
    ctrl_in_t in;
    ctrl_out_t o, p;
    int age[2] = { -1, -1 }, pt[2] = { 1, 1 }, bad = 700, share = 0;
    long began = 0, full = 0, kept = 0, back = 0, must = 0;
    name = "무작위 시험"; srand(41); memset(&in, 0, sizeof in); memset(&p, 0, sizeof p); ctrl_init();
    in.cable_a_da = in.cable_b_da = 200; in.home_limit_da = 300; in.temp_a_dc = in.temp_b_dc = 250; in.service_key = 1; in.clock_min = 700;
    in.sched_start_a_min = 720; in.sched_end_a_min = 60; in.sched_start_b_min = 730; in.sched_end_b_min = 70; in.solar_spare_da = 150;
    for (long i = 0; i < 4000000; i++) {
        int32_t *car[2] = { &in.car_a, &in.car_b }, *sb[2] = { &in.start_btn_a, &in.start_btn_b }, *st[2] = { &in.stop_btn_a, &in.stop_btn_b };
        int32_t *tb[2] = { &in.test_btn_a, &in.test_btn_b }, *lk[2] = { &in.leak_a, &in.leak_b };
        int was[2] = { in.car_a, in.car_b }, quiet = 1, prl[2] = { p.relay_a, p.relay_b }, pts[2] = { p.test_on_a, p.test_on_b }, pus[2] = { p.user_a, p.user_b };
        for (int k = 0; k < 2; k++) {
            if (*car[k] == 0 ? chance(2500) : chance(6000)) *car[k] = rand() % 4;
            if ((*car[k] == 1 || *car[k] == 3) && chance(400)) *car[k] = 2;
            *sb[k] = chance(300); *st[k] = *st[k] ? !chance(10) : chance(3000); *tb[k] = *tb[k] ? !chance(3) : chance(700); *lk[k] = chance(15000);
        }
        in.card_id = in.card_id ? 0 : chance(p.user_a && p.user_b ? 5000 : 200) ? 1 + rand() % 5 : 0;
        in.prio_btn_a = chance(5000); in.prio_btn_b = chance(5000); in.reset_btn = chance(500);
        in.service_key = in.service_key ? !chance(9000) : chance(300);
        if (chance(1500)) in.home_load_da = chance(8) ? -1 : rand() % 280;
        if (in.home_load_da < 0 && chance(500)) in.home_load_da = 100;
        if (i % 600 == 0) in.clock_min = (in.clock_min + 1) % 1440;
        if (chance(20000)) in.sched_on_a = !in.sched_on_a;
        if (chance(20000)) in.sched_on_b = !in.sched_on_b;
        if (chance(20000)) in.solar_on_b = !in.solar_on_b;
        if (chance(3000)) in.solar_spare_da = rand() % 300;
        ctrl_step(&in, &o); checks++;
        if (in.home_load_da >= 0) { share = 300 - in.home_load_da; bad = 0; } else bad++;
        int known = bad <= 600, fl[2] = { o.fault_a, o.fault_b }, ts[2] = { o.test_on_a, o.test_on_b }, rl[2] = { o.relay_a, o.relay_b };
        int of[2] = { o.offer_a_da, o.offer_b_da }, lo[2] = { o.lock_a, o.lock_b }, lm[2] = { o.lamp_a, o.lamp_b }, us[2] = { o.user_a, o.user_b };
        int ok = o.service_on == in.service_key, on[2], sum = of[0] + of[1];
        /* 끝: 따로 셈한 모형 */
        for (int k = 0; k < 2; k++) {
            on[k] = age[k] >= 0 && ++age[k] < 1200 && !*st[k] && !fl[k] && in.service_key && known;
            if (age[k] == 1200) full++;
        }
        if (on[0] && on[1] && share < 120) on[age[0] < age[1] ? 0 : 1] = 0;
        for (int k = 0; k < 2; k++) if (share < 60) on[k] = 0;
        /* 시작 */
        for (int k = 0; k < 2; k++) {
            int press = *tb[k] && !pt[k];
            pt[k] = *tb[k];
            if (on[k]) { ok = ok && ts[k]; continue; }
            age[k] = -1;
            int may = press && in.service_key && !*st[k] && !fl[k] && known && share >= (on[1 - k] ? 120 : 60);
            if (ts[k]) { ok = ok && may; }
            /* 차가 없거나 인증이 없는 커넥터는 반드시 나간다 */
            if (may && (!prl[k] || pts[k]) && (*car[k] == 0 || (!us[k] && !pus[k]))) { ok = ok && ts[k]; must++; }
            if (ts[k]) { on[k] = 1; age[k] = 0; began++; }
        }
        if (known) ok = ok && sum <= (share > 0 ? share : 0); else ok = ok && sum == 0;
        for (int k = 0; k < 2; k++) {
            int j = 1 - k;
            if (ts[k]) ok = ok && rl[k] && of[k] == 60 && lo[k] == (*car[k] != 0) && lm[k] == (*car[k] == 0 ? 0 : *car[k] == 3 ? 3 : 2);
            else ok = ok && rl[k] == (of[k] > 0) && (!rl[k] || (lo[k] && us[k] && lm[k] == 2 && *car[k] == 2)) && (!lo[k] || us[k]);
            if (fl[k]) ok = ok && !rl[k] && !lo[k];
            quiet = !in.card_id && !fl[k] && *car[k] == 2 && was[k] == 2 && !*sb[k] && !in.prio_btn_a && !in.prio_btn_b && in.home_load_da >= 0;
            /* 옆에서 시험이 시작돼도 12A 이상이면 충전 중인 손님 차는 이어진다 (태양광과 예약은 끈 때) */
            if (quiet && ts[j] && !pts[j] && prl[k] && !pts[k] && share >= 120 && !in.solar_on_b && !in.sched_on_a && !in.sched_on_b) { ok = ok && rl[k] && !ts[k]; kept++; }
            if (!ts[j] && pts[j] && !prl[k] && rl[k] && !ts[k]) back++;
        }
        if (!ok) {
            printf("FAIL 무작위 시험 %ld: 몫 %d 차 %d/%d (%d,%d,%d,잠금 %d,시험 %d)/(%d,%d,%d,잠금 %d,시험 %d) 직전 시험 %d/%d\n", i, share, (int)in.car_a, (int)in.car_b,
                   rl[0], of[0], lm[0], lo[0], ts[0], rl[1], of[1], lm[1], lo[1], ts[1], pts[0], pts[1]);
            fails++; return;
        }
        p = o;
    }
    printf("무작위 시험: 시작 %ld(꼭 나가야 함 %ld), 2분 채움 %ld, 옆 차 이어짐 %ld, 끝나자 붙음 %ld\n", began, must, full, kept, back);
    if (began < 200 || must < 100 || full < 50 || kept < 20 || back < 10) { printf("FAIL 무작위 시험: 덮은 범위 부족\n"); fails++; }
}

/* 인자 없이 부르면 전부, 1~12를 주면 그 부분만 돌린다. 부분끼리는 독립이라 동시에 돌려도 된다. */
int main(int argc, char **argv)
{
    const int part = argc > 1 ? atoi(argv[1]) : 0;

    for (on_b = 0; on_b < 2; on_b++) {
        if (part == 0 || part == on_b + 1) {
            cards(); examples(); extras(); examples2(); extras2(); invariants(); pairs(); reports3(); sched(); faults(); solar_one(); solar_clock(); prio_one(); prio_two(); outage_one();
        }
    }
    on_b = 0;
    if (part == 0 || part == 12) {
        own_key = 1;
        for (on_b = 0; on_b < 2; on_b++) {
            service_extras();
            service_examples();
        }
        on_b = own_key = 0;
        random_service();
    }
    if (part == 0 || part == 3) { card_pairs(); turns(); report3_1(); sched_turns(); symmetry(); fault_turns(); solar_two(); prio_turns(); outage_two(); }
    if (part == 0 || part == 4) random_pairs();
    if (part == 0 || part == 5) random_sched();
    if (part == 0 || part == 6) random_cards();
    if (part == 0 || part == 7) random_faults();
    if (part == 0 || part == 8) random_solar();
    if (part == 0 || part == 9) solar_day();
    if (part == 0 || part == 10) random_prio();
    if (part == 0 || part == 11) random_outage();
    printf("%d checks, %d failures\n", checks, fails);
    return fails != 0 || checks == 0;
}

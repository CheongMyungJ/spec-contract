/* 실행: python3 tests/run.py
 * 내부 상태의 계약도 확인하려고 controller.c를 직접 포함한다.
 * contracts.h는 tests/gen_contracts.py가 문서의 계약표에서 만든다. */
#include "../controller.c"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int fails;
static const char *name = "";
#define CHECK(c) do { if (!(c)) { if (fails++ < 20) \
    printf("FAIL %s:%d %s\n", name, __LINE__, #c); } } while (0)
#define CONTRACT(id, c) do { if (!(c)) { if (fails++ < 20) \
    printf("FAIL %s: 계약 %s\n", name, id); } } while (0)
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#include "contracts.h"

/* ---- 한 주기를 돌리고 모든 계약을 대조 ---- */
static ctrl_in_t last_in;
static bool has_last;
static ctrl_out_t step_in(ctrl_in_t i)
{
    const state_t p = s;
    ctrl_out_t r;
    ctrl_step(&i, &r);
    contracts(p, has_last ? last_in : i, i, r);
    /* relay, offer, lamp 출력은 계약 CHG-146~148이 대조한다 */
    CHECK(r.test_on_a == s.c[0].test_on && r.test_on_b == s.c[1].test_on && r.service_on == i.service_key);
    CHECK(r.lock_a == s.c[0].lock && r.user_a == s.c[0].user && r.lock_b == s.c[1].lock && r.user_b == s.c[1].user);
    CHECK(r.card_msg == s.card_msg);
    CHECK(r.prio_a == s.c[0].prio && r.prio_b == s.c[1].prio);
    for (int k = 0; k < 2; k++) { /* test_situations.py가 있을 수 없다고 보는 상태 */
        const conn_state_t *c = &s.c[k];
        CHECK(!(c->skip && !c->was_open && (c->relay || c->pending || c->paused || c->join_left_ms > 0)));
    }
    CHECK(r.fault_a == s.c[0].fault && r.need_reset_a == s.c[0].need_reset && r.fault_b == s.c[1].fault && r.need_reset_b == s.c[1].need_reset);
    last_in = i;
    has_last = true;
    return r;
}
static void reset(void) { ctrl_init(); has_last = false; }

/* ---- 한 대만 쓰는 시나리오: side 커넥터에서 하고 상대에는 차가 없다 ---- */
static int side;
static int cable, meas, limit, load;
static int sched, from, until, now; /* side 커넥터의 예약과 현재 시각 */
static int card; /* 지금 대고 있는 카드 */
static int leak, temp, rst, key; /* side 커넥터의 누설과 온도, 리셋 버튼, 정비 열쇠 */
static int solar, spare; /* side 커넥터의 태양광 모드와 남는 태양광 */
static struct { int32_t relay_a, offer_a_da, lamp_a, lock, user, msg, fault, need; } o; /* side 커넥터의 출력 */
static void step(int car, int start, int stop)
{
    ctrl_in_t i = { .home_limit_da = limit, .home_load_da = load, .cable_a_da = 320, .cable_b_da = 320, .clock_min = now, .card_id = card, .reset_btn = rst, .service_key = key, .solar_spare_da = spare };
    if (side == 0) {
        i.sched_on_a = sched; i.sched_start_a_min = from; i.sched_end_a_min = until;
        i.car_a = car; i.start_btn_a = start; i.stop_btn_a = stop; i.cable_a_da = cable; i.meas_a_da = meas;
        i.leak_a = leak; i.temp_a_dc = temp; i.solar_on_a = solar;
    } else {
        i.sched_on_b = sched; i.sched_start_b_min = from; i.sched_end_b_min = until;
        i.car_b = car; i.start_btn_b = start; i.stop_btn_b = stop; i.cable_b_da = cable; i.meas_b_da = meas;
        i.leak_b = leak; i.temp_b_dc = temp; i.solar_on_b = solar;
    }
    ctrl_out_t r = step_in(i);
    o.msg = r.card_msg;
    if (side == 0) {
        o.relay_a = r.relay_a; o.offer_a_da = r.offer_a_da; o.lamp_a = r.lamp_a; o.lock = r.lock_a; o.user = r.user_a; o.fault = r.fault_a; o.need = r.need_reset_a;
        CHECK(!r.fault_b && !r.need_reset_b);
        CHECK(r.relay_b == 0 && r.offer_b_da == 0 && r.lamp_b == 0);
    } else {
        o.relay_a = r.relay_b; o.offer_a_da = r.offer_b_da; o.lamp_a = r.lamp_b; o.lock = r.lock_b; o.user = r.user_b; o.fault = r.fault_b; o.need = r.need_reset_b;
        CHECK(!r.fault_a && !r.need_reset_a);
        CHECK(r.relay_a == 0 && r.offer_a_da == 0 && r.lamp_a == 0);
    }
}
static void run(int n, int car, int start, int stop) { while (n-- > 0) step(car, start, stop); }
static void begin(const char *n) { name = n; cable = 200; meas = 0; limit = 1000; load = 0; sched = 0; card = 0; leak = temp = rst = key = solar = spare = 0; reset(); step(0, 0, 0); }
/* 카드 c를 한 주기 댐 */
static void tap(int car, int c) { card = c; step(car, 0, 0); card = 0; }
/* 카드 7을 대어 두고, 뗀 지 1초가 지난 때부터 */
static void begin7(const char *n) { begin(n); tap(0, 7); run(10, 0, 0, 0); }
#define LOCK(l, u) CHECK(o.lock == (l) && o.user == (u))
#define OUT(r, a, l) do { if (o.relay_a != (r) || o.offer_a_da != (a) || o.lamp_a != (l)) { if (fails++ < 400) \
    printf("FAIL %s:%d %d %d %d\n", name, __LINE__, (int)o.relay_a, (int)o.offer_a_da, (int)o.lamp_a); } } while (0)
static void charge(int hold) { step(2, 0, 0); step(2, 1, 0); OUT(1, 200, 2); step(2, hold, 0); OUT(1, 200, 2); }
static void overcut(int hold) { meas = 211; run(50, 2, hold, 0); OUT(1, 200, 2); step(2, hold, 0); OUT(0, 0, 4); LOCK(1, 7); meas = 0; }

static void scenarios(void)
{
    begin7("기본"); OUT(0, 0, 0); step(1, 0, 0); OUT(0, 0, 1); run(20, 2, 0, 0); OUT(0, 0, 1);
    charge(0); run(1000, 2, 0, 0); OUT(1, 200, 2); step(3, 0, 0); OUT(0, 0, 3);
    step(1, 0, 0); OUT(0, 0, 3); step(1, 1, 0); OUT(0, 0, 4); step(1, 0, 1); OUT(0, 0, 4); LOCK(1, 7);
    step(3, 0, 0); OUT(0, 0, 3); step(2, 0, 0); OUT(0, 0, 4); step(0, 0, 0); OUT(0, 0, 0);

    begin7("케이블"); charge(0);
    cable = 60; step(2, 0, 0); OUT(1, 60, 2); cable = 320; step(2, 0, 0); OUT(1, 61, 2); run(259, 2, 0, 0); OUT(1, 320, 2);
    meas = 30; run(200, 2, 0, 0); OUT(1, 320, 2);

    begin7("잠기면 정지가 안 들음"); charge(0); run(50, 2, 0, 1); OUT(1, 200, 2); step(2, 1, 1); step(2, 1, 0); OUT(1, 200, 2); LOCK(1, 7);
    begin7("같은 주기에 붙고 정지"); step(2, 1, 1); OUT(0, 0, 1); LOCK(0, 0);
    begin7("시작 누른 채 정지"); step(1, 1, 0); run(5, 2, 1, 1); OUT(0, 0, 1); step(2, 1, 0); OUT(1, 200, 2);
    begin7("시작 누른 채 정지, 준비 안 됨"); step(1, 1, 0); step(2, 1, 1); step(1, 1, 1); step(1, 1, 0); OUT(0, 0, 4);
    begin7("정지 중 새 시작"); step(2, 0, 1); step(2, 1, 1); OUT(0, 0, 1); step(2, 1, 0); OUT(1, 200, 2);

    begin7("기다림"); step(1, 1, 0); OUT(0, 0, 4); run(599, 1, 0, 0); OUT(0, 0, 4);
    step(1, 0, 0); OUT(0, 0, 1); run(5, 2, 0, 0); OUT(0, 0, 1);
    begin7("60.0초에 준비"); step(1, 1, 0); run(599, 1, 0, 0); step(2, 0, 0); OUT(1, 200, 2);
    begin7("다시 눌러 새로 셈"); step(1, 1, 0); run(300, 1, 0, 0); step(1, 1, 0); run(599, 1, 0, 0); OUT(0, 0, 4);
    step(1, 0, 0); OUT(0, 0, 1);
    begin7("기다리다 뺌"); step(1, 1, 0); step(0, 0, 0); OUT(0, 0, 0); step(1, 0, 0); OUT(0, 0, 1); step(2, 0, 0); OUT(0, 0, 1);
    begin7("기다리다 정지"); step(1, 1, 0); step(1, 0, 1); OUT(0, 0, 1); step(2, 0, 0); OUT(0, 0, 1);
    begin7("취소 뒤 정지 떼기"); step(1, 1, 0); run(600, 1, 1, 0); OUT(0, 0, 1); step(2, 1, 1); step(2, 1, 0); OUT(0, 0, 1);
    tap(2, 7); step(2, 0, 1); step(2, 1, 1); step(2, 1, 0); OUT(1, 200, 2);

    begin7("꽂기 전 누름"); step(0, 1, 0); OUT(0, 0, 0); run(3, 2, 1, 0); OUT(0, 0, 1);
    begin7("다 찬 차"); step(3, 1, 0); OUT(0, 0, 3); step(3, 0, 0); step(2, 0, 0); OUT(0, 0, 1);

    begin7("준비 안 됨으로 끊김"); charge(1); step(1, 1, 0); OUT(0, 0, 4); step(2, 1, 0); OUT(0, 0, 4);
    step(2, 1, 1); step(2, 1, 0); OUT(0, 0, 4); step(2, 0, 0); step(2, 1, 0); OUT(1, 200, 2);

    begin7("초과 전류"); charge(0); overcut(0); run(10, 2, 0, 0); OUT(0, 0, 4);
    step(2, 1, 0); OUT(1, 200, 2); overcut(1);
    step(2, 1, 1); step(2, 1, 0); OUT(0, 0, 4);
    run(6000, 2, 0, 0); step(2, 0, 1); OUT(0, 0, 4); step(2, 1, 1); OUT(1, 200, 2); /* 잠겨 있어 정지가 안 들음 */
    step(2, 0, 0); step(2, 1, 0); OUT(1, 200, 2); step(2, 1, 1); step(2, 1, 0); OUT(1, 200, 2);
    begin7("초과 아님"); charge(0); meas = 210; run(500, 2, 0, 0); OUT(1, 200, 2);
    for (int k = 0; k < 5; k++) { meas = 211; run(49, 2, 0, 0); meas = 210; step(2, 0, 0); OUT(1, 200, 2); }
    meas = 211; run(50, 2, 0, 0); OUT(1, 200, 2); step(2, 0, 0); OUT(0, 0, 4);

    begin7("재기동"); charge(1); reset(); run(3, 2, 1, 0); OUT(0, 0, 1); LOCK(0, 0); step(2, 0, 0); step(2, 1, 0); OUT(0, 0, 1); tap(2, 7); step(2, 1, 0); OUT(1, 200, 2);
    reset(); card = 7; step(2, 1, 1); card = 0; step(2, 1, 0); OUT(0, 0, 1);
}

/* 요청 2: 집 한도 500, 케이블 320, 집 전류 l에서 시작 */
static void home(const char *n, int l)
{
    begin7(n); cable = 320; limit = 500; load = l;
    step(2, 0, 0); step(2, 1, 0); step(2, 0, 0);
}
/* 충전 중인 차를 쉬게 했다가 ms 뒤까지 여유 있게 둔다 */
static void rest_for(int cycles) { load = 441; step(2, 0, 0); OUT(0, 0, 4); load = 440; run(cycles - 1, 2, 0, 0); }

static void home_scenarios(void)
{
    static const int bad[] = { -1, 1001, INT32_MIN, INT32_MAX };

    home("집 전류에 맞춤", 100); OUT(1, 320, 2);
    load = 300; step(2, 0, 0); OUT(1, 200, 2);
    load = 100; step(2, 0, 0); OUT(1, 201, 2); run(9, 2, 0, 0); OUT(1, 210, 2);
    run(109, 2, 0, 0); OUT(1, 319, 2); step(2, 0, 0); OUT(1, 320, 2); run(9, 2, 0, 0); OUT(1, 320, 2);
    limit = 160; step(2, 0, 0); OUT(1, 60, 2); limit = 159; step(2, 0, 0); OUT(0, 0, 4);

    home("쉬었다 잇기", 440); OUT(1, 60, 2); load = 441; step(2, 0, 0); OUT(0, 0, 4); run(6000, 2, 0, 0); OUT(0, 0, 4);
    load = 440; run(99, 2, 0, 0); OUT(0, 0, 4); load = 441; step(2, 0, 0);
    load = 440; run(99, 2, 0, 0); OUT(0, 0, 4); load = 200; step(2, 0, 0); OUT(1, 300, 2);

    home("처음부터 여유 없음", 441); OUT(0, 0, 4); step(1, 0, 0); OUT(0, 0, 4); run(1000, 1, 0, 0); OUT(0, 0, 4);
    load = 440; run(50, 2, 0, 0); step(2, 1, 0); OUT(0, 0, 4); run(48, 2, 1, 0); OUT(0, 0, 4); step(2, 0, 0); OUT(1, 60, 2);
    home("준비 안 됨 동안에도 셈", 441); load = 440; run(100, 1, 0, 0); OUT(0, 0, 4); step(2, 0, 0); OUT(1, 60, 2);
    home("기다리던 차가 준비됐는데 여유 없음", 500); step(0, 0, 0); tap(1, 7); step(1, 1, 0); OUT(0, 0, 4);
    step(2, 0, 0); OUT(0, 0, 4); run(700, 1, 0, 0); OUT(0, 0, 4); load = 0; run(100, 2, 0, 0); OUT(1, 320, 2);

    home("쉬다 정지", 441); step(2, 0, 1); OUT(0, 0, 1); load = 0; run(200, 2, 0, 0); OUT(0, 0, 1);
    home("쉬다 시작 누른 채 정지", 441); step(2, 1, 0); step(2, 1, 1); load = 0; run(200, 2, 1, 0); OUT(0, 0, 1);
    home("충전하다 쉬는 중 시작", 0); load = 441; step(2, 0, 0); load = 440; step(2, 1, 0); OUT(0, 0, 4);
    step(2, 1, 1); run(200, 2, 1, 0); OUT(0, 0, 4); step(2, 0, 0); step(2, 1, 0); OUT(1, 60, 2);
    for (int c = 0; c <= 3; c += 3) {
        home("쉬다 빠짐, 다 참", 441); step(c, 0, 0); OUT(0, 0, c); load = 0; run(200, 2, 0, 0); OUT(0, 0, 1);
    }

    for (int k = 0; k < 4; k++) {
        home("센서 이상", 300); OUT(1, 200, 2); load = bad[k]; run(600, 2, 0, 0); OUT(1, 200, 2);
        step(2, 0, 0); OUT(0, 0, 4); run(1000, 2, 0, 0); OUT(0, 0, 4);
        load = 300; run(99, 2, 0, 0); OUT(0, 0, 4); step(2, 0, 0); OUT(1, 200, 2);
        load = bad[k]; run(600, 2, 0, 0); load = 0; step(2, 0, 0); load = bad[k]; run(600, 2, 0, 0); OUT(1, 320, 2);
        name = "켜진 뒤 정상값 없음"; reset(); tap(2, 7); step(2, 1, 0); OUT(0, 0, 4);
        run(700, 2, 0, 0); OUT(0, 0, 4); load = 0; run(100, 2, 0, 0); OUT(1, 320, 2);
    }

    home("줄이라는데 안 줄임", 100); load = 300; meas = 320; step(2, 0, 0); OUT(1, 200, 2);
    run(50, 2, 0, 0); OUT(1, 200, 2); load = 441; step(2, 0, 0); OUT(0, 0, 4);
    home("초과 중 허용이 또 내려감", 100); load = 300; meas = 320; run(31, 2, 0, 0); load = 400; run(20, 2, 0, 0); OUT(1, 100, 2);
    step(2, 0, 0); OUT(0, 0, 4);

    home("세 번째 쉼은 5분", 0); rest_for(12000); OUT(1, 60, 2); rest_for(12000); OUT(1, 60, 2);
    rest_for(3000); OUT(0, 0, 4); step(2, 0, 0); OUT(1, 60, 2); run(15000, 2, 0, 0);
    rest_for(3000); OUT(0, 0, 4); step(2, 0, 0); OUT(1, 60, 2);
    home("딱 1시간", 0); rest_for(12000); rest_for(24000); rest_for(200); OUT(0, 0, 4);
    home("1시간 넘음", 0); rest_for(12000); rest_for(24001); rest_for(200); OUT(1, 60, 2);
    home("차를 바꿈", 0); rest_for(12000); rest_for(6000); step(0, 0, 0); tap(2, 7); step(2, 1, 0); rest_for(200); OUT(1, 60, 2);
    home("5분 쉬다 취소", 0); rest_for(1000); rest_for(1000); rest_for(200); OUT(0, 0, 4);
    tap(2, 7); OUT(0, 0, 1); LOCK(0, 0); load = 441; run(10, 2, 0, 0); tap(2, 7); step(2, 1, 0); OUT(0, 0, 4); load = 440; run(100, 2, 0, 0); OUT(1, 60, 2);
}

/* 버그 신고: 집 한도가 10.0A보다 작으면 20A로 본다 */
static void limit_scenarios(void)
{
    static const int low[] = { 50, 0, 99 };
    for (int k = 0; k < 3; k++) {
        home("작은 한도, 충전 중", 0); limit = 200; step(2, 0, 0); OUT(1, 200, 2);
        limit = low[k]; for (int n = 0; n < 1000; n++) { step(2, 0, 0); OUT(1, 200, 2); }
        load = 140; step(2, 0, 0); OUT(1, 60, 2); load = 141; step(2, 0, 0); OUT(0, 0, 4);
        load = 0; run(99, 2, 0, 0); OUT(0, 0, 4); step(2, 0, 0); OUT(1, 200, 2);
        begin7("작은 한도에서 시작"); cable = 320; limit = low[k]; step(2, 0, 0); step(2, 1, 0); OUT(1, 200, 2);
        cable = 160; step(2, 0, 0); OUT(1, 160, 2);
    }
    home("한도 경계", 0); limit = 100; run(200, 2, 0, 0); OUT(1, 100, 2);
    limit = 99; step(2, 0, 0); OUT(1, 101, 2); run(99, 2, 0, 0); OUT(1, 200, 2); run(50, 2, 0, 0); OUT(1, 200, 2);
    limit = 100; step(2, 0, 0); OUT(1, 100, 2);
}

/* ---- 요청 3: 두 대 ---- */
static ctrl_in_t in;
static ctrl_out_t q;
static void go(int n) { while (n-- > 0) q = step_in(in); }
#define TWO(ra, oa, la, rb, ob, lb) do { \
    if (q.relay_a != (ra) || q.offer_a_da != (oa) || q.lamp_a != (la) || \
        q.relay_b != (rb) || q.offer_b_da != (ob) || q.lamp_b != (lb)) { \
        fails++; printf("FAIL %s:%d A %d %d %d, B %d %d %d\n", name, __LINE__, (int)q.relay_a, \
            (int)q.offer_a_da, (int)q.lamp_a, (int)q.relay_b, (int)q.offer_b_da, (int)q.lamp_b); } } while (0)
static void press_a(void) { in.start_btn_a = 1; go(1); in.start_btn_a = 0; }
static void press_b(void) { in.start_btn_b = 1; go(1); in.start_btn_b = 0; }
static void press_both(void) { in.start_btn_a = in.start_btn_b = 1; go(1); in.start_btn_a = in.start_btn_b = 0; }
/* 함께 눌러 30초 뒤 둘 다 충전 중이고, 낮춘 지 5초도 지난 때 */
static void both_on(void) { press_both(); go(360); }
/* 집 한도 500, 두 케이블 320, 여유 room, 두 차 모두 충전을 요구하고 버튼은 누르지 않음 */
static void room_is(int room) { in.home_load_da = 500 - room; }
/* 카드 c를 한 주기 대고 1초 넘게 뗌 */
static void tap2(int c) { in.card_id = c; go(1); in.card_id = 0; }
/* A는 카드 7, B는 카드 9로 인증해 잠근 채 초과 전류로 끊긴 상태로 만든다. 어느 쪽이든 시작을 새로 누르면 다시 충전한다 */
static void lock_both(void)
{
    tap2(7); press_a(); in.meas_a_da = 400; go(51); in.meas_a_da = 0;
    tap2(9); press_b(); in.meas_b_da = 400; go(51); in.meas_b_da = 0; go(10);
    CHECK(q.relay_a == 0 && q.relay_b == 0 && q.lock_a && q.lock_b && q.user_a == 7 && q.user_b == 9);
}
static void two(const char *n, int room)
{
    name = n; reset();
    in = (ctrl_in_t){ .car_a = 2, .car_b = 2, .cable_a_da = 320, .cable_b_da = 320, .home_limit_da = 500 };
    lock_both();
    room_is(room); go(1); TWO(0, 0, 4, 0, 0, 4);
}

static void two_scenarios(void)
{
    two("같은 주기에 시작", 400); both_on(); TWO(1, 200, 2, 1, 200, 2);
    two("몫은 버림", 399); both_on(); TWO(1, 199, 2, 1, 199, 2);
    two("작은 케이블에 맞춤", 400); in.cable_a_da = 160; both_on(); TWO(1, 160, 2, 1, 160, 2);
    in.cable_b_da = 100; go(1); TWO(1, 100, 2, 1, 100, 2);

    two("A 충전 중 B 시작", 400); press_a(); TWO(1, 320, 2, 0, 0, 4);
    press_b(); TWO(1, 200, 2, 0, 0, 4); go(9); TWO(1, 200, 2, 0, 0, 4); go(1); TWO(1, 200, 2, 1, 200, 2);
    in.car_a = 3; go(1); TWO(0, 0, 3, 1, 201, 2); go(200); TWO(0, 0, 3, 1, 320, 2);
    two("B 충전 중 A 시작", 400); press_b(); press_a(); TWO(0, 0, 4, 1, 200, 2);
    go(9); TWO(0, 0, 4, 1, 200, 2); go(1); TWO(1, 200, 2, 1, 200, 2);
    two("기다리는 동안 다시 눌러도 그대로", 400); press_a(); press_b(); go(4); press_b(); go(4);
    TWO(1, 200, 2, 0, 0, 4); go(1); TWO(1, 200, 2, 1, 200, 2);
    two("준비를 기다리던 B", 400); press_a(); in.car_b = 1; press_b(); TWO(1, 320, 2, 0, 0, 4); go(300);
    in.car_b = 2; go(1); TWO(1, 200, 2, 0, 0, 4); go(10); TWO(1, 200, 2, 1, 200, 2);
    two("낮출 것이 없으면 바로", 400); in.cable_a_da = 160; press_a(); press_b(); TWO(1, 160, 2, 1, 160, 2);
    two("오르던 중에 시작하면 함께 오름", 100); press_a(); go(60); room_is(400); in.car_b = 2; press_b();
    TWO(1, 101, 2, 1, 101, 2); go(1); TWO(1, 102, 2, 1, 102, 2);
    two("막 낮춘 뒤에는 1초", 400); press_a(); room_is(150); go(1); TWO(1, 150, 2, 0, 0, 4); room_is(400); go(7);
    press_b(); TWO(1, 158, 2, 0, 0, 4); go(10); TWO(1, 168, 2, 1, 168, 2);

    two("모자라도 둘 다", 120); both_on(); TWO(1, 60, 2, 1, 60, 2);
    room_is(119); go(1); TWO(1, 59, 2, 1, 59, 2); room_is(60); go(1); TWO(1, 30, 2, 1, 30, 2);
    room_is(118); go(1); TWO(1, 31, 2, 1, 31, 2); go(28); TWO(1, 59, 2, 1, 59, 2);
    room_is(59); go(1); TWO(0, 0, 4, 0, 0, 4);
    room_is(100); go(99); TWO(0, 0, 4, 0, 0, 4); go(1); TWO(1, 50, 2, 1, 50, 2);
    room_is(400); go(149); TWO(1, 199, 2, 1, 199, 2); go(1); TWO(1, 200, 2, 1, 200, 2);
    two("모자란데 B 시작, 그 뒤 정지", 100); press_a(); TWO(1, 100, 2, 0, 0, 4); press_b(); TWO(1, 50, 2, 0, 0, 4);
    go(10); TWO(1, 50, 2, 1, 50, 2); tap2(9); TWO(1, 51, 2, 0, 0, 1);
    go(49); TWO(1, 100, 2, 0, 0, 1);

    two("함께 이음", 59); press_both(); TWO(0, 0, 4, 0, 0, 4); room_is(400); go(99); TWO(0, 0, 4, 0, 0, 4);
    go(1); TWO(1, 320, 2, 0, 0, 4); go(89); TWO(1, 320, 2, 0, 0, 4); go(1); TWO(1, 200, 2, 0, 0, 4);
    go(9); TWO(1, 200, 2, 0, 0, 4); go(1); TWO(1, 200, 2, 1, 200, 2);
    two("함께 잇기 경계 119", 59); press_both(); room_is(119); go(100); TWO(1, 59, 2, 1, 59, 2);
    two("함께 잇기 경계 120", 59); press_both(); room_is(120); go(100); TWO(1, 120, 2, 0, 0, 4);
    go(90); TWO(1, 60, 2, 0, 0, 4); go(10); TWO(1, 60, 2, 1, 60, 2);

    /* B가 차례를 기다리는 중에 생기는 일 */
    for (int k = 0; k < 4; k++) {
        two("차례를 기다리던 중 A가 멈춤", 400); press_a(); press_b(); go(3);
        if (k == 3) in.card_id = 7; else in.car_a = (int[]){0, 1, 3}[k];
        go(1); in.card_id = 0; TWO(0, 0, ((int[]){0, 4, 3, 1}[k]), 1, 320, 2);
    }
    two("차례 중 여유 없음", 400); press_a(); press_b(); room_is(59); go(1); TWO(0, 0, 4, 0, 0, 4);
    room_is(100); go(100); TWO(1, 50, 2, 1, 50, 2);
    two("차례 중 준비 안 됨", 400); press_a(); press_b(); in.car_b = 1; go(1); TWO(1, 201, 2, 0, 0, 4);
    go(500); in.car_b = 2; go(1); TWO(1, 200, 2, 0, 0, 4); go(10); TWO(1, 200, 2, 1, 200, 2);
    two("차례 중 정지", 400); press_a(); tap2(9); go(10); tap2(8); in.start_btn_b = 1; go(3); in.stop_btn_b = 1; go(1);
    TWO(1, 201, 2, 0, 0, 1); in.stop_btn_b = 0; go(1); TWO(1, 200, 2, 0, 0, 4); go(10); TWO(1, 200, 2, 1, 200, 2);
    two("충전하다 쉰 B가 차례 중 시작", 400); both_on(); room_is(59); go(1); room_is(400); go(110);
    TWO(1, 320, 2, 0, 0, 4); press_b(); TWO(1, 320, 2, 0, 0, 4); go(300); TWO(1, 320, 2, 0, 0, 4);

    two("한쪽 정지는 그쪽만", 400); both_on(); in.stop_btn_a = in.stop_btn_b = 1; go(9); TWO(1, 200, 2, 1, 200, 2); tap2(7); TWO(0, 0, 1, 1, 201, 2);

    /* A만 1시간 안에 세 번째로 쉼 */
    two("A만 5분", 400); in.car_b = 0; press_a();
    for (int k = 0; k < 2; k++) { room_is(59); go(1); room_is(400); go(100); TWO(1, 320, 2, 0, 0, 0); }
    in.car_b = 2; tap2(9); press_b(); go(10); TWO(1, 200, 2, 1, 200, 2);
    room_is(59); go(1); room_is(400); go(100); TWO(0, 0, 4, 1, 320, 2);
    go(2899); TWO(0, 0, 4, 1, 320, 2); go(1); TWO(0, 0, 4, 1, 200, 2); go(10); TWO(1, 200, 2, 1, 200, 2);
    two("5분 쉬는 A 옆에서 B 시작", 400); in.car_b = 0; press_a();
    for (int k = 0; k < 3; k++) { room_is(59); go(1); room_is(400); go(100); }
    in.car_b = 2; tap2(9); press_b(); TWO(0, 0, 4, 1, 320, 2);

    two("안 줄이는 A", 400); press_a(); in.meas_a_da = 320; press_b(); go(10); TWO(1, 200, 2, 1, 200, 2);
    go(40); TWO(1, 200, 2, 1, 200, 2); go(1); TWO(0, 0, 4, 1, 201, 2);
    two("한도를 넘기면 그쪽만 바로", 400); both_on(); go(60); in.meas_a_da = 210; in.meas_b_da = 210; go(100);
    TWO(1, 200, 2, 1, 200, 2); in.meas_a_da = 220; in.meas_b_da = 200; go(1); TWO(0, 0, 4, 1, 201, 2);
    two("집 한도 안이면 5초", 400); both_on(); go(60); in.meas_a_da = 220; go(50); TWO(1, 200, 2, 1, 200, 2);
    go(1); TWO(0, 0, 4, 1, 201, 2);
    two("4A씩인데 A만 6A", 80); both_on(); in.meas_a_da = 60; in.meas_b_da = 40; go(1); TWO(0, 0, 4, 1, 41, 2);
    two("4A씩인데 둘 다 6A", 80); both_on(); in.meas_a_da = in.meas_b_da = 60; go(1); TWO(0, 0, 4, 0, 0, 4);

    two("작은 집 한도", 400); in.home_load_da = 0; in.home_limit_da = 50; both_on(); TWO(1, 100, 2, 1, 100, 2);
    in.home_limit_da = 0; go(1); TWO(1, 100, 2, 1, 100, 2); in.home_limit_da = 100; go(1); TWO(1, 50, 2, 1, 50, 2);
    two("센서 이상", 400); both_on(); in.home_load_da = INT32_MIN; go(600); TWO(1, 200, 2, 1, 200, 2);
    go(1); TWO(0, 0, 4, 0, 0, 4);
    two("재기동", 400); in.start_btn_a = in.start_btn_b = 1; go(301); TWO(1, 200, 2, 1, 200, 2);
    reset(); go(3); TWO(0, 0, 1, 0, 0, 1); CHECK(!q.lock_a && !q.lock_b && !q.user_a && !q.user_b);
}

/* 버그 신고 3: 두 시작을 함께 누름, 다 찼던 차가 다시 시작 */
static void bug3_scenarios(void)
{
    static const int rooms[] = { 400, 120, 119, 60 };
    for (int k = 0; k < 4; k++) {
        const int r = rooms[k], alone = MIN(r, 320);
        two("함께 누름", r); press_both(); TWO(1, alone, 2, 0, 0, 4); go(289); TWO(1, alone, 2, 0, 0, 4);
        go(1); TWO(1, r / 2, 2, 0, 0, 4); go(9); TWO(1, r / 2, 2, 0, 0, 4); go(1); TWO(1, r / 2, 2, 1, r / 2, 2);
    }
    two("한 주기 차이는 1초", 400); press_b(); press_a(); go(9); TWO(0, 0, 4, 1, 200, 2); go(1); TWO(1, 200, 2, 1, 200, 2);
    two("함께 누른 뒤 A 정지", 400); press_both(); tap2(7); TWO(0, 0, 1, 1, 320, 2);
    two("함께 누른 뒤 B 정지", 400); press_both(); go(9); tap2(9); TWO(1, 320, 2, 0, 0, 1);
    go(400); TWO(1, 320, 2, 0, 0, 1);

    /* 케이블이 가늘어 낮출 것이 없어도 10분을 기다린다 */
    for (int c = 0; c < 2; c++) {
        two("다 찬 A가 다시 시작", 400); if (c) in.cable_a_da = in.cable_b_da = 160;
        const int alone = c ? 160 : 320, share = c ? 160 : 200;
        both_on(); in.car_a = 3; go(200); TWO(0, 0, 3, 1, alone, 2);
        in.car_a = 2; go(3); TWO(0, 0, 4, 1, alone, 2); press_a(); TWO(0, 0, 4, 1, alone, 2);
        go(3000); press_a(); go(2988); TWO(0, 0, 4, 1, alone, 2); go(1); TWO(0, 0, 4, 1, share, 2);
        go(9); TWO(0, 0, 4, 1, share, 2); go(1); TWO(1, share, 2, 1, share, 2);
        /* 다시 충전한 뒤에는 다 찼던 차가 아니다 */
        tap2(7); go(200); tap2(7); press_a(); go(10); TWO(1, share, 2, 1, share, 2);
    }
    two("다 찬 B도 같음", 400); both_on(); in.car_b = 3; go(200); in.car_b = 2; press_b(); go(5989); TWO(1, 320, 2, 0, 0, 4);
    go(11); TWO(1, 200, 2, 1, 200, 2);
    two("준비 안 됨을 거쳐도 누른 때부터 셈", 400); both_on(); in.car_a = 3; go(200); in.car_a = 1; press_a(); go(99);
    in.car_a = 2; go(5900); TWO(0, 0, 4, 1, 200, 2); go(1); TWO(1, 200, 2, 1, 200, 2);
    two("10분을 기다리다 B가 끝남", 400); both_on(); in.car_a = 3; go(1); in.car_a = 2; press_a(); go(100);
    in.car_b = 3; go(1); TWO(1, 320, 2, 0, 0, 3);
    two("상대가 충전 중이 아니면 바로", 400); in.car_a = 3; go(1); in.car_a = 2; press_a(); TWO(1, 320, 2, 0, 0, 4);
    two("다 찼던 두 차도 함께 누르면 30초", 400); in.car_a = in.car_b = 3; go(1); in.car_a = in.car_b = 2; press_both();
    TWO(1, 320, 2, 0, 0, 4); go(299); TWO(1, 200, 2, 0, 0, 4); go(1); TWO(1, 200, 2, 1, 200, 2);
    two("다 찬 차가 빠지면 새 차", 400); both_on(); in.car_a = 3; go(200); in.car_a = 0; go(1); in.car_a = 2; tap2(7); press_a();
    go(10); TWO(1, 200, 2, 1, 200, 2);
    for (int r = 100; r <= 400; r += 300) { /* 여유가 모자라 함께 쉬어도 충전하던 B가 먼저 잇고 A는 남은 시간을 채운다 */
        two("10분 도중 쉼", r); both_on(); in.car_a = 3; go(1000); in.car_a = 2; press_a(); go(999);
        room_is(59); go(1); TWO(0, 0, 4, 0, 0, 4); room_is(r); go(100); TWO(0, 0, 4, 1, MIN(r, 320), 2);
        go(4899); TWO(0, 0, 4, 1, r / 2, 2); go(1); TWO(1, r / 2, 2, 1, r / 2, 2);
    }
}

/* ---- 요청 4: 예약. 1380(23시)~420(7시) ---- */
/* 20시에 카드 7을 대고 시작을 눌러 두어 23시를 기다리는 중 */
static void night(const char *n)
{
    begin7(n); sched = 1; from = 1380; until = 420; now = 1200;
    step(2, 0, 0); OUT(0, 0, 1); step(2, 1, 0); step(2, 0, 0); OUT(0, 0, 4); LOCK(0, 7);
}
static void at(int t) { now = t; step(2, 0, 0); }
/* 주인이 카드 7로 멈추고 푼 뒤 카드를 뗀 지 1초가 지남 */
static void own_stop(void) { tap(2, 7); OUT(0, 0, 1); LOCK(0, 0); run(10, 2, 0, 0); OUT(0, 0, 1); }
static void sched_scenarios(void)
{
    night("예약대로 시작하고 끝남"); at(1379); OUT(0, 0, 4); LOCK(0, 7); at(1380); OUT(1, 200, 2); LOCK(1, 7); at(1439); OUT(1, 200, 2); at(0); OUT(1, 200, 2);
    at(419); OUT(1, 200, 2); at(420); OUT(0, 0, 4); LOCK(1, 7); run(100, 2, 0, 0); OUT(0, 0, 4); at(1380); OUT(1, 200, 2);
    begin7("같은 날 예약"); sched = 1; from = 60; until = 300; now = 59; step(2, 1, 0); OUT(0, 0, 4); at(60); OUT(1, 200, 2); at(299); OUT(1, 200, 2); at(300); OUT(0, 0, 4);
    begin("시각이 같으면 전혀 안 함"); sched = 1; from = until = 600; for (int t = 0; t < 1440; t++) { now = t; tap(2, 7); OUT(0, 0, 1); step(2, 1, 0); OUT(0, 0, 1); }
    night("밖에서 시작을 다시 눌러도 기다림"); step(2, 1, 0); OUT(0, 0, 4); step(2, 1, 1); step(2, 1, 0); OUT(0, 0, 1); LOCK(0, 0); step(2, 0, 0); at(1380); OUT(0, 0, 1);
    night("끝 시각에 누르고 있던 시작"); at(1380); step(2, 1, 0); now = 420; run(5, 2, 1, 0); OUT(0, 0, 4); sched = 0; run(5, 2, 1, 0); OUT(1, 200, 2);
    night("준비를 기다림"); step(1, 0, 0); OUT(0, 0, 4); now = 1380; run(1000, 1, 0, 0); OUT(0, 0, 4); at(180); OUT(1, 200, 2);

    night("시간 안에 주인이 멈춤"); at(1380); run(10, 2, 0, 1); OUT(1, 200, 2); own_stop(); at(419); OUT(0, 0, 1); at(420); OUT(0, 0, 4); LOCK(0, 0); at(1380); OUT(1, 200, 2); LOCK(1, 7);
    night("주인이 멈춘 뒤 다시 시작"); at(1380); own_stop(); tap(2, 7); OUT(0, 0, 1); LOCK(0, 0); step(2, 1, 0); OUT(1, 200, 2); at(419); OUT(1, 200, 2); at(420); OUT(0, 0, 4);
    night("멈춘 뒤 뺐다 꽂으면 카드만"); at(1380); own_stop(); step(0, 0, 0); at(1390); OUT(0, 0, 1); tap(2, 7); OUT(1, 200, 2);
    night("시작 시각에 걸친 정지"); step(2, 0, 1); now = 1380; run(3, 2, 0, 1); run(3, 2, 0, 0); OUT(0, 0, 1); at(420); at(1380); OUT(1, 200, 2);
    night("초과 전류"); at(1380); overcut(0); run(10, 2, 0, 0); OUT(0, 0, 4); at(420); at(1380); OUT(1, 200, 2);
    night("초과 전류 뒤 카드 없이 시작"); at(1380); overcut(0); step(2, 1, 0); OUT(1, 200, 2); at(420); OUT(0, 0, 4);
    night("다 참"); at(1380); step(3, 0, 0); OUT(0, 0, 3); LOCK(1, 7); step(1, 0, 0); OUT(0, 0, 3); step(2, 0, 0); OUT(0, 0, 4);
    step(3, 0, 0); now = 420; step(1, 0, 0); OUT(0, 0, 3); at(1380); OUT(1, 200, 2);
    night("충전 중 준비 안 됨"); at(1380); step(1, 0, 0); OUT(0, 0, 4); step(2, 0, 0); OUT(0, 0, 4); at(420); at(1380); OUT(1, 200, 2);

    night("하룻밤 건너뜀"); step(2, 0, 1); OUT(0, 0, 1); step(2, 0, 0); OUT(0, 0, 1); at(1380); OUT(0, 0, 1); at(1410); tap(2, 7); OUT(0, 0, 1); at(419); OUT(0, 0, 1);
    at(420); OUT(0, 0, 4); at(1380); OUT(1, 200, 2);
    night("건너뛰는 밤에도 카드와 시작은 됨"); step(2, 0, 1); at(1380); OUT(0, 0, 1); step(2, 1, 0); OUT(0, 0, 1); step(2, 0, 0); tap(2, 7); step(2, 1, 0); OUT(1, 200, 2);
    night("건너뛰기 되돌림"); step(2, 0, 1); step(2, 0, 0); now = 1260; step(2, 1, 0); OUT(0, 0, 4); at(1379); OUT(0, 0, 4); at(1380); OUT(1, 200, 2); LOCK(1, 7);

    night("예약을 충전 중 끔"); at(1380); sched = 0; at(1390); OUT(1, 200, 2); at(720); OUT(1, 200, 2);
    sched = 1; step(2, 0, 0); OUT(0, 0, 4); from = 700; until = 800; step(2, 0, 0); OUT(1, 200, 2);
    night("시간 안에 재기동"); at(1380); reset(); run(100, 2, 0, 0); OUT(0, 0, 1); LOCK(0, 0); at(420); at(1380); OUT(0, 0, 1); tap(2, 7); OUT(1, 200, 2);

    night("시작 시각에 여유 없음"); limit = 500; load = 441; at(1380); OUT(0, 0, 4); LOCK(0, 7); run(7000, 2, 0, 0); OUT(0, 0, 4);
    load = 440; run(99, 2, 0, 0); OUT(0, 0, 4); step(2, 0, 0); OUT(1, 60, 2);
    load = 441; step(2, 0, 0); now = 420; load = 0; run(200, 2, 0, 0); OUT(0, 0, 4); at(1380); OUT(1, 200, 2);
    load = 441; step(2, 0, 0); step(2, 1, 0); OUT(0, 0, 4); load = 0; run(200, 2, 0, 0); OUT(0, 0, 4); step(2, 1, 0); OUT(1, 200, 2);
}
/* 버그 신고 4: 시작 시각을 기다리던 차의 예약을 끄면 바로 충전. 요청 5부터는 카드로 인증된 차만 */
static void sched_off_scenarios(void)
{
    night("예약 끔"); run(20, 2, 0, 0); sched = 0; step(2, 0, 0); OUT(1, 200, 2); LOCK(1, 7); run(100, 2, 0, 0); OUT(1, 200, 2);
    begin("카드를 안 댄 차의 예약을 끔"); sched = 1; from = 1380; until = 420; now = 1200; run(20, 2, 0, 0); OUT(0, 0, 1); sched = 0; run(20, 2, 0, 0); OUT(0, 0, 1);
    night("끝 시각 뒤에 끔"); at(1380); at(420); OUT(0, 0, 4); sched = 0; step(2, 0, 0); OUT(1, 200, 2);
    night("초과로 끊긴 차의 예약을 끝 시각 뒤에 끔"); at(1380); overcut(0); at(420); OUT(0, 0, 4); sched = 0; step(2, 0, 0); OUT(1, 200, 2);
    night("건너뛰기로 한 차는 그대로"); step(2, 0, 1); step(2, 0, 0); sched = 0; run(20, 2, 0, 0); OUT(0, 0, 1);
    night("정지와 함께 끔"); sched = 0; step(2, 0, 1); OUT(0, 0, 1); run(20, 2, 0, 0); OUT(0, 0, 1);
    night("주인이 멈춘 뒤 끄고 켬"); at(1380); own_stop(); at(120); sched = 0; run(20, 2, 0, 0); OUT(0, 0, 1); sched = 1; run(20, 2, 0, 0); OUT(0, 0, 1);
    tap(2, 7); OUT(0, 0, 1); run(6100, 2, 0, 0); at(419); OUT(0, 0, 1); at(420); OUT(0, 0, 4); at(1380); OUT(1, 200, 2);
    begin7("예약 없이 충전하다 멈춘 차에 켬"); now = 120; charge(0); own_stop(); sched = 1; from = 1380; until = 420; run(20, 2, 0, 0); OUT(0, 0, 1); at(420); at(1380); OUT(1, 200, 2);
    begin("두 시각이 같은 예약을 끔"); sched = 1; from = until = 600; run(5, 2, 0, 0); sched = 0; run(20, 2, 0, 0); OUT(0, 0, 1);
    night("차가 빠진 뒤 끔"); step(0, 0, 0); LOCK(0, 0); sched = 0; step(0, 0, 0); run(20, 2, 0, 0); OUT(0, 0, 1);
    night("끄는 주기에 준비됨"); step(1, 0, 0); sched = 0; step(2, 0, 0); OUT(1, 200, 2);
    night("준비 안 된 차는 60초를 기다림"); step(1, 0, 0); sched = 0; step(1, 0, 0); OUT(0, 0, 4); run(50, 1, 0, 0); step(2, 0, 0); OUT(1, 200, 2);
    night("여유 없을 때 끔"); limit = 500; load = 441; step(2, 0, 0); sched = 0; step(2, 0, 0); OUT(0, 0, 4); load = 0; run(100, 2, 0, 0); OUT(1, 200, 2);
}
/* ---- 요청 5: 카드와 잠금 ---- */
static void card_scenarios(void)
{
    begin("카드 없이는 안 됨"); step(2, 1, 0); OUT(0, 0, 1); LOCK(0, 0); step(2, 0, 0); tap(2, 99); CHECK(o.msg == 2); step(2, 1, 0); CHECK(o.msg == 0); OUT(0, 0, 1);
    begin("시작보다 늦게 댄 카드"); step(2, 1, 0); card = 7; step(2, 1, 0); CHECK(o.msg == 1); card = 0; run(5, 2, 1, 0); OUT(0, 0, 1); step(2, 0, 0); step(2, 1, 0); OUT(1, 200, 2); LOCK(1, 7);
    begin7("시작을 누른 채 다른 카드로 바꿈"); step(2, 0, 1); step(2, 1, 1); card = 9; step(2, 1, 1); card = 0; step(2, 1, 0); OUT(0, 0, 1);
    step(2, 0, 0); step(2, 1, 0); OUT(1, 200, 2); LOCK(1, 9);
    begin("10분"); tap(2, 7); run(5999, 2, 0, 0); step(2, 1, 0); OUT(1, 200, 2);
    begin("10분 넘음"); tap(2, 7); run(6000, 2, 0, 0); step(2, 1, 0); OUT(0, 0, 1);
    begin("다른 카드로 바뀜"); tap(2, 7); run(3000, 2, 0, 0); tap(2, 9); run(20, 2, 0, 0); tap(2, 99); run(5900, 2, 0, 0); step(2, 1, 0); OUT(1, 200, 2); LOCK(1, 9);
    begin("등록 번호의 끝"); tap(2, 50); CHECK(o.msg == 1); run(10, 2, 0, 0); step(2, 1, 0); LOCK(1, 50); tap(2, 51); CHECK(o.msg == 2); LOCK(1, 50);

    begin7("주인만 멈추고 풂"); charge(0); tap(2, 9); OUT(1, 200, 2); run(10, 2, 0, 1); tap(2, 99); run(10, 2, 0, 1); OUT(1, 200, 2); LOCK(1, 7);
    card = 7; step(2, 0, 0); CHECK(o.msg == 1); OUT(0, 0, 1); LOCK(0, 0); run(100, 2, 0, 0); CHECK(o.msg == 1); card = 0; run(10, 2, 0, 0); OUT(0, 0, 1);
    step(2, 1, 0); OUT(1, 200, 2); LOCK(1, 9); /* 대어 두었던 9의 10분은 아직 안 지났다 */
    begin("시작한 카드를 계속 대고 있음"); card = 7; step(2, 0, 0); step(2, 1, 0); OUT(1, 200, 2); run(100, 2, 0, 0); OUT(1, 200, 2); LOCK(1, 7);
    card = 0; run(9, 2, 0, 0); card = 7; step(2, 0, 0); OUT(1, 200, 2); card = 0; run(10, 2, 0, 0); tap(2, 7); OUT(0, 0, 1);
    begin7("다 찬 뒤에도 잠김"); charge(0); step(3, 0, 0); OUT(0, 0, 3); LOCK(1, 7); run(100, 3, 0, 1); LOCK(1, 7); tap(3, 7); OUT(0, 0, 3); LOCK(0, 0);
    begin7("쉬는 중 주인 카드"); charge(0); load = 941; step(2, 0, 0); OUT(0, 0, 4); LOCK(1, 7); tap(2, 7); OUT(0, 0, 1); LOCK(0, 0); load = 0; run(200, 2, 0, 0); OUT(0, 0, 1);
    begin7("기다리는 중 같은 카드"); step(1, 1, 0); LOCK(0, 7); tap(1, 7); OUT(0, 0, 4); LOCK(0, 7); step(2, 0, 0); OUT(1, 200, 2);
    begin7("차가 없으면 풀림"); charge(0); step(0, 0, 0); OUT(0, 0, 0); LOCK(0, 0); step(2, 1, 0); OUT(0, 0, 1);

    begin("예약: 카드만"); sched = 1; from = 1380; until = 420; now = 1375; run(5, 2, 0, 0); OUT(0, 0, 1); tap(2, 7); OUT(0, 0, 1); run(3000, 2, 0, 0); at(1380); OUT(1, 200, 2); LOCK(1, 7);
    begin("예약: 카드만 대고 10분 지남"); sched = 1; from = 1380; until = 420; now = 1360; tap(2, 7); run(6000, 2, 0, 0); at(1380); OUT(0, 0, 1);
    begin("예약 시간 안에 카드만"); sched = 1; from = 1380; until = 420; now = 60; run(5, 2, 0, 0); OUT(0, 0, 1); tap(2, 7); OUT(1, 200, 2);
}
static void two_nights(const char *n)
{
    two(n, 400); in.clock_min = 1200; in.sched_on_a = in.sched_on_b = 1;
    in.sched_start_a_min = in.sched_start_b_min = 1380; in.sched_end_a_min = in.sched_end_b_min = 420;
    go(1); TWO(0, 0, 4, 0, 0, 4);
}
/* 주인이 B를 푼 뒤 B의 예약을 끄고, 카드 9를 다시 대어 둔다 */
static void b_off(void) { tap2(9); in.sched_on_b = 0; go(10); TWO(0, 0, 4, 0, 0, 1); tap2(9); TWO(0, 0, 4, 0, 0, 1); }
static void sched_two_scenarios(void)
{
    two_nights("두 예약이 같음"); in.clock_min = 1380; go(1); TWO(1, 320, 2, 0, 0, 4); go(289); TWO(1, 320, 2, 0, 0, 4);
    go(1); TWO(1, 200, 2, 0, 0, 4); go(10); TWO(1, 200, 2, 1, 200, 2); in.clock_min = 420; go(1); TWO(0, 0, 4, 0, 0, 4);
    two_nights("A만 먼저 끝남"); in.sched_end_a_min = 60; in.clock_min = 1380; go(400); in.clock_min = 60; go(1); TWO(0, 0, 4, 1, 201, 2);
    two_nights("예약과 버튼이 한 주기에"); b_off(); in.clock_min = 1380; press_b(); TWO(1, 320, 2, 0, 0, 4); go(300); TWO(1, 200, 2, 1, 200, 2);
    two_nights("충전 중인 B 옆에서 예약 시작"); b_off(); press_b(); TWO(0, 0, 4, 1, 320, 2);
    in.clock_min = 1380; go(1); TWO(0, 0, 4, 1, 200, 2); go(9); TWO(0, 0, 4, 1, 200, 2); go(1); TWO(1, 200, 2, 1, 200, 2);
    two_nights("다 찼던 차의 다음 예약은 10분 뒤"); b_off(); in.clock_min = 1380; go(1); in.car_a = 3; go(1); in.car_a = 2; go(1);
    TWO(0, 0, 4, 0, 0, 1); in.clock_min = 420; press_b(); TWO(0, 0, 4, 1, 320, 2); in.clock_min = 1380; go(5990); TWO(0, 0, 4, 1, 320, 2);
    go(1); TWO(0, 0, 4, 1, 200, 2); go(9); TWO(0, 0, 4, 1, 200, 2); go(1); TWO(1, 200, 2, 1, 200, 2);
    two_nights("준비를 기다리며 센 10분은 예약이 다시 세지 않음"); b_off(); in.car_a = 3; go(1); in.car_a = 1; press_b();
    in.clock_min = 1380; press_a(); TWO(0, 0, 4, 1, 320, 2); go(99); in.car_a = 2; go(5900); TWO(0, 0, 4, 1, 200, 2); go(1); TWO(1, 200, 2, 1, 200, 2);
    two_nights("두 대 여유 없음"); room_is(59); in.clock_min = 1380; go(1); TWO(0, 0, 4, 0, 0, 4); room_is(400); go(100); TWO(1, 320, 2, 0, 0, 4);
    go(100); TWO(1, 200, 2, 1, 200, 2);
}

static void sched_off_two(void)
{
    two_nights("둘 다 끔"); in.sched_on_a = in.sched_on_b = 0; go(1); TWO(1, 320, 2, 0, 0, 4); go(300); TWO(1, 200, 2, 1, 200, 2);
    two_nights("A만 끔"); in.sched_on_a = 0; go(1); TWO(1, 320, 2, 0, 0, 4); go(50); TWO(1, 320, 2, 0, 0, 4);
    in.sched_on_b = 0; go(1); TWO(1, 200, 2, 0, 0, 4); go(10); TWO(1, 200, 2, 1, 200, 2);
}

static void card_two(void)
{
    name = "두 커넥터와 카드"; reset(); in = (ctrl_in_t){ .car_a = 2, .car_b = 2, .cable_a_da = 320, .cable_b_da = 320, .home_limit_da = 1000 };
    tap2(7); press_b(); CHECK(!q.relay_a && q.relay_b && q.user_b == 7 && !q.user_a); press_a(); CHECK(!q.relay_a); /* 한 번 대면 한 커넥터 */
    go(10); tap2(9); press_a(); go(10); TWO(1, 320, 2, 1, 320, 2); CHECK(q.user_a == 9 && q.lock_a && q.lock_b);
    tap2(3); CHECK(q.card_msg == 2); TWO(1, 320, 2, 1, 320, 2); go(10); tap2(7); CHECK(q.card_msg == 1); TWO(1, 320, 2, 0, 0, 1); CHECK(q.lock_a && !q.lock_b);
    reset(); go(1); tap2(7); press_both(); CHECK(q.user_a == 7 && q.user_b == 7);

    /* 버그 신고 5: 카드를 대고 두 시작을 같은 주기에 누름 */
    for (int k = 0; k < 2; k++) {
        name = "카드를 대고 함께 누름"; reset(); in.home_limit_da = 500; in.home_load_da = 100; go(1);
        if (k) { tap2(9); go(20); } /* 두 장을 잇달아 대면 나중 카드가 쓰인다 */
        tap2(7); go(20); press_both(); TWO(1, 320, 2, 0, 0, 4); CHECK(q.user_a == 7 && q.user_b == 7 && q.lock_a && !q.lock_b);
        go(299); TWO(1, 200, 2, 0, 0, 4); go(1); TWO(1, 200, 2, 1, 200, 2); CHECK(q.lock_a && q.lock_b);
        go(20); tap2(7); TWO(0, 0, 1, 0, 0, 1); CHECK(!q.lock_a && !q.lock_b);
    }
    name = "함께 누르지 않으면 한 커넥터"; reset(); go(1); tap2(7); press_a(); press_b(); go(400); TWO(1, 320, 2, 0, 0, 1); CHECK(!q.user_b);
    reset(); go(1); tap2(7); in.stop_btn_b = 1; press_both(); in.stop_btn_b = 0; go(400); TWO(1, 320, 2, 0, 0, 1);
    name = "누르고 있던 두 시작을 함께 쓰면 한 장으로 둘 다"; reset(); go(1); tap2(7); in.stop_btn_a = in.stop_btn_b = 1; go(1); in.start_btn_a = in.start_btn_b = 1; go(2);
    in.stop_btn_a = in.stop_btn_b = 0; go(1); CHECK(q.user_a == 7 && q.user_b == 7); TWO(1, 200, 2, 1, 200, 2); in.start_btn_a = in.start_btn_b = 0;
    in.home_limit_da = 1000; in.home_load_da = 0;

    for (int k = 0; k < 2; k++) {
        two("쓰던 카드를 상대가 쓰는 중에도 예약은 먹음", 400);
        in.sched_on_a = 1; in.sched_start_a_min = 1380; in.sched_end_a_min = 420; in.clock_min = 1380; press_a(); in.clock_min = 60;
        tap2(7); go(10); tap2(9); go(10); tap2(7); press_b(); CHECK(q.user_b == 7 && q.relay_b && !q.relay_a);
        in.clock_min = 420; go(1); in.clock_min = 1380; go(11); TWO(1, 200, 2, 1, 200, 2); CHECK(q.user_a == 7 && q.user_b == 7);
        if (k) { tap2(7); TWO(0, 0, 1, 0, 0, 1); CHECK(!q.lock_a && !q.lock_b); }
    }
    name = "카드만 대면 예약 시간 안인 커넥터"; reset(); in.car_a = in.car_b = 2; in.sched_on_a = 0; in.sched_on_b = 1; in.sched_start_b_min = 60; in.sched_end_b_min = 300;
    in.clock_min = 100; go(5); tap2(7); CHECK(q.user_b == 7 && q.relay_b && !q.user_a);
    reset(); in.sched_on_a = 1; in.sched_start_a_min = 60; in.sched_end_a_min = 300; go(5); tap2(7); CHECK(q.user_a == 7 && !q.user_b);
}

/* ---- 요청 6: 고장과 뜨거움 ---- */
#define FAULT(f, r) CHECK(o.fault == (f) && o.need == (r))
/* 충전 중 한 주기 누설이 나고, 원인 없이 60초 뒤 저절로 이어진다 */
static void leak_once(void)
{
    leak = 1; step(2, 0, 0); OUT(0, 0, 4); LOCK(0, 7); FAULT(1, 0); leak = 0;
    run(600, 2, 0, 0); OUT(0, 0, 4); LOCK(0, 7); FAULT(1, 0); step(2, 0, 0); OUT(1, 200, 2); LOCK(1, 7); FAULT(0, 0);
}
/* 세 번째 고장으로 리셋을 기다리는 중 */
static void third(void) { leak_once(); leak_once(); leak = 1; step(2, 0, 0); FAULT(1, 1); leak = 0; }
static void press_reset(int car) { rst = key = 1; step(car, 0, 0); rst = key = 0; }

static void fault_scenarios(void)
{
    begin7("누설, 저절로 이음, 세 번째는 리셋"); charge(0); third(); run(20000, 2, 0, 0); OUT(0, 0, 4); LOCK(0, 7); FAULT(1, 1);
    press_reset(2); OUT(1, 200, 2); LOCK(1, 7); FAULT(0, 0); leak_once(); leak_once(); leak = 1; step(2, 0, 0); FAULT(1, 1);
    begin7("과열 경계"); charge(0); temp = 800; step(2, 0, 0); OUT(1, 200, 2); temp = 900; step(2, 0, 0); OUT(1, 100, 2); FAULT(0, 0);
    temp = 901; step(2, 0, 0); OUT(0, 0, 4); LOCK(0, 7); FAULT(2, 0); leak = 1; step(2, 0, 0); FAULT(1, 0); leak = 0; step(2, 0, 0); FAULT(2, 0);
    temp = 900; run(600, 2, 0, 0); OUT(0, 0, 4); step(2, 0, 0); OUT(1, 100, 2); FAULT(0, 0);
    temp = 749; step(2, 0, 0); OUT(1, 101, 2); run(98, 2, 0, 0); OUT(1, 199, 2); run(5, 2, 0, 0); OUT(1, 200, 2);
    begin7("원인이 다시 생기면 새로 세지만 새 고장은 아님"); charge(0); leak = 1; step(2, 0, 0);
    for (int k = 0; k < 5; k++) { leak = 0; run(600, 2, 0, 0); leak = 1; step(2, 0, 0); FAULT(1, 0); }
    leak = 0; run(601, 2, 0, 0); OUT(1, 200, 2); leak_once(); leak = 1; step(2, 0, 0); FAULT(1, 1);
    begin7("리셋을 안 듣는 때"); charge(0); leak = 1; step(2, 0, 0); leak = 0; press_reset(2); FAULT(1, 0); run(600, 2, 0, 0); OUT(1, 200, 2);
    leak_once(); leak = rst = key = 1; run(3, 2, 0, 0); FAULT(1, 1); leak = 0; run(700, 2, 0, 0); FAULT(1, 1); rst = 0; step(2, 0, 0); press_reset(2); FAULT(0, 0);
    begin7("차를 뽑으면 횟수는 0"); charge(0); leak_once(); leak_once(); step(0, 0, 0); tap(2, 7); step(2, 1, 0); leak_once(); leak_once();
    leak = 1; step(2, 0, 0); FAULT(1, 1); leak = 0; step(0, 0, 0); FAULT(1, 1); LOCK(0, 0); OUT(0, 0, 0); run(700, 2, 0, 0); OUT(0, 0, 1); FAULT(1, 1); press_reset(2); FAULT(0, 0);
    begin7("차 없이 난 고장"); for (int k = 0; k < 5; k++) { leak = 1; step(0, 0, 0); FAULT(1, 0); leak = 0; run(601, 0, 0, 0); FAULT(0, 0); }
    begin7("고장으로 쉬는 중 주인 카드"); charge(0); leak = 1; step(2, 0, 0); leak = 0; tap(2, 7); OUT(0, 0, 1); LOCK(0, 0); FAULT(1, 0); run(800, 2, 0, 0); OUT(0, 0, 1);
    begin7("고장으로 쉬는 중 정지"); charge(0); leak = 1; step(2, 0, 1); OUT(0, 0, 4); leak = 0; step(2, 0, 1); OUT(0, 0, 1); run(800, 2, 0, 0); OUT(0, 0, 1);
    begin7("고장 중 시작"); leak = 1; step(2, 0, 0); step(2, 1, 0); OUT(0, 0, 4); LOCK(0, 7); leak = 0; run(600, 2, 0, 0); OUT(0, 0, 4); step(2, 0, 0); OUT(1, 200, 2);
    begin7("고장 중 여유도 없음"); limit = 500; charge(0); leak = 1; step(2, 0, 0); leak = 0; load = 441; run(700, 2, 0, 0); OUT(0, 0, 4); FAULT(0, 0);
    load = 0; run(99, 2, 0, 0); OUT(0, 0, 4); step(2, 0, 0); OUT(1, 200, 2);
    begin7("고장은 쉰 횟수에 안 들어감"); limit = 500; cable = 60; tap(2, 7); step(2, 1, 0); leak = 1; step(2, 0, 0); leak = 0; run(601, 2, 0, 0); OUT(1, 60, 2);
    leak = 1; step(2, 0, 0); leak = 0; run(601, 2, 0, 0); rest_for(200); OUT(1, 60, 2); rest_for(200); OUT(1, 60, 2); rest_for(200); OUT(0, 0, 4);
    begin7("다 찬 차의 고장"); charge(0); step(3, 0, 0); LOCK(1, 7); leak = 1; step(3, 0, 0); OUT(0, 0, 3); LOCK(0, 7); FAULT(1, 0); step(3, 0, 0); LOCK(0, 0);
    begin7("누른 채 켜진 리셋"); charge(0); third(); rst = key = 1; reset(); step(2, 0, 0); FAULT(0, 0); rst = key = 0;

    begin7("절반으로 낮춤"); cable = 320; step(2, 1, 0); OUT(1, 320, 2); temp = 801; step(2, 0, 0); OUT(1, 160, 2); temp = 750; run(500, 2, 0, 0); OUT(1, 160, 2);
    temp = 749; step(2, 0, 0); OUT(1, 161, 2); temp = 790; run(158, 2, 0, 0); OUT(1, 319, 2); run(5, 2, 0, 0); OUT(1, 320, 2);
    begin7("6A보다는 안 낮춤"); cable = 100; step(2, 1, 0); temp = 801; step(2, 0, 0); OUT(1, 60, 2);
    begin7("뜨거운 채 시작"); cable = 320; temp = 850; step(2, 1, 0); OUT(1, 160, 2); step(0, 0, 0); tap(2, 7); cable = 200; step(2, 1, 0); OUT(1, 100, 2);
    begin7("뜨거울 때 5초 안에 줄임"); charge(0); meas = 200; temp = 801; run(51, 2, 0, 0); OUT(1, 100, 2); step(2, 0, 0); OUT(0, 0, 4);

    night("리셋을 기다리다 시작 시각이 지남"); at(1380); third(); at(420); OUT(0, 0, 4); at(1380); OUT(0, 0, 1); LOCK(0, 7); at(1410); press_reset(2); OUT(0, 0, 1); FAULT(0, 0);
    run(1000, 2, 0, 0); OUT(0, 0, 1); LOCK(0, 7); step(2, 1, 0); OUT(1, 200, 2); LOCK(1, 7); at(420); OUT(0, 0, 4); at(1380); OUT(1, 200, 2);
    night("지난 밤은 건너뛰고 다음 밤부터"); at(1380); third(); at(420); at(1380); press_reset(2); at(420); OUT(0, 0, 4); at(1380); OUT(1, 200, 2);
    night("시작 시각 전에 리셋"); at(1380); third(); at(420); at(1379); press_reset(2); OUT(0, 0, 4); at(1380); OUT(1, 200, 2);
}

static void fault_two(void)
{
    two("뜨거운 쪽만 낮춤", 400); both_on(); in.temp_a_dc = 801; go(1); TWO(1, 100, 2, 1, 200, 2); go(100); TWO(1, 100, 2, 1, 200, 2);
    in.temp_a_dc = 749; go(1); TWO(1, 101, 2, 1, 200, 2); go(99); TWO(1, 200, 2, 1, 200, 2);
    two("식는 중 상대도 오름", 100); both_on(); in.temp_b_dc = 801; go(1); TWO(1, 50, 2, 1, 50, 2); room_is(400); go(30); TWO(1, 80, 2, 1, 60, 2);
    in.temp_b_dc = 0; go(10); TWO(1, 90, 2, 1, 70, 2); go(130); TWO(1, 200, 2, 1, 200, 2);
    two("고장 난 쪽만 끊김", 400); both_on(); in.leak_b = 1; go(1); TWO(1, 201, 2, 0, 0, 4); CHECK(q.lock_a && !q.lock_b && q.fault_b == 1 && !q.fault_a);
    in.leak_b = 0; go(600); TWO(1, 320, 2, 0, 0, 4); go(1); TWO(1, 200, 2, 0, 0, 4); CHECK(!q.fault_b); go(10); TWO(1, 200, 2, 1, 200, 2);
    two("버튼 하나로 둘 다 풀림", 400); both_on();
    for (int k = 0; k < 3; k++) { in.leak_a = in.leak_b = 1; go(1); in.leak_a = in.leak_b = 0; if (k < 2) { go(800); TWO(1, 200, 2, 1, 200, 2); } }
    go(700); CHECK(q.need_reset_a && q.need_reset_b); in.reset_btn = in.service_key = 1; go(1); in.reset_btn = in.service_key = 0; TWO(1, 320, 2, 0, 0, 4); CHECK(!q.need_reset_a && !q.need_reset_b);
    go(100); TWO(1, 200, 2, 1, 200, 2);
    name = "같은 카드로 고장과 차례"; reset(); in.home_load_da = 100; go(1); tap2(7); press_both(); go(20); tap2(7);
    TWO(0, 0, 1, 1, 320, 2); CHECK(!q.user_a && !q.lock_a && q.user_b == 7 && q.lock_b); /* 요청 7: 기다리던 쪽은 취소되지 않는다 */
}

/* 요청 7: 태양광 모드 차 한 대, 집 여유 40A, 케이블 32A, 카드 7을 대어 둠 */
static void sunny(const char *n, int left) { begin7(n); cable = 320; limit = 500; load = 100; solar = 1; spare = left; step(2, 0, 0); }
static void solar_scenarios(void)
{
    sunny("남는 만큼만", 100); step(2, 1, 0); OUT(1, 100, 2); spare = 105; step(2, 0, 0); OUT(1, 101, 2); run(20, 2, 0, 0); OUT(1, 105, 2);
    spare = 500; run(300, 2, 0, 0); OUT(1, 320, 2); load = 420; step(2, 0, 0); OUT(1, 80, 2); load = 100; spare = 60; step(2, 0, 0); OUT(1, 60, 2); CHECK(s.c[side].short_ms == 0);
    sunny("5.9A면 기다림", 59); step(2, 1, 0); OUT(0, 0, 4); LOCK(0, 7); run(7000, 2, 0, 0); OUT(0, 0, 4);
    spare = 80; run(599, 2, 0, 0); OUT(0, 0, 4); step(2, 0, 0); OUT(1, 80, 2); LOCK(1, 7);
    sunny("한 주기만 모자라도 다시 셈", 0); step(2, 1, 0); spare = 80; run(599, 2, 0, 0); spare = 59; step(2, 0, 0); spare = 60; run(599, 2, 0, 0); OUT(0, 0, 4); step(2, 0, 0); OUT(1, 60, 2);

    sunny("10분까지 6A", 100); step(2, 1, 0); spare = 0; run(6000, 2, 0, 0); OUT(1, 60, 2); step(2, 0, 0); OUT(0, 0, 4); LOCK(1, 7);
    spare = 100; run(600, 2, 0, 0); OUT(1, 100, 2); spare = 59; step(2, 0, 0); OUT(0, 0, 4); /* 쉬었다 이어도 10분을 새로 주지 않는다 */
    step(2, 1, 0); OUT(0, 0, 4); spare = 100; run(700, 2, 0, 0); OUT(0, 0, 4); /* 다시 눌러 취소 */
    step(2, 1, 0); OUT(1, 100, 2); spare = 0; run(6000, 2, 0, 0); OUT(1, 60, 2); step(2, 0, 0); OUT(0, 0, 4); /* 새 충전은 처음부터 */
    sunny("9분과 1분", 100); step(2, 1, 0); spare = 59; run(5400, 2, 0, 0); spare = 60; run(36000, 2, 0, 0); OUT(1, 60, 2);
    spare = 59; run(600, 2, 0, 0); OUT(1, 60, 2); step(2, 0, 0); OUT(0, 0, 4);
    sunny("집 여유도 지킴", 200); load = 400; step(2, 1, 0); OUT(1, 100, 2); load = 441; step(2, 0, 0); OUT(0, 0, 4); load = 400; run(599, 2, 0, 0); OUT(0, 0, 4); step(2, 0, 0); OUT(1, 100, 2);

    sunny("충전 중에 켬", 0); solar = 0; step(2, 1, 0); OUT(1, 320, 2); solar = 1; run(6000, 2, 0, 0); OUT(1, 60, 2); step(2, 0, 0); OUT(0, 0, 4);
    run(99, 2, 0, 0); solar = 0; step(2, 0, 0); OUT(1, 320, 2); /* 끄면 바로 보통 충전 */
    sunny("뜨거움과 함께", 200); step(2, 1, 0); temp = 801; step(2, 0, 0); OUT(1, 100, 2); spare = 0; step(2, 0, 0); OUT(1, 60, 2);

    sunny("예약이 먼저", 0); sched = 1; from = 1380; until = 420; now = 720; step(2, 0, 0); tap(2, 7); step(2, 1, 0); OUT(0, 0, 4);
    spare = 200; run(1000, 2, 0, 0); OUT(0, 0, 4); spare = 0; at(1380); OUT(1, 320, 2); run(7000, 2, 0, 0); OUT(1, 320, 2);
    sched = 0; step(2, 0, 0); OUT(1, 60, 2); run(5999, 2, 0, 0); OUT(1, 60, 2); step(2, 0, 0); OUT(0, 0, 4); /* 예약을 끄면 태양광에 맞춤 */

    now = 0; sunny("24시간", 0); card = 5; step(2, 0, 0); card = 0; run(2999, 2, 0, 0); step(2, 1, 0); OUT(0, 0, 4); LOCK(0, 5);
    run(870000, 2, 0, 0); OUT(0, 0, 4); LOCK(0, 5); /* 시각이 그대로면 세지 않는다 */ at(1439); LOCK(0, 5); at(0); step(2, 0, 0); OUT(0, 0, 1); LOCK(0, 0); spare = 200; run(700, 2, 0, 0); OUT(0, 0, 1);
    tap(2, 5); step(2, 1, 0); OUT(1, 200, 2); spare = 0; run(6001, 2, 0, 0); at(1439); at(0); run(100, 2, 0, 0); OUT(0, 0, 4); LOCK(1, 5); spare = 100; run(600, 2, 0, 0); OUT(1, 100, 2); /* 한 번 충전했으면 제한 없음 */
}

/* 요청 7의 버그 신고: 낮 12시에 건 차를 다음 날 12시에 지운다 */
static void noon(const char *n) { begin(n); cable = 320; limit = 500; load = 100; solar = 1; spare = 0; now = 720; step(2, 0, 0); tap(2, 3); step(2, 1, 0); OUT(0, 0, 4); LOCK(0, 3); }
/* 12:00이 된 주기에 24시간이 차고, 그다음 주기에 지운다 */
static void due(void) { at(720); step(2, 0, 0); }
static void solar_day(void)
{
    noon("시각으로 24시간"); at(1439); LOCK(0, 3); at(0); LOCK(0, 3); at(719); run(20, 2, 0, 0); OUT(0, 0, 4); LOCK(0, 3);
    due(); OUT(0, 0, 1); LOCK(0, 0); spare = 200; run(700, 2, 0, 0); OUT(0, 0, 1); LOCK(0, 0);
    noon("시각을 한 번에 건너뜀"); at(719); LOCK(0, 3); due(); LOCK(0, 0);
    noon("1분씩"); for (int k = 1; k < 1440; k++) { at((720 + k) % 1440); LOCK(0, 3); } due(); LOCK(0, 0);
    noon("11:59에 해가 남"); at(719); spare = 200; run(600, 2, 0, 0); OUT(1, 200, 2); at(720); OUT(1, 200, 2); LOCK(1, 3); at(719); at(720); LOCK(1, 3);
    noon("해가 난 순간 24시간"); at(719); spare = 200; run(590, 2, 0, 0); due(); OUT(0, 0, 1); LOCK(0, 0); run(700, 2, 0, 0); OUT(0, 0, 1);
    begin("카드를 댄 때부터"); solar = 1; now = 720; step(2, 0, 0); tap(2, 3); at(725); step(2, 1, 0); LOCK(0, 3); at(719); LOCK(0, 3); due(); LOCK(0, 0);
    noon("다음 카드는 새로 셈"); at(719); due(); run(10, 2, 0, 0); tap(2, 3); step(2, 1, 0); LOCK(0, 3); at(719); LOCK(0, 3); due(); LOCK(0, 0);
    noon("태양광 모드를 끄면 제한 없음"); load = 450; solar = 0; step(2, 0, 0); at(719); at(720); at(721); OUT(0, 0, 4); LOCK(0, 3);
}

/* 두 대: 집 여유 room, 남는 태양광 left */
static void sun_two(const char *n, int room, int left, int on_a, int on_b)
{
    two(n, room); in.solar_spare_da = left; in.solar_on_a = on_a; in.solar_on_b = on_b;
}
static void solar_two(void)
{
    sun_two("한 대만 태양광이면 둘 다 10A", 400, 100, 1, 0); both_on(); TWO(1, 100, 2, 1, 100, 2);
    in.solar_spare_da = 0; go(6000); TWO(1, 60, 2, 1, 60, 2); go(1); TWO(0, 0, 4, 1, 61, 2); go(400); TWO(0, 0, 4, 1, 320, 2);
    in.solar_spare_da = 100; go(599); TWO(0, 0, 4, 1, 320, 2); go(1); CHECK(!q.relay_a && q.offer_b_da == 100); go(10); TWO(1, 100, 2, 1, 100, 2);
    sun_two("둘 다 태양광이면 합쳐서", 400, 200, 1, 1); both_on(); TWO(1, 100, 2, 1, 100, 2);
    in.solar_spare_da = 100; go(1); TWO(1, 60, 2, 1, 60, 2); go(5999); TWO(1, 60, 2, 1, 60, 2); go(1); TWO(1, 61, 2, 0, 0, 4); go(700); TWO(1, 100, 2, 0, 0, 4);
    in.solar_spare_da = 119; go(700); CHECK(!q.relay_b); in.solar_spare_da = 120; go(599); CHECK(!q.relay_b); go(20); TWO(1, 60, 2, 1, 60, 2);
    sun_two("둘 다 구름", 400, 200, 1, 1); both_on(); in.solar_spare_da = 0; go(6000); TWO(1, 60, 2, 1, 60, 2); go(1); TWO(0, 0, 4, 0, 0, 4);
    sun_two("먼저 충전하던 차가 씀", 400, 100, 1, 1); press_a(); TWO(1, 100, 2, 0, 0, 4); press_b(); TWO(1, 100, 2, 0, 0, 4); go(7000); TWO(1, 100, 2, 0, 0, 4);
    sun_two("여유 10A면 보통 차가 양보", 100, 80, 1, 0); press_b(); TWO(0, 0, 4, 1, 100, 2); press_a(); TWO(1, 80, 2, 0, 0, 4); CHECK(q.lock_b); go(1000); TWO(1, 80, 2, 0, 0, 4);
    in.car_a = 3; go(99); CHECK(!q.relay_b); go(1); TWO(0, 0, 3, 1, 100, 2);
    sun_two("여유 12A면 함께", 120, 80, 1, 0); press_b(); press_a(); go(100); TWO(1, 60, 2, 1, 60, 2);
    sun_two("여유도 태양광도 모자라면 반씩", 100, 80, 1, 0); press_a(); in.solar_spare_da = 0; go(1); press_b(); go(100); TWO(1, 50, 2, 1, 50, 2);
    sun_two("예약 시간인 차도 양보", 100, 80, 1, 0); in.sched_on_b = 1; in.sched_start_b_min = 0; in.sched_end_b_min = 600; press_b(); TWO(0, 0, 4, 1, 100, 2); press_a(); TWO(1, 80, 2, 0, 0, 4);
    sun_two("보통 차 둘은 태양광과 무관", 400, 0, 0, 0); both_on(); TWO(1, 200, 2, 1, 200, 2);
    two("막 낮추는 차는 바로 끊지 않음", 400); both_on(); in.meas_a_da = 210; in.meas_b_da = 180; go(1); in.meas_a_da = 215; in.home_load_da = 150; go(1); TWO(1, 175, 2, 1, 175, 2);
    go(49); CHECK(q.relay_a); go(5); CHECK(!q.relay_a && q.relay_b);
}

/* ---- 요청 8: 우선 충전 ---- */
#define PRIO(a, b) CHECK(q.prio_a == (a) && q.prio_b == (b))
static void prio_a(void) { in.prio_btn_a = 1; go(1); in.prio_btn_a = 0; }
static void prio_b(void) { in.prio_btn_b = 1; go(1); in.prio_btn_b = 0; }
/* 두 대 이상 받는지 보면서 n주기 */
static void go_double(int n, bool a) { while (n-- > 0) { go(1); CHECK(a ? q.offer_a_da >= 2 * q.offer_b_da : q.offer_b_da >= 2 * q.offer_a_da); CHECK(q.relay_a && q.relay_b); } }
/* 집 한도 500, 여유 room에서 A만 꽂아 카드 7로 인증 */
static void one(const char *n, int room) {
    name = n; reset(); in = (ctrl_in_t){ .car_a = 2, .cable_a_da = 320, .cable_b_da = 320, .home_limit_da = 500 };
    room_is(room); go(1); tap2(7); go(11);
}
static void night_a(void) { in.sched_on_a = 1; in.sched_start_a_min = 1380; in.sched_end_a_min = 420; in.clock_min = 720; }
static void prio_split(void)
{
    two("두 배로 나눔", 400); both_on(); TWO(1, 200, 2, 1, 200, 2); PRIO(0, 0);
    in.prio_btn_a = 1; go(1); TWO(1, 200, 2, 1, 100, 2); PRIO(1, 0); go_double(9, true); TWO(1, 200, 2, 1, 100, 2); go_double(1, true); TWO(1, 201, 2, 1, 100, 2);
    PRIO(1, 0); in.prio_btn_a = 0; go_double(66, true); CHECK(q.offer_a_da == 267); go_double(1, true); TWO(1, 267, 2, 1, 133, 2);
    /* 나중에 누른 쪽으로 옮겨 감 */
    prio_b(); PRIO(0, 1); TWO(1, 66, 2, 1, 133, 2); go_double(9, false); TWO(1, 66, 2, 1, 133, 2); go_double(200, false); TWO(1, 133, 2, 1, 267, 2);
    /* 다시 누르면 풀리고 똑같이 나눔 */
    prio_b(); PRIO(0, 0); TWO(1, 133, 2, 1, 133, 2); go(9); TWO(1, 133, 2, 1, 133, 2); go(1); TWO(1, 134, 2, 1, 134, 2); go(66); TWO(1, 200, 2, 1, 200, 2);
    in.prio_btn_a = in.prio_btn_b = 1; go(1); PRIO(1, 0); in.prio_btn_a = in.prio_btn_b = 0;
    in.car_a = 3; go(1); PRIO(0, 0); CHECK(q.lamp_a == 3 && q.relay_b); in.car_a = 2; go(5); PRIO(0, 0);
    two("우선 쪽 케이블이 가늘면 옆이 더", 400); in.cable_a_da = 160; both_on(); TWO(1, 160, 2, 1, 160, 2); prio_a(); TWO(1, 160, 2, 1, 161, 2); go(79); TWO(1, 160, 2, 1, 240, 2);
    two("옆 케이블이 가늘면 우선이 나머지", 400); in.cable_b_da = 100; both_on(); prio_a(); go(300); TWO(1, 300, 2, 1, 100, 2);
    two("뜨거우면 옆이 더", 400); both_on(); prio_a(); go(100); in.temp_a_dc = 801; go(1); TWO(1, 133, 2, 1, 133, 2); go(9); CHECK(q.offer_b_da == 133); go(140); TWO(1, 133, 2, 1, 267, 2);
    in.temp_a_dc = 749; go(1); TWO(1, 133, 2, 1, 66, 2); go(9); CHECK(q.offer_a_da == 133); go(200); TWO(1, 267, 2, 1, 133, 2);
    two("절반이 6A보다 적으면 6A", 200); in.cable_a_da = in.cable_b_da = 90; both_on(); in.cable_a_da = in.cable_b_da = 320; prio_a(); TWO(1, 90, 2, 1, 60, 2); go(100); CHECK(q.offer_a_da >= 133 && q.offer_b_da >= 60 && q.offer_a_da >= 2 * q.offer_b_da);
    two("여유 18A", 180); both_on(); prio_a(); go(100); TWO(1, 120, 2, 1, 60, 2);
    two("여유 17.9A면 옆이 양보", 179); both_on(); prio_a(); TWO(1, 90, 2, 0, 0, 4); CHECK(q.lock_b); go(200); TWO(1, 179, 2, 0, 0, 4);
    in.car_a = 3; go(99); CHECK(!q.relay_b); go(1); TWO(0, 0, 3, 1, 179, 2);
    two("케이블 9A면 15A에서 둘 다", 150); in.cable_a_da = 90; both_on(); prio_a(); go(60); TWO(1, 90, 2, 1, 60, 2); room_is(149); go(1); TWO(1, 90, 2, 0, 0, 4);
    two("옆이 태양광이나 예약이어도 우선이 먼저", 100); in.solar_on_b = 1; in.solar_spare_da = 200; press_b(); CHECK(q.relay_b); press_a(); CHECK(!q.relay_a); prio_a(); PRIO(1, 0); go(120); TWO(1, 100, 2, 0, 0, 4);
    two("집 전류가 늘면 바로", 400); both_on(); prio_a(); go(100); room_is(200); go(1); CHECK(q.offer_a_da + q.offer_b_da <= 200 && q.offer_a_da >= 2 * q.offer_b_da); go(100); CHECK(q.offer_a_da == 134 && q.offer_b_da == 66);
}
static void prio_wait(void)
{
    one("예약 시각을 기다리다", 400); night_a(); press_a(); go(20); CHECK(!q.relay_a && q.lamp_a == 4 && q.user_a == 7); in.prio_btn_a = 1; go(1); PRIO(1, 0); CHECK(q.relay_a && q.offer_a_da == 320 && q.lock_a); in.prio_btn_a = 0; go(50); CHECK(q.relay_a);
    prio_a(); PRIO(0, 0); CHECK(!q.relay_a && q.lock_a && q.lamp_a == 4); /* 풀면 바로 끊고 다음 예약을 기다림 */
    in.clock_min = 1380; go(1); CHECK(q.relay_a); PRIO(0, 0);
    one("우선으로 채우다 주인이 멈춰도 밤에 충전", 400); night_a(); press_a(); prio_a(); CHECK(q.relay_a); go(20); tap2(7); PRIO(0, 0); CHECK(!q.relay_a && !q.lock_a); go(20); CHECK(!q.relay_a); in.clock_min = 1380; go(1); CHECK(q.relay_a);
    one("낮부터 밤 끝까지", 400); night_a(); press_a(); prio_a(); in.clock_min = 1380; go(5); in.clock_min = 420; go(5); CHECK(q.relay_a); PRIO(1, 0);
    one("해를 기다리다", 400); in.solar_on_a = 1; press_a(); CHECK(!q.relay_a); go(200); prio_a(); PRIO(1, 0); CHECK(q.relay_a && q.offer_a_da == 320);
    go(7000); CHECK(q.relay_a); prio_a(); CHECK(q.relay_a && q.offer_a_da == 60);
    one("해를 막 기다리면 여유 10초", 400); in.solar_on_a = 1; press_a(); prio_a(); PRIO(1, 0); CHECK(!q.relay_a); go(98); CHECK(!q.relay_a); go(1); CHECK(q.relay_a);
    one("걸기 전에는 안 들음", 400); prio_a(); PRIO(0, 0); press_a(); PRIO(0, 0); in.prio_btn_a = 1; go(30); PRIO(1, 0); in.prio_btn_a = 0; in.car_a = 3; go(1); PRIO(0, 0); prio_a(); PRIO(0, 0); in.car_a = 0; go(2); PRIO(0, 0);
    one("누른 채 충전을 걸면 안 걸림", 400); in.prio_btn_a = 1; go(1); press_a(); go(9); PRIO(0, 0); CHECK(q.relay_a);
    reset(); go(3); PRIO(0, 0);
    one("초과 전류와 뽑힘", 400); press_a(); prio_a(); in.meas_a_da = 400; go(51); CHECK(!q.relay_a); in.meas_a_da = 0; go(1); PRIO(0, 0); press_a(); prio_a(); PRIO(1, 0); in.car_a = 0; go(1); PRIO(0, 0);
    one("여유가 없어 쉬는 동안 남음", 400); press_a(); prio_a(); room_is(50); go(100); PRIO(1, 0); room_is(400); go(100); CHECK(q.relay_a); PRIO(1, 0);
    one("고장", 400); press_a(); prio_a();
    for (int k = 0; k < 2; k++) { in.leak_a = 1; go(1); in.leak_a = 0; PRIO(1, 0); CHECK(!q.relay_a && q.fault_a == 1); go(700); CHECK(q.relay_a); PRIO(1, 0); }
    in.leak_a = 1; go(1); in.leak_a = 0; PRIO(0, 0); CHECK(q.need_reset_a); prio_a(); PRIO(0, 0); go(700); in.reset_btn = in.service_key = 1; go(1); in.reset_btn = in.service_key = 0; CHECK(q.relay_a); PRIO(0, 0);
    two("30초 차례를 줄임", 400); press_both(); go(10); prio_b(); PRIO(0, 1); CHECK(!q.relay_b); go(9); CHECK(!q.relay_b); go(1); CHECK(q.relay_b && q.relay_a);
    two("10분 차례를 줄임", 400); press_b(); in.car_a = 3; go(5); in.car_a = 2; go(5); press_a(); go(100); CHECK(!q.relay_a); prio_a(); go(9); CHECK(!q.relay_a); go(1); CHECK(q.relay_a && q.relay_b); go(200); TWO(1, 267, 2, 1, 133, 2);
    two("낮에 우선이 옮겨 가면 끊음", 400); in.clock_min = 720; press_a(); go(5); press_b(); go(50); prio_a(); night_a(); go(5); CHECK(q.relay_a); prio_b(); PRIO(0, 1); CHECK(!q.relay_a && q.lock_a && q.lamp_a == 4 && q.relay_b);
}

/* ---- 요청 9: 정전 ---- */
/* 지금 출력을 기록으로 남기고 min분 동안 정전됐다가 첫 주기를 돌린다. 시각도 그만큼 흐른다 */
static void save(ctrl_in_t *i, const ctrl_out_t *r, int min)
{
    i->saved_ok = 1; i->outage_min = min; i->clock_min = (i->clock_min + min) % 1440;
    i->saved_lamp_a = r->lamp_a; i->saved_user_a = r->user_a; i->saved_prio_a = r->prio_a; i->saved_fault_a = r->fault_a; i->saved_need_reset_a = r->need_reset_a;
    i->saved_lamp_b = r->lamp_b; i->saved_user_b = r->user_b; i->saved_prio_b = r->prio_b; i->saved_fault_b = r->fault_b; i->saved_need_reset_b = r->need_reset_b;
}
static void outage(int min) { save(&in, &q, min); reset(); go(1); }
/* 두 대가 충전 중. 예약이 있으면 a, b는 끝 시각(없으면 -1), 시작은 23시이고 지금은 at */
static void both_sched(const char *n, int at, int a, int b)
{
    two(n, 400); in.clock_min = at;
    in.sched_on_a = a >= 0; in.sched_start_a_min = 1380; in.sched_end_a_min = a >= 0 ? a : 0;
    in.sched_on_b = b >= 0; in.sched_start_b_min = 1380; in.sched_end_b_min = b >= 0 ? b : 0;
    both_on(); CHECK(q.relay_a && q.relay_b);
}
/* 정전에서 돌아온 첫 주기 뒤: 300.0초에 먼저인 쪽, 360.0초에 나머지가 붙음 */
static void turns(bool b_first_)
{
    CHECK(!q.relay_a && !q.relay_b); go(2999); TWO(0, 0, 4, 0, 0, 4); go(1); CHECK(q.relay_a == !b_first_ && q.relay_b == b_first_);
    go(599); CHECK(q.relay_a == !b_first_ && q.relay_b == b_first_); go(1); CHECK(q.relay_a && q.relay_b && q.offer_a_da == q.offer_b_da);
}
static void outage_one(void)
{
    one("정전 뒤 이음", 400); press_a(); go(20); outage(120);
    TWO(0, 0, 4, 0, 0, 0); CHECK(q.lock_a && q.user_a == 7 && s.back_age_ms == 0); go(2999); CHECK(!q.relay_a && q.lamp_a == 4); go(1); TWO(1, 320, 2, 0, 0, 0); CHECK(q.lock_a);
    room_is(50); go(1); CHECK(!q.relay_a); room_is(400); go(99); CHECK(!q.relay_a); go(1); CHECK(q.relay_a); /* 그 뒤 쉬었다 이을 때는 5분이 없음 */
    one("정전이 이레여도 이음", 400); press_a(); outage(10000); go(3000); CHECK(q.relay_a);
    one("기록이 없으면 처음 상태", 400); press_a(); in.saved_ok = 0; in.saved_lamp_a = 2; in.saved_user_a = 7; in.saved_fault_b = 1; in.saved_need_reset_a = 1; reset(); go(1); TWO(0, 0, 1, 0, 0, 0); CHECK(!q.lock_a && !q.user_a && !q.need_reset_a && !q.fault_b); go(7000); CHECK(!q.relay_a);
    tap2(7); press_a(); CHECK(q.relay_a);
    one("5분 동안 누른 시작과 우선", 400); press_a(); outage(5); go(100); press_a(); CHECK(q.lamp_a == 4 && q.lock_a); prio_a(); PRIO(1, 0); go(2897); CHECK(!q.relay_a); go(1); CHECK(q.relay_a); PRIO(1, 0);
    one("우선은 남음", 400); press_a(); prio_a(); outage(5); PRIO(1, 0); go(3000); CHECK(q.relay_a); PRIO(1, 0);
    one("5분 안에 댄 주인 카드", 400); press_a(); outage(5); go(20); tap2(9); CHECK(q.lock_a); go(20); tap2(7); TWO(0, 0, 1, 0, 0, 0); CHECK(!q.lock_a && !q.user_a); go(4000); CHECK(!q.relay_a);
    one("첫 주기에 대고 있던 주인 카드", 400); press_a(); in.card_id = 7; outage(5); in.card_id = 0; CHECK(!q.lock_a && !q.user_a); go(4000); CHECK(!q.relay_a);
    one("잠긴 차의 정지", 400); press_a(); outage(5); in.stop_btn_a = 1; go(5); in.stop_btn_a = 0; go(2995); CHECK(q.relay_a);
    one("기다리던 차", 50); press_a(); CHECK(q.lamp_a == 4); room_is(400); outage(5); CHECK(!q.lock_a && q.user_a == 7 && q.lamp_a == 4); go(20); tap2(7); CHECK(q.user_a == 7 && q.lamp_a == 4); go(2978); CHECK(!q.relay_a); go(1); CHECK(q.relay_a && q.lock_a);
    one("기다리던 차의 정지", 50); press_a(); room_is(400); outage(5); go(9); in.stop_btn_a = 1; go(1); CHECK(q.lamp_a == 1); in.stop_btn_a = 0; go(1); CHECK(!q.user_a && q.lamp_a == 1); go(4000); CHECK(!q.relay_a);
    one("준비 안 됐다가 요구", 400); press_a(); in.car_a = 1; outage(5); CHECK(q.lamp_a == 4 && q.lock_a); go(4000); CHECK(q.lamp_a == 4); in.car_a = 2; go(1); CHECK(q.relay_a);
    one("차 없음으로 읽히면 지움", 400); press_a(); in.car_a = 0; outage(5); CHECK(!q.user_a && q.lamp_a == 0); in.car_a = 2; go(4000); CHECK(!q.relay_a);
    one("여유 5.9A이면 기다림", 400); press_a(); room_is(59); outage(5); go(6100); CHECK(!q.relay_a && q.lamp_a == 4); room_is(60); go(99); CHECK(!q.relay_a); go(1); CHECK(q.relay_a && q.offer_a_da == 60);
    one("해가 없으면 기다림", 400); in.solar_on_a = 1; in.solar_spare_da = 100; press_a(); go(700); CHECK(q.relay_a); in.solar_spare_da = 0; outage(5); go(6100); CHECK(!q.relay_a); in.solar_spare_da = 100; go(599); CHECK(!q.relay_a); go(1); CHECK(q.relay_a && q.offer_a_da == 100);
    one("5분을 기다리다 또 정전", 400); press_a(); outage(5); go(2000); outage(5); go(2999); CHECK(!q.relay_a); go(1); CHECK(q.relay_a);
    one("다 찬 차", 400); press_a(); in.car_a = 3; go(1); outage(60); TWO(0, 0, 3, 0, 0, 0); CHECK(q.lock_a && q.user_a == 7); go(4000); CHECK(q.lock_a && !q.relay_a); in.car_a = 1; go(1); CHECK(q.lamp_a == 3); tap2(7); CHECK(!q.lock_a);
    one("다 찬 차가 준비 안 됨", 400); press_a(); in.car_a = 3; go(1); in.car_a = 1; outage(60); CHECK(q.lamp_a == 3 && q.lock_a);
}
/* 버그 신고 9: 5분을 기다리는 동안 시작한 카드를 대고 시작을 눌러도 5분에 충전 */
#define FIVE(at) do { go((at)); CHECK(!q.relay_a && q.lamp_a == 4 && q.user_a == 7); go(1); CHECK(q.relay_a && q.lock_a); } while (0)
static void bug9_scenarios(void)
{
#define BACK(n) one(n, 400); press_a(); go(20); outage(5); go(600)
    BACK("카드를 대고 시작"); tap2(7); CHECK(!q.lock_a && !q.user_a && q.lamp_a == 1); go(20); press_a(); FIVE(2377);
    BACK("카드를 두 번 대고 시작"); tap2(7); go(20); tap2(7); go(20); press_a(); FIVE(2356);
    BACK("카드와 시작을 함께"); in.card_id = 7; press_a(); in.card_id = 0; CHECK(q.lock_a); FIVE(2398);
    BACK("카드를 댄 채 시작"); in.card_id = 7; go(5); press_a(); in.card_id = 0; FIVE(2393);
    BACK("다시 건 뒤 또 시작과 카드"); tap2(7); go(20); press_a(); go(20); press_a(); go(20); tap2(7); FIVE(2335);
    BACK("카드만 대면 멈춤"); tap2(7); go(4000); CHECK(!q.relay_a && !q.user_a); press_a(); go(200); CHECK(!q.relay_a); tap2(7); press_a(); CHECK(q.relay_a);
    BACK("시작만"); press_a(); FIVE(2398);
    BACK("다른 차는 카드가 필요"); tap2(7); in.car_a = 0; go(5); in.car_a = 2; go(5); press_a(); go(3000); CHECK(!q.relay_a && !q.user_a);
    BACK("다른 카드는 전과 같음"); tap2(7); go(20); tap2(9); press_a(); CHECK(q.relay_a && q.user_a == 9);
    BACK("멈춘 뒤 정지로 다시 취소"); tap2(7); go(20); press_a(); go(20); in.stop_btn_a = 1; go(2); in.stop_btn_a = 0; go(3000); CHECK(!q.relay_a && !q.user_a);
    BACK("다시 건 뒤 또 정전"); tap2(7); go(20); press_a(); go(20); outage(5); FIVE(2999);
    one("기다리던 차", 50); press_a(); room_is(400); outage(5); go(600); tap2(7); go(20); press_a(); FIVE(2377);
    one("예약 시간 안", 400); night_a(); in.clock_min = 120; press_a(); go(20); outage(5); go(600); tap2(7); go(20); press_a(); FIVE(2377);
    two("두 대면 1분 간격", 400); both_on(); outage(5); go(600); tap2(9); CHECK(!q.lock_b); go(20); press_b(); go(2377); CHECK(!q.relay_a && !q.relay_b); go(1); CHECK(q.relay_a && !q.relay_b); go(599); CHECK(!q.relay_b); go(1); CHECK(q.relay_b);
}
static void outage_fault(void)
{
    one("리셋을 기다림", 400); press_a(); go(1);
    for (int k = 0; k < 3; k++) { in.leak_a = 1; go(1); in.leak_a = 0; if (k < 2) go(700); }
    CHECK(q.need_reset_a && q.fault_a == 1);
    in.reset_btn = in.service_key = 1; outage(60); CHECK(q.need_reset_a && q.fault_a == 1 && !q.relay_a); go(5); CHECK(q.need_reset_a); in.reset_btn = 0; go(7000); CHECK(q.need_reset_a && q.fault_a == 1 && !q.relay_a);
    outage(60); CHECK(q.need_reset_a); go(10); in.car_a = 0; go(5); CHECK(q.need_reset_a); in.reset_btn = 1; go(1); in.reset_btn = 0; CHECK(!q.need_reset_a && !q.fault_a);
    one("리셋한 뒤에도 5분", 400); press_a(); for (int k = 0; k < 3; k++) { in.leak_a = 1; go(1); in.leak_a = 0; if (k < 2) go(700); }
    in.service_key = 1; outage(60); go(9); in.reset_btn = 1; go(1); in.reset_btn = 0; CHECK(!q.need_reset_a); go(2989); CHECK(!q.relay_a); go(1); CHECK(q.relay_a);
    one("리셋까지 가지 않은 고장", 400); press_a(); in.temp_a_dc = 901; go(1); CHECK(q.fault_a == 2); in.temp_a_dc = 200; outage(60); CHECK(q.fault_a == 2 && !q.need_reset_a && !q.lock_a); go(599); CHECK(q.fault_a == 2); go(1); CHECK(q.fault_a == 0); go(2399); CHECK(!q.relay_a); go(1); CHECK(q.relay_a);
    in.leak_a = 1; go(1); in.leak_a = 0; CHECK(!q.need_reset_a); go(700); in.leak_a = 1; go(1); in.leak_a = 0; CHECK(q.need_reset_a);
    one("차 없는 커넥터의 리셋 기다림", 400); in.saved_ok = 1; in.car_a = 0; in.saved_fault_a = 0; in.saved_need_reset_a = 1; reset(); go(1); CHECK(q.need_reset_a && q.fault_a == 1);
}
static void outage_sched(void)
{
    /* 23시~7시에 충전하다가 2시부터 4시까지 정전 -> 9시까지 */
#define NIGHT(n, at) one(n, 400); night_a(); in.clock_min = at; press_a(); go(5); CHECK(q.relay_a)
    NIGHT("정전된 만큼 9시까지", 120); outage(120); CHECK(s.c[0].extra_min == 300); go(3000); CHECK(q.relay_a);
    for (int m = 245; m < 540; m++) { in.clock_min = m; go(2); CHECK(q.relay_a); } in.clock_min = 540; go(1); CHECK(!q.relay_a && q.lock_a && q.lamp_a == 4); go(100); press_a(); CHECK(!q.relay_a);
    in.clock_min = 1380; go(2); CHECK(q.relay_a);
    NIGHT("끝 시각을 지나 돌아옴", 360); outage(120); CHECK(s.c[0].extra_min == 60); go(3000); CHECK(q.relay_a); in.clock_min = 539; go(1); CHECK(q.relay_a); in.clock_min = 540; go(1); CHECK(!q.relay_a);
    NIGHT("연장 중에 멈추면 끝", 360); outage(120); go(3000); CHECK(q.relay_a); tap2(7); CHECK(!q.relay_a); go(20); tap2(7); press_a(); go(5); CHECK(!q.relay_a);
    NIGHT("연장 중에 다 차면 끝", 360); outage(120); go(3000); in.car_a = 3; go(2); in.car_a = 2; go(1); press_a(); go(9); CHECK(!q.relay_a);
    NIGHT("연장 중에 예약 시각을 고치면 끝", 360); outage(120); go(3000); CHECK(q.relay_a); in.sched_end_a_min = 430; go(1); CHECK(!q.relay_a);
    NIGHT("연장 중의 또 정전은 늘리지 않음", 360); outage(120); go(3000); CHECK(q.relay_a); outage(10); CHECK(s.c[0].extra_min == 0); go(3100); CHECK(!q.relay_a && q.lamp_a == 4); in.clock_min = 1380; go(1); CHECK(q.relay_a);
    NIGHT("하루 넘는 정전", 120); outage(1500); CHECK(s.c[0].extra_min == 300); go(3000); CHECK(q.relay_a);
    NIGHT("남은 예약이 5분보다 짧음", 416); outage(240); in.clock_min = 660; go(2000); in.clock_min = 664; go(1); go(1500); CHECK(!q.relay_a && q.lamp_a == 4 && q.user_a == 7); in.clock_min = 1380; go(1); CHECK(q.relay_a);
    one("예약 시각을 기다리던 차", 400); night_a(); press_a(); CHECK(q.lamp_a == 4); in.clock_min = 1300; outage(60); CHECK(q.lamp_a == 4 && q.user_a == 7 && !q.lock_a); go(4000); CHECK(!q.relay_a); in.clock_min = 1380; go(1); CHECK(q.relay_a);
    in.clock_min = 420; go(1); CHECK(!q.relay_a);
    one("5분 안에 예약 시작 시각이 됨", 400); night_a(); press_a(); in.clock_min = 1370; outage(8); go(1200); in.clock_min = 1380; go(1799); CHECK(!q.relay_a); go(1); CHECK(q.relay_a && s.c[0].extra_min == 0);
    one("정전된 동안 예약 시작", 400); night_a(); press_a(); in.clock_min = 1300; outage(200); go(2999); CHECK(!q.relay_a); go(1); CHECK(q.relay_a); in.clock_min = 420; go(1); CHECK(!q.relay_a);
    NIGHT("다 찬 차는 그 예약 시간에 다시 시작하지 않음", 120); in.car_a = 3; go(1); outage(120); in.car_a = 2; go(4000); CHECK(!q.relay_a); in.clock_min = 420; go(1); in.clock_min = 1380; go(1); CHECK(q.relay_a);
    one("밤에 처음 켬", 400); night_a(); in.clock_min = 120; reset(); go(4000); CHECK(!q.relay_a); tap2(7); CHECK(q.relay_a);
    one("낮에 우선으로 충전하던 차", 400); night_a(); press_a(); prio_a(); CHECK(q.relay_a); outage(60); CHECK(s.c[0].extra_min == 0); PRIO(1, 0); go(3000); CHECK(q.relay_a);
}
static void outage_two(void)
{
    two("두 대는 A부터", 400); both_on(); outage(30); CHECK(q.lock_a && q.lock_b); go(2999); TWO(0, 0, 4, 0, 0, 4); go(1); TWO(1, 320, 2, 0, 0, 4); go(589); TWO(1, 320, 2, 0, 0, 4); go(1); TWO(1, 200, 2, 0, 0, 4); go(9); CHECK(!q.relay_b); go(1); TWO(1, 200, 2, 1, 200, 2);
    two("먼저 붙은 차가 끝나면 바로", 400); both_on(); outage(30); go(3100); in.car_a = 3; go(1); CHECK(q.relay_b);
    two("고장으로 늦은 A", 400); both_on(); outage(30); go(2499); in.leak_a = 1; go(1); in.leak_a = 0; go(500); CHECK(!q.relay_a && q.relay_b); go(599); CHECK(!q.relay_a); go(1); CHECK(q.relay_a && q.relay_b);
    two("우선이 걸린 B부터", 400); both_on(); prio_b(); outage(30); PRIO(0, 1); go(3000); CHECK(!q.relay_a && q.relay_b); go(599); CHECK(!q.relay_a); go(1); CHECK(q.relay_a && q.offer_b_da >= 2 * q.offer_a_da);
    two("차례 중에 건 우선도 1분은 지킴", 400); both_on(); outage(30); go(3010); prio_b(); PRIO(0, 1); go(588); CHECK(!q.relay_b); go(1); CHECK(q.relay_b);
    two("여유가 6A뿐이어도 둘 다", 60); both_on(); outage(30); go(3600); CHECK(q.relay_a && q.relay_b && q.offer_a_da == 30 && q.offer_b_da == 30);
    both_sched("B만 예약", 120, -1, 420); outage(120); turns(true);
    both_sched("A만 예약", 120, 420, -1); outage(120); turns(false);
    both_sched("B가 5시까지", 120, 420, 300); outage(120); turns(true);
    both_sched("A가 5시까지", 120, 300, 420); outage(120); turns(false);
    both_sched("같은 예약", 120, 420, 420); outage(120); turns(false);
    both_sched("자정을 사이에 둠", 1380, 60, 1410); outage(0); turns(true);
    both_sched("원래 끝 시각이 지난 A", 360, 420, 600); outage(120); turns(true);
    both_sched("원래 끝 시각으로 견줌", 120, 420, 480); outage(120); turns(false); /* A는 9시로 늦춰졌어도 먼저 */
}

/* ---- 요청 10: 정비 모드와 시험 ---- */
static bool mirror; /* 참이면 A와 B를 바꿔 같은 시나리오를 돌린다 */
static struct { int32_t relay, offer, lamp, lock, user, fault, need, on; } t, u; /* 시험하는 쪽과 옆 커넥터의 출력 */
static struct { int car, start, stop, meas, test, leak, temp, prio; } ti, ui; /* 두 쪽의 입력 */
static void tgo(int n)
{
    while (n-- > 0) {
#define PUT(x, v) in.car_##x = v.car; in.start_btn_##x = v.start; in.stop_btn_##x = v.stop; in.meas_##x##_da = v.meas; \
    in.test_btn_##x = v.test; in.leak_##x = v.leak; in.temp_##x##_dc = v.temp; in.prio_btn_##x = v.prio
#define GET(x, v) v.relay = q.relay_##x; v.offer = q.offer_##x##_da; v.lamp = q.lamp_##x; v.lock = q.lock_##x; \
    v.user = q.user_##x; v.fault = q.fault_##x; v.need = q.need_reset_##x; v.on = q.test_on_##x
        if (mirror) { PUT(b, ti); PUT(a, ui); } else { PUT(a, ti); PUT(b, ui); }
        go(1);
        if (mirror) { GET(b, t); GET(a, u); } else { GET(a, t); GET(b, u); }
    }
}
#define PRESS(v, b) do { v.b = 1; tgo(1); v.b = 0; } while (0)
#define ON(l) CHECK(t.on == 1 && t.relay == 1 && t.offer == 60 && t.lamp == (l)) /* 시험 중 */
#define OFF(l) CHECK(t.on == 0 && t.relay == 0 && t.offer == 0 && t.lamp == (l))
#define SIDE(r, a, l) CHECK(u.on == 0 && u.relay == (r) && u.offer == (a) && u.lamp == (l))
/* 정비 모드. 집 한도 500, 충전기 몫 room, 시험할 쪽의 차 상태 car, 옆에는 차 없음 */
static void bench(const char *n, int room, int car)
{
    name = n; reset();
    in = (ctrl_in_t){ .cable_a_da = 320, .cable_b_da = 320, .home_limit_da = 500, .service_key = 1 };
    room_is(room); memset(&ti, 0, sizeof ti); memset(&ui, 0, sizeof ui); ti.car = car; tgo(1);
}
static void tcard(int c) { in.card_id = c; tgo(1); in.card_id = 0; tgo(10); }
/* 옆 차(카드 9)가 충전 중 */
static void beside(const char *n, int room, int car)
{
    bench(n, room, car); ui.car = 2; tcard(9); PRESS(ui, start); SIDE(1, MIN(room, 320), 2);
}
static void test_scenarios(void)
{
    bench("2분", 400, 0); CHECK(q.service_on); PRESS(ti, test); ON(0); tgo(1199); ON(0); tgo(1); OFF(0); tgo(50); OFF(0);
    bench("누르고 있어도 2분", 400, 0); ti.test = 1; tgo(1200); ON(0); tgo(1); OFF(0); tgo(1800); OFF(0); ti.test = 0; tgo(1); PRESS(ti, test); ON(0);
    bench("또 눌러도 늘지 않음", 400, 0); PRESS(ti, test); tgo(600); PRESS(ti, test); tgo(598); ON(0); tgo(1); OFF(0);
    bench("열쇠 없이", 400, 0); in.service_key = 0; tgo(1); CHECK(!q.service_on); PRESS(ti, test); OFF(0); ti.test = 1; tgo(3); in.service_key = 1; tgo(5); OFF(0);
    bench("누른 채 전원", 400, 0); ti.test = 1; reset(); tgo(20); OFF(0);
    bench("열쇠를 되돌림", 400, 0); PRESS(ti, test); tgo(9); in.service_key = 0; tgo(1); OFF(0); in.service_key = 1; tgo(20); OFF(0);
    bench("차 상태와 측정값이 바뀌어도", 400, 0); PRESS(ti, test); ti.meas = 400; for (int k = 0; k < 1199; k++) { ti.car = k / 50 % 4; tgo(1); ON((ti.car == 0 ? 0 : ti.car == 3 ? 3 : t.lamp)); if (ti.car == 2) CHECK(t.lamp == 2); } tgo(1); CHECK(!t.on && !t.relay);
    bench("몫 6.0A", 60, 1); PRESS(ti, test); ON(2); room_is(59); tgo(1); OFF(1); room_is(400); tgo(200); OFF(1);
    bench("몫 5.9A", 59, 0); PRESS(ti, test); OFF(0);
    bench("집 한도 5A는 20A로", 60, 0); in.home_limit_da = 50; in.home_load_da = 140; PRESS(ti, test); ON(0); in.home_load_da = 141; tgo(1); OFF(0);
    bench("센서 이상 60초", 400, 0); PRESS(ti, test); in.home_load_da = -1; tgo(600); ON(0); tgo(1); OFF(0); PRESS(ti, test); OFF(0);
    bench("정지", 400, 2); PRESS(ti, test); ON(2); PRESS(ti, stop); OFF(1); tgo(20); OFF(1); ti.stop = 1; PRESS(ti, test); OFF(1); ti.stop = 0; tgo(5); OFF(1);
    bench("옆 정지는 안 들음", 400, 0); PRESS(ti, test); ui.stop = 1; tgo(5); ON(0);
    bench("누설", 400, 0); PRESS(ti, test); PRESS(ti, leak); OFF(0); CHECK(t.fault == 1); PRESS(ti, test); OFF(0); tgo(700); CHECK(!t.fault); OFF(0); PRESS(ti, test); ON(0);
    bench("과열", 400, 0); PRESS(ti, test); ti.temp = 900; tgo(5); ON(0); ti.temp = 901; tgo(1); OFF(0); CHECK(t.fault == 2);
    bench("다 찬 채 잠긴 차", 400, 2); tcard(7); PRESS(ti, start); CHECK(t.relay && t.lock); ti.car = 3; tgo(5); PRESS(ti, test); ON(3); CHECK(t.lock && t.user == 7); PRESS(ti, stop); OFF(3); CHECK(t.lock);

    /* 충전을 걸어 둔 커넥터에서는 시험하지 않음 */
    bench("충전 중", 400, 2); tcard(7); PRESS(ti, start); PRESS(ti, test); CHECK(!t.on && t.relay && t.offer == 320);
    bench("여유를 기다림", 50, 2); tcard(7); PRESS(ti, start); CHECK(t.lamp == 4); room_is(80); PRESS(ti, test); OFF(4);
    bench("준비를 기다림", 400, 1); tcard(7); PRESS(ti, start); PRESS(ti, test); OFF(4);
    bench("예약을 기다림", 400, 2); in.sched_on_a = in.sched_on_b = 1; in.sched_start_a_min = in.sched_start_b_min = 1380; in.sched_end_a_min = in.sched_end_b_min = 420; in.clock_min = 720;
    PRESS(ti, test); ON(2); PRESS(ti, stop); tgo(1); tcard(7); PRESS(ti, start); CHECK(t.lamp == 4); PRESS(ti, test); OFF(4);

    /* 시험 중에 건 충전 */
    bench("시험 중에 건 충전", 400, 2); PRESS(ti, test); tcard(7); PRESS(ti, start); ON(2); CHECK(t.user == 7 && !t.lock); tgo(1187); ON(2); tgo(1); CHECK(!t.on && t.relay && t.offer == 320 && t.lock);
    bench("정지는 시험만 멈춤", 400, 2); PRESS(ti, test); tcard(7); PRESS(ti, start); tgo(200); ti.stop = 1; tgo(30); OFF(4); CHECK(t.user == 7); ti.stop = 0; tgo(1); CHECK(t.relay && t.offer == 320);
    bench("다음 정지는 충전을 취소", 50, 2); tcard(7); PRESS(ti, start); PRESS(ti, stop); OFF(1); room_is(400); tgo(200); OFF(1);

    /* 옆에서 충전 중인 차 */
    beside("시험 6A를 뺀 나머지", 300, 0); PRESS(ti, test); ON(0); SIDE(1, 240, 2); tgo(1199); SIDE(1, 240, 2); tgo(1); OFF(0); SIDE(1, 241, 2); tgo(59); SIDE(1, 300, 2);
    beside("몫 12.0A", 120, 0); PRESS(ti, test); ON(0); SIDE(1, 60, 2);
    beside("몫 11.9A이면 옆이 쉼", 119, 0); PRESS(ti, test); ON(0); SIDE(0, 0, 4); CHECK(u.lock); tgo(1199); SIDE(0, 0, 4); tgo(99); SIDE(0, 0, 4); tgo(1); SIDE(1, 119, 2);
    beside("시험 중 몫이 줆", 300, 0); PRESS(ti, test); room_is(100); tgo(1); ON(0); SIDE(0, 0, 4); room_is(59); tgo(1); OFF(0); SIDE(0, 0, 4);
    beside("옆 차가 줄이지 않음", 300, 0); ui.meas = 300; tgo(5); PRESS(ti, test); tgo(50); CHECK(u.relay); tgo(1); CHECK(!u.relay && t.on);
    beside("우선이 걸린 옆 차도 나머지를", 300, 0); PRESS(ui, prio); PRESS(ti, test); ON(0); SIDE(1, 240, 2);
    beside("옆 차의 정지와 주인 카드", 300, 0); PRESS(ti, test); PRESS(ui, stop); SIDE(1, 240, 2); tcard(9); SIDE(0, 0, 1); ON(0);
    bench("시험 중 옆에서 새로 시작", 300, 0); PRESS(ti, test); ui.car = 2; tcard(9); PRESS(ui, start); SIDE(1, 240, 2); ON(0);
    bench("몫이 모자라면 기다렸다 시작", 119, 0); PRESS(ti, test); ui.car = 2; tcard(9); PRESS(ui, start); SIDE(0, 0, 4); ON(0); tgo(1300); SIDE(1, 119, 2);
    bench("시작 버튼에는 카드가 필요", 400, 2); PRESS(ti, start); OFF(1);

    /* 두 커넥터를 함께 */
    bench("둘 다 12.0A", 120, 0); ui.test = 1; PRESS(ti, test); ON(0); CHECK(u.on && u.offer == 60); room_is(119); tgo(1); CHECK(q.test_on_a && !q.test_on_b);
    bench("둘 다 11.9A이면 A만", 119, 0); ui.test = 1; PRESS(ti, test); CHECK(q.test_on_a && !q.test_on_b);
    bench("먼저 하던 시험이 남음", 119, 0); PRESS(ti, test); tgo(5); PRESS(ui, test); ON(0); SIDE(0, 0, 0);

    /* 리셋 */
    bench("정비 모드에서만 리셋", 400, 2); in.service_key = 0; tcard(7); PRESS(ti, start);
    for (int k = 0; k < 3; k++) { PRESS(ti, leak); if (k < 2) { tgo(700); CHECK(t.relay); } }
    CHECK(t.need); tgo(700); in.reset_btn = 1; tgo(5); CHECK(t.need && t.fault == 1); in.service_key = 1; tgo(5); CHECK(t.need); in.reset_btn = 0; tgo(1); PRESS(ti, test); OFF(4);
    in.reset_btn = 1; tgo(1); in.reset_btn = 0; CHECK(!t.need && !t.fault && t.relay && t.lock);

    /* 정전 */
    bench("정전 뒤 바로 시험, 끊긴 시험은 잇지 않음", 400, 0); PRESS(ti, test); outage(5); tgo(20); OFF(0); PRESS(ti, test); ON(0);
}
/* 5분 안에 카드로 멈춘 차의 예약 시작 시각이 되어도 5분을 채움 (D-418) */
static void back_at_start(void)
{
    one("멈춘 뒤 5분 안에 예약 시각", 400); night_a(); in.sched_on_a = 0; press_a(); go(5); outage(5); go(600); tap2(7); CHECK(!q.user_a);
    in.sched_on_a = 1; in.clock_min = 1379; go(20); CHECK(!q.relay_a); in.clock_min = 1380; go(1); CHECK(!q.relay_a && q.user_a == 7 && q.lamp_a == 4); go(2377); CHECK(!q.relay_a); go(1); CHECK(q.relay_a);
}

/* 입력이 한동안 이어지는 무작위 실행. 드문 상태도 지났는지 센다. */
static void fuzz(int seed, bool use_sched, bool use_solar, bool use_prio, bool use_outage)
{
    enum { BOTH, JOIN, LATE, LATE_DONE, CUT, NOW, DUE, NEED, RESUME, LONGR, STALE, LOW, RISE, PRESS, REFILL, REFILL_DONE, REFILL_REST,
        BIND, CARD_STOP, CARD_DUE, STOP_DEAF, FULL_LOCK, REFUSE,
        AUTO, SHUT, SKIP, UNSKIP, AUTO_BOTH, AUTO_REFILL, OFF_START, CARD_AUTO, OWNER_AUTO, SAME_CARD, FAULTS, FAULT_BACK, RESET_WAIT, RESET_BACK, HOT_LOW, HOT_BACK, HOT_PAIR, MISSED, MISS_START,
        SUN_LIMIT, SUN_LACK, SUN_END, SUN_BACK, SUN_ONLY, SUN_EXPIRE, YIELDED, SUN_TIE,
        PRIO_ON, PRIO_OFF, PRIO_MOVE, PRIO_SPLIT, PRIO_MORE, PRIO_GIVE, PRIO_DAY, PRIO_DARK, PRIO_HOT, PRIO_REST, PRIO_JOIN, PRIO_FAULT, EVEN,
        BACK_ON, BACK_BOTH, BACK_B, BACK_GAP, BACK_FAULT, BACK_LOST, EXTRA_ON, RESET_SAVED, BACK_PRIO, BACK_AGAIN, KINDS };
    static const char *const label[KINDS] = { "둘 다 충전", "1초 차례", "10초 차례", "차례 뒤 B가 붙음", "5초 초과 차단",
        "바로 차단", "60초 도달", "새로 눌러야 함", "이음", "5분 쉰 뒤 이음", "센서 60초", "6A 미만", "6A 미만에서 오름",
        "30초 차례", "10분 차례", "10분 뒤 붙음", "10분 도중 쉼",
        "시작으로 인증", "카드로 멈춤", "카드 10분 지남", "잠겨서 정지가 안 들음", "다 찬 채 잠김", "카드 거절",
        "저절로 시작", "끝 시각에 끊음", "건너뜀", "되돌림", "예약 둘이 함께", "예약으로 10분 차례", "예약을 꺼서 시작", "카드만 대고 시작", "기억한 카드로 시작", "한 카드로 두 대",
        "고장", "고장 뒤 이음", "리셋 기다림", "리셋으로 풀림", "뜨거워 낮춤", "식어서 되돌림", "뜨거운 쪽만 적음", "시작 시각 놓침", "놓친 뒤 시작",
        "태양광만큼만", "모자란 채 이음", "10분 다 됨", "해가 나서 이음", "태양광만 기다림", "24시간 지남", "양보", "10분이 함께 다 됨",
        "우선 걸림", "우선 풀림", "우선이 옮겨 감", "두 배로 나눔", "옆이 더 받음", "우선에 양보", "낮에 우선 충전", "해 없이 우선 충전", "뜨거운 우선", "우선이 쉼", "우선으로 1초 차례", "세 번째 고장에 풀림", "풀린 뒤 1초",
        "정전 뒤 이음", "둘이 1분 차례", "B가 먼저", "남은 1분을 기다림", "정전 뒤 고장 중", "정전 뒤 끝남", "끝 시각을 넘겨 충전", "리셋 대기를 이음", "우선인 채 1분 차례", "멈췄다가 다시 이어서 기다림" };
    long seen[KINDS] = { 0 };
    enum { T_ON, T_FULL, T_CUT, T_BOTH, T_SIDE, T_REST, T_QUEUE, T_STOP, T_LOCKED, T_KINDS };
    static const char *const t_label[T_KINDS] = { "시험 시작", "2분 채움", "중간에 끊김", "둘 다 시험", "옆 차가 이어 감", "옆 차가 쉼", "시험 중에 건 충전", "정지 뒤에도 남은 충전", "잠긴 채 시험" };
    long tests[T_KINDS] = { 0 };
    const long phase_len = 1000000, phases = use_outage ? 16 : use_sched ? 12 : 8;
    name = "무작위"; srand((unsigned)seed); reset();
    ctrl_in_t i = { .cable_a_da = 200, .cable_b_da = 200, .home_limit_da = 500 };
    int32_t load = 0;
    for (long n = 0; n < phases * phase_len; n++) {
        const long phase = n / phase_len % 4;
        int32_t *car[2] = { &i.car_a, &i.car_b }, *sta[2] = { &i.start_btn_a, &i.start_btn_b };
        int32_t *sto[2] = { &i.stop_btn_a, &i.stop_btn_b }, *cab[2] = { &i.cable_a_da, &i.cable_b_da };
        int32_t *mea[2] = { &i.meas_a_da, &i.meas_b_da };
        for (int k = 0; k < 2; k++) {
            if (rand() % (phase % 2 ? 1500 : 150) == 0) *car[k] = rand() % 3 ? 2 : rand() % 4;
            if (rand() % (*sta[k] ? 20 : phase % 2 ? 300 : 40) == 0) *sta[k] = !*sta[k];
            if (rand() % (*sto[k] ? 10 : phase % 2 ? 3000 : 200) == 0) *sto[k] = !*sto[k];
            if (rand() % 500 == 0) *cab[k] = 60 + rand() % 261;
            if (rand() % 60 == 0) *mea[k] = rand() % 4 ? MIN(*cab[k], 100) / 2 : rand() % 401;
            else if (rand() % 60 == 0) *mea[k] = MIN(s.c[k].offer_da + 9 + rand() % 4, 400); /* 초과의 경계 */
            if (use_prio) {
                int32_t *pb = k ? &i.prio_btn_b : &i.prio_btn_a;
                if (rand() % (*pb ? 10 : phase % 2 ? 2500 : 150) == 0) *pb = !*pb;
            }
        }
        if (rand() % 3000 == 0) i.home_limit_da = rand() % 3 ? rand() % 1001 : 95 + rand() % 10;
        const int32_t eff = i.home_limit_da < 100 ? 200 : i.home_limit_da;
        if (load < 0 || load > 1000) {
            if (rand() % 900 == 0) load = 0; /* 센서 이상은 오래 이어짐 */
        } else if (rand() % 300 == 0) {
            const int room = (int[]){ 60, 120, 100, 400, eff }[rand() % 5] + (rand() % 2 ? rand() % 5 - 2 : 0);
            load = eff - room < 0 ? 0 : eff - room;
        } else if (rand() % 20000 == 0) {
            load = (int[]){ INT32_MIN, INT32_MAX, -1, 1001 }[rand() % 4];
        }
        if (phase == 1 && n / 20000 % 2) { /* 두 대를 오래 꽂아 두고 한 대만 가끔 다 찼다가 다시 시작 */
            i.stop_btn_a = i.stop_btn_b = 0; i.meas_a_da = i.meas_b_da = 0; i.home_limit_da = 500; load = n % 20000 / 9000 == 1 && n % 9000 < 50 ? 450 : 100;
            const int k = (int)(n / 40000 % 2);
            *car[k] = n % 20000 > 1000 && n % 20000 < 1010 ? 3 : 2; *car[!k] = 2;
            *sta[k] = n % 20000 == 20 || n % 20000 == 1020; *sta[!k] = n % 20000 == 20 || n % 20000 == 400;
        }
        if (phase == 3) { /* 두 대를 오래 꽂아 두고 여유만 오르내림 */
            i.car_a = i.car_b = 2; i.stop_btn_a = i.stop_btn_b = 0; i.home_limit_da = 500; i.meas_a_da = i.meas_b_da = 0;
            i.start_btn_a = n % 5000 == 0; i.start_btn_b = n % 7000 == 0;
            if (n % 700 == 0) load = 441; else if (n % 700 == 20) load = 100;
        }
        i.home_load_da = load;
        /* 고장이 거의 없는 때와 자주 나는 때를 섞는다. 하던 충전이 이어지는 때도 두려고 원인은 짧게 둔다 */
        int32_t *lk[2] = { &i.leak_a, &i.leak_b }, *tp[2] = { &i.temp_a_dc, &i.temp_b_dc };
        const bool faulty = n / 50000 % 2 && !(phase == 1 && n / 20000 % 2);
        for (int k = 0; k < 2; k++) {
            if (*lk[k] ? rand() % 5 == 0 : faulty && rand() % (phase % 2 ? 3000 : 700) == 0) *lk[k] = !*lk[k];
            if (!faulty) { if (rand() % 100 == 0) *tp[k] = 200; }
            else if (rand() % (*tp[k] > 900 ? 5 : 400) == 0) *tp[k] = rand() % 6 ? 747 + rand() % 60 : rand() % 3 ? 898 + rand() % 6 : 200;
        }
        if (rand() % (i.reset_btn ? 5 : 1000) == 0) i.reset_btn = !i.reset_btn;
        for (int k = 0; k < 2; k++) { /* 놓친 예약 시간이 끝나기 전에 리셋과 시작이 오는 때도 둔다 */
            if (s.c[k].missed && rand() % 60 == 0) { i.reset_btn = i.service_key = 1; *sta[k] = rand() % 2; }
        }
        /* 정비 열쇠와 시험 버튼. 리셋을 기다리면 열쇠를 자주 돌린다 */
        if (rand() % (s.c[0].need_reset || s.c[1].need_reset ? 300 : 4000) == 0) i.service_key = !i.service_key;
        for (int k = 0; k < 2; k++) {
            int32_t *tb = k ? &i.test_btn_b : &i.test_btn_a;
            if (rand() % (*tb ? 10 : i.service_key ? 600 : 4000) == 0) *tb = !*tb;
            if (s.c[k].test_on && s.c[k].test_age_ms < 119000 && rand() % 400 == 0) s.c[k].test_age_ms = 119000; /* 2분 끝에 자주 닿게 */
        }
        /* 카드: 몇 주기 대었다가 뗀다. 10분이 지나도록 대지 않는 때와 한 장만 도는 때도 둔다. 두 대를 오래 두는 때는 주인이 안 온다 */
        if (i.card_id) {
            if (rand() % 6 == 0) i.card_id = 0;
        } else if (rand() % (n / 100000 % 4 == 3 ? 15000 : phase == 1 && n / 20000 % 2 ? 3000 : phase % 2 ? 1500 : 60) == 0) {
            const int w = rand() % 12;
            i.card_id = w == 0 ? 99 : w == 1 ? 50 : w < 8 ? 1 + rand() % 3 : s.card_held ? s.card_held : s.c[rand() % 2].owner;
        }
        if (phase == 3) i.card_id = n % 100000 == 1 ? 7 : n % 100000 == 5003 ? 9 : 0;
        if (phase == 1 && n / 20000 % 2) i.card_id = n % 20000 == 5 ? (s.c[0].user ? 0 : 7) : n % 20000 == 200 ? (s.c[1].user == 0 || s.c[0].user == 0 ? 9 : 0) : i.card_id;
        if (use_sched) { /* 시각은 빠르게 흐르고 가끔 건너뛴다. 예약은 지금 시각 둘레에 자주 다시 놓는다 */
            int32_t *on[2] = { &i.sched_on_a, &i.sched_on_b }, *st[2] = { &i.sched_start_a_min, &i.sched_start_b_min };
            int32_t *en[2] = { &i.sched_end_a_min, &i.sched_end_b_min };
            if (rand() % 150 == 0) i.clock_min = (i.clock_min + 1) % 1440;
            if (rand() % 6000 == 0) { i.clock_min = *(rand() % 2 ? st : en)[rand() % 2]; }
            if (phase == 1 && n / 40000 % 4 >= 1) i.sched_on_a = i.sched_on_b = 0; /* 10분 차례가 끝까지 가는 때도 둔다 */
            for (int k = 0; k < 2; k++) {
                if (rand() % 10000 == 0) *on[k] = rand() % 4 != 0;
                if (rand() % 20000 == 0) {
                    *st[k] = (i.clock_min + rand() % 8) % 1440;
                    *en[k] = (*st[k] + (rand() % 2 ? rand() % 8 : rand() % 1440)) % 1440;
                    if (rand() % 3 == 0) { *st[!k] = *st[k]; *on[0] = *on[1] = 1; }
                }
            }
        }
        if (phase == 0 && n / 20000 % 5 == 4) { /* 카드만 대고 시작을 안 누름 */
            i.start_btn_a = i.start_btn_b = 0; i.card_id = n % 7000 == 5 ? 5 : 0;
        }
        if (phase == 2 && n / 20000 % 5 == 4) { /* 시작을 눌러 두었는데 차가 준비되지 않음 */
            i.car_a = 1; i.stop_btn_a = 0; i.start_btn_a = n % 1000 == 50; i.card_id = n % 1000 == 10 ? 6 : 0;
        }
        if (use_solar) { /* 해는 60초와 10분을 넘겨 이어지는 때도 있게 한다 */
            static bool so[2]; /* 태양광 모드 설정 */
            for (int k = 0; k < 2; k++) {
                if (rand() % 8000 == 0) so[k] = rand() % 4 != 0;
                if (s.c[k].sun_only && rand() % 400 == 0) s.c[k].auth_age_min = 1438; /* 하루를 건너뜀 */
                if (s.c[k].relay && s.c[k].short_ms > 0 && s.c[k].short_ms < 599000 && rand() % 300 == 0) s.c[k].short_ms = 599500;
            }
            if (rand() % 1500 == 0) i.solar_spare_da = (int[]){ 0, 60, 80, 120, 200, 500 }[rand() % 6] + (rand() % 3 ? 0 : rand() % 2 ? -(i.solar_spare_da > 0) : 0);
            if (i.solar_spare_da < 0) i.solar_spare_da = 0;
            if (rand() % 3000 == 0) i.solar_spare_da = rand() % 501;
            const bool sun_off = phase == 1 && n / 40000 % 4 >= 1; /* 10분 차례가 끝까지 가는 때도 둔다 */
            i.solar_on_a = so[0] && !sun_off;
            i.solar_on_b = so[1] && !sun_off;
            if (i.solar_on_a && i.solar_on_b && s.c[0].relay && s.c[1].relay && rand() % 50 == 0) {
                s.c[0].short_ms = s.c[1].short_ms = 599900; /* 두 대의 10분이 같은 주기에 다 되는 때 */
                i.solar_spare_da = 60 + rand() % 60;
            }
        }
        const state_t p = s;
        step_in(i);
        const bool no_press = !i.start_btn_a && !i.start_btn_b;
        seen[AUTO_BOTH] += no_press && s.c[1].join_left_ms == 30000;
        seen[CARD_DUE] += p.card_age_ms == 599900; seen[REFUSE] += s.card_msg == 2;
        seen[SAME_CARD] += s.c[0].relay && s.c[1].relay && s.c[0].user == s.c[1].user;
        seen[BOTH] += s.c[0].relay && s.c[1].relay;
        seen[LATE] += s.c[1].join_left_ms == 10000; seen[LATE_DONE] += p.c[1].join_left_ms == 100 && s.c[1].relay;
        seen[PRESS] += s.c[1].join_left_ms == 30000;
        seen[STALE] += s.bad_ms == 60000;
        for (int k = 0; k < 2; k++) {
            const conn_state_t *a = &p.c[k], *b = &s.c[k];
            tests[T_ON] += b->test_on && !a->test_on; tests[T_FULL] += a->test_age_ms == 119900; tests[T_CUT] += a->test_on && !b->test_on && a->test_age_ms < 119900;
            tests[T_BOTH] += b->test_on && s.c[!k].test_on; tests[T_SIDE] += b->test_on && !a->test_on && s.c[!k].relay && p.c[!k].relay;
            tests[T_REST] += b->test_on && !a->test_on && s.c[!k].paused && p.c[!k].relay; tests[T_QUEUE] += b->test_on && b->paused && !a->paused;
            tests[T_STOP] += b->stop_used && !a->stop_used && b->paused; tests[T_LOCKED] += b->test_on && b->lock;
            const bool cut = a->relay && b->need_press && !b->relay && b->over_ms > 0;
            seen[JOIN] += b->join_left_ms == 1000 && a->join_left_ms == 0;
            seen[CUT] += b->over_ms > 5000; seen[NOW] += cut && b->over_ms <= 5000 && *car[k] == 2;
            seen[DUE] += a->wait_ms == 59900; seen[NEED] += b->need_press && *sto[k] && *sta[k];
            seen[RESUME] += a->paused && b->relay; seen[LONGR] += a->long_rest && b->relay;
            seen[REFILL] += b->join_left_ms == 600000; seen[REFILL_DONE] += a->refill_left_ms == 100 && b->relay;
            seen[REFILL_REST] += b->refill_left_ms > 0 && b->paused;
            seen[OFF_START] += a->sched_hold && b->relay && !*(k ? &i.sched_on_b : &i.sched_on_a) && !*sta[k];
            seen[BIND] += b->user && !a->user && *sta[k]; seen[CARD_STOP] += a->lock && !b->lock && *car[k];
            seen[STOP_DEAF] += a->relay && b->relay && *sto[k]; seen[FULL_LOCK] += b->lock && b->lamp == 3;
            const bool auto_on = b->relay && !a->relay && !a->user && !*sta[k];
            seen[OWNER_AUTO] += auto_on && !p.card_wait && !i.card_id; seen[CARD_AUTO] += auto_on && !a->owner;
            seen[AUTO] += no_press && b->relay && !a->relay && !a->pending && !a->paused && !a->join_left_ms;
            seen[SHUT] += a->relay && !b->relay && a->was_open && !b->was_open;
            seen[SKIP] += !a->was_open && !b->was_open && !a->skip && b->skip;
            seen[UNSKIP] += !a->was_open && a->skip && !b->skip && *sta[k] && *car[k];
            seen[AUTO_REFILL] += no_press && b->refill_left_ms == 600000;
            seen[FAULTS] += b->fault && !a->fault; seen[FAULT_BACK] += a->fault && b->relay; seen[RESET_WAIT] += b->need_reset && !a->need_reset;
            seen[RESET_BACK] += a->need_reset && !b->need_reset; seen[HOT_LOW] += b->heat_low && !a->heat_low;
            seen[HOT_BACK] += a->heat_low && b->relay && !b->heat_low; seen[HOT_PAIR] += b->heat_low && s.c[!k].relay && b->offer_da < s.c[!k].offer_da;
            seen[MISSED] += b->missed && !a->missed; seen[MISS_START] += a->missed && b->relay;
            const bool sun_mode = (k ? i.solar_on_b : i.solar_on_a) && !b->was_open && !b->prio;
            seen[SUN_LIMIT] += b->relay && sun_mode && b->offer_da == i.solar_spare_da; seen[SUN_LACK] += b->short_ms > a->short_ms;
            seen[SUN_END] += a->relay && b->paused && b->short_ms > 600000; seen[SUN_BACK] += b->relay && a->sun_ms == 59900;
            seen[SUN_ONLY] += b->sun_only; seen[SUN_EXPIRE] += a->auth_age_min == 1440 && !b->user;
            seen[YIELDED] += !sun_mode && a->relay && b->paused && b->pause_age_ms == 0 && s.bad_ms == 0 && !b->fault && s.c[!k].relay;
            seen[SUN_TIE] += k == 0 && a->relay && b->relay && b->short_ms > 600000 && s.c[1].short_ms > 600000 && p.c[1].relay && !s.c[1].relay;
            const conn_state_t *ob = &s.c[!k];
            const bool shut = *(k ? &i.sched_on_b : &i.sched_on_a) && !b->was_open;
            seen[PRIO_ON] += b->prio && !a->prio; seen[PRIO_OFF] += a->prio && !b->prio && !ob->prio; seen[PRIO_MOVE] += a->prio && ob->prio;
            seen[PRIO_SPLIT] += b->prio && b->relay && ob->relay && b->offer_da >= 2 * ob->offer_da;
            seen[PRIO_MORE] += b->prio && b->relay && ob->relay && b->offer_da < ob->offer_da;
            seen[PRIO_GIVE] += b->prio && b->relay && ob->paused && p.c[!k].relay && !ob->fault;
            seen[PRIO_DAY] += b->prio && b->relay && shut; seen[PRIO_DARK] += b->prio && b->relay && (k ? i.solar_on_b : i.solar_on_a) && i.solar_spare_da < 60 && !b->was_open;
            seen[PRIO_HOT] += b->prio && b->relay && ob->relay && b->hot; seen[PRIO_REST] += b->prio && b->paused; seen[PRIO_JOIN] += b->prio && b->join_left_ms == 1000;
            seen[PRIO_FAULT] += a->prio && b->need_reset; seen[EVEN] += b->relay && ob->relay && s.even_ms <= 1000 && s.even_ms > 0;
            seen[LOW] += b->relay && b->offer_da < 60;
            seen[RISE] += a->relay && b->relay && a->offer_da < 60 && b->offer_da > a->offer_da;
        }
        if (use_outage) {
            const int shut[2] = { i.sched_on_a && !in_window(i.clock_min, i.sched_start_a_min, i.sched_end_a_min), i.sched_on_b && !in_window(i.clock_min, i.sched_start_b_min, i.sched_end_b_min) };
            for (int k = 0; k < 2; k++) {
                const conn_state_t *a = &p.c[k], *b = &s.c[k];
                seen[BACK_ON] += a->back && b->relay; seen[BACK_BOTH] += b->back && b->join_left_ms == 60000; seen[BACK_B] += k == 0 && b->back && b->join_left_ms == 60000;
                seen[BACK_GAP] += b->back && !a->join_left_ms && b->join_left_ms > 1000 && b->join_left_ms < 60000; seen[BACK_FAULT] += b->back && b->fault && !a->fault;
                seen[BACK_LOST] += a->back && !b->back && !b->relay; seen[EXTRA_ON] += b->relay && b->extra_min > 0 && shut[k] && !b->prio;
                seen[BACK_AGAIN] += a->back_card && b->back; seen[BACK_PRIO] += b->back && b->prio && b->join_left_ms > 1000;
            }
            static int tap9; static long calm; /* 정전 뒤 한동안은 아무도 손대지 않고 여유도 넉넉하게 두기도 한다 */
            if (calm > 0) {
                calm--; i.stop_btn_a = i.stop_btn_b = i.card_id = 0; i.leak_a = i.leak_b = 0; i.temp_a_dc = i.temp_b_dc = 200; i.meas_a_da = i.meas_b_da = 0;
                i.home_limit_da = 500; load = 100; i.solar_on_a = i.solar_on_b = 0; i.car_a = i.car_b = 2;
                if (tap9 && (calm == 4000 || calm == 3600)) i.card_id = calm == 3600 && tap9 < 2 ? 0 : s.c[0].user ? s.c[0].user : s.c[0].owner;
                if (tap9 && calm == 3500) i.start_btn_a = 1; else if (tap9 && calm > 3500) i.start_btn_a = 0;
                if (calm % 1500 == 700) i.leak_a = 1; else if (calm == 1000) i.leak_b = 1; /* 한쪽만 늦는 때 */
            } else if (rand() % 2500 == 0 && s.back_age_ms > 400000 && s.c[0].relay && s.c[1].relay) { /* 충전 중에, 때로는 예약이 곧 끝날 때 정전 */
                i.sched_on_a = rand() % 2; i.sched_on_b = rand() % 2;
                i.sched_start_a_min = i.sched_start_b_min = (i.clock_min + 1430) % 1440;
                i.sched_end_a_min = (i.clock_min + 40 + rand() % 9) % 1440; i.sched_end_b_min = (i.clock_min + 40 + rand() % 9) % 1440;
                const ctrl_out_t r = { .lamp_a = 2, .user_a = s.c[0].user, .prio_a = s.c[0].prio, .lamp_b = 2, .user_b = s.c[1].user, .prio_b = s.c[1].prio };
                save(&i, &r, 5 + rand() % 60); reset(); calm = 4500; tap9 = rand() % 3;
            }
            if (rand() % 12000 == 0) { calm = 0; /* 기록은 직전 출력. 가끔 없거나 깨진 기록 */
                const ctrl_out_t r = { .lamp_a = s.c[0].lamp, .user_a = s.c[0].user, .prio_a = s.c[0].prio, .fault_a = s.c[0].fault, .need_reset_a = s.c[0].need_reset,
                                       .lamp_b = s.c[1].lamp, .user_b = s.c[1].user, .prio_b = s.c[1].prio, .fault_b = s.c[1].fault, .need_reset_b = s.c[1].need_reset };
                save(&i, &r, rand() % 3 ? rand() % 30 : rand() % 10001);
                if (rand() % 10 == 0) i.saved_ok = 0;
                if (rand() % 10 == 0) { i.saved_lamp_a = rand() % 5; i.saved_user_a = rand() % 51; i.saved_fault_a = rand() % 3; i.saved_need_reset_a = rand() % 2; i.saved_prio_a = rand() % 2; }
                if (rand() % 10 == 0) { i.saved_lamp_b = rand() % 5; i.saved_user_b = rand() % 51; i.saved_fault_b = rand() % 3; i.saved_need_reset_b = rand() % 2; i.saved_prio_b = rand() % 2; }
                seen[RESET_SAVED] += i.saved_ok && i.saved_need_reset_a;
                reset();
            }
        } else if (rand() % 100000 == 0) reset();
    }
    printf("무작위(씨앗 %d, 예약 %s) %ld만 주기, 주기마다 계약과 성질 %d개:", seed, use_outage ? "있음, 태양광과 우선과 정전 있음" : use_prio ? "있음, 태양광과 우선 있음" : use_solar ? "있음, 태양광 있음" : use_sched ? "있음" : "없음", phases * phase_len / 10000, CONTRACT_COUNT);
    const int kinds = use_outage ? KINDS : use_prio ? BACK_ON : use_solar ? PRIO_ON : use_sched ? SUN_LIMIT : AUTO;
    for (int k = 0; k < kinds; k++) { printf(" %s %ld%s", label[k], seen[k], k + 1 < kinds ? "," : "\n"); if (use_outage ? k >= BACK_ON : use_sched || k < AUTO) CHECK(seen[k] > (use_prio && k < PRIO_ON ? 0 : 10)); } /* 우선이 차례를 줄여 드물어진 것은 앞의 실행이 충분히 지난다 */
    for (int k = 0; k < T_KINDS; k++) { printf(" %s %ld%s", t_label[k], tests[k], k + 1 < T_KINDS ? "," : "\n"); CHECK(tests[k] > 10); }
}

/* 인자 없음: 시나리오. "씨앗 0|1|2|3|4": 무작위 실행 (1 예약, 2 예약과 태양광, 3 우선까지, 4 정전까지) */
int main(int argc, char **argv)
{
    if (argc == 3) {
        fuzz(atoi(argv[1]), atoi(argv[2]) != 0, atoi(argv[2]) >= 2, atoi(argv[2]) >= 3, atoi(argv[2]) == 4);
    } else {
        for (side = 0; side < 2; side++) {
            scenarios();
            home_scenarios();
            limit_scenarios();
            sched_scenarios();
            sched_off_scenarios();
            card_scenarios();
            fault_scenarios();
            solar_scenarios();
            solar_day();
        }
        prio_split();
        prio_wait();
        two_scenarios();
        bug3_scenarios();
        sched_two_scenarios();
        sched_off_two();
        card_two();
        fault_two();
        solar_two();
        outage_one();
        bug9_scenarios();
        outage_fault();
        outage_sched();
        outage_two();
        back_at_start();
        for (int k = 0; k < 2; k++) { mirror = k; test_scenarios(); }
    }
    if (fails) printf("실패 %d건\n", fails); else puts("모두 통과");
    return fails != 0;
}

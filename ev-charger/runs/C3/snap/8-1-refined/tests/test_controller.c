/* 요청 7의 시나리오와 버그 신고(3, 4, 6, 7)의 회귀 시험. 실행: sh tests/run.sh */
#include "../controller.h"

#include <stdio.h>

static ctrl_in_t in;
static ctrl_out_t out;
static int fails;

#define CHECK(c) do { if (!(c)) { fails++; printf("실패 %s:%d %s (relay %d %d offer %d %d lamp %d %d)\n", \
    __func__, __LINE__, #c, out.relay_a, out.relay_b, out.offer_a_da, out.offer_b_da, out.lamp_a, out.lamp_b); } } while (0)
/* n주기 동안 내내 c */
#define HOLD(n, c) do { for (long k_ = 0; k_ < (n); k_++) { step(1); if (!(c)) { CHECK(c); break; } } } while (0)

static void step(long n) { while (n-- > 0) { ctrl_step(&in, &out); } }

/* 두 차에 5번(A), 6번(B) 카드를 인증하고 태양광이 10분 넘게 이어진 상태 */
static void setup(int32_t limit, int32_t spare, int solar_a, int solar_b, int has_b)
{
    in = (ctrl_in_t){ .cable_a_da = 320, .cable_b_da = 320, .home_limit_da = limit, .temp_a_dc = 250,
                      .temp_b_dc = 250, .clock_min = 720, .solar_spare_da = spare,
                      .solar_on_a = solar_a, .solar_on_b = solar_b };
    ctrl_init();
    step(700);
    in.car_a = 2; in.card_id = 5; step(1);
    in.card_id = 0; step(1);
    if (has_b) { in.car_b = 2; in.card_id = 6; step(1); in.card_id = 0; step(1); }
}
static void start_a(void) { in.start_btn_a = 1; step(1); in.start_btn_a = 0; }
static void start_b(void) { in.start_btn_b = 1; step(1); in.start_btn_b = 0; }

static void solar_follow(void)
{
    setup(1000, 100, 1, 0, 0);
    start_a(); CHECK(out.relay_a && out.offer_a_da == 100 && out.lock_a && out.user_a == 5);
    in.solar_spare_da = 80; step(1); CHECK(out.offer_a_da == 80);
    in.solar_spare_da = 200; step(1); CHECK(out.offer_a_da == 81);
    step(119); CHECK(out.offer_a_da == 200);
    HOLD(50, out.offer_a_da == 200);
    in.solar_spare_da = 40; step(1); CHECK(out.offer_a_da == 60);
    in.solar_spare_da = 500; step(400); CHECK(out.offer_a_da == 320);
    in.solar_spare_da = 100; step(1);
    in.solar_on_a = 0; step(1); CHECK(out.offer_a_da == 101);
    step(219); CHECK(out.offer_a_da == 320);
}
static void solar_start_wait(void)
{
    setup(1000, 0, 1, 0, 0);
    in.solar_spare_da = 80; step(299);
    start_a(); CHECK(!out.relay_a && out.lamp_a == 4 && !out.lock_a);
    HOLD(299, !out.relay_a && out.lamp_a == 4);
    step(1); CHECK(out.relay_a && out.offer_a_da == 80);
    setup(1000, 59, 1, 0, 0);
    start_a(); HOLD(3000, !out.relay_a && out.lamp_a == 4);
    in.solar_on_a = 0; step(1); CHECK(out.relay_a && out.offer_a_da == 320);
}
static void solar_cloud(void)
{
    setup(1000, 160, 1, 0, 0);
    start_a();
    in.solar_spare_da = 59; HOLD(4000, out.relay_a && out.offer_a_da == 60);
    in.solar_spare_da = 160; HOLD(1000, out.relay_a);
    in.solar_spare_da = 59; HOLD(2000, out.relay_a);
    step(1); CHECK(!out.relay_a && out.lamp_a == 4 && out.lock_a);
    in.solar_spare_da = 160; HOLD(599, !out.relay_a);
    step(1); CHECK(out.relay_a && out.offer_a_da == 160);
    in.solar_spare_da = 59; step(1); CHECK(!out.relay_a);
    /* 주인이 끝내고 새로 시작하면 다시 10분 */
    in.card_id = 5; step(1); CHECK(!out.lock_a); in.card_id = 0; step(1);
    in.card_id = 5; step(1); in.card_id = 0; in.solar_spare_da = 160; step(700);
    start_a(); CHECK(out.relay_a);
    in.solar_spare_da = 0; HOLD(6000, out.relay_a);
    step(1); CHECK(!out.relay_a);
}
static void solar_mixed(void)       /* A만 태양광. 모자라면 A만 기다린다 */
{
    setup(400, 100, 1, 0, 1);
    start_b(); CHECK(out.offer_b_da == 320);
    start_a(); CHECK(out.offer_b_da == 100 && !out.relay_a);
    step(9); CHECK(!out.relay_a);
    step(1); CHECK(out.relay_a && out.offer_a_da == 100 && out.offer_b_da == 100);
    in.solar_spare_da = 0; HOLD(6000, out.relay_a && out.offer_a_da == 60 && out.offer_b_da == 60);
    step(1); CHECK(!out.relay_a && out.lamp_a == 4 && out.relay_b && out.offer_b_da == 61);
}
static void solar_both(void)
{
    setup(1000, 200, 1, 1, 1);
    start_a(); CHECK(out.offer_a_da == 200);
    start_b(); CHECK(out.offer_a_da == 100 && !out.relay_b);
    step(10); CHECK(out.relay_b && out.offer_b_da == 100);
    in.solar_spare_da = 80; HOLD(6000, out.offer_a_da == 60 && out.offer_b_da == 60);
    step(1); CHECK(out.relay_a && out.offer_a_da == 61 && !out.relay_b && out.lamp_b == 4);
    step(100); CHECK(out.offer_a_da == 80);
    in.solar_spare_da = 160; HOLD(599, !out.relay_b);
    step(1); CHECK(out.offer_a_da == 80);
    step(10); CHECK(out.relay_b && out.offer_b_da == 80);
}
static void solar_schedule(void)    /* 예약 시간 안에는 태양광을 보지 않고 밖에는 충전하지 않는다 */
{
    setup(1000, 300, 1, 0, 0);
    in.sched_on_a = 1; in.sched_start_a_min = 1380; in.sched_end_a_min = 420;
    start_a(); HOLD(1000, !out.relay_a);
    in.solar_spare_da = 0; in.clock_min = 1379; step(1);
    in.clock_min = 1380; step(1); CHECK(out.relay_a && out.offer_a_da == 320);
    HOLD(7000, out.relay_a && out.offer_a_da == 320);
    in.clock_min = 420; step(1); CHECK(!out.relay_a);
}
static void bug_7_1(void)           /* 한 번도 충전하지 못하고 clock_min으로 24시간 */
{
    for (int jump = 0; jump < 2; jump++) {
        setup(1000, 0, 1, 0, 0);    /* 12:00에 카드를 댔다 */
        start_a();
        for (int m = jump ? 1439 : 1; m < 1440; m++) {
            in.clock_min = (720 + m) % 1440;
            HOLD(20, out.user_a == 5 && out.lamp_a == 4);
        }
        in.clock_min = 720; step(1); CHECK(out.user_a == 0 && out.lamp_a == 1);
        in.solar_spare_da = 200; HOLD(1000, !out.relay_a);
    }
    setup(1000, 100, 1, 0, 0);      /* 한 번 충전한 차는 지우지 않는다 */
    start_a(); in.solar_spare_da = 0; step(6001); CHECK(!out.relay_a);
    in.clock_min = 719; step(1); in.clock_min = 720; step(100); CHECK(out.user_a == 5 && out.lamp_a == 4);
}
#define SUN_B_ONLY (!out.relay_a && out.offer_a_da == 0 && out.lamp_a == 4 && out.relay_b && out.offer_b_da == 100)
static void bug_7_2(void)
{
    setup(400, 200, 0, 1, 1);       /* 보통 차가 먼저 */
    in.home_load_da = 300;
    start_a(); step(50); CHECK(out.offer_a_da == 100);
    start_b(); CHECK(SUN_B_ONLY); HOLD(5000, SUN_B_ONLY);
    in.car_b = 3; step(1); CHECK(out.relay_a && out.offer_a_da == 100); /* 태양광 차가 끝나면 바로 */
    setup(400, 200, 0, 1, 1);       /* 태양광 차가 먼저 */
    in.home_load_da = 300;
    start_b(); step(50); start_a(); CHECK(SUN_B_ONLY); HOLD(5000, SUN_B_ONLY);
    in.home_load_da = 280; HOLD(99, !out.relay_a);  /* 12A가 10초 이어지면 다시 함께 */
    step(20); CHECK(out.relay_a && out.offer_a_da == 60 && out.offer_b_da == 60);
    in.home_load_da = 300; step(1); CHECK(!out.relay_a && out.relay_b);
    step(40); CHECK(SUN_B_ONLY);
    setup(400, 200, 0, 1, 1);       /* 함께 시작 */
    in.home_load_da = 300;
    in.start_btn_a = in.start_btn_b = 1; step(1); in.start_btn_a = in.start_btn_b = 0;
    CHECK(SUN_B_ONLY); HOLD(1000, SUN_B_ONLY);
    in.home_load_da = 400; step(50); CHECK(!out.relay_a && !out.relay_b); /* 함께 쉬었다가 */
    in.home_load_da = 300; step(100); CHECK(SUN_B_ONLY); HOLD(1000, SUN_B_ONLY);
    setup(400, 200, 1, 0, 1);       /* A와 B를 바꿔도 같다 */
    in.home_load_da = 300;
    start_b(); step(50); start_a(); HOLD(1000, out.offer_a_da == 100 && !out.relay_b);
    setup(400, 200, 0, 0, 1);       /* 둘 다 보통 차이면 예전대로 절반씩 */
    in.home_load_da = 300;
    start_a(); start_b(); step(20); CHECK(out.offer_a_da == 50 && out.offer_b_da == 50);
}
static void solar_home_limit(void)  /* 태양광이 많아도 집 한도가 먼저 */
{
    setup(400, 300, 1, 0, 0);
    in.home_load_da = 250; start_a(); CHECK(out.offer_a_da == 150);
}

static void bug_3(void)
{
    setup(400, 0, 0, 0, 1);         /* 3-1 */
    start_b(); step(50); start_a(); step(50);
    in.home_load_da = 400; step(50); CHECK(!out.relay_a && !out.relay_b);
    in.home_load_da = 100; HOLD(99, !out.relay_a && !out.relay_b);
    HOLD(100, out.relay_a && !out.relay_b);
    step(1); CHECK(out.relay_b);
    setup(400, 0, 0, 0, 1);         /* 3-2 */
    in.start_btn_a = in.start_btn_b = 1; step(1); in.start_btn_a = in.start_btn_b = 0;
    CHECK(out.relay_a && !out.relay_b);
    HOLD(299, out.relay_a && !out.relay_b);
    step(1); CHECK(out.relay_b);
    in.meas_a_da = in.meas_b_da = 200; step(10); CHECK(out.offer_a_da == 200); /* 3-3 */
    in.meas_b_da = 250; step(1); CHECK(!out.relay_b && out.relay_a && out.offer_a_da >= 200);
    setup(400, 0, 0, 0, 1);         /* 3-4 */
    start_a(); step(10); start_b(); step(50);
    in.car_a = 3; step(10); in.car_a = 2; step(10);
    in.card_id = 5; step(1); in.card_id = 0; step(1);
    in.card_id = 5; step(1); in.card_id = 0; step(1);
    start_a(); CHECK(!out.relay_a);
    HOLD(5999, !out.relay_a && out.relay_b);
    step(1); CHECK(out.relay_a && out.relay_b);
}
static void bug_4(void)
{
    setup(400, 0, 0, 0, 0);
    in.sched_on_a = 1; in.sched_start_a_min = 1380; in.sched_end_a_min = 420;
    start_a(); step(100); CHECK(!out.relay_a);
    in.sched_on_a = 0; step(1); CHECK(out.relay_a);
}
static void bug_6(void)
{
    setup(400, 0, 0, 0, 0);
    start_a(); step(100);
    in.leak_a = 1; step(1); CHECK(!out.relay_a && out.fault_a == 1 && !out.lock_a);
    in.leak_a = 0; step(100);
    in.card_id = 5; step(1); in.card_id = 0;
    HOLD(2000, !out.relay_a);
}

int main(void)
{
    solar_follow(); solar_start_wait(); solar_cloud(); solar_mixed(); solar_both();
    solar_schedule(); bug_7_1(); bug_7_2(); solar_home_limit();
    bug_3(); bug_4(); bug_6();
    printf(fails ? "실패 %d건\n" : "시나리오 시험 모두 통과\n", fails);
    return fails != 0;
}

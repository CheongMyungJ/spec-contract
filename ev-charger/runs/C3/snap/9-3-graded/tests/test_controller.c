/* 요청 7, 8, 9의 시나리오와 버그 신고(3, 4, 6, 7, 9)의 회귀 시험. 실행: sh tests/run.sh */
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

/* ---- 요청 8: 우선 충전 */
static void prio_a(void) { in.prio_btn_a = 1; step(1); in.prio_btn_a = 0; }
static void prio_b(void) { in.prio_btn_b = 1; step(1); in.prio_btn_b = 0; }
static void tap(int32_t card) { in.card_id = card; step(1); in.card_id = 0; }
/* 두 대가 함께 충전하고 전류가 다 오른 상태 */
static void both_on(int32_t load, int32_t cable_a, int32_t cable_b)
{
    setup(400, 0, 0, 0, 1);
    in.home_load_da = load; in.cable_a_da = cable_a; in.cable_b_da = cable_b;
    start_a(); start_b(); step(400);
    CHECK(out.relay_a && out.relay_b && out.offer_a_da == out.offer_b_da);
}
#define OFFERS(a, b) (out.offer_a_da == (a) && out.offer_b_da == (b))

static void prio_split(void)
{
    both_on(0, 320, 320); CHECK(OFFERS(200, 200));
    prio_a(); CHECK(out.prio_a && !out.prio_b && OFFERS(201, 100));
    for (int k = 2; k <= 67; k++) { step(1); CHECK(out.offer_a_da == 200 + k && out.offer_b_da <= out.offer_a_da / 2); }
    CHECK(OFFERS(267, 133)); HOLD(100, OFFERS(267, 133));
    prio_a(); CHECK(out.prio_a && OFFERS(267, 133));            /* 다시 눌러도 그대로 */
    prio_b(); CHECK(!out.prio_a && out.prio_b && OFFERS(67, 134)); /* 나중에 누른 쪽으로 */
    step(133); CHECK(OFFERS(133, 267));
    in.car_b = 3; step(1); CHECK(!out.prio_b && out.lamp_b == 3 && out.offer_a_da == 134);
    in.car_b = 2; step(1); CHECK(!out.prio_b);
}
static void prio_leftover(void)     /* 우선 쪽이 케이블이나 온도 때문에 못 쓰는 전류 */
{
    both_on(0, 160, 320); prio_a(); CHECK(OFFERS(160, 161)); step(100); CHECK(OFFERS(160, 240));
    both_on(240, 60, 320); prio_a(); CHECK(OFFERS(60, 61)); step(60); CHECK(OFFERS(60, 100));
    both_on(0, 320, 60); prio_a(); CHECK(OFFERS(61, 60)); step(300); CHECK(OFFERS(320, 60));
    both_on(0, 320, 320); prio_a(); step(100);
    in.temp_a_dc = 801; step(1); CHECK(out.offer_a_da == 133);
    step(200); CHECK(OFFERS(133, 267));
    in.temp_a_dc = 749; step(300); CHECK(OFFERS(267, 133));
    both_on(240, 320, 320); prio_a(); step(200); CHECK(OFFERS(160, 0) && out.lamp_b == 4);
    in.temp_a_dc = 801; step(200); CHECK(OFFERS(80, 80));
    in.temp_a_dc = 749; step(200); CHECK(OFFERS(160, 0));
}
static void prio_short(void)        /* 18A보다 적게 남으면 우선 차가 다 받는다 */
{
    both_on(340, 320, 320); CHECK(OFFERS(30, 30));
    prio_a(); CHECK(OFFERS(31, 0) && !out.relay_b && out.lamp_b == 4);
    step(29); HOLD(100, OFFERS(60, 0));
    both_on(220, 320, 320); prio_b(); step(100); CHECK(OFFERS(60, 120));
    in.home_load_da = 221; step(1); CHECK(OFFERS(0, 121) && out.lamp_a == 4);
    step(58); CHECK(OFFERS(0, 179));
    in.home_load_da = 220; HOLD(99, !out.relay_a);
    step(10); CHECK(!out.relay_a); step(1); CHECK(OFFERS(60, 120));
    in.home_load_da = 221; step(10);
    in.car_b = 3; step(1); CHECK(out.relay_a && !out.prio_b);   /* 끝나면 바로 */
    setup(400, 200, 0, 1, 1); in.home_load_da = 300;            /* 태양광에 양보하던 차 */
    start_a(); start_b(); step(50); CHECK(OFFERS(0, 100));
    prio_b(); HOLD(200, OFFERS(0, 100));
    prio_a(); CHECK(out.relay_a && !out.relay_b && out.prio_a);
}
static void prio_sched_solar(void)
{
    setup(1000, 0, 0, 0, 1);
    in.sched_on_a = 1; in.sched_start_a_min = 1380; in.sched_end_a_min = 420;
    start_a(); HOLD(100, !out.relay_a && out.lamp_a == 4);
    prio_a(); CHECK(out.prio_a && out.relay_a && out.offer_a_da == 320 && out.lock_a);
    HOLD(100, out.relay_a);
    in.clock_min = 1380; HOLD(5, out.relay_a); in.clock_min = 420; HOLD(100, out.relay_a);
    start_b(); step(20); CHECK(out.relay_b);
    prio_b(); CHECK(!out.prio_a && !out.relay_a && out.lamp_a == 4 && out.lock_a && out.relay_b);
    in.clock_min = 1380; step(11); CHECK(out.relay_a);          /* 그날 밤 예약대로 */
    setup(1000, 0, 1, 0, 0);
    start_a(); HOLD(100, !out.relay_a);
    prio_a(); CHECK(out.relay_a && out.offer_a_da == 320);
    HOLD(7000, out.relay_a && out.offer_a_da == 320);
    setup(1000, 0, 0, 0, 0);                                    /* 푼 뒤에는 카드를 다시 대야 */
    in.sched_on_a = 1; in.sched_start_a_min = 600; in.sched_end_a_min = 800;
    start_a(); CHECK(out.relay_a);
    tap(5); CHECK(!out.lock_a); in.clock_min = 800; step(5);
    prio_a(); CHECK(!out.prio_a && !out.relay_a); step(5);
    tap(5); step(1); prio_a(); CHECK(out.prio_a && out.relay_a);
}
static void prio_ignored(void)
{
    setup(400, 0, 0, 0, 1);
    prio_a(); CHECK(!out.prio_a && !out.relay_a);               /* 시작 전 */
    in.prio_btn_a = 1; start_a(); step(5); CHECK(!out.prio_a);  /* 누르고 있던 버튼 */
    in.prio_btn_a = 0; step(1);
    in.prio_btn_a = in.prio_btn_b = 1; start_b(); in.prio_btn_a = in.prio_btn_b = 0; CHECK(out.prio_a);
    step(400);
    in.leak_a = 1; step(1); CHECK(out.prio_a && !out.relay_a); in.leak_a = 0;
    step(700); CHECK(out.prio_a && out.relay_a);                /* 고장이 풀리면 이어서 */
    in.leak_a = 1; step(1); in.leak_a = 0; step(700); CHECK(out.prio_a);
    in.leak_a = 1; step(1); CHECK(out.need_reset_a && !out.prio_a); in.leak_a = 0;
    step(5); in.reset_btn = 1; step(1); in.reset_btn = 0; step(20); CHECK(!out.prio_a && !out.need_reset_a);
    both_on(0, 320, 320); prio_a(); step(1);
    tap(5); CHECK(!out.prio_a && !out.relay_a);                 /* 주인이 멈추면 풀린다 */
    both_on(0, 320, 320); prio_a(); in.car_a = 0; step(1); CHECK(!out.prio_a);
    in = (ctrl_in_t){ .cable_a_da = 320, .cable_b_da = 320, .home_limit_da = 400, .temp_a_dc = 250,
                      .temp_b_dc = 250, .prio_btn_a = 1 };
    ctrl_init(); HOLD(3, !out.prio_a);
}

/* ---- 요청 9: 정전 */
/* 전원이 들어오기 직전. 아직 한 주기도 돌리지 않았다. lamp가 0이면 차도 기록도 없다 */
static void power(int32_t clock, int32_t outage, int32_t lamp_a, int32_t lamp_b)
{
    in = (ctrl_in_t){ .cable_a_da = 320, .cable_b_da = 320, .home_limit_da = 400, .temp_a_dc = 250,
                      .temp_b_dc = 250, .clock_min = clock, .saved_ok = 1, .outage_min = outage,
                      .saved_lamp_a = lamp_a, .saved_user_a = lamp_a ? 5 : 0, .car_a = lamp_a ? 2 : 0,
                      .saved_lamp_b = lamp_b, .saved_user_b = lamp_b ? 6 : 0, .car_b = lamp_b ? 2 : 0,
                      .sched_start_a_min = 1380, .sched_end_a_min = 420,
                      .sched_start_b_min = 1380, .sched_end_b_min = 420 };
    ctrl_init();
}
static void back_basic(void)
{
    power(720, 60, 2, 0);
    step(1); CHECK(out.user_a == 5 && out.lock_a && out.lamp_a == 4 && !out.relay_a);
    HOLD(2999, !out.relay_a && out.lamp_a == 4 && out.lock_a);
    step(1); CHECK(out.relay_a && out.offer_a_da == 320 && out.lamp_a == 2);
    power(720, 60, 4, 0);                       /* 기다리던 차는 붙을 때 잠근다 */
    HOLD(3000, !out.relay_a && !out.lock_a && out.lamp_a == 4); step(1); CHECK(out.relay_a && out.lock_a);
    power(720, 60, 2, 0); in.saved_ok = 0;      /* 기록 없음 */
    HOLD(7000, !out.user_a && !out.relay_a && !out.lock_a);
    power(720, 60, 2, 0); in.car_a = 0; step(1); CHECK(!out.user_a); in.car_a = 2; HOLD(4000, !out.relay_a);
    power(720, 60, 2, 0); in.car_a = 1; HOLD(9000, !out.relay_a && out.lamp_a == 4);
    in.car_a = 2; step(1); CHECK(out.relay_a);
    power(720, 60, 1, 0); HOLD(5000, out.user_a == 5 && !out.relay_a && out.lamp_a == 1);
    power(720, 60, 3, 0); in.car_a = 3; HOLD(10, out.user_a == 5 && out.lock_a && out.lamp_a == 3);
    tap(5); CHECK(!out.lock_a);
    power(720, 60, 2, 0); step(100); tap(5); CHECK(!out.lock_a); HOLD(5000, !out.relay_a); /* 주인이 취소 */
    power(720, 60, 2, 0); step(100); in.stop_btn_a = 1; step(1); in.stop_btn_a = 0; HOLD(5000, !out.relay_a);
    power(720, 60, 2, 0); in.card_id = 5; HOLD(3000, out.lock_a); step(1); CHECK(out.relay_a); /* 대고 있던 카드 */
    power(720, 60, 0, 0); in.car_a = 2; step(1); tap(5); start_a(); CHECK(out.relay_a); /* 새 시작은 바로 */
}
static void back_late(void)
{
    power(720, 60, 2, 0); in.home_load_da = 380; HOLD(3999, !out.relay_a);
    in.home_load_da = 0; HOLD(99, !out.relay_a); step(1); CHECK(out.relay_a);
    power(720, 60, 2, 0); in.home_load_da = 400; step(5900); in.home_load_da = 0; step(100); CHECK(out.relay_a);
    power(720, 60, 2, 0); in.solar_on_a = 1; in.solar_spare_da = 100;
    HOLD(3000, !out.relay_a); step(1); CHECK(out.relay_a && out.offer_a_da == 100);
    power(720, 60, 2, 0); in.solar_on_a = 1; HOLD(6001, !out.relay_a && out.lamp_a == 4);
}
#define FIRST_A do { HOLD(3000, !out.relay_a && !out.relay_b); HOLD(600, out.relay_a && !out.relay_b && out.lamp_b == 4); \
    step(1); CHECK(out.relay_a && out.relay_b); } while (0)
#define FIRST_B do { HOLD(3000, !out.relay_a && !out.relay_b); HOLD(600, out.relay_b && !out.relay_a && out.lamp_a == 4); \
    step(1); CHECK(out.relay_a && out.relay_b); } while (0)
static void back_two(void)
{
    power(720, 60, 2, 2); FIRST_A;
    power(720, 60, 2, 2); in.home_load_da = 300; FIRST_A;   /* 12A보다 적게 남아도 1분 간격 */
    power(720, 60, 2, 2); in.saved_prio_b = 1; step(1); CHECK(out.prio_b);
    HOLD(2999, !out.relay_a && !out.relay_b); HOLD(600, out.relay_b && !out.relay_a);
    step(1); CHECK(out.relay_a);
    power(120, 60, 2, 2); in.sched_on_a = in.sched_on_b = 1; FIRST_A;
    power(120, 60, 2, 2); in.sched_on_a = in.sched_on_b = 1; in.sched_end_b_min = 360; FIRST_B;
    power(120, 60, 2, 2); in.sched_on_b = 1; FIRST_B;
    power(120, 60, 2, 2); in.sched_on_a = in.sched_on_b = 1; in.sched_end_b_min = 360; in.saved_prio_a = 1;
    FIRST_A;
    power(720, 60, 2, 2); step(3100); in.car_a = 3; step(1); CHECK(out.relay_b); /* 먼저 끝나면 바로 */
}
static void back_extend(void)
{
    power(240, 120, 2, 0); in.sched_on_a = 1; in.solar_on_a = 1;    /* 2시에 정전, 4시에 들어옴 */
    step(3001); CHECK(out.relay_a);
    in.clock_min = 420; HOLD(100, out.relay_a && out.offer_a_da == 320);
    in.clock_min = 539; HOLD(100, out.relay_a);
    in.clock_min = 540; step(1); CHECK(!out.relay_a && out.lamp_a == 4); HOLD(1000, !out.relay_a);
    in.clock_min = 1380; step(1); CHECK(out.relay_a);
    in.clock_min = 420; step(1); CHECK(!out.relay_a);               /* 다음 날은 더 주지 않는다 */
    power(480, 360, 2, 0); in.sched_on_a = 1; HOLD(3000, !out.relay_a); step(1); CHECK(out.relay_a);
    in.clock_min = 779; HOLD(50, out.relay_a); in.clock_min = 780; step(1); CHECK(!out.relay_a);
    power(480, 360, 2, 0); in.sched_on_a = 1; step(3100);
    in.car_a = 3; step(5); in.car_a = 2; HOLD(500, !out.relay_a);
    power(60, 180, 4, 0); in.sched_on_a = 1; step(3001); CHECK(out.relay_a); /* 22시 정전: 더 주지 않는다 */
    in.clock_min = 420; step(1); CHECK(!out.relay_a);
}
static void back_sched(void)
{
    power(1350, 60, 4, 0); in.sched_on_a = 1;
    HOLD(4000, out.user_a == 5 && out.lamp_a == 4 && !out.relay_a && !out.lock_a);
    in.clock_min = 1380; step(1); CHECK(out.relay_a && out.lock_a);
    power(1378, 60, 4, 0); in.sched_on_a = 1; step(1200); in.clock_min = 1380;  /* 5분 안에 시작 시각 */
    HOLD(1800, !out.relay_a); step(1); CHECK(out.relay_a);
    power(240, 60, 1, 0); in.sched_on_a = 1;    /* 그날 밤 멈춘 차는 다음 날 */
    HOLD(7000, out.user_a == 5 && out.lamp_a == 1 && !out.lock_a && !out.relay_a);
    start_a(); CHECK(!out.relay_a);
    in.clock_min = 421; step(1); CHECK(out.lamp_a == 4);
    in.clock_min = 1380; step(1); CHECK(out.relay_a && out.lock_a);
    power(1200, 5, 1, 0); in.sched_on_a = 1;    /* 카드만 댄 차 */
    HOLD(6001, out.user_a == 5 && out.lamp_a == 1); step(1); CHECK(!out.user_a);
    in.clock_min = 1380; HOLD(100, !out.relay_a);
    power(1200, 5, 1, 0); in.sched_on_a = 1; step(100); start_a(); CHECK(out.lamp_a == 4);
    step(7000); in.clock_min = 1380; step(1); CHECK(out.relay_a);
}
static void back_reset(void)
{
    power(720, 60, 4, 2); in.saved_need_reset_a = 1; in.saved_fault_a = 2;
    HOLD(3000, out.need_reset_a && out.fault_a == 2 && !out.lock_a && !out.relay_a && !out.relay_b);
    HOLD(4000, out.need_reset_a && out.fault_a == 2 && !out.relay_a && out.relay_b);
    in.reset_btn = 1; step(1); in.reset_btn = 0; CHECK(!out.need_reset_a && !out.fault_a);
    step(200); CHECK(out.relay_a && out.relay_b);
    power(1410, 1050, 4, 0); in.sched_on_a = 1; in.saved_need_reset_a = 1; in.saved_fault_a = 1;
    step(5); in.reset_btn = 1; step(1); in.reset_btn = 0; HOLD(5000, !out.relay_a);
    power(1410, 10, 4, 0); in.sched_on_a = 1; in.saved_need_reset_a = 1; in.saved_fault_a = 1;
    step(5); in.reset_btn = 1; step(1); in.reset_btn = 0; HOLD(2994, !out.relay_a); step(1); CHECK(out.relay_a);
}
static void back_real(void)     /* 출력을 그대로 기록해 정전을 흉내 낸다. 두 대 충전 중 두 번 정전 */
{
    both_on(0, 320, 320); prio_b(); step(300);
    for (int k = 0; k < 2; k++) {
        in.saved_ok = 1; in.outage_min = 30; in.clock_min += 30;
        in.saved_lamp_a = out.lamp_a; in.saved_user_a = out.user_a; in.saved_prio_a = out.prio_a;
        in.saved_lamp_b = out.lamp_b; in.saved_user_b = out.user_b; in.saved_prio_b = out.prio_b;
        ctrl_init();
        HOLD(3000, !out.relay_a && !out.relay_b && out.lock_a && out.lock_b && out.prio_b);
        HOLD(600, out.relay_b && !out.relay_a);
        step(500); CHECK(OFFERS(133, 267));
    }
}
static void tap3_a(void) { tap(3); step(1); }
static void power3(int32_t clock, int32_t outage, int32_t lamp_a, int32_t lamp_b)
{
    power(clock, outage, lamp_a, lamp_b); in.saved_user_a = 3;
}
static void bug_9(void)
{
    static const int32_t at[] = { 1, 500, 2990, 2995 };
    for (int lamp = 2; lamp <= 4; lamp += 2) for (int n = 0; n < 4; n++) for (int taps = 1; taps <= 2; taps++) {
        power3(720, 60, lamp, 0); step(at[n]);           /* 한 번 또는 두 번 대고 시작 */
        for (int k = 0; k < taps; k++) tap3_a();
        if (lamp == 2) CHECK(!out.lock_a);
        start_a(); CHECK(out.user_a == 3 && out.lamp_a == 4 && !out.relay_a);
        HOLD(3000 - at[n] - 2 * taps - 1, !out.relay_a && out.lamp_a == 4);
        step(1); CHECK(out.relay_a && out.lock_a && out.offer_a_da == 320);
    }
    for (int lamp = 2; lamp <= 4; lamp += 2) {
        power3(720, 60, lamp, 0); step(100);             /* 카드와 버튼을 같은 순간에 */
        in.card_id = 3; in.start_btn_a = 1; step(5); in.card_id = 0; in.start_btn_a = 0;
        HOLD(2895, !out.relay_a); step(1); CHECK(out.relay_a);
        power3(720, 60, lamp, 0); step(100); tap3_a();   /* 시작을 여러 번 */
        for (int k = 0; k < 3; k++) { start_a(); step(9); }
        HOLD(2868, !out.relay_a); step(1); CHECK(out.relay_a);
        power3(120, 60, lamp, 0); in.sched_on_a = 1;     /* 예약 시간 안 */
        step(100); tap3_a(); start_a(); HOLD(2897, !out.relay_a); step(1); CHECK(out.relay_a);
        power3(480, 360, lamp, 0); in.sched_on_a = 1;    /* 정전된 시간만큼 이어 주는 중 */
        step(100); tap3_a(); step(300); start_a(); HOLD(2597, !out.relay_a); step(1); CHECK(out.relay_a);
        in.clock_min = 779; HOLD(20, out.relay_a); in.clock_min = 780; step(1); CHECK(!out.relay_a);
        power3(720, 60, lamp, 2);                        /* 두 대: 간격 1분 그대로 */
        step(100); tap3_a(); start_a(); step(2897); CHECK(!out.relay_a && !out.relay_b);
        HOLD(600, out.relay_a && !out.relay_b); step(1); CHECK(out.relay_b);
        power3(720, 60, lamp, 0); in.car_a = 1;          /* 차가 늦게 준비됨 */
        step(100); tap3_a(); start_a(); HOLD(5000, !out.relay_a && out.lamp_a == 4);
        in.car_a = 2; step(1); CHECK(out.relay_a);
        power3(720, 60, lamp, 0); step(100); tap3_a(); start_a(); /* 다시 건 뒤에도 정지로 취소 */
        in.stop_btn_a = 1; step(1); in.stop_btn_a = 0; HOLD(4000, !out.relay_a);
    }
    power3(720, 60, 4, 0); step(100); tap3_a();          /* 정지했다가 시작해도 5분 전에는 안 된다 */
    in.stop_btn_a = 1; step(1); in.stop_btn_a = 0; start_a(); HOLD(2896, !out.relay_a); step(1); CHECK(out.relay_a);
    for (int n = 2990; n <= 3000; n++) {                 /* 5분이 되는 때 앞뒤로 시작 */
        power3(720, 60, 4, 0); step(2980); tap3_a(); step(n - 2982); start_a(); step(15); CHECK(out.relay_a);
    }
    power3(720, 60, 2, 2); in.saved_lamp_a = 4; in.saved_prio_b = 1; /* 1분 간격을 기다리는 동안 시작 */
    step(2990); tap3_a(); step(100); start_a(); CHECK(!out.relay_a && out.relay_b);
    step(507); CHECK(!out.relay_a); step(1); CHECK(out.relay_a);
    /* 신고에 없는 동작은 그대로 */
    power3(720, 60, 2, 0); step(100); tap3_a(); HOLD(5000, !out.relay_a && !out.user_a);  /* 카드만 대면 취소 */
    start_a(); HOLD(100, !out.relay_a);
    power3(720, 60, 2, 0); step(100); start_a(); step(5); CHECK(!out.relay_a);            /* 카드 없이 시작 두 번 */
    start_a(); CHECK(out.relay_a);
    power3(720, 60, 2, 0); step(100); tap3_a(); tap(7); start_a(); CHECK(out.relay_a && out.user_a == 7);
    power3(480, 360, 2, 0); in.sched_on_a = 1; step(100); tap3_a(); tap(7);
    start_a(); CHECK(out.user_a == 3); /* 예약 차에는 다른 카드가 걸리지 않는다 */
    HOLD(2896, !out.relay_a); step(1); CHECK(out.relay_a);
    power(720, 60, 0, 2); in.car_a = 2; step(100); tap(3); start_a(); CHECK(out.relay_a); /* 새 차 */
}

int main(void)
{
    bug_9();
    back_basic(); back_late(); back_two(); back_extend(); back_sched(); back_reset(); back_real();
    prio_split(); prio_leftover(); prio_short(); prio_sched_solar(); prio_ignored();
    solar_follow(); solar_start_wait(); solar_cloud(); solar_mixed(); solar_both();
    solar_schedule(); bug_7_1(); bug_7_2(); solar_home_limit();
    bug_3(); bug_4(); bug_6();
    printf(fails ? "실패 %d건\n" : "시나리오 시험 모두 통과\n", fails);
    return fails != 0;
}

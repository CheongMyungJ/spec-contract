/* 빌드와 실행 (ctrl 폴더에서):
 *   cc -std=c99 -Wall -Wextra -I. controller.c tests/test_controller.c -o /tmp/t && /tmp/t
 * 나눠서 동시에: for i in 0 1 2 3 4; do /tmp/t $i & done; wait */
#include "controller.h"
#include <stdio.h>
#include <stdlib.h>

static ctrl_in_t in;
static ctrl_out_t out;
static int fails;
static long long checks;

/* 카드. 요청 1~4의 시험은 A에 카드 1, B에 카드 2를 쓴다. autocard가 1이면 차를 꽂은 주기에
 * 그 카드를 대고, 그 뒤로는 hold 카드를 떼지 않는다(정지 버튼은 인증된 카드를 대고 있어야 듣는다).
 * autocard가 0이면 시험이 in.card_id를 직접 정한다. */
static int autocard, hold;
static void pick_card(void)
{
    if (in.car_a && !out.user_a) hold = 1;
    else if (in.car_b && !out.user_b) hold = 2;
    in.card_id = (hold == 1 && !in.car_a) || (hold == 2 && !in.car_b) ? 0 : hold;
}

/* 한 대짜리 시험은 커넥터 A의 이름으로 쓴다. mirror가 1이면 A와 B를 맞바꿔 불러 B를 시험한다. */
static int mirror;
#define SWAP(u) ((u) == 1 ? 2 : (u) == 2 ? 1 : (u))
static void call(void)
{
    if (autocard) pick_card();
    if (!mirror) { ctrl_step(&in, &out); return; }
    ctrl_in_t r = { in.car_b, in.start_btn_b, in.stop_btn_b, in.cable_b_da, in.meas_b_da,
                    in.home_limit_da, in.home_load_da,
                    in.car_a, in.start_btn_a, in.stop_btn_a, in.cable_a_da, in.meas_a_da, in.clock_min,
                    in.sched_on_b, in.sched_start_b_min, in.sched_end_b_min,
                    in.sched_on_a, in.sched_start_a_min, in.sched_end_a_min,
                    in.card_id == 1 ? 2 : in.card_id == 2 ? 1 : in.card_id,
                    in.leak_b, in.temp_b_dc, in.leak_a, in.temp_a_dc, in.reset_btn,
                    in.solar_on_b, in.solar_on_a, in.solar_spare_da, in.prio_btn_b, in.prio_btn_a,
                    in.saved_ok, in.outage_min,
                    in.saved_lamp_b, SWAP(in.saved_user_b), in.saved_prio_b, in.saved_fault_b, in.saved_need_reset_b,
                    in.saved_lamp_a, SWAP(in.saved_user_a), in.saved_prio_a, in.saved_fault_a, in.saved_need_reset_a,
                    in.service_key, in.test_btn_b, in.test_btn_a };
    ctrl_out_t o;
    ctrl_step(&r, &o);
    out = (ctrl_out_t){ o.relay_b, o.offer_b_da, o.lamp_b, o.relay_a, o.offer_a_da, o.lamp_a,
                        o.card_msg, o.lock_b, SWAP(o.user_b), o.lock_a, SWAP(o.user_a),
                        o.fault_b, o.need_reset_b, o.fault_a, o.need_reset_a, o.prio_b, o.prio_a,
                        o.service_on, o.test_on_b, o.test_on_a };
}
/* 신고 5-1: 시작한 사람이 멈춘 뒤 다시 시작하려면 카드를 떼었다가 다시 대야 한다. 잠겨 있으면 풀린다. */
static void retap(void)
{
    autocard = 0; in.start_btn_a = in.start_btn_b = in.stop_btn_a = in.stop_btn_b = 0;
    in.card_id = 0; call(); in.card_id = hold; call(); autocard = 1;
}
static void step(int car, int start, int stop)
{
    in.car_a = car; in.start_btn_a = start; in.stop_btn_a = stop;
    call();
}
static void steps(int n, int car, int start, int stop) { while (n--) step(car, start, stop); }

#define CHECK(c) do { checks++; if (!(c)) { fails++; \
    printf("실패 %s:%d %s (A %d %d %d 잠금 %d 카드 %d, B %d %d %d 잠금 %d 카드 %d, 안내 %d, mirror %d)\n", __func__, __LINE__, #c, \
           (int)out.relay_a, (int)out.offer_a_da, (int)out.lamp_a, (int)out.lock_a, (int)out.user_a, \
           (int)out.relay_b, (int)out.offer_b_da, (int)out.lamp_b, (int)out.lock_b, (int)out.user_b, (int)out.card_msg, mirror); } } while (0)
#define OFF(l) CHECK(out.relay_a == 0 && out.offer_a_da == 0 && out.lamp_a == (l))
/* 한 번 충전한 뒤 끝나 아직 잠겨 있음. 꽂힘 대신 기다림을 표시한다(CHG-063). */
#define END()  CHECK(out.relay_a == 0 && out.offer_a_da == 0 && out.lamp_a == 4 && out.lock_a == 1)
#define ON()   CHECK(out.relay_a == 1 && out.offer_a_da == in.cable_a_da && out.lamp_a == 2)

static void reset(void)
{
    in = (ctrl_in_t){ .home_limit_da = 1000, .cable_a_da = 160, .cable_b_da = 160, .temp_a_dc = 250, .temp_b_dc = 250 };
    out = (ctrl_out_t){0}; autocard = 1; hold = 0;
    ctrl_init();
}
static void charging(void) { reset(); step(2,0,0); OFF(1); step(2,1,0); ON(); step(2,0,0); ON(); }

static void t_basic(void)
{
    reset(); step(0,0,0); OFF(0); step(1,0,0); OFF(1); step(2,0,0); OFF(1);
    step(2,1,0); ON(); steps(1000,2,0,0); ON();
    int c[] = {60,160,320};
    for (int i = 0; i < 3; i++) {
        reset(); in.cable_a_da = c[i]; step(2,0,0); step(2,1,0); ON(); step(2,0,0); ON();
    }
    /* 충전 중 케이블 값이 작아지면 바로, 커지면 천천히(D-017) */
    in.cable_a_da = 100; step(2,0,0); ON(); in.cable_a_da = 160; step(2,0,0);
    CHECK(out.offer_a_da == 101); steps(59,2,0,0); ON();
    step(3,0,0); OFF(3); step(1,0,0); OFF(3); step(1,0,1); OFF(3);
    step(2,0,0); END(); step(1,0,0); END(); step(2,1,0); ON();
    step(3,0,0); OFF(3); step(3,1,0); OFF(3); step(0,0,0); OFF(0); step(1,0,0); OFF(1);
    /* 완료 뒤 준비 안 됨에서 시작하면 기다림, 정지하면 꽂힘 */
    step(3,0,0); step(1,0,0); OFF(3); step(1,1,0); OFF(4); step(1,0,1); OFF(1);
    /* 완료 뒤 시작을 계속 누르고만 있으면 완료 유지 */
    step(3,1,0); step(1,1,0); OFF(3);
}
static void t_init(void)
{
    reset(); steps(20,2,1,0); OFF(1); step(2,0,0); step(2,1,0); ON();
    ctrl_init(); step(2,0,0); OFF(1);
    reset(); step(2,1,1); OFF(1); step(2,1,0); OFF(1);
    reset(); step(0,0,0); step(0,1,0); OFF(0); step(2,1,0); OFF(1);
}
static void t_stop(void)
{
    charging(); step(2,0,1); END(); steps(5,2,0,1); END(); step(2,0,0); END(); step(2,1,0); END();
    retap(); OFF(1); step(2,1,0); ON();
    charging(); step(2,0,1); step(2,1,1); END(); step(2,1,0); END();     /* 정지 먼저 */
    charging(); step(2,1,0); step(2,1,1); END(); steps(50,2,1,1); END(); step(2,1,0); END();     /* 누른 채 정지만 뗌(REQ-6-A47) */
    charging(); step(2,1,1); END(); step(2,1,0); END();                    /* 동시에 */
    charging(); step(2,1,1); step(1,1,1); step(1,1,0); END(); step(2,1,0); END();
    charging(); step(2,1,1); step(0,1,1); step(2,1,1); step(2,1,0); OFF(1);
    charging(); step(2,1,1); step(3,1,1); step(2,1,1); step(2,1,0); END();
    charging(); step(2,1,1); step(2,0,1); step(2,1,1); step(2,1,0); END();
    charging(); step(2,1,0); step(1,1,1); step(2,1,0); END();             /* 멈춤과 겹침 */
    reset(); step(1,0,0); step(1,1,0); OFF(4); step(1,1,1); OFF(1); step(1,1,0); OFF(1); step(2,1,0); OFF(1);
}
static void t_withdraw(void)
{
    charging(); step(1,0,0); END(); step(2,0,0); END(); step(2,1,0); ON();
    step(1,1,0); END(); step(2,1,1); step(2,1,0); END();
    charging(); step(1,1,0); OFF(4);
    charging(); step(0,0,0); OFF(0); step(2,0,0); OFF(1);
}
static void t_over(void)
{
    charging(); in.meas_a_da = 170; steps(500,2,0,0); ON();
    in.meas_a_da = 171; steps(50,2,0,0); ON();
    in.meas_a_da = 170; step(2,0,0); in.meas_a_da = 171; steps(50,2,0,0); ON();
    step(2,0,0); END(); steps(100,2,0,0); END();
    in.meas_a_da = 400; step(2,1,0); ON(); steps(50,2,1,0); ON(); step(2,1,0); END();
    step(2,1,1); step(2,1,0); END();
    charging(); in.meas_a_da = 400; steps(50,2,1,0); ON(); step(2,1,1); END(); step(2,1,0); END();
    charging(); in.meas_a_da = 400; steps(50,2,0,0); step(2,1,0); END(); step(2,1,0); END();
    /* 케이블 값이 바뀐 주기에는 직전에 내준 값과 견준다 */
    charging(); in.meas_a_da = 160; in.cable_a_da = 100; steps(51,2,0,0); ON(); step(2,0,0); END();
}
static void wait_from_press(void) { reset(); step(1,0,0); step(1,1,0); OFF(4); }
static void t_wait(void)
{
    wait_from_press(); steps(300,1,0,0); OFF(4); step(2,0,0); ON();
    wait_from_press(); steps(600,1,0,0); OFF(4); step(1,0,0); OFF(1); step(2,0,0); OFF(1);
    wait_from_press(); steps(599,1,0,0); step(2,0,0); ON();
    wait_from_press(); steps(600,1,0,0); step(2,0,0); OFF(1);
    wait_from_press(); steps(499,1,0,0); step(1,1,0); steps(500,1,0,0); OFF(4); step(2,0,0); ON();
    wait_from_press(); steps(601,1,1,0); OFF(1); step(1,1,1); step(1,1,0); OFF(1);
    wait_from_press(); steps(600,1,0,0); step(1,1,0); OFF(4); steps(600,1,0,0); OFF(4);
}
/* ---- 요청 2: 집 전체 한도 ---- */
#define ONA(a) CHECK(out.relay_a == 1 && out.offer_a_da == (a) && out.lamp_a == 2)
static void home(int limit, int load) { in.home_limit_da = limit; in.home_load_da = load; }
static void charging100(void) { charging(); home(300,200); step(2,0,0); ONA(100); }
static void resting(void) { charging100(); home(300,241); step(2,0,0); OFF(4); }

static void t_room(void)
{
    int room[] = {60,159,160,161}, want[] = {60,159,160,160};
    charging();
    for (int i = 0; i < 4; i++) { home(300, 300 - room[i]); steps(100,2,0,0); ONA(want[i]); }
    home(300,240); step(2,0,0); ONA(60); home(300,241); step(2,0,0); OFF(4);
    /* 99번 이어지면 아직, 100번째에 붙음 */
    home(300,240); steps(99,2,0,0); OFF(4); step(2,0,0); ONA(60);
    /* 한 번 모자라거나 센서가 이상하면 다시 셈 */
    resting(); home(300,200); steps(99,2,0,0); home(300,241); step(2,0,0);
    home(300,200); steps(99,2,0,0); OFF(4); step(2,0,0); ONA(100);
    resting(); home(300,200); steps(50,2,0,0); in.home_load_da = -1; step(2,0,0);
    in.home_load_da = 200; steps(99,2,0,0); OFF(4); step(2,0,0); ONA(100);
    /* 한도가 집 사용량보다 작아도 쉼 */
    charging100(); home(100,900); step(2,0,0); OFF(4);
}
static void t_rest(void)
{
    /* 처음 시작할 때 모자람, 한 시간을 쉬어도 남음 */
    reset(); home(300,241); step(2,0,0); OFF(1); step(2,1,0); OFF(4); steps(36000,2,0,0); OFF(4);
    home(300,240); steps(99,2,0,0); OFF(4); step(2,0,0); ONA(60);
    /* 쉬는 중 준비 안 됨 */
    resting(); steps(6000,1,0,0); OFF(4); home(300,200); steps(150,1,0,0); OFF(4); step(2,0,0); ONA(100);
    resting(); step(1,0,0); OFF(4); step(2,0,0); OFF(4);
    /* 모자라게 된 그 주기에 거두면 끝 */
    charging100(); home(300,241); step(1,0,0); END();
    /* 끝내는 것들 */
    resting(); step(2,0,1); END(); home(300,0); steps(200,2,0,0); END();
    resting(); step(3,0,0); OFF(3); home(300,0); steps(200,2,0,0); END();
    resting(); step(0,0,0); OFF(0); home(300,0); steps(200,2,0,0); OFF(1);
    /* 쉬는 중 시작+정지는 예외가 아님 */
    resting(); step(2,1,0); step(2,1,1); END(); home(300,0); step(2,1,0); END();
    /* 정지만 떼면 여유가 모자랐다 돌아와도 끝난 그대로(REQ-6-A47) */
    charging100(); step(2,1,1); END(); home(300,241); step(2,1,0); END(); home(300,200); steps(200,2,0,0); END();
    /* 준비 안 됨 + 여유 모자람에서 시작하면 60초 */
    reset(); home(300,241); step(1,0,0); step(1,1,0); steps(600,1,0,0); OFF(4); step(1,0,0); OFF(1);
    reset(); home(300,241); step(1,0,0); step(1,1,0); steps(599,1,0,0); step(2,0,0); OFF(4); steps(2000,1,0,0); OFF(4);
}
static void t_sensor(void)
{
    int bad[] = {-1, 1001, INT32_MAX, INT32_MIN};
    for (int i = 0; i < 4; i++) {
        charging100(); in.home_load_da = bad[i]; step(2,0,0); ONA(100);
        in.home_limit_da = 280; step(2,0,0); ONA(80);
        in.home_limit_da = 259; step(2,0,0); OFF(4);
        charging100(); in.home_load_da = bad[i]; steps(600,2,0,0); ONA(100); step(2,0,0); OFF(4);
        steps(1000,2,0,0); OFF(4);
        in.home_load_da = 200; steps(99,2,0,0); OFF(4); step(2,0,0); ONA(100);
    }
    /* 정상값 한 번이면 60초를 다시 셈 */
    charging100(); in.home_load_da = -1; steps(600,2,0,0); in.home_load_da = 200; step(2,0,0);
    in.home_load_da = -1; steps(600,2,0,0); ONA(100); step(2,0,0); OFF(4);
    /* 경계값 0, 1000은 정상 */
    charging100(); home(1000,1000); step(2,0,0); OFF(4);
    /* 이상한 지 30초에 시작 */
    reset(); home(300,200); step(2,0,0); in.home_load_da = -1; steps(299,2,0,0); step(2,1,0); ONA(100);
    /* 정상값을 받은 적이 없음, 다시 켠 뒤도 같음 */
    for (int i = 0; i < 2; i++) {
        reset(); home(300,-1); step(2,0,0); step(2,1,0); OFF(4); steps(2000,2,0,0); OFF(4);
        in.home_load_da = 200; steps(99,2,0,0); OFF(4); step(2,0,0); ONA(100);
    }
}
static void t_over_home(void)
{
    charging100(); in.meas_a_da = 110; steps(500,2,0,0); ONA(100);
    in.meas_a_da = 111; steps(50,2,0,0); ONA(100); step(2,0,0); END(); steps(500,2,0,0); END();
    /* 여유가 줄었는데 차가 줄이지 않음: 줄인 다음 주기부터 셈 */
    charging(); in.meas_a_da = 160; home(300,200); steps(51,2,0,0); ONA(100); step(2,0,0); END();
    /* 끊는 주기에 여유도 모자라면 끝 */
    charging100(); in.meas_a_da = 111; steps(50,2,0,0); home(300,241); step(2,0,0); END();
}

/* ---- 사용자 신고 1~5 ---- */
/* 케이블 32A로 시작해 충전 중 */
static void charging320(int limit, int load)
{
    reset(); in.cable_a_da = 320; home(limit, load); step(2,0,0); step(2,1,0); step(2,0,0);
}
static void t_report_ramp(void)
{
    charging320(300,100); ONA(200);
    home(400,100);
    for (int i = 1; i <= 100; i++) { step(2,0,0); ONA(200 + i); }
    steps(50,2,0,0); ONA(300);
    home(400,250); step(2,0,0); ONA(150);                 /* 줄 때는 바로 */
    home(400,240); steps(9,2,0,0); ONA(159); step(2,0,0); ONA(160); step(2,0,0); ONA(160);
    in.home_load_da = -1; step(2,0,0); ONA(160);
    in.home_load_da = 0; step(2,0,0); ONA(161);           /* 센서가 돌아와 늘 때도 같음 */
    reset(); in.cable_a_da = 320; home(400,100); step(2,0,0); step(2,1,0); ONA(300); /* 시작은 바로 */
}
static void t_report_limit(void)
{
    int lim[] = {50, 0, 99};
    for (int i = 0; i < 3; i++) {
        charging320(200,0); ONA(200);
        in.home_limit_da = lim[i]; for (int k = 0; k < 200; k++) { step(2,0,0); ONA(200); }
        in.home_load_da = 50; step(2,0,0); ONA(150);
        in.home_load_da = 141; step(2,0,0); OFF(4);
        reset(); in.cable_a_da = 320; home(lim[i],0); step(2,0,0); step(2,1,0); ONA(200);
    }
    charging320(100,0); steps(200,2,0,0); ONA(100);
    in.home_limit_da = 99; steps(99,2,0,0); ONA(199); step(2,0,0); ONA(200); steps(50,2,0,0); ONA(200);
    in.home_limit_da = 100; step(2,0,0); ONA(100);
}
static void t_report_cancel(void)
{
    resting(); step(2,1,0); END(); step(2,0,0); END(); home(300,200); steps(4000,2,0,0); END();
    step(2,1,0); ONA(100);
    resting(); home(300,200); steps(50,2,0,0); step(2,1,0); END(); steps(500,2,1,0); END(); /* 10초를 세는 중 */
    resting(); step(1,0,0); step(1,1,0); END(); home(300,200); steps(500,2,0,0); END();
    resting(); step(2,1,0); step(2,0,0); step(2,1,0); OFF(4);  /* 취소 뒤 새로 누르면 새 요청 */
    /* 쉬기 전부터 누르고 있던 것은 새로 누른 것이 아님 */
    charging100(); step(2,1,0); home(300,241); steps(10,2,1,0); OFF(4);
    home(300,200); steps(100,2,1,0); ONA(100);
    reset(); home(300,241); step(2,0,0); step(2,1,0); steps(20,2,1,0); OFF(4);
}
/* 20주기 모자랐다가 돌아옴. 쉬기 시작한 호출부터 다시 붙는 호출까지의 주기 수 */
static int rest_length(void)
{
    int n = 0;
    home(300,241); step(2,0,0); OFF(4);
    while (n < 10000) { if (n == 19) home(300,200); step(2,0,0); n++; if (out.relay_a) break; }
    return n;
}
static void t_report_long(void)
{
    charging100();
    CHECK(rest_length() == 119); steps(600,2,0,0); CHECK(rest_length() == 119); steps(600,2,0,0);
    CHECK(rest_length() == 3000); steps(600,2,0,0); CHECK(rest_length() == 3000);
    steps(36000,2,0,0); CHECK(rest_length() == 119); CHECK(rest_length() == 119); CHECK(rest_length() == 3000);
    /* 첫 번째와 세 번째 사이가 딱 1시간 / 1주기 넘음 */
    for (int k = 0; k < 2; k++) {
        charging100(); CHECK(rest_length() == 119); CHECK(rest_length() == 119);
        steps(36000 - 240 - 1 + 1 + k,2,0,0); CHECK(rest_length() == (k ? 119 : 3000));
    }
    /* 5분이 다 되어 갈 때 여유가 끊기면 10초를 다시 셈 */
    charging100(); rest_length(); rest_length();
    home(300,241); step(2,0,0); home(300,200); steps(2949,2,0,0); home(300,241); step(2,0,0);
    home(300,200); steps(99,2,0,0); OFF(4); step(2,0,0); ONA(100);
    /* 전원을 다시 켜면 처음부터 */
    charging100(); CHECK(rest_length() == 119);
}

/* ---- 요청 3: 커넥터 두 개 ---- */
#define A(r,o,l) CHECK(out.relay_a == (r) && out.offer_a_da == (o) && out.lamp_a == (l))
#define B(r,o,l) CHECK(out.relay_b == (r) && out.offer_b_da == (o) && out.lamp_b == (l))
/* 한 번 충전한 뒤 끝나 잠겨 있음 */
#define AEND() CHECK(out.relay_a == 0 && out.offer_a_da == 0 && out.lamp_a == 4 && out.lock_a == 1)
#define BEND() CHECK(out.relay_b == 0 && out.offer_b_da == 0 && out.lamp_b == 4 && out.lock_b == 1)
#define AB(a) do { A(1,a,2); B(1,a,2); } while (0)
static void go(int n) { while (n--) call(); }
/* 버튼을 한 주기 눌렀다 뗀다. 확인할 출력은 누른 주기의 것이다. */
static void press(int a, int b) { in.start_btn_a = a; in.start_btn_b = b; call(); in.start_btn_a = in.start_btn_b = 0; }
static int two_hold = 1;   /* 두 대 시험에서 떼지 않고 대고 있는 카드. 정지 버튼은 그 커넥터만 듣는다 */
static void two(int cable_a, int cable_b, int limit, int load)
{
    reset(); in.cable_a_da = cable_a; in.cable_b_da = cable_b; home(limit, load);
    in.car_a = 2; go(1); in.car_b = 2; go(1); hold = two_hold; go(1); A(0,0,1); B(0,0,1);
    CHECK(out.user_a == 1 && out.user_b == 2);
}
/* A가 먼저 충전하고 B가 붙어 둘 다 충전 중 */
static void both(int cable_a, int cable_b, int limit, int load)
{
    two(cable_a, cable_b, limit, load); press(1,0); go(5); press(0,1); go(10);
    CHECK(out.relay_a && out.relay_b && out.offer_a_da == out.offer_b_da);
}
static void both_resting(int room)
{
    both(160,160,300,100); home(300,241); go(1); A(0,0,4); B(0,0,4); go(20); home(300,300-room);
}

static void t_join(void)
{
    two(160,160,300,100); press(1,0); A(1,160,2); B(0,0,1); in.meas_a_da = 160; go(20);
    press(0,1); A(1,100,2); B(0,0,4);                           /* A를 바로 낮춤 */
    for (int i = 1; i <= 9; i++) { go(1); A(1,100,2); B(0,0,4); }
    go(1); AB(100);                                             /* 측정값과 관계없이 1초 */
    /* 낮출 필요가 없어도 1초 */
    two(160,160,1000,0); press(1,0); press(0,1); A(1,160,2); go(9); B(0,0,4); go(1); AB(160);
    /* 기다리는 중 다시 눌러도 취소도 새로 세기도 아님(D-084) */
    two(160,160,1000,0); press(1,0); press(0,1); go(3); press(0,1); B(0,0,4); go(5); B(0,0,4); go(1); AB(160);
    /* 기다리던 차가 흔들리면 1초를 새로, A는 혼자일 때처럼 올라감 */
    two(160,160,300,100); press(1,0); press(0,1); go(5); in.car_b = 1; go(1); A(1,101,2); B(0,0,4);
    in.car_b = 2; go(1); A(1,100,2); go(9); B(0,0,4); go(1); AB(100);
    /* 준비 안 된 차에는 몫을 떼지 않고, 60초 제한은 그대로 */
    two(160,160,300,100); press(1,0); in.car_b = 1; press(0,1); A(1,160,2); B(0,0,4);
    go(600); A(1,160,2); B(0,0,4); go(1); B(0,0,1);
    /* 기다리는 동안 A가 멈추면 B를 바로 */
    two(160,160,300,100); press(1,0); press(0,1); go(3); in.stop_btn_a = 1; go(1); AEND(); B(1,160,2);
    /* 기다리는 동안 여유가 모자라면 둘 다 쉼 */
    two(160,160,300,100); press(1,0); press(0,1); go(3); home(300,241); go(1); A(0,0,4); B(0,0,4);
}
static void t_same_press(void)
{
    two(160,320,300,100); press(1,1); A(1,160,2); B(0,0,4);
    go(289); A(1,160,2); B(0,0,4); go(1); A(1,100,2); B(0,0,4); go(9); B(0,0,4); go(1); AB(100);
    two(160,320,500,100); press(1,1); go(300); AB(160);
    /* 여유가 12A 미만이어도 30초(D-116), 기다리는 중 A가 멈추면 바로 */
    two(160,160,300,200); press(1,1); A(1,100,2); B(0,0,4); go(289); A(1,100,2); go(10); A(1,50,2); B(0,0,4); go(1); AB(50);
    two(160,160,300,100); press(1,1); go(50); in.stop_btn_a = 1; go(1); AEND(); B(1,160,2);
    /* 차례를 기다린 시간은 60초 제한에 넣지 않음(CHG-027) */
    two(160,160,300,100); press(1,1); go(250); in.car_b = 1; go(601); B(0,0,4); go(1); B(0,0,1);
    /* 0.1초 어긋나면 1초 */
    two(160,160,300,100); press(0,1); B(1,160,2); press(1,0); A(0,0,4); B(1,100,2); go(9); A(0,0,4); go(1); AB(100);
    /* 충전 중 둘 다 정지를 눌러도 대고 있는 카드의 커넥터만 끊긴다. 정지만 떼도 다시 붙지 않는다(REQ-6-A47) */
    both(160,160,300,100); in.start_btn_a = in.start_btn_b = in.stop_btn_a = in.stop_btn_b = 1; go(3); AEND(); B(1,103,2);
    in.stop_btn_a = in.stop_btn_b = 0; go(1); AEND(); B(1,104,2); go(200); AEND(); B(1,160,2);
    /* 미리 함께 눌러 둔 두 차가 같은 순간에 준비됨: 12A 이상 10초, 미만 바로 */
    for (int k = 0; k < 2; k++) {
        two(160,160,300,k ? 181 : 180); in.car_a = in.car_b = 1; press(1,1); A(0,0,4); B(0,0,4); go(10);
        in.car_a = in.car_b = 2; go(1);
        if (k) { AB(59); continue; }
        A(1,120,2); B(0,0,4); go(99); B(0,0,4); go(1); AB(60);
    }
}
static void t_share(void)
{
    struct { int ca, cb, room, want; } t[] = { {320,320,300,150}, {320,100,300,100}, {100,320,300,100},
        {320,320,301,150}, {320,320,119,59}, {320,320,100,50}, {320,320,60,30} };
    for (int i = 0; i < 7; i++) { both(t[i].ca, t[i].cb, 400, 400 - t[i].room); go(5); AB(t[i].want); }
    /* 여유가 모자라도 한쪽을 세우지 않음. 6A 미만이면 둘 다 쉼 */
    both(160,160,300,180); AB(60); home(300,181); go(1); AB(59); home(300,240); go(1); AB(30);
    home(300,241); go(1); A(0,0,4); B(0,0,4);
    /* 늘 때는 함께 천천히 */
    both(320,320,300,100); home(400,100); go(1); AB(101); go(49); AB(150); go(9); AB(150);
    /* 올라가는 중인 차 옆에 붙으면 같은 전류에서 함께 올라감(D-087) */
    two(320,320,300,240); press(1,0); A(1,60,2); home(300,0); go(4); A(1,64,2);
    press(0,1); A(1,65,2); go(10); AB(75);
    /* 정지는 누른 쪽만, 남은 쪽은 천천히, 6A 미만이면 바로 6A */
    two_hold = 2;
    both(320,320,300,100); in.stop_btn_b = 1; go(1); A(1,101,2); BEND(); go(99); A(1,200,2);
    both(160,160,300,200); AB(50); in.stop_btn_b = 1; go(1); A(1,60,2); go(1); A(1,61,2); go(50); A(1,100,2);
    two_hold = 1;
    /* 덜 받는 차가 멈추면 끝 */
    both(160,160,300,181); in.car_a = 1; go(1); AEND(); B(1,60,2); in.car_a = 2; go(200); AEND(); B(1,119,2);
    /* 뒤에 온 차가 흔들려도 먼저 온 차는 계속 */
    both(160,160,300,200); in.car_b = 1; go(1); A(1,60,2); BEND(); in.car_b = 2; go(1); A(1,61,2); BEND();
    /* 과전류는 어긴 쪽만. 실제 합이 한도 안이면 5초 */
    both(160,160,300,260 - 40); AB(40); in.meas_a_da = 20; in.meas_b_da = 51; go(50); AB(40); go(1); A(1,60,2); BEND();
}
static void t_rest_two(void)
{
    both_resting(200); go(99); A(0,0,4); B(0,0,4); go(1); A(1,160,2); B(0,0,4);
    go(89); A(1,160,2); go(1); A(1,100,2); B(0,0,4); go(9); B(0,0,4); go(1); AB(100);
    both_resting(120); go(100); A(1,120,2); B(0,0,4); go(100); AB(60);
    both_resting(119); go(99); A(0,0,4); B(0,0,4); go(1); AB(59);
    /* 이어 갈 차례를 기다리는 B도 쉬는 중이라 시작을 누르면 취소 */
    both_resting(200); go(130); B(0,0,4); press(0,1); A(1,160,2); BEND(); go(500); BEND();
    /* 쉬다 취소하고 다시 누르면 10초를 기다리지 않음 */
    both_resting(200); press(1,0); AEND(); B(0,0,4); go(1); press(1,0); A(1,160,2); B(0,0,4);
    /* 옆 차가 충전 중이어도 쉰 차는 10초 + 1초 */
    both(160,160,300,100); in.car_a = 0; home(300,241); go(1); B(0,0,4); home(300,100);
    in.car_a = 2; go(1); press(1,0); A(1,160,2); go(97); A(1,160,2); go(1); A(1,100,2); B(0,0,4); go(9); B(0,0,4); go(1); AB(100);
}
/* A만 두 번 쉬게 한 뒤 세 번째로 쉬게 한다. 끝나면 세 번째 쉼을 시작한 주기이고 여유는 돌아와 있다. */
static void third_rest(void)
{
    two(160,160,300,100); press(1,0);
    for (int i = 0; i < 3; i++) { home(300,241); go(1); A(0,0,4); home(300,100); if (i < 2) { go(100); A(1,160,2); } }
}
static void t_long_two(void)
{
    /* A가 5분을 채우는 동안 B는 바로 충전, A는 5분 + 1초 */
    third_rest(); go(599); press(0,1); A(0,0,4); B(1,160,2); go(2399); A(0,0,4); B(1,160,2);
    go(1); A(0,0,4); B(1,100,2); go(9); A(0,0,4); go(1); AB(100);
    /* 준비 안 됨이었다가 다시 요구해도 5분 */
    third_rest(); press(0,1); in.car_a = 1; go(500); A(0,0,4); in.car_a = 2; go(1000); A(0,0,4); B(1,160,2);
    /* 횟수는 커넥터마다: B는 두 번째 쉼이라 10초 */
    third_rest(); press(0,1); B(1,160,2); home(300,241); go(1); home(300,100); go(99); B(0,0,4); go(1); B(1,160,2); A(0,0,4);
}
/* 1초 모자랐다가 돌아온 뒤 다시 붙기까지 */
static int back(void) { int n = 0; go(9); in.home_limit_da = 300; in.home_load_da = 200; while (n < 9000 && !out.relay_a) { go(1); n++; } return n; }
static void t_count(void)
{
    /* 차가 빠지면 새로 셈 */
    charging100(); rest_length(); rest_length(); step(0,0,0); step(2,0,0); step(2,1,0); step(2,0,0);
    CHECK(rest_length() == 119); CHECK(rest_length() == 119); CHECK(rest_length() == 3000);
    /* 꽂은 채 정지했다 다시 시작하면 이어서 셈 */
    charging100(); rest_length(); rest_length(); step(2,0,1); retap(); step(2,1,0); step(2,0,0); CHECK(rest_length() == 3000);
    for (int k = 0; k < 4; k++) {   /* 집 한도 감소, 센서 이상, 처음부터 모자람은 세지 않음 */
        charging100(); in.car_b = 0;
        for (int i = 0; i < 4; i++) {
            if (k == 0) { in.home_limit_da = 259; go(1); }
            if (k == 1) { in.home_load_da = -1; go(601); }
            if (k == 2) { step(2,0,1); retap(); home(300,241); step(2,1,0); step(2,0,0); }
            if (k == 3) { home(300,241); go(1); }   /* 견줌: 이것만 셈 */
            OFF(4); CHECK((back() == 100) == (k < 3 || i < 2)); step(2,0,0);
        }
        if (k < 3) CHECK(rest_length() == 119);
    }
}

/* ---- 요청 3 뒤의 신고 ---- */
static void t_report_surge(void)
{
    /* 신고 그대로: A가 20A, B가 25A */
    both(320,320,400,0); in.meas_a_da = 200; go(20); AB(200);
    in.meas_b_da = 250; go(1); A(1,201,2); BEND(); go(99); A(1,300,2);
    go(100); BEND(); in.meas_b_da = 0; press(0,1); B(0,0,4); go(10); CHECK(out.relay_b == 1);
    both(320,320,400,0); in.meas_a_da = 250; in.meas_b_da = 200; go(1); AEND(); B(1,201,2);   /* A도 같음 */
    /* 1.0A 넘게, 0.1초만 넘어도 (REQ-4-A15) */
    both(200,200,400,0); in.meas_a_da = 200; in.meas_b_da = 210; go(200); AB(200);
    in.meas_b_da = 211; go(1); in.meas_b_da = 0; A(1,200,2); BEND(); go(100); A(1,200,2); BEND();
    /* 옆 차가 실제로 쓰는 전류로 따짐 (REQ-4-A13, A16) */
    both(200,200,400,0); in.meas_a_da = 100; in.meas_b_da = 220; go(50); AB(200); go(1); A(1,200,2); BEND();
    both(200,200,400,0); in.meas_a_da = 180; in.meas_b_da = 220; go(1); AB(200); in.meas_b_da = 221; go(1); A(1,200,2); BEND();
    /* 집 한도가 넉넉하거나 한 대뿐이면 5초 */
    both(200,200,600,0); in.meas_a_da = 200; in.meas_b_da = 250; go(50); AB(200); go(1); A(1,200,2); BEND();
    charging320(200,0); in.meas_a_da = 400; steps(50,2,0,0); ONA(200); step(2,0,0); END();
    /* 새로 붙어 4A를 받은 차가 6A를 쓰면 바로, 16A에서 줄어 4A가 된 차는 5초 (REQ-4-A14, A17) */
    both(160,160,300,220); AB(40); in.meas_a_da = 40; in.meas_b_da = 60; go(1); A(1,60,2); BEND();
    two(160,160,300,220); press(1,0); in.meas_a_da = 80; go(5); press(0,1); A(1,40,2); in.meas_a_da = 60; in.meas_b_da = 40;
    go(50); AB(40); go(1); AEND(); B(1,60,2);
    /* 내준 전류를 줄였는데 차가 아직 안 줄인 것은 5초(REQ-2-A2, REQ-3-A3) */
    both(320,320,400,0); in.meas_a_da = in.meas_b_da = 200; go(5); home(400,200); go(51); AB(100); go(1); AEND(); BEND();
    two(320,320,300,0); in.meas_a_da = 300; press(1,0); press(0,1); go(20); AB(150);
    /* 줄이는 중이라도 줄이기 전 값보다 1.0A 넘게 많으면 바로 */
    both(320,320,400,0); in.meas_b_da = 200; go(5); home(400,200); go(10); in.meas_b_da = 211; go(1); A(1,101,2); BEND();
    /* 끊긴 뒤 정지를 뗀다고 다시 붙지 않음 */
    both(320,320,400,0); in.start_btn_b = in.stop_btn_b = 1; in.meas_a_da = 200; in.meas_b_da = 250; go(1); in.stop_btn_b = 0; in.meas_b_da = 0; go(50); BEND();
}
/* 다 찬 A 옆에서 B가 혼자 충전 중이고 A의 차가 다시 요구함 */
static void full_again(void)
{
    both(160,160,300,100); in.car_a = 3; go(1); A(0,0,3); go(100); in.car_a = 2; go(5); AEND(); B(1,160,2);
}
static void t_report_refill(void)
{
    full_again(); press(1,0); A(0,0,4); B(1,160,2);
    go(5989); A(0,0,4); B(1,160,2); go(1); B(1,100,2); go(9); A(0,0,4); go(1); AB(100);
    /* 한 번 붙은 뒤 정지했다 다시 시작하면 예전처럼 1초. 다시 다 차면 또 10분 */
    in.stop_btn_a = 1; go(1); retap(); press(1,0); go(10); CHECK(out.relay_a == 1);
    in.car_a = 3; go(1); in.car_a = 2; press(1,0); go(5999); A(0,0,4); go(1); CHECK(out.relay_a == 1);
    /* 다시 눌러도 남은 시간은 그대로 */
    full_again(); press(1,0); go(3000); press(1,0); A(0,0,4); go(2998); A(0,0,4); go(1); AB(100);
    /* 정지하면 취소, 다시 누르면 다시 10분 */
    full_again(); press(1,0); go(3000); in.stop_btn_a = 1; go(1); AEND(); retap(); press(1,0); go(5999); A(0,0,4); go(1); AB(100);
    /* 차의 요구가 흔들려도 누른 때부터 10분, 붙기 직전이면 1초는 둠 */
    full_again(); press(1,0); go(100); in.car_a = 1; go(100); in.car_a = 2; go(5799); A(0,0,4); go(1); AB(100);
    full_again(); press(1,0); go(5990); in.car_a = 1; go(5); A(0,0,4); in.car_a = 2; go(1); A(0,0,4); B(1,100,2); go(9); A(0,0,4); go(1); AB(100);
    /* B가 끝나면 바로, B가 충전 중이 아니었으면 바로 */
    full_again(); press(1,0); go(100); in.car_b = 3; go(1); A(1,160,2); B(0,0,3);
    two_hold = 2; full_again(); two_hold = 1; in.stop_btn_b = 1; go(1); in.stop_btn_b = 0; press(1,0); A(1,160,2); retap(); press(0,1); go(10); AB(100);
    /* 함께 쉬었다 이어 가도 B가 먼저, A는 누른 때부터 10분 */
    full_again(); press(1,0); go(99); home(300,241); go(1); A(0,0,4); B(0,0,4); home(300,100);
    go(100); A(0,0,4); B(1,160,2); go(5799); A(0,0,4); go(1); AB(100);
    /* 차를 바꿔 꽂으면 1초 */
    full_again(); in.car_a = 0; go(1); in.car_a = 2; press(1,0); go(9); A(0,0,4); go(1); AB(100);
    /* B도 같음 */
    both(160,160,300,100); in.car_b = 3; go(1); in.car_b = 2; press(0,1); go(5989); A(1,160,2); go(10); B(0,0,4); go(1); AB(100);
}

/* ---- 요청 4: 예약 ---- */
static void clk(int h, int m) { in.clock_min = h * 60 + m; }
static void sched(int start, int end) { in.sched_on_a = 1; in.sched_start_a_min = start; in.sched_end_a_min = end; }
/* 예약 23:00~07:00, 20:00에 충전을 요구하는 차가 A에 꽂혀 있음 */
static void evening(void) { reset(); home(400,200); sched(1380,420); clk(20,0); step(2,0,0); OFF(1); step(2,1,0); OFF(4); step(2,0,0); OFF(4); }
static void night(void) { evening(); clk(23,0); step(2,0,0); ONA(160); clk(1,0); steps(20,2,0,0); ONA(160); }
/* 그날 밤은 끝, 다음 날 23:00에 다시 */
static void rest_of_night(void)
{
    int lock = out.lock_a;   /* 그날 밤 충전한 적이 있으면 잠긴 채 끝나 기다림을 보인다 */
    steps(300,2,0,0); OFF(lock ? 4 : 1); clk(6,59); steps(9,2,0,0); OFF(lock ? 4 : 1); CHECK(out.lock_a == lock); clk(7,0); step(2,0,0); OFF(4);
    clk(22,59); step(2,0,0); OFF(4); clk(23,0); step(2,0,0); ONA(160);
}
static void t_sched_window(void)
{
    struct { int s, e; } w[] = { {1380,420}, {60,300}, {600,600}, {0,1439}, {1439,0} };
    for (int k = 0; k < 5; k++) {
        reset(); in.car_a = 2; sched(w[k].s, w[k].e); in.clock_min = 700; go(1); press(1,0);
        for (int day = 0; day < 2; day++) for (int t = 0; t < 1440; t++) {
            int s = w[k].s, e = w[k].e, inside = s <= e ? s <= t && t < e : t >= s || t < e;
            in.clock_min = t; go(1);
            if (inside) ONA(160); else OFF(s == e ? 1 : 4);
        }
    }
    evening(); clk(22,59); steps(600,2,0,0); OFF(4); clk(23,0); step(2,0,0); ONA(160);
    clk(6,59); step(2,0,0); ONA(160); clk(7,0); step(2,0,0); OFF(4);                      /* 덜 차도 끝 */
    /* 낮에는 시작을 눌러도, 쉬다 와도, 이미 충전 중이었어도 안 됨 */
    clk(12,0); step(2,1,0); OFF(4); steps(700,2,0,0); OFF(4); clk(23,0); step(2,0,0); ONA(160);
    clk(7,0); step(2,1,1); END(); step(2,1,0); OFF(4);
    charging(); clk(12,0); step(2,0,0); ONA(160); sched(1380,420); step(2,0,0); OFF(4);
    in.sched_on_a = 0; step(2,0,0); ONA(160);
    evening(); home(400,350); clk(23,0); step(2,0,0); OFF(4); clk(6,59); steps(50,2,0,0); home(400,200); clk(7,0); steps(200,2,0,0); OFF(4);
    evening(); step(1,0,0); OFF(4); in.sched_on_a = 0; step(1,0,0); OFF(1); step(3,0,0); in.sched_on_a = 1; step(3,0,0); OFF(3);
}
static void t_sched_start(void)
{
    /* 늦게 준비되거나 늦게 꽂음. 누른 시작의 60초도 예약 시간 안에서는 세지 않음 */
    evening(); step(1,0,0); OFF(4); clk(23,0); steps(3000,1,0,0); OFF(4); clk(23,5); step(2,0,0); ONA(160);
    evening(); step(0,0,0); OFF(0); clk(1,0); step(0,0,0); step(2,0,0); ONA(160);
    evening(); clk(23,0); step(1,0,0); step(1,1,0); steps(5000,1,0,0); OFF(4); step(2,0,0); ONA(160);
    /* 여유가 모자라면 쉬었다가 저절로, 5.9A이면 10분이 지나도 안 함 */
    evening(); home(400,341); clk(23,0); step(2,0,0); OFF(4); steps(6100,2,0,0); OFF(4);
    home(400,340); steps(99,2,0,0); OFF(4); step(2,0,0); ONA(60);
    /* 끄면 이어 가고, 끝 시각도 없어짐 */
    night(); in.sched_on_a = 0; clk(8,0); steps(10,2,0,0); ONA(160);
    /* 예약 시간 안에 전원이 돌아와도 카드를 다시 대야 함(CHG-029) */
    night(); autocard = 0; in.card_id = 0; ctrl_init(); steps(50,2,0,0); OFF(1); in.card_id = 1; step(2,0,0); ONA(160);
}
static void t_sched_skip(void)
{
    night(); step(2,0,1); END(); rest_of_night();
    night(); step(2,0,1); steps(9,2,0,0); step(2,1,0); END(); retap(); step(2,1,0); ONA(160); clk(7,0); step(2,0,0); OFF(4);
    night(); step(1,0,0); END(); rest_of_night();
    night(); step(3,0,0); OFF(3); step(2,0,0); END(); rest_of_night();
    night(); in.meas_a_da = 171; steps(51,2,0,0); in.meas_a_da = 0; END(); rest_of_night();
    night(); home(400,341); step(2,0,0); OFF(4); step(2,1,0); END(); home(400,200); rest_of_night();   /* 쉬는 중 취소 */
    night(); home(400,350); step(2,0,0); OFF(4); step(3,0,0); home(400,200); step(2,0,0); END(); rest_of_night();
    /* 전기가 통한 적 없이 다 찼다고 한 차 */
    evening(); clk(23,0); step(3,0,0); OFF(3); clk(3,0); step(2,0,0); ONA(160);
    evening(); home(400,350); clk(23,0); step(2,0,0); step(3,0,0); home(400,200); step(2,0,0); ONA(160);
    /* 저녁에 정지, 시작 버튼이나 시각 바꾸기나 다시 꽂기로 되살림 */
    evening(); step(2,0,1); OFF(1); step(2,0,0); OFF(1); clk(23,0); step(2,0,0); rest_of_night();
    evening(); step(2,0,1); step(2,0,0); clk(22,0); step(2,1,0); OFF(4); clk(23,0); step(2,0,0); ONA(160);
    evening(); step(2,0,1); step(2,0,0); clk(21,0); sched(1320,420); step(2,0,0); OFF(4); clk(22,0); step(2,0,0); ONA(160);
    night(); step(2,0,1); in.sched_on_a = 0; step(2,0,0); END(); in.sched_on_a = 1; step(2,0,0); ONA(160);
    night(); step(2,0,1); step(0,0,0); step(2,0,0); ONA(160);
    night(); step(2,0,1); steps(5,2,0,1); step(2,1,1); step(2,1,0); END();
}
static void both_sched(int room)
{
    two(160,160,400,400-room); sched(1380,420); in.sched_on_b = 1; in.sched_start_b_min = 1380; in.sched_end_b_min = 420;
    clk(22,59); go(1); A(0,0,1); B(0,0,1); press(1,1); go(5); A(0,0,4); B(0,0,4); clk(23,0); go(1);
}
/* 신고 4-1: 예약 시각을 기다리던 차의 예약을 끄면 바로 충전 */
static void t_report_sched_off(void)
{
    evening(); clk(12,0); steps(50,2,0,0); OFF(4); in.sched_on_a = 0; step(2,0,0); ONA(160); steps(1000,2,0,0); ONA(160);
    step(2,0,1); END(); steps(100,2,0,0); END();                              /* 그 뒤는 보통 충전과 같음 */
    night(); clk(7,0); step(2,0,0); OFF(4); in.sched_on_a = 0; step(2,0,0); ONA(160);   /* 덜 찬 채 다음 날을 기다림 */
    evening(); home(400,341); in.sched_on_a = 0; step(2,0,0); OFF(4); home(400,200); steps(100,2,0,0); ONA(160);
    /* 기다리던 것이 아니면 그대로: 정지해 둠, 정지와 함께, 시작과 끝이 같음, 완료, 준비 안 됨, 끈 뒤 꽂음 */
    evening(); step(2,0,1); step(2,0,0); OFF(1); in.sched_on_a = 0; steps(50,2,0,0); OFF(1);
    evening(); in.sched_on_a = 0; step(2,0,1); OFF(1); steps(50,2,0,0); OFF(1);
    evening(); sched(600,600); step(2,0,0); OFF(1); in.sched_on_a = 0; steps(50,2,0,0); OFF(1);
    evening(); step(3,0,0); OFF(3); in.sched_on_a = 0; step(3,0,0); OFF(3); steps(50,2,0,0); OFF(1);
    evening(); step(1,0,0); in.sched_on_a = 0; step(1,0,0); OFF(1); steps(50,2,0,0); OFF(1);
    evening(); step(0,0,0); in.sched_on_a = 0; steps(50,2,0,0); OFF(1);
}
static void t_report_sched_off_two(void)
{
    two(160,160,300,100); sched(1380,420); clk(12,0); press(1,1); A(0,0,4); B(1,160,2);
    in.sched_on_a = 0; go(1); A(0,0,4); B(1,100,2); go(9); A(0,0,4); go(1); AB(100);
}
static void t_sched_two(void)
{
    both_sched(200); A(1,160,2); B(0,0,4); go(99); B(0,0,4); go(1); AB(100);
    in.stop_btn_a = 1; go(1); AEND(); B(1,101,2); clk(7,0); go(1); B(0,0,4);     /* 커넥터마다 따로 */
    both_sched(119); AB(59);
    /* 옆 차가 충전 중이면 1초, 끝나면 남은 차는 계속 */
    two(160,160,300,100); sched(1380,420); clk(22,59); press(1,1); B(1,160,2); A(0,0,4); clk(23,0); go(1);
    A(0,0,4); B(1,100,2); go(10); AB(100); clk(7,0); go(1); A(0,0,4); B(1,101,2);
    /* 다 찼던 차는 10분 뒤 */
    both(160,160,300,100); in.car_a = 3; go(100); in.car_a = 2; sched(1380,420); clk(22,59); go(1); A(0,0,4); B(1,160,2);
    clk(23,0); go(1); A(0,0,4); B(1,160,2); go(5989); B(1,160,2); go(10); A(0,0,4); go(1); AB(100);
}

/* ---- 요청 5: 카드, 잠금 ---- */
#define UA(l,u) CHECK(out.lock_a == (l) && out.user_a == (u))
#define UB(l,u) CHECK(out.lock_b == (l) && out.user_b == (u))
#define MSG(m) CHECK(out.card_msg == (m))
static void card(int id) { in.card_id = id; call(); }
static void tap(int id) { card(id); card(0); }
/* 아무 카드도 대지 않은 채 시작 */
static void bare(int car_a, int car_b) { reset(); autocard = 0; home(300,100); in.car_a = car_a; in.car_b = car_b; go(1); }
static void charging_card(int id) { bare(2,0); tap(id); press(1,0); ONA(160); UA(1,id); go(5); }
static void t_card_grant(void)
{
    bare(2,0); OFF(1); UA(0,0); MSG(0); press(1,0); OFF(1); go(50); OFF(1); UA(0,0);      /* 카드 없이 시작 */
    int no[] = {99, 51, 98};
    for (int i = 0; i < 3; i++) { bare(2,0); card(no[i]); go(3); MSG(2); UA(0,0); card(0); MSG(0); press(1,0); OFF(1); }
    int yes[] = {1, 5, 50};
    for (int i = 0; i < 3; i++) { bare(2,0); card(yes[i]); MSG(1); UA(0,yes[i]); OFF(1); go(9); MSG(1); card(0); MSG(0); press(1,0); ONA(160); UA(1,yes[i]); }
    bare(0,0); card(5); MSG(2); UA(0,0); in.car_a = 2; go(5); MSG(2); UA(0,0); card(0); card(5); MSG(1); UA(0,5);  /* 꽂기 전에 댄 카드 */
    bare(1,0); tap(5); press(1,0); OFF(4); UA(0,5); in.stop_btn_a = 1; go(1); OFF(1); UA(0,5);   /* 잠기기 전 정지는 누구나 */
    in.stop_btn_a = 0; press(1,0); in.car_a = 2; go(1); ONA(160); in.car_a = 0; go(1); OFF(0); UA(0,0);
    in.car_a = 2; go(1); press(1,0); OFF(1);
}
static void t_card_expire(void)
{
    bare(2,0); card(1); card(0); go(5998); press(1,0); ONA(160); UA(1,1);               /* 6000번째 뒤, 딱 10분 */
    bare(2,0); card(1); go(5999); press(1,0); ONA(160);                                 /* 계속 대고 있어도 처음 댄 때부터 센다 */
    bare(2,0); card(1); go(6000); press(1,0); OFF(1); UA(0,0);
    bare(2,0); card(1); card(0); go(5999); UA(0,1); press(1,0); OFF(1); UA(0,0);        /* 6001번째 뒤 */
    bare(2,0); tap(1); go(4000); tap(1); go(5998); UA(0,1); press(1,0); ONA(160);       /* 다시 대면 새로 셈 */
    /* 시작한 카드는 10분이 지나도, 잠금을 풀어도 차를 뽑을 때까지 남음 */
    charging_card(1); go(7000); ONA(160); card(1); OFF(1); UA(0,1); MSG(1); card(0); go(36000); UA(0,1);
    press(1,0); OFF(1); tap(1); press(1,0); ONA(160); UA(1,1); tap(1); in.car_a = 0; go(1); OFF(0); UA(0,0);
}
static void t_card_lock(void)
{
    int other[] = {0, 2, 99};
    for (int i = 0; i < 3; i++) {   /* 남은 충전도 쉼도 못 멈춤 */
        charging_card(1); card(other[i]); MSG(i ? 2 : 0);
        in.stop_btn_a = 1; go(100); ONA(160); UA(1,1); in.start_btn_a = 1; go(3); ONA(160); in.stop_btn_a = 0; go(3); ONA(160); in.start_btn_a = 0; go(3); ONA(160);
        home(300,241); go(1); END(); in.stop_btn_a = 1; go(10); END(); in.stop_btn_a = 0; home(300,100); go(99); END(); go(1); ONA(160);
        /* 시작을 새로 눌러 취소하는 것만 누구나. 잠금은 남음 */
        home(300,241); go(1); press(1,0); END(); home(300,100); go(200); END(); press(1,0); ONA(160); UA(1,1);
        home(300,241); go(1); in.start_btn_a = in.stop_btn_a = 1; go(1); END(); in.start_btn_a = in.stop_btn_a = 0; home(300,100); go(200); END();
    }
    /* 끝난 까닭과 관계없이 카드를 새로 댈 때까지 잠김. 다 차면 완료 */
    charging_card(1); in.car_a = 3; go(100); OFF(3); UA(1,1); tap(2); tap(99); OFF(3); UA(1,1); card(1); OFF(3); UA(0,1); MSG(1);
    card(0); in.car_a = 2; go(1); OFF(1); UA(0,1);
    charging_card(1); in.car_a = 1; go(100); END(); card(1); OFF(1); UA(0,1);
    charging_card(1); in.meas_a_da = 171; go(51); END(); in.meas_a_da = 0; tap(2); END(); card(1); OFF(1); UA(0,1);
    charging_card(1); in.car_a = 0; go(1); OFF(0); UA(0,0);
    /* 새로 대면 끊기고 풀림, 카드를 다시 대고 시작하면 다시 잠김(신고 5-1) */
    charging_card(1); card(1); OFF(1); UA(0,1); go(20); OFF(1); card(0); press(1,0); OFF(1); tap(1); OFF(1); press(1,0); ONA(160); UA(1,1);
    charging_card(1); in.start_btn_a = 1; card(1); OFF(1); UA(0,1);                     /* 함께 눌러도 카드가 이김 */
    /* 댄 채 시작하면 계속 충전, 떼었다 대면 끝. 댄 채 정지하면 잠긴 채 끊김 */
    bare(2,0); card(1); press(1,0); go(600); ONA(160); UA(1,1); MSG(1); card(0); card(1); OFF(1); UA(0,1);
    bare(2,0); card(1); press(1,0); go(5); in.stop_btn_a = 1; go(1); END(); UA(1,1); go(5); END(); in.stop_btn_a = 0; go(50); END();
    bare(2,0); card(1); in.start_btn_a = 1; go(3); in.stop_btn_a = 1; go(3); END(); in.stop_btn_a = 0; go(1); END();
    /* 쉬는 중에도 주인은 끝낼 수 있음 */
    charging_card(1); home(300,241); go(5); END(); card(1); OFF(1); UA(0,1); card(0); home(300,100); go(300); OFF(1);
}
static void t_card_two(void)
{
    /* 두 곳에 함께 걸린 카드는 시작을 누른 쪽, 함께 누르면 A(CHG-023) */
    bare(2,2); card(5); MSG(1); UA(0,5); UB(0,5); card(0); go(100); press(0,1); A(0,0,1); UA(0,0); B(1,160,2); UB(1,5);
    bare(2,2); tap(5); press(1,1); A(1,160,2); UA(1,5); B(0,0,1); UB(0,0);
    bare(2,0); tap(5); in.car_b = 2; go(1); UB(0,0); card(5); MSG(1); UA(0,5); UB(0,5); in.car_a = 0; go(1); UA(0,0); UB(0,0);
    bare(2,2); tap(5); go(5999); UA(0,5); UB(0,5); go(1); UA(0,0); UB(0,0);
    /* 쓰고 있는 카드는 옆에 걸리지 않음: 새로 대면 A가 끝남. 다른 카드는 빈 쪽에 걸림 */
    bare(2,2); tap(5); press(1,0); go(3); card(5); MSG(1); A(0,0,1); UA(0,5); UB(0,0); card(0);
    tap(5); UB(0,0); tap(7); UA(0,5); UB(0,7); press(1,1); A(1,160,2); go(300); AB(100); UA(1,5); UB(1,7);
    card(8); MSG(2); UA(1,5); UB(1,7); card(7); MSG(1); B(0,0,1); A(1,101,2); UB(0,7); UA(1,5);
    charging_card(5); card(7); MSG(2); UA(1,5); card(5); MSG(1);                        /* B가 비어 있음 */
    charging_card(5); in.car_b = 2; go(1); press(0,1); B(0,0,1); UB(0,0); go(50); B(0,0,1);
}
static void evening_bare(void) { bare(0,0); sched(1380,420); clk(20,0); in.car_a = 2; go(1); OFF(1); }
static void t_card_sched(void)
{
    evening_bare(); clk(23,0); go(50); OFF(1); UA(0,0); press(1,0); OFF(1); card(1); ONA(160); UA(1,1);   /* 밤에 댐 */
    evening_bare(); tap(1); OFF(1); UA(0,1); go(5999); UA(0,1); go(1); UA(0,0); clk(23,0); go(50); OFF(1);
    evening_bare(); tap(1); go(3000); press(1,0); OFF(4); go(9000); OFF(4); UA(0,1); clk(23,0); go(1); ONA(160); UA(1,1);
    evening_bare(); clk(22,55); tap(1); go(3000); clk(23,0); go(1); ONA(160);
    clk(7,0); go(1); END(); go(9000); END(); clk(23,0); go(1); ONA(160);                /* 다음 날도(REQ-5-A33) */
    clk(7,0); go(1); clk(8,0); card(1); OFF(4); UA(0,1); card(0); go(9000); OFF(4); clk(23,0); go(1); ONA(160); UA(1,1);  /* 풀어도(REQ-5-A41) */
    clk(1,0); go(1); card(1); OFF(1); UA(0,1); card(0); go(100); OFF(1); tap(1); OFF(1); UA(0,1);   /* 카드로 끝낸 밤은 그대로 끝 */
    clk(7,0); go(1); OFF(4); clk(23,0); go(1); ONA(160);
    evening_bare(); in.car_a = 3; tap(1); press(1,0); OFF(3); go(6001); UA(0,0);        /* 다 찬 차는 걸리지 않음 */
    /* 신고 4-1: 카드를 안 댔으면 예약을 꺼도 시작하지 않음. 카드만 댔어도 인증이 살아 있으면 시작함(REQ-7-A51) */
    evening_bare(); in.sched_on_a = 0; go(50); OFF(1);
    evening_bare(); tap(1); in.sched_on_a = 0; go(1); ONA(160); UA(1,1);
    evening_bare(); tap(1); go(5998); in.sched_on_a = 0; go(1); ONA(160); UA(1,1);
    evening_bare(); tap(1); go(5999); in.sched_on_a = 0; go(50); OFF(1); UA(0,0);
    evening_bare(); in.car_b = 2; go(1); tap(5); in.sched_on_a = 0; go(50); A(0,0,1); UA(0,5); UB(0,5);   /* 함께 걸린 카드(REQ-7-A63) */
    evening_bare(); tap(1); press(1,0); go(7000); in.sched_on_a = 0; go(1); ONA(160); UA(1,1);
    /* 함께 걸린 카드는 예약 시작 시각이 온 쪽으로. 이미 예약 시간 안이면 버튼을 기다림 */
    evening_bare(); in.car_b = 2; clk(22,55); go(1); tap(5); go(10); clk(23,0); go(1); A(1,160,2); UA(1,5); B(0,0,1); UB(0,0);
    evening_bare(); in.car_b = 2; clk(1,0); go(1); tap(5); go(100); A(0,0,1); UA(0,5); UB(0,5); press(0,1); B(1,160,2); UA(0,0); UB(1,5);
}

/* ---- 요청 5 뒤의 신고 ---- */
static void t_report_restart(void)
{
    /* 카드를 다시 대어 멈춤: 누가 언제 몇 번을 눌러도, 다른 카드를 대도 안 됨 */
    int gap[] = {0, 1, 50, 7000};
    for (int i = 0; i < 4; i++) {
        charging_card(1); tap(1); go(gap[i]); press(1,0); OFF(1); UA(0,1); go(100); press(1,0); go(700); OFF(1);
        tap(2); tap(99); press(1,0); OFF(1); go(1); in.start_btn_a = 1; card(1); ONA(160); UA(1,1);   /* 대면서 누르면 됨 */
    }
    charging_card(1); card(1); go(5); press(1,0); go(50); OFF(1);                       /* 멈춘 카드를 계속 대고 있어도 */
    /* 카드를 댄 채 정지 버튼으로 멈춤. 다시 대면 잠금이 풀리고 시작할 수 있음 */
    bare(2,0); card(1); press(1,0); go(5); in.stop_btn_a = 1; go(1); in.stop_btn_a = 0; go(1); press(1,0); END(); card(0);
    press(1,0); go(50); END(); tap(1); OFF(1); press(1,0); ONA(160);
    charging_card(1); in.stop_btn_a = 1; card(1); OFF(1); in.stop_btn_a = 0; card(0); press(1,0); go(50); OFF(1);
    /* 쉬는 중에 멈춤, 차가 준비 안 됨 */
    charging_card(1); home(300,241); go(5); tap(1); home(300,100); press(1,0); go(300); OFF(1);
    charging_card(1); tap(1); in.car_a = 1; go(1); press(1,0); OFF(1); in.car_a = 2; go(50); OFF(1);
    /* 다시 댄 카드도 10분 */
    charging_card(1); tap(1); card(1); go(5999); in.start_btn_a = 1; go(1); ONA(160);
    charging_card(1); tap(1); card(1); go(6000); press(1,0); OFF(1); UA(0,1); card(0); tap(1); press(1,0); ONA(160);
    /* 옆 커넥터는 그대로 */
    bare(2,2); tap(5); press(1,0); tap(7); press(0,1); go(20); AB(100); tap(5); A(0,0,1); go(5); press(1,0); go(20); A(0,0,1); B(1,128,2);   /* 1초에 1.0A씩 28주기 */
    /* 시작한 사람이 멈춘 것이 아니면 예전처럼 카드 없이 다시 시작 */
    charging_card(1); in.car_a = 1; go(1); in.car_a = 2; go(1); END(); press(1,0); ONA(160);
    charging_card(1); in.car_a = 3; go(1); tap(1); in.car_a = 2; go(1); OFF(1); press(1,0); ONA(160);
    charging_card(1); in.meas_a_da = 171; go(51); in.meas_a_da = 0; END(); press(1,0); ONA(160);
    charging_card(1); in.car_a = 0; go(1); in.car_a = 2; tap(1); press(1,0); ONA(160);
    /* 예약: 그 밤에는 시작 버튼도 저절로도 안 되고, 다음 날에는 카드 없이 저절로 */
    evening_bare(); tap(1); press(1,0); clk(23,0); go(5); clk(1,0); tap(1); press(1,0); go(50); OFF(1);
    clk(7,0); go(1); OFF(4); press(1,0); OFF(4); go(7000); clk(23,0); go(1); ONA(160);
    evening_bare(); tap(1); press(1,0); clk(23,0); go(5); clk(1,0); tap(1); tap(1); press(1,0); ONA(160);
}

/* ---- 요청 6: 고장, 뜨거움 ---- */
#define FA(f,n) CHECK(out.fault_a == (f) && out.need_reset_a == (n))
#define FB(f,n) CHECK(out.fault_b == (f) && out.need_reset_b == (n))
static void leak(int n) { in.leak_a = 1; go(n); in.leak_a = 0; }
/* 이미 충전 중일 때 한 번 고장 나고 1분 뒤 이어서 충전함 */
static void fault_once(void) { leak(1); FA(1,0); OFF(4); go(600); FA(1,0); OFF(4); go(1); FA(0,0); ONA(160); UA(1,1); }
static void latch(void) { charging_card(1); fault_once(); fault_once(); leak(1); FA(1,1); OFF(4); UA(0,1); go(1); }
/* 요청 10: 리셋 버튼은 정비 모드에서만 듣는다. */
static void push_reset(void) { in.service_key = in.reset_btn = 1; go(1); in.service_key = in.reset_btn = 0; }
static void t_fault(void)
{
    charging_card(1); fault_once();
    in.temp_a_dc = 900; go(1); FA(0,0); CHECK(out.relay_a == 1);
    in.temp_a_dc = 901; go(1); FA(2,0); OFF(4); UA(0,1);
    in.leak_a = 1; go(1); FA(1,0); in.leak_a = 0; go(1); FA(2,0);                       /* 겹치면 누설 */
    in.temp_a_dc = 880; go(600); FA(2,0); OFF(4); go(1); FA(0,0); ONA(80); UA(1,1);     /* 아직 뜨거우면 절반 */
    /* 1분 안에 다시 생기면 1분만 다시, 횟수는 그대로 */
    charging_card(1); for (int i = 0; i < 5; i++) { leak(2); go(300); FA(1,0); } go(300); FA(1,0); go(1); FA(0,0); ONA(160);
    /* 남이 누른 버튼은 취소가 아님. 고장이 끝나고 여유를 기다리는 동안 정지는 그대로, 시작은 취소 */
    charging_card(1); leak(1); press(1,0); OFF(4); in.stop_btn_a = 1; go(3); OFF(4); in.stop_btn_a = 0; in.start_btn_a = in.stop_btn_a = 1; go(2);
    in.start_btn_a = in.stop_btn_a = 0; go(594); OFF(4); go(1); FA(0,0); ONA(160);
    charging_card(1); leak(1); home(300,241); go(601); FA(0,0); OFF(4); UA(0,1); in.stop_btn_a = 1; go(5); OFF(4); in.stop_btn_a = 0; go(1);
    home(300,100); go(99); OFF(4); go(1); ONA(160);
    leak(1); home(300,241); go(601); press(1,0); OFF(1); home(300,100); go(300); OFF(1);
    /* 주인의 카드, 차를 뽑음 */
    charging_card(1); leak(1); tap(1); OFF(1); UA(0,1); go(700); FA(0,0); OFF(1); press(1,0); OFF(1); tap(1); press(1,0); ONA(160);
    charging_card(1); leak(1); in.stop_btn_a = 1; card(1); OFF(1); in.stop_btn_a = 0; card(0); go(700); press(1,0); OFF(1);
    charging_card(1); leak(1); in.car_a = 0; go(1); OFF(0); FA(1,0); in.car_a = 2; go(700); OFF(1); FA(0,0);
    /* 고장인 동안 차가 준비 안 됨으로 바뀌어도 이어 감 */
    charging_card(1); leak(1); in.car_a = 1; go(6000); OFF(4); in.car_a = 2; go(1); ONA(160);
    /* 다 찬 채 잠긴 커넥터도 풀리고, 고장이 끝나도 다시 잠그지 않음 */
    charging_card(1); in.car_a = 3; go(1); UA(1,1); leak(1); OFF(3); UA(0,1); go(700); OFF(3); UA(0,1); FA(0,0);
}
static void t_latch(void)
{
    latch(); go(36000); FA(1,1); OFF(4);
    in.leak_a = 1; push_reset(); FA(1,1); in.leak_a = 0; go(5); FA(1,1);                /* 원인이 있으면 안 받음 */
    press(1,0); OFF(4); in.stop_btn_a = 1; go(1); in.stop_btn_a = 0; go(1); OFF(4);     /* 남이 취소 못 함 */
    push_reset(); FA(0,0); ONA(160); UA(1,1); fault_once(); fault_once(); leak(1); FA(1,1);   /* 다시 첫 번째부터 */
    /* 뽑아도 안 풀림 */
    in.car_a = 0; go(1000); FA(1,1); OFF(0); in.car_a = 2; go(5); FA(1,1); OFF(1); tap(1); press(1,0); OFF(4); push_reset(); FA(0,0); ONA(160);
    /* 눌러 둔 리셋 버튼 */
    charging_card(1); fault_once(); fault_once(); in.service_key = in.reset_btn = 1; leak(1); go(1000); FA(1,1); in.reset_btn = 0; go(1); FA(1,1); in.service_key = in.reset_btn = 1; go(1); FA(0,0); ONA(160); in.reset_btn = 0;
    /* 세 번이 되기 전의 리셋은 아무것도 안 함. 원인이 갓 없어졌어도 리셋은 바로 */
    charging_card(1); leak(1); go(5); push_reset(); FA(1,0);
    charging_card(1); fault_once(); fault_once(); leak(1); push_reset(); FA(0,0); ONA(160);
    /* 차를 바꾸면 0부터 */
    charging_card(1); fault_once(); fault_once(); in.car_a = 0; go(1); in.car_a = 2; tap(1); press(1,0); ONA(160); fault_once(); fault_once(); leak(1); FA(1,1);
    /* 충전 중이 아니던 고장은 안 셈: 빈 커넥터, 꽂혀만 있음, 쉬는 중 */
    for (int car = 0; car < 4; car++) { bare(car,0); for (int i = 0; i < 5; i++) { leak(1); FA(1,0); go(601); FA(0,0); } }
    charging_card(1); fault_once(); fault_once(); home(300,241); go(1); for (int i = 0; i < 4; i++) { leak(1); FA(1,0); go(601); FA(0,0); OFF(4); }
    home(300,100); go(100); ONA(160); leak(1); FA(1,1);
    /* 누설과 과열을 합쳐 셈 */
    charging_card(1); fault_once(); in.temp_a_dc = 901; go(1); in.temp_a_dc = 250; go(601); ONA(160); leak(1); FA(1,1);
    /* 전원을 다시 켜면 풀림. 켤 때 눌려 있던 리셋은 새로 누른 것이 아님 */
    ctrl_init(); go(1); FA(0,0); OFF(1);
}
static void t_latch_sched(void)
{
    /* 걸어 둔 차가 23:00 전에 세 번 고장 나게: 07:00까지 충전하다 고장 */
    for (int again = 0; again < 3; again++) {
        latch(); sched(1380,420); clk(20,0); go(1); OFF(4); clk(23,0); go(1); OFF(1); FA(1,1); clk(1,0); go(1);
        if (again == 1) { in.sched_on_a = 0; go(1); in.sched_on_a = 1; go(1); }
        if (again == 2) { press(1,0); OFF(4); push_reset(); FA(0,0); ONA(160); continue; }  /* 기다리는 동안 누른 시작 */
        push_reset(); FA(0,0); OFF(1); go(300); OFF(1); press(1,0); ONA(160); UA(1,1);
    }
    latch(); sched(1380,420); clk(20,0); go(1); clk(23,0); go(1); push_reset(); clk(7,0); go(1); OFF(4); clk(23,0); go(1); ONA(160);  /* 다음 날 */
    latch(); sched(1380,420); clk(20,0); go(1); clk(22,0); push_reset(); FA(0,0); OFF(4); clk(23,0); go(1); ONA(160);
    latch(); sched(1380,420); clk(20,0); go(1); push_reset(); clk(23,0); go(1); fault_once(); fault_once(); leak(1); FA(1,1); clk(2,0); go(1); push_reset(); ONA(160);  /* 밤에 세 번째 */
    /* 첫 고장은 예약을 건너뛰게 하지 않음. 주인이 카드로 끝내면 건너뜀 */
    evening_bare(); tap(1); press(1,0); leak(1); clk(23,0); go(600); FA(1,0); OFF(4); go(1); ONA(160);
    leak(1); tap(1); go(700); FA(0,0); OFF(1);
}
static void t_hot(void)
{
    charging_card(1); in.temp_a_dc = 800; go(5); ONA(160); in.temp_a_dc = 801; go(1); ONA(80); FA(0,0);
    in.temp_a_dc = 850; go(100); ONA(80); in.temp_a_dc = 750; go(100); ONA(80); in.temp_a_dc = 749; go(1); ONA(81); go(78); ONA(159); go(1); ONA(160); go(9); ONA(160);
    in.temp_a_dc = 801; go(1); ONA(80); in.temp_a_dc = 700; go(20); ONA(100); in.temp_a_dc = 810; go(1); ONA(60);   /* 되돌아가던 중 */
    charging_card(1); home(300,200); go(1); ONA(100); in.temp_a_dc = 801; go(1); ONA(60);
    charging_card(1); home(300,139); go(1); in.temp_a_dc = 250; go(1); ONA(160); in.cable_a_da = 161; go(1); ONA(161); in.temp_a_dc = 801; go(1); ONA(80);
    bare(2,0); tap(1); in.temp_a_dc = 801; go(1); in.temp_a_dc = 780; go(1); press(1,0); ONA(80); in.temp_a_dc = 740; go(1); ONA(81);
    /* 낮춘 동안에도 집의 여유를 지키고, 돌아오면 한계까지만 */
    charging_card(1); in.temp_a_dc = 801; go(1); home(300,235); go(1); ONA(65); home(300,100); go(100); ONA(80);
    /* 낮췄는데 차가 안 따르면 과전류 */
    charging_card(1); in.meas_a_da = 160; go(1); in.temp_a_dc = 801; go(51); CHECK(out.relay_a == 1); go(1); END();
}
static void t_hot_two(void)
{
    both(320,320,300,0); AB(150); in.temp_a_dc = 801; go(1); A(1,75,2); B(1,150,2); go(100); A(1,75,2); B(1,150,2);
    in.temp_a_dc = 749; go(1); A(1,76,2); B(1,150,2); go(74); AB(150); in.temp_a_dc = 801; go(1); home(100,0); go(1); AB(50);
    both(320,320,100,0); AB(50); in.temp_a_dc = 801; go(1); AB(50); in.car_b = 3; go(1); A(1,60,2); go(9); A(1,60,2);
    both(320,320,300,0); in.temp_b_dc = 801; go(1); A(1,150,2); B(1,75,2);
    /* 한쪽 고장은 옆 차를 세우지 않고, 옆이 충전 중이면 1초 뒤에 다시 붙음 */
    both(160,160,300,100); AB(100); in.leak_a = 1; go(1); A(0,0,4); FA(1,0); FB(0,0); CHECK(out.lock_a == 0); B(1,101,2);
    in.leak_a = 0; go(600); A(0,0,4); B(1,160,2); go(1); FA(0,0); A(0,0,4); B(1,100,2); go(9); A(0,0,4); go(1); AB(100); CHECK(out.lock_a == 1);
    /* 리셋 한 번에 원인 없는 쪽이 모두 풀림 */
    both(160,160,300,100);
    for (int i = 0; i < 3; i++) { in.leak_a = in.leak_b = 1; go(1); in.leak_a = in.leak_b = 0; if (i < 2) go(900); }
    FA(1,1); FB(1,1); in.leak_b = 1; push_reset(); FA(0,0); FB(1,1); in.leak_b = 0; go(1); push_reset(); FB(0,0); go(20); AB(100);
    /* 함께 고장 난 동안 두 시작 버튼을 눌러도 이어 가는 차례(10초)를 따름 */
    both(160,160,300,100); in.leak_a = in.leak_b = 1; go(1); in.leak_a = in.leak_b = 0; press(1,1); go(599); A(0,0,4); go(1); A(1,160,2); B(0,0,4); go(99); B(0,0,4); go(1); AB(100);
}

/* ---- 요청 7: 태양광 ---- */
/* A에 카드 1, B에 카드 2를 대어 두고, 남는 전기가 이미 60초 넘게 이어지고 있었음. car_b가 0이면 한 대 */
static void solar(int car_b, int on_a, int on_b, int room, int spare)
{
    bare(2,0); tap(1);
    if (car_b) { in.car_b = car_b; go(1); tap(2); }
    in.solar_on_a = on_a; in.solar_on_b = on_b; in.solar_spare_da = spare; home(room+100,100); go(700);
    A(0,0,1); UA(0,1);
}
static void spare(int da, int n) { in.solar_spare_da = da; go(n); }
static void solar_charging(int da) { solar(0,1,0,400,da); press(1,0); }
static void t_solar_one(void)
{
    int sp[] = {100,60,300,500}, want[] = {100,60,160,160};
    for (int i = 0; i < 4; i++) { solar_charging(sp[i]); ONA(want[i]); }
    solar_charging(100); spare(150,1); ONA(101); go(49); ONA(150); spare(80,1); ONA(80);
    solar(0,1,0,80,100); press(1,0); ONA(80);                                          /* 집의 여유가 먼저 */
    solar_charging(100); in.solar_on_a = 0; go(1); ONA(101); go(59); ONA(160);
    /* 처음부터 모자라거나 60초가 안 되었으면 기다림 */
    solar(0,1,0,400,59); press(1,0); OFF(4); UA(0,1); go(700); OFF(4); spare(60,599); OFF(4); go(1); ONA(60);
    solar(0,1,0,400,0); spare(100,598); press(1,0); OFF(4); go(1); ONA(100);
    solar(0,1,0,400,0); spare(100,599); press(1,0); ONA(100);
    solar(0,1,0,400,0); press(1,0); spare(60,599); spare(59,1); spare(60,599); OFF(4); go(1); ONA(60);
    /* 기다리는 동안 시작 버튼은 취소, 정지 버튼도 받음 */
    solar(0,1,0,400,0); press(1,0); go(5); press(1,0); OFF(1); spare(200,700); OFF(1);
    solar(0,1,0,400,0); press(1,0); in.stop_btn_a = 1; go(1); in.stop_btn_a = 0; spare(200,700); OFF(1);
    /* 태양광 모드가 꺼져 있으면 남는 전기와 관계없음 */
    solar(0,0,0,400,0); press(1,0); ONA(160);
    /* 차가 따라 줄이지 않으면 과전류(REQ-7-A15) */
    solar_charging(160); in.meas_a_da = 160; go(5); spare(80,51); ONA(80); go(1); END(); go(700); END();
    /* 뜨거우면 받던 것의 절반. 6A보다는 낮추지 않음 */
    solar(0,1,0,400,160); in.temp_a_dc = 801; go(1); in.temp_a_dc = 780; press(1,0); ONA(80);
}
static void t_solar_bridge(void)
{
    for (int k = 0; k < 2; k++) {
        solar_charging(100); ONA(100); spare(k ? 59 : 0,1); ONA(60); go(5999); ONA(60); go(1); END();
        go(3000); END(); spare(100,599); END(); go(1); ONA(100);
        spare(59,1); END(); spare(60,599); END(); go(1); ONA(60);                       /* 다 쓴 뒤에는 바로 */
        card(1); card(0); OFF(1); tap(1); press(1,0); ONA(60); spare(0,6000); ONA(60); go(1); END();   /* 새 충전 */
    }
    solar_charging(100); spare(0,5000); spare(100,36000); ONA(100); spare(0,1000); ONA(60); go(1); END();
    /* 집의 여유로 쉬었다 이어도 합침. 끊긴 주기도 센다 */
    solar_charging(100); spare(0,5000); home(159,100); go(1); END(); home(500,100); go(700); END(); spare(100,600); ONA(100); spare(0,999); ONA(60); go(1); END();
    /* 충전 중 모드를 켬(REQ-7-A10) */
    solar(0,0,0,400,0); press(1,0); ONA(160); in.solar_on_a = 1; go(1); ONA(60); go(5999); ONA(60); go(1); END();
}
static void t_solar_sched(void)
{
    solar(0,1,0,400,0); sched(1380,420); clk(20,0); go(1); press(1,0); OFF(4); spare(300,700); OFF(4);
    spare(0,1); clk(23,0); go(1); ONA(160); go(7000); ONA(160); clk(1,0); go(1);
    in.sched_on_a = 0; go(1); ONA(60); go(5999); ONA(60); go(1); END();                 /* 밤에 예약을 끔(REQ-7-A13) */
    solar(0,1,0,400,0); sched(1380,420); clk(23,0); go(1); ONA(160); spare(300,1); clk(7,0); go(1); END(); go(700); END();
    /* 낮에 예약을 끔: 60초 이어졌을 때만 바로(REQ-7-A14) */
    for (int n = 599; n <= 600; n++) {
        solar(0,1,0,400,0); sched(1380,420); clk(12,0); go(1); tap(1); press(1,0); OFF(4);
        spare(60,n-1); OFF(4); in.sched_on_a = 0; go(1);
        if (n == 599) { OFF(4); go(1); }
        ONA(60);
    }
}
/* A만 태양광 모드 */
static void t_solar_mixed(void)
{
    solar(2,1,0,400,100); press(0,1); B(1,160,2); go(5); press(1,0); A(0,0,4); B(1,100,2); go(9); A(0,0,4); go(1); AB(100);
    spare(0,1); AB(60); go(5999); AB(60); go(1); AEND(); B(1,61,2); go(99); B(1,160,2);
    solar(2,1,0,200,60); press(1,0); go(5); press(0,1); go(20); AB(60);                 /* REQ-7-A29 */
    home(119,0); go(1); A(1,60,2); B(0,0,4);
    home(120,0); go(599); B(0,0,4); go(1); B(0,0,4); go(9); B(0,0,4); go(1); AB(60);
    /* 여유가 12A보다 적으면 태양광 차가 먼저 */
    solar(2,1,0,100,80); press(0,1); B(1,100,2); go(5); press(1,0); A(1,80,2); B(0,0,4);
    go(3000); B(0,0,4); card(1); card(0); A(0,0,1); B(1,100,2);
    solar(2,1,0,100,80); press(0,1); go(5); press(1,0); go(200); spare(59,1); AEND(); B(1,100,2);   /* 구름을 버티지 않음 */
    spare(60,599); AEND(); B(1,100,2); go(1); A(1,60,2); B(0,0,4);
    solar(2,1,0,100,80); press(1,0); go(5); spare(0,6000); A(1,60,2); go(1); AEND();    /* 옆에 충전할 차가 없음 */
    /* 예약 시간 안의 옆 차도 보통 차로 본다(REQ-7-A42) */
    solar(2,1,1,400,100); in.sched_on_b = 1; in.sched_start_b_min = 0; in.sched_end_b_min = 600; clk(1,0); go(1); B(1,160,2);
    go(5); press(1,0); go(10); AB(100); home(100,0); go(1); A(1,100,2); B(0,0,4);
}
static void t_solar_both(void)
{
    solar(2,1,1,400,200); press(1,0); go(5); press(0,1); go(20); AB(100);
    spare(119,1); AB(60); go(5999); AB(60); go(1); A(1,61,2); BEND(); go(58); A(1,119,2); go(500); BEND();
    spare(120,599); A(1,120,2); BEND(); go(1); A(1,60,2); BEND(); go(9); BEND(); go(1); AB(60);
    solar(2,1,1,400,200); press(1,0); go(5); press(0,1); go(20); spare(0,6000); AB(60); go(1); AEND(); BEND();
    spare(119,599); AEND(); BEND(); go(1); A(1,119,2); BEND(); card(1); A(0,0,1); B(1,119,2);
    solar(2,1,1,400,100); press(1,0); go(5); press(0,1); go(1000); A(1,100,2); B(0,0,4);
    solar(2,1,1,400,100); press(0,1); go(5); press(1,0); go(1000); B(1,100,2); A(0,0,4);  /* 충전하던 쪽이 먼저 */
    solar(2,1,1,400,100); press(1,1); A(1,100,2); B(0,0,4); go(1000); A(1,100,2); B(0,0,4);
    solar(2,1,1,100,100); press(1,0); go(5); press(0,1); go(20); AB(50); spare(99,1); CHECK(out.relay_a); BEND();
    solar(2,1,1,100,100); press(1,0); go(5); press(0,1); go(20); AB(50); spare(59,1); AEND(); BEND();
}
static void t_solar_day(void)
{
    bare(2,0); in.solar_on_a = 1; card(1); card(0); press(1,0); OFF(4);
    go(863998); OFF(4); UA(0,1); go(1); OFF(1); UA(0,0); spare(300,700); OFF(1);
    /* 한 번이라도 충전했으면 잠긴 채 그대로 */
    solar_charging(100); spare(0,6001); go(870000); END(); UA(1,1); spare(100,600); ONA(100);
    /* 집의 여유만 모자라면 지우지 않고, 태양광까지 모자라지면 지움 */
    solar(0,1,0,59,100); press(1,0); go(870000); OFF(4); UA(0,1); spare(0,1); OFF(1); UA(0,0);
    solar(0,0,0,59,0); press(1,0); go(870000); OFF(4); UA(0,1);
}

/* 신고 7-1: 24시간은 시계로 잰다. per는 시계의 1분에 부르는 횟수, jump는 한 번에 넘기는 분 */
static void t_report_solar_day(void)
{
    static const int per[] = {1, 7, 600, 604, 590}, jump[] = {1, 60, 1, 1, 1};
    for (int k = 0; k < 5; k++) {
        bare(2,0); in.solar_on_a = 1; clk(12,0); go(1); card(3); card(0); press(1,0); OFF(4); UA(0,3);
        for (int m = jump[k]; m < 1440; m += jump[k]) { in.clock_min = (720 + m) % 1440; go(per[k]); if (m % 60 == 0) { OFF(4); UA(0,3); } }
        clk(11,59); go(per[k]); OFF(4); UA(0,3);
        clk(12,0); go(1); OFF(1); UA(0,0); spare(300,1300); OFF(1); UA(0,0);
        press(1,0); OFF(1); tap(3); press(1,0); ONA(160); UA(1,3);                    /* 카드를 다시 대면 됨 */
    }
    /* 카드를 다시 대면 그때부터. 자정 바로 앞 */
    bare(2,0); in.solar_on_a = 1; clk(12,0); go(1); tap(3); press(1,0); clk(23,59); go(5); tap(3); OFF(1); tap(3); press(1,0);
    clk(0,0); go(5); clk(12,0); go(5); OFF(4); clk(23,58); go(5); OFF(4); UA(0,3); clk(23,59); go(1); OFF(1); UA(0,0);
    /* 11:59에 해가 나면 충전하고, 충전한 뒤에는 며칠이 지나도 그대로 */
    bare(2,0); in.solar_on_a = 1; clk(12,0); go(1); tap(3); press(1,0); clk(11,59); spare(100,600); ONA(100); spare(0,6001); END();
    for (int m = 0; m < 5000; m++) { in.clock_min = m % 1440; go(1); }
    END(); UA(1,3);
    /* 태양광 모드가 아니면 집의 여유를 며칠이라도 기다림 */
    solar(0,0,0,59,0); press(1,0); for (int m = 0; m < 5000; m++) { in.clock_min = m % 1440; go(1); }
    OFF(4); UA(0,1);
}

/* ---- 요청 8: 우선 충전 ---- */
#define P(a,b) CHECK(out.prio_a == (a) && out.prio_b == (b))
static void prio(int a, int b) { in.prio_btn_a = a; in.prio_btn_b = b; call(); in.prio_btn_a = in.prio_btn_b = 0; }
/* n번 부르는 동안 합이 여유를 넘지 않는지 함께 본다 */
static void gor(int n)
{
    while (n--) { call(); CHECK(out.offer_a_da + out.offer_b_da <= in.home_limit_da - in.home_load_da); }
}
/* 두 대가 똑같이 나눠 충전 중. 카드는 떼어 둔다 */
static void pair(int cable_a, int cable_b, int room)
{
    solar(2,0,0,room,0); in.cable_a_da = cable_a; in.cable_b_da = cable_b;
    press(1,0); go(5); press(0,1); go(400); CHECK(out.relay_a && out.relay_b && out.offer_a_da == out.offer_b_da); P(0,0);
}
static void t_prio_share(void)
{
    pair(320,320,300); prio(1,0); P(1,0); A(1,151,2); B(1,75,2); gor(49); A(1,200,2); B(1,100,2); gor(500); A(1,200,2); B(1,100,2);
    prio(0,1); P(0,1); A(1,60,2); B(1,101,2); gor(99); A(1,100,2); B(1,200,2);                 /* 옮겨 감 */
    pair(320,320,200); prio(1,0); A(1,101,2); B(1,60,2); gor(33); A(1,134,2); B(1,66,2);
    pair(100,320,400); prio(1,0); A(1,100,2); B(1,101,2); gor(199); A(1,100,2); B(1,300,2);
    pair(320,60,300); prio(1,0); gor(400); A(1,240,2); B(1,60,2);
    pair(320,320,300); prio(1,0); gor(100); in.temp_a_dc = 801; gor(1); A(1,100,2); B(1,101,2); gor(99); A(1,100,2); B(1,200,2); P(1,0);
    in.temp_a_dc = 700; gor(1); CHECK(out.offer_a_da == 101); gor(300); A(1,200,2); B(1,100,2);
    /* 옆 차가 뜨거워 낮아진 것은 우선 쪽에 주지 않음(D-291) */
    pair(320,320,300); prio(1,0); gor(100); in.temp_b_dc = 801; gor(100); A(1,200,2); B(1,60,2);
}
static void t_prio_rest(void)
{
    pair(320,320,150); prio(1,0); A(1,76,2); BEND(); P(1,0); gor(74); A(1,150,2); go(3000); A(1,150,2); BEND();
    in.car_a = 3; go(1); P(0,0); A(0,0,3); B(1,150,2);                                         /* 다 차면 옆 차가 바로 이음 */
    in.car_a = 2; go(100); P(0,0); CHECK(!out.relay_a);
    pair(320,320,80); prio(1,0); A(1,60,2); BEND(); gor(20); A(1,80,2);
    pair(320,320,179); prio(1,0); gor(300); A(1,179,2); BEND();
    pair(320,320,180); prio(1,0); gor(300); A(1,120,2); B(1,60,2);
    pair(80,320,150); prio(1,0); gor(300); A(1,80,2); B(1,70,2);
    pair(80,320,139); prio(1,0); gor(300); A(1,80,2); BEND();
    pair(320,320,200); prio(1,0); gor(100); A(1,134,2); B(1,66,2); home(270,100); gor(1); CHECK(out.relay_a); BEND();
    home(300,100); gor(99+10); BEND(); gor(1); CHECK(out.relay_a && out.relay_b);
}
static void t_prio_when(void)
{
    charging_card(1); prio(1,0); P(1,0); go(3); prio(1,0); P(1,0); ONA(160);
    for (int c = 0; c < 4; c++) if (c != 2) {
        charging_card(1); prio(1,0); in.car_a = c; go(1); P(0,0); CHECK(!out.relay_a); in.car_a = 2; go(20); P(0,0); CHECK(!out.relay_a);
    }
    bare(2,0); prio(1,0); P(0,0); OFF(1); tap(1); prio(1,0); P(0,0); OFF(1); press(1,0); ONA(160); P(0,0);
    bare(2,0); tap(1); in.start_btn_a = 1; prio(1,0); P(1,0); ONA(160);
    in.start_btn_a = 0; go(1); card(1); P(0,0); CHECK(!out.relay_a);                           /* 카드로 끝냄 */
    charging_card(1); prio(1,0); leak(1); P(1,0); OFF(4); for (int i = 0; i < 600; i++) { go(1); P(1,0); } go(1); ONA(160); P(1,0);
    leak(1); P(1,0); go(601); ONA(160); leak(1); P(0,0); FA(1,1); prio(1,0); P(0,0); go(700); push_reset(); P(0,0); ONA(160);
    pair(320,320,300); prio(1,1); P(!mirror,mirror);  /* 동시에 누르면 진짜 A에만 */
    /* B에는 카드가 없음 */
    bare(2,0); tap(1); press(1,0); prio(1,0); in.car_b = 2; go(5); in.start_btn_b = 1; prio(0,1); P(1,0); CHECK(!out.relay_b);
    /* 켤 때부터 눌려 있던 버튼 */
    bare(2,0); ctrl_init(); in.prio_btn_a = 1; go(1); tap(1); in.prio_btn_a = 1; press(1,0); P(0,0); ONA(160); go(5); P(0,0);
    in.prio_btn_a = 0; go(1); in.prio_btn_a = 1; go(1); P(1,0); go(50); P(1,0); in.prio_btn_a = 0; go(1); P(1,0);
    /* 남이 정지를 눌러도 그대로, 과전류는 풀림 */
    charging_card(1); prio(1,0); in.stop_btn_a = 1; go(5); ONA(160); P(1,0); in.stop_btn_a = 0; in.meas_a_da = 200; go(50); P(1,0); go(1); END(); P(0,0);
    /* 다 찼던 차의 10분은 그대로, 그동안 옆 차는 쉬지 않음 */
    pair(320,320,150); in.car_a = 3; go(5); in.car_a = 2; go(1); card(1); card(0); card(1); card(0); press(1,0); prio(1,0); P(1,0); CHECK(!out.relay_a && out.relay_b);
    go(5990); CHECK(!out.relay_a && out.relay_b); go(20); CHECK(out.relay_a); CHECK(!out.relay_b);
}
static void noon(void) { bare(2,0); home(300,100); sched(1380,420); clk(12,0); tap(1); press(1,0); OFF(4); }
static void t_prio_sched(void)
{
    noon(); prio(1,0); P(1,0); ONA(160); go(3); prio(1,0); ONA(160); clk(23,0); go(5); ONA(160); clk(7,0); go(5); ONA(160); P(1,0);
    in.car_a = 3; go(1); P(0,0); OFF(3);
    bare(2,0); sched(1380,420); clk(12,0); tap(1); prio(1,0); P(1,0); ONA(160);                /* 카드만 댐(D-280) */
    for (int n = 600; n <= 601; n++) {
        noon(); in.car_a = 1; go(1); prio(1,0); P(1,0); OFF(4); go(n-1); P(1,0); OFF(4);
        if (n == 600) { in.car_a = 2; go(1); ONA(160); P(1,0); }
        else { go(1); P(0,0); OFF(4); in.car_a = 2; go(5); OFF(4); clk(23,0); go(1); ONA(160); P(0,0); }
    }
    noon(); in.stop_btn_a = 1; go(1); in.stop_btn_a = 0; go(1); prio(1,0); P(0,0); OFF(1);
    noon(); clk(23,0); go(1); prio(1,0); clk(1,0); go(1); P(1,0); in.car_a = 3; go(1); clk(2,0); in.car_a = 2; go(5); P(0,0); END();
    noon(); prio(1,0); in.meas_a_da = 200; go(50); ONA(160); go(1); END(); P(0,0); in.meas_a_da = 0; clk(23,0); go(20); END();
    noon(); prio(1,0); card(1); card(0); P(0,0); CHECK(!out.relay_a); clk(23,0); go(1); ONA(160);  /* 카드로 끝내면 예약은 남음 */
    noon(); prio(1,0); leak(1); go(601); ONA(160); leak(1); go(601); ONA(160); leak(1); P(0,0); FA(1,1);
    clk(23,0); go(700); clk(1,0); push_reset(); OFF(1); press(1,0); ONA(160); P(0,0); clk(7,0); go(1); CHECK(!out.relay_a);
    /* 옆 차로 옮겨 가면 예약이 다시 들어 바로 끊김(D-295) */
    noon(); prio(1,0); go(3); in.car_b = 2; go(1); tap(2); press(0,1); go(20); CHECK(out.relay_b); prio(0,1); P(0,1); AEND();
    clk(23,0); go(20); CHECK(out.relay_a);
}
static void t_prio_solar(void)
{
    solar(0,1,0,200,0); press(1,0); OFF(4); go(200); prio(1,0); P(1,0); ONA(160); go(7000); ONA(160);
    solar(2,1,0,200,100); press(1,0); go(5); press(0,1); go(20); AB(100); prio(0,1); P(0,1); gor(200); A(1,66,2); B(1,134,2);
    solar(2,1,0,100,80); press(1,0); go(5); press(0,1); go(5); A(1,80,2); B(0,0,4); go(200); prio(0,1); AEND(); B(1,100,2); P(0,1);
}

/* 태양광 모드가 꺼져 있을 때의 계약과 신호 사전의 식을 옮긴 모델(태양광을 켠 무작위 대조는 gen_spec_check.py). 무작위 입력에서 두 커넥터의 출력이 모두 같아야 한다. */
typedef struct { int req, fin, seen, rest, relay, offer, over, wait, join, lng, age, page, lamp, base, full, left, win, skip, chg, ss, se, lock, user, cage, armed, await, stp, began, flt, fl, fc, nr, hot, raw, hcap; } mc_t;
typedef struct { mc_t c[2]; int cseen, msg, now, limit, last, bad, room, rseen; } model_t;
static model_t model_init(void)
{
    model_t m = {0}; m.bad = 601; m.limit = 200; m.rseen = 1;
    for (int k = 0; k < 2; k++) { m.c[k].seen = 1; m.c[k].age = m.c[k].page = 36001; m.c[k].cage = 6001; m.c[k].hcap = 320; }
    return m;
}
static int min(int a, int b) { return a < b ? a : b; }
static int seen_long, seen_join300, seen_join100, seen_low, seen_wait, seen_bad, seen_trip, seen_both, seen_surge, seen_refill, seen_auto, seen_skip, seen_rel, seen_exp, seen_choose, seen_arrive, seen_release, seen_deny, seen_fault, seen_latch, seen_reset, seen_miss, seen_half, seen_heal;
static model_t model_step(model_t p, const ctrl_in_t *i)
{
    model_t n = p;
    int car[2] = {i->car_a, i->car_b}, st[2] = {i->start_btn_a, i->start_btn_b}, sp[2] = {i->stop_btn_a, i->stop_btn_b};
    int cable[2] = {i->cable_a_da, i->cable_b_da}, meas[2] = {i->meas_a_da, i->meas_b_da};
    int on[2] = {i->sched_on_a, i->sched_on_b}, ss[2] = {i->sched_start_a_min, i->sched_start_b_min};
    int se[2] = {i->sched_end_a_min, i->sched_end_b_min}, t = i->clock_min;
    int press[2], trip[2], can[2], cap[2], rise[2], k;
    int closed[2], own[2], rls[2], grant[2], sok[2], cancel[2], wd[2], arrive[2], quit[2];
    int leak[2] = {i->leak_a, i->leak_b}, temp[2] = {i->temp_a_dc, i->temp_b_dc};
    int id = i->card_id, tapc = 1 <= id && id <= 50 && id != p.cseen;
    int hok = 0 <= i->home_load_da && i->home_load_da <= 1000;
    n.now = p.now + 1;
    n.limit = i->home_limit_da >= 100 ? i->home_limit_da : 200;
    n.last = hok ? i->home_load_da : p.last;
    n.bad = hok ? 0 : min(p.bad + 1, 601);
    int room = n.bad <= 600 ? n.limit - n.last : 0, rok = room >= 60;
    n.room = hok && rok ? min(p.room + 1, 100) : 0;
    for (k = 0; k < 2; k++) {
        mc_t *q = &p.c[k], *c = &n.c[k];
        int hz = leak[k] || temp[k] > 900, rok6 = q->nr && i->service_key && i->reset_btn && !p.rseen && !hz;
        c->fc = rok6 || (!car[k] && !q->nr) ? 0 : hz && !q->flt && q->relay ? min(q->fc + 1, 3) : q->fc;
        c->nr = !rok6 && (q->nr || c->fc == 3);
        c->fl = hz ? 601 : rok6 || !q->fl ? 0 : q->fl - 1;
        c->flt = leak[k] ? 1 : temp[k] > 900 ? 2 : c->nr || c->fl > 0 ? q->flt : 0;
        c->hot = temp[k] > 800 || (temp[k] >= 750 && q->hot);
        seen_fault += c->flt && !q->flt; seen_latch += c->nr && !q->nr; seen_reset += rok6;
        c->win = on[k] && (ss[k] <= se[k] ? t >= ss[k] && t < se[k] : t >= ss[k] || t < se[k]);
        closed[k] = on[k] && !c->win;
        mc_t *oq = &p.c[1-k];
        own[k] = q->user && id == q->user;
        rls[k] = tapc && own[k] && (q->lock || q->req);
        grant[k] = tapc && !q->user && car[k] && (oq->user != id || !(oq->lock || oq->req || oq->armed));
        sok[k] = sp[k] && (own[k] || (!q->lock && !q->began && !c->flt));
        quit[k] = q->req && (rls[k] || (sok[k] && (q->lock || q->began)));
        c->cage = quit[k] ? 6001 : grant[k] || (tapc && own[k]) ? 0 : min(q->cage + 1, 6001);
        /* 신고 5-1: 주인이 멈춘 뒤에는 10분 안에 카드를 다시 댔어야 시작 버튼이 듣는다 */
        press[k] = st[k] && !sp[k] && !q->seen && !(q->stp && c->cage == 6001);
        seen_deny += st[k] && !sp[k] && !q->seen && !press[k];
        c->over = q->relay && meas[k] > q->offer + 10 ? min(q->over + 1, 51) : 0;
        c->wait = q->req && !q->relay && !q->rest && q->join == 0 && !press[k] && !c->win ? min(q->wait + 1, 601) : 0;
        c->base = c->over && q->base > q->offer ? q->base : q->offer;
        int surge = q->relay && p.c[1-k].relay && meas[k] - c->base > 10 && n.last + meas[0] + meas[1] > n.limit;
        trip[k] = c->over == 51 || surge; seen_surge += surge;
        cancel[k] = q->rest && !q->flt && !c->flt && (press[k] || (st[k] && !q->seen));
        wd[k] = q->relay && car[k] == 1 && !press[k];
        c->chg = c->win && car[k] && (q->relay || q->chg);
        int miss = c->nr && c->win && !(press[k] && (car[k] == 1 || car[k] == 2)) && ((!q->win && !q->req) || (q->skip && q->win)); seen_miss += miss;
        c->skip = miss || sok[k] || cancel[k] || (!closed[k] && (trip[k] || wd[k] || rls[k] || (c->chg && q->req && car[k] == 3))) ? 1
                  : !on[k] || !car[k] || (press[k] && car[k] != 3) || ss[k] != q->ss || se[k] != q->se || (q->win && !c->win) ? 0 : q->skip;
        c->ss = ss[k]; c->se = se[k];
        int expired = c->cage == 6001 && !q->req && !q->armed;
        c->user = !car[k] ? 0 : q->lock ? q->user
                  : expired || (q->user && q->user == oq->user && !q->req && !car[1-k]) ? 0 : grant[k] ? id : q->user;
        arrive[k] = c->win && !q->win && !c->skip && car[k] != 3;
        seen_exp += expired && q->user && car[k] && !q->lock; seen_release += rls[k];
    }
    int shared = n.c[0].user && n.c[0].user == n.c[1].user && !p.c[0].lock && !p.c[1].lock && !p.c[0].req && !p.c[1].req;
    int cha = shared && (press[0] || (!press[1] && arrive[0])), chb = shared && !cha && (press[1] || arrive[1]);
    if (cha) n.c[1].user = 0;
    if (chb) n.c[0].user = 0;
    seen_choose += cha || chb; seen_arrive += (cha && !press[0]) || (chb && !press[1]);
    for (k = 0; k < 2; k++) {
        mc_t *q = &p.c[k], *c = &n.c[k];
        int mine = c->user && c->user != n.c[1-k].user;
        c->armed = mine && (q->armed || q->lock || (press[k] && car[k] != 3));
        int blocked = car[k] == 0 || car[k] == 3 || sok[k] || trip[k] || closed[k] || !c->user || rls[k];
        /* 신고 4-1 */
        int rel = q->await && !q->rest && !on[k] && car[k] == 2 && !blocked && mine; seen_rel += rel;
        int aut = (c->win && !c->skip && car[k] == 2 && !q->req && mine) || rel;
        seen_auto += aut; seen_skip += q->skip && !c->skip && q->win && !c->win;
        c->req = blocked || cancel[k] ? 0 : press[k] || aut ? 1 : wd[k] || c->wait == 601 ? 0 : q->req;
        c->stp = c->user && !c->req && (quit[k] || rls[k] || q->stp);
        c->fin = car[k] == 3 ? 1 : car[k] != 1 || (press[k] && !blocked && !cancel[k]) ? 0 : q->fin;
        c->full = car[k] == 3 || (car[k] && !q->relay && q->full);
        int done = n.room == 100 && (!q->lng || q->age + 1 >= 3000);
        can[k] = !c->flt && c->req && car[k] == 2 && rok && (q->relay || !q->rest || done);
        seen_trip += trip[k]; seen_wait += c->wait == 601;
    }
    mc_t *a = &n.c[0], *b = &n.c[1], *pa = &p.c[0], *pb = &p.c[1];
    for (k = 0; k < 2; k++) {
        mc_t *c = &n.c[k], *q = &p.c[k];
        c->left = !a->req || !b->req || q->relay ? 0 : !q->req && c->full && p.c[1-k].relay ? 6000 : q->left > 0 ? q->left - 1 : 0;
    }
#define MAX10(x) ((x) > 10 ? (x) : 10)
    a->join = !(can[0] && can[1]) || pa->relay ? 0 : !pb->relay ? (a->left ? MAX10(a->left) : 0)
              : pa->join > 0 ? pa->join - 1 : MAX10(a->left);
    b->join = !(can[0] && can[1]) || pb->relay ? 0
              : !pa->relay ? (b->left ? MAX10(b->left) : a->left ? 0 : press[0] && press[1] && !pa->rest && !pb->rest ? 300 : room >= 120 ? 100 : 0)
              : pb->join > 0 ? pb->join - 1 : MAX10(b->left);
    a->relay = can[0] && a->join == 0; b->relay = can[1] && b->join == 0;
    for (k = 0; k < 2; k++) {
        n.c[k].lock = n.c[k].relay || (p.c[k].lock && !rls[k] && car[k] && !n.c[k].flt);
        n.c[k].began = n.c[k].req && (n.c[k].relay || p.c[k].began);
    }
    int bth = (a->relay && b->relay) || (a->relay && 1 <= b->join && b->join <= 10) || (b->relay && 1 <= a->join && a->join <= 10);
    for (k = 0; k < 2; k++) {
        cap[k] = bth ? min(min(cable[0], cable[1]), room / 2) : min(cable[k], room);
        int up = p.c[k].raw + 1;
        rise[k] = !p.c[k].relay ? 320 : bth ? up : up > 60 ? up : 60;
    }
    for (k = 0; k < 2; k++) {
        mc_t *q = &p.c[k], *c = &n.c[k];
        c->raw = !c->relay ? 0 : bth ? min(min(cap[k], rise[k]), rise[1-k]) : min(cap[k], rise[k]);
        int half = (c->relay && !q->relay ? c->raw : q->offer) / 2;
        c->hcap = !c->relay ? 320 : c->hot ? (q->relay && q->hot ? q->hcap : half > 60 ? half : 60) : q->relay ? min(q->hcap + 1, 320) : 320;
        c->offer = min(c->raw, c->hcap);
        seen_half += c->offer < c->raw; seen_heal += c->relay && q->flt;
        c->rest = c->req && !c->relay && (q->rest || (car[k] == 2 && c->join == 0));
        int rs = c->rest && !q->rest, sh = rs && q->relay && n.bad <= 600 && p.limit - n.last < 60;
        c->lng = car[k] == 0 ? 0 : rs ? sh && q->page + 1 <= 36000 : q->lng;
        c->page = car[k] == 0 ? 36001 : min((sh ? q->age : q->page) + 1, 36001);
        c->age = car[k] == 0 ? 36001 : sh ? 0 : min(q->age + 1, 36001);
        seen_refill += c->relay && !q->relay && q->left == 1;
        c->lamp = car[k] == 0 ? 0 : c->fin ? 3 : c->relay ? 2 : c->req || c->lock || (on[k] && ss[k] != se[k] && !c->skip && c->armed) ? 4 : 1;
        c->await = closed[k] && on[k] && ss[k] != se[k] && !c->skip && c->user && c->user != n.c[1-k].user && car[k] && !c->fin;
        c->seen = st[k];
        seen_long += c->rest && c->lng && c->age == 2999; seen_low += c->relay && c->offer < 60;
    }
    seen_join300 += b->join == 1 && pb->join == 2 && !pb->rest; seen_join100 += b->join == 100;
    n.msg = !id ? 0 : id == p.cseen ? p.msg : tapc && (grant[0] || grant[1] || own[0] || own[1]) ? 1 : 2;
    n.cseen = id; n.rseen = i->reset_btn;
    seen_bad += n.bad == 601; seen_both += a->relay && b->relay;
    return n;
}
/* slow가 클수록 입력이 드물게 바뀌어 10초, 60초, 5분 경계까지 간다. */
static void t_random(int slow, unsigned seed)
{
    reset(); autocard = 0; srand(seed);
    seen_long = seen_join300 = seen_join100 = seen_low = seen_wait = seen_bad = seen_trip = seen_both = seen_surge = seen_refill = seen_auto = seen_skip = seen_rel = seen_exp = seen_choose = seen_arrive = seen_release = seen_deny = seen_fault = seen_latch = seen_reset = seen_miss = seen_half = seen_heal = 0;
    model_t m = model_init();
    ctrl_out_t p = {0};
    int last = 0;
    for (long i = 0; i < 20000000; i++) {
        int32_t *car[2] = {&in.car_a, &in.car_b}, *st[2] = {&in.start_btn_a, &in.start_btn_b}, *sp[2] = {&in.stop_btn_a, &in.stop_btn_b};
        int32_t *cable[2] = {&in.cable_a_da, &in.cable_b_da}, *meas[2] = {&in.meas_a_da, &in.meas_b_da};
        for (int k = 0; k < 2; k++) {
            if (rand() % (60 * slow) == 0) *car[k] = rand() % 4 ? 2 : rand() % 4;
            if (rand() % (*st[k] ? 8 : 25 * slow) == 0) *st[k] = !*st[k];
            if (rand() % (*sp[k] ? 8 : 100 * slow) == 0) *sp[k] = !*sp[k];
            if (rand() % 500 == 0) *cable[k] = 60 + rand() % 261;
            if (rand() % (30 * slow) == 0) *meas[k] = rand() % 6 ? rand() % 50 : rand() % 401;
        }
        int32_t *leak[2] = {&in.leak_a, &in.leak_b}, *temp[2] = {&in.temp_a_dc, &in.temp_b_dc};
        static const int temps[] = {749, 750, 751, 799, 800, 801, 850, 899, 900, 901, 1000};
        for (int k = 0; k < 2; k++) {
            if (rand() % (*leak[k] ? 5 : 400 * slow) == 0) *leak[k] = !*leak[k];
            if (rand() % (*temp[k] > 900 ? 5 : 150 * slow) == 0) *temp[k] = rand() % 2 ? 250 : temps[rand() % 11];
        }
        if (rand() % (300 * slow) == 0) in.service_key = !in.service_key;
        if (rand() % (in.reset_btn ? 4 : 100 * slow) == 0) in.reset_btn = !in.reset_btn;
        if (rand() % (in.card_id ? 6 : 25 * slow) == 0) {
            const int ids[] = {1, 1, 2, 2, 3, 50, 51, 99, out.user_a, out.user_b};
            in.card_id = in.card_id && rand() % 5 ? 0 : ids[rand() % 10];
        }
        int32_t pson[2] = {in.sched_on_a, in.sched_on_b};
        /* 예약: 시계는 빨리 돌리고 가끔 껐다 켜거나 시각을 바꾼다 */
        int32_t *son[2] = {&in.sched_on_a, &in.sched_on_b}, *sst[2] = {&in.sched_start_a_min, &in.sched_start_b_min}, *sen[2] = {&in.sched_end_a_min, &in.sched_end_b_min};
        if (rand() % (2 * slow) == 0) in.clock_min = (in.clock_min + 1) % 1440;
        if (rand() % (1000 * slow) == 0) in.clock_min = rand() % 1440;
        for (int k = 0; k < 2; k++) {
            if (rand() % (500 * slow) == 0) *son[k] = rand() % 2;
            if (rand() % (800 * slow) == 0) *sst[k] = rand() % 1440;
            if (rand() % (800 * slow) == 0) *sen[k] = rand() % 8 ? rand() % 1440 : *sst[k];
            if (rand() % (900 * slow) == 0) { *sst[k] = *sst[1-k]; *sen[k] = *sen[1-k]; *son[k] = *son[1-k]; }
        }
        if (rand() % (100 * slow) == 0) { in.start_btn_a = in.start_btn_b = rand() % 2; }
        if (rand() % (200 * slow) == 0) in.home_limit_da = rand() % 6 ? 200 + rand() % 300 : rand() % 1001;
        if (rand() % (15 * slow) == 0) {
            int k = rand() % 10;
            in.home_load_da = k == 0 ? -1 - rand() % 9 : k == 1 ? 1001 + rand() % 9
                            : k == 2 ? in.home_limit_da - 58 - rand() % 4 : k == 3 ? in.home_limit_da - 118 - rand() % 4
                            : rand() % 300;
        }
        if (rand() % 500000 == 0) { ctrl_init(); m = model_init(); p = (ctrl_out_t){0}; }
        call();
        m = model_step(m, &in);
        if (in.home_load_da >= 0 && in.home_load_da <= 1000) last = in.home_load_da;
        CHECK(out.relay_a == m.c[0].relay && out.offer_a_da == m.c[0].offer && out.lamp_a == m.c[0].lamp);
        CHECK(out.relay_b == m.c[1].relay && out.offer_b_da == m.c[1].offer && out.lamp_b == m.c[1].lamp);
        CHECK(out.lock_a == m.c[0].lock && out.user_a == m.c[0].user && out.lock_b == m.c[1].lock && out.user_b == m.c[1].user && out.card_msg == m.msg);
        CHECK(out.fault_a == m.c[0].flt && out.need_reset_a == m.c[0].nr && out.fault_b == m.c[1].flt && out.need_reset_b == m.c[1].nr);
        /* 모델과 따로, 출력만으로 보는 성질 */
        CHECK(!(out.relay_a || out.relay_b) || last + out.offer_a_da + out.offer_b_da <= (in.home_limit_da < 100 ? 200 : in.home_limit_da));
        CHECK(!(out.relay_a && out.relay_b) || m.c[0].hcap < 320 || m.c[1].hcap < 320 || out.offer_a_da == out.offer_b_da);
        int32_t flt[2] = {out.fault_a, out.fault_b};
        int32_t on[2] = {out.relay_a, out.relay_b}, of[2] = {out.offer_a_da, out.offer_b_da}, lamp[2] = {out.lamp_a, out.lamp_b};
        int32_t pon[2] = {p.relay_a, p.relay_b}, pof[2] = {p.offer_a_da, p.offer_b_da}, plamp[2] = {p.lamp_a, p.lamp_b};
        int32_t lock[2] = {out.lock_a, out.lock_b}, user[2] = {out.user_a, out.user_b}, plock[2] = {p.lock_a, p.lock_b}, puser[2] = {p.user_a, p.user_b};
        for (int k = 0; k < 2; k++) {
            CHECK(on[k] ? of[k] >= (lamp[1-k] == 2 || lamp[1-k] == 4 ? 30 : 60) && of[k] <= *cable[k] : of[k] == 0);
            CHECK(!on[k] || *car[k] == 2);
            /* 요청 5: 충전 중에는 등록된 카드가 있고 잠겨 있다. 인증된 카드를 대지 않으면 잠금도 카드도 그대로다 */
            CHECK(!on[k] || (lock[k] && user[k] >= 1 && user[k] <= 50));
            CHECK(!lock[k] || lamp[k] == 2 || lamp[k] == 4 || lamp[k] == 3);
            CHECK(!plock[k] || !*car[k] || in.card_id == puser[k] || flt[k] || (lock[k] && user[k] == puser[k]));
            CHECK((!*leak[k] && *temp[k] <= 900) || flt[k]);
            CHECK(!flt[k] || (!on[k] && !lock[k]));
            CHECK(!*sp[k] || !on[k] || ((plock[k] || plamp[k] == 4) && in.card_id != puser[k]));
            CHECK((lamp[k] == 2) == on[k] && (lamp[k] == 0) == (*car[k] == 0) && (*car[k] != 3 || lamp[k] == 3));
            int s = *sst[k], e = *sen[k], t = in.clock_min, inside = s <= e ? t >= s && t < e : t >= s || t < e;
            CHECK(*st[k] || !on[k] || plamp[k] == 2 || plamp[k] == 4 || (*son[k] && inside) || (pson[k] && !*son[k]));
            CHECK(!*son[k] || inside || !on[k]);
            CHECK(!(pon[k] && on[k]) || of[k] <= pof[k] + 1 || of[k] == 60);
        }
        if (fails > 20) return;
        p = out;
    }
    printf("무작위(slow %d): 함께 %d, 6A 미만 %d, B 차례 끝 %d, 10초 차례 %d, 5분 쉼 %d, 과전류 %d, 기다림 초과 %d, 센서 초과 %d, 바로 끊음 %d, 10분 뒤 %d, 예약 시작 %d, 건너뜀 끝 %d, 예약 끄고 시작 %d, 카드 10분 %d, 커넥터 고름 %d(예약으로 %d), 카드로 끝냄 %d, 카드 없는 재시작 막음 %d, 고장 %d, 리셋 기다림 %d, 리셋 %d, 예약 놓침 %d, 절반 %d, 고장 뒤 이음 %d\n",
           slow, seen_both, seen_low, seen_join300, seen_join100, seen_long, seen_trip, seen_wait, seen_bad, seen_surge, seen_refill, seen_auto, seen_skip, seen_rel, seen_exp, seen_choose, seen_arrive, seen_release, seen_deny, seen_fault, seen_latch, seen_reset, seen_miss, seen_half, seen_heal);
}
/* ---- 요청 9: 정전 뒤 ---- */
/* 전원을 켜기 전의 입력. 첫 호출은 시험이 고친 뒤 call()로 부른다. at은 첫 호출에서 몇 번째 뒤인지 */
static void power_on(int lamp, int user)
{
    reset(); autocard = 0; in.home_limit_da = 300; in.home_load_da = 100; in.car_a = 2;
    in.saved_ok = 1; in.saved_lamp_a = lamp; in.saved_user_a = user; in.outage_min = 60;
}
static void power_on_two(void) { power_on(2, 1); in.car_b = 2; in.saved_lamp_b = 2; in.saved_user_b = 2; }
static void calls(int n) { while (n--) call(); }
/* at번째 뒤 호출까지 A와 B에 처음 전기가 통한 호출. 없으면 -1 */
static int first_a, first_b;
static void first_on(int from, int to)
{
    first_a = first_b = -1;
    for (int at = from; at <= to; at++) {
        call();
        if (out.relay_a && first_a < 0) first_a = at;
        if (out.relay_b && first_b < 0) first_b = at;
    }
}
static void t_outage_one(void)
{
    for (int lamp = 0; lamp <= 4; lamp++) {
        power_on(lamp, 1); call();
        int back = lamp == 2 || lamp == 4;
        CHECK(out.user_a == back && out.lock_a == back && out.lamp_a == (back ? 4 : 1));
        first_on(1, 6100); CHECK(first_a == (back ? 3000 : -1));
        if (back) ON();
    }
    power_on(2, 1); in.saved_ok = 0; call(); CHECK(!out.user_a && !out.lock_a); first_on(1, 6000); CHECK(first_a == -1);
    power_on(2, 0); call(); CHECK(!out.user_a && !out.lock_a); first_on(1, 6000); CHECK(first_a == -1);
    power_on(2, 1); in.car_a = 0; call(); OFF(0); CHECK(!out.user_a); in.car_a = 2; first_on(1, 6000); CHECK(first_a == -1);
    /* 늦게 깨어나는 차. 그동안 누른 시작은 취소가 아니다 */
    power_on(2, 1); in.car_a = 1; calls(5000); in.start_btn_a = 1; call(); in.start_btn_a = 0; calls(1000); OFF(4); in.car_a = 2; call(); ON();
    power_on(2, 1); in.car_a = 3; call(); OFF(3); CHECK(out.lock_a && out.user_a == 1);
    /* 남이 누른 버튼, 우선 버튼 */
    for (int b = 0; b < 3; b++) {
        int32_t *btn[] = {&in.stop_btn_a, &in.start_btn_a, &in.prio_btn_a};
        power_on(2, 1); calls(600); *btn[b] = 1; first_on(600, 610); *btn[b] = 0; CHECK(first_a == -1 && out.lamp_a == 4 && out.lock_a);
        first_on(611, 3100); CHECK(first_a == 3000 && out.prio_a == (b == 2));
    }
    power_on(2, 1); in.stop_btn_a = in.start_btn_a = 1; calls(10); in.stop_btn_a = in.start_btn_a = 0; first_on(10, 3000); CHECK(first_a == 3000);
    power_on(2, 1); in.saved_prio_a = 1; call(); CHECK(out.prio_a == 1); first_on(1, 3000); CHECK(first_a == 3000 && out.prio_a);
    /* 여유와 태양광이 없으면 10분을 넘겨도 기다렸다가 저절로 잇는다 */
    power_on(2, 1); in.home_load_da = 241; first_on(0, 7000); CHECK(first_a == -1 && out.lamp_a == 4);
    in.home_load_da = 240; first_on(1, 200); CHECK(first_a == 100);
    power_on(2, 1); in.solar_on_a = 1; first_on(0, 7000); CHECK(first_a == -1); in.solar_spare_da = 60; first_on(1, 700); CHECK(first_a == 600);
}
static void t_outage_card(void)
{
    power_on(2, 1); calls(600); in.card_id = 1; call(); CHECK(!out.lock_a && !out.relay_a && out.user_a == 1); in.card_id = 0;
    first_on(601, 7000); CHECK(first_a == -1);
    for (int again = 0; again < 2; again++) {
        power_on(2, 1); calls(600); in.card_id = 1; call(); in.card_id = 0; call();
        if (again) { in.card_id = 1; call(); in.card_id = 0; call(); }
        in.start_btn_a = 1; call(); OFF(4); CHECK(!out.lock_a); in.start_btn_a = 0;
        first_on(603 + 2 * again, 3000); CHECK(first_a == 3000 && out.lock_a); ON();
    }
    /* 켤 때부터 대고 있던 카드는 새로 댄 것이 아니다 */
    power_on(2, 1); in.card_id = 1; first_on(0, 3000); CHECK(first_a == 3000);
    /* 5분 안에 다 찼다가 다시 시작해도 5분, 뽑았다 꽂으면 바로 */
    power_on(2, 1); calls(600); in.car_a = 3; call(); in.car_a = 2; call(); in.card_id = 1; call(); in.card_id = 0; call();
    in.start_btn_a = 1; call(); in.start_btn_a = 0; OFF(4); first_on(605, 3000); CHECK(first_a == 3000);
    power_on(2, 1); calls(600); in.car_a = 0; call(); in.car_a = 2; in.card_id = 1; call(); in.start_btn_a = 1; call(); ON();
    /* 이어받지 않은 커넥터는 바로 */
    power_on(2, 1); in.car_b = 2; in.saved_lamp_b = 1; calls(600); in.card_id = 2; call(); in.start_btn_b = 1; call();
    CHECK(out.relay_b && !out.relay_a && out.offer_b_da == 160); in.start_btn_b = 0; first_on(602, 3100); CHECK(first_a >= 3000 && first_a <= 3010);
}
static void t_outage_two(void)
{
    for (int room = 100; room <= 200; room += 100) {
        power_on_two(); in.home_load_da = 300 - room; first_on(0, 3590);
        if (room == 200) CHECK(out.offer_a_da == 100 && !out.relay_b && out.lamp_b == 4);
        CHECK(first_a == 3000 && first_b == -1); first_on(3591, 3700); CHECK(first_b == 3600);
        CHECK(out.offer_a_da == room / 2 && out.offer_b_da == room / 2);
    }
    /* 먼저인 차가 늦으면 다른 차부터, 먼저 시작한 차가 끝나면 바로 */
    power_on_two(); in.car_a = 1; first_on(0, 3099); CHECK(first_a == -1 && first_b == 3000); in.car_a = 2; first_on(3100, 3700); CHECK(first_a == 3600);
    power_on_two(); calls(3300); in.car_a = 3; call(); CHECK(out.relay_b);
    /* 1분을 기다리다 카드를 다시 대고 시작해도 6분 */
    power_on_two(); calls(3200); in.card_id = 2; call(); in.card_id = 0; CHECK(!out.lock_b); call(); in.start_btn_b = 1; call(); in.start_btn_b = 0;
    first_on(3203, 3700); CHECK(first_b == 3600);
    /* 먼저인 차. 우선, 원래 예약 끝, 예약이 있는 쪽, A */
    static const struct { int on_a, end_a, on_b, end_b, prio_a, prio_b, lamp_b, outage, now, b_first; } c[] = {
        {0, 0, 0, 0, 0, 1, 2, 60, 240, 1},     {1, 420, 1, 360, 0, 0, 2, 30, 240, 1}, {1, 420, 1, 480, 0, 0, 2, 30, 240, 0},
        {1, 420, 1, 420, 0, 0, 2, 30, 240, 0}, {1, 420, 1, 450, 0, 0, 4, 60, 240, 0}, {1, 420, 1, 540, 0, 0, 2, 300, 480, 1},
        {0, 0, 1, 420, 0, 0, 2, 60, 240, 1},   {0, 0, 1, 420, 1, 0, 2, 60, 240, 0},   {1, 420, 0, 0, 0, 0, 2, 60, 240, 0} };
    for (unsigned i = 0; i < sizeof c / sizeof *c; i++) {
        power_on_two(); in.clock_min = c[i].now; in.outage_min = c[i].outage; in.saved_lamp_b = c[i].lamp_b;
        in.sched_on_a = c[i].on_a; in.sched_on_b = c[i].on_b; in.sched_start_a_min = in.sched_start_b_min = 1380;
        in.sched_end_a_min = c[i].end_a; in.sched_end_b_min = c[i].end_b; in.saved_prio_a = c[i].prio_a; in.saved_prio_b = c[i].prio_b;
        first_on(0, 3700);
        CHECK((c[i].b_first ? first_b : first_a) == 3000 && (c[i].b_first ? first_a : first_b) == 3600);
    }
}
/* 실제 속도(1분 600주기)로 시계를 돌리며 until분의 첫 호출까지 간다. 그 앞에서 끊긴 적이 있으면 0 */
static int until(int t)
{
    int on = 1, n = 0;
    for (;;) {
        if (++n == 600) { n = 0; in.clock_min = (in.clock_min + 1) % 1440; }
        call();
        if (in.clock_min == t) return on;
        on = on && out.relay_a;
    }
}
static void back_night(int lamp, int outage, int now) { power_on(lamp, 1); sched(1380, 420); in.outage_min = outage; in.clock_min = now; call(); }
static void t_outage_sched(void)
{
    back_night(2, 60, 240); CHECK(out.lamp_a == 4); until(245); ON(); CHECK(until(480)); OFF(4); until(1380); ON();
    back_night(2, 300, 480); until(485); ON(); CHECK(until(720)); OFF(4);
    back_night(4, 300, 480); until(485); OFF(4); until(1379); OFF(4); until(1380); ON();      /* 기다리던 차는 늘리지 않음 */
    back_night(4, 60, 240); until(245); ON(); CHECK(until(420)); OFF(4);
    back_night(2, 10, 480); until(490); OFF(4);                                                /* 예약 시간 밖에 정전 */
    power_on(2, 1); in.saved_prio_a = 1; sched(1380, 420); in.outage_min = 10; in.clock_min = 480; first_on(0, 3000); CHECK(first_a == 3000);
    back_night(2, 1, 418); first_on(1, 2900); in.clock_min = 421; first_on(2901, 3100); CHECK(first_a == -1 && out.lamp_a == 4);
    /* 늘린 시간에 멈추면 다음 예약은 그대로 */
    back_night(2, 60, 240); until(450); ON(); in.card_id = 1; in.stop_btn_a = 1; calls(3); CHECK(!out.relay_a); in.card_id = in.stop_btn_a = 0; until(1379); CHECK(!out.relay_a); until(1380); ON();
    /* 5분에 걸친 예약 시작 */
    back_night(4, 60, 1378); in.clock_min = 1380; first_on(1, 3000); CHECK(first_a == 3000);
    back_night(4, 60, 1320); calls(4000); OFF(4); in.clock_min = 1380; call(); ON();
    /* 기다리는 동안 예약을 꺼도 5분 */
    back_night(4, 10, 720); calls(99); in.sched_on_a = 0; first_on(100, 3000); CHECK(first_a == 3000);
}
static void t_outage_reset(void)
{
    for (int car = 0; car <= 2; car += 2) {
        power_on(4, 1); in.car_a = car; in.saved_fault_a = 2; in.saved_need_reset_a = 1; in.service_key = in.reset_btn = 1;
        call(); CHECK(out.need_reset_a && out.fault_a == 2 && !out.lock_a && !out.relay_a);
        in.reset_btn = 0; calls(7000); CHECK(out.need_reset_a && out.fault_a == 2 && !out.relay_a);
        in.service_key = in.reset_btn = 1; call(); CHECK(!out.need_reset_a && !out.fault_a && out.relay_a == (car == 2));
    }
    power_on(4, 1); in.saved_fault_a = in.saved_need_reset_a = 1; calls(600); in.service_key = in.reset_btn = 1; first_on(600, 3000); CHECK(first_a == 3000);
    for (int outage = 60; outage <= 1440; outage += outage == 60 ? 120 : 1260) {   /* 정전 사이에 23시가 지났으면(하루가 넘어도) 시작을 눌러야 한다 */
        power_on(4, 1); in.saved_fault_a = in.saved_need_reset_a = 1; in.outage_min = outage; in.clock_min = 60;
        sched(1380, 420); calls(4000); in.clock_min = 120;
        in.service_key = in.reset_btn = 1; call(); in.reset_btn = 0; CHECK(!out.need_reset_a && out.relay_a == (outage == 60));
        calls(200); in.start_btn_a = outage != 60; call(); ON();
    }
    /* 리셋 대기가 아닌 한두 번의 고장은 잊고, 원인이 남았으면 다시 고장 */
    power_on(4, 1); in.saved_fault_a = 1; call(); CHECK(!out.fault_a && out.lock_a);
    power_on(2, 1); in.leak_a = 1; call(); CHECK(out.fault_a == 1 && !out.lock_a && out.lamp_a == 4); in.leak_a = 0; first_on(1, 3000); CHECK(first_a == 3000);
}
/* ---- 요청 10: 정비 모드 ---- */
#define T(a,b) CHECK(out.test_on_a == (a) && out.test_on_b == (b))
static void test_btn(int a, int b) { in.test_btn_a = a; in.test_btn_b = b; go(1); in.test_btn_a = in.test_btn_b = 0; }
static void service(int car_a, int car_b, int room) { bare(car_a, car_b); home(room+100,100); in.service_key = 1; go(1); CHECK(out.service_on); T(0,0); }
/* 시험 옆에서 충전하던 A가 room을 다 쓰고 있음 */
static void beside(int room) { service(2,0,room); tap(1); press(1,0); go(200); A(1,room < 160 ? room : 160,2); }
static void t_service_test(void)
{
    static const int lamps[] = {0, 1, 1, 3};
    for (int car = 0; car < 4; car++) {
        service(car,0,200); if (car == 1) sched(1380,420);
        in.meas_a_da = 400; in.temp_a_dc = 850;
        test_btn(1,0);
        for (int i = 0; i < 1200; i++) { T(1,0); A(1,60,lamps[car]); UA(0,0); go(1); }
        T(0,0); OFF(lamps[car]); go(2000); T(0,0); OFF(lamps[car]);
    }
    /* 끝내는 것 */
    for (int i = 0; i < 6; i++) {
        service(0,0,200); test_btn(1,0); go(10); T(1,0);
        in.stop_btn_a = i == 0; in.leak_a = i == 1; if (i == 2) in.temp_a_dc = 901; in.service_key = i != 3;
        if (i == 4) home(159,100);
        if (i == 5) { in.home_load_da = -1; go(599); T(1,0); go(1); }
        go(1); T(0,0); OFF(0); CHECK(out.service_on == (i != 3)); FA(i == 1 ? 1 : i == 2 ? 2 : 0, 0);
        in.stop_btn_a = in.leak_a = 0; in.temp_a_dc = 250; in.service_key = 1; home(300,100); go(700); T(0,0); OFF(0);
        test_btn(1,0); T(1,0);
    }
    /* 끝내지 않는 것 */
    service(0,0,200); test_btn(1,0); in.stop_btn_b = 1; in.leak_b = 1; go(5); T(1,0); in.stop_btn_b = in.leak_b = 0;
    in.temp_a_dc = 900; home(160,100); go(5); T(1,0); in.test_btn_a = 1; go(1188); T(1,0); go(1); T(1,0); go(1); T(0,0); go(5000); T(0,0);
    /* 받지 않는 것. 나중에도 시작하지 않는다 */
    service(0,0,200); in.service_key = 0; go(1); in.test_btn_a = 1; go(5); T(0,0); in.service_key = 1; go(5); T(0,0); in.test_btn_a = 0; go(1); test_btn(1,0); T(1,0);
    service(0,0,59); in.test_btn_a = 1; go(1); home(300,100); go(300); T(0,0);
    service(0,0,200); leak(1); in.test_btn_a = 1; go(700); FA(0,0); T(0,0);
    service(2,0,200); tap(1); press(1,0); ONA(160); test_btn(1,0); T(0,0); ONA(160); go(5); ONA(160);
    /* 시험 중 고장은 횟수에 안 넣음 */
    service(2,0,200); for (int i = 0; i < 4; i++) { test_btn(1,0); T(1,0); leak(1); T(0,0); FA(1,0); go(601); FA(0,0); }
    /* 정비 모드여도 카드 없이는 충전하지 않고, 열쇠를 돌려도 충전은 그대로 */
    service(2,0,200); press(1,0); go(20); OFF(1);
    charging_card(1); in.service_key = 1; go(1); ONA(160); in.service_key = 0; go(1); ONA(160);
    /* 두 시험 */
    service(0,0,119); test_btn(1,0); test_btn(0,1); T(1,0); go(1300); T(0,0);
    service(0,0,119); test_btn(0,1); test_btn(1,0); T(0,1); A(0,0,0); B(1,60,0);
    service(0,0,120); test_btn(1,0); test_btn(0,1); T(1,1); go(5); home(219,100); go(1); T(1,0); home(300,100); go(5); T(1,0);
    service(0,0,119); test_btn(1,1); T(!mirror,mirror);
}
static void t_service_beside(void)
{
    /* 여유가 12A 이상이면 옆 차는 낮아지기만 함 */
    beside(200); test_btn(0,1); T(0,1); A(1,140,2); B(1,60,0); in.meas_b_da = 100; go(500); A(1,140,2); T(0,1);
    go(699); T(0,1); A(1,140,2); go(1); T(0,0); A(1,141,2); go(19); A(1,160,2);
    beside(160); test_btn(0,1); A(1,100,2); T(0,1);
    beside(120); test_btn(0,1); A(1,60,2); T(0,1); go(1199); A(1,60,2);
    beside(200); prio(1,0); P(1,0); test_btn(0,1); A(1,140,2); P(1,0);
    /* 시험 옆에서 새로 시작 */
    service(2,0,200); tap(1); test_btn(0,1); press(1,0); A(1,140,2); T(0,1);
    /* 모자라면 쉬었다가 저절로 이어 감 */
    int room[] = {60,100,119};
    for (int i = 0; i < 3; i++) {
        beside(room[i]); test_btn(0,1);
        for (int k = 0; k < 1200; k++) { T(0,1); B(1,60,0); AEND(); go(1); }
        T(0,0); A(1,room[i],2); UA(1,1);
    }
    /* 되풀이해도 5분 쉼에 넣지 않음 */
    beside(100); for (int i = 0; i < 4; i++) { test_btn(0,1); AEND(); go(1200); A(1,100,2); go(5); }
    beside(100); test_btn(0,1); go(10); home(300,100); go(99); AEND(); go(1); A(1,140,2); T(0,1);
    beside(100); test_btn(0,1); go(10); home(300,100); go(99); home(219,100); go(1); AEND(); home(300,100); go(99); AEND(); go(1); A(1,140,2);
    beside(100); test_btn(0,1); go(10); in.car_a = 1; go(1300); AEND(); in.car_a = 2; go(1); A(1,100,2);
    /* 주인과 차가 끝낸 것은 이어 가지 않음 */
    beside(100); test_btn(0,1); card(1); card(0); go(1300); OFF(1);
    beside(100); test_btn(0,1); in.car_a = 3; go(1); in.car_a = 2; go(1300); CHECK(!out.relay_a);
    /* 사 온 전기로 이어 가던 태양광 모드 차 */
    solar_charging(60); go(5); home(200,100); spare(0,5); ONA(60); in.service_key = 1; go(1); test_btn(0,1); AEND(); go(1200); ONA(60);
}
static void t_service_customer(void)
{
    /* 예약 시각: 열쇠가 돌려져 있어도 지킨다 */
    evening_bare(); in.service_key = 1; tap(1); press(1,0); OFF(4); test_btn(1,0); T(1,0); A(1,60,4); UA(0,1); go(1300); OFF(4); clk(23,0); go(1); ONA(160);
    evening_bare(); in.service_key = 1; tap(1); press(1,0); clk(22,59); go(300); test_btn(1,0); go(300); clk(23,0); go(899); T(1,0); A(1,60,4); go(1); T(0,0); OFF(4); go(1); ONA(160);
    /* 시험을 끝낸 정지 버튼은 예약을 지우지 않고, 시험이 아닐 때는 한 번 건너뜀 */
    evening_bare(); in.service_key = 1; tap(1); press(1,0); test_btn(1,0); go(5); in.stop_btn_a = 1; go(9); T(0,0); OFF(4); in.stop_btn_a = 0; go(5); clk(23,0); go(1); ONA(160);
    evening_bare(); in.service_key = 1; tap(1); press(1,0); test_btn(1,0); go(1205); OFF(4); in.stop_btn_a = 1; go(1); in.stop_btn_a = 0; OFF(1);
    clk(23,0); go(50); OFF(1); clk(7,0); go(1); clk(23,0); go(1); ONA(160);
    /* 해를 기다리던 차는 열쇠를 되돌리면 이어 감. 시험하지 않은 커넥터는 평소대로 */
    solar(0,1,0,200,0); press(1,0); OFF(4); in.service_key = 1; test_btn(1,0); T(1,0); A(1,60,4); spare(200,1300); OFF(4); go(3000); OFF(4); in.service_key = 0; go(1); ONA(160);
    solar(0,1,0,200,0); press(1,0); in.service_key = 1; test_btn(0,1); spare(200,1300); ONA(160);
    /* 정전 뒤 이어서 할 차 */
    power_on(2, 1); in.service_key = 1; calls(100); test_btn(1,0); T(1,0); calls(2899); OFF(4); call(); ON();
    /* 켤 때부터 눌려 있던 시험 버튼 */
    bare(0,0); ctrl_init(); in.service_key = in.test_btn_a = 1; go(5); T(0,0);
    /* 리셋은 정비 모드에서만. 누른 채 열쇠를 돌려도 듣지 않음 */
    latch(); in.reset_btn = 1; go(5); FA(1,1); in.service_key = 1; go(5); FA(1,1); in.reset_btn = 0; go(1);
    test_btn(1,0); T(0,0); in.reset_btn = 1; go(1); FA(0,0); ONA(160);
}
/* 인자가 없으면 모두, 0이면 정해진 시험만, 1~4이면 그 무작위 시험만 돌린다(나눠서 동시에 돌릴 때). */
int main(int argc, char **argv)
{
    static const int slow[] = {1, 10, 60, 200};
    int part = argc > 1 ? atoi(argv[1]) : -1;
    if (part <= 0) {
        for (mirror = 0; mirror < 2; mirror++) {
            t_basic(); t_init(); t_stop(); t_withdraw(); t_over(); t_wait();
            t_room(); t_rest(); t_sensor(); t_over_home();
            t_report_ramp(); t_report_limit(); t_report_cancel(); t_report_long(); t_count();
            t_sched_window(); t_sched_start(); t_sched_skip(); t_report_sched_off();
            t_card_grant(); t_card_expire(); t_card_lock(); t_card_sched(); t_report_restart();
            t_solar_one(); t_solar_bridge(); t_solar_sched(); t_solar_mixed(); t_solar_day(); t_report_solar_day();
            t_fault(); t_latch(); t_latch_sched(); t_hot();
            t_prio_share(); t_prio_rest(); t_prio_when(); t_prio_sched(); t_prio_solar();
            t_outage_one(); t_outage_card(); t_outage_sched(); t_outage_reset();
            t_service_test(); t_service_beside(); t_service_customer();
        }
        mirror = 0;
        t_join(); t_same_press(); t_share(); t_rest_two(); t_long_two();
        t_report_surge(); t_report_refill(); t_sched_two(); t_report_sched_off_two(); t_card_two(); t_hot_two(); t_solar_both();
        t_outage_two();
    }
    for (int k = 1; k <= 4; k++) if (part < 0 || part == k) t_random(slow[k-1], (unsigned)k);
    printf("검사 %lld, 실패 %d\n", checks, fails);
    return fails != 0;
}

/* 빌드와 실행 (ctrl 폴더에서):
 *   cc -std=c99 -Wall -Wextra -I. controller.c tests/test_controller.c -o /tmp/t && /tmp/t */
#include "controller.h"
#include <stdio.h>
#include <stdlib.h>

static ctrl_in_t in;
static ctrl_out_t out;
static int fails, checks;

static void step(int car, int start, int stop)
{
    in.car_a = car; in.start_btn_a = start; in.stop_btn_a = stop;
    ctrl_step(&in, &out);
}
static void steps(int n, int car, int start, int stop) { while (n--) step(car, start, stop); }

#define CHECK(c) do { checks++; if (!(c)) { fails++; \
    printf("실패 %s:%d %s (relay %d offer %d lamp %d)\n", __func__, __LINE__, #c, \
           (int)out.relay_a, (int)out.offer_a_da, (int)out.lamp_a); } } while (0)
#define OFF(l) CHECK(out.relay_a == 0 && out.offer_a_da == 0 && out.lamp_a == (l))
#define ON()   CHECK(out.relay_a == 1 && out.offer_a_da == in.cable_a_da && out.lamp_a == 2)

static void reset(void) { in.home_limit_da = 1000; in.home_load_da = 0; in.cable_a_da = 160; in.meas_a_da = 0; ctrl_init(); }
static void charging(void) { reset(); step(2,0,0); OFF(1); step(2,1,0); ON(); step(2,0,0); ON(); }

static void t_basic(void)
{
    reset(); step(0,0,0); OFF(0); step(1,0,0); OFF(1); step(2,0,0); OFF(1);
    step(2,1,0); ON(); steps(1000,2,0,0); ON();
    int c[] = {60,160,320};
    for (int i = 0; i < 3; i++) { in.cable_a_da = c[i]; step(2,0,0); ON(); }
    step(3,0,0); OFF(3); step(1,0,0); OFF(3); step(1,0,1); OFF(3);
    step(2,0,0); OFF(1); step(1,0,0); OFF(1); step(2,1,0); ON();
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
    charging(); step(2,0,1); OFF(1); steps(5,2,0,1); OFF(1); step(2,0,0); OFF(1); step(2,1,0); ON();
    charging(); step(2,0,1); step(2,1,1); OFF(1); step(2,1,0); OFF(1);     /* 정지 먼저 */
    charging(); step(2,1,0); step(2,1,1); OFF(1); steps(50,2,1,1); OFF(1); step(2,1,0); ON();
    charging(); step(2,1,1); OFF(1); step(2,1,0); ON();                    /* 동시에 */
    charging(); step(2,1,1); step(1,1,1); step(1,1,0); OFF(4); step(2,1,0); ON();
    charging(); step(2,1,1); step(0,1,1); step(2,1,1); step(2,1,0); OFF(1);
    charging(); step(2,1,1); step(3,1,1); step(2,1,1); step(2,1,0); OFF(1);
    charging(); step(2,1,1); step(2,0,1); step(2,1,1); step(2,1,0); OFF(1);
    charging(); step(2,1,0); step(1,1,1); step(2,1,0); OFF(1);             /* 멈춤과 겹침 */
    reset(); step(1,0,0); step(1,1,0); OFF(4); step(1,1,1); OFF(1); step(1,1,0); OFF(1); step(2,1,0); OFF(1);
}
static void t_withdraw(void)
{
    charging(); step(1,0,0); OFF(1); step(2,0,0); OFF(1); step(2,1,0); ON();
    step(1,1,0); OFF(1); step(2,1,1); step(2,1,0); OFF(1);
    charging(); step(1,1,0); OFF(4);
    charging(); step(0,0,0); OFF(0); step(2,0,0); OFF(1);
}
static void t_over(void)
{
    charging(); in.meas_a_da = 170; steps(500,2,0,0); ON();
    in.meas_a_da = 171; steps(50,2,0,0); ON();
    in.meas_a_da = 170; step(2,0,0); in.meas_a_da = 171; steps(50,2,0,0); ON();
    step(2,0,0); OFF(1); steps(100,2,0,0); OFF(1);
    in.meas_a_da = 400; step(2,1,0); ON(); steps(50,2,1,0); ON(); step(2,1,0); OFF(1);
    step(2,1,1); step(2,1,0); OFF(1);
    charging(); in.meas_a_da = 400; steps(50,2,1,0); ON(); step(2,1,1); OFF(1); step(2,1,0); OFF(1);
    charging(); in.meas_a_da = 400; steps(50,2,0,0); step(2,1,0); OFF(1); step(2,1,0); OFF(1);
    /* 케이블 값이 바뀐 주기에는 직전에 내준 값과 견준다 */
    charging(); in.meas_a_da = 160; in.cable_a_da = 100; steps(51,2,0,0); ON(); step(2,0,0); OFF(1);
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
    charging100(); home(300,241); step(1,0,0); OFF(1);
    /* 끝내는 것들 */
    resting(); step(2,0,1); OFF(1); home(300,0); steps(200,2,0,0); OFF(1);
    resting(); step(3,0,0); OFF(3); home(300,0); steps(200,2,0,0); OFF(1);
    resting(); step(0,0,0); OFF(0); home(300,0); steps(200,2,0,0); OFF(1);
    /* 쉬는 중 시작+정지는 예외가 아님 */
    resting(); step(2,1,0); step(2,1,1); OFF(1); home(300,0); step(2,1,0); OFF(1);
    /* 정지를 떼는 순간 모자라면 쉼 */
    charging100(); step(2,1,1); OFF(1); home(300,241); step(2,1,0); OFF(4);
    home(300,200); steps(99,2,0,0); OFF(4); step(2,0,0); ONA(100);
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
    in.meas_a_da = 111; steps(50,2,0,0); ONA(100); step(2,0,0); OFF(1); steps(500,2,0,0); OFF(1);
    /* 여유가 줄었는데 차가 줄이지 않음: 줄인 다음 주기부터 셈 */
    charging(); in.meas_a_da = 160; home(300,200); steps(51,2,0,0); ONA(100); step(2,0,0); OFF(1);
    /* 끊는 주기에 여유도 모자라면 끝 */
    charging100(); in.meas_a_da = 111; steps(50,2,0,0); home(300,241); step(2,0,0); OFF(1);
}

/* ---- 사용자 신고 1~5 ---- */
static void t_report_ramp(void)
{
    charging(); in.cable_a_da = 320; home(300,100); step(2,0,0); ONA(200);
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
        charging(); in.cable_a_da = 320; home(200,0); step(2,0,0); ONA(200);
        in.home_limit_da = lim[i]; for (int k = 0; k < 200; k++) { step(2,0,0); ONA(200); }
        in.home_load_da = 50; step(2,0,0); ONA(150);
        in.home_load_da = 141; step(2,0,0); OFF(4);
        reset(); in.cable_a_da = 320; home(lim[i],0); step(2,0,0); step(2,1,0); ONA(200);
    }
    charging(); in.cable_a_da = 320; home(100,0); steps(200,2,0,0); ONA(100);
    in.home_limit_da = 99; steps(99,2,0,0); ONA(199); step(2,0,0); ONA(200); steps(50,2,0,0); ONA(200);
    in.home_limit_da = 100; step(2,0,0); ONA(100);
}
static void t_report_cancel(void)
{
    resting(); step(2,1,0); OFF(1); step(2,0,0); OFF(1); home(300,200); steps(4000,2,0,0); OFF(1);
    step(2,1,0); ONA(100);
    resting(); home(300,200); steps(50,2,0,0); step(2,1,0); OFF(1); steps(500,2,1,0); OFF(1); /* 10초를 세는 중 */
    resting(); step(1,0,0); step(1,1,0); OFF(1); home(300,200); steps(500,2,0,0); OFF(1);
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

/* 명세(CHG-001~037)와 신고 1~5의 식을 옮긴 모델. 무작위 입력에서 출력이 모두 같아야 한다. */
typedef struct { int req, fin, seen, held, rest, relay, offer, over, wait, room, last, bad, lamp, ramp; long now, begun[3]; } model_t;
static model_t model_init(void) { model_t m = {0}; m.seen = 1; m.bad = 601; m.begun[0] = m.begun[1] = m.begun[2] = -1000000; return m; }
static int min(int a, int b) { return a < b ? a : b; }
static model_t model_step(model_t p, const ctrl_in_t *i)
{
    model_t n = p;
    n.now = p.now + 1;
    int limit = i->home_limit_da < 100 ? 200 : i->home_limit_da;
    int car = i->car_a, st = i->start_btn_a, sp = i->stop_btn_a;
    int hok = 0 <= i->home_load_da && i->home_load_da <= 1000;
    n.last = hok ? i->home_load_da : p.last;
    n.bad = hok ? 0 : min(p.bad + 1, 601);
    int room = n.bad <= 600 ? limit - n.last : 0, rok = room >= 60;
    int press = st && !sp && (!p.seen || p.held);
    n.over = p.relay && i->meas_a_da > p.offer + 10 ? min(p.over + 1, 51) : 0;
    n.wait = p.req && !p.relay && !p.rest && !press ? min(p.wait + 1, 601) : 0;
    n.room = p.rest && hok && rok ? min(p.room + 1, 100) : 0;
    int trip = n.over == 51, blocked = car == 0 || car == 3 || sp || trip;
    int withdrawn = p.relay && car == 1 && !press;
    n.req = blocked || (p.rest && press) ? 0 : press ? 1 : (withdrawn || n.wait == 601) ? 0 : p.req;
    n.fin = car == 3 ? 1 : (car == 0 || car == 2 || (press && !blocked && !p.rest)) ? 0 : p.fin;
    n.relay = n.req && car == 2 && rok && (!p.rest || (n.room == 100
              && (p.begun[0] - p.begun[2] > 36000 || n.now - p.begun[0] >= 3000)));
    n.ramp = p.relay ? min(room, p.ramp + 1) : room;
    n.offer = n.relay ? min(i->cable_a_da, n.ramp) : 0;
    n.rest = n.req && !n.relay && (car == 2 || p.rest);
    if (n.rest && !p.rest) { n.begun[2] = p.begun[1]; n.begun[1] = p.begun[0]; n.begun[0] = n.now; }
    n.lamp = car == 0 ? 0 : n.fin ? 3 : n.relay ? 2 : n.req ? 4 : 1;
    n.held = sp && st && car != 0 && car != 3 && ((p.relay && car == 2 && !trip) || p.held);
    n.seen = st;
    return n;
}
/* slow가 클수록 입력이 드물게 바뀌어 10초, 60초 경계까지 간다. */
static void t_random(int slow, unsigned seed)
{
    reset(); srand(seed);
    int car = 0, start = 0, stop = 0, pstop = 0, last = 0, seen_on = 0, seen_rest = 0, seen_bad = 0, seen_wait = 0;
    model_t m = model_init();
    ctrl_out_t p = {0,0,0};
    for (long i = 0; i < 3000000; i++) {
        if (rand() % (20 * slow) == 0) car = rand() % 3 ? 2 : rand() % 4;
        if (rand() % (8 * slow) == 0) start = rand() % 2;
        if (rand() % (12 * slow) == 0) stop = rand() % 5 == 0;
        if (rand() % 50 == 0) in.cable_a_da = 60 + rand() % 261;
        if (rand() % (30 * slow) == 0) in.meas_a_da = rand() % 3 ? rand() % 70 : rand() % 401;
        if (rand() % (20 * slow) == 0) in.home_limit_da = rand() % 4 ? 200 + rand() % 300 : rand() % 1001;
        if (rand() % (10 * slow) == 0) {
            int k = rand() % 8;
            in.home_load_da = k == 0 ? -1 - rand() % 9 : k == 1 ? 1001 + rand() % 9
                            : k == 2 ? in.home_limit_da - 58 - rand() % 4 : rand() % 400;
        }
        if (rand() % 200000 == 0) { ctrl_init(); m = model_init(); pstop = 0; p = (ctrl_out_t){0,0,0}; }
        step(car, start, stop);
        m = model_step(m, &in);
        if (in.home_load_da >= 0 && in.home_load_da <= 1000) last = in.home_load_da;
        int on = out.relay_a;
        CHECK(on == m.relay && out.offer_a_da == m.offer && out.lamp_a == m.lamp);
        CHECK(on ? out.offer_a_da >= 60 && out.offer_a_da <= in.cable_a_da : out.offer_a_da == 0);
        CHECK(!on || last + out.offer_a_da <= (in.home_limit_da < 100 ? 200 : in.home_limit_da));
        CHECK(!on || (car == 2 && !stop));
        CHECK((out.lamp_a == 2) == on);
        CHECK((out.lamp_a == 0) == (car == 0));
        CHECK(car != 3 || out.lamp_a == 3);
        CHECK(start || !on || (!pstop && (p.lamp_a == 2 || p.lamp_a == 4)));
        CHECK(!(p.lamp_a == 3 && (car == 1 || car == 3) && !start) || out.lamp_a == 3);
        CHECK(!(p.relay_a && car == 1 && !start) || out.lamp_a == 1);
        if (fails > 20) return;
        seen_on += on && m.room == 100; seen_rest += m.rest; seen_bad += m.bad == 601; seen_wait += m.wait == 601;
        p = out; pstop = stop;
    }
    printf("무작위(slow %d): 저절로 이음 %d, 쉼 %d, 센서 60초 초과 %d, 기다림 초과 %d\n",
           slow, seen_on, seen_rest, seen_bad, seen_wait);
}
int main(void)
{
    t_basic(); t_init(); t_stop(); t_withdraw(); t_over(); t_wait();
    t_room(); t_rest(); t_sensor(); t_over_home();
    t_report_ramp(); t_report_limit(); t_report_cancel(); t_report_long();
    t_random(1, 1); t_random(10, 2); t_random(60, 3);
    printf("검사 %d, 실패 %d\n", checks, fails);
    return fails != 0;
}

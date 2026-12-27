/* gcc -std=c99 -Wall -Wextra -o /tmp/t test_controller.c controller.c && /tmp/t */
#include <stdio.h>
#include <stdlib.h>
#include "controller.h"

static ctrl_in_t in;
static ctrl_out_t o;
static int fails, checks;

static void step(void) { ctrl_step(&in, &o); }
static void chk(int line, int n, int r, int f, int l)
{
    while (n-- > 0) {
        step();
        checks++;
        if (o.relay_a != r || o.offer_a_da != f || o.lamp_a != l) {
            printf("line %d: got %d/%d/%d want %d/%d/%d\n", line,
                   (int)o.relay_a, (int)o.offer_a_da, (int)o.lamp_a, r, f, l);
            fails++;
            return;
        }
    }
}
#define X(n, ...) chk(__LINE__, n, __VA_ARGS__)
#define OFF  0, 0, 0
#define PLUG 0, 0, 1
#define CHG  1, 200, 2
#define DONE 0, 0, 3
#define WAIT 0, 0, 4

static void reset(int car)
{
    ctrl_in_t z = {0, 0, 0, 200, 0, 400, 0};
    in = z;
    ctrl_init();
    X(1, OFF);
    in.car_a = car;
}
static void charging(void)
{
    reset(2); X(2, PLUG);
    in.start_btn_a = 1; X(1, CHG);
    in.start_btn_a = 0; X(3, CHG);
}
static void waiting(void)   /* 0번째 주기까지 진행 */
{
    reset(1); X(1, PLUG);
    in.start_btn_a = 1; X(1, WAIT);
    in.start_btn_a = 0;
}

static void examples(void)
{
    int i;
    charging(); in.car_a = 3; X(3, DONE);                                    /* 1-4 */
    in.stop_btn_a = 1; X(2, DONE); in.stop_btn_a = 0; X(1, DONE);            /* 17 */
    in.car_a = 2; X(3, PLUG); in.start_btn_a = 1; X(1, CHG);                 /* 18 */
    charging(); in.stop_btn_a = 1; X(1, PLUG); in.stop_btn_a = 0; X(20, PLUG); /* 5 */
    reset(2); X(1, PLUG); in.start_btn_a = in.stop_btn_a = 1; X(3, PLUG);    /* 6 */
    in.stop_btn_a = 0; X(3, CHG);
    reset(2); X(1, PLUG); in.start_btn_a = in.stop_btn_a = 1; X(3, PLUG);    /* 7 */
    in.start_btn_a = 0; X(1, PLUG); in.stop_btn_a = 0; X(3, PLUG);
    reset(2); in.cable_a_da = 60; X(1, PLUG); in.start_btn_a = 1; X(2, 1, 60, 2); /* 8 */
    charging(); in.cable_a_da = 160; X(1, 1, 160, 2);                        /* 9 */
    in.cable_a_da = 320; X(1, 1, 161, 2); X(1, 1, 162, 2); in.cable_a_da = 321; X(1, PLUG);
    charging(); in.cable_a_da = 59; X(1, PLUG); in.cable_a_da = 200; X(5, PLUG); /* 10 */
    charging(); in.car_a = 0; X(1, OFF); in.car_a = 2; X(3, PLUG);           /* 11 */
    ctrl_init(); in.start_btn_a = 1; X(3, PLUG);                             /* 12 */
    in.start_btn_a = 0; X(1, PLUG); in.start_btn_a = 1; X(1, CHG);
    waiting(); X(599, WAIT); in.car_a = 2; X(3, CHG);                        /* 13 */
    waiting(); X(5, WAIT); in.car_a = 2; X(3, CHG);
    waiting(); X(599, WAIT); X(1, PLUG); in.car_a = 2; X(3, PLUG);           /* 14 */
    waiting(); in.stop_btn_a = 1; X(1, PLUG); in.stop_btn_a = 0; X(1, PLUG); /* 15 */
    in.car_a = 2; X(3, PLUG);
    charging(); in.start_btn_a = 1; X(1, CHG); in.car_a = 1; X(1, PLUG);     /* 16 */
    in.car_a = 2; X(3, PLUG);
    reset(3); X(2, DONE);                                                    /* 19 */
    charging(); in.meas_a_da = 210; X(200, CHG);                             /* 20 */
    charging(); in.meas_a_da = 211; X(50, CHG); X(1, PLUG); X(5, PLUG);      /* 21 */
    in.start_btn_a = 1; X(51, CHG); X(1, PLUG); X(5, PLUG);  /* 재시작: 첫 주기는 안 셈 */
    charging();                                                              /* 22 */
    for (i = 0; i < 4; i++) { in.meas_a_da = 211; X(50, CHG); in.meas_a_da = 210; X(1, CHG); }
}

static void extra(void)
{
    /* 내준 전류는 직전 주기 값. 전류를 낮춘 주기의 측정값은 초과가 아니다 */
    charging(); in.meas_a_da = 200; X(1, CHG);
    in.cable_a_da = 100; X(51, 1, 100, 2); X(1, PLUG);
    /* offer가 바뀌어도 이어서 센다 */
    charging(); in.meas_a_da = 300; X(25, CHG); in.cable_a_da = 160; X(25, 1, 160, 2); X(1, PLUG);
    /* 60초 다시 재기 */
    waiting(); X(500, WAIT); in.start_btn_a = 1; X(1, WAIT); X(599, WAIT); X(1, PLUG);
    /* 기다림 중 다 참, 케이블 비정상, 차 빠짐: 요청이 사라진다 */
    waiting(); in.car_a = 3; X(1, DONE); in.car_a = 2; X(3, PLUG);
    waiting(); in.cable_a_da = 0; X(1, PLUG); in.cable_a_da = 200; in.car_a = 2; X(3, PLUG);
    waiting(); in.car_a = 0; X(1, OFF); in.car_a = 2; X(3, PLUG);
    /* 차 없을 때나 다 찼을 때 누른 채 바뀌어도 시작하지 않는다 */
    reset(0); in.start_btn_a = 1; X(1, OFF); in.car_a = 2; X(3, PLUG);
    reset(3); X(1, DONE); in.start_btn_a = 1; X(1, DONE); in.car_a = 2; X(3, PLUG);
    /* 꽂힌 바로 그 주기에 누르면 시작 */
    reset(2); in.start_btn_a = 1; X(1, CHG);
    /* 시작을 누른 채 정지를 눌렀다 뗌 */
    charging(); in.start_btn_a = 1; in.stop_btn_a = 1; X(2, PLUG); in.stop_btn_a = 0; X(1, CHG);
    /* 범위 밖 car, 버튼 값 */
    charging(); in.car_a = 4; X(1, OFF); in.car_a = -1; X(1, OFF);
    charging(); in.stop_btn_a = -1; X(1, PLUG);
    reset(2); X(1, PLUG); in.start_btn_a = 2; X(2, PLUG);
}

static void ramp(int from, int to)   /* 한 주기에 1씩 */
{
    while (from < to) { from++; X(1, 1, from, 2); }
}
static void rest24(void)
{
    charging(); in.home_load_da = 340; X(3, 1, 60, 2);
    in.home_load_da = 341; X(1, WAIT);
}
static void start_with(int cable, int limit, int load)
{
    reset(2); in.cable_a_da = cable; in.home_limit_da = limit; in.home_load_da = load;
    X(1, PLUG); in.start_btn_a = 1;
}

static void home_examples(void)
{
    charging(); in.home_load_da = 250; X(5, 1, 150, 2);                      /* 23 */
    in.home_load_da = 0; ramp(150, 200); X(5, CHG);
    rest24(); in.home_load_da = 340; X(99, WAIT); X(3, 1, 60, 2);            /* 24, 25 */
    rest24(); in.home_load_da = 340; X(99, WAIT); in.home_load_da = 341; X(1, WAIT); /* 26 */
    in.home_load_da = 340; X(99, WAIT); X(3, 1, 60, 2);
    start_with(200, 400, 341); X(2000, WAIT);                                /* 27 */
    in.home_load_da = 0; X(99, WAIT); X(2, CHG);
    reset(1); in.home_load_da = 341; X(1, PLUG); in.start_btn_a = 1; X(100, WAIT); /* 28 */
    in.car_a = 2; X(900, WAIT); in.home_load_da = 0; X(99, WAIT); X(2, CHG);
    rest24(); in.stop_btn_a = 1; X(1, PLUG); in.stop_btn_a = 0;              /* 29 */
    in.home_load_da = 0; X(300, PLUG);
    rest24(); in.car_a = 1; in.home_load_da = 0; X(1000, WAIT);              /* 30 */
    in.car_a = 2; X(2, CHG);
    rest24(); in.car_a = 3; X(1, DONE); in.car_a = 2; in.home_load_da = 0; X(200, PLUG); /* 31 */
    rest24(); in.car_a = 0; X(1, OFF); in.car_a = 2; in.home_load_da = 0; X(200, PLUG);
    start_with(200, 400, 250); X(2, 1, 150, 2);                              /* 32 */
    in.home_load_da = 1001; X(300, 1, 150, 2); in.home_load_da = -1; X(300, 1, 150, 2);
    X(500, WAIT); in.home_load_da = 250; X(99, WAIT); X(2, 1, 150, 2);
    in.home_load_da = 1001; X(600, 1, 150, 2);                               /* 33 */
    in.home_load_da = 250; X(1, 1, 150, 2); in.home_load_da = -1; X(600, 1, 150, 2); X(1, WAIT);
    ctrl_init(); in.start_btn_a = 0; X(1, PLUG);                             /* 34 */
    in.start_btn_a = 1; X(700, WAIT); in.home_load_da = 0; X(99, WAIT); X(2, CHG);
    rest24(); in.home_load_da = 340; X(50, WAIT);                            /* 35 */
    in.home_load_da = 1001; X(49, WAIT); X(2, 1, 60, 2);
    start_with(320, 100, 0); X(2, 1, 100, 2);                                /* 36 */
    start_with(320, 99, 0); X(2, CHG);
    start_with(320, 0, 0); X(2, CHG);
    start_with(320, 1001, 0); X(2, CHG);                                     /* 37 */
    start_with(320, 1000, 0); X(2, 1, 320, 2);
    start_with(200, 400, 100); X(2, CHG); in.home_limit_da = 0; X(2, 1, 100, 2); /* 38 */
    start_with(200, 400, 200); X(1, CHG); in.meas_a_da = 210; X(200, CHG);   /* 39 */
    start_with(200, 400, 200); X(1, CHG); in.meas_a_da = 200; X(5, CHG);     /* 40 */
    in.home_load_da = 250; X(30, 1, 150, 2); in.meas_a_da = 150; X(100, 1, 150, 2);
    start_with(200, 400, 200); X(1, CHG); in.meas_a_da = 200; X(5, CHG);     /* 41 */
    in.home_load_da = 250; X(51, 1, 150, 2); X(3, PLUG);
}

static void home_extra(void)
{
    /* 케이블 값이 늘 때도 나누어 올리고, 올리던 중 여유가 줄면 바로 낮춘다 */
    charging(); in.cable_a_da = 100; X(1, 1, 100, 2); in.cable_a_da = 200; ramp(100, 130);
    in.home_load_da = 280; X(2, 1, 120, 2);
    /* 쉬는 중 준비 안 됨이어도 여유가 끊기면 다시 잰다 */
    rest24(); in.car_a = 1; in.home_load_da = 0; X(150, WAIT); in.home_load_da = 341; X(1, WAIT);
    in.home_load_da = 0; in.car_a = 2; X(99, WAIT); X(1, CHG);
    /* 쉬는 중 케이블 비정상: 요청이 사라진다 */
    rest24(); in.cable_a_da = 0; X(1, PLUG); in.cable_a_da = 200; in.home_load_da = 0; X(200, PLUG);
    /* 두 번째로 쉴 때도 처음부터 잰다 */
    rest24(); in.home_load_da = 0; X(99, WAIT); X(1, CHG);
    in.home_load_da = 1000; X(1, WAIT); in.home_load_da = 0; X(99, WAIT); X(1, CHG);
    /* 600번째 주기에 준비됐는데 여유가 없으면 제한 없이 쉰다 */
    waiting(); in.home_load_da = 400; X(599, WAIT); in.car_a = 2; X(1000, WAIT);
    in.home_load_da = 0; X(99, WAIT); X(1, CHG);
    /* 정상값은 충전과 관계없이 기억한다. 비정상 중에도 60초 안이면 바로 시작한다 */
    start_with(200, 400, 250); in.start_btn_a = 0; X(1, PLUG);
    in.home_load_da = 5000; X(599, PLUG); in.start_btn_a = 1; X(1, 1, 150, 2); X(1, WAIT);
    /* 차가 없는 동안 60초가 지났으면 쓰지 않는다 */
    reset(0); in.home_load_da = -1; X(601, OFF); in.car_a = 2; in.start_btn_a = 1; X(5, WAIT);
    /* 과전류와 여유 부족이 겹치면 과전류가 먼저 */
    charging(); in.meas_a_da = 211; X(50, CHG); in.home_load_da = 400; X(1, PLUG);
    in.home_load_da = 0; X(200, PLUG);
    /* 극단값 */
    charging(); in.home_limit_da = INT32_MIN; in.home_load_da = INT32_MAX; X(2, CHG);
    in.home_limit_da = INT32_MAX; in.home_load_da = INT32_MIN; in.meas_a_da = INT32_MIN; X(2, CHG);
}

/* 신고 1: 쉬는 동안 시작 버튼을 누르면 취소 */
static void bug_cancel(void)
{
    rest24(); in.start_btn_a = 1; X(1, PLUG); in.home_load_da = 0; X(200, PLUG);
    in.start_btn_a = 0; X(4000, PLUG); in.start_btn_a = 1; X(2, CHG);  /* 다시 누르면 시작 */
    /* 다시 시작할 바로 그 주기에 눌러도 취소 */
    rest24(); in.home_load_da = 0; X(99, WAIT); in.start_btn_a = 1; X(1, PLUG);
    /* 차가 준비 안 됨이어도 취소 */
    rest24(); in.car_a = 1; X(5, WAIT); in.start_btn_a = 1; X(1, PLUG);
    in.start_btn_a = 0; in.car_a = 2; in.home_load_da = 0; X(200, PLUG);
    /* 쉬기 전부터 누르고 있던 버튼은 취소가 아니다 */
    start_with(200, 400, 400); X(300, WAIT); in.home_load_da = 0; X(99, WAIT); X(1, CHG);
    /* 취소 뒤 여유가 없을 때 다시 누르면 다시 쉬며 기다린다 */
    rest24(); in.start_btn_a = 1; X(1, PLUG); in.start_btn_a = 0; X(1, PLUG);
    in.start_btn_a = 1; X(3, WAIT); in.home_load_da = 0; X(99, WAIT); X(1, CHG);
    /* 차의 준비를 기다리는 동안 누르는 것은 취소가 아니다 (그대로) */
    waiting(); X(5, WAIT); in.start_btn_a = 1; X(1, WAIT); in.car_a = 2; X(1, CHG);
}

/* 충전 중에 한 주기 쉬게 하고, 쉬기 시작한 주기를 포함해 off주기 뒤에 다시 붙는지 본다 */
static void rest_once(int line, int off)
{
    in.home_load_da = 400; chk(line, 1, WAIT);
    in.home_load_da = 0; chk(line, off - 1, WAIT); chk(line, 1, CHG);
}
#define REST(off) rest_once(__LINE__, off)

/* 신고 2: 1시간 안에 세 번째로 쉬면 쉬기 시작한 때부터 5분 */
static void bug_long_rest(void)
{
    charging(); REST(100); X(100, CHG); REST(100); X(100, CHG); REST(3000);
    REST(3000);                                       /* 네 번째도 */
    X(36000, CHG); REST(100); REST(100); REST(3000);  /* 뜸해지면 다시 10초 */
    /* 경계: 첫 번째로부터 정확히 1시간이면 5분, 한 주기 더 지나면 10초 */
    charging(); REST(100); REST(100); X(36000 - 202, CHG); REST(3000);
    charging(); REST(100); REST(100); X(36000 - 201, CHG); REST(100);
    /* 5분이 지났어도 여유는 10초 이어져야 한다 */
    charging(); REST(100); REST(100); in.home_load_da = 400; X(5000, WAIT);
    in.home_load_da = 0; X(99, WAIT); X(1, CHG);
    charging(); REST(100); REST(100); in.home_load_da = 400; X(1, WAIT);
    in.home_load_da = 0; X(2949, WAIT); in.home_load_da = 400; X(1, WAIT);
    in.home_load_da = 0; X(99, WAIT); X(1, CHG);
    /* 길게 쉬는 중에도 취소된다. 전원이 다시 들어오면 횟수는 처음부터 */
    charging(); REST(100); REST(100); in.home_load_da = 400; X(1, WAIT);
    in.start_btn_a = 1; X(1, PLUG); in.home_load_da = 0; X(4000, PLUG);
    charging(); REST(100); REST(100); REST(3000);
}

/* 2절의 불변 조건을 무작위 입력으로 확인 */
static void fuzz(void)
{
    static const int cab[] = {59, 60, 61, 200, 200, 200, 320, 321, 0, -5};
    static const int lim[] = {400, 400, 300, 1000, 100, 99, 0, 1001, -7};
    long i, on = 0, since = 1000000;   /* since: 마지막 정상 사용량 뒤로 지난 주기 */
    int load = 0, limit, prev = 0;
    int bad = 0;
    srand(1); reset(0);
    for (i = 0; i < 2000000; i++) {
        if (rand() % 20 == 0) in.car_a = rand() % 6 - 1;
        if (rand() % 10 == 0) in.car_a = 2;
        if (rand() % 4 == 0) in.start_btn_a = rand() % 2;
        in.stop_btn_a = rand() % 15 == 0;
        if (rand() % 10 == 0) in.cable_a_da = cab[rand() % 10];
        if (rand() % 50 == 0) in.home_limit_da = lim[rand() % 9];
        if (rand() % 100 == 0) in.home_load_da = rand() % 450;
        if (rand() % 3000 == 0) in.home_load_da = rand() % 2 ? -1 : 1001;
        in.meas_a_da = rand() % 401;
        step();
        since++;
        if (in.home_load_da >= 0 && in.home_load_da <= 1000) { load = in.home_load_da; since = 0; }
        limit = in.home_limit_da < 100 || in.home_limit_da > 1000 ? 200 : in.home_limit_da;
        if (o.relay_a && (since > 600 || load + o.offer_a_da > limit)) bad++;
        if (o.relay_a && prev && o.offer_a_da > prev + 1) bad++;
        prev = o.offer_a_da;
        on += o.relay_a;
        if ((in.stop_btn_a || in.car_a != 2) && o.relay_a) bad++;
        if (o.relay_a ? (o.offer_a_da < 60 || o.offer_a_da > in.cable_a_da)
                      : o.offer_a_da != 0) bad++;
        if ((o.lamp_a == 2) != (o.relay_a == 1)) bad++;
    }
    checks++;
    if (bad || !on) { printf("fuzz: bad=%d on=%ld\n", bad, on); fails++; }
}

int main(void)
{
    examples(); extra(); home_examples(); home_extra(); bug_cancel(); bug_long_rest(); fuzz();
    printf("%d checks, %d failures\n", checks, fails);
    return fails != 0;
}

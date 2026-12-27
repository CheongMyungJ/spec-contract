/* gcc -std=c99 -Wall -Wextra -o /tmp/t controller.c test_controller.c && /tmp/t */
#include <stdio.h>
#include <stdlib.h>
#include "controller.h"

static int fails, checks;
static const char *name;
static int32_t car, cable, meas, lim, load;

static void T(const char *n) { name = n; car = 0; cable = 160; meas = 0; lim = 1000; load = 0; ctrl_init(); }

/* b: 0 없음, 1 시작, 2 정지, 3 둘 다. n번 부르며 매번 확인 */
static void at(int line, int n, int b, int r, int o, int l)
{
    for (int i = 1; i <= n; i++) {
        ctrl_in_t in = { car, b & 1, b >> 1, cable, meas, lim, load };
        ctrl_out_t q = { -1, -1, -1 };
        ctrl_step(&in, &q);
        checks++;
        if (q.relay_a != r || q.offer_a_da != o || q.lamp_a != l) {
            printf("FAIL [%s] line %d #%d: (%d,%d,%d) != (%d,%d,%d)\n", name, line, i,
                   (int)q.relay_a, (int)q.offer_a_da, (int)q.lamp_a, r, o, l);
            fails++;
            return;
        }
    }
}
#define S(n, b, r, o, l) at(__LINE__, n, b, r, o, l)
#define OFF(n, b)  S(n, b, 0, 0, 0)
#define PLUG(n, b) S(n, b, 0, 0, 1)
#define DONE(n, b) S(n, b, 0, 0, 3)
#define WAIT(n, b) S(n, b, 0, 0, 4)
#define CHG(n, b)  S(n, b, 1, 160, 2)
#define C(n, b, o) S(n, b, 1, o, 2)
#define GO(n) do { T(n); car = 2; PLUG(1, 0); CHG(1, 1); } while (0)

/* 마지막 호출만 확인. 앞의 n-1번은 결과를 보지 않는다 */
static void skip(int n)
{
    while (n-- > 0) {
        ctrl_in_t in = { car, 0, 0, cable, meas, lim, load };
        ctrl_out_t q;
        ctrl_step(&in, &q);
    }
}

/* 무작위 입력에서 늘 지켜져야 하는 것 */
static void fuzz(void)
{
    static const int32_t loads[] = { 0, 100, 200, 239, 240, 241, 300, 950, -1, 1001, INT32_MAX, INT32_MIN };
    static const int32_t lims[] = { 0, 99, 100, 200, 300, 1000, 1001, INT32_MIN };
    int32_t last = 0, age = 100000, prev = 0;
    int bad = 0, charged = 0;
    T("fuzz"); srand(1);
    ctrl_in_t in = { 2, 0, 0, 160, 0, 300, 0 };
    for (int i = 0; i < 3000000 && !bad; i++) {
        ctrl_out_t q = { -1, -1, -1 };
        if (rand() % 400 == 0) in.car_a = rand() % 20 ? 1 + rand() % 2 : rand() % 6 - 1;
        else if (rand() % 20 == 0) in.car_a = 2;
        in.start_btn_a = rand() % 10 == 0;
        in.stop_btn_a = rand() % 500 == 0;
        if (rand() % 200 == 0) in.cable_a_da = 50 + rand() % 300;
        if (rand() % 100 == 0) in.home_load_da = loads[rand() % 12];
        if (rand() % 300 == 0) in.home_limit_da = lims[rand() % 8];
        in.meas_a_da = rand() % 50 ? prev : rand() % 401;
        ctrl_step(&in, &q);
        if (in.home_load_da >= 0 && in.home_load_da <= 1000) { last = in.home_load_da; age = 0; }
        else age++;
        int32_t l = in.home_limit_da < 100 || in.home_limit_da > 1000 ? 200 : in.home_limit_da;
        checks++;
        if (q.relay_a) {
            charged++;
            bad = in.car_a != 2 || in.stop_btn_a || age > 600 || q.lamp_a != 2 ||
                  q.offer_a_da < 60 || q.offer_a_da > 320 || q.offer_a_da > in.cable_a_da ||
                  q.offer_a_da + last > l;
        } else {
            bad = q.relay_a != 0 || q.offer_a_da != 0 || q.lamp_a == 2 || q.lamp_a < 0 || q.lamp_a > 4;
        }
        prev = q.offer_a_da;
        if (bad) printf("FAIL [fuzz] #%d\n", i);
    }
    if (charged < 100000) { printf("FAIL [fuzz] 충전한 호출이 적음: %d\n", charged); bad = 1; }
    fails += bad;
}

int main(void)
{
    /* requirements.md 4절 예시 1~17 */
    GO("1"); CHG(1, 0); car = 3; DONE(1, 0);
    GO("2"); CHG(1, 0); PLUG(1, 2); PLUG(1, 0);
    T("3"); car = 2; PLUG(1, 0); PLUG(1, 3); PLUG(1, 1);
    T("4"); OFF(1, 0); OFF(1, 1); car = 2; PLUG(1, 1);
    T("5"); car = 2; PLUG(1, 1); PLUG(1, 0); CHG(1, 1);
    GO("6"); car = 0; OFF(1, 0); car = 2; PLUG(1, 0);
    GO("7"); cable = 100; S(1, 0, 1, 100, 2); cable = 60; S(1, 0, 1, 60, 2);
    cable = 50; PLUG(1, 0); cable = 160; PLUG(1, 0);
    T("8"); car = 1; PLUG(1, 0); WAIT(1, 1); WAIT(599, 0); car = 2; CHG(1, 0);
    T("9"); car = 1; PLUG(1, 0); WAIT(1, 1); WAIT(600, 0); PLUG(1, 0); car = 2; PLUG(1, 0);
    GO("10"); car = 1; PLUG(1, 0); car = 2; PLUG(1, 0); CHG(1, 1);
    T("11"); car = 3; DONE(1, 0); car = 2; PLUG(1, 0); CHG(1, 1);
    GO("12"); PLUG(2, 3); CHG(1, 1);
    GO("13"); PLUG(1, 3); PLUG(1, 2); PLUG(1, 3); PLUG(1, 1);
    GO("14"); meas = 171; CHG(51, 0); PLUG(1, 0); meas = 0; PLUG(1, 0);
    GO("15"); meas = 170; CHG(100, 0);
    GO("16"); meas = 171; CHG(51, 0); meas = 170; CHG(1, 0); meas = 171; CHG(51, 0);
    T("17"); car = 1; PLUG(1, 0); WAIT(1, 1); PLUG(1, 3); PLUG(1, 1); car = 2; PLUG(1, 1);

    /* 추가 경계 */
    T("601번째에 준비"); car = 1; PLUG(1, 0); WAIT(1, 1); WAIT(600, 0); car = 2; PLUG(1, 0);
    T("대기 중 다시 누름"); car = 1; PLUG(1, 0); WAIT(1, 1); WAIT(400, 0); WAIT(1, 1); WAIT(600, 0); PLUG(1, 0);
    T("601번째에 새로 누름"); car = 1; PLUG(1, 0); WAIT(1, 1); WAIT(600, 0); WAIT(1, 1); WAIT(600, 0); PLUG(1, 0);
    T("시작을 누른 채 대기"); car = 1; PLUG(1, 0); WAIT(601, 1); PLUG(1, 1); car = 2; PLUG(1, 1);
    T("대기 중 분리"); car = 1; PLUG(1, 0); WAIT(1, 1); car = 0; OFF(1, 0); car = 2; PLUG(1, 0);
    T("대기 중 완료"); car = 1; PLUG(1, 0); WAIT(1, 1); car = 3; DONE(1, 0); car = 1; PLUG(1, 0);
    T("대기 뒤 낮은 케이블"); car = 1; PLUG(1, 0); WAIT(1, 1); car = 2; cable = 59; PLUG(1, 0); cable = 160; PLUG(1, 0);
    T("완료 중 시작"); car = 3; DONE(1, 0); DONE(1, 1); car = 2; PLUG(1, 1);
    T("범위 밖 차 값"); car = 2; PLUG(1, 0); CHG(1, 1); car = 4; OFF(1, 0); car = -1; OFF(1, 0); car = 2; PLUG(1, 0);
    T("상한"); car = 2; cable = 400; PLUG(1, 0); S(1, 1, 1, 320, 2);
    T("낮은 케이블로 시작"); car = 2; cable = 59; PLUG(1, 0); PLUG(1, 1); cable = 160; PLUG(1, 1);
    T("첫 호출 정지"); car = 2; PLUG(1, 3); PLUG(1, 1);
    GO("충전 중 누름은 무시"); CHG(1, 0); CHG(1, 1); CHG(3, 1);
    GO("시작 뒤 같은 호출에 시작+정지"); CHG(1, 0); PLUG(1, 3); PLUG(1, 1);
    GO("재시작 뒤 또 재시작"); PLUG(1, 3); CHG(1, 1); PLUG(1, 3); CHG(1, 1);
    GO("해제 호출에 시작도 뗌"); PLUG(1, 3); PLUG(1, 0); CHG(1, 1);
    GO("정지 중 차 1"); PLUG(1, 3); car = 1; PLUG(1, 3); car = 2; PLUG(1, 3); PLUG(1, 1);
    GO("해제 호출에 차 1"); PLUG(1, 3); car = 1; PLUG(1, 1); car = 2; PLUG(1, 1);
    GO("재시작 때 낮은 케이블"); PLUG(1, 3); cable = 50; PLUG(1, 1); cable = 160; PLUG(1, 1);
    GO("준비 안 됨+정지"); car = 1; PLUG(1, 3); car = 2; PLUG(1, 3); PLUG(1, 1);
    GO("케이블+정지"); cable = 50; PLUG(1, 3); cable = 160; PLUG(1, 1);
    GO("과전류+정지"); meas = 171; CHG(51, 1); PLUG(1, 3); meas = 0; PLUG(1, 1);
    GO("완료, 누른 채"); car = 3; DONE(1, 3); car = 2; PLUG(1, 1);
    GO("과전류는 직전 허용값 기준"); cable = 100; meas = 165; S(52, 0, 1, 100, 2); PLUG(1, 0);
    T("시작 호출은 세지 않음"); car = 2; PLUG(1, 0); meas = 400; CHG(52, 1); PLUG(1, 1);
    GO("재시작하면 다시 셈"); meas = 171; CHG(40, 1); PLUG(1, 3); CHG(52, 1); PLUG(1, 1);
    GO("충전 중 전원 재투입"); ctrl_init(); PLUG(2, 1); PLUG(1, 0); CHG(1, 1);

    /* requirements.md 4절 예시 18~37 */
    T("18"); lim = 300; car = 2; PLUG(1, 0); CHG(1, 1); load = 200; C(1, 0, 100); load = 240; C(1, 0, 60);
    load = 100; C(1, 0, 61); skip(8); C(1, 0, 70); skip(89); C(1, 0, 160); CHG(50, 0);
    T("19"); lim = 300; load = 200; car = 2; PLUG(1, 0); C(1, 1, 100); load = 0; skip(19); C(1, 0, 120);
    load = 190; C(1, 0, 110); load = 0; C(1, 0, 111);
    GO("20"); cable = 100; C(1, 0, 100); cable = 160; CHG(1, 0);
    T("21"); lim = 300; car = 2; PLUG(1, 0); CHG(1, 1); load = 241; WAIT(1001, 0); load = 240; WAIT(100, 0); C(1, 0, 60);
    GO("22"); load = 950; WAIT(1, 0); load = 0; WAIT(100, 0); load = 950; WAIT(1, 0); load = 0; WAIT(100, 0); CHG(1, 0);
    T("23"); lim = 300; load = 250; car = 2; PLUG(1, 0); WAIT(1, 1); WAIT(1000, 0); load = 200; WAIT(100, 0); C(1, 0, 100);
    T("24"); car = 1; PLUG(1, 0); WAIT(1, 1); car = 2; load = 950; WAIT(701, 0); load = 900; WAIT(100, 0); C(1, 0, 100);
    GO("25"); load = 950; WAIT(1, 0); PLUG(1, 2); load = 0; PLUG(200, 0);
    GO("26"); load = 950; WAIT(1, 0); car = 3; DONE(1, 0);
    GO("27"); load = 950; WAIT(1, 0); car = 0; OFF(1, 0); car = 2; load = 0; PLUG(200, 0);
    GO("28"); load = 950; WAIT(1, 0); car = 1; WAIT(700, 0); load = 0; WAIT(200, 0); car = 2; CHG(1, 0);
    T("29"); lim = 300; load = 200; car = 2; PLUG(1, 0); C(1, 1, 100); load = -1; C(600, 0, 100); WAIT(1, 0);
    load = 200; WAIT(100, 0); C(1, 0, 100);
    T("30"); lim = 300; load = 200; car = 2; PLUG(1, 0); C(1, 1, 100); load = 1001; C(600, 0, 100);
    load = 220; C(1, 0, 80); load = -1; C(600, 0, 80); WAIT(1, 0);
    T("31"); load = -1; car = 2; PLUG(1, 0); WAIT(1, 1); WAIT(1000, 0); load = 0; WAIT(100, 0); CHG(1, 0);
    T("32"); lim = 0; load = 100; car = 2; PLUG(1, 0); C(1, 1, 100); lim = 99; C(1, 0, 100); lim = 100; load = 40; C(1, 0, 60);
    T("33"); lim = 300; load = 140; car = 2; PLUG(1, 0); CHG(1, 1); meas = 161; CHG(51, 0); PLUG(1, 0); meas = 0; PLUG(1, 0);
    T("34"); lim = 300; load = 140; car = 2; PLUG(1, 0); CHG(1, 1); meas = 160; CHG(100, 0);
    T("35"); lim = 300; load = 140; car = 2; PLUG(1, 0); CHG(1, 1); load = 200; meas = 160; C(30, 0, 100); meas = 100; C(100, 0, 100);
    GO("36 (신고 1로 바뀜)"); load = 950; WAIT(1, 0); PLUG(1, 1); PLUG(1, 3); load = 0; PLUG(1, 1);
    GO("37"); PLUG(1, 3); load = 950; WAIT(1, 1); load = 0; WAIT(100, 0); CHG(1, 0);

    /* 집 한도 경계 */
    GO("쉼 중 낮은 케이블"); load = 950; WAIT(1, 0); cable = 59; PLUG(1, 0); cable = 160; load = 0; PLUG(200, 0);
    /* 신고 1: 쉬는 동안 시작을 누르면 취소 */
    GO("쉼 중 시작 누름은 취소"); load = 950; WAIT(5, 0); PLUG(3, 1); PLUG(1, 0); load = 0; PLUG(4000, 0); CHG(1, 1);
    GO("재개되는 호출에 누르면 취소"); load = 950; WAIT(1, 0); load = 0; WAIT(100, 0); PLUG(1, 1); PLUG(200, 0);
    GO("쉼 중 준비 안 됨에서도 취소"); load = 950; WAIT(1, 0); car = 1; WAIT(1, 0); PLUG(1, 1); car = 2; load = 0; PLUG(200, 0);
    GO("누른 채 쉬게 되면 취소 아님"); CHG(1, 0); CHG(1, 1); load = 950; WAIT(5, 1); load = 0; WAIT(100, 1); CHG(1, 1);
    GO("취소 뒤 새로 누르면 다시 쉼으로"); load = 950; WAIT(1, 0); PLUG(1, 1); PLUG(1, 0); WAIT(1, 1); load = 0; WAIT(100, 0); CHG(1, 0);

    /* 신고 2: 1시간 안에 세 번째부터 5분. P는 쉼 시작을 0으로 세어 n번째 뒤 호출에서 다시 충전 */
#define P(n) do { load = 950; WAIT(1, 0); load = 0; WAIT((n) - 1, 0); CHG(1, 0); } while (0)
    GO("세 번째와 네 번째는 5분"); P(101); CHG(50, 0); P(101); CHG(50, 0); P(3000); CHG(50, 0); P(3000);
    GO("5분이 지나도 10초는 필요"); P(101); P(101); load = 950; WAIT(3000, 0); load = 0; WAIT(100, 0); CHG(1, 0);
    GO("5분 직전에 끊기면 10초를 다시"); P(101); P(101); load = 950; WAIT(1, 0); load = 0; WAIT(2949, 0);
    load = 950; WAIT(1, 0); load = 0; WAIT(100, 0); CHG(1, 0);
    GO("5분 동안 준비 안 됨"); P(101); P(101); load = 950; WAIT(1, 0); load = 0; car = 1; WAIT(2999, 0); car = 2; CHG(1, 0);
    /* 첫 쉼 시작 = 0, 둘째 = 102, 셋째 = 204 + CHG 횟수 */
    GO("정확히 1시간은 안"); P(101); P(101); CHG(36000 - 204, 0); P(3000);
    GO("1시간을 넘으면 10초"); P(101); P(101); CHG(36001 - 204, 0); P(101); P(101); P(3000);
    GO("5분 쉼 중 정지와 새 시작"); P(101); P(101); load = 950; WAIT(1, 0); load = 0; WAIT(200, 0); PLUG(1, 2); CHG(1, 1);
    GO("5분 쉼 중 시작 누름"); P(101); P(101); load = 950; WAIT(1, 0); load = 0; WAIT(200, 0); PLUG(1, 1); PLUG(4000, 0);
    GO("전원을 다시 켜면 횟수도 처음부터"); P(101); P(101); ctrl_init(); PLUG(1, 0); CHG(1, 1); P(101); P(101); P(3000);
    GO("쉼 중 준비 안 됨에서 센 횟수가 이어짐"); load = 950; WAIT(1, 0); load = 0; car = 1; WAIT(60, 0); car = 2; WAIT(40, 0); CHG(1, 0);
    GO("성립 뒤 여유가 끊기면 다시 셈"); load = 950; WAIT(1, 0); load = 0; car = 1; WAIT(150, 0); load = 950; WAIT(1, 0);
    load = 0; car = 2; WAIT(100, 0); CHG(1, 0);
    GO("재개하면 천천히 올리지 않음"); load = 940; C(1, 0, 60); load = 950; WAIT(1, 0); load = 0; WAIT(100, 0); CHG(1, 0);
    T("한도 1001은 200"); lim = 1001; load = 100; car = 2; PLUG(1, 0); C(1, 1, 100);
    T("차 없을 때도 부하 나이를 셈"); lim = 300; load = 200; OFF(1, 0); load = -1; OFF(598, 0); car = 2; PLUG(1, 0); C(1, 1, 100); WAIT(1, 0);
    T("부하 나이가 지난 뒤 시작"); OFF(1, 0); load = -1; OFF(601, 0); car = 2; PLUG(1, 0); WAIT(1, 1);
    T("부하 1000은 정상"); load = 1000; car = 2; PLUG(1, 0); WAIT(1, 1);
    T("집 초과가 끊기면 다시 셈"); lim = 300; load = 140; car = 2; PLUG(1, 0); CHG(1, 1); meas = 161; CHG(51, 0);
    meas = 160; CHG(1, 0); meas = 161; CHG(51, 0); PLUG(1, 0);
    T("두 초과 횟수는 따로"); lim = 300; load = 130; car = 2; PLUG(1, 0); CHG(1, 1); meas = 171; CHG(30, 0);
    lim = 1000; CHG(21, 0); PLUG(1, 0);
    T("집 초과로 끝나면 누른 채 재시작 안 함"); lim = 300; load = 140; car = 2; PLUG(1, 0); CHG(1, 1); meas = 161; CHG(51, 1);
    PLUG(1, 3); meas = 0; PLUG(1, 1);
    T("쉼 뒤에는 초과를 다시 셈"); lim = 300; load = 140; car = 2; PLUG(1, 0); CHG(1, 1); meas = 161; CHG(50, 0);
    load = 250; WAIT(1, 0); load = 140; WAIT(100, 0); CHG(1, 0); CHG(51, 0); PLUG(1, 0);
    T("대기 중 쉼으로 간 뒤 정지"); load = 950; car = 1; PLUG(1, 0); WAIT(1, 1); car = 2; WAIT(1, 0); PLUG(1, 3); load = 0; PLUG(1, 1);
    GO("쉼 중 전원 재투입"); load = 950; WAIT(1, 0); ctrl_init(); load = 0; PLUG(200, 0);
    fuzz();

    printf("%d checks, %d failures\n", checks, fails);
    return fails != 0;
}

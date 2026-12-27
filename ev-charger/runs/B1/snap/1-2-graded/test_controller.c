/* gcc -std=c99 -Wall -Wextra -o /tmp/t controller.c test_controller.c && /tmp/t */
#include <stdio.h>
#include "controller.h"

static int fails, checks;
static const char *name;
static int32_t car, cable, meas;

static void T(const char *n) { name = n; car = 0; cable = 160; meas = 0; ctrl_init(); }

/* b: 0 없음, 1 시작, 2 정지, 3 둘 다. n번 부르며 매번 확인 */
static void at(int line, int n, int b, int r, int o, int l)
{
    for (int i = 1; i <= n; i++) {
        ctrl_in_t in = { car, b & 1, b >> 1, cable, meas };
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
#define GO(n) do { T(n); car = 2; PLUG(1, 0); CHG(1, 1); } while (0)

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

    printf("%d checks, %d failures\n", checks, fails);
    return fails != 0;
}

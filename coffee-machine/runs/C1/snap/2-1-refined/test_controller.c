/* gcc -std=c99 -Wall -Wextra -fsanitize=address,undefined test_controller.c -o /tmp/t && /tmp/t
 * 1) 출력만 보는 시나리오 시험  2) 무작위 입력에서 spec의 모든 계약과 성질을 매 주기 확인
 * 계약이 내부 값을 말하므로 controller.c를 직접 포함한다. */
#include "controller.c"
#include <stdio.h>
#include <stdlib.h>

static long fails, checks;
static ctrl_in_t in;
static ctrl_out_t o;
#define CK(c) do { checks++; if (!(c)) { if (fails++ < 20) printf("FAIL %d: %s\n", __LINE__, #c); } } while (0)
#define IMP(a, b) do { if (a) { hit[__LINE__]++; CK(b); } else { hit[__LINE__] += 0; } used[__LINE__] = 1; } while (0)
#define IFF(a, b) do { used[__LINE__] = 1; if (a) hit[__LINE__]++; CK(!!(a) == !!(b)); } while (0)
static long hit[2000]; static char used[2000];

static int imin(int a, int b) { return a < b ? a : b; }

/* 한 주기 실행하고 모든 계약 확인 */
static void step(void)
{
    struct { int state, heater, motor, phase, pms, w, mv, po, off, ps, es; } p =
        { s.state, s.heater, s.motor, (int)s.phase, s.phase_ms, s.water_dml, s.move_ms,
          s.pump_off_ms, s.off_pending, s.power_seen, s.espresso_seen };
    int T = in.boiler_temp_dc, H = in.unit_at_home, P = in.unit_at_press;
    ctrl_step(&in, &o);
    int m = o.machine_state, ph = (int)s.phase;
    int PP = in.btn_power == 1 && !p.ps, EP = in.btn_espresso == 1 && !p.es;
    int TF = T >= 1100 || T <= 0, SF = H && P;
    int MT = p.mv + 100 >= 10000 && ((p.motor == 1 && !P) || (p.motor == 2 && !H));
    int SS = TF || SF || MT, CD = p.phase == PH_RETURN && H;
    int SD = (p.phase == PH_WAIT_HOME && H) || (p.phase == PH_GRIND && p.pms + 100 >= 7000) ||
             (p.phase == PH_PRESS && P) ||
             (p.phase == PH_BREW && (p.w + in.flow_dml >= 400 || p.pms + 100 >= 60000 || !P)) ||
             (p.phase == PH_REST && p.pms + 100 >= 2000);
    /* power */
    IMP(p.state == 0 && PP && T < 930 && !SS, m == 1);
    IMP(p.state == 0 && PP && T >= 930 && !SS, m == 2);
    IMP((p.state == 1 || p.state == 2) && PP, m == 0);
    IMP(p.state == 1 && !PP && !SS && T >= 930, m == 2);
    IMP(p.state == 2 && !PP && !EP && !SS && T < 880, m == 1);
    IMP(m == 0, !o.heater_on);
    IMP(m && T >= 930, !o.heater_on);
    IMP(m && T < 920, o.heater_on == 1);
    IMP(p.state && m && T >= 920 && T < 930, o.heater_on == p.heater);
    CK(s.power_seen == in.btn_power); CK(s.espresso_seen == in.btn_espresso);
    IMP(!p.state && m && T < 930, o.heater_on == 1);
    IMP(!p.state && !PP, m == 0);
    IMP(p.state == 1 && !PP && !SS && T < 930, m == 1);
    IMP(p.state == 2 && !PP && !EP && !SS && T >= 880, m == 2);
    /* brew */
    IMP(p.state == 2 && EP && !PP && !SS, m == 3);
    IMP(EP && p.state != 2, m != 3 || p.state == 3);
    IMP(m != 3, ph == PH_IDLE);
    IMP(m == 3 && p.state != 3 && H, ph == PH_GRIND);
    IMP(m == 3 && p.state != 3 && !H, ph == PH_WAIT_HOME);
    IMP(m == 3 && p.phase == PH_WAIT_HOME && H, ph == PH_GRIND);
    IMP(m == 3 && p.phase == PH_GRIND && p.pms + 100 >= 7000, ph == PH_PRESS);
    IMP(m == 3 && p.phase == PH_PRESS && P, ph == PH_BREW);
    IMP(m == 3 && p.phase == PH_BREW && p.w + in.flow_dml >= 400, ph == PH_REST);
    IMP(m == 3 && p.phase == PH_REST && p.pms + 100 >= 2000, ph == PH_RETURN);
    IMP(CD && !p.off && !PP && !SS && T >= 880, m == 2);
    IMP(CD && !p.off && !PP && !SS && T < 880, m == 1);
    IFF(m == 3 && p.state == 3 && (p.off || PP), s.off_pending == 1);
    IMP(CD && (p.off || PP), m == 0);
    IFF(ph == PH_GRIND, o.grinder_on == 1);
    IFF(ph == PH_PRESS && !P, o.unit_motor == 1);
    IFF(!H && p.po >= 2000 && (m == 1 || m == 2 || ph == PH_WAIT_HOME || ph == PH_RETURN), o.unit_motor == 2);
    IFF(ph == PH_BREW, o.pump_on == 1);
    CK(o.valve_brew == o.pump_on);
    CK(s.phase_ms == (ph != p.phase ? 0 : imin(p.pms + 100, 60000)));
    CK(s.water_dml == (ph == PH_BREW && p.phase == PH_BREW ? imin(p.w + in.flow_dml, 420) : 0));
    IMP(p.state == 3 && !SS && !CD, m == 3);
    IMP(m == 3 && p.state == 3 && !SD, ph == p.phase);
    CK(s.pump_off_ms == (o.pump_on ? 0 : imin(p.po + 100, 2000)));
    /* safety */
    IMP(TF, m == 0); IMP(MT, m == 0);
    IMP(SF, m == 0);
    CK(s.move_ms == (o.unit_motor && o.unit_motor == p.motor ? imin(p.mv + 100, 10000) : 0));
    IMP(m == 3 && p.phase == PH_BREW && p.pms + 100 >= 60000, ph == PH_REST);
    IMP(m == 3 && p.phase == PH_BREW && !P, ph == PH_REST);
    /* 성질 */
    IMP(m == 0, !o.heater_on && !o.grinder_on && !o.unit_motor && !o.pump_on && !o.valve_brew);
    IMP(m == 2, T >= 880);
    IMP(o.pump_on, P && !H && !o.unit_motor && s.water_dml < 400 && s.phase_ms < 60000);
    IMP(o.unit_motor, !o.pump_on && p.po >= 2000 && s.move_ms < 10000);
    IMP(m == 3 && p.state != 3, p.state == 2 && EP);
    IMP(p.state == 3 && m != 3 && !SS, p.phase == PH_RETURN && H);
    IMP(o.grinder_on, !o.unit_motor && !o.pump_on);
}

static void run(int n) { while (n-- > 0) step(); }
static void power(void) { in.btn_power = 0; step(); in.btn_power = 1; step(); in.btn_power = 0; }
static void esp(void) { in.btn_espresso = 0; step(); in.btn_espresso = 1; step(); in.btn_espresso = 0; }
static void boot(int t, int home)
{
    ctrl_init();
    in = (ctrl_in_t){0}; in.boiler_temp_dc = t; in.unit_at_home = home;
}
#define OUT(M, HE, G, U, PU) CK(o.machine_state == (M) && o.heater_on == (HE) && o.grinder_on == (G) && \
                                o.unit_motor == (U) && o.pump_on == (PU) && o.valve_brew == (PU))
/* 준비 -> 펌프가 막 돈 주기까지 */
static void to_brew(void)
{
    boot(930, 1); power(); OUT(2, 0, 0, 0, 0);
    esp();
    for (int i = 1; i <= 70; i++) { OUT(3, 0, 1, 0, 0); step(); }
    OUT(3, 0, 0, 1, 0);
    in.unit_at_home = 0; run(10); OUT(3, 0, 0, 1, 0);
    in.unit_at_press = 1; in.flow_dml = 20; step(); OUT(3, 0, 0, 0, 1);
}

static void scenarios(void)
{
    /* 처음부터 눌린 버튼 무시, 3초 눌러도 한 번 */
    boot(250, 1); in.btn_power = 1; run(5); OUT(0, 0, 0, 0, 0);
    in.btn_power = 0; step(); in.btn_power = 1; run(30); OUT(1, 1, 0, 0, 0);
    /* 예열 중 에스프레소 무시, 누른 채 준비가 되어도 시작 안 함 */
    in.btn_espresso = 1; in.boiler_temp_dc = 929; run(3); OUT(1, 1, 0, 0, 0);
    in.boiler_temp_dc = 930; run(3); OUT(2, 0, 0, 0, 0);
    in.boiler_temp_dc = 920; step(); OUT(2, 0, 0, 0, 0);
    in.boiler_temp_dc = 919; step(); OUT(2, 1, 0, 0, 0);
    in.boiler_temp_dc = 880; step(); OUT(2, 1, 0, 0, 0);
    in.boiler_temp_dc = 879; step(); OUT(1, 1, 0, 0, 0);
    power(); OUT(0, 0, 0, 0, 0);
    boot(929, 1); power(); OUT(1, 1, 0, 0, 0);

    /* 한 잔: 20 유량 x 20주기 = 40mL, 첫 주기 유량은 제외 */
    to_brew();
    run(19); OUT(3, 0, 0, 0, 1);
    for (int i = 0; i < 20; i++) { step(); OUT(3, 0, 0, 0, 0); }
    step(); OUT(3, 0, 0, 2, 0);
    in.unit_at_press = 0; run(10); in.unit_at_home = 1; step(); OUT(2, 0, 0, 0, 0);
    run(100); OUT(2, 0, 0, 0, 0);

    /* 만드는 중 전원 두 번: 끝내고 꺼짐 */
    to_brew(); power(); power(); OUT(3, 0, 0, 0, 1);
    run(60); OUT(3, 0, 0, 2, 0);
    in.unit_at_press = 0; in.unit_at_home = 1; step(); OUT(0, 0, 0, 0, 0);

    /* 물 없음: 600주기 */
    to_brew(); in.flow_dml = 0; run(599); OUT(3, 0, 0, 0, 1); step(); OUT(3, 0, 0, 0, 0);
    /* 추출 중 이탈 */
    to_brew(); in.unit_at_press = 0; step(); OUT(3, 0, 0, 0, 0);
    run(19); OUT(3, 0, 0, 0, 0); step(); OUT(3, 0, 0, 2, 0);
    /* 원위치 방향 걸림 */
    run(99); OUT(3, 0, 0, 2, 0); step(); OUT(0, 0, 0, 0, 0);
    run(50); OUT(0, 0, 0, 0, 0);

    /* 추출 중 과열 뒤 재기동: 펌프가 멈춘 주기부터 20주기 모터 정지 */
    to_brew(); in.boiler_temp_dc = 1100; step(); OUT(0, 0, 0, 0, 0);
    power(); OUT(0, 0, 0, 0, 0);
    in.boiler_temp_dc = 930; step(); OUT(0, 0, 0, 0, 0);
    power(); OUT(2, 0, 0, 0, 0);
    run(14); OUT(2, 0, 0, 0, 0); step(); OUT(2, 0, 0, 2, 0);

    /* 원위치가 아닌 채 주문 */
    boot(930, 0); power(); OUT(2, 0, 0, 2, 0); esp(); OUT(3, 0, 0, 2, 0);
    in.unit_at_home = 1; step(); OUT(3, 0, 1, 0, 0);
    /* 스위치 이상 */
    in.unit_at_press = 1; step(); OUT(0, 0, 0, 0, 0); power(); OUT(0, 0, 0, 0, 0);
    /* 두 버튼 동시 */
    boot(930, 1); power(); step(); in.btn_power = in.btn_espresso = 1; step(); OUT(0, 0, 0, 0, 0);
}

static int rnd(int n) { return rand() % n; }

static void fuzz(void)
{
    static const int temps[] = { 1, 879, 880, 881, 919, 920, 921, 929, 930, 931, 1000, 1099 };
    for (int r = 0; r < 4000; r++) {
        int wild = r % 4 == 0, stuck = rnd(8) == 0, dry = rnd(6) == 0, pos = rnd(2) * 1000;
        int speed = 10 + rnd(60);
        boot(930, 0);
        for (int i = 0; i < 1500; i++) {
            in.btn_power = rnd(o.machine_state ? 200 : 4) == 0;
            in.btn_espresso = rnd(5) == 0;
            if (rnd(20) == 0) in.boiler_temp_dc = temps[rnd(12)];
            if (rnd(wild ? 100 : 3000) == 0) in.boiler_temp_dc = rnd(2) ? 1100 + rnd(900) : -rnd(101);
            in.flow_dml = dry ? 0 : rnd(21);
            if (!stuck) pos += o.unit_motor == 1 ? speed : o.unit_motor == 2 ? -speed : 0;
            if (pos < 0) pos = 0;
            if (pos > 1000) pos = 1000;
            in.unit_at_home = pos == 0; in.unit_at_press = pos == 1000;
            if (wild && rnd(100) == 0) { in.unit_at_home = rnd(2); in.unit_at_press = rnd(2); }
            step();
        }
    }
}

int main(void)
{
    scenarios(); printf("scenarios: fails=%ld\n", fails);
    srand(1); fuzz();
    for (int i = 0; i < 2000; i++) if (used[i] && !hit[i]) { printf("조건이 한 번도 안 생김: line %d\n", i); fails++; }
    printf("checks=%ld fails=%ld\n", checks, fails);
    return fails != 0;
}

/* gcc -std=c99 -Wall -Wextra -fsanitize=address,undefined test_controller.c -o /tmp/t && /tmp/t
 * 1) 출력만 보는 시나리오 시험
 * 2) 모든 시험의 매 주기에 spec의 모든 계약과 성질 확인 (spec_checks.inc, gen_checks.py로 생성)
 * 계약이 내부 값을 말하므로 controller.c를 직접 포함한다. */
#include "controller.c"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static long fails, checks;
static ctrl_in_t in;
static ctrl_out_t o;
#define CK(c) do { checks++; if (!(c)) { if (fails++ < 20) printf("FAIL %d: %s\n", __LINE__, #c); } } while (0)

static int imin(int a, int b) { return a < b ? a : b; }

typedef struct {
    int btn_power, btn_espresso, btn_hot_water, btn_steam, boiler_temp_dc, flow_dml,
        unit_at_home, unit_at_press;
    int machine_state, heater_on, grinder_on, unit_motor, pump_on, valve_brew,
        valve_hot_water, valve_steam, service_state;
    int phase, phase_ms, water_dml, move_ms, pump_off_ms, off_pending, service_ms,
        hot_water_dml, flush_on, dry_ms, power_seen, espresso_seen, hot_water_seen, steam_seen;
} snap_t;
#include "spec_checks.inc"

static struct { const char *id; long hit; } con[200];
static int ncon;

static snap_t snap(void)
{
    snap_t v = { in.btn_power, in.btn_espresso, in.btn_hot_water, in.btn_steam, in.boiler_temp_dc,
        in.flow_dml, in.unit_at_home, in.unit_at_press,
        o.machine_state, o.heater_on, o.grinder_on, o.unit_motor, o.pump_on, o.valve_brew,
        o.valve_hot_water, o.valve_steam, o.service_state,
        (int)s.phase, s.phase_ms, s.water_dml, s.move_ms, s.pump_off_ms, s.off_pending, s.service_ms,
        s.hot_water_dml, s.flush, s.dry_ms, s.power_seen, s.espresso_seen, s.hot_water_seen, s.steam_seen };
    return v;
}

/* 한 주기 실행하고 모든 계약 확인 */
static void step(void)
{
    const snap_t p = snap();
    memset(&o, 0x5a, sizeof o);  /* 쓰지 않은 출력을 드러낸다 */
    ctrl_step(&in, &o);
    const snap_t n = snap();
    int k = 0;
#define CONTRACT(name, when, then) do { con[k].id = name; if (when) { con[k].hit++; checks++; \
        if (!(then) && fails++ < 20) printf("FAIL %s\n", name); } k++; } while (0);
    SPEC_CHECKS
    ncon = k;
}

static void run(int n) { while (n-- > 0) step(); }
static void power(void) { in.btn_power = 0; step(); in.btn_power = 1; step(); in.btn_power = 0; }
static void esp(void) { in.btn_espresso = 0; step(); in.btn_espresso = 1; step(); in.btn_espresso = 0; }
static void boot(int t, int home)
{
    ctrl_init();
    memset(&o, 0, sizeof o);
    in = (ctrl_in_t){0}; in.boiler_temp_dc = t; in.unit_at_home = home;
}
#define OUT(M, HE, G, U, PU) CK(o.machine_state == (M) && o.heater_on == (HE) && o.grinder_on == (G) && \
                                o.unit_motor == (U) && o.pump_on == (PU) && o.valve_brew == (PU) && \
                                o.service_state == 0 && !o.valve_hot_water && !o.valve_steam)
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
    in.boiler_temp_dc = 1500; power();  /* 꺼진 동안의 과열 한도는 150.0도 */ OUT(0, 0, 0, 0, 0);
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

/* 온수/스팀 상태, 히터, 온수 물길, 스팀 밸브 */
#define SVC(ST, HE, HW, VS) CK(o.machine_state == 3 && o.service_state == (ST) && o.heater_on == (HE) && \
                               o.pump_on == (HW) && o.valve_hot_water == (HW) && o.valve_steam == (VS) && \
                               !o.valve_brew && !o.grinder_on)
static void hot(void) { in.btn_hot_water = 0; step(); in.btn_hot_water = 1; step(); in.btn_hot_water = 0; }
static void steam(void) { in.btn_steam = 0; step(); in.btn_steam = 1; step(); in.btn_steam = 0; }
static void ready(void) { boot(930, 1); power(); OUT(2, 0, 0, 0, 0); }
static void to_steam_ready(void)
{
    ready(); steam(); SVC(2, 1, 0, 0);
    in.boiler_temp_dc = 1299; step(); SVC(2, 1, 0, 0);
    in.boiler_temp_dc = 1300; step(); SVC(3, 0, 0, 0);
}
static void to_cool(void) { to_steam_ready(); steam(); SVC(4, 0, 0, 1); steam(); SVC(5, 0, 1, 0); }

static void service_scenarios(void)
{
    /* 온수 200mL: 첫 주기 유량 제외, 20 x 100주기 */
    ready(); in.flow_dml = 20; hot(); SVC(1, 0, 1, 0);
    run(50); in.btn_espresso = in.btn_steam = 1; step(); in.btn_espresso = in.btn_steam = 0;
    run(48); SVC(1, 0, 1, 0); step(); OUT(2, 0, 0, 0, 0);
    hot(); SVC(1, 0, 1, 0); in.boiler_temp_dc = 879; run(100); OUT(1, 1, 0, 0, 0);
    /* 다시 누르면 멈춤, 계속 누르고 있어도 한 번 */
    ready(); in.flow_dml = 1; hot(); in.btn_hot_water = 1; run(30); SVC(1, 0, 1, 0);
    hot(); OUT(2, 0, 0, 0, 0); in.btn_hot_water = 1; run(30); OUT(2, 0, 0, 0, 0);
    /* 물 없음 50주기, 조금씩이면 1200주기 */
    ready(); hot(); run(49); SVC(1, 0, 1, 0); step(); OUT(2, 0, 0, 0, 0);
    ready(); in.flow_dml = 1; hot(); run(1199); SVC(1, 0, 1, 0); step(); OUT(2, 0, 0, 0, 0);
    /* 온수 중 과열 한도는 110.0도, 전원은 바로 끔 */
    ready(); hot(); in.boiler_temp_dc = 1099; step(); SVC(1, 0, 1, 0);
    in.boiler_temp_dc = 1100; step(); OUT(0, 0, 0, 0, 0);
    ready(); hot(); power(); OUT(0, 0, 0, 0, 0); run(30); OUT(0, 0, 0, 0, 0);
    /* 예열 중과 커피 중에는 무시하고 기억하지 않음 */
    boot(900, 1); power(); hot(); steam(); OUT(1, 1, 0, 0, 0);
    in.btn_hot_water = in.btn_steam = 1; step(); in.boiler_temp_dc = 930; run(5); OUT(2, 0, 0, 0, 0);
    to_brew(); hot(); steam(); OUT(3, 0, 0, 0, 1);

    /* 스팀 한 번: 데우기 -> 준비 -> 분출 -> 식히기 -> 준비 */
    to_steam_ready();
    in.boiler_temp_dc = 1290; step(); SVC(3, 0, 0, 0);
    in.boiler_temp_dc = 1289; step(); SVC(3, 1, 0, 0);
    in.boiler_temp_dc = 1250; step(); SVC(3, 1, 0, 0);
    steam(); SVC(4, 1, 0, 1); in.boiler_temp_dc = 1240; step(); SVC(4, 1, 0, 1);
    steam(); SVC(5, 0, 1, 0);
    in.flow_dml = 5; in.boiler_temp_dc = 951; run(4000); SVC(5, 0, 1, 0);
    esp(); hot(); SVC(5, 0, 1, 0);
    in.boiler_temp_dc = 950; step(); OUT(2, 0, 0, 0, 0); esp(); OUT(3, 0, 1, 0, 0);
    /* 누른 채로는 분출하지 않음 */
    ready(); in.btn_steam = 1; step(); in.boiler_temp_dc = 1300; run(50); SVC(3, 0, 0, 0);
    /* 취소: 95.0 / 95.1도, 130.0도가 된 주기 */
    ready(); steam(); in.boiler_temp_dc = 950; steam(); OUT(2, 0, 0, 0, 0);
    ready(); steam(); in.boiler_temp_dc = 951; steam(); SVC(5, 0, 1, 0);
    ready(); steam(); step(); in.btn_steam = 1; in.boiler_temp_dc = 1300; step(); SVC(5, 0, 1, 0);
    /* 스팀 준비 중 식어도 준비로 남고 히터만 켜짐(신고), 누르면 분출 */
    to_steam_ready(); in.boiler_temp_dc = 1249;
    for (int i = 0; i < 100; i++) { step(); SVC(3, 1, 0, 0); }
    in.boiler_temp_dc = 1299; step(); SVC(3, 1, 0, 0);
    in.boiler_temp_dc = 1300; step(); SVC(3, 0, 0, 0);
    /* 식었다 데워져도 180초는 처음 준비가 된 때부터 센다 */
    run(1697); SVC(3, 0, 0, 0); step(); SVC(5, 0, 1, 0);
    to_steam_ready(); in.boiler_temp_dc = 1249; run(5); steam(); SVC(4, 1, 0, 1);
    to_steam_ready(); step(); in.btn_steam = 1; in.boiler_temp_dc = 1249; step(); SVC(4, 1, 0, 1);
    /* 시간 한도: 준비 180초, 분출 120초, 데우기 300초 */
    to_steam_ready(); run(1799); SVC(3, 0, 0, 0); step(); SVC(5, 0, 1, 0);
    to_steam_ready(); steam(); run(1199); SVC(4, 0, 0, 1); step(); SVC(5, 0, 1, 0);
    ready(); steam(); run(2999); SVC(2, 1, 0, 0); in.boiler_temp_dc = 950; step(); OUT(0, 0, 0, 0, 0);
    ready(); steam(); run(2999); in.boiler_temp_dc = 951; step(); SVC(5, 0, 1, 0);
    /* 식히는 중 다시 데우기, 물 없음 뒤에는 무시 */
    to_cool(); steam(); SVC(2, 0, 0, 0); in.boiler_temp_dc = 1299; steam(); SVC(5, 0, 1, 0);
    steam(); SVC(2, 1, 0, 0);
    to_cool(); run(49); SVC(5, 0, 1, 0); step(); SVC(5, 0, 0, 0);
    in.flow_dml = 20; steam(); run(100); SVC(5, 0, 0, 0);
    in.boiler_temp_dc = 950; step(); OUT(2, 0, 0, 0, 0);
    /* 과열 한도 150.0도, 뜨거운 채로 켜기 */
    to_steam_ready(); in.boiler_temp_dc = 1499; step(); SVC(3, 0, 0, 0);
    in.boiler_temp_dc = 1500; step(); OUT(0, 0, 0, 0, 0); power(); OUT(0, 0, 0, 0, 0);
    in.boiler_temp_dc = 1300; power(); SVC(5, 0, 1, 0); power(); OUT(0, 0, 0, 0, 0);
    boot(951, 1); power(); SVC(5, 0, 1, 0);
    boot(950, 1); power(); OUT(2, 0, 0, 0, 0);
    /* 스팀 단계마다 전원 */
    ready(); steam(); power(); OUT(0, 0, 0, 0, 0);
    to_steam_ready(); power(); OUT(0, 0, 0, 0, 0);
    to_steam_ready(); steam(); power(); OUT(0, 0, 0, 0, 0);
    /* 유닛이 돌아오는 중에 온수, 걸리면 꺼짐 */
    boot(930, 0); in.flow_dml = 1; power(); hot(); SVC(1, 0, 1, 0); CK(o.unit_motor == 2);
    run(97); CK(o.unit_motor == 2); step(); OUT(0, 0, 0, 0, 0);
    /* 동시에 누름: 전원 > 에스프레소 > 온수 > 스팀 */
    ready(); step(); in.btn_espresso = in.btn_hot_water = in.btn_steam = 1; step(); OUT(3, 0, 1, 0, 0);
    ready(); step(); in.btn_hot_water = in.btn_steam = 1; step(); SVC(1, 0, 1, 0);
    ready(); step(); in.btn_power = in.btn_hot_water = in.btn_steam = 1; step(); OUT(0, 0, 0, 0, 0);
}

static int rnd(int n) { return rand() % n; }

static void fuzz(void)
{
    static const int temps[] = { 1, 879, 880, 919, 920, 929, 930, 949, 950, 951, 1000, 1099, 1100,
                                 1249, 1250, 1289, 1290, 1299, 1300, 1301, 1499 };
    static const int rates[] = { 5, 40, 400, 4000 };
    for (int r = 0; r < 3000; r++) {
        int wild = r % 4 == 0, stuck = rnd(8) == 0, dry = rnd(4), pos = rnd(2) * 1000;
        int speed = 10 + rnd(60), follow = rnd(3), rate = rates[rnd(4)], drop = rnd(8) == 0;
        boot(930, 0);
        for (int i = 0; i < 4000; i++) {
            int sv = o.service_state, T = in.boiler_temp_dc;
            in.btn_power = rnd(o.machine_state ? 50 * rate : 4) == 0;
            in.btn_espresso = rnd(o.machine_state == 2 ? 30 : rate) == 0;
            in.btn_hot_water = rnd(o.machine_state == 2 ? 30 : rate) == 0;
            in.btn_steam = rnd(o.machine_state == 2 ? 30 : rate) == 0;
            if (follow) {  /* 히터를 따라가는 보일러 */
                T += o.heater_on ? rnd(6) : -rnd(sv == 5 ? 8 : 2);
                if (drop && rnd(50) == 0) T -= 60;
                if (T < 800) T = 800;
            } else if (rnd(20) == 0) {
                T = temps[rnd(o.machine_state && sv < 2 ? 12 : 21)];
            }
            if (rnd(wild ? 200 : 20000) == 0) T = rnd(2) ? 1100 + rnd(900) : -rnd(101);
            in.boiler_temp_dc = T;
            in.flow_dml = dry == 0 ? 0 : dry == 1 ? rnd(40) == 0 : dry == 2 ? rnd(2) : rnd(21);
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
    scenarios(); service_scenarios(); printf("scenarios: fails=%ld\n", fails);
    srand(1); fuzz();
    for (int i = 0; i < ncon; i++) if (!con[i].hit) { printf("조건이 한 번도 안 생김: %s\n", con[i].id); fails++; }
    printf("contracts=%d checks=%ld fails=%ld\n", ncon, checks, fails);
    return fails != 0;
}

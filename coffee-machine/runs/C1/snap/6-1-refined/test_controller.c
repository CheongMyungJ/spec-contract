/* gcc -std=c99 -Wall -Wextra -fsanitize=address,undefined test_controller.c -o /tmp/t && /tmp/t
 * 동시에 나눠 돌리기: /tmp/t 0 4 & /tmp/t 1 4 & /tmp/t 2 4 & /tmp/t 3 4 & (모두 통과해야 합격)
 * 1) 출력만 보는 시나리오 시험
 * 2) 모든 시험의 매 주기에 spec의 모든 계약과 성질 확인 (spec_checks.inc, gen_checks.py로 생성)
 * 계약이 내부 값을 말하므로 controller.c를 직접 포함한다. */
#include "controller.c"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static long fails, checks;
static ctrl_in_t in, last_in;  /* last_in = 직전 주기에 넣은 입력 */
static ctrl_out_t o;
#define CK(c) do { checks++; if (!(c)) { if (fails++ < 20) printf("FAIL %d: %s\n", __LINE__, #c); } } while (0)

static int imin(int a, int b) { return a < b ? a : b; }
static int imax(int a, int b) { return a > b ? a : b; }

typedef struct {
    int btn_power, btn_espresso, btn_hot_water, btn_steam, boiler_temp_dc, flow_dml,
        unit_at_home, unit_at_press, tank_present, tank_level_ml, tray_present, tray_full,
        grounds_present, btn_americano, strength, two_cup_sw;
    int machine_state, heater_on, grinder_on, unit_motor, pump_on, valve_brew,
        valve_hot_water, valve_steam, service_state, need_water, need_tray, need_grounds, drink_type, rinse_active;
    int phase, phase_ms, water_dml, move_ms, pump_off_ms, off_pending, service_ms,
        hot_water_dml, flush_on, flush_dry, cup_ground, grounds_count, grounds_out_ms, dry_ms, power_seen, espresso_seen, hot_water_seen, steam_seen,
        americano_seen, two_cup, grind_ms, bean_ms, pour, pour_dml, pour_ms, notice_ms,
        rinse, rinse_ms, rinse_dml, coffee_made, ready_seen, idle_ms;
} snap_t;
#include "spec_checks.inc"

static struct { const char *id; long hit; } con[400];
static int ncon;

static snap_t snap(void)
{
    snap_t v = { in.btn_power, in.btn_espresso, in.btn_hot_water, in.btn_steam, in.boiler_temp_dc,
        in.flow_dml, in.unit_at_home, in.unit_at_press, in.tank_present, in.tank_level_ml,
        in.tray_present, in.tray_full, in.grounds_present, in.btn_americano, in.strength, in.two_cup_sw,
        o.machine_state, o.heater_on, o.grinder_on, o.unit_motor, o.pump_on, o.valve_brew,
        o.valve_hot_water, o.valve_steam, o.service_state, o.need_water, o.need_tray, o.need_grounds, o.drink_type, o.rinse_active,
        (int)s.phase, s.phase_ms, s.water_dml, s.move_ms, s.pump_off_ms, s.off_pending, s.service_ms,
        s.hot_water_dml, o.service_state == 5 && o.valve_hot_water, s.flush_dry, s.cup_ground,
        s.grounds_count, s.grounds_out_ms, s.dry_ms, s.power_seen, s.espresso_seen, s.hot_water_seen, s.steam_seen,
        s.americano_seen, s.two_cup, s.grind_ms, s.bean_ms, (int)s.pour, s.pour_dml, s.pour_ms, s.notice_ms,
        (int)s.rinse, s.rinse_ms, s.rinse_dml, s.coffee_made, s.ready_seen, s.idle_ms };
    return v;
}

/* 한 주기 실행하고 모든 계약 확인 */
static void step(void)
{
    const ctrl_in_t now = in;
    in = last_in;
    const snap_t p = snap();  /* 직전 주기의 입력과 값 */
    in = last_in = now;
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
    in.tank_present = in.tray_present = in.grounds_present = 1; in.tank_level_ml = 1000; in.strength = 2;
    last_in = in;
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

/* 헹구는 중의 출력 */
#define RINSE() CK(o.machine_state == 3 && o.rinse_active == 1 && o.valve_brew == 1 && o.pump_on == 1 && \
                   o.unit_motor == 0 && o.service_state == 0 && o.drink_type == 0 && !o.grinder_on && \
                   !o.valve_hot_water && !o.valve_steam)
/* 헹구기 시작한 주기에 부른다. 30.0mL를 채워 끝나는 주기까지 */
static void rinse30(void)
{
    in.flow_dml = 20;
    for (int i = 0; i < 15; i++) { RINSE(); step(); }
    CK(!o.rinse_active && !o.valve_brew && !o.pump_on);
}

static void scenarios(void)
{
    /* 처음부터 눌린 버튼 무시, 3초 눌러도 한 번 */
    boot(600, 1); in.btn_power = 1; run(5); OUT(0, 0, 0, 0, 0);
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
    in.unit_at_press = 0; in.unit_at_home = 1; step(); rinse30(); OUT(0, 0, 0, 0, 0);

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

#define NEED(W, T, G) CK(o.need_water == (W) && o.need_tray == (T) && o.need_grounds == (G))
/* 준비에서 한 잔을 끝까지 만든다 */
static void cup(void)
{
    in.unit_at_home = 1; in.unit_at_press = 0; in.flow_dml = 20;
    esp(); CK(o.grinder_on == 1); run(70); CK(o.unit_motor == 1);
    in.unit_at_home = 0; in.unit_at_press = 1; step(); CK(o.pump_on == 1);
    run(40); CK(o.unit_motor == 2); in.unit_at_press = 0; in.unit_at_home = 1;
}
/* 문제 i를 만든다 (0~3은 온수도, 4는 커피만 막음) */
static void trouble(int i)
{
    in.tank_present = i != 0; in.tank_level_ml = i == 1 ? 99 : 100;
    in.tray_present = i != 2; in.tray_full = i == 3; in.grounds_present = i != 4;
}

static void supply_scenarios(void)
{
    /* 표시: 켜져 있을 때만, 원인이 없어지면 바로 꺼짐 */
    boot(930, 1); trouble(0); step(); NEED(0, 0, 0); power(); NEED(1, 0, 0);
    trouble(1); step(); NEED(1, 0, 0); trouble(2); step(); NEED(0, 1, 0);
    trouble(3); step(); NEED(0, 1, 0); trouble(4); step(); NEED(0, 0, 0);
    trouble(9); step(); NEED(0, 0, 0);
    /* 막힘. 누른 채 원인을 없애도 시작하지 않음 */
    for (int i = 0; i < 5; i++) {
        ready(); trouble(i); esp(); OUT(2, 0, 0, 0, 0);
        in.btn_espresso = 1; step(); trouble(9); run(5); OUT(2, 0, 0, 0, 0);
        esp(); OUT(3, 0, 1, 0, 0);
        ready(); trouble(i); hot();
        if (i < 4) OUT(2, 0, 0, 0, 0); else SVC(1, 0, 1, 0);
        ready(); trouble(i); steam(); SVC(2, 1, 0, 0);
    }
    /* 막힌 에스프레소와 함께 누른 온수 */
    ready(); trouble(4); step(); in.btn_espresso = in.btn_hot_water = 1; step(); SVC(1, 0, 1, 0);
    /* 도중에 물이 줄거나 물받이가 가득 차면 끝까지 */
    to_brew(); in.tank_level_ml = 0; in.tray_full = 1; run(19); OUT(3, 0, 0, 0, 1); NEED(1, 1, 0);
    step(); OUT(3, 0, 0, 0, 0);
    ready(); in.flow_dml = 20; hot(); in.tank_level_ml = 0; in.tray_full = 1; in.grounds_present = 0;
    run(99); SVC(1, 0, 1, 0); step(); OUT(2, 0, 0, 0, 0);
    /* 99mL에서도 온수는 버튼으로 멈춘다 */
    ready(); hot(); in.tank_level_ml = 99; in.flow_dml = 5; hot(); OUT(2, 0, 0, 0, 0);
    /* 온수 중 물통이나 물받이가 빠지면 끝, 다시 끼워도 그대로 */
    for (int i = 0; i < 3; i += 2) {
        ready(); hot(); trouble(i); step(); OUT(2, 0, 0, 0, 0); trouble(9); run(5); OUT(2, 0, 0, 0, 0);
    }
    /* 분쇄 30주기 뒤 멈췄다가 40주기 더 */
    for (int i = 2; i < 5; i += 2) {
        ready(); esp(); run(29); OUT(3, 0, 1, 0, 0);
        trouble(i); step(); OUT(3, 0, 0, 0, 0); run(600); OUT(3, 0, 0, 0, 0);
        trouble(9); step(); OUT(3, 0, 1, 0, 0); run(39); OUT(3, 0, 1, 0, 0); step(); OUT(3, 0, 0, 1, 0);
        /* 이동 중 멈춤 */
        in.unit_at_home = 0; run(98); trouble(i); step(); OUT(3, 0, 0, 0, 0); run(200);
        trouble(9); run(99); OUT(3, 0, 0, 1, 0);
        /* 추출 15mL에서 멈췄다가 25mL 더. 멈춘 동안 압착 스위치가 잠깐 빠져도 됨 */
        in.unit_at_press = 1; in.flow_dml = 10; step(); run(14); OUT(3, 0, 0, 0, 1);
        trouble(i); step(); OUT(3, 0, 0, 0, 0); in.flow_dml = 0;
        in.unit_at_press = 0; run(700); in.unit_at_press = 1; OUT(3, 0, 0, 0, 0);
        in.flow_dml = 10; trouble(9); step(); OUT(3, 0, 0, 0, 1); run(24); OUT(3, 0, 0, 0, 1);
        step(); OUT(3, 0, 0, 0, 0);
        /* 압력 빼기 2초는 멈추지 않고, 복귀는 통을 끼운 뒤 */
        trouble(i); run(30); OUT(3, 0, 0, 0, 0); trouble(9); step(); OUT(3, 0, 0, 2, 0);
        in.unit_at_press = 0; step(); trouble(i); step(); OUT(3, 0, 0, 0, 0);
        power(); OUT(3, 0, 0, 0, 0);
        trouble(9); step(); OUT(3, 0, 0, 2, 0); in.unit_at_home = 1; step(); rinse30(); OUT(0, 0, 0, 0, 0);
        CK(s.grounds_count == 1);
    }
    /* 물통이 빠지면 취소: 원위치 대기(세지 않음), 분쇄, 이동, 추출 */
    boot(930, 0); power(); esp(); trouble(0); step(); OUT(3, 0, 0, 2, 0);
    in.unit_at_home = 1; step(); OUT(2, 0, 0, 0, 0); CK(s.grounds_count == 0);
    ready(); esp(); run(29); trouble(0); step(); OUT(3, 0, 0, 0, 0); trouble(9); step();
    OUT(2, 0, 0, 0, 0); CK(s.grounds_count == 1);
    ready(); esp(); run(70); in.unit_at_home = 0; run(5); trouble(0); step(); OUT(3, 0, 0, 2, 0);
    in.grounds_present = 0; step(); OUT(3, 0, 0, 0, 0); in.grounds_present = 1; step(); OUT(3, 0, 0, 2, 0);
    to_brew(); run(5); trouble(0); step(); OUT(3, 0, 0, 0, 0); run(9); trouble(9); run(10);
    OUT(3, 0, 0, 0, 0); step(); OUT(3, 0, 0, 2, 0);
    /* 식히는 물: 문제마다 멈추고 없어지면 다시 */
    for (int i = 0; i < 4; i++) {
        to_cool(); in.flow_dml = 5; step(); trouble(i); step(); SVC(5, 0, 0, 0); in.flow_dml = 0; run(100);
        trouble(9); step(); SVC(5, 0, 1, 0); trouble(i); step(); steam(); SVC(2, 0, 0, 0);
        in.boiler_temp_dc = 1200; steam(); SVC(5, 0, 0, 0); in.boiler_temp_dc = 950; step(); OUT(2, 0, 0, 0, 0);
    }
    /* 물 없음으로 멈춘 물은 물통을 뺐다 끼워도 이번에는 다시 흘리지 않음 */
    to_cool(); run(50); SVC(5, 0, 0, 0); trouble(0); run(5); trouble(9); run(5); SVC(5, 0, 0, 0);

    /* 10잔 표시와 막힘, 비우기 */
    ready();
    for (int i = 0; i < 10; i++) { cup(); NEED(0, 0, 0); step(); OUT(2, 0, 0, 0, 0); NEED(0, 0, i == 9); }
    esp(); OUT(2, 0, 0, 0, 0); hot(); SVC(1, 0, 1, 0); hot(); OUT(2, 0, 0, 0, 0);
    in.grounds_present = 0; run(49); in.grounds_present = 1; step(); NEED(0, 0, 1);
    in.grounds_present = 0; run(30); in.grounds_present = 1; step(); in.grounds_present = 0; run(30);
    in.grounds_present = 1; step(); NEED(0, 0, 1);
    in.grounds_present = 0; run(50); NEED(0, 0, 1);
    in.grounds_present = 1; in.btn_espresso = 1; step(); OUT(3, 0, 1, 0, 0); NEED(0, 0, 0);
    /* 꺼진 동안: 표시는 꺼지고 잔 수는 남으며, 비우면 0 */
    ready(); s.grounds_count = 9; cup(); step(); NEED(0, 0, 1); power(); NEED(0, 0, 1); rinse30(); NEED(0, 0, 0);
    in.grounds_present = 0; run(49); in.grounds_present = 1; run(5); power(); NEED(0, 0, 1); power();
    in.grounds_present = 0; run(50); in.grounds_present = 1; step(); power(); NEED(0, 0, 0);
    CK(s.grounds_count == 0);
    /* 비운 통을 끼운 주기에 잔이 끝나면 1잔 */
    ready(); s.grounds_count = 7; cup(); in.unit_at_home = 0; in.grounds_present = 0; run(50);
    in.grounds_present = in.unit_at_home = 1; step(); OUT(2, 0, 0, 0, 0); CK(s.grounds_count == 1);
    /* 만드는 중에 비우면 그 잔이 1잔, 고장으로 끊긴 잔도 셈 */
    ready(); s.grounds_count = 7; esp(); in.grounds_present = 0; run(60); in.grounds_present = 1; step();
    CK(s.grounds_count == 0); in.boiler_temp_dc = 1100; step(); OUT(0, 0, 0, 0, 0); CK(s.grounds_count == 1);
}

static void amer(void) { in.btn_americano = 0; step(); in.btn_americano = 1; step(); in.btn_americano = 0; }
/* 커피 단계의 출력. HW = 아메리카노 온수 */
#define CUP(D, G, U, BR, HW) CK(o.machine_state == 3 && o.service_state == 0 && o.drink_type == (D) && \
    o.grinder_on == (G) && o.unit_motor == (U) && o.valve_brew == (BR) && o.valve_hot_water == (HW) && \
    o.pump_on == ((BR) || (HW)) && !o.valve_steam)
/* 그라인더가 n주기 돌고 다음 주기에 압착으로 넘어가는지 (첫 주기는 이미 실행됨) */
static void grind(int d, int n)
{
    for (int i = 0; i < n; i++) { CUP(d, 1, 0, 0, 0); step(); }
    CUP(d, 0, 1, 0, 0);
}
/* 압착 이동부터 물 n주기(주기당 2.0mL)를 내리고 복귀 첫 주기까지 */
static void brew(int d, int n)
{
    in.unit_at_home = 0; run(5); in.unit_at_press = 1; in.flow_dml = 20; step();
    for (int i = 0; i < n; i++) { CUP(d, 0, 0, 1, 0); step(); }
    for (int i = 0; i < 20; i++) { CUP(d, 0, 0, 0, 0); step(); }
    in.unit_at_press = 0;
}
/* 아메리카노 온수가 막 나오기 시작한 주기까지 */
static void to_pour(int two)
{
    ready(); in.two_cup_sw = two; amer(); grind(2, two ? 100 : 70);
    brew(2, two ? 40 : 20); CUP(2, 0, 2, 0, 1);
}

static void drink_scenarios(void)
{
    static const int ms[5] = { 70, 50, 70, 90, 70 };
    /* 농도와 잔 수, 에스프레소와 아메리카노 */
    for (int d = 1; d <= 2; d++) for (int k = 0; k < 5; k++) for (int two = 0; two < 2; two++) {
        ready(); in.strength = k; in.two_cup_sw = two;
        if (d == 1) esp(); else amer();
        in.strength = 4 - k; in.two_cup_sw = !two;  /* 분쇄를 시작한 뒤에는 영향 없음 */
        grind(d, two ? 100 : ms[k]);
        brew(d, two ? 40 : 20); CUP(d, 0, 2, 0, d == 2);
        in.unit_at_home = 1; step();
        if (d == 2) {
            for (int i = 1; i < (two ? 120 : 60); i++) { CUP(2, 0, 0, 0, 1); step(); }
        }
        OUT(2, 0, 0, 0, 0); CK(o.drink_type == 0 && s.grounds_count == 1 + two);
    }
    /* 원위치를 기다리는 동안: 농도는 분쇄 시작 때, 잔 수는 버튼 누른 때 */
    boot(930, 0); power(); in.strength = 1; esp(); CUP(1, 0, 2, 0, 0);
    in.strength = 3; in.two_cup_sw = 1; run(3); in.unit_at_home = 1; step(); grind(1, 90);
    /* 온수가 먼저 끝나면 유닛을 기다림 */
    to_pour(0); run(59); CUP(2, 0, 2, 0, 1); step(); CUP(2, 0, 2, 0, 0);
    in.unit_at_home = 1; step(); OUT(2, 0, 0, 0, 0);
    /* 온수 50mL에서 물받이나 찌꺼기통을 뺐다 끼우면 남은 70mL */
    for (int i = 2; i < 5; i += 2) {
        to_pour(0); in.unit_at_home = 1; run(24); CUP(2, 0, 0, 0, 1);
        trouble(i); step(); CUP(2, 0, 0, 0, 0); run(700); CUP(2, 0, 0, 0, 0);
        trouble(9); step(); CUP(2, 0, 0, 0, 1); run(34); CUP(2, 0, 0, 0, 1); step(); OUT(2, 0, 0, 0, 0);
    }
    /* 물통이 빠지면 온수까지 취소: 온수 중, 압력 빼는 중 */
    to_pour(1); run(25); in.tank_present = 0; step(); CUP(0, 0, 2, 0, 0);
    in.tank_present = 1; run(20); CUP(0, 0, 2, 0, 0); in.unit_at_home = 1; step(); OUT(2, 0, 0, 0, 0);
    CK(s.grounds_count == 2);
    ready(); amer(); grind(2, 70); in.unit_at_home = 0; in.unit_at_press = 1; in.flow_dml = 20; step();
    run(20); CUP(2, 0, 0, 0, 0); in.tank_present = 0; step(); CUP(0, 0, 0, 0, 0);
    in.tank_present = 1; run(19); CUP(0, 0, 2, 0, 0);
    /* 온수 중 버튼은 무시, 전원은 다 내보낸 뒤 */
    to_pour(0); in.unit_at_home = 1; hot(); steam(); esp(); amer(); CUP(2, 0, 0, 0, 1);
    power(); run(49); CUP(2, 0, 0, 0, 1); step(); rinse30(); OUT(0, 0, 0, 0, 0); CK(o.drink_type == 0);
    /* 물받이 가득 참, 물 부족은 끝까지 */
    to_pour(1); in.unit_at_home = 1; in.tray_full = 1; in.tank_level_ml = 0; run(119); CUP(2, 0, 0, 0, 1);
    NEED(1, 1, 0); step(); OUT(2, 0, 0, 0, 0);
    /* 온수의 물 없음과 시간 한도 */
    for (int two = 0; two < 2; two++) {
        to_pour(two); in.unit_at_home = 1; in.flow_dml = 0; run(49); CUP(2, 0, 0, 0, 1); step(); OUT(2, 0, 0, 0, 0);
        to_pour(two); in.unit_at_home = 1; in.flow_dml = 1;
        run(two ? 2399 : 1199); CK(o.valve_hot_water); step(); CK(!o.valve_hot_water && o.machine_state == 2);
        /* 추출 한도에 걸리면 온수 없이 끝 */
        ready(); in.two_cup_sw = two; amer(); run(two ? 100 : 70);
        in.unit_at_home = 0; in.unit_at_press = 1; step(); run(two ? 1199 : 599); CUP(2, 0, 0, 1, 0);
        step(); CUP(2, 0, 0, 0, 0); in.flow_dml = 20; run(20); CUP(2, 0, 2, 0, 0);
    }
    /* 필요한 물과 5초 표시 */
    for (int two = 0; two < 2; two++) {
        ready(); in.two_cup_sw = two; in.tank_level_ml = two ? 319 : 159; amer();
        for (int i = 0; i < 50; i++) { OUT(2, 0, 0, 0, 0); NEED(1, 0, 0); if (i == 9) in.tank_level_ml = 1000; step(); }
        NEED(0, 0, 0);
        in.tank_level_ml = two ? 320 : 160; amer(); CUP(2, 1, 0, 0, 0); NEED(0, 0, 0);
    }
    ready(); in.tank_level_ml = 100; amer(); esp(); CUP(1, 1, 0, 0, 0); NEED(1, 0, 0);
    run(47); NEED(1, 0, 0); step(); NEED(0, 0, 0);
    ready(); in.tank_level_ml = 100; amer(); hot(); SVC(1, 0, 1, 0); NEED(1, 0, 0);
    ready(); in.tank_level_ml = 100; amer(); power(); NEED(0, 0, 0); power(); NEED(0, 0, 0);
    /* 막힘, 누르고 있던 버튼, 동시에 누름 */
    for (int i = 0; i < 5; i++) {
        ready(); trouble(i); if (i != 1) in.tank_level_ml = 1000; amer(); OUT(2, 0, 0, 0, 0);
        in.btn_americano = 1; trouble(9); in.tank_level_ml = 1000; run(5); OUT(2, 0, 0, 0, 0);
    }
    boot(900, 1); power(); amer(); in.btn_americano = 1; step(); in.boiler_temp_dc = 930; run(5); OUT(2, 0, 0, 0, 0);
    ready(); step(); in.btn_espresso = in.btn_americano = 1; step(); CUP(1, 1, 0, 0, 0);
    ready(); step(); in.btn_americano = in.btn_hot_water = in.btn_steam = 1; step(); CUP(2, 1, 0, 0, 0);
    ready(); step(); in.btn_power = in.btn_americano = 1; step(); OUT(0, 0, 0, 0, 0);
    /* 9잔에서 2잔 */
    ready(); s.grounds_count = 9; in.two_cup_sw = 1; esp(); grind(1, 100); brew(1, 40); NEED(0, 0, 0);
    in.unit_at_home = 1; step(); OUT(2, 0, 0, 0, 0); NEED(0, 0, 1);
    /* 남은 원두: 8초 갈다 취소 -> 2잔은 2초만, 1단은 갈지 않음 */
    for (int two = 0; two < 2; two++) {
        ready(); in.strength = 3; esp(); run(79); in.tank_present = 0; step(); in.tank_present = 1; step();
        OUT(2, 0, 0, 0, 0); in.two_cup_sw = two; in.strength = 1; esp();
        if (two) { grind(1, 20); } else { CUP(1, 0, 0, 0, 0); step(); CUP(1, 0, 1, 0, 0); }
    }
    /* 고장으로 끊긴 분쇄 30주기 -> 40주기 */
    ready(); esp(); run(29); in.boiler_temp_dc = 1100; step(); OUT(0, 0, 0, 0, 0); CK(o.drink_type == 0);
    in.boiler_temp_dc = 930; power(); esp(); grind(1, 40);
    /* 압착 이동 중 취소되면 원두가 떨어져 처음부터 */
    in.unit_at_home = 0; step(); in.tank_present = 0; step(); in.tank_present = 1; in.unit_at_home = 1; step();
    esp(); grind(1, 70);
}

/* 식은 채 켜서 예열이 끝난 주기까지 */
static void cold(int t) { boot(t, 1); power(); OUT(1, 1, 0, 0, 0); in.boiler_temp_dc = 930; }
/* 커피 한 잔을 뽑고 준비로 */
static void made(void) { ready(); cup(); step(); OUT(2, 0, 0, 0, 0); }
#define WAITING(M) CK(o.machine_state == (M) && !o.rinse_active && !o.pump_on && !o.valve_brew && \
                      !o.service_state && !o.valve_hot_water)

static void rinse_scenarios(void)
{
    /* 켤 때: 59.9도이면 예열 뒤 헹굼, 60.0도이면 없음. 식었다 데워져도 한 번만 */
    cold(599); step(); rinse30(); OUT(2, 0, 0, 0, 0);
    in.boiler_temp_dc = 879; step(); in.boiler_temp_dc = 930; step(); OUT(2, 0, 0, 0, 0);
    esp(); OUT(3, 0, 1, 0, 0);
    cold(600); step(); OUT(2, 0, 0, 0, 0);
    cold(250); in.boiler_temp_dc = 929; step(); WAITING(1); in.boiler_temp_dc = 930; step(); RINSE();
    in.boiler_temp_dc = 879; in.flow_dml = 20; run(14); RINSE(); step(); WAITING(1);
    /* 헹굴 수 없으면 예열 중으로 끝없이 기다리다가 저절로 헹굼 */
    for (int i = 0; i < 4; i++) {
        cold(250); trouble(i); step(); WAITING(1); NEED(i < 2, i >= 2, 0);
        esp(); hot(); steam(); amer(); WAITING(1); run(20000); WAITING(1);
        trouble(9); step(); rinse30(); OUT(2, 0, 0, 0, 0);
        cold(250); trouble(i); step(); power(); OUT(0, 0, 0, 0, 0);
    }
    cold(250); trouble(4); step(); rinse30();  /* 찌꺼기통은 관계없음 */
    boot(250, 1); power(); in.unit_at_home = 0; in.boiler_temp_dc = 930; step(); WAITING(1); CK(o.unit_motor == 2);
    in.unit_at_home = 1; step(); RINSE();
    /* 기다리다 88.0도 밑으로 식으면 다시 93.0도까지 데운 뒤 */
    cold(250); trouble(0); step(); in.boiler_temp_dc = 880; trouble(9); step(); RINSE();
    cold(250); trouble(0); step(); in.boiler_temp_dc = 879; trouble(9); step(); WAITING(1);
    in.boiler_temp_dc = 929; step(); WAITING(1); in.boiler_temp_dc = 930; step(); RINSE();
    /* 켤 때 헹구는 중: 전원은 바로 끔, 나머지 버튼과 물 부족, 만수, 찌꺼기통은 무관 */
    cold(250); step(); power(); OUT(0, 0, 0, 0, 0);
    cold(250); step(); in.flow_dml = 1; esp(); amer(); hot(); steam(); in.tank_level_ml = 0; in.tray_full = 1;
    in.grounds_present = 0; run(5); RINSE();
    /* 물통, 물받이, 유닛 이탈이면 끝. 다시 돼도 잇지 않음 */
    for (int i = 0; i < 6; i += 2) {
        for (int off = 0; off < 2; off++) {
            if (off) { made(); power(); } else { cold(250); step(); }
            in.flow_dml = 5; run(5); RINSE();
            if (i < 4) trouble(i); else in.unit_at_home = 0;
            step(); WAITING(off ? 0 : 2); trouble(9); in.unit_at_home = 1; run(30); WAITING(off ? 0 : 2);
        }
    }
    /* 물 없음 50주기, 조금씩이면 600주기, 고장이면 바로 끔 */
    cold(250); step(); run(49); RINSE(); step(); OUT(2, 0, 0, 0, 0);
    made(); power(); in.flow_dml = 0; run(49); RINSE(); step(); OUT(0, 0, 0, 0, 0);
    cold(250); step(); run(1); for (int i = 0; i < 598; i++) { in.flow_dml = i % 5 == 0; step(); } RINSE();
    step(); OUT(2, 0, 0, 0, 0);
    cold(250); step(); in.boiler_temp_dc = 1100; step(); OUT(0, 0, 0, 0, 0);

    /* 끌 때: 전원을 계속 누르거나 다시 눌러도 끝까지. 식은 예열 중에도 바로 */
    made(); power(); in.btn_power = 1; step(); power(); in.flow_dml = 20; run(11); RINSE(); step(); OUT(0, 0, 0, 0, 0);
    made(); in.boiler_temp_dc = 870; step(); OUT(1, 1, 0, 0, 0); power(); rinse30(); OUT(0, 0, 0, 0, 0);
    /* 껐다 켜면 처음부터: 커피가 없으면 헹구지 않음 */
    in.boiler_temp_dc = 930; power(); OUT(2, 0, 0, 0, 0); power(); OUT(0, 0, 0, 0, 0);
    ready(); in.flow_dml = 20; hot(); run(100); OUT(2, 0, 0, 0, 0); power(); OUT(0, 0, 0, 0, 0);
    /* 추출 중 취소도 뽑은 것, 분쇄 중 취소는 아님 */
    to_brew(); trouble(0); step(); trouble(9); run(20); in.unit_at_press = 0; in.unit_at_home = 1; step();
    OUT(2, 0, 0, 0, 0); power(); RINSE();
    ready(); esp(); power(); in.tank_present = 0; run(2); OUT(0, 0, 0, 0, 0);
    /* 원두가 남아 있으면 끌 때도 켤 때도 헹구지 않음 */
    made(); esp(); run(9); trouble(0); run(2); trouble(9); step(); OUT(2, 0, 0, 0, 0); power(); OUT(0, 0, 0, 0, 0);
    in.boiler_temp_dc = 250; power(); in.boiler_temp_dc = 930; step(); OUT(2, 0, 0, 0, 0);
    /* 60초 기다림: 600주기 뒤 꺼짐. 그 주기에 풀리면 헹굼. 다시 누르면 바로 꺼짐 */
    for (int i = 0; i < 4; i++) {
        made(); trouble(i); power(); run(599); WAITING(3); NEED(i < 2, i >= 2, 0); step(); OUT(0, 0, 0, 0, 0);
        made(); trouble(i); power(); run(599); trouble(9); step(); rinse30(); OUT(0, 0, 0, 0, 0);
        made(); trouble(i); power(); in.btn_power = 1; run(9); WAITING(3); power(); OUT(0, 0, 0, 0, 0);
    }
    made(); in.unit_at_home = 0; power(); WAITING(3); CK(o.unit_motor == 2); in.unit_at_home = 1; step(); RINSE();
    /* 온수 중에는 바로 멈추고 헹굼, 스팀 중에는 95.0도까지 식힌 뒤 헹굼 */
    made(); hot(); power(); rinse30(); OUT(0, 0, 0, 0, 0);
    for (int again = 0; again < 2; again++) {
        made(); in.flow_dml = 5; steam(); in.boiler_temp_dc = 1300; step(); steam(); SVC(4, 0, 0, 1);
        power(); SVC(5, 0, 1, 0); in.btn_power = 1; step(); in.btn_power = 0; steam(); hot(); esp(); SVC(5, 0, 1, 0);
        in.boiler_temp_dc = 951; run(700); SVC(5, 0, 1, 0);
        if (again) { power(); OUT(0, 0, 0, 0, 0); continue; }
        in.boiler_temp_dc = 950; step(); rinse30(); OUT(0, 0, 0, 0, 0);
    }
    /* 보통 식히는 중에 꺼도 같고, 식은 뒤 물통이 없으면 그때부터 60초 */
    made(); steam(); in.boiler_temp_dc = 1300; step(); steam(); steam(); SVC(5, 0, 1, 0); trouble(0);
    power(); SVC(5, 0, 0, 0); run(800); SVC(5, 0, 0, 0); in.boiler_temp_dc = 950; run(600); WAITING(3);
    step(); OUT(0, 0, 0, 0, 0);

    /* 30분: 준비가 된 주기부터 18000주기 켜져 있음. 막힌 버튼, 통, 다이얼은 무관 */
    ready(); run(9000); trouble(0); esp(); hot(); in.strength = 3; in.two_cup_sw = 1; trouble(9);
    run(17999 - 9004); OUT(2, 0, 0, 0, 0); step(); OUT(0, 0, 0, 0, 0);
    /* 그 주기의 주문은 따르고, 막힌 주문이면 꺼짐 */
    ready(); run(17999); in.btn_espresso = 1; step(); OUT(3, 0, 1, 0, 0);
    ready(); run(17999); in.btn_steam = 1; step(); SVC(2, 1, 0, 0);
    ready(); run(17999); in.tank_level_ml = 100; in.btn_americano = 1; step(); OUT(0, 0, 0, 0, 0); NEED(0, 0, 0);
    /* 커피가 끝난 주기부터 세고 헹군 뒤 꺼짐. 식은 예열 중도 이어서 */
    made(); in.boiler_temp_dc = 870; run(17999); OUT(1, 1, 0, 0, 0); step(); rinse30(); OUT(0, 0, 0, 0, 0);
    /* 온수와 식히기가 끝난 주기부터 */
    ready(); run(9000); in.flow_dml = 20; hot(); run(100); OUT(2, 0, 0, 0, 0); run(17999); OUT(2, 0, 0, 0, 0);
    step(); OUT(0, 0, 0, 0, 0);
    to_cool(); in.flow_dml = 5; run(2000); in.boiler_temp_dc = 950; step(); run(17999); OUT(2, 0, 0, 0, 0);
    step(); OUT(0, 0, 0, 0, 0);
    /* 처음 예열과 멈춘 커피는 세지 않음 */
    boot(700, 1); power(); run(20000); OUT(1, 1, 0, 0, 0); in.boiler_temp_dc = 930; step(); run(17999);
    OUT(2, 0, 0, 0, 0); step(); OUT(0, 0, 0, 0, 0);
    ready(); esp(); trouble(4); run(20000); OUT(3, 0, 0, 0, 0); trouble(9); step(); OUT(3, 0, 1, 0, 0);
}

static int rnd(int n) { return rand() % n; }

static long moves[7][7], idle_off;
/* 회차마다 시드가 정해져 있어 parts로 나눠 돌려도 전체와 같은 시험이다 */
static void fuzz(int part, int parts)
{
    static const int temps[] = { 1, 879, 880, 919, 920, 929, 930, 949, 950, 951, 1000, 1099, 1100,
                                 1249, 1250, 1289, 1290, 1299, 1300, 1301, 1499 };
    static const int rates[] = { 5, 40, 400, 4000 };
    for (int r = part; r < 3000; r += parts) {
        srand((unsigned)r + 1);
        int wild = r % 4 == 0, stuck = rnd(8) == 0, dry = rnd(4), pos = rnd(2) * 1000;
        int speed = 10 + rnd(60), follow = rnd(3), rate = rates[rnd(4)], drop = rnd(8) == 0;
        int bad = r % 3;  /* 0 = 통 문제 없음, 2 = 자주 */
        int warm = 0;  /* 식은 채 켜서 데우는 중 */
        boot(930, 0);
        s.grounds_count = rnd(11);
        for (int i = 0; i < 4000; i++) {
            int sv = o.service_state, T = in.boiler_temp_dc;
            in.btn_power = rnd(!o.machine_state ? 4 : s.rinse > RN_START_WAIT ? 200 : s.coffee_made && r % 2 ? 300 : 50 * rate) == 0;
            in.btn_espresso = rnd(o.machine_state == 2 ? 30 : rate) == 0;
            in.btn_americano = rnd(o.machine_state == 2 ? 30 : rate) == 0;
            if (rnd(100) == 0) in.strength = rnd(5);
            if (rnd(100) == 0) in.two_cup_sw = rnd(2);
            in.btn_hot_water = rnd(o.machine_state == 2 ? 30 : rate) == 0;
            in.btn_steam = rnd(o.machine_state == 2 ? 30 : rate) == 0;
            if (follow) {  /* 히터를 따라가는 보일러 */
                T += o.heater_on ? rnd(6) : -rnd(sv == 5 ? 8 : 2);
                if (drop && rnd(50) == 0) T -= 60;
                if (T < 800 && !warm) T = 800;
                if (T < 930 && warm) { T += 5; warm = T < 930; }
            } else if (rnd(20) == 0) {
                T = temps[rnd(o.machine_state && sv < 2 ? 12 : 21)];
            }
            if (rnd(wild ? 200 : 20000) == 0) T = rnd(2) ? 1100 + rnd(900) : -rnd(101);
            if (!o.machine_state && follow && rnd(3) == 0) { T = 590 + rnd(20); warm = 1; }
            in.boiler_temp_dc = T;
            /* 30분을 다 돌리지 않고 끝 무렵으로 건너뛴다 */
            if (s.idle_ms > 0 && s.idle_ms < 1700000 && rnd(500) == 0) s.idle_ms = 1799000;
            in.flow_dml = dry == 0 ? 0 : dry == 1 ? rnd(40) == 0 : dry == 2 ? rnd(2) : rnd(21);
            if (!stuck) pos += o.unit_motor == 1 ? speed : o.unit_motor == 2 ? -speed : 0;
            if (pos < 0) pos = 0;
            if (pos > 1000) pos = 1000;
            in.unit_at_home = pos == 0; in.unit_at_press = pos == 1000;
            if (wild && rnd(100) == 0) { in.unit_at_home = rnd(2); in.unit_at_press = rnd(2); }
            if (bad && rnd(bad == 2 ? 60 : 600) == 0) {
                switch (rnd(5)) {
                case 0: in.tank_present = rnd(2); break;
                case 1: { static const int lv[] = { 98, 99, 100, 101, 159, 160, 319, 320 }; in.tank_level_ml = lv[rnd(8)]; } break;
                case 2: in.tray_present = rnd(2); break;
                case 3: in.tray_full = rnd(2); break;
                default: in.grounds_present = rnd(2); break;
                }
            }
            if (bad && rnd(200) == 0) {
                in.tank_present = in.tray_present = in.grounds_present = 1;
                in.tray_full = 0; in.tank_level_ml = rnd(2) ? 100 : 1000;
            }
            const int before = (int)s.rinse, idle = s.idle_ms;
            step();
            moves[before][s.rinse]++;
            idle_off += idle == 1799900 && s.idle_ms == 0 && !in.btn_power;
        }
    }
}

int main(int argc, char **argv)
{
    const int parts = argc > 2 ? atoi(argv[2]) : 1, part = argc > 2 ? atoi(argv[1]) : 0;
    if (parts < 1 || part < 0 || part >= parts) return 2;
    scenarios(); service_scenarios(); supply_scenarios(); drink_scenarios(); rinse_scenarios(); printf("scenarios: fails=%ld\n", fails);
    fuzz(part, parts);
    for (int i = 0; i < ncon; i++) if (!con[i].hit) { printf("조건이 한 번도 안 생김: %s\n", con[i].id); fails++; }
    for (int i = 0; i < 7; i++) { printf("rinse %d ->", i); for (int k = 0; k < 7; k++) printf(" %ld", moves[i][k]); puts(""); }
    CK(idle_off > 0);
    printf("contracts=%d checks=%ld fails=%ld\n", ncon, checks, fails);
    return fails != 0;
}

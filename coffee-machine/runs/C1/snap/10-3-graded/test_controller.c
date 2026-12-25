/* 시험. 빌드와 실행:
   python3 gen_checks.py > spec_checks.inc && cc -std=c99 -Wall -Wextra -O1 test_controller.c -o test_controller && ./test_controller [시드]
   매 주기의 출력과 내부 값을 spec/의 모든 계약과 성질에 대조한다. */
#include <stdio.h>
#include <string.h>
#include "controller.c"

#define IN_FIELDS(X) X(btn_power) X(btn_espresso) X(boiler_temp_dc) X(flow_dml) X(unit_at_home) \
    X(unit_at_press) X(btn_hot_water) X(btn_steam) X(tank_present) X(tank_level_ml) X(tray_present) \
    X(tray_full) X(grounds_present) X(btn_americano) X(strength) X(two_cup_sw) X(btn_ack) \
    X(btn_latte) X(btn_milk_clean) X(milk_present) X(power_save_sw) X(btn_descale) X(btn_cancel)
#define OUT_FIELDS(X) X(machine_state) X(heater_on) X(grinder_on) X(unit_motor) X(pump_on) X(valve_brew) \
    X(valve_hot_water) X(valve_steam) X(service_state) X(need_water) X(need_tray) X(need_grounds) \
    X(drink_type) X(rinse_active) X(fault_code) X(valve_milk) X(milk_state) X(need_milk_clean) X(latte_active) X(load_w) \
    X(need_descale) X(descale_state) X(queue_count)
#define S_FIELDS(X) X(ack_seen) X(americano_seen) X(bean_ms) X(coffee_made) X(cup_ground) X(dry_ms) \
    X(espresso_seen) X(grind_ms) X(grounds_count) X(grounds_out_ms) X(hot_water_dml) X(hot_water_seen) \
    X(idle_ms) X(move_ms) X(notice_ms) X(off_pending) X(phase) X(phase_ms) X(pour) X(pour_dml) X(pour_ms) \
    X(power_seen) X(pump_off_ms) X(ready_seen) X(return_wait) X(rinse) X(rinse_dml) X(rinse_ms) \
    X(rinse_owed) X(service_ms) X(steam_seen) X(two_cup) X(unit_back) X(unit_goal) X(unit_hold) \
    X(unit_paused) X(unit_tries) X(water_dml) X(latte_seen) X(milk_clean_seen) X(milk) X(milk_ms) \
    X(milk_count) X(milk_halt_ms) X(milk_line) X(milk_dirty_ms) X(wash_wait) X(idle_cool) \
    X(heater_off_ms) X(heat_want) X(descale) X(descale_ms) X(descale_dml) X(descale_count) \
    X(descale_swap) X(descale_rinse) X(descale_hold_ms) X(descale_total_dml) X(descale_seen) \
    X(queue_ms) X(queue_wait_ms) X(bin_ok_ms) X(cup_strength) X(cancel_seen)
#define DECL(f) int32_t f;
typedef struct { IN_FIELDS(DECL) OUT_FIELDS(DECL) S_FIELDS(DECL) int32_t flush_on, descale_pump,
    queue1, queue2, queue1_two, queue2_two, queue1_strength, queue2_strength; } snap_t;

static int imin(int a, int b) { return a < b ? a : b; }
static int imax(int a, int b) { return a > b ? a : b; }
#include "spec_checks.inc"

static ctrl_in_t in;
static ctrl_out_t out;
static snap_t p, n;
static long ticks, fails;
static int first_id;
static long hits[700];
static const char *names[700];

static void contract(int k, const char *id, int when, int then)
{
    names[k] = id;
    hits[k] += when != 0;
    if (when && !then && fails++ < 20) {
        printf("위반 %s tick=%ld st %d->%d sv %d->%d ph %d->%d rn %d->%d fc %d->%d T=%d\n", id, ticks,
               p.machine_state, n.machine_state, p.service_state, n.service_state, p.phase, n.phase,
               p.rinse, n.rinse, p.fault_code, n.fault_code, n.boiler_temp_dc);
    }
}
#define CONTRACT(id, w, t) contract(__COUNTER__ - first_id, id, w, t);

static void snap(void)
{
#define CI(f) n.f = in.f;
#define CO(f) n.f = out.f;
#define CS(f) n.f = (int32_t)s.f;
    IN_FIELDS(CI) OUT_FIELDS(CO) S_FIELDS(CS)
    n.flush_on = out.service_state == 5 && out.valve_hot_water;
    n.descale_pump = s.descale != DS_NONE && out.valve_hot_water;
    n.queue1 = (int32_t)s.queue[0].kind; n.queue2 = (int32_t)s.queue[1].kind;
    n.queue1_two = s.queue[0].two_cup; n.queue2_two = s.queue[1].two_cup;
    n.queue1_strength = s.queue[0].strength; n.queue2_strength = s.queue[1].strength;
}

static void step(void)
{
    enum { BASE = __COUNTER__ + 1 };
    first_id = BASE;
    p = n;
    memset(&out, 0x55, sizeof out);
    ctrl_step(&in, &out);
    snap();
    ticks++;
    SPEC_CHECKS
}

static void boot(void)
{
    memset(&in, 0, sizeof in);
    memset(&out, 0, sizeof out);
    in.boiler_temp_dc = 940; in.unit_at_home = 1; in.tank_present = 1; in.tank_level_ml = 1500;
    in.tray_present = 1; in.grounds_present = 1; in.strength = 2;
    in.milk_present = 1;
    memset(&s, 0x55, sizeof s);
    ctrl_init();
    snap();
}

#define EXPECT(c) do { if (!(c)) { fails++; printf("실패 %d행: %s (st=%d sv=%d fc=%d m=%d)\n", __LINE__, #c, \
    out.machine_state, out.service_state, out.fault_code, out.unit_motor); } } while (0)
static void run(int k) { while (k-- > 0) step(); }
#define PRESS(b) do { in.b = 0; step(); in.b = 1; step(); in.b = 0; } while (0)
static void on(void) { boot(); PRESS(btn_power); EXPECT(out.machine_state == 2); }
static void all_off(void)
{
    EXPECT(!out.heater_on && !out.grinder_on && !out.unit_motor && !out.pump_on && !out.valve_brew &&
           !out.valve_hot_water && !out.valve_steam && !out.valve_milk);
}
/* 압착 위치로 가는 첫 주기까지 */
static void to_press(void)
{
    PRESS(btn_espresso); EXPECT(out.grinder_on);
    run(69); EXPECT(out.grinder_on);
    step(); EXPECT(!out.grinder_on && out.unit_motor == 1);
    in.unit_at_home = 0;
}
static void to_brew(void) { to_press(); run(5); in.unit_at_press = 1; step(); EXPECT(out.valve_brew); }

static void jam_from_here(int goal)   /* 목표 방향으로 첫 주기를 이미 돌았음 */
{
    int i;
    for (i = 2; i <= 260; i++) {
        int back = (i > 80 && i <= 90) || (i > 170 && i <= 180);
        step();
        EXPECT(out.unit_motor == (back ? 3 - goal : goal) && out.fault_code == 0);
    }
    step();
    EXPECT(out.fault_code == 4 && out.unit_motor == 0 && out.drink_type == 0);
}

static void scenarios(void)
{
    static const int temps[][2] = {{0, 1}, {1, 0}, {1450, 0}, {1451, 2}, {1600, 2}, {1601, 1}, {-100, 1}, {2000, 1}};
    unsigned i;
    for (i = 0; i < sizeof temps / sizeof temps[0]; i++) {
        on(); in.boiler_temp_dc = temps[i][0]; step(); EXPECT(out.fault_code == temps[i][1]);
        if (temps[i][1]) { all_off(); EXPECT(out.machine_state == 1); }
    }
    /* 꺼져 있으면 찾지 않고, 켜는 주기부터 찾는다 */
    boot(); in.boiler_temp_dc = 1601; run(5); EXPECT(out.fault_code == 0);
    PRESS(btn_power); EXPECT(out.fault_code == 1 && out.machine_state == 1); all_off();
    /* 160.0도에서 해제하면 바로 과열, 과열은 130.0도부터 해제, 식힌 뒤 준비 */
    in.boiler_temp_dc = 1500; PRESS(btn_ack); EXPECT(out.fault_code == 2);
    in.boiler_temp_dc = 1301; PRESS(btn_ack); EXPECT(out.fault_code == 2);
    in.btn_ack = 1; step(); in.boiler_temp_dc = 1300; run(3); EXPECT(out.fault_code == 2);
    in.flow_dml = 5; PRESS(btn_ack);
    EXPECT(out.fault_code == 0 && out.service_state == 5 && out.valve_hot_water);
    in.boiler_temp_dc = 951; step(); EXPECT(out.service_state == 5);
    in.boiler_temp_dc = 950; step(); EXPECT(out.machine_state == 2);
    /* 고장 전부터 누르고 있던 확인 버튼 */
    on(); in.btn_ack = 1; step(); in.boiler_temp_dc = 1500; step(); in.boiler_temp_dc = 940; run(3);
    EXPECT(out.fault_code == 2); PRESS(btn_ack); EXPECT(out.fault_code == 0 && out.machine_state == 2);

    /* 추출 중 급수 이상: 30주기 돌고 31번째에 멈춤. 해제하면 유닛 복귀 뒤 준비 */
    on(); to_brew(); run(28); in.flow_dml = 1; step(); in.flow_dml = 0;
    run(29); EXPECT(out.pump_on && !out.fault_code); step();
    EXPECT(out.fault_code == 3 && out.machine_state == 1 && out.drink_type == 0); all_off();
    in.unit_at_press = 0; run(30); PRESS(btn_ack);
    EXPECT(out.fault_code == 0 && out.unit_motor == 2 && out.machine_state == 1);
    PRESS(btn_hot_water); EXPECT(out.service_state == 0);
    in.unit_at_home = 1; step(); EXPECT(out.machine_state == 2);
    /* 온수, 고장 중 끄기, 꺼진 채 유지, 켜도 막힘, 꺼진 채 해제 */
    PRESS(btn_hot_water); run(29); EXPECT(out.pump_on); step(); EXPECT(out.fault_code == 3); all_off();
    PRESS(btn_power); EXPECT(out.machine_state == 0 && out.fault_code == 3);
    PRESS(btn_power); EXPECT(out.machine_state == 1 && out.fault_code == 3); run(20); all_off();
    PRESS(btn_power); PRESS(btn_ack); EXPECT(out.machine_state == 0 && out.fault_code == 0);

    /* 압착 쪽 걸림. 온수와 스팀은 되고 커피는 안 됨. 해제하면 원위치로 */
    on(); to_press(); jam_from_here(1); EXPECT(out.machine_state == 2);
    PRESS(btn_espresso); EXPECT(out.machine_state == 2);
    PRESS(btn_steam); EXPECT(out.service_state == 2 && out.heater_on); PRESS(btn_steam); EXPECT(out.machine_state == 2);
    in.grounds_present = 0; PRESS(btn_ack); EXPECT(out.fault_code == 0 && out.unit_motor == 0);
    PRESS(btn_power); PRESS(btn_power); EXPECT(out.machine_state == 2 && out.unit_motor == 0);
    in.grounds_present = 1; step(); EXPECT(out.unit_motor == 2); jam_from_here(2);
    PRESS(btn_hot_water); EXPECT(out.valve_hot_water && out.fault_code == 4);
    run(30); EXPECT(out.fault_code == 3); all_off();
    /* 두 번째 시도에서 닿으면 이어서 추출 */
    on(); to_press(); run(95); in.unit_at_press = 1; step(); EXPECT(out.valve_brew && !out.fault_code);
    /* 120도에서도 커피를 계속 만들고, 끌 예정이었으면 고장 때 바로 꺼짐 */
    in.boiler_temp_dc = 1200; in.flow_dml = 1; run(10); EXPECT(out.valve_brew);
    PRESS(btn_power); EXPECT(out.valve_brew); in.boiler_temp_dc = 1451; step();
    EXPECT(out.machine_state == 0 && out.fault_code == 2);
    /* 끌 때 헹굼 중 급수 이상 */
    on(); to_brew(); in.flow_dml = 20; run(20); EXPECT(!out.pump_on); in.unit_at_press = 0; run(21);
    EXPECT(out.unit_motor == 2); in.unit_at_home = 1; step(); EXPECT(out.machine_state == 2); run(20);
    in.flow_dml = 0; PRESS(btn_power); EXPECT(out.rinse_active); run(29); EXPECT(out.rinse_active); step();
    EXPECT(out.machine_state == 0 && out.fault_code == 3); all_off();
    /* 켤 때 걸려서 건너뛴 헹굼은 해제한 뒤 한다 */
    boot(); in.boiler_temp_dc = 200; in.unit_at_home = 0; PRESS(btn_power); EXPECT(out.unit_motor == 2);
    in.boiler_temp_dc = 940; jam_from_here(2); EXPECT(out.machine_state == 2);
    PRESS(btn_ack); EXPECT(out.machine_state == 1 && out.unit_motor == 2);
    in.unit_at_home = 1; step(); EXPECT(out.rinse_active); in.flow_dml = 20; run(15); EXPECT(out.machine_state == 2);
    /* 해제 뒤 식히는 중에 걸렸는데 급히 식으면 예열 중 */
    boot(); in.boiler_temp_dc = 200; in.unit_at_home = 0; PRESS(btn_power); in.boiler_temp_dc = 1500; step();
    EXPECT(out.fault_code == 2); in.boiler_temp_dc = 1200; in.flow_dml = 5; PRESS(btn_ack);
    EXPECT(out.service_state == 5 && out.unit_motor == 2); jam_from_here(2); EXPECT(out.service_state == 5);
    in.boiler_temp_dc = 879; step(); EXPECT(out.machine_state == 1 && out.fault_code == 4 && out.heater_on);
    /* 88.0도 미만에서 걸리면 예열 중 */
    on(); to_press(); in.boiler_temp_dc = 879; jam_from_here(1); EXPECT(out.machine_state == 1);
    /* 5초 넘게 뺀 찌꺼기통을 끼운 주기에 고장으로 취소되면 그 잔부터 센다 */
    on(); PRESS(btn_espresso); in.grounds_present = 0; run(60); in.grounds_present = 1;
    in.boiler_temp_dc = 1500; step(); EXPECT(out.fault_code == 2 && s.grounds_count == 1);
    /* 고장 난 채 30분이 지나면 꺼지고 번호는 남는다 */
    on(); in.boiler_temp_dc = 1500; run(17999); EXPECT(out.machine_state == 1); step();
    EXPECT(out.machine_state == 0 && out.fault_code == 2);
    /* 버그 2: 스팀 준비 유지 */
    on(); PRESS(btn_steam); in.boiler_temp_dc = 1300; step(); EXPECT(out.service_state == 3 && !out.heater_on);
    in.boiler_temp_dc = 1249; run(5); EXPECT(out.service_state == 3 && out.heater_on);
}

/* 라떼를 주문해 우유용으로 데우는 첫 주기까지. 유닛은 바로 원위치에 온다 */
static void latte_to_heat(int shot_ticks)
{
    int i;
    PRESS(btn_latte);
    EXPECT(out.machine_state == 3 && out.latte_active && !out.drink_type && !out.service_state && !out.milk_state);
    while (out.unit_motor != 1 && ticks % 100000) step();
    in.unit_at_home = 0; run(3); in.unit_at_press = 1; step(); EXPECT(out.valve_brew);
    in.flow_dml = 20; for (i = 1; i < shot_ticks; i++) { step(); EXPECT(out.valve_brew); }
    step(); EXPECT(!out.pump_on); in.unit_at_press = 0;
    run(19); EXPECT(!out.milk_state && !out.unit_motor);
    step(); EXPECT(out.milk_state == 1 && out.heater_on && out.unit_motor == 2 && !out.valve_milk && !out.valve_steam);
    in.unit_at_home = 1;
}
static void froth(int k)
{
    while (k-- > 0) { EXPECT(out.valve_milk && out.valve_steam && !out.pump_on && out.milk_state == 2); step(); }
}
static void latte(void)   /* 한 잔을 정상으로 만들고 식혀 준비까지 */
{
    latte_to_heat(20);
    in.boiler_temp_dc = 1300; step(); froth(200);
    EXPECT(!out.latte_active && out.service_state == 5 && out.valve_hot_water && !out.valve_milk && !out.valve_steam);
    in.boiler_temp_dc = 950; step(); EXPECT(out.machine_state == 2);
    in.boiler_temp_dc = 940;
}
static void wash_ticks(int k)
{
    while (k-- > 0) {
        EXPECT(out.milk_state == 3 && out.pump_on && out.valve_hot_water && out.valve_milk && !out.valve_steam &&
               !out.valve_brew && out.machine_state == 3 && !out.service_state);
        step();
    }
}

static void milk_scenarios(void)
{
    int i;
    on(); latte_to_heat(20);
    in.boiler_temp_dc = 1299; run(50); EXPECT(out.milk_state == 1 && !out.valve_steam);
    in.boiler_temp_dc = 1300; step(); in.boiler_temp_dc = 1200; froth(200);
    EXPECT(!out.latte_active && out.service_state == 5);
    /* 세척 표시: 라떼가 끝난 주기부터 6000주기는 꺼져 있고 다음에 켜짐 */
    in.boiler_temp_dc = 950; for (i = 1; i < 6000; i++) { step(); EXPECT(!out.need_milk_clean); }
    step(); EXPECT(out.need_milk_clean);
    PRESS(btn_latte); EXPECT(out.machine_state == 2);
    /* 14.9초에 물통을 빼면 씻지 않은 것 */
    PRESS(btn_milk_clean); wash_ticks(148); in.tank_present = 0; step();
    EXPECT(out.machine_state == 2 && !out.pump_on && !out.valve_milk && out.need_milk_clean);
    in.tank_present = 1; run(5); EXPECT(out.milk_state == 0);
    PRESS(btn_milk_clean); wash_ticks(150);
    EXPECT(out.machine_state == 2 && !out.need_milk_clean && !out.pump_on && !out.valve_milk);
    latte();
    /* 꺼져 있어도 시간은 가고 표시는 끈다. 9분에 다시 만들면 그때부터 다시 */
    run(5300); latte(); run(700); EXPECT(!out.need_milk_clean);
    PRESS(btn_power); run(40); EXPECT(out.machine_state == 0);
    run(5400); EXPECT(!out.need_milk_clean);
    PRESS(btn_power); EXPECT(out.need_milk_clean && out.machine_state == 2);

    /* 2잔: 80mL, 20초 - 3초 - 20초 */
    on(); in.two_cup_sw = 1; latte_to_heat(40); in.two_cup_sw = 0;
    in.boiler_temp_dc = 1300; step(); froth(200);
    for (i = 0; i < 30; i++) { EXPECT(!out.valve_milk && !out.valve_steam && out.milk_state == 2); step(); }
    froth(200); EXPECT(!out.latte_active && out.service_state == 5);
    /* 식히는 중에 누른 세척은 기억했다가 */
    PRESS(btn_milk_clean); run(10); EXPECT(out.service_state == 5);
    in.boiler_temp_dc = 950; step(); wash_ticks(150); EXPECT(out.machine_state == 2);
    /* 물받이가 가득 차 있으면 잊는다 */
    PRESS(btn_steam); in.boiler_temp_dc = 1300; step(); PRESS(btn_steam); PRESS(btn_steam);
    EXPECT(out.service_state == 5); PRESS(btn_milk_clean); in.tray_full = 1; in.boiler_temp_dc = 950; step();
    EXPECT(out.machine_state == 2); in.tray_full = 0; run(5); EXPECT(out.machine_state == 2);

    /* 막힌 라떼 */
#define BLOCKED(f, v) do { on(); int32_t old = in.f; in.f = (v); PRESS(btn_latte); in.btn_latte = 1; \
    EXPECT(out.machine_state == 2 && !out.latte_active); in.f = old; run(3); EXPECT(out.machine_state == 2); in.btn_latte = 0; } while (0)
    BLOCKED(milk_present, 0); BLOCKED(tank_present, 0); BLOCKED(tank_level_ml, 99);
    BLOCKED(tray_present, 0); BLOCKED(tray_full, 1); BLOCKED(grounds_present, 0);
    on(); in.tank_level_ml = 100; PRESS(btn_latte); EXPECT(out.latte_active);
    /* 막힌 세척과 막히지 않는 세척 */
    on(); in.tank_level_ml = 99; PRESS(btn_milk_clean); EXPECT(out.machine_state == 2);
    in.tank_level_ml = 100; run(2); in.milk_present = in.grounds_present = 0; PRESS(btn_milk_clean); wash_ticks(5);
    PRESS(btn_power); EXPECT(out.machine_state == 0); all_off();

    /* 거품 5초째에 물받이를 뺐다가 끼우면 남은 15초. 180초가 지나면 끝 */
    on(); latte_to_heat(20); in.boiler_temp_dc = 1300; step(); froth(49);
    in.tray_present = 0; step();
    for (i = 0; i < 700; i++) { EXPECT(!out.valve_milk && !out.valve_steam && out.milk_state == 2); step(); }
    in.tray_present = 1; step(); froth(150); EXPECT(!out.latte_active);
    on(); latte_to_heat(20); in.boiler_temp_dc = 1300; step(); in.grounds_present = 0; step();
    run(1799); EXPECT(out.milk_state == 2); step(); EXPECT(!out.latte_active && out.service_state == 5);
    /* 거품 중 우유통 빠짐 / 데우는 중 잠깐 빠짐 / 빠진 채 130도 */
    on(); latte_to_heat(20); in.milk_present = 0; run(5); in.milk_present = 1; in.boiler_temp_dc = 1300; step(); froth(10);
    in.milk_present = 0; step(); EXPECT(!out.latte_active && !out.valve_milk && !out.valve_steam && out.service_state == 5);
    in.milk_present = 1; run(5); EXPECT(!out.valve_milk);
    on(); latte_to_heat(20); in.milk_present = 0; in.boiler_temp_dc = 1300; step();
    EXPECT(!out.valve_milk && out.service_state == 5 && !out.latte_active);
    /* 데우기 한도 300초 */
    on(); latte_to_heat(20); in.boiler_temp_dc = 1250; run(2999); EXPECT(out.milk_state == 1); step(); EXPECT(out.service_state == 5);
    on(); latte_to_heat(20); run(2999); EXPECT(out.milk_state == 1); step(); EXPECT(out.machine_state == 0); all_off();
    /* 분쇄 중 물통이 빠지면 취소하고 씻을 필요는 없다 */
    on(); PRESS(btn_latte); run(10); in.tank_present = 0; step(); EXPECT(!out.latte_active && !out.grinder_on);
    in.tank_present = 1; run(6100); EXPECT(out.machine_state == 2 && !out.need_milk_clean);
    /* 만드는 중 전원: 다 만들고 식히고 헹구고 꺼짐 */
    on(); latte_to_heat(20); PRESS(btn_power); in.boiler_temp_dc = 1300; step(); froth(200);
    EXPECT(out.service_state == 5 && !out.latte_active); in.boiler_temp_dc = 950; step(); EXPECT(out.rinse_active);
    run(15); EXPECT(out.machine_state == 0);
    /* 거품 중 과열: 다 멈추고, 씻어야 하는 것으로 남는다 */
    on(); latte_to_heat(20); in.boiler_temp_dc = 1300; step(); in.boiler_temp_dc = 1451; step();
    EXPECT(out.fault_code == 2 && !out.latte_active); all_off();
    in.boiler_temp_dc = 940; PRESS(btn_ack); run(6000); EXPECT(out.need_milk_clean);
    /* 9분 59초에 시작해 물받이가 빠져 20분을 넘긴 라떼는 우유 없이 끝난다 */
    on(); latte(); run(5900); PRESS(btn_latte); EXPECT(out.latte_active);
    in.tray_present = 0; run(6200); EXPECT(out.latte_active && !out.need_milk_clean); in.tray_present = 1;
    while (out.unit_motor != 1 && ticks % 100000) step();
    in.unit_at_home = 0; step(); in.unit_at_press = 1; run(21); EXPECT(!out.pump_on); in.unit_at_press = 0; run(20);
    EXPECT(out.milk_state == 1); in.unit_at_home = 1; step();
    EXPECT(!out.latte_active && out.need_milk_clean && !out.valve_milk);
    /* 라떼 뒤 식는 시간도 30분에 넣는다 */
    on(); latte_to_heat(20); in.boiler_temp_dc = 1300; step(); froth(200);
    in.tank_present = 0; in.boiler_temp_dc = 960; run(17999); EXPECT(out.service_state == 5 && s.rinse == RN_NONE); step();
    EXPECT(s.rinse == RN_OFF_COOL);
    /* 동시에 누르면 에스프레소, 아메리카노, 라떼, 온수, 스팀, 세척 순서. 막힌 아메리카노는 라떼에 양보 */
    on(); in.btn_latte = in.btn_hot_water = in.btn_steam = in.btn_milk_clean = 1; step(); EXPECT(out.latte_active);
    on(); in.btn_latte = in.btn_americano = 1; step(); EXPECT(out.drink_type == 2 && !out.latte_active);
    on(); in.tank_level_ml = 150; in.btn_latte = in.btn_americano = 1; step(); EXPECT(out.latte_active && out.need_water);
    on(); in.btn_steam = in.btn_milk_clean = 1; step(); EXPECT(out.service_state == 2 && !out.milk_state);
}

/* 절전 스위치를 켠 채 전원을 켠다 */
static void ps_on(int temp) { boot(); in.power_save_sw = 1; in.boiler_temp_dc = temp; PRESS(btn_power); }
static void wait_heater_off(void)   /* 히터가 꺼진 첫 주기에 부른다. 11번째 주기에 돌기 시작한다 */
{
    int i;
    for (i = 0; i < 10; i++) { EXPECT(!out.heater_on && !out.grinder_on && !out.unit_motor); step(); }
}
static void ps_heating_ready(void)  /* 준비 상태, 92.5도, 히터 켜짐 */
{
    ps_on(940); in.boiler_temp_dc = 919; step(); in.boiler_temp_dc = 925; step();
    EXPECT(out.machine_state == 2 && out.heater_on && out.load_w == 1300);
}
static void ps_to_brew(void)
{
    PRESS(btn_espresso);
    while (out.unit_motor != 1 && ticks % 100000) step();
    in.unit_at_home = 0; run(5); in.unit_at_press = 1; step(); EXPECT(out.valve_brew);
}

static void powersave_scenarios(void)
{
    int i;
    /* 전력 합계: 꺼짐 0 */
    boot(); step(); EXPECT(out.load_w == 0);
    /* 히터가 켜져 있으면 바로 끄고 1.0초 뒤에 7초 간다. 압착으로 갈 때는 다시 기다리지 않는다 */
    ps_heating_ready(); in.strength = 1; PRESS(btn_espresso); in.strength = 2;
    EXPECT(out.machine_state == 3 && out.load_w == 0);
    wait_heater_off();
    for (i = 0; i < 70; i++) { EXPECT(out.grinder_on && !out.heater_on && out.load_w == 250); step(); }
    EXPECT(out.unit_motor == 1 && out.load_w == 200); in.unit_at_home = 0; run(5); EXPECT(!out.heater_on);
    in.unit_at_press = 1; step(); EXPECT(out.heater_on && out.pump_on && out.load_w == 1360);  /* 이어서 데움 */
    in.flow_dml = 20; run(20); EXPECT(!out.pump_on && out.heater_on);
    run(19); EXPECT(out.heater_on); step(); wait_heater_off(); EXPECT(out.unit_motor == 2 && out.load_w == 200);
    in.unit_at_press = 0; run(5); in.unit_at_home = 1; step(); EXPECT(out.machine_state == 2 && out.heater_on);
    /* 이미 꺼져 있었으면 바로 갈고, 다 데운 뒤였으면 92.5도에서 다시 켜지 않는다 */
    ps_on(940); in.boiler_temp_dc = 925; run(3); PRESS(btn_espresso); EXPECT(out.grinder_on);
    run(70); in.unit_at_home = 0; step(); in.unit_at_press = 1; step(); EXPECT(out.valve_brew && !out.heater_on);
    /* 기다리는 중에 취소되면 세지 않고, 스위치를 끄면 바로 돈다 */
    ps_heating_ready(); PRESS(btn_espresso); run(5); in.boiler_temp_dc = 1500; step();
    EXPECT(out.fault_code == 2 && s.grounds_count == 0);
    ps_heating_ready(); PRESS(btn_espresso); run(5); in.power_save_sw = 0; step();
    EXPECT(out.grinder_on && out.heater_on && out.load_w == 1550);
    /* 도는 중에 켜면 히터만 꺼진다 */
    in.power_save_sw = 1; step(); EXPECT(out.grinder_on && !out.heater_on);
    /* 통이 빠지면 히터는 평소대로. 끼우면 끄고 1초 뒤에 잇는다 */
    in.tray_present = 0; step(); EXPECT(!out.grinder_on && out.heater_on); run(5);
    in.tray_present = 1; step(); wait_heater_off(); EXPECT(out.grinder_on);
    /* 걸려서 앞뒤로 빼는 동안에도 꺼 둔다. 기다린 1초는 8초에 넣지 않는다 */
    ps_heating_ready(); ps_to_brew(); in.flow_dml = 20; run(39); EXPECT(out.heater_on); step();
    wait_heater_off(); EXPECT(out.unit_motor == 2); in.unit_at_press = 0; jam_from_here(2);
    EXPECT(out.heater_on);
    /* 아메리카노 온수는 기다리지 않는다. 절전이 꺼져 있으면 1560W */
    for (i = 0; i < 2; i++) {
        ps_heating_ready(); PRESS(btn_americano); while (out.unit_motor != 1 && ticks % 100000) step();
        in.unit_at_home = 0; step(); in.unit_at_press = 1; step(); in.flow_dml = 20; run(20);
        in.power_save_sw = i; run(20);
        EXPECT(out.valve_hot_water && out.load_w == (i ? 60 : 1560) && out.unit_motor == (i ? 0 : 2));
    }
    /* 유닛이 원위치에 없는 채로 켜면 돌려놓은 뒤에 예열한다 */
    boot(); in.power_save_sw = 1; in.boiler_temp_dc = 700; in.unit_at_home = 0; PRESS(btn_power);
    EXPECT(out.machine_state == 1 && out.unit_motor == 2 && !out.heater_on);
    run(20); EXPECT(!out.heater_on); in.unit_at_home = 1; step(); EXPECT(out.heater_on && !out.unit_motor);
    /* 스팀 준비 중 유닛이 벗어나면 식었어도 유닛이 먼저 */
    ps_on(940); PRESS(btn_steam); in.boiler_temp_dc = 1300; step(); in.boiler_temp_dc = 1240; step(); EXPECT(out.heater_on);
    in.unit_at_home = 0; step(); wait_heater_off(); EXPECT(out.unit_motor == 2 && out.service_state == 3 && !out.heater_on);
    in.unit_at_home = 1; step(); EXPECT(out.heater_on);
    /* 라떼: 압착 위치에서 우유까지 다 내고 돌아간다 */
    ps_on(940); PRESS(btn_latte); while (out.unit_motor != 1 && ticks % 100000) step();
    in.unit_at_home = 0; step(); in.unit_at_press = 1; step(); in.flow_dml = 20; run(20); run(20);
    EXPECT(out.milk_state == 1 && out.heater_on && !out.unit_motor); run(50); EXPECT(out.heater_on && !out.unit_motor);
    in.boiler_temp_dc = 1300; step(); in.boiler_temp_dc = 1280;
    for (i = 0; i < 200; i++) { EXPECT(out.valve_milk && out.valve_steam && !out.unit_motor); step(); }
    EXPECT(out.latte_active && !out.milk_state); wait_heater_off(); EXPECT(out.unit_motor == 2);
    /* 우유를 다 낸 뒤 통이 빠져 10분을 넘기면 끝나자마자 세척 표시 */
    in.unit_at_press = 0; in.grounds_present = 0; run(6100); EXPECT(out.latte_active && !out.need_milk_clean);
    in.grounds_present = 1; run(12); EXPECT(out.unit_motor == 2); in.unit_at_home = 1; step();
    EXPECT(!out.latte_active && out.service_state == 5 && out.need_milk_clean);
}

/* 준비 상태에서 버튼을 누른 지 3.0초가 된 주기까지. 유량은 2.0mL씩 */
static void hold_descale(void)
{
    in.btn_descale = 0; step(); in.btn_descale = 1; run(30); EXPECT(out.machine_state == 2 && !out.descale_state);
    step(); in.btn_descale = 0;
}
static void ds_start(void)
{
    in.flow_dml = 20; hold_descale();
    EXPECT(out.descale_state == 1 && out.machine_state == 3 && !out.service_state && !out.drink_type &&
           out.pump_on && out.valve_hot_water && !out.valve_brew);
}
static void ds_pour(int stage, int k)   /* 지금 주기부터 k주기 동안 나오고 멈춘다 */
{
    while (k-- > 0) { EXPECT(out.descale_state == stage && out.pump_on && out.valve_hot_water && !out.valve_brew); step(); }
    EXPECT(!out.pump_on && !out.valve_hot_water);
}
static void ds_soak(int k) { while (k-- > 0) { EXPECT(out.descale_state == 2 && !out.pump_on); step(); } }
static void ds_to_water(void)
{
    int i;
    ds_start();
    for (i = 0; i < 4; i++) { ds_pour(1, 50); ds_soak(3000); }
    EXPECT(out.descale_state == 3 && out.machine_state == 3 && !out.pump_on);
}
static void swap_tank(void) { in.tank_present = 0; step(); EXPECT(out.descale_state == 3); in.tank_present = 1; step(); }
static void ds_ready(void) { on(); ds_to_water(); }

static void descale_scenarios(void)
{
    int i;
    /* 처음부터 끝까지. 누적 50.0L에서 표시가 켜지고 껐다 켜도 남고 커피는 된다 */
    on(); s.descale_total_dml = 499980; snap(); in.flow_dml = 19; PRESS(btn_hot_water); step();
    EXPECT(s.descale_total_dml == 499999 && !out.need_descale); in.flow_dml = 1; step(); EXPECT(out.need_descale);
    PRESS(btn_hot_water); EXPECT(out.machine_state == 2);
    PRESS(btn_power); EXPECT(out.machine_state == 0 && !out.need_descale); PRESS(btn_power); EXPECT(out.need_descale);
    PRESS(btn_espresso); EXPECT(out.grinder_on && out.need_descale); in.tank_present = 0; run(2); in.tank_present = 1; run(5);
    EXPECT(out.machine_state == 2);
    ds_to_water(); EXPECT(out.need_descale); run(50); EXPECT(out.descale_state == 3);
    in.tank_present = 0; step(); in.tank_present = 1; in.tank_level_ml = 99; run(3); EXPECT(out.descale_state == 3 && out.need_water);
    in.tank_level_ml = 100; step(); in.boiler_temp_dc = 600; ds_pour(4, 150);
    EXPECT(!out.descale_state && !out.need_descale && out.machine_state == 1 && out.heater_on && !s.descale_total_dml);
    in.boiler_temp_dc = 929; run(3); EXPECT(out.machine_state == 1); in.boiler_temp_dc = 930; step(); EXPECT(out.machine_state == 2);

    /* 시작 조건 */
    on(); in.btn_descale = 1; run(30); in.btn_descale = 0; run(3); EXPECT(out.machine_state == 2);
    boot(); in.boiler_temp_dc = 900; PRESS(btn_power); in.btn_descale = 1; step(); in.boiler_temp_dc = 940; run(60);
    EXPECT(out.machine_state == 2 && !out.descale_state);
#define DS_BLOCK(f, v) do { int32_t old; on(); old = in.f; in.f = (v); hold_descale(); EXPECT(!out.descale_state && out.machine_state == 2); \
        in.btn_descale = 1; in.f = old; run(3); EXPECT(out.machine_state == 2); } while (0)
    DS_BLOCK(tank_level_ml, 99); DS_BLOCK(tank_present, 0); DS_BLOCK(tray_present, 0); DS_BLOCK(tray_full, 1);
    /* 막힌 채 3.0초를 넘기면 풀려도 다시 눌러야 한다 */
    on(); in.tank_level_ml = 99; in.btn_descale = 1; run(31); in.tank_level_ml = 500; run(50); EXPECT(!out.descale_state);
    on(); in.tank_level_ml = 100; in.grounds_present = 0; ds_start();
    on(); in.btn_descale = 1; run(30); in.btn_steam = 1; step(); EXPECT(out.service_state == 2 && !out.descale_state);
    /* 도중의 버튼은 무시하고 끝난 뒤에도 하지 않는다 */
    on(); ds_start(); ds_pour(1, 50);
    PRESS(btn_power); PRESS(btn_espresso); PRESS(btn_americano); PRESS(btn_latte); PRESS(btn_hot_water);
    PRESS(btn_steam); PRESS(btn_milk_clean); PRESS(btn_descale); EXPECT(out.descale_state == 2 && out.machine_state == 3);
    /* 통 문제: 40mL에서 멈추면 남은 60mL */
    on(); ds_start(); run(19); in.tray_present = 0; step(); EXPECT(!out.pump_on && out.descale_state == 1); run(20000);
    EXPECT(out.machine_state == 3); in.tray_present = 1; step(); ds_pour(1, 30);
    /* 신고 1: 세정액을 내보내는 중 물받이가 가득 차거나 100mL 밑이면 멈추고, 풀리면 남은 양을 잇는다 */
    for (i = 0; i < 2; i++) {
        on(); ds_start(); run(19); if (i) in.tank_level_ml = 99; else in.tray_full = 1;
        step(); EXPECT(i ? out.need_water : out.need_tray);
        for (int k = 0; k < 500; k++) { EXPECT(out.descale_state == 1 && out.machine_state == 3 && !out.pump_on && !out.valve_hot_water); step(); }
        in.tank_level_ml = 100; in.tray_full = 0; step(); ds_pour(1, 30); EXPECT(out.descale_state == 2);
    }
    /* 새 물 헹굼은 그대로: 100mL 밑이어도, 물받이를 뺐다 끼워도 잇는다 */
    ds_ready(); swap_tank(); run(49); in.tank_level_ml = 50; step(); EXPECT(out.pump_on && out.descale_state == 4);
    in.tray_present = 0; step(); EXPECT(!out.pump_on); in.tray_present = 1; step(); ds_pour(4, 99);
    on(); ds_start(); ds_pour(1, 50);
    /* 두 번째 100mL는 물이 99mL이면 기다린다. 물통이 빠져도 5분은 센다 */
    in.tank_present = 0; ds_soak(3000); EXPECT(out.descale_state == 1 && !out.pump_on);
    in.tank_present = 1; in.tank_level_ml = 99; run(5); EXPECT(!out.pump_on && out.need_water);
    in.tank_level_ml = 100; step(); ds_pour(1, 50);
    /* 담근 지 2분에 센서 고장, 30분 뒤 꺼짐, 1시간 뒤 해제하고 켜면 남은 3분 */
    ds_soak(1199); in.boiler_temp_dc = 0; step(); EXPECT(out.fault_code == 1 && out.machine_state == 1 && out.descale_state == 2);
    all_off(); run(17999); EXPECT(out.machine_state == 1); run(2); EXPECT(out.machine_state == 0 && !out.descale_state);
    run(18000); in.boiler_temp_dc = 200; PRESS(btn_ack); EXPECT(!out.fault_code);
    PRESS(btn_power); EXPECT(!out.valve_brew && out.heater_on && !out.rinse_active); ds_soak(1800); EXPECT(out.descale_state == 1 && out.pump_on);
    /* 이어서 하는 중 과열. 120도에서 해제해도 식히지 않고 바로 잇는다. 고장 중 전원 버튼은 듣는다 */
    run(9); in.boiler_temp_dc = 1451; step(); EXPECT(out.fault_code == 2); all_off(); in.boiler_temp_dc = 1200;
    PRESS(btn_power); EXPECT(out.machine_state == 0); PRESS(btn_power); EXPECT(out.machine_state == 1 && out.fault_code == 2);
    PRESS(btn_ack); EXPECT(out.machine_state == 3 && !out.service_state); ds_pour(1, 40);
    /* 새 물: 물통을 빼지 않으면 3. 꺼진 동안 바꾼 것은 세지 않는다. 30분이면 헹구지 않고 꺼진다 */
    ds_ready(); in.boiler_temp_dc = 590; for (i = 1; i < 18000; i++) { step(); EXPECT(out.descale_state == 3); }
    step(); EXPECT(out.machine_state == 0 && !out.valve_brew && !out.descale_state);
    in.tank_present = 0; run(5); in.tank_present = 1; in.boiler_temp_dc = 400; PRESS(btn_power);
    EXPECT(out.machine_state == 3 && out.descale_state == 3 && out.heater_on); run(20); EXPECT(out.descale_state == 3);
    swap_tank(); EXPECT(out.descale_state == 4);
    /* 헹굼 중 물통을 빼도 남은 양부터. 식은 채 켰으므로 끝난 뒤 추출 쪽을 헹군다 */
    run(49); in.tank_present = 0; step(); EXPECT(!out.pump_on && out.descale_state == 4); in.tank_present = 1; step(); ds_pour(4, 100);
    EXPECT(out.machine_state == 1 && !out.descale_state); in.boiler_temp_dc = 930; step(); EXPECT(out.rinse_active && out.valve_brew);
    run(15); EXPECT(out.machine_state == 2);
    /* 식은 채 켰고 끝난 순간 93.0도 이상이어도 헹군 뒤에 준비가 된다. 95.0도를 넘으면 식힌 뒤 */
    for (i = 0; i < 2; i++) {
        ds_ready(); in.boiler_temp_dc = 1500; step(); in.boiler_temp_dc = 400; PRESS(btn_ack);
        in.boiler_temp_dc = 1500; step(); PRESS(btn_power); in.boiler_temp_dc = 400; PRESS(btn_ack); PRESS(btn_power);
        swap_tank(); in.boiler_temp_dc = i ? 960 : 940; run(150);
        EXPECT(!out.descale_state && out.machine_state == (i ? 3 : 1) && out.service_state == (i ? 5 : 0) && !out.valve_brew);
        in.boiler_temp_dc = 940; step(); EXPECT(out.rinse_active); run(15); EXPECT(out.machine_state == 2);
    }
    /* 헹굼 360초 초과: 새 물부터 다시 */
    ds_ready(); swap_tank(); in.flow_dml = 0;
    for (i = 1; i < 3600; i++) { in.flow_dml = i % 10 == 0; step(); EXPECT(out.descale_state == 4); }
    step(); EXPECT(out.descale_state == 3 && !out.pump_on); run(30); EXPECT(out.descale_state == 3);
    in.flow_dml = 20; swap_tank();
    /* 물이 떨어지면 급수 이상, 확인하면 남은 양 */
    run(49); in.flow_dml = 0; run(30); EXPECT(out.fault_code == 3 && out.descale_state == 4); all_off();
    in.flow_dml = 20; PRESS(btn_ack); ds_pour(4, 101); EXPECT(out.machine_state == 2);
    /* 끝난 순간의 온도 */
    for (i = 0; i < 4; i++) {
        static const int T[] = {880, 930, 950, 951};
        ds_ready(); swap_tank(); in.boiler_temp_dc = T[i]; run(150);
        EXPECT(!out.descale_state && out.machine_state == (i == 0 ? 1 : i == 3 ? 3 : 2) && out.service_state == (i == 3 ? 5 : 0));
    }
    /* 히터 60도 유지 */
    on(); ds_start(); in.boiler_temp_dc = 580; step(); EXPECT(!out.heater_on); in.boiler_temp_dc = 579; step(); EXPECT(out.heater_on);
    in.boiler_temp_dc = 599; step(); EXPECT(out.heater_on); in.boiler_temp_dc = 600; step(); EXPECT(!out.heater_on);
    /* 도중의 유닛 걸림은 멈추지 않고, 그때 전원 버튼은 듣는다. 위치 스위치 이상도 단계를 기억한다 */
    on(); ds_start(); in.unit_at_home = 0; step(); jam_from_here(2); EXPECT(out.descale_state == 2 && out.machine_state == 3);
    PRESS(btn_power); EXPECT(out.machine_state == 0); in.unit_at_home = in.unit_at_press = 1; PRESS(btn_power);
    EXPECT(out.machine_state == 0); in.unit_at_press = 0; PRESS(btn_power); EXPECT(out.descale_state == 2);
}

/* 추출 첫 주기부터 음료를 끝까지. 끝난 주기에 돌아온다. 유량 2.0mL */
static void finish_shot(int shot)
{
    while (out.unit_motor != 1 && ticks % 100000) step();
    in.unit_at_home = 0; step(); in.unit_at_press = 1; step(); EXPECT(out.valve_brew);
    in.flow_dml = 20; run(shot); EXPECT(!out.valve_brew); in.unit_at_press = 0; run(20); EXPECT(out.unit_motor == 2);
    in.unit_at_home = 1;
}
static void finish_espresso(int cups_) { finish_shot(20 * cups_); step(); EXPECT(!out.drink_type); }
/* 음료가 끝난 주기에 부른다. 49주기 뒤까지 준비이고 50주기 뒤에 시작한다 */
static void gap(int q)
{
    int i;
    for (i = 0; i < 50; i++) { EXPECT(out.machine_state == 2 && out.queue_count == q); all_off(); step(); }
    EXPECT(out.machine_state == 3 && out.queue_count == q - 1);
}
static void queue_scenarios(void)
{
    int i;
    /* 누른 순서, 두 건까지, 누른 때의 농도와 잔 수 */
    on(); PRESS(btn_espresso); EXPECT(out.queue_count == 0);
    in.strength = 1; PRESS(btn_americano); EXPECT(out.queue_count == 1);
    in.strength = 3; in.two_cup_sw = 1; PRESS(btn_espresso); EXPECT(out.queue_count == 2);
    PRESS(btn_latte); EXPECT(out.queue_count == 2); in.two_cup_sw = 0;
    finish_espresso(1); gap(2); EXPECT(out.drink_type == 2 && out.grinder_on);
    run(49); EXPECT(out.grinder_on); step(); EXPECT(!out.grinder_on);
    finish_shot(20); run(100); EXPECT(out.machine_state == 2 && !out.drink_type);
    while (s.queue_ms && ticks % 100000) step();
    EXPECT(out.drink_type == 1 && !out.queue_count); run(99); EXPECT(out.grinder_on); step(); EXPECT(!out.grinder_on);
    finish_espresso(2); run(200); EXPECT(out.machine_state == 2);
    /* 취소: 예약만 지운다. 함께 누른 커피도 받지 않고, 누르고 있는 동안의 새 예약은 받는다 */
    on(); PRESS(btn_espresso); PRESS(btn_latte); PRESS(btn_espresso); EXPECT(out.queue_count == 2);
    in.btn_cancel = in.btn_americano = 1; step(); EXPECT(!out.queue_count && out.drink_type == 1);
    in.btn_americano = 0; PRESS(btn_espresso); EXPECT(out.queue_count == 1);
    in.btn_cancel = 0; PRESS(btn_cancel); EXPECT(!out.queue_count);
    finish_espresso(1); run(100); EXPECT(out.machine_state == 2);
    /* 예약이 없을 때의 취소는 아무 일도 안 한다 */
    in.btn_cancel = in.btn_espresso = 1; step(); EXPECT(out.drink_type == 1); in.btn_cancel = in.btn_espresso = 0;
    on(); in.flow_dml = 5; PRESS(btn_hot_water); PRESS(btn_cancel); EXPECT(out.service_state == 1);
    /* 5초 동안 취소, 온수, 스팀, 세척, 석회 제거, 커피 */
    on(); PRESS(btn_espresso); PRESS(btn_espresso); finish_espresso(1); in.btn_descale = 1; run(10);
    PRESS(btn_hot_water); PRESS(btn_steam); PRESS(btn_milk_clean); EXPECT(out.machine_state == 2 && out.queue_count == 1);
    PRESS(btn_americano); EXPECT(out.queue_count == 2 && out.machine_state == 2); run(31); EXPECT(out.machine_state == 2);
    step(); EXPECT(out.drink_type == 1 && out.queue_count == 1); in.btn_descale = 0;
    finish_espresso(1); run(20); PRESS(btn_cancel); EXPECT(!out.queue_count); run(60); EXPECT(out.machine_state == 2);
    /* 전원: 예약을 지우고 만들던 것은 끝내고 헹구고 꺼진다. 그 뒤 버튼은 받지 않는다 */
    on(); PRESS(btn_espresso); PRESS(btn_latte); PRESS(btn_power); EXPECT(!out.queue_count && out.drink_type == 1);
    PRESS(btn_espresso); EXPECT(!out.queue_count); finish_shot(20); step(); EXPECT(out.rinse_active); run(15);
    EXPECT(out.machine_state == 0);
    /* 라떼 뒤: 식히는 중의 커피와 스팀은 무시, 95.0도가 된 다음 주기에 시작 */
    on(); in.boiler_temp_dc = 940; PRESS(btn_latte); PRESS(btn_espresso); finish_shot(20); step();
    in.boiler_temp_dc = 1300; step(); run(200); EXPECT(out.service_state == 5 && out.queue_count == 1);
    in.boiler_temp_dc = 951; PRESS(btn_espresso); PRESS(btn_steam); PRESS(btn_milk_clean); run(100);
    EXPECT(out.service_state == 5 && out.queue_count == 1);
    in.boiler_temp_dc = 950; step(); EXPECT(out.machine_state == 2); step(); EXPECT(out.drink_type == 1 && !out.queue_count);
    /* 라떼가 끝나는 바로 그 주기: 식히기 시작하면 무시, 뜨겁지 않으면 예약 */
    for (i = 0; i < 2; i++) {
        on(); PRESS(btn_latte); finish_shot(20); step(); in.boiler_temp_dc = 1300; step(); run(199);
        EXPECT(out.latte_active); if (i) in.boiler_temp_dc = 950;
        in.btn_espresso = 1; step(); in.btn_espresso = 0;
        EXPECT(!out.latte_active && out.service_state == (i ? 0 : 5) && out.queue_count == i);
    }
    /* 만들 수 없는 음료는 예약하지 않는다 */
    on(); PRESS(btn_espresso); in.tank_level_ml = 99; PRESS(btn_espresso); PRESS(btn_latte); EXPECT(!out.queue_count);
    in.tank_level_ml = 159; PRESS(btn_americano); EXPECT(!out.queue_count && !out.need_water);
    in.tank_level_ml = 160; in.milk_present = 0; PRESS(btn_latte); EXPECT(!out.queue_count);
    PRESS(btn_americano); EXPECT(out.queue_count == 1); in.milk_present = 1; PRESS(btn_latte); EXPECT(out.queue_count == 2);
    /* 차례에 물이 모자란 아메리카노: 표시를 켜고 기다린다. 채우면 바로 */
    in.tank_level_ml = 159; finish_espresso(1); run(49); EXPECT(!out.need_water);
    step(); EXPECT(out.need_water && out.machine_state == 2); run(300); EXPECT(out.need_water && out.queue_count == 2);
    in.tank_level_ml = 160; step(); EXPECT(!out.need_water && out.drink_type == 2 && out.queue_count == 1 && out.grinder_on);
    /* 차례에 우유통이 없는 라떼는 지우고 다음 주기에 다음 것 */
    on(); PRESS(btn_espresso); PRESS(btn_latte); PRESS(btn_espresso); finish_espresso(1); in.milk_present = 0;
    run(49); EXPECT(out.queue_count == 2); step(); EXPECT(out.queue_count == 1 && out.machine_state == 2);
    step(); EXPECT(out.drink_type == 1 && !out.queue_count);
    /* 막힌 채 3분: 1800주기 동안 남고 그다음에 지운다. 온수는 쓸 수 있고 끝난 때부터 5초 */
    on(); PRESS(btn_espresso); PRESS(btn_espresso); PRESS(btn_latte); finish_espresso(1); in.grounds_present = 0; run(49);
    for (i = 0; i < 1800; i++) { step(); EXPECT(out.queue_count == 2 && out.machine_state == 2); }
    step(); EXPECT(!out.queue_count); in.grounds_present = 1; run(100); EXPECT(out.machine_state == 2);
    on(); PRESS(btn_espresso); PRESS(btn_espresso); finish_espresso(1); in.grounds_present = 0; run(1849);
    in.grounds_present = 1; in.btn_descale = 0; step(); s.grounds_count = 0; gap(1);
    on(); PRESS(btn_espresso); PRESS(btn_espresso); finish_espresso(1); in.grounds_present = 0; run(60);
    PRESS(btn_hot_water); EXPECT(out.service_state == 1); in.grounds_present = 1; run(40); EXPECT(out.service_state == 1);
    PRESS(btn_hot_water); EXPECT(out.machine_state == 2); gap(1);
    /* 고장: 예약은 남고 해제한 뒤 5초에 잇는다. 껐다 켜면 없다 */
    on(); PRESS(btn_espresso); PRESS(btn_americano); in.boiler_temp_dc = 1500; step();
    EXPECT(out.fault_code == 2 && out.queue_count == 1 && !out.drink_type); in.boiler_temp_dc = 940; run(3000);
    EXPECT(out.queue_count == 1); PRESS(btn_ack); EXPECT(!out.fault_code); gap(1); EXPECT(out.drink_type == 2);
    PRESS(btn_espresso); in.boiler_temp_dc = 1500; step(); PRESS(btn_power); EXPECT(!out.machine_state && !out.queue_count);
    /* 물통이 빠져 취소된 때도 남는다 */
    on(); PRESS(btn_espresso); PRESS(btn_espresso); in.tank_present = 0; step(); EXPECT(!out.drink_type && out.queue_count == 1);
    run(200); EXPECT(out.queue_count == 1);
    in.tank_present = 1; step(); EXPECT(out.grinder_on && !out.queue_count);
    /* 신고 1: 차례에 물이 모자라 100초를 기다렸다가 채우면 바로 만든다. 절전이고 데우는 중이면 1초 뒤 */
    for (i = 0; i < 4; i++) {
        on(); PRESS(btn_espresso); PRESS(btn_espresso); if (i & 1) in.tank_level_ml = 99;
        finish_espresso(1); if (!(i & 1)) in.tank_present = 0;
        if (i & 2) { in.power_save_sw = 1; in.boiler_temp_dc = 915; }
        run(1000); EXPECT(out.queue_count == 1 && out.machine_state == 2 && !out.grinder_on && out.need_water);
        in.tank_present = 1; in.tank_level_ml = 1500; step(); EXPECT(out.machine_state == 3 && !out.queue_count);
        if (i & 2) wait_heater_off();
        EXPECT(out.grinder_on);
    }
    /* 물받이 때문이면 그대로 5초. 물도 모자랐으면 물받이가 풀린 때부터 5초와 물을 채운 때 중 늦은 쪽 */
    on(); PRESS(btn_espresso); PRESS(btn_espresso); finish_espresso(1); in.tray_present = 0; run(300);
    in.tray_present = 1; step(); gap(1);
    on(); PRESS(btn_espresso); PRESS(btn_espresso); finish_espresso(1); in.tray_present = 0; in.tank_level_ml = 50; run(300);
    in.tray_present = 1; run(21); in.tank_level_ml = 1500; run(29); EXPECT(out.machine_state == 2); step();
    EXPECT(out.grinder_on);
    /* 물을 기다리는 동안 스팀을 쓰고 있었으면 끝난 때부터 5초 */
    on(); PRESS(btn_espresso); PRESS(btn_espresso); finish_espresso(1); in.tank_level_ml = 50; run(100);
    PRESS(btn_steam); EXPECT(out.service_state == 2); in.tank_level_ml = 1500; run(5); PRESS(btn_steam);
    EXPECT(out.machine_state == 2); gap(1);
    /* 안전 정지 */
    on(); PRESS(btn_espresso); PRESS(btn_espresso); in.unit_at_press = 1; step(); EXPECT(!out.machine_state && !out.queue_count);
}

static unsigned long long rs = 88172645463325252ULL;
static unsigned rnd(unsigned k) { rs ^= rs << 13; rs ^= rs >> 7; rs ^= rs << 17; return (unsigned)((rs >> 11) % k); }

/* 유닛, 보일러, 물통을 흉내 내면서 무작위로 버튼을 누르고 고장을 낸다 */
static void random_run(void)
{
    static const int edge[] = {0, 1, 599, 600, 879, 880, 919, 920, 929, 930, 950, 951, 1289, 1290,
                               1299, 1300, 1301, 1450, 1451, 1600, 1601};
    int t, pos = rnd(3) ? 0 : (int)rnd(21), stuck = 0, dry = 0;
    int calm = 20 << rnd(8);      /* 클수록 사건이 드물다 */
    int32_t *b[] = {&in.btn_power, &in.btn_espresso, &in.btn_americano, &in.btn_hot_water, &in.btn_steam, &in.btn_ack,
                    &in.btn_latte, &in.btn_milk_clean, &in.btn_cancel};
    int hold = 0;
    boot();
    in.boiler_temp_dc = (int)rnd(1400);
    in.power_save_sw = rnd(3) != 0;
    for (t = 0; t < 6000; t++) {
        unsigned i;
        if (out.unit_motor && !stuck) pos += out.unit_motor == 1 ? 1 : -1;
        pos = imax(0, imin(20, pos));
        in.unit_at_home = pos == 0; in.unit_at_press = pos == 20;
        in.boiler_temp_dc += out.heater_on ? (int)rnd(out.milk_state ? 24 : 12) : -(int)rnd(out.valve_hot_water ? 8 : 2);
        if (in.boiler_temp_dc < 150) in.boiler_temp_dc = 150;
        in.flow_dml = out.pump_on && !dry ? (int)rnd(21) : 0;
        for (i = 0; i < 9; i++) *b[i] = *b[i] ? rnd(3) != 0 : !rnd(i == 8 ? 1500 : (unsigned)imin(calm, i == 0 ? 5000 : 150));
        if (hold > 0) hold--; else if (!rnd(200)) hold = 25 + (int)rnd(20);
        in.btn_descale = hold > 0;
        if (hold && rnd(4)) for (i = 0; i < 9; i++) if (i != 5) *b[i] = 0;
        if (s.descale == DS_WATER && s.state != ST_OFF && !rnd(60)) in.tank_present = !in.tank_present;
        if (!rnd((unsigned)calm * 2)) stuck = !stuck;
        if (!rnd((unsigned)calm)) dry = !dry;
        if (!rnd((unsigned)calm)) in.boiler_temp_dc = edge[rnd(21)];
        if (!rnd((unsigned)calm)) in.tank_present = !in.tank_present;
        if (!rnd((unsigned)calm)) in.tray_present = !in.tray_present;
        if (!rnd((unsigned)calm)) in.grounds_present = !in.grounds_present;
        if (!rnd((unsigned)calm)) in.tray_full = !in.tray_full;
        if (!rnd((unsigned)calm)) in.milk_present = !in.milk_present;
        if (!rnd(40)) in.milk_present = 1;
        if (!rnd(30)) in.tank_present = in.tray_present = in.grounds_present = 1;
        if (!rnd(60)) in.tray_full = 0;
        if (!rnd(100)) in.tank_level_ml = rnd(3) ? 1500 : (int)rnd(400);
        if (!rnd((unsigned)calm * 3)) in.power_save_sw = !in.power_save_sw;
        if (!rnd(300)) { in.strength = (int)rnd(5); in.two_cup_sw = (int)rnd(2); }
        if (!rnd((unsigned)calm * 20)) pos = (int)rnd(21);
        if (!rnd((unsigned)calm * 20)) in.unit_at_home = in.unit_at_press = 1;
        /* 긴 시간은 건너뛴다 */
        if (!rnd(500)) {
            if (s.ready_seen && ((s.state != ST_BUSY && s.state != ST_OFF) || s.idle_cool)) s.idle_ms = IDLE_OFF_MS - 300;
            if (s.service == SV_HOT_WATER || s.service == SV_STEAM_ON) s.service_ms = 119700;
            if (s.service == SV_STEAM_HEAT) s.service_ms = 299700;
            if (s.service == SV_STEAM_READY) s.service_ms = 179700;
            if (s.phase == PH_BREW) s.phase_ms = cups() * BREW_LIMIT_MS - 300;
            if (s.pour == POUR_ON) s.pour_ms = cups() * POUR_LIMIT_MS - 300;
            if (rinsing(s.rinse) || s.rinse == RN_OFF_WAIT) s.rinse_ms = RINSE_LIMIT_MS - 300;
            if (s.milk == MK_HEAT) s.milk_ms = 299700;
            if (s.milk == MK_FROTH && !s.valve_milk) s.milk_halt_ms = 179700;
            if (s.milk_line == ML_DIRTY)
                s.milk_dirty_ms = imax(s.milk_dirty_ms, (rnd(2) ? MILK_DIRTY_MS : MILK_STALE_MS) - 300);
            if (s.phase == PH_IDLE && !rnd(3)) s.grounds_count = (int)rnd(11);
            if (s.descale == DS_SOAK) s.descale_ms = DESCALE_SOAK_MS - 300;
            if (s.descale == DS_WATER && s.state != ST_OFF && rnd(2)) s.descale_ms = DESCALE_WAIT_LIMIT_MS - 300;
            if (s.descale == DS_FLUSH && !rnd(4)) s.descale_ms = DESCALE_FLUSH_LIMIT_MS - 300;
            if (s.descale == DS_FLUSH && rnd(2)) s.descale_dml = imax(s.descale_dml, 2900);
            if (s.queue_wait_ms) s.queue_wait_ms = QUEUE_WAIT_MS - 300;
            if (!rnd(4)) s.descale_total_dml = imax(s.descale_total_dml, 499900);
            S_FIELDS(CS)  /* 입력과 출력의 직전 값은 그대로 둔다 */
        }
        step();
    }
}

int main(int argc, char **argv)
{
    int i, never = 0, runs = 700;

    if (argc > 1) {  /* 시드. 여러 개를 동시에 돌릴 수 있다 */
        sscanf(argv[1], "%d", &i);
        rs ^= (unsigned long long)i * 0x9E3779B97F4A7C15ULL;
    }
    scenarios();
    milk_scenarios();
    powersave_scenarios();
    descale_scenarios();
    queue_scenarios();
    printf("시나리오까지 실패 %ld\n", fails);
    for (i = 0; i < runs; i++) random_run();
    for (i = 0; i < 700; i++) if (names[i] && !hits[i]) { never++; printf("조건이 한 번도 안 맞음: %s\n", names[i]); }
    for (i = 0; i < 700 && names[i]; i++) { }
    printf("주기 %ld, 검사 %d개, 안 밟은 검사 %d개, 실패 %ld\n", ticks, i, never, fails);
    return fails != 0 || never != 0;
}

/* 시험: gcc -std=c99 -Wall -Wextra controller.c test_controller.c -o /tmp/t && /tmp/t
 * 유닛은 pos 0(원위치)~20(압착)으로 흉내 내고, 펌프가 돌면 flow만큼 흐른다. */
#include "controller.h"
#include <stdio.h>
#include <string.h>

static ctrl_in_t in; static ctrl_out_t o;
static int pos, flow, fails, checks, jam;
static int dirty, fresh, was_fresh; /* 세정액이 남았는지, 내보낸 새 물 */
static int grind, water, dumped;   /* 켠 주기, 흐른 양, 압착 위치에 닿은 횟수 */
static int brewed, hot;            /* 추출 쪽, 온수 쪽으로 흐른 양 */
static int heater_off = 10;        /* 직전 주기까지 히터가 이어서 꺼져 있던 주기 수 (12.2) */

#define CK(c) do { checks++; if (!(c)) { fails++; \
    printf("FAIL %s:%d %s (state=%d svc=%d)\n", __func__, __LINE__, #c, (int)o.machine_state, (int)o.service_state); } } while (0)

/* 끌 때 헹굼 대기 */
#define WAITING (o.machine_state == 3 && !o.service_state && !o.drink_type && !o.latte_active && !o.milk_state && !o.rinse_active && !o.descale_state)

/* 정지 고장으로 켜진 채 멈춘 상태 */
#define FAULTED(n) (o.fault_code == (n) && o.machine_state == 3)

static void step(void)
{
    const int was_grinding = o.grinder_on, was_moving = o.unit_motor != 0;
    in.flow_dml = o.pump_on ? flow : 0;
    if (!jam && o.unit_motor == 1 && pos < 20 && ++pos == 20) dumped++;
    if (!jam && o.unit_motor == 2 && pos > 0) pos--;
    in.unit_at_home = pos == 0; in.unit_at_press = pos == 20;
    ctrl_step(&in, &o);
    grind += o.grinder_on; water += o.pump_on ? flow : 0;
    brewed += o.valve_brew ? flow : 0; hot += o.valve_hot_water ? flow : 0;
    /* 언제나 지켜야 하는 것 */
    CK(o.load_w == o.heater_on * 1300 + o.grinder_on * 250 + (o.unit_motor ? 200 : 0) + o.pump_on * 60);
    if (in.power_save_sw) {
        CK(o.load_w <= 1400 && !(o.heater_on && (o.grinder_on || o.unit_motor)));
        CK(!(o.grinder_on && !was_grinding) || heater_off >= 10);
        CK(!(o.unit_motor && !was_moving) || heater_off >= 10);
    }
    heater_off = o.heater_on ? 0 : heater_off + 1;
    CK(!(o.unit_motor == 1 && in.unit_at_press));
    CK(!(o.unit_motor == 2 && in.unit_at_home));
    CK(o.pump_on == (o.valve_brew || o.valve_hot_water));
    CK(!(o.valve_brew && o.valve_hot_water));
    CK(!((!in.tank_present || !in.tray_present) && o.pump_on));
    CK(!(!in.grounds_present && (o.unit_motor || o.grinder_on || (o.valve_brew && !o.rinse_active))));
    CK(o.fault_code >= 0 && o.fault_code <= 4);
    CK(!(o.fault_code >= 1 && o.fault_code <= 3) || !(o.heater_on || o.unit_motor || o.pump_on || o.grinder_on ||
        o.valve_steam || o.service_state || o.drink_type || o.rinse_active));
    CK(o.fault_code != 4 || !(o.unit_motor || o.drink_type || o.rinse_active));
    CK(o.machine_state || !(o.heater_on || o.unit_motor || o.pump_on || o.grinder_on ||
        o.valve_steam || o.need_water || o.need_tray || o.need_grounds || o.service_state || o.drink_type || o.rinse_active));
    CK(!o.drink_type || (o.machine_state == 3 && o.service_state == 0 && !o.rinse_active));
    CK(!o.rinse_active || (o.machine_state == 3 && !o.service_state && !o.valve_hot_water && !o.grinder_on));
    CK(!o.valve_milk || (o.valve_steam ? o.milk_state == 2 : (o.milk_state == 3 && o.valve_hot_water && o.pump_on)));
    CK(o.milk_state != 3 || (o.valve_milk && !o.latte_active && !o.service_state));
    CK(!o.valve_steam || o.valve_milk || o.service_state == 4);
    CK(!(o.milk_state == 1 || o.milk_state == 2) || (o.latte_active && !o.pump_on && !o.unit_motor && !o.grinder_on));
    CK(!o.latte_active || (o.machine_state == 3 && !o.drink_type && !o.service_state && !o.rinse_active && !o.valve_hot_water));
    CK(!(o.latte_active || o.milk_state || o.valve_milk) || (o.machine_state == 3 && !(o.fault_code >= 1 && o.fault_code <= 3)));
    CK(!o.descale_state || (o.machine_state == 3 && !o.grinder_on && !o.valve_brew && !o.valve_steam && !o.valve_milk &&
        !o.service_state && !o.drink_type && !o.latte_active && !o.rinse_active && !o.milk_state && !(o.fault_code >= 1 && o.fault_code <= 3)));
    CK(!(o.descale_state == 2 || o.descale_state == 3) || !o.pump_on);
    CK(!o.need_descale || o.machine_state);
    /* 세정액이 남은 동안(시작 ~ 새 물 300mL)에는 석회 제거, 고장, 꺼짐뿐이다 */
    if (o.descale_state == 1) { dirty = 1; fresh = 0; }
    if (dirty && was_fresh) fresh += in.flow_dml;
    was_fresh = o.descale_state == 4 && o.pump_on;
    if (dirty && fresh >= 3000) dirty = 0;
    CK(!dirty || o.descale_state || !o.machine_state || (o.fault_code >= 1 && o.fault_code <= 3));
    CK(!o.need_milk_clean || o.machine_state);
    CK(!(o.rinse_active && o.pump_on) || (in.unit_at_home && !o.unit_motor && o.valve_brew));
}
static void run(int n) { while (n-- > 0) step(); }
static void press(int32_t *b) { *b = 1; step(); *b = 0; }
static void boot(void)
{
    memset(&in, 0, sizeof in); memset(&o, 0, sizeof o);
    in.boiler_temp_dc = 930; in.tank_present = in.tray_present = in.grounds_present = 1;
    in.tank_level_ml = 1000; in.milk_present = 1; pos = 0; flow = 10; jam = grind = water = dumped = brewed = hot = 0; in.strength = 2;
    heater_off = 10; dirty = fresh = was_fresh = 0;
    ctrl_init(); step(); press(&in.btn_power); CK(o.machine_state == 1); step(); CK(o.machine_state == 2);
}
static int until(int st, int max) { int n = 0; while (o.machine_state != st && n < max) { step(); n++; } return n; }
static void cup(void) { press(&in.btn_espresso); CK(o.machine_state == 3); until(2, 400); CK(o.machine_state == 2); }
static void to_grind(int n) { press(&in.btn_espresso); run(n - 1); CK(o.grinder_on); }
static void to_extract(int n) { press(&in.btn_espresso); while (!o.valve_brew && o.machine_state == 3) step(); run(n - 1); CK(o.valve_brew); }

static void t_cup(void)
{
    boot(); press(&in.btn_espresso); CK(o.grinder_on); run(69); CK(o.grinder_on); step();
    CK(!o.grinder_on && o.unit_motor == 1); while (!o.pump_on) step();
    run(39); CK(o.pump_on); step(); CK(!o.pump_on && !o.valve_brew && !o.unit_motor);
    run(19); CK(!o.unit_motor); step(); CK(o.unit_motor == 2); run(19); CK(o.machine_state == 3); step();
    CK(o.machine_state == 2 && grind == 70 && water == 400);
    run(50); CK(dumped == 1 && !o.unit_motor);
}
static void t_lamps_start(void)
{
    boot(); in.tank_level_ml = 99; step(); CK(o.need_water && o.machine_state == 2);
    press(&in.btn_espresso); CK(o.machine_state == 2); step(); press(&in.btn_hot_water); CK(o.machine_state == 2);
    in.tank_level_ml = 100; step(); CK(!o.need_water && o.machine_state == 2);
    in.tray_full = 1; step(); CK(o.need_tray); press(&in.btn_espresso); CK(o.machine_state == 2);
    press(&in.btn_hot_water); CK(o.machine_state == 2);
    /* 막힌 버튼은 건너뛰고 스팀을 본다 */
    step(); in.btn_espresso = in.btn_hot_water = in.btn_steam = 1; step(); CK(o.service_state == 2);
    boot(); in.grounds_present = 0; step(); CK(!o.need_grounds); press(&in.btn_espresso); CK(o.machine_state == 2);
    press(&in.btn_hot_water); CK(o.service_state == 1);
    boot(); in.tank_present = 0; step(); CK(o.need_water); press(&in.btn_power); CK(!o.need_water && !o.machine_state);
    step(); press(&in.btn_power); CK(o.need_water);
}
static void ten(void) { boot(); for (int i = 0; i < 10; i++) { CK(!o.need_grounds); cup(); step(); } CK(o.need_grounds); }
static void t_count(void)
{
    ten(); press(&in.btn_espresso); CK(o.machine_state == 2); press(&in.btn_hot_water); CK(o.service_state == 1);
    step(); press(&in.btn_hot_water); CK(o.machine_state == 2);
    in.grounds_present = 0; run(49); CK(o.need_grounds); in.grounds_present = 1; step(); CK(o.need_grounds);
    in.grounds_present = 0; run(50); CK(o.need_grounds); in.grounds_present = 1; step(); CK(!o.need_grounds);
    ten(); press(&in.btn_power); in.grounds_present = 0; run(30); press(&in.btn_power); CK(o.need_grounds);
    run(19); in.grounds_present = 1; step(); CK(!o.need_grounds);       /* 꺼짐에서 이어서 셈 */
    /* 만드는 중에 비우면 그 잔이 1 */
    boot(); for (int i = 0; i < 9; i++) { cup(); step(); }
    to_grind(10); in.grounds_present = 0; run(60); in.grounds_present = 1; until(2, 400);
    CK(!o.need_grounds && grind == 700); step();
    for (int i = 0; i < 8; i++) { cup(); step(); } CK(!o.need_grounds); cup(); CK(o.need_grounds);
    /* 취소, 이상도 센다 */
    boot(); for (int i = 0; i < 9; i++) { cup(); step(); }
    to_grind(5); in.tank_present = 0; step(); CK(o.machine_state == 2 && o.need_grounds);
    boot(); for (int i = 0; i < 9; i++) { cup(); step(); }
    to_grind(5); in.boiler_temp_dc = 1451; step(); CK(FAULTED(2) && o.need_grounds); in.boiler_temp_dc = 930;
    press(&in.btn_ack); CK(o.machine_state == 2 && o.need_grounds);
}
static void t_cancel(void)
{
    boot(); to_grind(20); in.tank_present = 0; step(); CK(o.machine_state == 2 && !o.grinder_on && !o.unit_motor);
    step(); CK(o.unit_motor == 1); run(80); CK(!o.unit_motor && pos == 0 && dumped == 1); /* 한 번만 버림 */
    in.tank_present = 1; run(20); CK(o.machine_state == 2);
    boot(); press(&in.btn_espresso); run(80); CK(o.unit_motor == 1); in.tank_present = 0; step(); CK(o.unit_motor == 2);
    until(2, 50); CK(o.machine_state == 2 && pos == 0);
    boot(); to_extract(5); in.tank_present = 0; step(); CK(!o.pump_on && !o.valve_brew && o.machine_state == 3);
    run(19); CK(!o.unit_motor); step(); CK(o.unit_motor == 2); until(2, 50); CK(o.machine_state == 2);
    /* 취소 + 물받이 빠짐: 압력 빼기부터 멈춤 */
    boot(); to_extract(5); in.tank_present = in.tray_present = 0; run(50); CK(!o.unit_motor);
    in.tray_present = 1; run(20); CK(!o.unit_motor); step(); CK(o.unit_motor == 2);
    /* 예약 + 취소, 버리기는 다음에 켤 때 */
    boot(); to_grind(5); press(&in.btn_power); CK(o.machine_state == 3); in.tank_present = 0; step(); CK(!o.machine_state);
    run(5); press(&in.btn_power); step(); CK(o.unit_motor == 1);
    /* 유닛 기다리기에서 취소: 세지 않고 정리는 이어짐 */
    boot(); press(&in.btn_power); pos = 15; step(); press(&in.btn_power); step(); press(&in.btn_espresso);
    CK(o.machine_state == 3 && o.unit_motor == 2 && !o.grinder_on);
    in.tank_present = 0; step(); CK(o.machine_state == 2 && o.unit_motor == 2); run(30); CK(pos == 0 && !grind);
}
static void t_pause(void)
{
    int k; int32_t *c[2] = { &in.tray_present, &in.grounds_present };
    /* 어느 시점에 멈춰도 결과가 같다 */
    for (k = 0; k < 2; k++) for (int at = 1; at < 171; at++) {
        boot(); press(&in.btn_espresso); run(at - 1); CK(o.machine_state == 3);
        *c[k] = 0; step(); CK(o.machine_state == 3 && !o.unit_motor && !o.pump_on && !o.grinder_on && !o.valve_brew);
        run(30); CK(o.machine_state == 3); press(&in.btn_power); CK(o.machine_state == 3);
        *c[k] = 1; int n = until(0, 400);
        CK(o.machine_state == 0 && grind == 70 && water == 700 && pos == 0 && dumped == 1);
        CK(at + n >= 200 && at + n <= 202);     /* 끄기 예약: 헹굼 30주기 포함 */
    }
    boot(); to_extract(5); in.tray_present = 0; run(3); in.tank_present = 0; step(); in.tank_present = 1;
    in.tray_present = 1; until(2, 100); CK(o.machine_state == 2 && water == 50);
    boot(); to_grind(5); in.tank_level_ml = 50; in.tray_full = 1; until(2, 400); CK(water == 400 && o.need_tray && o.need_water);
    boot(); to_grind(5); in.tray_present = 0; run(3); in.boiler_temp_dc = 1451; step(); CK(FAULTED(2));
}
static void t_dry(void)
{
    boot(); to_extract(5); flow = 0; run(29); CK(o.pump_on); step(); CK(FAULTED(3));
    boot(); to_extract(5); flow = 0; in.tank_level_ml = 0; run(29); CK(o.pump_on); step(); CK(FAULTED(3));
    boot(); to_extract(5); flow = 0; run(29); in.tank_present = 0; step(); CK(!o.fault_code && !o.pump_on); /* 물통이 빠지면 취소 */
    until(2, 60); CK(o.machine_state == 2 && !o.fault_code);
    boot(); to_extract(5); flow = 0; run(20); in.tray_present = 0; run(5); in.tray_present = 1; step(); CK(o.pump_on);
    run(29); CK(o.pump_on); step(); CK(FAULTED(3));                /* 연속 수는 처음부터 */
    boot(); to_extract(5); flow = 0; run(29); flow = 1; step(); flow = 0; run(29); CK(o.pump_on); step(); CK(FAULTED(3));
    boot(); flow = 0; press(&in.btn_hot_water); run(29); CK(o.pump_on); step(); CK(FAULTED(3));
    boot(); press(&in.btn_hot_water); in.tray_full = 1; in.tank_level_ml = 10; in.grounds_present = 0; until(2, 300); CK(water == 2000);
    boot(); press(&in.btn_hot_water); in.tray_present = 0; step(); CK(o.machine_state == 2 && !o.pump_on);
    boot(); press(&in.btn_hot_water); in.tank_present = 0; step(); CK(o.machine_state == 2 && !o.pump_on);
}
static void cool(void) { boot(); press(&in.btn_steam); in.boiler_temp_dc = 1300; step(); CK(o.service_state == 3); step();
    press(&in.btn_steam); CK(o.valve_steam); step(); press(&in.btn_steam); CK(o.service_state == 5); }
static void t_cool(void)
{
    cool(); CK(o.pump_on); in.tray_full = 1; step(); CK(!o.pump_on && o.service_state == 5); in.tray_full = 0; step(); CK(o.pump_on);
    in.tank_level_ml = 99; step(); CK(!o.pump_on); in.tank_level_ml = 100; step(); CK(o.pump_on);
    flow = 0; run(29); CK(o.pump_on); step(); CK(FAULTED(3));
    /* 물 부족으로 멈췄다가 다시 흘리면 처음부터 센다 */
    cool(); flow = 0; run(28); in.tank_level_ml = 0; run(5); in.tank_level_ml = 500; step(); CK(o.pump_on); run(29); CK(o.pump_on); step(); CK(FAULTED(3));
    /* 물통 없이 스팀 가능, 켤 때 뜨거우면 식히기 */
    boot(); in.tank_present = in.tray_present = in.grounds_present = 0; press(&in.btn_steam); CK(o.service_state == 2);
    boot(); press(&in.btn_power); in.boiler_temp_dc = 1200; step(); press(&in.btn_power); step(); CK(o.service_state == 5);
    in.boiler_temp_dc = 951; step(); CK(o.machine_state == 3); in.boiler_temp_dc = 950; step(); CK(o.machine_state == 2);
}
static void t_clean_hold(void)
{
    boot(); to_grind(5); in.tank_present = 0; step(); in.grounds_present = 0; run(60); CK(!o.unit_motor && pos == 0);
    in.grounds_present = 1; step(); CK(o.unit_motor == 1); run(8); in.grounds_present = 0; step(); CK(!o.unit_motor);
    run(150); CK(o.machine_state == 2); in.grounds_present = 1; step(); CK(o.unit_motor == 1); run(60); CK(pos == 0 && dumped == 1);
    /* 버리는 중 누른 커피는 정리 뒤 시작 */
    boot(); to_grind(5); in.tank_present = 0; step(); in.tank_present = 1; press(&in.btn_espresso);
    CK(o.machine_state == 3 && !o.grinder_on && o.unit_motor == 1); until(2, 400); CK(grind == 75 && dumped == 2);
    boot(); press(&in.btn_espresso); jam = 1; run(69 + 260); CK(o.drink_type == 1); step(); CK(o.machine_state == 2 && o.fault_code == 4);
}
static void t_heater(void)
{
    boot(); in.boiler_temp_dc = 920; step(); CK(!o.heater_on); in.boiler_temp_dc = 919; step(); CK(o.heater_on);
    in.boiler_temp_dc = 929; step(); CK(o.heater_on); in.boiler_temp_dc = 930; step(); CK(!o.heater_on);
    to_grind(3); in.tray_present = 0; in.boiler_temp_dc = 920; step(); CK(!o.heater_on);
    in.boiler_temp_dc = 919; step(); CK(o.heater_on); in.boiler_temp_dc = 930; step(); CK(!o.heater_on);
}
/* 아메리카노를 시작해 온수 더하기(⑥)의 n번째 주기까지 */
static void to_add(int n) { press(&in.btn_americano); while (!o.valve_hot_water && o.machine_state == 3) step(); run(n - 1); CK(o.valve_hot_water); }
static void t_amounts(void)
{
    static const int g[5] = { 70, 50, 70, 90, 70 };
    for (int am = 0; am < 2; am++) for (int two = 0; two < 2; two++) for (int st = 0; st < 5; st++) {
        boot(); in.strength = st; in.two_cup_sw = two;
        press(am ? &in.btn_americano : &in.btn_espresso); CK(o.drink_type == 1 + am);
        in.strength = 3; in.two_cup_sw = !two;                  /* 시작한 뒤에는 영향 없음 */
        until(2, 1000); CK(o.machine_state == 2 && dumped == 1 && pos == 0);
        CK(grind == (two ? 100 : g[st]) && brewed == 400 * (two + 1) && hot == am * 1200 * (two + 1));
    }
    /* 복귀와 온수는 2초 뒤 같은 주기에 시작, 온수가 나중에 끝남 */
    boot(); in.tank_level_ml = 160; press(&in.btn_americano); while (!o.valve_brew) step(); while (o.valve_brew) step();
    run(19); CK(!o.unit_motor && !o.pump_on); step(); CK(o.unit_motor == 2 && o.valve_hot_water);
    run(19); CK(o.unit_motor == 2); step(); CK(!o.unit_motor && o.pump_on);
    press(&in.btn_hot_water); press(&in.btn_americano); CK(o.valve_hot_water);
    pos = 1; step(); CK(!o.unit_motor); pos = 0;                /* 끝난 복귀는 다시 하지 않는다 */
    run(96); CK(o.pump_on && hot == 1200); step(); CK(o.machine_state == 2 && !o.pump_on && !o.need_water);
    /* 온수가 먼저 끝남 */
    boot(); to_add(1); jam = 1; flow = 20; run(65); CK(!o.pump_on && o.unit_motor == 2 && o.drink_type == 2);
    in.tank_present = 0; step(); CK(o.unit_motor == 2); jam = 0; until(2, 40); CK(o.machine_state == 2);
    /* ⓪: 잔 수는 누를 때, 농도는 분쇄 시작 때 */
    boot(); press(&in.btn_power); pos = 15; step(); press(&in.btn_power); step(); in.strength = 1;
    press(&in.btn_espresso); CK(!o.grinder_on && o.drink_type == 1); in.two_cup_sw = 1; in.strength = 3;
    until(2, 600); CK(grind == 90 && brewed == 400);
    /* 순서 */
    boot(); in.btn_americano = in.btn_hot_water = in.btn_steam = 1; step(); CK(o.drink_type == 2);
    boot(); in.btn_americano = in.btn_espresso = 1; step(); CK(o.drink_type == 1);
}
static void t_short_water(void)
{
    for (int two = 0; two < 2; two++) {
        boot(); in.two_cup_sw = two; in.tank_level_ml = 160 * (two + 1) - 1;
        press(&in.btn_americano); CK(o.need_water && o.machine_state == 2);
        in.tank_level_ml = 1000; run(49); CK(o.need_water); step(); CK(!o.need_water && o.machine_state == 2);
        in.tank_level_ml = 160 * (two + 1); press(&in.btn_americano); CK(o.drink_type == 2 && !o.need_water);
    }
    boot(); in.tank_level_ml = 120; press(&in.btn_americano); run(20); press(&in.btn_americano);
    run(49); CK(o.need_water); step(); CK(!o.need_water);       /* 다시 세기 */
    press(&in.btn_americano); step(); press(&in.btn_espresso); CK(o.drink_type == 1 && o.need_water);
    run(47); CK(o.need_water); step(); CK(!o.need_water);
    boot(); in.tank_level_ml = 120; press(&in.btn_americano); press(&in.btn_power); step(); press(&in.btn_power); CK(o.machine_state == 1 && !o.need_water);
    /* 앞선 버튼을 받았거나 온도로 무시되면 켜지 않는다. 막혀 있어도 켠다 */
    boot(); in.tank_level_ml = 120; in.btn_espresso = in.btn_americano = 1; step(); CK(o.drink_type == 1 && !o.need_water);
    boot(); in.tank_level_ml = 120; in.boiler_temp_dc = 879; press(&in.btn_americano); CK(o.machine_state == 1 && !o.need_water);
    boot(); in.tank_level_ml = 120; in.tray_full = 1; press(&in.btn_americano); CK(o.need_water && o.need_tray);
    boot(); in.tank_level_ml = 120; in.btn_americano = in.btn_hot_water = 1; step(); CK(o.service_state == 1 && o.need_water);
    boot(); in.tank_present = 0; press(&in.btn_americano); CK(o.need_water); in.tank_present = 1; step(); CK(!o.need_water);
}
static void t_americano_cancel(void)
{
    /* ③, ④에서 취소: 온수 없음 */
    boot(); press(&in.btn_americano); while (!o.valve_brew) step(); in.tank_present = 0; step(); CK(!o.pump_on);
    in.tank_present = 1; until(2, 100); CK(!hot && o.machine_state == 2 && pos == 0);
    for (int at = 1; at <= 20; at++) {
        boot(); press(&in.btn_americano); while (!o.valve_brew) step(); while (o.valve_brew) step();
        run(at - 1); in.tank_present = 0; step(); in.tank_present = 1;
        CK(at + until(2, 100) == 40); CK(!hot && pos == 0);
    }
    /* ⑤+⑥, ⑥만 */
    boot(); to_add(5); in.tank_present = 0; step(); CK(!o.pump_on && o.unit_motor == 2 && o.drink_type == 2);
    in.tank_present = 1; until(2, 50); CK(hot == 50 && pos == 0);
    boot(); to_add(5); in.tank_present = in.tray_present = 0; run(30); CK(!o.unit_motor && o.drink_type == 2);
    in.tray_present = 1; step(); CK(o.unit_motor == 2 && !o.pump_on); until(2, 50); CK(o.machine_state == 2);
    boot(); to_add(40); in.tank_present = in.tray_present = in.grounds_present = 0; step(); CK(o.machine_state == 2);
    boot(); to_add(40); press(&in.btn_power); CK(o.pump_on); in.tank_present = 0; step(); CK(WAITING); run(599); CK(WAITING); step(); CK(!o.machine_state);
    /* 바닥남, 물 안 나옴, 지연 */
    boot(); to_add(40); flow = 0; in.tank_level_ml = 0; run(29); CK(o.pump_on); step(); CK(FAULTED(3));
    for (int two = 0; two < 2; two++) {
        int n = 1200 * (two + 1), v = 0, k;
        /* 0.5초마다 1만 흐름: 물 안 나옴은 아니고 지연 */
        boot(); in.two_cup_sw = two; press(&in.btn_americano); while (!o.valve_brew) step();
        flow = 0; for (k = 1; o.pump_on && k < 9999; k++) { flow = k % 5 == 0; step(); }
        CK(k - 1 == n / 2 && o.drink_type == 2 && !o.fault_code); until(2, 100); CK(!hot && pos == 0);
        boot(); in.two_cup_sw = two; to_add(1);
        for (k = 1; o.pump_on && k < 9999; k++) { flow = k % 5 == 0; v += flow; step(); }
        CK(k - 1 == n * 3 / 2 && v < n && o.machine_state == 2 && !o.fault_code);
    }
}
static void t_americano_pause(void)
{
    int32_t *c[2] = { &in.tray_present, &in.grounds_present };
    boot(); press(&in.btn_americano); int total = until(2, 1000);
    for (int k = 0; k < 2; k++) for (int at = 1; at <= total; at++) {
        boot(); press(&in.btn_americano); run(at - 1); CK(o.drink_type == 2);
        *c[k] = 0; step(); CK(o.drink_type == 2 && !o.unit_motor && !o.pump_on && !o.grinder_on);
        in.strength = 3; run(20); press(&in.btn_power); *c[k] = 1; int n = until(0, 1000);
        CK(o.machine_state == 0 && grind == 70 && brewed == 700 && hot == 1200 && pos == 0 && dumped == 1);
        CK(at + n >= total + 30 && at + n <= total + 32);  /* 헹굼 포함 */
    }
}
static void t_two_count(void)
{
    boot(); in.two_cup_sw = 1; for (int i = 0; i < 4; i++) { cup(); step(); }
    in.two_cup_sw = 0; cup(); CK(!o.need_grounds); step();       /* 9 */
    in.two_cup_sw = 1; press(&in.btn_americano); CK(o.drink_type == 2); while (o.machine_state == 3) { CK(!o.need_grounds); step(); }
    CK(o.need_grounds); press(&in.btn_americano); CK(o.machine_state == 2);
    boot(); in.two_cup_sw = 1; for (int i = 0; i < 4; i++) { cup(); step(); }
    to_grind(5); in.tank_present = 0; step(); CK(o.need_grounds);  /* 취소한 2잔도 2 */
}
/* 차가운 채로 켜서 예열이 끝난 주기까지 */
static void cold(int temp)
{
    boot(); press(&in.btn_power); CK(!o.machine_state); in.boiler_temp_dc = temp; step();
    press(&in.btn_power); CK(o.machine_state == 1); water = brewed = 0;
}
static void t_start_rinse(void)
{
    int32_t *c[2] = { &in.tank_present, &in.tray_present };
    cold(599); run(5); CK(o.machine_state == 1); in.boiler_temp_dc = 930; step();
    CK(o.rinse_active && o.valve_brew); run(29); CK(o.valve_brew); step(); CK(o.machine_state == 2 && brewed == 300);
    in.boiler_temp_dc = 870; step(); CK(o.machine_state == 1); in.boiler_temp_dc = 930; step(); CK(o.machine_state == 2);
    press(&in.btn_power); CK(!o.machine_state);                    /* 안 뽑았으면 바로 꺼짐 */
    cold(600); in.boiler_temp_dc = 500; run(3); in.boiler_temp_dc = 930; step(); CK(o.machine_state == 2 && !water);
    /* 헹구다 식으면 예열 중, 다시 헹구지 않음 */
    cold(200); in.boiler_temp_dc = 930; step(); in.boiler_temp_dc = 870; run(29); CK(o.rinse_active); step(); CK(o.machine_state == 1);
    in.boiler_temp_dc = 930; step(); CK(o.machine_state == 2);
    /* 헹굴 수 없으면 1로 끝없이 기다림 */
    cold(200); in.tank_level_ml = 99; in.boiler_temp_dc = 930; run(20000); CK(o.machine_state == 1 && !o.rinse_active);
    press(&in.btn_steam); press(&in.btn_hot_water); CK(o.machine_state == 1);
    in.boiler_temp_dc = 919; step(); CK(o.heater_on); in.boiler_temp_dc = 879; step(); in.tank_level_ml = 100; step();
    CK(o.machine_state == 1 && !o.rinse_active); in.boiler_temp_dc = 930; step(); CK(o.valve_brew);
    press(&in.btn_power); CK(!o.machine_state);                    /* 켤 때 헹굼 중 전원 */
    /* 어디서 빠져도 합쳐서 30mL, 100mL 밑이나 만수는 끝까지 */
    for (int k = 0; k < 2; k++) for (int at = 1; at <= 30; at++) {
        cold(200); in.boiler_temp_dc = 930; run(at); CK(o.rinse_active); *c[k] = 0; step();
        if (at == 30) CK(o.machine_state == 2); else CK(o.machine_state == 1 && !o.pump_on);
        run(30); *c[k] = 1; step(); until(2, 100); CK(o.machine_state == 2 && brewed == 300);
    }
    cold(200); in.boiler_temp_dc = 930; run(5); in.tank_level_ml = 50; in.tray_full = 1; in.grounds_present = 0;
    in.strength = 3; in.two_cup_sw = 1; until(2, 100); CK(brewed == 300);
    /* 유닛이 돌아온 다음 흘린다. 통이 빠져 정리를 못 하면 기다린다 */
    cold(200); pos = 10; in.boiler_temp_dc = 930; step(); CK(o.rinse_active && !o.pump_on && o.unit_motor == 2);
    in.grounds_present = 0; step(); CK(o.machine_state == 1 && !o.unit_motor); run(50); CK(o.machine_state == 1);
    in.grounds_present = 1; step(); CK(o.rinse_active && o.unit_motor == 2); until(2, 100); CK(brewed == 300 && pos == 0);
    /* 95도 넘게 식힌 물은 헹굼에 넣지 않는다 */
    cold(200); in.boiler_temp_dc = 1000; run(10); CK(o.service_state == 5 && o.pump_on);
    in.boiler_temp_dc = 950; step(); CK(o.rinse_active && o.valve_brew); until(2, 100); CK(brewed == 300);
}
static void t_rinse_faults(void)
{
    int k;
    cold(200); in.boiler_temp_dc = 930; flow = 0; run(30); CK(o.pump_on); step(); CK(FAULTED(3));
    /* 해제하면 예열 중을 거쳐 헹군다 */
    flow = 10; press(&in.btn_ack); CK(o.machine_state == 1 && !o.fault_code); step(); CK(o.rinse_active); until(2, 40); CK(brewed == 300);
    /* 도중에 끊기면 남은 양만 */
    cold(200); in.boiler_temp_dc = 930; run(11); in.boiler_temp_dc = 0; step(); CK(FAULTED(1)); in.boiler_temp_dc = 930; run(5);
    press(&in.btn_ack); until(2, 100); CK(brewed == 300);
    cold(200); in.boiler_temp_dc = 930; run(30); in.boiler_temp_dc = 0; step(); in.boiler_temp_dc = 930; press(&in.btn_ack); until(2, 9); CK(brewed == 300 && o.machine_state == 2);
    /* 너무 느리면 다 헹군 것으로 본다 */
    cold(200); in.boiler_temp_dc = 930; step(); for (k = 1; o.rinse_active && k < 999; k++) { flow = k % 5 == 0; step(); }
    CK(k - 1 == 450 && o.machine_state == 2 && !o.fault_code);
    boot(); press(&in.btn_hot_water); for (k = 1; o.pump_on && k < 9999; k++) { flow = k % 5 == 0; step(); } CK(k - 1 == 3000 && o.machine_state == 2 && !o.fault_code);
}
static void t_off_rinse(void)
{
    boot(); cup(); water = 0; press(&in.btn_power); CK(o.rinse_active && o.valve_brew);
    press(&in.btn_power); press(&in.btn_espresso); CK(o.rinse_active); run(27); CK(o.rinse_active); step(); CK(!o.machine_state && water == 300);
    step(); press(&in.btn_power); step(); CK(o.machine_state == 2); press(&in.btn_power); CK(!o.machine_state);  /* 기억은 지워짐 */
    /* 온수만 쓴 경우, 온수 도중에 끈 경우 */
    boot(); press(&in.btn_hot_water); press(&in.btn_power); CK(!o.machine_state);
    boot(); cup(); press(&in.btn_hot_water); run(5); brewed = 0; press(&in.btn_power); CK(o.rinse_active && !o.valve_hot_water); until(0, 100); CK(brewed == 300);
    /* 추출 전 취소는 뽑은 것이 아니고, 추출 중 취소는 뽑은 것 */
    boot(); to_grind(5); in.tank_present = 0; step(); in.tank_present = 1; press(&in.btn_power); CK(!o.machine_state);
    boot(); to_extract(2); in.tank_present = 0; step(); until(2, 100); in.tank_present = 1; press(&in.btn_power); CK(o.rinse_active);
    /* 60초 대기: 600번째에 풀리면 헹구고, 아니면 꺼짐. 물통이 다시 빠지면 새로 센다 */
    for (int late = 0; late < 2; late++) {
        boot(); cup(); in.tray_full = 1; press(&in.btn_power); CK(WAITING); press(&in.btn_power); run(598); CK(WAITING);
        in.tray_full = late; step(); CK(late ? !o.machine_state : o.rinse_active);
    }
    in.tray_full = 0; boot(); cup(); brewed = 0; in.tank_present = 0; press(&in.btn_power); run(500); in.tank_present = 1; step(); CK(o.rinse_active);
    run(9); in.tank_present = 0; step(); CK(WAITING); run(599); CK(WAITING); in.tank_present = 1; step(); until(0, 100); CK(brewed == 300);
    /* 정리 중에 끔: 취소한 원두를 버린 다음 흘린다 */
    boot(); cup(); to_grind(5); in.tank_present = 0; step(); in.tank_present = 1; run(20); press(&in.btn_power);
    CK(o.rinse_active && !o.pump_on && o.unit_motor); until(0, 200); CK(pos == 0 && dumped == 2);
    /* 정리의 모든 시점에서 (모터 방향 규칙은 step이 본다) */
    for (int at = 0; at < 45; at++) { boot(); cup(); to_grind(5); in.tank_present = 0; step(); in.tank_present = 1; run(at);
        brewed = 0; press(&in.btn_power); until(0, 200); CK(brewed == 300 && pos == 0 && dumped == 2); }
    /* 스팀으로 뜨거우면 식히고 헹군다 */
    boot(); cup(); press(&in.btn_steam); in.boiler_temp_dc = 1300; step(); step(); press(&in.btn_steam); CK(o.valve_steam); brewed = 0;
    press(&in.btn_power); CK(o.service_state == 5 && o.valve_hot_water && !o.valve_steam); step(); press(&in.btn_power); CK(o.service_state == 5 && !o.heater_on);
    in.tank_level_ml = 50; run(2000); CK(o.service_state == 5 && !o.pump_on); in.boiler_temp_dc = 951; step(); CK(o.service_state == 5);
    in.boiler_temp_dc = 950; step(); CK(WAITING); run(599); CK(WAITING); in.tank_level_ml = 100; step(); CK(o.rinse_active);
    until(0, 100); CK(brewed == 300);
    cool(); press(&in.btn_power); CK(!o.machine_state);
}
static void t_auto_off(void)
{
    boot(); run(17999); CK(o.machine_state == 2); step(); CK(!o.machine_state);
    boot(); cup(); run(17999); CK(o.machine_state == 2); press(&in.btn_espresso); CK(o.rinse_active); until(0, 100); CK(!o.machine_state);
    /* 막힌 버튼과 예열 복귀는 사용이 아님, 온수는 사용 */
    boot(); in.grounds_present = 0; run(9000); press(&in.btn_espresso); in.boiler_temp_dc = 870; run(10); in.boiler_temp_dc = 930; run(8988);
    CK(o.machine_state == 2); step(); CK(!o.machine_state);
    boot(); run(17000); press(&in.btn_hot_water); CK(o.service_state == 1); until(2, 300); run(17999); CK(o.machine_state == 2); step(); CK(!o.machine_state);
    /* 스팀은 식히기에 들어간 때부터 */
    cool(); run(100); in.boiler_temp_dc = 930; run(17899); CK(o.machine_state == 2); step(); CK(!o.machine_state);
    /* 일시 정지 중에는 꺼지지 않음 */
    boot(); to_grind(5); in.grounds_present = 0; run(20000); CK(o.drink_type == 1); in.grounds_present = 1; until(2, 400); CK(o.machine_state == 2 && grind == 70);
}
/* 7.1, 7.6 온도 고장의 경계와 해제 */
static void t_temp_fault(void)
{
    static const int v[8][2] = { {1,0}, {0,1}, {-100,1}, {1450,0}, {1451,2}, {1600,2}, {1601,1}, {2000,1} };
    for (int k = 0; k < 8; k++) {
        boot(); in.boiler_temp_dc = v[k][0]; step(); CK(o.fault_code == v[k][1]);
        boot(); press(&in.btn_power); in.boiler_temp_dc = v[k][0]; step(); CK(!o.fault_code);      /* 꺼짐: 보지 않음 */
        press(&in.btn_power); CK(o.fault_code == v[k][1] && o.machine_state == (v[k][1] ? 3 : 1) && (!v[k][1] || !o.heater_on));
    }
    boot(); in.boiler_temp_dc = 1500; step(); in.boiler_temp_dc = 1700; step(); CK(FAULTED(2));
    press(&in.btn_ack); CK(FAULTED(1)); in.boiler_temp_dc = 1500; step(); CK(FAULTED(1)); press(&in.btn_ack); CK(FAULTED(2));
    in.boiler_temp_dc = 1450; run(50); CK(FAULTED(2)); press(&in.btn_ack); CK(FAULTED(2));
    in.boiler_temp_dc = 1301; step(); press(&in.btn_ack); CK(FAULTED(2)); in.boiler_temp_dc = 1300; run(5); CK(FAULTED(2)); press(&in.btn_ack); CK(!o.fault_code && o.service_state == 5 && o.pump_on);
    in.boiler_temp_dc = 950; step(); CK(o.machine_state == 2);
    boot(); in.boiler_temp_dc = 1500; step(); in.boiler_temp_dc = 879; press(&in.btn_ack); CK(o.machine_state == 1 && o.heater_on);
    /* 130도 기준은 과열에만 쓴다 */
    boot(); in.boiler_temp_dc = 1700; step(); in.boiler_temp_dc = 1450; press(&in.btn_ack); CK(!o.fault_code && o.service_state == 5);
    boot(); flow = 0; press(&in.btn_hot_water); run(30); CK(FAULTED(3)); in.boiler_temp_dc = 1450; press(&in.btn_ack); CK(!o.fault_code && o.service_state == 5);
    /* 누르고 있던 확인 버튼은 누름이 아니다. 고장이 없을 때는 무시 */
    boot(); in.btn_ack = 1; run(3); in.boiler_temp_dc = 0; step(); in.boiler_temp_dc = 930; run(3); CK(FAULTED(1));
    in.btn_ack = 0; step(); press(&in.btn_ack); CK(o.machine_state == 2);
    /* 막 난 고장은 같은 주기의 확인으로 지우지 않는다 */
    boot(); in.boiler_temp_dc = 0; press(&in.btn_ack); CK(FAULTED(1));
    boot(); in.tank_present = in.tray_present = 0; in.boiler_temp_dc = 0; step(); CK(FAULTED(1) && o.need_water && o.need_tray);
    /* 스팀 중 */
    boot(); press(&in.btn_steam); in.boiler_temp_dc = 1300; step(); step(); press(&in.btn_steam); CK(o.valve_steam);
    in.boiler_temp_dc = 1451; step(); CK(FAULTED(2) && !o.valve_steam);
    /* 5초 물 보충 표시는 이어지지 않는다 */
    boot(); in.tank_level_ml = 120; press(&in.btn_americano); CK(o.need_water); in.boiler_temp_dc = 0; step(); CK(!o.need_water);
    in.boiler_temp_dc = 930; press(&in.btn_ack); CK(o.machine_state == 2 && !o.need_water);
}
/* 7.6 커피의 모든 주기에서 고장이 났다가 해제 */
static void t_fault_in_brew(void)
{
    for (int am = 0; am < 2; am++) for (int at = 1; at <= (am ? 280 : 170); at++) {
        boot(); in.two_cup_sw = 1; press(am ? &in.btn_americano : &in.btn_espresso); in.two_cup_sw = 0; run(at - 1); CK(o.drink_type == 1 + am);
        int ph = o.grinder_on ? 1 : o.unit_motor == 1 ? 2 : o.valve_brew ? 3 : o.unit_motor == 2 ? 5 : o.valve_hot_water ? 6 : 4;
        int h = hot, p, n;
        in.boiler_temp_dc = 1500; step(); CK(FAULTED(2)); p = pos; run(30); CK(pos == p);
        in.boiler_temp_dc = 930; press(&in.btn_ack); CK(!o.fault_code && hot == h);
        if (ph == 1 || ph == 6) CK(o.machine_state == 2); else CK(o.drink_type == 1 + am);
        if (ph == 3 || ph == 4) { run(19); CK(!o.unit_motor && o.drink_type); step(); CK(o.unit_motor == 2 && !o.pump_on); }
        n = until(2, 60); CK(o.machine_state == 2 && n < 60); run(100); CK(pos == 0 && dumped == (ph != 2 || p == 20) && hot == h);  /* ②에서는 압착까지 가지 않고 돌아온다 */
        /* 2잔을 한 번만 셈: 2 + 7 = 9에서는 안 켜지고 10에서 켜진다 */
        if (at % 23 == 0) { for (int i = 0; i < 7; i++) { cup(); step(); } CK(!o.need_grounds); cup(); CK(o.need_grounds); }
    }
    /* 마무리하는 중 또 고장이 나도 다시 세지 않는다. 뜨거우면 마친 뒤 식힌다 */
    boot(); to_extract(5); in.boiler_temp_dc = 0; step(); in.boiler_temp_dc = 1000; press(&in.btn_ack); CK(o.drink_type == 1); run(5);
    in.boiler_temp_dc = 0; step(); in.boiler_temp_dc = 1000; press(&in.btn_ack); run(19); CK(!o.unit_motor); step(); CK(o.unit_motor == 2);
    run(20); CK(o.service_state == 5); in.boiler_temp_dc = 930; step(); CK(o.machine_state == 2);
    for (int i = 0; i < 8; i++) { step(); cup(); } CK(!o.need_grounds); step(); cup(); CK(o.need_grounds);
    /* 껐다 켜면 단계는 잊고 유닛 정리로 돌려놓는다 */
    boot(); to_extract(5); flow = 0; run(30); CK(FAULTED(3)); flow = 10; in.tank_level_ml = 0; press(&in.btn_power); CK(!o.machine_state && !o.fault_code);
    step(); press(&in.btn_ack); step(); press(&in.btn_power); CK(FAULTED(3)); run(9); CK(FAULTED(3)); press(&in.btn_ack); CK(o.machine_state == 1);
    step(); CK(o.machine_state == 2); run(19); CK(!o.unit_motor); step(); CK(o.unit_motor == 2); run(30); CK(pos == 0);
}
/* 7.3 재시도 시간표: 모터를 켠 첫 주기부터 k번째(0부터) 출력 */
static int sched(int k, int dir) { int r = k % 90; return k >= 260 ? 0 : r < 80 ? dir : 3 - dir; }
static void t_retry(void)
{
    int k;
    /* 압착: 원위치에 붙어 있으면 빼는 동안 모터가 서 있다. 중간에 걸리면 돈다 */
    for (int mid = 0; mid < 2; mid++) {
        boot(); press(&in.btn_espresso); run(70); CK(o.unit_motor == 1); if (mid) { run(5); } jam = 1;
        for (k = mid ? 6 : 1; k < 260; k++) { step(); int m = sched(k, 1); CK(o.unit_motor == (m == 2 && !mid ? 0 : m) && o.drink_type == 1 && !o.fault_code); }
        step(); CK(o.fault_code == 4 && o.machine_state == 2);
    }
    /* 복귀: 아메리카노의 온수는 계속 */
    boot(); to_add(1); jam = 1; for (k = 1; k < 120; k++) { step(); CK(o.unit_motor == (sched(k, 2) == 1 && in.unit_at_press ? 0 : sched(k, 2)) && o.valve_hot_water); }
    for (; k < 260; k++) { step(); CK(o.unit_motor == (sched(k, 2) == 1 && in.unit_at_press ? 0 : sched(k, 2)) && !o.pump_on && o.drink_type == 2); }
    step(); CK(o.fault_code == 4 && o.machine_state == 2);
    /* 마지막 순간에 도착하면 고장이 아니다 */
    for (int late = 0; late < 3; late++) {
        static const int end[3] = { 80, 170, 260 };
        boot(); press(&in.btn_espresso); run(70); jam = 1; run(end[late] - 1); CK(o.unit_motor == 1);
        pos = 20; step(); CK(o.valve_brew && !o.fault_code); jam = 0; until(2, 200); CK(o.machine_state == 2 && !o.fault_code);
    }
    /* 두 번째 시도에 성공 */
    boot(); press(&in.btn_espresso); run(70); jam = 1; run(95); jam = 0; until(2, 300); CK(o.machine_state == 2 && brewed == 400 && !o.fault_code);
    /* 멈추면 그 구간을 처음부터, 뺀 횟수는 유지 */
    boot(); press(&in.btn_espresso); run(70); jam = 1; run(130); in.tray_present = 0; run(200); CK(!o.fault_code && o.drink_type == 1);
    in.tray_present = 1; step(); CK(o.unit_motor == 1); run(79); CK(o.unit_motor == 1); step(); CK(!o.unit_motor); run(9); CK(!o.unit_motor);
    step(); CK(o.unit_motor == 1); run(79); CK(!o.fault_code); step(); CK(o.fault_code == 4);
    /* 압착에 걸려 있다가 취소하면 복귀는 새 이동 */
    boot(); press(&in.btn_espresso); run(75); jam = 1; run(220); in.tank_present = 0; step(); CK(o.unit_motor == 2);
    run(79); CK(o.unit_motor == 2); step(); CK(o.unit_motor == 1 && !o.fault_code); jam = 0; until(2, 60); CK(o.machine_state == 2 && pos == 0);
}
/* 7.5 */
static void jam_ready(void) { boot(); press(&in.btn_espresso); run(75); jam = 1; run(255); CK(o.fault_code == 4 && o.machine_state == 2); }
static void t_jam(void)
{
    jam_ready(); step(); press(&in.btn_espresso); CK(o.machine_state == 2); press(&in.btn_americano); CK(o.machine_state == 2);
    in.boiler_temp_dc = 919; step(); CK(o.heater_on); in.boiler_temp_dc = 879; step(); CK(o.machine_state == 1 && o.fault_code == 4);
    in.boiler_temp_dc = 930; step(); CK(o.machine_state == 2 && o.fault_code == 4);
    press(&in.btn_hot_water); CK(o.service_state == 1); until(2, 300); CK(hot == 2000 && o.fault_code == 4);
    press(&in.btn_steam); in.boiler_temp_dc = 1300; step(); step(); press(&in.btn_steam); CK(o.valve_steam && o.fault_code == 4); step();
    press(&in.btn_steam); CK(o.service_state == 5 && o.pump_on); in.boiler_temp_dc = 930; step(); CK(o.machine_state == 2);
    /* 정지 고장이 겹치면 하나씩 해제 */
    in.boiler_temp_dc = 0; step(); CK(FAULTED(1)); in.boiler_temp_dc = 930; press(&in.btn_ack); CK(o.fault_code == 4 && o.machine_state == 2);
    step(); jam = 0; in.btn_espresso = 1; press(&in.btn_ack); in.btn_espresso = 0; CK(!o.fault_code && o.unit_motor == 2 && o.machine_state == 2 && !o.drink_type);
    run(30); CK(pos == 0); run(60); step(); cup();
    /* 해제해도 안 풀리면 다시 걸림 */
    jam_ready(); step(); press(&in.btn_ack); CK(!o.fault_code && o.unit_motor == 2); run(259); CK(!o.fault_code); step(); CK(o.fault_code == 4);
    /* 같은 주기에 함께 */
    boot(); press(&in.btn_espresso); run(75); jam = 1; run(254); in.boiler_temp_dc = 1500; step(); CK(FAULTED(2));
    in.boiler_temp_dc = 930; press(&in.btn_ack); CK(o.fault_code == 4 && o.machine_state == 2); step(); press(&in.btn_ack); CK(!o.fault_code);
    /* 잔 수는 한 번 */
    boot(); for (int i = 0; i < 9; i++) { cup(); step(); } press(&in.btn_espresso); jam = 1; run(329); CK(!o.need_grounds); step(); CK(o.need_grounds && o.fault_code == 4);
    /* 전원: 헹굼 없이 꺼지고 번호는 숨긴다. 다시 켜면 4와 함께 예열 */
    boot(); cup(); step(); press(&in.btn_espresso); jam = 1; run(330); CK(o.fault_code == 4); press(&in.btn_power); CK(!o.machine_state && !o.fault_code);
    step(); press(&in.btn_ack); in.boiler_temp_dc = 200; step(); press(&in.btn_power); CK(o.machine_state == 1 && o.fault_code == 4 && o.heater_on);
    /* 켤 때 헹굼은 해제한 뒤로 */
    in.boiler_temp_dc = 930; step(); CK(o.machine_state == 2 && !o.rinse_active); press(&in.btn_hot_water); CK(o.service_state == 1); until(2, 300); brewed = jam = 0;
    in.btn_steam = 1; press(&in.btn_ack); in.btn_steam = 0; CK(o.rinse_active && !o.fault_code); until(2, 100); CK(o.machine_state == 2);
    CK(brewed == 300);
    jam_ready(); press(&in.btn_power); in.boiler_temp_dc = 200; step(); press(&in.btn_power); in.boiler_temp_dc = 930; step(); CK(o.machine_state == 2);
    in.tray_full = 1; press(&in.btn_ack); CK(o.machine_state == 1 && !o.fault_code); in.tray_full = 0; step(); CK(o.rinse_active);
    /* 켤 때 헹굼 중에 걸림 */
    cold(200); pos = 10; jam = 1; in.boiler_temp_dc = 930; step(); CK(o.rinse_active && o.unit_motor == 2); run(259); CK(o.rinse_active); step();
    CK(o.machine_state == 2 && o.fault_code == 4);
    /* 온수 중 정리하다 걸려도 온수는 계속 */
    cold(700); pos = 10; jam = 1; in.boiler_temp_dc = 930; step(); run(200); CK(o.machine_state == 2); press(&in.btn_hot_water); run(58); CK(!o.fault_code); step();
    CK(o.fault_code == 4 && o.service_state == 1 && o.pump_on);
}
/* 7.7 */
static void t_fault_off(void)
{
    /* 끌 때 헹굼 중 급수 이상 */
    boot(); cup(); press(&in.btn_power); flow = 0; run(29); CK(o.rinse_active); step(); CK(!o.machine_state && o.fault_code == 3); run(100); CK(o.fault_code == 3);
    press(&in.btn_power); CK(FAULTED(3)); run(5); press(&in.btn_power); CK(!o.machine_state && o.fault_code == 3); step();
    press(&in.btn_ack); CK(!o.machine_state && !o.fault_code); flow = 10; step(); press(&in.btn_power); CK(o.machine_state == 1); step(); CK(o.machine_state == 2);
    /* 끌 때 식히기, 대기, 예약한 커피 */
    boot(); cup(); in.tray_full = 1; press(&in.btn_power); CK(WAITING); in.boiler_temp_dc = 1500; step(); CK(!o.machine_state && o.fault_code == 2);
    press(&in.btn_ack); CK(o.fault_code == 2); in.boiler_temp_dc = 0; step(); press(&in.btn_ack); CK(o.fault_code == 2);
    step(); in.boiler_temp_dc = 1450; in.btn_ack = 1; press(&in.btn_power); in.btn_ack = 0; CK(FAULTED(2)); step(); press(&in.btn_power); step(); press(&in.btn_power); CK(FAULTED(2));
    step(); press(&in.btn_power); step(); press(&in.btn_ack); CK(o.fault_code == 2 && !o.machine_state);
    in.boiler_temp_dc = 1301; step(); press(&in.btn_ack); CK(o.fault_code == 2); in.boiler_temp_dc = 1300; step(); press(&in.btn_ack); CK(!o.fault_code && !o.machine_state);
    boot(); to_grind(5); press(&in.btn_power); in.boiler_temp_dc = 1601; step(); CK(!o.machine_state && o.fault_code == 1);
    in.boiler_temp_dc = 1500; press(&in.btn_ack); CK(!o.fault_code);
    /* 예약한 커피에서 정지 고장과 걸림이 함께: 두 번 눌러야 지워진다 */
    boot(); press(&in.btn_espresso); run(75); jam = 1; press(&in.btn_power); run(253); in.boiler_temp_dc = 0; step(); CK(!o.machine_state && o.fault_code == 1);
    in.boiler_temp_dc = 930; press(&in.btn_ack); CK(o.fault_code == 4); step(); press(&in.btn_ack); CK(!o.fault_code);
    boot(); press(&in.btn_espresso); jam = 1; press(&in.btn_power); run(328); CK(o.machine_state == 3); step(); CK(!o.machine_state && o.fault_code == 4);
    /* 전원을 누른 주기의 과열: 커피를 뽑았으면 끄는 중의 고장 */
    boot(); cup(); in.boiler_temp_dc = 1500; press(&in.btn_power); CK(!o.machine_state && o.fault_code == 2);
    boot(); in.boiler_temp_dc = 1500; press(&in.btn_power); CK(!o.machine_state && !o.fault_code);
    /* 30분: 고장 상태도 센다. 번호는 숨긴다 */
    boot(); cup(); run(100); in.boiler_temp_dc = 0; run(17899); CK(FAULTED(1)); step(); CK(!o.machine_state && !o.fault_code);
    cold(200); in.boiler_temp_dc = 0; run(20000); CK(FAULTED(1));       /* 아직 준비가 되지 않았으면 세지 않음 */
    ctrl_init(); step(); CK(!o.machine_state); in.boiler_temp_dc = 930; press(&in.btn_power); CK(o.machine_state == 1 && !o.fault_code);
}
/* 무작위 입력으로 step의 불변 조건을 확인 */
static void t_fuzz(void)
{
    static const int temps[10] = { 300, 875, 900, 930, 940, 960, 1295, 1300, 1460, 0 };
    unsigned r = 1;
#define R(n) ((int)((r = r * 1103515245u + 12345u) >> 16) % (n))
    boot();
    for (int i = 0; i < 2000000; i++) {
        int32_t *b[8] = { &in.btn_power, &in.btn_espresso, &in.btn_americano, &in.btn_hot_water, &in.btn_steam, &in.btn_ack, &in.btn_latte, &in.btn_milk_clean };
        for (int k = 0; k < 8; k++) *b[k] = R(k ? 60 : 300) == 0;
        if (!R(150)) in.boiler_temp_dc = R(3) ? 930 : temps[R(10)];
        if (!R(200)) in.tank_present = R(4) > 0;
        if (!R(200)) in.tray_present = R(4) > 0;
        if (!R(200)) in.grounds_present = R(4) > 0;
        if (!R(200)) in.tray_full = R(5) == 0;
        if (!R(200)) in.tank_level_ml = R(5) ? 1000 : R(400);
        if (!R(300)) in.milk_present = R(5) > 0;
        if (!R(300)) flow = R(8) ? 10 : 0;
        if (!R(400)) jam = R(3) == 0;
        in.two_cup_sw = R(2); in.strength = R(4);
        step();
    }
}
/* 라떼를 시작해 우유용 데우기의 첫 주기까지 */
static void to_heat(void) { press(&in.btn_latte); while (o.latte_active && !o.milk_state) step(); CK(o.milk_state == 1 && pos == 0); }
/* 우유 거품의 n번째 주기까지 */
static void to_foam(int n) { to_heat(); in.boiler_temp_dc = 1300; step(); CK(o.milk_state == 2 && o.valve_milk); run(n - 1); CK(o.milk_state == 2); }
/* 라떼를 끝까지 만들고 식히기의 첫 주기(밸브를 닫은 주기)까지 */
static void latte(void) { to_foam(200); step(); CK(o.service_state == 5 && !o.latte_active); }
static void cooled(void) { in.boiler_temp_dc = 930; step(); }
static void t_latte(void)
{
    static const int g[4] = { 70, 50, 70, 90 };
    for (int two = 0; two < 2; two++) for (int st = 0; st < 4; st++) {
        boot(); in.two_cup_sw = two; in.strength = st; press(&in.btn_latte); CK(o.latte_active && !o.drink_type && o.grinder_on);
        in.two_cup_sw = !two; in.strength = 1;
        while (!o.milk_state) { CK(o.latte_active && !o.heater_on); step(); }
        CK(grind == (two ? 100 : g[st]) && brewed == 400 * (two + 1) && !hot && pos == 0 && dumped == 1);
        CK(o.milk_state == 1 && o.heater_on);
        in.boiler_temp_dc = 1299; run(100); CK(o.milk_state == 1 && o.heater_on && !o.valve_steam);
        in.boiler_temp_dc = 1300; step(); CK(!o.heater_on);
        for (int k = 0; k < (two ? 430 : 200); k++) {
            int open = k < 200 || k >= 230;
            CK(o.milk_state == 2 && o.latte_active && o.valve_milk == open && o.valve_steam == open);
            in.boiler_temp_dc = k % 2 ? 1290 : 1200; if (k > 50) in.tank_present = in.tray_present = in.grounds_present = 0;
            step(); if (k % 2 == 0) CK(o.milk_state != 2 || o.heater_on);
        }
        CK(!o.latte_active && !o.milk_state && !o.valve_steam && !o.valve_milk && !o.heater_on && o.service_state == 5);
        CK(!o.pump_on); in.tank_present = in.tray_present = in.grounds_present = 1; step(); CK(o.valve_hot_water);
        in.boiler_temp_dc = 951; step(); CK(o.service_state == 5); in.boiler_temp_dc = 950; step(); CK(o.machine_state == 2 && !o.pump_on);
    }
    /* 히터 유지 구간 */
    boot(); to_foam(1); in.boiler_temp_dc = 1290; step(); CK(!o.heater_on); in.boiler_temp_dc = 1289; step(); CK(o.heater_on);
    in.boiler_temp_dc = 1299; step(); CK(o.heater_on); in.boiler_temp_dc = 1300; step(); CK(!o.heater_on);
    /* 무시하는 버튼 */
    press(&in.btn_latte); press(&in.btn_steam); press(&in.btn_milk_clean); CK(o.milk_state == 2 && o.valve_milk);
    /* 데우기 5분 제한 */
    boot(); to_heat(); in.boiler_temp_dc = 1299; run(2999); CK(o.milk_state == 1); step(); CK(o.service_state == 5 && !o.fault_code);
    boot(); to_heat(); run(2999); CK(o.milk_state == 1); step(); CK(o.machine_state == 2);
    boot(); to_heat(); in.boiler_temp_dc = 1299; run(2999); in.boiler_temp_dc = 1300; step(); CK(o.milk_state == 2);
    /* 시작 조건과 순서 */
    int32_t *c[4] = { &in.milk_present, &in.tank_present, &in.tray_present, &in.grounds_present };
    for (int k = 0; k < 4; k++) { boot(); *c[k] = 0; press(&in.btn_latte); CK(o.machine_state == 2); *c[k] = 1; run(5); CK(o.machine_state == 2); press(&in.btn_latte); CK(o.latte_active); }
    boot(); in.tank_level_ml = 100; press(&in.btn_latte); CK(o.latte_active); boot(); in.tank_level_ml = 99; press(&in.btn_latte); CK(!o.latte_active);
    boot(); in.btn_americano = in.btn_latte = 1; step(); CK(o.drink_type == 2);
    boot(); in.btn_hot_water = in.btn_latte = in.btn_steam = in.btn_milk_clean = 1; step(); CK(o.latte_active);
    boot(); in.milk_present = 0; in.btn_hot_water = in.btn_latte = 1; step(); CK(o.service_state == 1);
    boot(); in.btn_steam = in.btn_milk_clean = 1; step(); CK(o.service_state == 2);
    boot(); in.btn_latte = in.btn_milk_clean = 1; ctrl_init(); step(); in.btn_latte = in.btn_milk_clean = 0; CK(!o.machine_state);
    /* 잔 수: 우유 단계까지 끝난 주기에 */
    boot(); in.two_cup_sw = 1; for (int i = 0; i < 4; i++) { cup(); step(); }
    to_foam(430); CK(!o.need_grounds); step(); CK(o.need_grounds && o.service_state == 5);
}
static void t_latte_milk_out(void)
{
    /* 에스프레소 중에 뺐다 끼우면 영향 없음, 끝까지 없으면 데우지 않음 */
    boot(); press(&in.btn_latte); in.milk_present = 0; run(100); in.milk_present = 1; while (o.latte_active && !o.milk_state) step(); CK(o.milk_state == 1);
    boot(); press(&in.btn_latte); in.milk_present = 0; while (o.latte_active) { CK(!o.milk_state && !o.heater_on); step(); }
    CK(o.machine_state == 2 && brewed == 400 && pos == 0); in.milk_present = 1; run(10); CK(o.machine_state == 2);
    /* 데우는 중: 950 이하면 바로 준비, 넘으면 식히기 */
    boot(); to_heat(); in.boiler_temp_dc = 950; in.milk_present = 0; step(); CK(o.machine_state == 2 && !o.pump_on);
    step(); press(&in.btn_espresso); CK(o.drink_type == 1); until(2, 400); CK(o.machine_state == 2);
    boot(); to_heat(); in.boiler_temp_dc = 951; in.milk_present = 0; step(); CK(o.service_state == 5 && o.pump_on);
    boot(); to_heat(); in.boiler_temp_dc = 1300; in.milk_present = 0; step(); CK(o.service_state == 5);
    run(1); cooled(); run(7000); CK(!o.need_milk_clean);        /* 우유가 나오지 않았음 */
    boot(); in.two_cup_sw = 1; to_foam(210); CK(!o.valve_milk); in.milk_present = 0; step(); CK(o.service_state == 5);
    in.milk_present = 1; run(20); CK(!o.valve_milk && !o.latte_active);
    boot(); to_foam(1); in.milk_present = 0; step(); CK(o.service_state == 5 && !o.valve_steam); cooled(); run(5998); CK(!o.need_milk_clean); step(); CK(o.need_milk_clean);
}
static void t_latte_abort(void)
{
    /* 취소하면 우유 단계 없음 */
    for (int at = 1; at < 131; at += 3) {
        boot(); press(&in.btn_latte); run(at - 1); in.tank_present = 0; step(); in.tank_present = 1;
        while (o.latte_active) { CK(!o.milk_state); step(); } CK(o.machine_state == 2 && pos == 0); }
    /* ④, ⑤에서 물통이 빠지면 우유 단계까지 한다 */
    boot(); press(&in.btn_latte); while (!o.valve_brew) step(); while (o.valve_brew) step(); in.tank_present = 0; while (o.latte_active && !o.milk_state) step(); CK(o.milk_state == 1);
    /* 일시 정지 */
    boot(); press(&in.btn_latte); run(80); in.tray_present = 0; run(50); CK(o.latte_active && !o.unit_motor); in.tray_present = 1; while (o.latte_active && !o.milk_state) step(); CK(o.milk_state == 1 && brewed == 400);
    /* 걸림 */
    boot(); press(&in.btn_latte); jam = 1; run(329); CK(o.latte_active); step(); CK(o.machine_state == 2 && o.fault_code == 4);
    step(); press(&in.btn_latte); CK(o.machine_state == 2); step(); press(&in.btn_milk_clean); CK(o.milk_state == 3 && o.fault_code == 4);
    run(149); CK(o.milk_state == 3); step(); CK(o.machine_state == 2);
    in.btn_latte = 1; press(&in.btn_ack); in.btn_latte = 0; CK(!o.fault_code && !o.latte_active);
    /* 정지 고장: 추출 중이면 유닛만 돌리고 끝, 우유 단계면 식히기 */
    boot(); press(&in.btn_latte); while (!o.valve_brew) step(); flow = 0; run(30); CK(FAULTED(3)); flow = 10; press(&in.btn_ack);
    CK(o.latte_active); while (o.latte_active) { CK(!o.milk_state); step(); } CK(o.machine_state == 2 && pos == 0);
    boot(); to_heat(); in.boiler_temp_dc = 0; step(); CK(FAULTED(1)); in.boiler_temp_dc = 1000; press(&in.btn_ack); CK(o.service_state == 5);
    boot(); to_foam(50); in.boiler_temp_dc = 1451; step(); CK(FAULTED(2)); in.boiler_temp_dc = 1301; press(&in.btn_ack); CK(FAULTED(2)); step();
    in.boiler_temp_dc = 1300; press(&in.btn_ack); CK(o.service_state == 5); cooled(); CK(o.machine_state == 2);
    /* 전원: 끝까지 만들고 식히고 헹구고 꺼진다 */
    boot(); to_foam(50); press(&in.btn_power); CK(o.valve_milk); run(149); CK(o.valve_milk); step(); CK(o.service_state == 5 && o.pump_on);
    press(&in.btn_milk_clean); in.boiler_temp_dc = 950; step(); CK(o.rinse_active); run(29); CK(o.rinse_active); step(); CK(!o.machine_state);
    boot(); to_foam(50); press(&in.btn_power); in.boiler_temp_dc = 1451; step(); CK(!o.machine_state && o.fault_code == 2);
}
static void t_milk_clean(void)
{
    int32_t *c[2] = { &in.tank_present, &in.tray_present };
    boot(); in.milk_present = 0; press(&in.btn_milk_clean); CK(o.milk_state == 3 && o.valve_milk && o.valve_hot_water && o.machine_state == 3);
    in.tank_level_ml = 10; in.tray_full = 1; in.grounds_present = 0; in.two_cup_sw = 1; press(&in.btn_milk_clean); press(&in.btn_hot_water);
    run(147); CK(o.milk_state == 3); step(); CK(o.machine_state == 2 && !o.pump_on && !o.valve_milk && hot == 1500);
    boot(); in.tank_level_ml = 99; press(&in.btn_milk_clean); CK(o.machine_state == 2);
    boot(); in.tray_full = 1; press(&in.btn_milk_clean); CK(o.machine_state == 2);
    boot(); press(&in.btn_milk_clean); flow = 0; run(29); CK(o.pump_on); step(); CK(FAULTED(3)); press(&in.btn_ack); CK(o.machine_state == 2);
    boot(); press(&in.btn_milk_clean); in.boiler_temp_dc = 800; run(149); CK(o.milk_state == 3 && o.heater_on); step(); CK(o.machine_state == 1);
    boot(); press(&in.btn_milk_clean); press(&in.btn_power); CK(!o.machine_state);
    boot(); cup(); step(); press(&in.btn_milk_clean); press(&in.btn_power); CK(o.rinse_active);
    /* 라떼 10분 뒤 표시와 막기 */
    boot(); latte(); cooled(); run(5997); step(); CK(!o.need_milk_clean && o.machine_state == 2); press(&in.btn_latte);
    CK(o.need_milk_clean && o.machine_state == 2);
    step(); press(&in.btn_americano); CK(o.drink_type == 2); until(2, 500); step();
    /* 도중에 멈추면 씻은 것이 아니다 */
    for (int k = 0; k < 2; k++) { press(&in.btn_milk_clean); run(140); *c[k] = 0; step(); CK(o.machine_state == 2 && !o.pump_on); *c[k] = 1; step(); CK(o.need_milk_clean); }
    press(&in.btn_power); until(0, 100); CK(!o.need_milk_clean); run(5); press(&in.btn_power); CK(o.need_milk_clean); step();
    in.boiler_temp_dc = 1500; step(); CK(FAULTED(2) && o.need_milk_clean); in.boiler_temp_dc = 930; press(&in.btn_ack);
    press(&in.btn_latte); CK(!o.latte_active);
    press(&in.btn_milk_clean); run(149); CK(o.need_milk_clean); step(); CK(!o.need_milk_clean && o.machine_state == 2); step();
    press(&in.btn_latte); CK(o.latte_active);
    /* 10분 안의 라떼: 마지막 것부터 다시 센다. 만드는 중에는 켜지 않는다 */
    boot(); latte(); cooled(); run(5998); press(&in.btn_latte); CK(!o.latte_active);
    boot(); latte(); cooled(); run(5900); latte(); cooled(); run(5998); CK(!o.need_milk_clean); step(); CK(o.need_milk_clean);
    boot(); latte(); cooled(); run(5900); press(&in.btn_latte); in.milk_present = 0; while (o.latte_active) { CK(!o.need_milk_clean); step(); }
    CK(o.machine_state == 2 && !o.need_milk_clean); step(); CK(o.need_milk_clean);
    /* 꺼짐에서도 센다. 정전이면 잊는다. 미리 씻으면 켜지지 않는다 */
    boot(); latte(); press(&in.btn_power); cooled(); until(0, 100); CK(!o.machine_state); run(6000); CK(!o.need_milk_clean); press(&in.btn_power); CK(o.need_milk_clean);
    ctrl_init(); step(); press(&in.btn_power); CK(!o.need_milk_clean);
    boot(); latte(); cooled(); step(); press(&in.btn_milk_clean); run(7000); CK(!o.need_milk_clean);
}
static void t_reserve(void)
{
    /* 예약: 식은 주기에 물을 끊지 않고 이어서 15초 */
    boot(); latte(); press(&in.btn_milk_clean); CK(o.service_state == 5 && !o.milk_state); step(); press(&in.btn_milk_clean);
    in.boiler_temp_dc = 951; run(9); CK(!o.milk_state); in.boiler_temp_dc = 950; step(); CK(o.milk_state == 3 && o.pump_on && o.valve_milk && !o.service_state);
    run(149); CK(o.milk_state == 3); step(); CK(o.machine_state == 2); run(200); CK(o.machine_state == 2);
    cool(); in.boiler_temp_dc = 870; press(&in.btn_milk_clean); CK(o.milk_state == 3);          /* 끝나는 주기에 누름 */
    run(150); CK(o.machine_state == 1);
    /* 끝날 때 물을 못 쓰면 지운다 */
    cool(); in.tray_full = 1; step(); press(&in.btn_milk_clean); cooled(); CK(o.machine_state == 2); in.tray_full = 0; run(20); CK(o.machine_state == 2);
    cool(); in.tank_present = 0; step(); press(&in.btn_milk_clean); in.tank_present = 1; cooled(); CK(o.milk_state == 3);
    /* 식히기로 바뀌는 주기의 누름은 받지 않는다 */
    boot(); to_foam(200); press(&in.btn_milk_clean); CK(o.service_state == 5); cooled(); CK(o.machine_state == 2);
    /* 끄기, 고장이면 잊는다 */
    cool(); press(&in.btn_milk_clean); press(&in.btn_power); CK(!o.machine_state); in.boiler_temp_dc = 1000; step(); press(&in.btn_power); step(); CK(o.service_state == 5); cooled(); CK(o.machine_state == 2);
    cool(); press(&in.btn_milk_clean); in.boiler_temp_dc = 1500; step(); CK(FAULTED(2)); in.boiler_temp_dc = 1200; press(&in.btn_ack); CK(o.service_state == 5); cooled(); CK(o.machine_state == 2);
    /* 켤 때 헹굼보다 세척이 먼저 */
    cold(200); in.boiler_temp_dc = 1000; run(3); CK(o.service_state == 5); press(&in.btn_milk_clean); cooled(); CK(o.milk_state == 3); run(150); CK(o.rinse_active); until(2, 100); CK(brewed == 300);
    /* 세척도 사용이다 */
    boot(); run(17000); press(&in.btn_milk_clean); run(150); CK(o.machine_state == 2); run(17999); CK(o.machine_state == 2); step(); CK(!o.machine_state);
    boot(); latte(); run(17999); CK(o.service_state == 5); step(); CK(o.machine_state == 3); cooled(); CK(o.rinse_active);
}
/* 7.6: 과열에서 1로 바뀐 번호도 130.0도까지 식어야 풀린다 */
static void t_overheat_renumber(void)
{
    boot(); in.boiler_temp_dc = 1500; step(); in.boiler_temp_dc = 1601; press(&in.btn_ack); CK(FAULTED(1)); step();
    in.boiler_temp_dc = 1301; press(&in.btn_ack); CK(FAULTED(1)); step(); in.boiler_temp_dc = 1300; press(&in.btn_ack); CK(o.service_state == 5);
    in.boiler_temp_dc = 1601; step(); CK(FAULTED(1)); in.boiler_temp_dc = 1400; press(&in.btn_ack); CK(o.service_state == 5);  /* 처음부터 1이면 */
}
/* 절전, 히터 요구가 늘 1인 준비 상태 */
static void boot_save(void) { boot(); in.power_save_sw = 1; in.boiler_temp_dc = 910; run(3); CK(o.machine_state == 2 && o.load_w == 1300); }
/* 이번 주기부터 n주기 동안 합계가 w인지 보고, 그다음 주기로 간다 */
static void hold(int n, int w, int line)
{
    while (n-- > 0) { checks++; if (o.load_w != w) { fails++; printf("FAIL line %d: load=%d, want %d (%d left)\n", line, (int)o.load_w, w, n); } step(); }
}
#define HOLD(n, w) hold(n, w, __LINE__)
static void t_save_cup(void)
{
    /* 12.4의 표 */
    boot_save(); press(&in.btn_espresso); CK(o.machine_state == 3 && o.drink_type == 1);
    HOLD(10, 0); HOLD(70, 250); HOLD(20, 200); CK(o.valve_brew); HOLD(40, 1360); HOLD(20, 1300); CK(o.machine_state == 3);
    HOLD(10, 0); HOLD(20, 200); CK(o.machine_state == 2 && o.load_w == 1300 && grind == 70 && water == 400);
    /* 아메리카노: 온수는 기다리지 않는다 */
    boot_save(); press(&in.btn_americano); HOLD(10, 0); HOLD(70, 250); HOLD(20, 200); HOLD(40, 1360); HOLD(20, 1300);
    CK(o.valve_hot_water); HOLD(10, 60); HOLD(20, 260); HOLD(90, 1360); CK(o.machine_state == 2 && hot == 1200);
    /* 기다리는 중 물통이 빠지면 온수만 그만두고 유닛은 돌린다 */
    boot_save(); press(&in.btn_americano); run(163); CK(o.load_w == 60); in.tank_present = 0; step(); CK(o.load_w == 0 && o.machine_state == 3);
    run(5); HOLD(1, 0); HOLD(20, 200); CK(o.machine_state == 2 && pos == 0);
    /* 라떼: 유닛은 압착 위치에 둔 채 먼저 데운다 (t_save_latte) */
    boot_save(); press(&in.btn_latte); HOLD(10, 0); HOLD(70, 250); HOLD(20, 200); HOLD(40, 1360); HOLD(20, 1300);
    CK(o.milk_state == 1 && o.load_w == 1300 && pos == 20);
    /* 히터가 이미 오래 꺼져 있었으면 바로 */
    boot(); in.power_save_sw = 1; press(&in.btn_espresso); CK(o.grinder_on);   /* 켠 뒤 히터가 켜진 적 없음 */
    boot(); in.power_save_sw = 1; run(10); press(&in.btn_espresso); HOLD(70, 250); HOLD(20, 200); HOLD(40, 60); HOLD(20, 0); HOLD(20, 200); CK(o.machine_state == 2);
    /* 압력을 빼는 중에 데워져 꺼졌으면 모자란 만큼만 */
    boot_save(); press(&in.btn_espresso); run(140 + 14); CK(o.load_w == 1300); in.boiler_temp_dc = 930; step();
    HOLD(10, 0); CK(o.unit_motor == 2);
}
/* 절전 라떼를 ④의 마지막 주기까지 */
static void save_latte(int two) { boot_save(); in.two_cup_sw = two; press(&in.btn_latte); while (!o.valve_brew) step(); while (o.valve_brew) step(); run(19); CK(!o.milk_state && !o.unit_motor && pos == 20); }
/* 우유 단계가 끝난 첫 주기(히터가 꺼진 지 off주기)부터 유닛을 돌려놓고 식히기까지 */
static void returns(int wait, int next_svc)
{
    CK(o.latte_active && !o.milk_state && !o.valve_milk && !o.valve_steam && !o.pump_on);
    while (wait-- > 0) { CK(o.load_w == 0 && o.latte_active); step(); }
    for (int i = 0; i < 20; i++) { CK(o.unit_motor == 2 && o.latte_active && !o.heater_on); step(); }
    CK(!o.latte_active && pos == 0 && o.service_state == next_svc && !o.unit_motor);
}
static void t_save_latte(void)
{
    for (int two = 0; two < 2; two++) {
        save_latte(two); step(); CK(o.milk_state == 1);
        for (int i = 0; i < 100; i++) { CK(o.load_w == 1300 && !o.unit_motor); step(); }
        in.boiler_temp_dc = 1289; step(); CK(o.milk_state == 1); in.boiler_temp_dc = 1300; step(); in.boiler_temp_dc = 1289;
        for (int i = 0; i < (two ? 430 : 200); i++) { CK(o.milk_state == 2 && !o.unit_motor && pos == 20 && o.valve_milk == (i < 200 || i >= 230)); step(); }
        returns(10, 5); CK(o.pump_on && !o.need_grounds); in.boiler_temp_dc = 930; step(); CK(o.machine_state == 2); run(60); CK(dumped == 1);
    }
    /* 히터가 이미 꺼져 있었으면 바로 돌린다 */
    save_latte(0); step(); in.boiler_temp_dc = 1300; step(); run(200); returns(0, 5);
    /* 우유통: 시작할 때, 데우는 중, 거품 중 */
    save_latte(0); in.milk_present = 0; step(); in.milk_present = 1; returns(10, 0); CK(o.machine_state == 2);
    save_latte(0); run(5); in.milk_present = 0; step(); in.milk_present = 1; returns(10, 0); CK(o.machine_state == 2);
    save_latte(0); step(); in.boiler_temp_dc = 1289; step(); in.boiler_temp_dc = 1300; step(); run(20); in.milk_present = 0; step(); returns(0, 5);
    /* 5분 동안 못 데움 */
    save_latte(0); run(3000); CK(o.milk_state == 1); step(); returns(10, 0);
    /* 우유 단계가 끝날 때 찌꺼기통이 없으면 끼운 뒤 돌린다 */
    save_latte(0); step(); in.boiler_temp_dc = 1300; step(); in.grounds_present = 0; run(230); CK(o.latte_active && !o.milk_state && pos == 20); in.grounds_present = 1; step(); returns(0, 5);
    /* 고장: 해제하면 우유 없이 유닛만 돌려놓는다 */
    save_latte(0); run(5); in.boiler_temp_dc = 0; step(); CK(FAULTED(1)); run(20); in.boiler_temp_dc = 1000; press(&in.btn_ack); returns(0, 5);
    /* 유닛 걸림, 끄기 예약 */
    save_latte(0); step(); in.boiler_temp_dc = 1300; step(); jam = 1; run(200 + 260); CK(o.fault_code == 4 && o.service_state == 5);
    save_latte(0); step(); in.boiler_temp_dc = 1300; press(&in.btn_power); run(200); returns(0, 5); in.boiler_temp_dc = 930; step(); CK(o.rinse_active);
    /* 스위치: 순서는 ④가 끝날 때 정한다 */
    save_latte(0); step(); in.power_save_sw = 0; in.boiler_temp_dc = 1300; step(); run(100); CK(o.milk_state == 2 && pos == 20); run(100); returns(0, 5);
    save_latte(0); in.power_save_sw = 0; step(); CK(o.unit_motor == 2 && !o.milk_state); in.power_save_sw = 1; run(19); CK(o.unit_motor == 2); step(); CK(o.milk_state == 1 && pos == 0);
    in.boiler_temp_dc = 1300; step(); run(200); CK(o.service_state == 5 && !o.latte_active);
}
static void t_save_wait(void)
{
    /* 기다리는 동안은 ⓪: 다이얼은 분쇄 첫 주기에, 취소해도 세지 않음 */
    boot_save(); in.strength = 1; press(&in.btn_espresso); run(9); CK(!o.grinder_on); in.strength = 3; step(); CK(o.grinder_on); in.strength = 1; run(89); CK(o.grinder_on); step(); CK(o.unit_motor == 1);
    boot_save(); for (int i = 0; i < 12; i++) { press(&in.btn_espresso); run(5); in.tank_present = 0; step(); CK(o.machine_state == 2 && o.load_w == 1300); in.tank_present = 1; step(); }
    CK(!o.need_grounds && !grind);
    /* 일시 정지: 멈춘 동안 히터는 켜고, 풀리면 다시 1초 */
    boot_save(); press(&in.btn_espresso); run(29); CK(grind == 20); in.tray_present = 0; step(); HOLD(5, 1300); in.tray_present = 1; step();
    HOLD(10, 0); HOLD(50, 250); CK(o.unit_motor == 1 && grind == 70);
    run(5); in.grounds_present = 0; step(); CK(o.load_w == 1300); in.grounds_present = 1; step(); HOLD(10, 0); CK(o.unit_motor == 1);
    boot_save(); press(&in.btn_americano); run(175); CK(o.load_w == 260); in.tray_present = 0; step(); CK(o.load_w == 1300); in.tray_present = 1; step();
    HOLD(10, 60); CK(o.load_w == 260);
    /* 92.0~93.0 사이: 데우던 중이었으면 다시 켜고, 아니면 켜지 않는다 */
    boot_save(); press(&in.btn_espresso); in.boiler_temp_dc = 925; run(100); CK(o.load_w == 1360); in.boiler_temp_dc = 930; step(); CK(!o.heater_on); in.boiler_temp_dc = 920; step(); CK(!o.heater_on);
}
static void t_save_switch(void)
{
    /* 도는 중에 켜면 히터만 끄고 이어서 돌린다. 새로 켜는 것은 1초를 본다 */
    boot_save(); in.power_save_sw = 0; press(&in.btn_espresso); CK(o.load_w == 1550); run(66); in.power_save_sw = 1; step(); HOLD(3, 250); CK(!o.unit_motor && !o.grinder_on);
    HOLD(7, 0); CK(o.unit_motor == 1 && grind == 70);
    boot_save(); in.power_save_sw = 0; press(&in.btn_espresso); run(75); CK(o.load_w == 1500); in.power_save_sw = 1; step(); CK(o.load_w == 200); HOLD(14, 200); CK(o.valve_brew && o.load_w == 1360);
    /* 새로 켜려는 주기에 켬 */
    boot_save(); in.power_save_sw = 0; run(3); in.power_save_sw = 1; press(&in.btn_espresso); HOLD(10, 0); CK(o.grinder_on);
    /* 기다리다 끄면 바로 */
    boot_save(); press(&in.btn_espresso); run(3); in.power_save_sw = 0; step(); CK(o.load_w == 1550);
    boot_save(); press(&in.btn_espresso); run(162); CK(o.load_w == 0); in.power_save_sw = 0; step(); CK(o.load_w == 1500);
}
static void t_save_clean(void)
{
    /* 켜는 주기에 히터를 한 주기만 켜지 않는다 (12.3의 4) */
    boot(); press(&in.btn_power); pos = 10; in.power_save_sw = 1; in.boiler_temp_dc = 700; step(); press(&in.btn_power);
    CK(o.machine_state == 1); HOLD(1, 0); HOLD(10, 200); CK(o.load_w == 1300 && pos == 0);
    boot(); press(&in.btn_power); pos = 10; in.power_save_sw = 1; in.boiler_temp_dc = 700; in.grounds_present = 0; step(); press(&in.btn_power);
    HOLD(5, 1300); in.grounds_present = 1; step(); HOLD(10, 0); CK(o.unit_motor == 2);
    /* 분쇄 중 취소: 원두를 바로 버린다. 압착 뒤 복귀는 기다리지 않는다 */
    boot_save(); press(&in.btn_espresso); run(30); in.tank_present = 0; step(); CK(o.machine_state == 2);
    HOLD(1, 0); HOLD(40, 200); CK(o.load_w == 1300 && pos == 0 && dumped == 1);
    /* 압력 남음: 세워 두는 20주기에는 히터를 켜고 그 뒤 1초를 따로 기다린다 */
    boot_save(); press(&in.btn_espresso); run(110); CK(o.valve_brew); in.boiler_temp_dc = 0; step(); CK(FAULTED(1) && o.load_w == 0);
    in.boiler_temp_dc = 910; press(&in.btn_power); step(); press(&in.btn_power); CK(FAULTED(1)); step(); press(&in.btn_ack); CK(o.machine_state == 1);
    HOLD(21, 1300); HOLD(10, 0); HOLD(20, 200); CK(o.load_w == 1300);
    /* 스팀 데우기 중에도 정리가 먼저 */
    boot_save(); press(&in.btn_steam); pos = 5; step(); HOLD(10, 0); HOLD(5, 200); CK(o.service_state == 2 && o.load_w == 1300);
}
static void t_save_jam(void)
{
    /* 기다리는 주기는 8초에 넣지 않고, 다시 보내는 동안 히터를 켜지 않는다 */
    boot_save(); press(&in.btn_espresso); run(160); CK(o.load_w == 0 && o.machine_state == 3); jam = 1; HOLD(10, 0);
    for (int i = 0; i < 260; i++) { const int out = (i >= 80 && i < 90) || (i >= 170 && i < 180); CK(o.unit_motor == (out ? 0 : 2) && !o.heater_on); step(); }
    CK(o.fault_code == 4 && o.load_w == 1300 && o.machine_state == 2);
    /* 고장 해제 뒤의 복귀도 */
    boot_save(); press(&in.btn_espresso); run(163); CK(o.load_w == 0); in.boiler_temp_dc = 0; step(); CK(FAULTED(1)); in.boiler_temp_dc = 910; press(&in.btn_ack);
    HOLD(5, 0); CK(o.unit_motor == 2);   /* 꺼진 지 이미 5주기 */
}
/* ---- 석회 제거 (요청 9) ---- */
#define DS(n) CK(o.descale_state == (n))
static void descale(void) { boot(); in.btn_descale = 1; run(30); CK(o.machine_state == 2); step(); in.btn_descale = 0; DS(1); CK(o.pump_on && o.valve_hot_water); }
static void ds_until(int st, int max) { while (o.descale_state != st && max-- > 0) step(); DS(st); }
static void to_ds_wait(void) { descale(); ds_until(3, 13000); }
static void to_ds_rinse(void) { to_ds_wait(); in.tank_present = 0; step(); in.tank_present = 1; step(); DS(4); CK(o.pump_on); }
static void t_descale(void)
{
    descale();
    for (int i = 0; i < 4; i++) {
        for (int k = 0; k < 100; k++) { DS(1); CK(o.pump_on); step(); }
        for (int k = 0; k < 3000; k++) { DS(2); step(); }
    }
    DS(3); CK(hot == 4000); run(500); DS(3);                    /* 물통을 안 빼면 시작하지 않는다 */
    in.tank_present = 0; step(); in.tank_present = 1; in.tank_level_ml = 99; run(5); DS(3);
    in.tank_level_ml = 100; in.tray_full = 1; run(5); DS(3); in.tray_full = 0; step();
    in.tank_level_ml = 50; in.boiler_temp_dc = 600;
    for (int k = 0; k < 300; k++) { DS(4); CK(o.pump_on && (k == 0 || o.need_water)); step(); }
    DS(0); CK(o.machine_state == 1 && hot == 7000);
    /* 담가 두는 동안 뺐다 끼운 것은 치지 않지만, 빠진 채 들어오면 친다 */
    descale(); run(12399 - 50); DS(2); in.tank_present = 0; run(10); in.tank_present = 1; run(100); DS(3);
    descale(); run(12399 - 5); in.tank_present = 0; run(6); DS(3); in.tank_present = 1; step(); DS(4);
}
static void t_descale_start(void)
{
    /* 떼면 처음부터, 준비가 되는 주기나 그 전에 누른 것은 세지 않는다 */
    boot(); in.btn_descale = 1; run(30); in.btn_descale = 0; step(); in.btn_descale = 1; run(30); DS(0); step(); DS(1);
    boot(); press(&in.btn_power); step(); press(&in.btn_power); in.btn_descale = 1; step(); CK(o.machine_state == 2); run(100); DS(0);
    /* 조건은 3초를 채운 주기에. 못 하면 다시 눌러야 한다 */
    boot(); in.tank_level_ml = 99; in.btn_descale = 1; run(31); DS(0); CK(o.machine_state == 2); in.tank_level_ml = 100; run(50); DS(0);
    boot(); in.tank_level_ml = 99; in.btn_descale = 1; run(30); in.tank_level_ml = 100; in.grounds_present = 0; step(); DS(1);
    boot(); in.tray_full = 1; in.btn_descale = 1; run(31); DS(0);
    /* 같은 주기의 다른 버튼이 먼저, 도중에 다른 것을 하면 다시 */
    boot(); in.btn_descale = 1; run(30); press(&in.btn_steam); DS(0); CK(o.service_state == 2); press(&in.btn_steam); step(); run(100); DS(0);
    /* 온도: 60℃ 유지 */
    descale(); in.boiler_temp_dc = 580; step(); CK(!o.heater_on); in.boiler_temp_dc = 579; step(); CK(o.heater_on);
    in.boiler_temp_dc = 599; step(); CK(o.heater_on); in.boiler_temp_dc = 600; step(); CK(!o.heater_on);
    /* 버튼은 모두 무시 */
    press(&in.btn_power); press(&in.btn_espresso); press(&in.btn_hot_water); press(&in.btn_steam); press(&in.btn_milk_clean); DS(1); CK(o.pump_on);
}
static void t_descale_block(void)
{
    int32_t *c[2] = { &in.tank_present, &in.tray_present };
    for (int i = 0; i < 4; i++) {
        descale(); run(49);
        if (i < 2) *c[i] = 0; else if (i == 2) in.tray_full = 1; else in.tank_level_ml = 99;
        run(400); DS(1); CK(!o.pump_on && !o.fault_code);
        in.tank_present = in.tray_present = 1; in.tray_full = 0; in.tank_level_ml = 100;
        step(); CK(o.pump_on); run(49); DS(1); step(); DS(2); CK(hot == 1000);
        if (i < 2) *c[i] = 0; else if (i == 2) in.tray_full = 1; else in.tank_level_ml = 99;
        run(2999); DS(2); step(); DS(1); CK(!o.pump_on);
    }
    for (int i = 0; i < 3; i++) {
        to_ds_rinse(); run(99);
        if (i < 2) *c[i] = 0; else in.tray_full = 1;
        run(400); DS(4); CK(!o.pump_on); in.tank_present = in.tray_present = 1; in.tray_full = 0; in.tank_level_ml = 5;
        step(); CK(o.pump_on); run(199); DS(4); step(); DS(0); CK(hot == 7000 && o.machine_state == 2);
    }
    /* 너무 느려도 그만두지 않는다 */
    descale(); flow = 1; run(999); DS(1); step(); DS(2);
}
static void off_on(void) { press(&in.btn_power); CK(!o.machine_state && !o.descale_state && !o.fault_code); run(300); press(&in.btn_power); }
static void t_descale_fault(void)
{
    for (int off = 0; off < 2; off++) {
        descale(); run(49); flow = 0; run(30); CK(FAULTED(3)); DS(0); run(100); flow = 10;
        if (off) { off_on(); CK(FAULTED(3)); step(); }
        press(&in.btn_ack); DS(1); CK(o.pump_on); run(50); DS(1); step(); DS(2);    /* 앞서 49주기분 */
        run(999); in.boiler_temp_dc = 0; step(); CK(FAULTED(1)); in.boiler_temp_dc = 930; run(500);
        if (off) { off_on(); CK(FAULTED(1)); step(); }
        press(&in.btn_ack); DS(2); run(1999); DS(2); step(); DS(1);
        to_ds_rinse(); run(100); in.tank_level_ml = 0; flow = 0; run(30); CK(FAULTED(3)); in.tank_level_ml = 1000; flow = 10;
        if (off) { off_on(); step(); }
        press(&in.btn_ack); DS(4); run(199); DS(4); step(); DS(0);
        /* 새 물 기다리기 중 고장이 난 동안 물통을 뺌 */
        to_ds_wait(); in.boiler_temp_dc = 0; step(); in.tank_present = 0; step(); in.tank_present = 1; in.boiler_temp_dc = 930;
        if (off) { off_on(); step(); }
        press(&in.btn_ack); DS(3); step(); DS(4);
    }
    /* 30분이 지나 고장 상태에서 꺼져도 이어서 */
    descale(); in.boiler_temp_dc = 0; step(); run(17999); CK(FAULTED(1)); step(); CK(!o.machine_state);
    in.boiler_temp_dc = 960; press(&in.btn_power); CK(FAULTED(1)); step(); press(&in.btn_ack); DS(1);
}
static void t_descale_jam(void)
{
    jam_ready(); in.btn_descale = 1; run(31); in.btn_descale = 0; DS(1); CK(o.pump_on && o.fault_code == 4); run(49);
    off_on(); DS(1); CK(o.fault_code == 4 && !o.pump_on); run(5000); DS(1); CK(!o.pump_on);
    jam = 0; press(&in.btn_ack); DS(1); CK(!o.fault_code && o.pump_on); run(48); DS(1); run(2); DS(2);
    /* 담가 두기: 멈춘 동안 세지 않는다 */
    jam_ready(); in.btn_descale = 1; run(31); in.btn_descale = 0; run(100 + 999); DS(2); off_on(); DS(2); run(5000); DS(2);
    jam = 0; press(&in.btn_ack); run(1999); DS(2); step(); DS(1);
    /* 새 물 기다리기는 확인 버튼을 기다리지 않고, 꺼진 동안 뺀 물통도 친다 */
    jam_ready(); in.btn_descale = 1; run(31); in.btn_descale = 0; ds_until(3, 13000); press(&in.btn_power); CK(!o.machine_state);
    in.tank_present = 0; step(); in.tank_present = 1; step(); press(&in.btn_power); DS(3); CK(o.fault_code == 4); step(); DS(4); CK(o.pump_on);
    run(299); DS(4); step(); DS(0); CK(o.machine_state == 2);
}
static void t_descale_timeout(void)
{
    boot(); cup(); step(); in.btn_descale = 1; run(31); in.btn_descale = 0; ds_until(3, 13000);
    press(&in.btn_power); DS(3); run(17998); DS(3); step(); CK(!o.machine_state && !o.rinse_active);
    in.boiler_temp_dc = 300; press(&in.btn_power); DS(3); CK(o.heater_on); run(17999); DS(3); step(); CK(!o.machine_state);
    press(&in.btn_power); in.tank_present = 0; run(3); in.tank_present = 1; step(); DS(4); in.boiler_temp_dc = 600; run(300); CK(o.machine_state == 1);
    in.boiler_temp_dc = 930; step(); CK(o.rinse_active);        /* 켤 때 헹굼은 평소대로 */
    /* 뜨거운 채로 켜서 끝까지 뜨거우면 식힌다 */
    to_ds_wait(); run(18000); CK(!o.machine_state); in.boiler_temp_dc = 960; press(&in.btn_power); in.tank_present = 0; step(); in.tank_present = 1; step(); DS(4);
    run(300); CK(o.service_state == 5);
    /* 헹구다 30분이 지나도 꺼지지 않는다 */
    to_ds_rinse(); in.tray_present = 0; run(20000); DS(4); in.tray_present = 1; run(301); CK(o.machine_state == 2);
}
static void t_descale_lamp(void)
{
    boot();
    for (int i = 0; i < 249; i++) { press(&in.btn_hot_water); until(2, 300); step(); }
    press(&in.btn_hot_water); run(199); CK(!o.need_descale && o.pump_on); step(); CK(o.need_descale && water == 500000);
    press(&in.btn_power); CK(!o.need_descale); step(); press(&in.btn_power); CK(o.need_descale); step();
    cup(); step(); CK(o.need_descale); in.btn_descale = 1; run(31); in.btn_descale = 0; DS(1); ds_until(3, 13000); CK(o.need_descale);
    in.tank_present = 0; step(); in.tank_present = 1; step(); run(299); DS(4); CK(o.need_descale); step(); CK(!o.need_descale && o.machine_state == 2);
}
static int rnd(int n) { static uint32_t x = 12345; x ^= x << 13; x ^= x >> 17; x ^= x << 5; return (int)(x % (uint32_t)n); }
static void t_save_fuzz(void)
{
    int32_t *btn[8] = { &in.btn_espresso, &in.btn_americano, &in.btn_latte, &in.btn_hot_water, &in.btn_steam, &in.btn_milk_clean, &in.btn_ack, &in.btn_power };
    boot();
    for (long i = 0; i < 3000000; i++) {
        int32_t *b = btn[rnd(rnd(4) ? 7 : 8)];
        *b = rnd(20) == 0; if (!rnd(200)) in.power_save_sw = !in.power_save_sw;
        in.tank_present = in.tank_present ? rnd(2000) != 0 : !rnd(20);
        in.tray_present = in.tray_present ? rnd(1000) != 0 : !rnd(20);
        in.grounds_present = in.grounds_present ? rnd(700) != 0 : !rnd(70);
        in.two_cup_sw = rnd(2); in.strength = rnd(5); if (!rnd(3000)) jam = !jam; else if (jam && !rnd(300)) jam = 0;
        flow = rnd(1000) ? (rnd(50) ? 10 : flow) : 0;
        in.boiler_temp_dc += o.heater_on ? rnd(6) : -rnd(o.valve_hot_water ? 7 : 2);
        if (in.boiler_temp_dc < 850) in.boiler_temp_dc = 850;
        if (!rnd(20000)) in.boiler_temp_dc = rnd(1700);
        step();
    }
}
/* 석회 제거를 자주 하며 고장, 전원, 통을 마구 바꾼다. 안전 규칙은 step()이 본다. */
static void t_descale_fuzz(void)
{
    int32_t *btn[7] = { &in.btn_espresso, &in.btn_americano, &in.btn_latte, &in.btn_hot_water, &in.btn_steam, &in.btn_milk_clean, &in.btn_ack };
    int seen[5] = { 0 }, done = 0, last = 0;
    boot();
    for (long i = 0; i < 6000000; i++) {
        *btn[rnd(7)] = rnd(100) == 0; in.btn_power = rnd(o.machine_state ? 3000 : 30) == 0;
        in.btn_descale = in.btn_descale ? rnd(200) != 0 : !rnd(100);
        in.tank_present = in.tank_present ? rnd(1500) != 0 : !rnd(20);
        in.tray_present = in.tray_present ? rnd(1500) != 0 : !rnd(20);
        in.grounds_present = in.grounds_present ? rnd(1000) != 0 : !rnd(70);
        if (!rnd(500)) in.tank_level_ml = rnd(3) ? 1000 : rnd(200);
        if (!rnd(3000)) jam = !jam;
        if (!rnd(1000)) in.power_save_sw = !in.power_save_sw;
        flow = rnd(3000) ? (rnd(50) ? flow : 10) : 0;
        in.boiler_temp_dc += o.heater_on ? rnd(6) : -rnd(o.valve_hot_water ? 7 : 2);
        if (in.boiler_temp_dc < 200) in.boiler_temp_dc = 200;
        if (!rnd(20000)) in.boiler_temp_dc = rnd(1700);
        step(); seen[o.descale_state]++;
        if (last == 4 && !dirty) done++;
        last = dirty ? o.descale_state : 0;
    }
    for (int i = 0; i < 5; i++) CK(seen[i] > 1000);
    CK(done > 50);
}
/* ---- 음료 예약 (14장) ---- */
#define Q(n) (o.queue_count == (n))
static void finish(void) { while (o.machine_state == 3 && !o.service_state && !o.fault_code) step(); }
/* 에스프레소를 만들며 b를 예약하고, 끝난 주기 N에서 멈춘다 */
static void queue_one(int32_t *b) { boot(); to_grind(5); press(b); CK(Q(1)); finish(); CK(o.machine_state == 2 && Q(1)); }
static void t_queue(void)
{
    /* 순서, 두 건까지, 5초 */
    boot(); CK(Q(0)); to_grind(5); press(&in.btn_americano); CK(Q(1) && o.drink_type == 1); step();
    press(&in.btn_latte); CK(Q(2)); step(); press(&in.btn_espresso); CK(Q(2)); finish();
    CK(o.machine_state == 2 && Q(2) && !o.drink_type); run(49); CK(o.machine_state == 2 && Q(2));
    step(); CK(o.drink_type == 2 && Q(1) && o.grinder_on);
    press(&in.btn_espresso); CK(Q(2)); finish(); run(49); CK(o.machine_state == 2); step(); CK(o.latte_active && Q(1));
    /* 라떼 뒤: 식히는 동안도 5초에 들어가고, 식히기의 커피 버튼은 무시 */
    while (o.milk_state != 1) step();
    in.boiler_temp_dc = 1300; while (o.latte_active) step(); CK(o.service_state == 5 && Q(1));
    press(&in.btn_espresso); CK(Q(1)); run(100); in.boiler_temp_dc = 950; in.btn_espresso = 1; step(); in.btn_espresso = 0;
    CK(o.machine_state == 2 && Q(1)); step(); CK(o.drink_type == 1 && Q(0));
    boot(); to_grind(5); press(&in.btn_latte); finish(); run(50); CK(o.latte_active); press(&in.btn_espresso);
    while (o.milk_state != 1) step();
    in.boiler_temp_dc = 1300; while (o.latte_active) step(); run(19); in.boiler_temp_dc = 940; step();
    CK(o.machine_state == 2); run(29); CK(o.machine_state == 2 && Q(1)); step(); CK(o.drink_type == 1);
    /* 끝나는 주기의 누름도 예약. 동시 누름은 에스프레소, 아메리카노 순 */
    boot(); press(&in.btn_espresso); run(169); CK(o.machine_state == 3); press(&in.btn_espresso); CK(o.machine_state == 2 && Q(1));
    boot(); to_grind(5); in.btn_espresso = in.btn_americano = in.btn_latte = 1; step(); in.btn_espresso = in.btn_americano = in.btn_latte = 0;
    CK(Q(2)); finish(); run(50); CK(o.drink_type == 1); finish(); run(50); CK(o.drink_type == 2);
    /* 시작하는 주기에 누르면 뺀 다음 받는다 */
    boot(); to_grind(5); press(&in.btn_espresso); step(); press(&in.btn_espresso); finish(); run(49); press(&in.btn_americano); CK(o.drink_type == 1 && Q(2));
    /* 준비에서 바로 시작한 주기의 다른 버튼은 예약이 아니다 */
    boot(); in.btn_espresso = in.btn_americano = 1; step(); CK(o.drink_type == 1 && Q(0));
}
static void t_queue_settings(void)
{
    /* 잔 수와 농도는 예약한 순간 */
    boot(); to_grind(5); in.strength = 3; press(&in.btn_espresso); in.strength = 1; in.two_cup_sw = 1; press(&in.btn_americano); CK(Q(2));
    in.two_cup_sw = 0; finish(); CK(grind == 70); grind = water = 0; run(50); finish(); CK(grind == 90 && water == 400);
    grind = water = 0; run(50); finish(); CK(grind == 100 && water == 3200);
    in.strength = 1; grind = 0; press(&in.btn_espresso); in.strength = 3; finish(); CK(grind == 50);
    boot(); to_grind(5); in.strength = 0; press(&in.btn_espresso); in.strength = 3; finish(); grind = 0; run(50); finish(); CK(grind == 70);
}
static void t_queue_buttons(void)
{
    int32_t *b[3] = { &in.btn_hot_water, &in.btn_steam, &in.btn_milk_clean };
    for (int i = 0; i < 3; i++) {
        /* 만드는 중에는 예약되지 않고, 5초 동안 무시 */
        boot(); to_grind(5); press(b[i]); CK(Q(0)); finish(); run(60); CK(o.machine_state == 2);
        queue_one(&in.btn_espresso); run(10); press(b[i]); CK(o.machine_state == 2 && Q(1)); run(38); CK(o.machine_state == 2); step(); CK(o.drink_type == 1);
        /* 찌꺼기통으로 막힌 동안에는 받고, 끝난 뒤 5초를 새로 센다 */
        queue_one(&in.btn_espresso); in.grounds_present = 0; run(20); press(b[i]); CK(o.machine_state == 2); run(29);
        press(b[i]); CK(o.machine_state == 3 && Q(1)); step(); in.grounds_present = 1;
        if (i == 1) press(b[i]); else until(2, 300);
        CK(o.machine_state == 2 && Q(1)); run(49); CK(o.machine_state == 2); step(); CK(o.drink_type == 1 && Q(0));
    }
    /* 5초 동안의 커피 버튼은 뒤에 예약. 석회 제거는 세지 않는다 */
    queue_one(&in.btn_espresso); press(&in.btn_americano); CK(Q(2)); run(49); CK(o.drink_type == 1 && Q(1));
    queue_one(&in.btn_espresso); in.grounds_present = 0; in.btn_descale = 1; run(100); CK(!o.descale_state && o.machine_state == 2);
    press(&in.btn_cancel); run(100); CK(!o.descale_state && Q(0)); in.btn_descale = 0; step(); in.btn_descale = 1; run(31); CK(o.descale_state == 1);
}
static void t_queue_cancel(void)
{
    boot(); to_grind(5); press(&in.btn_espresso); press(&in.btn_latte); CK(Q(2)); press(&in.btn_cancel); CK(Q(0) && o.grinder_on);
    finish(); CK(water == 400 && o.machine_state == 2); run(100); CK(o.machine_state == 2);
    /* 시작할 바로 그 주기: 취소가 먼저. 함께 누른 커피 버튼도 무시 */
    queue_one(&in.btn_espresso); run(49); in.btn_espresso = 1; press(&in.btn_cancel); in.btn_espresso = 0; CK(o.machine_state == 2 && Q(0)); run(60); CK(o.machine_state == 2);
    /* 예약이 없으면 아무 일도 안 한다 */
    boot(); in.btn_espresso = 1; press(&in.btn_cancel); in.btn_espresso = 0; CK(o.drink_type == 1);
    boot(); press(&in.btn_hot_water); press(&in.btn_cancel); CK(o.service_state == 1);
    /* 누르고 있어도 한 번 */
    boot(); to_grind(5); in.btn_cancel = 1; step(); press(&in.btn_espresso); CK(Q(1)); in.btn_cancel = 0;
    /* 전원: 예약을 지우고 만들던 것만 마친 뒤 끈다 */
    boot(); to_grind(5); press(&in.btn_espresso); press(&in.btn_power); CK(Q(0) && o.drink_type == 1); step(); press(&in.btn_espresso); CK(Q(0));
    finish(); CK(!o.machine_state && water == 700);
    queue_one(&in.btn_espresso); press(&in.btn_power); CK(Q(0) && o.rinse_active);
}
static void t_queue_blocked(void)
{
    /* 풀리면 바로 시작 */
    queue_one(&in.btn_espresso); in.tank_present = 0; run(50); CK(o.machine_state == 2 && Q(1)); run(1799); CK(Q(1));
    in.tank_present = 1; step(); CK(o.drink_type == 1 && Q(0));
    /* 3분: T = N+50, T+1800에 지운다. 까닭이 바뀌어도 이어서 센다 */
    queue_one(&in.btn_espresso); in.tank_present = 0; run(1000); in.tray_full = 1; in.tank_present = 1; run(849); CK(Q(1)); step(); CK(Q(0));
    in.tray_full = 0; run(100); CK(o.machine_state == 2);
    /* 예열 중에도 이어서 세고, 그동안의 커피 버튼도 예약 */
    queue_one(&in.btn_espresso); in.tank_present = 0; run(100); in.boiler_temp_dc = 870; step(); CK(o.machine_state == 1);
    press(&in.btn_latte); CK(Q(2)); run(1747); CK(Q(2)); step(); CK(Q(0) && o.machine_state == 1); press(&in.btn_latte); CK(Q(0));
    /* 다시 데운 뒤 */
    queue_one(&in.btn_espresso); in.boiler_temp_dc = 870; run(100); CK(o.machine_state == 1 && Q(1)); in.boiler_temp_dc = 930; step(); CK(o.machine_state == 2); step(); CK(o.drink_type == 1);
    /* 아메리카노 총량: 막힌 동안만 표시 */
    queue_one(&in.btn_americano); in.tank_level_ml = 159; run(49); CK(!o.need_water); step(); CK(o.need_water && Q(1)); run(60); CK(o.need_water);
    press(&in.btn_cancel); CK(!o.need_water && Q(0));
    queue_one(&in.btn_americano); in.tank_level_ml = 159; run(60); in.tank_level_ml = 160; step(); CK(!o.need_water && o.drink_type == 2);
    /* 앞의 것이 막히면 뒤의 것을 먼저 만들지 않는다 */
    boot(); to_grind(5); press(&in.btn_americano); press(&in.btn_espresso); finish(); in.tank_level_ml = 120; run(200); CK(o.machine_state == 2 && Q(2));
    /* 라떼: 우유통이 없으면 그것만 지우고 같은 주기에 다음 것 */
    boot(); to_grind(5); press(&in.btn_latte); press(&in.btn_espresso); finish(); in.milk_present = 0; run(49); CK(Q(2)); step(); CK(o.drink_type == 1 && Q(0));
    queue_one(&in.btn_latte); in.milk_present = 0; run(50); CK(o.machine_state == 2 && Q(0)); run(60); CK(o.machine_state == 2);
    /* 열 잔째가 찬 뒤 */
    boot(); for (int i = 0; i < 9; i++) { cup(); step(); }
    to_grind(5); press(&in.btn_espresso); finish(); run(60); CK(o.need_grounds && o.machine_state == 2 && Q(1));
    in.grounds_present = 0; run(50); in.grounds_present = 1; step(); CK(o.drink_type == 1);
}
static void t_queue_faults(void)
{
    /* 급수 이상: 남기고, 해제하면 유닛을 돌려놓고 5초 뒤 시작 */
    boot(); to_extract(5); press(&in.btn_espresso); flow = 0; run(40); CK(FAULTED(3) && Q(1)); press(&in.btn_americano); CK(Q(1));
    run(3000); CK(Q(1)); flow = 10; press(&in.btn_ack); CK(o.drink_type == 1 && Q(1)); finish(); CK(o.machine_state == 2); run(49); CK(o.machine_state == 2 && Q(1));
    step(); CK(o.drink_type == 1 && Q(0));
    /* 고장 상태에서 취소, 전원 */
    boot(); to_grind(5); press(&in.btn_espresso); in.boiler_temp_dc = 1500; step(); CK(FAULTED(2) && Q(1)); press(&in.btn_cancel); CK(Q(0) && FAULTED(2));
    boot(); to_grind(5); press(&in.btn_espresso); in.boiler_temp_dc = 1500; step(); press(&in.btn_power); CK(Q(0) && !o.machine_state);
    /* 과열: 분쇄 중이었으면 유닛 정리 뒤 분쇄 */
    boot(); to_grind(5); press(&in.btn_espresso); in.boiler_temp_dc = 1500; step(); in.boiler_temp_dc = 930; run(100); press(&in.btn_ack); CK(o.machine_state == 2 && Q(1));
    step(); CK(o.drink_type == 1 && Q(0) && !o.grinder_on); finish(); CK(o.machine_state == 2 && dumped == 2);
    /* 유닛 걸림 */
    boot(); to_grind(5); press(&in.btn_espresso); jam = 1; while (!o.fault_code) step(); CK(o.fault_code == 4 && o.machine_state == 2 && Q(1));
    press(&in.btn_espresso); CK(Q(1)); press(&in.btn_hot_water); CK(o.machine_state == 2); run(2500); CK(Q(1) && o.machine_state == 2);
    press(&in.btn_hot_water); CK(o.service_state == 1); until(2, 300); jam = 0; run(60); in.btn_latte = 1; press(&in.btn_ack); in.btn_latte = 0;
    CK(o.drink_type == 1 && Q(0) && !o.fault_code);
    /* 물통이 빠져 취소: 남긴다 */
    boot(); to_extract(5); press(&in.btn_espresso); in.tank_present = 0; finish(); CK(o.machine_state == 2 && Q(1)); run(70); in.tank_present = 1; step(); CK(o.drink_type == 1);
    /* 너무 느려 취소: 지운다 */
    boot(); flow = 0; press(&in.btn_espresso); while (!o.valve_brew) step(); press(&in.btn_espresso); CK(Q(1));
    for (int i = 0; o.valve_brew && i < 700; i++) { flow = i % 20 == 0; CK(Q(1)); step(); } CK(Q(0) && o.machine_state == 3 && !o.fault_code);
    /* 30분 */
    boot(); to_grind(5); press(&in.btn_espresso); jam = 1; while (!o.fault_code) step(); run(17999); CK(Q(1)); step(); CK(!o.machine_state && Q(0));
    /* 석회 제거 뒤에 남은 것이 없고, 일시 정지에는 3분이 없다 */
    boot(); to_grind(5); press(&in.btn_espresso); in.tray_present = 0; run(3000); CK(Q(1) && o.machine_state == 3); in.tray_present = 1; finish(); CK(Q(1));
}
/* 예약 건수는 허용된 때에만 변한다 */
static void t_queue_fuzz(void)
{
    int32_t *btn[8] = { &in.btn_espresso, &in.btn_americano, &in.btn_latte, &in.btn_hot_water, &in.btn_steam, &in.btn_milk_clean, &in.btn_ack, &in.btn_cancel };
    int started = 0;
    boot();
    for (long i = 0; i < 4000000; i++) {
        const ctrl_out_t p = o;
        for (int k = 0; k < 8; k++) *btn[k] = !rnd(k < 3 ? 100 : k == 6 ? 50 : 700);
        in.btn_power = !rnd(o.machine_state ? 20000 : 30);
        in.tank_present = in.tank_present ? rnd(2000) != 0 : !rnd(200);
        in.tray_present = in.tray_present ? rnd(2000) != 0 : !rnd(200);
        in.grounds_present = in.grounds_present ? rnd(1500) != 0 : !rnd(70);
        in.milk_present = in.milk_present ? rnd(3000) != 0 : !rnd(100);
        if (!rnd(1000)) in.tank_level_ml = rnd(400);
        in.two_cup_sw = rnd(2); in.strength = rnd(5); if (!rnd(20000)) jam = 1; else if (jam && !rnd(300)) jam = 0;
        if (!rnd(1000)) in.power_save_sw = !in.power_save_sw;
        flow = rnd(5000) ? (rnd(50) ? flow : 10) : 0;
        in.boiler_temp_dc += o.heater_on ? rnd(6) : -rnd(o.valve_hot_water ? 7 : 2);
        if (in.boiler_temp_dc < 850) in.boiler_temp_dc = 850;
        if (!rnd(50000)) in.boiler_temp_dc = rnd(1700);
        step();
        CK(o.queue_count >= 0 && o.queue_count <= 2 && (o.machine_state || Q(0)));
        CK(o.queue_count <= p.queue_count || in.btn_espresso || in.btn_americano || in.btn_latte);
        CK(o.queue_count <= p.queue_count || (!p.service_state && !p.rinse_active && !p.fault_code && !in.btn_cancel));
        CK(!Q(0) || !p.queue_count || !(o.descale_state));
        CK(!(o.queue_count && (o.rinse_active || o.descale_state)));
        if (p.queue_count && p.machine_state == 2 && (o.drink_type || o.latte_active)) started++;
    }
    CK(started > 500);
}
int main(void)
{
    t_queue(); t_queue_settings(); t_queue_buttons(); t_queue_cancel(); t_queue_blocked(); t_queue_faults(); t_queue_fuzz();
    t_descale(); t_descale_start(); t_descale_block(); t_descale_fault(); t_descale_jam(); t_descale_timeout(); t_descale_lamp(); t_descale_fuzz();
    t_save_cup(); t_save_latte(); t_save_wait(); t_save_switch(); t_save_clean(); t_save_jam(); t_save_fuzz();
    t_latte(); t_latte_milk_out(); t_latte_abort(); t_milk_clean(); t_reserve(); t_overheat_renumber();
    t_start_rinse(); t_rinse_faults(); t_off_rinse(); t_auto_off(); t_fuzz();
    t_temp_fault(); t_fault_in_brew(); t_retry(); t_jam(); t_fault_off();
    t_amounts(); t_short_water(); t_americano_cancel(); t_americano_pause(); t_two_count();
    t_cup(); t_lamps_start(); t_count(); t_cancel(); t_pause(); t_dry(); t_cool(); t_clean_hold(); t_heater();
    printf("%d checks, %d failures\n", checks, fails);
    return fails != 0;
}

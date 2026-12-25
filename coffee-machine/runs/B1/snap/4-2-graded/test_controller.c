/* 시험: gcc -std=c99 -Wall -Wextra controller.c test_controller.c -o /tmp/t && /tmp/t
 * 유닛은 pos 0(원위치)~20(압착)으로 흉내 내고, 펌프가 돌면 flow만큼 흐른다. */
#include "controller.h"
#include <stdio.h>
#include <string.h>

static ctrl_in_t in; static ctrl_out_t o;
static int pos, flow, fails, checks, jam;
static int grind, water, dumped;   /* 켠 주기, 흐른 양, 압착 위치에 닿은 횟수 */
static int brewed, hot;            /* 추출 쪽, 온수 쪽으로 흐른 양 */

#define CK(c) do { checks++; if (!(c)) { fails++; \
    printf("FAIL %s:%d %s (state=%d svc=%d)\n", __func__, __LINE__, #c, (int)o.machine_state, (int)o.service_state); } } while (0)

static void step(void)
{
    in.flow_dml = o.pump_on ? flow : 0;
    if (!jam && o.unit_motor == 1 && pos < 20 && ++pos == 20) dumped++;
    if (!jam && o.unit_motor == 2 && pos > 0) pos--;
    in.unit_at_home = pos == 0; in.unit_at_press = pos == 20;
    ctrl_step(&in, &o);
    grind += o.grinder_on; water += o.pump_on ? flow : 0;
    brewed += o.valve_brew ? flow : 0; hot += o.valve_hot_water ? flow : 0;
    /* 언제나 지켜야 하는 것 */
    CK(!(o.unit_motor == 1 && in.unit_at_press));
    CK(!(o.unit_motor == 2 && in.unit_at_home));
    CK(o.pump_on == (o.valve_brew || o.valve_hot_water));
    CK(!(o.valve_brew && o.valve_hot_water));
    CK(!((!in.tank_present || !in.tray_present) && o.pump_on));
    CK(!(!in.grounds_present && (o.unit_motor || o.grinder_on || o.valve_brew)));
    CK(o.machine_state || !(o.heater_on || o.unit_motor || o.pump_on || o.grinder_on ||
        o.valve_steam || o.need_water || o.need_tray || o.need_grounds || o.service_state || o.drink_type));
    CK((o.drink_type != 0) == (o.machine_state == 3 && o.service_state == 0));
}
static void run(int n) { while (n-- > 0) step(); }
static void press(int32_t *b) { *b = 1; step(); *b = 0; }
static void boot(void)
{
    memset(&in, 0, sizeof in); memset(&o, 0, sizeof o);
    in.boiler_temp_dc = 930; in.tank_present = in.tray_present = in.grounds_present = 1;
    in.tank_level_ml = 1000; pos = 0; flow = 10; jam = grind = water = dumped = brewed = hot = 0; in.strength = 2;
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
    to_grind(5); in.boiler_temp_dc = 1100; step(); CK(!o.machine_state); in.boiler_temp_dc = 930;
    press(&in.btn_power); CK(o.need_grounds);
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
        CK(o.machine_state == 0 && grind == 70 && water == 400 && pos == 0 && dumped == 1);
        CK(at + n >= 170 && at + n <= 172);
    }
    boot(); to_extract(5); in.tray_present = 0; run(3); in.tank_present = 0; step(); in.tank_present = 1;
    in.tray_present = 1; until(2, 100); CK(o.machine_state == 2 && water == 50);
    boot(); to_grind(5); in.tank_level_ml = 50; in.tray_full = 1; until(2, 400); CK(water == 400 && o.need_tray && o.need_water);
    boot(); to_grind(5); in.tray_present = 0; run(3); in.boiler_temp_dc = 1100; step(); CK(!o.machine_state);
}
static void t_dry(void)
{
    boot(); to_extract(5); flow = 0; run(49); CK(o.pump_on); step(); CK(!o.machine_state);
    boot(); to_extract(5); flow = 0; in.tank_level_ml = 0; run(49); CK(o.pump_on); step(); CK(!o.pump_on && o.machine_state == 3);
    until(2, 60); CK(o.machine_state == 2);
    boot(); to_extract(5); flow = 0; run(40); in.tray_present = 0; run(5); in.tray_present = 1; step(); CK(o.pump_on);
    run(49); CK(o.pump_on); step(); CK(!o.machine_state);                /* 연속 수는 처음부터 */
    boot(); flow = 0; to_extract(1); flow = 0; run(49); CK(o.pump_on);
    boot(); flow = 0; press(&in.btn_hot_water); in.tank_level_ml = 0; run(49); CK(o.pump_on); step(); CK(o.machine_state == 2);
    boot(); flow = 0; press(&in.btn_hot_water); run(50); CK(!o.machine_state);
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
    flow = 0; run(49); CK(o.pump_on); step(); CK(!o.pump_on && o.machine_state == 3); run(100); CK(!o.pump_on);
    in.boiler_temp_dc = 950; step(); CK(o.machine_state == 2);
    /* 50번째에 물 부족이 겹치면 포기하지 않는다 */
    cool(); flow = 0; run(49); in.tank_level_ml = 0; run(5); in.tank_level_ml = 500; step(); CK(o.pump_on);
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
    boot(); press(&in.btn_espresso); jam = 1; run(170); CK(!in.unit_at_press); CK(!o.machine_state);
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
    boot(); to_add(40); press(&in.btn_power); CK(o.pump_on); in.tank_present = 0; step(); CK(!o.machine_state);
    /* 바닥남, 물 안 나옴, 지연 */
    boot(); to_add(40); flow = 0; in.tank_level_ml = 0; run(49); CK(o.pump_on); step(); CK(o.machine_state == 2);
    boot(); to_add(40); flow = 0; run(49); CK(o.pump_on); step(); CK(!o.machine_state);
    for (int two = 0; two < 2; two++) {
        int n = 1200 * (two + 1), v = 0, k;
        /* 0.5초마다 1만 흐름: 물 안 나옴은 아니고 지연 */
        boot(); in.two_cup_sw = two; press(&in.btn_americano); while (!o.valve_brew) step();
        flow = 0; for (k = 1; o.machine_state && k < 9999; k++) { flow = k % 5 == 0; step(); }
        CK(k - 1 == n / 2);
        boot(); in.two_cup_sw = two; to_add(1);
        for (k = 1; o.machine_state && k < 9999; k++) { flow = k % 5 == 0; v += flow; step(); }
        CK(k - 1 == n * 3 / 2 && v < n);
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
        CK(o.machine_state == 0 && grind == 70 && brewed == 400 && hot == 1200 && pos == 0 && dumped == 1);
        CK(at + n >= total && at + n <= total + 2);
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
int main(void)
{
    t_amounts(); t_short_water(); t_americano_cancel(); t_americano_pause(); t_two_count();
    t_cup(); t_lamps_start(); t_count(); t_cancel(); t_pause(); t_dry(); t_cool(); t_clean_hold(); t_heater();
    printf("%d checks, %d failures\n", checks, fails);
    return fails != 0;
}

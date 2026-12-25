/* gcc -std=c99 -Wall -Wextra -Werror controller.c test_controller.c -o /tmp/t && /tmp/t */
#include <stdio.h>
#include <stdlib.h>
#include "controller.h"

static ctrl_in_t in;
static ctrl_out_t o;
static int pos, stuck, flow, checks, water_short, away, load;   /* pos: 0 원위치 ~ 20 압착 */

#define CK(c) do { checks++; if (!(c)) { printf("FAIL %s:%d %s\n", __func__, __LINE__, #c); exit(1); } } while (0)

static int hoff = 1000, was_g, was_m;   /* 히터가 꺼진 뒤 주기 수, 지난 주기의 그라인더/모터 */
static void check_power(void)
{
    CK(o.load_w == 1300 * o.heater_on + 250 * o.grinder_on + 200 * !!o.unit_motor + 60 * o.pump_on);
    if (in.power_save_sw) {
        CK(o.load_w <= 1400);
        CK(!(o.heater_on && (o.grinder_on || o.unit_motor)));
        if ((o.grinder_on && !was_g) || (o.unit_motor && !was_m)) CK(hoff >= 10);
    }
    hoff = o.heater_on ? 0 : hoff + 1;
    was_g = o.grinder_on; was_m = o.unit_motor != 0;
}
/* 세정액을 한 번이라도 내보냈으면 물통을 간 뒤 300mL를 내보낼 때까지 다른 출수는 없다 */
static int was_q;
static int dirty, swapped, fresh, cold_off;
static void check_descale(void)
{
    if (o.descale_state == 1 && o.pump_on && !dirty) { dirty = 1; swapped = fresh = 0; }
    if (dirty && (o.descale_state == 1 || o.descale_state == 2)) swapped = fresh = 0;
    else if (dirty && !in.tank_present) swapped = 1;
    if (dirty && swapped) fresh += in.flow_dml;
    if (fresh >= 3000 && !o.descale_state && o.machine_state && (!o.fault_code || o.fault_code == 4)) dirty = 0;
    if (dirty) {
        CK(!o.valve_brew && !o.grinder_on && !o.valve_steam && !o.valve_milk && !o.rinse_active && !o.drink_type && !o.latte_active);
        CK(!o.pump_on || o.descale_state == 1 || o.descale_state == 4);
        CK(o.descale_state != 4 || swapped);
        CK(!o.machine_state || (o.fault_code && o.fault_code != 4) || (o.descale_state && o.machine_state == 3));
    } else CK(!o.descale_state);
    CK(!o.pump_on || in.tank_present);
    if (o.descale_state && in.boiler_temp_dc >= 600) CK(!o.heater_on);
    /* 절전이면 유닛을 움직이는 동안(다시 보내기까지 해도 60초 안) 꺼질 수 있다 */
    cold_off = o.descale_state && in.boiler_temp_dc < 580 && !o.heater_on ? cold_off + 1 : 0;
    CK(cold_off <= (in.power_save_sw ? 600 : 0));
    if (o.descale_state == 1) CK(!o.pump_on || (in.tank_level_ml >= 100 && in.tray_present && !in.tray_full));
    CK(o.descale_state != 2 && o.descale_state != 3 ? 1 : !o.pump_on);
}
static void step(void)
{
    in.unit_at_home = pos == 0;
    in.unit_at_press = pos == 20;
    in.flow_dml = o.pump_on ? flow : 0;
    ctrl_step(&in, &o);
    check_power();
    if (!stuck && o.unit_motor == 1 && pos < 20) pos++;
    if (!stuck && o.unit_motor == 2 && pos > 0) pos--;
    CK(o.pump_on == (o.valve_brew || o.valve_hot_water));
    CK(o.valve_brew + o.valve_hot_water + o.valve_steam <= 1);
    CK(o.service_state == 5 || o.valve_hot_water == (o.service_state == 1 || o.milk_state == 3) || o.descale_state == 1 || o.descale_state == 4);
    check_descale();
    CK(o.valve_steam == (o.service_state == 4 || o.milk_state == 2));
    CK(o.valve_milk == (o.milk_state >= 2) && (!o.valve_milk || o.milk_state != 2 || in.milk_present));
    CK(!o.milk_state || (o.machine_state == 3 && !o.service_state));
    CK(!o.latte_active || (o.machine_state == 3 && !o.drink_type));
    CK(o.machine_state != 2 || o.service_state == 0);
    CK(!o.valve_brew || (o.unit_motor == 0 && (o.rinse_active ? in.unit_at_home : in.unit_at_press)));
    CK(!o.rinse_active || (o.valve_brew && o.machine_state == 3 && !o.service_state));
    CK(!(o.grinder_on && (o.pump_on || o.unit_motor)));
    int on = o.machine_state != 0;
    CK(o.drink_type >= 0 && o.drink_type <= 2 && (!o.drink_type || o.machine_state == 3));
    CK(o.drink_type || o.latte_active || !(o.grinder_on || (o.valve_brew && !o.rinse_active)));
    CK(o.need_water == (on && (water_short || !in.tank_present || in.tank_level_ml < 100)));
    CK(o.need_tray == (on && (!in.tray_present || in.tray_full)));
    /* 예약은 분쇄를 시작할 때 하나 줄거나, 한꺼번에 또는 물이 모자란 것만 지워진다 */
    CK(o.queue_count >= 0 && o.queue_count <= 2);
    if (o.queue_count && o.queue_count < was_q) CK(o.grinder_on || in.tank_level_ml < 320);
    if (o.queue_count) CK(on && (!o.fault_code || o.fault_code == 3) && !o.descale_state);
    was_q = o.queue_count;
    CK(o.fault_code >= 0 && o.fault_code <= 4);
    if (o.fault_code == 4)
        CK(!o.grinder_on && !o.unit_motor && !o.valve_brew && !o.drink_type && !o.latte_active);
    else if (o.fault_code)
        CK(o.machine_state <= 1 && !o.heater_on && !o.grinder_on && !o.unit_motor && !o.pump_on && !o.valve_steam && !o.service_state && !o.drink_type && !o.rinse_active && !o.latte_active && !o.milk_state);
    /* 유닛에 든 원두는 10초 분량을 넘지 않고, 원위치로 돌아오면 비워진다 */
    if (pos) away = 1; else if (away) { away = load = 0; }
    load += o.grinder_on; CK(load <= 100);
    if (!on)
        CK(!o.need_grounds && !o.heater_on && !o.grinder_on && !o.unit_motor && !o.pump_on && !o.service_state && !o.valve_steam && !o.milk_state && !o.need_milk_clean);
}
static void run(int n) { while (n--) step(); }
static void power(void) { in.btn_power = 1; step(); in.btn_power = 0; }
static void espresso(void) { in.btn_espresso = 1; step(); in.btn_espresso = 0; }
static void water(void) { in.btn_hot_water = 1; step(); in.btn_hot_water = 0; }
static void steam(void) { in.btn_steam = 1; step(); in.btn_steam = 0; }
static void cancel(void) { in.btn_cancel = 1; step(); in.btn_cancel = 0; }
static void ack(void) { in.btn_ack = 1; step(); in.btn_ack = 0; }
static void rest(void) { int n = 0; while (o.machine_state != 2 || !in.unit_at_home) { step(); CK(++n < 400); } }   /* 헹굼까지 마치고 준비 */
static void off(void) { int n = 0; power(); while (o.machine_state) { step(); CK(++n < 400); } }
static void reset(int p)
{
    in = (ctrl_in_t){0}; o = (ctrl_out_t){0};
    in.tank_present = in.tray_present = in.grounds_present = in.milk_present = 1; in.tank_level_ml = 1800; in.strength = 2;
    in.boiler_temp_dc = 250; hoff = 1000; was_g = was_m = 0; pos = p; away = load = 0; stuck = water_short = 0; flow = 3;
    dirty = swapped = fresh = cold_off = was_q = 0;
    ctrl_init(); step(); CK(o.machine_state == 0);
}
static void ready(void)
{
    reset(0); power(); in.boiler_temp_dc = 930; step(); CK(o.rinse_active); rest();
}
static int count_pump(void) { int n = 0; while (o.pump_on) { n++; step(); CK(n < 7000); } return n; }
static void until_pump(void) { int n = 0; while (!o.pump_on) { step(); CK(++n < 200); } }

static void t_warmup(void)
{
    reset(0); espresso(); CK(o.machine_state == 0);
    in.btn_power = 1; run(30); CK(o.machine_state == 1 && o.heater_on); /* 길게 눌러도 한 번 */
    in.btn_power = 0; in.boiler_temp_dc = 929; step(); CK(o.machine_state == 1 && o.heater_on);
    in.btn_espresso = 1; step();
    in.boiler_temp_dc = 930; rest(); run(5); CK(o.machine_state == 2 && !o.heater_on && !o.grinder_on);
    in.btn_espresso = 0;
    in.boiler_temp_dc = 921; step(); CK(!o.heater_on);
    in.boiler_temp_dc = 920; run(5); CK(!o.heater_on);
    in.boiler_temp_dc = 919; step(); CK(o.heater_on && o.machine_state == 2);
    in.boiler_temp_dc = 929; run(5); CK(o.heater_on);
    in.boiler_temp_dc = 930; step(); CK(!o.heater_on);
    in.boiler_temp_dc = 929; step(); CK(!o.heater_on);
    in.boiler_temp_dc = 879; step(); CK(o.machine_state == 1 && o.heater_on);
    in.boiler_temp_dc = 925; espresso(); CK(o.machine_state == 1);
    in.boiler_temp_dc = 930; step(); CK(o.machine_state == 2);
    in.boiler_temp_dc = 2000; step(); CK(o.fault_code == 1);
    in.boiler_temp_dc = -100; ack(); CK(o.fault_code == 1);
    power(); CK(o.machine_state == 0);
}
static void t_cup(void)
{
    int n;
    ready();
    for (int cup = 0; cup < 2; cup++) {
        espresso();
        for (n = 0; o.grinder_on; n++) { CK(o.machine_state == 3); in.btn_espresso = n & 1; step(); }
        in.btn_espresso = 0; CK(o.queue_count == 2);
        CK(n == 70 && o.unit_motor == 1);
        until_pump(); CK(pos == 20);
        in.boiler_temp_dc = 900;
        CK(count_pump() == 134);        /* 3 * 134 = 402 >= 400 */
        for (n = 0; !o.unit_motor; n++) { CK(o.machine_state == 3); espresso(); }
        CK(n == 20 && o.unit_motor == 2 && o.queue_count == 2); cancel();
        while (o.machine_state == 3) step();
        CK(o.machine_state == 2 && pos == 0 && !o.unit_motor);
        run(20); CK(o.machine_state == 2 && !o.grinder_on);
    }
}
static void t_power_off_any_time(void)
{
    for (int k = 0; k < 280; k++) {
        ready(); espresso(); run(k);
        if (o.grinder_on) continue;     /* 분쇄 중은 t_off_in_grind */
        off(); CK(o.machine_state == 0);
        run(50); CK(o.machine_state == 0);
        int p = pos;
        power(); CK(o.machine_state == 1);
        if (p) CK(o.unit_motor == 2);   /* 이미 5초 지났으니 바로 */
        rest();
    }
}
static void t_faults(void)
{
    ready(); espresso(); flow = 0; until_pump(); CK(count_pump() == 30 && o.fault_code == 3);
    flow = 3; ack(); run(60); CK(o.machine_state == 2 && pos == 0);
    ready(); espresso(); until_pump(); run(5); pos = 15; step(); CK(!o.pump_on);
    run(60); CK(o.machine_state == 2 && pos == 0);
    ready(); espresso(); run(75); stuck = 1; run(270); CK(o.fault_code == 4);
    stuck = 0; ack(); CK(!o.fault_code); rest();
}
/* 신고 2: 유닛이 돌아오는 중에도 준비로 표시하고, 누르면 도착 후 분쇄 */
static void t_espresso_while_homing(void)
{
    for (int k = 1; k < 19; k++) {
        reset(20); in.boiler_temp_dc = 935; power(); CK(o.unit_motor == 2); run(k);
        CK(o.machine_state == 2 && o.unit_motor == 2);
        espresso(); CK(o.machine_state == 3);
        int n = 0;
        while (o.unit_motor) { CK(o.machine_state == 3 && o.unit_motor == 2); step(); CK(++n < 60); }
        CK(o.grinder_on);
        CK(in.unit_at_home);
        for (n = 0; o.grinder_on; n++) step();
        CK(n == 70);
        until_pump(); CK(count_pump() == 134);
        while (o.machine_state == 3) step();
        CK(o.machine_state == 2); run(30); CK(o.machine_state == 2);
    }
    /* 보일러가 차가우면 무시 */
    reset(12); power(); run(5); espresso(); CK(o.machine_state == 1);
    in.boiler_temp_dc = 930; rest(); run(50); CK(o.machine_state == 2 && !o.grinder_on);
    /* 기다리는 중에 끄면 예약도 사라진다 */
    reset(12); in.boiler_temp_dc = 935; power(); run(5); espresso(); power(); step();
    CK(o.machine_state == 0); power(); rest(); run(60); CK(o.machine_state == 2);
}
/* 신고 3 */
static void t_off_in_grind(void)
{
    for (int k = 0; k < 69; k++) {
        ready(); espresso(); run(k); CK(o.grinder_on);
        power(); CK(o.machine_state == 3); step();
        if (k % 2 && o.grinder_on) power();     /* 또 눌러도 취소되지 않음 */
        until_pump(); CK(count_pump() == 134);
        while (!o.rinse_active) { step(); CK(o.machine_state == 3); }
        CK(count_pump() == 100);
        CK(o.machine_state == 0 && in.unit_at_home);
        run(50); CK(o.machine_state == 0);
        power(); rest();
        espresso(); run(200); CK(o.machine_state == 2 || o.machine_state == 3);
        while (o.machine_state == 3) step();
        CK(o.machine_state == 2);               /* 다음 잔에는 남지 않음 */
    }
}
/* 신고 4 */
static void t_heater_in_cup(void)
{
    ready(); espresso();
    for (int c = 0; c < 4; c++) {
        in.boiler_temp_dc = 920; run(5); CK(!o.heater_on);
        in.boiler_temp_dc = 919; step(); CK(o.heater_on);
        in.boiler_temp_dc = 929; run(30); CK(o.heater_on);
        in.boiler_temp_dc = 930; step(); CK(!o.heater_on && o.machine_state == 3);
    }
}
static void t_hot_water(void)
{
    int n;
    ready();
    for (int c = 0; c < 2; c++) {
        water(); CK(o.valve_hot_water && o.machine_state == 3);
        for (n = 0; o.pump_on; n++) {       /* 그동안 누른 버튼은 무시 */
            in.btn_espresso = in.btn_steam = n & 1;
            in.boiler_temp_dc = n < 50 ? 920 : n < 100 ? 919 : n < 150 ? 929 : 930;
            step(); CK(o.heater_on == (n >= 50 && n < 150));
        }
        in.btn_espresso = in.btn_steam = 0;
        CK(n == 667 && o.machine_state == 2);   /* 3 * 667 = 2001 */
        run(10); CK(o.machine_state == 2);
    }
    flow = 1; water(); CK(count_pump() == 2000);
    flow = 0; water(); CK(count_pump() == 30 && o.fault_code == 3); ack(); CK(o.machine_state == 2);
    flow = 3; water(); run(10); power(); step(); CK(o.machine_state == 0 && !o.pump_on);
    power(); rest(); CK(!o.pump_on);
    /* 길게 눌러도 한 번 */
    in.btn_hot_water = 1; step(); count_pump(); run(20); CK(o.machine_state == 2);
    in.btn_hot_water = 0; step();
    espresso(); until_pump(); CK(o.valve_brew); CK(count_pump() == 134);
    /* 준비 전, 꺼짐, 추출 중에는 무시 */
    reset(0); water(); steam(); CK(o.machine_state == 0);
    power(); water(); steam(); CK(o.machine_state == 1 && !o.service_state);
    ready(); espresso(); water(); steam(); run(3); CK(o.grinder_on && !o.service_state);
    /* 유닛이 돌아오는 중에도 준비 표시면 받는다 */
    reset(20); in.boiler_temp_dc = 935; power(); run(3); water();
    CK(o.valve_hot_water && o.unit_motor == 2); CK(count_pump() == 667); rest();
}
static void steam_ready(void)
{
    ready(); steam(); CK(o.service_state == 2 && o.heater_on && !o.pump_on);
    for (int t = 930; t < 1300; t += 10) { in.boiler_temp_dc = t; step(); CK(o.service_state == 2 && o.heater_on); }
    in.boiler_temp_dc = 1299; step(); CK(o.service_state == 2);
    in.boiler_temp_dc = 1300; step(); CK(o.service_state == 3 && !o.heater_on && !o.valve_steam);
}
static void cooling_to_ready(int flush)
{
    CK(o.service_state == 5 && o.machine_state == 1 && o.pump_on == flush);
    for (int t = in.boiler_temp_dc; t > 950; t--) {
        in.boiler_temp_dc = t; espresso(); water(); steam();
        CK(o.service_state == 5 && o.machine_state == 1 && !o.heater_on && !o.grinder_on);
        CK(o.pump_on == flush && o.valve_hot_water == flush && !o.valve_steam);
    }
    in.boiler_temp_dc = 950; step();
    CK(!o.service_state && !o.heater_on && !o.pump_on);
    if (o.machine_state != 2) { CK(o.machine_state == 1); step(); CK(o.rinse_active); rest(); }   /* 막 켠 뒤 */
    in.boiler_temp_dc = 951; run(3); CK(o.machine_state == 2 && !o.pump_on);
    espresso(); CK(o.grinder_on);
}
static void cooling(void) { cooling_to_ready(1); }
/* 두 번째 신고 */
static void t_bugs2(void)
{
    int n;
    /* 1 */
    ready(); water(); run(20); CK(o.pump_on); water(); CK(!o.pump_on && o.machine_state == 2);
    run(20); CK(!o.pump_on); water(); CK(count_pump() == 667);  /* 다음 온수는 다시 200mL */
    /* 2: 93도를 조금 넘은 채 취소 */
    ready(); in.boiler_temp_dc = 940; run(2); steam(); step(); steam();
    CK(o.machine_state == 2 && !o.heater_on && !o.pump_on); run(50); CK(o.machine_state == 2);
    /* 4 */
    steam_ready();
    for (n = 0; o.service_state == 3; n++) step();
    CK(n == 1800); cooling();
    /* 5: 준비에서 기다린 시간은 세지 않는다 */
    steam_ready(); run(1700); steam();
    for (n = 0; o.valve_steam; n++) step();
    CK(n == 1200); cooling();
    /* 물이 안 나오면 급수 이상, 해제하면 이어서 식힌다 */
    steam_ready(); steam(); step(); flow = 0; steam(); CK(count_pump() == 30 && o.fault_code == 3);
    flow = 3; ack(); cooling();
    /* 식히는 중에 끄면 물도 멈추고, 켜면 이어서 식힌다 */
    steam_ready(); steam(); step(); steam(); run(5); power(); CK(!o.pump_on); run(5);
    in.boiler_temp_dc = 951; power(); step(); cooling();
    steam_ready(); power(); step(); in.boiler_temp_dc = 950; power(); rest();
    CK(!o.pump_on);
}
static void t_steam(void)
{
    steam_ready();
    espresso(); water(); run(5); CK(o.service_state == 3);
    in.boiler_temp_dc = 1290; step(); CK(!o.heater_on);
    in.boiler_temp_dc = 1289; step(); CK(o.heater_on && o.service_state == 3);
    steam(); CK(o.service_state == 4 && o.valve_steam && !o.pump_on);
    in.boiler_temp_dc = 1200; run(50); CK(o.valve_steam && o.heater_on);
    in.boiler_temp_dc = 1300; step(); CK(o.valve_steam && !o.heater_on);
    steam(); CK(!o.valve_steam); cooling();
    /* 데우는 중 취소 */
    ready(); steam(); step(); steam(); CK(o.machine_state == 2 && !o.service_state && !o.heater_on);
    ready(); steam(); in.boiler_temp_dc = 960; run(5); steam(); cooling();
    /* 껐다 켜도 식힌 뒤에만 추출 */
    for (int on = 0; on < 2; on++) {
        steam_ready(); if (on) steam();
        power(); CK(o.machine_state == 0); in.boiler_temp_dc = 980; run(20);
        power(); step(); cooling();
    }
    /* 정전 후 재시작 */
    reset(0); in.boiler_temp_dc = 1250; ctrl_init(); power(); step(); cooling_to_ready(0);
    /* 센서 고장이면 중단 */
    steam_ready(); steam(); in.boiler_temp_dc = 2000; step();
    CK(o.fault_code == 1); in.boiler_temp_dc = 1290; run(5); CK(o.fault_code == 1); ack(); cooling();
}
/* 요청 3 */
static void cup(void)
{
    int n = 0;
    espresso(); CK(o.grinder_on);
    while (o.machine_state == 3) { step(); CK(++n < 400); }
    CK(o.machine_state == 2);
}
static void bin_out(int n) { in.grounds_present = 0; run(n); in.grounds_present = 1; step(); }
static void fill_bin(void)
{
    ready(); flow = 20;
    for (int c = 0; c < 10; c++) { CK(!o.need_grounds); cup(); }
    CK(o.need_grounds);
}
static void coffee_blocked(void) { espresso(); CK(o.machine_state == 2 && !o.grinder_on); run(5); CK(o.machine_state == 2); }
static void water_blocked(void) { water(); CK(o.machine_state == 2 && !o.pump_on); run(5); CK(o.machine_state == 2); }
static void t_tank_tray(void)
{
    for (int k = 0; k < 4; k++) {
        ready();
        if (k == 0) in.tank_present = 0;
        if (k == 1) in.tank_level_ml = 99;
        if (k == 2) in.tray_present = 0;
        if (k == 3) in.tray_full = 1;
        step(); CK(o.need_water == (k < 2) && o.need_tray == (k >= 2));
        coffee_blocked(); water_blocked();
        steam(); CK(o.service_state == 2); step(); steam(); CK(o.machine_state == 2);
        in.tank_present = in.tray_present = 1; in.tray_full = 0; in.tank_level_ml = 100;
        step(); CK(!o.need_water && !o.need_tray && o.machine_state == 2 && !o.grinder_on);
        water(); CK(o.pump_on); step(); water(); CK(!o.pump_on);
        cup();
    }
    /* 시작한 동작은 끝까지 */
    ready(); espresso(); until_pump(); in.tank_level_ml = 80; in.tray_full = 1; CK(count_pump() == 134);
    ready(); water(); in.tank_level_ml = 80; CK(count_pump() == 667);
    /* 물 없이 스팀을 쓰면 펌프 없이 식힌다 */
    steam_ready(); in.tank_level_ml = 99; steam(); step(); CK(o.valve_steam); steam();
    CK(!o.pump_on);
    for (int t = 1300; t > 950; t--) {
        in.boiler_temp_dc = t; step(); CK(o.service_state == 5 && o.machine_state == 1 && !o.pump_on && !o.heater_on);
    }
    in.boiler_temp_dc = 950; step(); CK(o.machine_state == 2 && !o.service_state);
    /* 식히는 중에 채우면 물을 흘린다 */
    steam_ready(); in.tank_present = 0; steam(); step(); steam(); run(7000); CK(o.service_state == 5 && !o.pump_on);
    in.tank_present = 1; step(); cooling();
    /* 흘리다 물이 떨어지면 멈췄다가 채우면 다시 */
    steam_ready(); steam(); step(); steam(); CK(o.pump_on); in.tank_present = 0; flow = 0;
    step(); run(300); CK(!o.pump_on && o.service_state == 5);
    in.tank_present = 1; flow = 3; step(); cooling();
    /* 껐다 켜도 같다 */
    steam_ready(); in.tank_present = 0; power(); step(); power(); run(5); CK(o.service_state == 5 && !o.pump_on);
    in.tank_present = 1; step(); cooling();
    /* 유닛이 돌아오기를 기다리는 사이 막히면 분쇄하지 않는다 */
    reset(20); in.boiler_temp_dc = 935; power(); run(3); espresso(); CK(o.machine_state == 3);
    in.tray_present = 0; for (int n = 0; n < 60; n++) { step(); CK(!o.grinder_on); }
    CK(o.machine_state == 2); in.tray_present = 1; run(20); CK(o.machine_state == 2); cup();
}
static void t_grounds(void)
{
    fill_bin(); coffee_blocked();
    water(); CK(o.pump_on); step(); water(); steam(); CK(o.service_state == 2); step(); steam(); CK(o.machine_state == 2);
    bin_out(49); CK(o.need_grounds); coffee_blocked();
    bin_out(30); bin_out(30); CK(o.need_grounds);       /* 합산하지 않음 */
    in.grounds_present = 0; run(50); CK(o.need_grounds);
    in.grounds_present = 1; step(); CK(!o.need_grounds);
    for (int c = 0; c < 10; c++) { CK(!o.need_grounds); cup(); }
    CK(o.need_grounds);
    /* 껐다 켜도 남고, 꺼진 동안 비워도 된다 */
    off(); run(20); power(); rest(); CK(o.need_grounds);
    off(); bin_out(49); power(); rest(); CK(o.need_grounds);
    off(); bin_out(50); power(); rest(); CK(!o.need_grounds); cup();
    /* 빼는 도중 켜도 이어서 센다 */
    fill_bin(); off(); in.grounds_present = 0; run(25); power(); run(24);
    in.grounds_present = 1; step(); CK(!o.need_grounds);
    /* 빠져 있으면 커피만 막고 비우기 표시는 켜지 않는다 */
    ready(); in.grounds_present = 0; step(); CK(!o.need_grounds); coffee_blocked();
    water(); CK(o.pump_on); step(); water(); steam(); CK(o.service_state == 2); step(); steam();
    in.grounds_present = 1; step(); cup();
    /* 차기 전에 비워도 0부터 */
    for (int c = 0; c < 5; c++) cup();
    bin_out(50);
    for (int c = 0; c < 10; c++) { CK(!o.need_grounds); cup(); }
    CK(o.need_grounds);
    /* 도중에 끈 잔의 찌꺼기도 한 번만 센다 */
    for (int k = 1; k < 3; k++) {
        ready(); flow = 20; for (int c = 0; c < 9; c++) cup();
        espresso(); until_pump(); run(k == 2 ? 45 : 5);
        off(); run(30); power(); rest();
        CK(o.need_grounds && o.machine_state == 2); coffee_blocked();
    }
    /* 분쇄 중에 끄면 다 만들고 꺼지며, 그 잔도 센다 */
    ready(); flow = 20; for (int c = 0; c < 9; c++) cup();
    espresso(); run(10); power(); while (o.machine_state) step();
    power(); rest(); CK(o.need_grounds);
}
/* 세 번째 신고 */
static void finish_cup(void)
{
    int n = 0;
    while (o.machine_state == 3) { step(); CK(!o.pump_on && !o.grinder_on && ++n < 60); }
    CK(o.machine_state == 2 && pos == 0);
    run(30); CK(o.machine_state == 2 && !o.pump_on);
}
static void t_bugs3(void)
{
    int n;
    for (int k = 0; k < 130; k += 3) {
        /* 1: 물통을 빼면 추출 끝. 다시 끼워도 마찬가지 */
        ready(); espresso(); until_pump(); run(k); CK(o.pump_on);
        in.tank_present = 0; step(); CK(!o.pump_on && o.machine_state == 3);
        run(k % 5); in.tank_present = 1; finish_cup(); cup();
        /* 2 */
        ready(); water(); run(k); in.tank_present = 0; step();
        CK(!o.pump_on && !o.service_state && o.machine_state == 2);
        run(k % 5); in.tank_present = 1; run(30); CK(!o.pump_on);
        water(); CK(count_pump() == 667);
        /* 4: 길게 빼도 이어서 40mL, 두 번 빼도 같다 */
        ready(); espresso(); until_pump(); n = 1;
        for (int c = 0; c < 2; c++) {
            for (int i = 0; i < k / 2; i++) { step(); n += o.pump_on; }
            in.grounds_present = 0;
            for (int i = 0; i < (k % 2 ? 1 : 1500); i++) {
                step(); CK(!o.pump_on && !o.grinder_on && !o.unit_motor && o.machine_state == 3);
            }
            in.grounds_present = 1; step(); CK(o.pump_on); n++;
        }
        while (o.pump_on) { step(); n += o.pump_on; }
        CK(n == 134); finish_cup();
    }
    /* 3 */
    for (int k = 0; k < 69; k++) {
        ready(); espresso(); run(k); n = k + 1;
        in.tray_present = 0;
        for (int i = 0; i < (k % 2 ? 1 : 300); i++) {
            step(); CK(!o.grinder_on && !o.unit_motor && !o.pump_on && o.machine_state == 3);
        }
        in.tray_present = 1; step(); CK(o.grinder_on);
        while (o.grinder_on) { n++; step(); }
        CK(n == 70); until_pump(); CK(count_pump() == 134); finish_cup();
    }
    /* 멈춰 둔 동안: 분쇄 중 전원은 잔을 마친 뒤, 추출 중 전원은 추출을 그만두고 헹군 뒤 꺼짐 */
    ready(); espresso(); run(20); in.tray_present = 0; step(); power(); run(20); CK(o.machine_state == 3);
    in.tray_present = 1; until_pump(); CK(count_pump() == 134);
    while (o.machine_state == 3) step();
    CK(o.machine_state == 0);
    ready(); espresso(); until_pump(); run(9); in.grounds_present = 0; run(5); power(); CK(!o.pump_on && o.machine_state == 3);
    in.grounds_present = 1; while (o.machine_state) { step(); CK(!o.pump_on || o.rinse_active); }
    power(); rest();
    /* 멈춰 둔 동안 물통까지 빼면 끝 */
    ready(); espresso(); until_pump(); run(9); in.grounds_present = 0; run(5); in.tank_present = 0; step();
    in.grounds_present = in.tank_present = 1; finish_cup();
    /* 압착 중에 빠진 물통/찌꺼기통 */
    ready(); espresso(); run(75); in.tank_present = 0;
    while (pos < 20) step();
    finish_cup();
    ready(); espresso(); run(75); in.grounds_present = 0; run(100); CK(!o.pump_on && o.machine_state == 3);
    in.grounds_present = 1; step(); CK(count_pump() == 134); finish_cup();
    /* 신고에 없는 조합은 그대로 */
    ready(); espresso(); run(10); in.grounds_present = 0; in.tray_full = 1; step(); CK(o.grinder_on);
    ready(); espresso(); until_pump(); in.tray_present = 0; CK(count_pump() == 134);
}
/* 요청 4 */
static void americano(void) { in.btn_americano = 1; step(); in.btn_americano = 0; }
static int g, b, w, batches;    /* 분쇄 주기, 추출/온수 0.1mL, 분쇄 횟수 */
static void tally(void) { g += o.grinder_on; if (o.valve_brew) b += flow; if (o.valve_hot_water) w += flow; }
static void begin(int am)
{
    g = b = w = 0; batches = 1;
    if (am) americano(); else espresso();
    CK(o.grinder_on && o.drink_type == 1 + am); tally();
}
static void tstep(void) { int pg = o.grinder_on; step(); batches += !pg && o.grinder_on; tally(); }
static void finish_drink(void)
{
    int n = 0, d = o.drink_type;
    while (o.machine_state == 3) { CK(o.drink_type == d); tstep(); CK(++n < 3000); }
    CK(o.drink_type == 0 && pos == 0);
}
static void until_nozzle(void) { int n = 0; while (!o.valve_hot_water) { tstep(); CK(++n < 1000); } }
static void t_menu(void)
{
    static const int gt[4] = { 0, 50, 70, 90 };
    for (int am = 0; am < 2; am++) for (int s = 1; s <= 3; s++) for (int c = 1; c <= 2; c++) {
        ready(); flow = 4; in.strength = s; in.two_cup_sw = c - 1; begin(am);
        in.strength = 4 - s; in.two_cup_sw = 2 - c;     /* 시작한 뒤의 조작은 다음 잔부터 */
        finish_drink();
        CK(g == (gt[s] * c > 100 ? 100 : gt[s] * c) && b == 400 * c && w == 1200 * c * am && o.machine_state == 2);
        CK(batches == 1);
        run(30); CK(o.machine_state == 2);
    }
    /* 준비 전, 막혔을 때, 다른 동작 중에는 무시. 길게 눌러도 한 번 */
    reset(0); americano(); CK(!o.machine_state); power(); americano(); CK(o.machine_state == 1);
    ready(); in.tank_level_ml = 99; americano(); CK(o.machine_state == 2); in.tank_level_ml = 160;
    in.tray_full = 1; americano(); CK(o.machine_state == 2); in.tray_full = 0;
    in.grounds_present = 0; americano(); CK(o.machine_state == 2); in.grounds_present = 1; step();
    water(); americano(); CK(!o.drink_type && o.pump_on); water();
    begin(0); americano(); CK(o.drink_type == 1 && o.queue_count == 1); cancel(); finish_drink();
    in.btn_americano = 1; step(); while (o.machine_state == 3) step();
    run(20); CK(o.machine_state == 2); in.btn_americano = 0;
}
static void t_menu_grounds(void)
{
    for (int s = 1; s <= 3; s++) {
        ready(); flow = 20; in.strength = s; in.two_cup_sw = 1;
        for (int i = 0; i < 5; i++) { CK(!o.need_grounds); begin(i & 1); finish_drink(); }
        CK(o.need_grounds); americano(); CK(o.machine_state == 2);
        /* 9잔에서 두 잔을 시작하면 도중에 10잔이 되어도 마친다 */
        bin_out(50); in.two_cup_sw = 0; for (int i = 0; i < 9; i++) cup();
        in.two_cup_sw = 1; begin(1); finish_drink(); CK(b == 800 && w == 2400 && o.need_grounds);
    }
}
static void t_menu_interrupt(void)
{
    /* 물통을 빼면 남은 추출과 온수도 취소 */
    for (int s = 1; s <= 3; s++) {
        ready(); in.strength = s; in.two_cup_sw = 1; begin(1);
        while (!o.pump_on) tstep();
        in.tank_present = 0; tstep(); in.tank_present = 1; finish_drink();
        CK(g == 100 && b < 10 && w == 0 && o.machine_state == 2);
    }
    ready(); begin(1); until_nozzle(); CK(o.service_state == 1 && o.drink_type == 2);
    in.tank_present = 0; tstep(); CK(!o.pump_on);
    in.tank_present = 1; finish_drink(); CK(o.machine_state == 2); run(30); CK(!o.pump_on);
    /* 압력을 빼는 사이 빠진 물통 */
    for (int two = 0; two < 2; two++) {
        ready(); in.two_cup_sw = two; begin(1); while (!o.valve_brew) tstep(); while (o.valve_brew) tstep();
        in.tank_present = 0; finish_drink(); CK(g == (two ? 100 : 70) && w == 0);
    }
    /* 온수 버튼으로 온수를 멈춤, 그 다음 온수는 200mL */
    ready(); begin(1); until_nozzle(); water(); CK(!o.pump_on && o.unit_motor == 2 && o.drink_type == 2);
    finish_drink(); CK(o.machine_state == 2);
    step(); water(); CK(count_pump() == 667);
    /* 물이 안 나오면 이어서 만들지 않음 */
    ready(); in.two_cup_sw = 1; flow = 0; begin(1); while (!o.fault_code) tstep(); CK(batches == 1 && o.fault_code == 3);
    ready(); begin(1); until_nozzle(); flow = 0; CK(count_pump() == 30 && o.fault_code == 3);
    /* 도중에 물 표시가 켜져도 끝까지 */
    ready(); flow = 4; in.two_cup_sw = 1; begin(1); in.tank_level_ml = 50; finish_drink();
    CK(b == 800 && w == 2400);
    /* 2잔 분쇄/추출도 멈췄다 잇는다 */
    ready(); flow = 4; in.two_cup_sw = 1; begin(1); for (int i = 0; i < 80; i++) tstep();
    in.tray_present = 0; for (int i = 0; i < 90; i++) { tstep(); CK(!o.grinder_on); }
    in.tray_present = 1; while (!o.pump_on) tstep();
    in.grounds_present = 0; for (int i = 0; i < 40; i++) { tstep(); CK(!o.pump_on); }
    in.grounds_present = 1; finish_drink(); CK(g == 100 && b == 800 && w == 2400);
    /* 분쇄 중 전원: 온수까지 마치고 꺼짐 */
    ready(); flow = 4; in.two_cup_sw = 1; begin(1);
    in.btn_power = 1; tstep(); in.btn_power = 0;
    while (!o.rinse_active) tstep();
    b -= flow; CK(count_pump() == 75);
    CK(o.machine_state == 0 && g == 100 && b == 800 && w == 2400);
    /* 그 밖의 때 전원: 추출을 그만두고 꺼지고, 켜도 이어서 만들지 않음 */
    for (int k = 0; k < 900; k += 3) {
        ready(); in.two_cup_sw = 1; begin(1); for (int i = 0; i < k; i++) tstep();
        if (o.grinder_on) continue;
        in.btn_power = 1; tstep(); in.btn_power = 0;
        CK(!o.drink_type && !o.valve_hot_water && (!o.pump_on || o.rinse_active));
        while (o.machine_state) { CK(o.machine_state == 3 && !o.grinder_on && !o.valve_hot_water && !o.drink_type); step(); }
        run(20); power(); step(); rest();
        for (int i = 0; i < 60; i++) { step(); CK(!o.grinder_on && !o.pump_on && !o.drink_type); }
        CK(o.machine_state == 2);
    }
    /* 유닛이 돌아오는 중에 누른 아메리카노 */
    reset(20); in.boiler_temp_dc = 935; power(); run(3); flow = 4; americano();
    CK(o.drink_type == 2 && !o.grinder_on); while (!o.grinder_on) step(); g = 1; b = w = 0; finish_drink();
    CK(g == 70 && b == 400 && w == 1200);
}
/* 네 번째 신고 */
static void t_bugs4(void)
{
    int n;
    /* 2: 펌프가 멈추고 2초 뒤 유닛과 온수가 함께. 어느 쪽이 먼저 끝나도 된다 */
    for (int f = 3; f <= 20; f += 17) for (int slow = 0; slow < 2; slow++) {
        ready(); flow = f; begin(1); while (!o.valve_brew) tstep();
        while (o.valve_brew) tstep();
        for (n = 0; !o.unit_motor; n++) { CK(!o.pump_on); tstep(); }
        CK(n == 20 && o.unit_motor == 2 && o.valve_hot_water && o.pump_on && o.service_state == 1);
        if (slow) { stuck = 1; for (int i = 0; i < 100; i++) tstep(); stuck = 0; }
        finish_drink(); CK(w >= 1200 && w < 1200 + f && o.machine_state == 2);
    }
    /* 3: 다이얼은 분쇄를 시작할 때, 시작한 뒤에는 무시 */
    for (int s = 1; s <= 3; s++) {
        reset(20); in.boiler_temp_dc = 935; power(); run(3); in.strength = 4 - s; espresso();
        CK(o.drink_type == 1 && !o.grinder_on); in.strength = s; b = w = 0;
        while (!o.grinder_on) { g = 0; tstep(); }
        in.strength = 4 - s; finish_drink(); CK(g == 30 + 20 * s);
    }
    /* 4, 5 */
    for (int c = 1; c <= 2; c++) {
        ready(); flow = 4; in.two_cup_sw = c - 1; in.tank_level_ml = 160 * c - 1; run(5); CK(!o.need_water);
        water_short = 1; americano();
        for (n = 1; n < 50; n++) { step(); CK(o.machine_state == 2 && o.need_water); }
        water_short = 0; step(); CK(!o.need_water); run(50); CK(o.machine_state == 2);
        /* 커피와 온수는 그대로 된다 */
        cup(); water(); CK(o.pump_on); step(); water(); step();
        /* 채우면 바로, 껐다 켜도 꺼진다 */
        water_short = 1; americano(); water_short = 0; in.tank_level_ml++; step(); CK(!o.need_water);
        in.tank_level_ml--; water_short = 1; americano(); water_short = 0; off(); step(); power(); step();
        CK(o.machine_state && !o.need_water); rest();
        in.tank_level_ml = 160 * c; americano(); CK(o.grinder_on && !o.need_water);
    }
}
/* 요청 5 */
static void expect_rinse(int ends)      /* 이번 주기에 헹굼이 막 시작됨 */
{
    int n = 0;
    CK(o.rinse_active && pos == 0);
    while (o.rinse_active) { CK(o.machine_state == 3 && !o.drink_type); espresso(); n++; }
    CK(n * flow >= 300 && (n - 1) * flow < 300 && o.machine_state == ends && !o.pump_on);
}
static void idle_until_off(int want)    /* want 주기 뒤에 끄기 시작 */
{
    for (int n = 1; n < want; n++) { step(); CK(o.machine_state && !o.rinse_active); }
    step(); CK(!o.machine_state || o.rinse_active);
}
static void t_rinse(void)
{
    /* 켤 때: 예열 전에는 안 하고, 헹구기 전에 준비로 보이지 않는다 */
    for (int f = 1; f <= 20; f += 19) {
        reset(0); flow = f; power(); run(100); CK(o.machine_state == 1 && !o.pump_on);
        in.boiler_temp_dc = 930; step(); expect_rinse(2);
        in.boiler_temp_dc = 800; run(5); CK(o.machine_state == 1);
        in.boiler_temp_dc = 930; run(5); CK(o.machine_state == 2 && !o.pump_on);   /* 다시 데워도 한 번만 */
    }
    /* 유닛이 원위치가 아닐 때 */
    reset(20); power(); in.boiler_temp_dc = 930;
    while (pos) { step(); CK(!o.pump_on && o.machine_state == 1); espresso(); CK(!o.drink_type); }
    if (!o.rinse_active) { step(); }
    expect_rinse(2);
    /* 커피를 안 뽑았으면 온수를 썼어도 바로 꺼진다. 헹구는 중에도 */
    ready(); water(); count_pump(); power(); CK(!o.machine_state);
    reset(0); power(); in.boiler_temp_dc = 930; run(5); CK(o.rinse_active); power(); CK(!o.machine_state);
    ready(); espresso(); while (!o.unit_motor) step(); power(); CK(!o.machine_state);
    /* 뽑았으면 헹구고 꺼진다. 헹구는 중 다시 눌러도 같다. 다음에 켜면 새로 센다 */
    ready(); cup(); power(); expect_rinse(0); run(20); CK(!o.machine_state);
    power(); rest(); power(); CK(!o.machine_state);
    ready(); cup(); power(); run(9); power(); CK(o.rinse_active); int n = 11; while (o.rinse_active) { step(); n += o.rinse_active; } CK(n == 100 && !o.machine_state);
    /* 온수, 스팀, 식히기 중에 끄면 그것부터 멈춘다 */
    for (int k = 0; k < 4; k++) {
        ready(); cup();
        if (k == 0) water(); else steam();
        if (k > 1) { in.boiler_temp_dc = 1300; step(); steam(); CK(o.valve_steam); }
        if (k > 2) { step(); steam(); CK(o.service_state == 5); }
        power(); CK(!o.valve_steam && o.machine_state == 3);
        if (k > 1) {    /* 식힌 다음에 헹군다 */
            for (int t = 1300; t > 950; t--) { in.boiler_temp_dc = t; step(); CK(o.valve_hot_water && o.service_state == 5 && !o.heater_on && o.machine_state == 3); }
            in.boiler_temp_dc = 950; step(); CK(!o.valve_hot_water); if (!o.rinse_active) step();
        }
        expect_rinse(0);
    }
    /* 추출 중에 끄면: 펌프 정지, 2초, 원위치, 헹굼, 꺼짐 */
    ready(); espresso(); until_pump(); run(10); power();
    for (n = 0; !o.unit_motor; n++) { CK(!o.pump_on && o.machine_state == 3 && !o.drink_type); power(); }
    CK(n == 20); while (!o.rinse_active) { CK(!o.pump_on); step(); } expect_rinse(0);
    /* 돌아가다 걸리면 고장, 해제하면 이어서 헹구고 꺼진다 */
    ready(); espresso(); until_pump(); run(10); power(); stuck = 1; run(300); CK(o.fault_code == 4);
    stuck = 0; ack(); while (!o.rinse_active) step(); expect_rinse(0);
    /* 신고 6~9: 물이나 물받이가 없으면 예열 중 표시로 기다리고, 끌 때는 60초까지만 기다린다 */
    for (int k = 0; k < 4; k++) for (int end = 0; end < 3; end++) {
        if (end) { ready(); cup(); } else reset(0);
        if (k == 0) in.tank_present = 0;
        if (k == 1) in.tank_level_ml = 99;
        if (k == 2) in.tray_present = 0;
        if (k == 3) in.tray_full = 1;
        power(); if (!end) in.boiler_temp_dc = 930;
        for (int i = 1; i < (end == 1 ? 300 : 600); i++) {
            step(); CK(o.machine_state == (end ? 3 : 1) && !o.pump_on);
            if (i % 50 == 0) { steam(); i++; CK(!o.service_state); }
        }
        if (end == 2) { step(); CK(!o.machine_state); continue; }
        in.tank_present = in.tray_present = 1; in.tank_level_ml = 100; in.tray_full = 0;
        step(); expect_rinse(end ? 0 : 2);
    }
    /* 찌꺼기통은 상관없다 */
    reset(0); in.grounds_present = 0; power(); in.boiler_temp_dc = 930; step(); expect_rinse(2);
    /* 헹구는 중 물통을 빼거나 물이 안 나오면 끝, 다시 하지 않는다 */
    reset(0); power(); in.boiler_temp_dc = 930; run(5); in.tank_present = 0; step(); CK(!o.pump_on && o.machine_state == 2);
    in.tank_present = 1; run(30); CK(!o.pump_on && o.machine_state == 2);
    reset(0); power(); in.boiler_temp_dc = 930; flow = 0; step(); CK(count_pump() == 30 && o.fault_code == 3);
    flow = 3; ack(); step(); expect_rinse(2);     /* 못 마친 헹굼은 다시 */
    ready(); cup(); power(); run(5); in.tank_present = 0; step(); CK(!o.machine_state);
    /* 신고 1, 4: 60.0도 이상 남아 있으면 헹구지 않는다 */
    for (int t = 599; t <= 600; t++) {
        reset(0); in.boiler_temp_dc = t; power(); CK(o.machine_state == 1 && o.heater_on);
        in.boiler_temp_dc = 929; run(20); CK(o.machine_state == 1 && !o.pump_on);
        in.boiler_temp_dc = 930; step(); if (t < 600) expect_rinse(2);
        CK(o.machine_state == 2); run(200); CK(o.machine_state == 2 && !o.pump_on);
    }
    /* 신고 5 변형: 끄는 중 식히지 못하면 60초 뒤 꺼진다 */
    for (int k = 0; k < 1; k++) {
        ready(); cup(); steam(); in.boiler_temp_dc = 1200; step();
        in.tank_present = 0; power();
        for (n = 0; o.machine_state; n++) { step(); CK(!o.rinse_active && n < 800); }
        CK(n >= 600);
    }
    /* 데우자마자 끄면 이미 95도 이하이므로 바로 헹군다 */
    ready(); cup(); steam(); step(); power(); expect_rinse(0);
    /* 헹구는 중 유닛이 원위치를 벗어나면 멈춘다 */
    reset(0); power(); in.boiler_temp_dc = 930; run(5); pos = 2; step(); CK(!o.pump_on); rest();
}
static void t_auto_off(void)
{
    ready(); idle_until_off(18000); CK(!o.machine_state); run(20000); CK(!o.machine_state);
    ready(); run(100); in.boiler_temp_dc = 925; espresso(); while (o.machine_state == 3) step();
    idle_until_off(18000); expect_rinse(0);
    /* 신고 10: 시작되지 않은 버튼은 세지 않는다 */
    ready(); in.tank_present = 0;
    for (int n = 1; n < 18000; n++) {
        in.btn_hot_water = in.btn_espresso = in.btn_americano = n % 100 == 0;
        step(); CK(o.machine_state == 2);
    }
    step(); CK(!o.machine_state);
    /* 실제로 시작하거나 멈춘 버튼은 센다 */
    ready(); run(17000); steam(); step(); run(500); steam(); CK(o.machine_state == 2); idle_until_off(18000);
    /* 켠 뒤 처음 준비가 된 때부터 센다 */
    reset(0); in.boiler_temp_dc = 700; power(); run(5000); in.boiler_temp_dc = 930; step(); CK(o.machine_state == 2); idle_until_off(18000);
    /* 예열이 안 끝나도, 식히기가 안 끝나도 꺼진다 */
    reset(0); power(); idle_until_off(18000);
    steam_ready(); steam(); in.tank_present = 0; step(); steam(); CK(o.service_state == 5); idle_until_off(18000); CK(!o.machine_state);
    /* 스팀 데우기가 안 끝나도 */
    ready(); steam(); idle_until_off(18000); CK(!o.machine_state);
    /* 물이 천천히 나와 오래 걸려도 도중에는 끄지 않는다 */
    ready(); run(17900); in.two_cup_sw = 1; flow = 2; begin(1); finish_drink(); CK(o.machine_state == 2 && w == 2400);
    /* 추출이 멈춘 채 방치되면 전원 버튼처럼 */
    ready(); espresso(); until_pump(); run(5); in.grounds_present = 0; step();
    for (int n = 0; !o.unit_motor; n++) { CK(n < 18001 && o.machine_state == 3 && !o.pump_on); step(); }
    while (!o.rinse_active) step();
    expect_rinse(0);
    /* 껐다 켜면 새로 센다 */
    ready(); run(17000); off(); run(10); power(); run(17000); CK(o.machine_state == 2);
}
/* 요청 6 */
static void until_fault(int code) { int n = 0; while (!o.fault_code) { step(); CK(++n < 700); } CK(o.fault_code == code); }
static void t_temp_fault(void)
{
    static const int t[][2] = { {0,1}, {-100,1}, {1601,1}, {2000,1}, {1451,2}, {1600,2}, {1,0}, {1450,0} };
    for (unsigned i = 0; i < sizeof t / sizeof *t; i++) {
        ready(); in.boiler_temp_dc = t[i][0]; step(); CK(o.fault_code == t[i][1]);
        if (!t[i][1]) continue;
        ack(); CK(o.fault_code == t[i][1]); step();             /* 원인이 남아 있음 */
        in.btn_ack = 1; step(); in.boiler_temp_dc = 930; run(5); CK(o.fault_code == t[i][1]); /* 누른 채로는 안 됨 */
        in.btn_ack = 0; run(20); CK(o.fault_code == t[i][1]);
        espresso(); water(); steam(); americano(); CK(o.fault_code);
        ack(); CK(!o.fault_code); rest(); cup();
    }
    /* 해제하는 순간 다른 고장이면 출력 없이 그 번호로 */
    ready(); in.boiler_temp_dc = 2000; step(); in.boiler_temp_dc = 1500; ack(); CK(o.fault_code == 2);
    in.boiler_temp_dc = -5; step(); ack(); CK(o.fault_code == 1);
    /* 과열이 풀려도 추출 온도까지 식어야 준비 */
    ready(); in.boiler_temp_dc = 1500; step(); in.boiler_temp_dc = 1100; ack(); run(5); CK(o.machine_state == 1 && !o.heater_on);
    in.boiler_temp_dc = 950; rest();
    /* 꺼져 있으면 표시하지 않고, 켜는 순간 표시 */
    reset(0); in.boiler_temp_dc = 0; run(5); power(); CK(o.fault_code == 1);
    /* 전원으로 바로 꺼지고, 다시 켜도 해제되지 않는다 */
    step(); power(); CK(!o.machine_state); in.boiler_temp_dc = 250; run(5); CK(o.fault_code == 1); power(); CK(o.fault_code == 1); run(5);
    ack(); CK(!o.fault_code && o.heater_on); in.boiler_temp_dc = 930; step(); step(); CK(o.rinse_active); rest();
    /* 방치하면 30분 뒤 꺼진다 */
    in.boiler_temp_dc = 0; step(); idle_until_off(18000); CK(!o.machine_state);
    /* 음료의 어느 순간에 나도 버리고, 해제하면 정리한 뒤 다시 9초를 갈아도 넘치지 않는다 */
    for (int k = 0; k < 900; k += 3) for (int pw = 0; pw < 2; pw++) {
        ready(); in.strength = 3; begin(1); run(k); if (!o.drink_type) break;
        in.boiler_temp_dc = 1500; step(); CK(o.fault_code == 2); in.boiler_temp_dc = 930; run(30);
        if (pw) { power(); run(5); power(); CK(o.fault_code == 2); }
        ack(); CK(!o.fault_code && !o.drink_type);
        for (int i = 0; i < 80; i++) { step(); CK(!o.pump_on && !o.grinder_on && !o.drink_type); }
        CK(o.machine_state == 2 && !pos);
        begin(0); finish_drink(); CK(g == 90 && o.machine_state == 2);
    }
    /* 남은 원두는 찌꺼기통이 있을 때 버리고, 없어도 온수는 된다. 한 잔으로 센다 */
    ready(); flow = 20; for (int c = 0; c < 9; c++) cup();
    espresso(); run(40); in.boiler_temp_dc = 0; step(); in.boiler_temp_dc = 930; in.grounds_present = 0; ack();
    run(20); CK(o.machine_state == 2 && !o.unit_motor); water(); CK(o.pump_on); step(); water(); CK(!o.pump_on);
    in.grounds_present = 1; step(); CK(o.unit_motor == 1 && o.machine_state == 1); rest(); run(2); CK(o.need_grounds);
    /* 끄는 중의 고장: 해제하면 이어서 꺼진다 */
    ready(); espresso(); run(20); power(); in.boiler_temp_dc = 0; step(); in.boiler_temp_dc = 930; ack();
    while (o.machine_state) { step(); CK(!o.pump_on && !o.grinder_on); }
    ready(); cup(); power(); run(5); in.boiler_temp_dc = 0; step(); in.boiler_temp_dc = 930; ack(); step(); expect_rinse(0);
}
static void t_flow_fault(void)
{
    for (int at = 0; at < 2; at++) {                    /* 처음부터, 나오다가 */
        ready(); espresso(); until_pump(); run(at * 20); flow = 0; run(29); CK(o.pump_on); step(); CK(o.fault_code == 3);
        run(50); CK(o.fault_code == 3); flow = 3; ack(); CK(!o.fault_code); rest(); cup();
    }
    /* 이어지지 않은 무유량은 고장이 아니다 */
    ready(); water(); for (int i = 0; i < 5; i++) { flow = 0; run(29); flow = 1; step(); CK(o.pump_on); }
    ready(); espresso(); until_pump(); flow = 0; run(20); in.grounds_present = 0; run(100);
    in.grounds_present = 1; run(20); CK(o.pump_on && !o.fault_code);
    /* 물통을 뺀 것은 고장이 아니다 */
    ready(); water(); run(5); in.tank_present = 0; run(100); CK(!o.fault_code);
    /* 끌 때 헹굼 */
    ready(); cup(); flow = 0; power(); until_fault(3); CK(!o.machine_state);
}
static void motor(int dir, int n) { while (n--) { CK(o.unit_motor == dir && !o.fault_code); step(); } }
static void t_jam(void)
{
    for (int p = 0; p < 2; p++) for (int home = 0; home < 2; home++) {
        int f = home ? 2 : 1, back = 3 - f;             /* 끝에 붙어 있거나 가다가 걸림 */
        ready(); espresso(); while (!o.unit_motor) step();
        if (home) while (o.unit_motor != 2) step();
        if (p) run(7);
        /* 7주기 움직였으므로 남은 시간만큼 */
        stuck = 1; motor(f, 80 - 7 * p); motor(back, 10); motor(f, 80); motor(back, 10); motor(f, 80);
        CK(o.fault_code == 4); run(50); CK(o.fault_code == 4);
        ack(); CK(!o.fault_code); until_fault(4);       /* 그대로면 다시 걸림 */
        stuck = 0; ack(); rest(); cup();
    }
    /* 한 번, 두 번 다시 보내서 풀리면 그대로 완성 */
    for (int k = 1; k <= 2; k++) for (int home = 0; home < 2; home++) {
        ready(); flow = 4; begin(0); while (!o.unit_motor) tstep();
        if (home) while (o.unit_motor != 2) tstep();
        for (int i = 0; i < 5; i++) tstep();
        stuck = 1; for (int i = 0; i < 90 * k; i++) tstep();
        stuck = 0; finish_drink(); CK(b == 400 && o.machine_state == 2 && !o.fault_code);
    }
    /* 켤 때 */
    reset(12); stuck = 1; power(); until_fault(4); stuck = 0; ack(); in.boiler_temp_dc = 930; rest();
}
/* 여섯 번째 신고 */
static void jam(int home)
{
    ready(); espresso(); while (!o.unit_motor) step();
    if (home) while (o.unit_motor != 2) step();
    run(7); stuck = 1; until_fault(4);
}
static void t_bugs6(void)
{
    /* 1 */
    for (int home = 0; home < 2; home++) {
        jam(home); CK(o.machine_state == 2);
        in.boiler_temp_dc = 919; step(); CK(o.heater_on); in.boiler_temp_dc = 929; run(9); CK(o.heater_on);
        in.boiler_temp_dc = 930; step(); CK(!o.heater_on);
        espresso(); CK(o.machine_state == 2); americano(); CK(o.machine_state == 2);
        in.tank_level_ml = 120; step(); americano(); in.tank_level_ml = 1800;
        water(); CK(o.fault_code == 4 && o.service_state == 1); CK(count_pump() == 667); CK(o.fault_code == 4);
        steam(); CK(o.service_state == 2 && o.heater_on); in.boiler_temp_dc = 1300; step(); step(); steam(); CK(o.valve_steam);
        step(); steam(); CK(o.service_state == 5 && o.pump_on && o.fault_code == 4);
        in.boiler_temp_dc = 950; run(2); CK(o.machine_state == 2);
        /* 온수 중에 해제해도 온수는 이어진다 */
        water(); run(5); stuck = 0; ack(); CK(!o.fault_code && o.pump_on); count_pump(); rest(); cup();
    }
    /* 걸린 채 다른 고장: 그 번호로 모두 멈추고, 해제하면 다시 4번 */
    jam(1); flow = 0; water(); until_fault(4); while (o.fault_code == 4) step();
    CK(o.fault_code == 3); flow = 3; ack(); CK(o.fault_code == 4);
    in.boiler_temp_dc = 1500; step(); CK(o.fault_code == 2); in.boiler_temp_dc = 930; step(); ack(); CK(o.fault_code == 4);
    /* 전원: 바로 꺼지고, 켜도 유닛은 가만히 */
    step(); power(); CK(!o.machine_state && o.fault_code == 4); step(); power(); run(50); CK(o.machine_state == 2 && o.fault_code == 4);
    idle_until_off(17951); CK(!o.machine_state); stuck = 0; ack(); CK(!o.fault_code); power(); rest(); cup();
    /* 차갑게 켜다가 걸려 헹구지 못해도 온수는 된다. 헹굼은 해제한 뒤 */
    reset(12); stuck = 1; power(); until_fault(4); CK(o.heater_on && o.machine_state == 1);
    in.boiler_temp_dc = 930; run(5); CK(o.machine_state == 2 && !o.pump_on); water(); CK(o.pump_on); count_pump();
    stuck = 0; ack(); while (!o.rinse_active) step(); expect_rinse(2);
    /* 끄는 중에 걸림: 스팀을 쓰다 해제하면 식히고 이어서 꺼진다 */
    ready(); espresso(); until_pump(); run(10); power(); stuck = 1; until_fault(4); step(); steam(); CK(o.service_state == 2);
    run(700); CK(o.machine_state == 3); in.boiler_temp_dc = 1200; stuck = 0; ack(); CK(o.service_state == 5);
    run(100); CK(!o.rinse_active); in.boiler_temp_dc = 950; while (!o.rinse_active) step();
    expect_rinse(0);
    /* 2 */
    ready(); in.boiler_temp_dc = 1451; step(); in.boiler_temp_dc = 1301; ack(); CK(o.fault_code == 2); step();
    in.boiler_temp_dc = 1300; run(9); CK(o.fault_code == 2); ack(); CK(!o.fault_code);
    ready(); in.boiler_temp_dc = 1450; run(5); CK(!o.fault_code);
    /* 3, 4 */
    for (int k = 0; k < 2; k++) {
        ready(); cup(); flow = 0; power(); CK(count_pump() == 30 && !o.machine_state && o.fault_code == 3);
        run(500); CK(!o.machine_state && o.fault_code == 3); flow = 3; in.boiler_temp_dc = 850;
        if (k) { power(); run(50); CK(o.machine_state == 1 && o.fault_code == 3 && !o.heater_on); ack(); }
        else { ack(); CK(!o.fault_code && !o.machine_state); run(20); CK(!o.machine_state); power(); }
        CK(!o.fault_code && o.heater_on); in.boiler_temp_dc = 930; rest(); cup();
    }
}
/* 요청 7 */
static void latte(void) { in.btn_latte = 1; step(); in.btn_latte = 0; }
static void clean(void) { in.btn_milk_clean = 1; step(); in.btn_milk_clean = 0; }
static void cool_down(void) { in.boiler_temp_dc = 950; rest(); in.boiler_temp_dc = 930; step(); }
static void until_milk(int m) { int n = 0; while (o.milk_state != m) { step(); CK(++n < 400 && o.latte_active); } }
static int count_foam(void) { int n = 0; while (o.milk_state == 2) { n++; step(); CK(n < 900); } return n; }
static void foaming(int two)
{
    ready(); flow = 4; in.two_cup_sw = two; latte(); until_milk(1); in.boiler_temp_dc = 1300; step(); CK(o.milk_state == 2);
}
static void second_foam(void)   /* 첫 20초가 막 끝남 */
{
    for (int i = 0; i < 30; i++) { CK(o.latte_active && o.milk_state == 1 && !o.valve_milk && !o.valve_steam); step(); }
    CK(count_foam() == 200);
}
static void one_latte(void) { foaming(0); CK(count_foam() == 200 && !o.latte_active); cool_down(); }
static void t_latte(void)
{
    int n;
    for (int two = 0; two < 2; two++) {
        ready(); flow = 4; in.two_cup_sw = two; latte(); CK(o.grinder_on && o.latte_active); in.two_cup_sw = !two;
        for (n = 0; o.grinder_on; n++) step();
        CK(n == (two ? 100 : 70)); until_pump(); CK(o.valve_brew && !o.milk_state && !o.heater_on);
        CK(count_pump() == (two ? 200 : 100)); CK(o.milk_state == 1 && o.heater_on);
        for (int i = 0; i < 100; i++) { espresso(); steam(); latte(); clean(); water(); CK(o.milk_state == 1 && !o.valve_steam && o.heater_on); }
        CK(o.queue_count == 2); cancel(); CK(o.queue_count == 0);
        CK(pos == 0); in.boiler_temp_dc = 1299; step(); CK(o.milk_state == 1);
        in.boiler_temp_dc = 1300; step(); CK(o.milk_state == 2 && o.valve_milk && o.valve_steam && !o.pump_on);
        in.boiler_temp_dc = 1289; step(); CK(o.heater_on); in.boiler_temp_dc = 1300;
        CK(count_foam() == 199); if (two) second_foam();
        CK(!o.latte_active); cooling(); CK(!o.latte_active);
    }
    /* 시작 조건 */
    for (int k = 0; k < 6; k++) {
        ready();
        if (k == 0) in.milk_present = 0;
        if (k == 1) in.tank_level_ml = 99;
        if (k == 2) in.tray_full = 1;
        if (k == 3) in.grounds_present = 0;
        if (k == 4) { water(); }
        latte(); if (k == 5) { CK(o.latte_active); continue; }
        CK(!o.latte_active && !o.grinder_on); if (k) continue;
        espresso(); CK(o.grinder_on);       /* 우유통은 다른 메뉴와 무관 */
    }
    fill_bin(); latte(); CK(!o.latte_active);
    ready(); in.milk_present = 0; clean(); CK(o.milk_state == 3);
    /* 유닛을 기다리는 사이 우유통이 빠지면 시작하지 않는다 */
    reset(20); in.boiler_temp_dc = 935; power(); run(3); latte(); CK(o.latte_active && !o.grinder_on); in.milk_present = 0;
    for (n = 0; n < 60; n++) { step(); CK(!o.grinder_on); }
    CK(o.machine_state == 2);
    /* 거품 중이나 쉬는 중에 우유통을 빼면 라떼가 끝나고, 다시 끼워도 이어지지 않는다 */
    for (int k = 0; k < 260; k += 7) for (int two = 0; two < 2; two++) {
        if (!two && k > 199) continue;
        ready(); in.two_cup_sw = two; latte(); until_milk(1); run(60); in.boiler_temp_dc = 1300; step(); CK(o.milk_state == 2);
        run(k); in.milk_present = 0; step();
        CK(!o.valve_milk && !o.valve_steam && !o.latte_active && !o.milk_state && o.service_state == 5);
        run(k % 5); in.milk_present = 1; run(60); CK(!o.valve_milk && o.service_state == 5); cooling();
    }
    /* 유닛이 아직 돌아가는 중이면 거품만 바로 멈추고 식히며, 유닛이 돌아오면 끝난다 */
    foaming(1); in.milk_present = 0; step(); CK(!o.valve_milk && !o.valve_steam && o.service_state == 5);
    in.milk_present = 1; for (n = 0; o.latte_active; n++) { step(); CK(!o.valve_milk && n < 60); }
    CK(pos == 0); cooling();
    /* 거품을 시작하기 전에 빠진 우유통은 3분까지 기다린다 */
    ready(); latte(); until_milk(1); in.milk_present = 0; in.boiler_temp_dc = 1300; for (n = 0; o.latte_active; n++) { step(); CK(!o.valve_milk && n < 1900); }
    CK(n == 1801 && o.service_state == 5);
    ready(); latte(); run(5); in.milk_present = 0; until_milk(1); in.boiler_temp_dc = 1300; run(300); CK(o.latte_active && !o.valve_milk);
    in.milk_present = 1; step(); CK(count_foam() == 200);
    /* 추출 중 물통을 빼면 우유도 없다 */
    ready(); latte(); until_pump(); run(5); in.tank_present = 0; step(); in.tank_present = 1; while (o.latte_active) { step(); CK(!o.milk_state); }
    CK(o.machine_state == 2);
    /* 분쇄 중 전원: 우유까지 마치고 식히고 헹구고 꺼짐 */
    ready(); flow = 4; latte(); power(); until_milk(1); in.boiler_temp_dc = 1300; step(); CK(count_foam() == 200);
    CK(!o.latte_active && o.service_state == 5 && o.machine_state == 3); run(50); CK(!o.rinse_active);
    in.boiler_temp_dc = 950; while (!o.rinse_active) step();
    expect_rinse(0);
    /* 데우는 중, 거품 중 전원: 멈추고 식힌 뒤 헹굼 */
    for (int k = 0; k < 2; k++) {
        foaming(0); if (!k) { ready(); latte(); until_milk(1); in.boiler_temp_dc = 1200; run(3); }
        power(); CK(!o.latte_active && !o.milk_state && !o.valve_steam && o.service_state == 5); run(60); CK(!o.rinse_active);
        in.boiler_temp_dc = 950; while (!o.rinse_active) step();
        expect_rinse(0);
    }
    /* 고장: 멈추고, 해제하면 식힌다 */
    foaming(0); run(9); in.boiler_temp_dc = 1500; step(); CK(o.fault_code == 2); in.boiler_temp_dc = 1300; ack(); CK(!o.latte_active); cooling();
    /* 거품을 내는 동안(또는 다 낸 뒤) 유닛이 걸려도 식히기는 이어진다 */
    for (int k = 0; k < 2; k++) {
        ready(); latte(); until_milk(1); while (o.unit_motor != 2) step();
        run(5); stuck = 1; if (k) run(150);
        in.boiler_temp_dc = 1300; until_fault(4); CK(o.service_state == 5 && o.pump_on && !o.valve_milk);
        in.boiler_temp_dc = 950; run(2); CK(o.machine_state == 2 && o.fault_code == 4); latte(); CK(!o.latte_active);
        run(10); clean(); CK(o.milk_state == 3);
    }
    /* 찌꺼기 잔 수 */
    ready(); in.two_cup_sw = 1; for (int c = 0; c < 5; c++) {
        CK(!o.need_grounds); flow = 20; latte(); until_milk(1); in.boiler_temp_dc = 1300; step(); CK(count_foam() == 200); second_foam(); cool_down();
    }
    CK(o.need_grounds);
    /* 데우기가 끝나지 않아도 30분 뒤 꺼진다 */
    ready(); latte(); until_milk(1); for (n = 0; o.latte_active; n++) { step(); CK(n < 18200); }
}
static void t_milk_clean(void)
{
    int n;
    ready(); run(7000); CK(!o.need_milk_clean);
    clean(); CK(o.valve_hot_water && o.valve_milk && o.pump_on && !o.valve_steam && o.machine_state == 3);
    for (n = 0; o.milk_state == 3; n++) { clean(); water(); latte(); }
    CK(n == 50 && o.machine_state == 2);    /* 다시 눌러도 그대로 15초 */
    /* 정확히 10분 */
    foaming(0); count_foam(); in.boiler_temp_dc = 930;
    for (n = 0; !o.need_milk_clean; n++) step();
    CK(n == 6000 && o.machine_state == 2); latte(); CK(!o.latte_active); cup();
    /* 도중에 멈춘 세척은 치지 않는다 */
    clean(); run(100); in.tank_present = 0; step(); CK(!o.pump_on && !o.valve_milk && o.need_milk_clean); in.tank_present = 1; run(5); CK(!o.pump_on);
    clean(); flow = 0; until_fault(3); CK(o.need_milk_clean); flow = 3; ack();
    in.tray_full = 1; step(); clean(); CK(!o.pump_on); in.tray_full = 0; in.tank_level_ml = 99; step(); clean(); CK(!o.pump_on); in.tank_level_ml = 1800;
    off(); power(); rest(); CK(o.need_milk_clean); clean(); run(149); CK(o.need_milk_clean && o.valve_milk);
    step(); CK(!o.need_milk_clean && !o.valve_milk); run(7000); CK(!o.need_milk_clean);
    latte(); CK(o.latte_active);
    /* 10분 안에 씻으면 켜지지 않고, 꺼진 동안에도 센다 */
    one_latte(); run(5000); clean(); run(7000); CK(!o.need_milk_clean);
    one_latte(); off(); run(6000); power(); CK(o.need_milk_clean);
    /* 다음 라떼를 만들면 그것이 끝난 때부터. 우유 없이 취소하면 앞의 라떼부터 */
    one_latte(); run(5900); latte(); until_milk(1); run(200); CK(!o.need_milk_clean); in.boiler_temp_dc = 1300; step(); count_foam();
    in.boiler_temp_dc = 930; run(5999); CK(!o.need_milk_clean); step(); CK(o.need_milk_clean);
    one_latte(); run(5900); latte(); until_pump(); run(20); in.tank_present = 0; while (o.latte_active) { CK(!o.need_milk_clean); step(); }
    CK(o.need_milk_clean);
}
/* 식히는 중에 누른 우유 세척 */
static void t_clean_after_cooling(void)
{
    int n;
    for (int after = 0; after < 2; after++) for (int k = 0; k < 5; k++) {
        if (after) { foaming(0); count_foam(); } else { steam_ready(); steam(); step(); steam(); }
        CK(o.service_state == 5); run(20); clean(); clean(); CK(o.service_state == 5);
        if (k == 1) in.tray_full = 1;           /* 막히면 예약 취소 */
        if (k == 2) { power(); CK(o.machine_state != 2); if (o.machine_state) { in.boiler_temp_dc = 950; while (o.machine_state) { step(); CK(!o.milk_state); } } step(); in.boiler_temp_dc = 1200; power(); step(); }
        if (k == 3) { in.boiler_temp_dc = 1500; step(); CK(o.fault_code == 2); in.boiler_temp_dc = 1200; ack(); }
        in.boiler_temp_dc = 951; run(50); CK(o.service_state == 5 && !o.milk_state);
        in.boiler_temp_dc = 950; step();
        if (k == 4) espresso(); else step();    /* 예약이 먼저 */
        if (k == 0 || k == 4) {
            for (n = 0; o.milk_state == 3; n++) step();
            CK(n == 150 && o.machine_state == 2);
        }
        in.tray_full = 0; for (int i = 0; i < 100; i++) { step(); CK(!o.milk_state && !o.pump_on && o.machine_state == 2); }
    }
    /* 물이 없을 때 누른 것은 받지 않는다 */
    steam_ready(); steam(); step(); in.tank_present = 0; steam(); clean(); in.tank_present = 1; run(5); in.boiler_temp_dc = 950;
    for (n = 0; n < 50; n++) { step(); CK(!o.milk_state); }
}
/* 요청 8. 전력 합계와 1초 대기는 check_power가 매 주기 확인한다 */
static void save_ready(void) { ready(); in.power_save_sw = 1; in.boiler_temp_dc = 919; run(20); CK(o.heater_on && o.load_w == 1300); }
static void t_power_save(void)
{
    int n;
    /* 히터가 켜져 있으면 끄고 1초 뒤 분쇄, 분쇄 시간은 그대로 */
    save_ready(); espresso(); CK(!o.heater_on && o.machine_state == 3 && o.drink_type == 1);
    for (n = 1; !o.grinder_on; n++) { CK(!o.load_w); step(); } CK(n == 11);
    for (n = 0; o.grinder_on; n++) { CK(o.load_w == 250); step(); } CK(n == 70);
    CK(o.unit_motor == 1 && o.load_w == 200);       /* 이어서 바로 */
    until_pump(); CK(o.heater_on && o.load_w == 1360); CK(count_pump() == 134);
    for (n = 0; !o.unit_motor; n++) { CK(o.heater_on == (n < 10)); step(); } CK(n == 20);
    while (o.machine_state == 3) { CK(!o.heater_on); step(); }
    CK(o.machine_state == 2 && o.heater_on);
    /* 멈춘 동안에도 켜던 것은 기억한다 (92~93도 사이) */
    espresso(); in.boiler_temp_dc = 925; until_pump(); CK(o.heater_on);
    /* 히터가 진작 꺼져 있었으면 바로 */
    ready(); in.power_save_sw = 1; run(20); espresso(); CK(o.grinder_on);
    /* 히터가 꺼진 지 0.4초면 나머지만 */
    save_ready(); in.boiler_temp_dc = 930; run(4); espresso(); for (n = 0; !o.grinder_on; n++) step(); CK(n == 6);
    /* 스위치가 꺼져 있으면 예전처럼 */
    ready(); in.boiler_temp_dc = 919; run(20); espresso(); CK(o.grinder_on && o.heater_on && o.load_w == 1550);
    /* 돌고 있을 때 스위치를 켜면 히터만 바로 끄고 계속 돈다 */
    run(30); in.power_save_sw = 1; step(); CK(o.grinder_on && !o.heater_on);
    in.power_save_sw = 0; step(); CK(o.grinder_on && o.heater_on);
    /* 기다리는 동안 다이얼, 전원, 물통 */
    save_ready(); espresso(); run(5); in.strength = 3; while (!o.grinder_on) step();
    for (n = 0; o.grinder_on; n++) step();
    CK(n == 90);
    save_ready(); espresso(); run(5); power(); CK(!o.machine_state);
    save_ready(); espresso(); run(5); in.tank_present = 0; step(); in.tank_present = 1; CK(o.machine_state == 2 && !o.drink_type);
    for (n = 0; n < 50; n++) { step(); CK(!o.grinder_on && o.heater_on); }
    save_ready(); espresso(); run(5); in.power_save_sw = 0; step(); CK(o.grinder_on);
    /* 분쇄 중 물받이: 멈춘 동안 데우고, 끼우면 1초 뒤 나머지를 간다 */
    save_ready(); espresso(); while (!o.grinder_on) step();
    run(29); in.tray_present = 0; step(); CK(!o.grinder_on && o.heater_on); run(50); in.tray_present = 1;
    for (n = 0; !o.grinder_on; n++) { step(); CK(!o.heater_on); } CK(n == 11);
    for (n = 0; o.grinder_on; n++) step();
    CK(n == 40);
    /* 아메리카노: 온수와 유닛이 동시에. 스위치를 어느 때 켜도 */
    for (int k = 0; k < 330; k++) {
        ready(); in.boiler_temp_dc = 919; in.btn_americano = 1; step(); in.btn_americano = 0;
        for (n = 0; !o.valve_hot_water; n++) { if (n == k) in.power_save_sw = 1; step(); CK(n < 330); }
        CK(o.unit_motor == 2); while (o.machine_state == 3) step();
        CK(o.machine_state == 2 && pos == 0);
    }
    /* 켤 때 유닛 복귀가 먼저, 도착하면 예열. 껐다 바로 켜도 1초를 지킨다 */
    reset(20); in.power_save_sw = 1; power(); CK(o.unit_motor == 2 && !o.heater_on && o.machine_state == 1);
    while (o.unit_motor) step();
    CK(o.heater_on); run(100); CK(o.heater_on);
    for (int k = 0; k < 250; k++) {
        ready(); in.boiler_temp_dc = 919; in.power_save_sw = 1; espresso(); run(k);
        power(); for (n = 0; o.machine_state; n++) { step(); CK(n < 500); }
        step(); power(); in.boiler_temp_dc = 930; rest();
    }
    /* 기다린 시간은 유닛 걸림 시간에 들지 않고, 재시도와 해제 뒤 정리도 된다 */
    save_ready(); espresso(); until_pump(); stuck = 1; count_pump(); until_fault(4); CK(o.heater_on);
    stuck = 0; ack(); for (n = 0; pos || o.machine_state != 2; n++) { step(); CK(n < 100); }
    for (int k = 11; k < 75; k++) {
        save_ready(); espresso(); run(k); in.boiler_temp_dc = 1500; step(); CK(o.fault_code == 2 && !o.load_w);
        in.boiler_temp_dc = 919; ack(); in.boiler_temp_dc = 930; for (n = 0; o.machine_state != 2 || pos; n++) { step(); CK(n < 200); }
        in.boiler_temp_dc = 919; run(20); espresso(); while (!o.grinder_on) step();
    }
}
/* 신고 8: 절전 라떼는 거품까지 낸 뒤에 유닛을 돌린다 */
static void hold_latte(int two)
{
    save_ready(); in.two_cup_sw = two; latte(); until_milk(1);
    for (int i = 0; i < 100; i++) { CK(o.heater_on && !o.unit_motor && pos == 20); step(); }
}
static void home_after_milk(int max)
{
    int n;
    CK(o.service_state == 5 && o.latte_active);
    for (n = 0; !o.unit_motor; n++) { CK(!o.heater_on && n <= max); step(); }
    CK(o.unit_motor == 2); while (o.unit_motor) step();
    CK(pos == 0 && !o.latte_active); in.boiler_temp_dc = 950; rest(); run(30); CK(o.machine_state == 2 && !o.valve_milk);
}
static void t_power_save_latte(void)
{
    int n;
    for (int two = 0; two < 2; two++) for (int hot = 0; hot < 2; hot++) {
        hold_latte(two); in.boiler_temp_dc = 1300; step(); CK(o.milk_state == 2 && !o.unit_motor);
        if (hot) in.boiler_temp_dc = 1280;      /* 거품이 끝날 때 히터가 켜져 있으면 1초 뒤 */
        for (n = 0; o.milk_state; n++) { CK(!o.unit_motor && pos == 20); step(); }
        CK(n == (two ? 430 : 200)); home_after_milk(hot ? 10 : 0);
    }
    /* 우유통을 빼면 거품을 끝내고 돌아간다 */
    hold_latte(0); in.boiler_temp_dc = 1300; run(50); in.milk_present = 0; step(); home_after_milk(0);
    /* 추출 중 물통을 빼면 우유 없이 바로 돌아간다 */
    save_ready(); latte(); until_pump(); run(5); in.tank_present = 0; step(); in.tank_present = 1;
    for (n = 0; !o.unit_motor; n++) { CK(!o.milk_state); step(); } CK(n == 20);
    /* 전원: 멈추고 유닛을 돌린 뒤 식혀 헹구고 끈다 */
    hold_latte(0); power(); CK(!o.latte_active && !o.heater_on); while (pos) step();
    in.boiler_temp_dc = 950; while (!o.rinse_active) step();
    count_pump(); CK(!o.machine_state);
    /* 분쇄 중 전원: 거품까지 마치고 끈다 */
    save_ready(); latte(); while (!o.grinder_on) step();
    power(); until_milk(1); in.boiler_temp_dc = 1300; step(); CK(count_foam() == 200 && pos == 19);
    while (pos) step();
    in.boiler_temp_dc = 950; while (!o.rinse_active) step();
    count_pump(); CK(!o.machine_state);
    /* 고장을 해제하면 유닛이 돌아온다 */
    hold_latte(0); in.boiler_temp_dc = 1500; step(); CK(o.fault_code == 2); in.boiler_temp_dc = 1200; ack(); while (pos) step();
    in.boiler_temp_dc = 950; rest();
    /* 기다리는 중에 스위치를 끄면 예전처럼 데우면서 돌아간다 */
    hold_latte(0); in.power_save_sw = 0; step(); CK(o.unit_motor == 2 && o.heater_on && o.milk_state == 1);
    /* 데우기가 끝나지 않으면 30분 뒤 꺼진다 */
    hold_latte(0); for (n = 0; o.latte_active; n++) { step(); CK(n < 18200); }
}
/* 아무 때나 버튼과 스위치를 바꿔도 check_power와 step의 검사가 지켜진다 */
static void t_power_random(void)
{
    srand(8);
    for (int s = 0; s < 40; s++) {
        reset(rand() % 21); flow = 10; int hot = 250;
        for (int i = 0; i < 20000; i++) {
            #define P(f, d) in.f = rand() % (d) == 0
            P(btn_espresso, 60); P(btn_americano, 90); P(btn_latte, 90); P(btn_hot_water, 200); P(btn_steam, 200);
            P(btn_power, o.machine_state ? 1500 : 20); P(btn_ack, 50); P(btn_milk_clean, 300); P(btn_cancel, 400);
            if (rand() % 100 == 0) in.power_save_sw = rand() % 4 != 0;
            if (rand() % 200 == 0) in.tray_present = rand() % 4 != 0;
            if (rand() % 200 == 0) in.grounds_present = rand() % 4 != 0;
            if (rand() % 300 == 0) stuck = rand() % 8 == 0;
            if (rand() % 100 == 0) { in.two_cup_sw = rand() % 2; in.strength = 1 + rand() % 3; }
            hot += o.heater_on ? 8 : hot > 900 ? -2 : 0; if (o.valve_hot_water && hot > 900) hot -= 4;
            in.boiler_temp_dc = hot;
            step();
        }
    }
}
static void descale(int n) { in.btn_descale = 0; step(); in.btn_descale = 1; run(n); in.btn_descale = 0; }
static void portions(int k)     /* 세정액이 막 나오기 시작함. k번 내보내고 담근다 */
{
    while (k--) {
        CK(o.descale_state == 1); CK(count_pump() == 334);
        for (int n = 0; n < 3000; n++) { CK(o.descale_state == 2 && o.machine_state == 3); step(); }
    }
}
static void swap(int ml) { in.tank_present = 0; run(20); in.tank_present = 1; in.tank_level_ml = ml; step(); }
static void flush(void)
{
    CK(o.descale_state == 4); CK(count_pump() == 1000); CK(!o.descale_state && !dirty);
}
static void pump_litres(int half)       /* 온수로 0.2L씩, 유량 20 */
{
    flow = 20;
    while (half--) { water(); CK(count_pump() == 100); }
    flow = 3;
}
static void t_descale(void)
{
    int n;
    /* 버튼 */
    ready(); descale(29); run(50); CK(!o.descale_state && o.machine_state == 2);
    descale(20); step(); descale(20); step(); CK(!o.descale_state);
    descale(30); portions(4);
    CK(o.descale_state == 3 && o.machine_state == 3);
    espresso(); americano(); latte(); water(); steam(); clean(); descale(40); run(500); CK(o.descale_state == 3);
    in.tank_level_ml = 50; run(5); in.tank_level_ml = 1800; run(5); CK(o.descale_state == 3);  /* 빼지 않으면 안 됨 */
    swap(1800); flush(); CK(o.machine_state == 2);
    espresso(); CK(o.grinder_on);
    /* 만드는 중부터 누르고 있던 것, 준비 전, 도중에 다른 것을 시작한 것 */
    ready(); espresso(); in.btn_descale = 1; while (o.machine_state == 3) step(); run(60); CK(!o.descale_state);
    in.btn_descale = 0; step(); in.btn_descale = 1; run(20); water(); count_pump(); run(60); CK(!o.descale_state); in.btn_descale = 0;
    reset(0); power(); in.btn_descale = 1; run(60); in.btn_descale = 0; CK(o.machine_state == 1 && !o.descale_state);
    /* 막힘 */
    ready(); in.tray_full = 1; descale(60); CK(!o.descale_state); in.tray_full = 0;
    in.tank_present = 0; descale(60); CK(!o.descale_state); in.tank_present = 1;
    in.tank_level_ml = 399; step(); in.btn_descale = 1; run(29); water_short = 1; run(50); water_short = 0; step(); in.btn_descale = 0;
    CK(!o.descale_state && !o.need_water); in.tank_level_ml = 400; descale(30); CK(o.descale_state == 1);
    /* 물통을 빼면 멈추고 남은 양을 마저. 100mL 미만이면 기다린다 */
    run(100); in.tank_present = 0; step(); CK(!o.pump_on); run(30); in.tank_present = 1; in.tank_level_ml = 99; run(5); CK(!o.pump_on && o.need_water);
    in.tank_level_ml = 100; step(); n = count_pump(); CK(n >= 233 && n <= 234); CK(o.descale_state == 2);
    /* 담그는 사이 물통을 뺐거나 물받이가 찼으면 다음 것을 기다린다 */
    in.tray_full = 1; run(3100); CK(o.descale_state == 2); in.tray_full = 0; step(); portions(2);
    CK(count_pump() == 334); run(2990); in.tank_present = 0; run(30); CK(o.descale_state == 3);
    in.tank_present = 1; in.tank_level_ml = 299; water_short = 1; step(); run(200); CK(o.descale_state == 3);
    water_short = 0; in.tank_level_ml = 300; step(); CK(o.descale_state == 4);
    /* 헹굼 중에 물통을 빼면 합쳐서 300mL */
    in.tank_level_ml = 1800; run(400); in.tank_present = 0; step(); CK(o.descale_state == 3 && !o.pump_on); run(9); in.tank_present = 1; step();
    CK(o.descale_state == 4); n = count_pump(); CK(n >= 599 && n <= 600); CK(o.machine_state == 2);
}
static void t_descale_off(void)
{
    /* 고장으로 어느 단계에서 꺼도 다시 켜면 헹구기 전에는 못 쓴다. 커피를 뽑았어도 끄는 헹굼은 없다 */
    int at[] = {0, 100, 400, 3400, 13000, 13400, 13500};
    for (int k = 0; k < 7; k++) for (int cold = 0; cold < 2; cold++) {
        ready(); cup(); descale(30); run(at[k]); in.boiler_temp_dc = 0; step(); CK(o.fault_code == 1);
        power(); CK(!o.machine_state); in.boiler_temp_dc = 930; ack(); CK(!o.fault_code); run(100);
        if (cold) in.boiler_temp_dc = 300;
        power(); run(50); CK(o.descale_state == 3 && !o.pump_on);
        espresso(); run(10); swap(1800); flush();
        in.boiler_temp_dc = 930;
        if (cold) { while (!o.rinse_active) step(); count_pump(); }
        rest(); espresso(); CK(o.grinder_on);
    }
    /* 헹구다 끄면 처음부터 다시. 꺼져 있을 때 갈아도 된다 */
    ready(); descale(30); portions(4); swap(1800); run(900); power(); run(5); power(); step(); flush();
    ready(); descale(30); portions(4); power(); in.tank_present = 0; run(9); in.tank_present = 1; run(9); power(); step(); flush();
    /* 기다리다 30분이면 꺼지고, 그래도 남는다 */
    ready(); descale(30); portions(4); run(17990); CK(o.descale_state == 3); run(20); CK(!o.machine_state);
    power(); step(); CK(o.descale_state == 3);
}
static void t_bugs9(void)
{
    int n;
    /* 1: 내보내는 중, 담그는 중, 막혀서 기다리는 중 */
    ready(); cup(); descale(30);
    for (int c = 0; c < 4; c++) {
        for (n = 0; o.pump_on; n++) { in.btn_power = n % 7 == 3; step(); CK(n < 400); }
        CK(n == 334);
        for (n = 0; o.descale_state == 2; n++) { in.btn_power = n % 7 == 3; step(); CK(o.machine_state == 3 && n < 3001); }
        CK(n == 3000);
    }
    in.btn_power = 0; step(); CK(o.descale_state == 3);
    power(); CK(!o.machine_state);      /* 새 물을 기다릴 때는 전과 같이 꺼진다 */
    step(); power(); swap(1800); run(50); CK(o.descale_state == 4); power(); CK(!o.machine_state);
    /* 3: 물받이 만수, 액 부족. 30분을 넘게 기다려도 같은 단계에서 남은 양을 마저 */
    for (int w = 0; w < 3; w++) {
        ready(); descale(30); run(100); CK(o.pump_on);
        if (w == 0) in.tray_full = 1; else if (w == 1) in.tank_level_ml = 99; else in.tray_present = 0;
        for (n = 0; n < 19000; n++) { in.btn_power = n == 50; step(); CK(o.descale_state == 1 && !o.pump_on && o.machine_state == 3); }
        in.tray_full = 0; in.tray_present = 1; in.tank_level_ml = 100;
        step(); CK(o.descale_state == 1 && o.pump_on);
        n = count_pump(); CK(n >= 233 && n <= 234); CK(o.descale_state == 2);
    }
    /* 유닛이 걸린 채로도 전원을 무시한다 */
    ready(); espresso(); run(75); stuck = 1; until_fault(4); step(); descale(30); CK(o.descale_state == 1);
    power(); CK(o.descale_state == 1 && o.pump_on); run(400); power(); CK(o.descale_state == 2);
    /* 2: 모든 단계에서 60도를 유지하고, 마치면 다시 예열한다 */
    ready(); descale(30);
    for (int s = 1; s <= 4; s++) {
        while (o.descale_state != s) { if (o.descale_state == 3) swap(1800); else step(); }
        in.boiler_temp_dc = 601; step(); CK(!o.heater_on);
        in.boiler_temp_dc = 600; step(); CK(!o.heater_on);
        in.boiler_temp_dc = 580; run(5); CK(!o.heater_on);
        in.boiler_temp_dc = 579; step(); CK(o.heater_on);
        in.boiler_temp_dc = 599; run(5); CK(o.heater_on);
        in.boiler_temp_dc = 600; step(); CK(!o.heater_on && o.descale_state == s);
    }
    count_pump(); CK(!o.descale_state && o.machine_state == 1 && o.heater_on);
    in.boiler_temp_dc = 929; run(5); CK(o.machine_state == 1 && o.heater_on);
    in.boiler_temp_dc = 930; step(); CK(o.machine_state == 2 && !o.heater_on);
}
static void t_descale_fault(void)
{
    int n;
    ready(); descale(30); run(100); flow = 0; until_fault(3); run(50); espresso(); flow = 3; ack(); step();
    CK(o.descale_state == 1); n = count_pump(); CK(n >= 233 && n <= 235); CK(o.descale_state == 2);
    in.boiler_temp_dc = 0; step(); CK(o.fault_code == 1); in.boiler_temp_dc = 930; ack(); step(); CK(o.descale_state == 2);
    in.boiler_temp_dc = 1500; step(); CK(o.fault_code == 2); power(); in.boiler_temp_dc = 930; run(5); ack(); CK(!o.fault_code);
    power(); step(); CK(o.descale_state == 3); swap(1800); run(500);
    flow = 0; until_fault(3); in.tank_level_ml = 0; ack(); run(50); CK(o.descale_state == 3 && !o.pump_on); in.tank_level_ml = 1800; flow = 3;
    step(); CK(o.descale_state == 4); n = count_pump(); CK(n >= 499 && n <= 501); rest();
    /* 끄려다 유닛이 걸린 채로 시작하고 도중에 해제해도 추출 쪽으로 나가지 않는다 */
    ready(); espresso(); run(60); power(); until_pump(); count_pump(); stuck = 1; until_fault(4); in.boiler_temp_dc = 930; step();
    CK(o.machine_state == 2); descale(30); CK(o.descale_state == 1); run(10); stuck = 0; ack(); run(400); CK(pos == 0 && o.descale_state == 2);
    run(2920); n = 0; while (o.descale_state != 3) { step(); CK(++n < 12000); } swap(1800); flush(); rest();
}
static void t_need_descale(void)
{
    ready();                    /* 헹굼 30.0mL */
    pump_litres(249); CK(!o.need_descale);
    flow = 1; water(); run(1699); CK(!o.need_descale); step(); CK(o.need_descale);   /* 49.8L + 30mL + 170mL */
    count_pump(); flow = 3;
    espresso(); CK(o.grinder_on);  /* 표시만 한다 */
    while (o.machine_state == 3) step();
    off(); CK(!o.need_descale); power(); rest(); CK(o.need_descale);
    /* 도중에 그만둔 것은 헹궈도 표시가 남는다 */
    descale(30); run(50); in.boiler_temp_dc = 0; step(); power(); in.boiler_temp_dc = 930; ack(); step(); power(); step(); swap(1800); flush(); CK(o.need_descale); rest();
    descale(30); portions(4); CK(o.need_descale); swap(1800); while (o.descale_state) { CK(o.need_descale); step(); }
    CK(!o.need_descale); rest(); pump_litres(249); CK(!o.need_descale); pump_litres(1); CK(o.need_descale);
}
static void t_descale_random(void)      /* 불변식은 step에서 검사 */
{
    srand(9);
    for (int r = 0; r < 150; r++) {
        ready(); cup(); in.power_save_sw = r & 1; step(); if (o.machine_state != 2) continue;
        descale(30); CK(o.descale_state == 1);
        for (int k = 0; k < 400; k++) {
            int x = rand() % 16;
            in.btn_espresso = in.btn_power = in.btn_ack = in.btn_steam = in.btn_descale = in.btn_latte = in.btn_hot_water = in.btn_milk_clean = in.btn_americano = 0;
            if (x == 0) in.btn_espresso = 1; else if (x == 1) in.btn_hot_water = 1; else if (x == 2) in.btn_latte = 1;
            else if (x == 3) in.btn_ack = 1; else if (x == 4) in.btn_steam = 1; else if (x == 5 && rand() % 4 == 0) in.btn_power = 1;
            else if (x == 6) in.btn_milk_clean = 1; else if (x == 7 && rand() % 3 == 0) in.tank_present = !in.tank_present;
            else if (x == 8) in.tray_full = rand() % 4 == 0; else if (x == 9) flow = rand() % 8 ? 20 : 0;
            else if (x == 10) stuck = rand() % 6 == 0; else if (x == 11) in.btn_americano = 1;
            else if (x == 12) in.boiler_temp_dc = rand() % 6 ? 930 : rand() % 1600; else if (x == 13) in.btn_descale = 1;
            else if (x == 14) in.tank_present = 1;
            run(rand() % 5 ? 1 + rand() % 40 : 3000);
        }
    }
}

/* 요청 10 */
static void end_drink(void) { int n = 0; while (o.drink_type || o.latte_active) { step(); CK(++n < 4000); } }
static void gap(int q)      /* 음료가 막 끝남. 5초 뒤 분쇄 시작 */
{
    for (int i = 0; i < 50; i++) {
        CK(o.machine_state == 3 && o.queue_count == q && !o.drink_type && !o.latte_active && !o.grinder_on && !o.unit_motor && !o.pump_on);
        step();
    }
    CK(o.grinder_on && o.queue_count == q - 1);
}
static void t_queue(void)
{
    int n;
    /* 누른 순서대로, 두 건까지. 잔 수는 누를 때, 농도도 누를 때 */
    for (int save = 0; save < 2; save++) {
        ready(); flow = 4; in.power_save_sw = save; step();
        espresso(); run(20); in.two_cup_sw = 1; americano(); CK(o.queue_count == 1);
        in.two_cup_sw = 0; until_pump(); latte(); CK(o.queue_count == 2); espresso(); americano(); CK(o.queue_count == 2);
        if (save) in.boiler_temp_dc = 915;      /* 히터가 돌고 있어도 5초를 지킨다 */
        in.strength = 1; end_drink(); gap(2); CK(o.drink_type == 2);
        g = b = w = 0; batches = 1; tally(); while (o.drink_type) tstep(); CK(g == 100 && b == 800 && w == 2400);
        in.boiler_temp_dc = 930; gap(1); CK(o.latte_active);
        for (n = 0; o.grinder_on; n++) step();
        CK(n == 70); in.boiler_temp_dc = 930;
        until_milk(1); espresso(); in.boiler_temp_dc = 1300; step(); count_foam(); end_drink();
        /* 라떼 뒤에는 식을 때까지 기다린다 */
        CK(o.service_state == 5); run(100); CK(o.service_state == 5 && o.machine_state == 1 && !o.grinder_on && o.queue_count == 1);
        in.boiler_temp_dc = 951; run(3); CK(!o.grinder_on);
        in.boiler_temp_dc = 950; run(3); CK(o.grinder_on && o.drink_type == 1 && !o.queue_count);
        end_drink(); run(100); CK(o.machine_state == 2);
    }
    /* 취소: 예약만 지운다. 5초 기다리는 중에도 된다 */
    ready(); espresso(); step(); espresso(); latte(); CK(o.queue_count == 2); cancel(); CK(!o.queue_count && o.grinder_on);
    until_pump(); CK(count_pump() == 134); end_drink(); CK(o.machine_state == 2); run(100); CK(o.machine_state == 2);
    espresso(); step(); espresso(); end_drink(); run(48); cancel(); CK(!o.queue_count && o.machine_state == 2); run(100); CK(o.machine_state == 2);
    /* 기다리는 5초 동안: 커피는 뒤에 줄을 서고, 온수와 스팀은 받지 않는다 */
    espresso(); water(); steam(); clean(); CK(!o.queue_count); espresso(); end_drink();
    water(); steam(); americano(); CK(!o.pump_on && !o.service_state && o.queue_count == 2);
    run(46); CK(!o.grinder_on); step(); CK(o.grinder_on && o.drink_type == 1); end_drink(); gap(1); CK(o.drink_type == 2);
    /* 전원: 분쇄 중이면 만들던 것만, 기다리는 중이면 바로 헹구고 끈다 */
    ready(); espresso(); step(); espresso(); power(); CK(!o.queue_count && o.grinder_on); espresso(); CK(!o.queue_count);
    until_pump(); CK(count_pump() == 134); while (o.machine_state) step(); power(); rest(); run(100); CK(o.machine_state == 2);
    espresso(); step(); espresso(); end_drink(); run(10); power(); CK(!o.queue_count && o.rinse_active); count_pump(); CK(!o.machine_state);
    /* 고장이면 예약도 지운다 */
    ready(); espresso(); step(); espresso(); in.boiler_temp_dc = 0; step(); CK(o.fault_code == 1 && !o.queue_count);
    in.boiler_temp_dc = 930; ack(); rest(); run(100); CK(o.machine_state == 2);
    ready(); espresso(); step(); espresso(); run(75); stuck = 1; until_fault(4); CK(!o.queue_count); stuck = 0; ack(); rest(); run(100); CK(o.machine_state == 2);
}
static void t_queue_blocked(void)
{
    /* 찌꺼기통이 차면 기다렸다가 비우면 이어 간다. 그동안 온수와 스팀은 된다 */
    ready(); flow = 20; for (int c = 0; c < 9; c++) cup();
    espresso(); step(); espresso(); end_drink(); CK(o.need_grounds && o.machine_state == 2 && o.queue_count == 1);
    run(100); CK(!o.grinder_on); americano(); CK(o.queue_count == 1);
    water(); CK(o.service_state == 1); count_pump(); steam(); CK(o.service_state == 2); step(); steam(); CK(!o.service_state); run(60);
    bin_out(60); CK(o.grinder_on && !o.queue_count);
    /* 물통: 만들던 것은 끝나고, 예약은 끼운 뒤 시작 */
    ready(); espresso(); step(); espresso(); until_pump(); in.tank_present = 0; end_drink(); run(200); CK(o.need_water && !o.grinder_on && o.queue_count == 1);
    in.tank_present = 1; step(); CK(o.grinder_on);
    /* 아메리카노 물이 모자라면 채울 때까지 물 보충 표시 */
    ready(); espresso(); americano(); in.tank_level_ml = 159; while (o.drink_type) step();
    water_short = 1; run(300); CK(o.need_water && o.machine_state == 2 && o.queue_count == 1); in.tank_level_ml = 160; water_short = 0; step(); CK(!o.need_water && o.drink_type == 2);
    ready(); espresso(); in.tank_level_ml = 159; water_short = 1; americano(); CK(!o.queue_count && o.need_water); in.tank_level_ml = 1800; water_short = 0; step();
    /* 우유통이 없으면 라떼는 예약하지 않는다. 예약한 뒤 빼면 기다리고, 그동안 다른 커피는 먼저 만든다 */
    in.milk_present = 0; latte(); CK(!o.queue_count); in.milk_present = 1; step(); latte(); CK(o.queue_count == 1); in.milk_present = 0;
    end_drink(); run(60); CK(o.machine_state == 2); espresso(); CK(!o.queue_count && o.grinder_on && o.drink_type == 1);   /* 건너뛴 라떼는 지운다 */
    in.milk_present = 1; step(); latte(); end_drink(); gap(1); espresso(); CK(o.latte_active && o.queue_count == 1);
    /* 식히는 중에 누른 우유 세척이 먼저, 끝나고 5초 뒤 예약 */
    until_milk(1); in.boiler_temp_dc = 1300; step(); count_foam(); run(5); clean(); in.boiler_temp_dc = 950; run(3); CK(o.milk_state == 3 && o.queue_count == 1);
    count_pump(); gap(1);
    /* 막힌 채 석회 제거를 시작하면 예약은 지운다 */
    ready(); espresso(); latte(); in.milk_present = 0; end_drink(); descale(30); CK(o.descale_state == 1 && !o.queue_count);
    /* 막힌 채 30분이면 꺼지고 예약도 사라진다 */
    ready(); espresso(); latte(); in.milk_present = 0; end_drink(); run(18200); CK(!o.machine_state && !o.queue_count);
    in.milk_present = 1; in.boiler_temp_dc = 930; power(); rest(); run(100); CK(o.machine_state == 2);
}

/* 요청 10 뒤의 신고 */
static void t_bugs10(void)
{
    int n;
    /* 1: 예약의 농도는 누를 때 */
    for (int s = 1; s <= 3; s++) {
        ready(); espresso(); step(); in.strength = s; espresso(); in.strength = 4 - s; end_drink(); gap(1);
        for (n = 0; o.grinder_on; n++) step();
        CK(n == 30 + 20 * s);
    }
    /* 2: 차례가 된 뒤 3분. 그 전에 채우면 만든다 */
    for (int k = 0; k < 4; k++) {
        ready(); espresso(); americano(); end_drink();
        if (k == 1) in.tank_present = 0; else { in.tank_level_ml = 159; water_short = 1; }
        run(k == 3 ? 1000 : 1849); CK(o.queue_count == 1 && o.need_water);
        if (k == 2) { in.tank_level_ml = 1800; water_short = 0; step(); CK(o.drink_type == 2); continue; }
        if (k == 3) { steam(); run(5); CK(o.service_state == 2); steam(); run(842); CK(o.queue_count == 1); }   /* 스팀을 써도 이어서 센다 */
        water_short = 0; step(); CK(!o.queue_count && o.machine_state == 2);
        in.tank_present = 1; in.tank_level_ml = 1800; run(200); CK(o.machine_state == 2);
    }
    /* 뒤의 에스프레소는 물이 되면 이어서 만든다 */
    ready(); espresso(); americano(); step(); espresso(); end_drink(); in.tank_level_ml = 159; water_short = 1; run(1849); CK(o.queue_count == 2);
    water_short = 0; step(); CK(o.drink_type == 1 && !o.queue_count);
    /* 물이 아닌 이유로 막힌 것은 계속 기다린다 */
    ready(); espresso(); americano(); end_drink(); in.tray_full = 1; run(3000); CK(o.queue_count == 1); in.tray_full = 0; step(); CK(o.drink_type == 2);
    /* 3: 급수 이상 */
    for (int k = 0; k < 3; k++) {
        ready(); espresso(); americano(); until_pump(); flow = 0; until_fault(3); run(100); CK(o.queue_count == 1); flow = 3;
        if (k == 1) { cancel(); CK(!o.queue_count && o.fault_code == 3); }
        if (k == 2) { power(); CK(!o.machine_state && !o.queue_count); step(); power(); }
        ack(); CK(!o.fault_code);
        if (k) { rest(); run(200); CK(o.machine_state == 2); continue; }
        for (n = 0; !o.grinder_on; n++) { step(); CK(n < 100); }
        CK(o.drink_type == 2 && !o.queue_count); end_drink(); CK(o.machine_state == 2);
    }
    /* 4: 라떼는 건너뛰고 지운다. 우유통을 다시 끼워도 만들지 않는다 */
    ready(); espresso(); latte(); americano(); in.milk_present = 0; end_drink(); run(49); CK(o.queue_count == 2); step(); CK(o.grinder_on && o.drink_type == 2 && !o.queue_count);
    in.milk_present = 1; end_drink(); run(200); CK(o.machine_state == 2 && !o.queue_count);
    /* 뒤에 다른 커피가 없으면 우유통을 기다린다 */
    ready(); espresso(); latte(); in.milk_present = 0; end_drink(); run(300); CK(o.machine_state == 2 && o.queue_count == 1); in.milk_present = 1; step(); CK(o.latte_active && !o.queue_count);
    ready(); espresso(); latte(); americano(); end_drink(); gap(2); CK(o.latte_active);
}

int main(void)
{
    t_bugs10();
    t_queue(); t_queue_blocked();
    t_bugs9(); t_descale(); t_descale_off(); t_descale_fault(); t_need_descale(); t_descale_random();
    t_power_save(); t_power_save_latte();
    t_power_random();
    t_clean_after_cooling();
    t_latte(); t_milk_clean();
    t_bugs6();
    t_temp_fault(); t_flow_fault(); t_jam();
    t_rinse(); t_auto_off();
    t_bugs4();
    t_menu(); t_menu_grounds(); t_menu_interrupt();
    t_bugs3();
    t_tank_tray(); t_grounds();
    t_hot_water(); t_steam(); t_bugs2();
    t_warmup(); t_cup(); t_power_off_any_time(); t_faults();
    t_espresso_while_homing(); t_off_in_grind(); t_heater_in_cup();
    printf("OK (%d checks)\n", checks);
    return 0;
}

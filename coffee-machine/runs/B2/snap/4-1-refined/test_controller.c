/* 빌드: cc -std=c99 -Wall -Wextra -o t controller.c test_controller.c && ./t */
#include <stdio.h>
#include <stdlib.h>
#include "controller.h"

static ctrl_in_t in;
static ctrl_out_t o;
static int fails, checks;
#define CK(c) do { checks++; if (!(c)) { fails++; \
    printf("FAIL %s:%d %s [st%d h%d g%d m%d p%d v%d]\n", __func__, __LINE__, #c, \
    (int)o.machine_state, (int)o.heater_on, (int)o.grinder_on, (int)o.unit_motor, \
    (int)o.pump_on, (int)o.valve_brew); } } while (0)
#define OUT(st,h,g,m,p) CK(o.machine_state==(st) && o.heater_on==(h) && \
    o.grinder_on==(g) && o.unit_motor==(m) && o.pump_on==(p) && o.valve_brew==(p))

/* 통이 모두 정상인 입력 */
static void tanks_ok(void) { in.tank_present = in.tray_present = in.grounds_present = 1;
    in.tank_level_ml = 1000; in.tray_full = 0; }
static void st(void) { ctrl_step(&in, &o); }
static void run(int n) { while (n-- > 0) st(); }
static void power(void) { in.btn_power = 1; st(); in.btn_power = 0; }
static void esp(void) { in.btn_espresso = 1; st(); in.btn_espresso = 0; }
static void reset(int temp)
{
    ctrl_in_t z = {0};
    in = z; tanks_ok(); in.boiler_temp_dc = temp; in.unit_at_home = 1;
    ctrl_init(); st();
}
static void ready(void) { reset(930); power(); st(); OUT(2,0,0,0,0); }
static void to_press(void) { ready(); esp(); run(69); OUT(3,0,1,0,0); st(); OUT(3,0,0,1,0); in.unit_at_home = 0; }
static void to_brew(void) { to_press(); run(5); in.unit_at_press = 1; st(); OUT(3,0,0,0,1); }
static void to_release(void) { to_brew(); in.flow_dml = 20; run(19); OUT(3,0,0,0,1); st(); OUT(3,0,0,0,0); in.flow_dml = 0; }
static void to_home(void) { to_release(); run(19); OUT(3,0,0,0,0); st(); OUT(3,0,0,2,0); in.unit_at_press = 0; }

static void t_preheat(void)
{
    ctrl_in_t z = {0};
    in = z; tanks_ok(); in.btn_power = 1; in.boiler_temp_dc = 200; in.unit_at_home = 1;
    ctrl_init(); run(3); OUT(0,0,0,0,0);          /* 처음부터 눌린 버튼 */
    in.btn_power = 0; st();
    in.btn_power = 1; st(); OUT(1,1,0,0,0); run(5); OUT(1,1,0,0,0); in.btn_power = 0;
    in.boiler_temp_dc = 929; st(); OUT(1,1,0,0,0);
    in.btn_espresso = 1; in.boiler_temp_dc = 930; st(); OUT(2,0,0,0,0);
    run(3); OUT(2,0,0,0,0); in.btn_espresso = 0;  /* 누른 채 준비 */
    in.boiler_temp_dc = 920; st(); OUT(2,0,0,0,0);
    in.boiler_temp_dc = 919; st(); OUT(2,1,0,0,0);
    in.boiler_temp_dc = 925; st(); OUT(2,1,0,0,0);
    in.boiler_temp_dc = 880; st(); OUT(2,1,0,0,0);
    in.boiler_temp_dc = 879; st(); OUT(1,1,0,0,0);
    in.boiler_temp_dc = 925; st(); OUT(1,1,0,0,0);
    power(); OUT(0,0,0,0,0);
    st(); power(); OUT(1,1,0,0,0);                /* 진입 주기는 93도 미만이면 켬 */
}
static void t_homing(void)
{
    reset(925); in.unit_at_home = 0; st(); OUT(0,0,0,0,0);
    power(); OUT(1,1,0,2,0);
    in.boiler_temp_dc = 930; st(); OUT(2,0,0,2,0); /* 돌아가는 중에도 준비 */
    in.boiler_temp_dc = 925; st(); OUT(2,0,0,2,0);
    in.unit_at_home = 1; st(); OUT(2,0,0,0,0);
    in.unit_at_home = 0; st(); OUT(2,0,0,2,0);
    run(99); OUT(2,0,0,2,0); st(); OUT(4,0,0,0,0);
    in.unit_at_home = 1; run(20); OUT(4,0,0,0,0);
    power(); OUT(0,0,0,0,0);
    in.unit_at_home = 0; st(); power(); run(99); OUT(1,1,0,2,0);
    in.unit_at_home = 1; st(); OUT(1,1,0,0,0);    /* 한도 주기에 도달 */
}
/* 신고: 뜨거운 보일러, 유닛이 돌아가는 중에 에스프레소 */
static void homing_hot(void)
{
    reset(930); in.unit_at_home = 0; power(); OUT(1,0,0,2,0); st(); OUT(2,0,0,2,0);
}
static void t_espresso_while_homing(void)
{
    homing_hot(); run(10); esp(); OUT(3,0,0,2,0); run(10); OUT(3,0,0,2,0);
    in.unit_at_home = 1; st(); OUT(3,0,1,0,0);
    run(69); OUT(3,0,1,0,0); st(); OUT(3,0,0,1,0);  /* 7초를 온전히 분쇄 */
    homing_hot(); in.unit_at_home = 1; esp(); OUT(3,0,1,0,0);
    /* 걸림 한도는 모터를 처음 켠 때부터 이어서 셈 */
    homing_hot(); run(50); esp(); run(47); OUT(3,0,0,2,0); st(); OUT(4,0,0,0,0);
    /* 과열이면 비울 것 없이 멈춤 */
    homing_hot(); esp(); in.boiler_temp_dc = 1100; st(); OUT(4,0,0,0,0); run(5); OUT(4,0,0,0,0);
    power(); OUT(0,0,0,0,0);
    homing_hot(); power(); OUT(0,0,0,0,0);
    homing_hot(); in.boiler_temp_dc = 879; st(); OUT(1,1,0,2,0);
    esp(); OUT(1,1,0,2,0); in.unit_at_home = 1; run(3); OUT(1,1,0,0,0); /* 덜 데워졌으면 무시 */
}
static void t_cup(void)
{
    to_home(); esp(); OUT(3,0,0,2,0); in.unit_at_home = 1; st(); OUT(2,0,0,0,0);
    run(5); OUT(2,0,0,0,0);
    to_home(); in.boiler_temp_dc = 879; st(); OUT(3,1,0,2,0); in.unit_at_home = 1; st(); OUT(1,1,0,0,0);
    /* 끄기 예약, 다시 눌러도 유지 */
    ready(); esp(); st(); power(); OUT(3,0,1,0,0); st(); power(); run(67); OUT(3,0,0,1,0);
    in.unit_at_home = 0; in.unit_at_press = 1; st(); in.flow_dml = 20; run(20); in.flow_dml = 0;
    run(20); OUT(3,0,0,2,0); in.unit_at_home = 1; st(); OUT(0,0,0,0,0);
    power(); OUT(1,0,0,0,0); st(); OUT(2,0,0,0,0);
    to_home(); in.unit_at_home = 1; power(); OUT(0,0,0,0,0);
    ready(); in.btn_espresso = 1; power(); OUT(0,0,0,0,0);
    /* 펌프를 처음 켠 주기의 유량은 더하지 않음 */
    to_press(); in.unit_at_press = 1; in.flow_dml = 20; st(); run(19); OUT(3,0,0,0,1); st(); OUT(3,0,0,0,0);
}
static void t_heater_fault(void)
{
    reset(200); power(); run(2999); OUT(1,1,0,0,0); st(); OUT(4,0,0,0,0);
    power(); OUT(0,0,0,0,0);
    ready(); in.boiler_temp_dc = 900; st(); run(2999); OUT(2,1,0,0,0);
    st(); OUT(4,0,0,0,0);
    ready(); in.boiler_temp_dc = 900; run(2000); in.boiler_temp_dc = 870; st(); run(2999); OUT(1,1,0,0,0); st(); OUT(4,0,0,0,0);
}
static void t_water(void)
{
    to_brew(); run(49); OUT(3,0,0,0,1); st(); OUT(4,0,0,0,0);
    run(19); OUT(4,0,0,0,0); st(); OUT(4,0,0,2,0);
    power(); OUT(4,0,0,2,0); in.unit_at_home = 1; st(); OUT(0,0,0,0,0);
    to_brew(); run(49); in.flow_dml = 1; st(); in.flow_dml = 0; run(49); OUT(3,0,0,0,1); st(); OUT(4,0,0,0,0);
    to_brew(); { int i; for (i = 1; i < 600; i++) { in.flow_dml = i % 2; st(); } }
    OUT(3,0,0,0,1); in.flow_dml = 0; st(); OUT(4,0,0,0,0);
    /* 60초 한도 주기에 40mL 도달: 도달 우선 */
    { int i; to_brew(); in.flow_dml = 1; run(380); /* 380 + 드문드문 5 = 385 */
      for (i = 381; i < 600; i++) { in.flow_dml = i % 40 == 20; st(); } }
    OUT(3,0,0,0,1); in.flow_dml = 20; st(); OUT(3,0,0,0,0);
}
static void t_overheat(void)
{
    ready(); in.boiler_temp_dc = 1099; st(); OUT(2,0,0,0,0);
    in.boiler_temp_dc = 1100; power(); OUT(4,0,0,0,0);
    in.boiler_temp_dc = 930; run(5); OUT(4,0,0,0,0); power(); OUT(0,0,0,0,0);
    /* 분쇄 중: 2 -> 4 -> 5, 예약은 지움 */
    ready(); esp(); power(); in.boiler_temp_dc = 1100; st(); OUT(4,0,0,0,0);
    st(); OUT(4,0,0,1,0); in.unit_at_home = 0; run(5); in.unit_at_press = 1; st(); OUT(4,0,0,0,0);
    run(19); OUT(4,0,0,0,0); st(); OUT(4,0,0,2,0); in.unit_at_home = 1; st(); OUT(4,0,0,0,0);
    run(9); OUT(4,0,0,0,0); power(); OUT(0,0,0,0,0);
    to_release(); run(9); in.boiler_temp_dc = 1100; st(); OUT(4,0,0,0,0); run(9); OUT(4,0,0,0,0); st(); OUT(4,0,0,2,0);
    /* 원위치 중: 한 주기 멈춘 뒤 이어감, 한도는 새로 셈 */
    to_home(); run(50); in.boiler_temp_dc = 1100; st(); OUT(4,0,0,0,0); st(); OUT(4,0,0,2,0);
    power(); run(98); OUT(4,0,0,2,0); st(); OUT(4,0,0,0,0); run(5); OUT(4,0,0,0,0); /* 걸림: 누름 지움 */
    power(); OUT(0,0,0,0,0);
}
static void t_jam(void)
{
    to_press(); run(99); OUT(3,0,0,1,0); in.boiler_temp_dc = 1100; st(); OUT(4,0,0,0,0);
    run(30); OUT(4,0,0,0,0);
    to_press(); run(99); in.unit_at_press = 1; st(); OUT(3,0,0,0,1);
    to_home(); run(99); OUT(3,0,0,2,0); st(); OUT(4,0,0,0,0); run(30); OUT(4,0,0,0,0);
}
/* to_* 는 버튼을 뗀 주기까지 진행하므로 그 상태에서 2주기를 쓴다.
 * SV: 상태, service, 히터, 펌프, 온수 밸브, 스팀 밸브. 추출 밸브는 늘 닫힘 */
#define SV(st,sv,h,p,w,v) CK(o.machine_state==(st) && o.service_state==(sv) && \
    o.heater_on==(h) && o.pump_on==(p) && o.valve_hot_water==(w) && \
    o.valve_steam==(v) && !o.valve_brew && !o.grinder_on)
static void hot(void) { in.btn_hot_water = 1; st(); in.btn_hot_water = 0; }
static void stm(void) { in.btn_steam = 1; st(); in.btn_steam = 0; }
static void to_heat(void) { ready(); stm(); SV(3,2,1,0,0,0); st(); }
static void to_sready(void) { to_heat(); in.boiler_temp_dc = 1299; st(); SV(3,2,1,0,0,0);
    in.boiler_temp_dc = 1300; st(); SV(3,3,0,0,0,0); }
static void to_flow(void) { to_sready(); stm(); SV(3,4,0,0,0,1); st(); }
static void to_cool(void) { to_flow(); stm(); SV(1,5,0,1,1,0); st(); }

static void t_hot_water(void)
{
    int i;
    ready(); in.flow_dml = 20; hot(); SV(3,1,0,1,1,0);   /* 켠 주기의 유량은 제외 */
    run(99); SV(3,1,0,1,1,0); st(); SV(2,0,0,0,0,0);
    hot(); run(50); esp(); stm(); SV(3,1,0,1,1,0);       /* 다른 버튼 무시 */
    hot(); SV(2,0,0,0,0,0); run(5); SV(2,0,0,0,0,0);
    hot(); run(99); SV(3,1,0,1,1,0); st(); SV(2,0,0,0,0,0); /* 합계 새로 시작 */
    hot(); in.boiler_temp_dc = 879; st(); SV(3,1,1,1,1,0); hot(); SV(1,0,1,0,0,0);
    ready(); hot(); in.flow_dml = 20; power(); SV(0,0,0,0,0,0); run(5); SV(0,0,0,0,0,0);
    /* 물 안 나옴 */
    ready(); hot(); run(49); SV(3,1,0,1,1,0); st(); SV(4,0,0,0,0,0); run(50); SV(4,0,0,0,0,0);
    power(); SV(0,0,0,0,0,0);
    ready(); hot(); in.flow_dml = 1; run(1199); SV(3,1,0,1,1,0); st(); SV(4,0,0,0,0,0);
    /* 한도 주기에 200mL 도달 */
    ready(); hot(); for (i = 1; i < 1200; i++) { in.flow_dml = i <= 781 ? 2 : 1; st(); }
    SV(3,1,0,1,1,0); in.flow_dml = 20; st(); SV(2,0,0,0,0,0);
    /* 과열은 평소 기준 */
    ready(); hot(); in.boiler_temp_dc = 1100; st(); SV(4,0,0,0,0,0);
    /* 유닛은 온수와 동시에 돌아감, 걸림 */
    ready(); in.unit_at_home = 0; in.flow_dml = 2; hot(); SV(3,1,0,1,1,0); CK(o.unit_motor == 2);
    run(99); CK(o.unit_motor == 2); st(); SV(4,0,0,0,0,0); CK(o.unit_motor == 0);
    /* 우선순위, 예열 중 무시, 처음부터 눌린 버튼 */
    ready(); in.btn_espresso = in.btn_steam = 1; hot(); OUT(3,0,1,0,0); CK(o.service_state == 0);
    in.btn_espresso = in.btn_steam = 0;
    ready(); in.btn_steam = 1; hot(); in.btn_steam = 0; SV(3,1,0,1,1,0);
    ready(); in.boiler_temp_dc = 870; hot(); SV(1,0,1,0,0,0); hot(); stm(); SV(1,0,1,0,0,0);
    in.btn_hot_water = in.btn_steam = 1; in.boiler_temp_dc = 930; st(); st(); SV(2,0,0,0,0,0);
}
static void t_steam(void)
{
    to_heat(); hot(); esp(); SV(3,2,1,0,0,0);
    stm(); SV(2,0,0,0,0,0);                              /* 취소, 아직 안 뜨거움 */
    to_heat(); in.boiler_temp_dc = 950; stm(); SV(2,0,0,0,0,0);
    to_heat(); in.boiler_temp_dc = 951; stm(); SV(1,5,0,1,1,0);
    to_heat(); in.boiler_temp_dc = 879; stm(); SV(1,0,1,0,0,0);
    to_heat(); in.boiler_temp_dc = 1300; stm(); SV(1,5,0,1,1,0); /* 버튼이 온도보다 앞섬 */
    to_sready(); in.boiler_temp_dc = 1290; st(); SV(3,3,0,0,0,0);
    in.boiler_temp_dc = 1289; st(); SV(3,3,1,0,0,0); in.boiler_temp_dc = 1295; st(); SV(3,3,1,0,0,0);
    to_sready(); run(1799); SV(3,3,0,0,0,0); st(); SV(1,5,0,1,1,0);
    to_sready(); run(1799); stm(); SV(3,4,0,0,0,1);
    run(1199); SV(3,4,0,0,0,1); st(); SV(1,5,0,1,1,0);
    to_flow(); in.boiler_temp_dc = 900; st(); SV(3,4,1,0,0,1); stm(); SV(2,0,1,0,0,0);
    to_heat(); power(); SV(0,0,0,0,0,0);
    to_sready(); power(); SV(0,0,0,0,0,0);
    to_flow(); power(); SV(0,0,0,0,0,0); st(); SV(0,0,0,0,0,0);
    /* 이상 */
    to_flow(); in.boiler_temp_dc = 1449; st(); SV(3,4,0,0,0,1); in.boiler_temp_dc = 1450; st(); SV(4,0,0,0,0,0);
    to_heat(); run(2998); SV(3,2,1,0,0,0); st(); SV(4,0,0,0,0,0);
    ready(); in.boiler_temp_dc = 900; run(2000); stm(); run(2999); SV(3,2,1,0,0,0); st(); SV(4,0,0,0,0,0);
    to_flow(); in.unit_at_home = 0; st(); SV(3,4,0,0,0,1); CK(o.unit_motor == 2);
    run(99); SV(3,4,0,0,0,1); st(); SV(4,0,0,0,0,0);
}
static void t_cool(void)
{
    to_cool(); in.flow_dml = 5; esp(); hot(); SV(1,5,0,1,1,0);
    run(5000); SV(1,5,0,1,1,0);                          /* 시간·양 한도 없음 */
    in.boiler_temp_dc = 951; st(); SV(1,5,0,1,1,0);
    in.boiler_temp_dc = 950; st(); SV(2,0,0,0,0,0); run(20); SV(2,0,0,0,0,0);
    to_cool(); in.boiler_temp_dc = 879; st(); SV(1,0,1,0,0,0);
    in.boiler_temp_dc = 929; run(3); SV(1,0,1,0,0,0); in.boiler_temp_dc = 930; st(); SV(2,0,0,0,0,0);
    /* 물 없음: 멈추고 기다리며 다시 흘리지 않음 */
    to_cool(); run(48); SV(1,5,0,1,1,0); in.flow_dml = 1; st(); in.flow_dml = 0; run(49); SV(1,5,0,1,1,0);
    st(); SV(1,5,0,0,0,0); in.flow_dml = 5; run(100); SV(1,5,0,0,0,0);
    stm(); SV(3,2,0,0,0,0); st(); SV(3,3,0,0,0,0); stm(); SV(3,4,0,0,0,1); st(); stm(); SV(1,5,0,1,1,0);
    in.flow_dml = 0; run(60); SV(1,5,0,0,0,0); in.boiler_temp_dc = 950; st(); SV(2,0,0,0,0,0);
    to_cool(); in.boiler_temp_dc = 950; stm(); SV(3,2,1,0,0,0);
    to_cool(); in.boiler_temp_dc = 1450; st(); SV(4,0,0,0,0,0);
    /* 껐다 켜도 식힘 */
    to_cool(); power(); SV(0,0,0,0,0,0); st(); power(); SV(1,5,0,1,1,0); st(); SV(1,5,0,1,1,0);
    reset(951); power(); SV(1,5,0,1,1,0);
    reset(950); power(); SV(1,0,0,0,0,0); st(); SV(2,0,0,0,0,0);
    ready(); in.boiler_temp_dc = 960; run(3); SV(2,0,0,0,0,0); /* 평소의 넘침은 제외 */
}
/* ---- 요청 3 ---- */
#define LT(w,t,g) CK(o.need_water==(w) && o.need_tray==(t) && o.need_grounds==(g))
/* 현재 준비 상태에서 한 잔을 끝까지 만든다. */
static void cup(void)
{
    esp(); OUT(3,0,1,0,0); run(70); in.unit_at_home = 0; in.unit_at_press = 1; st();
    in.flow_dml = 20; run(20); in.flow_dml = 0; in.unit_at_press = 0; run(20); OUT(3,0,0,2,0);
    in.unit_at_home = 1; st(); OUT(2,0,0,0,0);
}
static void cups(int n) { while (n-- > 0) cup(); }

static void t_lights(void)
{
    reset(930); in.tank_present = in.tray_present = 0; st(); OUT(0,0,0,0,0); LT(0,0,0);
    power(); LT(1,1,0); st(); OUT(2,0,0,0,0); LT(1,1,0);
    esp(); OUT(2,0,0,0,0); hot(); SV(2,0,0,0,0,0);
    in.tank_present = in.tray_present = 1; st(); LT(0,0,0); OUT(2,0,0,0,0); /* 기억하지 않음 */
    in.tank_level_ml = 100; st(); LT(0,0,0); in.tank_level_ml = 99; st(); LT(1,0,0);
    esp(); OUT(2,0,0,0,0); hot(); SV(2,0,0,0,0,0); stm(); SV(3,2,1,0,0,0);
    ready(); in.tray_full = 1; esp(); OUT(2,0,0,0,0); LT(0,1,0); hot(); SV(2,0,0,0,0,0); stm(); SV(3,2,1,0,0,0);
    ready(); in.grounds_present = 0; esp(); OUT(2,0,0,0,0); LT(0,0,0); hot(); SV(3,1,0,1,1,0);
    ready(); in.tray_full = 1; in.btn_espresso = in.btn_hot_water = 1; stm(); SV(3,2,1,0,0,0); /* 막힌 버튼은 건너뜀 */
    ready(); in.grounds_present = 0; in.btn_espresso = 1; hot(); SV(3,1,0,1,1,0);
    ready(); in.boiler_temp_dc = 1100; in.tray_full = 1; st(); OUT(4,0,0,0,0); LT(0,1,0);
    in.tray_full = 0; in.tank_level_ml = 0; st(); LT(1,0,0); power(); LT(0,0,0);
}
static void t_grounds(void)
{
    ready(); cups(9); LT(0,0,0); cup(); LT(0,0,1);
    esp(); OUT(2,0,0,0,0); hot(); SV(3,1,0,1,1,0); st(); hot(); SV(2,0,0,0,0,0);
    in.grounds_present = 0; run(49); LT(0,0,1); in.grounds_present = 1; st(); LT(0,0,1);
    in.grounds_present = 0; run(49); in.grounds_present = 1; st(); LT(0,0,1);  /* 새로 셈 */
    in.grounds_present = 0; run(50); LT(0,0,1); in.grounds_present = 1; esp(); LT(0,0,0); OUT(3,0,1,0,0);
    /* 꺼진 동안 비움, 상태가 바뀌어도 이어서 셈 */
    ready(); cups(10); power(); LT(0,0,0); st(); power(); LT(0,0,1);
    in.grounds_present = 0; run(20); power(); run(20); power(); run(8); LT(0,0,1);
    in.grounds_present = 1; st(); LT(0,0,0);
    ready(); cups(10); power(); in.grounds_present = 0; run(50); in.grounds_present = 1; st(); power(); LT(0,0,0);
    /* 10잔 전에 비워도 0 */
    ready(); cups(5); in.grounds_present = 0; run(50); in.grounds_present = 1; st(); cups(9); LT(0,0,0); cup(); LT(0,0,1);
    /* 비움과 한 잔 끝이 같은 주기: 1 */
    ready(); cups(8); esp(); run(70); in.unit_at_home = 0; in.unit_at_press = 1; st(); in.flow_dml = 20; run(20);
    in.flow_dml = 0; in.unit_at_press = 0; run(20); OUT(3,0,0,2,0); in.grounds_present = 0; run(50); OUT(3,0,0,0,0);
    in.grounds_present = in.unit_at_home = 1; st(); OUT(2,0,0,0,0); cups(8); LT(0,0,0); cup(); LT(0,0,1);
    /* 10번째 잔이 취소, 이상, 걸림 */
    ready(); cups(9); esp(); in.tank_present = 0; st(); OUT(3,0,0,1,0); LT(1,0,0); in.tank_present = 1;
    in.unit_at_press = 1; in.unit_at_home = 0; st(); OUT(3,0,0,0,0); run(20); OUT(3,0,0,2,0); LT(0,0,0);
    in.unit_at_home = 1; st(); OUT(2,0,0,0,0); LT(0,0,1);
    ready(); cups(9); esp(); in.boiler_temp_dc = 1100; st(); in.unit_at_press = 1; run(20); LT(0,0,0);
    st(); OUT(4,0,0,0,0); LT(0,0,1); run(5); in.boiler_temp_dc = 930; power(); st(); power(); LT(0,0,1);
    ready(); cups(9); esp(); run(70); in.unit_at_home = 0; run(99); LT(0,0,0); st(); OUT(4,0,0,0,0); LT(0,0,1);
    /* 유닛 대기에서 끝난 잔은 세지 않음 */
    ready(); cups(9); in.unit_at_home = 0; esp(); OUT(3,0,0,2,0); in.tank_present = 0; st(); OUT(2,0,0,2,0); LT(1,0,0);
    in.tank_present = 1; esp(); run(97); OUT(3,0,0,2,0); st(); OUT(4,0,0,0,0); LT(0,0,0);
    /* 끄기 예약된 10번째 잔 */
    ready(); cups(9); esp(); power(); run(69); in.unit_at_press = 1; st(); in.flow_dml = 20; run(20);
    in.unit_at_home = 0; run(20); in.unit_at_home = 1; st(); OUT(0,0,0,0,0); LT(0,0,0); st(); power(); LT(0,0,1);
}
static void t_cancel(void)
{
    /* 추출 중 물통 빠짐: 압력 빼기, 원위치. 다시 끼워도 이어 하지 않음 */
    to_brew(); in.tank_present = 0; st(); OUT(3,0,0,0,0); LT(1,0,0); in.tank_present = 1; run(19); OUT(3,0,0,0,0);
    st(); OUT(3,0,0,2,0); in.tank_present = 0; st(); OUT(3,0,0,2,0); in.unit_at_home = 1; st(); OUT(2,0,0,0,0);
    /* 압착 도달과 같은 주기의 물통 빠짐, 목표 유량과 같은 주기 */
    to_press(); in.tank_present = 0; in.unit_at_press = 1; st(); OUT(3,0,0,0,0); run(20); OUT(3,0,0,2,0);
    /* 유닛 대기: 원위치 도달보다 취소가 앞섬, 예약이면 꺼짐 */
    homing_hot(); esp(); in.tank_present = 0; in.unit_at_home = 1; st(); OUT(2,0,0,0,0);
    homing_hot(); esp(); in.tank_present = 0; power(); OUT(0,0,0,0,0);
    /* 취소 뒤 끄기 예약 */
    to_brew(); in.tank_present = 0; power(); run(20); OUT(3,0,0,2,0); in.unit_at_home = 1; st(); OUT(0,0,0,0,0);
    /* 물이 적어지기만 하면 끝까지, 끊기면 취소 */
    to_brew(); in.tank_level_ml = 50; run(49); OUT(3,0,0,0,1); LT(1,0,0); st(); OUT(3,0,0,0,0); run(20); OUT(3,0,0,2,0);
    to_brew(); in.tank_level_ml = 50; in.flow_dml = 20; run(20); OUT(3,0,0,0,0);
    to_brew(); run(49); in.tank_present = 0; st(); OUT(3,0,0,0,0);
    /* 과열은 취소보다 앞섬 */
    to_brew(); in.tank_present = 0; in.boiler_temp_dc = 1100; st(); OUT(4,0,0,0,0);
    /* 온수 */
    ready(); hot(); in.tank_present = 0; st(); SV(2,0,0,0,0,0); in.tank_present = 1; run(5); SV(2,0,0,0,0,0);
    ready(); hot(); in.tray_present = 0; in.boiler_temp_dc = 870; st(); SV(1,0,1,0,0,0);
    ready(); hot(); in.tray_full = 1; in.tank_level_ml = 9; in.grounds_present = 0; run(49); SV(3,1,0,1,1,0);
    st(); SV(2,0,0,0,0,0);
    ready(); hot(); in.tray_full = 1; run(49); SV(3,1,0,1,1,0); st(); SV(4,0,0,0,0,0);
    ready(); hot(); run(49); in.tray_present = 0; st(); SV(2,0,0,0,0,0);
    ready(); hot(); in.tank_present = 0; power(); SV(0,0,0,0,0,0);
}
static void t_hold(void)
{
    int i;
    /* 분쇄: 돌린 주기만 70 */
    ready(); esp(); run(29); in.tray_present = 0; st(); OUT(3,0,0,0,0); LT(0,1,0); run(500); OUT(3,0,0,0,0);
    in.tray_present = in.tray_full = 1; st(); OUT(3,0,1,0,0); run(39); OUT(3,0,1,0,0); st(); OUT(3,0,0,1,0);
    /* 압착: 걸림 시간 새로 셈 */
    run(90); in.grounds_present = 0; run(200); OUT(3,0,0,0,0); in.grounds_present = 1; run(100); OUT(3,0,0,1,0);
    st(); OUT(4,0,0,0,0);
    /* 추출: 합계 유지, 멈춘 주기의 유량 포함, 그 뒤는 제외 */
    to_brew(); in.flow_dml = 20; run(10); in.grounds_present = 0; st(); OUT(3,0,0,0,0); run(30); OUT(3,0,0,0,0);
    in.grounds_present = 1; st(); OUT(3,0,0,0,1); run(8); OUT(3,0,0,0,1); st(); OUT(3,0,0,0,0);
    /* 유량 0은 새로 */
    to_brew(); run(40); in.tray_present = 0; run(100); in.tray_present = 1; st(); run(49); OUT(3,0,0,0,1); st(); OUT(4,0,0,0,0);
    /* 60초는 이어서: 켠 주기 300 + 300 */
    to_brew(); for (i = 1; i < 300; i++) { in.flow_dml = i % 2; st(); }
    in.flow_dml = 0; in.tray_present = 0; run(1000); in.tray_present = 1;
    for (i = 0; i < 300; i++) { in.flow_dml = i % 2; st(); } OUT(3,0,0,0,1); st(); OUT(4,0,0,0,0);
    /* 멈춘 동안 2초는 흐르고 원위치는 기다림 */
    to_release(); in.tray_present = 0; run(100); OUT(3,0,0,0,0); in.tray_present = 1; st(); OUT(3,0,0,2,0);
    /* 멈춘 동안 물통 빠짐, 예약 */
    ready(); esp(); in.tray_present = 0; st(); in.tank_present = 0; power(); OUT(3,0,0,0,0); in.tank_present = 1; run(200); OUT(3,0,0,0,0);
    in.tray_present = 1; st(); OUT(3,0,0,1,0); in.unit_at_press = 1; in.unit_at_home = 0; run(21); OUT(3,0,0,2,0);
    in.unit_at_home = 1; st(); OUT(0,0,0,0,0);
    /* 유닛 대기 중 멈춤, 커피가 아닌 원위치는 그대로 */
    homing_hot(); esp(); in.grounds_present = 0; run(200); OUT(3,0,0,0,0); in.grounds_present = 1; st(); OUT(3,0,0,2,0);
    homing_hot(); in.tray_present = in.grounds_present = 0; run(5); OUT(2,0,0,2,0);
    /* 이상에서 비우는 동안 */
    to_brew(); in.boiler_temp_dc = 1100; st(); in.tray_present = in.tank_present = 0; run(300); OUT(4,0,0,0,0);
    power(); OUT(4,0,0,0,0); in.tray_present = 1; st(); OUT(4,0,0,2,0); in.unit_at_home = 1; st(); OUT(0,0,0,0,0);
}
static void t_service3(void)
{
    /* 스팀은 어느 조건에도 계속, 식히기는 물 없이 기다렸다가 다시 흘림 */
    to_flow(); in.tank_present = in.tray_present = in.grounds_present = 0; run(5); SV(3,4,0,0,0,1);
    stm(); SV(1,5,0,0,0,0); LT(1,1,0); run(200); SV(1,5,0,0,0,0);
    in.tray_present = 1; st(); SV(1,5,0,0,0,0); in.tank_present = 1; st(); SV(1,5,0,1,1,0);
    run(49); SV(1,5,0,1,1,0); in.tray_full = 1; st(); SV(1,5,0,0,0,0); in.tray_full = 0; st(); SV(1,5,0,1,1,0);
    run(49); SV(1,5,0,1,1,0); st(); SV(1,5,0,0,0,0);     /* 유량 없음: 다시 흘리지 않음 */
    in.tank_present = 0; st(); in.tank_present = 1; run(5); SV(1,5,0,0,0,0);
    to_cool(); in.tank_level_ml = 99; st(); SV(1,5,0,0,0,0); stm(); SV(3,2,0,0,0,0);
    to_cool(); in.tray_present = 0; in.boiler_temp_dc = 950; st(); SV(2,0,0,0,0,0);
    reset(951); in.tank_present = 0; power(); SV(1,5,0,0,0,0); in.tank_present = 1; st(); SV(1,5,0,1,1,0);
}
/* 임의 입력으로 항상 지켜야 할 것 확인 */
static void t_random(void)
{
    long n; int pos = 0, motor = 0, mrun = 0, temp = 900;
    long seen[6] = {0}, full = 0; int cnt = 0, out = 0, ground = 0;
    srand(1); reset(900);
    for (n = 0; n < 3000000; n++) {
        int prev = o.machine_state, jam = (n / 5000) % 7 == 3;
        if (!jam) { if (o.unit_motor == 1 && pos < 30) pos++; if (o.unit_motor == 2 && pos > 0) pos--; }
        temp += o.heater_on ? rand() % 3 : -(rand() % 3);
        if (rand() % 20000 == 0) temp = 1100;
        if (o.pump_on && o.valve_hot_water && temp > 900) temp -= 2;
        if (temp < 200) temp = 200;
        in.boiler_temp_dc = temp; in.unit_at_home = pos == 0; in.unit_at_press = pos == 30;
        in.flow_dml = o.pump_on && (n / 7000) % 5 != 2 ? rand() % 5 : 0;
        in.btn_power = rand() % 1000 == 0; in.btn_espresso = rand() % 50 == 0;
        in.btn_hot_water = rand() % 300 == 0; in.btn_steam = rand() % 400 == 0;
        if (rand() % (in.tank_present ? 3000 : 30) == 0) in.tank_present ^= 1;
        if (rand() % (in.tray_present ? 3000 : 30) == 0) in.tray_present ^= 1;
        if (rand() % (in.grounds_present ? 3000 : 60) == 0) in.grounds_present ^= 1;
        if (rand() % 1000 == 0) in.tray_full = rand() % 4 == 0;
        if (rand() % 1000 == 0) in.tank_level_ml = rand() % 5 ? 100 + rand() % 1700 : rand() % 100;
        { int busy = o.machine_state == 3 && !o.service_state, pm = o.unit_motor;
        st();
        { int wl = !in.tank_present || in.tank_level_ml < 100, tb = !in.tray_present || in.tray_full;
          int on = o.machine_state != 0;
          CK(o.need_water == (on && wl) && o.need_tray == (on && tb));
          CK(!(o.service_state == 5 && o.pump_on && (wl || tb)));
          CK(!(o.service_state == 1 && (!in.tank_present || !in.tray_present)));
          CK(!(o.grinder_on || o.valve_brew) || (in.tank_present && in.tray_present && in.grounds_present));
          /* 잔 수를 바깥에서 따로 센다: 분쇄가 있었던 잔이 끝나거나 걸리면 1 */
          if (in.grounds_present) { if (out >= 50) cnt = 0; out = 0; } else out++;
          if (!busy && o.machine_state == 3 && !o.service_state) CK(!wl && !tb && in.grounds_present && cnt < 10);
          if (ground && o.machine_state != 3 && (o.machine_state != 4 ||
              (pm == 2 && in.unit_at_home) || (pm && mrun >= 100 && !o.unit_motor && !(pm == 1 ? in.unit_at_press : in.unit_at_home)))) {
              cnt += 1; ground = 0; }
          if (o.grinder_on) ground = 1;
          if (!ground || o.machine_state == 3) CK(o.need_grounds == (on && cnt >= 10));
          full += o.need_grounds; } }
        mrun = o.unit_motor && o.unit_motor == motor ? mrun + 1 : o.unit_motor != 0;
        CK(mrun <= 100);
        CK(!(motor && o.unit_motor && motor != o.unit_motor));
        motor = o.unit_motor;
        CK(o.pump_on == o.valve_brew + o.valve_hot_water);
        CK(o.valve_steam == (o.service_state == 4));
        CK(o.service_state == 0 || o.machine_state == (o.service_state == 5 ? 1 : 3));
        CK(o.service_state != 5 || (!o.heater_on && temp > 950));
        seen[o.service_state]++;
        CK(!o.valve_brew || (o.machine_state == 3 && in.unit_at_press));
        CK(!o.grinder_on || (o.machine_state == 3 && in.unit_at_home));
        CK(!(o.unit_motor == 1 && in.unit_at_press) && !(o.unit_motor == 2 && in.unit_at_home));
        CK(!o.heater_on || (temp < (o.service_state >= 2 ? 1300 : 930) && o.machine_state >= 1 && o.machine_state <= 3));
        CK(o.machine_state != 0 || !(o.heater_on | o.grinder_on | o.unit_motor | o.pump_on));
        CK(!(o.machine_state == 3 && prev != 3 && prev != 2 && o.service_state != 2));
        if (fails > 10) return;
    }
    for (n = 0; n < 6; n++) CK(seen[n] > 1000);
    CK(full > 1000);
}
int main(void)
{
    t_preheat(); t_homing(); t_espresso_while_homing(); t_cup(); t_heater_fault(); t_water(); t_overheat(); t_jam();
    t_hot_water(); t_steam(); t_cool();
    t_lights(); t_grounds(); t_cancel(); t_hold(); t_service3(); t_random();
    printf("%d checks, %d fails\n", checks, fails);
    return fails != 0;
}

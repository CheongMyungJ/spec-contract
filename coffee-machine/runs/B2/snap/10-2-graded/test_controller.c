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
/* RN: 상태, service, rinse_active, 유닛 모터, 추출 물, 온수 물 */
#define RN(st,sv,r,m,b,w) CK(o.machine_state==(st) && o.service_state==(sv) && o.rinse_active==(r) && \
    o.unit_motor==(m) && o.valve_brew==(b) && o.valve_hot_water==(w) && o.pump_on==((b)||(w)) && \
    !o.valve_steam && !o.grinder_on && !o.drink_type)
/* 물이 막 흐르기 시작한 헹굼을 끝낸다. st는 끝난 뒤의 상태 */
static void rinse(int st_after)
{
    RN(3,0,1,0,1,0); in.flow_dml = 20; run(14); RN(3,0,1,0,1,0); st();
    RN(st_after,0,0,0,0,0); in.flow_dml = 0;
}
static void ackb(void) { in.btn_ack = 1; st(); in.btn_ack = 0; }
/* FC: 고장 정지(1~3번). 켜진 채 모두 멈춤 */
#define FC(n) do { OUT(1,0,0,0,0); CK(o.fault_code==(n) && !o.valve_hot_water && !o.valve_steam && \
    !o.service_state && !o.drink_type && !o.rinse_active); } while (0)
/* stuck: 방향 d로 못 가는 유닛의 모터 출력을 걸림 직전(260주기)까지 확인. done = 이미 돌린 주기 수 */
static void stuck(int d, int done)
{
    int i;
    for (i = done; i < 260; i++) { int k = i % 90; st(); CK(o.unit_motor == (k < 80 ? d : 3 - d) && o.fault_code == 0); }
}
#define JAM(s) CK(o.machine_state==(s) && o.fault_code==4 && !o.unit_motor && !o.grinder_on && !o.valve_brew && !o.drink_type && !o.rinse_active)
static void ready(void) { reset(930); power(); st(); OUT(2,0,0,0,0); }
static void to_press(void) { ready(); esp(); run(69); OUT(3,0,1,0,0); st(); OUT(3,0,0,1,0); in.unit_at_home = 0; }
static void to_brew(void) { to_press(); run(5); in.unit_at_press = 1; st(); OUT(3,0,0,0,1); }
static void to_release(void) { to_brew(); in.flow_dml = 20; run(19); OUT(3,0,0,0,1); st(); OUT(3,0,0,0,0); in.flow_dml = 0; }
static void to_home(void) { to_release(); run(19); OUT(3,0,0,0,0); st(); OUT(3,0,0,2,0); in.unit_at_press = 0; }

static void cold(void);
#define LT(w,t,g) CK(o.need_water==(w) && o.need_tray==(t) && o.need_grounds==(g))
static void t_preheat(void)
{
    ctrl_in_t z = {0};
    in = z; tanks_ok(); in.btn_power = 1; in.boiler_temp_dc = 200; in.unit_at_home = 1;
    ctrl_init(); run(3); OUT(0,0,0,0,0);          /* 처음부터 눌린 버튼 */
    in.btn_power = 0; st();
    in.btn_power = 1; st(); OUT(1,1,0,0,0); run(5); OUT(1,1,0,0,0); in.btn_power = 0;
    in.boiler_temp_dc = 929; st(); OUT(1,1,0,0,0);
    in.btn_espresso = 1; in.boiler_temp_dc = 930; st(); rinse(2);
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
    stuck(2, 1); st(); JAM(2);
    in.unit_at_home = 1; run(20); JAM(2);          /* 저절로 풀리지 않음 */
    power(); OUT(0,0,0,0,0); CK(!o.fault_code); ackb(); st(); power(); JAM(1); ackb(); CK(!o.fault_code); power();
    in.unit_at_home = 0; st(); power(); stuck(2, 1);
    in.unit_at_home = 1; st(); OUT(1,1,0,0,0); CK(!o.fault_code);   /* 한도 주기에 도달 */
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
    homing_hot(); run(50); esp(); OUT(3,0,0,2,0); stuck(2, 53); st(); JAM(2);
    /* 과열이면 비울 것 없이 멈춤 */
    homing_hot(); esp(); in.boiler_temp_dc = 1451; st(); FC(2); run(5); FC(2);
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
    run(20); OUT(3,0,0,2,0); in.unit_at_home = 1; st(); rinse(0);
    power(); OUT(1,0,0,0,0); st(); OUT(2,0,0,0,0);
    to_home(); in.unit_at_home = 1; power(); rinse(0);
    ready(); in.btn_espresso = 1; power(); OUT(0,0,0,0,0);
    /* 펌프를 처음 켠 주기의 유량은 더하지 않음 */
    to_press(); in.unit_at_press = 1; in.flow_dml = 20; st(); run(19); OUT(3,0,0,0,1); st(); OUT(3,0,0,0,0);
}
static void t_heater_fault(void)
{
    reset(200); power(); run(2999); OUT(1,1,0,0,0); st(); FC(1);
    ackb(); OUT(1,1,0,0,0); CK(!o.fault_code); run(2999); OUT(1,1,0,0,0); st(); FC(1);
    power(); OUT(0,0,0,0,0); CK(!o.fault_code);
    ready(); in.boiler_temp_dc = 900; st(); run(2999); OUT(2,1,0,0,0);
    st(); FC(1);
    ready(); in.boiler_temp_dc = 900; run(2000); in.boiler_temp_dc = 870; st(); run(2999); OUT(1,1,0,0,0); st(); FC(1);
    /* 켜기 헹굼을 기다리는 동안도 셈 */
    cold(); in.tray_full = 1; in.boiler_temp_dc = 930; st(); in.boiler_temp_dc = 900; run(3000); RN(1,0,0,0,0,0); CK(o.heater_on); st(); FC(1);
}
static void t_water(void)
{
    int i;
    to_brew(); run(29); OUT(3,0,0,0,1); st(); FC(3); ackb(); OUT(2,0,0,0,0); CK(!o.fault_code);
    run(18); OUT(2,0,0,0,0); st(); OUT(2,0,0,2,0);           /* 판정부터 20주기 뒤 */
    to_brew(); run(29); in.flow_dml = 1; st(); in.flow_dml = 0; run(29); OUT(3,0,0,0,1); st(); FC(3);
    /* 조금이라도 흐르면 시간 한도 없음 */
    to_brew(); for (i = 1; i < 29 * 390; i++) { in.flow_dml = i % 29 == 0; st(); }
    OUT(3,0,0,0,1); CK(!o.fault_code);
    /* 판정 주기에 목표 도달 */
    to_brew(); in.flow_dml = 20; run(19); in.flow_dml = 0; run(29); OUT(3,0,0,0,1); in.flow_dml = 20; st(); OUT(3,0,0,0,0); CK(!o.fault_code);
    /* 멈춤은 앞서지 않음 */
    to_brew(); run(29); in.tray_present = 0; st(); FC(3); LT(0,1,0);
}
static void t_overheat(void)
{
    ready(); in.boiler_temp_dc = 1450; st(); OUT(2,0,0,0,0); CK(!o.fault_code);
    in.boiler_temp_dc = 1451; power(); FC(2);
    in.boiler_temp_dc = 930; run(5); FC(2); power(); OUT(0,0,0,0,0); CK(!o.fault_code);
    ready(); in.boiler_temp_dc = 1600; st(); FC(2);
    ready(); in.boiler_temp_dc = 1601; st(); FC(1);
    ready(); in.boiler_temp_dc = 0; st(); FC(1);
    ready(); in.boiler_temp_dc = 1; st(); OUT(1,1,0,0,0);
    /* 끄기 예약이 있는 커피의 고장은 바로 꺼짐 */
    ready(); esp(); power(); in.boiler_temp_dc = 1451; st(); OUT(0,0,0,0,0); CK(!o.fault_code);
}
static void t_jam(void)
{
    to_press(); stuck(1, 1); st(); JAM(2); run(30); JAM(2);
    to_press(); stuck(1, 1); in.boiler_temp_dc = 1451; st(); FC(2);   /* 둘 다 기억 */
    in.boiler_temp_dc = 930; ackb(); JAM(2); st(); ackb(); OUT(2,0,0,2,0); CK(!o.fault_code);
    to_press(); stuck(1, 1); in.unit_at_press = 1; st(); OUT(3,0,0,0,1);
    to_press(); run(83); CK(o.unit_motor == 2); in.unit_at_press = 1; st(); OUT(3,0,0,0,1); /* 되빼는 중 도착 */
    /* 반대쪽 끝에 닿으면 나머지는 기다림 */
    to_press(); run(82); CK(o.unit_motor == 2); in.unit_at_home = 1; st(); CK(o.unit_motor == 0); in.unit_at_home = 0;
    run(6); CK(o.unit_motor == 0); st(); CK(o.unit_motor == 1);
    to_home(); stuck(2, 1); st(); JAM(2); ackb(); OUT(2,0,0,2,0);
    to_home(); in.boiler_temp_dc = 879; stuck(2, 1); st(); JAM(1); CK(o.heater_on);
    to_home(); power(); stuck(2, 2); st(); OUT(0,0,0,0,0); CK(!o.fault_code);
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
    ready(); in.flow_dml = 20; hot(); SV(3,1,0,1,1,0);   /* 켠 주기의 유량은 제외 */
    run(99); SV(3,1,0,1,1,0); st(); SV(2,0,0,0,0,0);
    hot(); run(50); esp(); stm(); SV(3,1,0,1,1,0);       /* 다른 버튼 무시 */
    hot(); SV(2,0,0,0,0,0); run(5); SV(2,0,0,0,0,0);
    hot(); run(99); SV(3,1,0,1,1,0); st(); SV(2,0,0,0,0,0); /* 합계 새로 시작 */
    hot(); in.boiler_temp_dc = 879; st(); SV(3,1,1,1,1,0); hot(); SV(1,0,1,0,0,0);
    ready(); hot(); in.flow_dml = 20; power(); SV(0,0,0,0,0,0); run(5); SV(0,0,0,0,0,0);
    /* 물 안 나옴 */
    ready(); hot(); run(29); SV(3,1,0,1,1,0); st(); FC(3); run(50); FC(3);
    power(); SV(0,0,0,0,0,0); CK(o.fault_code == 3); ackb(); CK(!o.fault_code);
    ready(); hot(); in.flow_dml = 1; run(1999); SV(3,1,0,1,1,0); st(); SV(2,0,0,0,0,0);
    ready(); hot(); in.boiler_temp_dc = 1450; in.flow_dml = 1; st(); SV(3,1,0,1,1,0); in.boiler_temp_dc = 1451; st(); FC(2);
    /* 유닛은 온수와 동시에 돌아감, 걸림 */
    ready(); in.unit_at_home = 0; in.flow_dml = 2; hot(); SV(3,1,0,1,1,0); CK(o.unit_motor == 2);
    stuck(2, 1); st(); SV(3,1,0,1,1,0); JAM(3); /* 온수는 계속 */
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
    to_flow(); in.boiler_temp_dc = 1450; st(); SV(3,4,0,0,0,1); in.boiler_temp_dc = 1451; st(); FC(2);
    to_heat(); run(2998); SV(3,2,1,0,0,0); st(); FC(1);
    ready(); in.boiler_temp_dc = 900; run(2000); stm(); run(2999); SV(3,2,1,0,0,0); st(); FC(1);
    to_flow(); in.unit_at_home = 0; st(); SV(3,4,0,0,0,1); CK(o.unit_motor == 2);
    stuck(2, 1); st(); SV(3,4,0,0,0,1); JAM(3);
}
static void t_cool(void)
{
    to_cool(); in.flow_dml = 5; esp(); hot(); SV(1,5,0,1,1,0);
    run(5000); SV(1,5,0,1,1,0);                          /* 시간·양 한도 없음 */
    in.boiler_temp_dc = 951; st(); SV(1,5,0,1,1,0);
    in.boiler_temp_dc = 950; st(); SV(2,0,0,0,0,0); run(20); SV(2,0,0,0,0,0);
    to_cool(); in.boiler_temp_dc = 879; st(); SV(1,0,1,0,0,0);
    in.boiler_temp_dc = 929; run(3); SV(1,0,1,0,0,0); in.boiler_temp_dc = 930; st(); SV(2,0,0,0,0,0);
    /* 물이 안 나오면 급수 이상, 해제하면 다시 식힘 */
    to_cool(); run(28); SV(1,5,0,1,1,0); in.flow_dml = 1; st(); in.flow_dml = 0; run(29); SV(1,5,0,1,1,0);
    st(); FC(3); ackb(); SV(1,5,0,1,1,0); run(29); SV(1,5,0,1,1,0); st(); FC(3);
    to_cool(); in.boiler_temp_dc = 950; stm(); SV(3,2,1,0,0,0);
    to_cool(); in.boiler_temp_dc = 1451; st(); FC(2);
    /* 껐다 켜도 식힘 */
    to_cool(); power(); SV(0,0,0,0,0,0); st(); power(); SV(1,5,0,1,1,0); st(); SV(1,5,0,1,1,0);
    reset(951); power(); SV(1,5,0,1,1,0);
    reset(950); power(); SV(1,0,0,0,0,0); st(); SV(2,0,0,0,0,0);
    ready(); in.boiler_temp_dc = 960; run(3); SV(2,0,0,0,0,0); /* 평소의 넘침은 제외 */
}
/* ---- 요청 3 ---- */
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
    ready(); in.boiler_temp_dc = 1451; in.tray_full = 1; st(); FC(2); LT(0,1,0);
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
    ready(); cups(10); power(); LT(0,0,1); rinse(0); LT(0,0,0); st(); power(); LT(0,0,1);
    in.grounds_present = 0; run(20); power(); run(20); power(); run(8); LT(0,0,1);
    in.grounds_present = 1; st(); LT(0,0,0);
    ready(); cups(10); power(); rinse(0); in.grounds_present = 0; run(50); in.grounds_present = 1; st(); power(); LT(0,0,0);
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
    ready(); cups(9); esp(); LT(0,0,0); in.boiler_temp_dc = 1451; st(); FC(2); LT(0,0,1); in.boiler_temp_dc = 930; ackb(); LT(0,0,1); power(); st(); power(); LT(0,0,1);
    ready(); cups(9); esp(); run(70); in.unit_at_home = 0; run(259); LT(0,0,0); st(); JAM(2); LT(0,0,1);
    /* 유닛 대기에서 끝난 잔은 세지 않음 */
    ready(); cups(9); in.unit_at_home = 0; esp(); OUT(3,0,0,2,0); in.tank_present = 0; st(); OUT(2,0,0,2,0); LT(1,0,0);
    in.tank_present = 1; esp(); OUT(3,0,0,2,0); stuck(2, 3); st(); JAM(2); LT(0,0,0);
    /* 끄기 예약된 10번째 잔 */
    ready(); cups(9); esp(); power(); run(69); in.unit_at_press = 1; st(); in.flow_dml = 20; run(20);
    in.unit_at_home = 0; run(20); in.unit_at_home = 1; st(); in.flow_dml = 0; LT(0,0,1); rinse(0); LT(0,0,0); st(); power(); LT(0,0,1);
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
    to_brew(); in.tank_present = 0; power(); run(20); OUT(3,0,0,2,0); in.unit_at_home = 1; st(); RN(3,0,0,0,0,0);
    in.tank_present = 1; st(); rinse(0);
    /* 물이 적어지기만 하면 끝까지, 끊기면 급수 이상 */
    to_brew(); in.tank_level_ml = 50; run(29); OUT(3,0,0,0,1); LT(1,0,0); st(); FC(3); LT(1,0,0);
    to_brew(); in.tank_level_ml = 50; in.flow_dml = 20; run(20); OUT(3,0,0,0,0);
    to_brew(); run(29); in.tank_present = 0; st(); OUT(3,0,0,0,0); CK(!o.fault_code);
    /* 과열은 취소보다 앞섬 */
    to_brew(); in.tank_present = 0; in.boiler_temp_dc = 1451; st(); FC(2);
    /* 온수 */
    ready(); hot(); in.tank_present = 0; st(); SV(2,0,0,0,0,0); in.tank_present = 1; run(5); SV(2,0,0,0,0,0);
    ready(); hot(); in.tray_present = 0; in.boiler_temp_dc = 870; st(); SV(1,0,1,0,0,0);
    ready(); hot(); in.tray_full = 1; in.tank_level_ml = 9; in.grounds_present = 0; run(29); SV(3,1,0,1,1,0);
    st(); FC(3);
    ready(); hot(); in.tray_full = 1; run(29); SV(3,1,0,1,1,0); st(); FC(3);
    ready(); hot(); run(29); in.tray_present = 0; st(); SV(2,0,0,0,0,0);
    ready(); hot(); in.tank_present = 0; power(); SV(0,0,0,0,0,0);
}
static void t_hold(void)
{
    /* 분쇄: 돌린 주기만 70 */
    ready(); esp(); run(29); in.unit_at_home = 0; in.tray_present = 0; st(); OUT(3,0,0,0,0); LT(0,1,0); run(500); OUT(3,0,0,0,0);
    in.tray_present = in.tray_full = 1; st(); OUT(3,0,1,0,0); run(39); OUT(3,0,1,0,0); st(); OUT(3,0,0,1,0);
    /* 압착: 걸림 시간 새로 셈 */
    run(200); in.grounds_present = 0; run(200); OUT(3,0,0,0,0); in.grounds_present = 1; stuck(1, 0);
    st(); JAM(2);
    /* 추출: 합계 유지, 멈춘 주기의 유량 포함, 그 뒤는 제외 */
    to_brew(); in.flow_dml = 20; run(10); in.grounds_present = 0; st(); OUT(3,0,0,0,0); run(30); OUT(3,0,0,0,0);
    in.grounds_present = 1; st(); OUT(3,0,0,0,1); run(8); OUT(3,0,0,0,1); st(); OUT(3,0,0,0,0);
    /* 유량 0은 새로 */
    to_brew(); run(20); in.tray_present = 0; run(100); in.tray_present = 1; st(); run(29); OUT(3,0,0,0,1); st(); FC(3);
    /* 멈춘 동안 2초는 흐르고 원위치는 기다림 */
    to_release(); in.tray_present = 0; run(100); OUT(3,0,0,0,0); in.tray_present = 1; st(); OUT(3,0,0,2,0);
    /* 멈춘 동안 물통 빠짐, 예약 */
    ready(); esp(); in.tray_present = 0; st(); in.tank_present = 0; power(); OUT(3,0,0,0,0); in.tank_present = 1; run(200); OUT(3,0,0,0,0);
    in.tray_present = 1; st(); OUT(3,0,0,1,0); in.unit_at_press = 1; in.unit_at_home = 0; run(21); OUT(3,0,0,2,0);
    in.unit_at_home = 1; st(); OUT(0,0,0,0,0);
    /* 유닛 대기 중 멈춤, 커피가 아닌 원위치는 그대로 */
    homing_hot(); esp(); in.grounds_present = 0; run(200); OUT(3,0,0,0,0); in.grounds_present = 1; st(); OUT(3,0,0,2,0);
    homing_hot(); in.tray_present = in.grounds_present = 0; run(5); OUT(2,0,0,2,0);
}
static void t_service3(void)
{
    /* 스팀은 어느 조건에도 계속, 식히기는 물 없이 기다렸다가 다시 흘림 */
    to_flow(); in.tank_present = in.tray_present = in.grounds_present = 0; run(5); SV(3,4,0,0,0,1);
    stm(); SV(1,5,0,0,0,0); LT(1,1,0); run(200); SV(1,5,0,0,0,0);
    in.tray_present = 1; st(); SV(1,5,0,0,0,0); in.tank_present = 1; st(); SV(1,5,0,1,1,0);
    run(29); SV(1,5,0,1,1,0); in.tray_full = 1; st(); SV(1,5,0,0,0,0); CK(!o.fault_code); in.tray_full = 0; st(); SV(1,5,0,1,1,0);
    run(29); SV(1,5,0,1,1,0); st(); FC(3);
    to_cool(); in.tank_level_ml = 99; st(); SV(1,5,0,0,0,0); stm(); SV(3,2,0,0,0,0);
    to_cool(); in.tray_present = 0; in.boiler_temp_dc = 950; st(); SV(2,0,0,0,0,0);
    reset(951); in.tank_present = 0; power(); SV(1,5,0,0,0,0); in.tank_present = 1; st(); SV(1,5,0,1,1,0);
}
/* ---- 요청 4 ---- */
/* DR: 상태, 음료, 그라인더, 유닛 모터, 추출 밸브, 온수 밸브. 펌프는 두 밸브의 합 */
#define DR(st,d,g,m,b,w) CK(o.machine_state==(st) && o.drink_type==(d) && o.grinder_on==(g) && \
    o.unit_motor==(m) && o.valve_brew==(b) && o.valve_hot_water==(w) && \
    o.pump_on==(b)+(w) && !o.service_state && !o.valve_steam)
static void ame(void) { in.btn_americano = 1; st(); in.btn_americano = 0; }
/* 분쇄가 시작된 주기부터 원위치 단계의 첫 주기까지. grind = 분쇄 주기 수, vol = 추출 주기 수(2mL씩) */
static void to_step5(int d, int grind, int vol)
{
    int w = d == 2;
    DR(3,d,1,0,0,0); run(grind - 1); DR(3,d,1,0,0,0); st(); DR(3,d,0,1,0,0);
    in.unit_at_home = 0; in.unit_at_press = 1; st(); DR(3,d,0,0,1,0);
    in.flow_dml = 20; run(vol - 1); DR(3,d,0,0,1,0); st(); DR(3,d,0,0,0,0); in.flow_dml = 0;
    run(19); DR(3,d,0,0,0,0); st(); DR(3,d,0,2,0,w); in.unit_at_press = 0;
}
static void ame5(void) { ready(); ame(); to_step5(2, 70, 20); }
static void home(void) { in.unit_at_home = 1; st(); }

static void t_strength(void)
{
    static const int ticks[5] = {70, 50, 70, 90, 70};
    int k;
    for (k = 0; k < 5; k++) {
        ready(); in.strength = k; esp(); to_step5(1, ticks[k], 20); home(); DR(2,0,0,0,0,0);
        ready(); in.strength = k; ame(); to_step5(2, ticks[k], 20);
        ready(); in.strength = k; in.two_cup_sw = 1; esp(); to_step5(1, 100, 40); home(); DR(2,0,0,0,0,0);
    }
    /* 분쇄가 시작된 뒤의 다이얼과 스위치는 무시, 멈췄다 이어도 같음 */
    ready(); in.strength = 1; esp(); in.strength = 3; in.two_cup_sw = 1; run(20); in.tray_present = 0; run(9);
    in.tray_present = 1; run(29); DR(3,1,1,0,0,0); st(); DR(3,1,0,1,0,0);
    /* 유닛 대기 중 돌린 다이얼은 반영, 스위치는 누른 때 */
    homing_hot(); in.strength = 1; esp(); in.strength = 3; in.two_cup_sw = 1; in.unit_at_home = 1; st(); to_step5(1, 90, 20);
    /* 통이 빠진 채 원위치에 오면 그라인더가 실제로 도는 주기의 값 */
    homing_hot(); in.strength = 1; ame(); in.tray_present = 0; in.unit_at_home = 1; run(5); DR(3,2,0,0,0,0);
    in.tray_present = 1; in.strength = 3; st(); to_step5(2, 90, 20);
}
static void t_americano(void)
{
    /* 유닛이 먼저, 원위치 뒤에는 다시 움직이지 않음 */
    ame5(); in.flow_dml = 20; run(10); home(); DR(3,2,0,0,0,1); in.unit_at_home = 0; st(); DR(3,2,0,0,0,1); in.unit_at_home = 1;
    hot(); ame(); esp(); stm(); DR(3,2,0,0,0,1); run(43); DR(3,2,0,0,0,1); st(); DR(2,0,0,0,0,0);
    /* 온수가 먼저 */
    ame5(); in.flow_dml = 20; run(59); DR(3,2,0,2,0,1); st(); DR(3,2,0,2,0,0); in.tank_present = 0; st(); DR(3,2,0,2,0,0);
    home(); DR(2,0,0,0,0,0);
    /* 2잔, 이미 원위치인 채로 5단계 */
    ready(); in.two_cup_sw = 1; ame(); in.two_cup_sw = 0; to_step5(2, 100, 40); in.flow_dml = 20; home();
    run(118); DR(3,2,0,0,0,1); st(); DR(2,0,0,0,0,0);
    /* 끄기 예약은 온수까지 */
    ame5(); power(); home(); DR(3,2,0,0,0,1); in.flow_dml = 20; run(59); DR(3,2,0,0,0,1); st(); in.flow_dml = 0; rinse(0);
    /* 순서: 에스프레소 > 아메리카노 > 온수 > 스팀 */
    ready(); in.btn_espresso = 1; ame(); DR(3,1,1,0,0,0);
    ready(); in.btn_hot_water = in.btn_steam = 1; ame(); DR(3,2,1,0,0,0);
    ready(); in.grounds_present = 0; in.btn_hot_water = 1; ame(); SV(3,1,0,1,1,0);
    /* 누른 채 준비, 처음부터 눌림 */
    reset(930); in.btn_americano = 1; power(); run(5); DR(2,0,0,0,0,0);
}
static void t_americano_water(void)
{
    ready(); in.tank_level_ml = 160; ame(); DR(3,2,1,0,0,0); LT(0,0,0);
    ready(); in.tank_level_ml = 159; ame(); DR(2,0,0,0,0,0); LT(1,0,0);
    in.tank_level_ml = 1000; run(49); LT(1,0,0); st(); LT(0,0,0);
    in.tank_level_ml = 159; ame(); run(30); ame(); run(49); LT(1,0,0); st(); LT(0,0,0);   /* 새로 셈 */
    ame(); esp(); DR(3,1,1,0,0,0); LT(1,0,0); run(48); LT(1,0,0); st(); LT(0,0,0);        /* 다른 동작 중에도 */
    ready(); in.tank_level_ml = 319; in.two_cup_sw = 1; ame(); DR(2,0,0,0,0,0); LT(1,0,0);
    in.tank_level_ml = 320; st(); ame(); DR(3,2,1,0,0,0); LT(1,0,0);
    ready(); in.tank_level_ml = 100; in.two_cup_sw = 1; esp(); DR(3,1,1,0,0,0);
    ready(); in.tank_level_ml = 150; ame(); power(); LT(0,0,0); st(); power(); LT(0,0,0); /* 꺼지면 지움 */
    ready(); in.tank_level_ml = 150; in.btn_espresso = 1; ame(); LT(0,0,0);               /* 판단하지 않음 */
    ready(); in.tank_level_ml = 150; in.btn_hot_water = 1; ame(); SV(3,1,0,1,1,0); LT(1,0,0);
    ready(); in.tray_full = 1; ame(); DR(2,0,0,0,0,0); LT(0,1,0);
    ready(); in.tray_full = 1; in.tank_present = 0; ame(); in.tank_present = 1; st(); LT(1,1,0);
    ready(); in.tank_level_ml = 50; ame(); run(60); LT(1,0,0); in.tank_level_ml = 100; st(); LT(0,0,0);
    /* 물 안 나옴. 한도 시간은 없음 */
    ame5(); run(29); DR(3,2,0,2,0,1); st(); FC(3); ackb(); DR(2,0,0,2,0,0); home(); DR(2,0,0,0,0,0);
    ame5(); home(); run(28); DR(3,2,0,0,0,1); st(); FC(3); in.unit_at_home = 0; st(); FC(3); power(); DR(0,0,0,0,0,0); /* 꺼지면 안 돌림 */
    ame5(); in.unit_at_home = 1; in.flow_dml = 1; run(1199); DR(3,2,0,0,0,1); st(); DR(2,0,0,0,0,0);
    ame5(); in.tank_level_ml = 50; run(29); DR(3,2,0,2,0,1); in.tank_present = 0; st(); DR(3,2,0,2,0,0); CK(!o.fault_code);
    /* 온수 중 유닛 되빼기와 걸림: 온수도 멈춤 */
    ame5(); in.flow_dml = 1; stuck(2, 1); CK(o.valve_hot_water); st(); JAM(2); CK(!o.pump_on);
}
static void t_americano_tanks(void)
{
    /* 멈췄다가 남은 양부터 */
    ame5(); in.flow_dml = 20; run(10); in.grounds_present = 0; st(); DR(3,2,0,0,0,0); run(30); DR(3,2,0,0,0,0);
    in.grounds_present = 1; st(); DR(3,2,0,2,0,1); home(); run(47); DR(3,2,0,0,0,1);
    in.tray_present = 0; st(); DR(2,0,0,0,0,0);    /* 멈춘 주기의 유량으로 60번째 */
    /* 취소: 압력 빼기, 원위치 중, 원위치 뒤, 목표 도달과 같은 주기 */
    ready(); ame(); run(70); in.unit_at_home = 0; in.unit_at_press = 1; st(); in.flow_dml = 20; run(25); in.flow_dml = 0;
    in.tank_present = 0; st(); in.tank_present = 1; run(13); DR(3,2,0,0,0,0); st(); DR(3,2,0,2,0,0); home(); DR(2,0,0,0,0,0);
    ame5(); in.tank_present = 0; st(); DR(3,2,0,2,0,0); in.tank_present = 1; run(60); DR(3,2,0,2,0,0); home(); DR(2,0,0,0,0,0);
    ame5(); home(); in.tank_present = 0; st(); DR(2,0,0,0,0,0);
    ame5(); in.flow_dml = 20; run(59); in.tank_present = 0; st(); DR(3,2,0,2,0,0); home(); DR(2,0,0,0,0,0);
    ame5(); in.boiler_temp_dc = 1451; st(); FC(2); in.boiler_temp_dc = 930; ackb(); DR(2,0,0,2,0,0); home(); DR(2,0,0,0,0,0);
}
static void finish(int d, int servings)     /* 5단계의 나머지 */
{
    home(); if (d == 2) { in.flow_dml = 20; run(60 * servings); in.flow_dml = 0; }
    DR(2,0,0,0,0,0);
}
static void t_cups4(void)
{
    ready(); cups(9); in.two_cup_sw = 1; in.strength = 1; ame(); to_step5(2, 100, 40); LT(0,0,0);
    st(); home(); LT(0,0,1); DR(3,2,0,0,0,1); in.flow_dml = 20; run(119); DR(3,2,0,0,0,1); st(); DR(2,0,0,0,0,0);
    ame(); DR(2,0,0,0,0,0); esp(); DR(2,0,0,0,0,0);
    /* 9 = 7 + 2, 한 번만 셈 */
    ready(); cups(7); in.two_cup_sw = 1; ame(); to_step5(2, 100, 40); finish(2, 2); LT(0,0,0); in.two_cup_sw = 0; cup(); LT(0,0,1);
    /* 취소, 이상, 걸림도 2 */
    ready(); cups(8); in.two_cup_sw = 1; esp(); in.tank_present = 0; st(); in.tank_present = 1; in.two_cup_sw = 0;
    in.unit_at_press = 1; run(20); LT(0,0,0); st(); DR(2,0,0,0,0,0); LT(0,0,1);
    ready(); cups(8); in.two_cup_sw = 1; esp(); LT(0,0,0); in.boiler_temp_dc = 1451; st(); LT(0,0,1);
    ready(); cups(8); in.two_cup_sw = 1; esp(); run(100); in.unit_at_home = 0; run(259); LT(0,0,0); st(); LT(0,0,1);
    /* 원위치 도달과 과열이 같은 주기 */
    ready(); cups(9); esp(); to_step5(1, 70, 20); in.boiler_temp_dc = 1451; home(); FC(2); LT(0,0,1);
    in.unit_at_home = 0; in.boiler_temp_dc = 930; in.grounds_present = 0; ackb(); DR(2,0,0,2,0,0); /* 떨어질 것 없음 */
}
/* 압착하러 가다 과열된 뒤 해제해 준비까지. 잔 수 1 */
static void residue(void)
{
    ready(); esp(); run(70); in.unit_at_home = 0; st(); in.boiler_temp_dc = 1451; st(); FC(2); in.boiler_temp_dc = 930; ackb(); DR(2,0,0,2,0,0);
    home(); DR(2,0,0,0,0,0);
}
static void purge5(int d)   /* 비우기의 압착부터 원위치 단계까지 */
{
    DR(3,d,0,1,0,0); in.unit_at_home = 0; run(5); in.unit_at_press = 1; st(); DR(3,d,0,0,0,0);
    run(19); DR(3,d,0,0,0,0); st(); DR(3,d,0,2,0,0); in.unit_at_press = 0; st(); DR(3,d,0,2,0,0);
}
static void t_residue(void)
{
    residue(); ame(); purge5(2); in.strength = 1; home(); to_step5(2, 50, 20); finish(2, 1);
    cups(7); LT(0,0,0); cup(); LT(0,0,1);           /* 걸린 1 + 1 + 8 */
    residue(); esp(); purge5(1); home(); to_step5(1, 70, 20); finish(1, 1);
    esp(); DR(3,1,1,0,0,0);                         /* 한 번만 비움 */
    /* 유닛 대기 뒤에 비움 */
    residue(); in.unit_at_home = 0; esp(); DR(3,1,0,2,0,0); in.unit_at_home = 1; st(); purge5(1); home(); DR(3,1,1,0,0,0);
    /* 비우는 중 물통: 끝까지 비우고 끝, 세지 않음. 원위치 도달과 같은 주기도 취소 */
    residue(); cups(0); esp(); purge5(1); in.tank_present = 0; home(); DR(2,0,0,0,0,0); in.tank_present = 1; st(); cups(8); LT(0,0,0); cup(); LT(0,0,1);
    residue(); ame(); in.tank_present = 0; st(); in.tank_present = 1; purge5(2); home(); DR(2,0,0,0,0,0); esp(); DR(3,1,1,0,0,0);
    /* 멈춤 */
    residue(); esp(); in.grounds_present = 0; run(200); DR(3,1,0,0,0,0); in.grounds_present = 1; st(); purge5(1);
    /* 비우다 고장: 세지 않음. 압착 전이면 가루 그대로, 뒤면 떨어질 찌꺼기 */
    residue(); esp(); in.boiler_temp_dc = 1451; st(); FC(2); in.boiler_temp_dc = 930; ackb(); esp(); purge5(1); home(); DR(3,1,1,0,0,0);
    residue(); esp(); purge5(1); in.boiler_temp_dc = 1451; st(); FC(2); in.boiler_temp_dc = 930; in.tray_present = 0; ackb(); DR(2,0,0,0,0,0);
    in.tray_present = 1; st(); DR(2,0,0,2,0,0); home(); cups(8); LT(0,0,0); cup(); LT(0,0,1);
    /* 비우다 걸리면 원위치로 돌아올 때 떨어짐, 세지 않음 */
    residue(); esp(); in.unit_at_home = 0; stuck(1, 1); st(); JAM(2); ackb(); home();
    esp(); DR(3,1,1,0,0,0); to_step5(1, 70, 20); finish(1, 1); cups(7); LT(0,0,0); cup(); LT(0,0,1);
    /* 원위치 방향 걸림은 남은 가루가 아님, init은 지움. 꺼도 유지 */
    to_home(); run(260); JAM(2); ackb(); home(); esp(); DR(3,1,1,0,0,0);
    residue(); power(); st(); power(); st(); esp(); DR(3,1,0,1,0,0);
    residue(); ready(); esp(); DR(3,1,1,0,0,0);
}
/* ---- 요청 5 ---- */
static void cold(void) { reset(599); power(); RN(1,0,0,0,0,0); in.boiler_temp_dc = 930; }
/* 한 잔 뽑은 뒤의 준비 상태 */
static void brewed(void) { ready(); cup(); }
static void t_start_rinse(void)
{
    cold(); esp(); rinse(2); esp(); OUT(3,0,1,0,0);
    reset(600); power(); in.boiler_temp_dc = 930; st(); RN(2,0,0,0,0,0);
    /* 흘리기 시작한 주기의 유량은 제외, 버튼 무시, 온도가 떨어져도 끝까지 */
    cold(); in.flow_dml = 20; st(); run(5); esp(); hot(); stm(); ame(); in.boiler_temp_dc = 870; run(5); RN(3,0,1,0,1,0);
    CK(o.heater_on); st(); RN(1,0,0,0,0,0); in.boiler_temp_dc = 930; st(); RN(2,0,0,0,0,0);
    /* 다시 예열할 때는 하지 않음, 껐다 켜면 온도로 새로 정함 */
    in.boiler_temp_dc = 500; st(); in.boiler_temp_dc = 930; st(); RN(2,0,0,0,0,0);
    power(); RN(0,0,0,0,0,0); in.boiler_temp_dc = 599; st(); power(); in.boiler_temp_dc = 930; st(); rinse(2);
    /* 유닛 대기, 걸림 */
    cold(); in.unit_at_home = 0; st(); RN(3,0,1,2,0,0); in.flow_dml = 20; run(20); RN(3,0,1,2,0,0); home(); rinse(2);
    cold(); in.unit_at_home = 0; stuck(2, 0); RN(3,0,1,2,0,0); st(); RN(2,0,0,0,0,0); JAM(2);
    /* 막힘: 예열 중으로 기다림, 온도를 기억, 버튼 무시, 찌꺼기통은 상관없음 */
    cold(); in.tray_full = 1; in.grounds_present = 0; run(3); RN(1,0,0,0,0,0); LT(0,1,0); esp(); hot(); stm(); RN(1,0,0,0,0,0);
    in.boiler_temp_dc = 800; st(); CK(o.heater_on); in.tray_full = 0; st(); RN(3,0,1,0,1,0); in.flow_dml = 20; run(15); RN(1,0,0,0,0,0);
    /* 중단 뒤 처음부터 */
    cold(); st(); in.flow_dml = 20; run(14); in.tank_present = 0; in.flow_dml = 0; st(); RN(1,0,0,0,0,0); LT(1,0,0);
    in.boiler_temp_dc = 900; run(9); in.tank_present = 1; st(); rinse(2);
    cold(); in.unit_at_home = 0; st(); in.tray_present = 0; st(); RN(1,0,0,2,0,0);
    cold(); st(); in.flow_dml = 20; run(14); in.tank_present = 0; st(); RN(2,0,0,0,0,0);  /* 도달이 중단보다 앞섬 */
    cold(); st(); in.tank_level_ml = 50; in.tray_full = 1; in.grounds_present = 0; run(29); RN(3,0,1,0,1,0); st(); FC(3);
    cold(); st(); in.boiler_temp_dc = 900; in.tray_present = 0; st(); RN(1,0,0,0,0,0); in.tray_present = 1; st(); rinse(2); /* 중단된 때 식어 있어도 */
    /* 물 안 나옴: 해제하면 다시 헹굼. 느린 것은 고장이 아님 */
    cold(); st(); run(29); RN(3,0,1,0,1,0); st(); FC(3); ackb(); rinse(2);
    cold(); st(); in.flow_dml = 1; run(299); RN(3,0,1,0,1,0); st(); RN(2,0,0,0,0,0);
    cold(); st(); in.boiler_temp_dc = 1451; st(); FC(2);
    /* 전원 버튼 */
    cold(); st(); st(); power(); RN(0,0,0,0,0,0); run(3); RN(0,0,0,0,0,0);
    cold(); in.tray_full = 1; run(5); power(); RN(0,0,0,0,0,0);
}
static void t_stop_rinse(void)
{
    ready(); hot(); st(); hot(); power(); RN(0,0,0,0,0,0);             /* 커피 없음 */
    brewed(); power(); RN(3,0,1,0,1,0); st(); power(); esp(); stm(); in.flow_dml = 20; run(14); RN(3,0,1,0,1,0); st(); RN(0,0,0,0,0,0);
    in.flow_dml = 0; power(); st(); RN(2,0,0,0,0,0); power(); RN(0,0,0,0,0,0); /* 꺼지면 지움 */
    brewed(); in.boiler_temp_dc = 700; st(); RN(1,0,0,0,0,0); power(); rinse(0); /* 데우기를 기다리지 않음 */
    brewed(); hot(); st(); in.flow_dml = 20; power(); in.flow_dml = 0; rinse(0);
    brewed(); in.unit_at_home = 0; power(); RN(3,0,1,2,0,0); run(9); home(); rinse(0);
    /* 추출 전 취소는 뽑지 않은 것, 추출 중 취소는 뽑은 것 */
    ready(); esp(); in.tank_present = 0; st(); in.unit_at_press = 1; run(21); RN(2,0,0,0,0,0); power(); RN(0,0,0,0,0,0);
    to_brew(); in.tank_present = 0; st(); run(20); home(); RN(2,0,0,0,0,0); in.tank_present = 1; power(); rinse(0);
    /* 600주기 기다림 */
    brewed(); in.tray_full = 1; power(); RN(3,0,0,0,0,0); LT(0,1,0); run(599); RN(3,0,0,0,0,0); power(); RN(0,0,0,0,0,0);
    brewed(); in.tray_full = 1; power(); run(599); in.tray_full = 0; st(); rinse(0);
    /* 중단되면 남은 시간만, 헹굼은 처음부터 */
    brewed(); in.tray_full = 1; power(); run(399); in.tray_full = 0; st(); in.flow_dml = 20; run(10); in.flow_dml = 0;
    in.tray_present = 0; st(); RN(3,0,0,0,0,0); in.tray_present = 1; st(); rinse(0);
    brewed(); in.tray_full = 1; power(); run(399); in.tray_full = 0; run(5);
    in.tank_present = 0; run(200); RN(3,0,0,0,0,0); st(); RN(0,0,0,0,0,0);
    /* 물이 안 나오면 3번을 낸 채 꺼짐 */
    brewed(); power(); in.tank_level_ml = 50; run(29); RN(3,0,1,0,1,0); st(); RN(0,0,0,0,0,0); CK(o.fault_code == 3); LT(0,0,0);
    run(9); CK(o.fault_code == 3); power(); FC(3); st(); power(); CK(o.fault_code == 3 && !o.machine_state); ackb(); CK(!o.fault_code && !o.machine_state);
    brewed(); power(); in.boiler_temp_dc = 1451; st(); RN(0,0,0,0,0,0); CK(!o.fault_code);
    in.boiler_temp_dc = 930; st(); ackb(); st(); power(); FC(2); ackb(); RN(2,0,0,0,0,0);
    brewed(); in.unit_at_home = 0; in.tray_full = 1; power(); RN(3,0,0,2,0,0); stuck(2, 1); st(); RN(0,0,0,0,0,0); CK(!o.fault_code);
}
static void b_flow(void)    /* 한 잔 뽑고 스팀 분출 중 */
{
    brewed(); stm(); in.boiler_temp_dc = 1300; st(); stm(); CK(o.service_state == 4); st();
}
static void t_stop_cool(void)
{
    b_flow(); power(); RN(1,5,0,0,0,1); in.flow_dml = 5; stm(); power(); RN(1,5,0,0,0,1); in.boiler_temp_dc = 951; st(); RN(1,5,0,0,0,1);
    in.boiler_temp_dc = 950; st(); in.flow_dml = 0; rinse(0);
    b_flow(); in.boiler_temp_dc = 950; power(); rinse(0);
    b_flow(); stm(); st(); power(); RN(1,5,0,0,0,1); run(27); RN(1,5,0,0,0,1); st(); RN(0,0,0,0,0,0); CK(o.fault_code == 3);  /* 이어서 셈 */
    b_flow(); in.tray_full = 1; power(); RN(1,5,0,0,0,0); run(299); in.tray_full = 0; st(); RN(1,5,0,0,0,1);
    in.tray_full = 1; run(100); RN(1,5,0,0,0,0); in.boiler_temp_dc = 940; run(200); RN(3,0,0,0,0,0); st(); RN(0,0,0,0,0,0);
    b_flow(); in.tank_present = 0; power(); run(599); RN(1,5,0,0,0,0); st(); RN(0,0,0,0,0,0);
}
#define T30 18000
static void t_auto_off(void)
{
    ready(); run(T30 - 1); RN(2,0,0,0,0,0); st(); RN(0,0,0,0,0,0);
    brewed(); run(T30 - 1); RN(2,0,0,0,0,0); esp(); RN(3,0,1,0,1,0);
    /* 막힌 버튼, 다이얼, 통, 다시 예열은 되돌리지 않음 */
    brewed(); run(9000); in.tray_full = 1; esp(); in.tray_full = 0; in.strength = 3; in.grounds_present = 0; run(60);
    in.grounds_present = 1; in.boiler_temp_dc = 870; run(99); RN(1,0,0,0,0,0); in.boiler_temp_dc = 930;
    run(T30 - 9000 - 161); RN(2,0,0,0,0,0); st(); rinse(0);
    /* 온수와 스팀 끝부터, 식히는 시간 포함 */
    ready(); run(17000); hot(); st(); hot(); run(T30 - 1); RN(2,0,0,0,0,0); st(); RN(0,0,0,0,0,0);
    b_flow(); in.flow_dml = 1; stm(); run(T30 - 1); RN(1,5,0,0,0,1); st(); RN(1,5,0,0,0,1); in.boiler_temp_dc = 940; st(); in.flow_dml = 0; rinse(0);
    /* 멈춘 커피는 세지 않음 */
    ready(); run(17000); esp(); in.tray_present = 0; run(2 * T30); OUT(3,0,0,0,0); in.tray_present = 1; st(); OUT(3,0,1,0,0);
    /* 켜기 헹굼을 기다리는 때부터, 마치면 새로 */
    cold(); in.tray_full = 1; st(); run(T30 - 1); RN(1,0,0,0,0,0); st(); RN(0,0,0,0,0,0);
    cold(); in.tray_full = 1; st(); run(9000); in.tray_full = 0; st(); st(); in.tray_present = 0; st(); RN(1,0,0,0,0,0);
    in.tray_present = 1; run(1); in.tray_present = 0; run(T30 - 9000 - 5); RN(1,0,0,0,0,0); st(); RN(0,0,0,0,0,0);
    cold(); in.tray_full = 1; st(); run(17000); in.tray_full = 0; st(); rinse(2); run(T30 - 1); RN(2,0,0,0,0,0); st(); RN(0,0,0,0,0,0);
    /* 이상에서는 끄지 않음 */
    ready(); in.boiler_temp_dc = 1451; run(2 * T30); FC(2);
    in.boiler_temp_dc = 930; ackb(); run(T30 - 1); RN(2,0,0,0,0,0); st(); RN(0,0,0,0,0,0);
}
/* ---- 요청 6 ---- */
static void trip(int temp) { int t0 = in.boiler_temp_dc; in.boiler_temp_dc = temp; st(); in.boiler_temp_dc = t0; }
static void t_release(void)
{
    /* 온도에 따른 해제 결과: 준비 뒤에 난 고장 */
    static const int T[7] = {951, 950, 930, 929, 880, 879, 1300};
    int k;
    for (k = 0; k < 7; k++) {
        ready(); trip(1451); FC(2); in.boiler_temp_dc = T[k]; ackb();
        if (T[k] > 950) SV(1,5,0,1,1,0); else if (T[k] >= 880) SV(2,0,T[k] < 920,0,0,0); else SV(1,0,1,0,0,0);
        /* 예열 중에 난 고장 */
        reset(700); power(); st(); trip(1451); in.boiler_temp_dc = T[k]; ackb();
        if (T[k] > 950) SV(1,5,0,1,1,0); else if (T[k] >= 930) SV(2,0,0,0,0,0); else SV(1,0,1,0,0,0);
    }
    /* 식어서 다시 예열하던 때도 예열 전 */
    ready(); in.boiler_temp_dc = 870; st(); in.boiler_temp_dc = 925; st(); trip(0); ackb(); SV(1,0,1,0,0,0); in.boiler_temp_dc = 930; st(); SV(2,0,0,0,0,0);
    /* 조건이 안 맞으면 무시하고 기억하지 않음, 누른 채 판정, 번호 바뀜 */
    ready(); in.boiler_temp_dc = 1451; ackb(); FC(2); in.btn_ack = 1; run(3); FC(2); in.boiler_temp_dc = 930; run(3); FC(2);
    in.btn_ack = 0; st(); in.boiler_temp_dc = 1700; st(); FC(2); ackb(); FC(1); st(); in.boiler_temp_dc = 1500; st(); FC(1); ackb(); FC(2);
    st(); in.boiler_temp_dc = 930; ackb(); CK(!o.fault_code); SV(2,0,0,0,0,0); ackb(); SV(2,0,0,0,0,0);
    /* 고장 정지 중 다른 버튼 무시, 전원이 확인보다 앞섬 */
    ready(); trip(1451); esp(); ame(); hot(); stm(); FC(2); in.btn_ack = 1; power(); OUT(0,0,0,0,0); in.btn_ack = 0; st(); power(); FC(2);
    /* 끄기 전에 예열했어도 새로 예열 */
    in.boiler_temp_dc = 900; ackb(); SV(1,0,1,0,0,0);
    /* 켠 주기의 온도 고장, 헹굼은 해제한 주기의 온도로 */
    reset(-10); power(); FC(1); in.boiler_temp_dc = 300; ackb(); SV(1,0,1,0,0,0); in.boiler_temp_dc = 930; st(); rinse(2);
    reset(-10); power(); in.boiler_temp_dc = 700; ackb(); in.boiler_temp_dc = 930; st(); RN(2,0,0,0,0,0);
    reset(1500); power(); FC(2); in.boiler_temp_dc = 500; ackb(); in.boiler_temp_dc = 930; st(); RN(2,0,0,0,0,0);
    /* 헹구기 전에 고장: 해제하면 헹굼, 막히면 기다림, 식힌 뒤에도 헹굼 */
    cold(); trip(1451); ackb(); rinse(2);
    cold(); trip(1451); in.tray_full = 1; ackb(); RN(1,0,0,0,0,0); in.tray_full = 0; st(); rinse(2);
    cold(); trip(1451); in.boiler_temp_dc = 960; ackb(); RN(1,5,0,0,0,1); in.boiler_temp_dc = 950; st(); rinse(2);
    /* 커피를 뽑은 기억은 유지, 고장이 있으면 헹구지 않고 꺼짐 */
    brewed(); trip(1451); ackb(); power(); rinse(0);
    brewed(); trip(1451); power(); RN(0,0,0,0,0,0);
    b_flow(); in.unit_at_home = 0; run(261); JAM(3); power(); RN(0,0,0,0,0,0); st(); in.unit_at_home = 1; power(); JAM(1); CK(o.service_state == 5);
    /* 해제한 주기부터 자동 꺼짐 */
    ready(); run(9000); trip(1451); ackb(); run(T30 - 1); RN(2,0,0,0,0,0); st(); RN(0,0,0,0,0,0);
    /* 같은 주기에 겹치면 작은 번호 */
    ready(); hot(); run(29); trip(1451); FC(2);
    /* 3번은 물이 없어도 해제 */
    ready(); hot(); run(30); FC(3); in.tank_present = 0; ackb(); SV(2,0,0,0,0,0); LT(1,0,0);
}
static void t_jam_use(void)
{
    /* 걸림: 커피만 막음. 해제한 주기의 커피 버튼은 받음 */
    to_press(); run(260); JAM(2); esp(); JAM(2); ame(); JAM(2); in.flow_dml = 20; hot(); SV(3,1,0,1,1,0); JAM(3); ackb();
    SV(3,1,0,1,1,0); CK(!o.fault_code && o.unit_motor == 2); hot(); in.flow_dml = 0;
    to_press(); run(260); ackb(); run(258); st(); CK(!o.fault_code); st(); JAM(2);           /* 다시 걸림 */
    in.btn_ack = 1; esp(); DR(3,1,0,2,0,0); CK(!o.fault_code); in.btn_ack = 0;
    /* 판정된 주기의 확인은 무시 */
    to_press(); run(259); ackb(); JAM(2);
    homing_hot(); run(258); ackb(); JAM(2); st(); JAM(2);
    /* 켜기 헹굼 미룸: 준비로 쓰다가 해제하면 헹굼 */
    cold(); in.boiler_temp_dc = 500; in.unit_at_home = 0; run(261); JAM(1); CK(o.heater_on); in.boiler_temp_dc = 930; st(); JAM(2);
    stm(); SV(3,2,1,0,0,0); ackb(); SV(3,2,1,0,0,0); in.unit_at_home = 1; stm(); rinse(2);
    cold(); in.unit_at_home = 0; run(261); JAM(2); in.tray_full = 1; ackb(); RN(1,0,0,2,0,0); in.tray_full = 0; st(); RN(3,0,1,2,0,0); home(); rinse(2);
    cold(); in.tray_full = 1; in.unit_at_home = 0; run(260); RN(1,0,0,2,0,0); st(); JAM(2); in.tray_full = 0; ackb(); RN(3,0,1,2,0,0);
    /* 헹굼 대기 중에 식어서 걸리면 예열부터 */
    cold(); in.unit_at_home = 0; st(); in.boiler_temp_dc = 870; run(260); JAM(1); in.boiler_temp_dc = 925; st(); JAM(1);
}
static void t_debris(void)
{
    /* 추출 중 고장: 통이 빠져 있으면 기다림, 꺼도 유지, 시간은 꺼져 있어도 흐름 */
    to_brew(); trip(1451); in.grounds_present = 0; ackb(); run(40); OUT(2,0,0,0,0); in.grounds_present = 1; st(); OUT(2,0,0,2,0);
    in.tray_present = 0; st(); OUT(2,0,0,0,0); in.tray_present = 1; st(); home(); OUT(2,0,0,0,0);
    in.unit_at_home = in.tray_present = 0; st(); OUT(2,0,0,2,0);             /* 떨어진 뒤에는 상관없음 */
    to_brew(); trip(1451); power(); run(17); power(); ackb(); OUT(2,0,0,2,0);
    /* 압력 빼기 중에도 판정부터 20주기, 원위치 중이면 바로 */
    to_release(); run(15); trip(1451); ackb(); run(18); OUT(2,0,0,0,0); st(); OUT(2,0,0,2,0);
    to_home(); trip(1451); ackb(); OUT(2,0,0,2,0);
    /* 압착에 닿은 주기의 고장은 추출과 같음 */
    to_press(); in.unit_at_press = 1; trip(1451); ackb(); run(18); OUT(2,0,0,0,0); st(); OUT(2,0,0,2,0); in.unit_at_press = 0; home(); esp(); OUT(3,0,1,0,0);
    /* 분쇄 중 고장: 다음 커피에서 비움 */
    ready(); esp(); trip(1451); ackb(); OUT(2,0,0,0,0); esp(); OUT(3,0,0,1,0);
    /* 끄기 헹굼과 켜기 헹굼은 떨어질 찌꺼기가 막음 */
    to_brew(); trip(1451); in.grounds_present = 0; ackb(); power(); RN(3,0,0,0,0,0); run(30); in.grounds_present = 1; st(); RN(3,0,1,2,0,0);
    in.grounds_present = 0; st(); RN(3,0,0,0,0,0); in.grounds_present = 1; in.unit_at_home = 1; st(); rinse(0);
    to_brew(); trip(1451); power(); in.boiler_temp_dc = 500; in.grounds_present = 0; st(); power(); in.boiler_temp_dc = 500; ackb();
    in.boiler_temp_dc = 930; run(30); RN(1,0,0,0,0,0); in.grounds_present = 1; st(); RN(3,0,1,2,0,0); home(); rinse(2);
}
/* bugs/6.md */
static void t_bugs6(void)
{
    ready(); trip(1451); in.boiler_temp_dc = 1301; ackb(); FC(2); st(); in.boiler_temp_dc = 1300; st(); FC(2); ackb(); SV(1,5,0,1,1,0); CK(!o.fault_code);
    /* 꺼도 같음. 다른 고장은 130도와 관계없음, 번호가 과열로 바뀌면 적용 */
    ready(); trip(1451); power(); in.boiler_temp_dc = 1301; st(); power(); FC(2); ackb(); FC(2);
    ready(); trip(1601); in.boiler_temp_dc = 1450; ackb(); SV(1,5,0,1,1,0);
    ready(); trip(1601); in.boiler_temp_dc = 1500; ackb(); FC(2); st(); in.boiler_temp_dc = 1450; ackb(); FC(2);
    /* 압착하러 가다 걸림: 해제하면 원위치로 가고 바로 분쇄. 잔 수는 1번만 */
    ready(); cups(8); esp(); run(70); in.unit_at_home = 0; run(260); JAM(2); LT(0,0,0); ackb(); OUT(2,0,0,2,0); run(20); home(); OUT(2,0,0,0,0);
    esp(); to_step5(1, 70, 20); finish(1, 1); LT(0,0,1);
    to_press(); run(260); ackb(); esp(); OUT(3,0,0,2,0); home(); OUT(3,0,1,0,0);   /* 돌아가는 중에 누름 */
    /* 가루를 받을 통이 없으면 기다림 */
    to_press(); run(260); in.grounds_present = 0; ackb(); OUT(2,0,0,0,0); in.grounds_present = 1; st(); OUT(2,0,0,2,0);
    /* 원위치를 떠나지도 못하고 걸렸으면 가루가 그대로이므로 먼저 비움 */
    ready(); esp(); run(330); JAM(2); ackb(); OUT(2,0,0,0,0); esp(); OUT(3,0,0,1,0);
}
/* ---- 요청 7 ---- */
/* MK: 상태, latte_active, milk_state, 히터, 스팀 밸브, 우유 밸브, 온수 밸브(=펌프) */
#define MK(st,l,k,h,s,m,w) CK(o.machine_state==(st) && o.latte_active==(l) && o.milk_state==(k) && \
    o.heater_on==(h) && o.valve_steam==(s) && o.valve_milk==(m) && o.valve_hot_water==(w) && o.pump_on==(w) && \
    !o.valve_brew && !o.grinder_on && !o.drink_type && !o.service_state && !o.rinse_active)
static void lat(void) { in.btn_latte = 1; st(); in.btn_latte = 0; }
static void mcl(void) { in.btn_milk_clean = 1; st(); in.btn_milk_clean = 0; }
static void mready(void) { ready(); in.milk_present = 1; }
static void lat5(void) { lat(); CK(o.latte_active && !o.milk_state); to_step5(0, in.two_cup_sw ? 100 : 70, in.two_cup_sw ? 40 : 20); }
static void to_mheat(void) { mready(); lat5(); CK(o.latte_active); home(); MK(3,1,1,1,0,0,0); }
static void to_foam(void) { to_mheat(); in.boiler_temp_dc = 1299; st(); MK(3,1,1,1,0,0,0); in.boiler_temp_dc = 1300; st(); MK(3,1,2,0,1,1,0); }
/* 우유를 낸 라떼가 막 끝나고 93도인 상태. 경과 시간 1 */
static void milked(void) { to_foam(); run(200); SV(1,5,0,1,1,0); in.boiler_temp_dc = 930; st(); SV(2,0,0,0,0,0); }

static void t_latte_steps(void)
{
    to_foam(); run(199); MK(3,1,2,0,1,1,0); st(); SV(1,5,0,1,1,0); CK(!o.latte_active && !o.milk_state && !o.valve_milk);
    lat(); SV(1,5,0,1,1,0); in.boiler_temp_dc = 950; lat(); SV(2,0,0,0,0,0); st(); lat(); CK(o.latte_active && o.grinder_on);
    /* 2잔: 200 + 30 + 200, 스위치는 누른 때 */
    mready(); in.two_cup_sw = 1; lat5(); in.two_cup_sw = 0; in.boiler_temp_dc = 1300; home(); MK(3,1,2,0,1,1,0);
    run(199); MK(3,1,2,0,1,1,0); st(); MK(3,1,2,0,0,0,0); in.boiler_temp_dc = 1289; run(29); MK(3,1,2,1,0,0,0); st(); MK(3,1,2,1,1,1,0);
    run(199); MK(3,1,2,1,1,1,0); st(); SV(1,5,0,1,1,0);
    /* 히터: 스팀 온도의 켜고 끄기. 끝날 때 온도별 상태 */
    to_foam(); in.boiler_temp_dc = 1290; st(); MK(3,1,2,0,1,1,0); in.boiler_temp_dc = 1289; st(); MK(3,1,2,1,1,1,0);
    in.boiler_temp_dc = 1295; st(); MK(3,1,2,1,1,1,0); in.boiler_temp_dc = 950; run(197); SV(2,0,0,0,0,0);
    to_foam(); in.boiler_temp_dc = 879; run(200); SV(1,0,1,0,0,0);
    /* 우유 단계는 버튼과 통을 무시 */
    to_foam(); in.tank_present = in.tray_present = in.grounds_present = 0; in.btn_steam = in.btn_hot_water = in.btn_milk_clean = in.btn_espresso = 1;
    lat(); MK(3,1,2,0,1,1,0); LT(1,1,0); run(198); MK(3,1,2,0,1,1,0); st(); SV(1,5,0,0,0,0);
    /* 잔 수 */
    mready(); cups(8); in.two_cup_sw = 1; lat5(); LT(0,0,0); home(); LT(0,0,1);
    /* 우유통: 시작, 0~5단계, 6단계가 되는 주기, 6·7단계, 쉬는 중 */
    ready(); lat(); OUT(2,0,0,0,0); CK(!o.latte_active);
    mready(); lat5(); in.milk_present = 0; st(); CK(o.latte_active); in.milk_present = 1; home(); MK(3,1,1,1,0,0,0);
    mready(); lat5(); in.milk_present = 0; home(); MK(2,0,0,0,0,0,0);
    mready(); lat5(); in.milk_present = 0; in.boiler_temp_dc = 960; home(); SV(1,5,0,1,1,0);
    to_mheat(); in.milk_present = 0; in.boiler_temp_dc = 1300; st(); SV(1,5,0,1,1,0); CK(!o.valve_milk && !o.latte_active);
    to_foam(); in.milk_present = 0; st(); SV(1,5,0,1,1,0); CK(!o.valve_milk && !o.latte_active); in.milk_present = 1; run(5); SV(1,5,0,1,1,0);
    mready(); in.two_cup_sw = 1; lat5(); in.boiler_temp_dc = 1300; home(); run(210); MK(3,1,2,0,0,0,0); in.milk_present = 0; st(); SV(1,5,0,1,1,0);
    /* 취소: 우유 단계 없이 끝. 추출 전 취소 */
    mready(); lat5(); in.tank_present = 0; home(); MK(3,1,1,1,0,0,0);
    mready(); lat(); run(70); in.unit_at_home = 0; in.unit_at_press = 1; st(); in.tank_present = 0; st(); CK(o.latte_active && !o.pump_on);
    run(20); CK(o.unit_motor == 2); home(); MK(2,0,0,0,0,0,0);
    mready(); in.unit_at_home = 0; lat(); CK(o.latte_active && o.unit_motor == 2); in.tank_present = 0; st(); CK(!o.latte_active && o.machine_state == 2);
    /* 멈췄다가 이어서, 남은 가루 비우기 */
    mready(); lat(); in.tray_present = 0; run(99); CK(!o.grinder_on && o.latte_active); in.tray_present = 1; run(69); CK(o.grinder_on); st(); CK(o.unit_motor == 1);
    residue(); in.milk_present = 1; lat(); CK(o.latte_active); purge5(0); home(); CK(o.latte_active); to_step5(0, 70, 20); home(); MK(3,1,1,1,0,0,0);
    /* 순서: 아메리카노 > 라떼 > 온수 > 스팀 > 우유 세척. 막힌 것은 건너뜀 */
    mready(); in.btn_americano = 1; lat(); CK(o.drink_type == 2 && !o.latte_active);
    mready(); in.btn_hot_water = 1; lat(); CK(o.latte_active && !o.service_state);
    ready(); in.btn_hot_water = 1; lat(); SV(3,1,0,1,1,0);
    mready(); in.tank_level_ml = 120; in.btn_americano = 1; lat(); CK(o.latte_active); LT(1,0,0);
    ready(); in.btn_steam = 1; mcl(); SV(3,2,1,0,0,0); CK(!o.milk_state);
    reset(930); in.milk_present = in.btn_latte = in.btn_milk_clean = 1; ctrl_init(); st(); power(); run(5); MK(2,0,0,0,0,0,0);
}
static void t_latte_faults(void)
{
    /* 끄기 예약: 끝까지 만들고 식힌 뒤 헹굼 */
    to_foam(); power(); MK(3,1,2,0,1,1,0); run(198); MK(3,1,2,0,1,1,0); st(); RN(1,5,0,0,0,1); mcl(); in.boiler_temp_dc = 950; st(); rinse(0);
    to_foam(); run(199); power(); RN(1,5,0,0,0,1);
    to_foam(); power(); in.boiler_temp_dc = 940; run(199); rinse(0);
    /* 고장, 끄기 예약 중 고장 */
    to_foam(); trip(1451); FC(2); CK(!o.valve_milk && !o.milk_state && !o.latte_active); ackb(); SV(1,5,0,1,1,0);
    to_foam(); run(199); trip(1451); FC(2);
    to_foam(); power(); trip(1451); OUT(0,0,0,0,0); CK(!o.valve_milk && !o.valve_steam);
    /* 가열 안 됨: 6단계부터 5분 */
    to_mheat(); run(2999); MK(3,1,1,1,0,0,0); st(); FC(1);
    to_mheat(); run(2000); in.boiler_temp_dc = 1300; st(); in.boiler_temp_dc = 1200; run(199); MK(3,1,2,1,1,1,0);
    /* 우유 단계의 걸림: 계속함. 전원이면 바로 꺼짐 */
    to_mheat(); in.unit_at_home = 0; stuck(2, 0); st(); MK(3,1,1,1,0,0,0); CK(o.fault_code == 4 && !o.unit_motor);
    ackb(); CK(o.unit_motor == 2 && !o.fault_code && o.milk_state == 1); run(260); CK(o.fault_code == 4); in.boiler_temp_dc = 1300; st(); MK(3,1,2,0,1,1,0);
    power(); OUT(0,0,0,0,0); CK(!o.valve_milk && !o.valve_steam && !o.latte_active);
    to_mheat(); power(); in.unit_at_home = 0; run(261); OUT(0,0,0,0,0);
    to_mheat(); in.unit_at_home = 0; run(260); power(); OUT(0,0,0,0,0);
    to_mheat(); in.unit_at_home = 0; run(261); in.boiler_temp_dc = 1300; run(201); SV(1,5,0,1,1,0); in.boiler_temp_dc = 930; st(); st(); lat(); JAM(2); CK(!o.latte_active);
    mcl(); MK(3,0,3,0,0,1,1);
    /* 커피 단계의 걸림은 취소 */
    mready(); lat(); run(70); in.unit_at_home = 0; run(260); JAM(2); CK(!o.latte_active);
}
static void t_wash(void)
{
    ready(); in.flow_dml = 1; mcl(); MK(3,0,3,0,0,1,1); esp(); hot(); stm(); mcl(); lat(); run(144); MK(3,0,3,0,0,1,1); st(); MK(2,0,0,0,0,0,0);
    mcl(); in.boiler_temp_dc = 879; run(150); MK(1,0,0,1,0,0,0);
    /* 막힘과 허용 */
    ready(); in.tank_level_ml = 99; mcl(); MK(2,0,0,0,0,0,0);
    ready(); in.tray_full = 1; mcl(); MK(2,0,0,0,0,0,0); in.tray_full = 0; run(3); MK(2,0,0,0,0,0,0);
    ready(); in.grounds_present = 0; in.tank_level_ml = 100; mcl(); MK(3,0,3,0,0,1,1);
    in.tank_level_ml = 9; in.tray_full = 1; in.flow_dml = 1; run(149); MK(3,0,3,0,0,1,1); st(); MK(2,0,0,0,0,0,0);
    /* 도중에 멈춤, 물 안 나옴, 유닛은 함께 돌아감 */
    ready(); mcl(); in.tank_present = 0; st(); MK(2,0,0,0,0,0,0); in.tank_present = 1; run(5); MK(2,0,0,0,0,0,0);
    ready(); mcl(); in.tray_present = 0; in.boiler_temp_dc = 870; st(); MK(1,0,0,1,0,0,0);
    ready(); mcl(); run(29); MK(3,0,3,0,0,1,1); st(); FC(3); CK(!o.valve_milk && !o.milk_state);
    ready(); mcl(); run(29); in.tank_present = 0; st(); MK(2,0,0,0,0,0,0); CK(!o.fault_code);
    ready(); in.unit_at_home = 0; in.flow_dml = 1; mcl(); CK(o.unit_motor == 2 && o.milk_state == 3);
    ready(); mcl(); power(); OUT(0,0,0,0,0); CK(!o.valve_milk && !o.valve_hot_water);
    brewed(); mcl(); st(); power(); CK(!o.valve_milk && !o.milk_state); rinse(0);
    cold(); st(); mcl(); RN(3,0,1,0,1,0); CK(!o.milk_state);
    /* 자동 꺼짐은 세척이 끝난 때부터 */
    ready(); run(17000); in.flow_dml = 1; mcl(); run(150); run(T30 - 1); MK(2,0,0,0,0,0,0); st(); OUT(0,0,0,0,0);
}
static void t_dirty(void)
{
    /* 라떼가 끝난 주기가 0, 6000부터 켜고 라떼만 막음 */
    milked(); run(5998); CK(!o.need_milk_clean); in.btn_latte = 1; st(); in.btn_latte = 0; CK(o.need_milk_clean && !o.latte_active);
    esp(); OUT(3,0,1,0,0); CK(o.need_milk_clean);
    milked(); run(5998); in.flow_dml = 1; run(1); in.unit_at_home = 1; mcl(); CK(o.need_milk_clean); run(149); CK(o.need_milk_clean && o.milk_state == 3);
    st(); MK(2,0,0,0,0,0,0); CK(!o.need_milk_clean); lat(); CK(o.latte_active);
    /* 다 채운 주기에 물통, 고장, 전원이 겹쳐도 씻은 것. 하나 모자라면 아님 */
    milked(); run(6000); in.flow_dml = 1; mcl(); run(149); in.tank_present = 0; st(); CK(!o.need_milk_clean && o.machine_state == 2);
    milked(); run(6000); in.flow_dml = 1; mcl(); run(149); trip(1451); FC(2); CK(!o.need_milk_clean);
    milked(); run(6000); in.flow_dml = 1; mcl(); run(149); power(); CK(!o.need_milk_clean && o.rinse_active);
    milked(); run(6000); in.flow_dml = 1; mcl(); run(148); in.tank_present = 0; st(); CK(o.need_milk_clean && o.machine_state == 2);
    /* 꺼진 동안과 고장 정지에서도 셈 */
    milked(); power(); rinse(0); run(6000); CK(!o.need_milk_clean); power(); CK(o.need_milk_clean); st(); power(); CK(!o.need_milk_clean);
    milked(); trip(1451); run(5997); CK(!o.need_milk_clean); st(); FC(2); CK(o.need_milk_clean);
    ctrl_init(); st(); power(); CK(!o.need_milk_clean);
    /* 다시 만든 라떼: 만드는 동안 표시 안 함. 우유를 냈으면 새로, 아니면 이전 시간으로 */
    milked(); run(5900); lat5(); home(); run(500); MK(3,1,1,1,0,0,0); CK(!o.need_milk_clean);
    in.milk_present = 0; st(); CK(o.need_milk_clean && !o.latte_active);
    milked(); run(5900); lat5(); home(); in.boiler_temp_dc = 1300; st(); run(200); CK(!o.need_milk_clean && o.service_state == 5);
    in.flow_dml = 1; run(5999); CK(!o.need_milk_clean); st(); CK(o.need_milk_clean);
    /* 우유통이 빠지거나 고장으로 끝나도 셈. 우유를 안 냈으면 세지 않음 */
    to_foam(); in.milk_present = 0; in.boiler_temp_dc = 930; st(); run(5999); CK(!o.need_milk_clean); st(); CK(o.need_milk_clean);
    to_foam(); trip(1451); run(5999); CK(!o.need_milk_clean); st(); CK(o.need_milk_clean);
    to_mheat(); in.milk_present = 0; st(); run(7000); CK(!o.need_milk_clean);
}
static void t_booking(void)
{
    to_foam(); run(200); in.flow_dml = 1; mcl(); SV(1,5,0,1,1,0); CK(!o.valve_milk); mcl(); in.boiler_temp_dc = 951; st(); SV(1,5,0,1,1,0);
    in.boiler_temp_dc = 950; st(); MK(3,0,3,0,0,1,1); run(149); MK(3,0,3,0,0,1,1); st(); MK(2,0,0,0,0,0,0); run(5); MK(2,0,0,0,0,0,0);
    to_cool(); in.boiler_temp_dc = 870; mcl(); MK(3,0,3,1,0,1,1);                       /* 같은 주기, 88도 미만 */
    /* 막힌 채 받아도 되고, 시작할 때 막혀 있으면 버림 */
    to_cool(); in.tray_full = 1; mcl(); in.tray_full = 0; in.boiler_temp_dc = 940; st(); MK(3,0,3,0,0,1,1);
    to_cool(); mcl(); in.tank_level_ml = 99; in.boiler_temp_dc = 940; st(); MK(2,0,0,0,0,0,0); in.tank_level_ml = 500; run(9); MK(2,0,0,0,0,0,0);
    /* 스팀을 다시 써도 유지. 같은 주기면 스팀만 */
    to_cool(); mcl(); in.boiler_temp_dc = 1200; stm(); SV(3,2,1,0,0,0); st(); stm(); SV(1,5,0,1,1,0); in.boiler_temp_dc = 950; st(); MK(3,0,3,0,0,1,1);
    to_cool(); mcl(); stm(); in.boiler_temp_dc = 950; st(); stm(); MK(3,0,3,0,0,1,1);
    to_cool(); in.btn_milk_clean = 1; stm(); in.btn_milk_clean = 0; in.boiler_temp_dc = 950; st(); stm(); MK(2,0,0,0,0,0,0);
    /* 끄기, 고장은 지움. 걸림은 유지 */
    b_flow(); stm(); mcl(); power(); RN(1,5,0,0,0,1); mcl(); in.boiler_temp_dc = 950; st(); CK(!o.milk_state); rinse(0);
    to_cool(); mcl(); power(); st(); power(); SV(1,5,0,1,1,0); in.boiler_temp_dc = 950; st(); MK(2,0,0,0,0,0,0);
    to_cool(); mcl(); trip(1451); ackb(); SV(1,5,0,1,1,0); in.boiler_temp_dc = 950; st(); MK(2,0,0,0,0,0,0);
    to_cool(); mcl(); in.flow_dml = 1; in.unit_at_home = 0; run(261); JAM(1); in.boiler_temp_dc = 950; st(); MK(3,0,3,0,0,1,1);
    /* 켤 때의 식히기, 남은 켜기 헹굼은 세척 뒤 */
    reset(960); power(); mcl(); in.boiler_temp_dc = 950; st(); MK(3,0,3,0,0,1,1);
    cold(); trip(1451); in.boiler_temp_dc = 960; ackb(); in.flow_dml = 1; mcl(); in.boiler_temp_dc = 940; st(); MK(3,0,3,0,0,1,1);
    run(149); MK(3,0,3,0,0,1,1); st(); in.flow_dml = 0; rinse(2);
    /* 예약해도 자동 꺼짐은 이어서 셈 */
    to_cool(); in.flow_dml = 1; mcl(); run(T30 - 3); SV(1,5,0,1,1,0); st(); RN(0,0,0,0,0,0);
}
/* 임의 입력으로 항상 지켜야 할 것 확인. 고장, 유닛에 남은 것, 잔 수, 유닛 이동을 바깥에서 따로 따진다. */
/* 유닛을 쓰는 단계의 음료. 라떼는 3이고 우유 단계는 0 */
#define D(x) ((x).drink_type ? (x).drink_type : (x).latte_active && !(x).milk_state ? 3 : 0)
/* ---- 요청 10 ---- */
static void dhold(int n);
/* PW: 상태, 히터, 그라인더, 유닛 모터, 펌프와 전력 합계 */
#define PW(st,h,g,m,p) CK(o.machine_state==(st) && o.heater_on==(h) && o.grinder_on==(g) && o.unit_motor==(m) && \
    o.pump_on==(p) && o.load_w == 1300*(h) + 250*(g) + 200*((m) != 0) + 60*(p))
/* QC: 상태, 만드는 음료(라떼 3), 예약 건수 */
#define QC(st,d,q) CK(o.machine_state==(st) && o.queue_count==(q) && \
    o.drink_type==((d) == 3 ? 0 : (d)) && o.latte_active==((d) == 3))
static void can(void) { in.btn_cancel = 1; st(); in.btn_cancel = 0; }
static void make(int d, int grind, int vol) { to_step5(d, grind, vol); finish(d, vol / 20); }
/* 예약 d1, d2(0이면 없음)를 남긴 채 에스프레소가 막 끝난 주기 N까지 */
static void press1(int d) { if (d == 1) esp(); if (d == 2) ame(); if (d == 3) lat(); }
static void qidle(int d1, int d2)
{
    int q = 1 + (d2 != 0);
    mready(); esp(); st(); press1(d1); st(); press1(d2); QC(3,1,q);
    run(70 - 3 - q); to_step5(1, 1, 20); home(); QC(2,0,q);
}
/* 라떼를 만들며 d를 예약하고 라떼가 끝나 식히기 시작한 주기까지 */
static void qcool(int d) { to_foam(); press1(d); QC(3,3,1); run(199); QC(1,0,1); SV(1,5,0,1,1,0); }

static void t_queue_basic(void)
{
    int i;
    /* 13.7의 예 */
    mready(); in.btn_espresso = 1; run(5); QC(3,1,0); in.btn_espresso = 0; st();   /* 누르고 있는 것은 한 번 */
    ame(); QC(3,1,1); lat(); QC(3,1,2); esp(); QC(3,1,2); run(61); to_step5(1, 1, 20); home(); QC(2,0,2);
    for (i = 1; i < 50; i++) { st(); QC(2,0,2); OUT(2,0,0,0,0); }
    st(); QC(3,2,1); CK(o.grinder_on); make(2, 70, 20); QC(2,0,1);
    run(49); QC(2,0,1); st(); QC(3,3,0); esp(); QC(3,3,1); can(); QC(3,3,0); CK(o.grinder_on);
    run(67); to_step5(0, 1, 20); home(); CK(o.milk_state == 1);
    /* 취소 뒤 남은 음료는 끝까지, 기다리는 중 취소, 시작 주기의 취소 */
    qidle(2, 3); run(49); can(); QC(2,0,0); run(100); QC(2,0,0);
    qidle(1, 0); run(48); can(); esp(); QC(3,1,0);
    qidle(2, 0); run(5); in.btn_latte = 1; can(); in.btn_latte = 0; QC(3,3,0);  /* 지운 뒤에는 바로 시작 */
    ready(); esp(); st(); esp(); in.btn_americano = 1; can(); in.btn_americano = 0; QC(3,1,1);
    /* 한 주기에 여러 개: 자리만큼, 바로 시작할 때는 하나만 */
    mready(); in.btn_espresso = in.btn_americano = in.btn_latte = 1; st(); QC(3,1,0);
    in.btn_espresso = in.btn_americano = in.btn_latte = 0; st(); in.btn_americano = in.btn_latte = 1; esp(); QC(3,1,2);
    in.btn_americano = in.btn_latte = 0; run(67); to_step5(1, 1, 20); home(); run(50); QC(3,1,1); make(1, 70, 20); run(50); QC(3,2,0);
    /* 끝난 주기와 기다리는 중에 누름, 시작 주기의 빈자리 */
    to_home(); in.unit_at_home = 1; ame(); QC(2,0,1); run(10); esp(); QC(2,0,2); run(37); in.btn_americano = 1; st(); QC(2,0,2);
    in.btn_americano = 0; st(); QC(3,2,1);
    qidle(1, 2); run(49); esp(); QC(3,1,2);
    /* 기다리는 동안 온수, 스팀, 세척, 석회 제거는 무시. 석회 제거 버튼은 예약이 있는 동안 세지 않음 */
    qidle(1, 0); hot(); stm(); mcl(); QC(2,0,1); CK(!o.service_state && !o.milk_state);
    in.btn_descale = 1; run(40); QC(2,0,1); can(); run(40); QC(2,0,0); CK(!o.descale_state); in.btn_descale = 0;
    /* 전원: 만드는 중이면 지우고 끝낸 뒤 끔, 그 뒤의 누름은 무시. 기다리는 중이면 바로 */
    ready(); esp(); st(); esp(); power(); QC(3,1,0); esp(); QC(3,1,0); run(65); to_step5(1, 1, 20); home(); rinse(0); QC(0,0,0);
    qidle(1, 2); power(); QC(3,0,0); rinse(0); esp(); QC(0,0,0);
    ready(); esp(); st(); esp(); ctrl_init(); st(); QC(0,0,0);
    /* 온수 중에는 예약하지 않음 */
    ready(); hot(); esp(); QC(3,0,0); hot(); QC(2,0,0); run(60); QC(2,0,0);
    /* 식었으면 예열이 끝나자마자 */
    qidle(1, 0); in.boiler_temp_dc = 870; run(100); QC(1,0,1); esp(); QC(1,0,2); in.boiler_temp_dc = 930; st(); QC(3,1,1); CK(o.grinder_on);
    /* 통이 빠져 취소된 커피의 예약은 남음 */
    to_brew(); esp(); in.tank_present = 0; st(); in.tank_present = 1; run(19); st(); esp(); QC(3,1,2); home(); QC(2,0,2);
    run(49); QC(2,0,2); st(); QC(3,1,1);
    /* 절전: 5초 뒤부터 대기 */
    qidle(1, 0); in.power_save_sw = 1; in.boiler_temp_dc = 900; run(49); PW(2,1,0,0,0); st(); QC(3,1,0); PW(3,0,0,0,0);
    run(9); PW(3,0,0,0,0); st(); PW(3,0,1,0,0);
}
static void t_queue_order(void)     /* 잔 수와 농도 */
{
    ready(); esp(); in.strength = 3; ame(); in.strength = 1; in.two_cup_sw = 1; esp(); QC(3,1,2);
    in.two_cup_sw = 0; run(67); to_step5(1, 1, 20); home(); run(50); QC(3,2,1); make(2, 90, 20);
    run(50); QC(3,1,0); make(1, 100, 40);
    /* 다음에 바로 시작한 커피는 다시 다이얼을 봄. 다이얼이 잘못된 예약은 보통 */
    esp(); st(); in.strength = 0; esp(); in.strength = 3; run(47); to_step5(1, 1, 20); home(); run(50); make(1, 70, 20); esp(); make(1, 90, 20);
}
static void t_queue_blocked(void)
{
    /* 3분, 저절로 시작, 뒤의 것을 먼저 만들지 않음 */
    qidle(1, 2); in.tray_full = 1; run(50); QC(2,0,2); LT(0,1,0); run(1799); QC(2,0,2); st(); QC(2,0,0);
    qidle(1, 2); in.tray_full = 1; run(50 + 1799); in.tray_full = 0; st(); QC(3,1,1);
    qidle(1, 2); in.tray_full = 1; run(50 + 1799); in.tray_full = 0; esp(); QC(3,1,2);
    qidle(1, 2); in.grounds_present = 0; run(50 + 1799); hot(); QC(3,0,0); CK(o.service_state == 1);  /* 지운 주기부터 버튼을 받음 */
    qidle(1, 2); in.tray_full = 1; run(50 + 1799); in.tray_full = 0; in.tank_level_ml = 160; in.tank_present = 0; ame(); QC(2,0,0); LT(1,0,0);
    /* 원인이 바뀌거나 식어도 이어서 셈, 모두 풀리면 0부터 */
    qidle(1, 0); in.tray_full = 1; run(1000); in.tray_full = 0; in.tank_level_ml = 99; run(100); in.boiler_temp_dc = 870; run(749); QC(1,0,1); st(); QC(1,0,0);
    qidle(1, 0); in.tray_full = 1; run(1000); in.boiler_temp_dc = 870; run(5); in.tray_full = 0; st(); in.tray_full = 1; run(5);
    in.boiler_temp_dc = 930; run(1800); QC(2,0,1); st(); QC(2,0,0);
    /* 물이 모자란 아메리카노 */
    qidle(2, 1); in.tank_level_ml = 159; run(49); LT(0,0,0); st(); LT(1,0,0); QC(2,0,2); run(100); LT(1,0,0); in.tank_level_ml = 160; st(); LT(0,0,0); QC(3,2,1);
    qidle(2, 1); in.tank_level_ml = 159; run(60); LT(1,0,0); can(); LT(0,0,0);
    ready(); esp(); in.two_cup_sw = 1; ame(); in.two_cup_sw = 0; run(68); to_step5(1, 1, 20); home(); in.tank_level_ml = 319; run(60); QC(2,0,1); LT(1,0,0);
    in.tank_level_ml = 320; st(); QC(3,2,0);
    /* 예약할 때는 모자람 표시를 켜지 않음 */
    ready(); in.tank_level_ml = 120; esp(); ame(); QC(3,1,1); LT(0,0,0);
    /* 막힌 라떼는 그것만 지움. 다른 막힘이 겹쳐도 */
    qidle(3, 1); in.milk_present = 0; run(49); QC(2,0,2); st(); QC(3,1,0);
    qidle(3, 3); in.milk_present = 0; run(50); QC(2,0,0);
    qidle(3, 1); in.milk_present = 0; in.tray_full = 1; run(50); QC(2,0,1); run(1799); QC(2,0,1); st(); QC(2,0,0);
    qidle(3, 1); in.tray_full = 1; run(1000); in.milk_present = 0; st(); QC(2,0,1); run(848); QC(2,0,1); st(); QC(2,0,0);
    qidle(3, 0); in.milk_present = 0; run(49); esp(); QC(3,1,0);     /* 지워서 빈 주기의 버튼은 바로 시작 */
    /* 우유 세척이 필요해진 라떼 */
    milked(); run(5870); esp(); st(); lat(); run(67); to_step5(1, 1, 20); home(); CK(o.need_milk_clean == 0); run(50); CK(o.need_milk_clean == 1); QC(2,0,0);
    /* 찌꺼기통이 찬 채 끝남 */
    ready(); cups(9); esp(); st(); esp(); run(67); to_step5(1, 1, 20); home(); LT(0,0,1); run(60); QC(2,0,1);
    in.grounds_present = 0; run(50); in.grounds_present = 1; st(); QC(3,1,0);
}
static void t_queue_cool(void)
{
    qcool(1); esp(); QC(1,0,1); stm(); QC(1,0,1); SV(1,5,0,1,1,0); in.flow_dml = 5; run(100); QC(1,0,1);
    in.boiler_temp_dc = 950; st(); QC(3,1,0); CK(o.grinder_on && !o.pump_on && !o.service_state);
    qcool(1); in.boiler_temp_dc = 950; st(); QC(2,0,1); run(48); QC(2,0,1); st(); QC(3,1,0);    /* 5초는 라떼가 끝난 때부터 */
    qcool(1); in.flow_dml = 5; run(60); in.boiler_temp_dc = 870; st(); QC(1,0,1); in.boiler_temp_dc = 930; st(); QC(3,1,0);
    to_foam(); run(199); esp(); QC(1,0,1); SV(1,5,0,1,1,0);                  /* 라떼가 끝난 주기에 누름 */
    qcool(1); can(); stm(); SV(3,2,0,0,0,0);
    /* 세척이 먼저 */
    qcool(1); mcl(); in.flow_dml = 5; run(60); in.boiler_temp_dc = 950; st(); CK(o.milk_state == 3); esp(); QC(3,0,1); run(149); QC(2,0,1);
    run(49); QC(2,0,1); st(); QC(3,1,0);
}
static void t_queue_faults(void)
{
    /* 고장 정지: 남기고, 해제한 주기부터 5초. 고장 난 커피는 다시 만들지 않음 */
    ready(); esp(); ame(); trip(1451); FC(2); QC(1,0,1); esp(); QC(1,0,1); run(3000); QC(1,0,1);
    ackb(); QC(2,0,1); run(49); QC(2,0,1); st(); QC(3,2,0);
    qidle(1, 2); run(49); in.boiler_temp_dc = 1451; st(); FC(2); QC(1,0,2); can(); QC(1,0,0);
    qidle(1, 2); in.boiler_temp_dc = 1451; can(); FC(2); QC(1,0,0);
    qidle(1, 2); trip(0); power(); QC(0,0,0); st(); power(); QC(1,0,0);
    qidle(1, 0); trip(1451); in.boiler_temp_dc = 1200; ackb(); SV(1,5,0,1,1,0); QC(1,0,1); in.flow_dml = 5; run(80); in.boiler_temp_dc = 950; st(); QC(3,1,0);
    qidle(1, 0); in.tray_full = 1; run(1000); trip(0); ackb(); run(50 + 1799); QC(2,0,1); st(); QC(2,0,0);  /* 막힌 시간은 새로 */
    /* 급수 이상으로 끝난 커피 */
    to_brew(); esp(); run(28); st(); FC(3); QC(1,0,1);
    /* 걸림 */
    to_press(); esp(); stuck(1, 2); st(); JAM(2); QC(2,0,1); run(2500); esp(); QC(2,0,2); hot(); QC(3,0,2); CK(o.service_state == 1); st(); hot(); QC(2,0,2);
    stm(); CK(o.service_state == 2); ackb(); QC(3,0,2); CK(!o.fault_code); in.unit_at_home = 1; run(60); stm(); QC(2,0,2); run(49); QC(2,0,2); hot(); QC(3,1,1);
    to_press(); esp(); stuck(1, 2); st(); JAM(2); in.unit_at_home = 1; ackb(); QC(2,0,1); run(49); QC(2,0,1); st(); QC(3,1,0);
    to_press(); stuck(1, 1); esp(); JAM(2); QC(2,0,1);                  /* 걸려서 끝난 주기에 누름 */
    to_press(); esp(); stuck(1, 2); st(); in.btn_americano = 1; hot(); QC(2,0,2); in.btn_americano = 0; st(); in.btn_americano = 1; hot(); QC(3,0,2); in.btn_americano = 0;
    to_press(); esp(); stuck(1, 2); st(); dhold(30); CK(o.descale_state == 1); QC(3,0,0);
    to_press(); esp(); stuck(1, 2); st(); run(17998); QC(2,0,1); run(2); QC(0,0,0);  /* 자동 꺼짐은 셈 */
}
static void t_random(void)
{
    long n, seen[6] = {0}, nf[5] = {0}, full = 0, ames = 0, purges = 0, rinses = 0, rdone = 0, backs = 0, drops = 0;
    int pos = 0, temp = 900, i;
    int fault = 0, jam = 0;                          /* 고장 모형 */
    int tgt = 0, ticks = 0, end = 0;                 /* 유닛 이동 모형 */
    int dry = 0, rvol = 0, waits = 0, cnt = 0, out = 0;
    int resid = 0, powder = 0, debris = 0, dwait = 0; /* 압착 전 가루, 이번 잔의 가루, 압착된 찌꺼기 */
    int ground = 0, two = 0;
    struct { int d, two; } q[2]; int nq = 0, qblk = -1, closing = 0, pcan = 0, pb[4] = {0}; /* 커피 예약 모형 */
    long since = 99, qstart = 0, qlate = 0, qdrop = 0;
    long age = -1, foams = 0, washes = 0, dirty = 0; int fr = 0, wr = 0; /* 우유 모형 */
    ctrl_out_t p;
    srand(1); reset(900);
    for (n = 0; n < 4000000; n++) {
        int calm = (n / 20000) % 4 == 1, stuckm = (n / 5000) % 9 == 3, wl, tb, on, tf, press, pw, ack, newjam = 0, arrive, m, pj = jam, pf = fault, b[4], can1;
        static int pack, ppw;
        p = o;
        if (!stuckm) { if (p.unit_motor == 1 && pos < 30) pos++; if (p.unit_motor == 2 && pos > 0) pos--; }
        if (p.machine_state == 0 && rand() % 100 == 0) temp = 200 + rand() % 800;
        temp += p.heater_on ? rand() % 3 : -(rand() % 3);
        if (p.pump_on && p.valve_hot_water && temp > 900) temp -= 2;
        if (temp < 200) temp = 200;
        in.boiler_temp_dc = rand() % 20000 ? temp : rand() % 2 ? 1451 + rand() % 149 : rand() % 2 ? 0 : 1601;
        in.unit_at_home = pos == 0; in.unit_at_press = pos == 30;
        in.flow_dml = p.pump_on && (n / 7000) % 7 != 2 ? rand() % 5 : 0;
        in.btn_power = rand() % (calm ? 8000 : 1000) == 0; in.btn_espresso = rand() % 50 == 0;
        in.btn_hot_water = rand() % 300 == 0; in.btn_steam = rand() % 400 == 0;
        in.btn_americano = rand() % 60 == 0; in.btn_ack = rand() % 150 == 0;
        in.btn_latte = rand() % 60 == 0; in.btn_milk_clean = rand() % 300 == 0;
        in.btn_cancel = rand() % (calm ? 8000 : 700) == 0;
        if (rand() % (in.milk_present ? 3000 : 100) == 0) in.milk_present ^= 1;
        if (rand() % 500 == 0) in.strength = rand() % 5;
        if (rand() % 500 == 0) in.two_cup_sw = rand() % 2;
        if (rand() % (in.tank_present ? 3000 : 30) == 0) in.tank_present ^= 1;
        if (rand() % (in.tray_present ? 3000 : 30) == 0) in.tray_present ^= 1;
        if (rand() % (in.grounds_present ? 3000 : 60) == 0) in.grounds_present ^= 1;
        if (rand() % 1000 == 0) in.tray_full = rand() % 4 == 0;
        if (calm) in.tray_full = n % 4000 > 1500;     /* 예약이 3분 넘게 막히는 구간 */
        if (rand() % 1000 == 0) in.tank_level_ml = rand() % 5 ? 100 + rand() % 1700 : rand() % 100;
        pw = in.btn_power && !ppw; ack = in.btn_ack && !pack; ppw = in.btn_power; pack = in.btn_ack;
        b[1] = in.btn_espresso && !pb[1]; b[2] = in.btn_americano && !pb[2]; b[3] = in.btn_latte && !pb[3];
        can1 = in.btn_cancel && !pcan;
        pb[1] = in.btn_espresso; pb[2] = in.btn_americano; pb[3] = in.btn_latte; pcan = in.btn_cancel;
        if (n == 0) pw = ack = can1 = b[1] = b[2] = b[3] = 0;
        if (p.pump_on) dry = in.flow_dml ? 0 : dry + 1; else dry = 0;
        if (p.rinse_active && p.valve_brew) rvol += in.flow_dml;
        st();
        wl = !in.tank_present || in.tank_level_ml < 100; tb = !in.tray_present || in.tray_full;
        on = o.machine_state != 0; press = in.boiler_temp_dc;
        tf = press <= 0 || press > 1600 ? 1 : press > 1450 ? 2 : 0;
        if (in.grounds_present) { if (out >= 50) cnt = 0; out = 0; } else out++;
        if (in.unit_at_home) { drops += debris; debris = 0; }

        /* 고장 번호 */
        arrive = tgt && (tgt == 1 ? in.unit_at_press : in.unit_at_home);
        if (p.machine_state && !fault) {
            if (tf) fault = tf;
            else if (o.fault_code && o.fault_code != 4) { fault = o.fault_code; CK(fault == 3 && dry >= 30); } /* 3번은 아래에서 */
            if (tgt && ticks == 260 && !arrive) newjam = jam = 1;
            if (fault) { CK(!on || o.machine_state == 1); }
        } else if (!p.machine_state) {
            if (pw) { if (!fault) fault = tf; }
            else if (ack && fault == 3) fault = 0;
        } else if (!pw && ack && !(fault == 2 && !tf && press > 1300)) fault = tf;            /* 고장 정지: 해제 또는 번호 바뀜 */
        if (p.machine_state && !(p.fault_code && p.fault_code != 4) && !newjam && !fault && jam && ack && !pw) jam = 0;
        CK(o.fault_code == (on ? (fault ? fault : jam ? 4 : 0) : fault == 3 ? 3 : 0));
        CK(dry < 30 || !o.pump_on);
        if (dry >= 30 && in.tank_present && in.tray_present && !tb && !wl && !(p.rinse_active && rvol >= 300) && !D(p) && !(p.service_state == 1) && p.milk_state != 3)
            CK(fault);
        if (on && fault) {
            CK(o.machine_state == 1 && !o.heater_on && !o.grinder_on && !o.unit_motor && !o.pump_on && !o.valve_steam &&
               !o.service_state && !D(o) && !o.latte_active && !o.milk_state && !o.valve_milk && !o.rinse_active);
            nf[fault]++;
        } else nf[on && jam ? 4 : 0]++;

        /* 커피 예약 */
        {
#define KIND(x) ((x).latte_active ? 3 : (int)(x).drink_type)
#define USE(x) (KIND(x) || ((x).service_state >= 1 && (x).service_state <= 4) || (x).milk_state == 3)
            int d, started = KIND(o) && !KIND(p), idle, ready, other = p.machine_state == 2 && USE(o) && !KIND(o);
            since++; if (qblk >= 0) qblk++;
            if (can1) nq = 0;
            if (pw && p.machine_state && !(fault && !pf) && !newjam) { closing = 1; nq = 0; }
            if (!on) closing = nq = 0;
            if ((USE(p) && !USE(o)) || (pf && !fault) || (pj && !jam)) since = 0;
            idle = started || other || ((o.machine_state == 1 || o.machine_state == 2) && !o.service_state && !fault);
            ready = started || other || o.machine_state == 2;
            if (!idle || jam || !nq) qblk = -1;
            else if ((ready && since >= 50) || qblk >= 0) {
                int turn = ready && since >= 50, blk;
                while (turn && nq && q[0].d == 3 && (!in.milk_present || (age >= 0 ? age + 1 : 0) >= 6000)) { q[0] = q[1]; nq--; qdrop++; }
                blk = wl || tb || !in.grounds_present || cnt >= 10 || (nq && q[0].d == 2 && in.tank_level_ml < (q[0].two ? 320 : 160));
                if (!nq || !blk) qblk = -1;
                else if (qblk < 0) qblk = 0;
                else if (qblk >= 1800) { nq = 0; qblk = -1; qlate++; }
                if (nq && !blk && turn) {
                    CK(started && KIND(o) == q[0].d); two = q[0].two; q[0] = q[1]; nq--; started = 2; qstart++;
                }
            }
            if (started == 1) {     /* 버튼으로 바로 시작 */
                CK(p.machine_state == 2 && !nq && b[KIND(o)]); two = in.two_cup_sw; b[1] = b[2] = b[3] = 0;
            }
            if (on && !fault && !closing && (KIND(p) || KIND(o) || (nq && idle)))
                for (d = 1; d < 4; d++) if (b[d] && nq < 2) { q[nq].d = d; q[nq++].two = in.two_cup_sw; }
            CK(!other || !nq || jam);
            CK(o.queue_count == nq);
        }

        /* 커피가 고장으로 중단되면 유닛에 남은 것과 잔 수 */
        if (dwait) dwait--;
        if (D(p) && (newjam || (fault && !(p.fault_code % 4)))) {
            if ((powder || resid) && !in.unit_at_press) {
                if (newjam && !in.unit_at_home) { debris = 1; resid = powder = 0; } else resid = 1; }
            if (ground) { cnt += two ? 2 : 1; ground = 0; }
            if (!in.unit_at_home && pos != 0 && !powder && !resid && (p.valve_brew || debris)) debris = 1;
            if (p.valve_brew || (p.unit_motor == 0 && in.unit_at_press)) dwait = 20;
            CK(!D(o));
        }
        if (p.unit_motor == 1 && in.unit_at_press && D(p)) { if (resid || powder) debris = 1; resid = powder = 0; }

        /* 유닛 모터: 80 가고 10 빼기를 되풀이, 합계 260주기 */
        m = o.unit_motor;
        if (!on || jam || fault) { CK(!m); tgt = 0; }
        else if (tgt && !arrive && (m || end || (ticks % 90 >= 80 && (tgt == 1 ? in.unit_at_home : in.unit_at_press)))) {
            int back = ticks % 90 >= 80;
            if (!back) end = 0;
            if (back && (tgt == 1 ? in.unit_at_home : in.unit_at_press)) end = 1;
            if (in.tray_present && in.grounds_present) CK(m == (!back ? tgt : end ? 0 : 3 - tgt));
            if (!m && !end) tgt = 0;
            backs += back; ticks++;
            CK(ticks <= 260);
            if (!m && (!in.tray_present || !in.grounds_present) && (D(o) || debris)) tgt = 0;
        } else { tgt = m; ticks = m != 0; end = 0; }
        if (tgt && o.unit_motor && in.unit_at_home) CK(o.unit_motor == 1);
        if (debris && (!in.tray_present || !in.grounds_present)) CK(!m);
        if (debris && !D(o) && dwait) CK(!m);

        /* 표시등과 물 */
        CK((o.need_water || !(on && wl)) && (on || !o.need_water) && o.need_tray == (on && tb));
        CK(!(o.service_state == 5 && o.pump_on && (wl || tb)));
        CK(!(o.service_state == 1 && (!in.tank_present || !in.tray_present)));
        CK(!(o.grinder_on || (o.valve_brew && !o.rinse_active)) || (in.tank_present && in.tray_present && in.grounds_present));
        /* 헹굼 */
        if (o.rinse_active) {
            CK(o.machine_state == 3 && !o.service_state && !o.valve_hot_water && in.tank_present && in.tray_present && !jam);
            CK(o.valve_brew ? !p.rinse_active || !p.valve_brew || rvol < 300 : !in.unit_at_home);
            if (!p.rinse_active) { rinses++; CK(!wl && !tb); }
        } else if (p.rinse_active && rvol >= 300 && !fault) rdone++;
        if (!o.rinse_active || !o.valve_brew || !p.rinse_active) rvol = 0;
        waits = o.machine_state == 3 && !o.service_state && !o.rinse_active && !D(o) && !o.latte_active && !o.milk_state ? waits + 1 : 0;
        CK(waits <= 600 && (!waits || !o.pump_on));
        /* 커피 */
        if (!D(p) && D(o)) {
            CK(p.machine_state && !wl && !tb && in.grounds_present && cnt < 10 && !jam);
            CK(D(o) != 2 || in.tank_level_ml >= (two ? 320 : 160));
            CK(!ground); purges += resid; }
        CK(!D(o) || (o.machine_state == 3 && !o.service_state && !o.rinse_active));
        CK(!(o.valve_hot_water && !o.service_state) || o.milk_state == 3 || (D(o) == 2 && in.tank_present && in.tray_present && in.grounds_present));
        ames += D(o) == 2 && o.valve_hot_water;
        if (o.grinder_on) { powder++; ground = 1; CK(!resid && !debris && powder <= 100); }
        if (ground && in.unit_at_home && !powder) { cnt += two ? 2 : 1; ground = 0; }
        /* 통이 빠진 채 분쇄 단계에 들어가 끝난 드문 잔은 바깥에서 구별하지 못하므로 맞춰 준다. */
        if (on && o.need_grounds != (cnt >= 10)) { static int adj; CK(++adj < 8); ctrl_init(); reset(900); pos = 0; cnt = out = resid = powder = debris = ground = fault = jam = tgt = dry = rvol = waits = dwait = fr = wr = 0; age = -1; ppw = pack = 0;
            nq = closing = 0; qblk = -1; pcan = in.btn_cancel; continue; }
        full += o.need_grounds;
        CK(o.pump_on == o.valve_brew + o.valve_hot_water);
        CK(o.valve_steam == (o.service_state == 4 || (o.milk_state == 2 && o.valve_milk)));
        /* 우유: 거품 200(+30+200), 세척 150주기, 경과 시간과 세척 표시 */
        if (age >= 0) age++;
        if (p.milk_state == 3 && wr == 150) { age = -1; washes++; CK(o.milk_state != 3); }
        if (p.milk_state == 2 && o.milk_state != 2) { age = 0; foams += fr == (two ? 430 : 200); }
        wr = o.milk_state == 3 ? wr + 1 : 0; fr = o.milk_state == 2 ? fr + 1 : 0;
        CK(fr <= (two ? 430 : 200));
        CK(o.valve_milk == (o.milk_state == 3 || (fr && (fr <= 200 || fr > 230))));
        CK(!o.milk_state || (o.machine_state == 3 && !o.service_state && !o.drink_type && o.latte_active == (o.milk_state != 3)));
        CK(o.milk_state != 3 || (o.valve_hot_water && in.tank_present && in.tray_present));
        CK(o.milk_state == 0 || o.milk_state == 3 || (in.milk_present && !o.pump_on));
        CK(o.need_milk_clean == (on && !o.latte_active && age >= 6000)); dirty += o.need_milk_clean;
        CK(!(o.latte_active && !p.latte_active) || (in.milk_present && age < 6000));
        CK(!(o.milk_state == 1 && !p.latte_active));
        CK(o.service_state == 0 || o.machine_state == (o.service_state == 5 ? 1 : 3));
        CK(o.service_state != 5 || (!o.heater_on && temp > 950));
        seen[o.service_state]++;
        CK(!o.valve_brew || o.rinse_active || in.unit_at_press);
        CK(!o.grinder_on || (o.machine_state == 3 && in.unit_at_home));
        CK(!o.heater_on || press < (o.service_state >= 2 || o.milk_state % 3 ? 1300 : 930));
        CK(on || !(o.heater_on | o.grinder_on | o.unit_motor | o.pump_on | o.valve_steam | o.machine_state));
        if (fails > 10) { printf("n=%ld\n", n); return; }
    }
    for (i = 0; i < 6; i++) CK(seen[i] > 1000);
    for (i = 0; i < 5; i++) CK(nf[i] > 1000);
    CK(full > 1000); CK(ames > 1000); CK(purges > 5); CK(rinses > 200); CK(rdone > 100); CK(backs > 100); CK(drops > 50);
    printf("random: foams %ld washes %ld dirty %ld\n", foams, washes, dirty);
    printf("queue: starts %ld timeouts %ld dropped %ld\n", qstart, qlate, qdrop);
    CK(qstart > 200 && qlate > 20 && qdrop > 20);
    CK(foams > 20); CK(washes > 50); CK(dirty > 1000);
}
/* ---- 요청 8 ---- */
/* 절전, 준비, 유닛 원위치, 히터가 켜진 채 */
static void sready(void) { ready(); in.milk_present = in.power_save_sw = 1; in.boiler_temp_dc = 900; run(3); PW(2,1,0,0,0); }
/* 커피 버튼을 받은 주기부터 압력 빼기의 첫 주기까지. 히터 판단은 늘 켬 */
static void sbrew(void)
{
    PW(3,0,0,0,0); run(9); PW(3,0,0,0,0); st(); PW(3,0,1,0,0); run(69); PW(3,0,1,0,0);
    st(); PW(3,0,0,1,0); in.unit_at_home = 0; run(5); in.unit_at_press = 1; st(); PW(3,1,0,0,1);
    in.flow_dml = 20; run(20); in.flow_dml = 0; PW(3,1,0,0,0);
}
static void slat(void) { sready(); lat(); sbrew(); run(19); PW(3,1,0,0,0); CK(o.latte_active && !o.milk_state); }
static void sfoam(void)
{
    slat(); st(); MK(3,1,1,1,0,0,0); CK(!o.unit_motor); in.boiler_temp_dc = 1300; st(); MK(3,1,2,0,1,1,0); CK(!o.unit_motor);
}
static void t_save_cup(void)
{
    int i;
    /* 스위치가 꺼져 있어도 합계는 냄 */
    ready(); PW(2,0,0,0,0); in.boiler_temp_dc = 900; in.unit_at_home = 0; st(); PW(2,1,0,2,0); in.unit_at_home = 1; esp(); PW(3,1,1,0,0);
    reset(900); in.unit_at_home = 0; in.power_save_sw = 1; st(); PW(0,0,0,0,0); power(); PW(1,0,0,2,0);  /* 이미 꺼져 있었으면 바로 */
    in.unit_at_home = 1; st(); PW(1,1,0,0,0); in.unit_at_home = 0;
    for (i = 0; i < 10; i++) { st(); PW(1,0,0,0,0); }
    stuck(2, 0); st(); JAM(1); PW(1,1,0,0,0); ackb(); PW(1,0,0,0,0); run(9); PW(1,0,0,0,0); st(); PW(1,0,0,2,0);
    /* 한 잔 */
    sready(); esp(); sbrew(); run(19); PW(3,1,0,0,0); st(); PW(3,0,0,0,0); run(9); PW(3,0,0,0,0); st(); PW(3,0,0,2,0);
    in.unit_at_press = 0; run(5); home(); PW(2,1,0,0,0);
    /* 대기 중 도착, 아메리카노 온수는 바로 */
    sready(); esp(); sbrew(); run(20); PW(3,0,0,0,0); home(); PW(2,1,0,0,0);
    sready(); ame(); sbrew(); run(20); PW(3,0,0,0,1); CK(o.valve_hot_water); in.flow_dml = 1; run(9); PW(3,0,0,0,1); st(); PW(3,0,0,2,1); home(); PW(3,1,0,0,1);
    /* 히터가 이미 꺼져 있었으면 기다리지 않음. 9주기면 1주기 더 */
    ready(); in.power_save_sw = 1; run(10); esp(); PW(3,0,1,0,0);
    sready(); in.boiler_temp_dc = 930; run(9); esp(); PW(3,0,0,0,0); st(); PW(3,0,1,0,0);
    sready(); in.boiler_temp_dc = 930; run(10); esp(); PW(3,0,1,0,0);
    /* 유지 구간: 꺼 둔 동안에도 판단은 유지 */
    sready(); in.boiler_temp_dc = 925; in.unit_at_home = 0; run(15); PW(2,0,0,2,0); in.unit_at_home = 1; st(); PW(2,1,0,0,0);
    in.boiler_temp_dc = 930; st(); in.boiler_temp_dc = 925; in.unit_at_home = 0; run(15); in.unit_at_home = 1; st(); PW(2,0,0,0,0);
    /* 농도는 그라인더가 처음 도는 주기의 값 */
    sready(); in.strength = 1; esp(); run(9); in.strength = 3; st(); PW(3,0,1,0,0); in.strength = 1; run(89); PW(3,0,1,0,0); st(); PW(3,0,0,1,0);
    /* 유닛이 돌아온 뒤에는 히터가 이미 꺼져 있어 바로 분쇄 */
    sready(); in.unit_at_home = 0; esp(); run(12); PW(3,0,0,2,0); in.unit_at_home = 1; st(); PW(3,0,1,0,0);
    /* 분쇄 직전의 대기: 물통이 빠지면 바로 끝, 세지 않음, 가루 없음 */
    ready(); cups(9); in.power_save_sw = 1; in.boiler_temp_dc = 900; run(3); esp(); run(5); in.tank_present = 0; st(); PW(2,1,0,0,0); LT(1,0,0);
    in.tank_present = 1; esp(); run(5); trip(1451); FC(2); LT(0,0,0); ackb(); PW(2,1,0,0,0); run(3); esp(); run(10); PW(3,0,1,0,0);
    /* 대기 중 통이 빠지면 0단계에 머묾. 히터가 오래 꺼져 있어도 같음 */
    sready(); esp(); run(5); in.tray_present = 0; st(); PW(3,1,0,0,0); run(50); PW(3,1,0,0,0); in.tray_present = 1; st(); PW(3,0,0,0,0); run(9); PW(3,0,0,0,0); st(); PW(3,0,1,0,0);
    sready(); esp(); run(5); in.tray_present = 0; in.boiler_temp_dc = 930; run(50); in.tank_present = 0; st(); PW(2,0,0,0,0);
    /* 분쇄와 압착 도중 통이 빠짐: 돌린 주기만 셈 */
    sready(); esp(); run(39); PW(3,0,1,0,0); in.grounds_present = 0; st(); PW(3,1,0,0,0); run(20); in.grounds_present = 1; st(); PW(3,0,0,0,0); run(9); PW(3,0,0,0,0);
    st(); PW(3,0,1,0,0); run(39); PW(3,0,1,0,0); st(); PW(3,0,0,1,0);
    in.unit_at_home = 0; run(70); in.tray_present = 0; run(3); PW(3,1,0,0,0); in.tray_present = 1; run(10); PW(3,0,0,0,0); stuck(1, 0); st(); JAM(2); PW(2,1,0,0,0);
    /* 남은 가루 비우기: 대기는 압착에서. 비운 뒤 바로 분쇄 */
    residue(); in.power_save_sw = 1; in.boiler_temp_dc = 900; run(3); esp(); PW(3,0,0,0,0); run(9); PW(3,0,0,0,0); st(); PW(3,0,0,1,0);
    in.unit_at_home = 0; in.unit_at_press = 1; st(); PW(3,1,0,0,0); run(19); PW(3,1,0,0,0); st(); PW(3,0,0,0,0); in.unit_at_press = 0;
    run(10); PW(3,0,0,2,0); home(); PW(3,0,1,0,0);
    /* 비운 뒤의 대기에서 취소 */
    residue(); in.power_save_sw = 1; in.boiler_temp_dc = 900; run(3); esp(); run(10); in.unit_at_home = 0; in.unit_at_press = 1; st(); run(20); in.unit_at_press = 0;
    run(3); home(); PW(3,0,0,0,0); in.tank_present = 0; st(); PW(2,1,0,0,0); in.tank_present = 1; esp(); run(10); PW(3,0,1,0,0);
    /* 스팀 중 유닛 이동, 헹굼, 끄기 */
    sready(); stm(); SV(3,2,1,0,0,0); in.unit_at_home = 0; st(); SV(3,2,0,0,0,0); run(10); CK(o.unit_motor == 2 && o.load_w == 200); home(); SV(3,2,1,0,0,0);
    sready(); in.unit_at_home = 0; st(); PW(2,0,0,0,0); power(); PW(0,0,0,0,0);
    /* 히터 연속 가동은 절전 때문에 꺼도 새로 셈 */
    sready(); run(2000); in.unit_at_home = 0; st(); home(); run(2999); PW(2,1,0,0,0); st(); FC(1); CK(!o.load_w);
}
static void t_save_switch(void)
{
    /* 켬: 돌던 모터는 이어 돌고 히터만 끔. 새 모터는 대기 */
    sready(); in.power_save_sw = 0; esp(); PW(3,1,1,0,0); run(30); in.power_save_sw = 1; st(); PW(3,0,1,0,0); run(38); PW(3,0,1,0,0); st(); PW(3,0,0,1,0);
    sready(); in.power_save_sw = 0; esp(); run(69); PW(3,1,1,0,0); in.power_save_sw = 1; st(); PW(3,0,0,0,0); run(9); PW(3,0,0,0,0); st(); PW(3,0,0,1,0);
    /* 끔: 바로 돌고 히터도 켬 */
    sready(); esp(); run(4); in.power_save_sw = 0; st(); PW(3,1,1,0,0); in.power_save_sw = 1; st(); PW(3,0,1,0,0);
    sready(); in.unit_at_home = 0; run(4); PW(2,0,0,0,0); in.power_save_sw = 0; st(); PW(2,1,0,2,0);
    /* 되빼는 방향 전환은 이어서 도는 것 */
    in.power_save_sw = 1; stuck(2, 1); st(); JAM(2);
    /* 되빼다가 끝에서 멈춘 동안 켬: 히터는 끄고, 다시 보낼 때 대기 */
    sready(); in.power_save_sw = 0; in.unit_at_home = 0; run(82); CK(o.unit_motor == 1); in.unit_at_press = 1; run(6); PW(2,1,0,0,0);
    in.power_save_sw = 1; run(2); PW(2,0,0,0,0); run(7); PW(2,0,0,0,0); st(); PW(2,0,0,0,0); st(); PW(2,0,0,2,0); in.unit_at_press = 0; run(79); PW(2,0,0,2,0); st(); PW(2,0,0,1,0);
}
static void t_save_latte(void)
{
    /* 거품 먼저, 유닛은 나중 */
    sfoam(); esp(); stm(); in.tank_present = in.tray_present = 0; run(196); in.tank_present = in.tray_present = 1; st(); MK(3,1,2,0,1,1,0); CK(!o.unit_motor);
    st(); MK(3,1,0,0,0,0,0); CK(o.unit_motor == 2); in.unit_at_press = 0; in.milk_present = 0; in.tank_present = 0; run(5); MK(3,1,0,0,0,0,0); in.tank_present = 1;
    st(); LT(0,0,0); home(); SV(1,5,0,1,1,0); CK(!o.latte_active);
    /* 히터가 켜진 채 거품이 끝나면 대기. 스팀 유지 구간이어도 끔 */
    sfoam(); in.boiler_temp_dc = 1200; run(199); MK(3,1,2,1,1,1,0); st(); PW(3,0,0,0,0); CK(o.latte_active && !o.milk_state); run(9); PW(3,0,0,0,0); st(); PW(3,0,0,2,0);
    in.boiler_temp_dc = 870; home(); PW(1,1,0,0,0); CK(!o.latte_active);
    /* 통이 빠지면 5단계에서 멈춤 */
    sfoam(); run(200); in.grounds_present = 0; st(); PW(3,0,0,0,0); run(50); in.grounds_present = 1; st(); PW(3,0,0,2,0);
    /* 우유통: 6단계가 되는 주기, 6, 7단계 */
    slat(); in.milk_present = 0; st(); MK(3,1,0,0,0,0,0); run(9); PW(3,0,0,0,0); st(); PW(3,0,0,2,0); in.milk_present = 1; run(5); PW(3,0,0,2,0); home(); PW(2,1,0,0,0);
    slat(); st(); in.milk_present = 0; in.boiler_temp_dc = 1300; st(); MK(3,1,0,0,0,0,0); home(); SV(1,5,0,1,1,0);
    sfoam(); in.milk_present = 0; st(); MK(3,1,0,0,0,0,0);
    /* 순서는 압력 빼기가 끝난 주기의 스위치로 정함 */
    slat(); in.power_save_sw = 0; st(); PW(3,1,0,2,0); CK(!o.milk_state); in.power_save_sw = 1; st(); PW(3,0,0,2,0); in.unit_at_press = 0; home(); MK(3,1,1,1,0,0,0);
    sfoam(); in.power_save_sw = 0; run(199); MK(3,1,2,0,1,1,0); CK(!o.unit_motor); st(); MK(3,1,0,0,0,0,0); CK(o.unit_motor == 2);
    /* 추출 중 취소된 라떼는 바로 원위치 */
    slat(); sready(); lat(); run(80); in.unit_at_home = 0; in.unit_at_press = 1; st(); in.tank_present = 0; st(); run(20); PW(3,0,0,0,0); CK(!o.milk_state); run(10); PW(3,0,0,2,0);
    /* 끄기 예약: 유닛이 돌아온 뒤 식히고 헹굼 */
    sfoam(); power(); run(199); PW(3,0,0,2,0); in.unit_at_press = 0; home(); RN(1,5,0,0,0,1); in.boiler_temp_dc = 950; st(); rinse(0);
    /* 고장: 떨어질 찌꺼기가 있으므로 통이 있어야 돌리고, 20주기를 더 기다리지 않음 */
    sfoam(); trip(1451); FC(2); in.tray_present = 0; ackb(); SV(1,5,0,0,0,0); run(20); CK(!o.unit_motor); in.tray_present = 1; st(); CK(o.unit_motor == 2);
    sfoam(); run(9); trip(1451); ackb(); CK(o.unit_motor == 2);
    sfoam(); run(205); trip(1451); FC(2); in.grounds_present = 0; ackb(); CK(!o.unit_motor); in.grounds_present = 1; st(); CK(o.unit_motor == 2);
    /* 잔 수는 원위치에 왔을 때나 고장 때 */
    ready(); cups(9); in.milk_present = in.power_save_sw = 1; in.boiler_temp_dc = 900; run(3); lat(); sbrew(); run(20); LT(0,0,0); trip(1451); FC(2); LT(0,0,1);
    ready(); cups(9); in.milk_present = in.power_save_sw = 1; in.boiler_temp_dc = 900; run(3); lat(); sbrew(); run(20); in.boiler_temp_dc = 1300; run(201); LT(0,0,0); home(); LT(0,0,1);
    /* 걸림: 온도 기준은 스팀 끝내기와 같음 */
    sfoam(); run(200); in.unit_at_press = 0; stuck(2, 1); st(); CK(o.fault_code == 4 && !o.latte_active); SV(1,5,0,1,1,0);
    sfoam(); power(); run(199); in.unit_at_press = 0; stuck(2, 1); st(); OUT(0,0,0,0,0);
    /* 세척 경과 시간은 라떼가 끝난 때부터 */
    sfoam(); run(200); in.tray_present = 0; run(7000); CK(!o.need_milk_clean); in.tray_present = 1; st(); in.boiler_temp_dc = 930; home(); CK(!o.latte_active);
    run(5999); CK(!o.need_milk_clean); st(); CK(o.need_milk_clean);
    sfoam(); run(205); trip(1451); run(5999); CK(!o.need_milk_clean); st(); CK(o.need_milk_clean);
}
/* 임의 입력에서 전력 합계, 1초 간격, 기다리지 않아도 될 때 기다리지 않는지 확인 */
static void t_save_random(void)
{
    long n, starts = 0, lates = 0, foams = 0, both = 0; int pos = 0, temp = 900, off = 10, idle = 0, since = 99; ctrl_out_t p;
    srand(8); reset(900);
    for (n = 0; n < 3000000; n++) {
        int stuckm = (n / 5000) % 9 == 3, m;
        p = o;
        if (!stuckm) { if (p.unit_motor == 1 && pos < 30) pos++; if (p.unit_motor == 2 && pos > 0) pos--; }
        temp += p.heater_on ? rand() % 5 : -(rand() % 3); if (p.pump_on && p.valve_hot_water && temp > 900) temp -= 2; if (temp < 200) temp = 200;
        in.boiler_temp_dc = rand() % 20000 ? temp : 1500;
        in.unit_at_home = pos == 0; in.unit_at_press = pos == 30; in.flow_dml = p.pump_on ? rand() % 9 : 0;
        in.btn_power = rand() % (p.machine_state ? 4000 : 20) == 0; in.btn_espresso = rand() % 90 == 0; in.btn_americano = rand() % 90 == 0;
        in.btn_latte = rand() % 40 == 0; in.btn_hot_water = rand() % 500 == 0; in.btn_steam = rand() % 700 == 0;
        in.btn_milk_clean = rand() % 200 == 0; in.btn_ack = rand() % 100 == 0;
        in.milk_present = rand() % 5000 != 0; in.two_cup_sw = rand() % 4 == 0; in.strength = rand() % 5;
        if (rand() % (in.tank_present ? 3000 : 30) == 0) in.tank_present ^= 1;
        if (rand() % (in.tray_present ? 2000 : 30) == 0) in.tray_present ^= 1;
        if (rand() % (in.grounds_present ? 2000 : 80) == 0) in.grounds_present ^= 1;
        if (rand() % (in.power_save_sw ? 3000 : 1000) == 0) in.power_save_sw ^= 1;
        st(); m = o.unit_motor != 0;
        since = o.fault_code && !p.fault_code ? 0 : since + 1;     /* 고장이 판정된 뒤의 주기 수 */
        CK(o.load_w == 1300 * o.heater_on + 250 * o.grinder_on + 200 * m + 60 * o.pump_on);
        CK(!(o.grinder_on && m));
        if (in.power_save_sw) {
            CK(o.load_w <= 1360 && !(o.heater_on && (m || o.grinder_on)));
            if ((o.grinder_on && !p.grinder_on) || (m && !p.unit_motor)) { starts++; CK(off >= 10); lates += off == 10 && p.machine_state != 0; }
            /* 유닛이 원위치에 없으면 히터를 끔. 고장 뒤 압력을 빼는 20주기(6.3절)는 제외 */
            if (since >= 20 && (o.machine_state == 2 || o.machine_state == 3) && !o.drink_type && !o.latte_active && !in.unit_at_home && !o.fault_code) CK(!o.heater_on || !in.tray_present || !in.grounds_present);
        } else both += o.heater_on && (m || o.grinder_on);
        /* 커피 중에 아무 일도 없는 시간은 압력 빼기나 대기뿐 */
        idle = (o.drink_type || (o.latte_active && !o.milk_state)) && !o.load_w && in.tray_present && in.grounds_present ? idle + 1 : 0;
        CK(idle <= 31);
        foams += p.latte_active && p.milk_state == 2 && !o.milk_state && o.latte_active && !in.unit_at_home;
        off = o.heater_on ? 0 : off + 1;
        if (fails > 10) { printf("n=%ld\n", n); return; }
    }
    printf("save random: starts %ld at-limit %ld foam-first %ld both(off) %ld\n", starts, lates, foams, both);
    CK(starts > 1000 && lates > 500 && foams > 50 && both > 1000);
}
/* ---- 요청 9: 석회 제거 ---- */
/* DS: 상태, descale_state, 히터, 온수 쪽 물. 다른 물길과 표시는 모두 0 */
#define DS(st,d,h,w) CK(o.machine_state==(st) && o.descale_state==(d) && o.heater_on==(h) && \
    o.valve_hot_water==(w) && o.pump_on==(w) && !o.valve_brew && !o.valve_steam && !o.valve_milk && \
    !o.grinder_on && !o.service_state && !o.drink_type && !o.milk_state && !o.rinse_active && !o.latte_active)
static void dhold(int n) { in.btn_descale = 1; run(n); in.btn_descale = 0; }
static void dstart(void) { ready(); dhold(29); DS(2,0,0,0); in.btn_descale = 1; st(); in.btn_descale = 0; DS(3,1,0,1); in.boiler_temp_dc = 590; }
static void dose(void) { in.flow_dml = 20; run(49); DS(3,1,0,1); st(); DS(3,2,0,0); in.flow_dml = 0; }  /* 물이 막 나오기 시작한 때부터 */
static void to_soak4(void) { int i; dstart(); for (i = 0; i < 3; i++) { dose(); run(2999); DS(3,2,0,0); st(); DS(3,1,0,1); } dose(); }
static void to_fresh(void) { to_soak4(); run(2999); DS(3,2,0,0); st(); DS(3,3,0,0); }
static void swap(void) { in.tank_present = 0; st(); DS(3,3,0,0); in.tank_present = 1; st(); DS(3,4,0,1); }
static void to_drinse(void) { to_fresh(); swap(); }
static void drinse(void) { in.flow_dml = 20; run(149); DS(3,4,0,1); st(); in.flow_dml = 0; }
static void t_descale_start(void)
{
    /* 한 번 누름에 한 번, 연속 30주기 */
    ready(); dhold(29); st(); dhold(29); DS(2,0,0,0); st();
    in.tank_level_ml = 99; in.btn_descale = 1; run(30); DS(2,0,0,0); in.tank_level_ml = 1000; run(60); DS(2,0,0,0); in.btn_descale = 0; st();
    in.tank_level_ml = 100; dhold(30); DS(3,1,0,1);
    ready(); in.tray_full = 1; dhold(30); DS(2,0,0,0);
    ready(); in.grounds_present = 0; dhold(30); DS(3,1,0,1);
    /* 준비 전부터 누른 것, 도중에 다른 동작을 한 것은 세지 않음 */
    reset(900); power(); in.btn_descale = 1; run(5); in.boiler_temp_dc = 930; st(); OUT(2,0,0,0,0); run(100); DS(2,0,0,0);
    ready(); in.btn_descale = 1; run(10); hot(); st(); hot(); run(60); DS(2,0,0,0);
    ready(); in.btn_descale = 1; run(29); esp(); CK(o.drink_type == 1 && !o.descale_state);
    /* 켤 때 이미 눌려 있던 버튼 */
    ready(); in.btn_descale = 1; ctrl_init(); st(); power(); run(100); DS(2,0,0,0);
}
static void t_descale_run(void)
{
    to_fresh();
    in.tank_level_ml = 50; run(3); in.tank_level_ml = 1800; run(5); DS(3,3,0,0);       /* 빼지 않고 부음 */
    in.tank_present = 0; st(); in.tank_present = 1; in.tank_level_ml = 99; run(3); DS(3,3,0,0);
    in.tank_level_ml = 100; in.tray_full = 1; st(); DS(3,3,0,0); in.tray_full = 0; st(); DS(3,4,0,1);
    in.tray_full = 1; in.grounds_present = 0; drinse(); DS(1,0,1,0); in.tray_full = 0; in.grounds_present = 1;
    in.boiler_temp_dc = 929; st(); OUT(1,1,0,0,0); in.boiler_temp_dc = 930; st(); OUT(2,0,0,0,0); esp(); CK(o.grinder_on);
    /* 끝나는 주기의 온도 */
    to_drinse(); in.boiler_temp_dc = 880; drinse(); DS(2,0,1,0);
    to_drinse(); in.boiler_temp_dc = 879; drinse(); DS(1,0,1,0);
    to_drinse(); in.boiler_temp_dc = 951; drinse(); SV(1,5,0,1,1,0);
    /* 히터 60/58도, 버튼 무시 */
    dstart(); in.boiler_temp_dc = 580; st(); DS(3,1,0,1); in.boiler_temp_dc = 579; st(); DS(3,1,1,1); in.boiler_temp_dc = 599; st(); DS(3,1,1,1); in.boiler_temp_dc = 600; st(); DS(3,1,0,1);
    power(); esp(); ame(); lat(); hot(); stm(); mcl(); in.flow_dml = 1; dhold(31); DS(3,1,0,1); in.flow_dml = 0;
    /* 끝나는 주기의 전원 버튼도 무시 */
    to_drinse(); in.flow_dml = 20; run(149); power(); DS(1,0,1,0); run(5); CK(o.machine_state == 1);
    /* 끝난 주기부터 30분 뒤 자동 꺼짐 */
    in.flow_dml = 0; in.boiler_temp_dc = 930; run(17999 - 5); CK(o.machine_state == 2); st(); CK(o.machine_state == 0);
    /* 네 번째를 담그는 동안 뺀 것은 새 물이 아님. 3이 된 주기에 빠져 있으면 됨 */
    to_soak4(); in.tank_present = 0; run(10); in.tank_present = 1; run(2990); DS(3,3,0,0); run(5); DS(3,3,0,0);
    to_soak4(); in.tank_present = 0; run(3000); DS(3,3,0,0); in.tank_present = 1; st(); DS(3,4,0,1);
}
static void t_descale_hold(void)
{
    int i, k;
    /* 멈춘 주기의 유량도 더하고, 남은 양부터 이어서 */
    dstart(); in.flow_dml = 20; run(20); in.tray_present = 0; st(); DS(3,1,0,0); in.flow_dml = 0; run(100); DS(3,1,0,0);
    in.tray_present = 1; st(); DS(3,1,0,1); in.flow_dml = 20; run(28); DS(3,1,0,1); st(); DS(3,2,0,0);
    /* 멈추는 주기에 목표량이 됨 */
    in.flow_dml = 0; dstart(); in.flow_dml = 20; run(49); in.tank_present = 0; st(); DS(3,2,0,0);
    /* 멈춤이 급수 이상보다 앞섬 */
    dstart(); run(29); in.tank_level_ml = 99; st(); DS(3,1,0,0); CK(!o.fault_code && o.need_water); run(50); in.tank_level_ml = 100; st(); DS(3,1,0,1); run(29); DS(3,1,0,1); st(); FC(3);
    /* 요청 9 신고 1: 내보내는 중에 물받이가 가득 차거나 물이 모자라면 멈추고, 풀리면 남은 양부터 이어서 */
    for (i = 0; i < 2; i++) {
        dstart(); in.flow_dml = 20; run(20); if (i) in.tank_level_ml = 99; else in.tray_full = 1;
        st(); DS(3,1,0,0); CK(i ? o.need_water : o.need_tray); in.flow_dml = 0; for (k = 0; k < 500; k++) { st(); DS(3,1,0,0); }
        in.tank_level_ml = 100; in.tray_full = 0; st(); DS(3,1,0,1); in.flow_dml = 20; run(28); DS(3,1,0,1); st(); DS(3,2,0,0); in.flow_dml = 0;
    }
    /* 목표량이 된 주기의 만수, 회차를 시작할 때의 만수, 급수 이상과 겹친 만수 */
    dstart(); in.flow_dml = 20; run(49); in.tray_full = 1; st(); DS(3,2,0,0); in.flow_dml = 0; run(3000); DS(3,1,0,0); in.tray_full = 0; st(); DS(3,1,0,1);
    run(29); in.tray_full = 1; st(); DS(3,1,0,0); CK(!o.fault_code);
    /* 고장을 해제했을 때 만수, 만수인 채 30분 */
    trip(1451); FC(2); ackb(); DS(3,1,0,0); run(17999); DS(3,1,0,0); st(); DS(0,0,0,0);
    /* 헹굼도 이어서 */
    to_drinse(); in.flow_dml = 20; run(99); in.tank_level_ml = 99; st(); DS(3,4,0,0); in.flow_dml = 0; run(9); in.tank_level_ml = 100; st(); DS(3,4,0,1); in.flow_dml = 20; run(49); DS(3,4,0,1); st(); DS(1,0,1,0);
    in.flow_dml = 0;
}
static void t_descale_timeout(void)
{
    /* 추출한 뒤에도 헹구지 않고 꺼짐, 켜면 이어서 */
    ready(); cup(); dhold(30); DS(3,1,0,1); in.boiler_temp_dc = 590;
    in.tray_present = 0; st(); DS(3,1,0,0); run(17999); DS(3,1,0,0); in.tray_present = 1; st(); DS(0,0,0,0);
    in.boiler_temp_dc = 960; power(); DS(3,1,0,1);
    to_fresh(); in.tank_present = 0; run(17999); DS(3,3,0,0); in.tank_present = 1; st(); DS(0,0,0,0);
    /* 꺼지면 물통을 뺀 기억을 지움 */
    in.boiler_temp_dc = 590; power(); run(3); DS(3,3,0,0); swap();
    /* 다시 켠 뒤 93도가 된 적이 없으면 93도가 기준. 켜기 헹굼은 그 뒤에 */
    in.boiler_temp_dc = 900; drinse(); DS(1,0,1,0); in.boiler_temp_dc = 930; st(); RN(3,0,1,0,1,0);
    /* 멈춤이 풀리면 30분을 새로 셈 */
    dstart(); in.tray_present = 0; run(17999); in.tray_present = 1; st(); DS(3,1,0,1); in.tray_present = 0; run(18000); DS(3,1,0,0); st(); DS(0,0,0,0);
}
static void t_descale_faults(void)
{
    /* 담근 시간은 멈췄다가 이어서 */
    dstart(); dose(); run(999); trip(1451); FC(2); CK(!o.descale_state); run(5000); ackb(); DS(3,2,0,0); run(1999); DS(3,2,0,0); st(); DS(3,1,0,1);
    /* 판정된 주기의 유량도 더함: 채웠으면 해제한 주기에 다음으로 */
    dstart(); in.flow_dml = 20; run(49); trip(1451); FC(2); in.flow_dml = 0; ackb(); DS(3,2,0,0);
    /* 고장 정지에서 끄고 켜도 고장과 잠금이 남음. 뜨거워도 식히지 않음 */
    dstart(); in.flow_dml = 20; run(10); in.flow_dml = 0; run(29); DS(3,1,0,1); st(); FC(3); power(); CK(!o.machine_state && o.fault_code == 3); st(); power(); FC(3);
    in.boiler_temp_dc = 960; ackb(); DS(3,1,0,1); in.boiler_temp_dc = 590; in.flow_dml = 20; run(39); DS(3,1,0,1); st(); DS(3,2,0,0); in.flow_dml = 0;
    /* 꺼짐에서 해제하고 켜면 바로 이어서 */
    dstart(); run(30); FC(3); power(); ackb(); CK(!o.fault_code); power(); DS(3,1,0,1);
    /* 새 물을 기다리다 고장: 뺀 기억을 지움 */
    to_fresh(); in.tank_present = 0; st(); trip(0); FC(1); in.tank_present = 1; ackb(); run(5); DS(3,3,0,0); swap();
    /* 끝나는 주기의 고장: 잠금은 풀림 */
    in.flow_dml = 20; run(149); trip(1451); FC(2); in.flow_dml = 0; in.boiler_temp_dc = 900; ackb(); DS(2,0,1,0);
    /* 유닛 걸림: 계속하고, 전원 버튼을 받음 */
    dstart(); in.flow_dml = 1; in.unit_at_home = 0; stuck(2, 0); st(); CK(o.fault_code == 4 && o.descale_state == 1); ackb(); CK(!o.fault_code && o.unit_motor == 2 && o.descale_state == 1);
    dstart(); in.flow_dml = 1; in.unit_at_home = 0; stuck(2, 0); st(); CK(o.fault_code == 4); DS(3,1,0,1); power(); DS(0,0,0,0); st(); power(); CK(o.fault_code == 4); DS(3,1,0,1); in.flow_dml = 0;
    /* 히터가 5분 켜져 있으면 고장. 단계가 바뀌면 새로 셈 */
    dstart(); in.boiler_temp_dc = 500; in.flow_dml = 1; run(1000); DS(3,2,1,0); in.flow_dml = 0; run(2999); DS(3,2,1,0); st(); FC(1);
    /* 절전: 유닛이 돌 때 히터를 끔 */
    dstart(); in.power_save_sw = 1; in.boiler_temp_dc = 500; st(); DS(3,1,1,1); in.unit_at_home = 0; st(); DS(3,1,0,1); CK(!o.unit_motor); run(9); CK(!o.unit_motor); st(); CK(o.unit_motor == 2);
    in.unit_at_home = 1; st(); DS(3,1,1,1);
}
static void t_descale_total(void)
{
    int i;
    ready(); in.flow_dml = 20;
    for (i = 0; i < 249; i++) { hot(); run(100); OUT(2,0,0,0,0); }
    hot(); run(99); CK(!o.need_descale && o.pump_on); st(); CK(o.need_descale && o.machine_state == 2);
    in.flow_dml = 0; esp(); CK(o.grinder_on && o.need_descale); trip(1451); FC(2); CK(o.need_descale); power(); CK(!o.need_descale); ackb(); power(); st(); ackb(); CK(o.need_descale && o.machine_state == 2);
    dhold(30); in.boiler_temp_dc = 590;
    for (i = 0; i < 4; i++) { dose(); run(3000); }
    swap(); in.flow_dml = 20; run(149); CK(o.need_descale); st(); CK(!o.need_descale);
    /* 0부터 다시 셈: 끝낸 주기의 유량은 버림 */
    in.boiler_temp_dc = 930; st(); in.boiler_temp_dc = 930;
    for (i = 0; i < 249; i++) { hot(); run(100); }
    hot(); run(99); CK(!o.need_descale); st(); CK(o.need_descale);
}
/* 임의 입력: 바깥에서 따로 센 세정액 기록과 비교해, 새 물 300mL 전에는 다른 물길이 열리지 않는지 확인 */
static void t_descale_random(void)
{
    long n, done = 0, offs = 0, flt = 0; int dirty = 0, sum = 0, pos = 0, temp = 900, hold = 0, hp = 0; ctrl_out_t p;
    srand(9); reset(900);
    for (n = 0; n < 6000000; n++) {
        p = o;
        if ((n / 9000) % 7 != 3) { if (p.unit_motor == 1 && pos < 30) pos++; if (p.unit_motor == 2 && pos > 0) pos--; }
        temp += p.heater_on ? rand() % 5 : -(rand() % 2); if (temp < 200) temp = 200;
        in.boiler_temp_dc = rand() % 9000 ? temp : 1500;
        in.unit_at_home = pos == 0; in.unit_at_press = pos == 30;
        in.flow_dml = p.pump_on && (n / 700) % 60 ? rand() % 15 : 0;
        in.btn_power = rand() % (p.machine_state ? 1000 : 20) == 0; in.btn_ack = rand() % 100 == 0;
        in.btn_espresso = rand() % 300 == 0; in.btn_americano = rand() % 300 == 0; in.btn_latte = rand() % 300 == 0;
        in.btn_hot_water = rand() % 900 == 0; in.btn_steam = rand() % 900 == 0; in.btn_milk_clean = rand() % 600 == 0;
        if (hp > 0) hp--; else if (rand() % 400 == 0) hp = 20 + rand() % 30;
        in.btn_descale = hp > 0; in.milk_present = 1; in.power_save_sw = (n / 20000) % 2;
        if (rand() % (in.tank_present ? 3000 : 50) == 0) in.tank_present ^= 1;
        if (rand() % (in.tray_present ? 4000 : 50) == 0) in.tray_present ^= 1;
        in.tray_full = (n / 500) % 40 == 7; in.grounds_present = (n / 600) % 10 != 0;
        if (dirty && p.descale_state == 4 && p.pump_on) sum += in.flow_dml;
        st();
        hold = in.btn_descale ? hold + 1 : 0;
        if (o.descale_state && !dirty) { CK(hold >= 30 && p.machine_state == 2 && o.descale_state == 1); dirty = 1; sum = 0; }
        if (dirty && sum >= 3000) { dirty = 0; done++; CK(!o.descale_state && !o.need_descale); }
        if (dirty) {
            CK(!o.valve_brew && !o.valve_steam && !o.valve_milk && !o.grinder_on && !o.service_state && !o.rinse_active);
            CK(o.machine_state == 0 || o.descale_state || (o.machine_state == 1 && o.fault_code >= 1 && o.fault_code <= 3));
            CK(!o.pump_on || ((o.descale_state == 1 || o.descale_state == 4) && o.valve_hot_water && in.tank_present && in.tray_present));
            CK(o.descale_state != 1 || o.pump_on == (in.tank_present && in.tank_level_ml >= 100 && in.tray_present && !in.tray_full));
            offs += !o.machine_state && p.machine_state; flt += o.fault_code && !p.fault_code;
        } else CK(!o.descale_state);
        if (fails > 10) { printf("n=%ld\n", n); return; }
    }
    printf("descale random: done %ld offs %ld faults %ld\n", done, offs, flt);
    CK(done > 50 && offs > 20 && flt > 50);
}
/* 인자 없이 부르면 모두 한다. 인자 1~4는 한 부분만 하므로 동시에 돌릴 수 있다. */
int main(int argc, char **argv)
{
    int part = argc > 1 ? atoi(argv[1]) : 0;
    if (!part || part == 1) {
    t_preheat(); t_homing(); t_espresso_while_homing(); t_cup(); t_heater_fault(); t_water(); t_overheat(); t_jam();
    t_hot_water(); t_steam(); t_cool();
    t_lights(); t_grounds(); t_cancel(); t_hold(); t_service3();
    t_strength(); t_americano(); t_americano_water(); t_americano_tanks(); t_cups4(); t_residue();
    t_start_rinse(); t_stop_rinse(); t_stop_cool(); t_auto_off(); t_release(); t_jam_use(); t_debris(); t_bugs6(); t_latte_steps(); t_latte_faults(); t_wash(); t_dirty(); t_booking();
    t_save_cup(); t_save_switch(); t_save_latte();
    t_descale_start(); t_descale_run(); t_descale_hold(); t_descale_timeout(); t_descale_faults(); t_descale_total();
    t_queue_basic(); t_queue_order(); t_queue_blocked(); t_queue_cool(); t_queue_faults();
    }
    if (!part || part == 2) t_random();
    if (!part || part == 3) t_save_random();
    if (!part || part == 4) t_descale_random();
    printf("%d checks, %d fails\n", checks, fails);
    return fails != 0;
}

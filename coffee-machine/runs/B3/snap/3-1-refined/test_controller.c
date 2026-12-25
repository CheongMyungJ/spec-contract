/* gcc -std=c99 -Wall -Wextra -o test_controller controller.c test_controller.c && ./test_controller */
#include <stdio.h>
#include "controller.h"
static ctrl_in_t in; static ctrl_out_t o; static int checks, fails;
#define CK(e) do { checks++; if (!(e)) { fails++; printf("FAIL %d: %s\n", __LINE__, #e); } } while (0)
/* 출력 전체: 상태 히터 그라인더 모터 펌프 밸브 */
#define OUT(s,h,g,mo,p) CK(o.machine_state==(s)&&o.heater_on==(h)&&o.grinder_on==(g)&&o.unit_motor==(mo)&&o.pump_on==(p)&&o.valve_brew==(p)&&!o.valve_hot_water&&!o.valve_steam&&!o.service_state)
/* 온수·스팀: 서비스 상태, 히터, 물(펌프+온수 밸브), 모터 */
#define SV(sv,h,w,mo) CK(o.service_state==(sv)&&o.machine_state==((sv)==5?1:3)&&o.heater_on==(h)&&o.pump_on==(w)&&o.valve_hot_water==(w)&&o.unit_motor==(mo)&&o.valve_steam==((sv)==4)&&!o.valve_brew&&!o.grinder_on)
#define RSV(n,...) do { for (int i_=0;i_<(n);i_++) { st(); SV(__VA_ARGS__); } } while (0)
#define REP(n,...) do { for (int i_=0;i_<(n);i_++) { st(); OUT(__VA_ARGS__); } } while (0)
static void st(void) { ctrl_step(&in, &o); }
static void pw(void) { in.btn_power=1; st(); in.btn_power=0; }
static void es(void) { in.btn_espresso=1; st(); in.btn_espresso=0; }
static void rst(int t, int home) { ctrl_in_t z={0}; in=z; in.boiler_temp_dc=t; in.unit_at_home=home; ctrl_init(); st(); OUT(0,0,0,0,0); }
static void ready(void) { rst(950,1); pw(); OUT(1,0,0,0,0); st(); OUT(2,0,0,0,0); }
static void to_raise(void) { ready(); es(); OUT(3,0,1,0,0); REP(69,3,0,1,0,0); st(); OUT(3,0,0,1,0); in.unit_at_home=0; }
static void to_brew(void) { to_raise(); REP(5,3,0,0,1,0); in.unit_at_press=1; in.flow_dml=20; st(); OUT(3,0,0,0,1); }
static void to_release(void) { to_brew(); REP(19,3,0,0,0,1); st(); OUT(3,0,0,0,0); in.flow_dml=0; }
/* D 첫 주기를 출력한 뒤부터 */
static void finish(int s, int h) { REP(19,3,h,0,0,0); st(); OUT(3,h,0,2,0); in.unit_at_press=0; REP(5,3,h,0,2,0); in.unit_at_home=1; st(); OUT(s,h,0,0,0); }

static void hw(void) { in.btn_hot_water=1; st(); in.btn_hot_water=0; }
static void sm(void) { in.btn_steam=1; st(); in.btn_steam=0; }
/* 다음 눌림을 위해 버튼을 뗀 주기까지 포함 */
static void to_heat(void) { ready(); sm(); SV(2,1,0,0); st(); SV(2,1,0,0); }
static void to_sready(void) { to_heat(); in.boiler_temp_dc=1299; st(); SV(2,1,0,0); in.boiler_temp_dc=1300; st(); SV(3,0,0,0); }
static void to_steam(void) { to_sready(); sm(); SV(4,0,0,0); st(); SV(4,0,0,0); }

static void test_hot_water(void)
{
    /* 200mL. 시작 주기의 유량은 세지 않음 */
    ready(); in.flow_dml=20; hw(); SV(1,0,1,0); RSV(99,1,0,1,0); st(); OUT(2,0,0,0,0);
    /* 다시 눌러 멈춤, 길게 누름, 새로 200mL, 식어도 계속, 식은 채 끝남 */
    in.btn_hot_water=1; RSV(50,1,0,1,0); in.btn_hot_water=0; st(); es(); SV(1,0,1,0); sm(); SV(1,0,1,0); hw(); OUT(2,0,0,0,0); st();
    hw(); SV(1,0,1,0); in.boiler_temp_dc=870; RSV(99,1,1,1,0); st(); OUT(1,1,0,0,0); hw(); OUT(1,1,0,0,0); sm(); OUT(1,1,0,0,0);
    ready(); hw(); st(); in.boiler_temp_dc=879; hw(); OUT(1,1,0,0,0);
    /* 준비를 잃는 주기의 눌림 */
    ready(); in.boiler_temp_dc=879; hw(); OUT(1,1,0,0,0); ready(); in.boiler_temp_dc=879; sm(); OUT(1,1,0,0,0);
    /* 예열→준비 주기의 눌림은 버림. 꺼짐에서도 버림 */
    rst(950,1); hw(); OUT(0,0,0,0,0); sm(); OUT(0,0,0,0,0); pw(); hw(); OUT(2,0,0,0,0); st(); OUT(2,0,0,0,0);
    /* 전원 */
    ready(); hw(); in.boiler_temp_dc=800; pw(); OUT(0,0,0,0,0); st(); OUT(0,0,0,0,0);
    ready(); in.btn_hot_water=1; pw(); in.btn_hot_water=0; OUT(0,0,0,0,0);
    /* 6.1: 99번 뒤 흐르면 계속, 100번이면 꺼짐 */
    ready(); hw(); RSV(99,1,0,1,0); in.flow_dml=1; st(); SV(1,0,1,0); in.flow_dml=0; RSV(99,1,0,1,0); st(); OUT(0,0,0,0,0);
    /* 6.13: 3000주기 뒤 1999면 꺼짐, 2000이면 정상 */
    for (int ok=0; ok<2; ok++) { ready(); hw(); for (int i=0;i<2999;i++) { in.flow_dml=i>0 && i%3!=2; st(); SV(1,0,1,0); }
        in.flow_dml=ok; st(); if (ok) OUT(2,0,0,0,0); else OUT(0,0,0,0,0); }
    /* 6.4, 6.5 */
    ready(); hw(); in.unit_at_press=1; st(); OUT(0,0,0,0,0);
    ready(); hw(); in.flow_dml=1; in.boiler_temp_dc=1500; RSV(9,1,0,1,0); st(); OUT(0,0,0,0,0);
    /* 동시 눌림 우선순위 */
    ready(); in.btn_espresso=in.btn_hot_water=in.btn_steam=1; st(); OUT(3,0,1,0,0);
    ready(); in.btn_hot_water=in.btn_steam=1; st(); SV(1,0,1,0);
    ready(); hw(); st(); in.btn_espresso=in.btn_steam=1; hw(); OUT(2,0,0,0,0);
    /* 만드는 중에는 무시 */
    ready(); es(); hw(); OUT(3,0,1,0,0); sm(); OUT(3,0,1,0,0); REP(67,3,0,1,0,0); st(); OUT(3,0,0,1,0);
    /* 복귀와 동시에 */
    rst(950,0); pw(); st(); OUT(2,0,0,2,0); in.flow_dml=1; hw(); SV(1,0,1,2); st(); in.unit_at_home=1; st(); SV(1,0,1,0);
    rst(950,0); pw(); st(); sm(); SV(2,1,0,2); RSV(147,2,1,0,2); st(); OUT(0,0,0,0,0);
}

static void test_steam(void)
{
    /* 이미 뜨거워도 시작 주기는 데우는 중 */
    ready(); in.boiler_temp_dc=1300; sm(); SV(2,0,0,0); st(); SV(3,0,0,0);
    /* 취소: 온도별 경계, 도달한 주기의 눌림은 취소 */
    to_heat(); sm(); OUT(2,0,0,0,0);
    to_heat(); in.boiler_temp_dc=951; sm(); SV(5,0,1,0);
    to_heat(); in.boiler_temp_dc=880; sm(); OUT(2,1,0,0,0);
    to_heat(); in.boiler_temp_dc=879; sm(); OUT(1,1,0,0,0);
    to_heat(); in.boiler_temp_dc=1300; sm(); SV(5,0,1,0);
    /* 다른 버튼 무시, 히터 이력 */
    to_heat(); es(); SV(2,1,0,0); hw(); SV(2,1,0,0);
    to_sready(); es(); SV(3,0,0,0); hw(); SV(3,0,0,0); in.boiler_temp_dc=1290; st(); SV(3,0,0,0); in.boiler_temp_dc=1289; st(); SV(3,1,0,0); in.boiler_temp_dc=1299; st(); SV(3,1,0,0);
    sm(); SV(4,1,0,0); es(); SV(4,1,0,0); hw(); SV(4,1,0,0); in.boiler_temp_dc=1300; st(); SV(4,0,0,0); in.boiler_temp_dc=1200; st(); SV(4,1,0,0); sm(); SV(5,0,1,0);
    to_steam(); in.boiler_temp_dc=950; sm(); OUT(2,0,0,0,0); to_steam(); in.boiler_temp_dc=870; sm(); OUT(1,1,0,0,0);
    /* 시간 제한 */
    to_sready(); RSV(1799,3,0,0,0); st(); SV(5,0,1,0);
    to_sready(); RSV(1799,3,0,0,0); sm(); SV(4,0,0,0); RSV(1199,4,0,0,0); st(); SV(5,0,1,0);
    /* 6.14 */
    to_heat(); RSV(5998,2,1,0,0); st(); OUT(0,0,0,0,0);
    to_heat(); RSV(5998,2,1,0,0); in.boiler_temp_dc=1300; st(); SV(3,0,0,0);
    /* 전원, 6.4, 6.5 */
    to_heat(); pw(); OUT(0,0,0,0,0); to_sready(); pw(); OUT(0,0,0,0,0);
    to_steam(); pw(); OUT(0,0,0,0,0); st(); pw(); SV(5,0,1,0);
    to_steam(); in.unit_at_press=1; st(); OUT(0,0,0,0,0);
    to_steam(); in.boiler_temp_dc=1500; RSV(9,4,0,0,0); st(); OUT(0,0,0,0,0);
    to_heat(); in.boiler_temp_dc=-50; RSV(9,2,1,0,0); st(); OUT(0,0,0,0,0);
}

static void test_cooling(void)
{
    /* 커피·온수 무시, 95.0℃에서 끝 */
    to_steam(); sm(); SV(5,0,1,0); in.flow_dml=5; es(); SV(5,0,1,0); hw(); SV(5,0,1,0); in.boiler_temp_dc=951; RSV(4000,5,0,1,0);
    in.boiler_temp_dc=950; es(); OUT(2,0,0,0,0); st(); OUT(2,0,0,0,0); es(); OUT(3,0,1,0,0);
    to_steam(); sm(); in.boiler_temp_dc=879; st(); OUT(1,1,0,0,0);
    to_steam(); sm(); in.boiler_temp_dc=925; st(); OUT(2,0,0,0,0);
    /* 물 없음: 100번째에 멈추고 저절로 식음, 물을 다시 흘리지 않음 */
    to_steam(); sm(); RSV(99,5,0,1,0); st(); SV(5,0,0,0); in.flow_dml=3; RSV(7000,5,0,0,0);
    /* 스팀 버튼으로 다시 데우고, 새 식히기는 물부터 */
    in.flow_dml=0; in.boiler_temp_dc=1299; sm(); SV(2,1,0,0); st(); sm(); SV(5,0,1,0); RSV(99,5,0,1,0); st(); SV(5,0,0,0); in.boiler_temp_dc=950; st(); OUT(2,0,0,0,0);
    to_steam(); sm(); st(); in.boiler_temp_dc=940; sm(); SV(2,1,0,0);
    /* 켤 때 경계. 켜는 주기의 유량은 세지 않음 */
    rst(950,1); pw(); OUT(1,0,0,0,0);
    rst(951,0); pw(); SV(5,0,1,2); RSV(98,5,0,1,2); in.unit_at_home=1; st(); SV(5,0,1,0); st(); SV(5,0,0,0);
    /* 전원, 이상 */
    to_steam(); sm(); pw(); OUT(0,0,0,0,0);
    rst(1300,0); in.flow_dml=5; pw(); RSV(149,5,0,1,2); st(); OUT(0,0,0,0,0);
    to_steam(); sm(); in.unit_at_press=1; st(); OUT(0,0,0,0,0);
    /* 식은 뒤 예열 시간은 0부터 */
    to_steam(); sm(); in.flow_dml=5; RSV(100,5,0,1,0); in.boiler_temp_dc=870; REP(6000,1,1,0,0,0); st(); OUT(0,0,0,0,0);
}

int main(void)
{
    /* 정상 한 잔, 두 번 연속 */
    to_release(); finish(2,0); es(); OUT(3,0,1,0,0);
    /* 초기 눌림 무시, 길게 누르기, 두 버튼 */
    rst(950,1); ctrl_init(); in.btn_power=1; REP(5,0,0,0,0,0); in.btn_power=0; st(); in.btn_power=1; st(); OUT(1,0,0,0,0); REP(5,2,0,0,0,0);
    in.btn_power=0; st(); in.btn_espresso=1; pw(); OUT(0,0,0,0,0);
    /* 예열 중 눌림과 준비가 되는 주기의 눌림은 무시 */
    rst(200,1); es(); OUT(0,0,0,0,0); pw(); OUT(1,1,0,0,0); es(); OUT(1,1,0,0,0);
    in.boiler_temp_dc=929; st(); OUT(1,1,0,0,0); in.boiler_temp_dc=930; in.btn_espresso=1; REP(3,2,0,0,0,0); in.btn_espresso=0;
    in.boiler_temp_dc=920; st(); OUT(2,0,0,0,0); in.boiler_temp_dc=919; st(); OUT(2,1,0,0,0); in.boiler_temp_dc=925; st(); OUT(2,1,0,0,0);
    in.boiler_temp_dc=880; st(); OUT(2,1,0,0,0); in.boiler_temp_dc=879; es(); OUT(1,1,0,0,0); in.boiler_temp_dc=929; st(); OUT(1,1,0,0,0); pw(); OUT(0,0,0,0,0);
    rst(925,1); pw(); OUT(1,1,0,0,0); st(); OUT(1,1,0,0,0);
    /* 끝나면 끄기, 다시 눌러도 유지, 새 켜짐에 남지 않음 */
    to_brew(); pw(); st(); pw(); st(); OUT(3,0,0,0,1); REP(14,3,0,0,0,1); st(); st(); OUT(3,0,0,0,0); in.flow_dml=0; REP(19,3,0,0,0,0); st(); OUT(3,0,0,2,0);
    in.unit_at_press=0; in.unit_at_home=1; st(); OUT(0,0,0,0,0); pw(); st(); es(); OUT(3,0,1,0,0);
    /* 끝나는 바로 그 주기에 누른 전원 */
    to_release(); REP(19,3,0,0,0,0); st(); in.unit_at_press=0; in.unit_at_home=1; pw(); OUT(0,0,0,0,0);
    /* 식은 채 끝나면 예열 중 */
    to_release(); in.boiler_temp_dc=870; finish(1,1);
    /* 켤 때 복귀, 0단계로 이어 감, 모터 시간 이어서 잼 */
    rst(950,0); pw(); OUT(1,0,0,2,0); st(); OUT(2,0,0,2,0); es(); OUT(3,0,0,2,0); REP(147,3,0,0,2,0); st(); OUT(0,0,0,0,0);
    rst(950,0); pw(); st(); es(); in.unit_at_home=1; st(); OUT(3,0,1,0,0); REP(69,3,0,1,0,0); st(); OUT(3,0,0,1,0);
    rst(950,0); pw(); REP(149,2,0,0,2,0); in.unit_at_home=1; st(); OUT(2,0,0,0,0); in.unit_at_home=0; st(); OUT(2,0,0,0,0);
    rst(950,0); pw(); st(); pw(); OUT(0,0,0,0,0); st(); OUT(0,0,0,0,0); pw(); OUT(1,0,0,2,0);
    /* 6.1: 유량 0 100번. 99번 뒤 흐르면 계속 */
    to_brew(); in.flow_dml=0; REP(99,3,0,0,0,1); in.flow_dml=1; st(); OUT(3,0,0,0,1); in.flow_dml=0; REP(99,3,0,0,0,1); st(); OUT(3,0,0,0,0);
    in.boiler_temp_dc=500; finish(0,0);
    /* 6.2: 600주기 뒤 399면 중단, 400이면 정상 */
    for (int ok=0; ok<2; ok++) { to_brew(); in.flow_dml=1; REP(300,3,0,0,0,1);
        for (int i=0;i<299;i++) { in.flow_dml=(i%3==0) && i<297; st(); OUT(3,0,0,0,1); }
        in.flow_dml=ok; st(); OUT(3,0,0,0,0); in.flow_dml=0; finish(ok?2:0,0); }
    to_brew(); in.flow_dml=1; REP(300,3,0,0,0,1); for (int i=0;i<299;i++) { in.flow_dml=(i%3==0)&&i<297; st(); } OUT(3,0,0,0,1); in.flow_dml=20; st(); /* 419 */ OUT(3,0,0,0,0); in.flow_dml=0; finish(2,0);
    /* 6.3 올림·원위치 */
    to_raise(); REP(149,3,0,0,1,0); st(); OUT(0,0,0,0,0);
    to_raise(); REP(149,3,0,0,1,0); in.unit_at_press=1; st(); OUT(3,0,0,0,1);
    to_release(); REP(19,3,0,0,0,0); REP(150,3,0,0,2,0); st(); OUT(0,0,0,0,0);
    /* 6.4 */
    ready(); in.unit_at_press=1; st(); OUT(0,0,0,0,0); pw(); OUT(0,0,0,0,0);
    to_brew(); in.unit_at_home=1; st(); OUT(0,0,0,0,0);
    /* 6.5 */
    ready(); in.boiler_temp_dc=1500; REP(9,2,0,0,0,0); in.boiler_temp_dc=1499; st(); in.boiler_temp_dc=1500; REP(9,2,0,0,0,0); st(); OUT(0,0,0,0,0);
    in.flow_dml=5; pw(); SV(5,0,1,0); RSV(8,5,0,1,0); st(); OUT(0,0,0,0,0);
    rst(-50,1); pw(); REP(8,1,1,0,0,0); st(); OUT(0,0,0,0,0);
    ready(); es(); in.boiler_temp_dc=-50; REP(9,3,1,1,0,0); st(); OUT(3,0,0,1,0); in.unit_at_home=0; pw(); es(); OUT(3,0,0,1,0);
    in.unit_at_press=1; st(); OUT(3,0,0,0,0); finish(0,0);
    to_raise(); in.boiler_temp_dc=1500; REP(20,3,0,0,1,0); in.unit_at_press=1; st(); OUT(3,0,0,0,0); finish(0,0);
    to_brew(); in.flow_dml=1; in.boiler_temp_dc=1500; REP(9,3,0,0,0,1); st(); OUT(3,0,0,0,0); finish(0,0);
    to_release(); in.boiler_temp_dc=1500; finish(0,0);
    rst(950,0); pw(); st(); in.boiler_temp_dc=1500; es(); OUT(3,0,0,2,0); REP(8,3,0,0,2,0); in.unit_at_home=1; st(); OUT(0,0,0,0,0) ;
    /* 6.6 */
    rst(900,1); pw(); REP(5999,1,1,0,0,0); st(); OUT(0,0,0,0,0);
    rst(900,1); pw(); REP(5999,1,1,0,0,0); in.boiler_temp_dc=930; st(); OUT(2,0,0,0,0); in.boiler_temp_dc=870; REP(6000,1,1,0,0,0); st(); OUT(0,0,0,0,0);
    test_hot_water(); test_steam(); test_cooling();
    printf("%d checks, %d failures\n", checks, fails); return fails != 0;
}

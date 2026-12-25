/* gcc -std=c99 -Wall -Wextra -o test_controller controller.c test_controller.c && ./test_controller */
#include <stdio.h>
#include "controller.h"
static ctrl_in_t in; static ctrl_out_t o; static int checks, fails;
#define CK(e) do { checks++; if (!(e)) { fails++; printf("FAIL %d: %s\n", __LINE__, #e); } } while (0)
/* 출력 전체: 상태 히터 그라인더 모터 펌프 밸브 */
#define OUT(s,h,g,mo,p) CK(o.machine_state==(s)&&o.heater_on==(h)&&o.grinder_on==(g)&&o.unit_motor==(mo)&&o.pump_on==(p)&&o.valve_brew==(p))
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
    ready(); in.boiler_temp_dc=1100; REP(9,2,0,0,0,0); in.boiler_temp_dc=1099; st(); in.boiler_temp_dc=1100; REP(9,2,0,0,0,0); st(); OUT(0,0,0,0,0);
    pw(); REP(8,2,0,0,0,0); st(); OUT(0,0,0,0,0);
    rst(-50,1); pw(); REP(8,1,1,0,0,0); st(); OUT(0,0,0,0,0);
    ready(); es(); in.boiler_temp_dc=-50; REP(9,3,1,1,0,0); st(); OUT(3,0,0,1,0); in.unit_at_home=0; pw(); es(); OUT(3,0,0,1,0);
    in.unit_at_press=1; st(); OUT(3,0,0,0,0); finish(0,0);
    to_raise(); in.boiler_temp_dc=1200; REP(20,3,0,0,1,0); in.unit_at_press=1; st(); OUT(3,0,0,0,0); finish(0,0);
    to_brew(); in.flow_dml=1; in.boiler_temp_dc=1200; REP(9,3,0,0,0,1); st(); OUT(3,0,0,0,0); finish(0,0);
    to_release(); in.boiler_temp_dc=1200; finish(0,0);
    rst(1200,0); pw(); st(); es(); OUT(3,0,0,2,0); REP(6,3,0,0,2,0); in.unit_at_home=1; st(); OUT(0,0,0,0,0) ;
    /* 6.6 */
    rst(900,1); pw(); REP(5999,1,1,0,0,0); st(); OUT(0,0,0,0,0);
    rst(900,1); pw(); REP(5999,1,1,0,0,0); in.boiler_temp_dc=930; st(); OUT(2,0,0,0,0); in.boiler_temp_dc=870; REP(6000,1,1,0,0,0); st(); OUT(0,0,0,0,0);
    printf("%d checks, %d failures\n", checks, fails); return fails != 0;
}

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

static void st(void) { ctrl_step(&in, &o); }
static void run(int n) { while (n-- > 0) st(); }
static void power(void) { in.btn_power = 1; st(); in.btn_power = 0; }
static void esp(void) { in.btn_espresso = 1; st(); in.btn_espresso = 0; }
static void reset(int temp)
{
    ctrl_in_t z = {0};
    in = z; in.boiler_temp_dc = temp; in.unit_at_home = 1;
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
    in = z; in.btn_power = 1; in.boiler_temp_dc = 200; in.unit_at_home = 1;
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
/* 임의 입력으로 항상 지켜야 할 것 확인 */
static void t_random(void)
{
    long n; int pos = 0, motor = 0, mrun = 0, temp = 900;
    srand(1); reset(900);
    for (n = 0; n < 3000000; n++) {
        int prev = o.machine_state, jam = (n / 5000) % 7 == 3;
        if (!jam) { if (o.unit_motor == 1 && pos < 30) pos++; if (o.unit_motor == 2 && pos > 0) pos--; }
        temp += o.heater_on ? rand() % 3 : -(rand() % 3);
        if (rand() % 20000 == 0) temp = 1100;
        if (temp < 200) temp = 200;
        in.boiler_temp_dc = temp; in.unit_at_home = pos == 0; in.unit_at_press = pos == 30;
        in.flow_dml = o.pump_on && (n / 7000) % 5 != 2 ? rand() % 5 : 0;
        in.btn_power = rand() % 1000 == 0; in.btn_espresso = rand() % 50 == 0;
        st();
        mrun = o.unit_motor && o.unit_motor == motor ? mrun + 1 : o.unit_motor != 0;
        CK(mrun <= 100);
        CK(!(motor && o.unit_motor && motor != o.unit_motor));
        motor = o.unit_motor;
        CK(o.pump_on == o.valve_brew);
        CK(!o.pump_on || (o.machine_state == 3 && in.unit_at_press));
        CK(!o.grinder_on || (o.machine_state == 3 && in.unit_at_home));
        CK(!(o.unit_motor == 1 && in.unit_at_press) && !(o.unit_motor == 2 && in.unit_at_home));
        CK(!o.heater_on || (temp < 930 && o.machine_state >= 1 && o.machine_state <= 3));
        CK(o.machine_state != 0 || !(o.heater_on | o.grinder_on | o.unit_motor | o.pump_on));
        CK(!(o.machine_state == 3 && prev != 3 && prev != 2));
        if (fails > 10) return;
    }
}
int main(void)
{
    t_preheat(); t_homing(); t_espresso_while_homing(); t_cup(); t_heater_fault(); t_water(); t_overheat(); t_jam(); t_random();
    printf("%d checks, %d fails\n", checks, fails);
    return fails != 0;
}

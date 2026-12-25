/* 빌드: cc -std=c99 -Wall -Wextra -o /tmp/t controller.c test_controller.c && /tmp/t */
#include "controller.h"
#include <stdio.h>
#include <stdlib.h>

static ctrl_in_t in; static ctrl_out_t o; static int fails, checks;
#define EQ(a,b) do{long a_=(a),b_=(b);checks++;if(a_!=b_){fails++;\
    printf("%d: %s = %ld, expected %ld\n",__LINE__,#a,a_,b_);}}while(0)
#define OUT(st,h,g,m,p,v) do{EQ(o.machine_state,st);EQ(o.heater_on,h);EQ(o.grinder_on,g);\
    EQ(o.unit_motor,m);EQ(o.pump_on,p);EQ(o.valve_brew,v);}while(0)
static void st(void){ o=(ctrl_out_t){9,9,9,9,9,9}; ctrl_step(&in,&o); }
static void n(int k){ while(k-->0) st(); }
static void power(void){ in.btn_power=1; st(); in.btn_power=0; }
static void esp(void){ in.btn_espresso=1; st(); in.btn_espresso=0; }
static void init(void){ ctrl_init(); in=(ctrl_in_t){0,0,250,0,1,0}; st(); }
static void ready(void){ init(); power(); in.boiler_temp_dc=930; st(); OUT(2,0,0,0,0,0); }
static void to_press(void){ ready(); esp(); n(69); EQ(o.grinder_on,1); st(); OUT(3,0,0,1,0,0); in.unit_at_home=0; }
static void to_extract(void){ to_press(); st(); in.unit_at_press=1; st(); OUT(3,0,0,0,1,1); }
static void to_return(void){ to_extract(); in.flow_dml=20; n(19); EQ(o.pump_on,1); st(); OUT(3,0,0,0,0,0);
    in.flow_dml=0; n(19); OUT(3,0,0,0,0,0); st(); OUT(3,0,0,2,0,0); in.unit_at_press=0; }

static void basics(void){
    ctrl_init(); in=(ctrl_in_t){1,1,250,0,1,0}; st(); OUT(0,0,0,0,0,0); n(3); OUT(0,0,0,0,0,0);
    in.btn_power=in.btn_espresso=0; st(); in.btn_power=1; st(); OUT(1,1,0,0,0,0); n(5); OUT(1,1,0,0,0,0);
    in.btn_power=0; esp(); EQ(o.machine_state,1);
    in.boiler_temp_dc=929; st(); OUT(1,1,0,0,0,0);
    in.boiler_temp_dc=930; in.btn_espresso=1; st(); OUT(2,0,0,0,0,0); n(3); OUT(2,0,0,0,0,0); in.btn_espresso=0; st();
    in.boiler_temp_dc=921; st(); EQ(o.heater_on,0); in.boiler_temp_dc=920; n(5); EQ(o.heater_on,0); in.boiler_temp_dc=919; st(); EQ(o.heater_on,1);
    in.boiler_temp_dc=929; st(); EQ(o.heater_on,1); in.boiler_temp_dc=930; st(); EQ(o.heater_on,0);
    in.boiler_temp_dc=880; st(); OUT(2,1,0,0,0,0);
    in.boiler_temp_dc=879; esp(); OUT(1,1,0,0,0,0);
    in.boiler_temp_dc=930; st(); EQ(o.machine_state,2);
    in.btn_espresso=1; power(); OUT(0,0,0,0,0,0); in.btn_espresso=0;
    /* 이미 뜨거우면: 켠 주기는 예열, 다음 주기에 준비 */
    st(); power(); OUT(1,0,0,0,0,0); st(); EQ(o.machine_state,2);
    /* 준비에서 유닛이 벗어남 → 준비인 채 바로 복귀 */
    in.unit_at_home=0; st(); OUT(2,0,0,2,0,0);
    in.unit_at_home=1; st(); OUT(2,0,0,0,0,0);
}
static void cups(void){
    to_return(); in.unit_at_home=1; st(); OUT(2,0,0,0,0,0);
    esp(); EQ(o.grinder_on,1);                                  /* 두 번째 잔 */
    to_return(); in.unit_at_home=1; in.boiler_temp_dc=879; st(); OUT(1,1,0,0,0,0);
    in.boiler_temp_dc=930; st(); EQ(o.machine_state,2);         /* 정리 불필요 */
    to_return(); in.boiler_temp_dc=700; st(); OUT(3,1,0,2,0,0);
    in.boiler_temp_dc=925; in.unit_at_home=1; in.btn_espresso=1; st(); OUT(2,1,0,0,0,0);
    st(); OUT(2,1,0,0,0,0);                                     /* 끝나는 주기의 누름 무시 */
    /* 들어간 주기의 유량은 세지 않음 */
    to_press(); in.unit_at_press=1; in.flow_dml=20; st(); EQ(o.pump_on,1); n(19); EQ(o.pump_on,1); st(); EQ(o.pump_on,0);
    /* 끄기 예약 */
    ready(); esp(); in.unit_at_home=1; power(); OUT(3,0,1,0,0,0); st(); power(); OUT(3,0,1,0,0,0);
    n(66); EQ(o.grinder_on,1); st(); EQ(o.unit_motor,1);
    in.unit_at_home=0; in.unit_at_press=1; st(); in.flow_dml=20; n(20); n(20); OUT(3,0,0,2,0,0);
    in.unit_at_home=1; in.unit_at_press=0; st(); OUT(0,0,0,0,0,0); n(3); EQ(o.machine_state,0);
    power(); st(); EQ(o.machine_state,2); esp(); EQ(o.machine_state,3);
    to_return(); in.unit_at_home=1; power(); OUT(0,0,0,0,0,0);
    st(); power(); st(); OUT(2,0,0,0,0,0);                      /* 원두 기억 지워짐 */
}
static void faults(void){
    ready(); in.boiler_temp_dc=1099; st(); EQ(o.machine_state,2); in.boiler_temp_dc=1100; st(); OUT(0,0,0,0,0,0);
    init(); power(); in.boiler_temp_dc=1; st(); OUT(1,1,0,0,0,0); in.boiler_temp_dc=0; st(); OUT(0,0,0,0,0,0);
    in.boiler_temp_dc=1200; power(); OUT(1,0,0,0,0,0); st(); OUT(0,0,0,0,0,0);
    /* 분쇄 중 이상 → 원두 버리기 */
    ready(); esp(); in.boiler_temp_dc=1100; st(); OUT(0,0,0,0,0,0); in.boiler_temp_dc=930;
    power(); OUT(1,0,0,0,0,0); st(); OUT(2,0,0,1,0,0); in.unit_at_home=0; n(5); EQ(o.unit_motor,1);
    in.unit_at_press=1; st(); EQ(o.unit_motor,2); in.unit_at_press=0; st(); in.unit_at_home=1; st(); OUT(2,0,0,0,0,0);
    /* 압착 걸림 100/101 */
    to_press(); n(99); OUT(3,0,0,1,0,0); st(); OUT(0,0,0,0,0,0);
    power(); st(); OUT(2,0,0,2,0,0); n(99); EQ(o.unit_motor,2); st(); OUT(0,0,0,0,0,0);
    power(); n(21); in.unit_at_home=1; st(); OUT(2,0,0,0,0,0);
    to_press(); n(99); in.unit_at_press=1; st(); OUT(3,0,0,0,1,1);
    to_return(); n(99); EQ(o.unit_motor,2); st(); OUT(0,0,0,0,0,0);
    /* 유량 없음 */
    to_extract(); n(49); EQ(o.pump_on,1); in.flow_dml=1; st(); in.flow_dml=0; n(49); EQ(o.pump_on,1); st(); OUT(0,0,0,0,0,0);
    /* 추출 지연: 399에서 600번째 다음 주기 */
    to_extract(); in.flow_dml=20; n(19); for(int i=0;i<580;i++){ in.flow_dml=(i%31==0); st(); } EQ(o.pump_on,1);
    in.flow_dml=0; st(); OUT(0,0,0,0,0,0);
    to_extract(); in.flow_dml=20; n(19); for(int i=0;i<580;i++){ in.flow_dml=(i%31==0); st(); } EQ(o.pump_on,1);
    in.flow_dml=1; st(); OUT(3,0,0,0,0,0);
    /* 정리 도중 끄기 */
    ready(); in.unit_at_home=0; st(); n(5); power(); OUT(0,0,0,0,0,0);
    st(); power(); st(); EQ(o.unit_motor,2);
    /* 추출 중 이상 → 압력이 남았으므로 20주기 정지 뒤 복귀. 정지 중 껐다 켜면 다시 20주기 */
    to_extract(); in.boiler_temp_dc=1100; st(); OUT(0,0,0,0,0,0); in.boiler_temp_dc=930; in.unit_at_press=0;
    power(); n(5); power(); OUT(0,0,0,0,0,0); st();
    power(); n(20); OUT(2,0,0,0,0,0); st(); OUT(2,0,0,2,0,0);
    power(); st(); power(); st(); OUT(2,0,0,2,0,0);             /* 이미 뺐으면 바로 */
}
static void bug_reports(void){
    /* 3: 동작 중 히터 */
    ready(); esp(); in.boiler_temp_dc=920; n(5); OUT(3,0,1,0,0,0);
    in.boiler_temp_dc=919; st(); OUT(3,1,1,0,0,0); in.boiler_temp_dc=929; st(); EQ(o.heater_on,1);
    in.boiler_temp_dc=930; st(); OUT(3,0,1,0,0,0); in.boiler_temp_dc=920; st(); EQ(o.heater_on,0);
    /* 2: 복귀 중 누름 → 원위치에 온 주기부터 정확히 70주기 분쇄 */
    init(); in.boiler_temp_dc=950; in.unit_at_home=0; power(); esp(); OUT(2,0,0,2,0,0); /* 준비 전 누름은 무시 */
    n(25); OUT(2,0,0,2,0,0); esp(); OUT(3,0,0,2,0,0); n(10); OUT(3,0,0,2,0,0);
    in.unit_at_home=1; st(); OUT(3,0,1,0,0,0); n(69); EQ(o.grinder_on,1); st(); OUT(3,0,0,1,0,0);
    /* 예열로 돌아가도 정리는 이어짐 */
    init(); in.boiler_temp_dc=930; in.unit_at_home=0; power(); n(10); in.boiler_temp_dc=879; st(); OUT(1,1,0,2,0,0);
    in.boiler_temp_dc=930; st(); OUT(2,0,0,2,0,0); esp(); OUT(3,0,0,2,0,0);
    n(87); EQ(o.unit_motor,2); st(); OUT(0,0,0,0,0,0);          /* 걸림 */
    /* 대기 중 전원 → 예약, 원두 버린 뒤 분쇄 */
    ready(); esp(); in.boiler_temp_dc=1100; st(); in.boiler_temp_dc=930; power(); st(); EQ(o.unit_motor,1);
    esp(); OUT(3,0,0,1,0,0); power(); OUT(3,0,0,1,0,0); in.unit_at_home=0; in.unit_at_press=1; st(); OUT(3,0,0,2,0,0);
    in.unit_at_press=0; st(); in.unit_at_home=1; st(); OUT(3,0,1,0,0,0);
}
/* 물리 모형 + 무작위 버튼/교란: 안전 불변식 */
static void fuzz(void){
    long cups=0;
    for(int seed=1;seed<=300;seed++){
        srand((unsigned)seed); ctrl_init(); in=(ctrl_in_t){0,0,250,0,1,0}; o=(ctrl_out_t){0};
        int pos=0, temp=250, prev=0;
        for(int t=0;t<20000;t++){
            if(rand()%40000==0){ ctrl_init(); o=(ctrl_out_t){0}; prev=0; }
            in.btn_power = in.btn_power ? rand()%4!=0 : rand()%((prev==0)?50:3000)==0;
            in.btn_espresso = in.btn_espresso ? rand()%4!=0 : rand()%80==0;
            in.flow_dml = o.pump_on ? rand()%6 : 0;
            if(o.unit_motor==1&&pos<40)pos++;
            if(o.unit_motor==2&&pos>0)pos--;
            if(rand()%4==0)temp+=o.heater_on?3:-1;
            if(temp<250)temp=250;
            in.boiler_temp_dc = rand()%9000==0 ? 1200 : temp;
            in.unit_at_home=pos==0; in.unit_at_press=pos==40;
            st();
            EQ(o.pump_on,o.valve_brew);
            EQ(o.pump_on&&!in.unit_at_press,0);
            EQ(o.grinder_on+o.pump_on+(o.unit_motor!=0)>1,0);
            EQ((o.unit_motor==1&&in.unit_at_press)||(o.unit_motor==2&&in.unit_at_home),0);
            EQ(o.heater_on&&in.boiler_temp_dc>=930,0);
            EQ(o.grinder_on&&!in.unit_at_home,0);
            if(!o.machine_state) OUT(0,0,0,0,0,0);
            if(prev==3&&o.machine_state!=3&&o.machine_state) cups++;
            prev=o.machine_state;
        }
    }
    printf("fuzz cups: %ld\n",cups); EQ(cups>1000,1);
}
int main(void){ basics(); cups(); faults(); bug_reports(); fuzz(); printf("%d checks, %d failures\n",checks,fails); return fails!=0; }

/* 빌드: cc -std=c99 -Wall -Wextra -o /tmp/t controller.c test_controller.c && /tmp/t */
#include "controller.h"
#include <stdio.h>
#include <stdlib.h>

static ctrl_in_t in; static ctrl_out_t o; static int fails, checks;
#define EQ(a,b) do{long a_=(a),b_=(b);checks++;if(a_!=b_){fails++;\
    printf("%d: %s = %ld, expected %ld\n",__LINE__,#a,a_,b_);}}while(0)
#define OUT(st,h,g,m,p,v) do{EQ(o.machine_state,st);EQ(o.heater_on,h);EQ(o.grinder_on,g);\
    EQ(o.unit_motor,m);EQ(o.pump_on,p);EQ(o.valve_brew,v);\
    EQ(o.valve_hot_water,0);EQ(o.valve_steam,0);EQ(o.service_state,0);}while(0)
/* 온수/스팀 쪽: machine_state=3, service, heater, motor, pump(=온수 밸브), steam */
#define SVC(sv,h,m,p,vs) do{EQ(o.machine_state,3);EQ(o.service_state,sv);EQ(o.heater_on,h);EQ(o.grinder_on,0);\
    EQ(o.unit_motor,m);EQ(o.pump_on,p);EQ(o.valve_hot_water,p);EQ(o.valve_brew,0);EQ(o.valve_steam,vs);}while(0)
static void st(void){ o=(ctrl_out_t){9,9,9,9,9,9,9,9,9}; ctrl_step(&in,&o); }
static void n(int k){ while(k-->0) st(); }
static void power(void){ in.btn_power=1; st(); in.btn_power=0; }
static void esp(void){ in.btn_espresso=1; st(); in.btn_espresso=0; }
static void hot(void){ in.btn_hot_water=1; st(); in.btn_hot_water=0; }
static void steam(void){ in.btn_steam=1; st(); in.btn_steam=0; }
static void init(void){ ctrl_init(); in=(ctrl_in_t){0,0,250,0,1,0,0,0}; st(); }
static void ready(void){ init(); power(); in.boiler_temp_dc=930; st(); OUT(2,0,0,0,0,0); }
static void to_press(void){ ready(); esp(); n(69); EQ(o.grinder_on,1); st(); OUT(3,0,0,1,0,0); in.unit_at_home=0; }
static void to_extract(void){ to_press(); st(); in.unit_at_press=1; st(); OUT(3,0,0,0,1,1); }
static void to_return(void){ to_extract(); in.flow_dml=20; n(19); EQ(o.pump_on,1); st(); OUT(3,0,0,0,0,0);
    in.flow_dml=0; n(19); OUT(3,0,0,0,0,0); st(); OUT(3,0,0,2,0,0); in.unit_at_press=0; }

static void basics(void){
    ctrl_init(); in=(ctrl_in_t){1,1,250,0,1,0,0,0}; st(); OUT(0,0,0,0,0,0); n(3); OUT(0,0,0,0,0,0);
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
    in.boiler_temp_dc=1500; power(); OUT(1,0,0,0,0,0); st(); OUT(0,0,0,0,0,0);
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
static void to_steam_heat(void){ ready(); steam(); SVC(2,1,0,0,0); st(); }
static void to_steam_ready(void){ to_steam_heat(); in.boiler_temp_dc=1300; st(); SVC(3,0,0,0,0); }
static void to_steam(void){ to_steam_ready(); st(); steam(); SVC(4,0,0,0,1); st(); }
static void to_cool(void){ to_steam(); steam(); SVC(5,0,0,1,0); }
static void hot_water(void){
    /* 받지 않는 상태, 첫 주기 눌림, 계속 누름 */
    ctrl_init(); in=(ctrl_in_t){0,0,930,0,1,0,1,1}; st(); power(); st(); OUT(2,0,0,0,0,0); n(3); OUT(2,0,0,0,0,0);
    init(); hot(); OUT(0,0,0,0,0,0); steam(); OUT(0,0,0,0,0,0); power(); hot(); OUT(1,1,0,0,0,0); steam(); OUT(1,1,0,0,0,0);
    in.boiler_temp_dc=930; hot(); OUT(2,0,0,0,0,0); n(3); OUT(2,0,0,0,0,0);
    /* 200mL: 들어간 주기의 유량은 세지 않음 */
    in.flow_dml=20; in.btn_hot_water=1; st(); SVC(1,0,0,1,0); n(99); SVC(1,0,0,1,0); in.btn_hot_water=0;
    in.btn_espresso=in.btn_steam=1; st(); OUT(2,0,0,0,0,0); n(3); OUT(2,0,0,0,0,0);
    /* 히터, 다시 눌러 멈춤, 다른 버튼 무시 */
    ready(); hot(); in.flow_dml=1; in.boiler_temp_dc=920; st(); SVC(1,0,0,1,0); in.boiler_temp_dc=919; st(); SVC(1,1,0,1,0);
    in.boiler_temp_dc=929; st(); SVC(1,1,0,1,0); in.boiler_temp_dc=870; esp(); steam(); SVC(1,1,0,1,0); hot(); OUT(1,1,0,0,0,0);
    ready(); hot(); st(); hot(); OUT(2,0,0,0,0,0); st(); hot(); SVC(1,0,0,1,0); power(); OUT(0,0,0,0,0,0);
    /* 새 온수는 양을 처음부터 */
    ready(); in.flow_dml=20; hot(); n(50); hot(); st(); hot(); n(99); SVC(1,0,0,1,0); st(); OUT(2,0,0,0,0,0);
    ready(); in.boiler_temp_dc=879; hot(); OUT(1,1,0,0,0,0);
    /* 우선순위 */
    ready(); in.btn_hot_water=in.btn_steam=1; esp(); OUT(3,0,1,0,0,0); st(); OUT(3,0,1,0,0,0);
    ready(); in.btn_steam=1; hot(); SVC(1,0,0,1,0);
    ready(); in.btn_steam=in.btn_hot_water=1; power(); OUT(0,0,0,0,0,0);
    /* 유량 없음, 지연 */
    ready(); hot(); n(49); SVC(1,0,0,1,0); st(); OUT(0,0,0,0,0,0);
}
static void hot_water_slow(void){
    /* 3000주기 뒤 1999이면 이상, 2000이면 정상 종료 */
    for(int k=0;k<2;k++){ int v=0; ready(); hot();
        for(int i=0;i<2999;i++){ in.flow_dml = v<1960 ? 1 : (i%49==0&&v<1999); v+=in.flow_dml; st(); }
        EQ(v>=1980&&v<2000,1); SVC(1,0,0,1,0);
        in.flow_dml = k ? 2000-v : 1999-v; if(in.flow_dml>20) in.flow_dml=20; st();
        if(k) OUT(2,0,0,0,0,0); else OUT(0,0,0,0,0,0); }
}
static void steam_tests(void){
    /* 히터와 온도 경계 */
    to_steam_heat(); in.boiler_temp_dc=1299; n(5); SVC(2,1,0,0,0); in.boiler_temp_dc=1300; st(); SVC(3,0,0,0,0);
    in.boiler_temp_dc=1290; st(); SVC(3,0,0,0,0); in.boiler_temp_dc=1289; st(); SVC(3,1,0,0,0);
    in.boiler_temp_dc=1299; st(); SVC(3,1,0,0,0); esp(); hot(); SVC(3,1,0,0,0); steam(); SVC(4,1,0,0,1);
    in.boiler_temp_dc=1300; st(); SVC(4,0,0,0,1); in.boiler_temp_dc=1200; st(); SVC(4,1,0,0,1); hot(); esp(); SVC(4,1,0,0,1);
    /* 멈춤 → 식히기 → 준비. 식히는 중 버튼 무시 */
    steam(); SVC(5,0,0,1,0); in.flow_dml=5; steam(); esp(); hot(); SVC(5,0,0,1,0);
    in.boiler_temp_dc=951; n(5000); SVC(5,0,0,1,0); in.boiler_temp_dc=950; esp(); OUT(2,0,0,0,0,0); st(); OUT(2,0,0,0,0,0);
    esp(); OUT(3,0,1,0,0,0);
    to_cool(); in.boiler_temp_dc=879; st(); OUT(1,1,0,0,0,0);
    /* 취소 */
    to_steam_heat(); in.boiler_temp_dc=950; steam(); OUT(2,0,0,0,0,0); in.boiler_temp_dc=1100; st(); OUT(0,0,0,0,0,0);
    to_steam_heat(); in.boiler_temp_dc=951; steam(); SVC(5,0,0,1,0);
    to_steam_heat(); in.boiler_temp_dc=870; st(); SVC(2,1,0,0,0); steam(); OUT(1,1,0,0,0,0);
    to_steam_heat(); in.boiler_temp_dc=925; steam(); OUT(2,1,0,0,0,0);
    to_steam_heat(); in.boiler_temp_dc=1300; steam(); SVC(5,0,0,1,0);
    /* 시간 제한 */
    to_steam_ready(); n(1799); SVC(3,0,0,0,0); st(); SVC(5,0,0,1,0);
    to_steam_ready(); n(1799); steam(); SVC(4,0,0,0,1); n(1199); SVC(4,0,0,0,1); st(); SVC(5,0,0,1,0);
    to_steam_ready(); in.btn_steam=1; n(1200); SVC(4,0,0,0,1); st(); SVC(5,0,0,1,0);
    /* 식히기: 물이 안 나옴 */
    to_cool(); n(49); SVC(5,0,0,1,0); st(); SVC(5,0,0,0,0); in.flow_dml=9; n(300); SVC(5,0,0,0,0);
    power(); OUT(0,0,0,0,0,0); in.flow_dml=0; st(); power(); OUT(1,0,0,0,0,0); st(); SVC(5,0,0,1,0); n(49); SVC(5,0,0,1,0);
    st(); SVC(5,0,0,0,0); in.boiler_temp_dc=950; st(); OUT(2,0,0,0,0,0);
    to_cool(); n(49); in.flow_dml=1; st(); in.flow_dml=0; n(49); SVC(5,0,0,1,0); st(); SVC(5,0,0,0,0);
    /* 끄기: 바로. 다시 켜면 식히기 */
    to_steam(); power(); OUT(0,0,0,0,0,0); st(); power(); esp(); SVC(5,0,0,1,0);
    to_steam(); power(); in.boiler_temp_dc=950; st(); power(); st(); OUT(2,0,0,0,0,0);
    /* 과열 기준 */
    to_steam_ready(); in.boiler_temp_dc=1499; st(); SVC(3,0,0,0,0); in.boiler_temp_dc=1500; st(); OUT(0,0,0,0,0,0);
    to_cool(); in.boiler_temp_dc=1500; st(); OUT(0,0,0,0,0,0);
    to_cool(); in.boiler_temp_dc=0; st(); OUT(0,0,0,0,0,0);
    /* 정전 뒤 뜨거운 채로 켜면 식힘 */
    ctrl_init(); in=(ctrl_in_t){0,0,1000,0,1,0,0,0}; st(); power(); st(); SVC(5,0,0,1,0);
    ctrl_init(); in=(ctrl_in_t){0,0,999,0,1,0,0,0}; st(); in.boiler_temp_dc=1200; power(); st(); SVC(5,0,0,1,0);
    ctrl_init(); in=(ctrl_in_t){0,0,951,0,1,0,0,0}; st(); power(); st(); SVC(5,0,0,1,0);
    in.boiler_temp_dc=950; st(); OUT(2,0,0,0,0,0);
}
/* bugs/2.md 1: 꺼진 동안이나 예열 중에 95.0도 이하로 읽혔다가 다시 올라도 식힌 뒤에 준비 */
static void bug2(void){
    static const int low[]={600,879,930,950}, high[]={951,1050,1100,1200,1499};
    for(int ph=0;ph<4;ph++) for(int a=0;a<4;a++) for(int b=0;b<5;b++){
        if(ph==0) to_steam_heat(); else if(ph==1) to_steam_ready(); else if(ph==2) to_steam(); else to_cool();
        st(); power(); OUT(0,0,0,0,0,0); in.boiler_temp_dc=low[a]; n(3); power(); EQ(o.machine_state,1);
        if(low[a]<930){ n(3); OUT(1,1,0,0,0,0); }
        in.boiler_temp_dc=high[b]; in.flow_dml=5; st(); SVC(5,0,0,1,0); n(30); SVC(5,0,0,1,0);
        in.boiler_temp_dc=951; esp(); SVC(5,0,0,1,0); in.boiler_temp_dc=950; st(); OUT(2,0,0,0,0,0);
        in.boiler_temp_dc=1100; st(); OUT(0,0,0,0,0,0);        /* 준비가 된 뒤 과열 기준은 평소대로 */
    }
    /* 다 식은 채 켜면 보통 예열이고 과열 기준도 평소대로 */
    to_steam(); power(); in.boiler_temp_dc=250; n(5); power(); n(5); OUT(1,1,0,0,0,0);
    in.boiler_temp_dc=930; st(); OUT(2,0,0,0,0,0); in.boiler_temp_dc=1099; st(); OUT(2,0,0,0,0,0);
    in.boiler_temp_dc=1100; st(); OUT(0,0,0,0,0,0);
    /* 식히기가 끝나거나 데우기를 취소해 준비가 된 뒤 껐다 켠 경우 */
    for(int k=0;k<2;k++) for(int b=0;b<5;b++){
        if(k){ to_cool(); in.boiler_temp_dc=950; st(); } else { to_steam_heat(); steam(); }
        EQ(o.machine_state,2); st(); power(); st(); in.boiler_temp_dc=high[b]; power(); st(); SVC(5,0,0,1,0);
        in.flow_dml=5; n(30); SVC(5,0,0,1,0); in.boiler_temp_dc=950; st(); OUT(2,0,0,0,0,0);
    }
    /* 경계: 95.0도로 켜면 바로 준비 */
    ready(); power(); st(); in.boiler_temp_dc=950; power(); st(); OUT(2,0,0,0,0,0);
}
static void cleaning_with_service(void){
    /* 정리는 온수, 스팀 단계가 바뀌어도 이어진다 */
    init(); in.boiler_temp_dc=930; in.unit_at_home=0; power(); st(); OUT(2,0,0,2,0,0);
    in.flow_dml=20; hot(); SVC(1,0,2,1,0); st(); hot(); OUT(2,0,0,2,0,0); steam(); SVC(2,1,2,0,0);
    in.boiler_temp_dc=1300; st(); SVC(3,0,2,0,0); steam(); SVC(4,0,2,0,1); st(); steam(); SVC(5,0,2,1,0);
    in.unit_at_home=1; st(); SVC(5,0,0,1,0);
    /* 압력 빼기 20주기와 스팀 시간이 섞이지 않는다 */
    to_extract(); in.boiler_temp_dc=1100; st(); in.boiler_temp_dc=930; in.unit_at_press=0; power(); st(); OUT(2,0,0,0,0,0);
    steam(); in.boiler_temp_dc=1300; st(); SVC(3,0,0,0,0); n(17); SVC(3,0,0,0,0); st(); SVC(3,0,2,0,0);
    in.unit_at_home=1; st(); SVC(3,0,0,0,0); n(1780); SVC(3,0,0,0,0); st(); SVC(5,0,0,1,0);
    /* 식히기로 켜져도 원두를 버린다. 유닛 걸림도 감지 */
    ready(); esp(); in.boiler_temp_dc=1100; st(); OUT(0,0,0,0,0,0); in.boiler_temp_dc=930;
    power(); st(); OUT(2,0,0,1,0,0); steam(); SVC(2,1,1,0,0); in.boiler_temp_dc=1200; power(); OUT(0,0,0,0,0,0);
    st(); power(); OUT(1,0,0,0,0,0); st(); SVC(5,0,1,1,0); in.unit_at_home=0; in.unit_at_press=1; st(); SVC(5,0,2,1,0);
    in.unit_at_press=0; in.unit_at_home=1; st(); SVC(5,0,0,1,0);
    ready(); in.unit_at_home=0; st(); steam(); SVC(2,1,2,0,0); n(98); SVC(2,1,2,0,0); st(); OUT(0,0,0,0,0,0);
}
/* 물리 모형 + 무작위 버튼/교란: 안전 불변식 */
static void fuzz(void){
    long cups=0, seen[6]={0};
    for(int seed=1;seed<=300;seed++){
        srand((unsigned)seed); ctrl_init(); in=(ctrl_in_t){0,0,250,0,1,0,0,0}; o=(ctrl_out_t){0};
        int pos=0, temp=250, prev=0, prevsv=0, dry=0;
        for(int t=0;t<20000;t++){
            if(rand()%40000==0){ ctrl_init(); o=(ctrl_out_t){0}; prev=prevsv=0; }
            in.btn_power = in.btn_power ? rand()%4!=0 : rand()%((prev==0)?50:3000)==0;
            in.btn_espresso = in.btn_espresso ? rand()%4!=0 : rand()%80==0;
            in.btn_hot_water = in.btn_hot_water ? rand()%4!=0 : rand()%300==0;
            in.btn_steam = in.btn_steam ? rand()%4!=0 : rand()%300==0;
            if(rand()%5000==0) dry=!dry;
            in.flow_dml = o.pump_on&&!(dry&&o.service_state==5) ? rand()%6 : 0;
            if(o.unit_motor==1&&pos<40)pos++;
            if(o.unit_motor==2&&pos>0)pos--;
            if(rand()%4==0)temp+=o.heater_on?6:-1;
            if(o.pump_on&&o.valve_hot_water&&!o.heater_on&&in.flow_dml)temp--;
            if(temp<250)temp=250;
            in.boiler_temp_dc = rand()%9000==0 ? 1600 : temp;
            in.unit_at_home=pos==0; in.unit_at_press=pos==40;
            st();
            const int sv=o.service_state, T=in.boiler_temp_dc;
            seen[sv]++;
            EQ(o.pump_on,o.valve_brew+o.valve_hot_water);
            EQ(o.valve_brew&&!in.unit_at_press,0);
            EQ(o.grinder_on+o.valve_brew+(o.unit_motor!=0)>1,0);
            EQ((o.unit_motor==1&&in.unit_at_press)||(o.unit_motor==2&&in.unit_at_home),0);
            EQ(o.heater_on&&T>=((sv>=2&&sv<=4)?1300:930),0);
            EQ(o.grinder_on&&!in.unit_at_home,0);
            EQ(sv&&o.machine_state!=3,0);
            EQ(o.valve_steam,sv==4);
            EQ(sv==5&&(o.heater_on||T<=950),0);
            EQ(sv==1&&!o.valve_hot_water,0);
            EQ(prevsv>=2&&prevsv<=5&&o.machine_state&&!sv&&T>950,0); /* 뜨거운 채 준비로 가지 않음 */
            if(o.grinder_on) EQ(T>950&&T<1600,0);
            if(!o.machine_state) OUT(0,0,0,0,0,0);
            if(prev==3&&!prevsv&&o.machine_state!=3&&o.machine_state) cups++;
            prev=o.machine_state; prevsv=sv;
        }
    }
    printf("fuzz cups: %ld, service 1..5: %ld %ld %ld %ld %ld\n",cups,seen[1],seen[2],seen[3],seen[4],seen[5]);
    EQ(cups>1000,1); for(int i=1;i<6;i++) EQ(seen[i]>1000,1);
}
int main(void){ basics(); cups(); faults(); bug_reports(); hot_water(); hot_water_slow(); steam_tests(); bug2();
    cleaning_with_service(); fuzz(); printf("%d checks, %d failures\n",checks,fails); return fails!=0; }

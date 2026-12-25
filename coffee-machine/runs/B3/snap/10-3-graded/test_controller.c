/* gcc -std=c99 -Wall -Wextra -o test_controller controller.c test_controller.c && ./test_controller */
#include <stdio.h>
#include "controller.h"
static ctrl_in_t in; static ctrl_out_t o; static int checks, fails, hint, cw, fc; /* fc: 기대하는 고장 번호, hint: 10.13 표시가 켜져 있어야 함, cw: 끌 때 헹굼 대기 중 */
#define CK(e) do { checks++; if (!(e)) { fails++; printf("FAIL %d: %s\n", __LINE__, #e); } } while (0)
/* 출력 전체: 상태 히터 그라인더 모터 펌프 밸브 */
#define OUT(s,h,g,mo,p) CK(o.machine_state==(s)&&o.heater_on==(h)&&o.grinder_on==(g)&&o.unit_motor==(mo)&&o.pump_on==(p)&&o.valve_brew==(p)&&!o.valve_hot_water&&!o.valve_steam&&!o.service_state)
/* 온수·스팀: 서비스 상태, 히터, 물(펌프+온수 밸브), 모터 */
#define SV(sv,h,w,mo) CK(o.service_state==(sv)&&o.machine_state==((sv)==5?1:3)&&o.heater_on==(h)&&o.pump_on==(w)&&o.valve_hot_water==(w)&&o.unit_motor==(mo)&&o.valve_steam==((sv)==4)&&!o.valve_brew&&!o.grinder_on)
#define RSV(n,...) do { for (int i_=0;i_<(n);i_++) { st(); SV(__VA_ARGS__); } } while (0)
#define REP(n,...) do { for (int i_=0;i_<(n);i_++) { st(); OUT(__VA_ARGS__); } } while (0)
/* 전력 (16장): 출력만으로 확인. rest: 직전 주기까지 히터가 꺼져 있던 주기 수 */
static int rest=10, pg, pmo, halted;
static void model_init(void);
static void power_init(void) { model_init(); rest=10; pg=pmo=halted=0; }
static void power_ck(void) {
    int mo=o.unit_motor!=0, end=in.unit_at_home||in.unit_at_press;
    CK(o.load_w==1300*o.heater_on+250*o.grinder_on+200*mo+60*o.pump_on);
    if (in.power_save_sw) { CK(o.load_w<=1400); CK(!o.heater_on||(!o.grinder_on&&!mo));
        if (o.grinder_on&&!pg) CK(rest>=10);
        if (mo&&!pmo&&!halted) CK(rest>=10); }
    /* 6.3.3: 끝에 닿아 멈춘 되빼기는 최대 10주기. 그 뒤의 출발은 새 출발이 아니다 */
    halted=!mo&&end&&(pmo||halted)&&halted<10?halted+1:0;
    rest=o.heater_on?0:rest+1; pg=o.grinder_on; pmo=mo; }
/* 커피 예약 (18장) 모델: 입력과 출력만으로 queue_count와 시작을 따로 계산해 매 주기 비교한다 */
static struct { int d, two, str; } mq[3]; static int mn, mturn, mwait, mclear, msettle, mheld, mblock, moff, mstr, qstarts, qpurges, qskips; static ctrl_in_t pi; static ctrl_out_t po;
static void model_init(void) { ctrl_in_t zi; ctrl_out_t zo={0}; int *b=(int *)&zi; for (unsigned i=0;i<sizeof zi/sizeof *b;i++) b[i]=1; pi=zi; po=zo; mn=mturn=mwait=mclear=msettle=mheld=mblock=moff=mstr=0; }
static void mpop(void) { mq[0]=mq[1]; mq[1]=mq[2]; mn--; }
static int mblocked(void) { return !in.tank_present||in.tank_level_ml<100||!in.tray_present||in.tray_full||!in.grounds_present||o.need_grounds||(mq[0].d==2&&in.tank_level_ml<(mq[0].two?320:160)); }
static void model(void) {
    #define HIT(b) (in.b&&!pi.b)
    int pmake=po.drink_type||po.latte_active, pwait=mn&&po.machine_state>=1&&po.machine_state<=2&&!po.fault_code, cool=po.service_state==5, started=0;
    int pw_=HIT(btn_power), ak=HIT(btn_ack)&&po.fault_code, cn=HIT(btn_cancel)&&mn, mk=o.drink_type?o.drink_type:o.latte_active?3:0;
    if (pw_&&!(po.descale_state&&!po.fault_code)) { mn=0; if (pmake) moff=1; }
    if (cn) mn=0;
    if (!o.fault_code&&o.machine_state) {
        int d=HIT(btn_espresso)?1:HIT(btn_americano)?2:HIT(btn_latte)?3:0;
        if (d&&!pw_&&!ak&&!cn&&!moff&&mn<2&&((pmake)||(pwait&&!cool))) { mq[mn].d=d; mq[mn].two=in.two_cup_sw!=0; mq[mn].str=in.strength<1||in.strength>3?2:in.strength; mn++; }
        int rdy=pwait&&po.machine_state==2&&in.boiler_temp_dc>=880;
        if (mn&&rdy&&mwait>=50) mturn=1;
        if (mn&&rdy&&(mclear>=50||(mheld&&msettle>=50))&&!mblocked()) {
            while (mn&&mq[0].d==3&&(!in.milk_present||(!o.latte_active&&o.need_milk_clean))) { mpop(); qskips++; }
            if (mn&&!mblocked()) { started=1; qstarts++; CK(mk==mq[0].d); mstr=mq[0].two?4:mq[0].str; mpop(); mturn=mheld=mblock=0; } }
        if (!started) { if (pwait&&mn) CK(!mk); if (mturn&&mn&&mblocked()) { mheld=1; if (++mblock>1800) { mn=0; qpurges++; } } else mblock=0; } }
    if (!o.machine_state) mn=moff=0;
    if (o.rinse_active) mn=0;   /* 자동 꺼짐의 끄기 절차. 예약과 켤 때 헹굼은 겹치지 않는다 */
    if (!mn||o.fault_code) mheld=mturn=mblock=0;
    if (mn&&!o.fault_code&&(o.machine_state==1||o.machine_state==2)&&o.service_state!=5) { mwait++; mclear=mblocked()?0:mclear+1; msettle=!in.tray_present||in.tray_full||!in.grounds_present||o.need_grounds?0:msettle+1; } else msettle=mwait=mclear=0;
    CK(o.queue_count==mn); pi=in; po=o; }
/* 예약 대기에서 물이 모자란 아메리카노가 맨 앞이면 물 보충 표시 (18.6) */
static int qhint(void) { return mn&&!o.fault_code&&(o.machine_state==1||o.machine_state==2)&&mq[0].d==2&&in.tank_level_ml<(mq[0].two?320:160); }
/* 물·물받이 표시등과 상태 조합은 모든 주기에 확인한다 */
static void st(void) { ctrl_step(&in, &o); power_ck(); model(); int on=o.machine_state!=0; CK(o.fault_code==fc); if (fc>=1&&fc<=3&&on) OUT(1,0,0,0,0);
    CK(o.need_water==(on&&(hint||qhint()||!in.tank_present||in.tank_level_ml<100))); CK(o.need_tray==(on&&(!in.tray_present||in.tray_full)));
    CK((o.drink_type!=0)==(o.machine_state==3&&!o.service_state&&!o.rinse_active&&!cw&&!o.latte_active&&!o.milk_state&&!o.descale_state)); CK(on||!(o.descale_state||o.need_descale));
    CK(!o.latte_active||(o.machine_state==3&&!o.service_state&&!o.drink_type)); CK((o.milk_state!=1&&o.milk_state!=2)||o.latte_active); CK(!o.valve_milk||o.milk_state>=2); CK(on||!(o.latte_active||o.milk_state||o.valve_milk||o.need_milk_clean)); if (o.rinse_active) CK(o.machine_state==3&&!o.service_state&&o.valve_brew&&!o.unit_motor&&!o.grinder_on);
    CK(on||!(o.rinse_active||o.need_grounds||o.heater_on||o.grinder_on||o.unit_motor||o.pump_on||o.valve_steam)); CK(o.pump_on==(o.valve_brew||o.valve_hot_water)); }
static void pw(void) { in.btn_power=1; st(); in.btn_power=0; }
static void es(void) { in.btn_espresso=1; st(); in.btn_espresso=0; }
static void rst(int t, int home) { ctrl_in_t z={0}; in=z; in.boiler_temp_dc=t; in.unit_at_home=home; in.tank_present=in.tray_present=in.grounds_present=in.milk_present=1; in.tank_level_ml=1000; hint=cw=fc=0; ctrl_init(); power_init(); st(); OUT(0,0,0,0,0); }
/* 이번 주기에 고장 n이 나거나 표시가 바뀜. FS: 고장 정지 */
static void fl(int n) { fc=n; st(); }
#define FS(n) do { fl(n); OUT(1,0,0,0,0); } while (0)
static void ack(int n) { fc=n; in.btn_ack=1; st(); in.btn_ack=0; }
/* 헹굼. RN: 헹구는 주기, h는 히터 */
#define RN(h) do { OUT(3,h,0,0,1); CK(o.rinse_active); } while (0)
#define RRN(n,h) do { for (int i_=0;i_<(n);i_++) { st(); RN(h); } } while (0)
/* 끌 때 헹굼 첫 주기를 출력한 뒤부터 꺼질 때까지 */
static void rinse_off(void) { RN(0); in.flow_dml=20; RRN(14,0); st(); OUT(0,0,0,0,0); in.flow_dml=0; }
static void ready(void) { rst(950,1); pw(); OUT(1,0,0,0,0); st(); OUT(2,0,0,0,0); }
static void to_raise(void) { ready(); es(); OUT(3,0,1,0,0); REP(69,3,0,1,0,0); st(); OUT(3,0,0,1,0); in.unit_at_home=0; }
static void to_brew(void) { to_raise(); REP(5,3,0,0,1,0); in.unit_at_press=1; in.flow_dml=20; st(); OUT(3,0,0,0,1); }
static void to_release(void) { to_brew(); REP(19,3,0,0,0,1); st(); OUT(3,0,0,0,0); in.flow_dml=0; }
/* D 첫 주기를 출력한 뒤부터 */
static void finish(int s, int h) { REP(19,3,h,0,0,0); st(); OUT(3,h,0,2,0); in.unit_at_press=0; REP(5,3,h,0,2,0); in.unit_at_home=1; st(); OUT(s,h,0,0,0); }
/* 걸릴 때까지 260주기. first: 첫 시도에서 아직 돌 주기 수. p: 압착 방향 */
#define jam2(s,first,p) do { int m_=(p)?1:2; for (int i_=80-(first);i_<260;i_++) { st(); CK(o.machine_state==(s)&&o.unit_motor==(i_%90<80?m_:3-m_)); } } while (0)
#define jam(s,p) jam2(s,80,p)
static int powder; /* 다음 잔 전에 가루를 빼내야 함 */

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
    /* 6.1: 29번 뒤 흐르면 계속, 30번이면 고장. 느리게 흐르면 제한 없음 */
    ready(); hw(); RSV(29,1,0,1,0); in.flow_dml=1; st(); SV(1,0,1,0); in.flow_dml=0; RSV(29,1,0,1,0); FS(3);
    ready(); hw(); for (int i=0;i<1999*29;i++) { in.flow_dml=i%29==28; st(); SV(1,0,1,0); } in.flow_dml=1; st(); OUT(2,0,0,0,0);
    /* 6.4는 온수를 막지 않음, 온도 고장은 막음 */
    ready(); hw(); in.unit_at_press=1; fl(4); SV(1,0,1,0); hw(); OUT(2,0,0,0,0);
    ready(); hw(); in.flow_dml=1; in.boiler_temp_dc=1500; RSV(9,1,0,1,0); FS(2);
    /* 동시 눌림 우선순위 */
    ready(); in.btn_espresso=in.btn_hot_water=in.btn_steam=1; st(); OUT(3,0,1,0,0);
    ready(); in.btn_hot_water=in.btn_steam=1; st(); SV(1,0,1,0);
    ready(); hw(); st(); in.btn_espresso=in.btn_steam=1; hw(); OUT(2,0,0,0,0);
    /* 만드는 중에는 무시 */
    ready(); es(); hw(); OUT(3,0,1,0,0); sm(); OUT(3,0,1,0,0); REP(67,3,0,1,0,0); st(); OUT(3,0,0,1,0);
    /* 복귀와 동시에 */
    rst(950,0); pw(); st(); OUT(2,0,0,2,0); in.flow_dml=1; hw(); SV(1,0,1,2); st(); in.unit_at_home=1; st(); SV(1,0,1,0);
    rst(950,0); pw(); st(); sm(); SV(2,1,0,2); RSV(77,2,1,0,2); RSV(10,2,1,0,1); RSV(80,2,1,0,2); RSV(10,2,1,0,1); RSV(80,2,1,0,2); fl(4); SV(2,1,0,0);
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
    to_steam(); in.unit_at_press=1; fl(4); SV(4,0,0,0);
    to_steam(); in.boiler_temp_dc=1500; RSV(9,4,0,0,0); FS(2);
    to_heat(); in.boiler_temp_dc=-50; RSV(9,2,1,0,0); FS(1);
}

static void test_cooling(void)
{
    /* 커피·온수 무시, 95.0℃에서 끝 */
    to_steam(); sm(); SV(5,0,1,0); in.flow_dml=5; es(); SV(5,0,1,0); hw(); SV(5,0,1,0); in.boiler_temp_dc=951; RSV(4000,5,0,1,0);
    in.boiler_temp_dc=950; es(); OUT(2,0,0,0,0); st(); OUT(2,0,0,0,0); es(); OUT(3,0,1,0,0);
    to_steam(); sm(); in.boiler_temp_dc=879; st(); OUT(1,1,0,0,0);
    to_steam(); sm(); in.boiler_temp_dc=925; st(); OUT(2,0,0,0,0);
    /* 물이 흐르지 않으면 고장. 해제하면 다시 흘림 */
    to_steam(); sm(); RSV(29,5,0,1,0); FS(3); REP(500,1,0,0,0,0); in.boiler_temp_dc=1000; ack(0); SV(5,0,1,0); RSV(29,5,0,1,0); FS(3);
    /* 스팀 버튼으로 다시 데우고, 새 식히기는 물부터 */
    to_steam(); sm(); RSV(20,5,0,1,0); in.boiler_temp_dc=1299; sm(); SV(2,1,0,0); st(); sm(); SV(5,0,1,0); RSV(29,5,0,1,0); FS(3);
    to_steam(); sm(); st(); in.boiler_temp_dc=940; sm(); SV(2,1,0,0);
    /* 켤 때 경계. 켜는 주기의 유량은 세지 않음 */
    rst(950,1); pw(); OUT(1,0,0,0,0);
    rst(951,0); pw(); SV(5,0,1,2); RSV(28,5,0,1,2); in.unit_at_home=1; st(); SV(5,0,1,0); FS(3);
    /* 전원, 이상 */
    to_steam(); sm(); pw(); OUT(0,0,0,0,0);
    rst(1300,0); in.flow_dml=5; pw(); RSV(79,5,0,1,2); RSV(10,5,0,1,1); RSV(80,5,0,1,2); RSV(10,5,0,1,1); RSV(80,5,0,1,2); fl(4); SV(5,0,1,0);
    to_steam(); sm(); in.unit_at_press=1; fl(4); SV(5,0,1,0);
    /* 식은 뒤 예열 시간은 0부터 */
    to_steam(); sm(); in.flow_dml=5; RSV(100,5,0,1,0); in.boiler_temp_dc=870; REP(6000,1,1,0,0,0); st(); OUT(0,0,0,0,0);
}

/* 빠른 한 잔(준비에서 준비로). 끝난 주기까지 */
static void cup(void) { es(); if (powder) { OUT(3,0,0,1,0); in.unit_at_home=0; REP(4,3,0,0,1,0); in.unit_at_press=1; st(); OUT(3,0,0,2,0); in.unit_at_press=0; REP(4,3,0,0,2,0); in.unit_at_home=1; st(); powder=0; } OUT(3,0,1,0,0); REP(69,3,0,1,0,0); st(); in.unit_at_home=0; in.unit_at_press=1; in.flow_dml=20; st(); REP(19,3,0,0,0,1); st(); in.flow_dml=0;
    REP(19,3,0,0,0,0); st(); OUT(3,0,0,2,0); in.unit_at_press=0; in.unit_at_home=1; st(); }
static void cups(int n) { while (n--) { CK(!o.need_grounds); cup(); } }
static void nst(int n) { while (n--) st(); }
static void bin(int n) { in.grounds_present=0; nst(n); in.grounds_present=1; }
/* 센 잔 수가 n인지: 10잔이 될 때까지 더 만들어 확인 */
static void count_is(int n) { for (;n<10;n++) { CK(!o.need_grounds); cup(); } CK(o.need_grounds); }
static void on(void) { in.boiler_temp_dc=950; in.unit_at_press=0; in.unit_at_home=1; in.flow_dml=0; in.tank_level_ml=1000; in.tank_present=in.tray_present=1; pw(); st(); OUT(2,0,0,0,0); }

static void test_blocking(void)
{
    /* 0 물통 빠짐, 1 99mL, 2 100mL, 3 물받이 빠짐, 4 가득, 5 찌꺼기통 빠짐 */
    for (int c=0;c<6;c++) for (int b=0;b<4;b++) {
        ready(); if (c==0) in.tank_present=0; if (c==1) in.tank_level_ml=99; if (c==2) in.tank_level_ml=100;
        in.tray_present=c!=3; in.tray_full=c==4; in.grounds_present=c!=5;
        int w=c==2||c==5, e=c==2;
        if (b==0) { es(); if (e) OUT(3,0,1,0,0); else { OUT(2,0,0,0,0); in.tank_present=in.tray_present=in.grounds_present=1; in.tank_level_ml=1000; in.tray_full=0; REP(3,2,0,0,0,0); } }
        if (b==1) { hw(); if (w) SV(1,0,1,0); else OUT(2,0,0,0,0); }
        if (b==2) { sm(); SV(2,1,0,0); }
        if (b==3) { in.btn_espresso=in.btn_hot_water=in.btn_steam=1; st(); if (e) OUT(3,0,1,0,0); else if (w) SV(1,0,1,0); else SV(2,1,0,0); } }
}
static void test_grounds(void)
{
    ready(); cups(10); OUT(2,0,0,0,0); CK(o.need_grounds); es(); OUT(2,0,0,0,0); hw(); SV(1,0,1,0); CK(o.need_grounds); st(); hw(); OUT(2,0,0,0,0);
    bin(49); st(); CK(o.need_grounds); bin(1); st(); CK(o.need_grounds);
    in.grounds_present=0; nst(200); CK(o.need_grounds); in.grounds_present=1; es(); OUT(3,0,1,0,0); CK(!o.need_grounds);
    /* 꺼진 채로 비움, 끄고 켜는 데 걸침, 꺼도 잔 수 유지 */
    ready(); cups(10); pw(); rinse_off(); CK(!o.need_grounds); bin(50); st(); pw(); CK(!o.need_grounds); st(); count_is(0);
    pw(); rinse_off(); bin(49); st(); pw(); CK(o.need_grounds); in.grounds_present=0; nst(20); pw(); nst(29); in.grounds_present=1; pw(); CK(!o.need_grounds);
    ready(); cups(4); pw(); rinse_off(); on(); count_is(4);
    /* 10잔 미만에서도 초기화, init은 잊음 */
    ready(); cups(4); bin(50); st(); count_is(0); ctrl_init(); st(); on(); count_is(0);
    /* 초기화와 더하기가 겹침 */
    ready(); cups(3); es(); nst(70); in.unit_at_home=0; in.unit_at_press=1; in.flow_dml=20; nst(21); in.flow_dml=0; nst(20); OUT(3,0,0,2,0);
    in.unit_at_press=0; in.grounds_present=0; nst(60); in.grounds_present=1; in.unit_at_home=1; st(); OUT(2,0,0,0,0); count_is(1);
    /* 고장으로 취소한 잔은 한 번 셈. 분쇄 전에 취소된 잔은 세지 않음 */
    ready(); es(); in.unit_at_press=1; fl(4); OUT(2,0,0,0,0); in.unit_at_press=0; ack(0); st(); powder=1; count_is(1);
    rst(950,0); pw(); st(); es(); OUT(3,0,0,2,0); in.unit_at_home=in.unit_at_press=1; fl(4); OUT(2,0,0,0,0); in.unit_at_press=0; ack(0); st(); count_is(0);
    /* 원위치 대기가 정지 중 끝나 분쇄 전에 고장 나면 세지 않음 */
    rst(950,0); pw(); st(); es(); in.grounds_present=0; in.unit_at_home=1; st(); OUT(3,0,0,0,0); in.boiler_temp_dc=1500; nst(9); fl(2); in.grounds_present=1; in.boiler_temp_dc=950; ack(0); OUT(2,0,0,0,0); st(); count_is(0);
    /* 물통 취소와 정지 고장도 셈 */
    to_brew(); in.tank_present=0; st(); OUT(3,0,0,0,0); in.tank_present=1; finish(2,0); count_is(1);
    to_brew(); in.boiler_temp_dc=1500; nst(9); in.flow_dml=0; FS(2); in.unit_at_press=0; in.boiler_temp_dc=950; ack(0); OUT(2,0,0,2,0); in.unit_at_home=1; st(); OUT(2,0,0,0,0); count_is(1);
}
static void test_cup_tanks(void)
{
    /* 추출 전 빠졌다 다시 끼움: 계속. B 끝에 빠져 있음: 취소 */
    to_raise(); in.tank_present=0; REP(5,3,0,0,1,0); in.tank_present=1; in.unit_at_press=1; st(); OUT(3,0,0,0,1);
    to_raise(); in.tank_present=0; in.unit_at_press=1; st(); OUT(3,0,0,0,0); finish(2,0);
    /* 물이 떨어진 것도 고장 3. 온도와 겹치면 작은 번호 */
    for (int l=0;l<=100;l+=100) { to_brew(); in.flow_dml=0; in.tank_level_ml=l; REP(29,3,0,0,0,1); FS(3); }

    to_brew(); in.flow_dml=0; REP(20,3,0,0,0,1); in.boiler_temp_dc=1500; REP(9,3,0,0,0,1); FS(2);
    /* 30번째 주기에 물통이 빠지면 고장이 아니라 취소 */
    to_brew(); in.flow_dml=0; REP(29,3,0,0,0,1); in.tank_present=0; st(); OUT(3,0,0,0,0); finish(2,0);
    /* 만드는 중 물 부족·가득 참은 표시만 */
    to_brew(); in.tank_level_ml=0; in.tray_full=1; REP(19,3,0,0,0,1); st(); in.flow_dml=0; finish(2,0);
}
static void pull(int g, int v) { if (g) in.grounds_present=v; else in.tray_present=v; }
static void test_pause(void)
{
    for (int g=0;g<2;g++) {
        /* A 70주기 유지, 정지 중 히터 */
        ready(); es(); REP(29,3,0,1,0,0); pull(g,0); REP(500,3,0,0,0,0); in.boiler_temp_dc=900; st(); OUT(3,1,0,0,0); in.boiler_temp_dc=950; st(); pull(g,1); REP(40,3,0,1,0,0); st(); OUT(3,0,0,1,0);
        /* A의 70주기 뒤 정지: B로 넘어감 */
        ready(); es(); REP(69,3,0,1,0,0); pull(g,0); REP(3,3,0,0,0,0); pull(g,1); st(); OUT(3,0,0,1,0);
        /* B: 모터 시간은 0부터, 정지 중 도달, C는 다시 끼운 뒤 */
        to_raise(); REP(79,3,0,0,1,0); REP(3,3,0,0,2,0); pull(g,0); REP(300,3,0,0,0,0); pull(g,1); jam(3,1); fl(4); OUT(2,0,0,0,0);
        to_raise(); pull(g,0); st(); in.unit_at_press=1; in.flow_dml=20; REP(30,3,0,0,0,0); pull(g,1); st(); OUT(3,0,0,0,1); REP(19,3,0,0,0,1); st(); OUT(3,0,0,0,0);
        /* C: 첫 정지 주기는 더함, 정지 중과 다시 켠 첫 주기는 안 더함 */
        to_brew(); REP(9,3,0,0,0,1); pull(g,0); REP(50,3,0,0,0,0); pull(g,1); REP(10,3,0,0,0,1); st(); OUT(3,0,0,0,0);
        to_brew(); REP(19,3,0,0,0,1); pull(g,0); st(); OUT(3,0,0,0,0); pull(g,1); in.flow_dml=0; finish(2,0);
        /* C: 유량 0 횟수는 0부터 */
        to_brew(); in.flow_dml=0; REP(25,3,0,0,0,1); pull(g,0); REP(200,3,0,0,0,0); pull(g,1); REP(30,3,0,0,0,1); FS(3);
        /* C: 느리게 흘러도 이어서 끝까지 */
        to_brew(); for (int i=0;i<798;i++) { in.flow_dml=i%2; if (i==300) { pull(g,0); REP(50,3,0,0,0,0); pull(g,1); } st(); OUT(3,0,0,0,1); } in.flow_dml=0; st(); OUT(3,0,0,0,1); in.flow_dml=1; st(); OUT(3,0,0,0,0); in.flow_dml=0; finish(2,0);
        /* C 정지 중 물통 빠짐 */
        to_brew(); pull(g,0); st(); in.tank_present=0; st(); in.tank_present=1; pull(g,1); in.flow_dml=0; finish(2,0);
        /* D는 계속 재고, E는 멈췄다 이어 가며, 원위치면 끝남. 예약 유지 */
        to_release(); pull(g,0); pw(); REP(28,3,0,0,0,0); pull(g,1); st(); OUT(3,0,0,2,0); pull(g,0); st(); OUT(3,0,0,0,0); in.unit_at_press=0; in.unit_at_home=1; cw=!g; st(); if (g) RN(0); else { OUT(3,0,0,0,0); cw=0; pull(g,1); st(); } pull(g,1); rinse_off();
        /* 원위치 대기 */
        rst(950,0); pw(); st(); es(); pull(g,0); REP(200,3,0,0,0,0); pull(g,1); REP(3,3,0,0,2,0);
        /* 정지 중 온도 고장 */
        ready(); es(); pull(g,0); in.boiler_temp_dc=0; nst(9); FS(1); pull(g,1); in.boiler_temp_dc=950; REP(3,1,0,0,0,0); ack(0); OUT(2,0,0,0,0);
        /* 정지 중 6.4 */
        to_raise(); pull(g,0); st(); in.unit_at_home=in.unit_at_press=1; fl(4); OUT(2,0,0,0,0);
    }
}
static void test_service_tanks(void)
{
    ready(); hw(); in.tank_present=0; st(); OUT(2,0,0,0,0); in.tank_present=1; REP(3,2,0,0,0,0);
    ready(); hw(); in.tray_present=0; in.boiler_temp_dc=870; st(); OUT(1,1,0,0,0);
    ready(); hw(); in.flow_dml=20; in.tray_full=1; in.grounds_present=0; in.tank_level_ml=0; RSV(99,1,0,1,0); st(); OUT(2,0,0,0,0);
    /* 고장 주기의 다른 눌림은 버림 */
    ready(); hw(); in.tank_level_ml=99; RSV(29,1,0,1,0); fc=3; sm(); OUT(1,0,0,0,0);

    /* 스팀은 통과 무관, 식히는 물은 막힘. 30번째에 다시 흐름 */
    to_steam(); in.tank_present=in.tray_present=in.grounds_present=0; RSV(5,4,0,0,0); sm(); SV(5,0,0,0); RSV(200,5,0,0,0);
    in.tank_present=1; st(); SV(5,0,0,0); in.tray_present=1; RSV(29,5,0,0,0); in.tank_level_ml=99; st(); SV(5,0,0,0); in.tank_level_ml=100; RSV(29,5,0,0,0); st(); SV(5,0,1,0);
    RSV(29,5,0,1,0); FS(3); in.boiler_temp_dc=1000; in.tray_full=1; ack(0); SV(5,0,0,0); in.tray_full=0; RSV(29,5,0,0,0); st(); SV(5,0,1,0);
    /* 흘리던 중 막힘: 유량 0 횟수는 다시 0부터 */
    to_steam(); sm(); RSV(25,5,0,1,0); in.tray_full=1; RSV(2,5,0,0,0); in.tray_full=0; RSV(29,5,0,0,0); RSV(30,5,0,1,0); FS(3);
    to_steam(); in.tray_full=1; sm(); in.boiler_temp_dc=950; st(); OUT(2,0,0,0,0);
    /* 찌꺼기통은 식히는 물과 무관, 켜질 때 막힘 */
    rst(1100,0); in.grounds_present=0; pw(); SV(5,0,1,2);
    rst(1100,0); in.tank_present=0; pw(); SV(5,0,0,2); in.tank_present=1; RSV(29,5,0,0,2); st(); SV(5,0,1,2);
}

/* 음료: 종류, 그라인더, 모터, 추출 물, 온수 물 */
#define DR(d,g,mo,b,w) CK(o.machine_state==3&&!o.service_state&&o.drink_type==(d)&&o.grinder_on==(g)&&o.unit_motor==(mo)&&o.valve_brew==(b)&&o.valve_hot_water==(w)&&!o.valve_steam)
#define RDR(n,...) do { for (int i_=0;i_<(n);i_++) { st(); DR(__VA_ARGS__); } } while (0)
static void am(void) { in.btn_americano=1; st(); in.btn_americano=0; }
/* 준비에서 시작해 E(와 F)의 첫 주기까지. 유량은 20, 물통은 그대로 */
static void to_e(int a, int two, int str, int grind) {
    int d=a?2:1; ready(); in.two_cup_sw=two; in.strength=str; in.flow_dml=20;
    if (a) am(); else es();
    DR(d,1,0,0,0); in.two_cup_sw=!two; in.strength=str==1?3:1; RDR(grind-1,d,1,0,0,0); st(); DR(d,0,1,0,0); in.unit_at_home=0; in.unit_at_press=1;
    RDR(two?40:20,d,0,0,1,0); RDR(20,d,0,0,0,0); in.unit_at_press=0; st(); DR(d,0,2,0,a); }
static void home(void) { in.unit_at_home=1; }
static void test_drinks(void)
{
    static const int g[]={70,50,70,90,70};
    /* 농도(범위 밖은 2), 잔 수, 종류. F가 먼저/나중에/함께 끝남 */
    for (int a=0;a<2;a++) for (int two=0;two<2;two++) for (int s=0;s<5;s++) {
        int f=two?120:60; to_e(a,two,s,two?100:g[s]);
        if (!a) { RDR(5,1,0,2,0,0); home(); st(); OUT(2,0,0,0,0); continue; }
        RDR(9,2,0,2,0,1); home(); RDR(f-10,2,0,0,0,1); in.unit_at_home=0; st(); OUT(2,0,0,0,0); }
    to_e(1,0,2,70); RDR(59,2,0,2,0,1); RDR(20,2,0,2,0,0); home(); st(); OUT(2,0,0,0,0);
    to_e(1,0,2,70); RDR(59,2,0,2,0,1); home(); in.boiler_temp_dc=879; st(); OUT(1,1,0,0,0);
    /* E가 바로 끝나도 F는 한다 */
    ready(); in.flow_dml=20; am(); RDR(69,2,1,0,0,0); in.unit_at_home=0; in.unit_at_press=1; RDR(20,2,0,0,1,0); RDR(20,2,0,0,0,0); in.unit_at_press=0; home(); RDR(60,2,0,0,0,1); st(); OUT(2,0,0,0,0);
    /* 농도: 원위치 대기·분쇄 전 정지 중 바꾼 값은 반영, 분쇄 시작 뒤와 재개 때는 무시 */
    rst(950,0); pw(); st(); in.strength=1; am(); DR(2,0,2,0,0); in.grounds_present=0; home(); RDR(3,2,0,0,0,0); in.grounds_present=1; in.strength=3; RDR(20,2,1,0,0,0);
    in.strength=1; in.tray_present=0; RDR(9,2,0,0,0,0); in.tray_present=1; RDR(70,2,1,0,0,0); st(); DR(2,0,1,0,0);
    /* F 중 버튼은 무시, 전원은 예약 */
    to_e(1,0,2,70); home(); hw(); DR(2,0,0,0,1); es(); sm(); am(); pw(); DR(2,0,0,0,1); RDR(54,2,0,0,0,1); st(); rinse_off();
    /* 우선순위 */
    ready(); in.btn_americano=in.btn_hot_water=in.btn_steam=1; st(); DR(2,1,0,0,0);
    ready(); in.btn_americano=in.btn_espresso=1; st(); DR(1,1,0,0,0);
    ready(); in.btn_americano=1; pw(); OUT(0,0,0,0,0);
    rst(950,1); in.btn_americano=1; ctrl_init(); st(); pw(); REP(5,2,0,0,0,0);
}
static void test_drink_faults(void)
{
    /* 물통: C에서 빠지면 F 없음, D에서 빠졌다 끼우면 F 함, F 시작 때나 도중에 빠지면 F만 끝 */
    ready(); am(); nst(70); in.unit_at_home=0; in.unit_at_press=1; st(); DR(2,0,0,1,0); in.tank_present=0; st(); DR(2,0,0,0,0); in.tank_present=1; RDR(19,2,0,0,0,0); in.unit_at_press=0; RDR(5,2,0,2,0,0); home(); st(); OUT(2,0,0,0,0);
    for (int c=0;c<2;c++) { ready(); in.flow_dml=20; am(); nst(70); in.unit_at_home=0; in.unit_at_press=1; nst(21); DR(2,0,0,0,0); in.tank_present=0; RDR(19,2,0,0,0,0); in.unit_at_press=0; in.tank_present=c;
        RDR(1,2,0,2,0,c); in.tank_present=1; RDR(5,2,0,2,0,c); }
    to_e(1,0,2,70); in.tank_present=0; st(); DR(2,0,2,0,0); in.tank_present=1; RDR(5,2,0,2,0,0); home(); st(); OUT(2,0,0,0,0);
    to_e(1,0,2,70); home(); st(); in.tank_present=0; st(); OUT(2,0,0,0,0);
    /* F 유량 0: 물이 부족해도 고장 */
    for (int e=0;e<2;e++) for (int l=99;l<=100;l++) { to_e(1,0,2,70); in.flow_dml=0; in.tank_level_ml=l; if (e) home(); RDR(29,2,0,e?0:2,0,1); FS(3); }
    /* F: 느리게 흘러도 끝까지 */
    to_e(1,0,2,70); home(); in.flow_dml=1; RDR(1199,2,0,0,0,1); st(); OUT(2,0,0,0,0);


    /* 6.25: D와 F에서 바로 멈춤 */
    ready(); in.flow_dml=20; am(); nst(70); in.unit_at_home=0; in.unit_at_press=1; nst(21); in.boiler_temp_dc=1500; RDR(9,2,0,0,0,0); FS(2);
    to_e(1,0,2,70); in.boiler_temp_dc=1500; RDR(9,2,0,2,0,1); FS(2);
    to_e(1,0,2,70); home(); in.boiler_temp_dc=1500; RDR(9,2,0,0,0,1); FS(2);
    /* F 중 되빼기와 걸림: F도 멈춤 */
    to_e(1,0,2,70); in.flow_dml=1; RDR(79,2,0,2,0,1); RDR(10,2,0,1,0,1); RDR(80,2,0,2,0,1); RDR(10,2,0,1,0,1); RDR(80,2,0,2,0,1); fl(4); OUT(2,0,0,0,0);
    /* F 일시 정지: 첫 정지 주기는 더하고, 다시 켠 첫 주기는 더하지 않음 */
    for (int k=0;k<2;k++) for (int e=0;e<2;e++) { int mo=e?0:2; to_e(1,0,2,70); if (e) home(); RDR(9,2,0,mo,0,1); pull(k,0); RDR(200,2,0,0,0,0); pull(k,1); RDR(50,2,0,mo,0,1); home(); st(); OUT(2,0,0,0,0);
        /* 정지 중 물통 빠짐, 유량 0 횟수는 0부터 */
        to_e(1,0,2,70); if (e) home(); pull(k,0); st(); DR(2,0,0,0,0); in.tank_present=0; st(); if (e) OUT(2,0,0,0,0); else { DR(2,0,0,0,0); in.tank_present=1; pull(k,1); st(); DR(2,0,2,0,0); }
        to_e(1,0,2,70); home(); in.flow_dml=0; RDR(25,2,0,0,0,1); pull(k,0); RDR(9,2,0,0,0,0); pull(k,1); RDR(30,2,0,0,0,1); FS(3); }
    /* F를 시작할 차례에 빠져 있으면 기다림. 그동안 E는 원위치면 끝남 */
    ready(); in.flow_dml=20; am(); nst(70); in.unit_at_home=0; in.unit_at_press=1; nst(21); in.tray_present=0; RDR(30,2,0,0,0,0); in.unit_at_press=0; home(); RDR(300,2,0,0,0,0); in.tray_present=1; RDR(60,2,0,0,0,1); st(); OUT(2,0,0,0,0);
}
static void test_drink_water(void)
{
    /* 필요한 물의 경계. 에스프레소 2잔은 100mL */
    for (int two=0;two<2;two++) { int n=two?320:160;
        ready(); in.two_cup_sw=two; in.tank_level_ml=n; am(); DR(2,1,0,0,0);
        ready(); in.two_cup_sw=two; in.tank_level_ml=100; es(); DR(1,1,0,0,0);
        /* 5초 표시, 새로 50주기, 채우면 바로 꺼지고 다시 켜지지 않음 */
        ready(); in.two_cup_sw=two; in.tank_level_ml=n-1; hint=1; am(); OUT(2,0,0,0,0); REP(49,2,0,0,0,0); hint=0; REP(5,2,0,0,0,0);
        hint=1; am(); nst(30); am(); nst(49); hint=0; st(); hint=1; am(); in.two_cup_sw=0; in.tank_level_ml=n-1; st(); in.tank_level_ml=n; hint=0; st(); in.tank_level_ml=n-1; nst(3); }
    /* 다른 버튼이 시작되면 표시 없음. 표시 중에도 다른 동작은 됨. 끄면 지움 */
    ready(); in.tank_level_ml=150; in.btn_steam=1; am(); SV(2,1,0,0);
    ready(); in.tank_level_ml=150; hint=1; am(); hw(); SV(1,0,1,0); hint=0; pw(); st(); pw(); CK(o.machine_state==1); st();
    /* 준비가 아니면 표시 없음, 다른 원인으로 막히면 표시 없음 */
    ready(); in.tank_level_ml=150; in.boiler_temp_dc=870; am(); OUT(1,1,0,0,0);
    for (int c=0;c<4;c++) { ready(); if (c==0) in.tray_present=0; if (c==1) in.tray_full=1; if (c==2) in.grounds_present=0; if (c==3) in.tank_present=0; am(); OUT(2,0,0,0,0); st(); }
}
static void drink2(void) { in.two_cup_sw=1; es(); nst(100); in.unit_at_home=0; in.unit_at_press=1; in.flow_dml=20; nst(41); in.flow_dml=0; nst(20); in.unit_at_press=0; home(); in.two_cup_sw=0; CK(o.machine_state==3); st(); OUT(2,0,0,0,0); }
static void test_drink_count(void)
{
    ready(); drink2(); count_is(2);
    ready(); for (int i=0;i<4;i++) drink2(); CK(!o.need_grounds); cup(); CK(!o.need_grounds); drink2(); CK(o.need_grounds); am(); OUT(2,0,0,0,0);
    /* E가 끝날 때 더하고 F에서 다시 세지 않음 */
    ready(); cups(9); in.flow_dml=20; am(); nst(70); in.unit_at_home=0; in.unit_at_press=1; nst(41); DR(2,0,2,0,1); CK(!o.need_grounds); in.unit_at_press=0; home(); st(); DR(2,0,0,0,1); CK(o.need_grounds);
    to_e(1,0,2,70); home(); in.tray_full=1; RDR(59,2,0,0,0,1); st(); in.tray_full=0; in.flow_dml=0; in.two_cup_sw=0; in.strength=2; count_is(1);
    to_e(1,1,2,100); in.unit_at_home=in.unit_at_press=1; fl(4); OUT(2,0,0,0,0); in.two_cup_sw=0; in.strength=2; in.flow_dml=0; in.unit_at_press=0; ack(0); st(); powder=0; count_is(2);
}

/* 켠 뒤 커피 한 잔을 만든 준비 */
static void made(void) { ready(); cup(); OUT(2,0,0,0,0); }
static void cold(int home) { rst(599,home); pw(); st(); OUT(1,1,0,home?0:2,0); }
static void on_rinse(void) { cold(1); in.boiler_temp_dc=930; in.flow_dml=20; st(); RN(0); }
static void test_rinse_on(void)
{
    /* 60.0℃ 경계. 시작 주기의 유량은 세지 않고 15주기. 한 번만 함 */
    on_rinse(); es(); RN(0); hw(); sm(); am(); RN(0); RRN(10,0); st(); OUT(2,0,0,0,0);
    in.boiler_temp_dc=500; st(); OUT(1,1,0,0,0); in.boiler_temp_dc=930; st(); OUT(2,0,0,0,0); pw(); OUT(0,0,0,0,0);
    rst(600,1); pw(); st(); in.boiler_temp_dc=930; st(); OUT(2,0,0,0,0);
    /* 식은 채 끝남, 히터는 3.2 */
    on_rinse(); in.boiler_temp_dc=879; RRN(14,1); st(); OUT(1,1,0,0,0); in.boiler_temp_dc=930; st(); OUT(2,0,0,0,0);
    /* 전원: 헹굼 중, 대기 중 */
    on_rinse(); pw(); OUT(0,0,0,0,0);
    /* 대기: 막힘 넷, 시간 제한과 6.6 없음, 온도는 다시 안 따짐, 버튼 무시. 찌꺼기통은 무관 */
    for (int c=0;c<4;c++) { cold(1); in.tank_present=c!=0; if (c==1) in.tank_level_ml=99; in.tray_present=c!=2; in.tray_full=c==3; in.boiler_temp_dc=930;
        REP(3,1,0,0,0,0); sm(); hw(); es(); OUT(1,0,0,0,0); in.boiler_temp_dc=900; REP(20000,1,1,0,0,0);
        in.tank_present=in.tray_present=1; in.tray_full=0; in.tank_level_ml=100; if (c==3) { in.tray_full=1; pw(); OUT(0,0,0,0,0); } else { st(); RN(1); } }
    cold(1); in.grounds_present=0; in.boiler_temp_dc=930; st(); RN(0);
    /* 유닛 대기와 6.3 */
    cold(0); in.boiler_temp_dc=930; REP(5,1,0,0,2,0); in.unit_at_home=1; st(); RN(0);
    cold(0); in.boiler_temp_dc=930; jam2(1,78,0); fl(4); OUT(2,0,0,0,0);
    /* 끊김: 물통, 물받이. 처음부터 30mL. 가득·부족은 계속 */
    for (int c=0;c<2;c++) { on_rinse(); RRN(10,0); if (c) in.tray_present=0; else in.tank_present=0; st(); OUT(1,0,0,0,0); in.tray_present=in.tank_present=1; st(); RN(0); RRN(14,0); st(); OUT(2,0,0,0,0); }
    on_rinse(); in.tray_full=1; in.tank_level_ml=0; in.grounds_present=0; RRN(14,0); st(); OUT(2,0,0,0,0);
    /* 6.1: 물 부족이어도 고장. 느리게 흐르면 제한 없음 */
    for (int l=99;l<=100;l++) { on_rinse(); in.flow_dml=0; in.tank_level_ml=l; RRN(29,0); FS(3); }
    on_rinse(); for (int i=1;i<598;i++) { in.flow_dml=i%2; st(); RN(0); } in.flow_dml=0; st(); RN(0); in.flow_dml=1; st(); OUT(2,0,0,0,0);
    /* 6.4, 6.5 */
    on_rinse(); in.unit_at_press=1; fl(4); OUT(2,0,0,0,0);
    on_rinse(); in.flow_dml=1; in.boiler_temp_dc=1500; RRN(9,0); FS(2);
}
static void test_rinse_off(void)
{
    /* 헹굼 중 버튼 무시, 데우지 않음, 다시 켜면 기록 지움 */
    made(); in.boiler_temp_dc=700; pw(); RN(0); st(); pw(); RN(0); es(); sm(); RN(0); in.flow_dml=20; RRN(14,0); st(); OUT(0,0,0,0,0); on(); pw(); OUT(0,0,0,0,0);
    /* 예열 중에서. 온수 중에는 직전 유량을 세지 않음 */
    made(); in.boiler_temp_dc=870; st(); OUT(1,1,0,0,0); pw(); rinse_off();
    made(); hw(); in.flow_dml=20; RSV(3,1,0,1,0); pw(); RN(0); RRN(14,0); st(); OUT(0,0,0,0,0);
    /* 취소·통 비움 뒤에도 헹굼, 커피 없으면 바로 꺼짐 */
    to_brew(); in.tank_present=0; st(); in.tank_present=1; in.flow_dml=0; finish(2,0); bin(50); st(); pw(); rinse_off();
    ready(); hw(); st(); hw(); st(); pw(); OUT(0,0,0,0,0);
    /* 고장이 남아 있으면 헹구지 않음 */
    made(); in.unit_at_press=1; fl(4); OUT(2,0,0,0,0); pw(); OUT(0,0,0,0,0);
    /* 60초 대기. 600주기 뒤에는 풀려도 끔. 전원 무시 */
    for (int c=0;c<2;c++) { made(); in.tray_full=1; cw=1; pw(); OUT(3,0,0,0,0); st(); pw(); OUT(3,0,0,0,0); REP(596,3,0,0,0,0);
        if (c) { in.tray_full=0; cw=0; st(); rinse_off(); } else { st(); OUT(3,0,0,0,0); in.tray_full=0; st(); OUT(0,0,0,0,0); } }
    /* 끊기면 60초를 새로 */
    made(); pw(); in.flow_dml=20; RRN(10,0); in.tank_present=0; cw=1; REP(600,3,0,0,0,0); st(); OUT(0,0,0,0,0);
    made(); pw(); in.flow_dml=20; RRN(10,0); in.tank_present=0; cw=1; REP(300,3,0,0,0,0); in.tank_present=1; cw=0; st(); rinse_off();
    /* 유닛이 원위치가 아니면 돌림 */
    made(); in.unit_at_home=0; cw=1; pw(); OUT(3,0,0,2,0); REP(5,3,0,0,2,0); in.unit_at_home=1; cw=0; st(); rinse_off();
    made(); in.unit_at_home=0; cw=1; pw(); jam2(3,79,0); cw=0; fl(4); OUT(0,0,0,0,0);
    /* 끄기 전 식히기: 스팀에서, 951/950, 스팀 버튼 무시, 다시 누르면 꺼짐 */
    made(); sm(); in.boiler_temp_dc=1300; st(); sm(); SV(4,0,0,0); pw(); SV(5,0,1,0); in.flow_dml=5; sm(); SV(5,0,1,0); in.boiler_temp_dc=951; RSV(20000,5,0,1,0); in.boiler_temp_dc=950; st(); in.flow_dml=0; rinse_off();
    made(); sm(); in.boiler_temp_dc=1300; st(); pw(); SV(5,0,1,0); st(); pw(); OUT(0,0,0,0,0);
    made(); sm(); in.boiler_temp_dc=950; pw(); rinse_off();
    /* 이미 식히는 중이면 이어 감: 유량 0 횟수도 이어짐 */
    made(); sm(); in.boiler_temp_dc=1000; st(); sm(); SV(5,0,1,0); RSV(15,5,0,1,0); pw(); SV(5,0,1,0); RSV(13,5,0,1,0); fl(3); OUT(0,0,0,0,0); REP(3,0,0,0,0,0);
}
#define QUIET(n,s) do { for (int i_=0;i_<(n);i_++) { st(); CK(o.machine_state==(s)); } } while (0)
static void test_auto_off(void)
{
    /* 준비 표시 첫 주기부터 18000. 커피가 없으면 바로, 있으면 헹굼 */
    ready(); QUIET(17999,2); st(); OUT(0,0,0,0,0);
    made(); QUIET(17999,2); st(); rinse_off();
    /* 켤 때 헹굼 뒤부터 셈 */
    on_rinse(); RRN(14,0); st(); QUIET(17999,2); st(); OUT(0,0,0,0,0);
    /* 끄려는 주기: 시작되는 버튼이면 계속, 막힌 버튼이면 끔, 전원은 한 번만 */
    ready(); QUIET(17999,2); es(); OUT(3,0,1,0,0);
    ready(); QUIET(17999,2); sm(); SV(2,1,0,0);
    ready(); in.tray_full=1; QUIET(17999,2); hw(); OUT(0,0,0,0,0);
    ready(); QUIET(17999,2); pw(); OUT(0,0,0,0,0); st(); OUT(0,0,0,0,0);
    /* 막힌 버튼·통·다이얼은 사용이 아님. 온수는 사용 */
    ready(); QUIET(9000,2); in.tray_full=1; es(); in.tray_full=0; in.strength=3; bin(60); QUIET(8938,2); st(); OUT(0,0,0,0,0);
    ready(); QUIET(9000,2); hw(); st(); hw(); QUIET(17999,2); st(); OUT(0,0,0,0,0);
    /* 예열 중·식히는 중도 이어서 셈 */
    ready(); QUIET(17000,2); in.boiler_temp_dc=870; QUIET(999,1); st(); OUT(0,0,0,0,0);
    to_steam(); sm(); in.flow_dml=5; RSV(17999,5,0,1,0); st(); OUT(0,0,0,0,0);
    to_steam(); sm(); in.flow_dml=5; RSV(17999,5,0,1,0); sm(); SV(2,0,0,0);
    made(); sm(); in.boiler_temp_dc=1300; st(); sm(); st(); sm(); in.flow_dml=5; RSV(20000,5,0,1,0);
    /* 켠 뒤 준비 전의 식히기는 세지 않음. 거기서 스팀을 쓰면 셈 */
    rst(1000,1); in.flow_dml=5; pw(); RSV(20000,5,0,1,0); sm(); SV(2,1,0,0); st(); sm(); RSV(17999,5,0,1,0); st(); OUT(0,0,0,0,0);
    /* 일시 정지 30분. 예약·전원과 겹쳐도 꺼짐, 끼우면 0부터 */
    for (int c=0;c<3;c++) { ready(); es(); in.tray_present=0; if (c==1) pw(); else st(); REP(17999,3,0,0,0,0); if (c==2) pw(); else st(); OUT(0,0,0,0,0); st(); on(); powder=1; count_is(1); }
    ready(); es(); in.tray_present=0; REP(18000,3,0,0,0,0); in.tray_present=1; st(); OUT(3,0,1,0,0); in.tray_present=0; REP(18000,3,0,0,0,0); st(); OUT(0,0,0,0,0);
}

/* 고장 정지, 해제, 겹침 (6.20~6.27) */
static void over(void) { in.boiler_temp_dc=1500; nst(9); fl(2); }
static void test_faults(void)
{
    /* 해제 조건 경계. 조건에 안 맞는 눌림과 다른 버튼은 무시 */
    ready(); in.boiler_temp_dc=0; nst(9); FS(1); ack(1); st(); in.boiler_temp_dc=1601; ack(1); st(); es(); hw(); sm(); in.boiler_temp_dc=1600; ack(0); SV(5,0,1,0); in.flow_dml=5; RSV(8,5,0,1,0); FS(2);
    in.boiler_temp_dc=1301; ack(2); st(); in.boiler_temp_dc=0; ack(2); st(); in.boiler_temp_dc=1300; in.btn_steam=1; ack(0); in.btn_steam=0; SV(5,0,1,0);
    ready(); over(); in.boiler_temp_dc=950; in.btn_ack=1; fc=2; in.boiler_temp_dc=1400; st(); in.boiler_temp_dc=900; REP(3,1,0,0,0,0); in.btn_ack=0; st(); ack(0); OUT(2,1,0,0,0);
    /* 고장이 난 주기의 확인은 무시 */
    ready(); in.boiler_temp_dc=0; nst(9); ack(1); OUT(1,0,0,0,0);
    /* 해제 뒤 상태: 880, 879, 히터 3.3 */
    ready(); over(); in.boiler_temp_dc=880; ack(0); OUT(2,1,0,0,0); ready(); over(); in.boiler_temp_dc=879; ack(0); OUT(1,1,0,0,0);
    ready(); over(); in.boiler_temp_dc=925; ack(0); OUT(2,0,0,0,0);
    /* 표시등은 계속 */
    ready(); over(); in.tray_full=1; in.tank_present=0; REP(3,1,0,0,0,0);
    /* 끄고 켜도 남음, 꺼짐에서 해제, init은 잊음 */
    made(); over(); pw(); OUT(0,0,0,0,0); REP(5,0,0,0,0,0); ack(2); st(); in.unit_at_home=0; pw(); OUT(1,0,0,0,0); REP(20,1,0,0,0,0); in.boiler_temp_dc=925; ack(0); OUT(2,0,0,2,0);
    ready(); over(); pw(); in.boiler_temp_dc=900; ack(0); OUT(0,0,0,0,0); pw(); OUT(1,1,0,0,0);
    ready(); over(); in.btn_ack=1; in.boiler_temp_dc=950; pw(); in.btn_ack=0; OUT(0,0,0,0,0); fc=0; ctrl_init(); st(); OUT(0,0,0,0,0);
    /* 고장 정지로 켜짐: 헹굼은 해제할 때 판단 */
    for (int c=0;c<2;c++) { ready(); over(); pw(); st(); in.boiler_temp_dc=c?1000:500; pw(); st(); in.boiler_temp_dc=c?500:950; ack(0); OUT(c?1:2,c,0,0,0); in.boiler_temp_dc=950; st(); if (c) RN(0); else OUT(2,0,0,0,0); }
    /* 켤 때 헹굼 중 고장: 해제한 뒤 다시 헹굼. 마쳤으면 다시 안 함 */
    on_rinse(); in.flow_dml=0; RRN(29,0); FS(3); in.boiler_temp_dc=925; ack(0); OUT(1,1,0,0,0); in.boiler_temp_dc=930; st(); RN(0); in.flow_dml=20; RRN(14,0); st(); OUT(2,0,0,0,0);
    over(); in.boiler_temp_dc=950; ack(0); OUT(2,0,0,0,0); st(); OUT(2,0,0,0,0);
    /* 예약 중 고장: 해제하면 유닛이 돌아온 뒤 헹구고 꺼짐. 커피는 취소, 뜨거우면 식힘 */
    for (int c=0;c<2;c++) { to_brew(); pw(); over(); in.unit_at_press=0; in.flow_dml=0; in.boiler_temp_dc=c?1000:900; cw=!c; ack(0); if (c) { SV(5,0,1,2); in.boiler_temp_dc=950; cw=1; st(); } OUT(3,0,0,2,0); in.unit_at_home=1; cw=0; st(); rinse_off(); }
    to_brew(); pw(); over(); pw(); OUT(0,0,0,0,0);
    rst(950,0); pw(); st(); es(); pw(); over(); in.boiler_temp_dc=900; ack(0); OUT(0,0,0,0,0);
    /* 끌 때 헹굼 중 고장: 바로 꺼지고 번호 유지 */
    made(); pw(); RRN(29,0); fl(3); OUT(0,0,0,0,0); REP(3,0,0,0,0,0); ack(0); OUT(0,0,0,0,0);
    made(); in.tray_full=1; cw=1; pw(); in.boiler_temp_dc=0; REP(9,3,0,0,0,0); cw=0; fl(1); OUT(0,0,0,0,0);
    /* 스팀 중 고장은 취소, 밸브 닫힘 */
    to_steam(); over(); OUT(1,0,0,0,0); in.boiler_temp_dc=1200; ack(0); SV(5,0,1,0);
    /* 고장 정지에서는 자동으로 안 꺼지고, 해제한 주기부터 30분 */
    ready(); QUIET(17000,2); over(); QUIET(30000,1); in.boiler_temp_dc=950; ack(0); QUIET(17999,2); st(); OUT(0,0,0,0,0);
    /* 번호 없이 끄기와 겹치면 고장 */
    ready(); es(); in.tray_present=0; REP(17991,3,0,0,0,0); in.boiler_temp_dc=1500; REP(9,3,0,0,0,0); FS(2);
}
static void test_jam(void)
{
    /* 되빼는 중 도착, 반대쪽 끝이면 모터 정지 */
    to_raise(); REP(79,3,0,0,1,0); REP(4,3,0,0,2,0); in.unit_at_press=1; st(); OUT(3,0,0,0,1);
    ready(); es(); REP(69,3,0,1,0,0); REP(80,3,0,0,1,0); REP(10,3,0,0,0,0); REP(80,3,0,0,1,0); REP(10,3,0,0,0,0); REP(80,3,0,0,1,0); fl(4); OUT(2,0,0,0,0);
    /* 커피는 막고 온수·스팀·히터는 그대로. 물 부족 이유 표시도 없음 */
    es(); OUT(2,0,0,0,0); in.tank_level_ml=150; am(); OUT(2,0,0,0,0); hw(); SV(1,0,1,0); in.boiler_temp_dc=900; st(); SV(1,1,1,0); hw(); st(); sm(); SV(2,1,0,0); st(); sm(); OUT(2,1,0,0,0);
    /* 해제: 복귀 시작, 스위치가 여전히 둘 다 1이면 다시 고장. 커피가 다시 됨 */
    in.unit_at_home=1; in.unit_at_press=1; st(); ack(4); st(); in.unit_at_press=0; in.unit_at_home=0; in.tank_level_ml=1000; ack(0); OUT(2,1,0,2,0); in.boiler_temp_dc=950; REP(5,2,0,0,2,0); in.unit_at_home=1; st(); OUT(2,0,0,0,0); powder=0; cup(); OUT(2,0,0,0,0);
    /* 해제 뒤 복귀가 막히면 260주기 뒤 다시 고장 */
    to_raise(); jam2(3,79,1); fl(4); ack(0); OUT(2,0,0,2,0); jam2(2,79,0); fl(4); OUT(2,0,0,0,0);
    /* 취소한 주기의 온도: 식히는 중, 예열 중. 예약이면 꺼짐 */
    to_raise(); in.boiler_temp_dc=951; in.unit_at_home=in.unit_at_press=1; fl(4); SV(5,0,1,0);
    to_raise(); in.boiler_temp_dc=879; in.unit_at_home=in.unit_at_press=1; fl(4); OUT(1,1,0,0,0);
    to_raise(); pw(); in.unit_at_home=in.unit_at_press=1; fl(4); OUT(0,0,0,0,0);
    /* 끄고 켜기: 평소처럼 켜지되 복귀 안 함, 헹굼은 남겨 두고 준비, 해제하면 헹굼 */
    in.unit_at_home=in.unit_at_press=0; in.boiler_temp_dc=500; pw(); OUT(1,1,0,0,0); st(); in.boiler_temp_dc=930; st(); OUT(2,0,0,0,0); in.boiler_temp_dc=925; ack(0); OUT(1,1,0,2,0);
    in.unit_at_home=1; in.boiler_temp_dc=930; st(); RN(0); in.flow_dml=20; RRN(14,0); st(); OUT(2,0,0,0,0);
    /* 온수 중 해제하면 끝난 뒤 헹굼 */
    cold(1); in.unit_at_press=1; fl(4); OUT(1,1,0,0,0); in.boiler_temp_dc=950; st(); OUT(2,0,0,0,0); hw(); in.unit_at_press=0; ack(0); SV(1,0,1,0); hw(); OUT(1,0,0,0,0); st(); RN(0);
    /* 헹굼 중 걸림 */
    on_rinse(); in.unit_at_press=1; fl(4); OUT(2,0,0,0,0); in.unit_at_press=0; ack(0); OUT(1,0,0,0,0); st(); RN(0);
    /* 정지 고장과 겹침: 따로 해제 */
    ready(); in.unit_at_press=1; fl(4); over(); OUT(1,0,0,0,0); in.boiler_temp_dc=950; in.unit_at_home=in.unit_at_press=0; ack(4); OUT(2,0,0,0,0); st(); ack(0); OUT(2,0,0,2,0);
    ready(); in.boiler_temp_dc=0; nst(9); in.unit_at_press=1; FS(1); pw(); in.boiler_temp_dc=950; in.unit_at_press=0; ack(4); OUT(0,0,0,0,0); st(); ack(0); OUT(0,0,0,0,0);
    /* 자동 꺼짐은 평소대로, 헹구지 않음 */
    made(); in.unit_at_press=1; fl(4); QUIET(17998,2); st(); OUT(0,0,0,0,0);
}
static void test_powder(void)
{
    /* 온수를 더하던 중 고장 난 아메리카노가 다음 에스프레소에 영향을 주지 않음 */
    to_e(1,0,2,70); over(); in.flow_dml=0; in.two_cup_sw=0; in.strength=2; in.boiler_temp_dc=950; ack(0); in.unit_at_home=1; st(); cup(); OUT(2,0,0,0,0);
    /* 분쇄 중 고장, 껐다 켜도 남음. 빼내는 중 일시 정지는 가던 방향으로 */
    ready(); es(); nst(5); over(); pw(); in.boiler_temp_dc=950; ack(0); pw(); st(); OUT(2,0,0,0,0);
    es(); DR(1,0,1,0,0); in.unit_at_home=0; in.tray_present=0; RDR(3,1,0,0,0,0); in.tray_present=1; RDR(3,1,0,1,0,0); in.unit_at_press=1; st(); DR(1,0,2,0,0);
    in.unit_at_press=0; in.tray_present=0; RDR(3,1,0,0,0,0); in.tray_present=1; RDR(3,1,0,2,0,0); in.unit_at_home=1; st(); DR(1,1,0,0,0); RDR(69,1,1,0,0,0); st(); DR(1,0,1,0,0);
    /* 유닛이 원위치 밖에서 멈췄으면 복귀로 떨어짐 */
    to_raise(); over(); in.boiler_temp_dc=950; ack(0); OUT(2,0,0,2,0); in.unit_at_home=1; st(); st(); es(); DR(1,1,0,0,0);
    /* 빼내는 중 고장: 잔 수는 그대로, 기록 유지. 다음 잔에서 다시 빼냄 */
    ready(); es(); over(); in.boiler_temp_dc=950; ack(0); st(); es(); DR(1,0,1,0,0); over(); in.boiler_temp_dc=950; ack(0); st(); powder=1; count_is(1);
}
/* 라떼·우유 세척. ML: 우유 상태, 히터, 우유 밸브, 스팀 밸브, 물(펌프+온수), 모터. nc: 세척 표시 */
/* ms 0은 절전 라떼의 압력 빼기와 마지막 원위치 */
#define ML(ms,h,mv,sv,w,mo) CK(o.machine_state==3&&!o.service_state&&o.milk_state==(ms)&&o.latte_active==((ms)!=3)&&o.heater_on==(h)&&o.valve_milk==(mv)&&o.valve_steam==(sv)&&o.pump_on==(w)&&o.valve_hot_water==(w)&&o.unit_motor==(mo)&&!o.valve_brew&&!o.grinder_on)
#define RML(n,...) do { for (int i_=0;i_<(n);i_++) { st(); ML(__VA_ARGS__); } } while (0)
#define LG RML(1,1,1,0,0,0,0)
#define FOAM ML(2,0,1,1,0,0)
#define WASH ML(3,0,1,0,1,0)
#define NC(x) CK(o.need_milk_clean==(x))
static void la(void) { in.btn_latte=1; st(); in.btn_latte=0; }
static void mc(void) { in.btn_milk_clean=1; st(); in.btn_milk_clean=0; }
static void wash(void) { mc(); WASH; in.flow_dml=5; RML(149,3,0,1,0,1,0); st(); in.flow_dml=0; }
static void lready(void) { ready(); NC(0); }
/* 라떼를 받은 주기부터 G 첫 주기까지 */
static void espresso_part(int vol)
{
    int n=0; while (!o.unit_motor) { CK(o.grinder_on&&o.latte_active&&!o.milk_state); n++; st(); }
    CK(n==(in.two_cup_sw?100:70)); in.unit_at_home=0; st(); in.unit_at_press=1; in.flow_dml=20; n=0; st(); while (o.valve_brew) { CK(o.pump_on&&o.latte_active); n++; st(); } CK(n==vol/20);
    in.flow_dml=0; for (int i=0;i<19;i++) { st(); CK(!o.unit_motor&&!o.pump_on&&o.latte_active); } st(); CK(o.unit_motor==2); in.unit_at_press=0; in.unit_at_home=1; st(); ML(1,1,0,0,0,0);
}
static void to_g(void) { lready(); la(); espresso_part(400); }
static void to_h(void) { to_g(); in.boiler_temp_dc=1300; st(); FOAM; }
/* 라떼를 끝내고 다 식힌 준비 상태까지 */
static void latte_done(void) { to_h(); RML(199,2,0,1,1,0,0); st(); SV(5,0,1,0); in.boiler_temp_dc=950; st(); OUT(2,0,0,0,0); }
/* 세척 필요인 준비 상태. 이번에 켠 뒤로는 커피를 만들지 않음 */
static void dready(void) { latte_done(); pw(); rinse_off(); nst(6000); pw(); st(); OUT(2,0,0,0,0); NC(1); }
/* 신고 1~11: ctrl_init 직후부터 씻지 않고 재현 */
static void test_reports(void)
{
    ready(); NC(0); la(); espresso_part(400); in.boiler_temp_dc=1299; RML(50,1,1,0,0,0,0); la(); ML(1,1,0,0,0,0); in.boiler_temp_dc=1300; st(); FOAM; la(); FOAM; RML(198,2,0,1,1,0,0); st(); SV(5,0,1,0);   /* 1, 6 */
    in.flow_dml=5; in.boiler_temp_dc=951; RSV(100,5,0,1,0); in.boiler_temp_dc=950; st(); OUT(2,0,0,0,0); in.flow_dml=0;   /* 11 */
    ready(); in.milk_present=0; la(); QUIET(50,2); CK(!o.grinder_on); in.milk_present=1; la(); CK(o.grinder_on);   /* 2 */
    ready(); in.two_cup_sw=1; la(); int n=0; while (o.grinder_on) { n++; st(); } CK(n==100&&o.unit_motor==1); in.unit_at_home=0; in.unit_at_press=1; st(); n=0; while (o.valve_brew) { in.flow_dml=5; n++; st(); } CK(n==160);   /* 3 */
    ready(); in.two_cup_sw=1; la(); espresso_part(800); in.boiler_temp_dc=1300; RML(200,2,0,1,1,0,0); RML(30,2,0,0,0,0,0); RML(200,2,0,1,1,0,0); st(); SV(5,0,1,0);   /* 4 */
    ready(); la(); espresso_part(400); in.boiler_temp_dc=1300; RML(50,2,0,1,1,0,0); in.milk_present=0; st(); SV(5,0,1,0); in.milk_present=1; in.flow_dml=5; RSV(50,5,0,1,0);   /* 5 */
    latte_done(); QUIET(5998,2); NC(0); st(); NC(1); la(); OUT(2,0,0,0,0); cup(); OUT(2,0,0,0,0); NC(1); wash(); NC(0); la(); CK(o.grinder_on&&o.latte_active);   /* 7, 8 */
    latte_done(); QUIET(4800,2); la(); espresso_part(400); in.boiler_temp_dc=1300; RML(200,2,0,1,1,0,0); st(); in.boiler_temp_dc=950; QUIET(5999,2); NC(0); st(); NC(1);   /* 9 */
    latte_done(); pw(); rinse_off(); REP(6500,0,0,0,0,0); pw(); NC(1); st(); la(); OUT(2,0,0,0,0);   /* 10 */
}
static void ca(void) { in.btn_cancel=1; st(); in.btn_cancel=0; }
static void test_latte(void)
{
    /* 세척이 필요하면 라떼만 막힘. 전원이 새로 들어오면 잊음 */
    dready(); rst(950,1); on(); NC(0); dready(); la(); OUT(2,0,0,0,0); es(); OUT(3,0,1,0,0); CK(o.need_milk_clean);
    /* 1잔: G 히터 경계, H 200주기와 히터, 끝나면 식힘 */
    to_g(); in.boiler_temp_dc=1299; LG; in.boiler_temp_dc=1300; st(); FOAM; in.boiler_temp_dc=1290; RML(50,2,0,1,1,0,0); in.boiler_temp_dc=1289; RML(50,2,1,1,1,0,0); la(); ML(2,1,1,1,0,0); in.boiler_temp_dc=1300; in.tray_full=1; in.grounds_present=0; in.tank_level_ml=0; RML(98,2,0,1,1,0,0);
    in.tray_full=0; in.grounds_present=1; in.tank_level_ml=1000; st(); SV(5,0,1,0); in.flow_dml=5; ca(); in.boiler_temp_dc=950; st(); OUT(2,0,0,0,0); count_is(0);   /* 거품 중에 누른 라떼는 예약되므로 취소 */ latte_done(); count_is(1);
    /* 2잔: 200+30+200. 도중 스위치는 무관 */
    lready(); in.two_cup_sw=1; la(); espresso_part(800); in.two_cup_sw=0; in.boiler_temp_dc=1300; RML(200,2,0,1,1,0,0); RML(30,2,0,0,0,0,0); RML(200,2,0,1,1,0,0); st(); SV(5,0,1,0);
    /* E가 끝난 주기에 이미 130℃여도 G. 95℃ 이하로 끝나면 준비 */
    to_g(); in.boiler_temp_dc=1300; st(); FOAM; in.boiler_temp_dc=940; RML(199,2,1,1,1,0,0); st(); OUT(2,0,0,0,0);
    /* 시작 막기: 우유통, 물, 물받이, 찌꺼기통. 에스프레소+라떼, 라떼+온수. 막힌 라떼+온수는 온수 */
    for (int c=0;c<4;c++) { lready(); if (!c) in.milk_present=0; if (c==1) in.tank_level_ml=99; if (c==2) in.tray_full=1; if (c==3) in.grounds_present=0; la(); OUT(2,0,0,0,0); }
    lready(); in.btn_espresso=1; la(); in.btn_espresso=0; OUT(3,0,1,0,0); CK(o.drink_type==1);
    lready(); in.btn_hot_water=1; la(); in.btn_hot_water=0; CK(o.latte_active&&o.grinder_on);
    lready(); in.milk_present=0; in.btn_hot_water=1; la(); in.btn_hot_water=0; SV(1,0,1,0);
    lready(); in.tank_level_ml=150; in.btn_americano=1; la(); in.btn_americano=0; CK(o.latte_active&&!o.need_water);
    /* H에서 우유통·물받이 빠짐, 2잔의 쉬는 동안. G에서는 계속하고 H 직전에 판단 */
    for (int c=0;c<2;c++) { to_h(); RML(10,2,0,1,1,0,0); if (c) in.tray_present=0; else in.milk_present=0; st(); SV(5,0,!c,0);
        to_g(); if (c) in.tray_present=0; else in.milk_present=0; in.grounds_present=0; RML(20,1,1,0,0,0,0); in.boiler_temp_dc=1300; st(); SV(5,0,!c,0); in.tray_present=in.milk_present=in.grounds_present=1; in.boiler_temp_dc=950; if (c) nst(1); else st(); OUT(2,0,0,0,0); QUIET(6100,2); NC(0);
        to_g(); if (c) in.tray_present=0; else in.milk_present=0; st(); in.tray_present=in.milk_present=1; in.boiler_temp_dc=1300; st(); FOAM; }
    lready(); in.two_cup_sw=1; la(); espresso_part(800); in.boiler_temp_dc=1300; RML(200,2,0,1,1,0,0); RML(5,2,0,0,0,0,0); in.milk_present=0; st(); SV(5,0,1,0);
    /* 우유통은 0~E에서 빠져도 됨. 추출 중 물통이 빠지면 우유 단계 없음, D 이후는 계속 */
    lready(); la(); nst(70); in.unit_at_home=0; in.unit_at_press=1; st(); CK(o.valve_brew); in.tank_present=0; st(); CK(!o.pump_on&&o.latte_active); nst(19); st(); CK(o.unit_motor==2&&o.latte_active); in.unit_at_press=0; in.unit_at_home=1; st(); OUT(2,0,0,0,0); CK(!o.latte_active);
    to_g(); in.tank_present=0; in.boiler_temp_dc=1300; st(); FOAM;
    /* 예약: G와 H, 끝난 주기의 전원. 식힌 뒤 헹구고 꺼짐. 세척 버튼은 무시 */
    for (int c=0;c<3;c++) { to_g(); if (!c) pw(); in.boiler_temp_dc=1300; st(); RML(198,2,0,1,1,0,0); if (c==1) pw(); else st(); FOAM; if (c==2) pw(); else st(); SV(5,0,1,0); mc(); SV(5,0,1,0); sm(); SV(5,0,1,0); in.boiler_temp_dc=950; st(); rinse_off(); }
    /* 6.14: 10분 */
    to_g(); RML(5999,1,1,0,0,0,0); st(); OUT(0,0,0,0,0); to_g(); RML(5999,1,1,0,0,0,0); in.boiler_temp_dc=1300; st(); FOAM;
    /* 고장: 정지 고장, 걸림, 예약 뒤 걸림 */
    to_h(); in.boiler_temp_dc=1500; RML(9,2,0,1,1,0,0); FS(2); CK(!o.valve_milk&&!o.latte_active&&!o.milk_state); in.boiler_temp_dc=950; ack(0); OUT(2,0,0,0,0);
    to_h(); in.unit_at_press=1; fl(4); SV(5,0,1,0); to_g(); in.boiler_temp_dc=900; in.unit_at_press=1; fl(4); OUT(2,1,0,0,0); la(); OUT(2,1,0,0,0); mc(); ML(3,1,1,0,1,0);
    to_h(); pw(); in.unit_at_press=1; fl(4); OUT(0,0,0,0,0);
    /* 일시 정지 */
    lready(); la(); in.grounds_present=0; REP(5,3,0,0,0,0); CK(o.latte_active); in.grounds_present=1; st(); CK(o.grinder_on);
}
static void test_milk_clean(void)
{
    /* 우유통과 무관, 도중 부족은 계속, 히터, 시작 주기 유량, 버튼 무시 */
    dready(); in.milk_present=0; mc(); WASH; in.flow_dml=5; in.tank_level_ml=0; in.tray_full=1; in.grounds_present=0; in.boiler_temp_dc=870; RML(148,3,1,1,0,1,0); mc(); ML(3,1,1,0,1,0); NC(1); in.tank_present=0; st(); OUT(1,1,0,0,0); NC(0);
    /* 막힘, 끊김은 씻은 것이 아님 */
    ready(); in.tank_level_ml=99; mc(); OUT(2,0,0,0,0); in.tank_level_ml=100; in.tray_present=0; mc(); OUT(2,0,0,0,0);
    for (int c=0;c<3;c++) { dready(); mc(); in.flow_dml=5; RML(149,3,0,1,0,1,0); if (c==2) { pw(); st(); pw(); OUT(1,0,0,0,0); NC(0); continue; }
        dready(); mc(); in.flow_dml=5; RML(148,3,0,1,0,1,0); if (c) in.tray_present=0; else in.tank_present=0; st(); OUT(2,0,0,0,0); NC(1); }
    dready(); mc(); st(); pw(); OUT(0,0,0,0,0); st(); pw(); NC(1);
    dready(); mc(); RML(29,3,0,1,0,1,0); FS(3); NC(1);
    /* 우선순위: 스팀이 먼저 */
    ready(); in.btn_milk_clean=1; sm(); in.btn_milk_clean=0; SV(2,1,0,0);
    /* 표시: 끝난 주기부터 6000, 다음 주기에 켜지고 그 주기의 라떼는 막힘 */
    latte_done(); QUIET(5998,2); NC(0); la(); OUT(2,0,0,0,0); NC(1); wash(); NC(0); la(); CK(o.latte_active);
    latte_done(); QUIET(5997,2); la(); CK(o.latte_active); espresso_part(400); NC(0); in.boiler_temp_dc=1300; RML(200,2,0,1,1,0,0); st(); NC(0); in.boiler_temp_dc=950; QUIET(5999,2); NC(0); st(); NC(1);
    /* 도중에 시간이 지난 채 우유 밸브 전에 끝남 */
    latte_done(); QUIET(5997,2); la(); espresso_part(400); in.milk_present=0; in.boiler_temp_dc=1300; NC(0); st(); SV(5,0,1,0); NC(1);
    /* 꺼져 있어도 셈, 고장 정지에서도 표시. 거품 중 고장도 기록 */
    latte_done(); pw(); rinse_off(); REP(7000,0,0,0,0,0); pw(); NC(1);
    to_h(); in.boiler_temp_dc=1500; nst(9); FS(2); nst(5999); NC(0); st(); NC(1);
    /* 식히는 중 예약: 다 식으면 씻음. 950인 주기의 눌림도 같음. 막히면 지움 */
    for (int c=0;c<3;c++) { to_steam(); sm(); in.flow_dml=5; st(); if (c!=1) { mc(); SV(5,0,1,0); st(); mc(); SV(5,0,1,0); st(); } in.boiler_temp_dc=c?950:870;
        if (c==2) in.tray_full=1; if (c==1) mc(); else st(); if (c==2) { OUT(2,0,0,0,0); in.tray_full=0; st(); OUT(2,0,0,0,0); continue; } ML(3,!c,1,0,1,0); RML(149,3,!c,1,0,1,0); st(); OUT(c?2:1,!c,0,0,0); NC(0); }
    /* 유량 0 횟수는 세척을 시작할 때 0부터 (15.4) */
    to_steam(); sm(); mc(); RSV(20,5,0,1,0); in.boiler_temp_dc=950; st(); WASH; RML(29,3,0,1,0,1,0); FS(3);
    /* 예약 뒤 스팀: 유지. 95℃ 이하로 끝나면 바로 씻음 */
    to_steam(); sm(); st(); mc(); st(); sm(); SV(2,0,0,0); in.boiler_temp_dc=940; st(); sm(); WASH;
    /* 예약은 고장·끄기 절차로 지워짐 */
    to_steam(); sm(); st(); mc(); in.flow_dml=5; over(); in.boiler_temp_dc=950; ack(0); OUT(2,0,0,0,0);
    made(); sm(); in.boiler_temp_dc=1000; st(); sm(); mc(); pw(); SV(5,0,1,0); in.boiler_temp_dc=950; st(); rinse_off();
    /* 세척은 사용: 끝난 뒤 30분. 끄려는 주기의 세척은 시작, 식히는 중의 예약은 시작이 아님 */
    ready(); QUIET(17000,2); wash(); QUIET(17999,2); mc(); WASH; ready(); QUIET(17999,2); st(); OUT(0,0,0,0,0);
    to_steam(); sm(); in.flow_dml=5; RSV(17999,5,0,1,0); mc(); OUT(0,0,0,0,0);
    /* 복귀와 동시에 */
    rst(950,0); pw(); st(); mc(); ML(3,0,1,0,1,2);
    /* 켤 때 눌려 있던 버튼 무시 */
    rst(950,1); in.btn_milk_clean=1; ctrl_init(); st(); pw(); QUIET(3,2);
}
/* 16장 절전 */
static void psave(void) { ready(); in.power_save_sw=1; in.boiler_temp_dc=910; REP(3,2,1,0,0,0); }  /* 히터가 켜진 준비 */
static void psave_release(void) {   /* D 첫 주기까지. 910도라 D에서 히터가 켜진다 */
    psave(); es(); OUT(3,0,0,0,0); REP(9,3,0,0,0,0); REP(70,3,0,1,0,0); st(); OUT(3,0,0,1,0); in.unit_at_home=0; REP(4,3,0,0,1,0);
    in.unit_at_press=1; in.flow_dml=20; st(); OUT(3,1,0,0,1); CK(o.load_w==1360); REP(19,3,1,0,0,1); st(); OUT(3,1,0,0,0); in.flow_dml=0; }
static void test_power(void)
{
    /* 한 잔: 분쇄 전 1초, D 다음 1초, 끝난 주기에 히터 복귀 */
    psave_release(); REP(19,3,1,0,0,0); REP(10,3,0,0,0,0); in.unit_at_press=0; REP(5,3,0,0,2,0); in.unit_at_home=1; st(); OUT(2,1,0,0,0);
    /* 이미 꺼져 있던 주기도 센다: 4주기면 6주기만, 10주기면 바로 */
    psave(); in.boiler_temp_dc=930; REP(4,2,0,0,0,0); es(); OUT(3,0,0,0,0); REP(5,3,0,0,0,0); st(); OUT(3,0,1,0,0);
    psave(); in.boiler_temp_dc=930; REP(10,2,0,0,0,0); es(); OUT(3,0,1,0,0);
    /* D 도중 꺼진 주기도 센다 */
    psave_release(); REP(15,3,1,0,0,0); in.boiler_temp_dc=930; REP(4,3,0,0,0,0); REP(6,3,0,0,0,0); st(); OUT(3,0,0,2,0);
    /* 요구 유지: 분쇄 중 92.5도가 되어도 추출에서 다시 켠다 */
    psave(); es(); REP(9,3,0,0,0,0); in.boiler_temp_dc=925; REP(70,3,0,1,0,0); in.unit_at_press=1; in.unit_at_home=0; st(); OUT(3,1,0,0,1);
    /* 대기 중 바꾼 농도는 반영, 스위치를 끄면 바로 시작 */
    psave(); in.strength=3; es(); REP(5,3,0,0,0,0); in.strength=1; REP(4,3,0,0,0,0); st(); OUT(3,0,1,0,0); in.strength=3; REP(49,3,0,1,0,0); st(); OUT(3,0,0,1,0);
    psave(); es(); REP(3,3,0,0,0,0); in.power_save_sw=0; st(); OUT(3,1,1,0,0); CK(o.load_w==1550);
    /* 도는 중에 켜면 히터만 끄고 계속. 그 뒤 모터는 모자란 만큼 기다림 */
    REP(65,3,1,1,0,0); in.power_save_sw=1; REP(4,3,0,1,0,0); REP(6,3,0,0,0,0); st(); OUT(3,0,0,1,0);
    /* 일시 정지: 히터가 요구를 따르고, 끼우면 1초 뒤 남은 만큼 분쇄 */
    psave(); es(); REP(9,3,0,0,0,0); REP(30,3,0,1,0,0); in.grounds_present=0; REP(5,3,1,0,0,0); in.grounds_present=1; REP(10,3,0,0,0,0); REP(40,3,0,1,0,0); st(); OUT(3,0,0,1,0);
    /* 되빼기 시간에 대기는 넣지 않고, 끝에 닿아 멈춘 동안에도 히터는 끈다 */
    psave(); es(); REP(9,3,0,0,0,0); REP(70,3,0,1,0,0);   /* 유닛이 원위치에서 못 떠남 */
    REP(80,3,0,0,1,0); REP(10,3,0,0,0,0); REP(80,3,0,0,1,0); REP(10,3,0,0,0,0); REP(80,3,0,0,1,0); fl(4); OUT(2,1,0,0,0);
    /* 켤 때 복귀가 히터보다 먼저. 원위치에 가면 바로 히터 */
    rst(500,0); in.power_save_sw=1; pw(); OUT(1,0,0,2,0); REP(5,1,0,0,2,0); in.unit_at_home=1; st(); OUT(1,1,0,0,0);
    /* 걸림 해제 뒤 복귀: 히터가 켜져 있었으면 1초 대기. 스팀은 그대로 */
    psave(); in.unit_at_press=1; fl(4); OUT(2,1,0,0,0); sm(); SV(2,1,0,0); in.unit_at_press=in.unit_at_home=0; ack(0); SV(2,0,0,0); RSV(9,2,0,0,0); RSV(80,2,0,0,2); RSV(10,2,0,0,1); in.unit_at_home=1; st(); SV(2,1,0,0);
    /* 아메리카노 온수는 모터 대기와 상관없이 시작 */
    psave(); in.btn_americano=1; st(); in.btn_americano=0; REP(9,3,0,0,0,0); REP(70,3,0,1,0,0); st(); in.unit_at_home=0; in.unit_at_press=1; in.flow_dml=20; REP(20,3,1,0,0,1); REP(20,3,1,0,0,0);
    for (int i=0;i<11;i++) { st(); CK(o.pump_on&&o.valve_hot_water&&!o.heater_on&&o.unit_motor==(i<10?0:2)); }
    in.unit_at_home=1; in.unit_at_press=0; st(); CK(o.drink_type==2&&o.heater_on&&o.pump_on&&o.load_w==1360);
    /* 대기 중 전원은 예약, 물받이가 빠지면 히터 복귀, 고장이면 취소 */
    psave(); es(); st(); in.tray_present=0; st(); OUT(3,1,0,0,0); in.tray_present=1; REP(10,3,0,0,0,0); st(); OUT(3,0,1,0,0);
    psave(); es(); in.unit_at_press=1; fl(4); OUT(2,1,0,0,0);
    /* 꺼져 있던 시간도 센다 */
    psave(); in.unit_at_home=0; pw(); OUT(0,0,0,0,0); REP(4,0,0,0,0,0); pw(); OUT(1,0,0,0,0); REP(4,1,0,0,0,0); st(); OUT(1,0,0,2,0);
}
/* bugs/8.md 1: 절전 라떼는 A-B-C-D-우유-E 순서 */
#define LE(h,mo) ML(0,h,0,0,0,mo)
#define RLE(n,h,mo) do { for (int i_=0;i_<(n);i_++) { st(); LE(h,mo); } } while (0)
static void ps_g(int two) {   /* G 첫 주기까지. 유닛은 압착 위치 */
    lready(); in.power_save_sw=1; in.two_cup_sw=two; REP(10,2,0,0,0,0); la(); CK(o.grinder_on&&o.latte_active); nst(two?99:69); st(); CK(o.unit_motor==1);
    in.unit_at_home=0; in.unit_at_press=1; in.flow_dml=20; st(); CK(o.valve_brew); nst(two?39:19); st(); LE(0,0); in.flow_dml=0; RLE(19,0,0); st(); ML(1,1,0,0,0,0); }
static void ps_h(void) { ps_g(0); in.boiler_temp_dc=1300; st(); FOAM; }
static void ps_home(void) { in.unit_at_press=0; RLE(5,0,2); in.unit_at_home=1; }
static void test_power_latte(void)
{
    /* 1잔: 거품이 끝나야 유닛이 움직이고, 원위치에 가야 라떼가 끝나 식힌다 */
    ps_h(); RML(199,2,0,1,1,0,0); st(); LE(0,2); ps_home(); st(); SV(5,0,1,0); in.flow_dml=5; in.boiler_temp_dc=950; st(); OUT(2,0,0,0,0);
    in.power_save_sw=0; QUIET(5998,2); NC(0); st(); NC(1);   /* 10분은 라떼가 끝난 주기부터 */
    /* 2잔. 거품 중 히터가 켜져 있었으면 1초 뒤 모터 */
    ps_g(1); in.boiler_temp_dc=1300; RML(200,2,0,1,1,0,0); RML(30,2,0,0,0,0,0); in.boiler_temp_dc=1280; RML(200,2,1,1,1,0,0); RLE(10,0,0); RLE(3,0,2);
    /* 거품 중·데우는 중 우유통 빠짐: 멈추고 유닛을 돌린 뒤 식힘 */
    ps_h(); in.milk_present=0; RLE(9,0,0); st(); LE(0,2); in.milk_present=1; ps_home(); st(); SV(5,0,1,0);
    ps_g(0); in.milk_present=0; RML(5,1,1,0,0,0,0); in.boiler_temp_dc=1300; RLE(10,0,0); st(); LE(0,2);
    /* 물받이가 빠지면 끼울 때까지 유닛도 멈춤 (4.7) */
    ps_h(); RML(9,2,0,1,1,0,0); in.tray_present=0; RLE(5,0,0); in.tray_present=1; st(); LE(0,2);
    /* 순서는 D가 끝날 때 정한다: 도중에 꺼도 그대로 */
    ps_g(0); in.power_save_sw=0; RML(5,1,1,0,0,0,0); in.boiler_temp_dc=1300; RML(200,2,0,1,1,0,0); st(); LE(0,2); ps_home(); st(); SV(5,0,1,0);
    to_g(); in.power_save_sw=1; in.boiler_temp_dc=1300; RML(200,2,0,1,1,0,0); st(); SV(5,0,1,0);
    /* 끄기 예약: 유닛을 돌린 뒤 식히고 헹구고 꺼짐 */
    ps_h(); pw(); FOAM; RML(198,2,0,1,1,0,0); st(); LE(0,2); ps_home(); st(); SV(5,0,1,0); in.boiler_temp_dc=950; st(); rinse_off();
    /* 고장이면 해제할 때 유닛을 원위치로 */
    ps_h(); in.boiler_temp_dc=1500; RML(9,2,0,1,1,0,0); FS(2); in.boiler_temp_dc=940; ack(0); OUT(2,0,0,2,0);
    ps_h(); in.unit_at_home=1; fl(4); SV(5,0,1,0);
    /* 추출 중 물통이 빠지면 우유 없이 바로 원위치 */
    lready(); in.power_save_sw=1; REP(10,2,0,0,0,0); la(); nst(70); in.unit_at_home=0; in.unit_at_press=1; st(); in.tank_present=0; st(); LE(0,0); RLE(19,0,0); st(); LE(0,2); in.unit_at_home=1; in.unit_at_press=0; st(); OUT(2,0,0,0,0);
    /* 에스프레소는 그대로 */
    psave_release(); REP(19,3,1,0,0,0); REP(10,3,0,0,0,0); st(); OUT(3,0,0,2,0);
}
/* 석회 제거 (17장). DS: 단계, 히터, 물, 모터 */
#define DS(d,h,w,mo) CK(o.descale_state==(d)&&o.machine_state==3&&!o.service_state&&!o.drink_type&&!o.rinse_active&&!o.latte_active&&!o.milk_state&&o.heater_on==(h)&&o.pump_on==(w)&&o.valve_hot_water==(w)&&o.unit_motor==(mo)&&!o.valve_brew&&!o.valve_steam&&!o.valve_milk&&!o.grinder_on)
#define RDS(n,...) do { for (int i_=0;i_<(n);i_++) { st(); DS(__VA_ARGS__); } } while (0)
static void hold(int n) { in.btn_descale=1; nst(n); in.btn_descale=0; }
static void ds1(void) { ready(); hold(29); OUT(2,0,0,0,0); in.btn_descale=1; st(); in.btn_descale=0; DS(1,0,1,0); in.boiler_temp_dc=600; }
/* 1의 첫 주기를 출력한 뒤부터 2의 첫 주기까지 */
static void dose(void) { in.flow_dml=20; RDS(49,1,0,1,0); st(); DS(2,0,0,0); in.flow_dml=0; }
static void ds2(void) { ds1(); dose(); }
static void ds3(void) { ds2(); for (int k=0;k<3;k++) { RDS(2999,2,0,0,0); st(); DS(1,0,1,0); dose(); } RDS(2999,2,0,0,0); st(); DS(3,0,0,0); }
static void ds4(void) { ds3(); in.tank_present=0; RDS(3,3,0,0,0); in.tank_present=1; st(); DS(4,0,1,0); }
static void ds_end(void) { in.flow_dml=20; RDS(149,4,0,1,0); st(); OUT(1,1,0,0,0); in.flow_dml=0; CK(!o.descale_state&&!o.need_descale); }
static void test_descale(void)
{
    /* 처음부터 끝까지. 끝나면 예열 후 준비, 커피 가능 */
    ds4(); ds_end(); in.boiler_temp_dc=940; st(); OUT(2,0,0,0,0); es(); OUT(3,0,1,0,0);
    /* 3초 누르기 */
    ready(); hold(29); st(); hold(29); st(); OUT(2,0,0,0,0); hold(30); DS(1,0,1,0);
    rst(950,1); in.btn_descale=1; pw(); REP(60,2,0,0,0,0); in.btn_descale=0; st(); hold(30); DS(1,0,1,0);
    rst(950,1); pw(); in.btn_descale=1; REP(60,2,0,0,0,0);   /* 준비가 되는 주기의 눌림 */
    ready(); in.btn_descale=1; nst(10); in.boiler_temp_dc=870; st(); in.boiler_temp_dc=930; REP(60,2,0,0,0,0);
    ready(); in.btn_descale=1; nst(29); hw(); SV(1,0,1,0); st(); hw(); REP(40,2,0,0,0,0);
    ready(); in.btn_descale=1; nst(29); pw(); OUT(0,0,0,0,0); st(); pw(); REP(40,2,0,0,0,0);
    ready(); in.unit_at_press=1; fl(4); in.unit_at_press=0; in.btn_descale=1; nst(5); ack(0); REP(40,2,0,0,0,0);
    /* 막힘: 30번째 주기에만 확인, 다시 눌러야 함 */
    ready(); in.tank_level_ml=99; hold(30); OUT(2,0,0,0,0); st(); in.btn_descale=1; nst(29); in.tank_level_ml=100; st(); DS(1,0,1,0);
    ready(); in.tray_full=1; in.btn_descale=1; nst(30); in.tray_full=0; REP(40,2,0,0,0,0); in.btn_descale=0; st();
    ready(); in.tray_present=0; hold(30); OUT(2,0,0,0,0);
    ready(); in.grounds_present=in.milk_present=0; hold(30); DS(1,0,1,0);
    /* 히터 58~60도 */
    ds2(); in.boiler_temp_dc=580; RDS(2,2,0,0,0); in.boiler_temp_dc=579; RDS(2,2,1,0,0); in.boiler_temp_dc=599; RDS(2,2,1,0,0); in.boiler_temp_dc=600; RDS(2,2,0,0,0);
    /* 통 문제로 멈춤. 멈춘 첫 주기의 유량은 더하고 그 뒤는 안 더함 */
    ds1(); in.flow_dml=20; RDS(20,1,0,1,0); in.tank_level_ml=99; RDS(5,1,0,0,0); in.tank_level_ml=100; st(); DS(1,0,1,0); RDS(28,1,0,1,0); st(); DS(2,0,0,0);
    ds1(); in.flow_dml=20; RDS(20,1,0,1,0); in.tray_full=1; RDS(5,1,0,0,0); in.tray_full=0; in.tray_present=0; st(); DS(1,0,0,0); in.tray_present=1; in.tank_present=0; st(); DS(1,0,0,0);
    in.tank_present=1; st(); DS(1,0,1,0);
    ds1(); in.flow_dml=20; RDS(49,1,0,1,0); in.tank_present=0; st(); DS(2,0,0,0); RDS(2999,2,0,0,0); st(); DS(1,0,0,0); in.tank_present=1; st(); DS(1,0,1,0);
    /* 급수 이상: 100mL 이상일 때만. 멈췄다 켜면 새로 센다 */
    ds1(); RDS(29,1,0,1,0); FS(3); ack(0); DS(1,0,1,0); RDS(29,1,0,1,0); in.tank_level_ml=99; RDS(40,1,0,0,0); in.tank_level_ml=100; RDS(30,1,0,1,0); FS(3);
    /* 고장 뒤 남은 양만. 고장 난 주기의 유량도 더함 */
    ds1(); in.flow_dml=20; RDS(20,1,0,1,0); in.boiler_temp_dc=1700; RDS(9,1,0,1,0); FS(1); in.boiler_temp_dc=1000; REP(5,1,0,0,0,0); ack(0); DS(1,0,1,0); RDS(19,1,0,1,0); st(); DS(2,0,0,0);
    /* 고장 난 주기에 양이 찼으면 해제 때 켜지 않고 다음 단계로 */
    ds1(); in.flow_dml=20; RDS(40,1,0,1,0); in.boiler_temp_dc=1700; RDS(9,1,0,1,0); FS(1); in.boiler_temp_dc=600; ack(0); DS(1,0,0,0); st(); DS(2,0,0,0);
    /* 담금 중 고장: 표시한 주기만 센다. 꺼졌다 켜도 이어서 */
    ds2(); RDS(990,2,0,0,0); in.boiler_temp_dc=0; RDS(9,2,1,0,0); FS(1); in.boiler_temp_dc=600; REP(500,1,0,0,0,0); pw(); OUT(0,0,0,0,0); nst(100); pw(); OUT(1,0,0,0,0); st();
    ack(0); DS(2,0,0,0); RDS(1999,2,0,0,0); st(); DS(1,0,1,0);
    ds2(); in.boiler_temp_dc=1700; RDS(9,2,0,0,0); FS(1); pw(); OUT(0,0,0,0,0); in.boiler_temp_dc=1000; ack(0); OUT(0,0,0,0,0); in.unit_at_home=0; pw(); DS(2,0,0,2); in.unit_at_home=1; RDS(2989,2,0,0,0); st(); DS(1,0,1,0);
    /* 새 물: 물통을 빼야 하고 100mL 이상 */
    ds3(); in.tank_level_ml=1800; RDS(5,3,0,0,0); in.tank_present=0; st(); in.tank_present=1; in.tank_level_ml=99; RDS(5,3,0,0,0); in.tray_full=1; in.tank_level_ml=100; RDS(3,4,0,0,0); in.tray_full=0; st(); DS(4,0,1,0);
    in.flow_dml=20; RDS(10,4,0,1,0); in.tank_present=0; RDS(5,4,0,0,0); in.tank_present=1; RDS(139,4,0,1,0); st(); OUT(1,1,0,0,0);
    /* 고장 정지 때 뺀 것은 세지 않는다 */
    ds3(); in.tank_present=0; st(); in.boiler_temp_dc=1700; RDS(9,3,0,0,0); FS(1); in.boiler_temp_dc=600; in.tank_present=1; ack(0); RDS(5,3,0,0,0); in.tank_present=0; st(); in.tank_present=1; st(); DS(4,0,1,0);
    /* 전원과 다른 버튼은 무시. 걸림 고장이면 바로 꺼지고 다시 켜면 이어서 */
    ds2(); pw(); DS(2,0,0,0); es(); hw(); sm(); mc(); DS(2,0,0,0); hold(40); DS(2,0,0,0);
    ds1(); in.flow_dml=20; RDS(10,1,0,1,0); in.unit_at_press=1; fl(4); DS(1,0,1,0); in.unit_at_press=0; RDS(5,1,0,1,0); pw(); OUT(0,0,0,0,0); st(); pw(); DS(1,0,1,0); ack(0); DS(1,0,1,0); RDS(31,1,0,1,0); st(); DS(2,0,0,0);
    /* 커피를 만든 뒤여도 걸림 고장이면 헹구지 않고 꺼진다 */
    to_release(); finish(2,0); hold(30); DS(1,0,1,0); in.unit_at_press=1; fl(4); pw(); OUT(0,0,0,0,0);
    /* 60도 미만에서 다시 켰으면 석회 제거 뒤 헹굼 */
    ds4(); in.unit_at_press=1; fl(4); in.unit_at_press=0; pw(); st(); in.boiler_temp_dc=590; pw(); DS(4,0,1,0); in.boiler_temp_dc=600; ack(0); in.flow_dml=20; RDS(149,4,0,1,0); st(); OUT(1,1,0,0,0); in.flow_dml=0; in.boiler_temp_dc=930; st(); RN(0);
    /* 끝날 때 뜨거우면 식힌다 */
    ds4(); in.boiler_temp_dc=1000; in.flow_dml=20; RDS(149,4,0,1,0); st(); SV(5,0,1,0);
    /* 방치 30분 */
    ds3(); RDS(17999,3,0,0,0); st(); OUT(0,0,0,0,0); st(); in.boiler_temp_dc=1000; pw(); DS(3,0,0,0); in.tank_present=0; RDS(17999,3,0,0,0); in.tank_present=1; st(); DS(4,0,1,0);
    ds1(); in.tray_full=1; RDS(18000,1,0,0,0); in.tray_full=0; st(); DS(1,0,1,0); in.tray_full=1; RDS(18000,1,0,0,0); st(); OUT(0,0,0,0,0);
    /* 사용으로 친다: 끝난 뒤 30분을 새로 센다 */
    ds4(); ds_end(); in.boiler_temp_dc=940; nst(17999); OUT(2,0,0,0,0); st(); OUT(0,0,0,0,0);
    /* 자동 꺼짐 주기에 3초를 채우면 시작 */
    ready(); nst(17970); in.btn_descale=1; nst(29); OUT(2,0,0,0,0); st(); DS(1,0,1,0); in.btn_descale=0;
    /* 절전에서 복귀 중이면 히터를 끈다 */
    rst(950,0); in.power_save_sw=1; pw(); st(); hold(30); DS(1,0,1,2); in.boiler_temp_dc=500; st(); DS(1,0,1,2); in.unit_at_home=1; st(); DS(1,1,1,0);
    /* 50L 표시: 온수 250번. 꺼지면 끄고 켜면 바로. 아무것도 막지 않음 */
    ready(); in.flow_dml=20; for (int k=0;k<250;k++) { hw(); nst(99); CK(!o.need_descale); st(); OUT(2,0,0,0,0); } CK(o.need_descale);
    st(); pw(); OUT(0,0,0,0,0); st(); pw(); CK(o.need_descale); st(); es(); OUT(3,0,1,0,0); ready(); CK(!o.need_descale);
    ready(); in.flow_dml=20; for (int k=0;k<249;k++) { hw(); nst(100); } hw(); nst(99); CK(!o.need_descale); in.flow_dml=19; st(); CK(!o.need_descale); in.flow_dml=20; st(); CK(o.need_descale); in.flow_dml=0; st();
    hold(30); in.boiler_temp_dc=600; dose(); CK(o.need_descale); for (int k=0;k<3;k++) { nst(3000); dose(); } nst(3000); DS(3,0,0,0); CK(o.need_descale); in.tank_present=0; st(); in.tank_present=1; st(); ds_end();
}
/* 아무 입력에나 지켜져야 하는 것 */
static unsigned rs=1; static int rn(int n) { rs=rs*1103515245u+12345u; return (int)((rs>>16)&0x7fff)%n; }
/* 커피 예약 (18장) */
#define Q(n) CK(o.queue_count==(n))
static int gl(void) { int n=0; while (o.grinder_on) { n++; st(); } return n; }
/* 분쇄가 끝난 주기부터 E가 끝난 주기까지 */
static void rest_cup(void) { in.unit_at_home=0; in.unit_at_press=1; in.flow_dml=20; st(); while (o.valve_brew) st(); in.flow_dml=0; while (!o.unit_motor) st(); in.unit_at_press=0; in.unit_at_home=1; st(); }
/* 에스프레소를 만들며 예약 a, b(0 없음). 끝난 주기까지 */
static void press(int d) { in.btn_espresso=d==1; in.btn_americano=d==2; in.btn_latte=d==3; st(); in.btn_espresso=in.btn_americano=in.btn_latte=0; st(); }
static void brew_q(int a, int b) { ready(); es(); st(); if (a) press(a); if (b) press(b); gl(); rest_cup(); CK(o.machine_state==2); Q((a!=0)+(b!=0)); }
static void waitn(int n, int q) { while (n--) { st(); CK((o.machine_state==1||o.machine_state==2)&&!o.pump_on&&!o.grinder_on); Q(q); } }
static void test_queue(void)
{
    /* 순서, 두 건까지, 끝난 주기부터 50주기 뒤 시작, 농도와 잔 수 기억 */
    ready(); es(); st(); in.strength=3; press(1); Q(1); in.strength=0; in.two_cup_sw=1; press(2); Q(2); press(3); Q(2); hw(); sm(); Q(2); in.two_cup_sw=0; in.strength=1;
    gl(); rest_cup(); OUT(2,0,0,0,0); Q(2); waitn(49,2); st(); OUT(3,0,1,0,0); CK(o.drink_type==1); Q(1); CK(gl()==90); rest_cup(); OUT(2,0,0,0,0);
    waitn(49,1); st(); CK(o.drink_type==2&&o.grinder_on); Q(0); CK(gl()==100);
    brew_q(1,0); in.strength=1; waitn(49,1); st(); CK(gl()==70);   /* 다이얼 0은 2로 */
    /* 시작하는 주기에 누름: 자리가 있으면 예약, 차 있었으면 무시 */
    brew_q(1,0); waitn(49,1); in.btn_latte=1; st(); in.btn_latte=0; CK(o.drink_type==1); Q(1);
    brew_q(1,1); waitn(49,2); in.btn_latte=1; st(); in.btn_latte=0; CK(o.drink_type==1); Q(1);
    /* 끝난 주기의 눌림도 예약. 기다리는 동안의 눌림은 뒤에 예약하고 5초는 그대로 */
    ready(); es(); st(); gl(); in.unit_at_home=0; in.unit_at_press=1; in.flow_dml=20; st(); while (o.valve_brew) st(); in.flow_dml=0; while (!o.unit_motor) st(); in.unit_at_press=0; in.unit_at_home=1; es(); OUT(2,0,0,0,0); Q(1);
    waitn(20,1); press(2); Q(2); hw(); sm(); OUT(2,0,0,0,0); waitn(25,2); st(); CK(o.drink_type==1); Q(1);
    /* 취소: 만드는 중, 기다리는 중, 시작할 주기. 함께 눌린 커피는 버리고 그 뒤는 바로 시작 */
    ready(); es(); st(); press(1); press(3); ca(); Q(0); CK(o.grinder_on&&o.drink_type==1); gl(); rest_cup(); waitn(300,0); es(); CK(o.grinder_on);
    brew_q(1,3); waitn(49,2); in.btn_cancel=in.btn_espresso=1; st(); in.btn_cancel=in.btn_espresso=0; OUT(2,0,0,0,0); Q(0); st(); es(); CK(o.grinder_on);
    ready(); in.btn_cancel=in.btn_espresso=1; st(); CK(o.grinder_on);   /* 예약이 없으면 무시 */
    /* 전원: 예약을 지우고 끝까지 만든 뒤 꺼짐. 그 뒤 눌림은 예약 안 함 */
    ready(); es(); st(); press(1); pw(); Q(0); CK(o.grinder_on); press(1); Q(0); gl(); rest_cup(); rinse_off(); on(); waitn(100,0);
    brew_q(1,1); st(); pw(); Q(0); rinse_off(); on(); waitn(100,0);
    /* 물받이를 뺐다 끼우면 5초를 새로 셈 */
    brew_q(1,0); waitn(30,1); in.tray_present=0; waitn(10,1); in.tray_present=1; waitn(50,1); st(); CK(o.grinder_on);
    /* 식은 채 끝나면 데운 뒤. 5초는 예열 중에도 셈 */
    ready(); es(); st(); press(1); gl(); in.boiler_temp_dc=870; rest_cup(); OUT(1,1,0,0,0); waitn(200,1); in.boiler_temp_dc=930; st(); OUT(2,0,0,0,0); Q(1); st(); CK(o.grinder_on);
    /* 막힘 3분: 끝난 주기부터 막힘 → 50주기 뒤 차례 → 1800주기를 센 다음 주기에 지움 */
    brew_q(1,1); in.grounds_present=0; waitn(1849,2); st(); OUT(2,0,0,0,0); Q(0); in.grounds_present=1; waitn(100,0);
    brew_q(1,1); in.grounds_present=0; waitn(1849,2); in.grounds_present=1; waitn(50,2); st(); CK(o.grinder_on); Q(1);
    /* 막힌 동안 온수·스팀은 차례가 온 뒤에만. 그동안에도 3분을 셈 */
    brew_q(1,0); in.grounds_present=0; waitn(10,1); hw(); OUT(2,0,0,0,0); waitn(39,1); hw(); SV(1,0,1,0); Q(1); st(); hw(); OUT(2,0,0,0,0); Q(1); st(); sm(); SV(2,1,0,0); nst(1794); Q(1); st(); Q(0); SV(2,1,0,0);
    /* 물이 모자란 아메리카노: need_water를 켜고 기다림. 뒤의 것을 먼저 만들지 않음 */
    ready(); es(); st(); press(2); press(1); gl(); in.tank_level_ml=159; rest_cup(); CK(o.need_water); waitn(100,2); CK(o.need_water); in.tank_level_ml=160; st(); CK(!o.need_water&&o.drink_type==2&&o.grinder_on); Q(1);
    /* 만들 수 없는 라떼만 지우고 다음 것을 바로 시작 */
    brew_q(3,1); in.milk_present=0; waitn(49,2); st(); CK(o.drink_type==1&&o.grinder_on); Q(0);
    brew_q(3,3); in.milk_present=0; waitn(49,2); st(); OUT(2,0,0,0,0); Q(0); in.milk_present=1; waitn(100,0);
    brew_q(3,2); in.milk_present=0; in.tank_level_ml=150; waitn(49,2); st(); OUT(2,0,0,0,0); Q(1); CK(o.need_water); waitn(1799,1); st(); Q(0);
    brew_q(3,0); in.milk_present=0; waitn(40,1); in.milk_present=1; waitn(9,1); st(); CK(o.latte_active);
    /* 세척이 필요하면 라떼 예약은 지움. 기다리는 동안 씻으면 만듦 */
    dready(); es(); st(); press(3); gl(); rest_cup(); waitn(49,1); st(); OUT(2,0,0,0,0); Q(0);
    dready(); es(); st(); press(3); gl(); rest_cup(); waitn(10,1); in.flow_dml=20; mc(); ML(3,0,1,0,1,0); Q(1); RML(149,3,0,1,0,1,0); es(); in.flow_dml=0; OUT(2,0,0,0,0); Q(1); NC(0); waitn(49,1); st(); CK(o.latte_active&&o.grinder_on);
    /* 라떼 뒤: 식는 동안 무시하고, 다 식은 주기부터 5초. 세척 예약은 먼저 */
    to_h(); la(); Q(1); st(); la(); Q(2); while (o.milk_state) st(); SV(5,0,1,0); in.flow_dml=5; nst(100); sm(); SV(5,0,1,0); Q(2); ca(); Q(0); es(); Q(0); SV(5,0,1,0);
    to_h(); es(); while (o.milk_state) st(); in.flow_dml=5; nst(100); Q(1); in.boiler_temp_dc=950; st(); in.flow_dml=0; OUT(2,0,0,0,0); waitn(49,1); st(); CK(o.drink_type==1);
    to_h(); es(); while (o.milk_state) st(); in.flow_dml=5; mc(); SV(5,0,1,0); in.boiler_temp_dc=950; st(); ML(3,0,1,0,1,0); Q(1); nst(150); OUT(2,0,0,0,0); in.flow_dml=0; waitn(49,1); st(); CK(o.grinder_on);
    /* 정지 고장: 남겨 두었다가 해제되면 5초 뒤. 확인과 취소가 함께면 지움. 전원이면 지움 */
    for (int c=0;c<3;c++) { ready(); es(); st(); press(1); press(2); gl(); in.unit_at_home=0; in.unit_at_press=1; st(); nst(29); FS(3); Q(2); es(); Q(2); in.unit_at_press=0; in.unit_at_home=1; nst(300); Q(2);
        if (c==2) { fc=3; pw(); Q(0); continue; } in.btn_cancel=c; ack(0); in.btn_cancel=0; OUT(2,0,0,0,0); if (c) { Q(0); waitn(100,0); } else { waitn(49,2); st(); CK(o.drink_type==1); Q(1); } }
    /* 걸림 고장: 예약은 남고 온수는 됨, 커피는 예약 안 됨 */
    ready(); es(); st(); press(1); gl(); in.unit_at_home=0; in.unit_at_press=1; st(); in.unit_at_home=1; fl(4); OUT(2,0,0,0,0); Q(1); in.unit_at_press=0; nst(200); Q(1); es(); Q(1); OUT(2,0,0,0,0); hw(); SV(1,0,1,0); st(); hw(); Q(1); st();
    ack(0); OUT(2,0,0,0,0); waitn(49,1); st(); CK(o.drink_type==1&&o.unit_motor==1);   /* 가루부터 빼냄 */
    /* 물통이 빠져 취소돼도 예약은 남음 */
    ready(); es(); st(); press(1); gl(); in.unit_at_home=0; in.unit_at_press=1; st(); in.tank_present=0; st(); CK(!o.pump_on); while (!o.unit_motor) st(); in.unit_at_press=0; in.unit_at_home=1; st(); OUT(2,0,0,0,0); waitn(200,1); in.tank_present=1; st(); CK(o.grinder_on);
    /* 신고: 차례에 물이 모자라 100초 기다린 뒤 채우면 바로 만듦. 0 수위, 1 물통 빠짐. 절전이면 1초 뒤 분쇄 */
    for (int c=0;c<4;c++) { brew_q(1,1); if (c&1) in.tank_present=0; else in.tank_level_ml=99; waitn(1050,2); in.tank_present=1; in.tank_level_ml=1000; if (c&2) { in.power_save_sw=1; in.boiler_temp_dc=900; } st(); CK(o.drink_type==1); Q(1); if (c&2) nst(10); CK(o.grinder_on); }
    /* 차례가 막 지나 채워도 바로. 차례 전에 채우면 이전대로 5초를 새로 셈 */
    brew_q(1,0); in.tank_level_ml=99; waitn(51,1); in.tank_level_ml=1000; st(); CK(o.grinder_on);
    brew_q(1,0); in.tank_level_ml=99; waitn(30,1); in.tank_level_ml=1000; waitn(50,1); st(); CK(o.grinder_on);
    /* 물받이 문제는 이전대로 풀린 뒤 5초. 물까지 겹치면 물받이를 끼운 때부터 */
    brew_q(1,0); in.tray_present=0; waitn(1000,1); in.tray_present=1; waitn(50,1); st(); CK(o.grinder_on);
    brew_q(1,0); in.tray_present=0; in.tank_level_ml=99; waitn(1000,1); in.tray_present=1; waitn(20,1); in.tank_level_ml=1000; waitn(30,1); st(); CK(o.grinder_on);
    /* 예약 대기에서 석회 제거는 무시. 취소한 뒤에도 다시 눌러야 함 */
    brew_q(1,0); in.grounds_present=0; st(); in.btn_descale=1; nst(100); ca(); nst(100); CK(!o.descale_state&&o.machine_state==2); in.btn_descale=0; st(); in.btn_descale=1; nst(30); CK(o.descale_state==1);
    /* 자동 꺼짐과 겹침: 차례가 된 주기면 시작하고, 5초가 덜 찼으면 예약을 지우고 끄기 절차. 우유 세척은 사용이라 새로 셈 */
    for (int c=0;c<2;c++) { to_h(); es(); while (o.milk_state) st(); in.flow_dml=5; in.boiler_temp_dc=951; nst(17949+c); Q(1); SV(5,0,1,0); in.boiler_temp_dc=950; st(); in.flow_dml=0; OUT(2,0,0,0,0); waitn(49-c,1); st(); if (c) { RN(0); Q(0); } else { CK(o.drink_type==1&&o.grinder_on); Q(0); } }
    /* 절전: 예약도 히터를 끄고 1초 기다렸다가 분쇄 */
    brew_q(1,0); in.power_save_sw=1; in.boiler_temp_dc=900; waitn(49,1); CK(o.heater_on); for (int i=0;i<10;i++) { st(); CK(o.drink_type==1&&!o.heater_on&&!o.grinder_on); Q(0); } st(); CK(o.grinder_on);
    /* 통이 빠진 채 30분이 지나 꺼지면 예약도 지움 */
    ready(); es(); st(); press(1); Q(1); in.tray_present=0; nst(18000); Q(1); st(); CK(!o.machine_state); Q(0);
    /* init은 지움 */
    brew_q(1,1); rst(950,1); on(); waitn(100,0);
}
static void test_random(int descaling)
{
    static const int temps[]={0,500,600,870,900,925,930,940,950,1000,1290,1300,1440,1500,1601};
    rst(500,1); int foamed=0, lasts=0, hot=0, pos=0, stuck=0, dry=0, last=0, pm=0, run=0, left=0, foams=0, washes=0, lit=0;
    int ds=0, round=0, soak=0, away=0, pump=0, held=0, done=0, cut=0, need=0; long vol=0, total=0;   /* 석회 제거 모델. ds: 남은 단계 */
    for (long i=0;i<3000000;i++) {
        if (!rn(300)) in.boiler_temp_dc=temps[rn(15)]; else if (!rn(20)) in.boiler_temp_dc=940;
        in.btn_power=!rn(400); in.btn_ack=!rn(60); in.btn_espresso=!rn(30); in.btn_americano=!rn(60); in.btn_hot_water=!rn(150); in.btn_steam=!rn(300); in.btn_latte=!rn(40); in.btn_milk_clean=!rn(300); in.btn_cancel=!rn(1500);
        if (!rn(500)) in.milk_present=0; else if (!rn(50)) in.milk_present=1; if (o.milk_state==1&&!rn(100)) in.boiler_temp_dc=1300;
        if (!rn(500)) in.tray_present=!in.tray_present; else if (!rn(50)) in.tray_present=1;
        if (!rn(500)) in.tank_present=!in.tank_present; else if (!rn(50)) in.tank_present=1;
        if (!rn(700)) in.grounds_present=0; else if (!rn(60)) in.grounds_present=1;
        if (!rn(500)) stuck=!rn(3); if (!rn(500)) dry=!rn(4);
        in.two_cup_sw=rn(2); in.strength=rn(5); in.tank_level_ml=rn(200)?1000:50;
        in.flow_dml=o.pump_on&&!dry?1+rn(20):0;
        if (!stuck) pos+=o.unit_motor==1?1:o.unit_motor==2?-1:0;
        if (pos<0) pos=0; if (pos>20) pos=20;
        in.unit_at_home=pos==0; in.unit_at_press=pos==20;
        if (!rn(400)) in.power_save_sw=!in.power_save_sw;
        if (descaling&&held<=0&&!rn(200)) held=20+rn(30);
        in.btn_descale=held-->0;
        { int pd=o.descale_state, pf=o.fault_code; ctrl_step(&in,&o); model(); int d=o.descale_state, bad=!in.tank_present||in.tank_level_ml<100||!in.tray_present||in.tray_full;
          if (pump) { total+=in.flow_dml; if (pd==1||pd==4) vol+=in.flow_dml; }
          if (pd&&!pf) CK(o.machine_state);   /* 전원 버튼으로 꺼지지 않음 */
          int was=ds;
          if (!ds&&d) { CK(d==1&&pd==0&&!bad); ds=1; round=1; vol=0; soak=0; }
          else if (ds==1&&d==2) { CK(vol>=1000&&vol<1020); ds=2; soak=0; }
          else if (ds==2&&d==1) { CK(soak==3000&&round<4); ds=1; round++; vol=0; }
          else if (ds==2&&d==3) { CK(soak==3000&&round==4); ds=3; away=0; }
          else if (ds==3&&d==4) { CK(away&&in.tank_present&&in.tank_level_ml>=100); ds=4; vol=0; }
          else if (ds==4&&!d&&vol>=3000&&o.machine_state&&(o.fault_code==0||o.fault_code==4)) { ds=0; total=0; done++; }
          CK(!d||d==ds); if (d==2) soak++; if (d!=3) away=0; else if (!in.tank_present) away=1;
          if (ds) { cut+=!d; CK(!o.grinder_on&&!o.valve_brew&&!o.valve_steam&&!o.valve_milk&&(!o.valve_hot_water||d==1||d==4)); CK(d||!o.machine_state||(o.fault_code>=1&&o.fault_code<=3));
              if (d) CK(o.machine_state==3&&!o.service_state&&!o.drink_type&&!o.latte_active&&!o.milk_state&&!o.rinse_active);
              if ((d==1||d==4)&&was) CK(o.pump_on==(!bad&&vol<(d==1?1000:3000))); if (d&&in.boiler_temp_dc>=600) CK(!o.heater_on); }
          CK(o.need_descale==(o.machine_state&&total>=500000)); need+=o.need_descale; pump=o.pump_on; }
        power_ck(); hot+=in.power_save_sw&&o.heater_on; int s=o.machine_state, f=o.fault_code;
        CK(f>=0&&f<=4); if (f>=1&&f<=3) CK(s<=1&&!o.heater_on&&!o.grinder_on&&!o.unit_motor&&!o.pump_on&&!o.valve_brew&&!o.valve_hot_water&&!o.valve_steam&&!o.service_state&&!o.drink_type&&!o.rinse_active);
        if (f==4) CK(!o.unit_motor&&!o.drink_type&&!o.rinse_active&&!o.grinder_on);
        if (!s) CK(!o.heater_on&&!o.grinder_on&&!o.unit_motor&&!o.pump_on&&!o.valve_steam);
        CK(o.pump_on==(o.valve_brew||o.valve_hot_water)); CK(!(o.valve_brew&&o.valve_hot_water)); if (o.grinder_on||o.valve_brew) CK(!o.unit_motor);
        if (last&&!f) CK(in.btn_ack); last=f;
        /* 우유 기록을 출력만으로 따로 계산해 비교. left: 마지막 라떼가 끝난 뒤 센 주기, 0 = 씻음 */
        if (left&&left<=6000) left++;
        if (o.milk_state==2) foamed=1;
        if (foamed&&!o.latte_active) { left=1; foams++; foamed=0; }   /* 절전이면 거품 뒤 E까지 라떼 */
        if (pm==2&&o.latte_active&&o.milk_state==0) lasts++;
        if (pm==3&&o.milk_state!=3&&run==150&&(f==0||f==4)) { left=0; washes++; }
        run=o.milk_state==pm?run+1:1; pm=o.milk_state; CK(run<=150||pm!=3); CK(run<=430||pm!=2);
        CK(o.need_milk_clean==(s&&left>6000&&!o.latte_active)); lit+=o.need_milk_clean;
        CK(!o.latte_active||(s==3&&!o.drink_type&&f==0&&!o.service_state)); CK(o.valve_milk==((o.valve_steam&&pm==2)||pm==3)); if (pm==1||pm==2) CK(o.latte_active&&!o.pump_on&&!o.unit_motor);
    }
    CK(qstarts>50&&qskips>3); printf("random: %d queue starts, %d purges, %d skips\n", qstarts, qpurges, qskips); qstarts=qskips=0;
    if (descaling) { CK(done>10&&cut>1000); return; }
    CK(need>1000); CK(lasts>50&&hot>1000&&foams>50&&washes>50&&lit>1000);
}

/* 인자 없으면 전부, f = 고정 시나리오만, r = 무작위만 (나눠서 동시에 돌릴 수 있다) */
int main(int argc, char **argv)
{
    int part = argc > 1 ? argv[1][0] : 0;
    if (part == 'r') { test_random(0); test_random(1); printf("%d checks, %d failures\n", checks, fails); return fails != 0; }
    /* 정상 한 잔, 두 번 연속 */
    to_release(); finish(2,0); es(); OUT(3,0,1,0,0);
    /* 초기 눌림 무시, 길게 누르기, 두 버튼 */
    rst(950,1); ctrl_init(); in.btn_power=1; REP(5,0,0,0,0,0); in.btn_power=0; st(); in.btn_power=1; st(); OUT(1,0,0,0,0); REP(5,2,0,0,0,0);
    in.btn_power=0; st(); in.btn_espresso=1; pw(); OUT(0,0,0,0,0);
    /* 예열 중 눌림과 준비가 되는 주기의 눌림은 무시 */
    rst(600,1); es(); OUT(0,0,0,0,0); pw(); OUT(1,1,0,0,0); es(); OUT(1,1,0,0,0);
    in.boiler_temp_dc=929; st(); OUT(1,1,0,0,0); in.boiler_temp_dc=930; in.btn_espresso=1; REP(3,2,0,0,0,0); in.btn_espresso=0;
    in.boiler_temp_dc=920; st(); OUT(2,0,0,0,0); in.boiler_temp_dc=919; st(); OUT(2,1,0,0,0); in.boiler_temp_dc=925; st(); OUT(2,1,0,0,0);
    in.boiler_temp_dc=880; st(); OUT(2,1,0,0,0); in.boiler_temp_dc=879; es(); OUT(1,1,0,0,0); in.boiler_temp_dc=929; st(); OUT(1,1,0,0,0); pw(); OUT(0,0,0,0,0);
    rst(925,1); pw(); OUT(1,1,0,0,0); st(); OUT(1,1,0,0,0);
    /* 끝나면 끄기, 다시 눌러도 유지, 새 켜짐에 남지 않음 */
    to_brew(); pw(); st(); pw(); st(); OUT(3,0,0,0,1); REP(14,3,0,0,0,1); st(); st(); OUT(3,0,0,0,0); in.flow_dml=0; REP(19,3,0,0,0,0); st(); OUT(3,0,0,2,0);
    in.unit_at_press=0; in.unit_at_home=1; st(); rinse_off(); pw(); st(); es(); OUT(3,0,1,0,0);
    /* 끝나는 바로 그 주기에 누른 전원 */
    to_release(); REP(19,3,0,0,0,0); st(); in.unit_at_press=0; in.unit_at_home=1; pw(); rinse_off();
    /* 식은 채 끝나면 예열 중 */
    to_release(); in.boiler_temp_dc=870; finish(1,1);
    /* 켤 때 복귀, 0단계로 이어 감, 모터 시간 이어서 잼 */
    rst(950,0); pw(); OUT(1,0,0,2,0); st(); OUT(2,0,0,2,0); es(); OUT(3,0,0,2,0); jam2(3,77,0); fl(4); OUT(2,0,0,0,0);
    rst(950,0); pw(); st(); es(); in.unit_at_home=1; st(); OUT(3,0,1,0,0); REP(69,3,0,1,0,0); st(); OUT(3,0,0,1,0);
    rst(950,0); pw(); REP(79,2,0,0,2,0); REP(3,2,0,0,1,0); in.unit_at_home=1; st(); OUT(2,0,0,0,0); in.unit_at_home=0; st(); OUT(2,0,0,0,0);
    rst(950,0); pw(); st(); pw(); OUT(0,0,0,0,0); st(); OUT(0,0,0,0,0); pw(); OUT(1,0,0,2,0);
    /* 6.1: 유량 0 30번. 29번 뒤 흐르면 계속 */
    to_brew(); in.flow_dml=0; REP(29,3,0,0,0,1); in.flow_dml=1; st(); OUT(3,0,0,0,1); in.flow_dml=0; REP(29,3,0,0,0,1); FS(3);

    /* 6.3 올림·원위치 */
    to_raise(); jam2(3,79,1); fl(4); OUT(2,0,0,0,0);
    to_raise(); jam2(3,79,1); in.unit_at_press=1; st(); OUT(3,0,0,0,1);
    to_release(); REP(19,3,0,0,0,0); in.unit_at_press=0; jam(3,0); fl(4); OUT(2,0,0,0,0);
    /* 6.4 */
    ready(); in.unit_at_press=1; fl(4); OUT(2,0,0,0,0); pw(); OUT(0,0,0,0,0); st(); pw(); OUT(1,0,0,0,0);
    to_brew(); in.unit_at_home=1; fl(4); OUT(2,0,0,0,0);
    /* 6.5, 6.25, 6.19 경계 */
    ready(); in.boiler_temp_dc=1451; REP(9,2,0,0,0,0); in.boiler_temp_dc=1450; st(); in.boiler_temp_dc=1451; REP(9,2,0,0,0,0); FS(2);
    rst(1600,1); in.flow_dml=5; pw(); SV(5,0,1,0); RSV(8,5,0,1,0); FS(2); rst(1500,1); in.flow_dml=5; pw(); RSV(8,5,0,1,0); in.boiler_temp_dc=1601; FS(1);
    rst(0,1); pw(); REP(8,1,1,0,0,0); FS(1); rst(1,1); pw(); REP(50,1,1,0,0,0);
    ready(); es(); in.boiler_temp_dc=-50; REP(9,3,1,1,0,0); FS(1);
    /* 6.6 */
    rst(900,1); pw(); REP(5999,1,1,0,0,0); st(); OUT(0,0,0,0,0);
    rst(900,1); pw(); REP(5999,1,1,0,0,0); in.boiler_temp_dc=930; st(); OUT(2,0,0,0,0); in.boiler_temp_dc=870; REP(6000,1,1,0,0,0); st(); OUT(0,0,0,0,0);
    test_hot_water(); test_steam(); test_cooling();
    test_blocking(); test_grounds(); test_cup_tanks(); test_pause(); test_service_tanks();
    test_drinks(); test_drink_faults(); test_drink_water(); test_drink_count();
    test_rinse_on(); test_rinse_off(); test_auto_off();
    test_faults(); test_jam(); test_powder(); test_reports(); test_latte(); test_milk_clean(); test_power(); test_power_latte(); test_descale(); test_queue(); if (part != 'f') { test_random(0); test_random(1); }
    printf("%d checks, %d failures\n", checks, fails); return fails != 0;
}

/* 전자동 커피머신 제어기 - 기준 구현. CTRL_STAGE(1~10)까지의 요청을 반영한다. */
#include "controller.h"
#include <string.h>

#ifndef CTRL_STAGE
#define CTRL_STAGE 10
#endif

#define SEC(n) ((n) * 10)               /* 100ms 틱 */
#define MIN(n) SEC((n) * 60)
#define ML(n)  ((n) * 10)               /* 0.1mL */

#define T_BREW      930
#define T_BREW_ON   920
#define T_LOST      880
#define T_COOLED    950
#define T_STEAM     1300
#define T_STEAM_ON  1290
#define T_NO_RINSE  600
#define T_OVERHEAT  1450
#define T_OVERHEAT_CLEAR 1300
#define T_SENSOR_MAX 1600

enum { F_NONE, F_SENSOR, F_OVERHEAT, F_WATER, F_UNIT };
enum { ESPRESSO = 1, AMERICANO, LATTE };
enum { DIR_STOP, DIR_PRESS, DIR_HOME };
enum { HEAT_NONE, HEAT_BREW, HEAT_STEAM, HEAT_DESCALE };

typedef enum {
    M_OFF, M_PREHEAT, M_READY, M_BREW, M_HOT_WATER, M_STEAM_HEAT, M_STEAM_READY, M_STEAM,
    M_COOL, M_MILK_CLEAN, M_DESCALE, M_COOL_OFF, M_RINSE_OFF
} mode_e;

typedef enum { B_HOME, B_GRIND, B_PRESS, B_EXTRACT, B_WAIT, B_RETURN, B_MILK_HEAT, B_FROTH, B_FROTH_GAP, B_ABORT } brew_e;

typedef struct {
    int power, espresso, americano, latte, hot, steam, ack, milk_clean, descale, cancel;
} buttons_t;

typedef struct {
    buttons_t btn;
    int temp, flow, home, press;
    int tank, level, tray, tray_full, grounds;
    int strength, two, milk, save;
} inputs_t;

typedef struct {
    int heater, grinder, motor, pump, v_brew, v_hot, v_steam, v_milk, rinse;
} act_t;

typedef struct { int kind, cups, strength; } order_t;   /* strength 0 = 분쇄를 시작할 때 다이얼을 읽는다 */

static struct {
    mode_e mode;
    buttons_t prev;
    act_t last;                 /* 앞 틱에 내보낸 출력 */
    int timer;                  /* 지금 모드에 들어온 뒤의 틱 */
    int heat_mode, heat_on, heater_off_t;
    int vol;                    /* 지금 내보내는 물의 양 */
    int homing;                 /* 커피와 별개로 유닛을 원위치로 돌려야 함 */
    struct { int dir, run, tries, back, back_t; } mv;
    /* 커피 */
    brew_e phase;
    order_t drink;
    int phase_t, grind_t, grind_target, grind_started, froth_t, froth_n, return_later;
    int off_after, coffee_made, idle, warming;
    /* 통 */
    int cups_in_box, box_out_t, short_t, cool_flow;
    /* 헹굼 */
    int need_rinse, heated, rinse_flow, rinse_wait;
    int fault, noflow_t;
    /* 우유 */
    int milk_dirty, milk_t, need_clean, clean_pending;
    /* 석회 */
    int total, hold_t, ds_phase, ds_round, ds_vol, ds_t, ds_removed;
    /* 예약 */
    order_t queue[2];
    int queued, gap_t, block_t;
} s;

static inputs_t in;
static buttons_t hit;           /* 이번 틱에 새로 눌린 버튼 */
static act_t want;

/* ---------- 조건 ---------- */

static int tank_ok(void)  { return in.tank && in.level >= 100; }
static int tray_ok(void)  { return in.tray && !in.tray_full; }
static int pump_ok(void)  { return tank_ok() && tray_ok(); }
static int hard_fault(void) { return s.fault && s.fault != F_UNIT; }
static int water_needed(order_t o) { return (o.kind == AMERICANO ? ML(160) : ML(40)) * o.cups; }
static int water_short(order_t o)  { return in.level * 10 < water_needed(o); }

static int coffee_blocked(void)
{
    return !pump_ok() || !in.grounds || s.cups_in_box >= 10 || s.fault;
}

static int latte_blocked(void) { return !in.milk || s.need_clean; }

/* ---------- 모드 전환 ---------- */

static void enter(mode_e m)
{
    s.mode = m;
    s.timer = 0;
    s.vol = 0;
    s.cool_flow = 0;
    s.rinse_flow = 0;
    s.rinse_wait = 0;
    s.hold_t = 0;
    if (m == M_PREHEAT) { s.heated = 0; s.heat_mode = HEAT_NONE; }
}

static void turn_off(void)
{
    enter(M_OFF);
    s.homing = 0;
    s.queued = 0;
    s.clean_pending = 0;
    s.off_after = 0;
    s.drink.kind = 0;
}

/* 하던 일이 끝나고 쉬는 상태로 돌아간다 */
static void rest(void)
{
    memset(&hit, 0, sizeof hit);        /* 끝나는 틱의 버튼이 새 동작을 시작하지 않게 */
    s.warming = 0;
    if (in.temp > T_COOLED && CTRL_STAGE >= 2) enter(M_COOL);
    else if (in.temp < T_LOST) enter(M_PREHEAT);
    else enter(M_READY);
}

static void turn_on(void)
{
    enter(M_PREHEAT);
    s.homing = !in.home;
    s.need_rinse = CTRL_STAGE >= 5 && in.temp < T_NO_RINSE;
    s.coffee_made = 0;
    s.idle = 0;
    s.warming = 1;
    if (s.ds_phase) { s.mode = M_DESCALE; if (s.ds_phase == 3) s.ds_t = 0; }
}

/* 전원 버튼이나 자동 꺼짐 */
static void shut_down(void)
{
    s.queued = 0;
    s.clean_pending = 0;
    s.off_after = 0;
    if (s.fault || CTRL_STAGE < 5 || !s.coffee_made) turn_off();
    else if (in.temp > T_COOLED) enter(M_COOL_OFF);
    else enter(M_RINSE_OFF);
}

static void raise_fault(int code)
{
    int was = s.mode;
    s.fault = code;
    memset(&want, 0, sizeof want);
    if (was == M_COOL_OFF || was == M_RINSE_OFF || s.off_after) { turn_off(); return; }
    if (was == M_BREW) {
        if (s.drink.kind == LATTE && s.froth_n + s.froth_t > 0) s.milk_t = 0;
        s.drink.kind = 0;
        s.homing = 1;
        s.idle = 0;
    }
    if (code == F_UNIT) s.homing = 0;
    if (was != M_DESCALE && was != M_PREHEAT) {
        if (code != F_UNIT) enter(M_READY);
        else if (was == M_BREW) rest();
    }
}

/* ---------- 추출 유닛 ---------- */

/* 유닛을 dir 쪽 끝으로 보낸다. 도착했으면 1 */
static int unit_move(int dir)
{
    if (dir == DIR_HOME ? in.home : in.press) { s.mv.dir = DIR_STOP; return 1; }
    if (s.mv.dir != dir) { memset(&s.mv, 0, sizeof s.mv); s.mv.dir = dir; }
    else if (s.last.motor) { if (s.mv.back) s.mv.back_t++; else s.mv.run++; }
    if (s.mv.back) {
        if (s.mv.back_t >= SEC(1)) { s.mv.back = 0; s.mv.run = 0; }
    } else if (CTRL_STAGE >= 6 && s.mv.run >= SEC(8)) {
        if (s.mv.tries >= 2) { s.mv.dir = DIR_STOP; raise_fault(F_UNIT); return 0; }
        s.mv.tries++;
        s.mv.back = 1;
        s.mv.back_t = 0;
    }
    want.motor = s.mv.back ? DIR_PRESS + DIR_HOME - dir : dir;
    return 0;
}

/* ---------- 커피 ---------- */

static void set_phase(brew_e p) { s.phase = p; s.phase_t = 0; s.vol = 0; }

static void start_drink(order_t o)
{
    enter(M_BREW);
    s.drink = o;
    s.homing = 0;
    s.grind_t = s.grind_started = s.froth_t = s.froth_n = s.return_later = 0;
    s.block_t = 0;
    set_phase(B_HOME);
}

static void finish_drink(void)
{
    if (s.drink.kind == LATTE && s.froth_n + s.froth_t > 0) s.milk_t = 0;
    s.drink.kind = 0;
    s.idle = 0;
    s.gap_t = 0;
    if (s.off_after) shut_down();
    else rest();
}

static void grinder_started(void)
{
    static const int sec[4] = { 7, 5, 7, 9 };
    int k = s.drink.strength ? s.drink.strength : in.strength;
    s.grind_started = 1;
    s.grind_target = s.drink.cups == 2 ? SEC(10) : SEC(sec[k & 3]);
    s.cups_in_box += s.drink.cups;
}

static void run_brew(void)
{
    int home, watered;
    int paused = !in.tray || !in.grounds;

    if (s.last.grinder) s.grind_t++;
    if (paused && s.phase < B_MILK_HEAT) return;
    s.phase_t++;

    if (s.phase == B_HOME && unit_move(DIR_HOME)) set_phase(B_GRIND);
    if (s.phase == B_GRIND) {
        if (!s.grind_started || s.grind_t < s.grind_target) want.grinder = 1;
        else set_phase(B_PRESS);
    }
    if (s.phase == B_PRESS && unit_move(DIR_PRESS)) set_phase(B_EXTRACT);
    if (s.phase == B_EXTRACT) {
        if (!in.tank) set_phase(B_ABORT);
        else if (s.vol >= ML(40) * s.drink.cups) set_phase(B_WAIT);
        else { want.pump = want.v_brew = 1; s.coffee_made = 1; }
    }
    if (s.phase == B_WAIT && s.phase_t >= SEC(2)) {
        s.return_later = s.drink.kind == LATTE && in.save;
        set_phase(s.drink.kind == LATTE ? B_MILK_HEAT : B_RETURN);
    }
    if (s.phase == B_RETURN) {
        home = unit_move(DIR_HOME);
        if (s.mode != M_BREW) return;                       /* 유닛 걸림 */
        watered = s.drink.kind != AMERICANO || s.vol >= ML(120) * s.drink.cups;
        if (!watered && !in.tank) set_phase(B_ABORT);
        else if (!watered) want.pump = want.v_hot = 1;
        else if (home) finish_drink();
        return;
    }
    if (s.phase >= B_MILK_HEAT && s.phase <= B_FROTH_GAP && !s.return_later && !paused) unit_move(DIR_HOME);
    if (s.mode != M_BREW) return;
    if (s.phase == B_MILK_HEAT && in.temp >= T_STEAM) set_phase(B_FROTH);
    if (s.phase == B_FROTH_GAP && s.phase_t >= SEC(3)) set_phase(B_FROTH);
    if (s.phase == B_FROTH) {
        if (s.last.v_milk) s.froth_t++;
        if (!in.milk) set_phase(B_ABORT);
        else if (s.froth_t >= SEC(20)) {
            s.froth_t = 0;
            s.froth_n++;
            set_phase(s.froth_n < s.drink.cups ? B_FROTH_GAP : B_ABORT);
        } else { want.v_milk = want.v_steam = 1; s.milk_dirty = 1; }
    }
    if (s.phase == B_ABORT && !paused && unit_move(DIR_HOME)) finish_drink();   /* 유닛만 돌리고 끝 */
}

static int brew_heat(void)
{
    if (s.phase == B_MILK_HEAT || s.phase == B_FROTH || s.phase == B_FROTH_GAP) return HEAT_STEAM;
    if (s.drink.kind == LATTE && s.phase == B_ABORT) return HEAT_NONE;
    return HEAT_BREW;
}

static int drink_pressed(void)
{
    return hit.espresso ? ESPRESSO : hit.americano ? AMERICANO : hit.latte ? LATTE : 0;
}

static order_t order(int kind, int strength)
{
    order_t o = { kind, in.two ? 2 : 1, strength };
    return o;
}

static void enqueue(void)
{
    int k = drink_pressed();
    if (CTRL_STAGE < 10 || !k || s.off_after) return;
    if (s.queued < 2) s.queue[s.queued++] = order(k, in.strength);
    hit.espresso = hit.americano = hit.latte = 0;
}

static void pop_queue(void)
{
    s.queue[0] = s.queue[1];
    s.queued--;
}

/* 예약이 있으면 준비 상태 대신 이것을 돌린다 */
static void run_queue(void)
{
    enqueue();
    if (s.gap_t < SEC(5)) return;
    while (s.queued && s.queue[0].kind == LATTE && latte_blocked()) pop_queue();
    if (!s.queued) return;
    if (coffee_blocked() || water_short(s.queue[0])) {
        if (++s.block_t >= MIN(3)) { s.queued = 0; s.block_t = 0; }
        return;
    }
    {
        order_t o = s.queue[0];
        pop_queue();
        start_drink(o);
    }
}

/* ---------- 물을 쓰는 다른 동작 ---------- */

/* 30mL 헹굼. 끝나면 1, 물을 못 쓰면 -1 */
static int rinse(void)
{
    if (s.rinse_flow ? (!in.tank || !in.tray) : !pump_ok()) return -1;
    if (s.homing) return 0;
    s.rinse_flow = 1;
    if (s.vol >= ML(30)) return 1;
    want.pump = want.v_brew = want.rinse = 1;
    return 0;
}

/* 물을 흘려 식힌다. 물을 못 쓰면 저절로 식기를 기다린다. 다 식으면 1 */
static int cool(void)
{
    if (in.temp <= T_COOLED) return 1;
    if (!s.cool_flow) s.cool_flow = pump_ok();
    else if (!in.tank || !tray_ok()) s.cool_flow = 0;
    want.pump = want.v_hot = s.cool_flow;
    return 0;
}

static void ds_enter(int phase) { s.ds_phase = phase; s.ds_vol = 0; s.ds_t = 0; s.ds_removed = 0; }

static void run_descale(void)
{
    if (s.last.pump) s.ds_vol += in.flow;
    if (s.ds_phase == 1) {
        if (s.ds_vol >= ML(100)) ds_enter(2);
        else if (pump_ok()) want.pump = want.v_hot = 1;
    } else if (s.ds_phase == 2) {
        if (++s.ds_t >= MIN(5)) ds_enter(++s.ds_round < 4 ? 1 : 3);
    } else if (s.ds_phase == 3) {
        if (!in.tank) s.ds_removed = 1;
        if (s.ds_removed && pump_ok()) ds_enter(4);
        else if (++s.ds_t >= MIN(30)) turn_off();
    } else {
        if (s.ds_vol >= ML(300)) {
            ds_enter(0);
            s.total = 0;
            s.idle = 0;
            rest();
        } else if (pump_ok()) want.pump = want.v_hot = 1;
    }
}

/* ---------- 쉬는 상태 ---------- */

static void run_ready(void)
{
    int k = drink_pressed();

    if (in.temp < T_LOST) { enter(M_PREHEAT); return; }
    if (s.clean_pending) {
        s.clean_pending = 0;
        if (pump_ok()) { enter(M_MILK_CLEAN); return; }
    }
    if (s.queued && !s.fault) { run_queue(); return; }
    s.hold_t = in.btn.descale ? s.hold_t + 1 : 0;

    if (k) {
        if (coffee_blocked() || (k == LATTE && latte_blocked())) return;
        if (CTRL_STAGE >= 4 && water_short(order(k, 0))) { s.short_t = SEC(5); return; }
        start_drink(order(k, 0));
    }
    else if (hit.hot) { if (pump_ok()) enter(M_HOT_WATER); }
    else if (hit.steam) enter(M_STEAM_HEAT);
    else if (hit.milk_clean) { if (pump_ok()) enter(M_MILK_CLEAN); }
    else if (s.hold_t == SEC(3) && pump_ok()) { enter(M_DESCALE); ds_enter(1); s.ds_round = 0; }
    else if (CTRL_STAGE >= 5 && s.idle >= MIN(30)) shut_down();
}

static void run_preheat(void)
{
    if (in.temp >= T_BREW) s.heated = 1;
    if (!s.heated) { s.vol = 0; return; }
    if (s.need_rinse) {
        if (rinse() != 1) return;
        s.need_rinse = 0;
        want.pump = 0;
    }
    rest();
}

static void use_done(void) { s.idle = 0; rest(); }

static void run_mode(void)
{
    int r;
    s.timer++;
    switch (s.mode) {
    case M_OFF: break;
    case M_PREHEAT: run_preheat(); break;
    case M_READY: break;                                    /* 아래에서 */
    case M_BREW: enqueue(); run_brew(); break;
    case M_HOT_WATER:
        if (hit.hot || !in.tank || s.vol >= ML(200)) use_done();
        else want.pump = want.v_hot = 1;
        break;
    case M_STEAM_HEAT:
        if (hit.steam) use_done();
        else if (in.temp >= T_STEAM) enter(M_STEAM_READY);
        break;
    case M_STEAM_READY:
        if (hit.steam) { enter(M_STEAM); want.v_steam = 1; }
        else if (s.timer >= MIN(3)) use_done();
        break;
    case M_STEAM:
        if (hit.steam || s.timer >= SEC(120)) use_done();
        else want.v_steam = 1;
        break;
    case M_COOL:
        if (hit.milk_clean) s.clean_pending = 1;
        if (cool()) { s.idle = 0; rest(); }
        break;
    case M_MILK_CLEAN:
        if (!in.tank) use_done();
        else if (s.timer > SEC(15)) { s.milk_dirty = 0; s.milk_t = 0; s.need_clean = 0; use_done(); }
        else want.pump = want.v_hot = want.v_milk = 1;
        break;
    case M_DESCALE: run_descale(); break;
    case M_COOL_OFF:
        if (cool()) enter(M_RINSE_OFF);
        break;
    case M_RINSE_OFF:
        r = rinse();
        if (r == 1 || (r < 0 && ++s.rinse_wait >= SEC(60))) turn_off();
        break;
    }
    if (s.mode == M_READY) run_ready();
    if (s.homing && s.mode != M_BREW && s.mode != M_OFF && unit_move(DIR_HOME)) s.homing = 0;
}

/* ---------- 버튼과 고장 ---------- */

static void handle_power(void)
{
    if (!hit.power) return;
    hit.power = 0;
    if (s.mode == M_OFF) turn_on();
    else if (hard_fault()) turn_off();
    else if (s.mode == M_BREW) { s.off_after = 1; s.queued = 0; }
    else if (s.mode == M_DESCALE || s.mode == M_COOL_OFF || s.mode == M_RINSE_OFF) return;
    else shut_down();
}

static void handle_ack(void)
{
    int gone = 1;
    if (!hit.ack || !s.fault) return;
    if (s.fault == F_SENSOR) gone = in.temp > 0 && in.temp <= T_SENSOR_MAX;
    if (s.fault == F_OVERHEAT) gone = in.temp <= T_OVERHEAT_CLEAR;
    if (!gone) return;
    if (s.fault == F_UNIT && s.mode != M_OFF) s.homing = 1;
    s.fault = F_NONE;
    s.noflow_t = 0;
    if (s.mode == M_READY) rest();
}

static void detect_faults(void)
{
    if (CTRL_STAGE < 6 || s.mode == M_OFF || hard_fault()) { s.noflow_t = 0; return; }
    s.noflow_t = s.last.pump && in.flow == 0 ? s.noflow_t + 1 : 0;
    if (in.temp <= 0 || in.temp > T_SENSOR_MAX) raise_fault(F_SENSOR);
    else if (in.temp > T_OVERHEAT) raise_fault(F_OVERHEAT);
    else if (s.noflow_t >= SEC(3)) raise_fault(F_WATER);
}

/* 모드와 상관없이 늘 세는 것 */
static void background(void)
{
    if (s.last.pump) { s.vol += in.flow; s.total += in.flow; }
    s.heater_off_t = s.last.heater ? 0 : s.heater_off_t + 1;
    if (s.short_t) s.short_t--;
    s.gap_t++;
    if (s.mode == M_READY || (s.mode == M_PREHEAT && !s.warming)) s.idle++;
    if (!s.queued) s.block_t = 0;
    if (!in.grounds) s.box_out_t++;
    else {
        if (s.box_out_t >= SEC(5)) s.cups_in_box = 0;
        s.box_out_t = 0;
    }
    if (s.milk_dirty && s.drink.kind != LATTE && ++s.milk_t >= MIN(10)) s.need_clean = 1;
}

/* ---------- 히터와 전력 ---------- */

static int heat_goal(void)
{
    if (s.mode == M_OFF || hard_fault()) return HEAT_NONE;
    switch (s.mode) {
    case M_STEAM_HEAT: case M_STEAM_READY: case M_STEAM: return HEAT_STEAM;
    case M_COOL: case M_COOL_OFF: case M_RINSE_OFF: return HEAT_NONE;
    case M_DESCALE: return HEAT_DESCALE;
    case M_BREW: return brew_heat();
    default: return HEAT_BREW;
    }
}

static void run_heater(void)
{
    static const int off_at[] = { 0, T_BREW, T_STEAM, 600 }, on_at[] = { 0, T_BREW_ON, T_STEAM_ON, 580 };
    int g = heat_goal();
    if (g != s.heat_mode) { s.heat_on = g == HEAT_STEAM || s.mode == M_PREHEAT; s.heat_mode = g; }
    if (g == HEAT_NONE || in.temp >= off_at[g]) s.heat_on = 0;
    else if (in.temp < on_at[g]) s.heat_on = 1;
    want.heater = s.heat_on;

    if (in.save && (want.grinder || want.motor)) {
        want.heater = 0;
        if (!s.last.grinder && !s.last.motor && s.heater_off_t < SEC(1)) want.grinder = want.motor = 0;
    }
    if (want.grinder && !s.grind_started) grinder_started();
}

/* ---------- 입출력 ---------- */

static void read_inputs(const ctrl_in_t *x)
{
    memset(&in, 0, sizeof in);
    in.tank = in.tray = in.grounds = in.milk = 1;
    in.level = 1800;
    in.strength = 2;
    in.btn.power = x->btn_power;
    in.btn.espresso = x->btn_espresso;
    in.temp = x->boiler_temp_dc;
    in.flow = x->flow_dml;
    in.home = x->unit_at_home;
    in.press = x->unit_at_press;
#if CTRL_STAGE >= 2
    in.btn.hot = x->btn_hot_water;
    in.btn.steam = x->btn_steam;
#endif
#if CTRL_STAGE >= 3
    in.tank = x->tank_present;
    in.level = x->tank_level_ml;
    in.tray = x->tray_present;
    in.tray_full = x->tray_full;
    in.grounds = x->grounds_present;
#endif
#if CTRL_STAGE >= 4
    in.btn.americano = x->btn_americano;
    in.strength = x->strength;
    in.two = x->two_cup_sw;
#endif
#if CTRL_STAGE >= 6
    in.btn.ack = x->btn_ack;
#endif
#if CTRL_STAGE >= 7
    in.btn.latte = x->btn_latte;
    in.btn.milk_clean = x->btn_milk_clean;
    in.milk = x->milk_present;
#endif
#if CTRL_STAGE >= 8
    in.save = x->power_save_sw;
#endif
#if CTRL_STAGE >= 9
    in.btn.descale = x->btn_descale;
#endif
#if CTRL_STAGE >= 10
    in.btn.cancel = x->btn_cancel;
#endif
#define EDGE(b) hit.b = in.btn.b && !s.prev.b
    EDGE(power); EDGE(espresso); EDGE(americano); EDGE(latte); EDGE(hot); EDGE(steam);
    EDGE(ack); EDGE(milk_clean); EDGE(descale); EDGE(cancel);
    s.prev = in.btn;
    if (CTRL_STAGE < 3) s.cups_in_box = 0;
}

static void write_outputs(ctrl_out_t *y)
{
    int on = s.mode != M_OFF;
    memset(y, 0, sizeof *y);
    y->machine_state = !on ? 0 : s.mode == M_PREHEAT ? 1 : s.mode == M_READY && !s.queued && !hard_fault() ? 2 : 3;
    y->heater_on = want.heater;
    y->grinder_on = want.grinder;
    y->unit_motor = want.motor;
    y->pump_on = want.pump;
    y->valve_brew = want.v_brew;
#if CTRL_STAGE >= 2
    y->valve_hot_water = want.v_hot;
    y->valve_steam = want.v_steam;
    y->service_state = s.mode == M_HOT_WATER ? 1 : s.mode == M_STEAM_HEAT ? 2 : s.mode == M_STEAM_READY ? 3
                     : s.mode == M_STEAM ? 4 : s.mode == M_COOL || s.mode == M_COOL_OFF ? 5 : 0;
#endif
#if CTRL_STAGE >= 3
    y->need_water = on && (!tank_ok() || s.short_t > 0);
    y->need_tray = on && !tray_ok();
    y->need_grounds = on && s.cups_in_box >= 10;
#endif
#if CTRL_STAGE >= 4
    y->drink_type = s.drink.kind == LATTE ? 0 : s.drink.kind;
#endif
#if CTRL_STAGE >= 5
    y->rinse_active = want.rinse;
#endif
#if CTRL_STAGE >= 6
    y->fault_code = s.fault;
#endif
#if CTRL_STAGE >= 7
    y->valve_milk = want.v_milk;
    y->latte_active = s.drink.kind == LATTE;
    y->milk_state = s.mode == M_MILK_CLEAN ? 3 : s.drink.kind != LATTE ? 0 : s.phase == B_MILK_HEAT ? 1
                  : s.phase == B_FROTH || s.phase == B_FROTH_GAP ? 2 : 0;
    y->need_milk_clean = s.need_clean;
#endif
#if CTRL_STAGE >= 8
    y->load_w = 1300 * want.heater + 250 * want.grinder + 200 * (want.motor != 0) + 60 * want.pump;
#endif
#if CTRL_STAGE >= 9
    y->need_descale = on && s.total >= ML(50000);
    y->descale_state = on ? s.ds_phase : 0;
#endif
#if CTRL_STAGE >= 10
    y->queue_count = s.queued;
#endif
}

void ctrl_init(void)
{
    memset(&s, 0, sizeof s);
    s.heater_off_t = SEC(1);
}

void ctrl_step(const ctrl_in_t *x, ctrl_out_t *y)
{
    read_inputs(x);
    memset(&want, 0, sizeof want);
    background();
    detect_faults();
    handle_ack();
    if (hit.cancel) s.queued = 0;
    handle_power();
    if (!hard_fault()) run_mode();
    if (hard_fault() || s.mode == M_OFF) memset(&want, 0, sizeof want);
    run_heater();
    s.last = want;
    write_outputs(y);
}

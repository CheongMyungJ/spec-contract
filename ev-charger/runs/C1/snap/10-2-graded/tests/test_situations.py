"""spec/situations의 기록된 상황을 모두 controller.c로 실행해 대조한다.
실행(프로젝트 폴더에서): python3 tests/test_situations.py   (PyYAML, cc 필요)
상황에 적지 않은 신호는, 있을 수 있는 상태 안에서 무작위로 여러 번 채운다."""
import os, re, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor
import yaml
import gen_contracts
from gen_contracts import ENUM, OUT, ROOT, field

val = lambda v: ENUM[v] if isinstance(v, str) else int(v)

HEAD = r'''
#include "controller.c"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
static int broken;
#define CONTRACT(id, c) do { if (!(c) && !broken++) puts(id); } while (0)
#include "contracts.h"
/* 채우는 값이 많아 rand()보다 가벼운 xorshift를 쓴다 */
static uint64_t seed = 88172645463325252u;
static inline int rnd(void) { seed ^= seed << 13; seed ^= seed >> 7; seed ^= seed << 17; return (int)(seed >> 33); }
#define R(a, b) ((a) + rnd() % ((b) - (a) + 1))
enum { IDLE, ON, PEND, REST, JOIN };
static state_t p; static ctrl_in_t i; static ctrl_out_t o;
static int prev_limit; static ctrl_in_t q; static struct internals v; /* 직전 입력, 이번 주기의 내부 값 */
static int times[32], time_count; /* 이 상황에 적힌 시각과 그 앞뒤 1분 */
#define TIME() times[R(0, time_count - 1)]
static int cards[32], card_count; /* 이 상황에 적힌 카드와 다른 카드 두 장 */
#define CARD() cards[R(0, card_count - 1)]
static int near_da(void) { static const int v[] = { 60, 100, 160, 200, 320 }; return R(0, 1) ? v[R(0, 4)] : R(60, 320); }
static void fill_conn(conn_state_t *c, int mode, int offer) {
    *c = (conn_state_t){ .relay = mode == ON, .pending = mode == PEND, .paused = mode == REST };
    c->join_left_ms = mode == JOIN ? (R(0, 1) ? R(1, 10) : R(0, 3) ? R(1, 100) : R(1, 300)) * 100 : 0;
    c->offer_da = mode == ON ? offer : 0;
    c->lamp = mode == IDLE ? (int[]){0, 1, 3, 4}[R(0, 3)] : mode == ON ? 2 : 4;
    c->wait_ms = mode == PEND ? R(0, 599) * 100 : 0;
    c->over_ms = mode == ON && R(0, 1) ? R(0, 50) * 100 : 0;
    c->start_held = R(0, 1); c->stop_held = mode == IDLE && R(0, 1);
    c->need_press = mode == IDLE && R(0, 1);
    c->hold_live = c->start_held && !c->need_press && R(0, 1);
    c->been_on = mode == ON || ((mode == REST || mode == JOIN) && R(0, 1));
    c->long_rest = mode == REST && c->been_on && R(0, 1);
    c->room_ms = mode == REST ? R(0, 100) * 100 : 0;
    c->pause_age_ms = R(0, 36001) * 100; c->prev_pause_age_ms = R(c->pause_age_ms / 100, 36001) * 100;
    c->lower_age_ms = mode == ON && R(0, 1) ? R(0, 51) * 100 : 5100;
    c->skip = R(0, 1); c->was_open = R(0, 1);
    c->lock = c->been_on || (mode != JOIN && R(0, 1)); /* 끊긴 채 잠긴 차도 기다리는 중일 수 있다 */
    c->user = mode != IDLE || c->lock || c->hold_live ? CARD() : 0;
    c->sched_hold = mode != ON && c->lamp == 4 && !c->skip && R(0, 1);
    c->owner = c->user ? c->user : c->skip || c->sched_hold || R(0, 1) ? CARD() : 0;
    c->stopped = !c->user && c->owner && R(0, 1);
    c->been_full = mode != ON && !c->been_on && R(0, 1);
    if (c->been_full && (mode == PEND || mode == REST) && R(0, 1)) c->refill_left_ms = R(1, 6000) * 100;
    c->hot_cap_da = 320;
    if (R(0, 1)) { c->hot = R(0, 1); if (c->hot && (mode == ON || R(0, 1))) c->hot_cap_da = R(60, 160); c->heat_low = mode == ON && R(0, 1); }
    if (mode != ON && mode != JOIN && R(0, 1)) {
        c->fault = R(1, 2); c->clear_ms = R(0, 1) ? 60000 : R(0, 600) * 100; c->need_reset = R(0, 1); c->fault_count = c->need_reset ? 3 : R(0, 2); c->lock = false;
        c->missed = c->user && c->was_open && c->skip && R(0, 1);
    } else c->fault_count = R(0, 2);
    c->short_ms = c->been_on && R(0, 1) ? (int[]){ 540000, 599900, 600000, 600100, R(0, 6001) * 100 }[R(0, 4)] : 0;
    c->sun_ms = mode == REST ? (int[]){ 0, 59900, 60000, R(0, 600) * 100 }[R(0, 3)] : 0;
    c->sun_only = !c->been_on && !c->lock && (mode == PEND || mode == REST || mode == JOIN) && R(0, 1);
    c->auth_age_min = c->sun_only ? (R(0, 3) ? R(0, 1439) : 1440) : 0;
    if (c->been_full && mode == JOIN && R(0, 1)) c->refill_left_ms = c->join_left_ms = R(1, 6000) * 100;
    c->back = c->user && mode != ON && (mode != IDLE || c->sched_hold) && R(0, 2) == 0; /* 정전 뒤 아직 이어서 충전하지 못함 */
    if (c->back) { c->been_full = c->long_rest = false; c->refill_left_ms = 0; c->join_left_ms = min_i32(c->join_left_ms, 60000); if (R(0, 1)) c->fault = 0, c->need_reset = false, c->clear_ms = 0; }
    c->extra_min = mode != IDLE && c->was_open && R(0, 2) == 0 ? (int[]){ 1, 60, R(1, 1439) }[R(0, 2)] : 0;
}
static int pick(int mask) { int m; do m = R(0, 4); while (!(mask >> m & 1)); return m; }
static int TEMP(void) { static const int v[] = { 749, 750, 800, 801, 900, 901 }; return R(0, 1) ? 200 : v[R(0, 5)]; }
static int SUN(void) { static const int v[] = { 0, 59, 60, 80, 100, 119, 120, 200 }; return R(0, 2) ? v[R(0, 7)] : R(0, 500); }
static void fill(int mask_a, int mask_b) {
    const int ma = pick(mask_a), mb = pick(mask_b), offer = near_da();
    fill_conn(&p.c[0], ma, offer); fill_conn(&p.c[1], mb, offer);
    p.last_load_da = R(0, 1) ? R(0, 1000) : R(0, 440);
    p.bad_ms = R(0, 1) ? 0 : R(0, 601) * 100;
    prev_limit = 1000;
    p.card_wait = R(0, 1) ? CARD() : 0; p.card_age_ms = p.card_wait ? R(0, 5999) * 100 : 0;
    p.card_held = R(0, 1) ? 0 : R(0, 3) ? CARD() : 99; p.card_off_ms = p.card_held && R(0, 1) ? R(1, 9) * 100 : 0;
    p.card_msg = !p.card_held || p.card_off_ms ? 0 : p.card_held > 50 ? 2 : R(1, 2);
    p.clock_held = TIME(); p.card_clock = p.card_wait ? TIME() : 0;
    for (int k = 0; k < 2; k++) p.c[k].prio_held = R(0, 1);
    { const int k = R(0, 7); if (k < 2 && p.c[k].user) p.c[k].prio = true; }
    if ((p.c[0].prio || p.c[1].prio) && p.c[0].relay && p.c[1].relay && R(0, 1)) p.c[R(0, 1)].offer_da = near_da();
    p.even_ms = p.c[0].prio != p.c[1].prio ? 0 : R(0, 1) ? 1100 : R(1, 11) * 100;
    i = (ctrl_in_t){ R(0, 3), R(0, 1), R(0, 1), near_da(), R(0, 400), R(0, 1) ? 500 : R(0, 1000),
                     R(0, 1) ? R(-100, 1100) : R(0, 440), R(0, 3), R(0, 1), R(0, 1), near_da(), R(0, 400),
                     TIME(), R(0, 1), TIME(), TIME(), R(0, 1), TIME(), TIME(), R(0, 1) ? 0 : R(0, 3) ? CARD() : 99,
                     R(0, 5) == 0, TEMP(), R(0, 5) == 0, TEMP(), R(0, 1),
                     R(0, 1), R(0, 1), SUN(), R(0, 2) == 0, R(0, 2) == 0 };
    i.service_key = R(0, 1); i.test_btn_a = R(0, 2) == 0; i.test_btn_b = R(0, 2) == 0;
    for (int k = 0; k < 2; k++) { /* 시험은 충전하지 않고 고장도 없는 커넥터에서만 한다 */
        conn_state_t *c = &p.c[k];
        c->test_held = R(0, 1);
        if (c->relay) continue;
        if (!c->fault && R(0, 3) == 0) { c->test_on = true; c->test_age_ms = R(0, 1) ? 119900 : R(0, 1199) * 100; }
        else c->stop_used = R(0, 3) == 0;
    }
    p.reset_held = R(0, 1);
    p.back_age_ms = (int[]){ 600000, 599900, 299800, 299900, 300000, 0, R(0, 6000) * 100 }[R(0, 6)];
    for (int k = 0; k < 2; k++) if (p.c[k].stopped && !p.c[k].user && p.back_age_ms < 300000 && R(0, 1)) { p.c[k].back_card = p.c[k].owner; p.c[k].back_clock = TIME(); }
    p.gap_left_ms = p.back_age_ms < 300000 || R(0, 1) ? 0 : (int[]){ 60000, 100, 1000, R(0, 600) * 100 }[R(0, 3)];
    for (int k = 0; k < 2; k++) { /* 예약 시각은 대개 직전 주기와 같다 */
        p.c[k].sched_start_min = R(0, 9) ? (k ? i.sched_start_b_min : i.sched_start_a_min) : TIME();
        p.c[k].sched_end_min = R(0, 9) ? (k ? i.sched_end_b_min : i.sched_end_a_min) : TIME();
    }
    i.saved_ok = R(0, 3) != 0; i.outage_min = R(0, 2) ? R(0, 1440) : R(0, 10000);
    i.saved_lamp_a = R(0, 4); i.saved_user_a = R(0, 3) ? CARD() : 0; i.saved_prio_a = R(0, 1); i.saved_fault_a = R(0, 1) ? 0 : R(1, 2); i.saved_need_reset_a = R(0, 3) == 0;
    i.saved_lamp_b = R(0, 4); i.saved_user_b = R(0, 3) ? CARD() : 0; i.saved_prio_b = R(0, 1); i.saved_fault_b = R(0, 1) ? 0 : R(1, 2); i.saved_need_reset_b = R(0, 3) == 0;
}
static const state_t init = STATE_INIT;
/* 있을 수 있는 상태인지 따지지 않고 상태 비트를 따로따로 채운다. */
static void fill_free(void) {
    fill(31, 31);
    if (p.card_wait && R(0, 2) == 0) p.card_age_ms = 599900; /* 이번 주기로 10분 */
    if (R(0, 1)) { i.car_a = i.car_b = 2; i.stop_btn_a = i.stop_btn_b = 0; }
    for (int k = 0; k < 2; k++) {
        conn_state_t *c = &p.c[k], z;
        fill_conn(&z, REST, 0); c->paused = R(0, 2) == 0; c->room_ms = R(0, 1) ? z.room_ms : 9900; c->long_rest = R(0, 1);
        c->pending = R(0, 2) == 0; c->relay = R(0, 1); c->offer_da = !c->relay ? 0 : R(0, 3) ? near_da() : R(30, 59);
        c->join_left_ms = R(0, 2) ? 0 : R(1, 100) * 100; c->been_on = R(0, 1); c->stop_held = R(0, 1);
        c->hold_live = R(0, 1); c->need_press = R(0, 1);
        c->lock = R(0, 1); c->user = R(0, 1) ? CARD() : 0; c->owner = R(0, 1) ? CARD() : 0; c->stopped = R(0, 1); c->sched_hold = R(0, 1);
        c->skip = R(0, 1); c->was_open = R(0, 1); c->been_full = R(0, 1); c->refill_left_ms = R(0, 1) ? 0 : R(1, 6000) * 100;
        c->fault = R(0, 1) ? 0 : R(1, 2); c->clear_ms = R(0, 1) ? 60000 : R(0, 600) * 100; c->fault_count = R(0, 3); c->need_reset = R(0, 1);
        c->missed = R(0, 1); c->hot = R(0, 1); c->hot_cap_da = R(0, 1) ? 320 : R(60, 320); c->heat_low = R(0, 1);
        c->short_ms = R(0, 1) ? 0 : R(0, 1) ? 600000 : R(0, 6001) * 100; c->sun_ms = R(0, 1) ? 60000 : R(0, 600) * 100;
        c->sun_only = R(0, 1); c->auth_age_min = R(0, 3) ? R(0, 1439) : 1440; c->prio = R(0, 3) == 0; c->prio_held = R(0, 1);
        c->back = R(0, 2) == 0; c->extra_min = R(0, 1) ? 0 : R(1, 1439);
        c->test_on = R(0, 2) == 0; c->test_age_ms = R(0, 1) ? 119900 : R(0, 1199) * 100; c->stop_used = R(0, 2) == 0;
        c->back_card = R(0, 1) ? 0 : CARD(); c->back_clock = TIME();
    }
    if (R(0, 3) == 0) p.back_age_ms = -100;
    if (R(0, 1)) p.gap_left_ms = R(0, 600) * 100;
}
/* 지금까지 조건을 가장 많이 만족한 직전 상태와 입력에서 몇 개만 새로 채운다 */
static void mutate(const state_t *bp, const ctrl_in_t *bi) {
    fill_free();
    const state_t f = p; const ctrl_in_t g = i;
    p = *bp; i = *bi;
    const int rate = R(3, 40); /* 바꾸는 양을 섞어 한곳에 막히지 않게 한다 */
#define M(x) if (R(0, rate) == 0) p.x = f.x;
#define N(x) if (R(0, rate) == 0) i.x = g.x;
MUTATE
}
/* 상황에 적힌 값을 넣은 뒤, 적지 않은 카드 값을 거기에 맞춘다. 안 맞는 것을 버리는 횟수를 줄이려는 것뿐이다. */
static void match_card(conn_state_t *c, bool user_given, bool owner_given, bool lock_given) {
    const bool need = c->relay || c->pending || c->paused || c->join_left_ms > 0;
    if (!lock_given) c->lock = c->relay || (c->been_on && !c->fault) || (c->lock && !c->fault && !c->stop_held && !c->stopped && !c->join_left_ms && (!user_given || c->user));
    if (!user_given) c->user = c->stopped ? 0 : need || c->lock ? (c->user ? c->user : owner_given && c->owner ? c->owner : CARD()) : c->user;
    if (!owner_given) c->owner = c->user ? c->user : c->owner ? c->owner : c->skip || c->stopped || c->sched_hold ? CARD() : 0;
    if (!user_given && c->user) c->user = c->owner;
}
/* 적지 않은 고장과 뜨거움 값을 적힌 값에 맞춘다. 끝의 인자들은 그 값이 상황에 적혀 있는지이다. */
static void match_fault(conn_state_t *c, bool fault_given, bool clear_given, bool count_given, bool need_given,
                        bool missed_given, bool hot_given, bool cap_given, bool low_given, bool lock_given) {
    if (!fault_given) {
        if (c->relay || c->join_left_ms || (lock_given && c->lock)) c->fault = 0;
        else if ((need_given && c->need_reset) || (clear_given && c->clear_ms) || (count_given && c->fault_count == 3)) c->fault = c->fault ? c->fault : R(1, 2);
    }
    if (!need_given) c->need_reset = count_given ? c->fault_count == 3 : c->fault && c->need_reset;
    if (!count_given) c->fault_count = c->need_reset ? 3 : R(0, 2);
    if (!clear_given && !c->fault) c->clear_ms = 0;
    if (c->fault && !lock_given) c->lock = false;
    if (!missed_given) c->missed = c->missed && c->user && c->skip && c->was_open && !c->relay;
    if (!cap_given) c->hot_cap_da = hot_given && !c->hot ? 320 : c->hot_cap_da;
    if (!hot_given) c->hot = c->hot_cap_da < 320 || (c->hot && !c->relay);
    if (!cap_given && c->relay && c->hot && c->hot_cap_da == 320) c->hot_cap_da = c->offer_da > 60 && c->offer_da <= 160 && R(0, 1) ? c->offer_da : R(60, 160);
    if (!low_given) c->heat_low = c->relay && c->heat_low;
}
/* 적지 않은 태양광 값을 적힌 값에 맞춘다. 끝의 인자들은 그 값이 상황에 적혀 있는지이다. */
static void match_sun(conn_state_t *c, bool only_given, bool age_given, bool short_given, bool sun_given) {
    const bool can = c->user && !c->been_on && !c->lock && !c->was_open && !c->sched_hold && (c->pending || c->paused || c->join_left_ms > 0);
    if (!only_given) c->sun_only = can && (c->sun_only || (age_given && c->auth_age_min));
    if (!age_given && !c->sun_only) c->auth_age_min = 0;
    if (!short_given && !c->been_on) c->short_ms = 0;
    if (!sun_given && !c->paused) c->sun_ms = 0;
}
/* 적지 않은 시험 값과 정전 뒤 멈춘 카드를 적힌 값에 맞춘다. 끝의 인자들은 그 값이 상황에 적혀 있는지이다. */
static void match_test(conn_state_t *c, bool on_given, bool age_given, bool used_given, bool card_given, bool clock_given) {
    if (!on_given) c->test_on = !c->relay && !c->fault && !c->join_left_ms && !(used_given && c->stop_used) && (c->test_on || (age_given && c->test_age_ms));
    if (!age_given && !c->test_on) c->test_age_ms = 0;
    if (!used_given) c->stop_used = c->stop_used && !c->relay && !c->test_on && !c->join_left_ms && !c->stop_held;
    if (!card_given) c->back_card = c->back_card && c->stopped && !c->user && !c->been_full && c->lamp != 0 && c->lamp != 3 && p.back_age_ms < 300000 ? c->owner : 0;
    if (!clock_given && !c->back_card) c->back_clock = 0;
}
/* 덮어쓴 뒤에도 제어기가 실제로 가질 수 있는 직전 상태인가 */
static bool possible(void) {
    const conn_state_t *a = &p.c[0], *b = &p.c[1];
    for (int k = 0; k < 2; k++) {
        const conn_state_t *c = &p.c[k], *q = &p.c[!k];
        const bool wait = c->paused || c->join_left_ms > 0, busy = c->relay || c->pending || wait;
        if (c->relay + c->pending + c->paused + (c->join_left_ms > 0) > 1) return false;
        if (c->join_left_ms > 0 && !q->relay) return false;
        if (c->relay ? c->offer_da < 30 : c->offer_da != 0) return false;
        if (c->lamp != (c->relay ? 2 : busy ? 4 : c->lamp) || (!busy && c->lamp == 2)) return false;
        if (!busy && c->lamp == 4 && !c->sched_hold && !c->lock) return false;
        if (c->sched_hold && (c->relay || c->lamp != 4 || c->skip || !c->owner || (busy && !c->was_open && !c->prio))) return false;
        if ((c->relay || c->been_on) && !c->lock && !c->fault && !c->paused) return false; /* 고장으로 풀린 뒤에는 쉬기만 한다 */
        if (c->relay && !c->lock) return false;
        if (c->test_on ? c->relay || c->fault || c->stop_used || c->join_left_ms > 0 || c->test_age_ms > 119900 : c->test_age_ms != 0) return false;
        if (c->stop_used && (c->relay || c->join_left_ms > 0 || c->stop_held)) return false;
        if (c->back_card ? !c->stopped || c->been_full || c->owner != c->back_card || p.back_age_ms >= 300000 || c->lamp == 0 || c->lamp == 3 : c->back_clock != 0) return false;
        if (c->fault ? c->relay || c->lock || c->join_left_ms > 0 : c->need_reset || c->clear_ms > 0) return false;
        if (c->need_reset != (c->fault_count == 3)) return false;
        if (c->missed && (!c->user || !c->skip || !c->was_open || c->relay)) return false;
        if (c->hot_cap_da < 320 ? !c->hot || c->hot_cap_da > 160 || c->hot_cap_da < 60 : c->relay && c->hot) return false;
        if (c->relay && c->hot && c->offer_da > c->hot_cap_da) return false;
        if (c->heat_low && !c->relay) return false;
        if ((c->lock || busy) && !c->user) return false;
        if (c->lock && (c->stop_held || c->lamp == 0 || c->lamp == 1)) return false;
        if (c->user ? c->owner != c->user || c->stopped : (c->stopped || c->skip) && !c->owner) return false;
        if (c->user && c->user == p.card_wait) return false;
        if (c->lamp == 0 && (c->user || c->owner)) return false;
        if (c->hold_live && !c->user && !p.card_wait) return false;
        if (c->stopped && c->was_open && !c->skip) return false;
        if (c->been_full && c->been_on) return false;
        if (c->refill_left_ms > 600000 || c->join_left_ms > 600000) return false;
        if (c->refill_left_ms % 100 || (c->refill_left_ms > 0 && !(c->been_full && (c->pending || wait)))) return false;
        if (c->join_left_ms > 30000 && !c->been_full && !(c->back && c->join_left_ms <= 60000)) return false;
        if (c->back && (c->relay || !c->user || c->been_full || c->long_rest || c->stop_held || !(busy || c->sched_hold))) return false;
        if (c->back && c->join_left_ms > 0 && (c->join_left_ms < p.gap_left_ms || c->join_left_ms > 60000 || p.back_age_ms < 300000)) return false;
        if (c->back && !busy && p.back_age_ms >= 300000) return false;
        if (c->extra_min > 0 && (!c->was_open || c->lamp == 0)) return false;
        if (c->stop_held && c->was_open && !c->skip && c->owner) return false;
        if (busy && (c->stop_held || c->need_press)) return false;
        if (c->hold_live && (!c->start_held || c->need_press)) return false;
        if (c->relay != (c->been_on && !wait) || (c->long_rest && !(c->paused && c->been_on))) return false;
        if (c->short_ms && !c->been_on) return false;
        if (c->sun_ms && !c->paused) return false;
        if (!c->sun_only ? c->auth_age_min != 0 : !c->user || c->been_on || c->lock || c->was_open || c->sched_hold || !(c->pending || wait)) return false;
        if (busy && c->skip && !c->was_open) return false; /* 예약 시간 밖의 충전은 예약이 꺼졌거나 우선이 걸린 것이고, 그때는 건너뛰기가 없다 */
        if (c->prio && (!c->user || c->need_reset || c->sun_only || c->been_on + c->pending + wait == 0 || q->prio)) return false;
        if ((!c->pending && c->wait_ms) || (!c->relay && c->lower_age_ms != 5100)) return false;
    }
    if (p.back_age_ms < 0 || p.back_age_ms > 600000 || (p.gap_left_ms > 0 && p.back_age_ms < 300000)) return false;
    if (p.card_wait ? p.card_age_ms > 599900 : p.card_age_ms != 0 || p.card_clock != 0) return false;
    if ((a->prio || b->prio) != (p.even_ms == 0) || p.even_ms > 1100 || p.even_ms % 100) return false;
    if (p.card_held ? p.card_off_ms > 900 || (p.card_msg != 0) != (p.card_off_ms == 0) : p.card_off_ms || p.card_msg) return false;
    if (a->relay && b->relay && a->offer_da != b->offer_da && !a->prio && !b->prio && !(a->offer_da < b->offer_da ? a : b)->heat_low) return false;
    if ((a->relay || b->relay || a->test_on || b->test_on) && p.bad_ms > 60000) return false;
    const int32_t used = a->offer_da + b->offer_da + (a->test_on ? 60 : 0) + (b->test_on ? 60 : 0);
    return used == 0 || p.last_load_da + used <= prev_limit;
}
/* 직전 상태와 맞는 직전 입력. 예약 설정은 직전 상태가 뜻하는 것과 다르면 이번 주기에 바뀐 것으로 본다. */
static ctrl_in_t prev_in(void) {
    ctrl_in_t q = i;
    int32_t *on[2] = { &q.sched_on_a, &q.sched_on_b }, *st[2] = { &q.sched_start_a_min, &q.sched_start_b_min };
    const int32_t en[2] = { p.c[0].sched_end_min, p.c[1].sched_end_min };
    q.home_limit_da = prev_limit;
    if (p.c[0].test_on || p.c[1].test_on) q.service_key = 1;
    q.sched_start_a_min = p.c[0].sched_start_min; q.sched_end_a_min = p.c[0].sched_end_min;
    q.sched_start_b_min = p.c[1].sched_start_min; q.sched_end_b_min = p.c[1].sched_end_min;
    for (int k = 0; k < 2; k++) {
        const conn_state_t *c = &p.c[k];
        const bool busy = c->relay || c->pending || c->paused || c->join_left_ms > 0;
        if (c->was_open || c->sched_hold) { *on[k] = 1; if (*st[k] == en[k]) *st[k] ^= 1; }
        else if (busy) *on[k] = 0;
        /* 직전 시각이 지금 설정과 안 맞으면 시각 설정을 이번 주기에 고친 것이다 */
        if (c->sun_only) { *on[k] = 0; *(k ? &q.solar_on_b : &q.solar_on_a) = 1; } /* 이번 주기에 바뀐 설정일 수 있다 */
        if (!c->extra_min && c->was_open != (*on[k] && in_window(p.clock_held, *st[k], en[k])) && *st[k] == (k ? i.sched_start_b_min : i.sched_start_a_min)) *st[k] ^= 1;
        if (p.back_age_ms >= 0) p.c[k].sched_start_min = *st[k];
    }
    return q;
}
int main(void) { int bad = 0;
    static char buf[1 << 20]; setvbuf(stdout, buf, _IOFBF, sizeof buf); /* 여러 프로세스의 출력이 섞이지 않게 */
'''

MUTATE = ' '.join([f'M(c[{k}].{v})' for k in (0, 1) for v in [*gen_contracts.ST.values(), 'sched_start_min', 'sched_end_min']] + [f'M({v})' for v in gen_contracts.ST_BOTH.values()]
                  + [f'N({v % x})' for x in 'ab' for v in gen_contracts.IN.values()] + [f'N({v})' for v in gen_contracts.IN_BOTH.values()])
HEAD = HEAD.replace('MUTATE', MUTATE)

GROW = ('TestAge', 'SunTime', 'ShortTime', 'AuthAge', 'RoomTime', 'WaitTime', 'OverTime', 'LowerAge', 'ClearTime')
LOCAL = r'(Want|GoOk|Ready|JoinHold)[AB]'

def same(k):
    """같은 주기의 값"""
    if k == 'ServiceOn': return 'o.service_on'
    if k[:-1] in OUT: return 'o.' + OUT[k[:-1]] % k[-1].lower()
    return f'v.{k}' if re.fullmatch(LOCAL, k) else f's.{field(k)[1]}'

def modes(given, x):
    """상황에 적힌 직전 값과 맞는 상태들(IDLE, ON, PEND, REST, JOIN)의 비트. 버리는 횟수를 줄이려는 것뿐이다."""
    g = lambda n: given.get(f'pre({n}{x})')
    m = {0, 1, 2, 3, 4}
    for n, k in (('Relay', 1), ('Offer', 1), ('OverTime', 1), ('Pending', 2), ('WaitTime', 2),
                 ('Paused', 3), ('RoomTime', 3), ('SunTime', 3), ('LongRest', 3), ('JoinLeft', 4), ('JoinHold', 4)):
        v = g(n)
        if v: m &= {k}
        elif v is not None and n in ('Relay', 'Offer', 'Pending', 'Paused', 'JoinLeft', 'JoinHold'): m -= {k}
    if g('HeatLow'): m &= {1}
    if g('Fault') not in (None, 'NoFault') or g('NeedReset') or g('ClearTime') or g('FaultCount') == 3: m &= {0, 2, 3}
    if g('SunOnly') or g('AuthAge'): m &= {2, 3, 4}
    if g('ShortTime'): m &= {1, 3, 4}
    if g('LowerAge') not in (None, 5100): m &= {1}
    if g('Lamp'): m &= {'Charging': {1}, 'Waiting': {0, 2, 3, 4}}.get(g('Lamp'), {0})
    if (given.get(f'pre(JoinLeft{"BA"["AB".index(x)]})') or 0) > 0: m &= {1}   # 상대가 충전 중일 때만 차례를 기다린다
    return sum(1 << k for k in m) or 31

def main():
    sits = yaml.safe_load(open(os.path.join(ROOT, 'spec/situations/EVC-CHG.yaml'), encoding='utf-8'))
    body = []
    only = sys.argv[1:]                                  # 상황 번호를 적으면 그것만. "i/n"이면 n묶음 가운데 i번째
    if only and '/' in only[0]:
        i, n = map(int, only[0].split('/'))
        sits, only = dict(list(sits.items())[i::n]), []
    if only: sits = {k: v for k, v in sits.items() if k.split('-S')[1] in only}
    for sid, sit in sits.items():
        # 결과의 BackAge가 0이면 첫 주기이다. 상황에 직접 적혀 있지 않아도 직전 상태는 처음 상태뿐이다
        if isinstance(sit['expect'], dict) and sit['expect'].get('BackAge') == 0: sit['given'].setdefault('pre(BackAge)', -100)
        # 기록 없이 켠 첫 주기의 직전 상태는 처음 상태뿐인데(ctrl_init), 기다리던 충전이 있었다고 적은 상황은 생길 수 없다
        if sit['given'].get('pre(BackAge)', 0) < 0 and sit['given'].get('SavedOk') is False and any(sit['given'].get(f'pre(Paused{x})') for x in 'AB'):
            print(f'({sid}: 기록 없이 켠 첫 주기에 있을 수 없는 직전 상태라 대조하지 않음)')
            continue
        given, sets, post = sit['given'], [], []
        near = {(v + d) % 1440 for k, v in given.items() if k == 'Clock' or k.startswith('Sched') and k[5:7] != 'On'
                for d in (-1, 0, 1)} or {99, 100, 101}
        near = sorted(near)
        for k, v in given.items():
            m = re.fullmatch(r'pre\((\w+)\)', k)
            if m and re.fullmatch('JoinHold[AB]', m[1]):  # 차례를 기다렸으면 남은 시간이 0보다 크다
                j = 'p.' + field('JoinLeft' + m[1][-1])[1]
                sets.append(f'if (!{j}) {j} = R(1, 10) * 100;' if v else f'{j} = 0;')
                continue
            if re.fullmatch(LOCAL, k):
                post.append(f'!!v.{k} == {val(v)}')
                continue
            if k == 'ServiceOn' or k[:-1] in OUT:         # 이번 주기의 실제 출력
                post.append(f'{same(k)} == {val(v)}')
                continue
            is_in, f = field(m[1] if m else k)
            # 주기마다 100씩 변하는 값은 우연히 맞기 어려우므로 직전 값을 맞춰 둔다
            step = -100 if k[:-1] in ('PauseAge', 'PrevPauseAge') else 100 if k[:-1] in ('RefillLeft', 'JoinLeft') or k == 'GapLeft' else -100 if k[:-1] in GROW and k[:-1] != 'AuthAge' or k in ('CardAge', 'BadTime', 'EvenTime', 'BackAge') else -1 if k[:-1] == 'Offer' else 0
            if step and v > 0 and v + step >= 0 and f'pre({k})' not in given:
                # 늘지 않고 그대로인 값(ShortTime)이나 이미 멈춘 값일 수도 있다
                sets.append(f'if (R(0, 1)) p.{f} = {f"R(0, 1) ? {v} : " if step < 0 else ""}{v + step};')
            elif step == -100 and v > 0 and f'pre({k})' not in given:
                sets.append(f'if (R(0, 1)) p.{f} = {v};')
            if m and is_in:                              # 직전 입력. 집 한도와 시각만 상태에 뜻이 있다 (CHG-037, 092)
                if m[1] == 'Clock': sets.append(f'p.clock_held = {val(v)};')
                if m[1][:-1] in ('SchedStart', 'SchedEnd'):
                    sets.append(f"p.c[{'AB'.index(m[1][-1])}].{'sched_start_min' if 'Start' in m[1] else 'sched_end_min'} = {val(v)};")
                if m[1] == 'HomeLimit': sets.append(f'prev_limit = {val(v)} < 100 ? 200 : {val(v)};')
            elif m: sets.append(f'p.{f} = {val(v)};')
            elif is_in: sets.append(f'i.{f} = {val(v)};')
            else: post.append(f's.{f} == {val(v)}')      # 같은 주기의 결과로 거른다
        for j, x in enumerate('AB'):                     # 늘려 준 시간은 시각과 예약 설정이 그대로여야 우연히 맞는다
            if given.get(f'Extra{x}', 0) > 0 and f'pre(Extra{x})' not in given:
                y = x.lower()
                sets.append(f"if (R(0, 1)) {{ p.c[{j}].extra_min = {given[f'Extra{x}']}; p.c[{j}].sched_start_min = i.sched_start_{y}_min; p.c[{j}].sched_end_min = i.sched_end_{y}_min;"
                            + ('' if 'pre(ClockHeld)' in given or 'pre(Clock)' in given else ' p.clock_held = i.clock_min;') + ' }')
        for x in 'AB':                                   # 두 대가 충전 중이면 직전 허용 전류는 같다
            y = 'BA'['AB'.index(x)]
            if f'pre(Offer{x})' in given and f'pre(Offer{y})' not in given:
                q = 'p.' + field('Offer' + y)[1]
                sets.append(f'if ({q} && !p.c[0].prio && !p.c[1].prio && !p.c[0].heat_low && !p.c[1].heat_low) {q} = {val(given[f"pre(Offer{x})"])};')
        if 'LastLoad' in given and 'HomeLoad' not in given:
            sets.append(f"if (R(0, 1)) i.home_load_da = {given['LastLoad']};")
        # 우선과 그것이 풀린 뒤의 시간은 서로 묶여 있으므로 적히지 않은 쪽을 맞춘다
        if 'pre(PrioA)' not in given and given.get('pre(PrioB)'): sets.append('if (!free || R(0, 1)) p.c[0].prio = false;')
        if 'pre(PrioB)' not in given and given.get('pre(PrioA)'): sets.append('if (!free || R(0, 1)) p.c[1].prio = false;')
        if given.get('pre(EvenTime)'): sets.append(' '.join(f'if (!free || R(0, 1)) p.c[{j}].prio = false;' for j in (0, 1) if f'pre(Prio{"AB"[j]})' not in given))
        if 'pre(EvenTime)' not in given: sets.append('if (!free || R(0, 1)) p.even_ms = p.c[0].prio || p.c[1].prio ? 0 : p.even_ms ? p.even_ms : 1100;')
        pool = {v for k, v in given.items() if re.search('User|Owner|CardWait|CardHeld|CardId', k) and 0 < v <= 50}
        pool = sorted(pool) + [c for c in (3, 4, 5, 6) if c not in pool][:2]
        match = ' '.join(f"match_card(&p.c[{j}], " + ', '.join(str(int(f'pre({n}{y})' in given)) for n in ('User', 'Owner', 'Lock')) + ');'
                         for j, y in enumerate('AB'))
        match += ' '.join(f" match_fault(&p.c[{j}], " + ', '.join(str(int(f'pre({n}{y})' in given)) for n in
                          ('Fault', 'ClearTime', 'FaultCount', 'NeedReset', 'Missed', 'Hot', 'HotCap', 'HeatLow', 'Lock')) + ');'
                          for j, y in enumerate('AB'))
        match += ' '.join(f" match_sun(&p.c[{j}], " + ', '.join(str(int(f'pre({n}{y})' in given)) for n in
                          ('SunOnly', 'AuthAge', 'ShortTime', 'SunTime')) + ');' for j, y in enumerate('AB'))
        match += ' '.join(f" match_test(&p.c[{j}], " + ', '.join(str(int(f'pre({n}{y})' in given)) for n in
                          ('TestOn', 'TestAge', 'StopUsed', 'BackCard', 'BackClock')) + ');' for j, y in enumerate('AB'))
        x = sit['expect']                                # allowed: 일어날 수 있음, forbidden: 일어나면 안 됨
        e = '1' if isinstance(x, str) else ' && '.join(f'{same(k)} == {val(v)}' for k, v in x.items())
        show = '' if isinstance(x, str) else ' '.join(f'if ({same(k)} != {val(v)}) printf("  {sid} {k}: %d, 기대 {v}\\n", (int){same(k)});' for k, v in x.items())
        # forbidden은 많이 돌려도 한 번도 없어야 하고, 나머지는 해당하는 경우가 있어야 한다
        fail, tries = ('hit', 300000) if x == 'forbidden' else ('!hit || ng', 1000000)
        # 솔버가 고른 상황에는 결과를 정하는 값이 빠진 것이 있어, 적지 않은 값에 따라 결과가 갈릴 수 있다. 사람이 확인한
        # 상황이 아니면, 모든 계약을 지키고 적힌 결과도 나왔을 때 실패로 보지 않고 따로 알린다.
        split = '0' if x == 'forbidden' or sit['status'] == '승인' else 'hit > ng && ng && !broken'
        # 솔버가 한 단계만 보고 골라 실제로는 생기지 않는 직전 상태도 있다. 있을 수 있는 상태에서 해당하는
        # 경우를 못 찾으면 상태를 따지지 않고 적힌 값 그대로 넣는다(free). 그때는 적지 않은 값에 따라 결과가
        # 갈리고 계약끼리도 부딪칠 수 있으므로, 적힌 결과가 나올 수 있는지만 본다.
        # 전원이 들어온 뒤 첫 주기이면 직전 상태는 처음 상태뿐이다
        first = given.get('pre(BackAge)') == -100
        need_v = 'v = internals(p, q, i);' if any(re.fullmatch(LOCAL, k) for k in [*given, *(x if isinstance(x, dict) else ())]) else ''
        start = 'p = init;' if first else ''
        sound = 'memcmp(&p, &init, sizeof p) == 0' if first else 'possible()'
        if first: match = ''
        passes = 1 if x == 'forbidden' else 2
        body.append(f'''{{ int hit = 0, ng = 0, free = 0, checked = 0; long poss = 0; seed = {int(sid.split('-S')[1]) * 2654435761 + 88172645463325252}u; /* 묶음을 나눠도 결과가 같게 */
 {' '.join(f'times[{j}] = {v};' for j, v in enumerate(near))} time_count = {len(near)}; {' '.join(f'cards[{j}] = {v};' for j, v in enumerate(pool))} card_count = {len(pool)}; clock_t t0 = clock();
 for (long n = 0; n < {tries} && (hit < 200 || ({int(split != '0')} && hit == ng)); n++) {{
 fill({modes(given, 'A')}, {modes(given, 'B')});
 {start} {' '.join(sets)} {match} if (!({sound})) {{ if (!poss && n > 300000) break; continue; }} poss++; q = prev_in(); s = p; ctrl_step(&i, &o); {need_v} const bool match = {' && '.join(post) or '1'};
 if ((match || checked++ < 20000)) contracts(p, q, i, o); /* 해당하는 경우는 모두, 아닌 경우는 일부만 */
 if (!match) continue;
 hit++; if (!({e})) {{ ng++; if (ng == 1 && !({split.replace('hit > ng && ng && !broken', '1')})) {{ {show} }} }} }}
 if (!hit && {passes} == 2) {{ free = 2;
 for (long n = 0, best = -1, last = 0; !hit && n < 40000000; n++) {{
 static state_t bp; static ctrl_in_t bi; if (n - last > 60000) best = -1, last = n;
 if (best < 0) fill_free(); else mutate(&bp, &bi);
 {' '.join(sets)} const state_t p0 = p; const ctrl_in_t i0 = i; q = prev_in(); s = p; ctrl_step(&i, &o); {need_v}
 const long score = 0{''.join(f' + ({c})' for c in post)}{'' if isinstance(x, str) else ''.join(f' + ({same(k)} == {val(v)})' for k, v in x.items())};
 if (score > best) last = n;
 if (score >= best) best = score, bp = p0, bi = i0;
 if (score == {len(post) + (0 if isinstance(x, str) else len(x))}) hit = 1; }} }}
 if ({split}) {{ printf("({sid}: 적지 않은 값에 따라 결과가 갈림, 해당 %d 가운데 %d)\\n", hit, ng); ng = 0; }}
 if (broken || (free == 2 ? !hit : ({fail}))) {{ bad++; printf("{sid}: 해당 %d, 어긋남 %d, 계약 어김 %d\\n", hit, ng, broken); broken = 0; }}
 if (hit && free == 2) printf("({sid}: 실제로는 생기지 않는 직전 상태로 대조)\\n");
 if (clock() - t0 > 3 * CLOCKS_PER_SEC) printf("({sid}: %.0f초 걸림, 해당 %d)\\n", (double)(clock() - t0) / CLOCKS_PER_SEC, hit); }}''')
    # 상황끼리 독립이라 나눠서 동시에 컴파일하고 돌린다. 컴파일이 오래 걸려 파일부터 나눈다
    cores = 1 if sys.argv[1:] and "/" in sys.argv[1] else os.cpu_count() or 1
    parts = [body[j::cores * 4] for j in range(cores * 4)]
    with tempfile.TemporaryDirectory() as d:
        gen_contracts.main(os.path.join(d, 'contracts.h'))
        def run(j):
            c = os.path.join(d, f's{j}.c')
            with open(c, 'w') as out: out.write('\n'.join([HEAD] + parts[j] + ['return bad; }']))
            subprocess.run(['cc', '-std=c99', '-O1', '-I', ROOT, '-I', d, c, '-o', c[:-2]], check=True)
            return subprocess.call([c[:-2]])
        with ThreadPoolExecutor(cores) as pool: codes = list(pool.map(run, range(len(parts))))
    bad = sum(c if c >= 0 else 1 for c in codes)         # 음수는 비정상 종료
    print(f'상황 {len(sits)}개 중 실패 {bad}')
    return bad != 0

sys.exit(main())

"""spec/situations의 기록된 상황을 모두 controller.c로 실행해 대조한다.
실행(프로젝트 폴더에서): python3 tests/test_situations.py   (PyYAML, cc 필요)
상황에 적지 않은 신호는, 있을 수 있는 상태 안에서 무작위로 여러 번 채운다."""
import os, re, subprocess, sys, tempfile
import yaml
import gen_contracts
from gen_contracts import ENUM, ROOT, field

val = lambda v: ENUM[v] if isinstance(v, str) else int(v)

HEAD = r'''
#include "controller.c"
#include <stdio.h>
#include <stdlib.h>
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
static int prev_limit;
static int times[32], time_count; /* 이 상황에 적힌 시각과 그 앞뒤 1분 */
#define TIME() times[R(0, time_count - 1)]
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
    c->skip = (mode != IDLE || c->lamp != 4) && R(0, 1); c->was_open = R(0, 1);
    c->been_full = mode != ON && !c->been_on && R(0, 1);
    if (c->been_full && (mode == PEND || mode == REST) && R(0, 1)) c->refill_left_ms = R(1, 6000) * 100;
    if (c->been_full && mode == JOIN && R(0, 1)) c->refill_left_ms = c->join_left_ms = R(1, 6000) * 100;
}
static int pick(int mask) { int m; do m = R(0, 4); while (!(mask >> m & 1)); return m; }
static void fill(int mask_a, int mask_b) {
    const int ma = pick(mask_a), mb = pick(mask_b), offer = near_da();
    fill_conn(&p.c[0], ma, offer); fill_conn(&p.c[1], mb, offer);
    p.last_load_da = R(0, 1) ? R(0, 1000) : R(0, 440);
    p.bad_ms = R(0, 1) ? 0 : R(0, 601) * 100;
    prev_limit = 1000;
    i = (ctrl_in_t){ R(0, 3), R(0, 1), R(0, 1), near_da(), R(0, 400), R(0, 1) ? 500 : R(0, 1000),
                     R(0, 1) ? R(-100, 1100) : R(0, 440), R(0, 3), R(0, 1), R(0, 1), near_da(), R(0, 400),
                     TIME(), R(0, 1), TIME(), TIME(), R(0, 1), TIME(), TIME() };
}
/* 있을 수 있는 상태인지 따지지 않고 상태 비트를 따로따로 채운다. */
static void fill_free(void) {
    fill(31, 31);
    if (R(0, 1)) { i.car_a = i.car_b = 2; i.stop_btn_a = i.stop_btn_b = 0; }
    for (int k = 0; k < 2; k++) {
        conn_state_t *c = &p.c[k], z;
        fill_conn(&z, REST, 0); c->paused = R(0, 2) == 0; c->room_ms = R(0, 1) ? z.room_ms : 9900; c->long_rest = R(0, 1);
        c->pending = R(0, 2) == 0; c->relay = R(0, 1); c->offer_da = c->relay ? near_da() : 0;
        c->join_left_ms = R(0, 2) ? 0 : R(1, 100) * 100; c->been_on = R(0, 1); c->stop_held = R(0, 1);
        c->hold_live = R(0, 1); c->need_press = R(0, 1);
        c->skip = R(0, 1); c->was_open = R(0, 1); c->been_full = R(0, 1); c->refill_left_ms = R(0, 1) ? 0 : R(1, 6000) * 100;
    }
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
        if (!busy && c->lamp == 4 && c->skip) return false;   /* 예약된 충전을 기다리는 중 */
        if (c->been_full && c->been_on) return false;
        if (c->refill_left_ms % 100 || (c->refill_left_ms > 0 && !(c->been_full && (c->pending || wait)))) return false;
        if (c->join_left_ms > 30000 && !c->been_full) return false;
        if (c->stop_held && c->was_open && !c->skip && c->lamp != 0) return false;
        if (busy && (c->stop_held || c->need_press)) return false;
        if (c->hold_live && (!c->start_held || c->need_press)) return false;
        if (c->relay != (c->been_on && !wait) || (c->long_rest && !(c->paused && c->been_on))) return false;
        if ((!c->pending && c->wait_ms) || (!c->relay && (c->over_ms || c->lower_age_ms != 5100))) return false;
        if (!c->paused && c->room_ms) return false;
    }
    if (a->relay && b->relay && a->offer_da != b->offer_da) return false;
    if ((a->relay || b->relay) && p.bad_ms > 60000) return false;
    return a->offer_da + b->offer_da == 0 || p.last_load_da + a->offer_da + b->offer_da <= prev_limit;
}
/* 시작 시각을 기다리던 직전 상태인지는 다른 값에서 정해진다. */
static void idle_wait(void) {
    for (int k = 0; k < 2; k++) {
        conn_state_t *c = &p.c[k];
        c->sched_wait = c->lamp == 4 && !c->relay && !c->pending && !c->paused && !c->join_left_ms && !c->was_open && !c->skip;
    }
}
/* 직전 상태와 맞는 직전 입력. 예약 설정은 직전 상태가 뜻하는 것과 다르면 이번 주기에 바뀐 것으로 본다. */
static ctrl_in_t prev_in(void) {
    ctrl_in_t q = i;
    int32_t *on[2] = { &q.sched_on_a, &q.sched_on_b }, *st[2] = { &q.sched_start_a_min, &q.sched_start_b_min };
    const int32_t en[2] = { i.sched_end_a_min, i.sched_end_b_min };
    q.home_limit_da = prev_limit;
    for (int k = 0; k < 2; k++) {
        const conn_state_t *c = &p.c[k];
        const bool busy = c->relay || c->pending || c->paused || c->join_left_ms > 0;
        if (c->was_open || (!busy && c->lamp == 4)) { *on[k] = 1; if (*st[k] == en[k]) *st[k] ^= 1; }
        else if (busy) *on[k] = 0;
    }
    return q;
}
int main(int argc, char **argv) { int bad = 0, k = 0;
    static char buf[1 << 20]; setvbuf(stdout, buf, _IOFBF, sizeof buf); /* 여러 프로세스의 출력이 섞이지 않게 */
    int part = atoi(argv[1]), parts = atoi(argv[argc - 1]);
'''

def modes(given, x):
    """상황에 적힌 직전 값과 맞는 상태들(IDLE, ON, PEND, REST, JOIN)의 비트. 버리는 횟수를 줄이려는 것뿐이다."""
    g = lambda n: given.get(f'pre({n}{x})')
    m = {0, 1, 2, 3, 4}
    for n, k in (('Relay', 1), ('Offer', 1), ('OverTime', 1), ('Pending', 2), ('WaitTime', 2),
                 ('Paused', 3), ('RoomTime', 3), ('LongRest', 3), ('JoinLeft', 4)):
        v = g(n)
        if v: m &= {k}
        elif v is not None and n in ('Relay', 'Offer', 'Pending', 'Paused', 'JoinLeft'): m -= {k}
    if g('LowerAge') not in (None, 5100): m &= {1}
    if g('Lamp'): m &= {'Charging': {1}, 'Waiting': {0, 2, 3, 4}}.get(g('Lamp'), {0})
    if (given.get(f'pre(JoinLeft{"BA"["AB".index(x)]})') or 0) > 0: m &= {1}   # 상대가 충전 중일 때만 차례를 기다린다
    return sum(1 << k for k in m) or 31

def main():
    sits = yaml.safe_load(open(os.path.join(ROOT, 'spec/situations/EVC-CHG.yaml'), encoding='utf-8'))
    src = [HEAD]
    for sid, sit in sits.items():
        given, sets, post = sit['given'], [], []
        near = {(v + d) % 1440 for k, v in given.items() if k == 'Clock' or k.startswith('Sched') and k[5:7] != 'On'
                for d in (-1, 0, 1)} or {99, 100, 101}
        near = sorted(near)
        for k, v in given.items():
            m = re.fullmatch(r'pre\((\w+)\)', k)
            is_in, f = field(m[1] if m else k)
            # 주기마다 100씩 변하는 값은 우연히 맞기 어려우므로 직전 값을 맞춰 둔다
            step = -100 if k[:-1] in ('PauseAge', 'PrevPauseAge') else 100 if k[:-1] in ('RefillLeft', 'JoinLeft') else 0
            if step and v > 0 and v + step >= 0 and f'pre({k})' not in given:
                sets.append(f'if (R(0, 1)) p.{f} = {v + step};')
            if m and is_in:                              # 직전 입력. 집 한도만 상태에 뜻이 있다 (CHG-037)
                if m[1] == 'HomeLimit': sets.append(f'prev_limit = {val(v)} < 100 ? 200 : {val(v)};')
            elif m: sets.append(f'p.{f} = {val(v)};')
            elif is_in: sets.append(f'i.{f} = {val(v)};')
            else: post.append(f's.{f} == {val(v)}')      # 같은 주기의 결과로 거른다
        for x in 'AB':                                   # 두 대가 충전 중이면 직전 허용 전류는 같다
            y = 'BA'['AB'.index(x)]
            if f'pre(Offer{x})' in given and f'pre(Offer{y})' not in given:
                q = 'p.' + field('Offer' + y)[1]
                sets.append(f'if ({q}) {q} = {val(given[f"pre(Offer{x})"])};')
        if 'LastLoad' in given and 'HomeLoad' not in given:
            sets.append(f"if (R(0, 1)) i.home_load_da = {given['LastLoad']};")
        x = sit['expect']                                # allowed: 일어날 수 있음, forbidden: 일어나면 안 됨
        e = '1' if isinstance(x, str) else ' && '.join(f's.{field(k)[1]} == {val(v)}' for k, v in x.items())
        # forbidden은 많이 돌려도 한 번도 없어야 하고, 나머지는 해당하는 경우가 있어야 한다
        fail, tries = ('hit', 300000) if x == 'forbidden' else ('!hit || ng', 1000000)
        # 솔버가 한 단계만 보고 골라 실제로는 생기지 않는 직전 상태도 있다. 있을 수 있는 상태에서 해당하는
        # 경우를 못 찾으면 상태를 따지지 않고 적힌 값 그대로 넣는다(free). 그때는 적지 않은 값에 따라 결과가
        # 갈리고 계약끼리도 부딪칠 수 있으므로, 적힌 결과가 나올 수 있는지만 본다.
        passes = 1 if x == 'forbidden' else 2
        # free에서는 결과가 나올 수 있는지만 보므로, 거기서 드문 값은 기대값에서도 힌트를 얻는다
        hints = []
        for k, v in {} if isinstance(x, str) else x.items():
            back = {'RoomTime': -100, 'RefillLeft': 100, 'JoinLeft': 100}.get(k[:-1])
            if back and v > 0 and f'pre({k})' not in given: hints.append(f'if (R(0, 1)) p.{field(k)[1]} = {v + back};')
        src.append(f'''if (k++ % parts == part) {{ int hit = 0, ng = 0, free = 0, checked = 0;
 {' '.join(f'times[{j}] = {v};' for j, v in enumerate(near))} time_count = {len(near)}; clock_t t0 = clock();
 for (; free < {passes} && !hit; free++) for (long n = 0; n < {tries} && (free ? ng == hit : hit < 200); n++) {{
 if (free) {{ fill_free(); {' '.join(hints)} }} else fill({modes(given, 'A')}, {modes(given, 'B')});
 {' '.join(sets)} idle_wait(); if (!free && !possible()) continue; s = p; ctrl_step(&i, &o); const bool match = {' && '.join(post) or '1'};
 if (!free && (match || checked++ < 20000)) contracts(p, prev_in(), i); /* 해당하는 경우는 모두, 아닌 경우는 일부만 */
 if (!match) continue;
 hit++; if (!({e})) ng++; }}
 if (broken || (free == 2 ? ng == hit : ({fail}))) {{ bad++; printf("{sid}: 해당 %d, 어긋남 %d, 계약 어김 %d\\n", hit, ng, broken); broken = 0; }}
 if (hit && free == 2) printf("({sid}: 실제로는 생기지 않는 직전 상태로 대조)\\n");
 if (clock() - t0 > 3 * CLOCKS_PER_SEC) printf("({sid}: %.0f초 걸림, 해당 %d)\\n", (double)(clock() - t0) / CLOCKS_PER_SEC, hit); }}''')
    src.append('return bad; }')
    with tempfile.TemporaryDirectory() as d:
        gen_contracts.main(os.path.join(d, 'contracts.h'))
        c = os.path.join(d, 's.c'); open(c, 'w').write('\n'.join(src))
        subprocess.run(['cc', '-std=c99', '-O2', '-I', ROOT, '-I', d, c, '-o', d + '/s'], check=True)
        n = min(os.cpu_count() or 1, 8)                  # 상황끼리 독립이라 나눠서 동시에 돌린다
        runs = [subprocess.Popen([d + '/s', str(k), str(n)]) for k in range(n)]
        codes = [r.wait() for r in runs]
    bad = sum(c if c >= 0 else 1 for c in codes)         # 음수는 비정상 종료
    print(f'상황 {len(sits)}개 중 실패 {bad}')
    return bad != 0

sys.exit(main())

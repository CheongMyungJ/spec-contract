"""spec/situations의 기록된 상황을 모두 controller.c로 실행해 대조한다.
실행(프로젝트 폴더에서): python3 tests/test_situations.py   (PyYAML, cc 필요)
상황에 적지 않은 신호는, 있을 수 있는 상태 안에서 무작위로 여러 번 채운다."""
import os, re, subprocess, sys, tempfile
import yaml

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
IN = dict(Car='car_a', StartBtn='start_btn_a', StopBtn='stop_btn_a', Cable='cable_a_da',
          Meas='meas_a_da', HomeLimit='home_limit_da', HomeLoad='home_load_da')
ST = dict(Relay='relay', Offer='offer_da', Lamp='lamp', Pending='pending', WaitTime='wait_ms',
          OverTime='over_ms', StartHeld='start_held', StopHeld='stop_held', HoldLive='hold_live',
          NeedPress='need_press', Paused='paused', BeenOn='been_on', LongRest='long_rest',
          RoomTime='room_ms', LastLoad='last_load_da', BadTime='bad_ms',
          PauseAge='pause_age_ms', PrevPauseAge='prev_pause_age_ms')
ENUM = dict(NoCar=0, NotReady=1, Request=2, Full=3, Dark=0, Plugged=1, Charging=2, Done=3, Waiting=4)
# 실제로는 생기지 않는 직전 상태로 기록된 상황. fill()의 상태 제한을 어기고 그 값을 넣는다.
FORCE = {'EVC-CHG-S56': ['p.need_press'], 'EVC-CHG-S64': ['p.hold_live'],
         'EVC-CHG-S100': ['p.been_on'], 'EVC-CHG-S119': ['p.long_rest']}
val = lambda v: ENUM[v] if isinstance(v, str) else int(v)

HEAD = r'''
#include "controller.c"
#include <stdio.h>
#include <stdlib.h>
#define R(a, b) ((a) + rand() % ((b) - (a) + 1))
static state_t p; static ctrl_in_t i; static ctrl_out_t o;
static void fill(void) {
    int mode = R(0, 3);
    p = (state_t){ .relay = mode == 1, .pending = mode == 2, .paused = mode == 3 };
    p.offer_da = p.relay ? R(60, 320) : 0;
    p.lamp = mode == 0 ? (int[]){0, 1, 3}[R(0, 2)] : mode == 1 ? 2 : 4;
    p.wait_ms = p.pending ? R(0, 599) * 100 : 0;
    p.over_ms = p.relay ? R(0, 50) * 100 : 0;
    p.start_held = R(0, 1); p.stop_held = mode == 0 && R(0, 1);
    p.need_press = mode == 0 && R(0, 1);
    p.hold_live = p.start_held && !p.need_press && R(0, 1);
    p.been_on = p.relay || (p.paused && R(0, 1));
    p.long_rest = p.paused && p.been_on && R(0, 1);
    p.room_ms = p.paused ? R(0, 100) * 100 : 0;
    p.last_load_da = R(0, 1000); p.bad_ms = R(0, p.relay ? 600 : 601) * 100;
    p.pause_age_ms = R(0, 36001) * 100; p.prev_pause_age_ms = R(p.pause_age_ms / 100, 36001) * 100;
    i = (ctrl_in_t){ R(0, 3), R(0, 1), R(0, 1), R(60, 320), R(0, 400), R(0, 1000), R(-100, 1100) };
}
int main(int argc, char **argv) { int bad = 0, k = 0;
    int part = atoi(argv[1]), parts = atoi(argv[argc - 1]);
'''

def main():
    sits = yaml.safe_load(open(os.path.join(ROOT, 'spec/situations/EVC-CHG.yaml'), encoding='utf-8'))
    src = [HEAD]
    for sid, sit in sits.items():
        pre, post = [], []
        for k, v in sit['given'].items():
            m = re.fullmatch(r'pre\((\w+)\)', k)
            if m and m[1] in IN: continue      # pre(HomeLimit)뿐. 아래에서 직전 허용 전류에 반영한다
            if m: pre.append((f'p.{ST[m[1]]}', val(v)))
            elif k in IN: pre.append((f'i.{IN[k]}', val(v)))
            else: post.append((f's.{ST[k]}', val(v)))   # 같은 주기의 결과로 거른다
        big = [f'{a} = {v};' for a, v in pre if a in ('i.home_load_da', 'p.pause_age_ms', 'p.prev_pause_age_ms',
               'p.wait_ms', 'p.over_ms', 'p.room_ms', 'p.bad_ms', 'p.last_load_da', 'p.offer_da',
               'i.cable_a_da', 'i.meas_a_da', 'i.home_limit_da')]
        big += [f'{a} = {v};' for a, v in pre if a in FORCE.get(sid, ())]
        flags = [f'{a} == {v}' for a, v in pre if f'{a} = {v};' not in big]
        if 'pre(HomeLimit)' in sit['given'] and 'pre(LastLoad)' in sit['given']:  # CHG-037은 직전 주기에도 지켜졌다
            room = sit['given']['pre(HomeLimit)'] - sit['given']['pre(LastLoad)']
            big.append(f'if (p.offer_da > {room}) p.offer_da = {room};')
        # 수치는 덮어쓰고, 0이 아닌 수치가 뜻하는 모드는 거른다
        need = {'p.wait_ms': 'p.pending', 'p.over_ms': 'p.relay', 'p.room_ms': 'p.paused', 'p.offer_da': 'p.relay'}
        flags += [need[a] for a, v in pre if a in need and v]
        g = ' && '.join(flags + ['1']); f = ' && '.join(f'{a} == {v}' for a, v in post) or '1'
        x = sit['expect']                                # allowed: 일어날 수 있음, forbidden: 일어나면 안 됨
        e = '1' if isinstance(x, str) else ' && '.join(f's.{ST[k]} == {val(v)}' for k, v in x.items())
        fail = 'hit' if x == 'forbidden' else '!hit || ng'
        if 'LastLoad' in sit['given'] and 'HomeLoad' not in sit['given']:
            big.append(f"if (R(0, 1)) i.home_load_da = {sit['given']['LastLoad']};")
        src.append(f'''if (k++ % parts == part) {{ int hit = 0, ng = 0; for (long n = 0; n < 3000000 && hit < 200; n++) {{ fill();
 if (!({g})) continue; {' '.join(big)} s = p; ctrl_step(&i, &o); if (!({f})) continue;
 hit++; if (!({e})) ng++; }}
 if ({fail}) {{ bad++; printf("{sid}: 해당 %d, 어긋남 %d\\n", hit, ng); }} }}''')
    src.append('return bad; }')
    with tempfile.TemporaryDirectory() as d:
        c = os.path.join(d, 's.c'); open(c, 'w').write('\n'.join(src))
        subprocess.run(['cc', '-std=c99', '-O1', '-I', ROOT, c, '-o', d + '/s'], check=True)
        n = min(os.cpu_count() or 1, 8)                  # 상황끼리 독립이라 나눠서 동시에 돌린다
        runs = [subprocess.Popen([d + '/s', str(k), str(n)]) for k in range(n)]
        codes = [r.wait() for r in runs]
    bad = sum(c if c >= 0 else 1 for c in codes)         # 음수는 비정상 종료
    print(f'상황 {len(sits)}개 중 실패 {bad}')
    return bad != 0

sys.exit(main())

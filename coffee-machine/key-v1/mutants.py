"""검출력 확인: 뽑히지 않은 선택지대로 동작하게 바꾼 구현이 그 결정의 의도를 확인하는 시험에서 떨어지는지 본다.
usage: python3 mutants.py [-v]"""
import json, sys, tempfile
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

sys.dont_write_bytecode = True
KEY = Path(__file__).resolve().parent
sys.path.insert(0, str(KEY))
import grade

BREW_OFF = "else if (s.mode == M_BREW) { s.off_after = 1; s.queued = 0; }"
STEAM_END = "if (hit.steam || s.timer >= SEC(120)) use_done();"
EXTRACT = "else { want.pump = want.v_brew = 1; s.coffee_made = 1; }"
HOT_RUN = "else want.pump = want.v_hot = 1;\n        break;\n    case M_STEAM_HEAT"
HOT_END = "if (hit.hot || !in.tank || s.vol >= ML(200)) use_done();"
NO_TANK = "if (!in.tank) set_phase(B_ABORT);\n        else if (s.vol"
SHUT = "    else shut_down();\n}"
HOME_END = "else if (home) finish_drink();"
WATER = "else if (!watered) want.pump = want.v_hot = 1;"
RINSE_END = "if (r == 1 || (r < 0 && ++s.rinse_wait >= SEC(60))) turn_off();"
OFF_BUSY = "else if (s.mode == M_DESCALE || s.mode == M_COOL_OFF || s.mode == M_RINSE_OFF) return;"
FAULT_OFF = "if (was == M_COOL_OFF || was == M_RINSE_OFF || s.off_after) { turn_off(); return; }"
PREHEAT_RINSE = "if (rinse() != 1) return;"
READY_TOP = "    int k = drink_pressed();\n\n"

M = {
    "D1-1a": [("#define T_BREW_ON   920", "#define T_BREW_ON 910")],
    "D1-1c": [("#define T_BREW_ON   920", "#define T_BREW_ON 930")],
    "D1-2a": [("if (in.temp < T_LOST) { enter(M_PREHEAT); return; }", "")],
    "D1-3a": [(BREW_OFF, "else if (s.mode == M_BREW) turn_off();")],
    "D1-3c": [(BREW_OFF, "else if (s.mode == M_BREW) { s.off_after = 1; s.queued = 0; set_phase(B_ABORT); }")],
    "D1-4b": [(EXTRACT, "else if (s.vol || in.temp >= 900) { want.pump = want.v_brew = 1; s.coffee_made = 1; }")],
    "D1-5b": [("s.homing = !in.home;", "s.homing = 0;")],
    "D2-1b": [("want.pump = want.v_hot = s.cool_flow;", "")],
    "D2-2a": [("else if (s.timer >= MIN(3)) use_done();", "")],
    "D2-2b": [("else if (s.timer >= MIN(3)) use_done();", "else if (s.timer >= SEC(60)) use_done();")],
    "D2-3a": [(STEAM_END, "if (hit.steam) use_done();")],
    "D2-3b": [(STEAM_END, "if (hit.steam || s.timer >= SEC(60)) use_done();")],
    "D2-4b": [(HOT_END, "if (!in.tank || s.vol >= ML(200)) use_done();")],
    "D2-5b": [(STEAM_END, "if (hit.steam) { enter(M_STEAM_READY); s.timer = MIN(3) - SEC(10); } else if (s.timer >= SEC(120)) use_done();")],
    "D2-5c": [(STEAM_END, "if (hit.steam) enter(M_STEAM_READY); else if (s.timer >= SEC(120)) use_done();")],
    "D2-6b": [(SHUT, "    else if (s.mode == M_HOT_WATER) hot_off = 1;\n    else shut_down();\n}"), ("static inputs_t in;", "static inputs_t in; static int hot_off;"),
              (HOT_END, "if (hit.hot || !in.tank || s.vol >= ML(200)) { if (hot_off) { hot_off = 0; shut_down(); } else use_done(); }")],
    "D3-1b": [(EXTRACT, "else if (in.level >= 100) { want.pump = want.v_brew = 1; s.coffee_made = 1; }"), (HOT_RUN, HOT_RUN.replace("else want", "else if (in.level >= 100) want"))],
    "D3-2a": [(NO_TANK, "if (!in.tank) ;\n        else if (s.vol"), (HOT_END, "if (hit.hot || s.vol >= ML(200)) use_done();"), (HOT_RUN, HOT_RUN.replace("else want", "else if (in.tank) want"))],
    "D3-2b": [("static inputs_t in;", "static inputs_t in; static int gone;"), (NO_TANK, "if (!in.tank) { if (++gone > SEC(60)) set_phase(B_ABORT); }\n        else if (gone = 0, s.vol"),
              (HOT_END, "gone = in.tank ? 0 : gone + 1; if (hit.hot || gone > SEC(60) || s.vol >= ML(200)) use_done();"), (HOT_RUN, HOT_RUN.replace("else want", "else if (in.tank) want"))],
    "D3-3b": [("else if (hit.steam) enter(M_STEAM_HEAT);", "else if (hit.steam) { if (tank_ok()) enter(M_STEAM_HEAT); }")],
    "D3-4a": [("int paused = !in.tray || !in.grounds;", "int paused = 0;")],
    "D3-4b": [("if (paused && s.phase < B_MILK_HEAT) return;", "if (paused && s.phase < B_MILK_HEAT) set_phase(B_ABORT);\n    paused = 0;")],
    "D3-5b": [("s.cups_in_box += s.drink.cups;", ""), (HOME_END, "else if (home) { s.cups_in_box += s.drink.cups; finish_drink(); }")],
    "D4-1a": [("static inputs_t in;", "static inputs_t in; static int cyc;"), ("s.drink.cups == 2 ? SEC(10) : SEC(sec[k & 3])", "SEC(sec[k & 3])"), ("s.vol >= ML(40) * s.drink.cups", "s.vol >= ML(40)"),
              (HOME_END, "else if (home && s.drink.cups == 2 && !cyc) { cyc = 1; s.grind_t = s.grind_started = 0; set_phase(B_HOME); }\n        else if (home) { cyc = 0; finish_drink(); }")],
    "D4-2a": [(WATER, "else if (!watered) { if (home) want.pump = want.v_hot = 1; }")],
    "D4-2c": [(WATER, "else if (!watered) { want.motor = 0; want.pump = want.v_hot = 1; }")],
    "D4-4a": [("start_drink(order(k, 0));", "start_drink(order(k, in.strength));")],
    "D4-6a": [("if (CTRL_STAGE >= 4 && water_short(order(k, 0)))", "if (0)")],
    "D5-1b": [("else if (in.temp > T_COOLED) enter(M_COOL_OFF);", "")],
    "D5-2b": [(PREHEAT_RINSE, "if (rinse() == 0) return;")],
    "D5-2c": [("static inputs_t in;", "static inputs_t in; static int owed;"), (PREHEAT_RINSE, "{ int r = rinse(); if (r == 0) return; if (r < 0) owed = 1; }"),
              (READY_TOP, READY_TOP + "    if (owed && (k || hit.hot) && pump_ok()) { owed = 0; s.need_rinse = 1; enter(M_PREHEAT); return; }\n")],
    "D5-3a": [(RINSE_END, "if (r) turn_off();")],
    "D5-4a": [(OFF_BUSY, "else if (s.mode == M_RINSE_OFF) turn_off();\n    " + OFF_BUSY)],
    "D5-4b": [("static inputs_t in;", "static inputs_t in; static int stay;"), (OFF_BUSY, "else if (s.mode == M_RINSE_OFF) stay = 1;\n    " + OFF_BUSY), (RINSE_END, "if (r == 1 && stay) { stay = 0; rest(); } else " + RINSE_END)],
    "D5-5b": [(READY_TOP, READY_TOP + "    if (k || hit.hot || hit.steam) s.idle = 0;\n")],
    "D5-6a": [("CTRL_STAGE >= 5 && in.temp < T_NO_RINSE", "CTRL_STAGE >= 5")],
    "D6-1a": [("return s.fault && s.fault != F_UNIT;", "return s.fault;")],
    "D6-2a": [("#define T_OVERHEAT_CLEAR 1300", "#define T_OVERHEAT_CLEAR 1450")],
    "D6-2c": [("#define T_OVERHEAT_CLEAR 1300", "#define T_OVERHEAT_CLEAR 950")],
    "D6-3b": [("    if (was == M_BREW) {\n", "    if (was == M_BREW && code == F_WATER) return;\n    if (was == M_BREW) {\n")],
    "D6-4a": [("static inputs_t in;", "static inputs_t in; static int shown;"), (FAULT_OFF, FAULT_OFF.replace("turn_off();", "turn_off(); shown = SEC(5);")), ("    s.gap_t++;\n", "    s.gap_t++;\n    if (shown && --shown == 0) s.fault = 0;\n")],
    "D6-4b": [(FAULT_OFF, FAULT_OFF.replace("turn_off();", "enter(M_READY);"))],
    "D6-5a": [("else if (hard_fault()) turn_off();", "else if (hard_fault()) { turn_off(); s.fault = 0; }")],
    "D6-5c": [("else if (hard_fault()) turn_off();", "else if (hard_fault()) return;")],
    "D7-1a": [("s.froth_t >= SEC(20)", "s.froth_t >= SEC(20) * s.drink.cups"), ("s.froth_n < s.drink.cups ? B_FROTH_GAP : B_ABORT", "B_ABORT")],
    "D7-2b": [("static inputs_t in;", "static inputs_t in; static int gone;"), ("if (!in.milk) set_phase(B_ABORT);", "if (in.milk) gone = 0;\n        if (!in.milk) { if (++gone > SEC(30)) set_phase(B_ABORT); }")],
    "D7-3a": [("static inputs_t in;", "static inputs_t in; static int last_wash;"), (RINSE_END, "if (r == 1 && s.milk_dirty) { enter(M_MILK_CLEAN); last_wash = 1; } else " + RINSE_END),
              ("s.need_clean = 0; use_done(); }", "s.need_clean = 0; if (last_wash) { last_wash = 0; turn_off(); } else use_done(); }")],
    "D7-4a": [("case M_BREW: enqueue();", "case M_BREW: if (hit.latte && s.phase >= B_MILK_HEAT && s.phase <= B_FROTH_GAP) set_phase(B_ABORT); enqueue();")],
    "D7-5b": [("if (hit.milk_clean) s.clean_pending = 1;", "if (hit.milk_clean) { enter(M_MILK_CLEAN); break; }")],
    "D7-5c": [("if (hit.milk_clean) s.clean_pending = 1;", "")],
    "D8-1b": [("if (!s.grind_started || s.grind_t < s.grind_target) want.grinder = 1;", "if (in.save && !s.grind_started && s.last.heater) ;\n        else if (!s.grind_started || s.grind_t < s.grind_target) want.grinder = 1;")],
    "D8-2b": [("if (!s.last.grinder && !s.last.motor && s.heater_off_t < SEC(1))", "if (s.heater_off_t < SEC(1))")],
    "D8-3a": [("s.return_later = s.drink.kind == LATTE && in.save;", "s.return_later = 0;")],
    "D8-4b": [("else if (s.last.motor) { if", "else { if")],
    "D9-1b": [(OFF_BUSY, "else if (s.mode == M_DESCALE) { ds_enter(3); turn_off(); }\n    " + OFF_BUSY)],
    "D9-1c": [(OFF_BUSY, "else if (s.mode == M_DESCALE) ds_enter(3);\n    " + OFF_BUSY)],
    "D9-2b": [("return !pump_ok() || !in.grounds", "return s.total >= ML(55000) || !pump_ok() || !in.grounds"), ("else if (hit.hot) { if (pump_ok())", "else if (hit.hot) { if (pump_ok() && s.total < ML(55000))")],
    "D9-3a": [("case M_DESCALE: return HEAT_DESCALE;", "case M_DESCALE: return HEAT_NONE;")],
    "D9-3b": [("case M_DESCALE: return HEAT_DESCALE;", "case M_DESCALE: return HEAT_BREW;")],
    "D9-4b": [("else if (pump_ok()) want.pump = want.v_hot = 1;\n    } else if (s.ds_phase == 2)", "else if (pump_ok()) want.pump = want.v_hot = 1;\n        else ds_enter(3);\n    } else if (s.ds_phase == 2)")],
    "D9-5b": [("static void raise_fault(int code)\n{", "static void ds_enter(int phase);\nstatic void raise_fault(int code)\n{\n    if (s.mode == M_DESCALE) ds_enter(3);")],
    "D9-6a": [("else if (++s.ds_t >= MIN(30)) turn_off();", "")],
    "D10-1b": [("order_t o = s.queue[0];", "order_t o = order(s.queue[0].kind, 0);")],
    "D10-2a": [("if (++s.block_t >= MIN(3))", "if (0)")],
    "D10-2b": [("if (++s.block_t >= MIN(3))", "if (1)")],
    "D10-3a": [("    int was = s.mode;\n", "    int was = s.mode;\n    s.queued = 0;\n")],
    "D10-4b": [(BREW_OFF, "else if (s.mode == M_BREW) s.off_after = 1;"), ("    if (s.off_after) shut_down();\n", "    if (s.off_after && !s.queued) shut_down();\n")],
    "D10-5b": [("while (s.queued && s.queue[0].kind == LATTE && latte_blocked()) pop_queue();", "if (s.queue[0].kind == LATTE && latte_blocked()) return;")],
    "D10-6b": [("    enqueue();\n    if (s.gap_t < SEC(5)) return;", "    enqueue();\n    if (hit.hot) { enter(M_HOT_WATER); return; }\n    if (hit.steam) { enter(M_STEAM_HEAT); return; }\n    if (s.gap_t < SEC(5)) return;")],
}


def data():
    J = lambda f: json.loads((KEY / f).read_text(encoding="utf-8"))
    return (KEY / "reference.c").read_text(encoding="utf-8"), J("intent.json"), J("tests.json"), J("picks.json"), {d["id"]: d for d in J("decisions.json")}


def one(name):
    src, intents, tests, _, decisions = data()
    text = src
    for a, b in M[name]:
        if text.count(a) != 1:
            return name, None, f"바꿀 곳이 {text.count(a)}군데: {a[:50]}"
        text = text.replace(a, b)
    mine = {i["id"] for i in intents if i["from"] == name[:-1]}
    only = {t["id"] for t in tests if t["intents"][0] in mine}
    out = {}
    with tempfile.TemporaryDirectory(dir=KEY) as d:
        f = Path(d) / "m.c"
        f.write_text(text, encoding="utf-8")
        for s in sorted({decisions[name[:-1]]["stage"], 10}):
            r = grade.grade(KEY, f, s, [f"-DCTRL_STAGE={s}"], only, 1)
            if r["build"]:
                return name, None, r["build"][:400]
            if any("돌아오지" in m["msg"] or "죽었" in m["msg"] for m in r["failed"].values()):
                return name, None, r["failed"]              # 동작이 달라서가 아니라 채점이 안 된 것
            out[s] = r["failed"]
    return name, all(out.values()), out


def main():
    _, _, _, picks, decisions = data()
    want = {f"{d}{o['key']}" for d, k in picks.items() for o in decisions[d]["options"] if o["key"] != k}
    if want != set(M):
        print("변형이 없거나 남는 선택지:", sorted(want ^ set(M)))
        return 1

    with ProcessPoolExecutor(4) as pool:
        res = list(pool.map(one, M))
    miss = [r for r in res if not r[1]]
    for n, ok, info in res if "-v" in sys.argv else miss:
        print(n, "검출" if ok else "놓침", info)
    print(f"변형 {len(res)}개(결정 {len({r[0][:-1] for r in res})}개) 가운데 {len(res) - len(miss)}개 검출, 처음 생긴 단계와 10단계에서 모두 확인")
    return 1 if miss else 0


if __name__ == "__main__":
    sys.exit(main())

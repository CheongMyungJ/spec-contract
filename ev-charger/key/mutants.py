"""검출력 확인. 뽑힌 결정을 다른 선택지대로 바꾼 구현은 그 의도의 시험에서 떨어져야 하고,
free.json의 결정은 어느 선택지대로 바꿔도 모든 시험을 통과해야 한다.
사용법: python3 mutants.py [D1-1 ...]"""
import json, os, subprocess, sys, tempfile
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path
import grade as G

SRC = Path("reference.c").read_text(encoding="utf-8")
load = lambda f: json.loads(Path(f).read_text(encoding="utf-8"))
decisions = {d["id"]: d for d in load("decisions.json")}
picks, free, intents, tests = load("picks.json"), load("free.json"), load("intent.json"), load("tests.json")


def define(name, old, new):
    return [(f"#define {name} {old}", f"#define {name} {new}")]


FIELDS = ("    int go, cap, pressed;", "    int go, cap, pressed;\n    int m1, m2, m3; long at;")
LOOP = "for (int i = 0; i < NCONN; i++) { conn_t *c = &con[i]; %s }\n"
AFTER_WINDOWS = "    update_windows();\n    update_faults();"
OUT = "out->relay_a = a->relay ||"
RAMP = "else c->offer += 1; "
CAP = "c->cap = heat_limited(c, c->cable);"
SHORT_REST = "if (room < MIN_DA) {"
RESUME = "room_t >= RESUME_HOLD && c->rest_t"
FIRST_PAIR = "        } else if (a->sun != b->sun) {\n            first"
SHARE = "        } else {\n            int each ="
UNPLUG = "if (c->car == 0) { unplugged(c); continue; }"
WIN_END = "if (c->p_win && !c->win) c->skip = c->need_card = 0;"
OWNER = "else if (c->lock || c->fault) owner_stop(c);"
HOUSE_STOP = "if (c->over_t > OVER_TIME || (CTRL_STAGE >= 3 && total > limit)) end_run(c);"
ROOM_LINE = "cars_room = update_tests(room);"
STOP_WAIT = [("if (CTRL_STAGE < 5) { end_run(c); return; }", "if (CTRL_STAGE < 5) { if (c->sched_on && !c->win) { %s } else end_run(c); return; }"),
             ("if (c->sched_on && !c->win) end_run(c);\n    else if (!c->lock", "if (c->sched_on && !c->win) { %s }\n    else if (!c->lock")]
SINCE = [("    c->req = 1;\n    c->skip = c->done", "    c->req = 1; c->at = tick;\n    c->skip = c->done")]


def pair(cond, first_a):
    """둘 다 할 수 있을 때 cond이면 first_a에 따라 한쪽만 한다"""
    return [("    a->blocked = b->blocked = 0;", f"    if (a->go && b->go && !first && ({cond})) {{ second = ({first_a}) ? b : a; first = second; stop = 1; }}\n    a->blocked = b->blocked = 0;")]


def low_start(who, da60):
    """who인 차는 여유가 6A보다 작아도 충전한다"""
    p = [(SHORT_REST, f"if (room < MIN_DA && !({who} && room > 0)) {{"), (RESUME, f"(room_t >= RESUME_HOLD || {who}) && c->rest_t")]
    if da60:
        p += [("else if (a->go) want[0] = imin(a->cap, room);", "else if (a->go) want[0] = imax(60, imin(a->cap, room));")]
    return p


WIN_T = [(AFTER_WINDOWS, "    update_windows();\n    " + LOOP % "c->m1 = c->win ? c->m1 + 1 : 0;" + "    update_faults();")]
SOLAR_WAIT = "if (c->req && c->sun && !c->started && c->card_age >= DAY_MIN)"
SHARE_PRIO = [("want[o] = imin(con[o].cap, room / 3);", "want[o] = imin(con[o].cap, imax(MIN_DA, room / 3));")]
BOTH_BACK = "if (back[0] && back[1]) con[1].delay = RESUME_GAP - JOIN_LEAD;"
TAIL = [("if (!c->go) c->relay = c->offer = c->join = 0;", "if (!c->go) { if (c->relay && c->done) c->m1 = %d; else if (c->m1) c->m1--; c->relay = c->offer = c->join = 0; }"),
        (OUT, "out->relay_a = a->m1 || a->relay ||")]
tail = lambda n: [(a, b.replace("%d", str(n))) for a, b in TAIL]
MIN_PASSED = "wrap_day(clock_min - p_clock)"

M = {
 "D1-1": {"a": define("READY_WAIT", "MINUTE(1)", "MINUTE(100000)"), "c": define("READY_WAIT", "MINUTE(1)", "MINUTE(5)")},
 "D1-3": {"a": [("(!c->p_start || c->p_stop)", "!c->p_start")]},
 "D1-4": {"a": [("if (c->relay && c->car == 1) end_run(c);", "")],
          "b": [("if (c->relay && c->car == 1) end_run(c);", "c->m1 = c->relay && c->car == 1 ? c->m1 + 1 : 0;"), ("c->car != 2 || c->fault", "(c->car != 2 && !(c->m1 && c->m1 <= 100)) || c->fault")]},
 "D1-6": {"b": [("        c->offer = want[i];\n        if (o->go", "        c->offer = imin(MIN_DA, want[i]);\n        if (o->go")],
          "c": [("        c->offer = want[i];\n        if (o->go", "        c->offer = imin(MIN_DA, want[i]); c->m1 = 51;\n        if (o->go"), (RAMP, "else if (c->m1 > 1) c->m1--; else if (c->m1 == 1) { c->m1 = 0; c->offer = want[i]; } else c->offer += 1; ")]},
 "D1-7": {"b": define("OVER_TIME", "SEC(5)", "0"),
          "c": [(HOUSE_STOP, "if (c->over_t > 2 * OVER_TIME || (CTRL_STAGE >= 3 && total > limit)) end_run(c); else if (c->over_t > OVER_TIME) c->m1 = 1;"), (CAP, CAP + " if (c->m1) c->cap = MIN_DA;")],
          "d": define("OVER_TIME", "SEC(5)", "SEC(10000000)")},
 "D1-8": {"b": tail(10), "c": tail(30)},
 "D2-1": {"b": define("RESUME_HOLD", "SEC(10)", "SEC(60)"), "c": define("RESUME_HOLD", "SEC(10)", "SEC(300)")},
 "D2-2": {"a": [(RAMP, "else c->offer = want[i]; ")], "c": [(RAMP, "else if (++c->m1 >= 100) { c->m1 = 0; c->offer = want[i]; } ")]},
 "D2-3": {"a": [("home_limit < 100 ? 200 : home_limit", "home_limit < 100 ? -1 : home_limit")],
          "b": [("return home_limit < 100 ? 200 : home_limit;", "if (home_limit >= 100) con[0].m1 = home_limit; return con[0].m1 ? con[0].m1 : -1;")]},
 "D2-4": {"a": [("if (c->rest && !c->p_start) { end_run(c); c->prio = 0; }", "")],
          "b": [("if (c->rest && !c->p_start) { end_run(c); c->prio = 0; }", "if (c->rest && !c->p_start) { room_t = RESUME_HOLD; c->rest_min = 0; }")]},
 "D2-5": {"b": [("if (c->relay) return 2;", "if (c->relay || (c->rest && c->rest_t < 100)) return 2;")], "c": [("if (c->relay) return 2;", "if (c->relay || c->rest) return 2;")]},
 "D2-6": {"a": define("SENSOR_GRACE", "MINUTE(1)", "0"), "c": define("SENSOR_GRACE", "MINUTE(1)", "MINUTE(100000)")},
 "D2-7": {"a": [("c->rest_min = LONG_REST;", "c->rest_min = 0;")], "c": define("LONG_REST", "MINUTE(5)", "MINUTE(10)")},
 "D2-8": {k: [("if (c->car == 2) c->ready_t = 0;", f"if (c->car == 2) c->ready_t = 0; if (c->rest && c->car == 1) {{ if (++c->m1 > {n}) end_run(c); }} else c->m1 = 0;")] for k, n in (("b", 600), ("c", 0))},
 "D3-1": {"a": SINCE + pair("!a->prio && !b->prio && a->sun == b->sun && room < 120", "a->at <= b->at"),
          "b": pair("!a->prio && !b->prio && a->sun == b->sun && room < 120", "tick / 6000 % 2 == 0"),
          "d": [("    a->blocked = b->blocked = 0;", "    if (a->go && b->go && !a->prio && !b->prio && a->sun == b->sun && room < 120) a->go = b->go = 0;\n    a->blocked = b->blocked = 0;")]},
 "D3-2": {"b": define("JOIN_LEAD", "SEC(1)", "0"), "c": define("JOIN_LEAD", "SEC(1)", "SEC(5)")},
 "D3-4": {"a": [(BOTH_BACK, "")], "b": SINCE + [(BOTH_BACK, "if (back[0] && back[1]) con[con[0].at <= con[1].at ? 1 : 0].delay = RESUME_GAP - JOIN_LEAD;")]},
 "D3-5": {"a": [("con[1].delay = BOTH_START_GAP - JOIN_LEAD;", ";")], "b": define("BOTH_START_GAP", "SEC(30)", "SEC(5)")},
 "D3-6": {"b": [(HOUSE_STOP, "if (c->over_t > OVER_TIME) end_run(c); c->m1 = c->meas - c->offer;"), ("} else c->over_t = 0;", "} else c->over_t = c->m1 = 0;"), (ROOM_LINE, ROOM_LINE + " cars_room -= con[0].m1 + con[1].m1;")],
          "c": [(HOUSE_STOP, "if (c->over_t > OVER_TIME || (CTRL_STAGE >= 3 && total > limit && c->over_t > 1)) end_run(c); else if (CTRL_STAGE >= 3 && total > limit) con[0].m1 = con[1].m1 = 20;"), (CAP, CAP + " if (c->m1) { c->m1--; c->cap = MIN_DA; }")]},
 "D3-7": {"a": define("REJOIN_WAIT", "MINUTE(10)", "0"), "b": define("REJOIN_WAIT", "MINUTE(10)", "MINUTE(100000)")},
 "D4-1": {"b": [(RESUME, "(room_t >= RESUME_HOLD || (c->sched_on && !c->started)) && c->rest_t")],
          "c": WIN_T + low_start("(c->sched_on && c->m1 > 6000)", 0), "d": WIN_T + low_start("(c->sched_on && c->m1 > 6000)", 1)},
 "D4-2": {"b": [(a, b % "") for a, b in STOP_WAIT],
          "c": [(a, b % "end_run(c); c->m1 = 1;") for a, b in STOP_WAIT] + [(WIN_END, "if (c->p_win && !c->win && !c->m1) c->skip = c->need_card = 0;"), ("    c->fault_n = 0;\n    c->prio = 0;", "    c->fault_n = c->m1 = 0;\n    c->prio = 0;")]},
 "D4-3": {"b": [("if (c->sched_on) c->skip = 1; else c->req = 0;", "if (c->sched_on) { c->skip = 1; c->m1 = c->win; } else c->req = 0;"), (WIN_END, "if (c->p_win && !c->win && !c->m1) c->skip = c->need_card = 0;")],
          "c": [(WIN_END, WIN_END + f" if (c->skip && c->win && c->p_win) {{ c->m1 += {MIN_PASSED}; if (c->m1 >= 60) c->skip = c->need_card = c->m1 = 0; }} else c->m1 = 0;")]},
 "D4-5": {"b": pair("room < 120 && (a->sched_on && a->win) != (b->sched_on && b->win)", "a->sched_on && a->win")},
 "D4-6": {"a": [("    room = house_room();", "    " + LOOP % "if (c->sched_start == c->sched_end) c->sched_on = 0;" + "    room = house_room();")],
          "b": [("if (c->sched_start == c->sched_end) return 0;", "if (c->sched_start == c->sched_end) return 1;")]},
 "D4-7": {"b": [(UNPLUG, "if (c->car == 0) c->m1 = 1; else if (c->m1) { c->m2 = c->win ? 600 : 0; c->m1 = 0; } else if (c->m2) c->m2--; " + UNPLUG), ("if (c->sched_on && !c->win && !c->prio) return 0;", "if ((c->sched_on && !c->win && !c->prio) || c->m2) return 0;")],
          "c": [(UNPLUG, "if (c->car == 0) c->m1 = 1; else if (c->m1) { c->m2 = c->win; c->m1 = 0; } " + UNPLUG), ("|| c->req || c->done) continue;", "|| c->req || c->done || c->m2) continue;")]},
 "D4-8": {"a": [("if (c->p_sched_on && !c->sched_on && c->skip)", "if (c->p_sched_on && !c->sched_on && !c->relay)")],
          "c": [("if (c->p_sched_on && !c->sched_on && c->skip)", "if (c->p_sched_on && !c->sched_on && !c->relay) c->release = tick + 3000;\n        if (c->p_sched_on && !c->sched_on && c->skip)")]},
 "D5-1": {"b": [("if (c->done) return 3;", "if (c->done) return c->lock ? 4 : 3;")], "c": [("if (c->car == 3) { c->done = 1;", "if (c->car == 3) { c->done = 1; c->lock = 0;")]},
 "D5-2": {"a": [("if (c->auth_t && --c->auth_t == 0)", "if (c->auth_t && !c->sched_on && --c->auth_t == 0)")],
          "c": [("if (c->auth_t && --c->auth_t == 0)", "if (c->auth_t && !(c->sched_on && c->card_age < 720) && --c->auth_t == 0)")],
          "d": [("if (c->auth_t && --c->auth_t == 0) c->user", "if (c->auth_t && --c->auth_t == 0) c->m1 = 1, c->user"), ("&& take_card(c)) begin_request(c, &con[1 - i]);", "&& take_card(c)) begin_request(c, &con[1 - i]);\n        else if (c->win && c->m1) { c->m1 = 0; begin_request(c, &con[1 - i]); }")]},
 "D5-3": {"b": [(UNPLUG, "if (c->car == 0) c->at = tick; " + UNPLUG), ("    if (n == 1) { give_to", "    if (n > 1) { free_one = con[1].at > con[0].at ? &con[1] : &con[0]; n = 1; }\n    if (n == 1) { give_to")],
          "c": [("    if (n == 1) { give_to", "    if (n > 1) { free_one = &con[0]; n = 1; }\n    if (n == 1) { give_to")]},
 "D5-6": {"b": [("    c->req = 1;\n    c->skip = c->done", "    c->req = 1; if (CTRL_STAGE >= 5) c->lock = 1;\n    c->skip = c->done")]},
 "D5-7": {"b": [(WIN_END, "if (c->p_win && !c->win) { c->skip = c->need_card = 0; if (CTRL_STAGE >= 5) c->user = c->req = 0; }")],
          "c": [(SOLAR_WAIT, "if (c->req && c->sched_on && !c->relay && c->card_age >= DAY_MIN) c->req = c->user = c->lock = 0;\n        " + SOLAR_WAIT)]},
 "D5-9": {"b": [("if (c->sched_on) c->need_card = 1; else c->user = 0;", "c->auth_t = CARD_LIFE;")]},
 "D6-1": {"b": [("if (c->temp < 750) c->hot = 0;", "if (c->temp < 750) c->hot = c->m1 = 0;"), ("        c->hot_cap = c->relay ?", "        c->m1 = c->relay && c->offer < 120;\n        c->hot_cap = c->relay ?"), ("c->car != 2 || c->fault", "c->car != 2 || c->m1 || c->fault")],
          "c": [("imin(c->offer, imax(MIN_DA, c->offer / 2)) : 0", "c->offer / 2 : 0")]},
 "D6-2": {"b": [("c->fault_t = cause ? 0 : c->fault_t + 1;", "c->m1 = cause ? c->m1 + 1 : 0; c->fault_t = c->m1 >= 10 ? 0 : c->fault_t + 1;")],
          "c": [("c->fault_t = cause ? 0 : c->fault_t + 1;", "c->fault_t++;"), ("if (c->fault_t >= FAULT_CLEAR) c->fault = 0;", "if (c->fault_t >= FAULT_CLEAR && !cause) c->fault = 0;")]},
 "D6-3": {"b": [("    c->fault_n = 0;\n    c->prio = 0;", "    c->prio = 0;"), ("int cause = c->leak", "if (c->fault) c->m1 = 0; else if (++c->m1 > 864000) c->fault_n = 0;\n        int cause = c->leak")],
          "c": [("    c->fault_n = 0;\n    c->prio = 0;", "    c->prio = 0;"), ("int cause = c->leak", "if (c->fault) c->m1 = 0; else if (++c->m1 > 36000) c->fault_n = 0;\n        int cause = c->leak")]},
 "D6-4": {"b": [(UNPLUG, "if (c->car == 0) { if (c->fault && c->user) { c->m1 = c->user; c->m2 = 3000; } if (c->m2) c->m2--; unplugged(c); continue; }\n        if (c->m1) { if (c->m2) { c->user = c->m1; c->req = 1; } c->m1 = 0; }")]},
 "D6-6": {"a": [("c->skip = c->win;", "c->skip = 0;")], "c": [("c->skip = c->win;", "c->skip = c->m1 = c->win;"), (WIN_END, WIN_END + " if (!c->win) c->m1 = 0;"), ("if (!c->car || c->need_reset || c->test_t) return;", "if (!c->car || c->need_reset || c->test_t || c->m1) return;")]},
 "D6-7": {"b": [(OWNER, "else if (c->lock) owner_stop(c);")]},
 "D7-1": {k: [(SHARE, "        } else if (a->sun != b->sun) {\n            int s = a->sun ? 0 : 1, n = 1 - s;\n            " + e + "\n" + SHARE)] for k, e in (
     ("a", "want[s] = imin(con[s].cap, room / 2); want[n] = imin(con[n].cap, room - want[s]);"),
     ("b", "want[s] = imin(con[s].cap, room / 2); want[n] = imin(con[n].cap, room / 2);"),
     ("d", "want[s] = want[n] = imin(imin(con[0].cable, con[1].cable), room / 2);"))},
 "D7-2": {"b": define("SUN_HOLD", "MINUTE(1)", "MINUTE(5)"), "c": define("SUN_HOLD", "MINUTE(1)", "SEC(10)")},
 "D7-3": {"a": [("    if (share >= MIN_DA) return", "    if (c->sun_ok_t >= SEC(60)) c->bridge_used = 0;\n    if (share >= MIN_DA) return")], "b": [("    if (share >= MIN_DA) return", "    if (share >= MIN_DA) c->bridge_used = 0;\n    if (share >= MIN_DA) return")]},
 "D7-5": {"b": [("    if (!c->sun) return 1;", "    int was = c->m1;\n    c->m1 = c->sun;\n    if (!c->sun) return 1;"), ("if (!c->relay || c->bridge_used >= SUN_BRIDGE) return 0;", "if (!c->relay || !was || c->bridge_used >= SUN_BRIDGE) return 0;")]},
 "D7-6": {"a": [(SOLAR_WAIT, "if (0)")], "c": [(SOLAR_WAIT, "c->m1 = c->req && c->sun && !c->started && !solar_spare ? c->m1 + minutes : 0;\n        if (c->m1 >= 240)")]},
 "D7-8": {"a": [("stop = solar_spare >= MIN_DA && (", "stop = 0 && (")], "c": [("first = a->sun ? a : b; second = a->sun ? b : a;", "first = a->sun ? b : a; second = a->sun ? a : b;")]},
 "D7-9": {"b": [("c->sun = follows_sun(c);", "if (c->sun && !c->solar_on && !c->relay) c->req = 0;\n        c->sun = follows_sun(c);")]},
 "D8-1": {"b": SHARE_PRIO + [("(room < 3 * MIN_DA || (second->blocked && room18_t < RESUME_HOLD))", "room < 2 * MIN_DA")],
          "c": SHARE_PRIO + [("(room < 3 * MIN_DA || (second->blocked && room18_t < RESUME_HOLD));", "(room < 3 * MIN_DA || (second->blocked && room18_t < RESUME_HOLD));\n            if (++second->m1 > 21000) second->m1 = 1;\n            if (room >= 120 && second->m1 > 18000) stop = 0;")]},
 "D8-2": {"b": [("            con[1 - i].prio = 0;\n", "")], "c": [("if (c->prio_btn && !c->p_prio_btn && active(c)", "if (c->prio_btn && !c->p_prio_btn && !con[1 - i].prio && active(c)")]},
 "D8-6": {"b": [("                c->need_reset = 1;\n                c->prio = 0;", "                c->need_reset = 1;")]},
 "D8-9": {"b": [("    end_run(c);\n    c->prio = 0;\n    c->lock = 0;", "    end_run(c);\n    c->lock = 0;")]},
 "D9-1": {"a": [("c->extra_min = in->outage_min;", "c->extra_min = 0;")], "c": [("c->extra_min = in->outage_min;", "c->extra_min = imin(in->outage_min, 60);")]},
 "D9-2": {"b": [(RESUME, "(room_t >= RESUME_HOLD || c->release) && c->rest_t")], "c": low_start("(c->release && tick >= 6000)", 0), "d": low_start("(c->release && tick >= 6000)", 1)},
 "D9-3": {"b": [("if (lamp[i] != 2 && lamp[i] != 4) continue;", "if (lamp[i] != 2 && !(lamp[i] == 4 && c->sched_on)) { c->user = 0; continue; }")], "c": [("if (lamp[i] != 2 && lamp[i] != 4) continue;", "if (lamp[i] != 2 && !(lamp[i] == 4 && (c->sched_on || in->outage_min <= 60))) { c->user = 0; continue; }")]},
 "D9-4": {"a": [("    if (x->sched_on != y->sched_on) return x->sched_on;\n", "    return x < y;\n")], "c": [("    if (x->sched_on != y->sched_on) return x->sched_on;\n", "    return x->solar_on != y->solar_on ? !x->solar_on : x < y;\n")]},
 "D9-5": {"a": [("    c->pressed = 1;", "    c->pressed = 1; c->release = 0;")]},
 "D9-6": {k: [("if (!c->car || !user[i]) continue;", "if (!user[i]) continue;"), (UNPLUG, f"if (c->car == 0) {{ if (tick < {n} && c->release && !c->m1) continue; unplugged(c); continue; }} c->m1 = 1;")] for k, n in (("b", 3000), ("c", 6000))},
 "D9-7": {"b": [("if (!c->relay || c->bridge_used >= SUN_BRIDGE) return 0;", "if ((!c->relay && !c->release) || c->bridge_used >= SUN_BRIDGE) return 0;")]},
 "D9-9": {"b": [("c->release = BOOT_WAIT;", "c->release = lamp[i] == 4 && c->sched_on ? 0 : BOOT_WAIT;")], "c": [("if (lamp[i] != 2 && lamp[i] != 4) continue;", "if (lamp[i] != 2 && !(lamp[i] == 4 && !c->sched_on)) { c->user = 0; continue; }")]},
 "D10-1": {"b": [("&& room >= TEST_DA + other)", "&& room >= TEST_DA + other && !(con[1 - i].relay && room < 120))")],
           "c": [("if (c->test_t) used += TEST_DA;", "c->m1 = con[1 - i].relay && room < 120 && room >= 90 ? room - 60 : 60;\n        if (c->test_t) used += c->m1;"), ("a->test_t ? TEST_DA", "a->test_t ? a->m1"), ("b->test_t ? TEST_DA", "b->test_t ? b->m1")]},
 "D10-6": {"a": [("c->need_reset = c->fault = c->fault_n = 0;", "c->need_reset = c->fault = c->fault_n = 0; c->m1 = 1;"), ("c->car != 2 || c->fault", "c->car != 2 || (c->m1 && service_key) || c->fault")]},
 "D10-7": {"b": [("service_key = in->service_key;", "if (!in->service_key) con[0].m1 = 1; service_key = in->service_key && con[0].m1;")]},
}

EARLY = lambda n: [("if (!c->car || c->need_reset || c->test_t) return;", f"if (!c->car) c->m1 = {n};\n    if (!c->car || c->need_reset || c->test_t) return;"),
                   ("        c->pressed = 0;\n", "        c->pressed = 0;\n        if (c->m1) { c->m1--; if (c->car && c->car != 3) { c->m1 = 0; press_start(c, &con[1 - i]); } }\n")]
AGAIN = lambda n: [("if (c->car == 2) c->ready_t = 0;", f"if (c->car == 2) c->ready_t = 0;\n        if (c->done && c->started) {{ c->m1++; if (c->car == 2 && c->m1 >= {n} && (CTRL_STAGE < 5 || (c->user && c->lock))) begin_request(c, &con[1 - i]); }} else c->m1 = 0;")]
GONE = ("    for (int i = 0; i < NCONN; i++) {\n        conn_t *c = &con[i], *o", "    if (was_on[0] && was_on[1]) { if (!con[0].go) con[1].m1 = %s; if (!con[1].go) con[0].m1 = %s; }\n    for (int i = 0; i < NCONN; i++) {\n        conn_t *c = &con[i], *o")
SAME_START = lambda n: [("    arm_schedules();\n    cars", f"    arm_schedules();\n    if (tick && con[0].win && !con[0].p_win && con[1].win && !con[1].p_win) con[1].delay = {n} - JOIN_LEAD;\n    cars")]
OWN = "for (int i = 0; i < NCONN && msg == 1; i++)"
OTHER_FREE = "int spare = 0; for (int i = 0; i < NCONN; i++) spare |= con[i].car && !con[i].user;\n        int mine = 0; for (int i = 0; i < NCONN; i++) mine |= con[i].user == card_id && !con[i].auth_t;\n        "
BRIDGE = "if (!c->relay || c->bridge_used >= SUN_BRIDGE) return 0;"
PRIO_TIME = lambda m: [("        c->pressed = 0;\n", f"        c->pressed = 0;\n        c->m2 = c->prio ? c->m2 + 1 : 0; c->m1 = c->prio ? c->m1 + {MIN_PASSED} : 0;\n        if (c->m1 >= {m} || c->m2 >= {m} * 600) c->prio = 0;\n")]
PRIO_GONE = lambda n: [("if (c->car == 2) c->ready_t = 0;", f"if (c->car == 2) c->ready_t = 0; c->m1 = c->prio && c->car == 1 ? c->m1 + 1 : 0; if (c->m1 > {n}) c->prio = 0;")]

# 아무래도 좋은 결정. 빈 목록은 기준 구현이 그 선택지대로 움직이는 것이다.
N = {
 "D1-2": {"a": [], "b": EARLY(300), "c": EARLY(1200)},
 "D1-5": {"a": [], "b": AGAIN(0), "c": AGAIN(6000)},
 "D3-3": {"a": [], "b": [(GONE[0], GONE[1].replace("%s", "1")), (RAMP, "else if (c->m1) { c->m1 = 0; c->offer = want[i]; } else c->offer += 1; ")],
          "c": [(GONE[0], GONE[1].replace("%s", "100")), (RAMP, "else if (c->m1 > 1) c->m1--; else if (c->m1) { c->m1 = 0; c->offer = want[i]; } else c->offer += 1; ")]},
 "D4-4": {"a": [], "b": SAME_START(100), "c": SAME_START(600)},
 "D4-9": {"a": [], "b": [("    c->rest = 1;\n", "    c->rest = 1; c->m1 = 1;\n"), (WIN_END, "if (c->p_win && !c->win) { c->need_card = 0; c->skip = c->m1 && !c->done; c->m1 = 0; }")]},
 "D5-4": {"a": [(OWN, OTHER_FREE + "for (int i = 0; i < NCONN && msg == 1 && !spare; i++)")],
          "b": [(OWN, OTHER_FREE + "if (msg == 1 && spare && mine) { msg = 2; used = 1; }\n        " + OWN)],
          "c": [("    if (n == 1) { give_to(free_one, card); return; }", "    if (n > 1) { for (int i = 0; i < NCONN; i++) if (con[i].car && !con[i].user) give_to(&con[i], card); return; }\n    if (n == 1) { give_to(free_one, card); return; }")]},
 "D5-5": {"a": [], "b": [(OWNER, "else if (c->relay) { int u = c->user; owner_stop(c); c->user = u; c->need_card = c->lock = 1; }\n    " + OWNER)],
          "c": [(OWNER, "else if (c->relay) c->lock = 0;\n    " + OWNER), ("    if (c->relay || tick < c->release) return;", "    if (c->relay && !c->lock) { owner_stop(c); return; }\n    if (c->relay || tick < c->release) return;")]},
 "D5-8": {"a": [], "b": [("    if (c->relay || tick < c->release) return;", "    if (c->relay || tick < c->release) return;\n    if (c->rest) { owner_stop(c); return; }")]},
 "D6-5": {"a": [("if (c->fault_t >= FAULT_CLEAR) c->fault = 0;", "if (c->fault_t >= FAULT_CLEAR) { c->fault = 0; c->m1 = 1; }"), ("    if (c->again_t) {\n", "    if (c->m1 && other->relay && limit_now() - load_good < 120) return 0;\n    c->m1 = 0;\n    if (c->again_t) {\n")], "b": []},
 "D6-8": {"a": [], "b": [("            else c->req = c->user = 0;\n", "")], "c": [("            else c->req = c->user = 0;\n", "            else c->req = 0;\n")]},
 "D6-9": {"a": [], "b": [("if (c->car && ++c->fault_n", "if (c->car && c->relay && ++c->fault_n")]},
 "D7-4": {"a": [], "b": [(BRIDGE, "if ((!c->relay && !(c->rest && c->bridge_used)) || c->bridge_used >= SUN_BRIDGE) return 0;")]},
 "D7-7": {"a": [], "b": [("            c->fault = cause;\n", "            c->fault = cause; c->m1 = c->relay && c->sun;\n"), (BRIDGE, "if ((!c->relay && !c->m1) || c->bridge_used >= SUN_BRIDGE) return 0;"), ("        c->started = 1;\n", "        c->started = 1; c->m1 = 0;\n")]},
 "D8-3": {"a": [], "b": [("        c->pressed = 0;\n", "        c->pressed = 0;\n        if (c->prio_btn && !c->p_prio_btn && c->car && !active(c)) c->m1 = 6000;\n        if (c->m1) { c->m1--; if (active(c)) { con[1 - i].prio = 0; c->prio = 1; c->m1 = 0; } }\n")]},
 "D8-4": {"a": [("            con[1 - i].prio = 0;\n            c->prio = 1;", "            con[1 - i].prio = 0;\n            c->prio = !c->prio;")], "b": []},
 "D8-5": {"a": [], "b": PRIO_TIME(120), "c": PRIO_TIME(240)},
 "D8-7": {"a": [(RESUME, "(room_t >= RESUME_HOLD || c->prio) && c->rest_t")], "b": []},
 "D8-8": {"a": [], "b": PRIO_GONE(3000), "c": PRIO_GONE(0)},
 "D9-8": {"a": [], "b": [("    c->pressed = 1;", "    c->pressed = 1; if (tick < other->release) c->release = other->release + BOOT_GAP;")]},
 "D10-2": {"a": [], "b": [("if (c->car == 3 || !take_card(c)) return;", "if (c->car == 3) return;\n    if (!take_card(c)) { if (!service_key) return; c->m1 = 1; }"),
                          ("        c->pressed = 0;\n", "        c->pressed = 0;\n        if (c->m1 && !service_key) { c->m1 = 0; c->req = c->lock = 0; }\n"), ("if (c->sched_on && !c->win && !c->prio) return 0;", "if (c->sched_on && !c->win && !c->prio && !c->m1) return 0;")]},
 "D10-3": {"a": [], "b": [("&& room >= TEST_DA + other)", "&& room >= TEST_DA && !other)")],
           "c": [("if (c->test_btn && !c->p_test_btn && service_key", "if (c->test_btn && !c->p_test_btn && service_key && other) c->m1 = 1;\n        if (((c->test_btn && !c->p_test_btn) || c->m1) && service_key && !other"), ("            c->test_t = TEST_TIME;", "            { c->test_t = TEST_TIME; c->m1 = 0; }")]},
 "D10-4": {"a": [], "b": [("&& !c->relay && !active(c) && room", "&& !c->relay && room")]},
 "D10-5": {"a": [], "b": [("if (!reset || cause) continue;", "if (!reset) continue;")]},
 "D10-8": {"a": [("    c->rest_t = c->rest_min = c->delay = 0;", "    c->rest_t = c->rest_min = c->delay = 0;\n    c->m1 = !house_short && c->relay;"), (RESUME, "(room_t >= RESUME_HOLD || c->m1) && c->rest_t")], "b": []},
}


def mutate(patches):
    src = SRC
    for old, new in [FIELDS, *patches]:
        if src.count(old) != 1:
            raise SystemExit(f"바꿀 곳이 {src.count(old)}개: {old}")
        src = src.replace(old, new)
    return src


fields, all_intents, all_tests, _ = G.load(".")


def run(src, name, stage, tmp, only=None):
    """grade.py와 같은 시험을 이 프로세스 안에서 돌린다 (시험마다 ctrl_init으로 다시 시작한다)"""
    todo = [t for t in G.used(all_tests, G.alive(all_intents, stage), stage) if only is None or t["id"] in only]
    so = f"{tmp}/{name}-{stage}.so"
    r = subprocess.run(["gcc", "-std=c11", "-O0", "-shared", "-fPIC", f"-I{tmp}/h{stage}", f"-DCTRL_STAGE={stage}", "-o", so, "-x", "c", "-", "-lm"], input=src.encode(), capture_output=True)
    if r.returncode:
        raise RuntimeError(f"{name}: {r.stderr.decode()[:1000]}")
    failed = {t["id"]: bad for t in todo if (bad := G._run(".", so, fields, stage, t))}
    os.remove(so)
    return len(todo), failed


def work(arg):
    (kind, d, k, stage), tmp = arg
    src = mutate((M if kind == "pick" else N)[d][k])
    only = None
    if kind == "pick":                          # 그 의도의 시험만 본다
        mine = {i["id"] for i in intents if i["from"] == d}
        only = {t["id"] for t in tests if t["intents"][0] in mine}
    return (kind, d, k, stage), run(src, d + k, stage, tmp, only)


def main():
    want = set(sys.argv[1:])
    use = lambda d: not want or d in want
    gaps, jobs = [], []
    for d, dec in decisions.items():
        for kind, table in (("pick", M), ("free", N)):
            if d not in (picks if kind == "pick" else free) or not use(d):
                continue
            for k in [o["key"] for o in dec["options"]]:
                if kind == "pick" and k == picks[d]:
                    continue
                if k not in table.get(d, {}):
                    gaps.append(d + k)
                    continue
                # 뽑힌 결정은 의도가 살아 있는 단계마다, free는 10개 단계 모두
                live = [s for s in range(1, 11) if kind == "free" or any(i["from"] == d for i in G.alive(intents, s).values())]
                jobs += [(kind, d, k, s) for s in live]
    jobs.sort(key=lambda j: -j[3])              # 오래 걸리는 것부터
    done = {}
    with tempfile.TemporaryDirectory(dir=".") as tmp:
        for s in range(1, 11):
            (Path(tmp) / f"h{s}").mkdir()
            (Path(tmp) / f"h{s}" / "controller.h").write_text(G.header(fields, s), encoding="utf-8")
        with ProcessPoolExecutor(os.cpu_count()) as pool:
            for (kind, d, k, s), (n, f) in pool.map(work, [(j, tmp) for j in jobs], chunksize=2):
                done.setdefault((kind, d, k), {})[s] = (n, f)
    caught = missed = fine = broken = 0
    for (kind, d, k), res in sorted(done.items(), key=lambda x: (x[0][0], decisions[x[0][1]]["stage"], x[0])):
        if kind == "free":
            bad = {s: f for s, (n, f) in sorted(res.items()) if f}
            fine += not bad; broken += bool(bad)
            for s, f in bad.items():
                print(f"[free] {d}{k} {s}단계에서 떨어짐: {json.dumps(f, ensure_ascii=False)[:400]}")
        else:
            miss = [s for s, (n, f) in sorted(res.items()) if not f]
            caught += not miss; missed += bool(miss)
            if miss:
                print(f"[놓침] {d}{k}: {miss}단계에서 통과함")
    print(f"뽑히지 않은 선택지 {caught + missed}개 중 {caught}개 검출, free 선택지 {fine + broken}개 중 {fine}개 통과")
    if gaps:
        print("만들지 않은 것:", gaps)
    sys.exit(bool(missed or broken or gaps))


if __name__ == "__main__":
    main()

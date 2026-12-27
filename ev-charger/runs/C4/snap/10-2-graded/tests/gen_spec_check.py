#!/usr/bin/env python3
"""spec/의 계약, 성질, 상황의 식을 그대로 C로 옮겨 controller.c의 내부 상태와 견주는 시험을 만든다.
사람이 옮겨 적지 않으므로 식을 잘못 읽은 것까지 잡는다. (PyYAML 필요, ctrl 폴더에서)
  python3 tests/gen_spec_check.py > /tmp/sc.c && cc -std=gnu99 -O2 -I. /tmp/sc.c -o /tmp/sc && /tmp/sc
"""
import ast
import yaml

spec = yaml.safe_load(open("spec/specs/charge.yaml"))
dic = yaml.safe_load(open("spec/dictionary/signals.yaml"))
situations = yaml.safe_load(open("spec/situations/CHG.yaml"))
sig, defs = dic["signals"], dic["defs"]
values = {}
for name, s in sig.items():
    if isinstance(s["t"], list):
        for i, v in enumerate(s["t"]):
            v = "Off" if v is False else v
            assert values.setdefault(v, i) == i, v

# 신호 이름과 controller.c의 이름
CONN = dict(Relay="relay", Offer="offer_da", Request="request", Finished="finished", StartSeen="start_seen",
            OverCount="over_count", WaitCount="wait_count", Resting="resting", JoinLeft="join_left",
            RestAge="rest_age", PrevRestAge="prev_rest_age", LongRest="long_rest", Window="window", Skip="skip",
            Charged="charged", Obeyed="obeyed_da", WasFull="was_full", RefillLeft="refill_left", Lock="lock",
            User="user", CardAge="card_age", Awaiting="awaiting", Armed="armed", Fault="fault",
            NeedReset="need_reset", FaultLeft="fault_left", FaultCount="fault_count", Hot="hot", Base="base_da",
            HeatCap="heat_cap_da", Began="began", NeedTap="need_tap",
            Bridge="bridge", CardDay="card_day", CardMin="card_min", Served="served",
            Prio="prio", PrioSeen="prio_seen", SameCar="same_car", Resume="resume", GraceLeft="grace_min",
            TestLeft="test_left", TestSeen="test_seen", TestStop="test_stop", Work="work", Pause="pause")
SHARED = dict(LastLoad="home.last_load_da", BadCount="home.bad_count", RoomCount="home.room_count",
              Limit="home.limit_da", CardSeen="reader.seen", CardMsg="reader.msg", ResetSeen="reset_seen",
              WideCount="home.wide_count", SunCount="sun.sun_count", PairCount="sun.pair_count",
              SpareCount="home.spare_count", UpCount="power.up_count", GapLeft="power.gap_left",
              SideCount="home.side_count", ServiceOn="out.service_on")
INPUT = dict(Car="car_%s", StartBtn="start_btn_%s", StopBtn="stop_btn_%s", Cable="cable_%s_da", Meas="meas_%s_da",
             SchedOn="sched_on_%s", SchedStart="sched_start_%s_min", SchedEnd="sched_end_%s_min", Leak="leak_%s",
             Temp="temp_%s_dc", HomeLimit="home_limit_da", HomeLoad="home_load_da", Clock="clock_min",
             CardId="card_id", ResetBtn="reset_btn",
             SolarOn="solar_on_%s", PrioBtn="prio_btn_%s", SolarSpare="solar_spare_da",
             SavedOk="saved_ok", OutageMin="outage_min", SavedLamp="saved_lamp_%s", SavedUser="saved_user_%s",
             SavedPrio="saved_prio_%s", SavedFault="saved_fault_%s", SavedNeedReset="saved_need_reset_%s",
             ServiceKey="service_key", TestBtn="test_btn_%s")


def source(name):
    if name in SHARED:
        return SHARED[name]
    if name in INPUT:
        return "in." + INPUT[name]
    base, k = name[:-1], name[-1]
    if base in INPUT:
        return "in." + INPUT[base] % k.lower()
    OUTPUT = dict(Lamp="lamp_%s", RelayOut="relay_%s", OfferOut="offer_%s_da", TestOn="test_on_%s")
    if base in OUTPUT:
        return "out." + OUTPUT[base] % k.lower()
    return "conns[%d].%s" % ("AB".index(k), CONN[base])


def tr(n, st="c"):
    t = lambda x: tr(x, st)
    if isinstance(n, ast.Expression):
        return t(n.body)
    if isinstance(n, ast.Name):
        if n.id in defs:
            assert st == "c", n.id
            return "d_%s()" % n.id
        assert n.id in sig, n.id
        return "%s.%s" % (st, n.id)
    if isinstance(n, ast.Constant):
        v = n.value
        return str(values[v]) if isinstance(v, str) else str(int(v))
    if isinstance(n, ast.BoolOp):
        return "(" + (" && " if isinstance(n.op, ast.And) else " || ").join(map(t, n.values)) + ")"
    if isinstance(n, ast.UnaryOp):
        return "(%s%s)" % ("!" if isinstance(n.op, ast.Not) else "-", t(n.operand))
    if isinstance(n, ast.IfExp):
        return "(%s ? %s : %s)" % (t(n.test), t(n.body), t(n.orelse))
    if isinstance(n, ast.BinOp):
        a, b = t(n.left), t(n.right)
        if isinstance(n.op, ast.FloorDiv):
            return "fdiv(%s, %s)" % (a, b)
        if isinstance(n.op, ast.Mod):
            return "(%s - %s * fdiv(%s, %s))" % (a, b, a, b)
        return "(%s %s %s)" % (a, {ast.Add: "+", ast.Sub: "-", ast.Mult: "*"}[type(n.op)], b)
    if isinstance(n, ast.Compare):
        parts, left = [], n.left
        for op, right in zip(n.ops, n.comparators):
            if isinstance(op, (ast.In, ast.NotIn)):
                e = "(" + " || ".join("%s == %s" % (t(left), t(x)) for x in right.elts) + ")"
                parts.append(e if isinstance(op, ast.In) else "!" + e)
            else:
                o = {ast.Eq: "==", ast.NotEq: "!=", ast.Lt: "<", ast.LtE: "<=", ast.Gt: ">", ast.GtE: ">="}[type(op)]
                parts.append("%s %s %s" % (t(left), o, t(right)))
            left = right
        return "(" + " && ".join(parts) + ")"
    if isinstance(n, ast.Call):
        f = n.func.id
        if f == "pre":
            assert st == "c"
            return tr(n.args[0], "p")
        a = [t(x) for x in n.args]
        return "(!%s || %s)" % tuple(a) if f == "implies" else "%s_(%s, %s)" % (f, a[0], a[1])
    raise ValueError(ast.dump(n))


def expr(s):
    return tr(ast.parse(" ".join(s.split()), mode="eval"))


def pairs(d):
    out = []
    for k, v in d.items():
        k = expr(k)
        if isinstance(v, str) and v not in values:
            raise ValueError(v)
        out.append("%s == %d" % (k, values[v] if isinstance(v, str) else int(v)))
    return " && ".join(out)


print('#include "controller.c"\n#include <stdio.h>\n#include <stdlib.h>\n#include <string.h>\n#include <sys/mman.h>\n#include <sys/wait.h>\n#include <unistd.h>')
print("typedef struct { long long %s; } st_t;\nstatic st_t c, p; static ctrl_in_t in; static ctrl_out_t out;" % ", ".join(sig))
print("static long long min_(long long a, long long b) { return a < b ? a : b; }")
print("static long long max_(long long a, long long b) { return a > b ? a : b; }")
print("static long long iff_(long long a, long long b) { return !a == !b; }")
print("static long long fdiv(long long a, long long b) { return a / b - (a % b != 0 && (a < 0) != (b < 0)); }")
for d in defs:
    print("static long long d_%s(void);" % d)
for d, v in defs.items():
    print("static long long d_%s(void) { return %s; }" % (d, expr(v["expr"])))
print("static void take(void) {\n" + "\n".join("  c.%s = %s;" % (n, source(n)) for n in sig) + "\n}")
rows = []
for r in spec["requirements"]:
    for i, k in enumerate(r.get("contracts") or [], 1):
        rows.append((r["id"] + "/C%d" % i, expr(k["when"]) if "when" in k else "1", expr(k["then"])))
for q in spec["properties"]:
    e = ast.parse(" ".join(q["expr"].split()), mode="eval").body
    if isinstance(e, ast.Call) and e.func.id == "implies":
        rows.append((q["id"], tr(e.args[0]), tr(e.args[1])))
    else:
        rows.append((q["id"], "1", tr(e)))
skipped = []
for k, v in situations.items():
    if v["expect"] == "allowed":
        skipped.append(k)
        continue
    rows.append((k, pairs(v["given"]), "0" if v["expect"] == "forbidden" else pairs(v["expect"])))
init = " && ".join("c.%s == %d" % (n, values["Off" if s["init"] is False and isinstance(s["t"], list) else s["init"]]
                                  if isinstance(s["t"], list) else int(s["init"]))
                   for n, s in sig.items() if s["owner"] != "input")
print("static const char *name[] = {%s};" % ", ".join('"%s"' % r[0] for r in rows))
print("enum { N = %d }; static long *hit, *bad;" % len(rows))
print("static void check(void) {")
for i, r in enumerate(rows):
    print("  if (%s) { hit[%d]++; if (!(%s)) bad[%d]++; }" % (r[1], i, r[2], i))
print("}\nstatic int init_ok(void) { return %s; }" % init)
print("static const int skipped = %d;" % len(skipped))
print(r"""
static int R(int n) { return rand() % n; }
static void drive(int slow)
{
    int32_t *car[2] = {&in.car_a, &in.car_b}, *st[2] = {&in.start_btn_a, &in.start_btn_b}, *sp[2] = {&in.stop_btn_a, &in.stop_btn_b};
    int32_t *cable[2] = {&in.cable_a_da, &in.cable_b_da}, *meas[2] = {&in.meas_a_da, &in.meas_b_da}, *leak[2] = {&in.leak_a, &in.leak_b};
    int32_t *temp[2] = {&in.temp_a_dc, &in.temp_b_dc}, *on[2] = {&in.sched_on_a, &in.sched_on_b};
    int32_t *ss[2] = {&in.sched_start_a_min, &in.sched_start_b_min}, *se[2] = {&in.sched_end_a_min, &in.sched_end_b_min};
    int32_t *sun[2] = {&in.solar_on_a, &in.solar_on_b}, *prio[2] = {&in.prio_btn_a, &in.prio_btn_b};
    static int scene;
    int32_t offer[2] = {out.offer_a_da, out.offer_b_da};
    static const int temps[] = {250, 700, 749, 750, 751, 780, 799, 800, 801, 850, 880, 899, 900, 901, 1000, -400, 1500};
    for (int k = 0; k < 2; k++) {
        if (R(*car[k] == 2 ? 300 * slow : 20 * slow) == 0) *car[k] = R(4) ? 2 : R(4);
        if (R(*st[k] ? 8 : 25 * slow) == 0) *st[k] = !*st[k];
        if (R(*sp[k] ? 8 : 100 * slow) == 0) *sp[k] = !*sp[k];
        if (R(500) == 0) *cable[k] = R(3) ? 160 : 60 + R(261);
        if (R(60 * slow) == 0) *meas[k] = R(6) ? R(50) : R(2) ? offer[k] + 9 + R(3) : R(401);
        if (*meas[k] > 400) *meas[k] = 400;
        if (R(*leak[k] ? 5 : 150 * slow) == 0) *leak[k] = !*leak[k];
        if (R(*temp[k] > 900 ? 5 : 60 * slow) == 0) *temp[k] = R(2) ? 250 : temps[R(17)];
        if (R(*prio[k] ? 6 : 80 * slow) == 0) *prio[k] = !*prio[k];
        if (R(500 * slow) == 0) *on[k] = R(2);
        if (R(400 * slow) == 0) *sun[k] = R(2);
        if (R(800 * slow) == 0) *ss[k] = R(1440);
        if (R(800 * slow) == 0) *se[k] = R(8) ? R(1440) : *ss[k];
    }
    if (R(100 * slow) == 0) in.start_btn_a = in.start_btn_b = R(2);
    if (R(400 * slow) == 0) in.prio_btn_a = in.prio_btn_b = R(2);
    if (R(300 * slow) == 0) { int k = R(2); *st[k] = *prio[k] = 1; }
    if (R(in.reset_btn ? 4 : 100 * slow) == 0) in.reset_btn = !in.reset_btn;
    /* 정비 모드와 시험 */
    if (R(in.service_key ? 600 * slow : 400 * slow) == 0) in.service_key = !in.service_key;
    if (R(in.test_btn_a ? 6 : 120 * slow) == 0) in.test_btn_a = !in.test_btn_a;
    if (R(in.test_btn_b ? 6 : 120 * slow) == 0) in.test_btn_b = !in.test_btn_b;
    if (R(600 * slow) == 0) in.test_btn_a = in.test_btn_b = R(2);
    if (R(in.card_id ? 6 : 25 * slow) == 0) {
        const int ids[] = {1, 1, 2, 2, 3, 50, 51, 99, out.user_a, out.user_b};
        in.card_id = in.card_id && R(5) ? 0 : ids[R(10)];
    }
    /* 두 차를 함께 꽂고 카드 하나를 대어 두 커넥터에 함께 건다 */
    if (R(400 * slow) == 0) scene = 5;
    if (scene > 0) {
        scene--;
        in.start_btn_a = in.start_btn_b = in.stop_btn_a = in.stop_btn_b = 0;
        in.car_a = in.car_b = scene >= 3 ? 0 : 2;
        in.card_id = scene == 1 ? 5 : 0;
        if (scene == 0) {
            int k = R(2);
            *on[k] = 1; *ss[k] = (in.clock_min + 1) % 1440; *se[k] = (in.clock_min + 300) % 1440;
        }
    }
    /* 두 차를 태양광 모드로 함께 걸고, 한동안 다른 입력은 건드리지 않은 채 해만 바꾼다. 절반은 태양광 대신 집의 여유를 바꾼다 */
    static int sunny, dark;
    if (sunny == 0 && R(20000) == 0) { sunny = 9000; dark = R(2); }
    if (sunny > 0) {
        int t = 9000 - sunny--;
        ctrl_in_t q = { .home_limit_da = 400, .cable_a_da = 160, .cable_b_da = 160, .temp_a_dc = 250, .temp_b_dc = 250,
                        .solar_on_a = 1, .solar_on_b = 1, .clock_min = in.clock_min, .solar_spare_da = in.solar_spare_da };
        if (t > 2) q.car_a = q.car_b = 2;
        if (t == 5) q.card_id = 1;
        if (t == 8) q.start_btn_a = 1;
        if (t == 11) q.card_id = 2;
        if (t == 14) q.start_btn_b = 1;
        if (t == 0) q.solar_spare_da = 150;
        if (t > 700 && R(700) == 0) q.solar_spare_da = R(2) ? 60 + R(60) : R(3) ? 120 + R(100) : R(60);
        if (dark) {
            q.solar_on_a = q.solar_on_b = 0;
            q.home_load_da = t > 700 ? in.home_load_da : 0;
            if (t > 700 && R(500) == 0) q.home_load_da = R(2) ? 341 + R(50) : 281 + R(60);
        }
        if (t < 3) { q.reset_btn = t == 1; q.service_key = 1; }
        in = q;
        return;
    }
    /* 해가 오래 나는 때와 구름이 자주 지나는 때를 섞는다 */
    if (R(in.solar_spare_da < 60 ? 60 * slow : 400 * slow) == 0) {
        const int near[] = {0, 58, 59, 60, 61, 118, 119, 120, 121, 320, 500};
        int k = R(4);
        in.solar_spare_da = k == 0 ? R(501) : k == 1 ? 60 + R(200) : k == 2 ? in.home_limit_da - in.home_load_da - 2 + R(4) : near[R(11)];
        if (in.home_load_da < 0 || in.home_load_da > 1000 || in.solar_spare_da < 0) in.solar_spare_da = 0;
        if (in.solar_spare_da > 500) in.solar_spare_da = 500;
    }
    if (R(2 * slow) == 0) in.clock_min = (in.clock_min + 1) % 1440;
    if (R(1000 * slow) == 0) in.clock_min = R(1440);
    if (R(400 * slow) == 0) in.home_limit_da = R(6) ? 200 + R(300) : R(1001);
    if (R(40 * slow) == 0) {
        int k = R(12);
        in.home_load_da = k == 0 ? -1 - R(9) : k == 1 ? (R(2) ? 1001 : R(2) ? INT32_MAX : INT32_MIN)
                        : k == 2 ? in.home_limit_da - 58 - R(4) : k == 3 ? in.home_limit_da - 118 - R(4) : k == 10 ? in.home_limit_da - 178 - R(4) : k == 11 ? in.home_limit_da - 120 - R(60) : R(200);
    }
}
/* 정전. 직전 출력이나 아무 기록을 saved_로 넣고 전원을 다시 켠다. 그 뒤 7000주기는 calm이면 입력을 드물게 바꾼다 */
static int calm;
static void outage(void)
{
    int k = R(3);
    in.saved_ok = R(12) != 0;
    in.outage_min = R(3) ? R(600) : R(10001);
    in.saved_lamp_a = out.lamp_a; in.saved_user_a = out.user_a; in.saved_prio_a = out.prio_a;
    in.saved_fault_a = out.fault_a; in.saved_need_reset_a = out.need_reset_a;
    in.saved_lamp_b = out.lamp_b; in.saved_user_b = out.user_b; in.saved_prio_b = out.prio_b;
    in.saved_fault_b = out.fault_b; in.saved_need_reset_b = out.need_reset_b;
    if (k) {
        in.saved_lamp_a = R(6) ? 2 + 2 * R(2) : R(5); in.saved_lamp_b = R(6) ? 2 + 2 * R(2) : R(5);
        in.saved_user_a = R(8) ? 1 : R(3); in.saved_user_b = R(8) ? 2 : R(3);
        in.saved_prio_a = R(4) == 0; in.saved_prio_b = R(4) == 0;
        in.saved_need_reset_a = R(8) == 0; in.saved_need_reset_b = R(8) == 0;
        in.saved_fault_a = in.saved_need_reset_a ? 1 + R(2) : 0; in.saved_fault_b = in.saved_need_reset_b ? 1 + R(2) : 0;
    }
    if (R(2)) {
        /* 예약 시간 안에 정전이 시작되게 맞춘다 */
        int begin = (in.clock_min - in.outage_min + 10080) % 1440;
        in.sched_on_a = R(4) != 0; in.sched_on_b = R(4) != 0;
        in.sched_start_a_min = (begin + 1440 - R(300)) % 1440; in.sched_end_a_min = (begin + 1 + R(500)) % 1440;
        in.sched_start_b_min = (begin + 1440 - R(300)) % 1440; in.sched_end_b_min = R(4) ? (begin + 1 + R(500)) % 1440 : in.sched_end_a_min;
    }
    calm = R(3) ? 7000 : 0;
    if (calm) {
        in.car_a = R(6) ? 2 : R(4); in.car_b = R(6) ? 2 : R(4);
        in.start_btn_a = in.start_btn_b = in.stop_btn_a = in.stop_btn_b = in.reset_btn = in.prio_btn_a = in.prio_btn_b = 0;
        in.leak_a = in.leak_b = in.meas_a_da = in.meas_b_da = 0; in.card_id = R(5) ? 0 : R(3);
        in.temp_a_dc = in.temp_b_dc = 250; in.home_limit_da = 400; in.home_load_da = R(3) ? 200 : 300;
        in.solar_on_a = R(6) == 0; in.solar_on_b = R(6) == 0;
    }
    ctrl_init(); memset(&out, 0, sizeof out); take();
}
static void drive_calm(void)
{
    calm--;
    if (R(3000) == 0) in.service_key = !in.service_key;
    if (in.test_btn_a ? R(6) == 0 : R(2500) == 0) in.test_btn_a = !in.test_btn_a;
    if (in.test_btn_b ? R(6) == 0 : R(2500) == 0) in.test_btn_b = !in.test_btn_b;
    if (R(600) == 0) in.clock_min = (in.clock_min + 1) % 1440;
    if (in.card_id ? R(6) == 0 : R(700) == 0) in.card_id = in.card_id ? 0 : 1 + R(2);
    if (in.start_btn_a ? R(6) == 0 : R(700) == 0) in.start_btn_a = !in.start_btn_a;
    if (in.start_btn_b ? R(6) == 0 : R(700) == 0) in.start_btn_b = !in.start_btn_b;
    if (R(6000) == 0) in.stop_btn_a = 1; else if (R(6) == 0) in.stop_btn_a = 0;
    if (R(6000) == 0) in.stop_btn_b = 1; else if (R(6) == 0) in.stop_btn_b = 0;
    if (R(8000) == 0) in.prio_btn_a = 1; else if (R(6) == 0) in.prio_btn_a = 0;
    if (R(8000) == 0) in.prio_btn_b = 1; else if (R(6) == 0) in.prio_btn_b = 0;
    if (R(4000) == 0) in.reset_btn = 1; else if (R(6) == 0) in.reset_btn = 0;
    if (R(in.car_a == 2 ? 6000 : 600) == 0) in.car_a = R(4) ? 2 : R(4);
    if (R(in.car_b == 2 ? 6000 : 600) == 0) in.car_b = R(4) ? 2 : R(4);
    if (R(4000) == 0) in.home_load_da = R(2) ? 200 : R(2) ? 300 : 341;
    if (R(3000) == 0) in.solar_spare_da = R(3) ? 160 : 0;
    if (R(20000) == 0) in.leak_a = 1; else if (R(100) == 0) in.leak_a = 0;
}
static int run(int s)
{
    static const int slow[] = {1, 5, 20, 60, 200, 1000};
    int fail = 0;
    in = (ctrl_in_t){ .home_limit_da = 500, .cable_a_da = 160, .cable_b_da = 160, .temp_a_dc = 250, .temp_b_dc = 250 };
    srand((unsigned)s + 1);
    for (long i = 0; i < 6000000; i++) {
        if (i % 1000000 == 0) {
            ctrl_init(); memset(&out, 0, sizeof out); take();
            if (!init_ok()) { fail++; printf("처음 값이 다름\n"); }
        }
        if (!calm && R(20000) == 0) {
            outage();
            if (!init_ok()) { fail++; printf("처음 값이 다름\n"); }
        }
        /* 24시간은 너무 길어 가끔 카드를 댄 지 오래된 것으로 건너뛴다 */
        if (R(2000 * slow[s]) == 0 && power.up_count > 0) { conns[0].card_day = conns[1].card_day = 864000 - R(200); conns[0].card_min = conns[1].card_min = R(3) ? 1439 - R(5) : 0; take(); }
        p = c; if (calm) drive_calm(); else drive(slow[s]); ctrl_step(&in, &out); take(); check();
        if (out.lock_a != c.LockA || out.lock_b != c.LockB || out.user_a != c.UserA || out.user_b != c.UserB
            || out.fault_a != c.FaultA || out.fault_b != c.FaultB || out.need_reset_a != c.NeedResetA
            || out.need_reset_b != c.NeedResetB || out.card_msg != c.CardMsg || out.prio_a != c.PrioA || out.prio_b != c.PrioB) fail++;
    }
    fflush(stdout);
    return fail != 0;
}
int main(void)
{
    enum { PARTS = 6 };   /* 동시에 돌리고 결과를 모은다 */
    long *all = mmap(NULL, sizeof(long) * 2 * N * PARTS, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    int fail = 0, zero = 0, status;
    if (all == MAP_FAILED) return 2;
    for (int s = 0; s < PARTS; s++) {
        hit = all + 2 * N * s; bad = hit + N;
        pid_t pid = fork();
        if (pid < 0) return 2;
        if (pid == 0) _exit(run(s));
    }
    while (wait(&status) > 0) fail += status != 0;
    hit = all; bad = all + N;
    for (int s = 1; s < PARTS; s++) for (int i = 0; i < 2 * N; i++) all[i] += all[2 * N * s + i];
    for (int i = 0; i < N; i++) {
        if (bad[i]) { fail++; printf("어긋남 %s: %ld / %ld\n", name[i], bad[i], hit[i]); }
        if (!hit[i]) { zero++; if (name[i][4] != 'S') printf("한 번도 안 걸림 %s\n", name[i]); }
    }
    printf("식 %d개, 한 번도 안 걸린 것 %d개, 뺀 상황 %d개, 실패 %d\n", N, zero, skipped, fail);
    return fail != 0;
}""")

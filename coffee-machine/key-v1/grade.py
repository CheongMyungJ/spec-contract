"""Compiles a controller and runs the hidden tests against a simulated machine.
usage: grade.py KEYDIR SOURCE.c STAGE [--define] [--only T3-1,T3-2] [--serial]"""
import ctypes, importlib.util, json, multiprocessing as mp, subprocess, sys, tempfile
from pathlib import Path


def load(key):
    r = lambda f: json.loads((Path(key) / f).read_text(encoding="utf-8"))
    return r("interface.json"), r("intent.json"), r("tests.json"), r("requests.json")


def header(fields, stage):
    def struct(d, name, what):
        rows = [f"    int32_t {f['name']};  /* {f['comment']} */" for f in fields if f["dir"] == d and f["stage"] <= stage]
        return f"/* {what} */\ntypedef struct {{\n" + "\n".join(rows) + f"\n}} {name};\n"
    return ("#ifndef CONTROLLER_H\n#define CONTROLLER_H\n#include <stdint.h>\n\n" + struct("in", "ctrl_in_t", "입력") + "\n" + struct("out", "ctrl_out_t", "출력")
            + "\n/* 전원이 들어올 때 한 번 불린다. */\nvoid ctrl_init(void);\n\n/* 100ms마다 한 번 불린다. in은 이번 주기의 입력, out에 이번 주기의 출력을 쓴다. */\n"
            "void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out);\n\n#endif\n")


def alive(intents, stage):
    return {i["id"]: i for i in intents if i["stage"] <= stage and (i.get("until") is None or i["until"] >= stage)}


def used(tests, ok, stage):
    return [t for t in tests if t["stage"] <= stage and (t.get("until") is None or t["until"] >= stage) and all(i in ok for i in t["intents"])]


def _run(key, so, fields, stage, test):
    T = {d: type(d, (ctypes.Structure,), {"_fields_": [(f["name"], ctypes.c_int32) for f in fields if f["dir"] == d and f["stage"] <= stage]}) for d in ("in", "out")}
    lib = ctypes.CDLL(so)
    x, y = T["in"](), T["out"]()
    spec = importlib.util.spec_from_file_location("plant", Path(key) / "plant.py")
    mod = importlib.util.module_from_spec(spec); spec.loader.exec_module(mod)
    for f in fields:
        if f["dir"] == "in" and f["stage"] <= stage:
            setattr(x, f["name"], int(f.get("default") or 0))
    plant, hold, tick = mod.Plant(x), {}, 0
    lib.ctrl_init()
    px, py, step = ctypes.byref(x), ctypes.byref(y), lib.ctrl_step
    has = lambda c: all(getattr(y, k) == v for k, v in c.items())
    show = lambda c: ", ".join(f"{k}={getattr(y, k)}" for k in c)
    want = lambda c: ", ".join(f"{k}={v}" for k, v in c.items())

    def play(steps, path):
        nonlocal tick
        for n, s in enumerate(steps, 1):
            at = f"{path}{n}"
            if "repeat" in s:
                for _ in range(s["repeat"]):
                    if bad := play(s["steps"], at + "."):
                        return bad
                continue
            for k in s.get("release") or []:
                hold.pop(k, None)
            hold.update({k: int(v) for k, v in (s.get("hold") or {}).items()})
            for k, v in (s.get("set") or {}).items():
                setattr(x, k, int(v)); plant.set(k, int(v))
            until, never, always, count = s.get("until"), s.get("never") or [], s.get("always"), s.get("ticks") or []
            seen, start, done = [0] * len(count), tick, until is None
            for _ in range(int(s.get("max", 6000) if until else s.get("run", 1))):
                for k, v in hold.items():
                    setattr(x, k, v)
                step(px, py); tick += 1
                plant.step(x, y)
                for c in never:
                    if has(c):
                        return {"step": at, "msg": f"전원이 들어온 지 {tick / 10:.1f}초에 {want(c)}가 되었다 (이 구간에서 있으면 안 됨)"}
                if always and not has(always):
                    return {"step": at, "msg": f"전원이 들어온 지 {tick / 10:.1f}초에 {show(always)} (이 구간 내내 {want(always)}이어야 함)"}
                for i, c in enumerate(count):
                    seen[i] += has(c["when"])
                if until and has(until):
                    done = True
                    break
            if not done:
                return {"step": at, "msg": f"{(tick - start) / 10:.0f}초를 기다려도 {want(until)}가 되지 않고 {show(until)}"}
            if not has(s.get("expect") or {}):
                bad = {k: v for k, v in s["expect"].items() if getattr(y, k) != v}
                return {"step": at, "msg": f"전원이 들어온 지 {tick / 10:.1f}초에 {show(bad)} (기대: {want(bad)})"}
            for c, n_ in zip(count, seen):
                if not c.get("min", 0) <= n_ <= c.get("max", 10 ** 9):
                    return {"step": at, "msg": f"{want(c['when'])}인 시간이 {n_ / 10:.1f}초 (기대: {c.get('min', 0) / 10:.1f}~{c['max'] / 10:.1f}초)" if "max" in c else f"{want(c['when'])}인 시간이 {n_ / 10:.1f}초 (기대: {c['min'] / 10:.1f}초 이상)"}
        return None
    return play(test["steps"], "")


def _child(args, q):
    q.put(_run(*args) or {})


def grade(key, source, stage, defines=(), only=None, jobs=4):
    """{"build": error or "", "ran": [ids], "failed": {id: mismatch}}"""
    fields, intents, tests, _ = load(key)
    todo = [t for t in used(tests, alive(intents, stage), stage) if not only or t["id"] in only]
    ran = [t["id"] for t in todo]
    with tempfile.TemporaryDirectory() as d:
        (Path(d) / "controller.h").write_text(header(fields, stage), encoding="utf-8")
        so = f"{d}/c.so"
        r = subprocess.run(["gcc", "-std=c11", "-O1", "-shared", "-fPIC", f"-I{d}", *defines, "-o", so, "-x", "c", "-", "-lm"], input=Path(source).read_bytes(), capture_output=True)
        if r.returncode:
            return {"build": r.stderr.decode()[:2000], "ran": ran, "failed": {i: {"step": "0", "msg": "컴파일되지 않는다"} for i in ran}}
        failed, ctx = {}, mp.get_context("fork")
        for i in range(0, len(todo), jobs):                 # a process each, started and joined by this thread only
            group = []
            for t in todo[i:i + jobs]:
                q = ctx.SimpleQueue()
                p = ctx.Process(target=_child, args=((key, so, fields, stage, t), q)); p.start()
                group.append((t["id"], p, q))
            for name, p, q in group:
                p.join(120)
                if p.is_alive():
                    p.kill(); p.join(); bad = {"step": "0", "msg": "제어기가 돌아오지 않는다"}
                else:
                    bad = q.get() if p.exitcode == 0 else {"step": "0", "msg": f"제어기가 죽었다 ({p.exitcode})"}
                if bad:
                    failed[name] = bad
    return {"build": "", "ran": ran, "failed": failed}


if __name__ == "__main__":
    a = sys.argv
    out = grade(a[1], a[2], int(a[3]), [f"-DCTRL_STAGE={a[3]}"] if "--define" in a else [], set(a[a.index("--only") + 1].split(",")) if "--only" in a else None, 1 if "--serial" in a else 4)
    print(json.dumps({"build": out["build"], "ran": len(out["ran"]), "failed": out["failed"]}, ensure_ascii=False, indent=1))

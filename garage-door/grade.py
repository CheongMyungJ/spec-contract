"""Compiles a controller and runs the hidden tests. usage: grade.py KEYDIR SOURCE.c STAGE [--define]"""
import ctypes, json, multiprocessing as mp, os, subprocess, sys, tempfile
from pathlib import Path


def load(key):
    r = lambda f: json.loads((Path(key) / f).read_text(encoding="utf-8"))
    return r("interface.json"), r("intent.json"), r("tests.json"), r("requests.json")


def header(fields, stage):
    def struct(d, name, what):
        rows = [f"    int32_t {f['name']};  /* {f['comment']} */" for f in fields if f["dir"] == d and f["stage"] <= stage]
        return f"/* {what} */\ntypedef struct {{\n" + "\n".join(rows) + f"\n}} {name};\n"
    return ("#ifndef CONTROLLER_H\n#define CONTROLLER_H\n#include <stdint.h>\n\n" + struct("in", "ctrl_in_t", "입력") + "\n" + struct("out", "ctrl_out_t", "출력")
            + "\n/* 전원이 켜질 때 한 번 불린다. */\nvoid ctrl_init(void);\n\n/* 100ms마다 한 번 불린다. in은 이번 주기의 입력, out에 이번 주기의 출력을 쓴다. */\n"
            "void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out);\n\n#endif\n")


def alive(intents, stage):
    return {i["id"]: i for i in intents if i["stage"] <= stage and (i.get("until") is None or i["until"] >= stage)}


def _one(so, fields, stage, test, q):
    T = {d: type(d, (ctypes.Structure,), {"_fields_": [(f["name"], ctypes.c_int32) for f in fields if f["dir"] == d and f["stage"] <= stage]}) for d in ("in", "out")}
    lib = ctypes.CDLL(so)
    x, y = T["in"](), T["out"]()
    for f in fields:
        if f["dir"] == "in" and f["stage"] <= stage:
            setattr(x, f["name"], int(f.get("default") or 0))
    lib.ctrl_init()
    bad = []
    for i, s in enumerate(test["steps"], 1):
        for k, v in (s.get("in") or {}).items():
            setattr(x, k, int(v))
        for _ in range(int(s.get("n", 1))):
            lib.ctrl_step(ctypes.byref(x), ctypes.byref(y))
        for k, v in (s.get("expect") or {}).items():
            if getattr(y, k) != v:
                bad.append({"step": i, "field": k, "want": v, "got": getattr(y, k)})
        if bad:
            break
    q.put(bad)


def grade(key, source, stage, defines=()):
    """{"build": error or "", "ran": [ids], "failed": {id: [mismatch]}}"""
    fields, intents, tests, _ = load(key)
    ok = alive(intents, stage)
    todo = [t for t in tests if t["stage"] <= stage and all(i in ok for i in t["intents"])]
    with tempfile.TemporaryDirectory() as d:
        (Path(d) / "controller.h").write_text(header(fields, stage), encoding="utf-8")
        so = f"{d}/c.so"
        r = subprocess.run(["gcc", "-std=c11", "-O1", "-shared", "-fPIC", f"-I{d}", *defines, "-o", so, "-x", "c", "-", "-lm"],
                           input=Path(source).read_bytes(), capture_output=True)
        if r.returncode:
            return {"build": r.stderr.decode()[:2000], "ran": [t["id"] for t in todo], "failed": {t["id"]: [{"step": 0, "field": "build", "want": 0, "got": 1}] for t in todo}}
        failed = {}
        for t in todo:                                      # a process each: a crash or an endless loop fails one test only
            q = mp.Queue()
            p = mp.Process(target=_one, args=(so, fields, stage, t, q))
            p.start(); p.join(20)
            if p.is_alive():
                p.kill(); bad = [{"step": 0, "field": "hang", "want": 0, "got": 1}]
            else:
                bad = q.get() if p.exitcode == 0 else [{"step": 0, "field": "crash", "want": 0, "got": p.exitcode}]
            if bad:
                failed[t["id"]] = bad
    return {"build": "", "ran": [t["id"] for t in todo], "failed": failed}


if __name__ == "__main__":
    k, src, st = sys.argv[1], sys.argv[2], int(sys.argv[3])
    print(json.dumps(grade(k, src, st, [f"-DCTRL_STAGE={st}"] if "--define" in sys.argv else []), ensure_ascii=False, indent=1))

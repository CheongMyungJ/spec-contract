#!/usr/bin/env python3
"""단계 1~6마다 reference.c를 컴파일하고 그 단계에 유효한 시험을 모두 돌린다."""
import ctypes
import json
import subprocess
import sys
import tempfile
from collections import Counter
from pathlib import Path

HERE = Path(__file__).resolve().parent
STAGES = range(1, 7)


def load(name):
    return json.loads((HERE / name).read_text(encoding="utf-8"))


def fields_for(interface, stage, direction):
    return [f for f in interface if f["dir"] == direction and f["stage"] <= stage]


def make_header(interface, stage):
    lines = ["#ifndef CONTROLLER_H", "#define CONTROLLER_H", "", "#include <stdint.h>", ""]
    for direction, type_name in (("in", "ctrl_in_t"), ("out", "ctrl_out_t")):
        lines.append("typedef struct {")
        for f in fields_for(interface, stage, direction):
            lines.append(f"    int32_t {f['name']}; /* {f['comment']} */")
        lines += [f"}} {type_name};", ""]
    lines += ["void ctrl_init(void);",
              "void ctrl_step(const ctrl_in_t *in, ctrl_out_t *out);", "", "#endif", ""]
    return "\n".join(lines)


def build(interface, stage, workdir):
    d = Path(workdir) / f"stage{stage}"
    d.mkdir()
    (d / "controller.h").write_text(make_header(interface, stage), encoding="utf-8")
    lib = d / f"ctrl{stage}.so"
    subprocess.run(["gcc", "-std=c99", "-Wall", "-Wextra", "-Werror", "-O1", "-shared", "-fPIC",
                    f"-DCTRL_STAGE={stage}", f"-I{d}", str(HERE / "reference.c"), "-o", str(lib)],
                   check=True)

    def struct(name, direction):
        fs = [(f["name"], ctypes.c_int32) for f in fields_for(interface, stage, direction)]
        return type(name, (ctypes.Structure,), {"_fields_": fs})

    return ctypes.CDLL(str(lib)), struct("In", "in"), struct("Out", "out")


def run_test(test, lib, In, Out, defaults):
    """실패 내용 목록을 돌려준다. 비어 있으면 통과."""
    inp, out = In(**defaults), Out()
    lib.ctrl_init()
    errors, tick = [], 0
    for i, step in enumerate(test["steps"], 1):
        for name, value in step.get("in", {}).items():
            setattr(inp, name, value)
        for _ in range(step["n"]):
            lib.ctrl_step(ctypes.byref(inp), ctypes.byref(out))
        tick += step["n"]
        for name, want in step.get("expect", {}).items():
            got = getattr(out, name)
            if got != want:
                errors.append(f"step {i} (틱 {tick}): {name} 기대 {want}, 실제 {got}")
    return errors


def check_data(interface, requests, intents, tests):
    """파일끼리 서로 맞는지 확인한다."""
    errs = []
    by_id = {i["id"]: i for i in intents}
    fields = {f["name"]: f for f in interface}
    if [r["stage"] for r in requests] != list(STAGES):
        errs.append("requests.json: 단계가 1~6이 아님")
    if len(by_id) != len(intents) or len({t["id"] for t in tests}) != len(tests):
        errs.append("중복된 id가 있음")
    for stage in STAGES:
        ni = sum(i["stage"] == stage for i in intents)
        nt = sum(t["stage"] == stage for t in tests)
        if not 5 <= ni <= 9:
            errs.append(f"단계 {stage}: 의도 {ni}개")
        # 6단계는 5분 기준으로 다시 확인하는 시험이 더 있어 상한을 두지 않는다.
        if nt < 8 or (stage < 6 and nt > 12):
            errs.append(f"단계 {stage}: 시험 {nt}개")
    for i in intents:
        if i["kind"] not in ("stated", "implied", "unstated"):
            errs.append(f"{i['id']}: 잘못된 kind")
        if not any(i["id"] in t["intents"] for t in tests):
            errs.append(f"{i['id']}: 시험이 없음")
    for t in tests:
        if not 1 <= len(t["intents"]) <= 2:
            errs.append(f"{t['id']}: 의도 수가 1~2개가 아님")
        for iid in t["intents"]:
            if iid not in by_id:
                errs.append(f"{t['id']}: 없는 의도 {iid}")
            elif by_id[iid]["stage"] > t["stage"] or not is_valid([iid], by_id, t["stage"]):
                errs.append(f"{t['id']}: 그 단계에 유효하지 않은 의도 {iid}")
        for step in t["steps"]:
            for key, direction in (("in", "in"), ("expect", "out")):
                for name in step.get(key, {}):
                    f = fields.get(name)
                    if not f or f["dir"] != direction or f["stage"] > t["stage"]:
                        errs.append(f"{t['id']}: 쓸 수 없는 필드 {name}")
    if errs:
        return errs
    # 단계마다 유효한 의도가 모두 그 단계에서 실제로 쓰이는 시험으로 확인되는지 본다.
    for stage in STAGES:
        covered = {iid for t in active_tests(tests, by_id, stage) for iid in t["intents"]}
        for i in intents:
            if (i["stage"] <= stage and is_valid([i["id"]], by_id, stage)
                    and i["id"] not in covered):
                errs.append(f"단계 {stage}: 유효한 의도 {i['id']}를 확인하는 시험이 없음")
    return errs


def active_tests(tests, by_id, stage):
    return [t for t in tests if t["stage"] <= stage and is_valid(t["intents"], by_id, stage)]


def is_valid(intent_ids, by_id, stage):
    return all(by_id[i]["until"] is None or by_id[i]["until"] >= stage for i in intent_ids)


def main():
    interface, requests = load("interface.json"), load("requests.json")
    intents, tests = load("intent.json"), load("tests.json")
    by_id = {i["id"]: i for i in intents}

    errs = check_data(interface, requests, intents, tests)
    for e in errs:
        print("자료 오류:", e)
    if errs:
        return 1

    failed = 0
    with tempfile.TemporaryDirectory() as workdir:
        for stage in STAGES:
            lib, In, Out = build(interface, stage, workdir)
            defaults = {f["name"]: f["default"] for f in fields_for(interface, stage, "in")}
            active = active_tests(tests, by_id, stage)
            bad = 0
            for t in active:
                errors = run_test(t, lib, In, Out, defaults)
                if errors:
                    bad += 1
                    print(f"  실패 {t['id']} {t['title']}")
                    for e in errors:
                        print("     ", e)
            failed += bad
            print(f"단계 {stage}: {len(active) - bad}/{len(active)} 통과")
    print("의도 수:", dict(Counter(i["kind"] for i in intents)))
    print("결과:", "실패 있음" if failed else "모두 통과")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())

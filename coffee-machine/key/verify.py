"""intent.json, tests.json, reference.c가 서로 맞는지 검사한다.
usage: python3 verify.py"""
import json, sys
from collections import Counter
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

sys.dont_write_bytecode = True
KEY = Path(__file__).resolve().parent
sys.path.insert(0, str(KEY))
import grade

J = lambda f: json.loads((KEY / f).read_text(encoding="utf-8"))
bad = []


def check(ok, msg):
    if not ok:
        bad.append(msg)


def fields_used(steps):
    """(입력 필드, 출력 필드)"""
    i, o = set(), set()
    for s in steps:
        if "repeat" in s:
            a, b = fields_used(s["steps"])
            i |= a; o |= b
            continue
        i |= set(s.get("release") or []) | set(s.get("hold") or {}) | set(s.get("set") or {})
        for k in ("until", "expect", "always"):
            o |= set(s.get(k) or {})
        for c in s.get("never") or []:
            o |= set(c)
        for c in s.get("ticks") or []:
            o |= set(c["when"])
    return i, o


def run(s):
    # 채점기는 스레드에서 함께 돌리면 안 되므로 단계마다 프로세스를 나눈다
    return grade.grade(KEY, KEY / "reference.c", s, [f"-DCTRL_STAGE={s}"], None, 1)


def main():
    fields, intents, tests = J("interface.json"), J("intent.json"), J("tests.json")
    picks, decisions = J("picks.json"), {d["id"]: d for d in J("decisions.json")}
    ids = {i["id"]: i for i in intents}
    stage_of = {(f["dir"], f["name"]): f["stage"] for f in fields}

    check(len(ids) == len(intents), "의도 번호가 겹친다")
    check(len({t["id"] for t in tests}) == len(tests), "시험 번호가 겹친다")
    for i in intents:
        check(i["kind"] in ("stated", "implied", "unstated"), f"{i['id']}: kind가 틀리다")
        check(i["until"] is None or i["until"] >= i["stage"], f"{i['id']}: until이 틀리다")
        check(all(t < i["stage"] for t in i["touches"]), f"{i['id']}: touches가 앞 단계가 아니다")
        check(i["from"] is None or (i["from"] in picks and i["kind"] == "unstated" and decisions[i["from"]]["stage"] == i["stage"]), f"{i['id']}: from이 틀리다")
    missing = set(picks) - {i["from"] for i in intents}
    check(not missing, f"의도에 없는 결정: {sorted(missing)}")

    for t in tests:
        i, o = fields_used(t["steps"])
        for d, names in (("in", i), ("out", o)):
            for n in names:
                check(stage_of.get((d, n), 99) <= t["stage"], f"{t['id']}: {n}은 {t['stage']}단계 {d} 필드가 아니다")
        for n in t["intents"]:
            check(n in ids and ids[n]["stage"] <= t["stage"], f"{t['id']}: 의도 {n}이 틀리다")
        check(ids[t["intents"][0]]["stage"] == t["stage"], f"{t['id']}: 첫 의도의 단계가 다르다")

    for s in range(1, 11):
        ni, nt = sum(i["stage"] == s for i in intents), sum(t["stage"] == s for t in tests)
        check(9 <= ni <= 14, f"{s}단계 의도 {ni}개")
        check(12 <= nt <= 18, f"{s}단계 시험 {nt}개")
        ok = grade.alive(intents, s)
        first = {t["intents"][0] for t in grade.used(tests, ok, s)}
        check(not set(ok) - first, f"{s}단계에서 첫 번째 의도로 확인되지 않는 의도: {sorted(set(ok) - first)}")

    with ProcessPoolExecutor(4) as pool:
        results = list(pool.map(run, range(1, 11)))
    for s, r in enumerate(results, 1):
        check(not r["build"], f"{s}단계 컴파일 실패: {r['build'][:300]}")
        for t, m in r["failed"].items():
            check(False, f"{s}단계 {t} 실패: {m}")
        print(f"{s:2}단계: 의도 {sum(i['stage'] == s for i in intents)}, 시험 {sum(t['stage'] == s for t in tests)}, 채점 {len(r['ran']) - len(r['failed'])}/{len(r['ran'])}")
    print("의도", len(intents), dict(Counter(i["kind"] for i in intents)), "시험", len(tests))
    print("\n".join(bad) if bad else "모든 검사 통과")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())

"""intent.json, tests.json, reference.c를 검사한다. 사용법: python3 verify.py"""
import json, re, sys
import grade as G

fields, intents, tests, requests = G.load(".")
decisions = json.load(open("decisions.json", encoding="utf-8"))
picks = json.load(open("picks.json", encoding="utf-8"))
free = json.load(open("free.json", encoding="utf-8"))
bad = []
I = {i["id"]: i for i in intents}
F = {f["name"]: f for f in fields}


def check(ok, msg):
    if not ok:
        bad.append(msg)


check(len(I) == len(intents), "의도 번호가 겹친다")
check(len({t["id"] for t in tests}) == len(tests), "시험 번호가 겹친다")
for i in intents:
    check(i["kind"] in ("stated", "implied", "unstated") and i["harm"] in ("safety", "normal", "minor"), f"{i['id']}: kind/harm")
    check(all(t < i["stage"] for t in i["touches"]), f"{i['id']}: touches")
    check(i["until"] is None or i["stage"] <= i["until"] < 10, f"{i['id']}: until")
    check(i["from"] is None or i["from"] in picks, f"{i['id']}: 뽑히지 않은 결정 {i['from']}")
    check(not re.search(r"D\d+-\d+", i["text"]), f"{i['id']}: 문장에 결정 번호")

# 뽑힌 결정이 모두 의도에 있고, 아무래도 좋은 결정은 없다
have = {i["from"] for i in intents}
for p in picks:
    check(p in have, f"{p}: 의도가 없다")
check(not have & set(free), "free 결정이 의도에 있다")

# 시험이 쓰는 필드, 값, 길이
def walk(steps):
    """(필드 이름, 방향) 목록과 최대 틱 수"""
    use, ticks = set(), 0
    for s in steps:
        if "repeat" in s:
            u, n = walk(s["steps"])
            use |= u; ticks += n * s["repeat"]
            continue
        extra = set(s) - {"release", "hold", "set", "run", "until", "max", "expect", "always", "never", "ticks"}
        check(not extra, f"모르는 항목 {extra}")
        use |= {(k, "in") for k in [*(s.get("set") or {}), *(s.get("hold") or {}), *(s.get("release") or [])]}
        outs = [s.get("until") or {}, s.get("expect") or {}, s.get("always") or {}, *(s.get("never") or []), *[c["when"] for c in s.get("ticks") or []]]
        use |= {(k, "out") for d in outs for k in d}
        ticks += s.get("max", 6000) if s.get("until") else s.get("run", 1)
    return use, ticks

for t in tests:
    use, n = walk(t["steps"])
    check(n <= 30000, f"{t['id']}: {n}틱")
    check(all(i in I and I[i]["stage"] <= t["stage"] for i in t["intents"]), f"{t['id']}: 의도의 단계")
    for name, d in use:
        check(name in F and F[name]["dir"] == d and F[name]["stage"] <= t["stage"], f"{t['id']}: 필드 {name}")
    check(t["report"].strip() and not re.search(r"\b[TID]\d+-\d+", t["report"]), f"{t['id']}: report")

# 단계마다 유효한 의도가 모두 첫 번째 의도로 확인되고, 채점이 통과한다
dead = {t["id"] for t in tests}
for st in range(1, 11):
    ok = G.alive(intents, st)
    use = G.used(tests, ok, st)
    dead -= {t["id"] for t in use}
    miss = set(ok) - {t["intents"][0] for t in use}
    check(not miss, f"{st}단계: 시험이 없는 의도 {sorted(miss)}")
    r = G.grade(".", "reference.c", st, [f"-DCTRL_STAGE={st}"])
    check(not r["build"], f"{st}단계: 컴파일 {r['build']}")
    check(not r["failed"], f"{st}단계: 실패 {json.dumps(r['failed'], ensure_ascii=False)}")
    print(f"{st}단계: 유효한 의도 {len(ok)}, 쓰인 시험 {len(use)}, 실패 {len(r['failed'])}")
check(not dead, f"한 번도 쓰이지 않는 시험 {sorted(dead)}")
print("문제 없음" if not bad else "\n".join(["문제:", *bad]))
sys.exit(bool(bad))

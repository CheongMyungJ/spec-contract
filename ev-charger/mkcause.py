"""Material for grouping the deviations of the first implementations by cause, teams unnamed and comments removed.
usage: mkcause.py OUTDIR ARM...   (prints how many items, no numbers per team)"""
import difflib, json, random, shutil, subprocess, sys
from pathlib import Path
H = Path(__file__).parent; K = Path((H / ".key").read_text().strip()); out = Path(sys.argv[1]); arms = sys.argv[2:]
shutil.rmtree(out, ignore_errors=True); out.mkdir()
intents = {i["id"]: i for i in json.loads((K / "intent.json").read_text())}; tests = {t["id"]: t for t in json.loads((K / "tests.json").read_text())}
names = dict(zip(random.sample(arms, len(arms)), "가나다라마바사아자차")); items = []


def code(p):                                    # without comments, one layout for all
    s = subprocess.run(["gcc", "-fpreprocessed", "-dD", "-E", "-P", "-x", "c", str(p)], capture_output=True, text=True, check=True).stdout
    return [l for l in s.splitlines() if l.strip()]


for a in arms:
    for g in map(json.loads, (H / "runs" / a / "log.jsonl").read_text().splitlines()):
        if not g["label"].endswith("-grade-0") or not g["failed"]:
            continue
        k = g["stage"]; snaps = sorted((H / "runs" / a / "snap").glob(f"{k}-*-graded"), key=lambda p: int(p.name.split("-")[1]))
        first, last = code(snaps[0] / "controller.c"), code(snaps[-1] / "controller.c"); n = f"{names[a]}-{k}"
        (out / f"{n}-first.c").write_text("\n".join(first) + "\n"); (out / f"{n}-fix.diff").write_text("\n".join(difflib.unified_diff(first, last, "first", "fixed", lineterm="", n=2)) + "\n")
        by = {}
        for t, bad in g["failed"].items():
            i = tests[t]["intents"][0] if t in tests else "none"
            by.setdefault(i, {"id": i, "의도": intents[i]["text"] if i in intents else "컴파일되지 않는다", "떨어진 시험": []})["떨어진 시험"].append({"신고": tests[t]["report"] if t in tests else "", "실제": bad["msg"]})
        items.append({"team": names[a], "request": k, "code": f"{n}-first.c", "fix": f"{n}-fix.diff", "deviations": list(by.values())})
random.shuffle(items)
(out / "items.json").write_text(json.dumps(items, ensure_ascii=False, indent=1)); (out / "names.json").write_text(json.dumps(names, ensure_ascii=False))
print("items", len(items))

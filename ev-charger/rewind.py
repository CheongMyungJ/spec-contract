"""Puts a run back to where it stood after request K. The whole run was copied to runs-other-model/ before. usage: rewind.py ARM K
Prints counts only, no names of snapshots and no grading."""
import json, os, re, shutil, subprocess, sys
from pathlib import Path
H = Path(__file__).resolve().parent; A, K = sys.argv[1], int(sys.argv[2]); R = H / "runs" / A; WS = Path((R / "ws").read_text())
assert (H / "runs-other-model" / A / "log.jsonl").read_bytes() == (R / "log.jsonl").read_bytes(), "copy first"
rows = [json.loads(l) for l in (R / "log.jsonl").read_text().splitlines()]
keep = [d for d in rows if d["stage"] <= K]; assert keep[-1]["label"] == f"{K}-end" and rows[:len(keep)] == keep
T = keep[-1]["at"]
late = lambda n: (m := re.match(r"(\d+)-", n)) and int(m[1]) > K
# the folder: the last state of request K
snap = max((p for p in (R / "snap").iterdir() if re.fullmatch(rf"{K}-\d+-graded", p.name)), key=lambda p: int(p.name.split("-")[1]))
for p in WS.iterdir():
    shutil.rmtree(p) if p.is_dir() and not p.is_symlink() else p.unlink()
shutil.copytree(snap, WS, dirs_exist_ok=True, symlinks=True)
n = {}
for d in ("snap", "raw"):
    gone = [p for p in (R / d).iterdir() if late(p.name)]; n[d] = len(gone)
    for p in gone: shutil.rmtree(p) if p.is_dir() else p.unlink()
shutil.rmtree(R / "before", ignore_errors=True)
# session records: only those of requests up to K
ids = {d["session"] for d in keep if d.get("session")}; n["sessions kept"] = n["sessions gone"] = 0
for q in (R / "projects").glob("*/*"):
    if q.name.split(".")[0] in ids: n["sessions kept"] += 1; continue
    n["sessions gone"] += 1; shutil.rmtree(q) if q.is_dir() else q.unlink()
# the sessions' /tmp: nothing made or changed later
n["tmp made later"] = n["tmp changed later"] = n["tmp kept"] = 0
paths = subprocess.run(["find", str(R / "tmp"), "-depth", "-mindepth", "1", "-print0"], capture_output=True, check=True).stdout
for l in subprocess.run(["xargs", "-0", "-r", "stat", "--printf", r"%F\t%W\t%Y\t%n\0"], input=paths, capture_output=True, check=True).stdout.decode().split("\0")[:-1]:
    kind, born, changed, p = l.split("\t", 3); born = float(born); assert born > 0, p
    kind = "d" if kind == "directory" else "f"
    if kind == "d":
        if born > T and not os.listdir(p): os.rmdir(p)
    elif born > T or float(changed) > T:
        n["tmp made later" if born > T else "tmp changed later"] += 1; os.unlink(p)
    else: n["tmp kept"] += 1
(R / "log.jsonl").write_text("".join(json.dumps(d, ensure_ascii=False) + "\n" for d in keep))
t = (H / f"run-{A}.txt").read_text().splitlines(); i = next(i for i, l in enumerate(t) if l.startswith(f"{A} {K}-end"))
(H / f"run-{A}.txt").write_text("\n".join(t[:i + 1]) + "\n")
print(A, "back after request", K, n, "log rows", len(rows), "->", len(keep))

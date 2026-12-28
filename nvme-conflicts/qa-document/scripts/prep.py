"""Collects the inputs for the pilot chapters. -> items/chapters.json, standard.txt"""
import json, re, shutil, sys
from pathlib import Path
import yaml
S = Path(__file__).parent.parent; H = S / "exp5"; N = S / "save/mainwt/projects/nvme-1.4c"
st = {x["id"]: x for x in (lambda d: d.values() if isinstance(d, dict) else d)(json.loads((S / "fresh/private/statements.json").read_text()))}
own = json.loads((S / "exp4/product/final.json").read_text()); (H / "items").mkdir(exist_ok=True); out = []
dec = [d for f in [*sorted((N / "decisions").glob("*.yaml")), N / "decisions.yaml"] for d in (yaml.safe_load(f.read_text()) or {}).get("decisions", [])]
key = lambda i: [int(p) if p.isdigit() else p for p in re.split(r"[.-]", i[1:])]
first = ["IOC", "SNC", "WPR"]; order = re.findall(r"\[NVME-(\w+)\]\(specs/", (N / "docs/README.md").read_text(encoding="utf-8")); used = set()
for c in first + [c for c in order if c not in first]:
    t = (N / f"docs/specs/NVME-{c}.md").read_text(encoding="utf-8")
    ids = sorted({i for l in re.findall(r"(?m)^- \*\*출처:\*\* (.*)$", t) for i in re.findall(r"[SX][\d.]+-\w+", l)}, key=lambda i: [f"{int(p):05d}" if p.isdigit() else p for p in re.split(r"[.-]", i[1:])])
    out.append({"id": c, "title": re.search(r"(?m)^# (.*)$", t)[1].split(" ", 1)[1], "source": [st[i] for i in ids if i in st and i not in used], "extra": [i for i in ids if i not in st],
                "own": [x for x in own if x["after"].startswith(f"NVME-{c}-")], "decisions": [d for d in dec if any(a.startswith(f"NVME-{c}-") for a in d["affects"])]})
    used |= set(ids); x = out[-1]; print(c, x["title"], len(x["source"]), len(x["extra"]), len(x["own"]), [d["id"] for d in x["decisions"]])
(H / "items/chapters.json").write_text(json.dumps(out, ensure_ascii=False, indent=1), encoding="utf-8")
shutil.copy(S / "nvme/NVM-Express-1_4c-2021.06.28-Ratified.txt", H / "standard.txt")

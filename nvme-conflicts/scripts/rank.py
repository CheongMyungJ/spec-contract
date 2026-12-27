"""How easily a plain word search leads from a request to a requirement (BM25 over pairs of characters).
usage: rank.py REQUIREMENTS_DIR REQUEST_FILE ID...   prints the place of each requirement among all, 1 = first"""
import math, re, sys, collections
from pathlib import Path
def grams(t):
    t = re.sub(r"[^0-9a-z가-힣]+", " ", t.lower())
    return [w[i:i + 2] for w in t.split() for i in range(max(1, len(w) - 1))]
def ranks(dir, text):
    docs = {}
    for f in sorted(Path(dir).glob("NVME-*.md")):
        for b in re.split(r"(?m)^(?=### )", f.read_text(encoding="utf-8"))[1:]:
            docs[b.split()[1]] = collections.Counter(grams(b))
    n, avg = len(docs), sum(sum(d.values()) for d in docs.values()) / len(docs)
    df = collections.Counter(g for d in docs.values() for g in d)
    s = {k: sum(math.log(1 + (n - df[g] + .5) / (df[g] + .5)) * d[g] * 2.5 / (d[g] + 1.5 * (.25 + .75 * sum(d.values()) / avg)) for g in set(grams(text)) if g in d) for k, d in docs.items()}
    return {k: i for i, k in enumerate(sorted(s, key=lambda k: -s[k]), 1)}
if __name__ == "__main__":
    r = ranks(sys.argv[1], Path(sys.argv[2]).read_text(encoding="utf-8"))
    for i in sys.argv[3:]:
        print(i, r.get(i, "없는 번호"))

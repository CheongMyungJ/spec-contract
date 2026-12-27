"""Builds the document given to the sessions: the NVMe requirements without contracts, with the product's own requirements mixed in.
Every chapter is numbered again from 1, the source lines are left out, and references follow the new numbers. usage: base.py  -> full/, items/map.json"""
import json, re
from pathlib import Path
H = Path(__file__).parent; SRC = H.parent / "save/mainwt/projects/nvme-1.4c/docs"
def original():
    out = {}
    for f in sorted((SRC / "specs").glob("*.md")):
        t = "\n".join(l for l in f.read_text(encoding="utf-8").split("\n") if not l.startswith(("|", "<!--", "상태: ", "- **출처:**", "**계약 없음")))
        out[f.stem] = re.sub(r"\n{3,}", "\n\n", t).strip() + "\n"
    return out
def blocks(t):
    return re.split(r"(?m)^(?=### )", t)
def build():
    own = json.loads((H / "product/final.json").read_text(encoding="utf-8")); out, new, kind = {}, {}, {}
    for c, t in original().items():
        head, *bs = blocks(t); rows = []
        for b in bs:
            i = b.split()[1]; rows.append((i, b.strip()))
            rows += [(x["key"], f"### {x['key']} {x['title']}\n\n{x['text']}\n\n- **분류:** {x['class']}\n- **근거:** {x['why']}\n- **검증:** {x['verify']}") for x in own if x["after"] == i]
        for n, (i, _) in enumerate(rows, 1):
            new[i] = f"{c}-{n:03d}"; kind[new[i]] = i
        out[c] = (head, rows)
    def swap(s):
        s = re.sub(r"(NVME-[A-Z]+)-(\d{3})~(\d{3})", lambda m: f"{new.get(m[1] + '-' + m[2], m[1] + '-' + m[2])}~{new.get(m[1] + '-' + m[3], '-' + m[3])[-3:]}", s)
        return re.sub(r"NVME-[A-Z]+-\d{3}(?!~)|P\d-\d+", lambda m: new.get(m[0], m[0]), s)
    docs = {}
    for c, (head, rows) in out.items():
        docs[c] = head.strip() + "\n\n" + "\n\n".join(re.sub(r"^### \S+", f"### {new[i]}", b.split("\n", 1)[0]) + "\n" + swap(b.split("\n", 1)[1]) for i, b in rows) + "\n"
    return docs, kind
def chapters():
    return {f.stem: f.read_text(encoding="utf-8") for f in sorted((H / "full").glob("NVME-*.md"))}
def items(ch):
    """id -> (chapter, full text of the requirement)"""
    return {b.split()[1]: (c, b.strip()) for c, t in ch.items() for b in blocks(t)[1:]}
def write(ch, to):
    to = Path(to); to.mkdir(parents=True, exist_ok=True)
    rows = [f"| [{c}]({c}.md) | {t.split(chr(10))[0][2:].split(' ', 1)[1]} | {len(re.findall('(?m)^### ', t))} |" for c, t in ch.items()]
    (to / "README.md").write_text("# NVMe 컨트롤러 요구사항\n\n장마다 파일 하나입니다.\n\n| 장 | 제목 | 요구사항 수 |\n|---|---|---:|\n" + "\n".join(rows) + "\n", encoding="utf-8")
    for c, t in ch.items():
        (to / f"{c}.md").write_text(t, encoding="utf-8")
if __name__ == "__main__":
    ch, kind = build(); [f.unlink() for f in (H / "full").glob("*.md")]; write(ch, H / "full"); it = items(ch)
    (H / "items/map.json").write_text(json.dumps(kind, ensure_ascii=False, indent=0))
    own = [i for i, k in kind.items() if k[0] == "P"]
    print(len(ch), "chapters", len(it), "requirements,", len(own), "own;", sum(map(len, ch.values())), "chars; unique", len(it) == len(kind))

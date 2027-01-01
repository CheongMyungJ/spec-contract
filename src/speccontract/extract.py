"""Lists every normative sentence of a specification PDF.

The committed inventory holds only locators (section, page, keyword, hash). The text
itself goes to private/, which git ignores, because the source is usually licensed.
"""
from __future__ import annotations

import hashlib
import json
import re
import subprocess
from collections import defaultdict
from pathlib import Path

KEYWORDS = [("shall", r"\b[Ss]hall\b"), ("should", r"\b[Ss]hould\b"), ("must", r"\b[Mm]ust\b"),
            ("mandatory", r"\bmandatory\b|\b(?:is|are) required\b|\brequired to\b"),
            ("prohibited", r"\bprohibited\b|\bnot (?:permitted|allowed)\b")]
# Every strength a sentence speaks with; `kw` is only the first keyword found in it.
STRENGTH = {"must": r"\b(?:shall|must|mandatory|prohibited)\b|\bnot (?:permitted|allowed)\b|(?<!not )(?<!all )\brequired\b|\bonly\b.*\ballowed\b",
            "should": r"\b(?:should|recommended|encouraged)\b",
            "may": r"\b(?:may|can|optional|optionally)\b|(?<!not )\b(?:permitted|allowed)\b|\bnot (?:\w+ )?required\b"}
BULLET = re.compile(r"^(?:[•o▪–]|\(?[a-z0-9]{1,3}[.)]|[ivx]+[.)])(?:\s+|$)")
HEADING = re.compile(r"^\s{0,3}((?:[A-Z]|\d{1,2})(?:\.\d{1,2}){1,5}|[A-Z]|\d{1,2})\s+(\S.*)$")
ABBR = re.compile(r"\b(i\.e|e\.g|etc|vs|Inc|No|approx)\.$", re.I)


def _pages(pdf: Path, layout: bool) -> list[str]:
    args = ["pdftotext", "-enc", "UTF-8"] + (["-layout"] if layout else []) + [str(pdf), "-"]
    return subprocess.run(args, check=True, capture_output=True, text=True).stdout.split("\f")


def _chunks(pages, first, last, header):
    """Paragraphs as (page, text), joined across lines and page breaks."""
    out: list[tuple[int, str]] = []
    for no in range(first, last + 1):
        lines = [l.rstrip() for l in pages[no - 1].split("\n")]
        lines = [l for l in lines if not re.search(header, l) and l.strip() != str(no)]
        cur: list[str] = []
        page_first = True
        for l in lines + [""]:
            if l.strip() and not (cur and BULLET.match(l.strip())):
                cur.append(l.strip())
                continue
            if cur:
                text = " ".join(cur)
                prev = out[-1] if out else None
                if page_first and prev and not re.search(r"[.:!?”]$", prev[1]) and re.match(r"[a-z(‘“]", text) and len(prev[1]) > 40:
                    out[-1] = prev[0], prev[1] + " " + text
                else:
                    out.append((no, text))
                page_first = False
            cur = [l.strip()] if l.strip() else []
    return out


def _sentences(text):
    parts, buf = [], ""
    for piece in re.split(r"(?<=[.?!])\s+(?=[A-Z‘“(])", text):
        buf = f"{buf} {piece}".strip()
        if not ABBR.search(buf):
            parts.append(buf)
            buf = ""
    return parts + ([buf] if buf else [])


def _items(lay, no, lead, header, nth=1):
    """List items printed after the nth `lead` of the page, taken from the layout text where bullets keep their words."""
    lines = [l for p in (no, no + 1) if p <= len(lay) for l in lay[p - 1].split("\n")
             if not re.search(header, l) and not re.fullmatch(r"\s*\d{1,3}\s*", l)]
    tail = " ".join(norm(lead).split()[-4:])
    acc, start = "", None
    for i, l in enumerate(lines):
        acc = (acc + " " + norm(l)).strip()[-400:]
        if tail and acc.endswith(tail):
            start, nth, acc = i + 1, nth - 1, ""            # the last one seen, if there are fewer than expected
            if not nth:
                break
    if start is None:
        return []
    items, indent = [], 0
    for l in lines[start:]:
        if not l.strip():
            continue
        body, ind = l.strip(), len(l) - len(l.lstrip())
        if BULLET.match(body):
            items.append(body)
            indent = ind
        elif items and ind > indent:
            items[-1] += " " + body
        else:
            break
    return items


def strengths(text: str) -> list[str]:
    return [k for k, rx in STRENGTH.items() if re.search(rx, text, re.I | re.S)]


def norm(s: str) -> str:
    return re.sub(r"[^a-z0-9]+", " ", s.lower()).strip()


def extract(pdf: Path, first: int, last: int, header: str) -> list[dict]:
    raw, lay = _pages(pdf, False), _pages(pdf, True)
    heads, where = {}, {}
    toc = {m[1]: norm(m[2]) for pg in lay[:20] for m in re.finditer(r"^\s*(\d{1,2}|[A-Z])\.?\s+(\S.*?)\s*\.{4,}", pg, re.M)}
    current = ("0", "")
    for no in range(1, len(lay) + 1):
        rows, prev = [], current
        for i, l in enumerate(lay[no - 1].split("\n")):
            m = HEADING.match(l)
            if m and first <= no <= last and "...." not in l and re.match(r"[A-Z“]", m[2]) and _follows(current[0], m[1], toc.get(m[1]) == norm(m[2])):
                current = (m[1], m[2].strip())
                heads[m[1]] = m[2].strip()
                rows.append((i, current))
        where[no] = (prev, rows, [norm(l) for l in lay[no - 1].split("\n")])

    pos = [0, 0]                                     # page and line reached so far

    def section(no, sentence):
        prev, rows, lines = where[no]
        words = norm(sentence).split()
        after = pos[1] if pos[0] == no else 0
        for k in (7, 5, 4, 3, 2):
            key = " ".join(words[:k])
            joined = [f"{a} {b}" for a, b in zip(lines, lines[1:] + [""])]
            hit = [i for i, l in enumerate(joined) if key and key in l and key not in norm(lines[i + 1] if i + 1 < len(lines) else "")]
            hit = [i for i in hit if i >= after] or hit
            if hit:
                pos[:] = [no, hit[0]]
                return next((h for i, h in reversed(rows) if i <= hit[0]), prev)
        return next((h for i, h in reversed(rows) if i <= after), prev)

    ch = _chunks(raw, first, last, header)
    out: list[dict] = []
    seen_n: dict = defaultdict(int)
    leads: dict = defaultdict(int)
    i = 0
    while i < len(ch):
        no, text = ch[i]
        ss = _sentences(text)
        for j, s in enumerate(ss):
            kw = next((k for k, rx in KEYWORDS if re.search(rx, s)), None)
            if not kw:
                continue
            if j == len(ss) - 1 and s.endswith(":"):
                # "... shall:" governs the list that follows, so the items belong to the statement.
                key = (no, " ".join(norm(s).split()[-4:]))
                leads[key] += 1
                s += "".join("\n  - " + x for x in _items(lay, no, s, header, leads[key]))
            sec, title = section(no, s)
            seen_n[sec] += 1
            out.append({"id": f"S{sec}-{seen_n[sec]:02d}", "section": sec, "title": title, "page": no, "kw": kw, "says": strengths(s), "items": s.count("\n  - "),
                        "sha256": hashlib.sha256(norm(s).encode()).hexdigest()[:16], "text": s})
        i += 1
    return out


def _follows(cur: str, new: str, in_toc: bool) -> bool:
    """Accepts only numbers that continue the outline, so table cells are not taken for headings."""
    def key(s):
        return [1000 if x.isalpha() else int(x) for x in s.split(".")]
    a, b = key(cur), key(new)
    if len(b) == 1:                                  # a lone number is a chapter only if the contents page agrees
        return in_toc and b[0] > a[0]
    return b > a and (b[0] in (a[0], a[0] + 1) or b[0] == 1000)


def uncovered(pdf: Path, first: int, last: int, header: str, st: list[dict]) -> list[str]:
    """Keyword occurrences whose neighbouring words appear in no statement: table cells, or a gap of the extractor."""
    bag = " # ".join(norm(s["text"]) for s in st)
    rx = re.compile("|".join(r for _, r in KEYWORDS), re.I)
    out = []
    for no, page in enumerate(_pages(pdf, False)[first - 1:last], first):
        text = " ".join(l for l in page.split("\n") if not re.search(header, l) and l.strip() != str(no))
        for m in rx.finditer(text):
            a, b, k = norm(text[max(0, m.start() - 60):m.start()]).split()[-3:], norm(text[m.end():m.end() + 60]).split()[:3], norm(m[0])
            if not any(" ".join(w) in bag for w in (a + [k], [k] + b) if len(w) == 4):
                out.append(f"p.{no} [{m[0]}] " + re.sub(r"\s+", " ", text[max(0, m.start() - 90):m.end() + 90]).strip())
    return out


def run(root: Path, pdf: Path, first: int, last: int, header: str) -> dict:
    st = extract(pdf, first, last, header)
    (root / "sources").mkdir(exist_ok=True)
    (root / "private").mkdir(exist_ok=True)
    doc = {"document": pdf.name, "document_sha256": hashlib.sha256(pdf.read_bytes()).hexdigest(), "pages": [first, last],
           "keywords": [k for k, _ in KEYWORDS], "statements": [{k: v for k, v in s.items() if k not in ("text", "title")} for s in st]}
    (root / "sources" / "inventory.json").write_text(
        json.dumps({**doc, "statements": []}, ensure_ascii=False, indent=1)[:-2].rsplit("[]", 1)[0] + "[\n  " +
        ",\n  ".join(json.dumps(s, ensure_ascii=False) for s in doc["statements"]) + "\n ]\n}\n", encoding="utf-8")
    (root / "private" / "statements.json").write_text(json.dumps(st, ensure_ascii=False, indent=1), encoding="utf-8")
    rest = uncovered(pdf, first, last, header, st)
    (root / "private" / "uncovered.txt").write_text("\n".join(rest) + "\n", encoding="utf-8")
    return {"statements": len(st), "sections": len({s["section"] for s in st}), "keywords_outside_statements": len(rest),
            "see": "private/uncovered.txt"}

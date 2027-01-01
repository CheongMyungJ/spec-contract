"""Does a requirement document in plain text, such as Markdown, still say what the person was shown and answered?

For projects without a dictionary and contracts. Compares numbers and requirement ids, and never the meaning of a sentence.
"""
from __future__ import annotations

import re
import subprocess
from collections import Counter
from pathlib import Path

from .light import _wanted
from .model import Issue
from .trace import unheard

ID = r"[A-Z][A-Z0-9]*(?:-[A-Z0-9]+)*-?\d+|\d+(?:\.\d+)+"
DEFINED = re.compile(rf"^\s*(?:[-*+]\s+|#+\s+|\|\s*)?\**({ID})\**(?=[.:)\s|]|$)")
EXAMPLE = re.compile(r"(?:^|[\s(*])(?:예|예시|예를 들어|예컨대)\s*[:,)].*")
ROW = re.compile(r"^\s*\|(.+)\|\s*$")


def ids(text: str) -> dict[str, list[str]]:
    """Requirement ids at the start of a line, with these lines. A family of less than three is a coincidence, such as `USB3`."""
    out: dict[str, list[str]] = {}
    for x in text.splitlines():
        if m := DEFINED.match(x):
            out.setdefault(m[1], []).append(x.strip())
    n = Counter(map(_head, out))
    return {i: xs for i, xs in out.items() if n[_head(i)] >= 3}


def _head(i: str) -> str:
    return "." if i[0].isdigit() else re.sub(r"\d+$", "", i)


def _pointed(text: str, known: dict) -> set[str]:
    """Ids that the text names, as far as they look like the ids that it defines."""
    heads = sorted({_head(i) for i in known} - {"."}, key=len, reverse=True)
    out = set(re.findall(r"(?<![A-Za-z0-9_-])((?:" + "|".join(map(re.escape, heads)) + r")\d+)(?![A-Za-z0-9_-])", text)) if heads else set()
    if any(_head(i) == "." for i in known):                  # `0.6` is a number; `(3.2)` and `3.2절` point to a place
        out |= set(re.findall(r"[(,]\s*(\d+(?:\.\d+)+)(?=\s*[),])", text)) | set(re.findall(r"(\d+(?:\.\d+)+)\s*(?:절|항)", text))
    return out


def _plain(text: str, known: dict) -> str:
    """Without ids, which would be read as numbers: `6.24도 따른다`."""
    marks = [re.escape(i) for i in sorted(known, key=len, reverse=True)]
    return re.sub(r"(?<![\w.])(?:" + "|".join(marks) + r")(?![0-9.]*\d)", " § ", text) if marks else text


def shown(text: str) -> dict[str, tuple[str, str, str]]:
    """What the message recommended: number -> (topic, recommendation, basis), from tables with a column `추천`. The basis is "" without a column `근거`."""
    out, at, why = {}, None, None
    for x in text.splitlines():
        if not (m := ROW.match(x)):
            at = None
            continue
        cells = [c.strip().strip("*").strip() for c in re.split(r"(?<!\\)\|", m[1])]
        if "추천" in cells:
            at, why = cells.index("추천"), cells.index("근거") if "근거" in cells else None
        elif at is not None and len(cells) > at and re.fullmatch(r"\d+", cells[0]):
            out[cells[0]] = (cells[1], cells[at], cells[why] if why is not None and len(cells) > why else "")
    return out


def named(reply: str) -> set[str]:
    """Numbers of the table that the reply speaks about: `1번, 3번:` and `4: …`."""
    return set(re.findall(r"(\d+)\s*번", reply)) | {n for g in re.findall(r"(?m)^\W*(\d+(?:\s*,\s*\d+)*)\s*[:)]", reply) for n in re.findall(r"\d+", g)}


def check(before: str, after: str, said: str, told: str, reply: str) -> tuple[list[Issue], list[str]]:
    """`said`: the request and the answers; `reply`: the answers alone; `told`: our messages. Returns findings and the old rules that changed."""
    old, new = ids(before), ids(after)
    known, out = {**old, **new}, []
    was = Counter(x.strip() for x in before.splitlines())
    fresh = [x for x in after.splitlines() if x.strip() and not was[x.strip()]]
    talk, all_of_it = _plain(" / ".join([said, told]), known), _plain(after, known)
    heard = talk + " / " + _plain(before, known)

    def where(x):
        m = DEFINED.match(x)
        return m[1] if m and m[1] in new else "“" + x.strip(" -|*")[:30] + "”"
    for x in fresh:
        m = DEFINED.match(x)
        mine = talk + " / " + _plain(" / ".join(old[m[1]]), known) if m and m[1] in old else heard       # a rule that was there keeps its own numbers
        if lost := unheard(_plain(EXAMPLE.sub("", x), known), mine, strict=True):
            out.append(Issue("warn", "number-unsourced", where(x), f"{', '.join(lost)}: no answer, message or {'earlier wording of this rule' if m and m[1] in old else 'older rule'} says so. Remove it, or show it as newly decided"))
    if lost := unheard(_wanted(reply), all_of_it, strict=True):
        out.append(Issue("error", "answer-unwritten", "reply", f"{', '.join(lost)}: answered, but the document does not say so"))
    other, heads = named(reply), set(map(_head, known))
    for n, (topic, rec, why) in shown(told).items():
        if gone := sorted({i for i in re.findall(rf"(?<![A-Za-z0-9.-])(?:{ID})(?![\d.]*\d)", why) if _head(i) in heads} - known.keys()):
            out.append(Issue("error", "basis-unknown", f"{n} {topic}", f"the recommendation rested on {', '.join(gone)}, which does not exist: tell the person that it was a guess"))
        if n not in other and (lost := unheard(_wanted(_plain(rec, known)), all_of_it, strict=True)):
            out.append(Issue("error", "shown-unwritten", f"{n} {topic}", f"{', '.join(lost)}: recommended and not objected to, but the document does not say so"))
    for x in fresh:
        for i in sorted(_pointed(x, known) - new.keys()):
            out.append(Issue("error", "ref-unknown", where(x), f"points to {i}, which " + ("was removed" if i in old else "does not exist")))
    out += [Issue("error", "req-dup", i, f"defined {len(xs)} times") for i, xs in new.items() if len(xs) > len(old.get(i, [0]))]
    kept = [x for x in after.splitlines() if was[x.strip()]]
    for i in sorted(old.keys() - new.keys()):
        rest = [where(x) for x in kept if i in _pointed(x, known)]
        out.append(Issue("error" if rest else "warn", "req-removed", i, f"is gone from the document{', but ' + ', '.join(rest[:5]) + ' still points to it' if rest else ''}; the person has to agree to that"))
    return out, [i for i in old if i in new and old[i] != new[i]]


def committed(f: Path) -> str:
    """The document before this change, from git. A file that is not committed yet was empty before."""
    top = subprocess.run(["git", "-C", str(f.resolve().parent), "rev-parse", "HEAD"], capture_output=True, text=True)
    if top.returncode:
        raise SystemExit(f"{f} is not in a git repository with a commit: copy it before you change it and name the copy with --before")
    r = subprocess.run(["git", "-C", str(f.resolve().parent), "show", f"HEAD:./{f.name}"], capture_output=True)
    return r.stdout.decode("utf-8") if r.returncode == 0 else ""


def run(docs: list[str], before: list[str], request: list[str], told: list[str], reply: list[str]) -> tuple[list[Issue], list[str]]:
    read = lambda fs: "\n".join(Path(f).read_text(encoding="utf-8") for f in fs)
    old = read(before) if before else "\n".join(committed(Path(f)) for f in docs)
    return check(old, read(docs), read([*request, *reply]), read(told), read(reply))

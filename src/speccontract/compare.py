"""Does a requirement document in plain text, such as Markdown, still say what the person was shown and answered?

For projects without a dictionary and contracts. Compares numbers, requirement ids and which words occur, and never the meaning of a sentence.
"""
from __future__ import annotations

import argparse
import math
import re
import subprocess
from collections import Counter, defaultdict
from difflib import SequenceMatcher
from pathlib import Path

from .words import Issue, unheard, wanted

ID = r"[A-Z][A-Z0-9]*(?:-[A-Z0-9]+)*-?\d+|\d+(?:\.\d+)+"
DEFINED = re.compile(rf"^\s*(?:[-*+]\s+|#+\s+|\|\s*)?\**({ID})\**(?=[.:)\s|]|$)")
EXAMPLE = re.compile(r"(?:^|[\s(*])(?:예|예시|예를 들어|예컨대)\s*[:,)].*")
ITEM = re.compile(r"^\s*(?:[-*+]|\d+[.)])\s+(?:\[[ xX]\]\s+)?")
RULER = re.compile(r"^[\s|:=*_+-]*$")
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


def statements(text: str) -> list[tuple[str, str]]:
    """Every sentence, list item and table row as (where it stands, what it says), whether it has an id or not.

    Line breaks inside a paragraph, markers and the numbers of an ordered list are layout, so changing them changes no statement.
    """
    known, title, place, code = ids(text), "", "", False
    out: list[tuple[str, str]] = []
    part: list[str] = []

    def close():
        if part:
            whole = " ".join(part)
            m = DEFINED.match(whole)
            # a requirement with an id stays in one piece, so that each part of it can be named
            out.extend((place, s) for s in ([whole] if m and m[1] in known else re.split(r"(?<=[^\d\s][.!?。])\s+", whole)) if s)
            part.clear()
    for x in text.splitlines():
        fence = x.lstrip().startswith(("```", "~~~"))
        if fence or not code and RULER.match(x):
            close()
            code ^= fence
            continue
        m, head = DEFINED.match(x), not code and re.match(r"\s{0,3}#+\s+(.*)", x)
        named = m and m[1] in known
        if code or head or named or ITEM.match(x) or ROW.match(x):
            close()
        if head:                                             # it stands for itself, whatever comes before it
            title = place = head[1].strip(" #*")
            out.append(("", " ".join(head[1].split())))
        if m and named:
            place = m[1]
        if head:
            continue
        if not named and not part and not x[:1].isspace():
            place = title                                    # no longer inside the requirement above
        part.append(" ".join(ITEM.sub("", x).split()))
        if code or ROW.match(x):
            close()
    close()
    return out


def altered(before: str, after: str) -> tuple[list[tuple[str, str, str]], list[tuple[str, str]]]:
    """Statements of the old document that now say something else, as (where, old, new), and those that are gone, as (where, old).

    A statement that moved says something else if the heading or requirement that it stood under is still there. An old one is paired with the most similar new one; less than half alike is no pair.
    """
    old, new = statements(before), statements(after)
    left, come = Counter(s for _, s in new), Counter(s for _, s in old)
    gone, added, moved = [], [], []
    at: dict[str, Counter[str]] = defaultdict(Counter)
    was: dict[str, Counter[str]] = defaultdict(Counter)
    still = {p for p, _ in new}
    for p, s in new:
        at[s][p] += 1
    for p, s in old:
        was[s][p] += 1
    for s in was.keys() & at.keys():
        if not (m := DEFINED.match(s)) or not (len(was[s]) == 1 and m[1] in was[s]):       # one with an id says itself what it is
            for p, q in zip((was[s] - at[s]).elements(), (at[s] - was[s]).elements()):
                if p in still:
                    moved.append((p, s, f"(now under “{q}”) {s}"))
    for p, s in old:
        left[s] -= 1
        if left[s] < 0:
            gone.append((p, s))
    for p, s in new:
        come[s] -= 1
        if come[s] < 0:
            added.append((p, s))
    alike, words = [], [Counter(s) for _, s in added]
    for a, (p, s) in enumerate(gone):
        mine, pairing = DEFINED.match(s), SequenceMatcher(None, autojunk=False)
        pairing.set_seq2(s)
        for b, (q, t) in enumerate(added):
            other = DEFINED.match(t)
            if mine and other and mine[1] == other[1]:
                alike.append((2.0, -a, -b))
            elif 2 * sum((words[b] & Counter(s)).values()) >= .5 * (len(s) + len(t)):       # an upper bound, and quick
                pairing.set_seq1(t)
                if (r := pairing.ratio()) >= .5:
                    alike.append((r + .1 * (p == q), -a, -b))
    pair, used = {}, set()
    for _, a, b in sorted(alike, reverse=True):
        if -a not in pair and -b not in used:
            pair[-a] = -b
            used.add(-b)
    return ([(p, s, added[pair[a]][1]) for a, (p, s) in enumerate(gone) if a in pair] + moved, [x for a, x in enumerate(gone) if a not in pair])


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


def _grams(s: str) -> set[str]:
    return {w[i:i + 2] for w in re.findall(r"[가-힣A-Za-z]+", re.sub(r"\([^)]*\)", "", s)) for i in range(max(1, len(w) - 1))}


def closest(rows: list[str], lines: list[str]) -> list[list[tuple[float, str]]]:
    """For each row the three lines that share the most of its words, with the share (0 to 1). Words that many lines use count less."""
    has = [_grams(x) for x in lines]
    n = Counter(g for a in has for g in a)
    weigh = lambda g: math.log((len(lines) + 1) / (n[g] + .5))
    out = []
    for r in rows:
        q = {g: weigh(g) for g in _grams(r)}
        whole = sum(q.values()) or 1
        out.append(sorted(((sum(q[g] for g in q.keys() & a) / whole, x) for a, x in zip(has, lines)), key=lambda p: -p[0])[:3])
    return out


def check(before: str, after: str, said: str, told: str, reply: str) -> tuple[list[Issue], list[tuple[str, str, str]]]:
    """`said`: the request and the answers; `reply`: the answers alone; `told`: our messages. Returns findings and the old statements that changed."""
    old, new = ids(before), ids(after)
    known, out = {**old, **new}, []
    was = Counter(x.strip() for x in before.splitlines())
    fresh = [x for x in after.splitlines() if x.strip() and not was[x.strip()]]
    changed, gone = altered(before, after)
    earlier = lambda x: next((o for _, o, n in changed if " ".join(ITEM.sub("", x).split()) in n), None)
    talk, all_of_it = _plain(" / ".join([said, told]), known), _plain(after, known)
    heard = talk + " / " + _plain(before, known)

    def where(x):
        m = DEFINED.match(x)
        return m[1] if m and m[1] in new else "“" + x.strip(" -|*")[:30] + "”"
    for x in fresh:
        m = DEFINED.match(x)
        was_here = " / ".join(old[m[1]]) if m and m[1] in old else earlier(x)
        mine = talk + " / " + _plain(was_here, known) if was_here else heard       # a rule that was there keeps its own numbers
        if lost := unheard(_plain(EXAMPLE.sub("", x), known), mine, strict=True):
            out.append(Issue("warn", "number-unsourced", where(x), f"{', '.join(lost)}: no answer, message or {'earlier wording of this rule' if was_here else 'older rule'} says so. Remove it, or show it as newly decided"))
    if lost := unheard(wanted(reply), all_of_it, strict=True):
        out.append(Issue("error", "answer-unwritten", "reply", f"{', '.join(lost)}: answered, but the document does not say so"))
    other, heads = named(reply), set(map(_head, known))
    for n, (topic, rec, why) in shown(told).items():
        if absent := sorted({i for i in re.findall(rf"(?<![A-Za-z0-9.-])(?:{ID})(?![\d.]*\d)", why) if _head(i) in heads} - known.keys()):
            out.append(Issue("error", "basis-unknown", f"{n} {topic}", f"the recommendation rested on {', '.join(absent)}, which does not exist: tell the person that it was a guess"))
        if n not in other and (lost := unheard(wanted(_plain(rec, known)), all_of_it, strict=True)):
            out.append(Issue("error", "shown-unwritten", f"{n} {topic}", f"{', '.join(lost)}: recommended and not objected to, but the document does not say so"))
    rows = {n: r for n, r in shown(told).items() if n not in other and "답 필요" not in r[1]}
    for (n, (topic, rec, _)), near in zip(rows.items(), closest([f"{t} {r}" for t, r, _ in rows.values()], fresh)):
        best = near[0] if near else (0, "")
        here = " / ".join(x for _, x in near)
        if best[0] < .3:
            out.append(Issue("warn", "shown-unfound", f"{n} {topic}", f"“{rec}” was not objected to, but no new sentence resembles it. The closest: “{best[1].strip(' -|*')[:100]}”. Write it, or find where it is"))
        elif (lost := unheard(wanted(_plain(rec, known)), _plain(here, known), strict=True)) and not unheard(", ".join(lost), all_of_it, strict=True):
            out.append(Issue("warn", "shown-elsewhere", f"{n} {topic}", f"{', '.join(lost)}: the document says so, but not where it speaks about this: “{best[1].strip(' -|*')[:100]}”"))
    for x in fresh:
        for i in sorted(_pointed(x, known) - new.keys()):
            out.append(Issue("error", "ref-unknown", where(x), f"points to {i}, which " + ("was removed" if i in old else "does not exist")))
    out += [Issue("error", "req-dup", i, f"defined {len(xs)} times") for i, xs in new.items() if len(xs) > len(old.get(i, [0]))]
    kept = [x for x in after.splitlines() if was[x.strip()]]
    for i in sorted(old.keys() - new.keys()):
        rest = [where(x) for x in kept if i in _pointed(x, known)]
        out.append(Issue("error" if rest else "warn", "req-removed", i, f"is gone from the document{', but ' + ', '.join(rest[:5]) + ' still points to it' if rest else ''}; the person has to agree to that"))
    for p, s in gone:
        m = DEFINED.match(s)
        if not (m and m[1] in old):                          # `req-removed` has said so
            out.append(Issue("warn", "rule-removed", p or "document", f"is gone: “{s}”; the person has to agree to that"))
    return out, changed


def committed(f: Path) -> str:
    """The document before this change, from git. A file that is not committed yet was empty before."""
    top = subprocess.run(["git", "-C", str(f.resolve().parent), "rev-parse", "HEAD"], capture_output=True, text=True)
    if top.returncode:
        raise SystemExit(f"{f} is not in a git repository with a commit: copy it before you change it and name the copy with --before")
    r = subprocess.run(["git", "-C", str(f.resolve().parent), "show", f"HEAD:./{f.name}"], capture_output=True)
    return r.stdout.decode("utf-8") if r.returncode == 0 else ""


def run(docs: list[str], before: list[str], request: list[str], told: list[str], reply: list[str]) -> tuple[list[Issue], list[tuple[str, str, str]]]:
    read = lambda fs: "\n".join(Path(f).read_text(encoding="utf-8") for f in fs)
    old = read(before) if before else "\n".join(committed(Path(f)) for f in docs)
    return check(old, read(docs), read([*request, *reply]), read(told), read(reply))


def arguments(s: argparse.ArgumentParser) -> argparse.ArgumentParser:
    s.add_argument("docs", nargs="+", help="the changed documents")
    s.add_argument("--before", nargs="+", default=[], help="copies from before the change; default: the last commit")
    s.add_argument("--request", nargs="+", default=[], help="files with the request")
    s.add_argument("--shown", nargs="+", default=[], help="files with our messages to the person, with the table of recommendations")
    s.add_argument("--reply", nargs="+", required=True, help="files with the person's answers")
    return s


def main(a) -> int:
    iss, changed = run(a.docs, a.before, a.request, a.shown, a.reply)
    for i in sorted(iss, key=lambda i: (i.level != "error", i.code)):
        print(i)
    print(f"existing statements that changed: {len(changed) or 'none'}")
    for where, old, new in changed:
        print(f"  {where or 'document'}\n    - {old}\n    + {new}")
    print("numbers, ids and words were compared, not the meaning of the sentences")
    return int(any(i.level == "error" for i in iss))


if __name__ == "__main__":
    raise SystemExit(main(arguments(argparse.ArgumentParser(prog="specc compare", description=__doc__)).parse_args()))

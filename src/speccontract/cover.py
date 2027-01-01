"""Which tests and code name each requirement that this change added or changed?

Finds requirement ids in files. A test that names a requirement may still test something else, and nothing is run.
"""
from __future__ import annotations

import argparse
import re
import subprocess
from pathlib import Path

from .compare import altered, committed, ids, statements

TEST = re.compile(r"(?:^|[/_.-])(?:tests?|unittests?|testing|specs?|ut)(?=[/_.-]|$)", re.I)
CAMEL = re.compile(r"[a-z0-9](?:Tests?|Spec)\.\w+$|(?:^|/)Test[A-Z]\w*\.\w+$")
PROSE = {".md", ".markdown", ".rst", ".adoc", ".txt", ".csv", ".log", ".lock"}


def is_test(path: str) -> bool:
    return bool(TEST.search(path) or CAMEL.search(path))


def files(root: Path) -> list[Path]:
    """Everything but ignored files and prose, which would only repeat the requirement."""
    r = subprocess.run(["git", "-C", str(root), "ls-files", "-coz", "--exclude-standard"], capture_output=True)
    names = r.stdout.decode("utf-8", "replace").split("\0") if r.returncode == 0 else \
        [str(p.relative_to(root)) for p in root.rglob("*") if not any(d.startswith(".") or d == "node_modules" for d in p.relative_to(root).parts)]
    found = (root / n for n in sorted({n for n in names if n}))
    return [f for f in found if f.suffix.lower() not in PROSE and f.is_file() and f.stat().st_size < 2_000_000]


def pattern(i: str) -> re.Pattern[str]:
    """`FW-12` is written `FW_12` in the name of a function; `R1` is neither in `R12` nor in `R1.5`."""
    return re.compile(r"(?<![A-Za-z0-9])(?<!\d\.)" + re.escape(i).replace(r"\-", "[-_]?") + r"(?!\.?\d)(?![A-Za-z])")


def touched(before: str, after: str) -> tuple[dict[str, str], list[str]]:
    """Requirements that are new or say something else, with their text, and those that are gone."""
    old, new = ids(before), ids(after)
    changed = {p for p, _, _ in altered(before, after)[0]}
    lines = lambda text, i: sorted(s for p, s in statements(text) if p == i)
    return {i: " ".join(xs) for i, xs in new.items() if i not in old or i in changed or lines(before, i) != lines(after, i)}, sorted(old.keys() - new.keys())


def named(wanted: list[str], root: Path) -> dict[str, list[tuple[str, int, str]]]:
    """For each id the lines that name it, as (file, line, text)."""
    out: dict[str, list[tuple[str, int, str]]] = {i: [] for i in wanted}
    marks = {i: pattern(i) for i in wanted}
    for f in files(root):
        text = f.read_bytes()
        if b"\0" in text[:8000]:
            continue
        whole = text.decode("utf-8", "replace")
        here = [i for i in wanted if marks[i].search(whole)]
        for n, x in enumerate(whole.splitlines() if here else [], 1):
            for i in here:
                if marks[i].search(x):
                    out[i].append((f.relative_to(root).as_posix(), n, x.strip()[:100]))
    return out


def arguments(s: argparse.ArgumentParser) -> argparse.ArgumentParser:
    s.add_argument("docs", nargs="+", help="the changed requirement documents")
    s.add_argument("--before", nargs="+", default=[], help="copies from before the change; default: the last commit")
    s.add_argument("--code", default=".", help="folder with code and tests; default: this one")
    return s


def main(a) -> int:
    read = lambda fs: "\n".join(Path(f).read_text(encoding="utf-8") for f in fs)
    before, after = read(a.before) if a.before else "\n".join(committed(Path(f)) for f in a.docs), read(a.docs)
    mine, gone = touched(before, after)
    if not ids(after):
        print("the document has no requirement ids (at least three of a kind): go through these new statements by hand")
        was = {s for _, s in statements(before)}
        print(*(f"  {s}" for _, s in statements(after) if s not in was), sep="\n")
        return 1
    where, bare = named([*mine, *gone], Path(a.code)), 0
    for i, text in mine.items():
        tests = [w for w in where[i] if is_test(w[0])]
        code = sorted({f for f, _, _ in where[i] if not is_test(f)})
        bare += not tests
        print(f"{'ok      ' if tests else 'NO TEST '} {i}  {text[:100]}")
        for f, n, x in tests[:3]:
            print(f"           {f}:{n}  {x}")
        if len(tests) > 3:
            print(f"           ... {len(tests) - 3} more")
        if code:
            print(f"           code: {', '.join(code[:5])}")
    for i in gone:
        for f, n, x in where[i]:
            print(f"REMOVED  {i} is gone from the document, but {f}:{n} still names it: {x}")
    print(f"{len(mine)} new or changed requirement(s), {bare} that no test names. Ids were searched, not what the tests check, and no test was run")
    return int(bool(bare))


if __name__ == "__main__":
    raise SystemExit(main(arguments(argparse.ArgumentParser(prog="specc cover", description=__doc__)).parse_args()))

"""A Markdown document has no contracts: numbers and ids are compared with what the person was shown and answered."""
import os
import subprocess
from pathlib import Path

import pytest

from speccontract import cli, compare

OLD = """# 펌웨어 요구사항
- R1. 부팅은 30초 안에 끝난다.
- R2. 로그는 7일 동안 보관한다.
- R3. 재시도는 3번까지 한다 (R1).
"""
ASK = "업데이트가 실패하면 예전 버전으로 되돌려 줘. 지난달에도 2번 실패했어."
TOLD = """| 번호 | 정할 것 | 추천 | 근거 | 다르게 원할 만한 것 |
|---|---|---|---|---|
| 1 | 실패로 보는 때 | 60초 안에 준비되지 않음 | 짐작 | 30초 |
| 2 | 되돌린 기록 | 90일 보관 | R2 | 1년 |
| 3 | 알림 | 관리자에게 바로 | 요청 | 모음 |
"""
REPLY = "1번: 45초로 해 줘. 나머지는 추천대로"
NEW = OLD + """- R4. 새 버전이 45초 안에 준비되지 않으면 예전 버전으로 되돌린다.
- R5. 되돌린 기록은 90일 동안 보관한다.
- R6. 되돌리면 관리자에게 바로 알린다 (R4). 예: 10시에 되돌리면 10시에 알린다.
"""


def codes(new=NEW, old=OLD, told=TOLD, reply=REPLY):
    return [(i.level, i.code, i.where.split()[0]) for i in compare.check(old, new, ASK + "\n" + reply, told, reply)[0]]


def test_a_document_that_says_what_was_answered_is_clean():
    assert codes() == [] and compare.check(OLD, NEW, ASK, TOLD, REPLY)[1] == []          # new rules are not changes


@pytest.mark.parametrize("old, new, want", [
    ("45초", "60초", ("error", "answer-unwritten", "reply")),                       # what we recommended, not what was answered
    ("90일", "30일", ("error", "shown-unwritten", "2")),
    ("90일", "30일", ("warn", "number-unsourced", "R5")),
    ("바로 알린다 (R4)", "5분 안에 알린다 (R4)", ("warn", "number-unsourced", "R6")),
    ("(R4)", "(R14)", ("error", "ref-unknown", "R6")),
    ("- R6.", "- R5.", ("error", "req-dup", "R5")),
    ("30초 안에 끝난다", "90일 안에 끝난다", None),                                    # a number that the person was shown elsewhere: not noticed
    ("30초 안에 끝난다", "7일 안에 끝난다", ("warn", "number-unsourced", "R1")),        # an old rule keeps its own numbers, not those of others
    ("- R1. 부팅은 30초 안에 끝난다.\n", "", ("error", "req-removed", "R1")),           # R3 points to it
    ("- R2. 로그는 7일 동안 보관한다.\n", "", ("warn", "req-removed", "R2"))])
def test_each_way_to_depart_from_the_answer(old, new, want):
    assert old in NEW
    got = codes(NEW.replace(old, new))
    assert want in got if want else got == []


def test_rules_that_changed_are_listed():
    assert compare.check(OLD, NEW.replace("3번까지", "2번까지"), ASK, TOLD, REPLY)[1] == [("R3", "R3. 재시도는 3번까지 한다 (R1).", "R3. 재시도는 2번까지 한다 (R1).")]


PLAIN = """# 업데이트
- 부팅은 30초 안에 끝난다.
- 관리자는 로그를 지울 수 있다.
  - 지운 시각은 남긴다.

업데이트 중에는 쓰기를 허용하지 않는다. 읽기는
허용한다.

| 등급 | 보관 |
|---|---|
| 일반 | 7일 |

```
retry = 3

limit = 5
```
"""


def plain(new, old=PLAIN):
    iss, changed = compare.check(old, new, "", "", "추천대로")
    return [i.code for i in iss], [(o, n) for _, o, n in changed]


@pytest.mark.parametrize("old, new, want", [
    ("허용하지 않는다", "허용한다", ("업데이트 중에는 쓰기를 허용하지 않는다.", "업데이트 중에는 쓰기를 허용한다.")),
    ("읽기는\n허용한다.", "읽기는\n허용하지 않는다.", ("읽기는 허용한다.", "읽기는 허용하지 않는다.")),
    ("지울 수 있다", "지울 수 없다", ("관리자는 로그를 지울 수 있다.", "관리자는 로그를 지울 수 없다.")),
    ("지운 시각은 남긴다", "지운 시각은 남기지 않는다", ("지운 시각은 남긴다.", "지운 시각은 남기지 않는다.")),
    ("| 일반 | 7일 |", "| 일반 | 30일 |", ("| 일반 | 7일 |", "| 일반 | 30일 |")),
    ("limit = 5", "limit = 9", ("limit = 5", "limit = 9"))])
def test_a_rule_without_an_id_that_changed_is_shown(old, new, want):
    assert old in PLAIN and plain(PLAIN.replace(old, new))[1] == [want]


@pytest.mark.parametrize("line", ["- 관리자는 로그를 지울 수 있다.\n", "  - 지운 시각은 남긴다.\n", "업데이트 중에는 쓰기를 허용하지 않는다. ", "| 일반 | 7일 |\n"])
def test_a_rule_without_an_id_that_is_gone_is_reported(line):
    assert plain(PLAIN.replace(line, "")) == (["rule-removed"], [])


def test_a_new_layout_changes_no_rule():
    assert plain(PLAIN.replace("- ", "* ").replace("읽기는\n허용한다", "읽기는 허용한다").replace("# 업데이트\n", "# 업데이트\n\n")) == ([], [])
    assert plain("1. 첫째 규칙이다.\n2. 새 규칙이다.\n3. 둘째 규칙이다.\n", "1. 첫째 규칙이다.\n2. 둘째 규칙이다.\n") == ([], [])
    assert plain(OLD.replace("- R", "* R"), OLD) == ([], [])


def test_a_line_below_a_requirement_is_named_after_it():
    old = OLD.replace("보관한다.\n", "보관한다.\n  - 지운 기록은 남긴다.\n") + "\n로그는 암호화한다.\n"
    new = old.replace("남긴다", "남기지 않는다").replace("암호화한다", "암호화하지 않는다")
    assert [w for w, _, _ in compare.check(old, new, "", "", "")[1]] == ["R2", "펌웨어 요구사항"]


def test_a_changed_rule_without_an_id_keeps_only_its_own_numbers():
    assert plain(PLAIN.replace("30초", "7일"))[0] == ["number-unsourced"]


def test_a_recommendation_cannot_rest_on_a_rule_that_does_not_exist():
    assert ("error", "basis-unknown", "2") in codes(told=TOLD.replace("| R2 |", "| R22 |"))
    assert codes(told=TOLD.replace("| 근거 ", "").replace("| 짐작 ", "").replace("| R2 ", "").replace("| 요청 ", "")) == []     # a table without that column


def test_ids_with_dots_are_not_numbers():
    old = "## 3. 보관\n3.1 로그는 7일 보관한다.\n3.2 기록은 90일 보관한다.\n3.3 모두 암호화한다.\n"
    assert codes(old + "3.4 되돌린 기록도 3.2를 따른다 (3.1).\n", old, "", "추천대로") == []
    assert [c for _, c, _ in codes(old + "3.4 되돌린 기록도 (3.9)를 따른다.\n", old, "", "추천대로")] == ["ref-unknown"]


def test_command(tmp_path, capsys):
    put = lambda n, t: (tmp_path / n).write_text(t, encoding="utf-8") and str(tmp_path / n)
    doc, before, ask, told, reply = put("req.md", NEW), put("before.md", OLD), put("ask.txt", ASK), put("told.md", TOLD), put("reply.txt", REPLY)
    rest = ["--request", ask, "--shown", told, "--reply", reply]
    assert cli.main(["compare", doc, "--before", before, *rest]) == 0
    assert "not the meaning" in capsys.readouterr().out
    with pytest.raises(SystemExit, match="--before"):
        cli.main(["compare", doc, *rest])
    git = lambda *a: subprocess.run(["git", "-C", str(tmp_path), "-c", "user.name=t", "-c", "user.email=t@example.com", *a], check=True, capture_output=True)
    git("init")
    put("req.md", OLD)
    git("add", "req.md")
    git("commit", "--no-gpg-sign", "-m", "old")
    put("req.md", NEW.replace("45초", "60초"))
    assert cli.main(["compare", doc, *rest]) == 1 and "answer-unwritten" in capsys.readouterr().out


def test_a_rule_under_another_heading_says_something_else():
    old = "## 관리자\n- 로그를 지울 수 있다.\n- 설정을 바꿀 수 있다.\n\n## 일반 사용자\n- 로그를 볼 수 있다.\n"
    new = "## 관리자\n- 설정을 바꿀 수 있다.\n\n## 일반 사용자\n- 로그를 볼 수 있다.\n- 로그를 지울 수 있다.\n"
    assert plain(new, old) == ([], [("로그를 지울 수 있다.", "(now under “일반 사용자”) 로그를 지울 수 있다.")])
    assert plain(old.replace("## 관리자", "## 관리 담당"), old)[1] == [("관리자", "관리 담당")]           # a heading with a new name moves nothing


ROWS = [("실패로 보는 때", "60초 안에 준비되지 않음", "새 버전이 60초 안에 준비되지 않으면 업데이트 실패로 본다."),
        ("되돌린 기록", "90일 보관", "되돌린 기록은 90일 동안 보관한다."),
        ("알림 대상", "관리자에게 바로", "되돌리면 관리자에게 바로 알린다."),
        ("처음 설정", "모든 고객에게 켜짐", "이 기능은 처음에 모든 고객에게 켜져 있다."),
        ("정전", "켜진 뒤 이어서 되돌림", "되돌리는 중에 정전이 되면 켜진 뒤 이어서 되돌린다.")]


def rows(lines):
    told = "| 번호 | 정할 것 | 추천 |\n|---|---|---|\n" + "".join(f"| {n} | {t} | {r} |\n" for n, (t, r, _) in enumerate(ROWS, 1))
    new = OLD + "".join(f"- R{n}. {x}\n" for n, x in enumerate(lines, 4))
    return [(i.code, i.where.split()[0]) for i in compare.check(OLD, new, told, told, "추천대로")[0]]


def test_a_shown_decision_that_no_sentence_resembles_is_reported():
    lines = [x for *_, x in ROWS]
    assert rows(lines) == []
    assert rows(lines[:3] + lines[4:]) == [("shown-unfound", "4")]                                     # it has no number to miss
    assert ("shown-elsewhere", "1") in rows([lines[0].replace("60초", "30초"), *lines[1:], "목록은 60초마다 새로 읽는다."])


def test_compare_needs_no_installation(tmp_path):
    """A company network may not reach the package index."""
    for n, t in (("old.md", OLD), ("new.md", NEW), ("reply.txt", "추천대로")):
        (tmp_path / n).write_text(t, encoding="utf-8")
    env = {"PATH": os.environ["PATH"], "HOME": str(tmp_path), "SPECC_VENV": str(tmp_path / "venv"), "PYTHONUTF8": "1"}
    script = Path(__file__).parent.parent / "scripts/specc"
    r = subprocess.run([script, "compare", "new.md", "--before", "old.md", "--reply", "reply.txt"], cwd=tmp_path, env=env, capture_output=True, text=True, encoding="utf-8")
    assert r.returncode == 0 and "statements that changed: none" in r.stdout and not (tmp_path / "venv").exists(), r.stderr
    code = "import sys, speccontract.compare; sys.exit(bool({'z3', 'yaml', 'cvc5'} & set(sys.modules)))"
    assert subprocess.run(["python3", "-c", code], env={**env, "PYTHONPATH": str(script.parent.parent / "src")}).returncode == 0

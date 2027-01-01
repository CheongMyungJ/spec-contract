"""After development: is every new or changed requirement named by a test?"""
import os
import subprocess
from pathlib import Path

import pytest

from speccontract import cli, cover

OLD = "# 펌웨어\n- FW-1. 부팅은 30초 안에 끝난다.\n- FW-2. 로그는 7일 보관한다.\n- FW-3. 재시도는 3번까지 한다.\n  - 실패를 기록한다.\n"
NEW = OLD.replace("7일", "30일").replace("실패를", "성공도").replace("- FW-1. 부팅은 30초 안에 끝난다.\n", "") + "- FW-12. 실패하면 되돌린다.\n- FW-13. 되돌리면 알린다.\n"


@pytest.fixture
def repo(tmp_path):
    def put(name, text):
        (tmp_path / name).parent.mkdir(parents=True, exist_ok=True)
        (tmp_path / name).write_text(text, encoding="utf-8")
        return str(tmp_path / name)
    put("src/boot.c", "/* FW-12 */ void rollback(void);\n/* FW-1 */ void boot(void);\n")
    put("tests/test_boot.c", "void test_FW_12_rolls_back(void) {}\nvoid test_FW2_keeps_logs(void) {}\n// FW-130\n")
    return put


def test_new_and_changed_requirements_need_a_test(repo, tmp_path, capsys):
    a = ["cover", repo("req.md", NEW), "--before", repo("before.md", OLD), "--code", str(tmp_path)]
    assert cli.main(a) == 1
    out = capsys.readouterr().out
    state = {x.split()[2] for x in out.splitlines() if x.startswith("NO TEST")}
    assert state == {"FW-3", "FW-13"}                                  # a line below FW-3 changed; FW-130 is not FW-13
    assert "ok       FW-2" in out and "tests/test_boot.c:1" in out and "code: src/boot.c" in out
    assert "REMOVED  FW-1" in out and "4 new or changed requirement(s), 2 that" in out
    repo("tests/test_more.py", "def test_notice():  # FW-13, FW-3\n    pass\n")
    assert cli.main(a) == 0


def test_prose_does_not_count_and_a_document_without_ids_is_listed(repo, tmp_path, capsys):
    repo("tests/notes.md", "FW-3 FW-13")
    a = ["cover", repo("req.md", NEW), "--before", repo("before.md", OLD), "--code", str(tmp_path)]
    assert cli.main(a) == 1 and "2 that" in capsys.readouterr().out
    assert cli.main(["cover", repo("req.md", "- 켠다.\n- 끈다.\n"), "--before", repo("before.md", "- 켠다.\n"), "--code", str(tmp_path)]) == 1
    out = capsys.readouterr().out
    assert "  끈다." in out and "  켠다." not in out


@pytest.mark.parametrize("path, want", [("tests/a.py", True), ("src/test_a.c", True), ("src/a.test.ts", True), ("src/LotHoldTest.java", True), ("src/LotHoldTests.cs", True),
                                        ("src/TestLot.cpp", True), ("fw/ut/boot.c", True), ("src/latest.c", False), ("src/contest/a.c", False), ("src/Inspect.cs", False), ("src/output.c", False)])
def test_what_is_a_test(path, want):
    assert cover.is_test(path) is want


def test_ids_do_not_match_inside_others():
    assert cover.pattern("R1").search("test_R1_ok") and cover.pattern("3.2").search("(3.2)")
    assert not any(cover.pattern("R1").search(x) for x in ("R12", "CR1", "R1.5", "R1x")) and not cover.pattern("3.2").search("1.3.2") and not cover.pattern("3.2").search("3.2.1")


def test_cover_needs_no_installation(repo, tmp_path):
    repo("req.md", NEW), repo("before.md", OLD)
    env = {"PATH": os.environ["PATH"], "HOME": str(tmp_path), "SPECC_VENV": str(tmp_path / "venv"), "PYTHONUTF8": "1"}
    r = subprocess.run([Path(__file__).parent.parent / "scripts/specc", "cover", "req.md", "--before", "before.md"], cwd=tmp_path, env=env, capture_output=True, text=True, encoding="utf-8")
    assert r.returncode == 1 and "2 that no test names" in r.stdout and not (tmp_path / "venv").exists(), r.stderr

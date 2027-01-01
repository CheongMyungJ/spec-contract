"""A light request has no proof and no reviewer: what its documents say is compared with what the person answered."""
import shutil
from pathlib import Path

import pytest
import yaml

from speccontract import light, trace
from speccontract.model import Project

FAN = Path(__file__).parent.parent / "examples" / "fan"


def req(i, shall, src=("REQ-90", "REQ-90-A1"), **more):
    return {"id": i, "title": f"기록 {i}", "type": "functional", "priority": "must", "src": list(src), "when": "팬이 멈추면", "actor": "팬 제어기",
            "shall": shall, "why": "원인을 찾는다", "verify": {"method": "test", "criteria": "기록을 본다"}, **more}


def dec(i, choice, affects, **more):
    return {"id": i, "status": "승인", "by": "김", "level": 1, "topic": "보관", "question": "얼마나?", "choice": choice, "affects": affects, **more}


def found(tmp_path, answer="1번 30일, 2번 100개까지, 나머지 추천대로", reqs=None, decs=None, request=None, raw=None):
    root = tmp_path / "p"
    shutil.rmtree(root, ignore_errors=True)
    shutil.copytree(FAN, root)
    q = root / "sources" / "requests.yaml"
    rows = yaml.safe_load(q.read_text(encoding="utf-8"))
    rows["REQ-90"] = {"text": "팬이 멈추면 기록해 줘. 어제도 3번 멈췄어", "light": True}
    if answer:
        rows["REQ-90-A1"] = {"text": answer}
    rows.update(request or {})
    q.write_text(yaml.safe_dump(rows, allow_unicode=True), encoding="utf-8")
    reqs = reqs or [req("LOG-001", "기록을 30일 동안 보관해야 한다"), req("LOG-002", "기록을 100개까지 보관해야 한다")]
    decs = [dec("D-90", "30일 보관한다", ["LOG-001"]), dec("D-91", "100개까지 둔다", ["LOG-002"])] if decs is None else decs
    text = yaml.safe_dump({"spec": "LOG", "title": "기록", "status": "active", "purpose": "기록.", "requirements": reqs}, allow_unicode=True, sort_keys=False)
    (root / "specs" / "90.yaml").write_text(raw(text) if raw else text, encoding="utf-8")
    d = yaml.safe_load((root / "decisions.yaml").read_text(encoding="utf-8"))
    (root / "decisions.yaml").write_text(yaml.safe_dump({"decisions": d["decisions"] + decs}, allow_unicode=True), encoding="utf-8")
    p = Project(root)
    return {(i.level, i.code, i.where) for i in [*p.issues, *trace.wording(p), *light.check(p)]}


def test_documents_that_follow_the_answer_are_quiet(tmp_path):
    assert not found(tmp_path)
    # A day is 24 hours, and a recommendation that the person accepted is a source when a decision records it.
    assert not found(tmp_path, "모두 추천대로", [req("LOG-001", "기록을 24시간 동안 보관해야 한다")], [dec("D-90", "1일 보관한다", ["LOG-001"])])


def test_a_number_that_differs_from_the_answer_is_an_error(tmp_path):
    wrong = [req("LOG-001", "기록을 90일 동안 보관해야 한다"), req("LOG-002", "기록을 100개까지 보관해야 한다")]
    assert found(tmp_path, reqs=wrong) == {("error", "number-unsourced", "LOG-001"), ("error", "decision-unwritten", "D-90")}
    # Also when the decision was written down wrongly in the same way.
    both = [dec("D-90", "90일 보관한다", ["LOG-001"]), dec("D-91", "100개까지 둔다", ["LOG-002"])]
    assert found(tmp_path, reqs=wrong, decs=both) == {("error", "answer-unwritten", "REQ-90-A1")}


def test_an_answer_that_was_left_out_is_an_error(tmp_path):
    one, d = [req("LOG-001", "기록을 30일 동안 보관해야 한다")], [dec("D-90", "30일 보관한다", ["LOG-001"])]
    assert found(tmp_path, reqs=one, decs=d) == {("error", "answer-unwritten", "REQ-90-A1")}
    assert not found(tmp_path, reqs=one, decs=[*d, dec("D-91", "100개 한도는 이미 있는 저장소의 한도라 적지 않는다", [])])


def test_what_the_person_turned_down_need_not_be_written(tmp_path):
    one, d = [req("LOG-001", "기록을 30일 동안 보관해야 한다")], [dec("D-90", "90일이 아니라 30일 보관한다", ["LOG-001"])]
    assert not found(tmp_path, "90일 말고 30일", one, d)
    assert found(tmp_path, "90일 말고 40일", one, d) == {("error", "answer-unwritten", "REQ-90-A1")}


def test_approval_needs_an_answer_and_requirements_need_a_decision(tmp_path):
    one = [req("LOG-001", "멈춘 때를 기록해야 한다", ["REQ-90"])]
    assert found(tmp_path, None, one, [dec("D-90", "기록한다", ["LOG-001"])]) == {("error", "approval-unheard", "D-90")}
    assert not found(tmp_path, None, one, [dec("D-90", "기록한다", ["LOG-001"], status="확인 필요")])
    assert found(tmp_path, "모두 추천대로", [req("LOG-001", "멈춘 때를 기록해야 한다")], []) == {("warn", "light-undecided", "LOG-001")}


def test_a_sentence_about_a_proven_output_has_to_be_read_next_to_the_proof(tmp_path):
    against, d = [req("LOG-001", "`Fan`을 꺼야 한다")], dec("D-90", "끈다", ["LOG-001"])
    assert found(tmp_path, "모두 추천대로", against, [d]) == {("warn", "light-beside-proof", "LOG-001")}
    assert not found(tmp_path, "모두 추천대로", against, [{**d, "settles": ["LOG-001"]}])


def test_references_marks_and_repeated_keys(tmp_path):
    assert ("error", "ref-unknown", "LOG-001") in found(tmp_path, "응", [req("LOG-001", "LOG-099에 따라 기록해야 한다")], [])
    assert ("error", "ref-unknown", "LOG-001") not in found(tmp_path, "응", [req("LOG-001", "FAN-001에 따라 기록해야 한다")], [])
    assert ("error", "light-refined", "REQ-1") in found(tmp_path, request={"REQ-1": {"text": "x", "light": True}})
    twice = found(tmp_path, raw=lambda t: t.replace("  shall: 기록을 30일 동안 보관해야 한다\n", "  shall: 기록을 7일 동안 보관해야 한다\n  shall: 기록을 30일 동안 보관해야 한다\n"))
    assert [(lv, c) for lv, c, _ in twice] == [("error", "yaml-repeated")]


@pytest.mark.parametrize("text, what", [("90일", 1), ("90건", 1), ("90개", 1), ("90회", 1), ("90MB", 1), ("3개월", 1), ("100 일반 사용자", 0), ("2분의 1", 0), ("3회사", 0),
                                        ("2026년 3월 5일", 0), ("3번 항목", 0), ("밤 11시 59분", 1), ("3개월은 90일이 아니다", 2), ("12KiB", 1)])
def test_units(text, what):
    assert len(trace.unheard(text, "")) == what


def test_units_of_one_kind_are_compared():
    assert not trace.unheard("1주 안에 2MB, 1년", "7일, 2000KB, 12개월") and trace.unheard("2MiB", "2MB") == ["2MiB"]


def test_requests_are_read_once(tmp_path, monkeypatch):
    """Reading them for every requirement made the time grow with the square of the project."""
    found(tmp_path)
    real, seen = Project._yaml, []
    monkeypatch.setattr(Project, "_yaml", lambda self, f: seen.append(f.name) or real(self, f))
    p = Project(tmp_path / "p")
    assert all(not p.lightly(r) or i.startswith("LOG") for i, r in p.reqs.items())
    light.check(p), trace.analyse(p)
    assert seen.count("requests.yaml") == 1

"""Requests settled by reading and asking: accepted without a proof, and never shown as proved."""
import shutil
from pathlib import Path

import yaml

from speccontract import cli
from speccontract.model import Project

FAN = Path(__file__).parent.parent / "examples" / "fan"


def project(tmp_path, light, contracts=None):
    root = tmp_path / "p"
    shutil.copytree(FAN, root)
    q = root / "sources" / "requests.yaml"
    rows = yaml.safe_load(q.read_text(encoding="utf-8"))
    rows["REQ-90"] = {"date": "2026-01-02", "text": "팬이 멈추면 기록해 줘", **({"light": True} if light else {})}
    rows["REQ-90-A1"] = {"date": "2026-01-03", "text": "모두 추천대로"}
    q.write_text(yaml.safe_dump(rows, allow_unicode=True), encoding="utf-8")
    req = {"id": "LOG-001", "title": "멈춘 때의 기록", "type": "functional", "priority": "must", "src": ["REQ-90", "REQ-90-A1"], "when": "팬이 멈추면",
           "actor": next(iter(Project(FAN).actors)), "shall": "멈춘 때를 기록해야 한다", "why": "원인을 찾는다",
           "verify": {"method": "test", "criteria": "팬을 멈추면 기록이 하나 생긴다"}, **({"contracts": contracts} if contracts else {})}
    (root / "specs" / "90-log.yaml").write_text(yaml.safe_dump({"spec": "LOG", "title": "기록", "status": "active", "purpose": "기록을 정합니다.", "requirements": [req]}, allow_unicode=True), encoding="utf-8")
    return root


def codes(out):
    return {x.split()[1] for x in out.splitlines() if x.startswith("ERROR")}


def test_a_light_request_passes_and_says_that_nothing_was_proved(tmp_path, capsys):
    root = project(tmp_path, True)
    assert cli.main(["-C", str(root), "build"]) == 0, capsys.readouterr().out
    out = capsys.readouterr().out
    assert "compared by reading only, not proved: 1 requirement(s) of light requests, LOG-001" in out
    assert "증명하지 않고 읽어서만 기존 규칙과 비교한 요구사항 | 1" in (root / "docs" / "verification.md").read_text(encoding="utf-8")
    assert "읽어서만 비교했음" in (root / "docs" / "specs" / "LOG.md").read_text(encoding="utf-8")


def test_without_the_mark_everything_is_still_demanded(tmp_path, capsys):
    assert cli.main(["-C", str(project(tmp_path, False)), "build"]) == 1
    assert {"contract-missing", "goal-missing", "audit-missing"} <= codes(capsys.readouterr().out)


def test_a_contract_of_a_light_request_is_proved_and_reviewed(tmp_path, capsys):
    """The mark spares goals, audits and situations. It never spares a contract its proof and its review."""
    name = next(iter(Project(FAN).reqs))
    c = Project(FAN).reqs[name].raw["contracts"][0]
    root = project(tmp_path, True, [{"when": c.get("when", True), "then": f"not ({c['then']})"}])
    assert cli.main(["-C", str(root), "build"]) == 1
    got = codes(capsys.readouterr().out)
    assert {"conflict", "review-missing"} <= got
    assert not {"goal-missing", "audit-missing", "situation-missing"} & got


def test_read_prints_sentences_only(capsys):
    p = Project(FAN)
    spec, rid = p.specs[0], p.specs[0].reqs[0].id
    assert cli.main(["-C", str(FAN), "read", spec.id, rid]) == 0
    out = capsys.readouterr().out
    assert out.count(f"{rid} ") == 1 and all(r.id in out for r in spec.reqs) and "=>" not in out
    assert cli.main(["-C", str(FAN), "read", "NOPE-1"]) == 1

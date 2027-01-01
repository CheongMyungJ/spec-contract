"""What the solver could not compare, which rules a situation touches, and contradictions that a weaker contract made go away."""
import json

import pytest
import yaml

from speccontract import cli, reach, verify
from speccontract.expr import ExprError
from speccontract.model import Project

SIGNALS = {
    "cmd": {"t": ["None", "Write", "Read"], "owner": "host", "desc": "command"},
    "locked": {"t": "bool", "owner": "host", "desc": "device is locked"},
    "hot": {"t": "bool", "owner": "host", "desc": "device is hot"},
    "st": {"t": ["Idle", "Ok", "Denied", "Fault"], "owner": "dev", "cover": "default=Idle", "desc": "result"},
    "lamp": {"t": "bool", "owner": "dev", "cover": "hold", "init": False, "desc": "lamp"},
    "beep": {"t": "bool", "owner": "dev", "cover": "hold", "init": False, "desc": "beeper"},
}
OLD = [("O-1", "locked writes are denied", {"when": "cmd == 'Write' and locked", "then": "st == 'Denied'"}),
       ("O-2", "denied commands light the lamp", {"when": "st == 'Denied'", "then": "lamp"}),
       ("O-3", "hot reads fail", {"when": "cmd == 'Read' and hot", "raises": "Fault"}),
       ("O-4", "locked reads are denied", {"when": "cmd == 'Read' and locked", "raises": "Denied"})]
ALWAYS = {"when": "cmd == 'Write'", "then": "st == 'Ok'"}


def project(root, new, decisions=()):
    for d in ("dictionary", "specs", "sources"):
        (root / d).mkdir(parents=True, exist_ok=True)
    put = lambda f, x: (root / f).write_text(yaml.safe_dump(x, allow_unicode=True), encoding="utf-8")
    put("project.yaml", {"order": ["host", "dev"], "actors": {"Dev": ["dev"], "Host": ["host"]}, "arbiter": "st", "arbiter_success": "Ok"})
    put("dictionary/d.yaml", {"signals": SIGNALS})
    put("sources/requests.yaml", {"REQ-1": {"text": "old"}, "REQ-2": {"text": "a write never fails"}})
    put("decisions.yaml", {"decisions": list(decisions)})
    row = lambda i, t, c, s: {"id": i, "title": t, "actor": "Dev", "priority": "must", "src": [s], **({"contracts": [c]} if c else {"noncontract": "taste"})}
    put("specs/old.yaml", {"spec": "OLD", "status": "active", "requirements": [row(i, t, c, "REQ-1") for i, t, c in OLD]})
    put("specs/new.yaml", {"spec": "NEW", "status": "active", "requirements": [row(f"N-{n}", "new", c, "REQ-2") for n, c in enumerate(new, 1)]})
    p = Project(root)
    assert not [i for i in p.issues if i.level == "error"], p.issues
    return p


def test_when_asks_the_solver_not_the_words(tmp_path):
    p = project(tmp_path, [ALWAYS])
    found = reach.when(p, "cmd == 'Read'")
    assert found["refuse"] == {"Fault": ["O-3"], "Denied": ["O-4"]}
    assert found["react"] == {"Denied": ["O-2"]}
    assert "O-1" not in found["apply"]                                  # speaks about the same signal, but never applies to a read
    assert reach.when(p, "cmd == 'Read' and not hot")["refuse"] == {"Denied": ["O-4"]}
    text = reach.show_when(p, found)
    assert "can end with Denied:\n  O-4 locked reads are denied" in text
    with pytest.raises(ExprError):
        reach.when(p, "cmd == 'Read' and cmd == 'Write'")
    with pytest.raises(ExprError):
        reach.when(p, "nonsense > 3")


def test_requirements_that_nothing_was_compared_with(tmp_path):
    new = [ALWAYS, None, {"when": "hot", "then": "beep"}]
    assert reach.unchecked(project(tmp_path, new)) == {"sentence": ["N-2"], "apart": ["N-3"]}
    told = [{"id": "D-1", "status": "승인", "by": "me", "topic": "t", "question": "q", "choice": "c", "affects": ["N-2"], "settles": ["N-2", "N-3"]}]
    assert reach.unchecked(project(tmp_path, new, told)) == {"sentence": [], "apart": []}


def check(p):
    res = verify.verify(p, jobs=1)
    log = reach.Conflicts(p)
    log.update(res)
    log.save()
    return [(r["id"], r["weaker"]) for r in log.weakened()], {i.code for i in verify.issues(res) if i.level == "error"}


def test_a_contradiction_does_not_go_away_unseen(tmp_path):
    weak, codes = check(project(tmp_path, [ALWAYS]))
    assert "conflict" in codes and not weak                              # still reported: nothing to add
    row = json.loads((tmp_path / "proof/conflicts.json").read_text(encoding="utf-8"))
    assert [set(r["clauses"]) for r in row] == [{"O-1/C1", "N-1/C1"}]
    narrow = {"when": "cmd == 'Write' and not locked", "then": "st == 'Ok'"}
    weak, codes = check(project(tmp_path, [narrow]))
    assert weak == [("CF-1", ["N-1/C1"])] and "conflict" not in codes
    assert check(project(tmp_path, [{"when": "not locked and cmd == 'Write'", "then": "st == 'Ok'"}]))[0]
    told = {"id": "D-1", "status": "승인", "by": "me", "topic": "t", "question": "q", "choice": "locked wins", "affects": ["N-1"], "settles": ["CF-1"]}
    assert not check(project(tmp_path, [narrow], [told]))[0]


def test_rewriting_without_demanding_less_is_not_reported(tmp_path):
    check(project(tmp_path, [ALWAYS]))
    p = project(tmp_path, [{"when": "not (cmd != 'Write')", "then": "st == 'Ok'"}])
    weak, codes = check(p)
    assert not weak and "conflict" in codes
    assert len(json.loads((tmp_path / "proof/conflicts.json").read_text(encoding="utf-8"))) == 1


def test_commands(tmp_path, capsys):
    project(tmp_path, [None, ALWAYS])
    run = lambda *a: (cli.main(["-C", str(tmp_path), *a]), capsys.readouterr().out)
    assert "## OLD  (ids: O-…)\n-1 locked writes are denied" in run("index")[1]         # the chapter is written once
    assert "NEW" not in run("index", "OLD")[1]
    assert "O-1" in run("when", "cmd == 'Write'")[1]
    assert run("when", "cmd ==")[0] == 1
    code, out = run("explain", "O-1", "N-1")
    assert code == 0 and "device is locked" in out and "the solver does not know this rule" in out
    assert run("explain", "X-1")[0] == 1
    code, out = run("check")
    assert code == 1 and "only a sentence: N-1" in out


def test_a_situation_can_be_named_by_values(tmp_path, capsys):
    p = project(tmp_path, [ALWAYS])
    assert reach.situations(p, "Read") == ["cmd == 'Read'"] and reach.situations(p, "locked") == ["locked"]
    assert reach.situations(p, "cmd == 'Read' and hot") == ["cmd == 'Read' and hot"]
    with pytest.raises(ExprError, match="did you mean Read"):
        reach.situations(p, "Rea")
    with pytest.raises(ExprError):
        reach.situations(p, "Denied")                                    # a result of the device is not a situation to ask about
    assert cli.main(["-C", str(tmp_path), "when", "Read", "Read+Write"]) == 1          # one command cannot be both
    assert cli.main(["-C", str(tmp_path), "when", "Read", "Write"]) == 0
    out = capsys.readouterr().out
    assert "can end with Denied:\n  O-4 locked reads are denied" in out and "# cmd == 'Write'\ncan apply:" in out


def test_a_name_that_two_signals_take_is_answered_for_both(tmp_path, capsys, monkeypatch):
    monkeypatch.setitem(SIGNALS, "access", {"t": ["Read", "Write"], "owner": "host", "desc": "access of a register"})
    p = project(tmp_path, [ALWAYS, {"when": "access == 'Write'", "then": "beep"}])
    assert set(reach.situations(p, "Write")) == {"cmd == 'Write'", "access == 'Write'"}
    assert cli.main(["-C", str(tmp_path), "when", "Write"]) == 0
    out = capsys.readouterr().out
    assert "# cmd == 'Write'" in out and "# access == 'Write'" in out and "N-2" in out.split("# access")[1].split("# cmd")[0]


def test_long_lists_come_in_pages_that_lose_nothing(tmp_path, capsys, monkeypatch):
    project(tmp_path, [ALWAYS, None])
    monkeypatch.setattr(cli, "PAGE", 120)
    run = lambda *a: (cli.main(["-C", str(tmp_path), *a]), capsys.readouterr().out)[1]
    first = run("index")
    assert first.startswith("page 1 of 2: the rest is `specc index --page 2`")
    assert "## NEW" in first + run("index", "--page", "2") and "## OLD" in first + run("index", "--page", "2")
    assert cli.main(["-C", str(tmp_path), "index", "--page", "9"]) == 1
    capsys.readouterr()
    ids = ["O-1", "O-2", "O-3", "O-4"]
    n = int(run("read", *ids).splitlines()[0].split(" of ")[1].split(":")[0])
    assert n > 1
    parts = "".join(run("read", *ids, "--page", str(i)) for i in range(1, n + 1))
    assert [x for x in parts.splitlines() if not x.startswith("page ")] == run("read", *ids, "--all").splitlines()

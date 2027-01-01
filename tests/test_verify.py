"""Each check is exercised with a defect that it must find and a repair that it must accept."""
import copy
import json
import random
import re
import shutil
from pathlib import Path

import pytest
import yaml

from speccontract import cli, ears, trace, verify
from speccontract.model import Project

ROOT = Path(__file__).parent.parent
BASE = {"order": ["config", "host", "dev"], "constant_owners": ["config"], "actors": {"Dev": ["config", "dev"], "Host": ["host"]},
        "units": ["ms"], "arbiter": "st"}
SIGNALS = {
    "cap": {"t": "0..10", "owner": "config", "desc": "capability"},
    "go": {"t": "bool", "owner": "host", "desc": "start request"},
    "n": {"t": "0..100", "owner": "host", "desc": "size"},
    "out": {"t": "bool", "owner": "dev", "cover": "hold", "init": False, "desc": "running"},
    "lvl": {"t": "0..20", "owner": "dev", "cover": "hold", "init": 0, "desc": "level"},
    "st": {"t": ["Ok", "Big", "Odd"], "owner": "dev", "cover": "total", "desc": "status"},
}


def build(tmp_path, contracts, props=(), signals=None, actors=None, extra=None):
    """contracts: list of (actor, contract dict); returns (error codes, all issues, result)."""
    root = tmp_path / "p"
    shutil.rmtree(root, ignore_errors=True)
    for d in ("dictionary", "specs"):
        (root / d).mkdir(parents=True)
    (root / "project.yaml").write_text(yaml.safe_dump(BASE))
    sig = {**copy.deepcopy(SIGNALS), **(signals or {})}
    text = yaml.safe_dump([c for _, c in contracts] + [dict(p) for p in props])
    sig = {k: v for k, v in sig.items() if re.search(rf"\b{k}\b", text) or (signals and k in signals)}
    (root / "dictionary" / "d.yaml").write_text(yaml.safe_dump({"signals": sig}))
    reqs = [{"id": f"T-{i}", "actor": a, "priority": (extra or {}).get(i, "must"), "contracts": [c]} for i, (a, c) in enumerate(contracts, 1)]
    (root / "specs" / "s.yaml").write_text(yaml.safe_dump({"spec": "S", "status": "active", "requirements": reqs, "properties": list(props)}))
    p = Project(root)
    r = verify.verify(p, jobs=1)
    iss = p.issues + verify.structural(p) + verify.issues(r)
    return {i.code for i in iss if i.level == "error"}, iss, r


D, H = "Dev", "Host"


def test_conflict_needs_realizability_not_satisfiability(tmp_path):
    codes, iss, _ = build(tmp_path, [(D, {"when": "n > 80", "then": "out"}), (D, {"when": "go", "then": "not out"})])
    assert codes == {"conflict"}
    assert "T-1/C1 + T-2/C1" in {i.where for i in iss}
    assert not build(tmp_path, [(D, {"when": "n > 80 and not go", "then": "out"}), (D, {"when": "go", "then": "not out"})])[0]


def test_many_independent_outputs_and_packed_fields(tmp_path):
    """A status word built from 14 independent flags has 2^14 cases; the proof must not walk through them."""
    def status_word(n, *more):
        sig = {f"f{i}": {"t": "bool", "owner": "dev", "cover": "total", "desc": "flag"} for i in range(n)}
        sig |= {f"g{i}": {"t": "bool", "owner": "host", "desc": "cause"} for i in range(n)}
        sig |= {"word": {"t": "0..0xFFFFFFFF", "owner": "dev", "cover": "total", "desc": "status word"}, "grp": {"t": "0..999", "owner": "config", "desc": "group"}}
        bits = " + ".join(f"({1 << i} if f{i} else 0)" for i in range(n))
        cs = [(D, {"then": f"f{i} == g{i}"}) for i in range(n)] + [(D, {"then": f"word % 65536 == {bits}"}), (D, {"then": "word // 65536 == grp"})]
        return build(tmp_path, [*cs, *more], signals=sig)[0]
    assert not status_word(14)
    assert status_word(4, (D, {"when": "g3 and go", "then": "word % 16 < 8"})) == {"conflict"}


def test_success_code_never_excuses_an_error(tmp_path, monkeypatch):
    """An error that applies must be reported even if another requirement says the command succeeds."""
    cs = [(D, {"when": "go and n > 80", "raises": "Big"}), (D, {"when": "go", "raises": "Ok"}), (D, {"when": "not go", "then": "st == 'Ok'"}),
          (D, {"when": "go and n > 90", "then": "st == 'Ok'"})]
    assert not build(tmp_path, cs)[0]                             # without the setting `Ok` is a code like any other
    monkeypatch.setitem(BASE, "arbiter_success", "Ok")
    assert build(tmp_path, cs)[0] == {"conflict"}
    assert not build(tmp_path, cs[:3])[0]


def test_three_way_conflict_without_pairwise_conflict(tmp_path):
    three = [(D, {"when": "go", "then": "lvl >= 5 or out"}), (D, {"when": "n > 50", "then": "lvl < 5"}), (D, {"when": "n > 60", "then": "not out"})]
    codes, iss, r = build(tmp_path, three)
    assert codes == {"conflict"}
    assert r["components"][0]["conflicts"][0]["clauses"] == ["T-1/C1", "T-2/C1", "T-3/C1"]
    assert not build(tmp_path, three[:2])[0]


def test_all_independent_conflicts_are_listed(tmp_path):
    _, _, r = build(tmp_path, [(D, {"when": "n == 1", "then": "out"}), (D, {"when": "n <= 2", "then": "not out"}), (D, {"when": "n == 2", "then": "out"})])
    assert sum(len(c["conflicts"]) for c in r["components"]) == 2


def test_incomplete_total_output(tmp_path):
    a = [(D, {"when": "n > 50", "then": "st == 'Big'"}), (D, {"when": "n < 50", "then": "st == 'Ok'"})]
    codes, iss, _ = build(tmp_path, a)
    assert codes == {"incomplete"} and any("n=50" in i.msg for i in iss)
    a[1][1]["when"] = "n <= 50"
    assert not build(tmp_path, a)[0]


def test_vacuous_tautology_duplicate_unused(tmp_path):
    assert "vacuous" in build(tmp_path, [(D, {"when": "n > 90 and n < 10", "then": "out"}), (D, {"when": "go", "then": "out"})])[0]
    assert "tautology" in build(tmp_path, [(D, {"when": "go", "then": "lvl >= 0"})])[0]
    assert "duplicate" in build(tmp_path, [(D, {"when": "go", "then": "out"}), (D, {"when": "go", "then": "out"})])[0]
    assert "signal-unused" in build(tmp_path, [(D, {"when": "go", "then": "out"})], signals={"spare": {"t": "bool", "owner": "host", "desc": "x"}})[0]


def test_implied_contract_is_reported(tmp_path):
    codes, iss, _ = build(tmp_path, [(D, {"when": "n > 10", "then": "out"}), (D, {"when": "n > 20", "then": "out"})])
    assert not codes and [i.where for i in iss if i.code == "implied"] == ["T-2/C1"]


def test_actor_and_causality(tmp_path):
    assert "contract-owner" in build(tmp_path, [(H, {"then": "out"})])[0]
    # "The host may go only when out": judged as the host's own action, so it still may not look at a later signal.
    assert "contract-causality" in build(tmp_path, [(H, {"when": "go", "then": "out"})])[0]
    assert "contract-causality" in build(tmp_path, [(H, {"when": "out", "then": "not go"})])[0]
    assert not build(tmp_path, [(H, {"when": "pre(out)", "then": "not go"}), (D, {"when": "go", "then": "out"})])[0]


def test_conditional_proof_names_the_host_obligation(tmp_path):
    base = [(D, {"when": "n > 80", "then": "out"}), (D, {"when": "go", "then": "not out"})]
    codes, _, r = build(tmp_path, base + [(H, {"when": "n > 80", "then": "not go"})])
    dev = [c for c in r["components"] if c["party"] == "dev"][0]
    assert not codes and dev["verdict"] == "conditional" and dev["assumes"] == ["T-3/C1"]
    # A recommendation to the host is not something the device may rely on.
    assert "conflict" in build(tmp_path, base + [(H, {"when": "n > 80", "then": "not go"})], extra={3: "should"})[0]


def test_fresh_proof_confirms_the_recorded_assumptions(tmp_path):
    # Either duty of the host is enough, so two machines may name different ones. The recorded one is tried first.
    base = [(D, {"when": "n > 80", "then": "out"}), (D, {"when": "go", "then": "not out"}),
            (H, {"when": "n > 80", "then": "not go"}), (H, {"when": "n > 70", "then": "not go"}), (H, {"when": "n < 10", "then": "go"})]
    build(tmp_path, base)
    root = tmp_path / "p"
    ledger = root / "proof" / "ledger.json"

    def again(assumes):
        p = Project(root)
        verify.save(p, verify.verify(p, jobs=1))
        d = json.loads(ledger.read_text())
        for c in d["components"]:
            if c["party"] == "dev":
                c.update(assumes=assumes, verdict="conditional")
        ledger.write_text(json.dumps(d))
        dev = [c for c in verify.verify(Project(root), jobs=1, fresh=True)["components"] if c["party"] == "dev"][0]
        assert dev["verdict"] == "conditional" and "cached" not in dev
        return dev["assumes"]
    assert again(["T-3/C1"]) == ["T-3/C1"] and again(["T-4/C1"]) == ["T-4/C1"]
    # A list that proves nothing, or names what does not exist, changes nothing.
    assert again(["T-5/C1"]) in (["T-3/C1"], ["T-4/C1"]) and again(["T-9/C1"]) in (["T-3/C1"], ["T-4/C1"])


def test_axioms_are_assumed_and_cannot_touch_outputs(tmp_path):
    root = tmp_path / "p"
    base = [(D, {"when": "n > 80", "then": "out"}), (D, {"when": "go", "then": "not out"})]
    assert "conflict" in build(tmp_path, base)[0]
    f = root / "dictionary/d.yaml"
    d = yaml.safe_load(f.read_text())
    for expr, expect in (("implies(n > 80, not go)", set()), ("not go and n > 80", {"vacuous"}), ("not out", {"axiom-owner", "conflict"}),
                         ("n > 80 and n < 10", {"conflict", "vacuous"})):
        d["axioms"] = [{"id": "AX1", "expr": expr, "desc": "x"}]
        f.write_text(yaml.safe_dump(d))
        p = Project(root)
        got = {i.code for i in p.issues + verify.issues(verify.verify(p, jobs=1)) if i.level == "error"}
        assert got == expect, expr


def test_history_assumption_cannot_hide_a_contradiction(tmp_path):
    # "It held one step earlier" must not make a contradiction that is always present look proved.
    assert "conflict" in build(tmp_path, [(D, {"then": "out"}), (D, {"then": "not out"})])[0]
    assert "conflict" in build(tmp_path, [(D, {"when": "cap == 5", "then": "out"}), (D, {"when": "cap >= 5", "then": "not out"})])[0]


def test_history_assumption_is_an_induction(tmp_path):
    # lvl may only grow and is capped at 5: fine if it starts at 0, impossible if it starts at 9.
    a = [(D, {"then": "lvl >= pre(lvl)"}), (D, {"then": "lvl <= 5"})]
    codes, _, r = build(tmp_path, a)
    assert not codes and r["components"][0]["verdict"] == "conditional" and r["components"][0]["assumes"] == ["T-2/C1@pre"]
    bad = {"lvl": {**SIGNALS["lvl"], "init": 9}}
    assert "conflict" in build(tmp_path, a, signals=bad)[0]


def test_a_start_is_chosen_only_where_nothing_is_declared(tmp_path):
    # Without an initial value the maker chooses one that already satisfies the contracts, here at most 5.
    a = [(D, {"then": "lvl >= pre(lvl)"}), (D, {"then": "lvl <= 5"})]
    free = {"lvl": {k: v for k, v in SIGNALS["lvl"].items() if k != "init"}}
    codes, _, r = build(tmp_path, a, signals=free)
    assert not codes and r["components"][0]["start"] == ["T-2/C1"] and r["start"]["verdict"] == "proved" and r["start"]["cvc5"] == "unsat"
    # A level that may never fall cannot follow the surroundings both ways, wherever it starts.
    b = [(D, {"then": "lvl >= pre(lvl)"}), (D, {"when": "n > 50", "then": "lvl <= 5"}), (D, {"when": "n <= 50", "then": "lvl >= 6"})]
    assert "conflict" in build(tmp_path, b, signals=free)[0]


def test_proofs_share_one_start(tmp_path):
    from speccontract.model import Project
    a = [(D, {"then": "lvl <= 5"}), (D, {"then": "implies(out, lvl >= 3)"})]
    build(tmp_path, a)
    m = verify.Model(Project(tmp_path / "p"))
    assert verify.prove_start(m, ["T-1/C1", "T-2/C1"])["verdict"] == "proved"
    m.p.signals["lvl"].init, m.p.signals["out"].init = 2, True
    bad = verify.prove_start(m, ["T-1/C1", "T-2/C1"])
    assert bad["verdict"] == "conflict" and "T-2/C1" in bad["conflicts"][0]["clauses"]


def test_error_arbitration(tmp_path):
    a = [(D, {"when": "n > 50", "raises": "Big"}), (D, {"when": "n % 2 == 1", "raises": "Odd"}), (D, {"when": "n <= 50 and n % 2 == 0", "then": "st == 'Ok'"})]
    assert not build(tmp_path, a)[0]
    a[2][1]["when"] = "n <= 60 and n % 2 == 0"
    assert "conflict" in build(tmp_path, a)[0]


def test_permission(tmp_path):
    a = [(D, {"when": "go", "then": "out"}), (D, {"when": "go", "may": "not out"})]
    assert "permission-blocked" in build(tmp_path, a)[0]
    a[1][1]["when"] = "n > 5"
    assert not build(tmp_path, a)[0]


def test_properties(tmp_path):
    a = [(D, {"when": "go", "then": "lvl == min(pre(lvl) + 1, 10)"}), (D, {"when": "not go", "then": "lvl == 0"})]
    ok = {"id": "P1", "expr": "lvl <= 10"}
    assert not build(tmp_path, a, [ok])[0]
    assert "property-violated" in build(tmp_path, a, [{"id": "P1", "expr": "lvl <= 1"}])[0]


def test_property_that_needs_deeper_induction(tmp_path):
    a = [(D, {"then": "out == (not pre(out))"}), (D, {"when": "pre(out)", "then": "lvl == pre(lvl)"}), (D, {"when": "not pre(out)", "then": "lvl == 3"})]
    codes, iss, r = build(tmp_path, a, [{"id": "P1", "expr": "implies(not out, lvl == 3 or lvl == 0)"}])
    assert not codes and r["properties"][0]["k"] >= 2


def test_second_solver_agrees_and_replay_is_clean(tmp_path):
    _, _, r = build(tmp_path, [(D, {"when": "n > 50", "then": "lvl == n // 10"}), (D, {"when": "n <= 50", "then": "lvl == n % 7"})])
    for c in r["components"]:
        assert c["solvers"] == {"z3": "unsat", "cvc5": "unsat"} and c["replay"]["mismatches"] == 0


@pytest.mark.parametrize("name", ["fan", "account"])
def test_examples_pass(name):
    assert cli.main(["-C", str(ROOT / "examples" / name), "--jobs", "1", "gate", "--fresh", "--verify-docs"]) == 0


def test_conflict_fixture_fails():
    assert cli.main(["-C", str(ROOT / "tests/fixtures/fan_conflict"), "--jobs", "1", "gate", "--fresh", "--no-review"]) == 1


MUTANTS = [
    ("while: 온도 센서가 유효한 값을 보고하는 동안\n    when: \"`Temp`가 `TempLimit`보다", "while: 온도 센서가 유효한 값을 보고하는 동안\n    when: \"`Temp`가 `TempLimit`보다", None),
    ("Temp <= TempLimit - 10, then: not Fan", "Temp <= TempLimit + 10, then: not Fan", "conflict"),
    ("SensorOk and Service, then: not Fault", "Service, then: not Fault", "conflict"),
    ("DebounceTime + DriveTime <= 100", "DebounceTime + DriveTime <= 900", "tautology"),
    ("not SensorOk, then: Fan", "not SensorOk, then: Temp > 3", "contract-owner"),
    ("DebounceTime + DriveTime <= 100", "DebounceTime + Batt <= 100", "contract-expr"),
    ("켜야 한다", "적절히 켜야 한다", "vague"),
    ("켜야 한다", "켠다", "ears-modal"),
    ("SensorOk and Service, then: not Fault", "SensorOk and Service, may: not Fault", "contract-modal"),
    ("src: [REQ-3]", "src: [REQ-9]", "trace-missing"),
]


@pytest.mark.parametrize("old,new,code", MUTANTS)
def test_injected_defects_are_caught(tmp_path, old, new, code):
    root = tmp_path / "fan"
    shutil.copytree(ROOT / "examples/fan", root, ignore=shutil.ignore_patterns("proof", "docs"))
    f = root / "specs/fan.yaml"
    text = f.read_text()
    assert old in text
    f.write_text(text.replace(old, new, 1))
    p = Project(root)
    r = verify.verify(p, jobs=1)
    codes = {i.code for i in p.issues + ears.lint(p) + verify.structural(p) + verify.issues(r) + trace.analyse(p)[1] if i.level == "error"}
    assert (code in codes) if code else not codes


def test_a_property_is_proved_again_only_when_something_it_reads_has_changed(tmp_path, monkeypatch):
    root = tmp_path / "p"
    signals, both = root / "dictionary" / "d.yaml", [(D, {"when": "go", "then": "out"}), (D, {"when": "not go", "then": "not out"})]
    props = [{"id": "Q-1", "expr": "implies(go, out)", "text": "t"}, {"id": "Q-2", "expr": "lvl <= 5", "text": "t"}]
    level = (D, {"then": "lvl == 3"})
    assert not build(tmp_path, [*both, level], props=props)[0]
    ran, prove = [], verify.prove_property
    monkeypatch.setattr(verify, "prove_property", lambda m, q, *a: ran.append(q["id"]) or prove(m, q, *a))

    def again():
        ran.clear()
        p = Project(root)
        res = verify.verify(p, jobs=1)
        verify.save(p, res)
        assert [q["verdict"] for q in res["properties"]] == ["proved", "proved"]
        return ran[:]
    assert again() == ["Q-1", "Q-2"]
    first = json.loads((root / "proof" / "ledger.json").read_text())["properties"]
    assert again() == [] and json.loads((root / "proof" / "ledger.json").read_text())["properties"] == first

    def change(path, a, b):
        text = path.read_text()
        assert text.count(a) == 1
        path.write_text(text.replace(a, b))
    change(root / "specs" / "s.yaml", "lvl == 3", "lvl == 4")
    assert again() == ["Q-2"]                       # only its contracts changed
    change(root / "specs" / "s.yaml", "lvl <= 5", "lvl <= 6")
    assert again() == ["Q-2"]                       # the property itself changed
    change(signals, "t: 0..20", "t: 0..19")
    assert again() == ["Q-2"]                       # a range that it relies on changed
    assert verify.verify(Project(root), jobs=1, fresh=True) and ran == ["Q-2", "Q-1", "Q-2"]
    change(root / "specs" / "s.yaml", "lvl == 4", "lvl == 9")
    assert [q["verdict"] for q in verify.verify(Project(root), jobs=1)["properties"]] == ["proved", "violated"]


def test_cache_reuses_only_unchanged_components(tmp_path):
    root = tmp_path / "fan"
    shutil.copytree(ROOT / "examples/fan", root, ignore=shutil.ignore_patterns("proof", "docs"))
    p = Project(root)
    verify.save(p, verify.verify(p, jobs=1))
    assert verify.verify(Project(root), jobs=1)["reused"] == 3
    f = root / "specs/fan.yaml"
    f.write_text(f.read_text().replace("Batt < 10", "Batt < 20"))
    assert verify.verify(Project(root), jobs=1)["reused"] == 2


def test_superseded_spec_is_ignored(tmp_path):
    root = tmp_path / "fan"
    shutil.copytree(ROOT / "examples/fan", root, ignore=shutil.ignore_patterns("proof", "docs"))
    new = yaml.safe_load((root / "specs/fan.yaml").read_text())
    new.update(spec="FAN-CTRL-2", supersedes=["FAN-CTRL"])
    for r in new["requirements"]:
        r["id"] = r["id"].replace("FAN-", "FAN2-")
    (root / "specs/fan2.yaml").write_text(yaml.safe_dump(new, allow_unicode=True))
    assert "spec-superseded" in {i.code for i in Project(root).issues}
    f = root / "specs/fan.yaml"
    f.write_text(f.read_text().replace("status: active", "status: superseded"))
    assert [(i.code, i.where) for i in Project(root).issues] == [("decision-ref", "D-001")]      # a decision has to follow to the new Spec
    d = root / "decisions.yaml"
    d.write_text(d.read_text(encoding="utf-8").replace("FAN-007", "FAN2-007"), encoding="utf-8")
    p = Project(root)
    assert not p.issues and len(p.reqs) == 7


def test_review_is_bound_to_content(tmp_path):
    root = tmp_path / "fan"
    shutil.copytree(ROOT / "examples/fan", root, ignore=shutil.ignore_patterns("proof", "docs", "reviews"))
    p = Project(root)
    (root / "reviews").mkdir()
    (root / "reviews/r.yaml").write_text(yaml.safe_dump({i: {"digest": p.digest(i), "verdict": "match"} for i in [*p.reqs, *p.aims()]}))
    assert not trace.reviews(p)[1]
    f = root / "specs/fan.yaml"
    f.write_text(f.read_text().replace("Batt < 10", "Batt < 20"))
    assert [(i.where, i.code) for i in trace.reviews(Project(root))[1]] == [("FAN-002", "review-stale"), ("FAN-P3", "review-stale")]
    f.write_text(f.read_text().replace("Batt < 20", "Batt < 10"))
    assert not trace.reviews(Project(root))[1]
    d = next((root / "dictionary").glob("*.yaml"))               # the meaning of a signal is part of what was reviewed
    d.write_text(d.read_text().replace("배터리", "보조 배터리"))
    assert {i.code for i in trace.reviews(Project(root))[1]} == {"review-stale"}


def test_second_solver_is_stopped_from_outside():
    from speccontract import second
    q = "(declare-const x Int)(assert {})(check-sat)"
    assert second.check(q.format("(forall ((y Int)) (not (= y x)))")) == "unsat"
    assert second.check(q.format("(> x 1)")) == "sat"
    cubes = "(declare-const y Int)(declare-const z Int)(assert (= 42 (+ (* x x x) (* y y y) (* z z z))))"
    assert second._ask("(declare-const x Int)" + cubes + "(check-sat)", {}, 60, grace=-59.7) == "unknown"
    assert second._helper is None                              # stopped, although its own limit was a minute
    assert second.check(q.format("(> x 1)")) == "sat"          # a new helper takes over


def test_free_action_cannot_be_used_to_escape_an_obligation(tmp_path):
    host = {"go": {"t": "bool", "owner": "host", "desc": "start"}, "x": {"t": "bool", "owner": "host", "desc": "a"}}
    cs = [(H, {"when": "go", "then": "x"}), (H, {"when": "go and cap > 3", "then": "not x"})]
    assert "conflict" not in build(tmp_path, cs, signals=host)[0]          # the host could simply never start
    act = {**host, "go": {**host["go"], "action": True}}
    assert "conflict" in build(tmp_path, cs, signals=act)[0]
    # Forbidding the action in that situation resolves it, because only legal actions count.
    assert "conflict" not in build(tmp_path, cs + [(H, {"when": "cap > 3", "then": "not go"})], signals=act)[0]
    assert "blocked" in build(tmp_path, cs + [(H, {"when": "cap > 3", "then": "not go"})], signals=act)[0] or \
        "vacuous" in build(tmp_path, cs + [(H, {"when": "cap > 3", "then": "not go"})], signals=act)[0]


def test_condition_ruled_out_by_other_contracts_is_reported(tmp_path):
    cs = [(D, {"when": "go", "then": "lvl < 5"}), (D, {"when": "lvl > 10 and go", "then": "out"})]
    assert "blocked" in build(tmp_path, cs)[0]


def test_output_of_the_developed_party_cannot_be_an_action(tmp_path):
    assert "signal-action" in build(tmp_path, [(D, {"when": "go", "then": "out"})], signals={"out": {**SIGNALS["out"], "action": True}})[0]


def test_alignment_to_a_power_of_two_is_decided_quickly(tmp_path):
    import time
    sig = {"e": {"t": "0..15", "owner": "host", "desc": "exponent"}, "a": {"t": "0..0xFFFFFFFFFFFFFFFF", "owner": "host", "desc": "address"},
           "b": {"t": "0..0xFFFFFFFFFFFFFFFF", "owner": "host", "desc": "address"}}
    cs = [(H, {"then": "a % pow2(12 + e) == 0 and b % pow2(12 + e) == 0"}), (H, {"then": "e >= cap and a > b"})]
    t = time.time()
    codes, _, r = build(tmp_path, cs, signals=sig)
    assert not codes and r["components"][0]["solvers"] == {"z3": "unsat", "cvc5": "unsat"} and time.time() - t < 20


def test_decisions_and_exclusions_may_be_split_into_folders(tmp_path):
    build(tmp_path, [(D, {"when": "go", "then": "out"})])
    root = tmp_path / "p"
    (root / "decisions").mkdir()
    (root / "sources/exclusions").mkdir(parents=True)
    (root / "decisions.yaml").write_text(yaml.safe_dump({"decisions": [{"id": "D-1", "topic": "t", "question": "q", "choice": "c", "status": "s", "affects": ["T-1"]}]}))
    (root / "decisions/a.yaml").write_text(yaml.safe_dump({"decisions": [{"id": "D-1", "topic": "t", "question": "q", "status": "s", "affects": ["T-9"]}]}))
    (root / "sources/exclusions.yaml").write_text("S1: {reason: definition}\n")
    (root / "sources/exclusions/a.yaml").write_text("S1: {reason: heading}\nS2: {reason: heading}\n")
    p = Project(root)
    assert set(p.exclusions()) == {"S1", "S2"}
    assert {i.code for i in p.issues} >= {"decision-dup", "decision-field", "decision-ref", "entry-dup"}


def test_text_cut_at_a_comma_is_reported(tmp_path):
    build(tmp_path, [(D, {"when": "go", "then": "out"})])
    root = tmp_path / "p"
    assert "field-unknown" not in {i.code for i in Project(root).issues}
    (root / "sources").mkdir(exist_ok=True)
    (root / "sources/exclusions.yaml").write_text("S1: {reason: definition, note: first half, second half}\n")
    (root / "decisions.yaml").write_text("decisions:\n- {id: D-1, topic: t, question: q, choice: yes, and more, status: s, affects: [T-1]}\n")
    assert [i.where for i in Project(root).issues if i.code == "field-unknown"] == ["D-1", "S1"]


def test_outputs_that_must_be_equal_do_not_need_one_witness_per_value(tmp_path):
    sig = {"a": {"t": "0..65535", "owner": "dev", "cover": "hold", "init": 0, "desc": "granted"},
           "b": {"t": "0..65535", "owner": "dev", "cover": "free", "why": "w", "desc": "reported"}, "n": {**SIGNALS["n"], "t": "0..65535"}}
    cs = [(D, {"when": "go", "then": "a == b"}), (D, {"when": "cap > 3", "then": "a >= 2 or out"}), (D, {"when": "go and n > 7", "then": "a != n"})]
    codes, _, r = build(tmp_path, cs, signals=sig)
    assert not codes and all(c["solvers"] == {"z3": "unsat", "cvc5": "unsat"} for c in r["components"])


def test_error_condition_on_a_current_output_is_circular_and_does_not_disturb_other_errors(tmp_path):
    ok = [(D, {"when": "n > 50", "raises": "Big"}), (D, {"when": "n <= 50", "then": "st == 'Ok'"}), (D, {"when": "go", "then": "lvl == n % 20"})]
    assert not build(tmp_path, ok)[0]
    bad = ok + [(D, {"when": "lvl > 3 and n > 50", "raises": "Odd"})]
    assert build(tmp_path, bad)[0] == {"raise-circular"}
    assert not build(tmp_path, ok + [(D, {"when": "pre(lvl) > 3 and n > 50", "raises": "Odd"})])[0]


def test_source_audit_demands_a_carrier_for_every_duty(tmp_path):
    root = tmp_path / "p"
    shutil.copytree(ROOT / "examples/fan", root, ignore=shutil.ignore_patterns("proof", "docs", "audits"))

    def codes(rows=None):
        if rows is not None:
            (tmp_path / "a.yaml").write_text(yaml.safe_dump(rows, allow_unicode=True))
            assert cli.main(["-C", str(root), "audit-record", str(tmp_path / "a.yaml"), "--by", "t"]) == 0
        p = Project(root)
        return sorted(f"{i.code} {i.where}" for i in trace.audits(p, trace.analyse(p)[0]["forward"])[1])
    assert codes() == ["audit-missing REQ-1", "audit-missing REQ-1-A1", "audit-missing REQ-2", "audit-missing REQ-3"]
    rows = {"REQ-1": {"verdict": "complete", "duties": [{"duty": "on", "by": ["FAN-001"]}, {"duty": "off", "by": ["FAN-002"]}]},
            "REQ-1-A1": {"verdict": "complete", "duties": [{"duty": "priority", "by": ["FAN-001", "FAN-002"]}, {"duty": "failed sensor", "by": []}]},
            "REQ-2": {"verdict": "complete", "duties": [{"duty": "record", "by": ["FAN-004"]}]},
            "REQ-3": {"verdict": "incomplete", "duties": [{"duty": "100ms", "by": ["FAN-006"]}], "note": "x"}}
    # FAN-007 explains itself in `derived`, so it may cite REQ-1 without carrying a duty of it.
    assert codes(rows) == ["audit-gap REQ-1-A1", "audit-link REQ-1-A1", "audit-link REQ-2", "audit-open REQ-3"]
    # Nothing is lost, and still the requirement says more than its source: the auditor's finding must not end in a note.
    more = {**rows["REQ-2"], "added": [{"duty": "within 1 s", "by": ["FAN-004"]}]}
    assert codes({"REQ-2": more}) == ["audit-added REQ-2", "audit-gap REQ-1-A1", "audit-link REQ-1-A1", "audit-link REQ-2", "audit-open REQ-3"]
    f = next((root / "specs").glob("*.yaml"))
    f.write_text(f.read_text(encoding="utf-8").replace("100ms 이하로", "90ms 이하로"), encoding="utf-8")
    assert "audit-stale REQ-3" in codes()


def test_words_are_compared_with_the_source(tmp_path):
    """No understanding needed: the strength of a standard's sentence, and quantities that no cited request mentions."""
    root = tmp_path / "p"
    shutil.copytree(ROOT / "examples/fan", root, ignore=shutil.ignore_patterns("proof", "docs", "audits"))
    f, inv = root / "specs" / "x.yaml", root / "sources" / "inventory.json"
    inv.write_text(json.dumps({"statements": [{"id": f"S1-{n}", "section": "1", "page": 1, "kw": "shall", "says": says}
                                              for n, says in enumerate((["must"], ["should"], ["must", "may"], []))]}))
    reqs = yaml.safe_load((root / "sources" / "requests.yaml").read_text(encoding="utf-8"))
    reqs["REQ-9"] = {"text": "88도 아래면 3분 뒤에 끄고, 물은 1.5L까지, 5 이상이면 알림"}
    (root / "sources" / "requests.yaml").write_text(yaml.safe_dump(reqs, allow_unicode=True), encoding="utf-8")

    def found(src, shall, prio="must", **more):
        f.write_text(yaml.safe_dump({"spec": "X", "title": "x", "status": "active", "requirements": [
            {"id": "X-1", "title": "t", "priority": prio, "src": src, "actor": "x", "shall": shall, **more}]}, allow_unicode=True), encoding="utf-8")
        return [(i.code, i.msg.split(":")[0]) for i in trace.wording(Project(root)) if i.where == "X-1"]
    assert not found(["S1-0"], "a") and not found(["S1-0", "S1-1"], "a", "should") and not found("S1-2", "a", "may")
    assert [c for c, _ in found(["S1-1"], "a")] == [c for c, _ in found(["S1-0"], "a", "should")] == [c for c, _ in found(["S1-3"], "a")] == ["strength-differs"]
    assert not found(["S1-1"], "a", derived="the table on page 3 makes it mandatory")
    assert not found(["REQ-9"], "880(88.0℃) 미만이면 180초 뒤에 끄고 180000 ms와 1500 mL를 넘지 않아야 한다. 상태는 3(동작 중)이고 `Temp90`과 0 ms와 5초도 된다")
    assert found(["REQ-9"], "89.0℃ 미만이면 2분 뒤에 꺼야 한다") == [("number-unsourced", "89.0℃, 2분")]
    assert not found(["REQ-9"], "89.0℃ 미만이면 꺼야 한다", derived="the sensor is off by one")
    assert not found(["S1-0"], "10초 안에 꺼야 한다")                 # a standard keeps many of its numbers in tables


def test_agreement_is_not_reported_as_reached_while_a_person_has_not_answered(tmp_path):
    root = tmp_path / "p"
    shutil.copytree(ROOT / "examples/fan", root, ignore=shutil.ignore_patterns("proof", "docs"))

    def row():
        assert cli.main(["-C", str(root), "--jobs", "1", "build"]) == 0
        return next(x for x in (root / "docs/verification.md").read_text(encoding="utf-8").splitlines() if x.startswith("| BP6"))
    assert "사람 확인 대기 (해석 결정 1, 목적 3, 상황 9)" in row()
    for f in [root / "goals.yaml", root / "decisions.yaml", *(root / "situations").glob("*.yaml")]:
        t = f.read_text(encoding="utf-8")
        f.write_text(t.replace("status: 확인 필요}", "status: 승인, by: Kim}").replace("    status: 확인 필요\n", "    status: 승인\n    by: Kim\n").replace("\n  status: 확인 필요\n", "\n  status: 승인\n  by: Kim\n"), encoding="utf-8")
    assert row().endswith("| 충족 |")


def test_a_requirement_without_a_formula_is_not_reported_as_compared(tmp_path, capsys):
    root = tmp_path / "p"
    shutil.copytree(ROOT / "examples/fan", root, ignore=shutil.ignore_patterns("proof", "docs"))
    f = root / "specs/fan.yaml"
    d = yaml.safe_load(f.read_text(encoding="utf-8"))
    quiet = {**{k: v for k, v in d["requirements"][0].items() if k != "contracts"}, "id": "FAN-099", "title": "소음", "noncontract": "사람이 듣고 평가한다"}
    f.write_text(yaml.safe_dump({**d, "requirements": [*d["requirements"], quiet]}, allow_unicode=True, sort_keys=False), encoding="utf-8")
    p = Project(root)
    told, iss = trace.reviews(p)
    assert not iss and told["reviewed"] == told["total"] == len(p.reqs) - 1 and sum(told["by"].values()) == told["total"] + len(p.aims())
    (root / "r.yaml").write_text("FAN-099: {verdict: match}\n")
    assert cli.main(["-C", str(root), "record", str(root / "r.yaml"), "--by", "me"]) == 1 and "FAN-099" in capsys.readouterr().out


def test_blind_review_pack_shows_nested_definitions_but_no_sentence(tmp_path):
    for d in ("dictionary", "specs"):
        (tmp_path / d).mkdir()
    (tmp_path / "project.yaml").write_text(yaml.safe_dump(BASE))
    defs = {"Busy": {"expr": "Hot and go", "desc": "b"}, "Hot": {"expr": "n > 3", "desc": "h"}, "Cold": {"expr": "n < 1", "desc": "c"}}
    (tmp_path / "dictionary/d.yaml").write_text(yaml.safe_dump({"signals": {k: SIGNALS[k] for k in ("go", "n", "out")}, "defs": defs}))
    req = {"id": "T-1", "actor": D, "priority": "must", "title": "SECRET-T", "shall": "SECRET-S", "contracts": [{"when": "Busy", "then": "out"}]}
    (tmp_path / "specs/s.yaml").write_text(yaml.safe_dump({"spec": "S", "status": "active", "requirements": [req]}))
    text = cli.pack(Project(tmp_path), [])
    assert "Busy := Hot and go" in text and "Hot := n > 3" in text and "Cold" not in text and "SECRET" not in text


def test_permitted_code_may_replace_the_recommended_one(tmp_path):
    a = [(D, {"when": "n > 5", "raises": "Big"}), (D, {"when": "n > 7", "may": "st == 'Odd'"}), (D, {"when": "n > 9", "then": "st == 'Odd'"}), (D, {"when": "n <= 5", "raises": "Ok"})]
    assert not build(tmp_path, a)[0]
    a[1][1]["when"] = "n > 10"
    assert "conflict" in build(tmp_path, a)[0]


def test_a_duty_for_those_who_ignore_a_recommendation_is_not_vacuous(tmp_path):
    sig = {"opt": {"t": "bool", "owner": "config", "desc": "an option"}}
    cs = [(D, {"then": "not opt"}), (D, {"when": "opt", "then": "out"}), (D, {"when": "opt and go", "then": "not out"})]
    assert "vacuous" not in build(tmp_path, cs[:2], signals=sig, extra={1: "should"})[0]
    assert "vacuous" in build(tmp_path, cs[:2], signals=sig)[0]
    codes, iss, _ = build(tmp_path, cs, signals=sig, extra={1: "should"})
    assert "needs-advice" in {i.code for i in iss}


def test_a_changed_initial_value_is_proved_again(tmp_path):
    cs = [(D, {"then": "lvl <= 10"}), (D, {"when": "pre(lvl) > 10", "then": "out"}), (D, {"when": "pre(lvl) > 10", "then": "not out"})]
    build(tmp_path, cs)
    root = tmp_path / "p"
    d = root / "dictionary" / "d.yaml"
    first = verify.verify(Project(root), jobs=1)
    verify.save(Project(root), first)
    assert not [i for i in verify.issues(first) if i.code == "conflict"]
    sig = yaml.safe_load(d.read_text())
    sig["signals"]["lvl"]["init"] = 15
    d.write_text(yaml.safe_dump(sig))
    assert [i for i in verify.issues(verify.verify(Project(root), jobs=1)) if i.code == "conflict"]


def test_an_early_choice_that_blocks_a_later_output_is_reconsidered(tmp_path):
    sig = {"mode": {"t": ["Off", "Slow", "Fast"], "owner": "dev", "cover": "free", "why": "a choice", "desc": "speed"},
           "led": {"t": "bool", "owner": "dev", "cover": "free", "why": "a choice", "desc": "lamp"}}
    cs = [(D, {"when": "go", "then": "mode != 'Off'"}), (D, {"when": "mode == 'Slow'", "then": "led"}), (D, {"when": "n > 50", "then": "not led"})]
    codes, _, r = build(tmp_path, cs, signals=sig)
    assert not codes and {c["verdict"] for c in r["components"]} == {"proved"}
    assert "conflict" in build(tmp_path, cs + [(D, {"when": "n > 90", "then": "mode != 'Fast'"})], signals=sig)[0]


def test_outputs_that_wait_for_each_other_are_settled_together(tmp_path):
    sig = {x: {"t": "0..9", "owner": "dev", "cover": "free", "why": "a choice", "desc": x} for x in ("p", "q")}
    cs = [(D, {"when": "p > 3", "then": "q == p"}), (D, {"when": "q > 3", "then": "p == q"}), (D, {"when": "go", "then": "p + q > 9"})]
    assert not build(tmp_path, cs, signals=sig)[0]
    assert "conflict" in build(tmp_path, cs + [(D, {"when": "go", "then": "p < q"})], signals=sig)[0]


def _random_contracts(rng):
    ins, outs = ("i", "j"), ("x", "y", "z")
    def atom(names):
        a = rng.choice(names)
        b = rng.choice([str(rng.randrange(4)), rng.choice(names), f"({rng.choice(names)} + {rng.randrange(3)}) % 4"])
        return f"{a} {rng.choice(['==', '!=', '<=', '<'])} {b}"
    out = []
    for _ in range(rng.randrange(3, 9)):
        when = " and ".join(atom(ins + outs if rng.random() < .4 else ins) for _ in range(rng.randrange(1, 3)))
        out.append((when, rng.choice([" and ", " or "]).join(atom(outs if rng.random() < .7 else ins + outs) for _ in range(rng.randrange(1, 3)))))
    return out


@pytest.mark.parametrize("seed", range(40))
def test_verdicts_agree_with_trying_every_value(tmp_path, seed):
    """The proof method is clever, so it is compared with one that is not."""
    rng = random.Random(seed)
    sig = {n: {"t": "0..3", "owner": "host", "desc": n} for n in ("i", "j")}
    sig |= {n: {"t": "0..3", "owner": "dev", "cover": "free", "why": "a choice", "desc": n} for n in ("x", "y", "z")}
    cs = _random_contracts(rng)
    try:
        _, iss, r = build(tmp_path, [(D, {"when": g, "then": t}) for g, t in cs], signals=sig)
    except ValueError:
        return
    if any(i.code.startswith(("expr", "contract")) for i in iss):       # not a contract of the device at all
        return
    code = [(compile(g, "", "eval"), compile(t, "", "eval")) for g, t in cs]
    vals = range(4)
    truth = all(any(all(not eval(g, {}, v) or eval(t, {}, v) for g, t in code)
                    for x in vals for y in vals for z in vals for v in [{"i": i, "j": j, "x": x, "y": y, "z": z}]) for i in vals for j in vals)
    assert ({c["verdict"] for c in r["components"]} <= {"proved", "conditional"}) == truth


def test_signals_that_may_be_the_same_are_reported(tmp_path):
    def names(**desc):
        build(tmp_path, [(D, {"then": "out"})], signals={k.replace("__", "."): {"t": "bool", "owner": "host", "desc": v} for k, v in desc.items()})
        return {(a, b) for a, b, _ in cli.similar(Project(tmp_path / "p"))}
    assert names(Fw__SlotValid="the slot holds a valid image", FW__Slot_Valid="a valid image is in the slot")
    assert names(A__x="the queue is full", B__y="the queue is full")
    assert not names(Cap__Log_Error="the error log is supported", Cap__Log_Health="the health log is supported")
    assert names(Cap__Log_Error="the log is supported", Cap__Log_Errors="the log is supported")


def test_a_contradiction_needs_a_state_that_can_occur(tmp_path):
    """Two counting rules and a third that contradicts them only above 5, where the counter never gets."""
    def count(top, last):
        return [(D, {"when": f"go and pre(lvl) < {top}", "then": "lvl == pre(lvl) + 1"}), (D, {"when": f"go and pre(lvl) >= {top}", "then": f"lvl == {last}"}),
                (D, {"when": "go", "then": "lvl >= pre(lvl)"})]
    codes, _, r = build(tmp_path, count(5, 5))
    dev = [c for c in r["components"] if c["party"] == "dev"][0]
    assert "conflict" not in codes and dev["past"] and dev["solvers"]["cvc5"] == "unsat"
    assert "conflict" in build(tmp_path, count(5, 4))[0]                                # the same contradiction at 5, which is reached
    sig = {"lvl": {k: v for k, v in SIGNALS["lvl"].items() if k != "init"}}
    assert "conflict" in build(tmp_path, count(5, 5), signals=sig)[0]                   # no declared start: any state may come first


def test_an_obligation_cannot_fall_on_a_fixed_setting(tmp_path):
    """`if it was running, the capability is above 5` constrains nothing that the device does, and used to pass unseen."""
    assert "contract-no-output" in build(tmp_path, [(D, {"when": "pre(out)", "then": "cap > 5"}), (D, {"when": "go", "then": "out"})])[0]


def test_a_conditional_proof_outlives_assumptions_that_it_did_not_use(tmp_path):
    def reused(last):
        cs = [(D, {"when": "n > 80", "then": "out"}), (D, {"when": "go", "then": "not out"}), (H, {"when": "n > 80", "then": "not go"}), (H, last)]
        build(tmp_path, cs)
        p = Project(tmp_path / "p")
        r = verify.verify(p, jobs=1)
        return p, r, [c for c in r["components"] if c["party"] == "dev"][0]
    p, r, dev = reused({"when": "n < 10", "then": "go"})
    assert dev["verdict"] == "conditional" and dev["assumes"] == ["T-3/C1"]
    verify.save(p, r)
    kept = (tmp_path / "p/proof/ledger.json").read_text()

    def after(n, then):
        f = tmp_path / "p/specs/s.yaml"
        d = yaml.safe_load(f.read_text())
        d["requirements"][n - 1]["contracts"][0].update(then)
        f.write_text(yaml.safe_dump(d))
        (tmp_path / "p/proof/ledger.json").write_text(kept)
        return [c for c in verify.verify(Project(tmp_path / "p"), jobs=1)["components"] if c["party"] == "dev"][0]
    assert after(4, {"when": "n < 20"}).get("cached")
    changed = after(3, {"when": "n > 90"})                                              # the one it rests on
    assert not changed.get("cached") and changed["verdict"] == "conflict"


@pytest.mark.parametrize("name, init", [("lvl", 99), ("lvl", "3"), ("lvl", True), ("out", "off"), ("st", "Okay")])
def test_an_initial_value_that_the_signal_cannot_have_is_reported(tmp_path, name, init):
    """Nothing can start there, so every statement about the first step would count as proved."""
    contracts = [(D, {"when": "go", "then": {"lvl": "lvl == 5", "out": "out", "st": "st == 'Big'"}[name]})]
    signal = {**SIGNALS[name], "cover": "hold"}
    codes, iss, _ = build(tmp_path, contracts, signals={name: {**signal, "init": init}})
    assert codes == {"signal-init"} and [i.where for i in iss if i.code == "signal-init"] == [name]
    right = {"lvl": 20, "out": True, "st": "Odd"}[name]
    assert not build(tmp_path, contracts, signals={name: {**signal, "init": right}})[0]

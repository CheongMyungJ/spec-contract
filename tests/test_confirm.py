"""Goals and situations: what a person confirms, and how a later change of the contracts brings it back."""
import copy
import json
import shutil
import subprocess
import sys

import pytest
import yaml
import z3

from speccontract import cli, confirm, trace, verify
from speccontract.model import Project
from test_verify import BASE, ROOT

SIGNALS = {
    "lim": {"t": "60..100", "owner": "config", "desc": "temperature limit"},
    "temp": {"t": "-40..150", "owner": "host", "desc": "temperature"},
    "batt": {"t": "0..100", "owner": "host", "desc": "charge"},
    "fan": {"t": "bool", "owner": "dev", "cover": "hold", "init": False, "desc": "fan runs"},
}
HOT, LOW = {"when": "temp > lim", "then": "fan"}, {"when": "temp <= lim and batt < 10", "then": "not fan"}
GOAL = {"id": "G-1", "text": "never overheat", "src": ["REQ-1"], "proved_by": ["P1"], "status": "승인", "by": "me"}
COOLS = {"id": "P1", "text": "a hot device is cooled", "expr": "implies(temp > lim, fan)"}


def project(tmp_path, contracts=(HOT, LOW), goals=(GOAL,), props=(COOLS,), signals=None, src="REQ-1"):
    root = tmp_path / "p"
    for d in ("dictionary", "specs", "sources"):
        shutil.rmtree(root / d, ignore_errors=True)
        (root / d).mkdir(parents=True)
    put = lambda f, x: (root / f).write_text(yaml.safe_dump(x, allow_unicode=True), encoding="utf-8")
    put("project.yaml", {k: v for k, v in BASE.items() if k != "arbiter"})
    put("dictionary/d.yaml", {"signals": {**copy.deepcopy(SIGNALS), **(signals or {})}})
    put("sources/requests.yaml", {"REQ-1": {"text": "cool it, but save the battery"}, "REQ-1-A1": {"text": "heat comes first"}})
    put("goals.yaml", {"goals": list(goals)})
    put("specs/s.yaml", {"spec": "S", "status": "active", "properties": list(props), "requirements": [
        {"id": f"T-{i}", "actor": "Dev", "priority": "must", "src": [src], "contracts": [c]} for i, c in enumerate(contracts, 1)]})
    return root


def state(root, cases=True):
    p = Project(root)
    assert not [i for i in p.issues if i.level == "error"], p.issues
    res = verify.verify(p, jobs=1)
    st = cli.situations(p, res, cases)
    return p, res, st, confirm.issues(p, st, missing=cases)


def codes(iss):
    return {(i.code, i.where) for i in iss if i.level == "error"}


def answer(root, st, edit=None, by="person"):
    """Records every proposed situation, as a person would answer it."""
    rows = {f"S-S{n}": {"given": x.given, "expect": x.expect, "open": x.open} for n, x in enumerate(st["board"].choose(st["missing"]), 1)}
    if edit:
        edit(rows)
    (root / "answers.yaml").write_text(yaml.safe_dump(rows), encoding="utf-8")
    assert cli.main(["-C", str(root), "situation-record", str(root / "answers.yaml"), *(["--by", by] if by else [])]) == 0
    return rows


def test_every_condition_is_shown_at_its_limit(tmp_path):
    p, _, st, iss = state(project(tmp_path))
    assert codes(iss) == {("situation-missing", "T-1"), ("situation-missing", "T-2")}
    seen = [(x.given["temp"] - x.given.get("lim", 60), x.given.get("batt"), x.expect["fan"]) for x in st["board"].choose(st["missing"])]
    assert (1, 9, True) in seen                               # hot with an empty battery: the two requirements meet
    assert (0, 9, False) in seen                              # the limit itself is not hot, 9 is just low
    assert any(t <= 0 and b == 10 and fan for t, b, fan in seen)      # 10 is not low: the fan that ran keeps running
    assert len(seen) <= 4


def test_answers_close_the_gap_and_stay_proved(tmp_path):
    root = project(tmp_path)
    answer(root, state(root)[2])
    p, _, st, iss = state(root)
    assert not codes(iss) and not st["missing"]
    assert all(x["verdict"] == "proved" and x["cvc5"] == "unsat" for x in st["recorded"])
    assert not confirm.pending(p)


def test_unseen_cases_are_those_that_no_single_answer_shows(tmp_path):
    root = project(tmp_path, contracts=(HOT, LOW, {"when": "batt < 10", "then": "beeps <= 3"}),
                   signals={"beeps": {"t": "0..9", "owner": "dev", "cover": "free", "why": "the maker chooses", "desc": "warning tones"}})
    answer(root, state(root)[2])
    b = state(root)[2]["board"]
    wanted = b.wanted()[0]
    assert {c.kind for c in wanted} == {"do", "allowed", "forbidden"} and len(b.recorded) > 3

    def shows(i, c):                                          # the definition, one question for each pair
        said = b.recorded[i]["expect"]
        s = b.s if c.kind == "do" else b._bare()
        return (said if isinstance(said, str) else "do") == c.kind and s.check(*b.known[i][0], z3.Not(c.z)) == z3.unsat

    for ids in [[], *[[i] for i in b.recorded], list(b.recorded)[1:], list(b.recorded)]:
        assert [id(c) for c in b.unseen(wanted, ids)] == [id(c) for c in wanted if not any(shows(i, c) for i in ids)]
    assert not b.unseen(wanted, b.recorded) and b.unseen(wanted, []) == wanted


def test_a_solver_without_an_answer_leaves_the_case_unseen(tmp_path, monkeypatch):
    root = project(tmp_path)
    answer(root, state(root)[2])
    b = state(root)[2]["board"]
    wanted, check = b.wanted()[0], z3.Solver.check
    monkeypatch.setattr(z3.Solver, "check", lambda s, *a: z3.unknown)
    assert b.unseen(wanted, b.recorded) == wanted
    many = lambda q: z3.is_not(q) and z3.is_and(q.arg(0)) and any(q.arg(0).arg(0).eq(c.z) for c in wanted)
    asked = []
    monkeypatch.setattr(z3.Solver, "check", lambda s, *a: asked.append(many(a[0])) or (z3.unknown if asked[-1] else check(s, *a)))
    assert not b.unseen(wanted, b.recorded) and {True, False} == set(asked)       # asked again for each case alone


MANY = (HOT, LOW, {"when": "batt < 10", "then": "beeps <= 3"}, {"when": "temp > lim and batt >= 90 or temp - batt == 7", "then": "beeps >= 2"},
        {"when": "pre(fan) and temp % 5 == 1", "then": "beeps != 6"}, {"when": "batt == 50 or batt == 60 and temp < 0", "then": "beeps <= 8"}, {"then": "mode == 'Quiet' if batt < 20 and not pre(fan) else mode == 'Loud' if temp > 90 else mode == 'Off'"})
MORE = {"beeps": {"t": "0..9", "owner": "dev", "cover": "free", "why": "the maker chooses", "desc": "warning tones"},
        "mode": {"t": "Mode", "owner": "dev", "cover": "total", "desc": "tone"}}


def many(tmp_path):
    root = project(tmp_path, MANY, signals=MORE)
    (root / "dictionary" / "e.yaml").write_text(yaml.safe_dump({"types": {"Mode": {"desc": "tone", "values": {"Off": "none", "Quiet": "low", "Loud": "high"}}}}))
    return root


def test_examples_are_grouped_as_if_each_case_had_been_asked_alone(tmp_path):
    st = state(many(tmp_path))[2]
    b, cases = st["board"], st["missing"]
    assert len(cases) > 32                                    # enough for more than one process
    inputs = lambda c: {x for x in c.names if x[1] or not b._output(c, x[0])}
    want, rest = [], list(cases)
    while rest:                                               # the definition: whatever still fits joins the first
        first, *rest = rest
        group, s = [first], b._with(first.clauses[0].id if first.kind == "forbidden" else "")
        s.add(first.z)
        for c in rest:
            if first.kind == c.kind == "do" and inputs(c) & inputs(first) and s.check(c.z) == z3.sat:
                s.add(c.z)
                group.append(c)
        rest = [c for c in rest if not any(c is x for x in group)]
        want.append([id(c) for c in group])
    one, more = b.choose(cases), b.choose(cases, jobs=3)
    assert [[id(c) for c in x.cases] for x in one] == [[id(c) for c in x.cases] for x in more] == want
    for x in more:                                            # what is written down shows each of its cases, and leads to the stated outcome
        given, expect = b._read({"given": x.given, "expect": x.expect, "open": x.open})
        s = b.s if x.cases[0].kind == "do" else b._bare()
        assert all(s.check(*map(b.env, given), z3.Not(c.z)) == z3.unsat for c in x.cases)
        assert expect is None or all(b.s.check(*map(b.env, given), z3.Not(b.env(e))) == z3.unsat for e in expect)


def test_several_processes_give_the_answers_of_one(tmp_path):
    root = many(tmp_path)
    rows = answer(root, state(root)[2])
    f = root / "situations" / "S.yaml"
    some = {i: x for n, (i, x) in enumerate(yaml.safe_load(f.read_text()).items()) if n % 3}
    f.write_text(yaml.safe_dump({f"{i}{k}": x for k in range(1, 5) for i, x in some.items()}))
    p, res, one, _ = state(root)
    more = confirm.assess(verify.Model(p), res, jobs=3)
    assert len(one["recorded"]) > 32 and one["recorded"] == more["recorded"] and 0 < len(one["missing"]) < one["cases"] == more["cases"]
    seen = lambda st: [(c.kind, confirm.show(c.e), c.why, [x.id for x in c.clauses]) for c in st["missing"]]
    assert seen(one) == seen(more) and rows


def test_examples_at_hand_are_read_as_the_solver_reads_them(tmp_path):
    root = many(tmp_path)
    answer(root, state(root)[2])
    b = state(root)[2]["board"]
    ids, cases = list(b.samples), b.wanted()[0]
    bits = b._bits([b.samples[i] for i in ids])
    for n, i in enumerate(ids):
        s = confirm._solver([b._is(k, v) for k, v in zip(b.keys, b.samples[i])])
        assert all((s.check(c.z) == z3.sat) == bool(bits(c.e) >> n & 1) for c in cases)
    b.samples.clear()                                         # without them every question goes to the solver
    assert [(c.kind, c.e, c.why) for c in b.wanted()[0]] == [(c.kind, c.e, c.why) for c in cases]


def test_the_second_solver_gets_only_what_the_first_one_used(tmp_path, monkeypatch):
    root = many(tmp_path)
    answer(root, state(root)[2])
    b, asked = state(root)[2]["board"], []
    real = confirm.second.check
    monkeypatch.setattr(confirm.second, "check", lambda q: asked.append(q) or real(q))
    full = len(b.s.to_smt2())
    said = {i: x["expect"] for i, x in b.recorded.items()}
    assert {"allowed", "forbidden"} <= {x for x in said.values() if isinstance(x, str)}
    assert all(b.judge(i)["cvc5"] == ("sat" if said[i] == "allowed" else "unsat") for i in said) and len(asked) == len(said)
    asked.clear()
    settled = [i for i, x in said.items() if x != "allowed"]        # an example that is allowed needs every rule
    assert all(b.judge(i)["verdict"] == "proved" for i in settled) and max(map(len, asked)) < full
    # A second solver that finds a way out of the smaller question is heard; one without an answer gets the whole question.
    i = settled[0]
    monkeypatch.setattr(confirm.second, "check", lambda q: "sat")
    assert b.judge(i)["verdict"] == "solver-disagreement"
    asked.clear()
    monkeypatch.setattr(confirm.second, "check", lambda q: asked.append(len(q)) or ("unknown" if len(asked) == 1 else "unsat"))
    assert b.judge(i)["cvc5"] == "unsat" and len(asked) == 2 and asked[1] > full > asked[0]


def test_a_wrong_number_in_the_request_shows_up_as_a_wrong_answer(tmp_path):
    """The request said 10 where 20 was meant. Nothing contradicts it; only the person can tell."""
    root = project(tmp_path)

    def meant_20(rows):
        for x in rows.values():
            if x["given"].get("batt") == 10 and x["expect"]["fan"]:
                x["expect"] = {"fan": False}
    answer(root, state(root)[2], meant_20)
    assert {c for c, _ in codes(state(root)[3])} >= {"situation-broken"}
    project(tmp_path, (HOT, {**LOW, "when": "temp <= lim and batt < 20"}))
    iss = state(root)[3]
    assert "situation-broken" not in {c for c, _ in codes(iss)}
    assert ("situation-missing", "T-2") in codes(iss)         # the new limit has not been shown yet


def test_a_later_requirement_cannot_change_an_answer_silently(tmp_path):
    root = project(tmp_path)
    answer(root, state(root)[2])
    quiet = {"quiet": {"t": "bool", "owner": "host", "desc": "quiet mode"}}
    project(tmp_path, (HOT, LOW, {"when": "quiet and temp <= lim", "then": "not fan"}), signals=quiet)
    broken = [i for i in state(root, cases=False)[3] if i.code == "situation-broken"]
    assert broken and all("when quiet=true" in i.msg for i in broken)


def test_an_outcome_that_nothing_decides_is_not_an_answer(tmp_path):
    lamp = {"lamp": {"t": "bool", "owner": "dev", "cover": "free", "why": "x", "desc": "lamp"}}
    root = project(tmp_path, (HOT, LOW, {"when": "batt < 5", "then": "lamp"}), signals=lamp)
    st = state(root)[2]
    assert any("lamp" in x.open for x in st["board"].choose(st["missing"]))
    (root / "situations").mkdir()
    (root / "situations" / "S.yaml").write_text(yaml.safe_dump({"S-S1": {"given": {"batt": 50}, "expect": {"lamp": False}, "status": "승인", "by": "me"}}))
    broken = [i for i in state(root)[3] if i.code == "situation-broken"]
    assert len(broken) == 1 and "nothing decides it" in broken[0].msg


def test_limits_are_shown_on_both_sides(tmp_path):
    sig = {"a": {"t": "0..90", "owner": "config", "desc": "a"}, "b": {"t": "0..90", "owner": "config", "desc": "b"}}
    root = project(tmp_path, (HOT, LOW, {"then": "a + b <= 100"}), signals=sig)
    st = state(root)[2]
    got = {x.expect: sum(x.given.values()) for x in st["board"].choose(st["missing"]) if isinstance(x.expect, str)}
    assert got == {"allowed": 100, "forbidden": 101}
    answer(root, st)
    assert not codes(state(root)[3])
    project(tmp_path, (HOT, LOW, {"then": "a + b <= 120"}), signals=sig)
    assert "situation-broken" in {c for c, _ in codes(state(root)[3])}


def test_requirements_from_documents_need_no_situations(tmp_path):
    root = project(tmp_path, src="DOC-1")
    (root / "sources" / "extra.yaml").write_text(yaml.safe_dump({"DOC-1": {"section": 1, "page": 1, "note": "x"}}))
    assert not state(root)[2]["cases"]


@pytest.mark.parametrize("row, code", [
    ({"given": {"temp": 150, "lim": 60, "batt": 5}, "expect": {"fan": True}}, None),
    ({"given": {"temp": 200}, "expect": {"fan": True}}, "situation-impossible"),
    ({"given": {"heat": 1}, "expect": {"fan": True}}, "situation-invalid"),
    ({"given": {"fan": 1}, "expect": {"fan": True}}, "situation-invalid"),
    ({"given": {"temp": 1}, "expect": "maybe"}, "situation-invalid"),
    ({"given": {"temp": 150}, "expect": {}}, "situation-invalid"),
    ({"given": {"temp": 150, "lim": 60}, "expect": {"fan": True}, "status": "ok"}, "situation-status"),
    ({"given": {"temp": 150, "lim": 60}, "expect": {"fan": True}, "by": None}, "situation-status"),
])
def test_recorded_situations_are_checked(tmp_path, row, code):
    root = project(tmp_path)
    (root / "situations").mkdir()
    (root / "situations" / "S.yaml").write_text(yaml.safe_dump({"S-S1": {"status": "승인", "by": "me", **row}}, allow_unicode=True))
    assert {c for c, w in codes(state(root, cases=False)[3])} == ({code} if code else set())


@pytest.mark.parametrize("goals, code", [
    ([], "goal-missing"),
    ([{**GOAL, "proved_by": ["P9"]}], "goal-ref"),
    ([{**GOAL, "src": ["REQ-9"]}], "goal-ref"),
    ([{k: v for k, v in GOAL.items() if k != "proved_by"}], "goal-unproved"),
    ([{k: v for k, v in GOAL.items() if k != "by"}], "goal-status"),
    ([{k: v for k, v in GOAL.items() if k != "text"}], "goal-field"),
    ([GOAL, GOAL], "goal-dup"),
])
def test_goals_are_checked(tmp_path, goals, code):
    assert not confirm.check_goals(Project(project(tmp_path)))
    assert code in {i.code for i in confirm.check_goals(Project(project(tmp_path, goals=goals)))}
    word = {**{k: v for k, v in GOAL.items() if k != "proved_by"}, "noproof": "a user test"}
    assert not confirm.check_goals(Project(project(tmp_path, goals=[word])))


def test_a_request_that_defeats_its_goal_is_found(tmp_path):
    """"Switch the fan off when the battery is low" taken literally: no conflict, but the device overheats."""
    root = project(tmp_path, ({**HOT, "when": "temp > lim and batt >= 10"}, {"when": "batt < 10", "then": "not fan"}))
    res = state(root)[1]
    assert all(c["verdict"] == "proved" for c in res["components"])
    assert [x["verdict"] for x in res["properties"]] == ["violated"]
    assert state(project(tmp_path))[1]["properties"][0]["verdict"] == "proved"


@pytest.mark.parametrize("expr", ["temp <= 150", "implies(temp > lim and temp < 50, fan)", "implies(temp > lim and not fan, batt == 3)"])
def test_a_goal_cannot_rest_on_a_property_that_says_nothing(tmp_path, expr):
    _, res, _, _ = state(project(tmp_path, props=[{**COOLS, "expr": expr}]), cases=False)
    assert res["properties"][0]["verdict"] == "vacuous"
    assert "property-vacuous" in {i.code for i in verify.issues(res)}


def test_goal_properties_are_reviewed_blind(tmp_path):
    root = project(tmp_path)
    p = Project(root)
    need = lambda q: {i.where: i.code for i in trace.reviews(q)[1]}
    assert need(p)["P1"] == "review-missing"
    text = cli.pack(p, ["P1"])
    assert "implies(temp > lim, fan)" in text and COOLS["text"] not in text and GOAL["text"] not in text
    (root / "r.yaml").write_text(yaml.safe_dump({"P1": {"verdict": "match", "back": "x"}}))
    assert cli.main(["-C", str(root), "record", str(root / "r.yaml"), "--by", "other"]) == 0
    assert "P1" not in need(Project(root))
    assert need(Project(project(tmp_path, goals=[{**GOAL, "text": "another goal"}])))["P1"] == "review-stale"
    assert "P1" not in need(Project(project(tmp_path, goals=[])))


def test_recording_keeps_the_answer_and_who_gave_it(tmp_path, capsys):
    root = project(tmp_path)
    st = state(root)[2]
    answer(root, st, by=None)
    assert confirm.pending(Project(root))["상황"] == len(Project(root).situations())
    answer(root, st)
    row = Project(root).situations()["S-S1"]
    assert (row["status"], row["by"]) == ("승인", "person")
    capsys.readouterr()
    answer(root, st, lambda rows: rows["S-S1"].update(expect={"fan": False}))
    assert "S-S1 replaces an answer" in capsys.readouterr().out
    (root / "bad.yaml").write_text(yaml.safe_dump({"X-S1": {"given": {}, "expect": {"fan": True}}}))
    assert cli.main(["-C", str(root), "situation-record", str(root / "bad.yaml")]) == 1


def decide(root, *rows):
    base = {"topic": "t", "question": "q", "choice": "c", "affects": ["T-1"]}
    (root / "decisions.yaml").write_text(yaml.safe_dump({"decisions": [{"id": f"D-{i}", **base, **r} for i, r in enumerate(rows, 1)]}, allow_unicode=True), encoding="utf-8")
    p = Project(root)
    assert not p.issues, p.issues
    return p, {(i.where, i.code) for i in confirm.check_decisions(p)}


@pytest.mark.parametrize("row, code", [
    ({"status": "확인 필요"}, None),
    ({"status": "승인", "level": 1}, "decision-status"),                           # approved by nobody
    ({"status": "승인", "by": "me"}, None),
    ({"status": "맡김"}, "decision-status"),
    ({"status": "맡김", "by": "me"}, None),
    ({"status": "아무거나"}, "decision-status"),
    ({"status": "보임", "by": "me", "level": 2}, None),
    ({"status": "보임", "by": "me", "level": 1}, "decision-level"),                # silence settles nothing that matters
    ({"status": "보임", "by": "me"}, "decision-level"),                            # without a level a person must decide
    ({"status": "확인 필요", "level": 3}, "decision-level"),                       # why is it not worth a question?
    ({"status": "확인 필요", "level": 3, "why": "nobody would notice"}, None),
    ({"status": "확인 필요", "level": 4}, "decision-level"),
])
def test_a_choice_is_settled_only_by_someone_who_saw_it(tmp_path, row, code):
    assert decide(project(tmp_path), row)[1] == ({("D-1", code)} if code else set())


def test_an_older_approval_without_a_name_is_only_a_warning(tmp_path):
    p, _ = decide(project(tmp_path), {"status": "승인"}, {"status": "승인", "level": 1}, {"status": "맡김"})
    assert [(i.where, i.level) for i in confirm.check_decisions(p)] == [("D-1", "warn"), ("D-2", "error"), ("D-3", "error")]


def test_a_long_list_is_cut_and_says_so(tmp_path):
    root = project(tmp_path)
    (root / "situations").mkdir()
    rows = {f"S-S{n}": {"given": {"temp": n}, "expect": {"fan": True}, "status": "확인 필요", **({"text": f"case {n}"} if n > 28 else {})} for n in range(1, 31)}
    (root / "situations" / "S.yaml").write_text(yaml.safe_dump(rows, allow_unicode=True, sort_keys=False))
    p, _ = decide(root, *[{"status": "확인 필요"}] * 12)
    said = cli.ask(p, 3)
    assert "꼭 결정할 것 (12)" in said and "D-12 " in said and "D-3 " in said and "D-2 " not in said and "먼저 적은 2개 더 있음" in said
    part = said.split("이 결과가 맞나요? (30)")[1].strip().splitlines()
    assert part[0].startswith("- … 먼저 적은 20개") and part[1].startswith("- S-S21 ") and part[-2:] == ["- S-S29 case 29", "- S-S30 case 30"]


def test_an_addition_without_a_decision_is_pointed_out(tmp_path):
    root = project(tmp_path)
    f = root / "specs" / "s.yaml"
    d = yaml.safe_load(f.read_text())
    d["requirements"][0]["derived"] = "the request does not say how hot"
    f.write_text(yaml.safe_dump(d))
    assert [(i.where, i.level, i.code) for i in confirm.check_decisions(Project(root))] == [("T-1", "warn", "derived-undecided")]
    assert decide(root, {"status": "확인 필요"})[1] == set()                      # `affects` names T-1


def test_an_example_is_told_by_what_goes_in(tmp_path):
    """That the fan is off says that it is not hot. A person should read the temperature instead."""
    slow = {"slow": {"t": "bool", "owner": "dev", "cover": "total", "init": False, "desc": "runs slowly"},
            "night": {"t": "bool", "owner": "host", "desc": "it is night"}}
    root = project(tmp_path, [{"then": "iff(fan, temp > lim)"}, {"when": "night and temp <= lim", "then": "slow"},
                              {"when": "not night or temp > lim", "then": "not slow"}], signals=slow)
    _, _, st, _ = state(root)
    seen = st["board"].choose(st["missing"])
    assert seen and not [x.given for x in seen if {"fan", "slow"} & set(x.given)]


def test_what_nobody_saw_neither_waits_nor_counts_as_agreed(tmp_path):
    root, low = project(tmp_path), {"status": "확인 필요", "level": 3, "why": "nobody would notice"}
    p, _ = decide(root, {"status": "확인 필요"}, {"status": "확인 필요", "level": 2}, {"status": "맡김", "by": "me"}, *[low] * 5)
    assert confirm.pending(p) == {"해석 결정": 2} and confirm.unseen(p) == {"해석 결정": 5}
    said = cli.ask(p, 3)
    shown = lambda text: [f"D-{i}" for i in range(1, 9) if f"D-{i} " in text]
    assert shown(said)[:2] == ["D-1", "D-2"] and len(shown(said)) == 5 and "D-3 " not in said
    assert said == cli.ask(Project(root), 3) and len(shown(cli.ask(p, 0))) == 2
    p, _ = decide(root, {"status": "승인", "by": "me"}, *[low] * 5)
    res = verify.verify(p, jobs=1)
    tr = trace.analyse(p)[0]
    res["situations"] = cli.situations(p, res, cases=False)
    page = cli.render.render(p, res, tr, trace.reviews(p)[0], [])["verification.md"]
    assert "충족. 사람이 보지 않고 기록만 한 것: 해석 결정 5" in page and page.count("아무도 보지 않음") == 5


def test_kept_situations_report_changes_without_asking_anyone(tmp_path, capsys):
    root = project(tmp_path)
    run = lambda *a: cli.main(["-C", str(root), "--jobs", "1", *a])
    assert run("situations", "--keep") == 0
    p, _, st, iss = state(root)
    kept = p.situations()
    assert not codes(iss) and not st["missing"] and kept and {x["status"] for x in kept.values()} == {"자동 보관"}
    assert "상황" not in confirm.pending(p) and confirm.unseen(p) == {"상황": len(kept)}
    # Those recorded as questions keep waiting, unless they are given up as questions.
    (root / "w.yaml").write_text(yaml.safe_dump(kept, allow_unicode=True))
    assert run("situation-record", str(root / "w.yaml")) == 0 and run("situations", "--keep") == 0
    assert confirm.pending(Project(root))["상황"] == len(kept)
    assert run("situations", "--keep", "--waiting") == 0 and Project(root).situations() == kept
    # A person answers one of them; it is no longer a kept one.
    one = next(i for i, x in kept.items() if x["given"].get("batt") == 9 and x["expect"] == {"fan": False})
    (root / "a.yaml").write_text(yaml.safe_dump({one: kept[one]}, allow_unicode=True))
    assert run("situation-record", str(root / "a.yaml"), "--by", "me") == 0 and confirm.unseen(Project(root)) == {"상황": len(kept) - 1}
    # A later change alters outcomes. What nobody saw is replaced and listed, what a person answered still blocks.
    spec = root / "specs" / "s.yaml"
    spec.write_text(spec.read_text().replace("batt < 10", "batt < 5"))
    capsys.readouterr()
    assert run("situations", "--keep") == 1 and one in capsys.readouterr().out
    (root / "situations" / "S.yaml").write_text(yaml.safe_dump({**Project(root).situations(), one: kept[one]}, allow_unicode=True))
    _, _, _, iss = state(root)
    assert ("situation-broken", one) in codes(iss) and "--keep" in next(i.msg for i in iss if i.where == one)
    (root / "b.yaml").write_text(yaml.safe_dump({one: kept[one]}, allow_unicode=True))
    assert run("situation-record", str(root / "b.yaml")) == 0 and run("situations", "--keep") == 1           # it waits for an answer
    capsys.readouterr()
    assert run("situations", "--keep", "--waiting") == 0
    out = capsys.readouterr().out
    assert f"{one}:" in out and out.count("was: ") == 1 and "{fan: false}" in out
    p, _, st, iss = state(root)
    assert not codes(iss) and not st["missing"] and p.situations().get(one) != kept[one]


def test_documents_say_what_waits_for_a_person(tmp_path):
    root = project(tmp_path, goals=[{k: v for k, v in GOAL.items() if k != "by"} | {"status": "확인 필요"}])
    answer(root, state(root)[2])
    cli.main(["-C", str(root), "build"])
    read = lambda f: (root / "docs" / f).read_text(encoding="utf-8")
    assert "사람 확인 필요: 목적 1건" in read("README.md") and "never overheat" in read("README.md")
    assert "## 상황 예" in read("specs/S.md") and "| S-S1 |" in read("specs/S.md")
    assert json.loads((root / "proof" / "ledger.json").read_text())["situations"]


@pytest.mark.parametrize("name", ["fan", "account"])
def test_proposals_do_not_depend_on_chance(name):
    run = lambda seed: subprocess.run([sys.executable, "-m", "speccontract", "-C", str(ROOT / "examples" / name), "situations", "--all"],
                                      env={"PYTHONPATH": str(ROOT / "src"), "PYTHONHASHSEED": seed}, capture_output=True, text=True, check=True).stdout
    assert run("1") == run("2") != ""


def test_answers_cannot_be_edited_by_hand(tmp_path):
    root = project(tmp_path)
    run = lambda f: subprocess.run([sys.executable, str(ROOT / "hooks" / "protect_generated.py")], input=json.dumps({"tool_input": {"file_path": str(root / f)}}), text=True, capture_output=True).returncode
    assert [run(f) for f in ("situations/S.yaml", "docs/README.md", "goals.yaml", "specs/s.yaml")] == [2, 2, 0, 0]


def test_the_first_step_starts_from_what_was_stored(tmp_path):
    """Before the first step nothing has reacted yet, so the stored state counts as a possible past even if it is hot."""
    root = project(tmp_path)
    (root / "situations").mkdir()
    now = {"lim": 60, "temp": 60, "batt": 50}
    rows = {"S-S1": {"given": {**now, "pre(temp)": 150, "pre(fan)": False}, "expect": {"fan": False}},      # as switched on
            "S-S2": {"given": {**now, "pre(temp)": 0, "pre(batt)": 5, "pre(fan)": True}, "expect": {"fan": True}}}    # neither stored nor allowed
    (root / "situations" / "S.yaml").write_text(yaml.safe_dump({i: {"status": "승인", "by": "me", **x} for i, x in rows.items()}, allow_unicode=True))
    assert codes(state(root, cases=False)[3]) == {("situation-impossible", "S-S2")}


def test_an_outcome_left_to_the_implementation_can_be_agreed_to(tmp_path):
    lamp = {"lamp": {"t": "bool", "owner": "dev", "cover": "free", "why": "x", "desc": "lamp"}, "k": {"t": "0..9", "owner": "host", "desc": "key"}}
    root = project(tmp_path, (HOT, LOW, {"when": "k == 7", "then": "lamp"}), signals=lamp)
    rows = answer(root, state(root)[2])
    assert any(not x["expect"] for x in rows.values())        # any other key: the lamp may do as it likes
    assert not codes(state(root)[3])


def test_rules_between_settings_have_a_result(tmp_path):
    sig = {"a": {"t": "0..9", "owner": "config", "desc": "a"}, "b": {"t": "0..9", "owner": "config", "desc": "b"}}
    root = project(tmp_path, (HOT, LOW, {"when": "a > 5", "then": "b == 3"}), signals=sig)
    st = state(root)[2]
    seen = [(x.given, x.expect) for x in st["board"].choose(st["missing"])]
    assert ({"a": 6}, {"b": 3}) in seen
    answer(root, st)
    assert not codes(state(root)[3])


def test_a_goal_that_only_repeats_the_request_is_pointed_out(tmp_path, capsys):
    """The property was copied from the request, so it cannot tell whether the request is enough."""
    root = project(tmp_path)
    assert confirm.repeated(*state(root)[:2]) == {"G-1": ["T-1"]}
    cli.main(["-C", str(root), "check"])
    assert "goal G-1 is proved only by what T-1 already says" in capsys.readouterr().out
    both = {**COOLS, "expr": "implies(temp > lim, fan) and implies(temp <= lim and batt < 10, not fan)"}
    assert not confirm.repeated(*state(project(tmp_path, props=[both]))[:2])


def test_a_situation_with_another_kind_of_id_is_reported(tmp_path, capsys):
    """Its Spec is read from its id, so it could not be replaced or dropped."""
    root = project(tmp_path)
    (root / "situations").mkdir(exist_ok=True)
    (root / "situations" / "S.yaml").write_text(yaml.safe_dump({"hot": {"given": {"temp": 90}, "expect": {"fan": False}, "status": "자동 보관"}}, allow_unicode=True))
    assert ("situation-id", "hot") in codes(Project(root).issues)
    assert cli.main(["-C", str(root), "--jobs", "1", "situations", "--keep"]) == 1 and "situation-id" in capsys.readouterr().out

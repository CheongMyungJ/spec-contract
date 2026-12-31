"""The Z3 translation and the concrete evaluator are written separately; they must agree."""
import random

import pytest
import z3

from speccontract.expr import ExprError, Parser, Ty, Z3Env, cases, compiled, evaluate, show

SIG = {"a": Ty("bool"), "b": Ty("bool"), "x": Ty("int", 0, 40), "y": Ty("int", -9, 9), "m": Ty("int", 0, 6),
       "t": Ty("int", 0, 500, unit="ms"), "n": Ty("int", 0, 99, unit="bytes"), "s.k": Ty("enum", values=("A", "B", "C"))}
P = Parser(lambda n: ("signal", SIG[n]) if n in SIG else ("def", "a and x > 3") if n == "D" else
           ("def", "L2") if n == "L1" else ("def", "L1") if n == "L2" else None, units=["ms", "bytes"])

BOOLS = ["a", "b", "D", "pre(a)", "rise(a)", "fall(b)", "changed(x)", "stable(s.k)", "s.k == 'B'", "s.k in {'A','C'}",
         "s.k != 'A'", "pre(s.k) not in {'B'}"]
INTS = ["x", "y", "m", "pre(x)", "x + y", "x - 2*y", "x % 7", "(x + 9) // 4", "y % 5", "y // 3", "min(x, 5)", "max(y, m)", "pow2(m)",
        "x % pow2(m)", "y // pow2(m)", "3 * pow2(m)", "x * pow2(m)", "(x if a else y)", "count(a, b, x > 2)", "-y"]


def gen(rng, d=3):
    if d == 0 or rng.random() < .25:
        if rng.random() < .5:
            return rng.choice(BOOLS)
        return f"({rng.choice(INTS)}) {rng.choice(['<', '<=', '>', '>=', '==', '!='])} ({rng.choice(INTS + ['3', '17'])})"
    k = rng.choice(["and", "or", "not", "implies", "iff"])
    if k == "not":
        return f"not ({gen(rng, d - 1)})"
    l, r = gen(rng, d - 1), gen(rng, d - 1)
    return f"(({l}) {k} ({r}))" if k in ("and", "or") else f"{k}({l}, {r})"


def rand_value(rng, ty):
    return rng.random() < .5 if ty.kind == "bool" else rng.choice(ty.values) if ty.kind == "enum" else rng.randint(ty.lo, ty.hi)


@pytest.mark.parametrize("seed", range(8))
def test_translator_matches_evaluator(seed):
    rng = random.Random(seed)
    for _ in range(60):
        e = P.parse_bool(gen(rng))
        env = Z3Env()
        z = env(e)
        for _ in range(4):
            val = {k: rand_value(rng, ty) for k, (_, ty) in env.consts.items()}
            sub = [(c, z3.BoolVal(val[k]) if ty.kind == "bool" else z3.IntVal(ty.values.index(val[k]) if ty.kind == "enum" else val[k]))
                   for k, (c, ty) in env.consts.items()]
            got = z3.is_true(z3.simplify(z3.substitute(z, *sub)))
            assert got == evaluate(e, lambda n, p: val[(n, p)]), show(e)
            assert compiled([e])(lambda n, p: val[(n, p)]) == [got], show(e)


@pytest.mark.parametrize("seed", range(4))
def test_printed_form_parses_back(seed):
    rng = random.Random(100 + seed)
    for _ in range(60):
        e = P.parse_bool(gen(rng))
        env = {}
        f = P.parse_bool(show(e))
        look = lambda n, p: env.setdefault((n, p), rand_value(rng, SIG[n]))
        assert evaluate(e, look) == evaluate(f, look)


@pytest.mark.parametrize("bad", [
    "t < n", "t < x", "s.k == 'Z'", "a > 1", "x", "zz", "x * y > 1", "pre(pre(x)) > 1", "x // y > 1", "s.k < 'B'",
    "a + 1 > 2", "L1", "x %% 2", "f(x)", "pow2(t) > 1 or pow2(y) > 1", "t * n > 3"])
def test_rejects(bad):
    with pytest.raises(ExprError):
        P.parse_bool(bad)


def test_unit_casts():
    P.parse_bool("t <= ms(500 * m)")
    P.parse_bool("t + 5 <= 100")
    with pytest.raises(ExprError):
        P.parse_bool("t <= 500 * m")


@pytest.mark.parametrize("seed", range(3))
def test_splitting_a_rule_keeps_its_meaning(seed):
    rng = random.Random(seed)
    parts = 0
    for _ in range(60):
        e, env = P.parse_bool(f"implies({gen(rng)}, {gen(rng)} and implies({gen(rng)}, {gen(rng)}))"), Z3Env()
        split = list(cases(e))
        parts += len(split)
        s = z3.Solver()
        s.add(env(e) != z3.And(*[z3.Implies(env(g), env(t)) for g, t in split]))
        s.add(*env.domain())
        assert s.check() == z3.unsat, show(e)
    assert parts > 120

"""Second opinion: asks cvc5 the same question that Z3 answered.

cvc5 runs in a helper process. Some quantified queries ignore its own time limit, so the limit is enforced from
outside by stopping the helper. Strategies differ only in speed: each one is sound, and the first answer counts.
"""
from __future__ import annotations

import json
import os
import select
import subprocess
import sys

PLANS: tuple[tuple[float, dict[str, str]], ...] = ((1.0, {}), (3.0, {"cond-var-split-quant": "agg"}), (15.0, {"decision": "internal"}), (10.0, {}),
         (45.0, {"decision": "internal", "simplification": "none"}),       # from here on only a few queries, or a busy computer
         (60.0, {"decision": "internal", "arith-rewrite-equalities": "true"}),
         (300.0, {"decision": "internal"}))                                  # the slowest known query needs 40 s when nothing else runs
_helper: subprocess.Popen | None = None
_owner = 0           # the process that started it: a fork must not share the pipe


def check(smt2: str) -> str:
    for seconds, options in PLANS:
        if "cond-var-split-quant" in options and "(forall" not in smt2:
            continue
        r = _ask(smt2, options, seconds)
        if r != "unknown":
            return r
    return "unknown"


def _ask(smt2: str, options: dict, seconds: float, grace: float = 1.0) -> str:
    global _helper, _owner
    if _helper is None or _helper.poll() is not None or _owner != os.getpid():
        _helper = subprocess.Popen([sys.executable, "-m", "speccontract.second"], stdin=subprocess.PIPE,
                                   stdout=subprocess.PIPE, stderr=subprocess.DEVNULL)
        _owner = os.getpid()
        if not _read(_helper, 20.0):
            raise RuntimeError("the cvc5 helper did not start")
    assert _helper.stdin
    _helper.stdin.write(json.dumps([smt2, options, int(seconds * 1000)]).encode() + b"\n")
    _helper.stdin.flush()
    line = _read(_helper, seconds + grace)
    if not line:
        _helper.kill()
        _helper.wait()
        _helper = None
        return "unknown"
    r = json.loads(line)
    if r.startswith("error"):
        raise RuntimeError(r)
    return r


def _read(helper: subprocess.Popen, seconds: float) -> bytes:
    assert helper.stdout
    ready, _, _ = select.select([helper.stdout], [], [], seconds)
    return helper.stdout.readline() if ready else b""


def _solve(smt2: str, options: dict, ms: int) -> str:
    import cvc5
    s = cvc5.Solver(cvc5.TermManager())
    s.setOption("tlimit-per", str(ms))
    s.setOption("incremental", "false")         # one question each time, so it may simplify more
    for k, v in options.items():
        s.setOption(k, v)
    s.setLogic("ALL")
    p = cvc5.InputParser(s)
    p.setStringInput(cvc5.InputLanguage.SMT_LIB_2_6, smt2, "query")
    sm, last = p.getSymbolManager(), "unknown"
    while True:
        cmd = p.nextCommand()
        if cmd.isNull():
            return last
        if cmd.getCommandName() == "set-logic":
            continue
        r = str(cmd.invoke(s, sm)).strip()
        if r.startswith("unknown"):
            last = "unknown"
        elif r in ("sat", "unsat"):
            last = r
        elif r.startswith("(error"):
            return "error: " + r


def main():
    import cvc5  # noqa: F401  (loaded before the first question so that its start-up time is not counted)
    print("ready", flush=True)
    for line in sys.stdin:
        smt2, options, ms = json.loads(line)
        try:
            r = _solve(smt2, options, ms)
        except Exception as x:
            r = f"error: {str(x)[:200]}"
        print(json.dumps(r), flush=True)


if __name__ == "__main__":
    main()

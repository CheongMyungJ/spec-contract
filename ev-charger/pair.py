"""Runs two plugin runs side by side, one request at a time each, from the end of a first run. usage: pair.py FIRST ARM ARM
A run that ever uses more than HEAVY MB is 'heavy' from then on; no other run starts a further request beside it until it has finished.
Nothing is stopped in the middle of a request. Prints no grading results."""
import json, os, subprocess, sys, time
HERE = os.path.dirname(os.path.abspath(__file__)); os.chdir(HERE)
HEAVY, STEP, LAST = int(os.environ.get("HEAVY", 4000)), float(os.environ.get("STEP", 20)), 10
first, arms = sys.argv[1], sys.argv[2:]


def alive(a):
    try:
        return b"run.py" in open(f"/proc/{open(a + '.pid').read().strip()}/cmdline", "rb").read()
    except OSError:
        return False


def at(a):
    """the last request this run has finished"""
    done = {json.loads(l)["label"] for l in open(f"runs/{a}/log.jsonl")}
    return max([k for k in range(1, LAST + 1) if f"{k}-end" in done], default=0)


def mem(a):
    """MB used by all processes of a run (its own process namespace)"""
    try:
        ns, kb = os.readlink(f"/proc/{open(a + '.pid').read().strip()}/ns/pid_for_children"), 0
    except OSError:
        return 0
    for p in filter(str.isdigit, os.listdir("/proc")):
        try:
            if os.readlink(f"/proc/{p}/ns/pid") == ns:
                kb += next(int(l.split()[1]) for l in open(f"/proc/{p}/smaps_rollup") if l.startswith("Pss:"))
        except (OSError, StopIteration):
            pass
    return kb // 1024


def say(*x):
    print(time.strftime("%FT%TZ", time.gmtime()), *x, flush=True)


def may_start(a, left, running, heavy):
    """left: runs with requests to do. Without a heavy one they go side by side; else one at a time, a heavy one first, once the others stand still."""
    if not heavy & set(left):
        return True
    return a == min(left, key=lambda b: (b not in heavy, b)) and not running - {a}


def main():
    while alive(first):
        time.sleep(STEP)
    if at(first) < LAST:
        return say(f"{first} ended after request {at(first)}: nothing started")
    peak, tried, waits = dict.fromkeys(arms, 0), {}, set()
    while any(at(a) < LAST or alive(a) for a in arms):
        for a in arms:
            if alive(a):
                m = mem(a)
                if m > HEAVY >= peak[a]:
                    say(f"{a} is heavy: {m} MB in request {at(a) + 1}")
                peak[a] = max(peak[a], m)
                continue
            k = at(a) + 1
            if k > LAST:
                continue
            if tried.get(a) == k:
                return say(f"{a} ended without finishing request {k}: look at it")
            if not may_start(a, [b for b in arms if at(b) < LAST], {b for b in arms if alive(b)}, {b for b in arms if peak[b] > HEAVY}):
                if (a, k) not in waits:
                    waits.add((a, k)); say(f"{a} waits before request {k}; peaks so far {peak}")
                continue
            tried[a] = k
            say(f"{a} starts request {k}; peaks so far {peak}")
            subprocess.run(["./start.sh", f"{a}:{k}"], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        time.sleep(STEP)
    say("all finished; peaks", peak)


if __name__ == "__main__":
    main()

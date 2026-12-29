"""Runs one headless session that sees only its own folder. Model and effort are fixed here."""
import json, os, subprocess, time
from pathlib import Path
HERE = Path(__file__).parent
MODEL = "reference"
PLUGIN = "/opt/spec-contract-b2eaf4d"
# $1 folder, $2 place where the session sees it, $3 session records, $4 its own /tmp; everything else of the experiment is hidden
JAIL = ('mount --bind "$3" /root/.claude/projects && mount -t tmpfs tmpfs "$PLUGIN_HIDE" && mount -t tmpfs tmpfs /home/user && mount --bind "$1" /srv && mount --bind "$4" /mnt '
        '&& mount -t tmpfs tmpfs /work && mkdir -p "$2" && mount --move /srv "$2" && mount -t tmpfs tmpfs /tmp && mount --move /mnt /tmp && cd "$2" && shift 4 && exec "$@"')
def lines(projects, session):
    return sum(len(f.read_text(encoding="utf-8").splitlines()) for f in Path(projects).glob(f"*/{session}.jsonl")) if session else 0
def said(projects, session, skip=0):
    out = []
    for f in Path(projects).glob(f"*/{session}.jsonl"):
        for l in f.read_text(encoding="utf-8").splitlines()[skip:]:
            d = json.loads(l); m = d.get("message") or {}
            if d.get("type") == "assistant" and not d.get("isSidechain") and m.get("stop_reason") == "end_turn":
                out += [x["text"].strip() for x in m.get("content") or [] if x.get("type") == "text" and x["text"].strip()]
    return "\n\n---\n\n".join(dict.fromkeys(out))
def run(out, folder, prompt, effort="medium", tools="Bash Read Write Edit Grep Glob Agent Task Skill", timeout=3600, resume=None, view="project", tries=3, before=0.0, model=None, plugin=0):          # plugin 0: hidden, 1: the tool can be called, 2: loaded into the session
    """out: folder for the records of this session. Returns the record; a finished one is not run again."""
    out = Path(out); rec = out / "result.json"
    if rec.exists():
        return json.loads(rec.read_text(encoding="utf-8"))
    for d in ("projects", "tmp"):
        (out / d).mkdir(parents=True, exist_ok=True)
    env = dict(os.environ, ANTHROPIC_MODEL=model or MODEL, CLAUDE_CODE_EFFORT_LEVEL=effort, SPECC_VENV="/root/.cache/specc/venv", BASH_DEFAULT_TIMEOUT_MS="2400000", BASH_MAX_TIMEOUT_MS="3600000", PLUGIN_HIDE=PLUGIN + ("/projects" if plugin else ""))
    cmd = ["claude", "-p", "--strict-mcp-config", "--output-format", "json", "--permission-mode", "acceptEdits"] + (["--allowedTools", tools] if tools else ["--tools", ""]) + (["--resume", resume] if resume else []) + (["--plugin-dir", PLUGIN] if plugin == 2 else [])
    lost, skip = 0.0, lines(out / "projects", resume)
    for a in range(tries):
        t = time.time()
        try:
            r = subprocess.run(["unshare", "-m", "-p", "-f", "--mount-proc", "--kill-child", "bash", "-c", JAIL, "jail", str(folder), f"/work/{view}", str(out / "projects"), str(out / "tmp"), *cmd], input=prompt, capture_output=True, text=True, timeout=timeout, env=env)
            d = json.loads(r.stdout)
            if not d.get("is_error"):
                break
            why = str(d.get("result"))[:300]; lost += d.get("total_cost_usd") or 0
        except (subprocess.TimeoutExpired, json.JSONDecodeError) as x:
            why = f"{type(x).__name__} {str(x)[:200]} {(r.stderr[-300:] if 'r' in locals() else '')}"
        print(out.name, "retry", a, why, flush=True); time.sleep(20 * (a + 1))
    else:
        return {"failed": why, "cost": 0}
    d = {"prompt": prompt, "message": said(out / "projects", d["session_id"], skip) or d["result"], "session": d["session_id"], "cost": round(d["total_cost_usd"] - before, 4), "total": d["total_cost_usd"], "lost": round(lost, 4),
         "wall": round(time.time() - t), "turns": d.get("num_turns"), "retries": a, "models": sorted((d.get("modelUsage") or {}))}
    rec.write_text(json.dumps(d, ensure_ascii=False, indent=1), encoding="utf-8")
    return d

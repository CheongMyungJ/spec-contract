"""Runs one arm of the pilot. usage: run.py ARM [last stage]. Continues where it stopped."""
import json, os, shutil, subprocess, sys, time
from pathlib import Path
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import grade as G

HERE = Path(__file__).parent
KEY = Path(os.environ.get("EXP_KEY") or (HERE / ".key").read_text().strip())
ARM = sys.argv[1]                       # A1, B1, B2, C1 ...: the letter is the method, the number is the repetition
HOW = ARM[0]
RUN = HERE / os.environ.get("EXP_RUNS", "runs") / ARM
WS = Path((RUN / "ws").read_text()) if (RUN / "ws").exists() else HERE.parent / f"w{os.urandom(4).hex()}" / "ctrl"
PLUGIN = "/opt/spec-contract-b2eaf4d"       # a frozen copy, outside /tmp because a session sees an empty /tmp
LIMIT, FIXES, ANSWERS = float(os.environ.get("EXP_LIMIT", 80)), 3, 3
fields, intents, tests, requests = G.load(KEY)
LAST = int(sys.argv[2]) if len(sys.argv) > 2 else len(requests)
for d in (RUN / "raw", RUN / "snap", WS / "requests", WS / "bugs", WS.parent / "desk"):
    d.mkdir(parents=True, exist_ok=True)
(RUN / "ws").write_text(str(WS))
VIEW = Path("/work") / WS.parent.name        # the only place a session can see: the scratchpad and /tmp are hidden from it
VIEW.mkdir(parents=True, exist_ok=True)
(RUN / "tmp").mkdir(exist_ok=True)
(RUN / "projects").mkdir(exist_ok=True)       # session records of the other arms and of the author stay out of sight, too
JAIL = 'mount --bind "$3/../projects" /root/.claude/projects && mount --bind "$1" "$2" && mount --bind "$3" /mnt && mount -t tmpfs tmpfs /tmp && mount --move /mnt /tmp && cd "$2/$4" && shift 4 && exec "$@"'
LOG = RUN / "log.jsonl"
done = {json.loads(l)["label"]: json.loads(l) for l in LOG.read_text().splitlines()} if LOG.exists() else {}
total = {}
for x in done.values():
    if x.get("session"):
        total[x["session"]] = max(total.get(x["session"], 0), x["session_cost"])


def log(label, **x):
    done[label] = {"label": label, "arm": ARM, "at": round(time.time()), **x}
    with LOG.open("a") as f:
        f.write(json.dumps(done[label], ensure_ascii=False) + "\n")
    print(ARM, label, {k: v for k, v in x.items() if k in ("cost", "wall", "asked", "failed_n", "gate", "stage")}, flush=True)
    return done[label]


def snap(label):
    to = RUN / "snap" / label
    if not to.exists():
        shutil.copytree(WS, to, ignore=shutil.ignore_patterns("*.so", "*.o", "proof"))


def restore(before):
    for p in WS.iterdir():
        shutil.rmtree(p) if p.is_dir() and not p.is_symlink() else p.unlink()
    shutil.copytree(before, WS, dirs_exist_ok=True)


def ask(label, phase, stage, prompt, resume=None, sub="ctrl", plugin=False, tools="Bash Read Write Edit Grep Glob Agent Task Skill"):
    if label in done:
        return done[label]
    if sum(x.get("cost", 0) for x in done.values()) > LIMIT:
        raise SystemExit(f"{ARM}: over the cost limit")
    cmd = ["claude", "-p", "--strict-mcp-config", "--output-format", "json", "--permission-mode", "acceptEdits"]
    cmd += ["--allowedTools", tools] if tools else ["--tools", ""]
    cmd += (["--resume", resume] if resume else []) + (["--plugin-dir", PLUGIN] if plugin else [])
    before, lost, skip = RUN / "before" / label, 0.0, lines(resume)
    if resume is None and sub == "ctrl":
        if before.exists():
            restore(before)
        else:
            shutil.rmtree(RUN / "before", ignore_errors=True)
            shutil.copytree(WS, before)
    for attempt in range(4):
        if attempt and resume is None and sub == "ctrl":
            restore(before)
        t = time.time()
        try:
            r = subprocess.run(["unshare", "-m", "bash", "-c", JAIL, "jail", str(WS.parent), str(VIEW), str(RUN / "tmp"), sub, *cmd], input=prompt, capture_output=True, text=True, timeout=float(os.environ.get("EXP_TIMEOUT", 3600)))
            d = json.loads(r.stdout)
            if not d.get("is_error"):
                break
            why = str(d.get("result"))[:300]
            lost += d.get("total_cost_usd") or 0 if resume is None else 0
        except (subprocess.TimeoutExpired, json.JSONDecodeError) as x:
            why = f"{type(x).__name__}: {str(x)[:200]}"
        print(ARM, label, "retry", attempt, why, flush=True)
        time.sleep(30 * (attempt + 1))
    else:
        raise SystemExit(f"{ARM}: {label} failed: {why}")
    wall = time.time() - t
    s, c = d["session_id"], d["total_cost_usd"]
    cost, total[s] = c - total.get(s, 0), c
    (RUN / "raw" / f"{label}.json").write_text(json.dumps({"prompt": prompt, **d}, ensure_ascii=False, indent=1))
    d["result"] = (said(s, skip) or d["result"]) if phase == "refine" else d["result"]
    return log(label, phase=phase, stage=stage, wall=round(wall), cost=round(cost, 4), session=s, session_cost=c, turns=d.get("num_turns"),
               out=d["usage"]["output_tokens"], result=d["result"], retries=attempt, lost=round(lost, 4))


ANSWER = """당신은 소형 제어기의 제품 담당자입니다. 아래 '의도'가 당신이 머릿속에 가진 진짜 뜻입니다. 개발팀이 보낸 메시지에 답하세요.

규칙:
- 메시지가 묻거나 확인을 청한 것에만 답합니다. "이렇게 정했다", "이렇게 가정했다"고 보여 준 내용이나 표에 적힌 상황이 의도와 다르면 바로잡습니다.
- 묻지도 보여 주지도 않은 것은, 빠졌다는 사실을 알더라도 먼저 말하지 않습니다. 답에 필요한 만큼만 말하고, 묻지 않은 다른 경우로 설명을 넓히지 않습니다. 틀린 것을 바로잡을 때도 그 문장만 바로잡습니다.
- 의도에 없는 것을 물으면 "정한 것 없음. 알아서 해 주세요"라고 답합니다. 지어내지 않습니다.
- 바쁜 사람처럼 짧게, 상대의 번호에 맞춰 답합니다. 의도의 번호(I1-1 같은 것)나 이 규칙은 언급하지 않습니다.

지금까지 보낸 요청:
{requests}

의도:
{intents}

인터페이스 필드:
{fields}

개발팀의 메시지:
<message>
{message}
</message>

JSON 하나만 출력하세요: {{"asked": 메시지에 들어 있는 질문과 확인 요청의 수 (표의 상황은 표 전체를 1개로), "answer": "답변"}}
질문도 확인 요청도 없으면 asked는 0이고 answer는 빈 문자열입니다."""


def said(session, skip):
    """Everything a session told the person since line `skip` of its record. A late background notice makes a turn of its own,
    and the questions are then in the message before the last one."""
    out = []
    for f in (RUN / "projects").glob(f"*/{session}.jsonl"):
        for l in f.read_text(encoding="utf-8").splitlines()[skip:]:
            d = json.loads(l)
            m = d.get("message") or {}
            if d.get("type") == "assistant" and not d.get("isSidechain") and m.get("stop_reason") == "end_turn":
                out += [x["text"].strip() for x in m.get("content") or [] if x.get("type") == "text" and x["text"].strip()]
    return "\n\n---\n\n".join(dict.fromkeys(out))


def lines(session):
    return sum(len(f.read_text(encoding="utf-8").splitlines()) for f in (RUN / "projects").glob(f"*/{session}.jsonl")) if session else 0


def refine(k):
    text = requests[k - 1]["text"]
    ctx = (f"- 이번 요청은 requests/{k}.md에 있습니다. 이전 요청은 requests/, 받은 버그 신고는 bugs/, 인터페이스는 controller.h, 현재 구현은 controller.c입니다 (아직 없을 수 있습니다). 코드는 고치지 마세요.\n"
           "- 이 환경에는 질문 도구가 없습니다. 제품 담당자에게 물을 것은 답변에 번호를 붙여 적고 끝내면, 답을 받아 이어서 진행합니다.\n"
           "- 개발자가 {doc}만 보고 구현할 수 있어야 합니다. bugs/의 신고 중 아직 반영되지 않은 것도 함께 반영하세요.\n- 이 폴더 밖은 보지 마세요.")
    if HOW == "B":
        p = ("소형 임베디드 제어기에 새 요청이 들어왔습니다. 개발자에게 넘기기 전에 요구사항을 requirements.md에 정리해 주세요 (없으면 만들고, 있으면 이번 요청을 반영해 고칩니다).\n\n"
             f"요청:\n{text}\n\n- 모호한 점, 빠진 상황, 기존 요구사항과 부딪치는 점을 찾아 제품 담당자에게 질문하세요.\n" + ctx.format(doc="requirements.md"))
    else:
        p = f"/spec-contract:spec {text}\n\n- Spec 프로젝트는 spec 폴더입니다 (없으면 새로 만드세요).\n" + ctx.format(doc="spec/docs")
    r = ask(f"{k}-refine-0", "refine", k, p, plugin=HOW == "C")
    for n in range(1, ANSWERS + 1):
        ok = G.alive(intents, k)
        q = ask(f"{k}-answer-{n}", "answer", k, ANSWER.format(
            requests="\n".join(f"{x['stage']}. {x['text']}" for x in requests[:k]), intents="\n".join(f"- {i['text']}" for i in ok.values()),
            fields="\n".join(f"- {f['name']}: {f['comment']}" for f in fields if f["stage"] <= k), message=r["result"]), sub="desk", tools="")
        s = q["result"]
        a = json.loads(s[s.index("{"):s.rindex("}") + 1])
        if f"{k}-qa-{n}" not in done:
            log(f"{k}-qa-{n}", phase="qa", stage=k, asked=a["asked"], answer=a["answer"])
        if not a["asked"]:
            break
        end = "\n\n이번이 마지막 답변입니다. 남은 것은 합리적으로 판단해 마무리하세요." if n == ANSWERS else "\n\n이어서 진행해 주세요. 더 물을 것이 있으면 다시 적어 주세요."
        r = ask(f"{k}-refine-{n}", "refine", k, f"제품 담당자의 답변입니다 (이름: 담당자, 날짜: 2026-12-26).\n\n{a['answer']}{end}", resume=r["session"], plugin=HOW == "C")
    if HOW == "C" and f"{k}-gate" not in done:
        g = subprocess.run([f"{PLUGIN}/scripts/specc", "-C", str(WS / "spec"), "gate"], capture_output=True, text=True, timeout=7200)
        log(f"{k}-gate", phase="gate", stage=k, gate=[l for l in g.stdout.splitlines() if l.startswith(("PASS", "FAIL"))][-1:], text=g.stdout[-3000:])
    snap(f"{k}-1-refined")


DEV = """소형 임베디드 제어기를 C로 개발하고 있습니다. 이번에 할 일은 requests/{k}.md의 요청을 controller.c에 구현하는 것입니다.

- 인터페이스는 controller.h입니다 (이번 요청에 맞춰 필드가 늘었을 수 있습니다). 이 파일은 고치지 마세요. 구현은 controller.c 하나에 넣으세요.
- 이전 요청(requests/)과 그동안 받은 버그 신고(bugs/)의 내용도 계속 지켜져야 합니다. 이번 요청이 바꾼 부분은 이번 요청이 우선입니다.
{doc}- 질문할 수 없습니다. 정해지지 않은 것은 합리적으로 판단하세요.
- 시험을 직접 작성해 통과시킨 뒤 끝내세요. 이 폴더 밖은 보지 마세요.

마지막에 무엇을 구현했고 무엇을 스스로 판단했는지 짧게 알려 주세요."""
DOC = {"A": "", "B": "- requirements.md는 제품 담당자에게 확인하며 정리한 요구사항입니다. 이 문서를 기준으로 구현하세요.\n",
       "C": "- spec/docs/는 제품 담당자에게 확인하며 정리한 요구사항입니다 (README.md부터 보세요). 이 문서를 기준으로 구현하세요.\n"}


def check(k, n):
    label = f"{k}-grade-{n}"
    if label not in done:
        src = WS / "controller.c"
        r = G.grade(KEY, src, k) if src.exists() else {"build": "no controller.c", "ran": [], "failed": {"none": {"step": "0", "msg": "controller.c가 없다"}}}
        by, kinds = {t["id"]: t for t in tests}, {i["id"]: i for i in intents}
        broken = sorted({by[t]["intents"][0] for t in r["failed"] if t in by})      # the first is what the test checks
        shown = sorted({by[t]["intents"][0] for t in r["ran"]})
        log(label, phase="grade", stage=k, build=r["build"], ran=len(r["ran"]), failed=r["failed"], failed_n=len(r["failed"]), intents=len(shown), shown=shown, broken=broken,
            kinds={x: sum(kinds[i]["kind"] == x for i in broken) for x in ("stated", "implied", "unstated")}, old=[i for i in broken if kinds[i]["stage"] < k])
        snap(f"{k}-{2 + n}-graded")
    return done[label]


def stage(k):
    if f"{k}-end" in done:
        return
    if f"{k}-refine-0" not in done and f"{k}-dev" not in done:
        (WS / "requests" / f"{k}.md").write_text(requests[k - 1]["text"] + "\n", encoding="utf-8")
        (WS / "controller.h").write_text(G.header(fields, k), encoding="utf-8")
    if HOW != "A":
        refine(k)
    d = ask(f"{k}-dev", "dev", k, DEV.format(k=k, doc=DOC[HOW]))
    g, by = check(k, 0), {t["id"]: t for t in tests}
    for n in range(1, FIXES + 1):
        if not g["failed"]:
            break
        rows = []
        for i, (t, bad) in enumerate(g["failed"].items(), 1):
            rows.append(f"{i}. {by[t]['report'] if t in by else '컴파일되지 않습니다.'}\n   실제: " + bad["msg"] + (f"\n{g['build']}" if g["build"] and i == 1 else ""))
        text = "\n".join(rows)
        if n == 1:
            (WS / "bugs" / f"{k}.md").write_text(f"# 요청 {k}을 구현한 뒤 받은 신고 (제품 담당자가 맞다고 확인함)\n\n{text}\n", encoding="utf-8")
        elif f"{k}-fix-{n}" not in done and (new := [t for t in g["failed"] if t not in done[f"{k}-grade-0"]["failed"]]):
            with (WS / "bugs" / f"{k}.md").open("a") as f:
                f.write("\n고친 뒤 새로 생긴 문제:\n" + "\n".join(f"- {by[t]['report']}" for t in new if t in by) + "\n")
        ask(f"{k}-fix-{n}", "fix", k, f"구현한 제어기를 써 본 사용자가 다음 문제를 신고했습니다. 제품 담당자가 모두 맞는 신고라고 확인했습니다. 이전 문서와 다르면 신고가 맞습니다. 모두 고쳐 주세요. 신고에 없는 동작은 바꾸지 마세요.\n\n{text}", resume=d["session"])
        g = check(k, n)
    log(f"{k}-end", phase="end", stage=k, left=len(g["failed"]))


for k in range(1, LAST + 1):
    stage(k)
print(ARM, "finished", round(sum(x.get("cost", 0) for x in done.values()), 2), flush=True)

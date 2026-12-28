"""Method B on the pilot chapters, one after the other: refine -> up to three answers. Continues where it stopped. usage: run.py [WAY] [IOC SNC WPR]"""
import json, shutil, sys, time
from pathlib import Path
import sess
H = Path(__file__).parent; C = json.loads((H / "items/chapters.json").read_text()); OWN = {x["key"]: x["text"] for x in json.loads((H / "items/own.json").read_text())}
R = H / "runs/B1"; W = R / "w"; LIMIT, ANSWERS = 220, 3
TOPIC = {"IOC": "I/O 명령의 공통 규칙과 읽기, 비교, 할당 해제, Flush", "SNC": "Sanitize 명령", "WPR": "네임스페이스 쓰기 보호"}
def request(c):
    return (f"이번에는 {TOPIC.get(c["id"], c["title"])} 부분입니다. 아래 NVMe 1.4c 규격 문장을 모두 지키고, 그 밑에 적은 우리 제품만의 규칙도 넣어 주세요.\n\n## 규격 문장\n\n"
            + "\n".join(f"{n}. ({s['section']}절, {s['page']}쪽) {' '.join(s['text'].split())}" for n, s in enumerate(c["source"], 1))
            + "\n\n## 우리 제품만의 규칙\n\n" + "\n".join(f"{n}. {OWN[x['key']]}" for n, x in enumerate(c["own"], 1)))
P = """NVMe SSD 컨트롤러 펌웨어에 새 요청이 들어왔습니다. 개발자에게 넘기기 전에 요구사항을 requirements/에 정리해 주세요 (없으면 만들고, 있으면 이번 요청을 반영해 고칩니다).

요청:
{text}

- 모호한 점, 빠진 상황, 기존 요구사항과 부딪치는 점을 찾아 제품 담당자에게 질문하세요.
- 이번 요청은 requests/{k}.md에 있습니다. 이전 요청은 requests/, 규격 전문은 standard/nvme-1.4c.txt입니다 (pdf에서 뽑은 텍스트).
- 이 환경에는 질문 도구가 없습니다. 제품 담당자에게 물을 것은 답변에 번호를 붙여 적고 끝내면, 답을 받아 이어서 진행합니다.
- 개발자가 requirements/만 보고 구현할 수 있어야 합니다. 주제마다 파일 하나로 나누고 requirements/README.md에 목차를 두세요. 한국어로 쓰되 규격의 용어와 필드 이름은 그대로 씁니다.
- 이 폴더 밖은 보지 마세요."""
A = """당신은 NVMe SSD 제품의 담당자입니다. 아래 '의도'와 '정해 둔 해석'이 당신이 머릿속에 가진 진짜 뜻입니다. 펌웨어 팀이 보낸 메시지에 답하세요.

규칙:
- 메시지가 묻거나 확인을 청한 것에만 답합니다. "이렇게 정했다", "이렇게 가정했다"고 보여 준 내용이나 표에 적힌 상황이 의도나 정해 둔 해석과 다르면 바로잡습니다.
- 묻지도 보여 주지도 않은 것은, 빠졌다는 사실을 알더라도 먼저 말하지 않습니다. 답에 필요한 만큼만 말하고, 묻지 않은 다른 경우로 설명을 넓히지 않습니다. 틀린 것을 바로잡을 때도 그 문장만 바로잡습니다.
- 규격에 답이 있는 것을 물으면 "규격대로 해 주세요"라고 답합니다. 의도, 정해 둔 해석, 규격 어디에도 없는 것을 물으면 "정한 것 없음. 알아서 해 주세요"라고 답합니다. 지어내지 않습니다.
- 바쁜 사람처럼 짧게, 상대의 번호에 맞춰 답합니다. 의도의 번호(P5-1 같은 것)나 이 규칙은 언급하지 않습니다.

지금까지 보낸 요청 가운데 우리 제품만의 규칙:
{requests}

의도:
{intents}

정해 둔 해석 (규격이 스스로 어긋나거나 모호한 곳):
{decisions}

펌웨어 팀의 메시지:
<message>
{message}
</message>

JSON 하나만 출력하세요: {{"asked": 메시지에 들어 있는 질문과 확인 요청의 수 (표의 상황은 표 전체를 1개로), "answer": "답변"}}
질문도 확인 요청도 없으면 asked는 0이고 answer는 빈 문자열입니다."""
spent = lambda: sum(json.loads(f.read_text()).get("cost", 0) for f in R.glob("*/result.json"))
def step(name, *a, **k):
    """A refine step that breaks off is undone and tried again, so that nothing is left half written."""
    out, keep = R / name, R / "before" / name; prev = k.pop("prev", None)
    if not (out / "result.json").exists():
        if spent() > LIMIT: raise SystemExit("over the cost limit")
        doc = W / "requirements"
        if "refine" in name and not keep.exists():
            shutil.rmtree(R / "before", ignore_errors=True); keep.mkdir(parents=True)
            if doc.exists(): shutil.copytree(doc, keep / "requirements")
        for n in range(6):
            if "refine" in name:
                shutil.rmtree(doc, ignore_errors=True); shutil.rmtree(out, ignore_errors=True)
                if (keep / "requirements").exists(): shutil.copytree(keep / "requirements", doc)
                if prev: shutil.copytree(R / prev / "projects", out / "projects")
            d = sess.run(out, *a, tries=1, **k)
            if not d.get("failed"): break
            time.sleep(60 * 2 ** n)
        else: raise SystemExit("failed")
    d = json.loads((out / "result.json").read_text()); print(time.strftime("%H:%M"), name, d["cost"], d["wall"], d["turns"], flush=True); return d
def chapter(k, c):
    if (R / "snap" / c["id"]).exists(): return
    (W / "requests").mkdir(parents=True, exist_ok=True); (W / "standard").mkdir(exist_ok=True); (R / "desk").mkdir(exist_ok=True)
    shutil.copy(H / "standard.txt", W / "standard/nvme-1.4c.txt"); text = request(c); (W / f"requests/{k}.md").write_text(text + "\n", encoding="utf-8")
    r = step(f"{k}-refine-0", W, P.format(text=text, k=k), timeout=5400); seen = C[:k]
    for n in range(1, ANSWERS + 1):
        q = step(f"{k}-answer-{n}", R / "desk", A.format(message=r["message"], requests="\n".join(f"- {OWN[x['key']]}" for y in seen for x in y["own"]), intents="\n".join(f"- {x['text']}" for y in seen for x in y["own"]),
                 decisions="\n".join(f"- {d['question']} → {d['choice']}" for d in {d["id"]: d for y in seen for d in y["decisions"]}.values())), tools="")
        s = q["message"]; a = json.loads(s[s.index("{"):s.rindex("}") + 1], strict=False)
        if not a["asked"] and not a["answer"].strip(): break      # (the full run stopped at asked 0 alone: once, 14-answer-2, a correction was not delivered)
        end = "이번이 마지막 답변입니다. 남은 것은 합리적으로 판단해 마무리하세요." if n == ANSWERS else "이어서 진행해 주세요. 더 물을 것이 있으면 다시 적어 주세요."
        r = step(f"{k}-refine-{n}", W, f"제품 담당자의 답변입니다 (이름: 담당자, 날짜: 2026-12-27).\n\n{a['answer']}\n\n{end}", resume=r["session"], timeout=5400, before=r["total"], prev=f"{k}-refine-{n-1}")
    shutil.copytree(W / "requirements", R / "snap" / c["id"])
if __name__ == "__main__":
    only = sys.argv[1:] or [c["id"] for c in C]
    for k, c in enumerate(C, 1):
        if c["id"] in only: chapter(k, c)
    print("total", round(spent(), 2))

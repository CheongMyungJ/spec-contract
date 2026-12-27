"""The same request without the document: what does knowledge of NVMe alone find? usage: closed.py ID..."""
import json, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import sess
H = Path(__file__).parent
P = """NVMe 컨트롤러 펌웨어에 새 요청이 들어왔습니다. NVMe 1.4 규격을 따르는 SSD입니다. 개발자에게 넘기기 전에 요구사항을 정리하려고 합니다.

요청:
{text}

- 모호한 점, 빠진 상황, NVMe 규격이나 기존 요구사항과 부딪치는 점을 찾아 제품 담당자에게 질문하세요.
- 기존 요구사항 문서는 아직 받지 못했습니다. NVMe 규격에 대해 아는 것으로 판단해, 부딪칠 만한 규칙과 상황을 되도록 구체적으로 적으세요.
- 파일이나 인터넷은 볼 수 없습니다. 답변만 적으세요."""
items = {x["id"]: x for f in (H / "author").glob("*/items.json") for x in json.loads(f.read_text(encoding="utf-8"))}
def one(i):
    W = H / "closed" / i / "w"; W.mkdir(parents=True, exist_ok=True)
    r = sess.run(H / "closed" / i, W, P.format(text=items[i]["request"]), tools="", timeout=900)
    return i, r.get("cost"), r.get("wall"), r.get("models"), r.get("failed")
with ThreadPoolExecutor(6) as ex:
    for x in ex.map(one, sys.argv[1:] or [i for i in sorted(items) if i[0] == "T"]):
        print(*x, flush=True)

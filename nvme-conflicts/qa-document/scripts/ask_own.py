"""One session writes the product's own rules the way a product manager would ask for them. -> items/own.json"""
import json
from pathlib import Path
import sess
H = Path(__file__).parent; C = json.loads((H / "items/chapters.json").read_text())
P = """당신은 NVMe SSD 제품의 담당자입니다. 아래 규칙들은 당신이 머릿속에 가진 뜻입니다. 이것을 펌웨어 팀에 보내는 요청 글로 써 주세요.

- 규칙마다 1~3문장입니다. 규칙마다 무엇을 원하는지와 왜 원하는지가 드러나야 합니다. 규칙을 통째로 빠뜨리지 않습니다.
- 정형화된 요구사항 문장이 아니라, 회사 동료에게 메신저나 메일로 쓰듯 자연스러운 우리말로 씁니다. 규칙의 문장을 그대로 옮기지 않습니다.
- 실제 담당자가 보통 빠뜨리는 것은 빠뜨립니다. 규칙의 세부(값, 조건, 예외, 겹친 상황) 가운데 3분의 1쯤입니다. 예: 값을 "잠깐", "너무 오래"처럼 적거나, 어떤 상황에서만 해당하는지를 적지 않거나, 예외를 적지 않습니다. 틀린 내용을 적지는 않습니다.
- 빠뜨린 것을 omitted에 하나씩 적습니다. 빠뜨린 것이 없는 규칙이 있어도 됩니다.

규칙:
{rules}

JSON 하나만 출력하세요: [{{"key": "규칙의 key", "text": "요청 글", "omitted": ["빠뜨린 세부", ...]}}, ...]"""
rules = "\n".join(f"- key {x['key']} ({x['title']}): {x['text']}\n  이유: {x['why']}" for c in C for x in c["own"])
(H / "own").mkdir(exist_ok=True); r = sess.run(H / "own/rec", H / "own", P.format(rules=rules), tools="", effort="medium")
s = r["message"]; d = json.loads(s[s.index("["):s.rindex("]") + 1]); assert {x["key"] for x in d} == {x["key"] for c in C for x in c["own"]}
(H / "items/own.json").write_text(json.dumps(d, ensure_ascii=False, indent=1), encoding="utf-8"); print(r["cost"], r["wall"])
for x in d: print(x["key"], x["text"], "| 뺀 것:", x["omitted"])

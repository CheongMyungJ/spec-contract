"""Draws the figure of REPORT.md from data/ and runs/. usage: python3 figures.py"""
import json, statistics as S
from pathlib import Path
H = Path(__file__).resolve().parent; BLUE, GRAY, INK, SOFT, GRID = "#257de0", "#9a9a9a", "#191919", "#666666", "#e4e4e4"
load = lambda p: json.loads((H / p).read_text(encoding="utf-8"))
FONT = "font-family=\"'Apple SD Gothic Neo','Malgun Gothic','Noto Sans KR',NanumGothic,sans-serif\""
txt = lambda x, y, s, size=13, fill=INK, anchor="start", w=400: f'<text x="{x:.1f}" y="{y:.1f}" font-size="{size}" fill="{fill}" text-anchor="{anchor}" font-weight="{w}">{s}</text>'
ids = [t["id"] for t in load("tasks/tasks.json")]; seen = load("data/seen.json"); small = load("data/small.json"); res = lambda s, k: S.mean(load(f"runs/{i}-{s}/result.json")[k] for i in ids)
full = sum(len(f.read_text(encoding="utf-8")) for f in (H / "document").glob("NVME-*.md")); part = S.mean(small[i]["chars"] for i in ids); shown = lambda s: S.mean(seen[f"{i}-{s}"]["share_any"] for i in ids)
rows = [("문서 분량", part, full, lambda v: f"{v / 1e4:.0f}만 자"), ("Claude가 본 요구사항", shown("small"), shown("full"), lambda v: f"{v:.0f}개"), ("비용", res("small", "cost"), res("full", "cost"), lambda v: f"${v:.2f}"), ("소요 시간", res("small", "wall"), res("full", "wall"), lambda v: f"{v:.0f}초")]
X0, U, W, Hh = 150, 78, 760, 268; b = [txt(20, 28, "문서가 5배로 커졌을 때, 요청 하나를 처리하는 데 든 것", 14, w=600), txt(20, 48, "작은 C 문서를 1배로 놓은 C 문서의 배수", 12, SOFT)]
for v in range(0, 6): b += [f'<line x1="{X0 + v * U}" y1="66" x2="{X0 + v * U}" y2="222" stroke="{INK if v == 1 else GRID}" stroke-width="1"{" stroke-dasharray=\"3 3\"" if v == 1 else ""}/>', txt(X0 + v * U, 240, f"{v}배", 12, SOFT, "middle")]
for n, (name, a, c, f) in enumerate(rows):
    y, w = 78 + n * 38, c / a * U
    b += [txt(X0 - 12, y + 15, name, 13, INK, "end"), f'<path d="M{X0} {y}h{w - 4:.1f}a4 4 0 0 1 4 4v14a4 4 0 0 1 -4 4h{-(w - 4):.1f}z" fill="{GRAY if not n else BLUE}"/>', txt(X0 + w + 10, y + 15, f'<tspan font-weight="600">{c / a:.1f}배</tspan>  <tspan fill="{SOFT}">{f(a)} → {f(c)}</tspan>')]
    print(name, a, c, round(c / a, 2))
b.append(txt(20, 260, "실행 32회씩의 평균입니다. 찾은 모순은 두 문서 모두 24개 중 24개입니다.", 12, SOFT))
(H / "figures").mkdir(exist_ok=True); t = "문서가 5배로 커졌을 때 Claude가 본 요구사항, 비용, 시간의 배수"
(H / "figures/size.svg").write_text(f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {W} {Hh}" width="{W}" height="{Hh}" role="img" aria-label="{t}" {FONT}><title>{t}</title><rect width="{W}" height="{Hh}" fill="#ffffff"/>' + "".join(b) + "</svg>\n", encoding="utf-8")

"""Draws the two figures of REPORT.md from data/*.csv. usage: python3 figures.py"""
import csv
from pathlib import Path
H = Path(__file__).resolve().parent; COL = {"B": "#257de0", "C": "#f47230"}; INK, SOFT, GRID = "#191919", "#666666", "#e4e4e4"
read = lambda n: list(csv.DictReader((H / "data" / n).open(encoding="utf-8-sig")))
FONT = "font-family=\"'Apple SD Gothic Neo','Malgun Gothic','Noto Sans KR',NanumGothic,sans-serif\""
txt = lambda x, y, s, size=13, fill=INK, anchor="start", w=400: f'<text x="{x:.1f}" y="{y:.1f}" font-size="{size}" fill="{fill}" text-anchor="{anchor}" font-weight="{w}">{s}</text>'
line = lambda x1, y1, x2, y2, c=GRID, w=1: f'<line x1="{x1:.1f}" y1="{y1:.1f}" x2="{x2:.1f}" y2="{y2:.1f}" stroke="{c}" stroke-width="{w}"/>'


def svg(name, w, h, title, body):
    (H / "figures").mkdir(exist_ok=True)
    (H / "figures" / name).write_text(f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {w} {h}" width="{w}" height="{h}" role="img" aria-label="{title}" {FONT}><title>{title}</title><rect width="{w}" height="{h}" fill="#ffffff"/>' + "".join(body) + "</svg>\n", encoding="utf-8")


R = {r["실행"]: r for r in read("runs.csv")}; b = []
P = [("첫 구현이 의도와 어긋난 원인 (개)", "어긋난 원인", 12, 4, "{:.2f}"), ("비용 (달러)", "전체 비용 (달러)", 300, 100, "{:.0f}"), ("시간 (분)", "전체 시간 (분)", 1000, 250, "{:.0f}")]
W, GAP, X0 = 236, 38, 34
for p, (title, key, top, step, f) in enumerate(P):
    x0 = X0 + p * (W + GAP); sx = lambda v: x0 + v / top * W
    b.append(txt(x0, 26, title, 14, w=600))
    for v in range(0, top + 1, step):
        b += [line(sx(v), 46, sx(v), 206), txt(sx(v), 224, f"{v:,}", 12, SOFT, "middle")]
    for r, s in enumerate("BC"):
        y = 98 + r * 76; vals = sorted(float(R[f"{s}{i}"][key]) for i in ((3, 4, 5, 6) if s == "B" else (1, 2, 3, 4))); m = sum(vals) / 4
        if not p: b.append(txt(10, y + 5, s, 16, w=700))
        placed = []
        for v in vals:                                # equal or close values are stacked, not hidden
            d = next(d for d in (0, 13, -13, 26, -26) if all(abs(sx(v) - q) > 12 or d != e for q, e in placed)); placed.append((sx(v), d))
        b.append(line(sx(m), y - 24, sx(m), y + 24, INK, 2))
        b += [f'<circle cx="{q:.1f}" cy="{y + d}" r="5.5" fill="{COL[s]}" stroke="#ffffff" stroke-width="2"/>' for q, d in placed]
        far = m / top > .6; b.append(txt(max(sx(m), x0 + 22) if not far else sx(m), y - 31, "평균 " + f.format(m), 13, INK, "middle", 600))
b.append(txt(X0, 250, "점 하나가 실행 한 번, 세로선이 평균입니다. B는 보통의 Claude가 묻고 정리, C는 플러그인으로 정제입니다.", 12, SOFT))
svg("result.svg", X0 + 3 * W + 2 * GAP + 24, 264, "B와 C의 어긋난 원인, 비용, 시간", b)

Q = read("requests.csv"); avg = {s: [sum(float(q["전체(분)"]) for q in Q if q["실행"] in runs and int(q["요청"]) == k) / 4 for k in range(1, 11)] for s, runs in (("B", ("B3", "B4", "B5", "B6")), ("C", ("C1", "C2", "C3", "C4")))}
x, y = (lambda k: 60 + (k - 1) * 62), (lambda v: 230 - v / 200 * 180); b = [txt(20, 26, "요청 하나에 걸린 시간 (분, 4번 평균)", 14, w=600)]
for v in (0, 50, 100, 150, 200): b += [line(60, y(v), 618, y(v)), txt(50, y(v) + 4, str(v), 12, SOFT, "end")]
b += [txt(x(k), 250, str(k), 12, SOFT, "middle") for k in range(1, 11)] + [txt(339, 272, "요청 순서", 12, SOFT, "middle")]
for s, label in (("B", "B"), ("C", "C")):
    b.append('<polyline fill="none" stroke="%s" stroke-width="2" stroke-linejoin="round" stroke-linecap="round" points="%s"/>' % (COL[s], " ".join(f"{x(k):.1f},{y(v):.1f}" for k, v in enumerate(avg[s], 1))))
    b += [f'<circle cx="{x(k):.1f}" cy="{y(v):.1f}" r="4.5" fill="{COL[s]}" stroke="#ffffff" stroke-width="2"/>' for k, v in enumerate(avg[s], 1)]
    b.append(txt(x(10) + 12, y(avg[s][-1]) + 5, f"{label} {avg[s][-1]:.0f}분", 13, INK, w=600))
svg("time.svg", 700, 284, "요청 순서에 따른 시간", b)

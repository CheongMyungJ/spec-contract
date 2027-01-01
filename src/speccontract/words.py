"""Findings, and numbers in sentences. Needs nothing but Python, so that `specc compare` runs without an installation."""
from __future__ import annotations

import re
from dataclasses import dataclass


@dataclass
class Issue:
    level: str          # error | warn | info
    code: str
    where: str
    msg: str

    def __str__(self):
        return f"{self.level.upper():5} {self.code:<18} {self.where}: {self.msg}"


# Unit: what it measures, and its size in the smallest unit used here.
UNITS = {"ms": ("time", 1), "밀리초": ("time", 1), "초": ("time", 1000), "분": ("time", 60_000), "시간": ("time", 3_600_000),
         "mL": ("volume", 1), "ml": ("volume", 1), "L": ("volume", 1000), "리터": ("volume", 1000), "℃": ("heat", 1), "°C": ("heat", 1), "도": ("heat", 1),
         "%": ("share", 1), "퍼센트": ("share", 1), "mV": ("voltage", 1), "V": ("voltage", 1000), "mA": ("current", 1), "A": ("current", 1000), "W": ("power", 1),
         "mm": ("length", 1), "cm": ("length", 10), "g": ("weight", 1), "kg": ("weight", 1000),
         "us": ("time", .001), "µs": ("time", .001), "μs": ("time", .001), "ns": ("time", .000001), "일": ("time", 86_400_000), "주": ("time", 604_800_000),
         "개월": ("months", 1), "달": ("months", 1), "년": ("months", 12), "시": ("clock", 1),
         "바이트": ("data", 1), "KB": ("data", 1000), "MB": ("data", 1000**2), "GB": ("data", 1000**3), "TB": ("data", 1000**4),
         "KiB": ("data", 1024), "MiB": ("data", 1024**2), "GiB": ("data", 1024**3), "TiB": ("data", 1024**4), "비트": ("bits", 1),
         "Hz": ("rate", 1), "kHz": ("rate", 1000), "MHz": ("rate", 1000**2), "GHz": ("rate", 1000**3), "rpm": ("turns", 1), "IOPS": ("iops", 1),
         "건": ("items", 1), "개": ("items", 1), "회": ("times", 1), "번": ("times", 1), "배": ("ratio", 1), "명": ("people", 1), "원": ("money", 1)}
# A short unit is also how other words begin: `100 일반 사용자`, `2분의 1`, `3회사`, `2개정판`.
NOT = {"일": "반부정괄시치련단", "주": "기소문요의", "분": "의", "시": "점작도험스", "회": "사로", "개": "정발인별", "건": "물강", "번": "호", "배": "포치열터",
       "원": "인본자격", "달": "성", "명": "령세", "년": "도"}
QUANTITY = re.compile(r"(?<![\w.])(\d+(?:,\d{3})*(?:\.\d+)?)\s*(만|천)?\s*(" + "|".join(
    u + (f"(?![{NOT[u]}])" if u in NOT else "") for u in sorted(UNITS, key=len, reverse=True)) + r")?(?![A-Za-z])")
DATE = re.compile(r"\d+\s*년\s*\d+\s*월(\s*\d+\s*일)?|\d+\s*월\s*\d+\s*일")
CLOCK = re.compile(r"(\d\s*시)\s*\d+\s*분")


def quantities(text: str) -> dict:
    """Numbers as (what is measured, amount), with the words they were read from. A number without a unit measures nothing in particular."""
    out: dict[tuple[str, float], str] = {}
    for m in QUANTITY.finditer(CLOCK.sub(r"\1", DATE.sub(" ", re.sub(r"`[^`]*`", " ", text)))):
        kind, size = UNITS.get(m[3], ("", 1))
        out.setdefault((kind, round(float(m[1].replace(",", "")) * {"만": 10_000, "천": 1000}.get(m[2], 1) * size, 6)), m[0].strip())
    return out


RANGE = re.compile(r"(\d[\d,.]*)\s*([~∼–-])\s*(?=\d[\d,.]*\s*((?:만|천)?\s*(?:" + "|".join(sorted(UNITS, key=len, reverse=True)) + r")))")


def unheard(text: str, heard: str, strict=False) -> list[str]:
    """Quantities of `text` that `heard` does not mention, as they are written. `3번` may be the name of a thing, so it is never missed.

    A number without a unit in `heard` counts for any unit, unless `strict`: a long document has all small numbers somewhere.
    """
    have = quantities(RANGE.sub(r"\1\3\2", heard))             # `1~7일` mentions one day, too
    bare = {n for kind, n in have if not kind and not strict}
    return [w for (kind, n), w in quantities(text).items()
            if kind and n and (kind, n) not in have and (m := QUANTITY.fullmatch(w)) and (u := m[3]) != "번" and round(n / UNITS[u][1], 6) not in bare]


def wanted(text) -> str:
    """Without what was turned down: `12시간 전 말고 아침 8시`."""
    return re.sub(r"\d[\d,.]*\s*[가-힣A-Za-z%℃]{1,5}[^,.\d]{0,8}?(말고|아니라|아니고)", " ", str(text))

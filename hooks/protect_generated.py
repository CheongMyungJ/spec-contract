"""Blocks hand edits to files that only specc may write: docs/ and proof/ inside a spec project."""
import json
import sys
from pathlib import Path

path = (json.load(sys.stdin).get("tool_input") or {}).get("file_path")
if path:
    p = Path(path).resolve()
    for folder in p.parents:
        if folder.name in ("docs", "proof") and (folder.parent / "project.yaml").exists() and (folder.parent / "specs").is_dir():
            print(f"{p.name}은(는) specc가 생성하는 파일입니다. specs/ 또는 dictionary/의 YAML을 고친 뒤 `specc build`를 실행하세요.",
                  file=sys.stderr)
            sys.exit(2)

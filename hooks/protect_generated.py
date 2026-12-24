"""Blocks hand edits to files that only specc may write: docs/, proof/ and situations/ inside a spec project."""
import json
import sys
from pathlib import Path

BUILD = "specs/ 또는 dictionary/의 YAML을 고친 뒤 `specc build`를 실행하세요."
HOW = {"docs": BUILD, "proof": BUILD, "situations": "사람이 답한 기록이므로 답을 다시 받아 `specc situation-record`로 바꾸세요."}

path = (json.load(sys.stdin).get("tool_input") or {}).get("file_path")
if path:
    p = Path(path).resolve()
    for folder in p.parents:
        if folder.name in HOW and (folder.parent / "project.yaml").exists() and (folder.parent / "specs").is_dir():
            print(f"{p.name}은(는) specc가 쓰는 파일입니다. {HOW[folder.name]}", file=sys.stderr)
            sys.exit(2)

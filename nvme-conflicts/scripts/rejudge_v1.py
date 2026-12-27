import json, shutil, sys
from pathlib import Path
import sess
H=Path(__file__).parent; j=sys.argv[1]; W=H/f"v1/closed/_strict{j}"
if not W.exists(): W.mkdir(); shutil.copy(H/f"v1/closed/_judge{j}/key.json",W); shutil.copytree(H/f"v1/closed/_judge{j}/messages",W/"messages")
r=sess.run(H/f"v1/closed/_recstrict{j}",W,(H/"judge_closed.txt").read_text(),effort="high",tools="Bash Read Write Edit Grep Glob"); print(j,r.get("cost"),r.get("wall"),r.get("message",r.get("failed")))

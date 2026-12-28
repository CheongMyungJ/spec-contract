요청을 `requirements/`에 반영했고, 규격 문장 14개와 제품 규칙 3개가 모두 들어갔습니다. 답이 필요한 질문이 5개 있습니다. 해당 자리는 임시 값으로 채우고 **확인 필요**로 표시했습니다.

## 바뀐 문서

- **새 파일**
  - `security-commands.md`: Security Send와 Receive의 공통 규칙, 처리 중인 Send 기다리기
  - `get-lba-status.md`: 명령의 필드, 검사 순서, 스캔이 겹칠 때, 반환 데이터. `lba-status-log.md`에서 떼어 냈습니다.
- **크게 고친 파일**
  - `lba-status-log.md`: 추적 목록이 찼을 때
  - `rpmb.md`: 결과의 보관
- **맞춰 고친 파일**: README, `admin-commands.md`, `abort.md`, `completion-entry.md`, `controller-types.md`, `data-pointer-check.md`, `format-nvm.md`, `write-protection-commands.md`

## 질문

1. **Security Receive는 최대 얼마나 기다릴까요?** "너무 오래"의 기준이 없어 임시로 2초로 두었습니다.
2. **추적 목록이 찼는데 스캔이 아니라 실제 읽기 오류로 새 LBA가 나오면 어떻게 할까요?** 요청에는 스캔으로 찾은 쪽만 정해져 있습니다.
   - 임시로, 스캔으로 넣은 항목이 있으면 그중 하나를 빼고 실제 오류를 넣습니다.
   - 목록이 모두 실제 오류이면 새것을 넣지 않습니다. 이 LBA는 ATYPE 10h로는 나오지만 11h로는 나오지 않습니다.
3. **범위가 겹치지 않는 스캔도 돌려보낼까요?** 같은 네임스페이스에서 앞 스캔은 앞쪽 절반, 나중 스캔은 뒤쪽 절반을 훑는 경우입니다. 임시로 범위와 관계없이 SequenceError로 돌려보냅니다.
4. **TCG(Opal 등) 보안 프로토콜도 지원하나요?** 기존 요구사항에는 RPMB만 있는데, 요청의 "잠금 풀리기 전"은 TCG 잠금으로도 읽힙니다. 임시로 지원하지 않습니다. 지원한다면 1번 제품 규칙이 TCG의 명령 순서 규칙과 맞는지 다시 봐야 합니다.
5. **SPC-4 규격 원문을 받을 수 있을까요?** 규격 문장 2의 "지원하는 프로토콜 정보"는 형식을 SPC-4가 정하는데 `standard/`에 없습니다. 지금 표는 제가 아는 내용으로 적은 것이라 원문과 대조해야 합니다.

## 기존 내용과 부딪쳐 바꾼 것

- **목록이 넘칠 때:** 예전에는 가까운 범위를 합쳐 넓게 보고하게 했습니다. 이번 규칙과 맞지 않고, 이미 다시 쓴 LBA까지 보고될 수 있어 규격 문장 8, 9에도 어긋나므로 없앴습니다.
- **Get LBA Status의 NSID가 FFFFFFFFh일 때:** 상태를 Invalid Namespace or Format에서 Invalid Field in Command로 바꿨습니다. 규격의 권장이고 우리 공통 규칙과도 같습니다.

## 제가 정한 것 (다르면 알려 주세요)

- SequenceError로 끝난 Receive와 스캔은 DNR=0이라 다시 보낼 수 있습니다. 한도를 넘긴 Send는 중단하지 않고 끝까지 처리합니다.
- 받을 결과가 아예 없는 Receive도 SequenceError로 끝내지만 DNR=1로 구별합니다.
- RPMB 결과는 컨트롤러마다 따로 보관하고, Receive는 같은 컨트롤러의 Send만 기다립니다.
- 스캔이 겹치는지는 다른 컨트롤러에서 온 요청까지 함께 봅니다.

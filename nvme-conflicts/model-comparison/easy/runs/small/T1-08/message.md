요청을 반영해 `requirements/`를 고쳤고, 제품 담당자 확인이 필요한 7가지 질문을 아래에 적었습니다. 답을 받으면 그 내용을 반영해 이어서 진행하겠습니다.

## 기존 요구사항과 부딪친 부분

- **PBSLC 캡처 (`initialization.md`)**: 호스트가 성공으로 완료한 Set Features로 PBSLC가 5 이상이 되면 0007h로 캡처하고 있었습니다. 요청이 명시적으로 금지한 경우라 폐지했습니다.
- **0004h~0006h 캡처 (`telemetry.md`, `power-loss-protection.md`, `power-loss-recovery.md`)**: 매체 읽기 전용, 보호 회로 고장, 복구 실패는 Internal Error도 CFS=1도 아니어서 요청의 허용 범위 밖입니다. 폐지했습니다.
- **0001h 캡처**: 펌웨어 비정상 종료가 CFS를 올리지 않으면 캡처하지 않도록 바꿨습니다.

## 바꾼 내용

- `telemetry.md`: 새 절 "캡처의 계기"를 추가했습니다. 캡처는 (1) InternalError 완료로 최근 10분의 수가 3→4가 될 때(0003h), (2) CSTS.CFS가 0→1이 될 때(0001h/0002h)에만 합니다. 성공한 명령은 어떤 것이든 계기가 되지 않습니다. 원인 코드 0004h~0007h는 폐지하고 번호는 다시 쓰지 않습니다. 건너뛴 횟수와 캡처 횟수 예시는 새 규칙에 맞춰 다시 썼습니다.
- `internal-error.md`, `initialization.md`, `power-loss-protection.md`, `power-loss-recovery.md`: 새 규칙에 맞춰 링크와 문장을 고쳤습니다.
- `README.md`: 색인 설명 두 줄을 고쳤습니다.

Persistent 전환은 InternalError 완료 때만 늘어나므로, 실패한 호스트 설정 명령이 Internal Error로 끝난 경우는 허용 범위에 남겼습니다.

## 질문 (제품 담당자)

1. **InternalError 완료 자체를 계기로 할까요?** 현재안: 4번째에 Persistent 전환이 일어날 때만 캡처합니다. 1~3번째와 Transient 범위의 InternalError는 캡처하지 않습니다.
2. **호스트가 일으킨 CFS는 캡처에서 뺄까요?** 현재안: 뺍니다. 대상은 Bus Master 10초 초과, Keep Alive 만료, Admin SQ의 잘못된 Doorbell, Preempt and Abort 한도, Virtualization Management로 Offline이 된 부 컨트롤러입니다. 요청의 "CFS가 1이 되는 경우" 문구와 어긋날 수 있어 확인이 필요합니다.
3. **CFS가 이미 1인 상태에서 생긴 내부 고장도 캡처하지 않을까요?** 현재안: 캡처하지 않습니다. 호스트 원인 CFS가 먼저 있으면 실제 내부 고장의 기록이 남지 않습니다.
4. **CFS를 올리지 않고 리셋으로 회복된 펌웨어 비정상 종료는 캡처하지 않을까요?** 현재안: 캡처하지 않습니다.
5. **매체 읽기 전용, 보호 회로 고장, 복구 실패는 하드웨어 고장인데 티켓이 발행되지 않습니다. 이대로 폐지할까요?** 현재안: 폐지합니다. 대안은 CFS가 함께 1이 될 때만 캡처를 남기는 것입니다.
6. **부팅 되풀이(PBSLC) 진단은 어떻게 할까요?** 현재안: 캡처를 폐지하고 PBSLC 값만 저장합니다. 호스트 로그 07h로 옮길지, 완전히 없앨지 정해 주세요.
7. **Telemetry Log Changed 이벤트를 관제 시스템이 새 데이터로 세나요?** 현재안: 새 캡처 없이 이벤트만 생기는 경우(FID 0Bh 비트 10을 켤 때 Data Available이 이미 1h)도 규칙대로 둡니다.

Git 저장소가 아니어서 커밋은 하지 않았습니다.

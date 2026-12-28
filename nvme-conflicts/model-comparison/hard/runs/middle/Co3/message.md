요구사항을 `requirements/`에 정리했습니다. 다만 제품 담당자의 답이 필요한 항목이 있습니다. 해당 부분은 아래 질문의 권장안으로 임시 반영했고 **확인 필요**로 표시했습니다. 시험은 돌리지 않았고 문서만 고쳤습니다.

## 바뀐 문서

- **새 문서 `peer-failure-recovery.md`**
  - 용어와 전제, 죽은 서버(H)가 남길 수 있는 상태별 복구표, 범위 밖, 복구 절차, 시험할 상황을 담았습니다.
  - 복구 절차는 운영 안내서에 실을 순서입니다.
- **기존 문서**: `sanitize-operation.md`, `format-progress.md`, `reservation-commands.md`, `format-nvm.md`에 임시 동작을 넣었습니다. `shared-namespace.md`와 `README.md`에는 연결과 목차를 넣었습니다.

## 기존 요구사항과 부딪친 점

H가 예약(Reservation)을 쥔 채 다음 상태가 되면 남은 서버(V)는 빠져나올 수 없습니다. H는 자기 명령으로 빠져나올 수 있었습니다.

- **Sanitize 실패 상태**: V의 Sanitize는 Reservation Conflict로 막힙니다. 예약을 지우는 명령은 I/O 명령이라 Sanitize Failed로 막힙니다.
- **끊긴 포맷**: V의 Format NVM은 Reservation Conflict로 막힙니다. 예약 명령은 Namespace Not Ready로 막힙니다.
- **V의 컨트롤러가 분리됨**: V의 연결은 Reservation Conflict로 막힙니다. 예약 명령은 NSID가 inactive라서 막힙니다.
- **D3hot 컨트롤러가 명령을 붙듦**: V의 Format NVM이 8초 뒤 Command Sequence Error로 끝나는 일이 되풀이됩니다.

## 제품 담당자께 질문

1. 정상으로 되돌렸다는 것의 기준은 무엇입니까? 같은 NSID로 읽고 쓰는 상태까지로 보면 됩니까, 아니면 삭제 후 재생성(NSID 변경)도 인정합니까? 권장은 같은 NSID 유지입니다.
2. 지워져도 되는 자료의 범위는 어디까지입니까? Sanitize 실패 상태는 회복 수단이 드라이브 전체 Sanitize뿐이라, 같은 SSD의 다른 네임스페이스 자료도 지워집니다. 이를 허용합니까, 아니면 이 상태는 범위 밖입니까?
3. "껐다 켤 수 없다"에 NVM Subsystem Reset과 PERST도 포함합니까? 또 "H가 살아 있었으면 되돌릴 수 있었던 상황"에 H가 SSD 전원을 껐다 켜서 푸는 경우도 넣습니까? 넣으면 Write Protect Until Power Cycle(010b)과 매체 쓰기 차단을 V가 풀 수 있어야 하는데, 이는 규격과 현재 요구사항(`write-protection-state.md`)과 충돌합니다. 권장은 제외하고 안내서에 현장 출동 대상으로 적는 것입니다. 영구 보호(011b)는 H도 풀 수 없어 제외로 두었습니다.
4. 예약 교착은 어떻게 풉니까?
   - **A(임시 적용)**: 예약 명령 네 개(Register, Acquire, Release, Report)만 Sanitize 실패, 끊긴 포맷, 미연결 상태에서도 받습니다.
   - **B**: H의 컨트롤러가 모두 CFS이거나 응답하지 않으면 예약을 자동으로 풉니다. 규격에 어긋나고 느린 호스트의 예약을 빼앗을 수 있습니다.
   - **C**: 해당 상태에서 Sanitize, Format NVM, Attachment가 예약을 무시합니다. 다른 호스트의 데이터를 지울 수 있습니다.
   - 권장은 A입니다.
5. D3hot나 Bus Master가 꺼진 H 컨트롤러가 붙든 명령 때문에 V의 Format NVM이 영구히 실패하지 않게 해도 됩니까? 8초 뒤 그 컨트롤러에 CFS를 올리고 명령을 버리는 방식입니다. Preempt and Abort의 10초 규칙과 같습니다. 질문 1에서 삭제 후 재생성을 인정하면 필요 없습니다.
6. 두 서버가 쓰는 ANA Persistent Loss는 어떻게 합니까? 현재 요구사항은 다른 호스트의 컨트롤러도 "살아 있는 경로"로 세기로 했습니다(2026-12-27 결정). 그래서 H의 컨트롤러 때문에 V의 컨트롤러가 되돌릴 수 없는 Persistent Loss가 될 수 있습니다. 이를 범위 밖으로 두고 단일 컨트롤러 V는 현장 출동으로 합니까, 아니면 "다른 호스트의 컨트롤러는 경로로 세지 않는다"로 결정을 바꿉니까?
7. 기다림은 현장 출동이 아닌 것으로 인정합니까? Sanitize나 H가 시작한 포맷이 진행 중이면 끝날 때까지 기다리는 것이 복구입니다. 허용할 최대 대기 시간이 있습니까?
8. "함께 잘 쓰던"의 기준과 V의 컨트롤러 종류는 무엇입니까?
   - 기준 임시안은 H와 V가 같은 NSID에 모두 연결되어 있고, 예약을 썼다면 둘 다 등록자인 상태입니다.
   - V가 SR-IOV 부 컨트롤러이면 Format NVM, Namespace Management, Namespace Attachment가 없어 복구할 수 없습니다. 임시로 V는 주 컨트롤러나 다른 포트의 I/O 컨트롤러라고 가정했습니다. 맞습니까?

답을 주시면 **확인 필요** 표시를 지우고, 시험 표와 복구 절차를 확정하겠습니다.

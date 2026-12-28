18번 요청의 요구사항 정리를 마쳤습니다. `requirements/`를 개발자에게 넘기시면 됩니다.

- **표의 세 항목:** 모두 적어 드린 대로 두었습니다. 담당자가 맡기신 사항이라 문서에는 `[결정]`으로 표시되어 있습니다.
- **마지막으로 고친 곳:** 예약 충돌을 쓰기 보호보다 먼저 검사한다는 설명을 `sanitize-command.md`와 `write-protection-commands.md`에 더했습니다. 동작은 바뀌지 않았습니다.
- **점검:** 표의 형식을 전체 문서에서 확인했고, 이번 요청에서 답을 기다리는 항목은 없습니다.

개발자는 `README.md` 목차에서 시작하면 됩니다. 이번에 새로 생긴 문서는 11개입니다.

| 주제 | 문서 |
|---|---|
| Persistent Event Log | `persistent-event-log.md`, `persistent-event-retention.md`, `persistent-event-types.md`, `persistent-event-hardware-error.md`, `persistent-event-set-feature.md`, `persistent-event-vendor.md` |
| 시각 설정 | `timestamp.md` |
| 예약 | `reservation.md`, `reservation-commands.md`, `reservation-notification.md` |
| LBA 상태 (지원하지 않음, 지원하게 되면 지킬 조건) | `lba-status-log.md` |

**이번 요청과 별개로 남은 확인 하나:** 이전에 작성된 `ana.md`에 "확인 필요"로 표시된 값이 있습니다. 매체 경로가 느린 컨트롤러를 가르는 지연 기준 10%가 임시값이라, 하드웨어 담당자가 실제 지연을 보고 확정해야 합니다. 그 전에는 10%로 구현하면 됩니다.

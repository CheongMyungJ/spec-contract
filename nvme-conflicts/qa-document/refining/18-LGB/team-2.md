답변을 모두 반영해 `requirements/`를 정리했습니다. 새 문서는 9개이고, 문서 사이의 링크와 `README.md` 목차가 맞는지 확인했습니다. 더 여쭐 것은 아래 두 가지입니다.

## 추가 질문

**1. Compare and Write의 비교 실패가 진짜 매체 오류를 가릴 수 있습니다. 따로 셀까요?**
규격상 비교 실패(Compare Failure)와 읽기 복구 실패는 둘 다 하드웨어 오류 코드 0Ah입니다. 잠금을 못 얻은 비교 실패가 1시간에 16번 나면, 남은 시간의 매체 오류도 기록되지 않습니다. 예전에 비교 실패를 Error Information 로그에서 빼 달라고 하신 이유와 같은 문제입니다.
- **지금 문서:** 답변하신 "같은 코드면 생략"을 그대로 적용했습니다.
- **권장:** 비교 실패만 횟수를 따로 셉니다. 기록 형식과 16번 기준은 그대로입니다.

**2. 예약 기능의 나머지 요구사항은 따로 주시나요?**
이번에는 알림 로그와 이벤트, 지원 보고만 적었습니다. 예약 명령, 접근 제한, 관련 설정 3개(FID 81h~83h)는 규격 절만 가리킵니다. `requirements/`만으로는 이 부분을 구현할 수 없습니다.
- **권장:** 다음 요청에 8.8절과 6.10~6.13절을 넣어 주세요.

## 맡기신 것은 이렇게 정했습니다

| 항목 | 정한 내용 |
|---|---|
| Keep Alive 만료 뒤 이어서 끝내는 포맷 | 실제로 끝났을 때 완료 이벤트를 하나만 남깁니다. |
| Crypto Erase | 계속 지원하지 않습니다. 지원하게 되면 예상 시간 규칙을 똑같이 적용합니다. |
| LBA Status 로그, Endurance Group Event Aggregate 로그, UUID 선택 | 계속 지원하지 않고, 지원하게 되면 지킬 조건만 적었습니다. |
| 로그 최대 크기 | 16 MiB입니다. |
| Timestamp | 지원합니다. 호스트가 설정한 값은 전원이 유지되는 리셋에서 이어 갑니다. |
| 보조 전원 값을 남기지 못한 경우 | 두 값 모두 FFFFFFFEh입니다. 정상 셧다운의 FFh와 구별됩니다. |
| 온도가 내려오기 전에 전원이 꺼진 경우 | 그때까지의 값을 다음에 켤 때 남깁니다. |

호스트가 Timestamp를 설정하지 않았으면 규격상 리셋 때 0부터 다시 셉니다. 대표 컨트롤러가 리셋되면 시각이 끊기므로, 리셋 이벤트에 직전 시각과 전원 인가 시간을 함께 남겨 이어 볼 수 있게 했습니다.

## 바뀐 문서

- **새 문서:**
  - Persistent Event Log: `persistent-event-log.md`, `persistent-event-retention.md`, `persistent-event-types.md`, `persistent-event-hardware-error.md`, `persistent-event-set-feature.md`, `persistent-event-vendor.md`
  - 그 밖: `timestamp.md`, `reservation-notification.md`, `lba-status-log.md`
- **내용이 바뀐 기존 문서:**
  - `sanitize-operation.md`: 예상 시간 갱신
  - `power-loss-protection.md`: 보조 전원 사용량 재기
  - `get-log-page.md`, `controller-types.md`, `async-event-request.md`: 새로 지원하는 로그, 기능, 이벤트
- **그 밖의 관련 문서:** 이벤트 기록 규칙과 링크를 맞췄습니다.

1번에 답을 주시면 `persistent-event-hardware-error.md`만 고치면 됩니다. 나머지 내용은 두 답과 관계없이 개발자에게 넘기셔도 됩니다.

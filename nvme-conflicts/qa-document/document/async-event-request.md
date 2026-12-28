# Asynchronous Event Request와 이벤트 설정

컨트롤러는 호스트가 미리 보내 둔 Asynchronous Event Request(0Ch, 이하 AER)를 완료해 이벤트를 알린다. [5.2] 이 문서는 명령, 이벤트의 종류, 켜고 끄는 설정을 다룬다. 어떤 이벤트를 언제 알릴지는 [async-event-reporting.md](async-event-reporting.md)에 있다.

이 문서들의 AER은 PCI Express의 Advanced Error Reporting이 아니다.

## 명령 처리

- 받은 즉시 완료하지 않는다. 알릴 이벤트가 있을 때 완료한다. 시간 한도는 없다. [5.2]
- 명령에 쓰는 필드가 없다. CDW10~15와 DPTR은 [예약된 비트로 검사한다](reserved-fields.md#검사하는-비트).
- 동시에 대기할 수 있는 수는 컨트롤러마다 4개이다. Identify Controller의 AERL(바이트 259, 0's based)을 03h로 보고한다. `[결정]` 규격의 권장 최솟값이다. [5.15.2.2]
- 이미 4개가 대기 중일 때 온 AER은 Asynchronous Event Request Limit Exceeded(SCT 1h, SC 05h)로 바로 완료한다. [5.2.1] `[결정]` DNR은 0으로 두고, 대기 중인 4개는 그대로 둔다.
- 대기 중인 AER은 다른 명령의 처리를 막지 않는다. [admin-commands.md](admin-commands.md#조회-명령을-바로-처리하기)

| 대기 중에 생긴 일 | 처리 |
|---|---|
| Controller Level Reset | 모두 중단하고 **CQE를 올리지 않는다** [5.2] |
| Abort | [중단한다](abort.md#이미-처리-중인-명령) |
| 셧다운 알림 | [shutdown.md](shutdown.md#남은-명령-버리기)를 따른다. 셧다운 처리 중에 새로 온 것은 [중단한다](shutdown.md#셧다운-처리-중의-admin-명령) `[결정]` |
| sanitize 진행 중이거나 실패 상태 | 정상 처리한다. [sanitize-operation.md](sanitize-operation.md#진행-중과-실패-상태의-명령-제한) |

## CQE Dword 0

[Figure 146] AER이 이벤트를 알릴 때의 상태는 Successful Completion이다.

| 비트 | 필드 | 값 |
|---|---|---|
| 31:24 | 예약 | 0h |
| 23:16 | Log Page Identifier | 호스트가 읽어야 이벤트가 해소되는 로그 |
| 15:08 | Asynchronous Event Information | 아래 표 |
| 07:03 | 예약 | 0h |
| 02:00 | Asynchronous Event Type | 아래 표 |

## 우리 제품이 보내는 이벤트

[Figure 147~150] "대상"은 이벤트가 생기는 컨트롤러이다. `[결정]`

| 유형 | Information | 이벤트 | 로그 | 대상 | 생기는 조건 |
|---|---|---|---|---|---|
| 000b Error status | 00h | Write to Invalid Doorbell Register | 01h | Doorbell을 받은 컨트롤러 | [invalid-doorbell.md](invalid-doorbell.md#비동기-이벤트로-알리기) |
| | 01h | Invalid Doorbell Write Value | 01h | 위와 같음 | 위와 같음 |
| | 02h | Diagnostic Failure | 01h | 진단을 실행한 컨트롤러 | self-test를 포함한 진단에서 고장을 발견함. [매체](device-self-test-known-defect.md#호스트에-알리기), [보호 회로와 DRAM](device-self-test-vendor.md#고장을-찾았을-때) |
| | 03h | Persistent Internal Error | 01h | 명령을 처리한 컨트롤러 | [internal-error.md](internal-error.md#이벤트-고르기) |
| | 04h | Transient Internal Error | 01h | 위와 같음 | 위와 같음 |
| | 05h | Firmware Image Load Error | 01h | 모든 컨트롤러 | [firmware-load-failure.md](firmware-load-failure.md#이전-이미지로-돌아가기) |
| 001b SMART / Health status | 00h | NVM subsystem Reliability | 02h | 모든 컨트롤러 | Critical Warning 비트 2, 3, 4, 5 |
| | 01h | Temperature Threshold | 02h | 모든 컨트롤러 | Critical Warning 비트 1 |
| | 02h | Spare Below Threshold | 02h | 모든 컨트롤러 | Critical Warning 비트 0 |
| 010b Notice | 00h | Namespace Attribute Changed | 04h | [namespace-change-notice.md](namespace-change-notice.md) | 왼쪽 문서 |
| | 01h | Firmware Activation Starting | 03h | 영향을 받는 모든 컨트롤러 | [firmware-update.md](firmware-update.md#멈추기-전에-알리고-기다리기) |
| | 02h | Telemetry Log Changed | 08h | 캡처를 저장한 컨트롤러 | [telemetry.md](telemetry.md#telemetry-log-changed-이벤트) |
| | 03h | Asymmetric Namespace Access Change | 0Ch | 상태가 바뀐 I/O 컨트롤러 | [ana.md](ana.md#asymmetric-namespace-access-change-이벤트) |
| | 04h | Predictable Latency Event Aggregate Log Change | 0Bh | 모든 컨트롤러 | [predictable-latency.md](predictable-latency.md#predictable-latency-event-aggregate-로그-lid-0bh) |
| | 05h | LBA Status Information Alert | 0Eh | I/O 컨트롤러 | [lba-status-log.md](lba-status-log.md#lba-status-information-alert-이벤트) |
| | 06h | Endurance Group Event Aggregate Log Page Change | 0Fh | 항목이 들어간 컨트롤러 | [endurance-group-log.md](endurance-group-log.md#endurance-group-event-aggregate-log-page-change-이벤트) |
| 110b I/O Command Set specific status | 00h | Reservation Log Page Available | 80h | 알림을 받은 I/O 컨트롤러 | [reservation-notification.md](reservation-notification.md#reservation-log-page-available-이벤트) |
| | 01h | Sanitize Operation Completed | 81h | Sanitize 명령을 받은 컨트롤러 | [sanitize-operation.md](sanitize-operation.md#완료) |
| 111b Vendor specific | [아래](#공급사-고유-이벤트) | 공급사 고유 이벤트 | 아래 | 아래 | 아래 |

조건이 붙은 이벤트

- 온도 문턱값을 컨트롤러마다 다르게 설정했으면 Temperature Threshold는 그 문턱값을 넘은 컨트롤러에만 생긴다. `[결정]`
- Persistent Internal Error를 알릴 때 CSTS.CFS를 1로 하는 것은 선택(may)이며, 우리 제품은 [이벤트만으로는 하지 않고](internal-error.md#이벤트-고르기), 짧은 시간에 Internal Error가 [16개 쌓였을 때](internal-error-limit.md) 한다. 호스트는 이 이벤트를 받으면 리셋하는 것이 권장된다. [5.2.1, 7.3]
- **네임스페이스의 쓰기 보호 상태가 바뀌어 읽기 전용이 된 것은 NVM subsystem Reliability로 알리지 않는다.** [5.2.1] [write-protection-state.md](write-protection-state.md#상태가-바뀌었을-때의-보고)
- Sanitize Operation Completed With Unexpected Deallocation(110b, 02h)은 Sanitize Config 기능(FID 17h)을 지원하면 반드시 지원해야 한다. [5.2] 우리 제품은 그 기능을 지원하지 않으므로 [생기지 않는다](sanitize-operation.md#완료).
- 네임스페이스의 연결, 분리, 삭제처럼 Namespace Attribute Changed를 보낸 일에는 Asymmetric Namespace Access Change를 보내지 않는다. [5.2.1]

### 공급사 고유 이벤트

`[결정]`

- 이 요구사항 때문에 새 이벤트를 만들지 않는다. 기존 펌웨어에 이미 있으면 생기는 조건, Information 값, 로그를 그대로 유지하고, [알리는 순서](async-event-reporting.md#고르는-순서), [마지막 AER 남겨 두기](async-event-reporting.md#마지막-aer-남겨-두기), [합치기](async-event-reporting.md#같은-이벤트-합치기)를 적용한다. 기존 이벤트가 없으면 이 유형을 보내지 않는다.
- 이벤트마다 해소할 때 읽을 공급사 고유 로그(C0h~FFh)가 있어야 한다. [5.2]
- 이미 있거나 나중에 더하는 이벤트는 위 표와 [합친 횟수 로그](async-event-merge-log.md#형식)에 적는다.

## 지원 보고 (OAES)

Identify Controller의 OAES(바이트 95:92)는 I/O 컨트롤러에서 00007B00h, 관리 전용 컨트롤러에서 00005300h이다. `[결정]` 비트 8(Namespace Attribute Notices)과 비트 9(Firmware Activation Notices)가 1이고, 비트 12(Predictable Latency Event Aggregate Log Change Notices)와 비트 14(Endurance Group Event Aggregate Log Page Change Notices)도 1이다. I/O 컨트롤러는 비트 11(Asymmetric Namespace Access Change Notices)과 비트 13(LBA Status Information Notices)도 1이다. 비트 10은 예약이다. Telemetry Log Changed의 지원은 [LPA 비트 3](get-log-page.md#지원-보고-lpa)으로 알린다. [Figure 251] 비트 8이 1이므로 Changed Namespace List 로그도 지원한다.

## Asynchronous Event Configuration (FID 0Bh)

[5.21.1.11] CDW11과 Get Features의 CQE Dword 0이 같은 형식이다. 컨트롤러마다 따로 있다.

| 비트 | 이벤트 | 기본값 `[결정]` | 처리 |
|---|---|---|---|
| 31:15 | 예약 | 0 | 무시한다. Get Features는 0을 반환한다 |
| 14 | Endurance Group Event Aggregate Log Page Change | 0 | Endurance Group을 지원하지 않는 컨트롤러이면 중단해야 한다. 우리 제품은 모두 지원한다 |
| 13 | LBA Status Information Alert | 0 | 관리 전용 컨트롤러는 지원하지 않는다. 1이면 Invalid Field in Command로 중단하고 설정을 바꾸지 않는다 `[결정]` |
| 12 | Predictable Latency Event Aggregate Log Change | 0 | |
| 11 | Asymmetric Namespace Access Change | 0 | 관리 전용 컨트롤러에서는 비트 13과 같이 중단한다 `[결정]` |
| 10 | Telemetry Log Changed | 0 | |
| 09 | Firmware Activation Starting | 0 | |
| 08 | Namespace Attribute Changed | 0 | |
| 07:06 | 대응하는 Critical Warning이 없음 | 0 | `[결정]` 무시한다. Get Features는 0을 반환한다 |
| 05:00 | 같은 번호의 Critical Warning 비트 | 모두 1 | |

- 비트가 0인 이벤트는 보내지 않는다. 비트 14:8은 호스트가 켜기 전에 보내면 안 되므로 기본값이 0이다. [5.15.2.2, 5.21.1.11] 비트 5:0은 설정을 모르는 호스트도 매체 경고를 받도록 1로 한다.
- 오류, sanitize 완료, Reservation Log Page Available, 공급사 고유 이벤트는 이 기능으로 끌 수 없다. 항상 켜진 것으로 본다. [5.21.1.11]
- saveable이 아니다. [get-features.md](get-features.md#지원하는-기능의-형식-select--011b) Controller Level Reset 뒤에는 기본값으로 돌아간다. `[결정]`

### 이벤트가 생기는 때

- SMART / Health 이벤트는 다음 두 경우에 생긴다.
  1. 설정 비트가 1일 때 Critical Warning 비트가 0에서 1로 바뀜
  2. Critical Warning 비트가 이미 1일 때 설정 비트가 0에서 1로 바뀜. 규격은 켤 때 조건이 이미 참이면 이벤트를 보내게 한다. [5.21.1.11] `[제품]` 통지를 꺼 둔 사이에 생긴 경고를 놓치지 않게 한다.
- `[제품]` 2에서 한꺼번에 켠 경고가 여러 개이면 **Temperature Threshold를 가장 먼저** 알린다. 호스트가 당장 손쓸 수 있기 때문이다. `[결정]` 이벤트는 종류마다 하나씩 만들고, 온도 다음은 Spare Below Threshold, NVM subsystem Reliability 순으로 한다. Reliability의 원인이 되는 비트를 여럿 켜도 이벤트는 하나이며 합친 횟수로 세지 않는다. 고르는 방법은 [async-event-reporting.md](async-event-reporting.md#고르는-순서)에 있다.
- 같은 이유로, 비트 8을 0에서 1로 켤 때 Changed Namespace List가 비어 있지 않으면 Namespace Attribute Changed가 생긴다. 비트 9를 켤 때 [활성화 전의 유예 시간](firmware-update.md#멈추기-전에-알리고-기다리기)이 진행 중이고 이번 활성화를 아직 알리지 않았으면 Firmware Activation Starting이 생긴다. 비트 10을 켤 때 Telemetry Controller-Initiated Data Available이 1h이면 Telemetry Log Changed가 생긴다. [5.21.1.11] 비트 12와 14를 켤 때 로그 0Bh와 0Fh에 항목이 있으면 그 이벤트가 생기고, 비트 13은 [보고 조건](lba-status-log.md#lba-status-information-alert-이벤트)이 맞으면 생긴다. 비트 11을 켤 때는 생기는 이벤트가 없다. `[결정]`
- `[결정]` 이미 1인 비트에 다시 1을 써도 이벤트가 생기지 않는다. Critical Warning이 1로 남아 있는 동안 스스로 되풀이해 보내지도 않는다.
- `[결정]` 리셋 뒤 기본값이 적용되는 것도 켜는 것으로 본다. 리셋 전부터 이어진 Critical Warning은 리셋 뒤에 한 번 다시 알린다.
- `[결정]` 비트를 끄면 아직 알리지 못한 그 이벤트를 버린다. 같은 이벤트의 원인이 여럿이면(예: 비트 2와 4가 모두 NVM subsystem Reliability) 켜져 있는 원인이 하나도 없을 때 버린다.

## 호스트가 지키는 전제 (권장)

- AER이 바로 완료되지 않는 것을 정상으로 본다. [5.2]
- 이벤트를 되풀이해 받지 않도록, 일시적이거나 영구적인 상태 변화에 대해서는 다음 AER을 보내기 전에 문턱값을 바꾸거나 이벤트를 끈다. [5.2]
- AER이 완료되면 다음 순서를 따른다. [7.7]
  1. 알려 온 로그를 쓰는 이벤트를 끌 수 있으면, Set Features(FID 0Bh)로 모두 끄고 완료를 기다린다.
  2. Get Log Page로 그 로그를 읽고 완료를 기다린 뒤 내용을 해석한다. 이벤트를 해소하려면 Retain Asynchronous Event=0이어야 한다. [5.2]
  3. Set Features(FID 0Bh)로 이벤트를 다시 켠다. 상태가 계속되지 않으면 그 로그를 쓰는 이벤트를 모두 켜고, 계속되면 로그에 보고된 이벤트만 빼고 켠다.
  4. AER을 하나 더 보내 대기 수를 처음대로 맞춘다.
  5. 꺼 둔 이벤트가 있으면 다시 켠다. 상태가 계속될 수 있으면(예: spare가 문턱값보다 적음) 계속 살펴서 다시 켤 때를 정한다.
- AER을 둘 이상 대기시킨다. 하나만 두면 공급사 고유 이벤트를 [받지 못한다](async-event-reporting.md#마지막-aer-남겨-두기).

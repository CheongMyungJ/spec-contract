# Get Log Page 명령

로그 페이지를 읽는 Admin 명령(02h)이다. [5.14] 이 문서는 모든 로그에 공통인 필드, 검사, 전송 규칙을 다룬다. 로그의 내용은 [아래 표](#로그의-범위와-크기)의 문서에 있다.

## 필드

| 위치 | 필드 | 뜻 |
|---|---|---|
| CDW10 비트 31:16 | NUMDL | 전송할 dword 수의 하위 16비트 |
| CDW10 비트 15 | RAE | 1이면 로그와 연결된 비동기 이벤트를 남겨 두고, 0이면 성공으로 완료될 때 [해소한다](async-event-reporting.md#해소) |
| CDW10 비트 11:08 | LSP | 로그가 뜻을 정한 때만 쓴다([07h](telemetry.md#호스트가-요청한-캡처), [0Ch](ana.md#명령), [0Dh](persistent-event-log.md#읽기)). 나머지에서는 무시한다 |
| CDW10 비트 07:00 | LID | 로그 번호 |
| CDW11 비트 31:16 | Log Specific Identifier | [LID 09h](endurance-group-log.md)와 [0Ah](predictable-latency.md)처럼 대상 식별자가 필요한 로그에서 쓴다. 나머지에서는 무시한다 |
| CDW11 비트 15:00 | NUMDU | 전송할 dword 수의 상위 16비트 |
| CDW12, CDW13 | LPOL, LPOU | 로그 안에서 전송을 시작할 위치(바이트)의 하위, 상위 32비트. 이하 둘을 합쳐 LPO |
| CDW14 비트 06:00 | UUID Index | 공급사 고유 정보의 [정의를 고른다](uuid-selection.md). 0h이면 지정하지 않은 것이다 |

- 요청 길이는 (NUMDU × 65,536 + NUMDL + 1) × 4바이트이다. 두 필드를 합친 값이 0's based이다. 넘치지 않는 폭으로 계산한다.
- 비동기 이벤트와 관계없는 로그에서 RAE가 1이어도 오류로 보지 않고 무시한다. `[결정]`

### 지원 보고 (LPA)

Identify Controller의 LPA(바이트 261) [5.15.2.2]

| 비트 | 값 | 뜻 |
|---|---|---|
| 0 | 0 `[결정]` | SMART / Health Information을 네임스페이스마다 제공하지 않는다. 규격에 네임스페이스마다 다른 내용이 없다 [5.14.1.2] |
| 1 | 1 | [Commands Supported and Effects](commands-supported-log.md) 로그를 지원한다 |
| 2 | 1 `[결정]` | 32비트 dword 수와 LPO를 지원한다 |
| 3 | 1 `[결정]` | [Telemetry](telemetry.md) 로그 두 가지와 Telemetry Log Changed 이벤트를 지원한다 |
| 4 | 1 `[결정]` | [Persistent Event](persistent-event-log.md) 로그를 지원한다 |
| 7:5 | 0 | 예약 |

## 로그의 범위와 크기

| LID | 로그 | 범위 [Figure 195, 196] | 크기(바이트) | 문서 |
|---|---|---|---|---|
| 01h | Error Information | 컨트롤러 | 4,096 `[결정]` | [error-information-log.md](error-information-log.md) |
| 02h | SMART / Health Information | 컨트롤러 | 512 | [smart-log.md](smart-log.md) |
| 03h | Firmware Slot Information | NVM subsystem | 512 | [firmware-slot-log.md](firmware-slot-log.md) |
| 04h | Changed Namespace List | 컨트롤러 | 4,096 | [namespace-change-notice.md](namespace-change-notice.md#changed-namespace-list-로그) |
| 05h | Commands Supported and Effects | 컨트롤러 | 4,096 | [commands-supported-log.md](commands-supported-log.md) |
| 06h | Device Self-test | NVM subsystem. DSTO 비트 0이 1이다 | 564 | [device-self-test-log.md](device-self-test-log.md) |
| 07h | Telemetry Host-Initiated | 컨트롤러 | 바뀜 | [telemetry.md](telemetry.md) |
| 08h | Telemetry Controller-Initiated | 컨트롤러 | 바뀜 | [telemetry.md](telemetry.md) |
| 09h | Endurance Group Information | NVM subsystem | 512 | [endurance-group-log.md](endurance-group-log.md) |
| 0Ah | Predictable Latency Per NVM Set | NVM subsystem | 512 | [predictable-latency.md](predictable-latency.md#predictable-latency-per-nvm-set-로그-lid-0ah) |
| 0Bh | Predictable Latency Event Aggregate | NVM subsystem | 10 | [predictable-latency.md](predictable-latency.md#predictable-latency-event-aggregate-로그-lid-0bh) |
| 0Ch | Asymmetric Namespace Access | 컨트롤러 | 바뀜 | [ana.md](ana.md#asymmetric-namespace-access-로그-lid-0ch) |
| 0Dh | Persistent Event | NVM subsystem | 바뀜 | [persistent-event-log.md](persistent-event-log.md) |
| 0Eh | LBA Status Information | 컨트롤러 | 바뀜 | [lba-status-log.md](lba-status-log.md#lba-status-information-로그-lid-0eh) |
| 0Fh | Endurance Group Event Aggregate | NVM subsystem | 10 | [endurance-group-log.md](endurance-group-log.md#endurance-group-event-aggregate-로그-lid-0fh) |
| 80h | Reservation Notification | 컨트롤러 | 64 | [reservation-notification.md](reservation-notification.md) |
| 81h | Sanitize Status | NVM subsystem | 512 | [sanitize-operation.md](sanitize-operation.md#진행-상황과-sanitize-status-로그) |
| C7h | 키 확인 없이 등록을 바꾼 기록 | NVM subsystem | 4,096 | [reservation-ignore-key-log.md](reservation-ignore-key-log.md) |
| D3h | 리셋 전의 자원 배정 기록 | 컨트롤러. 주 컨트롤러만 지원 | 576 | [secondary-allocation-log.md](secondary-allocation-log.md) |
| D4h | 합친 횟수와 Keep Alive 간격 | 컨트롤러 | 584 | [async-event-merge-log.md](async-event-merge-log.md) |
| D5h | 지난 오류 기록과 네임스페이스별 예약 충돌 횟수 | 컨트롤러. 횟수는 NVM subsystem의 합계 | 9,216 | [error-history-log.md](error-history-log.md), [reservation-conflict-limit.md](reservation-conflict-limit.md#횟수의-형식) |
| D6h | 권장 정렬과 크기에 맞지 않는 쓰기의 횟수 | 네임스페이스 | 512 | [write-hint-violation-log.md](write-hint-violation-log.md) |
| DBh | 보호 정보 검사를 건너뛴 블록 수 | 네임스페이스 | 512 | [protection-information.md](protection-information.md#건너뛴-블록-수-로그-dbh) |

- 컨트롤러 종류마다 지원하는 로그는 [controller-types.md](controller-types.md#지원하는-로그)에 있다. 여기에 없는 로그를 지원하면 이 표에 더한다.
- 07h, 08h, 0Ch, 0Dh, 0Eh의 크기는 담긴 내용에 따라 바뀐다. 각 문서에 계산 방법이 있다. LPO와 로그 끝은 그 명령을 처리할 때의 크기로 판단한다. `[결정]`
- 나머지 로그의 크기는 담긴 항목의 수와 관계없이 고정이다. 비어 있는 항목도 로그의 일부이며, 로그마다 정한 빈 값(대부분 0h)을 전송한다. `[결정]`

## 검사 순서

`[결정]` 위에서부터 검사하고 처음 해당하는 상태로 중단한다. 앞의 단계는 [Admin 명령의 공통 순서](reserved-fields.md#admin-명령의-예약된-비트)와 같다.

| 순서 | 조건 | 상태 |
|---|---|---|
| 1 | CID 겹침 | [command-id-conflict.md](command-id-conflict.md) |
| 2 | sanitize가 진행 중이거나 실패 상태인데 [허용하지 않는 로그](sanitize-operation.md#진행-중과-실패-상태의-명령-제한)임 | Sanitize In Progress, Sanitize Failed [8.15.1] |
| 3 | 지원하지 않는 LID. 예약된 LID도 같다 | Invalid Field in Command나 Invalid Log Page [5.14, 5.14.2] `[제품]` |
| 4 | 범위가 컨트롤러나 NVM subsystem인 로그인데 NSID가 0h도 FFFFFFFFh도 아님 | Invalid Field in Command [5.14.1, 5.14.1.2] |
| 4 | 범위가 네임스페이스인 로그의 NSID가 잘못됨 | [NSID 검사](command-common.md#nsid-검사)를 따름 |
| 5 | [예약된 비트](reserved-fields.md#검사하는-비트)가 0이 아님, PSDT가 00b가 아님 | Invalid Field in Command |
| 6 | Log Specific Identifier가 잘못됨(LID 09h, 0Ah) | Invalid Field in Command |
| 6 | UUID Index가 0h가 아닌데 [쓸 수 없는 값](uuid-selection.md#uuid를-지정한-명령)임. 위보다 나중에 검사한다 `[결정]` | Invalid Field in Command [8.24.2] |
| 7 | LPO가 로그의 크기보다 큼 | Invalid Field in Command [5.14] |
| 8 | 요청 길이가 [MDTS](data-pointer-check.md#전송과의-순서)를 넘음 | Invalid Field in Command [5.15.2.2] |
| 9 | 데이터 포인터 오류 | [data-pointer-check.md](data-pointer-check.md) |

- `[제품]` 3은 Invalid Field in Command(SCT 0h, SC 02h)와 Invalid Log Page(SCT 1h, SC 09h) 중 **어느 것으로 중단해도 된다.** 하나로 고정하지 않으며, 시험할 때도 둘 다 맞는 결과로 본다. 규격의 5.14절은 앞의 것을 권장하고 5.14.2절은 뒤의 것을 정의한다. 나머지 단계의 Invalid Field in Command에는 적용하지 않는다.
- 07h와 08h는 6 다음에 [따로 정한 순서](telemetry.md#검사)로 검사한다. LPOL이나 요청 길이가 512바이트의 배수가 아니면 중단한다. [5.14.1.7, 5.14.1.8]
- 0Dh는 6 다음에 [Action과 reporting context](persistent-event-log.md#읽기)를 검사한다. 맞지 않으면 Command Sequence Error나 Invalid Field in Command로 중단한다. [5.14.1.13]
- 3, 4의 중단은 규격의 권장(should)이며 그대로 따른다. 7은 필수(shall)이다.
- 중단한 명령은 데이터를 전송하지 않고, 이벤트를 해소하지 않으며, 로그를 지우지 않는다. 데이터 포인터 오류를 전송 도중에 찾은 경우에만 이미 전송한 데이터가 남을 수 있다. `[결정]`

### LPO

07h와 08h는 [telemetry.md](telemetry.md#로그-읽기)를 따르고, 아래는 나머지 로그에 적용한다.

- LPO의 비트 1:0이 00b가 아니어도 중단하지 않고 00b로 보고 처리한다. `[결정]` 규격은 검사를 의무로 두지 않으며, 중단하지 않으면 반드시 이렇게 동작하게 한다. [5.14] 7의 비교도 비트 1:0을 00b로 바꾼 값으로 한다.
- LPO가 로그의 크기와 같으면 중단하지 않는다. 전송할 데이터가 없으므로 버퍼를 건드리지 않고 성공으로 완료한다. `[결정]` 규격은 크기보다 **큰** 경우만 중단하게 한다. [5.14]

## 로그 끝을 넘는 요청

로그마다 다르다.

| 로그 | 로그 끝을 넘는 부분의 호스트 버퍼 |
|---|---|
| 01h~06h | 건드리지 않는다 `[제품]` |
| 07h, 08h | 요청한 블록을 모두 반환한다. 끝을 넘는 부분은 [0h로 채운다](telemetry.md#반환하는-데이터) `[제품]` [5.14.1.7, 5.14.1.8] |
| 0Bh | [0h로 채운다](predictable-latency.md#predictable-latency-event-aggregate-로그-lid-0bh) `[제품]` [5.14.1.11] |
| 0Fh | [0h로 채운다](endurance-group-log.md#endurance-group-event-aggregate-로그-lid-0fh) [5.14.1.15] |
| 09h, 0Ah, 0Ch, 0Dh, 0Eh, 80h, 81h, C7h, D3h, D4h, D5h, D6h, DBh | 건드리지 않는다 `[결정]`. 01h~06h와 같게 한다 |

아래는 버퍼를 건드리지 않는 로그의 규칙이다. `[제품]` 표시는 01h~06h에 대한 것이고, 표에서 `[결정]`으로 정한 로그에도 똑같이 적용한다.

`[제품]` 호스트가 버퍼에 미리 채워 둔 값을 보고 로그가 어디서 끝났는지 알 수 있게 한다. 규격은 이 로그들의 끝을 넘는 dword의 값을 정하지 않는다. [5.14]

- `[제품]` LPO부터 요청 길이만큼 읽을 때 로그 끝을 넘어도 오류로 하지 않고 성공으로 완료한다.
- `[제품]` LPO부터 로그 끝까지만 전송한다. 그 뒤의 호스트 버퍼에는 0h를 포함해 아무것도 쓰지 않는다.
- `[결정]` 전송 단위를 맞추려고 로그 끝 뒤에 값을 덧붙여 쓰지 않는다. 로그의 크기는 모두 4의 배수이므로 dword 단위로 정확히 끝낼 수 있다.
- 실제로 전송한 길이는 CQE로 알리지 않는다. CQE Dword 0은 0h이다. `[결정]`
- LPO 자체가 로그의 크기보다 크면 이 규칙이 아니라 [검사 순서](#검사-순서)의 7에 따라 중단한다. 규격의 필수 요구이다. [5.14]
- `[결정]` MDTS는 로그의 크기가 아니라 요청 길이로 검사한다. MDTS(512 KiB, [부 컨트롤러](secondary-controllers.md#최대-전송-크기)는 256 KiB)를 넘게 요청하면 로그가 작아도 중단한다. [5.15.2.2]
- `[결정]` 데이터 포인터도 요청 길이 전체를 검사한다. 쓰지 않을 부분의 PRP 항목이 잘못되었어도 중단한다.

예: SMART / Health Information(512바이트)

| LPO | 요청 길이 | 결과 |
|---|---|---|
| 0 | 4,096 | 성공. 버퍼의 바이트 511:0만 쓴다. 바이트 4095:512는 그대로 둔다 |
| 256 | 512 | 성공. 버퍼의 바이트 255:0만 쓴다 |
| 512 | 512 | 성공. 버퍼에 아무것도 쓰지 않는다 |
| 516 | 4 | Invalid Field in Command |
| 0 | 1 MiB | Invalid Field in Command. MDTS를 넘는다 |

## 로그 데이터

- 명령 하나가 반환하는 데이터는 한 시점의 값이어야 한다. 항목이 추가되는 도중의 값이 섞이면 안 된다. `[결정]` 여러 명령으로 나누어 읽는 동안 내용이 바뀌는 것은 막지 않는다. 0Dh는 [reporting context](persistent-event-log.md#reporting-context)로, 0Eh는 [RAE=1로 읽는 동안의 고정](lba-status-log.md#lba-status-information-로그-lid-0eh)으로 막는다.
- 여러 바이트로 된 값은 little endian이다. 예약된 부분은 [0h로 채운다](reserved-fields.md#컨트롤러가-반환하는-데이터).
- 명령의 CQE를 올리기 전에 생긴 변화는 그 뒤에 제출된 Get Log Page에 보여야 한다. `[결정]` 갱신 주기를 따로 정한 필드는 예외이다.
- 가져온 때부터 [20 ms 안에](admin-commands.md#조회-명령을-바로-처리하기) 완료한다. `[제품]` 새 캡처를 요청한 Telemetry Host-Initiated(07h) 읽기는 [예외이다](telemetry.md#io를-멈추지-않기). `[제품]`

## 호스트가 지키는 전제

- 비동기 이벤트에 쓰지 않는 로그를 읽을 때 RAE를 0으로 둔다. (권장) [5.14]
- LPO는 dword에 맞춘다. (필수) [5.14]
- SMART / Health Information을 읽을 때 NSID로 FFFFFFFFh를 쓴다. (권장) [5.14.1.2] 컨트롤러는 0h도 똑같이 처리한다.
- 01h~06h의 로그 끝을 알아내려면 명령을 보내기 전에 버퍼를 로그에 나오지 않는 값으로 채워 둔다. `[결정]`

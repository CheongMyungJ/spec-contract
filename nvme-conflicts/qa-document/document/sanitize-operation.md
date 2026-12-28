# Sanitize 진행, 완료, 실패

sanitize가 시작된 뒤의 동작을 다룬다. 명령의 필드와 거절 조건은 [sanitize-command.md](sanitize-command.md)에 있다. 다음은 따로 다룬다.

| 문서 | 내용 |
|---|---|
| [sanitize-resume.md](sanitize-resume.md) | 전원 차단과 리셋 뒤에 이어서 하기, 저장할 상태 |
| [sanitize-bad-blocks.md](sanitize-bad-blocks.md) | 지워지지 않는 블록을 빼고 계속하기, 64개 한도 |
| [sanitize-thermal-pause.md](sanitize-thermal-pause.md) | 온도가 높을 때 멈췄다가 이어서 하기 |
| [sanitize-indicator.md](sanitize-indicator.md) | 진행 중과 실패를 활동 표시등으로 보이기 |

## 시작할 때 할 일

어느 컨트롤러에서 시작했든 NVM subsystem의 모든 컨트롤러가 다음을 한다. [5.24]

- 아직 해소되지 않은 Sanitize Operation Completed, Sanitize Operation Completed With Unexpected Deallocation 비동기 이벤트를 지운다.
- Sanitize Status 로그를 갱신한다.
- 허용되지 않는 명령을 제출된 것이든 처리 중인 것이든 모두 Sanitize In Progress로 중단한다.
- 진행 중인 device self-test를 중단한다.
- 자율 전원 상태 전환(autonomous power state transition)을 멈춘다. [8.4.2]
- 열려 있는 stream의 stream identifier를 [모두 해제한다](stream-lifecycle.md#한꺼번에-해제하는-때).

Persistent Event Log에는 SMART / Health 스냅샷과 [Sanitize Start 이벤트](persistent-event-types.md#sanitize-start-09h)를 차례로 기록한다. `[제품]` [5.14.1.13.1.9] 이 로그의 reporting context는 모두 [없앤다](persistent-event-log.md#reporting-context). `[결정]`

`[결정]` 우리 제품의 내부 작업은 다음과 같이 처리한다. 옛 사용자 데이터가 sanitize 뒤에 다시 매체에 기록되거나 읽히지 않게 하기 위해서다. [8.15]

- 중단한 Write가 나중에 매체나 캐시에 데이터를 남기지 않게 한다.
- [백그라운드 복구](read-verify.md#백그라운드-복구)를 멈추고 결과를 버린다.
- [IDR 묶음](dataset-management.md#idr-범위-미리-읽기)과 미리 읽은 데이터를 버린다.
- CQE를 올린 뒤 남아 있던 내부 할당 해제를 버린다. sanitize 뒤나 재부팅 뒤에 재생하지 않는다.
- 논리 블록에서 옛 데이터로 가는 위치 정보를 되살릴 수 없게 버린다. 그래서 sanitize가 실패하거나 끊겨도 아직 지우지 못한 옛 데이터를 [어떤 명령으로도 반환하지 않는다](#실패와-회복).

## 지우는 범위

- 캐시, PMR, 할당되지 않았거나 해제된 매체 영역까지 사용자 데이터가 있을 수 있는 모든 곳이 대상이다. CMB에서는 Submission Queue와 Completion Queue를 뺀 모든 데이터가 바뀐다. 큐가 바뀌는지는 구현에서 정한다. [8.15] 우리 제품에서 바뀐 뒤의 내용은 [cmb-registers.md](cmb-registers.md#sanitize)와 [pmr-operation.md](pmr-operation.md#sanitize)에 있다.
- Replay Protected Memory Block과 boot partition은 바꾸지 않는다. [8.15]
- 바꾸지 못한 부분이 있는데 성공으로 끝냈다면, 그 부분의 사용자 데이터는 관리 인터페이스를 포함한 어떤 경로로도 영구히 접근할 수 없어야 한다. 매체, 캐시, CMB에서 꺼내 쓰는 것도 막는다. [8.15] [지워지지 않아 뺀 블록](sanitize-bad-blocks.md#사용에서-빼기)이 여기에 해당한다.
- 시작한 sanitize는 중단할 수 없다. Controller Level Reset이나 전원 차단이 있어도 [이어서 진행한다](sanitize-resume.md). [8.15] [온도 때문에 잠시 멈추는 것](sanitize-thermal-pause.md)은 중단이 아니다. `[제품]`

| 종류 | 방법 [8.15] |
|---|---|
| Block Erase | 매체 고유의 저수준 블록 지우기 |
| Overwrite | 고정 패턴을 한 번 이상 기록 |

### Overwrite 패턴

전체 횟수는 OWPASS이며 0h는 16회이다. [5.24, 8.15]

| OIPBP | 전체 횟수 | pass | 보호 정보를 뺀 사용자 데이터 | 보호 정보(있으면) |
|---|---|---|---|---|
| 0 | 모두 | 모두 | OVRPAT | FFFFFFFF_FFFFFFFFh |
| 1 | 짝수 | 첫 번째 | OVRPAT의 반전 | 00000000_00000000h |
| 1 | 홀수 | 첫 번째 | OVRPAT | FFFFFFFF_FFFFFFFFh |
| 1 | 모두 | 두 번째 이후 | 앞 pass의 반전 | 앞 pass의 반전 |

## 해제 여부

sanitize가 성공했을 때 논리 블록을 해제할지 정한다. [5.24, 5.21.1.23]

| No-Deallocate After Sanitize | 동작 |
|---|---|
| 0 | 해제한다 |
| 1 | 해제하지 않는다 |

- 0일 때 해제하는 것은 규격의 권장(should)이다. `[결정]` 우리 제품은 항상 해제한다.
- 해제한 블록의 읽기 값은 [dataset-management.md](dataset-management.md#해제되었거나-기록된-적-없는-블록-읽기)를 따른다.
- 원래 할당되지 않았던 블록은 어느 경우든 할당되지 않은 상태로 남는다.

### 해제하지 않을 때의 추가 매체 작업

NODMMAS=10b로 보고하므로, No-Deallocate After Sanitize=1인 sanitize에서는 할당된 모든 블록을 읽을 수 있게 만든다. Block Erase 직후의 매체를 그대로 읽으면 오류가 날 수 있기 때문이다. [8.15, A.3]

| 종류 | 추가 작업 | 이후 읽히는 값 |
|---|---|---|
| Block Erase | `[결정]` 할당된 블록에 오른쪽 값을 기록한다 | 데이터와 메타데이터(보호 정보 제외)는 모두 0h, 보호 정보는 FFFFFFFF_FFFFFFFFh |
| Overwrite | `[결정]` 마지막 pass의 패턴으로 읽히지 않는 할당된 블록이 있으면 그 패턴을 다시 기록한다 | 마지막 pass의 패턴 |

- 추가 작업이 끝나야 sanitize가 완료된 것이다. 그 전에는 진행 중으로 보고하고, 완료 이벤트도 보내지 않는다. [8.15]
- `[결정]` 추가 작업이 실패하면 sanitize 실패로 처리한다.

## 진행 중과 실패 상태의 명령 제한

모든 컨트롤러에 적용한다. "실패 상태"는 sanitize가 실패한 뒤 새 sanitize가 시작되거나 회복될 때까지이다. [5.24, 8.15.1]

| 명령 | 진행 중 | 실패 상태 |
|---|---|---|
| Flush | [flush.md](flush.md)를 따름 | Sanitize Failed로 중단 |
| 그 밖의 I/O 명령 | Sanitize In Progress로 중단 | Sanitize Failed로 중단 |
| Sanitize | Sanitize In Progress로 중단 | [실패와 회복](#실패와-회복)을 따름 |
| 아래 표에서 허용한 Admin 명령 | 처리 | 처리 |
| 그 밖의 Admin 명령과 명령 옵션 | Sanitize In Progress로 중단 | Sanitize Failed로 중단 |

허용하는 Admin 명령 [8.15.1, Figure 486]

| 명령 | 추가 제한 |
|---|---|
| Abort, Asynchronous Event Request, Keep Alive, Identify, Get Features | 없음 |
| Create/Delete I/O Completion Queue, Create/Delete I/O Submission Queue | 없음 |
| Get Log Page | 아래 로그만 허용 |
| Set Features | Namespace Write Protection Config 기능은 허용하지 않음 |
| NVMe-MI Receive, NVMe-MI Send | NVMe Management Interface 규격이 명시적으로 허용한 것만 |
| Opcode 7Fh (Fabrics) | Property Set, Property Get, Connect, Disconnect, Authentication Send, Authentication Receive. 제조사 고유 Fabrics 명령은 사용자 데이터를 바꾸거나 읽지 않는 것만 |
| 제조사 고유 명령 | 사용자 데이터를 바꾸거나 읽지 않는 것만 |

허용하는 로그 페이지 [8.15.1, Figure 486]

- Error Information. LBA 필드는 0으로 반환한다.
- SMART / Health Information
- Changed Namespace List
- Reservation Notification
- Sanitize Status
- Asymmetric Namespace Access

이 목록에 없는 로그는 제조사 고유 로그도 중단한다. 따라서 [Telemetry 로그](telemetry.md#sanitize와의-관계)(07h, 08h), [Endurance Group Information](endurance-group-log.md)(09h), [Persistent Event 로그](persistent-event-log.md)(0Dh), [로그 DBh](protection-information.md#건너뛴-블록-수-로그-dbh)와 로그 D4h([합친 횟수](async-event-merge-log.md), [Keep Alive 간격](keep-alive.md#keep-alive-간격-로그)), [로그 D5h](error-history-log.md), [C7h](reservation-ignore-key-log.md), [D3h](secondary-allocation-log.md), [D6h](write-hint-violation-log.md)도 읽을 수 없다.

- Firmware Commit이 허용되지 않으므로 진행 중에 새 펌웨어를 활성화할 수 없다. 다른 경로로도 활성화하지 않는다. [5.24, 8.15.1]

### Persistent Memory Region

- 진행 중이거나 실패 상태이면 PMR이 켜지지 않게 한다. PMRCTL.EN을 1로 써도 PMRSTS.NRDY를 0으로 바꾸지 않는다. [8.15.1]
- 시작을 기다리는 동안 쓴 EN도 똑같이 다룬다. [sanitize-command.md](sanitize-command.md#기다리는-동안-상황이-바뀌면) 참고.
- `[결정]` 제한이 끝났을 때 PMRCTL.EN이 여전히 1이면 그때 [PMR을 켜는 절차](pmr-operation.md#켜고-끄기)를 시작한다.

## 진행 상황과 Sanitize Status 로그

LID 81h, 512바이트. 전원을 껐다 켜거나 리셋해도 유지하며, CSTS.RDY=1이면 항상 유효한 값을 담는다. [5.14.1.16.2]

| 바이트 | 필드 | 내용 |
|---|---|---|
| 01:00 | SPROG | 진행률의 분자(분모 65,536). SSTAT 비트 2:0이 010b가 아니면 FFFFh. 추가 매체 작업이 있으면 그 시간도 포함 |
| 03:02 | SSTAT | 아래 표 |
| 07:04 | Sanitize Command Dword 10 Information (SCDW10) | 이 sanitize를 시작한 명령의 Command Dword 10 |
| 11:08 | Estimated Time For Overwrite | 16 pass 기준. 추가 매체 작업은 제외 |
| 15:12 | Estimated Time For Block Erase | 위와 같음(pass 기준은 없음). [실제 걸린 시간으로 갱신한다](#예상-시간-갱신) `[제품]` |
| 19:16 | Estimated Time For Crypto Erase | `[결정]` FFFFFFFFh. 지원하지 않는다 |
| 23:20 | Estimated Time For Overwrite With No-Deallocate Media Modification | No-Deallocate After Sanitize=1일 때, 추가 매체 작업을 포함한 시간 |
| 27:24 | Estimated Time For Block Erase With No-Deallocate Media Modification | 위와 같음 |
| 31:28 | Estimated Time For Crypto Erase With No-Deallocate Media Modification | `[결정]` FFFFFFFFh. 지원하지 않는다 |
| 511:32 | 예약 | |

예상 시간은 초 단위이다. 0h는 명령이 완료될 때 sanitize도 끝난다는 뜻이고, FFFFFFFFh는 시간을 보고하지 않는다는 뜻이다. [5.14.1.16.2]

### 예상 시간 갱신

`[제품]` 매체는 쓸수록 지우는 시간이 길어진다. 출하 때 값을 계속 보여 주면 호스트가 시간을 너무 짧게 잡는다.

- `[제품]` **Block Erase나 Crypto Erase가 성공으로 끝나면** 그 방식의 예상 시간(바이트 15:12나 19:16)을 실제로 걸린 시간으로 바꾼다. Crypto Erase는 [지원하지 않으므로](sanitize-command.md#지원-기능) 지금은 Block Erase에만 해당하고, 지원하게 되면 똑같이 적용한다.
- `[제품]` 다음 sanitize의 시간은 **어느 필드에도 반영하지 않는다.**
  - No-Deallocate After Sanitize가 1인 것. 바이트 27:24와 31:28에도 반영하지 않는다
  - 도중에 전원이 꺼졌거나 리셋을 거친 것
  - 실패한 것
  - Overwrite
- `[결정]` [온도 때문에 멈춘 적이 있는 것](sanitize-thermal-pause.md)도 반영하지 않는다. 멈춘 시간은 매체가 지우는 데 걸리는 시간이 아니다.
- `[결정]` "리셋을 거친 것"은 진행 중에 어느 컨트롤러에서든 Controller Level Reset이 일어난 것이다.
- `[결정]` 시간은 sanitize를 시작한 때부터 완료로 보고할 때까지이다. 명령을 받고 I/O를 기다린 시간은 넣지 않는다. 초 단위로 올림하며 FFFFFFFEh를 넘지 않는다.
- `[결정]` 평균이나 최댓값을 쓰지 않고 가장 최근 값으로 바꾼다. 전보다 짧아졌으면 줄인다. SSTAT를 완료로 바꿀 때 함께 바꾼다.
- `[결정]` 전원 차단, 리셋, 펌웨어 갱신으로 출하 때 값으로 되돌리지 않는다.

예: 출하 때 Block Erase 60초

| 이어서 한 sanitize | 바이트 15:12 | 바이트 27:24 |
|---|---|---|
| Block Erase, 71.2초 만에 성공 | 72 | 출하 때 값 |
| Block Erase, No-Deallocate After Sanitize=1, 90초 만에 성공 | 72 | 출하 때 값 |
| Block Erase, 도중에 한 컨트롤러가 리셋됨, 80초 만에 성공 | 72 | 출하 때 값 |
| Block Erase, 실패 | 72 | 출하 때 값 |

SSTAT [5.14.1.16.2]

| 비트 | 내용 |
|---|---|
| 15:9 | 예약 |
| 8 (Global Data Erased) | 가장 최근의 성공한 sanitize 이후(sanitize한 적이 없으면 제조 이후) 논리 블록에 쓴 적도 없고 PMR을 켠 적도 없으면 1, 아니면 0 |
| 7:3 | 가장 최근 sanitize가 Overwrite이면 끝난 pass 수, 아니면 0h |
| 2:0 | 아래 상태 |

| 비트 2:0 | 상태 |
|---|---|
| 000b | sanitize한 적 없음 |
| 001b | 성공(추가 매체 작업 포함) |
| 010b | 진행 중(추가 매체 작업 포함) |
| 011b | 실패 |
| 100b | 성공. 해제하지 말라고 했지만 모든 블록을 해제함. NDI=0인 우리 제품에서는 쓰지 않는다 |

갱신 시점 [8.15]

- NVM subsystem의 어느 컨트롤러든 준비 상태가 되기 전에 초기화한다.
- sanitize를 시작한 명령의 CQE를 올리기 전에 갱신한다.
- sanitize가 끝났을 때, 비동기 이벤트의 CQE를 올리기 직전에 갱신한다.
- 진행 중에는 주기적으로 갱신하는 것을 권장한다. `[결정]` 우리 제품은 진행률이 달라졌으면 적어도 5초마다 SPROG를 갱신한다.

호스트가 지키는 전제 (권장) [8.15]

- 진행 중에 이 로그를 주기적으로 읽을 수 있지만, sanitize를 방해하지 않도록 몇 분에 한 번 이하로 줄인다. 컨트롤러는 자주 읽는다고 거절하지 않는다. `[결정]`
- sanitize가 끝나면 이 로그를 읽는다. 완료 이벤트가 있었으면 이때 해소된다.

## 완료

- 성공하면 Global Data Erased를 1로 둔다. [8.15]
- Sanitize Status 로그를 갱신한 뒤, Sanitize 명령을 받았던 컨트롤러가 Asynchronous Event Request 명령 하나를 완료한다(대기 중인 것이 있으면). 성공과 실패 모두 해당한다. [8.15] 대기 중인 것이 없거나 다른 이벤트가 함께 쌓여 있으면 [async-event-reporting.md](async-event-reporting.md)를 따른다.

| 필드 | 값 [5.2, 8.15] |
|---|---|
| Asynchronous Event Type | 110b |
| Log Page Identifier | 81h |
| Asynchronous Event Information | 01h (Sanitize Operation Completed) |

- 02h (Sanitize Operation Completed With Unexpected Deallocation)는 우리 제품에서 발생하지 않는다. Sanitize Config 기능을 지원하지 않고 NDI=0이기 때문이다. [5.2]
- 호스트가 Retain Asynchronous Event=0으로 Sanitize Status 로그를 읽으면 이벤트가 해소된다. [5.2]
- 시작할 때 멈춘 전원 관리를 모든 컨트롤러가 다시 시작할 수 있다. [8.15]
- 성공이든 실패든 Persistent Event Log의 [Memory Buffer를 지우고](persistent-event-retention.md#sanitize와의-관계) `[제품]` [Sanitize Completion 이벤트](persistent-event-types.md#sanitize-completion-0ah)를 기록한 뒤 비동기 이벤트를 보낸다. [5.14.1.13.1.10]

## 실패와 회복

- 실패하면 위 표의 "실패 상태" 제한을 모든 컨트롤러에 적용한다. [5.24, 8.15.1]
- 지워지지 않는 블록이 [64개를 넘으면](sanitize-bad-blocks.md) 실패로 끝낸다. `[제품]` 온도가 높아 멈춘 것은 실패가 아니다. `[제품]`
- `[결정]` 실패한 뒤 Exit Failure Mode로 회복해도 옛 사용자 데이터를 반환하지 않는다. 모든 논리 블록은 해제된 상태이며, No-Deallocate After Sanitize가 1이었어도 같다. 읽기 값은 [dataset-management.md](dataset-management.md#해제되었거나-기록된-적-없는-블록-읽기)를 따른다. 물리적으로 다 지웠다는 뜻은 아니므로 Global Data Erased는 1로 하지 않는다.
- `[결정]` 실패 상태인지 여부와 실패한 sanitize의 completion mode는 리셋하거나 전원을 껐다 켜도 유지한다.

실패 상태에서 들어온 Sanitize 명령 [5.24]

| 실패한 sanitize의 mode | Exit Failure Mode | AUSE=0인 시작 명령 | AUSE=1인 시작 명령 |
|---|---|---|---|
| restricted (AUSE=0) | Sanitize Failed로 중단 | 허용 | Sanitize Failed로 중단 |
| unrestricted (AUSE=1) | 회복하고 성공으로 완료 | 허용 | 허용 |

- "허용"은 나머지 [거절 조건](sanitize-command.md#거절-조건과-순서)을 통과하면 시작한다는 뜻이다.
- 새 sanitize가 시작되면 실패 상태가 끝나고 진행 중 상태가 된다. 그 sanitize도 실패하면 새로 실패한 쪽의 mode를 따른다.
- Exit Failure Mode로 회복하면 명령 제한을 모두 푼다. `[결정]` Sanitize Status 로그는 바꾸지 않는다. 비트 2:0은 "가장 최근 sanitize"의 결과이므로 011b로 남는다. 따라서 명령을 제한할지는 이 값이 아니라 별도로 저장한 실패 상태로 판단한다.

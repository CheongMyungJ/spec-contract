# 컨트롤러의 종류와 지원 범위

I/O 컨트롤러와 administrative controller(이하 관리 전용 컨트롤러)의 차이, 종류마다 지원해야 하는 명령, 로그, Feature를 다룬다. [7.1]

## 종류

| | I/O 컨트롤러 | 관리 전용 컨트롤러 |
|---|---|---|
| 하는 일 | 논리 블록 데이터와 메타데이터 접근, 관리 명령 | 관리 명령만. 논리 블록 데이터와 메타데이터에 접근하는 명령은 지원하지 않는다 [7.1] |
| Identify Controller의 CNTRLTYPE(바이트 111) | 1h | 3h [5.15.2.2] |
| Class Code의 PI | 02h | 03h [2.1.5] |
| I/O 큐 | 있음 | **지원하면 안 된다** [7.1.2] |
| 연결된 네임스페이스 | 있을 수 있음 | **연결하면 안 된다** [7.1.2] |

- `[결정]` NVM subsystem에 관리 전용 컨트롤러를 하나 둔다. I/O 컨트롤러와 다른 PCI Function에 두고, Function 0은 I/O 컨트롤러가 쓴다. 부트 소프트웨어가 Function 0에서 부트 장치를 찾기 때문이다.
- I/O 컨트롤러는 [주 컨트롤러](virtualization.md)와 그에 딸린 부 컨트롤러로 나뉜다. `[결정]` 부 컨트롤러는 I/O 컨트롤러의 하나이며 일부 명령과 Feature를 지원하지 않는다. 아래 표와 다른 점은 [secondary-controllers.md](secondary-controllers.md)에 있다. `[제품]`
- Discovery controller는 NVMe over Fabrics용이므로 두지 않는다. [7.1.3]
- 다른 문서의 "컨트롤러", "모든 컨트롤러"는 관리 전용 컨트롤러를 포함한다. I/O 큐, I/O 명령, 연결된 네임스페이스에 관한 규칙은 해당하는 것이 없을 뿐이다. `[결정]`

## 관리 전용 컨트롤러가 다르게 하는 것

- I/O 큐를 만들고 지우는 명령은 Invalid Command Opcode로 중단한다. [Figure 430]
- 큐는 Admin Submission Queue와 Admin Completion Queue 하나씩뿐이다. [7.1] 큐 1 이상의 Doorbell 쓰기는 [만들지 않은 큐](invalid-doorbell.md#비동기-이벤트로-알리기)의 Doorbell로 처리한다. `[결정]`
- [Namespace Attachment](namespace-attachment.md#검사와-상태)의 Controller List에 관리 전용 컨트롤러가 있으면 Controller List Invalid로 중단한다. [5.19.1]
- active 네임스페이스 목록은 늘 비어 있다. 할당된 네임스페이스는 Identify의 [할당 목록](identify.md#네임스페이스-목록-cns-02h-10h)(CNS 10h, 11h)으로 조회한다. `[결정]`
- CC.IOSQES, CC.IOCQES와 Identify Controller의 SQES, CQES는 쓰지 않는다. CC의 두 필드는 읽기 전용 0h이다. [3.1.5] Identify Controller에서 다르게 보고하는 값은 [identify-controller.md](identify-controller.md)의 "관리 전용" 열에 있다.
- `[결정]` CAP.CSS는 I/O 컨트롤러와 같은 01h이다. Format NVM, Sanitize 같은 NVM Command Set의 Admin 명령을 지원하므로 비트 44("Admin Command Set만 지원")를 1로 하지 않는다. [3.1.1, 3.1.5]
- `[결정]` CMB와 PMR을 두지 않는다. CAP.CMBS와 CAP.PMRS는 0, CMBLOC, CMBSZ, PMRCAP은 0h이다. VWC는 00h이다.
- `[결정]` MSI-X 표의 항목은 하나(TS=0h), MSI의 MMC는 000b이다. Admin Completion Queue만 인터럽트를 쓰기 때문이다.
- FID 84h를 지원하지 않으므로 NWPC는 00h이다. `[결정]`

## 관리 명령이 겹칠 때

`[제품]` 관리 전용 컨트롤러로 구성 작업을 하는 도중에 I/O 호스트의 요청이 끼어들면 할당 계획이 틀어진다.

- `[제품]` 관리 전용 컨트롤러가 Namespace Management나 Namespace Attachment 명령을 처리하는 동안 I/O 컨트롤러로 Namespace Management나 Namespace Attachment 명령이 오면, 앞의 명령이 끝날 때까지 시작하지 않고 기다리게 한다. 두 명령의 opcode나 대상 네임스페이스가 달라도 같다. `[결정]`
- `[결정]` "처리하는 동안"은 관리 전용 컨트롤러가 명령을 가져온 때부터 CQE를 올릴 때까지이다. 차례를 기다리는 시간도 넣는다.
- `[제품]` 명령 하나 단위로 막는다. 관리 전용 컨트롤러의 명령과 명령 사이에는 막지 않는다. `[결정]` I/O 컨트롤러가 명령을 가져온 때 관리 전용 컨트롤러가 이미 가져와 끝내지 않은 명령만 기다린다. 그 뒤에 온 명령 때문에 더 기다리지 않는다.
- `[제품]` 기다리는 한도는 **T_mgmt**(6초)이다. I/O 컨트롤러가 명령을 받은 때부터 잰다. `[결정]` "받은 때"는 큐에서 가져온 때이다.
- `[제품]` 6초가 지나면 거절하지 않는다. 관리 전용 컨트롤러의 명령이 끝나지 않았어도 더 미루지 않고 처리한다. [아래](#6초가-지나-함께-처리할-때)를 따른다.
- `[결정]` 기다리던 명령은 가져온 순서대로 시작하고, 그때 상태로 처음부터 검사한다.
- `[결정]` 기다리는 명령은 다른 Admin 명령을 막지 않는다. [조회 명령](admin-commands.md#조회-명령을-바로-처리하기)은 그동안에도 20 ms 안에 답한다.
- `[결정]` 기다리는 명령에 Abort가 오면 Command Abort Requested로 중단한다. 그 컨트롤러가 리셋되거나 셧다운하면 명령이 없어진다. 관리 전용 컨트롤러가 리셋되어 앞의 명령이 없어지면 바로 시작한다. 단, 앞의 명령이 [확정한 삭제](namespace-management.md#확정과-완료)이면 그 삭제가 끝나거나 6초가 지난 뒤 시작한다.
- 거꾸로 I/O 컨트롤러의 명령이 먼저 처리되고 있으면 [기존 순서 규칙](namespace-management.md#명령)을 따른다. 한도가 있는 이 규칙은 관리 전용 컨트롤러의 명령을 기다릴 때만 적용한다. `[결정]`

| 상황 | 결과 |
|---|---|
| 관리 전용 컨트롤러가 네임스페이스를 만드는 중, I/O 컨트롤러로 연결 명령이 옴 | 만들기가 끝난 뒤 시작한다 |
| 같은 때 I/O 컨트롤러로 Identify가 옴 | 바로 답한다 |
| I/O 컨트롤러로 Read가 옴 | 바로 처리한다 |
| 관리 전용 컨트롤러의 전체 삭제가 9초 걸리고, 시작 1초 뒤에 I/O 컨트롤러로 생성 명령이 옴 | 7초(받은 지 6초)에 생성을 처리한다 |
| 관리 전용 컨트롤러의 생성이 끝나고 연결 명령이 오기 전에 I/O 컨트롤러로 생성 명령이 옴 | 바로 처리한다 |

### 6초가 지나 함께 처리할 때

`[결정]`

- NVM subsystem에서 하나씩 한다는 [순서 규칙](namespace-management.md#명령)은 이때 관리 전용 컨트롤러의 명령에 대해서는 적용하지 않는다. Format NVM이나 다른 I/O 컨트롤러의 명령을 기다리는 규칙은 그대로이다.
- 두 명령이 겹쳐도 상태가 어긋나지 않게 한다. NSID 고르기, 용량 잡기, 네임스페이스 수와 만든 횟수의 갱신, 연결 상태의 갱신, 삭제의 확정은 각각 한 번에 하나씩 원자적으로 한다. 같은 NSID나 같은 용량을 두 명령에 주지 않는다.
- 나중 명령은 처리하는 시점에 확정된 상태로 검사한다. 앞의 명령의 끝나지 않은 결과를 기다리거나 짐작하지 않는다.

| 관리 전용 컨트롤러가 처리 중인 명령 | I/O 컨트롤러의 명령 | 결과 |
|---|---|---|
| 확정한 삭제. 용량이 아직 돌아오지 않음 | 생성 | 지금 할당되지 않은 용량으로 판단한다. 모자라면 Namespace Insufficient Capacity |
| 확정한 삭제 | 같은 네임스페이스의 연결이나 삭제 | 할당되지 않은 NSID로 온 것처럼 Invalid Field in Command |
| 확정하기 전의 삭제 | 같은 네임스페이스의 연결 | 연결한다. 삭제가 확정되면 함께 분리된다 |
| 컨트롤러 A에서의 분리. I/O를 기다리는 중 | 같은 네임스페이스를 A에서 분리 | 아직 연결된 상태이므로 분리를 시작한다. 먼저 적용한 쪽이 성공하고, 나중 쪽은 Namespace Not Attached |

## 지원하는 명령

M은 규격의 필수, O는 선택, P는 금지이다. [Figure 421~423, 430, 431] "지원"은 우리 제품이 지원한다는 뜻이다.

| Admin 명령 | I/O 컨트롤러 | 관리 전용 컨트롤러 |
|---|---|---|
| Create/Delete I/O Submission Queue, Create/Delete I/O Completion Queue | M | **P** |
| Get Log Page, Identify | M | M |
| Abort | M | O, 지원 `[결정]` |
| Set Features, Get Features | M | M. Feature를 하나라도 지원하면 반드시 지원한다 [7.1.2] |
| Asynchronous Event Request | M | M. Telemetry 로그, Firmware Commit이나 SMART / Health의 Critical Warning을 지원하면 필수이다 [Figure 430] |
| Namespace Management, Namespace Attachment | O, 지원 | O, 지원 `[제품]` |
| Keep Alive | PCIe에서는 O, 지원 `[제품]` | 왼쪽과 같음 |
| Firmware Commit, Firmware Image Download, Device Self-test | O, 지원 | O, 지원 `[결정]` |
| Doorbell Buffer Config | O, 지원 | O, 지원하지 않음 `[결정]` |
| Format NVM, Sanitize, Security Send, Security Receive | O, 지원 | O, 지원 `[결정]` |
| Get LBA Status | O, [지원](get-lba-status.md) `[결정]` | **P** |
| Virtualization Management | O, [주 컨트롤러가 지원](virtualization.md) `[결정]` | O, 지원하지 않음 `[결정]` |
| Directive Send, Directive Receive | O, [지원](directives.md) `[제품]` | O, 지원하지 않음 `[결정]` |
| NVMe-MI Send/Receive | O. 실제 지원 여부대로 보고한다 | 왼쪽과 같음 |

- I/O 컨트롤러는 I/O 명령 가운데 Flush, Write, Read를 반드시 지원한다. 나머지는 선택이다. [Figure 423] Reservation 명령 네 가지는 [예약을 지원하므로](reservation.md#지원-보고) 필수이다. `[제품]` [8.8]
- 관리 전용 컨트롤러는 I/O 명령을 하나도 지원하지 않는다. [7.1.2]
- 금지되었거나 지원하지 않는 명령은 Invalid Command Opcode로 중단한다. [4.6.1.2.1] 리셋 없이 활성화한 펌웨어에 새로 생긴 명령도 다음 리셋 전까지는 [지원하지 않는 명령이다](commands-supported-log.md#리셋-없이-펌웨어를-활성화했을-때). `[제품]`

## 지원하는 로그

[Figure 424, 425, 432, 433]

| 로그 | I/O 컨트롤러 | 관리 전용 컨트롤러 |
|---|---|---|
| Error Information (01h) | M | M |
| SMART / Health Information, 컨트롤러 범위 (02h) | M | O, 지원 `[결정]` |
| Firmware Slot Information (03h) | M | O, 지원 `[결정]` |
| Changed Namespace List (04h) | O, 지원 | O, 지원 `[결정]`. 연결된 네임스페이스가 없으므로 비어 있다 |
| Commands Supported and Effects (05h) | O, 지원 `[결정]` | **M** |
| Device Self-test (06h) | O, 지원 | O, 지원 `[결정]` |
| Sanitize Status (81h) | O, 지원 | O, 지원 `[결정]` |
| Telemetry Host-Initiated (07h), Telemetry Controller-Initiated (08h) | O, 지원 `[결정]` | O, 지원 `[결정]`. 규격의 표에는 08h가 없으나 LPA 비트 3은 둘을 함께 뜻한다 [5.15.2.2] |
| Endurance Group Information (09h) | O, 지원. Endurance Group을 지원하므로 필요하다 [8.17] | 왼쪽과 같음 |
| Predictable Latency Per NVM Set (0Ah), Predictable Latency Event Aggregate (0Bh) | O, [지원](predictable-latency.md) `[결정]` | 왼쪽과 같음. 예측 지연을 지원하면 모든 컨트롤러가 지원해야 한다 [8.18] |
| Asymmetric Namespace Access (0Ch) | O, [지원](ana.md) `[결정]` | **P** |
| Persistent Event (0Dh) | O, [지원](persistent-event-log.md) `[제품]` | O, 지원 `[결정]` |
| LBA Status Information (0Eh) | O, [지원](lba-status-log.md) `[결정]` | **P** |
| Endurance Group Event Aggregate (0Fh) | O, [지원](endurance-group-log.md#endurance-group-event-aggregate-로그-lid-0fh) `[결정]` | 왼쪽과 같음 |
| Reservation Notification (80h) | O, [지원](reservation-notification.md) `[제품]` | **P** |
| 이벤트를 합친 횟수와 Keep Alive 간격 (D4h), 지난 오류 기록과 [예약 충돌 횟수](reservation-conflict-limit.md) (D5h) | 지원 `[제품]` | 지원 `[결정]` |
| [키 확인 없이 등록을 바꾼 기록](reservation-ignore-key-log.md) (C7h) | 지원 `[제품]` | 지원 `[결정]`. NVM subsystem 전체의 기록을 읽는다 |
| [권장 정렬과 크기에 맞지 않는 쓰기의 횟수](write-hint-violation-log.md) (D6h) | 지원 `[제품]` | 지원하지 않음 `[결정]` |
| [리셋 전의 자원 배정 기록](secondary-allocation-log.md) (D3h) | 주 컨트롤러만 지원 `[제품]`. 부 컨트롤러는 지원하지 않음 `[결정]` | 지원하지 않음 `[결정]` |
| 나머지 | O. 실제 지원 여부대로 | O. 실제 지원 여부대로 |

- 명령의 공통 규칙과 로그마다의 문서는 [get-log-page.md](get-log-page.md#로그의-범위와-크기)에 있다.
- [Commands Supported and Effects 로그](commands-supported-log.md)는 위의 [명령 표](#지원하는-명령)에서 지원하는 명령만 지원한다고 표시한다. 관리 전용 컨트롤러의 I/O 명령 부분은 모두 0h이다. [5.14.1.5, 7.1.2]
- 금지되었거나 지원하지 않는 로그는 Invalid Field in Command나 Invalid Log Page 중 하나로 [중단한다](get-log-page.md#검사-순서). [5.14, 5.14.2] `[제품]`

## 지원하는 Feature

[Figure 426, 427, 434, 435] 값과 동작은 "문서" 열을 따른다.

| Feature | I/O 컨트롤러 | 관리 전용 컨트롤러 | 문서 |
|---|---|---|---|
| 01h Arbitration | M | **P** | [arbitration.md](arbitration.md#arbitration-기능-fid-01h) |
| 02h Power Management | M | O, 지원하지 않음 `[결정]` | [power-states.md](power-states.md#power-management-fid-02h) |
| 03h LBA Range Type | O, 지원하지 않음 `[결정]` | **P** | [lba-range-type.md](lba-range-type.md) |
| 04h Temperature Threshold | M | O, 지원 `[결정]` | [temperature-threshold.md](temperature-threshold.md) |
| 05h Error Recovery | M | **P** | [error-recovery.md](error-recovery.md) |
| 06h Volatile Write Cache | O, 지원 | **P** | [write-cache.md](write-cache.md) |
| 07h Number of Queues | M | **P** | [initialization.md](initialization.md#io-큐-수-정하기-fid-07h) |
| 08h Interrupt Coalescing, 09h Interrupt Vector Configuration | **M**. PCIe에서는 필수이다 [7.1.1] | O, 지원하지 않음 `[결정]`. I/O 큐에만 적용되는 기능이다 | [interrupts.md](interrupts.md#인터럽트-병합) |
| 0Ah Write Atomicity Normal | M | **P** | [atomicity.md](atomicity.md) |
| 0Bh Asynchronous Event Configuration | M | M. Firmware Commit을 지원하면 필수이다 | [async-event-request.md](async-event-request.md#asynchronous-event-configuration-fid-0bh) |
| 0Ch Autonomous Power State Transition | O, 지원 `[결정]`. 부 컨트롤러는 지원하지 않는다 | O, 지원하지 않음 `[결정]` | [autonomous-power-state.md](autonomous-power-state.md) |
| 0Dh Host Memory Buffer | O, 지원 `[결정]`. 부 컨트롤러는 지원하지 않는다 | O, 지원하지 않음 `[결정]` | [host-memory-buffer.md](host-memory-buffer.md) |
| 0Eh Timestamp | O, 지원 `[결정]` | O, 지원 `[결정]` | [timestamp.md](timestamp.md) |
| 0Fh Keep Alive Timer | O, 지원 `[제품]` | O, 지원 `[제품]` | [keep-alive.md](keep-alive.md) |
| 10h Host Controlled Thermal Management | O, 지원 `[제품]` | O, 지원하지 않음 `[결정]` | [thermal-management.md](thermal-management.md) |
| 11h Non-Operational Power State Config | O, 지원 `[결정]`. 부 컨트롤러는 지원하지 않는다 | O, 지원하지 않음 `[결정]` | [power-states.md](power-states.md#절전-상태의-백그라운드-작업-fid-11h) |
| 12h Read Recovery Level Config, 13h Predictable Latency Mode Config, 14h Predictable Latency Mode Window | O, 지원 `[결정]` | O, 지원 `[결정]`. 모든 컨트롤러가 지원해야 한다 [8.16, 8.18] | [predictable-latency.md](predictable-latency.md) |
| 15h LBA Status Information Attributes | O, 지원 `[결정]` | **P** | [lba-status-log.md](lba-status-log.md#보고-간격-fid-15h) |
| 16h Host Behavior Support | O, 지원 | O, 지원 `[결정]` | [power-loss-recovery.md](power-loss-recovery.md#복구-중의-io-명령) |
| 17h Sanitize Config | O, 지원하지 않음 `[결정]` | O, 지원하지 않음 `[결정]` | [sanitize-command.md](sanitize-command.md#sanitize-config를-지원하게-되면-fid-17h) |
| 18h Endurance Group Event Configuration | O, 지원 `[결정]` | O, 지원 `[결정]` | [endurance-group-log.md](endurance-group-log.md#경고-통지-켜기-fid-18h) |
| 80h Software Progress Marker | O, 지원 | O, 지원하지 않음 `[결정]` | [initialization.md](initialization.md#software-progress-marker-fid-80h) |
| 81h Host Identifier, 82h Reservation Notification Mask, 83h Reservation Persistence | **M**. 예약을 지원하므로 필수이다 [8.8] | O, 지원하지 않음 `[결정]` | [reservation.md](reservation.md#host-identifier-fid-81h), [reservation-notification.md](reservation-notification.md#마스크) |
| 84h Namespace Write Protection Config | O, 지원 | O, 지원하지 않음 `[결정]`. 연결된 네임스페이스가 없어 바꿀 대상이 없다 | [write-protection-state.md](write-protection-state.md) |
| 나머지 | O. 실제 지원 여부대로 | O. 실제 지원 여부대로 | |

금지되었거나 지원하지 않는 Feature의 Set Features와 Get Features는 Invalid Field in Command로 중단한다. [7.8]

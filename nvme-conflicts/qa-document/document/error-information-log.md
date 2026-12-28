# Error Information 로그 (LID 01h)

오류로 끝난 명령의 자세한 정보와, 특정 명령과 관계없는 오류를 담는다. [5.14.1.1] 컨트롤러마다 따로 둔다. 지우기 전에 옮겨 두는 기록은 [error-history-log.md](error-history-log.md)에 있다.

## 항목 수와 순서

- 64바이트 항목 64개, 모두 4,096바이트이다. Identify Controller의 ELPE(바이트 262, 0's based)는 3Fh이다. `[결정]`
- 가장 최근 오류를 첫 항목으로, 그 뒤로 최근 순서대로 둔다. [5.14.1.1]
- 가득 찼을 때 새 항목이 생기면 가장 오래된 항목을 버리고 새 항목을 넣는다. 규격의 권장이며 그대로 따른다. [5.14.1.1] 버린 항목은 D5h로 옮기지 않는다. `[결정]`
- 빈 항목은 64바이트가 모두 0h이다. Error Count가 0h이면 유효하지 않은 항목이라는 뜻이다. [5.14.1.1]

## 항목을 만드는 때

- 오류 상태로 끝난 명령마다 항목을 하나 만든다. `[결정]` 다음은 예외이다.

| 경우 | 항목 |
|---|---|
| Compare and Write에서 비교가 맞지 않음 | [만들지 않는다](compare-and-write.md#비교-실패는-error-information-로그에서-제외) `[제품]` |
| 쓰기 보호로 중단된 I/O 명령 | [1, 257, 513, …번째만](write-protection-commands.md#error-information-로그-제한) `[제품]` |
| 같은 호스트가 같은 네임스페이스에서 되풀이하는 Reservation Conflict | [첫 번째와, 그 뒤 60초마다 많아야 하나](reservation-conflict-limit.md#항목을-남기는-때) `[제품]` |
| 전원 차단 뒤의 복구 때문에 Namespace Not Ready로 끝남 | [만들지 않는다](power-loss-recovery.md#복구-중의-io-명령) |
| 슬롯 전력 한도가 너무 낮아 Namespace Not Ready로 끝남 | [만들지 않는다](power-limits.md#한도가-너무-낮을-때) `[결정]` |
| ANA 상태 때문에 Asymmetric Access Transition이나 Asymmetric Access Persistent Loss로 끝남 | [만들지 않는다](ana-commands.md#error-information-로그) `[결정]` |
| Command Interrupted로 끝남 | [만들지 않는다](command-interrupted.md#쓸-수-있는-조건) |
| 모든 네임스페이스에 적용하는 Set Features의 실패 | [걸린 네임스페이스마다 하나씩, 최대 8개](set-features.md#모든-네임스페이스에-적용할-때) `[제품]` |

- `[제품]` [Write Uncorrectable로 표시된 블록](write-uncorrectable.md#표시된-블록-읽기) 때문에 실패한 읽기도 항목을 하나 남긴다. SMART의 Media and Data Integrity Errors를 올리지 않으므로 이 항목이 기록이 된다. `[결정]` 블록이 여러 개여도 명령마다 하나이다.
  - `[제품]` 같은 블록을 되풀이해 읽어도 **실패한 명령마다** 남긴다. 횟수를 제한하지 않는다.
- 특정 명령과 관계없는 오류는 [잘못된 Doorbell](invalid-doorbell.md#비동기-이벤트로-알리기), [주기 점검의 실패](permanent-protection-scan.md#되살릴-수-없는-블록), [Keep Alive 만료](keep-alive.md#오류-항목), 펌웨어 적재 실패, 진단에서 찾은 고장처럼 각 문서가 정한 때에 만든다. 로그 01h를 가리키는 비동기 이벤트는 모두 이벤트보다 먼저 항목을 만든다. `[결정]`
- 항목을 만든 뒤 CQE를 올리고, 그 CQE의 More(M)를 1로 한다. 항목이 없으면 0이다. [4.6.1]
- 항목을 만들 때마다 SMART / Health Information의 Number of Error Information Log Entries도 1 늘린다.

## 항목의 형식

[Figure 197]

| 바이트 | 필드 | 값 | 특정 명령의 오류가 아닐 때 |
|---|---|---|---|
| 07:00 | Error Count | [아래](#error-count) | 같음 |
| 09:08 | Submission Queue ID | 명령이 제출된 Submission Queue | FFFFh |
| 11:10 | Command ID | 명령의 CID | FFFFh |
| 13:12 | Status Field | 비트 15:1은 CQE의 Status Field와 같다. 비트 0(Phase Tag)은 `[결정]` 0 | 비트 15:1에 가장 알맞은 상태 |
| 15:14 | Parameter Error Location | 비트 7:0은 오류가 난 명령 바이트(0~63), 비트 10:8은 비트(0~7), 비트 15:11은 0. 여러 바이트나 비트에 걸치면 첫 바이트와 첫 비트 | FFFFh |
| 23:16 | LBA | 오류가 난 첫 LBA. 해당하지 않으면 0h `[결정]` | 같음 |
| 27:24 | Namespace | 관련된 NSID. 해당하지 않으면 0h `[결정]` | 같음 |
| 28 | Vendor Specific Information Available | 관련된 공급사 고유 로그의 번호(80h~FFh). 없으면 0h | 같음 |
| 29 | TRTYPE | 0h. [아래](#trtype) | 0h |
| 31:30 | 예약 | 0h | 0h |
| 39:32 | Command Specific Information | 명령의 문서가 정한 값. 없으면 0h. 예: [생성에 필요한 용량](namespace-management.md#생성), [잘못된 항목의 오프셋](namespace-attachment.md#검사와-상태) | 0h |
| 41:40 | Transport Type Specific Information | 0h | 0h |
| 63:42 | 예약 | 0h | 0h |

- `[결정]` 특정 명령의 오류이지만 명령의 필드가 원인이 아니면(예: 매체 오류) Parameter Error Location은 FFFFh로 한다. 0h로 두면 명령의 바이트 0을 가리키게 된다.

### Error Count

- 항목마다 1씩 늘어나는 고유 번호이다. 1h에서 시작하고, 전원을 껐다 켜거나 리셋해도 이어서 센다. [5.14.1.1]
- 값이 FFFFFFFFh이면 다음 값은 1h이다. [5.14.1.1] 필드는 8바이트이지만 32비트 범위에서 돌아간다. 1_00000000h로 올라가지 않는다. 0h도 건너뛴다.
- 컨트롤러마다 따로 센다. `[결정]`

### TRTYPE

- 전송(transport)과 관련 없는 오류이면 0h로, 관련 있으면 전송의 종류(1h RDMA, 2h Fibre Channel, 3h TCP, FEh Intra-host)로 한다. [5.14.1.1]
- 우리 제품은 PCI Express만 쓰고 이 필드에는 PCI Express를 나타내는 값이 없으므로 언제나 0h이다. 0h는 "종류를 알리지 않음"도 뜻한다. `[결정]`

## 지우기

- 전원 주기와 이 컨트롤러의 모든 Controller Level Reset에서 항목을 모두 지운다. 규격의 권장이며 예외 없이 따른다. [5.14.1.1] 지우기 전에 [D5h로 옮긴다](error-history-log.md#옮기는-때). `[제품]`
- 다른 컨트롤러의 리셋으로는 지우지 않는다. `[결정]`
- `[결정]` 리셋이 시작된 뒤에 생긴 오류(예: 새 펌웨어의 적재 실패)는 지운 다음에 넣는다. 호스트가 다시 활성화한 뒤 읽을 수 있어야 한다.
- 로그를 읽어도 항목을 지우지 않는다. Error Count와 Number of Error Information Log Entries는 어떤 경우에도 되돌리지 않는다.
- 리셋 없이 펌웨어를 활성화할 때는 지우지 않는다. `[결정]`

## Sanitize 중

sanitize가 진행 중이거나 실패 상태이면 모든 항목의 LBA를 0h로 반환한다. [8.15.1, Figure 486]

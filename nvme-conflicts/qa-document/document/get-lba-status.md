# Get LBA Status 명령 (86h)

Admin 명령이다. [5.27, 8.22] 앞으로 읽으면 복구하지 못할 수 있는 블록(의심 블록)의 정확한 범위를 돌려준다. Tracked LBA와 Untracked LBA의 뜻, 추적 목록에 넣고 빼는 규칙은 [lba-status-log.md](lba-status-log.md#의심-블록의-추적)에 있다. 지원하는 컨트롤러는 [여기](lba-status-log.md#지원-보고)에 있다.

이 문서에서 "스캔"은 ATYPE=10h인 명령이 내부 자료를 훑는 일이다.

## 필드

| 위치 | 필드 | 뜻 |
|---|---|---|
| CDW10, CDW11 | SLBA | 시작 LBA의 하위, 상위 32비트 |
| CDW12 | MNDW | 반환할 최대 dword 수. 0's based |
| CDW13 비트 31:24 | ATYPE | [아래](#atype마다의-동작). 10h와 11h만 유효하고 나머지는 예약 값이다 |
| CDW13 비트 15:00 | RL | SLBA부터 살펴볼 블록 수(0's based가 아니다). **0h이면 SLBA부터 네임스페이스의 끝(NSZE − 1)까지**이다 |

ATYPE의 동작은 SLBA와 RL이 정한 범위에만 한다.

## 검사 순서

`[결정]` 위에서부터 검사하고 처음 해당하는 상태로 중단한다.

| 순서 | 검사 | 상태 |
|---|---|---|
| 1 | opcode, CID 겹침, [sanitize 제한](sanitize-operation.md#진행-중과-실패-상태의-명령-제한) | 각 문서 |
| 2 | [NSID](command-common.md#nsid-검사) | 각 문서. FFFFFFFFh는 Invalid Field in Command |
| 3 | [예약된 비트](reserved-fields.md#검사하는-비트)가 0이 아님 | Invalid Field in Command `[제품]` |
| 4 | ATYPE이 예약 값 | Invalid Field in Command |
| 5 | [전원 차단 뒤의 복구 중](power-loss-recovery.md#복구-중의-admin-명령) | Namespace Not Ready, DNR=0 |
| 6 | [FPI](format-progress.md#진행률-fpi-바이트-32)가 0h가 아님 | Format In Progress, DNR=0. [포맷이 끊긴 상태](format-progress.md#끝까지-가지-못한-포맷)이면 Namespace Not Ready, DNR=1 |
| 7 | [쓰기 보호](write-protection-commands.md#중단하는-명령)된 네임스페이스 | Namespace is Write Protected [8.19.1.1] |
| 8 | 요청 길이가 [MDTS](data-pointer-check.md#전송과의-순서)를 넘음 | Invalid Field in Command |
| 9 | [데이터 포인터](data-pointer-check.md) | 그 문서 |
| 10 | SLBA가 NSZE 이상이거나, RL이 0h가 아니고 SLBA + RL이 NSZE보다 큼 | LBA Out of Range |
| 11 | ATYPE=10h이고 [같은 네임스페이스에서 스캔 중](#스캔이-겹칠-때) | Command Sequence Error, DNR=0 `[제품]` |

다른 호스트의 [예약](reservation.md#예약의-종류와-접근-제한) 때문에 중단하지 않는다.

## ATYPE마다의 동작

[5.27]

| | 10h | 11h |
|---|---|---|
| 스캔 | 한다 | **하지 않는다** |
| 반환 | 범위 안의 Untracked LBA와 Tracked LBA | 범위 안의 Tracked LBA |
| 걸리는 시간 | [오래 걸리는 작업](admin-commands.md#조회-명령을-바로-처리하기)으로 다룬다. 다른 명령을 막지 않는다 `[결정]` | 조회 명령처럼 20 ms 안에 완료한다 `[결정]` |

두 값에 모두 적용한다.

- 지정한 네임스페이스의 블록만 반환한다.
- **이 명령을 처리하기 전에 성공으로 다시 쓴 블록**이 범위 안에 있으면 추적 목록 등 내부 자료에서 빼고 반환하지 않는다. 뺀 뒤, 이 명령을 처리하기 전에 새로 의심 블록이 된 것만 예외이다. 캐시에 있는 쓰기도 성공으로 완료했으면 다시 쓴 것이다. `[결정]`
- Write Uncorrectable로 표시된 블록도 다른 의심 블록과 함께 반환한다.
- `[결정]` 처리하는 동안 다시 쓰인 블록은 반환해도 되고 안 해도 된다.

ATYPE=10h에서는 **[추적 목록이 차서 넣지 못한 블록](lba-status-log.md#추적-목록이-찼을-때)도 빠뜨리지 않고 반환한다.** 목록에 자리가 없다는 이유로 반환 데이터를 줄이지 않는다.

## 스캔이 겹칠 때

`[제품]` 같은 매체를 두 번 훑는 스캔이 겹치면 일반 I/O의 지연이 늘어난다.

- `[제품]` 스캔이 돌고 있는 네임스페이스에 ATYPE=10h인 명령이 또 오면, **나중 것을 Command Sequence Error**(SCT 0h, SC 0Ch)로 바로 중단한다. 기다리게 하지 않는다. 앞의 스캔은 그대로 계속한다.
- `[제품]` SLBA와 RL이 달라 범위가 겹치지 않아도 중단한다.
- `[결정]` 어느 컨트롤러로 왔든 같다. 매체가 하나이기 때문이다. 동시에 오면 하나만 받는다.
- `[결정]` DNR은 0이다. 앞의 스캔이 끝난 뒤 다시 보내면 성공할 수 있다.
- `[결정]` "돌고 있다"는 [검사](#검사-순서)를 통과한 때부터 스캔을 마치거나 그만둔 때까지이다. 시작을 기다리는 스캔도 넣는다. 스캔의 CQE를 본 호스트가 그 뒤에 보낸 요청은 이 이유로 중단하지 않는다.
- 다른 네임스페이스의 스캔과 ATYPE=11h는 막지 않는다. `[결정]` 스캔 중의 11h는 그때의 추적 목록을 반환하며, 스캔이 찾는 중인 블록은 넣지 않는다.

| NSID 1에서 스캔 중에 온 명령 | 결과 |
|---|---|
| NSID 1, 10h. 범위가 겹치든 아니든, 어느 컨트롤러로 왔든 | Command Sequence Error |
| NSID 1, 10h, SLBA가 NSZE 이상 | LBA Out of Range |
| NSID 1, 11h | 정상 처리 |
| NSID 2, 10h | 정상 처리 |

## 스캔으로 찾은 블록을 목록에 넣기

- `[제품]` 스캔으로 찾은 Untracked LBA를 추적 목록에 넣는다. 자리가 없으면 [새로 찾은 쪽을 버린다](lba-status-log.md#추적-목록이-찼을-때).
- **명령이 완료된 뒤에 넣는다.** [5.27] `[결정]` CQE를 본 호스트가 그 뒤에 보낸 ATYPE=11h에는 넣은 결과가 보여야 한다.
- `[결정]` 반환 데이터에 실은 블록만 넣는다. LBA가 작은 것부터 넣는다.
- 넣은 블록은 [합계의 문턱값](lba-status-log.md#tracked-lba-합계의-문턱값)에도 들어간다. `[결정]`
- `[결정]` 스캔을 시작한 뒤 다시 쓰이거나 할당 해제된 블록은 넣지 않는다.
- `[결정]` 성공으로 완료하지 못한 스캔은 찾은 것을 넣지 않는다.

## 스캔 중에 생기는 일

`[결정]` 스캔을 그만두고 다음과 같이 끝낸다.

| 일 | 처리 |
|---|---|
| [Abort](abort.md#이미-처리-중인-명령) | Command Abort Requested로 중단 |
| sanitize 시작 | Sanitize In Progress로 중단 |
| 그 네임스페이스의 [Format NVM](format-nvm.md#처리-순서)이 새 I/O를 막기 시작함 | Format In Progress로 중단, DNR=0 |
| 그 네임스페이스의 삭제 확정, 명령을 받은 컨트롤러에서의 분리 | Invalid Field in Command로 중단 |
| 명령을 받은 컨트롤러의 Controller Level Reset, [셧다운에서 명령 버리기](shutdown.md#남은-명령-버리기) | 명령이 없어진다. 다른 컨트롤러는 바로 새 스캔을 할 수 있다 |

## 반환 데이터

LBA Status Descriptor List [Figure 348]

| 바이트 | 필드 | 값 |
|---|---|---|
| 03:00 | NLSD | descriptor의 수. 0h도 유효하다 |
| 04 | CMPC | 아래 표 |
| 07:05 | 예약 | 0h |
| 08부터 16바이트씩 | LBA Status Descriptor Entry | 아래 |

| CMPC | 쓰는 때 |
|---|---|
| 0h | 쓰지 않는다 `[결정]` |
| 1h | MNDW만큼 채워서 끝났고 범위에 반환할 것이 더 있다 |
| **2h** | 범위를 다 살폈고 더 반환할 것이 없다. **MNDW를 꼭 맞게 채웠어도 남은 것이 없으면 2h이다** |

LBA Status Descriptor Entry [Figure 349]

| 바이트 | 필드 | 값 |
|---|---|---|
| 07:00 | DSLBA | 이 descriptor의 첫 LBA |
| 11:08 | NLB | 이어진 블록 수. 0's based. 될 수 있는 대로 큰 값을 넣는다(권장). 그대로 따른다 `[결정]` |
| 12 | 예약 | 0h |
| 13 | Status | 비트 0: 읽으면 Unrecovered Read Error가 날 수 있음. 비트 1: Write Uncorrectable로 쓴 블록임. 비트 7:2는 0h |
| 15:14 | 예약 | 0h |

- 첫 DSLBA는 SLBA보다 크거나 같은 LBA 가운데 반환할 조건에 맞는 가장 작은 것이다.
- 다음 DSLBA는 앞 descriptor의 DSLBA + NLB(저장된 0's based 값)보다 **큰** LBA 가운데 ATYPE의 조건에 맞는 가장 작은 것이다. 즉 앞 descriptor의 마지막 블록 바로 다음 LBA도 될 수 있다. descriptor는 오름차순이고 겹치지 않는다.
- Write Uncorrectable로 쓴 블록의 descriptor는 비트 1을 1로 한다. 규격의 권장(should)이며 그대로 따른다. `[결정]` 비트 0도 1로 하고, 다른 블록과 한 descriptor에 섞지 않는다. 그 밖의 의심 블록은 비트 0만 1이다.
- `[결정]` 의심 블록이 요청 범위 밖까지 이어져 있으면 범위 안의 부분만 보고한다.
- `[결정]` 의심 블록이 아닌 블록을 descriptor에 끼워 넣지 않는다. 범위를 합쳐 넓게 보고하지 않는다.
- `[결정]` 목록 안에서 [찾은 경로](lba-status-log.md#추적-목록이-찼을-때)가 달라 나뉘어 있어도 LBA가 이어지고 Status가 같으면 하나로 합쳐 보고한다.
- `[결정]` MNDW 안에 온전히 들어가는 descriptor만 넣는다. 하나도 못 넣었는데 남은 것이 있으면 NLSD=0h, CMPC=1h이다. 10h는 버퍼가 차고 남은 것이 있음을 확인하면 스캔을 멈춰도 된다. MNDW가 0h(4바이트)이면 앞의 4바이트만 보낸다.

| 의심 블록 (SLBA=100, RL=100) | 반환할 descriptor (DSLBA, NLB, Status) |
|---|---|
| 90~104, 150 | (100, 4, 01h), (150, 0, 01h). CMPC=2h |
| 110~119는 Write Uncorrectable, 120~124는 읽기 실패 | (110, 9, 03h), (120, 4, 01h). CMPC=2h |
| 없음 | NLSD=0h, CMPC=2h |
| 110, 120, 130이고 MNDW는 9(40바이트) | (110, 0, 01h), (120, 0, 01h). CMPC=1h |

## 호스트가 지키는 전제

CMPC가 1h이면 마지막 descriptor의 다음 LBA를 SLBA로 하여 다시 보내야 나머지를 받을 수 있다.

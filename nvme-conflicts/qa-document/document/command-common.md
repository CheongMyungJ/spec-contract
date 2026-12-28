# I/O 명령 공통 규칙

명령 항목의 필드와 형식은 [command-format.md](command-format.md), 데이터 포인터는 [prp.md](prp.md)와 [sgl.md](sgl.md), CQE의 형식은 [completion-entry.md](completion-entry.md)에 있다. 쓰기를 언제 성공으로 완료할 수 있는지는 [write-cache.md](write-cache.md#쓰기-완료-규칙)에 있다.

## 검사 순서

I/O 명령을 위에서부터 검사하고 처음 해당하는 상태로 중단한다. 해당하는 명령에만 적용한다.

| 순서 | 검사 | 문서 |
|---|---|---|
| 1 | sanitize 제한 | [아래](#sanitize) |
| 2 | CID가 겹침 | [command-id-conflict.md](command-id-conflict.md) |
| 3 | opcode, 결합 명령의 형식 | [compare-and-write.md](compare-and-write.md#형식-검사) |
| 4 | NSID | [아래](#nsid-검사) |
| 5 | ANA Change나 ANA Persistent Loss인 그룹의 네임스페이스. 아래의 5보다 먼저 검사한다 `[결정]` | [ana-commands.md](ana-commands.md#io-명령) |
| 5 | 전원 차단 뒤의 위치 정보 복구 중 | [아래](#네임스페이스가-준비되지-않았을-때) |
| 5 | 슬롯 전력 한도가 너무 낮음. 위의 복구보다 나중에 검사한다 `[결정]` | [power-limits.md](power-limits.md#한도가-너무-낮을-때) |
| 5 | 포맷 중이거나 [포맷 시작을 기다리거나](format-nvm.md#시작-전에-io-기다리기) 포맷이 끊긴 네임스페이스. 위의 셋보다 나중에 검사한다 `[결정]` | [format-progress.md](format-progress.md#진행률-fpi-바이트-32) |
| 5 | 다른 호스트의 예약과 충돌. 위의 넷보다 나중에 검사한다 `[결정]` | [reservation.md](reservation.md#예약의-종류와-접근-제한) |
| 6 | 결합 명령의 크기와 경계 | [compare-and-write.md](compare-and-write.md#실행과-결과) |
| 7 | 쓰기 보호, 그다음 매체 문제로 막은 쓰기 | [write-protection-commands.md](write-protection-commands.md), [media-write-block.md](media-write-block.md#막힌-동안의-명령) |
| 8 | 전송 길이가 MDTS를 넘음 | [data-pointer-check.md](data-pointer-check.md#전송과의-순서) |
| 9 | 데이터 포인터 | [data-pointer-check.md](data-pointer-check.md) |
| 10 | LBA 범위 | LBA Out of Range [4.6.1.2.1] |
| 11 | 나머지(용량, 보호 정보, 필드의 예약 값 등) | 명령별 문서, [reserved-fields.md](reserved-fields.md#예약-값) |

- `[제품]` 4, 9, 10의 순서는 제품 규칙이다. `[결정]` 나머지의 자리는 요구사항을 쓰면서 정했다.
- `[제품]` I/O 명령의 예약된 비트는 검사하지 않는다. 뜻이 있는 필드에 담긴 예약 값은 검사한다. [reserved-fields.md](reserved-fields.md) 참고.
- 5~8에 걸린 명령은 전송도 실행도 하지 않으므로 데이터 포인터를 검사하지 않고 중단한다. `[결정]`
- Dataset Management의 범위 목록처럼 LBA가 전송한 데이터 안에 있으면, 데이터를 가져온 뒤 10을 검사한다. `[결정]`

## NSID 검사

NSID를 쓰는 명령에 적용한다. Identify는 CNS마다 다르며 [identify.md](identify.md#nsid-검사)를 따른다. 쓰지 않는 명령은 [command-format.md](command-format.md#nsid를-쓰지-않는-명령)를 따른다.

| 명령에 지정된 NSID | 처리 |
|---|---|
| active | 정상 처리 |
| inactive (컨트롤러에 연결되지 않았거나 할당되지 않은 NSID) | Invalid Field in Command로 중단. 명령별로 달리 정한 경우는 제외 [4.2, 6.1.5] |
| invalid (0h, 또는 Identify Controller의 NN보다 큰 값. FFFFFFFFh 제외) | Invalid Namespace or Format으로 중단 [4.2, 6.1.5] |
| FFFFFFFFh, 이 값을 지원하지 않는 명령 | Invalid Field in Command로 중단 권장 [4.2] |
| FFFFFFFFh, Flush | [flush.md](flush.md)를 따름 |

- 컨트롤러는 어느 I/O Submission Queue로 들어온 명령이든 모든 active 네임스페이스에 접근할 수 있게 한다. 큐와 네임스페이스나 [NVM Set](nvm-sets.md)을 묶어 제한하지 않는다. [6.1.6]

## 네임스페이스가 준비되지 않았을 때

- `[제품]` 갑자기 전원이 끊긴 뒤의 위치 정보 복구가 끝나지 않은 채 RDY가 1이 되었으면, 복구가 끝날 때까지 모든 I/O 명령을 Namespace Not Ready로 완료한다. 자세한 조건과 DNR, CRD 값은 [power-loss-recovery.md](power-loss-recovery.md#복구-중의-io-명령)에 있다.
- `[결정]` 다른 검사와의 순서는 [검사 순서](#검사-순서)를 따른다.

## 데이터 전송

- 명령에 어떤 옵션이 지정되어도, 데이터를 명시된 대로 전송하거나 전혀 전송하지 않는다. [6] 처리하다가 읽기 오류가 난 Read는 예외이다. [10.2] 보호 정보 오류이면 [오류 블록 앞까지만 보내고](read-verify.md#보호-정보-오류와-전송), Unrecovered Read Error이면 [읽은 블록을 모두 보내고 읽지 못한 블록을 BDh로 채운다](read-verify.md#매체-오류와-전송). `[제품]`
- 모든 명령(제조사 고유 명령 포함)은 opcode 비트 1:0으로 전송 방향을 나타낸다. [5, 6]

| 비트 1:0 | 방향 |
|---|---|
| 00b | 전송 없음 |
| 01b | 호스트 → 컨트롤러 |
| 10b | 컨트롤러 → 호스트 |
| 11b | 양방향 |

- 데이터 포인터가 CMB를 가리키면 [cmb-use.md](cmb-use.md), PMR을 가리키면 [pmr-registers.md](pmr-registers.md#명령에서-pmr-쓰기)의 조건을 지킨다. 처리 중에 주소가 바뀌거나 메모리 오류가 났을 때도 이 문서들을 따른다.

## 처리 순서

- 어느 Submission Queue의 명령을 먼저 시작할지는 [중재](arbitration.md)로 정한다. [4.13]
- 결합(fused) 명령이 아니면 각 명령을 독립적으로 처리한다. 같은 LBA를 다루는 Read와 Write라도 컨트롤러가 순서를 맞출 의무는 없다. [6.3]
- 다음은 예외이며 순서나 결과를 지켜야 한다.
  - 원자성 보장과 쓰기 후 읽기: [atomicity.md](atomicity.md)
  - 결합 명령: [compare-and-write.md](compare-and-write.md)
  - 할당 해제와 겹친 Write: [dataset-management.md](dataset-management.md)
  - Preempt and Abort와 빼앗긴 호스트의 명령: [reservation-commands.md](reservation-commands.md#preempt-and-abort)
  - 등록 해제나 새 예약과 먼저 보낸 쓰기: [reservation-write-wait.md](reservation-write-wait.md)
  - Streams를 끄는 Directive Send와 스트림 쓰기: [stream-lifecycle.md](stream-lifecycle.md#streams를-끌-때)
  - 쓰기 보호로 바꾸는 Set Features와 쓰기: [write-protection-state.md](write-protection-state.md#보호로-전환하는-절차)

## 완료 통지

- 다음 명령이 완료되면 성공과 실패에 관계없이, 상태를 담은 completion queue entry(CQE)를 그 명령의 Submission Queue에 연결된 I/O Completion Queue에 올린다. [6.6.1~6.17.1]
  - Flush, Read, Verify, Compare, Dataset Management
  - Write, Write Uncorrectable, Write Zeroes
  - Reservation Acquire, Reservation Register, Reservation Release, Reservation Report
- 결합 명령은 두 명령 각각에 CQE를 올린다. [4.12]

셧다운 알림을 받은 뒤의 명령 처리와 중단은 [shutdown.md](shutdown.md#남은-명령-처리하기-정상-셧다운)를, I/O 큐를 지울 때의 명령 중단은 [queue-reset.md](queue-reset.md#남은-명령의-처리)를 따른다.

## Limited Retry (LR)

Compare, Read, Verify, Write, Write Zeroes에 적용한다. [6]

| LR | 동작 |
|---|---|
| 1 | 제한된 재시도만 하는 것을 권장. 시간 한도는 Error Recovery 기능(FID 05h)의 TLER |
| 0 | 쓸 수 있는 오류 복구 수단을 모두 쓴 뒤에 실패로 끝내는 것을 권장 |

- TLER은 100 ms 단위이고 네임스페이스별로 적용된다. 시간은 명령이 오류 복구를 처음 시작한 때부터 **명령 하나에 한 번만** 잰다. `[제품]` 값과 재는 방법은 [error-recovery.md](error-recovery.md#tler-재기)에 있다. [5.21.1.5]
- 시간 한도 때문에 중단한 명령은 CQE의 DNR 비트를 0으로 두는 것을 권장한다. [4.6.1] Read의 매체 오류와의 관계는 [read-verify.md](read-verify.md#매체-오류와-dnr)에 있다.
- LR=1인 Read가 한도에 걸리거나 [Read Recovery Level 15](predictable-latency.md#read-recovery-level-fid-12h)에서 Read가 매체 오류로 실패한 뒤에는 [백그라운드 복구](read-verify.md#백그라운드-복구)를 한다.

## 쓰기 보호된 네임스페이스

- 보호된 네임스페이스에 대한 명령은 [write-protection-commands.md](write-protection-commands.md)에 따라 처리하거나 중단한다.
- 보호로 바뀌는 동안의 쓰기는 [write-protection-state.md](write-protection-state.md#보호로-전환하는-절차)를 따른다.

## Sanitize

| 상태 | Flush | 그 밖의 I/O 명령 |
|---|---|---|
| sanitize 진행 중 | [flush.md](flush.md)를 따름 | Sanitize In Progress로 중단 [8.15.1] |
| sanitize가 실패했고 아직 회복되지 않음 | Sanitize Failed로 중단 [8.15.1] | Sanitize Failed로 중단 [8.15.1] |

- sanitize가 시작될 때 이미 처리 중이던 명령에도 적용한다. [5.24]
- 시작 전에 처리 중인 I/O를 기다리는 동안(최대 750 ms)은 아직 진행 중이 아니며, 새 I/O 명령을 가져오지 않는다. [sanitize-command.md](sanitize-command.md#시작-전에-io-기다리기)를 따른다.
- Admin 명령의 제한은 [sanitize-operation.md](sanitize-operation.md#진행-중과-실패-상태의-명령-제한)에 있다.

## 호스트가 지키는 전제

컨트롤러가 구현할 기능이 아니라, 규격이 호스트에 맡긴 책임이다.

- 호스트는 CSTS.RDY가 준비 상태를 나타내고 필요한 I/O Submission Queue와 I/O Completion Queue를 만든 뒤에만 명령을 제출한다. [6] RDY의 동작은 [controller-enable-reset.md](controller-enable-reset.md)에 있다.
- 명령 사이에 순서가 필요하면 호스트 소프트웨어나 응용 프로그램이 순서를 지킨다. 서로 다른 컨트롤러로 보낸 명령도 같다. [1.4.1, 6.3]
- 임의로 순서를 바꾸면 안 되는 명령은 Submission Queue에 함께 제출하지 않는 것이 권장된다. [7.1]

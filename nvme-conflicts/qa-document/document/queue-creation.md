# I/O 큐 만들기

Create I/O Completion Queue와 Create I/O Submission Queue의 필드, 검사, 거절 조건을 다룬다. [5.3, 5.4] 이 문서에서 CQ는 Completion Queue, SQ는 Submission Queue이다.

- 큐를 지우고 다시 만드는 것: [queue-reset.md](queue-reset.md)
- 만들 수 있는 큐의 수: [initialization.md](initialization.md#io-큐-수-정하기-fid-07h)
- 만든 SQ가 처리되기 시작하는 때: [Round Robin](arbitration.md#새로-만든-submission-queue), [WRR](arbitration.md#wrr에서-새로-만든-큐)

Admin Queue는 이 명령이 아니라 [레지스터](queues-and-doorbells.md#admin-queue)로 만든다. [5.3, 5.4] 관리 전용 컨트롤러는 두 명령을 [Invalid Command Opcode로 중단한다](controller-types.md).

## 필드

| 필드 | 위치 | Create I/O Completion Queue [5.3] | Create I/O Submission Queue [5.4] |
|---|---|---|---|
| PRP1 | DPTR | 큐의 시작 주소(PC=1) | 같음 |
| QSIZE | CDW10 비트 31:16 | 항목 수. 0's based | 같음 |
| QID | CDW10 비트 15:00 | 만들 CQ의 식별자. CQyHDBL의 y | 만들 SQ의 식별자. SQyTDBL의 y |
| IV | CDW11 비트 31:16 | interrupt vector | |
| CQID | CDW11 비트 31:16 | | CQE를 올릴 I/O CQ의 식별자 |
| QPRIO | CDW11 비트 2:1 | | [우선순위 등급](arbitration.md#등급). CC.AMS=001b일 때만 쓰고, 000b이면 무시한다 |
| IEN | CDW11 비트 1 | 1이면 이 CQ의 인터럽트를 켠다. 0이면 끈다 | |
| PC | CDW11 비트 0 | 1이면 큐가 물리적으로 연속이다 | 같음 |
| NVMSETID | CDW12 비트 15:00 | | 검사하지 않고 무시한다. SQ Associations를 지원하지 않는다. [nvm-sets.md](nvm-sets.md#nvm-set-identifier를-받는-명령) |

- 나머지 비트는 예약이며 [검사한다](reserved-fields.md#검사하는-비트).
- 나중에 [SQ Associations](sq-associations.md#지원하게-되면)를 지원하면, 0h가 아니면서 NVM Set List에 없는 NVMSETID를 Invalid Field in Command로 중단해야 한다. [5.4]

## 검사 순서

모든 Admin 명령의 [공통 검사](reserved-fields.md#admin-명령의-예약된-비트)(opcode, CID, sanitize 제한, NSID, 예약된 비트)를 먼저 한다. 그다음 위에서 아래로 검사하고, 처음 걸린 상태로 중단한다. `[결정]` 규격이 권장(should)으로 정한 상태도 그대로 따른다. `[결정]`

| 순서 | 조건 | CQ | SQ | 상태 |
|---|---|---|---|---|
| 1 | [셧다운 처리 중](#셧다운-처리-중에-온-명령) `[제품]` | O | O | Command Sequence Error |
| 2 | QID가 0h이거나, 범위 밖이거나, 이미 쓰이고 있음 | O | O | Invalid Queue Identifier [5.3, 5.4] |
| 3 | CQID가 0h이거나 범위 밖 | | O | Invalid Queue Identifier [5.4] |
| 4 | CQID가 범위 안이지만 만들지 않은 CQ | | O | Completion Queue Invalid [5.4] |
| 5 | QSIZE가 0h이거나 CAP.MQES(03FFh)보다 큼 | O | O | Invalid Queue Size [5.3, 5.4] |
| 6 | CC.IOCQES(CQ)나 CC.IOSQES(SQ)가 0h이거나 [지원 범위 밖](queues-and-doorbells.md#io-큐의-항목-크기) | O | O | Invalid Queue Size [3.1.5] |
| 7 | [IV가 범위 밖](#interrupt-vector) | O | | Invalid Interrupt Vector [5.3] |
| 8 | [CMB 조건](cmb-use.md#조건을-어겼을-때) 위반 | O | O | Invalid Use of Controller Memory Buffer |
| 9 | 큐의 일부라도 [PMR](pmr-registers.md#명령에서-pmr-쓰기) 안에 있음 | O | O | Invalid Field in Command |
| 10 | PC=0. CAP.CQR=1이기 때문이다 | O | O | Invalid Field in Command [5.3, 5.4] |
| 11 | PRP1의 메모리 페이지 오프셋이 0h가 아님 | O | O | PRP Offset Invalid [5.3, 5.4] |
| 12 | [이미 있는 큐의 메모리와 겹침](#다른-큐의-메모리와-겹칠-때) `[제품]` | O | O | Invalid Field in Command |

- 중단하면 큐를 만들지 않고, 이미 있는 큐에 영향을 주지 않는다.
- QID와 CQID의 범위: CQ는 1h~(NCQA + 1), SQ는 1h~(NSQA + 1)이다. NCQA와 NSQA는 [할당한 큐 수](initialization.md#io-큐-수-정하기-fid-07h)이며 0's based이므로 1을 더한다.
- CQ와 SQ의 식별자는 따로 센다. CQ 1이 있어도 SQ 1을 만들 수 있다.
- QSIZE도 0's based이다. 1h(2개)~3FFh(1,024개)가 유효하다. 0h는 1개라는 뜻이 되므로 유효하지 않다. [4.1.3]
- 10의 PC=0은 우리 제품에서 항상 거절되므로 큐를 나타내는 PRP List는 읽지 않는다. CAP.CQR=0인 모델이 생기면 PRP List의 모든 항목도 오프셋이 0h인지 검사해 PRP Offset Invalid로 중단해야 한다. [5.3, 5.4] 단, 8에서 큐가 CMB에 있는지 알아보려고 [PRP List를 읽는 것](cmb-use.md#조건을-어겼을-때)은 예외이다.

## Interrupt vector

IV는 지금 쓰는 [인터럽트 방식](pci-interrupt-capabilities.md#방식의-선택)에서 쓸 수 있는 vector여야 한다. 아니면 Invalid Interrupt Vector로 중단한다. [5.3]

| 방식 | 유효한 IV |
|---|---|
| MSI-X | 0~MSIXCAP.MXC.TS. TS는 표의 항목 수 − 1이다 |
| MSI, 메시지 여러 개 | 0~(2^MME − 1). MME는 MSICAP.MC.MME이다 |
| MSI, 메시지 하나(MME=000b) | 0h |
| 핀 | 0h |

- `[결정]` 규격은 핀과 단일 MSI에서 호스트가 0h로 두게 할 뿐, 어겼을 때의 처리는 정하지 않는다. 그대로 받으면 인터럽트가 갈 곳이 없으므로 중단한다.
- `[결정]` "메시지 수보다 큰 값"만 걸러 내면 메시지 수와 같은 값이 통과한다. vector는 0부터 세므로 그 값도 중단한다.
- `[결정]` 명령을 처리하는 시점의 방식으로 판단하고, IEN=0이어도 검사한다.

예: TS=40h(65개)인 MSI-X에서 IV=40h는 정상, IV=41h는 Invalid Interrupt Vector이다.

## 다른 큐의 메모리와 겹칠 때

`[제품]` 겹친 곳에 CQE를 쓰면 다른 큐가 그것을 명령으로 읽을 수 있다. 새 큐의 메모리가 이미 있는 다른 큐의 메모리와 **한 바이트라도** 겹치면 Invalid Field in Command로 중단하고 만들지 않는다.

- 큐의 메모리는 시작 주소부터 `항목 수 × 항목 크기`바이트이다. 페이지 단위로 올리지 않는다. 끝과 시작이 맞닿은 것은 겹친 것이 아니다. `[결정]`

| 큐 | 시작 주소 | 크기 |
|---|---|---|
| 새 I/O 큐 | PRP1 | (QSIZE + 1) × 지금의 CC.IOSQES나 CC.IOCQES로 정한 항목 크기 |
| 이미 있는 I/O 큐 | 만들 때의 PRP1 | 만들 때의 항목 수 × [만들 때 저장한 항목 크기](queues-and-doorbells.md#큐를-만든-뒤-크기-설정이-바뀔-때) |
| Admin SQ | ASQ | (AQA.ASQS + 1) × 64 |
| Admin CQ | ACQ | (AQA.ACQS + 1) × 16 |

- 종류를 가리지 않고 비교한다. SQ와 CQ, SQ와 SQ, CQ와 CQ가 모두 해당한다. `[결정]` `[제품]` Admin Queue와도 비교한다. 겹쳤을 때의 피해가 가장 크다.
- `[결정]` 같은 컨트롤러의 큐끼리만 비교한다. 컨트롤러마다 다른 가상 머신이 쓰면, 주소 값이 같아도 실제로는 다른 메모리일 수 있다.
- `[제품]` 큐가 아닌 호스트 메모리(데이터 버퍼, [섀도 도어벨과 EventIdx 버퍼](doorbell-buffer-config.md))와 겹치는지는 검사하지 않는다.
- `[결정]` "이미 있는 큐"는 성공으로 만들었고 아직 삭제되지 않은 큐이다. [Doorbell 오류로 멈춘 SQ](invalid-doorbell.md#submission-queue-멈추기)와 [CMB 범위가 바뀌어 멈춘 SQ](cmb-use.md#큐가-이전-범위에-있을-때)도 지우기 전까지 넣는다. 삭제 중인 큐는 Delete 명령이 성공으로 끝날 때까지 넣는다.
- `[결정]` Create 명령 여러 개를 함께 처리하더라도 검사와 등록 사이에 다른 Create가 끼지 않게 한다. 서로 겹치는 두 큐가 모두 만들어지면 안 된다.

예 (페이지 4 KiB, SQ 1은 1000_0000h부터 항목 128개 × 64바이트 = 8 KiB)

| 새 큐 | 결과 |
|---|---|
| CQ 2, PRP1=1000_1000h | Invalid Field in Command. SQ 1의 뒤쪽 4 KiB와 겹친다 |
| CQ 2, PRP1=1000_2000h | 정상. 맞닿기만 한다 |
| CQ 2, PRP1=0FFF_F000h, 항목 512개 × 16바이트 = 8 KiB | Invalid Field in Command. 큐의 뒤쪽이 SQ 1과 겹친다 |
| SQ 1을 지우고 CQE를 받은 뒤 CQ 2, PRP1=1000_1000h | 정상 |

## 셧다운 처리 중에 온 명령

`[제품]` 새 큐 때문에 셧다운이 길어지면 안 된다. CSTS.SHST=01b인 동안 온 Create 명령은 거절하고 큐를 만들지 않는다. 큐 삭제는 [막지 않는다](queue-reset.md#셧다운-처리-중의-삭제).

- `[제품]` 상태는 Command Sequence Error(SCT 0h, SC 0Ch)이다. 셧다운 중에 온 [그 밖의 Admin 명령](shutdown.md#셧다운-처리-중의-admin-명령)과 상태가 다르다. `[결정]` DNR은 1로 둔다. Controller Reset을 하기 전에는 다시 보내도 실패한다.
- `[결정]` 셧다운 알림보다 먼저 가져왔더라도, 알림이 왔을 때 아직 성공으로 완료하지 않았으면 거절한다. 이미 등록한 큐는 없앤다.
- 셧다운 중에 Admin 명령을 받는 범위는 [shutdown.md](shutdown.md#셧다운-처리-중의-admin-명령)에 있다. SHST=10b가 된 뒤에는 Create 명령을 가져오지 않는다.

## 만든 뒤

`[결정]` 다음을 모두 마친 뒤 Create 명령을 성공으로 완료한다. 호스트는 CQE를 보자마자 큐를 쓸 수 있다.

1. 시작 주소, 항목 수, 그 시점의 항목 크기를 저장한다. CQ는 IV와 IEN, SQ는 CQID와 QPRIO도 저장한다. 큐를 지울 때까지 이 값을 쓴다.
2. Head, Tail, Phase Tag를 [처음 상태](queue-reset.md#다시-만들기)로 둔다.
3. 섀도 도어벨을 쓰고 있으면 [EventIdx 항목을 적는다](doorbell-buffer-config.md#켜는-때).

큐의 메모리 내용은 바꾸지 않는다. CQ의 Phase Tag를 0으로 초기화하는 것은 [호스트가 한다](completion-entry.md#호스트가-지키는-전제).

## 호스트가 지키는 전제

필수(shall)

- SQ가 쓸 CQ를 먼저 만든다. [4.1, 7.2.5.1]
- QID는 Number of Queues 기능으로 받은 수를 넘지 않게 하고, 큐 크기는 CAP.MQES를 넘지 않게 한다. [5.3, 5.4, 7.2.5.1]
- PRP1과 PRP List의 모든 항목은 오프셋을 0h로 한다. [5.3, 5.4]
- 핀이나 단일 MSI를 쓰면 IV를 0h로 하고, 그 밖에는 지원하는 메시지 수를 넘지 않게 한다. [5.3]
- PRP List로 큐를 나타냈으면 다음 때까지 같은 위치에 두고 내용을 바꾸지 않는다. 바꾸면 결과는 정해지지 않는다. 우리 제품은 CAP.CQR=1이라 이런 큐를 만들지 않는다.
  - CQ: Delete I/O Completion Queue가 **성공으로** 완료되거나 컨트롤러가 리셋될 때까지 [5.3]
  - SQ: Delete I/O Submission Queue가 완료되거나 컨트롤러가 리셋될 때까지 [5.4, 7.2.5.1]

권장(should)

- SQ에는 그 SQ와 연결된 NVM Set이 아닌 다른 NVM Set의 네임스페이스에 대한 명령을 제출하지 않는다. [5.4] 우리 제품의 SQ는 어느 NVM Set과도 연결되지 않으므로 컨트롤러는 [제한하지 않는다](nvm-sets.md#nvm-set-identifier를-받는-명령).

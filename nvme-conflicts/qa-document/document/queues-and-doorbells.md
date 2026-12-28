# 큐 설정과 Doorbell

I/O 큐 수를 정하는 방법은 [initialization.md](initialization.md#io-큐-수-정하기-fid-07h), I/O 큐를 만드는 명령은 [queue-creation.md](queue-creation.md), I/O 큐를 지우고 다시 만드는 것은 [queue-reset.md](queue-reset.md), Head와 Tail을 옮기고 Full을 판단하는 방법은 [queue-pointers.md](queue-pointers.md)에 있다.

## Admin Queue

- AQA(24h)로 크기를, ASQ(28h)와 ACQ(30h)로 시작 주소를 정한다. 큐 식별자는 0h이다. [3.1.8]

| 레지스터 | 비트 | 필드 | 규칙 |
|---|---|---|---|
| AQA | 27:16 | ACQS | Admin Completion Queue의 항목 수. 0's based. 2~4,096개 |
| AQA | 11:00 | ASQS | Admin Submission Queue의 항목 수. 0's based. 2~4,096개 |
| ASQ | 63:12 | ASQB | 시작 주소. CC.MPS로 정한 페이지 크기에 맞춰 정렬 |
| ACQ | 63:12 | ACQB | 위와 같음 |

- 나머지 비트는 예약이며 0h이다. [3.1.8~3.1.10]
- 두 큐는 물리적으로 연속된 메모리에 있다. 컨트롤러는 시작 주소부터 항목이 이어진다고 보고 접근한다. [3.1.8]
- 항목 크기는 Submission Queue 64바이트, Completion Queue 16바이트로 고정이다. CC.IOSQES와 CC.IOCQES의 영향을 받지 않는다.
- I/O 큐의 생성을 포함한 모든 Admin 명령은 Admin Submission Queue로 받고, 그 CQE는 모두 Admin Completion Queue에 올린다. Admin Completion Queue는 항상 interrupt vector 0을 쓴다. [3.1.9, 3.1.10]
- 세 레지스터는 EN=0일 때만 바꿀 수 있다. [3.1.5] `[결정]` EN=1일 때 온 쓰기는 무시한다. 처리 중인 Admin Queue의 위치나 크기가 바뀌면 안 된다.
- Controller Reset으로 되돌리지 않는다. [3.1.5]
- 큐를 CMB에 둘 수 있는 조건은 [cmb-use.md](cmb-use.md#사용-조건)에 있다. Admin Queue를 둘 수 없는 곳에 두고 활성화하면 [CFS로 알린다](controller-enable-reset.md#잘못된-설정으로-활성화할-때). `[제품]`

## I/O 큐의 항목 크기

CC.IOSQES와 CC.IOCQES는 항목 크기를 2의 거듭제곱(2^n 바이트)으로 나타낸다. [3.1.5]

- 지원 범위는 Identify Controller의 SQES(바이트 512)와 CQES(바이트 513)로 알린다. 비트 3:0이 최소, 7:4가 최대이다. 최솟값은 규격이 SQES 6(64바이트), CQES 4(16바이트)로 정했다. [5.15.2.2] `[결정]` 최댓값도 규격의 권장값인 6과 4로 하여 SQES=66h, CQES=44h로 보고한다.

Create 명령은 처리하는 시점의 CC 값을 검사한다. [3.1.5, 5.3.1, 5.4.1]

| 명령 | 검사하는 필드 | 0h(초기화하지 않음)이거나 지원 범위 밖일 때 |
|---|---|---|
| Create I/O Completion Queue | IOCQES | Invalid Queue Size로 중단 |
| Create I/O Submission Queue | IOSQES | Invalid Queue Size로 중단 |

- 초기화하지 않았을 때의 중단은 규격의 권장이며 우리 제품은 그대로 따른다. `[결정]` 지원 범위 밖의 값도 같은 상태로 중단한다.
- 큐의 항목 수(QSIZE)를 비롯한 나머지 검사와 순서는 [queue-creation.md](queue-creation.md#검사-순서)에 있다.

### 큐를 만든 뒤 크기 설정이 바뀔 때

`[제품]` 규격은 결과를 정하지 않지만 [3.1.5], 쓰고 있는 큐의 항목 간격이 바뀌면 컨트롤러가 엉뚱한 위치를 명령으로 읽는다.

- 큐를 만들 때 그 시점의 항목 크기를 큐마다 저장하고, 삭제될 때까지 그 크기만 쓴다. Submission Queue에서 명령을 가져올 때와 Completion Queue에 CQE를 올릴 때 모두 해당한다.
- 처리 중에 CC의 값을 다시 읽어 쓰지 않는다.
- CC에 쓴 새 값은 받아들인다. 읽으면 새 값이 나오고, 그 뒤에 만드는 큐에 적용한다. 새 값이 0h이거나 지원 범위 밖이어도 기존 큐는 계속 동작하고, 새 큐의 생성만 중단한다. `[결정]`
- 기존 큐를 삭제하고 같은 식별자로 다시 만들면 새 값을 쓴다.

예: IOSQES=6으로 SQ 1을 만든 뒤 호스트가 IOSQES를 0으로 바꿈 → SQ 1은 계속 64바이트 간격으로 읽는다. 이어서 SQ 2를 만들려 하면 Invalid Queue Size로 중단한다.

## Doorbell

| 레지스터 | 오프셋 [3.1.25, 3.1.26] | 쓰는 값 (비트 15:00) |
|---|---|---|
| SQyTDBL | 1000h + (2y × (4 << CAP.DSTRD)) | Submission Queue y의 새 Tail |
| CQyHDBL | 1000h + ((2y + 1) × (4 << CAP.DSTRD)) | Completion Queue y의 새 Head |

비트 31:16은 예약이며 0h이다.

호스트가 레지스터 대신 메모리의 버퍼로 알리는 방법은 [doorbell-buffer-config.md](doorbell-buffer-config.md)에 있다.

### 쓰기

- 쓴 값은 이전 Tail이나 Head를 덮어쓴다. 더하는 값이 아니다. [3.1.25, 3.1.26]
- 이전 값과의 차이가 새로 제출된 명령 수, 또는 다시 쓸 수 있게 된 Completion Queue 항목 수이다. 큐 끝에서 처음으로 돌아가는 경우를 [계산에 넣는다](queue-pointers.md#계산). [3.1.25, 3.1.26]
- Completion Queue에 빈 자리가 없을 때의 처리는 [completion-queue-full.md](completion-queue-full.md)에 있다.
- 만들지 않은 큐의 Doorbell이나 잘못된 값이 써졌을 때의 이벤트와 큐 멈추기는 [invalid-doorbell.md](invalid-doorbell.md)에 있다.

### 읽기

`[제품]` 큐가 멈췄을 때 명령을 보내지 않고도 컨트롤러가 어디까지 처리했는지 볼 수 있게 한다. 규격은 읽은 값을 제조사가 정하게 한다. [3.1.25, 3.1.26]

| 읽은 레지스터 | 비트 15:00 | 비트 31:16 |
|---|---|---|
| SQyTDBL | Submission Queue y의 현재 Head | 0h |
| CQyHDBL | Completion Queue y의 현재 Tail | 0h |

- 호스트가 마지막으로 쓴 값을 반환하지 않는다.
- SQ Head는 컨트롤러가 다음에 가져올 항목의 번호이다. 이 값보다 앞의 명령은 가져왔다는 뜻이며, 실행이나 완료를 뜻하지 않는다.
- CQ Tail은 컨트롤러가 다음 CQE를 올릴 항목의 번호이다. 이 값보다 앞의 항목에는 CQE를 이미 올렸다. `[결정]` Phase Tag는 넣지 않는다.
- 값은 읽는 시점의 것이다. 명령 처리가 멈췄거나 CSTS.CFS=1이어도 읽을 수 있어야 한다. `[결정]`
- 읽어도 큐의 상태, 명령 처리, 인터럽트에 영향을 주지 않는다.
- Admin Queue(y=0)에도 적용한다.
- `[결정]` 만들지 않았거나 삭제된 큐, 활성화되지 않은 컨트롤러의 큐는 0h를 반환한다. 리셋하면 값이 지워지므로 디버깅할 때는 리셋하기 전에 읽어야 한다.
- 규격 4.1절은 Completion Queue Tail이 컨트롤러 내부에서만 쓰이고 호스트에게 보이지 않는다고 설명한다. Doorbell을 읽은 값은 제조사가 정한다는 3.1.26절에 따라, 우리 제품은 디버깅용으로 이 값을 보여 준다. 정상 동작 중인 드라이버의 큐 처리 방법은 바뀌지 않는다.

예: 호스트가 SQ 1의 Tail로 20을 썼고 컨트롤러가 0~11번 명령을 가져왔다면, SQ1TDBL을 읽은 값은 20이 아니라 12이다.

## 호스트가 지키는 전제

- 정상 동작에서 Doorbell을 읽지 않는 것이 권장된다. [3.1.25, 3.1.26] 위의 읽기는 디버깅용이다.
- Submission Queue에 빈 자리가 있는지와 관계없이 Completion Queue의 CQE를 계속 처리하는 것이 권장된다. [3.1.26]
- 모든 Admin 명령을 Admin Submission Queue에 제출한다. [3.1.9]

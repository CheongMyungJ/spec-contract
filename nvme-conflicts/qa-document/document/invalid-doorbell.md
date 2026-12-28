# 잘못된 Doorbell 쓰기

만들지 않은 큐의 Doorbell이나 잘못된 값이 써졌을 때를 다룬다. [4.1, 5.2.1] 정상 쓰기는 [queues-and-doorbells.md](queues-and-doorbells.md#쓰기), 계산은 [queue-pointers.md](queue-pointers.md#계산)에 있다. [섀도 도어벨](doorbell-buffer-config.md#레지스터-쓰기와-잘못된-값)을 쓰는 큐는 레지스터에 써진 값이 아니라 섀도에서 읽은 값을 검사하고, "이전 값과 같음"은 오류로 보지 않는다. `[결정]`

## 잘못된 값

N은 큐의 자리 수이다. "이전 값"은 마지막으로 받아들인 값이며, 큐를 만든 직후에는 0이다. `[결정]`

| 조건 | SQ Tail | CQ Head |
|---|---|---|
| 큐 크기를 벗어남 | 값 ≥ N | 값 ≥ N |
| 이전 값과 같음 | 더한 명령이 0개 [5.2.1] | 꺼낸 CQE가 0개 [5.2.1] |
| 너무 많음 | 더한 명령 수 > 쓰기 전의 빈 자리 수 | 꺼낸 CQE 수 > 올렸지만 아직 꺼내지 않은 CQE 수 |

- `[결정]` SQ의 빈 자리 수는 [알린 Head](queue-pointers.md#자리를-다시-쓸-수-있는-때)로 센다. 가져갔더라도 SQHD로 알리지 않은 자리에 명령을 더하는 것은 Full인 큐에 더하는 것이다.
- `[결정]` 알린 Head와 올린 CQE 수는 CQE 쓰기를 내보낼 때 갱신한다. 새 CQE를 보자마자 Doorbell을 쓴 정상 호스트를 오류로 보면 안 된다.
- 이전과 같은 SQ Tail도 규격이 드는 잘못된 값이므로 예외 없이 아래와 같이 큐를 멈춘다. [4.1, 5.2.1]
- 비트 31:16은 예약이므로 [검사하지 않고 무시한다](reserved-fields.md#레지스터).
- 잘못된 값은 Tail이나 Head에 반영하지 않는다. `[결정]`

예 (N=8, 알린 Head=6, Tail=1, 빈 자리 4개)

| 쓴 SQ Tail | 판정 |
|---|---|
| 5 | 정상. 4개를 더해 Full이 된다 |
| 6 | 잘못됨. 5개를 더하는 값이다 |
| 1 | 잘못됨. 이전 값과 같다 |
| 8 | 잘못됨. 크기를 벗어난다 |

## 비동기 이벤트로 알리기

| 잘못된 쓰기 | Asynchronous Event Information |
|---|---|
| 만들지 않은 큐의 Doorbell | 00h (Write to Invalid Doorbell Register) |
| 위의 잘못된 값 | 01h (Invalid Doorbell Write Value) |

- 대기 중인 Asynchronous Event Request를 완료해 알린다. CQE Dword 0의 Asynchronous Event Type은 000b(Error status), Log Page Identifier는 01h(Error Information)이다. [4.1, 5.2.1]
- `[결정]` 이벤트보다 먼저 Error Information 로그에 항목을 하나 남긴다. 특정 명령의 오류가 아니므로 Submission Queue ID, Command ID, Parameter Error Location은 FFFFh이다. [5.14.1.1] Status Field는 Invalid Field in Command로 한다.
- 바로 알리지 못한 이벤트의 보관, 알리는 순서, 해소는 [async-event-reporting.md](async-event-reporting.md)를 따른다. 같은 이벤트가 또 생기면 어느 큐의 것이든 하나로 합치고 [횟수를 센다](async-event-merge-log.md). `[제품]`
- 이벤트를 보내지 못했어도 아래의 큐 멈추기는 바로 적용한다. `[결정]`
- `[결정]` Internal Error가 아니므로 [Internal Error의 횟수](internal-error.md#세는-범위)에 넣지 않는다.
- 만들지 않은 큐의 Doorbell 쓰기는 이벤트 말고는 영향이 없다. 나중에 그 식별자로 만든 큐에도 남지 않는다. `[결정]`

## Submission Queue 멈추기

`[제품]` 호스트의 포인터가 이미 틀어졌을 수 있다. 나중에 정상 범위의 값이 와도 믿고 가져오면 옛날 슬롯에 남은 것을 명령으로 실행할 위험이 있다.

잘못된 SQ Tail을 한 번이라도 받은 SQ는 다음과 같이 한다.

- 삭제될 때까지 새 명령을 가져오지 않는다. 규격도 더 가져오지 않게 한다. [4.1]
- 삭제될 때까지 중재에서 뺀다. 새 순회에 넣지 않고 차례를 주지 않는다. 예외는 이미 가져온 명령뿐이다(아래).
- 그 뒤에 온 Doorbell 값은 정상 범위여도 무시한다. Tail에 반영하지 않는다. `[결정]` 이벤트도 다시 보내지 않는다.
- 오류 전에 정상으로 제출되었더라도 아직 가져오지 않은 명령은 가져오지 않는다. CQE도 올리지 않는다.
- `[결정]` 오류가 났을 때 이미 보낸 SQ 항목 읽기 요청으로 도착하는 항목은 가져온 명령으로 본다. 앞서 정상으로 제출된 항목만 읽기 때문이다.
- 다른 SQ, 같은 CQ를 쓰는 다른 SQ, 다른 컨트롤러는 정상으로 처리한다.
- 저절로 풀지 않는다. Delete I/O Submission Queue나 Controller Level Reset으로만 풀린다. 같은 식별자로 다시 만든 큐는 [오류 상태를 이어받지 않는다](queue-reset.md#다시-만들기).

### 이미 가져온 명령

- `[제품]` 오류를 보고하기 전에 가져온 명령은 아직 시작하지 않은 것까지 모두 끝까지 처리해 완료하고 CQE를 올린다. 규격은 완료할 수 있게 한다(may). [4.1]
- `[결정]` 새 명령 가져오기는 잘못된 값을 받은 때 바로 멈춘다. 이벤트를 보낼 때까지 미루지 않는다. 대기 중인 Asynchronous Event Request가 없으면 보고가 한없이 늦어질 수 있기 때문이다.
- `[제품]` 그 전에 호스트가 큐를 지우면 삭제가 앞선다. 아직 시작하지 않은 명령은 [Command Aborted due to SQ Deletion으로 중단한다](queue-reset.md#남은-명령의-처리).
- 이 명령들을 다 시작할 때까지만 중재의 차례를 주고, 다 시작하면 뺀다. `[결정]`
- `[결정]` 결합 명령의 첫째만 가져왔으면 둘째가 제출되어 있어도 가져오지 않는다. 첫째는 실행하지 않고 Command Aborted due to Missing Fused Command로 중단한다. [sanitize](sanitize-command.md#시작-전에-io-기다리기), [쓰기 보호 전환](write-protection-state.md#먼저-가져온-쓰기), [CQ가 꽉 찼을 때](completion-queue-full.md#명령-가져오기-멈추기)의 예외로도 가져오지 않는다.

### 예

SQ 1(N=64)의 Tail이 20이고 컨트롤러가 0~11번을 가져왔다.

| 순서 | 결과 |
|---|---|
| 1. 호스트가 SQ1TDBL에 70을 씀 | 잘못된 값. 이벤트 01h를 보내고 SQ 1을 멈춘다 |
| 2. 0~11번 | 완료하고 CQE를 올린다 |
| 3. 12~19번 | 가져오지 않는다. CQE도 없다 |
| 4. 호스트가 SQ1TDBL에 25를 씀 | 무시한다 |
| 5. 호스트가 SQ 1을 지우고 다시 만듦 | 새 큐로 정상 처리한다 |

### Admin Submission Queue

지울 수 없으므로 "삭제될 때까지"를 그대로 적용할 수 없다.

- 똑같이 멈추고 CSTS.CFS를 1로 한다. `[결정]` 호스트가 Controller Level Reset으로 되살린다. Admin SQ를 멈추는 [다른 경우](host-memory-read.md#제출-큐-항목-읽기의-타임아웃)와 같다.
- `[결정]` 대기 중인 Asynchronous Event Request가 있으면 이벤트도 보낸다. 이미 가져온 Admin 명령은 위의 규칙대로 완료한다.

## Completion Queue

- 잘못된 CQ Head는 이벤트로 알리고 무시한다. CQ와 그 CQ를 쓰는 SQ는 마지막으로 받아들인 Head로 계속 처리하고, 그 뒤의 정상 값은 받아들인다. `[결정]` 이 오류 하나로 그 CQ를 쓰는 모든 SQ를 멈추면 영향이 너무 크고, 규격도 멈추라고 하지 않는다.
- Admin CQ도 같다. `[결정]`

## 다른 규칙과의 관계

`[결정]`

- 멈춘 SQ의 가져오지 않은 명령은 [Bus Master가 꺼졌을 때](bus-master-disable.md#너무-오래-켜지지-않을-때) "붙들어 둔 일"로 보지 않는다.
- 리셋 뒤 [RDY가 1이 되기 전에 온 쓰기](controller-enable-reset.md#리셋이-끝나기-전에-다시-켤-때)는 버린다. 잘못된 값인지 검사하지 않는다.
- 멈춘 SQ도 남아 있는 큐이다. 지우기 전에는 연결된 CQ를 [지울 수 없다](queue-reset.md#delete-io-completion-queue).

## 호스트가 지키는 전제 (권장)

- 이 오류가 난 큐는 지우고 다시 만든다. [4.1] CQ이면 그 CQ를 쓰는 SQ를 [먼저 지운다](queue-reset.md#호스트가-지키는-전제).

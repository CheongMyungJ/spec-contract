# 큐의 포인터와 Full, Empty 판단

Submission Queue(SQ)와 Completion Queue(CQ)의 Head와 Tail을 옮기는 방법을 다룬다. [4.1] Admin Queue와 I/O 큐에 모두 적용한다. Doorbell의 위치와 읽기는 [queues-and-doorbells.md](queues-and-doorbells.md#doorbell), 잘못된 값은 [invalid-doorbell.md](invalid-doorbell.md)에 있다.

## 누가 어떤 포인터를 옮기나

| 큐 | Tail (넣는 쪽) | Head (꺼내는 쪽) |
|---|---|---|
| SQ | 호스트. SQyTDBL로 알린다 | 컨트롤러. CQE의 SQHD로 알린다 |
| CQ | 컨트롤러. 호스트는 Phase Tag로 새 CQE를 안다 | 호스트. CQyHDBL로 알린다 |

- Tail은 다음에 넣을 빈 자리, Head는 다음에 꺼낼 항목의 번호이다. [4.1]
- 넣는 쪽은 항목을 넣은 뒤 Tail을, 꺼내는 쪽은 항목을 꺼낸 뒤 Head를 하나 늘린다. [4.1]

## 처음으로 돌아가기

아래에서 N은 큐의 자리 수이다. QSIZE, ASQS, ACQS는 0's based이므로 N은 필드 값에 1을 더한 것이다.

- 포인터의 값은 0부터 N−1까지이다. 늘린 값이 큐의 크기를 넘으면 0으로 돌아간다. [4.1] 즉 N−1의 다음은 N이 아니라 0이다.
- 컨트롤러는 자기가 옮기는 SQ Head와 CQ Tail에 이 규칙을 지킨다. 호스트가 쓴 SQ Tail과 CQ Head도 돌아간 값으로 해석한다. 새 값이 이전 값보다 작다는 이유로 오류로 보지 않는다. [4.1, 3.1.25, 3.1.26]
- `[결정]` N이 2의 거듭제곱이라고 가정하지 않는다. 호스트는 2부터 CAP.MQES가 허용하는 1,024까지(Admin Queue는 4,096까지) 아무 크기나 쓸 수 있다.

## 계산

`mod N`의 결과는 0부터 N−1까지로 한다.

| 구할 것 | 식 |
|---|---|
| Empty | Head = Tail [4.1.1] |
| Full | (Tail + 1) mod N = Head [4.1.2] |
| 들어 있는 항목 수 | (Tail − Head) mod N |
| 빈 자리 수 | N − 1 − 들어 있는 항목 수 |
| Doorbell로 더하거나 꺼낸 수 | (새 값 − 이전 값) mod N |

- 한 자리는 늘 비워 둔다. 최대 N−1개만 들어간다. [4.1.2, 4.1.3]
- 컨트롤러는 Empty인 SQ에서 명령을 가져오지 않고, Full인 CQ에 CQE를 올리지 않는다. [4.1] CQ가 Full일 때의 동작은 [completion-queue-full.md](completion-queue-full.md)에 있다.

예 (N=8)

| Head | Tail | 상태 |
|---|---|---|
| 0 | 7 | Full. 7개 |
| 3 | 2 | Full. 7개 |
| 6 | 1 | 3개(6, 7, 0번). 빈 자리 4개 |
| 5 | 5 | Empty |

## 자리를 다시 쓸 수 있는 때

- SQ의 자리는 그 자리를 지난 SQHD를 담은 CQE를 올렸을 때 비워진 것이다. 컨트롤러가 명령을 가져간 것만으로는 비워지지 않는다. [4.1]
- CQ의 자리는 호스트가 그 자리를 지난 Head를 CQyHDBL에 썼을 때 비워진 것이다. [4.1]
- 따라서 SQ마다 Head를 두 가지로 관리한다. `[결정]`

| 값 | 쓰는 곳 |
|---|---|
| 가져온 Head: 다음에 가져올 항목의 번호 | 명령 가져오기, CQE의 SQHD, [SQyTDBL 읽기](queues-and-doorbells.md#읽기) |
| 알린 Head: 지금까지 올린 CQE의 SQHD 가운데 가장 앞선 값 | [잘못된 SQ Tail](invalid-doorbell.md#잘못된-값)을 가릴 때의 빈 자리 수 |

- `[결정]` "가장 앞선 값"은 숫자의 크기가 아니라 큐를 도는 방향으로 판단한다. CQE를 만든 순서와 다르게 올려도 알린 Head는 뒤로 가지 않는다.

## 호스트가 지키는 전제

- 호스트도 SQ에 명령을 넣고 CQ에서 CQE를 꺼낼 때 같은 방법으로 처음으로 돌아가고 Full을 판단한다. [4.1, 4.1.2]
- 제출했지만 아직 비워지지 않은 SQ 항목과, 올라왔지만 아직 꺼내지 않은 CQ 항목의 내용을 바꾸지 않는다. 바꾸면 결과는 정해지지 않는다. [4.1]

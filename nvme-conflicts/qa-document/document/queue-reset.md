# I/O 큐 삭제와 다시 만들기

I/O 큐를 지우고 다시 만드는 큐 단위 리셋과, 이를 이용해 많은 명령을 한꺼번에 중단하는 방법을 다룬다. [7.3.3, 7.4.3] Admin Queue는 지울 수 없다. [5.5, 5.6] 큐를 만드는 명령의 필드와 검사는 [queue-creation.md](queue-creation.md)에 있다.

## Delete I/O Submission Queue

지울 큐는 CDW10 비트 15:00(QID)으로 지정한다. 0h이거나 만들지 않은 큐이면 Invalid Queue Identifier로 중단한다. [5.6] 유효하면 다음 순서로 처리한다.

1. 그 큐에서 새 명령을 가져오지 않는다. `[결정]` 이미 보낸 SQ 항목 읽기 요청으로 도착하는 항목은 가져온 명령으로 본다. 그 읽기가 실패하면 재시도하지 않고, 가져오지 않은 명령으로 본다.
2. 이미 가져온 명령을 [아래 표](#남은-명령의-처리)대로 끝낸다. [5.6]
3. Delete 명령의 CQE를 올린다.

- Delete 명령이 성공하면 그 큐에 제출된 모든 명령이 끝난 것이다. CQE를 받지 못한 명령은 Command Aborted due to SQ Deletion으로 끝난 것으로 친다. 그 뒤에는 그 큐의 명령에 대한 CQE를 올리지 않는다. [5.6]
- `[결정]` Delete 명령의 CQE를 올린 뒤에는 지운 큐나 그 큐의 명령이 쓰던 호스트 메모리에 접근하지 않는다. 호스트가 그 메모리를 다른 용도로 쓸 수 있다.
- 중단한 Write에도 [원자성 규칙](atomicity.md#nawupf-크기-이하이고-nabspf-경계를-넘지-않는-쓰기)을 지킨다. AWUPF 크기 이하이면 이후 읽기는 예전 데이터를 반환한다. [5.15.2.2] `[결정]` CQE 없이 끝난 것으로 친 Write에도 똑같이 적용한다. 실행을 마쳤지만 [Completion Queue가 꽉 차](completion-queue-full.md#다른-규칙과의-관계) CQE를 못 올린 Write도 같다.

### 남은 명령의 처리

`[제품]` 호스트가 어느 명령까지 컨트롤러에 닿았는지 알 수 있게 한다. 그렇다고 꽉 찬 Completion Queue 때문에 삭제가 막히면 안 된다.

| 명령의 상태 | 처리 | CQE |
|---|---|---|
| 가져왔고 아직 [시작](arbitration.md#용어)하지 않음 | 실행하지 않고 중단한다 `[제품]` | 빈 자리가 있으면 Command Aborted due to SQ Deletion으로 **Delete의 CQE보다 먼저** 올린다. 없으면 올리지 않는다 `[제품]` |
| 시작했고 끝나지 않음 | 정상으로 끝날 때까지 일부러 기다리지 않고 중단한다. 곧 끝나는 명령은 정상으로 완료해도 된다 `[결정]` | 빈 자리가 있으면 그 결과의 상태로 올린다. 없으면 올리지 않는다 `[결정]` |
| 처리를 마쳤지만 빈 자리가 없어 CQE를 못 올림 | 중단된 것으로 친다 | 올리지 않는다 |
| 아직 가져오지 않음 | 가져오지 않는다 | 올리지 않는다 `[결정]`. 기다리던 [Abort](abort.md#대상을-아직-가져오지-않았을-때)는 중단하지 못한 것으로 완료한다 |

나머지 규칙 `[결정]`

- "아직 시작하지 않음"에는 모아 둔 Flush, [쓰기 보호로 전환하느라 미룬 쓰기](write-protection-state.md#나중에-가져온-쓰기), [다음 차례로 미룬 결합 명령](arbitration.md#한도가-하나만-남았을-때), [빈 자리를 기다리는 결합 명령](completion-queue-full.md#cqe를-올리기-전의-쓰기-결과)도 넣는다. 결합 명령의 첫째만 가져왔으면 둘째를 가져오지 않고, 첫째를 Command Aborted due to SQ Deletion으로 중단한다.
- 시작하지 않은 명령의 CQE는 가져온 순서대로 올린다. 자리가 모자라면 앞에서부터 들어가는 만큼만 올리고, 나머지는 올리지 않는다. 자리가 나기를 기다리지 않는다. 섀도 도어벨을 쓰면 섀도의 Head를 한 번 읽어 빈 자리를 확인한다.
- 이 CQE의 SQHD에는 1에서 가져오기를 멈춘 뒤의 Head를 담는다. CQE가 하나라도 올라가면 호스트는 어디까지 가져갔는지 알 수 있다. 하나도 못 올리면 알 수 없다.
- [CID가 겹친 명령](command-id-conflict.md#규칙)은 Command ID Conflict로 앞선 명령 뒤에 올린다. 앞선 명령의 CQE를 못 올렸으면 겹친 명령의 CQE도 올리지 않는다.
- 다른 규칙이 [확보한 자리](completion-queue-full.md#cqe를-올리기-전의-쓰기-결과)는 빈 자리로 세지 않는다.
- 중단한 명령의 DNR은 0으로 둔다. 큐를 다시 만들어 보내면 성공할 수 있다.
- `[제품]` 이 규칙은 남은 명령을 끝까지 처리하게 한 다른 규칙보다 앞선다. [셧다운에서 남은 명령을 처리하는 동안](shutdown.md#남은-명령-처리하기-정상-셧다운)이나 [Doorbell 오류로 멈춘 큐](invalid-doorbell.md#이미-가져온-명령)에서도, 삭제 명령이 오면 시작하지 않은 명령을 중단한다.

예: SQ 1에 명령 100개가 있고 40개를 가져와 그중 10개를 시작한 상태에서 호스트가 SQ 1을 지움

| Completion Queue의 빈 자리 | 결과 (모두 Delete의 CQE보다 먼저) |
|---|---|
| 40개 이상 | 시작한 10개는 정상으로 완료하거나 중단하고 CQE를 올린다. 시작하지 않은 30개는 Command Aborted due to SQ Deletion으로 CQE를 올린다. 나머지 60개는 CQE가 없다 |
| 0개 | CQE를 하나도 올리지 않고 Delete를 바로 완료한다. 100개 모두 중단된 것으로 친다 |

## Delete I/O Completion Queue

지울 큐는 CDW10 비트 15:00(QID)으로 지정한다. 다음 순서로 검사한다. `[결정]`

| 순서 | 조건 | 상태 |
|---|---|---|
| 1 | 0h이거나 만들지 않은 큐 | Invalid Queue Identifier [5.5.1] |
| 2 | 이 큐를 쓰는 I/O Submission Queue가 하나라도 남아 있음 | Invalid Queue Deletion [5.5] |

중단하면 큐를 그대로 두고, 아래의 인터럽트도 보내지 않는다. `[결정]`

이 큐가 그 vector를 쓰는 마지막 I/O Completion Queue였으면 [vector의 CD를 0으로 되돌린](interrupts.md#큐가-없어진-vector의-cd) 뒤 Delete의 CQE를 올린다. `[제품]`

### 병합으로 못 보낸 인터럽트

`[제품]` 인터럽트를 기다리던 호스트 스레드가 큐가 없어진 뒤에도 깨어나지 못하는 것을 막는다. [병합](interrupts.md#인터럽트-병합) 때문에 아직 인터럽트를 보내지 않은 CQE가 이 큐에 있으면, 인터럽트를 **한 번** 보낸 뒤 Delete 명령의 CQE를 올린다.

- THR과 TIME이 찼는지는 보지 않는다. 그런 CQE가 없으면 보내지 않는다.
- CQE가 여러 개여도 한 번이다. `[결정]` 같은 vector를 쓰는 다른 큐에 모아 둔 CQE도 이 인터럽트로 함께 알린 것으로 치고, 그 vector의 모으기를 처음부터 다시 시작한다.
- `[결정]` 호스트가 그 CQE를 이미 꺼냈는지는 따지지 않는다. 남는 인터럽트는 해가 없지만 빠진 인터럽트는 스레드를 깨우지 못한다.
- IEN=0인 큐에는 적용하지 않는다. `[결정]`

방식별 처리 `[결정]`

| 방식 | 처리 |
|---|---|
| MSI-X | 메시지를 보낸다. vector가 막혀 있으면 Pending 비트를 1로 하고, 풀릴 때까지 기다리지 않고 Delete를 완료한다. 큐가 없어진 뒤에도 Pending 비트를 지우지 않으며, 풀리면 [정해진 순서](interrupts.md#function-mask가-풀릴-때)대로 보낸다 |
| MSI | 그 vector의 IS가 이미 1이어도 메시지를 새로 보낸다. MMASK나 INTMS로 막혀 있으면 기다리지 않고 Delete를 완료한 뒤, 풀릴 때 한 번 보낸다. 큐가 없어져 IS가 0이 되었더라도 보낸다 |
| 핀 | 선을 켠 뒤 Delete의 CQE를 올린다. 핀은 vector 0뿐이므로, 그 CQE 때문에 호스트가 Admin CQE를 확인할 때까지 선이 켜져 있다 |

- 이 인터럽트에는 [한 번 더 보내기](interrupts.md#응답이-없을-때-한-번-더-보내기)를 적용하지 않는다. 지운 큐에 대해 재던 시간도 그만둔다. `[결정]`
- BME=0이면 이 인터럽트와 Delete의 CQE를 모두 붙들어 두었다가, BME가 켜지면 같은 순서로 내보낸다. `[결정]`

예 (THR=15, TIME=100, 즉 10 ms. CQ 1의 vector는 3)

| CQ 1의 상태 | 결과 |
|---|---|
| 인터럽트를 안 보낸 CQE 5개 | vector 3의 메시지 한 번 → Delete의 CQE |
| 모든 CQE에 대해 이미 인터럽트를 보냄 | 바로 Delete의 CQE |
| 안 보낸 CQE 5개, vector 3이 막혀 있음 | Pending 비트 1 → Delete의 CQE. 막은 것이 풀리면 메시지 한 번 |

## 셧다운 처리 중의 삭제

- `[제품]` 셧다운 처리 중이라는 이유로 Delete I/O Submission Queue와 Delete I/O Completion Queue를 거절하지 않는다. 호스트가 남은 큐를 정리할 수 있어야 한다. 위의 다른 조건은 그대로 검사한다.
- `[결정]` 셧다운에서 [버린 명령](shutdown.md#남은-명령-버리기)은 이미 끝난 것이다. 그 뒤에 SQ를 지우면 그 명령들의 CQE를 올리지 않고 Delete를 완료한다. 병합으로 못 보낸 인터럽트는 버리기 시작한 뒤에도 보낸다.
- 어디까지 명령을 받는지는 [shutdown.md](shutdown.md#셧다운-처리-중의-admin-명령)에 있다.

## 다시 만들기

- 삭제가 끝난 식별자는 바로 다시 쓸 수 있다. Create 명령으로 크기, 주소, interrupt vector 등을 바꿀 수 있다. [7.3.3]
- `[결정]` 새 큐는 Head, Tail과 Phase Tag를 처음 상태에서 시작한다. 이전 큐에 온 Doorbell 값이나 오류 상태를 이어받지 않는다.
- 새 Submission Queue가 중재에 들어가는 시점은 새로 만든 큐와 같다. Round Robin이면 [다음 순회부터](arbitration.md#새로-만든-submission-queue), WRR이면 [바로](arbitration.md#wrr에서-새로-만든-큐)이다.
- 항목 크기는 다시 만드는 시점의 CC 값을 쓴다. [queues-and-doorbells.md](queues-and-doorbells.md#큐를-만든-뒤-크기-설정이-바뀔-때) 참고.

## 호스트가 지키는 전제

다음은 필수(shall)이다. 큐를 만들고 지우는 순서는 호스트 소프트웨어가 맞춘다. [4.1, 5.5]

| 순서 | 어겼을 때 컨트롤러 |
|---|---|
| Completion Queue를 먼저 만들고, 그 큐를 쓸 Submission Queue를 만든다 | Create I/O Submission Queue를 [Completion Queue Invalid](queue-creation.md#검사-순서)로 중단 |
| 연결된 Submission Queue를 모두 지운 뒤 Completion Queue를 지운다 | Delete I/O Completion Queue를 [Invalid Queue Deletion](#delete-io-completion-queue)으로 중단. 두 큐는 그대로 둔다 |

- `[결정]` 컨트롤러는 호스트 대신 순서를 맞추지 않는다. 연결된 Submission Queue를 알아서 지우거나, 지워질 때까지 Delete 명령을 붙들어 두지 않는다. 처리하는 시점의 상태로 판단한다.
- Delete 명령에 식별자 0h(Admin Queue)를 지정하지 않는다. (필수) [5.5, 5.6] 어기면 Invalid Queue Identifier로 중단한다.

다음은 권장이다.

- [Doorbell 오류](invalid-doorbell.md)가 난 큐는 지우고 다시 만든다. [4.1]
- 큐를 지우기 전에 그 큐가 비어 있게 한다. 큐 단위 리셋에서는 해당 I/O Submission Queue의 대기 중인 명령이 모두 끝나기를 기다린다. [7.3.3]
- 한 Submission Queue의 명령을 모두 중단하려면 Delete I/O Submission Queue로 지우고, 성공한 뒤 Create I/O Submission Queue로 다시 만든다. [7.4.3]
- I/O Completion Queue를 리셋할 때는 그 큐를 쓰는 I/O Submission Queue를 먼저 지우고, Completion Queue를 다시 만든 뒤에 Submission Queue를 다시 만든다. [7.3.3]
- Admin 명령이 I/O 큐에 영향을 줄 때는 그 큐를 맡은 스레드와 미리 맞춘다. [7.4.2]

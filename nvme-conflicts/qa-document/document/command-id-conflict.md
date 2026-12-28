# CID가 겹친 명령

`[제품]` 두 명령의 CQE에 같은 SQID와 CID가 담기므로, 호스트가 CQE의 순서로 어느 쪽이 정상 명령의 결과인지 가려낼 수 있게 한다.

적용 대상은 I/O Submission Queue이다. Admin Submission Queue는 [아래](#admin-submission-queue)를 따른다.

## 규칙

- 같은 I/O Submission Queue에 아직 끝나지 않은 명령과 CID가 같은 명령이 또 들어오면, 나중 명령은 실행하지 않고 Command ID Conflict로 중단한다. 앞선 명령은 영향을 받지 않고 정상 처리한다.
- 나중 명령의 CQE는 반드시 앞선 명령의 CQE보다 뒤에 올린다. 앞선 명령이 끝날 때까지 미룬다.
- `[결정]` "아직 끝나지 않은"은 컨트롤러가 가져왔고 CQE를 올리지 않았다는 뜻이다. 앞선 명령의 CQE를 올린 뒤 가져온 명령은 겹친 것이 아니다.
- `[결정]` 끝나지 않은 명령을 빠짐없이 비교한다. 규격은 몇 개를 비교할지 구현에 맡기지만 [4.6.1.2.1], 일부만 비교하면 이 규칙이 지켜지지 않는다.
- Submission Queue가 다르면 CID가 같아도 겹친 것이 아니다. [4.2]
- 나중 명령은 데이터를 전송하지 않고, 매체, 캐시, 할당 상태, Feature 값을 바꾸지 않는다.
- `[결정]` 나중 명령의 DNR은 0으로 둔다. 다른 CID로 보내면 성공할 수 있다.

## Admin Submission Queue

`[제품]` 위의 완료 순서 규칙을 적용하지 않고 규격대로 처리한다.

- `[결정]` 끝나지 않은 Admin 명령과 CID가 같은 명령이 오면 실행하지 않고 Command ID Conflict로 중단한다. [4.6.1.2.1] 앞선 명령이 끝나기를 기다리지 않고 바로 완료한다. 앞선 명령이 Asynchronous Event Request처럼 언제 끝날지 모르는 명령이어도 같다.
- 앞선 명령은 영향을 받지 않는다. `[결정]`

## 겹치는 명령이 더 있을 때

`[결정]`

- 겹친 명령이 여러 개이면 Submission Queue에 있던 순서대로 CQE를 올린다.
- 앞선 명령이 끝났지만 나중 명령의 CQE를 아직 올리지 않았을 때 같은 CID가 또 오면, 그것도 겹친 명령이다. 나중 명령보다 뒤에 완료한다.

| 순서 (모두 SQ 1, CID 5) | CQE |
|---|---|
| Read A를 가져옴 → Write B를 가져옴 → Write C를 가져옴 → A가 성공 | A 성공, B Command ID Conflict, C Command ID Conflict 순 |
| Read A를 가져옴 → A의 CQE를 올림 → Write B를 가져옴 | A 성공, B 정상 처리 |

## 다른 규칙과의 관계

`[결정]`

- 앞선 명령이 어떤 상태로 끝나든 순서를 지킨다. 큐 삭제, sanitize 시작, CMB 범위 변경으로 여러 명령을 한꺼번에 중단할 때도 같다.
- sanitize 제한에 걸린 나중 명령의 상태는 Sanitize In Progress나 Sanitize Failed이다. CQE의 순서는 그대로 지킨다. 전체 검사 순서는 [command-common.md](command-common.md#검사-순서)에 있다.
- Abort 명령이 겹친 CID를 지정하면 앞선 명령을 대상으로 한다. 나중 명령은 어차피 실행하지 않는다. 앞선 명령이 중단되면 그 CQE, 나중 명령의 CQE, Abort의 CQE 순으로 올린다.
- 결합 명령의 Compare가 겹치면 Compare는 Command ID Conflict, Write는 Command Aborted due to Failed Fused Command로 중단하고 둘 다 실행하지 않는다. Write만 겹치면(Compare와 CID가 같은 경우 포함) Compare는 정상 결과로, Write는 Command ID Conflict로 완료한다. 쓰지는 않는다. 겹친 명령의 CQE는 앞선 명령보다 뒤에 올린다.
- 셧다운에서 앞선 명령을 CQE 없이 버리면 나중 명령도 [버린다](shutdown.md#남은-명령-버리기).

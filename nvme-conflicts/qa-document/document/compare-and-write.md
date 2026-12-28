# Compare와 Compare and Write

## Compare

- 매체에서 읽은 데이터를 호스트가 보낸 데이터와 비교한다. 다른 곳이 하나라도 있으면 Compare Failure로 끝낸다. [6.6]
- 메타데이터가 있으면 보호 정보를 뺀 나머지도 비교한다. [6.6]
- LR=1이면 제한된 재시도만, LR=0이면 비교할 데이터를 얻기 위해 쓸 수 있는 복구 수단을 모두 쓰는 것을 권장한다. [6.6]
- FUA=1이면 지정된 블록의 데이터와 메타데이터(있으면)를 비휘발성 매체에 기록한 뒤, 비휘발성 매체에서 읽어 비교한다. [6.6]
- PRACT는 0이어야 한다. [6.6] `[결정]` 0이 아니면 Invalid Field in Command로 중단한다. 규격이 Compare에 대해 상태 코드를 따로 정하지 않아 Verify와 맞춘 것이다.
- 보호 정보 검사는 [protection-information.md](protection-information.md)를 따른다.
- `[결정]` 한 Compare에서 데이터 불일치와 보호 정보 오류가 함께 나면, 서로 다른 블록에서 났더라도 보호 정보 오류를 반환한다. 엉뚱한 위치를 읽어 생긴 불일치가 정상적인 비교 실패로 묻히지 않게 하기 위해서다. 따라서 불일치를 찾은 뒤에도 나머지 블록의 보호 정보 검사를 마친다.

## Compare and Write 결합 명령

지원하는 결합 명령은 이것 하나이다. Identify Controller의 FUSES(바이트 523:522)를 0001h로 보고한다. `[결정]` [5.15.2.2]

### 형식 검사

CDW0 비트 9:8의 FUSE가 결합 명령을 나타낸다. 00b는 보통 명령, 01b는 첫째, 10b는 둘째, 11b는 예약이다. [4.2]

두 명령은 같은 Submission Queue의 바로 옆 항목에 있다. 첫째가 큐의 마지막 항목이면 둘째는 큐의 첫 항목이다. [4.12]

| 상황 | 처리 |
|---|---|
| FUSE=01b인 Compare 바로 뒤에 FUSE=10b인 Write가 있고, NSID, SLBA, NLB가 같음 | 결합 명령으로 실행 |
| 위와 같지만 LBA 범위(SLBA, NLB)가 다름 | 두 명령 모두 Invalid Field in Command로 중단. 규격의 권장이며 그대로 따른다 `[결정]` [4.12] |
| 위와 같지만 NSID가 다름 | 두 명령 모두 Invalid Field in Command로 중단 `[결정]` [7.2.5.2] |
| 01b와 10b가 이어져 있지만 Compare, Write의 순서가 아님 (예: Read와 Write, Write와 Compare) | 지원하지 않는 결합이므로 두 명령 모두 Invalid Field in Command로 중단. 규격의 권장이며 그대로 따른다 `[결정]` [4.12] |
| FUSE=01b인데 바로 뒤가 10b가 아님 | 첫째만 Command Aborted due to Missing Fused Command로 중단. 뒤의 명령은 따로 처리 [4.6.1.2.1] |
| FUSE=10b인데 바로 앞이 01b가 아님 | 그 명령을 Command Aborted due to Missing Fused Command로 중단 [4.6.1.2.1] |
| FUSE=11b, 또는 Admin 명령의 FUSE가 00b가 아님 | 그 명령을 Invalid Field in Command로 중단 `[결정]` |

- 위에서 중단한 명령은 실행하지 않는다. 비교도 쓰기도 하지 않는다.
- 호스트는 Submission Queue Tail Doorbell을 한 번 써서 두 명령을 함께 제출해야 한다. [4.12, 7.2.5.2] `[결정]` 첫째가 제출된 마지막 명령이면(Tail이 첫째 바로 뒤를 가리키면) 둘째를 기다리지 않고 첫째를 Command Aborted due to Missing Fused Command로 중단한다. 나중에 따로 제출된 둘째도 짝이 없는 것으로 보고 같은 상태로 중단한다.
- `[결정]` 둘째가 제출되었지만 아직 컨트롤러로 가져오지 않았으면 짝이 없는 것이 아니다. 가져온 뒤 판단한다. 다만 [잘못된 Doorbell 값](invalid-doorbell.md#이미-가져온-명령)으로 큐가 멈춰 둘째를 가져올 수 없으면 첫째를 Command Aborted due to Missing Fused Command로 중단한다.
- `[결정]` 형식 검사는 sanitize 제한과 [CID 검사](command-id-conflict.md) 다음, NSID 검사보다 먼저 한다. 크기와 Atomic Boundary 검사는 형식 검사를 통과한 명령에만 한다.
- LR, FUA, PRINFO는 명령마다 따로 적용한다. 두 명령의 값이 같을 필요는 없다. 규격 7.2.5.2절에서 이 값들을 0으로 둔 것은 16 KiB(4 KiB 블록 4개) 결합 명령을 만드는 예시이며, 다른 값을 거절하라는 뜻이 아니다.

### 실행과 결과

- Compare가 첫째, Write가 둘째이다. 두 명령을 순서대로 하나의 원자 단위로 실행하고, 그 사이에 다른 동작이 끼어들지 않은 것처럼 동작한다. [4.12, 5.15.2.2]
- 두 명령은 [중재](arbitration.md#결합-명령의-시작)에서 함께 시작한다. 한 차례에 시작할 수 있는 명령이 하나만 남았으면 둘 다 다음 차례로 미룬다. `[제품]`
- `[결정]` Completion Queue가 꽉 찼으면 둘째 명령의 CQE를 올릴 [자리를 확보한 뒤](completion-queue-full.md#cqe를-올리기-전의-쓰기-결과) 실행한다.
- 어느 한 명령에서 오류가 나면 거기서 끝낸다. CQE는 두 명령 각각에 올린다. [4.12]

| 상황 | Compare 상태 | Write 상태 | LBA 내용 |
|---|---|---|---|
| 비교 일치, 쓰기 성공 | 성공 | 성공 | 새 데이터 |
| 비교 불일치 | Compare Failure | Command Aborted due to Failed Fused Command | 바뀌지 않음 |
| Compare가 다른 오류로 실패 | 해당 오류 | Command Aborted due to Failed Fused Command | 바뀌지 않음 |
| 비교 일치, 쓰기 실패 | 영향받지 않음(성공) | 해당 오류 | [atomicity.md](atomicity.md)를 따름 |

- `[결정]` sanitize가 시작되어 중단할 때는 위 표를 따르지 않는다. 아직 CQE를 올리지 않은 Compare와 Write를 모두 Sanitize In Progress로 중단한다. [5.24, 8.15.1]
- 쓰기 보호된 네임스페이스에서의 결과는 [write-protection-commands.md](write-protection-commands.md#compare-and-write-결합-명령)에 있다.
- 여러 호스트 사이에서 원자성을 얻으려면 호스트가 NACWU 크기(NACWU를 지원하지 않으면 ACWU)를 넘지 않고 Atomic Boundary를 넘지 않게 보내는 것이 권장된다. [6.2.1]
- `[결정]` 이 크기를 넘거나 NABSN 또는 NABSPF 경계를 넘는 결합 명령은 실행하지 않고 항상 중단한다. Compare는 Atomic Write Unit Exceeded, Write는 Command Aborted due to Failed Fused Command로 완료한다. 규격은 이 중단을 허용한다. [6.2.1]

### Abort 명령으로 중단하기

결합 명령을 중단하려면 호스트는 두 명령에 대해 Abort 명령을 따로 제출해야 한다. [4.12] Abort는 best effort이다. [5.1] 아직 가져오지 않은 명령을 지정했을 때 등 공통 규칙은 [abort.md](abort.md)에 있다.

`[결정]` 한쪽에 대한 Abort만 왔을 때는 다음과 같이 한다.

| Abort 대상 | 아직 시작하지 않음 | 이미 시작함 |
|---|---|---|
| Compare | 둘 다 실행하지 않는다. Compare는 Command Abort Requested, Write는 Command Aborted due to Failed Fused Command | 중단하지 않고 끝까지 처리한다 |
| Write | 둘을 함께 시작하되 쓰기는 하지 않는다. Compare는 비교 결과로 완료하고, Write는 Command Abort Requested | 중단하지 않고 끝까지 처리한다 |

- 두 명령에 대한 Abort가 모두 시작 전에 왔으면 둘 다 실행하지 않는다. Compare를 먼저 지정했으면 Write는 위 표대로 이미 완료되었으므로 뒤의 Abort는 중단하지 못한 것으로 완료한다. Write를 먼저 지정했으면 둘 다 Command Abort Requested로 완료한다.
- 중단한 명령의 CQE를 Abort 명령의 CQE보다 먼저 올린다. Abort 명령의 CQE Dword 0 비트 0은 지정한 명령을 중단했으면 0, 중단하지 못했으면 1이다. [5.1.1]

## 비교 실패는 Error Information 로그에서 제외

`[제품]` 잠금을 얻지 못한 정상 상황이므로, 로그에 쌓여 진짜 오류를 밀어내지 않게 한다.

- 결합 명령의 Compare가 Compare Failure로 끝나면 Error Information 로그(LID 01h)에 항목을 만들지 않는다. 그 때문에 Command Aborted due to Failed Fused Command로 중단된 Write의 항목도 만들지 않는다.
- 항목이 없으므로 두 명령 모두 CQE의 More(M) 비트는 0으로 둔다. Error Count와 SMART / Health Information 로그의 Number of Error Information Log Entries도 늘리지 않는다.
- 다음에는 이 예외를 적용하지 않는다.
  - 결합 명령이 아닌 단독 Compare의 Compare Failure
  - 결합 명령에서 난 다른 오류(예: Unrecovered Read Error, 보호 정보 오류)

## 컨트롤러 간 실행 순서

`[제품]` 매체에 가까운 경로를 쓰는 호스트가 잠금을 독차지하지 못하게 한다.

- 적용 대상은 공유 네임스페이스의 Compare and Write 결합 명령이다.
- 다음에 처리할 결합 명령을 고를 때마다 판단한다. 어떤 블록에서 마지막으로 성공한 컨트롤러의 명령은, 그 순간 같은 블록을 기다리는 다른 컨트롤러의 결합 명령이 있으면 그보다 나중에 처리한다.
- `[결정]` "기다리는 명령"은 [중재](arbitration.md)를 거쳐 시작된 명령이다. 한도가 하나만 남아 다음 차례로 미룬 결합 명령이나 Submission Queue에 있는 명령은 넣지 않는다. 다른 컨트롤러의 중재 때문에 처리가 멈추지 않게 하기 위해서다. 같은 이유로, [Bus Master가 꺼졌거나](bus-master-disable.md) [데이터 읽기의 재시도를 기다리느라](host-memory-read.md#기다리는-동안과-실패한-뒤) 데이터를 아직 다 받지 못한 명령도 넣지 않는다. [Completion Queue에 자리가 나기를 기다리는](completion-queue-full.md#cqe를-올리기-전의-쓰기-결과) 명령도 넣지 않는다.
- 명령의 도착 순서는 따지지 않는다. 마지막으로 성공한 컨트롤러의 명령보다 늦게 도착한 다른 컨트롤러의 명령도, 고르는 순간에 기다리고 있으면 먼저 처리한다.
- "성공"은 Compare와 Write가 모두 성공한 것을 말한다. 실패한 명령은 "마지막으로 성공한 컨트롤러"를 바꾸지 않는다.
- 기다리는 다른 컨트롤러의 명령이 없으면 미루지 않고 바로 처리한다. 다른 컨트롤러의 명령이 올 때까지 기다리지 않는다.
- 이 규칙은 NVM subsystem 전체에서 지킨다. 한 컨트롤러 안에서만 판단하면 안 된다.
- `[결정]` 나머지 컨트롤러끼리는 도착한 순서로 처리한다.
- `[결정]` 여러 블록에 걸친 명령들이 서로를 미루게 되면(예: 블록 1은 A, 블록 2는 B가 마지막으로 성공했고 두 명령 모두 블록 1~2를 기다림) 먼저 도착한 명령을 처리한다. 아무 명령도 처리하지 못하는 상태를 막는다.

예: 마지막으로 성공한 컨트롤러가 A이고 A, B의 명령이 차례로 기다리면 B를 먼저 처리한다. B를 처리하는 동안 C의 명령이 도착했고 B가 비교 불일치로 실패했다면, 다음에는 C를 처리한다. B가 성공했다면 A의 명령은 더 미루지 않는다.

## 호스트가 지키는 전제

- 결합 명령의 둘째(Write)에도 첫째와 같은 NSID를 넣는다. 메타데이터를 따로 된 버퍼로 보내면 그 위치를 둘째의 MPTR에 넣는다. PRP를 쓰면 둘째의 PRP1은 쓸 데이터의 첫 페이지 주소, PRP2는 [PRP List의 주소 등](prp.md)이다. 데이터 위치는 첫째에서 이어받지 않는다. (필수) [7.2.5.2]

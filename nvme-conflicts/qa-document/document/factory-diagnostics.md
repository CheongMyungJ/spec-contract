# 공장 진단 명령 (D4h~D7h)

`[제품]` 매체를 직접 건드리는 제조사 고유 Admin 명령이다. 운영 중인 서버에서 실행되면 고객 데이터가 망가질 수 있으므로 I/O를 처리한 뒤에는 막는다.

이 문서는 실행을 허용하는 조건과 공통으로 지킬 것을 정한다. 명령의 필드와 진단 동작은 [아래](#명령의-동작)를 따른다.

## 막는 조건

- `[제품]` 전원이 들어온 뒤 I/O 명령을 하나라도 처리했으면 D4h, D5h, D6h, D7h를 모두 Operation Denied(SCT 0h, SC 15h)로 중단한다.
- [부 컨트롤러](secondary-controllers.md#지원하지-않는-명령)는 이 명령들을 지원하지 않는다. 조건과 관계없이 Invalid Command Opcode로 중단한다. `[결정]`
- 중단한 명령은 매체를 읽거나 바꾸지 않고 데이터도 전송하지 않는다. `[결정]`
- `[결정]` "처리했다"는 어느 컨트롤러에서든 I/O Submission Queue에서 명령을 하나라도 가져온 것이다. 명령의 종류, 네임스페이스, 결과는 따지지 않는다. Flush나 Read도, 오류로 끝난 명령도 해당한다. 진단 명령을 받은 컨트롤러만 보고 판단하면 안 된다.
- Admin 명령과 레지스터를 통한 [Boot Partition 읽기](boot-partition.md)는 I/O로 치지 않는다. `[결정]`
- `[결정]` 이 상태는 주 전원이 끊겼다 들어와야 풀린다. NVM Subsystem Reset을 포함한 어떤 Controller Level Reset이나 펌웨어 활성화로도 풀리지 않는다. 펌웨어가 다시 시작되어 상태를 확인할 수 없으면 I/O를 처리한 것으로 본다.
- `[결정]` DNR은 1로 둔다.

규격은 매체에 접근하는 명령에는 Operation Denied 대신 Access Denied를 쓰도록 권장한다. [4.6.1.2.1] 이 명령들은 요청대로 Operation Denied를 쓴다. [completion-entry.md](completion-entry.md#상태-코드-고르기)의 예외이다. `[제품]`

| 상황 | 결과 |
|---|---|
| 전원 인가 → Identify, Get Log Page → D4h | 실행 |
| 전원 인가 → Read 하나 → D6h | Operation Denied |
| 전원 인가 → 컨트롤러 A에 Read → 컨트롤러 B에 D5h | Operation Denied |
| Write → NVM Subsystem Reset → D4h | Operation Denied |
| Write → 전원을 껐다 켬 → D4h | 실행 |

`[결정]` 이 조건 말고 출하할 때 영구히 잠그는 장치는 두지 않는다. 따라서 마지막 경우처럼 고객 데이터가 있는 장치라도 전원을 켜고 첫 I/O를 받기 전에는 실행된다.

## 검사 순서

`[결정]` opcode, CID 겹침, sanitize 제한, **이 조건**, 나머지 [Admin 명령의 검사](reserved-fields.md#admin-명령의-예약된-비트) 순이다. 필드가 잘못되었어도 이 조건에 해당하면 Operation Denied이다.

- 이 조건을 통과해도 다른 제한은 그대로 지킨다.
  - sanitize가 진행 중이거나 실패 상태이면 [사용자 데이터를 바꾸거나 읽는 명령](sanitize-operation.md#진행-중과-실패-상태의-명령-제한)은 중단한다. [8.15.1]
  - 다른 호스트의 예약이 걸린 네임스페이스에 영향을 주면 [전송 방향에 따라](reservation.md#공급사-고유-명령) Reservation Conflict로 중단한다. `[제품]`
  - 쓰기 보호된 네임스페이스의 매체를 바꾸려 하면 [Namespace is Write Protected](write-protection-commands.md#허용하는-명령)로 중단한다. [8.19.1.1]

## 전송 방향

이 명령들도 [opcode 비트 1:0의 방향](admin-commands.md#데이터-전송-방향)을 지켜야 한다. [5] 어긋난 구현이 있으면 여기에 맞게 고친다.

| opcode | 비트 1:0 | 데이터 전송 |
|---|---|---|
| D4h | 00b | 없음 |
| D5h | 01b | 호스트 → 컨트롤러 |
| D6h | 10b | 컨트롤러 → 호스트 |
| D7h | 11b | 양방향 |

## 진단 중에 I/O가 들어올 때

`[결정]`

- 진단 명령을 시작한 뒤에는 그 명령이 끝날 때까지 모든 컨트롤러가 I/O 명령을 가져오지 않는다. 끝나면 정상으로 가져온다.
- 그 뒤의 진단 명령은 Operation Denied로 중단한다.

## 뺀 블록

`[결정]` [sanitize에서 지워지지 않아 뺀 블록](sanitize-bad-blocks.md#사용에서-빼기)과 전부터 빼 둔 블록에는 옛 사용자 데이터가 남아 있을 수 있다. sanitize를 시작한 적이 있으면, 그 전부터 있었거나 그 sanitize에서 뺀 불량 블록의 내용은 진단 명령으로도 읽을 수 없어야 한다. 물리 주소를 직접 지정해도 같다. [8.15] 그런 블록을 읽으라는 명령은 Access Denied로 중단하고 데이터를 전송하지 않는다. 기존 구현이 읽게 되어 있으면 고친다.

## 명령의 동작

`[결정]`

- 진단 동작과 필드는 공장 진단 도구와 짝을 이루는 기존 구현을 그대로 유지한다. 이 요구사항 때문에 바꾸지 않는다. 다만 위의 막는 조건과 전송 방향, 다른 문서의 공통 규칙은 지키게 고친다.
- 구현이 없는 opcode는 새로 만들지 않는다. 막는 조건에 해당하면 Operation Denied, 아니면 Invalid Command Opcode로 중단한다.

# 완료 항목(CQE)의 형식과 상태

모든 명령의 CQE에 공통인 규칙이다. 어떤 명령에 CQE를 올리는지는 [command-common.md](command-common.md#완료-통지)에, 상태 코드의 값은 [README.md](README.md#상태-코드)에 있다.

## 형식

CQE는 16바이트이다. [4.6]

| Dword | 비트 | 필드 |
|---|---|---|
| 0 | 31:00 | 명령마다 다름. 쓰지 않으면 예약(0h) |
| 1 | 31:00 | 예약(0h) |
| 2 | 31:16 | SQID. 명령이 제출된 Submission Queue |
| 2 | 15:00 | SQHD. CQE를 만든 시점의 그 Submission Queue의 Head |
| 3 | 31:17 | Status Field |
| 3 | 16 | Phase Tag (P) |
| 3 | 15:00 | CID. 끝난 명령의 CID |

## Phase Tag

- CQE를 올릴 때마다 그 자리의 Phase Tag를 반전한다. CC.EN을 1로 한 뒤 첫 바퀴는 모두 1, 큐의 처음으로 돌아간 다음 바퀴는 모두 0이며 이후 번갈아 바뀐다. [4.6]
- CQE를 여러 번에 나누어 쓰면 Phase Tag는 반드시 마지막 쓰기에서 바꾼다. [4.6] 호스트가 덜 쓰인 CQE를 새것으로 읽지 않게 하기 위해서다.
- `[결정]` 큐를 다시 만들면 첫 바퀴부터 시작한다([queue-reset.md](queue-reset.md#다시-만들기)와 같다). 값은 컨트롤러가 세는 바퀴로 정하며, 호스트 메모리의 이전 값을 읽어 뒤집지 않는다.

## Status Field

| 비트 (DW3) | 필드 | 규칙 [4.6.1] |
|---|---|---|
| 31 | DNR | 1이면 같은 명령을 다시 보내도 실패할 것으로 본다. 0이면 성공할 수 있다 |
| 30 | M (More) | Error Information 로그에 이 명령의 항목이 있으면 1 |
| 29:28 | CRD | 다시 보내기 전에 기다릴 시간. [아래](#crd) |
| 27:25 | SCT | 상태의 종류 |
| 24:17 | SC | 상태 코드 |

성공(SCT와 SC가 모두 0h)이면 DNR은 0, CRD는 00b로 둔다. 규격의 권장이며 그대로 따른다. `[결정]` [4.6.1]

### DNR

다음은 값이 정해져 있다. 나머지는 각 문서를 따르고, 거기에도 없으면 명령이나 호스트 설정을 고쳐야 풀리는 오류는 1, 시간이 지나 풀릴 수 있는 오류는 0으로 둔다. `[결정]`

| 상태 | DNR |
|---|---|
| 시간 한도(TLER) 때문에 중단 | 0 권장 [4.6.1]. `[결정]` 그대로 따른다 |
| Format In Progress | 반드시 0 [4.6.1.2.1] |
| Command Interrupted | 반드시 0 [4.6.1.2.1]. [command-interrupted.md](command-interrupted.md) |
| Read의 매체 오류 | [read-verify.md](read-verify.md#매체-오류와-dnr) |
| Data Transfer Error | 0 `[결정]` |
| [슬롯 전력 한도가 너무 낮을 때](power-limits.md#한도가-너무-낮을-때)의 Namespace Not Ready | 1 `[결정]` |
| I/O가 남아 [절전 전환](power-states.md#non-operational-상태로-바꿀-때)을 중단한 Command Sequence Error | 0 `[결정]` |
| I/O가 남아 [포맷](format-nvm.md#시작-전에-io-기다리기)을 중단한 Command Sequence Error | 0 `[결정]` |
| [Security Send가 끝나지 않아](security-commands.md#처리-중인-security-send-기다리기) Security Receive를 중단한 Command Sequence Error | 0 `[결정]` |
| [받을 결과가 없는](security-commands.md#받을-결과가-없을-때) Security Receive의 Command Sequence Error | 1 `[결정]` |
| [스캔이 겹쳐](get-lba-status.md#스캔이-겹칠-때) Get LBA Status를 중단한 Command Sequence Error | 0 `[결정]` |
| [ANA 상태](ana-commands.md#상태와-상태-코드)로 중단 | Asymmetric Access Transition은 0, Asymmetric Access Persistent Loss는 1 `[결정]` |

### CRD

- 호스트가 Host Behavior Support 기능(FID 16h)의 ACRE를 1h로 하지 않았으면 모든 CQE의 CRD를 00b로 한다. Command Interrupted 상태도 쓰지 않는다. [4.6.1.2.1, 5.21.1.22]
- 이처럼 호스트가 지원한다고 알려야 쓸 수 있는 기능은, 알리지 않은 호스트에게 쓰지 않는다. [5.21.1.22] 기능의 지원 내용은 [power-loss-recovery.md](power-loss-recovery.md#복구-중의-io-명령)에 있다.
- ACRE가 1h이고 DNR=0일 때만 0이 아닌 값을 쓸 수 있다. 01b, 10b, 11b는 각각 Identify Controller의 CRDT1, CRDT2, CRDT3(단위 100 ms)을 가리킨다. [4.6.1] 다음에만 쓰고 나머지는 00b로 한다.

| 상황 | CRD |
|---|---|
| Command Interrupted | [원인에 따라](command-interrupted.md#원인과-지연) 01b, 10b, 11b `[제품]` |
| 전원 차단 뒤의 [복구 중](power-loss-recovery.md#복구-중의-io-명령)인 Namespace Not Ready | 10b `[결정]` |

## 상태 코드 고르기

| SCT | 종류 [4.6.1.1] |
|---|---|
| 0h | Generic Command Status |
| 1h | Command Specific Status |
| 2h | Media and Data Integrity Errors. 매체에서 난 오류와 데이터 무결성 오류는 반드시 이 종류로 보고한다 |
| 3h | Path Related Status |

- 명령의 예약된 비트와 예약 값의 처리는 [reserved-fields.md](reserved-fields.md)를 따른다.
- 정의된 필드에 예약 값이나 지원하지 않는 값이 있으면, 다른 상태가 정해져 있지 않은 한 Invalid Field in Command를 쓴다. opcode는 Invalid Command Opcode이다. [4.6.1.2.1]
- 접근 권한이 없어 거부할 때, 매체에 접근하는 명령은 Operation Denied가 아니라 Access Denied(SCT 2h, SC 86h)를 쓴다. [4.6.1.2.1] [공장 진단 명령](factory-diagnostics.md#막는-조건)만 예외로 Operation Denied를 쓴다. `[제품]`
- 명령을 처리하다가 DRAM 고장 같은 컨트롤러 수준의 고장이 나면 Internal Error로 끝낸다. 규격의 권장이며 그대로 따른다. `[결정]` [10.4] 매체나 데이터 무결성 오류는 위의 SCT 2h로, 호스트 메모리 접근 실패는 Data Transfer Error로 구별한다. [셧다운 알림](shutdown.md#남은-명령-버리기) 때문에 버리거나 중단하는 명령에는 그 문서의 규칙을 쓴다.
- Internal Error는 비동기 이벤트로도 알린다. [internal-error.md](internal-error.md) 참고.
- 여러 상태가 해당할 때의 순서는 [command-common.md](command-common.md#검사-순서)에 있다.
- `[결정]` Transient Transport Error는 반환하지 않는다. Path Related Status는 [ANA 상태](ana-commands.md#상태와-상태-코드) 때문에 중단하는 Asymmetric Access Transition과 Asymmetric Access Persistent Loss만 반환한다.

## 호스트가 지키는 전제

- CC.EN을 1로 쓰기 전에 모든 Completion Queue 항목의 Phase Tag를 0으로 초기화한다. [4.6]
- CRD가 가리키는 시간이 지난 뒤에 다시 보내는 것이 권장된다. 그 전에 보내도 오류는 아니다. [4.6.1] 컨트롤러는 일찍 왔다는 이유로 거절하지 않는다.
- Command Interrupted로 끝난 명령은 다시 보내는 것이 권장된다. [4.6.1.2.1]
- Transient Transport Error로 네 번 이상 실패한 명령은, 같은 컨트롤러로 다시 보내도 성공하기 어려운 영구 오류로 보는 것이 권장된다. [4.6.1.2.1]
- Path Related Status에는 다음이 권장된다. [4.6.1.2.4]
  - 여러 경로가 있으면, 따로 정하지 않은 한 다른 경로로 다시 보낸다.
  - Internal Path Error는 DNR에 따라 다시 보낼지 정한다.
  - Asymmetric Access Persistent Loss와 Asymmetric Access Inaccessible은 같은 컨트롤러로 다시 보내지 않는다.
  - Asymmetric Access Transition은 전환이 끝난 뒤 다시 보낸다.

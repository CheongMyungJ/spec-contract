# 예약: 등록, 접근 제한, 해제와 빼앗기

여러 호스트가 공유 네임스페이스의 접근을 조정하는 기능이다. [8.8] 규격대로 구현한다. `[제품]`

| 문서 | 내용 |
|---|---|
| 이 문서 | 지원 보고, Host Identifier, 예약의 종류와 접근 제한, 등록과 예약의 상태 변화, 전원과 리셋 |
| [reservation-commands.md](reservation-commands.md) | Reservation Register, Acquire, Release, Report의 필드와 검사 |
| [reservation-write-wait.md](reservation-write-wait.md) | 등록을 놓거나 새 예약을 걸기 전에 먼저 보낸 쓰기 기다리기 |
| [reservation-notification.md](reservation-notification.md) | 알림 로그(LID 80h), 알림을 만드는 순서, 마스크, 비동기 이벤트 |
| [reservation-ignore-key-log.md](reservation-ignore-key-log.md) | key 확인 없이(IEKEY=1) 등록을 바꾼 호스트의 기록(로그 C7h) |
| [reservation-conflict-limit.md](reservation-conflict-limit.md) | 되풀이되는 예약 충돌의 오류 로그 제한과 네임스페이스마다의 횟수(로그 D5h의 뒷부분) |

## 지원 보고

`[제품]` 모든 I/O 컨트롤러가 예약을 똑같이 지원한다. [8.8]

| 대상 | 값 |
|---|---|
| ONCS 비트 5 | 1 |
| Identify Namespace의 RESCAP(바이트 31) | FFh `[결정]`. 모든 네임스페이스가 PTPL과 여섯 종류를 모두 지원한다. 비트 7은 1.3 이후의 Ignore Existing Key 정의를 쓴다는 뜻이며 반드시 1이다 [Figure 249] |
| Reservation Report, Register, Acquire, Release 명령 | 지원. ONCS 비트 5가 1이면 네 가지 모두 필수이다 [5.15.2.2, 8.8] |
| FID 81h, 82h, 83h, 로그 80h, Reservation Log Page Available 이벤트 | 지원. 모두 필수이다 [5.21.1.27, 8.8] |
| CTRATT 비트 0 | 1 `[결정]`. 128비트 Host Identifier를 지원한다 |

- `[결정]` 관리 전용 컨트롤러는 지원하지 않는다. I/O 명령과 로그 80h가 [금지](controller-types.md)이기 때문이다. ONCS 비트 5는 0이고 FID 81h~83h는 지원하지 않는 Feature이다. 접근 제한에서는 언제나 등록하지 않은 호스트로 본다.
  - 제품 담당자가 규격대로 하도록 정했다(2026-12-27). 규격은 모든 컨트롤러가 예약을 똑같이 지원하게 하면서도 [8.8], 관리 전용 컨트롤러에는 I/O 명령과 로그 80h를 금지한다. [7.1.2, Figure 433] `[결정]` 금지를 지키고, "똑같이 지원"은 예약 명령을 받을 수 있는 I/O 컨트롤러 전부에 적용한다. 부 컨트롤러도 넣는다.
- 규격은 네임스페이스마다 지원이 달라도 되게 한다. [8.8] 우리 제품은 모든 네임스페이스가 똑같이 지원한다. 예약을 지원하는 네임스페이스는 RESCAP이 0이 아니고, PTPL 상태를 지원하고, [등록 자원](#용어)을 갖춰야 한다. [8.8]

## 용어

| 용어 | 뜻 |
|---|---|
| 호스트 | [Host Identifier](#host-identifier-fid-81h)로 구별한다. 0h가 아닌 같은 값을 쓰는 컨트롤러는 같은 호스트의 것이다 |
| 등록자(registrant) | 네임스페이스에 reservation key를 등록한 호스트. 한 컨트롤러에서 등록하면 그 호스트의 모든 컨트롤러에서 등록자이다 |
| 예약 보유자(holder) | 예약을 가진 등록자. All Registrants 종류이면 **모든 등록자**가 보유자이다. 나중에 등록한 호스트도 같다 `[결정]` |
| 등록하지 않은 호스트 | 등록자가 아닌 호스트 |

- 네임스페이스 하나에 예약은 하나뿐이다. [8.8.5]
- 등록과 예약은 네임스페이스마다 NVM subsystem 전체에 하나의 상태로 둔다. 어느 컨트롤러에서 바꾸든 다른 컨트롤러에 바로 적용한다. 아래의 상태 변화는 모두 원자적으로 한다. 중간 상태가 다른 컨트롤러에 보이면 안 된다. `[결정]`
- 서로 다른 호스트가 같은 key를 써도 된다. [8.8.2]
- `[결정]` 모든 I/O 컨트롤러가 저마다 다른 호스트여도 등록할 수 있게 자원을 둔다. 등록이 자원 부족으로 실패하면 안 된다. [8.8] 연결된 컨트롤러가 없는 등록자가 남아 있어도 같다. 네임스페이스마다 등록자를 컨트롤러 수보다 넉넉히 담고, 그래도 모자라면 연결된 컨트롤러가 없는, 보유자가 아닌 등록자 가운데 가장 오래된 것을 지운다.

## Host Identifier (FID 81h)

[5.21.1.26] 컨트롤러마다 있다. CDW11 비트 0이 EXHID이다. 값은 데이터 버퍼로 받고, Get Features도 같은 형식으로 반환한다.

| EXHID | 데이터 |
|---|---|
| 0 | 64비트. 8바이트 |
| 1 | 128비트. 16바이트 |

- NVM subsystem의 다른 컨트롤러가 **0h가 아닌, 크기가 다른** Host Identifier를 이미 쓰고 있으면 Host Identifier Inconsistent Format으로 중단하고 바꾸지 않는다. [Figure 321]
- 우리 제품은 두 크기를 모두 지원한다. 지원하지 않는 크기가 있는 컨트롤러이면 그 크기의 요청을 Invalid Field in Command로 중단해야 한다. [Figure 321] 관리 전용 컨트롤러는 Feature 자체를 지원하지 않으므로 같은 상태로 중단한다.
- `[제품]` **다른 값으로 바뀌면 그 컨트롤러의 아직 읽지 않은 [예약 알림 로그를 모두 버린다](reservation-notification.md#host-identifier가-바뀔-때).**
- **0h가 아닌 다른 컨트롤러와 같은 값으로 바뀌면 공유 네임스페이스의 Directive 켜짐 상태가 [그 호스트의 것과 같아져야 한다](directives.md#켜짐-상태).** [9.2.2.1]
- 언제든 바꿀 수 있다. 바꾸면 그 컨트롤러는 새 호스트의 것이 된다. 옛 호스트의 등록과 예약은 그대로 남는다. [5.21.1.26.1] `[결정]` 이미 처리하기 시작한 명령에는 영향을 주지 않는다.
- 0h도 유효한 값이다. **0h인 컨트롤러끼리는 서로 다른 호스트이다.** 0h인 호스트의 등록과 예약은 그 컨트롤러의 Controller Level Reset에서 없어진다. [5.21.1.26.1]
- 저장할 수 없다. 기본값은 64비트 0h이고, Controller Level Reset 뒤에 기본값으로 돌아간다. `[결정]` 호스트는 리셋할 때마다 다시 설정해야 자기 등록을 되찾는다.
- `[결정]` 크기가 다른 Host Identifier는 앞부분이 같아도 다른 호스트로 본다.

### NVMe over Fabrics

우리 제품은 [NVMe over PCIe](command-format.md)이므로 해당하지 않는다. Fabrics를 지원하게 되면 다음을 모두 지켜야 한다. [5.21.1.26, 5.21.1.26.2]

- 이 Feature는 필수이고 128비트만 쓴다. EXHID=0이면 Invalid Field in Command로 중단한다.
- 값은 Fabrics Connect 명령에서 0h가 아닌 값으로 정하고, 그 뒤로 바꾸지 않는다. Set Features는 Command Sequence Error로 중단하고, Get Features는 Connect 명령에서 정한 값을 반환한다.

## Reservation Persistence (FID 83h)

[5.21.1.28] 네임스페이스마다 있다. CDW11 비트 0이 PTPL이고 Get Features는 같은 형식으로 CQE Dword 0에 반환한다.

| PTPL | 전원이 끊겼다 켜졌을 때 |
|---|---|
| 0 | 예약을 풀고 등록을 모두 지운다 |
| 1 | 예약과 등록을 유지한다 |

- Reservation Register의 [CPTPL](reservation-commands.md#reservation-register-0dh)로도 바뀐다. 두 방법이 바꾸는 상태는 하나이다. [6.11, 8.8.3]
- 이 Feature는 저장할 수 없다(saveable이 아님). `[결정]` 규격의 권장이다. 저장할 수 있게 바꾸면 호스트가 현재 값과 저장된 값을 같게 두는 것이 권장된다. [5.21.1.28] 그래도 현재 값은 전원을 껐다 켜거나 리셋해도 유지한다. [Figure 276] `[결정]` 새로 만든 네임스페이스의 값은 0이다.
- NSID=FFFFFFFFh인 Set Features는 연결된 모든 네임스페이스에 적용한다. Get Features에서는 Invalid Field in Command로 중단한다. [5.21.1.28]
- `[결정]` PTPL이 1일 때 등록, 예약, GEN의 변화와 PTPL 자체의 변화는 비휘발성으로 저장한 뒤 CQE를 올린다. 저장하는 도중에 전원이 끊기면 명령 하나의 변화가 전부 적용되었거나 전혀 적용되지 않은 상태로 켜진다.
- `[결정]` 저장하지 못하면 명령을 Internal Error로 중단하고 등록, 예약, PTPL, GEN을 모두 바꾸지 않는다. 저장이 끝나기 전에 새 상태를 다른 컨트롤러에 적용하지 않는다. [매체 문제로 쓰기를 막은](media-write-block.md) 동안에도 저장할 수 있게 자리를 미리 잡아 둔다.

## 예약의 종류와 접근 제한

RTYPE 값 [Figure 384]

| 값 | 종류 | 줄임 | 보유자 |
|---|---|---|---|
| 1h | Write Exclusive | WE | 하나 |
| 2h | Exclusive Access | EA | 하나 |
| 3h | Write Exclusive - Registrants Only | WE-RO | 하나 |
| 4h | Exclusive Access - Registrants Only | EA-RO | 하나 |
| 5h | Write Exclusive - All Registrants | WE-AR | 모든 등록자 |
| 6h | Exclusive Access - All Registrants | EA-AR | 모든 등록자 |

0h와 7h~FFh는 예약 값이다.

예약이 있을 때 권한이 없는 명령은 **Reservation Conflict**로 중단한다. [8.8] 보유자의 읽기와 쓰기는 언제나 허용한다. 예약이 없으면 제한하지 않는다.

보유자가 아닌 호스트의 명령 [Figure 465, 466] (O 허용, X Reservation Conflict)

| 명령 | WE 미등록 | WE 등록 | EA 미등록 | EA 등록 | WE-RO, WE-AR 미등록 | WE-RO, WE-AR 등록 | EA-RO, EA-AR 미등록 | EA-RO, EA-AR 등록 |
|---|---|---|---|---|---|---|---|---|
| **읽기**: Compare, Read, Verify, Security Receive | O | O | X | X | O | O | X | O |
| **쓰기**: Dataset Management, Flush, Format NVM, Namespace Attachment, Namespace Management, Sanitize, Security Send, Write, Write Uncorrectable, Write Zeroes | X | X | X | X | X | O | X | O |
| Reservation Acquire의 Acquire | X | X | X | X | X | X | X | X |
| Reservation Acquire의 Preempt, Preempt and Abort, Reservation Release | X | O | X | O | X | O | X | O |
| 나머지(Reservation Register, Reservation Report, Identify 등) | O | O | O | O | O | O | O | O |

- 이미 보유자인 호스트의 Acquire는 [따로 정한다](reservation-commands.md#acquire). WE-AR과 EA-AR의 등록자는 모두 보유자이므로 그것을 따른다.
- 공급사 고유 명령은 [전송 방향으로 나눈다](#공급사-고유-명령). `[제품]`
- 쓰기에는 AD=0인 Dataset Management와 Flush도 들어간다. [Figure 466]
- **여러 네임스페이스에 영향을 주는 명령**(NSID=FFFFFFFFh인 Flush, 삭제, FNA에 따라 전체에 적용되는 Format NVM, 그리고 Sanitize)은 영향받는 네임스페이스 가운데 하나라도 권한이 없으면 전체를 중단한다. [8.8] 아무 네임스페이스도 바꾸지 않는다. `[결정]`
- Security Send와 Security Receive는 NSID가 0h이면(예: [RPMB](rpmb.md)) 제한하지 않는다. `[결정]`
- Namespace Management의 생성은 영향받는 기존 네임스페이스가 없으므로 제한하지 않는다. `[결정]`
- 관리 전용 컨트롤러로 온 Format NVM, Sanitize, Namespace Management의 삭제, Namespace Attachment는 [대상에 예약이 있으면](#지원-보고) 중단된다. `[결정]`

### 공급사 고유 명령

`[제품]` 규격은 공급사 고유 명령의 처리를 구현에 맡긴다. [Figure 466] 예약이 걸린 네임스페이스에 오면 opcode 비트 1:0의 [전송 방향](command-common.md#데이터-전송)만 보고 위 표의 읽기나 쓰기로 판단한다. 데이터를 전송하지 않는 명령도 매체를 바꿀 수 있다.

| 비트 1:0 | 방향 | 판단 |
|---|---|---|
| 10b | 컨트롤러 → 호스트 | Read와 같음 |
| 00b | 없음 | Write와 같음 |
| 01b | 호스트 → 컨트롤러 | Write와 같음 |
| 11b | 양방향 | Write와 같음 `[결정]`. 읽기 방향으로만 전송하는 명령이 아니다 |

- 명령이 실제로 하는 일로 판단하지 않는다. 예전에는 데이터를 읽으면 읽기, 바꾸면 쓰기로 보았으나 바뀌었다.
- I/O 명령과 Admin 명령에 모두 적용한다. `[결정]` NSID를 지정하지 않아도 예약이 걸린 네임스페이스에 영향을 주는 명령은 [여러 네임스페이스에 영향을 주는 명령](#예약의-종류와-접근-제한)으로 다룬다. 어느 네임스페이스에도 영향을 주지 않으면 제한하지 않는다.
- [공장 진단 명령](factory-diagnostics.md)은 D6h만 Read처럼, D4h, D5h, D7h는 Write처럼 판단한다. `[결정]` I/O를 처리한 뒤 막는 조건을 먼저 검사한다.
- `[결정]` 매체를 바꾸는 공급사 고유 명령을 새로 만들 때는 읽기 방향의 opcode를 쓰지 않는다. WE 예약에서 막히지 않기 때문이다.

### 검사하는 때

`[결정]`

- 명령을 처리하기 시작할 때의 상태로 한 번 판단한다. I/O를 기다리는 Format NVM과 Sanitize만 아래와 같이 한 번 더 판단한다. 그 뒤에 예약이 바뀌어도 이미 시작한 명령은 그대로 마친다. [Preempt and Abort](reservation-commands.md#preempt-and-abort)만 예외이다.
- 등록 해제나 Acquire가 먼저 온 쓰기를 기다리는 동안 [붙들어 둔 쓰기](reservation-write-wait.md#나중에-온-쓰기)는 풀 때의 상태로 판단한다.
- [Format NVM](format-nvm.md#시작-직전의-예약-검사)과 [Sanitize](sanitize-command.md#시작-직전의-예약-검사)는 남은 I/O를 기다린 뒤, 데이터를 지우기 직전에 권한을 다시 검사한다. 기다리는 사이 다른 호스트가 얻은 예약을 무시하고 데이터를 지우지 않게 한다. 두 번 모두 명령을 처리하기 시작할 때의 호스트를 기준으로 한다.
- 예약 상태를 바꾸는 명령의 CQE를 올린 뒤에 제출된 명령에는 어느 컨트롤러에서든 새 상태를 적용한다.
- 순서는 I/O 명령이면 [검사 순서](command-common.md#검사-순서)를, Sanitize이면 [거절 순서](sanitize-command.md#거절-조건과-순서)를 따른다. 나머지 Admin 명령은 쓰기 보호와 같은 자리에서, 쓰기 보호보다 먼저 검사한다.
- Compare and Write 결합 명령에서 Compare가 허용되고 Write가 막히면(예: WE의 등록하지 않은 호스트) 비교는 한다. 일치하면 Compare는 성공, Write는 Reservation Conflict이다. Compare도 막히면 Compare는 Reservation Conflict, Write는 Command Aborted due to Failed Fused Command이다. [쓰기 보호](write-protection-commands.md#compare-and-write-결합-명령)와 같은 방식이다.
- Reservation Conflict로 중단할 때 DNR은 1로 둔다. 예약이 바뀌기 전에는 다시 보내도 같다. 되풀이되는 충돌은 [오류 로그에 매번 남기지 않는다](reservation-conflict-limit.md). `[제품]`

## 예약이 풀리는 때

| 일 | 예약 | 등록 | 알림 |
|---|---|---|---|
| 보유자가 [Release](reservation-commands.md#reservation-release-15h) | 풀린다 | 유지 | WE, EA가 **아니면** 다른 등록자에게 Reservation Released [8.8.6] |
| [Clear](reservation-commands.md#reservation-release-15h) | 풀린다 | 모두 지움 | 지워진 다른 등록자에게 Reservation Preempted [8.8.8] |
| 보유자가 [등록 해제](reservation-commands.md#reservation-register-0dh). WE-AR, EA-AR이면 마지막 등록자일 때만 | 풀린다 | 그 호스트만 지움 | WE-RO, EA-RO이면 다른 등록자에게 Reservation Released [8.8.4] |
| [Preempt](reservation-commands.md#preempt)로 예약을 빼앗음 | 명령을 보낸 호스트의 새 예약으로 바뀐다 | key가 맞는 것을 지움 | 지워진 다른 등록자에게 Registration Preempted. 종류가 바뀌었으면 남은 다른 등록자에게 Reservation Released [8.8.7] |
| Preempt로 등록만 지움 | 유지 | key가 맞는 것을 지움 | 지워진 다른 등록자에게 Registration Preempted |
| PTPL=0에서 전원이 끊겼다 켜짐 | 풀린다 | 모두 지움 | 없음 `[결정]` |
| Host Identifier가 0h인 호스트의 컨트롤러에 Controller Level Reset [5.21.1.26.1] | 그 호스트가 보유자이면 풀린다. WE-AR, EA-AR이면 마지막 등록자일 때만 | 그 호스트만 지움 | 없음 `[결정]` |
| 네임스페이스 삭제 | 없어진다 `[결정]` | 모두 지움 | 없음 `[결정]` |

- 알림은 해당하는 호스트의 **모든 컨트롤러**에 생긴다. **명령을 보낸 호스트의 컨트롤러에는 생기지 않는다.** 네임스페이스가 연결되지 않은 컨트롤러와 [마스크한](reservation-notification.md#마스크) 컨트롤러에는 만들지 않는다. [5.14.1.16.1, 8.8.1]
- 알림을 받을 호스트는 상태를 바꾸기 전의 등록으로 정한다. `[결정]`
- Registration Preempted와 Reservation Preempted는 명령의 CQE보다 먼저, Reservation Released는 CQE 뒤에 [만든다](reservation-notification.md#만드는-순서). `[제품]`
- 등록 해제는 그 호스트가 먼저 보낸 쓰기가 [끝난 뒤](reservation-write-wait.md)에 적용한다. `[제품]`

## 전원, 리셋과 다른 명령

- **예약과 등록은 전원이 유지되는 모든 Controller Level Reset과 NVM Subsystem Reset에서 유지한다.** [8.8.3] Host Identifier가 0h인 호스트의 것만 그 컨트롤러의 리셋에서 지운다.
- 전원 차단에서는 [PTPL](#reservation-persistence-fid-83h)을 따른다. Host Identifier가 0h인 호스트의 것은 PTPL이 1이어도 지운다. [5.21.1.26.1]
- `[결정]` 유지한 상태는 RDY를 1로 올리기 전에 준비한다. 막아야 할 쓰기를 받아들이면 안 된다.
- `[결정]` 셧다운 알림, 펌웨어 갱신(전원이 유지될 때), Format NVM, sanitize로는 예약과 등록을 바꾸지 않는다. 네임스페이스를 컨트롤러에서 분리해도 호스트의 등록은 남는다.

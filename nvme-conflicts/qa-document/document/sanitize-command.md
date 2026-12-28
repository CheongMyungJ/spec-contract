# Sanitize 명령의 접수, 거절, 시작

Sanitize 명령을 받아 거절하거나 시작할 때까지를 다룬다. 시작한 뒤의 동작, 다른 명령의 제한, 실패와 회복은 [sanitize-operation.md](sanitize-operation.md)에 있다.

- sanitize의 범위는 NVM subsystem 전체이다. 이 문서의 상태와 조건은 모두 subsystem 단위로 판단한다. 명령을 받은 컨트롤러만 보고 판단하면 안 된다. [5.24, 8.15]
- 완료되면 상태를 담은 CQE를 Admin Completion Queue에 올린다. [5.24.1]

## 명령 필드

Command Dword 10 [5.24]

| 비트 | 필드 | 동작 |
|---|---|---|
| 31:10 | 예약 | 0이 아니면 Invalid Field in Command로 중단 `[제품]` |
| 09 | No-Deallocate After Sanitize | [해제 여부](sanitize-operation.md#해제-여부)를 따른다. SANACT=001b이면 무시한다 |
| 08 | OIPBP | 1이면 pass마다 Overwrite Pattern을 반전하고, 0이면 반전하지 않는다. SANACT=011b가 아니면 무시한다 |
| 07:04 | OWPASS | Overwrite 횟수. 0h는 16회이다. SANACT=011b가 아니면 무시한다 |
| 03 | AUSE | 1이면 unrestricted completion mode, 0이면 restricted completion mode. SANACT=001b이면 무시한다 |
| 02:00 | SANACT | 아래 표 |

Command Dword 11의 비트 31:00은 OVRPAT(32비트 Overwrite Pattern)이다. SANACT=011b가 아니면 무시한다. [5.24]

| SANACT | 동작 |
|---|---|
| 001b | Exit Failure Mode |
| 010b | Block Erase 시작 |
| 011b | Overwrite 시작 |
| 100b | Crypto Erase 시작. 지원하지 않으므로 Invalid Field in Command로 중단 [5.24] |
| 000b, 101b~111b | 예약. Invalid Field in Command로 중단 [4.6.1.2.1] |

이 문서에서 "시작 명령"은 SANACT가 010b, 011b, 100b인 Sanitize 명령이다.

## 지원 기능

`[결정]` 우리 제품은 다음과 같이 지원한다.

| 항목 | 지원 | 이유 |
|---|---|---|
| Block Erase | 지원 | 매체를 직접 지우는 기본 방법 |
| Overwrite | 지원 | OIPBP, OWPASS, OVRPAT에 관한 규격 문장이 구현 대상이다. 여러 번 덮어쓰면 매체 수명이 줄 수 있다 [8.15] |
| Crypto Erase | 지원하지 않음 | 매체 전체를 암호화하는 하드웨어가 있어야 한다. 데이터를 암호화하는 구성이어도 [지원하지 않는다](format-nvm.md#암호화-지원) |
| No-Deallocate After Sanitize | 지원 | 호스트가 해제하지 말라고 하면 지킨다 |
| Sanitize Config 기능(FID 17h) | [지원하지 않음](#sanitize-config를-지원하게-되면-fid-17h) | NDI=0이면 아무 효과가 없는 선택 기능이다 [5.21.1.23] |
| CMB 안의 Admin Queue로 들어온 Sanitize | 지원하지 않음 | sanitize가 CMB의 내용을 바꾸기 때문이다 |

따라서 SANICAP은 80000006h로 보고한다.

- 모든 컨트롤러가 같은 종류를 지원하고 같은 SANICAP을 보고한다. Exit Failure Mode는 반드시 지원한다. [8.15]

SANICAP(Identify Controller의 바이트 331:328) [5.15.2.2]

| 비트 | 필드 | 값 | 의미 |
|---|---|---|---|
| 31:30 | NODMMAS | 10b | No-Deallocate After Sanitize=1인 sanitize가 성공하면 매체를 추가로 바꾼다. [해제 여부](sanitize-operation.md#해제-여부) 참고 |
| 29 | NDI | 0 | No-Deallocate After Sanitize를 지킨다 |
| 28:03 | 예약 | 0h | |
| 02 | OWS | 1 | Overwrite 지원 |
| 01 | BES | 1 | Block Erase 지원 |
| 00 | CES | 0 | Crypto Erase 지원하지 않음 |

## 거절 조건과 순서

Sanitize 명령을 받은 시점의 상태로 판단한다. 예약만 [시작 직전에](#시작-직전의-예약-검사) 한 번 더 검사한다. 아래를 위에서부터 검사해 처음 해당하는 상태로 중단한다.

| 순서 | 조건 | 시작 명령 | Exit Failure Mode | 상태 |
|---|---|---|---|---|
| 1 | sanitize가 진행 중 | 적용 | 적용 | Sanitize In Progress [8.15.1] |
| 2 | 명령을 받은 컨트롤러의 Admin Submission Queue나 Admin Completion Queue가 CMB에 있음 | 적용 | 적용 | Command Not Supported for Queue in CMB [5.24] |
| 3 | NSID가 0h가 아님([NSID를 쓰지 않는 명령](command-format.md#nsid를-쓰지-않는-명령)), PSDT가 00b가 아님 | 적용 | 적용 | Invalid Field in Command [4.2] |
| 3 | [예약된 비트](reserved-fields.md#검사하는-비트)가 0이 아님 | 적용 | 적용 | Invalid Field in Command `[제품]` |
| 3 | SANACT가 예약 값이거나 지원하지 않는 종류(100b) | 적용 | - | Invalid Field in Command [5.24] |
| 4 | restricted completion mode의 sanitize가 실패했고 아직 회복되지 않음 | AUSE=1일 때만 적용 | 적용 | Sanitize Failed [5.24] |
| 4 | 명령을 받은 컨트롤러의 호스트가 쓸 권한이 없는 [예약](reservation.md#예약의-종류와-접근-제한)이 어느 네임스페이스에든 있음. 위의 조건보다 나중에 검사한다 `[결정]` | 적용 | 적용 | Reservation Conflict [8.8.3] |
| 5 | 쓰기 보호된 네임스페이스가 하나라도 있음 | 적용 | - | Namespace is Write Protected [5.24.1, 8.19.1.1] |
| 6 | PMR이 하나라도 켜져 있음 | 적용 | 적용 | Sanitize Prohibited While Persistent Memory Region is Enabled [5.24] |
| 7 | 리셋이 필요한 펌웨어 활성화가 대기 중 | 적용 | 적용 | [아래](#펌웨어-활성화-대기-중의-상태)를 따름 [5.24] |
| 8 | Composite Temperature ≥ WCTEMP | 적용 | - | 공급사 고유 코드 C5h(SCT 1h) `[제품]` |
| 9 | 전원 차단 뒤의 [위치 정보 복구](power-loss-recovery.md)가 진행 중 | 적용 | - | Namespace Not Ready. DNR=0 `[결정]` |

- `[제품]` 5~8의 순서는 제품 규칙이다. 푸는 데 오래 걸리는 이유부터 알려서 호스트가 리셋만 되풀이하지 않게 한다. 규격은 순서를 정하지 않는다.
- `[결정]` 9는 호스트가 할 일 없이 기다리면 풀리므로 마지막에 검사한다. 네임스페이스를 지정하지 않는 명령이지만, 저장된 데이터에 아직 접근할 수 없다는 이유가 같아 같은 상태를 쓴다.
- `[결정]` 1~4를 5~9보다 먼저 검사한다. 명령 자체가 잘못되었거나 현재 sanitize 상태에서 허용되지 않으면, 5~9의 이유를 풀어도 성공할 수 없기 때문이다.
- `[결정]` 예약 충돌도 4에 둔다. 권한이 없는 호스트에는 드라이브의 다른 상태를 풀게 하기 전에 권한부터 얻게 한다.
- `[결정]` Exit Failure Mode에는 5와 8을 적용하지 않는다. 매체를 바꾸지도, sanitize를 시작하지도 않기 때문이다.
- `[제품]` 실패한 sanitize가 없을 때의 Exit Failure Mode도 6과 7에 해당하면 중단한다. 5.24절은 이 명령을 성공으로 끝내라는 문장과, PMR이 켜져 있거나 펌웨어 활성화가 대기 중이면 모든(any) Sanitize 명령을 중단하라는 문장을 함께 두고 있다. 둘 중 중단하라는 쪽을 따른다.

### 조건의 판단 기준

- 쓰기 보호: 상태가 Write Protect, Write Protect Until Power Cycle, Permanent Write Protect 중 하나인 네임스페이스. 명령을 받은 컨트롤러에 연결되지 않은 네임스페이스도 본다. 상태의 정의는 [write-protection-state.md](write-protection-state.md#상태)에 있다. [8.19]
- SMART / Health Information 로그의 Critical Warning이 알리는 읽기 전용 상태 때문에 거절하지 않는다. [8.15]
- `[결정]` PMR: 어느 컨트롤러든 PMRCTL.EN=1이거나, EN을 0으로 바꿨지만 PMRSTS.NRDY가 아직 1이 되지 않았으면 켜진 것으로 본다. 다만 sanitize 제한 중이나 시작을 기다리는 동안 EN을 1로 쓴 것은 켜진 것으로 보지 않는다. 따라서 PMR을 끄고 [내용을 저장하는 중](pmr-operation.md#저장하는-중에-다시-켤-때)에는 거절하며, 저장이 끝나야 sanitize를 시작할 수 있다. [sanitize-operation.md](sanitize-operation.md#persistent-memory-region) 참고.

### 펌웨어 활성화 대기 중의 상태

대기 상태를 만든 Firmware Commit 명령의 결과에 따라 정한다. 규격은 권장(should)이지만 우리 제품은 그대로 따른다. `[결정]` [5.24]

| Firmware Commit의 결과 | Sanitize의 상태 |
|---|---|
| Firmware Activation Requires Controller Level Reset | 같은 상태 |
| Firmware Activation Requires Conventional Reset | 같은 상태 |
| Firmware Activation Requires NVM Subsystem Reset | 같은 상태 |
| 성공 또는 그 밖의 상태 | Firmware Activation Requires Controller Level Reset |

어느 컨트롤러로 들어온 Firmware Commit이든 해당한다. 펌웨어 슬롯을 모든 컨트롤러가 공유하기 때문이다. [5.11]

### 높은 온도

`[제품]` sanitize는 호스트가 도중에 멈출 수 없다. 뜨거운 상태에서 시작하면 보호 정지로 이어져 실패할 수 있으므로 시작하지 않는다. 시작한 뒤에 뜨거워지면 컨트롤러가 [스스로 멈췄다가 이어서 한다](sanitize-thermal-pause.md). `[제품]`

- SMART / Health Information 로그의 Composite Temperature와 Identify Controller의 WCTEMP를 비교한다. 같은 값이면 거절한다. 호스트가 바꿀 수 있는 Temperature Threshold 기능의 값이나 Critical Warning 비트로 판단하지 않는다.
- `[제품]` 온도 센서가 실패해 [여유를 더한](temperature-reporting.md#센서가-측정에-실패할-때) 종합 온도이면 그 값으로 비교한다.
- 규격과 다른 점: 8.15절은 컨트롤러가 SMART / Health Information 로그의 Critical Warning을 무시하고 요청된 sanitize를 완료하려고 시도한다고 설명한다. 높은 온도도 Critical Warning의 하나이지만, 제품 담당자가 이 차이를 알고 거절하기로 정했다(2026-12-27). [8.15]
- 온도는 Sanitize 명령을 받은 시점에 한 번만 판단한다. 그때 WCTEMP보다 낮았으면 I/O를 기다리는 사이 WCTEMP 이상이 되어도 그대로 시작한다.
- `[결정]` 모든 종류에 적용한다. 실패한 sanitize에서 회복하려는 시작 명령에도 적용하므로, 온도가 내려갈 때까지 회복이 미뤄진다.
- 상태는 SCT 1h(Command Specific Status), SC C5h이다.
- `[결정]` CQE의 DNR 비트는 0으로 둔다. 온도가 내려가면 같은 명령이 성공할 수 있기 때문이다.
- 이미 시작한 sanitize에는 적용하지 않는다. 전원을 껐다 켠 뒤 이어서 할 때도 온도를 이유로 중단하거나 C5h를 반환하지 않는다. [8.15] 다만 [멈추는 온도](sanitize-thermal-pause.md#멈추고-이어서-하는-온도)이면 식을 때까지 미룬다.

### 예

| 겹친 이유 | 반환할 상태 |
|---|---|
| 쓰기 보호, PMR, 펌웨어 | Namespace is Write Protected |
| 펌웨어(Conventional Reset 필요), 높은 온도 | Firmware Activation Requires Conventional Reset |
| Crypto Erase 요청, PMR | Invalid Field in Command |
| restricted 실패 상태에서 AUSE=1, 높은 온도 | Sanitize Failed |

## Sanitize Config를 지원하게 되면 (FID 17h)

`[결정]` 지금은 지원하지 않으며 Set Features와 Get Features를 [지원하지 않는 Feature](set-features.md#검사-순서)로 중단한다. NDI를 1로 바꾸거나 이 기능을 지원하게 되면 다음을 지킨다. [5.21.1.23] 범위는 NVM subsystem이고 CDW11 비트 0이 NODRM이다.

- 저장할 수 없으면 NODRM의 기본값은 0이다. 현재 값은 전원과 리셋을 거쳐 유지한다. [Figure 275]
- NDI=1일 때 No-Deallocate After Sanitize=1인 Sanitize의 처리는 다음과 같다. NDI=0이면 NODRM은 효과가 없다.

| NODRM | 처리 |
|---|---|
| 0 (No-Deallocate Error Response Mode) | Invalid Field in Command로 중단한다 |
| 1 (No-Deallocate Warning Response Mode) | 처리한다. 성공으로 끝나면 Sanitize Status의 비트 2:0을 100b로 한다 |

- Sanitize Operation Completed With Unexpected Deallocation 이벤트도 지원해야 한다. [5.2]

## 거절했을 때

Successful Completion이 아닌 상태로 완료하면 다음을 지킨다. [5.24, 8.15]

- sanitize를 시작하지 않는다.
- Sanitize Status 로그를 바꾸지 않는다.
- 사용자 데이터를 바꾸지 않는다.

## Exit Failure Mode

위의 거절 조건에 해당하지 않으면 다음과 같이 한다. 진행 중인 I/O를 기다리지 않는다.

| 상태 | 처리 |
|---|---|
| 가장 최근 sanitize가 실패하지 않았거나 이미 회복됨 | 성공으로 완료하고 다른 동작은 하지 않는다 [5.24] |
| unrestricted completion mode의 sanitize가 실패함 | [실패 상태에서 회복](sanitize-operation.md#실패와-회복)하고 성공으로 완료한다 [5.24] |

## 시작 전에 I/O 기다리기

`[제품]` 다른 컨트롤러의 호스트가 하던 작업을 되도록 정상으로 마치게 해서 오류 처리를 줄인다.

- 시작 명령이 거절 조건에 해당하지 않으면, 이미 가져온 I/O 명령이 끝날 때까지 시작을 미룬다. 남은 명령이 없으면 바로 시작한다.
- 대상은 NVM subsystem의 모든 컨트롤러가 I/O Submission Queue에서 가져왔고 아직 CQE를 올리지 않은 명령이다. 모아 둔 Flush와 차례를 기다리는 결합 명령도 포함한다.
- `[결정]` 결합 명령의 첫 명령만 가져온 상태라면, 이미 제출된 둘째 명령은 예외로 가져와서 함께 마친다. [잘못된 Doorbell 값으로 멈춘 큐](invalid-doorbell.md#이미-가져온-명령)에서는 가져오지 않는다.
- Admin 명령, 백그라운드 복구, 미리 읽기, CQE를 올린 뒤 남은 내부 할당 해제는 기다리지 않는다. 예외로, 이미 비휘발성으로 저장하기 시작한 네임스페이스 생성, 삭제, 연결은 [Sanitize 명령을 검사하기 전에](#기다리는-동안-상황이-바뀌면) 마친다. `[결정]`
- 기다리는 동안 sanitize는 아직 진행 중이 아니다. Sanitize 명령의 CQE를 올리지 않고, Sanitize Status 로그를 바꾸지 않으며, 다른 명령을 Sanitize In Progress로 중단하지 않는다.
- 기다리는 동안 모든 컨트롤러는 새 I/O 명령을 I/O Submission Queue에서 가져오지 않는다. 큐에 있던 명령은 sanitize가 시작된 뒤 가져와 [명령 제한](sanitize-operation.md#진행-중과-실패-상태의-명령-제한)에 따라 처리한다.
- `[제품]` 최대 750 ms까지만 기다린다. `[결정]` 시간은 거절 조건을 통과해 기다리기 시작한 때부터 잰다.
- 그 전에 명령이 모두 끝나면 750 ms를 채우지 않고 바로 시작한다.
- `[결정]` 어느 경우든 시작 직전에 [예약을 다시 검사한다](#시작-직전의-예약-검사).
- 750 ms가 지나면 명령이 남아 있어도 sanitize를 시작한다. 남은 Flush는 [flush.md](flush.md)를 따르고, 그 밖의 I/O 명령은 Sanitize In Progress로 중단한다. [5.24, 8.15.1]
- `[결정]` 남은 명령이 결합 명령이면 아직 CQE를 올리지 않은 Compare와 Write를 모두 Sanitize In Progress로 중단한다.

| 상황 | 결과 |
|---|---|
| 남은 I/O가 200 ms 만에 모두 끝남 | 200 ms에 시작 |
| Read 하나가 750 ms가 지나도 끝나지 않음 | 750 ms에 시작하고 그 Read는 Sanitize In Progress로 중단 |
| 기다리는 사이 다른 호스트가 Exclusive Access 예약을 얻음 | 시작하지 않고 Reservation Conflict로 중단 |
| 받을 때 WCTEMP보다 낮았고 300 ms 뒤 WCTEMP를 넘음 | 거절하지 않고, 기다린 뒤 시작 |

### 시작 직전의 예약 검사

`[결정]` 이미 가져온 예약 명령은 기다리는 사이에도 처리되므로, 다른 호스트가 예약을 얻을 수 있다. 새 보유자의 데이터를 지우지 않게 한다.

- 기다린 뒤 시작하기 직전에 모든 네임스페이스의 [예약 권한](reservation.md#예약의-종류와-접근-제한)을 한 번 더 검사한다. 기다리지 않았으면 다시 검사하지 않아도 된다.
- 하나라도 권한이 없으면 Reservation Conflict로 중단하고 [거절했을 때](#거절했을-때)의 규칙을 지킨다. 750 ms가 지나 남아 있던 I/O 명령도 중단하지 않고 평소대로 처리한다.
- 이 검사와 sanitize의 시작 사이에 예약이 바뀌지 않게 한다. 시작한 뒤에는 상태를 아직 바꾸지 않은 예약 명령을 Sanitize In Progress로 중단한다.

### 기다리는 동안 상황이 바뀌면

- `[결정]` 명령을 받은 시점에 거절 조건을 통과했으면 [예약](#시작-직전의-예약-검사)을 뺀 나머지 조건은 시작 직전에 다시 검사하지 않는다.
- `[결정]` 대신 기다리는 동안 쓰기 보호, PMR, 펌웨어 활성화 대기 상태가 새로 생기지 않게 막는다. 규격은 이런 상태에서 sanitize를 시작하지 못하게 하므로, 다시 검사하지 않으면서 규격을 지키려면 상태가 바뀌지 않아야 한다. [5.24, 8.19.1.1] 어느 컨트롤러로 들어오든 다음과 같이 한다.

| 들어온 요청 | 기다리는 동안 | sanitize가 시작되면 |
|---|---|---|
| Set Features로 네임스페이스의 쓰기 보호 상태 변경 | 적용하지 않고 완료를 미룬다 | Sanitize In Progress로 중단 |
| 펌웨어를 활성화하는 Firmware Commit(CA=001b, 010b, 011b) | 활성화나 활성화 예약을 하지 않고 완료를 미룬다 | Sanitize In Progress로 중단. 활성화 대기 상태를 남기지 않는다 |
| Namespace Management, Namespace Attachment | 시작하지 않고 완료를 미룬다. 이미 I/O를 기다리던 분리도 적용하지 않는다 | Sanitize In Progress로 중단. 아무것도 바꾸지 않는다 |
| Format NVM. 남은 I/O를 기다리던 것도 같다 | 포맷을 시작하지 않고 완료를 미룬다. 기다리던 것은 [한도](format-nvm.md#시작-전에-io-기다리기)가 지나면 Command Sequence Error로 중단한다. 이미 시작한 포맷은 계속한다 | Sanitize In Progress로 중단. 시작하지 않은 포맷은 아무것도 바꾸지 않고, 시작한 포맷은 [그만둔다](format-progress.md#0h로-바꾸는-때) |
| PMRCTL.EN을 1로 쓰기 | PMRSTS.NRDY를 0으로 바꾸지 않는다 | [PMR 제한](sanitize-operation.md#persistent-memory-region)을 따름 |

- `[결정]` Sanitize 명령을 받았을 때 이미 처리 중이던 위의 Admin 명령에도 똑같이 적용한다. 아직 끝나지 않은 명령은 거절 조건으로 보지 않는다. 다만 쓰기 보호 상태가 이미 적용되었으면 Set Features의 CQE를 올리기 전이라도 보호된 것으로 보고 거절한다. 네임스페이스 [삭제가 이미 확정되었으면](namespace-management.md#sanitize와-겹칠-때) 삭제를 완료한 다음 Sanitize 명령을 검사한다. 생성이나 연결을 비휘발성으로 저장하기 시작했을 때도 저장과 완료를 마친 다음 검사한다.
- `[제품]` 쓰기 보호로 바꾸는 Set Features 때문에 미룬 쓰기가 있어도 먼저 풀지 않는다. Set Features가 완료될 때까지 계속 미룬다. 이미 가져온 것이면 남은 명령으로 보고 최대 750 ms까지 기다린 뒤 sanitize를 시작하며, 그때 Set Features와 미룬 쓰기를 모두 Sanitize In Progress로 중단한다. [write-protection-state.md](write-protection-state.md#전환-중에-생기는-일) 참고.
- `[결정]` 기다리던 Sanitize 명령이 시작되지 않고 끝나거나 없어지면([예약 충돌](#시작-직전의-예약-검사), 아래의 Abort, 리셋, 셧다운) 미뤄 둔 명령과 PMR 켜기를 정상 처리하고, I/O 명령도 다시 가져온다.
- `[결정]` Sanitize 명령이 왔을 때 이미 [펌웨어 활성화를 호스트에 알렸으면](firmware-update.md#멈추기-전에-알리고-기다리기) 활성화가 끝난 뒤 Sanitize 명령을 검사한다.
- `[결정]` 다른 Sanitize 명령이 들어오면 앞의 명령이 시작되거나 없어질 때까지 처리를 미룬다. 앞의 명령이 시작되면 뒤의 명령은 Sanitize In Progress로 중단한다. 앞의 명령이 시작되지 않고 없어지면 그때의 상태(온도 포함)로 뒤의 명령을 검사한다.
- `[결정]` Abort 명령이 기다리는 Sanitize 명령을 지정하면 시작하지 않고 Command Abort Requested로 완료한다. [5.1.1]
- `[결정]` Sanitize 명령을 받은 컨트롤러에 Controller Level Reset이 일어나거나 전원이 끊기면 그 명령은 없어지고 sanitize를 시작하지 않는다. 다른 컨트롤러가 리셋되면 그 컨트롤러의 명령은 더 기다리지 않는다.
- `[결정]` Sanitize 명령을 받은 컨트롤러가 셧다운 알림을 받으면 [shutdown.md](shutdown.md#남은-명령-처리하기-정상-셧다운)를 따른다. 정상 셧다운이면 그 컨트롤러가 남은 명령을 처리하는 동안 시작할 수 있다. 그때까지 시작하지 않았거나 급종료이면 시작하지 않고 CQE 없이 버린다.
- `[결정]` 다른 컨트롤러가 셧다운하면서 [버린 명령](shutdown.md#남은-명령-버리기)과 [Bus Master가 오래 꺼지거나](bus-master-disable.md#너무-오래-켜지지-않을-때) [Internal Error가 쌓여](internal-error-limit.md#cfs를-올린-뒤) CFS를 올리면서 버린 명령은 더 기다리지 않는다.

## 시작 순서

1. 거절 조건을 검사한다.
2. 이미 가져온 I/O 명령이 끝나기를 최대 750 ms 기다린다. 기다렸으면 [예약을 다시 검사한다](#시작-직전의-예약-검사).
3. sanitize를 시작하고 [시작할 때 할 일](sanitize-operation.md#시작할-때-할-일)을 한다.
4. Sanitize Status 로그를 갱신하고, [이어서 하는 데 필요한 상태](sanitize-resume.md#위치-저장)를 비휘발성으로 저장한다. 반드시 CQE보다 먼저 한다. [5.24.1]
5. Sanitize 명령을 Successful Completion으로 완료한다. sanitize 자체는 백그라운드로 진행하며, 명령의 완료는 sanitize가 끝났다는 뜻이 아니다. [5.24]

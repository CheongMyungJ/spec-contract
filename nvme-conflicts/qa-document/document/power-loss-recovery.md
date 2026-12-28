# 전원 차단 뒤의 위치 정보 복구

`[제품]` 갑자기 전원이 끊긴 뒤 다시 켜면 데이터 위치 정보(논리 블록이 매체의 어디에 있는지)를 다시 만들어야 한다. 오래 걸린다고 RDY를 계속 붙잡고 있으면 호스트가 활성화 실패로 보고 장치를 떼어 낸다. 그래서 정해진 시간이 지나면 RDY를 먼저 올리고, 남은 복구 동안의 I/O에는 Namespace Not Ready로 답한다.

이 문서에서 "복구"는 이 위치 정보 복구이다. 전원 차단이 아닌 이유(예: 내부 오류로 일어난 NVM Subsystem Reset)로 필요해진 경우에도 똑같이 한다. `[결정]` 약해진 블록을 되살리는 [백그라운드 복구](read-verify.md#백그라운드-복구)나 PMR의 [복원](pmr-operation.md#켜고-끄기)과는 다르다.

## 복구와 RDY

- `[결정]` 복구는 전원이 들어오는 즉시 시작한다. CC.EN이 1이 되기를 기다리지 않고, 다른 초기화나 보호 회로의 충전과 동시에 진행한다.
- 활성화할 때 RDY를 올리지 않고 복구를 기다리는 한도는 **T_recovery**이다. CAP.TO가 나타내는 시간의 절반(500 ms × CAP.TO ÷ 2)이며, CAP.TO가 3Ch이므로 15초이다. 고정값이 아니라 CAP.TO에서 계산한다. `[제품]`
- `[결정]` T_recovery는 활성화를 시작한 때부터 잰다. 리셋이 끝나기 전에 다시 켰다면 T_hold가 지난 뒤이다. 시간 배분은 [controller-enable-reset.md](controller-enable-reset.md#capto에-넣어야-하는-시간)에 있다.
- T_recovery 전에 복구가 끝나면 더 기다리지 않는다. 이때는 Namespace Not Ready가 나오지 않는다.
- `[결정]` 전원이 들어온 뒤 어느 컨트롤러에서든 T_recovery를 넘겨 RDY를 올린 적이 있으면, 같은 복구가 진행되는 동안의 다른 활성화에서는 복구를 기다리지 않는다.

다음이 모두 갖춰지면 RDY를 1로 올린다.

1. 복구가 끝났거나([복구하지 못한 부분](#복구하지-못한-부분이-있을-때)이 남은 채 끝난 경우 포함) T_recovery가 지났다.
2. 첫 활성화이면 [충전 조건](power-loss-protection.md#첫-활성화에서-충전-기다리기)을 만족한다. 충전이 끝났거나, T_charge가 지나 경고를 표시했다.
3. 그 밖의 초기화가 끝났다.
4. 전원이 끊기기 전에 확정한 [네임스페이스 삭제](namespace-management.md#삭제하다가-전원이-끊겼을-때)를 모두 마쳤다. `[제품]` T_recovery가 지났어도 이 조건은 기다린다.

| 상황(첫 활성화, 다른 초기화는 이미 끝남) | RDY=1 | 그 뒤의 I/O |
|---|---|---|
| 복구 4초, 충전 6초 | 6초 | 정상 처리 |
| 복구 40초, 충전 6초 | 15초 | 40초까지 Namespace Not Ready, 그 뒤 정상 처리 |
| 복구 12초, 충전 14초 | 14초 | 정상 처리 |

`[결정]` RDY를 올리기 전에 다음은 반드시 준비한다. 복구가 끝나지 않았어도 올바르게 답해야 한다.

- Identify 데이터, 네임스페이스의 할당과 연결 상태와 [식별자](namespace-id-descriptors.md#전원-차단-뒤의-복구-중), 비휘발성으로 저장한 Feature 값, 로그, 펌웨어 슬롯 정보, RPMB
- 네임스페이스의 쓰기 보호 상태, [예약과 등록](reservation.md#전원-리셋과-다른-명령), sanitize의 진행이나 실패 상태

## 복구 중의 I/O 명령

- 복구가 끝날 때까지 모든 I/O 명령을 Namespace Not Ready로 완료한다. `[제품]` Flush, Dataset Management, Reservation 명령도 포함한다. `[결정]`
- DNR 비트를 0으로 둔다. `[제품]` 나중에 다시 보내면 성공할 수 있다는 뜻이다. DNR=1이면 호스트가 장치를 고장으로 볼 수 있다. [4.6.1, 4.6.1.2.1]
- `[결정]` CRD 비트로 다시 보낼 때까지의 시간을 알린다. 바로 다시 보내는 호스트가 복구가 끝나기 전에 재시도 횟수를 다 쓰고 포기하지 않게 하기 위해서다.
  - 호스트가 Host Behavior Support 기능(FID 16h)의 ACRE를 1h로 했으면 CRD를 10b로 한다. [CRDT2](command-interrupted.md#원인과-지연)의 2초를 가리킨다. 복구는 몇 초 넘게 걸릴 수 있어 CRDT1(300 ms)로는 재시도 횟수를 헛되이 쓴다. [4.6.1, 5.21.1.22]
  - 아니면 CRD를 00b로 한다.
  - 이를 위해 Host Behavior Support 기능을 지원한다. saveable이 아니고, 기본값은 모든 바이트 0h이며, Controller Level Reset에서 기본값으로 돌아간다. ACRE가 0h, 1h가 아니면 Invalid Field in Command로 중단한다. 예약된 바이트 511:1은 [검사하지 않고 무시한다](reserved-fields.md#검사하지-않는-것). Command Interrupted 상태는 복구 중이라는 이유로 쓰지 않는다. 다른 원인에 쓰는 방법은 [command-interrupted.md](command-interrupted.md)에 있다. [5.21.1.22]
- 바로 완료한다. 복구가 끝날 때까지 붙들어 두지 않는다. `[결정]`
- 데이터를 전송하지 않고 매체, 캐시, 할당 상태를 바꾸지 않는다. `[결정]`
- `[결정]` 일부 네임스페이스나 블록의 위치 정보가 먼저 복구되었더라도 전체가 끝날 때까지 똑같이 한다. 끝나는 시점은 모든 컨트롤러에 동시에 적용한다.
- `[결정]` 결합 명령이면 Compare는 Namespace Not Ready로, Write는 Command Aborted due to Failed Fused Command로 완료한다.
- `[결정]` Error Information 로그에 항목을 남기지 않고 More(M) 비트를 0으로 둔다. 호스트가 되풀이해 보내는 명령이 매체 오류 기록을 밀어내지 않게 하기 위해서다.

검사 순서 `[결정]`([전체 순서](command-common.md#검사-순서)): sanitize 제한과 NSID를 먼저, 그다음 이 상태를, 그다음 쓰기 보호와 나머지 조건을 검사한다. sanitize가 진행 중이면 규격이 Sanitize In Progress를 요구하기 때문이다. [8.15.1]

## 복구 중의 Admin 명령

`[결정]` 위치 정보가 없어도 되는 Admin 명령은 정상 처리한다. Identify, Get Log Page, Get/Set Features, 큐 만들기와 지우기, Asynchronous Event Request, Abort 등이 해당한다. 특히 네임스페이스 식별 서술자(Identify CNS 03h)는 복구를 기다리지 않고 [전원 차단 전과 같은 내용을 바로 반환한다](namespace-id-descriptors.md#전원-차단-뒤의-복구-중). `[제품]` 다음은 예외이다.

| 명령 | 처리 |
|---|---|
| Format NVM, Namespace Management의 생성과 삭제, Get LBA Status, short와 extended를 시작하는 Device Self-test(매체를 읽지 않는 [STC=Eh](device-self-test-vendor.md)와 STC=Fh는 처리한다) | 지원하는 명령이면 Namespace Not Ready로 중단. DNR=0. 전원이 끊기기 전에 확정한 삭제를 [이어서 하는 것](namespace-management.md#삭제하다가-전원이-끊겼을-때)은 막지 않는다 |
| Sanitize 시작 명령 | [거절 조건](sanitize-command.md#거절-조건과-순서)의 마지막 순서로 중단 |
| 쓰기 보호 상태를 실제로 바꾸는 Set Features | [write-protection-state.md](write-protection-state.md#set-features와-get-features-fid-84h)에 따라 중단 |
| THINP=1인 네임스페이스의 Identify Namespace | 정상 처리. NUSE는 마지막으로 저장한 값을 반환하고, 복구가 끝나면 정확한 값으로 바꾼다 |

## 상태 표시

- 복구 중이라는 이유로 CSTS.CFS나 CSTS.PP를 1로 하지 않는다. 컨트롤러는 명령을 받아 처리하고 있다. `[결정]`
- 복구가 끝났다는 별도 이벤트는 보내지 않는다. 규격에 이를 위한 이벤트가 없다. 호스트는 명령을 다시 보내 확인한다. `[결정]`
- 복구가 진행 중인지와 끝날 때까지 걸린 시간을 [Identify Controller 바이트 3075:3072](identify-vendor-fields.md#매핑-복구에-걸린-시간-바이트-30753072)에 보고한다. `[제품]`

## 복구 중에 생기는 일

`[결정]`

| 일 | 처리 |
|---|---|
| Controller Level Reset(전원 유지) | 복구를 멈추거나 처음부터 다시 하지 않고 이어서 한다. Controller Reset의 RDY=0은 복구를 기다리지 않는다. NVM Subsystem Reset으로 펌웨어가 다시 시작되면 다시 해도 된다 |
| 셧다운 알림 | 복구가 끝나기를 기다리지 않는다. 전원을 끊어도 복구를 다시 할 수 있는 상태로 만든 뒤 SHST를 10b로 바꾼다. 다시 활성화했을 때 복구가 남아 있으면 이 문서를 그대로 적용한다 |
| 전원이 다시 끊김 | 다음에 켤 때 다시 복구할 수 있어야 한다. 복구하다가 끊겼다는 이유로 데이터를 더 잃으면 안 된다 |

- `[결정]` sanitize가 진행 중이거나 실패 상태인 채 전원이 들어오면 옛 사용자 데이터의 위치 정보를 되살리지 않고, 복구가 끝난 것으로 본다. 지울 데이터이고 이미 [버린 정보](sanitize-operation.md#시작할-때-할-일)이다. sanitize는 [저장한 위치에서 이어서 한다](sanitize-resume.md).
- 백그라운드 작업([주기 점검](permanent-protection-scan.md), 내부 정리 등)은 복구가 끝난 뒤 시작한다. 복구를 늦추지 않기 위해서다.
- PMR 복원과 Boot Partition 읽기는 복구를 기다리지 않는다. 이 둘의 저장 위치는 복구 대상과 따로 관리한다.

## 복구한 뒤의 데이터

- 복구가 끝난 뒤의 읽기는 [atomicity.md](atomicity.md)의 전원 차단 규칙을 지킨다. 복구 중이라는 이유로 오래된 데이터를 성공으로 반환하지 않는다.

### 복구하지 못한 부분이 있을 때

`[결정]` 임의의 데이터나 0, 오래된 데이터를 성공으로 반환하지 않으면서 나머지 데이터는 꺼낼 수 있게 한다. 쓸 수 있는 수단을 모두 쓴 뒤에 판단한다.

| 결과 | 처리 |
|---|---|
| 잘못된 블록을 가려낼 수 있음 | 복구를 끝내고 정상으로 동작한다. 그 블록을 읽으면 Unrecovered Read Error를 반환한다. 블록에 새로 쓰거나 할당을 해제하면 이 표시를 지운다 |
| 잘못된 블록을 가려낼 수 없음 | **복구 실패 상태**가 된다. 아래를 따른다 |

- 블록 표시는 비휘발성으로 저장해 전원을 껐다 켜도 유지한다.

복구 실패 상태가 되면 [내부 상태를 캡처하고](telemetry.md#스스로-캡처하는-원인) [장애 표시등](fault-indicator.md)을 깜빡인다. `[결정]`

복구 실패 상태

- 모든 I/O 명령을 Namespace Not Ready로 중단하고 DNR을 1로 한다. 다시 보내도 성공하지 않는다는 뜻이다. [4.6.1.2.1] 검사 순서와 Error Information 로그 처리는 복구 중과 같다.
- RDY는 1로 올리고 CSTS.CFS는 1로 하지 않는다. 호스트가 Admin 명령으로 상태와 로그를 읽을 수 있어야 한다.
- SMART / Health Information 로그의 Critical Warning 비트 2(NVM subsystem reliability has been degraded)를 1로 한다. RDY를 올리기 전에 실패했으면 RDY보다 먼저 표시한다. 0에서 1로 바뀔 때, Asynchronous Event Configuration 기능의 비트 2가 1이면 SMART / Health Status 유형의 NVM subsystem Reliability(00h) 비동기 이벤트를 보낸다. 이미 1일 때 설정을 켜도 [보낸다](async-event-request.md#이벤트가-생기는-때). [5.2, 5.14.1.2, 5.21.1.11]
- [복구 중에 중단하는 Admin 명령](#복구-중의-admin-명령)은 똑같이 중단하되 DNR을 1로 한다. 다만 Sanitize 시작 명령은 이 이유로 거절하지 않는다. 데이터를 포기하고 드라이브를 다시 쓸 방법을 남기기 위해서다.
- 전원을 껐다 켜면 복구를 다시 시도한다. 복구에 성공하거나 sanitize가 성공하면 이 상태를 끝내고 정상으로 동작하며, 비트 2를 1로 둘 다른 이유가 없으면 0으로 지운다.

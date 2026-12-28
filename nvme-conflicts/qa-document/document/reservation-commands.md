# 예약 명령: Register, Acquire, Release, Report

예약의 개념과 상태 변화는 [reservation.md](reservation.md)에 있다. 네 명령 모두 I/O 명령이며, 끝나면 상태를 담은 CQE를 올린다. [6.10~6.13] 여러 바이트로 된 값은 little endian이다.

## 공통 검사

`[결정]` [I/O 명령의 공통 검사](command-common.md#검사-순서)를 통과한 뒤 각 명령의 표를 위에서부터 검사하고 처음 해당하는 상태로 중단한다. 중단하면 등록, 예약, PTPL, GEN을 바꾸지 않는다. key를 비교하는 검사는 호스트의 데이터를 가져온 뒤에 한다.

- 예약된 비트는 [검사하지 않는다](reserved-fields.md#io-명령의-예약된-비트). `[제품]` 필드의 예약 값은 Invalid Field in Command로 중단한다.
- key 값에는 제한이 없다. 0h도 등록할 수 있다. `[결정]`
- `[결정]` 같은 네임스페이스의 예약 명령은 어느 컨트롤러로 왔든 하나씩 처리한다.
  - `[제품]` Preempt and Abort가 중단을 기다리는 동안 온 예약 명령은 [그 명령이 끝난 뒤에 처리한다](#preempt가-끝나기를-기다리는-예약-명령). 예전에는 막지 않았으나 바뀌었다.
  - `[제품]` **Reservation Report는 차례를 기다리지 않고 바로 답한다.** 상태를 보려는 호스트까지 붙잡으면 고장과 구별할 수 없다. 그때 적용된 상태를 [한 시점의 값](#reservation-report-0eh)으로 반환한다.
  - 등록 해제와 Acquire는 [먼저 보낸 쓰기를 기다리는 동안](reservation-write-wait.md#상태를-바꾸기-전에-기다리는-절차) 차례를 놓는다.
- `[결정]` 호스트의 데이터를 다 가져온 뒤에 차례를 잡는다. 응답하지 않는 호스트의 명령이 다른 호스트의 예약 명령을 막으면 안 된다. 등록 여부, key, 보유자, 종류는 차례를 잡은 뒤의 상태로 판단하고, 판단과 변경 사이에 다른 예약 명령이 끼어들지 않게 한다. 데이터를 가져오는 동안 등록이 지워졌으면 등록하지 않은 호스트로 처리한다.
- `[결정]` 예약이 있어 [접근 제한](reservation.md#예약의-종류와-접근-제한)에 걸리는 명령은 공통 검사에서 먼저 Reservation Conflict가 된다. 그래서 등록하지 않은 호스트가 IEKEY=1로 보낸 Release는 예약이 있으면 Reservation Conflict, 없으면 Invalid Field in Command이다.
- 규격이 권장(should)으로 둔 두 오류, 곧 Release의 RTYPE 불일치와 AR 예약에서 맞는 PRKEY가 없는 Preempt의 상태는 반드시 아래 표대로 반환한다. [6.12, 8.8.7] `[결정]`

## Reservation Register (0Dh)

등록, 등록 해제, key 바꾸기를 한다. [6.11, 8.8.2, 8.8.4]

| CDW10 비트 | 필드 | 값 |
|---|---|---|
| 31:30 | CPTPL | 00b PTPL을 바꾸지 않음, 01b 예약 값, 10b PTPL을 0으로, 11b PTPL을 1로 |
| 03 | IEKEY | 1이면 CRKEY를 비교하지 않는다. RREGA=000b이면 무시한다 |
| 02:00 | RREGA | 000b 등록, 001b 등록 해제, 010b 바꾸기, 나머지 예약 값 |

데이터(호스트 → 컨트롤러, 16바이트): 바이트 07:00 CRKEY(지금 key), 15:08 NRKEY(새 key)

| RREGA | 호스트의 상태 | 결과 |
|---|---|---|
| 000b | 등록하지 않음 | NRKEY로 등록한다 |
| 000b | 같은 key로 등록됨 | 성공. 바뀌는 것이 없다 |
| 000b | 다른 key로 등록됨 | Reservation Conflict |
| 001b | 등록하지 않음 | Reservation Conflict. IEKEY=1이어도 같다 `[결정]` |
| 001b | 등록됨 | CRKEY가 다르고 IEKEY=0이면 Reservation Conflict. 아니면 그 호스트가 먼저 보낸 쓰기가 [끝난 뒤](reservation-write-wait.md) `[제품]` 등록을 지운다. 예약이 [풀릴 수 있다](reservation.md#예약이-풀리는-때) |
| 010b | 등록하지 않음 | IEKEY=0이면 Reservation Conflict. IEKEY=1이면 NRKEY로 등록한다 [8.8.2] |
| 010b | 등록됨 | CRKEY가 다르고 IEKEY=0이면 Reservation Conflict. 아니면 key를 NRKEY로 바꾼다 |

- `[제품]` IEKEY=1로 key를 바꾸거나 등록을 해제하면 [로그 C7h에 남긴다](reservation-ignore-key-log.md). key 값은 적지 않는다.
- FID 83h는 [저장할 수 없으므로](reservation.md#reservation-persistence-fid-83h) CPTPL은 현재 값만 바꾼다. 저장할 수 있게 바꾸면 **현재 값과 저장된 값을 모두** 바꿔야 한다. [6.11]
- key를 바꾸면 네임스페이스가 연결된 컨트롤러 가운데 명령을 처리한 컨트롤러와 Host Identifier가 같은 **모든 컨트롤러**에서 새 key로 바뀐다. 그 뒤로는 어느 컨트롤러에서든 옛 key를 CRKEY로 받지 않는다. 가진 예약에는 영향이 없다. [8.8.2] Host Identifier가 0h이면 그 컨트롤러에만 적용된다. [5.21.1.26.1]
- CPTPL은 명령이 성공할 때 함께 적용한다. `[결정]` 실패하면 PTPL도 그대로이다.

## Reservation Acquire (11h)

예약을 얻거나 빼앗는다. [6.10, 8.8.5, 8.8.7]

| CDW10 비트 | 필드 | 값 |
|---|---|---|
| 15:08 | RTYPE | 만들 예약의 [종류](reservation.md#예약의-종류와-접근-제한) |
| 03 | IEKEY | **1이면 Invalid Field in Command** |
| 02:00 | RACQA | 000b Acquire, 001b Preempt, 010b Preempt and Abort, 나머지 예약 값 |

데이터(호스트 → 컨트롤러, 16바이트): 바이트 07:00 CRKEY, 15:08 PRKEY(Acquire이면 무시한다)

| 순서 | 조건 | 상태 |
|---|---|---|
| 1 | IEKEY=1, RACQA나 RTYPE이 예약 값 | Invalid Field in Command |
| 2 | 호스트가 등록자가 아님. 예약을 얻으려면 먼저 등록해야 한다 [8.8.2, 8.8.5] | Reservation Conflict |
| 3 | CRKEY가 등록한 key와 다름 [8.8.5, 8.8.7] | Reservation Conflict |
| 4 | 아래 동작별 조건 | 아래 |

### Acquire

| 지금의 예약 | 결과 [8.8.5] |
|---|---|
| 없음 | 다른 호스트가 보내 둔 쓰기가 [끝난 뒤](reservation-write-wait.md) `[제품]` RTYPE의 예약을 만든다. 명령을 보낸 호스트가 보유자이다 |
| 이 호스트가 보유, 종류가 RTYPE과 같음 | 성공. 바뀌는 것이 없다 |
| 이 호스트가 보유, 종류가 다름 | Reservation Conflict. 종류를 바꾸려면 자기 예약을 Preempt한다 |
| 다른 호스트가 보유 | Reservation Conflict |

### Preempt

[8.8.7]

| 지금의 예약 | PRKEY | 동작 |
|---|---|---|
| WE, EA, WE-RO, EA-RO | 보유자의 key와 같음 | **빼앗기.** 명령을 보낸 호스트를 뺀, key가 같은 등록자를 모두 지운다. 예약을 풀고 명령을 보낸 호스트의 RTYPE 예약을 만든다. 원자적으로 한다 |
| 위와 같음 | 보유자의 key와 다르고 0h가 아님 | 예약은 두고 key가 같은 등록자를 지운다 |
| 위와 같음 | 보유자의 key와 다르고 0h임 | Invalid Field in Command |
| WE-AR, EA-AR | 0h | **빼앗기.** 명령을 보낸 호스트를 뺀 모든 등록자를 지운다. 예약을 풀고 RTYPE의 새 예약을 만든다. 원자적으로 한다 |
| WE-AR, EA-AR | 0h가 아님 | key가 같은 등록자를 지운다. 그런 등록자가 없으면 Reservation Conflict(규격의 권장이며 그대로 따른다) |
| 없음 | 모든 값 | key가 같은 등록자를 지운다. **예약은 만들지 않는다** |

- WE, EA, WE-RO, EA-RO의 보유자는 자기 key를 PRKEY에 넣어 자기 예약을 빼앗을 수 있다. 자기 등록은 유지되고 예약이 RTYPE의 것으로 바뀐다.
- `[결정]` "등록자를 지운다"만 하는 행에서는 명령을 보낸 호스트도 key가 같으면 지운다. 규격은 빼앗기에서만 명령을 보낸 호스트를 뺀다. WE-AR, EA-AR에서 등록자가 하나도 남지 않으면 예약도 풀린다.
- `[결정]` 예약이 없거나 AR이 아닌 종류에서 key가 같은 등록자가 없으면 아무것도 바꾸지 않고 성공으로 완료한다.
- 알림은 [표](reservation.md#예약이-풀리는-때)를 따른다.

예: WE 예약의 보유자 A(key 1), 등록자 B(key 2), C(key 1)

| B가 보낸 Preempt | 결과 |
|---|---|
| PRKEY=1, RTYPE=WE | A와 C를 지우고 B가 WE를 가진다. A와 C에 Registration Preempted |
| PRKEY=2 | B 자신의 등록이 지워진다. A의 예약은 그대로이다 |
| PRKEY=0 | Invalid Field in Command |

### Preempt and Abort

상태 변화는 Preempt와 똑같다. 그다음 등록이나 예약을 빼앗긴 호스트의 명령을 중단시킨다. [8.8.7]

1. Preempt의 상태 변화를 원자적으로 마친다.
2. 등록이나 예약을 빼앗긴 호스트의 **모든 컨트롤러**가 [대상 명령](#중단할-대상)을 모두 중단하려고 시도한다.
3. **대상 명령이 하나도 빠짐없이 완료된 뒤에** Reservation Acquire를 완료한다. 중단했든 정상으로 끝났든 상관없다. [8.8.7] 대상이 없으면 바로 완료한다. 빼앗기지 않은 호스트의 명령은 [기다리지 않는다](reservation-write-wait.md#preempt에는-적용하지-않는다). `[제품]`

#### 중단할 대상

- 이 네임스페이스를 지정한, 처리 중인 명령이다. `[결정]` Admin 명령도 넣고, 가져왔지만 시작하지 않은 명령도 넣는다. 차례나 [쓰기를 기다리는 예약 명령](reservation-write-wait.md#기다리는-동안-생기는-일)도 넣는다. 서로 기다리며 멈추지 않게 한다. 이 Reservation Acquire 자신은 뺀다.
- `[결정]` 대상은 1의 상태 변화와 같은 순간에 정하고 그 뒤에 늘리지 않는다. **옛 상태로 권한을 판단한 명령은 빠짐없이 대상이어야 한다.** 그 뒤에 시작하는 명령은 새 상태로 판단한다. 대상이 늘지 않으므로 두 호스트가 서로 Preempt and Abort를 보내도 끝없이 서로 기다리지 않는다.
- `[결정]` NSID=FFFFFFFFh인 명령(Flush, Format NVM, 네임스페이스 삭제)도 이 네임스페이스에 영향을 주면 대상에 넣는다. 빼앗긴 호스트의 포맷이 새 보유자의 데이터를 지우는 것을 막는다. 중단하면 다른 네임스페이스의 몫까지 명령 전체를 중단한다. NSID를 쓰지 않는 Sanitize는 넣지 않는다. 대신 Sanitize는 [시작 직전에 권한을 다시 검사한다](sanitize-command.md#시작-직전의-예약-검사).
- 보유자가 자기 예약을 빼앗거나 자기 등록을 지웠으면, 명령을 보낸 호스트도 빼앗긴 호스트이다. 그 호스트의 다른 명령도 대상에 넣는다. [8.8.7] 자기 I/O를 살리면서 종류만 바꾸려는 호스트는 Preempt를 쓴다.

#### 중단과 완료

- 중단한 명령은 **Command Aborted due to Preempt and Abort**(SCT 0h, SC 1Bh)로 완료한다. `[결정]` DNR은 1로 둔다. 빼앗긴 호스트가 옛 쓰기를 저절로 다시 보내지 않게 한다.
- 중단은 best effort이다. [8.8.7] `[결정]` 중단할 수 있는지는 [Abort의 규칙](abort.md#이미-처리-중인-명령)을 따른다. 중단할 수 없는 명령(예: 확정한 네임스페이스 삭제, 지우기를 시작한 Format NVM)은 끝날 때까지 기다린다. 중단한 명령은 CQE를 올린 뒤 호스트 메모리, 매체, 캐시를 바꾸지 않는다.
- `[결정]` 호스트 데이터를 [받기 시작한 Write](abort.md#데이터를-받기-시작한-write)는 중단하지 않고 끝까지 처리한다. 블록이 어디까지 바뀌었는지 모르는 상태를 만들지 않는다. Reservation Acquire가 완료되기 전에 끝나므로, 새 보유자는 그 뒤에 옛 호스트의 쓰기를 만나지 않는다.
- `[결정]` 결합 명령은 시작하지 않았으면 둘 다 SC 1Bh로 중단하고, 시작했으면 둘 다 끝까지 처리한다. 첫째(Compare)만 가져왔으면 그것을 중단하고, 나중에 가져온 둘째(Write)는 Command Aborted due to Failed Fused Command로 중단한다. Reservation Acquire는 이 둘째를 기다리지 않는다.
- "완료"는 대상의 CQE를 올린 것이다. [4.13] 처리는 끝났지만 빼앗긴 호스트의 Completion Queue가 [꽉 차서](completion-queue-full.md#다른-규칙과의-관계) CQE를 못 올린 명령도 기다린다.
- `[결정]` 대상 명령이 컨트롤러의 리셋, 셧다운, 큐 삭제, [CFS로 이어진 BME 꺼짐](bus-master-disable.md), [Internal Error가 쌓여 올린 CFS](internal-error-limit.md#cfs를-올린-뒤)로 CQE 없이 없어지면 완료된 것으로 본다. 없어진 명령이 그 뒤에 매체를 바꾸면 안 된다. CQE 없이 없어졌어도 작업이 계속되는 것(확정한 네임스페이스 삭제, [CFS 뒤에도 이어지는 포맷](keep-alive.md#상한에-이른-포맷))은 그 작업이 끝날 때까지 기다린다.
- 대상 명령의 처리가 오래 걸리는 것에는 한도를 두지 않는다. `[결정]` CQE를 못 올리는 것에는 [한도를 둔다](#빼앗긴-호스트가-멈췄을-때).
- 기다리는 동안 명령을 보낸 컨트롤러의 다른 명령과 다른 컨트롤러의 처리를 막지 않는다. `[결정]` 같은 네임스페이스의 [다른 예약 명령](#preempt가-끝나기를-기다리는-예약-명령)만 기다리게 한다. `[제품]`

#### Preempt가 끝나기를 기다리는 예약 명령

`[제품]` 중간에 예약이 또 바뀌어 중단할 명령의 범위가 달라지는 것을 막는다.

- `[제품]` Preempt and Abort가 대상 명령을 기다리는 동안 같은 네임스페이스로 온 Reservation Register, Acquire, Release는 어느 컨트롤러로 왔든 그 명령이 끝난 뒤에 처리한다. Reservation Report는 기다리지 않는다.
- `[결정]` 새 상태로 처음부터 검사한다. 기다리는 동안 미리 Reservation Conflict로 중단하지 않는다. [예약보다 앞선 공통 검사](command-common.md#검사-순서)에 걸린 명령은 기다리지 않고 중단한다. 기다린 순서대로 하나씩 처리한다.
- `[결정]` "끝난 뒤"는 대상 명령이 모두 끝난 뒤이다. Reservation Acquire의 Completion Queue가 꽉 차 CQE만 못 올렸으면 더 막지 않는다. 명령이 [먼저 없어졌어도](#기다리는-동안-생기는-일) 대상 명령이 모두 끝날 때까지 막는다.
- `[결정]` 다른 네임스페이스의 예약 명령과 I/O 명령은 막지 않는다. Set Features(FID 81h, 83h)와 [Host Identifier가 0h인 컨트롤러의 리셋](reservation.md#예약이-풀리는-때)도 기다리지 않는다. 대상은 이미 정해져 있으므로 바뀌지 않는다.
- `[결정]` 기다리는 예약 명령에 Abort가 오면 중단한다. 그 컨트롤러가 리셋되거나 셧다운하면 없어진다.
- 따로 한도를 두지 않는다. `[결정]` 멈춘 호스트는 아래의 10초로 벗어난다.

예: A가 B를 Preempt and Abort로 빼앗고 B의 Write를 기다리는 중

| 들어온 명령 | 결과 |
|---|---|
| C의 Reservation Report | 바로 답한다. A가 보유자이다 |
| C의 Reservation Register | A의 명령이 끝난 뒤 등록한다 |
| B가 상태 변화 전에 보낸, 차례를 기다리던 Reservation Release | 대상 명령이다. Command Aborted due to Preempt and Abort |
| B가 상태 변화 뒤에 보낸 Reservation Release | A의 명령이 끝난 뒤 Reservation Conflict. B는 등록자가 아니다 |

#### 빼앗긴 호스트가 멈췄을 때

`[결정]` 멈춘 호스트의 예약을 거둬 가는 것이 이 명령의 주된 쓰임이다. 그 호스트가 CQE를 꺼내지 않는다고 새 보유자가 끝없이 기다리면 안 된다.

- 다음 중 하나인 채로 **T_preempt**(10초)가 지나면 그 컨트롤러의 CSTS.CFS를 1로 한다. 이때 대상 명령이 CQE 없이 없어지므로 Reservation Acquire를 완료할 수 있다.
  - 대상 명령의 처리나 중단이 끝났는데 Completion Queue에 빈 자리가 없어 CQE를 못 올린다.
  - 컨트롤러가 D3hot에 있어 대상 명령을 [들고 있다](bus-master-disable.md#d3hot).
- 시간은 상태 변화와 위의 상황 가운데 나중에 생긴 때부터 컨트롤러마다 잰다. Completion Queue 때문이면 그 큐에 빈 자리가 하나라도 생길 때, D3hot이면 D0으로 돌아올 때 0으로 되돌린다. 대상 명령이 모두 끝나면 그만둔다.
- BME=0인 동안은 재지 않고 [T_bme](bus-master-disable.md#너무-오래-켜지지-않을-때)를 따른다. D3hot이면 BME와 관계없이 잰다.
- 명령을 보낸 호스트의 컨트롤러에는 적용하지 않는다. 살아 있는 호스트이므로 스스로 CQE를 꺼낼 수 있다.
- CFS를 올린 뒤에는 [BME가 오래 꺼졌을 때](bus-master-disable.md#너무-오래-켜지지-않을-때)와 똑같이 한다. 그 컨트롤러의 명령은 다른 네임스페이스의 것까지 CQE 없이 버리고, Controller Level Reset으로만 벗어난다. 이미 시작한 포맷은 [Keep Alive의 상한에 이른 포맷](keep-alive.md#상한에-이른-포맷)과 같이 진행 중이던 네임스페이스까지만 마치고, 확정한 네임스페이스 삭제는 계속한다.
- 다른 컨트롤러는 영향을 받지 않는다. 등록과 예약도 바꾸지 않는다.

예: A가 B의 예약을 Preempt and Abort로 빼앗음

| B의 상태 | 결과 |
|---|---|
| Read 3개를 중단했고 Completion Queue에 자리가 있음 | CQE 3개를 올린 뒤 A의 명령을 완료 |
| Completion Queue가 꽉 찼고 10초 동안 자리가 나지 않음 | B의 컨트롤러는 CFS=1. 남은 명령을 버리고 A의 명령을 완료 |
| 꽉 찼지만 4초에 CQE 하나를 꺼냄 | 밀린 CQE 하나를 올리고 10초를 처음부터 다시 잰다 |
| 이미 시작한 포맷이 3분 걸림 | A의 명령은 3분 뒤에 완료. CFS를 올리지 않는다 |

#### 기다리는 동안 생기는 일

`[결정]`

- 1의 상태 변화는 되돌리지 않는다. 기다리는 동안의 접근 제한과 Reservation Report는 새 상태를 따른다. GEN도 1과 함께 늘리고, 완료할 때 다시 늘리지 않는다.
- 이 명령에 Abort가 오면, 상태 변화 전이면 중단하고 뒤이면 중단하지 않는다.
- 명령을 보낸 컨트롤러의 리셋이나 셧다운, 큐 삭제, 네임스페이스 분리, sanitize 시작으로 이 명령이 먼저 끝나거나 없어져도 상태 변화는 남고, 대상 명령의 중단도 계속한다. 호스트는 성공 CQE를 받지 못했으면 Reservation Report로 상태를 확인해야 한다. 옛 명령이 다 끝났다는 보장도 없다.

## Reservation Release (15h)

예약을 풀거나(Release), 예약과 등록을 모두 지운다(Clear). [6.12, 8.8.6, 8.8.8]

| CDW10 비트 | 필드 | 값 |
|---|---|---|
| 15:08 | RTYPE | Release이면 풀 예약의 종류. Clear이면 무시한다 |
| 03 | IEKEY | **1이면 Invalid Field in Command** |
| 02:00 | RRELA | 000b Release, 001b Clear, 나머지 예약 값 |

데이터(호스트 → 컨트롤러, 8바이트): 바이트 07:00 CRKEY

| 순서 | 조건 | 결과 |
|---|---|---|
| 1 | IEKEY=1, RRELA가 예약 값 | Invalid Field in Command |
| 2 | 호스트가 등록자가 아님 | Reservation Conflict |
| 3 | CRKEY가 등록한 key와 다름 | Reservation Conflict |
| 4 | Clear | 예약이 있으면 풀고 모든 등록을 지운다. 원자적으로 한다. 보유자가 아닌 등록자도 할 수 있다 |
| 5 | Release인데 예약이 없거나 호스트가 보유자가 아님 | **성공으로 완료하고 아무것도 바꾸지 않는다** [8.8.6] |
| 6 | Release인데 RTYPE이 지금 예약의 종류와 다름(예약 값 포함) | Invalid Field in Command [6.12] |
| 7 | 나머지 Release | 예약을 푼다. 등록은 남긴다. WE-AR, EA-AR이면 어느 등록자든 풀 수 있다 |

- `[결정]` 5와 6에 모두 해당하면 5를 따른다. 규격에서 5는 필수(shall)이고 6은 권장(should)이다. 그래서 5에서는 RTYPE이 다르거나 예약 값이어도 성공이다. [필드의 예약 값](reserved-fields.md#예약-값)을 중단하는 규칙의 예외이다.

예: A가 WE의 보유자, B는 등록자

| 명령(CRKEY는 맞음) | 결과 |
|---|---|
| A의 Release, RTYPE=WE | 예약이 풀린다. A와 B의 등록은 남는다 |
| A의 Release, RTYPE=EA | Invalid Field in Command |
| B의 Release, RTYPE=WE 또는 EA | 성공. A의 예약은 그대로이다 |
| B의 Clear | 예약이 풀리고 A와 B의 등록이 모두 지워진다 |

## Reservation Report (0Eh)

네임스페이스의 등록과 예약 상태를 반환한다. [6.13] 등록하지 않은 호스트도 보낼 수 있다.

| 필드 | 뜻 |
|---|---|
| CDW10 비트 31:00 NUMD | 전송할 dword 수. 0's based |
| CDW11 비트 00 EDS | 1이면 확장 형식, 0이면 기본 형식 |

- **EDS가 컨트롤러의 Host Identifier 크기와 맞지 않으면 Host Identifier Inconsistent Format으로 중단한다.** 64비트이면 0, 128비트이면 1이어야 한다. [6.13] `[결정]` 설정한 적이 없으면 64비트로 본다.
- 요청이 전체 크기보다 작으면 요청한 만큼만 전송한다. 크면 전체를 전송하고 **그 뒤의 버퍼는 건드리지 않는다.** [Figure 392]

형식 [Figure 394, 395]

| 바이트 | 필드 | 값 |
|---|---|---|
| 03:00 | Generation (GEN) | [아래](#generation) |
| 04 | RTYPE | 지금 예약의 종류. 없으면 0h |
| 06:05 | REGCTL | 등록자인 호스트의 컨트롤러 수. 아래 항목의 수와 같다 |
| 08:07 | 예약 | 0h |
| 09 | PTPLS | 지금의 [PTPL](reservation.md#reservation-persistence-fid-83h) |
| 23:10 | 예약 | 0h |
| 기본: 24부터 24바이트씩 | Registered Controller Data Structure | 아래 |
| 확장: 63:24는 예약(0h), 64부터 64바이트씩 | Registered Controller Extended Data Structure | 아래 |

| 내용 | 기본(24바이트) | 확장(64바이트) |
|---|---|---|
| CNTLID | 01:00 | 01:00 |
| RCSTS. 비트 0은 그 호스트가 보유자이면 1, 비트 7:1은 0 | 02 | 02 |
| 예약(0h) | 07:03 | 07:03, 63:32 |
| Host Identifier | 15:08 | 31:16 |
| Reservation Key | 23:16 | 15:08 |

- **두 형식은 Host Identifier와 key의 순서가 서로 반대이다.**
- 호스트에 컨트롤러가 여러 개이면 컨트롤러마다 항목을 하나씩 둔다. 순서는 [아래](#항목의-순서)를 따른다. 지금 어느 컨트롤러와도 연결되지 않은 등록자(예: 리셋 뒤 Host Identifier를 아직 설정하지 않은 호스트)는 항목이 없다.
- 호스트와 연결되지 않은 dynamic controller의 항목을 넣는다면 CNTLID는 FFFFh여야 한다. [Figure 396] dynamic controller는 NVMe over Fabrics에만 있으므로 [우리 제품](command-format.md)에는 해당하지 않는다.
- `[결정]` 데이터는 한 시점의 상태여야 한다.

### 항목의 순서

`[제품]` 호스트가 작은 버퍼로 앞의 항목 하나만 읽어도 보유자를 알 수 있게 한다.

1. `[제품]` 예약 보유자인 호스트의 항목을 맨 앞에 둔다.
2. `[제품]` 나머지는 호스트가 **등록한 순서대로** 둔다.
3. `[결정]` 한 호스트의 컨트롤러가 여러 개이면 붙여서 두고, 그 안에서는 CNTLID가 작은 것부터 둔다.

나머지 규칙 `[결정]`

- WE-AR, EA-AR이면 모든 등록자가 보유자이고 예약이 없으면 보유자가 없으므로, 두 경우 모두 등록한 순서만 따른다.
- 등록한 순서는 네임스페이스마다 NVM subsystem 전체에 하나이다. key를 바꾸거나 같은 key로 다시 등록해도 그대로이다. 등록이 지워졌다가 다시 등록하면 맨 뒤가 된다. 등록되지 않은 호스트가 IEKEY=1인 바꾸기로 등록한 것도 새 등록이다.
- 순서는 등록과 함께 유지한다. PTPL이 1이면 전원 차단에서도 유지한다.
- **보유자가 지금 어느 컨트롤러와도 연결되지 않았으면 보유자의 항목이 없어 첫 항목은 다른 등록자의 것이다.** 규격의 REGCTL은 연결된 컨트롤러만 세므로 [Figure 394] 대신할 항목을 넣지 않는다. 호스트는 첫 항목의 RCSTS 비트 0을 확인해야 한다. RTYPE이 0h가 아닌데 이 비트가 0이면 보유자가 연결되어 있지 않다는 뜻이다.
- 첫 항목까지 읽으려면 기본 형식은 48바이트(NUMD=0Bh), 확장 형식은 128바이트(NUMD=1Fh)가 필요하다.

예: A(CNTLID 1), B(CNTLID 5와 2), C(CNTLID 3)의 순서로 등록함

| 예약 | 항목의 CNTLID 순서 |
|---|---|
| C가 WE를 가짐 | 3, 1, 2, 5 |
| B가 WE-RO를 가짐 | 2, 5, 1, 3 |
| WE-AR, 또는 예약 없음 | 1, 2, 5, 3 |
| C가 WE를 가졌지만 연결된 컨트롤러가 없음 | 1, 2, 5. 첫 항목의 RCSTS 비트 0은 0 |

### Generation

다음 명령이 네임스페이스에 연결된 어느 컨트롤러에서든 **성공할 때마다** 1 늘린다. [Figure 394] 상태가 바뀌지 않았어도 같다. `[결정]`

- Reservation Register
- Reservation Acquire의 Preempt, Preempt and Abort
- Reservation Release의 Clear

Acquire(000b)와 Release(000b)로는 늘리지 않는다. **FFFFFFFFh에서 늘리면 0h가 된다.** `[결정]` 리셋에서 유지하고, PTPL이 1이면 전원 차단에서도 유지한다. PTPL이 0이면 전원을 켤 때 0h이다.

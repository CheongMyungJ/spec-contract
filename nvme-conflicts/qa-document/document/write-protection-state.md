# 네임스페이스 쓰기 보호: 상태와 전환

쓰기 보호 상태를 보고하고 바꾸는 방법을 다룬다. 보호된 뒤의 명령 처리는 [write-protection-commands.md](write-protection-commands.md), 영구 보호된 데이터의 점검은 [permanent-protection-scan.md](permanent-protection-scan.md)에 있다.

이 문서에서 "보호 상태"는 No Write Protect를 뺀 세 상태이고, "변경 명령"은 Namespace Write Protection Config 기능(FID 84h)의 Set Features이다.

## 상태

| 값 | 상태 | 전원을 껐다 켠 뒤 | Controller Level Reset 뒤 |
|---|---|---|---|
| 000b | No Write Protect | 유지 | 유지 |
| 001b | Write Protect | 유지 | 유지 |
| 010b | Write Protect Until Power Cycle | No Write Protect로 바뀜 | 유지 |
| 011b | Permanent Write Protect | 유지 | 유지 |

- 새로 만든 네임스페이스는 No Write Protect이다. [8.19]
- 상태는 네임스페이스에 속한다. 어느 컨트롤러에서 바꿨든, 그 네임스페이스가 연결된 모든 컨트롤러가 같은 상태를 적용한다. [8.19.1]
- 영구 보호는 풀 수 없다. 영구 보호된 네임스페이스가 하나라도 있으면 그 네임스페이스의 Format과 삭제뿐 아니라 드라이브 전체의 Sanitize도 계속 거절된다. [8.19.1.1]

## 지원 보고

- Identify Controller의 NWPC(바이트 531)로 지원 수준을 보고하고, FID 84h를 지원한다. [8.19.1]
- NWPC는 07h로 보고한다. [5.15.2.2]

| 비트 | 값 | 의미 |
|---|---|---|
| 7:3 | 0h | 예약 |
| 2 | 1 | Permanent Write Protect 지원 `[제품]` |
| 1 | 1 | Write Protect Until Power Cycle 지원 `[결정]` |
| 0 | 1 | No Write Protect와 Write Protect 지원. 비트 2나 1이 1이면 반드시 1이다 |

- 비트 2나 1이 1이면 RPMB의 Namespace Write Protection Authentication Control(이하 Authentication Control)을 지원해야 한다. [8.19.1] 자세한 내용은 [rpmb.md](rpmb.md)에 있다.

## Set Features와 Get Features (FID 84h)

상태 값은 Command Dword 11의 비트 2:0(Write Protection State)이다. 비트 31:3은 예약이며 [검사하지 않고 무시한다](reserved-fields.md#검사하지-않는-것). [5.21.1.29]

변경 명령은 다음 순서로 검사하고 처음 해당하는 상태로 중단한다. `[결정]` 규격은 순서를 정하지 않는다.

| 순서 | 조건 | 상태 |
|---|---|---|
| 1 | sanitize가 진행 중이거나 실패 상태 | [sanitize-operation.md](sanitize-operation.md#진행-중과-실패-상태의-명령-제한)를 따름 |
| 2 | NSID가 잘못됨 | [command-common.md](command-common.md#nsid-검사)를 따름. FFFFFFFFh는 아래 참고 |
| 3 | SV=1 | Feature Identifier Not Saveable. 이 기능은 saveable이 아니다 [5.21, 5.21.1.29] |
| 4 | 값이 100b~111b | Invalid Field in Command |
| 5 | 현재 010b 또는 011b이고, 지정한 값이 현재와 다름 | Feature Not Changeable [5.21.1.29] |
| 6 | 010b로 바꾸려는데 Authentication Control 비트 0=0 | Feature Not Changeable [5.21.1.29] |
| 7 | 011b로 바꾸려는데 Authentication Control 비트 1=0 | 중단 [8.10]. `[결정]` 상태는 6과 같은 Feature Not Changeable |

- `[결정]` 1~7에 걸리지 않고 상태를 실제로 바꿔야 하는데 전원 차단 뒤의 [위치 정보 복구](power-loss-recovery.md)가 진행 중이면 Namespace Not Ready로 중단하고 DNR을 0으로 둔다. 복구 결과를 모르는 채 내용을 고정하지 않기 위해서다.
- `[결정]` 지정한 값이 현재 상태와 같으면 5~7을 적용하지 않고, 아무것도 바꾸지 않고 성공으로 완료한다.
- 위의 조건에 하나도 걸리지 않는 전환은 모두 허용한다. 001b에서 000b로 풀 수 있다.
- NSID=FFFFFFFFh인 변경 명령은 명령을 처리하는 컨트롤러에 연결된 모든 네임스페이스에 적용한다. [7.8] 하나라도 바꿀 수 없으면 명령을 중단하고 아무 네임스페이스도 바꾸지 않으며, 걸린 네임스페이스를 오류 로그에 남긴다. `[제품]` [set-features.md](set-features.md#모든-네임스페이스에-적용할-때)를 따른다.
- Get Features는 현재 상태를 CQE Dword 0에 위와 같은 형식으로 반환한다. [5.21.1.29] NSID=FFFFFFFFh이면 Invalid Namespace or Format으로 중단한다. [7.8]

## 보호로 전환하는 절차

No Write Protect에서 보호 상태로 바꿀 때 적용한다. 보호 상태끼리의 전환과 보호 해제는 기다릴 쓰기가 없으므로 3과 4만 한다.

1. **먼저 가져온 쓰기를 마친다.** `[제품]` 변경 명령보다 먼저 가져온 Write는 끝까지 수행하고 CQE를 올린다.
2. **캐시를 내려 쓴다.** 그 네임스페이스의 휘발성 쓰기 캐시에 있는 데이터와 메타데이터를 모두 비휘발성 매체에 기록한다. [5.21.1.29]
3. **상태를 적용한다.** 새 상태를 저장하고 모든 컨트롤러에 동시에 적용한다. 000b, 001b, 011b는 이때 비휘발성으로 저장한다.
4. **변경 명령의 CQE를 올린다.** 설정이 끝나기 전에 올리면 안 된다. [5.21.2]

보호 상태로 바뀔 때 그 네임스페이스의 stream resource와 stream identifier를 [모두 해제한다](stream-lifecycle.md#한꺼번에-해제하는-때). [9.3] `[결정]` 3단계에서 상태와 함께 적용한다. 전환에 실패하면 해제하지 않는다.

호스트는 변경 명령이 성공했을 때 이미 성공 CQE가 올라와 있는 쓰기만 보호된 내용에 들어갔다고 판단할 수 있어야 한다. 아래 규칙은 이를 위한 것이다.

### 먼저 가져온 쓰기

- `[결정]` "먼저 가져온"은 변경 명령을 처리하기 시작한 시점에 이미 I/O Submission Queue에서 가져왔고 아직 CQE를 올리지 않았다는 뜻이다. 그 네임스페이스가 연결된 **모든 컨트롤러**의 명령이 대상이다. Submission Queue에 있지만 아직 가져오지 않은 명령은 대상이 아니다.
- 결합 명령의 Write도 대상이다. `[결정]` 첫 명령(Compare)만 가져온 상태라면 이미 제출된 둘째 명령을 가져와 함께 마친다. [잘못된 Doorbell 값으로 멈춘 큐](invalid-doorbell.md#이미-가져온-명령)에서는 가져오지 않는다.
- `[결정]` Write Zeroes, Write Uncorrectable, Dataset Management(AD=1)도 Write와 똑같이 마친다. 이 명령들도 보호될 내용을 바꾸기 때문이다.
- `[제품]` 먼저 가져온 Write를 끝까지 수행한 뒤에만 보호를 적용한다. 시간이 지났다고 쓰기를 남겨 둔 채 보호를 적용하지 않는다. 기다리는 시간은 [전환 전체의 10초 한도](#전환이-너무-오래-걸릴-때)에 들어간다. [Completion Queue에 자리가 없어](completion-queue-full.md) CQE를 기다리는 시간도 같다.
- `[결정]` CQE를 이미 올린 할당 해제의 내부 작업이 남아 있으면 그것도 적용 전에 마친다. 보호된 뒤에 읽기 값이나 NUSE가 바뀌면 안 된다.
- `[결정]` 먼저 가져온 쓰기가 하나라도 실패하면, 나머지를 마친 뒤 변경 명령을 Internal Error로 중단하고 상태를 바꾸지 않는다. DNR 비트는 0으로 둔다. 영구 보호를 걸어 버리면 빠진 데이터를 다시 쓸 방법이 없기 때문이다. 다음은 실패로 치지 않는다.
  - 결합 명령의 Compare Failure와, 그 때문에 중단된 Write
  - 호스트가 Abort 명령으로 중단한 쓰기
  - 호스트가 [Delete I/O Submission Queue](queue-reset.md)로 중단한 쓰기
- `[결정]` 다른 컨트롤러가 셧다운하면서 [버린 쓰기](shutdown.md#남은-명령-버리기)는 실패로 친다. CQE 없이 버려져 수행되었는지 아무도 모르는 데이터를 그대로 보호하지 않기 위해서다. [Bus Master가 오래 꺼져](bus-master-disable.md#너무-오래-켜지지-않을-때) 버린 쓰기와 [네임스페이스를 분리하면서](namespace-attachment.md#끝나지-않은-명령의-중단) 중단한 쓰기도 같다. 변경 명령을 다시 보내면 성공할 수 있다.

### 전환이 너무 오래 걸릴 때

`[제품]` 관리 명령이 한없이 기다리면 호스트가 시간 초과로 리셋을 걸고, 아직 못 쓴 데이터까지 위험해진다.

- `[제품]` **변경 명령을 가져온 때부터 10초(T_wp)** 안에 먼저 가져온 쓰기와 캐시 기록을 모두 마치지 못하면, **보호 상태를 바꾸지 않고 변경 명령을 Internal Error로 중단한다.** 1단계와 2단계에 한도를 따로 두지 않고 합쳐서 잰다. 예전에는 먼저 가져온 쓰기를 한도 없이 기다렸으나 제품 담당자가 바꿨다(2026-12-27).
- `[결정]` 앞의 변경 명령을 기다린 시간, Sanitize 명령 때문에 미뤄진 시간, Bus Master가 꺼져 있던 시간, [HMB를 끄느라 붙들린 쓰기](host-memory-buffer.md#회수가-길어질-때)를 기다린 시간도 모두 넣는다. 호스트의 시간 초과도 그동안 흐르기 때문이다.
- `[결정]` 3단계는 10초가 지나기 전에 상태 적용을 끝낼 수 있을 때만 시작한다. 중단한 뒤에 상태가 바뀌면 안 된다.
- `[결정]` NSID=FFFFFFFFh이면 모든 네임스페이스를 합쳐 한 번만 재고, 넘으면 어느 네임스페이스도 바꾸지 않는다.
- `[결정]` DNR은 0으로 둔다. 남은 쓰기는 중단하지 않고 평소대로 완료한다. 캐시에 남은 데이터는 버리지 않고 계속 매체에 기록하며, 붙들어 둔 나중 쓰기는 정상 처리한다.
- `[제품]` 이 중단도 [Internal Error의 횟수](internal-error.md#세는-범위)에 넣는다. 10분 안에 네 번이면 Persistent Internal Error가 나간다.
- `[결정]` 캐시 기록을 시작하면 이 네임스페이스의 데이터를 다른 내부 작업보다 먼저 기록한다.
- `[결정]` 이 한도 때문에 캐시의 양을 줄이지 않는다. 캐시에는 [14초 안에 기록할 수 있는 만큼](controller-enable-reset.md#capto에-넣어야-하는-시간)까지 쌓일 수 있으므로, 캐시가 거의 차 있으면 정상인 드라이브에서도 10초를 넘겨 중단될 수 있다. 드문 전환 때문에 평소의 쓰기 성능을 낮추지 않기 위해서다. 남은 데이터는 계속 기록되므로 호스트가 다시 보내면 성공하기 쉽다. 이 점을 제품 문서에 적는다.

| 변경 명령을 가져온 때부터 | 결과 |
|---|---|
| 먼저 가져온 쓰기가 3초에, 캐시 기록이 8초에 끝남 | 보호를 적용하고 성공 |
| 먼저 가져온 쓰기가 6초에 끝나고 캐시 기록에 5초가 더 필요함 | 10초에 Internal Error. 상태는 그대로 |
| 먼저 가져온 쓰기가 10초가 되어도 끝나지 않음 | 10초에 Internal Error. 쓰기는 계속 처리한다 |

### 나중에 가져온 쓰기

- `[결정]` 매체를 바꾸는 명령이 변경 명령보다 늦게 가져온 것이면, 변경 명령의 결과가 정해질 때까지 실행하지 않는다. 가져온 뒤 붙들어 둘지, 가져오기를 미룰지는 구현에서 정한다.

| 변경 명령의 결과 | 나중에 가져온 쓰기 |
|---|---|
| 성공 | Namespace is Write Protected로 중단 |
| 실패하거나 없어짐 | 정상 처리 |

- Read, Verify, Compare 등 매체를 바꾸지 않는 명령은 기다리게 하지 않는다.

예: Write 1을 가져옴 → 변경 명령을 가져옴 → 다른 컨트롤러가 Write 2를 가져옴. Write 1을 완료하고 캐시를 내려 쓴 뒤 변경 명령을 성공으로 완료한다. Write 2는 Namespace is Write Protected로 중단한다.

### 전환 중에 생기는 일

- `[결정]` 캐시 내용을 매체에 기록하지 못하면 변경 명령을 Internal Error로 중단하고 상태를 바꾸지 않는다.
- 변경 명령을 Internal Error로 중단하면 [internal-error.md](internal-error.md)에 따라 횟수에 넣고 비동기 이벤트를 보낸다. `[제품]`
- `[결정]` 상태를 적용하기 전에 Abort 명령이 변경 명령을 지정하면, 상태를 바꾸지 않고 Command Abort Requested로 완료한다.
- `[결정]` 상태를 적용하기 전에 변경 명령을 받은 컨트롤러에 Controller Level Reset이 일어나거나 전원이 끊기면, 그 명령은 없어지고 상태는 바뀌지 않는다. 다른 컨트롤러가 리셋되면 그 컨트롤러의 쓰기는 더 기다리지 않는다.
- `[결정]` 변경 명령을 받은 컨트롤러가 셧다운 알림을 받으면 [shutdown.md](shutdown.md#남은-명령-처리하기-정상-셧다운)에 따라 처리한다. 상태를 적용하기 전에 CQE 없이 버려지면 상태는 바뀌지 않는다.
- `[결정]` 포맷 명령의 대상인 네임스페이스에 변경 명령이 오면 [포맷 명령이 끝날 때까지](format-nvm.md#기다리거나-포맷하는-동안-생기는-일) 적용하지 않는다. 기다린 시간도 10초 한도에 넣는다.
- `[결정]` 같은 네임스페이스의 변경 명령이 또 들어오면 앞의 것이 끝난 뒤 처리한다. 그동안 Get Features는 바뀌기 전 상태를 반환한다.
- 전환 중에 Sanitize 명령이 들어오면 [sanitize-command.md](sanitize-command.md#기다리는-동안-상황이-바뀌면)에 따라 변경 명령의 적용과 완료를 미룬다. `[제품]` 이때도 나중에 가져온 쓰기는 먼저 풀지 않고, 변경 명령이 완료될 때까지 계속 미룬다. Sanitize는 남은 명령을 750 ms까지만 기다린 뒤 시작하므로 서로 끝없이 기다리지 않는다.
  - 먼저 가져온 쓰기는 그동안에도 계속 수행한다.
  - sanitize가 시작되면 변경 명령을 Sanitize In Progress로 중단하고 상태를 바꾸지 않는다. 미룬 쓰기도 실행하지 않고 Sanitize In Progress로 중단한다. [8.15.1]
  - Sanitize가 시작되지 않고 없어지면 변경 명령을 이어서 처리한다. "먼저 가져온" 쓰기의 기준은 처음 정한 그대로이고, 미룬 쓰기는 위 표에 따라 변경 명령의 결과대로 처리한다.
- `[결정]` 3단계의 적용이 이미 끝났으면 CQE를 올리기 전이라도 보호된 것이다. 이때 들어온 Sanitize는 Namespace is Write Protected로 거절한다.

## 상태가 바뀌었을 때의 보고

- Identify Namespace의 NSATTR(바이트 99) 비트 0은 쓰기 보호 중이면 1이다. 매체 오류 등 [다른 이유](media-write-block.md)로 모든 쓰기가 실패하는 경우에도 1이다. [5.15.2.1]
- NSATTR이 바뀌면 Changed Namespace List 로그에 넣고, Namespace Attribute Changed 알림이 켜진 컨트롤러는 그 비동기 이벤트를 [모아서 보낸다](namespace-change-notice.md#모아서-보내기). [5.2, 5.14.1.4]

쓰기 보호 때문에 읽기 전용이 된 것은 매체 이상이 아니다. 다음을 1로 설정하거나 보고하지 않는다. 전원을 껐다 켜서 상태가 저절로 바뀐 경우도 같다.

| 위치 | 근거 |
|---|---|
| SMART / Health Information 로그의 Critical Warning 비트 3 | [5.14.1.2, 8.19.1] |
| 같은 로그의 Endurance Group Critical Warning Summary 비트 3 | [5.14.1.2] |
| Endurance Group 로그의 Critical Warning 비트 3 | [5.14.1.9] |
| 비동기 이벤트 NVM subsystem Reliability (SMART / Health Status 00h) | [5.2] |

[장애 표시등](fault-indicator.md)도 켜지 않는다. `[제품]`

쓰기 보호와 별개로 매체가 정말 읽기 전용이 되었다면 정상적으로 보고한다. 막고 푸는 조건은 [media-write-block.md](media-write-block.md)에 있다.

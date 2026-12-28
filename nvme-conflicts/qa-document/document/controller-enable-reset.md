# 컨트롤러 활성화와 리셋

CC.EN과 CSTS.RDY의 동작을 다룬다. 이 문서에서 "Controller Reset"은 CC.EN이 1에서 0으로 바뀌어 일어나는 리셋이다. "Controller Level Reset"은 Controller Reset, NVM Subsystem Reset, Conventional Reset, Function Level Reset을 모두 가리킨다. [7.3.2]

## 기본 동작

| CC.EN | 동작 [3.1.5, 3.1.6] |
|---|---|
| 0 → 1 | 활성화를 시작하고, 명령을 처리할 준비가 되면 RDY를 1로 올린다 |
| 1 | Submission Queue Tail Doorbell 쓰기에 따라 명령을 처리한다 |
| 1 → 0 | Controller Reset을 하고, 다시 활성화될 준비가 되면 RDY를 0으로 내린다 |
| 0 | 명령을 처리하지 않고 CQE도 올리지 않는다 |

- 네임스페이스에 접근할 준비가 되기 전에도 RDY를 1로 올릴 수 있다. [3.1.5] 우리 제품은 갑자기 전원이 끊긴 뒤의 [위치 정보 복구](power-loss-recovery.md)가 오래 걸리면 그렇게 한다. `[제품]` 반대로 [네임스페이스를 지우던 중이었으면](namespace-management.md#삭제하다가-전원이-끊겼을-때) 다 지울 때까지 RDY를 올리지 않는다. `[제품]`
- 전원이 들어온 뒤 처음 활성화할 때는 [전원 차단 보호 회로의 충전](power-loss-protection.md#첫-활성화에서-충전-기다리기)을 기다린다. `[제품]`
- EN을 끄는 쓰기에 셧다운 알림이 함께 있거나 그 앞뒤로 [따로 오면](shutdown.md#알림과-en0이-따로-왔을-때) RDY를 내리기 전에 [캐시를 매체에 기록](shutdown.md#en을-끄는-쓰기에-알림이-함께-올-때)한다.

## Controller Reset에서 할 일

EN을 0으로 쓴 것을 받은 순간부터 새 명령을 가져오지 않고 CQE도 올리지 않는다. [3.1.5, 7.3.2]

1. 처리 중인 Admin 명령과 I/O 명령을 멈춘다.
2. I/O Submission Queue와 I/O Completion Queue를 모두 삭제한다.
3. Admin Submission Queue와 Admin Completion Queue의 head와 tail을 초기화한다.
4. 레지스터와 내부 상태(Feature의 현재 값 등)를 기본값으로 되돌린다. Feature는 저장된 값이 있으면 그 값으로 되돌리고, [리셋 뒤에도 유지하는 것](set-features.md#리셋-뒤의-값)(10h, 80h 등)은 그대로 둔다. PMRCTL.EN도 0이 되므로 [PMR이 꺼진다](pmr-operation.md#controller-reset). [HMB](host-memory-buffer.md#리셋-전원-셧다운)는 꺼지며 RDY를 내린 뒤에는 접근하지 않는다. 진행 중인 [Boot Partition 읽기](boot-partition.md#읽기)는 멈춘다. [CMB의 내용](cmb-registers.md#켠-뒤-쓰지-않은-위치-읽기)은 비운다.
   Streams Directive는 같은 호스트의 다른 활성화된 컨트롤러가 없는 네임스페이스에서 [꺼진다](directives.md#상태가-없어지는-때). [9.2.2.1]
5. 하드웨어가 idle 상태가 되고 다시 활성화될 준비가 되면 RDY를 0으로 내린다.

되돌리지 않는 것 [3.1.5, 7.3.2]

- AQA, ASQ, ACQ
- CMBMSC, PMRMSCL, PMRMSCU
- PCI Express 레지스터(MMIO의 MSI-X 레지스터 포함)
- PMRSTS.ERR. PCI Function이 리셋될 때까지 유지한다 [3.1.20]

### 레지스터를 되돌리는 시점

- `[결정]` CC, INTMS/INTMC의 마스크 등 호스트가 쓰는 레지스터는 EN을 0으로 쓴 것을 받은 즉시 기본값으로 되돌린다. 그 뒤에 호스트가 쓴 값은 리셋이 끝날 때 지우지 않는다. 리셋 중에 호스트가 다음 활성화를 준비하며 쓴 설정이 사라지지 않게 하기 위해서다.
- RDY와 SHST는 이 규칙의 예외이다. RDY는 5단계에서 내리고, SHST는 [shutdown.md](shutdown.md)를 따른다.

### 데이터 보존

- Controller Reset 전에 I/O Completion Queue에 CQE를 올린 명령의 데이터는 잃지 않는다. [3.1.5]
- `[결정]` 휘발성 쓰기 캐시에 있는 데이터는 캐시에 그대로 두어도 되고 매체에 기록해도 되지만, 버리면 안 된다. 다시 활성화된 뒤의 읽기는 그 데이터를 반환한다. 셧다운 알림이 있으면 반드시 매체에 기록한다.

### Controller Reset이 아닌 Controller Level Reset

- NVM Subsystem Reset, Conventional Reset, Function Level Reset에서는 호스트와의 통신이 바로 끊기므로 RDY를 순서대로 보여 줄 수 없다. 데이터 보존 규칙은 똑같이 지킨다. `[결정]`
- Function Level Reset의 시작 방법과 시간, 다른 컨트롤러에 영향을 주지 않는 조건은 [function-level-reset.md](function-level-reset.md)에 있다.
- PCI 레지스터 공간은 PCI Express 규격대로 되돌린다. AQA, ASQ, ACQ도 기본값으로 되돌린다. [7.3.2]
- CMBMSC는 Function Level Reset에서는 되돌리지 않고, 나머지에서는 되돌린다. PMRMSCL과 PMRMSCU는 모두 되돌린다. [3.1.16, 7.3.2]

## 리셋이 끝나기 전에 다시 켤 때

`[제품]` RDY가 아직 1인데 호스트가 EN을 다시 1로 쓰는 경우이다. 규격은 결과를 정하지 않는다. [3.1.5] RDY를 주기적으로 읽는 호스트가 리셋이 있었다는 것을 놓치지 않게 한다.

1. 하던 리셋을 끝까지 마친다. 도중에 그만두거나 단계를 건너뛰지 않는다. 셧다운 알림에 따른 캐시 기록도 마친다. 기록에 끝내 실패하면 2 이후로 가지 않고 [캐시를 매체에 기록하지 못할 때](shutdown.md#캐시를-매체에-기록하지-못할-때)를 따른다.
2. RDY를 0으로 내린다.
3. RDY=0을 **T_hold** 동안 유지한다. T_hold는 10 ms 이상이고 `[제품]`, 100 ms 이하이다 `[결정]`.
4. 새 활성화를 시작한다. 준비가 되면 RDY를 1로 올린다.

- T_hold는 호스트가 레지스터를 읽어 RDY=0을 볼 수 있는 시간이다. RDY가 0이 된 때부터 잰다. 어떤 경우에도 10 ms보다 짧으면 안 된다.
- T_hold는 리셋이 끝나기 전에 다시 켰을 때만 적용한다. RDY가 0이 된 뒤에 EN을 1로 쓰면 바로 활성화를 시작한다. `[결정]`
- 활성화에는 EN을 1로 쓴 쓰기의 AMS, MPS, CSS와, 활성화를 시작하는 시점의 AQA, ASQ, ACQ를 쓴다. `[결정]`
- `[결정]` EN을 1로 쓴 뒤부터 새 활성화를 시작할 때까지 EN은 1로 읽힌다. 그동안 온 AMS, MPS, CSS 변경은 [EN=1일 때의 규칙](controller-registers.md#cc)대로 무시한다. AQA, ASQ, ACQ 변경도 무시한다.
- `[결정]` 새 활성화를 시작하기 전에 호스트가 EN을 다시 0으로 쓰면 대기 중인 활성화를 취소한다. 리셋은 끝까지 마치고 RDY는 0으로 남는다. EN을 여러 번 껐다 켜도 마지막으로 쓴 값을 따르며, 활성화를 여러 번 쌓아 두지 않는다.
- `[결정]` RDY가 새로 1이 되기 전에 온 Doorbell 쓰기는 버린다. 리셋 전의 RDY=1을 새 활성화의 결과로 착각한 호스트의 쓰기이므로 새 큐에 반영하면 안 된다.

| 시점(예, T_hold가 10 ms일 때) | 호스트 | 컨트롤러 |
|---|---|---|
| 0 ms | EN=0을 씀 | 리셋 시작. RDY=1 |
| 10 ms | EN=1을 씀 | 리셋 계속. RDY=1 |
| 50 ms | | 리셋 끝. RDY=0 |
| 60 ms | | 새 활성화 시작. RDY=0 |
| 준비 완료 | RDY=1을 확인 | RDY=1 |

## 활성화가 끝나기 전에 끌 때

`[결정]` RDY가 아직 0인데 EN을 1에서 0으로 쓰면(규격은 결과를 정하지 않음 [3.1.5]) 활성화를 그만두고 Controller Reset을 한다. RDY는 1로 올라가지 않는다. 이 리셋이 끝나기 전에 EN을 다시 1로 쓰면 리셋을 마친 뒤 활성화를 시작한다. RDY가 이미 계속 0이었으므로 T_hold는 더하지 않는다.

## 잘못된 설정으로 활성화할 때

`[결정]` 다음 상태에서 EN을 1로 쓰면 명령을 처리하지 않고, RDY는 0으로 둔 채 CSTS.CFS를 1로 한다. 규격은 결과를 정하지 않는다. [3.1.5, 3.1.8]

- AMS, MPS, CSS가 예약 값이거나 지원하지 않는 값
- AQA의 ACQS나 ASQS가 0h
- ASQ나 ACQ가 CC.MPS로 정한 페이지 크기에 맞춰 정렬되지 않음
- Admin Queue를 둘 수 없는 곳에 둠. 큐 전체 범위(시작 주소부터 항목 수 × 항목 크기)로 판단한다.
  - Admin Submission Queue가 [CMB 범위](cmb-registers.md#cmb-범위가-켜지는-조건)에 있는데 CMBSZ.SQS=0 `[제품]`
  - Admin Completion Queue가 CMB 범위에 있는데 CMBSZ.CQS=0 `[제품]`
  - 큐 하나가 CMB 안팎에 걸쳐 있는데 CMBLOC.CQMMS=0 `[제품]`
  - 큐가 [PMR 범위](pmr-registers.md#pmr-범위가-켜지는-조건)와 겹침

`[제품]` 이 시점에는 오류를 돌려줄 명령이 없으므로, 호스트가 CAP.TO가 다 지날 때까지 기다리지 않게 CFS를 바로 올린다.

- 활성화를 시작한 때부터 100 ms 안에 CFS를 1로 한다. `[제품]` 보호 회로의 충전이나 다른 초기화가 끝나기를 기다리지 않는다. 위의 다른 잘못된 설정에도 같은 한도를 적용한다. `[결정]`
- `[결정]` 활성화를 시작하는 시점의 CMBMSC, PMRMSCL, PMRMSCU 값으로 판단한다. 리셋이 끝나기 전에 다시 켰다면 T_hold가 지나 새 활성화를 시작할 때이다. 그 뒤에 CMB 범위가 바뀌면 [cmb-use.md](cmb-use.md#큐가-이전-범위에-있을-때)를 따른다.
- CMB 범위가 꺼져 있으면 ASQ와 ACQ는 CMB 밖의 메모리를 가리키므로 여기에 해당하지 않는다. [3.1.16]

호스트가 EN을 0으로 쓰면 Controller Reset을 하고 CFS를 0으로 지운다. 설정을 고쳐 다시 활성화할 수 있다.

## CAP.TO에 넣어야 하는 시간

CAP.TO는 EN을 바꾼 뒤 RDY가 따라 바뀔 때까지 호스트가 기다려야 하는 최악의 시간이다. 단위는 500 ms이다. [3.1.1] `[결정]` 우리 제품은 3Ch(60 × 500 ms = 30초)로 보고한다.

RDY가 30초 안에 바뀌도록 단계마다 다음 한도를 지킨다. `[결정]`

| 단계 | 한도 |
|---|---|
| 리셋과 캐시 기록: EN을 0으로 쓴 때부터 RDY=0까지 | 14초 |
| T_hold: 10 ms 이상 `[제품]` | 100 ms |
| 초기화: 활성화를 시작한 때부터 충전과 전원 차단 뒤의 복구를 뺀 모든 준비가 끝날 때까지. 새 펌웨어의 활성화([멈추기 전의 유예 시간](firmware-update.md#멈추기-전에-알리고-기다리기) 포함)와 [중단된 네임스페이스 삭제](namespace-management.md#삭제하다가-전원이-끊겼을-때)를 마치는 시간 포함 | 14초 |
| 복구 기다리기([T_recovery](power-loss-recovery.md#복구와-rdy)): 500 ms × CAP.TO ÷ 2 `[제품]` | 15초 |
| 충전 기다리기(T_charge): 500 ms × CAP.TO ÷ 2 `[제품]` | 15초 |

| 경우 | 최악의 시간 |
|---|---|
| EN 1 → 0 | 14초 |
| EN 0 → 1, 전원 인가 후 처음 | 15초. 초기화, 충전, 복구를 동시에 진행하므로 셋 중 가장 긴 것이다 |
| EN 0 → 1, 그 밖의 경우 | 15초. 복구가 남아 있지 않으면 14초 |
| EN 0 → 1, 리셋이 끝나기 전 | 14초 + 100 ms + 15초 = 29.1초 |

- 초기화를 충전이나 복구가 끝난 뒤에 시작하면 안 된다. 기다리는 동안 나머지 준비를 함께 진행한다. `[결정]`
- `[결정]` 매체에 아직 기록하지 않은 캐시 데이터의 양은 14초 안에 리셋과 함께 모두 기록할 수 있는 만큼으로 제한한다. [슬롯 전력 한도](power-limits.md#낮추기)로 느려졌으면 느려진 속도로 계산한다.
- 한도를 넘더라도 [셧다운할 때의 순서](shutdown.md#en을-끄는-쓰기에-알림이-함께-올-때)는 바꾸지 않는다. 캐시 기록이 끝나기 전에 RDY를 내리지 않는다.
- CAP.TO를 바꾸면 T_charge와 T_recovery도 함께 바뀐다. 위 한도를 모두 다시 확인한다. 리셋과 캐시 기록의 한도와 T_hold를 더한 값이 CAP.TO의 절반보다 작아야 한다. 그래야 리셋이 끝나기 전에 다시 켜도 CAP.TO 안에 RDY=1이 된다.

규격 3.1.6절은 "CAP.TO seconds"라고 적었지만 필드의 단위는 3.1.1절의 500 ms이다. 500 ms 단위로 계산한다.

## 호스트가 지키는 전제

- EN을 1로 쓴 뒤 RDY가 1이 될 때까지 명령을 제출하지 않는다. RDY를 적어도 CAP.TO 동안 기다린다. [3.1.6]
- 초기화 순서와 리셋 뒤에 할 일은 [initialization.md](initialization.md)에 있다.

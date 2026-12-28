# 인터럽트 보내기

언제 어떤 순서로 인터럽트를 보내는지 다룬다. [7.5] MSI와 MSI-X의 레지스터와 방식의 선택은 [pci-interrupt-capabilities.md](pci-interrupt-capabilities.md), INTMS와 INTMC는 [interrupt-mask.md](interrupt-mask.md)에 있다.

이 문서에서 "확인 안 한 CQE"는 컨트롤러가 올렸지만 호스트가 아직 CQyHDBL로 꺼냈다고 알리지 않은 CQE이다. [섀도 도어벨](doorbell-buffer-config.md#completion-queue)을 쓰는 큐는 섀도의 Head로 판단한다.

## 핀과 MSI

- vector마다 내부 상태 비트(IS)를 하나 둔다. 호스트에는 보이지 않는다. 다음이 모두 참이면 1이다. [7.5.1]
  1. 이 vector를 쓰는 Completion Queue에 확인 안 한 CQE가 있다.
  2. 그 Completion Queue가 Create I/O Completion Queue에서 인터럽트를 켰다(IEN=1). Admin Completion Queue는 늘 켜진 것이다.
  3. INTMS로 막히지 않았다.

| 방식 | IS에 따른 동작 [7.5.1, Figure 439] |
|---|---|
| 핀 | IS가 하나라도 1이면 인터럽트 선을 켠다. 모두 0이면 끈다 |
| MSI | IS 비트가 0에서 1로 바뀌거나, 막힌 vector를 풀었을 때 확인 안 한 CQE가 있으면 메시지를 **반드시** 보낸다. 호스트가 CQE를 일부만 확인해 확인 안 한 것이 남아도 새 메시지를 보낸다 |

- 핀에서는 선 하나가 계속 켜져 있지만, MSI에서는 이런 변화가 있을 때마다 새 메시지를 보내므로 메시지가 여러 번 나갈 수 있다. [7.5.1]
- 새 CQE로 IS가 1이 되는 시점은 [병합](#인터럽트-병합)으로 늦출 수 있다. `[결정]`
- MSICAP.MC.MMC는 필요한 vector 수를 2의 거듭제곱으로 올려 보고한다. 예: 세 개가 필요하면 010b(네 개)이다. [7.5.1.2] 우리 제품의 값은 [pci-interrupt-capabilities.md](pci-interrupt-capabilities.md#msi-msicap)에 있다.

## 인터럽트 병합

Interrupt Coalescing(FID 08h)과 Interrupt Vector Configuration(FID 09h)이다. PCIe의 I/O 컨트롤러에서 두 Feature의 Set Features와 Get Features는 필수이다. [7.1.1, 7.5]

| FID | CDW11 | 필드 [5.21.1.8, 5.21.1.9] |
|---|---|---|
| 08h | 비트 15:08 | TIME. 인터럽트를 늦출 수 있는 최대 시간. 100 µs 단위 |
| 08h | 비트 07:00 | THR. 모을 CQE 수. 0's based |
| 09h | 비트 16 | CD. 1이면 이 vector에 병합을 적용하지 않는다 |
| 09h | 비트 15:00 | IV. 설정할 interrupt vector |

- Get Features는 같은 형식으로 CQE Dword 0에 반환한다. 09h는 CDW11의 IV로 vector를 고른다.
- 기본값은 TIME=0h, THR=0h, CD=0이다. [5.21.1.8, 5.21.1.9] `[결정]` 08h는 [저장할 수 있고](set-features.md#저장-sv1), 09h는 저장할 수 없다.
- 09h에서 IV가 지원 범위 밖이거나 그 vector를 쓰는 I/O Completion Queue가 없으면 Invalid Field in Command로 중단한다. 규격의 권장이며 그대로 따른다. `[결정]` [5.21.1.9]

규격은 두 값을 쓰는 방법을 구현에 맡긴다. [7.5] `[결정]` 우리 제품은 다음과 같이 한다.

- vector마다 따로, 인터럽트를 보내지 않은 CQE를 모은다. 다음 중 먼저 일어난 때 인터럽트를 하나 보낸다.
  - 모은 CQE가 THR + 1개가 됨
  - 모은 첫 CQE를 올린 때부터 TIME이 지남
  - [처리 중인 명령이 적음](#처리-중인-명령이-적을-때)
- TIME이나 THR이 0h이거나 CD=1이면 병합하지 않고 CQE를 올리자마자 보낸다.
- `[제품]` **매체 오류(SCT 2h)로 끝난 I/O의 CQE는 모으지 않고 바로 인터럽트를 보낸다.** 호스트가 다른 복사본에서 데이터를 되살리는 일이 병합 시간만큼 늦어지지 않게 한다. 성공이 아닌 다른 상태의 CQE도 똑같이 한다. 규격의 권장이다. `[결정]` [5.21.1.8]
  - `[결정]` 같은 vector에 모아 둔 CQE도 이 인터럽트로 함께 알리고, 모으기를 처음부터 다시 시작한다.
  - `[결정]` 기다리지 않는 것은 병합뿐이다. 막힌 vector는 평소대로 밀린 것으로 두고, [Function Mask가 풀릴 때](#function-mask가-풀릴-때)의 순서도 앞당기지 않는다.
- **Admin Completion Queue의 인터럽트는 늦추지 않는다.** [7.5, 5.21.1.9] vector 0을 I/O Completion Queue와 함께 쓰고 있어도 Admin의 CQE를 올리면 바로 보낸다.
- 모은 CQE가 있는 Completion Queue를 삭제하면 [삭제를 완료하기 전에 인터럽트를 보낸다](queue-reset.md#병합으로-못-보낸-인터럽트). `[제품]`
- 인터럽트 방식이 바뀌어도 설정을 유지한다.
- 호스트는 vector를 쓰는 I/O Completion Queue를 만든 뒤에 09h를 설정해야 한다. (필수) [5.21.1.9]

### 큐가 없어진 vector의 CD

`[제품]` 나중에 그 vector를 다른 용도의 큐에 다시 쓸 때 예전 설정이 남아 있으면 안 된다. 어떤 vector를 쓰던 I/O Completion Queue가 **모두** 지워지면 그 vector의 CD를 0으로 되돌린다.

- 같은 vector를 쓰는 I/O Completion Queue가 하나라도 남아 있으면 그대로 둔다.
- `[결정]` I/O Completion Queue만 센다. vector 0은 Admin Completion Queue가 계속 쓰지만, 이를 쓰던 I/O Completion Queue가 모두 지워지면 되돌린다. IEN=0인 큐도 센다.
- `[결정]` 마지막 큐를 지우는 Delete I/O Completion Queue의 CQE를 올리기 전에 되돌린다. [병합으로 못 보낸 인터럽트](queue-reset.md#병합으로-못-보낸-인터럽트)를 먼저 보낸다. 삭제가 실패하면 되돌리지 않는다.
- 큐를 지우고 같은 vector로 다시 만드는 호스트는 큐를 만든 뒤 CD를 다시 설정해야 한다. `[제품]`
- 08h의 TIME과 THR은 vector마다 있는 값이 아니므로 바꾸지 않는다. Set Feature 이벤트도 남기지 않는다. `[결정]`

예: vector 3을 CQ 1과 CQ 2가 쓰고 CD=1이다. CQ 1을 지우면 CD는 1, CQ 2까지 지우면 0이 된다.

### 처리 중인 명령이 적을 때

`[제품]` 가벼운 부하에서는 병합 개수가 찰 일이 없어, 병합 시간만큼 지연만 늘어난다.

- `[제품]` CQE를 올렸을 때 그 Completion Queue의 미완료 명령이 **3개 이하**이면, 병합 설정과 관계없이 바로 인터럽트를 보낸다. 같은 vector에 모아 둔 CQE도 이 인터럽트로 함께 알린다.
- `[제품]` vector가 아니라 Completion Queue마다 센다. 그 큐에 연결된 모든 Submission Queue의 미완료 명령을 합친다. 같은 vector를 쓰는 다른 Completion Queue의 명령은 넣지 않는다.
- `[결정]` "미완료 명령"은 호스트가 제출한 것을 컨트롤러가 알고 있고 아직 CQE를 올리지 않은 명령이다. 큐에 있지만 아직 가져오지 않은 명령도 센다. 방금 완료한 명령과, [멈춘 큐](invalid-doorbell.md#submission-queue-멈추기)의 가져오지 않을 명령은 넣지 않는다.
- `[결정]` CQE를 올릴 때마다 새로 판단한다. 따라서 몰렸던 명령이 줄어들어 마지막 몇 개가 끝날 때도 기다리지 않는다.
- 막힌 vector이면 평소대로 [밀린 것으로 둔다](#function-mask가-풀릴-때).

예 (THR=15, TIME=10, 즉 1 ms. CQ 1을 SQ 1과 SQ 2가 쓰고, CQ 2는 같은 vector를 쓴다)

| CQ 1에 CQE를 올린 뒤의 미완료 명령 | 결과 |
|---|---|
| SQ 1에 0개, SQ 2에 0개 | 바로 보낸다. 1 ms를 기다리지 않는다 |
| SQ 1에 2개, SQ 2에 1개 | 합쳐서 3개. 바로 보낸다 |
| SQ 1에 2개, SQ 2에 2개 | 합쳐서 4개. 병합 설정대로 모은다 |
| SQ 1과 SQ 2에 0개, CQ 2에 30개 | CQ 2의 것은 세지 않는다. 바로 보낸다 |

## MSI-X

- 메시지를 보내기 전에 Function Mask와 그 vector의 Mask 비트가 모두 0인지 확인한다. 하나라도 1이면 보내지 않고 PBA의 Pending 비트를 1로 한다. 둘 다 0이 되면 보내고 Pending 비트를 지운다. [7.5.2]
- `[결정]` vector의 Mask 비트 하나가 풀렸을 때는 바로 보낸다.

### Function Mask가 풀릴 때

`[제품]` 작은 번호의 vector는 부팅 프로세서에 몰려 있어, 밀린 인터럽트를 한꺼번에 보내면 그 프로세서로 다 쏟아진다.

MSIXCAP.MXC.FM이 1에서 0으로 바뀌었을 때 밀린 vector가 여러 개이면 다음 순서로 보낸다.

1. Admin Completion Queue의 vector 0을 바로 보낸다.
2. 나머지는 번호가 큰 vector부터 **T_unmask** 간격으로 하나씩 보낸다. `[결정]` 첫 번째는 vector 0을 보내고 T_unmask 뒤에 보낸다. vector 0이 밀려 있지 않으면 바로 보낸다.

- 간격은 2 µs 이상이어야 한다. `[제품]` `[결정]` T_unmask는 10 µs로 한다. vector 64개가 밀렸을 때 마지막이 약 0.6 ms 늦다.
- `[결정]` 자기 Mask 비트가 1인 vector는 건너뛰고 밀린 채로 둔다.

보내는 도중에 생기는 일 `[결정]`

| 일 | 처리 |
|---|---|
| 차례를 기다리는 vector에 CQE가 더 올라옴 | 차례가 왔을 때 메시지 하나로 함께 알린다. 가벼운 부하의 [바로 보내기](#처리-중인-명령이-적을-때)도 차례를 앞당기지 않는다 |
| 밀려 있지 않던 vector에 CQE가 올라옴 | 평소대로 보낸다 |
| vector 0에 CQE가 올라옴 | 바로 보낸다. Admin 인터럽트는 늦추지 않는다 [7.5] |
| FM이 다시 1이 됨 | 멈춘다. 못 보낸 vector는 밀린 채로 둔다. 다시 풀리면 1부터 새로 시작한다 |
| 차례를 기다리는 동안 호스트가 그 vector의 CQE를 모두 확인하거나 Completion Queue를 삭제함 | 그래도 보낸다. Pending 비트가 이미 1이었다 |
| Controller Level Reset | 그만둔다 |

예: vector 0, 1, 2, 5, 9가 밀렸고 5는 자기 Mask가 켜져 있다 → 0, 9, 2, 1 순으로 보낸다. 5는 자기 Mask가 풀릴 때 보낸다.

### 응답이 없을 때 한 번 더 보내기

`[제품]` 가상 머신이 옮겨지는 순간에 메시지가 사라지면, 호스트 명령이 타임아웃될 때까지 완료가 묻힌다.

- 조건: MSI-X 메시지를 보낸 때부터 **T_resend**(400 ms)가 지나는 동안 그 Completion Queue의 Head가 한 번도 움직이지 않았고, 메시지로 알린 CQE가 확인 안 한 채 남아 있다.
- 조건이 맞으면 같은 vector의 메시지를 **한 번만** 더 보낸다. 그래도 응답이 없으면 더 보내지 않는다.

나머지 규칙 `[결정]`

- Completion Queue마다 판단한다. 같은 vector를 쓰는 다른 큐의 Head가 움직였어도 이 큐가 그대로이면 보낸다. 다른 큐를 먼저 처리하던 호스트가 이 메시지만 놓쳤을 수 있다. Admin Completion Queue에도 적용한다.
- 시간은 이 큐를 위해 마지막으로 보낸 메시지부터 잰다. 새 CQE로 메시지가 또 나갔으면 그때부터 다시 잰다.
- 다시 보낼 기회는 호스트가 그 큐의 Head를 움직이면 다시 생긴다. 그 전에 새 CQE로 나간 메시지는 "한 번 더"로 치지 않지만, 이미 한 번 더 보낸 뒤라면 기회를 되살리지 않는다.
- 다시 보낼 때 MSI-X 표에서 주소와 데이터를 새로 읽는다. 옮겨진 가상 머신은 표를 바꿔 놓았을 수 있다.
- 막힌 vector이면 보내지 않고 Pending 비트를 1로 한다. 풀릴 때 나가는 메시지가 "한 번 더"를 대신한다.
- BME=0이거나 CSTS.PP=1이거나 D3hot에 있는 시간은 T_resend에 넣지 않는다.
- IEN=0인 Completion Queue와 삭제한 Completion Queue에는 적용하지 않는다. 핀과 MSI에도 적용하지 않는다.
- 오류 로그나 비동기 이벤트로 알리지 않는다.

예

| 상황 | 결과 |
|---|---|
| 0 ms에 메시지. 호스트가 200 ms에 Head를 움직임 | 다시 보내지 않는다 |
| 0 ms에 메시지. 아무 응답이 없음 | 400 ms에 한 번 더 보낸다. 그 뒤로는 보내지 않는다 |
| 0 ms에 메시지, 300 ms에 새 CQE로 또 메시지. 응답이 없음 | 700 ms에 한 번 더 보낸다 |

## 호스트가 지키는 전제

핀과 MSI [7.5.1, 7.5.1.1]

- vector의 인터럽트를 지우려면 그 vector를 쓰는 모든 Completion Queue의 CQE를 확인해야 한다. (필수)
- 다음은 권장이다.
  1. 인터럽트 처리 루틴에서 INTMS에 1을 써 그 vector를 막는다.
  2. 뒤로 미룬 처리에서 CQE를 모두 처리하고 CQyHDBL을 쓴다.
  3. INTMC에 1을 써 푼다.
- MSI에서는 CQE를 처리하는 동안 그 vector를 막아, 쓸데없거나 놓친 인터럽트를 피한다. (권장)

MSI-X

- 같은 목적으로 MSI-X의 마스크 표를 쓴다. (권장) [7.5.2]
- 인터럽트를 받았는데 새 CQE가 없을 수 있다. [한 번 더 보낸 메시지](#응답이-없을-때-한-번-더-보내기)일 수 있으므로 오류로 보지 않는다. `[제품]`

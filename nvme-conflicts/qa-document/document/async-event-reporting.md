# 비동기 이벤트를 알리는 순서와 보관

어떤 이벤트를 어느 AER로 알리고, 못 알린 이벤트를 어떻게 두는지 정한다. 명령과 이벤트의 목록은 [async-event-request.md](async-event-request.md)에 있다.

## 용어

| 용어 | 뜻 |
|---|---|
| 보관한 이벤트 | 생겼지만 아직 AER의 CQE로 알리지 않은 이벤트 |
| 가려진 유형 | 이벤트를 하나 알렸고 호스트가 아직 그 이벤트를 해소하지 않은 유형 |
| 같은 이벤트 | Asynchronous Event Type, Information, Log Page Identifier가 모두 같은 이벤트. 원인이 된 큐나 명령이 달라도 같다 `[결정]` |

보관한 이벤트와 가려진 유형은 컨트롤러마다 따로 관리한다. `[결정]`

## 알리는 조건

대기 중인 AER이 있고 알릴 수 있는 이벤트가 있으면 바로 AER 하나를 완료해 이벤트 하나를 알린다. 알릴 수 있는 이벤트가 없어질 때까지 되풀이한다.

"알릴 수 있는 이벤트"는 보관한 이벤트 가운데 다음에 해당하지 않는 것이다.

- 유형이 가려져 있다. [5.2]
- 공급사 고유 이벤트인데 [대기 중인 AER이 하나뿐이다](#마지막-aer-남겨-두기). `[제품]`

`[결정]` 어떤 이벤트를 알릴지는 CQE를 올리기 직전에 고른다. Admin Completion Queue에 자리가 없어 기다렸다면 자리가 난 때의 상태로 고른다. 대기 중인 AER의 수는 CQE를 올리지 않은 AER의 수이다.

## 고르는 순서

`[제품]` 하나를 알리면 같은 유형의 나머지가 가려지므로, 지금 상태에 가장 가까운 것을 먼저 보여 준다.

1. 유형은 다음 순서로 고른다. `[제품]`

| 순서 | 유형 | Asynchronous Event Type |
|---|---|---|
| 1 | SMART / Health status | 001b |
| 2 | Error status | 000b |
| 3 | I/O Command Set specific status (NVM 커맨드셋 고유) | 110b |
| 4 | Notice | 010b |
| 5 | Vendor specific | 111b |

2. 같은 유형 안에서는 **나중에 생긴 것**을 고른다. `[제품]` [합친 이벤트](#같은-이벤트-합치기)는 마지막으로 생긴 때를 기준으로 한다. `[결정]`

- `[제품]` 예외: [이미 떠 있는 SMART 경고의 통지를 켜서](async-event-request.md#이벤트가-생기는-때) 한꺼번에 생긴 이벤트끼리는 Temperature Threshold가 먼저이다. `[결정]` 한 Set Features로(또는 리셋 뒤 기본값의 적용으로) 생긴 것은 생긴 때가 같다고 보고, 그 안에서 온도, Spare Below Threshold, NVM subsystem Reliability 순으로 고른다.
  - `[제품]` 이 예외는 통지를 켤 때 이미 걸려 있던 경고끼리만 적용한다. `[결정]` 그 뒤에 새로 생긴 SMART 경고는 위의 "나중에 생긴 것" 규칙대로 먼저 알린다.
- 유형의 순서는 Asynchronous Event Type 값의 순서가 아니다.
- Persistent Internal Error에도 예외를 두지 않는다. `[제품]` 더 나중에 생긴 다른 Error status 이벤트가 있으면 그것을 먼저 알린다. 가려진 Persistent Internal Error는 [해소할 때 다시 판단한다](internal-error.md#이벤트-보내기).

## 마지막 AER 남겨 두기

`[제품]` 호스트가 알지도 못하는 이벤트에 마지막 AER을 써 버리면, 바로 뒤에 매체 경고가 생겨도 제때 알릴 방법이 없다.

- 대기 중인 AER이 하나뿐이면 공급사 고유 이벤트를 알리는 데 쓰지 않는다. 다른 유형에는 쓴다.
- 알리지 못한 공급사 고유 이벤트는 보관한다. AER이 더 와서 둘 이상이 되면 알린다.
- AER이 하나도 없다가 하나가 왔을 때도 같다. 규격은 보관한 이벤트를 다음 AER의 응답으로 쓰도록 권장(should)하지만 이 경우에는 따르지 않는다. `[제품]` [5.2]
- AER을 늘 하나만 두는 호스트에는 공급사 고유 이벤트를 알리지 않는다. `[제품]` 그 호스트는 공급사 로그를 직접 읽어야 한다.

## 보관

- 알리도록 켜져 있는 이벤트가 생겼는데 바로 알리지 못하면 보관했다가 알린다. 규격의 권장이며 그대로 따른다. `[결정]` [5.2]
- 유형이 다른 이벤트도, 유형은 같지만 서로 다른 이벤트도 모두 보관한다. `[결정]` 같은 이벤트는 합치므로 종류마다 한 자리면 된다. 자리가 모자라 이벤트를 버리는 일이 없어야 한다.
- `[결정]` 보관하는 동안 원인이 사라져도(예: 온도가 내려감) 버리지 않는다.
- 다음 때에는 보관한 이벤트를 버린다.

| 때 | 버리는 이벤트 |
|---|---|
| 호스트가 [로그를 읽어 해소함](#해소) | 그 로그를 쓰는 이벤트 [5.2]. 로그 04h는 [끝까지 읽었을 때만](namespace-change-notice.md#일부만-읽었을-때) |
| 호스트가 [설정에서 끔](async-event-request.md#이벤트가-생기는-때) | 그 이벤트 |
| sanitize 시작 | [sanitize 완료 이벤트](sanitize-operation.md#시작할-때-할-일) [5.24] |
| 컨트롤러의 Controller Level Reset | 그 컨트롤러의 모든 이벤트. 가려진 유형도 모두 푼다 `[결정]` |
| 전원 차단 | 모두 [5.2] |

- `[결정]` Controller Level Reset이 시작된 뒤에 생긴 이벤트(예: Firmware Image Load Error, 그동안 끝난 sanitize)는 버리지 않고 보관했다가, 다시 활성화된 뒤 온 AER로 알린다.

## 같은 이벤트 합치기

- 보관한 이벤트가 있는데 같은 이벤트가 또 생기면 새로 쌓지 않고 하나로 합친다. 호스트에는 한 번만 알린다. `[제품]` 규격도 허용한다. [5.2]
- 합칠 때마다 [합친 횟수 로그](async-event-merge-log.md)의 그 이벤트 값을 1 늘린다. `[제품]`
- `[결정]` 이미 알렸지만 해소되지 않은 이벤트가 또 생기면, 알린 것과 합치지 않고 새로 보관한다. 그 뒤에 또 생긴 것부터 합치고 센다.
- 이벤트를 합쳐도 Error Information 로그의 항목은 발생할 때마다 남긴다. `[결정]`

## 해소

- 이벤트에 적힌 로그를 호스트가 Get Log Page로 Retain Asynchronous Event=0으로 읽어 성공으로 완료되면 이벤트가 해소되고, 그 유형이 다시 풀린다. [5.2, Figure 191]
- 그 로그를 쓰는 보관한 이벤트도 함께 버린다. 호스트가 로그에서 이미 본 것이다. [5.2] 로그 데이터를 만든 뒤에 생긴 이벤트는 남긴다. `[결정]` 예외로 Persistent Internal Error는 [다시 판단한다](internal-error.md#이벤트-보내기).
- 유형이 같아도 다른 로그를 쓰는 보관한 이벤트는 남는다. 유형이 풀리면 알린다. `[결정]` 예: 로그 04h를 읽으면 Namespace Attribute Changed만 해소되고, 가려져 있던 Firmware Activation Starting은 그때 알린다.
- 알린 이벤트의 로그가 아닌 다른 로그를 읽으면 유형은 풀리지 않는다.
- Retain Asynchronous Event=1이거나 명령이 실패하면 아무것도 해소하지 않는다. [Figure 191]
- `[결정]` 로그의 일부만 읽어도 해소한다. 단, Changed Namespace List(04h)의 일부만 읽었으면 유형만 풀고 [보관한 이벤트는 버리지 않는다](namespace-change-notice.md#일부만-읽었을-때).

## 예

대기 중인 AER이 없는 동안 Transient Internal Error(04h), Temperature Threshold, Namespace Attribute Changed, Invalid Doorbell Write Value(01h), 공급사 고유 이벤트가 차례로 생겼다.

| 순서 | 결과 |
|---|---|
| 1. AER 하나가 옴 | Temperature Threshold를 알린다. SMART가 가려진다 |
| 2. AER 하나가 옴 | Invalid Doorbell Write Value를 알린다. Transient보다 나중에 생겼다. Error status가 가려진다 |
| 3. AER 하나가 옴 | Namespace Attribute Changed를 알린다 |
| 4. AER 하나가 옴 | 공급사 고유 이벤트만 남았고 AER이 하나뿐이다. 알리지 않고 AER을 대기시킨다 |
| 5. 온도 경고가 풀렸다 다시 생김 | SMART가 가려져 있어 보관한다 |
| 6. AER이 하나 더 옴 | AER이 둘이다. 하나로 공급사 고유 이벤트를 알리고 하나를 남긴다 |
| 7. 호스트가 로그 01h를 RAE=0으로 읽음 | Error status가 풀린다. 보관한 Transient는 버린다 |

다른 예: Critical Warning 비트 0(spare)과 1(온도)이 이미 1이고 두 통지가 꺼져 있다. AER은 둘이 대기 중이다. 호스트가 두 통지를 함께 켜면 Temperature Threshold를 바로 알린다. Spare Below Threshold는 유형이 가려져 보관하고, 호스트가 로그 02h를 RAE=0으로 읽으면 로그에서 이미 보았으므로 [버린다](#해소).

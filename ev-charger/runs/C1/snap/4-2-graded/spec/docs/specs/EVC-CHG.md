<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# EVC-CHG 커넥터 두 개의 충전 제어

커넥터 A와 B에서 충전의 시작, 기다림, 완료, 정지, 차단과 그때의 전류와 표시등을 정하고, 집 전체 전류가 한도를 넘지 않게 합니다. 충전기를 끊어도 다른 전기 제품만으로 한도를 넘는 것은 제어기가 막을 수 없습니다. 두 커넥터는 똑같이 움직입니다. 그래서 문장은 이름에서 끝의 A, B를 떼고 적습니다. 예를 들어 `Relay`는 커넥터 A를 말할 때 `RelayA`, B를 말할 때 `RelayB`이고, 계약 표에는 두 커넥터의 식이 모두 있습니다. "상대 커넥터"는 A에게는 B, B에게는 A입니다. `HomeLimit`, `HomeLoad`, `Limit`, `LastLoad`, `BadTime`, `LoadOk`, `Room`, `RoomOk`, `PairShare`, `PairOffer`, `JoinLate`, `JoinPress`, `Sharing`, `OverHome`, `Clock`은 두 커넥터가 함께 쓰는 하나의 값입니다. 검증 기준에 상대 커넥터를 따로 적지 않은 것은 상대 커넥터에 차가 없는 때를, 집의 여유를 따로 적지 않은 것은 여유가 넉넉한 때(집 한도 1000, 집 전류 0)를 말합니다. 검증 기준에 예약을 따로 적지 않은 것은 두 커넥터의 예약이 꺼져 있는 때를 말합니다. 여유는 `Room`, 곧 계산에 쓰는 집 한도에서 집 전류를 뺀 값입니다. 문장의 "직전 주기"는 100ms 전에 불린 `ctrl_step`, 직전 값이 없는 첫 주기에는 사전에 적힌 처음 값입니다. 모든 출력은 입력을 읽은 바로 그 주기에 냅니다. 두 대가 나누는 때의 흐름은 이렇습니다. 여유가 6A 이상이면 두 대 모두 충전하며, 12A가 안 되어도 반씩 나눕니다. 한 대가 충전 중일 때 다른 쪽이 새로 붙으려면 충전 중인 쪽의 허용 전류를 먼저 몫까지 낮추고 1초 뒤에 붙입니다(낮출 것이 없고 막 낮춘 것도 아니면 바로 붙입니다). 둘 다 쉬다가 여유 12A 이상에서 같은 주기에 이을 수 있게 되면 A를 먼저 붙이고 10초 뒤에 B를 붙입니다. 두 커넥터가 같은 주기에 새로 시작하면 A를 먼저 붙이고 30초 뒤에 B를 붙입니다. 다 찼던 차가 다시 시작하면 충전 중인 상대에게 10분 뒤에 끼어듭니다. 예약은 이렇게 움직입니다. 예약을 켠 커넥터는 예약 시간 밖에서는 어떤 까닭으로도 충전하지 않고, 예약 시간 안에서는 시작 버튼을 누른 것과 같이 저절로 충전을 원합니다. 그 뒤 집의 여유와 차례는 시작 버튼으로 시작한 충전과 똑같이 따릅니다. 예약 시간 안에 정지, 초과 전류, 다 참 등으로 끝난 충전은 다음 예약 시간까지 저절로 다시 시작하지 않습니다(`Skip`). 예약 시간 밖에서 시작 시각을 기다리는 동안 정지를 누르면 다가오는 예약 시간 한 번을 건너뛰고, 그다음 예약 시간에는 다시 저절로 시작합니다. 건너뛰기로 한 뒤 예약 시간 밖에서 시작을 새로 누르면 건너뛰지 않고, 시작 시각까지 기다렸다가 저절로 시작합니다. 정의식은 서로의 이번 주기 값을 쓰므로 두 커넥터를 한 단계씩 나란히 구합니다. 순서는 `LastLoad`와 `BadTime`과 `RoomOk`, `Window`와 `Closed`, `OverTime`과 `OverCut`, `StartReq`와 `RestCancel`, `Auto`와 `Want`, `RoomTime`과 `ResumeOk`, `Ready`와 `Stay`와 `ResumeNow`, `RefillNow`, `JoinHold`와 `JoinLeft`, `Relay`와 `Paused`와 `Pending`, `Skip`, `Offer`, 나머지입니다. 한 커넥터를 끝까지 구한 뒤 다른 커넥터를 구하면 안 됩니다.

상태: active · 요구사항 71개 · 계약이 있는 요구사항 70개

## 요구사항

### CHG-001 시작 요청으로 충전 시작

**Where** 커넥터 A와 B 각각의 경우, **While** `Car`가 `Request`이고 `RoomOk`가 참이고 `PreWait`와 `JoinHold`가 모두 거짓인 동안, **When** `StartReq`가 참이면, 충전 제어기는 같은 주기에 `Relay`를 참으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 사용자가 시작했고 차가 전기를 요구하며 집에 여유가 있으면 바로 충전되어야 한다
- **검증:** 시험: 집 한도 500, 집 전류 100, 차 상태 2에서 시작을 새로 누른 그 주기에 릴레이 1이 된다. 집 전류가 440이어도 1이고 441이면 0이다. 정지 버튼으로 멈춘 뒤 시작을 계속 누른 채 정지를 떼면 떼어진 것이 읽힌 그 주기에 1이 된다. 집 한도 500, 집 전류 100에서 커넥터 A가 16A 케이블로 160을 받아 충전 중일 때 케이블 320인 B에서 시작을 새로 누르면 낮출 것이 없으므로 그 주기에 둘 다 1, 160이다. A가 5분을 기다리며 쉬는 동안 여유 400에서 B의 시작을 누르면 그 주기에 B는 1, 320이다
- **출처:** REQ-1.2, REQ-1.4-A1, REQ-1.5-A1, REQ-1.2-A2, REQ-1.2-A3, REQ-1.3-A1, REQ-1.4-A5, REQ-2.4, REQ-2.7, REQ-2.2-A3, REQ-2.6-A11, REQ-3.2, REQ-3.5, REQ-3.5-A5, REQ-3.5-A14, REQ-3.3-A7, REQ-2.6-A14, REQ-3.3-A14, REQ-4.5, REQ-3.5-A26, REQ-4.2-A1, REQ-4.2-A2, REQ-4.5-A6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `StartReqA and CarA == 'Request' and RoomOk and not PreWaitA and not JoinHoldA` | `RelayA` | 조건부 증명 |
| C2 | `StartReqB and CarB == 'Request' and RoomOk and not PreWaitB and not JoinHoldB` | `RelayB` | 조건부 증명 |

### CHG-018 기다리던 차가 준비되면 충전 시작

**Where** 커넥터 A와 B 각각의 경우, **While** 직전 주기의 `Pending`이 참이고 `StopBtn`과 `Closed`와 `JoinHold`가 거짓이고 `RoomOk`가 참인 동안, **When** `Car`가 `Request`이면, 충전 제어기는 시작 버튼과 관계없이 같은 주기에 `Relay`를 참으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 시작을 눌러 둔 사용자가 다시 돌아와 누르지 않아도 되게 한다
- **검증:** 시험: 차 상태 1에서 시작을 눌렀다 떼고 60.0초 안에 상태가 2가 되면 집의 여유가 60 이상일 때 그 주기에 릴레이 1이 된다. 상대 커넥터가 충전 중이어서 전류를 먼저 낮춰야 하면 CHG-054를 따른다
- **출처:** REQ-1.2-A1, REQ-1.2-A4, REQ-2.4, REQ-2.7, REQ-3.2, REQ-3.5, REQ-4.5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(PendingA) and CarA == 'Request' and not StopBtnA and not ClosedA and RoomOk and not JoinHoldA` | `RelayA` | 조건부 증명 |
| C2 | `pre(PendingB) and CarB == 'Request' and not StopBtnB and not ClosedB and RoomOk and not JoinHoldB` | `RelayB` | 조건부 증명 |

### CHG-006 충전 계속

**Where** 커넥터 A와 B 각각의 경우, **While** 직전 주기의 `Relay`가 참이고 `Car`가 `Request`이고 `RoomOk`가 참이고 `StopBtn`과 `OverCut`과 `Closed`가 모두 거짓인 동안, 충전 제어기는 `Relay`를 참으로 유지해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 시작한 충전은 끊을 까닭이 생기기 전까지 이어져야 한다
- **검증:** 시험: 집에 여유가 넉넉하고 케이블 200이면 충전 중 측정값이 201이나 210으로 계속되어도 릴레이 1이다. 집 한도 500, 집 전류 300에서 허용 200, 측정값 201이 10초 이어져도 1이다. 충전 중 집의 여유가 200에서 60으로 줄어도, 차가 5초 안에 전류를 줄이면 릴레이는 계속 1이다. 집 전류가 -1로 60.0초 이어져도 1이다. 두 대가 충전 중 여유가 120에서 119, 60으로 줄어도 둘 다 계속 1이다. A가 100으로 혼자 충전 중일 때 B의 시작을 누르거나 쉬던 B의 차가 다시 요구해도 A는 계속 1이다
- **출처:** REQ-1.2, REQ-1.5-A1, REQ-1.5-A4, REQ-1.6-A1, REQ-2.4, REQ-2.4-A1, REQ-2.2-A1, REQ-2.2-A2, REQ-2.2-A6, REQ-2.2-A7, REQ-3.2, REQ-3.5, REQ-3.5-A1, REQ-3.5-A2, REQ-3.5-A3, REQ-3.5-A7, REQ-3.5-A8, REQ-3.5-A9, REQ-3.5-A10, REQ-3.5-A11, REQ-3.2-A1, REQ-3.2-A2, REQ-3.5-A15, REQ-3.5-A16, REQ-3.3-A7, REQ-3.3-A8, REQ-3.5-A18, REQ-3.5-A22, REQ-2.2-A8, REQ-3.3-A12, REQ-3.3-A14, REQ-3.3-A2, REQ-3.3-A11, REQ-4.5, REQ-3.5-A27, REQ-4.5-A4, REQ-4.2-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(RelayA) and CarA == 'Request' and RoomOk and not StopBtnA and not OverCutA and not ClosedA` | `RelayA` | 조건부 증명 |
| C2 | `pre(RelayB) and CarB == 'Request' and RoomOk and not StopBtnB and not OverCutB and not ClosedB` | `RelayB` | 조건부 증명 |

### CHG-003 정지 버튼으로 충전 끝냄

**Where** 커넥터 A와 B 각각의 경우, **When** `StopBtn`이 참이면, 충전 제어기는 시작 버튼이나 차의 상태와 관계없이 같은 주기에 `Relay`와 `Pending`을 모두 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 복합
- **근거:** 누구나 바로 전기를 끊을 수 있어야 하고, 기다리던 요청도 함께 취소되어야 한다
- **검증:** 시험: 충전 중 정지가 읽힌 그 주기에 릴레이 0, 전류 0이 되고, 정지를 누르고 있는 동안 시작을 눌러도 0이다. 두 대가 충전 중일 때 A의 정지를 누르면 그 주기에 A는 0, B는 계속 1이다
- **출처:** REQ-1.4, REQ-1.4-A1, REQ-1.4-A2, REQ-3.2, REQ-3.2-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `StopBtnA` | `not RelayA and not PendingA` | 조건부 증명 |
| C2 | `StopBtnB` | `not RelayB and not PendingB` | 조건부 증명 |

### CHG-004 허용한 전류보다 많이 쓰는 차 차단

**Where** 커넥터 A와 B 각각의 경우, **If** `OverCut`이 참이면, 곧 `OverTime`이 5초를 넘었거나 `OverNow`가 참이면, 충전 제어기는 같은 주기에 `Relay`를 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 복합
- **근거:** 차가 허용한 전류를 지키지 않으면 케이블이 과열되거나 집 차단기가 떨어진다
- **검증:** 시험: 집에 여유가 넉넉할 때 케이블 200에서 측정값 211이 이어지면 50번째 주기까지 릴레이 1이고 51번째 주기에 0이 된다. 그 뒤 시작을 새로 누르기 전까지 0이다. 측정값 210이면 계속 이어져도 끊지 않는다. 집 한도 500, 케이블 320에서 집 전류가 100에서 300으로 늘고 차가 계속 320을 쓰면, 허용이 200으로 바뀐 다음 주기부터 세어 51번째 주기에 0이 된다. A가 320으로 충전 중에 B가 시작해 A의 허용이 200으로 바뀌었는데 A의 차가 계속 320을 쓰면, 바뀐 다음 주기부터 세어 51번째 주기에 A만 0이 된다. 한 대만 충전 중이면 집 한도 500, 집 전류 300에서 200을 받은 지 5초가 넘은 차의 측정값이 211로 이어져도(합계 511) 50번째 주기까지 1이고 51번째 주기에 0이다. 두 대가 집 한도 500, 집 전류 100에서 200씩 받은 지 5초가 넘었을 때 A의 측정값만 220이 되면(합계 520) 5초를 기다리지 않고 그 주기에 A만 0이다. 둘 다 210이면(합계 520) 둘 다 계속 1이다. 두 대가 40씩 받은 지 5초가 넘었고 여유가 80일 때 B는 40, A는 60을 쓰면 합계가 한도를 넘는 그 주기에 A만 0이다
- **출처:** REQ-1.5-A1, REQ-1.5-A4, REQ-2.4-A1, REQ-2.2-A1, REQ-2.2-A3, REQ-3.2, REQ-3.3-A2, REQ-3.2-A2, REQ-3.3-A8, REQ-3.3-A10, REQ-3.5-A20, REQ-3.3-A11, REQ-3.3-A12, REQ-3.3-A13, REQ-3.3-A14, REQ-3.5-A23

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `OverTimeA > ms(5000)` | `not RelayA` | 조건부 증명 |
| C2 | `OverTimeB > ms(5000)` | `not RelayB` | 조건부 증명 |
| C3 | `OverNowA` | `not RelayA` | 조건부 증명 |
| C4 | `OverNowB` | `not RelayB` | 조건부 증명 |

### CHG-025 허용한 전류보다 많이 쓴 시간 세기

**Where** 커넥터 A와 B 각각의 경우, **While** `OverDraw`가 참인 동안, 충전 제어기는 `OverTime`을 직전 주기의 값보다 100ms 늘려야 한다

- **분류:** 안전 · 필수 · EARS 복합
- **근거:** 초과가 얼마나 이어졌는지 알아야 끊을 때를 정할 수 있다
- **검증:** 시험: 집에 여유가 넉넉하고 케이블 200일 때 충전 중 측정값 211이 처음 읽힌 주기에 100ms, 50번째 주기에 5000ms이다. 초과가 이어지는 중에 허용 전류가 또 내려가도 0으로 돌아가지 않고 이어서 센다
- **출처:** REQ-1.5-A1, REQ-2.2-A1, REQ-2.2-A5, REQ-2.4-A2, REQ-3.2, REQ-2.6-A14, REQ-3.3-A12, REQ-3.3-A14, REQ-3.5-A20, REQ-3.3-A8, REQ-3.3-A11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `OverDrawA` | `OverTimeA == pre(OverTimeA) + ms(100)` | 조건부 증명 |
| C2 | `OverDrawB` | `OverTimeB == pre(OverTimeB) + ms(100)` | 조건부 증명 |

### CHG-026 많이 쓴 시간 되돌리기

**Where** 커넥터 A와 B 각각의 경우, **While** `OverDraw`가 거짓인 동안, 충전 제어기는 `OverTime`을 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 이어지지 않은 짧은 초과로 충전이 끊기지 않게 한다
- **검증:** 시험: 케이블 200일 때 측정값 211이 49주기 이어진 뒤 한 주기 210이면 다시 0부터 센다. 초과가 4초 이어지던 중 쉬면 0이 되고, 이은 뒤 0부터 센다
- **출처:** REQ-1.5-A1, REQ-2.2-A4, REQ-2.2-A5, REQ-2.6-A6, REQ-2.4-A2, REQ-3.2, REQ-3.3-A12, REQ-3.3-A14

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not OverDrawA` | `OverTimeA == ms(0)` | 조건부 증명 |
| C2 | `not OverDrawB` | `OverTimeB == ms(0)` | 조건부 증명 |

### CHG-060 허용 전류를 낮춘 때 기록

**Where** 커넥터 A와 B 각각의 경우, **While** 직전 주기와 이번 주기의 `Relay`가 모두 참인 동안, **If** `Offer`가 직전 주기의 값보다 작으면, 충전 제어기는 `LowerAge`를 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 막 낮춘 차에는 줄일 시간을 주고, 그렇지 않은 차는 바로 끊으려면 언제 낮추었는지 알아야 한다
- **검증:** 시험: 충전 중 허용 전류가 320에서 200으로, 또는 200에서 199로 낮아진 그 주기에 0이다
- **출처:** REQ-3.3-A8, REQ-3.3-A9, REQ-3.3-A11, REQ-3.3-A14

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(RelayA) and RelayA and OfferA < pre(OfferA)` | `LowerAgeA == ms(0)` | 조건부 증명 |
| C2 | `pre(RelayB) and RelayB and OfferB < pre(OfferB)` | `LowerAgeB == ms(0)` | 조건부 증명 |

### CHG-061 낮춘 뒤 흐른 시간 세기

**Where** 커넥터 A와 B 각각의 경우, **While** 직전 주기와 이번 주기의 `Relay`가 모두 참이고 `Offer`가 직전 주기의 값 이상인 동안, 충전 제어기는 `LowerAge`를 직전 주기의 값보다 100ms 늘리되 5100에서 멈춰야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 낮춘 지 5초가 지났는지 알아야 한다
- **검증:** 시험: 320에서 200으로 낮춘 주기에 0, 50주기 뒤에 5000, 51주기 뒤부터 5100이다
- **출처:** REQ-3.3-A8, REQ-3.3-A9, REQ-3.3-A11, REQ-3.3-A14

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(RelayA) and RelayA and OfferA >= pre(OfferA)` | `LowerAgeA == min(pre(LowerAgeA) + ms(100), ms(5100))` | 조건부 증명 |
| C2 | `pre(RelayB) and RelayB and OfferB >= pre(OfferB)` | `LowerAgeB == min(pre(LowerAgeB) + ms(100), ms(5100))` | 조건부 증명 |

### CHG-062 새로 붙거나 떨어지면 낮춘 때를 지움

**Where** 커넥터 A와 B 각각의 경우, **While** 직전 주기나 이번 주기의 `Relay`가 거짓인 동안, 충전 제어기는 `LowerAge`를 5100으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 앞의 충전에서 낮춘 것이 새 충전에 영향을 주지 않게 한다
- **검증:** 시험: 릴레이가 0인 주기와 새로 1이 된 주기에 5100이다
- **출처:** REQ-3.3-A8, REQ-3.3-A9, REQ-3.5-A23, REQ-3.3-A14

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not RelayA or not pre(RelayA)` | `LowerAgeA == ms(5100)` | 조건부 증명 |
| C2 | `not RelayB or not pre(RelayB)` | `LowerAgeB == ms(5100)` | 조건부 증명 |

### CHG-005 차가 전기를 요구하지 않으면 끊음

**Where** 커넥터 A와 B 각각의 경우, **When** `Car`가 `Request`가 아니면, 충전 제어기는 같은 주기에 `Relay`를 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 복합
- **근거:** 다 찼거나 빠졌거나 준비되지 않은 차에 전기가 통하면 안 된다
- **검증:** 시험: 충전 중 차 상태가 3, 1, 0으로 바뀐 그 주기에 릴레이 0이 되고, 상태가 2로 돌아와도 시작을 새로 누르기 전까지 0이다
- **출처:** REQ-1.3, REQ-1.2-A3, REQ-1.2-A5, REQ-1.2-A9, REQ-3.2, REQ-3.5-A17, REQ-3.5-A22, REQ-4.2-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CarA != 'Request'` | `not RelayA` | 조건부 증명 |
| C2 | `CarB != 'Request'` | `not RelayB` | 조건부 증명 |

### CHG-017 시작 요청이나 예약 없이는 충전하지 않음

**Where** 커넥터 A와 B 각각의 경우, **While** `StartReq`가 거짓이고 직전 주기의 `Relay`와 `Pending`, 이번 주기의 `PreWait`와 `Auto`가 모두 거짓인 동안, 충전 제어기는 차의 상태와 관계없이 `Relay`를 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 복합
- **근거:** 한 번 끝난 충전이 사람 없이 다시 시작되지 않게 한다
- **검증:** 시험: 예약이 꺼져 있으면 시작을 누르지 않는 한 상태 2에서도 0이다. 정지, 초과 전류, 완료, 준비 안 됨으로 끊긴 뒤 상태 2가 계속되어도 0이다
- **출처:** REQ-1.2, REQ-1.2-A1, REQ-1.2-A3, REQ-1.3-A1, REQ-1.3-A2, REQ-1.5-A1, REQ-1.2-A2, REQ-1.2-A4, REQ-1.4-A5, REQ-1.2-A9, REQ-2.2-A3, REQ-3.2, REQ-3.5-A17, REQ-3.3-A8, REQ-3.5-A20, REQ-3.5-A22, REQ-1.4-A8, REQ-2.2-A1, REQ-2.6-A3, REQ-2.6-A11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not StartReqA and not pre(RelayA) and not pre(PendingA) and not PreWaitA and not AutoA` | `not RelayA` | 조건부 증명 |
| C2 | `not StartReqB and not pre(RelayB) and not pre(PendingB) and not PreWaitB and not AutoB` | `not RelayB` | 조건부 증명 |

### CHG-020 준비되지 않은 차의 시작 요청 기억

**Where** 커넥터 A와 B 각각의 경우, **While** `Car`가 `NotReady`이고 `PreWait`가 거짓인 동안, **When** `StartReq`가 참이면, 충전 제어기는 같은 주기에 `Pending`을 참으로, `WaitTime`을 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 차가 준비되는 데 시간이 걸려도 사용자가 한 번만 누르면 되게 한다
- **검증:** 시험: 차 상태 1에서 시작을 누른 그 주기에 표시등 4가 된다. 30초 뒤 다시 누르면 그때부터 60초를 새로 센다
- **출처:** REQ-1.2-A1, REQ-1.4-A1, REQ-3.2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `StartReqA and CarA == 'NotReady' and not PreWaitA` | `PendingA and WaitTimeA == ms(0)` | 조건부 증명 |
| C2 | `StartReqB and CarB == 'NotReady' and not PreWaitB` | `PendingB and WaitTimeB == ms(0)` | 조건부 증명 |

### CHG-021 60초 동안 기다림

**Where** 커넥터 A와 B 각각의 경우, **While** 직전 주기의 `Pending`이 참이고 `Car`가 `NotReady`이고 `StopBtn`, `StartReq`, `WaitDue`, `Closed`가 모두 거짓인 동안, 충전 제어기는 `Pending`을 참으로 유지하고 `WaitTime`을 직전 주기의 값보다 100ms 늘려야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 정해진 시간 동안 요청을 잊지 않아야 한다
- **검증:** 시험: 차 상태 1에서 시작을 누르고 59.9초가 된 주기까지 표시등 4이다
- **출처:** REQ-1.2-A1, REQ-3.2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(PendingA) and CarA == 'NotReady' and not StopBtnA and not StartReqA and not WaitDueA and not ClosedA` | `PendingA and WaitTimeA == pre(WaitTimeA) + ms(100)` | 조건부 증명 |
| C2 | `pre(PendingB) and CarB == 'NotReady' and not StopBtnB and not StartReqB and not WaitDueB and not ClosedB` | `PendingB and WaitTimeB == pre(WaitTimeB) + ms(100)` | 조건부 증명 |

### CHG-022 60초가 지나면 요청 취소

**Where** 커넥터 A와 B 각각의 경우, **While** `Car`가 `NotReady`이고 `StartReq`가 거짓인 동안, **When** `WaitDue`가 참이면, 충전 제어기는 `Pending`을 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 사용자가 잊은 뒤에 충전이 갑자기 시작되지 않게 한다
- **검증:** 시험: 차 상태 1에서 시작을 누르고 60.0초가 된 주기에도 상태 1이면 표시등 1이 되고, 그 뒤 상태가 2가 되어도 릴레이 0이다
- **출처:** REQ-1.2-A1, REQ-1.2-A4, REQ-3.2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `WaitDueA and CarA == 'NotReady' and not StartReqA` | `not PendingA` | 조건부 증명 |
| C2 | `WaitDueB and CarB == 'NotReady' and not StartReqB` | `not PendingB` | 조건부 증명 |

### CHG-023 기억할 요청이 없는 때

**Where** 커넥터 A와 B 각각의 경우, **While** `Car`가 `NotReady`가 아니거나, `Closed`가 참이거나, `PreWait`나 이번 주기의 `Paused`가 참이거나, 이번 주기의 `JoinLeft`가 0보다 크거나, `StartReq`와 직전 주기의 `Pending`이 모두 거짓인 동안, 충전 제어기는 `Pending`을 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 다음에 꽂힌 차가 앞사람의 요청으로 충전되지 않게 한다
- **검증:** 시험: 차가 없을 때나 다 찼을 때 시작을 눌렀다 떼고 차 상태가 1이나 2가 되어도 충전되지 않는다. 기다리는 중에 차를 뺐다 꽂아도 충전되지 않는다
- **출처:** REQ-1.2-A1, REQ-2.6-A2, REQ-2.6-A11, REQ-3.2, REQ-4.5-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CarA != 'NotReady' or ClosedA or PreWaitA or (not StartReqA and not pre(PendingA))` | `not PendingA` | 조건부 증명 |
| C2 | `CarB != 'NotReady' or ClosedB or PreWaitB or (not StartReqB and not pre(PendingB))` | `not PendingB` | 조건부 증명 |
| C3 | `PausedA` | `not PendingA` | 조건부 증명 |
| C4 | `PausedB` | `not PendingB` | 조건부 증명 |
| C5 | `JoinLeftA > ms(0)` | `not PendingA` | 조건부 증명 |
| C6 | `JoinLeftB > ms(0)` | `not PendingB` | 조건부 증명 |

### CHG-024 기다리지 않을 때의 시간

**Where** 커넥터 A와 B 각각의 경우, **While** `Pending`이 거짓인 동안, 충전 제어기는 `WaitTime`을 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 다음 요청의 60초를 처음부터 세기 위해서이다
- **검증:** 시험: 취소된 뒤 다시 시작을 누르면 다시 60초를 기다린다
- **출처:** REQ-1.2-A1, REQ-3.2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not PendingA` | `WaitTimeA == ms(0)` | 조건부 증명 |
| C2 | `not PendingB` | `WaitTimeB == ms(0)` | 조건부 증명 |

### CHG-002 시작 버튼의 직전 값 기억

충전 제어기는 매 주기에 커넥터마다 `StartHeld`를 이번 주기의 `StartBtn`과 같게 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 눌러 둔 버튼 때문에 다음 차의 충전이 저절로 시작되지 않게 한다
- **검증:** 시험: 시작을 누른 채 차를 꽂거나, 누른 채 전원을 넣어도 충전이 시작되지 않는다
- **출처:** REQ-1.2, REQ-3.2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(StartHeldA, StartBtnA)` | 증명됨 |
| C2 | 항상 | `iff(StartHeldB, StartBtnB)` | 증명됨 |

### CHG-019 정지 버튼의 직전 값 기억

충전 제어기는 매 주기에 커넥터마다 `StopHeld`를 이번 주기의 `StopBtn`과 같게 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 정지를 떼는 순간을 알아야 계속 누르고 있던 시작을 받을 수 있다
- **검증:** 시험: 정지 버튼으로 멈춘 뒤 시작을 계속 누른 채 정지를 떼면 그 주기에 충전이 시작된다
- **출처:** REQ-1.4-A1, REQ-3.2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(StopHeldA, StopBtnA)` | 조건부 증명 |
| C2 | 항상 | `iff(StopHeldB, StopBtnB)` | 조건부 증명 |

### CHG-028 정지를 뗄 때 쓸 수 있는 시작 누름

**Where** 커넥터 A와 B 각각의 경우, **While** `StartBtn`과 `PluggedNotFull`이 참이고 `EndedOther`와 `RestCancel`이 모두 거짓인 동안, **If** `UsablePress`나 직전 주기의 `HoldLive`가 참이면, 충전 제어기는 `HoldLive`를 참으로 해야 한다

- **분류:** 안전 · 필수 · EARS 복합
- **근거:** 정지 버튼으로 멈춘 충전은 시작을 계속 누르고 있으면 정지를 떼는 순간 다시 시작해야 한다
- **검증:** 시험: 시작을 누른 채 충전하다가 정지를 눌렀다 떼면 떼어진 것이 읽힌 그 주기에 릴레이 1이 된다. 충전한 적 없는 차 상태 2에서 정지를 누르고 있는 동안 시작을 새로 누르고 정지를 떼어도 1이 된다. A가 충전 중일 때 B의 시작을 누르고 그대로 있다가 1초가 되기 전에 정지를 눌렀다 떼면, 떼어진 것이 읽힌 주기에 B가 다시 1초 차례를 기다리기 시작한다
- **출처:** REQ-1.4-A1, REQ-1.4-A5, REQ-2.6-A3, REQ-2.6-A11, REQ-3.2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `StartBtnA and PluggedNotFullA and not EndedOtherA and not RestCancelA and (UsablePressA or pre(HoldLiveA))` | `HoldLiveA` | 조건부 증명 |
| C2 | `StartBtnB and PluggedNotFullB and not EndedOtherB and not RestCancelB and (UsablePressB or pre(HoldLiveB))` | `HoldLiveB` | 조건부 증명 |

### CHG-029 정지를 떼어도 쓸 수 없는 시작 누름

**Where** 커넥터 A와 B 각각의 경우, **If** `StartBtn`이나 `PluggedNotFull`이 거짓이거나, `EndedOther`나 `RestCancel`이 참이거나, `UsablePress`와 직전 주기의 `HoldLive`가 모두 거짓이면, 충전 제어기는 `HoldLive`를 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 복합
- **근거:** 초과 전류나 차의 사정으로 끝난 충전이 정지 버튼을 눌렀다 떼는 것으로 다시 시작되면 안 된다
- **검증:** 시험: 시작을 누른 채 초과 전류로 끊긴 뒤, 충전 중 차 상태가 1이 되었다가 2가 된 뒤, 60초가 지나 취소된 뒤에 시작을 계속 누른 채 정지를 눌렀다 떼면 릴레이 0이다. 초과 전류로 끊긴 뒤에는 정지를 누르고 있는 동안 시작을 떼었다가 새로 누르고 정지를 떼어도 0이고, 정지를 뗀 뒤에 시작을 새로 누르면 1이 된다. 여유가 없어 쉬는 중에 시작을 누른 채 정지를 눌렀다 떼면, 여유가 생겨도 릴레이 0이고 표시등 1이다
- **출처:** REQ-1.4-A5, REQ-1.2-A9, REQ-1.4-A8, REQ-1.5-A1, REQ-2.6-A3, REQ-2.6-A7, REQ-2.2-A3, REQ-2.6-A11, REQ-3.2, REQ-2.6-A14

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not StartBtnA or not PluggedNotFullA or EndedOtherA or RestCancelA or (not UsablePressA and not pre(HoldLiveA))` | `not HoldLiveA` | 조건부 증명 |
| C2 | `not StartBtnB or not PluggedNotFullB or EndedOtherB or RestCancelB or (not UsablePressB and not pre(HoldLiveB))` | `not HoldLiveB` | 조건부 증명 |

### CHG-030 새로 눌러야 하는 상태로 들어감

**Where** 커넥터 A와 B 각각의 경우, **If** `CutOther`가 참이면, 충전 제어기는 같은 주기에 `NeedPress`를 참으로 해야 한다

- **분류:** 안전 · 필수 · EARS 복합
- **근거:** 초과 전류나 준비 안 됨으로 끊겼음을 기억해야 정지를 떼는 순간 다시 시작하지 않게 할 수 있다
- **검증:** 시험: 초과 전류로 끊긴 뒤 정지를 누르고 있는 동안 시작을 새로 누르고 정지를 떼면 릴레이 0이다. 60초가 지나 취소된 뒤 차 상태 2에서 똑같이 하면 1이다
- **출처:** REQ-1.4-A5, REQ-3.2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CutOtherA` | `NeedPressA` | 조건부 증명 |
| C2 | `CutOtherB` | `NeedPressB` | 조건부 증명 |

### CHG-031 새로 눌러야 하는 상태에서 나옴

**Where** 커넥터 A와 B 각각의 경우, **If** `CutOther`가 거짓이고, `StartReq`나 `Auto`가 참이거나 `PluggedNotFull`이 거짓이면, 충전 제어기는 같은 주기에 `NeedPress`를 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 새로 시작한 충전을 정지 버튼으로 멈추면 다시 정지를 떼는 순간 시작할 수 있어야 한다
- **검증:** 시험: 초과 전류로 끊긴 뒤 시작을 새로 눌러 충전하다가, 시작을 누른 채 정지를 눌렀다 떼면 릴레이 1이다
- **출처:** REQ-1.4-A5, REQ-3.2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not CutOtherA and (StartReqA or AutoA or not PluggedNotFullA)` | `not NeedPressA` | 조건부 증명 |
| C2 | `not CutOtherB and (StartReqB or AutoB or not PluggedNotFullB)` | `not NeedPressB` | 조건부 증명 |

### CHG-032 새로 눌러야 하는 상태 유지

**Where** 커넥터 A와 B 각각의 경우, **While** `CutOther`와 `StartReq`와 `Auto`가 거짓이고 `PluggedNotFull`이 참인 동안, 충전 제어기는 `NeedPress`를 직전 주기의 값과 같게 유지해야 한다

- **분류:** 안전 · 필수 · EARS 복합
- **근거:** 끝난 뒤 시간이 지나도 정지를 떼는 것만으로 다시 시작되면 안 된다
- **검증:** 시험: 초과 전류로 끊긴 지 10분 뒤에 정지를 누르고, 누르고 있는 동안 시작을 새로 누르고, 정지를 떼어도 릴레이 0이다
- **출처:** REQ-1.4-A5, REQ-3.2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not CutOtherA and not StartReqA and not AutoA and PluggedNotFullA` | `iff(NeedPressA, pre(NeedPressA))` | 조건부 증명 |
| C2 | `not CutOtherB and not StartReqB and not AutoB and PluggedNotFullB` | `iff(NeedPressB, pre(NeedPressB))` | 조건부 증명 |

### CHG-007 나누지 않을 때 시작하거나 이을 때의 허용 전류

**Where** 커넥터 A와 B 각각의 경우, **While** 이번 주기의 `Relay`가 참이고 직전 주기의 `Relay`와 이번 주기의 `Sharing`이 거짓인 동안, 충전 제어기는 `Offer`를 이번 주기의 `Cable`과 `Room` 가운데 작은 값과 같게 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 케이블과 집 한도가 버티는 안에서 가장 빨리 충전한다
- **검증:** 시험: 집 한도 500, 집 전류 100이면 시작한 주기의 전류 출력이 케이블 200에서 200, 60에서 60, 320에서 320이다. 집 전류 300, 케이블 320이면 200이다. 집 한도 50, 집 전류 0, 케이블 320이면 한도를 200으로 보아 200이다. 집 한도 99도 200이고, 100이면 100이다
- **출처:** REQ-1.5, REQ-2.2, REQ-2.3, REQ-2.4, REQ-2.2-A2, REQ-2.2-A7, REQ-3.2, REQ-2.2-A8, REQ-2.2-A9, REQ-3.5-A20, REQ-3.5-A22, REQ-2.7

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RelayA and not Sharing and not pre(RelayA)` | `OfferA == min(CableA, Room)` | 조건부 증명 |
| C2 | `RelayB and not Sharing and not pre(RelayB)` | `OfferB == min(CableB, Room)` | 조건부 증명 |

### CHG-050 나누지 않고 충전하는 동안 허용 전류

**Where** 커넥터 A와 B 각각의 경우, **While** 직전 주기와 이번 주기의 `Relay`가 모두 참이고 `Sharing`이 거짓인 동안, 충전 제어기는 `Offer`를 이번 주기의 `Cable`, 이번 주기의 `Room`, 직전 주기의 `Offer`에 0.1A를 더한 값 가운데 가장 작은 값과 같게 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 모자라면 바로 줄여 집 한도를 지키고, 여유가 늘면 천천히 올려 전류가 출렁이지 않게 한다
- **검증:** 시험: 차의 측정값이 허용 전류를 넘지 않을 때의 기준이다. 집 한도 500, 케이블 320, 집 전류 100으로 320을 주던 중 집 전류가 300이 된 그 주기에 200이 된다. 집 전류가 다시 100이 되면 그 주기에 201, 10주기째에 210, 120주기째에 320이 되고 더 오르지 않는다. 집 전류 0, 케이블 320에서 집 한도가 100이면 100을 유지하고, 99로 바뀌면 한도를 200으로 보아 그 주기에 101, 100주기째에 200이 되고 더 오르지 않는다. 200으로 충전 중 집 한도가 50이나 0으로 바뀌어도 릴레이 1, 200이다. 두 대가 200씩 충전하다가 B가 정지하면 A는 그 주기에 201이고 주기마다 1씩 오른다. 두 대가 50씩 받다가 B가 정지하면 여유 100에서 A는 그 주기에 51, 다음 주기에 52이고 50주기째에 100이 된다
- **출처:** REQ-1.5, REQ-2.2, REQ-2.2-A2, REQ-2.2-A7, REQ-2.3, REQ-2.3-A1, REQ-2.4, REQ-2.4-A1, REQ-3.2, REQ-2.2-A8, REQ-2.2-A9, REQ-3.5-A19, REQ-3.5-A20, REQ-3.5-A21, REQ-3.5-A22

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RelayA and not Sharing and pre(RelayA)` | `OfferA == min(CableA, min(Room, pre(OfferA) + dA(1)))` | 조건부 증명 |
| C2 | `RelayB and not Sharing and pre(RelayB)` | `OfferB == min(CableB, min(Room, pre(OfferB) + dA(1)))` | 조건부 증명 |

### CHG-053 두 대가 나눌 때 허용 전류

**Where** 커넥터 A와 B 각각의 경우, **While** `Relay`와 `Sharing`이 모두 참인 동안, 충전 제어기는 `Offer`를 두 케이블 가운데 작은 값, `Room`의 절반(0.1A 아래는 버림), 직전 주기에 충전 중이던 각 커넥터의 직전 주기의 `Offer`에 0.1A를 더한 값 가운데 가장 작은 값과 같게 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 한쪽만 손해 보거나 멈추지 않게 하면서 두 케이블과 집 한도를 모두 지킨다. 다른 쪽을 붙이기 1초 전부터 낮춰 두어야 두 전류가 겹쳐 한도를 넘지 않는다
- **검증:** 시험: 집 한도 500, 집 전류 100에서 두 대가 모두 붙은 뒤 더 오르지 않게 되었을 때, 케이블이 둘 다 320이면 200씩, 160과 320이면 160씩이다. 집 전류 101이면 199씩이다. 두 대가 충전 중 여유가 119이면 59씩, 100이면 50씩, 60이면 30씩이다. A가 320으로 충전 중에 케이블 320인 B의 시작을 누르면 그 주기에 A는 200, B는 0이고, 10주기 뒤에 둘 다 200이다. 여유 100에서 A가 100으로 충전 중이면 똑같이 50, 0이 되었다가 50씩이 된다. A가 100에서 천천히 오르던 중에 여유 400에서 B가 시작하면 그 주기에 둘 다 101이고 주기마다 1씩 함께 오른다. 30씩 받던 중 여유가 118이 되면 31, 32로 1씩 오른다. 50씩 받던 중 여유가 400이 되면 51, 52로 오르고 150주기째에 200씩이 된다. 측정값이 한쪽만 30이어도 둘 다 같은 값이다
- **출처:** REQ-3.3, REQ-3.4, REQ-3.5-A1, REQ-3.5-A2, REQ-3.3-A1, REQ-3.3-A4, REQ-3.3-A6, REQ-3.5-A7, REQ-3.5-A8, REQ-3.5-A11, REQ-3.5-A12, REQ-3.5-A15, REQ-3.5-A16, REQ-1.5, REQ-2.2, REQ-2.3, REQ-2.3-A1, REQ-2.2-A2, REQ-2.2-A8, REQ-2.2-A9, REQ-3.3-A7, REQ-3.5-A10, REQ-3.5-A18, REQ-3.5-A19, REQ-3.5-A21, REQ-3.5-A22, REQ-3.3-A9, REQ-3.5-A20, REQ-3.3-A14, REQ-2.4, REQ-2.4-A1, REQ-2.7

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RelayA and Sharing` | `OfferA == PairOffer` | 조건부 증명 |
| C2 | `RelayB and Sharing` | `OfferB == PairOffer` | 조건부 증명 |

### CHG-008 충전 중이 아닐 때 허용 전류

**Where** 커넥터 A와 B 각각의 경우, **While** `Relay`가 거짓인 동안, 충전 제어기는 `Offer`를 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 전기가 끊긴 동안 차가 전류를 쓰려 하지 않게 한다
- **검증:** 시험: 릴레이 출력이 0인 모든 주기에 전류 출력도 0이다
- **출처:** REQ-1.3, REQ-1.4, REQ-1.5, REQ-3.2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not RelayA` | `OfferA == dA(0)` | 조건부 증명 |
| C2 | `not RelayB` | `OfferB == dA(0)` | 조건부 증명 |

### CHG-009 충전 중 최소 전류

**Where** 커넥터 A와 B 각각의 경우, **While** `Relay`가 참인 동안, 충전 제어기는 `Offer`를 60(6A) 이상, 다만 `Sharing`이 참이고 `Room`이 12A보다 작거나 `Rising`이 참이면 30(3A) 이상으로 해야 한다

- **분류:** 제약 · 필수 · EARS 복합
- **근거:** 차들은 6A보다 낮은 전류로는 제대로 충전하지 못한다
- **검증:** 시험: 아래 예외를 뺀, 릴레이 출력이 1인 모든 주기에 전류 출력이 60 이상이다. 예외는 두 대로 나누는 중이고 여유가 120보다 작은 주기와, 6A보다 적게 받다가 1초에 1.0A씩 올라가는 주기이며, 그때도 30 이상이다
- **출처:** REQ-1.6, REQ-1.6-A1, REQ-3.2, REQ-3.5-A1, REQ-3.5-A2, REQ-3.5-A19, REQ-3.5-A21

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RelayA` | `OfferA >= dA(30)` | 조건부 증명 |
| C2 | `RelayB` | `OfferB >= dA(30)` | 조건부 증명 |
| C3 | `RelayA and not (Sharing and Room < dA(120)) and not RisingA` | `OfferA >= dA(60)` | 조건부 증명 |
| C4 | `RelayB and not (Sharing and Room < dA(120)) and not RisingB` | `OfferB >= dA(60)` | 조건부 증명 |

### CHG-010 차가 없을 때 표시

**Where** 커넥터 A와 B 각각의 경우, **While** `Car`가 `NoCar`인 동안, 충전 제어기는 `Lamp`를 `Dark`로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 복합
- **근거:** 비어 있는 충전기임을 보인다
- **검증:** 시험: 차 상태 0인 모든 주기에 표시등 0이다
- **출처:** REQ-3.2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CarA == 'NoCar'` | `LampA == 'Dark'` | 조건부 증명 |
| C2 | `CarB == 'NoCar'` | `LampB == 'Dark'` | 조건부 증명 |

### CHG-011 다 찬 차의 완료 표시

**Where** 커넥터 A와 B 각각의 경우, **While** `Car`가 `Full`인 동안, 충전 제어기는 충전을 시작한 적이 있는지와 관계없이 `Lamp`를 `Done`으로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 복합
- **근거:** 차를 빼도 되는 것을 사용자가 알아야 한다
- **검증:** 시험: 차 상태가 3이 된 그 주기부터 표시등 3이다
- **출처:** REQ-1.3, REQ-3.2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CarA == 'Full'` | `LampA == 'Done'` | 조건부 증명 |
| C2 | `CarB == 'Full'` | `LampB == 'Done'` | 조건부 증명 |

### CHG-012 충전 중 표시

**Where** 커넥터 A와 B 각각의 경우, **While** `Relay`가 참인 동안, 충전 제어기는 `Lamp`를 `Charging`으로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 복합
- **근거:** 충전이 시작된 것을 사용자가 알아야 한다
- **검증:** 시험: 릴레이 출력이 1인 모든 주기에 표시등 2이다
- **출처:** REQ-1.5-A4, REQ-3.2, REQ-3.5-A18, REQ-3.5-A22

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RelayA` | `LampA == 'Charging'` | 조건부 증명 |
| C2 | `RelayB` | `LampB == 'Charging'` | 조건부 증명 |

### CHG-013 기다리는 중 표시

**Where** 커넥터 A와 B 각각의 경우, **While** `Pending`이나 `Paused`나 `SchedWait`가 참이거나 `JoinLeft`가 0보다 큰 동안, 충전 제어기는 `Lamp`를 `Waiting`으로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 복합
- **근거:** 시작 버튼이 먹혔고 차의 준비나 집의 여유나 예약 시각을 기다리는 중임을 보인다
- **검증:** 시험: 차 상태 1에서 시작을 누른 그 주기부터 60초가 되기 전까지 표시등 4이다. 충전 중 집의 여유가 59가 된 그 주기부터 여유가 60이 되기 전까지도 4이다. 예약이 켜져 있고 차 상태가 1이나 2이면 시작 시각이 되기 전에도 4이고, 충전 중 끝 시각이 된 그 주기부터도 4이다
- **출처:** REQ-3.2, REQ-3.5-A20, REQ-3.5-A22, REQ-4.4-A2, REQ-4.4-A4, REQ-4.2-A12

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `PendingA or PausedA or JoinLeftA > ms(0)` | `LampA == 'Waiting'` | 조건부 증명 |
| C2 | `PendingB or PausedB or JoinLeftB > ms(0)` | `LampB == 'Waiting'` | 조건부 증명 |
| C3 | `SchedWaitA` | `LampA == 'Waiting'` | 조건부 증명 |
| C4 | `SchedWaitB` | `LampB == 'Waiting'` | 조건부 증명 |

### CHG-014 완료 표시 유지

**Where** 커넥터 A와 B 각각의 경우, **While** `Car`가 `NotReady`이고 `Pending`과 `Paused`가 모두 거짓이고 직전 주기의 `Lamp`가 `Done`이었던 동안, 충전 제어기는 `Lamp`를 `Done`으로 유지해야 한다

- **분류:** 인터페이스 · 필수 · EARS 복합
- **근거:** 다 찬 차가 준비 안 됨으로 바뀌어도 사용자가 끝난 것을 알 수 있어야 한다
- **검증:** 시험: 표시등 3에서 차 상태가 3에서 1로 바뀌면 3이고, 시작을 새로 누르면 4, 상태가 2가 되면 1, 차를 빼면 0이 된다
- **출처:** REQ-1.3, REQ-3.2, REQ-4.4-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CarA == 'NotReady' and not PendingA and not PausedA and pre(LampA) == 'Done'` | `LampA == 'Done'` | 조건부 증명 |
| C2 | `CarB == 'NotReady' and not PendingB and not PausedB and pre(LampB) == 'Done'` | `LampB == 'Done'` | 조건부 증명 |

### CHG-015 준비 안 된 차의 꽂혀 있음 표시

**Where** 커넥터 A와 B 각각의 경우, **While** `Car`가 `NotReady`이고 `Pending`과 `Paused`와 `SchedWait`가 모두 거짓이고 직전 주기의 `Lamp`가 `Done`이 아니었던 동안, 충전 제어기는 `Lamp`를 `Plugged`로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 복합
- **근거:** 차는 꽂혀 있지만 충전하거나 기다리고 있지 않음을 보인다
- **검증:** 시험: 차 상태 1에서 시작을 누르기 전, 충전 중 상태가 1로 바뀐 그 주기, 기다림이 취소된 그 주기에 표시등 1이다
- **출처:** REQ-1.2-A5, REQ-2.6-A7, REQ-2.6-A13, REQ-3.2, REQ-3.5-A22, REQ-3.5-A17, REQ-4.4-A2, REQ-4.4-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CarA == 'NotReady' and not PendingA and not PausedA and not SchedWaitA and pre(LampA) != 'Done'` | `LampA == 'Plugged'` | 조건부 증명 |
| C2 | `CarB == 'NotReady' and not PendingB and not PausedB and not SchedWaitB and pre(LampB) != 'Done'` | `LampB == 'Plugged'` | 조건부 증명 |

### CHG-027 요구하지만 충전하지 않는 차의 표시

**Where** 커넥터 A와 B 각각의 경우, **While** `Car`가 `Request`이고 `Relay`와 `Paused`와 `SchedWait`가 모두 거짓이고 `JoinLeft`가 0인 동안, 충전 제어기는 직전 주기의 표시와 관계없이 `Lamp`를 `Plugged`로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 복합
- **근거:** 충전하거나 기다리고 있지 않아 시작을 눌러야 함을 보인다
- **검증:** 시험: 충전 중 정지를 누른 그 주기, 초과 전류로 끊은 그 주기, 완료된 차의 상태가 2로 바뀐 그 주기에 표시등 1이다
- **출처:** REQ-1.3-A2, REQ-1.5-A3, REQ-2.6-A7, REQ-2.6-A13, REQ-3.2, REQ-3.5-A22, REQ-4.4-A2, REQ-4.4-A4, REQ-4.2-A12

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CarA == 'Request' and not RelayA and not PausedA and not SchedWaitA and JoinLeftA == ms(0)` | `LampA == 'Plugged'` | 조건부 증명 |
| C2 | `CarB == 'Request' and not RelayB and not PausedB and not SchedWaitB and JoinLeftB == ms(0)` | `LampB == 'Plugged'` | 조건부 증명 |

### CHG-016 전원이 들어올 때의 처음 상태

**When** 전원이 들어와 `ctrl_init`이 불리면, 충전 제어기는 이전 상태와 관계없이 두 커넥터 모두 `Relay`, `Pending`, `Paused`, `BeenOn`, `LongRest`, `StopHeld`, `HoldLive`, `NeedPress`, `BeenFull`을 거짓, `Offer`, `WaitTime`, `OverTime`, `RoomTime`, `JoinLeft`, `RefillLeft`, `LastLoad`를 0, `LowerAge`를 5100, `BadTime`을 60100, `PauseAge`와 `PrevPauseAge`를 3600100, `Lamp`를 `Dark`, `StartHeld`와 `Skip`과 `WasOpen`을 참으로 해야 한다

- **분류:** 안전 · 필수 · EARS 이벤트
- **근거:** 정전이 끝났을 때 사람이 없는 곳에서 충전이 저절로 시작되지 않게 한다
- **검증:** 시험: 충전 중 `ctrl_init`을 다시 부르면, 차 상태가 2이고 시작 버튼이 계속 눌려 있어도 다음 주기의 릴레이가 0이고 표시등은 1이다. 예약 시간 안에 `ctrl_init`을 다시 불러도, 차가 계속 꽂혀 있으면 끝 시각까지 저절로 시작하지 않고 시작을 새로 누르면 충전한다. 다음 예약 시간에는 저절로 시작한다
- **출처:** REQ-1.2-A2, REQ-2.2-A2, REQ-3.2

**계약 없음 (증명 대상 아님):** 사전에 적은 처음 값으로 증명하므로 단계마다의 계약이 없다. `ctrl_init`에는 출력 인자가 없어 첫 `ctrl_step` 전의 실제 출력은 호출하는 쪽이 맡는다

### CHG-033 집에 여유가 모자라거나 알 수 없으면 끊음

**Where** 커넥터 A와 B 각각의 경우, **If** `RoomOk`가 거짓이면, 충전 제어기는 시작 버튼이나 차의 상태와 관계없이 같은 주기에 `Relay`를 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 복합
- **근거:** 남는 전류가 6A도 안 되거나 알 수 없으면 끊어야 집 한도를 지킨다. 두 대일 때도 기준은 12A가 아니라 6A이다
- **검증:** 시험: 집 한도 500에서 충전 중 집 전류가 440이면 릴레이 1, 441이 된 그 주기에 0이다. 집 전류가 이상한 값(-1, 1001, 32비트 정수의 가장 작은 값이나 가장 큰 값)으로 이어지면 600번째 주기(60.0초)까지 1이고 601번째 주기에 0이다. 켜진 뒤 정상값이 한 번도 없었으면 시작을 눌러도 0이다. 두 대가 충전 중이면 여유 60까지 둘 다 1이고, 59가 된 그 주기에 둘 다 0이다. 집 한도 50, 집 전류 140이면 한도를 200으로 보아 1이고, 141이면 0이다
- **출처:** REQ-2.2, REQ-2.5, REQ-2.7, REQ-2.2-A2, REQ-3.2, REQ-2.2-A8, REQ-2.2-A9, REQ-4.4-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not RoomOk` | `not RelayA` | 조건부 증명 |
| C2 | `not RoomOk` | `not RelayB` | 조건부 증명 |

### CHG-034 여유가 모자라면 쉬기 시작

**Where** 커넥터 A와 B 각각의 경우, **While** 직전 주기의 `Paused`가 거짓이고 `Want`가 참인 동안, **If** `RoomOk`가 거짓이면, 충전 제어기는 같은 주기에 `Paused`를 참으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 사람이 시작한 충전을 기억해야 여유가 생겼을 때 저절로 이어 갈 수 있다
- **검증:** 시험: 차 상태 2, 여유 59에서 시작을 눌렀다 떼면 릴레이 0, 표시등 4이다. 충전 중 여유가 59가 된 주기도 같다. 두 대가 충전 중 여유가 59가 된 그 주기에 두 표시등이 모두 4이다
- **출처:** REQ-2.5, REQ-2.6, REQ-2.7, REQ-2.2-A2, REQ-3.2, REQ-3.5-A9, REQ-4.4-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not pre(PausedA) and WantA and not RoomOk` | `PausedA` | 조건부 증명 |
| C2 | `not pre(PausedB) and WantB and not RoomOk` | `PausedB` | 조건부 증명 |

### CHG-048 이을 때까지 계속 쉼

**Where** 커넥터 A와 B 각각의 경우, **While** `PreWait`가 참이고 `RestCancel`과 `StopBtn`과 `Closed`가 거짓인 동안, **If** `Car`가 `NotReady`이거나, 직전 주기의 `Paused`가 참이고 `Car`가 `Request`인데 `ResumeOk`가 거짓이면, 충전 제어기는 같은 주기에 `Paused`를 참으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 쉬는 동안 차가 준비 안 됨으로 바뀌어도 사람이 다시 누르지 않고 충전이 이어져야 한다
- **검증:** 시험: 여유 59에서 쉬던 차는 10분이 지나도 표시등 4이다. 쉬던 차의 상태가 1로 바뀌어도 표시등 4이고, 몇 시간 뒤라도 기준을 채운 상태에서 2가 되면 그 주기에 릴레이 1이 된다. 충전하다가 쉬던 차와 아직 한 번도 충전하지 못한 차가 모두 같다. 아직 충전하지 못한 차에서는 시작을 다시 눌러도 표시등 4이고 세던 10초도 그대로 이어진다
- **출처:** REQ-2.5, REQ-2.6, REQ-2.6-A1, REQ-2.6-A2, REQ-2.6-A4, REQ-2.6-A5, REQ-3.2, REQ-3.5-A4, REQ-2.6-A14, REQ-3.5-A20, REQ-2.7

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RestKeepA` | `PausedA` | 조건부 증명 |
| C2 | `RestKeepB` | `PausedB` | 조건부 증명 |

### CHG-035 기준을 채우면 저절로 충전

**Where** 커넥터 A와 B 각각의 경우, **While** 직전 주기의 `Paused`가 참이고 `Car`가 `Request`이고 `RestCancel`과 `Closed`와 `JoinHold`가 거짓인 동안, **When** `ResumeOk`가 참이면, 충전 제어기는 같은 주기에 `Relay`를 참으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 여유가 생겼을 때 사람이 다시 누르지 않아도 충전이 이어져야 한다
- **검증:** 시험: 1시간 안에 충전하다가 쉰 것이 두 번 이하인 때의 기준이다. 여유 59로 쉬던 중 버튼을 누르지 않아도, 여유가 60이 된 주기부터 세어 99번째 주기까지 릴레이 0, 100번째 주기에 릴레이 1, 전류 출력 60, 표시등 2가 된다. 처음부터 여유가 없어 기다리던 차도 같다. 두 대가 쉬던 중 여유가 100이 되면 100번째 주기에 둘 다 1, 50씩이 된다. 두 대가 쉬던 중 A만 1시간 안의 세 번째 쉼이면, 여유가 400이 된 뒤 100번째 주기에 B는 1, 320이 되고, A는 쉰 지 5분이 될 때까지 0이다
- **출처:** REQ-2.4, REQ-2.6, REQ-2.7, REQ-2.6-A1, REQ-2.6-A4, REQ-2.6-A6, REQ-2.2-A2, REQ-2.6-A2, REQ-3.2, REQ-3.5-A3, REQ-3.5-A4, REQ-3.5-A7, REQ-3.5-A13, REQ-3.5-A15, REQ-3.5-A16, REQ-3.5-A20, REQ-3.5-A22, REQ-4.5, REQ-4.4-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(PausedA) and CarA == 'Request' and not RestCancelA and not ClosedA and ResumeOkA and not JoinHoldA` | `RelayA` | 조건부 증명 |
| C2 | `pre(PausedB) and CarB == 'Request' and not RestCancelB and not ClosedB and ResumeOkB and not JoinHoldB` | `RelayB` | 조건부 증명 |

### CHG-054 충전 중인 상대 커넥터를 먼저 낮추고 1초 기다림

**Where** 커넥터 A와 B 각각의 경우, **If** `JoinNew`가 참이면, 충전 제어기는 같은 주기에 `JoinLeft`를 1000으로 해야 한다

- **분류:** 안전 · 필수 · EARS 복합
- **근거:** 두 커넥터의 전류가 겹쳐 집 한도를 넘지 않게, 충전 중인 차가 줄일 시간을 준다
- **검증:** 시험: 여유 400에서 A가 320으로 충전 중에 B의 시작을 누르면 그 주기에 A는 200, B는 릴레이 0, 표시등 4이고, 9주기 뒤까지 B는 0, 10주기 뒤에 B가 1, 200이 된다. 쉬던 B가 10초를 채워 이을 때와, 기다리던 B의 차가 준비되어 시작할 때도 같다. 집 전류가 잠깐 350이 되어 A가 150으로 낮아졌다가 여유가 400으로 돌아온 뒤, 낮춘 지 5초 이하인 때 B의 시작을 누르면 A의 전류가 몫 200보다 작아도 B는 10주기 뒤에 붙는다
- **출처:** REQ-3.3-A1, REQ-3.5-A2, REQ-3.3-A6, REQ-3.5-A7, REQ-3.5-A12, REQ-3.5-A16, REQ-3.3-A9, REQ-3.5-A20, REQ-3.5-A22, REQ-3.5-A28

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `JoinNewA` | `JoinLeftA == ms(1000)` | 조건부 증명 |
| C2 | `JoinNewB` | `JoinLeftB == ms(1000)` | 조건부 증명 |

### CHG-055 둘이 함께 이을 때 B는 10초 뒤에 붙임

**If** `JoinLate`가 참이면, 충전 제어기는 커넥터 B의 `JoinLeftB`를 10000으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 여유가 돌아온 순간 두 커넥터가 한꺼번에 붙지 않게 한다
- **검증:** 시험: 두 대가 쉬던 중 여유가 400이 되면 100번째 주기에 A가 1, 320이 되고 B는 0, 표시등 4이다. 그로부터 90주기 뒤에 A가 200으로 낮아지고, 100주기 뒤에 B가 1, 200이 된다. 여유가 119이면 100번째 주기에 둘 다 1, 59씩이다
- **출처:** REQ-3.5-A4, REQ-3.5-A20, REQ-3.5-A22

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `JoinLate` | `JoinLeftB == ms(10000)` | 조건부 증명 |

### CHG-056 차례를 기다리는 시간 줄이기

**Where** 커넥터 A와 B 각각의 경우, **While** `JoinKeep`이 참인 동안, 충전 제어기는 `JoinLeft`를 직전 주기의 값보다 100ms 줄여야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 정해진 시간 뒤에 붙이려면 남은 시간을 알아야 한다
- **검증:** 시험: 1초를 기다리는 동안 주기마다 1000, 900, …, 100이 된다. 그동안 집의 여유가 바뀌어 A의 허용 전류가 또 낮아져도 이어서 센다
- **출처:** REQ-3.3-A1, REQ-3.5-A4, REQ-3.5-A2, REQ-3.3-A9, REQ-3.5-A12, REQ-3.3-A6, REQ-3.5-A22, REQ-3.5-A20

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `JoinKeepA` | `JoinLeftA == pre(JoinLeftA) - ms(100)` | 조건부 증명 |
| C2 | `JoinKeepB` | `JoinLeftB == pre(JoinLeftB) - ms(100)` | 조건부 증명 |

### CHG-057 차례를 기다리지 않는 때

**Where** 커넥터 A와 B 각각의 경우, **While** `JoinHold`가 거짓인 동안, 충전 제어기는 `JoinLeft`를 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 다음에 붙을 때 처음부터 다시 정하기 위해서이다
- **검증:** 시험: 차례를 기다리는 중에 정지를 누르거나, 충전하다가 쉰 요청에서 시작을 새로 누르거나, 차가 빠지거나, 여유가 59가 되면 그 주기에 0이 된다
- **출처:** REQ-3.3-A1, REQ-3.5-A4, REQ-3.5-A20, REQ-3.5-A22

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not JoinHoldA` | `JoinLeftA == ms(0)` | 조건부 증명 |
| C2 | `not JoinHoldB` | `JoinLeftB == ms(0)` | 조건부 증명 |

### CHG-058 차례를 기다리는 동안 붙이지 않음

**Where** 커넥터 A와 B 각각의 경우, **While** `JoinHold`가 참인 동안, 충전 제어기는 `Relay`를 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 복합
- **근거:** 상대 커넥터의 전류를 낮출 시간을 지켜야 집 한도를 넘지 않는다
- **검증:** 시험: 1초를 기다리는 동안 시작을 다시 눌러도 앞당겨 붙지 않는다
- **출처:** REQ-3.3-A1, REQ-3.5-A2, REQ-3.5-A4, REQ-3.3-A9, REQ-3.5-A12, REQ-3.3-A6, REQ-3.5-A22, REQ-3.5-A20

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `JoinHoldA` | `not RelayA` | 조건부 증명 |
| C2 | `JoinHoldB` | `not RelayB` | 조건부 증명 |

### CHG-059 차례가 되면 붙임

**Where** 커넥터 A와 B 각각의 경우, **While** 직전 주기의 `JoinLeft`가 0보다 크고 `Want`와 `RoomOk`가 참인 동안, **If** `JoinKeep`이 거짓이면, 충전 제어기는 같은 주기에 `Relay`를 참으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 기다림이 끝나면 두 대가 함께 충전해야 한다
- **검증:** 시험: `JoinLeft`가 100이던 다음 주기에 릴레이가 1이 된다. 차례를 기다리는 중에 상대 커넥터가 정지하거나 차가 빠지거나 다 차면 남은 시간을 기다리지 않고 그 주기에 1이 되어 혼자일 때의 전류를 받는다
- **출처:** REQ-3.3-A1, REQ-3.5-A2, REQ-3.5-A4, REQ-3.5-A7, REQ-3.5-A12, REQ-3.3-A6, REQ-3.5-A16, REQ-3.5-A20, REQ-3.5-A22, REQ-3.3-A9

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(JoinLeftA) > ms(0) and WantA and RoomOk and not JoinKeepA` | `RelayA` | 조건부 증명 |
| C2 | `pre(JoinLeftB) > ms(0) and WantB and RoomOk and not JoinKeepB` | `RelayB` | 조건부 증명 |

### CHG-049 기준을 못 채우거나 취소되면 잇지 않음

**Where** 커넥터 A와 B 각각의 경우, **While** 직전 주기의 `Paused`가 참이고 `ResumeOk`가 거짓이거나, `RestCancel`이 참인 동안, 충전 제어기는 `Relay`를 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 복합
- **근거:** 여유가 오르내릴 때 릴레이가 자주 붙었다 떨어져 상하지 않게 하고, 취소한 충전이 이어지지 않게 한다
- **검증:** 시험: 1시간 안에 충전하다가 쉰 것이 두 번 이하이면, 쉬던 중 여유 60이 99주기 이어지다 한 주기 59가 되면 10초를 다시 센다. 다시 60이 된 주기부터 세어 99번째까지 릴레이 0이고 100번째에 1이다. 1시간 안에 세 번째로 충전하다가 쉰 때는 여유가 10초 이어져도 쉬기 시작한 지 299.9초까지 0이고 300.0초에 1이 된다
- **출처:** REQ-2.6-A1, REQ-2.6-A4, REQ-2.2-A2, REQ-2.6-A11, REQ-2.6-A13, REQ-3.2, REQ-3.5-A4, REQ-2.6-A14, REQ-3.5-A20, REQ-3.5-A22, REQ-2.6-A6, REQ-3.5-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `(pre(PausedA) and not ResumeOkA) or RestCancelA` | `not RelayA` | 조건부 증명 |
| C2 | `(pre(PausedB) and not ResumeOkB) or RestCancelB` | `not RelayB` | 조건부 증명 |

### CHG-036 쉬는 상태가 아닌 때

**Where** 커넥터 A와 B 각각의 경우, **If** `Relay`나 `OverCut`이나 `StopHeld`가 참이거나, `JoinLeft`가 0보다 크거나, `RestStart`와 `RestKeep`이 모두 거짓이면, 충전 제어기는 같은 주기에 `Paused`를 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 복합
- **근거:** 끝난 충전이나 사람이 시작하지 않은 충전이 여유가 생겼을 때 저절로 시작되면 안 된다
- **검증:** 시험: 쉬는 중에 정지를 누른 그 주기에 표시등 1이 되고, 시작을 누른 채였더라도 정지를 뗀 뒤 여유가 생겨도 시작을 새로 누르기 전까지 릴레이 0이다. 충전하다가 쉬는 중에 시작을 새로 누른 그 주기에도 표시등 1이 되고, 그 시작을 계속 누르고 있거나 떼어도, 여유가 생겨도 0이다. 쉬는 중에 차 상태가 0이나 3이 되었다가 2가 된 때도 0이다
- **출처:** REQ-2.5, REQ-2.6, REQ-1.5-A1, REQ-2.6-A3, REQ-2.6-A7, REQ-2.6-A11, REQ-2.6-A13, REQ-3.2, REQ-3.5-A9, REQ-2.6-A14, REQ-3.5-A20, REQ-3.3-A8, REQ-3.5-A22, REQ-2.2-A1, REQ-4.5-A6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `OverCutA` | `not PausedA` | 조건부 증명 |
| C2 | `OverCutB` | `not PausedB` | 조건부 증명 |
| C3 | `RelayA` | `not PausedA` | 조건부 증명 |
| C4 | `RelayB` | `not PausedB` | 조건부 증명 |
| C5 | `StopHeldA` | `not PausedA` | 조건부 증명 |
| C6 | `StopHeldB` | `not PausedB` | 조건부 증명 |
| C7 | `JoinLeftA > ms(0)` | `not PausedA` | 조건부 증명 |
| C8 | `JoinLeftB > ms(0)` | `not PausedB` | 조건부 증명 |
| C9 | `not RestStartA and not RestKeepA` | `not PausedA` | 조건부 증명 |
| C10 | `not RestStartB and not RestKeepB` | `not PausedB` | 조건부 증명 |

### CHG-037 집 전체 전류 한도

**While** 어느 커넥터든 `Relay`가 참인 동안, 충전 제어기는 `LastLoad`와 두 커넥터의 `Offer`를 모두 더한 값을 `Limit`(`HomeLimit`이 100(10.0A) 이상이면 그 값, 100보다 작으면 200(20.0A)) 이하로 해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 집 전체 전류가 한도를 넘으면 차단기가 떨어진다
- **검증:** 시험: 입력을 어떻게 바꾸어도 릴레이 출력이 1인 모든 주기에, 마지막으로 읽은 집 전류의 정상값과 전류 출력의 합이 집 한도 이하이다. 두 대가 함께 충전할 때는 두 커넥터의 전류 출력을 모두 더한다. 집 한도가 100보다 작게 들어온 주기에는 200과 견준다
- **출처:** REQ-2.2, REQ-2.2-A2, REQ-3.2, REQ-2.2-A8, REQ-2.2-A9

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RelayA or RelayB` | `LastLoad + OfferA + OfferB <= Limit` | 조건부 증명 |

### CHG-039 집 전류의 정상값 기억

**While** `LoadOk`가 참인 동안, 충전 제어기는 `LastLoad`를 이번 주기의 `HomeLoad`와 같게 하고 `BadTime`을 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 센서가 이상할 때 쓸 마지막 정상값과 그 뒤 흐른 시간이 필요하다
- **검증:** 시험: 집 전류 0과 1000은 정상값으로 받고, 정상값이 한 번 읽히면 60초를 처음부터 다시 센다
- **출처:** REQ-2.2-A2, REQ-2.2-A7

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `LoadOk` | `LastLoad == HomeLoad and BadTime == ms(0)` | 조건부 증명 |

### CHG-040 집 전류 값이 이상한 시간 세기

**While** `LoadOk`가 거짓인 동안, 충전 제어기는 `LastLoad`를 직전 주기의 값으로 유지하고 `BadTime`을 직전 주기의 값보다 100ms 늘리되 60100에서 멈춰야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 60초가 넘도록 정상값이 없으면 더 믿을 수 없다
- **검증:** 시험: 집 전류 100 다음에 -1이 이어지면 100으로 계산하고, 첫 -1 주기에 100ms, 600번째에 60000ms이다. 1001도 같다
- **출처:** REQ-2.2-A2, REQ-2.2-A7

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not LoadOk` | `LastLoad == pre(LastLoad) and BadTime == min(pre(BadTime) + ms(100), ms(60100))` | 조건부 증명 |

### CHG-041 여유가 이어진 시간 세기

**Where** 커넥터 A와 B 각각의 경우, **While** 직전 주기의 `Paused`와 이번 주기의 `RoomOk`가 모두 참인 동안, 충전 제어기는 `RoomTime`을 직전 주기의 값보다 100ms 늘리되 10000에서 멈춰야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 여유가 10초 이어졌는지 알아야 이을 때를 정할 수 있다
- **검증:** 시험: 쉬던 중 여유가 60이 된 주기에 100ms, 100번째 주기에 10000ms이다. 상대 커넥터가 충전 중이거나 쉬고 있어도 여유 60부터 똑같이 센다
- **출처:** REQ-2.6-A1, REQ-3.2, REQ-3.5-A3, REQ-3.5-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(PausedA) and RoomOk` | `RoomTimeA == min(pre(RoomTimeA) + ms(100), ms(10000))` | 조건부 증명 |
| C2 | `pre(PausedB) and RoomOk` | `RoomTimeB == min(pre(RoomTimeB) + ms(100), ms(10000))` | 조건부 증명 |

### CHG-042 여유가 이어진 시간 되돌리기

**Where** 커넥터 A와 B 각각의 경우, **While** 직전 주기의 `Paused`나 이번 주기의 `RoomOk`가 거짓인 동안, 충전 제어기는 `RoomTime`을 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 여유가 중간에 끊기면 10초를 처음부터 다시 세야 한다
- **검증:** 시험: 여유 60이 99주기 이어진 뒤 한 주기 59이면 0이 된다
- **출처:** REQ-2.6-A1, REQ-3.2, REQ-3.5-A3, REQ-3.5-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not pre(PausedA) or not RoomOk` | `RoomTimeA == ms(0)` | 조건부 증명 |
| C2 | `not pre(PausedB) or not RoomOk` | `RoomTimeB == ms(0)` | 조건부 증명 |

### CHG-043 충전하다가 쉬기 시작한 때 기록

**Where** 커넥터 A와 B 각각의 경우, **When** `ChargeRest`가 참이면, 충전 제어기는 `PauseAge`를 0으로 하고, `PrevPauseAge`를 직전 주기의 `PauseAge`에 100ms를 더한 값으로 하되 3600100을 넘지 않게 하고, `LongRest`를 직전 주기의 `PrevPauseAge`에 100ms를 더한 값이 1시간 이하이면 참으로 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 앞의 두 번이 1시간 안이었는지 알아야 세 번째인지 가릴 수 있다
- **검증:** 시험: 같은 차가 0분, 20분, 40분에 충전하다가 쉬기 시작하면 세 번째에 `LongRest`가 참이다. 0분, 20분, 61분이면 거짓이다. 0분, 20분, 40분, 70분이면 네 번째도 참이다. 처음부터 여유가 없어 기다린 것은 세지 않는다
- **출처:** REQ-2.6-A1, REQ-2.6-A9, REQ-2.6-A10, REQ-3.2, REQ-3.5-A6, REQ-3.5-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `ChargeRestA` | `PauseAgeA == ms(0) and PrevPauseAgeA == min(pre(PauseAgeA) + ms(100), ms(3600100)) and iff(LongRestA, pre(PrevPauseAgeA) + ms(100) <= ms(3600000))` | 조건부 증명 |
| C2 | `ChargeRestB` | `PauseAgeB == ms(0) and PrevPauseAgeB == min(pre(PauseAgeB) + ms(100), ms(3600100)) and iff(LongRestB, pre(PrevPauseAgeB) + ms(100) <= ms(3600000))` | 조건부 증명 |

### CHG-044 쉬기 시작한 뒤의 시간 세기

**Where** 커넥터 A와 B 각각의 경우, **While** `ChargeRest`가 거짓이고 `Car`가 `NoCar`가 아닌 동안, 충전 제어기는 `PauseAge`와 `PrevPauseAge`를 각각 직전 주기의 값보다 100ms 늘리되 3600100에서 멈춰야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 5분과 1시간을 재야 한다
- **검증:** 시험: 충전하다가 쉬기 시작한 주기에 `PauseAge`는 0이고 3000주기 뒤에 300000이다. 같은 차가 꽂혀 있으면 충전 중이거나 정지한 때도 계속 는다
- **출처:** REQ-2.6-A1, REQ-2.6-A10, REQ-3.2, REQ-3.5-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not ChargeRestA and CarA != 'NoCar'` | `PauseAgeA == min(pre(PauseAgeA) + ms(100), ms(3600100)) and PrevPauseAgeA == min(pre(PrevPauseAgeA) + ms(100), ms(3600100))` | 조건부 증명 |
| C2 | `not ChargeRestB and CarB != 'NoCar'` | `PauseAgeB == min(pre(PauseAgeB) + ms(100), ms(3600100)) and PrevPauseAgeB == min(pre(PrevPauseAgeB) + ms(100), ms(3600100))` | 조건부 증명 |

### CHG-051 차가 빠지면 쉰 횟수 지움

**Where** 커넥터 A와 B 각각의 경우, **While** `Car`가 `NoCar`인 동안, 충전 제어기는 `PauseAge`와 `PrevPauseAge`를 모두 3600100으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 쉰 횟수는 같은 차를 충전하는 동안만 센다
- **검증:** 시험: 같은 차가 충전하다가 0분, 20분에 쉬고 30분에 차 상태가 한 주기라도 0이 된 뒤, 다시 꽂은 차가 충전하다가 40분에 쉬면 여유가 10초 이어진 주기에 잇는다
- **출처:** REQ-2.6-A10, REQ-3.2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CarA == 'NoCar'` | `PauseAgeA == ms(3600100) and PrevPauseAgeA == ms(3600100)` | 조건부 증명 |
| C2 | `CarB == 'NoCar'` | `PauseAgeB == ms(3600100) and PrevPauseAgeB == ms(3600100)` | 조건부 증명 |

### CHG-045 세 번째 쉼 표시 유지

**Where** 커넥터 A와 B 각각의 경우, **While** 직전 주기와 이번 주기의 `Paused`가 모두 참인 동안, 충전 제어기는 `LongRest`를 직전 주기의 값과 같게 유지해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 쉬는 동안 5분 기준이 바뀌면 안 된다
- **검증:** 시험: 충전하다가 세 번째로 쉬는 중에 첫 번째로 쉰 때가 1시간을 넘어도 5분을 채워야 잇는다
- **출처:** REQ-2.6-A1, REQ-3.2, REQ-3.5-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `PausedA and pre(PausedA)` | `iff(LongRestA, pre(LongRestA))` | 조건부 증명 |
| C2 | `PausedB and pre(PausedB)` | `iff(LongRestB, pre(LongRestB))` | 조건부 증명 |

### CHG-046 5분을 기다리지 않아도 되는 때

**Where** 커넥터 A와 B 각각의 경우, **While** `Paused`가 거짓이거나, 직전 주기의 `Paused`와 `Relay`가 모두 거짓인 동안, 충전 제어기는 `LongRest`를 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 처음부터 여유가 없어 기다리는 차는 5분을 채우지 않아도 되고, 쉬지 않을 때는 뜻이 없는 값이다
- **검증:** 시험: 충전 중에 거짓이다. 1시간 안에 두 번 쉰 차를 정지한 뒤 여유가 없을 때 시작을 누르면, 여유가 10초 이어진 주기에 충전한다
- **출처:** REQ-2.6-A1, REQ-2.6-A9, REQ-3.2, REQ-2.6-A14

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not PausedA or (not pre(PausedA) and not pre(RelayA))` | `not LongRestA` | 조건부 증명 |
| C2 | `not PausedB or (not pre(PausedB) and not pre(RelayB))` | `not LongRestB` | 조건부 증명 |

### CHG-047 충전한 적이 있는지 기억

충전 제어기는 매 주기에 커넥터마다 `BeenOn`을, `Relay`가 참이거나, `Paused`가 참이거나 `JoinLeft`가 0보다 크면서 직전 주기의 `BeenOn`이 참이면 참으로 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 충전하다가 쉬는 차와 아직 충전하지 못한 차는 시작을 다시 누를 때 다르게 다룬다
- **검증:** 시험: 충전하다가 쉬는 동안 참이고, 처음부터 여유가 없어 기다리는 동안 거짓이다. 정지를 누르거나 차가 빠지면 거짓이다
- **출처:** REQ-2.6-A11, REQ-3.2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(BeenOnA, RelayA or ((PausedA or JoinLeftA > ms(0)) and pre(BeenOnA)))` | 조건부 증명 |
| C2 | 항상 | `iff(BeenOnB, RelayB or ((PausedB or JoinLeftB > ms(0)) and pre(BeenOnB)))` | 조건부 증명 |

### CHG-063 예약 시간 밖에서는 충전하지 않음

**Where** 커넥터 A와 B 각각의 경우, **While** `Closed`가 참인 동안, 곧 예약이 켜져 있고 현재 시각이 시작 시각부터 끝 시각 바로 전까지의 사이(시작이 끝보다 크면 자정을 넘긴다)가 아닌 동안, 충전 제어기는 시작 버튼이나 이전 상태와 관계없이 같은 주기에 `Relay`를 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 복합
- **근거:** 비싼 시간에 충전되면 항의가 들어온다
- **검증:** 시험: 예약 1380(23시)~420(7시), 차 상태 2로 충전 중 현재 시각이 419이면 릴레이 1이고, 420이 된 그 주기에 0, 전류 0이다. 시각 1379와 720에서 시작을 새로 눌러도 0이다. 예약 60~300이면 59와 300에서 0이고 60과 299에서 1이다. 시작 시각과 끝 시각이 같으면 어느 시각에도 0이다. 예약을 끈 커넥터는 시각과 관계없이 전과 같다
- **출처:** REQ-4.1, REQ-4.3, REQ-4.5, REQ-4.5-A1, REQ-4.5-A2, REQ-4.5-A3, REQ-4.5-A5, REQ-4.2-A1, REQ-4.2-A10

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `ClosedA` | `not RelayA` | 조건부 증명 |
| C2 | `ClosedB` | `not RelayB` | 조건부 증명 |

### CHG-064 예약 시간에 저절로 시작

**Where** 커넥터 A와 B 각각의 경우, **While** `RoomOk`가 참이고 직전 주기의 `Paused`와 이번 주기의 `JoinHold`가 거짓인 동안, **If** `Auto`가 참이면, 곧 예약이 켜져 있고 현재 시각이 시작 시각부터 끝 시각 바로 전까지의 사이(시작이 끝보다 크면 자정을 넘긴다)이고 차가 충전을 요구하며, 이번 예약 시간에 끝났거나 건너뛰기로 한 적이 없고(직전 주기의 `Skip`이 거짓) 정지가 이번 주기에도 직전 주기에도 눌려 있지 않고 `OverCut`과 `RestCancel`이 거짓이면, 충전 제어기는 시작 버튼과 관계없이 같은 주기에 `Relay`를 참으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 시작이 늦으면 예약이 안 먹은 줄 알고 전화한다. 줄 수 있는 때에 바로 시작하면 10분을 넘길 일이 없다
- **검증:** 시험: 예약 1380~420, 차 상태 2, 여유가 넉넉할 때 버튼을 누르지 않아도 시각이 1380이 된 그 주기에 릴레이 1, 표시등 2가 된다. 차 상태 1로 기다리다가 3시(180)에 2가 되면 그 주기에 1이다. 예약 시간 안에 차를 꽂아 상태가 2가 된 주기에도 1이다. 시작 시각에 여유가 59이면 릴레이 0, 표시등 4이고, 여유가 60이 된 뒤 100번째 주기에 1이다. 상대 커넥터가 충전 중이어서 전류를 먼저 낮춰야 하면 10주기 뒤에 1이다
- **출처:** REQ-4.1, REQ-4.2, REQ-4.4, REQ-4.4-A1, REQ-4.2-A7, REQ-4.2-A4, REQ-4.2-A10, REQ-4.2-A8, REQ-4.2-A12

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AutoA and RoomOk and not pre(PausedA) and not JoinHoldA` | `RelayA` | 조건부 증명 |
| C2 | `AutoB and RoomOk and not pre(PausedB) and not JoinHoldB` | `RelayB` | 조건부 증명 |

### CHG-065 예약 시간 안에 끝난 충전 기억

**Where** 커넥터 A와 B 각각의 경우, **While** `SchedOn`과 `Window`가 참이고 `Car`가 `NoCar`가 아닌 동안, **If** `SkipNew`가 참이면, 충전 제어기는 같은 주기에 `Skip`을 참으로 해야 한다

- **분류:** 안전 · 필수 · EARS 복합
- **근거:** 사람이 정지했거나 위험해서 끊은 충전이 예약 때문에 곧바로 다시 통하면 안 된다
- **검증:** 시험: 예약 시간 안에 충전하던 중 정지를 눌렀다 떼면 그 뒤 끝 시각까지 릴레이 0, 표시등 1이다. 초과 전류로 끊긴 뒤, 다 찼다가 상태가 2로 돌아온 뒤, 상태가 1이 되었다가 2로 돌아온 뒤, 충전하다가 쉬는 중에 시작을 새로 누른 뒤도 같다. 그때 시작을 새로 누르면 충전하고 끝 시각에 0이 된다. 시작 시각 전에 누른 정지를 시작 시각이 된 뒤에 떼어도 끝 시각까지 0이다
- **출처:** REQ-1.5-A1, REQ-1.3-A1, REQ-1.2-A9, REQ-2.6-A11, REQ-4.2-A1, REQ-4.2-A2, REQ-4.5-A6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SchedOnA and WindowA and CarA != 'NoCar' and SkipNewA` | `SkipA` | 조건부 증명 |
| C2 | `SchedOnB and WindowB and CarB != 'NoCar' and SkipNewB` | `SkipB` | 조건부 증명 |

### CHG-066 저절로 시작하지 않기로 한 것 유지

**Where** 커넥터 A와 B 각각의 경우, **While** `SchedOn`이 참이고 `SchedStart`와 `SchedEnd`가 다르고 `Car`가 `NoCar`가 아니며, `Window`가 참이고 `SkipNew`가 거짓이거나, `Window`와 `StopPress`와 직전 주기의 `WasOpen`이 모두 거짓이면서 정지가 눌리지 않은 채 시작을 새로 누른 주기(`StartPress`가 참이고 `StopBtn`이 거짓)도 아닌 동안, 충전 제어기는 `Skip`을 직전 주기의 값과 같게 유지해야 한다

- **분류:** 안전 · 필수 · EARS 복합
- **근거:** 한 번 끝나거나 건너뛰기로 한 충전이 같은 밤에 저절로 다시 시작되면 안 된다
- **검증:** 시험: 예약 시간 안에 정지한 뒤 몇 시간이 지나도 끝 시각까지 저절로 시작하지 않는다. 20시에 정지를 눌렀다 떼면 23시를 지나 7시까지 그대로 유지된다
- **출처:** REQ-4.2, REQ-4.2-A1, REQ-4.2-A4, REQ-4.2-A2, REQ-4.2-A12

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SchedOnA and SchedStartA != SchedEndA and CarA != 'NoCar' and ((WindowA and not SkipNewA) or (not WindowA and not StopPressA and not pre(WasOpenA) and not (StartPressA and not StopBtnA)))` | `iff(SkipA, pre(SkipA))` | 조건부 증명 |
| C2 | `SchedOnB and SchedStartB != SchedEndB and CarB != 'NoCar' and ((WindowB and not SkipNewB) or (not WindowB and not StopPressB and not pre(WasOpenB) and not (StartPressB and not StopBtnB)))` | `iff(SkipB, pre(SkipB))` | 조건부 증명 |

### CHG-067 다시 저절로 시작하게 함

**Where** 커넥터 A와 B 각각의 경우, **While** `SchedOn`이 거짓이거나, `SchedStart`와 `SchedEnd`가 같거나, `Car`가 `NoCar`이거나, `Window`와 `StopPress`가 거짓이면서 예약 시간이 막 끝났거나(직전 주기의 `WasOpen`이 참) 정지가 눌리지 않은 채 시작을 새로 누른(`StartPress`가 참이고 `StopBtn`이 거짓) 동안, 충전 제어기는 `Skip`을 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 어젯밤에 정지했더라도 오늘 밤 예약은 다시 먹어야 하고, 건너뛰기로 했어도 시작을 누르면 시작 시각에 충전해야 한다
- **검증:** 시험: 예약 시간 안에 정지한 차가 그대로 꽂혀 상태 2이면 다음 날 시작 시각이 된 그 주기에 릴레이 1이다. 예약 시간 안에 정지하고 차를 뺐다가 다시 꽂아 상태가 2가 되어도 1이다. 20시에 정지를 눌러 하룻밤을 건너뛴 차는 그다음 날 23시가 된 주기에 1이다. 20시에 정지를 눌렀다 떼고 21시에 시작을 새로 누르면 그 주기에 릴레이 0, 표시등 4이고, 23시가 된 주기에 1이다. 예약 시간 안에 누른 정지를 끝 시각이 지난 뒤에 떼어도 다음 예약 시간에는 1이다. 예약 시간 밖에 `ctrl_init`이 불려도 시작 시각에 1이다
- **출처:** REQ-4.2, REQ-4.2-A1, REQ-4.2-A4, REQ-4.2-A7, REQ-4.2-A8, REQ-4.2-A2, REQ-4.2-A10, REQ-4.2-A12

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not SchedOnA or SchedStartA == SchedEndA or CarA == 'NoCar' or (not WindowA and not StopPressA and (pre(WasOpenA) or (StartPressA and not StopBtnA)))` | `not SkipA` | 조건부 증명 |
| C2 | `not SchedOnB or SchedStartB == SchedEndB or CarB == 'NoCar' or (not WindowB and not StopPressB and (pre(WasOpenB) or (StartPressB and not StopBtnB)))` | `not SkipB` | 조건부 증명 |

### CHG-068 둘이 함께 새로 시작할 때 B는 30초 뒤에 붙임

**If** `JoinPress`가 참이면, 곧 충전하거나 기다리던 중이 아닌 두 커넥터가 같은 100ms 주기에 새로 시작해 둘 다 충전할 수 있으면, 충전 제어기는 커넥터 B의 `JoinLeftB`를 30000으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 두 커넥터가 한꺼번에 붙지 않게 한다
- **검증:** 시험: 차 상태가 둘 다 2이고 여유가 400, 케이블이 둘 다 320일 때 두 시작을 같은 주기에 새로 누르면 그 주기에 A는 1, 320, B는 0, 표시등 4이다. 290주기 뒤에 A가 200으로 낮아지고 300주기 뒤에 B가 1, 200이 된다. 두 예약의 시작 시각이 같을 때도 같다. 그동안 A가 끝나면 B는 그 주기에 붙는다
- **출처:** REQ-3.5-A26, REQ-3.5-A28

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `JoinPress` | `JoinLeftB == ms(30000)` | 조건부 증명 |

### CHG-069 다 찼던 차는 10분 뒤에 끼어듦

**Where** 커넥터 A와 B 각각의 경우, **If** `JoinRefill`이 참이면, 곧 다 찼던 차가 새로 붙으려는데 다시 시작한 때부터 센 10분이 남아 있고 상대 커넥터가 계속 충전하거나 쉬던 충전을 이으면, 충전 제어기는 같은 주기에 `JoinLeft`를 10분 가운데 남은 시간인 `RefillNow`(다시 시작한 그 주기에는 600000)와 1000 가운데 큰 값으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 한 번 다 찼던 차가 혼자 충전하고 있는 차의 전류를 바로 빼앗지 않게 한다
- **검증:** 시험: A가 다 찬 뒤 B가 혼자 충전 중이고 A의 차 상태가 2로 바뀌었을 때 시작을 새로 누르면 그 주기부터 A는 릴레이 0, 표시등 4이고, 6000주기 뒤에 1이 된다. 그동안 B는 계속 1이고, A가 붙기 10주기 전까지 혼자일 때의 전류를 받는다. B가 충전하고 있지 않으면 A는 누른 그 주기에 1이다
- **출처:** REQ-3.5-A27

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `JoinRefillA` | `JoinLeftA == max(RefillNowA, ms(1000))` | 조건부 증명 |
| C2 | `JoinRefillB` | `JoinLeftB == max(RefillNowB, ms(1000))` | 조건부 증명 |

### CHG-070 다 찼던 차인지 기억

충전 제어기는 매 주기에 커넥터마다 `BeenFull`을, `Car`가 `Full`이거나, 직전 주기의 `BeenFull`이 참이면서 `Car`가 `NoCar`가 아니고 `Relay`가 거짓이면 참으로 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 다시 시작한 차가 다 찼던 차인지 알아야 10분을 둘지 정할 수 있다
- **검증:** 시험: 차 상태가 3이 된 주기부터 참이고, 상태가 2나 1로 바뀌어도 참이다. 차가 빠지거나 릴레이가 1이 된 주기에 거짓이다
- **출처:** REQ-3.5-A27

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(BeenFullA, CarA == 'Full' or (pre(BeenFullA) and CarA != 'NoCar' and not RelayA))` | 조건부 증명 |
| C2 | 항상 | `iff(BeenFullB, CarB == 'Full' or (pre(BeenFullB) and CarB != 'NoCar' and not RelayB))` | 조건부 증명 |

### CHG-071 다 찼던 차의 10분 세기

충전 제어기는 매 주기에 커넥터마다 `RefillLeft`를, `RefillKeep`이 참이면 `RefillNow`(다 찼던 차가 다시 시작한 주기에 600000, 그 뒤 주기마다 100ms씩 줄어드는 값)로 아니면 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 언제 끼어들 수 있는지 알아야 한다
- **검증:** 시험: 다 찼던 차에서 시작을 누른 주기에 600000이고 주기마다 100씩 준다. 정지를 누르거나 차가 빠지거나 릴레이가 1이 된 주기에 0이다. 5분을 기다리다가 여유가 없어 1분을 쉰 뒤 두 커넥터가 함께 이으면 B가 먼저 붙고 A는 남은 시간만 더 기다린다
- **출처:** REQ-3.5-A27

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `RefillLeftA == (RefillNowA if RefillKeepA else ms(0))` | 조건부 증명 |
| C2 | 항상 | `RefillLeftB == (RefillNowB if RefillKeepB else ms(0))` | 조건부 증명 |

### CHG-072 기다리는 동안 누른 정지로 예약 한 번 건너뜀

**Where** 커넥터 A와 B 각각의 경우, **While** `Closed`가 참이고 `SchedStart`와 `SchedEnd`가 다르고 `Car`가 `NoCar`가 아닌 동안, **When** `StopPress`가 참이면, 충전 제어기는 같은 주기에 `Skip`을 참으로 해야 한다

- **분류:** 안전 · 필수 · EARS 복합
- **근거:** 사람이 오늘 밤에는 충전하지 말라고 누른 정지이다
- **검증:** 시험: 예약 1380~420, 차 상태 2로 꽂아 두고 시각 1200에 정지를 눌렀다 떼면 그 주기부터 표시등 1이고, 시각 1380에서 419까지 릴레이 0이다. 420이 되면 표시등 4가 되고, 다음 1380이 된 그 주기에 릴레이 1이다. 건너뛰는 밤에도 예약 시간 안에 시작을 새로 누르면 1이다
- **출처:** REQ-4.2-A4, REQ-4.2-A12

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `ClosedA and SchedStartA != SchedEndA and CarA != 'NoCar' and StopPressA` | `SkipA` | 조건부 증명 |
| C2 | `ClosedB and SchedStartB != SchedEndB and CarB != 'NoCar' and StopPressB` | `SkipB` | 조건부 증명 |

### CHG-073 예약 시간 안이었는지 기억

충전 제어기는 매 주기에 커넥터마다 `WasOpen`을, `SchedOn`과 `Window`가 모두 참이면 참으로 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 예약 시간이 한 번 끝나면 다음 날 밤은 다시 저절로 시작해야 한다
- **검증:** 시험: 예약 1380~420이 켜져 있으면 시각 1380에서 419까지 참이고 420에 거짓이다. 예약을 끄면 거짓이다
- **출처:** REQ-4.2-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(WasOpenA, SchedOnA and WindowA)` | 증명됨 |
| C2 | 항상 | `iff(WasOpenB, SchedOnB and WindowB)` | 증명됨 |

## 증명된 성질

| ID | 성질 | 식 | 판정 |
|---|---|---|---|
| CHG-P1 | 직전 주기까지 통하던 전기는 정지를 누르거나, 차가 더 요구하지 않거나, 너무 많이 써서 끊는 경우(`OverCut`)이거나, 집의 여유를 기다리며 쉬는 때이거나, 예약 시간 밖(`Closed`)이 아니면 끊기지 않는다 | `(implies(pre(RelayA) and CarA == 'Request' and not StopBtnA and not OverCutA and not ClosedA, RelayA or PausedA)) and (implies(pre(RelayB) and CarB == 'Request' and not StopBtnB and not OverCutB and not ClosedB, RelayB or PausedB))` | 증명됨 (2단계 귀납) |
| CHG-P2 | 정지 버튼이 눌려 있으면 전기가 통하지 않고 차에 전류를 허용하지도 않는다 | `(implies(StopBtnA, not RelayA and OfferA == dA(0))) and (implies(StopBtnB, not RelayB and OfferB == dA(0)))` | 증명됨 (1단계 귀납) |
| CHG-P3 | 전기가 끊겨 있다가 통하는 것은 시작 버튼이 눌려 있거나 직전 주기에 차를 기다리는 중을 표시하고 있었을 때와, 예약이 켜져 있고 예약 시간 안이며 차가 충전을 요구할 때뿐이다 | `(implies(rise(RelayA), StartBtnA or pre(LampA) == 'Waiting' or (SchedOnA and WindowA and CarA == 'Request'))) and (implies(rise(RelayB), StartBtnB or pre(LampB) == 'Waiting' or (SchedOnB and WindowB and CarB == 'Request')))` | 증명됨 (2단계 귀납) |
| CHG-P9 | 직전 주기에 정지가 눌려 있었다면 시작 버튼이 눌려 있을 때만 전기가 통한다 | `(implies(pre(StopHeldA) and RelayA, StartBtnA)) and (implies(pre(StopHeldB) and RelayB, StartBtnB))` | 증명됨 (2단계 귀납) |
| CHG-P4 | 전기가 통하는 동안 차에 허용한 전류는 케이블이 버티는 값 이하이고 차가 전류를 너무 많이 쓴 시간은 5초 이하이다 | `(implies(RelayA, OfferA <= CableA and OverTimeA <= ms(5000))) and (implies(RelayB, OfferB <= CableB and OverTimeB <= ms(5000)))` | 증명됨 (1단계 귀납) |
| CHG-P5 | 차에 전류를 허용할 때는 6A 이상이다. 다만 두 차가 쓸 수 있는 전류가 12A보다 적고 상대 커넥터에도 전기가 통하거나 기다리는 중을 표시하고 있을 때와, 직전 주기에 어느 커넥터에 6A보다 적게 허용했다가 0.1A 올린 때는 3A 이상이다 | `(OfferA == dA(0) or OfferA >= dA(60) or (OfferA >= dA(30) and (((HomeLimit if HomeLimit >= dA(100) else dA(200)) - LastLoad < dA(120) and (RelayB or LampB == 'Waiting')) or (pre(OfferA) > dA(0) and OfferA == pre(OfferA) + dA(1)) or (pre(OfferB) > dA(0) and OfferA == pre(OfferB) + dA(1))))) and (OfferB == dA(0) or OfferB >= dA(60) or (OfferB >= dA(30) and (((HomeLimit if HomeLimit >= dA(100) else dA(200)) - LastLoad < dA(120) and (RelayA or LampA == 'Waiting')) or (pre(OfferA) > dA(0) and OfferB == pre(OfferA) + dA(1)) or (pre(OfferB) > dA(0) and OfferB == pre(OfferB) + dA(1)))))` | 증명됨 (1단계 귀납) |
| CHG-P6 | 완료 표시가 켜진 동안에는 전기가 끊겨 있다 | `(implies(LampA == 'Done', not RelayA)) and (implies(LampB == 'Done', not RelayB))` | 증명됨 (1단계 귀납) |
| CHG-P8 | 차가 다 찼다고 하면 그 주기에 완료가 표시되고 전기가 끊긴다 | `(implies(CarA == 'Full', LampA == 'Done' and not RelayA)) and (implies(CarB == 'Full', LampB == 'Done' and not RelayB))` | 증명됨 (1단계 귀납) |
| CHG-P7 | 차가 충전을 요구하고 있지 않으면 커넥터에 전기가 통하지 않는다 | `(implies(CarA != 'Request', not RelayA)) and (implies(CarB != 'Request', not RelayB))` | 증명됨 (1단계 귀납) |
| CHG-P10 | 차의 준비를 기다리는 동안 시작 요청을 받은 뒤 흐른 시간은 60초보다 짧다 | `(implies(PendingA, WaitTimeA < ms(60000))) and (implies(PendingB, WaitTimeB < ms(60000)))` | 증명됨 (1단계 귀납) |
| CHG-P11 | 시작을 새로 누르지 않았고 직전 주기에 `HoldLive`, `Pending`, `Paused`, `Relay`가 모두 거짓이고 `JoinLeft`가 0이었고, 예약 시간 안이면서 아직 저절로 시작할 수 있는 때(직전 주기의 `Skip`이 거짓)도 아니면, 정지를 떼더라도 전기가 통하거나 차의 준비나 집의 여유나 차례를 기다리거나 `HoldLive`가 참이 되지 않는다 | `(implies(not StartPressA and not pre(HoldLiveA) and not pre(PendingA) and not pre(PausedA) and pre(JoinLeftA) == ms(0) and not pre(RelayA) and not (SchedOnA and WindowA and not pre(SkipA)), not RelayA and not PendingA and not PausedA and JoinLeftA == ms(0) and not HoldLiveA)) and (implies(not StartPressB and not pre(HoldLiveB) and not pre(PendingB) and not pre(PausedB) and pre(JoinLeftB) == ms(0) and not pre(RelayB) and not (SchedOnB and WindowB and not pre(SkipB)), not RelayB and not PendingB and not PausedB and JoinLeftB == ms(0) and not HoldLiveB))` | 증명됨 (1단계 귀납) |
| CHG-P12 | 초과 전류로 끊는 주기(`OverCut`이 참)에는 전기가 끊기고 차의 준비나 집의 여유나 차례를 기다리지도 않으며 누르고 있던 시작도 쓸 수 없게 된다 | `(implies(OverCutA, not RelayA and not PendingA and not PausedA and JoinLeftA == ms(0) and not HoldLiveA)) and (implies(OverCutB, not RelayB and not PendingB and not PausedB and JoinLeftB == ms(0) and not HoldLiveB))` | 증명됨 (2단계 귀납) |
| CHG-P13 | `NeedPress`가 참인 동안에는 누르고 있는 시작을 정지를 떼는 순간 쓸 수 없다 | `(implies(NeedPressA, not HoldLiveA)) and (implies(NeedPressB, not HoldLiveB))` | 증명됨 (1단계 귀납) |
| CHG-P14 | `NeedPress`가 참인 동안에는 `HoldLive`가 거짓이고, 직전 주기에 `NeedPress`가 참이고 정지가 눌려 있었다면 이번 주기에 시작을 새로 누른 때에만 전기가 통한다 | `(implies(NeedPressA, not HoldLiveA) and implies(pre(NeedPressA) and pre(StopHeldA) and RelayA, StartPressA)) and (implies(NeedPressB, not HoldLiveB) and implies(pre(NeedPressB) and pre(StopHeldB) and RelayB, StartPressB))` | 증명됨 (2단계 귀납) |
| CHG-P15 | 전기가 통하는 커넥터가 있는 동안 다른 전기 제품의 전류 측정값이 정상이면 그 전류와 두 차에 허용한 전류의 합이 집 전체 한도 이하이고, 정상이 아니면 정상값이 없었던 시간이 60초 이하이다. 집 전체 한도는 입력값이 10.0A 이상이면 그 값이고, 10.0A보다 작으면 20.0A이다 | `implies(RelayA or RelayB, HomeLoad + OfferA + OfferB <= (HomeLimit if HomeLimit >= dA(100) else dA(200)) if HomeLoad >= dA(0) and HomeLoad <= dA(1000) else BadTime <= ms(60000))` | 증명됨 (1단계 귀납) |
| CHG-P16 | 직전 주기에 한 커넥터만 통하고 있었고 이번 주기에도 통하며, 다른 전기 제품의 전류가 정상값이고 그 값과 집 한도가 직전 주기와 같은데, 다른 전기 제품과 그 차가 실제로 쓰는 전류의 합이 집 전체 한도(입력값이 10.0A보다 작으면 20.0A)보다 1.0A 넘게 많다면, 그 커넥터의 초과 시간을 세고 있고 5초를 넘지 않았다 | `(implies(pre(RelayA) and RelayA and not pre(RelayB) and HomeLoad == pre(LastLoad) and HomeLimit == pre(HomeLimit) and HomeLoad + MeasA > (HomeLimit if HomeLimit >= dA(100) else dA(200)) + dA(10), OverTimeA == pre(OverTimeA) + ms(100) and OverTimeA <= ms(5000))) and (implies(pre(RelayB) and RelayB and not pre(RelayA) and HomeLoad == pre(LastLoad) and HomeLimit == pre(HomeLimit) and HomeLoad + MeasB > (HomeLimit if HomeLimit >= dA(100) else dA(200)) + dA(10), OverTimeB == pre(OverTimeB) + ms(100) and OverTimeB <= ms(5000)))` | 증명됨 (2단계 귀납) |
| CHG-P17 | 혼자 충전하고 상대 커넥터가 1초 안에 붙을 차례도 아닌 동안에는 차에 허용한 전류가 케이블이 버티는 값이거나, 마지막 정상값으로 계산한 집 전체가 딱 한도(입력값이 10.0A보다 작으면 20.0A)가 되는 값이거나, 직전 주기보다 0.1A 올린 값이다 | `(implies(RelayA and not RelayB and (JoinLeftB == ms(0) or JoinLeftB > ms(1000)), OfferA == CableA or LastLoad + OfferA == (HomeLimit if HomeLimit >= dA(100) else dA(200)) or (pre(RelayA) and OfferA == pre(OfferA) + dA(1)))) and (implies(RelayB and not RelayA and (JoinLeftA == ms(0) or JoinLeftA > ms(1000)), OfferB == CableB or LastLoad + OfferB == (HomeLimit if HomeLimit >= dA(100) else dA(200)) or (pre(RelayB) and OfferB == pre(OfferB) + dA(1))))` | 증명됨 (1단계 귀납) |
| CHG-P19 | 차가 충전을 요구하는데 기다리는 중을 표시하는 것은, 상대 커넥터에 전기가 통하고 있어 차례를 기다리는 시간이 30초(다 찼던 차이면 10분) 이하로 남았거나, 예약이 켜져 있는데 예약 시간 밖이거나 직전 주기에 정지가 눌려 있었거나, 쉬고 있으면서 정상값을 읽은 지 60초가 넘었거나, 차가 쓸 수 있는 전류가 6A보다 적거나, 여유가 이어진 시간이 10초보다 짧거나, 5분을 쉬어야 하는데 쉬기 시작한 지 5분이 안 되었을 때뿐이다. 차례를 기다리는 시간이 30초 넘게 남았거나 10분을 세고 있는(`RefillLeft`가 0보다 큰) 것은 다 찼던 차(`BeenFull`이 참)뿐이고, 다 찼던 차에는 이어지는 충전에서 전기가 통한 적이 없다(`BeenOn`이 거짓) | `(implies(LampA == 'Waiting' and CarA == 'Request', (JoinLeftA > ms(0) and (JoinLeftA <= ms(30000) or (BeenFullA and JoinLeftA <= ms(600000))) and RelayB) or (SchedOnA and (not WindowA or pre(StopHeldA))) or (PausedA and (BadTime > ms(60000) or (HomeLimit if HomeLimit >= dA(100) else dA(200)) - LastLoad < dA(60) or RoomTimeA < ms(10000) or (LongRestA and PauseAgeA < ms(300000)))))) and (implies(LampB == 'Waiting' and CarB == 'Request', (JoinLeftB > ms(0) and (JoinLeftB <= ms(30000) or (BeenFullB and JoinLeftB <= ms(600000))) and RelayA) or (SchedOnB and (not WindowB or pre(StopHeldB))) or (PausedB and (BadTime > ms(60000) or (HomeLimit if HomeLimit >= dA(100) else dA(200)) - LastLoad < dA(60) or RoomTimeB < ms(10000) or (LongRestB and PauseAgeB < ms(300000)))))) and (implies(RefillLeftA > ms(0) or JoinLeftA > ms(30000), BeenFullA) and not (BeenFullA and BeenOnA)) and (implies(RefillLeftB > ms(0) or JoinLeftB > ms(30000), BeenFullB) and not (BeenFullB and BeenOnB))` | 증명됨 (2단계 귀납) |
| CHG-P21 | 쉬던 충전에서 전기가 다시 통하거나 차례를 기다리기 시작하는 것은 여유가 이어진 시간이 10초가 되었고, 5분을 쉬어야 했다면 쉬기 시작한 지 5분이 지난 때뿐이다 | `(implies(pre(PausedA) and (RelayA or JoinLeftA > ms(0)), RoomTimeA >= ms(10000) and (not pre(LongRestA) or PauseAgeA >= ms(300000)))) and (implies(pre(PausedB) and (RelayB or JoinLeftB > ms(0)), RoomTimeB >= ms(10000) and (not pre(LongRestB) or PauseAgeB >= ms(300000))))` | 증명됨 (1단계 귀납) |
| CHG-P18 | 충전 중이거나 기다리는 중을 표시하던 차가 충전을 요구하고 정지가 눌려 있지 않고 시작을 새로 누르지 않았고 너무 많이 써서 끊는 경우(`OverCut`)가 아니고 예약 설정(켜짐, 시작 시각, 끝 시각)이 직전 주기와 같으면, 여전히 충전 중이거나 기다리는 중을 표시한다 | `(implies(pre(LampA) in {'Charging', 'Waiting'} and CarA == 'Request' and not StopBtnA and not StartPressA and not OverCutA and iff(SchedOnA, pre(SchedOnA)) and SchedStartA == pre(SchedStartA) and SchedEndA == pre(SchedEndA), LampA in {'Charging', 'Waiting'})) and (implies(pre(LampB) in {'Charging', 'Waiting'} and CarB == 'Request' and not StopBtnB and not StartPressB and not OverCutB and iff(SchedOnB, pre(SchedOnB)) and SchedStartB == pre(SchedStartB) and SchedEndB == pre(SchedEndB), LampB in {'Charging', 'Waiting'}))` | 증명됨 (2단계 귀납) |
| CHG-P20 | 쉬던 차가 꽂혀 있고 다 차지 않았고 정지가 눌려 있지 않고 시작을 새로 누르지 않았고 예약 시간 밖(`Closed`)이 아니면, 계속 쉬거나 차례를 기다리거나 전기가 통한다 | `(implies(pre(PausedA) and CarA in {'NotReady', 'Request'} and not StopBtnA and not StartPressA and not ClosedA, PausedA or JoinLeftA > ms(0) or RelayA)) and (implies(pre(PausedB) and CarB in {'NotReady', 'Request'} and not StopBtnB and not StartPressB and not ClosedB, PausedB or JoinLeftB > ms(0) or RelayB))` | 증명됨 (1단계 귀납) |
| CHG-P22 | 충전하다가 쉬던 중에 시작을 새로 누르면 그 주기에 전기가 통하지 않고, 차의 준비나 집의 여유나 차례를 기다리지도 않으며, 누르고 있는 시작을 정지를 떼는 순간 쓸 수도 없다 | `(implies(pre(PausedA) and pre(BeenOnA) and StartPressA, not RelayA and not PendingA and not PausedA and JoinLeftA == ms(0) and not HoldLiveA)) and (implies(pre(PausedB) and pre(BeenOnB) and StartPressB, not RelayB and not PendingB and not PausedB and JoinLeftB == ms(0) and not HoldLiveB))` | 증명됨 (1단계 귀납) |
| CHG-P23 | 두 커넥터에 모두 전기가 통하면 두 차에 허용한 전류가 같다 | `implies(RelayA and RelayB, OfferA == OfferB)` | 증명됨 (1단계 귀납) |
| CHG-P24 | 두 커넥터에 모두 전기가 통하면 허용한 전류는 두 케이블이 버티는 값을 모두 넘지 않고, 그 전류는 작은 쪽 케이블의 값이거나, 0.1A씩 더 주면 마지막 정상값으로 계산한 집 전체 한도(입력값이 10.0A보다 작으면 20.0A)를 넘는 값이거나, 직전 주기에 통하던 한 커넥터의 전류에서 0.1A 올린 값이다이다 | `implies(RelayA and RelayB, OfferA <= CableA and OfferB <= CableB and (OfferA == CableA or OfferB == CableB or LastLoad + OfferA + OfferB + dA(2) > (HomeLimit if HomeLimit >= dA(100) else dA(200)) or (pre(RelayA) and OfferA == pre(OfferA) + dA(1)) or (pre(RelayB) and OfferB == pre(OfferB) + dA(1))))` | 증명됨 (1단계 귀납) |
| CHG-P25 | 한 커넥터가 충전 중을 표시하는데 상대 커넥터의 차가 충전을 요구하며 기다리는 중을 표시하면, 전류가 모자라서가 아니라 나눌 6A가 있고 상대 커넥터가 30초(다 찼던 차이면 10분) 안에 붙을 차례이거나, 예약이 켜져 있는데 예약 시간 밖이거나 직전 주기에 정지가 눌려 있었거나, 쉬었다 이을 10초나 5분을 아직 채우지 못한 것이다. 차례를 기다리는 시간이 30초 넘게 남았거나 10분을 세고 있는(`RefillLeft`가 0보다 큰) 것은 다 찼던 차(`BeenFull`이 참)뿐이고, 다 찼던 차에는 이어지는 충전에서 전기가 통한 적이 없다(`BeenOn`이 거짓) | `(implies(LampA == 'Charging' and LampB == 'Waiting' and CarB == 'Request', BadTime <= ms(60000) and (HomeLimit if HomeLimit >= dA(100) else dA(200)) - LastLoad >= dA(60) and ((JoinLeftB > ms(0) and (JoinLeftB <= ms(30000) or (BeenFullB and JoinLeftB <= ms(600000)))) or (SchedOnB and (not WindowB or pre(StopHeldB))) or (PausedB and (RoomTimeB < ms(10000) or (LongRestB and PauseAgeB < ms(300000))))))) and (implies(LampB == 'Charging' and LampA == 'Waiting' and CarA == 'Request', BadTime <= ms(60000) and (HomeLimit if HomeLimit >= dA(100) else dA(200)) - LastLoad >= dA(60) and ((JoinLeftA > ms(0) and (JoinLeftA <= ms(30000) or (BeenFullA and JoinLeftA <= ms(600000)))) or (SchedOnA and (not WindowA or pre(StopHeldA))) or (PausedA and (RoomTimeA < ms(10000) or (LongRestA and PauseAgeA < ms(300000))))))) and (implies(RefillLeftA > ms(0) or JoinLeftA > ms(30000), BeenFullA) and not (BeenFullA and BeenOnA)) and (implies(RefillLeftB > ms(0) or JoinLeftB > ms(30000), BeenFullB) and not (BeenFullB and BeenOnB))` | 증명됨 (2단계 귀납) |
| CHG-P26 | 직전 주기에 전기가 통하던 차가 충전을 요구하고 정지가 눌려 있지 않고 너무 많이 써서 끊는 경우(`OverCut`)가 아니고 예약 시간 밖(`Closed`)도 아니고 집에 6A 이상 남아 있으면, 상대 커넥터가 무엇을 하든 계속 통한다. 남은 전류는 정상값을 읽은 지 60초 이하일 때의 마지막 정상값으로 계산한다 | `(implies(pre(RelayA) and CarA == 'Request' and not StopBtnA and not OverCutA and not ClosedA and BadTime <= ms(60000) and (HomeLimit if HomeLimit >= dA(100) else dA(200)) - LastLoad >= dA(60), RelayA)) and (implies(pre(RelayB) and CarB == 'Request' and not StopBtnB and not OverCutB and not ClosedB and BadTime <= ms(60000) and (HomeLimit if HomeLimit >= dA(100) else dA(200)) - LastLoad >= dA(60), RelayB))` | 증명됨 (1단계 귀납) |
| CHG-P27 | 직전 주기부터 두 커넥터에 모두 전기가 통하고 있고 다른 전기 제품의 전류가 정상값이며 그 값과 집 한도가 직전 주기와 같은데, 다른 전기 제품과 두 차가 실제로 쓰는 전류의 합이 집 전체 한도(입력값이 10.0A보다 작으면 20.0A)보다 2.0A 넘게 많다면, 적어도 한 커넥터는 허용 전류를 낮춘 지 5초 이하이면서 초과 시간을 세고 있고 두 커넥터 모두 5초를 넘지 않았다 | `implies(pre(RelayA) and pre(RelayB) and RelayA and RelayB and HomeLoad == pre(LastLoad) and HomeLimit == pre(HomeLimit) and HomeLoad + MeasA + MeasB > (HomeLimit if HomeLimit >= dA(100) else dA(200)) + dA(20), ((OverTimeA == pre(OverTimeA) + ms(100) and pre(LowerAgeA) + ms(100) <= ms(5000)) or (OverTimeB == pre(OverTimeB) + ms(100) and pre(LowerAgeB) + ms(100) <= ms(5000))) and OverTimeA <= ms(5000) and OverTimeB <= ms(5000))` | 증명됨 (2단계 귀납) |
| CHG-P28 | 한 커넥터에 전기가 계속 통하는 중에 상대 커넥터가 새로 붙는 주기에는, 다른 전기 제품의 전류가 정상값이고 그 값과 집 한도가 직전 주기와 같다면, 다른 전기 제품의 전류와 통하던 차에 직전 주기까지 허용한 전류와 새로 붙는 차에 허용한 전류를 더해도 집 전체 한도(입력값이 10.0A보다 작으면 20.0A)를 넘지 않는다 | `(implies(pre(RelayA) and RelayA and not pre(RelayB) and RelayB and HomeLoad == pre(LastLoad) and HomeLimit == pre(HomeLimit), HomeLoad + pre(OfferA) + OfferB <= (HomeLimit if HomeLimit >= dA(100) else dA(200)))) and (implies(pre(RelayB) and RelayB and not pre(RelayA) and RelayA and HomeLoad == pre(LastLoad) and HomeLimit == pre(HomeLimit), HomeLoad + pre(OfferB) + OfferA <= (HomeLimit if HomeLimit >= dA(100) else dA(200))))` | 증명됨 (2단계 귀납) |
| CHG-P29 | 직전 주기에 두 커넥터에 모두 전기가 통하고 있었고 한 차가 그때 허용한 전류보다 1.0A 넘게 많이 쓰고 있으며, 마지막 정상값으로 본 다른 전기 제품의 전류와 두 커넥터의 측정값을 더한 값이 집 전체 한도(입력값이 10.0A보다 작으면 20.0A)를 넘는데도 그 차에 전기가 통하는 것은, 그 차의 허용 전류를 낮춘 지 5초 이하인 때뿐이다 | `(implies(pre(RelayA) and pre(RelayB) and RelayA and MeasA > pre(OfferA) + dA(10) and LastLoad + MeasA + MeasB > (HomeLimit if HomeLimit >= dA(100) else dA(200)), pre(LowerAgeA) + ms(100) <= ms(5000))) and (implies(pre(RelayB) and pre(RelayA) and RelayB and MeasB > pre(OfferB) + dA(10) and LastLoad + MeasA + MeasB > (HomeLimit if HomeLimit >= dA(100) else dA(200)), pre(LowerAgeB) + ms(100) <= ms(5000)))` | 증명됨 (1단계 귀납) |
| CHG-P30 | 예약을 켠 커넥터는 현재 시각이 예약 시작 시각부터 끝 시각 바로 전까지의 사이(시작이 끝보다 크면 자정을 넘긴다)가 아니면 전기가 통하지 않고 차에 전류를 허용하지도 않으며 충전 중을 표시하지도 않는다. 시작 시각과 끝 시각이 같으면 늘 그렇다 | `(implies(SchedOnA and (SchedStartA == SchedEndA or (SchedStartA < SchedEndA and (Clock < SchedStartA or Clock >= SchedEndA)) or (SchedStartA > SchedEndA and Clock < SchedStartA and Clock >= SchedEndA)), not RelayA and OfferA == dA(0) and LampA != 'Charging')) and (implies(SchedOnB and (SchedStartB == SchedEndB or (SchedStartB < SchedEndB and (Clock < SchedStartB or Clock >= SchedEndB)) or (SchedStartB > SchedEndB and Clock < SchedStartB and Clock >= SchedEndB)), not RelayB and OfferB == dA(0) and LampB != 'Charging'))` | 증명됨 (1단계 귀납) |
| CHG-P31 | 예약을 켠 커넥터에서 예약 시간 안에 차가 충전을 요구하고, 이번 예약 시간에 충전이 끝났거나 건너뛰기로 한 적이 없고(`Skip`이 거짓), 직전 주기에 정지가 눌려 있지도 않았으면, 충전 중이거나, 상대 커넥터가 충전 중이어서 차례를 기다리거나(다 찼던 차이면 10분, 아니면 30초 이하), 집에 남는 전류가 6A보다 적거나 정상값을 읽은 지 60초가 넘었거나, 그런 일로 쉰 뒤 10초나 5분을 채우는 중이다. 차례를 기다리는 시간이 30초 넘게 남았거나 10분을 세고 있는(`RefillLeft`가 0보다 큰) 것은 다 찼던 차(`BeenFull`이 참)뿐이고, 다 찼던 차에는 이어지는 충전에서 전기가 통한 적이 없다(`BeenOn`이 거짓) | `(implies(RefillLeftA > ms(0) or JoinLeftA > ms(30000), BeenFullA) and not (BeenFullA and BeenOnA) and implies(SchedOnA and ((SchedStartA < SchedEndA and Clock >= SchedStartA and Clock < SchedEndA) or (SchedStartA > SchedEndA and (Clock >= SchedStartA or Clock < SchedEndA))) and CarA == 'Request' and not SkipA and not pre(StopHeldA), RelayA or (RelayB and JoinLeftA > ms(0) and (JoinLeftA <= ms(30000) or (BeenFullA and JoinLeftA <= ms(600000)))) or (PausedA and (BadTime > ms(60000) or (HomeLimit if HomeLimit >= dA(100) else dA(200)) - LastLoad < dA(60) or RoomTimeA < ms(10000) or (LongRestA and PauseAgeA < ms(300000)))))) and (implies(RefillLeftB > ms(0) or JoinLeftB > ms(30000), BeenFullB) and not (BeenFullB and BeenOnB) and implies(SchedOnB and ((SchedStartB < SchedEndB and Clock >= SchedStartB and Clock < SchedEndB) or (SchedStartB > SchedEndB and (Clock >= SchedStartB or Clock < SchedEndB))) and CarB == 'Request' and not SkipB and not pre(StopHeldB), RelayB or (RelayA and JoinLeftB > ms(0) and (JoinLeftB <= ms(30000) or (BeenFullB and JoinLeftB <= ms(600000)))) or (PausedB and (BadTime > ms(60000) or (HomeLimit if HomeLimit >= dA(100) else dA(200)) - LastLoad < dA(60) or RoomTimeB < ms(10000) or (LongRestB and PauseAgeB < ms(300000))))))` | 증명됨 (2단계 귀납) |
| CHG-P32 | 예약 시간에 저절로 시작하지 않기로 하는 것(`Skip`이 새로 참이 됨)은 정지가 눌려 있거나, 다 찼거나, 초과 전류로 끊었거나, 충전하던 차가 준비 안 됨으로 바뀌었거나, 충전하다가 쉰 뒤 여유나 차례를 기다리던 요청을 시작을 새로 눌러 취소한 때뿐이다 | `(implies(rise(SkipA), StopBtnA or CarA == 'Full' or OverCutA or (CarA == 'NotReady' and pre(RelayA)) or (pre(BeenOnA) and (pre(PausedA) or pre(JoinLeftA) > ms(0)) and StartPressA))) and (implies(rise(SkipB), StopBtnB or CarB == 'Full' or OverCutB or (CarB == 'NotReady' and pre(RelayB)) or (pre(BeenOnB) and (pre(PausedB) or pre(JoinLeftB) > ms(0)) and StartPressB)))` | 증명됨 (1단계 귀납) |
| CHG-P33 | 예약을 켠 커넥터에서 예약 시간 안에 정지를 눌렀거나 시작 시각을 기다리는 동안 정지를 누른 뒤에는(직전 주기의 `Skip`이 참), 차를 빼지 않는 한 시작 버튼이 눌려 있거나 직전 주기에 차의 준비나 집의 여유나 차례를 기다리고 있었을 때만 전기가 새로 통한다 | `(implies(pre(SkipA) and SchedOnA and WindowA and rise(RelayA), StartBtnA or pre(PendingA) or pre(PausedA) or pre(JoinLeftA) > ms(0))) and (implies(pre(SkipB) and SchedOnB and WindowB and rise(RelayB), StartBtnB or pre(PendingB) or pre(PausedB) or pre(JoinLeftB) > ms(0)))` | 증명됨 (1단계 귀납) |
| CHG-P34 | 저절로 시작하지 않기로 한 것(`Skip`이 참)은 차가 빠지거나, 예약이 꺼지거나, 시작 시각과 끝 시각이 같아지거나, 예약 시간이 막 끝난 때(직전 주기에는 예약 시간 안이었고 이번 주기에는 밖)이거나, 예약 시간 밖에서 시작을 새로 누른 때에만 풀린다 | `(implies(pre(SkipA) and not SkipA, CarA == 'NoCar' or not SchedOnA or SchedStartA == SchedEndA or (not WindowA and (pre(WasOpenA) or StartPressA)))) and (implies(pre(SkipB) and not SkipB, CarB == 'NoCar' or not SchedOnB or SchedStartB == SchedEndB or (not WindowB and (pre(WasOpenB) or StartPressB))))` | 증명됨 (1단계 귀납) |

## 상황 예

솔버가 조건마다 경계의 안팎에서 고른 예이고, 마지막 칸은 사람이 확인했는지입니다. 빌드할 때마다 계약이 지금도 같은 결과를 내는지 다시 증명합니다.

| ID | 상황 | 결과 | 사람 확인 |
|---|---|---|---|
| EVC-CHG-S1 | 커넥터 A의 예약이 꺼져 있을 때: 20A 케이블로 충전 중에 정지 버튼을 누름 → 바로 끊기고 "차가 꽂혀 있음"을 표시한다 (`CarA`=Request, `StopBtnA`=참, `StartBtnA`=거짓, `MeasA`=200, `pre(OfferA)`=200, `pre(RelayA)`=참, `SchedOnA`=거짓) | `RelayA`=거짓, `OfferA`=0, `LampA`=Plugged, `PendingA`=거짓 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S2 | 커넥터 A의 예약이 꺼져 있을 때: 커넥터 B에 차가 없을 때, 집에 여유가 넉넉할 때(한도 50A, 다른 전기 제품 10A) 20A 케이블로 충전 중에 차가 20.1A를 씀 → 끊지 않고 계속 충전하며 "충전 중"을 표시한다 (`CarA`=Request, `StopBtnA`=거짓, `CableA`=200, `HomeLimit`=500, `HomeLoad`=100, `MeasA`=201, `pre(OfferA)`=200, `pre(RelayA)`=참, `CarB`=NoCar, `SchedOnA`=거짓) | `RelayA`=참, `OfferA`=200, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S3 | 커넥터 A의 예약이 꺼져 있을 때: 커넥터 B에 차가 없을 때, 집에 여유가 넉넉할 때(한도 50A, 다른 전기 제품 10A) 20A 케이블로 충전 중에 차가 딱 20A를 씀 → 20A를 허용하며 계속 충전한다 (`CarA`=Request, `StopBtnA`=거짓, `CableA`=200, `HomeLimit`=500, `HomeLoad`=100, `MeasA`=200, `pre(OfferA)`=200, `pre(RelayA)`=참, `CarB`=NoCar, `SchedOnA`=거짓) | `RelayA`=참, `OfferA`=200, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S4 | 커넥터 A의 예약이 꺼져 있을 때: 직전에 차례를 기다리던 것이 아닐 때, 꽂혔지만 아직 준비되지 않은, 충전 중이거나 여유를 기다리며 쉬던 것도 아닌 차에서 시작을 누름 → 전기는 통하지 않고 "기다리는 중"을 표시한다 (`CarA`=NotReady, `StopBtnA`=거짓, `StartBtnA`=참, `pre(StartHeldA)`=거짓, `pre(RelayA)`=거짓, `pre(PausedA)`=거짓, `pre(JoinLeftA)`=0, `SchedOnA`=거짓) | `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting, `PendingA`=참 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S5 | 커넥터 A의 예약이 꺼져 있을 때: 커넥터 B에 차가 없을 때, 집에 여유가 넉넉할 때(한도 50A, 다른 전기 제품 10A) 시작을 누른 지 60초 안에, 기다리던 차가 충전을 요구함 → 20A 케이블이면 20A로 저절로 충전을 시작한다 (`CarA`=Request, `StopBtnA`=거짓, `StartBtnA`=거짓, `CableA`=200, `HomeLimit`=500, `HomeLoad`=100, `pre(PendingA)`=참, `pre(WaitTimeA)`=30000, `CarB`=NoCar, `SchedOnA`=거짓) | `RelayA`=참, `OfferA`=200, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S6 | 커넥터 A의 예약이 꺼져 있을 때: 충전하던 차가 준비 안 됨으로 바뀜 → 전기를 끊고 "차가 꽂혀 있음"을 표시한다 (`CarA`=NotReady, `StopBtnA`=거짓, `StartBtnA`=거짓, `pre(RelayA)`=참, `SchedOnA`=거짓) | `RelayA`=거짓, `OfferA`=0, `LampA`=Plugged, `PendingA`=거짓 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S7 | 커넥터 A의 예약이 꺼져 있을 때: 완료된 차가 꽂힌 채로 다시 충전을 요구하고 버튼은 누르지 않음 → 충전하지 않고 "차가 꽂혀 있음"을 표시한다 (`CarA`=Request, `StopBtnA`=거짓, `StartBtnA`=거짓, `pre(LampA)`=Done, `SchedOnA`=거짓) | `RelayA`=거짓, `OfferA`=0, `LampA`=Plugged | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S8 | 충전한 적 없는 다 찬 차에서 시작을 누름 → 충전하지 않고 "완료"를 표시한다 (`CarA`=Full, `StopBtnA`=거짓, `StartBtnA`=참, `pre(LampA)`=Plugged, `pre(StartHeldA)`=거짓) | `RelayA`=거짓, `OfferA`=0, `LampA`=Done | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S9 | 커넥터 A의 예약이 꺼져 있을 때: 충전을 요구하는 차에서 시작과 정지를 동시에 누름 → 충전하지 않고 "차가 꽂혀 있음"을 표시한다 (`CarA`=Request, `StopBtnA`=참, `StartBtnA`=참, `pre(RelayA)`=거짓, `pre(StartHeldA)`=거짓, `SchedOnA`=거짓) | `RelayA`=거짓, `OfferA`=0, `LampA`=Plugged | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S10 | 커넥터 A의 예약이 꺼져 있을 때: 커넥터 B에 차가 없을 때, 집에 여유가 넉넉할 때(한도 50A, 다른 전기 제품 10A) 32A 케이블로 충전 중에 거의 다 찬 차가 스스로 3A만 씀 → 32A를 허용하며 계속 충전한다 (`CarA`=Request, `StopBtnA`=거짓, `CableA`=320, `HomeLimit`=500, `HomeLoad`=100, `MeasA`=30, `pre(OfferA)`=320, `pre(RelayA)`=참, `CarB`=NoCar, `SchedOnA`=거짓) | `RelayA`=참, `OfferA`=320, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S17 | 커넥터 A의 예약이 꺼져 있을 때: 커넥터 B에 차가 없을 때, 집에 여유가 넉넉할 때(한도 50A, 다른 전기 제품 10A) 20A 케이블로 충전 중에 차가 21.1A를 쓴 것이 5.0초 이어짐 → 아직 끊지 않고 계속 충전한다 (`CarA`=Request, `StopBtnA`=거짓, `CableA`=200, `HomeLimit`=500, `HomeLoad`=100, `MeasA`=211, `pre(OfferA)`=200, `pre(RelayA)`=참, `pre(OverTimeA)`=4900, `CarB`=NoCar, `pre(RelayB)`=거짓, `SchedOnA`=거짓) | `RelayA`=참, `OfferA`=200, `LampA`=Charging, `OverTimeA`=5000 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S18 | 커넥터 A의 예약이 꺼져 있을 때: 20A 케이블로 충전 중에 차가 21.1A를 쓴 것이 5.1초 이어짐 → 끊기고 "차가 꽂혀 있음"을 표시한다 (`CarA`=Request, `StopBtnA`=거짓, `StartBtnA`=거짓, `MeasA`=211, `pre(OfferA)`=200, `pre(RelayA)`=참, `pre(OverTimeA)`=5000, `SchedOnA`=거짓) | `RelayA`=거짓, `OfferA`=0, `LampA`=Plugged | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S19 | 커넥터 A의 예약이 꺼져 있을 때: 집에 여유가 넉넉할 때(한도 50A, 다른 전기 제품 10A) 차가 21.1A를 4.9초 동안 쓰다가 0.1초만 21.0A로 줄임 → 계속 충전하고 5초를 처음부터 다시 센다 (`CarA`=Request, `StopBtnA`=거짓, `CableA`=200, `HomeLimit`=500, `HomeLoad`=100, `MeasA`=210, `pre(OfferA)`=200, `pre(RelayA)`=참, `pre(OverTimeA)`=4900, `SchedOnA`=거짓) | `RelayA`=참, `OverTimeA`=0 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S20 | 커넥터 A의 예약이 꺼져 있을 때: 시작을 누르고 60초가 되었는데 차가 아직 준비되지 않음 → 요청을 취소하고 "차가 꽂혀 있음"을 표시한다 (`CarA`=NotReady, `StopBtnA`=거짓, `StartBtnA`=거짓, `pre(PendingA)`=참, `pre(WaitTimeA)`=59900, `SchedOnA`=거짓) | `RelayA`=거짓, `LampA`=Plugged, `PendingA`=거짓 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S21 | 커넥터 A의 예약이 꺼져 있을 때: 커넥터 B에 차가 없을 때, 집에 여유가 넉넉할 때(한도 50A, 다른 전기 제품 10A) 정지 버튼으로 멈춘 뒤 시작을 계속 누른 채 정지를 뗌, 차는 충전을 요구하는 중 → 떼는 순간 충전을 시작한다 (`CarA`=Request, `StopBtnA`=거짓, `StartBtnA`=참, `CableA`=200, `HomeLimit`=500, `HomeLoad`=100, `pre(StartHeldA)`=참, `pre(StopHeldA)`=참, `pre(HoldLiveA)`=참, `CarB`=NoCar, `SchedOnA`=거짓) | `RelayA`=참, `OfferA`=200, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S22 | 커넥터 A의 예약이 꺼져 있을 때: 직전에 차례를 기다리던 것이 아닐 때, 정지 버튼으로 멈춘 뒤 시작을 계속 누른 채 정지를 뗌, 차는 준비 안 됨 → 전기는 통하지 않고 "기다리는 중"을 표시하며 60초를 센다 (`CarA`=NotReady, `StopBtnA`=거짓, `StartBtnA`=참, `pre(StartHeldA)`=참, `pre(StopHeldA)`=참, `pre(HoldLiveA)`=참, `pre(JoinLeftA)`=0, `SchedOnA`=거짓) | `RelayA`=거짓, `LampA`=Waiting, `PendingA`=참, `WaitTimeA`=0 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S23 | 완료된 차가 준비 안 됨으로 바뀜 → "완료"를 계속 표시한다 (`CarA`=NotReady, `StopBtnA`=거짓, `StartBtnA`=거짓, `pre(LampA)`=Done) | `RelayA`=거짓, `LampA`=Done | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S24 | 차를 꽂지 않고 시작을 누름 → 표시등은 꺼져 있고 누른 것을 기억하지 않는다 (`CarA`=NoCar, `StopBtnA`=거짓, `StartBtnA`=참, `pre(StartHeldA)`=거짓) | `RelayA`=거짓, `LampA`=Dark, `PendingA`=거짓 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S25 | 커넥터 A의 예약이 꺼져 있을 때: 시작을 누르고 30초 기다리던 중에 시작을 다시 누름 → 계속 "기다리는 중"이고 60초를 처음부터 다시 센다 (`CarA`=NotReady, `StopBtnA`=거짓, `StartBtnA`=참, `pre(StartHeldA)`=거짓, `pre(PendingA)`=참, `pre(WaitTimeA)`=30000, `SchedOnA`=거짓) | `RelayA`=거짓, `LampA`=Waiting, `WaitTimeA`=0 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S48 | 커넥터 A의 예약이 꺼져 있을 때: 직전에 차례를 기다리던 것이 아닐 때, 초과 전류로 끊긴 뒤에도 시작을 계속 누른 채 정지를 눌렀다 뗌, 차는 충전을 요구하는 중이고 집의 여유를 기다리던 것은 아님 → 충전하지 않고 "차가 꽂혀 있음"을 표시한다 (`CarA`=Request, `StopBtnA`=거짓, `StartBtnA`=참, `pre(RelayA)`=거짓, `pre(PausedA)`=거짓, `pre(StartHeldA)`=참, `pre(StopHeldA)`=참, `pre(HoldLiveA)`=거짓, `pre(JoinLeftA)`=0, `SchedOnA`=거짓) | `RelayA`=거짓, `OfferA`=0, `LampA`=Plugged, `HoldLiveA`=거짓 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S70 | 커넥터 A의 예약이 꺼져 있을 때: 초과 전류로 끊긴 뒤 정지를 누르고 있는 동안 시작을 떼었다가 새로 누름 → 정지를 떼는 순간 쓸 수 있는 시작으로 치지 않아, 떼어도 충전하지 않는다 (`CarA`=Request, `StopBtnA`=참, `StartBtnA`=참, `pre(RelayA)`=거짓, `pre(StartHeldA)`=거짓, `pre(StopHeldA)`=참, `pre(NeedPressA)`=참, `pre(HoldLiveA)`=거짓, `SchedOnA`=거짓) | `RelayA`=거짓, `HoldLiveA`=거짓, `LampA`=Plugged | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S71 | 커넥터 A의 예약이 꺼져 있을 때: 직전에 차례를 기다리던 것이 아닐 때, 충전하고 있지 않던 차에서 정지를 누르고 있는 동안 시작을 누름 → 정지를 떼는 순간 쓸 수 있는 시작으로 쳐서, 시작을 누른 채 정지를 떼면 충전한다 (`CarA`=Request, `StopBtnA`=참, `StartBtnA`=참, `pre(RelayA)`=거짓, `pre(StartHeldA)`=거짓, `pre(StopHeldA)`=참, `pre(NeedPressA)`=거짓, `pre(JoinLeftA)`=0, `SchedOnA`=거짓) | `RelayA`=거짓, `HoldLiveA`=참, `LampA`=Plugged | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S80 | 커넥터 A의 예약이 꺼져 있을 때: 커넥터 B에 차가 없을 때, 집 한도 50A, 32A 케이블로 32A 충전 중에 다른 전기 제품이 10A에서 30A로 늘고 차는 아직 32A를 씀(합계 62A) → 끊지 않고 그 순간 20A로 줄이라고 알린다 (`CarA`=Request, `StopBtnA`=거짓, `CableA`=320, `HomeLimit`=500, `HomeLoad`=300, `MeasA`=320, `pre(OfferA)`=320, `pre(RelayA)`=참, `pre(OverTimeA)`=0, `CarB`=NoCar, `SchedOnA`=거짓) | `RelayA`=참, `OfferA`=200, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S81 | 커넥터 A의 예약이 꺼져 있을 때: 커넥터 B에 차가 없을 때, 집 한도 50A, 다른 전기 제품 30A, 차에 20A를 허용했는데 차가 20.1A를 계속 씀(합계 50.1A) → 끊지 않고 계속 충전한다 (`CarA`=Request, `StopBtnA`=거짓, `CableA`=320, `HomeLimit`=500, `HomeLoad`=300, `MeasA`=201, `pre(OfferA)`=200, `pre(RelayA)`=참, `CarB`=NoCar, `SchedOnA`=거짓) | `RelayA`=참, `OfferA`=200, `LampA`=Charging, `OverTimeA`=0 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S82 | 커넥터 A의 예약이 꺼져 있을 때: 커넥터 B에 차가 없을 때, 집 한도 50A, 충전 중에 다른 전기 제품이 44A로 늘어 차에 딱 6A가 남음 → 끊지 않고 6A로 줄여 계속 충전한다 (`CarA`=Request, `StopBtnA`=거짓, `HomeLimit`=500, `HomeLoad`=440, `MeasA`=60, `pre(OfferA)`=320, `pre(RelayA)`=참, `CarB`=NoCar, `SchedOnA`=거짓) | `RelayA`=참, `OfferA`=60, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S83 | 커넥터 A의 예약이 꺼져 있을 때: 집 한도 50A, 충전 중에 다른 전기 제품이 44.1A로 늘어 차에 5.9A가 남음 → 끊고 쉬며 "기다리는 중"을 표시한다 (`CarA`=Request, `StopBtnA`=거짓, `HomeLimit`=500, `HomeLoad`=441, `MeasA`=59, `pre(OfferA)`=60, `pre(RelayA)`=참, `SchedOnA`=거짓) | `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting, `PausedA`=참 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S84 | 커넥터 A의 예약이 꺼져 있을 때: 커넥터 B에 차가 없을 때, 집 한도 50A, 여유가 모자라 쉬던 중에 다른 전기 제품이 44A로 줄어 6A가 남음, 버튼은 누르지 않음 → 바로 잇지 않고 "기다리는 중"을 표시하며 10초를 세기 시작한다 (`CarA`=Request, `StopBtnA`=거짓, `StartBtnA`=거짓, `HomeLimit`=500, `HomeLoad`=440, `pre(RelayA)`=거짓, `pre(PausedA)`=참, `pre(RoomTimeA)`=0, `CarB`=NoCar, `SchedOnA`=거짓) | `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting, `RoomTimeA`=100 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S85 | 커넥터 A의 예약이 꺼져 있을 때: 직전에 차례를 기다리던 것이 아닐 때, 집 한도 50A, 다른 전기 제품 45A라 5A만 남았을 때 충전을 요구하는 차에서 처음으로 시작을 누름 → 충전하지 않고 "기다리는 중"을 표시한다 (`CarA`=Request, `StopBtnA`=거짓, `StartBtnA`=참, `HomeLimit`=500, `HomeLoad`=450, `pre(RelayA)`=거짓, `pre(StartHeldA)`=거짓, `pre(PausedA)`=거짓, `pre(JoinLeftA)`=0, `SchedOnA`=거짓) | `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting, `PausedA`=참 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S86 | 커넥터 A의 예약이 꺼져 있을 때: 커넥터 B에 차가 없을 때, 집 한도 50A, 다른 전기 제품 30A일 때 20A로 충전 중에 집 전류 센서가 이상한 값(-0.1A)을 냄 → 마지막 정상값 30A로 계산해 20A로 계속 충전한다 (`CarA`=Request, `StopBtnA`=거짓, `CableA`=320, `HomeLimit`=500, `HomeLoad`=-1, `MeasA`=200, `pre(OfferA)`=200, `pre(RelayA)`=참, `pre(LastLoad)`=300, `pre(BadTime)`=0, `CarB`=NoCar, `SchedOnA`=거짓) | `RelayA`=참, `OfferA`=200, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S87 | 커넥터 A의 예약이 꺼져 있을 때: 충전하다가 여유가 모자라 쉬던 차가 준비 안 됨으로 바뀜, 버튼은 누르지 않음 → 끝내지 않고 "기다리는 중"을 표시하며 요청을 기억한다 (`CarA`=NotReady, `StopBtnA`=거짓, `pre(RelayA)`=거짓, `pre(PausedA)`=참, `pre(BeenOnA)`=참, `StartBtnA`=거짓, `SchedOnA`=거짓) | `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting, `PausedA`=참 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S88 | 커넥터 A의 예약이 꺼져 있을 때: 여유가 모자라 쉬는 중에 정지를 누름 → 기다림을 끝내고 "차가 꽂혀 있음"을 표시한다 (`CarA`=Request, `StopBtnA`=참, `StartBtnA`=거짓, `pre(RelayA)`=거짓, `pre(PausedA)`=참, `SchedOnA`=거짓) | `RelayA`=거짓, `OfferA`=0, `LampA`=Plugged, `PausedA`=거짓 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S89 | 커넥터 A의 예약이 꺼져 있을 때: 커넥터 B에 차가 없을 때, 집 한도 50A, 쉬던 중 여유 6A가 9.9초째 이어짐, 버튼은 누르지 않음 → 아직 잇지 않는다. 쉬기 전에 전류를 넘겨 쓴 시간은 남아 있지 않다 (`CarA`=Request, `StopBtnA`=거짓, `StartBtnA`=거짓, `HomeLimit`=500, `HomeLoad`=440, `pre(RelayA)`=거짓, `pre(PausedA)`=참, `pre(RoomTimeA)`=9800, `CarB`=NoCar, `SchedOnA`=거짓) | `RelayA`=거짓, `LampA`=Waiting, `RoomTimeA`=9900, `OverTimeA`=0 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S90 | 커넥터 A의 예약이 꺼져 있을 때: 여유가 모자라 쉬던 중 시작을 계속 누른 채 정지를 누름 → 요청을 취소하고 "꽂혀 있음"을 표시하며, 누르고 있던 시작은 정지를 떼어도 쓰지 않는다 (`CarA`=Request, `StopBtnA`=참, `StartBtnA`=참, `pre(RelayA)`=거짓, `pre(PausedA)`=참, `pre(StartHeldA)`=참, `SchedOnA`=거짓) | `RelayA`=거짓, `OfferA`=0, `LampA`=Plugged, `PausedA`=거짓, `HoldLiveA`=거짓 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S201 | 커넥터 A의 예약이 꺼져 있을 때: 커넥터 B에 차가 없을 때, 집 한도 50A, 이번 1시간 안에 처음 쉬는 차에서 여유 6A가 10초 이어짐 → 저절로 6A로 충전을 잇는다 (`CarA`=Request, `StopBtnA`=거짓, `StartBtnA`=거짓, `HomeLimit`=500, `pre(RelayA)`=거짓, `pre(PausedA)`=참, `HomeLoad`=440, `pre(RoomTimeA)`=9900, `pre(LongRestA)`=거짓, `CarB`=NoCar, `SchedOnA`=거짓) | `RelayA`=참, `OfferA`=60, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S202 | 커넥터 A의 예약이 꺼져 있을 때: 1시간 안에 세 번째로 쉬는 차에서 여유 6A가 10초 넘게 이어졌지만 쉬기 시작한 지 4분 → 아직 잇지 않는다 (`CarA`=Request, `StopBtnA`=거짓, `StartBtnA`=거짓, `HomeLimit`=500, `pre(RelayA)`=거짓, `pre(PausedA)`=참, `HomeLoad`=440, `pre(RoomTimeA)`=10000, `pre(LongRestA)`=참, `pre(PauseAgeA)`=240000, `SchedOnA`=거짓) | `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S203 | 커넥터 A의 예약이 꺼져 있을 때: 커넥터 B에 차가 없을 때, 집 한도 50A, 10A로 충전 중에 다른 전기 제품이 줄어 여유가 32A가 됨 → 바로 32A로 올리지 않고 10.1A로 올리고, 0.1초마다 0.1A씩 더 올린다 (`CarA`=Request, `StopBtnA`=거짓, `CableA`=320, `HomeLimit`=500, `HomeLoad`=100, `MeasA`=100, `pre(OfferA)`=100, `pre(RelayA)`=참, `CarB`=NoCar, `SchedOnA`=거짓) | `RelayA`=참, `OfferA`=101, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S204 | 커넥터 A의 예약이 꺼져 있을 때: 충전 중에 집 전류 센서가 이상한 값을 낸 지 60초가 넘음 → 끊고 쉬며 "기다리는 중"을 표시한다 (`CarA`=Request, `StopBtnA`=거짓, `HomeLoad`=-1, `MeasA`=60, `pre(OfferA)`=60, `pre(RelayA)`=참, `pre(BadTime)`=60000, `SchedOnA`=거짓) | `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting, `PausedA`=참 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S205 | 커넥터 A의 예약이 꺼져 있을 때: 여유가 없어 아직 한 번도 충전하지 못하고 기다리던 차가 준비 안 됨으로 바뀜, 버튼은 누르지 않음 → 끝내지 않고 "기다리는 중"을 표시하며 요청을 기억한다 (`CarA`=NotReady, `StopBtnA`=거짓, `StartBtnA`=거짓, `pre(RelayA)`=거짓, `pre(PausedA)`=참, `pre(BeenOnA)`=거짓, `pre(LampA)`=Waiting, `SchedOnA`=거짓) | `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting, `PausedA`=참 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S206 | 커넥터 A의 예약이 꺼져 있을 때: 집 한도 50A, 충전하다가 쉬는 중에 여유가 막 6A가 된 때 시작을 새로 누름 → 요청을 취소하고 "꽂혀 있음"을 표시한다 (`CarA`=Request, `StopBtnA`=거짓, `StartBtnA`=참, `HomeLimit`=500, `pre(RelayA)`=거짓, `pre(PausedA)`=참, `HomeLoad`=440, `pre(RoomTimeA)`=0, `pre(StartHeldA)`=거짓, `pre(BeenOnA)`=참, `SchedOnA`=거짓) | `RelayA`=거짓, `OfferA`=0, `LampA`=Plugged, `PausedA`=거짓, `HoldLiveA`=거짓 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S207 | 커넥터 A의 예약이 꺼져 있을 때: 커넥터 B에 차가 없을 때, 집 한도 50A, 아직 한 번도 충전하지 못하고 기다리는 중에 여유가 막 6A가 된 때 시작을 다시 누름 → 취소하지 않고 "기다리는 중"을 표시하며 10초를 센다 (`CarA`=Request, `StopBtnA`=거짓, `StartBtnA`=참, `HomeLimit`=500, `pre(RelayA)`=거짓, `pre(PausedA)`=참, `HomeLoad`=440, `pre(RoomTimeA)`=0, `pre(StartHeldA)`=거짓, `pre(BeenOnA)`=거짓, `CarB`=NoCar, `SchedOnA`=거짓) | `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting, `PausedA`=참, `RoomTimeA`=100 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S208 | 커넥터 A의 예약이 꺼져 있을 때: 직전에 차례를 기다리던 것이 아닐 때, 커넥터 B에 차가 없을 때, 집 한도 50A, 충전하다가 쉬는 중에 시작을 눌러 취소한 뒤 떼었다가 다시 누름, 여유는 6A → 기다리지 않고 바로 6A로 충전한다 (`CarA`=Request, `StopBtnA`=거짓, `StartBtnA`=참, `HomeLimit`=500, `HomeLoad`=440, `pre(RelayA)`=거짓, `pre(PausedA)`=거짓, `pre(StartHeldA)`=거짓, `CarB`=NoCar, `pre(JoinLeftA)`=0, `SchedOnA`=거짓) | `RelayA`=참, `OfferA`=60, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S301 | 커넥터 A의 예약이 꺼져 있을 때, 커넥터 B의 예약이 꺼져 있을 때: 집 한도 50A, A와 B가 6A씩 충전 중에 다른 전기 제품이 38.1A로 늘어 11.9A가 남음 → 둘 다 5.9A로 계속 충전한다 (`StopBtnA`=거짓, `StopBtnB`=거짓, `CarA`=Request, `CarB`=Request, `HomeLimit`=500, `HomeLoad`=381, `MeasA`=60, `MeasB`=60, `pre(RelayA)`=참, `pre(RelayB)`=참, `pre(OfferA)`=60, `pre(OfferB)`=60, `SchedOnA`=거짓, `SchedOnB`=거짓) | `RelayA`=참, `RelayB`=참, `OfferA`=59, `OfferB`=59, `LampA`=Charging, `LampB`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S302 | 커넥터 A의 예약이 꺼져 있을 때, 커넥터 B의 예약이 꺼져 있을 때, 커넥터 A의 차가 다 찼던 적이 없을 때, 커넥터 B의 차가 다 찼던 적이 없을 때: 집 한도 50A, 남는 전류 10A로 A만 10A로 충전 중에 B에서 시작을 누름 → 그 순간 A를 5A로 낮추고, B는 1초 뒤에 붙이려고 "기다리는 중"을 표시한다 (`StopBtnA`=거짓, `StopBtnB`=거짓, `CarA`=Request, `CarB`=Request, `HomeLimit`=500, `HomeLoad`=400, `MeasA`=100, `StartBtnB`=참, `pre(RelayA)`=참, `pre(OfferA)`=100, `pre(RelayB)`=거짓, `pre(PausedB)`=거짓, `pre(StartHeldB)`=거짓, `pre(JoinLeftB)`=0, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(BeenFullB)`=거짓, `pre(RefillLeftB)`=0) | `RelayA`=참, `RelayB`=거짓, `OfferA`=50, `OfferB`=0, `LampA`=Charging, `LampB`=Waiting, `JoinLeftB`=1000 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S303 | 커넥터 A의 예약이 꺼져 있을 때, 커넥터 B의 예약이 꺼져 있을 때, 커넥터 A의 차가 다 찼던 적이 없을 때, 커넥터 B의 차가 다 찼던 적이 없을 때: 집 한도 50A, 다른 전기 제품 10A, A가 32A로 충전 중에 32A 케이블을 꽂은 B에서 시작을 누름 → 그 순간 A를 20A로 낮추고, B는 1초 뒤에 붙이려고 "기다리는 중"을 표시한다 (`StopBtnA`=거짓, `StopBtnB`=거짓, `CarA`=Request, `CarB`=Request, `HomeLimit`=500, `HomeLoad`=100, `CableA`=320, `CableB`=320, `MeasA`=320, `StartBtnB`=참, `pre(RelayA)`=참, `pre(OfferA)`=320, `pre(OverTimeA)`=0, `pre(RelayB)`=거짓, `pre(PausedB)`=거짓, `pre(StartHeldB)`=거짓, `pre(JoinLeftB)`=0, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(BeenFullB)`=거짓, `pre(RefillLeftB)`=0) | `RelayA`=참, `RelayB`=거짓, `OfferA`=200, `OfferB`=0, `LampA`=Charging, `LampB`=Waiting, `JoinLeftB`=1000 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S305 | 커넥터 A의 예약이 꺼져 있을 때, 커넥터 B의 예약이 꺼져 있을 때: 집 한도 50A, 다른 전기 제품 10A, 두 대가 함께 쉬던 중 여유가 막 10초 이어졌고, A만 1시간 안에 세 번째 쉬는 것이라 5분 중 4분이 지남, 버튼은 누르지 않음 → B는 바로 32A로 충전하고 A만 "기다리는 중"이다 (`StopBtnA`=거짓, `StopBtnB`=거짓, `CarA`=Request, `CarB`=Request, `HomeLimit`=500, `HomeLoad`=100, `StartBtnA`=거짓, `StartBtnB`=거짓, `pre(RelayA)`=거짓, `pre(RelayB)`=거짓, `pre(PausedA)`=참, `pre(PausedB)`=참, `pre(RoomTimeA)`=9900, `pre(RoomTimeB)`=9900, `pre(LongRestA)`=참, `pre(PauseAgeA)`=240000, `pre(LongRestB)`=거짓, `CableB`=320, `SchedOnA`=거짓, `SchedOnB`=거짓) | `RelayA`=거짓, `RelayB`=참, `OfferA`=0, `OfferB`=320, `LampA`=Waiting, `LampB`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S306 | 커넥터 A의 예약이 꺼져 있을 때, 커넥터 B의 예약이 꺼져 있을 때: 집 한도 50A, 다른 전기 제품 10A, A가 5분 쉬기 중 1분이 지났을 때 B에서 처음 시작을 누름 → B는 바로 32A로 충전하고 A만 "기다리는 중"이다 (`StopBtnA`=거짓, `StopBtnB`=거짓, `CarA`=Request, `CarB`=Request, `HomeLimit`=500, `HomeLoad`=100, `StartBtnA`=거짓, `StartBtnB`=참, `pre(RelayA)`=거짓, `pre(RelayB)`=거짓, `pre(PausedA)`=참, `pre(PausedB)`=거짓, `pre(StartHeldB)`=거짓, `pre(LongRestA)`=참, `pre(PauseAgeA)`=60000, `pre(JoinLeftB)`=0, `CableB`=320, `SchedOnA`=거짓, `SchedOnB`=거짓) | `RelayA`=거짓, `RelayB`=참, `OfferA`=0, `OfferB`=320, `LampA`=Waiting, `LampB`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S307 | 커넥터 A의 예약이 꺼져 있을 때, 커넥터 B의 예약이 꺼져 있을 때: 집 한도 50A, 다른 전기 제품 10A, 32A 케이블 두 개로 20A씩 충전 중에 거의 다 찬 A가 3A만 씀 → 남는 전류를 B에 더 주지 않고 둘 다 20A 그대로이다 (`StopBtnA`=거짓, `StopBtnB`=거짓, `CarA`=Request, `CarB`=Request, `HomeLimit`=500, `HomeLoad`=100, `CableA`=320, `CableB`=320, `MeasA`=30, `MeasB`=200, `pre(RelayA)`=참, `pre(RelayB)`=참, `pre(OfferA)`=200, `pre(OfferB)`=200, `SchedOnA`=거짓, `SchedOnB`=거짓) | `RelayA`=참, `RelayB`=참, `OfferA`=200, `OfferB`=200, `LampA`=Charging, `LampB`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S308 | 커넥터 A의 예약이 꺼져 있을 때, 커넥터 B의 예약이 꺼져 있을 때: 집 한도 50A, 다른 전기 제품 10A, 20A씩 충전 중에 두 차가 21A씩 씀(합계 52A) → 끊지 않고 둘 다 계속 충전한다 (`StopBtnA`=거짓, `StopBtnB`=거짓, `CarA`=Request, `CarB`=Request, `HomeLimit`=500, `HomeLoad`=100, `CableA`=320, `CableB`=320, `MeasA`=210, `MeasB`=210, `pre(RelayA)`=참, `pre(RelayB)`=참, `pre(OfferA)`=200, `pre(OfferB)`=200, `SchedOnA`=거짓, `SchedOnB`=거짓) | `RelayA`=참, `RelayB`=참, `OfferA`=200, `OfferB`=200, `LampA`=Charging, `LampB`=Charging, `OverTimeA`=0, `OverTimeB`=0 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S309 | 커넥터 A의 예약이 꺼져 있을 때, 커넥터 B의 예약이 꺼져 있을 때: 집 한도 50A, 남는 전류 10A로 두 대가 5A씩 충전 중 → 쉬지 않고 둘 다 5A로 계속 충전한다 (`StopBtnA`=거짓, `StopBtnB`=거짓, `CarA`=Request, `CarB`=Request, `HomeLimit`=500, `HomeLoad`=400, `MeasA`=50, `MeasB`=50, `pre(RelayA)`=참, `pre(RelayB)`=참, `pre(OfferA)`=50, `pre(OfferB)`=50, `SchedOnA`=거짓, `SchedOnB`=거짓) | `RelayA`=참, `RelayB`=참, `OfferA`=50, `OfferB`=50, `LampA`=Charging, `LampB`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S310 | 커넥터 A의 예약이 꺼져 있을 때, 커넥터 B의 예약이 꺼져 있을 때, 커넥터 A의 차가 다 찼던 적이 없을 때, 커넥터 B의 차가 다 찼던 적이 없을 때: 남는 전류 10A로 A만 충전 중에, 쉬다가 준비 안 됨이 되었던 B의 차가 버튼 없이 다시 충전을 요구하고 6A 이상이 10초 이어진 상태임 → A를 멈추지 않고 5A로 낮추고, B는 1초 뒤에 붙이려고 "기다리는 중"을 표시한다 (`StopBtnA`=거짓, `StopBtnB`=거짓, `CarA`=Request, `CarB`=Request, `HomeLimit`=500, `HomeLoad`=400, `MeasA`=100, `StartBtnB`=거짓, `pre(RelayA)`=참, `pre(OfferA)`=100, `pre(RelayB)`=거짓, `pre(PausedB)`=참, `pre(RoomTimeB)`=10000, `pre(LongRestB)`=거짓, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(BeenFullB)`=거짓, `pre(RefillLeftB)`=0) | `RelayA`=참, `RelayB`=거짓, `OfferA`=50, `OfferB`=0, `LampA`=Charging, `LampB`=Waiting, `JoinLeftB`=1000 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S315 | 커넥터 A의 예약이 꺼져 있을 때, 커넥터 B의 예약이 꺼져 있을 때, 커넥터 A의 차가 다 찼던 적이 없을 때, 커넥터 B의 차가 다 찼던 적이 없을 때: 집 한도 50A, 다른 전기 제품 10A, 함께 쉬던 두 대의 여유 40A가 막 10초 이어짐 → A만 먼저 32A로 붙이고, B는 10초를 더 "기다리는 중"이다 (`StopBtnA`=거짓, `StopBtnB`=거짓, `CarA`=Request, `CarB`=Request, `HomeLimit`=500, `StartBtnA`=거짓, `StartBtnB`=거짓, `HomeLoad`=100, `CableA`=320, `CableB`=320, `pre(RelayA)`=거짓, `pre(RelayB)`=거짓, `pre(PausedA)`=참, `pre(PausedB)`=참, `pre(RoomTimeA)`=9900, `pre(RoomTimeB)`=9900, `pre(LongRestA)`=거짓, `pre(LongRestB)`=거짓, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(BeenFullB)`=거짓, `pre(RefillLeftB)`=0) | `RelayA`=참, `RelayB`=거짓, `OfferA`=320, `OfferB`=0, `LampA`=Charging, `LampB`=Waiting, `JoinLeftB`=10000 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S316 | 커넥터 A의 예약이 꺼져 있을 때, 커넥터 B의 예약이 꺼져 있을 때: 위에서 A를 붙인 지 9초가 됨 → B를 붙이기 1초 전이므로 A를 32A에서 20A로 낮춘다 (`StopBtnA`=거짓, `StopBtnB`=거짓, `CarA`=Request, `CarB`=Request, `HomeLimit`=500, `StartBtnA`=거짓, `StartBtnB`=거짓, `HomeLoad`=100, `CableA`=320, `CableB`=320, `MeasA`=320, `pre(RelayA)`=참, `pre(OfferA)`=320, `pre(OverTimeA)`=0, `pre(RelayB)`=거짓, `pre(PausedB)`=거짓, `pre(JoinLeftB)`=1100, `SchedOnA`=거짓, `SchedOnB`=거짓) | `RelayA`=참, `RelayB`=거짓, `OfferA`=200, `OfferB`=0, `LampA`=Charging, `LampB`=Waiting, `JoinLeftB`=1000 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S317 | 커넥터 A의 예약이 꺼져 있을 때, 커넥터 B의 예약이 꺼져 있을 때, 커넥터 A의 차가 다 찼던 적이 없을 때, 커넥터 B의 차가 다 찼던 적이 없을 때: 집 한도 50A, 다른 전기 제품 40A, 함께 쉬던 두 대의 여유 10A가 막 10초 이어짐 → 10초 간격을 두지 않고 둘 다 바로 5A로 충전한다 (`StopBtnA`=거짓, `StopBtnB`=거짓, `CarA`=Request, `CarB`=Request, `HomeLimit`=500, `StartBtnA`=거짓, `StartBtnB`=거짓, `HomeLoad`=400, `pre(RelayA)`=거짓, `pre(RelayB)`=거짓, `pre(PausedA)`=참, `pre(PausedB)`=참, `pre(RoomTimeA)`=9900, `pre(RoomTimeB)`=9900, `pre(LongRestA)`=거짓, `pre(LongRestB)`=거짓, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(BeenFullB)`=거짓, `pre(RefillLeftB)`=0) | `RelayA`=참, `RelayB`=참, `OfferA`=50, `OfferB`=50, `LampA`=Charging, `LampB`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S318 | 커넥터 A의 예약이 꺼져 있을 때, 커넥터 B의 예약이 꺼져 있을 때: 남는 전류 10A로 5A씩 충전 중에 B의 정지를 누름 → B는 끊기고, A는 5A에서 1초에 1A씩 10A까지 오른다 (`StopBtnA`=거짓, `StopBtnB`=참, `CarA`=Request, `CarB`=Request, `HomeLimit`=500, `HomeLoad`=400, `StartBtnB`=거짓, `CableA`=320, `MeasA`=50, `pre(RelayA)`=참, `pre(RelayB)`=참, `pre(OfferA)`=50, `pre(OfferB)`=50, `SchedOnA`=거짓, `SchedOnB`=거짓) | `RelayA`=참, `OfferA`=51, `LampA`=Charging, `RelayB`=거짓, `OfferB`=0, `LampB`=Plugged | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S319 | 커넥터 A의 예약이 꺼져 있을 때, 커넥터 B의 예약이 꺼져 있을 때: 남는 전류 10A로 5A씩 충전 중에 집 사용이 줄어 40A가 남음, 두 케이블은 32A → 둘 다 5A에서 1초에 1A씩 20A까지 함께 오른다 (`StopBtnA`=거짓, `StopBtnB`=거짓, `CarA`=Request, `CarB`=Request, `HomeLimit`=500, `HomeLoad`=100, `CableA`=320, `CableB`=320, `MeasA`=50, `MeasB`=50, `pre(RelayA)`=참, `pre(RelayB)`=참, `pre(OfferA)`=50, `pre(OfferB)`=50, `SchedOnA`=거짓, `SchedOnB`=거짓) | `RelayA`=참, `RelayB`=참, `OfferA`=51, `OfferB`=51, `LampA`=Charging, `LampB`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S320 | 커넥터 A의 예약이 꺼져 있을 때, 커넥터 B의 예약이 꺼져 있을 때: A를 32A에서 20A로 낮춘 지 1초가 되었는데 A의 차가 아직 32A를 씀, 집 한도 50A, 다른 전기 제품 10A → B를 미루지 않고 20A로 붙인다. A의 차가 줄일 때까지 몇 초는 한도를 넘을 수 있다 (`StopBtnA`=거짓, `StopBtnB`=거짓, `CarA`=Request, `CarB`=Request, `HomeLimit`=500, `HomeLoad`=100, `CableA`=320, `CableB`=320, `MeasA`=320, `pre(RelayA)`=참, `pre(OfferA)`=200, `pre(OverTimeA)`=900, `pre(RelayB)`=거짓, `pre(PausedB)`=거짓, `pre(JoinLeftB)`=100, `pre(BeenOnB)`=거짓, `pre(LowerAgeA)`=900, `SchedOnA`=거짓, `SchedOnB`=거짓) | `RelayA`=참, `RelayB`=참, `OfferA`=200, `OfferB`=200, `LampA`=Charging, `LampB`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S321 | 커넥터 A의 예약이 꺼져 있을 때: 남는 전류 10A로 5A씩 충전 중에 A의 차가 너무 적은 전류를 견디지 못하고 준비 안 됨으로 바뀜 → A의 충전을 끝내고 "꽂혀 있음"을 표시한다. 여유가 늘어도 시작을 새로 눌러야 한다 (`CarA`=NotReady, `StopBtnA`=거짓, `StartBtnA`=거짓, `HomeLimit`=500, `HomeLoad`=400, `pre(RelayA)`=참, `pre(RelayB)`=참, `pre(OfferA)`=50, `pre(OfferB)`=50, `SchedOnA`=거짓) | `RelayA`=거짓, `OfferA`=0, `LampA`=Plugged, `PausedA`=거짓, `PendingA`=거짓 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S322 | 커넥터 A의 예약이 꺼져 있을 때, 커넥터 B의 예약이 꺼져 있을 때: 함께 쉬던 두 대가 이어 갈 때 B가 10초 차례를 기다리는 중에 B의 시작을 다시 누름 → B의 요청이 취소되어 "꽂혀 있음"이 된다 (`CarB`=Request, `StopBtnB`=거짓, `StartBtnB`=참, `pre(RelayB)`=거짓, `pre(PausedB)`=거짓, `pre(JoinLeftB)`=5000, `pre(BeenOnB)`=참, `pre(StartHeldB)`=거짓, `SchedOnA`=거짓, `SchedOnB`=거짓) | `RelayB`=거짓, `OfferB`=0, `LampB`=Plugged, `JoinLeftB`=0 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S324 | 커넥터 A의 예약이 꺼져 있을 때, 커넥터 B의 예약이 꺼져 있을 때: 남는 전류 10A로 5A씩 충전 중인데 두 차가 실제로는 전기를 쓰지 않음 → 둘 다 "충전 중"을 표시하고 5A씩 그대로 허용한다 (`StopBtnA`=거짓, `StopBtnB`=거짓, `CarA`=Request, `CarB`=Request, `HomeLimit`=500, `HomeLoad`=400, `MeasA`=0, `MeasB`=0, `pre(RelayA)`=참, `pre(RelayB)`=참, `pre(OfferA)`=50, `pre(OfferB)`=50, `SchedOnA`=거짓, `SchedOnB`=거짓) | `RelayA`=참, `RelayB`=참, `OfferA`=50, `OfferB`=50, `LampA`=Charging, `LampB`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S323 | 커넥터 A의 예약이 꺼져 있을 때, 커넥터 B의 예약이 꺼져 있을 때: 집 한도 50A, 남는 전류 8A로 4A씩 허용한 두 차가 전류를 낮춘 지 5초가 넘었는데 6A씩 쓰기 시작함(합계 54A) → 5초를 기다리지 않고 둘 다 바로 끊고 "꽂혀 있음"을 표시한다 (`StopBtnA`=거짓, `StopBtnB`=거짓, `CarA`=Request, `CarB`=Request, `HomeLimit`=500, `StartBtnA`=거짓, `StartBtnB`=거짓, `HomeLoad`=420, `MeasA`=60, `MeasB`=60, `pre(RelayA)`=참, `pre(RelayB)`=참, `pre(OfferA)`=40, `pre(OfferB)`=40, `pre(OverTimeA)`=0, `pre(OverTimeB)`=0, `pre(LowerAgeA)`=5100, `pre(LowerAgeB)`=5100, `SchedOnA`=거짓, `SchedOnB`=거짓) | `RelayA`=거짓, `RelayB`=거짓, `OfferA`=0, `OfferB`=0, `LampA`=Plugged, `LampB`=Plugged | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S325 | 커넥터 A의 예약이 꺼져 있을 때, 커넥터 B의 예약이 꺼져 있을 때, 커넥터 A의 차가 다 찼던 적이 없을 때, 커넥터 B의 차가 다 찼던 적이 없을 때: 집 한도 50A, 다른 전기 제품 10A, 집 사용이 잠깐 늘어 A를 15A로 낮춘 지 1초가 안 됐을 때 B에서 시작을 누름 → A의 전류가 몫보다 작아도 B를 바로 붙이지 않고 1초 뒤에 붙인다 (`StopBtnA`=거짓, `StopBtnB`=거짓, `CarA`=Request, `CarB`=Request, `HomeLimit`=500, `HomeLoad`=100, `CableA`=320, `CableB`=320, `MeasA`=320, `StartBtnB`=참, `pre(RelayA)`=참, `pre(OfferA)`=150, `pre(OverTimeA)`=800, `pre(LowerAgeA)`=800, `pre(RelayB)`=거짓, `pre(PausedB)`=거짓, `pre(JoinLeftB)`=0, `pre(StartHeldB)`=거짓, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(BeenFullB)`=거짓, `pre(RefillLeftB)`=0) | `RelayA`=참, `RelayB`=거짓, `OfferA`=151, `OfferB`=0, `LampA`=Charging, `LampB`=Waiting, `JoinLeftB`=1000 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S311 | 커넥터 A의 예약이 꺼져 있을 때: 20A로 충전 중에 집 한도가 5A로 들어옴, 다른 전기 제품은 0A, B에는 차가 없음 → 한도를 20A로 보고 20A로 계속 충전한다 (`StopBtnA`=거짓, `CarA`=Request, `CarB`=NoCar, `CableA`=320, `HomeLoad`=0, `HomeLimit`=50, `MeasA`=200, `pre(RelayA)`=참, `pre(OfferA)`=200, `SchedOnA`=거짓) | `RelayA`=참, `OfferA`=200, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S312 | 커넥터 A의 예약이 꺼져 있을 때: 20A로 충전 중에 집 한도가 0으로 들어옴, 다른 전기 제품은 0A, B에는 차가 없음 → 한도를 20A로 보고 20A로 계속 충전한다 (`StopBtnA`=거짓, `CarA`=Request, `CarB`=NoCar, `CableA`=320, `HomeLoad`=0, `HomeLimit`=0, `MeasA`=200, `pre(RelayA)`=참, `pre(OfferA)`=200, `SchedOnA`=거짓) | `RelayA`=참, `OfferA`=200, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S313 | 커넥터 A의 예약이 꺼져 있을 때: 10A로 충전 중이고 집 한도가 딱 10.0A임, 다른 전기 제품은 0A, B에는 차가 없음 → 10A를 유지한다 (`StopBtnA`=거짓, `CarA`=Request, `CarB`=NoCar, `CableA`=320, `HomeLoad`=0, `HomeLimit`=100, `MeasA`=100, `pre(RelayA)`=참, `pre(OfferA)`=100, `SchedOnA`=거짓) | `RelayA`=참, `OfferA`=100, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S314 | 커넥터 A의 예약이 꺼져 있을 때: 10A로 충전 중에 집 한도가 9.9A로 들어옴, 다른 전기 제품은 0A, B에는 차가 없음 → 한도를 20A로 보고 0.1초마다 0.1A씩 20A까지 올린다 (`StopBtnA`=거짓, `CarA`=Request, `CarB`=NoCar, `CableA`=320, `HomeLoad`=0, `HomeLimit`=99, `MeasA`=100, `pre(RelayA)`=참, `pre(OfferA)`=100, `SchedOnA`=거짓) | `RelayA`=참, `OfferA`=101, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S304 | 커넥터 A의 예약이 꺼져 있을 때, 커넥터 B의 예약이 꺼져 있을 때, 커넥터 A의 차가 다 찼던 적이 없을 때, 커넥터 B의 차가 다 찼던 적이 없을 때: 집 한도 50A, 다른 전기 제품 10A, A는 16A 케이블, B는 32A 케이블, A가 16A로 충전 중이고 5초 안에 전류를 낮춘 적이 없을 때 B에서 시작을 누름 → 40A가 남아도 둘 다 16A이다 (`StopBtnA`=거짓, `StopBtnB`=거짓, `CarA`=Request, `CarB`=Request, `HomeLimit`=500, `HomeLoad`=100, `CableA`=160, `CableB`=320, `MeasA`=160, `StartBtnB`=참, `pre(RelayA)`=참, `pre(OfferA)`=160, `pre(RelayB)`=거짓, `pre(PausedB)`=거짓, `pre(StartHeldB)`=거짓, `pre(JoinLeftB)`=0, `pre(LowerAgeA)`=5100, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(BeenFullB)`=거짓, `pre(RefillLeftB)`=0) | `RelayA`=참, `RelayB`=참, `OfferA`=160, `OfferB`=160, `LampA`=Charging, `LampB`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S326 | 커넥터 A의 예약이 꺼져 있을 때: B에 차가 없음, 집 한도 50A, 다른 전기 제품 30A, 20A를 받은 지 5초가 넘은 A의 차가 21.1A를 쓰기 시작함(합계 51.1A) → 한 대뿐이므로 바로 끊지 않고 5초를 세기 시작한다 (`CarA`=Request, `CarB`=NoCar, `StopBtnA`=거짓, `StartBtnA`=거짓, `HomeLimit`=500, `HomeLoad`=300, `CableA`=320, `MeasA`=211, `pre(RelayA)`=참, `pre(OfferA)`=200, `pre(LowerAgeA)`=5100, `pre(OverTimeA)`=0, `pre(RelayB)`=거짓, `SchedOnA`=거짓) | `RelayA`=참, `OfferA`=200, `LampA`=Charging, `OverTimeA`=100 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S327 | 커넥터 A의 예약이 꺼져 있을 때: B에 차가 없음, 집 한도 50A, 다른 전기 제품 30A, 20A로 낮춘 지 3초 된 A의 차가 아직 25A를 씀(합계 55A) → 막 낮춘 것이라 아직 끊지 않는다 (`CarA`=Request, `CarB`=NoCar, `StopBtnA`=거짓, `StartBtnA`=거짓, `HomeLimit`=500, `HomeLoad`=300, `CableA`=320, `MeasA`=250, `pre(RelayA)`=참, `pre(OfferA)`=200, `pre(LowerAgeA)`=2900, `pre(OverTimeA)`=2800, `pre(RelayB)`=거짓, `SchedOnA`=거짓) | `RelayA`=참, `OfferA`=200, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S328 | 커넥터 A의 예약이 꺼져 있을 때, 커넥터 B의 예약이 꺼져 있을 때: 집 한도 50A, 다른 전기 제품 10A, 20A씩 받은 지 5초가 넘은 두 대 가운데 A만 22A를 씀(합계 52A) → A만 바로 끊고 B는 계속 충전한다 (`StopBtnA`=거짓, `StopBtnB`=거짓, `CarA`=Request, `CarB`=Request, `HomeLimit`=500, `StartBtnA`=거짓, `StartBtnB`=거짓, `HomeLoad`=100, `CableA`=320, `CableB`=320, `MeasA`=220, `MeasB`=200, `pre(RelayA)`=참, `pre(RelayB)`=참, `pre(OfferA)`=200, `pre(OfferB)`=200, `pre(OverTimeA)`=0, `pre(OverTimeB)`=0, `pre(LowerAgeA)`=5100, `pre(LowerAgeB)`=5100, `SchedOnA`=거짓, `SchedOnB`=거짓) | `RelayA`=거짓, `OfferA`=0, `LampA`=Plugged, `RelayB`=참, `OfferB`=201, `LampB`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S329 | 커넥터 A의 예약이 꺼져 있을 때, 커넥터 B의 예약이 꺼져 있을 때: 집 한도 50A, 남는 전류 8A로 A와 나누어 B를 4A로 막 붙였는데 B의 차가 바로 6A를 씀(합계 52A, A는 4A를 씀) → 5초를 주지 않고 B만 바로 끊고 "꽂혀 있음"을 표시한다. A는 계속 충전한다 (`StopBtnA`=거짓, `StopBtnB`=거짓, `CarA`=Request, `CarB`=Request, `HomeLimit`=500, `StartBtnA`=거짓, `StartBtnB`=거짓, `HomeLoad`=420, `CableA`=320, `MeasA`=40, `MeasB`=60, `pre(RelayA)`=참, `pre(RelayB)`=참, `pre(OfferA)`=40, `pre(OfferB)`=40, `pre(OverTimeA)`=0, `pre(OverTimeB)`=0, `pre(LowerAgeB)`=5100, `SchedOnA`=거짓, `SchedOnB`=거짓) | `RelayB`=거짓, `OfferB`=0, `LampB`=Plugged, `RelayA`=참, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S330 | 커넥터 A의 예약이 꺼져 있을 때: B에 차가 없음, 집 한도 50A, 집 사용이 30A에서 30.1A로 늘어 A를 20A에서 19.9A로 낮춘 지 1초 뒤, A의 차가 갑자기 32A를 씀(합계 62.1A) → 막 낮춘 것으로 보아 바로 끊지 않고 5초를 세기 시작한다 (`CarA`=Request, `CarB`=NoCar, `StopBtnA`=거짓, `StartBtnA`=거짓, `HomeLimit`=500, `HomeLoad`=301, `CableA`=320, `MeasA`=320, `pre(RelayA)`=참, `pre(OfferA)`=199, `pre(LowerAgeA)`=900, `pre(OverTimeA)`=0, `pre(RelayB)`=거짓, `SchedOnA`=거짓) | `RelayA`=참, `OfferA`=199, `LampA`=Charging, `OverTimeA`=100 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S331 | 커넥터 A의 예약이 꺼져 있을 때: B에 차가 없음, 집 한도 50A, 다른 전기 제품 30A, 20A를 받은 A의 차가 21.1A를 쓴 것이 5.1초 이어짐(합계 51.1A) → 끊고 "꽂혀 있음"을 표시한다 (`CarA`=Request, `CarB`=NoCar, `StopBtnA`=거짓, `StartBtnA`=거짓, `HomeLimit`=500, `HomeLoad`=300, `CableA`=320, `MeasA`=211, `pre(RelayA)`=참, `pre(RelayB)`=거짓, `pre(OfferA)`=200, `pre(LowerAgeA)`=5100, `pre(OverTimeA)`=5000, `SchedOnA`=거짓) | `RelayA`=거짓, `OfferA`=0, `LampA`=Plugged | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S595 | 예약 23시~7시, 옆 커넥터는 빔, 집에 40A가 남고 32A 케이블. 차를 꽂아 두고 버튼은 안 누른 채 23시가 됨 → 바로 32A로 충전 시작 (`SchedOnA`=참, `SchedStartA`=1380, `SchedEndA`=420, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CarB`=NoCar, `HomeLimit`=500, `HomeLoad`=100, `CableA`=320, `MeasA`=0, `pre(StopHeldA)`=거짓, `pre(SkipA)`=거짓, `pre(RelayA)`=거짓, `pre(PausedA)`=거짓, `pre(JoinLeftA)`=0, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(PendingA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(StartHeldA)`=거짓, `Clock`=1380) | `RelayA`=참, `OfferA`=320, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S596 | 예약 23시~7시, 옆 커넥터는 빔, 집에 40A가 남고 32A 케이블. 충전하던 중 7시가 됨 → 차가 덜 찼어도 바로 끊고 "기다리는 중"을 표시(다음 밤을 기다림) (`SchedOnA`=참, `SchedStartA`=1380, `SchedEndA`=420, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CarB`=NoCar, `HomeLimit`=500, `HomeLoad`=100, `CableA`=320, `MeasA`=0, `pre(StopHeldA)`=거짓, `pre(SkipA)`=거짓, `pre(RelayA)`=참, `pre(PausedA)`=거짓, `pre(JoinLeftA)`=0, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(PendingA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(StartHeldA)`=거짓, `pre(OfferA)`=320, `pre(BeenOnA)`=참, `Clock`=420) | `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S597 | 예약 23시~7시, 옆 커넥터는 빔, 집에 40A가 남고 32A 케이블. 오후 2시에 시작 버튼을 누름 → 충전하지 않고 "기다리는 중" 그대로 (`SchedOnA`=참, `SchedStartA`=1380, `SchedEndA`=420, `CarA`=Request, `StartBtnA`=참, `StopBtnA`=거짓, `CarB`=NoCar, `HomeLimit`=500, `HomeLoad`=100, `CableA`=320, `MeasA`=0, `pre(StopHeldA)`=거짓, `pre(SkipA)`=거짓, `pre(RelayA)`=거짓, `pre(PausedA)`=거짓, `pre(JoinLeftA)`=0, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(PendingA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(StartHeldA)`=거짓, `Clock`=840) | `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S598 | 예약 23시~7시, 옆 커넥터는 빔, 집에 5.9A가 남고 32A 케이블. 23시 10분, 전류가 모자라 아직 한 번도 충전하지 못함 → 10분이 지났어도 충전하지 않고 "기다리는 중" (`SchedOnA`=참, `SchedStartA`=1380, `SchedEndA`=420, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CarB`=NoCar, `HomeLimit`=500, `HomeLoad`=441, `CableA`=320, `MeasA`=0, `pre(StopHeldA)`=거짓, `pre(SkipA)`=거짓, `pre(RelayA)`=거짓, `pre(PausedA)`=참, `pre(JoinLeftA)`=0, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(PendingA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(StartHeldA)`=거짓, `pre(BeenOnA)`=거짓, `Clock`=1390) | `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S599 | 예약 23시~7시, 옆 커넥터는 빔, 집에 40A가 남고 32A 케이블. 새벽 1시에 정지로 멈춘 차, 새벽 2시 → 저절로 시작하지 않고 "꽂혀 있음" (`SchedOnA`=참, `SchedStartA`=1380, `SchedEndA`=420, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CarB`=NoCar, `HomeLimit`=500, `HomeLoad`=100, `CableA`=320, `MeasA`=0, `pre(StopHeldA)`=거짓, `pre(SkipA)`=참, `pre(RelayA)`=거짓, `pre(PausedA)`=거짓, `pre(JoinLeftA)`=0, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(PendingA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(StartHeldA)`=거짓, `Clock`=120) | `RelayA`=거짓, `OfferA`=0, `LampA`=Plugged | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S600 | 예약 23시~7시, 옆 커넥터는 빔, 집에 40A가 남고 32A 케이블. 새벽 1시에 정지로 멈춘 차, 새벽 2시에 시작을 새로 누름 → 충전 시작 (`SchedOnA`=참, `SchedStartA`=1380, `SchedEndA`=420, `CarA`=Request, `StartBtnA`=참, `StopBtnA`=거짓, `CarB`=NoCar, `HomeLimit`=500, `HomeLoad`=100, `CableA`=320, `MeasA`=0, `pre(StopHeldA)`=거짓, `pre(SkipA)`=참, `pre(RelayA)`=거짓, `pre(PausedA)`=거짓, `pre(JoinLeftA)`=0, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(PendingA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(StartHeldA)`=거짓, `Clock`=120) | `RelayA`=참, `OfferA`=320, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S601 | 예약 23시~7시, 옆 커넥터는 빔, 집에 40A가 남고 32A 케이블. 새벽 2시에 충전하던 차가 잠깐 준비 안 됨이 됨 → 끊고 "꽂혀 있음". 다시 요구해도 그 밤에는 저절로 시작하지 않음 (`SchedOnA`=참, `SchedStartA`=1380, `SchedEndA`=420, `CarA`=NotReady, `StartBtnA`=거짓, `StopBtnA`=거짓, `CarB`=NoCar, `HomeLimit`=500, `HomeLoad`=100, `CableA`=320, `MeasA`=0, `pre(StopHeldA)`=거짓, `pre(SkipA)`=거짓, `pre(RelayA)`=참, `pre(PausedA)`=거짓, `pre(JoinLeftA)`=0, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(PendingA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(StartHeldA)`=거짓, `pre(OfferA)`=320, `pre(BeenOnA)`=참, `Clock`=120) | `RelayA`=거짓, `OfferA`=0, `LampA`=Plugged, `SkipA`=참 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S602 | 예약 23시~7시, 옆 커넥터는 빔, 집에 40A가 남고 32A 케이블. 새벽 2시에 정전됐다가 전기가 막 돌아옴 → 저절로 충전하지 않고 "꽂혀 있음". 시작을 누르거나 다음 날 밤이 되어야 충전 (`SchedOnA`=참, `SchedStartA`=1380, `SchedEndA`=420, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CarB`=NoCar, `HomeLimit`=500, `HomeLoad`=100, `CableA`=320, `MeasA`=0, `pre(StopHeldA)`=거짓, `pre(SkipA)`=참, `pre(RelayA)`=거짓, `pre(PausedA)`=거짓, `pre(JoinLeftA)`=0, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(PendingA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(StartHeldA)`=참, `pre(LampA)`=Dark, `pre(BadTime)`=60100, `Clock`=120) | `RelayA`=거짓, `OfferA`=0, `LampA`=Plugged | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S603 | 예약 23시~7시를 두 커넥터에 똑같이 켜 둠, 집에 40A가 남고 케이블은 둘 다 32A, 두 차 모두 기다리다가 23시가 됨 → A는 바로 32A로 시작, B는 "기다리는 중"으로 30초 뒤에 붙음 (`SchedOnA`=참, `SchedStartA`=1380, `SchedEndA`=420, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CarB`=Request, `HomeLimit`=500, `HomeLoad`=100, `CableA`=320, `MeasA`=0, `pre(StopHeldA)`=거짓, `pre(SkipA)`=거짓, `pre(RelayA)`=거짓, `pre(PausedA)`=거짓, `pre(JoinLeftA)`=0, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(PendingA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(StartHeldA)`=거짓, `Clock`=1380, `pre(StopHeldB)`=거짓, `pre(SkipB)`=거짓, `pre(RelayB)`=거짓, `pre(PausedB)`=거짓, `pre(JoinLeftB)`=0, `pre(BeenFullB)`=거짓, `pre(RefillLeftB)`=0, `pre(PendingB)`=거짓, `pre(HoldLiveB)`=거짓, `pre(StartHeldB)`=거짓, `SchedOnB`=참, `SchedStartB`=1380, `SchedEndB`=420, `StartBtnB`=거짓, `StopBtnB`=거짓, `CableB`=320, `MeasB`=0) | `RelayA`=참, `OfferA`=320, `LampA`=Charging, `RelayB`=거짓, `LampB`=Waiting, `JoinLeftB`=30000 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S604 | 시작 시각과 끝 시각을 둘 다 23시로 맞추고 예약을 켬, 23시가 됨 → 충전하지 않고 "꽂혀 있음" (`SchedOnA`=참, `SchedStartA`=1380, `SchedEndA`=1380, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CarB`=NoCar, `HomeLimit`=500, `HomeLoad`=100, `CableA`=320, `MeasA`=0, `pre(StopHeldA)`=거짓, `pre(SkipA)`=거짓, `pre(RelayA)`=거짓, `pre(PausedA)`=거짓, `pre(JoinLeftA)`=0, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(PendingA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(StartHeldA)`=거짓, `Clock`=1380) | `RelayA`=거짓, `OfferA`=0, `LampA`=Plugged | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S605 | 예약 23시~7시, 옆 커넥터는 빔, 집에 40A가 남음. 차를 꽂아 두고 "기다리는 중"이던 저녁 8시에 정지를 누름 → "꽂혀 있음"으로 바뀌고 오늘 밤 예약은 건너뜀 (`SchedOnA`=참, `SchedStartA`=1380, `SchedEndA`=420, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=참, `CarB`=NoCar, `HomeLimit`=500, `HomeLoad`=100, `CableA`=320, `MeasA`=0, `pre(StopHeldA)`=거짓, `pre(SkipA)`=거짓, `pre(RelayA)`=거짓, `pre(PausedA)`=거짓, `pre(JoinLeftA)`=0, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(PendingA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(StartHeldA)`=거짓, `Clock`=1200, `pre(WasOpenA)`=거짓) | `RelayA`=거짓, `OfferA`=0, `LampA`=Plugged, `SkipA`=참 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S606 | 예약 23시~7시, 옆 커넥터는 빔, 집에 40A가 남음. 저녁 8시에 정지를 눌러 두고 23시가 됨 → 충전하지 않고 "꽂혀 있음" (`SchedOnA`=참, `SchedStartA`=1380, `SchedEndA`=420, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CarB`=NoCar, `HomeLimit`=500, `HomeLoad`=100, `CableA`=320, `MeasA`=0, `pre(StopHeldA)`=거짓, `pre(SkipA)`=참, `pre(RelayA)`=거짓, `pre(PausedA)`=거짓, `pre(JoinLeftA)`=0, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(PendingA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(StartHeldA)`=거짓, `Clock`=1380) | `RelayA`=거짓, `OfferA`=0, `LampA`=Plugged, `SkipA`=참 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S607 | 예약 23시~7시, 옆 커넥터는 빔, 집에 40A가 남음. 건너뛴 밤이 지나 아침 7시가 됨 → "기다리는 중"으로 돌아오고, 오늘 밤 23시에는 저절로 충전 (`SchedOnA`=참, `SchedStartA`=1380, `SchedEndA`=420, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CarB`=NoCar, `HomeLimit`=500, `HomeLoad`=100, `CableA`=320, `MeasA`=0, `pre(StopHeldA)`=거짓, `pre(SkipA)`=참, `pre(RelayA)`=거짓, `pre(PausedA)`=거짓, `pre(JoinLeftA)`=0, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(PendingA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(StartHeldA)`=거짓, `Clock`=420, `pre(WasOpenA)`=참) | `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting, `SkipA`=거짓 | 승인 · 담당자 · 2026-12-26 |

사람이 보지 않고 자동 보관한 상황 429개는 `situations/EVC-CHG.yaml`에 있습니다. 결과가 바뀌면 빌드가 알려 줍니다.

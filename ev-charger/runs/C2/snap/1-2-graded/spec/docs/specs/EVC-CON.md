<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# EVC-CON 커넥터 A 충전 제어

커넥터 하나에서 시작 버튼으로 충전을 시작하고, 정지나 완료나 과전류나 차의 멈춤이면 끊으며, 케이블과 차가 허용하는 전류만 내준다. 한 주기 안의 계산 순서는 OverCountA, WaitCountA, SessionA, RelayA, OfferA, LampA, StoppedA, StartHeldA이다. EVC-008과 EVC-009는 담당자 답변(REQ-2-A1)으로 없앤 번호이다.

상태: active · 요구사항 21개 · 계약이 있는 요구사항 21개

## 요구사항

### EVC-001 시작 버튼 상태 기억

제어기는 매 `주기`에 `StartHeldA`를 그 `주기`의 `StartBtnA`와 같은 값으로 두어야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 누르고 있는 동안이 아니라 새로 누르는 순간을 시작으로 본다. 전원이 들어올 때 이미 눌려 있던 것은 뗐다 다시 눌러야 시작이다
- **검증:** 시험: 시작 버튼을 누른 채 전원을 켜면 충전이 시작되지 않고, 그대로 정지 버튼을 눌렀다 떼도 시작되지 않으며, 시작 버튼을 뗐다 다시 누르면 시작된다
- **출처:** REQ-1, REQ-1-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `StartHeldA == StartBtnA` | 증명됨 |

### EVC-002 시작하면 충전 신청 받기

**While** `CarA`가 NotReady이거나 Request이고 `OverTripA`가 아닌 동안, **When** `StartPressA`가 일어나면, 제어기는 같은 `주기`에 `SessionA`를 참으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 차를 꽂고 시작 버튼을 누르면 충전이 시작되어야 하고, 차가 준비되기 전에 누른 것도 기억해야 한다
- **검증:** 시험: car_a가 2일 때 시작하면 같은 주기에 relay_a가 1이다. car_a가 1일 때 시작하면 같은 주기에 lamp_a가 4이다
- **출처:** REQ-1, REQ-1-A1, REQ-3-A1, REQ-4-A1, REQ-4-A3, REQ-3-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `StartPressA and CarA in {'NotReady','Request'} and not OverTripA` | `SessionA` | 증명됨 |

### EVC-003 정지 버튼으로 충전 끊기

**If** `StopBtnA`가 참이면, 제어기는 같은 `주기`에 `SessionA`를 거짓으로 하고 `RelayA`를 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 이상 상황
- **근거:** 누가 누르든, 어떤 상태이든 바로 끊겨야 한다. 신청도 지워야 버튼을 뗀 뒤 저절로 다시 붙지 않는다
- **검증:** 시험: 모든 차 상태와 시작 버튼 상태에서 stop_btn_a가 1인 그 ctrl_step 호출의 relay_a가 0이다. 정지 버튼을 뗀 뒤에는 시작 버튼이 눌려 있지 않으면 계속 0이다
- **출처:** REQ-3, REQ-3-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `StopBtnA` | `not SessionA and not RelayA` | 증명됨 |

### EVC-004 다 찬 차의 충전 신청 끝내기

**When** `CarA`가 Full이면, 제어기는 같은 `주기`에 `SessionA`를 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 차가 다 찼다고 하면 충전을 끊고, 다시 요구해도 저절로 충전하지 않는다
- **검증:** 시험: 충전 중 car_a가 3이 된 주기에 relay_a가 0이고, 그 뒤 car_a가 2로 바뀌어도 새로 시작하기 전에는 0이다
- **출처:** REQ-2, REQ-2-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CarA == 'Full'` | `not SessionA` | 증명됨 |

### EVC-005 차를 뽑으면 충전 신청 끝내기

**When** `CarA`가 NoCar이면, 제어기는 같은 `주기`에 `SessionA`를 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 이벤트
- **근거:** 앞 차의 신청으로 다음 차가 충전되거나 빈 커넥터에 전기가 통하지 않게 한다
- **검증:** 시험: 충전 중이나 기다리는 중에 car_a가 0이 된 주기에 relay_a가 0이고, 다시 2가 되어도 새로 시작하기 전에는 0이다
- **출처:** REQ-1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CarA == 'NoCar'` | `not SessionA` | 증명됨 |

### EVC-006 과전류가 이어진 주기 세기

제어기는 `OverA`이면 `OverCountA`를 직전 값보다 1 크게(최대 51) 하고, 아니면 0으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상시
- **근거:** 내준 전류보다 많이 쓰는 차가 있으면 알려 주는 값만으로는 케이블을 지킬 수 없다
- **검증:** 시험: 16A를 내주는 중에 측정값이 17.0A이면 0에 머물고, 17.1A이면 주기마다 1씩 늘며, 한 주기라도 17.0A 이하가 되면 0이 된다
- **출처:** REQ-4, REQ-4-A1, REQ-4-A2, REQ-4-A5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `OverCountA == (min(pre(OverCountA) + 1, 51) if OverA else 0)` | 증명됨 |

### EVC-007 과전류가 이어지면 충전 끊기

**If** `OverTripA`이면, 제어기는 같은 `주기`에 `SessionA`를 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 이상 상황
- **근거:** 과전류가 이어지면 케이블이 과열될 수 있다. 신청을 지우므로 새로 시작해야 다시 충전한다
- **검증:** 시험: 16A를 내주는 중에 측정값 17.1A가 50주기 이어지면 relay_a가 계속 1이고, 51번째 주기에 0이다. 그다음 주기에 새로 시작하면 바로 1이다
- **출처:** REQ-4, REQ-4-A1, REQ-4-A2, REQ-4-A5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `OverTripA` | `not SessionA` | 증명됨 |

### EVC-010 전원 릴레이 붙이기

**While** `SessionA`가 참이고 `CarA`가 Request인 동안, 제어기는 `RelayA`를 참으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 신청이 있고 차가 충전을 요구하면 전기가 통해야 한다
- **검증:** 시험: car_a가 2일 때 시작한 주기에 relay_a가 1이다. 기다리는 중에 60초 안에 car_a가 2가 되면 같은 주기에 1이다
- **출처:** REQ-1, REQ-1-A1, REQ-3-A1, REQ-4-A3, REQ-3-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SessionA and CarA == 'Request'` | `RelayA` | 증명됨 |

### EVC-011 내주는 전류의 상한

**While** `RelayA`가 참인 동안, 제어기는 `OfferA`를 그 `주기`의 `CableA`와 같게 해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 케이블이 버티는 값을 넘기지 않으면서 가장 빨리 충전한다
- **검증:** 시험: relay_a가 1인 모든 주기에 offer_a_da가 그 주기의 cable_a_da와 같다 (60, 160, 320에서 확인)
- **출처:** REQ-4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RelayA` | `OfferA == CableA` | 증명됨 |

### EVC-012 충전 중 전류의 하한

**While** `RelayA`가 참인 동안, 제어기는 `OfferA`를 6A(값 60) 이상으로 해야 한다

- **분류:** 제약 · 필수 · EARS 상태
- **근거:** 차들이 6A보다 낮은 전류로는 제대로 충전하지 못한다
- **검증:** 시험: relay_a가 1인 모든 주기에 offer_a_da가 60 이상이다
- **출처:** REQ-5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RelayA` | `OfferA >= 60` | 증명됨 |

### EVC-013 끊긴 동안의 전류

**While** `RelayA`가 거짓인 동안, 제어기는 `OfferA`를 0으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 전기가 통하지 않을 때 차에 전류를 써도 된다고 알리지 않는다
- **검증:** 시험: relay_a가 0인 모든 주기에 offer_a_da가 0이다
- **출처:** REQ-2, REQ-3, REQ-3-A2, REQ-4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not RelayA` | `OfferA == 0` | 증명됨 |

### EVC-014 완료 표시

**While** `CarA`가 Full인 동안, 제어기는 `LampA`를 Done으로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 충전이 끝났음을 알린다
- **검증:** 시험: car_a가 3인 모든 주기에 lamp_a가 3이고, 3이 아닌 모든 주기에는 3이 아니다
- **출처:** REQ-2, REQ-2-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CarA == 'Full'` | `LampA == 'Done'` | 증명됨 |

### EVC-015 충전 중 표시

**While** `RelayA`가 참인 동안, 제어기는 `LampA`를 Charging으로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 충전이 시작되었음을 알린다
- **검증:** 시험: relay_a가 1인 모든 주기에 lamp_a가 2이다
- **출처:** REQ-1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RelayA` | `LampA == 'Charging'` | 증명됨 |

### EVC-016 기다리는 중 표시

**While** `SessionA`가 참이고 `CarA`가 NotReady인 동안, 제어기는 `LampA`를 Waiting으로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 신청은 받았고 차를 기다리고 있음을 알린다
- **검증:** 시험: car_a가 1일 때 시작한 주기부터 60초까지 lamp_a가 4이고, 60초가 지난 주기에 1이다
- **출처:** REQ-1, REQ-1-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SessionA and CarA == 'NotReady'` | `LampA == 'Waiting'` | 증명됨 |

### EVC-017 차가 꽂혀 있음 표시

**While** `CarA`가 NotReady이거나 Request이고 `SessionA`가 거짓인 동안, 제어기는 `LampA`를 Plugged로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 차는 꽂혔지만 충전 신청이 없음을 알린다
- **검증:** 시험: 차를 꽂고 시작하기 전, 정지 버튼이나 과전류로 끊은 뒤, 충전 중 차가 준비 안 됨으로 바뀐 뒤, 완료된 차가 다시 요구할 때, 60초가 지나 취소된 뒤에 lamp_a가 1이다
- **출처:** REQ-1, REQ-1-A2, REQ-2-A1, REQ-3-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CarA in {'NotReady','Request'} and not SessionA` | `LampA == 'Plugged'` | 증명됨 |

### EVC-018 차가 없을 때 표시등 끄기

**While** `CarA`가 NoCar인 동안, 제어기는 `LampA`를 Dark로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 빈 커넥터임을 알린다
- **검증:** 시험: car_a가 0인 모든 주기에 lamp_a가 0이다
- **출처:** REQ-1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CarA == 'NoCar'` | `LampA == 'Dark'` | 증명됨 |

### EVC-019 전원 릴레이 떼기

**While** `SessionA`가 거짓이거나 `CarA`가 Request가 아닌 동안, 제어기는 `RelayA`를 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 신청이 없거나 차가 충전을 요구하지 않으면 전기가 통하면 안 된다. 전원이 들어올 때 신청이 없으므로 정전 뒤에도 저절로 충전하지 않는다
- **검증:** 시험: 충전 중 car_a가 1이나 0이나 3이 된 주기에 relay_a가 0이다. 시작하지 않았으면 전원을 켠 직후를 포함해 car_a가 2여도 0이다
- **출처:** REQ-1, REQ-1-A2, REQ-1-A3, REQ-2, REQ-4-A1, REQ-4-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not SessionA or CarA != 'Request'` | `not RelayA` | 증명됨 |

### EVC-020 충전 중 차가 멈추면 충전 신청 끝내기

**While** `StartPressA`가 아닌 동안, **When** `RelayA`의 직전 값이 참이고 `CarA`가 NotReady이면, 제어기는 같은 `주기`에 `SessionA`를 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 차가 멈추면 그 충전은 끝난 것이고, 차가 다시 요구해도 저절로 붙으면 안 된다
- **검증:** 시험: 충전 중 car_a가 한 주기라도 1이 되면 그 주기에 relay_a가 0이고 lamp_a가 1이며, 다시 2가 되어도 새로 시작하기 전에는 relay_a가 0이다
- **출처:** REQ-1-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(RelayA) and CarA == 'NotReady' and not StartPressA` | `not SessionA` | 증명됨 |

### EVC-021 기다린 주기 세기

제어기는 `SessionA`의 직전 값이 참이고 `RelayA`의 직전 값이 거짓이고 `StartPressA`가 아니면 `WaitCountA`를 직전 값보다 1 크게(최대 601) 하고, 아니면 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 시작 버튼을 기억하는 시간을 60초로 제한한다
- **검증:** 시험: car_a가 1일 때 시작한 주기에 0이고 그 뒤 주기마다 1씩 는다. 기다리는 중에 시작 버튼을 뗐다 다시 누르면 0이 된다
- **출처:** REQ-1-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `WaitCountA == (min(pre(WaitCountA) + 1, 601) if pre(SessionA) and not pre(RelayA) and not StartPressA else 0)` | 증명됨 |

### EVC-022 기다림 기한이 지나면 신청 취소

**When** `WaitOverA`이면, 제어기는 같은 `주기`에 `SessionA`를 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 60초 안에 준비되지 않으면 신청을 취소한다
- **검증:** 시험: 시작한 주기에서 600주기 뒤에 car_a가 2가 되면 relay_a가 1이고, 601주기 뒤에 되면 0이며 lamp_a가 1이다
- **출처:** REQ-1-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `WaitOverA` | `not SessionA` | 증명됨 |

### EVC-023 충전 중에 정지로 멈춘 것 기억

제어기는 `StopBtnA`가 참이고 `CarA`가 NotReady이거나 Request이고, `StoppedA`의 직전 값이 참이거나 `RelayA`의 직전 값이 참이면서 `OverTripA`가 아니면 `StoppedA`를 참으로, 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 충전 중에 시작 버튼을 누른 채 정지로 멈췄으면 정지 버튼을 떼는 순간 다시 충전해야 한다
- **검증:** 시험: 충전 중 시작 버튼을 누른 채 정지 버튼을 눌렀다 떼면 뗀 주기에 relay_a가 1이다. 충전 중이 아닐 때나 기다리는 중에 같은 조작을 하면 0이고 lamp_a가 1이다
- **출처:** REQ-3-A1, REQ-3-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `StoppedA == (StopBtnA and CarA in {'NotReady','Request'} and (pre(StoppedA) or (pre(RelayA) and not OverTripA)))` | 증명됨 |

## 증명된 성질

| ID | 성질 | 식 | 판정 |
|---|---|---|---|
| EVC-P1 | 직전 주기에 정지 버튼이 눌려 있었고 이번 주기에 시작 버튼이 눌려 있지 않으면 전기가 통하지 않는다 | `implies(pre(StopBtnA) and not StartBtnA, not RelayA)` | 증명됨 (2단계 귀납) |
| EVC-P2 | 정지 버튼이 눌려 있으면 전기가 통하지 않고 차에 내주는 전류도 0이다 | `implies(StopBtnA, not RelayA and OfferA == 0)` | 증명됨 (1단계 귀납) |
| EVC-P3 | 전기가 새로 통하기 시작하는 것은 차가 충전을 요구하고 있고 이번 주기에 시작했거나 직전 주기에 살아 있던 신청이 시작한 지 60초(600주기)를 넘지 않았을 때뿐이다 | `implies(RelayA and not pre(RelayA), CarA == 'Request' and (StartPressA or (pre(SessionA) and WaitCountA <= 600)))` | 증명됨 (1단계 귀납) |
| EVC-P4 | 차에 내주는 전류는 언제나 케이블이 버티는 전류를 넘지 않는다 | `OfferA <= CableA` | 증명됨 (1단계 귀납) |
| EVC-P5 | 직전 주기에 전기가 통하고 있었고 그때까지 과전류가 50주기 이상 이어졌는데 이번 주기의 측정 전류도 직전 주기에 내준 전류보다 1.0A 넘게 많으면 이번 주기에 전기가 통하지 않는다 | `implies(pre(RelayA) and pre(OverCountA) >= 50 and MeasA > pre(OfferA) + 10, not RelayA)` | 증명됨 (1단계 귀납) |
| EVC-P6 | 차에 내주는 전류는 0이거나 6A(값 60) 이상이다 | `OfferA == 0 or OfferA >= 60` | 증명됨 (1단계 귀납) |
| EVC-P7 | 차가 다 찼다고 하면 전기가 통하지 않으며 완료 표시는 차가 다 찼다고 할 때만 나오고 그때는 언제나 나온다 | `implies(CarA == 'Full', not RelayA) and iff(LampA == 'Done', CarA == 'Full')` | 증명됨 (1단계 귀납) |
| EVC-P8 | 차가 충전을 요구하고 과전류로 끊는 때가 아니면 시작한 주기에 전기가 통하고 내주는 전류가 0보다 크다 | `implies(StartPressA and CarA == 'Request' and not OverTripA, RelayA and OfferA > 0)` | 증명됨 (1단계 귀납) |
| EVC-P9 | 전기가 통하다가 끊긴 주기에 새로 시작하지 않았으면 충전 신청이 남아 있지 않다 | `implies(pre(RelayA) and not RelayA and not StartPressA, not SessionA)` | 증명됨 (1단계 귀납) |
| EVC-P10 | 직전 주기부터 눌려 있던 시작 버튼이고 직전 주기에 살아 있던 충전 신청이 없으면 전기가 새로 통하는 것은 충전 중에 정지로 멈췄다가 정지 버튼을 뗀 때뿐이다 | `implies(RelayA and not pre(RelayA) and pre(StartHeldA) and not pre(SessionA), pre(StoppedA) and not StopBtnA)` | 증명됨 (1단계 귀납) |

## 상황 예

솔버가 조건마다 경계의 안팎에서 고른 예이고, 마지막 칸은 사람이 확인했는지입니다. 빌드할 때마다 계약이 지금도 같은 결과를 내는지 다시 증명합니다.

| ID | 상황 | 결과 | 사람 확인 |
|---|---|---|---|
| EVC-CON-S101 | 충전 중에 정지 버튼과 시작 버튼을 함께 새로 누름 → 바로 끊기고 표시등은 차가 꽂혀 있음 (`CarA`=Request, `StartBtnA`=참, `StopBtnA`=참, `pre(StartHeldA)`=거짓, `pre(SessionA)`=참, `pre(RelayA)`=참) | `RelayA`=거짓, `OfferA`=0, `LampA`=Plugged | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S102 | 시작 버튼을 계속 누른 채 정지로 멈췄다가 정지 버튼을 뗌. 케이블은 16A이고 차는 계속 충전을 요구함 → 떼는 순간 16A로 다시 충전 (`CarA`=Request, `StartBtnA`=참, `StopBtnA`=거짓, `CableA`=160, `pre(StopBtnA)`=참, `pre(StartHeldA)`=참, `pre(RelayA)`=거짓, `pre(StoppedA)`=참) | `RelayA`=참, `OfferA`=160, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S103 | 차가 꽂혔지만 아직 준비가 안 됐는데 시작 버튼을 새로 누름 → 전기는 통하지 않고 기다리는 중 표시 (`CarA`=NotReady, `StartBtnA`=참, `StopBtnA`=거짓, `pre(StartHeldA)`=거짓, `pre(RelayA)`=거짓) | `SessionA`=참, `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S104 | 시작 버튼을 누르고 30초 기다린 차가 충전을 요구함. 케이블은 16A이고 버튼은 누르지 않음 → 저절로 16A로 충전 (`CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=160, `pre(SessionA)`=참, `pre(RelayA)`=거짓, `pre(WaitCountA)`=299) | `RelayA`=참, `OfferA`=160, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S105 | 충전 중 차가 준비 안 됨으로 바뀜. 시작 버튼은 누르지 않음 → 끊기고 차가 꽂혀 있음 표시 (`CarA`=NotReady, `StartBtnA`=거짓, `pre(SessionA)`=참, `pre(RelayA)`=참) | `SessionA`=거짓, `RelayA`=거짓, `OfferA`=0, `LampA`=Plugged | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S106 | 완료 표시 중이던 차가 꽂힌 채 다시 충전을 요구함. 시작 버튼은 누르지 않음 → 충전하지 않고 차가 꽂혀 있음 표시 (`CarA`=Request, `StartBtnA`=거짓, `pre(CarA)`=Full, `pre(LampA)`=Done, `pre(SessionA)`=거짓) | `RelayA`=거짓, `OfferA`=0, `LampA`=Plugged | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S107 | 16A를 내주는 중 17.1A가 4.9초(49주기) 이어지다가 16.0A로 내려옴. 버튼은 누르지 않음 → 계속 충전하고 처음부터 다시 셈 (`CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=160, `MeasA`=160, `pre(OfferA)`=160, `pre(OverCountA)`=49, `pre(RelayA)`=참, `pre(SessionA)`=참) | `OverCountA`=0, `RelayA`=참, `OfferA`=160, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S108 | 과전류로 막 끊긴 다음 주기에 시작 버튼을 새로 누름. 케이블은 16A이고 차가 충전을 요구함 → 쉬는 시간 없이 바로 다시 충전 (`CarA`=Request, `StartBtnA`=참, `StopBtnA`=거짓, `CableA`=160, `pre(StartHeldA)`=거짓, `pre(OverCountA)`=51, `pre(SessionA)`=거짓, `pre(RelayA)`=거짓) | `RelayA`=참, `OfferA`=160, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S109 | 차를 꽂자마자 다 찼다고 함. 충전한 적 없음 → 전기는 통하지 않고 완료 표시 (`CarA`=Full, `pre(CarA)`=NoCar, `pre(RelayA)`=거짓) | `RelayA`=거짓, `OfferA`=0, `LampA`=Done | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S110 | 16A를 내주는 중 측정 전류가 정확히 17.0A → 과전류로 세지 않음 (`MeasA`=170, `pre(OfferA)`=160, `pre(RelayA)`=참) | `OverCountA`=0 | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S111 | 16A를 내주는 중 17.1A가 50주기(5.0초)째 이어짐. 차는 계속 충전을 요구하고 버튼은 누르지 않음 → 아직 끊지 않음 (`CableA`=160, `CarA`=Request, `MeasA`=171, `StartBtnA`=거짓, `StopBtnA`=거짓, `pre(OfferA)`=160, `pre(OverCountA)`=49, `pre(RelayA)`=참, `pre(SessionA)`=참) | `LampA`=Charging, `OverCountA`=50, `RelayA`=참 | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S112 | 16A를 내주는 중 17.1A가 51주기(5.1초)째 이어짐. 차는 계속 충전을 요구함 → 끊기고 차가 꽂혀 있음 표시 (`CarA`=Request, `MeasA`=171, `pre(OfferA)`=160, `pre(OverCountA)`=50, `pre(RelayA)`=참, `pre(SessionA)`=참) | `LampA`=Plugged, `OfferA`=0, `OverCountA`=51, `RelayA`=거짓 | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S113 | 시작한 지 60.1초가 지난 주기에 차가 충전을 요구함. 버튼은 누르지 않음 → 취소되어 충전하지 않고 차가 꽂혀 있음 표시 (`CarA`=Request, `StartBtnA`=거짓, `pre(RelayA)`=거짓, `pre(SessionA)`=참, `pre(WaitCountA)`=600) | `LampA`=Plugged, `OfferA`=0, `RelayA`=거짓, `SessionA`=거짓 | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S115 | 전원을 켠 첫 주기에 시작 버튼이 이미 눌려 있고 차가 충전을 요구함 → 충전하지 않고 차가 꽂혀 있음 표시 (`CarA`=Request, `StartBtnA`=참, `StopBtnA`=거짓, `pre(RelayA)`=거짓, `pre(SessionA)`=거짓, `pre(StartHeldA)`=참, `pre(StoppedA)`=거짓) | `LampA`=Plugged, `OfferA`=0, `RelayA`=거짓 | 승인 · 담당자 · 2026-12-26 |

사람이 보지 않고 자동 보관한 상황 16개는 `situations/EVC-CON.yaml`에 있습니다. 결과가 바뀌면 빌드가 알려 줍니다.

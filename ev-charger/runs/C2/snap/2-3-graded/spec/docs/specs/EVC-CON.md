<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# EVC-CON 커넥터 A 충전 제어

커넥터 하나에서 시작 버튼으로 충전을 시작하고, 정지나 완료나 과전류나 차의 멈춤이면 끊으며, 케이블과 차와 집 전체 한도가 허용하는 전류만 내준다. 집 전기가 모자라면 충전 신청을 살려 둔 채 쉬었다가 여유가 생기면 저절로 이어서 충전한다. 한 주기 안의 계산 순서는 OverCountA, LastLoad, BadCount, WaitCountA, SessionA, HoldCountA, RestAge2A, RestAge1A, LongRestA, RelayA, RoomA, OfferA, LampA, PausedA, StoppedA, StartHeldA이다. EVC-008과 EVC-009는 담당자 답변(REQ-2-A1)으로 없앤 번호이다. EVC-024와 EVC-025는 담당자 답변(REQ-6-A2)으로 없앤 번호이다.

상태: active · 요구사항 32개 · 계약이 있는 요구사항 32개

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
- **근거:** 차를 꽂고 시작 버튼을 누르면 충전이 시작되어야 하고, 차가 준비되기 전이나 집 전기가 모자랄 때 누른 것도 기억해야 한다
- **검증:** 시험: 집 여유가 6A 이상이고 car_a가 2일 때 시작하면 같은 주기에 relay_a가 1이다. car_a가 1이거나 집 여유가 6A보다 작을 때 시작하면 같은 주기에 relay_a가 0이고 lamp_a가 4이다
- **출처:** REQ-1, REQ-1-A1, REQ-3-A1, REQ-4-A1, REQ-4-A3, REQ-3-A3, REQ-10

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `StartPressA and CarA in {'NotReady','Request'} and not OverTripA` | `SessionA` | 조건부 증명 |

### EVC-003 정지 버튼으로 충전 끊기

**If** `StopBtnA`가 참이면, 제어기는 같은 `주기`에 `SessionA`를 거짓으로 하고 `RelayA`를 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 이상 상황
- **근거:** 누가 누르든, 어떤 상태이든 바로 끊겨야 한다. 신청도 지워야 버튼을 뗀 뒤 저절로 다시 붙지 않는다
- **검증:** 시험: 모든 차 상태와 시작 버튼 상태에서 stop_btn_a가 1인 그 ctrl_step 호출의 relay_a가 0이다. 정지 버튼을 뗀 뒤에는 시작 버튼이 눌려 있지 않으면 계속 0이다
- **출처:** REQ-3, REQ-3-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `StopBtnA` | `not SessionA and not RelayA` | 조건부 증명 |

### EVC-004 다 찬 차의 충전 신청 끝내기

**When** `CarA`가 Full이면, 제어기는 같은 `주기`에 `SessionA`를 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 차가 다 찼다고 하면 충전을 끊고, 다시 요구해도 저절로 충전하지 않는다
- **검증:** 시험: 충전 중 car_a가 3이 된 주기에 relay_a가 0이고, 그 뒤 car_a가 2로 바뀌어도 새로 시작하기 전에는 0이다
- **출처:** REQ-2, REQ-2-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CarA == 'Full'` | `not SessionA` | 조건부 증명 |

### EVC-005 차를 뽑으면 충전 신청 끝내기

**When** `CarA`가 NoCar이면, 제어기는 같은 `주기`에 `SessionA`를 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 이벤트
- **근거:** 앞 차의 신청으로 다음 차가 충전되거나 빈 커넥터에 전기가 통하지 않게 한다
- **검증:** 시험: 충전 중이나 기다리는 중에 car_a가 0이 된 주기에 relay_a가 0이고, 다시 2가 되어도 새로 시작하기 전에는 0이다
- **출처:** REQ-1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CarA == 'NoCar'` | `not SessionA` | 조건부 증명 |

### EVC-006 과전류가 이어진 주기 세기

제어기는 `OverA`이면 `OverCountA`를 직전 값보다 1 크게(최대 51) 하고, 아니면 0으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상시
- **근거:** 내준 전류보다 많이 쓰는 차가 있으면 알려 주는 값만으로는 케이블과 집 전체 한도를 지킬 수 없다
- **검증:** 시험: 16A를 내주는 중에 측정값이 17.0A이면 0에 머물고, 17.1A이면 주기마다 1씩 늘며, 한 주기라도 17.0A 이하가 되면 0이 된다
- **출처:** REQ-4, REQ-4-A1, REQ-4-A2, REQ-4-A5, REQ-6, REQ-6-A2, REQ-6-A4, REQ-6-A7

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `OverCountA == (min(pre(OverCountA) + 1, 51) if OverA else 0)` | 조건부 증명 |

### EVC-007 과전류가 이어지면 충전 끊기

**If** `OverTripA`이면, 제어기는 같은 `주기`에 `SessionA`를 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 이상 상황
- **근거:** 과전류가 이어지면 케이블이 과열되거나 집 전체 한도를 넘은 채로 남을 수 있다. 신청을 지우므로 새로 시작해야 다시 충전한다
- **검증:** 시험: 16A를 내주는 중에 측정값 17.1A가 50주기 이어지면 relay_a가 계속 1이고, 51번째 주기에 0이다. 그다음 주기에 새로 시작하면 바로 1이다. 한도 40.0A에서 32.0A로 충전 중 home_load_da가 200이 되었는데 meas_a_da가 320에 머물면 줄인 주기 다음부터 세어 51번째 주기에 0이고, meas_a_da가 205나 210에 머물면 계속 1이다
- **출처:** REQ-4, REQ-4-A1, REQ-4-A2, REQ-4-A5, REQ-6, REQ-6-A2, REQ-6-A4, REQ-6-A7

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `OverTripA` | `not SessionA` | 조건부 증명 |

### EVC-010 전원 릴레이 붙이기

**While** `SessionA`가 참이고 `CarA`가 Request이고 `ShortA`가 아니고 `HoldCountA`가 0이고 `RestBlockA`가 아닌 동안, 제어기는 `RelayA`를 참으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 신청이 있고 차가 충전을 요구하고 집에 6A 이상 여유가 있으면 전기가 통해야 한다
- **검증:** 시험: 집 여유가 충분할 때, car_a가 2일 때 시작한 주기에 relay_a가 1이다. 기다리는 중에 60초 안에 car_a가 2가 되면 같은 주기에 1이다. 한도 40.0A에서 충전 중에 home_load_da가 340이 되어도(여유 정확히 6.0A) relay_a가 계속 1이고 offer_a_da가 60이다
- **출처:** REQ-1, REQ-1-A1, REQ-3-A1, REQ-4-A3, REQ-3-A3, REQ-6-A3, REQ-8, REQ-9, REQ-9-A1, REQ-9-A2, REQ-10

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SessionA and CarA == 'Request' and not ShortA and HoldCountA == 0 and not RestBlockA` | `RelayA` | 조건부 증명 |

### EVC-011 내주는 전류의 크기

**While** `RelayA`가 참인 동안, 제어기는 `OfferA`를 그 `주기`의 `CableA`와, 그 `주기`의 `RoomA` 가운데 작은 쪽과 같게 해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 케이블이 버티는 값과 집 전체 한도를 넘기지 않으면서 가장 빨리 충전한다.
- **검증:** 시험: 집 여유가 충분하면 offer_a_da가 그 주기의 cable_a_da와 같다 (60, 160, 320에서 확인). 케이블 32.0A, 한도 40.0A에서 시작한 주기에 home_load_da가 100이면 300, 80이면 320, 0이면 320, 340이면 60이다. 충전 중 100에서 200이 된 주기에 바로 200이 된다
- **출처:** REQ-4, REQ-6, REQ-6-A3, REQ-6-A5, REQ-7, REQ-7-A1, REQ-8

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RelayA` | `OfferA == min(CableA, RoomA)` | 조건부 증명 |

### EVC-012 충전 중 전류의 하한

**While** `RelayA`가 참인 동안, 제어기는 `OfferA`를 6A(값 60) 이상으로 해야 한다

- **분류:** 제약 · 필수 · EARS 상태
- **근거:** 차들이 6A보다 낮은 전류로는 제대로 충전하지 못한다
- **검증:** 시험: relay_a가 1인 모든 주기에 offer_a_da가 60 이상이다
- **출처:** REQ-5, REQ-8, REQ-9

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RelayA` | `OfferA >= 60` | 조건부 증명 |

### EVC-013 끊긴 동안의 전류

**While** `RelayA`가 거짓인 동안, 제어기는 `OfferA`를 0으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 전기가 통하지 않을 때 차에 전류를 써도 된다고 알리지 않는다
- **검증:** 시험: relay_a가 0인 모든 주기에 offer_a_da가 0이다
- **출처:** REQ-2, REQ-3, REQ-3-A2, REQ-4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not RelayA` | `OfferA == 0` | 조건부 증명 |

### EVC-014 완료 표시

**While** `CarA`가 Full인 동안, 제어기는 `LampA`를 Done으로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 충전이 끝났음을 알린다
- **검증:** 시험: car_a가 3인 모든 주기에 lamp_a가 3이고, 3이 아닌 모든 주기에는 3이 아니다
- **출처:** REQ-2, REQ-2-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CarA == 'Full'` | `LampA == 'Done'` | 조건부 증명 |

### EVC-015 충전 중 표시

**While** `RelayA`가 참인 동안, 제어기는 `LampA`를 Charging으로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 충전이 시작되었음을 알린다
- **검증:** 시험: relay_a가 1인 모든 주기에 lamp_a가 2이다
- **출처:** REQ-1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RelayA` | `LampA == 'Charging'` | 조건부 증명 |

### EVC-016 기다리는 중 표시

**While** `SessionA`가 참이고 `RelayA`가 거짓인 동안, 제어기는 `LampA`를 Waiting으로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 신청은 받았고 차나 집 전기의 여유를 기다리고 있음을 알린다
- **검증:** 시험: car_a가 1일 때 시작한 주기부터 60초까지 lamp_a가 4이고, 60초가 지난 주기에 1이다. 집 전기가 모자라 쉬는 동안과 여유가 돌아온 뒤 다시 충전하기 전까지 lamp_a가 4이다
- **출처:** REQ-1, REQ-1-A1, REQ-6-A3, REQ-9, REQ-9-A2, REQ-10

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SessionA and not RelayA` | `LampA == 'Waiting'` | 조건부 증명 |

### EVC-017 차가 꽂혀 있음 표시

**While** `CarA`가 NotReady이거나 Request이고 `SessionA`가 거짓인 동안, 제어기는 `LampA`를 Plugged로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 차는 꽂혔지만 충전 신청이 없음을 알린다
- **검증:** 시험: 차를 꽂고 시작하기 전, 정지 버튼이나 과전류로 끊은 뒤, 충전 중 차가 준비 안 됨으로 바뀐 뒤, 완료된 차가 다시 요구할 때, 60초가 지나 취소된 뒤에 lamp_a가 1이다
- **출처:** REQ-1, REQ-1-A2, REQ-2-A1, REQ-3-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CarA in {'NotReady','Request'} and not SessionA` | `LampA == 'Plugged'` | 조건부 증명 |

### EVC-018 차가 없을 때 표시등 끄기

**While** `CarA`가 NoCar인 동안, 제어기는 `LampA`를 Dark로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 빈 커넥터임을 알린다
- **검증:** 시험: car_a가 0인 모든 주기에 lamp_a가 0이다
- **출처:** REQ-1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CarA == 'NoCar'` | `LampA == 'Dark'` | 조건부 증명 |

### EVC-019 전원 릴레이 떼기

**While** `SessionA`가 거짓이거나 `CarA`가 Request가 아니거나 `ShortA`이거나 `HoldCountA`가 0보다 크거나 `RestBlockA`인 동안, 제어기는 `RelayA`를 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 신청이 없거나 차가 충전을 요구하지 않으면 전기가 통하면 안 된다. 전원이 들어올 때 신청이 없으므로 정전 뒤에도 저절로 충전하지 않는다. 집 여유가 6A보다 작으면 가장 낮은 전류로도 한도를 넘으므로 끊고 쉰다. 센서의 정상값이 60초 넘게 없으면 여유를 알 수 없으므로 쉰다
- **검증:** 시험: 충전 중 car_a가 1이나 0이나 3이 된 주기에 relay_a가 0이다. 한도 40.0A에서 충전 중 home_load_da가 341이 된 주기에 relay_a가 0이고 offer_a_da가 0이고 lamp_a가 4이다. home_load_da가 200이다가 -1이나 1001처럼 범위를 벗어나면 600주기까지는 relay_a가 1이고 offer_a_da가 200이며 601번째 주기에 relay_a가 0이고 lamp_a가 4이다. 켜진 뒤 범위 안의 값이 한 번도 없었으면 시작해도 relay_a가 0이다. 시작하지 않았으면 전원을 켠 직후를 포함해 car_a가 2여도 0이다
- **출처:** REQ-1, REQ-1-A2, REQ-1-A3, REQ-2, REQ-4-A1, REQ-4-A2, REQ-6, REQ-6-A3, REQ-9, REQ-9-A1, REQ-9-A3, REQ-10

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not SessionA or CarA != 'Request' or ShortA or HoldCountA > 0 or RestBlockA` | `not RelayA` | 조건부 증명 |

### EVC-020 충전 중 차가 멈추면 충전 신청 끝내기

**While** `StartPressA`가 아닌 동안, **When** `RelayA`의 직전 값이 참이고 `CarA`가 NotReady이면, 제어기는 같은 `주기`에 `SessionA`를 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 차가 멈추면 그 충전은 끝난 것이고, 차가 다시 요구해도 저절로 붙으면 안 된다
- **검증:** 시험: 충전 중 car_a가 한 주기라도 1이 되면 그 주기에 relay_a가 0이고 lamp_a가 1이며, 다시 2가 되어도 새로 시작하기 전에는 relay_a가 0이다
- **출처:** REQ-1-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(RelayA) and CarA == 'NotReady' and not StartPressA` | `not SessionA` | 조건부 증명 |

### EVC-021 차를 기다린 주기 세기

제어기는 `SessionA`의 직전 값이 참이고 `CarA`의 직전 값이 NotReady이고 `PausedA`의 직전 값이 거짓이고 `StartPressA`가 아니면 `WaitCountA`를 직전 값보다 1 크게(최대 601) 하고, 아니면 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 차가 준비되기를 기다리는 시간을 60초로 제한한다. 차는 준비되었는데 집 전기가 모자라 기다리는 시간과, 충전하다가 집 전기가 모자라 쉬는 시간에는 기한이 없다
- **검증:** 시험: car_a가 1일 때 시작한 주기에 0이고 그 뒤 주기마다 1씩 는다. 기다리는 중에 시작 버튼을 뗐다 다시 누르면 0이 된다. car_a가 2인 채 집 전기가 모자라 1시간을 기다려도 0이다. 충전하다가 집 전기가 모자라 쉬는 중에는 car_a가 1시간 동안 1이어도 0이고, 여유가 돌아온 뒤 car_a가 2가 되면 버튼 없이 relay_a가 1이 된다
- **출처:** REQ-1-A1, REQ-9, REQ-9-A2, REQ-10

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `WaitCountA == (min(pre(WaitCountA) + 1, 601) if pre(SessionA) and pre(CarA) == 'NotReady' and not pre(PausedA) and not StartPressA else 0)` | 조건부 증명 |

### EVC-022 기다림 기한이 지나면 신청 취소

**When** `WaitOverA`이면, 제어기는 같은 `주기`에 `SessionA`를 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 60초 안에 준비되지 않으면 신청을 취소한다
- **검증:** 시험: 시작한 주기에서 600주기 뒤에 car_a가 2가 되면 relay_a가 1이고, 601주기 뒤에 되면 0이며 lamp_a가 1이다 (집 여유는 충분함)
- **출처:** REQ-1-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `WaitOverA` | `not SessionA` | 조건부 증명 |

### EVC-023 충전 중에 정지로 멈춘 것 기억

제어기는 `StopBtnA`가 참이고 `CarA`가 NotReady이거나 Request이고, `StoppedA`의 직전 값이 참이거나 `RelayA`의 직전 값이 참이면서 `OverTripA`가 아니면 `StoppedA`를 참으로, 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 충전 중에 시작 버튼을 누른 채 정지로 멈췄으면 정지 버튼을 떼는 순간 다시 충전해야 한다
- **검증:** 시험: 충전 중 시작 버튼을 누른 채 정지 버튼을 눌렀다 떼면 뗀 주기에 relay_a가 1이다. 충전 중이 아닐 때나 기다리는 중(집 전기가 모자라 쉬는 중 포함)에 같은 조작을 하면 0이고 lamp_a가 1이다
- **출처:** REQ-3-A1, REQ-3-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `StoppedA == (StopBtnA and CarA in {'NotReady','Request'} and (pre(StoppedA) or (pre(RelayA) and not OverTripA)))` | 조건부 증명 |

### EVC-026 집 전기가 모자란 뒤 다시 통하기까지 기다리기

**While** `SessionA`가 참인 동안, 제어기는 `ShortA`이면 `HoldCountA`를 100으로 하고, 아니면 직전 값보다 1 작게(최소 0) 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 여유가 6A 근처에서 오르내릴 때 릴레이가 1초에 몇 번씩 붙었다 떨어지면 릴레이와 차가 상한다
- **검증:** 시험: 충전 중 여유가 6A보다 작아졌다가 다시 6A 이상이 되면, 6A 이상인 첫 주기부터 세어 99번째 주기까지 relay_a가 0이고 lamp_a가 4이며 100번째 주기에 버튼을 누르지 않아도 relay_a가 1이다. 그 사이 한 주기라도 6A보다 작아지면 처음부터 다시 센다
- **출처:** REQ-9, REQ-9-A1, REQ-6-A3, REQ-10

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SessionA` | `HoldCountA == (100 if ShortA else max(pre(HoldCountA) - 1, 0))` | 조건부 증명 |

### EVC-027 신청이 없으면 남은 기다림 지우기

**While** `SessionA`가 거짓인 동안, 제어기는 `HoldCountA`를 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 사람이 새로 시작할 때 집에 여유가 있으면 바로 충전해야 한다
- **검증:** 시험: 충전 중 여유가 모자라 쉬다가 여유가 돌아온 지 3초 만에 정지 버튼을 눌렀다 떼고 시작 버튼을 새로 누르면 그 주기에 relay_a가 1이다
- **출처:** REQ-10

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not SessionA` | `HoldCountA == 0` | 조건부 증명 |

### EVC-028 마지막 정상 집 전류 기억

제어기는 `HomeBad`가 아니면 `LastLoad`를 그 `주기`의 `HomeLoad`와 같게 하고, `HomeBad`이면 직전 값을 유지해야 한다

- **분류:** 안전 · 필수 · EARS 상시
- **근거:** 센서가 잠깐 이상한 동안 마지막 정상값으로 계속 충전한다
- **검증:** 시험: home_load_da가 200, -1, 1001, 250으로 이어지면 200, 200, 200, 250이다
- **출처:** REQ-6, REQ-6-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `LastLoad == (pre(LastLoad) if HomeBad else HomeLoad)` | 조건부 증명 |

### EVC-029 정상값이 없는 주기 세기

제어기는 `HomeBad`이면 `BadCount`를 직전 값보다 1 크게(최대 601) 하고, 아니면 0으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상시
- **근거:** 마지막 정상값을 믿는 시간을 60초로 제한한다. 켜질 때 601에서 시작하므로 정상값이 한 번도 없었으면 충전하지 않는다
- **검증:** 시험: 켠 뒤 범위 밖의 값만 들어오면 601에 머문다. 정상값이 들어온 주기에 0이고 그 뒤 범위 밖의 값이 이어지면 주기마다 1씩 늘어 601에서 멈춘다
- **출처:** REQ-6-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `BadCount == (min(pre(BadCount) + 1, 601) if HomeBad else 0)` | 조건부 증명 |

### EVC-030 가장 최근 쉼부터 지난 시간 세기

제어기는 `CarA`가 NoCar이면 `RestAge1A`를 36001로, `CarA`가 NoCar가 아니고 `LackRestA`이면 0으로, 둘 다 아니면 직전 값보다 1 크게(최대 36001) 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 쉬기 시작한 지 5분이 지났는지와 최근 1시간 안에 몇 번 쉬었는지를 안다
- **검증:** 시험: 충전 중 여유가 6A보다 작아진 주기에 0이고 그 뒤 주기마다 1씩 는다. 센서의 정상값이 60초 넘게 없어 끊긴 주기에는 0이 되지 않고 1 는다. car_a가 0이 된 주기에 36001이다
- **출처:** REQ-9-A3, REQ-9-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `RestAge1A == (36001 if CarA == 'NoCar' else 0 if LackRestA else min(pre(RestAge1A) + 1, 36001))` | 조건부 증명 |

### EVC-031 그 앞 번 쉼부터 지난 시간 세기

제어기는 `CarA`가 NoCar이면 `RestAge2A`를 36001로, `CarA`가 NoCar가 아니고 `LackRestA`이면 `RestAge1A`의 직전 값보다 1 크게(최대 36001), 둘 다 아니면 `RestAge2A`의 직전 값보다 1 크게(최대 36001) 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 새로 쉴 때 두 번 앞의 쉼이 1시간 안이었는지 안다
- **검증:** 시험: 첫 번째 쉼에서 1000주기 뒤 두 번째로 쉬기 시작한 주기에 1000이다. car_a가 0이 된 주기에 36001이다
- **출처:** REQ-9-A3, REQ-9-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `RestAge2A == (36001 if CarA == 'NoCar' else min(pre(RestAge1A) + 1, 36001) if LackRestA else min(pre(RestAge2A) + 1, 36001))` | 조건부 증명 |

### EVC-032 1시간 안에 세 번째 쉼이면 길게 쉬기

제어기는 `CarA`가 NoCar이면 `LongRestA`를 거짓으로, `CarA`가 NoCar가 아니고 `LackRestA`이면 `RestAge2A`의 직전 값이 36000보다 작을 때 참으로 아닐 때 거짓으로 하고, 둘 다 아니면 직전 값을 유지해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 짧은 쉼이 되풀이되면 5분은 쉬게 해 릴레이가 자주 붙었다 떨어지지 않게 한다
- **검증:** 시험: 같은 차가 1분 간격으로 세 번 쉬면 세 번째에는 여유가 바로 돌아와도 쉬기 시작한 지 2999주기까지 relay_a가 0이고 lamp_a가 4이며 3000주기에 1이다. 첫 번째 쉼에서 36001주기 뒤에 세 번째로 쉬면 여유가 10초 이어진 때 1이다. 두 번 쉰 뒤 차를 뽑았다 꽂고 쉬면 10초만 기다린다. 두 번 쉰 뒤 세 번째가 센서 때문이면 정상값이 돌아오고 여유가 10초 이어진 때 1이고, 그다음 여유가 모자라 쉬면 그것이 세 번째이다
- **출처:** REQ-9-A3, REQ-9-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(LongRestA, CarA != 'NoCar' and (pre(RestAge2A) < 36000 if LackRestA else pre(LongRestA)))` | 조건부 증명 |

### EVC-033 충전하다가 쉬는 중 기억

**While** `SessionA`가 참이고 `RelayA`가 거짓인 동안, 제어기는 `RestStartA`이거나 `PausedA`의 직전 값이 참이면 `PausedA`를 참으로, 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 충전하다가 쉬는 중이면 차가 준비 안 됨이 되어도 시간 제한 없이 신청을 살려 둔다
- **검증:** 시험: 충전 중 여유가 6A보다 작아진 주기부터 다시 relay_a가 1이 되기 직전까지 참이다. 시작할 때부터 여유가 모자라 기다리는 중에는 거짓이다
- **출처:** REQ-9, REQ-9-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SessionA and not RelayA` | `iff(PausedA, RestStartA or pre(PausedA))` | 조건부 증명 |

### EVC-034 쉬는 중이 아니면 지우기

**While** `SessionA`가 거짓이거나 `RelayA`가 참인 동안, 제어기는 `PausedA`를 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 다시 충전하거나 신청이 끝나면 쉬는 것도 끝난다
- **검증:** 시험: 쉬다가 relay_a가 1이 되거나 정지 버튼을 누른 주기에 거짓이다
- **출처:** REQ-9-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not SessionA or RelayA` | `not PausedA` | 조건부 증명 |

### EVC-035 충전 중 쓸 수 있는 집 여유

**While** `RelayA`가 참인 동안, 제어기는 `RelayA`의 직전 값이 거짓이면 `RoomA`를 `HomeLimit`에서 `LastLoad`를 뺀 값과 같게 하고, 참이면 그 값과 `RoomA`의 직전 값보다 0.1A(값 1) 큰 값 가운데 작은 쪽과 같게 해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 여유가 줄면 바로 줄여 한도를 지키고, 충전 중에 여유가 늘면 1초에 1.0A씩 올린다
- **검증:** 시험: 한도 40.0A, 케이블 32.0A에서 20.0A로 충전 중 home_load_da가 200에서 100이 되면 offer_a_da가 그 주기에 201이고 주기마다 1씩 늘어 100번째 주기에 300이 되고 더 늘지 않는다. 오르는 중이라도 home_load_da가 250이 된 주기에는 바로 150이 된다
- **출처:** REQ-6, REQ-6-A3, REQ-7, REQ-7-A1, REQ-8

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RelayA` | `RoomA == (min(HomeLimit - LastLoad, pre(RoomA) + 1) if pre(RelayA) else HomeLimit - LastLoad)` | 조건부 증명 |

### EVC-036 끊긴 동안 집 여유 기억 지우기

**While** `RelayA`가 거짓인 동안, 제어기는 `RoomA`를 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 다시 붙을 때는 그때의 여유로 새로 시작한다
- **검증:** 시험: relay_a가 0인 주기에 0이고, 다시 붙은 주기에 offer_a_da가 케이블 값과 집 여유 가운데 작은 쪽과 바로 같아진다
- **출처:** REQ-7

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not RelayA` | `RoomA == 0` | 조건부 증명 |

## 증명된 성질

| ID | 성질 | 식 | 판정 |
|---|---|---|---|
| EVC-P1 | 직전 주기에 정지 버튼이 눌려 있었고 이번 주기에 시작 버튼이 눌려 있지 않으면 전기가 통하지 않는다 | `implies(pre(StopBtnA) and not StartBtnA, not RelayA)` | 증명됨 (2단계 귀납) |
| EVC-P2 | 정지 버튼이 눌려 있으면 전기가 통하지 않고 차에 내주는 전류도 0이다 | `implies(StopBtnA, not RelayA and OfferA == 0)` | 증명됨 (1단계 귀납) |
| EVC-P3 | 전기가 새로 통하기 시작하는 것은 차가 충전을 요구하고 있고 이번 주기에 시작했거나 직전 주기에 신청이 살아 있었고 차가 준비되기를 60초(600주기) 넘게 기다리지 않았을 때뿐이다 | `implies(RelayA and not pre(RelayA), CarA == 'Request' and (StartPressA or (pre(SessionA) and WaitCountA <= 600)))` | 증명됨 (1단계 귀납) |
| EVC-P4 | 차에 내주는 전류는 언제나 케이블이 버티는 전류를 넘지 않는다 | `OfferA <= CableA` | 증명됨 (1단계 귀납) |
| EVC-P5 | 직전 주기에 전기가 통하고 있었고 그때까지 과전류가 50주기 이상 이어졌는데 이번 주기의 측정 전류도 직전 주기에 내준 전류보다 1.0A 넘게 많으면 이번 주기에 전기가 통하지 않는다 | `implies(pre(RelayA) and pre(OverCountA) >= 50 and MeasA > pre(OfferA) + 10, not RelayA)` | 증명됨 (1단계 귀납) |
| EVC-P6 | 차에 내주는 전류는 0이거나 6A(값 60) 이상이다 | `OfferA == 0 or OfferA >= 60` | 증명됨 (1단계 귀납) |
| EVC-P7 | 차가 다 찼다고 하면 전기가 통하지 않으며 완료 표시는 차가 다 찼다고 할 때만 나오고 그때는 언제나 나온다 | `implies(CarA == 'Full', not RelayA) and iff(LampA == 'Done', CarA == 'Full')` | 증명됨 (1단계 귀납) |
| EVC-P8 | 차가 충전을 요구하고 집 전류 센서가 정상이며 집 여유가 6A 이상이고 집 전기가 모자란 뒤의 10초 기다림이 남아 있지 않고 길게 쉬는 중(RestBlockA)도 과전류로 끊는 때도 아니면 시작한 주기에 전기가 통하고 내주는 전류가 0보다 크다 | `implies(StartPressA and CarA == 'Request' and HomeLoad >= 0 and HomeLoad <= 1000 and HomeLimit - HomeLoad >= 60 and pre(HoldCountA) == 0 and not RestBlockA and not OverTripA, RelayA and OfferA > 0)` | 증명됨 (1단계 귀납) |
| EVC-P9 | 전기가 통하다가 끊긴 주기에 집 전기가 모자라지도 않고(ShortA가 아니고) 새로 시작하지도 않았으면 충전 신청이 남아 있지 않다 | `implies(pre(RelayA) and not RelayA and not ShortA and not StartPressA, not SessionA)` | 증명됨 (2단계 귀납) |
| EVC-P10 | 직전 주기부터 눌려 있던 시작 버튼이고 직전 주기에 살아 있던 충전 신청이 없으면 전기가 새로 통하는 것은 충전 중에 정지로 멈췄다가 정지 버튼을 뗀 때뿐이다 | `implies(RelayA and not pre(RelayA) and pre(StartHeldA) and not pre(SessionA), pre(StoppedA) and not StopBtnA)` | 증명됨 (1단계 귀납) |
| EVC-P11 | 집 전류 센서가 정상일 때 차에 전류를 내주면 다른 전기 제품의 전류와 차에 내준 전류의 합이 집 전체 한도를 넘지 않는다 | `implies(OfferA > 0 and HomeLoad >= 0 and HomeLoad <= 1000, HomeLoad + OfferA <= HomeLimit)` | 증명됨 (1단계 귀납) |
| EVC-P17 | 차에 전류를 내줄 때는 언제나 센서의 마지막 정상값이 60초(600주기) 안에 들어온 것이고 그 값과 차에 내준 전류의 합이 집 전체 한도를 넘지 않는다 | `implies(OfferA > 0, BadCount <= 600 and LastLoad + OfferA <= HomeLimit)` | 증명됨 (1단계 귀납) |
| EVC-P13 | 전기가 통하는 동안 차에 내주는 전류는 케이블이 버티는 값이거나 마지막 정상 집 전류와 합쳐 집 전체 한도를 꽉 채우는 값이거나 직전 주기에도 전기가 통했고 그때 쓸 수 있던 집 여유(RoomA)보다 0.1A 올린 값이다 | `implies(RelayA, OfferA == CableA or LastLoad + OfferA == HomeLimit or (pre(RelayA) and OfferA == pre(RoomA) + 1))` | 증명됨 (1단계 귀납) |
| EVC-P14 | 충전 중이던 차가 계속 충전을 요구하고 정지 버튼이 눌리지 않았고 집 전류 센서가 정상이며 집 여유가 6A 이상이고 과전류로 끊는 때가 아니면 전기가 계속 통한다 | `implies(pre(RelayA) and CarA == 'Request' and not StopBtnA and HomeLoad >= 0 and HomeLoad <= 1000 and HomeLimit - HomeLoad >= 60 and not OverTripA, RelayA)` | 증명됨 (2단계 귀납) |
| EVC-P15 | 직전 주기에 신청이 살아 있었고 차가 직전 주기에도 이번 주기에도 충전을 요구하면 정지 버튼이나 과전류로 끊는 때가 아닌 한 신청이 계속 살아 있다 | `implies(pre(SessionA) and pre(CarA) == 'Request' and CarA == 'Request' and not StopBtnA and not OverTripA, SessionA)` | 증명됨 (1단계 귀납) |
| EVC-P16 | 신청이 살아 있고 전기가 통하지 않던 중에 차가 충전을 요구하고 집 전류 센서가 정상이며 집 여유가 6A 이상인데도 전기가 통하지 않으면 10초 기다림의 남은 주기가 직전 주기보다 줄어들거나 길게 쉬는 중(RestBlockA)이다 | `implies(pre(SessionA) and not pre(RelayA) and SessionA and CarA == 'Request' and HomeLoad >= 0 and HomeLoad <= 1000 and HomeLimit - HomeLoad >= 60 and not RelayA, HoldCountA < pre(HoldCountA) or RestBlockA)` | 증명됨 (1단계 귀납) |
| EVC-P18 | 직전 주기에 충전하다가 쉬는 중이었고 차가 꽂혀 있으며 다 차지 않았고 정지 버튼이 눌리지 않았으면 차가 준비되었든 아니든 신청이 계속 살아 있다 | `implies(pre(PausedA) and CarA in {'NotReady','Request'} and not StopBtnA, SessionA)` | 증명됨 (2단계 귀납) |

## 상황 예

솔버가 조건마다 경계의 안팎에서 고른 예이고, 마지막 칸은 사람이 확인했는지입니다. 빌드할 때마다 계약이 지금도 같은 결과를 내는지 다시 증명합니다.

| ID | 상황 | 결과 | 사람 확인 |
|---|---|---|---|
| EVC-CON-S101 | 충전 중에 정지 버튼과 시작 버튼을 함께 새로 누름 → 바로 끊기고 표시등은 차가 꽂혀 있음 (`CarA`=Request, `StartBtnA`=참, `StopBtnA`=참, `pre(StartHeldA)`=거짓, `pre(SessionA)`=참, `pre(RelayA)`=참) | `RelayA`=거짓, `OfferA`=0, `LampA`=Plugged | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S102 | 시작 버튼을 계속 누른 채 정지로 멈췄다가 정지 버튼을 뗌. 케이블은 16A이고 집 여유는 60A(한도 100A, 다른 제품 40A)이며 길게 쉬는 중이 아니고 차는 계속 충전을 요구함 → 떼는 순간 16A로 다시 충전 (`CarA`=Request, `StartBtnA`=참, `StopBtnA`=거짓, `CableA`=160, `HomeLimit`=1000, `HomeLoad`=400, `pre(StopBtnA)`=참, `pre(StartHeldA)`=참, `pre(RelayA)`=거짓, `pre(StoppedA)`=참, `pre(LongRestA)`=거짓) | `RelayA`=참, `OfferA`=160, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S103 | 차가 꽂혔지만 아직 준비가 안 됐는데 시작 버튼을 새로 누름 → 전기는 통하지 않고 기다리는 중 표시 (`CarA`=NotReady, `StartBtnA`=참, `StopBtnA`=거짓, `pre(StartHeldA)`=거짓, `pre(RelayA)`=거짓) | `SessionA`=참, `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S104 | 시작 버튼을 누르고 30초 기다린 차가 충전을 요구함. 케이블은 16A이고 집 여유는 60A(한도 100A, 다른 제품 40A)이며 그동안 집 전기가 모자란 적이 없고 버튼은 누르지 않음 → 저절로 16A로 충전 (`CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=160, `HomeLimit`=1000, `HomeLoad`=400, `pre(CarA)`=NotReady, `pre(SessionA)`=참, `pre(RelayA)`=거짓, `pre(WaitCountA)`=299, `pre(HoldCountA)`=0, `pre(LongRestA)`=거짓) | `RelayA`=참, `OfferA`=160, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S105 | 충전 중 차가 준비 안 됨으로 바뀜. 시작 버튼은 누르지 않음 → 끊기고 차가 꽂혀 있음 표시 (`CarA`=NotReady, `StartBtnA`=거짓, `pre(SessionA)`=참, `pre(RelayA)`=참) | `SessionA`=거짓, `RelayA`=거짓, `OfferA`=0, `LampA`=Plugged | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S106 | 완료 표시 중이던 차가 꽂힌 채 다시 충전을 요구함. 시작 버튼은 누르지 않음 → 충전하지 않고 차가 꽂혀 있음 표시 (`CarA`=Request, `StartBtnA`=거짓, `pre(CarA)`=Full, `pre(LampA)`=Done, `pre(SessionA)`=거짓) | `RelayA`=거짓, `OfferA`=0, `LampA`=Plugged | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S107 | 16A를 내주는 중 17.1A가 4.9초(49주기) 이어지다가 16.0A로 내려옴. 집 여유는 60A(한도 100A, 다른 제품 40A)이고 버튼은 누르지 않음 → 계속 충전하고 처음부터 다시 셈 (`CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=160, `HomeLimit`=1000, `HomeLoad`=400, `MeasA`=160, `pre(OfferA)`=160, `pre(OverCountA)`=49, `pre(RelayA)`=참, `pre(SessionA)`=참, `pre(RoomA)`=600) | `OverCountA`=0, `RelayA`=참, `OfferA`=160, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S108 | 과전류로 막 끊긴 다음 주기에 시작 버튼을 새로 누름. 케이블은 16A이고 집 여유는 60A(한도 100A, 다른 제품 40A)이며 길게 쉬는 중이 아니고 차가 충전을 요구함 → 쉬는 시간 없이 바로 다시 충전 (`CarA`=Request, `StartBtnA`=참, `StopBtnA`=거짓, `CableA`=160, `HomeLimit`=1000, `HomeLoad`=400, `pre(StartHeldA)`=거짓, `pre(OverCountA)`=51, `pre(SessionA)`=거짓, `pre(RelayA)`=거짓, `pre(LongRestA)`=거짓) | `RelayA`=참, `OfferA`=160, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S109 | 차를 꽂자마자 다 찼다고 함. 충전한 적 없음 → 전기는 통하지 않고 완료 표시 (`CarA`=Full, `pre(CarA)`=NoCar, `pre(RelayA)`=거짓) | `RelayA`=거짓, `OfferA`=0, `LampA`=Done | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S110 | 16A를 내주는 중 측정 전류가 정확히 17.0A → 과전류로 세지 않음 (`MeasA`=170, `pre(OfferA)`=160, `pre(RelayA)`=참) | `OverCountA`=0 | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S111 | 16A를 내주는 중 17.1A가 50주기(5.0초)째 이어짐. 집 여유는 60A(한도 100A, 다른 제품 40A)이고 차는 계속 충전을 요구하고 버튼은 누르지 않음 → 아직 끊지 않음 (`CableA`=160, `CarA`=Request, `HomeLimit`=1000, `HomeLoad`=400, `MeasA`=171, `StartBtnA`=거짓, `StopBtnA`=거짓, `pre(OfferA)`=160, `pre(OverCountA)`=49, `pre(RelayA)`=참, `pre(SessionA)`=참) | `LampA`=Charging, `OverCountA`=50, `RelayA`=참 | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S112 | 16A를 내주는 중 17.1A가 51주기(5.1초)째 이어짐. 차는 계속 충전을 요구함 → 끊기고 차가 꽂혀 있음 표시 (`CarA`=Request, `MeasA`=171, `pre(OfferA)`=160, `pre(OverCountA)`=50, `pre(RelayA)`=참, `pre(SessionA)`=참) | `LampA`=Plugged, `OfferA`=0, `OverCountA`=51, `RelayA`=거짓 | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S113 | 충전한 적 없이 직전 주기까지 준비 안 됨이던 차가 시작한 지 60.1초가 지난 주기에 충전을 요구함. 버튼은 누르지 않음 → 취소되어 충전하지 않고 차가 꽂혀 있음 표시 (`CarA`=Request, `StartBtnA`=거짓, `pre(CarA)`=NotReady, `pre(RelayA)`=거짓, `pre(SessionA)`=참, `pre(PausedA)`=거짓, `pre(WaitCountA)`=600) | `LampA`=Plugged, `OfferA`=0, `RelayA`=거짓, `SessionA`=거짓 | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S115 | 전원을 켠 첫 주기에 시작 버튼이 이미 눌려 있고 차가 충전을 요구함 → 충전하지 않고 차가 꽂혀 있음 표시 (`CarA`=Request, `StartBtnA`=참, `StopBtnA`=거짓, `pre(RelayA)`=거짓, `pre(SessionA)`=거짓, `pre(StartHeldA)`=참, `pre(StoppedA)`=거짓) | `LampA`=Plugged, `OfferA`=0, `RelayA`=거짓 | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S118 | 집 한도 40A에서 충전 중 다른 전기 제품이 34.0A를 써서 여유가 정확히 6A → 6A로 줄여 계속 충전 (`CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=320, `HomeLimit`=400, `pre(RelayA)`=참, `pre(SessionA)`=참, `pre(OverCountA)`=0, `HomeLoad`=340, `MeasA`=60, `pre(OfferA)`=60, `pre(RoomA)`=60) | `RelayA`=참, `OfferA`=60, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S120 | 집 한도 40A에서 다른 전기 제품이 35A를 쓰는데 시작 버튼을 새로 누름. 차는 충전을 요구함 → 신청만 받고 기다리는 중 표시 (`CarA`=Request, `StartBtnA`=참, `StopBtnA`=거짓, `HomeLimit`=400, `HomeLoad`=350, `pre(StartHeldA)`=거짓, `pre(SessionA)`=거짓, `pre(RelayA)`=거짓) | `SessionA`=참, `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S121 | 집 전기가 모자라 쉬던 중 여유가 돌아온 지 5초째. 한도 40A이고 다른 전기 제품은 10A이며 차는 충전을 요구함 → 아직 기다림 (`CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=320, `HomeLimit`=400, `pre(CarA)`=Request, `pre(RelayA)`=거짓, `pre(SessionA)`=참, `pre(PausedA)`=참, `HomeLoad`=100, `pre(HoldCountA)`=51) | `SessionA`=참, `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S122 | 집 전기가 모자라 쉬던 중 여유가 돌아온 지 10초째이고 1시간 안에 세 번째 쉼이 아님. 한도 40A이고 다른 전기 제품은 10A이며 버튼은 누르지 않음 → 저절로 30A로 이어서 충전 (`CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=320, `HomeLimit`=400, `pre(CarA)`=Request, `pre(RelayA)`=거짓, `pre(SessionA)`=참, `pre(PausedA)`=참, `HomeLoad`=100, `pre(HoldCountA)`=1, `pre(LongRestA)`=거짓) | `RelayA`=참, `OfferA`=300, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S123 | 한도 40A에서 20A로 충전 중 집 전류 센서가 처음으로 범위를 벗어난 값(-0.1A)을 줌. 마지막 정상값은 20A → 끊지 않고 마지막 정상값으로 20A를 계속 내줌 (`CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=320, `HomeLimit`=400, `pre(RelayA)`=참, `pre(SessionA)`=참, `pre(OverCountA)`=0, `HomeLoad`=-1, `MeasA`=200, `pre(OfferA)`=200, `pre(LastLoad)`=200, `pre(BadCount)`=0, `pre(RoomA)`=200) | `RelayA`=참, `OfferA`=200, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S124 | 충전하다가 집 전기가 모자라 쉬는 중에 차가 준비 안 됨으로 바뀜. 버튼은 누르지 않음 → 신청을 살려 두고 기다리는 중 표시 (`CarA`=NotReady, `StartBtnA`=거짓, `StopBtnA`=거짓, `pre(CarA)`=Request, `pre(SessionA)`=참, `pre(RelayA)`=거짓, `pre(PausedA)`=참) | `SessionA`=참, `PausedA`=참, `RelayA`=거짓, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S117 | 집 한도 40A에서 케이블 32A로 32A를 쓰며 충전 중 다른 전기 제품이 8A에서 20A로 늚 → 끊지 않고 그 주기에 20A로 줄임 (`CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=320, `HomeLimit`=400, `pre(RelayA)`=참, `pre(SessionA)`=참, `pre(OverCountA)`=0, `HomeLoad`=200, `pre(HomeLoad)`=80, `MeasA`=320, `pre(OfferA)`=320, `pre(RoomA)`=320) | `RelayA`=참, `OfferA`=200, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S119 | 집 한도 40A에서 충전 중 다른 전기 제품이 34.1A를 써서 여유가 5.9A → 바로 끊고 신청을 살려 둔 채 기다리는 중 표시 (`CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=320, `HomeLimit`=400, `pre(RelayA)`=참, `pre(SessionA)`=참, `pre(OverCountA)`=0, `HomeLoad`=341, `MeasA`=60, `pre(OfferA)`=60, `pre(RoomA)`=60) | `SessionA`=참, `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S125 | 집 한도 40A에서 다른 전기 제품이 20A이고 차에 20A를 내주는데 차가 20.5A를 씀 → 과전류로 세지 않고 20A로 계속 충전 (`CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=320, `HomeLimit`=400, `pre(RelayA)`=참, `pre(SessionA)`=참, `HomeLoad`=200, `MeasA`=205, `pre(OfferA)`=200, `pre(RoomA)`=200) | `OverCountA`=0, `RelayA`=참, `OfferA`=200, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S126 | 한도 40A에서 20A로 충전 중 다른 전기 제품이 20A에서 10A로 줆 → 그 주기에 20.1A로 올림 (1초에 1.0A씩 올라 10초 뒤 30A) (`CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=320, `HomeLimit`=400, `pre(RelayA)`=참, `pre(SessionA)`=참, `pre(OverCountA)`=0, `HomeLoad`=100, `MeasA`=200, `pre(OfferA)`=200, `pre(RoomA)`=200) | `RelayA`=참, `OfferA`=201 | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S127 | 충전 중 센서의 정상값이 60.1초째 없음 → 끊고 신청을 살려 둔 채 기다리는 중 표시 (`CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=320, `HomeLimit`=400, `pre(RelayA)`=참, `pre(SessionA)`=참, `pre(OverCountA)`=0, `HomeLoad`=-1, `MeasA`=200, `pre(OfferA)`=200, `pre(BadCount)`=600, `pre(RoomA)`=200) | `SessionA`=참, `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S128 | 켜진 뒤 센서의 정상값이 한 번도 없었는데 시작 버튼을 새로 누름. 차는 충전을 요구함 → 충전하지 않고 기다리는 중 표시 (`CarA`=Request, `StartBtnA`=참, `StopBtnA`=거짓, `HomeLoad`=-1, `pre(StartHeldA)`=거짓, `pre(SessionA)`=거짓, `pre(RelayA)`=거짓, `pre(BadCount)`=601) | `SessionA`=참, `RelayA`=거짓, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S129 | 센서가 30초째 이상하고 마지막 정상값은 10A, 한도는 40A인데 시작 버튼을 새로 누름. 케이블은 32A이고 차는 충전을 요구하며 길게 쉬는 중이 아님 → 마지막 정상값을 믿고 30A로 충전 (`CarA`=Request, `StartBtnA`=참, `StopBtnA`=거짓, `CableA`=320, `HomeLimit`=400, `HomeLoad`=-1, `pre(LastLoad)`=100, `pre(BadCount)`=299, `pre(StartHeldA)`=거짓, `pre(SessionA)`=거짓, `pre(RelayA)`=거짓, `pre(LongRestA)`=거짓) | `RelayA`=참, `OfferA`=300, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S130 | 50분 전과 20분 전에 쉬었던 차가 충전 중 집 전기가 모자라 다시 쉼 → 세 번째이므로 5분은 쉼 (`CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=320, `HomeLimit`=400, `pre(RelayA)`=참, `pre(SessionA)`=참, `pre(OverCountA)`=0, `HomeLoad`=341, `MeasA`=60, `pre(OfferA)`=60, `pre(RestAge1A)`=11999, `pre(RestAge2A)`=29999, `pre(RoomA)`=60) | `LongRestA`=참, `RestAge1A`=0, `RelayA`=거짓, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S131 | 1시간 안에 세 번째로 쉬기 시작한 지 4분 59.9초. 여유는 오래전에 돌아왔고 차는 충전을 요구함 → 아직 기다림 (`CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=320, `HomeLimit`=400, `pre(CarA)`=Request, `pre(RelayA)`=거짓, `pre(SessionA)`=참, `pre(PausedA)`=참, `HomeLoad`=100, `pre(HoldCountA)`=0, `pre(LongRestA)`=참, `pre(RestAge1A)`=2998) | `SessionA`=참, `RelayA`=거짓, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S132 | 1시간 안에 세 번째로 쉬기 시작한 지 5분. 한도 40A이고 다른 전기 제품은 10A이며 여유가 돌아온 지 10초가 넘었고 차는 충전을 요구함 → 저절로 30A로 충전 (`CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=320, `HomeLimit`=400, `pre(CarA)`=Request, `pre(RelayA)`=거짓, `pre(SessionA)`=참, `pre(PausedA)`=참, `HomeLoad`=100, `pre(HoldCountA)`=0, `pre(LongRestA)`=참, `pre(RestAge1A)`=2999) | `RelayA`=참, `OfferA`=300, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S133 | 1시간 안에 세 번째로 쉬기 시작한 지 2분에 사람이 정지했다가 시작 버튼을 새로 누름. 차는 충전을 요구함 → 5분이 될 때까지 기다리는 중 표시 (`CarA`=Request, `StartBtnA`=참, `StopBtnA`=거짓, `pre(StartHeldA)`=거짓, `pre(SessionA)`=거짓, `pre(RelayA)`=거짓, `pre(LongRestA)`=참, `pre(RestAge1A)`=1199) | `SessionA`=참, `RelayA`=거짓, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |

사람이 보지 않고 자동 보관한 상황 42개는 `situations/EVC-CON.yaml`에 있습니다. 결과가 바뀌면 빌드가 알려 줍니다.

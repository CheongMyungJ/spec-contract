<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# EVC-CONB 커넥터 B 충전 제어

커넥터 B는 커넥터 A와 똑같이 움직인다. 이 문서는 EVC-CON의 A와 B를 서로 바꾼 것이고 요구사항 번호는 100을 더한 것이다(EVC-010은 EVC-110). 다른 점은 하나뿐이다. 둘 다 전기가 통하지 않던 때 함께 붙을 차례가 되면 언제나 A가 먼저이고 B가 두 번째이다(MayRunA와 MayRunB의 정의). 두 커넥터가 함께 쓰는 값은 EVC-CON에만 있다. LastLoad(EVC-028), BadCount(EVC-029), Both(EVC-038과 EVC-039), LimitUse(EVC-040), JoinWait(EVC-041)이다. 그래서 EVC-128, EVC-129, EVC-138, EVC-139, EVC-140, EVC-141은 없다. EVC-108, EVC-109, EVC-124, EVC-125도 A에 없는 번호이므로 없다. 계산 순서는 EVC-CON에 있다.

상태: active · 요구사항 32개 · 계약이 있는 요구사항 32개

## 요구사항

### EVC-101 커넥터 B 시작 버튼 상태 기억

제어기는 매 `주기`에 `StartHeldB`를 그 `주기`의 `StartBtnB`와 같은 값으로 두어야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 누르고 있는 동안이 아니라 새로 누르는 순간을 시작으로 본다. 전원이 들어올 때 이미 눌려 있던 것은 뗐다 다시 눌러야 시작이다
- **검증:** 시험: 시작 버튼을 누른 채 전원을 켜면 충전이 시작되지 않고, 그대로 정지 버튼을 눌렀다 떼도 시작되지 않으며, 시작 버튼을 뗐다 다시 누르면 시작된다
- **출처:** REQ-11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `StartHeldB == StartBtnB` | 증명됨 |

### EVC-102 커넥터 B 시작하면 충전 신청 받기

**While** `CarB`가 NotReady이거나 Request이고 `OverTripB`가 아니고 `RestCancelB`가 아닌 동안, **When** `StartPressB`가 일어나면, 제어기는 같은 `주기`에 `SessionB`를 참으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 차를 꽂고 시작 버튼을 누르면 충전이 시작되어야 하고, 차가 준비되기 전이나 집 전기가 모자랄 때 누른 것도 기억해야 한다
- **검증:** 시험: 집 여유가 6A 이상이고 car_b가 2일 때 시작하면 같은 주기에 relay_b가 1이다. car_b가 1이거나 집 여유가 6A보다 작을 때 시작하면 같은 주기에 relay_b가 0이고 lamp_b가 4이다
- **출처:** REQ-11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `StartPressB and CarB in {'NotReady','Request'} and not OverTripB and not RestCancelB` | `SessionB` | 증명됨 |

### EVC-103 커넥터 B 정지 버튼으로 충전 끊기

**If** `StopBtnB`가 참이면, 제어기는 같은 `주기`에 `SessionB`를 거짓으로 하고 `RelayB`를 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 이상 상황
- **근거:** 누가 누르든, 어떤 상태이든 바로 끊겨야 한다. 신청도 지워야 버튼을 뗀 뒤 저절로 다시 붙지 않는다
- **검증:** 시험: 모든 차 상태와 시작 버튼 상태에서 stop_btn_b가 1인 그 ctrl_step 호출의 relay_b가 0이다. 정지 버튼을 뗀 뒤에는 시작 버튼이 눌려 있지 않으면 계속 0이다
- **출처:** REQ-11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `StopBtnB` | `not SessionB and not RelayB` | 증명됨 |

### EVC-104 커넥터 B 다 찬 차의 충전 신청 끝내기

**When** `CarB`가 Full이면, 제어기는 같은 `주기`에 `SessionB`를 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 차가 다 찼다고 하면 충전을 끊고, 다시 요구해도 저절로 충전하지 않는다
- **검증:** 시험: 충전 중 car_b가 3이 된 주기에 relay_b가 0이고, 그 뒤 car_b가 2로 바뀌어도 새로 시작하기 전에는 0이다
- **출처:** REQ-11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CarB == 'Full'` | `not SessionB` | 증명됨 |

### EVC-105 커넥터 B 차를 뽑으면 충전 신청 끝내기

**When** `CarB`가 NoCar이면, 제어기는 같은 `주기`에 `SessionB`를 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 이벤트
- **근거:** 앞 차의 신청으로 다음 차가 충전되거나 빈 커넥터에 전기가 통하지 않게 한다
- **검증:** 시험: 충전 중이나 기다리는 중에 car_b가 0이 된 주기에 relay_b가 0이고, 다시 2가 되어도 새로 시작하기 전에는 0이다
- **출처:** REQ-11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CarB == 'NoCar'` | `not SessionB` | 증명됨 |

### EVC-106 커넥터 B 과전류가 이어진 주기 세기

제어기는 `OverB`이면 `OverCountB`를 직전 값보다 1 크게(최대 51) 하고, 아니면 0으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상시
- **근거:** 내준 전류보다 많이 쓰는 차가 있으면 알려 주는 값만으로는 케이블과 집 전체 한도를 지킬 수 없다
- **검증:** 시험: 16A를 내주는 중에 측정값이 17.0A이면 0에 머물고, 17.1A이면 주기마다 1씩 늘며, 한 주기라도 17.0A 이하가 되면 0이 된다
- **출처:** REQ-11, REQ-4-A1, REQ-6-A11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `OverCountB == (min(pre(OverCountB) + 1, 51) if OverB else 0)` | 증명됨 |

### EVC-107 커넥터 B 과전류이면 충전 끊기

**If** `OverCountB`가 50보다 크거나 `HomeOverB`이면, 제어기는 같은 `주기`에 `SessionB`를 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 이상 상황
- **근거:** 과전류가 이어지면 케이블이 과열되거나 집 전체 한도를 넘은 채로 남을 수 있다. 두 대가 함께 충전하는데 줄이는 중도 아닌 차가 집 한도를 넘기면 차단기가 떨어지기 전에 바로 끊는다. 신청을 지우므로 새로 시작해야 다시 충전한다
- **검증:** 시험: 집 여유가 충분할 때 16A를 내주는 중에 측정값 17.1A가 50주기 이어지면 relay_b가 계속 1이고, 51번째 주기에 0이다. 그다음 주기에 새로 시작하면 바로 1이다. 한도 40.0A에서 32.0A로 충전 중 home_load_da가 200이 되었는데 meas_b_da가 320에 머물면 줄인 주기 다음부터 세어 51번째 주기에 0이고, meas_b_da가 205나 210에 머물면 계속 1이다. 한도 40.0A, home_load_da 320에서 둘이 40씩 5초 넘게 그대로 충전하던 중 meas_b_da가 60, meas_a_da가 40이 되면(집 전체 42.0A) 그 주기에 relay_b가 0이고 lamp_b가 1이며 relay_a는 계속 1이다. 같은 때 meas_a_da가 20이면(집 전체 40.0A) 51번째 주기에 0이다. 둘로 나누느라 40으로 낮춘 지 1초 된 때라면 그 주기에는 relay_b가 1이다. 한도 40.0A, home_load_da 200에서 B가 혼자 200으로 충전 중 meas_b_da가 211이 이어지면(집 전체 41.1A) 50주기까지 relay_b가 1이고 51번째 주기에 0이다
- **출처:** REQ-11, REQ-6-A13, REQ-6-A14, REQ-6-A15

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `OverCountB > 50 or HomeOverB` | `not SessionB` | 증명됨 |

### EVC-110 커넥터 B 전원 릴레이 붙이기

**While** `ReadyB`이고 `MayRunB`인 동안, 제어기는 `RelayB`를 참으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 신청이 있고 차가 충전을 요구하고 집에 6A 이상 여유가 있고 자기 기다림이 끝났으면 전기가 통해야 한다. 이미 충전 중인 쪽은 옆에 차가 와도 끊지 않는다
- **검증:** 시험: 집 여유가 충분하고 혼자일 때, car_b가 2일 때 시작한 주기에 relay_b가 1이다. 기다리는 중에 60초 안에 car_b가 2가 되면 같은 주기에 1이다. 한도 40.0A에서 충전 중에 home_load_da가 340이 되어도(여유 정확히 6.0A) relay_b가 계속 1이고 offer_b_da가 60이다. A가 충전 중일 때 B를 시작하면 시작한 주기에 offer_a_da가 낮아지고 그 주기부터 세어 10주기 뒤에 relay_b가 1이며, 그 전에는 relay_b가 0이고 lamp_b가 4이다. A가 5분 쉬는 중일 때 B를 시작하면 그 주기에 relay_b가 1이다
- **출처:** REQ-11, REQ-14, REQ-12-A1, REQ-12-A2, REQ-14-A1, REQ-14-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `ReadyB and MayRunB` | `RelayB` | 증명됨 |

### EVC-111 커넥터 B 내주는 전류의 크기

**While** `RelayB`가 참인 동안, 제어기는 `OfferB`를 그 `주기`의 `CableB`와, 그 `주기`의 `RoomB` 가운데 작은 쪽과 같게 해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 케이블이 버티는 값과 집 전체 한도를 넘기지 않으면서 가장 빨리 충전한다.
- **검증:** 시험: 집 여유가 충분하면 offer_b_da가 그 주기의 cable_b_da와 같다 (60, 160, 320에서 확인). 케이블 32.0A, 한도 40.0A에서 시작한 주기에 home_load_da가 100이면 300, 80이면 320, 0이면 320, 340이면 60이다. 충전 중 100에서 200이 된 주기에 바로 200이 된다
- **출처:** REQ-11, REQ-12, REQ-13, REQ-12-A1, REQ-6-A11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RelayB` | `OfferB == min(CableB, RoomB)` | 증명됨 |

### EVC-112 커넥터 B 충전 중 전류의 하한

**While** `RelayB`가 참이고 `Split`이 아닌 동안, 제어기는 `OfferB`를 6A(값 60) 이상으로 해야 한다

- **분류:** 제약 · 필수 · EARS 상태
- **근거:** 차들이 6A보다 낮은 전류로는 제대로 충전하지 못한다
- **검증:** 시험: relay_b가 1이고 혼자 충전하는 모든 주기에 offer_b_da가 60 이상이다. 둘이 5.0A씩 충전하다가 A를 정지하면 그 주기에 offer_b_da가 60이다
- **출처:** REQ-11, REQ-5, REQ-12-A1, REQ-12-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RelayB and not Split` | `OfferB >= 60` | 증명됨 |

### EVC-113 커넥터 B 끊긴 동안의 전류

**While** `RelayB`가 거짓인 동안, 제어기는 `OfferB`를 0으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 전기가 통하지 않을 때 차에 전류를 써도 된다고 알리지 않는다
- **검증:** 시험: relay_b가 0인 모든 주기에 offer_b_da가 0이다
- **출처:** REQ-11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not RelayB` | `OfferB == 0` | 증명됨 |

### EVC-114 커넥터 B 완료 표시

**While** `CarB`가 Full인 동안, 제어기는 `LampB`를 Done으로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 충전이 끝났음을 알린다
- **검증:** 시험: car_b가 3인 모든 주기에 lamp_b가 3이고, 3이 아닌 모든 주기에는 3이 아니다
- **출처:** REQ-11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CarB == 'Full'` | `LampB == 'Done'` | 증명됨 |

### EVC-115 커넥터 B 충전 중 표시

**While** `RelayB`가 참인 동안, 제어기는 `LampB`를 Charging으로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 충전이 시작되었음을 알린다
- **검증:** 시험: relay_b가 1인 모든 주기에 lamp_b가 2이다
- **출처:** REQ-11, REQ-12-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RelayB` | `LampB == 'Charging'` | 증명됨 |

### EVC-116 커넥터 B 기다리는 중 표시

**While** `SessionB`가 참이고 `RelayB`가 거짓인 동안, 제어기는 `LampB`를 Waiting으로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 신청은 받았고 차나 집 전기의 여유를 기다리고 있음을 알린다
- **검증:** 시험: car_b가 1일 때 시작한 주기부터 60초까지 lamp_b가 4이고, 60초가 지난 주기에 1이다. 집 전기가 모자라 쉬는 동안과 여유가 돌아온 뒤 다시 충전하기 전까지 lamp_b가 4이다
- **출처:** REQ-11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SessionB and not RelayB` | `LampB == 'Waiting'` | 증명됨 |

### EVC-117 커넥터 B 차가 꽂혀 있음 표시

**While** `CarB`가 NotReady이거나 Request이고 `SessionB`가 거짓인 동안, 제어기는 `LampB`를 Plugged로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 차는 꽂혔지만 충전 신청이 없음을 알린다
- **검증:** 시험: 차를 꽂고 시작하기 전, 정지 버튼이나 과전류로 끊은 뒤, 충전 중 차가 준비 안 됨으로 바뀐 뒤, 완료된 차가 다시 요구할 때, 60초가 지나 취소된 뒤에 lamp_b가 1이다
- **출처:** REQ-11, REQ-12-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CarB in {'NotReady','Request'} and not SessionB` | `LampB == 'Plugged'` | 증명됨 |

### EVC-118 커넥터 B 차가 없을 때 표시등 끄기

**While** `CarB`가 NoCar인 동안, 제어기는 `LampB`를 Dark로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 빈 커넥터임을 알린다
- **검증:** 시험: car_b가 0인 모든 주기에 lamp_b가 0이다
- **출처:** REQ-11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CarB == 'NoCar'` | `LampB == 'Dark'` | 증명됨 |

### EVC-119 커넥터 B 전원 릴레이 떼기

**While** `SessionB`가 거짓이거나 `CarB`가 Request가 아니거나 `HomeShort`이거나 `RestWaitB`이거나 `MayRunB`가 아닌 동안, 제어기는 `RelayB`를 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 신청이 없거나 차가 충전을 요구하지 않으면 전기가 통하면 안 된다. 전원이 들어올 때 신청이 없으므로 정전 뒤에도 저절로 충전하지 않는다. 집 여유가 6A보다 작거나 센서의 정상값이 60초 넘게 없으면 쉰다. 두 대가 함께일 때도 6A보다 작아졌을 때만 쉰다. 두 번째 릴레이는 먼저 차가 전류를 줄일 시간을 준 뒤에 붙여야 한도를 넘지 않는다
- **검증:** 시험: 충전 중 car_b가 1이나 0이나 3이 된 주기에 relay_b가 0이다. 한도 40.0A에서 충전 중 home_load_da가 341이 된 주기에 relay_b가 0이고 offer_b_da가 0이고 lamp_b가 4이다. home_load_da가 200이다가 -1이나 1001처럼 범위를 벗어나면 600주기까지는 relay_b가 1이고 offer_b_da가 200이며 601번째 주기에 relay_b가 0이고 lamp_b가 4이다. 켜진 뒤 범위 안의 값이 한 번도 없었으면 시작해도 relay_b가 0이다. 시작하지 않았으면 전원을 켠 직후를 포함해 car_b가 2여도 0이다. 한도 40.0A에서 둘이 6.0A씩 충전 중 home_load_da가 281이 되면(여유 11.9A) 두 릴레이가 계속 1이고 두 전류가 59이다. 340이면 둘 다 30이고, 341이면 그 주기에 두 릴레이가 0이고 두 표시등이 4이다
- **출처:** REQ-11, REQ-12-A1, REQ-12-A2, REQ-14-A1, REQ-14-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not SessionB or CarB != 'Request' or HomeShort or RestWaitB` | `not RelayB` | 증명됨 |
| C2 | `not MayRunB` | `not RelayB` | 증명됨 |

### EVC-120 커넥터 B 충전 중 차가 멈추면 충전 신청 끝내기

**While** `StartPressB`가 아닌 동안, **When** `RelayB`의 직전 값이 참이고 `CarB`가 NotReady이면, 제어기는 같은 `주기`에 `SessionB`를 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 차가 멈추면 그 충전은 끝난 것이고, 차가 다시 요구해도 저절로 붙으면 안 된다
- **검증:** 시험: 충전 중 car_b가 한 주기라도 1이 되면 그 주기에 relay_b가 0이고 lamp_b가 1이며, 다시 2가 되어도 새로 시작하기 전에는 relay_b가 0이다
- **출처:** REQ-11, REQ-12-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(RelayB) and CarB == 'NotReady' and not StartPressB` | `not SessionB` | 증명됨 |

### EVC-121 커넥터 B 차를 기다린 주기 세기

제어기는 `SessionB`의 직전 값이 참이고 `CarB`의 직전 값이 NotReady이고 `PausedB`의 직전 값이 거짓이고 `StartPressB`가 아니면 `WaitCountB`를 직전 값보다 1 크게(최대 601) 하고, 아니면 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 차가 준비되기를 기다리는 시간을 60초로 제한한다. 차는 준비되었는데 집 전기가 모자라 기다리는 시간과, 충전하다가 집 전기가 모자라 쉬는 시간에는 기한이 없다
- **검증:** 시험: car_b가 1일 때 시작한 주기에 0이고 그 뒤 주기마다 1씩 는다. 기다리는 중에 시작 버튼을 뗐다 다시 누르면 0이 된다. car_b가 2인 채 집 전기가 모자라 1시간을 기다려도 0이다. 충전하다가 집 전기가 모자라 쉬는 중에는 car_b가 1시간 동안 1이어도 0이고, 여유가 돌아온 뒤 car_b가 2가 되면 버튼 없이 relay_b가 1이 된다
- **출처:** REQ-11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `WaitCountB == (min(pre(WaitCountB) + 1, 601) if pre(SessionB) and pre(CarB) == 'NotReady' and not pre(PausedB) and not StartPressB else 0)` | 증명됨 |

### EVC-122 커넥터 B 기다림 기한이 지나면 신청 취소

**When** `WaitOverB`이면, 제어기는 같은 `주기`에 `SessionB`를 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 60초 안에 준비되지 않으면 신청을 취소한다
- **검증:** 시험: 시작한 주기에서 600주기 뒤에 car_b가 2가 되면 relay_b가 1이고, 601주기 뒤에 되면 0이며 lamp_b가 1이다 (집 여유는 충분함)
- **출처:** REQ-11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `WaitOverB` | `not SessionB` | 증명됨 |

### EVC-123 커넥터 B 충전 중에 정지로 멈춘 것 기억

제어기는 `StopBtnB`가 참이고 `CarB`가 NotReady이거나 Request이고, `StoppedB`의 직전 값이 참이거나 `RelayB`의 직전 값이 참이면서 `OverTripB`가 아니면 `StoppedB`를 참으로, 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 충전 중에 시작 버튼을 누른 채 정지로 멈췄으면 정지 버튼을 떼는 순간 다시 충전해야 한다
- **검증:** 시험: 충전 중 시작 버튼을 누른 채 정지 버튼을 눌렀다 떼면 뗀 주기에 relay_b가 1이다. 충전 중이 아닐 때나 기다리는 중(집 전기가 모자라 쉬는 중 포함)에 같은 조작을 하면 0이고 lamp_b가 1이다
- **출처:** REQ-11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `StoppedB == (StopBtnB and CarB in {'NotReady','Request'} and (pre(StoppedB) or (pre(RelayB) and not OverTripB)))` | 증명됨 |

### EVC-126 커넥터 B 집 전기가 모자란 뒤 다시 통하기까지 기다리기

**While** `SessionB`가 참인 동안, 제어기는 `HomeShort`이면 `HoldCountB`를 100으로 하고, 아니면 직전 값보다 1 작게(최소 0) 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 여유가 6A 근처에서 오르내릴 때 릴레이가 1초에 몇 번씩 붙었다 떨어지면 릴레이와 차가 상한다
- **검증:** 시험: 충전 중 여유가 6A보다 작아졌다가 다시 6A 이상이 되면, 6A 이상인 첫 주기부터 세어 99번째 주기까지 relay_b가 0이고 lamp_b가 4이며 100번째 주기에 버튼을 누르지 않아도 relay_b가 1이다. 그 사이 한 주기라도 6A보다 작아지면 처음부터 다시 센다
- **출처:** REQ-11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SessionB` | `HoldCountB == (100 if HomeShort else max(pre(HoldCountB) - 1, 0))` | 증명됨 |

### EVC-127 커넥터 B 신청이 없으면 남은 기다림 지우기

**While** `SessionB`가 거짓인 동안, 제어기는 `HoldCountB`를 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 사람이 새로 시작할 때 집에 여유가 있으면 바로 충전해야 한다
- **검증:** 시험: 충전 중 여유가 모자라 쉬다가 여유가 돌아온 지 3초 만에 정지 버튼을 눌렀다 떼고 시작 버튼을 새로 누르면 그 주기에 relay_b가 1이다
- **출처:** REQ-11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not SessionB` | `HoldCountB == 0` | 증명됨 |

### EVC-130 커넥터 B 가장 최근 쉼부터 지난 시간 세기

제어기는 `CarB`가 NoCar이면 `RestAge1B`를 36001로, `CarB`가 NoCar가 아니고 `LackRestB`이면 0으로, 둘 다 아니면 직전 값보다 1 크게(최대 36001) 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 쉬기 시작한 지 5분이 지났는지와 최근 1시간 안에 몇 번 쉬었는지를 안다
- **검증:** 시험: 충전 중 여유가 6A보다 작아진 주기에 0이고 그 뒤 주기마다 1씩 는다. 센서의 정상값이 60초 넘게 없어 끊긴 주기에는 0이 되지 않고 1 는다. car_b가 0이 된 주기에 36001이다
- **출처:** REQ-11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `RestAge1B == (36001 if CarB == 'NoCar' else 0 if LackRestB else min(pre(RestAge1B) + 1, 36001))` | 증명됨 |

### EVC-131 커넥터 B 그 앞 번 쉼부터 지난 시간 세기

제어기는 `CarB`가 NoCar이면 `RestAge2B`를 36001로, `CarB`가 NoCar가 아니고 `LackRestB`이면 `RestAge1B`의 직전 값보다 1 크게(최대 36001), 둘 다 아니면 `RestAge2B`의 직전 값보다 1 크게(최대 36001) 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 새로 쉴 때 두 번 앞의 쉼이 1시간 안이었는지 안다
- **검증:** 시험: 첫 번째 쉼에서 1000주기 뒤 두 번째로 쉬기 시작한 주기에 1000이다. car_b가 0이 된 주기에 36001이다
- **출처:** REQ-11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `RestAge2B == (36001 if CarB == 'NoCar' else min(pre(RestAge1B) + 1, 36001) if LackRestB else min(pre(RestAge2B) + 1, 36001))` | 증명됨 |

### EVC-132 커넥터 B 1시간 안에 세 번째 쉼이면 길게 쉬기

제어기는 `CarB`가 NoCar이거나 `NewBesideB`이면 `LongRestB`를 거짓으로, 둘 다 아니고 `LackRestB`이면 `RestAge2B`의 직전 값이 36000보다 작을 때 참으로 아닐 때 거짓으로 하고, 모두 아니면 직전 값을 유지해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 짧은 쉼이 되풀이되면 5분은 쉬게 해 릴레이가 자주 붙었다 떨어지지 않게 한다
- **검증:** 시험: 같은 차가 1분 간격으로 세 번 쉬면 세 번째에는 여유가 바로 돌아와도 쉬기 시작한 지 2999주기까지 relay_b가 0이고 lamp_b가 4이며 3000주기에 1이다. 첫 번째 쉼에서 36001주기 뒤에 세 번째로 쉬면 여유가 10초 이어진 때 1이다. 두 번 쉰 뒤 차를 뽑았다 꽂고 쉬면 10초만 기다린다. 두 번 쉰 뒤 세 번째가 센서 때문이면 정상값이 돌아오고 여유가 10초 이어진 때 1이고, 그다음 여유가 모자라 쉬면 그것이 세 번째이다. 5분 쉬는 중에 B를 정지했고 A가 충전 중일 때 B를 다시 시작하면 10주기 뒤에 relay_b가 1이다
- **출처:** REQ-11, REQ-14-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(LongRestB, CarB != 'NoCar' and not NewBesideB and (pre(RestAge2B) < 36000 if LackRestB else pre(LongRestB)))` | 증명됨 |

### EVC-133 커넥터 B 충전하다가 쉬는 중 기억

**While** `SessionB`가 참이고 `RelayB`가 거짓인 동안, 제어기는 `RestStartB`이거나 `PausedB`의 직전 값이 참이면 `PausedB`를 참으로, 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 충전하다가 쉬는 중이면 차가 준비 안 됨이 되어도 시간 제한 없이 신청을 살려 둔다
- **검증:** 시험: 충전 중 여유가 6A보다 작아진 주기부터 다시 relay_b가 1이 되기 직전까지 참이다. 시작할 때부터 여유가 모자라 기다리는 중에는 거짓이다
- **출처:** REQ-11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SessionB and not RelayB` | `iff(PausedB, RestStartB or pre(PausedB))` | 증명됨 |

### EVC-134 커넥터 B 쉬는 중이 아니면 지우기

**While** `SessionB`가 거짓이거나 `RelayB`가 참인 동안, 제어기는 `PausedB`를 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 다시 충전하거나 신청이 끝나면 쉬는 것도 끝난다
- **검증:** 시험: 쉬다가 relay_b가 1이 되거나 정지 버튼을 누른 주기에 거짓이다
- **출처:** REQ-11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not SessionB or RelayB` | `not PausedB` | 증명됨 |

### EVC-135 커넥터 B 충전 중 쓸 수 있는 몫

**While** `RelayB`가 참인 동안, 제어기는 `Share`와, `RelayB`의 직전 값이 참이면 `RoomB`의 직전 값보다 0.1A(값 1) 큰 값과, `Both`이고 `RelayA`의 직전 값이 참이면 `RoomA`의 직전 값보다 0.1A(값 1) 큰 값 가운데 가장 작은 값을 골라, `Split`이 아닌데 고른 값이 6A(값 60)보다 작으면 `RoomB`를 6A로 하고 아니면 고른 값으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 여유가 줄면 바로 줄여 한도를 지키고, 충전 중에 여유가 늘면 1초에 1.0A씩 올린다. 둘이 함께 충전하면 둘의 몫이 늘 같아야 한쪽만 손해 봤다는 말이 나오지 않는다
- **검증:** 시험: 한도 40.0A, 케이블 32.0A에서 20.0A로 충전 중 home_load_da가 200에서 100이 되면 offer_b_da가 그 주기에 201이고 주기마다 1씩 늘어 100번째 주기에 300이 되고 더 늘지 않는다. 오르는 중이라도 home_load_da가 250이 된 주기에는 바로 150이 된다. 한도 40.0A, home_load_da 100, 케이블 B 32.0A와 A 16.0A에서 B가 300으로 충전 중일 때 A를 시작하면 그 주기에 offer_b_da가 150이고 10주기 뒤에 relay_a가 1이며 두 전류가 150이다. 그 뒤 A를 정지하면 B는 그 주기에 151이고 주기마다 1씩 늘어 300까지 오른다. home_load_da가 0이면 함께 충전할 때 둘 다 160이고, 101이면 149이다. home_load_da가 300이면 둘 다 50이고, 이때 A를 정지하면 B는 그 주기에 60이고 그 뒤 주기마다 1씩 늘어 100까지 오른다. 둘이 50씩 충전 중 home_load_da가 300에서 100이 되면 둘 다 그 주기에 51이고 주기마다 1씩 늘어 100번째 주기에 150이다. A를 시작해 B를 150으로 낮춘 지 5주기 뒤에 home_load_da가 300이 되면 그 주기에 offer_b_da가 50이고, 다시 5주기 뒤에 A가 50으로 붙는다
- **출처:** REQ-11, REQ-7-A1, REQ-12, REQ-13, REQ-12-A1, REQ-12-A2, REQ-7-A2, REQ-12-A4, REQ-6-A12, REQ-6-A15, REQ-14-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RelayB` | `RoomB == min(Share, max(0 if Split else 60, min(pre(RoomB) + 1 if pre(RelayB) else Share, pre(RoomA) + 1 if Both and pre(RelayA) else Share)))` | 증명됨 |

### EVC-136 커넥터 B 끊긴 동안 집 여유 기억 지우기

**While** `RelayB`가 거짓인 동안, 제어기는 `RoomB`를 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 다시 붙을 때는 그때의 몫으로 새로 시작한다
- **검증:** 시험: relay_b가 0인 주기에 0이고, 다시 붙은 주기에 다른 커넥터가 충전 중이 아니었으면 offer_b_da가 케이블 값과 몫 가운데 작은 쪽과 바로 같아진다
- **출처:** REQ-11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not RelayB` | `RoomB == 0` | 증명됨 |

### EVC-137 커넥터 B 쉬는 중에 시작 버튼을 누르면 충전 신청 취소하기

**When** `RestCancelB`이면, 제어기는 같은 `주기`에 `SessionB`를 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 집 여유가 모자라 쉬는 동안 시작 버튼을 누른 사람은 충전을 그만두려는 것이다. 그 뒤 여유가 돌아와도 저절로 충전되면 안 된다
- **검증:** 시험: 충전하다가 여유가 6A보다 작아져 쉬는 중에 시작 버튼을 새로 누르면 그 주기에 relay_b가 0이고 lamp_b가 1이며, 버튼을 계속 누르고 있거나 여유가 돌아와 1분이 지나도 relay_b가 0이다. 뗐다가 다시 누르면 여유가 있을 때 1이다. 시작할 때부터 여유가 모자라 기다리는 중에 다시 누르면 lamp_b가 4에 머문다
- **출처:** REQ-11, REQ-9-A7

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RestCancelB` | `not SessionB` | 증명됨 |

### EVC-142 커넥터 B 전류를 낮춘 뒤 지난 시간 세기

제어기는 `RelayB`가 거짓이거나 `RelayB`의 직전 값이 거짓이면 `DropAgeB`를 51로, 둘 다 아니고 `OfferB`가 직전 값보다 작으면 0으로, 모두 아니면 직전 값보다 1 크게(최대 51) 해야 한다

- **분류:** 안전 · 필수 · EARS 상시
- **근거:** 전류를 막 낮추었으면 차가 줄일 시간을 주어야 하고, 아니면 집 한도를 넘기는 차를 바로 끊어야 한다
- **검증:** 시험: 15.0A에서 5.0A로 낮춘 주기에 0이고 그 뒤 주기마다 1씩 늘어 51에서 멈춘다. 오르거나 그대로인 주기에는 0이 되지 않는다. relay_b가 0인 주기와 새로 1이 된 주기에 51이다
- **출처:** REQ-11, REQ-6-A13, REQ-6-A14, REQ-6-A15

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `DropAgeB == (51 if not RelayB or not pre(RelayB) else 0 if OfferB < pre(OfferB) else min(pre(DropAgeB) + 1, 51))` | 증명됨 |

## 증명된 성질

| ID | 성질 | 식 | 판정 |
|---|---|---|---|
| EVC-P101 | 직전 주기에 정지 버튼이 눌려 있었고 이번 주기에 시작 버튼이 눌려 있지 않으면 전기가 통하지 않는다 | `implies(pre(StopBtnB) and not StartBtnB, not RelayB)` | 증명됨 (2단계 귀납) |
| EVC-P102 | 정지 버튼이 눌려 있으면 전기가 통하지 않고 차에 내주는 전류도 0이다 | `implies(StopBtnB, not RelayB and OfferB == 0)` | 증명됨 (1단계 귀납) |
| EVC-P103 | 전기가 새로 통하기 시작하는 것은 차가 충전을 요구하고 있고 이번 주기에 시작했거나 직전 주기에 신청이 살아 있었고 차가 준비되기를 60초(600주기) 넘게 기다리지 않았을 때뿐이다 | `implies(RelayB and not pre(RelayB), CarB == 'Request' and (StartPressB or (pre(SessionB) and WaitCountB <= 600)))` | 증명됨 (1단계 귀납) |
| EVC-P104 | 차에 내주는 전류는 언제나 케이블이 버티는 전류를 넘지 않는다 | `OfferB <= CableB` | 증명됨 (1단계 귀납) |
| EVC-P105 | 직전 주기에 전기가 통하고 있었고 그때까지 과전류가 50주기 이상 이어졌는데 이번 주기의 측정 전류도 직전 주기에 내준 전류보다 1.0A 넘게 많으면 이번 주기에 전기가 통하지 않는다 | `implies(pre(RelayB) and pre(OverCountB) >= 50 and MeasB > pre(OfferB) + 10, not RelayB)` | 증명됨 (1단계 귀납) |
| EVC-P107 | 차가 다 찼다고 하면 전기가 통하지 않으며 완료 표시는 차가 다 찼다고 할 때만 나오고 그때는 언제나 나온다 | `implies(CarB == 'Full', not RelayB) and iff(LampB == 'Done', CarB == 'Full')` | 증명됨 (1단계 귀납) |
| EVC-P108 | 커넥터 B의 차가 충전을 요구하고 집 전류 센서가 정상이며 집 여유(HomeRoom)가 6A 이상이고 두 커넥터가 모두 전기를 받을 차례(Both)는 아니고 집 전기가 모자란 뒤의 10초 기다림이 남아 있지 않고 길게 쉬는 중(RestBlockB)도 쉬는 중의 취소(직전 주기에 PausedB)도 과전류로 끊는 때도 아니면 시작한 주기에 전기가 통하고 내주는 전류가 0보다 크다 | `implies(StartPressB and CarB == 'Request' and HomeLoad >= 0 and HomeLoad <= 1000 and HomeRoom >= 60 and not Both and pre(HoldCountB) == 0 and not RestBlockB and not pre(PausedB) and not OverTripB, RelayB and OfferB > 0)` | 증명됨 (1단계 귀납) |
| EVC-P109 | 전기가 통하다가 끊긴 주기에 집 전기가 모자라지도 않고(HomeShort가 아니고) 새로 시작하지도 않았으면 충전 신청이 남아 있지 않다 | `implies(pre(RelayB) and not RelayB and not HomeShort and not StartPressB, not SessionB)` | 증명됨 (2단계 귀납) |
| EVC-P110 | 직전 주기부터 눌려 있던 시작 버튼이고 직전 주기에 살아 있던 충전 신청이 없으면 전기가 새로 통하는 것은 충전 중에 정지로 멈췄다가 정지 버튼을 뗀 때뿐이다 | `implies(RelayB and not pre(RelayB) and pre(StartHeldB) and not pre(SessionB), pre(StoppedB) and not StopBtnB)` | 증명됨 (1단계 귀납) |
| EVC-P113 | 커넥터 B에 전기가 통하는 동안 내주는 전류는 다음 가운데 하나이다. 자기 케이블이 버티는 값, 집 여유(HomeRoom) 전부, 둘로 나누는 때(Split)의 집 여유 절반(버림)이나 A의 케이블이 버티는 값, 직전 주기에 전기가 통하던 커넥터의 그때 몫(RoomB나 RoomA)보다 0.1A 올린 값, 직전 주기의 몫이 6A보다 작았다가 혼자가 되어 바로 올린 6A | `implies(RelayB, OfferB == CableB or OfferB == HomeRoom or (Split and (OfferB == HomeRoom // 2 or OfferB == CableA)) or (pre(RelayB) and OfferB == pre(RoomB) + 1) or (Both and pre(RelayA) and OfferB == pre(RoomA) + 1) or (OfferB == 60 and not Split and pre(RelayB) and pre(RoomB) < 60))` | 증명됨 (1단계 귀납) |
| EVC-P114 | 커넥터 B에서 충전 중이던 차가 계속 충전을 요구하고 정지 버튼이 눌리지 않았고 집 전류 센서가 정상이며 집 여유(HomeRoom)가 6A 이상이고 과전류로 끊는 때가 아니면 옆 커넥터와 관계없이 전기가 계속 통한다 | `implies(pre(RelayB) and CarB == 'Request' and HomeLoad >= 0 and HomeLoad <= 1000 and HomeRoom >= 60 and not StopBtnB and not OverTripB, RelayB)` | 증명됨 (2단계 귀납) |
| EVC-P115 | 직전 주기에 신청이 살아 있었고 차가 직전 주기에도 이번 주기에도 충전을 요구하면 정지 버튼이나 과전류나 쉬는 중의 취소(RestCancelB)로 끝나는 때가 아닌 한 신청이 계속 살아 있다 | `implies(pre(SessionB) and pre(CarB) == 'Request' and CarB == 'Request' and not StopBtnB and not OverTripB and not RestCancelB, SessionB)` | 증명됨 (1단계 귀납) |
| EVC-P116 | 신청이 살아 있고 전기가 통하지 않던 중에 차가 충전을 요구하고 집 전류 센서가 정상이며 집 여유(HomeRoom)가 6A 이상인데도 커넥터 B에 전기가 통하지 않으면 B의 10초 기다림의 남은 주기가 줄어들거나 B가 길게 쉬는 중(RestBlockB)이거나 두 번째로 붙기를 기다리기 시작했거나 그 남은 주기(JoinWait)가 줄어든다 | `implies(pre(SessionB) and not pre(RelayB) and SessionB and CarB == 'Request' and HomeLoad >= 0 and HomeLoad <= 1000 and HomeRoom >= 60 and not RelayB, HoldCountB < pre(HoldCountB) or RestBlockB or (Both and not pre(Both)) or JoinWait < pre(JoinWait))` | 증명됨 (1단계 귀납) |
| EVC-P118 | 직전 주기에 충전하다가 쉬는 중이었고 차가 꽂혀 있으며 다 차지 않았고 정지 버튼이 눌리지 않았고 시작도 일어나지 않았으면 차가 준비되었든 아니든 신청이 계속 살아 있다 | `implies(pre(PausedB) and CarB in {'NotReady','Request'} and not StopBtnB and not StartPressB, SessionB)` | 증명됨 (2단계 귀납) |
| EVC-P121 | 직전 주기에 쉬는 중이던 커넥터 B에서 시작 버튼을 새로 누르면 신청이 없어지고 전기가 통하지 않으며 신청이 없던 커넥터는 시작이 일어나기 전에는 전기가 통하지 않는다 | `implies(pre(PausedB) and StartBtnB and not pre(StartHeldB), not SessionB and not RelayB) and implies(not pre(SessionB) and not StartPressB, not RelayB)` | 증명됨 (1단계 귀납) |
| EVC-P122 | 커넥터 A가 충전 중일 때 커넥터 B에 전기가 새로 통하면 직전 주기에 이미 둘로 나누는 때(Split)였고 두 번째를 기다리는 남은 주기가 1이었다 | `implies(RelayB and not pre(RelayB) and pre(RelayA) and RelayA, pre(Both) and pre(JoinWait) == 1)` | 증명됨 (2단계 귀납) |
| EVC-P125 | 두 커넥터에 모두 전기가 통하고 있었고 B의 전류를 낮춘 지 5초(50주기)가 지났는데 B의 차가 내준 전류보다 1.0A 넘게 써서 다른 전기 제품과 두 차가 쓰는 전류의 합이 집 한도(LimitUse)를 넘으면 그 주기에 B의 전기가 끊긴다 | `implies(pre(RelayB) and pre(RelayA) and pre(DropAgeB) >= 50 and MeasB > pre(OfferB) + 10 and LastLoad + MeasB + MeasA > LimitUse, not RelayB)` | 증명됨 (1단계 귀납) |

## 상황 예

사람이 보지 않고 자동 보관한 상황 50개는 `situations/EVC-CONB.yaml`에 있습니다. 결과가 바뀌면 빌드가 알려 줍니다.

<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# EVC-CONB 커넥터 B 충전 제어

커넥터 B는 커넥터 A와 똑같이 움직인다. 이 문서는 EVC-CON의 A와 B를 서로 바꾼 것이고 요구사항 번호는 100을 더한 것이다(EVC-010은 EVC-110). 다른 점은 둘이다. 둘 다 전기가 통하지 않던 때 함께 붙을 차례가 되면 언제나 A가 먼저이고 B가 두 번째이다(MayRunA와 MayRunB의 정의). 카드 한 장에 두 시작 버튼이 같은 주기에 눌리면 A가 그 카드를 쓴다(CardStartA와 CardStartB의 정의). 두 커넥터가 함께 쓰는 값은 EVC-CON에만 있다. LastLoad(EVC-028), BadCount(EVC-029), Both(EVC-038과 EVC-039), LimitUse(EVC-040), JoinWait(EVC-041), CardHeld(EVC-054), PendCard(EVC-055), PendAge(EVC-056), CardMsg(EVC-057)이다. 그래서 EVC-128, EVC-129, EVC-138, EVC-139, EVC-140, EVC-141, EVC-154, EVC-155, EVC-156, EVC-157은 없다. EVC-108, EVC-109, EVC-123, EVC-124, EVC-125도 A에 없는 번호이므로 없다. 계산 순서는 EVC-CON에 있다.

상태: active · 요구사항 49개 · 계약이 있는 요구사항 49개

## 요구사항

### EVC-101 커넥터 B 시작 버튼 상태 기억

제어기는 매 `주기`에 `StartHeldB`를 그 `주기`의 `StartBtnB`와 같은 값으로 두어야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 누르고 있는 동안이 아니라 새로 누르는 순간을 시작으로 본다. 전원이 들어올 때 이미 눌려 있던 것은 뗐다 다시 눌러야 시작이다
- **검증:** 시험: 등록된 카드를 대 두었더라도 시작 버튼을 누른 채 전원을 켜면 충전이 시작되지 않고, 시작 버튼을 뗐다 다시 누르면 시작된다
- **출처:** REQ-11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `StartHeldB == StartBtnB` | 증명됨 |

### EVC-102 커넥터 B 시작하면 충전 신청 받기

**While** `CarB`가 NotReady이거나 Request이고 `OverTripB`가 아니고 `RestCancelB`가 아니고 `SchedOutB`가 아닌 동안, **When** `StartPressB`가 일어나면, 제어기는 같은 `주기`에 `SessionB`를 참으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 차를 꽂고 카드를 댄 뒤 시작 버튼을 누르면 충전이 시작되어야 하고, 차가 준비되기 전이나 집 전기가 모자랄 때 누른 것도 기억해야 한다
- **검증:** 시험: 집 여유가 6A 이상이고 car_b가 2이고 카드 7을 댔다 뗀 뒤 시작 버튼을 누르면 같은 주기에 relay_b가 1이다. 카드를 대지 않았거나 99를 댔으면 시작 버튼을 눌러도 relay_b가 0이고 lamp_b가 1이다. car_b가 1이거나 집 여유가 6A보다 작을 때 시작하면 같은 주기에 relay_b가 0이고 lamp_b가 4이다. 과전류로 끊겨 잠긴 채이면 카드를 대지 않고 시작 버튼만 새로 눌러도 relay_b가 1이다
- **출처:** REQ-11, REQ-19, REQ-19-A1, REQ-16-A6, REQ-16-A9, REQ-20-A6, REQ-20-A7, REQ-20, REQ-20-A4, REQ-21-A1, REQ-26-A1, REQ-9-A8

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `StartPressB and CarB in {'NotReady','Request'} and not OverTripB and not RestCancelB and not SchedOutB` | `SessionB` | 조건부 증명 |

### EVC-103 커넥터 B 잠기지 않은 커넥터의 정지 버튼

**If** `StopActB`가 참이면, 제어기는 같은 `주기`에 `SessionB`를 거짓으로 하고 `RelayB`를 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 이상 상황
- **근거:** 아직 전기가 통한 적이 없어 잠기지 않은 커넥터에서는 누구나 신청을 취소할 수 있다. 한 번이라도 충전을 시작해 잠긴 커넥터는 시작할 때 카드를 댄 사람만 멈출 수 있다(EVC-160)
- **검증:** 시험: 시작한 뒤 car_b가 1이라 기다리는 중에 stop_btn_b가 1이 된 주기에 lamp_b가 1이고, 뗀 뒤 car_b가 2가 되어도 relay_b가 0이다. 카드 7로 시작해 충전 중에는 stop_btn_b가 1이어도 relay_b가 계속 1이고 lock_b가 1이다
- **출처:** REQ-11, REQ-23-A4, REQ-3-A3, REQ-3-A4, REQ-23-A1, REQ-25, REQ-25-A1, REQ-25-A3, REQ-26, REQ-26-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `StopActB` | `not SessionB and not RelayB` | 조건부 증명 |

### EVC-104 커넥터 B 다 찬 차의 충전 신청 끝내기

**When** `CarB`가 Full이면, 제어기는 같은 `주기`에 `SessionB`를 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 차가 다 찼다고 하면 충전을 끊고, 다시 요구해도 저절로 충전하지 않는다
- **검증:** 시험: 충전 중 car_b가 3이 된 주기에 relay_b가 0이고, 그 뒤 car_b가 2로 바뀌어도 새로 시작하기 전에는 0이다. 두 경우 모두 lock_b는 1이다
- **출처:** REQ-11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CarB == 'Full'` | `not SessionB` | 조건부 증명 |

### EVC-105 커넥터 B 차를 뽑으면 충전 신청 끝내기

**When** `CarB`가 NoCar이면, 제어기는 같은 `주기`에 `SessionB`를 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 이벤트
- **근거:** 앞 차의 신청으로 다음 차가 충전되거나 빈 커넥터에 전기가 통하지 않게 한다
- **검증:** 시험: 예약이 꺼져 있을 때 충전 중이나 기다리는 중에 car_b가 0이 된 주기에 relay_b가 0이고, 다시 2가 되어도 새로 시작하기 전에는 0이다
- **출처:** REQ-11, REQ-20-A1, REQ-23-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CarB == 'NoCar'` | `not SessionB` | 조건부 증명 |

### EVC-106 커넥터 B 과전류가 이어진 주기 세기

제어기는 `OverB`이면 `OverCountB`를 직전 값보다 1 크게(최대 51) 하고, 아니면 0으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상시
- **근거:** 내준 전류보다 많이 쓰는 차가 있으면 알려 주는 값만으로는 케이블과 집 전체 한도를 지킬 수 없다
- **검증:** 시험: 16A를 내주는 중에 측정값이 17.0A이면 0에 머물고, 17.1A이면 주기마다 1씩 늘며, 한 주기라도 17.0A 이하가 되면 0이 된다
- **출처:** REQ-11, REQ-4-A1, REQ-6-A11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `OverCountB == (min(pre(OverCountB) + 1, 51) if OverB else 0)` | 조건부 증명 |

### EVC-107 커넥터 B 과전류이면 충전 끊기

**If** `OverCountB`가 50보다 크거나 `HomeOverB`이면, 제어기는 같은 `주기`에 `SessionB`를 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 이상 상황
- **근거:** 과전류가 이어지면 케이블이 과열되거나 집 전체 한도를 넘은 채로 남을 수 있다. 두 대가 함께 충전하는데 줄이는 중도 아닌 차가 집 한도를 넘기면 차단기가 떨어지기 전에 바로 끊는다. 신청을 지우므로 새로 시작해야 다시 충전한다
- **검증:** 시험: 집 여유가 충분할 때 16A를 내주는 중에 측정값 17.1A가 50주기 이어지면 relay_b가 계속 1이고, 51번째 주기에 0이다. 그다음 주기에 시작 버튼을 새로 누르면 카드 없이 바로 1이다. 한도 40.0A에서 32.0A로 충전 중 home_load_da가 200이 되었는데 meas_b_da가 320에 머물면 줄인 주기 다음부터 세어 51번째 주기에 0이고, meas_b_da가 205나 210에 머물면 계속 1이다. 한도 40.0A, home_load_da 320에서 둘이 40씩 5초 넘게 그대로 충전하던 중 meas_b_da가 60, meas_a_da가 40이 되면(집 전체 42.0A) 그 주기에 relay_b가 0이고 lamp_b가 4이며 relay_a는 계속 1이다. 같은 때 meas_a_da가 20이면(집 전체 40.0A) 51번째 주기에 0이다. 둘로 나누느라 40으로 낮춘 지 1초 된 때라면 그 주기에는 relay_b가 1이다. 한도 40.0A, home_load_da 200에서 B가 혼자 200으로 충전 중 meas_b_da가 211이 이어지면(집 전체 41.1A) 50주기까지 relay_b가 1이고 51번째 주기에 0이다
- **출처:** REQ-11, REQ-6-A13, REQ-6-A14, REQ-6-A15

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `OverCountB > 50 or HomeOverB` | `not SessionB` | 조건부 증명 |

### EVC-110 커넥터 B 전원 릴레이 붙이기

**While** `ReadyB`이고 `MayRunB`인 동안, 제어기는 `RelayB`를 참으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 신청이 있고 차가 충전을 요구하고 집에 6A 이상 여유가 있고 자기 기다림이 끝났으면 전기가 통해야 한다. 이미 충전 중인 쪽은 옆에 차가 와도 끊지 않는다
- **검증:** 시험: 집 여유가 충분하고 혼자일 때, car_b가 2일 때 시작(카드를 댄 뒤 시작 버튼)한 주기에 relay_b가 1이다. 기다리는 중에 60초 안에 car_b가 2가 되면 같은 주기에 1이다. 한도 40.0A에서 충전 중에 home_load_da가 340이 되어도(여유 정확히 6.0A) relay_b가 계속 1이고 offer_b_da가 60이다. A가 충전 중일 때 다 찬 적이 없는 차로 B를 시작하면 시작한 주기에 offer_a_da가 낮아지고 그 주기부터 세어 10주기 뒤에 relay_b가 1이며, 그 전에는 relay_b가 0이고 lamp_b가 4이다. A가 5분 쉬는 중일 때 B를 시작하면 그 주기에 relay_b가 1이다. A가 충전 중이고 B의 차가 3이다가 2가 된 뒤 B를 시작하면 5990주기 동안 offer_a_da가 그대로이고 relay_b가 0이며, 5990주기 뒤에 offer_a_da가 낮아지고 6000주기(10분) 뒤에 relay_b가 1이다. 그 사이 A가 끝나면 그 주기에 relay_b가 1이다
- **출처:** REQ-11, REQ-14, REQ-12-A1, REQ-12-A2, REQ-14-A1, REQ-14-A2, REQ-14-A4, REQ-12-A4, REQ-16, REQ-18, REQ-18-A1, REQ-16-A7, REQ-26-A1, REQ-12-A5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `ReadyB and MayRunB` | `RelayB` | 조건부 증명 |

### EVC-111 커넥터 B 내주는 전류의 크기

**While** `RelayB`가 참인 동안, 제어기는 `OfferB`를 그 `주기`의 `CableB`와, 그 `주기`의 `RoomB` 가운데 작은 쪽과 같게 해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 케이블이 버티는 값과 집 전체 한도를 넘기지 않으면서 가장 빨리 충전한다.
- **검증:** 시험: 집 여유가 충분하면 offer_b_da가 그 주기의 cable_b_da와 같다 (60, 160, 320에서 확인). 케이블 32.0A, 한도 40.0A에서 시작한 주기에 home_load_da가 100이면 300, 80이면 320, 0이면 320, 340이면 60이다. 충전 중 100에서 200이 된 주기에 바로 200이 된다
- **출처:** REQ-11, REQ-12, REQ-13, REQ-12-A1, REQ-6-A11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RelayB` | `OfferB == min(CableB, RoomB)` | 조건부 증명 |

### EVC-112 커넥터 B 충전 중 전류의 하한

**While** `RelayB`가 참이고 `Split`이 아닌 동안, 제어기는 `OfferB`를 6A(값 60) 이상으로 해야 한다

- **분류:** 제약 · 필수 · EARS 상태
- **근거:** 차들이 6A보다 낮은 전류로는 제대로 충전하지 못한다
- **검증:** 시험: relay_b가 1이고 혼자 충전하는 모든 주기에 offer_b_da가 60 이상이다. 둘이 5.0A씩 충전하다가 A를 정지하면 그 주기에 offer_b_da가 60이다
- **출처:** REQ-11, REQ-5, REQ-12-A1, REQ-12-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RelayB and not Split` | `OfferB >= 60` | 조건부 증명 |

### EVC-113 커넥터 B 끊긴 동안의 전류

**While** `RelayB`가 거짓인 동안, 제어기는 `OfferB`를 0으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 전기가 통하지 않을 때 차에 전류를 써도 된다고 알리지 않는다
- **검증:** 시험: relay_b가 0인 모든 주기에 offer_b_da가 0이다
- **출처:** REQ-11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not RelayB` | `OfferB == 0` | 조건부 증명 |

### EVC-114 커넥터 B 완료 표시

**While** `CarB`가 Full인 동안, 제어기는 `LampB`를 Done으로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 충전이 끝났음을 알린다
- **검증:** 시험: car_b가 3인 모든 주기에 lamp_b가 3이고, 3이 아닌 모든 주기에는 3이 아니다. 카드 7로 충전하다가 car_b가 3이 된 주기에 lamp_b가 3이고 lock_b가 1이다
- **출처:** REQ-11, REQ-24, REQ-24-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CarB == 'Full'` | `LampB == 'Done'` | 조건부 증명 |

### EVC-115 커넥터 B 충전 중 표시

**While** `RelayB`가 참인 동안, 제어기는 `LampB`를 Charging으로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 충전이 시작되었음을 알린다
- **검증:** 시험: relay_b가 1인 모든 주기에 lamp_b가 2이다
- **출처:** REQ-11, REQ-12-A2, REQ-24

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RelayB` | `LampB == 'Charging'` | 조건부 증명 |

### EVC-116 커넥터 B 기다리는 중 표시

**While** `SessionB`가 참이고 `RelayB`가 거짓인 동안, 제어기는 `LampB`를 Waiting으로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 신청은 받았고 차나 집 전기의 여유를 기다리고 있음을 알린다
- **검증:** 시험: car_b가 1일 때 시작한 주기부터 60초까지 lamp_b가 4이고, 60초가 지난 주기에 1이다. 집 전기가 모자라 쉬는 동안과 여유가 돌아온 뒤 다시 충전하기 전까지 lamp_b가 4이다
- **출처:** REQ-11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SessionB and not RelayB` | `LampB == 'Waiting'` | 조건부 증명 |

### EVC-117 커넥터 B 차가 꽂혀 있음 표시

**While** `CarB`가 NotReady이거나 Request이고 `SessionB`가 거짓이고 `LockB`가 거짓이고 `SchedArmedB`가 아닌 동안, 제어기는 `LampB`를 Plugged로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 차는 꽂혔지만 충전 신청이 없고 잠겨 있지도 않음을 알린다
- **검증:** 시험: 예약이 꺼져 있을 때 차를 꽂고 시작하기 전, 충전하기 전에 정지 버튼으로 취소한 뒤, 충전 중에 시작한 카드를 대어 멈춘 뒤, 다 찬 뒤 잠금을 푼 차가 다시 요구할 때, 60초가 지나 취소된 뒤에 lamp_b가 1이다. 예약 23:00~06:00을 켰지만 카드를 등록하지 않았으면 22:00에 1이다
- **출처:** REQ-11, REQ-12-A4, REQ-16, REQ-16-A3, REQ-16-A6, REQ-24-A1, REQ-20-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CarB in {'NotReady','Request'} and not SessionB and not LockB and not SchedArmedB` | `LampB == 'Plugged'` | 조건부 증명 |

### EVC-118 커넥터 B 차가 없을 때 표시등 끄기

**While** `CarB`가 NoCar인 동안, 제어기는 `LampB`를 Dark로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 빈 커넥터임을 알린다
- **검증:** 시험: car_b가 0인 모든 주기에 lamp_b가 0이다. 충전 중에 0이 되어도 그 주기에 lamp_b가 0이고 lock_b가 0이다
- **출처:** REQ-11, REQ-23-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CarB == 'NoCar'` | `LampB == 'Dark'` | 조건부 증명 |

### EVC-119 커넥터 B 전원 릴레이 떼기

**While** `SessionB`가 거짓이거나 `CarB`가 Request가 아니거나 `HomeShort`이거나 `RestWaitB`이거나 `YieldingB`이거나 `MayRunB`가 아닌 동안, 제어기는 `RelayB`를 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 신청이 없거나 차가 충전을 요구하지 않으면 전기가 통하면 안 된다. 전원이 들어올 때 신청이 없으므로 정전 뒤에도 저절로 충전하지 않는다(카드 등록도 없어지므로 예약 시간 안이어도 같다). 집 여유가 6A보다 작거나 센서의 정상값이 60초 넘게 없으면 쉰다. 두 대가 함께일 때도 6A보다 작아졌을 때만 쉰다. 두 번째 릴레이는 먼저 차가 전류를 줄일 시간을 준 뒤에 붙여야 한도를 넘지 않는다
- **검증:** 시험: 충전 중 car_b가 1이나 0이나 3이 된 주기에 relay_b가 0이다. 한도 40.0A에서 충전 중 home_load_da가 341이 된 주기에 relay_b가 0이고 offer_b_da가 0이고 lamp_b가 4이다. home_load_da가 200이다가 -1이나 1001처럼 범위를 벗어나면 600주기까지는 relay_b가 1이고 offer_b_da가 200이며 601번째 주기에 relay_b가 0이고 lamp_b가 4이다. 켜진 뒤 범위 안의 값이 한 번도 없었으면 시작해도 relay_b가 0이다. 시작하지 않았으면 예약 시간 안이어도 전원을 켠 직후를 포함해 car_b가 2여도 0이다. 한도 40.0A에서 둘이 6.0A씩 충전 중 home_load_da가 281이 되면(여유 11.9A) 두 릴레이가 계속 1이고 두 전류가 59이다. 340이면 둘 다 30이고, 341이면 그 주기에 두 릴레이가 0이고 두 표시등이 4이다
- **출처:** REQ-11, REQ-12-A1, REQ-12-A2, REQ-14-A1, REQ-14-A2, REQ-14-A4, REQ-18-A1, REQ-20-A2, REQ-23-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not SessionB or CarB != 'Request' or HomeShort or RestWaitB or YieldingB` | `not RelayB` | 조건부 증명 |
| C2 | `not MayRunB` | `not RelayB` | 조건부 증명 |

### EVC-120 커넥터 B 충전 중 차가 멈추면 충전 신청 끝내기

**While** `StartPressB`가 아닌 동안, **When** `RelayB`의 직전 값이 참이고 `CarB`가 NotReady이면, 제어기는 같은 `주기`에 `SessionB`를 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 차가 멈추면 그 충전은 끝난 것이고, 차가 다시 요구해도 저절로 붙으면 안 된다
- **검증:** 시험: 충전 중 car_b가 한 주기라도 1이 되면 그 주기에 relay_b가 0이고 lamp_b가 4이고 lock_b가 1이며, 다시 2가 되어도 새로 시작하기 전에는 relay_b가 0이다. 이때는 카드를 대지 않고 시작 버튼만 새로 눌러도 1이다
- **출처:** REQ-11, REQ-12-A4, REQ-16-A2, REQ-20-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(RelayB) and CarB == 'NotReady' and not StartPressB` | `not SessionB` | 조건부 증명 |

### EVC-121 커넥터 B 차를 기다린 주기 세기

제어기는 `SessionB`의 직전 값이 참이고 `CarB`의 직전 값이 NotReady이고 `PausedB`의 직전 값이 거짓이고 `StartPressB`가 아니고 `AutoReqB`가 거짓이면 `WaitCountB`를 직전 값보다 1 크게(최대 601) 하고, 아니면 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 차가 준비되기를 기다리는 시간을 60초로 제한한다. 차는 준비되었는데 집 전기가 모자라 기다리는 시간과, 충전하다가 집 전기가 모자라 쉬는 시간에는 기한이 없다
- **검증:** 시험: car_b가 1일 때 시작한 주기에 0이고 그 뒤 주기마다 1씩 는다. 기다리는 중에 시작 버튼을 뗐다 다시 누르면 카드 없이도 0이 된다. car_b가 2인 채 집 전기가 모자라 1시간을 기다려도 0이다. 충전하다가 집 전기가 모자라 쉬는 중에는 car_b가 1시간 동안 1이어도 0이고, 여유가 돌아온 뒤 car_b가 2가 되면 버튼 없이 relay_b가 1이 된다. 예약으로 저절로 시작했으면 car_b가 1인 채 5분을 기다려도 0이고, 예약 시간 안에 정지했다가 카드를 댄 뒤 시작 버튼으로 새로 시작했으면 주기마다 1씩 는다
- **출처:** REQ-11, REQ-18

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `WaitCountB == (min(pre(WaitCountB) + 1, 601) if pre(SessionB) and pre(CarB) == 'NotReady' and not pre(PausedB) and not StartPressB and not AutoReqB else 0)` | 조건부 증명 |

### EVC-122 커넥터 B 기다림 기한이 지나면 신청 취소

**When** `WaitOverB`이면, 제어기는 같은 `주기`에 `SessionB`를 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 60초 안에 준비되지 않으면 신청을 취소한다
- **검증:** 시험: 시작한 주기에서 600주기 뒤에 car_b가 2가 되면 relay_b가 1이고, 601주기 뒤에 되면 0이며 lamp_b가 1이다 (집 여유는 충분함)
- **출처:** REQ-11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `WaitOverB` | `not SessionB` | 조건부 증명 |

### EVC-126 커넥터 B 집 전기가 모자란 뒤 다시 통하기까지 기다리기

**While** `SessionB`가 참인 동안, 제어기는 `HomeShort`이면 `HoldCountB`를 100으로 하고, 아니면 직전 값보다 1 작게(최소 0) 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 여유가 6A 근처에서 오르내릴 때 릴레이가 1초에 몇 번씩 붙었다 떨어지면 릴레이와 차가 상한다
- **검증:** 시험: 충전 중 여유가 6A보다 작아졌다가 다시 6A 이상이 되면, 6A 이상인 첫 주기부터 세어 99번째 주기까지 relay_b가 0이고 lamp_b가 4이며 100번째 주기에 버튼을 누르지 않아도 relay_b가 1이다. 그 사이 한 주기라도 6A보다 작아지면 처음부터 다시 센다
- **출처:** REQ-11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SessionB` | `HoldCountB == (100 if HomeShort else max(pre(HoldCountB) - 1, 0))` | 조건부 증명 |

### EVC-127 커넥터 B 신청이 없으면 남은 기다림 지우기

**While** `SessionB`가 거짓인 동안, 제어기는 `HoldCountB`를 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 사람이 새로 시작할 때 집에 여유가 있으면 바로 충전해야 한다
- **검증:** 시험: 충전 중 여유가 모자라 쉬다가 여유가 돌아온 지 3초 만에 시작한 카드를 대어 멈추고, 카드를 뗐다 다시 댄 뒤 시작 버튼을 새로 누르면 그 주기에 relay_b가 1이다
- **출처:** REQ-11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not SessionB` | `HoldCountB == 0` | 조건부 증명 |

### EVC-130 커넥터 B 가장 최근 쉼부터 지난 시간 세기

제어기는 `CarB`가 NoCar이면 `RestAge1B`를 36001로, `CarB`가 NoCar가 아니고 `LackRestB`이면 0으로, 둘 다 아니면 직전 값보다 1 크게(최대 36001) 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 쉬기 시작한 지 5분이 지났는지와 최근 1시간 안에 몇 번 쉬었는지를 안다
- **검증:** 시험: 충전 중 여유가 6A보다 작아진 주기에 0이고 그 뒤 주기마다 1씩 는다. 센서의 정상값이 60초 넘게 없어 끊긴 주기에는 0이 되지 않고 1 는다. car_b가 0이 된 주기에 36001이다
- **출처:** REQ-11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `RestAge1B == (36001 if CarB == 'NoCar' else 0 if LackRestB else min(pre(RestAge1B) + 1, 36001))` | 조건부 증명 |

### EVC-131 커넥터 B 그 앞 번 쉼부터 지난 시간 세기

제어기는 `CarB`가 NoCar이면 `RestAge2B`를 36001로, `CarB`가 NoCar가 아니고 `LackRestB`이면 `RestAge1B`의 직전 값보다 1 크게(최대 36001), 둘 다 아니면 `RestAge2B`의 직전 값보다 1 크게(최대 36001) 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 새로 쉴 때 두 번 앞의 쉼이 1시간 안이었는지 안다
- **검증:** 시험: 첫 번째 쉼에서 1000주기 뒤 두 번째로 쉬기 시작한 주기에 1000이다. car_b가 0이 된 주기에 36001이다
- **출처:** REQ-11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `RestAge2B == (36001 if CarB == 'NoCar' else min(pre(RestAge1B) + 1, 36001) if LackRestB else min(pre(RestAge2B) + 1, 36001))` | 조건부 증명 |

### EVC-132 커넥터 B 1시간 안에 세 번째 쉼이면 길게 쉬기

제어기는 `CarB`가 NoCar이거나 `NewBesideB`이면 `LongRestB`를 거짓으로, 둘 다 아니고 `LackRestB`이면 `RestAge2B`의 직전 값이 36000보다 작을 때 참으로 아닐 때 거짓으로 하고, 모두 아니면 직전 값을 유지해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 짧은 쉼이 되풀이되면 5분은 쉬게 해 릴레이가 자주 붙었다 떨어지지 않게 한다
- **검증:** 시험: 같은 차가 1분 간격으로 세 번 쉬면 세 번째에는 여유가 바로 돌아와도 쉬기 시작한 지 2999주기까지 relay_b가 0이고 lamp_b가 4이며 3000주기에 1이다. 첫 번째 쉼에서 36001주기 뒤에 세 번째로 쉬면 여유가 10초 이어진 때 1이다. 두 번 쉰 뒤 차를 뽑았다 꽂고 쉬면 10초만 기다린다. 두 번 쉰 뒤 세 번째가 센서 때문이면 정상값이 돌아오고 여유가 10초 이어진 때 1이고, 그다음 여유가 모자라 쉬면 그것이 세 번째이다. 5분 쉬는 중에 B를 정지했고 A가 충전 중일 때 B를 다시 시작하면 10주기 뒤에 relay_b가 1이다
- **출처:** REQ-11, REQ-14-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(LongRestB, CarB != 'NoCar' and not NewBesideB and (pre(RestAge2B) < 36000 if LackRestB else pre(LongRestB)))` | 조건부 증명 |

### EVC-133 커넥터 B 충전하다가 쉬는 중 기억

**While** `SessionB`가 참이고 `RelayB`가 거짓인 동안, 제어기는 `RestStartB`이거나 `PausedB`의 직전 값이 참이면 `PausedB`를 참으로, 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 충전하다가 쉬는 중이면 차가 준비 안 됨이 되어도 시간 제한 없이 신청을 살려 둔다
- **검증:** 시험: 충전 중 여유가 6A보다 작아진 주기부터 다시 relay_b가 1이 되기 직전까지 참이다. 시작할 때부터 여유가 모자라 기다리는 중에는 거짓이다
- **출처:** REQ-11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SessionB and not RelayB` | `iff(PausedB, RestStartB or pre(PausedB))` | 조건부 증명 |

### EVC-134 커넥터 B 쉬는 중이 아니면 지우기

**While** `SessionB`가 거짓이거나 `RelayB`가 참인 동안, 제어기는 `PausedB`를 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 다시 충전하거나 신청이 끝나면 쉬는 것도 끝난다
- **검증:** 시험: 쉬다가 relay_b가 1이 되거나 시작한 카드를 댄 주기에 거짓이다
- **출처:** REQ-11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not SessionB or RelayB` | `not PausedB` | 조건부 증명 |

### EVC-135 커넥터 B 충전 중 쓸 수 있는 몫

**While** `RelayB`가 참인 동안, 제어기는 `Share`와, `RelayB`의 직전 값이 참이면 `RoomB`의 직전 값보다 0.1A(값 1) 큰 값과, `Both`이고 `RelayA`의 직전 값이 참이면 `RoomA`의 직전 값보다 0.1A(값 1) 큰 값 가운데 가장 작은 값을 골라, `Split`이 아닌데 고른 값이 6A(값 60)보다 작으면 `RoomB`를 6A로 하고 아니면 고른 값으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 여유가 줄면 바로 줄여 한도를 지키고, 충전 중에 여유가 늘면 1초에 1.0A씩 올린다. 둘이 함께 충전하면 둘의 몫이 늘 같아야 한쪽만 손해 봤다는 말이 나오지 않는다
- **검증:** 시험: 한도 40.0A, 케이블 32.0A에서 20.0A로 충전 중 home_load_da가 200에서 100이 되면 offer_b_da가 그 주기에 201이고 주기마다 1씩 늘어 100번째 주기에 300이 되고 더 늘지 않는다. 오르는 중이라도 home_load_da가 250이 된 주기에는 바로 150이 된다. 한도 40.0A, home_load_da 100, 케이블 B 32.0A와 A 16.0A에서 B가 300으로 충전 중일 때 A를 시작하면 그 주기에 offer_b_da가 150이고 10주기 뒤에 relay_a가 1이며 두 전류가 150이다. 그 뒤 A를 정지하면 B는 그 주기에 151이고 주기마다 1씩 늘어 300까지 오른다. home_load_da가 0이면 함께 충전할 때 둘 다 160이고, 101이면 149이다. home_load_da가 300이면 둘 다 50이고, 이때 A를 정지하면 B는 그 주기에 60이고 그 뒤 주기마다 1씩 늘어 100까지 오른다. 둘이 50씩 충전 중 home_load_da가 300에서 100이 되면 둘 다 그 주기에 51이고 주기마다 1씩 늘어 100번째 주기에 150이다. A를 시작해 B를 150으로 낮춘 지 5주기 뒤에 home_load_da가 300이 되면 그 주기에 offer_b_da가 50이고, 다시 5주기 뒤에 A가 50으로 붙는다
- **출처:** REQ-11, REQ-7-A1, REQ-12, REQ-13, REQ-12-A1, REQ-12-A2, REQ-7-A2, REQ-12-A4, REQ-6-A12, REQ-6-A15, REQ-14-A1, REQ-12-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RelayB` | `RoomB == min(Share, max(0 if Split else 60, min(pre(RoomB) + 1 if pre(RelayB) else Share, pre(RoomA) + 1 if Both and pre(RelayA) else Share)))` | 조건부 증명 |

### EVC-136 커넥터 B 끊긴 동안 집 여유 기억 지우기

**While** `RelayB`가 거짓인 동안, 제어기는 `RoomB`를 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 다시 붙을 때는 그때의 몫으로 새로 시작한다
- **검증:** 시험: relay_b가 0인 주기에 0이고, 다시 붙은 주기에 다른 커넥터가 충전 중이 아니었으면 offer_b_da가 케이블 값과 몫 가운데 작은 쪽과 바로 같아진다
- **출처:** REQ-11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not RelayB` | `RoomB == 0` | 조건부 증명 |

### EVC-137 커넥터 B 쉬는 중에 시작 버튼을 누르면 충전 신청 취소하기

**When** `RestCancelB`이면, 제어기는 같은 `주기`에 `SessionB`를 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 집 여유가 모자라 쉬는 동안 시작 버튼을 누른 사람은 충전을 그만두려는 것이다. 그 뒤 여유가 돌아와도 저절로 충전되면 안 된다
- **검증:** 시험: 충전하다가 여유가 6A보다 작아져 쉬는 중에 시작 버튼을 새로 누르면 그 주기에 relay_b가 0이고 lamp_b가 4이고 lock_b가 1이며, 버튼을 계속 누르고 있거나 여유가 돌아와 1분이 지나도 relay_b가 0이다. 뗐다가 다시 누르면 여유가 있을 때 1이다. 시작할 때부터 여유가 모자라 기다리는 중에 다시 누르면 lamp_b가 4에 머문다
- **출처:** REQ-11, REQ-9-A7, REQ-25-A2, REQ-9-A8

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RestCancelB` | `not SessionB` | 조건부 증명 |

### EVC-142 커넥터 B 전류를 낮춘 뒤 지난 시간 세기

제어기는 `RelayB`가 거짓이거나 `RelayB`의 직전 값이 거짓이면 `DropAgeB`를 51로, 둘 다 아니고 `OfferB`가 직전 값보다 작으면 0으로, 모두 아니면 직전 값보다 1 크게(최대 51) 해야 한다

- **분류:** 안전 · 필수 · EARS 상시
- **근거:** 전류를 막 낮추었으면 차가 줄일 시간을 주어야 하고, 아니면 집 한도를 넘기는 차를 바로 끊어야 한다
- **검증:** 시험: 15.0A에서 5.0A로 낮춘 주기에 0이고 그 뒤 주기마다 1씩 늘어 51에서 멈춘다. 오르거나 그대로인 주기에는 0이 되지 않는다. relay_b가 0인 주기와 새로 1이 된 주기에 51이다
- **출처:** REQ-11, REQ-6-A13, REQ-6-A14, REQ-6-A15

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `DropAgeB == (51 if not RelayB or not pre(RelayB) else 0 if OfferB < pre(OfferB) else min(pre(DropAgeB) + 1, 51))` | 조건부 증명 |

### EVC-143 커넥터 B 예약 시간에 저절로 충전 신청 받기

**When** `AutoStartB`이면, 제어기는 같은 `주기`에 `SessionB`를 참으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 차를 꽂고 카드를 등록해 두면 예약 시각에 저절로 충전이 시작되어야 한다. 신청이 생긴 뒤에는 차를 기다리는 기한(EVC-121)만 빼고 시작 버튼으로 받은 신청과 똑같이 움직인다
- **검증:** 시험: sched_on_b 1, 시작 1380(23:00), 끝 360(06:00), car_b 2, 집 여유 충분, 옆에 차 없음에서 clock_min 1200에 카드 7을 댔다 떼고 시작 버튼을 눌렀다 떼면 user_b가 7이고 relay_b가 0이며, clock_min이 1379에서 1380이 된 주기에 버튼 없이 relay_b가 1이다. 카드를 대지 않았으면 23:00이 지나도 0이다. clock_min 60에 차를 새로 꽂거나 전원을 켠 것만으로는 0이다. 등록한 차가 23:00에 car_b 1이면 lamp_b가 4이고 23:05에 2가 된 주기에 relay_b가 1이다. 새벽 1:00에 시작한 카드를 대어 멈추고 차를 꽂아 두면 그날 23:00에 버튼 없이 1이다
- **출처:** REQ-11, REQ-15, REQ-16, REQ-18, REQ-18-A1, REQ-16-A1, REQ-16-A2, REQ-16-A5, REQ-16-A6, REQ-16-A10, REQ-20, REQ-20-A1, REQ-20-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AutoStartB` | `SessionB` | 조건부 증명 |

### EVC-144 커넥터 B 예약 시간 밖에는 충전하지 않기

**While** `SchedOutB`인 동안, 제어기는 `SessionB`를 거짓으로 하고 `RelayB`를 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 비싼 낮 전기로 충전되면 안 된다. 신청도 지워야 다음 예약 시간이 새로 시작된다
- **검증:** 시험: 예약 23:00~06:00으로 충전 중 clock_min이 359에서 360이 된 주기에 relay_b가 0이고 offer_b_da가 0이다. clock_min 720에 카드를 대고 시작 버튼을 눌러도 relay_b가 0이고, 23:00이 되면 버튼 없이 1이다. 예약 없이 충전 중 clock_min 720에 이 예약을 켜면 그 주기에 0이다. 시작과 끝이 모두 1380이면 모든 시각에 0이다. 예약 09:00~17:00(540~1020)이면 540과 1019에 충전하고 539와 1020에 충전하지 않는다
- **출처:** REQ-11, REQ-15, REQ-17, REQ-19, REQ-19-A1, REQ-20-A1, REQ-16

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SchedOutB` | `not SessionB and not RelayB` | 조건부 증명 |

### EVC-145 커넥터 B 예약을 끄면 충전 신청 끝내기

**While** `StartPressB`도 `ReleaseStartB`도 아닌 동안, **When** `SchedOnB`의 직전 값이 참이고 `SchedOnB`가 거짓이면, 제어기는 같은 `주기`에 `SessionB`를 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 예약을 끄면 끝 시각도 없어지므로 그대로 두면 비싼 낮까지 충전이 이어진다
- **검증:** 시험: 예약으로 충전 중 sched_on_b가 0이 된 주기에 relay_b가 0이고 lamp_b가 4이고 lock_b가 1이다. 그 뒤 카드 없이 시작 버튼을 새로 누르면 1이고 끝 시각이 지나도 계속 1이다
- **출처:** REQ-11, REQ-15, REQ-19, REQ-16-A5, REQ-16-A7

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(SchedOnB) and not SchedOnB and not StartPressB and not ReleaseStartB` | `not SessionB` | 조건부 증명 |

### EVC-146 커넥터 B 저절로 시작할 기회를 이미 썼는지 기억

제어기는 `SchedWinB`이고 `CarB`가 NoCar가 아니면 `SchedSeenB`를 참으로, 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 저절로 시작은 예약 시간 안에 차가 꽂혀 있는 첫 주기에 한 번만 일어난다. 그래서 카드로 멈추거나 과전류로 끊기거나 차가 다 찼거나 충전 중 차가 멈춘 뒤 예약 때문에 저절로 다시 붙지 않는다
- **검증:** 시험: 예약으로 충전 중 시작한 카드를 대어 멈추면 끝 시각까지 relay_b가 0이고 lamp_b가 1이며, 그 사이 카드를 뗐다 다시 댄 뒤 시작 버튼을 새로 누르면 1이다. 다음 날 시작 시각에는 저절로 1이다. 충전 중 car_b가 1이 되었다가 2가 되거나, 3이 되었다가 2가 되거나, 과전류로 끊긴 뒤에도 저절로 1이 되지 않는다. 시작 시각에 3이던 차가 10분 뒤 2가 되어도 1이 되지 않는다. car_b가 0이 되었다가 2가 되면 카드 등록이 없으므로 0이다
- **출처:** REQ-11, REQ-16, REQ-1-A2, REQ-2-A1, REQ-4-A1, REQ-9-A7, REQ-16-A2, REQ-20-A1, REQ-26-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(SchedSeenB, SchedWinB and CarB != 'NoCar')` | 증명됨 |

### EVC-147 커넥터 B 다 찼던 차가 옆 차에 양보할 시간 세기

**While** `SessionB`가 참이고 `RelayB`의 직전 값이 거짓인 동안, 제어기는 `NewBesideB`이고 `WasFullB`의 직전 값이 참이면 `YieldCountB`를 5990으로 하고, 아니면 직전 값보다 1 작게(최소 0) 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 다 찼던 차가 다시 요구할 때는 충전 중인 옆 차가 10분 동안 혼자 충전한 뒤에 끼어든다
- **검증:** 시험: A가 충전 중일 때 car_b가 3이다가 2가 되고 시작한 주기에 5990이고 그 뒤 주기마다 1씩 준다. A가 충전 중이 아닐 때 시작하면 0이고 바로 relay_b가 1이다
- **출처:** REQ-11, REQ-14-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SessionB and not pre(RelayB)` | `YieldCountB == (5990 if NewBesideB and pre(WasFullB) else max(pre(YieldCountB) - 1, 0))` | 조건부 증명 |

### EVC-148 커넥터 B 다 찬 뒤 아직 충전하지 않은 차 기억

제어기는 `CarB`가 Full이거나, `WasFullB`의 직전 값이 참이고 `CarB`가 NoCar가 아니고 `RelayB`가 거짓이면 `WasFullB`를 참으로, 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 다 찬 뒤 다시 요구하는 차인지 알아야 옆 차에 양보할지 정한다
- **검증:** 시험: car_b가 3인 주기에 참이고, 2로 바뀌어도 relay_b가 1이 되거나 car_b가 0이 될 때까지 참이다
- **출처:** REQ-11, REQ-14-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(WasFullB, CarB == 'Full' or (pre(WasFullB) and CarB != 'NoCar' and not RelayB))` | 조건부 증명 |

### EVC-149 커넥터 B 예약 시각을 기다리는 표시

**While** `SchedArmedB`이고 `CarB`가 NotReady이거나 Request인 동안, 제어기는 `LampB`를 Waiting으로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 예약이 걸려 있음을 표시등으로 알 수 있어야 예약이 안 먹은 줄 알고 전화하지 않는다
- **검증:** 시험: 예약 23:00~06:00, clock_min 1200, 카드가 등록되어 있고 car_b가 1이나 2이면 lamp_b가 4이고, 0이면 0, 3이면 3이다. 카드가 등록되어 있지 않으면 1이다. 잠겨 있지 않을 때 정지 버튼을 눌렀다 떼면 1이고 06:00에 다시 4이다. 시작과 끝이 같으면 잠겨 있지 않을 때 1이다
- **출처:** REQ-11, REQ-16, REQ-18, REQ-16-A3, REQ-16-A1, REQ-16-A6, REQ-20-A1, REQ-24

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SchedArmedB and CarB in {'NotReady','Request'}` | `LampB == 'Waiting'` | 조건부 증명 |

### EVC-150 커넥터 B 양보할 것이 없으면 양보 시간 지우기

**While** `SessionB`가 거짓이거나 `RelayB`의 직전 값이 참인 동안, 제어기는 `YieldCountB`를 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 신청이 끝났거나 이미 전기가 통했으면 끼어들기를 기다리는 일도 끝난다
- **검증:** 시험: 양보하는 중에 정지 버튼을 누른 주기에 0이고, 양보하는 중에 옆 차가 끝나 relay_b가 1이 된 다음 주기에 0이다
- **출처:** REQ-11, REQ-14-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not SessionB or pre(RelayB)` | `YieldCountB == 0` | 조건부 증명 |

### EVC-151 커넥터 B 예약으로 시작한 신청인지 기억

제어기는 `AutoStartB`이거나, `AutoReqB`의 직전 값과 `SessionB`의 직전 값이 모두 참이면 `AutoReqB`를 참으로, 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 예약으로 시작한 신청은 차가 늦게 준비되어도 살아 있어야 하고 시작 버튼으로 시작한 신청은 60초까지만 기다린다
- **검증:** 시험: 예약 시각에 car_b가 1이면 lamp_b가 4이고 60초가 지나도 4이다. 그때 정지 버튼을 눌렀다 떼고 카드를 댄 뒤 시작 버튼을 새로 누르면 601주기 뒤에 lamp_b가 1이다
- **출처:** REQ-11, REQ-16, REQ-18

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(AutoReqB, AutoStartB or (pre(AutoReqB) and pre(SessionB)))` | 조건부 증명 |

### EVC-152 커넥터 B 정지 버튼으로 다가오는 예약 시간 한 번 건너뛰기

제어기는 `SkipPressB`이면 `SchedSkipB`를 참으로 하고, `SkipPressB`가 아니면 직전 값을 그대로 유지하되 `SkipEndB`이거나 `SchedOnB`가 거짓이면 거짓으로 하고, `CarB`가 NoCar이면 앞의 것과 관계없이 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 시작 시각을 기다리는 동안 정지 버튼을 누른 사람은 이번 한 번만 충전하지 않으려는 것이다. 그다음 날 시작 시각에는 저절로 충전해야 한다
- **검증:** 시험: 예약 23:00~06:00을 켜고 카드를 등록했고 잠겨 있지 않고 car_b가 2인 채 22:00에 정지 버튼을 눌렀다 뗀다. 누른 주기부터 lamp_b가 1이고, 23:00부터 06:00까지 relay_b가 0이며, 06:00에 lamp_b가 4가 되고, 그날 23:00에 버튼 없이 relay_b가 1이다. 건너뛰는 새벽 1:00에 카드를 대고 시작 버튼을 누르면 relay_b가 1이고 06:00에 0이다. 22:30에 예약을 껐다 켜면 23:00에 1이다. 잠기지 않은 채 05:59에 누른 정지 버튼을 06:01까지 누르고 있어도 그날 23:00에 1이다
- **출처:** REQ-11, REQ-16-A1, REQ-16-A6, REQ-25-A3, REQ-20-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(SchedSkipB, CarB != 'NoCar' and (SkipPressB or (pre(SchedSkipB) and SchedOnB and not SkipEndB)))` | 조건부 증명 |

### EVC-153 커넥터 B 정지 버튼 상태 기억

제어기는 매 `주기`에 `StopHeldB`를 그 `주기`의 `StopBtnB`와 같은 값으로 두어야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 누르고 있는 동안이 아니라 새로 누른 순간에만 건너뛰기로 본다
- **검증:** 시험: 예약 시간 밖에서 정지 버튼을 누른 채로 있다가 카드가 등록된 뒤에도 계속 누르고 있으면 건너뛰기가 생기지 않고, 뗐다가 새로 누르면 생긴다
- **출처:** REQ-11, REQ-16-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `StopHeldB == StopBtnB` | 증명됨 |

### EVC-158 커넥터 B 커넥터에 카드 등록하기

제어기는 `CarB`가 NoCar이거나 `StopCancelB`이면 `OwnerB`를 0으로, 둘 다 아니고 `CardStartB`이면 `CardNow`와 같게 하고, 모두 아니면 직전 값을 유지해야 한다

- **분류:** 보안 · 필수 · EARS 상시
- **근거:** 등록된 카드를 댄 사람만 충전할 수 있고, 잠금을 풀고 충전을 멈출 카드가 무엇인지 알아야 한다. 앞 차의 등록으로 다음 차가 충전되면 안 된다
- **검증:** 시험: 카드 7을 대고 있는 동안 user_b는 0이고, 시작 버튼을 누른 주기에 7이다. 7을 다시 대어 멈춰도 7이고 car_b가 0이 된 주기에 0이다. 예약이 꺼져 있을 때 시작한 뒤 car_b가 1이라 기다리는 중에 정지 버튼을 누른 주기에 0이고, 같은 일이 예약 시간 안이면 7이다. 예약 시각을 기다리는 중에 정지 버튼을 눌러 건너뛰면 7이다. 카드 7이 등록되어 예약 시각을 기다릴 때 카드 8을 대고 시작 버튼을 눌러도 7이고, 8을 댄 뒤 10분 안에 옆 커넥터의 시작 버튼을 누르면 user_a가 8이다. 전원을 껐다 켜면 0이다
- **출처:** REQ-11, REQ-20, REQ-21, REQ-21-A1, REQ-20-A1, REQ-20-A2, REQ-23-A2, REQ-25-A3, REQ-26-A1, REQ-20-A6, REQ-20-A7

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `OwnerB == (0 if CarB == 'NoCar' or StopCancelB else CardNow if CardStartB else pre(OwnerB))` | 조건부 증명 |

### EVC-159 커넥터 B 커넥터 잠그고 풀기

제어기는 `CarB`가 NoCar가 아니고, `RelayB`가 참이거나 `LockB`의 직전 값이 참이면서 `UnlockTapB`가 아니면 `LockB`를 참으로, 아니면 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상시
- **근거:** 충전하는 동안 남이 커넥터를 빼지 못하게 하고, 시작할 때 카드를 댄 사람만 뺄 수 있게 한다
- **검증:** 시험: 카드 7로 시작해 relay_b가 1이 된 주기에 lock_b가 1이다. 과전류로 끊기거나 car_b가 3이나 1이 되거나 카드 8이나 99를 대도 1이고, 7을 뗐다 다시 댄 주기에 relay_b와 lock_b가 0이다. car_b가 0이 된 주기에 0이다. 시작했지만 집 전기가 모자라 한 번도 전기가 통하지 않은 동안은 0이다
- **출처:** REQ-11, REQ-22, REQ-23, REQ-23-A1, REQ-23-A2, REQ-23-A3, REQ-24-A1, REQ-25-A3, REQ-20-A2, REQ-23-A4, REQ-16-A10, REQ-16-A11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(LockB, CarB != 'NoCar' and (RelayB or (pre(LockB) and not UnlockTapB)))` | 조건부 증명 |

### EVC-160 커넥터 B 시작한 카드를 대면 충전 멈추기

**When** `UnlockTapB`이면, 제어기는 같은 `주기`에 `SessionB`를 거짓으로 해야 한다

- **분류:** 보안 · 필수 · EARS 이벤트
- **근거:** 충전을 시작한 사람은 언제든 멈출 수 있어야 하고, 전기가 통하는 채로 잠금이 풀리면 안 된다
- **검증:** 시험: 카드 7로 충전 중 7을 뗐다 다시 댄 주기에 relay_b가 0이고 offer_b_da가 0이고 lamp_b가 1이고 lock_b가 0이고 user_b가 7이다. 이어서 시작 버튼만 누르면 relay_b가 0이고, 카드를 뗐다 다시 댄 뒤 누르면 1이다. 카드 8을 대면 relay_b가 계속 1이다
- **출처:** REQ-11, REQ-23, REQ-23-A1, REQ-25, REQ-25-A1, REQ-26, REQ-23-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `UnlockTapB` | `not SessionB` | 조건부 증명 |

### EVC-161 커넥터 B 예약을 끄면 기다리던 차 바로 시작하기

**When** `ReleaseStartB`이면, 제어기는 같은 `주기`에 `SessionB`를 참으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 낮에 예약 시각을 기다리던 차의 예약을 끈 사람은 지금 충전하려는 것이다
- **검증:** 시험: 예약 23:00~06:00, clock_min 720, 카드가 등록되어 lamp_b가 4이고 car_b가 2이고 집 여유가 충분할 때 sched_on_b가 0이 된 주기에 버튼 없이 relay_b가 1이고 lock_b가 1이다. 카드가 등록되지 않았거나 건너뛰기로 했거나 어젯밤 주인이 충전 중에 카드로 멈췄으면 0이고 lamp_b가 1이다. 06:00에 충전이 저절로 끝난 뒤 주인이 카드로 풀기만 했으면 1이다
- **출처:** REQ-11, REQ-16-A7, REQ-16-A8, REQ-16-A9, REQ-16-A11, REQ-12-A5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `ReleaseStartB` | `SessionB` | 조건부 증명 |

### EVC-162 커넥터 B 잠겨 있지만 충전하지 않을 때의 표시

**While** `LockB`가 참이고 `RelayB`가 거짓이고 `CarB`가 NotReady이거나 Request인 동안, 제어기는 `LampB`를 Waiting으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 빼도 되는 줄 알고 잡아당기다가 커넥터가 망가지는 일을 막는다
- **검증:** 시험: 충전 중 과전류로 끊기거나 car_b가 1이 되거나 예약을 끄거나 끝 시각이 되면 lock_b가 1인 동안 lamp_b가 4이다
- **출처:** REQ-11, REQ-24, REQ-24-A1, REQ-25-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `LockB and not RelayB and CarB in {'NotReady','Request'}` | `LampB == 'Waiting'` | 조건부 증명 |

### EVC-163 커넥터 B 주인이 카드로 멈춘 것 기억

**While** `SessionB`가 거짓인 동안, 제어기는 `CarB`가 NoCar이거나 `CardStartB`이면 `OwnerStopB`를 거짓으로 하고, 둘 다 아니면 `UnlockTapB`이면서 `SessionB`의 직전 값이 참이거나 `OwnerStopB`의 직전 값이 참일 때 참으로, 아닐 때 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 주인이 스스로 멈춘 차가 예약을 껐다고 저절로 다시 충전되면 안 된다
- **검증:** 시험: 카드 7로 충전 중 7을 다시 댄 주기에 참이고, 다음 날 시작 시각에 저절로 충전한 주기에 거짓이다. 06:00에 끊긴 뒤 7을 대어 잠금만 풀면 거짓이다. 멈춘 뒤 낮에 7을 다시 대고 시작 버튼을 눌러 등록하면 거짓이다
- **출처:** REQ-11, REQ-16-A9, REQ-16-A11, REQ-20-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not SessionB` | `iff(OwnerStopB, CarB != 'NoCar' and not CardStartB and ((UnlockTapB and pre(SessionB)) or pre(OwnerStopB)))` | 조건부 증명 |

### EVC-164 커넥터 B 다시 시작하면 멈춘 것 지우기

**While** `SessionB`가 참인 동안, 제어기는 `OwnerStopB`를 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 새 충전이 시작되면 앞에서 멈춘 일은 끝난 것이다
- **검증:** 시험: 주인이 카드로 멈춘 차가 다음 날 시작 시각에 저절로 충전한 주기에 거짓이다
- **출처:** REQ-11, REQ-16-A9

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SessionB` | `not OwnerStopB` | 조건부 증명 |

## 증명된 성질

| ID | 성질 | 식 | 판정 |
|---|---|---|---|
| EVC-P101 | 직전 주기에 잠기지 않은 커넥터에서 정지 버튼이 눌려 있었고 이번 주기에 시작 버튼이 눌려 있지 않으면 전기가 통하지 않는다. 다만 예약으로 저절로 시작하는 때(AutoStartB)와 예약을 꺼서 시작하는 때(ReleaseStartB)는 뺀다 | `implies(pre(StopBtnB) and not pre(LockB) and not StartBtnB and not AutoStartB and not ReleaseStartB, not RelayB)` | 증명됨 (2단계 귀납) |
| EVC-P102 | 직전 주기에 잠겨 있지 않던 커넥터는 정지 버튼이 눌려 있으면 전기가 통하지 않고 차에 내주는 전류도 0이다 | `implies(StopBtnB and not pre(LockB), not RelayB and OfferB == 0)` | 증명됨 (1단계 귀납) |
| EVC-P103 | 전기가 새로 통하기 시작하는 것은 차가 충전을 요구하고 있고 이번 주기에 시작(StartPressB)이나 예약(AutoStartB)이나 예약 끄기(ReleaseStartB)로 시작했거나 직전 주기에 신청이 살아 있었고 차가 준비되기를 60초(600주기) 넘게 기다리지 않았을 때뿐이다 | `implies(RelayB and not pre(RelayB), CarB == 'Request' and (StartPressB or AutoStartB or ReleaseStartB or (pre(SessionB) and WaitCountB <= 600)))` | 증명됨 (1단계 귀납) |
| EVC-P104 | 차에 내주는 전류는 언제나 케이블이 버티는 전류를 넘지 않는다 | `OfferB <= CableB` | 증명됨 (1단계 귀납) |
| EVC-P105 | 직전 주기에 전기가 통하고 있었고 그때까지 과전류가 50주기 이상 이어졌는데 이번 주기의 측정 전류도 직전 주기에 내준 전류보다 1.0A 넘게 많으면 이번 주기에 전기가 통하지 않는다 | `implies(pre(RelayB) and pre(OverCountB) >= 50 and MeasB > pre(OfferB) + 10, not RelayB)` | 증명됨 (1단계 귀납) |
| EVC-P107 | 차가 다 찼다고 하면 전기가 통하지 않으며 완료 표시는 차가 다 찼다고 할 때만 나오고 그때는 언제나 나온다 | `implies(CarB == 'Full', not RelayB) and iff(LampB == 'Done', CarB == 'Full')` | 증명됨 (1단계 귀납) |
| EVC-P108 | 커넥터 B가 예약 시간 밖(SchedOutB)이 아니고 옆 차에 양보할 시간(YieldCountB)이 남아 있지 않고 차가 충전을 요구하고 집 전류 센서가 정상이며 집 여유(HomeRoom)가 6A 이상이고 두 커넥터가 모두 전기를 받을 차례(Both)는 아니고 집 전기가 모자란 뒤의 10초 기다림이 남아 있지 않고 길게 쉬는 중(RestBlockB)도 쉬는 중의 취소(직전 주기에 PausedB)도 과전류로 끊는 때도 아니면 시작한 주기에 전기가 통하고 내주는 전류가 0보다 크다 | `implies(StartPressB and not SchedOutB and YieldCountB == 0 and CarB == 'Request' and HomeLoad >= 0 and HomeLoad <= 1000 and HomeRoom >= 60 and not Both and pre(HoldCountB) == 0 and not RestBlockB and not pre(PausedB) and not OverTripB, RelayB and OfferB > 0)` | 증명됨 (1단계 귀납) |
| EVC-P109 | 전기가 통하다가 끊긴 주기에 집 전기가 모자라지도 않고(HomeShort가 아니고) 새로 시작하지도 않았으면 충전 신청이 남아 있지 않다 | `implies(pre(RelayB) and not RelayB and not HomeShort and not StartPressB, not SessionB)` | 증명됨 (2단계 귀납) |
| EVC-P110 | 직전 주기부터 눌려 있던 시작 버튼이고 직전 주기에 살아 있던 충전 신청이 없으면 전기가 새로 통하는 것은 예약으로 저절로 시작한 때(AutoStartB)나 예약을 꺼서 시작한 때(ReleaseStartB)뿐이다 | `implies(RelayB and not pre(RelayB) and pre(StartHeldB) and not pre(SessionB), AutoStartB or ReleaseStartB)` | 증명됨 (1단계 귀납) |
| EVC-P113 | 커넥터 B에 전기가 통하는 동안 내주는 전류는 다음 가운데 하나이다. 자기 케이블이 버티는 값, 집 여유(HomeRoom) 전부, 둘로 나누는 때(Split)의 집 여유 절반(버림)이나 A의 케이블이 버티는 값, 직전 주기에 전기가 통하던 커넥터의 그때 몫(RoomB나 RoomA)보다 0.1A 올린 값, 직전 주기의 몫이 6A보다 작았다가 혼자가 되어 바로 올린 6A | `implies(RelayB, OfferB == CableB or OfferB == HomeRoom or (Split and (OfferB == HomeRoom // 2 or OfferB == CableA)) or (pre(RelayB) and OfferB == pre(RoomB) + 1) or (Both and pre(RelayA) and OfferB == pre(RoomA) + 1) or (OfferB == 60 and not Split and pre(RelayB) and pre(RoomB) < 60))` | 증명됨 (1단계 귀납) |
| EVC-P114 | 커넥터 B에서 충전 중이던 차가 계속 충전을 요구하고 시작한 카드를 새로 대지 않았고(UnlockTapB가 아님) 집 전류 센서가 정상이며 집 여유(HomeRoom)가 6A 이상이고 과전류로 끊는 때도 예약 시간 밖(SchedOutB)도 예약을 끈 때도 아니면 옆 커넥터와 관계없이 전기가 계속 통한다 | `implies(pre(RelayB) and CarB == 'Request' and HomeLoad >= 0 and HomeLoad <= 1000 and HomeRoom >= 60 and not UnlockTapB and not OverTripB and not SchedOutB and not (pre(SchedOnB) and not SchedOnB), RelayB)` | 증명됨 (2단계 귀납) |
| EVC-P115 | 직전 주기에 신청이 살아 있었고 차가 직전 주기에도 이번 주기에도 충전을 요구하면 듣는 정지 버튼(StopActB)이나 시작한 카드(UnlockTapB)나 과전류나 쉬는 중의 취소(RestCancelB)로 끝나거나 예약 시간 밖(SchedOutB)이거나 예약을 끈 때가 아닌 한 신청이 계속 살아 있다 | `implies(pre(SessionB) and pre(CarB) == 'Request' and CarB == 'Request' and not StopActB and not UnlockTapB and not OverTripB and not RestCancelB and not SchedOutB and not (pre(SchedOnB) and not SchedOnB), SessionB)` | 증명됨 (1단계 귀납) |
| EVC-P116 | 신청이 살아 있고 전기가 통하지 않던 중에 차가 충전을 요구하고 집 전류 센서가 정상이며 집 여유(HomeRoom)가 6A 이상인데도 커넥터 B에 전기가 통하지 않으면 B의 10초 기다림의 남은 주기가 줄어들거나 B가 길게 쉬는 중(RestBlockB)이거나 B가 충전할 수 있는 옆 차에 양보하는 중(YieldingB)이거나 두 번째로 붙기를 기다리기 시작했거나 그 남은 주기(JoinWait)가 줄어든다 | `implies(pre(SessionB) and not pre(RelayB) and SessionB and CarB == 'Request' and HomeLoad >= 0 and HomeLoad <= 1000 and HomeRoom >= 60 and not RelayB, HoldCountB < pre(HoldCountB) or RestBlockB or YieldingB or (Both and not pre(Both)) or JoinWait < pre(JoinWait))` | 증명됨 (1단계 귀납) |
| EVC-P118 | 직전 주기에 충전하다가 쉬는 중이었고 차가 꽂혀 있으며 다 차지 않았고 시작한 카드를 새로 대지 않았고 시작도 일어나지 않았고 예약 시간 밖(SchedOutB)도 예약을 끈 때도 아니면, 정지 버튼을 눌러도, 차가 준비되었든 아니든 신청이 계속 살아 있다. 쉬는 중인 커넥터는 언제나 잠겨 있다 | `implies(PausedB, LockB) and implies(pre(PausedB) and CarB in {'NotReady','Request'} and not UnlockTapB and not StartPressB and not SchedOutB and not (pre(SchedOnB) and not SchedOnB), SessionB)` | 증명됨 (2단계 귀납) |
| EVC-P121 | 직전 주기에 쉬는 중이던 커넥터 B에서 시작 버튼을 새로 누르면 신청이 없어지고 전기가 통하지 않으며 신청이 없던 커넥터는 시작이나 예약(AutoStartB)이나 예약 끄기(ReleaseStartB)로 시작이 일어나기 전에는 전기가 통하지 않는다 | `implies(pre(PausedB) and StartBtnB and not pre(StartHeldB), not SessionB and not RelayB) and implies(not pre(SessionB) and not StartPressB and not AutoStartB and not ReleaseStartB, not RelayB)` | 증명됨 (2단계 귀납) |
| EVC-P122 | 커넥터 A가 충전 중일 때 커넥터 B에 전기가 새로 통하면 직전 주기에 이미 둘로 나누는 때(Split)였고 두 번째를 기다리는 남은 주기가 1이었다 | `implies(RelayB and not pre(RelayB) and pre(RelayA) and RelayA, pre(Both) and pre(JoinWait) == 1)` | 증명됨 (2단계 귀납) |
| EVC-P125 | 두 커넥터에 모두 전기가 통하고 있었고 B의 전류를 낮춘 지 5초(50주기)가 지났는데 B의 차가 내준 전류보다 1.0A 넘게 써서 다른 전기 제품과 두 차가 쓰는 전류의 합이 집 한도(LimitUse)를 넘으면 그 주기에 B의 전기가 끊긴다 | `implies(pre(RelayB) and pre(RelayA) and pre(DropAgeB) >= 50 and MeasB > pre(OfferB) + 10 and LastLoad + MeasB + MeasA > LimitUse, not RelayB)` | 증명됨 (1단계 귀납) |
| EVC-P126 | 예약이 켜져 있으면 예약 시작 시각부터 끝 시각 바로 앞까지가 아닌 모든 시각에 전기가 통하지 않고 내주는 전류가 0이다. 끝 시각이 시작 시각보다 작으면 다음 날의 끝 시각이고, 두 시각이 같으면 모든 시각이 여기에 든다 | `implies(SchedOnB and ((SchedBeginB <= SchedEndB and (Clock < SchedBeginB or Clock >= SchedEndB)) or (SchedBeginB > SchedEndB and Clock < SchedBeginB and Clock >= SchedEndB)), not RelayB and OfferB == 0)` | 증명됨 (1단계 귀납) |
| EVC-P127 | 예약 시간 안에 차가 충전을 요구하고 집 전류 센서가 정상이며 집 여유(HomeRoom)가 6A 이상이고 신청이 살아 있거나 저절로 시작할 기회가 남아 있으면(직전 주기에 카드가 등록되어 있었고 신청도 SchedSeenB도 SchedSkipB도 없었고 듣는 정지 버튼도 시작한 카드를 새로 댄 것도 아님), 전기가 통하거나, 집 전기가 모자란 뒤의 기다림(많아야 10초)이 남았거나, 길게 쉬는 중이거나(1시간 안에 세 번째 이상 쉰 뒤 쉬기 시작한 지 5분이 지나지 않음), 옆 커넥터 때문에 차례를 기다린다(옆에 전기가 통하면서 순서를 기다리는 주기나 양보할 주기가 남음). 또 두 커넥터에 양보할 주기가 함께 남아 서로 기다리는 일은 없다 | `(YieldCountB == 0 or YieldCountA == 0) and implies(SchedWinB and CarB == 'Request' and HomeLoad >= 0 and HomeLoad <= 1000 and HomeRoom >= 60 and (SessionB or (pre(OwnerB) != 0 and not pre(SessionB) and not pre(SchedSeenB) and not pre(SchedSkipB) and not StopActB and not UnlockTapB)), RelayB or HoldCountB > 0 or (LongRestB and RestAge1B < 3000) or (RelayA and (JoinWait > 0 or YieldCountB > 0)))` | 증명됨 (2단계 귀납) |
| EVC-P128 | 직전 주기에도 이번 주기에도 예약 시간 안이고 차가 꽂혀 있으면(직전 주기는 SchedSeenB로 앎), 신청이 없던 커넥터에는 시작(StartPressB)하지 않는 한 전기가 통하지 않는다. 그런 주기에는 어떻게 끊었는지와 관계없이 SchedSeenB가 참으로 남는다 | `implies(SchedWinB and CarB != 'NoCar', SchedSeenB) and implies(pre(SchedSeenB) and not pre(SessionB) and not StartPressB, not RelayB)` | 증명됨 (2단계 귀납) |
| EVC-P129 | 카드가 등록되어 있고 잠기지 않은 커넥터에 차가 꽂힌 채 시작 시각을 기다리는 동안(SchedWaitB) 정지 버튼을 새로 누르면 건너뛰기(SchedSkipB)가 생긴다. 건너뛰기가 있는 동안에는 시작 버튼으로 한 신청 없이 전기가 새로 통하지 않는다. 건너뛰기는 차가 꽂혀 있고 예약이 켜져 있으면 예약 시간이 시작될 때와 이어지는 동안 남고, 예약 시간이 끝난 첫 주기(직전 주기에 SchedSeenB)에 정지 버튼을 새로 누르지 않으면 없어진다 | `implies(SchedWaitB and CarB != 'NoCar' and pre(OwnerB) != 0 and not pre(LockB) and StopBtnB and not pre(StopHeldB), SchedSkipB) and implies(pre(SchedSkipB) and not pre(SessionB) and not StartPressB, not RelayB) and implies(pre(SchedSkipB) and SchedWinB and CarB != 'NoCar', SchedSkipB) and implies(pre(SchedSeenB) and SchedOutB and not (StopBtnB and not pre(StopHeldB)), not SchedSkipB)` | 증명됨 (1단계 귀납) |
| EVC-P136 | 주인이 카드로 멈춘 차(직전 주기에 OwnerStopB가 참)는 시작(StartPressB)하거나 예약 시각에 저절로 시작(AutoStartB)하지 않으면 전기가 통하지 않는다. 전기가 통하던 커넥터에서 시작한 카드를 새로 대면 차가 꽂혀 있는 한 OwnerStopB가 참이 된다 | `implies(pre(OwnerStopB) and not StartPressB and not AutoStartB, not RelayB) and implies(pre(RelayB) and pre(LockB) and CardId == pre(OwnerB) and CardId != 0 and pre(CardHeld) != CardId and CarB != 'NoCar', OwnerStopB)` | 증명됨 (2단계 귀납) |
| EVC-P130 | 전기가 통하거나 신청이 살아 있거나 잠긴 커넥터에는 언제나 등록된 카드의 번호가 있고, 차가 꽂혀 있는 동안 등록된 카드가 다른 카드로 바뀌지 않고, 차가 없는 커넥터에는 카드 등록이 남아 있지 않다. 카드 등록이 새로 생기거나 바뀌는 것은 시작 버튼을 새로 눌렀고, 그 카드를 지금 대고 있거나 그 카드가 직전 주기까지 시작을 기다리던 카드(PendCard)로서 새로 댄 지 10분(6000주기)을 넘지 않았을 때뿐이다 | `implies(RelayB or SessionB or LockB, OwnerB >= 1 and OwnerB <= 50) and implies(CarB == 'NoCar', OwnerB == 0) and implies(pre(OwnerB) != 0 and OwnerB != 0, OwnerB == pre(OwnerB)) and implies(OwnerB != 0 and OwnerB != pre(OwnerB), StartBtnB and not pre(StartHeldB) and (CardId == OwnerB or (pre(PendCard) == OwnerB and pre(PendAge) + 1 <= 6000)))` | 증명됨 (2단계 귀납) |
| EVC-P131 | 충전하다가 쉬는 중인 커넥터는 신청이 살아 있고 잠겨 있다. 잠긴 커넥터의 표시등은 차가 다 찼을 때의 완료를 빼면 충전 중이나 기다리는 중뿐이고, 차에 전기가 통하는 커넥터는 언제나 잠겨 있다 | `implies(PausedB, LockB and SessionB) and implies(LockB, LampB in {'Charging','Waiting'} or (CarB == 'Full' and LampB == 'Done')) and implies(RelayB, LockB)` | 증명됨 (2단계 귀납) |
| EVC-P132 | 잠금이 풀리는 것은 차 없음이 되었거나 카드 리더에 그 커넥터에 등록된 카드가 닿아 있을 때뿐이다 | `implies(pre(LockB) and not LockB, CarB == 'NoCar' or (CardId != 0 and CardId == pre(OwnerB)))` | 증명됨 (1단계 귀납) |
| EVC-P133 | 전기가 통하던 커넥터에서, 등록된 카드가 리더에 닿아 있지 않고 차가 계속 충전을 요구하고 집 전기가 모자라지 않고(HomeShort가 아님) 과전류로 끊는 때도 예약 시간 밖도 예약을 끈 때도 아니면, 정지 버튼이나 시작 버튼을 어떻게 누르든 전기가 계속 통한다 | `implies(pre(RelayB) and CardId != pre(OwnerB) and CarB == 'Request' and not HomeShort and not OverTripB and not SchedOutB and not (pre(SchedOnB) and not SchedOnB), RelayB)` | 증명됨 (2단계 귀납) |
| EVC-P134 | 잠긴 커넥터에 등록된 카드를 새로 대면 그 주기에 전기가 끊기고 잠금이 풀리며, 차가 꽂혀 있으면 카드 등록은 그대로 남는다 | `implies(pre(LockB) and CardId == pre(OwnerB) and CardId != 0 and pre(CardHeld) != CardId, not RelayB and not LockB and (CarB == 'NoCar' or OwnerB == pre(OwnerB)))` | 증명됨 (1단계 귀납) |

## 상황 예

사람이 보지 않고 자동 보관한 상황 80개는 `situations/EVC-CONB.yaml`에 있습니다. 결과가 바뀌면 빌드가 알려 줍니다.

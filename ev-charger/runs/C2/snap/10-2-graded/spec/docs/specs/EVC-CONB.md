<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# EVC-CONB 커넥터 B 충전 제어

커넥터 B는 커넥터 A와 똑같이 움직인다. 이 문서는 EVC-CON의 A와 B를 서로 바꾼 것이고 요구사항 번호는 100을 더한 것이다(EVC-010은 EVC-110). 다른 점은 넷이다. (1) 둘 다 전기가 통하지 않던 때 함께 붙을 차례가 되면 언제나 A가 먼저이고 B가 두 번째이다(MayRunA와 MayRunB의 정의). (2) 둘 다 태양광 모드인데 남는 전기로 한 대만 충전할 수 있고 어느 쪽도 먼저 충전하던 것이 아니거나 둘 다 보탠 시간을 다 썼으면 A가 충전하고 B가 기다린다(SunPairA와 SunPairB의 정의). (3) 두 우선 충전 버튼이 같은 주기에 눌리면 A에 우선이 걸린다(PrioTakeA와 PrioTakeB의 정의). (4) 두 커넥터를 함께 시험하는데 충전기 몫이 12A보다 작아지면 A만 이어 간다(TestRoomA와 TestRoomB의 정의). 두 커넥터가 함께 쓰는 값은 EVC-CON에만 있다. LastLoad(EVC-028), BadCount(EVC-029), Both(EVC-038과 EVC-039), LimitUse(EVC-040), JoinWait(EVC-041), CardHeld(EVC-054), PendCard(EVC-055), PendAge(EVC-056), CardMsg(EVC-057), ResetHeld(EVC-069), BootAge(EVC-089), ResumeGap(EVC-090), ResumeBFirst(EVC-096), ServiceOn(EVC-201)이다. 그래서 EVC-128, EVC-129, EVC-138, EVC-139, EVC-140, EVC-141, EVC-154, EVC-155, EVC-156, EVC-157, EVC-169는 없다. EVC-108, EVC-109, EVC-123, EVC-124, EVC-125, EVC-182도 A에 없는 번호이므로 없다. 계산 순서는 EVC-CON에 있다.

상태: active · 요구사항 87개 · 계약이 있는 요구사항 87개

## 요구사항

### EVC-101 커넥터 B 시작 버튼 상태 기억

제어기는 매 `주기`에 `StartHeldB`를 그 `주기`의 `StartBtnB`와 같은 값으로 두어야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 누르고 있는 동안이 아니라 새로 누르는 순간을 시작으로 본다. 전원이 들어올 때 이미 눌려 있던 것은 뗐다 다시 눌러야 시작이다
- **검증:** 시험: 예약이 꺼져 있을 때 등록된 카드를 대 두었더라도 시작 버튼을 누른 채 전원을 켜면 충전이 시작되지 않고, 시작 버튼을 뗐다 다시 누르면 시작된다
- **출처:** REQ-11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `StartHeldB == StartBtnB` | 증명됨 |

### EVC-102 커넥터 B 시작하면 충전 신청 받기

**While** `CarB`가 NotReady이거나 Request이고 `OverTripB`가 아니고 `RestCancelB`가 아니고, `SvcStopB`가 아니고, `SchedOutB`가 아니거나 `PrioOnB`인 동안, **When** `StartPressB`가 일어나면, 제어기는 같은 `주기`에 `SessionB`를 참으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 차를 꽂고 카드를 댄 뒤 시작 버튼을 누르면 충전이 시작되어야 하고, 차가 준비되기 전이나 집 전기가 모자랄 때 누른 것도 기억해야 한다
- **검증:** 시험: 집 여유가 6A 이상이고 car_b가 2이고 카드 7을 댔다 뗀 뒤 시작 버튼을 누르면 같은 주기에 relay_b가 1이다. 카드를 대지 않았거나 99를 댔으면 시작 버튼을 눌러도 relay_b가 0이고 lamp_b가 1이다. car_b가 1이거나 집 여유가 6A보다 작을 때 시작하면 같은 주기에 relay_b가 0이고 lamp_b가 4이다. 과전류로 끊겨 잠긴 채이면 카드를 대지 않고 시작 버튼만 새로 눌러도 relay_b가 1이다
- **출처:** REQ-11, REQ-19, REQ-19-A1, REQ-16-A6, REQ-16-A9, REQ-20-A6, REQ-20-A7, REQ-20, REQ-20-A4, REQ-21-A1, REQ-26-A1, REQ-9-A8, REQ-30-A2, REQ-16-A15, REQ-28-A3, REQ-26-A2, REQ-43, REQ-52-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `StartPressB and CarB in {'NotReady','Request'} and not OverTripB and not RestCancelB and not SvcStopB and (not SchedOutB or PrioOnB)` | `SessionB` | 조건부 증명 |

### EVC-103 커넥터 B 잠기지 않은 커넥터의 정지 버튼

**If** `StopActB`가 참이고, `StopEatB`가 거짓이거나 `SkipPressB`이거나 `SvcOnB`의 직전 값이 참이면, 제어기는 같은 `주기`에 `SessionB`를 거짓으로 하고 `RelayB`를 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 이상 상황
- **근거:** 아직 전기가 통한 적이 없어 잠기지 않은 커넥터에서는 누구나 신청을 취소할 수 있다. 한 번이라도 충전을 시작해 잠긴 커넥터는 시작할 때 카드를 댄 사람만 멈출 수 있다(EVC-160)
- **검증:** 시험: 시작한 뒤 car_b가 1이라 기다리는 중에 stop_btn_b가 1이 된 주기에 lamp_b가 1이고, 뗀 뒤 car_b가 2가 되어도 relay_b가 0이다. 카드 7로 시작해 충전 중에는 stop_btn_b가 1이어도 relay_b가 계속 1이고 lock_b가 1이다
- **출처:** REQ-11, REQ-23-A4, REQ-3-A3, REQ-3-A4, REQ-23-A1, REQ-25, REQ-25-A1, REQ-25-A3, REQ-26, REQ-26-A1, REQ-28-A2, REQ-36-A3, REQ-55, REQ-55-A3, REQ-53-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `StopActB and (not StopEatB or SkipPressB or pre(SvcOnB))` | `not SessionB and not RelayB` | 조건부 증명 |

### EVC-104 커넥터 B 다 찬 차의 충전 신청 끝내기

**When** `CarB`가 Full이면, 제어기는 같은 `주기`에 `SessionB`를 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 차가 다 찼다고 하면 충전을 끊고, 다시 요구해도 저절로 충전하지 않는다
- **검증:** 시험: 충전 중 car_b가 3이 된 주기에 relay_b가 0이고, 그 뒤 car_b가 2로 바뀌어도 새로 시작하기 전에는 0이다. 두 경우 모두 lock_b는 1이다
- **출처:** REQ-11, REQ-44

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
- **출처:** REQ-11, REQ-4-A1, REQ-6-A11, REQ-35-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `OverCountB == (min(pre(OverCountB) + 1, 51) if OverB else 0)` | 조건부 증명 |

### EVC-107 커넥터 B 과전류이면 충전 끊기

**If** `OverCountB`가 50보다 크거나 `HomeOverB`이면, 제어기는 같은 `주기`에 `SessionB`를 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 이상 상황
- **근거:** 과전류가 이어지면 케이블이 과열되거나 집 전체 한도를 넘은 채로 남을 수 있다. 두 대가 함께 충전하는데 줄이는 중도 아닌 차가 집 한도를 넘기면 차단기가 떨어지기 전에 바로 끊는다. 신청을 지우므로 새로 시작해야 다시 충전한다
- **검증:** 시험: 집 여유가 충분할 때 16A를 내주는 중에 측정값 17.1A가 50주기 이어지면 relay_b가 계속 1이고, 51번째 주기에 0이다. 그다음 주기에 시작 버튼을 새로 누르면 카드 없이 바로 1이다. 한도 40.0A에서 32.0A로 충전 중 home_load_da가 200이 되었는데 meas_b_da가 320에 머물면 줄인 주기 다음부터 세어 51번째 주기에 0이고, meas_b_da가 205나 210에 머물면 계속 1이다. 한도 40.0A, home_load_da 320에서 둘이 40씩 5초 넘게 그대로 충전하던 중 meas_b_da가 60, meas_a_da가 40이 되면(집 전체 42.0A) 그 주기에 relay_b가 0이고 lamp_b가 4이며 relay_a는 계속 1이다. 같은 때 meas_a_da가 20이면(집 전체 40.0A) 51번째 주기에 0이다. 둘로 나누느라 40으로 낮춘 지 1초 된 때라면 그 주기에는 relay_b가 1이다. 한도 40.0A, home_load_da 200에서 B가 혼자 200으로 충전 중 meas_b_da가 211이 이어지면(집 전체 41.1A) 50주기까지 relay_b가 1이고 51번째 주기에 0이다
- **출처:** REQ-11, REQ-6-A13, REQ-6-A14, REQ-6-A15, REQ-56-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `OverCountB > 50 or HomeOverB` | `not SessionB` | 조건부 증명 |

### EVC-110 커넥터 B 전원 릴레이 붙이기

**While** `ReadyB`이고 `MayRunB`인 동안, 제어기는 `RelayB`를 참으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 신청이 있고 차가 충전을 요구하고 집에 6A 이상 여유가 있고 자기 기다림이 끝났으면 전기가 통해야 한다. 이미 충전 중인 쪽은 옆에 차가 와도 끊지 않는다
- **검증:** 시험: 집 여유가 충분하고 혼자일 때, car_b가 2일 때 시작(카드를 댄 뒤 시작 버튼)한 주기에 relay_b가 1이다. 기다리는 중에 60초 안에 car_b가 2가 되면 같은 주기에 1이다. 한도 40.0A에서 충전 중에 home_load_da가 340이 되어도(여유 정확히 6.0A) relay_b가 계속 1이고 offer_b_da가 60이다. A가 충전 중일 때 다 찬 적이 없는 차로 B를 시작하면 시작한 주기에 offer_a_da가 낮아지고 그 주기부터 세어 10주기 뒤에 relay_b가 1이며, 그 전에는 relay_b가 0이고 lamp_b가 4이다. A가 5분 쉬는 중일 때 B를 시작하면 그 주기에 relay_b가 1이다. A가 충전 중이고 B의 차가 3이다가 2가 된 뒤 B를 시작하면 5990주기 동안 offer_a_da가 그대로이고 relay_b가 0이며, 5990주기 뒤에 offer_a_da가 낮아지고 6000주기(10분) 뒤에 relay_b가 1이다. 그 사이 A가 끝나면 그 주기에 relay_b가 1이다. 태양광 모드이고 solar_spare_da가 60이면 시작한 주기에 relay_b가 1이고 59이면 0이며 lamp_b가 4이다. 예약 시간 안이면 solar_spare_da가 0이어도 1이다
- **출처:** REQ-48-A1, REQ-49-A1, REQ-45, REQ-49, REQ-11, REQ-14, REQ-12-A1, REQ-12-A2, REQ-14-A1, REQ-14-A2, REQ-14-A4, REQ-12-A4, REQ-16, REQ-18, REQ-18-A1, REQ-16-A7, REQ-26-A1, REQ-12-A5, REQ-29, REQ-31, REQ-12-A7, REQ-36, REQ-37, REQ-41-A4, REQ-54, REQ-55, REQ-56, REQ-56-A2, REQ-56-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `ReadyB and MayRunB` | `RelayB` | 조건부 증명 |

### EVC-111 커넥터 B 내주는 전류의 크기

**While** `ChargeOnB`가 참인 동안, 제어기는 `OfferB`를 그 `주기`의 `CableB`와 `RoomB`와 `HotCapB` 가운데 가장 작은 값과 같게 해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 케이블이 버티는 값과 집 전체 한도를 넘기지 않으면서 가장 빨리 충전한다.
- **검증:** 시험: 뜨겁지 않고 집 여유가 충분하면 offer_b_da가 그 주기의 cable_b_da와 같다 (60, 160, 320에서 확인). 케이블 32.0A, 한도 40.0A에서 시작한 주기에 home_load_da가 100이면 300, 80이면 320, 0이면 320, 340이면 60이다. 충전 중 100에서 200이 된 주기에 바로 200이 된다
- **출처:** REQ-11, REQ-12, REQ-13, REQ-12-A1, REQ-6-A11, REQ-31, REQ-32

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `ChargeOnB` | `OfferB == min(min(CableB, RoomB), HotCapB)` | 조건부 증명 |

### EVC-112 커넥터 B 충전 중 전류의 하한

**While** `ChargeOnB`가 참이고 `Split`이 아닌 동안, 제어기는 `OfferB`를 6A(값 60) 이상으로 해야 한다

- **분류:** 제약 · 필수 · EARS 상태
- **근거:** 차들이 6A보다 낮은 전류로는 제대로 충전하지 못한다
- **검증:** 시험: relay_b가 1이고 혼자 충전하는 모든 주기에 offer_b_da가 60 이상이다. 둘이 5.0A씩 충전하다가 A를 정지하면 그 주기에 offer_b_da가 60이다
- **출처:** REQ-11, REQ-5, REQ-12-A1, REQ-12-A4, REQ-31, REQ-31-A1, REQ-35, REQ-37, REQ-36-A1, REQ-41-A5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `ChargeOnB and not Split` | `OfferB >= 60` | 조건부 증명 |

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

**While** `ChargeOnB`가 참인 동안, 제어기는 `LampB`를 Charging으로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 충전이 시작되었음을 알린다
- **검증:** 시험: relay_b가 1인 모든 주기에 lamp_b가 2이다
- **출처:** REQ-11, REQ-12-A2, REQ-24, REQ-54-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `ChargeOnB` | `LampB == 'Charging'` | 조건부 증명 |

### EVC-116 커넥터 B 기다리는 중 표시

**While** `SessionB`가 참이고 `ChargeOnB`가 거짓인 동안, 제어기는 `LampB`를 Waiting으로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 신청은 받았고 차나 집 전기의 여유를 기다리고 있음을 알린다
- **검증:** 시험: car_b가 1일 때 시작한 주기부터 60초까지 lamp_b가 4이고, 60초가 지난 주기에 1이다. 집 전기가 모자라 쉬는 동안과 여유가 돌아온 뒤 다시 충전하기 전까지 lamp_b가 4이다
- **출처:** REQ-11, REQ-36

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SessionB and not ChargeOnB` | `LampB == 'Waiting'` | 조건부 증명 |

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

**While** `TestOnB`가 거짓이면서, `SessionB`가 거짓이거나 `CarB`가 Request가 아니거나 `HomeShort`이거나 `RestWaitB`이거나 `YieldingB`이거나 `TestHoldB`이거나 `MayRunB`가 아닌 동안, 제어기는 `RelayB`를 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 신청이 없거나 차가 충전을 요구하지 않으면 전기가 통하면 안 된다. 정전 전의 충전을 이어받은 때(EVC-191)가 아니면 전원이 들어와도 신청이 없으므로 저절로 충전하지 않는다. 집 여유가 6A보다 작거나 센서의 정상값이 60초 넘게 없으면 쉰다. 두 대가 함께일 때도 6A보다 작아졌을 때만 쉰다. 두 번째 릴레이는 먼저 차가 전류를 줄일 시간을 준 뒤에 붙여야 한도를 넘지 않는다
- **검증:** 시험: 충전 중 car_b가 1이나 0이나 3이 된 주기에 relay_b가 0이다. 한도 40.0A에서 충전 중 home_load_da가 341이 된 주기에 relay_b가 0이고 offer_b_da가 0이고 lamp_b가 4이다. home_load_da가 200이다가 -1이나 1001처럼 범위를 벗어나면 600주기까지는 relay_b가 1이고 offer_b_da가 200이며 601번째 주기에 relay_b가 0이고 lamp_b가 4이다. 켜진 뒤 범위 안의 값이 한 번도 없었으면 시작해도 relay_b가 0이다. 시작하지 않았고 정전 전의 기록도 없으면(saved_ok 0) 예약 시간 안이어도 전원을 켠 직후를 포함해 car_b가 2여도 0이다. 한도 40.0A에서 둘이 6.0A씩 충전 중 home_load_da가 281이 되면(여유 11.9A) 두 릴레이가 계속 1이고 두 전류가 59이다. 340이면 둘 다 30이고, 341이면 그 주기에 두 릴레이가 0이고 두 표시등이 4이다. B만 태양광 모드이고 둘이 충전하던 중 solar_spare_da가 0인 주기가 합쳐 6000주기가 된 다음 주기에 relay_b가 0이고 lamp_b가 4이며 relay_a는 1이다
- **출처:** REQ-47, REQ-48, REQ-11, REQ-12-A1, REQ-12-A2, REQ-14-A1, REQ-14-A2, REQ-14-A4, REQ-18-A1, REQ-20-A2, REQ-23-A4, REQ-36, REQ-41-A6, REQ-41-A1, REQ-54, REQ-55, REQ-55-A1, REQ-56-A3, REQ-56-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not TestOnB and (not SessionB or CarB != 'Request' or HomeShort or RestWaitB or YieldingB or TestHoldB)` | `not RelayB` | 조건부 증명 |
| C2 | `not TestOnB and not MayRunB` | `not RelayB` | 조건부 증명 |

### EVC-120 커넥터 B 충전 중 차가 멈추면 충전 신청 끝내기

**While** `StartPressB`가 아닌 동안, **When** `SessionB`와 `ChargeOnB`의 직전 값이 모두 참이고 `CarB`가 NotReady이면, 제어기는 같은 `주기`에 `SessionB`를 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 차가 멈추면 그 충전은 끝난 것이고, 차가 다시 요구해도 저절로 붙으면 안 된다
- **검증:** 시험: 충전 중 car_b가 한 주기라도 1이 되면 그 주기에 relay_b가 0이고 lamp_b가 4이고 lock_b가 1이며, 다시 2가 되어도 새로 시작하기 전에는 relay_b가 0이다. 이때는 카드를 대지 않고 시작 버튼만 새로 눌러도 1이다
- **출처:** REQ-11, REQ-12-A4, REQ-16-A2, REQ-20-A4, REQ-29

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(SessionB) and pre(ChargeOnB) and CarB == 'NotReady' and not StartPressB` | `not SessionB` | 조건부 증명 |

### EVC-121 커넥터 B 차를 기다린 주기 세기

제어기는 `SessionB`의 직전 값이 참이고 `CarB`의 직전 값이 NotReady이고 `PausedB`의 직전 값이 거짓이고 `StartPressB`가 아니고 `AutoReqB`가 거짓이고 `InFaultB`가 아니고 `TestHoldB`의 직전 값이 거짓이면 `WaitCountB`를 직전 값보다 1 크게(최대 601) 하고, 아니면 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 차가 준비되기를 기다리는 시간을 60초로 제한한다. 차는 준비되었는데 집 전기가 모자라 기다리는 시간과, 충전하다가 집 전기가 모자라거나 고장이 나서 쉬는 시간에는 기한이 없다
- **검증:** 시험: car_b가 1일 때 시작한 주기에 0이고 그 뒤 주기마다 1씩 는다. 기다리는 중에 시작 버튼을 뗐다 다시 누르면 카드 없이도 0이 된다. car_b가 2인 채 집 전기가 모자라 1시간을 기다려도 0이다. 충전하다가 집 전기가 모자라 쉬는 중에는 car_b가 1시간 동안 1이어도 0이고, 여유가 돌아온 뒤 car_b가 2가 되면 버튼 없이 relay_b가 1이 된다. 예약으로 저절로 시작했으면 car_b가 1인 채 5분을 기다려도 0이고, 예약 시간 안에 정지했다가 카드를 댄 뒤 시작 버튼으로 새로 시작했으면 주기마다 1씩 는다
- **출처:** REQ-11, REQ-18, REQ-29, REQ-56-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `WaitCountB == (min(pre(WaitCountB) + 1, 601) if pre(SessionB) and pre(CarB) == 'NotReady' and not pre(PausedB) and not StartPressB and not AutoReqB and not InFaultB and not pre(TestHoldB) else 0)` | 조건부 증명 |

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

**While** `SessionB`가 참인 동안, 제어기는 `HomeShort`이거나 `BehindB`이면 `HoldCountB`를 100으로 하고, 아니면 직전 값보다 1 작게(최소 0) 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 여유가 6A 근처에서 오르내릴 때 릴레이가 1초에 몇 번씩 붙었다 떨어지면 릴레이와 차가 상한다
- **검증:** 시험: 충전 중 여유가 6A보다 작아졌다가 다시 6A 이상이 되면, 6A 이상인 첫 주기부터 세어 99번째 주기까지 relay_b가 0이고 lamp_b가 4이며 100번째 주기에 버튼을 누르지 않아도 relay_b가 1이다. 그 사이 한 주기라도 6A보다 작아지면 처음부터 다시 센다
- **출처:** REQ-11, REQ-36-A8, REQ-41-A1, REQ-41-A6, REQ-41-A7, REQ-55-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SessionB and (HomeShort or BehindB)` | `HoldCountB == 100` | 조건부 증명 |
| C2 | `SessionB and not HomeShort and not BehindB` | `HoldCountB == max(pre(HoldCountB) - 1, 0)` | 조건부 증명 |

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
- **출처:** REQ-11, REQ-41-A7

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
- **출처:** REQ-11, REQ-14-A1, REQ-41-A7, REQ-41-A6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(LongRestB, CarB != 'NoCar' and not NewBesideB and (pre(RestAge2B) < 36000 if LackRestB else pre(LongRestB)))` | 조건부 증명 |

### EVC-133 커넥터 B 충전하다가 쉬는 중 기억

**While** `SessionB`가 참이고 `ChargeOnB`가 거짓인 동안, 제어기는 `RestStartB`이거나 `TripRestB`이거나 `SunRestB`이거나 `BehindRestB`이거나 `ResumeB`이면서 `BoundBackB`이거나 `ResumeBackB`나 `PausedB`의 직전 값이 참이면 `PausedB`를 참으로, 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 충전하다가 쉬는 중이면 차가 준비 안 됨이 되어도 시간 제한 없이 신청을 살려 둔다
- **검증:** 시험: 충전 중 여유가 6A보다 작아진 주기부터 다시 relay_b가 1이 되기 직전까지 참이다. 시작할 때부터 여유가 모자라 기다리는 중에는 거짓이다. 충전 중 leak_b가 1이 된 주기부터 참이고 car_b가 1이 되어도 참이다. 태양광 모드로 충전하다가 남는 전기가 모자라 끊긴 주기부터 참이다
- **출처:** REQ-49-A2, REQ-45, REQ-11, REQ-29, REQ-36, REQ-36-A3, REQ-36-A8, REQ-41-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SessionB and not ChargeOnB and (RestStartB or TripRestB or SunRestB or BehindRestB or (ResumeB and BoundBackB) or pre(ResumeBackB) or pre(PausedB))` | `PausedB` | 조건부 증명 |
| C2 | `SessionB and not ChargeOnB and not (RestStartB or TripRestB or SunRestB or BehindRestB or (ResumeB and BoundBackB) or pre(ResumeBackB) or pre(PausedB))` | `not PausedB` | 조건부 증명 |

### EVC-134 커넥터 B 쉬는 중이 아니면 지우기

**While** `SessionB`가 거짓이거나 `ChargeOnB`가 참인 동안, 제어기는 `PausedB`를 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 다시 충전하거나 신청이 끝나면 쉬는 것도 끝난다
- **검증:** 시험: 쉬다가 relay_b가 1이 되거나 시작한 카드를 댄 주기에 거짓이다
- **출처:** REQ-11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not SessionB or ChargeOnB` | `not PausedB` | 조건부 증명 |

### EVC-135 커넥터 B 충전 중 쓸 수 있는 몫

제어기는 `ChargeOnB`가 거짓이면 `RoomB`를 0으로 하고, 참이면 `ShareB`와, `ChargeOnB`의 직전 값이 참이면 `RoomB`의 직전 값보다 0.1A(값 1) 큰 값과, `FollowB` 가운데 가장 작은 값을 골라, `Split`이 아닌데 고른 값이 6A(값 60)보다 작으면 `RoomB`를 6A로 하고 아니면 고른 값으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상시
- **근거:** 여유가 줄면 바로 줄여 한도를 지키고, 충전 중에 여유가 늘면 1초에 1.0A씩 올린다. 둘이 함께 충전하면 둘의 몫이 늘 같아야 한쪽만 손해 봤다는 말이 나오지 않는다. 다만 한쪽에 우선이 걸리면 급한 차가 두 배 이상을 받아야 한다
- **검증:** 시험: 한도 40.0A, 케이블 32.0A에서 20.0A로 충전 중 home_load_da가 200에서 100이 되면 offer_b_da가 그 주기에 201이고 주기마다 1씩 늘어 100번째 주기에 300이 되고 더 늘지 않는다. 오르는 중이라도 home_load_da가 250이 된 주기에는 바로 150이 된다. 한도 40.0A, home_load_da 100, 케이블 B 32.0A와 A 16.0A에서 B가 300으로 충전 중일 때 A를 시작하면 그 주기에 offer_b_da가 150이고 10주기 뒤에 relay_a가 1이며 두 전류가 150이다. 그 뒤 A를 정지하면 B는 그 주기에 151이고 주기마다 1씩 늘어 300까지 오른다. home_load_da가 0이면 함께 충전할 때 둘 다 160이고, 101이면 149이다. home_load_da가 300이면 둘 다 50이고, 이때 A를 정지하면 B는 그 주기에 60이고 그 뒤 주기마다 1씩 늘어 100까지 오른다. 둘이 50씩 충전 중 home_load_da가 300에서 100이 되면 둘 다 그 주기에 51이고 주기마다 1씩 늘어 100번째 주기에 150이다. A를 시작해 B를 150으로 낮춘 지 5주기 뒤에 home_load_da가 300이 되면 그 주기에 offer_b_da가 50이고, 다시 5주기 뒤에 A가 50으로 붙는다. 집 여유 30.0A, 케이블 32.0A에서 B만 태양광 모드로 혼자 충전 중이면 solar_spare_da가 100일 때 offer_b_da가 100이고, 80이 된 주기에 80, 0이 된 주기에 60, 다시 200이 된 주기에 61이고 주기마다 1씩 늘어 200까지 오른다. B만 태양광 모드이고 둘이 충전 중이고 solar_spare_da가 80이면 둘 다 80이고, 집 여유가 남아도 offer_a_da는 80이다. 둘 다 태양광 모드이면 solar_spare_da가 200일 때 둘 다 100이고 80일 때 둘 다 60이다. B가 혼자 예약 시간 안이면 solar_spare_da가 0이어도 300이다. 여기부터는 뜨겁지 않고 예약과 태양광이 꺼져 있고 두 케이블이 32.0A일 때이다. 집 여유 30.0A에서 둘이 150씩 충전 중 prio_btn_b를 새로 누르면 그 주기에 B는 151, A는 75이고, B는 주기마다 1씩 올라 50번째 주기에 200이 되고 그 주기에 A는 100이다. 오르는 동안 A는 B의 절반(버림)이다. 집 여유 20.0A에서 둘이 100씩이면 그 주기에 101과 60이고, B가 134까지 오르는 동안 A는 60 밑으로 내려가지 않고 66이 된다. 집 여유 10.0A에서 둘이 50씩이면 그 주기에 A가 0이 되고 B는 60이 된 뒤 100까지 오른다(EVC-188). B에 우선이 걸려 200, A가 100일 때 prio_btn_a를 새로 누르면 그 주기에 prio_b가 0, prio_a가 1이고 A는 101에서 200까지, B는 60에서 100까지 오른다. B의 케이블만 16.0A이고 집 여유가 40.0A이며 B에 우선이 걸려 있으면 B는 160, A는 240까지 오른다. A의 케이블만 6.0A이고 집 여유가 30.0A이면 B는 240, A는 60이다. B에 우선이 걸려 혼자 300으로 충전 중 A를 시작하면 그 주기에 B가 200이 되고 10주기 뒤에 A가 100으로 붙는다. A가 혼자 300으로 충전 중 B를 시작하고 다음 주기에 prio_btn_b를 누르면 그 주기에 A가 100이 되고 B는 그 주기부터 세어 10주기 뒤에 200으로 붙는다.
- **출처:** REQ-11, REQ-7-A1, REQ-12, REQ-13, REQ-12-A1, REQ-12-A2, REQ-7-A2, REQ-12-A4, REQ-6-A12, REQ-6-A15, REQ-14-A1, REQ-12-A3, REQ-33, REQ-34, REQ-35, REQ-37, REQ-38, REQ-35-A1, REQ-36-A1, REQ-35-A3, REQ-35-A4, REQ-41-A8, REQ-41-A1, REQ-41-A2, REQ-41-A5, REQ-41, REQ-42, REQ-43, REQ-36-A8, REQ-57, REQ-56, REQ-57-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `RoomB == (min(ShareB, max(0 if Split else 60, min(pre(RoomB) + 1 if pre(ChargeOnB) else ShareB, FollowB))) if ChargeOnB else 0)` | 조건부 증명 |

### EVC-136 커넥터 B 끊긴 동안 집 여유 기억 지우기

**While** `ChargeOnB`가 거짓인 동안, 제어기는 `RoomB`를 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 다시 붙을 때는 그때의 몫으로 새로 시작한다
- **검증:** 시험: relay_b가 0인 주기에 0이고, 다시 붙은 주기에 다른 커넥터가 충전 중이 아니었으면 offer_b_da가 케이블 값과 몫 가운데 작은 쪽과 바로 같아진다
- **출처:** REQ-11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not ChargeOnB` | `RoomB == 0` | 조건부 증명 |

### EVC-137 커넥터 B 쉬는 중에 시작 버튼을 누르면 충전 신청 취소하기

**When** `RestCancelB`이면, 제어기는 같은 `주기`에 `SessionB`를 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 집 여유가 모자라 쉬는 동안 시작 버튼을 누른 사람은 충전을 그만두려는 것이다. 그 뒤 여유가 돌아와도 저절로 충전되면 안 된다
- **검증:** 시험: 충전하다가 여유가 6A보다 작아져 쉬는 중에 시작 버튼을 새로 누르면 그 주기에 relay_b가 0이고 lamp_b가 4이고 lock_b가 1이며, 버튼을 계속 누르고 있거나 여유가 돌아와 1분이 지나도 relay_b가 0이다. 뗐다가 다시 누르면 여유가 있을 때 1이다. 시작할 때부터 여유가 모자라 기다리는 중에 다시 누르면 lamp_b가 4에 머문다. 태양광의 남는 전기가 모자라 쉬는 중에 눌러도 같다. 정전 뒤 전기가 들어온 지 2분에 눌러도 5분에 relay_b가 1이다
- **출처:** REQ-49-A2, REQ-49, REQ-11, REQ-9-A7, REQ-25-A2, REQ-9-A8

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RestCancelB` | `not SessionB` | 조건부 증명 |

### EVC-142 커넥터 B 전류를 낮춘 뒤 지난 시간 세기

제어기는 `ChargeOnB`가 거짓이거나 `ChargeOnB`의 직전 값이 거짓이면 `DropAgeB`를 51로, 둘 다 아니고 `OfferB`가 직전 값보다 작으면 0으로, 모두 아니면 직전 값보다 1 크게(최대 51) 해야 한다

- **분류:** 안전 · 필수 · EARS 상시
- **근거:** 전류를 막 낮추었으면 차가 줄일 시간을 주어야 하고, 아니면 집 한도를 넘기는 차를 바로 끊어야 한다
- **검증:** 시험: 15.0A에서 5.0A로 낮춘 주기에 0이고 그 뒤 주기마다 1씩 늘어 51에서 멈춘다. 오르거나 그대로인 주기에는 0이 되지 않는다. relay_b가 0인 주기와 새로 1이 된 주기에 51이다
- **출처:** REQ-11, REQ-6-A13, REQ-6-A14, REQ-6-A15

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `DropAgeB == (51 if not ChargeOnB or not pre(ChargeOnB) else 0 if OfferB < pre(OfferB) else min(pre(DropAgeB) + 1, 51))` | 조건부 증명 |

### EVC-143 커넥터 B 예약 시간에 저절로 충전 신청 받기

**When** `AutoStartB`이면, 제어기는 같은 `주기`에 `SessionB`를 참으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 차를 꽂고 카드를 등록해 두면 예약 시각에 저절로 충전이 시작되어야 한다. 신청이 생긴 뒤에는 차를 기다리는 기한(EVC-121)만 빼고 시작 버튼으로 받은 신청과 똑같이 움직인다
- **검증:** 시험: sched_on_b 1, 시작 1380(23:00), 끝 360(06:00), car_b 2, 집 여유 충분, 옆에 차 없음에서 clock_min 1200에 카드 7을 댔다 떼고 시작 버튼을 눌렀다 떼면 user_b가 7이고 relay_b가 0이며, clock_min이 1379에서 1380이 된 주기에 버튼 없이 relay_b가 1이다. 카드를 대지 않았으면 23:00이 지나도 0이다. clock_min 60에 차를 새로 꽂거나 전원을 켠 것만으로는 0이다. 등록한 차가 23:00에 car_b 1이면 lamp_b가 4이고 23:05에 2가 된 주기에 relay_b가 1이다. 두 커넥터에 차가 있고 B만 이 예약이 켜져 있을 때 22:55에 카드 4를 댔다 떼고 버튼을 누르지 않으면 23:00에 user_b가 4이고 relay_b가 1이다. 카드 4를 22:49에 댔으면 0이다. 23:30에 이미 car_b가 2인 차가 있고 옆에 차가 없을 때 카드 7을 댄 주기에 버튼 없이 user_b가 7이고 relay_b가 1이다. 23:30에 카드 7을 댄 뒤 차를 꽂아 car_b가 1이 되었다가 2가 된 주기에 버튼 없이 1이고, car_b가 1인 동안 카드를 대도 2가 된 주기에 1이다. 새벽 1:00에 시작한 카드를 대어 멈추고 차를 꽂아 두면 그날 23:00에 버튼 없이 1이다
- **출처:** REQ-11, REQ-15, REQ-16, REQ-18, REQ-18-A1, REQ-16-A1, REQ-16-A2, REQ-16-A5, REQ-16-A6, REQ-16-A10, REQ-20, REQ-20-A1, REQ-20-A2, REQ-16-A12, REQ-16-A13, REQ-16-A15, REQ-30-A2, REQ-16-A14, REQ-26-A2, REQ-30-A6, REQ-16-A17, REQ-28-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AutoStartB` | `SessionB` | 조건부 증명 |

### EVC-144 커넥터 B 예약 시간 밖에는 충전하지 않기

**While** `SchedOutB`이고 `PrioOnB`도 `SvcGoB`도 아닌 동안, 제어기는 `SessionB`를 거짓으로 하고 `ChargeOnB`를 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 비싼 낮 전기로 충전되면 안 된다. 신청도 지워야 다음 예약 시간이 새로 시작된다
- **검증:** 시험: 예약 23:00~06:00으로 충전 중 clock_min이 359에서 360이 된 주기에 relay_b가 0이고 offer_b_da가 0이다. clock_min 720에 카드를 대고 시작 버튼을 눌러도 relay_b가 0이고, 23:00이 되면 버튼 없이 1이다. 예약 없이 충전 중 clock_min 720에 이 예약을 켜면 그 주기에 0이다. 시작과 끝이 모두 1380이면 모든 시각에 0이다. 예약 09:00~17:00(540~1020)이면 540과 1019에 충전하고 539와 1020에 충전하지 않는다. solar_on_b가 1이고 solar_spare_da가 300이어도 clock_min 720에 0이다. 이 예약으로 05:30에 충전 중 우선 충전 버튼을 누른 차는 06:00이 지나도 relay_b가 1이고, 다 차서 prio_b가 0이 되면 그 뒤 clock_min 720에는 0이다
- **출처:** REQ-46, REQ-11, REQ-15, REQ-17, REQ-19, REQ-19-A1, REQ-20-A1, REQ-16, REQ-38, REQ-38-A1, REQ-43, REQ-41-A9, REQ-53, REQ-53-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SchedOutB and not PrioOnB and not SvcGoB` | `not SessionB and not ChargeOnB` | 조건부 증명 |

### EVC-145 커넥터 B 예약을 끄면 충전 신청 끝내기

**While** `StartPressB`도 `ReleaseStartB`도 `PrioOnB`도 `ResumeB`도 `SvcGoB`도 아닌 동안, **When** `SchedOnB`의 직전 값이 참이고 `SchedOnB`가 거짓이면, 제어기는 같은 `주기`에 `SessionB`를 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 예약을 끄면 끝 시각도 없어지므로 그대로 두면 비싼 낮까지 충전이 이어진다
- **검증:** 시험: 예약으로 충전 중 sched_on_b가 0이 된 주기에 relay_b가 0이고 lamp_b가 4이고 lock_b가 1이다. 그 뒤 카드 없이 시작 버튼을 새로 누르면 1이고 끝 시각이 지나도 계속 1이다
- **출처:** REQ-45, REQ-11, REQ-15, REQ-19, REQ-16-A5, REQ-16-A7, REQ-43

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(SchedOnB) and not SchedOnB and not StartPressB and not ReleaseStartB and not PrioOnB and not ResumeB and not SvcGoB` | `not SessionB` | 조건부 증명 |

### EVC-146 커넥터 B 저절로 시작할 기회를 이미 썼는지 기억

제어기는 `SchedWinB`이고 `CarB`가 NoCar가 아니면서, `SvcOnB`가 이번 `주기`에도 직전 `주기`에도 거짓이거나 `ExtLeftB`가 0보다 크거나 `SchedSkipB`나 `SchedSeenB`의 직전 값이 참이거나 `StopActB`이면 `SchedSeenB`를 참으로, 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 카드가 등록된 차의 저절로 시작은 예약 시간 안에 차가 꽂혀 있는 첫 주기에 한 번만 일어난다. 그래서 카드로 멈추거나 과전류로 끊기거나 차가 다 찼거나 충전 중 차가 멈춘 뒤 예약 때문에 저절로 다시 붙지 않는다
- **검증:** 시험: 예약으로 충전 중 시작한 카드를 대어 멈추면 끝 시각까지 relay_b가 0이고 lamp_b가 1이며, 그 사이 카드를 뗐다 다시 댄 뒤 시작 버튼을 새로 누르면 1이다. 다음 날 시작 시각에는 저절로 1이다. 충전 중 car_b가 1이 되었다가 2가 되거나, 3이 되었다가 2가 되거나, 과전류로 끊긴 뒤에도 저절로 1이 되지 않는다. 시작 시각에 3이던 차가 10분 뒤 2가 되어도 1이 되지 않는다. car_b가 0이 되었다가 2가 되면 카드 등록이 없으므로 0이다
- **출처:** REQ-11, REQ-16, REQ-1-A2, REQ-2-A1, REQ-4-A1, REQ-9-A7, REQ-16-A2, REQ-20-A1, REQ-26-A1, REQ-16-A19, REQ-53-A1, REQ-53-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(SchedSeenB, SchedWinB and CarB != 'NoCar' and ((not SvcOnB and not pre(SvcOnB)) or ExtLeftB > 0 or pre(SchedSkipB) or pre(SchedSeenB) or StopActB))` | 조건부 증명 |

### EVC-147 커넥터 B 다 찼던 차가 옆 차에 양보할 시간 세기

**While** `SessionB`가 참이고 `ChargeOnB`의 직전 값이 거짓인 동안, 제어기는 `NewBesideB`이고 `WasFullB`의 직전 값이 참이면 `YieldCountB`를 5990으로 하고, 아니면 직전 값보다 1 작게(최소 0) 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 다 찼던 차가 다시 요구할 때는 충전 중인 옆 차가 10분 동안 혼자 충전한 뒤에 끼어든다
- **검증:** 시험: A가 충전 중일 때 car_b가 3이다가 2가 되고 시작한 주기에 5990이고 그 뒤 주기마다 1씩 준다. A가 충전 중이 아닐 때 시작하면 0이고 바로 relay_b가 1이다
- **출처:** REQ-11, REQ-14-A4, REQ-41-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SessionB and not pre(ChargeOnB) and NewBesideB and pre(WasFullB)` | `YieldCountB == 5990` | 조건부 증명 |
| C2 | `SessionB and not pre(ChargeOnB) and not (NewBesideB and pre(WasFullB))` | `YieldCountB == max(pre(YieldCountB) - 1, 0)` | 조건부 증명 |

### EVC-148 커넥터 B 다 찬 뒤 아직 충전하지 않은 차 기억

제어기는 `CarB`가 Full이거나, `WasFullB`의 직전 값이 참이고 `CarB`가 NoCar가 아니고 `ChargeOnB`가 거짓이면 `WasFullB`를 참으로, 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 다 찬 뒤 다시 요구하는 차인지 알아야 옆 차에 양보할지 정한다
- **검증:** 시험: car_b가 3인 주기에 참이고, 2로 바뀌어도 relay_b가 1이 되거나 car_b가 0이 될 때까지 참이다
- **출처:** REQ-11, REQ-14-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(WasFullB, CarB == 'Full' or (pre(WasFullB) and CarB != 'NoCar' and not ChargeOnB))` | 조건부 증명 |

### EVC-149 커넥터 B 예약 시각을 기다리는 표시

**While** `SchedArmedB`이고 `CarB`가 NotReady이거나 Request인 동안, 제어기는 `LampB`를 Waiting으로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 예약이 걸려 있음을 표시등으로 알 수 있어야 예약이 안 먹은 줄 알고 전화하지 않는다
- **검증:** 시험: 예약 23:00~06:00, clock_min 1200, 카드가 등록되어 있고 car_b가 1이나 2이면 lamp_b가 4이고, 0이면 0, 3이면 3이다. 카드가 등록되어 있지 않으면 1이다. 잠겨 있지 않을 때 정지 버튼을 눌렀다 떼면 1이고 06:00에 다시 4이다. 시작과 끝이 같으면 잠겨 있지 않을 때 1이다
- **출처:** REQ-11, REQ-16, REQ-18, REQ-16-A3, REQ-16-A1, REQ-16-A6, REQ-20-A1, REQ-24, REQ-38-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SchedArmedB and CarB in {'NotReady','Request'}` | `LampB == 'Waiting'` | 조건부 증명 |

### EVC-150 커넥터 B 양보할 것이 없으면 양보 시간 지우기

**While** `SessionB`가 거짓이거나 `ChargeOnB`의 직전 값이 참인 동안, 제어기는 `YieldCountB`를 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 신청이 끝났거나 이미 전기가 통했으면 끼어들기를 기다리는 일도 끝난다
- **검증:** 시험: 양보하는 중에 정지 버튼을 누른 주기에 0이고, 양보하는 중에 옆 차가 끝나 relay_b가 1이 된 다음 주기에 0이다
- **출처:** REQ-11, REQ-14-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not SessionB or pre(ChargeOnB)` | `YieldCountB == 0` | 조건부 증명 |

### EVC-151 커넥터 B 예약으로 시작한 신청인지 기억

제어기는 `SchedWinB`이고 다음 (1)부터 (3) 가운데 하나라도 맞으면, 즉 (1) `AutoStartB`이거나 `ResumeB`이면서 `BoundBackB`가 아니거나 (2) `AutoReqB`와 `SessionB`의 직전 값이 모두 참이거나 (3) `SessionB`와 `PrioB`의 직전 값이 모두 참이고 `SchedSeenB`의 직전 값이 거짓이면, `AutoReqB`를 참으로, 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 예약으로 시작한 신청은 차가 늦게 준비되어도 살아 있어야 하고 시작 버튼으로 시작한 신청은 60초까지만 기다린다
- **검증:** 시험: 예약 시각에 car_b가 1이면 lamp_b가 4이고 60초가 지나도 4이다. 그때 정지 버튼을 눌렀다 떼고 카드를 댄 뒤 시작 버튼을 새로 누르면 601주기 뒤에 lamp_b가 1이다
- **출처:** REQ-45-A4, REQ-11, REQ-16, REQ-18, REQ-43

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(AutoReqB, SchedWinB and (AutoStartB or (ResumeB and not BoundBackB) or (pre(AutoReqB) and pre(SessionB)) or (pre(SessionB) and pre(PrioB) and not pre(SchedSeenB))))` | 조건부 증명 |

### EVC-152 커넥터 B 정지 버튼으로 다가오는 예약 시간 한 번 건너뛰기

제어기는 `SkipPressB`이면 `SchedSkipB`를 참으로 하고, `SkipPressB`가 아니면 직전 값을 그대로 유지하되 `SkipEndB`이거나 `SchedOnB`가 거짓이면 거짓으로 하고, `CarB`가 NoCar이면 앞의 것과 관계없이 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 시작 시각을 기다리는 동안 정지 버튼을 누른 사람은 이번 한 번만 충전하지 않으려는 것이다. 그다음 날 시작 시각에는 저절로 충전해야 한다
- **검증:** 시험: 예약 23:00~06:00을 켜고 카드를 등록했고 잠겨 있지 않고 car_b가 2인 채 22:00에 정지 버튼을 눌렀다 뗀다. 누른 주기부터 lamp_b가 1이고, 23:00부터 06:00까지 relay_b가 0이며, 06:00에 lamp_b가 4가 되고, 그날 23:00에 버튼 없이 relay_b가 1이다. 건너뛰는 새벽 1:00에 카드를 대고 시작 버튼을 누르면 relay_b가 1이고 06:00에 0이다. 22:55에 카드만 대고 22:57에 정지 버튼을 눌렀다 떼면 23:00에 0이다. 22:30에 예약을 껐다 켜면 23:00에 1이다. 잠기지 않은 채 05:59에 누른 정지 버튼을 06:01까지 누르고 있어도 그날 23:00에 1이다. 22:59에 정지 버튼을 누른 채 카드 7을 대고 23:00:01까지 누르고 있다가 떼면, 그 뒤 car_b가 1이었다가 2가 되어도 그 밤에는 저절로 시작하지 않는다
- **출처:** REQ-45-A4, REQ-11, REQ-16-A1, REQ-16-A6, REQ-25-A3, REQ-20-A2, REQ-16-A19, REQ-16-A2, REQ-16-A20, REQ-55-A3, REQ-56-A3, REQ-53-A3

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

제어기는 `CarB`가 NoCar이거나 `StopCancelB`이거나 `SunExpireB`이면 `OwnerB`를 0으로, 셋 다 아니고 `RestoreB`이면 `SavedUserB`와 같게, 앞의 것이 모두 아니고 `CardStartB`이거나 `CardTakeB`이면 `CardNow`와 같게 하고, 모두 아니면 직전 값을 유지해야 한다

- **분류:** 보안 · 필수 · EARS 상시
- **근거:** 등록된 카드를 댄 사람만 충전할 수 있고, 잠금을 풀고 충전을 멈출 카드가 무엇인지 알아야 한다. 앞 차의 등록으로 다음 차가 충전되면 안 된다
- **검증:** 시험: 예약이 꺼져 있을 때 카드 7을 대고 있는 동안 user_b는 0이고, 시작 버튼을 누른 주기에 7이다. 7을 다시 대어 멈춰도 7이고 car_b가 0이 된 주기에 0이다. 예약이 꺼져 있을 때 시작한 뒤 car_b가 1이라 기다리는 중에 정지 버튼을 누른 주기에 0이고, 같은 일이 예약 시간 안이면 7이다. 예약 시각을 기다리는 중에 정지 버튼을 눌러 건너뛰면 7이다. 카드 7이 등록되어 예약 시각을 기다릴 때 카드 8을 대고 시작 버튼을 눌러도 7이고, 8을 댄 뒤 10분 안에 옆 커넥터의 시작 버튼을 누르면 user_a가 8이다. 충전 중이었으면(saved_lamp_b 2, saved_user_b 7) 전원을 껐다 켠 첫 주기부터 7이고, 차가 꽂혀 있음이었으면(saved_lamp_b 1) 0이다. 태양광 모드이고 solar_spare_da가 0인 채 clock_min 720에 카드 3으로 시작하면 다음 날 719까지 user_b가 3이고 720이 된 주기에 0이다
- **출처:** REQ-45, REQ-11, REQ-20, REQ-21, REQ-21-A1, REQ-20-A1, REQ-20-A2, REQ-23-A2, REQ-25-A3, REQ-26-A1, REQ-20-A6, REQ-20-A7, REQ-12-A7, REQ-16-A12, REQ-16-A13, REQ-16-A15, REQ-16-A14, REQ-28-A3, REQ-36-A7

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `OwnerB == (0 if CarB == 'NoCar' or StopCancelB or SunExpireB else SavedUserB if RestoreB else CardNow if CardStartB or CardTakeB else pre(OwnerB))` | 조건부 증명 |

### EVC-159 커넥터 B 커넥터 잠그고 풀기

**When** 매 `주기`에 `SessionB`와 `RelayB`를 정하고 나면, 제어기는 `SvcEndB`이면 `LockB`를 거짓으로 하고, `SvcEndB`가 아니면 `CarB`가 NoCar가 아니고, `ChargeOnB`가 참이거나, `LockB`의 직전 값이 참이거나 `RestoreB`이고 `SavedLampB`가 Charging이면서 `UnlockTapB`도 `InFaultB`도 아닐 때 `LockB`를 참으로, 아닐 때 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 이벤트
- **근거:** 충전하는 동안 남이 커넥터를 빼지 못하게 하고, 시작할 때 카드를 댄 사람만 뺄 수 있게 한다. 다만 고장 난 커넥터는 누구든 차를 뺄 수 있어야 한다
- **검증:** 시험: 카드 7로 시작해 relay_b가 1이 된 주기에 lock_b가 1이다. 과전류로 끊기거나 car_b가 3이나 1이 되거나 카드 8이나 99를 대도 1이고, 7을 뗐다 다시 댄 주기에 relay_b와 lock_b가 0이다. car_b가 0이 된 주기에 0이다. 충전 중 leak_b가 1이 된 주기에 0이고, 고장 표시가 꺼져 relay_b가 다시 1이 된 주기에 1이다. 고장 표시가 꺼졌을 때 집 여유가 6A보다 작으면 relay_b가 1이 될 때까지 0이다. 시작했지만 집 전기가 모자라 한 번도 전기가 통하지 않은 동안은 0이다. 충전 중에 전원을 껐다 켜면(saved_lamp_b 2) 첫 주기부터 1이고, 그 뒤 카드 7을 새로 대거나 leak_b가 1이 된 주기에 0이다
- **출처:** REQ-45-A10, REQ-45-A8, REQ-45-A2, REQ-45, REQ-11, REQ-22, REQ-23, REQ-23-A1, REQ-23-A2, REQ-23-A3, REQ-24-A1, REQ-25-A3, REQ-20-A2, REQ-23-A4, REQ-16-A10, REQ-16-A11, REQ-28, REQ-29, REQ-28-A1, REQ-36-A3, REQ-54-A1, REQ-53-A1, REQ-53-A2, REQ-53-A5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SvcEndB` | `not LockB` | 조건부 증명 |
| C2 | `not SvcEndB` | `iff(LockB, CarB != 'NoCar' and (ChargeOnB or ((pre(LockB) or (RestoreB and SavedLampB == 'Charging')) and not UnlockTapB and not InFaultB)))` | 조건부 증명 |

### EVC-160 커넥터 B 시작한 카드를 대면 충전 멈추기

**When** `UnlockTapB`이면, 제어기는 같은 `주기`에 `SessionB`를 거짓으로 해야 한다

- **분류:** 보안 · 필수 · EARS 이벤트
- **근거:** 충전을 시작한 사람은 언제든 멈출 수 있어야 하고, 전기가 통하는 채로 잠금이 풀리면 안 된다
- **검증:** 시험: 카드 7로 충전 중 7을 뗐다 다시 댄 주기에 relay_b가 0이고 offer_b_da가 0이고 lamp_b가 1이고 lock_b가 0이고 user_b가 7이다. 이어서 시작 버튼만 누르면 relay_b가 0이고, 카드를 뗐다 다시 댄 뒤 누르면 1이다. 카드 8을 대면 relay_b가 계속 1이다
- **출처:** REQ-49-A2, REQ-11, REQ-23, REQ-23-A1, REQ-25, REQ-25-A1, REQ-26, REQ-23-A4, REQ-29, REQ-28-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `UnlockTapB` | `not SessionB` | 조건부 증명 |

### EVC-161 커넥터 B 예약을 끄면 기다리던 차 바로 시작하기

**When** `ReleaseStartB`이면, 제어기는 같은 `주기`에 `SessionB`를 참으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 낮에 예약 시각을 기다리던 차의 예약을 끈 사람은 지금 충전하려는 것이다
- **검증:** 시험: 예약 23:00~06:00, clock_min 720, 카드가 등록되어 lamp_b가 4이고 car_b가 2이고 집 여유가 충분할 때 sched_on_b가 0이 된 주기에 버튼 없이 relay_b가 1이고 lock_b가 1이다. 카드가 등록되지 않았거나 건너뛰기로 했거나 어젯밤 주인이 충전 중에 카드로 멈췄으면 0이고 lamp_b가 1이다. 06:00에 충전이 저절로 끝난 뒤 주인이 카드로 풀기만 했으면 1이다. 태양광 모드이고 solar_spare_da가 0이면 0이고 lamp_b가 4이다
- **출처:** REQ-11, REQ-16-A7, REQ-16-A8, REQ-16-A9, REQ-16-A11, REQ-12-A5, REQ-38-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `ReleaseStartB` | `SessionB` | 조건부 증명 |

### EVC-162 커넥터 B 잠겨 있지만 충전하지 않을 때의 표시

**While** `LockB`가 참이고 `ChargeOnB`가 거짓이고 `CarB`가 NotReady이거나 Request인 동안, 제어기는 `LampB`를 Waiting으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 빼도 되는 줄 알고 잡아당기다가 커넥터가 망가지는 일을 막는다
- **검증:** 시험: 충전 중 과전류로 끊기거나 car_b가 1이 되거나 예약을 끄거나 끝 시각이 되면 lock_b가 1인 동안 lamp_b가 4이다
- **출처:** REQ-11, REQ-24, REQ-24-A1, REQ-25-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `LockB and not ChargeOnB and CarB in {'NotReady','Request'}` | `LampB == 'Waiting'` | 조건부 증명 |

### EVC-163 커넥터 B 주인이 카드로 멈춘 것 기억

**While** `SessionB`가 거짓인 동안, 제어기는 `CarB`가 NoCar이거나 `CardStartB`이면 `OwnerStopB`를 거짓으로 하고, 둘 다 아니면 `UnlockTapB`이면서 `SessionB`의 직전 값이 참이거나 `OwnerStopB`의 직전 값이 참일 때 참으로, 아닐 때 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 주인이 스스로 멈춘 차가 예약을 껐다고 저절로 다시 충전되면 안 된다
- **검증:** 시험: 카드 7로 충전 중 7을 다시 댄 주기에 참이고, 다음 날 시작 시각에 저절로 충전한 주기에 거짓이다. 06:00에 끊긴 뒤 7을 대어 잠금만 풀면 거짓이다. 멈춘 뒤 낮에 7을 다시 대고 시작 버튼을 눌러 등록하면 거짓이다
- **출처:** REQ-11, REQ-16-A9, REQ-16-A11, REQ-20-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not SessionB and CarB != 'NoCar' and not CardStartB and ((UnlockTapB and pre(SessionB)) or pre(OwnerStopB))` | `OwnerStopB` | 조건부 증명 |
| C2 | `not SessionB and not (CarB != 'NoCar' and not CardStartB and ((UnlockTapB and pre(SessionB)) or pre(OwnerStopB)))` | `not OwnerStopB` | 조건부 증명 |

### EVC-164 커넥터 B 다시 시작하면 멈춘 것 지우기

**While** `SessionB`가 참인 동안, 제어기는 `SvcOnB`이고 `OwnerStopB`의 직전 값이 참이면 `OwnerStopB`를 참으로, 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 새 충전이 시작되면 앞에서 멈춘 일은 끝난 것이다
- **검증:** 시험: 주인이 카드로 멈춘 차가 다음 날 시작 시각에 저절로 충전한 주기에 거짓이다
- **출처:** REQ-11, REQ-16-A9, REQ-53-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SessionB` | `iff(OwnerStopB, SvcOnB and pre(OwnerStopB))` | 조건부 증명 |

### EVC-165 커넥터 B 고장 표시를 끄기까지 기다리기

제어기는 `FaultCauseB`이면 `FaultClearB`를 600으로, 아니고 `ResetOkB`이면 0으로, 둘 다 아니면 직전 값보다 1 작게(최소 0) 해야 한다

- **분류:** 안전 · 필수 · EARS 상시
- **근거:** 원인이 없어지고 1분이 지나야 다시 전기를 통하게 한다
- **검증:** 시험: 리셋 버튼은 service_key를 1로 두고 누른다. service_key가 0이면 새로 눌러도 아무것도 바뀌지 않는다. leak_b가 1인 주기에 600이고 0이 된 주기부터 1씩 줄어 600번째 주기에 0이다. 그 사이 temp_b_dc가 901이 된 주기에 다시 600이고 900이면 계속 준다
- **출처:** REQ-11, REQ-27, REQ-29, REQ-30, REQ-29-A1, REQ-30-A2, REQ-41-A6, REQ-58

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `FaultClearB == (600 if FaultCauseB else 0 if ResetOkB else max(pre(FaultClearB) - 1, 0))` | 조건부 증명 |

### EVC-166 커넥터 B 고장 표시

**When** 매 `주기`에 `FaultClearB`와 `NeedResetB`를 정하고 나면, 제어기는 `InFaultB`가 아니면 `FaultB`를 NoFault로 하고, `InFaultB`이고 `LeakB`가 참이거나 `FaultB`의 직전 값이 Leak이거나 `SavedResetB`이면서 `SavedFaultB`가 Leak이면 Leak으로, 모두 아니면 Overheat로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** 누설인지 과열인지 보고 조치할 수 있어야 한다
- **검증:** 시험: 충전 중 leak_b가 1이 된 주기에 fault_b가 1이고 relay_b가 0이다. temp_b_dc가 901이 된 주기에는 2이고 900이면 0이다. leak_b가 0이 된 주기부터 세어 599번째 주기까지 1이고 600번째 주기에 0이다. 옆 커넥터의 fault_a는 0이다. saved_need_reset_b 1, saved_fault_b 1로 켠 첫 주기부터 fault_b가 1이다
- **출처:** REQ-50, REQ-11, REQ-27, REQ-29, REQ-30

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not InFaultB` | `FaultB == 'NoFault'` | 조건부 증명 |
| C2 | `InFaultB and (LeakB or pre(FaultB) == 'Leak' or (SavedResetB and SavedFaultB == 'Leak'))` | `FaultB == 'Leak'` | 조건부 증명 |
| C3 | `InFaultB and not (LeakB or pre(FaultB) == 'Leak' or (SavedResetB and SavedFaultB == 'Leak'))` | `FaultB == 'Overheat'` | 조건부 증명 |

### EVC-167 커넥터 B 고장 횟수 세기

제어기는 `CarB`가 NoCar이거나 `ResetOkB`이면 `FaultCountB`를 0으로, 아니고 `SavedResetB`이면 3으로, 앞의 것이 모두 아니고 `FaultNewB`이면 직전 값보다 1 크게(최대 3) 하고, 모두 아니면 직전 값을 유지해야 한다

- **분류:** 안전 · 필수 · EARS 상시
- **근거:** 같은 커넥터에서 고장이 되풀이되는지 알아야 사람을 부를 수 있다
- **검증:** 시험: 리셋 버튼은 service_key를 1로 두고 누른다. service_key가 0이면 새로 눌러도 아무것도 바뀌지 않는다. leak_b가 1이 된 주기에 1이고 계속 1이어도 1이다. 고장 표시가 꺼진 뒤 temp_b_dc가 901이 되면 2이다. 고장 표시가 꺼지기 전에 leak_b가 다시 1이 되면 늘지 않는다. 두 번 고장 난 뒤 car_b가 0이 되면 0이고 다음 차의 첫 고장은 1이다
- **출처:** REQ-50, REQ-11, REQ-30, REQ-30-A1, REQ-30-A3, REQ-58, REQ-58-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `FaultCountB == (0 if CarB == 'NoCar' or ResetOkB else 3 if SavedResetB else min(pre(FaultCountB) + 1, 3) if FaultNewB else pre(FaultCountB))` | 조건부 증명 |

### EVC-168 커넥터 B 세 번째 고장이면 리셋 기다리기

제어기는 `FaultNewB`이고 `FaultCountB`가 3이거나, `SavedResetB`이거나, `NeedResetB`의 직전 값이 참이고 `ResetOkB`가 아니면 `NeedResetB`를 참으로, 아니면 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상시
- **근거:** 되풀이되는 고장은 저절로 다시 충전하지 않고 사람이 보아야 한다
- **검증:** 시험: 리셋 버튼은 service_key를 1로 두고 누른다. service_key가 0이면 새로 눌러도 아무것도 바뀌지 않는다. 세 번째로 leak_b가 1이 된 주기에 need_reset_b가 1이고 fault_b가 1이며, leak_b가 0이 된 뒤 1시간이 지나도 그대로이고 relay_b가 0이고 lock_b가 0이다. 이때 reset_btn을 새로 누른 주기에 need_reset_b와 fault_b가 0이고 충전하던 차이면 relay_b가 1이다. leak_b가 1인 채로 누르면 둘 다 1에 머물고, 누른 채 leak_b가 0이 되어도 1이며 뗐다 다시 누르면 0이다. saved_ok 1, saved_need_reset_b 1로 켜면 첫 주기부터 need_reset_b가 1이고 리셋 버튼을 새로 누를 때까지 relay_b가 0이다. 켤 때 이미 눌려 있던 리셋 버튼은 듣지 않는다
- **출처:** REQ-50, REQ-11, REQ-30, REQ-30-A3, REQ-30-A2, REQ-30-A5, REQ-41-A6, REQ-58, REQ-58-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(NeedResetB, (FaultNewB and FaultCountB == 3) or SavedResetB or (pre(NeedResetB) and not ResetOkB))` | 조건부 증명 |

### EVC-170 커넥터 B 고장 난 커넥터 끊기

**While** `InFaultB`인 동안, 제어기는 `RelayB`를 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 누설되거나 과열된 커넥터에 전기가 통하면 사람이 감전되거나 불이 날 수 있다
- **검증:** 시험: 둘이 충전하던 중 leak_b가 1이 된 주기에 relay_b와 offer_b_da가 0이고 relay_a는 1이다. 고장 표시가 꺼지면 버튼과 카드 없이, 혼자이면 그 주기에, A가 충전 중이면 10주기 뒤에 relay_b가 1이다. 그 사이 car_b가 1이 되었다가 2로 돌아와도 같다. 그 사이 예약 시간이 끝났으면 0이다
- **출처:** REQ-11, REQ-27, REQ-29, REQ-30, REQ-30-A5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `InFaultB` | `not RelayB` | 조건부 증명 |

### EVC-171 커넥터 B 시작한 카드에 묶기

**While** `SessionB`가 참인 동안, 제어기는 `LockB`가 참이면서 `SvcOnB`가 거짓이거나, `ResumeB`이면서 `BoundBackB`이거나, `ResumeBackB`의 직전 값이 참이면서 `SvcTakeB`가 아니거나, `GuardB`의 직전 값이 참이면 `GuardB`를 참으로, 아니면 거짓으로 해야 한다

- **분류:** 보안 · 필수 · EARS 상태
- **근거:** 고장으로 잠금이 풀린 동안에도 충전을 시작한 사람만 그 충전을 멈출 수 있어야 한다
- **검증:** 시험: 카드 7로 충전 중 leak_b가 1이 된 동안 lock_b가 0이고 stop_btn_b를 눌러도 고장 표시가 꺼지면 relay_b와 lock_b가 1이다. 그동안 7을 새로 대면 고장 표시가 꺼져도 relay_b와 lock_b가 0이다. 그동안 car_b가 0이 되면 user_b가 0이고 다른 차를 꽂아도 충전되지 않는다
- **출처:** REQ-45-A2, REQ-45-A4, REQ-45, REQ-11, REQ-22, REQ-23, REQ-25, REQ-28, REQ-29, REQ-28-A2, REQ-28-A1, REQ-28-A3, REQ-53-A1, REQ-53-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SessionB` | `iff(GuardB, (LockB and not SvcOnB) or (ResumeB and BoundBackB) or (pre(ResumeBackB) and not SvcTakeB) or pre(GuardB))` | 조건부 증명 |

### EVC-172 커넥터 B 뜨거운 상태 기억

제어기는 `TempB`가 80.0도(값 800)보다 높으면 `HotB`를 참으로, 75.0도(값 750)보다 낮으면 거짓으로 하고, 둘 다 아니면 직전 값을 유지해야 한다

- **분류:** 안전 · 필수 · EARS 상시
- **근거:** 80도를 넘으면 전류를 낮추고 75도 밑으로 식어야 되돌린다
- **검증:** 시험: temp_b_dc가 800, 801, 760, 750, 749로 이어지면 거짓, 참, 참, 참, 거짓이다. 처음부터 760이면 거짓이다
- **출처:** REQ-11, REQ-31

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(HotB, TempB > 800 or (TempB >= 750 and pre(HotB)))` | 조건부 증명 |

### EVC-173 커넥터 B 뜨거울 때 전류 낮추기

제어기는 `CarB`가 NoCar이면 320을, 차가 있고 `HotB`가 거짓이면서 `ChargeOnB`가 이번 `주기`에도 직전 `주기`에도 참이면 직전 값보다 0.1A(값 1) 큰 값(최대 320)을, 차가 있고 `HotB`가 거짓이면서 `ChargeOnB`가 둘 가운데 한 번이라도 거짓이면 320을, 차가 있고 `HotB`가 참이면 다음 (1)부터 (4) 가운데 먼저 맞는 값을 골라, 즉 (1) `HotB`의 직전 값이 거짓이고 `ChargeOnB`의 직전 값이 참이면 `OfferB`의 직전 값의 절반(버림)과 6A(값 60) 가운데 큰 값을, (2) `HotB`의 직전 값이 참이고 `HotCapB`의 직전 값이 320보다 작으면 그 직전 값을, (3) `ChargeOnB`가 참이면 `CableB`와 `RoomB` 가운데 작은 값의 절반(버림)과 6A 가운데 큰 값을, (4) 모두 아니면 320을 골라, `HotCapB`를 고른 값으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상시
- **근거:** 90도에 이르러 끊기기 전에 덜 뜨거워지게 하면서 충전은 이어 간다
- **검증:** 시험: 32.0A로 충전 중 temp_b_dc가 801이 된 주기에 offer_b_da가 160이고 750이면 160에 머물고 749가 된 주기에 161이고 주기마다 1씩 늘어 160번째 주기에 320이다. 10.0A로 충전 중이면 60이다. 둘이 150씩 충전 중 temp_b_dc가 801이 되면 offer_b_da가 75이고 offer_a_da는 150이다. 둘이 50씩이면 그대로 50이다. 바로 901로 뛰어 고장으로 끊긴 뒤 850에서 이어 가면 160이다. 850인 채 32.0A를 줄 수 있을 때 새로 시작하면 160이다. 혼자 태양광 모드이고 850인 채 solar_spare_da가 200일 때 새로 시작하면 100이다
- **출처:** REQ-11, REQ-31, REQ-32, REQ-5, REQ-7-A1, REQ-31-A1, REQ-31-A2, REQ-29-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `HotCapB == (320 if CarB == 'NoCar' else (min(pre(HotCapB) + 1, 320) if ChargeOnB and pre(ChargeOnB) else 320) if not HotB else max(60, pre(OfferB) // 2) if not pre(HotB) and pre(ChargeOnB) else pre(HotCapB) if pre(HotB) and pre(HotCapB) < 320 else max(60, min(CableB, RoomB) // 2) if ChargeOnB else 320)` | 조건부 증명 |

### EVC-174 커넥터 B 리셋을 기다리다 지나간 예약 시작 기억

**While** `SessionB`가 거짓인 동안, 제어기는 `CarB`가 NoCar가 아니면서, `SchedWinB`이고 `NeedResetB`가 참이고 `SchedSeenB`와 `SchedSkipB`와 `OwnerBarB`의 직전 값이 모두 거짓이거나, `SchedTimeB`이고 `SchedMissB`의 직전 값이 참이면 `SchedMissB`를 참으로, 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 리셋을 기다리는 동안 예약 시작 시각이 지나갔으면 사람이 시작 버튼을 눌러야 충전한다
- **검증:** 시험: 예약 23:00~06:00, 카드 7이 등록된 차가 세 번째 고장으로 리셋을 기다리는 중에 23:00이 되고 23:30에 리셋하면 fault_b가 0이고 relay_b가 0이고 lamp_b가 1이다. 이어서 카드 없이 시작 버튼을 누르면 relay_b가 1이다. 리셋한 뒤 23:40에 sched_on_b를 0으로 했다가 1로 해도 시작 버튼을 누르기 전에는 0이다. 리셋을 기다리는 중인 23:10에 카드가 없는 차를 새로 꽂고 23:30에 리셋한 뒤 카드 7을 대기만 하면 0이고 시작 버튼을 누르면 1이다. 시작 버튼을 누르지 않으면 06:00까지 0이고 다음 날 23:00에 저절로 1이다. 22:50에 리셋했으면 23:00에 저절로 1이다
- **출처:** REQ-11, REQ-30-A2, REQ-30, REQ-30-A6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not SessionB and CarB != 'NoCar' and ((SchedWinB and NeedResetB and not pre(SchedSeenB) and not pre(SchedSkipB) and not pre(OwnerBarB)) or (SchedTimeB and pre(SchedMissB)))` | `SchedMissB` | 조건부 증명 |
| C2 | `not SessionB and not (CarB != 'NoCar' and ((SchedWinB and NeedResetB and not pre(SchedSeenB) and not pre(SchedSkipB) and not pre(OwnerBarB)) or (SchedTimeB and pre(SchedMissB))))` | `not SchedMissB` | 조건부 증명 |

### EVC-175 커넥터 B 신청이 없을 때 카드에 묶기

**While** `SessionB`가 거짓인 동안, 제어기는 `LockB`가 참이면 `GuardB`를 참으로, 아니면 거짓으로 해야 한다

- **분류:** 보안 · 필수 · EARS 상태
- **근거:** 충전이 끝났어도 잠겨 있으면 시작한 카드로만 풀 수 있고, 풀려 있으면 정지 버튼이 누구에게나 들어야 한다
- **검증:** 시험: 카드 7로 충전 중 leak_b가 1이 되고 이어 car_b가 3이 된 뒤 고장 표시가 꺼지면 lock_b가 0이고, car_b가 2로 바뀌어 정지 버튼을 누르고 있으면 시작 버튼을 눌러도 relay_b가 0이고, 정지 버튼을 뗀 뒤 카드 없이 시작 버튼만 새로 누르면 1이다
- **출처:** REQ-11, REQ-22, REQ-23, REQ-25-A3, REQ-28-A1, REQ-28-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not SessionB` | `iff(GuardB, LockB)` | 조건부 증명 |

### EVC-176 커넥터 B 신청이 생기면 지나간 예약 시작 지우기

**While** `SessionB`가 참인 동안, 제어기는 `SvcOnB`이고 `SchedMissB`의 직전 값이 참이고 `SchedTimeB`이면 `SchedMissB`를 참으로, 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 사람이 시작 버튼을 눌러 신청이 생겼으면 지나간 시작을 더 기억할 까닭이 없다
- **검증:** 시험: 리셋한 뒤 시작 버튼을 눌러 충전이 시작된 주기에 거짓이다
- **출처:** REQ-11, REQ-30-A2, REQ-53-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SessionB` | `iff(SchedMissB, SvcOnB and (pre(SchedMissB) and SchedTimeB))` | 조건부 증명 |

### EVC-177 커넥터 B 고장으로 풀린 커넥터의 카드 기억

제어기는 `CarB`가 NoCar가 아니고 `LockB`가 거짓이고 `UnlockTapB`도 `StopCancelB`도 `SunExpireB`도 아니면서, `BoundBackB`이거나 `LockB`와 `GuardB`의 직전 값이 모두 참이거나 `FaultKeepB`의 직전 값이 참이면 `FaultKeepB`를 참으로, 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 고장으로 잠금이 풀렸을 뿐 차를 뽑지 않았으면 시작한 카드는 그대로 유효하다
- **검증:** 시험: 카드 7로 충전 중 leak_b가 1이 되고 이어 car_b가 3이 된 뒤 고장 표시가 꺼지고 car_b가 2로 바뀌었을 때, 카드 없이 시작 버튼만 새로 누르면 relay_b와 lock_b가 1이다. 예약 23:00~06:00으로 충전하다가 고장 중에 06:00이 지나고 고장 표시가 꺼지면 그날 23:00에 카드 없이 저절로 relay_b가 1이다. 고장 중에 카드 7을 새로 대어 끝냈으면 시작 버튼만 눌러서는 0이다
- **출처:** REQ-45, REQ-11, REQ-28-A3, REQ-28, REQ-36-A7

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(FaultKeepB, CarB != 'NoCar' and not LockB and not UnlockTapB and not StopCancelB and not SunExpireB and (BoundBackB or (pre(LockB) and pre(GuardB)) or pre(FaultKeepB)))` | 조건부 증명 |

### EVC-178 커넥터 B 이번 예약 시간에 주인이 멈춘 것 기억

**While** `SessionB`가 거짓인 동안, 제어기는 `CarB`가 NoCar가 아니고 `SchedTimeB`이면서, `UnlockTapB`이고 `SessionB`의 직전 값이 참이거나 `OwnerBarB`의 직전 값이 참이면 `OwnerBarB`를 참으로, 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 주인이 멈춘 차는 예약을 껐다 켜도 그 예약 시간에는 저절로 충전되면 안 된다
- **검증:** 시험: 예약 23:00~06:00으로 충전 중 1:00에 시작한 카드를 대어 멈춘 뒤 sched_on_b를 0으로 했다가 1로 해도 06:00까지 relay_b가 0이고, 그날 23:00에는 버튼 없이 1이다. 그 사이 카드를 다시 대고 시작 버튼을 누르면 1이다
- **출처:** REQ-11, REQ-16-A17

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not SessionB` | `iff(OwnerBarB, CarB != 'NoCar' and SchedTimeB and ((UnlockTapB and pre(SessionB)) or pre(OwnerBarB)))` | 조건부 증명 |

### EVC-179 커넥터 B 다시 시작하면 이번 예약 시간의 멈춤 지우기

**While** `SessionB`가 참인 동안, 제어기는 `SvcOnB`이고 `OwnerBarB`의 직전 값이 참이고 `SchedTimeB`이면 `OwnerBarB`를 참으로, 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 주인이 새로 시작했으면 앞에서 멈춘 일은 끝난 것이다
- **검증:** 시험: 주인이 멈춘 뒤 카드를 다시 대고 시작 버튼을 눌러 충전이 시작된 주기에 거짓이다
- **출처:** REQ-11, REQ-16-A17, REQ-53-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SessionB` | `iff(OwnerBarB, SvcOnB and (pre(OwnerBarB) and SchedTimeB))` | 조건부 증명 |

### EVC-180 커넥터 B 사 온 전기를 보탠 시간 합치기

**When** 매 `주기`에 `SessionB`를 정하고 나면, 제어기는 `SessionB`가 거짓이면 `GridUseB`를 0으로 하고, `SessionB`가 참이면 `ResumeB`일 때 6000으로, 아니고 `SunBuyB`일 때 직전 값보다 1 크게(최대 6000) 하고 둘 다 아닐 때 직전 값을 유지해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 구름이 지나갈 때 사 온 전기를 보태 이어 가되, 충전을 걸어서 끝낼 때까지 모두 합쳐 10분을 넘기지 않아야 한다
- **검증:** 시험: 태양광 모드로 혼자 충전 중 solar_spare_da가 100에서 59가 되면 그 주기에 offer_b_da가 60이고, 그대로이면 6000번째 주기까지 relay_b가 1이고 6001번째 주기에 0이다. 5000주기 뒤에 100이 되었다가 1시간 뒤 다시 0이 되면 1000주기만 더 1이다. 다 쓴 뒤에는 59가 된 주기에 바로 0이다. 멈추고 새로 시작하면 다시 6000주기이다. 남는 전기가 0일 때 시작하면 relay_b가 0이다
- **출처:** REQ-45, REQ-11, REQ-34, REQ-37, REQ-38, REQ-37-A1, REQ-37-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not SessionB` | `GridUseB == 0` | 조건부 증명 |
| C2 | `SessionB and ResumeB` | `GridUseB == 6000` | 조건부 증명 |
| C3 | `SessionB and not ResumeB and SunBuyB` | `GridUseB == min(pre(GridUseB) + 1, 6000)` | 조건부 증명 |
| C4 | `SessionB and not ResumeB and not SunBuyB` | `GridUseB == pre(GridUseB)` | 조건부 증명 |

### EVC-181 커넥터 B 태양광의 남는 전기 기다리기

**When** 매 `주기`에 `SessionB`를 정하고 나면, 제어기는 `SessionB`와 `SolarActB`가 모두 참일 때 `SunLackB`이면 `SunHoldB`를 600으로, `SunLackB`가 아니면 직전 값보다 1 작게(최소 0) 하고, `SessionB`나 `SolarActB`가 거짓이면 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 남는 전기가 6A보다 작으면 태양광 모드인 그 차만 기다린다. 6A 근처에서 오르내릴 때 릴레이가 자주 붙었다 떨어지지 않게 한다
- **검증:** 시험: 태양광 모드이고 집 여유가 충분하고 solar_spare_da가 0일 때 시작하면 relay_b가 0이고 lamp_b가 4이다. solar_spare_da가 60 이상이 된 첫 주기부터 세어 599번째 주기까지 0이고 600번째 주기에 버튼 없이 1이다. 그 사이 한 주기라도 59가 되면 처음부터 다시 센다. 기다리는 중에 solar_on_b가 0이 된 주기에 relay_b가 1이다. 그동안 태양광 모드가 아닌 A는 영향을 받지 않는다. 둘 다 태양광 모드이고 집 여유가 30.0A이고 solar_spare_da가 80일 때 A가 먼저 80으로 충전 중이면 B를 시작해도 A는 80 그대로이고 lamp_b가 4이다
- **출처:** REQ-11, REQ-34, REQ-35, REQ-36, REQ-37, REQ-38, REQ-36-A4, REQ-36-A1, REQ-38-A2, REQ-36-A3, REQ-37-A2, REQ-43, REQ-36-A7, REQ-53-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SessionB and SunLackB` | `SunHoldB == 600` | 조건부 증명 |
| C2 | `SessionB and SolarActB and not SunLackB` | `SunHoldB == max(pre(SunHoldB) - 1, 0)` | 조건부 증명 |
| C3 | `not SessionB or not SolarActB` | `SunHoldB == 0` | 조건부 증명 |

### EVC-183 커넥터 B 우선 충전 버튼 상태 기억

제어기는 매 `주기`에 `PrioHeldB`를 그 `주기`의 `PrioBtnB`와 같은 값으로 두어야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 누르고 있는 동안이 아니라 새로 누른 순간을 우선을 거는 것으로 본다
- **검증:** 시험: prio_btn_b가 1인 채 전원을 켜고 차를 시작하면 prio_b가 0이고, 뗐다가 새로 누르면 1이다
- **출처:** REQ-39

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `PrioHeldB == PrioBtnB` | 증명됨 |

### EVC-184 커넥터 B 우선 걸고 풀기

**When** 매 `주기`에 `SessionB`를 정하고 나면, 제어기는 `PrioOnB`이고 `SessionB`가 참이면 `PrioB`를 참으로, 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 급해진 차의 버튼을 누르면 그 충전이 끝날 때까지 우선이 이어지고, 다 차면 사람이 손대지 않아도 풀려야 한다
- **검증:** 시험: 카드 7로 충전 중 prio_btn_b를 새로 누른 주기에 prio_b가 1이고, 버튼을 떼거나 다시 눌러도 1이다. car_b가 3이 된 주기에 0이고 다시 2가 되어 시작해도 0이다. 7을 새로 대어 멈춘 주기에 0이다. 충전 중 leak_b가 1이 되었다가 고장 표시가 꺼져 이어 갈 때까지 계속 1이다. 둘이 충전 중이고 prio_b가 1일 때 prio_btn_a를 새로 누른 주기에 prio_b가 0이고 prio_a가 1이며, A가 다 차도 prio_b는 0이다. 차가 없거나, 카드를 대기 전이거나, 카드만 대고 시작 버튼을 누르기 전(예약은 꺼짐)에 누르면 0이고 그 뒤 시작해도 0이다
- **출처:** REQ-44-A1, REQ-45, REQ-39, REQ-40, REQ-43, REQ-44, REQ-40-A1, REQ-41-A2, REQ-41-A6, REQ-41-A9, REQ-40-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SessionB and PrioOnB` | `PrioB` | 조건부 증명 |
| C2 | `not SessionB or not PrioOnB` | `not PrioB` | 조건부 증명 |

### EVC-185 커넥터 B 우선 충전 버튼으로 바로 시작하기

**While** `SessionB`의 직전 값이 거짓인 동안, **When** `PrioTakeB`이면, 제어기는 같은 `주기`에 `SessionB`를 참으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 예약 시각을 기다리던 차가 급해지면 예약이 없는 것처럼 바로 충전해야 한다
- **검증:** 시험: 예약 23:00~06:00, 카드 7이 등록되어 lamp_b가 4이고 car_b가 2이고 집 여유가 충분할 때 clock_min 720에 prio_btn_b를 새로 누르면 그 주기에 prio_b와 relay_b와 lock_b가 1이고 lamp_b가 2이다. 태양광 모드이고 solar_spare_da가 0이어도 같다. 카드가 등록되지 않았거나 어젯밤 주인이 충전 중에 카드로 멈췄으면 셋 다 0이다. 다 차서 prio_b가 0이 된 뒤 car_b가 2가 되어도 23:00 전에는 relay_b가 0이고 23:00에 1이다
- **출처:** REQ-40, REQ-43, REQ-40-A1, REQ-41-A6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `PrioTakeB and not pre(SessionB)` | `SessionB` | 조건부 증명 |

### EVC-186 커넥터 B 신청한 뒤 지난 분 세기

**When** 매 `주기`에 `SessionB`를 정하고 나면, 제어기는 `SessionB`의 직전 값과 이번 값이 모두 참이고 `StartPressB`가 아니면 `SessionMinB`를 `AgeNowB`와 같게 하고, 아니면 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 태양광을 기다리기만 한 지 24시간이 지났는지 안다
- **검증:** 시험: clock_min 720에 시작한 주기에 0이고 721이 된 주기에 1이다. 자정을 넘겨 다음 날 719이면 1439이고 720이면 1440이며 더 늘지 않는다. 신청이 끝나거나 시작 버튼을 새로 누르면 0이다
- **출처:** REQ-36-A7, REQ-41-A6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(SessionB) and SessionB and not StartPressB` | `SessionMinB == AgeNowB` | 조건부 증명 |
| C2 | `not pre(SessionB) or not SessionB or StartPressB` | `SessionMinB == 0` | 조건부 증명 |

### EVC-187 커넥터 B 태양광을 하루 기다리기만 한 신청 지우기

**When** `SunExpireB`이면, 제어기는 같은 `주기`에 `SessionB`를 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 낮에 건 충전이 하루가 지나도록 시작되지 않았으면 주인이 모르는 사이에 뒤늦게 충전되지 않아야 한다
- **검증:** 시험: 태양광 모드이고 집 여유가 충분하고 solar_spare_da가 0일 때 clock_min 720에 카드 3으로 시작하면 다음 날 719까지 lamp_b가 4이고 user_b가 3이며, 720이 된 주기에 lamp_b가 1이고 user_b가 0이다. 그 뒤 solar_spare_da가 200이 되어 60초가 지나도 relay_b가 0이다. 719에 solar_spare_da가 100이 되어 60초 뒤 충전이 시작되었으면 720이 지나도 충전한다
- **출처:** REQ-36-A7

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SunExpireB` | `not SessionB` | 조건부 증명 |

### EVC-188 커넥터 B 집 여유가 적으면 옆 차에 양보하고 쉬기

**When** 매 `주기`에 `SessionB`와 `YieldCountB`와 `HotA`를 정하고 나면, 제어기는 `YieldSunB`이거나 `YieldPrioB`이면 `BehindB`를 참으로, 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 두 대에 제대로 나누어 줄 수 없을 때 급한 차나 남는 태양광 전기로 충전하는 차가 먼저 제대로 충전하게 한다
- **검증:** 시험: 두 케이블 32.0A, 한도 40.0A에서 둘이 충전하던 중 home_load_da가 300이 되면(여유 10.0A), A만 태양광 모드이고 solar_spare_da가 400일 때 그 주기에 relay_b가 0이고 lamp_b가 4이고 lock_b가 1이며 A는 100까지 오르고 B는 계속 쉰다. solar_spare_da가 80이면 A는 80이고 B는 0이다. home_load_da가 280이 되면(여유 12.0A) 그 주기부터 세어 100번째 주기에 A가 60이 되고 그 10주기 뒤에 B가 60으로 붙는다. A가 다 차면 100번째 주기에 B가 여유를 모두 받는다. 둘 다 태양광 모드가 아니거나 둘 다 태양광 모드이거나 B가 예약 시간 안이면 둘 다 50이다. B가 쉬고 A가 100을 받는 중에 prio_btn_a를 새로 누르면 A는 계속 100이고 B는 계속 0이다. 우선은 다음과 같다. home_load_da가 230이 되고(여유 17.0A) A에 우선이 걸려 있으면 그 주기에 B가 0이고 A는 170까지 오른다. home_load_da가 220이면(여유 18.0A) B가 60, A가 120이다. home_load_da가 230이고(여유 17.0A) 우선이 걸린 A의 케이블만 8.0A이면 A는 80, B는 90이고, A의 케이블이 12.0A이면 A는 120이고 B는 0이다. 여유 10.0A에서 둘이 50씩 충전 중 prio_btn_a를 새로 누르면 그 주기에 B가 0이고 lamp_b가 4이고 lock_b가 1이며 A는 60이 된 뒤 100까지 오른다. 이어서 prio_btn_b를 새로 누르면 A가 우선을 잃고, 10초를 채운 B가 100번째 주기에 붙으면서 A가 쉰다. 여유 10.0A에서 A가 다 차면 100번째 주기에 B가 100으로 붙는다
- **출처:** REQ-36-A8, REQ-41-A1, REQ-41-A8, REQ-41-A9, REQ-41-A3, REQ-14-A5, REQ-41-A6, REQ-35-A4, REQ-43

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `YieldSunB or YieldPrioB` | `BehindB` | 조건부 증명 |
| C2 | `not YieldSunB and not YieldPrioB` | `not BehindB` | 조건부 증명 |

### EVC-191 커넥터 B의 정전 전의 충전 이어받기

**When** `ResumeB`이면, 제어기는 같은 `주기`에 `SessionB`를 참으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 정전 때 충전하던 차가 멈춘 채로 있어 아침에 차가 안 차 있는 일을 막는다
- **검증:** 시험: 예약이 꺼져 있을 때 saved_ok 1, saved_lamp_b 2, saved_user_b 7, car_b 2로 켜면 카드와 버튼 없이 첫 주기부터 lamp_b가 4이고 user_b가 7이며, 5분에 relay_b가 1이다. car_b가 1이다가 10분 뒤 2가 되면 그 주기에 1이다. saved_ok가 0이거나 saved_user_b가 0이거나 saved_lamp_b가 0이나 1이나 3이면 relay_b가 0에 머물고 user_b가 0이다. 예약 23:00~06:00이고 21:00에 정전되어 21:30에 들어오면 lamp_b가 4이고 23:00에 버튼 없이 1이다. 22:50에 정전되어 23:20에 들어오면 23:25에 1이다. 같은 예약으로 saved_lamp_b 2, outage_min 10000, clock_min 60으로 켜도 5분에 1이고, clock_min 720으로 켜면 그날 23:00에 카드와 버튼 없이 1이다
- **출처:** REQ-45-A10, REQ-45-A7, REQ-45-A1, REQ-45-A3, REQ-45, REQ-49, REQ-16, REQ-43, REQ-53-A3, REQ-53-A5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `ResumeB` | `SessionB` | 조건부 증명 |

### EVC-192 커넥터 B의 아직 이어서 하지 못한 것 기억

**When** 매 `주기`에 `SessionB`와 `ChargeOnB`를 정하고 나면, 제어기는 `SessionB`가 참이고 `ChargeOnB`가 거짓이면서 `ResumeB`이거나 `ResumeDueB`나 `ResumeBackB`의 직전 값이 참이면 `ResumeDueB`를 참으로, 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 5분과 1분의 기다림은 정전 전의 충전을 이어서 하는 첫 번에만 있어야 한다
- **검증:** 시험: 정전 뒤 이어서 충전하다가 집 여유가 6A보다 작아져 쉬면, 여유가 돌아온 지 10초에 relay_b가 1이다
- **출처:** REQ-49-A2, REQ-45, REQ-47, REQ-48

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SessionB and not ChargeOnB` | `iff(ResumeDueB, ResumeB or pre(ResumeDueB) or pre(ResumeBackB))` | 조건부 증명 |
| C2 | `not SessionB or ChargeOnB` | `not ResumeDueB` | 조건부 증명 |

### EVC-193 커넥터 B의 정전된 시간만큼 예약 끝을 늦추기

제어기는 `ResumeB`이고 `CutInB`이면 `ExtLeftB`를 `CutClock`부터 `SchedEndB`까지의 분(자정을 넘으면 1440을 더함)으로 하고, 아니면서 `SchedOnB`가 참이고 `SessionB`나 `ResumeBackB`의 직전 값이 참이면 직전 값보다 `StepMin`만큼 작게(최소 0) 하고, 모두 아니면 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 예약 시간에 정전되어 충전하지 못한 만큼은 끝 시각이 지나도 이어서 충전해야 아침에 차가 차 있다
- **검증:** 시험: 예약 23:00~06:00으로 충전하던 중 02:00에 정전되어 outage_min 120, clock_min 240으로 켜면 04:05부터 충전하고 clock_min 479까지 relay_b가 1이고 480이 된 주기에 0이다. 05:00에 정전되어 07:00에 들어오면(outage_min 120, clock_min 420) 07:05부터 충전하고 08:00에 끊긴다. 07:30에 카드로 멈추면 08:00까지 다시 충전되지 않는다. 예약이 꺼져 있으면 다 찰 때까지 충전한다
- **출처:** REQ-45-A3, REQ-46-A1, REQ-49-A2, REQ-46, REQ-45

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `ExtLeftB == ((SchedEndB - CutClock + 1440) % 1440 if ResumeB and CutInB else max(pre(ExtLeftB) - StepMin, 0) if SchedOnB and (pre(SessionB) or pre(ResumeBackB)) else 0)` | 조건부 증명 |

### EVC-194 커넥터 B의 우선이 걸린 것으로 볼지 정하기

제어기는 `PrioTakeB`이거나 `ResumePrioB`이거나, `PrioB`의 직전 값이 참이면서 `PrioTakeA`도 `ResetWaitB`도 아니거나, `BackPrioB`의 직전 값이 참이고 `StartPressB`이면서 `PrioA`와 `BackPrioA`의 직전 값이 모두 거짓이고 `PrioTakeA`도 `ResetWaitB`도 아니면 `PrioOnB`를 참으로, 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 우선이 걸린 차에는 예약과 태양광 설정이 없는 것과 같으므로 충전 신청을 정하기 전에 우선부터 정해야 한다
- **검증:** 시험: 우선이 걸려 충전 중 세 번째로 leak_b가 1이 된 주기에 need_reset_b가 1이고 prio_b가 0이며, 리셋한 뒤에도 0이다. saved_lamp_b 2, saved_user_b 7, saved_prio_b 1로 켠 첫 주기부터 prio_b가 1이다
- **출처:** REQ-49-A2, REQ-39, REQ-41-A2, REQ-43, REQ-44-A1, REQ-45

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(PrioOnB, PrioTakeB or ResumePrioB or (pre(PrioB) and not PrioTakeA and not ResetWaitB) or (pre(BackPrioB) and StartPressB and not pre(PrioA) and not pre(BackPrioA) and not PrioTakeA and not ResetWaitB))` | 조건부 증명 |

### EVC-195 커넥터 B의 이어서 하기 전에 기다리기

제어기는 `RestoreB`이거나 `ResumeDueB`나 `ResumeBackB`의 직전 값이 참이면서, `BootAge`가 3000 이하이거나 `ResumeGap`의 직전 값이 1보다 크면 `ResumeHoldB`를 참으로, 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 전기가 들어오면 집 안의 것들이 한꺼번에 켜지므로 이어서 하는 차는 5분, 함께 이어서 하는 둘째 차는 1분 더 기다려야 한다
- **검증:** 시험: saved_ok 1, saved_lamp_b 2, saved_user_b 7, car_b 2로 켜면 첫 주기부터 세어 3000번째 주기까지 relay_b가 0이고 3001번째 주기에 1이다. 켠 지 1분에 커넥터 A를 카드로 시작하면 relay_a는 그 주기에 1이다
- **출처:** REQ-48-A1, REQ-49-A2, REQ-47, REQ-48, REQ-49

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(ResumeHoldB, (RestoreB or pre(ResumeDueB) or pre(ResumeBackB)) and (BootAge <= 3000 or pre(ResumeGap) > 1))` | 조건부 증명 |

### EVC-197 커넥터 B의 기다리다 카드로 멈춘 차를 다시 시작할 수 있는 시간 세기

**When** 매 `주기`에 `SessionB`를 정하고 나면, 제어기는 `SessionB`가 거짓이고 `CarB`가 NotReady이거나 Request일 때, `UnlockTapB`이고 `ResumeDueB`의 직전 값이 참이면 `BackLeftB`를 6000으로, 아니면 직전 값보다 1 작게(최소 0) 하고, `SessionB`가 참이거나 `CarB`가 NoCar이거나 Full이면 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 정전 뒤 예전 습관대로 카드를 대고 시작 버튼을 누른 사람의 차가 멈춰 있으면 안 된다
- **검증:** 시험: saved_lamp_b 2, saved_user_b 7로 켠 지 2분에 카드 7을 새로 대면 lock_b가 0이고, 뗀 뒤 시작 버튼을 누르면 lamp_b가 4이다. relay_b는 켠 지 5분에 1이다. 카드를 4분 50초에 대고 시작 버튼을 5분 10초에 누르면 누른 주기에 1이다. 카드를 댄 뒤 차를 뽑고 다른 차를 꽂아 시작 버튼을 눌러도 relay_b가 0이다. 카드 7로 두 대가 기다릴 때 7을 한 번 대고 두 시작 버튼을 차례로 누르면 둘 다 충전한다
- **출처:** REQ-49-A2, REQ-21

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not SessionB and CarB in {'NotReady','Request'} and UnlockTapB and pre(ResumeDueB)` | `BackLeftB == 6000` | 조건부 증명 |
| C2 | `not SessionB and CarB in {'NotReady','Request'} and not (UnlockTapB and pre(ResumeDueB))` | `BackLeftB == max(pre(BackLeftB) - 1, 0)` | 조건부 증명 |
| C3 | `SessionB or not (CarB in {'NotReady','Request'})` | `BackLeftB == 0` | 조건부 증명 |

### EVC-198 커넥터 B의 기다리다 카드로 멈춘 차의 우선 기억

**When** 매 `주기`에 `BackLeftB`를 정하고 나면, 제어기는 `ResumeBackB`이면서, `UnlockTapB`이고 `PrioB`의 직전 값이 참이거나 `BackPrioB`의 직전 값이 참이면 `BackPrioB`를 참으로, 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 우선이 걸려 예약 시간 밖에 충전하던 차도 카드를 대고 시작 버튼을 누르면 다시 이어서 해야 한다
- **검증:** 시험: 예약 23:00~06:00이고 saved_prio_b 1로 낮 12:00에 켠 뒤 카드 7을 대고 시작 버튼을 누르면 prio_b가 1이고 켠 지 5분에 relay_b가 1이다
- **출처:** REQ-49-A2, REQ-43

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `ResumeBackB` | `iff(BackPrioB, (UnlockTapB and pre(PrioB)) or pre(BackPrioB))` | 조건부 증명 |
| C2 | `not ResumeBackB` | `not BackPrioB` | 조건부 증명 |

### EVC-302 커넥터 B 시험 버튼 상태 기억

제어기는 매 `주기`에 `TestHeldB`를 그 `주기`의 `TestBtnB`와 같은 값으로 두어야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 누르고 있는 동안이 아니라 새로 누르는 순간을 시험의 시작으로 본다
- **검증:** 시험: service_key 1로 test_btn_b를 3분 동안 누르고 있으면 test_on_b는 2분 뒤 0이 되고 다시 1이 되지 않으며, 뗐다 다시 누르면 1이다. 누른 채 전원을 켜면 시작하지 않는다
- **출처:** REQ-54

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `TestHeldB == TestBtnB` | 증명됨 |

### EVC-303 커넥터 B 시험할 남은 시간 정하기

**When** 매 `주기`에 `SessionA`와 `SessionB`를 정하고 나면, 제어기는 `TestOkB`가 아니면 `TestLeftB`를 0으로, `TestOkB`이고 `TestGoB`이면 1200으로, `TestOkB`이고 `TestGoB`가 아니면 직전 값보다 1 작게(최소 0) 해야 한다

- **분류:** 안전 · 필수 · EARS 이벤트
- **근거:** 계측기로 재는 2분 동안 전류가 끊기면 안 된다. 다만 정지 버튼과 고장과 집 한도는 언제나 먼저이다
- **검증:** 시험: service_key 1, home_limit_da 400, home_load_da 100, car_a와 car_b 0에서 test_btn_b를 새로 누른 주기부터 1200주기 동안 test_on_b와 relay_b가 1이고 offer_b_da가 60이며 1201번째 주기에 모두 0이다. 카드를 대지 않아도, 예약 시간 밖이어도, car_b가 0과 3 사이의 어느 값이어도 같다. 도중에 stop_btn_b가 1이거나 leak_b가 1이거나 temp_b_dc가 901이거나 home_load_da가 341이거나 service_key가 0인 주기에 셋 다 0이고 그 뒤 원인이 없어져도 0이다. home_load_da가 340이면 이어진다. 도중에 test_btn_b를 다시 눌러도 처음 누른 때부터 2분에 끝난다. 커넥터 A가 충전 중이고 home_load_da가 281(충전기 몫 11.9A)이어도 test_btn_b를 누른 주기에 test_on_b가 1이고 offer_b_da가 60이며 relay_a가 0이고 lamp_a가 4이고, 시험이 끝난 뒤 10초에 relay_a가 다시 1이다. home_load_da가 280이면 relay_a가 계속 1이고 offer_a_da가 60이다. 시험 중 meas_b_da가 200인 채 1분이 지나도 test_on_b가 1이다. home_load_da가 -1인 주기가 600번까지는 이어지고 601번째에 0이다
- **출처:** REQ-52, REQ-53, REQ-54, REQ-55, REQ-56, REQ-6, REQ-52-A1, REQ-55-A1, REQ-55-A2, REQ-54-A1, REQ-56-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not TestOkB` | `TestLeftB == 0` | 조건부 증명 |
| C2 | `TestOkB and TestGoB` | `TestLeftB == 1200` | 조건부 증명 |
| C3 | `TestOkB and not TestGoB` | `TestLeftB == max(pre(TestLeftB) - 1, 0)` | 조건부 증명 |

### EVC-305 커넥터 B 시험 중 표시

제어기는 `TestLeftB`가 0보다 크면 `TestOnB`를 참으로, 아니면 거짓으로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상시
- **근거:** 기사가 시험 전류가 나오는지 알아야 한다
- **검증:** 시험: 한도 40.0A, home_load_da 100에서 커넥터 A가 30.0A로 충전 중일 때 test_btn_b를 새로 누르면 그 주기에 test_on_b가 1이고 offer_b_da가 60이고 offer_a_da가 240이며 relay_a가 1이다. 그때부터 1200주기 동안 test_on_b가 1이다
- **출처:** REQ-54, REQ-55, REQ-56-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(TestOnB, TestLeftB > 0)` | 조건부 증명 |

### EVC-306 커넥터 B 시험할 때 릴레이 붙이기

**While** `TestOnB`가 참인 동안, 제어기는 `RelayB`를 참으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 시험 전류를 내보내려면 릴레이가 붙어야 한다. 카드와 예약은 따지지 않는다
- **검증:** 시험: test_on_b가 1인 모든 주기에 relay_b가 1이다
- **출처:** REQ-53, REQ-54, REQ-55

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `TestOnB` | `RelayB` | 조건부 증명 |

### EVC-307 커넥터 B 시험 전류의 크기

**While** `TestOnB`가 참인 동안, 제어기는 `OfferB`를 6A(값 60)로 해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 시험 전류는 6A로 정해져 있다. 6A는 어느 케이블도 버틴다
- **검증:** 시험: test_on_b가 1인 모든 주기에 offer_b_da가 60이다. 집 여유가 남아도, temp_b_dc가 850이어도, 커넥터 A에 우선이 걸려 있어도 60이다
- **출처:** REQ-54, REQ-57

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `TestOnB` | `OfferB == 60` | 조건부 증명 |

### EVC-309 커넥터 B 시험을 멈춘 정지 버튼 기억

제어기는 `StopBtnB`가 참이고, `TestBusyB`의 직전 값이나 `StopEatB`의 직전 값이 참이거나 `ServiceKey`가 참이면서 `ChargeOnB`의 직전 값이 거짓이면 `StopEatB`를 참으로, 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 기사가 시험을 멈추려고 누른 정지 버튼 때문에 기다리던 손님의 충전 신청이 취소되면 안 된다. 다가오는 예약 한 번은 담당자가 정한 대로 건너뛴다
- **검증:** 시험: 예약 23:00~06:00, 카드 7이 등록된 차가 꽂힌 커넥터 B를 낮 12:00에 시험하다 stop_btn_b를 새로 누르면 그 주기에 relay_b가 0이고 lamp_b가 1이며 그날 23:00에 충전하지 않고 다음 날 23:00에 충전한다. 예약이 꺼져 있고 카드 7로 시작해 집 전기를 한 번도 받지 못하고 기다리는 차이면 정비 모드에서 stop_btn_b를 눌러도 user_b가 7이고 여유가 돌아오면 충전한다
- **출처:** REQ-55, REQ-56, REQ-55-A3, REQ-56-A3, REQ-53-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(StopEatB, StopBtnB and (pre(TestBusyB) or pre(StopEatB) or (ServiceKey and not pre(ChargeOnB))))` | 조건부 증명 |

### EVC-310 커넥터 B 정비 모드에서 카드나 예약 없이 충전 신청 받기

**When** `SvcTakeB`이면, 제어기는 같은 `주기`에 `SessionB`를 참으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 정비 모드에서는 시작 버튼으로 충전할 때도 카드나 예약을 따지지 않는다
- **검증:** 시험: service_key 1, 예약이 꺼져 있고 카드를 한 번도 대지 않은 채 car_b가 2일 때 start_btn_b를 새로 누르면 그 주기에 relay_b와 lock_b가 1이고 user_b가 0이다. 예약 23:00~06:00을 켜 둔 낮 12:00에도 같다. service_key가 0이면 둘 다 충전하지 않는다. car_b가 0이거나 3이면 시작하지 않는다
- **출처:** REQ-53, REQ-53-A1, REQ-53-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SvcTakeB` | `SessionB` | 조건부 증명 |

### EVC-311 커넥터 B 정비 열쇠를 되돌리면 정비 충전 끝내기

**When** `SvcStopB`이면, 제어기는 같은 `주기`에 `SessionB`를 거짓으로 해야 한다

- **분류:** 보안 · 필수 · EARS 이벤트
- **근거:** 정비 모드는 열쇠를 돌린 동안만이고, 카드 없이 시작한 충전이 남으면 아무나 충전할 수 있다
- **검증:** 시험: 카드 없이 정비 충전 중일 때 service_key가 0이 된 주기에 relay_b와 lock_b가 0이고, 다시 1로 해도 저절로 충전하지 않는다. 등록된 카드로 보통 충전 중이던 커넥터는 service_key가 바뀌어도 계속 충전한다
- **출처:** REQ-52, REQ-53-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SvcStopB` | `not SessionB` | 조건부 증명 |

### EVC-312 커넥터 B 정비 충전인지 기억

**When** 매 `주기`에 `SessionB`를 정하고 나면, 제어기는 `SessionB`가 참이면서, `SvcTakeB`이거나 `SvcOnB`의 직전 값이 참이면 `SvcOnB`를 참으로, 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 카드로 시작한 충전과 달리 정지 버튼으로 멈추고 열쇠를 되돌리면 끝내야 한다
- **검증:** 시험: 카드 없이 정비 충전 중일 때 stop_btn_b를 누르면 그 주기에 relay_b와 lock_b가 0이다. 예약 23:00, 카드 7이 등록된 차를 낮에 정비 충전하다 멈추면 user_b가 7로 남고 23:00에 저절로 충전한다. 정비 충전 중에 23:00이 되고 23:10에 열쇠를 되돌리면 그 주기에 끊기고 다음 주기에 예약으로 충전한다
- **출처:** REQ-53-A1, REQ-53-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SessionB` | `iff(SvcOnB, SvcTakeB or pre(SvcOnB))` | 조건부 증명 |
| C2 | `not SessionB` | `not SvcOnB` | 조건부 증명 |

## 증명된 성질

| ID | 성질 | 식 | 판정 |
|---|---|---|---|
| EVC-P101 | 직전 주기에 시작한 카드에 묶이지 않은(GuardB가 거짓인) 커넥터에서 정지 버튼이 눌려 있었고 이번 주기에 시작 버튼이 눌려 있지 않으면 충전 전기가 통하지 않는다. 다만 예약으로 저절로 시작하는 때(AutoStartB)와 예약을 꺼서 시작하는 때(ReleaseStartB)와 우선 충전 버튼으로 시작하는 때(PrioTakeB)와 정비 모드에서 누른 정지 버튼이던 때(StopEatB의 직전 값이 참)는 뺀다 | `implies(pre(StopBtnB) and not pre(GuardB) and not StartBtnB and not AutoStartB and not ReleaseStartB and not PrioTakeB and not pre(StopEatB), not ChargeOnB)` | 증명됨 (3단계 귀납) |
| EVC-P102 | 직전 주기에 시작한 카드에 묶여 있지 않던(GuardB가 거짓이던) 커넥터는 정지 버튼이 눌려 있으면 전기가 통하지 않고 차에 내주는 전류도 0이다 | `implies(StopBtnB and not pre(GuardB), not RelayB and OfferB == 0)` | 증명됨 (1단계 귀납) |
| EVC-P103 | 충전 전기가 새로 통하기 시작하는 것은 차가 충전을 요구하고 있고 이번 주기에 시작(StartPressB)이나 예약(AutoStartB)이나 예약 끄기(ReleaseStartB)나 우선 충전 버튼(PrioTakeB)으로 시작했거나 직전 주기에 신청이 살아 있었고 차가 준비되기를 60초(600주기) 넘게 기다리지 않았을 때뿐이다. 정비 충전을 시작한 때(SvcTakeB)도 든다 | `implies(ChargeOnB and not pre(ChargeOnB), CarB == 'Request' and (StartPressB or AutoStartB or ReleaseStartB or PrioTakeB or SvcTakeB or (pre(SessionB) and WaitCountB <= 600)))` | 증명됨 (1단계 귀납) |
| EVC-P104 | 차에 내주는 전류는 언제나 케이블이 버티는 전류를 넘지 않는다 | `OfferB <= CableB` | 증명됨 (1단계 귀납) |
| EVC-P105 | 직전 주기에 충전 전기가 통하고 있었고 그때까지 과전류가 50주기 이상 이어졌는데 이번 주기의 측정 전류도 직전 주기에 내준 전류보다 1.0A 넘게 많으면 이번 주기에 충전 전기가 통하지 않는다 | `implies(pre(ChargeOnB) and pre(OverCountB) >= 50 and MeasB > pre(OfferB) + 10, not ChargeOnB)` | 증명됨 (2단계 귀납) |
| EVC-P107 | 차가 다 찼다고 하면 충전 전기가 통하지 않으며 완료 표시는 차가 다 찼다고 할 때만 나오고 그때는 언제나 나온다 | `implies(CarB == 'Full', not ChargeOnB) and iff(LampB == 'Done', CarB == 'Full')` | 증명됨 (1단계 귀납) |
| EVC-P108 | 커넥터 B가 예약 시간 밖(SchedOutB)도 고장 난 상태(InFaultB)도 아니고 옆 차에 양보할 시간(YieldCountB)이 남아 있지 않고 차가 충전을 요구하고 집 전류 센서가 정상이며 집 여유(HomeRoom)가 6A 이상이고 두 커넥터가 모두 전기를 받을 차례(Both)는 아니고 집 전기가 모자란 뒤의 10초 기다림이 남아 있지 않고 길게 쉬는 중(RestBlockB)도 쉬는 중의 취소(직전 주기에 PausedB)도 태양광의 남는 전기를 기다리는 때(SunHoldB가 0보다 큼)도 과전류로 끊는 때도 옆 차에 밀린 때(BehindB)도 정전 뒤 이어서 하기 전의 기다림(ResumeHoldB)도 시험 때문에 미루는 중(TestHoldB)도 아니면 시작한 주기에 충전 전기가 통하고 내주는 전류가 0보다 크다. 정비 열쇠를 되돌려 정비 충전이 끝나는 때(SvcStopB)는 뺀다 | `implies(StartPressB and not SchedOutB and not InFaultB and YieldCountB == 0 and CarB == 'Request' and HomeLoad >= 0 and HomeLoad <= 1000 and HomeRoom >= 60 and not Both and pre(HoldCountB) == 0 and not RestBlockB and not pre(PausedB) and SunHoldB == 0 and not OverTripB and not BehindB and not ResumeHoldB and not TestHoldB and not SvcStopB, ChargeOnB and OfferB > 0)` | 증명됨 (1단계 귀납) |
| EVC-P109 | 충전 전기가 통하다가 끊긴 주기에 집 전기가 모자라지도 않고(HomeShort가 아니고) 고장 난 상태(InFaultB)도 아니고 태양광의 남는 전기가 모자라 끊긴 것(SunLackB)도 옆 차에 밀린 것(BehindB)도 아니고 새로 시작하지도 않았으면 충전 신청이 남아 있지 않다 | `implies(pre(ChargeOnB) and not ChargeOnB and not HomeShort and not InFaultB and not SunLackB and not BehindB and not StartPressB, not SessionB)` | 증명됨 (2단계 귀납) |
| EVC-P110 | 직전 주기부터 눌려 있던 시작 버튼이고 직전 주기에 살아 있던 충전 신청이 없으면 충전 전기가 새로 통하는 것은 예약으로 저절로 시작한 때(AutoStartB)나 예약을 꺼서 시작한 때(ReleaseStartB)나 우선 충전 버튼으로 시작한 때(PrioTakeB)뿐이다 | `implies(ChargeOnB and not pre(ChargeOnB) and pre(StartHeldB) and not pre(SessionB), AutoStartB or ReleaseStartB or PrioTakeB)` | 증명됨 (1단계 귀납) |
| EVC-P113 | 한쪽에 우선이 걸려 나누는 때(LeadB나 LeadA)를 빼고 커넥터 B에 충전 전기가 통하는 동안 내주는 전류는 다음 가운데 하나이다. 자기 케이블이 버티는 값, 집 여유(HomeRoom) 전부, 둘로 나누는 때(Split)의 집 여유 절반(버림)이나 A의 케이블이 버티는 값, 직전 주기에 충전 전기가 통하던 커넥터의 그때 몫(RoomB나 RoomA)보다 0.1A 올린 값, 뜨거워서 낮춘 상한(HotCapB), 직전 주기의 몫이 6A보다 작았다가 혼자가 되어 바로 올린 6A, 자기나 함께 나누는 옆 차의 태양광 몫(SunLimB나 SunLimA) | `implies(ChargeOnB and not LeadB and not LeadA, OfferB == CableB or OfferB == HotCapB or OfferB == HomeRoom or (Split and (OfferB == HomeRoom // 2 or OfferB == CableA)) or (pre(ChargeOnB) and OfferB == pre(RoomB) + 1) or (Both and pre(ChargeOnA) and OfferB == pre(RoomA) + 1) or (OfferB == 60 and not Split and pre(ChargeOnB) and pre(RoomB) < 60) or (SunLimB < 1000 and OfferB == SunLimB) or (Split and SunLimA < 1000 and OfferB == SunLimA))` | 증명됨 (1단계 귀납) |
| EVC-P114 | 커넥터 B에서 충전 중이던 차가 계속 충전을 요구하고 시작한 카드를 새로 대지 않았고(UnlockTapB가 아님) 집 전류 센서가 정상이며 집 여유(HomeRoom. 시험마다 6A를 뺀 값)가 6A 이상이고 과전류로 끊는 때도 예약 시간 밖(SchedOutB)도 예약을 끈 때도 고장 난 상태(InFaultB)도 아니고, 태양광 모드로 예약 시간 밖에서 충전하면서 사 온 전기를 보탠 시간을 합쳐 10분(6000주기) 다 썼고 태양광의 남는 전기가 6A보다 작은(옆에 태양광 모드 차가 있으면 12A보다 작은) 때도 집 여유가 적어 옆 차에 밀린(BehindB) 때도 아니면 옆 커넥터가 충전하든 시험하든 관계없이 충전 전기가 계속 통한다. 직전 주기에 정비 충전(SvcOnB)이던 때는 뺀다 | `implies(pre(ChargeOnB) and CarB == 'Request' and HomeLoad >= 0 and HomeLoad <= 1000 and HomeRoom >= 60 and not UnlockTapB and not OverTripB and not InFaultB and not SchedOutB and not (pre(SchedOnB) and not SchedOnB) and not (SolarOnB and not SchedWinB and (SolarSpare < 60 or (SolarOnA and SolarSpare < 120)) and pre(GridUseB) >= 6000) and not BehindB and not pre(SvcOnB), ChargeOnB)` | 증명됨 (2단계 귀납) |
| EVC-P115 | 직전 주기에 신청이 살아 있었고 차가 직전 주기에도 이번 주기에도 충전을 요구하면 듣는 정지 버튼(StopActB)이나 시작한 카드(UnlockTapB)나 과전류나 쉬는 중의 취소(RestCancelB)로 끝나거나 예약 시간 밖(SchedOutB)이거나 예약을 끈 때이거나 태양광을 기다린 지 하루가 지난 때(SunExpireB)가 아닌 한 신청이 계속 살아 있다. 직전 주기에 정비 충전(SvcOnB)이던 때는 뺀다 | `implies(pre(SessionB) and pre(CarB) == 'Request' and CarB == 'Request' and not StopActB and not UnlockTapB and not OverTripB and not RestCancelB and not SchedOutB and not (pre(SchedOnB) and not SchedOnB) and not SunExpireB and not pre(SvcOnB), SessionB)` | 증명됨 (1단계 귀납) |
| EVC-P116 | 신청이 살아 있고 충전 전기가 통하지 않던 중에 차가 충전을 요구하고 집 전류 센서가 정상이며 집 여유(HomeRoom)가 6A 이상이고 태양광 모드(SolarActB)이면 태양광의 남는 전기도 12A 이상(옆에 차가 없으면 6A 이상)인데도 커넥터 B에 충전 전기가 통하지 않으면 B가 고장 난 상태(InFaultB)이거나 시험 때문에 미루는 중(TestHoldB)이거나 옆 차에 밀린 때(BehindB)이거나 B의 10초나 60초 기다림(HoldCountB나 SunHoldB)의 남은 주기가 줄어들거나 B가 길게 쉬는 중(RestBlockB)이거나 정전 뒤 이어서 하기 전의 5분이나 1분을 기다리는 중(ResumeHoldB)이거나 B가 충전할 수 있는 옆 차에 양보하는 중(YieldingB)이거나 두 번째로 붙기를 기다리기 시작했거나(기다리는 중에 우선이 새로 걸려 다시 세는 것도 듦) 그 남은 주기(JoinWait)가 줄어든다 | `implies(pre(SessionB) and not pre(ChargeOnB) and SessionB and CarB == 'Request' and HomeLoad >= 0 and HomeLoad <= 1000 and HomeRoom >= 60 and (not SolarActB or SolarSpare >= 120 or (SolarSpare >= 60 and CarA == 'NoCar')) and not ChargeOnB, InFaultB or TestHoldB or BehindB or HoldCountB < pre(HoldCountB) or SunHoldB < pre(SunHoldB) or RestBlockB or ResumeHoldB or YieldingB or (Both and not pre(Both)) or (PrioB and not pre(PrioB)) or (PrioA and not pre(PrioA)) or JoinWait < pre(JoinWait))` | 증명됨 (1단계 귀납) |
| EVC-P118 | 직전 주기에 충전하다가 집 전기 부족이나 고장으로 쉬는 중이었고 차가 꽂혀 있으며 다 차지 않았고 시작한 카드를 새로 대지 않았고 시작도 일어나지 않았고 예약 시간 밖(SchedOutB)도 예약을 끈 때도 아니면, 정지 버튼을 눌러도, 차가 준비되었든 아니든 신청이 계속 살아 있다. 쉬는 중인 커넥터는 언제나 시작한 카드에 묶여 있다(GuardB). 정비 충전(SvcOnB)은 묶이지 않고 쉴 수 있으며, 직전 주기에 정비 충전이던 때는 신청이 이어진다는 말에서 뺀다 | `implies(PausedB, GuardB or SvcOnB) and implies(pre(PausedB) and CarB in {'NotReady','Request'} and not UnlockTapB and not StartPressB and not SchedOutB and not (pre(SchedOnB) and not SchedOnB) and not pre(SvcOnB), SessionB)` | 증명됨 (2단계 귀납) |
| EVC-P121 | 직전 주기에 쉬는 중이던 커넥터 B에서 고장 난 상태(InFaultB)도 아니고 직전 주기에 정전 뒤 이어서 하기 전의 기다림(ResumeHoldB)도 아니었을 때 시작 버튼을 새로 누르면 신청이 없어지고 충전 전기가 통하지 않으며 신청이 없던 커넥터는 시작이나 예약(AutoStartB)이나 예약 끄기(ReleaseStartB)나 우선 충전 버튼(PrioTakeB)으로 시작이 일어나기 전에는 충전 전기가 통하지 않는다. 정비 충전을 시작한 때(SvcTakeB)도 시작으로 본다. 쉬는 중인 커넥터는 시작한 카드에 묶여 있거나(GuardB) 정비 충전(SvcOnB)이다 | `implies(pre(PausedB) and StartBtnB and not pre(StartHeldB) and not InFaultB and not pre(ResumeHoldB), not SessionB and not ChargeOnB) and implies(not pre(SessionB) and not StartPressB and not AutoStartB and not ReleaseStartB and not PrioTakeB and not SvcTakeB, not ChargeOnB) and implies(PausedB, GuardB or SvcOnB)` | 증명됨 (2단계 귀납) |
| EVC-P122 | 커넥터 A가 충전 중일 때 커넥터 B에 충전 전기가 새로 통하면 직전 주기에 이미 둘로 나누는 때(Split)였고 두 번째를 기다리는 남은 주기가 1이었다 | `implies(ChargeOnB and not pre(ChargeOnB) and pre(ChargeOnA) and ChargeOnA, pre(Both) and pre(JoinWait) == 1)` | 증명됨 (2단계 귀납) |
| EVC-P125 | 두 커넥터에 모두 충전 전기가 통하고 있었고 B의 전류를 낮춘 지 5초(50주기)가 지났는데 B의 차가 내준 전류보다 1.0A 넘게 써서 다른 전기 제품과 두 차가 쓰는 전류의 합이 집 한도(LimitUse)를 넘으면 그 주기에 B의 전기가 끊긴다 | `implies(pre(ChargeOnB) and pre(ChargeOnA) and pre(DropAgeB) >= 50 and MeasB > pre(OfferB) + 10 and LastLoad + MeasB + MeasA > LimitUse, not ChargeOnB)` | 증명됨 (2단계 귀납) |
| EVC-P126 | 예약이 켜져 있고 우선이 걸려 있지 않고(PrioB가 거짓) 정전된 시간만큼 이어서 충전하는 중이 아니면(ExtLeftB가 0) 예약 시작 시각부터 끝 시각 바로 앞까지가 아닌 모든 시각에 충전 전기가 통하지 않고 시험 전류 말고는 내주는 전류가 0이다. 끝 시각이 시작 시각보다 작으면 다음 날의 끝 시각이고, 두 시각이 같으면 모든 시각이 여기에 든다. 정비 충전(SvcOnB)인 때는 뺀다 | `implies(SchedOnB and not PrioB and not SvcOnB and ExtLeftB == 0 and ((SchedBeginB <= SchedEndB and (Clock < SchedBeginB or Clock >= SchedEndB)) or (SchedBeginB > SchedEndB and Clock < SchedBeginB and Clock >= SchedEndB)), not ChargeOnB and (OfferB == 0 or TestOnB))` | 증명됨 (1단계 귀납) |
| EVC-P127 | 예약 시간 안에 차가 충전을 요구하고 집 전류 센서가 정상이며 집 여유(HomeRoom)가 6A 이상이고 신청이 살아 있거나 저절로 시작할 기회가 남아 있으면(직전 주기에 카드가 등록되어 있었고 신청도 SchedSeenB도 SchedSkipB도 이번 예약 시각대에 주인이 멈춘 것(OwnerBarB)도 리셋을 기다리는 동안 지나간 예약 시작(SchedMissB)도 없었고 듣는 정지 버튼도 시작한 카드를 새로 댄 것도 아님), 충전 전기가 통하거나, 고장 난 상태이거나, 시험 때문에 미루는 중(TestHoldB)이거나, 집 전기가 모자란 뒤의 기다림(많아야 10초)이나 우선이 걸린 옆 차에 밀려 쉬는 기다림(HoldCountB가 0보다 큼)이 남았거나, 길게 쉬는 중이거나(1시간 안에 세 번째 이상 쉰 뒤 쉬기 시작한 지 5분이 지나지 않음), 정전 뒤 이어서 하기 전의 5분이나 1분을 기다리는 중이거나(ResumeHoldB), 옆 커넥터 때문에 차례를 기다린다(옆에 충전 전기가 통하면서 순서를 기다리는 주기나 양보할 주기가 남음). 또 두 커넥터에 양보할 주기가 함께 남아 서로 기다리는 일은 없다 | `(YieldCountB == 0 or YieldCountA == 0) and implies(SchedWinB and CarB == 'Request' and HomeLoad >= 0 and HomeLoad <= 1000 and HomeRoom >= 60 and (SessionB or (pre(OwnerB) != 0 and not pre(SessionB) and not pre(SchedSeenB) and not pre(SchedSkipB) and not pre(OwnerBarB) and not pre(SchedMissB) and not StopActB and not UnlockTapB)), ChargeOnB or InFaultB or TestHoldB or HoldCountB > 0 or (LongRestB and RestAge1B < 3000) or ResumeHoldB or (ChargeOnA and (JoinWait > 0 or YieldCountB > 0)))` | 증명됨 (2단계 귀납) |
| EVC-P128 | 직전 주기에도 이번 주기에도 예약 시간 안이고 차가 꽂혀 있으면(직전 주기는 SchedSeenB로 앎), 직전 주기에 카드가 등록되어 있었지만 신청이 없던 커넥터에는 시작(StartPressB)하거나 우선 충전 버튼으로 시작(PrioTakeB)하지 않는 한 충전 전기가 통하지 않는다. 그런 주기에는 어떻게 끊었는지와 관계없이 SchedSeenB가 참으로 남는다. 다만 정비 충전 중이거나 직전 주기에 정비 충전이던 때(SvcOnB)의 SchedSeenB와, 정비 충전을 시작한 때(SvcTakeB)는 뺀다. 예약이 켜진 채 정전된 시간만큼 이어서 충전하는 중(ExtLeftB가 0보다 큼)이고 차가 꽂혀 있으면 정비 충전과 관계없이 SchedSeenB가 참이다 | `implies(SchedWinB and CarB != 'NoCar' and not SvcOnB and not pre(SvcOnB), SchedSeenB) and implies(pre(SchedSeenB) and pre(OwnerB) != 0 and not pre(SessionB) and not StartPressB and not PrioTakeB and not SvcTakeB, not ChargeOnB) and implies(SchedOnB and ExtLeftB > 0 and CarB != 'NoCar', SchedSeenB)` | 증명됨 (2단계 귀납) |
| EVC-P129 | 카드가 등록되어 있고 시작한 카드에 묶이지 않은(GuardB가 거짓인) 커넥터에 차가 꽂힌 채 시작 시각을 기다리는 동안(SchedWaitB) 정지 버튼을 새로 누르면(직전 주기에 우선이 걸려 있던 때와 정비 충전 중이던 때(SvcOnB의 직전 값이 참)는 빼고) 건너뛰기(SchedSkipB)가 생긴다. 건너뛰기가 있는 동안에는 시작 버튼이나 우선 충전 버튼으로 한 신청 없이 충전 전기가 새로 통하지 않는다. 건너뛰기는 차가 꽂혀 있고 예약이 켜져 있으면 예약 시간이 시작될 때와 이어지는 동안 남고, 예약 시간이 끝난 첫 주기(직전 주기에 SchedSeenB)에 정지 버튼을 새로 누르지 않으면 없어진다. 건너뛰기가 있어도 정비 충전은 시작할 수 있다(SvcTakeB) | `implies(SchedWaitB and CarB != 'NoCar' and pre(OwnerB) != 0 and not pre(GuardB) and not pre(PrioB) and StopBtnB and not pre(StopHeldB)  and not pre(SvcOnB), SchedSkipB) and implies(pre(SchedSkipB) and not pre(SessionB) and not StartPressB and not PrioTakeB and not SvcTakeB, not ChargeOnB) and implies(pre(SchedSkipB) and SchedWinB and CarB != 'NoCar', SchedSkipB) and implies(pre(SchedSeenB) and SchedOutB and not (StopBtnB and not pre(StopHeldB)), not SchedSkipB)` | 증명됨 (2단계 귀납) |
| EVC-P136 | 주인이 카드로 멈춘 차(직전 주기에 OwnerStopB가 참)는 시작(StartPressB)하거나 예약 시각에 저절로 시작(AutoStartB)하지 않으면 충전 전기가 통하지 않는다. 충전 전기가 통하던 커넥터에서 시작한 카드를 새로 대면 차가 꽂혀 있는 한 OwnerStopB가 참이 된다. 정비 충전을 시작하거나 이어 가는 때(SvcTakeB, SvcOnB)와, 카드에 묶이지 않은 정비 충전에서 카드를 댄 때는 뺀다 | `implies(pre(OwnerStopB) and not StartPressB and not AutoStartB and not SvcTakeB and not SvcOnB, not ChargeOnB) and implies(pre(ChargeOnB) and pre(LockB) and pre(GuardB) and CardId == pre(OwnerB) and CardId != 0 and pre(CardHeld) != CardId and CarB != 'NoCar', OwnerStopB)` | 증명됨 (2단계 귀납) |
| EVC-P130 | 충전 전기가 통하거나 신청이 살아 있거나 잠겼거나 시작한 카드에 묶였거나(GuardB) 고장으로 풀린 뒤에도 카드가 유효하거나(FaultKeepB) 카드로 멈췄다가 다시 시작할 수 있는(BackLeftB가 0보다 큼) 커넥터에는 언제나 등록된 카드의 번호가 있고, 차가 꽂혀 있는 동안 등록된 카드가 다른 카드로 바뀌지 않고, 차가 없는 커넥터에는 카드 등록이 남아 있지 않다. 카드 등록이 새로 생기거나 바뀌는 것은, 전원이 켜진 첫 주기에 정전 직전 그 커넥터에 등록되어 있던 카드(SavedUserB)를 되살리거나, 시작 버튼을 새로 눌렀거나 예약 시간 안(SchedWinB)이고, 그 카드를 지금 대고 있거나 그 카드가 직전 주기까지 시작을 기다리던 카드(PendCard)로서 새로 댄 지 10분(6000주기)을 넘지 않았을 때뿐이다. 정비 충전(SvcOnB)은 등록된 카드가 없어도 된다. 정비 충전이 아닌 채 잠긴 커넥터는 언제나 시작한 카드에 묶여 있다 | `implies(((ChargeOnB or SessionB or LockB) and not SvcOnB) or GuardB or FaultKeepB or BackLeftB > 0, OwnerB >= 1 and OwnerB <= 50) and implies(CarB == 'NoCar', OwnerB == 0) and implies(pre(OwnerB) != 0 and OwnerB != 0, OwnerB == pre(OwnerB)) and implies(OwnerB != 0 and OwnerB != pre(OwnerB), (BootNow and SavedOk and OwnerB == SavedUserB) or ((StartBtnB and not pre(StartHeldB)) or SchedWinB) and (CardId == OwnerB or (pre(PendCard) == OwnerB and pre(PendAge) + 1 <= 6000))) and implies(LockB and not SvcOnB, GuardB)` | 증명됨 (2단계 귀납) |
| EVC-P131 | 충전하다가 쉬는 중인 커넥터는 신청이 살아 있고 시작한 카드에 묶여 있다(GuardB). 직전 주기에 잠겨 있던 커넥터는 고장 난 상태(InFaultB)도 시작한 카드를 새로 댄 것(UnlockTapB)도 아니고 차가 꽂혀 있으면 계속 잠겨 있다. 잠긴 커넥터의 표시등은 차가 다 찼을 때의 완료를 빼면 충전 중이나 기다리는 중뿐이고, 차에 충전 전기가 통하는 커넥터는 언제나 잠겨 있다. 정비 충전(SvcOnB)은 시작한 카드에 묶이지 않고, 끝나면 잠금이 풀린다(SvcEndB) | `implies(PausedB, SessionB and (GuardB or SvcOnB)) and implies(pre(LockB) and not InFaultB and not UnlockTapB and CarB != 'NoCar' and not SvcEndB, LockB) and implies(LockB, LampB in {'Charging','Waiting'} or (CarB == 'Full' and LampB == 'Done')) and implies(ChargeOnB, LockB)` | 증명됨 (2단계 귀납) |
| EVC-P132 | 잠금이 풀리는 것은 차 없음이 되었거나 카드 리더에 그 커넥터에 등록된 카드가 닿아 있거나 그 커넥터에 고장 표시가 켜졌을 때뿐이다. 정비 충전(SvcOnB)이 끝난 때도 풀린다 | `implies(pre(LockB) and not LockB, CarB == 'NoCar' or (CardId != 0 and CardId == pre(OwnerB)) or FaultB != 'NoFault' or (pre(SvcOnB) and not SessionB))` | 증명됨 (1단계 귀납) |
| EVC-P133 | 충전 전기가 통하던 커넥터에서, 등록된 카드가 리더에 닿아 있지 않고 차가 계속 충전을 요구하고 집 전기가 모자라지 않고(HomeShort가 아님) 고장 표시가 켜지지도 않고 태양광의 남는 전기가 모자라 끊는 때(SunLackB)도 옆 차에 밀린 때(BehindB)도 과전류로 끊는 때도 예약 시간 밖도 예약을 끈 때도 아니면, 정지 버튼이나 시작 버튼을 어떻게 누르든 충전 전기가 계속 통한다. 직전 주기에 정비 충전(SvcOnB)이던 때는 뺀다 | `implies(pre(ChargeOnB) and CardId != pre(OwnerB) and CarB == 'Request' and not HomeShort and FaultB == 'NoFault' and not SunLackB and not BehindB and not OverTripB and not SchedOutB and not (pre(SchedOnB) and not SchedOnB) and not pre(SvcOnB), ChargeOnB)` | 증명됨 (2단계 귀납) |
| EVC-P134 | 잠겼거나 고장으로 잠금만 풀린(GuardB) 커넥터에 등록된 카드를 새로 대면 그 주기에 전기가 끊기고 잠금이 풀리며, 차가 꽂혀 있으면 카드 등록은 그대로 남는다 | `implies(pre(GuardB) and CardId == pre(OwnerB) and CardId != 0 and pre(CardHeld) != CardId, not ChargeOnB and not LockB and (CarB == 'NoCar' or OwnerB == pre(OwnerB)))` | 증명됨 (1단계 귀납) |
| EVC-P137 | 누설이 감지되거나 온도가 90.0도(값 900)를 넘는 주기에는 커넥터 B에 전기가 통하지 않고 내주는 전류가 0이며 고장 표시가 켜져 있다. 고장 표시가 켜진 동안에는 언제나 전기가 통하지 않는다 | `implies(LeakB or TempB > 900, FaultB != 'NoFault') and implies(LeakB or TempB > 900 or FaultB != 'NoFault', not RelayB and OfferB == 0)` | 증명됨 (1단계 귀납) |
| EVC-P138 | 커넥터 B에 고장 표시가 켜져 있는 동안에는 잠겨 있지 않다 | `implies(FaultB != 'NoFault', not LockB)` | 증명됨 (1단계 귀납) |
| EVC-P139 | 고장 표시가 꺼진 주기에 충전 신청이 살아 있고 차가 충전을 요구하고 옆 커넥터에 차가 없고 집 전류 센서가 정상이며 집 여유(HomeRoom)가 6A 이상이고 집 전기가 모자란 뒤의 기다림(HoldCountB와 RestBlockB)도 태양광의 남는 전기를 기다리는 것(SunHoldB)도 정전 뒤 이어서 하기 전의 기다림(ResumeHoldB)도 시험 때문에 미루는 중(TestHoldB)인 것도 없으면 그 주기에 커넥터 B에 충전 전기가 통하고 잠긴다 | `implies(pre(FaultB) != 'NoFault' and FaultB == 'NoFault' and SessionB and CarB == 'Request' and CarA == 'NoCar' and HomeLoad >= 0 and HomeLoad <= 1000 and HomeRoom >= 60 and HoldCountB == 0 and SunHoldB == 0 and not RestBlockB and not ResumeHoldB and not TestHoldB, ChargeOnB and LockB)` | 증명됨 (1단계 귀납) |
| EVC-P140 | 리셋을 기다리는 커넥터 B는 고장 표시가 켜져 있고 전기가 통하지 않으며, 누설도 90도 초과도 없을 때 정비 열쇠를 돌린 채 리셋 버튼을 새로 누르지 않는 한 계속 리셋을 기다린다. 차가 꽂혀 있고 고장이 이미 두 번 난 뒤(FaultCountB의 직전 값이 2) 고장 표시가 새로 켜지면 리셋을 기다린다 | `implies(NeedResetB, FaultB != 'NoFault' and not RelayB) and implies(pre(NeedResetB) and (LeakB or TempB > 900 or not ServiceKey or not ResetBtn or pre(ResetHeld)), NeedResetB) and implies(CarB != 'NoCar' and pre(FaultCountB) == 2 and pre(FaultB) == 'NoFault' and FaultB != 'NoFault', NeedResetB)` | 증명됨 (2단계 귀납) |
| EVC-P141 | 커넥터 B의 온도가 80.0도(값 800)를 넘으면 내주는 전류는 줄 수 있는 최대 전류의 절반인 16.0A(값 160)를 넘지 않는다. 직전 주기에도 충전 전기가 통했는데 이번 주기에 뜨거운 상태(HotB)가 새로 되면 직전 주기에 내준 전류의 절반과 6A(값 60) 가운데 큰 값을 넘지 않는다. 뜨거운 동안의 상한(HotCapB)은 16.0A 이하이거나 아직 정하지 않은 320이다 | `implies(HotB, HotCapB <= 160 or HotCapB == 320) and implies(TempB > 800, OfferB <= 160) and implies(pre(ChargeOnB) and TempB > 800 and not pre(HotB), OfferB <= max(60, pre(OfferB) // 2))` | 증명됨 (2단계 귀납) |
| EVC-P143 | 예약 시간 안에 커넥터 B의 차가 충전을 요구하기 시작했거나(직전 주기에는 아니었음) 충전을 요구하는 차가 예약 시간 안에 있는 첫 주기(직전 주기에 SchedSeenB가 거짓)이고, 직전 주기에 커넥터 B에 등록된 카드도 건너뛰기(SchedSkipB)도 리셋을 기다리는 동안 지나간 예약 시작(SchedMissB)도 없지만 댄 지 10분(6000주기)이 지나지 않고 시작을 기다리는 카드(PendCard)가 있고, 이번 주기에 카드를 대거나 B의 정지 버튼이나 A의 시작 버튼을 누르지 않았으면, 시작 버튼 없이도 그 카드가 커넥터 B에 등록되고 충전 신청이 생긴다. 다만 과전류로 끊는 때와 고장 표시가 켜진 때와 전원이 켜진 첫 주기(BootNow)는 뺀다. 등록된 카드가 없는 커넥터에는 신청도 시작한 카드에 묶인 것(GuardB)도 고장으로 풀린 뒤에도 유효한 카드(FaultKeepB)도 없다. 그런 커넥터에는 카드로 멈췄다가 다시 시작할 수 있는 시간(BackLeftB)도 없다. 등록된 카드가 없어도 정비 충전(SvcOnB)의 신청은 있을 수 있다. 직전 주기에 충전 신청이 있던 때도 뺀다 | `implies(OwnerB == 0 and not SvcOnB, not SessionB and not GuardB and not FaultKeepB and BackLeftB == 0) and implies(SchedWinB and CarB == 'Request' and (pre(CarB) != 'Request' or not pre(SchedSeenB)) and pre(OwnerB) == 0 and not pre(SessionB) and not pre(SchedSkipB) and not pre(SchedMissB) and pre(PendCard) != 0 and pre(PendAge) < 6000 and CardId == 0 and not StopBtnB and not StartBtnA and not OverTripB and FaultB == 'NoFault' and not BootNow, OwnerB == pre(PendCard) and SessionB) and implies(OwnerB == 0, not GuardB and not FaultKeepB and BackLeftB == 0)` | 증명됨 (2단계 귀납) |
| EVC-P144 | 직전 주기에 리셋을 기다리는 동안 예약 시작이 지나간 차(SchedMissB)이고 신청이 없었으면, 예약을 어떻게 켜고 끄든 이번 주기에 시작 버튼을 새로 누르거나 우선 충전 버튼으로 우선을 걸지(PrioTakeB) 않는 한 충전 전기가 통하지 않는다. SchedMissB가 참이면 예약 시각대 안(SchedTimeB)이고 차가 꽂혀 있다. 시작 시각이 된 주기(직전 주기에 SchedSeenB가 거짓이고 이번 주기는 예약 시간 안)에 차가 꽂혀 있고 리셋을 기다리는 중이고 시작 버튼도 우선 충전 버튼도 새로 누르지 않았고 직전 주기에 신청도 건너뛰기도 이번 예약 시각대에 주인이 멈춘 것(OwnerBarB)도 없었고 정전 전의 충전을 이어받는 때(ResumeB)도 아니면 SchedMissB가 참이 된다. 등록된 카드가 없는 커넥터에는 시작한 카드에 묶인 것(GuardB)도 고장으로 풀린 뒤에도 유효한 카드(FaultKeepB)도 카드로 멈췄다가 다시 시작할 수 있는 시간(BackLeftB)도 없고, 정비 충전(SvcOnB)이 아니면 신청도 없다 | `implies(pre(SchedMissB) and not pre(SessionB) and not (StartBtnB and not pre(StartHeldB)) and not PrioTakeB, not ChargeOnB) and implies(SchedMissB, SchedTimeB and CarB != 'NoCar') and implies(SchedWinB and not pre(SchedSeenB) and CarB != 'NoCar' and NeedResetB and not (StartBtnB and not pre(StartHeldB)) and not (PrioBtnB and not pre(PrioHeldB)) and not pre(SessionB) and not pre(SchedSkipB) and not pre(OwnerBarB) and not ResumeB, SchedMissB) and implies(OwnerB == 0 and not SvcOnB, not SessionB) and implies(OwnerB == 0, not GuardB and not FaultKeepB and BackLeftB == 0)` | 증명됨 (2단계 귀납) |
| EVC-P145 | 예약 시간 안에 커넥터 B의 차가 충전을 요구하고 있고 등록된 카드도 건너뛰기(SchedSkipB)도 리셋을 기다리는 동안 지나간 예약 시작(SchedMissB)도 없었을 때, 등록된 카드(1~50)를 새로 대고 그 카드가 커넥터 A에 등록되어 있던 카드가 아니고, 커넥터 A에 차가 없거나 다른 카드가 등록되어 있으며 B의 정지 버튼도 A의 시작 버튼도 누르지 않았고 고장 표시도 과전류로 끊는 것도 없고 정전 전의 카드 등록을 되살리는 주기(RestoreB)도 아니면, 시작 버튼 없이도 그 카드가 커넥터 B에 등록되고 충전 신청이 생긴다. 등록된 카드가 없는 커넥터에는 신청도 시작한 카드에 묶인 것(GuardB)도 고장으로 풀린 뒤에도 유효한 카드(FaultKeepB)도 없다. 그런 커넥터에는 카드로 멈췄다가 다시 시작할 수 있는 시간(BackLeftB)도 없다. 등록된 카드가 없어도 정비 충전(SvcOnB)의 신청은 있을 수 있다. 직전 주기에 충전 신청이 있던 때도 뺀다 | `implies(OwnerB == 0 and not SvcOnB, not SessionB and not GuardB and not FaultKeepB and BackLeftB == 0) and implies(SchedWinB and CarB == 'Request' and pre(OwnerB) == 0 and not pre(SessionB) and not pre(SchedSkipB) and not pre(SchedMissB) and CardId >= 1 and CardId <= 50 and CardId != pre(CardHeld) and CardId != pre(OwnerA) and (CarA == 'NoCar' or pre(OwnerA) != 0) and not StopBtnB and not StartBtnA and FaultB == 'NoFault' and not OverTripB and not RestoreB, OwnerB == CardId and SessionB) and implies(OwnerB == 0, not GuardB and not FaultKeepB and BackLeftB == 0)` | 증명됨 (2단계 귀납) |
| EVC-P146 | 예약 시각대(SchedTimeB) 안에서 주인이 카드로 멈춘 차(직전 주기에 OwnerBarB가 참)는 시작 버튼을 새로 누르지 않는 한 예약을 어떻게 켜고 끄든 충전 전기가 통하지 않는다. 예약 시각대 안에서 신청이 살아 있고 시작한 카드에 묶인 커넥터(GuardB)에 등록된 카드를 새로 대면 차가 꽂혀 있는 한 OwnerBarB가 참이 되고, OwnerBarB는 차가 꽂혀 있고 예약 시각대가 이어지고 새 신청이 없는 동안 남는다. OwnerBarB가 참이면 주인이 멈춘 것(OwnerStopB)도 참이고 신청이 없으며 등록된 카드가 있다. 등록된 카드가 없는 커넥터에는 신청도 GuardB도 FaultKeepB도 없다. 그런 커넥터에는 카드로 멈췄다가 다시 시작할 수 있는 시간(BackLeftB)도 없다. 등록된 카드가 없어도 정비 충전(SvcOnB)의 신청은 있을 수 있다. 주인이 멈춘 차라도 정비 충전(SvcOnB)은 할 수 있고, 그동안에도 OwnerBarB는 남는다 | `implies(OwnerBarB, OwnerStopB and (not SessionB or SvcOnB) and OwnerB != 0) and implies(OwnerB == 0 and not SvcOnB, not SessionB and not GuardB and not FaultKeepB and BackLeftB == 0) and implies(pre(OwnerBarB) and not (StartBtnB and not pre(StartHeldB)) and not SvcOnB, not ChargeOnB) and implies(SchedTimeB and pre(SessionB) and pre(GuardB) and CardId == pre(OwnerB) and CardId != 0 and CardId != pre(CardHeld) and CarB != 'NoCar', OwnerBarB) and implies(pre(OwnerBarB) and SchedTimeB and CarB != 'NoCar' and not SessionB, OwnerBarB) and implies(OwnerB == 0, not GuardB and not FaultKeepB and BackLeftB == 0)` | 증명됨 (2단계 귀납) |
| EVC-P147 | 직전 주기에 잠겨 있던 커넥터 B가 고장으로 풀리면(등록된 카드 1~50을 새로 대지 않았고 차가 꽂혀 있음) FaultKeepB가 참이 된다. 등록된 카드가 없는 커넥터에는 FaultKeepB도 신청도 시작한 카드에 묶인 것(GuardB)도 없다. 그런 커넥터에는 카드로 멈췄다가 다시 시작할 수 있는 시간(BackLeftB)도 없다. 직전 주기에 FaultKeepB가 참이었고 신청도 쉬는 중(PausedB)도 아니었으며 이번 주기에 차가 충전을 요구하고 예약 시간 밖(SchedOutB)도 과전류로 끊는 때도 아니고 정지 버튼이 눌려 있지 않으면, 카드를 대지 않고 시작 버튼만 새로 눌러도 충전 신청이 생긴다. 등록된 카드가 없어도 정비 충전(SvcOnB)의 신청은 있을 수 있다 | `implies(pre(LockB) and pre(GuardB) and InFaultB and not (CardId >= 1 and CardId <= 50 and CardId != pre(CardHeld)) and CarB != 'NoCar', FaultKeepB) and implies(OwnerB == 0 and not SvcOnB, not FaultKeepB and not SessionB and not GuardB and BackLeftB == 0) and implies(pre(FaultKeepB) and not pre(SessionB) and not pre(PausedB) and CarB == 'Request' and CardId == 0 and not SchedOutB and not OverTripB and not StopBtnB and StartBtnB and not pre(StartHeldB), SessionB) and implies(OwnerB == 0, not GuardB and not FaultKeepB and BackLeftB == 0)` | 증명됨 (2단계 귀납) |
| EVC-P148 | 예약 시간(정전된 시간만큼 이어서 충전하는 동안 포함) 밖에서 우선이 걸리지 않은 채 태양광 모드로 충전하는 커넥터에 내주는 전류는 태양광의 남는 전기(SolarSpare)를 넘지 않는다. 두 커넥터가 모두 그러면 합친 전류가 넘지 않는다. 넘을 수 있는 것은 직전 주기에도 충전 중이었고 그 충전에서 사 온 전기를 보탠 시간(GridUseB)이 직전 주기까지 합쳐 10분(6000주기)보다 짧을 때뿐이고, 그때도 한 대에 6A(값 60)까지이다 | `implies(ChargeOnB and SolarOnB and not PrioB and not (SchedOnB and (SchedTimeB or ExtLeftB > 0)), OfferB <= SolarSpare or (pre(ChargeOnB) and pre(GridUseB) < 6000 and OfferB <= 60)) and implies(ChargeOnB and ChargeOnA and SolarOnB and SolarOnA and not PrioB and not PrioA and not (SchedOnB and (SchedTimeB or ExtLeftB > 0)) and not (SchedOnA and (SchedTimeA or ExtLeftA > 0)), OfferB + OfferA <= SolarSpare or (pre(ChargeOnB) and pre(ChargeOnA) and pre(GridUseB) < 6000 and pre(GridUseA) < 6000 and OfferB <= 60 and OfferA <= 60))` | 증명됨 (1단계 귀납) |
| EVC-P149 | 예약 시간(정전된 시간만큼 이어서 충전하는 동안 포함) 밖의 우선이 걸리지 않은 태양광 모드 커넥터에 내주는 전류가(두 커넥터가 모두 그러면 합친 전류가) 태양광의 남는 전기보다 많은 주기마다 보탠 시간(GridUseB)이 1씩 는다. 보탠 시간은 충전 신청이 살아 있는 동안 줄지 않고 6000주기(10분)를 넘지 않는다 | `implies(ChargeOnB and SolarOnB and not PrioB and not (SchedOnB and (SchedTimeB or ExtLeftB > 0)) and (OfferB > SolarSpare or (ChargeOnA and SolarOnA and not PrioA and not (SchedOnA and (SchedTimeA or ExtLeftA > 0)) and OfferB + OfferA > SolarSpare)), GridUseB == pre(GridUseB) + 1) and implies(pre(SessionB) and SessionB, GridUseB >= pre(GridUseB)) and GridUseB <= 6000` | 증명됨 (1단계 귀납) |
| EVC-P150 | 태양광의 남는 전기가 모자라 충전이 끊기면(직전 주기에 충전 전기가 통했고 SunLackB이고 신청이 살아 있음) 기다림(SunHoldB)이 60초(600주기)가 되고, 태양광 모드가 이어지는 동안 그 기다림은 주기마다 1보다 많이 줄지 않으며 0이 되기 전에는 충전 전기가 통하지 않는다 | `implies(pre(ChargeOnB) and SunLackB and SessionB, SunHoldB == 600 and not ChargeOnB) and implies(SessionB and SolarActB, SunHoldB >= pre(SunHoldB) - 1) and implies(SunHoldB > 0, not ChargeOnB)` | 증명됨 (1단계 귀납) |
| EVC-P151 | 예약이 켜져 있고 예약 시각대 안이면 자기 태양광 모드와 관계없이 태양광을 기다리지 않고(SunHoldB가 0), 옆 커넥터에 차가 없으면 충전하는 몫(RoomB)이 집 여유 전부이거나 그쪽으로 오르는 중이다(직전 값보다 0.1A 크거나 6A) | `implies(SchedOnB and SchedTimeB, SunHoldB == 0 and implies(ChargeOnB and CarA == 'NoCar', RoomB == HomeRoom or (pre(ChargeOnB) and (RoomB == pre(RoomB) + 1 or RoomB == 60))))` | 증명됨 (1단계 귀납) |
| EVC-P152 | 이번 주기에도 직전 주기에도 한쪽에 우선이 걸린 것이 아니고 집 여유(HomeRoom)가 12A 이상이면 충전 전기가 통하는 커넥터의 몫(RoomB)은 6A 이상이거나 직전 주기보다 커지는 중이다. 한쪽에 우선이 걸린 때가 아니면, 뜨겁지도 않고 뜨거워서 낮춘 상한도 없는 채로 함께 충전하는 두 대는 태양광 모드가 어떻든 같은 전류를 받는다 | `implies(ChargeOnB and HomeRoom >= 120 and iff(PrioB, PrioA) and iff(pre(PrioB), pre(PrioA)), RoomB >= 60 or RoomB > pre(RoomB)) and implies(ChargeOnB and ChargeOnA and iff(PrioB, PrioA) and not HotB and not HotA and HotCapB == 320 and HotCapA == 320, OfferB == OfferA)` | 증명됨 (2단계 귀납) |
| EVC-P153 | 두 커넥터에 모두 충전 전기가 통하고 커넥터 B에만 우선이 걸려 있으면 B에 내주는 전류는 A의 두 배 이상이거나, B의 케이블이 버티는 값이거나, 뜨거워서 낮춘 상한(HotCapB가 320보다 작음)이거나, A에 내주는 전류가 6A(값 60) 이하이다 | `implies(ChargeOnB and ChargeOnA and PrioB and not PrioA, OfferB >= 2 * OfferA or OfferB == CableB or (HotCapB < 320 and OfferB == HotCapB) or OfferA <= 60)` | 증명됨 (1단계 귀납) |
| EVC-P154 | 두 커넥터에 모두 충전 전기가 통하고 커넥터 B에만 우선이 걸려 있으면, 두 전류의 합이 집 여유(HomeRoom)와 같거나, 두 대가 저마다 케이블이나 뜨거워서 낮춘 상한(HotCapB나 HotCapA)이나 태양광 몫(SunLimA)까지 받고 있거나, 직전 주기에도 충전하던 B나 A의 몫(RoomB나 RoomA)이 0.1A씩 오르는 중이거나, 이번 주기에 막 붙어 아직 상한을 정한 뜨거운 커넥터가 있다 | `implies(ChargeOnB and ChargeOnA and PrioB and not PrioA, OfferB + OfferA == HomeRoom or ((OfferB == CableB or OfferB == HotCapB) and (OfferA == CableA or OfferA == HotCapA or OfferA == SunLimA)) or (pre(ChargeOnB) and RoomB == pre(RoomB) + 1) or (pre(ChargeOnA) and RoomA == pre(RoomA) + 1) or (HotB and not pre(ChargeOnB)) or (HotA and not pre(ChargeOnA)))` | 증명됨 (2단계 귀납) |
| EVC-P155 | 커넥터 B에 우선이 걸려 있고 차가 충전을 요구하고 집 전류 센서가 정상이며 집 여유(HomeRoom)가 6A 이상이면, 예약과 태양광이 어떻게 설정되어 있든 충전 전기가 통하거나, 고장 난 상태이거나, 시험 때문에 미루는 중(TestHoldB)이거나, 집 전기가 모자란 뒤의 기다림(HoldCountB나 RestBlockB)이 남았거나, 정전 뒤 이어서 하기 전의 5분이나 1분을 기다리는 중(ResumeHoldB)이거나, 다 찼던 차라서 옆 차에 양보하는 중(YieldingB)이거나, 두 번째로 붙기를 최대 30초 기다리는 중(JoinWait가 0보다 큼)이다 | `implies(PrioB and CarB == 'Request' and HomeLoad >= 0 and HomeLoad <= 1000 and HomeRoom >= 60, ChargeOnB or InFaultB or TestHoldB or HoldCountB > 0 or RestBlockB or ResumeHoldB or YieldingB or JoinWait > 0)` | 증명됨 (1단계 귀납) |
| EVC-P156 | 커넥터 B에 우선이 걸려 있으면 충전 신청이 살아 있고 카드가 등록되어 있으며 차가 꽂혀 있고 다 차지 않았다. 다 차거나 차를 뽑은 주기에는 우선이 없다. 걸린 우선은 충전 신청이 살아 있고 A의 우선 충전 버튼을 새로 누르지도 이번 주기부터 리셋을 기다리게 되지도 않는 동안 풀리지 않는다. 우선이 두 커넥터에 함께 걸리는 일은 없다. 등록된 카드가 없는 커넥터에는 신청도 시작한 카드에 묶인 것(GuardB)도 고장으로 풀린 뒤에도 유효한 카드(FaultKeepB)도 없다. 그런 커넥터에는 카드로 멈췄다가 다시 시작할 수 있는 시간(BackLeftB)도 없다. 등록된 카드가 없어도 정비 충전(SvcOnB)의 신청은 있을 수 있다 | `implies(PrioB, SessionB and (OwnerB != 0 or SvcOnB) and CarB in {'NotReady','Request'}) and implies(pre(PrioB) and SessionB and not (PrioBtnA and not pre(PrioHeldA)) and (not NeedResetB or pre(NeedResetB)), PrioB) and not (PrioB and PrioA) and implies(OwnerB == 0 and not SvcOnB, not SessionB and not GuardB and not FaultKeepB and BackLeftB == 0) and implies(OwnerB == 0, not GuardB and not FaultKeepB and BackLeftB == 0)` | 증명됨 (2단계 귀납) |
| EVC-P157 | 우선이 새로 걸리는 것은 우선 충전 버튼을 새로 눌렀을 때와 전원이 켜진 첫 주기에 정전 직전 걸려 있던 우선을 되살릴 때와, 정전 뒤 이어서 하기를 기다리다 카드로 멈춘 우선 차(BackPrioB)를 시작 버튼으로 다시 시작할 때뿐이다. 카드를 대고 있지 않고 시작 버튼과 정지 버튼도 옆 커넥터의 우선 충전 버튼도 누르지 않고 차가 충전을 요구할 때, 충전 신청이 살아 있던(과전류로 끊는 때와 차를 60초 넘게 기다려 취소하는 때와 이번 주기부터 리셋을 기다리게 된 때는 빼고) 차나 예약의 시작 시각을 기다리던(SchedArmedB) 차의 우선 충전 버튼을 새로 누르면 우선이 걸린다. 다만 주인이 카드로 멈춘 차(OwnerStopB)는 뺀다. 정비 열쇠를 되돌려 정비 충전이 끝난 때(SvcStopB)도 뺀다 | `implies(PrioB and not pre(PrioB), (PrioBtnB and not pre(PrioHeldB)) or (BootNow and SavedOk and SavedPrioB) or (pre(BackPrioB) and StartBtnB and not pre(StartHeldB))) and implies(PrioBtnB and not pre(PrioHeldB) and CardId == 0 and not StartBtnB and not StopBtnB and not PrioBtnA and CarB == 'Request' and not OverTripB and WaitCountB <= 600 and (not NeedResetB or pre(NeedResetB)) and ((pre(SessionB) and not SvcStopB) or (pre(SchedArmedB) and not pre(OwnerStopB))), PrioB)` | 증명됨 (1단계 귀납) |
| EVC-P159 | 커넥터 B에 우선이 걸려 충전 전기가 통하고, A의 신청이 살아 있고 차가 충전을 요구하고, 집 여유(HomeRoom)에서 B의 온도 상한(HotLimB)과 케이블(CableB) 가운데 작은 값을 뺀 나머지가 6A(값 60) 이상이면 A는 옆 차에 밀리지 않는다(BehindA가 거짓). 두 커넥터에 모두 충전 전기가 통하면 두 전류의 합은 집 여유를 넘지 않는다 | `implies(ChargeOnB and PrioB and SessionA and CarA == 'Request' and HomeRoom - min(CableB, HotLimB) >= 60, not BehindA) and implies(ChargeOnB and ChargeOnA and BadCount <= 600, OfferB + OfferA <= HomeRoom)` | 증명됨 (1단계 귀납) |
| EVC-P158 | 커넥터 B에 우선이 걸려 충전 전기가 통하는데 집 여유(HomeRoom)가 18A(값 180)보다 작고, 집 여유에서 B가 받을 수 있는 상한(CableB와 HotCapB 가운데 작은 값)을 뺀 나머지가 6A(값 60)보다 작으면 A에는 충전 전기가 통하지 않는다. B에 우선이 걸린 채 두 커넥터에 모두 충전 전기가 통하면, A의 몫(RoomA)은 6A(값 60) 이상이거나 직전 주기보다 작지 않다 | `implies(ChargeOnB and PrioB and HomeRoom < 180 and HomeRoom - min(CableB, HotCapB) < 60, not ChargeOnA) and implies(ChargeOnB and ChargeOnA and PrioB, RoomA >= 60 or RoomA >= pre(RoomA))` | 증명됨 (2단계 귀납) |
| EVC-P160 | 전기가 들어온 지 10분이 지났는데(BootAge가 6001) 정전 전의 충전을 이어서 하려던 커넥터 B(직전 주기에 ResumeDueB가 참)의 신청이 살아 있고 차가 충전을 요구하고 고장 표시가 꺼져 있으면, 충전 전기가 통하거나, 충전 중인 옆 커넥터 A의 전류를 낮추며 두 번째로 붙기를 기다리는 중이거나(JoinWait가 0보다 큼), 이어서 하던 옆 차에 충전 전기가 통한 지 1분이 지나지 않았거나(ResumeGap의 직전 값이 1보다 큼), 시험 때문에 미루는 중(TestHoldB)이거나, 집 전기가 모자라거나(HomeShort) 모자란 뒤나 옆 차에 밀린 뒤의 기다림(HoldCountB나 RestBlockB)이 남았거나, 태양광의 남는 전기를 기다리는 중이다(SunHoldB가 0보다 큼). 이어서 할 것이 남은 커넥터에는 다 찼던 차로서 옆 차에 양보할 시간(YieldCountB)이 없고, 그런 커넥터와 카드로 멈췄다가 다시 시작할 수 있는 커넥터(ResumeBackB)의 차는 다 찬 적이 없다(WasFullB가 거짓) | `implies(ResumeDueB or ResumeBackB, not WasFullB) and implies(ResumeDueB, YieldCountB == 0) and implies(BootAge >= 6001 and pre(ResumeDueB) and SessionB and CarB == 'Request' and FaultB == 'NoFault', ChargeOnB or (ChargeOnA and JoinWait > 0) or pre(ResumeGap) > 1 or HomeShort or TestHoldB or HoldCountB > 0 or RestBlockB or SunHoldB > 0)` | 증명됨 (2단계 귀납) |
| EVC-P161 | 전원이 켜진 첫 주기에, 정전 직전의 기록이 있고 커넥터 B의 표시등이 충전 중이었고 카드가 등록되어 있었으며 지금 차가 꽂혀 있고 다 차지 않았으면, 카드를 대지 않아도 그 카드가 등록된다. 이때 예약이 꺼져 있거나 전기가 끊긴 때가 예약 시각대 안이었거나(CutInB) 리셋을 기다리던 커넥터가 아니면서 지금이 예약 시각대 안이면(SchedTimeB) 정전이 얼마나 길었든 충전 신청도 살아 있다. 그 뒤 충전 전기가 통하기 전까지(직전 주기에 ResumeDueB가 참), 차가 꽂혀 있고 다 차지 않았고 등록된 카드가 리더에 닿지 않고 예약 시간 밖(SchedOutB)도 예약을 끈 때도 아니고 전기가 들어온 지 5분이 되지 않았으면, 시작한 카드에 묶인 차(GuardB)는 시작 버튼이나 정지 버튼을 눌러도, 예약으로 저절로 시작하려는 차(AutoReqB)는 정지 버튼을 누르지 않는 한 신청이 계속 살아 있다. 이어서 할 것이 남은 동안(ResumeDueB)에는 언제나 신청이 살아 있고 전기는 통하지 않으며, 시작한 카드에 묶여 있으면(GuardB) 쉬는 중이다(PausedB). 직전 주기에 정비 충전(SvcOnB)이던 때는 뺀다 | `implies(ResumeDueB, SessionB and not ChargeOnB and implies(GuardB, PausedB)) and implies(BootNow and SavedOk and SavedLampB == 'Charging' and SavedUserB != 0 and CarB in {'NotReady','Request'}, OwnerB == SavedUserB and implies(not SchedOnB or CutInB or (SchedTimeB and not SavedNeedResetB), SessionB)) and implies(pre(ResumeDueB) and CarB in {'NotReady','Request'} and CardId != pre(OwnerB) and not SchedOutB and not (pre(SchedOnB) and not SchedOnB) and BootAge <= 3000 and not pre(SvcOnB) and (pre(GuardB) or (pre(AutoReqB) and not StopBtnB)), SessionB)` | 증명됨 (2단계 귀납) |
| EVC-P162 | 정전 전의 충전을 이어서 하는 커넥터 B(직전 주기에 ResumeDueB가 참)에는 전기가 들어온 지 5분이 되기 전(BootAge가 3000 이하)에 충전 전기가 통하지 않는다. 함께 이어서 하는 옆 커넥터 A에 충전 전기가 통한 주기에 B가 아직 이어서 하지 못했으면 1분에서 1초를 뺀 590주기의 기다림(ResumeGap)이 새로 시작되고, 이 기다림의 직전 값이 1보다 크면 B에 충전 전기가 통하지 않는다. 두 커넥터에 같은 주기에 함께 충전 전기가 통하기 시작하는 일은 없다 | `implies(pre(ResumeDueB) and (BootAge <= 3000 or pre(ResumeGap) > 1), not ChargeOnB) and implies(pre(ResumeDueA) and ChargeOnA and pre(ResumeDueB), not ChargeOnB and ResumeGap == 590) and not (ChargeOnB and not pre(ChargeOnB) and ChargeOnA and not pre(ChargeOnA))` | 증명됨 (2단계 귀납) |
| EVC-P163 | 전원이 켜진 첫 주기에 정전 직전의 기록이 있고 커넥터 B가 리셋을 기다리고 있었으면, 차가 있든 없든 리셋을 기다리고 고장 표시가 켜져 있으며 전기가 통하지 않고 우선도 걸려 있지 않다 | `implies(BootNow and SavedOk and SavedNeedResetB, NeedResetB and FaultB != 'NoFault' and not RelayB and not PrioB)` | 증명됨 (2단계 귀납) |
| EVC-P164 | 예약 시각대에 충전하다 전기가 끊긴(CutInB) 커넥터 B가 정전 전의 충전을 이어받는 첫 주기에, 이어서 충전할 수 있는 분(ExtLeftB)을 지금 시각에 더하면 예약 끝 시각에 정전된 분을 더한 시각이 된다. 그 뒤 신청과 예약이 이어지는 동안 이 분은 시각(Clock)이 지난 만큼만 줄고, 0보다 크면 예약 시간 밖(SchedOutB)으로 보지 않는다. 신청이 없고 카드로 멈췄다가 다시 시작할 수 있는 때(ResumeBackB)도 아니던 커넥터에는 이 분이 남아 있지 않다 | `implies(ResumeB and CutInB, ExtLeftB >= 1 and (Clock + ExtLeftB) % 1440 == (SchedEndB + OutageMin) % 1440) and implies(not BootNow and pre(SessionB) and SchedOnB, ExtLeftB == max(pre(ExtLeftB) - (Clock - pre(Clock) + 1440) % 1440, 0)) and implies(ExtLeftB > 0, not SchedOutB) and implies(not BootNow and not pre(SessionB) and not pre(ResumeBackB), ExtLeftB == 0)` | 증명됨 (1단계 귀납) |
| EVC-P165 | 전원이 켜진 첫 주기에 정전 직전의 기록이 있고 커넥터 B의 표시등이 충전 중이었고 카드가 등록되어 있었으며 지금 차가 꽂혀 있고 고장 표시가 없으면 그 주기부터 잠겨 있다 | `implies(BootNow and SavedOk and SavedLampB == 'Charging' and SavedUserB != 0 and CarB != 'NoCar' and FaultB == 'NoFault', LockB)` | 증명됨 (2단계 귀납) |
| EVC-P166 | 정전 뒤 이어서 하기를 기다리며 시작한 카드에 묶인 커넥터 B(직전 주기에 ResumeDueB와 GuardB가 참)에 그 카드를 새로 대고, 차가 꽂혀 있고 다 차지 않았고면, 멈춘 주기부터 10분(6000주기) 동안 다시 시작할 수 있고(BackLeftB가 6000), 직전 주기에 아직 그럴 수 있었고(ResumeBackB) 차가 꽂혀 있고 다 차지 않았고 B의 예약 시간 밖이 아니고 예약을 끈 때도 아니고 카드를 대고 있지 않고 B의 정지 버튼이 눌려 있지 않으면, 시작 버튼을 새로 누른 주기에 충전 신청이 살아나고, 전기가 들어온 지 5분이 되기 전이면 전기는 아직 통하지 않으며, 바로 통하지 않으면 이어서 할 것으로 남는다(ResumeDueB) | `implies(pre(ResumeDueB) and pre(GuardB) and CardId != 0 and CardId == pre(OwnerB) and pre(CardHeld) != CardId and CarB in {'NotReady','Request'}, BackLeftB == 6000) and implies(pre(ResumeBackB) and CarB in {'NotReady','Request'} and not SchedOutB and not (pre(SchedOnB) and not SchedOnB) and CardId == 0 and not StopBtnB and StartBtnB and not pre(StartHeldB), SessionB and (ChargeOnB or ResumeDueB) and (BootAge > 3000 or not ChargeOnB))` | 증명됨 (2단계 귀납) |
| EVC-P167 | 예약의 시작 시각을 기다리다 정전된 커넥터 B(전원이 켜진 첫 주기에 기록이 있고 표시등이 기다리는 중이었고 카드가 등록되어 있었고 예약이 켜져 있으며, 전기가 끊긴 때가 예약 시각대 밖이고(CutInB가 아님) 우선이 없었음)는 시작한 카드에 묶이지 않는다. 묶이지 않은 채 이어서 하기를 기다리는 커넥터에서 우선이 없을 때 정지 버튼을 누르면(정비 모드에서 누른 때(StopEatB)는 빼고) 카드 없이도 신청이 끝나고, 차가 꽂혀 있고 예약 시간 안이고 예약으로 저절로 시작하려던 것이면(AutoReqB의 직전 값이 참) 이번 예약을 건너뛴다(SchedSkipB). 등록된 카드가 없는 커넥터에는 신청도 시작한 카드에 묶인 것(GuardB)도 FaultKeepB도 없다. 그런 커넥터에는 카드로 멈췄다가 다시 시작할 수 있는 시간(BackLeftB)도 없다. 등록된 카드가 없어도 정비 충전(SvcOnB)의 신청은 있을 수 있다. 직전 주기에 정비 충전(SvcOnB)이던 때는 건너뛴다는 말에서 뺀다 | `implies(OwnerB == 0 and not SvcOnB, not SessionB and not GuardB and not FaultKeepB and BackLeftB == 0) and implies(BootNow and SavedOk and SavedLampB == 'Waiting' and SavedUserB != 0 and SchedOnB and not CutInB and not SavedPrioB, not GuardB) and implies(pre(ResumeDueB) and not pre(GuardB) and not pre(PrioB) and not pre(SvcOnB) and StopBtnB and not StopEatB, not SessionB and (CarB == 'NoCar' or not SchedWinB or not pre(AutoReqB) or SchedSkipB)) and implies(OwnerB == 0, not GuardB and not FaultKeepB and BackLeftB == 0)` | 증명됨 (2단계 귀납) |
| EVC-P169 | 정비 열쇠를 돌린 채 충전 중이 아닌 커넥터 B의 시험 버튼을 새로 눌렀고, 정지 버튼이 눌려 있지 않고 고장 표시가 없고 집 전류 센서가 정상이며 충전기 몫(집 한도 LimitUse에서 다른 제품의 전류를 뺀 값)이 6A(옆 커넥터 A도 시험 중이면 12A) 이상이면, 카드와 예약과 차와 옆의 충전이 어떻든 그 주기에 바로 시험 전류가 나오고 2분(1200주기)이 남는다 | `implies(ServiceKey and TestBtnB and not pre(TestHeldB) and not pre(ChargeOnB) and pre(TestLeftB) == 0 and not StopBtnB and FaultB == 'NoFault' and HomeLoad >= 0 and HomeLoad <= 1000 and LimitUse - HomeLoad >= (120 if pre(TestLeftA) > 0 or TestLeftA > 0 else 60), TestLeftB == 1200 and TestOnB)` | 증명됨 (1단계 귀납) |
| EVC-P170 | 시험이 시작된 뒤 정비 열쇠를 되돌리지도 정지 버튼을 누르지도 않았고 고장 표시가 없고 집 전류 센서가 정상이며 충전기 몫(집 한도 LimitUse에서 다른 제품의 전류를 뺀 값)이 6A(옆 커넥터 A도 시험 중이면 12A) 이상이면, 재는 장비가 얼마를 쓰든 남은 주기가 다할 때까지 시험 전류가 계속 나온다 | `implies(pre(TestLeftB) > 1 and ServiceKey and not StopBtnB and FaultB == 'NoFault' and HomeLoad >= 0 and HomeLoad <= 1000 and LimitUse - HomeLoad >= (120 if pre(TestLeftA) > 0 or TestLeftA > 0 else 60), TestOnB)` | 증명됨 (1단계 귀납) |
| EVC-P171 | 시험 전류를 내보내는 동안 커넥터 B의 릴레이가 붙어 있고 내주는 전류는 정확히 6A이며, 나오는 주기마다 남은 주기가 1씩 줄어 2분(1200주기)을 넘기지 않는다 | `implies(TestOnB, RelayB and OfferB == 60) and implies(pre(TestOnB) and TestOnB, TestLeftB == pre(TestLeftB) - 1) and TestLeftB <= 1200` | 증명됨 (2단계 귀납) |
| EVC-P172 | 커넥터 A에서 충전 중이던 손님 차가 계속 충전을 요구하고 신청이 살아 있고 고장도 태양광 부족(SunLackA)도 없고 충전기 몫(ChargerRoom)이 12A 이상이면, 커넥터 B의 시험이 진행되는 동안에도 충전 전기가 계속 통하고 6A 이상을 받는다. 충전기 몫이 12A보다 작아 시험 때문에 끊기면, 신청이 살아 있는 채 쉬는 중(PausedA)이 되고 1시간에 세 번을 세는 쉼(LackRestA)으로 치지 않는다 | `implies(pre(ChargeOnA) and TestLeftB > 0 and SessionA and CarA == 'Request' and FaultA == 'NoFault' and not SunLackA and ChargerRoom >= 120, ChargeOnA and OfferA >= 60) and implies(pre(ChargeOnA) and TestLeftB > 0 and SessionA and CarA == 'Request' and ChargerRoom < 120, not ChargeOnA and PausedA and not LackRestA)` | 증명됨 (2단계 귀납) |
| EVC-P173 | 정비 열쇠가 돌려져 있지 않으면 커넥터 B에 시험 전류가 나오지 않고, 릴레이가 붙는 것은 등록된 카드로 건 충전 신청이 살아 있을 때뿐이다. 등록된 카드가 없는 커넥터에는 신청도 시작한 카드에 묶인 것(GuardB)도 고장으로 풀린 뒤에도 유효한 카드(FaultKeepB)도 카드로 멈췄다가 다시 시작할 수 있는 시간(BackLeftB)도 없다. 등록된 카드가 없어도 정비 충전(SvcOnB)의 신청은 있을 수 있다 | `implies(not ServiceKey, not TestOnB and TestLeftB == 0 and implies(RelayB, SessionB and OwnerB >= 1)) and implies(OwnerB == 0 and not SvcOnB, not SessionB and not GuardB and not FaultKeepB and BackLeftB == 0) and implies(OwnerB == 0, not GuardB and not FaultKeepB and BackLeftB == 0)` | 증명됨 (2단계 귀납) |
| EVC-P174 | 정비 열쇠가 돌려져 있지 않으면 리셋을 기다리던 커넥터 B는 리셋 버튼을 어떻게 눌러도 계속 리셋을 기다리고 릴레이가 떨어져 있다 | `implies(pre(NeedResetB) and not ServiceKey, NeedResetB and not RelayB)` | 증명됨 (1단계 귀납) |
| EVC-P175 | 커넥터 A에서 시험하는 동안 커넥터 B에서 우선이 걸려 충전하는 차는, 시험 전류의 두 배가 되는지와 관계없이 충전기 몫에서 시험 전류 6A를 뺀 나머지를 모두 받거나, 케이블이나 뜨거워서 낮춘 상한까지 받거나, 1초에 1.0A씩 오르는 중이다. 시험 전류는 6A 그대로이다 | `implies(ChargeOnB and PrioB and TestLeftA > 0 and TestLeftB == 0, OfferB == ChargerRoom - 60 or OfferB == CableB or OfferB == HotCapB or (pre(ChargeOnB) and RoomB == pre(RoomB) + 1) or (OfferB == 60 and pre(RoomB) < 60)) and implies(TestOnA, OfferA == 60)` | 증명됨 (1단계 귀납) |
| EVC-P176 | 커넥터 B의 정지 버튼이 눌려 있으면 시험 전류가 나오지 않고, 시험하던 중에 누른 주기에는 릴레이가 떨어진다. 이때 차가 계속 충전을 요구하던 손님의 신청은, 예약을 건너뛰게 되는 때(SkipPressB)가 아니면 정지 버튼 때문에 끝나지 않는다. 카드가 등록된 채 예약 시각을 기다리는 차이면(우선도 정비 충전도 아니던 때) 정지 버튼을 새로 누른 주기에 다가오는 예약을 건너뛰기로 한다 | `implies(StopBtnB, not TestOnB) and implies(StopBtnB and pre(TestLeftB) > 0, not RelayB and implies(pre(SessionB) and not pre(SvcOnB) and not SkipPressB and pre(CarB) == 'Request' and CarB == 'Request' and not UnlockTapB and not RestCancelB and not OverTripB and not (SchedOnB and not SchedWinB) and not (pre(SchedOnB) and not SchedOnB) and not SunExpireB, SessionB)) and implies(ServiceKey and StopBtnB and not pre(StopHeldB) and SchedWaitB and CarB != 'NoCar' and pre(OwnerB) != 0 and not pre(GuardB) and not pre(PrioB) and not pre(SvcOnB), SchedSkipB)` | 증명됨 (2단계 귀납) |
| EVC-P177 | 정비 열쇠를 돌린 채 신청이 없던 커넥터 B의 시작 버튼을 새로 눌렀고 차가 충전을 요구하고 정지 버튼도 카드도 없으면, 등록된 카드가 있든 없든 예약 시간 안이든 밖이든 충전 신청이 생긴다. 그렇게 시작한 정비 충전(SvcOnB)은 열쇠를 돌려 둔 채 차가 계속 충전을 요구하고 정지 버튼과 시작 버튼과 카드가 없고 과전류도 태양광을 하루 기다린 때도 아니면, 예약 시간이나 예약 설정이 바뀌어도 이어진다 | `implies(ServiceKey and StartBtnB and not pre(StartHeldB) and not pre(SessionB) and CarB == 'Request' and not StopBtnB and CardId == 0, SessionB) and implies(pre(SvcOnB) and ServiceKey and pre(CarB) == 'Request' and CarB == 'Request' and not StopBtnB and not StartBtnB and CardId == 0 and not OverTripB and not SunExpireB, SessionB and SvcOnB)` | 증명됨 (2단계 귀납) |
| EVC-P178 | 정비 충전(SvcOnB)이던 커넥터 B는 정비 열쇠가 돌려져 있지 않거나 정지 버튼이 눌려 있으면 그 주기에 신청이 끝나고 릴레이가 떨어지며, 손님이 시작한 카드에 묶여 있지 않았으면 잠금도 풀린다. 예약 시간 안에 정지 버튼으로 끝냈으면 저절로 시작할 기회를 쓴 것(SchedSeenB)이 된다 | `implies(pre(SvcOnB) and (not ServiceKey or StopBtnB), not SessionB and not RelayB and implies(not pre(GuardB), not LockB)) and implies(pre(SvcOnB) and StopBtnB and SchedWinB and CarB != 'NoCar', SchedSeenB)` | 증명됨 (2단계 귀납) |

## 상황 예

사람이 보지 않고 자동 보관한 상황 308개는 `situations/EVC-CONB.yaml`에 있습니다. 결과가 바뀌면 빌드가 알려 줍니다.

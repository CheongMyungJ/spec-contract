<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# EVC-CON 커넥터 A 충전 제어와 집 전기 나누기

커넥터 A에서 시작 버튼으로 충전을 시작하고, 정지나 완료나 과전류나 차의 멈춤이면 끊으며, 케이블과 차와 집 전체 한도가 허용하는 전류만 내준다. 집 전기가 모자라면 충전 신청을 살려 둔 채 쉬었다가 여유가 생기면 저절로 이어서 충전한다. 예약을 켜면 예약 시간 안에 시작 버튼 없이 저절로 시작하고 그 시간 밖에는 어떤 경우에도 충전하지 않는다. 시작 시각을 기다리는 동안 정지 버튼을 누르면 다가오는 예약 시간 한 번만 건너뛴다. 커넥터 B(EVC-CONB)는 이 문서의 A와 B를 서로 바꾼 것과 같고 요구사항 번호는 100을 더한 것이다(EVC-010은 EVC-110). LastLoad와 BadCount와 LimitUse와 Both와 JoinWait(EVC-028, EVC-029, EVC-040, EVC-038과 EVC-039, EVC-041)는 두 커넥터가 함께 쓰는 하나의 값이다. A와 B가 다른 점은 하나뿐이다. 둘 다 전기가 통하지 않던 때 함께 붙을 차례가 되면 언제나 A가 먼저이다. 두 번째 릴레이를 붙일 때는 먼저 붙은 쪽의 전류를 나눈 몫으로 낮추고 1초 뒤에 붙인다. 두 대를 같은 주기에 새로 시작하면 A를 바로, B를 30초 뒤에 붙인다. 다 찼던 차를 옆이 충전 중일 때 다시 시작하면 10분 뒤에 끼어든다. 둘 다 붙어 있는 동안은 언제나 같은 전류를 내주고, 집 여유가 6A 이상 12A 미만이면 6A보다 작아도 반씩 준다. 한 주기 안의 계산 순서는 다음과 같다. 각 단계를 A와 B 모두에 대해 마친 뒤 다음 단계로 간다. OverCount, LastLoad와 BadCount와 LimitUse(공용), AutoReq, WaitCount, Session, SchedSkip, SchedSeen, YieldCount, HoldCount, RestAge2, RestAge1, LongRest, Both와 JoinWait(공용), Relay, WasFull, Room, Offer, DropAge, Lamp, Paused, Stopped, StartHeld, StopHeld. EVC-008과 EVC-009는 담당자 답변(REQ-2-A1)으로 없앤 번호이다. EVC-024와 EVC-025는 담당자 답변(REQ-6-A2)으로 없앤 번호이다.

상태: active · 요구사항 49개 · 계약이 있는 요구사항 49개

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

**While** `CarA`가 NotReady이거나 Request이고 `OverTripA`가 아니고 `RestCancelA`가 아니고 `SchedOutA`가 아닌 동안, **When** `StartPressA`가 일어나면, 제어기는 같은 `주기`에 `SessionA`를 참으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 차를 꽂고 시작 버튼을 누르면 충전이 시작되어야 하고, 차가 준비되기 전이나 집 전기가 모자랄 때 누른 것도 기억해야 한다
- **검증:** 시험: 집 여유가 6A 이상이고 car_a가 2일 때 시작하면 같은 주기에 relay_a가 1이다. car_a가 1이거나 집 여유가 6A보다 작을 때 시작하면 같은 주기에 relay_a가 0이고 lamp_a가 4이다
- **출처:** REQ-1, REQ-1-A1, REQ-3-A1, REQ-4-A1, REQ-4-A3, REQ-3-A3, REQ-10, REQ-6-A4, REQ-19, REQ-19-A1, REQ-16-A6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `StartPressA and CarA in {'NotReady','Request'} and not OverTripA and not RestCancelA and not SchedOutA` | `SessionA` | 조건부 증명 |

### EVC-003 정지 버튼으로 충전 끊기

**If** `StopBtnA`가 참이면, 제어기는 같은 `주기`에 `SessionA`를 거짓으로 하고 `RelayA`를 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 이상 상황
- **근거:** 누가 누르든, 어떤 상태이든 바로 끊겨야 한다. 신청도 지워야 버튼을 뗀 뒤 저절로 다시 붙지 않는다
- **검증:** 시험: 모든 차 상태와 시작 버튼 상태에서 stop_btn_a가 1인 그 ctrl_step 호출의 relay_a가 0이다. 정지 버튼을 뗀 뒤에는 시작 버튼이 눌려 있지 않으면 계속 0이다
- **출처:** REQ-3, REQ-3-A1, REQ-3-A4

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
- **검증:** 시험: 예약이 꺼져 있을 때 충전 중이나 기다리는 중에 car_a가 0이 된 주기에 relay_a가 0이고, 다시 2가 되어도 새로 시작하기 전에는 0이다
- **출처:** REQ-1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CarA == 'NoCar'` | `not SessionA` | 조건부 증명 |

### EVC-006 과전류가 이어진 주기 세기

제어기는 `OverA`이면 `OverCountA`를 직전 값보다 1 크게(최대 51) 하고, 아니면 0으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상시
- **근거:** 내준 전류보다 많이 쓰는 차가 있으면 알려 주는 값만으로는 케이블과 집 전체 한도를 지킬 수 없다
- **검증:** 시험: 16A를 내주는 중에 측정값이 17.0A이면 0에 머물고, 17.1A이면 주기마다 1씩 늘며, 한 주기라도 17.0A 이하가 되면 0이 된다
- **출처:** REQ-4, REQ-4-A1, REQ-4-A2, REQ-4-A5, REQ-6, REQ-6-A2, REQ-6-A4, REQ-6-A7, REQ-6-A11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `OverCountA == (min(pre(OverCountA) + 1, 51) if OverA else 0)` | 조건부 증명 |

### EVC-007 과전류이면 충전 끊기

**If** `OverCountA`가 50보다 크거나 `HomeOverA`이면, 제어기는 같은 `주기`에 `SessionA`를 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 이상 상황
- **근거:** 과전류가 이어지면 케이블이 과열되거나 집 전체 한도를 넘은 채로 남을 수 있다. 두 대가 함께 충전하는데 줄이는 중도 아닌 차가 집 한도를 넘기면 차단기가 떨어지기 전에 바로 끊는다. 신청을 지우므로 새로 시작해야 다시 충전한다
- **검증:** 시험: 집 여유가 충분할 때 16A를 내주는 중에 측정값 17.1A가 50주기 이어지면 relay_a가 계속 1이고, 51번째 주기에 0이다. 그다음 주기에 새로 시작하면 바로 1이다. 한도 40.0A에서 32.0A로 충전 중 home_load_da가 200이 되었는데 meas_a_da가 320에 머물면 줄인 주기 다음부터 세어 51번째 주기에 0이고, meas_a_da가 205나 210에 머물면 계속 1이다. 한도 40.0A, home_load_da 320에서 둘이 40씩 5초 넘게 그대로 충전하던 중 meas_a_da가 60, meas_b_da가 40이 되면(집 전체 42.0A) 그 주기에 relay_a가 0이고 lamp_a가 1이며 relay_b는 계속 1이다. 같은 때 meas_b_da가 20이면(집 전체 40.0A) 51번째 주기에 0이다. 둘로 나누느라 40으로 낮춘 지 1초 된 때라면 그 주기에는 relay_a가 1이다. 한도 40.0A, home_load_da 200에서 A가 혼자 200으로 충전 중 meas_a_da가 211이 이어지면(집 전체 41.1A) 50주기까지 relay_a가 1이고 51번째 주기에 0이다
- **출처:** REQ-4, REQ-4-A1, REQ-4-A2, REQ-4-A5, REQ-6, REQ-6-A2, REQ-6-A4, REQ-6-A7, REQ-6-A13, REQ-6-A14, REQ-6-A15

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `OverCountA > 50 or HomeOverA` | `not SessionA` | 조건부 증명 |

### EVC-010 전원 릴레이 붙이기

**While** `ReadyA`이고 `MayRunA`인 동안, 제어기는 `RelayA`를 참으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 신청이 있고 차가 충전을 요구하고 집에 6A 이상 여유가 있고 자기 기다림이 끝났으면 전기가 통해야 한다. 이미 충전 중인 쪽은 옆에 차가 와도 끊지 않는다
- **검증:** 시험: 집 여유가 충분하고 혼자일 때, car_a가 2일 때 시작한 주기에 relay_a가 1이다. 기다리는 중에 60초 안에 car_a가 2가 되면 같은 주기에 1이다. 한도 40.0A에서 충전 중에 home_load_da가 340이 되어도(여유 정확히 6.0A) relay_a가 계속 1이고 offer_a_da가 60이다. B가 충전 중일 때 다 찬 적이 없는 차로 A를 시작하면 시작한 주기에 offer_b_da가 낮아지고 그 주기부터 세어 10주기 뒤에 relay_a가 1이며, 그 전에는 relay_a가 0이고 lamp_a가 4이다. B가 5분 쉬는 중일 때 A를 시작하면 그 주기에 relay_a가 1이다. B가 충전 중이고 A의 차가 3이다가 2가 된 뒤 A를 시작하면 5990주기 동안 offer_b_da가 그대로이고 relay_a가 0이며, 5990주기 뒤에 offer_b_da가 낮아지고 6000주기(10분) 뒤에 relay_a가 1이다. 그 사이 B가 끝나면 그 주기에 relay_a가 1이다
- **출처:** REQ-1, REQ-1-A1, REQ-3-A1, REQ-4-A3, REQ-3-A3, REQ-6-A3, REQ-8, REQ-9, REQ-9-A1, REQ-9-A2, REQ-10, REQ-14, REQ-12-A1, REQ-12-A2, REQ-14-A1, REQ-14-A2, REQ-14-A4, REQ-12-A4, REQ-16, REQ-18, REQ-18-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `ReadyA and MayRunA` | `RelayA` | 조건부 증명 |

### EVC-011 내주는 전류의 크기

**While** `RelayA`가 참인 동안, 제어기는 `OfferA`를 그 `주기`의 `CableA`와, 그 `주기`의 `RoomA` 가운데 작은 쪽과 같게 해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 케이블이 버티는 값과 집 전체 한도를 넘기지 않으면서 가장 빨리 충전한다.
- **검증:** 시험: 집 여유가 충분하면 offer_a_da가 그 주기의 cable_a_da와 같다 (60, 160, 320에서 확인). 케이블 32.0A, 한도 40.0A에서 시작한 주기에 home_load_da가 100이면 300, 80이면 320, 0이면 320, 340이면 60이다. 충전 중 100에서 200이 된 주기에 바로 200이 된다
- **출처:** REQ-4, REQ-6, REQ-6-A3, REQ-6-A5, REQ-7, REQ-7-A1, REQ-8, REQ-12, REQ-13, REQ-6-A10, REQ-12-A1, REQ-12-A3, REQ-6-A11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RelayA` | `OfferA == min(CableA, RoomA)` | 조건부 증명 |

### EVC-012 충전 중 전류의 하한

**While** `RelayA`가 참이고 `Split`이 아닌 동안, 제어기는 `OfferA`를 6A(값 60) 이상으로 해야 한다

- **분류:** 제약 · 필수 · EARS 상태
- **근거:** 차들이 6A보다 낮은 전류로는 제대로 충전하지 못한다
- **검증:** 시험: relay_a가 1이고 혼자 충전하는 모든 주기에 offer_a_da가 60 이상이다. 둘이 5.0A씩 충전하다가 B를 정지하면 그 주기에 offer_a_da가 60이다
- **출처:** REQ-5, REQ-8, REQ-9, REQ-12-A1, REQ-12-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RelayA and not Split` | `OfferA >= 60` | 조건부 증명 |

### EVC-013 끊긴 동안의 전류

**While** `RelayA`가 거짓인 동안, 제어기는 `OfferA`를 0으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 전기가 통하지 않을 때 차에 전류를 써도 된다고 알리지 않는다
- **검증:** 시험: relay_a가 0인 모든 주기에 offer_a_da가 0이다
- **출처:** REQ-2, REQ-3-A2, REQ-4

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
- **출처:** REQ-1, REQ-12-A2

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

**While** `CarA`가 NotReady이거나 Request이고 `SessionA`가 거짓이고 `SchedArmedA`가 아닌 동안, 제어기는 `LampA`를 Plugged로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 차는 꽂혔지만 충전 신청이 없음을 알린다
- **검증:** 시험: 예약이 꺼져 있을 때 차를 꽂고 시작하기 전, 정지 버튼이나 과전류로 끊은 뒤, 충전 중 차가 준비 안 됨으로 바뀐 뒤, 완료된 차가 다시 요구할 때, 60초가 지나 취소된 뒤에 lamp_a가 1이다
- **출처:** REQ-1, REQ-1-A2, REQ-2-A1, REQ-3-A2, REQ-12-A4, REQ-16, REQ-16-A3, REQ-16-A6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CarA in {'NotReady','Request'} and not SessionA and not SchedArmedA` | `LampA == 'Plugged'` | 조건부 증명 |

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

**While** `SessionA`가 거짓이거나 `CarA`가 Request가 아니거나 `HomeShort`이거나 `RestWaitA`이거나 `YieldingA`이거나 `MayRunA`가 아닌 동안, 제어기는 `RelayA`를 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 신청이 없거나 차가 충전을 요구하지 않으면 전기가 통하면 안 된다. 전원이 들어올 때 신청이 없으므로 정전 뒤에도 저절로 충전하지 않는다(예약 시간 안이면 EVC-043에 따라 새로 신청된다). 집 여유가 6A보다 작거나 센서의 정상값이 60초 넘게 없으면 쉰다. 두 대가 함께일 때도 6A보다 작아졌을 때만 쉰다. 두 번째 릴레이는 먼저 차가 전류를 줄일 시간을 준 뒤에 붙여야 한도를 넘지 않는다
- **검증:** 시험: 충전 중 car_a가 1이나 0이나 3이 된 주기에 relay_a가 0이다. 한도 40.0A에서 충전 중 home_load_da가 341이 된 주기에 relay_a가 0이고 offer_a_da가 0이고 lamp_a가 4이다. home_load_da가 200이다가 -1이나 1001처럼 범위를 벗어나면 600주기까지는 relay_a가 1이고 offer_a_da가 200이며 601번째 주기에 relay_a가 0이고 lamp_a가 4이다. 켜진 뒤 범위 안의 값이 한 번도 없었으면 시작해도 relay_a가 0이다. 예약이 꺼져 있고 시작하지 않았으면 전원을 켠 직후를 포함해 car_a가 2여도 0이다. 한도 40.0A에서 둘이 6.0A씩 충전 중 home_load_da가 281이 되면(여유 11.9A) 두 릴레이가 계속 1이고 두 전류가 59이다. 340이면 둘 다 30이고, 341이면 그 주기에 두 릴레이가 0이고 두 표시등이 4이다
- **출처:** REQ-1, REQ-1-A2, REQ-1-A3, REQ-2, REQ-4-A1, REQ-4-A2, REQ-6, REQ-6-A3, REQ-9, REQ-9-A1, REQ-9-A3, REQ-10, REQ-6-A10, REQ-12-A1, REQ-12-A2, REQ-14-A1, REQ-14-A2, REQ-14-A4, REQ-18-A1, REQ-16-A5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not SessionA or CarA != 'Request' or HomeShort or RestWaitA or YieldingA` | `not RelayA` | 조건부 증명 |
| C2 | `not MayRunA` | `not RelayA` | 조건부 증명 |

### EVC-020 충전 중 차가 멈추면 충전 신청 끝내기

**While** `StartPressA`가 아닌 동안, **When** `RelayA`의 직전 값이 참이고 `CarA`가 NotReady이면, 제어기는 같은 `주기`에 `SessionA`를 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 차가 멈추면 그 충전은 끝난 것이고, 차가 다시 요구해도 저절로 붙으면 안 된다
- **검증:** 시험: 충전 중 car_a가 한 주기라도 1이 되면 그 주기에 relay_a가 0이고 lamp_a가 1이며, 다시 2가 되어도 새로 시작하기 전에는 relay_a가 0이다
- **출처:** REQ-1-A2, REQ-12-A4, REQ-16-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(RelayA) and CarA == 'NotReady' and not StartPressA` | `not SessionA` | 조건부 증명 |

### EVC-021 차를 기다린 주기 세기

제어기는 `SessionA`의 직전 값이 참이고 `CarA`의 직전 값이 NotReady이고 `PausedA`의 직전 값이 거짓이고 `StartPressA`가 아니고 `AutoReqA`가 거짓이면 `WaitCountA`를 직전 값보다 1 크게(최대 601) 하고, 아니면 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 차가 준비되기를 기다리는 시간을 60초로 제한한다. 차는 준비되었는데 집 전기가 모자라 기다리는 시간과, 충전하다가 집 전기가 모자라 쉬는 시간에는 기한이 없다
- **검증:** 시험: car_a가 1일 때 시작한 주기에 0이고 그 뒤 주기마다 1씩 는다. 기다리는 중에 시작 버튼을 뗐다 다시 누르면 0이 된다. car_a가 2인 채 집 전기가 모자라 1시간을 기다려도 0이다. 충전하다가 집 전기가 모자라 쉬는 중에는 car_a가 1시간 동안 1이어도 0이고, 여유가 돌아온 뒤 car_a가 2가 되면 버튼 없이 relay_a가 1이 된다. 예약으로 저절로 시작했으면 car_a가 1인 채 5분을 기다려도 0이고, 예약 시간 안에 정지했다가 시작 버튼으로 새로 시작했으면 주기마다 1씩 는다
- **출처:** REQ-1-A1, REQ-9, REQ-9-A2, REQ-10, REQ-18

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `WaitCountA == (min(pre(WaitCountA) + 1, 601) if pre(SessionA) and pre(CarA) == 'NotReady' and not pre(PausedA) and not StartPressA and not AutoReqA else 0)` | 조건부 증명 |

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

**While** `SessionA`가 참인 동안, 제어기는 `HomeShort`이면 `HoldCountA`를 100으로 하고, 아니면 직전 값보다 1 작게(최소 0) 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 여유가 6A 근처에서 오르내릴 때 릴레이가 1초에 몇 번씩 붙었다 떨어지면 릴레이와 차가 상한다
- **검증:** 시험: 충전 중 여유가 6A보다 작아졌다가 다시 6A 이상이 되면, 6A 이상인 첫 주기부터 세어 99번째 주기까지 relay_a가 0이고 lamp_a가 4이며 100번째 주기에 버튼을 누르지 않아도 relay_a가 1이다. 그 사이 한 주기라도 6A보다 작아지면 처음부터 다시 센다
- **출처:** REQ-9, REQ-9-A1, REQ-6-A3, REQ-10

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SessionA` | `HoldCountA == (100 if HomeShort else max(pre(HoldCountA) - 1, 0))` | 조건부 증명 |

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
- **근거:** 센서가 잠깐 이상한 동안 마지막 정상값으로 계속 충전한다. 집 전류 센서는 하나이므로 두 커넥터가 함께 쓴다
- **검증:** 시험: home_load_da가 200, -1, 1001, 250으로 이어지면 200, 200, 200, 250이다
- **출처:** REQ-6, REQ-6-A3, REQ-6-A5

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

제어기는 `CarA`가 NoCar이거나 `NewBesideA`이면 `LongRestA`를 거짓으로, 둘 다 아니고 `LackRestA`이면 `RestAge2A`의 직전 값이 36000보다 작을 때 참으로 아닐 때 거짓으로 하고, 모두 아니면 직전 값을 유지해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 짧은 쉼이 되풀이되면 5분은 쉬게 해 릴레이가 자주 붙었다 떨어지지 않게 한다
- **검증:** 시험: 같은 차가 1분 간격으로 세 번 쉬면 세 번째에는 여유가 바로 돌아와도 쉬기 시작한 지 2999주기까지 relay_a가 0이고 lamp_a가 4이며 3000주기에 1이다. 첫 번째 쉼에서 36001주기 뒤에 세 번째로 쉬면 여유가 10초 이어진 때 1이다. 두 번 쉰 뒤 차를 뽑았다 꽂고 쉬면 10초만 기다린다. 두 번 쉰 뒤 세 번째가 센서 때문이면 정상값이 돌아오고 여유가 10초 이어진 때 1이고, 그다음 여유가 모자라 쉬면 그것이 세 번째이다. 5분 쉬는 중에 A를 정지했고 B가 충전 중일 때 A를 다시 시작하면 10주기 뒤에 relay_a가 1이다
- **출처:** REQ-9-A3, REQ-9-A4, REQ-14-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(LongRestA, CarA != 'NoCar' and not NewBesideA and (pre(RestAge2A) < 36000 if LackRestA else pre(LongRestA)))` | 조건부 증명 |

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

### EVC-035 충전 중 쓸 수 있는 몫

**While** `RelayA`가 참인 동안, 제어기는 `Share`와, `RelayA`의 직전 값이 참이면 `RoomA`의 직전 값보다 0.1A(값 1) 큰 값과, `Both`이고 `RelayB`의 직전 값이 참이면 `RoomB`의 직전 값보다 0.1A(값 1) 큰 값 가운데 가장 작은 값을 골라, `Split`이 아닌데 고른 값이 6A(값 60)보다 작으면 `RoomA`를 6A로 하고 아니면 고른 값으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 여유가 줄면 바로 줄여 한도를 지키고, 충전 중에 여유가 늘면 1초에 1.0A씩 올린다. 둘이 함께 충전하면 둘의 몫이 늘 같아야 한쪽만 손해 봤다는 말이 나오지 않는다
- **검증:** 시험: 한도 40.0A, 케이블 32.0A에서 20.0A로 충전 중 home_load_da가 200에서 100이 되면 offer_a_da가 그 주기에 201이고 주기마다 1씩 늘어 100번째 주기에 300이 되고 더 늘지 않는다. 오르는 중이라도 home_load_da가 250이 된 주기에는 바로 150이 된다. 한도 40.0A, home_load_da 100, 케이블 A 32.0A와 B 16.0A에서 A가 300으로 충전 중일 때 B를 시작하면 그 주기에 offer_a_da가 150이고 10주기 뒤에 relay_b가 1이며 두 전류가 150이다. 그 뒤 B를 정지하면 A는 그 주기에 151이고 주기마다 1씩 늘어 300까지 오른다. home_load_da가 0이면 함께 충전할 때 둘 다 160이고, 101이면 149이다. home_load_da가 300이면 둘 다 50이고, 이때 B를 정지하면 A는 그 주기에 60이고 그 뒤 주기마다 1씩 늘어 100까지 오른다. 둘이 50씩 충전 중 home_load_da가 300에서 100이 되면 둘 다 그 주기에 51이고 주기마다 1씩 늘어 100번째 주기에 150이다. B를 시작해 A를 150으로 낮춘 지 5주기 뒤에 home_load_da가 300이 되면 그 주기에 offer_a_da가 50이고, 다시 5주기 뒤에 B가 50으로 붙는다
- **출처:** REQ-6, REQ-6-A3, REQ-7, REQ-7-A1, REQ-8, REQ-12, REQ-13, REQ-6-A10, REQ-12-A1, REQ-12-A2, REQ-12-A3, REQ-7-A2, REQ-12-A4, REQ-6-A12, REQ-6-A15, REQ-14-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RelayA` | `RoomA == min(Share, max(0 if Split else 60, min(pre(RoomA) + 1 if pre(RelayA) else Share, pre(RoomB) + 1 if Both and pre(RelayB) else Share)))` | 조건부 증명 |

### EVC-036 끊긴 동안 집 여유 기억 지우기

**While** `RelayA`가 거짓인 동안, 제어기는 `RoomA`를 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 다시 붙을 때는 그때의 몫으로 새로 시작한다
- **검증:** 시험: relay_a가 0인 주기에 0이고, 다시 붙은 주기에 다른 커넥터가 충전 중이 아니었으면 offer_a_da가 케이블 값과 몫 가운데 작은 쪽과 바로 같아진다
- **출처:** REQ-7

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not RelayA` | `RoomA == 0` | 조건부 증명 |

### EVC-037 쉬는 중에 시작 버튼을 누르면 충전 신청 취소하기

**When** `RestCancelA`이면, 제어기는 같은 `주기`에 `SessionA`를 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 집 여유가 모자라 쉬는 동안 시작 버튼을 누른 사람은 충전을 그만두려는 것이다. 그 뒤 여유가 돌아와도 저절로 충전되면 안 된다
- **검증:** 시험: 충전하다가 여유가 6A보다 작아져 쉬는 중에 시작 버튼을 새로 누르면 그 주기에 relay_a가 0이고 lamp_a가 1이며, 버튼을 계속 누르고 있거나 여유가 돌아와 1분이 지나도 relay_a가 0이다. 뗐다가 다시 누르면 여유가 있을 때 1이다. 시작할 때부터 여유가 모자라 기다리는 중에 다시 누르면 lamp_a가 4에 머문다
- **출처:** REQ-9-A7, REQ-9-A8

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RestCancelA` | `not SessionA` | 조건부 증명 |

### EVC-038 둘 다 전기를 받을 차례인 때

**While** `ReadyA`이고 `ReadyB`인 동안, 제어기는 `Both`를 참으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 두 대가 같이 충전할 때만 전류를 나눈다. 한쪽이 자기 기다림을 채우는 동안에는 다른 쪽이 여유를 모두 쓴다
- **검증:** 시험: 한도 40.0A, home_load_da 100, 두 케이블 32.0A에서 A가 300으로 충전 중이고 B를 시작했는데 car_b가 1이면 offer_a_da가 300에 머물고, car_b가 2가 된 주기에 150이 되며 10주기 뒤에 offer_b_da가 150이 된다. B가 5분 쉬는 중이면 5분이 될 때까지 offer_a_da가 300에 머문다
- **출처:** REQ-12, REQ-14, REQ-14-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `ReadyA and ReadyB` | `Both` | 조건부 증명 |

### EVC-039 둘 다 받을 차례가 아닌 때

**While** `ReadyA`가 아니거나 `ReadyB`가 아닌 동안, 제어기는 `Both`를 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 한 대만 전기를 받을 차례이면 그 차가 집 여유를 모두 쓴다
- **검증:** 시험: 둘이 충전하다가 car_b가 0이나 1이나 3이 되거나 stop_btn_b가 1이 된 주기부터 A는 혼자일 때와 같다. 여유가 6A 이상이면 relay_a가 1이다
- **출처:** REQ-7, REQ-12, REQ-14-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not ReadyA or not ReadyB` | `not Both` | 조건부 증명 |

### EVC-040 계산에 쓰는 집 한도 정하기

제어기는 `HomeLimit`이 10.0A(값 100)보다 작으면 `LimitUse`를 20.0A(값 200)로 하고, 아니면 `HomeLimit`과 같게 해야 한다

- **분류:** 안전 · 필수 · EARS 상시
- **근거:** 실제 집의 한도는 10A보다 작지 않으므로 그보다 작은 값은 잘못 들어온 것으로 본다. 두 커넥터가 함께 쓴다
- **검증:** 시험: 다른 제품이 0이고 케이블이 32.0A이고 한 대만 있을 때, home_limit_da가 50이나 0이나 99이면 시작한 주기에 offer_a_da가 200이고 100이면 100이다. 20.0A로 충전 중에 home_limit_da가 50이 되어도 relay_a가 1이고 offer_a_da가 200이다. 10.0A로 충전 중에 home_limit_da가 100에서 99가 되면 1초에 1.0A씩 200까지 오른다
- **출처:** REQ-6-A10, REQ-6-A11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `LimitUse == (200 if HomeLimit < 100 else HomeLimit)` | 조건부 증명 |

### EVC-041 두 번째 릴레이를 붙이기까지 기다리기

제어기는 `Both`가 아니거나 `RelayA`와 `RelayB`의 직전 값이 모두 참이면 `JoinWait`를 0으로, 둘 다 아니고 `Both`의 직전 값이 참이면 직전 값보다 1 작게(최소 0), 모두 아니면 `NewStartA`와 `NewStartB`가 모두 참일 때 300으로, 그렇지 않고 `RestingA`와 `RestingB`의 직전 값이 모두 참일 때 100으로, 그 밖에는 10으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상시
- **근거:** 두 번째 차가 바로 붙으면 먼저 차가 전류를 줄이기 전이라 집 한도를 넘을 수 있다
- **검증:** 시험: 한도 40.0A, home_load_da 100, 두 케이블 32.0A에서 둘이 충전하다가 home_load_da가 341이 되어 함께 쉰 뒤 100으로 돌아오면 100번째 주기(T)에 relay_a가 1이고 offer_a_da가 300, relay_b가 0이다. T에서 90주기 뒤에 offer_a_da가 150이 되고 100주기 뒤에 relay_b가 1이며 두 전류가 150이다. 둘을 같은 주기에 새로 시작하면 그 주기에 A만 300으로 붙고 290주기 뒤에 offer_a_da가 150이 되고 300주기 뒤에 B가 150으로 붙는다. 기다리는 동안 A를 정지하면 그 주기에 relay_b가 1이고 offer_b_da가 300이다
- **출처:** REQ-12-A2, REQ-14-A2, REQ-6-A12, REQ-12-A4, REQ-14-A1, REQ-12-A5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `JoinWait == (0 if not Both or (pre(RelayA) and pre(RelayB)) else max(pre(JoinWait) - 1, 0) if pre(Both) else 300 if NewStartA and NewStartB else 100 if pre(RestingA) and pre(RestingB) else 10)` | 조건부 증명 |

### EVC-042 전류를 낮춘 뒤 지난 시간 세기

제어기는 `RelayA`가 거짓이거나 `RelayA`의 직전 값이 거짓이면 `DropAgeA`를 51로, 둘 다 아니고 `OfferA`가 직전 값보다 작으면 0으로, 모두 아니면 직전 값보다 1 크게(최대 51) 해야 한다

- **분류:** 안전 · 필수 · EARS 상시
- **근거:** 전류를 막 낮추었으면 차가 줄일 시간을 주어야 하고, 아니면 집 한도를 넘기는 차를 바로 끊어야 한다
- **검증:** 시험: 15.0A에서 5.0A로 낮춘 주기에 0이고 그 뒤 주기마다 1씩 늘어 51에서 멈춘다. 오르거나 그대로인 주기에는 0이 되지 않는다. relay_a가 0인 주기와 새로 1이 된 주기에 51이다
- **출처:** REQ-6-A13, REQ-6-A14, REQ-6-A15

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `DropAgeA == (51 if not RelayA or not pre(RelayA) else 0 if OfferA < pre(OfferA) else min(pre(DropAgeA) + 1, 51))` | 조건부 증명 |

### EVC-043 예약 시간에 저절로 충전 신청 받기

**When** `AutoStartA`이면, 제어기는 같은 `주기`에 `SessionA`를 참으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 차를 꽂아 두면 시작 버튼을 누르지 않아도 예약 시각에 충전이 시작되어야 한다. 신청이 생긴 뒤에는 차를 기다리는 기한(EVC-021)만 빼고 시작 버튼으로 받은 신청과 똑같이 움직인다
- **검증:** 시험: sched_on_a 1, 시작 1380(23:00), 끝 360(06:00), car_a 2, 집 여유 충분, 옆에 차 없음에서 clock_min이 1379에서 1380이 된 주기에 버튼 없이 relay_a가 1이다. clock_min 60에 차를 꽂거나 예약을 켜거나 전원을 켜도(집 전류 센서 정상) 그 주기에 1이다. 23:00에 car_a가 1이면 lamp_a가 4이고 23:05에 2가 된 주기에 relay_a가 1이다
- **출처:** REQ-15, REQ-16, REQ-18, REQ-18-A1, REQ-16-A1, REQ-16-A2, REQ-16-A5, REQ-16-A6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AutoStartA` | `SessionA` | 조건부 증명 |

### EVC-044 예약 시간 밖에는 충전하지 않기

**While** `SchedOutA`인 동안, 제어기는 `SessionA`를 거짓으로 하고 `RelayA`를 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 비싼 낮 전기로 충전되면 안 된다. 신청도 지워야 다음 예약 시간이 새로 시작된다
- **검증:** 시험: 예약 23:00~06:00으로 충전 중 clock_min이 359에서 360이 된 주기에 relay_a가 0이고 offer_a_da가 0이다. clock_min 720에 시작 버튼을 눌러도 relay_a가 0이고, 23:00이 되면 버튼 없이 1이다. 예약 없이 충전 중 clock_min 720에 이 예약을 켜면 그 주기에 0이다. 시작과 끝이 모두 1380이면 모든 시각에 0이다. 예약 09:00~17:00(540~1020)이면 540과 1019에 충전하고 539와 1020에 충전하지 않는다
- **출처:** REQ-15, REQ-17, REQ-19, REQ-19-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SchedOutA` | `not SessionA and not RelayA` | 조건부 증명 |

### EVC-045 예약을 끄면 충전 신청 끝내기

**While** `StartPressA`가 아닌 동안, **When** `SchedOnA`의 직전 값이 참이고 `SchedOnA`가 거짓이면, 제어기는 같은 `주기`에 `SessionA`를 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 예약을 끄면 끝 시각도 없어지므로 그대로 두면 비싼 낮까지 충전이 이어진다
- **검증:** 시험: 예약으로 충전 중 sched_on_a가 0이 된 주기에 relay_a가 0이고 lamp_a가 1이다. 그 뒤 시작 버튼을 새로 누르면 1이고 끝 시각이 지나도 계속 1이다
- **출처:** REQ-15, REQ-19, REQ-16-A5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(SchedOnA) and not SchedOnA and not StartPressA` | `not SessionA` | 조건부 증명 |

### EVC-046 저절로 시작할 기회를 이미 썼는지 기억

제어기는 `SchedWinA`이고 `CarA`가 NoCar가 아니면 `SchedSeenA`를 참으로, 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 저절로 시작은 예약 시간 안에 차가 꽂혀 있는 첫 주기에 한 번만 일어난다. 그래서 정지 버튼이나 과전류로 끊기거나 차가 다 찼거나 충전 중 차가 멈춘 뒤 예약 때문에 저절로 다시 붙지 않는다
- **검증:** 시험: 예약으로 충전 중 정지 버튼을 눌렀다 떼면 끝 시각까지 relay_a가 0이고 lamp_a가 1이며, 그 사이 시작 버튼을 새로 누르면 1이다. 다음 날 시작 시각에는 저절로 1이다. 충전 중 car_a가 1이 되었다가 2가 되거나, 3이 되었다가 2가 되거나, 과전류로 끊긴 뒤에도 저절로 1이 되지 않는다. 시작 시각에 3이던 차가 10분 뒤 2가 되어도 1이 되지 않는다. car_a가 0이 되었다가 2가 되면 1이다.
- **출처:** REQ-16, REQ-3-A1, REQ-1-A2, REQ-2-A1, REQ-4-A1, REQ-9-A7, REQ-16-A2, REQ-16-A5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(SchedSeenA, SchedWinA and CarA != 'NoCar')` | 증명됨 |

### EVC-047 다 찼던 차가 옆 차에 양보할 시간 세기

**While** `SessionA`가 참이고 `RelayA`의 직전 값이 거짓인 동안, 제어기는 `NewBesideA`이고 `WasFullA`의 직전 값이 참이면 `YieldCountA`를 5990으로 하고, 아니면 직전 값보다 1 작게(최소 0) 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 다 찼던 차가 다시 요구할 때는 충전 중인 옆 차가 10분 동안 혼자 충전한 뒤에 끼어든다
- **검증:** 시험: B가 충전 중일 때 car_a가 3이다가 2가 되고 시작한 주기에 5990이고 그 뒤 주기마다 1씩 준다. B가 충전 중이 아닐 때 시작하면 0이고 바로 relay_a가 1이다
- **출처:** REQ-14-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SessionA and not pre(RelayA)` | `YieldCountA == (5990 if NewBesideA and pre(WasFullA) else max(pre(YieldCountA) - 1, 0))` | 조건부 증명 |

### EVC-048 다 찬 뒤 아직 충전하지 않은 차 기억

제어기는 `CarA`가 Full이거나, `WasFullA`의 직전 값이 참이고 `CarA`가 NoCar가 아니고 `RelayA`가 거짓이면 `WasFullA`를 참으로, 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 다 찬 뒤 다시 요구하는 차인지 알아야 옆 차에 양보할지 정한다
- **검증:** 시험: car_a가 3인 주기에 참이고, 2로 바뀌어도 relay_a가 1이 되거나 car_a가 0이 될 때까지 참이다
- **출처:** REQ-14-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(WasFullA, CarA == 'Full' or (pre(WasFullA) and CarA != 'NoCar' and not RelayA))` | 조건부 증명 |

### EVC-049 예약 시각을 기다리는 표시

**While** `SchedArmedA`이고 `CarA`가 NotReady이거나 Request인 동안, 제어기는 `LampA`를 Waiting으로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 예약이 걸려 있음을 표시등으로 알 수 있어야 예약이 안 먹은 줄 알고 전화하지 않는다
- **검증:** 시험: 예약 23:00~06:00, clock_min 1200, car_a가 1이나 2이면 lamp_a가 4이고, 0이면 0, 3이면 3이다. 이때 정지 버튼을 눌렀다 떼면 1이고 06:00에 다시 4이다. 시작과 끝이 같으면 1이다
- **출처:** REQ-16, REQ-18, REQ-16-A3, REQ-16-A1, REQ-16-A6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SchedArmedA and CarA in {'NotReady','Request'}` | `LampA == 'Waiting'` | 조건부 증명 |

### EVC-050 양보할 것이 없으면 양보 시간 지우기

**While** `SessionA`가 거짓이거나 `RelayA`의 직전 값이 참인 동안, 제어기는 `YieldCountA`를 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 신청이 끝났거나 이미 전기가 통했으면 끼어들기를 기다리는 일도 끝난다
- **검증:** 시험: 양보하는 중에 정지 버튼을 누른 주기에 0이고, 양보하는 중에 옆 차가 끝나 relay_a가 1이 된 다음 주기에 0이다
- **출처:** REQ-14-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not SessionA or pre(RelayA)` | `YieldCountA == 0` | 조건부 증명 |

### EVC-051 예약으로 시작한 신청인지 기억

제어기는 `AutoStartA`이거나, `AutoReqA`의 직전 값과 `SessionA`의 직전 값이 모두 참이면 `AutoReqA`를 참으로, 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 예약으로 시작한 신청은 차가 늦게 준비되어도 살아 있어야 하고 시작 버튼으로 시작한 신청은 60초까지만 기다린다
- **검증:** 시험: 예약 시각에 car_a가 1이면 lamp_a가 4이고 60초가 지나도 4이다. 그때 정지 버튼을 눌렀다 떼고 시작 버튼을 새로 누르면 601주기 뒤에 lamp_a가 1이다
- **출처:** REQ-16, REQ-18

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(AutoReqA, AutoStartA or (pre(AutoReqA) and pre(SessionA)))` | 조건부 증명 |

### EVC-052 정지 버튼으로 다가오는 예약 시간 한 번 건너뛰기

제어기는 `SkipPressA`이면 `SchedSkipA`를 참으로 하고, `SkipPressA`가 아니면 직전 값을 그대로 유지하되 `SkipEndA`이거나 `SchedOnA`가 거짓이면 거짓으로 하고, `CarA`가 NoCar이면 앞의 것과 관계없이 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 시작 시각을 기다리는 동안 정지 버튼을 누른 사람은 이번 한 번만 충전하지 않으려는 것이다. 그다음 날 시작 시각에는 저절로 충전해야 한다
- **검증:** 시험: 예약 23:00~06:00을 켜고 car_a가 2인 채 22:00에 정지 버튼을 눌렀다 뗀다. 누른 주기부터 lamp_a가 1이고, 23:00부터 06:00까지 relay_a가 0이며, 06:00에 lamp_a가 4가 되고, 그날 23:00에 버튼 없이 relay_a가 1이다. 건너뛰는 새벽 1:00에 시작 버튼을 누르면 relay_a가 1이고 06:00에 0이다. 22:30에 예약을 껐다 켜거나 차를 뽑았다 꽂으면 23:00에 1이다. 05:59에 누른 정지 버튼을 06:01까지 누르고 있어도 그날 23:00에 1이다
- **출처:** REQ-16-A1, REQ-16-A6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(SchedSkipA, CarA != 'NoCar' and (SkipPressA or (pre(SchedSkipA) and SchedOnA and not SkipEndA)))` | 조건부 증명 |

### EVC-053 정지 버튼 상태 기억

제어기는 매 `주기`에 `StopHeldA`를 그 `주기`의 `StopBtnA`와 같은 값으로 두어야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 누르고 있는 동안이 아니라 새로 누른 순간에만 건너뛰기로 본다
- **검증:** 시험: 예약 시각을 기다리는 시각에 정지 버튼을 누른 채 전원을 켜면 다가오는 예약 시간을 건너뛴다
- **출처:** REQ-16-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `StopHeldA == StopBtnA` | 증명됨 |

## 증명된 성질

| ID | 성질 | 식 | 판정 |
|---|---|---|---|
| EVC-P1 | 직전 주기에 정지 버튼이 눌려 있었고 이번 주기에 시작 버튼이 눌려 있지 않으면 전기가 통하지 않는다. 다만 예약으로 저절로 시작하는 때(AutoStartA)는 뺀다. 차가 꽂힌 채 예약 시간 안에 정지 버튼을 누르거나(EVC-P28) 시작 시각을 기다리는 동안 새로 누르면(EVC-P29) 저절로 시작하지 않으므로 차가 없거나 예약이 꺼져 있을 때 누른 정지 버튼 같은 나머지만 여기에 든다 | `implies(pre(StopBtnA) and not StartBtnA and not AutoStartA, not RelayA)` | 증명됨 (2단계 귀납) |
| EVC-P2 | 정지 버튼이 눌려 있으면 전기가 통하지 않고 차에 내주는 전류도 0이다 | `implies(StopBtnA, not RelayA and OfferA == 0)` | 증명됨 (1단계 귀납) |
| EVC-P3 | 전기가 새로 통하기 시작하는 것은 차가 충전을 요구하고 있고 이번 주기에 시작 버튼이나 예약(AutoStartA)으로 시작했거나 직전 주기에 신청이 살아 있었고 차가 준비되기를 60초(600주기) 넘게 기다리지 않았을 때뿐이다 | `implies(RelayA and not pre(RelayA), CarA == 'Request' and (StartPressA or AutoStartA or (pre(SessionA) and WaitCountA <= 600)))` | 증명됨 (1단계 귀납) |
| EVC-P4 | 차에 내주는 전류는 언제나 케이블이 버티는 전류를 넘지 않는다 | `OfferA <= CableA` | 증명됨 (1단계 귀납) |
| EVC-P5 | 직전 주기에 전기가 통하고 있었고 그때까지 과전류가 50주기 이상 이어졌는데 이번 주기의 측정 전류도 직전 주기에 내준 전류보다 1.0A 넘게 많으면 이번 주기에 전기가 통하지 않는다 | `implies(pre(RelayA) and pre(OverCountA) >= 50 and MeasA > pre(OfferA) + 10, not RelayA)` | 증명됨 (1단계 귀납) |
| EVC-P6 | 어느 커넥터든 차에 내주는 전류는 0이거나 6A(값 60) 이상이다. 다만 둘로 나누는 때(Split)에는 3A(값 30) 이상이면 된다 | `(OfferA == 0 or OfferA >= 60 or (Split and OfferA >= 30)) and (OfferB == 0 or OfferB >= 60 or (Split and OfferB >= 30))` | 증명됨 (2단계 귀납) |
| EVC-P7 | 차가 다 찼다고 하면 전기가 통하지 않으며 완료 표시는 차가 다 찼다고 할 때만 나오고 그때는 언제나 나온다 | `implies(CarA == 'Full', not RelayA) and iff(LampA == 'Done', CarA == 'Full')` | 증명됨 (1단계 귀납) |
| EVC-P8 | 커넥터 A가 예약 시간 밖(SchedOutA)이 아니고 옆 차에 양보할 시간(YieldCountA)이 남아 있지 않고 차가 충전을 요구하고 집 전류 센서가 정상이며 집 여유(HomeRoom)가 6A 이상이고 두 커넥터가 모두 전기를 받을 차례(Both)는 아니고 집 전기가 모자란 뒤의 10초 기다림이 남아 있지 않고 길게 쉬는 중(RestBlockA)도 쉬는 중의 취소(직전 주기에 PausedA)도 과전류로 끊는 때도 아니면 시작한 주기에 전기가 통하고 내주는 전류가 0보다 크다 | `implies(StartPressA and not SchedOutA and YieldCountA == 0 and CarA == 'Request' and HomeLoad >= 0 and HomeLoad <= 1000 and HomeRoom >= 60 and not Both and pre(HoldCountA) == 0 and not RestBlockA and not pre(PausedA) and not OverTripA, RelayA and OfferA > 0)` | 증명됨 (1단계 귀납) |
| EVC-P9 | 전기가 통하다가 끊긴 주기에 집 전기가 모자라지도 않고(HomeShort가 아니고) 새로 시작하지도 않았으면 충전 신청이 남아 있지 않다 | `implies(pre(RelayA) and not RelayA and not HomeShort and not StartPressA, not SessionA)` | 증명됨 (2단계 귀납) |
| EVC-P10 | 직전 주기부터 눌려 있던 시작 버튼이고 직전 주기에 살아 있던 충전 신청이 없으면 전기가 새로 통하는 것은 충전 중에 정지로 멈췄다가 정지 버튼을 뗀 때나 예약으로 저절로 시작한 때(AutoStartA)뿐이다 | `implies(RelayA and not pre(RelayA) and pre(StartHeldA) and not pre(SessionA), (pre(StoppedA) and not StopBtnA) or AutoStartA)` | 증명됨 (1단계 귀납) |
| EVC-P11 | 집 전류 센서가 정상일 때 두 커넥터 가운데 하나라도 전류를 내주면 다른 전기 제품의 전류와 두 커넥터가 내준 전류의 합이 계산에 쓰는 집 한도(LimitUse)를 넘지 않는다 | `implies((OfferA > 0 or OfferB > 0) and HomeLoad >= 0 and HomeLoad <= 1000, HomeLoad + OfferA + OfferB <= LimitUse)` | 증명됨 (1단계 귀납) |
| EVC-P17 | 두 커넥터 가운데 하나라도 전류를 내줄 때는 언제나 센서의 마지막 정상값이 60초(600주기) 안에 들어온 것이고 그 값과 두 커넥터가 내준 전류의 합이 계산에 쓰는 집 한도(LimitUse)를 넘지 않는다 | `implies(OfferA > 0 or OfferB > 0, BadCount <= 600 and LastLoad + OfferA + OfferB <= LimitUse)` | 증명됨 (1단계 귀납) |
| EVC-P13 | 커넥터 A에 전기가 통하는 동안 내주는 전류는 다음 가운데 하나이다. 자기 케이블이 버티는 값, 집 여유(HomeRoom) 전부, 둘로 나누는 때(Split)의 집 여유 절반(버림)이나 B의 케이블이 버티는 값, 직전 주기에 전기가 통하던 커넥터의 그때 몫(RoomA나 RoomB)보다 0.1A 올린 값, 직전 주기의 몫이 6A보다 작았다가 혼자가 되어 바로 올린 6A | `implies(RelayA, OfferA == CableA or OfferA == HomeRoom or (Split and (OfferA == HomeRoom // 2 or OfferA == CableB)) or (pre(RelayA) and OfferA == pre(RoomA) + 1) or (Both and pre(RelayB) and OfferA == pre(RoomB) + 1) or (OfferA == 60 and not Split and pre(RelayA) and pre(RoomA) < 60))` | 증명됨 (1단계 귀납) |
| EVC-P14 | 커넥터 A에서 충전 중이던 차가 계속 충전을 요구하고 정지 버튼이 눌리지 않았고 집 전류 센서가 정상이며 집 여유(HomeRoom)가 6A 이상이고 과전류로 끊는 때도 예약 시간 밖(SchedOutA)도 예약을 끈 때도 아니면 옆 커넥터와 관계없이 전기가 계속 통한다 | `implies(pre(RelayA) and CarA == 'Request' and HomeLoad >= 0 and HomeLoad <= 1000 and HomeRoom >= 60 and not StopBtnA and not OverTripA and not SchedOutA and not (pre(SchedOnA) and not SchedOnA), RelayA)` | 증명됨 (2단계 귀납) |
| EVC-P15 | 직전 주기에 신청이 살아 있었고 차가 직전 주기에도 이번 주기에도 충전을 요구하면 정지 버튼이나 과전류나 쉬는 중의 취소(RestCancelA)로 끝나거나 예약 시간 밖(SchedOutA)이거나 예약을 끈 때가 아닌 한 신청이 계속 살아 있다 | `implies(pre(SessionA) and pre(CarA) == 'Request' and CarA == 'Request' and not StopBtnA and not OverTripA and not RestCancelA and not SchedOutA and not (pre(SchedOnA) and not SchedOnA), SessionA)` | 증명됨 (1단계 귀납) |
| EVC-P16 | 신청이 살아 있고 전기가 통하지 않던 중에 차가 충전을 요구하고 집 전류 센서가 정상이며 집 여유(HomeRoom)가 6A 이상인데도 커넥터 A에 전기가 통하지 않으면 A의 10초 기다림의 남은 주기가 줄어들거나 A가 길게 쉬는 중(RestBlockA)이거나 A가 충전할 수 있는 옆 차에 양보하는 중(YieldingA)이거나 두 번째로 붙기를 기다리기 시작했거나 그 남은 주기(JoinWait)가 줄어든다 | `implies(pre(SessionA) and not pre(RelayA) and SessionA and CarA == 'Request' and HomeLoad >= 0 and HomeLoad <= 1000 and HomeRoom >= 60 and not RelayA, HoldCountA < pre(HoldCountA) or RestBlockA or YieldingA or (Both and not pre(Both)) or JoinWait < pre(JoinWait))` | 증명됨 (1단계 귀납) |
| EVC-P18 | 직전 주기에 충전하다가 쉬는 중이었고 차가 꽂혀 있으며 다 차지 않았고 정지 버튼이 눌리지 않았고 시작도 일어나지 않았고 예약 시간 밖(SchedOutA)도 예약을 끈 때도 아니면 차가 준비되었든 아니든 신청이 계속 살아 있다 | `implies(pre(PausedA) and CarA in {'NotReady','Request'} and not StopBtnA and not StartPressA and not SchedOutA and not (pre(SchedOnA) and not SchedOnA), SessionA)` | 증명됨 (2단계 귀납) |
| EVC-P19 | 두 커넥터에 모두 전기가 통하면 내주는 전류가 서로 같고 어느 케이블이 버티는 값도 넘지 않는다 | `implies(RelayA and RelayB, OfferA == OfferB and OfferA <= CableA and OfferA <= CableB)` | 증명됨 (1단계 귀납) |
| EVC-P20 | 두 커넥터 모두 신청이 살아 있고 차가 충전을 요구하는데 한쪽에만 전기가 통하면 통하지 않는 쪽은 여유가 돌아온 뒤 10초를 기다리는 중이거나 길게 쉬는 중이거나 다 찬 뒤 다시 시작해 옆 차에 양보하는 중(YieldCountA나 YieldCountB가 0보다 큼)이거나 두 번째로 붙기를 최대 30초 기다리는 중(JoinWait가 0보다 큼)이다 | `implies(SessionA and SessionB and CarA == 'Request' and CarB == 'Request', (not RelayA or RelayB or HoldCountB > 0 or RestBlockB or YieldCountB > 0 or JoinWait > 0) and (not RelayB or RelayA or HoldCountA > 0 or RestBlockA or YieldCountA > 0 or JoinWait > 0))` | 증명됨 (1단계 귀납) |
| EVC-P21 | 직전 주기에 쉬는 중이던 커넥터 A에서 시작 버튼을 새로 누르면 신청이 없어지고 전기가 통하지 않으며 신청이 없던 커넥터는 시작 버튼이나 예약(AutoStartA)으로 시작이 일어나기 전에는 전기가 통하지 않는다 | `implies(pre(PausedA) and StartBtnA and not pre(StartHeldA), not SessionA and not RelayA) and implies(not pre(SessionA) and not StartPressA and not AutoStartA, not RelayA)` | 증명됨 (1단계 귀납) |
| EVC-P22 | 커넥터 B가 충전 중일 때 커넥터 A에 전기가 새로 통하면 직전 주기에 이미 둘로 나누는 때(Split)였고 두 번째를 기다리는 남은 주기가 1이었다 | `implies(RelayA and not pre(RelayA) and pre(RelayB) and RelayB, pre(Both) and pre(JoinWait) == 1)` | 증명됨 (2단계 귀납) |
| EVC-P25 | 두 커넥터에 모두 전기가 통하고 있었고 A의 전류를 낮춘 지 5초(50주기)가 지났는데 A의 차가 내준 전류보다 1.0A 넘게 써서 다른 전기 제품과 두 차가 쓰는 전류의 합이 집 한도(LimitUse)를 넘으면 그 주기에 A의 전기가 끊긴다 | `implies(pre(RelayA) and pre(RelayB) and pre(DropAgeA) >= 50 and MeasA > pre(OfferA) + 10 and LastLoad + MeasA + MeasB > LimitUse, not RelayA)` | 증명됨 (1단계 귀납) |
| EVC-P26 | 예약이 켜져 있으면 예약 시작 시각부터 끝 시각 바로 앞까지가 아닌 모든 시각에 전기가 통하지 않고 내주는 전류가 0이다. 끝 시각이 시작 시각보다 작으면 다음 날의 끝 시각이고, 두 시각이 같으면 모든 시각이 여기에 든다 | `implies(SchedOnA and ((SchedBeginA <= SchedEndA and (Clock < SchedBeginA or Clock >= SchedEndA)) or (SchedBeginA > SchedEndA and Clock < SchedBeginA and Clock >= SchedEndA)), not RelayA and OfferA == 0)` | 증명됨 (1단계 귀납) |
| EVC-P27 | 예약 시간 안에 차가 충전을 요구하고 집 전류 센서가 정상이며 집 여유(HomeRoom)가 6A 이상이고 신청이 살아 있거나 저절로 시작할 기회가 남아 있으면(직전 주기에 신청도 SchedSeenA도 SchedSkipA도 없었고 정지 버튼이 눌려 있지 않음), 전기가 통하거나, 집 전기가 모자란 뒤의 기다림(많아야 10초)이 남았거나, 길게 쉬는 중이거나(1시간 안에 세 번째 이상 쉰 뒤 쉬기 시작한 지 5분이 지나지 않음), 옆 커넥터 때문에 차례를 기다린다(옆에 전기가 통하면서 순서를 기다리는 주기나 양보할 주기가 남음). 또 두 커넥터에 양보할 주기가 함께 남아 서로 기다리는 일은 없다 | `(YieldCountA == 0 or YieldCountB == 0) and implies(SchedWinA and CarA == 'Request' and HomeLoad >= 0 and HomeLoad <= 1000 and HomeRoom >= 60 and (SessionA or (not pre(SessionA) and not pre(SchedSeenA) and not pre(SchedSkipA) and not StopBtnA)), RelayA or HoldCountA > 0 or (LongRestA and RestAge1A < 3000) or (RelayB and (JoinWait > 0 or YieldCountA > 0)))` | 증명됨 (2단계 귀납) |
| EVC-P28 | 직전 주기에도 이번 주기에도 예약 시간 안이고 차가 꽂혀 있으면(직전 주기는 SchedSeenA로 앎), 신청이 없던 커넥터에는 시작 버튼으로 시작(StartPressA)하지 않는 한 전기가 통하지 않는다. 그런 주기에는 정지 버튼으로 끊었는지와 관계없이 SchedSeenA가 참으로 남는다 | `implies(SchedWinA and CarA != 'NoCar', SchedSeenA) and implies(pre(SchedSeenA) and not pre(SessionA) and not StartPressA, not RelayA)` | 증명됨 (1단계 귀납) |
| EVC-P29 | 차가 꽂힌 채 시작 시각을 기다리는 동안(SchedWaitA) 정지 버튼을 새로 누르면 건너뛰기(SchedSkipA)가 생긴다. 건너뛰기가 있는 동안에는 시작 버튼으로 한 신청 없이 전기가 새로 통하지 않는다. 건너뛰기는 차가 꽂혀 있고 예약이 켜져 있으면 예약 시간이 시작될 때와 이어지는 동안 남고, 예약 시간이 끝난 첫 주기(직전 주기에 SchedSeenA)에 정지 버튼을 새로 누르지 않으면 없어진다 | `implies(SchedWaitA and CarA != 'NoCar' and StopBtnA and not pre(StopHeldA), SchedSkipA) and implies(pre(SchedSkipA) and not pre(SessionA) and not StartPressA, not RelayA) and implies(pre(SchedSkipA) and SchedWinA and CarA != 'NoCar', SchedSkipA) and implies(pre(SchedSeenA) and SchedOutA and not (StopBtnA and not pre(StopHeldA)), not SchedSkipA)` | 증명됨 (1단계 귀납) |
| EVC-P23 | 두 커넥터에 모두 전기가 통하면 둘 다 전기를 받을 차례(Both)이고 두 번째를 기다리는 남은 주기(JoinWait)는 0이다 | `implies(RelayA and RelayB, Both and JoinWait == 0)` | 증명됨 (1단계 귀납) |
| EVC-P24 | 둘 다 전기를 받을 차례(Both)이면 적어도 한쪽에는 전기가 통하고 기다림이 끝났으면(JoinWait가 0) 둘 다 통한다 | `implies(Both, (RelayA or RelayB) and (JoinWait > 0 or (RelayA and RelayB)))` | 증명됨 (1단계 귀납) |

## 상황 예

솔버가 조건마다 경계의 안팎에서 고른 예이고, 마지막 칸은 사람이 확인했는지입니다. 빌드할 때마다 계약이 지금도 같은 결과를 내는지 다시 증명합니다.

| ID | 상황 | 결과 | 사람 확인 |
|---|---|---|---|
| EVC-CON-S101 | 충전 중에 정지 버튼과 시작 버튼을 함께 새로 누름. 예약은 둘 다 계속 꺼져 있음 → 바로 끊기고 표시등은 차가 꽂혀 있음 (`SchedOnA`=거짓, `SchedOnB`=거짓, `CarA`=Request, `StartBtnA`=참, `StopBtnA`=참, `pre(StartHeldA)`=거짓, `pre(SessionA)`=참, `pre(RelayA)`=참) | `RelayA`=거짓, `OfferA`=0, `LampA`=Plugged | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S102 | 시작 버튼을 계속 누른 채 정지로 멈췄다가 정지 버튼을 뗌. 케이블은 16A이고 집 여유는 60A(한도 100A, 다른 제품 40A)이며 길게 쉬는 중이 아니고 차는 계속 충전을 요구함. B에는 차가 없음. 예약은 둘 다 계속 꺼져 있음 → 떼는 순간 16A로 다시 충전 (`SchedOnA`=거짓, `SchedOnB`=거짓, `CarA`=Request, `StartBtnA`=참, `StopBtnA`=거짓, `CableA`=160, `HomeLimit`=1000, `HomeLoad`=400, `pre(StopBtnA)`=참, `pre(StartHeldA)`=참, `pre(RelayA)`=거짓, `pre(StoppedA)`=참, `pre(LongRestA)`=거짓, `CarB`=NoCar) | `RelayA`=참, `OfferA`=160, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S103 | 차가 꽂혔지만 아직 준비가 안 됐는데 시작 버튼을 새로 누름. 충전하다가 쉬던 중은 아님. 예약은 둘 다 계속 꺼져 있음 → 전기는 통하지 않고 기다리는 중 표시 (`SchedOnA`=거짓, `SchedOnB`=거짓, `CarA`=NotReady, `StartBtnA`=참, `StopBtnA`=거짓, `pre(StartHeldA)`=거짓, `pre(RelayA)`=거짓, `pre(PausedA)`=거짓) | `SessionA`=참, `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S104 | 시작 버튼을 누르고 30초 기다린 차가 충전을 요구함. 케이블은 16A이고 집 여유는 60A(한도 100A, 다른 제품 40A)이며 그동안 집 전기가 모자란 적이 없고 버튼은 누르지 않음. B에는 차가 없음. 예약은 둘 다 계속 꺼져 있음 → 저절로 16A로 충전 (`pre(SchedOnA)`=거짓, `pre(SchedOnB)`=거짓, `SchedOnA`=거짓, `SchedOnB`=거짓, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=160, `HomeLimit`=1000, `HomeLoad`=400, `pre(CarA)`=NotReady, `pre(SessionA)`=참, `pre(RelayA)`=거짓, `pre(WaitCountA)`=299, `pre(HoldCountA)`=0, `pre(LongRestA)`=거짓, `CarB`=NoCar) | `RelayA`=참, `OfferA`=160, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S105 | 충전 중 차가 준비 안 됨으로 바뀜. 시작 버튼은 누르지 않음. 예약은 둘 다 계속 꺼져 있음 → 끊기고 차가 꽂혀 있음 표시 (`SchedOnA`=거짓, `SchedOnB`=거짓, `CarA`=NotReady, `StartBtnA`=거짓, `pre(SessionA)`=참, `pre(RelayA)`=참) | `SessionA`=거짓, `RelayA`=거짓, `OfferA`=0, `LampA`=Plugged | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S106 | 완료 표시 중이던 차가 꽂힌 채 다시 충전을 요구함. 시작 버튼은 누르지 않음. 예약은 둘 다 계속 꺼져 있음 → 충전하지 않고 차가 꽂혀 있음 표시 (`SchedOnA`=거짓, `SchedOnB`=거짓, `CarA`=Request, `StartBtnA`=거짓, `pre(CarA)`=Full, `pre(LampA)`=Done, `pre(SessionA)`=거짓) | `RelayA`=거짓, `OfferA`=0, `LampA`=Plugged | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S107 | 16A를 내주는 중 17.1A가 4.9초(49주기) 이어지다가 16.0A로 내려옴. 집 여유는 60A(한도 100A, 다른 제품 40A)이고 버튼은 누르지 않음. B에는 차가 없음. 예약은 둘 다 계속 꺼져 있음 → 계속 충전하고 처음부터 다시 셈 (`pre(SchedOnA)`=거짓, `pre(SchedOnB)`=거짓, `SchedOnA`=거짓, `SchedOnB`=거짓, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=160, `HomeLimit`=1000, `HomeLoad`=400, `MeasA`=160, `pre(OfferA)`=160, `pre(OverCountA)`=49, `pre(RelayA)`=참, `pre(SessionA)`=참, `pre(RoomA)`=600, `CarB`=NoCar) | `OverCountA`=0, `RelayA`=참, `OfferA`=160, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S108 | 과전류로 막 끊긴 다음 주기에 시작 버튼을 새로 누름. 케이블은 16A이고 집 여유는 60A(한도 100A, 다른 제품 40A)이며 길게 쉬는 중이 아니고 차가 충전을 요구함. B에는 차가 없음. 예약은 둘 다 계속 꺼져 있음 → 쉬는 시간 없이 바로 다시 충전 (`SchedOnA`=거짓, `SchedOnB`=거짓, `CarA`=Request, `StartBtnA`=참, `StopBtnA`=거짓, `CableA`=160, `HomeLimit`=1000, `HomeLoad`=400, `pre(StartHeldA)`=거짓, `pre(OverCountA)`=51, `pre(SessionA)`=거짓, `pre(RelayA)`=거짓, `pre(LongRestA)`=거짓, `CarB`=NoCar) | `RelayA`=참, `OfferA`=160, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S109 | 차를 꽂자마자 다 찼다고 함. 충전한 적 없음 → 전기는 통하지 않고 완료 표시 (`CarA`=Full, `pre(CarA)`=NoCar, `pre(RelayA)`=거짓) | `RelayA`=거짓, `OfferA`=0, `LampA`=Done | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S110 | 16A를 내주는 중 측정 전류가 정확히 17.0A → 과전류로 세지 않음 (`MeasA`=170, `pre(OfferA)`=160, `pre(RelayA)`=참) | `OverCountA`=0 | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S111 | 16A를 내주는 중 17.1A가 50주기(5.0초)째 이어짐. 집 여유는 60A(한도 100A, 다른 제품 40A)이고 차는 계속 충전을 요구하고 버튼은 누르지 않음. 예약은 둘 다 계속 꺼져 있음 → 아직 끊지 않음 (`pre(SchedOnA)`=거짓, `pre(SchedOnB)`=거짓, `SchedOnA`=거짓, `SchedOnB`=거짓, `CableA`=160, `CarA`=Request, `HomeLimit`=1000, `HomeLoad`=400, `MeasA`=171, `StartBtnA`=거짓, `StopBtnA`=거짓, `pre(OfferA)`=160, `pre(OverCountA)`=49, `pre(RelayA)`=참, `pre(SessionA)`=참) | `LampA`=Charging, `OverCountA`=50, `RelayA`=참 | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S112 | 16A를 내주는 중 17.1A가 51주기(5.1초)째 이어짐. 차는 계속 충전을 요구함. 예약은 둘 다 계속 꺼져 있음 → 끊기고 차가 꽂혀 있음 표시 (`SchedOnA`=거짓, `SchedOnB`=거짓, `CarA`=Request, `MeasA`=171, `pre(OfferA)`=160, `pre(OverCountA)`=50, `pre(RelayA)`=참, `pre(SessionA)`=참) | `LampA`=Plugged, `OfferA`=0, `OverCountA`=51, `RelayA`=거짓 | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S113 | 충전한 적 없이 직전 주기까지 준비 안 됨이던 차가 시작한 지 60.1초가 지난 주기에 충전을 요구함. 버튼은 누르지 않음. 예약은 둘 다 계속 꺼져 있음 → 취소되어 충전하지 않고 차가 꽂혀 있음 표시 (`pre(AutoReqA)`=거짓, `SchedOnA`=거짓, `SchedOnB`=거짓, `CarA`=Request, `StartBtnA`=거짓, `pre(CarA)`=NotReady, `pre(RelayA)`=거짓, `pre(SessionA)`=참, `pre(PausedA)`=거짓, `pre(WaitCountA)`=600) | `LampA`=Plugged, `OfferA`=0, `RelayA`=거짓, `SessionA`=거짓 | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S115 | 전원을 켠 첫 주기에 시작 버튼이 이미 눌려 있고 차가 충전을 요구함. 예약은 둘 다 계속 꺼져 있음 → 충전하지 않고 차가 꽂혀 있음 표시 (`SchedOnA`=거짓, `SchedOnB`=거짓, `CarA`=Request, `StartBtnA`=참, `StopBtnA`=거짓, `pre(RelayA)`=거짓, `pre(SessionA)`=거짓, `pre(StartHeldA)`=참, `pre(StoppedA)`=거짓) | `LampA`=Plugged, `OfferA`=0, `RelayA`=거짓 | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S118 | 집 한도 40A에서 충전 중 다른 전기 제품이 34.0A를 써서 여유가 정확히 6A. B에는 차가 없음. 예약은 둘 다 계속 꺼져 있음 → 6A로 줄여 계속 충전 (`pre(SchedOnA)`=거짓, `pre(SchedOnB)`=거짓, `SchedOnA`=거짓, `SchedOnB`=거짓, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=320, `HomeLimit`=400, `pre(RelayA)`=참, `pre(SessionA)`=참, `pre(OverCountA)`=0, `HomeLoad`=340, `MeasA`=60, `pre(OfferA)`=60, `pre(RoomA)`=60, `CarB`=NoCar) | `RelayA`=참, `OfferA`=60, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S120 | 집 한도 40A에서 다른 전기 제품이 35A를 쓰는데 시작 버튼을 새로 누름. 차는 충전을 요구함. 예약은 둘 다 계속 꺼져 있음 → 신청만 받고 기다리는 중 표시 (`SchedOnA`=거짓, `SchedOnB`=거짓, `CarA`=Request, `StartBtnA`=참, `StopBtnA`=거짓, `HomeLimit`=400, `HomeLoad`=350, `pre(StartHeldA)`=거짓, `pre(SessionA)`=거짓, `pre(RelayA)`=거짓) | `SessionA`=참, `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S121 | 집 전기가 모자라 쉬던 중 여유가 돌아온 지 5초째. 한도 40A이고 다른 전기 제품은 10A이며 차는 충전을 요구함. 예약은 둘 다 계속 꺼져 있음 → 아직 기다림 (`pre(SchedOnA)`=거짓, `pre(SchedOnB)`=거짓, `SchedOnA`=거짓, `SchedOnB`=거짓, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=320, `HomeLimit`=400, `pre(CarA)`=Request, `pre(RelayA)`=거짓, `pre(SessionA)`=참, `pre(PausedA)`=참, `HomeLoad`=100, `pre(HoldCountA)`=51) | `SessionA`=참, `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S122 | 집 전기가 모자라 쉬던 중 여유가 돌아온 지 10초째이고 1시간 안에 세 번째 쉼이 아님. 한도 40A이고 다른 전기 제품은 10A이며 버튼은 누르지 않음. B에는 차가 없음. 예약은 둘 다 계속 꺼져 있음 → 저절로 30A로 이어서 충전 (`pre(SchedOnA)`=거짓, `pre(SchedOnB)`=거짓, `SchedOnA`=거짓, `SchedOnB`=거짓, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=320, `HomeLimit`=400, `pre(CarA)`=Request, `pre(RelayA)`=거짓, `pre(SessionA)`=참, `pre(PausedA)`=참, `HomeLoad`=100, `pre(HoldCountA)`=1, `pre(LongRestA)`=거짓, `CarB`=NoCar) | `RelayA`=참, `OfferA`=300, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S123 | 한도 40A에서 20A로 충전 중 집 전류 센서가 처음으로 범위를 벗어난 값(-0.1A)을 줌. 마지막 정상값은 20A. B에는 차가 없음. 예약은 둘 다 계속 꺼져 있음 → 끊지 않고 마지막 정상값으로 20A를 계속 내줌 (`pre(SchedOnA)`=거짓, `pre(SchedOnB)`=거짓, `SchedOnA`=거짓, `SchedOnB`=거짓, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=320, `HomeLimit`=400, `pre(RelayA)`=참, `pre(SessionA)`=참, `pre(OverCountA)`=0, `HomeLoad`=-1, `MeasA`=200, `pre(OfferA)`=200, `pre(LastLoad)`=200, `pre(BadCount)`=0, `pre(RoomA)`=200, `CarB`=NoCar) | `RelayA`=참, `OfferA`=200, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S124 | 충전하다가 집 전기가 모자라 쉬는 중에 차가 준비 안 됨으로 바뀜. 버튼은 누르지 않음. 예약은 둘 다 계속 꺼져 있음 → 신청을 살려 두고 기다리는 중 표시 (`pre(SchedOnA)`=거짓, `pre(SchedOnB)`=거짓, `SchedOnA`=거짓, `SchedOnB`=거짓, `CarA`=NotReady, `StartBtnA`=거짓, `StopBtnA`=거짓, `pre(CarA)`=Request, `pre(SessionA)`=참, `pre(RelayA)`=거짓, `pre(PausedA)`=참) | `SessionA`=참, `PausedA`=참, `RelayA`=거짓, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S117 | 집 한도 40A에서 케이블 32A로 32A를 쓰며 충전 중 다른 전기 제품이 8A에서 20A로 늚. B에는 차가 없음. 예약은 둘 다 계속 꺼져 있음 → 끊지 않고 그 주기에 20A로 줄임 (`pre(SchedOnA)`=거짓, `pre(SchedOnB)`=거짓, `SchedOnA`=거짓, `SchedOnB`=거짓, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=320, `HomeLimit`=400, `pre(RelayA)`=참, `pre(SessionA)`=참, `pre(OverCountA)`=0, `HomeLoad`=200, `pre(HomeLoad)`=80, `MeasA`=320, `pre(OfferA)`=320, `pre(RoomA)`=320, `CarB`=NoCar) | `RelayA`=참, `OfferA`=200, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S119 | 집 한도 40A에서 충전 중 다른 전기 제품이 34.1A를 써서 여유가 5.9A. 예약은 둘 다 계속 꺼져 있음 → 바로 끊고 신청을 살려 둔 채 기다리는 중 표시 (`pre(SchedOnA)`=거짓, `pre(SchedOnB)`=거짓, `SchedOnA`=거짓, `SchedOnB`=거짓, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=320, `HomeLimit`=400, `pre(RelayA)`=참, `pre(SessionA)`=참, `pre(OverCountA)`=0, `HomeLoad`=341, `MeasA`=60, `pre(OfferA)`=60, `pre(RoomA)`=60) | `SessionA`=참, `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S125 | 집 한도 40A에서 다른 전기 제품이 20A이고 차에 20A를 내주는데 차가 20.5A를 씀. B에는 차가 없음. 예약은 둘 다 계속 꺼져 있음 → 과전류로 세지 않고 20A로 계속 충전 (`pre(SchedOnA)`=거짓, `pre(SchedOnB)`=거짓, `SchedOnA`=거짓, `SchedOnB`=거짓, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=320, `HomeLimit`=400, `pre(RelayA)`=참, `pre(SessionA)`=참, `HomeLoad`=200, `MeasA`=205, `pre(OfferA)`=200, `pre(RoomA)`=200, `CarB`=NoCar) | `OverCountA`=0, `RelayA`=참, `OfferA`=200, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S126 | 한도 40A에서 20A로 충전 중 다른 전기 제품이 20A에서 10A로 줆. B에는 차가 없음. 예약은 둘 다 계속 꺼져 있음 → 그 주기에 20.1A로 올림 (1초에 1.0A씩 올라 10초 뒤 30A) (`pre(SchedOnA)`=거짓, `pre(SchedOnB)`=거짓, `SchedOnA`=거짓, `SchedOnB`=거짓, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=320, `HomeLimit`=400, `pre(RelayA)`=참, `pre(SessionA)`=참, `pre(OverCountA)`=0, `HomeLoad`=100, `MeasA`=200, `pre(OfferA)`=200, `pre(RoomA)`=200, `CarB`=NoCar) | `RelayA`=참, `OfferA`=201 | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S127 | 충전 중 센서의 정상값이 60.1초째 없음. 예약은 둘 다 계속 꺼져 있음 → 끊고 신청을 살려 둔 채 기다리는 중 표시 (`pre(SchedOnA)`=거짓, `pre(SchedOnB)`=거짓, `SchedOnA`=거짓, `SchedOnB`=거짓, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=320, `HomeLimit`=400, `pre(RelayA)`=참, `pre(SessionA)`=참, `pre(OverCountA)`=0, `HomeLoad`=-1, `MeasA`=200, `pre(OfferA)`=200, `pre(BadCount)`=600, `pre(RoomA)`=200) | `SessionA`=참, `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S128 | 켜진 뒤 센서의 정상값이 한 번도 없었는데 시작 버튼을 새로 누름. 차는 충전을 요구함. 예약은 둘 다 계속 꺼져 있음 → 충전하지 않고 기다리는 중 표시 (`SchedOnA`=거짓, `SchedOnB`=거짓, `CarA`=Request, `StartBtnA`=참, `StopBtnA`=거짓, `HomeLoad`=-1, `pre(StartHeldA)`=거짓, `pre(SessionA)`=거짓, `pre(RelayA)`=거짓, `pre(BadCount)`=601) | `SessionA`=참, `RelayA`=거짓, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S129 | 센서가 30초째 이상하고 마지막 정상값은 10A, 한도는 40A인데 시작 버튼을 새로 누름. 케이블은 32A이고 차는 충전을 요구하며 길게 쉬는 중이 아님. B에는 차가 없음. 예약은 둘 다 계속 꺼져 있음 → 마지막 정상값을 믿고 30A로 충전 (`SchedOnA`=거짓, `SchedOnB`=거짓, `CarA`=Request, `StartBtnA`=참, `StopBtnA`=거짓, `CableA`=320, `HomeLimit`=400, `HomeLoad`=-1, `pre(LastLoad)`=100, `pre(BadCount)`=299, `pre(StartHeldA)`=거짓, `pre(SessionA)`=거짓, `pre(RelayA)`=거짓, `pre(LongRestA)`=거짓, `CarB`=NoCar) | `RelayA`=참, `OfferA`=300, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S130 | 50분 전과 20분 전에 쉬었던 차가 충전 중 집 전기가 모자라 다시 쉼. 예약은 둘 다 계속 꺼져 있음 → 세 번째이므로 5분은 쉼 (`pre(SchedOnA)`=거짓, `pre(SchedOnB)`=거짓, `SchedOnA`=거짓, `SchedOnB`=거짓, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=320, `HomeLimit`=400, `pre(RelayA)`=참, `pre(SessionA)`=참, `pre(OverCountA)`=0, `HomeLoad`=341, `MeasA`=60, `pre(OfferA)`=60, `pre(RestAge1A)`=11999, `pre(RestAge2A)`=29999, `pre(RoomA)`=60) | `LongRestA`=참, `RestAge1A`=0, `RelayA`=거짓, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S131 | 1시간 안에 세 번째로 쉬기 시작한 지 4분 59.9초. 여유는 오래전에 돌아왔고 차는 충전을 요구함. 예약은 둘 다 계속 꺼져 있음 → 아직 기다림 (`pre(SchedOnA)`=거짓, `pre(SchedOnB)`=거짓, `SchedOnA`=거짓, `SchedOnB`=거짓, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=320, `HomeLimit`=400, `pre(CarA)`=Request, `pre(RelayA)`=거짓, `pre(SessionA)`=참, `pre(PausedA)`=참, `HomeLoad`=100, `pre(HoldCountA)`=0, `pre(LongRestA)`=참, `pre(RestAge1A)`=2998) | `SessionA`=참, `RelayA`=거짓, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S132 | 1시간 안에 세 번째로 쉬기 시작한 지 5분. 한도 40A이고 다른 전기 제품은 10A이며 여유가 돌아온 지 10초가 넘었고 차는 충전을 요구함. B에는 차가 없음. 예약은 둘 다 계속 꺼져 있음 → 저절로 30A로 충전 (`pre(SchedOnA)`=거짓, `pre(SchedOnB)`=거짓, `SchedOnA`=거짓, `SchedOnB`=거짓, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=320, `HomeLimit`=400, `pre(CarA)`=Request, `pre(RelayA)`=거짓, `pre(SessionA)`=참, `pre(PausedA)`=참, `HomeLoad`=100, `pre(HoldCountA)`=0, `pre(LongRestA)`=참, `pre(RestAge1A)`=2999, `CarB`=NoCar) | `RelayA`=참, `OfferA`=300, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S133 | 1시간 안에 세 번째로 쉬기 시작한 지 2분에 사람이 정지했다가 시작 버튼을 새로 누름. 차는 충전을 요구함. B에는 차가 없음. 예약은 둘 다 계속 꺼져 있음 → 5분이 될 때까지 기다리는 중 표시 (`SchedOnA`=거짓, `SchedOnB`=거짓, `CarA`=Request, `StartBtnA`=참, `StopBtnA`=거짓, `pre(StartHeldA)`=거짓, `pre(SessionA)`=거짓, `pre(RelayA)`=거짓, `pre(LongRestA)`=참, `pre(RestAge1A)`=1199, `CarB`=NoCar) | `SessionA`=참, `RelayA`=거짓, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S301 | 충전 중에 집 한도 입력이 5A로 들어옴. 다른 전기 제품은 0A, 케이블은 32A, 20A로 충전 중이었고 B에는 차가 없음. 예약은 둘 다 계속 꺼져 있음 → 한도를 20A로 보고 20A로 계속 충전 (`pre(SchedOnA)`=거짓, `pre(SchedOnB)`=거짓, `SchedOnA`=거짓, `SchedOnB`=거짓, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=320, `pre(RelayA)`=참, `pre(SessionA)`=참, `CarB`=NoCar, `HomeLimit`=50, `HomeLoad`=0, `MeasA`=200, `pre(OfferA)`=200, `pre(RoomA)`=200, `pre(OverCountA)`=0) | `RelayA`=참, `OfferA`=200 | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S302 | 집 한도 입력이 정확히 10.0A이고 10A로 충전 중. 다른 전기 제품은 0A이고 B에는 차가 없음. 예약은 둘 다 계속 꺼져 있음 → 10A로 계속 충전 (`pre(SchedOnA)`=거짓, `pre(SchedOnB)`=거짓, `SchedOnA`=거짓, `SchedOnB`=거짓, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=320, `pre(RelayA)`=참, `pre(SessionA)`=참, `CarB`=NoCar, `HomeLimit`=100, `HomeLoad`=0, `MeasA`=100, `pre(OfferA)`=100, `pre(RoomA)`=100, `pre(OverCountA)`=0) | `RelayA`=참, `OfferA`=100 | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S303 | 충전하다가 집 여유가 모자라 쉬는 중에 시작 버튼을 새로 누름. 예약은 둘 다 계속 꺼져 있음 → 신청이 취소되고 차가 꽂혀 있음 표시 (`SchedOnA`=거짓, `SchedOnB`=거짓, `CarA`=Request, `StartBtnA`=참, `StopBtnA`=거짓, `pre(StartHeldA)`=거짓, `pre(PausedA)`=참) | `SessionA`=거짓, `RelayA`=거짓, `LampA`=Plugged | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S201 | 집 한도 40A, 다른 제품 10A, 두 케이블 32A. A가 혼자 30A로 충전 중인데 B에서 시작 버튼을 누름. 예약은 둘 다 계속 꺼져 있음. 두 차 모두 다 찬 적이 없음 → A를 바로 15A로 낮추고 B는 1초 뒤에 붙임 (`pre(YieldCountA)`=0, `pre(YieldCountB)`=0, `pre(WasFullA)`=거짓, `pre(WasFullB)`=거짓, `pre(SchedOnA)`=거짓, `pre(SchedOnB)`=거짓, `SchedOnA`=거짓, `SchedOnB`=거짓, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=320, `CarB`=Request, `StartBtnB`=참, `StopBtnB`=거짓, `CableB`=320, `pre(RelayA)`=참, `pre(SessionA)`=참, `pre(RelayB)`=거짓, `HomeLimit`=400, `HomeLoad`=100, `MeasA`=300, `pre(OfferA)`=300, `pre(RoomA)`=300, `pre(OverCountA)`=0, `pre(OverCountB)`=0, `pre(StartHeldB)`=거짓, `pre(PausedB)`=거짓, `pre(Both)`=거짓, `pre(SessionB)`=거짓, `pre(LongRestB)`=거짓) | `OfferA`=150, `RelayA`=참, `RelayB`=거짓, `LampB`=Waiting, `JoinWait`=10 | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S202 | 집 한도 60A, 다른 제품 0A, 케이블은 A 32A와 B 16A. A가 32A로 충전 중인데 B에서 시작 버튼을 누름. 예약은 둘 다 계속 꺼져 있음. 두 차 모두 다 찬 적이 없음 → A를 바로 16A로 낮추고 B는 1초 뒤에 붙임 (`pre(YieldCountA)`=0, `pre(YieldCountB)`=0, `pre(WasFullA)`=거짓, `pre(WasFullB)`=거짓, `pre(SchedOnA)`=거짓, `pre(SchedOnB)`=거짓, `SchedOnA`=거짓, `SchedOnB`=거짓, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=320, `CarB`=Request, `StartBtnB`=참, `StopBtnB`=거짓, `CableB`=160, `pre(RelayA)`=참, `pre(SessionA)`=참, `pre(RelayB)`=거짓, `HomeLimit`=600, `HomeLoad`=0, `MeasA`=320, `pre(OfferA)`=320, `pre(RoomA)`=600, `pre(OverCountA)`=0, `pre(OverCountB)`=0, `pre(StartHeldB)`=거짓, `pre(PausedB)`=거짓, `pre(Both)`=거짓, `pre(SessionB)`=거짓, `pre(LongRestB)`=거짓) | `OfferA`=160, `RelayB`=거짓, `JoinWait`=10 | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S203 | 집 한도 40A, 남는 것이 10A. A가 혼자 10A로 충전 중인데 B에서 시작 버튼을 누름. 예약은 둘 다 계속 꺼져 있음. 두 차 모두 다 찬 적이 없음 → A를 바로 5A로 낮추고 B는 1초 뒤에 붙임 (`pre(YieldCountA)`=0, `pre(YieldCountB)`=0, `pre(WasFullA)`=거짓, `pre(WasFullB)`=거짓, `pre(SchedOnA)`=거짓, `pre(SchedOnB)`=거짓, `SchedOnA`=거짓, `SchedOnB`=거짓, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=320, `CarB`=Request, `StartBtnB`=참, `StopBtnB`=거짓, `CableB`=320, `pre(RelayA)`=참, `pre(SessionA)`=참, `pre(RelayB)`=거짓, `HomeLimit`=400, `HomeLoad`=300, `MeasA`=100, `pre(OfferA)`=100, `pre(RoomA)`=100, `pre(OverCountA)`=0, `pre(OverCountB)`=0, `pre(StartHeldB)`=거짓, `pre(PausedB)`=거짓, `pre(Both)`=거짓, `pre(SessionB)`=거짓, `pre(LongRestB)`=거짓) | `OfferA`=50, `RelayA`=참, `LampA`=Charging, `RelayB`=거짓, `JoinWait`=10 | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S204 | 둘이 10A씩 충전 중 다른 제품이 늘어 남는 것이 정확히 12.0A가 됨. 예약은 둘 다 계속 꺼져 있음 → 둘 다 6A로 줄여 계속 충전 (`pre(SchedOnA)`=거짓, `pre(SchedOnB)`=거짓, `SchedOnA`=거짓, `SchedOnB`=거짓, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=320, `CarB`=Request, `StartBtnB`=거짓, `StopBtnB`=거짓, `CableB`=320, `pre(RelayA)`=참, `pre(SessionA)`=참, `pre(RelayB)`=참, `pre(SessionB)`=참, `HomeLimit`=400, `HomeLoad`=280, `pre(RoomA)`=100, `pre(RoomB)`=100, `pre(OfferA)`=100, `pre(OfferB)`=100, `MeasA`=100, `MeasB`=100) | `OfferA`=60, `OfferB`=60 | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S205 | 둘이 6A씩 충전 중 다른 제품이 늘어 남는 것이 11.9A가 됨. 예약은 둘 다 계속 꺼져 있음 → 둘 다 5.9A로 계속 충전 (`pre(SchedOnA)`=거짓, `pre(SchedOnB)`=거짓, `SchedOnA`=거짓, `SchedOnB`=거짓, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=320, `CarB`=Request, `StartBtnB`=거짓, `StopBtnB`=거짓, `CableB`=320, `pre(RelayA)`=참, `pre(SessionA)`=참, `pre(RelayB)`=참, `pre(SessionB)`=참, `HomeLimit`=400, `HomeLoad`=281, `pre(RoomA)`=60, `pre(RoomB)`=60, `pre(OfferA)`=60, `pre(OfferB)`=60, `MeasA`=60, `MeasB`=60) | `OfferA`=59, `OfferB`=59, `LampA`=Charging, `LampB`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S206 | 집 한도 40A, 다른 제품 10A, 두 케이블 32A에서 둘이 15A씩 충전 중 B의 정지 버튼을 누름. 예약은 둘 다 계속 꺼져 있음 → B만 끊기고 A는 15.1A부터 1초에 1A씩 올라감 (`pre(SchedOnA)`=거짓, `pre(SchedOnB)`=거짓, `SchedOnA`=거짓, `SchedOnB`=거짓, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=320, `CarB`=Request, `StartBtnB`=거짓, `StopBtnB`=참, `CableB`=320, `pre(RelayA)`=참, `pre(SessionA)`=참, `pre(RelayB)`=참, `pre(SessionB)`=참, `HomeLimit`=400, `HomeLoad`=100, `pre(RoomA)`=150, `pre(RoomB)`=150, `pre(OfferA)`=150, `pre(OfferB)`=150, `MeasA`=150, `MeasB`=150) | `RelayB`=거짓, `OfferB`=0, `RelayA`=참, `OfferA`=151 | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S207 | 집 한도 40A, 다른 제품 10A, 케이블 32A. A가 1시간 안에 세 번째로 쉬기 시작한 지 2분(5분을 채워야 함). B에서 새로 시작. 예약은 둘 다 계속 꺼져 있음 → B는 바로 30A로 시작하고 A만 기다림 (`pre(SchedOnA)`=거짓, `pre(SchedOnB)`=거짓, `SchedOnA`=거짓, `SchedOnB`=거짓, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=320, `CarB`=Request, `StartBtnB`=참, `StopBtnB`=거짓, `CableB`=320, `pre(CarA)`=Request, `pre(SessionA)`=참, `pre(RelayA)`=거짓, `pre(RelayB)`=거짓, `HomeLimit`=400, `HomeLoad`=100, `pre(LongRestA)`=참, `pre(RestAge1A)`=1199, `pre(OverCountA)`=0, `pre(OverCountB)`=0, `pre(StartHeldB)`=거짓, `pre(PausedB)`=거짓, `pre(SessionB)`=거짓, `pre(LongRestB)`=거짓) | `RelayA`=거짓, `LampA`=Waiting, `RelayB`=참, `OfferB`=300 | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S208 | 집 한도 40A, 다른 제품 10A, 두 케이블 32A. B가 5분 쉬는 중에 정지됐고 2분째인데 A가 혼자 30A로 충전 중. B에서 다시 시작. 예약은 둘 다 계속 꺼져 있음. 두 차 모두 다 찬 적이 없음 → B는 5분을 더 기다리지 않음. A를 바로 15A로 낮추고 B는 1초 뒤에 붙임 (`pre(YieldCountA)`=0, `pre(YieldCountB)`=0, `pre(WasFullA)`=거짓, `pre(WasFullB)`=거짓, `pre(SchedOnA)`=거짓, `pre(SchedOnB)`=거짓, `SchedOnA`=거짓, `SchedOnB`=거짓, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=320, `CarB`=Request, `StartBtnB`=참, `StopBtnB`=거짓, `CableB`=320, `pre(RelayA)`=참, `pre(SessionA)`=참, `pre(RelayB)`=거짓, `HomeLimit`=400, `HomeLoad`=100, `MeasA`=300, `pre(OfferA)`=300, `pre(RoomA)`=300, `pre(LongRestB)`=참, `pre(RestAge1B)`=1199, `pre(OverCountA)`=0, `pre(OverCountB)`=0, `pre(StartHeldB)`=거짓, `pre(PausedB)`=거짓, `pre(Both)`=거짓, `pre(SessionB)`=거짓) | `OfferA`=150, `RelayB`=거짓, `LongRestB`=거짓, `JoinWait`=10 | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S209 | 집 한도 40A, 다른 제품 0A, 케이블 32A로 둘이 20A씩 충전 중 두 차가 모두 21A를 써서 집 전체가 42A. 예약은 둘 다 계속 꺼져 있음 → 끊지 않고 20A씩 계속 충전 (`pre(SchedOnA)`=거짓, `pre(SchedOnB)`=거짓, `SchedOnA`=거짓, `SchedOnB`=거짓, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=320, `CarB`=Request, `StartBtnB`=거짓, `StopBtnB`=거짓, `CableB`=320, `pre(RelayA)`=참, `pre(SessionA)`=참, `pre(RelayB)`=참, `pre(SessionB)`=참, `HomeLimit`=400, `HomeLoad`=0, `pre(RoomA)`=200, `pre(RoomB)`=200, `pre(OfferA)`=200, `pre(OfferB)`=200, `MeasA`=210, `MeasB`=210) | `OfferA`=200, `OfferB`=200, `OverCountA`=0, `OverCountB`=0 | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S210 | 시작할 때부터 집 전기가 모자라 한 번도 충전하지 못하고 기다리는 중에 시작 버튼을 다시 누름. 여유는 아직 5A. 예약은 둘 다 계속 꺼져 있음 → 취소되지 않고 계속 기다리는 중 표시 (`SchedOnA`=거짓, `SchedOnB`=거짓, `CarA`=Request, `StartBtnA`=참, `StopBtnA`=거짓, `HomeLimit`=400, `HomeLoad`=350, `pre(SessionA)`=참, `pre(RelayA)`=거짓, `pre(StartHeldA)`=거짓, `pre(PausedA)`=거짓) | `SessionA`=참, `RelayA`=거짓, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S211 | A를 15A로 낮춘 지 1초. 집 한도 40A, 다른 제품 10A, 두 케이블 32A. 예약은 둘 다 계속 꺼져 있음 → B를 15A로 붙여 둘 다 15A (`pre(SchedOnA)`=거짓, `pre(SchedOnB)`=거짓, `SchedOnA`=거짓, `SchedOnB`=거짓, `CarA`=Request, `CarB`=Request, `StartBtnA`=거짓, `StartBtnB`=거짓, `StopBtnA`=거짓, `StopBtnB`=거짓, `CableA`=320, `CableB`=320, `HomeLimit`=400, `HomeLoad`=100, `MeasA`=150, `pre(OfferA)`=150, `pre(RoomA)`=150, `pre(RelayA)`=참, `pre(SessionA)`=참, `pre(RelayB)`=거짓, `pre(SessionB)`=참, `pre(CarB)`=Request, `pre(Both)`=참, `pre(JoinWait)`=1, `pre(OverCountA)`=0, `pre(HoldCountB)`=0, `pre(LongRestB)`=거짓) | `OfferA`=150, `OfferB`=150, `RelayB`=참 | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S212 | A를 16A로 낮춘 지 1초. 집 한도 60A, 다른 제품 0A, 케이블은 A 32A와 B 16A. 예약은 둘 다 계속 꺼져 있음 → 둘 다 16A (`pre(SchedOnA)`=거짓, `pre(SchedOnB)`=거짓, `SchedOnA`=거짓, `SchedOnB`=거짓, `CarA`=Request, `CarB`=Request, `StartBtnA`=거짓, `StartBtnB`=거짓, `StopBtnA`=거짓, `StopBtnB`=거짓, `CableA`=320, `CableB`=160, `HomeLimit`=600, `HomeLoad`=0, `MeasA`=160, `pre(OfferA)`=160, `pre(RoomA)`=160, `pre(RelayA)`=참, `pre(SessionA)`=참, `pre(RelayB)`=거짓, `pre(SessionB)`=참, `pre(CarB)`=Request, `pre(Both)`=참, `pre(JoinWait)`=1, `pre(OverCountA)`=0, `pre(HoldCountB)`=0, `pre(LongRestB)`=거짓) | `OfferA`=160, `OfferB`=160 | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S213 | 집 한도 40A, 남는 것이 10A. A를 5A로 낮춘 지 1초. 예약은 둘 다 계속 꺼져 있음 → 둘 다 5A로 충전하고 둘 다 충전 중 표시 (`pre(SchedOnA)`=거짓, `pre(SchedOnB)`=거짓, `SchedOnA`=거짓, `SchedOnB`=거짓, `CarA`=Request, `CarB`=Request, `StartBtnA`=거짓, `StartBtnB`=거짓, `StopBtnA`=거짓, `StopBtnB`=거짓, `CableA`=320, `CableB`=320, `HomeLimit`=400, `HomeLoad`=300, `MeasA`=50, `pre(OfferA)`=50, `pre(RoomA)`=50, `pre(RelayA)`=참, `pre(SessionA)`=참, `pre(RelayB)`=거짓, `pre(SessionB)`=참, `pre(CarB)`=Request, `pre(Both)`=참, `pre(JoinWait)`=1, `pre(OverCountA)`=0, `pre(HoldCountB)`=0, `pre(LongRestB)`=거짓) | `OfferA`=50, `OfferB`=50, `LampA`=Charging, `LampB`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S214 | 함께 쉬던 두 대의 여유가 돌아온 지 10초(남는 것 30A). 예약은 둘 다 계속 꺼져 있음. 두 차 모두 다 찬 적이 없음 → A만 먼저 붙고 B는 10초를 더 기다림 (`pre(YieldCountA)`=0, `pre(YieldCountB)`=0, `pre(WasFullA)`=거짓, `pre(WasFullB)`=거짓, `pre(SchedOnA)`=거짓, `pre(SchedOnB)`=거짓, `SchedOnA`=거짓, `SchedOnB`=거짓, `CarA`=Request, `CarB`=Request, `StartBtnA`=거짓, `StartBtnB`=거짓, `StopBtnA`=거짓, `StopBtnB`=거짓, `CableA`=320, `CableB`=320, `HomeLimit`=400, `HomeLoad`=100, `pre(CarA)`=Request, `pre(CarB)`=Request, `pre(SessionA)`=참, `pre(SessionB)`=참, `pre(RelayA)`=거짓, `pre(RelayB)`=거짓, `pre(PausedA)`=참, `pre(PausedB)`=참, `pre(HoldCountA)`=1, `pre(HoldCountB)`=1, `pre(LongRestA)`=거짓, `pre(LongRestB)`=거짓, `pre(Both)`=거짓) | `RelayA`=참, `RelayB`=거짓, `JoinWait`=100 | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S220 | 함께 쉬던 두 대의 여유가 돌아온 지 10초인데 남는 것이 10A. 예약은 둘 다 계속 꺼져 있음. 두 차 모두 다 찬 적이 없음 → A만 먼저 10A로 붙고 B는 10초를 더 기다림 (B가 붙기 1초 전에 A를 5A로 낮춤) (`pre(YieldCountA)`=0, `pre(YieldCountB)`=0, `pre(WasFullA)`=거짓, `pre(WasFullB)`=거짓, `pre(SchedOnA)`=거짓, `pre(SchedOnB)`=거짓, `SchedOnA`=거짓, `SchedOnB`=거짓, `CarA`=Request, `CarB`=Request, `StartBtnA`=거짓, `StartBtnB`=거짓, `StopBtnA`=거짓, `StopBtnB`=거짓, `CableA`=320, `CableB`=320, `HomeLimit`=400, `HomeLoad`=300, `pre(CarA)`=Request, `pre(CarB)`=Request, `pre(SessionA)`=참, `pre(SessionB)`=참, `pre(RelayA)`=거짓, `pre(RelayB)`=거짓, `pre(PausedA)`=참, `pre(PausedB)`=참, `pre(HoldCountA)`=1, `pre(HoldCountB)`=1, `pre(LongRestA)`=거짓, `pre(LongRestB)`=거짓, `pre(Both)`=거짓) | `RelayA`=참, `OfferA`=100, `RelayB`=거짓, `LampB`=Waiting, `JoinWait`=100 | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S221 | 남는 것이 10A라 둘이 5A씩 충전 중 B의 정지 버튼을 누름. 예약은 둘 다 계속 꺼져 있음 → A는 바로 6A가 되고 그 뒤 1초에 1A씩 10A까지 오름 (`pre(SchedOnA)`=거짓, `pre(SchedOnB)`=거짓, `SchedOnA`=거짓, `SchedOnB`=거짓, `CarA`=Request, `CarB`=Request, `StartBtnA`=거짓, `StartBtnB`=거짓, `StopBtnA`=거짓, `StopBtnB`=참, `CableA`=320, `CableB`=320, `HomeLimit`=400, `HomeLoad`=300, `MeasA`=50, `pre(OfferA)`=50, `pre(RoomA)`=50, `pre(RelayA)`=참, `pre(SessionA)`=참, `pre(RelayB)`=참, `pre(SessionB)`=참, `pre(CarB)`=Request, `pre(Both)`=참, `pre(JoinWait)`=0, `pre(OverCountA)`=0, `pre(HoldCountB)`=0, `pre(LongRestB)`=거짓, `pre(OfferB)`=50, `pre(RoomB)`=50) | `OfferA`=60, `RelayB`=거짓 | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S222 | 남는 것이 10A라 둘이 5A씩 충전 중 B의 차가 못 받고 준비 안 됨으로 바뀜. 예약은 둘 다 계속 꺼져 있음 → B의 충전은 끝나고 차가 꽂혀 있음 표시. A는 계속 충전 (`pre(SchedOnA)`=거짓, `pre(SchedOnB)`=거짓, `SchedOnA`=거짓, `SchedOnB`=거짓, `CarA`=Request, `CarB`=NotReady, `StartBtnA`=거짓, `StartBtnB`=거짓, `StopBtnA`=거짓, `StopBtnB`=거짓, `CableA`=320, `CableB`=320, `HomeLimit`=400, `HomeLoad`=300, `MeasA`=50, `pre(OfferA)`=50, `pre(RoomA)`=50, `pre(RelayA)`=참, `pre(SessionA)`=참, `pre(RelayB)`=참, `pre(SessionB)`=참, `pre(CarB)`=Request, `pre(Both)`=참, `pre(JoinWait)`=0, `pre(OverCountA)`=0, `pre(HoldCountB)`=0, `pre(LongRestB)`=거짓, `pre(OfferB)`=50, `pre(RoomB)`=50) | `SessionB`=거짓, `RelayB`=거짓, `LampB`=Plugged, `RelayA`=참 | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S223 | A가 30A로 충전 중이고 B는 5분 쉬는 중 2분째 (정지하지 않고 그대로 쉼). 예약은 둘 다 계속 꺼져 있음 → B는 남은 3분을 채우고 A는 30A로 계속 충전 (`pre(SchedOnA)`=거짓, `pre(SchedOnB)`=거짓, `SchedOnA`=거짓, `SchedOnB`=거짓, `CarA`=Request, `CarB`=Request, `StartBtnA`=거짓, `StartBtnB`=거짓, `StopBtnA`=거짓, `StopBtnB`=거짓, `CableA`=320, `CableB`=320, `HomeLimit`=400, `HomeLoad`=100, `pre(CarA)`=Request, `pre(CarB)`=Request, `pre(SessionA)`=참, `pre(SessionB)`=참, `pre(RelayA)`=참, `pre(RelayB)`=거짓, `pre(PausedA)`=거짓, `pre(PausedB)`=참, `pre(HoldCountA)`=0, `pre(HoldCountB)`=0, `pre(LongRestA)`=거짓, `pre(LongRestB)`=참, `pre(Both)`=거짓, `pre(RestAge1B)`=1199, `pre(OfferA)`=300, `pre(RoomA)`=300, `MeasA`=300, `pre(OverCountA)`=0) | `RelayB`=거짓, `LampB`=Waiting, `OfferA`=300 | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S224 | 남는 것이 8A라 둘이 4A씩 받은 지 5초가 넘었는데 A의 차가 6A를 써서 집 전체가 42A가 됨. 예약은 둘 다 계속 꺼져 있음 → A만 바로 끊기고 차가 꽂혀 있음 표시. B는 계속 충전 (`pre(SchedOnA)`=거짓, `pre(SchedOnB)`=거짓, `SchedOnA`=거짓, `SchedOnB`=거짓, `CarA`=Request, `CarB`=Request, `StartBtnA`=거짓, `StartBtnB`=거짓, `StopBtnA`=거짓, `StopBtnB`=거짓, `CableA`=320, `CableB`=320, `HomeLimit`=400, `HomeLoad`=320, `MeasA`=60, `pre(OfferA)`=40, `pre(RoomA)`=40, `pre(RelayA)`=참, `pre(SessionA)`=참, `pre(RelayB)`=참, `pre(SessionB)`=참, `pre(CarB)`=Request, `pre(Both)`=참, `pre(JoinWait)`=0, `pre(OverCountA)`=0, `pre(HoldCountB)`=0, `pre(LongRestB)`=거짓, `pre(OfferB)`=40, `pre(RoomB)`=40, `pre(DropAgeA)`=51, `MeasB`=40, `pre(OverCountB)`=0) | `SessionA`=거짓, `RelayA`=거짓, `LampA`=Plugged, `RelayB`=참 | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S225 | 남는 것이 8A라 A를 4A로 낮춘 지 1초인데 A의 차가 아직 6A를 써서 집 전체가 42A. 예약은 둘 다 계속 꺼져 있음 → 줄일 시간을 주느라 아직 끊지 않음 (낮춘 지 5초가 지나면 끊음) (`pre(SchedOnA)`=거짓, `pre(SchedOnB)`=거짓, `SchedOnA`=거짓, `SchedOnB`=거짓, `CarA`=Request, `CarB`=Request, `StartBtnA`=거짓, `StartBtnB`=거짓, `StopBtnA`=거짓, `StopBtnB`=거짓, `CableA`=320, `CableB`=320, `HomeLimit`=400, `HomeLoad`=320, `MeasA`=60, `pre(OfferA)`=40, `pre(RoomA)`=40, `pre(RelayA)`=참, `pre(SessionA)`=참, `pre(RelayB)`=참, `pre(SessionB)`=참, `pre(CarB)`=Request, `pre(Both)`=참, `pre(JoinWait)`=0, `pre(OverCountA)`=9, `pre(HoldCountB)`=0, `pre(LongRestB)`=거짓, `pre(OfferB)`=40, `pre(RoomB)`=40, `pre(DropAgeA)`=10, `MeasB`=40, `pre(OverCountB)`=0) | `RelayA`=참, `OfferA`=40, `RelayB`=참 | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S226 | 남는 것이 10A라 둘이 5A씩 충전 중 다른 제품이 꺼져 남는 것이 30A가 됨. 예약은 둘 다 계속 꺼져 있음 → 둘 다 5.1A가 되고 1초에 1A씩 15A까지 오름 (`pre(SchedOnA)`=거짓, `pre(SchedOnB)`=거짓, `SchedOnA`=거짓, `SchedOnB`=거짓, `CarA`=Request, `CarB`=Request, `StartBtnA`=거짓, `StartBtnB`=거짓, `StopBtnA`=거짓, `StopBtnB`=거짓, `CableA`=320, `CableB`=320, `HomeLimit`=400, `HomeLoad`=100, `MeasA`=50, `pre(OfferA)`=50, `pre(RoomA)`=50, `pre(RelayA)`=참, `pre(SessionA)`=참, `pre(RelayB)`=참, `pre(SessionB)`=참, `pre(CarB)`=Request, `pre(Both)`=참, `pre(JoinWait)`=0, `pre(OverCountA)`=0, `pre(HoldCountB)`=0, `pre(LongRestB)`=거짓, `pre(OfferB)`=50, `pre(RoomB)`=50, `MeasB`=50, `pre(OverCountB)`=0) | `OfferA`=51, `OfferB`=51 | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S227 | B에는 차가 없고 A가 혼자 20A로 충전한 지 오래됨. 집 한도 40A, 다른 제품 20A인데 A의 차가 갑자기 21.1A를 써서 집 전체가 41.1A. 예약은 둘 다 계속 꺼져 있음 → 바로 끊지 않고 과전류로 세기 시작 (`pre(SchedOnA)`=거짓, `pre(SchedOnB)`=거짓, `SchedOnA`=거짓, `SchedOnB`=거짓, `CarA`=Request, `CarB`=NoCar, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=320, `HomeLimit`=400, `HomeLoad`=200, `MeasA`=211, `MeasB`=0, `pre(OfferA)`=200, `pre(RoomA)`=200, `pre(RelayA)`=참, `pre(SessionA)`=참, `pre(OverCountA)`=0, `pre(DropAgeA)`=51, `pre(RelayB)`=거짓) | `OverCountA`=1, `RelayA`=참, `OfferA`=200 | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S228 | B에는 차가 없고 A가 혼자 20A로 충전 중. 집 한도 40A, 다른 제품 20A인데 A의 차가 21.1A를 쓴 지 5.1초째. 예약은 둘 다 계속 꺼져 있음 → 끊고 차가 꽂혀 있음 표시 (`SchedOnA`=거짓, `SchedOnB`=거짓, `CarA`=Request, `CarB`=NoCar, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=320, `HomeLimit`=400, `HomeLoad`=200, `MeasA`=211, `MeasB`=0, `pre(OfferA)`=200, `pre(RoomA)`=200, `pre(RelayA)`=참, `pre(SessionA)`=참, `pre(OverCountA)`=50, `pre(DropAgeA)`=51, `pre(RelayB)`=거짓) | `SessionA`=거짓, `RelayA`=거짓, `LampA`=Plugged | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S401 | 예약 23:00~06:00을 켜고 꽂아 둔 차(충전 요구 중, 케이블 16A). 시계가 22:59에서 23:00이 됨. 집 여유 60A(한도 100A, 다른 제품 40A), 길게 쉬는 중이 아님, B에는 차 없음, 버튼은 아무도 누르지 않음. 다가오는 예약을 정지 버튼으로 건너뛰기로 하지 않았음 → 바로 16A로 충전 (`pre(SchedSkipA)`=거짓, `SchedOnA`=참, `SchedBeginA`=1380, `SchedEndA`=360, `Clock`=1380, `CarA`=Request, `CableA`=160, `HomeLimit`=1000, `HomeLoad`=400, `StartBtnA`=거짓, `StopBtnA`=거짓, `CarB`=NoCar, `pre(SchedSeenA)`=거짓, `pre(SessionA)`=거짓, `pre(RelayA)`=거짓, `pre(LongRestA)`=거짓) | `RelayA`=참, `OfferA`=160, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S402 | 예약 23:00~06:00으로 16A 충전 중 시계가 05:59에서 06:00이 됨. 차는 아직 다 차지 않고 충전을 요구함. 버튼은 누르지 않음 → 바로 끊기고, 표시등은 다음 예약을 기다리는 중 (`pre(SchedSeenA)`=참, `StopBtnA`=거짓, `SchedOnA`=참, `SchedBeginA`=1380, `SchedEndA`=360, `Clock`=360, `CarA`=Request, `pre(SessionA)`=참, `pre(RelayA)`=참, `pre(OfferA)`=160) | `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S403 | 예약 23:00~06:00을 켜 둔 커넥터에서 낮 12:00에 시작 버튼을 새로 누름. 차는 충전을 요구함. 다가오는 예약을 정지 버튼으로 건너뛰기로 하지 않았음 → 충전하지 않고 기다리는 중 표시 (`pre(SchedSkipA)`=거짓, `SchedOnA`=참, `SchedBeginA`=1380, `SchedEndA`=360, `Clock`=720, `CarA`=Request, `StartBtnA`=참, `StopBtnA`=거짓, `pre(StartHeldA)`=거짓) | `SessionA`=거짓, `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S404 | 예약 23:00~06:00. 23:00에 다른 제품이 많이 써서 남는 전기가 5.9A뿐임(한도 40.0A, 다른 제품 34.1A). 차는 충전을 요구함. 버튼은 누르지 않음. 다가오는 예약을 정지 버튼으로 건너뛰기로 하지 않았음 → 충전하지 못하고 기다리는 중 표시. 여유가 돌아올 때까지 10분을 넘겨도 기다림 (`pre(SchedSkipA)`=거짓, `SchedOnA`=참, `SchedBeginA`=1380, `SchedEndA`=360, `Clock`=1380, `CarA`=Request, `HomeLimit`=400, `HomeLoad`=341, `StartBtnA`=거짓, `StopBtnA`=거짓, `pre(SchedSeenA)`=거짓, `pre(SessionA)`=거짓, `pre(RelayA)`=거짓) | `SessionA`=참, `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S405 | 예약 23:00~06:00으로 충전하던 차를 정지 버튼으로 끊었음. 버튼을 뗀 새벽 1:00에 차가 계속 충전을 요구함. 시작 버튼은 누르지 않음 → 저절로 다시 충전하지 않고 차가 꽂혀 있음 표시 (`SchedOnA`=참, `SchedBeginA`=1380, `SchedEndA`=360, `Clock`=60, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `pre(StopBtnA)`=참, `pre(SchedSeenA)`=참, `pre(SessionA)`=거짓, `pre(RelayA)`=거짓) | `SessionA`=거짓, `RelayA`=거짓, `OfferA`=0, `LampA`=Plugged | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S406 | 예약 23:00~06:00으로 충전 중이던 새벽 3:00에 차가 잠깐 준비 안 됨이 됨. 시작 버튼은 누르지 않음 → 그 충전은 끝나고 차가 꽂혀 있음 표시. 차가 다시 요구해도 시작 버튼을 눌러야 함 (`SchedOnA`=참, `SchedBeginA`=1380, `SchedEndA`=360, `Clock`=180, `CarA`=NotReady, `StartBtnA`=거짓, `pre(SchedSeenA)`=참, `pre(SessionA)`=참, `pre(RelayA)`=참) | `SessionA`=거짓, `SchedSeenA`=참, `RelayA`=거짓, `LampA`=Plugged | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S407 | 예약 23:00~06:00인데 새벽 1:00에 정전 뒤 전원이 막 들어온 첫 순간. 차가 충전을 요구함. 집 여유 60A(한도 100A, 다른 제품 40A, 센서 정상), 케이블 16A, B에는 차 없음, 버튼은 누르지 않음 → 버튼 없이 바로 16A로 충전 (`pre(SchedSkipA)`=거짓, `SchedOnA`=참, `SchedBeginA`=1380, `SchedEndA`=360, `Clock`=60, `CarA`=Request, `CableA`=160, `HomeLimit`=1000, `HomeLoad`=400, `StartBtnA`=거짓, `StopBtnA`=거짓, `CarB`=NoCar, `pre(SchedSeenA)`=거짓, `pre(SessionA)`=거짓, `pre(RelayA)`=거짓, `pre(LongRestA)`=거짓, `pre(BadCount)`=601) | `RelayA`=참, `OfferA`=160, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S408 | 예약으로 새벽 1:00에 충전하던 중 예약을 끔. 시작 버튼은 누르지 않고 차는 계속 충전을 요구함 → 바로 끊기고 차가 꽂혀 있음 표시 (`SchedOnA`=거짓, `pre(SchedOnA)`=참, `CarA`=Request, `StartBtnA`=거짓, `pre(SessionA)`=참, `pre(RelayA)`=참) | `SessionA`=거짓, `RelayA`=거짓, `OfferA`=0, `LampA`=Plugged | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S409 | A와 B에 모두 23:00~06:00 예약을 켜고 꽂아 둠. 두 차 모두 충전을 요구하고 케이블은 32A, 한도 40.0A, 다른 제품 10.0A, 길게 쉬는 중이 아니고 버튼은 누르지 않음. 23:00이 됨. 다가오는 예약을 정지 버튼으로 건너뛰기로 하지 않았음 → A만 바로 30A로 충전, B는 30초를 세며 기다리는 중 표시 (`pre(SchedSkipA)`=거짓, `pre(SchedSkipB)`=거짓, `SchedOnA`=참, `SchedBeginA`=1380, `SchedEndA`=360, `SchedOnB`=참, `SchedBeginB`=1380, `SchedEndB`=360, `Clock`=1380, `CarA`=Request, `CarB`=Request, `CableA`=320, `CableB`=320, `HomeLimit`=400, `HomeLoad`=100, `StartBtnA`=거짓, `StopBtnA`=거짓, `StartBtnB`=거짓, `StopBtnB`=거짓, `pre(SchedSeenA)`=거짓, `pre(SchedSeenB)`=거짓, `pre(SessionA)`=거짓, `pre(SessionB)`=거짓, `pre(RelayA)`=거짓, `pre(RelayB)`=거짓, `pre(LongRestA)`=거짓, `pre(LongRestB)`=거짓, `pre(Both)`=거짓, `pre(YieldCountA)`=0, `pre(YieldCountB)`=0) | `RelayA`=참, `OfferA`=300, `LampA`=Charging, `RelayB`=거짓, `LampB`=Waiting, `JoinWait`=300 | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S410 | 다 찼던 A의 차가 다시 충전을 요구하는 채 A의 예약 시각 23:00이 됨. B는 예약 없이 30A로 충전 중(한도 40.0A, 다른 제품 10.0A, 케이블 32A)이고 계속 요구하며 내준 만큼만 씀. A와 B의 버튼은 누르지 않음. 다가오는 예약을 정지 버튼으로 건너뛰기로 하지 않았음 → B는 30A로 계속 충전하고 A는 10분을 양보하며 기다리는 중 표시 (`pre(SchedSkipA)`=거짓, `SchedOnA`=참, `SchedBeginA`=1380, `SchedEndA`=360, `Clock`=1380, `SchedOnB`=거짓, `pre(SchedOnB)`=거짓, `CarA`=Request, `CarB`=Request, `CableB`=320, `HomeLimit`=400, `HomeLoad`=100, `MeasB`=300, `StartBtnA`=거짓, `StopBtnA`=거짓, `StartBtnB`=거짓, `StopBtnB`=거짓, `pre(WasFullA)`=참, `pre(SchedSeenA)`=거짓, `pre(SessionA)`=거짓, `pre(RelayA)`=거짓, `pre(SessionB)`=참, `pre(RelayB)`=참, `pre(OfferB)`=300, `pre(RoomB)`=300, `pre(HoldCountB)`=0, `pre(LongRestB)`=거짓, `pre(YieldCountB)`=0, `pre(CarB)`=Request) | `SessionA`=참, `RelayA`=거짓, `LampA`=Waiting, `YieldCountA`=5990, `RelayB`=참, `OfferB`=300, `LampB`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S411 | 예약 23:00~06:00을 켜고 꽂아 둔 차가 기다리는 저녁 22:00에 정지 버튼을 새로 누름 → 오늘 밤 한 번을 건너뛰기로 하고 표시등이 차가 꽂혀 있음으로 바뀜 (`SchedOnA`=참, `SchedBeginA`=1380, `SchedEndA`=360, `CarA`=Request, `Clock`=1320, `StopBtnA`=참, `pre(StopHeldA)`=거짓) | `SchedSkipA`=참, `RelayA`=거짓, `LampA`=Plugged | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S412 | 저녁에 정지 버튼으로 건너뛰기로 한 차의 예약 시각 23:00이 됨. 신청은 없고 버튼은 누르지 않음 → 충전하지 않고 차가 꽂혀 있음 표시 (`SchedOnA`=참, `SchedBeginA`=1380, `SchedEndA`=360, `CarA`=Request, `Clock`=1380, `StartBtnA`=거짓, `StopBtnA`=거짓, `pre(SchedSkipA)`=참, `pre(SchedSeenA)`=거짓, `pre(SessionA)`=거짓) | `SchedSkipA`=참, `SessionA`=거짓, `RelayA`=거짓, `LampA`=Plugged | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S413 | 건너뛴 예약 시간이 끝나 06:00이 됨. 차는 꽂힌 채 충전을 요구하고 버튼은 누르지 않음 → 건너뛰기가 풀리고 표시등이 다시 기다리는 중 (오늘 밤 23:00에는 저절로 충전) (`SchedOnA`=참, `SchedBeginA`=1380, `SchedEndA`=360, `CarA`=Request, `Clock`=360, `StopBtnA`=거짓, `pre(SchedSkipA)`=참, `pre(SchedSeenA)`=참) | `SchedSkipA`=거짓, `RelayA`=거짓, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |
| EVC-CON-S414 | 건너뛰기로 한 뒤 22:30에 시작 버튼을 새로 누름. 차는 충전을 요구함 → 무시함. 오늘 밤은 그대로 건너뛰고 차가 꽂혀 있음 표시 (`SchedOnA`=참, `SchedBeginA`=1380, `SchedEndA`=360, `CarA`=Request, `Clock`=1350, `StartBtnA`=참, `StopBtnA`=거짓, `pre(StartHeldA)`=거짓, `pre(SchedSkipA)`=참, `pre(SchedSeenA)`=거짓) | `SchedSkipA`=참, `SessionA`=거짓, `RelayA`=거짓, `LampA`=Plugged | 승인 · 담당자 · 2026-12-26 |

사람이 보지 않고 자동 보관한 상황 114개는 `situations/EVC-CON.yaml`에 있습니다. 결과가 바뀌면 빌드가 알려 줍니다.

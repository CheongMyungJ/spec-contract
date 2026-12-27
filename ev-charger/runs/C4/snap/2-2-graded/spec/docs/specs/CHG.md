<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# CHG 커넥터 하나의 충전 제어



상태: active · 요구사항 36개 · 계약이 있는 요구사항 34개

## 요구사항

### CHG-001 시작 버튼으로 시작 요청 받기

**If** `Blocked`가 아니고 `StartPress`이면, 충전 제어기는 `Request`를 참으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 차가 꽂힌 상태에서 사람이 시작 버튼을 눌러야 충전이 시작된다. 차가 아직 준비되지 않았으면 요청을 기억해 두고 60초까지 기다린다. 집의 여유가 모자라도 요청을 받아 두고, 여유가 생기면 충전한다
- **검증:** 시험: 차가 꽂혀 있고(1 또는 2) 정지 버튼이 눌리지 않은 상태에서 시작 버튼을 0에서 1로 바꾼 그 호출, 또는 시작 버튼을 누른 채 정지 버튼으로 충전을 끊었다가 정지 버튼만 뗀 그 호출에서, 차가 2이고 집의 여유가 6A 이상이면 relay_a가 1이고, 차가 2인데 여유가 6A보다 적거나 차가 1이면 relay_a가 0이고 lamp_a가 4이다
- **출처:** REQ-1-2, REQ-1-A7, REQ-1-A8, REQ-1-A10, REQ-1-A18, REQ-1-A21, REQ-1-A28, REQ-1-A29, REQ-1-A32, REQ-1-A5, REQ-1-A6, REQ-1-A9, REQ-1-A16, REQ-1-A25, REQ-2-6, REQ-2-A15, REQ-2-A6, REQ-2-A32

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `StartPress and not Blocked` | `Request` | 조건부 증명 |

### CHG-002 시작 요청 유지

**While** `Blocked`, `StartPress`, `Withdrawn`, `WaitOver`가 모두 아닌 동안, 충전 제어기는 `Request`를 직전 주기의 값 그대로 두어야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 버튼에서 손을 떼도 충전이 이어져야 하고, 누르지 않았는데 시작되면 안 된다. 기다리는 동안 차가 요구하면 바로 시작한다. 집의 여유가 모자라 쉬는 동안에도 요청이 남아 있어야 여유가 생겼을 때 저절로 이어진다
- **검증:** 시험: 충전 중 시작 버튼을 떼도 relay_a가 1로 남는다. 차가 1일 때 시작 버튼을 눌렀다 떼고 30초 뒤 차가 2가 되면 그 호출에서 relay_a가 1이다(집의 여유는 6A 이상). 여유가 모자라 1시간을 쉬어도 lamp_a가 4로 남는다
- **출처:** REQ-1-2, REQ-1-A29, REQ-1-A38, REQ-1-A5, REQ-1-A6, REQ-1-A7, REQ-1-A9, REQ-1-A10, REQ-1-A11, REQ-1-A16, REQ-1-A18, REQ-1-A25, REQ-1-A28, REQ-2-4, REQ-2-5, REQ-2-6, REQ-2-A5, REQ-2-A9, REQ-2-A15, REQ-2-A27, REQ-2-A6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not StartPress and not Blocked and not Withdrawn and not WaitOver` | `Request == pre(Request)` | 조건부 증명 |

### CHG-003 정지 버튼으로 시작 요청 지우기

**While** `StopBtn`이 참인 동안, 충전 제어기는 `Request`를 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 누가 눌렀는지, 어떤 상태인지, 시작 버튼도 함께 눌렸는지와 관계없이 끊는다. 요청이 지워지면 CHG-007에 따라 같은 주기에 릴레이가 떨어진다. 정지 버튼을 뗀 뒤에는 CHG-001의 시작이 있어야만 다시 붙는다
- **검증:** 시험: 충전 중 stop_btn_a가 1인 모든 호출에서 relay_a와 offer_a_da가 0이다. 시작 버튼을 누르지 않은 채 정지 버튼을 떼면 0으로 남는다. 정지 버튼을 누르고 있는 동안 처음 누른 시작 버튼은 정지 버튼을 떼도 충전을 시작하지 않는다
- **출처:** REQ-1-4, REQ-1-A7, REQ-1-A18, REQ-1-A28

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `StopBtn` | `not Request` | 조건부 증명 |

### CHG-004 다 차면 시작 요청 지우기

**While** `Car`가 `Full`인 동안, 충전 제어기는 `Request`를 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 다 찬 차에는 전기를 끊는다. 요청이 지워지면 CHG-007에 따라 같은 주기에 릴레이가 떨어진다
- **검증:** 시험: 충전 중 car_a가 3이 된 그 호출에서 relay_a가 0이고, 이어서 car_a가 2가 되어도 relay_a가 0으로 남는다
- **출처:** REQ-1-3, REQ-1-A10, REQ-1-A27, REQ-1-A28

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Car == 'Full'` | `not Request` | 조건부 증명 |

### CHG-005 차가 없으면 시작 요청 지우기

**While** `Car`가 `NoCar`인 동안, 충전 제어기는 `Request`를 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 차가 빠진 커넥터에 전기가 통하면 사람이 감전될 수 있다. 다음에 꽂은 차가 누르지도 않았는데 충전을 시작하는 것도 막는다
- **검증:** 시험: 충전 중 car_a가 0이 된 그 호출에서 relay_a가 0이고, 다시 car_a가 2가 되어도 시작 버튼을 새로 누르기 전에는 relay_a가 0이다
- **출처:** REQ-1-2, REQ-1-A9, REQ-1-A28

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Car == 'NoCar'` | `not Request` | 조건부 증명 |

### CHG-006 과전류가 이어지면 시작 요청 지우기

**If** `OverTrip`이면, 충전 제어기는 `Request`를 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 이상 상황
- **근거:** 차가 내준 전류를 지키지 않으면 알려 주는 것만으로는 케이블을 지킬 수 없다. 끊어야 한다. 저절로 다시 시도하지 않고 시작 버튼을 다시 눌러야 충전한다. 집의 여유가 줄어 내준 전류를 줄였는데 차가 따르지 않은 경우도 같다
- **검증:** 시험: 집의 여유가 넉넉하고 offer_a_da 160으로 충전 중일 때 meas_a_da를 171로 두면 그 50번째 호출까지 relay_a가 1이고 51번째 호출에서 0이 된다. 그 뒤 시작 버튼을 새로 누르기 전에는 0으로 남는다
- **출처:** REQ-1-A1, REQ-1-A2, REQ-1-A11, REQ-1-A23, REQ-1-A38, REQ-2-2, REQ-2-A1, REQ-2-A2, REQ-2-A6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `OverTrip` | `not Request` | 조건부 증명 |

### CHG-024 차가 요구를 거두면 시작 요청 지우기

**If** `Withdrawn`이면, 충전 제어기는 `Request`를 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 충전 중 차가 요구를 거두면 그 충전은 끝이다. 차가 다시 요구해도 시작 버튼을 다시 눌러야 하므로 릴레이가 차를 따라 붙었다 떨어지지 않는다. 집의 여유가 모자라 쉬는 동안(직전 주기의 Relay가 거짓)에 거둔 것은 해당하지 않아 요청이 남는다
- **검증:** 시험: 충전 중 car_a를 2, 1, 2로 바꾸면 relay_a가 1, 0, 0이고 lamp_a가 2, 1, 1이다. 그 뒤 시작 버튼을 새로 누르면 다시 충전한다. 여유가 모자라 쉬는 중에 car_a를 2, 1, 2로 바꾸면 lamp_a가 4, 4, 4이고 여유가 10초 이어지면 충전한다
- **출처:** REQ-1-A5, REQ-1-A16, REQ-1-A24, REQ-1-A25, REQ-2-A5, REQ-2-A27

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Withdrawn` | `not Request` | 조건부 증명 |

### CHG-025 60초가 지나면 시작 요청 지우기

**If** `WaitOver`이면, 충전 제어기는 `Request`를 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 오래전에 누른 시작 때문에 아무도 모르게 충전이 시작되지 않게 한다. 같은 주기에 차가 요구해도 시작하지 않는다
- **검증:** 시험: 차가 1일 때 시작 버튼을 눌렀다 떼면, 누른 호출에서 600번째 뒤(60.0초) 호출까지 lamp_a가 4이고 601번째 뒤 호출부터 1이다. 600번째 뒤 호출에서 차가 2가 되고 집의 여유가 6A 이상이면 충전하고, 601번째 뒤 호출에서 처음 2가 되면 충전하지 않는다
- **출처:** REQ-1-A29, REQ-1-A38, REQ-2-A33

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `WaitOver` | `not Request` | 조건부 증명 |

### CHG-023 커넥터 수

충전 제어기는 커넥터 A 하나만 다뤄야 한다

- **분류:** 제약 · 필수 · EARS 상시
- **근거:** 먼저 커넥터 하나로 만든다. 모든 신호는 이름이 _a나 _a_da로 끝나는 controller.h의 입출력이나 집 전체의 입력(home_limit_da, home_load_da) 하나씩에 대응한다
- **검증:** 검사: controller.h의 입력 7개와 출력 3개만 쓴다
- **출처:** REQ-1-1

**계약 없음 (증명 대상 아님):** 제품의 범위를 정하는 문장이라 신호 사이의 식으로 쓸 것이 없다

### CHG-007 릴레이

충전 제어기는 `Request`가 참이고 `Car`가 `Wants`이며 `PowerOk`이면 `Relay`를 참으로, 아니면 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상시
- **근거:** 사람이 시작했고 차가 전기를 요구하며 집의 여유가 6A 이상일 때만 전기가 통하고, 하나라도 아니게 되면 같은 주기에 끊긴다
- **검증:** 시험: relay_a가 1인 모든 호출에서 car_a가 2이고 stop_btn_a가 0이며, home_limit_da에서 마지막 정상 home_load_da를 뺀 값이 60 이상이다. 충전 중 여유가 60에서 59가 된 그 호출에서 relay_a와 offer_a_da가 0이고 lamp_a가 4이다. 여유가 다시 60 이상이 되어 이어지면 버튼을 누르지 않아도 100번째 호출에서 relay_a가 1이 된다. 충전 중 home_load_da가 -1이나 1001이 되면 600번째 호출까지 계속 충전하고 601번째 호출에서 relay_a가 0, lamp_a가 4가 된다
- **출처:** REQ-1-2, REQ-1-3, REQ-1-4, REQ-1-A16, REQ-1-A24, REQ-1-A27, REQ-1-A28, REQ-1-A38, REQ-1-A9, REQ-1-A18, REQ-1-A21, REQ-1-A29, REQ-2-2, REQ-2-4, REQ-2-5, REQ-2-6, REQ-2-A3, REQ-2-A4, REQ-2-A5, REQ-2-A7, REQ-2-A14, REQ-2-A15, REQ-2-A19, REQ-2-A24, REQ-2-A25, REQ-2-A28, REQ-2-A23, REQ-2-A31, REQ-2-A32, REQ-2-A35

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `Relay == (Request and Car == 'Wants' and PowerOk)` | 조건부 증명 |

### CHG-008 충전 중 알려 주는 전류

**While** `Relay`가 참인 동안, 충전 제어기는 `Offer`를 이번 주기의 `Cable`과 `Room` 가운데 작은 값과 같게 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 케이블이 버티는 값과 집 한도를 넘지 않으면서 가장 빨리 충전한다. 집에서 다른 것을 많이 쓰면 줄이고 덜 쓰면 다시 올린다
- **검증:** 시험: relay_a가 1이면 offer_a_da가 그 호출의 cable_a_da와 (home_limit_da - home_load_da) 가운데 작은 값과 같다. 여유가 넉넉할 때 cable_a_da 60, 160, 320에서, cable_a_da 160일 때 여유 60, 159, 160, 161에서 확인한다. home_load_da가 이상한 동안에는 마지막 정상값으로 견준다
- **출처:** REQ-1-5, REQ-1-A28, REQ-2-2, REQ-2-3, REQ-2-4, REQ-2-A3, REQ-2-A19, REQ-2-A24, REQ-2-A25, REQ-2-A28, REQ-2-A35

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Relay` | `Offer == min(Cable, Room)` | 조건부 증명 |

### CHG-009 끊겨 있을 때 알려 주는 전류

**While** `Relay`가 거짓인 동안, 충전 제어기는 `Offer`를 0으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 전기가 끊긴 동안 차에 전류를 써도 된다고 알리지 않는다
- **검증:** 시험: relay_a가 0인 모든 호출에서 offer_a_da가 0이다
- **출처:** REQ-1-3, REQ-1-4, REQ-1-A4, REQ-1-A24, REQ-2-5, REQ-2-A7, REQ-2-A14

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not Relay` | `Offer == 0` | 조건부 증명 |

### CHG-010 최소 전류

**While** `Relay`가 참인 동안, 충전 제어기는 `Offer`를 60 dA(6A) 이상으로 해야 한다

- **분류:** 제약 · 필수 · EARS 상태
- **근거:** 차들이 6A 밑으로는 제대로 충전하지 못한다. 전류를 정하는 규칙이 나중에 바뀌어도 지켜야 하는 한계이다
- **검증:** 시험: relay_a가 1인 모든 호출에서 offer_a_da가 60 이상이다
- **출처:** REQ-1-6, REQ-2-4, REQ-2-A19

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Relay` | `Offer >= 60` | 조건부 증명 |

### CHG-032 집 전체 한도

**While** `Relay`가 참인 동안, 충전 제어기는 `Offer`를 이번 주기의 `Room` 이하로 해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 차에 내준 전류와 집의 다른 전류를 합쳐 집 한도를 넘지 않게 한다. 전류를 정하는 규칙이 나중에 바뀌어도 지켜야 하는 한계이다. 차가 실제로 쓰는 전류가 내준 전류보다 많은 것은 CHG-012가 다룬다
- **검증:** 시험: relay_a가 1인 모든 호출에서 offer_a_da + home_load_da가 home_limit_da 이하이다(home_load_da가 이상하면 마지막 정상값으로 견준다)
- **출처:** REQ-2-2, REQ-2-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Relay` | `Offer <= Room` | 조건부 증명 |

### CHG-033 쉬는 중 기록

충전 제어기는 `Request`가 참이고 `Relay`가 거짓이며, `Car`가 `Wants`이거나 직전 주기의 `Resting`이 참이면 `Resting`을 참으로, 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 집의 여유가 모자라 쉬는 것과 차가 준비되기를 기다리는 것을 가려낸다. 쉬는 데에는 60초 제한이 없고, 여유가 돌아오면 저절로 이어서 충전한다. 처음 시작할 때 모자라도 같다. 쉬는 동안 차가 준비 안 됨으로 바뀌어도 계속 쉬는 것이므로 요청이 시간 제한 없이 남는다. 차가 빠지거나 다 차거나 정지 버튼을 누르면 Request가 거짓이 되어 끝난다
- **검증:** 시험: 여유가 59일 때 시작 버튼을 누르면 relay_a가 0이고 lamp_a가 4이다. 10분이 지나 여유가 60이 되어 이어지면 버튼을 누르지 않아도 100번째 호출에서 충전이 시작된다. 쉬는 동안 car_a가 1로 바뀌어 10분이 지나도 lamp_a가 4이고, 여유가 60 이상으로 10초 넘게 이어진 뒤 car_a가 2가 되면 그 호출에서 충전이 시작된다
- **출처:** REQ-2-5, REQ-2-6, REQ-2-A5, REQ-2-A9, REQ-2-A15, REQ-2-A27, REQ-2-A31, REQ-2-A33, REQ-2-A35

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `Resting == (Request and not Relay and (Car == 'Wants' or pre(Resting)))` | 조건부 증명 |

### CHG-034 돌아온 여유가 이어진 주기 세기

**While** 직전 주기의 `Resting`이 참이고 `HomeOk`이며 `RoomOk`인 동안, 충전 제어기는 `RoomCount`를 직전 주기의 값에 1을 더한 값과 100 가운데 작은 값으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 여유가 6A 언저리에서 오르내릴 때 릴레이가 0.1초마다 붙었다 떨어지면 릴레이와 차가 상한다. 그래서 여유가 10초 이어진 뒤에 다시 붙인다
- **검증:** 시험: 쉬는 중 여유가 60 이상으로 99번 이어지면 relay_a가 0이고 100번째 호출에서 1이다. 99번 이어지다 한 번 59가 되면 처음부터 다시 센다
- **출처:** REQ-2-5, REQ-2-3, REQ-2-A3, REQ-2-A4, REQ-2-A13, REQ-2-A23, REQ-2-A24, REQ-2-A31, REQ-2-A35

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(Resting) and HomeOk and RoomOk` | `RoomCount == min(pre(RoomCount) + 1, 100)` | 조건부 증명 |

### CHG-035 돌아온 여유가 이어진 주기 지우기

**If** 직전 주기의 `Resting`이 거짓이거나, `HomeOk`가 아니거나, `RoomOk`가 아니면, 충전 제어기는 `RoomCount`를 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 여유가 다시 모자라면 처음부터 다시 센다. 쉬던 것이 아니면 셀 것이 없다
- **검증:** 시험: CHG-034의 시험으로 확인한다. 쉬는 중 여유 60 이상이 50번 이어지다 home_load_da가 한 번 -1이 되면, 그 뒤 정상값과 여유가 100번 이어진 호출에서 relay_a가 1이다
- **출처:** REQ-2-5, REQ-2-A4, REQ-2-A13, REQ-2-A31

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not pre(Resting) or not HomeOk or not RoomOk` | `RoomCount == 0` | 조건부 증명 |

### CHG-036 집 전류의 마지막 정상값

충전 제어기는 `HomeOk`이면 `LastLoad`를 이번 주기의 `HomeLoad`와 같게, 아니면 직전 주기의 `LastLoad` 그대로 두어야 한다

- **분류:** 안전 · 필수 · EARS 상시
- **근거:** 센서가 잠깐 이상해도 마지막으로 제대로 잰 값으로 여유를 구해 충전을 이어 간다
- **검증:** 시험: home_limit_da 300, 케이블 160, home_load_da 200으로 충전 중 home_load_da가 -1, 1001, 2147483647, -2147483648이 되어도 offer_a_da가 100이다. 이상한 동안 home_limit_da가 280이 되면 offer_a_da가 80이다
- **출처:** REQ-2-A3, REQ-2-A25, REQ-2-A32

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `LastLoad == (HomeLoad if HomeOk else pre(LastLoad))` | 조건부 증명 |

### CHG-037 집 전류 센서가 이상한 주기 세기

충전 제어기는 `HomeOk`이면 `BadCount`를 0으로, 아니면 직전 주기의 값에 1을 더한 값과 601 가운데 작은 값으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상시
- **근거:** 마지막 정상값은 오래되면 믿을 수 없다. 정상값 없이 60초를 넘기면 여유가 없는 것으로 보고 쉰다. 정상값이 돌아오면 여유가 6A 이상으로 10초 이어진 뒤 저절로 잇는다
- **검증:** 시험: 충전 중 home_load_da가 -1로 600번 이어져도 relay_a가 1이고 601번째 호출에서 relay_a가 0, lamp_a가 4이다. 그 뒤 정상값(여유 60 이상)이 99번 이어지면 0이고 100번째 호출에서 1이다. ctrl_init 뒤 정상값을 받은 적이 없으면 시작 버튼을 눌러도 relay_a가 0, lamp_a가 4이다
- **출처:** REQ-2-A3, REQ-2-A25, REQ-2-A31, REQ-2-A32

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `BadCount == (0 if HomeOk else min(pre(BadCount) + 1, 601))` | 조건부 증명 |

### CHG-011 시작 버튼 기억

충전 제어기는 `StartSeen`을 이번 주기의 `StartBtn`과 같게 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 다음 주기에 시작 버튼이 새로 눌렸는지 가려낸다. 계속 누르고 있거나 끼인 버튼, 정지 버튼을 누르고 있는 동안 처음 누른 버튼은 새로 누른 것이 되지 않는다
- **검증:** 시험: ctrl_init 뒤 첫 호출부터 시작 버튼만 계속 1이면 충전이 시작되지 않고, 뗐다가 다시 누르면 시작된다
- **출처:** REQ-1-2, REQ-1-A7, REQ-1-A8, REQ-1-A32, REQ-1-A6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `StartSeen == StartBtn` | 증명됨 |

### CHG-031 정지로 충전을 끊을 때 시작을 누르고 있던 것 기억

충전 제어기는 `StopBtn`과 `StartBtn`이 모두 참이고 `Car`가 `NoCar`도 `Full`도 아니며, `StopCut`이거나 직전 주기의 `HeldStart`가 참이면 `HeldStart`를 참으로, 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 시작 버튼을 누른 채 정지 버튼으로 충전을 끊었으면, 정지 버튼을 떼는 순간 다시 시작하기 위해서이다. 과전류, 차의 멈춤, 60초 경과로 이미 끝난 뒤이거나 전원을 켤 때부터 눌려 있었으면 해당하지 않는다. 두 버튼을 누르고 있는 사이 시작 버튼을 떼거나 차가 빠지거나 다 차도 시작 버튼을 새로 눌러야 한다
- **검증:** 시험: 충전 중 시작 버튼을 누른 채 정지 버튼을 눌렀다 떼면 뗀 그 호출에서 relay_a가 1이다(집의 여유가 6A 이상일 때). 다음 경우에는 시작 버튼이 계속 눌려 있어도 정지 버튼을 뗄 때 relay_a가 0이다: 과전류로 끊긴 뒤, 차가 2에서 1로 바뀌어 끝난 뒤, 60초가 지나 취소된 뒤, 기다리거나 쉬던 중에 정지를 누른 경우, 정지 버튼을 먼저 누르고 시작 버튼을 누른 경우, 두 버튼을 누르고 있는 동안 car_a가 2, 0, 2로 바뀐 경우, 전원을 켤 때부터 두 버튼이 눌려 있던 경우
- **출처:** REQ-1-A7, REQ-1-A8, REQ-1-A9, REQ-1-A18, REQ-1-A21, REQ-1-A32, REQ-1-A35, REQ-1-A36

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `HeldStart == (StopBtn and StartBtn and Car not in {'NoCar','Full'} and (StopCut or pre(HeldStart)))` | 조건부 증명 |

### CHG-012 과전류 주기 세기

**If** 직전 주기의 `Relay`가 참이고 `Meas`가 직전 주기의 `Offer`보다 10 dA(1.0A) 넘게 많으면, 충전 제어기는 `OverCount`를 직전 주기의 값에 1을 더한 값과 51 가운데 작은 값으로 해야 한다

- **분류:** 안전 · 필수 · EARS 이상 상황
- **근거:** 차에 내준 전류보다 많이 쓰는 상태가 5초를 넘겨 이어지는지 센다. 측정값이 잠깐 튀거나 차가 전류를 맞추는 동안의 순간 초과로는 끊지 않는다. 얼마나 많이 넘었는지는 따지지 않는다. 집 한도를 넘었는지는 따로 세지 않는다. 집의 여유가 줄면 내준 전류도 같은 주기에 줄므로, 차가 따라 줄이지 않으면 여기서 걸린다
- **검증:** 시험: offer_a_da 160으로 충전 중일 때 meas_a_da가 170이면 계속 충전한다. 171이 50주기 이어지다 한 주기 170이 되고 다시 50주기 이어져도 끊기지 않는다. 400이어도 51번째 호출에서 끊긴다. home_limit_da 300, home_load_da 200, 케이블 160으로 충전 중(offer_a_da 100)일 때 meas_a_da가 110이면 계속 충전하고, 111이면 50번째 호출까지 충전하고 51번째 호출에서 끊긴다
- **출처:** REQ-1-5, REQ-1-A1, REQ-1-A2, REQ-1-A3, REQ-1-A15, REQ-1-A23, REQ-1-A28, REQ-1-A38, REQ-2-2, REQ-2-A1, REQ-2-A2, REQ-2-A10, REQ-2-A11, REQ-2-A26

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(Relay) and Meas > pre(Offer) + 10` | `OverCount == min(pre(OverCount) + 1, 51)` | 조건부 증명 |

### CHG-013 과전류 주기 지우기

**If** 직전 주기의 `Relay`가 거짓이거나 `Meas`가 직전 주기의 `Offer`에 10 dA(1.0A)를 더한 값 이하이면, 충전 제어기는 `OverCount`를 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 연속으로 넘은 것만 센다. 전기가 끊겨 있던 동안의 측정값은 세지 않는다
- **검증:** 시험: 과전류로 끊긴 뒤 시작 버튼을 새로 누르면 다시 충전이 시작되고, 과전류가 이어지면 다시 5초를 넘긴 뒤에 끊긴다
- **출처:** REQ-1-5, REQ-1-A2, REQ-1-A3, REQ-1-A28, REQ-2-2, REQ-2-A1, REQ-2-A2, REQ-2-A10, REQ-2-A11, REQ-2-A12, REQ-2-A26

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not pre(Relay) or Meas <= pre(Offer) + 10` | `OverCount == 0` | 조건부 증명 |

### CHG-026 기다린 주기 세기

**While** 직전 주기의 `Request`가 참이고 직전 주기의 `Relay`와 `Resting`이 모두 거짓이며 `StartPress`가 아닌 동안, 충전 제어기는 `WaitCount`를 직전 주기의 값에 1을 더한 값과 601 가운데 작은 값으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 시작을 받은 주기를 0으로 두고 그 뒤 지난 시간을 100ms씩 센다. 600이면 60.0초이다
- **검증:** 시험: CHG-025의 시험으로 확인한다
- **출처:** REQ-1-A29, REQ-2-5, REQ-2-A5, REQ-2-A9, REQ-2-A33

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(Request) and not pre(Relay) and not pre(Resting) and not StartPress` | `WaitCount == min(pre(WaitCount) + 1, 601)` | 조건부 증명 |

### CHG-027 기다린 주기 지우기

**If** 직전 주기의 `Request`가 거짓이거나 직전 주기의 `Relay`나 `Resting`이 참이거나 `StartPress`이면, 충전 제어기는 `WaitCount`를 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 시작을 받을 때마다 60초를 처음부터 센다
- **검증:** 시험: 차가 1일 때 시작 버튼을 누르고 50초 뒤 다시 누르면, 처음 누른 때부터 100초 뒤에 차가 2가 되어도 충전한다(집의 여유는 6A 이상)
- **출처:** REQ-1-A29, REQ-2-5, REQ-2-A5, REQ-2-A9, REQ-2-A33

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not pre(Request) or pre(Relay) or pre(Resting) or StartPress` | `WaitCount == 0` | 조건부 증명 |

### CHG-028 차가 요구하면 완료 기록 지우기

**While** `Car`가 `Wants`인 동안, 충전 제어기는 `Finished`를 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 다 찬 차가 다시 충전을 요구하면 더는 다 찬 것이 아니므로 완료 대신 꽂힘을 표시한다
- **검증:** 시험: 완료 뒤 car_a가 3에서 2로 바뀐 그 호출에서 relay_a가 0이고 lamp_a가 1이다
- **출처:** REQ-1-A10, REQ-1-A27

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Car == 'Wants'` | `not Finished` | 조건부 증명 |

### CHG-029 전원을 켤 때의 처음 값

**When** 전원이 들어와 ctrl_init이 불리면, 충전 제어기는 `Request`, `Finished`, `Relay`, `HeldStart`, `Resting`을 거짓으로, `StartSeen`을 참으로, `OverCount`, `WaitCount`, `RoomCount`, `LastLoad`, `Offer`를 0으로, `BadCount`를 601로, `Lamp`를 `Off`로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 정전 뒤에 저절로 충전을 이어 가지 않는다. 시작 버튼을 다시 눌러야 충전한다
- **검증:** 시험: 충전 중 ctrl_init을 다시 부른 뒤 car_a 2, 버튼 0으로 부르면 relay_a가 0이고 lamp_a가 1이다
- **출처:** REQ-1-A6, REQ-1-A36, REQ-2-A31

**계약 없음 (증명 대상 아님):** 모든 증명이 사전에 적은 이 처음 값에서 시작하므로 따로 식을 두지 않는다

### CHG-014 완료 기록

**While** `Car`가 `Full`인 동안, 충전 제어기는 `Finished`를 참으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 차가 다 찼다고 한 것을 기억해 완료 표시에 쓴다
- **검증:** 시험: car_a가 3인 모든 호출에서 lamp_a가 3이다
- **출처:** REQ-1-3, REQ-1-A28

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Car == 'Full'` | `Finished` | 조건부 증명 |

### CHG-015 차가 없으면 완료 기록 지우기

**While** `Car`가 `NoCar`인 동안, 충전 제어기는 `Finished`를 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 다음 차에 앞 차의 완료 표시가 남지 않게 한다
- **검증:** 시험: 완료된 차를 뽑으면 lamp_a가 0이고, 다음 차를 꽂으면 lamp_a가 1이다
- **출처:** REQ-1-3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Car == 'NoCar'` | `not Finished` | 조건부 증명 |

### CHG-016 다시 시작하면 완료 기록 지우기

**If** `Blocked`가 아니고 `StartPress`이면, 충전 제어기는 `Finished`를 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 완료된 차를 다시 충전하기 시작하면 완료 표시가 아니라 지금 상태를 보여 준다
- **검증:** 시험: 완료 뒤 car_a가 1일 때 시작 버튼을 새로 누르면 그 호출에서 lamp_a가 4이다
- **출처:** REQ-1-3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `StartPress and not Blocked` | `not Finished` | 조건부 증명 |

### CHG-017 완료 기록 유지

**While** `Car`가 `NotReady`이고, `StartPress`가 아니거나 `Blocked`인 동안, 충전 제어기는 `Finished`를 직전 주기의 값 그대로 두어야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 다 찼다고 한 차가 준비 안 됨으로 바뀌어도, 다시 요구하지 않는 한 사용자가 완료를 볼 수 있게 한다
- **검증:** 시험: 완료 뒤 car_a가 3에서 1로 바뀌거나 정지 버튼을 눌러도 lamp_a가 3으로 남는다
- **출처:** REQ-1-3, REQ-1-A33

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Car == 'NotReady' and (not StartPress or Blocked)` | `Finished == pre(Finished)` | 조건부 증명 |

### CHG-018 표시등 꺼짐

**While** `Car`가 `NoCar`인 동안, 충전 제어기는 `Lamp`를 `Off`로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 비어 있는 커넥터임을 보여 준다
- **검증:** 시험: car_a가 0인 모든 호출에서 lamp_a가 0이다
- **출처:** REQ-1-2, REQ-1-A28

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Car == 'NoCar'` | `Lamp == 'Off'` | 조건부 증명 |

### CHG-019 완료 표시

**While** `Finished`가 참인 동안, 충전 제어기는 `Lamp`를 `Done`으로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 차가 다 찼음을 사용자가 알 수 있게 한다
- **검증:** 시험: 충전 중 car_a가 3이 된 그 호출부터 lamp_a가 3이다
- **출처:** REQ-1-3, REQ-1-A28, REQ-1-A33

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Finished` | `Lamp == 'Done'` | 조건부 증명 |

### CHG-020 충전 중 표시

**While** `Relay`가 참인 동안, 충전 제어기는 `Lamp`를 `Charging`으로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 전기가 통하고 있음을 보여 준다
- **검증:** 시험: relay_a가 1인 모든 호출에서 lamp_a가 2이고, relay_a가 0이면 lamp_a가 2가 아니다
- **출처:** REQ-1-2, REQ-1-A21, REQ-1-A28

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Relay` | `Lamp == 'Charging'` | 조건부 증명 |

### CHG-021 기다림 표시

**While** `Request`가 참이고 `Relay`가 거짓인 동안, 충전 제어기는 `Lamp`를 `Waiting`으로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 시작은 받았지만 차가 준비되기를 기다리거나 집의 여유가 생기기를 기다리고 있음을 알려 버튼이 안 먹은 것으로 오해하지 않게 한다
- **검증:** 시험: car_a가 1일 때, 또는 car_a가 2이고 집의 여유가 6A보다 적을 때 시작 버튼을 새로 누르면 lamp_a가 4이다
- **출처:** REQ-1-2, REQ-2-5, REQ-2-6, REQ-2-A8, REQ-2-A14, REQ-2-A19, REQ-2-A27, REQ-2-A35

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Request and not Relay` | `Lamp == 'Waiting'` | 조건부 증명 |

### CHG-022 꽂힘 표시

**While** `Car`가 `NoCar`가 아니고 `Finished`와 `Request`가 모두 거짓인 동안, 충전 제어기는 `Lamp`를 `Plugged`로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 차는 꽂혀 있고 시작 버튼을 누를 차례임을 보여 준다. 정지 버튼, 과전류, 차가 요구를 거둔 것, 60초가 지난 것으로 끝난 뒤와, 다 찬 차가 다시 요구할 때도 이 표시가 된다
- **검증:** 시험: 차를 꽂고 시작 버튼을 누르지 않았을 때, 충전 중 정지 버튼을 누른 그 호출, 충전 중 car_a가 1이 된 그 호출, 완료 뒤 car_a가 2가 된 그 호출에서 lamp_a가 1이다
- **출처:** REQ-1-2, REQ-1-A10, REQ-1-A12, REQ-1-A24, REQ-1-A27, REQ-1-A28, REQ-1-A38, REQ-2-A6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Car != 'NoCar' and not Finished and not Request` | `Lamp == 'Plugged'` | 조건부 증명 |

## 증명된 성질

| ID | 성질 | 식 | 판정 |
|---|---|---|---|
| CHG-P1 | 차에 알려 주는 전류는 언제나 꽂힌 케이블이 버티는 값을 넘지 않는다 | `Offer <= Cable` | 증명됨 (1단계 귀납) |
| CHG-P2 | 차가 직전 주기에 내준 전류보다 1.0A 넘게 많이 쓰는 일이 이미 50주기(5초) 동안 이어졌고 전기가 통하던 중 한 주기 더 이어지면, 그 주기에 전기가 끊긴다 | `implies(pre(OverCount) >= 50 and pre(Relay) and Meas > pre(Offer) + 10, not Relay)` | 증명됨 (1단계 귀납) |
| CHG-P3 | 정지 버튼이 눌려 있으면 같은 주기에 전기가 끊겨 있고 차에 알려 주는 전류도 0이다 | `implies(StopBtn, not Relay and Offer == 0)` | 증명됨 (1단계 귀납) |
| CHG-P4 | 직전 주기에 정지 버튼이 눌려 있었으면, 이번 주기에 시작 버튼이 눌려 있지 않는 한 전기가 통하지 않는다 | `implies(pre(StopBtn) and not StartBtn, not Relay)` | 증명됨 (2단계 귀납) |
| CHG-P5 | 직전 주기에 표시등이 꺼짐, 꽂힘, 완료였으면, 이번 주기에 시작 버튼이 눌려 있지 않는 한 전기가 통하지 않는다 | `implies(pre(Lamp) in {'Off','Plugged','Done'} and not StartBtn, not Relay)` | 증명됨 (2단계 귀납) |
| CHG-P6 | 차가 충전을 요구하지 않으면 전기가 통하지 않는다 | `implies(Car != 'Wants', not Relay)` | 증명됨 (1단계 귀납) |
| CHG-P7 | 차가 충전을 요구하고 정지 버튼이 눌려 있지 않을 때 시작 버튼이 눌려 있고 직전 주기에는 눌려 있지 않았으면(전원을 켠 첫 주기에는 직전에 눌려 있었던 것으로 봄), 집 전류 센서가 정상이고 집 한도에서 집의 다른 전류를 뺀 것이 6A 이상이면 과전류 지속이 아닌 한 같은 주기에 전기가 통한다 | `implies(Car == 'Wants' and not StopBtn and StartBtn and not pre(StartSeen) and HomeOk and HomeLimit - HomeLoad >= 60 and not OverTrip, Relay)` | 증명됨 (1단계 귀납) |
| CHG-P8 | 직전 주기에 전기가 통했고 차가 계속 충전을 요구하며, 집 전류 센서가 정상이고 집 한도에서 집의 다른 전류를 뺀 것이 6A 이상이면, 정지 버튼이나 과전류 지속이 아닌 한 전기가 계속 통한다 | `implies(pre(Relay) and Car == 'Wants' and HomeOk and HomeLimit - HomeLoad >= 60 and not StopBtn and not OverTrip, Relay)` | 증명됨 (2단계 귀납) |
| CHG-P9 | 차가 다 찼다고 하면 같은 주기에 전기가 끊겨 있고 완료 표시가 켜져 있다 | `implies(Car == 'Full', not Relay and Lamp == 'Done')` | 증명됨 (1단계 귀납) |
| CHG-P10 | 차에 알려 주는 전류는 0이거나 6A 이상이다 | `Offer == 0 or Offer >= 60` | 증명됨 (1단계 귀납) |
| CHG-P11 | 완료 표시는 차가 다시 요구하거나 차를 뽑거나 시작 버튼을 누르기 전에는 사라지지 않는다 | `implies(pre(Lamp) == 'Done' and Car in {'NotReady','Full'} and not StartBtn, Lamp == 'Done')` | 증명됨 (2단계 귀납) |
| CHG-P12 | 충전 중이던 차가 준비 안 됨으로 바뀌면 시작 버튼이 눌려 있지 않는 한 같은 주기에 꽂힘 표시가 되고 전기가 끊긴다 | `implies(pre(Relay) and Car == 'NotReady' and not StartBtn, not Relay and Lamp == 'Plugged')` | 증명됨 (2단계 귀납) |
| CHG-P13 | 쉬는 중이 아니라 차가 준비되기를 기다리는 기다림 표시 중 이미 600주기(60.0초)를 기다렸고 시작 버튼이 눌려 있지 않으면, 차가 요구하더라도 전기가 통하지 않고 기다림 표시도 끝난다 | `implies(pre(Lamp) == 'Waiting' and not pre(Resting) and pre(WaitCount) >= 600 and not StartBtn, not Relay and Lamp != 'Waiting')` | 증명됨 (2단계 귀납) |
| CHG-P14 | 차가 충전을 요구하고 집 전류 센서가 정상이며 집 한도에서 집의 다른 전류를 뺀 것이 6A 이상일 때, 시작 버튼을 누른 채 정지 버튼으로 충전을 끊고 두 버튼을 계속 누르고 있던 상태(직전 주기의 HeldStart)에서 시작 버튼은 그대로 두고 정지 버튼만 떼면 같은 주기에 전기가 통한다 | `implies(Car == 'Wants' and HomeOk and HomeLimit - HomeLoad >= 60 and pre(HeldStart) and StartBtn and not StopBtn, Relay)` | 증명됨 (2단계 귀납) |
| CHG-P15 | 직전 주기에도 이번 주기에도 시작 버튼이 눌려 있었고(전원을 켠 첫 주기에는 직전에 눌려 있었던 것으로 봄), 직전 주기에 전기가 끊겨 있었고 기다림 표시도 아니었으며, 시작 버튼을 누른 채 정지 버튼으로 충전을 끊고 두 버튼을 계속 누르고 있던 상태(직전 주기의 HeldStart)도 아니었으면, 전기가 통하지 않는다 | `implies(pre(StartSeen) and StartBtn and not pre(Relay) and pre(Lamp) != 'Waiting' and not pre(HeldStart), not Relay)` | 증명됨 (2단계 귀납) |
| CHG-P16 | 직전 주기에 전기가 끊겨 있었고 시작 버튼을 누른 채 정지 버튼으로 충전을 끊고 있던 상태(직전 주기의 HeldStart)도 아니었으면, 이번 주기에 정지 버튼을 눌러도 그런 상태가 되지 않는다 | `implies(not pre(Relay) and not pre(HeldStart), not HeldStart)` | 증명됨 (1단계 귀납) |
| CHG-P17 | 전기가 통하는 동안 차에 알려 준 전류와 집의 다른 전류를 합쳐 집 한도를 넘지 않는다. 집의 다른 전류는 센서가 정상이면 이번 값, 이상하면(0~100A를 벗어남) 마지막 정상값이다 | `implies(Relay, (HomeLoad if HomeOk else pre(LastLoad)) + Offer <= HomeLimit)` | 증명됨 (1단계 귀납) |
| CHG-P19 | 집 전류 센서가 이미 600주기(60초) 동안 이상했거나 전원을 켠 뒤 정상값을 받은 적이 없고, 이번 주기에도 이상하면(0~100A를 벗어남) 전기가 통하지 않는다 | `implies((HomeLoad < 0 or HomeLoad > 1000) and pre(BadCount) >= 600, not Relay)` | 증명됨 (1단계 귀납) |
| CHG-P20 | 전기가 통하는 동안 차에 알려 준 전류는 케이블이 버티는 값과 같거나, 집의 다른 전류(센서가 이상하면 마지막 정상값)와 합쳐 집 한도와 같다 | `implies(Relay, Offer == Cable or (HomeLoad if HomeOk else pre(LastLoad)) + Offer == HomeLimit)` | 증명됨 (1단계 귀납) |
| CHG-P21 | 쉬는 중에는 차가 요구하든 준비 안 됨이든 정지 버튼이 눌리지 않는 한, 같은 주기에 전기가 통하거나 기다림 표시인 채 계속 쉰다 | `implies(pre(Resting) and Car in {'Wants','NotReady'} and not StopBtn, Relay or (Resting and Lamp == 'Waiting'))` | 증명됨 (2단계 귀납) |
| CHG-P22 | 쉬는 중 집의 여유가 6A 이상으로 이미 99주기 이어졌고 이번 주기에도 센서가 정상이며 6A 이상이고, 차가 요구하고 정지 버튼이 눌리지 않으면, 시작 버튼을 누르지 않아도 전기가 통한다 | `implies(pre(Resting) and pre(RoomCount) >= 99 and Car == 'Wants' and not StopBtn and HomeOk and HomeLimit - HomeLoad >= 60, Relay)` | 증명됨 (2단계 귀납) |
| CHG-P23 | 차가 충전을 요구하고 정지 버튼이 눌려 있지 않을 때 시작 버튼이 눌려 있고 직전 주기에는 눌려 있지 않았으며(전원을 켠 첫 주기에는 직전에 눌려 있었던 것으로 봄), 집 전류 센서가 정상이고 집 한도에서 집의 다른 전류를 뺀 것이 6A보다 적으면, 과전류 지속이 아닌 한 전기는 끊긴 채 기다림 표시로 쉰다 | `implies(Car == 'Wants' and not StopBtn and StartBtn and not pre(StartSeen) and HomeOk and HomeLimit - HomeLoad < 60 and not OverTrip, not Relay and Resting and Lamp == 'Waiting')` | 증명됨 (1단계 귀납) |
| CHG-P24 | 직전 주기에 전기가 통했고 차가 계속 요구하는데 집 전류 센서가 이상해졌으면, 이상한 주기가 이번까지 600주기(60초) 이하이고 집 한도에서 마지막 정상값을 뺀 것이 6A 이상이면, 정지 버튼이나 과전류 지속이 아닌 한 전기가 계속 통한다 | `implies(pre(Relay) and Car == 'Wants' and not HomeOk and pre(BadCount) < 600 and HomeLimit - pre(LastLoad) >= 60 and not StopBtn and not OverTrip, Relay)` | 증명됨 (2단계 귀납) |

## 상황 예

솔버가 조건마다 경계의 안팎에서 고른 예이고, 마지막 칸은 사람이 확인했는지입니다. 빌드할 때마다 계약이 지금도 같은 결과를 내는지 다시 증명합니다.

| ID | 상황 | 결과 | 사람 확인 |
|---|---|---|---|
| CHG-S30 | 집 한도 50A에 집의 다른 전류 10A, 케이블 16A, 차가 충전을 요구하고 있고 끊겨 있던 중 시작 버튼을 새로 누름 → 바로 충전 시작, 차에 16A를 알려 주고 충전 중 표시 (`pre(Resting)`=거짓, `Car`=Wants, `StartBtn`=참, `StopBtn`=거짓, `Cable`=160, `pre(Relay)`=거짓, `pre(StartSeen)`=거짓, `HomeLimit`=500, `HomeLoad`=100) | `Relay`=참, `Offer`=160, `Lamp`=Charging | 승인 · 담당자 · 2026-12-26 |
| CHG-S31 | 충전 중 시작 버튼과 정지 버튼이 함께 눌림 → 바로 끊기고 꽂힘 표시 (`Car`=Wants, `StartBtn`=참, `StopBtn`=참, `pre(Relay)`=참) | `Relay`=거짓, `Offer`=0, `Lamp`=Plugged | 승인 · 담당자 · 2026-12-26 |
| CHG-S32 | 집 한도 50A에 집의 다른 전류 10A, 케이블 16A, 시작 버튼을 계속 누른 채 정지 버튼을 눌러 끊긴 뒤 정지 버튼만 뗌 → 바로 다시 16A로 충전, 충전 중 표시 (`pre(Resting)`=거짓, `Car`=Wants, `StartBtn`=참, `StopBtn`=거짓, `Cable`=160, `pre(HeldStart)`=참, `pre(Relay)`=거짓, `HomeLimit`=500, `HomeLoad`=100) | `Relay`=참, `Offer`=160, `Lamp`=Charging | 승인 · 담당자 · 2026-12-26 |
| CHG-S33 | 집 한도 50A에 집의 다른 전류 10A, 케이블 16A, 충전 중 차가 16.1A를 쓴 지 4.9초째이고 버튼은 누르지 않음 → 계속 충전 (`pre(Resting)`=거짓, `Car`=Wants, `StartBtn`=거짓, `StopBtn`=거짓, `Cable`=160, `Meas`=161, `pre(Relay)`=참, `pre(Offer)`=160, `HomeLimit`=500, `HomeLoad`=100) | `Relay`=참, `Offer`=160, `Lamp`=Charging | 승인 · 담당자 · 2026-12-26 |
| CHG-S34 | 집 한도 50A에 집의 다른 전류 10A, 케이블 16A, 차에 16A를 내주고 충전 중 차가 16.1A를 쓴 지 5초째이고 버튼은 누르지 않음 → 끊지 않고 계속 충전 (1.0A 넘게 많지 않으면 얼마나 이어져도 같음) (`pre(Resting)`=거짓, `Car`=Wants, `StartBtn`=거짓, `StopBtn`=거짓, `Cable`=160, `Meas`=161, `pre(Relay)`=참, `pre(Offer)`=160, `HomeLimit`=500, `HomeLoad`=100) | `Relay`=참, `Offer`=160, `Lamp`=Charging, `OverCount`=0 | 승인 · 담당자 · 2026-12-26 |
| CHG-S35 | 충전 중 차가 준비 안 됨으로 바뀌고 시작 버튼은 누르지 않음 → 끊기고 꽂힘 표시, 차에 0A를 알려 줌 (`Car`=NotReady, `StartBtn`=거짓, `pre(Relay)`=참) | `Relay`=거짓, `Offer`=0, `Lamp`=Plugged | 승인 · 담당자 · 2026-12-26 |
| CHG-S36 | 차가 요구를 거두어 충전이 끝나고 꽂힘 표시 중, 차가 다시 충전을 요구하지만 시작 버튼을 누르지 않음 → 끊긴 채 꽂힘 표시 (`Car`=Wants, `StartBtn`=거짓, `pre(Lamp)`=Plugged) | `Relay`=거짓, `Offer`=0, `Lamp`=Plugged | 승인 · 담당자 · 2026-12-26 |
| CHG-S37 | 충전 중 차가 다 찼다고 함 → 바로 끊기고 완료 표시 (`Car`=Full, `pre(Relay)`=참) | `Relay`=거짓, `Offer`=0, `Lamp`=Done | 승인 · 담당자 · 2026-12-26 |
| CHG-S38 | 완료 표시 중 꽂아 둔 차가 다시 충전을 요구하지만 시작 버튼을 누르지 않음 → 끊긴 채 꽂힘 표시 (`Car`=Wants, `StartBtn`=거짓, `pre(Lamp)`=Done) | `Relay`=거짓, `Offer`=0, `Lamp`=Plugged | 승인 · 담당자 · 2026-12-26 |
| CHG-S39 | 충전 중 차를 뽑음 → 바로 끊기고 표시등 꺼짐 (`Car`=NoCar, `pre(Relay)`=참) | `Relay`=거짓, `Offer`=0, `Lamp`=Off | 승인 · 담당자 · 2026-12-26 |
| CHG-S40 | 집 한도 50A에 집의 다른 전류 10A, 케이블 16A, 차에 16A를 내주고 충전 중 차가 17.1A를 쓴 지 딱 5.0초이고 버튼은 누르지 않음 → 계속 충전 (`pre(Resting)`=거짓, `Cable`=160, `Car`=Wants, `Meas`=171, `StartBtn`=거짓, `StopBtn`=거짓, `pre(Offer)`=160, `pre(OverCount)`=49, `pre(Relay)`=참, `HomeLimit`=500, `HomeLoad`=100) | `Lamp`=Charging, `Offer`=160, `Relay`=참 | 승인 · 담당자 · 2026-12-26 |
| CHG-S41 | 차에 16A를 내주고 충전 중 차가 17.1A를 쓴 지 5.1초 → 끊기고 꽂힘 표시 (`Car`=Wants, `Meas`=171, `pre(Offer)`=160, `pre(OverCount)`=50, `pre(Relay)`=참) | `Lamp`=Plugged, `Offer`=0, `Relay`=거짓 | 승인 · 담당자 · 2026-12-26 |
| CHG-S42 | 집 한도 50A에 집의 다른 전류 10A, 케이블 16A, 차가 준비되기 전에 시작 버튼을 눌러 기다리다 딱 60.0초 뒤에 차가 충전을 요구함, 버튼은 누르지 않음 → 바로 충전 (`Cable`=160, `Car`=Wants, `StartBtn`=거짓, `StopBtn`=거짓, `pre(Lamp)`=Waiting, `pre(WaitCount)`=599, `HomeLimit`=500, `HomeLoad`=100, `pre(Resting)`=거짓) | `Lamp`=Charging, `Offer`=160, `Relay`=참 | 승인 · 담당자 · 2026-12-26 |
| CHG-S43 | 집 한도 50A에 집의 다른 전류 10A, 차가 준비되기 전에 시작 버튼을 눌러 기다리다 60.1초 뒤에 차가 처음 충전을 요구함, 버튼은 누르지 않음 → 시작하지 않고 꽂힘 표시 (`Car`=Wants, `StartBtn`=거짓, `pre(Lamp)`=Waiting, `pre(WaitCount)`=600, `HomeLimit`=500, `HomeLoad`=100, `pre(Resting)`=거짓) | `Lamp`=Plugged, `Offer`=0, `Relay`=거짓 | 승인 · 담당자 · 2026-12-26 |
| CHG-S44 | 완료 표시 중 차가 준비 안 됨으로 바뀌고 시작 버튼은 누르지 않음 → 끊긴 채 완료 표시가 남음 (`Car`=NotReady, `StartBtn`=거짓, `pre(Lamp)`=Done) | `Lamp`=Done, `Offer`=0, `Relay`=거짓 | 승인 · 담당자 · 2026-12-26 |
| CHG-S101 | 집 한도 30A, 케이블 16A로 충전 중 집의 다른 전류가 20A로 늘어남 → 끊지 않고 같은 순간 10A로 줄여서 계속 충전 (`pre(Resting)`=거짓, `HomeLimit`=300, `HomeLoad`=200, `Cable`=160, `Car`=Wants, `StartBtn`=거짓, `StopBtn`=거짓, `pre(Relay)`=참, `pre(Offer)`=160, `pre(OverCount)`=0) | `Relay`=참, `Offer`=100, `Lamp`=Charging | 승인 · 담당자 · 2026-12-26 |
| CHG-S102 | 집 한도 30A, 집의 다른 전류 24A로 딱 6A가 남음, 충전 중 차가 6A를 씀 → 6A로 계속 충전 (`pre(Resting)`=거짓, `HomeLimit`=300, `HomeLoad`=240, `Car`=Wants, `StartBtn`=거짓, `StopBtn`=거짓, `Meas`=60, `pre(Relay)`=참, `pre(Offer)`=60) | `Relay`=참, `Offer`=60, `Lamp`=Charging | 승인 · 담당자 · 2026-12-26 |
| CHG-S103 | 집 한도 30A, 충전 중 집의 다른 전류가 24.1A가 되어 5.9A만 남음, 차는 6A를 씀 → 바로 끊고 쉼, 기다리는 중 표시 (`pre(Resting)`=거짓, `HomeLimit`=300, `HomeLoad`=241, `Car`=Wants, `StartBtn`=거짓, `StopBtn`=거짓, `Meas`=60, `pre(Relay)`=참, `pre(Offer)`=60, `pre(OverCount)`=0) | `Relay`=거짓, `Offer`=0, `Lamp`=Waiting | 승인 · 담당자 · 2026-12-26 |
| CHG-S104 | 집 한도 30A, 다른 전류 25A라 5A만 남을 때 시작 버튼을 새로 누름 → 충전하지 않고 기다리는 중 표시 (`pre(Resting)`=거짓, `HomeLimit`=300, `HomeLoad`=250, `Car`=Wants, `StartBtn`=참, `StopBtn`=거짓, `pre(Relay)`=거짓, `pre(StartSeen)`=거짓) | `Relay`=거짓, `Offer`=0, `Lamp`=Waiting | 승인 · 담당자 · 2026-12-26 |
| CHG-S105 | 집 한도 30A, 쉬는 중 여유가 10A로 돌아온 지 9.9초, 버튼은 누르지 않음 → 아직 쉼, 기다리는 중 표시 (`HomeLimit`=300, `Car`=Wants, `StartBtn`=거짓, `StopBtn`=거짓, `HomeLoad`=200, `pre(Relay)`=거짓, `pre(Resting)`=참, `pre(Request)`=참, `pre(RoomCount)`=98) | `Relay`=거짓, `Offer`=0, `Lamp`=Waiting | 승인 · 담당자 · 2026-12-26 |
| CHG-S106 | 집 한도 30A, 케이블 16A, 쉬는 중 여유가 10A로 돌아와 10초 이어짐, 버튼은 누르지 않음 → 저절로 10A로 이어서 충전 (`HomeLimit`=300, `Car`=Wants, `StartBtn`=거짓, `StopBtn`=거짓, `HomeLoad`=200, `Cable`=160, `pre(Relay)`=거짓, `pre(Request)`=참, `pre(Resting)`=참, `pre(RoomCount)`=99) | `Relay`=참, `Offer`=100, `Lamp`=Charging | 승인 · 담당자 · 2026-12-26 |
| CHG-S107 | 집 한도 30A, 케이블 16A, 마지막 정상값 20A로 충전 중 집 전류 센서가 이상해져 -0.1A가 들어옴, 차가 전류를 넘겨 쓴 적은 없음 → 끊지 않고 10A로 계속 충전 (`HomeLimit`=300, `Car`=Wants, `StartBtn`=거짓, `StopBtn`=거짓, `HomeLoad`=-1, `Cable`=160, `pre(LastLoad)`=200, `pre(BadCount)`=0, `pre(Relay)`=참, `pre(Resting)`=거짓, `pre(OverCount)`=0) | `Relay`=참, `Offer`=100, `Lamp`=Charging | 승인 · 담당자 · 2026-12-26 |
| CHG-S108 | 집 한도 30A, 케이블 16A, 다른 전류 20A, 차에 10A를 내줬는데 10.1A를 쓴 지 5.1초 → 10A로 계속 충전 (`HomeLimit`=300, `Car`=Wants, `StartBtn`=거짓, `StopBtn`=거짓, `HomeLoad`=200, `Cable`=160, `Meas`=101, `pre(Relay)`=참, `pre(Resting)`=거짓, `pre(Offer)`=100) | `Relay`=참, `Offer`=100, `Lamp`=Charging | 승인 · 담당자 · 2026-12-26 |
| CHG-S109 | 집의 여유가 모자라 쉬는 중 차가 준비 안 됨으로 바뀜, 버튼은 누르지 않음 → 끝내지 않고 기다리는 중 표시 (`Car`=NotReady, `StartBtn`=거짓, `StopBtn`=거짓, `pre(Relay)`=거짓, `pre(Resting)`=참, `pre(Request)`=참) | `Relay`=거짓, `Offer`=0, `Lamp`=Waiting | 승인 · 담당자 · 2026-12-26 |
| CHG-S110 | 충전 중 집 전류 센서가 60초 넘게(60.1초) 이상함, 차가 전류를 넘겨 쓴 적은 없음 → 끊고 쉼, 기다리는 중 표시 (`HomeLoad`=-1, `Car`=Wants, `StartBtn`=거짓, `StopBtn`=거짓, `pre(BadCount)`=600, `pre(Relay)`=참, `pre(Resting)`=거짓, `pre(OverCount)`=0) | `Relay`=거짓, `Offer`=0, `Lamp`=Waiting | 승인 · 담당자 · 2026-12-26 |
| CHG-S111 | 집 한도 30A, 케이블 16A, 쉬는 동안 준비 안 됨이던 차가 다시 요구함, 여유는 10A로 이미 10초 넘게 이어짐, 버튼은 누르지 않음 → 바로 10A로 충전 (`HomeLimit`=300, `Car`=Wants, `StartBtn`=거짓, `StopBtn`=거짓, `HomeLoad`=200, `Cable`=160, `pre(Car)`=NotReady, `pre(Relay)`=거짓, `pre(Request)`=참, `pre(Resting)`=참, `pre(RoomCount)`=100) | `Relay`=참, `Offer`=100, `Lamp`=Charging | 승인 · 담당자 · 2026-12-26 |
| CHG-S112 | 전원을 켠 뒤 집 전류를 한 번도 제대로 못 잰 채 시작 버튼을 새로 누름 → 충전하지 않고 기다리는 중 표시 (`HomeLoad`=-1, `Car`=Wants, `StartBtn`=참, `StopBtn`=거짓, `pre(BadCount)`=601, `pre(Relay)`=거짓, `pre(Resting)`=거짓, `pre(StartSeen)`=거짓) | `Relay`=거짓, `Offer`=0, `Lamp`=Waiting | 승인 · 담당자 · 2026-12-26 |
| CHG-S113 | 집 한도 30A, 케이블 16A, 마지막 정상값 20A 뒤로 센서가 30초째 이상할 때 시작 버튼을 새로 누름 → 마지막 정상값으로 보고 10A로 충전 (`HomeLimit`=300, `HomeLoad`=-1, `Cable`=160, `Car`=Wants, `StartBtn`=참, `StopBtn`=거짓, `pre(LastLoad)`=200, `pre(BadCount)`=299, `pre(Relay)`=거짓, `pre(StartSeen)`=거짓) | `Relay`=참, `Offer`=100, `Lamp`=Charging | 승인 · 담당자 · 2026-12-26 |

사람이 보지 않고 자동 보관한 상황 42개는 `situations/CHG.yaml`에 있습니다. 결과가 바뀌면 빌드가 알려 줍니다.

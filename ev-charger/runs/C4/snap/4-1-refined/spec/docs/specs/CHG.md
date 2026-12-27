<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# CHG 커넥터 두 개의 충전 제어



상태: active · 요구사항 54개 · 계약이 있는 요구사항 52개

## 요구사항

### CHG-001 시작 버튼으로 시작 요청 받기

**If** `Blocked`가 아니고 `StartPress`이며 직전 주기의 `Resting`이 거짓이면, 충전 제어기는 커넥터마다 `Request`를 참으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 차가 꽂힌 상태에서 사람이 시작 버튼을 눌러야 충전이 시작된다. 차가 아직 준비되지 않았으면 요청을 기억해 두고 60초까지 기다린다. 집의 여유가 모자라도 요청을 받아 두고, 여유가 생기면 충전한다
- **검증:** 시험: 차가 꽂혀 있고(1 또는 2) 정지 버튼이 눌리지 않은 상태에서 시작 버튼을 0에서 1로 바꾼 그 호출, 또는 시작 버튼을 누른 채 정지 버튼으로 충전을 끊었다가 정지 버튼만 뗀 그 호출에서, 차가 2이고 집의 여유가 6A 이상이면 relay_a가 1이고, 차가 2인데 여유가 6A보다 적거나 차가 1이면 relay_a가 0이고 lamp_a가 4이다
- **출처:** REQ-4-6, REQ-1-2, REQ-1-A7, REQ-1-A8, REQ-1-A10, REQ-1-A18, REQ-1-A21, REQ-1-A28, REQ-1-A29, REQ-1-A32, REQ-1-A5, REQ-1-A6, REQ-1-A9, REQ-1-A16, REQ-1-A25, REQ-2-6, REQ-2-A15, REQ-2-A6, REQ-2-A32, REQ-3-2, REQ-2-A44, REQ-1-A35, REQ-1-A36, REQ-2-A19, REQ-3-A10

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `StartPressA and not BlockedA and not pre(RestingA)` | `RequestA` | 조건부 증명 |
| C2 | `StartPressB and not BlockedB and not pre(RestingB)` | `RequestB` | 조건부 증명 |

### CHG-002 시작 요청 유지

**While** `Blocked`, `StartPress`, `Withdrawn`, `WaitOver`, `AutoStart`가 모두 아닌 동안, 충전 제어기는 커넥터마다 `Request`를 직전 주기의 값 그대로 두어야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 버튼에서 손을 떼도 충전이 이어져야 하고, 누르지도 예약하지도 않았는데 시작되면 안 된다. 기다리는 동안 차가 요구하면 바로 시작한다. 집의 여유가 모자라 쉬는 동안에도 요청이 남아 있어야 여유가 생겼을 때 저절로 이어진다
- **검증:** 시험: 충전 중 시작 버튼을 떼도 relay_a가 1로 남는다. 차가 1일 때 시작 버튼을 눌렀다 떼고 30초 뒤 차가 2가 되면 그 호출에서 relay_a가 1이다(집의 여유는 6A 이상). 여유가 모자라 1시간을 쉬어도 lamp_a가 4로 남는다
- **출처:** REQ-4-A7, REQ-1-2, REQ-1-A29, REQ-1-A38, REQ-1-A5, REQ-1-A6, REQ-1-A7, REQ-1-A9, REQ-1-A10, REQ-1-A11, REQ-1-A16, REQ-1-A18, REQ-1-A25, REQ-1-A28, REQ-2-4, REQ-2-5, REQ-2-6, REQ-2-A5, REQ-2-A9, REQ-2-A15, REQ-2-A27, REQ-2-A6, REQ-3-2, REQ-2-A44, REQ-1-A27, REQ-3-A24, REQ-3-A30

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not StartPressA and not BlockedA and not WithdrawnA and not WaitOverA and not AutoStartA` | `RequestA == pre(RequestA)` | 조건부 증명 |
| C2 | `not StartPressB and not BlockedB and not WithdrawnB and not WaitOverB and not AutoStartB` | `RequestB == pre(RequestB)` | 조건부 증명 |

### CHG-003 정지 버튼으로 시작 요청 지우기

**While** `StopBtn`이 참인 동안, 충전 제어기는 커넥터마다 `Request`를 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 누가 눌렀는지, 어떤 상태인지, 시작 버튼도 함께 눌렸는지와 관계없이 끊는다. 요청이 지워지면 CHG-007에 따라 같은 주기에 릴레이가 떨어진다. 정지 버튼을 뗀 뒤에는 CHG-001의 시작이 있어야만 다시 붙는다. 예약이 켜져 있으면 예약이 되살아났을 때(CHG-049)에도 붙는다
- **검증:** 시험: 충전 중 stop_btn_a가 1인 모든 호출에서 relay_a와 offer_a_da가 0이다. 시작 버튼을 누르지 않은 채 정지 버튼을 떼면 0으로 남는다. 정지 버튼을 누르고 있는 동안 처음 누른 시작 버튼은 정지 버튼을 떼도 충전을 시작하지 않는다. 두 커넥터가 함께 충전 중 stop_btn_a가 1이 된 그 호출에서 relay_a는 0, relay_b는 1이다
- **출처:** REQ-4-A10, REQ-1-4, REQ-1-A7, REQ-1-A18, REQ-1-A28, REQ-3-2, REQ-3-A6, REQ-3-A23, REQ-3-A30

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `StopBtnA` | `not RequestA` | 조건부 증명 |
| C2 | `StopBtnB` | `not RequestB` | 조건부 증명 |

### CHG-004 다 차면 시작 요청 지우기

**While** `Car`가 `Full`인 동안, 충전 제어기는 커넥터마다 `Request`를 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 다 찬 차에는 전기를 끊는다. 요청이 지워지면 CHG-007에 따라 같은 주기에 릴레이가 떨어진다
- **검증:** 시험: 충전 중 car_a가 3이 된 그 호출에서 relay_a가 0이고, 이어서 car_a가 2가 되어도 relay_a가 0으로 남는다
- **출처:** REQ-1-3, REQ-1-A10, REQ-1-A27, REQ-1-A28

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CarA == 'Full'` | `not RequestA` | 조건부 증명 |
| C2 | `CarB == 'Full'` | `not RequestB` | 조건부 증명 |

### CHG-005 차가 없으면 시작 요청 지우기

**While** `Car`가 `NoCar`인 동안, 충전 제어기는 커넥터마다 `Request`를 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 차가 빠진 커넥터에 전기가 통하면 사람이 감전될 수 있다. 다음에 꽂은 차가 누르지도 예약하지도 않았는데 충전을 시작하는 것도 막는다
- **검증:** 시험: 충전 중 car_a가 0이 된 그 호출에서 relay_a가 0이고, 다시 car_a가 2가 되어도 시작 버튼을 새로 누르기 전에는 relay_a가 0이다
- **출처:** REQ-1-2, REQ-1-A9, REQ-1-A28

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CarA == 'NoCar'` | `not RequestA` | 조건부 증명 |
| C2 | `CarB == 'NoCar'` | `not RequestB` | 조건부 증명 |

### CHG-006 과전류가 이어지면 시작 요청 지우기

**If** `OverTrip`이면, 충전 제어기는 커넥터마다 `Request`를 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 이상 상황
- **근거:** 차가 내준 전류를 지키지 않으면 알려 주는 것만으로는 케이블을 지킬 수 없다. 끊어야 한다. 저절로 다시 시도하지 않고 시작 버튼을 다시 눌러야 충전한다. 두 대가 충전 중일 때 한 대가 내준 전류보다 1.0A 넘게 더 써서 실제 집 전체 전류가 집 한도를 넘으면(Surge) 5초를 기다리지 않고 그쪽만 바로 끊는다. 집의 여유가 줄어 내준 전류를 줄였는데 차가 따르지 않은 경우도 같다
- **검증:** 시험: 집의 여유가 넉넉하고 offer_a_da 160으로 충전 중일 때 meas_a_da를 171로 두면 그 50번째 호출까지 relay_a가 1이고 51번째 호출에서 0이 된다. 그 뒤 시작 버튼을 새로 누르기 전에는 0으로 남는다. 두 대: 케이블 200과 200, 집 한도 400, 집의 다른 전류 0으로 둘 다 200으로 충전 중이고 meas_a_da가 200일 때 meas_b_da가 250이 된 그 호출에서 relay_b가 0, lamp_b가 1이고, relay_a는 1, offer_a_da는 200 그대로이다. meas_b_da가 211이 된 그 호출에서도 같고, 210이면 계속 충전한다. meas_a_da가 100이고 meas_b_da가 220이면 합이 320이라 50번째 호출까지 relay_b가 1이고 51번째 호출에서 0이다. meas_a_da가 180이면 meas_b_da가 220일 때(합 400)는 바로 끊지 않고 221이 된 그 호출에서 relay_b가 0이다. 집 한도가 600이면 meas_b_da가 250이어도 50번째 호출까지 relay_b가 1이고 51번째 호출에서 0이다. 케이블 160과 160, 여유 80으로 A가 80으로 충전하다가 B가 붙어 둘 다 40일 때 meas_a_da가 60이고 meas_b_da가 40이면 전류가 낮아진 뒤 5초를 넘겨 relay_a가 0이고, meas_a_da가 40이고 meas_b_da가 60이면 그 호출에서 relay_b가 0, offer_a_da가 60이다. A가 혼자 160으로 충전하다가 B가 붙을 차례가 되어 offer_a_da가 100으로 낮아진 뒤에도 meas_a_da가 160이면, 낮아진 뒤 5초가 될 때까지는 relay_a가 1이다
- **출처:** REQ-4-A12, REQ-4-A13, REQ-4-A14, REQ-4-A15, REQ-4-A16, REQ-4-A17, REQ-4-A10, REQ-4-A7, REQ-4-A5, REQ-3-A41, REQ-1-A1, REQ-1-A2, REQ-1-A11, REQ-1-A23, REQ-1-A38, REQ-2-2, REQ-2-A1, REQ-2-A2, REQ-2-A6, REQ-3-A5, REQ-1-5, REQ-1-A12, REQ-1-A15, REQ-3-A25

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `OverTripA` | `not RequestA` | 조건부 증명 |
| C2 | `OverTripB` | `not RequestB` | 조건부 증명 |

### CHG-024 차가 요구를 거두면 시작 요청 지우기

**If** `Withdrawn`이면, 충전 제어기는 커넥터마다 `Request`를 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 충전 중 차가 요구를 거두면 그 충전은 끝이다. 차가 다시 요구해도 시작 버튼을 다시 눌러야 하므로 릴레이가 차를 따라 붙었다 떨어지지 않는다. 예약 시간 안에서도 같아서, 차가 다시 요구해도 그 예약 시간에는 저절로 시작하지 않는다(CHG-049). 집의 여유가 모자라 쉬는 동안(직전 주기의 Relay가 거짓)에 거둔 것은 해당하지 않아 요청이 남는다
- **검증:** 시험: 충전 중 car_a를 2, 1, 2로 바꾸면 relay_a가 1, 0, 0이고 lamp_a가 2, 1, 1이다. 그 뒤 시작 버튼을 새로 누르면 다시 충전한다. 여유가 모자라 쉬는 중에 car_a를 2, 1, 2로 바꾸면 lamp_a가 4, 4, 4이고 여유가 10초 이어지면 충전한다
- **출처:** REQ-4-A10, REQ-4-A3, REQ-1-A5, REQ-1-A16, REQ-1-A24, REQ-1-A25, REQ-3-A24, REQ-3-A30

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `WithdrawnA` | `not RequestA` | 조건부 증명 |
| C2 | `WithdrawnB` | `not RequestB` | 조건부 증명 |

### CHG-025 60초가 지나면 시작 요청 지우기

**If** `WaitOver`이면, 충전 제어기는 커넥터마다 `Request`를 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 오래전에 누른 시작 때문에 아무도 모르게 충전이 시작되지 않게 한다. 같은 주기에 차가 요구해도 시작하지 않는다. 예약 시간 안에서는 60초를 세지 않으므로(CHG-027) 해당하지 않는다
- **검증:** 시험: 차가 1일 때 시작 버튼을 눌렀다 떼면, 누른 호출에서 600번째 뒤(60.0초) 호출까지 lamp_a가 4이고 601번째 뒤 호출부터 1이다. 600번째 뒤 호출에서 차가 2가 되고 집의 여유가 6A 이상이면 충전하고, 601번째 뒤 호출에서 처음 2가 되면 충전하지 않는다
- **출처:** REQ-1-A29, REQ-1-A38, REQ-2-A33, REQ-2-A9

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `WaitOverA` | `not RequestA` | 조건부 증명 |
| C2 | `WaitOverB` | `not RequestB` | 조건부 증명 |

### CHG-038 쉬는 동안 시작 버튼을 누르면 시작 요청 지우기

**If** 직전 주기의 `Resting`이 참이고 `StartPress`이면, 충전 제어기는 커넥터마다 `Request`를 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 쉬는 동안 기다림 표시를 본 사용자가 시작 버튼을 다시 누르는 것은 충전 요청을 취소하는 것이다. 그 뒤 여유가 돌아와도 저절로 충전되지 않는다. 취소한 뒤에는 CHG-022에 따라 꽂힘 표시가 된다. 예약 시간 안이면 그 예약 시간에는 저절로 다시 시작하지 않는다(CHG-049)
- **검증:** 시험: 여유가 59라 쉬는 중에 시작 버튼을 새로 누르면 그 호출에서 lamp_a가 1이고, 여유가 60 이상으로 10초 넘게 이어져도 relay_a가 0이다. 버튼을 떼었다가 다시 누르면 그 호출에서 relay_a가 1이다
- **출처:** REQ-2-A44, REQ-3-A10, REQ-3-A23

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(RestingA) and StartPressA` | `not RequestA` | 조건부 증명 |
| C2 | `pre(RestingB) and StartPressB` | `not RequestB` | 조건부 증명 |

### CHG-046 예약 시간 밖에는 시작 요청 지우기

**While** `Closed`인 동안, 충전 제어기는 커넥터마다 `Request`를 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 예약을 켜 둔 커넥터는 예약 시간 밖에 절대 충전하지 않는다. 요청이 지워지면 CHG-007에 따라 같은 주기에 릴레이가 떨어진다. 끝 시각이 되면 다 차지 않았어도 끝난다. 시작 버튼을 눌러도, 예약을 켜기 전에 이미 충전 중이었어도 같다
- **검증:** 시험: sched_on_a 1, 시작 1380(23:00), 끝 420(07:00). clock_min이 420~1379인 모든 호출에서 시작 버튼을 눌러도 relay_a와 offer_a_da가 0이다. 충전 중 clock_min이 419에서 420이 된 그 호출에서 relay_a가 0이다. 예약이 꺼진 채 12:00에 충전 중 sched_on_a가 1이 된 그 호출에서 relay_a가 0이다. sched_on_a가 0이면 시각과 관계없이 충전한다
- **출처:** REQ-4-A11, REQ-4-A10, REQ-4-A7, REQ-4-3, REQ-4-6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `ClosedA` | `not RequestA` | 조건부 증명 |
| C2 | `ClosedB` | `not RequestB` | 조건부 증명 |

### CHG-047 예약 시간에 저절로 시작하기

**If** `AutoStart`이면, 충전 제어기는 커넥터마다 `Request`를 참으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 시작 버튼을 누르지 않아도 예약 시간이 되면 충전한다. 차가 이미 요구하고 있고 집의 여유가 6A 이상이며 다른 커넥터가 충전 중도 아니면 시작 시각이 된 그 주기에 전기가 통한다
- **검증:** 시험: 예약 23:00~07:00, 버튼을 누르지 않고 여유 200, 케이블 160일 때: car_a 2로 꽂아 두면 clock_min이 1379인 호출까지 relay_a가 0이고 1380이 된 첫 호출에서 relay_a가 1, offer_a_da가 160, lamp_a가 2이다. 23:00에 car_a가 1이고 23:05에 2가 되면 그 호출에서 relay_a가 1이다. 01:00에 car_a가 0에서 2가 되면 그 호출에서 relay_a가 1이다. 예약 01:00~05:00처럼 시작이 끝보다 작아도 같다
- **출처:** REQ-4-A11, REQ-4-A10, REQ-4-A7, REQ-4-A6, REQ-4-2, REQ-4-4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AutoStartA` | `RequestA` | 조건부 증명 |
| C2 | `AutoStartB` | `RequestB` | 조건부 증명 |

### CHG-023 커넥터 수

충전 제어기는 커넥터 A와 커넥터 B를, 둘이 같은 주기에 붙을 수 있게 될 때 B만 늦춰 붙일 수 있는 것 말고는 같은 규칙으로 다뤄야 한다

- **분류:** 제약 · 필수 · EARS 상시
- **근거:** 요청 3에서 커넥터가 하나 더 붙었다. 이름이 _a, _a_da, _a_min으로 끝나는 controller.h의 입출력은 커넥터 A, _b, _b_da, _b_min으로 끝나는 것은 커넥터 B의 것이고, home_limit_da, home_load_da, clock_min은 둘이 함께 쓴다. 예약 설정은 커넥터마다 따로이다
- **검증:** 검사: controller.h의 입력 19개와 출력 6개를 모두 쓰고, 두 커넥터에 같은 규칙을 적용한다
- **출처:** REQ-4-2, REQ-1-1, REQ-3-1, REQ-3-2, REQ-3-A19

**계약 없음 (증명 대상 아님):** 제품의 범위를 정하는 문장이라 신호 사이의 식으로 쓸 것이 없다

### CHG-007 릴레이

충전 제어기는 커넥터마다 `Request`가 참이고 `Car`가 `Wants`이며 `RoomOk`이고, 직전 주기의 `Relay`가 참이거나 직전 주기의 `Resting`이 거짓이거나 `RestDone`이고, `JoinLeft`가 0이면 `Relay`를 참으로, 아니면 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상시
- **근거:** 사람이 시작했고 차가 전기를 요구하며 집의 여유가 6A 이상일 때만 전기가 통하고, 하나라도 아니게 되면 같은 주기에 끊긴다. 쉬는 것과 5분을 기다리는 것은 커넥터마다 따로이므로, 한쪽이 쉬어도 다른 쪽은 충전한다
- **검증:** 시험: relay_a가 1인 모든 호출에서 car_a가 2이고 stop_btn_a가 0이며, home_limit_da에서 마지막 정상 home_load_da를 뺀 값이 60 이상이다. 충전 중 여유가 60에서 59가 된 그 호출에서 relay_a와 offer_a_da가 0이고 lamp_a가 4이다. 여유가 다시 60 이상이 되어 이어지면 버튼을 누르지 않아도 100번째 호출에서 relay_a가 1이 된다. 충전 중 home_load_da가 -1이나 1001이 되면 600번째 호출까지 계속 충전하고 601번째 호출에서 relay_a가 0, lamp_a가 4가 된다. 두 커넥터가 함께 충전 중 집의 여유가 60이면 둘 다 1이고, 59가 된 그 호출에서 둘 다 0이고 lamp_a와 lamp_b가 4이다. A가 세 번째 쉼이라 5분을 채우는 동안에도 B의 시작 버튼을 새로 누르면 그 호출에서 relay_b가 1이다
- **출처:** REQ-4-A10, REQ-4-A1, REQ-1-A6, REQ-1-2, REQ-1-3, REQ-1-4, REQ-1-A16, REQ-1-A24, REQ-1-A27, REQ-1-A28, REQ-1-A38, REQ-1-A9, REQ-1-A18, REQ-1-A21, REQ-1-A29, REQ-2-2, REQ-2-4, REQ-2-5, REQ-2-6, REQ-2-A3, REQ-2-A4, REQ-2-A5, REQ-2-A7, REQ-2-A14, REQ-2-A15, REQ-2-A19, REQ-2-A24, REQ-2-A25, REQ-2-A28, REQ-2-A23, REQ-2-A31, REQ-2-A32, REQ-2-A35, REQ-3-2, REQ-3-5, REQ-2-A45, REQ-3-A4, REQ-3-A11, REQ-3-A18, REQ-3-A22, REQ-3-A23, REQ-1-6, REQ-1-A1, REQ-1-A4, REQ-1-A7, REQ-1-A10, REQ-2-3, REQ-2-A42, REQ-2-A44, REQ-3-A1, REQ-3-A2, REQ-3-A3, REQ-3-A10, REQ-3-A14, REQ-3-A17, REQ-3-A19, REQ-3-A20, REQ-3-A21, REQ-3-A26, REQ-3-A27, REQ-3-A29, REQ-3-A31

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `RelayA == (RequestA and CarA == 'Wants' and RoomOk and (pre(RelayA) or not pre(RestingA) or RestDoneA) and JoinLeftA == 0)` | 조건부 증명 |
| C2 | 항상 | `RelayB == (RequestB and CarB == 'Wants' and RoomOk and (pre(RelayB) or not pre(RestingB) or RestDoneB) and JoinLeftB == 0)` | 조건부 증명 |

### CHG-008 충전 중 알려 주는 전류

**While** `Relay`가 참인 동안, 충전 제어기는 커넥터마다 `Offer`를 `Cap`, 자기 `Rise`(직전 주기에 전기가 통했으면 직전 주기의 `Offer`에 0.1A를 더한 값이되 `Both`가 아닐 때는 적어도 6A, 통하지 않았으면 한계 없음), 그리고 `Both`이면 다른 커넥터의 `Rise`까지 가운데 가장 작은 값과 같게 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 케이블이 버티는 값과 집 한도를 넘지 않으면서 되도록 빨리 충전한다. 줄일 때는 같은 주기에 바로 줄이고, 올릴 때는 1초에 1.0A씩(1주기에 0.1A씩) 올린다. 둘로 나눌 때는 두 커넥터의 Cap과 Rise가 모두 같은 최솟값에 들어가므로 두 전류가 언제나 같다. 케이블 굵기가 다르면 작은 쪽에 맞춘다. 집의 여유가 12A보다 적어도 반씩 나눈다
- **검증:** 시험: 한 대만 있을 때: 전기가 붙는 호출의 offer_a_da는 cable_a_da와 집의 여유 가운데 작은 값이다(여유가 넉넉할 때 cable_a_da 60, 160, 320에서, cable_a_da 160일 때 여유 60, 159, 160, 161에서 확인). 케이블 320, 여유 200으로 충전 중 여유가 300이 되면 그 호출에서 201, 100번째 호출에서 300이고, 여유가 100이 되면 그 호출에서 100이다. 두 대가 함께일 때: 케이블 320과 320, 여유 300이면 둘 다 150이고, 케이블 320과 100이면 둘 다 100이며, 여유 301이면 둘 다 150, 여유 119이면 둘 다 59, 여유 100이면 둘 다 50, 여유 60이면 둘 다 30이다. relay_a와 relay_b가 모두 1인 모든 호출에서 offer_a_da와 offer_b_da가 같다. 여유 100으로 둘 다 50일 때 stop_btn_b가 1이 되면 그 호출에서 offer_a_da가 60이고 다음 호출에서 61이다. home_load_da가 이상한 동안에는 마지막 정상값으로 여유를 구한다
- **출처:** REQ-4-A15, REQ-4-A17, REQ-2-6, REQ-4-A10, REQ-4-A8, REQ-3-A41, REQ-1-5, REQ-1-A28, REQ-2-2, REQ-2-3, REQ-2-4, REQ-2-A3, REQ-2-A19, REQ-2-A24, REQ-2-A25, REQ-2-A28, REQ-2-A35, REQ-3-2, REQ-3-3, REQ-3-4, REQ-2-A41, REQ-3-A1, REQ-3-A2, REQ-3-A3, REQ-3-A7, REQ-3-A14, REQ-3-A17, REQ-3-A18, REQ-3-A19, REQ-3-A20, REQ-3-A21, REQ-1-2, REQ-1-6, REQ-2-A42, REQ-2-A43, REQ-3-A13, REQ-3-A23, REQ-3-A27, REQ-3-A29, REQ-3-A30, REQ-3-A31

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RelayA` | `OfferA == (min(min(CapA, RiseA), RiseB) if Both else min(CapA, RiseA))` | 조건부 증명 |
| C2 | `RelayB` | `OfferB == (min(min(CapB, RiseB), RiseA) if Both else min(CapB, RiseB))` | 조건부 증명 |

### CHG-009 끊겨 있을 때 알려 주는 전류

**While** `Relay`가 거짓인 동안, 충전 제어기는 커넥터마다 `Offer`를 0으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 전기가 끊긴 동안 차에 전류를 써도 된다고 알리지 않는다
- **검증:** 시험: relay_a가 0인 모든 호출에서 offer_a_da가 0이다
- **출처:** REQ-4-A10, REQ-1-3, REQ-1-4, REQ-1-A4, REQ-1-A24, REQ-2-5, REQ-2-A7, REQ-2-A14, REQ-3-2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not RelayA` | `OfferA == 0` | 조건부 증명 |
| C2 | `not RelayB` | `OfferB == 0` | 조건부 증명 |

### CHG-010 한 대일 때의 최소 전류

**While** `Relay`가 참이고 `Both`가 거짓인 동안, 충전 제어기는 커넥터마다 `Offer`를 60 dA(6A) 이상으로 해야 한다

- **분류:** 제약 · 필수 · EARS 상태
- **근거:** 차들이 6A 밑으로는 제대로 충전하지 못한다. 전류를 정하는 규칙이 나중에 바뀌어도 지켜야 하는 한계이다
- **검증:** 시험: relay_a가 1이고 relay_b가 0이며 lamp_b가 4가 아닌 모든 호출에서 offer_a_da가 60 이상이다
- **출처:** REQ-1-6, REQ-2-4, REQ-2-A19, REQ-3-2, REQ-3-A1, REQ-3-A18, REQ-3-A27

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RelayA and not Both` | `OfferA >= 60` | 조건부 증명 |
| C2 | `RelayB and not Both` | `OfferB >= 60` | 조건부 증명 |

### CHG-032 집 전체 한도

**While** `RelayA`나 `RelayB`가 참인 동안, 충전 제어기는 두 커넥터의 `Offer`를 합친 값을 이번 주기의 `Room` 이하로 해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 두 차에 내준 전류와 집의 다른 전류를 합쳐 집 한도를 넘지 않게 한다. 전기가 끊긴 커넥터의 Offer는 0이다. 전류를 정하는 규칙이 나중에 바뀌어도 지켜야 하는 한계이다. 차가 실제로 쓰는 전류가 내준 전류보다 많은 것은 CHG-012가 다룬다
- **검증:** 시험: relay_a나 relay_b가 1인 모든 호출에서 offer_a_da + offer_b_da + home_load_da가 home_limit_da 이하이다(home_load_da가 이상하면 마지막 정상값으로, home_limit_da가 100보다 작으면 200으로 견준다)
- **출처:** REQ-2-2, REQ-2-A3, REQ-3-3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RelayA or RelayB` | `OfferA + OfferB <= Room` | 조건부 증명 |

### CHG-043 여유가 6A 이상이면 충전 중인 차를 세우지 않기

**While** 직전 주기의 `Relay`가 참이고 `Demand`이며 `RoomOk`인 동안, 충전 제어기는 커넥터마다 다른 커넥터가 어떤 상태이든 `Relay`를 참으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 두 대가 6A씩 받을 수 없을 때도 둘 다 세우지 않고 반씩 나눠 계속 충전한다. 뒤에 온 차나 다시 요구하는 차 때문에 먼저 충전하던 차가 멈추지 않는다. 한 대가 넘겨 써서 끊겨도 다른 차는 멈추지 않고, CHG-008에 따라 전류도 낮아지지 않는다
- **검증:** 시험: A가 여유 100으로 충전 중일 때 B의 시작 버튼을 새로 누르면 relay_a가 계속 1이고 10번째 뒤 호출에서 relay_b도 1이 된다. 그 뒤 car_b가 2, 1, 2로 바뀌어도 relay_a는 1이다
- **출처:** REQ-4-A15, REQ-4-A16, REQ-4-A17, REQ-3-A41, REQ-3-A42, REQ-3-A1, REQ-3-A2, REQ-3-A14, REQ-3-A20, REQ-3-A21, REQ-3-5, REQ-2-4, REQ-3-A6, REQ-3-A23

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(RelayA) and DemandA and RoomOk` | `RelayA` | 조건부 증명 |
| C2 | `pre(RelayB) and DemandB and RoomOk` | `RelayB` | 조건부 증명 |

### CHG-039 전기를 늦춰 붙일 차례

충전 제어기는 두 커넥터의 `Can`이 모두 참일 때 직전 주기에 전기가 통하지 않은 커넥터의 `JoinLeft`를, (가) 직전 주기에 다른 커넥터에 전기가 통했고 자기 직전 `JoinLeft`가 0이면 `RefillLeft`와 10 가운데 큰 값, (나) 직전 주기에 다른 커넥터에 전기가 통했고 자기 직전 `JoinLeft`가 0보다 크면 거기서 1을 뺀 값, (다) 직전 주기에 두 커넥터 모두 전기가 통하지 않았고 자기 `RefillLeft`가 0보다 크면 그 값과 10 가운데 큰 값, (라) 직전 주기에 두 커넥터 모두 전기가 통하지 않았고 자기 `RefillLeft`가 0이면 커넥터 A는 0, 커넥터 B는 커넥터 A의 `RefillLeft`가 0보다 크면 0, 아니면서 두 커넥터가 모두 `StartPress`이면 300, 아니면서 `Room`이 120 dA(12A) 이상이면 100, 둘 다 아니면 0으로 하고, 나머지 모든 경우에는 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 다 찼던 차가 충전 중인 차 옆에서 다시 시작하면 10분 뒤에 붙인다(CHG-053). 그 밖에 이미 충전 중인 차 옆에서 새로 붙일 때는 충전 중인 차에 내주는 전류를 먼저 낮추고 1초 뒤에 붙인다. 그 차가 실제로 줄였는지는 보지 않는다. 두 커넥터를 같은 순간에 붙일 수 있게 되면 A는 바로 붙인다. B는 두 시작 버튼이 같은 순간에 눌렸으면 30초 뒤, 집의 여유가 12A 이상으로 돌아와 함께 이어 가면 10초 뒤에 붙인다. 여유가 6A 이상 12A 미만으로 돌아와 함께 이어 갈 때는 한쪽도 세우지 않고 둘을 바로 함께 붙여 반씩 준다. JoinLeft가 10 이하가 되면 Both가 되어 CHG-008에 따라 충전 중인 쪽의 전류가 낮아진다
- **검증:** 시험: 케이블 160과 160, 여유 200. A가 160으로 충전 중 B의 시작 버튼을 새로 누른 호출에서 offer_a_da가 100, relay_b가 0, lamp_b가 4이고, 9번째 뒤 호출까지 그대로이며 10번째 뒤(1.0초) 호출에서 relay_b가 1, offer_b_da가 100이다. meas_a_da가 160에 머물러도 같다. 두 시작 버튼을 같은 호출에서 새로 누르면 그 호출에서 relay_a가 1, offer_a_da가 160, relay_b가 0, lamp_b가 4이고, 290번째 뒤 호출에서 offer_a_da가 100, 300번째 뒤(30.0초) 호출에서 relay_b가 1, offer_b_da가 100이다. 두 커넥터가 함께 쉬다가 여유 200이 이어진 100번째 호출에서 relay_a가 1, offer_a_da가 160, relay_b가 0, lamp_b가 4이고, 거기서 90번째 뒤 호출에서 offer_a_da가 100, 100번째 뒤(10.0초) 호출에서 relay_b가 1이다. 함께 쉬다가 여유 120이 이어지면 이와 같고, 여유 119가 이어지면 100번째 호출에서 relay_a와 relay_b가 모두 1이고 offer_a_da와 offer_b_da가 모두 59이다. B가 기다리는 중 A의 정지 버튼을 누르면 그 호출에서 relay_b가 1이다. 다 찼던 차의 10분은 CHG-053의 시험으로 확인한다
- **출처:** REQ-4-A10, REQ-4-A8, REQ-3-A42, REQ-3-A3, REQ-3-A13, REQ-3-A17, REQ-3-A19, REQ-3-A4, REQ-3-A18, REQ-3-A22, REQ-3-A23, REQ-3-A26, REQ-3-A27, REQ-3-A29, REQ-3-A31

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `JoinLeftA == (0 if not (CanA and CanB) or pre(RelayA) else ((max(RefillLeftA, 10) if RefillLeftA > 0 else 0) if not pre(RelayB) else pre(JoinLeftA) - 1 if pre(JoinLeftA) > 0 else max(RefillLeftA, 10)))` | 조건부 증명 |
| C2 | 항상 | `JoinLeftB == (0 if not (CanA and CanB) or pre(RelayB) else ((max(RefillLeftB, 10) if RefillLeftB > 0 else (0 if RefillLeftA > 0 else (300 if StartPressA and StartPressB else (100 if Room >= 120 else 0)))) if not pre(RelayA) else (pre(JoinLeftB) - 1 if pre(JoinLeftB) > 0 else max(RefillLeftB, 10))))` | 조건부 증명 |

### CHG-044 한쪽만 세워 두지 않기

**While** `Relay`가 참이고 다른 커넥터가 `Demand`이며, 다른 커넥터의 직전 주기 `Resting`이 거짓이거나 다른 커넥터가 `RestDone`인 동안, 충전 제어기는 커넥터마다 다른 커넥터의 `Relay`나 `Queued`를 참으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 한쪽에 전기가 통할 만큼 여유가 있으면 다른 쪽도 바로 통하거나 1초(둘이 같은 순간에 붙을 수 있게 되었으면 10초나 30초, 다 찼던 차가 다시 시작한 것이면 10분) 안에 붙을 차례가 된다. 한쪽만 서 있는 때는 그 커넥터가 쉰 뒤의 10초나 5분을 채우는 동안뿐이다
- **검증:** 시험: CHG-007과 CHG-039의 시험으로 확인한다
- **출처:** REQ-3-A42, REQ-3-5, REQ-3-A4, REQ-3-A11, REQ-3-A2, REQ-3-A27, REQ-3-A31

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RelayA and DemandB and (not pre(RestingB) or RestDoneB)` | `RelayB or QueuedB` | 조건부 증명 |
| C2 | `RelayB and DemandA and (not pre(RestingA) or RestDoneA)` | `RelayA or QueuedA` | 조건부 증명 |

### CHG-045 집 한도 입력이 너무 작을 때

충전 제어기는 `HomeLimit`이 100 dA(10.0A) 이상이면 `Limit`을 `HomeLimit`과 같게, 10.0A보다 작으면 200 dA(20A)로 해야 한다

- **분류:** 안전 · 필수 · EARS 상시
- **근거:** 10.0A보다 작은 집 한도는 잘못 들어온 값으로 본다. 6A보다 작은 값이 그대로 쓰여 충전이 멈추는 일을 막는다. 바꾼 20A로도 여유가 모자라면 CHG-007에 따라 쉰다. 정확히 10.0A는 바른 값이다
- **검증:** 시험: home_load_da 0, 케이블 200으로 충전할 때 home_limit_da가 0, 50, 99이면 offer_a_da가 200까지 올라가고, 100이면 100이다. 200으로 충전 중 home_limit_da가 50이 되어도 relay_a가 1이고 offer_a_da가 200이다
- **출처:** REQ-2-A42, REQ-2-A43, REQ-3-A15

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `Limit == (HomeLimit if HomeLimit >= 100 else 200)` | 조건부 증명 |

### CHG-054 예약 시간에 까닭 없이 기다리지 않기

**While** `Window`가 참이고 `Skip`이 거짓이고 `Car`가 `Wants`이며 `RoomOk`이고, 직전 주기의 `Resting`이 거짓이거나 `RestDone`인 동안, 충전 제어기는 커넥터마다 `Relay`나 `Queued`를 참으로 해야 한다

- **분류:** 성능 · 필수 · EARS 상태
- **근거:** 옆 차 때문에 차례를 기다리는 것(Queued)이 아니면 시작 시각에서 10분 안에 충전하고 있어야 한다. 이 요구사항은 그보다 엄격해서, 집의 여유가 있으면 바로 충전한다. 쉰 뒤에 기다리는 시간은 10초이고, 1시간 안의 세 번째 쉼이어도 쉬기 시작한 때부터 5분이라 10분보다 짧다
- **검증:** 시험: 예약 23:00~07:00, car_a 2로 꽂아 두고 버튼을 누르지 않을 때: 23:00에 여유 200이면 첫 호출에서 relay_a가 1이다. 여유 59이면 relay_a가 0, lamp_a가 4이고, 여유가 60 이상으로 이어진 100번째 호출에서 relay_a가 1이다. B가 이미 충전 중이면 23:00의 첫 호출에서 10번째 뒤 호출에 relay_a가 1이다. 두 커넥터의 예약 시작이 모두 23:00이면 여유 200일 때 relay_a는 첫 호출, relay_b는 100번째 뒤 호출에서 1이고, 여유 119일 때는 둘 다 첫 호출에서 1이다
- **출처:** REQ-4-A1, REQ-4-4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `WindowA and not SkipA and CarA == 'Wants' and RoomOk and (not pre(RestingA) or RestDoneA)` | `RelayA or QueuedA` | 조건부 증명 |
| C2 | `WindowB and not SkipB and CarB == 'Wants' and RoomOk and (not pre(RestingB) or RestDoneB)` | `RelayB or QueuedB` | 조건부 증명 |

### CHG-048 예약 시간 안인지

충전 제어기는 커넥터마다 `Window`를, `SchedOn`이 참이고 `SchedStart`가 `SchedEnd` 이하이면 `Clock`이 `SchedStart` 이상이고 `SchedEnd`보다 작을 때, `SchedOn`이 참이고 `SchedStart`가 `SchedEnd`보다 크면 `Clock`이 `SchedStart` 이상이거나 `SchedEnd`보다 작을 때 참으로, 나머지 모든 경우에는 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 시작 시각의 분이 되면 예약 시간이고 끝 시각의 분이 되면 이미 예약 시간이 아니다. 끝 시각이 시작 시각보다 작으면 자정을 넘겨 다음 날 끝난다
- **검증:** 시험: sched_on_a 1, 차 2, 여유가 넉넉할 때 relay_a가 1인 clock_min: 시작 1380, 끝 420이면 1380~1439와 0~419이고 420과 1379에서는 0이다. 시작 60, 끝 300이면 60~299이고 59와 300에서는 0이다. 시작 600, 끝 600이면 어느 시각에도 relay_a가 0이다
- **출처:** REQ-4-A11, REQ-4-A10, REQ-4-A7, REQ-4-2, REQ-4-3, REQ-4-6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `WindowA == (SchedOnA and ((Clock >= SchedStartA and Clock < SchedEndA) if SchedStartA <= SchedEndA else (Clock >= SchedStartA or Clock < SchedEndA)))` | 조건부 증명 |
| C2 | 항상 | `WindowB == (SchedOnB and ((Clock >= SchedStartB and Clock < SchedEndB) if SchedStartB <= SchedEndB else (Clock >= SchedStartB or Clock < SchedEndB)))` | 조건부 증명 |

### CHG-049 예약 건너뛰기

충전 제어기는 커넥터마다 `Skip`을, (가) `StopBtn`이 참이거나, 직전 주기의 `Resting`이 참이고 `StartPress`이거나, `Closed`가 아니면서 `OverTrip`이거나 `Withdrawn`이거나 `Charged`이고 직전 주기의 `Request`가 참이며 `Car`가 `Full`이면 참으로, (나) (가)가 아니고 `SchedOn`이 거짓이거나, `Car`가 `NoCar`이거나, `StartPress`이고 `Car`가 `Full`이 아니거나, `SchedStart`나 `SchedEnd`가 직전 주기와 다르거나, 직전 주기의 `Window`가 참이고 이번 주기의 `Window`가 거짓이면 거짓으로, 둘 다 아니면 직전 주기의 `Skip` 그대로 두어야 한다

- **분류:** 안전 · 필수 · EARS 상시
- **근거:** 정지 버튼으로 끊은 충전이 예약 때문에 저절로 다시 통하면 안 된다. 과전류로 끊었거나, 차가 요구를 거두었거나, 충전하다가 다 찼거나, 쉬는 중 시작 버튼으로 취소한 뒤에도 시작 버튼을 다시 눌러야 한다는 규칙이 예약 시간 안에서도 그대로이다. 그 예약 시간이 끝나면 풀려서 다음 날에는 다시 예약대로 충전한다
- **검증:** 시험: 예약 23:00~07:00, car_a 2. 01:00에 충전 중 stop_btn_a를 눌렀다 떼면 07:00까지 relay_a가 0, lamp_a가 1이고, 07:00이 된 호출부터 lamp_a가 4이며, 다음 23:00에 relay_a가 1이다. 01:00에 정지한 뒤 02:00에 시작 버튼을 새로 누르면 그 호출에서 relay_a가 1이다. 20:00에 stop_btn_a를 눌렀다 떼면 lamp_a가 1이고 그날 밤 23:00~07:00에 relay_a가 0이며, 22:00에 시작 버튼을 새로 누르면 lamp_a가 4가 되고 23:00에 relay_a가 1이다. 충전 중 car_a가 2, 1, 2로 바뀌거나 2, 3, 2로 바뀌면 그날 밤에는 relay_a가 0으로 남는다. 23:00에 car_a가 3이었다가 03:00에 처음 2가 되면 그 호출에서 relay_a가 1이다. 23:00에 여유가 50이라 쉬던 중 car_a가 3이 되었다가 여유 200인 03:00에 2가 되면 그 호출에서 relay_a가 1이다. 23:00부터 충전하다가 여유가 50이 되어 쉬던 중 car_a가 3이 되었으면, 여유 200인 03:00에 2가 되어도 07:00까지 relay_a가 0, lamp_a가 1이다. 20:00에 정지한 뒤 21:00에 시작 시각을 22:00으로 바꾸면 그 호출에서 lamp_a가 4이고 22:00에 relay_a가 1이다
- **출처:** REQ-4-A10, REQ-4-A7, REQ-4-A6, REQ-4-A3, REQ-4-A2, REQ-1-A25, REQ-1-A9, REQ-4-2, REQ-1-4, REQ-1-A5, REQ-1-A10, REQ-1-A11, REQ-1-A18, REQ-2-A44

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `SkipA == (True if StopBtnA or (pre(RestingA) and StartPressA) or (not ClosedA and (OverTripA or WithdrawnA or (ChargedA and pre(RequestA) and CarA == 'Full'))) else (False if not SchedOnA or CarA == 'NoCar' or (StartPressA and CarA != 'Full') or SchedStartA != pre(SchedStartA) or SchedEndA != pre(SchedEndA) or (pre(WindowA) and not WindowA) else pre(SkipA)))` | 조건부 증명 |
| C2 | 항상 | `SkipB == (True if StopBtnB or (pre(RestingB) and StartPressB) or (not ClosedB and (OverTripB or WithdrawnB or (ChargedB and pre(RequestB) and CarB == 'Full'))) else (False if not SchedOnB or CarB == 'NoCar' or (StartPressB and CarB != 'Full') or SchedStartB != pre(SchedStartB) or SchedEndB != pre(SchedEndB) or (pre(WindowB) and not WindowB) else pre(SkipB)))` | 조건부 증명 |

### CHG-055 이번 예약 시간에 충전했는지 기억

충전 제어기는 커넥터마다 `Window`가 참이고 `Car`가 `NoCar`가 아니며 직전 주기의 `Relay`나 직전 주기의 `Charged`가 참이면 `Charged`를 참으로, 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 예약으로 충전해서 다 찬 차인지, 전기를 받지 못한 채 다 찼다고 한 차인지 가려낸다. 충전하다가 집의 여유가 모자라 쉬는 사이에 다 찼어도 예약으로 다 찬 것이다
- **검증:** 시험: CHG-049의 시험으로 확인한다
- **출처:** REQ-4-A7

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `ChargedA == (WindowA and CarA != 'NoCar' and (pre(RelayA) or pre(ChargedA)))` | 조건부 증명 |
| C2 | 항상 | `ChargedB == (WindowB and CarB != 'NoCar' and (pre(RelayB) or pre(ChargedB)))` | 조건부 증명 |

### CHG-051 차가 마지막으로 지킨 전류

충전 제어기는 커넥터마다 직전 주기의 `Relay`가 참이고 `Meas`가 직전 주기의 `Offer`보다 10 dA(1.0A) 넘게 많으면 `Obeyed`를 직전 주기의 `Obeyed`와 직전 주기의 `Offer` 가운데 큰 값으로, 아니면 직전 주기의 `Offer`와 같게 해야 한다

- **분류:** 안전 · 필수 · EARS 상시
- **근거:** 두 대가 충전 중일 때 바로 끊을 만큼 넘겨 쓰는지(Surge) 견줄 기준이다. 내준 전류를 막 줄였으면 차가 따라 줄이는 데 시간이 걸리고, 그 시간은 5초까지 봐주기로 했다. 그래서 줄이기 전 전류와 견준다
- **검증:** 시험: CHG-006의 시험으로 확인한다
- **출처:** REQ-4-A7, REQ-4-A5, REQ-3-A41, REQ-2-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `ObeyedA == (max(pre(ObeyedA), pre(OfferA)) if pre(RelayA) and MeasA > pre(OfferA) + 10 else pre(OfferA))` | 조건부 증명 |
| C2 | 항상 | `ObeyedB == (max(pre(ObeyedB), pre(OfferB)) if pre(RelayB) and MeasB > pre(OfferB) + 10 else pre(OfferB))` | 조건부 증명 |

### CHG-052 다 찼던 차인지 기억

충전 제어기는 커넥터마다 `Car`가 `Full`이면 `WasFull`을 참으로, 그렇지 않고 `Car`가 `NoCar`이거나 직전 주기의 `Relay`가 참이면 거짓으로, 둘 다 아니면 직전 주기의 `WasFull` 그대로 두어야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 다 찬 뒤 다시 충전하려는 차인지 가려낸다. 차가 다시 요구하면 Finished는 지워지므로 따로 기억한다
- **검증:** 시험: CHG-053의 시험으로 확인한다
- **출처:** REQ-3-A42

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `WasFullA == (True if CarA == 'Full' else (False if CarA == 'NoCar' or pre(RelayA) else pre(WasFullA)))` | 조건부 증명 |
| C2 | 항상 | `WasFullB == (True if CarB == 'Full' else (False if CarB == 'NoCar' or pre(RelayB) else pre(WasFullB)))` | 조건부 증명 |

### CHG-053 다 찼던 차가 다시 시작할 때의 10분

충전 제어기는 커넥터마다 `RefillLeft`를, 두 커넥터 가운데 하나라도 `Request`가 거짓이거나 자기 직전 주기의 `Relay`가 참이면 0으로, 그렇지 않고 자기 직전 주기의 `Request`가 거짓이고 `WasFull`이며 다른 커넥터의 직전 주기의 `Relay`가 참이면 6000으로, 둘 다 아니면 직전 주기의 `RefillLeft`에서 1을 뺀 값과 0 가운데 큰 값으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 다 찼던 차가 다시 시작하면 충전 중인 옆 차가 10분 동안 전류를 나누지 않고 충전한다. CHG-039가 이 값으로 차례를 정한다. 기다리는 동안 CHG-021에 따라 기다림을 표시한다
- **검증:** 시험: A가 충전하다 car_a가 3이 되고 B가 혼자 충전 중일 때 car_a를 2로 바꾸고 시작 버튼을 새로 누르면, 누른 호출에서 5999번째 뒤 호출까지 relay_a가 0, lamp_a가 4, relay_b가 1이고 6000번째 뒤(10분) 호출에서 relay_a가 1이다. offer_b_da는 5989번째 뒤 호출까지 낮아지지 않는다. 기다리는 중 B의 정지 버튼을 누르면 그 호출에서 relay_a가 1이다. 다 찼던 차를 뺐다 다시 꽂고 시작 버튼을 누르면 1초 뒤에 붙는다. 예약 시간 23:00에 다 찼던 A가 요구하고 있고 B가 충전 중이면 23:10에 relay_a가 1이다
- **출처:** REQ-4-A10, REQ-4-A8, REQ-3-A42, REQ-4-4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `RefillLeftA == (0 if not RequestA or not RequestB or pre(RelayA) else (6000 if not pre(RequestA) and WasFullA and pre(RelayB) else max(pre(RefillLeftA) - 1, 0)))` | 조건부 증명 |
| C2 | 항상 | `RefillLeftB == (0 if not RequestB or not RequestA or pre(RelayB) else (6000 if not pre(RequestB) and WasFullB and pre(RelayA) else max(pre(RefillLeftB) - 1, 0)))` | 조건부 증명 |

### CHG-033 쉬는 중 기록

충전 제어기는 커넥터마다 (1) `Request`가 참이고 (2) `Relay`가 거짓이며 (3) 직전 주기의 `Resting`이 참이거나, 직전 주기에 쉬지 않았어도 `Car`가 `Wants`이고 `JoinLeft`가 0일 때, 이 셋이 모두 맞으면 `Resting`을 참으로, 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 집의 여유가 모자라 쉬는 것과 차가 준비되기를 기다리는 것을 가려낸다. 쉬는 데에는 60초 제한이 없고, 여유가 돌아오면 저절로 이어서 충전한다. 처음 시작할 때 모자라도 같다. 두 커넥터는 따로 쉰다. 쉬는 동안 차가 준비 안 됨으로 바뀌어도 계속 쉬는 것이므로 요청이 시간 제한 없이 남는다. 차가 빠지거나 다 차거나 정지 버튼을 누르면 Request가 거짓이 되어 끝난다
- **검증:** 시험: 여유가 59일 때 시작 버튼을 누르면 relay_a가 0이고 lamp_a가 4이다. 10분이 지나 여유가 60이 되어 이어지면 버튼을 누르지 않아도 100번째 호출에서 충전이 시작된다. 쉬는 동안 car_a가 1로 바뀌어 10분이 지나도 lamp_a가 4이고, 여유가 60 이상으로 10초 넘게 이어진 뒤 car_a가 2가 되면 그 호출에서 충전이 시작된다. 두 커넥터가 여유 59로 함께 쉴 때 relay_a와 relay_b가 0이고 lamp_a와 lamp_b가 4이다
- **출처:** REQ-2-5, REQ-2-6, REQ-2-A5, REQ-2-A9, REQ-2-A15, REQ-2-A27, REQ-2-A31, REQ-2-A33, REQ-2-A35, REQ-3-2, REQ-3-A4, REQ-2-A3, REQ-2-A14, REQ-2-A25, REQ-3-A22

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `RestingA == (RequestA and not RelayA and (pre(RestingA) or (CarA == 'Wants' and JoinLeftA == 0)))` | 조건부 증명 |
| C2 | 항상 | `RestingB == (RequestB and not RelayB and (pre(RestingB) or (CarB == 'Wants' and JoinLeftB == 0)))` | 조건부 증명 |

### CHG-034 여유가 이어진 주기 세기

**While** `HomeOk`이며 `RoomOk`인 동안, 충전 제어기는 두 커넥터가 함께 쓰는 `RoomCount`를 직전 주기의 값에 1을 더한 값과 100 가운데 작은 값으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 여유가 모자랐다 돌아왔다 할 때 릴레이가 0.1초마다 붙었다 떨어지면 릴레이와 차가 상한다. 그래서 여유가 10초 이어진 뒤에 다시 붙인다
- **검증:** 시험: 쉬는 중 여유가 60 이상으로 99번 이어지면 relay_a가 0이고 100번째 호출에서 1이다. 99번 이어지다 한 번 59가 되면 처음부터 다시 센다
- **출처:** REQ-2-5, REQ-2-3, REQ-2-A3, REQ-2-A4, REQ-2-A13, REQ-2-A23, REQ-2-A24, REQ-2-A31, REQ-2-A35, REQ-3-2, REQ-2-6, REQ-2-A15, REQ-2-A45

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `HomeOk and RoomOk` | `RoomCount == min(pre(RoomCount) + 1, 100)` | 조건부 증명 |

### CHG-035 여유가 이어진 주기 지우기

**If** `HomeOk`가 아니거나 `RoomOk`가 아니면, 충전 제어기는 두 커넥터가 함께 쓰는 `RoomCount`를 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 여유가 다시 모자라면 처음부터 다시 센다
- **검증:** 시험: CHG-034의 시험으로 확인한다. 쉬는 중 여유 60 이상이 50번 이어지다 home_load_da가 한 번 -1이 되면, 그 뒤 정상값과 여유가 100번 이어진 호출에서 relay_a가 1이다
- **출처:** REQ-2-5, REQ-2-A4, REQ-2-A13, REQ-2-A31, REQ-3-2, REQ-2-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not HomeOk or not RoomOk` | `RoomCount == 0` | 조건부 증명 |

### CHG-040 가장 최근 쉼 뒤 지난 시간

충전 제어기는 커넥터마다 `Car`가 `NoCar`이면 `RestAge`를 36001로, 그렇지 않고 `ShortStart`이면 0으로, 둘 다 아니면 직전 주기의 값에 1을 더한 값과 36001 가운데 작은 값으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 5분과 1시간을 잰다. 충전하다가 집의 다른 제품이 많이 써서 쉰 것만 세고, 차가 바뀌면 새로 센다
- **검증:** 시험: CHG-042의 시험으로 확인한다
- **출처:** REQ-2-A45, REQ-3-A8, REQ-3-A9, REQ-3-A11, REQ-3-A23, REQ-3-A27

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `RestAgeA == (36001 if CarA == 'NoCar' else (0 if ShortStartA else min(pre(RestAgeA) + 1, 36001)))` | 조건부 증명 |
| C2 | 항상 | `RestAgeB == (36001 if CarB == 'NoCar' else (0 if ShortStartB else min(pre(RestAgeB) + 1, 36001)))` | 조건부 증명 |

### CHG-041 그 앞의 쉼 뒤 지난 시간

충전 제어기는 커넥터마다 `Car`가 `NoCar`이면 `PrevRestAge`를 36001로, 그렇지 않고 `ShortStart`이면 직전 주기의 `RestAge`에 1을 더한 값과 36001 가운데 작은 값으로, 둘 다 아니면 직전 주기의 `PrevRestAge`에 1을 더한 값과 36001 가운데 작은 값으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 1시간 안에 세 번째인지 알려면 끝에서 두 번째 쉼이 언제 시작했는지 알아야 한다
- **검증:** 시험: CHG-042의 시험으로 확인한다
- **출처:** REQ-2-A45, REQ-3-A8, REQ-3-A9, REQ-3-A27

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `PrevRestAgeA == (36001 if CarA == 'NoCar' else min((pre(RestAgeA) if ShortStartA else pre(PrevRestAgeA)) + 1, 36001))` | 조건부 증명 |
| C2 | 항상 | `PrevRestAgeB == (36001 if CarB == 'NoCar' else min((pre(RestAgeB) if ShortStartB else pre(PrevRestAgeB)) + 1, 36001))` | 조건부 증명 |

### CHG-042 1시간 안에 세 번째 쉼

충전 제어기는 커넥터마다 `Car`가 `NoCar`이면 `LongRest`를 거짓으로, 그렇지 않고 `RestStart`이면 `ShortStart`이고 직전 주기의 `PrevRestAge`에 1을 더한 값이 36000 이하일 때 참으로 아닐 때 거짓으로, 둘 다 아니면 직전 주기의 `LongRest` 그대로 두어야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 충전하다가 여유가 모자라 끊기는 일이 되풀이되면 차와 릴레이가 자꾸 붙었다 떨어진다. 두 번 앞의 쉼이 시작한 지 1시간이 지나지 않았으면 이번이 1시간 안의 세 번째이므로, 쉬기 시작한 때부터 5분은 지나야 다시 충전한다
- **검증:** 시험: 충전 중 여유가 1초만 59가 되었다가 돌아오는 일을 10분마다 되풀이한다. 첫 번째와 두 번째는 여유가 돌아와 이어진 100번째 호출에서 relay_a가 1이 된다. 세 번째는 relay_a가 처음 0이 된 호출에서 2999번째 뒤 호출까지 0이고 3000번째 뒤(5분) 호출에서 1이다. 첫 번째 쉼이 시작한 지 1시간이 지난 뒤에 세 번째로 쉬면 10초 만에 잇는다. 두 번 쉰 뒤 car_a가 0이 되었다가 새로 충전하면 다음 쉼은 첫 번째이다. home_load_da가 60초 넘게 -1이어서 쉰 것과, 여유가 59일 때 시작 버튼을 눌러 쉰 것과, 집의 다른 전류는 그대로인데 home_limit_da만 줄어 쉰 것은 세지 않는다. 세 번째 쉼에서는 옆 커넥터가 충전 중이어도 5분 전에는 relay_a가 0이다
- **출처:** REQ-2-A45, REQ-3-A8, REQ-3-A9, REQ-3-A11, REQ-3-A22, REQ-3-A23, REQ-3-A27

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `LongRestA == (False if CarA == 'NoCar' else ((ShortStartA and pre(PrevRestAgeA) + 1 <= 36000) if RestStartA else pre(LongRestA)))` | 조건부 증명 |
| C2 | 항상 | `LongRestB == (False if CarB == 'NoCar' else ((ShortStartB and pre(PrevRestAgeB) + 1 <= 36000) if RestStartB else pre(LongRestB)))` | 조건부 증명 |

### CHG-036 집 전류의 마지막 정상값

충전 제어기는 `HomeOk`이면 `LastLoad`를 이번 주기의 `HomeLoad`와 같게, 아니면 직전 주기의 `LastLoad` 그대로 두어야 한다

- **분류:** 안전 · 필수 · EARS 상시
- **근거:** 센서가 잠깐 이상해도 마지막으로 제대로 잰 값으로 여유를 구해 충전을 이어 간다
- **검증:** 시험: home_limit_da 300, 케이블 160, home_load_da 200으로 충전 중 home_load_da가 -1, 1001, 2147483647, -2147483648이 되어도 offer_a_da가 100이다. 이상한 동안 home_limit_da가 280이 되면 offer_a_da가 80이다
- **출처:** REQ-2-A3, REQ-2-A25, REQ-2-A32, REQ-2-A35

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `LastLoad == (HomeLoad if HomeOk else pre(LastLoad))` | 조건부 증명 |

### CHG-037 집 전류 센서가 이상한 주기 세기

충전 제어기는 `HomeOk`이면 `BadCount`를 0으로, 아니면 직전 주기의 값에 1을 더한 값과 601 가운데 작은 값으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상시
- **근거:** 마지막 정상값은 오래되면 믿을 수 없다. 정상값 없이 60초를 넘기면 여유가 없는 것으로 보고 쉰다. 정상값이 돌아오면 여유가 6A 이상으로 10초 이어진 뒤 저절로 잇는다
- **검증:** 시험: 충전 중 home_load_da가 -1로 600번 이어져도 relay_a가 1이고 601번째 호출에서 relay_a가 0, lamp_a가 4이다. 그 뒤 정상값(여유 60 이상)이 99번 이어지면 0이고 100번째 호출에서 1이다. ctrl_init 뒤 정상값을 받은 적이 없으면 시작 버튼을 눌러도 relay_a가 0, lamp_a가 4이다
- **출처:** REQ-2-A3, REQ-2-A25, REQ-2-A31, REQ-2-A32, REQ-2-A35

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `BadCount == (0 if HomeOk else min(pre(BadCount) + 1, 601))` | 조건부 증명 |

### CHG-011 시작 버튼 기억

충전 제어기는 커넥터마다 `StartSeen`을 이번 주기의 `StartBtn`과 같게 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 다음 주기에 시작 버튼이 새로 눌렸는지 가려낸다. 계속 누르고 있거나 끼인 버튼, 정지 버튼을 누르고 있는 동안 처음 누른 버튼은 새로 누른 것이 되지 않는다
- **검증:** 시험: ctrl_init 뒤 첫 호출부터 시작 버튼만 계속 1이면 충전이 시작되지 않고, 뗐다가 다시 누르면 시작된다
- **출처:** REQ-1-2, REQ-1-A7, REQ-1-A8, REQ-1-A32, REQ-1-A6, REQ-3-2, REQ-1-A9, REQ-1-A35, REQ-1-A36

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `StartSeenA == StartBtnA` | 증명됨 |
| C2 | 항상 | `StartSeenB == StartBtnB` | 증명됨 |

### CHG-031 정지로 충전을 끊을 때 시작을 누르고 있던 것 기억

충전 제어기는 커넥터마다 `StopBtn`과 `StartBtn`이 모두 참이고 `Car`가 `NoCar`도 `Full`도 아니며, `StopCut`이거나 직전 주기의 `HeldStart`가 참이면 `HeldStart`를 참으로, 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 시작 버튼을 누른 채 정지 버튼으로 충전을 끊었으면, 정지 버튼을 떼는 순간 다시 시작하기 위해서이다. 과전류, 차의 멈춤, 60초 경과로 이미 끝난 뒤이거나 전원을 켤 때부터 눌려 있었으면 해당하지 않는다. 두 버튼을 누르고 있는 사이 시작 버튼을 떼거나 차가 빠지거나 다 차도 시작 버튼을 새로 눌러야 한다
- **검증:** 시험: 충전 중 시작 버튼을 누른 채 정지 버튼을 눌렀다 떼면 뗀 그 호출에서 relay_a가 1이다(집의 여유가 6A 이상일 때). 다음 경우에는 시작 버튼이 계속 눌려 있어도 정지 버튼을 뗄 때 relay_a가 0이다: 과전류로 끊긴 뒤, 차가 2에서 1로 바뀌어 끝난 뒤, 60초가 지나 취소된 뒤, 기다리거나 쉬던 중에 정지를 누른 경우, 정지 버튼을 먼저 누르고 시작 버튼을 누른 경우, 두 버튼을 누르고 있는 동안 car_a가 2, 0, 2로 바뀐 경우, 전원을 켤 때부터 두 버튼이 눌려 있던 경우
- **출처:** REQ-1-A7, REQ-1-A8, REQ-1-A9, REQ-1-A18, REQ-1-A21, REQ-1-A32, REQ-1-A35, REQ-1-A36, REQ-2-A15

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `HeldStartA == (StopBtnA and StartBtnA and CarA not in {'NoCar','Full'} and (StopCutA or pre(HeldStartA)))` | 조건부 증명 |
| C2 | 항상 | `HeldStartB == (StopBtnB and StartBtnB and CarB not in {'NoCar','Full'} and (StopCutB or pre(HeldStartB)))` | 조건부 증명 |

### CHG-012 과전류 주기 세기

**If** 직전 주기의 `Relay`가 참이고 `Meas`가 직전 주기의 `Offer`보다 10 dA(1.0A) 넘게 많으면, 충전 제어기는 커넥터마다 `OverCount`를 직전 주기의 값에 1을 더한 값과 51 가운데 작은 값으로 해야 한다

- **분류:** 안전 · 필수 · EARS 이상 상황
- **근거:** 차에 내준 전류보다 많이 쓰는 상태가 5초를 넘겨 이어지는지 센다. 측정값이 잠깐 튀거나 차가 전류를 맞추는 동안의 순간 초과로는 끊지 않는다. 한 대만 충전 중이면 얼마나 많이 넘었는지는 따지지 않는다. 두 대가 충전 중일 때 1.0A 넘게 더 써서 실제로 집 한도를 넘긴 것은 5초를 세지 않고 바로 끊는다(OverTrip의 Surge, CHG-006). 집 한도를 넘었는지는 따로 세지 않는다. 집의 여유가 줄면 내준 전류도 같은 주기에 줄므로, 차가 따라 줄이지 않으면 여기서 걸린다
- **검증:** 시험: offer_a_da 160으로 충전 중일 때 meas_a_da가 170이면 계속 충전한다. 171이 50주기 이어지다 한 주기 170이 되고 다시 50주기 이어져도 끊기지 않는다. 400이어도 51번째 호출에서 끊긴다. home_limit_da 300, home_load_da 200, 케이블 160으로 충전 중(offer_a_da 100)일 때 meas_a_da가 110이면 계속 충전하고, 111이면 50번째 호출까지 충전하고 51번째 호출에서 끊긴다
- **출처:** REQ-4-A16, REQ-4-A5, REQ-1-5, REQ-1-A1, REQ-1-A2, REQ-1-A3, REQ-1-A15, REQ-1-A23, REQ-1-A28, REQ-1-A38, REQ-2-2, REQ-2-A1, REQ-2-A2, REQ-2-A10, REQ-2-A11, REQ-2-A26, REQ-3-2, REQ-3-A5, REQ-2-A6, REQ-3-A25

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(RelayA) and MeasA > pre(OfferA) + 10` | `OverCountA == min(pre(OverCountA) + 1, 51)` | 조건부 증명 |
| C2 | `pre(RelayB) and MeasB > pre(OfferB) + 10` | `OverCountB == min(pre(OverCountB) + 1, 51)` | 조건부 증명 |

### CHG-013 과전류 주기 지우기

**If** 직전 주기의 `Relay`가 거짓이거나 `Meas`가 직전 주기의 `Offer`에 10 dA(1.0A)를 더한 값 이하이면, 충전 제어기는 커넥터마다 `OverCount`를 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 연속으로 넘은 것만 센다. 전기가 끊겨 있던 동안의 측정값은 세지 않는다
- **검증:** 시험: 과전류로 끊긴 뒤 시작 버튼을 새로 누르면 다시 충전이 시작되고, 과전류가 이어지면 다시 5초를 넘긴 뒤에 끊긴다
- **출처:** REQ-1-5, REQ-1-A2, REQ-1-A3, REQ-1-A28, REQ-2-2, REQ-2-A1, REQ-2-A2, REQ-2-A10, REQ-2-A11, REQ-2-A12, REQ-2-A26, REQ-3-2, REQ-1-A1, REQ-1-A23, REQ-2-A6, REQ-3-A5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not pre(RelayA) or MeasA <= pre(OfferA) + 10` | `OverCountA == 0` | 조건부 증명 |
| C2 | `not pre(RelayB) or MeasB <= pre(OfferB) + 10` | `OverCountB == 0` | 조건부 증명 |

### CHG-026 기다린 주기 세기

**While** 직전 주기의 `Request`가 참이고 직전 주기의 `Relay`와 `Resting`이 모두 거짓이고 직전 주기의 `JoinLeft`가 0이며, `StartPress`가 아니고 `Window`도 거짓인 동안, 충전 제어기는 커넥터마다 `WaitCount`를 직전 주기의 값에 1을 더한 값과 601 가운데 작은 값으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 시작을 받은 주기를 0으로 두고 그 뒤 지난 시간을 100ms씩 센다. 600이면 60.0초이다
- **검증:** 시험: CHG-025의 시험으로 확인한다
- **출처:** REQ-4-4, REQ-1-A29, REQ-2-5, REQ-2-A5, REQ-2-A9, REQ-2-A33, REQ-3-2, REQ-1-A38

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(RequestA) and not pre(RelayA) and not pre(RestingA) and pre(JoinLeftA) == 0 and not StartPressA and not WindowA` | `WaitCountA == min(pre(WaitCountA) + 1, 601)` | 조건부 증명 |
| C2 | `pre(RequestB) and not pre(RelayB) and not pre(RestingB) and pre(JoinLeftB) == 0 and not StartPressB and not WindowB` | `WaitCountB == min(pre(WaitCountB) + 1, 601)` | 조건부 증명 |

### CHG-027 기다린 주기 지우기

**If** 직전 주기의 `Request`가 거짓이거나, 직전 주기의 `Relay`나 `Resting`이 참이거나, 직전 주기의 `JoinLeft`가 0보다 크거나, `StartPress`이거나, `Window`가 참이면, 충전 제어기는 커넥터마다 `WaitCount`를 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 시작을 받을 때와, 쉬거나 전기를 붙일 차례를 기다린 뒤 다시 차를 기다리게 될 때 60초를 처음부터 센다
- **검증:** 시험: 차가 1일 때 시작 버튼을 누르고 50초 뒤 다시 누르면, 처음 누른 때부터 100초 뒤에 차가 2가 되어도 충전한다(집의 여유는 6A 이상). 예약 23:00~07:00이고 차가 1일 때 23:00에 시작 버튼을 눌렀다 떼어도, 01:00에 차가 2가 된 그 호출에서 relay_a가 1이다
- **출처:** REQ-4-4, REQ-1-A29, REQ-2-5, REQ-2-A5, REQ-2-A9, REQ-2-A33, REQ-3-2, REQ-3-A27

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not pre(RequestA) or pre(RelayA) or pre(RestingA) or pre(JoinLeftA) > 0 or StartPressA or WindowA` | `WaitCountA == 0` | 조건부 증명 |
| C2 | `not pre(RequestB) or pre(RelayB) or pre(RestingB) or pre(JoinLeftB) > 0 or StartPressB or WindowB` | `WaitCountB == 0` | 조건부 증명 |

### CHG-028 차가 요구하면 완료 기록 지우기

**While** `Car`가 `Wants`인 동안, 충전 제어기는 커넥터마다 `Finished`를 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 다 찬 차가 다시 충전을 요구하면 더는 다 찬 것이 아니므로 완료 대신 꽂힘을 표시한다
- **검증:** 시험: 완료 뒤 car_a가 3에서 2로 바뀐 그 호출에서 relay_a가 0이고 lamp_a가 1이다
- **출처:** REQ-1-A10, REQ-1-A27

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CarA == 'Wants'` | `not FinishedA` | 조건부 증명 |
| C2 | `CarB == 'Wants'` | `not FinishedB` | 조건부 증명 |

### CHG-029 전원을 켤 때의 처음 값

**When** 전원이 들어와 ctrl_init이 불리면, 충전 제어기는 커넥터마다 `Request`, `Finished`, `Relay`, `HeldStart`, `Resting`, `LongRest`, `Window`, `Skip`, `Charged`, `WasFull`을 거짓으로, `StartSeen`을 참으로, `OverCount`, `WaitCount`, `JoinLeft`, `Offer`, `Obeyed`, `RefillLeft`를 0으로, `RestAge`와 `PrevRestAge`를 36001로, `Lamp`를 `Off`로 하고, 함께 쓰는 `LastLoad`와 `RoomCount`를 0으로, `BadCount`를 601로, `Limit`을 200으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 정전 뒤에 저절로 충전을 이어 가지 않는다. 시작 버튼을 다시 눌러야 충전한다. 다만 예약 시간 안에 전원이 들어오면 예약으로 시작한다(CHG-047)
- **검증:** 시험: 충전 중 ctrl_init을 다시 부른 뒤 car_a 2, 버튼 0으로 부르면 relay_a가 0이고 lamp_a가 1이다(예약이 꺼져 있을 때)
- **출처:** REQ-1-A6, REQ-1-A36, REQ-2-A31, REQ-3-2, REQ-2-A35

**계약 없음 (증명 대상 아님):** 모든 증명이 사전에 적은 이 처음 값에서 시작하므로 따로 식을 두지 않는다

### CHG-014 완료 기록

**While** `Car`가 `Full`인 동안, 충전 제어기는 커넥터마다 `Finished`를 참으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 차가 다 찼다고 한 것을 기억해 완료 표시에 쓴다
- **검증:** 시험: car_a가 3인 모든 호출에서 lamp_a가 3이다
- **출처:** REQ-1-3, REQ-1-A28

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CarA == 'Full'` | `FinishedA` | 조건부 증명 |
| C2 | `CarB == 'Full'` | `FinishedB` | 조건부 증명 |

### CHG-015 차가 없으면 완료 기록 지우기

**While** `Car`가 `NoCar`인 동안, 충전 제어기는 커넥터마다 `Finished`를 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 다음 차에 앞 차의 완료 표시가 남지 않게 한다
- **검증:** 시험: 완료된 차를 뽑으면 lamp_a가 0이고, 다음 차를 꽂으면 lamp_a가 1이다
- **출처:** REQ-1-3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CarA == 'NoCar'` | `not FinishedA` | 조건부 증명 |
| C2 | `CarB == 'NoCar'` | `not FinishedB` | 조건부 증명 |

### CHG-016 다시 시작하면 완료 기록 지우기

**If** `Blocked`가 아니고 `StartPress`이며 직전 주기의 `Resting`이 거짓이면, 충전 제어기는 커넥터마다 `Finished`를 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 완료된 차를 다시 충전하기 시작하면 완료 표시가 아니라 지금 상태를 보여 준다
- **검증:** 시험: 완료 뒤 car_a가 1일 때 시작 버튼을 새로 누르면 그 호출에서 lamp_a가 4이다
- **출처:** REQ-1-3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `StartPressA and not BlockedA and not pre(RestingA)` | `not FinishedA` | 조건부 증명 |
| C2 | `StartPressB and not BlockedB and not pre(RestingB)` | `not FinishedB` | 조건부 증명 |

### CHG-017 완료 기록 유지

**While** `Car`가 `NotReady`이고, `StartPress`가 아니거나 `Blocked`이거나 직전 주기의 `Resting`이 참인 동안, 충전 제어기는 커넥터마다 `Finished`를 직전 주기의 값 그대로 두어야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 다 찼다고 한 차가 준비 안 됨으로 바뀌어도, 다시 요구하지 않는 한 사용자가 완료를 볼 수 있게 한다
- **검증:** 시험: 완료 뒤 car_a가 3에서 1로 바뀌거나 정지 버튼을 눌러도 lamp_a가 3으로 남는다
- **출처:** REQ-1-3, REQ-1-A33

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CarA == 'NotReady' and (not StartPressA or BlockedA or pre(RestingA))` | `FinishedA == pre(FinishedA)` | 조건부 증명 |
| C2 | `CarB == 'NotReady' and (not StartPressB or BlockedB or pre(RestingB))` | `FinishedB == pre(FinishedB)` | 조건부 증명 |

### CHG-018 표시등 꺼짐

**While** `Car`가 `NoCar`인 동안, 충전 제어기는 커넥터마다 `Lamp`를 `Off`로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 비어 있는 커넥터임을 보여 준다
- **검증:** 시험: car_a가 0인 모든 호출에서 lamp_a가 0이다
- **출처:** REQ-1-2, REQ-1-A28, REQ-3-2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CarA == 'NoCar'` | `LampA == 'Off'` | 조건부 증명 |
| C2 | `CarB == 'NoCar'` | `LampB == 'Off'` | 조건부 증명 |

### CHG-019 완료 표시

**While** `Finished`가 참인 동안, 충전 제어기는 커넥터마다 `Lamp`를 `Done`으로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 차가 다 찼음을 사용자가 알 수 있게 한다
- **검증:** 시험: 충전 중 car_a가 3이 된 그 호출부터 lamp_a가 3이다
- **출처:** REQ-1-3, REQ-1-A28, REQ-1-A33, REQ-3-2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `FinishedA` | `LampA == 'Done'` | 조건부 증명 |
| C2 | `FinishedB` | `LampB == 'Done'` | 조건부 증명 |

### CHG-020 충전 중 표시

**While** `Relay`가 참인 동안, 충전 제어기는 커넥터마다 `Lamp`를 `Charging`으로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 전기가 통하고 있음을 보여 준다
- **검증:** 시험: relay_a가 1인 모든 호출에서 lamp_a가 2이고, relay_a가 0이면 lamp_a가 2가 아니다. relay_b와 lamp_b도 같다
- **출처:** REQ-4-A10, REQ-1-2, REQ-1-A21, REQ-1-A28, REQ-3-2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RelayA` | `LampA == 'Charging'` | 조건부 증명 |
| C2 | `RelayB` | `LampB == 'Charging'` | 조건부 증명 |

### CHG-021 기다림 표시

**While** `Request`가 참이고 `Relay`가 거짓인 동안, 충전 제어기는 커넥터마다 `Lamp`를 `Waiting`으로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 예약한 시각을 기다리는 표시는 CHG-050에 있다. 시작은 받았지만 차가 준비되기를, 집의 여유가 생기기를, 또는 전기를 붙일 차례를 기다리고 있음을 알려 버튼이 안 먹은 것으로 오해하지 않게 한다
- **검증:** 시험: car_a가 1일 때, 또는 car_a가 2이고 집의 여유가 6A보다 적을 때 시작 버튼을 새로 누르면 lamp_a가 4이다
- **출처:** REQ-4-A10, REQ-4-A1, REQ-1-2, REQ-2-5, REQ-2-6, REQ-2-A8, REQ-2-A14, REQ-2-A19, REQ-2-A27, REQ-2-A35, REQ-3-2, REQ-3-5, REQ-3-A22, REQ-3-A23

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RequestA and not RelayA` | `LampA == 'Waiting'` | 조건부 증명 |
| C2 | `RequestB and not RelayB` | `LampB == 'Waiting'` | 조건부 증명 |

### CHG-050 예약 기다림 표시

**While** `Reserved`이고 `Car`가 `NoCar`가 아니며 `Finished`와 `Request`가 모두 거짓인 동안, 충전 제어기는 커넥터마다 `Lamp`를 `Waiting`으로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 꽂아 두었을 때 예약이 먹었음을 알 수 있어야 예약이 안 먹은 줄 알고 전화하지 않는다
- **검증:** 시험: 예약 23:00~07:00. 20:00에 차를 꽂으면(car_a 1 또는 2) 그 호출에서 lamp_a가 4이고, 예약을 끄면 1이다. 충전 중 07:00이 되면 lamp_a가 4이다. 20:00에 car_a가 3이면 3이다. 시작과 끝이 모두 23:00이면 1이다
- **출처:** REQ-4-A10, REQ-4-A7

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `ReservedA and CarA != 'NoCar' and not FinishedA and not RequestA` | `LampA == 'Waiting'` | 조건부 증명 |
| C2 | `ReservedB and CarB != 'NoCar' and not FinishedB and not RequestB` | `LampB == 'Waiting'` | 조건부 증명 |

### CHG-022 꽂힘 표시

**While** `Car`가 `NoCar`가 아니고 `Finished`, `Request`, `Reserved`가 모두 거짓인 동안, 충전 제어기는 커넥터마다 `Lamp`를 `Plugged`로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 차는 꽂혀 있고 시작 버튼을 누를 차례임을 보여 준다. 정지 버튼, 과전류, 차가 요구를 거둔 것, 60초가 지난 것, 쉬는 중 시작 버튼을 눌러 취소한 것으로 끝난 뒤와, 다 찬 차가 다시 요구할 때도 이 표시가 된다
- **검증:** 시험: 차를 꽂고 시작 버튼을 누르지 않았을 때, 충전 중 정지 버튼을 누른 그 호출, 충전 중 car_a가 1이 된 그 호출, 완료 뒤 car_a가 2가 된 그 호출에서 lamp_a가 1이다
- **출처:** REQ-4-A15, REQ-4-A17, REQ-4-A10, REQ-4-A7, REQ-4-A2, REQ-1-2, REQ-1-A10, REQ-1-A12, REQ-1-A24, REQ-1-A27, REQ-1-A28, REQ-1-A38, REQ-2-A6, REQ-3-2, REQ-3-A23, REQ-3-A30

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CarA != 'NoCar' and not FinishedA and not RequestA and not ReservedA` | `LampA == 'Plugged'` | 조건부 증명 |
| C2 | `CarB != 'NoCar' and not FinishedB and not RequestB and not ReservedB` | `LampB == 'Plugged'` | 조건부 증명 |

## 증명된 성질

| ID | 성질 | 식 | 판정 |
|---|---|---|---|
| CHG-P1-A | 커넥터 A: 차에 알려 주는 전류는 언제나 꽂힌 케이블이 버티는 값을 넘지 않는다 | `OfferA <= CableA` | 증명됨 (1단계 귀납) |
| CHG-P1-B | 커넥터 B: 차에 알려 주는 전류는 언제나 꽂힌 케이블이 버티는 값을 넘지 않는다 | `OfferB <= CableB` | 증명됨 (1단계 귀납) |
| CHG-P2-A | 커넥터 A: 차가 직전 주기에 내준 전류보다 1.0A 넘게 많이 쓰는 일이 이미 50주기(5초) 동안 이어졌고 전기가 통하던 중 한 주기 더 이어지면, 그 주기에 전기가 끊긴다 | `implies(pre(OverCountA) >= 50 and pre(RelayA) and MeasA > pre(OfferA) + 10, not RelayA)` | 증명됨 (1단계 귀납) |
| CHG-P2-B | 커넥터 B: 차가 직전 주기에 내준 전류보다 1.0A 넘게 많이 쓰는 일이 이미 50주기(5초) 동안 이어졌고 전기가 통하던 중 한 주기 더 이어지면, 그 주기에 전기가 끊긴다 | `implies(pre(OverCountB) >= 50 and pre(RelayB) and MeasB > pre(OfferB) + 10, not RelayB)` | 증명됨 (1단계 귀납) |
| CHG-P3-A | 커넥터 A: 정지 버튼이 눌려 있으면 같은 주기에 전기가 끊겨 있고 차에 알려 주는 전류도 0이다 | `implies(StopBtnA, not RelayA and OfferA == 0)` | 증명됨 (1단계 귀납) |
| CHG-P3-B | 커넥터 B: 정지 버튼이 눌려 있으면 같은 주기에 전기가 끊겨 있고 차에 알려 주는 전류도 0이다 | `implies(StopBtnB, not RelayB and OfferB == 0)` | 증명됨 (1단계 귀납) |
| CHG-P4-A | 커넥터 A: 예약 시간 안(Window)이 아닐 때, 직전 주기에 정지 버튼이 눌려 있었으면, 이번 주기에 시작 버튼이 눌려 있지 않는 한 전기가 통하지 않는다 | `implies(not WindowA and pre(StopBtnA) and not StartBtnA, not RelayA)` | 증명됨 (2단계 귀납) |
| CHG-P4-B | 커넥터 B: 예약 시간 안(Window)이 아닐 때, 직전 주기에 정지 버튼이 눌려 있었으면, 이번 주기에 시작 버튼이 눌려 있지 않는 한 전기가 통하지 않는다 | `implies(not WindowB and pre(StopBtnB) and not StartBtnB, not RelayB)` | 증명됨 (2단계 귀납) |
| CHG-P5-A | 커넥터 A: 예약 시간 안(Window)이 아닐 때, 직전 주기에 표시등이 꺼짐, 꽂힘, 완료였으면, 이번 주기에 시작 버튼이 눌려 있지 않는 한 전기가 통하지 않는다 | `implies(not WindowA and pre(LampA) in {'Off','Plugged','Done'} and not StartBtnA, not RelayA)` | 증명됨 (2단계 귀납) |
| CHG-P5-B | 커넥터 B: 예약 시간 안(Window)이 아닐 때, 직전 주기에 표시등이 꺼짐, 꽂힘, 완료였으면, 이번 주기에 시작 버튼이 눌려 있지 않는 한 전기가 통하지 않는다 | `implies(not WindowB and pre(LampB) in {'Off','Plugged','Done'} and not StartBtnB, not RelayB)` | 증명됨 (2단계 귀납) |
| CHG-P6-A | 커넥터 A: 차가 충전을 요구하지 않으면 전기가 통하지 않는다 | `implies(CarA != 'Wants', not RelayA)` | 증명됨 (1단계 귀납) |
| CHG-P6-B | 커넥터 B: 차가 충전을 요구하지 않으면 전기가 통하지 않는다 | `implies(CarB != 'Wants', not RelayB)` | 증명됨 (1단계 귀납) |
| CHG-P7-A | 커넥터 A: 예약을 켜 둔 채 예약 시간 밖인 것(Closed)이 아닐 때, 다른 커넥터에 직전 주기에 전기가 통하지 않았고 다른 커넥터가 같은 순간에 충전할 수 있게 된 것도 아니며(Can이 아님), 쉬는 중도 아니었고, 차가 충전을 요구하고 정지 버튼이 눌려 있지 않을 때 시작 버튼이 눌려 있고 직전 주기에는 눌려 있지 않았으면(전원을 켠 첫 주기에는 직전에 눌려 있었던 것으로 봄), 집 전류 센서가 정상이고 집 한도에서 집의 다른 전류를 뺀 것이 6A 이상이면(10.0A보다 작게 들어온 집 한도는 20A로 본다) 과전류 지속이 아닌 한 같은 주기에 전기가 통한다 | `implies(not ClosedA and not pre(RelayB) and not CanB and not pre(RestingA) and CarA == 'Wants' and not StopBtnA and StartBtnA and not pre(StartSeenA) and HomeOk and (HomeLimit if HomeLimit >= 100 else 200) - HomeLoad >= 60 and not OverTripA, RelayA)` | 증명됨 (1단계 귀납) |
| CHG-P7-B | 커넥터 B: 예약을 켜 둔 채 예약 시간 밖인 것(Closed)이 아닐 때, 다른 커넥터에 직전 주기에 전기가 통하지 않았고 다른 커넥터가 같은 순간에 충전할 수 있게 된 것도 아니며(Can이 아님), 쉬는 중도 아니었고, 차가 충전을 요구하고 정지 버튼이 눌려 있지 않을 때 시작 버튼이 눌려 있고 직전 주기에는 눌려 있지 않았으면(전원을 켠 첫 주기에는 직전에 눌려 있었던 것으로 봄), 집 전류 센서가 정상이고 집 한도에서 집의 다른 전류를 뺀 것이 6A 이상이면(10.0A보다 작게 들어온 집 한도는 20A로 본다) 과전류 지속이 아닌 한 같은 주기에 전기가 통한다 | `implies(not ClosedB and not pre(RelayA) and not CanA and not pre(RestingB) and CarB == 'Wants' and not StopBtnB and StartBtnB and not pre(StartSeenB) and HomeOk and (HomeLimit if HomeLimit >= 100 else 200) - HomeLoad >= 60 and not OverTripB, RelayB)` | 증명됨 (1단계 귀납) |
| CHG-P8-A | 커넥터 A: 예약을 켜 둔 채 예약 시간 밖인 것(Closed)이 아닐 때, 직전 주기에 전기가 통했고 차가 계속 충전을 요구하며, 집 전류 센서가 정상이고 집 한도에서 집의 다른 전류를 뺀 것이 6A 이상이면(10.0A보다 작게 들어온 집 한도는 20A로 본다), 정지 버튼이나 과전류 지속이 아닌 한 다른 커넥터와 관계없이 전기가 계속 통한다 | `implies(not ClosedA and pre(RelayA) and CarA == 'Wants' and HomeOk and (HomeLimit if HomeLimit >= 100 else 200) - HomeLoad >= 60 and not StopBtnA and not OverTripA, RelayA)` | 증명됨 (2단계 귀납) |
| CHG-P8-B | 커넥터 B: 예약을 켜 둔 채 예약 시간 밖인 것(Closed)이 아닐 때, 직전 주기에 전기가 통했고 차가 계속 충전을 요구하며, 집 전류 센서가 정상이고 집 한도에서 집의 다른 전류를 뺀 것이 6A 이상이면(10.0A보다 작게 들어온 집 한도는 20A로 본다), 정지 버튼이나 과전류 지속이 아닌 한 다른 커넥터와 관계없이 전기가 계속 통한다 | `implies(not ClosedB and pre(RelayB) and CarB == 'Wants' and HomeOk and (HomeLimit if HomeLimit >= 100 else 200) - HomeLoad >= 60 and not StopBtnB and not OverTripB, RelayB)` | 증명됨 (2단계 귀납) |
| CHG-P9-A | 커넥터 A: 차가 다 찼다고 하면 같은 주기에 전기가 끊겨 있고 완료 표시가 켜져 있다 | `implies(CarA == 'Full', not RelayA and LampA == 'Done')` | 증명됨 (1단계 귀납) |
| CHG-P9-B | 커넥터 B: 차가 다 찼다고 하면 같은 주기에 전기가 끊겨 있고 완료 표시가 켜져 있다 | `implies(CarB == 'Full', not RelayB and LampB == 'Done')` | 증명됨 (1단계 귀납) |
| CHG-P10 | 두 커넥터 모두, 차에 알려 주는 전류는 0이거나 6A 이상이다. 다만 두 커넥터에 모두 전기가 통하거나 다른 커넥터가 1초 안에 붙을 차례일 때(Both)는 3A 이상이다 | `(OfferA == 0 or OfferA >= 60 or (Both and OfferA >= 30)) and (OfferB == 0 or OfferB >= 60 or (Both and OfferB >= 30))` | 증명됨 (2단계 귀납) |
| CHG-P11-A | 커넥터 A: 완료 표시는 차가 다시 요구하거나 차를 뽑거나 시작 버튼을 누르기 전에는 사라지지 않는다 | `implies(pre(LampA) == 'Done' and CarA in {'NotReady','Full'} and not StartBtnA, LampA == 'Done')` | 증명됨 (2단계 귀납) |
| CHG-P11-B | 커넥터 B: 완료 표시는 차가 다시 요구하거나 차를 뽑거나 시작 버튼을 누르기 전에는 사라지지 않는다 | `implies(pre(LampB) == 'Done' and CarB in {'NotReady','Full'} and not StartBtnB, LampB == 'Done')` | 증명됨 (2단계 귀납) |
| CHG-P12-A | 커넥터 A: 예약을 켜 둔 채 예약 시간 밖인 것(Closed)이 아닐 때, 충전 중이던 차가 준비 안 됨으로 바뀌면 시작 버튼이 눌려 있지 않는 한 같은 주기에 꽂힘 표시가 되고 전기가 끊긴다 | `implies(not ClosedA and pre(RelayA) and CarA == 'NotReady' and not StartBtnA, not RelayA and LampA == 'Plugged')` | 증명됨 (2단계 귀납) |
| CHG-P12-B | 커넥터 B: 예약을 켜 둔 채 예약 시간 밖인 것(Closed)이 아닐 때, 충전 중이던 차가 준비 안 됨으로 바뀌면 시작 버튼이 눌려 있지 않는 한 같은 주기에 꽂힘 표시가 되고 전기가 끊긴다 | `implies(not ClosedB and pre(RelayB) and CarB == 'NotReady' and not StartBtnB, not RelayB and LampB == 'Plugged')` | 증명됨 (2단계 귀납) |
| CHG-P13-A | 커넥터 A: 예약이 꺼져 있을 때, 쉬는 중도 전기를 붙일 차례를 기다리는 중(직전 주기의 JoinLeft가 0보다 큼)도 아니고 차가 준비되기를 기다리는 기다림 표시 중 이미 600주기(60.0초)를 기다렸고 시작 버튼이 눌려 있지 않으면, 차가 요구하더라도 전기가 통하지 않고 기다림 표시도 끝난다 | `implies(not SchedOnA and pre(LampA) == 'Waiting' and not pre(RestingA) and pre(JoinLeftA) == 0 and pre(WaitCountA) >= 600 and not StartBtnA, not RelayA and LampA != 'Waiting')` | 증명됨 (2단계 귀납) |
| CHG-P13-B | 커넥터 B: 예약이 꺼져 있을 때, 쉬는 중도 전기를 붙일 차례를 기다리는 중(직전 주기의 JoinLeft가 0보다 큼)도 아니고 차가 준비되기를 기다리는 기다림 표시 중 이미 600주기(60.0초)를 기다렸고 시작 버튼이 눌려 있지 않으면, 차가 요구하더라도 전기가 통하지 않고 기다림 표시도 끝난다 | `implies(not SchedOnB and pre(LampB) == 'Waiting' and not pre(RestingB) and pre(JoinLeftB) == 0 and pre(WaitCountB) >= 600 and not StartBtnB, not RelayB and LampB != 'Waiting')` | 증명됨 (2단계 귀납) |
| CHG-P14-A | 커넥터 A: 예약을 켜 둔 채 예약 시간 밖인 것(Closed)이 아닐 때, 다른 커넥터에 직전 주기에 전기가 통하지 않았고 다른 커넥터가 같은 순간에 충전할 수 있게 된 것도 아니며(Can이 아님), 차가 충전을 요구하며 집 전류 센서가 정상이고 집 한도에서 집의 다른 전류를 뺀 것이 6A 이상일 때(10.0A보다 작게 들어온 집 한도는 20A로 본다), 시작 버튼을 누른 채 정지 버튼으로 충전을 끊고 두 버튼을 계속 누르고 있던 상태(직전 주기의 HeldStart)에서 시작 버튼은 그대로 두고 정지 버튼만 떼면 같은 주기에 전기가 통한다 | `implies(not ClosedA and not pre(RelayB) and not CanB and CarA == 'Wants' and HomeOk and (HomeLimit if HomeLimit >= 100 else 200) - HomeLoad >= 60 and pre(HeldStartA) and StartBtnA and not StopBtnA, RelayA)` | 증명됨 (2단계 귀납) |
| CHG-P14-B | 커넥터 B: 예약을 켜 둔 채 예약 시간 밖인 것(Closed)이 아닐 때, 다른 커넥터에 직전 주기에 전기가 통하지 않았고 다른 커넥터가 같은 순간에 충전할 수 있게 된 것도 아니며(Can이 아님), 차가 충전을 요구하며 집 전류 센서가 정상이고 집 한도에서 집의 다른 전류를 뺀 것이 6A 이상일 때(10.0A보다 작게 들어온 집 한도는 20A로 본다), 시작 버튼을 누른 채 정지 버튼으로 충전을 끊고 두 버튼을 계속 누르고 있던 상태(직전 주기의 HeldStart)에서 시작 버튼은 그대로 두고 정지 버튼만 떼면 같은 주기에 전기가 통한다 | `implies(not ClosedB and not pre(RelayA) and not CanA and CarB == 'Wants' and HomeOk and (HomeLimit if HomeLimit >= 100 else 200) - HomeLoad >= 60 and pre(HeldStartB) and StartBtnB and not StopBtnB, RelayB)` | 증명됨 (2단계 귀납) |
| CHG-P15-A | 커넥터 A: 예약 시간 안(Window)이 아닐 때, 직전 주기에도 이번 주기에도 시작 버튼이 눌려 있었고(전원을 켠 첫 주기에는 직전에 눌려 있었던 것으로 봄), 직전 주기에 전기가 끊겨 있었고 기다림 표시도 아니었으며, 시작 버튼을 누른 채 정지 버튼으로 충전을 끊고 두 버튼을 계속 누르고 있던 상태(직전 주기의 HeldStart)도 아니었으면, 전기가 통하지 않는다 | `implies(not WindowA and pre(StartSeenA) and StartBtnA and not pre(RelayA) and pre(LampA) != 'Waiting' and not pre(HeldStartA), not RelayA)` | 증명됨 (2단계 귀납) |
| CHG-P15-B | 커넥터 B: 예약 시간 안(Window)이 아닐 때, 직전 주기에도 이번 주기에도 시작 버튼이 눌려 있었고(전원을 켠 첫 주기에는 직전에 눌려 있었던 것으로 봄), 직전 주기에 전기가 끊겨 있었고 기다림 표시도 아니었으며, 시작 버튼을 누른 채 정지 버튼으로 충전을 끊고 두 버튼을 계속 누르고 있던 상태(직전 주기의 HeldStart)도 아니었으면, 전기가 통하지 않는다 | `implies(not WindowB and pre(StartSeenB) and StartBtnB and not pre(RelayB) and pre(LampB) != 'Waiting' and not pre(HeldStartB), not RelayB)` | 증명됨 (2단계 귀납) |
| CHG-P16-A | 커넥터 A: 직전 주기에 전기가 끊겨 있었고 시작 버튼을 누른 채 정지 버튼으로 충전을 끊고 있던 상태(직전 주기의 HeldStart)도 아니었으면, 이번 주기에 정지 버튼을 눌러도 그런 상태가 되지 않는다 | `implies(not pre(RelayA) and not pre(HeldStartA), not HeldStartA)` | 증명됨 (1단계 귀납) |
| CHG-P16-B | 커넥터 B: 직전 주기에 전기가 끊겨 있었고 시작 버튼을 누른 채 정지 버튼으로 충전을 끊고 있던 상태(직전 주기의 HeldStart)도 아니었으면, 이번 주기에 정지 버튼을 눌러도 그런 상태가 되지 않는다 | `implies(not pre(RelayB) and not pre(HeldStartB), not HeldStartB)` | 증명됨 (1단계 귀납) |
| CHG-P17 | 어느 커넥터에든 전기가 통하는 동안 두 차에 알려 준 전류와 집의 다른 전류를 모두 합쳐 집 한도를 넘지 않는다. 집의 다른 전류는 센서가 정상이면 이번 값, 이상하면(0~100A를 벗어남) 마지막 정상값이다(10.0A보다 작게 들어온 집 한도는 20A로 본다) | `implies(RelayA or RelayB, (HomeLoad if HomeOk else pre(LastLoad)) + OfferA + OfferB <= (HomeLimit if HomeLimit >= 100 else 200))` | 증명됨 (1단계 귀납) |
| CHG-P19-A | 커넥터 A: 집 전류 센서가 이미 600주기(60초) 동안 이상했거나 전원을 켠 뒤 정상값을 받은 적이 없고, 이번 주기에도 이상하면(0~100A를 벗어남) 전기가 통하지 않는다 | `implies((HomeLoad < 0 or HomeLoad > 1000) and pre(BadCount) >= 600, not RelayA)` | 증명됨 (1단계 귀납) |
| CHG-P19-B | 커넥터 B: 집 전류 센서가 이미 600주기(60초) 동안 이상했거나 전원을 켠 뒤 정상값을 받은 적이 없고, 이번 주기에도 이상하면(0~100A를 벗어남) 전기가 통하지 않는다 | `implies((HomeLoad < 0 or HomeLoad > 1000) and pre(BadCount) >= 600, not RelayB)` | 증명됨 (1단계 귀납) |
| CHG-P20-A | 커넥터 A: 전기가 통하는 동안 차에 알려 준 전류는 다음 가운데 하나이다. 자기 케이블이 버티는 값과 같다. 둘로 나눌 때(Both) 다른 케이블이 버티는 값과 같거나, 두 배 하여 집의 다른 전류와 합치면 집 한도와 같거나 0.1A만 모자란다. 둘로 나누지 않을 때 집의 다른 전류와 합치면 집 한도와 같다. 직전 주기에 자기에게 전기가 통했고 그때 내준 전류보다 0.1A 많거나, 둘로 나누지 않으면서 그때 5.9A보다 적다가 6A로 올라가는 중이다. 둘로 나눌 때 직전 주기에 다른 커넥터에 전기가 통했고 그때 그 커넥터에 내준 전류보다 0.1A 많아 함께 올라가는 중이다. 집의 다른 전류는 센서가 이상하면 마지막 정상값이다(10.0A보다 작게 들어온 집 한도는 20A로 본다) | `implies(RelayA, OfferA == CableA or (Both and (OfferA == CableB or 2 * OfferA + (HomeLoad if HomeOk else pre(LastLoad)) == (HomeLimit if HomeLimit >= 100 else 200) or 2 * OfferA + (HomeLoad if HomeOk else pre(LastLoad)) == (HomeLimit if HomeLimit >= 100 else 200) - 1)) or (not Both and OfferA + (HomeLoad if HomeOk else pre(LastLoad)) == (HomeLimit if HomeLimit >= 100 else 200)) or (pre(RelayA) and (OfferA == pre(OfferA) + 1 or (not Both and OfferA == 60 and pre(OfferA) < 59))) or (Both and pre(RelayB) and OfferA == pre(OfferB) + 1))` | 증명됨 (1단계 귀납) |
| CHG-P20-B | 커넥터 B: 전기가 통하는 동안 차에 알려 준 전류는 다음 가운데 하나이다. 자기 케이블이 버티는 값과 같다. 둘로 나눌 때(Both) 다른 케이블이 버티는 값과 같거나, 두 배 하여 집의 다른 전류와 합치면 집 한도와 같거나 0.1A만 모자란다. 둘로 나누지 않을 때 집의 다른 전류와 합치면 집 한도와 같다. 직전 주기에 자기에게 전기가 통했고 그때 내준 전류보다 0.1A 많거나, 둘로 나누지 않으면서 그때 5.9A보다 적다가 6A로 올라가는 중이다. 둘로 나눌 때 직전 주기에 다른 커넥터에 전기가 통했고 그때 그 커넥터에 내준 전류보다 0.1A 많아 함께 올라가는 중이다. 집의 다른 전류는 센서가 이상하면 마지막 정상값이다(10.0A보다 작게 들어온 집 한도는 20A로 본다) | `implies(RelayB, OfferB == CableB or (Both and (OfferB == CableA or 2 * OfferB + (HomeLoad if HomeOk else pre(LastLoad)) == (HomeLimit if HomeLimit >= 100 else 200) or 2 * OfferB + (HomeLoad if HomeOk else pre(LastLoad)) == (HomeLimit if HomeLimit >= 100 else 200) - 1)) or (not Both and OfferB + (HomeLoad if HomeOk else pre(LastLoad)) == (HomeLimit if HomeLimit >= 100 else 200)) or (pre(RelayB) and (OfferB == pre(OfferB) + 1 or (not Both and OfferB == 60 and pre(OfferB) < 59))) or (Both and pre(RelayA) and OfferB == pre(OfferA) + 1))` | 증명됨 (1단계 귀납) |
| CHG-P21-A | 커넥터 A: 예약을 켜 둔 채 예약 시간 밖인 것(Closed)이 아닐 때, 쉬는 중에는 차가 요구하든 준비 안 됨이든 정지 버튼이나 시작 버튼이 눌리지 않는 한, 같은 주기에 전기가 통하거나 기다림 표시인 채 계속 쉰다 | `implies(not ClosedA and pre(RestingA) and CarA in {'Wants','NotReady'} and not StopBtnA and not StartBtnA, RelayA or (RestingA and LampA == 'Waiting'))` | 증명됨 (2단계 귀납) |
| CHG-P21-B | 커넥터 B: 예약을 켜 둔 채 예약 시간 밖인 것(Closed)이 아닐 때, 쉬는 중에는 차가 요구하든 준비 안 됨이든 정지 버튼이나 시작 버튼이 눌리지 않는 한, 같은 주기에 전기가 통하거나 기다림 표시인 채 계속 쉰다 | `implies(not ClosedB and pre(RestingB) and CarB in {'Wants','NotReady'} and not StopBtnB and not StartBtnB, RelayB or (RestingB and LampB == 'Waiting'))` | 증명됨 (2단계 귀납) |
| CHG-P22-A | 커넥터 A: 예약을 켜 둔 채 예약 시간 밖인 것(Closed)이 아닐 때, 다른 커넥터에 직전 주기에 전기가 통하지 않았고 다른 커넥터가 같은 순간에 충전할 수 있게 된 것도 아니며(Can이 아님), 쉬는 중 6A 이상의 여유가 이미 99주기 이어졌고 이번 주기에도 센서가 정상이며 집 한도에서 집의 다른 전류를 뺀 것이 6A 이상이고(10.0A보다 작게 들어온 집 한도는 20A로 본다), 1시간 안의 세 번째 쉼이 아니거나 이번이 쉬기 시작한 지 5분(3000주기) 이상이며, 차가 요구하고 정지 버튼과 시작 버튼이 눌리지 않으면, 시작 버튼을 누르지 않아도 전기가 통한다 | `implies(not ClosedA and not pre(RelayB) and not CanB and pre(RestingA) and pre(RoomCount) >= 99 and (not pre(LongRestA) or pre(RestAgeA) >= 2999) and CarA == 'Wants' and not StopBtnA and not StartBtnA and HomeOk and (HomeLimit if HomeLimit >= 100 else 200) - HomeLoad >= 60, RelayA)` | 증명됨 (2단계 귀납) |
| CHG-P22-B | 커넥터 B: 예약을 켜 둔 채 예약 시간 밖인 것(Closed)이 아닐 때, 다른 커넥터에 직전 주기에 전기가 통하지 않았고 다른 커넥터가 같은 순간에 충전할 수 있게 된 것도 아니며(Can이 아님), 쉬는 중 6A 이상의 여유가 이미 99주기 이어졌고 이번 주기에도 센서가 정상이며 집 한도에서 집의 다른 전류를 뺀 것이 6A 이상이고(10.0A보다 작게 들어온 집 한도는 20A로 본다), 1시간 안의 세 번째 쉼이 아니거나 이번이 쉬기 시작한 지 5분(3000주기) 이상이며, 차가 요구하고 정지 버튼과 시작 버튼이 눌리지 않으면, 시작 버튼을 누르지 않아도 전기가 통한다 | `implies(not ClosedB and not pre(RelayA) and not CanA and pre(RestingB) and pre(RoomCount) >= 99 and (not pre(LongRestB) or pre(RestAgeB) >= 2999) and CarB == 'Wants' and not StopBtnB and not StartBtnB and HomeOk and (HomeLimit if HomeLimit >= 100 else 200) - HomeLoad >= 60, RelayB)` | 증명됨 (2단계 귀납) |
| CHG-P23-A | 커넥터 A: 예약을 켜 둔 채 예약 시간 밖인 것(Closed)이 아닐 때, 쉬는 중이 아니었고 차가 충전을 요구하고 정지 버튼이 눌려 있지 않을 때 시작 버튼이 눌려 있고 직전 주기에는 눌려 있지 않았으며(전원을 켠 첫 주기에는 직전에 눌려 있었던 것으로 봄), 집 전류 센서가 정상이고 집 한도에서 집의 다른 전류를 뺀 것이 6A보다 적으면(10.0A보다 작게 들어온 집 한도는 20A로 본다), 과전류 지속이 아닌 한 전기는 끊긴 채 기다림 표시로 쉰다 | `implies(not ClosedA and not pre(RestingA) and CarA == 'Wants' and not StopBtnA and StartBtnA and not pre(StartSeenA) and HomeOk and (HomeLimit if HomeLimit >= 100 else 200) - HomeLoad < 60 and not OverTripA, not RelayA and RestingA and LampA == 'Waiting')` | 증명됨 (1단계 귀납) |
| CHG-P23-B | 커넥터 B: 예약을 켜 둔 채 예약 시간 밖인 것(Closed)이 아닐 때, 쉬는 중이 아니었고 차가 충전을 요구하고 정지 버튼이 눌려 있지 않을 때 시작 버튼이 눌려 있고 직전 주기에는 눌려 있지 않았으며(전원을 켠 첫 주기에는 직전에 눌려 있었던 것으로 봄), 집 전류 센서가 정상이고 집 한도에서 집의 다른 전류를 뺀 것이 6A보다 적으면(10.0A보다 작게 들어온 집 한도는 20A로 본다), 과전류 지속이 아닌 한 전기는 끊긴 채 기다림 표시로 쉰다 | `implies(not ClosedB and not pre(RestingB) and CarB == 'Wants' and not StopBtnB and StartBtnB and not pre(StartSeenB) and HomeOk and (HomeLimit if HomeLimit >= 100 else 200) - HomeLoad < 60 and not OverTripB, not RelayB and RestingB and LampB == 'Waiting')` | 증명됨 (1단계 귀납) |
| CHG-P24-A | 커넥터 A: 예약을 켜 둔 채 예약 시간 밖인 것(Closed)이 아닐 때, 직전 주기에 전기가 통했고 차가 계속 요구하는데 집 전류 센서가 이상해졌으면, 이상한 주기가 이번까지 600주기(60초) 이하이고 집 한도에서 마지막 정상값을 뺀 것이 6A 이상이면(10.0A보다 작게 들어온 집 한도는 20A로 본다), 정지 버튼이나 과전류 지속이 아닌 한 전기가 계속 통한다 | `implies(not ClosedA and pre(RelayA) and CarA == 'Wants' and not HomeOk and pre(BadCount) < 600 and (HomeLimit if HomeLimit >= 100 else 200) - pre(LastLoad) >= 60 and not StopBtnA and not OverTripA, RelayA)` | 증명됨 (2단계 귀납) |
| CHG-P24-B | 커넥터 B: 예약을 켜 둔 채 예약 시간 밖인 것(Closed)이 아닐 때, 직전 주기에 전기가 통했고 차가 계속 요구하는데 집 전류 센서가 이상해졌으면, 이상한 주기가 이번까지 600주기(60초) 이하이고 집 한도에서 마지막 정상값을 뺀 것이 6A 이상이면(10.0A보다 작게 들어온 집 한도는 20A로 본다), 정지 버튼이나 과전류 지속이 아닌 한 전기가 계속 통한다 | `implies(not ClosedB and pre(RelayB) and CarB == 'Wants' and not HomeOk and pre(BadCount) < 600 and (HomeLimit if HomeLimit >= 100 else 200) - pre(LastLoad) >= 60 and not StopBtnB and not OverTripB, RelayB)` | 증명됨 (2단계 귀납) |
| CHG-P25 | 두 커넥터에 모두 전기가 통하는 동안 두 차에 알려 준 전류가 똑같고, 그 전류는 두 케이블이 버티는 값을 모두 넘지 않는다 | `implies(RelayA and RelayB, OfferA == OfferB and OfferA <= CableA and OfferA <= CableB)` | 증명됨 (1단계 귀납) |
| CHG-P26-A | 커넥터 A: 전기가 통하는데 다른 커넥터의 차도 시작 요청이 살아 있고 충전을 요구하면, 다른 커넥터가 쉰 뒤의 10초나 5분을 채우는 중(직전 주기에 쉬는 중이었고 RestDone이 아님)이 아닌 한, 다른 커넥터에도 전기가 통하거나 30초 안에(다 찼던 차가 다시 시작한 것이면 10분 안에) 붙을 차례(Queued)이고 기다림 표시가 켜져 있다 | `implies(RelayA and RequestB and CarB == 'Wants' and (not pre(RestingB) or RestDoneB), RelayB or (QueuedB and LampB == 'Waiting'))` | 증명됨 (1단계 귀납) |
| CHG-P26-B | 커넥터 B: 전기가 통하는데 다른 커넥터의 차도 시작 요청이 살아 있고 충전을 요구하면, 다른 커넥터가 쉰 뒤의 10초나 5분을 채우는 중(직전 주기에 쉬는 중이었고 RestDone이 아님)이 아닌 한, 다른 커넥터에도 전기가 통하거나 30초 안에(다 찼던 차가 다시 시작한 것이면 10분 안에) 붙을 차례(Queued)이고 기다림 표시가 켜져 있다 | `implies(RelayB and RequestA and CarA == 'Wants' and (not pre(RestingA) or RestDoneA), RelayA or (QueuedA and LampA == 'Waiting'))` | 증명됨 (1단계 귀납) |
| CHG-P27-A | 커넥터 A: 다른 커넥터가 이미 충전 중인 옆에서 이 커넥터가 1초 안에 붙을 차례이면(JoinLeft가 1 이상 10 이하), 다른 커넥터에 내준 전류는 이미 이 커넥터에도 똑같이 주어도 집 한도와 두 케이블이 버티는 값을 넘지 않는 값이다. 집의 다른 전류는 센서가 이상하면 마지막 정상값이다(10.0A보다 작게 들어온 집 한도는 20A로 본다) | `implies(RelayB and 1 <= JoinLeftA and JoinLeftA <= 10, (HomeLoad if HomeOk else pre(LastLoad)) + 2 * OfferB <= (HomeLimit if HomeLimit >= 100 else 200) and OfferB <= CableA and OfferB <= CableB)` | 증명됨 (1단계 귀납) |
| CHG-P27-B | 커넥터 B: 다른 커넥터가 이미 충전 중인 옆에서 이 커넥터가 1초 안에 붙을 차례이면(JoinLeft가 1 이상 10 이하), 다른 커넥터에 내준 전류는 이미 이 커넥터에도 똑같이 주어도 집 한도와 두 케이블이 버티는 값을 넘지 않는 값이다. 집의 다른 전류는 센서가 이상하면 마지막 정상값이다(10.0A보다 작게 들어온 집 한도는 20A로 본다) | `implies(RelayA and 1 <= JoinLeftB and JoinLeftB <= 10, (HomeLoad if HomeOk else pre(LastLoad)) + 2 * OfferA <= (HomeLimit if HomeLimit >= 100 else 200) and OfferA <= CableB and OfferA <= CableA)` | 증명됨 (1단계 귀납) |
| CHG-P28-A | 커넥터 A: 집의 여유가 모자라 쉬는 동안(직전 주기의 Resting) 시작 버튼이 새로 눌리면 같은 주기에 전기가 끊겨 있고 기다림 표시가 끝난다 | `implies(pre(RestingA) and StartBtnA and not pre(StartSeenA), not RelayA and LampA != 'Waiting' and not RestingA)` | 증명됨 (1단계 귀납) |
| CHG-P28-B | 커넥터 B: 집의 여유가 모자라 쉬는 동안(직전 주기의 Resting) 시작 버튼이 새로 눌리면 같은 주기에 전기가 끊겨 있고 기다림 표시가 끝난다 | `implies(pre(RestingB) and StartBtnB and not pre(StartSeenB), not RelayB and LampB != 'Waiting' and not RestingB)` | 증명됨 (1단계 귀납) |
| CHG-P29-A | 커넥터 A: 1시간 안의 세 번째나 그 뒤의 쉼이고(직전 주기의 LongRest) 이번 주기가 쉬기 시작한 지 5분(3000주기)이 되지 않았으면, 다른 커넥터가 충전 중이어도 전기가 통하지 않는다 | `implies(pre(RestingA) and pre(LongRestA) and pre(RestAgeA) < 2999, not RelayA)` | 증명됨 (2단계 귀납) |
| CHG-P29-B | 커넥터 B: 1시간 안의 세 번째나 그 뒤의 쉼이고(직전 주기의 LongRest) 이번 주기가 쉬기 시작한 지 5분(3000주기)이 되지 않았으면, 다른 커넥터가 충전 중이어도 전기가 통하지 않는다 | `implies(pre(RestingB) and pre(LongRestB) and pre(RestAgeB) < 2999, not RelayB)` | 증명됨 (2단계 귀납) |
| CHG-P30-A | 커넥터 A: 전기가 계속 통하는 동안 차에 알려 주는 전류는 한 주기에 0.1A(1초에 1.0A)보다 많이 늘지 않는다. 다만 6A보다 적던 것이 6A가 되는 것은 예외이다 | `implies(pre(RelayA) and RelayA, OfferA <= pre(OfferA) + 1 or OfferA == 60)` | 증명됨 (1단계 귀납) |
| CHG-P30-B | 커넥터 B: 전기가 계속 통하는 동안 차에 알려 주는 전류는 한 주기에 0.1A(1초에 1.0A)보다 많이 늘지 않는다. 다만 6A보다 적던 것이 6A가 되는 것은 예외이다 | `implies(pre(RelayB) and RelayB, OfferB <= pre(OfferB) + 1 or OfferB == 60)` | 증명됨 (1단계 귀납) |
| CHG-P31 | 어느 커넥터도 예약을 켜 둔 채 예약 시간 밖인 것(Closed)이 아니고 다 찼던 차의 10분(RefillLeft)이 어느 커넥터에도 남지 않았을 때, 두 커넥터가 함께 쉬다가 여유가 이미 99주기 이어졌고, 저마다 1시간 안의 세 번째 쉼이 아니거나 이번이 쉬기 시작한 지 5분(3000주기) 이상이며, 두 차가 요구하고 어느 버튼도 눌리지 않았고 센서가 정상이며 집 한도에서 집의 다른 전류를 뺀 것이 12A 이상이면(10.0A보다 작게 들어온 집 한도는 20A로 본다) 같은 주기에 A에 전기가 통하고 B는 전기가 통하지 않은 채 10초(100주기) 뒤에 붙을 차례가 된다 | `implies(not ClosedA and not ClosedB and RefillLeftA == 0 and RefillLeftB == 0 and pre(RestingA) and pre(RestingB) and pre(RoomCount) >= 99 and (not pre(LongRestA) or pre(RestAgeA) >= 2999) and (not pre(LongRestB) or pre(RestAgeB) >= 2999) and CarA == 'Wants' and CarB == 'Wants' and not StopBtnA and not StopBtnB and not StartBtnA and not StartBtnB and HomeOk and (HomeLimit if HomeLimit >= 100 else 200) - HomeLoad >= 120, RelayA and not RelayB and JoinLeftB == 100)` | 증명됨 (2단계 귀납) |
| CHG-P35 | 어느 커넥터도 예약을 켜 둔 채 예약 시간 밖인 것(Closed)이 아니고 다 찼던 차의 10분(RefillLeft)이 어느 커넥터에도 남지 않았을 때, 두 커넥터가 함께 쉬다가 여유가 이미 99주기 이어졌고, 저마다 1시간 안의 세 번째 쉼이 아니거나 이번이 쉬기 시작한 지 5분(3000주기) 이상이며, 두 차가 요구하고 어느 버튼도 눌리지 않았고 센서가 정상이며 집 한도에서 집의 다른 전류를 뺀 것이 6A 이상 12A 미만이면(10.0A보다 작게 들어온 집 한도는 20A로 본다) 같은 주기에 두 커넥터에 모두 전기가 통하고 두 차에 알려 준 전류가 같다 | `implies(not ClosedA and not ClosedB and RefillLeftA == 0 and RefillLeftB == 0 and pre(RestingA) and pre(RestingB) and pre(RoomCount) >= 99 and (not pre(LongRestA) or pre(RestAgeA) >= 2999) and (not pre(LongRestB) or pre(RestAgeB) >= 2999) and CarA == 'Wants' and CarB == 'Wants' and not StopBtnA and not StopBtnB and not StartBtnA and not StartBtnB and HomeOk and (HomeLimit if HomeLimit >= 100 else 200) - HomeLoad >= 60 and (HomeLimit if HomeLimit >= 100 else 200) - HomeLoad < 120, RelayA and RelayB and OfferA == OfferB)` | 증명됨 (2단계 귀납) |
| CHG-P32-A | 커넥터 A: 다른 커넥터가 이미 충전 중이고 계속 충전할 수 있으며(Can), 이 커넥터가 붙을 차례까지 한 주기 남았고(직전 주기의 JoinLeft가 1) 이번 주기에도 충전할 수 있으면(Can), 같은 주기에 전기가 통한다 | `implies(pre(RelayB) and CanB and CanA and pre(JoinLeftA) == 1, RelayA)` | 증명됨 (1단계 귀납) |
| CHG-P32-B | 커넥터 B: 다른 커넥터가 이미 충전 중이고 계속 충전할 수 있으며(Can), 이 커넥터가 붙을 차례까지 한 주기 남았고(직전 주기의 JoinLeft가 1) 이번 주기에도 충전할 수 있으면(Can), 같은 주기에 전기가 통한다 | `implies(pre(RelayA) and CanA and CanB and pre(JoinLeftB) == 1, RelayB)` | 증명됨 (1단계 귀납) |
| CHG-P34 | 다 찼던 차의 10분(RefillLeft)이 어느 커넥터에도 남지 않았을 때, 두 커넥터 모두 전기가 통하지 않다가 두 시작 버튼이 같은 주기에 눌려(StartPress) 둘 다 충전할 수 있게 되면(Can) A에는 바로 전기가 통하고 B는 30초(300주기) 뒤에 붙을 차례가 된다 | `implies(RefillLeftA == 0 and RefillLeftB == 0 and not pre(RelayA) and not pre(RelayB) and CanA and CanB and StartPressA and StartPressB, RelayA and not RelayB and JoinLeftB == 300)` | 증명됨 (1단계 귀납) |
| CHG-P33 | 다 찼던 차의 10분(RefillLeft)이 어느 커넥터에도 남지 않았을 때, 두 커넥터 모두 전기가 통하지 않다가 같은 주기에 충전할 수 있게 되면(Can) A에는 바로 전기가 통하고, B에는 두 시작 버튼이 같은 주기에 눌린 것(StartPress)도 아니고 집의 여유가 12A 이상인 것도 아닐 때만 바로 통한다 | `implies(RefillLeftA == 0 and RefillLeftB == 0 and not pre(RelayA) and not pre(RelayB) and CanA and CanB, RelayA and iff(RelayB, Room < 120 and not (StartPressA and StartPressB)))` | 증명됨 (1단계 귀납) |
| CHG-P36-A | 커넥터 A: 예약을 켜 두었는데 지금 시각이 시작 시각부터 끝 시각 바로 앞까지(끝이 시작보다 작으면 자정을 넘김, 둘이 같으면 그런 시각 없음)가 아니면 전기가 통하지 않고 차에 알려 주는 전류도 0이다 | `implies(SchedOnA and not ((Clock >= SchedStartA and Clock < SchedEndA) if SchedStartA <= SchedEndA else (Clock >= SchedStartA or Clock < SchedEndA)), not RelayA and OfferA == 0)` | 증명됨 (1단계 귀납) |
| CHG-P36-B | 커넥터 B: 예약을 켜 두었는데 지금 시각이 시작 시각부터 끝 시각 바로 앞까지(끝이 시작보다 작으면 자정을 넘김, 둘이 같으면 그런 시각 없음)가 아니면 전기가 통하지 않고 차에 알려 주는 전류도 0이다 | `implies(SchedOnB and not ((Clock >= SchedStartB and Clock < SchedEndB) if SchedStartB <= SchedEndB else (Clock >= SchedStartB or Clock < SchedEndB)), not RelayB and OfferB == 0)` | 증명됨 (1단계 귀납) |
| CHG-P37-A | 커넥터 A: 예약을 켜 두었고 지금 시각이 시작 시각부터 끝 시각 바로 앞까지(끝이 시작보다 작으면 자정을 넘김, 둘이 같으면 그런 시각 없음)이며, 차가 충전을 요구하고 예약을 건너뛰는 중(Skip)이 아니고 쉬는 중도 아니었으며, 집 전류 센서가 정상이고 집 한도에서 집의 다른 전류를 뺀 것이 6A 이상이고(10.0A보다 작게 들어온 집 한도는 20A로 본다), 다른 커넥터에 직전 주기에 전기가 통하지 않았고 같은 순간에 충전할 수 있게 된 것도 아니면(Can이 아님), 시작 버튼과 관계없이 같은 주기에 전기가 통한다 | `implies(SchedOnA and ((Clock >= SchedStartA and Clock < SchedEndA) if SchedStartA <= SchedEndA else (Clock >= SchedStartA or Clock < SchedEndA)) and CarA == 'Wants' and not SkipA and not pre(RestingA) and HomeOk and (HomeLimit if HomeLimit >= 100 else 200) - HomeLoad >= 60 and not pre(RelayB) and not CanB, RelayA)` | 증명됨 (1단계 귀납) |
| CHG-P37-B | 커넥터 B: 예약을 켜 두었고 지금 시각이 시작 시각부터 끝 시각 바로 앞까지(끝이 시작보다 작으면 자정을 넘김, 둘이 같으면 그런 시각 없음)이며, 차가 충전을 요구하고 예약을 건너뛰는 중(Skip)이 아니고 쉬는 중도 아니었으며, 집 전류 센서가 정상이고 집 한도에서 집의 다른 전류를 뺀 것이 6A 이상이고(10.0A보다 작게 들어온 집 한도는 20A로 본다), 다른 커넥터에 직전 주기에 전기가 통하지 않았고 같은 순간에 충전할 수 있게 된 것도 아니면(Can이 아님), 시작 버튼과 관계없이 같은 주기에 전기가 통한다 | `implies(SchedOnB and ((Clock >= SchedStartB and Clock < SchedEndB) if SchedStartB <= SchedEndB else (Clock >= SchedStartB or Clock < SchedEndB)) and CarB == 'Wants' and not SkipB and not pre(RestingB) and HomeOk and (HomeLimit if HomeLimit >= 100 else 200) - HomeLoad >= 60 and not pre(RelayA) and not CanA, RelayB)` | 증명됨 (1단계 귀납) |
| CHG-P38-A | 커넥터 A: 예약 시간 안(Window)이고 예약을 건너뛰는 중(Skip)이 아니며 차가 충전을 요구하면, 전기가 통하거나, 기다림 표시인 채 전기를 붙일 차례를 기다리거나(Queued) 쉰다(Resting) | `implies(WindowA and not SkipA and CarA == 'Wants', RelayA or ((QueuedA or RestingA) and LampA == 'Waiting'))` | 증명됨 (1단계 귀납) |
| CHG-P38-B | 커넥터 B: 예약 시간 안(Window)이고 예약을 건너뛰는 중(Skip)이 아니며 차가 충전을 요구하면, 전기가 통하거나, 기다림 표시인 채 전기를 붙일 차례를 기다리거나(Queued) 쉰다(Resting) | `implies(WindowB and not SkipB and CarB == 'Wants', RelayB or ((QueuedB or RestingB) and LampB == 'Waiting'))` | 증명됨 (1단계 귀납) |
| CHG-P39-A | 커넥터 A: 예약 시간 안(Window)에서 차가 충전을 요구하는데, 전기를 붙일 차례를 기다리는 것(Queued)도 아니면서 쉬고 있으면(Resting), 집의 여유가 6A보다 적거나, 여유가 이어진 지 10초(100주기)가 되지 않았거나, 1시간 안의 세 번째나 그 뒤의 쉼이면서 쉬기 시작한 지 5분(3000주기)이 되지 않은 것이다 | `implies(WindowA and CarA == 'Wants' and RestingA and not QueuedA, not RoomOk or RoomCount < 100 or (LongRestA and RestAgeA < 3000))` | 증명됨 (1단계 귀납) |
| CHG-P39-B | 커넥터 B: 예약 시간 안(Window)에서 차가 충전을 요구하는데, 전기를 붙일 차례를 기다리는 것(Queued)도 아니면서 쉬고 있으면(Resting), 집의 여유가 6A보다 적거나, 여유가 이어진 지 10초(100주기)가 되지 않았거나, 1시간 안의 세 번째나 그 뒤의 쉼이면서 쉬기 시작한 지 5분(3000주기)이 되지 않은 것이다 | `implies(WindowB and CarB == 'Wants' and RestingB and not QueuedB, not RoomOk or RoomCount < 100 or (LongRestB and RestAgeB < 3000))` | 증명됨 (1단계 귀납) |
| CHG-P40-A | 커넥터 A: 예약이 켜져 있고 시작 시각과 끝 시각이 다르며 예약을 건너뛰는 중(Skip)이 아니고, 차가 준비 안 됨이거나 요구하고 있으며 완료 기록(Finished)이 없고 전기가 통하지 않으면 기다림 표시가 켜져 있다 | `implies(SchedOnA and SchedStartA != SchedEndA and not SkipA and CarA in {'NotReady','Wants'} and not FinishedA and not RelayA, LampA == 'Waiting')` | 증명됨 (1단계 귀납) |
| CHG-P40-B | 커넥터 B: 예약이 켜져 있고 시작 시각과 끝 시각이 다르며 예약을 건너뛰는 중(Skip)이 아니고, 차가 준비 안 됨이거나 요구하고 있으며 완료 기록(Finished)이 없고 전기가 통하지 않으면 기다림 표시가 켜져 있다 | `implies(SchedOnB and SchedStartB != SchedEndB and not SkipB and CarB in {'NotReady','Wants'} and not FinishedB and not RelayB, LampB == 'Waiting')` | 증명됨 (1단계 귀납) |
| CHG-P41-A | 커넥터 A: 예약을 건너뛰는 중(Skip)에는 살아 있는 시작 요청이 없다. 또 직전 주기에 예약을 건너뛰는 중(Skip)이었고 예약이 켜져 있으며 차가 꽂혀 있고 예약 시작 시각과 끝 시각이 직전 주기와 같으면, 이번 주기에 시작 버튼이 눌려 있지 않는 한 전기가 통하지 않는다 | `not (SkipA and RequestA) and implies(pre(SkipA) and SchedOnA and SchedStartA == pre(SchedStartA) and SchedEndA == pre(SchedEndA) and CarA != 'NoCar' and not StartBtnA, not RelayA)` | 증명됨 (2단계 귀납) |
| CHG-P41-B | 커넥터 B: 예약을 건너뛰는 중(Skip)에는 살아 있는 시작 요청이 없다. 또 직전 주기에 예약을 건너뛰는 중(Skip)이었고 예약이 켜져 있으며 차가 꽂혀 있고 예약 시작 시각과 끝 시각이 직전 주기와 같으면, 이번 주기에 시작 버튼이 눌려 있지 않는 한 전기가 통하지 않는다 | `not (SkipB and RequestB) and implies(pre(SkipB) and SchedOnB and SchedStartB == pre(SchedStartB) and SchedEndB == pre(SchedEndB) and CarB != 'NoCar' and not StartBtnB, not RelayB)` | 증명됨 (2단계 귀납) |
| CHG-P42-A | 커넥터 A: 정지 버튼이 눌려 있으면 같은 주기에 예약도 건너뛰는 중(Skip)이 된다 | `implies(StopBtnA, SkipA)` | 증명됨 (1단계 귀납) |
| CHG-P42-B | 커넥터 B: 정지 버튼이 눌려 있으면 같은 주기에 예약도 건너뛰는 중(Skip)이 된다 | `implies(StopBtnB, SkipB)` | 증명됨 (1단계 귀납) |
| CHG-P43-A | 커넥터 A: 두 커넥터에 모두 전기가 통하던 중, 차가 직전 주기에 내준 전류와 차가 마지막으로 지킨 전류(직전 주기의 Obeyed) 어느 쪽보다도 1.0A 넘게 많이 쓰고, 두 차가 실제로 쓰는 전류와 집의 다른 전류(센서가 이상하면 마지막 정상값)를 합쳐 집 한도를 넘으면(10.0A보다 작게 들어온 집 한도는 20A로 본다), 같은 주기에 전기가 끊긴다 | `implies(pre(RelayA) and pre(RelayB) and MeasA > max(pre(ObeyedA), pre(OfferA)) + 10 and (HomeLoad if HomeOk else pre(LastLoad)) + MeasA + MeasB > (HomeLimit if HomeLimit >= 100 else 200), not RelayA)` | 증명됨 (1단계 귀납) |
| CHG-P43-B | 커넥터 B: 두 커넥터에 모두 전기가 통하던 중, 차가 직전 주기에 내준 전류와 차가 마지막으로 지킨 전류(직전 주기의 Obeyed) 어느 쪽보다도 1.0A 넘게 많이 쓰고, 두 차가 실제로 쓰는 전류와 집의 다른 전류(센서가 이상하면 마지막 정상값)를 합쳐 집 한도를 넘으면(10.0A보다 작게 들어온 집 한도는 20A로 본다), 같은 주기에 전기가 끊긴다 | `implies(pre(RelayB) and pre(RelayA) and MeasB > max(pre(ObeyedB), pre(OfferB)) + 10 and (HomeLoad if HomeOk else pre(LastLoad)) + MeasA + MeasB > (HomeLimit if HomeLimit >= 100 else 200), not RelayB)` | 증명됨 (1단계 귀납) |
| CHG-P44-A | 커넥터 A: 직전 주기에 전기가 통했고 다른 커넥터가 넘겨 써서 집 한도를 넘겨(Surge) 끊긴 주기에도 이 커넥터에 전기가 통하면, 차에 알려 주는 전류는 케이블이 버티는 값이나 집의 여유(Room) 때문이 아닌 한 직전 주기보다 낮아지지 않는다 | `implies(pre(RelayA) and SurgeB and RelayA, OfferA >= min(min(pre(OfferA), CableA), Room))` | 증명됨 (1단계 귀납) |
| CHG-P44-B | 커넥터 B: 직전 주기에 전기가 통했고 다른 커넥터가 넘겨 써서 집 한도를 넘겨(Surge) 끊긴 주기에도 이 커넥터에 전기가 통하면, 차에 알려 주는 전류는 케이블이 버티는 값이나 집의 여유(Room) 때문이 아닌 한 직전 주기보다 낮아지지 않는다 | `implies(pre(RelayB) and SurgeA and RelayB, OfferB >= min(min(pre(OfferB), CableB), Room))` | 증명됨 (1단계 귀납) |
| CHG-P45-A | 커넥터 A: 다 찼던 차(WasFull)가 다른 커넥터가 충전 중일 때 새로 시작을 받아 둘 다 충전할 수 있으면(Can), 다른 커넥터에는 전기가 계속 통하고 이 커넥터는 전기가 통하지 않은 채 10분(6000주기) 뒤에 붙을 차례가 된다 | `implies(not pre(RequestA) and WasFullA and pre(RelayB) and pre(JoinLeftA) == 0 and not pre(RelayA) and CanA and CanB, not RelayA and JoinLeftA == 6000 and RelayB)` | 증명됨 (1단계 귀납) |
| CHG-P45-B | 커넥터 B: 다 찼던 차(WasFull)가 다른 커넥터가 충전 중일 때 새로 시작을 받아 둘 다 충전할 수 있으면(Can), 다른 커넥터에는 전기가 계속 통하고 이 커넥터는 전기가 통하지 않은 채 10분(6000주기) 뒤에 붙을 차례가 된다 | `implies(not pre(RequestB) and WasFullB and pre(RelayA) and pre(JoinLeftB) == 0 and not pre(RelayB) and CanA and CanB, not RelayB and JoinLeftB == 6000 and RelayA)` | 증명됨 (1단계 귀납) |
| CHG-P46-A | 커넥터 A: 예약을 켜 둔 채 예약 시간 밖인 것(Closed)이 아닐 때, 두 커넥터에 모두 전기가 통하던 중 차가 내준 전류를 넘겨 써도, 두 차가 실제로 쓰는 전류와 집의 다른 전류를 합쳐 집 한도를 넘지 않고(10.0A보다 작게 들어온 집 한도는 20A로 본다) 넘겨 쓴 것이 아직 5초(50주기)를 넘기지 않았으면(직전 주기의 OverCount가 50보다 작음), 집 전류 센서가 정상이고 집 한도에서 집의 다른 전류를 뺀 것이 6A 이상이고 차가 계속 요구하며 정지 버튼이 눌려 있지 않은 한 전기가 계속 통한다 | `implies(not ClosedA and pre(RelayA) and pre(RelayB) and HomeOk and HomeLoad + MeasA + MeasB <= (HomeLimit if HomeLimit >= 100 else 200) and pre(OverCountA) < 50 and (HomeLimit if HomeLimit >= 100 else 200) - HomeLoad >= 60 and CarA == 'Wants' and not StopBtnA, RelayA)` | 증명됨 (2단계 귀납) |
| CHG-P46-B | 커넥터 B: 예약을 켜 둔 채 예약 시간 밖인 것(Closed)이 아닐 때, 두 커넥터에 모두 전기가 통하던 중 차가 내준 전류를 넘겨 써도, 두 차가 실제로 쓰는 전류와 집의 다른 전류를 합쳐 집 한도를 넘지 않고(10.0A보다 작게 들어온 집 한도는 20A로 본다) 넘겨 쓴 것이 아직 5초(50주기)를 넘기지 않았으면(직전 주기의 OverCount가 50보다 작음), 집 전류 센서가 정상이고 집 한도에서 집의 다른 전류를 뺀 것이 6A 이상이고 차가 계속 요구하며 정지 버튼이 눌려 있지 않은 한 전기가 계속 통한다 | `implies(not ClosedB and pre(RelayA) and pre(RelayB) and HomeOk and HomeLoad + MeasA + MeasB <= (HomeLimit if HomeLimit >= 100 else 200) and pre(OverCountB) < 50 and (HomeLimit if HomeLimit >= 100 else 200) - HomeLoad >= 60 and CarB == 'Wants' and not StopBtnB, RelayB)` | 증명됨 (2단계 귀납) |

## 상황 예

솔버가 조건마다 경계의 안팎에서 고른 예이고, 마지막 칸은 사람이 확인했는지입니다. 빌드할 때마다 계약이 지금도 같은 결과를 내는지 다시 증명합니다.

| ID | 상황 | 결과 | 사람 확인 |
|---|---|---|---|
| CHG-S30 | 예약은 꺼져 있음. 커넥터 B는 비어 있음. 커넥터 A: 집 한도 50A에 집의 다른 전류 10A, 케이블 16A, 차가 충전을 요구하고 있고 끊겨 있던 중 시작 버튼을 새로 누름 → 바로 충전 시작, 차에 16A를 알려 주고 충전 중 표시 (`pre(RestingA)`=거짓, `CarA`=Wants, `StartBtnA`=참, `StopBtnA`=거짓, `CableA`=160, `pre(RelayA)`=거짓, `pre(StartSeenA)`=거짓, `HomeLimit`=500, `HomeLoad`=100, `CarB`=NoCar, `SchedOnA`=거짓, `SchedOnB`=거짓) | `RelayA`=참, `OfferA`=160, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| CHG-S31 | 충전 중 시작 버튼과 정지 버튼이 함께 눌림 → 바로 끊기고 꽂힘 표시 (`CarA`=Wants, `StartBtnA`=참, `StopBtnA`=참, `pre(RelayA)`=참) | `RelayA`=거짓, `OfferA`=0, `LampA`=Plugged | 승인 · 담당자 · 2026-12-26 |
| CHG-S32 | 예약은 꺼져 있음. 커넥터 B는 비어 있음. 커넥터 A: 집 한도 50A에 집의 다른 전류 10A, 케이블 16A, 시작 버튼을 계속 누른 채 정지 버튼을 눌러 끊긴 뒤 정지 버튼만 뗌 → 바로 다시 16A로 충전, 충전 중 표시 (`pre(RestingA)`=거짓, `CarA`=Wants, `StartBtnA`=참, `StopBtnA`=거짓, `CableA`=160, `pre(HeldStartA)`=참, `pre(RelayA)`=거짓, `HomeLimit`=500, `HomeLoad`=100, `CarB`=NoCar, `SchedOnA`=거짓, `SchedOnB`=거짓) | `RelayA`=참, `OfferA`=160, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| CHG-S33 | 예약은 꺼져 있음. 커넥터 B는 비어 있음. 커넥터 A: 집 한도 50A에 집의 다른 전류 10A, 케이블 16A, 충전 중 차가 16.1A를 쓴 지 4.9초째이고 버튼은 누르지 않음 → 계속 충전 (`pre(RestingA)`=거짓, `CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=160, `MeasA`=161, `pre(RelayA)`=참, `pre(OfferA)`=160, `HomeLimit`=500, `HomeLoad`=100, `CarB`=NoCar, `SchedOnA`=거짓, `SchedOnB`=거짓) | `RelayA`=참, `OfferA`=160, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| CHG-S34 | 예약은 꺼져 있음. 커넥터 B는 비어 있음. 커넥터 A: 집 한도 50A에 집의 다른 전류 10A, 케이블 16A, 차에 16A를 내주고 충전 중 차가 16.1A를 쓴 지 5초째이고 버튼은 누르지 않음 → 끊지 않고 계속 충전 (1.0A 넘게 많지 않으면 얼마나 이어져도 같음) (`pre(RestingA)`=거짓, `CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=160, `MeasA`=161, `pre(RelayA)`=참, `pre(OfferA)`=160, `HomeLimit`=500, `HomeLoad`=100, `CarB`=NoCar, `SchedOnA`=거짓, `SchedOnB`=거짓) | `RelayA`=참, `OfferA`=160, `LampA`=Charging, `OverCountA`=0 | 승인 · 담당자 · 2026-12-26 |
| CHG-S35 | 예약은 꺼져 있음. 충전 중 차가 준비 안 됨으로 바뀌고 시작 버튼은 누르지 않음 → 끊기고 꽂힘 표시, 차에 0A를 알려 줌 (`CarA`=NotReady, `StartBtnA`=거짓, `pre(RelayA)`=참, `SchedOnA`=거짓, `SchedOnB`=거짓) | `RelayA`=거짓, `OfferA`=0, `LampA`=Plugged | 승인 · 담당자 · 2026-12-26 |
| CHG-S36 | 예약은 꺼져 있음. 차가 요구를 거두어 충전이 끝나고 꽂힘 표시 중, 차가 다시 충전을 요구하지만 시작 버튼을 누르지 않음 → 끊긴 채 꽂힘 표시 (`CarA`=Wants, `StartBtnA`=거짓, `pre(LampA)`=Plugged, `SchedOnA`=거짓, `SchedOnB`=거짓) | `RelayA`=거짓, `OfferA`=0, `LampA`=Plugged | 승인 · 담당자 · 2026-12-26 |
| CHG-S37 | 충전 중 차가 다 찼다고 함 → 바로 끊기고 완료 표시 (`CarA`=Full, `pre(RelayA)`=참) | `RelayA`=거짓, `OfferA`=0, `LampA`=Done | 승인 · 담당자 · 2026-12-26 |
| CHG-S38 | 예약은 꺼져 있음. 완료 표시 중 꽂아 둔 차가 다시 충전을 요구하지만 시작 버튼을 누르지 않음 → 끊긴 채 꽂힘 표시 (`CarA`=Wants, `StartBtnA`=거짓, `pre(LampA)`=Done, `SchedOnA`=거짓, `SchedOnB`=거짓) | `RelayA`=거짓, `OfferA`=0, `LampA`=Plugged | 승인 · 담당자 · 2026-12-26 |
| CHG-S39 | 충전 중 차를 뽑음 → 바로 끊기고 표시등 꺼짐 (`CarA`=NoCar, `pre(RelayA)`=참) | `RelayA`=거짓, `OfferA`=0, `LampA`=Off | 승인 · 담당자 · 2026-12-26 |
| CHG-S40 | 예약은 꺼져 있음. 커넥터 B는 비어 있음. 커넥터 A: 집 한도 50A에 집의 다른 전류 10A, 케이블 16A, 차에 16A를 내주고 충전 중 차가 17.1A를 쓴 지 딱 5.0초이고 버튼은 누르지 않음 → 계속 충전 (`pre(RestingA)`=거짓, `CableA`=160, `CarA`=Wants, `MeasA`=171, `StartBtnA`=거짓, `StopBtnA`=거짓, `pre(OfferA)`=160, `pre(OverCountA)`=49, `pre(RelayA)`=참, `HomeLimit`=500, `HomeLoad`=100, `CarB`=NoCar, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(RelayB)`=거짓) | `LampA`=Charging, `OfferA`=160, `RelayA`=참 | 승인 · 담당자 · 2026-12-26 |
| CHG-S41 | 예약은 꺼져 있음. 차에 16A를 내주고 충전 중 차가 17.1A를 쓴 지 5.1초 → 끊기고 꽂힘 표시 (`CarA`=Wants, `MeasA`=171, `pre(OfferA)`=160, `pre(OverCountA)`=50, `pre(RelayA)`=참, `SchedOnA`=거짓, `SchedOnB`=거짓) | `LampA`=Plugged, `OfferA`=0, `RelayA`=거짓 | 승인 · 담당자 · 2026-12-26 |
| CHG-S42 | 예약은 꺼져 있음. 커넥터 B는 비어 있음. 커넥터 A: 집 한도 50A에 집의 다른 전류 10A, 케이블 16A, 차가 준비되기 전에 시작 버튼을 눌러 기다리다 딱 60.0초 뒤에 차가 충전을 요구함, 버튼은 누르지 않음 → 바로 충전 (`CableA`=160, `CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `pre(LampA)`=Waiting, `pre(WaitCountA)`=599, `HomeLimit`=500, `HomeLoad`=100, `pre(RestingA)`=거짓, `CarB`=NoCar, `pre(JoinLeftA)`=0, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(RequestA)`=참) | `LampA`=Charging, `OfferA`=160, `RelayA`=참 | 승인 · 담당자 · 2026-12-26 |
| CHG-S43 | 예약은 꺼져 있음. 커넥터 B는 비어 있음. 커넥터 A: 집 한도 50A에 집의 다른 전류 10A, 차가 준비되기 전에 시작 버튼을 눌러 기다리다 60.1초 뒤에 차가 처음 충전을 요구함, 버튼은 누르지 않음 → 시작하지 않고 꽂힘 표시 (`CarA`=Wants, `StartBtnA`=거짓, `pre(LampA)`=Waiting, `pre(WaitCountA)`=600, `HomeLimit`=500, `HomeLoad`=100, `pre(RestingA)`=거짓, `CarB`=NoCar, `pre(JoinLeftA)`=0, `SchedOnA`=거짓, `SchedOnB`=거짓) | `LampA`=Plugged, `OfferA`=0, `RelayA`=거짓 | 승인 · 담당자 · 2026-12-26 |
| CHG-S44 | 완료 표시 중 차가 준비 안 됨으로 바뀌고 시작 버튼은 누르지 않음 → 끊긴 채 완료 표시가 남음 (`CarA`=NotReady, `StartBtnA`=거짓, `pre(LampA)`=Done) | `LampA`=Done, `OfferA`=0, `RelayA`=거짓 | 승인 · 담당자 · 2026-12-26 |
| CHG-S101 | 예약은 꺼져 있음. 커넥터 B는 비어 있음. 커넥터 A: 집 한도 30A, 케이블 16A로 충전 중 집의 다른 전류가 20A로 늘어남 → 끊지 않고 같은 순간 10A로 줄여서 계속 충전 (`pre(RestingA)`=거짓, `HomeLimit`=300, `HomeLoad`=200, `CableA`=160, `CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `pre(RelayA)`=참, `pre(OfferA)`=160, `pre(OverCountA)`=0, `CarB`=NoCar, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(RelayB)`=거짓) | `RelayA`=참, `OfferA`=100, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| CHG-S102 | 예약은 꺼져 있음. 커넥터 B는 비어 있음. 커넥터 A: 집 한도 30A, 집의 다른 전류 24A로 딱 6A가 남음, 충전 중 차가 6A를 씀 → 6A로 계속 충전 (`pre(RestingA)`=거짓, `HomeLimit`=300, `HomeLoad`=240, `CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `MeasA`=60, `pre(RelayA)`=참, `pre(OfferA)`=60, `CarB`=NoCar, `SchedOnA`=거짓, `SchedOnB`=거짓) | `RelayA`=참, `OfferA`=60, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| CHG-S103 | 예약은 꺼져 있음. 집 한도 30A, 충전 중 집의 다른 전류가 24.1A가 되어 5.9A만 남음, 차는 6A를 씀 → 바로 끊고 쉼, 기다리는 중 표시 (`pre(RestingA)`=거짓, `HomeLimit`=300, `HomeLoad`=241, `CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `MeasA`=60, `pre(RelayA)`=참, `pre(OfferA)`=60, `pre(OverCountA)`=0, `SchedOnA`=거짓, `SchedOnB`=거짓) | `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |
| CHG-S104 | 예약은 꺼져 있음. 집 한도 30A, 다른 전류 25A라 5A만 남을 때 시작 버튼을 새로 누름 → 충전하지 않고 기다리는 중 표시 (`pre(RestingA)`=거짓, `HomeLimit`=300, `HomeLoad`=250, `CarA`=Wants, `StartBtnA`=참, `StopBtnA`=거짓, `pre(RelayA)`=거짓, `pre(StartSeenA)`=거짓, `SchedOnA`=거짓, `SchedOnB`=거짓) | `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |
| CHG-S105 | 예약은 꺼져 있음. 집 한도 30A, 쉬는 중 여유가 10A로 돌아온 지 9.9초, 버튼은 누르지 않음 → 아직 쉼, 기다리는 중 표시 (`HomeLimit`=300, `CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `HomeLoad`=200, `pre(RelayA)`=거짓, `pre(RestingA)`=참, `pre(RequestA)`=참, `pre(RoomCount)`=98, `SchedOnA`=거짓, `SchedOnB`=거짓) | `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |
| CHG-S106 | 예약은 꺼져 있음. 커넥터 B는 비어 있음. 커넥터 A(1시간 안의 첫 번째나 두 번째 쉼): 집 한도 30A, 케이블 16A, 쉬는 중 여유가 10A로 돌아와 10초 이어짐, 버튼은 누르지 않음 → 저절로 10A로 이어서 충전 (`HomeLimit`=300, `CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `HomeLoad`=200, `CableA`=160, `pre(RelayA)`=거짓, `pre(RequestA)`=참, `pre(RestingA)`=참, `pre(RoomCount)`=99, `CarB`=NoCar, `pre(LongRestA)`=거짓, `SchedOnA`=거짓, `SchedOnB`=거짓) | `RelayA`=참, `OfferA`=100, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| CHG-S107 | 예약은 꺼져 있음. 커넥터 B는 비어 있음. 커넥터 A: 집 한도 30A, 케이블 16A, 마지막 정상값 20A로 충전 중 집 전류 센서가 이상해져 -0.1A가 들어옴, 차가 전류를 넘겨 쓴 적은 없음 → 끊지 않고 10A로 계속 충전 (`HomeLimit`=300, `CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `HomeLoad`=-1, `CableA`=160, `pre(LastLoad)`=200, `pre(BadCount)`=0, `pre(RelayA)`=참, `pre(RestingA)`=거짓, `pre(OverCountA)`=0, `CarB`=NoCar, `pre(OfferA)`=100, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(RelayB)`=거짓) | `RelayA`=참, `OfferA`=100, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| CHG-S108 | 예약은 꺼져 있음. 커넥터 B는 비어 있음. 커넥터 A: 집 한도 30A, 케이블 16A, 다른 전류 20A, 차에 10A를 내줬는데 10.1A를 쓴 지 5.1초 → 10A로 계속 충전 (`HomeLimit`=300, `CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `HomeLoad`=200, `CableA`=160, `MeasA`=101, `pre(RelayA)`=참, `pre(RestingA)`=거짓, `pre(OfferA)`=100, `CarB`=NoCar, `SchedOnA`=거짓, `SchedOnB`=거짓) | `RelayA`=참, `OfferA`=100, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| CHG-S109 | 예약은 꺼져 있음. 집의 여유가 모자라 쉬는 중 차가 준비 안 됨으로 바뀜, 버튼은 누르지 않음 → 끝내지 않고 기다리는 중 표시 (`CarA`=NotReady, `StartBtnA`=거짓, `StopBtnA`=거짓, `pre(RelayA)`=거짓, `pre(RestingA)`=참, `pre(RequestA)`=참, `SchedOnA`=거짓, `SchedOnB`=거짓) | `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |
| CHG-S110 | 예약은 꺼져 있음. 다른 커넥터는 충전 중이 아님. 충전 중 집 전류 센서가 60초 넘게(60.1초) 이상함, 차가 전류를 넘겨 쓴 적은 없음 → 끊고 쉼, 기다리는 중 표시 (`HomeLoad`=-1, `CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `pre(BadCount)`=600, `pre(RelayA)`=참, `pre(RestingA)`=거짓, `pre(OverCountA)`=0, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(RelayB)`=거짓) | `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |
| CHG-S111 | 예약은 꺼져 있음. 커넥터 B는 비어 있음. 커넥터 A(1시간 안의 첫 번째나 두 번째 쉼): 집 한도 30A, 케이블 16A, 쉬는 동안 준비 안 됨이던 차가 다시 요구함, 여유는 10A로 이미 10초 넘게 이어짐, 버튼은 누르지 않음 → 바로 10A로 충전 (`HomeLimit`=300, `CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `HomeLoad`=200, `CableA`=160, `pre(CarA)`=NotReady, `pre(RelayA)`=거짓, `pre(RequestA)`=참, `pre(RestingA)`=참, `pre(RoomCount)`=100, `CarB`=NoCar, `pre(LongRestA)`=거짓, `SchedOnA`=거짓, `SchedOnB`=거짓) | `RelayA`=참, `OfferA`=100, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| CHG-S112 | 예약은 꺼져 있음. 전원을 켠 뒤 집 전류를 한 번도 제대로 못 잰 채 시작 버튼을 새로 누름 → 충전하지 않고 기다리는 중 표시 (`HomeLoad`=-1, `CarA`=Wants, `StartBtnA`=참, `StopBtnA`=거짓, `pre(BadCount)`=601, `pre(RelayA)`=거짓, `pre(RestingA)`=거짓, `pre(StartSeenA)`=거짓, `SchedOnA`=거짓, `SchedOnB`=거짓) | `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |
| CHG-S113 | 예약은 꺼져 있음. 커넥터 B는 비어 있음. 커넥터 A: 집 한도 30A, 케이블 16A, 마지막 정상값 20A 뒤로 센서가 30초째 이상할 때 시작 버튼을 새로 누름 → 마지막 정상값으로 보고 10A로 충전 (`HomeLimit`=300, `HomeLoad`=-1, `CableA`=160, `CarA`=Wants, `StartBtnA`=참, `StopBtnA`=거짓, `pre(LastLoad)`=200, `pre(BadCount)`=299, `pre(RelayA)`=거짓, `pre(StartSeenA)`=거짓, `CarB`=NoCar, `pre(RestingA)`=거짓, `SchedOnA`=거짓, `SchedOnB`=거짓) | `RelayA`=참, `OfferA`=100, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| CHG-S201 | 예약은 꺼져 있음. 두 차 모두 다 찬 적이 없음. 집 한도 30A, 다른 전류 10A, 케이블 둘 다 32A. A는 20A를 받아 20A를 쓰며 충전 중. B의 시작 버튼을 새로 누름 → A는 바로 10A로 줄이라고 알리고, B는 전기를 붙일 차례(1초 뒤)를 기다리는 중 표시 (`CarA`=Wants, `CarB`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `StartBtnB`=참, `StopBtnB`=거짓, `HomeLimit`=300, `HomeLoad`=100, `CableA`=320, `CableB`=320, `MeasA`=200, `pre(RelayA)`=참, `pre(OfferA)`=200, `pre(OverCountA)`=0, `pre(RelayB)`=거짓, `pre(StartSeenB)`=거짓, `pre(RestingB)`=거짓, `pre(JoinLeftB)`=0, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(WasFullB)`=거짓, `pre(RefillLeftB)`=0) | `RelayA`=참, `OfferA`=100, `LampA`=Charging, `RelayB`=거짓, `OfferB`=0, `LampB`=Waiting | 승인 · 담당자 · 2026-12-26 |
| CHG-S202 | 예약은 꺼져 있음. 위에서 1초가 지남, A가 실제로 줄였는지와 관계없음 → B를 붙여 둘 다 10A로 충전 (`CarA`=Wants, `CarB`=Wants, `StopBtnA`=거짓, `StopBtnB`=거짓, `StartBtnA`=거짓, `StartBtnB`=거짓, `HomeLimit`=300, `HomeLoad`=100, `CableA`=320, `CableB`=320, `MeasA`=200, `pre(RelayA)`=참, `pre(OfferA)`=100, `pre(OverCountA)`=8, `pre(RelayB)`=거짓, `pre(RequestB)`=참, `pre(RestingB)`=거짓, `pre(JoinLeftB)`=1, `pre(WaitCountB)`=0, `SchedOnA`=거짓, `SchedOnB`=거짓) | `RelayA`=참, `OfferA`=100, `LampA`=Charging, `RelayB`=참, `OfferB`=100, `LampB`=Charging | 승인 · 담당자 · 2026-12-26 |
| CHG-S203 | 예약은 꺼져 있음. 두 차 모두 다 찬 적이 없음. 집 한도 50A, 다른 전류 10A, 케이블 A 16A와 B 32A. 두 시작 버튼을 같은 순간에 누름 → A는 바로 16A로 충전, B는 30초를 기다리기 시작하며 기다리는 중 표시 (`CarA`=Wants, `CarB`=Wants, `StopBtnA`=거짓, `StopBtnB`=거짓, `StartBtnA`=참, `StartBtnB`=참, `HomeLimit`=500, `HomeLoad`=100, `CableA`=160, `CableB`=320, `pre(RelayA)`=거짓, `pre(RelayB)`=거짓, `pre(StartSeenA)`=거짓, `pre(StartSeenB)`=거짓, `pre(RestingA)`=거짓, `pre(RestingB)`=거짓, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(RefillLeftA)`=0, `pre(RefillLeftB)`=0) | `RelayA`=참, `OfferA`=160, `LampA`=Charging, `RelayB`=거짓, `OfferB`=0, `LampB`=Waiting, `JoinLeftB`=300 | 승인 · 담당자 · 2026-12-26 |
| CHG-S211 | 예약은 꺼져 있음. 위에서 30초가 지남 → B도 붙어 둘 다 16A로 충전 (`CarA`=Wants, `CarB`=Wants, `StopBtnA`=거짓, `StopBtnB`=거짓, `StartBtnA`=거짓, `StartBtnB`=거짓, `HomeLimit`=500, `HomeLoad`=100, `CableA`=160, `CableB`=320, `pre(RelayA)`=참, `pre(OfferA)`=160, `pre(OverCountA)`=0, `pre(RelayB)`=거짓, `pre(RequestB)`=참, `pre(RestingB)`=거짓, `pre(JoinLeftB)`=1, `pre(WaitCountB)`=0, `SchedOnA`=거짓, `SchedOnB`=거짓) | `RelayA`=참, `OfferA`=160, `LampA`=Charging, `RelayB`=참, `OfferB`=160, `LampB`=Charging | 승인 · 담당자 · 2026-12-26 |
| CHG-S204 | 예약은 꺼져 있음. 집 한도 30A. 두 대가 6A씩 충전 중 집의 다른 전류가 18.1A가 되어 11.9A만 남음 → 멈추지 않고 둘 다 5.9A로 계속 충전 (`CarA`=Wants, `CarB`=Wants, `StopBtnA`=거짓, `StopBtnB`=거짓, `StartBtnA`=거짓, `StartBtnB`=거짓, `HomeLimit`=300, `HomeLoad`=181, `MeasA`=60, `MeasB`=60, `pre(RelayA)`=참, `pre(OfferA)`=60, `pre(RelayB)`=참, `pre(OfferB)`=60, `SchedOnA`=거짓, `SchedOnB`=거짓) | `RelayA`=참, `OfferA`=59, `LampA`=Charging, `RelayB`=참, `OfferB`=59, `LampB`=Charging | 승인 · 담당자 · 2026-12-26 |
| CHG-S205 | 예약은 꺼져 있음. 집 한도 30A, 다른 전류 20A라 10A가 남음. A가 10A로 충전 중일 때 B의 시작 버튼을 누르고 1초가 지남 → 둘 다 5A로 충전 (`CarA`=Wants, `CarB`=Wants, `StopBtnA`=거짓, `StopBtnB`=거짓, `StartBtnA`=거짓, `StartBtnB`=거짓, `HomeLimit`=300, `HomeLoad`=200, `pre(RelayA)`=참, `pre(OfferA)`=50, `pre(OverCountA)`=8, `pre(RelayB)`=거짓, `pre(RequestB)`=참, `pre(RestingB)`=거짓, `pre(JoinLeftB)`=1, `pre(WaitCountB)`=0, `SchedOnA`=거짓, `SchedOnB`=거짓) | `RelayA`=참, `OfferA`=50, `LampA`=Charging, `RelayB`=참, `OfferB`=50, `LampB`=Charging | 승인 · 담당자 · 2026-12-26 |
| CHG-S206 | 예약은 꺼져 있음. 집 한도 50A, 다른 전류 10A, 케이블 둘 다 16A. A는 1시간 안의 세 번째 쉼을 시작한 지 1분째이고 여유는 돌아온 지 오래임. B의 시작 버튼을 새로 누름 → B는 바로 16A로 충전하고 A만 기다리는 중 표시 (`CarA`=Wants, `CarB`=Wants, `StopBtnA`=거짓, `StopBtnB`=거짓, `StartBtnA`=거짓, `StartBtnB`=참, `HomeLimit`=500, `HomeLoad`=100, `CableB`=160, `pre(RestingA)`=참, `pre(RequestA)`=참, `pre(RelayA)`=거짓, `pre(LongRestA)`=참, `pre(RestAgeA)`=599, `pre(RelayB)`=거짓, `pre(StartSeenB)`=거짓, `pre(RestingB)`=거짓, `SchedOnA`=거짓, `SchedOnB`=거짓) | `RelayA`=거짓, `LampA`=Waiting, `RelayB`=참, `OfferB`=160, `LampB`=Charging | 승인 · 담당자 · 2026-12-26 |
| CHG-S212 | 예약은 꺼져 있음. 두 차 모두 다 찬 적이 없음. 집 한도 30A, 다른 전류 10A, 케이블 둘 다 16A. 두 대가 첫 번째 쉼에서 함께 쉬다가 여유가 10초 이어짐 → A는 바로 16A로 충전, B는 10초를 기다리기 시작하며 기다리는 중 표시 (`CarA`=Wants, `CarB`=Wants, `StopBtnA`=거짓, `StopBtnB`=거짓, `StartBtnA`=거짓, `StartBtnB`=거짓, `HomeLimit`=300, `HomeLoad`=100, `CableA`=160, `CableB`=160, `pre(RestingA)`=참, `pre(RequestA)`=참, `pre(RelayA)`=거짓, `pre(LongRestA)`=거짓, `pre(RestingB)`=참, `pre(RequestB)`=참, `pre(RelayB)`=거짓, `pre(LongRestB)`=거짓, `pre(RoomCount)`=99, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(RefillLeftA)`=0, `pre(RefillLeftB)`=0) | `RelayA`=참, `OfferA`=160, `LampA`=Charging, `RelayB`=거짓, `OfferB`=0, `LampB`=Waiting, `JoinLeftB`=100 | 승인 · 담당자 · 2026-12-26 |
| CHG-S213 | 예약은 꺼져 있음. 집 한도 30A, 다른 전류 20A, 케이블 16A. 둘 다 5A로 충전 중 B의 정지 버튼을 누름 → B는 끊기고 A는 그 순간 6A가 됨(그 뒤 1초에 1.0A씩 10A까지) (`CarA`=Wants, `CarB`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `StopBtnB`=참, `HomeLimit`=300, `HomeLoad`=200, `CableA`=160, `MeasA`=50, `pre(RelayA)`=참, `pre(OfferA)`=50, `pre(RelayB)`=참, `SchedOnA`=거짓, `SchedOnB`=거짓) | `RelayA`=참, `OfferA`=60, `LampA`=Charging, `RelayB`=거짓, `OfferB`=0, `LampB`=Plugged | 승인 · 담당자 · 2026-12-26 |
| CHG-S214 | 예약은 꺼져 있음. 두 대가 5.9A씩 충전 중 A의 차가 6A보다 낮은 전류를 받지 못해 준비 안 됨으로 바뀜 → A의 충전은 끝나고 꽂혀 있음 표시. 다시 요구해도 시작 버튼을 눌러야 함 (`CarA`=NotReady, `StartBtnA`=거짓, `pre(RelayA)`=참, `pre(OfferA)`=59, `pre(RelayB)`=참, `pre(OfferB)`=59, `SchedOnA`=거짓, `SchedOnB`=거짓) | `RelayA`=거짓, `OfferA`=0, `LampA`=Plugged, `RequestA`=거짓 | 승인 · 담당자 · 2026-12-26 |
| CHG-S215 | 예약은 꺼져 있음. 쉬는 중이던 A가 세 번째 쉼 1분째에 다시 충전을 요구하고, 옆의 B는 충전 중 → A는 5분을 채울 때까지 기다리는 중 표시 (`CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `pre(CarA)`=NotReady, `pre(RestingA)`=참, `pre(RequestA)`=참, `pre(RelayA)`=거짓, `pre(LongRestA)`=참, `pre(RestAgeA)`=599, `pre(RelayB)`=참, `SchedOnA`=거짓, `SchedOnB`=거짓) | `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |
| CHG-S207 | 예약은 꺼져 있음. 집 한도 30A, 다른 전류 10A, 케이블 둘 다 32A. 두 대가 10A씩 충전 중 B의 정지 버튼을 누름 → B는 바로 끊기고, A는 계속 충전하며 10A에서 1초에 1.0A씩 올라감(이 순간 10.1A) (`CarA`=Wants, `CarB`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `StopBtnB`=참, `HomeLimit`=300, `HomeLoad`=100, `CableA`=320, `MeasA`=100, `pre(RelayA)`=참, `pre(OfferA)`=100, `pre(RelayB)`=참, `SchedOnA`=거짓, `SchedOnB`=거짓) | `RelayA`=참, `OfferA`=101, `LampA`=Charging, `RelayB`=거짓, `OfferB`=0, `LampB`=Plugged | 승인 · 담당자 · 2026-12-26 |
| CHG-S208 | 집의 여유가 모자라 A가 쉬는 중 A의 시작 버튼을 새로 누름 → 취소되어 꽂혀 있음 표시 (`CarA`=Wants, `StartBtnA`=참, `StopBtnA`=거짓, `pre(RestingA)`=참, `pre(StartSeenA)`=거짓) | `RelayA`=거짓, `OfferA`=0, `LampA`=Plugged | 승인 · 담당자 · 2026-12-26 |
| CHG-S209 | 예약은 꺼져 있음. 커넥터 B는 비어 있음. A가 1시간 안의 세 번째 쉼을 시작한 지 4분 59.9초이고 여유 10A가 10초 넘게 이어짐, 버튼은 누르지 않음 → 아직 기다리는 중 (`CarB`=NoCar, `CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `HomeLimit`=300, `HomeLoad`=200, `pre(RestingA)`=참, `pre(RequestA)`=참, `pre(RelayA)`=거짓, `pre(LongRestA)`=참, `pre(RestAgeA)`=2998, `pre(RoomCount)`=100, `SchedOnA`=거짓, `SchedOnB`=거짓) | `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |
| CHG-S210 | 예약은 꺼져 있음. 위에서 딱 5분이 됨, 케이블 16A → 저절로 10A로 충전 (`CarB`=NoCar, `CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `HomeLimit`=300, `HomeLoad`=200, `CableA`=160, `pre(RestingA)`=참, `pre(RequestA)`=참, `pre(RelayA)`=거짓, `pre(LongRestA)`=참, `pre(RestAgeA)`=2999, `pre(RoomCount)`=100, `SchedOnA`=거짓, `SchedOnB`=거짓) | `RelayA`=참, `OfferA`=100, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| CHG-S301 | 예약 23:00~07:00, 커넥터 B는 비어 있음, 집 한도 30A에 집의 다른 전류 10A, 케이블 16A. 꽂아 둔 A의 차가 요구하고 있고 버튼은 누르지 않음, 23:00이 됨 → 바로 16A로 충전, 충전 중 표시 (`SchedOnA`=참, `SchedStartA`=1380, `SchedEndA`=420, `Clock`=1380, `CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `HomeLimit`=300, `HomeLoad`=100, `CableA`=160, `CarB`=NoCar, `pre(SkipA)`=거짓, `pre(RelayA)`=거짓, `pre(RequestA)`=거짓, `pre(RestingA)`=거짓) | `RelayA`=참, `OfferA`=160, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| CHG-S302 | 예약 23:00~07:00, 차가 덜 찬 채 충전 중에 07:00이 됨, 버튼은 누르지 않음 → 바로 끊기고 다음 날 예약을 기다리는 중 표시 (`SchedOnA`=참, `SchedStartA`=1380, `SchedEndA`=420, `Clock`=420, `CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `pre(RelayA)`=참, `pre(RestingA)`=거짓, `pre(WindowA)`=참) | `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |
| CHG-S303 | 예약 23:00~07:00, 낮 12:00에 꽂아 둔 차가 요구하고 있고 시작 버튼을 새로 누름 → 충전하지 않고 기다리는 중 표시 (`SchedOnA`=참, `SchedStartA`=1380, `SchedEndA`=420, `Clock`=720, `CarA`=Wants, `StartBtnA`=참, `StopBtnA`=거짓, `pre(StartSeenA)`=거짓, `pre(RestingA)`=거짓) | `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |
| CHG-S304 | 예약 23:00~07:00, 23:00이 되었는데 집 한도 30A에 집의 다른 전류가 24.1A라 5.9A만 남음, 버튼은 누르지 않음 → 충전하지 않고 기다리는 중 표시 (10분이 지나도 같음) (`SchedOnA`=참, `SchedStartA`=1380, `SchedEndA`=420, `Clock`=1380, `CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `HomeLimit`=300, `HomeLoad`=241, `pre(SkipA)`=거짓, `pre(RelayA)`=거짓, `pre(RequestA)`=거짓, `pre(RestingA)`=거짓) | `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |
| CHG-S305 | 예약 23:00~07:00, 01:00에 충전 중 정지 버튼을 누름 → 바로 끊기고 꽂혀 있음 표시 (`SchedOnA`=참, `SchedStartA`=1380, `SchedEndA`=420, `Clock`=60, `CarA`=Wants, `StopBtnA`=참, `pre(RelayA)`=참) | `RelayA`=거짓, `OfferA`=0, `LampA`=Plugged | 승인 · 담당자 · 2026-12-26 |
| CHG-S306 | 예약 23:00~07:00, 저녁에 정지 버튼을 눌렀다 뗐고(예약 건너뜀) 예약 시각은 바꾸지 않은 채 23:00이 됨, 차는 요구하고 버튼은 누르지 않음 → 그날 밤은 충전하지 않고 꽂혀 있음 표시 (`SchedOnA`=참, `SchedStartA`=1380, `SchedEndA`=420, `Clock`=1380, `CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `pre(SkipA)`=참, `pre(RequestA)`=거짓, `pre(RelayA)`=거짓, `pre(RestingA)`=거짓, `pre(SchedStartA)`=1380, `pre(SchedEndA)`=420) | `RelayA`=거짓, `OfferA`=0, `LampA`=Plugged | 승인 · 담당자 · 2026-12-26 |
| CHG-S307 | 예약 23:00~07:00, 예약으로 충전하던 차가 잠시 멈췄다가 02:00에 다시 요구함, 예약 시각은 그대로이고 버튼은 누르지 않음 → 그날 밤은 다시 충전하지 않고 꽂혀 있음 표시 (`SchedOnA`=참, `SchedStartA`=1380, `SchedEndA`=420, `Clock`=120, `CarA`=Wants, `pre(CarA)`=NotReady, `StartBtnA`=거짓, `StopBtnA`=거짓, `pre(SkipA)`=참, `pre(RequestA)`=거짓, `pre(RelayA)`=거짓, `pre(RestingA)`=거짓, `pre(SchedStartA)`=1380, `pre(SchedEndA)`=420) | `RelayA`=거짓, `OfferA`=0, `LampA`=Plugged | 승인 · 담당자 · 2026-12-26 |
| CHG-S308 | 시작 시각과 끝 시각을 모두 23:00으로 해 둠, 23:00이 됨, 차는 요구하고 버튼은 누르지 않음 → 충전하지 않고 꽂혀 있음 표시 (`SchedOnA`=참, `SchedStartA`=1380, `SchedEndA`=1380, `Clock`=1380, `CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓) | `RelayA`=거짓, `OfferA`=0, `LampA`=Plugged | 승인 · 담당자 · 2026-12-26 |
| CHG-S309 | 예약 없음, 집 한도 40A에 집의 다른 전류 0A, 케이블 20A 둘. 두 대가 20A씩 충전 중 B가 25A를 쓰기 시작함 → B만 바로 끊기고 꽂혀 있음, A는 20A 그대로 충전 (`SchedOnA`=거짓, `SchedOnB`=거짓, `HomeLimit`=400, `HomeLoad`=0, `CableA`=200, `CableB`=200, `CarA`=Wants, `CarB`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `StartBtnB`=거짓, `StopBtnB`=거짓, `MeasA`=200, `MeasB`=250, `pre(RelayA)`=참, `pre(RelayB)`=참, `pre(OfferA)`=200, `pre(OfferB)`=200, `pre(ObeyedA)`=200, `pre(ObeyedB)`=200, `pre(OverCountA)`=0, `pre(OverCountB)`=0) | `RelayA`=참, `OfferA`=200, `LampA`=Charging, `RelayB`=거짓, `OfferB`=0, `LampB`=Plugged | 승인 · 담당자 · 2026-12-26 |
| CHG-S310 | 예약 23:00~07:00, 다 찼던 A의 차가 23:00에 다시 요구하고 있고 버튼은 누르지 않음. B가 옆에서 20A 여유를 혼자 쓰며 16A로 충전 중 → A는 기다리는 중 표시로 10분 뒤에 붙고, 그동안 B는 16A 그대로 (`SchedOnA`=참, `SchedStartA`=1380, `SchedEndA`=420, `Clock`=1380, `SchedOnB`=거짓, `HomeLimit`=300, `HomeLoad`=100, `CableA`=160, `CableB`=160, `CarA`=Wants, `CarB`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `StartBtnB`=거짓, `StopBtnB`=거짓, `MeasB`=160, `pre(WasFullA)`=참, `pre(SkipA)`=거짓, `pre(RelayA)`=거짓, `pre(RequestA)`=거짓, `pre(RestingA)`=거짓, `pre(JoinLeftA)`=0, `pre(RelayB)`=참, `pre(OfferB)`=160) | `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting, `JoinLeftA`=6000, `RelayB`=참, `OfferB`=160, `LampB`=Charging | 승인 · 담당자 · 2026-12-26 |
| CHG-S311 | 예약 없음, 집 한도 40A에 집의 다른 전류 0A, 케이블 20A 둘. 두 대가 20A씩 충전 중 B의 측정값이 0.1초 동안 21.1A가 됨 → B만 바로 끊기고 꽂혀 있음, A는 20A 그대로 충전 (`SchedOnA`=거짓, `SchedOnB`=거짓, `HomeLimit`=400, `HomeLoad`=0, `CableA`=200, `CableB`=200, `CarA`=Wants, `CarB`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `StartBtnB`=거짓, `StopBtnB`=거짓, `MeasA`=200, `MeasB`=211, `pre(RelayA)`=참, `pre(RelayB)`=참, `pre(OfferA)`=200, `pre(OfferB)`=200, `pre(ObeyedA)`=200, `pre(ObeyedB)`=200, `pre(OverCountA)`=0, `pre(OverCountB)`=0) | `RelayA`=참, `OfferA`=200, `LampA`=Charging, `RelayB`=거짓, `OfferB`=0, `LampB`=Plugged | 승인 · 담당자 · 2026-12-26 |
| CHG-S312 | 예약 없음, 집 한도 40A에 집의 다른 전류 0A, 케이블 20A 둘. 20A씩 내주는 중 A는 10A만 쓰고 B가 22A를 쓰기 시작함(실제 합은 32A) → 바로 끊지 않고 둘 다 20A 그대로 충전 (`SchedOnA`=거짓, `SchedOnB`=거짓, `HomeLimit`=400, `HomeLoad`=0, `CableA`=200, `CableB`=200, `CarA`=Wants, `CarB`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `StartBtnB`=거짓, `StopBtnB`=거짓, `MeasA`=100, `MeasB`=220, `pre(RelayA)`=참, `pre(RelayB)`=참, `pre(OfferA)`=200, `pre(OfferB)`=200, `pre(ObeyedA)`=200, `pre(ObeyedB)`=200, `pre(OverCountA)`=0, `pre(OverCountB)`=0) | `RelayA`=참, `OfferA`=200, `LampA`=Charging, `RelayB`=참, `OfferB`=200, `LampB`=Charging | 승인 · 담당자 · 2026-12-26 |
| CHG-S313 | 예약 없음, 집의 여유 8A. A 옆에 새로 붙어 처음부터 4A를 받은 B의 차가 6A를 씀, A는 4A를 씀 → B만 바로 끊기고 꽂혀 있음, A는 바로 6A로 올라감 (`SchedOnA`=거짓, `SchedOnB`=거짓, `HomeLimit`=300, `HomeLoad`=220, `CableA`=160, `CableB`=160, `CarA`=Wants, `CarB`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `StartBtnB`=거짓, `StopBtnB`=거짓, `MeasA`=40, `MeasB`=60, `pre(RelayA)`=참, `pre(RelayB)`=참, `pre(OfferA)`=40, `pre(OfferB)`=40, `pre(ObeyedA)`=40, `pre(ObeyedB)`=40, `pre(OverCountA)`=0, `pre(OverCountB)`=0) | `RelayA`=참, `OfferA`=60, `LampA`=Charging, `RelayB`=거짓, `OfferB`=0, `LampB`=Plugged | 승인 · 담당자 · 2026-12-26 |
| CHG-S314 | 예약 없음, 집 한도 40A에 집의 다른 전류 0A, 케이블 20A 둘. 20A씩 내주는 중 A는 10A만 쓰고 B가 22A를 쓴 지 5초를 넘김(실제 합은 32A) → B만 끊기고 꽂혀 있음, A는 20A 그대로 (`SchedOnA`=거짓, `SchedOnB`=거짓, `HomeLimit`=400, `HomeLoad`=0, `CableA`=200, `CableB`=200, `CarA`=Wants, `CarB`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `StartBtnB`=거짓, `StopBtnB`=거짓, `MeasA`=100, `MeasB`=220, `pre(RelayA)`=참, `pre(RelayB)`=참, `pre(OfferA)`=200, `pre(OfferB)`=200, `pre(ObeyedA)`=200, `pre(ObeyedB)`=200, `pre(OverCountA)`=0, `pre(OverCountB)`=50) | `RelayA`=참, `OfferA`=200, `LampA`=Charging, `RelayB`=거짓, `OfferB`=0, `LampB`=Plugged | 승인 · 담당자 · 2026-12-26 |

사람이 보지 않고 자동 보관한 상황 198개는 `situations/CHG.yaml`에 있습니다. 결과가 바뀌면 빌드가 알려 줍니다.

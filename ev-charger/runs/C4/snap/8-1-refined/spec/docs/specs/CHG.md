<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# CHG 커넥터 두 개의 충전 제어



상태: active · 요구사항 90개 · 계약이 있는 요구사항 88개

## 요구사항

### CHG-001 시작 버튼으로 시작 요청 받기

**If** `Blocked`가 아니고 `StartPress`이며 `Cancel`이 아니면, 충전 제어기는 커넥터마다 `Request`를 참으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 차가 꽂힌 상태에서 등록된 카드를 대고 시작 버튼을 눌러야 충전이 시작된다. 카드를 대지 않은 커넥터의 시작 버튼은 Blocked라 받지 않는다. 차가 아직 준비되지 않았으면 요청을 기억해 두고 60초까지 기다린다. 집의 여유가 모자라도 요청을 받아 두고, 여유가 생기면 충전한다
- **검증:** 시험: 차가 꽂혀 있고(1 또는 2) 정지 버튼이 눌리지 않은 상태에서 시작 버튼을 0에서 1로 바꾼 그 호출에서, 차가 2이고 집의 여유가 6A 이상이면 relay_a가 1이고, 차가 2인데 여유가 6A보다 적거나 차가 1이면 relay_a가 0이고 lamp_a가 4이다. 카드를 한 번도 대지 않았으면 시작 버튼을 눌러도 relay_a가 0, lamp_a가 1이다. 주인이 카드 1로 충전을 멈춘 뒤에는 CHG-076의 시험을 따른다. 카드 1을 댄 채 충전 중 시작 버튼을 누른 채 정지 버튼을 눌렀다 떼면 뗀 뒤에도 relay_a가 0이다.
- **출처:** REQ-8-A55, REQ-6-A8, REQ-8-A15, REQ-8-A31, REQ-7-A15, REQ-6-A47, REQ-6-A48, REQ-6-A3, REQ-5-A51, REQ-5-A16, REQ-5-A26, REQ-5-A24, REQ-5-A5, REQ-5-A12, REQ-5-2, REQ-4-6, REQ-1-2, REQ-1-A7, REQ-1-A8, REQ-1-A10, REQ-1-A18, REQ-1-A28, REQ-1-A29, REQ-1-A32, REQ-1-A5, REQ-1-A6, REQ-1-A9, REQ-1-A16, REQ-1-A25, REQ-2-6, REQ-2-A6, REQ-2-A32, REQ-3-2, REQ-2-A44, REQ-1-A35, REQ-1-A36, REQ-2-A19, REQ-3-A10

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `StartPressA and not BlockedA and not CancelA` | `RequestA` | 조건부 증명 |
| C2 | `StartPressB and not BlockedB and not CancelB` | `RequestB` | 조건부 증명 |

### CHG-002 시작 요청 유지

**While** `Blocked`, `Cancel`, `Withdrawn`, `WaitOver`, `AutoStart`, `SchedOff`, `PrioStart`가 모두 아니고 `StartPress`도 아닌 동안, 충전 제어기는 커넥터마다 `Request`를 직전 주기의 값 그대로 두어야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 버튼에서 손을 떼도 충전이 이어져야 하고, 누르지도 예약하지도 않았는데 시작되면 안 된다. 기다리는 동안 차가 요구하면 바로 시작한다. 집의 여유가 모자라 쉬는 동안에도 요청이 남아 있어야 여유가 생겼을 때 저절로 이어진다. 예약한 시각을 기다리다가 우선 버튼으로 시작하는 것(PrioStart)은 CHG-088이 정한다
- **검증:** 시험: 충전 중 시작 버튼을 떼도 relay_a가 1로 남는다. 차가 1일 때 시작 버튼을 눌렀다 떼고 30초 뒤 차가 2가 되면 그 호출에서 relay_a가 1이다(집의 여유는 6A 이상). 여유가 모자라 1시간을 쉬어도 lamp_a가 4로 남는다
- **출처:** REQ-8-5, REQ-7-A70, REQ-6-A8, REQ-5-9, REQ-4-A7, REQ-1-2, REQ-1-A29, REQ-1-A38, REQ-1-A5, REQ-1-A6, REQ-1-A7, REQ-1-A9, REQ-1-A10, REQ-1-A11, REQ-1-A16, REQ-1-A18, REQ-1-A25, REQ-1-A28, REQ-2-4, REQ-2-5, REQ-2-6, REQ-2-A5, REQ-2-A9, REQ-2-A27, REQ-2-A6, REQ-3-2, REQ-2-A44, REQ-1-A27, REQ-3-A24, REQ-3-A30

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not BlockedA and not CancelA and not WithdrawnA and not WaitOverA and not AutoStartA and not SchedOffA and not PrioStartA and not StartPressA` | `RequestA == pre(RequestA)` | 조건부 증명 |
| C2 | `not BlockedB and not CancelB and not WithdrawnB and not WaitOverB and not AutoStartB and not SchedOffB and not PrioStartB and not StartPressB` | `RequestB == pre(RequestB)` | 조건부 증명 |

### CHG-003 받아들이는 정지로 시작 요청 지우기

**While** `StopOk`인 동안, 충전 제어기는 커넥터마다 `Request`를 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 잠겨 있는 동안(전기가 한 번이라도 통한 뒤)에는 시작할 때 댄 카드를 대고 있어야만 정지 버튼을 받아들인다. 남의 충전을 함부로 멈추지 못하게 하기 위해서이다. 잠기기 전에는 누가 눌러도 받아들인다. 시작 버튼도 함께 눌렸는지는 따지지 않는다. 요청이 지워지면 CHG-007에 따라 같은 주기에 릴레이가 떨어진다. 정지 버튼을 뗀 뒤에는 CHG-001의 시작이 있어야만 다시 붙는다. 예약이 켜져 있으면 예약이 되살아났을 때(CHG-049)에도 붙는다. 누설이나 과열로 고장이 나서 잠금이 풀린 동안에도 카드 없이 누른 정지 버튼은 받아들이지 않는다(REQ-6-A8, REQ-6-A23). 이때는 전기가 이미 끊겨 있다.
- **검증:** 시험: 카드 1을 댄 채 충전 중 stop_btn_a가 1인 모든 호출에서 relay_a와 offer_a_da가 0이고 lock_a는 1, lamp_a는 4이다. card_id가 0, 2, 99이면 충전 중 stop_btn_a가 1이어도 relay_a가 1로 남고 offer_a_da도 바뀌지 않는다. 시작 버튼을 누르지 않은 채 정지 버튼을 떼면 0으로 남고, 카드 1을 뗐다가 다시 대지 않으면 시작 버튼을 새로 눌러도 0으로 남는다. 정지 버튼을 누르고 있는 동안 처음 누른 시작 버튼은 정지 버튼을 떼도 충전을 시작하지 않는다. 카드 1을 댄 채 두 커넥터가 함께 충전 중 stop_btn_a가 1이 된 그 호출에서 relay_a는 0, relay_b는 1이다. 충전 중 leak_a가 1이 되어 lock_a가 0인 동안 card_id 0으로 stop_btn_a를 눌렀다 떼어도 lamp_a가 4로 남고, leak_a가 0이 되고 1분 뒤 relay_a가 1이다.
- **출처:** REQ-5-A51, REQ-6-A8, REQ-6-A23, REQ-5-A1, REQ-5-A11, REQ-5-9, REQ-5-10, REQ-4-A10, REQ-1-4, REQ-1-A7, REQ-1-A18, REQ-1-A28, REQ-3-2, REQ-3-A6, REQ-3-A23, REQ-3-A30

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `StopOkA` | `not RequestA` | 조건부 증명 |
| C2 | `StopOkB` | `not RequestB` | 조건부 증명 |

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
- **근거:** 차가 빠진 커넥터에 전기가 통하면 사람이 감전될 수 있다. 다음에 꽂은 차가 카드를 대지도 누르지도 예약하지도 않았는데 충전을 시작하는 것도 막는다
- **검증:** 시험: 충전 중 car_a가 0이 된 그 호출에서 relay_a가 0이고, 다시 car_a가 2가 되어도 시작 버튼을 새로 누르기 전에는 relay_a가 0이다. 그 호출에서 lock_a, user_a, lamp_a도 0이다
- **출처:** REQ-7-A66, REQ-6-A8, REQ-5-A14, REQ-1-2, REQ-1-A9, REQ-1-A28

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CarA == 'NoCar'` | `not RequestA` | 조건부 증명 |
| C2 | `CarB == 'NoCar'` | `not RequestB` | 조건부 증명 |

### CHG-006 과전류가 이어지면 시작 요청 지우기

**If** `OverTrip`이면, 충전 제어기는 커넥터마다 `Request`를 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 이상 상황
- **근거:** 차가 내준 전류를 지키지 않으면 알려 주는 것만으로는 케이블을 지킬 수 없다. 끊어야 한다. 저절로 다시 시도하지 않고 시작 버튼을 다시 눌러야 충전한다. 두 대가 충전 중일 때 한 대가 내준 전류보다 1.0A 넘게 더 써서 실제 집 전체 전류가 집 한도를 넘으면(Surge) 5초를 기다리지 않고 그쪽만 바로 끊는다. 집의 여유가 줄어 내준 전류를 줄였는데 차가 따르지 않은 경우도 같다
- **검증:** 시험: 집의 여유가 넉넉하고 offer_a_da 160으로 충전 중일 때 meas_a_da를 171로 두면 그 50번째 호출까지 relay_a가 1이고 51번째 호출에서 0이 된다. 그 뒤 시작 버튼을 새로 누르기 전에는 0으로 남는다. 두 대: 케이블 200과 200, 집 한도 400, 집의 다른 전류 0으로 둘 다 200으로 충전 중이고 meas_a_da가 200일 때 meas_b_da가 250이 된 그 호출에서 relay_b가 0, lamp_b가 4이고, relay_a는 1, offer_a_da는 200 그대로이다. meas_b_da가 211이 된 그 호출에서도 같고, 210이면 계속 충전한다. meas_a_da가 100이고 meas_b_da가 220이면 합이 320이라 50번째 호출까지 relay_b가 1이고 51번째 호출에서 0이다. meas_a_da가 180이면 meas_b_da가 220일 때(합 400)는 바로 끊지 않고 221이 된 그 호출에서 relay_b가 0이다. 집 한도가 600이면 meas_b_da가 250이어도 50번째 호출까지 relay_b가 1이고 51번째 호출에서 0이다. 케이블 160과 160, 여유 80으로 A가 80으로 충전하다가 B가 붙어 둘 다 40일 때 meas_a_da가 60이고 meas_b_da가 40이면 전류가 낮아진 뒤 5초를 넘겨 relay_a가 0이고, meas_a_da가 40이고 meas_b_da가 60이면 그 호출에서 relay_b가 0, offer_a_da가 60이다. A가 혼자 160으로 충전하다가 B가 붙을 차례가 되어 offer_a_da가 100으로 낮아진 뒤에도 meas_a_da가 160이면, 낮아진 뒤 5초가 될 때까지는 relay_a가 1이다
- **출처:** REQ-7-A15, REQ-4-A12, REQ-4-A13, REQ-4-A14, REQ-4-A15, REQ-4-A16, REQ-4-A17, REQ-4-A10, REQ-4-A7, REQ-4-A5, REQ-3-A41, REQ-1-A1, REQ-1-A2, REQ-1-A11, REQ-1-A23, REQ-1-A38, REQ-2-2, REQ-2-A1, REQ-2-A2, REQ-2-A6, REQ-3-A5, REQ-1-5, REQ-1-A12, REQ-1-A15, REQ-3-A25

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `OverTripA` | `not RequestA` | 조건부 증명 |
| C2 | `OverTripB` | `not RequestB` | 조건부 증명 |

### CHG-024 차가 요구를 거두면 시작 요청 지우기

**If** `Withdrawn`이면, 충전 제어기는 커넥터마다 `Request`를 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 충전 중 차가 요구를 거두면 그 충전은 끝이다. 차가 다시 요구해도 시작 버튼을 다시 눌러야 하므로 릴레이가 차를 따라 붙었다 떨어지지 않는다. 예약 시간 안에서도 같아서, 차가 다시 요구해도 그 예약 시간에는 저절로 시작하지 않는다(CHG-049). 집의 여유가 모자라 쉬는 동안(직전 주기의 Relay가 거짓)에 거둔 것은 해당하지 않아 요청이 남는다
- **검증:** 시험: 충전 중 car_a를 2, 1, 2로 바꾸면 relay_a가 1, 0, 0이고 lamp_a가 2, 4, 4이고 lock_a는 1로 남는다. 그 뒤 시작 버튼을 새로 누르면 다시 충전한다. 여유가 모자라 쉬는 중에 car_a를 2, 1, 2로 바꾸면 lamp_a가 4, 4, 4이고 여유가 10초 이어지면 충전한다
- **출처:** REQ-7-A70, REQ-4-A10, REQ-4-A3, REQ-1-A5, REQ-1-A16, REQ-1-A24, REQ-1-A25, REQ-3-A24, REQ-3-A30

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `WithdrawnA` | `not RequestA` | 조건부 증명 |
| C2 | `WithdrawnB` | `not RequestB` | 조건부 증명 |

### CHG-025 60초가 지나면 시작 요청 지우기

**If** `WaitOver`이면, 충전 제어기는 커넥터마다 `Request`를 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 오래전에 누른 시작 때문에 아무도 모르게 충전이 시작되지 않게 한다. 같은 주기에 차가 요구해도 시작하지 않는다. 예약 시간 안에서는 60초를 세지 않으므로(CHG-027) 해당하지 않는다
- **검증:** 시험: 아직 전기가 통한 적이 없어 lock_a가 0이고 차가 1일 때 시작 버튼을 눌렀다 떼면, 누른 호출에서 600번째 뒤(60.0초) 호출까지 lamp_a가 4이고 601번째 뒤 호출부터 1이다. 600번째 뒤 호출에서 차가 2가 되고 집의 여유가 6A 이상이면 충전하고, 601번째 뒤 호출에서 처음 2가 되면 충전하지 않는다
- **출처:** REQ-1-A29, REQ-1-A38, REQ-2-A33, REQ-2-A9

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `WaitOverA` | `not RequestA` | 조건부 증명 |
| C2 | `WaitOverB` | `not RequestB` | 조건부 증명 |

### CHG-038 쉬는 동안 시작 버튼을 누르면 시작 요청 지우기

**If** `Cancel`이면, 충전 제어기는 커넥터마다 `Request`를 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 쉬는 동안 기다림 표시를 본 사용자가 시작 버튼을 다시 누르는 것은 충전 요청을 취소하는 것이다. 그 뒤 여유가 돌아와도 저절로 충전되지 않는다. 누가 눌렀든, 충전하다가 쉬는 중이어서 잠겨 있든 같다. 정지 버튼과 달리 카드가 없어도 된다. 취소해도 잠금은 풀리지 않는다. 취소한 뒤에는 잠겨 있지 않으면 CHG-022에 따라 꽂힘 표시, 잠겨 있으면 CHG-063에 따라 기다림 표시가 된다. 예약 시간 안이면 그 예약 시간에는 저절로 다시 시작하지 않는다(CHG-049). 고장 때문에 쉬는 동안 누른 시작 버튼은 취소가 아니다(REQ-6-A8).
- **검증:** 시험: 여유가 59라 쉬는 중에 시작 버튼을 새로 누르면 그 호출에서 lamp_a가 1이고(충전한 적이 없어 lock_a가 0일 때), 여유가 60 이상으로 10초 넘게 이어져도 relay_a가 0이다. 버튼을 떼었다가 다시 누르면 그 호출에서 relay_a가 1이다. 충전하다가 여유가 59가 되어 쉬는 중이면(lock_a 1) card_id 0으로 시작 버튼을 새로 눌러도 취소되어 lamp_a가 4, lock_a가 1이고 여유가 돌아와 10초 넘게 이어져도 relay_a가 0이다. 충전 중 leak_a가 1이 되어 쉬는 동안 시작 버튼을 새로 눌러도 lamp_a가 4로 남고 고장이 끝나면 relay_a가 1이다.
- **출처:** REQ-8-A59, REQ-6-A44, REQ-6-A49, REQ-6-A8, REQ-6-A23, REQ-5-A5, REQ-2-A44, REQ-3-A10, REQ-3-A23

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CancelA` | `not RequestA` | 조건부 증명 |
| C2 | `CancelB` | `not RequestB` | 조건부 증명 |

### CHG-046 예약 시간 밖에는 시작 요청 지우기

**While** `Shut`인 동안, 충전 제어기는 커넥터마다 `Request`를 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 예약을 켜 둔 커넥터는 예약 시간 밖에 절대 충전하지 않는다. 요청이 지워지면 CHG-007에 따라 같은 주기에 릴레이가 떨어진다. 끝 시각이 되면 다 차지 않았어도 끝난다. 시작 버튼을 눌러도, 예약을 켜기 전에 이미 충전 중이었어도 같다
- **검증:** 시험: sched_on_a 1, 시작 1380(23:00), 끝 420(07:00). clock_min이 420~1379인 모든 호출에서 시작 버튼을 눌러도 relay_a와 offer_a_da가 0이다(우선이 걸려 있지 않을 때). 충전 중 clock_min이 419에서 420이 된 그 호출에서 relay_a가 0이다. 예약이 꺼진 채 12:00에 충전 중 sched_on_a가 1이 된 그 호출에서 relay_a가 0이다. sched_on_a가 0이면 시각과 관계없이 충전한다. 우선이 걸렸을 때는 CHG-088의 시험을 따른다
- **출처:** REQ-8-A55, REQ-8-A53, REQ-8-A41, REQ-8-A15, REQ-8-A32, REQ-8-A31, REQ-8-A28, REQ-8-5, REQ-7-A24, REQ-7-A1, REQ-4-A11, REQ-4-A10, REQ-4-A7, REQ-4-3, REQ-4-6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `ShutA` | `not RequestA` | 조건부 증명 |
| C2 | `ShutB` | `not RequestB` | 조건부 증명 |

### CHG-047 예약 시간에 저절로 시작하기

**If** `AutoStart`이면, 충전 제어기는 커넥터마다 `Request`를 참으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 시작 버튼을 누르지 않아도 예약 시간이 되면 충전한다. 다만 차를 꽂은 뒤 등록된 카드가 인증되어 있어야 한다. 카드를 대고 시작 버튼까지 눌러 걸어 두었거나(CHG-066), 카드만 댔으면 10분 안에 예약한 시각이 되어야 한다. 한 번 충전을 시작한 차는 주인이 카드로 잠금을 풀었어도 차를 뽑을 때까지 다음 날 예약 시각마다 저절로 충전한다. 차가 이미 요구하고 있고 집의 여유가 6A 이상이며 다른 커넥터가 충전 중도 아니면 시작 시각이 된 그 주기에 전기가 통한다
- **검증:** 시험: 예약 23:00~07:00, 20:00에 차를 꽂고 카드 1을 대고 시작 버튼을 눌러 걸어 둔 뒤 버튼을 더 누르지 않고 여유 200, 케이블 160일 때: car_a가 2이면 clock_min이 1379인 호출까지 relay_a가 0이고 1380이 된 첫 호출에서 relay_a가 1, offer_a_da가 160, lamp_a가 2이다. 23:00에 car_a가 1이고 23:05에 2가 되면 그 호출에서 relay_a가 1이다. 01:00에 car_a가 0에서 2가 되고 이어서 카드 1을 대면 카드를 댄 그 호출에서 relay_a가 1이다. 카드를 대지 않았거나, 20:00에 카드만 대고 시작 버튼을 누르지 않았으면 07:00까지 relay_a가 0, lamp_a가 1이다. 22:55에 카드만 대면 23:00에 relay_a가 1이다. 01:00에 충전 중 카드 1을 새로 대어 잠금을 풀고 차를 꽂아 두면 그날 밤에는 relay_a가 0이고, 다음 23:00에 카드도 버튼도 없이 relay_a와 lock_a가 1이다. 08:00에 카드 1로 잠금만 풀었을 때도 23:00에 같다. 예약 01:00~05:00처럼 시작이 끝보다 작아도 같다
- **출처:** REQ-5-A41, REQ-5-A33, REQ-5-A26, REQ-5-A24, REQ-5-A2, REQ-5-A3, REQ-5-A4, REQ-5-2, REQ-4-A11, REQ-4-A10, REQ-4-A7, REQ-4-A6, REQ-4-2, REQ-4-4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AutoStartA` | `RequestA` | 조건부 증명 |
| C2 | `AutoStartB` | `RequestB` | 조건부 증명 |

### CHG-023 커넥터 수

충전 제어기는 커넥터 A와 커넥터 B를, 둘이 같은 주기에 붙을 수 있게 될 때 B만 늦춰 붙일 수 있는 것과, 둘 다 태양광 모드인데 남는 전기가 한 대 몫뿐이고 어느 쪽을 충전할지 달리 정해지지 않으면 A를 고르는 것과, 카드 하나가 두 커넥터에 함께 걸린 채 두 시작 버튼이 같은 주기에 눌리거나 두 커넥터의 예약 시작 시각이 같은 주기에 되면 A를 고르는 것과, 두 우선 버튼이 같은 주기에 눌리면 A에만 우선이 걸리는 것 말고는 같은 규칙으로 다뤄야 한다

- **분류:** 제약 · 필수 · EARS 상시
- **근거:** 요청 3에서 커넥터가 하나 더 붙었다. 이름이 _a, _a_da, _a_min, _a_dc로 끝나는 controller.h의 입출력은 커넥터 A, _b, _b_da, _b_min, _b_dc로 끝나는 것은 커넥터 B의 것이고, home_limit_da, home_load_da, clock_min, card_id, card_msg, reset_btn, solar_spare_da는 둘이 함께 쓴다. 이름이 lock_a, user_a인 것은 커넥터 A, lock_b, user_b인 것은 커넥터 B의 것이다. 예약 설정과 태양광 모드 설정은 커넥터마다 따로이다. 우선 버튼(prio_btn_a, prio_btn_b)과 우선 표시(prio_a, prio_b)도 커넥터마다 따로이다
- **검증:** 검사: controller.h의 입력 30개와 출력 17개를 모두 쓰고, 두 커넥터에 같은 규칙을 적용한다
- **출처:** REQ-8-A59, REQ-8-A6, REQ-8-1, REQ-7-A3, REQ-7-2, REQ-4-2, REQ-1-1, REQ-3-1, REQ-3-2, REQ-3-A19

**계약 없음 (증명 대상 아님):** 제품의 범위를 정하는 문장이라 신호 사이의 식으로 쓸 것이 없다

### CHG-057 인증된 카드

충전 제어기는 커넥터마다 `User`를, 커넥터 A는 `ChooseB`이면, 커넥터 B는 `ChooseA`이면 0으로, 아니면 `Kept`와 같게 해야 한다

- **분류:** 보안 · 필수 · EARS 상시
- **근거:** 누구 카드로 충전하는지 기억한다. 등록된 카드를 대면 차가 꽂혀 있고 인증된 카드가 없는 커넥터에 인증된다. 충전이 시작되면 차가 없어질 때까지 바뀌지 않는다. 그 카드를 새로 대면(Release) 충전이 끝나고 잠금이 풀리지만 인증은 남는다. 인증은 차를 뽑을 때 지운다. 그런 커넥터가 둘이면 두 곳에 함께 걸어 두었다가 시작 버튼을 누른 커넥터로, 버튼 없이 어느 커넥터의 예약 시작 시각이 먼저 오면 그 커넥터로 정하고 나머지는 지운다. 태양광 모드로 기다리기만 하다가 카드를 댄 지 24시간을 넘긴 차의 인증도 지운다(CHG-084)
- **검증:** 시험: 여기서는 아무 카드도 미리 대지 않은 채 시작한다. A에만 차가 있을 때 카드 5를 대면 그 호출에서 user_a가 5, user_b가 0이다. 카드 5 대신 카드 99이면 user_a가 0으로 남는다. 카드 5를 댄 뒤 B에 차를 꽂고 카드 5를 다시 대면 user_a와 user_b가 모두 5이고, 거기서 car_a가 0이 되면 둘 다 0이다. 두 커넥터에 모두 차가 있고 인증이 없을 때 카드 5를 대면 user_a와 user_b가 모두 5이고, B의 시작 버튼을 새로 누른 그 호출에서 user_a가 0, user_b가 5, relay_b가 1이다. A가 카드 5로 충전 중일 때 카드 7을 대면 user_a는 5로 남고, 카드 5를 새로 대면 그 호출에서 relay_a, offer_a_da, lock_a가 모두 0이고 user_a는 5로 남는다. A에 예약 23:00~07:00이 켜져 있고 두 커넥터에 모두 차가 있을 때 22:55에 카드 5만 대면 23:00이 된 첫 호출에서 user_a가 5, user_b가 0, relay_a가 1이다. 차가 없을 때 댄 카드는 user_a를 바꾸지 않는다. 카드 5를 댄 뒤 car_a가 0이 되면(충전 중이어도) user_a가 0이다
- **출처:** REQ-7-A63, REQ-7-A66, REQ-7-A51, REQ-7-A8, REQ-5-A41, REQ-5-A23, REQ-5-A26, REQ-5-A3, REQ-5-A16, REQ-5-A24, REQ-5-A4, REQ-5-A9, REQ-5-A10, REQ-5-A13, REQ-5-A14, REQ-5-2, REQ-5-3, REQ-5-5, REQ-5-9

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `UserA == (0 if ChooseB else KeptA)` | 조건부 증명 |
| C2 | 항상 | `UserB == (0 if ChooseA else KeptB)` | 조건부 증명 |

### CHG-058 카드를 댄 뒤 지난 시간

충전 제어기는 커넥터마다 `OwnerStop`이면 `CardAge`를 6001로, 그렇지 않고 `Grant`이거나, `TapCard`이면서 `OwnerHere`이면 0으로, 둘 다 아니면 직전 주기의 값에 1을 더한 값과 6001 가운데 작은 값으로 해야 한다

- **분류:** 보안 · 필수 · EARS 상시
- **근거:** 카드를 대고 10분이 지나도록 시작 버튼을 누르지 않으면 그 카드를 없던 것으로 한다. 10분이 지나면 Expired가 되어 CHG-057에 따라 User가 0이 된다. 시작 요청이 살아 있거나 잠겨 있으면 지나도 지우지 않는다. 예약이 켜져 있어도 카드만 대고 시작 버튼을 누르지 않았으면 10분 뒤 지운다. 시작 버튼까지 눌렀거나 충전을 시작한 카드(Armed)는 예약이 켜져 있는지, 잠금을 풀었는지와 관계없이 10분이 지나도 차를 뽑을 때까지 남는다. 충전을 멈추는 데 쓴 카드는 다시 시작하는 데 쓸 수 없으므로 10분이 이미 지난 것으로 한다(신고 5-1).
- **검증:** 시험: 예약이 꺼져 있고 car_a가 2일 때 카드 1을 대면, 댄 호출에서 6000번째 뒤(10분) 호출에 시작 버튼을 새로 누르면 relay_a가 1이고, 6001번째 뒤 호출에 처음 누르면 user_a와 relay_a가 0, lamp_a가 1이다. 예약 23:00~07:00일 때 20:00에 카드 1만 대면 6001번째 뒤 호출에 user_a가 0이고 23:00에 relay_a가 0이다. 20:00에 카드 1을 대고 5분 뒤 시작 버튼을 눌렀다 떼면 23:00까지 user_a가 1이고 그 첫 호출에서 relay_a가 1이다. 예약이 꺼진 채 충전하다가 카드 1로 끝내고 1시간이 지나도 user_a가 1이고, 카드 1을 다시 대고 시작 버튼을 새로 누르면 relay_a가 1이며, car_a가 0이 된 호출에서 user_a가 0이다
- **출처:** REQ-6-A24, REQ-6-A13, REQ-5-A51, REQ-5-A41, REQ-5-A33, REQ-5-A3, REQ-5-A16, REQ-5-3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `CardAgeA == (6001 if OwnerStopA else 0 if GrantA or (TapCard and OwnerHereA) else min(pre(CardAgeA) + 1, 6001))` | 조건부 증명 |
| C2 | 항상 | `CardAgeB == (6001 if OwnerStopB else 0 if GrantB or (TapCard and OwnerHereB) else min(pre(CardAgeB) + 1, 6001))` | 조건부 증명 |

### CHG-066 예약에 걸어 둠

충전 제어기는 커넥터마다 `User`가 0이 아니고 다른 커넥터의 `User`와 다르며, 직전 주기의 `Armed`나 직전 주기의 `Lock`이 참이거나 `StartPress`이고 `Car`가 `Full`이 아니면 `Armed`를 참으로, 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 카드를 대고 시작 버튼까지 눌러 걸어 둔 차는 10분과 상관없이 예약한 시각에 충전한다. 카드만 댄 차와 가려내기 위해 기억한다
- **검증:** 시험: CHG-047과 CHG-058의 시험으로 확인한다. 20:00에 걸어 둔 뒤 stop_btn_a를 눌렀다 떼면 그날 밤에는 relay_a가 0이고 다음 날 23:00에 1이다
- **출처:** REQ-5-A41, REQ-5-A33, REQ-5-A3, REQ-5-A22, REQ-5-A26

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `ArmedA == (UserA != 0 and UserA != UserB and (pre(ArmedA) or pre(LockA) or (StartPressA and CarA != 'Full')))` | 조건부 증명 |
| C2 | 항상 | `ArmedB == (UserB != 0 and UserB != UserA and (pre(ArmedB) or pre(LockB) or (StartPressB and CarB != 'Full')))` | 조건부 증명 |

### CHG-059 인증된 카드가 없으면 시작 요청 지우기

**While** `User`가 0인 동안, 충전 제어기는 커넥터마다 `Request`를 거짓으로 해야 한다

- **분류:** 보안 · 필수 · EARS 상태
- **근거:** 등록된 카드를 대지 않은 커넥터에는 시작 버튼이나 예약이 있어도 전기가 통하지 않는다. 차를 뽑아 인증이 지워지면 같은 주기에 충전도 끝난다
- **검증:** 시험: user_a가 0인 모든 호출에서 relay_a가 0이다. 카드 없이 시작 버튼을 눌러도, 예약 시간이 되어도 같다
- **출처:** REQ-5-A34, REQ-5-A2, REQ-5-A16, REQ-5-A24, REQ-5-2, REQ-5-3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `UserA == 0` | `not RequestA` | 조건부 증명 |
| C2 | `UserB == 0` | `not RequestB` | 조건부 증명 |

### CHG-067 카드로 끝내면 시작 요청 지우기

**If** `Release`이면, 충전 제어기는 커넥터마다 `Request`를 거짓으로 해야 한다

- **분류:** 보안 · 필수 · EARS 이상 상황
- **근거:** 시작할 때 댄 카드를 새로 대면 정지 버튼을 누르지 않아도 충전을 끝낸다. 전기가 통하는 커넥터를 풀면 충전 중에 빠질 수 있으므로, 잠금을 푸는 주기에 전기도 끊는다
- **검증:** 시험: 카드 1로 충전 중 카드 1을 새로 댄 그 호출에서 relay_a, offer_a_da, lock_a가 0이고 user_a는 1이다. 그 뒤 카드를 뗀 채 시작 버튼을 새로 누르면 relay_a가 0으로 남고, 카드 1을 다시 댄 뒤 시작 버튼을 새로 누르면 relay_a와 lock_a가 1이다
- **출처:** REQ-6-A13, REQ-6-A8, REQ-5-A51, REQ-5-A41, REQ-5-A9, REQ-5-A10, REQ-5-A23, REQ-5-A24, REQ-5-5, REQ-5-9

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `ReleaseA` | `not RequestA` | 조건부 증명 |
| C2 | `ReleaseB` | `not RequestB` | 조건부 증명 |

### CHG-060 기다리던 예약을 끄면 바로 시작하기

**If** `SchedOff`이고 `Blocked`가 아니면, 충전 제어기는 커넥터마다 `Request`를 참으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 예약한 시각을 기다리던 차의 예약을 끄면 시작 버튼을 누르지 않아도 바로 충전한다(신고 4-1). 다른 차가 충전 중이면 CHG-039에 따라 1초 뒤에 붙고, 집의 여유가 모자라면 쉬었다가 충전한다
- **검증:** 시험: 예약 23:00~07:00, 여유 200, 케이블 160. 12:00에 차를 꽂고(car_a 2) 카드 1을 대고 시작 버튼을 눌러 lamp_a가 4인 채 1시간이 지난 뒤 sched_on_a가 0이 된 그 호출에서 relay_a가 1, offer_a_da가 160이다. 시작 버튼을 누르지 않고 카드 1만 댄 지 6000번째 뒤 호출까지 sched_on_a가 0이 되어도 그 호출에서 relay_a가 1이고, 6001번째 뒤 호출이면 user_a와 relay_a가 0이다. 카드를 대지 않았거나 stop_btn_a로 건너뛰는 중이면 relay_a가 0으로 남는다. solar_on_a가 1이면, 그 호출까지 solar_spare_da가 60 이상으로 600번 이어졌을 때는 그 호출에서 relay_a가 1이고, 599번이면 그 호출에서 relay_a가 0, lamp_a가 4이다가 이어서 600번째가 되는 다음 호출에서 1이다
- **출처:** REQ-8-A32, REQ-7-A63, REQ-7-A67, REQ-7-A51, REQ-7-A14, REQ-5-A22, REQ-4-A21, REQ-5-2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SchedOffA and not BlockedA` | `RequestA` | 조건부 증명 |
| C2 | `SchedOffB and not BlockedB` | `RequestB` | 조건부 증명 |

### CHG-061 예약한 시각을 기다리는 중 기록

충전 제어기는 커넥터마다 `Closed`이고 `SchedStart`와 `SchedEnd`가 다르며 `Skip`이 거짓이고, `User`가 0이 아니면서 다른 커넥터의 `User`와 다르고, `Car`가 `NoCar`가 아니고 `Finished`와 `Request`가 거짓이면 `Awaiting`을 참으로, 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 예약을 끈 주기에, 바로 앞까지 예약한 시각을 기다리고 있었는지 가려낸다
- **검증:** 시험: CHG-060의 시험으로 확인한다
- **출처:** REQ-8-5, REQ-7-A63, REQ-7-A51, REQ-5-A22, REQ-4-A21

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `AwaitingA == (ClosedA and SchedStartA != SchedEndA and not SkipA and UserA != 0 and UserA != UserB and CarA != 'NoCar' and not FinishedA and not RequestA)` | 조건부 증명 |
| C2 | 항상 | `AwaitingB == (ClosedB and SchedStartB != SchedEndB and not SkipB and UserB != 0 and UserB != UserA and CarB != 'NoCar' and not FinishedB and not RequestB)` | 조건부 증명 |

### CHG-062 커넥터 잠금

충전 제어기는 커넥터마다 `Relay`가 참이거나, 직전 주기의 `Lock`이 참이고 `Release`가 아니며 `Car`가 `NoCar`가 아니고 `Fault`가 `NoFault`이면 `Lock`을 참으로, 아니면 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상시
- **근거:** 충전이 시작되면 잠그고, 시작할 때 댄 카드를 새로 대야만 푼다. 차가 없으면 지킬 것이 없으므로 푼다. 다 찼거나, 정지했거나, 쉬는 중이거나, 과전류로 끝났거나, 예약 시간이 끝났어도 카드를 대기 전에는 풀지 않는다. 고장이 났을 때만은 차를 뺄 수 있도록 카드 없이 바로 푼다(REQ-6-3)
- **검증:** 시험: relay_a가 처음 1이 된 호출부터 lock_a가 1이고, 그 뒤 car_a가 3이나 1이 되거나, 여유가 59가 되거나, stop_btn_a를 누르거나, 카드 2나 99를 대도 1로 남는다. 카드 1을 새로 댄 그 호출과 car_a가 0이 된 그 호출에서 0이다. 잠금을 푼 뒤 카드 1을 다시 대고 시작 버튼을 눌러 다시 충전하면 다시 1이다. 충전 중 leak_a가 1이 되거나 temp_a_dc가 901이 된 그 호출에서 0이고, 1분 뒤 다시 충전하는 호출에서 1이다. 다 찬 채 잠겨 있다가 고장으로 풀렸으면 고장이 끝나도 0이다. 카드 1을 댄 채 시작했으면 떼었다가 다시 댄 호출에서 0이다
- **출처:** REQ-8-A32, REQ-7-A8, REQ-6-A13, REQ-6-A24, REQ-6-A23, REQ-6-3, REQ-6-4, REQ-5-A41, REQ-5-A22, REQ-5-A6, REQ-5-A16, REQ-5-A24, REQ-5-A9, REQ-5-A14, REQ-5-4, REQ-5-5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `LockA == (RelayA or (pre(LockA) and not ReleaseA and CarA != 'NoCar' and FaultA == 'NoFault'))` | 조건부 증명 |
| C2 | 항상 | `LockB == (RelayB or (pre(LockB) and not ReleaseB and CarB != 'NoCar' and FaultB == 'NoFault'))` | 조건부 증명 |

### CHG-065 남이 충전을 멈추지 못하기

**While** 직전 주기의 `Request`가 참이고 `Lock`이나 `Began`이 참이며 `User`가 0이 아니었으며, `OwnerHere`가 아니고, `Car`가 `NoCar`도 `Full`도 아니며 `OverTrip`, `Shut`, `Withdrawn`, `WaitOver`, `Cancel`이 모두 아닌 동안, 충전 제어기는 커넥터마다 `Request`를 참으로 두어야 한다

- **분류:** 보안 · 필수 · EARS 상태
- **근거:** 정지 버튼, 다른 카드, 충전 중에 누른 시작 버튼으로는 남의 충전을 끝낼 수 없다. 규칙이 나중에 바뀌어도 지켜야 하는 한계이다. 쉬는 동안 시작 버튼을 새로 눌러 취소하는 것(CHG-038)만 누구나 할 수 있다. 고장으로 잠금이 풀린 동안에도 같다.
- **검증:** 시험: A가 카드 1로 충전 중일 때 card_id를 0, 2, 99로 바꾸고 start_btn_a와 stop_btn_a를 0과 1로 어떻게 바꾸어도, 여유가 있으면 relay_a가 1이다. 충전하다 쉬는 중일 때 card_id 0으로 정지 버튼만 눌러도 lamp_a가 4로 남고, 여유가 10초 이어지면 다시 충전한다. 충전하다 고장 난 동안 card_id 0으로 start_btn_a와 stop_btn_a를 어떻게 누르고 떼어도 고장이 끝나면 relay_a가 1이 된다.
- **출처:** REQ-8-5, REQ-6-A48, REQ-6-A8, REQ-6-A23, REQ-5-A1, REQ-5-A16, REQ-5-A5, REQ-5-A24, REQ-5-9, REQ-5-10

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `(pre(LockA) or pre(BeganA)) and pre(RequestA) and pre(UserA) != 0 and not OwnerHereA and CarA not in {'NoCar','Full'} and not OverTripA and not ShutA and not WithdrawnA and not WaitOverA and not CancelA` | `RequestA` | 조건부 증명 |
| C2 | `(pre(LockB) or pre(BeganB)) and pre(RequestB) and pre(UserB) != 0 and not OwnerHereB and CarB not in {'NoCar','Full'} and not OverTripB and not ShutB and not WithdrawnB and not WaitOverB and not CancelB` | `RequestB` | 조건부 증명 |

### CHG-056 댔던 카드 기억

충전 제어기는 `CardSeen`을 이번 주기의 `CardId`와 같게 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 다음 주기에 카드를 새로 댔는지 가려낸다. 계속 대고 있는 카드로 충전이 시작되자마자 끝나지 않게 한다
- **검증:** 시험: 카드 1을 댄 채 시작 버튼을 누르고 1분 동안 card_id가 1이어도 relay_a가 1로 남고, 0이 되었다가 1이 된 호출에서 relay_a가 0이다
- **출처:** REQ-5-2, REQ-5-5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `CardSeen == CardId` | 증명됨 |

### CHG-064 카드 리더의 안내

충전 제어기는 `CardMsg`를, `CardId`가 0이면 `Quiet`으로, 그렇지 않고 직전 주기의 `CardSeen`과 같으면 직전 주기의 `CardMsg` 그대로, 그렇지 않고 `TapCard`이면서 두 커넥터 가운데 하나라도 `Grant`이거나 `OwnerHere`이면 `Accepted`로, 나머지 모든 경우에는 `Rejected`로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상시
- **근거:** 댄 카드가 받아들여졌는지 사람이 바로 알아야 한다
- **검증:** 시험: 차가 꽂혀 있고 인증이 없을 때 카드 5를 대고 있는 모든 호출에서 card_msg가 1, 떼면 0이다. 카드 99는 2이다. 차가 하나도 없을 때 카드 5는 2이다. A가 카드 5로 충전 중이고 B가 비어 있을 때 카드 7은 2, 카드 5는 1이다
- **출처:** REQ-5-2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `implies(CardId == 0, CardMsg == 'Quiet') and implies(CardId != 0 and CardId == pre(CardSeen), CardMsg == pre(CardMsg)) and implies(TapCard and (GrantA or GrantB or OwnerHereA or OwnerHereB), CardMsg == 'Accepted') and implies(CardId != 0 and CardId != pre(CardSeen) and not (TapCard and (GrantA or GrantB or OwnerHereA or OwnerHereB)), CardMsg == 'Rejected')` | 증명됨 |

### CHG-007 릴레이

충전 제어기는 커넥터마다 `Fault`가 `NoFault`이고 `Request`가 참이고 `Car`가 `Wants`이며 `RoomOk`이고 `SunOk`이며 `Yield`가 아니고, 직전 주기의 `Relay`가 참이거나 직전 주기의 `Resting`이 거짓이거나 `RestDone`이고, `JoinLeft`가 0이면 `Relay`를 참으로, 아니면 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상시
- **근거:** 등록된 카드를 댄 사람이 시작했고 차가 전기를 요구하며 집의 여유가 6A 이상이고 고장 상태가 아닐 때만 전기가 통하고, 하나라도 아니게 되면 같은 주기에 끊긴다. 쉬는 것과 5분을 기다리는 것은 커넥터마다 따로이므로, 한쪽이 쉬어도 다른 쪽은 충전한다. 태양광 모드인 커넥터는 예약 시간 밖에서 태양광에서 남는 전기가 6A 이상이어야 새로 붙고, 충전하다가 모자라지면 합쳐서 10분까지만 이어 간 뒤 끊겨 쉰다(SunOk). 옆 차가 태양광 모드로 충전하고 집의 여유가 12A보다 적거나, 둘 다 태양광 모드인데 남는 전기가 두 대에 모자라면 한쪽이 쉰다. 우선이 걸린 옆 차가 쓰고 6A 이상 남지 않을 때도 쉰다(Yield)
- **검증:** 시험: relay_a가 1인 모든 호출에서 car_a가 2이고 lock_a가 1이고 user_a가 1~50이며, home_limit_da에서 마지막 정상 home_load_da를 뺀 값이 60 이상이다. 충전 중 여유가 60에서 59가 된 그 호출에서 relay_a와 offer_a_da가 0이고 lamp_a가 4이다. 여유가 다시 60 이상이 되어 이어지면 버튼을 누르지 않아도 100번째 호출에서 relay_a가 1이 된다. 충전 중 home_load_da가 -1이나 1001이 되면 600번째 호출까지 계속 충전하고 601번째 호출에서 relay_a가 0, lamp_a가 4가 된다. 두 커넥터가 함께 충전 중 집의 여유가 60이면 둘 다 1이고, 59가 된 그 호출에서 둘 다 0이고 lamp_a와 lamp_b가 4이다. A가 세 번째 쉼이라 5분을 채우는 동안에도 B의 시작 버튼을 새로 누르면 그 호출에서 relay_b가 1이다. 고장의 시험은 CHG-068에 있다. 태양광의 시험은 CHG-079, CHG-080, CHG-082, CHG-083에 있다
- **출처:** REQ-8-A55, REQ-8-A54, REQ-8-A52, REQ-8-A51, REQ-8-A11, REQ-8-A12, REQ-8-A30, REQ-8-A1, REQ-8-A2, REQ-8-A9, REQ-8-A15, REQ-8-A22, REQ-8-A23, REQ-8-A26, REQ-8-A28, REQ-8-A29, REQ-8-5, REQ-7-A61, REQ-7-A67, REQ-7-A41, REQ-7-A44, REQ-7-A46, REQ-7-A49, REQ-7-A53, REQ-7-A59, REQ-7-A43, REQ-7-A45, REQ-7-A42, REQ-7-A4, REQ-7-A8, REQ-7-A10, REQ-7-A13, REQ-7-A24, REQ-7-A34, REQ-7-4, REQ-7-6, REQ-7-7, REQ-7-A7, REQ-7-A14, REQ-7-A22, REQ-7-A3, REQ-6-A48, REQ-6-A49, REQ-6-A8, REQ-6-A24, REQ-6-A34, REQ-6-A3, REQ-6-2, REQ-6-4, REQ-6-5, REQ-5-A16, REQ-5-A22, REQ-5-2, REQ-4-A10, REQ-4-A1, REQ-1-A6, REQ-1-2, REQ-1-3, REQ-1-4, REQ-1-A16, REQ-1-A24, REQ-1-A27, REQ-1-A28, REQ-1-A38, REQ-1-A9, REQ-1-A18, REQ-1-A29, REQ-2-2, REQ-2-4, REQ-2-5, REQ-2-6, REQ-2-A3, REQ-2-A4, REQ-2-A5, REQ-2-A7, REQ-2-A14, REQ-2-A19, REQ-2-A24, REQ-2-A25, REQ-2-A28, REQ-2-A23, REQ-2-A31, REQ-2-A32, REQ-2-A35, REQ-3-2, REQ-3-5, REQ-2-A45, REQ-3-A4, REQ-3-A11, REQ-3-A18, REQ-3-A22, REQ-3-A23, REQ-1-6, REQ-1-A1, REQ-1-A4, REQ-1-A7, REQ-1-A10, REQ-2-3, REQ-2-A42, REQ-2-A44, REQ-3-A1, REQ-3-A2, REQ-3-A3, REQ-3-A10, REQ-3-A14, REQ-3-A17, REQ-3-A19, REQ-3-A20, REQ-3-A21, REQ-3-A26, REQ-3-A27, REQ-3-A29, REQ-3-A31

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `RelayA == (FaultA == 'NoFault' and RequestA and CarA == 'Wants' and RoomOk and SunOkA and not YieldA and (pre(RelayA) or not pre(RestingA) or RestDoneA) and JoinLeftA == 0)` | 조건부 증명 |
| C2 | 항상 | `RelayB == (FaultB == 'NoFault' and RequestB and CarB == 'Wants' and RoomOk and SunOkB and not YieldB and (pre(RelayB) or not pre(RestingB) or RestDoneB) and JoinLeftB == 0)` | 조건부 증명 |

### CHG-008 온도 때문에 낮추기 전의 전류

**While** `Relay`가 참인 동안, 충전 제어기는 커넥터마다 `Base`를 `Cap`, 자기 `Rise`(직전 주기에 전기가 통했으면 직전 주기의 `Base`에 0.1A를 더한 값이되 `Both`가 아닐 때는 적어도 6A, 통하지 않았으면 한계 없음), 그리고 `Both`이면서 어느 커넥터에도 `Prio`가 걸려 있지 않으면 다른 커넥터의 `Rise`까지 가운데 가장 작은 값과 같게 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 케이블이 버티는 값과 집 한도를 넘지 않으면서 되도록 빨리 충전한다. 줄일 때는 같은 주기에 바로 줄이고, 올릴 때는 1초에 1.0A씩(1주기에 0.1A씩) 올린다. 둘로 나눌 때 어느 쪽에도 우선이 없으면 두 커넥터의 Cap과 Rise가 모두 같은 최솟값에 들어가므로 두 커넥터의 Base가 언제나 같다. 한쪽에만 우선이 걸리면 우선 쪽의 Cap은 LeadCap(집의 여유의 3분의 2 이상, 또는 케이블이 버티는 값), 다른 쪽의 Cap은 FollowCap이라 우선 쪽이 두 배 이상 받는다(CHG-089). 차에 실제로 알려 주는 Offer는 이 값을 CHG-074에 따라 온도 때문에 더 낮춘 것이고, 뜨겁지 않으면 Base와 같다. 케이블 굵기가 다르면 작은 쪽에 맞춘다. 집의 여유가 12A보다 적어도 반씩 나눈다. 태양광 모드인 차와 함께 충전하는 보통 차도 두 커넥터의 Cap이 같으므로 태양광 모드인 차와 같은 전류를 받고, 집의 여유가 남아도 더 올리지 않는다(REQ-7-A5)
- **검증:** 시험: 한 대만 있을 때: 전기가 붙는 호출의 offer_a_da는 cable_a_da와 집의 여유 가운데 작은 값이다(여유가 넉넉할 때 cable_a_da 60, 160, 320에서, cable_a_da 160일 때 여유 60, 159, 160, 161에서 확인). 케이블 320, 여유 200으로 충전 중 여유가 300이 되면 그 호출에서 201, 100번째 호출에서 300이고, 여유가 100이 되면 그 호출에서 100이다. 뜨겁지 않으므로 offer_a_da로 확인한다. 두 대가 함께일 때: 케이블 320과 320, 여유 300이면 둘 다 150이고, 케이블 320과 100이면 둘 다 100이며, 여유 301이면 둘 다 150, 여유 119이면 둘 다 59, 여유 100이면 둘 다 50, 여유 60이면 둘 다 30이다. 어느 쪽에도 우선이 없고 relay_a와 relay_b가 모두 1인 모든 호출에서 offer_a_da와 offer_b_da가 같다. 여유 100으로 둘 다 50일 때 카드 2를 대면 그 호출에서 offer_a_da가 60이고 다음 호출에서 61이다. home_load_da가 이상한 동안에는 마지막 정상값으로 여유를 구한다. 우선이 걸렸을 때는 CHG-089의 시험을 따른다
- **출처:** REQ-8-A55, REQ-8-A52, REQ-8-A51, REQ-8-A49, REQ-8-A12, REQ-8-A25, REQ-8-A26, REQ-8-A29, REQ-8-A30, REQ-8-A1, REQ-8-A2, REQ-8-A6, REQ-8-A9, REQ-8-A10, REQ-8-A20, REQ-8-A21, REQ-8-A22, REQ-8-A23, REQ-8-A24, REQ-8-3, REQ-8-4, REQ-8-5, REQ-7-A67, REQ-4-A16, REQ-7-A53, REQ-7-A4, REQ-7-A10, REQ-7-A27, REQ-7-6, REQ-7-A24, REQ-7-A29, REQ-7-A30, REQ-7-A34, REQ-7-3, REQ-7-A2, REQ-7-A3, REQ-7-A5, REQ-7-A22, REQ-7-A23, REQ-6-A48, REQ-6-A34, REQ-6-A24, REQ-6-A9, REQ-6-7, REQ-4-A15, REQ-4-A17, REQ-2-6, REQ-4-A10, REQ-4-A8, REQ-3-A41, REQ-1-5, REQ-1-A28, REQ-2-2, REQ-2-3, REQ-2-4, REQ-2-A3, REQ-2-A19, REQ-2-A24, REQ-2-A25, REQ-2-A28, REQ-2-A35, REQ-3-2, REQ-3-3, REQ-3-4, REQ-2-A41, REQ-3-A1, REQ-3-A2, REQ-3-A3, REQ-3-A7, REQ-3-A14, REQ-3-A17, REQ-3-A18, REQ-3-A19, REQ-3-A20, REQ-3-A21, REQ-1-2, REQ-1-6, REQ-2-A42, REQ-2-A43, REQ-3-A13, REQ-3-A23, REQ-3-A27, REQ-3-A29, REQ-3-A30, REQ-3-A31

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RelayA` | `BaseA == (min(min(CapA, RiseA), RiseB) if Both and not PrioA and not PrioB else min(CapA, RiseA))` | 조건부 증명 |
| C2 | `RelayB` | `BaseB == (min(min(CapB, RiseB), RiseA) if Both and not PrioB and not PrioA else min(CapB, RiseB))` | 조건부 증명 |

### CHG-009 끊겨 있을 때 알려 주는 전류

**While** `Relay`가 거짓인 동안, 충전 제어기는 커넥터마다 `Offer`와 `Base`를 0으로, `HeatCap`을 320으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 전기가 끊긴 동안 차에 전류를 써도 된다고 알리지 않는다
- **검증:** 시험: relay_a가 0인 모든 호출에서 offer_a_da가 0이다
- **출처:** REQ-4-A10, REQ-1-3, REQ-1-4, REQ-1-A4, REQ-1-A24, REQ-2-5, REQ-2-A7, REQ-2-A14, REQ-3-2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not RelayA` | `OfferA == 0 and BaseA == 0 and HeatCapA == 320` | 조건부 증명 |
| C2 | `not RelayB` | `OfferB == 0 and BaseB == 0 and HeatCapB == 320` | 조건부 증명 |

### CHG-010 한 대일 때의 최소 전류

**While** `Relay`가 참이고 `Both`가 거짓인 동안, 충전 제어기는 커넥터마다 `Offer`를 60 dA(6A) 이상으로 해야 한다

- **분류:** 제약 · 필수 · EARS 상태
- **근거:** 차들이 6A 밑으로는 제대로 충전하지 못한다. 전류를 정하는 규칙이 나중에 바뀌어도 지켜야 하는 한계이다
- **검증:** 시험: relay_a가 1이고 relay_b가 0이며 lamp_b가 4가 아닌 모든 호출에서 offer_a_da가 60 이상이다
- **출처:** REQ-6-A1, REQ-6-6, REQ-1-6, REQ-2-4, REQ-2-A19, REQ-3-2, REQ-3-A1, REQ-3-A18, REQ-3-A27

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RelayA and not Both` | `OfferA >= 60` | 조건부 증명 |
| C2 | `RelayB and not Both` | `OfferB >= 60` | 조건부 증명 |

### CHG-032 집 전체 한도

**While** `RelayA`나 `RelayB`가 참인 동안, 충전 제어기는 두 커넥터의 `Offer`를 합친 값을 이번 주기의 `Room` 이하로 해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 두 차에 내준 전류와 집의 다른 전류를 합쳐 집 한도를 넘지 않게 한다. 전기가 끊긴 커넥터의 Offer는 0이다. 전류를 정하는 규칙이 나중에 바뀌어도 지켜야 하는 한계이다. 차가 실제로 쓰는 전류가 내준 전류보다 많은 것은 CHG-012가 다룬다. 온도 때문에 낮춘 전류는 이 한도를 더 여유 있게 지킬 뿐이다.
- **검증:** 시험: relay_a나 relay_b가 1인 모든 호출에서 offer_a_da + offer_b_da + home_load_da가 home_limit_da 이하이다(home_load_da가 이상하면 마지막 정상값으로, home_limit_da가 100보다 작으면 200으로 견준다)
- **출처:** REQ-2-2, REQ-2-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RelayA or RelayB` | `OfferA + OfferB <= Room` | 조건부 증명 |

### CHG-043 여유가 6A 이상이면 충전 중인 차를 세우지 않기

**While** 직전 주기의 `Relay`가 참이고 `Demand`이며 `RoomOk`이고 `Fault`가 `NoFault`이며 `SunOk`이고 `Yield`가 아닌 동안, 충전 제어기는 커넥터마다 다른 커넥터가 어떤 상태이든 `Relay`를 참으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 두 대가 6A씩 받을 수 없을 때도 둘 다 세우지 않고 반씩 나눠 계속 충전한다. 뒤에 온 차나 다시 요구하는 차 때문에 먼저 충전하던 차가 멈추지 않는다. 한 대가 넘겨 써서 끊겨도 다른 차는 멈추지 않고, CHG-008에 따라 전류도 낮아지지 않는다
- **검증:** 시험: A가 여유 100으로 충전 중일 때 B의 시작 버튼을 새로 누르면 relay_a가 계속 1이고 10번째 뒤 호출에서 relay_b도 1이 된다. 그 뒤 car_b가 2, 1, 2로 바뀌어도 relay_a는 1이다
- **출처:** REQ-7-A45, REQ-7-A4, REQ-7-4, REQ-7-5, REQ-7-6, REQ-7-A22, REQ-6-6, REQ-6-2, REQ-4-A15, REQ-4-A16, REQ-4-A17, REQ-3-A41, REQ-3-A42, REQ-3-A1, REQ-3-A2, REQ-3-A14, REQ-3-A20, REQ-3-A21, REQ-3-5, REQ-2-4, REQ-3-A6, REQ-3-A23

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(RelayA) and DemandA and RoomOk and FaultA == 'NoFault' and SunOkA and not YieldA` | `RelayA` | 조건부 증명 |
| C2 | `pre(RelayB) and DemandB and RoomOk and FaultB == 'NoFault' and SunOkB and not YieldB` | `RelayB` | 조건부 증명 |

### CHG-039 전기를 늦춰 붙일 차례

충전 제어기는 두 커넥터의 `Can`이 모두 참일 때 직전 주기에 전기가 통하지 않은 커넥터의 `JoinLeft`를, (가) 직전 주기에 다른 커넥터에 전기가 통했고 자기 직전 `JoinLeft`가 0이면 `RefillLeft`와 10 가운데 큰 값, (나) 직전 주기에 다른 커넥터에 전기가 통했고 자기 직전 `JoinLeft`가 0보다 크면 거기서 1을 뺀 값, (다) 직전 주기에 두 커넥터 모두 전기가 통하지 않았고 자기 `RefillLeft`가 0보다 크면 그 값과 10 가운데 큰 값, (라) 직전 주기에 두 커넥터 모두 전기가 통하지 않았고 자기 `RefillLeft`가 0이면 커넥터 A는 0, 커넥터 B는 커넥터 A의 `RefillLeft`가 0보다 크면 0, 아니면서 두 커넥터가 모두 `StartPress`이고 직전 주기의 `Resting`이 모두 거짓이면 300, 아니면서 `Room`이 120 dA(12A) 이상이면 100, 둘 다 아니면 0으로 하고, 나머지 모든 경우에는 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 다 찼던 차가 충전 중인 차 옆에서 다시 시작하면 10분 뒤에 붙인다(CHG-053). 그 밖에 이미 충전 중인 차 옆에서 새로 붙일 때는 충전 중인 차에 내주는 전류를 먼저 낮추고 1초 뒤에 붙인다. 그 차가 실제로 줄였는지는 보지 않는다. 두 커넥터를 같은 순간에 붙일 수 있게 되면 A는 바로 붙인다. B는 두 시작 버튼이 같은 순간에 눌렸으면 30초 뒤, 집의 여유가 12A 이상으로 돌아와 함께 이어 가면 10초 뒤에 붙인다. 여유가 6A 이상 12A 미만으로 돌아와 함께 이어 갈 때는 한쪽도 세우지 않고 둘을 바로 함께 붙여 반씩 준다. JoinLeft가 10 이하가 되면 Both가 되어 CHG-008에 따라 충전 중인 쪽의 전류가 낮아진다
- **검증:** 시험: 케이블 160과 160, 여유 200. A가 160으로 충전 중 B의 시작 버튼을 새로 누른 호출에서 offer_a_da가 100, relay_b가 0, lamp_b가 4이고, 9번째 뒤 호출까지 그대로이며 10번째 뒤(1.0초) 호출에서 relay_b가 1, offer_b_da가 100이다. meas_a_da가 160에 머물러도 같다. 두 시작 버튼을 같은 호출에서 새로 누르면 그 호출에서 relay_a가 1, offer_a_da가 160, relay_b가 0, lamp_b가 4이고, 290번째 뒤 호출에서 offer_a_da가 100, 300번째 뒤(30.0초) 호출에서 relay_b가 1, offer_b_da가 100이다. 두 커넥터가 함께 쉬다가 여유 200이 이어진 100번째 호출에서 relay_a가 1, offer_a_da가 160, relay_b가 0, lamp_b가 4이고, 거기서 90번째 뒤 호출에서 offer_a_da가 100, 100번째 뒤(10.0초) 호출에서 relay_b가 1이다. 함께 쉬다가 여유 120이 이어지면 이와 같고, 여유 119가 이어지면 100번째 호출에서 relay_a와 relay_b가 모두 1이고 offer_a_da와 offer_b_da가 모두 59이다. B가 기다리는 중 카드 1을 대어 A의 충전을 끝내면 그 호출에서 relay_b가 1이다. 다 찼던 차의 10분은 CHG-053의 시험으로 확인한다
- **출처:** REQ-8-A58, REQ-4-A10, REQ-4-A8, REQ-3-A42, REQ-3-A3, REQ-3-A13, REQ-3-A17, REQ-3-A19, REQ-3-A4, REQ-3-A18, REQ-3-A22, REQ-3-A23, REQ-3-A26, REQ-3-A27, REQ-3-A29, REQ-3-A31

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `JoinLeftA == (0 if not (CanA and CanB) or pre(RelayA) else ((max(RefillLeftA, 10) if RefillLeftA > 0 else 0) if not pre(RelayB) else pre(JoinLeftA) - 1 if pre(JoinLeftA) > 0 else max(RefillLeftA, 10)))` | 조건부 증명 |
| C2 | 항상 | `JoinLeftB == (0 if not (CanA and CanB) or pre(RelayB) else ((max(RefillLeftB, 10) if RefillLeftB > 0 else (0 if RefillLeftA > 0 else (300 if StartPressA and StartPressB and not pre(RestingA) and not pre(RestingB) else (100 if Room >= 120 else 0)))) if not pre(RelayA) else (pre(JoinLeftB) - 1 if pre(JoinLeftB) > 0 else max(RefillLeftB, 10))))` | 조건부 증명 |

### CHG-044 한쪽만 세워 두지 않기

**While** `Relay`가 참이고 다른 커넥터가 `Demand`이고 다른 커넥터의 `Fault`가 `NoFault`이고 다른 커넥터가 `SunOk`이며 `Yield`가 아니고, 다른 커넥터의 직전 주기 `Resting`이 거짓이거나 다른 커넥터가 `RestDone`인 동안, 충전 제어기는 커넥터마다 다른 커넥터의 `Relay`나 `Queued`를 참으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 한쪽에 전기가 통할 만큼 여유가 있으면 다른 쪽도 바로 통하거나 1초(둘이 같은 순간에 붙을 수 있게 되었으면 10초나 30초, 다 찼던 차가 다시 시작한 것이면 10분) 안에 붙을 차례가 된다. 한쪽만 서 있는 때는 그 커넥터가 쉰 뒤의 10초나 5분을 채우는 동안뿐이다
- **검증:** 시험: CHG-007과 CHG-039의 시험으로 확인한다
- **출처:** REQ-7-4, REQ-7-A22, REQ-6-2, REQ-3-A42, REQ-3-5, REQ-3-A4, REQ-3-A11, REQ-3-A2, REQ-3-A27, REQ-3-A31

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RelayA and DemandB and FaultB == 'NoFault' and SunOkB and not YieldB and (not pre(RestingB) or RestDoneB)` | `RelayB or QueuedB` | 조건부 증명 |
| C2 | `RelayB and DemandA and FaultA == 'NoFault' and SunOkA and not YieldA and (not pre(RestingA) or RestDoneA)` | `RelayA or QueuedA` | 조건부 증명 |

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

**While** `Window`가 참이고 `Skip`이 거짓이고 `User`가 0이 아니면서 다른 커넥터의 `User`와 다르고 `Car`가 `Wants`이며 `RoomOk`이고 `Fault`가 `NoFault`이고, `Yield`가 아니며, 직전 주기의 `Resting`이 거짓이거나 `RestDone`인 동안, 충전 제어기는 커넥터마다 `Relay`나 `Queued`를 참으로 해야 한다

- **분류:** 성능 · 필수 · EARS 상태
- **근거:** 옆 차 때문에 차례를 기다리는 것(Queued)이 아니면 시작 시각에서 10분 안에 충전하고 있어야 한다. 이 요구사항은 그보다 엄격해서, 집의 여유가 있으면 바로 충전한다. 쉰 뒤에 기다리는 시간은 10초이고, 1시간 안의 세 번째 쉼이어도 쉬기 시작한 때부터 5분이라 10분보다 짧다
- **검증:** 시험: 예약 23:00~07:00, 20:00에 car_a 2로 꽂고 카드를 대고 시작 버튼을 눌러 걸어 두었을 때: 23:00에 여유 200이면 첫 호출에서 relay_a가 1이다. 여유 59이면 relay_a가 0, lamp_a가 4이고, 여유가 60 이상으로 이어진 100번째 호출에서 relay_a가 1이다. B가 이미 충전 중이면 23:00의 첫 호출에서 10번째 뒤 호출에 relay_a가 1이다. 두 커넥터의 예약 시작이 모두 23:00이면 여유 200일 때 relay_a는 첫 호출, relay_b는 100번째 뒤 호출에서 1이고, 여유 119일 때는 둘 다 첫 호출에서 1이다
- **출처:** REQ-7-A42, REQ-7-A18, REQ-7-7, REQ-6-2, REQ-5-A2, REQ-5-A3, REQ-5-2, REQ-4-A1, REQ-4-4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `WindowA and not SkipA and UserA != 0 and UserA != UserB and CarA == 'Wants' and RoomOk and FaultA == 'NoFault' and not YieldA and (not pre(RestingA) or RestDoneA)` | `RelayA or QueuedA` | 조건부 증명 |
| C2 | `WindowB and not SkipB and UserB != 0 and UserB != UserA and CarB == 'Wants' and RoomOk and FaultB == 'NoFault' and not YieldB and (not pre(RestingB) or RestDoneB)` | `RelayB or QueuedB` | 조건부 증명 |

### CHG-068 고장 표시

충전 제어기는 커넥터마다 `Fault`를, `Leak`이 참이면 `Leaking`으로, 그렇지 않고 `Temp`가 900 dC(90.0도)를 넘으면 `Overheated`로, 둘 다 아니고 `NeedReset`이 참이거나 `FaultLeft`가 0보다 크면 직전 주기의 `Fault` 그대로, 나머지 모든 경우에는 `NoFault`로 해야 한다

- **분류:** 안전 · 필수 · EARS 상시
- **근거:** 누설은 감전, 과열은 화재로 이어지므로 원인이 보인 바로 그 주기에 고장을 알린다. 고장 상태(NoFault가 아님)이면 같은 주기에 CHG-007에 따라 전기가 끊기고 CHG-062에 따라 잠금이 풀린다. 고장 난 커넥터만 멈추고 다른 커넥터는 그대로 충전한다
- **검증:** 시험: 케이블 160, 여유 200으로 충전 중 leak_a가 1이 된 그 호출에서 fault_a가 1, relay_a와 offer_a_da와 lock_a가 0, lamp_a가 4, user_a가 1이고 relay_b는 바뀌지 않는다. temp_a_dc가 900이면 충전을 계속하고 901이 된 그 호출에서 fault_a가 2, relay_a와 lock_a가 0이다. leak_a가 1이고 temp_a_dc가 901이면 fault_a가 1이다. leak_a가 1이다가 0이 된 호출에서 599번째 뒤 호출까지 fault_a가 1, relay_a가 0이고, 600번째 뒤(1분) 호출에서 버튼도 카드도 없이 fault_a가 0, relay_a와 lock_a가 1, offer_a_da가 160이다. 옆 커넥터가 충전 중이면 그 호출에서 lamp_a가 4이고 10번째 뒤 호출에서 relay_a가 1이다. 고장인 동안 car_a가 0이 되어도 fault_a는 같은 규칙대로 남는다. 고장인 동안 차를 뺐다 다시 꽂으면 카드를 다시 대기 전에는 충전하지 않는다
- **출처:** REQ-6-A48, REQ-6-A5, REQ-6-A9, REQ-6-A12, REQ-6-A13, REQ-6-A24, REQ-6-2, REQ-6-4, REQ-6-5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `FaultA == ('Leaking' if LeakA else ('Overheated' if TempA > 900 else (pre(FaultA) if NeedResetA or FaultLeftA > 0 else 'NoFault')))` | 조건부 증명 |
| C2 | 항상 | `FaultB == ('Leaking' if LeakB else ('Overheated' if TempB > 900 else (pre(FaultB) if NeedResetB or FaultLeftB > 0 else 'NoFault')))` | 조건부 증명 |

### CHG-069 고장 원인이 없어진 뒤의 1분

충전 제어기는 커넥터마다 `FaultLeft`를, `Hazard`이면 601로, 그렇지 않고 `ResetOk`이면 0으로, 둘 다 아니면 직전 주기의 값에서 1을 뺀 값과 0 가운데 큰 값으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상시
- **근거:** 원인이 잠깐 없어졌다고 바로 다시 전기를 넣지 않게 한다. 1분은 원인이 없는 채로 이어져야 한다
- **검증:** 시험: CHG-068과 CHG-071의 시험으로 확인한다. leak_a가 0이 된 뒤 30초에 한 번 1이 되었다가 0이 되면, 두 번째로 0이 된 호출에서 600번째 뒤 호출에 fault_a가 0이 된다
- **출처:** REQ-6-A5, REQ-6-A6, REQ-6-A24, REQ-6-4, REQ-6-5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `FaultLeftA == (601 if HazardA else (0 if ResetOkA else max(pre(FaultLeftA) - 1, 0)))` | 조건부 증명 |
| C2 | 항상 | `FaultLeftB == (601 if HazardB else (0 if ResetOkB else max(pre(FaultLeftB) - 1, 0)))` | 조건부 증명 |

### CHG-070 고장 횟수 세기

충전 제어기는 커넥터마다 `FaultCount`를, `ResetOk`이거나 `Car`가 `NoCar`이면서 직전 주기의 `NeedReset`이 거짓이면 0으로, 그렇지 않고 `FaultStart`이며 직전 주기의 `Relay`가 참이면 직전 주기의 값에 1을 더한 값과 3 가운데 작은 값으로, 둘 다 아니면 직전 주기의 값 그대로 두어야 한다

- **분류:** 안전 · 필수 · EARS 상시
- **근거:** 같은 차를 충전하는 중에 고장이 되풀이되면 저절로 나을 고장이 아니므로 사람이 보아야 한다. 차를 꽂은 때부터 뽑을 때까지 세고, 뽑으면 0부터 다시 센다. 이미 리셋을 기다리고 있으면 뽑아도 풀리지 않는다. 누설과 과열을 합쳐 세고 두 커넥터는 따로 센다. 얼마 만에 다시 꽂든 뽑은 것으로 본다.
- **검증:** 시험: CHG-071의 시험으로 확인한다. 충전 중 고장이 두 번 난 뒤 car_a가 0이 되었다가 새 차를 충전하던 중 다시 고장 나면 need_reset_a가 0이고 1분 뒤 저절로 이어진다. 차가 없거나 여유가 모자라 쉬는 동안 leak_a가 1이 되었다 0이 되는 일을 세 번 되풀이해도 need_reset_a가 0이다. 고장 표시가 켜진 1분 안에 leak_a가 여러 번 0과 1을 오가도 한 번으로 센다
- **출처:** REQ-6-A43, REQ-6-A46, REQ-6-A48, REQ-6-5, REQ-6-A2, REQ-6-A6, REQ-6-A12, REQ-6-A24

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `FaultCountA == (0 if ResetOkA or (CarA == 'NoCar' and not pre(NeedResetA)) else (min(pre(FaultCountA) + 1, 3) if FaultStartA and pre(RelayA) else pre(FaultCountA)))` | 조건부 증명 |
| C2 | 항상 | `FaultCountB == (0 if ResetOkB or (CarB == 'NoCar' and not pre(NeedResetB)) else (min(pre(FaultCountB) + 1, 3) if FaultStartB and pre(RelayB) else pre(FaultCountB)))` | 조건부 증명 |

### CHG-071 사람의 리셋 기다림

충전 제어기는 커넥터마다 `ResetOk`가 아니면서 직전 주기의 `NeedReset`이 참이거나 `FaultCount`가 3이면 `NeedReset`을 참으로, 아니면 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상시
- **근거:** 세 번째 고장부터는 원인이 없어지고 1분이 지나도 고장 표시를 끄지 않고 사람이 리셋 버튼을 누를 때까지 멈춰 있다. 그동안 차를 뽑아도 풀리지 않는다(REQ-6-A2)
- **검증:** 시험: 충전 중 leak_a를 1로 했다가 0으로 하고 1분을 기다리는 일을 되풀이하면, 첫 번째와 두 번째는 저절로 다시 충전하고 need_reset_a가 0이다. 세 번째로 leak_a가 1이 된 그 호출에서 fault_a와 need_reset_a가 1이고, leak_a가 0이 되어 1시간이 지나도 fault_a와 need_reset_a가 1, relay_a와 lock_a가 0이다. leak_a가 1일 때 reset_btn을 눌렀다 떼면 그대로이고, leak_a가 0일 때 reset_btn이 0에서 1이 된 그 호출에서 fault_a와 need_reset_a가 0, relay_a와 lock_a가 1이다. 그 뒤의 고장은 다시 첫 번째로 센다. A의 고장은 need_reset_b를 바꾸지 않는다. need_reset_a가 1인 동안 car_a가 0이 되었다가 2가 되어도 1로 남는다
- **출처:** REQ-8-A55, REQ-8-A54, REQ-8-A15, REQ-6-A48, REQ-6-A2, REQ-6-A6, REQ-6-A24, REQ-6-A3, REQ-6-5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `NeedResetA == (not ResetOkA and (pre(NeedResetA) or FaultCountA == 3))` | 조건부 증명 |
| C2 | 항상 | `NeedResetB == (not ResetOkB and (pre(NeedResetB) or FaultCountB == 3))` | 조건부 증명 |

### CHG-072 리셋 버튼 기억

충전 제어기는 `ResetSeen`을 이번 주기의 `ResetBtn`과 같게 해야 한다

- **분류:** 안전 · 필수 · EARS 상시
- **근거:** 다음 주기에 리셋 버튼이 새로 눌렸는지 가려낸다. 끼이거나 테이프로 눌러 둔 버튼이 사람의 확인을 대신하지 못하게 한다
- **검증:** 시험: 세 번째 고장이 나기 전부터 reset_btn이 계속 1이면 원인이 없어져도 need_reset_a가 1로 남고, 0이 되었다가 1이 된 호출에서 0이 된다
- **출처:** REQ-6-A6, REQ-6-5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `ResetSeen == ResetBtn` | 증명됨 |

### CHG-073 뜨거움

충전 제어기는 커넥터마다 `Temp`가 800 dC(80.0도)를 넘으면 `Hot`을 참으로, `Temp`가 750 dC(75.0도)보다 낮으면 거짓으로, 둘 다 아니면 직전 주기의 `Hot` 그대로 두어야 한다

- **분류:** 안전 · 필수 · EARS 상시
- **근거:** 80도 언저리에서 온도가 오르내릴 때 전류가 자꾸 바뀌지 않게, 낮추는 온도와 되돌리는 온도를 따로 둔다
- **검증:** 시험: CHG-074와 CHG-075의 시험으로 확인한다
- **출처:** REQ-6-6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `HotA == (True if TempA > 800 else (False if TempA < 750 else pre(HotA)))` | 조건부 증명 |
| C2 | 항상 | `HotB == (True if TempB > 800 else (False if TempB < 750 else pre(HotB)))` | 조건부 증명 |

### CHG-075 온도 때문에 정한 전류의 한계

**While** `Relay`가 참인 동안, 충전 제어기는 커넥터마다 `HeatCap`을, (가) `Hot`이며 직전 주기의 `Relay`가 거짓이면 `HalfNow`로, (나) 그렇지 않고 `Hot`이며 직전 주기의 `Hot`이 거짓이면 `HalfPrev`로, (다) 그렇지 않고 `Hot`이면 직전 주기의 `HeatCap` 그대로, (라) 그렇지 않고 직전 주기의 `Relay`가 참이면 직전 주기의 `HeatCap`에 1 dA(0.1A)를 더한 값과 320 가운데 작은 값으로, (마) 나머지 모든 경우에는 320으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 뜨거워진 바로 그 주기에 그때 주던 전류의 절반으로 한계를 정하고, 식을 때까지 그대로 둔다. 식으면 1초에 1.0A씩(1주기에 0.1A씩) 되돌린다
- **검증:** 시험: 케이블 160, 여유 200으로 충전 중(offer_a_da 160) temp_a_dc가 800이면 160 그대로이고 801이 된 그 호출에서 relay_a가 1, offer_a_da가 80이다. 그 뒤 850이나 750이어도 80이고, 749가 된 그 호출에서 81, 80번째 호출에서 160이다. offer_a_da 100으로 충전 중 801이 되면 60이고, 161로 충전 중이면 80이다. 두 대가 50씩 나눠 쓰는 중 temp_a_dc가 801이 되면 둘 다 50 그대로이고 끊기지 않는다. temp_a_dc가 780으로 내려온 채(그 전에 801) 시작 버튼을 눌러 충전을 시작하면 첫 호출의 offer_a_da가 80이다
- **출처:** REQ-6-A1, REQ-6-A5, REQ-6-A9, REQ-6-A24, REQ-6-6, REQ-6-7, REQ-1-6, REQ-2-A41

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RelayA and HotA and not pre(RelayA)` | `HeatCapA == HalfNowA` | 조건부 증명 |
| C2 | `RelayA and pre(RelayA) and HotA and not pre(HotA)` | `HeatCapA == HalfPrevA` | 조건부 증명 |
| C3 | `RelayA and pre(RelayA) and HotA and pre(HotA)` | `HeatCapA == pre(HeatCapA)` | 조건부 증명 |
| C4 | `RelayA and pre(RelayA) and not HotA` | `HeatCapA == min(pre(HeatCapA) + 1, 320)` | 조건부 증명 |
| C5 | `RelayA and not pre(RelayA) and not HotA` | `HeatCapA == 320` | 조건부 증명 |
| C6 | `RelayB and HotB and not pre(RelayB)` | `HeatCapB == HalfNowB` | 조건부 증명 |
| C7 | `RelayB and pre(RelayB) and HotB and not pre(HotB)` | `HeatCapB == HalfPrevB` | 조건부 증명 |
| C8 | `RelayB and pre(RelayB) and HotB and pre(HotB)` | `HeatCapB == pre(HeatCapB)` | 조건부 증명 |
| C9 | `RelayB and pre(RelayB) and not HotB` | `HeatCapB == min(pre(HeatCapB) + 1, 320)` | 조건부 증명 |
| C10 | `RelayB and not pre(RelayB) and not HotB` | `HeatCapB == 320` | 조건부 증명 |

### CHG-074 충전 중 알려 주는 전류

**While** `Relay`가 참인 동안, 충전 제어기는 커넥터마다 `Offer`를 `Base`와 `HeatCap` 가운데 작은 값과 같게 해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 뜨거운 커넥터의 전류만 낮추고 끊지는 않는다. 한쪽에만 우선이 걸린 때가 아니면 다른 커넥터의 전류는 자기 Base와 자기 온도로만 정하므로 바뀌지 않는다. 우선 쪽이 뜨거우면 낮춰서 남는 전류를 다른 쪽에 준다(CHG-008). 낮춘 동안 집의 여유가 줄면 그만큼 더 낮아지고, 여유가 돌아오면 HeatCap까지만 오른다
- **검증:** 시험: 케이블 320과 320, 여유 300으로 둘 다 150일 때 temp_a_dc가 801이 된 그 호출에서 offer_a_da가 75, offer_b_da가 150이고 relay_a와 relay_b가 모두 1이다. 뜨거운 동안 offer_b_da는 150에 머문다. temp_a_dc가 749가 된 호출에서 offer_a_da가 76이고 75번째 호출에서 150이 되며, 그동안 offer_b_da는 150이다. 이때 여유가 100이 되면 그 호출에서 둘 다 50이다
- **출처:** REQ-8-A9, REQ-8-A25, REQ-8-4, REQ-4-A16, REQ-7-3, REQ-6-A48, REQ-6-A1, REQ-6-A9, REQ-6-A24, REQ-6-6, REQ-6-7, REQ-1-6, REQ-4-A15, REQ-4-A17, REQ-2-6, REQ-4-A10, REQ-4-A8, REQ-3-A41, REQ-1-5, REQ-1-A28, REQ-2-2, REQ-2-3, REQ-2-4, REQ-2-A3, REQ-2-A19, REQ-2-A24, REQ-2-A25, REQ-2-A28, REQ-2-A35, REQ-3-2, REQ-3-3, REQ-3-4, REQ-2-A41, REQ-3-A1, REQ-3-A2, REQ-3-A3, REQ-3-A7, REQ-3-A14, REQ-3-A17, REQ-3-A18, REQ-3-A19, REQ-3-A20, REQ-3-A21, REQ-1-2, REQ-2-A42, REQ-2-A43, REQ-3-A13, REQ-3-A23, REQ-3-A27, REQ-3-A29, REQ-3-A30, REQ-3-A31

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RelayA` | `OfferA == min(BaseA, HeatCapA)` | 조건부 증명 |
| C2 | `RelayB` | `OfferB == min(BaseB, HeatCapB)` | 조건부 증명 |

### CHG-078 태양광에서 남는 전기와 집의 여유가 이어진 주기 세기

충전 제어기는 두 커넥터가 함께 쓰는 `SunCount`를 `SolarSpare`가 60 dA(6A) 이상이면 직전 주기의 값에 1을 더한 값과 600 가운데 작은 값으로, 아니면 0으로 하고, `PairCount`를 `RoomOk`이며 `SolarSpare`가 `PairNeed` 이상이면 직전 주기의 값에 1을 더한 값과 600 가운데 작은 값으로, 아니면 0으로 하고, `WideCount`를 `HomeOk`이며 `Room`이 120 dA(12A) 이상이면 직전 주기의 값에 1을 더한 값과 600 가운데 작은 값으로, 아니면 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 구름이나 집의 다른 제품 때문에 끊겼다 붙었다 하지 않게 한다. 태양광 모드인 차는 새로 시작하든 쉬었다 잇든 남는 전기가 6A 이상으로 60초 이어진 뒤에 다시 붙고(RestDone), 둘 다 태양광 모드라 쉰 차는 두 대에 충분한 것이 60초 이어진 뒤에(YieldSun), 태양광 모드인 옆 차에 비켜 준 보통 차는 집의 여유가 12A 이상으로 60초 이어진 뒤에(YieldMix) 다시 붙는다
- **검증:** 시험: 태양광 모드에서 남는 전기가 0이라 쉬는 중 남는 전기가 60으로 599번 이어지면 relay_a가 0이고 600번째(60.0초) 호출에서 1이다. 599번 이어지다 한 번 59가 되면 처음부터 다시 센다. PairCount와 WideCount는 CHG-083과 CHG-082의 시험으로 확인한다
- **출처:** REQ-7-A46, REQ-7-A43, REQ-7-A44, REQ-7-4, REQ-7-5, REQ-7-A7, REQ-7-A14, REQ-7-A3, REQ-7-A22

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `SunCount == (min(pre(SunCount) + 1, 600) if SolarSpare >= 60 else 0)` | 조건부 증명 |
| C2 | 항상 | `PairCount == (min(pre(PairCount) + 1, 600) if RoomOk and SolarSpare >= PairNeed else 0)` | 조건부 증명 |
| C3 | 항상 | `WideCount == (min(pre(WideCount) + 1, 600) if HomeOk and Room >= 120 else 0)` | 조건부 증명 |

### CHG-079 사 온 전기를 보탠 시간

충전 제어기는 커넥터마다 `Bridge`를, `Request`가 거짓이면 0으로, 그렇지 않고 `Buying`이면 직전 주기의 값에 1을 더한 값과 6001 가운데 작은 값으로, 둘 다 아니면 직전 주기의 값 그대로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 충전하다가 태양광이 모자라지면 6A로 이어 가되, 시작해서 끝낼 때까지 이어 간 시간을 모두 합쳐 10분까지만이다. 중간에 해가 돌아와도 새로 세지 않는다. 6000주기가 10분이고, 6001이 되면 SunOk나 Yield에 따라 끊긴다. 집의 여유가 12A보다 적어 옆 차와 나눠야 하는 때(Tight)에는 사 온 전기로 이어 가지 않고 바로 쉰다
- **검증:** 시험: 집의 여유 400, 케이블 160, solar_on_a 1, solar_spare_da 100으로 충전 중(offer_a_da 100) solar_spare_da가 59나 0이 되면 그 호출부터 6000번째 호출까지 relay_a가 1, offer_a_da가 60, lamp_a가 2이고, 6001번째 호출에서 relay_a와 offer_a_da가 0, lamp_a가 4, lock_a가 1이다. 5000번 모자라다가 60 이상이 1시간 이어져도 다시 모자라면 1000번째 호출까지 relay_a가 1이고 1001번째에 0이다. 10분을 다 쓰고 쉬었다가 다시 붙은 뒤에는 solar_spare_da가 59가 된 첫 호출에서 relay_a가 0이다. 카드 1로 끝내고 카드 1을 다시 대고 시작 버튼을 눌러 새로 시작하면 다시 6000번이다. solar_spare_da가 59일 때 시작 버튼을 누르면 relay_a가 0, lamp_a가 4이고, 60 이상으로 599번 이어진 호출에서 누르면 relay_a가 0, lamp_a가 4이다가 다음 호출에서 relay_a가 1이고, 600번 이어진 호출에서 누르면 그 호출에서 relay_a가 1이다. solar_on_a 0으로 160으로 충전 중 solar_spare_da 0에서 solar_on_a를 1로 바꾸면 그 호출에서 offer_a_da가 60이고 6001번째 호출에서 relay_a가 0이다
- **출처:** REQ-7-A45, REQ-7-A46, REQ-7-A24, REQ-7-4, REQ-7-5, REQ-7-6, REQ-7-A6, REQ-7-A10, REQ-7-A13, REQ-7-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `BridgeA == (0 if not RequestA else (min(pre(BridgeA) + 1, 6001) if BuyingA else pre(BridgeA)))` | 조건부 증명 |
| C2 | 항상 | `BridgeB == (0 if not RequestB else (min(pre(BridgeB) + 1, 6001) if BuyingB else pre(BridgeB)))` | 조건부 증명 |

### CHG-080 태양광에서 남는 전기까지만 주기

**While** `SunOn`이고 `Relay`가 참인 동안, 충전 제어기는 커넥터마다 자기 `Offer`(다른 커넥터도 `SunOn`이면 두 커넥터의 `Offer`를 합친 값)가 `SolarSpare`보다 많으면 `Buying`이고 `Bridge`가 6000 이하여야 하며, 자기 `Offer`는 `SolarSpare`와 60 dA(6A) 가운데 큰 값 이하로 해야 한다

- **분류:** 제약 · 필수 · EARS 상태
- **근거:** 태양광 모드인 차에는 집 한도에 여유가 있어도 태양광에서 남는 전기보다 많이 주지 않는다. 충전하다가 모자라져 10분까지 6A로 이어 가는 것만 예외이다. 전류를 정하는 규칙(CHG-008의 Cap)이 나중에 바뀌어도 지켜야 하는 한계이다. 예약 시간 안에는 SunOn이 아니므로 태양광으로 제한하지 않는다
- **검증:** 시험: 집의 여유 400, 케이블 160, solar_on_a 1로 시작할 때 solar_spare_da가 100이면 첫 호출의 offer_a_da가 100, 60이면 60, 300이면 160이다(모두 60초 이어진 뒤). 100으로 충전 중 solar_spare_da가 150이 되면 그 호출에서 101, 50번째 호출에서 150이고, 80이 되면 그 호출에서 80이다. 집의 여유가 80이고 solar_spare_da가 100이면 80이다. 100으로 충전 중 solar_on_a를 0으로 바꾸면 그 호출에서 101이고 60번째 호출에서 160이다. 예약 시간 안에는 solar_on_a가 1이고 solar_spare_da가 0이어도 첫 호출의 offer_a_da가 160이며 예약 시간이 끝날 때까지 relay_a가 1이다. 예약을 켜 둔 채 예약 시간 밖이면 solar_spare_da가 300이어도 relay_a가 0이다. solar_spare_da 160, temp_a_dc 780(그 전에 801)으로 시작하면 첫 호출의 offer_a_da가 80이다
- **출처:** REQ-8-A29, REQ-8-5, REQ-7-A10, REQ-7-2, REQ-7-3, REQ-7-6, REQ-7-7, REQ-7-A4, REQ-7-A11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SunOnA and RelayA` | `OfferA <= max(SolarSpare, 60) and implies(OfferA + (OfferB if SunOnB else 0) > SolarSpare, BuyingA and BridgeA <= 6000)` | 조건부 증명 |
| C2 | `SunOnB and RelayB` | `OfferB <= max(SolarSpare, 60) and implies(OfferB + (OfferA if SunOnA else 0) > SolarSpare, BuyingB and BridgeB <= 6000)` | 조건부 증명 |

### CHG-082 태양광 모드인 차와 보통 차가 함께 있을 때

**While** 한 커넥터만 `SunOn`이고 다른 커넥터의 `Prio`가 거짓이며 `SunOn`인 커넥터의 `Relay`가 참이며 `RefillLeft`가 0인 동안, 충전 제어기는 `Room`이 120 dA(12A)보다 적으면 다른 커넥터의 `Relay`를 거짓으로 하고, 12A 이상이며 다른 커넥터의 `Relay`가 참이면 두 커넥터의 `Base`를 같게 하되 60 dA(6A)와 `SolarSpare` 가운데 큰 값 이하로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 태양광 모드인 차가 반 몫보다 적게 받으면 옆의 보통 차도 같은 전류로 낮추고, 집의 여유가 두 대에 6A씩 줄 만큼 안 되면 태양광 모드인 차가 먼저 받고 보통 차는 쉰다. 태양광 모드인 차가 기다리거나 끝나면 보통 차는 혼자일 때처럼 충전한다
- **검증:** 시험: 케이블 160과 160, solar_on_a만 1, solar_spare_da 100, 집의 여유 400으로 함께 충전하면 둘 다 100이다. 집의 여유 200, solar_spare_da 60이면 둘 다 60이다. 집의 여유 400이고 B가 160으로 충전 중 A가 시작 버튼을 누르면 그 호출에서 offer_b_da가 100, relay_a가 0이고 10번째 뒤 호출에서 relay_a가 1이다. A가 태양광이 모자라 끊긴 그 호출에서 offer_b_da가 61이고 100번째 호출에서 160이다. 집의 여유 100, solar_spare_da 80으로 B가 100으로 충전 중 A가 시작 버튼을 누르면 그 호출에서 relay_a가 1, offer_a_da가 80, relay_b가 0, lamp_b가 4이다. 이때 집의 여유가 120 이상이 되어 600번 이어진 호출에서 B가 차례를 기다리기 시작해 10번째 뒤 호출에서 relay_b가 1이고, 카드 1로 A를 끝내면 그 호출에서 relay_b가 1이다. 집의 여유 100에서 A가 충전하고 B가 쉬는 중 solar_spare_da가 59가 되면 그 호출에서 relay_a가 0, lamp_a가 4, relay_b가 1, offer_b_da가 100이고, solar_spare_da가 60 이상으로 600번 이어지면 그 호출에서 다시 relay_a가 1, relay_b가 0이다. 집의 여유 100에서 B에 차가 없으면 59가 되어도 A는 60으로 이어 간다. 함께 60씩 충전 중 집의 여유가 119가 되면 그 호출에서 relay_b가 0, relay_a가 1이다 케이블 160과 160, 집의 여유 200, solar_on_a만 1, solar_spare_da 100으로 100씩 충전 중 B의 우선 버튼을 누르면 끝에 offer_a_da가 66, offer_b_da가 134이다. solar_on_a만 1, solar_spare_da 80, 집의 여유 100으로 A가 80을 받고 B가 쉬는 중 B의 우선 버튼을 누르면 그 호출에서 relay_b가 1, offer_b_da가 100이고 relay_a가 0, lamp_a가 4이다
- **출처:** REQ-8-A12, REQ-8-5, REQ-7-A61, REQ-7-A67, REQ-7-A44, REQ-7-A45, REQ-7-A42, REQ-7-A53, REQ-7-A2, REQ-7-A5, REQ-7-A22, REQ-7-A29, REQ-7-A30

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SunOnA and not SunOnB and not PrioB and RelayA and RefillLeftA == 0` | `(not RelayB) if Room < 120 else (not RelayB or (BaseA == BaseB and BaseB <= max(SolarSpare, 60)))` | 조건부 증명 |
| C2 | `SunOnB and not SunOnA and not PrioA and RelayB and RefillLeftB == 0` | `(not RelayA) if Room < 120 else (not RelayA or (BaseA == BaseB and BaseA <= max(SolarSpare, 60)))` | 조건부 증명 |

### CHG-083 태양광 모드인 두 대에 남는 전기가 모자랄 때

**If** 두 커넥터가 모두 `SunOn`이고 `Ready`이며 `SolarSpare`가 `PairNeed`보다 적고, 두 커넥터가 모두 `SunOwn`은 아니면, 충전 제어기는 `YieldA`이면 커넥터 B만, 아니면 커넥터 A만 `Relay`를 참으로 하고 다른 쪽의 `Relay`를 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 집의 여유가 충분할 때 충전 중에 6A 밑으로 내리지 않으려면(REQ-7-A3) 남는 전기 12A가 있어야 두 대가 함께 충전할 수 있다. 모자라면 두 대가 저마다 남은 10분 동안 6A씩 이어 가고, 10분을 다 쓴 쪽부터 쉬어 한 대가 남는 전기를 모두 쓴다
- **검증:** 시험: 케이블 160과 160, 집의 여유 400, 둘 다 태양광 모드이다. solar_spare_da 200으로 함께 충전하면 둘 다 100이고, 119가 되면 그 호출에서 둘 다 60이고 6000번째 호출까지 그대로이며 6001번째 호출에서 relay_a가 1, relay_b가 0, lamp_b가 4이고 offer_a_da는 61에서 1씩 올라 119가 된다. 그 뒤 solar_spare_da가 120 이상으로 600번 이어진 호출에서 offer_a_da가 절반(60)이 되고 10번째 뒤 호출에서 relay_b가 1이다. 카드 1로 A를 끝내면 그 호출에서 relay_b가 1이다. 함께 충전 중 0이 되어도 둘 다 60이고 6001번째 호출에서 둘 다 끊긴다. solar_spare_da 100으로 A가 충전 중 B의 시작 버튼을 누르면 relay_b가 0, lamp_b가 4이고 offer_a_da는 100 그대로이다. 집의 여유 100, solar_spare_da 100이면 둘 다 50으로 충전하고, solar_spare_da가 99가 되면 그 호출에서 relay_a가 1, relay_b가 0이다. 둘 다 50일 때 바로 59가 되면 그 호출에서 둘 다 0이다
- **출처:** REQ-7-A41, REQ-7-A45, REQ-7-A53, REQ-7-A3, REQ-7-A4, REQ-7-A27, REQ-7-6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SunOnA and SunOnB and ReadyA and ReadyB and SolarSpare < PairNeed and not (SunOwnA and SunOwnB)` | `(RelayB and not RelayA) if YieldA else (RelayA and not RelayB)` | 조건부 증명 |

### CHG-084 24시간 동안 기다리기만 한 차

**If** `DayOver`이면, 충전 제어기는 커넥터마다 `User`를 0으로, `Request`를 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 태양광 모드로 한 번도 충전하지 못하고 기다리기만 한 차는 카드를 댄 때부터 24시간이 지나면 인증과 충전 요청을 지운다. 표시는 꽂힘이 된다(CHG-022)
- **검증:** 시험: 카드 1을 대고 시작 버튼을 눌렀고 solar_on_a 1, solar_spare_da 0이면, 카드를 12:00에 댔을 때 clock_min이 다음 날 11:59인 마지막 호출까지 lamp_a가 4, user_a가 1이고 12:00이 된 첫 호출에서 user_a가 0, lamp_a가 1이다. clock_min이 내내 바뀌지 않으면 카드를 댄 호출의 864000번째 뒤 호출까지 user_a가 1이고 864001번째 뒤 호출에서 0이다. 그 뒤 solar_spare_da가 300이어도 relay_a가 0이다. 24시간 안에 한 번이라도 relay_a가 1이었으면 며칠이 지나도 lamp_a가 4, user_a가 1이다. solar_on_a가 0이고 집의 여유가 59라 기다리면 24시간이 지나도 lamp_a가 4이다. solar_on_a가 1이어도 solar_spare_da가 100으로 이어지고 집의 여유가 59라 기다리면 24시간이 지나도 lamp_a가 4, user_a가 1이고, 그 뒤 solar_spare_da가 0이 된 호출에서 user_a가 0이다
- **출처:** REQ-8-A30, REQ-7-A71, REQ-7-A53, REQ-7-A47, REQ-7-A48, REQ-7-A8

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `DayOverA` | `UserA == 0 and not RequestA` | 조건부 증명 |
| C2 | `DayOverB` | `UserB == 0 and not RequestB` | 조건부 증명 |

### CHG-085 카드를 댄 뒤 지난 하루 재기

충전 제어기는 커넥터마다 `CardDay`를 `Grant`이거나, `TapCard`이면서 `OwnerHere`이면 0으로, 아니면 직전 주기의 값에 1을 더한 값과 864001 가운데 작은 값으로 하고, `Served`를 `User`가 0이 아니고 `Relay`나 직전 주기의 `Served`가 참이면 참으로, 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 시계가 멈췄을 때 쓸 카드를 댄 때부터의 24시간과, 그 카드로 충전한 적이 있는지를 안다(CHG-084)
- **검증:** 시험: CHG-084의 시험으로 확인한다
- **출처:** REQ-7-A8

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `CardDayA == (0 if GrantA or (TapCard and OwnerHereA) else min(pre(CardDayA) + 1, 864001))` | 조건부 증명 |
| C2 | 항상 | `CardDayB == (0 if GrantB or (TapCard and OwnerHereB) else min(pre(CardDayB) + 1, 864001))` | 조건부 증명 |
| C3 | 항상 | `ServedA == (UserA != 0 and (RelayA or pre(ServedA)))` | 조건부 증명 |
| C4 | 항상 | `ServedB == (UserB != 0 and (RelayB or pre(ServedB)))` | 조건부 증명 |

### CHG-076 주인이 멈춘 뒤 카드가 다시 필요함

충전 제어기는 커넥터마다 `User`가 0이 아니고 `Request`가 거짓이며, 직전 주기의 `NeedTap`이 참이거나 `OwnerStop`이거나 `Release`이면 `NeedTap`을 참으로, 아니면 거짓으로 해야 한다

- **분류:** 보안 · 필수 · EARS 상시
- **근거:** 주인이 멈춘 충전을 다른 사람이 시작 버튼만 눌러 다시 시작하지 못하게 한다(신고 5-1). 참인 동안에는 카드를 새로 대고 10분 안에 누른 시작 버튼만 StartPress가 된다. 멈출 때 댄 카드는 다시 댄 것으로 치지 않는다(CHG-058). 시작 버튼을 누른 채 정지했다가 정지 버튼만 뗀 때도 예외가 아니다(REQ-6-A47).
- **검증:** 시험: 카드 1로 충전 중 카드 1을 새로 대어 끝내고 떼면, 1초 뒤이든 1시간 뒤이든 시작 버튼을 새로 눌러도 relay_a가 0, lamp_a가 1이다. 카드 1을 다시 대고 시작 버튼을 새로 누르면 그 호출에서 relay_a가 1이다. 다시 댄 뒤 6001번째 뒤 호출에 처음 누르면 0이다. 카드 1을 댄 채 정지 버튼으로 멈추고 카드를 뗀 뒤에도, 충전 중 leak_a가 1이 되어 잠금이 풀린 동안 카드 1을 새로 대어 끝내고 뗀 뒤에도 같다. 과전류로 끊긴 뒤 잠겨 있을 때는 카드 없이 시작 버튼을 새로 누르면 relay_a가 1이다. 다 차서 끝난 뒤 카드 1로 잠금을 풀고 car_a가 2가 되었을 때, 카드를 댄 지 6000번째 뒤 호출까지는 시작 버튼을 새로 누르면 relay_a가 1이고 6001번째 뒤 호출부터는 0이다. 시작 버튼을 계속 누른 채 카드 1을 대고 정지 버튼을 눌렀다 떼도 relay_a가 0이다.
- **출처:** REQ-8-A15, REQ-6-A47, REQ-6-A13, REQ-6-A24, REQ-6-A3, REQ-5-A51

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `NeedTapA == (UserA != 0 and not RequestA and (pre(NeedTapA) or OwnerStopA or ReleaseA))` | 조건부 증명 |
| C2 | 항상 | `NeedTapB == (UserB != 0 and not RequestB and (pre(NeedTapB) or OwnerStopB or ReleaseB))` | 조건부 증명 |

### CHG-077 이번 시작 요청으로 충전했는지 기억

충전 제어기는 커넥터마다 `Request`가 참이고, `Relay`나 직전 주기의 `Began`이 참이면 `Began`을 참으로, 아니면 거짓으로 해야 한다

- **분류:** 보안 · 필수 · EARS 상시
- **근거:** 고장으로 잠금이 풀린 뒤에도 남이 정지 버튼으로 내 충전을 끝내지 못하게 한다. 잠금만으로는 이미 시작한 충전인지 알 수 없어 따로 기억한다(CHG-003의 StopOk, CHG-065)
- **검증:** 시험: 충전 중 leak_a가 1이 되었다가 0이 되고 1분이 지나 fault_a가 0이 되었을 때 여유가 59라 아직 쉬는 중이면(lock_a 0), 카드 없이 stop_btn_a를 눌렀다 떼어도 lamp_a가 4로 남고 여유가 10초 이어지면 relay_a가 1이다. 카드 1을 새로 대면 끝난다. 충전한 적 없이 여유 59에서 쉬는 동안에는 카드 없이 stop_btn_a로 취소된다
- **출처:** REQ-6-A48, REQ-6-A8, REQ-6-A23

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `BeganA == (RequestA and (RelayA or pre(BeganA)))` | 조건부 증명 |
| C2 | 항상 | `BeganB == (RequestB and (RelayB or pre(BeganB)))` | 조건부 증명 |

### CHG-048 예약 시간 안인지

충전 제어기는 커넥터마다 `Window`를, `SchedOn`이 참이고 `SchedStart`가 `SchedEnd` 이하이면 `Clock`이 `SchedStart` 이상이고 `SchedEnd`보다 작을 때, `SchedOn`이 참이고 `SchedStart`가 `SchedEnd`보다 크면 `Clock`이 `SchedStart` 이상이거나 `SchedEnd`보다 작을 때 참으로, 나머지 모든 경우에는 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 시작 시각의 분이 되면 예약 시간이고 끝 시각의 분이 되면 이미 예약 시간이 아니다. 끝 시각이 시작 시각보다 작으면 자정을 넘겨 다음 날 끝난다
- **검증:** 시험: sched_on_a 1, 차 2, 여유가 넉넉할 때 relay_a가 1인 clock_min: 시작 1380, 끝 420이면 1380~1439와 0~419이고 420과 1379에서는 0이다. 시작 60, 끝 300이면 60~299이고 59와 300에서는 0이다. 시작 600, 끝 600이면 어느 시각에도 relay_a가 0이다
- **출처:** REQ-7-A65, REQ-4-A11, REQ-4-A10, REQ-4-A7, REQ-4-2, REQ-4-3, REQ-4-6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `WindowA == (SchedOnA and ((Clock >= SchedStartA and Clock < SchedEndA) if SchedStartA <= SchedEndA else (Clock >= SchedStartA or Clock < SchedEndA)))` | 조건부 증명 |
| C2 | 항상 | `WindowB == (SchedOnB and ((Clock >= SchedStartB and Clock < SchedEndB) if SchedStartB <= SchedEndB else (Clock >= SchedStartB or Clock < SchedEndB)))` | 조건부 증명 |

### CHG-049 예약 건너뛰기

충전 제어기는 커넥터마다 `Skip`을, (가) `StopOk`이거나, `Cancel`이거나, `LatchMiss`이거나, `Shut`이 아니면서 `OverTrip`이거나, `Closed`가 아니면서 다음 셋 가운데 하나이면(`Withdrawn`, `Release`, 또는 `Charged`이고 직전 주기의 `Request`가 참이며 `Car`가 `Full`) 참으로, (나) (가)가 아니고 `SchedOn`이 거짓이거나, `Car`가 `NoCar`이거나, `StartPress`이고 `Car`가 `Full`이 아니거나, `SchedStart`나 `SchedEnd`가 직전 주기와 다르거나, 직전 주기의 `Window`가 참이고 이번 주기의 `Window`가 거짓이면 거짓으로, 둘 다 아니면 직전 주기의 `Skip` 그대로 두어야 한다

- **분류:** 안전 · 필수 · EARS 상시
- **근거:** 정지 버튼으로 끊은 충전이 예약 때문에 저절로 다시 통하면 안 된다. 과전류로 끊었거나, 차가 요구를 거두었거나, 충전하다가 다 찼거나, 쉬는 중 시작 버튼으로 취소한 뒤에도 시작 버튼을 다시 눌러야 한다는 규칙이 예약 시간 안에서도 그대로이다. 그 예약 시간이 끝나면 풀려서 다음 날에는 다시 예약대로 충전한다. 카드로 끝낸 충전(Release)도 정지 버튼으로 끊은 것과 같다. 다만 예약 시간 밖에 카드로 끝낸 것은 다음 예약을 건너뛰게 하지 않는다. 사람의 리셋을 기다리는 동안 예약 시작 시각이 지나갔으면 예약 시간 안에 리셋해도 저절로 시작하지 않는다. 아무도 보지 않는 사이에 전기가 통하지 않게 하기 위해서이고, 시작 버튼을 누르면 카드를 다시 대지 않아도 충전한다(REQ-6-A3). 주인이 멈춘 뒤 카드를 다시 대지 않고 누른 시작 버튼은 StartPress가 아니므로 건너뛰기를 풀지 못한다(신고 5-1, CHG-076).
- **검증:** 시험: 예약 23:00~07:00, car_a 2. 카드 1을 댄 채 01:00에 충전 중 stop_btn_a를 눌렀다 떼면 07:00까지 relay_a가 0이고 lamp_a는 줄곧 4이며(잠겨 있음), 다음 23:00에 relay_a가 1이다. 01:00에 정지한 뒤 02:00에 카드 1을 뗐다 다시 대고 시작 버튼을 새로 누르면 그 호출에서 relay_a가 1이다. 01:00에 충전 중 카드 1을 새로 대어 끝낸 뒤 카드 1을 다시 대면 relay_a가 0, lamp_a가 1이고, 거기서 시작 버튼을 새로 누르면 그 호출에서 relay_a가 1이다. 카드 1을 다시 대지 않고 시작 버튼만 누르면 relay_a가 07:00까지 0이다. 20:00에 카드 1을 대고 시작 버튼을 눌러 걸어 둔 차에서 stop_btn_a를 눌렀다 떼면 lamp_a가 1이고 그날 밤 23:00~07:00에 relay_a가 0이며, 22:00에 카드 1을 다시 대고 시작 버튼을 새로 누르면 lamp_a가 4가 되고 23:00에 relay_a가 1이다. 충전 중 car_a가 2, 1, 2로 바뀌거나 2, 3, 2로 바뀌면 그날 밤에는 relay_a가 0으로 남는다. 20:00에 걸어 둔 차가 23:00에 3이었다가 03:00에 처음 2가 되면 그 호출에서 relay_a가 1이다. 20:00에 걸어 두고 23:00에 여유가 50이라 쉬던 중 car_a가 3이 되었다가 여유 200인 03:00에 2가 되면 그 호출에서 relay_a가 1이다. 23:00부터 충전하다가 여유가 50이 되어 쉬던 중 car_a가 3이 되었으면, 여유 200인 03:00에 2가 되어도 07:00까지 relay_a가 0, lamp_a가 4이다(잠겨 있음). 20:00에 걸어 둔 차를 정지한 뒤 21:00에 시작 시각을 22:00으로 바꾸면 그 호출에서 lamp_a가 4이고 22:00에 relay_a가 1이다. 예약 23:00~07:00. 걸어 둔 A가 세 번째 고장으로 need_reset_a가 1인 채 23:00을 지나고 원인이 없을 때 01:00에 reset_btn을 새로 누르면 그 호출에서 fault_a와 need_reset_a가 0, relay_a가 0, lamp_a가 1이고 07:00까지 relay_a가 0이다. 거기서 카드 없이 시작 버튼을 새로 누르면 그 호출에서 relay_a가 1이다. 22:00에 리셋했으면 23:00에 relay_a가 1이다. 01:00에 세 번째 고장이 나고 02:00에 리셋하면 그 호출에서 relay_a가 1이다. need_reset_a가 1인 채 23:00을 지난 뒤 sched_on_a를 0으로 했다가 1로 하고 01:00에 리셋해도 relay_a가 0이다. 예약 23:00~07:00에 걸어 둔 차가 12:00에 우선으로 충전하던 중 세 번째 고장이 나면 그 호출에서 prio_a가 0, need_reset_a가 1이다. 23:00이 지나고 01:00에 리셋하면 relay_a가 0이고, 카드 없이 시작 버튼을 새로 누르면 그 호출에서 relay_a가 1, prio_a가 0이며 07:00에 0이 된다
- **출처:** REQ-8-A41, REQ-8-A53, REQ-8-A55, REQ-8-A13, REQ-8-A14, REQ-8-A15, REQ-6-A24, REQ-6-A48, REQ-5-A51, REQ-6-A3, REQ-6-A13, REQ-5-A41, REQ-5-A5, REQ-5-9, REQ-4-A10, REQ-4-A7, REQ-4-A6, REQ-4-A3, REQ-4-A2, REQ-1-A25, REQ-1-A9, REQ-4-2, REQ-1-4, REQ-1-A5, REQ-1-A10, REQ-1-A11, REQ-1-A18, REQ-2-A44

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `SkipA == (True if StopOkA or CancelA or LatchMissA or (not ShutA and OverTripA) or (not ClosedA and (WithdrawnA or ReleaseA or (ChargedA and pre(RequestA) and CarA == 'Full'))) else (False if not SchedOnA or CarA == 'NoCar' or (StartPressA and CarA != 'Full') or SchedStartA != pre(SchedStartA) or SchedEndA != pre(SchedEndA) or (pre(WindowA) and not WindowA) else pre(SkipA)))` | 조건부 증명 |
| C2 | 항상 | `SkipB == (True if StopOkB or CancelB or LatchMissB or (not ShutB and OverTripB) or (not ClosedB and (WithdrawnB or ReleaseB or (ChargedB and pre(RequestB) and CarB == 'Full'))) else (False if not SchedOnB or CarB == 'NoCar' or (StartPressB and CarB != 'Full') or SchedStartB != pre(SchedStartB) or SchedEndB != pre(SchedEndB) or (pre(WindowB) and not WindowB) else pre(SkipB)))` | 조건부 증명 |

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
- **검증:** 시험: A가 충전하다 car_a가 3이 되고 B가 혼자 충전 중일 때 car_a를 2로 바꾸고 시작 버튼을 새로 누르면, 누른 호출에서 5999번째 뒤 호출까지 relay_a가 0, lamp_a가 4, relay_b가 1이고 6000번째 뒤(10분) 호출에서 relay_a가 1이다. offer_b_da는 5989번째 뒤 호출까지 낮아지지 않는다. 기다리는 중 카드 2를 대어 B의 충전을 끝내면 그 호출에서 relay_a가 1이다. 카드 1을 대어 잠금을 풀고 다 찼던 차를 뺐다 다시 꽂아 카드 1을 다시 댄 뒤 시작 버튼을 누르면 1초 뒤에 붙는다. 예약 시간 23:00에 다 찼던 A가 요구하고 있고 B가 충전 중이면 23:10에 relay_a가 1이다
- **출처:** REQ-8-A11, REQ-7-A50, REQ-4-A10, REQ-4-A8, REQ-3-A42, REQ-4-4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `RefillLeftA == (0 if not RequestA or not RequestB or pre(RelayA) else (6000 if not pre(RequestA) and WasFullA and pre(RelayB) else max(pre(RefillLeftA) - 1, 0)))` | 조건부 증명 |
| C2 | 항상 | `RefillLeftB == (0 if not RequestB or not RequestA or pre(RelayB) else (6000 if not pre(RequestB) and WasFullB and pre(RelayA) else max(pre(RefillLeftB) - 1, 0)))` | 조건부 증명 |

### CHG-033 쉬는 중 기록

충전 제어기는 커넥터마다 (1) `Request`가 참이고 (2) `Relay`가 거짓이며 (3) 직전 주기의 `Resting`이 참이거나, 직전 주기에 쉬지 않았어도 `Car`가 `Wants`이고 `JoinLeft`가 0일 때, 이 셋이 모두 맞으면 `Resting`을 참으로, 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 집의 여유가 모자라거나 고장이 나서 쉬는 것과 차가 준비되기를 기다리는 것을 가려낸다. 쉬는 데에는 60초 제한이 없고, 여유가 돌아오면 저절로 이어서 충전한다. 처음 시작할 때 모자라도 같다. 두 커넥터는 따로 쉰다. 쉬는 동안 차가 준비 안 됨으로 바뀌어도 계속 쉬는 것이므로 요청이 시간 제한 없이 남는다. 차가 빠지거나, 다 차거나, 받아들이는 정지(StopOk)이거나, 카드로 끝내면(Release) Request가 거짓이 되어 끝난다
- **검증:** 시험: 여유가 59일 때 시작 버튼을 누르면 relay_a가 0이고 lamp_a가 4이다. 10분이 지나 여유가 60이 되어 이어지면 버튼을 누르지 않아도 100번째 호출에서 충전이 시작된다. 쉬는 동안 car_a가 1로 바뀌어 10분이 지나도 lamp_a가 4이고, 여유가 60 이상으로 10초 넘게 이어진 뒤 car_a가 2가 되면 그 호출에서 충전이 시작된다. 두 커넥터가 여유 59로 함께 쉴 때 relay_a와 relay_b가 0이고 lamp_a와 lamp_b가 4이다. 충전 중 leak_a가 1이 되면 lamp_a가 4이고, 고장인 동안 car_a가 1로 바뀌어 10분이 지나도 lamp_a가 4이다.
- **출처:** REQ-7-A13, REQ-7-4, REQ-7-A8, REQ-7-A22, REQ-6-4, REQ-2-5, REQ-2-6, REQ-2-A5, REQ-2-A9, REQ-2-A27, REQ-2-A31, REQ-2-A33, REQ-2-A35, REQ-3-2, REQ-3-A4, REQ-2-A3, REQ-2-A14, REQ-2-A25, REQ-3-A22

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `RestingA == (RequestA and not RelayA and (pre(RestingA) or (CarA == 'Wants' and JoinLeftA == 0)))` | 조건부 증명 |
| C2 | 항상 | `RestingB == (RequestB and not RelayB and (pre(RestingB) or (CarB == 'Wants' and JoinLeftB == 0)))` | 조건부 증명 |

### CHG-034 여유가 이어진 주기 세기

**While** `HomeOk`이며 `RoomOk`인 동안, 충전 제어기는 두 커넥터가 함께 쓰는 `RoomCount`를 직전 주기의 값에 1을 더한 값과 100 가운데 작은 값으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 여유가 모자랐다 돌아왔다 할 때 릴레이가 0.1초마다 붙었다 떨어지면 릴레이와 차가 상한다. 그래서 여유가 10초 이어진 뒤에 다시 붙인다
- **검증:** 시험: 쉬는 중 여유가 60 이상으로 99번 이어지면 relay_a가 0이고 100번째 호출에서 1이다. 99번 이어지다 한 번 59가 되면 처음부터 다시 센다
- **출처:** REQ-7-A49, REQ-2-5, REQ-2-3, REQ-2-A3, REQ-2-A4, REQ-2-A13, REQ-2-A23, REQ-2-A24, REQ-2-A31, REQ-2-A35, REQ-3-2, REQ-2-6, REQ-2-A45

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
- **근거:** 다음 주기에 시작 버튼이 새로 눌렸는지 가려낸다. 계속 누르고 있거나 끼인 버튼, 정지 버튼을 누르고 있는 동안 처음 누른 버튼은 새로 누른 것이 되지 않는다. 시작 버튼을 누른 채 정지 버튼으로 충전을 끊었다가 정지 버튼만 떼도 새로 누른 것이 아니므로 충전하지 않는다(REQ-6-A47).
- **검증:** 시험: ctrl_init 뒤 첫 호출부터 시작 버튼만 계속 1이면 충전이 시작되지 않고, 뗐다가 다시 누르면 시작된다. 시작 버튼이 계속 눌려 있으면 정지 버튼을 눌렀다 떼어도 언제나 relay_a가 0이다: 카드 1을 댄 채 정지 버튼으로 충전을 끊은 뒤, 멈춘 다음 카드 1을 다시 댄 뒤, 과전류로 끊긴 뒤, 차가 2에서 1로 바뀌어 끝난 뒤, 60초가 지나 취소된 뒤, 차를 기다리거나 쉬던 중에 정지를 누른 뒤, 정지 버튼을 먼저 누르고 시작 버튼을 누른 뒤, 두 버튼을 누르고 있는 동안 car_a가 2, 0, 2로 바뀐 뒤, 전원을 켤 때부터 두 버튼이 눌려 있던 뒤.
- **출처:** REQ-7-A64, REQ-6-A47, REQ-5-A51, REQ-1-A18, REQ-1-2, REQ-1-A7, REQ-1-A8, REQ-1-A32, REQ-1-A6, REQ-3-2, REQ-1-A9, REQ-1-A35, REQ-1-A36

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `StartSeenA == StartBtnA` | 증명됨 |
| C2 | 항상 | `StartSeenB == StartBtnB` | 증명됨 |

### CHG-012 과전류 주기 세기

**If** 직전 주기의 `Relay`가 참이고 `Meas`가 직전 주기의 `Offer`보다 10 dA(1.0A) 넘게 많으면, 충전 제어기는 커넥터마다 `OverCount`를 직전 주기의 값에 1을 더한 값과 51 가운데 작은 값으로 해야 한다

- **분류:** 안전 · 필수 · EARS 이상 상황
- **근거:** 차에 내준 전류보다 많이 쓰는 상태가 5초를 넘겨 이어지는지 센다. 측정값이 잠깐 튀거나 차가 전류를 맞추는 동안의 순간 초과로는 끊지 않는다. 한 대만 충전 중이면 얼마나 많이 넘었는지는 따지지 않는다. 두 대가 충전 중일 때 1.0A 넘게 더 써서 실제로 집 한도를 넘긴 것은 5초를 세지 않고 바로 끊는다(OverTrip의 Surge, CHG-006). 집 한도를 넘었는지는 따로 세지 않는다. 집의 여유가 줄면 내준 전류도 같은 주기에 줄므로, 차가 따라 줄이지 않으면 여기서 걸린다
- **검증:** 시험: offer_a_da 160으로 충전 중일 때 meas_a_da가 170이면 계속 충전한다. 171이 50주기 이어지다 한 주기 170이 되고 다시 50주기 이어져도 끊기지 않는다. 400이어도 51번째 호출에서 끊긴다. home_limit_da 300, home_load_da 200, 케이블 160으로 충전 중(offer_a_da 100)일 때 meas_a_da가 110이면 계속 충전하고, 111이면 50번째 호출까지 충전하고 51번째 호출에서 끊긴다
- **출처:** REQ-7-A11, REQ-7-A15, REQ-4-A16, REQ-4-A5, REQ-1-5, REQ-1-A1, REQ-1-A2, REQ-1-A3, REQ-1-A15, REQ-1-A23, REQ-1-A28, REQ-1-A38, REQ-2-2, REQ-2-A1, REQ-2-A2, REQ-2-A10, REQ-2-A11, REQ-2-A26, REQ-3-2, REQ-3-A5, REQ-2-A6, REQ-3-A25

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
- **검증:** 시험: 완료 뒤 car_a가 3에서 2로 바뀐 그 호출에서 relay_a가 0이고, lamp_a는 잠금을 이미 풀었으면 1, 잠겨 있으면 4이다
- **출처:** REQ-1-A10, REQ-1-A27

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CarA == 'Wants'` | `not FinishedA` | 조건부 증명 |
| C2 | `CarB == 'Wants'` | `not FinishedB` | 조건부 증명 |

### CHG-029 전원을 켤 때의 처음 값

**When** 전원이 들어와 ctrl_init이 불리면, 충전 제어기는 커넥터마다 `Request`, `Finished`, `Relay`, `Resting`, `LongRest`, `Window`, `Skip`, `Charged`, `WasFull`, `Lock`, `Awaiting`, `Armed`, `NeedReset`, `Hot`, `NeedTap`, `Began`, `Served`, `Prio`를 거짓으로, `Fault`를 `NoFault`로, `StartSeen`과 `PrioSeen`을 참으로, `OverCount`, `WaitCount`, `JoinLeft`, `Offer`, `Obeyed`, `RefillLeft`, `User`, `FaultLeft`, `FaultCount`, `Base`, `Bridge`를 0으로, `HeatCap`을 320으로, `CardAge`를 6001로, `CardDay`를 864001로, `CardMin`을 1440으로, `RestAge`와 `PrevRestAge`를 36001로, `Lamp`를 `Off`로 하고, 함께 쓰는 `LastLoad`, `RoomCount`, `WideCount`, `SpareCount`, `SunCount`, `PairCount`, `CardSeen`을 0으로, `CardMsg`를 `Quiet`으로, `BadCount`를 601로, `Limit`을 200으로, `ResetSeen`을 참으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 정전 뒤에 저절로 충전을 이어 가지 않는다. 카드를 다시 대고 시작 버튼을 눌러야 충전한다. 예약 시간 안에 전원이 들어와도 카드를 다시 대야 예약으로 시작한다(CHG-047)
- **검증:** 시험: 충전 중 ctrl_init을 다시 부른 뒤 car_a 2, 버튼 0으로 부르면 relay_a가 0, lamp_a가 1, lock_a가 0, user_a가 0이다. 예약 시간 안이어도 같고, 이때 카드 1을 대면 그 호출에서 relay_a가 1이다
- **출처:** REQ-8-1, REQ-7-A64, REQ-6-5, REQ-5-2, REQ-5-5, REQ-1-A6, REQ-1-A36, REQ-2-A31, REQ-3-2, REQ-2-A35

**계약 없음 (증명 대상 아님):** 모든 증명이 사전에 적은 이 처음 값에서 시작하므로 따로 식을 두지 않는다

### CHG-014 완료 기록

**While** `Car`가 `Full`인 동안, 충전 제어기는 커넥터마다 `Finished`를 참으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 차가 다 찼다고 한 것을 기억해 완료 표시에 쓴다
- **검증:** 시험: car_a가 3인 모든 호출에서 lock_a와 관계없이 lamp_a가 3이다
- **출처:** REQ-5-A6, REQ-5-A23, REQ-5-A26, REQ-1-3, REQ-1-A28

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

**If** `Blocked`가 아니고 `StartPress`이며 `Cancel`이 아니면, 충전 제어기는 커넥터마다 `Finished`를 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 완료된 차를 다시 충전하기 시작하면 완료 표시가 아니라 지금 상태를 보여 준다
- **검증:** 시험: 완료 뒤 car_a가 1일 때 시작 버튼을 새로 누르면 그 호출에서 lamp_a가 4이다
- **출처:** REQ-1-3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `StartPressA and not BlockedA and not CancelA` | `not FinishedA` | 조건부 증명 |
| C2 | `StartPressB and not BlockedB and not CancelB` | `not FinishedB` | 조건부 증명 |

### CHG-017 완료 기록 유지

**While** `Car`가 `NotReady`이고, `StartPress`가 아니거나 `Blocked`이거나 `Cancel`인 동안, 충전 제어기는 커넥터마다 `Finished`를 직전 주기의 값 그대로 두어야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 다 찼다고 한 차가 준비 안 됨으로 바뀌어도, 다시 요구하지 않는 한 사용자가 완료를 볼 수 있게 한다
- **검증:** 시험: 완료 뒤 car_a가 3에서 1로 바뀌거나 정지 버튼을 눌러도 lamp_a가 3으로 남는다. 카드를 댄 적이 없으면(user_a 0) 시작 버튼을 눌러도 3으로 남는다
- **출처:** REQ-1-3, REQ-1-A33

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CarA == 'NotReady' and (not StartPressA or BlockedA or CancelA)` | `FinishedA == pre(FinishedA)` | 조건부 증명 |
| C2 | `CarB == 'NotReady' and (not StartPressB or BlockedB or CancelB)` | `FinishedB == pre(FinishedB)` | 조건부 증명 |

### CHG-018 표시등 꺼짐

**While** `Car`가 `NoCar`인 동안, 충전 제어기는 커넥터마다 `Lamp`를 `Off`로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 비어 있는 커넥터임을 보여 준다
- **검증:** 시험: car_a가 0인 모든 호출에서 lamp_a가 0이다
- **출처:** REQ-5-A14, REQ-5-A23, REQ-1-A28, REQ-3-2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CarA == 'NoCar'` | `LampA == 'Off'` | 조건부 증명 |
| C2 | `CarB == 'NoCar'` | `LampB == 'Off'` | 조건부 증명 |

### CHG-019 완료 표시

**While** `Finished`가 참인 동안, 충전 제어기는 커넥터마다 `Lamp`를 `Done`으로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 차가 다 찼음을 사용자가 알 수 있게 한다. 카드를 대지 않아 아직 잠겨 있어도 완료를 표시한다
- **검증:** 시험: 충전 중 car_a가 3이 된 그 호출부터 lamp_a가 3이다. 이때 lock_a는 카드 1을 새로 댈 때까지 1이고, 댄 뒤에도 lamp_a는 3이다
- **출처:** REQ-5-A6, REQ-5-A23, REQ-5-A26, REQ-1-3, REQ-1-A28, REQ-1-A33, REQ-3-2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `FinishedA` | `LampA == 'Done'` | 조건부 증명 |
| C2 | `FinishedB` | `LampB == 'Done'` | 조건부 증명 |

### CHG-020 충전 중 표시

**While** `Relay`가 참인 동안, 충전 제어기는 커넥터마다 `Lamp`를 `Charging`으로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 전기가 통하고 있음을 보여 준다
- **검증:** 시험: relay_a가 1인 모든 호출에서 lamp_a가 2이고, relay_a가 0이면 lamp_a가 2가 아니다. relay_b와 lamp_b도 같다
- **출처:** REQ-5-6, REQ-1-A28, REQ-3-2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RelayA` | `LampA == 'Charging'` | 조건부 증명 |
| C2 | `RelayB` | `LampB == 'Charging'` | 조건부 증명 |

### CHG-021 기다림 표시

**While** `Request`가 참이고 `Relay`가 거짓인 동안, 충전 제어기는 커넥터마다 `Lamp`를 `Waiting`으로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 예약한 시각을 기다리는 표시는 CHG-050에 있다. 시작은 받았지만 차가 준비되기를, 집의 여유가 생기기를, 또는 전기를 붙일 차례를 기다리고 있음을 알려 버튼이 안 먹은 것으로 오해하지 않게 한다. 태양광 모드인 차가 태양광에서 남는 전기를 기다리는 동안과, 태양광 모드인 옆 차에 비켜 주는 동안에도 같다
- **검증:** 시험: car_a가 1일 때, 또는 car_a가 2이고 집의 여유가 6A보다 적을 때 시작 버튼을 새로 누르면 lamp_a가 4이다
- **출처:** REQ-7-A67, REQ-7-A53, REQ-7-A24, REQ-7-4, REQ-6-A48, REQ-6-A49, REQ-6-A9, REQ-5-6, REQ-4-A10, REQ-2-A8, REQ-2-A19, REQ-2-A27, REQ-2-A35, REQ-3-2, REQ-3-A22, REQ-3-A23

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RequestA and not RelayA` | `LampA == 'Waiting'` | 조건부 증명 |
| C2 | `RequestB and not RelayB` | `LampB == 'Waiting'` | 조건부 증명 |

### CHG-063 잠긴 동안의 기다림 표시

**While** `Lock`이 참이고 `Relay`와 `Finished`가 모두 거짓인 동안, 충전 제어기는 커넥터마다 `Lamp`를 `Waiting`으로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 잠겨 있는데 꽂힘을 보이면 빼도 되는 줄 알고 잡아당기다가 커넥터가 망가진다. 전기가 통하면 충전 중(CHG-020), 다 찼으면 완료(CHG-019), 나머지는 까닭과 관계없이 기다림이다
- **검증:** 시험: lock_a가 1인 모든 호출에서 lamp_a가 relay_a가 1이면 2, 0이면서 완료(CHG-014)이면 3, 나머지는 4이다. 충전 중 car_a가 1이 되거나 과전류로 끊긴 그 호출부터 카드 1을 새로 대기 전까지 lamp_a가 4이다
- **출처:** REQ-4-A10, REQ-5-A24, REQ-5-A6, REQ-5-A23, REQ-5-6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `LockA and not RelayA and not FinishedA` | `LampA == 'Waiting'` | 조건부 증명 |
| C2 | `LockB and not RelayB and not FinishedB` | `LampB == 'Waiting'` | 조건부 증명 |

### CHG-050 예약 기다림 표시

**While** `Reserved`이고 `Car`가 `NoCar`가 아니며 `Finished`와 `Request`가 모두 거짓인 동안, 충전 제어기는 커넥터마다 `Lamp`를 `Waiting`으로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 차를 꽂고 카드를 대고 시작 버튼까지 눌러 걸어 두었을 때 예약이 먹었음을 알 수 있어야 예약이 안 먹은 줄 알고 전화하지 않는다
- **검증:** 시험: 예약 23:00~07:00. 20:00에 차를 꽂으면 lamp_a가 1이고, 카드 1을 대도 1이다가 시작 버튼을 새로 누른(car_a 1 또는 2) 그 호출에서 4이다. car_a가 1일 때 예약을 끄면 1이다(car_a가 2이면 CHG-060에 따라 충전한다). 충전 중 07:00이 되면 lamp_a가 4이고, 08:00에 카드 1로 잠금을 풀어도(lock_a 0) 4이다. 20:00에 car_a가 3이면 3이다. 시작과 끝이 모두 23:00이면 1이다
- **출처:** REQ-7-A24, REQ-5-A41, REQ-5-A3, REQ-4-A10, REQ-4-A7

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `ReservedA and CarA != 'NoCar' and not FinishedA and not RequestA` | `LampA == 'Waiting'` | 조건부 증명 |
| C2 | `ReservedB and CarB != 'NoCar' and not FinishedB and not RequestB` | `LampB == 'Waiting'` | 조건부 증명 |

### CHG-022 꽂힘 표시

**While** `Lock`이 거짓이고 `Car`가 `NoCar`가 아니며 `Finished`, `Request`, `Reserved`가 모두 거짓인 동안, 충전 제어기는 커넥터마다 `Lamp`를 `Plugged`로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 차는 꽂혀 있고 카드를 대거나 시작 버튼을 누를 차례이며, 잠겨 있지 않아 빼도 됨을 보여 준다. 전기가 통한 적 없이 정지 버튼, 60초가 지난 것, 쉬는 중 시작 버튼을 눌러 취소한 것으로 끝난 뒤와, 카드로 충전을 끝내 잠금을 푼 뒤(다음 날 예약을 기다리는 중이 아닐 때)에 이 표시가 된다. 충전하다가 과전류나 차가 요구를 거둔 것으로 끝난 뒤에는 잠금을 풀 때까지 기다림이고(CHG-063) 푼 뒤에 이 표시가 된다
- **검증:** 시험: 예약이 꺼져 있을 때, 차를 꽂고 시작 버튼을 누르지 않았을 때, 충전 중 카드 1을 새로 댄 그 호출, 충전 중 car_a가 1이 되어 끝난 뒤 카드 1을 댄 그 호출, 완료된 차의 잠금을 푼 뒤 car_a가 2가 된 그 호출에서 lamp_a가 1이고 lock_a가 0이다
- **출처:** REQ-7-A53, REQ-6-A48, REQ-6-A24, REQ-5-A3, REQ-5-A16, REQ-5-A23, REQ-5-6, REQ-4-A10, REQ-1-A10, REQ-1-A12, REQ-1-A24, REQ-1-A27, REQ-1-A28, REQ-1-A38, REQ-2-A6, REQ-3-2, REQ-3-A23, REQ-3-A30

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not LockA and CarA != 'NoCar' and not FinishedA and not RequestA and not ReservedA` | `LampA == 'Plugged'` | 조건부 증명 |
| C2 | `not LockB and CarB != 'NoCar' and not FinishedB and not RequestB and not ReservedB` | `LampB == 'Plugged'` | 조건부 증명 |

### CHG-086 우선 버튼 기억

충전 제어기는 커넥터마다 `PrioSeen`을 이번 주기의 `PrioBtn`과 같게 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 우선 버튼을 새로 눌렀는지 가려낸다. 누르고 있는 동안 켜졌다 꺼졌다 하지 않게 한다
- **검증:** 시험: ctrl_init 뒤 prio_btn_a를 계속 1로 둔 채 카드를 대고 시작 버튼을 눌러 충전해도 prio_a가 0이다. 0으로 했다가 1로 하면 그 호출에서 prio_a가 1이고, 1로 계속 누르고 있어도 1로 남는다
- **출처:** REQ-8-1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `PrioSeenA == PrioBtnA` | 증명됨 |
| C2 | 항상 | `PrioSeenB == PrioBtnB` | 증명됨 |

### CHG-087 우선 걸기와 풀기

충전 제어기는 커넥터마다 `Urgent`(이번 주기에 우선 버튼을 받아들였거나 직전 주기에 걸려 있었음. 다만 다른 커넥터의 우선 버튼을 받아들이거나 사람의 리셋을 기다리면 아님)이고 `Request`가 참이면 `Prio`를 참으로, 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 충전을 걸어 둔 차가 급해졌을 때 우선 버튼을 한 번 누르면 걸린다. 다 차면 시작 요청이 지워지므로(CHG-004) 우선도 같은 주기에 저절로 풀린다. 우선은 한 커넥터에만 걸린다. 다른 커넥터의 우선 버튼을 누르면 그쪽으로 옮겨 가고, 사람의 리셋을 기다리게 되면 바로 풀린다
- **검증:** 시험: CHG-088과 CHG-089의 시험에 더해 다음을 확인한다. 카드 1로 충전 중 우선 버튼을 누르면 그 호출에서 prio_a가 1이고, 뗐다가 다시 눌러도 1이다. prio_a가 1일 때 car_a가 3, 1, 0이 되면(시작 버튼 0) 저마다 그 호출에서 prio_a가 0이고, car_a가 다시 2가 되어도 0이다. 카드를 대지 않았거나 카드만 대고 시작 버튼을 누르지 않았으면(예약은 꺼짐) 우선 버튼을 눌러도 prio_a와 relay_a가 0이고, 그 뒤 시작 버튼을 눌러도 prio_a가 0이다. 시작 버튼과 우선 버튼을 같은 호출에서 누르면 prio_a가 1이다. 충전 중 leak_a가 1이 되었다가 0이 되어 1분 뒤 다시 충전할 때 prio_a가 내내 1이다. A에 우선이 걸린 채 두 대가 충전 중 B의 우선 버튼을 누르면 그 호출에서 prio_a가 0, prio_b가 1이다. 카드를 대지 않은 B에서 start_btn_b와 prio_btn_b를 함께 눌러도 prio_a가 1로 남는다. 두 우선 버튼을 같은 호출에서 누르면 prio_a만 1이다. 세 번째 고장이 난 호출에서 prio_a가 0이고, 리셋을 기다리는 동안 우선 버튼을 눌러도 0이다. 12:00에 예약 23:00~07:00인 A가 우선으로 충전 중 B의 우선 버튼을 누르면 그 호출에서 relay_a가 0, lamp_a가 4이다
- **출처:** REQ-8-A54, REQ-8-A53, REQ-8-A52, REQ-8-A41, REQ-8-A15, REQ-8-A6, REQ-8-A7, REQ-8-A8, REQ-8-A21, REQ-8-A27, REQ-8-1, REQ-8-2, REQ-8-6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `PrioA == (UrgentA and RequestA)` | 조건부 증명 |
| C2 | 항상 | `PrioB == (UrgentB and RequestB)` | 조건부 증명 |

### CHG-088 예약을 기다리던 차를 우선으로 시작하기

**If** `PrioStart`이고 `Blocked`가 아니면, 충전 제어기는 커넥터마다 `Request`를 참으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 예약에 걸어 둔 차가 급해져 우선 버튼을 누르면, 예약을 끈 때(CHG-060)처럼 시작 버튼을 누르지 않아도 바로 충전한다. 이미 시작 요청이 살아 있는 차는 요청이 그대로 이어진다(CHG-002)
- **검증:** 시험: 예약 23:00~07:00, 여유 200, 케이블 160. 12:00에 카드 1을 대고 시작 버튼을 눌러 lamp_a가 4일 때 우선 버튼을 누르면 그 호출에서 relay_a와 prio_a가 1, offer_a_da가 160이고, 우선 버튼을 다시 눌러도 그대로이다. 그대로 23:00과 다음 날 07:00을 지나도 relay_a가 1이다. 같은 설정에서 car_a가 1일 때 우선 버튼을 누르면 prio_a가 1, relay_a가 0이고, 600번째 뒤 호출까지 car_a가 2가 되면 그 호출에서 relay_a가 1이며, 601번째 뒤 호출에서 prio_a가 0, lamp_a가 4이고 23:00에 car_a가 2이면 충전한다. 12:00에 stop_btn_a를 눌러 건너뛰는 중이면 우선 버튼을 눌러도 relay_a가 0이다. solar_on_a가 1, solar_spare_da가 0, 예약이 꺼진 채 기다리던 중(여유 200이 10초 넘게 이어짐) 우선 버튼을 누르면 그 호출에서 relay_a가 1, offer_a_da가 160이고 해가 없어도 계속 160이다. 예약 23:00~07:00에 충전 중 우선을 걸어 01:00에 다 찼다가 02:00에 car_a가 2가 되어도 relay_a가 0이다 12:00에 우선으로 160을 받던 중 meas_a_da가 200으로 이어져 51번째 호출에서 끊기면 그날 밤 23:00이 되어도 relay_a가 0이다
- **출처:** REQ-8-A26, REQ-8-2, REQ-8-5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `PrioStartA and not BlockedA` | `RequestA` | 조건부 증명 |
| C2 | `PrioStartB and not BlockedB` | `RequestB` | 조건부 증명 |

### CHG-089 우선 쪽에 두 배 이상 주기

**While** `Lead`이고 두 커넥터의 `Relay`가 모두 참이며, `Offer`가 `Cable`과도 `HeatCap`과도 다른 동안, 충전 제어기는 커넥터마다 `Offer`를 다른 커넥터의 `Offer`의 두 배 이상으로 하거나, 직전 주기의 `Relay`가 참이고 `Base`가 직전 주기의 `Base`보다 1 dA(0.1A) 많으면서 다른 커넥터의 `Offer`가 60 dA(6A) 이하여야 한다

- **분류:** 성능 · 필수 · EARS 상태
- **근거:** 급한 차가 옆 차보다 훨씬 빨리 채워져야 한다. 전류를 정하는 규칙(CHG-008의 Cap)이 나중에 바뀌어도 지켜야 하는 한계이다. 우선 쪽이 케이블이나 온도 때문에 더 못 올라가면 다른 쪽이 나머지를 받아 우선 쪽보다 많을 수 있다
- **검증:** 시험: 케이블 320과 320, 여유 300으로 150씩 충전 중 A의 우선 버튼을 누르면 그 호출에서 offer_a_da가 151, offer_b_da가 75이고, 50번째 호출에서 200과 100이다. 여유 200으로 100씩이던 때는 첫 호출에서 101과 60이고 34번째 호출에서 134와 66이다. 케이블 100과 320, 여유 400으로 A에 우선이 걸리면 A는 100, B는 1초에 1.0A씩 올라 300이 된다. 케이블 320과 60, 여유 300이면 끝에 240과 60이다. 여유 300으로 200과 100일 때(케이블 320과 320) temp_a_dc가 801이 되면 그 호출에서 A가 100, B가 101이고 100번째 호출에서 B가 200이다. A에 우선이 걸려 200, B가 100일 때 B의 우선 버튼을 누르면 그 호출에서 A가 60, B가 101이고 100번째 호출에서 A가 100, B가 200이다. 모든 호출에서 두 전류의 합이 여유를 넘지 않고 두 relay가 1이다
- **출처:** REQ-8-A9, REQ-8-A10, REQ-8-A20, REQ-8-A21, REQ-8-A24, REQ-8-A25, REQ-8-3, REQ-8-4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `LeadA and RelayA and RelayB and OfferA != CableA and OfferA != HeatCapA` | `OfferA >= 2 * OfferB or (pre(RelayA) and BaseA == pre(BaseA) + 1 and OfferB <= 60)` | 조건부 증명 |
| C2 | `LeadB and RelayB and RelayA and OfferB != CableB and OfferB != HeatCapB` | `OfferB >= 2 * OfferA or (pre(RelayB) and BaseB == pre(BaseB) + 1 and OfferA <= 60)` | 조건부 증명 |

### CHG-090 카드를 댄 뒤 시계로 지난 시간

충전 제어기는 커넥터마다 `CardMin`을, `Grant`이거나, `TapCard`이면서 `OwnerHere`이면 0으로, 아니면 직전 주기의 값에 시계가 앞으로 간 분(이번 주기의 `Clock`에서 직전 주기의 `Clock`을 뺀 값이고, 음수이면 1440을 더함)을 더한 값과 1440 가운데 작은 값으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 24시간을 시계(clock_min)로 잰다(신고 7-1). 낮 12시에 카드를 댔으면 다음 날 12시가 되는 주기에 1440이 된다
- **검증:** 시험: 낮 12:00에 카드 3을 대고 시작 버튼을 누른 태양광 모드 차(solar_spare_da 0)에서 clock_min을 하루 동안 앞으로 보내면, 11:59까지 user_a가 3이고 12:00이 된 호출에서 user_a가 0이다. clock_min을 1분씩 보내든 몇 시간씩 건너뛰어 보내든(한 번에 24시간보다 적게) 같다
- **출처:** REQ-8-A59, REQ-7-A8, REQ-7-A71

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `CardMinA == (0 if GrantA or (TapCard and OwnerHereA) else min(pre(CardMinA) + (Clock - pre(Clock) if Clock >= pre(Clock) else Clock - pre(Clock) + 1440), 1440))` | 조건부 증명 |
| C2 | 항상 | `CardMinB == (0 if GrantB or (TapCard and OwnerHereB) else min(pre(CardMinB) + (Clock - pre(Clock) if Clock >= pre(Clock) else Clock - pre(Clock) + 1440), 1440))` | 조건부 증명 |

### CHG-091 여유가 모자라면 우선이 걸린 차만 충전하기

**While** `Prio`이고 `Relay`가 참이고 `RefillLeft`가 0이며 다른 커넥터의 `Relay`도 참인 동안, 충전 제어기는 커넥터마다 `Room`이 180 dA(18A) 이상이거나, `Room`에서 자기 `Offer`를 뺀 나머지가 60 dA(6A) 이상이어야 한다

- **분류:** 성능 · 필수 · EARS 상태
- **근거:** 집의 여유가 18A보다 적으면 두 배로 나눌 때 옆 차가 6A를 받지 못한다. 그때는 급한 차가 여유를 다 받고 옆 차는 쉰다. 급한 차가 케이블이나 온도 때문에 다 못 받아 6A 이상 남을 때만 옆 차가 그것을 쓴다. 끊고 다시 붙이는 규칙은 CHG-007의 Yield에 들어 있고, 이것은 규칙이 바뀌어도 지켜야 하는 한계이다
- **검증:** 시험: 케이블 320과 320, 여유 150으로 75씩 충전 중 A의 우선 버튼을 누르면 그 호출에서 relay_b가 0, lamp_b가 4, lock_b가 1, offer_a_da가 76이고 75번째 호출에서 offer_a_da가 150이다. 여유 80으로 40씩이던 때는 그 호출에서 offer_a_da가 60이고 21번째 호출에서 80이다. 여유 179이면 B가 쉬고 180이면 끝에 120과 60이다. A의 케이블이 80이면 여유 150에서 A가 80, B가 70이고, 여유 139이면 A가 80이고 B는 쉰다. 여유 200으로 134와 66일 때 여유가 170이 되면 그 호출에서 relay_b가 0이고, 다시 200이 되어 100번째 호출에서 B가 차례를 기다리기 시작해 10번째 뒤 호출에서 relay_b가 1이다. 여유 150에서 A가 다 차면 그 호출에서 relay_b가 1이다
- **출처:** REQ-8-A52, REQ-8-A51, REQ-8-A49, REQ-8-A1, REQ-8-A2, REQ-8-A9, REQ-8-A22, REQ-8-A23

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `PrioA and RelayA and RelayB and RefillLeftA == 0` | `Room >= 180 or Room - OfferA >= 60` | 조건부 증명 |
| C2 | `PrioB and RelayB and RelayA and RefillLeftB == 0` | `Room >= 180 or Room - OfferB >= 60` | 조건부 증명 |

### CHG-092 옆 차가 쓸 만큼 남은 주기 세기

충전 제어기는 두 커넥터가 함께 쓰는 `SpareCount`를, `HomeOk`이며 한 커넥터의 `Prio`가 참이고 다른 커넥터가 `SpareOk`이면 직전 주기의 값에 1을 더한 값과 100 가운데 작은 값으로, 아니면 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 우선이 걸린 차 때문에 쉬던 옆 차가 언제 다시 붙을지 정한다(YieldPrio)
- **검증:** 시험: CHG-091의 시험으로 확인한다
- **출처:** REQ-8-A1, REQ-8-A9

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `SpareCount == (min(pre(SpareCount) + 1, 100) if HomeOk and ((PrioA and SpareOkB) or (PrioB and SpareOkA)) else 0)` | 조건부 증명 |

### CHG-093 우선은 한 커넥터에만

충전 제어기는 `PrioA`와 `PrioB` 가운데 적어도 하나를 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 둘 다 우선이면 급한 차를 가려낼 수 없다. 나중에 누른 쪽으로 옮기는 규칙은 Urgent에 들어 있고(CHG-087), 이것은 규칙이 바뀌어도 지켜야 하는 한계이다
- **검증:** 시험: CHG-087의 시험을 하는 모든 호출에서 prio_a와 prio_b가 함께 1인 때가 없다
- **출처:** REQ-8-A6, REQ-8-A21

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `not (PrioA and PrioB)` | 조건부 증명 |

## 증명된 성질

| ID | 성질 | 식 | 판정 |
|---|---|---|---|
| CHG-P1-A | 커넥터 A: 차에 알려 주는 전류는 언제나 꽂힌 케이블이 버티는 값을 넘지 않는다 | `OfferA <= CableA` | 증명됨 (1단계 귀납) |
| CHG-P1-B | 커넥터 B: 차에 알려 주는 전류는 언제나 꽂힌 케이블이 버티는 값을 넘지 않는다 | `OfferB <= CableB` | 증명됨 (1단계 귀납) |
| CHG-P2-A | 커넥터 A: 차가 직전 주기에 내준 전류보다 1.0A 넘게 많이 쓰는 일이 이미 50주기(5초) 동안 이어졌고 전기가 통하던 중 한 주기 더 이어지면, 그 주기에 전기가 끊긴다 | `implies(pre(OverCountA) >= 50 and pre(RelayA) and MeasA > pre(OfferA) + 10, not RelayA)` | 증명됨 (1단계 귀납) |
| CHG-P2-B | 커넥터 B: 차가 직전 주기에 내준 전류보다 1.0A 넘게 많이 쓰는 일이 이미 50주기(5초) 동안 이어졌고 전기가 통하던 중 한 주기 더 이어지면, 그 주기에 전기가 끊긴다 | `implies(pre(OverCountB) >= 50 and pre(RelayB) and MeasB > pre(OfferB) + 10, not RelayB)` | 증명됨 (1단계 귀납) |
| CHG-P3-A | 커넥터 A: 정지 버튼이 눌려 있고, 직전 주기에 잠겨 있지도 지금 시작 요청으로 전기가 통한 적도 없었거나(Began이 거짓) 직전 주기에 인증되어 있던 카드를 대고 있으면 같은 주기에 전기가 끊겨 있고 차에 알려 주는 전류도 0이다 | `implies(StopBtnA and ((not pre(LockA) and not pre(BeganA)) or (pre(UserA) != 0 and CardId == pre(UserA))), not RelayA and OfferA == 0)` | 증명됨 (1단계 귀납) |
| CHG-P3-B | 커넥터 B: 정지 버튼이 눌려 있고, 직전 주기에 잠겨 있지도 지금 시작 요청으로 전기가 통한 적도 없었거나(Began이 거짓) 직전 주기에 인증되어 있던 카드를 대고 있으면 같은 주기에 전기가 끊겨 있고 차에 알려 주는 전류도 0이다 | `implies(StopBtnB and ((not pre(LockB) and not pre(BeganB)) or (pre(UserB) != 0 and CardId == pre(UserB))), not RelayB and OfferB == 0)` | 증명됨 (1단계 귀납) |
| CHG-P4-A | 커넥터 A: 예약 시간 안(Window)이 아니고 직전 주기에 예약한 시각을 기다리는 중(Awaiting)도 고장 상태도 아니었을 때, 직전 주기에 정지 버튼이 눌려 있었고 그 주기에 잠긴 상태도 아니고 지금 시작 요청으로 전기가 통한 적도 없었거나(Began이 거짓) 인증된 카드를 대고 있었으면, 이번 주기에 시작 버튼을 새로 누르지 않는 한(직전 주기부터 계속 누르고 있던 것은 새로 누른 것이 아님) 전기가 통하지 않는다 | `implies(not WindowA and not pre(AwaitingA) and pre(FaultA) == 'NoFault' and pre(StopBtnA) and ((not pre(LockA) and not pre(BeganA)) or (pre(UserA) != 0 and pre(CardId) == pre(UserA))) and (not StartBtnA or pre(StartSeenA)), not RelayA)` | 증명됨 (3단계 귀납) |
| CHG-P4-B | 커넥터 B: 예약 시간 안(Window)이 아니고 직전 주기에 예약한 시각을 기다리는 중(Awaiting)도 고장 상태도 아니었을 때, 직전 주기에 정지 버튼이 눌려 있었고 그 주기에 잠긴 상태도 아니고 지금 시작 요청으로 전기가 통한 적도 없었거나(Began이 거짓) 인증된 카드를 대고 있었으면, 이번 주기에 시작 버튼을 새로 누르지 않는 한(직전 주기부터 계속 누르고 있던 것은 새로 누른 것이 아님) 전기가 통하지 않는다 | `implies(not WindowB and not pre(AwaitingB) and pre(FaultB) == 'NoFault' and pre(StopBtnB) and ((not pre(LockB) and not pre(BeganB)) or (pre(UserB) != 0 and pre(CardId) == pre(UserB))) and (not StartBtnB or pre(StartSeenB)), not RelayB)` | 증명됨 (3단계 귀납) |
| CHG-P5-A | 커넥터 A: 예약 시간 안(Window)이 아닐 때, 직전 주기에 살아 있는 시작 요청이 없었고 예약한 시각을 기다리는 중(Awaiting)도 아니었으면, 이번 주기에 시작 버튼이 눌려 있지 않는 한 전기가 통하지 않는다 | `implies(not WindowA and not pre(RequestA) and not pre(AwaitingA) and not StartBtnA, not RelayA)` | 증명됨 (1단계 귀납) |
| CHG-P5-B | 커넥터 B: 예약 시간 안(Window)이 아닐 때, 직전 주기에 살아 있는 시작 요청이 없었고 예약한 시각을 기다리는 중(Awaiting)도 아니었으면, 이번 주기에 시작 버튼이 눌려 있지 않는 한 전기가 통하지 않는다 | `implies(not WindowB and not pre(RequestB) and not pre(AwaitingB) and not StartBtnB, not RelayB)` | 증명됨 (1단계 귀납) |
| CHG-P6-A | 커넥터 A: 차가 충전을 요구하지 않으면 전기가 통하지 않는다 | `implies(CarA != 'Wants', not RelayA)` | 증명됨 (1단계 귀납) |
| CHG-P6-B | 커넥터 B: 차가 충전을 요구하지 않으면 전기가 통하지 않는다 | `implies(CarB != 'Wants', not RelayB)` | 증명됨 (1단계 귀납) |
| CHG-P7-A | 커넥터 A: 고장 상태가 아니고(Fault가 NoFault), 주인이 충전을 멈춘 뒤 카드를 다시 대지 않은 것이 아니고(직전 주기의 NeedTap이 참이면서 CardAge가 6001인 때가 아님), 예약을 켜 둔 채 예약 시간 밖인 것(Closed)이 아닐 때, 다른 커넥터에 직전 주기에 전기가 통하지 않았고 다른 커넥터가 같은 순간에 충전할 수 있게 된 것도 아니며(Can이 아님), 쉬는 중도 아니었고, 시작할 때 댄 카드를 새로 대어 끝낸 것(Release)이 아니고, 이번 주기에 인증된 카드가 있으며(User가 0이 아님), 차가 충전을 요구하고 정지 버튼이 눌려 있지 않을 때 시작 버튼이 눌려 있고 직전 주기에는 눌려 있지 않았으면(전원을 켠 첫 주기에는 직전에 눌려 있었던 것으로 봄), 집 전류 센서가 정상이고 집 한도에서 집의 다른 전류를 뺀 것이 6A 이상이면(10.0A보다 작게 들어온 집 한도는 20A로 본다) 태양광 모드이면서 예약 시간 밖(Window가 거짓)이면 태양광에서 남는 전기도 이미 599주기 이어서 6A 이상이었고 이번 주기에도 그럴 때(합쳐서 60초), 과전류 지속이 아닌 한 같은 주기에 전기가 통한다 | `implies(FaultA == 'NoFault' and not (pre(NeedTapA) and CardAgeA == 6001) and not ClosedA and not pre(RelayB) and not CanB and not pre(RestingA) and UserA != 0 and not ReleaseA and CarA == 'Wants' and not StopBtnA and StartBtnA and not pre(StartSeenA) and HomeOk and (HomeLimit if HomeLimit >= 100 else 200) - HomeLoad >= 60 and (not SolarOnA or WindowA or (SolarSpare >= 60 and pre(SunCount) >= 599)) and not OverTripA, RelayA)` | 증명됨 (1단계 귀납) |
| CHG-P7-B | 커넥터 B: 고장 상태가 아니고(Fault가 NoFault), 주인이 충전을 멈춘 뒤 카드를 다시 대지 않은 것이 아니고(직전 주기의 NeedTap이 참이면서 CardAge가 6001인 때가 아님), 예약을 켜 둔 채 예약 시간 밖인 것(Closed)이 아닐 때, 다른 커넥터에 직전 주기에 전기가 통하지 않았고 다른 커넥터가 같은 순간에 충전할 수 있게 된 것도 아니며(Can이 아님), 쉬는 중도 아니었고, 시작할 때 댄 카드를 새로 대어 끝낸 것(Release)이 아니고, 이번 주기에 인증된 카드가 있으며(User가 0이 아님), 차가 충전을 요구하고 정지 버튼이 눌려 있지 않을 때 시작 버튼이 눌려 있고 직전 주기에는 눌려 있지 않았으면(전원을 켠 첫 주기에는 직전에 눌려 있었던 것으로 봄), 집 전류 센서가 정상이고 집 한도에서 집의 다른 전류를 뺀 것이 6A 이상이면(10.0A보다 작게 들어온 집 한도는 20A로 본다) 태양광 모드이면서 예약 시간 밖(Window가 거짓)이면 태양광에서 남는 전기도 이미 599주기 이어서 6A 이상이었고 이번 주기에도 그럴 때(합쳐서 60초), 과전류 지속이 아닌 한 같은 주기에 전기가 통한다 | `implies(FaultB == 'NoFault' and not (pre(NeedTapB) and CardAgeB == 6001) and not ClosedB and not pre(RelayA) and not CanA and not pre(RestingB) and UserB != 0 and not ReleaseB and CarB == 'Wants' and not StopBtnB and StartBtnB and not pre(StartSeenB) and HomeOk and (HomeLimit if HomeLimit >= 100 else 200) - HomeLoad >= 60 and (not SolarOnB or WindowB or (SolarSpare >= 60 and pre(SunCount) >= 599)) and not OverTripB, RelayB)` | 증명됨 (1단계 귀납) |
| CHG-P8-A | 커넥터 A: 다른 커넥터에 우선이 걸려 있지 않거나 집 한도에서 집의 다른 전류를 뺀 것이 18A 이상이고, 누설이 감지되지 않고 온도가 90도(900) 이하이고, 예약을 켜 둔 채 예약 시간 밖인 것(Closed)이 아닐 때, 직전 주기에 전기가 통했고 차가 계속 충전을 요구하며, 집 전류 센서가 정상이고 집 한도에서 집의 다른 전류를 뺀 것이 6A 이상이면(10.0A보다 작게 들어온 집 한도는 20A로 본다), 이 커넥터가 태양광 모드이면서 예약 시간 밖(Window가 거짓)이면 태양광에서 남는 전기가 6A 이상이거나 사 온 전기를 보탠 시간(직전 주기의 Bridge)이 합쳐서 10분(6000주기)보다 적으면서 집 한도에서 집의 다른 전류를 뺀 것이 12A 이상이거나 다른 커넥터에 충전하려는 차가 없고(시작 요청이 없거나 요구하지 않음), 다른 커넥터가 태양광 모드이면서 예약 시간 밖이면 집 한도에서 집의 다른 전류를 뺀 것이 12A 이상이면서 이 커넥터는 태양광으로 제한하지 않거나 남는 전기가 12A 이상이거나 그 시간이 10분보다 적으며, 과전류 지속이 아니고 대고 있는 카드가 직전 주기에 이 커넥터에 인증되어 있던 카드가 아니면, 시작 버튼이나 정지 버튼을 누가 누르든 다른 커넥터와 관계없이 전기가 계속 통한다 | `implies((not PrioB or (HomeLimit if HomeLimit >= 100 else 200) - HomeLoad >= 180) and not LeakA and TempA <= 900 and not ClosedA and pre(RelayA) and CarA == 'Wants' and HomeOk and (HomeLimit if HomeLimit >= 100 else 200) - HomeLoad >= 60 and (not SolarOnA or WindowA or SolarSpare >= 60 or (pre(BridgeA) < 6000 and ((HomeLimit if HomeLimit >= 100 else 200) - HomeLoad >= 120 or not (RequestB and CarB == 'Wants')))) and (not SolarOnB or WindowB or ((HomeLimit if HomeLimit >= 100 else 200) - HomeLoad >= 120 and (not SolarOnA or WindowA or SolarSpare >= 120 or pre(BridgeA) < 6000))) and CardId != pre(UserA) and not OverTripA, RelayA)` | 증명됨 (2단계 귀납) |
| CHG-P8-B | 커넥터 B: 다른 커넥터에 우선이 걸려 있지 않거나 집 한도에서 집의 다른 전류를 뺀 것이 18A 이상이고, 누설이 감지되지 않고 온도가 90도(900) 이하이고, 예약을 켜 둔 채 예약 시간 밖인 것(Closed)이 아닐 때, 직전 주기에 전기가 통했고 차가 계속 충전을 요구하며, 집 전류 센서가 정상이고 집 한도에서 집의 다른 전류를 뺀 것이 6A 이상이면(10.0A보다 작게 들어온 집 한도는 20A로 본다), 이 커넥터가 태양광 모드이면서 예약 시간 밖(Window가 거짓)이면 태양광에서 남는 전기가 6A 이상이거나 사 온 전기를 보탠 시간(직전 주기의 Bridge)이 합쳐서 10분(6000주기)보다 적으면서 집 한도에서 집의 다른 전류를 뺀 것이 12A 이상이거나 다른 커넥터에 충전하려는 차가 없고(시작 요청이 없거나 요구하지 않음), 다른 커넥터가 태양광 모드이면서 예약 시간 밖이면 집 한도에서 집의 다른 전류를 뺀 것이 12A 이상이면서 이 커넥터는 태양광으로 제한하지 않거나 남는 전기가 12A 이상이거나 그 시간이 10분보다 적으며, 과전류 지속이 아니고 대고 있는 카드가 직전 주기에 이 커넥터에 인증되어 있던 카드가 아니면, 시작 버튼이나 정지 버튼을 누가 누르든 다른 커넥터와 관계없이 전기가 계속 통한다 | `implies((not PrioA or (HomeLimit if HomeLimit >= 100 else 200) - HomeLoad >= 180) and not LeakB and TempB <= 900 and not ClosedB and pre(RelayB) and CarB == 'Wants' and HomeOk and (HomeLimit if HomeLimit >= 100 else 200) - HomeLoad >= 60 and (not SolarOnB or WindowB or SolarSpare >= 60 or (pre(BridgeB) < 6000 and ((HomeLimit if HomeLimit >= 100 else 200) - HomeLoad >= 120 or not (RequestA and CarA == 'Wants')))) and (not SolarOnA or WindowA or ((HomeLimit if HomeLimit >= 100 else 200) - HomeLoad >= 120 and (not SolarOnB or WindowB or SolarSpare >= 120 or pre(BridgeB) < 6000))) and CardId != pre(UserB) and not OverTripB, RelayB)` | 증명됨 (2단계 귀납) |
| CHG-P9-A | 커넥터 A: 차가 다 찼다고 하면 같은 주기에 전기가 끊겨 있고 완료 표시가 켜져 있다 | `implies(CarA == 'Full', not RelayA and LampA == 'Done')` | 증명됨 (1단계 귀납) |
| CHG-P9-B | 커넥터 B: 차가 다 찼다고 하면 같은 주기에 전기가 끊겨 있고 완료 표시가 켜져 있다 | `implies(CarB == 'Full', not RelayB and LampB == 'Done')` | 증명됨 (1단계 귀납) |
| CHG-P10 | 두 커넥터 모두, 차에 알려 주는 전류는 0이거나 6A 이상이다. 다만 두 커넥터에 모두 전기가 통하거나 다른 커넥터가 1초 안에 붙을 차례일 때(Both)는 3A 이상이다. 전기가 통하는 커넥터에서는 온도 때문에 낮추기 전의 전류(Base)도 3A 이상이다. 전기를 붙일 차례를 기다리는 중이면(JoinLeft가 0보다 큼) 그 남은 시간은 다 찼던 차의 10분에서 남은 시간(RefillLeft)보다 짧지 않다 | `(OfferA == 0 or OfferA >= 60 or (Both and OfferA >= 30)) and (OfferB == 0 or OfferB >= 60 or (Both and OfferB >= 30)) and implies(RelayA, BaseA >= 30) and implies(RelayB, BaseB >= 30) and implies(JoinLeftA > 0, JoinLeftA >= RefillLeftA) and implies(JoinLeftB > 0, JoinLeftB >= RefillLeftB)` | 증명됨 (2단계 귀납) |
| CHG-P11-A | 커넥터 A: 완료 표시는 차가 다시 요구하거나 차를 뽑거나 시작 버튼을 누르기 전에는 사라지지 않는다 | `implies(pre(LampA) == 'Done' and CarA in {'NotReady','Full'} and not StartBtnA, LampA == 'Done')` | 증명됨 (2단계 귀납) |
| CHG-P11-B | 커넥터 B: 완료 표시는 차가 다시 요구하거나 차를 뽑거나 시작 버튼을 누르기 전에는 사라지지 않는다 | `implies(pre(LampB) == 'Done' and CarB in {'NotReady','Full'} and not StartBtnB, LampB == 'Done')` | 증명됨 (2단계 귀납) |
| CHG-P12-A | 커넥터 A: 예약을 켜 둔 채 예약 시간 밖인 것(Closed)이 아닐 때, 충전 중이던 차가 준비 안 됨으로 바뀌면 시작 버튼이 눌려 있지 않는 한 같은 주기에 전기가 끊기고, 잠겨 있으면 기다림 표시, 카드를 대어 풀렸으면 꽂힘 표시가 된다 | `implies(not ClosedA and pre(RelayA) and CarA == 'NotReady' and not StartBtnA, not RelayA and ((LockA and LampA == 'Waiting') or (not LockA and LampA == 'Plugged')))` | 증명됨 (2단계 귀납) |
| CHG-P12-B | 커넥터 B: 예약을 켜 둔 채 예약 시간 밖인 것(Closed)이 아닐 때, 충전 중이던 차가 준비 안 됨으로 바뀌면 시작 버튼이 눌려 있지 않는 한 같은 주기에 전기가 끊기고, 잠겨 있으면 기다림 표시, 카드를 대어 풀렸으면 꽂힘 표시가 된다 | `implies(not ClosedB and pre(RelayB) and CarB == 'NotReady' and not StartBtnB, not RelayB and ((LockB and LampB == 'Waiting') or (not LockB and LampB == 'Plugged')))` | 증명됨 (2단계 귀납) |
| CHG-P13-A | 커넥터 A: 예약이 꺼져 있을 때, 쉬는 중도 전기를 붙일 차례를 기다리는 중(직전 주기의 JoinLeft가 0보다 큼)도 아니고 시작 요청이 살아 있고 전기는 통하지 않아 차가 준비되기를 기다리던 중 이미 600주기(60.0초)를 기다렸고 시작 버튼이 눌려 있지 않으면, 차가 요구하더라도 전기가 통하지 않고, 잠겨 있지 않으면 기다림 표시도 끝난다 | `implies(not SchedOnA and pre(RequestA) and not pre(RelayA) and not pre(RestingA) and pre(JoinLeftA) == 0 and pre(WaitCountA) >= 600 and not StartBtnA, not RelayA and (LockA or LampA != 'Waiting'))` | 증명됨 (1단계 귀납) |
| CHG-P13-B | 커넥터 B: 예약이 꺼져 있을 때, 쉬는 중도 전기를 붙일 차례를 기다리는 중(직전 주기의 JoinLeft가 0보다 큼)도 아니고 시작 요청이 살아 있고 전기는 통하지 않아 차가 준비되기를 기다리던 중 이미 600주기(60.0초)를 기다렸고 시작 버튼이 눌려 있지 않으면, 차가 요구하더라도 전기가 통하지 않고, 잠겨 있지 않으면 기다림 표시도 끝난다 | `implies(not SchedOnB and pre(RequestB) and not pre(RelayB) and not pre(RestingB) and pre(JoinLeftB) == 0 and pre(WaitCountB) >= 600 and not StartBtnB, not RelayB and (LockB or LampB != 'Waiting'))` | 증명됨 (1단계 귀납) |
| CHG-P15-A | 커넥터 A: 예약 시간 안(Window)이 아닐 때, 직전 주기에도 이번 주기에도 시작 버튼이 눌려 있었고(전원을 켠 첫 주기에는 직전에 눌려 있었던 것으로 봄), 직전 주기에 살아 있는 시작 요청이 없었고 예약한 시각을 기다리는 중(Awaiting)도 아니었으면, 정지 버튼을 언제 눌렀다 떼었든 전기가 통하지 않는다 | `implies(not WindowA and pre(StartSeenA) and StartBtnA and not pre(RequestA) and not pre(AwaitingA), not RelayA)` | 증명됨 (1단계 귀납) |
| CHG-P15-B | 커넥터 B: 예약 시간 안(Window)이 아닐 때, 직전 주기에도 이번 주기에도 시작 버튼이 눌려 있었고(전원을 켠 첫 주기에는 직전에 눌려 있었던 것으로 봄), 직전 주기에 살아 있는 시작 요청이 없었고 예약한 시각을 기다리는 중(Awaiting)도 아니었으면, 정지 버튼을 언제 눌렀다 떼었든 전기가 통하지 않는다 | `implies(not WindowB and pre(StartSeenB) and StartBtnB and not pre(RequestB) and not pre(AwaitingB), not RelayB)` | 증명됨 (1단계 귀납) |
| CHG-P17 | 어느 커넥터에든 전기가 통하는 동안 두 차에 알려 준 전류와 집의 다른 전류를 모두 합쳐 집 한도를 넘지 않는다. 집의 다른 전류는 센서가 정상이면 이번 값, 이상하면(0~100A를 벗어남) 마지막 정상값이다(10.0A보다 작게 들어온 집 한도는 20A로 본다) | `implies(RelayA or RelayB, (HomeLoad if HomeOk else pre(LastLoad)) + OfferA + OfferB <= (HomeLimit if HomeLimit >= 100 else 200))` | 증명됨 (1단계 귀납) |
| CHG-P19-A | 커넥터 A: 집 전류 센서가 이미 600주기(60초) 동안 이상했거나 전원을 켠 뒤 정상값을 받은 적이 없고, 이번 주기에도 이상하면(0~100A를 벗어남) 전기가 통하지 않는다 | `implies((HomeLoad < 0 or HomeLoad > 1000) and pre(BadCount) >= 600, not RelayA)` | 증명됨 (1단계 귀납) |
| CHG-P19-B | 커넥터 B: 집 전류 센서가 이미 600주기(60초) 동안 이상했거나 전원을 켠 뒤 정상값을 받은 적이 없고, 이번 주기에도 이상하면(0~100A를 벗어남) 전기가 통하지 않는다 | `implies((HomeLoad < 0 or HomeLoad > 1000) and pre(BadCount) >= 600, not RelayB)` | 증명됨 (1단계 귀납) |
| CHG-P20-A | 커넥터 A: 전기가 통하고 어느 커넥터도 우선 쪽(Lead)이 아닌 동안 차에 알려 준 전류는 다음 가운데 하나이다. 온도 때문에 줄 수 있는 가장 큰 값(HeatCap)과 같다. 태양광 때문에 줄 수 있는 가장 큰 값(SunLimit)과 같거나, 둘로 나눌 때(Both) 다른 커넥터의 그 값과 같다. 자기 케이블이 버티는 값과 같다. 둘로 나눌 때(Both) 다른 케이블이 버티는 값과 같거나, 두 배 하여 집의 다른 전류와 합치면 집 한도와 같거나 0.1A만 모자란다. 둘로 나누지 않을 때 집의 다른 전류와 합치면 집 한도와 같다. 직전 주기에 자기에게 전기가 통했고 그때 내준 전류보다 0.1A 많거나, 둘로 나누지 않으면서 그때 5.9A보다 적다가 6A로 올라가는 중이다. 둘로 나눌 때 직전 주기에 다른 커넥터에 전기가 통했고 그때 그 커넥터의 온도 때문에 낮추기 전 전류(Base)보다 0.1A 많아 함께 올라가는 중이다. 집의 다른 전류는 센서가 이상하면 마지막 정상값이다(10.0A보다 작게 들어온 집 한도는 20A로 본다) | `implies(RelayA and not LeadA and not LeadB, OfferA == HeatCapA or OfferA == SunLimitA or (Both and OfferA == SunLimitB) or OfferA == CableA or (Both and (OfferA == CableB or 2 * OfferA + (HomeLoad if HomeOk else pre(LastLoad)) == (HomeLimit if HomeLimit >= 100 else 200) or 2 * OfferA + (HomeLoad if HomeOk else pre(LastLoad)) == (HomeLimit if HomeLimit >= 100 else 200) - 1)) or (not Both and OfferA + (HomeLoad if HomeOk else pre(LastLoad)) == (HomeLimit if HomeLimit >= 100 else 200)) or (pre(RelayA) and (OfferA == pre(OfferA) + 1 or (not Both and OfferA == 60 and pre(OfferA) < 59))) or (Both and pre(RelayB) and OfferA == pre(BaseB) + 1))` | 증명됨 (2단계 귀납) |
| CHG-P20-B | 커넥터 B: 전기가 통하고 어느 커넥터도 우선 쪽(Lead)이 아닌 동안 차에 알려 준 전류는 다음 가운데 하나이다. 온도 때문에 줄 수 있는 가장 큰 값(HeatCap)과 같다. 태양광 때문에 줄 수 있는 가장 큰 값(SunLimit)과 같거나, 둘로 나눌 때(Both) 다른 커넥터의 그 값과 같다. 자기 케이블이 버티는 값과 같다. 둘로 나눌 때(Both) 다른 케이블이 버티는 값과 같거나, 두 배 하여 집의 다른 전류와 합치면 집 한도와 같거나 0.1A만 모자란다. 둘로 나누지 않을 때 집의 다른 전류와 합치면 집 한도와 같다. 직전 주기에 자기에게 전기가 통했고 그때 내준 전류보다 0.1A 많거나, 둘로 나누지 않으면서 그때 5.9A보다 적다가 6A로 올라가는 중이다. 둘로 나눌 때 직전 주기에 다른 커넥터에 전기가 통했고 그때 그 커넥터의 온도 때문에 낮추기 전 전류(Base)보다 0.1A 많아 함께 올라가는 중이다. 집의 다른 전류는 센서가 이상하면 마지막 정상값이다(10.0A보다 작게 들어온 집 한도는 20A로 본다) | `implies(RelayB and not LeadB and not LeadA, OfferB == HeatCapB or OfferB == SunLimitB or (Both and OfferB == SunLimitA) or OfferB == CableB or (Both and (OfferB == CableA or 2 * OfferB + (HomeLoad if HomeOk else pre(LastLoad)) == (HomeLimit if HomeLimit >= 100 else 200) or 2 * OfferB + (HomeLoad if HomeOk else pre(LastLoad)) == (HomeLimit if HomeLimit >= 100 else 200) - 1)) or (not Both and OfferB + (HomeLoad if HomeOk else pre(LastLoad)) == (HomeLimit if HomeLimit >= 100 else 200)) or (pre(RelayB) and (OfferB == pre(OfferB) + 1 or (not Both and OfferB == 60 and pre(OfferB) < 59))) or (Both and pre(RelayA) and OfferB == pre(BaseA) + 1))` | 증명됨 (2단계 귀납) |
| CHG-P21-A | 커넥터 A: 예약을 켜 둔 채 예약 시간 밖인 것(Closed)도 태양광 모드로 24시간을 기다리기만 한 것(DayOver)도 아닐 때, 쉬는 중에는 차가 요구하든 준비 안 됨이든 대고 있는 카드가 직전 주기에 이 커넥터에 인증되어 있던 카드가 아니면, 그리고 시작 버튼이 눌리지 않았고 잠겨 있었거나 정지 버튼도 눌리지 않았으면, 같은 주기에 전기가 통하거나 기다림 표시인 채 계속 쉰다 | `implies(not ClosedA and not DayOverA and pre(RestingA) and CarA in {'Wants','NotReady'} and CardId != pre(UserA) and not StartBtnA and (pre(LockA) or not StopBtnA), RelayA or (RestingA and LampA == 'Waiting'))` | 증명됨 (2단계 귀납) |
| CHG-P21-B | 커넥터 B: 예약을 켜 둔 채 예약 시간 밖인 것(Closed)도 태양광 모드로 24시간을 기다리기만 한 것(DayOver)도 아닐 때, 쉬는 중에는 차가 요구하든 준비 안 됨이든 대고 있는 카드가 직전 주기에 이 커넥터에 인증되어 있던 카드가 아니면, 그리고 시작 버튼이 눌리지 않았고 잠겨 있었거나 정지 버튼도 눌리지 않았으면, 같은 주기에 전기가 통하거나 기다림 표시인 채 계속 쉰다 | `implies(not ClosedB and not DayOverB and pre(RestingB) and CarB in {'Wants','NotReady'} and CardId != pre(UserB) and not StartBtnB and (pre(LockB) or not StopBtnB), RelayB or (RestingB and LampB == 'Waiting'))` | 증명됨 (2단계 귀납) |
| CHG-P22-A | 커넥터 A: 고장 상태가 아니고(Fault가 NoFault), 예약을 켜 둔 채 예약 시간 밖인 것(Closed)도 태양광 모드로 24시간을 기다리기만 한 것(DayOver)도 아닐 때, 다른 커넥터에 직전 주기에 전기가 통하지 않았고 다른 커넥터가 같은 순간에 충전할 수 있게 된 것도 아니며(Can이 아님), 쉬는 중 6A 이상의 여유가 이미 99주기 이어졌고 이번 주기에도 센서가 정상이며 집 한도에서 집의 다른 전류를 뺀 것이 6A 이상이고(10.0A보다 작게 들어온 집 한도는 20A로 본다), 1시간 안의 세 번째 쉼이 아니거나 이번이 쉬기 시작한 지 5분(3000주기) 이상이며, 태양광 모드이면서 예약 시간 밖(Window가 거짓)이면 태양광에서 남는 전기도 이미 599주기 이어서 6A 이상이었고 이번 주기에도 그러며(합쳐서 60초), 차가 요구하고 정지 버튼과 시작 버튼이 눌리지 않고 카드도 대고 있지 않으면(CardId가 0), 시작 버튼을 누르지 않아도 전기가 통한다 | `implies(FaultA == 'NoFault' and not ClosedA and not DayOverA and not pre(RelayB) and not CanB and pre(RestingA) and pre(RoomCount) >= 99 and (not pre(LongRestA) or pre(RestAgeA) >= 2999) and CarA == 'Wants' and CardId == 0 and not StopBtnA and not StartBtnA and HomeOk and (HomeLimit if HomeLimit >= 100 else 200) - HomeLoad >= 60 and (not SolarOnA or WindowA or (SolarSpare >= 60 and pre(SunCount) >= 599)), RelayA)` | 증명됨 (2단계 귀납) |
| CHG-P22-B | 커넥터 B: 고장 상태가 아니고(Fault가 NoFault), 예약을 켜 둔 채 예약 시간 밖인 것(Closed)도 태양광 모드로 24시간을 기다리기만 한 것(DayOver)도 아닐 때, 다른 커넥터에 직전 주기에 전기가 통하지 않았고 다른 커넥터가 같은 순간에 충전할 수 있게 된 것도 아니며(Can이 아님), 쉬는 중 6A 이상의 여유가 이미 99주기 이어졌고 이번 주기에도 센서가 정상이며 집 한도에서 집의 다른 전류를 뺀 것이 6A 이상이고(10.0A보다 작게 들어온 집 한도는 20A로 본다), 1시간 안의 세 번째 쉼이 아니거나 이번이 쉬기 시작한 지 5분(3000주기) 이상이며, 태양광 모드이면서 예약 시간 밖(Window가 거짓)이면 태양광에서 남는 전기도 이미 599주기 이어서 6A 이상이었고 이번 주기에도 그러며(합쳐서 60초), 차가 요구하고 정지 버튼과 시작 버튼이 눌리지 않고 카드도 대고 있지 않으면(CardId가 0), 시작 버튼을 누르지 않아도 전기가 통한다 | `implies(FaultB == 'NoFault' and not ClosedB and not DayOverB and not pre(RelayA) and not CanA and pre(RestingB) and pre(RoomCount) >= 99 and (not pre(LongRestB) or pre(RestAgeB) >= 2999) and CarB == 'Wants' and CardId == 0 and not StopBtnB and not StartBtnB and HomeOk and (HomeLimit if HomeLimit >= 100 else 200) - HomeLoad >= 60 and (not SolarOnB or WindowB or (SolarSpare >= 60 and pre(SunCount) >= 599)), RelayB)` | 증명됨 (2단계 귀납) |
| CHG-P23-A | 커넥터 A: 주인이 충전을 멈춘 뒤 카드를 다시 대지 않은 것이 아니고(직전 주기의 NeedTap이 참이면서 CardAge가 6001인 때가 아님), 예약을 켜 둔 채 예약 시간 밖인 것(Closed)이 아닐 때, 쉬는 중이 아니었고 시작할 때 댄 카드를 새로 대어 끝낸 것(Release)이 아니고, 이번 주기에 인증된 카드가 있으며(User가 0이 아님) 차가 충전을 요구하고 정지 버튼이 눌려 있지 않을 때 시작 버튼이 눌려 있고 직전 주기에는 눌려 있지 않았으며(전원을 켠 첫 주기에는 직전에 눌려 있었던 것으로 봄), 집 전류 센서가 정상이고 집 한도에서 집의 다른 전류를 뺀 것이 6A보다 적으면(10.0A보다 작게 들어온 집 한도는 20A로 본다), 과전류 지속이 아닌 한 전기는 끊긴 채 기다림 표시로 쉰다 | `implies(not (pre(NeedTapA) and CardAgeA == 6001) and not ClosedA and not pre(RestingA) and UserA != 0 and not ReleaseA and CarA == 'Wants' and not StopBtnA and StartBtnA and not pre(StartSeenA) and HomeOk and (HomeLimit if HomeLimit >= 100 else 200) - HomeLoad < 60 and not OverTripA, not RelayA and RestingA and LampA == 'Waiting')` | 증명됨 (1단계 귀납) |
| CHG-P23-B | 커넥터 B: 주인이 충전을 멈춘 뒤 카드를 다시 대지 않은 것이 아니고(직전 주기의 NeedTap이 참이면서 CardAge가 6001인 때가 아님), 예약을 켜 둔 채 예약 시간 밖인 것(Closed)이 아닐 때, 쉬는 중이 아니었고 시작할 때 댄 카드를 새로 대어 끝낸 것(Release)이 아니고, 이번 주기에 인증된 카드가 있으며(User가 0이 아님) 차가 충전을 요구하고 정지 버튼이 눌려 있지 않을 때 시작 버튼이 눌려 있고 직전 주기에는 눌려 있지 않았으며(전원을 켠 첫 주기에는 직전에 눌려 있었던 것으로 봄), 집 전류 센서가 정상이고 집 한도에서 집의 다른 전류를 뺀 것이 6A보다 적으면(10.0A보다 작게 들어온 집 한도는 20A로 본다), 과전류 지속이 아닌 한 전기는 끊긴 채 기다림 표시로 쉰다 | `implies(not (pre(NeedTapB) and CardAgeB == 6001) and not ClosedB and not pre(RestingB) and UserB != 0 and not ReleaseB and CarB == 'Wants' and not StopBtnB and StartBtnB and not pre(StartSeenB) and HomeOk and (HomeLimit if HomeLimit >= 100 else 200) - HomeLoad < 60 and not OverTripB, not RelayB and RestingB and LampB == 'Waiting')` | 증명됨 (1단계 귀납) |
| CHG-P24-A | 커넥터 A: 다른 커넥터에 우선이 걸려 있지 않거나 집 한도에서 집의 다른 전류를 뺀 것이 18A 이상이고, 누설이 감지되지 않고 온도가 90도(900) 이하이고, 예약을 켜 둔 채 예약 시간 밖인 것(Closed)이 아닐 때, 직전 주기에 전기가 통했고 차가 계속 요구하는데 집 전류 센서가 이상해졌으면, 이상한 주기가 이번까지 600주기(60초) 이하이고 집 한도에서 마지막 정상값을 뺀 것이 6A 이상이면(10.0A보다 작게 들어온 집 한도는 20A로 본다), 이 커넥터가 태양광 모드이면서 예약 시간 밖(Window가 거짓)이면 태양광에서 남는 전기가 6A 이상이거나 사 온 전기를 보탠 시간(직전 주기의 Bridge)이 합쳐서 10분(6000주기)보다 적으면서 집 한도에서 집의 다른 전류를 뺀 것이 12A 이상이거나 다른 커넥터에 충전하려는 차가 없고(시작 요청이 없거나 요구하지 않음), 다른 커넥터가 태양광 모드이면서 예약 시간 밖이면 집 한도에서 마지막 정상값을 뺀 것이 12A 이상이면서 이 커넥터는 태양광으로 제한하지 않거나 남는 전기가 12A 이상이거나 그 시간이 10분보다 적으며, 과전류 지속이 아니고 대고 있는 카드가 직전 주기에 이 커넥터에 인증되어 있던 카드가 아니면 전기가 계속 통한다 | `implies((not PrioB or (HomeLimit if HomeLimit >= 100 else 200) - pre(LastLoad) >= 180) and not LeakA and TempA <= 900 and not ClosedA and pre(RelayA) and CarA == 'Wants' and not HomeOk and pre(BadCount) < 600 and (HomeLimit if HomeLimit >= 100 else 200) - pre(LastLoad) >= 60 and (not SolarOnA or WindowA or SolarSpare >= 60 or (pre(BridgeA) < 6000 and ((HomeLimit if HomeLimit >= 100 else 200) - pre(LastLoad) >= 120 or not (RequestB and CarB == 'Wants')))) and (not SolarOnB or WindowB or ((HomeLimit if HomeLimit >= 100 else 200) - pre(LastLoad) >= 120 and (not SolarOnA or WindowA or SolarSpare >= 120 or pre(BridgeA) < 6000))) and CardId != pre(UserA) and not OverTripA, RelayA)` | 증명됨 (2단계 귀납) |
| CHG-P24-B | 커넥터 B: 다른 커넥터에 우선이 걸려 있지 않거나 집 한도에서 집의 다른 전류를 뺀 것이 18A 이상이고, 누설이 감지되지 않고 온도가 90도(900) 이하이고, 예약을 켜 둔 채 예약 시간 밖인 것(Closed)이 아닐 때, 직전 주기에 전기가 통했고 차가 계속 요구하는데 집 전류 센서가 이상해졌으면, 이상한 주기가 이번까지 600주기(60초) 이하이고 집 한도에서 마지막 정상값을 뺀 것이 6A 이상이면(10.0A보다 작게 들어온 집 한도는 20A로 본다), 이 커넥터가 태양광 모드이면서 예약 시간 밖(Window가 거짓)이면 태양광에서 남는 전기가 6A 이상이거나 사 온 전기를 보탠 시간(직전 주기의 Bridge)이 합쳐서 10분(6000주기)보다 적으면서 집 한도에서 집의 다른 전류를 뺀 것이 12A 이상이거나 다른 커넥터에 충전하려는 차가 없고(시작 요청이 없거나 요구하지 않음), 다른 커넥터가 태양광 모드이면서 예약 시간 밖이면 집 한도에서 마지막 정상값을 뺀 것이 12A 이상이면서 이 커넥터는 태양광으로 제한하지 않거나 남는 전기가 12A 이상이거나 그 시간이 10분보다 적으며, 과전류 지속이 아니고 대고 있는 카드가 직전 주기에 이 커넥터에 인증되어 있던 카드가 아니면 전기가 계속 통한다 | `implies((not PrioA or (HomeLimit if HomeLimit >= 100 else 200) - pre(LastLoad) >= 180) and not LeakB and TempB <= 900 and not ClosedB and pre(RelayB) and CarB == 'Wants' and not HomeOk and pre(BadCount) < 600 and (HomeLimit if HomeLimit >= 100 else 200) - pre(LastLoad) >= 60 and (not SolarOnB or WindowB or SolarSpare >= 60 or (pre(BridgeB) < 6000 and ((HomeLimit if HomeLimit >= 100 else 200) - pre(LastLoad) >= 120 or not (RequestA and CarA == 'Wants')))) and (not SolarOnA or WindowA or ((HomeLimit if HomeLimit >= 100 else 200) - pre(LastLoad) >= 120 and (not SolarOnB or WindowB or SolarSpare >= 120 or pre(BridgeB) < 6000))) and CardId != pre(UserB) and not OverTripB, RelayB)` | 증명됨 (2단계 귀납) |
| CHG-P25 | 두 커넥터에 모두 전기가 통하고 어느 쪽에도 우선이 걸려 있지 않은 동안 두 쪽 모두 온도 때문에 정한 한계(HeatCap)와 다른 전류를 주고 있으면 두 차에 알려 준 전류가 똑같고, 언제나 두 전류 모두 두 케이블이 버티는 값을 넘지 않는다 | `implies(RelayA and RelayB and not PrioA and not PrioB, (OfferA == OfferB or OfferA == HeatCapA or OfferB == HeatCapB) and OfferA <= CableA and OfferA <= CableB and OfferB <= CableA and OfferB <= CableB)` | 증명됨 (1단계 귀납) |
| CHG-P26-A | 커넥터 A: 전기가 통하는데 다른 커넥터의 차도 시작 요청이 살아 있고 충전을 요구하고 고장 상태가 아니고 태양광을 기다리는 중도 아니며(SunOk) 이 커넥터 때문에 쉬어야 하는 것도 아니면(Yield가 거짓), 다른 커넥터가 쉰 뒤의 10초나 5분을 채우는 중(직전 주기에 쉬는 중이었고 RestDone이 아님)이 아닌 한, 다른 커넥터에도 전기가 통하거나 30초 안에(다 찼던 차가 다시 시작한 것이면 10분 안에) 붙을 차례(Queued)이고 기다림 표시가 켜져 있다 | `implies(RelayA and RequestB and CarB == 'Wants' and FaultB == 'NoFault' and SunOkB and not YieldB and (not pre(RestingB) or RestDoneB), RelayB or (QueuedB and LampB == 'Waiting'))` | 증명됨 (1단계 귀납) |
| CHG-P26-B | 커넥터 B: 전기가 통하는데 다른 커넥터의 차도 시작 요청이 살아 있고 충전을 요구하고 고장 상태가 아니고 태양광을 기다리는 중도 아니며(SunOk) 이 커넥터 때문에 쉬어야 하는 것도 아니면(Yield가 거짓), 다른 커넥터가 쉰 뒤의 10초나 5분을 채우는 중(직전 주기에 쉬는 중이었고 RestDone이 아님)이 아닌 한, 다른 커넥터에도 전기가 통하거나 30초 안에(다 찼던 차가 다시 시작한 것이면 10분 안에) 붙을 차례(Queued)이고 기다림 표시가 켜져 있다 | `implies(RelayB and RequestA and CarA == 'Wants' and FaultA == 'NoFault' and SunOkA and not YieldA and (not pre(RestingA) or RestDoneA), RelayA or (QueuedA and LampA == 'Waiting'))` | 증명됨 (1단계 귀납) |
| CHG-P27-A | 커넥터 A: 다른 커넥터가 이미 충전 중인 옆에서 이 커넥터가 1초 안에 붙을 차례이면(JoinLeft가 1 이상 10 이하) 어느 쪽에도 우선이 걸려 있지 않으면, 다른 커넥터에 내준 전류는 이미 이 커넥터에도 똑같이 주어도 집 한도와 두 케이블이 버티는 값을 넘지 않는 값이다. 집의 다른 전류는 센서가 이상하면 마지막 정상값이다(10.0A보다 작게 들어온 집 한도는 20A로 본다) | `implies(RelayB and 1 <= JoinLeftA and JoinLeftA <= 10 and not PrioA and not PrioB, (HomeLoad if HomeOk else pre(LastLoad)) + 2 * OfferB <= (HomeLimit if HomeLimit >= 100 else 200) and OfferB <= CableA and OfferB <= CableB)` | 증명됨 (1단계 귀납) |
| CHG-P27-B | 커넥터 B: 다른 커넥터가 이미 충전 중인 옆에서 이 커넥터가 1초 안에 붙을 차례이면(JoinLeft가 1 이상 10 이하) 어느 쪽에도 우선이 걸려 있지 않으면, 다른 커넥터에 내준 전류는 이미 이 커넥터에도 똑같이 주어도 집 한도와 두 케이블이 버티는 값을 넘지 않는 값이다. 집의 다른 전류는 센서가 이상하면 마지막 정상값이다(10.0A보다 작게 들어온 집 한도는 20A로 본다) | `implies(RelayA and 1 <= JoinLeftB and JoinLeftB <= 10 and not PrioA and not PrioB, (HomeLoad if HomeOk else pre(LastLoad)) + 2 * OfferA <= (HomeLimit if HomeLimit >= 100 else 200) and OfferA <= CableB and OfferA <= CableA)` | 증명됨 (1단계 귀납) |
| CHG-P28-A | 커넥터 A: 직전 주기와 이번 주기에 고장 상태가 아닐 때, 집의 여유가 모자라 쉬는 동안(직전 주기의 Resting) 시작 버튼이 새로 눌리면, 누가 눌렀든 같은 주기에 전기가 끊겨 있고 쉼이 끝나며, 잠겨 있지 않으면 기다림 표시도 끝난다 | `implies(pre(FaultA) == 'NoFault' and FaultA == 'NoFault' and pre(RestingA) and StartBtnA and not pre(StartSeenA), not RelayA and (LockA or LampA != 'Waiting') and not RestingA)` | 증명됨 (1단계 귀납) |
| CHG-P28-B | 커넥터 B: 직전 주기와 이번 주기에 고장 상태가 아닐 때, 집의 여유가 모자라 쉬는 동안(직전 주기의 Resting) 시작 버튼이 새로 눌리면, 누가 눌렀든 같은 주기에 전기가 끊겨 있고 쉼이 끝나며, 잠겨 있지 않으면 기다림 표시도 끝난다 | `implies(pre(FaultB) == 'NoFault' and FaultB == 'NoFault' and pre(RestingB) and StartBtnB and not pre(StartSeenB), not RelayB and (LockB or LampB != 'Waiting') and not RestingB)` | 증명됨 (1단계 귀납) |
| CHG-P29-A | 커넥터 A: 1시간 안의 세 번째나 그 뒤의 쉼이고(직전 주기의 LongRest) 이번 주기가 쉬기 시작한 지 5분(3000주기)이 되지 않았으면, 다른 커넥터가 충전 중이어도 전기가 통하지 않는다 | `implies(pre(RestingA) and pre(LongRestA) and pre(RestAgeA) < 2999, not RelayA)` | 증명됨 (2단계 귀납) |
| CHG-P29-B | 커넥터 B: 1시간 안의 세 번째나 그 뒤의 쉼이고(직전 주기의 LongRest) 이번 주기가 쉬기 시작한 지 5분(3000주기)이 되지 않았으면, 다른 커넥터가 충전 중이어도 전기가 통하지 않는다 | `implies(pre(RestingB) and pre(LongRestB) and pre(RestAgeB) < 2999, not RelayB)` | 증명됨 (2단계 귀납) |
| CHG-P30-A | 커넥터 A: 전기가 계속 통하는 동안 차에 알려 주는 전류는 한 주기에 0.1A(1초에 1.0A)보다 많이 늘지 않는다. 다만 6A보다 적던 것이 6A가 되는 것은 예외이다 | `implies(pre(RelayA) and RelayA, OfferA <= pre(OfferA) + 1 or OfferA == 60)` | 증명됨 (2단계 귀납) |
| CHG-P30-B | 커넥터 B: 전기가 계속 통하는 동안 차에 알려 주는 전류는 한 주기에 0.1A(1초에 1.0A)보다 많이 늘지 않는다. 다만 6A보다 적던 것이 6A가 되는 것은 예외이다 | `implies(pre(RelayB) and RelayB, OfferB <= pre(OfferB) + 1 or OfferB == 60)` | 증명됨 (2단계 귀납) |
| CHG-P31 | 두 커넥터 모두 고장 상태가 아니고, 어느 커넥터도 예약을 켜 둔 채 예약 시간 밖인 것(Closed)이 아니고 다 찼던 차의 10분(RefillLeft)이 어느 커넥터에도 남지 않았을 때, 어느 쪽에도 우선이 걸려 있지 않고, 두 커넥터가 함께 쉬다가 여유가 이미 99주기 이어졌고, 저마다 1시간 안의 세 번째 쉼이 아니거나 이번이 쉬기 시작한 지 5분(3000주기) 이상이며, 두 커넥터 모두 태양광 모드가 꺼져 있거나 예약 시간 안(Window)이며, 두 차가 요구하고 어느 버튼도 눌리지 않았고 카드도 대고 있지 않으며(CardId가 0) 센서가 정상이며 집 한도에서 집의 다른 전류를 뺀 것이 12A 이상이면(10.0A보다 작게 들어온 집 한도는 20A로 본다) 같은 주기에 A에 전기가 통하고 B는 전기가 통하지 않은 채 10초(100주기) 뒤에 붙을 차례가 된다 | `implies(FaultA == 'NoFault' and FaultB == 'NoFault' and not ClosedA and not ClosedB and RefillLeftA == 0 and RefillLeftB == 0 and pre(RestingA) and pre(RestingB) and pre(RoomCount) >= 99 and (not pre(LongRestA) or pre(RestAgeA) >= 2999) and (not pre(LongRestB) or pre(RestAgeB) >= 2999) and CarA == 'Wants' and CarB == 'Wants' and CardId == 0 and not StopBtnA and not StopBtnB and not StartBtnA and not StartBtnB and HomeOk and (HomeLimit if HomeLimit >= 100 else 200) - HomeLoad >= 120 and (not SolarOnA or WindowA) and (not SolarOnB or WindowB) and not PrioA and not PrioB, RelayA and not RelayB and JoinLeftB == 100)` | 증명됨 (2단계 귀납) |
| CHG-P35 | 두 커넥터 모두 고장 상태도 뜨거운 상태(Hot)도 아니고, 어느 커넥터도 예약을 켜 둔 채 예약 시간 밖인 것(Closed)이 아니고 다 찼던 차의 10분(RefillLeft)이 어느 커넥터에도 남지 않았을 때, 어느 쪽에도 우선이 걸려 있지 않고, 두 커넥터가 함께 쉬다가 여유가 이미 99주기 이어졌고, 저마다 1시간 안의 세 번째 쉼이 아니거나 이번이 쉬기 시작한 지 5분(3000주기) 이상이며, 두 커넥터 모두 태양광 모드가 꺼져 있거나 예약 시간 안(Window)이며, 두 차가 요구하고 어느 버튼도 눌리지 않았고 카드도 대고 있지 않으며(CardId가 0) 센서가 정상이며 집 한도에서 집의 다른 전류를 뺀 것이 6A 이상 12A 미만이면(10.0A보다 작게 들어온 집 한도는 20A로 본다) 같은 주기에 두 커넥터에 모두 전기가 통하고 두 차에 알려 준 전류가 같다 | `implies(FaultA == 'NoFault' and FaultB == 'NoFault' and not HotA and not HotB and not ClosedA and not ClosedB and RefillLeftA == 0 and RefillLeftB == 0 and pre(RestingA) and pre(RestingB) and pre(RoomCount) >= 99 and (not pre(LongRestA) or pre(RestAgeA) >= 2999) and (not pre(LongRestB) or pre(RestAgeB) >= 2999) and CarA == 'Wants' and CarB == 'Wants' and CardId == 0 and not StopBtnA and not StopBtnB and not StartBtnA and not StartBtnB and HomeOk and (HomeLimit if HomeLimit >= 100 else 200) - HomeLoad >= 60 and (not SolarOnA or WindowA) and (not SolarOnB or WindowB) and (HomeLimit if HomeLimit >= 100 else 200) - HomeLoad < 120 and not PrioA and not PrioB, RelayA and RelayB and OfferA == OfferB)` | 증명됨 (2단계 귀납) |
| CHG-P32-A | 커넥터 A: 다른 커넥터가 이미 충전 중이고 계속 충전할 수 있으며(Can), 이 커넥터가 붙을 차례까지 한 주기 남았고(직전 주기의 JoinLeft가 1) 이번 주기에도 충전할 수 있으면(Can), 같은 주기에 전기가 통한다 | `implies(pre(RelayB) and CanB and CanA and pre(JoinLeftA) == 1, RelayA)` | 증명됨 (1단계 귀납) |
| CHG-P32-B | 커넥터 B: 다른 커넥터가 이미 충전 중이고 계속 충전할 수 있으며(Can), 이 커넥터가 붙을 차례까지 한 주기 남았고(직전 주기의 JoinLeft가 1) 이번 주기에도 충전할 수 있으면(Can), 같은 주기에 전기가 통한다 | `implies(pre(RelayA) and CanA and CanB and pre(JoinLeftB) == 1, RelayB)` | 증명됨 (1단계 귀납) |
| CHG-P34 | 다 찼던 차의 10분(RefillLeft)이 어느 커넥터에도 남지 않았을 때, 두 커넥터 모두 전기가 통하지 않고 쉬는 중도 아니다가 두 시작 버튼이 같은 주기에 눌려(StartPress) 둘 다 충전할 수 있게 되면(Can) A에는 바로 전기가 통하고 B는 30초(300주기) 뒤에 붙을 차례가 된다 | `implies(RefillLeftA == 0 and RefillLeftB == 0 and not pre(RelayA) and not pre(RelayB) and CanA and CanB and StartPressA and StartPressB and not pre(RestingA) and not pre(RestingB), RelayA and not RelayB and JoinLeftB == 300)` | 증명됨 (1단계 귀납) |
| CHG-P33 | 다 찼던 차의 10분(RefillLeft)이 어느 커넥터에도 남지 않았을 때, 두 커넥터 모두 전기가 통하지 않다가 같은 주기에 충전할 수 있게 되면(Can) A에는 바로 전기가 통하고, B에는 쉬는 중이 아니던 두 커넥터의 시작 버튼이 같은 주기에 눌린 것(StartPress)도 아니고 집의 여유가 12A 이상인 것도 아닐 때만 바로 통한다 | `implies(RefillLeftA == 0 and RefillLeftB == 0 and not pre(RelayA) and not pre(RelayB) and CanA and CanB, RelayA and iff(RelayB, Room < 120 and not (StartPressA and StartPressB and not pre(RestingA) and not pre(RestingB))))` | 증명됨 (1단계 귀납) |
| CHG-P36-A | 커넥터 A: 예약을 켜 두었는데 지금 시각이 시작 시각부터 끝 시각 바로 앞까지(끝이 시작보다 작으면 자정을 넘김, 둘이 같으면 그런 시각 없음)가 아니고 이 커넥터에 우선이 걸려 있지 않으면 전기가 통하지 않고 차에 알려 주는 전류도 0이다 | `implies(SchedOnA and not ((Clock >= SchedStartA and Clock < SchedEndA) if SchedStartA <= SchedEndA else (Clock >= SchedStartA or Clock < SchedEndA)) and not PrioA, not RelayA and OfferA == 0)` | 증명됨 (1단계 귀납) |
| CHG-P36-B | 커넥터 B: 예약을 켜 두었는데 지금 시각이 시작 시각부터 끝 시각 바로 앞까지(끝이 시작보다 작으면 자정을 넘김, 둘이 같으면 그런 시각 없음)가 아니고 이 커넥터에 우선이 걸려 있지 않으면 전기가 통하지 않고 차에 알려 주는 전류도 0이다 | `implies(SchedOnB and not ((Clock >= SchedStartB and Clock < SchedEndB) if SchedStartB <= SchedEndB else (Clock >= SchedStartB or Clock < SchedEndB)) and not PrioB, not RelayB and OfferB == 0)` | 증명됨 (1단계 귀납) |
| CHG-P37-A | 커넥터 A: 고장 상태가 아니고(Fault가 NoFault), 예약을 켜 두었고 지금 시각이 시작 시각부터 끝 시각 바로 앞까지(끝이 시작보다 작으면 자정을 넘김, 둘이 같으면 그런 시각 없음)이며, 차가 충전을 요구하고 예약을 건너뛰는 중(Skip)이 아니고 쉬는 중도 아니었으며, 카드가 이 커넥터에만 인증되어 있고(User가 0이 아니고 다른 커넥터의 User와 다름) 집 전류 센서가 정상이고 집 한도에서 집의 다른 전류를 뺀 것이 6A 이상이고(10.0A보다 작게 들어온 집 한도는 20A로 본다), 다른 커넥터에 직전 주기에 전기가 통하지 않았고 같은 순간에 충전할 수 있게 된 것도 아니면(Can이 아님), 시작 버튼과 관계없이 같은 주기에 전기가 통한다 | `implies(FaultA == 'NoFault' and SchedOnA and ((Clock >= SchedStartA and Clock < SchedEndA) if SchedStartA <= SchedEndA else (Clock >= SchedStartA or Clock < SchedEndA)) and CarA == 'Wants' and not SkipA and UserA != 0 and UserA != UserB and not pre(RestingA) and HomeOk and (HomeLimit if HomeLimit >= 100 else 200) - HomeLoad >= 60 and not pre(RelayB) and not CanB, RelayA)` | 증명됨 (1단계 귀납) |
| CHG-P37-B | 커넥터 B: 고장 상태가 아니고(Fault가 NoFault), 예약을 켜 두었고 지금 시각이 시작 시각부터 끝 시각 바로 앞까지(끝이 시작보다 작으면 자정을 넘김, 둘이 같으면 그런 시각 없음)이며, 차가 충전을 요구하고 예약을 건너뛰는 중(Skip)이 아니고 쉬는 중도 아니었으며, 카드가 이 커넥터에만 인증되어 있고(User가 0이 아니고 다른 커넥터의 User와 다름) 집 전류 센서가 정상이고 집 한도에서 집의 다른 전류를 뺀 것이 6A 이상이고(10.0A보다 작게 들어온 집 한도는 20A로 본다), 다른 커넥터에 직전 주기에 전기가 통하지 않았고 같은 순간에 충전할 수 있게 된 것도 아니면(Can이 아님), 시작 버튼과 관계없이 같은 주기에 전기가 통한다 | `implies(FaultB == 'NoFault' and SchedOnB and ((Clock >= SchedStartB and Clock < SchedEndB) if SchedStartB <= SchedEndB else (Clock >= SchedStartB or Clock < SchedEndB)) and CarB == 'Wants' and not SkipB and UserB != 0 and UserB != UserA and not pre(RestingB) and HomeOk and (HomeLimit if HomeLimit >= 100 else 200) - HomeLoad >= 60 and not pre(RelayA) and not CanA, RelayB)` | 증명됨 (1단계 귀납) |
| CHG-P38-A | 커넥터 A: 예약 시간 안(Window)이고 예약을 건너뛰는 중(Skip)이 아니며 카드가 이 커넥터에만 인증되어 있고(User가 0이 아니고 다른 커넥터의 User와 다름) 차가 충전을 요구하면, 전기가 통하거나, 기다림 표시인 채 전기를 붙일 차례를 기다리거나(Queued) 쉰다(Resting) | `implies(WindowA and not SkipA and UserA != 0 and UserA != UserB and CarA == 'Wants', RelayA or ((QueuedA or RestingA) and LampA == 'Waiting'))` | 증명됨 (1단계 귀납) |
| CHG-P38-B | 커넥터 B: 예약 시간 안(Window)이고 예약을 건너뛰는 중(Skip)이 아니며 카드가 이 커넥터에만 인증되어 있고(User가 0이 아니고 다른 커넥터의 User와 다름) 차가 충전을 요구하면, 전기가 통하거나, 기다림 표시인 채 전기를 붙일 차례를 기다리거나(Queued) 쉰다(Resting) | `implies(WindowB and not SkipB and UserB != 0 and UserB != UserA and CarB == 'Wants', RelayB or ((QueuedB or RestingB) and LampB == 'Waiting'))` | 증명됨 (1단계 귀납) |
| CHG-P39-A | 커넥터 A: 예약 시간 안(Window)에서 차가 충전을 요구하는데, 전기를 붙일 차례를 기다리는 것(Queued)도 아니면서 쉬고 있으면(Resting), 고장 상태이거나, 집의 여유가 6A보다 적거나, 여유가 이어진 지 10초(100주기)가 되지 않았거나, 1시간 안의 세 번째나 그 뒤의 쉼이면서 쉬기 시작한 지 5분(3000주기)이 되지 않았거나, 태양광 모드이거나 우선이 걸린 옆 차에 비켜 주는 것(Yield)이다 | `implies(WindowA and CarA == 'Wants' and RestingA and not QueuedA, FaultA != 'NoFault' or YieldA or not RoomOk or RoomCount < 100 or (LongRestA and RestAgeA < 3000))` | 증명됨 (1단계 귀납) |
| CHG-P39-B | 커넥터 B: 예약 시간 안(Window)에서 차가 충전을 요구하는데, 전기를 붙일 차례를 기다리는 것(Queued)도 아니면서 쉬고 있으면(Resting), 고장 상태이거나, 집의 여유가 6A보다 적거나, 여유가 이어진 지 10초(100주기)가 되지 않았거나, 1시간 안의 세 번째나 그 뒤의 쉼이면서 쉬기 시작한 지 5분(3000주기)이 되지 않았거나, 태양광 모드이거나 우선이 걸린 옆 차에 비켜 주는 것(Yield)이다 | `implies(WindowB and CarB == 'Wants' and RestingB and not QueuedB, FaultB != 'NoFault' or YieldB or not RoomOk or RoomCount < 100 or (LongRestB and RestAgeB < 3000))` | 증명됨 (1단계 귀납) |
| CHG-P40-A | 커넥터 A: 예약이 켜져 있고 시작 시각과 끝 시각이 다르며 예약을 건너뛰는 중(Skip)이 아니고, 걸어 둔 상태(Armed)이고 차가 준비 안 됨이거나 요구하고 있으며 완료 기록(Finished)이 없고 전기가 통하지 않으면 기다림 표시가 켜져 있다 | `implies(SchedOnA and SchedStartA != SchedEndA and not SkipA and ArmedA and CarA in {'NotReady','Wants'} and not FinishedA and not RelayA, LampA == 'Waiting')` | 증명됨 (1단계 귀납) |
| CHG-P40-B | 커넥터 B: 예약이 켜져 있고 시작 시각과 끝 시각이 다르며 예약을 건너뛰는 중(Skip)이 아니고, 걸어 둔 상태(Armed)이고 차가 준비 안 됨이거나 요구하고 있으며 완료 기록(Finished)이 없고 전기가 통하지 않으면 기다림 표시가 켜져 있다 | `implies(SchedOnB and SchedStartB != SchedEndB and not SkipB and ArmedB and CarB in {'NotReady','Wants'} and not FinishedB and not RelayB, LampB == 'Waiting')` | 증명됨 (1단계 귀납) |
| CHG-P41-A | 커넥터 A: 예약을 건너뛰는 중(Skip)에는 살아 있는 시작 요청이 없다. 또 직전 주기에 예약을 건너뛰는 중(Skip)이었고 예약이 켜져 있으며 차가 꽂혀 있고 예약 시작 시각과 끝 시각이 직전 주기와 같으면, 이번 주기에 시작 버튼을 새로 누르지 않는 한(직전 주기부터 계속 누르고 있던 것은 새로 누른 것이 아님) 전기가 통하지 않는다 | `not (SkipA and RequestA) and implies(pre(SkipA) and SchedOnA and SchedStartA == pre(SchedStartA) and SchedEndA == pre(SchedEndA) and CarA != 'NoCar' and (not StartBtnA or pre(StartSeenA)), not RelayA)` | 증명됨 (2단계 귀납) |
| CHG-P41-B | 커넥터 B: 예약을 건너뛰는 중(Skip)에는 살아 있는 시작 요청이 없다. 또 직전 주기에 예약을 건너뛰는 중(Skip)이었고 예약이 켜져 있으며 차가 꽂혀 있고 예약 시작 시각과 끝 시각이 직전 주기와 같으면, 이번 주기에 시작 버튼을 새로 누르지 않는 한(직전 주기부터 계속 누르고 있던 것은 새로 누른 것이 아님) 전기가 통하지 않는다 | `not (SkipB and RequestB) and implies(pre(SkipB) and SchedOnB and SchedStartB == pre(SchedStartB) and SchedEndB == pre(SchedEndB) and CarB != 'NoCar' and (not StartBtnB or pre(StartSeenB)), not RelayB)` | 증명됨 (2단계 귀납) |
| CHG-P42-A | 커넥터 A: 정지 버튼이 눌려 있고, 직전 주기에 잠겨 있지도 지금 시작 요청으로 전기가 통한 적도 없었고(Began이 거짓) 이번 주기에 고장 상태도 아니거나, 직전 주기에 인증되어 있던 카드를 대고 있으면 같은 주기에 예약도 건너뛰는 중(Skip)이 된다 | `implies(StopBtnA and ((not pre(LockA) and not pre(BeganA) and FaultA == 'NoFault') or (pre(UserA) != 0 and CardId == pre(UserA))), SkipA)` | 증명됨 (1단계 귀납) |
| CHG-P42-B | 커넥터 B: 정지 버튼이 눌려 있고, 직전 주기에 잠겨 있지도 지금 시작 요청으로 전기가 통한 적도 없었고(Began이 거짓) 이번 주기에 고장 상태도 아니거나, 직전 주기에 인증되어 있던 카드를 대고 있으면 같은 주기에 예약도 건너뛰는 중(Skip)이 된다 | `implies(StopBtnB and ((not pre(LockB) and not pre(BeganB) and FaultB == 'NoFault') or (pre(UserB) != 0 and CardId == pre(UserB))), SkipB)` | 증명됨 (1단계 귀납) |
| CHG-P43-A | 커넥터 A: 두 커넥터에 모두 전기가 통하던 중, 차가 직전 주기에 내준 전류와 차가 마지막으로 지킨 전류(직전 주기의 Obeyed) 어느 쪽보다도 1.0A 넘게 많이 쓰고, 두 차가 실제로 쓰는 전류와 집의 다른 전류(센서가 이상하면 마지막 정상값)를 합쳐 집 한도를 넘으면(10.0A보다 작게 들어온 집 한도는 20A로 본다), 같은 주기에 전기가 끊긴다 | `implies(pre(RelayA) and pre(RelayB) and MeasA > max(pre(ObeyedA), pre(OfferA)) + 10 and (HomeLoad if HomeOk else pre(LastLoad)) + MeasA + MeasB > (HomeLimit if HomeLimit >= 100 else 200), not RelayA)` | 증명됨 (1단계 귀납) |
| CHG-P43-B | 커넥터 B: 두 커넥터에 모두 전기가 통하던 중, 차가 직전 주기에 내준 전류와 차가 마지막으로 지킨 전류(직전 주기의 Obeyed) 어느 쪽보다도 1.0A 넘게 많이 쓰고, 두 차가 실제로 쓰는 전류와 집의 다른 전류(센서가 이상하면 마지막 정상값)를 합쳐 집 한도를 넘으면(10.0A보다 작게 들어온 집 한도는 20A로 본다), 같은 주기에 전기가 끊긴다 | `implies(pre(RelayB) and pre(RelayA) and MeasB > max(pre(ObeyedB), pre(OfferB)) + 10 and (HomeLoad if HomeOk else pre(LastLoad)) + MeasA + MeasB > (HomeLimit if HomeLimit >= 100 else 200), not RelayB)` | 증명됨 (1단계 귀납) |
| CHG-P44-A | 커넥터 A: 직전 주기에 전기가 통했고 다른 커넥터가 넘겨 써서 집 한도를 넘겨(Surge) 끊긴 주기에도 이 커넥터에 전기가 통하고 이번 주기에 새로 뜨거워진 것이 아니면(직전 주기의 Hot이 거짓이고 이번 주기의 Hot이 참인 때가 아님), 차에 알려 주는 전류는 케이블이 버티는 값이나 집의 여유(Room)나 태양광 때문에 줄 수 있는 가장 큰 값(SunLimit) 때문이 아닌 한 직전 주기보다 낮아지지 않는다 | `implies(pre(RelayA) and SurgeB and RelayA and (pre(HotA) or not HotA), OfferA >= min(min(pre(OfferA), CableA), min(Room, SunLimitA)))` | 증명됨 (2단계 귀납) |
| CHG-P44-B | 커넥터 B: 직전 주기에 전기가 통했고 다른 커넥터가 넘겨 써서 집 한도를 넘겨(Surge) 끊긴 주기에도 이 커넥터에 전기가 통하고 이번 주기에 새로 뜨거워진 것이 아니면(직전 주기의 Hot이 거짓이고 이번 주기의 Hot이 참인 때가 아님), 차에 알려 주는 전류는 케이블이 버티는 값이나 집의 여유(Room)나 태양광 때문에 줄 수 있는 가장 큰 값(SunLimit) 때문이 아닌 한 직전 주기보다 낮아지지 않는다 | `implies(pre(RelayB) and SurgeA and RelayB and (pre(HotB) or not HotB), OfferB >= min(min(pre(OfferB), CableB), min(Room, SunLimitB)))` | 증명됨 (2단계 귀납) |
| CHG-P45-A | 커넥터 A: 다 찼던 차(WasFull)가 다른 커넥터가 충전 중일 때 새로 시작을 받아 둘 다 충전할 수 있으면(Can), 다른 커넥터에는 전기가 계속 통하고 이 커넥터는 전기가 통하지 않은 채 10분(6000주기) 뒤에 붙을 차례가 된다 | `implies(not pre(RequestA) and WasFullA and pre(RelayB) and pre(JoinLeftA) == 0 and not pre(RelayA) and CanA and CanB, not RelayA and JoinLeftA == 6000 and RelayB)` | 증명됨 (1단계 귀납) |
| CHG-P45-B | 커넥터 B: 다 찼던 차(WasFull)가 다른 커넥터가 충전 중일 때 새로 시작을 받아 둘 다 충전할 수 있으면(Can), 다른 커넥터에는 전기가 계속 통하고 이 커넥터는 전기가 통하지 않은 채 10분(6000주기) 뒤에 붙을 차례가 된다 | `implies(not pre(RequestB) and WasFullB and pre(RelayA) and pre(JoinLeftB) == 0 and not pre(RelayB) and CanA and CanB, not RelayB and JoinLeftB == 6000 and RelayA)` | 증명됨 (1단계 귀납) |
| CHG-P46-A | 커넥터 A: 다른 커넥터에 우선이 걸려 있지 않거나 집 한도에서 집의 다른 전류를 뺀 것이 18A 이상이고, 누설이 감지되지 않고 온도가 90도(900) 이하이고, 예약을 켜 둔 채 예약 시간 밖인 것(Closed)이 아닐 때, 두 커넥터에 모두 전기가 통하던 중 차가 내준 전류를 넘겨 써도, 두 차가 실제로 쓰는 전류와 집의 다른 전류를 합쳐 집 한도를 넘지 않고(10.0A보다 작게 들어온 집 한도는 20A로 본다) 넘겨 쓴 것이 아직 5초(50주기)를 넘기지 않았으면(직전 주기의 OverCount가 50보다 작음), 집 전류 센서가 정상이고 집 한도에서 집의 다른 전류를 뺀 것이 6A 이상이고, 이 커넥터가 태양광 모드이면서 예약 시간 밖(Window가 거짓)이면 태양광에서 남는 전기가 6A 이상이거나 사 온 전기를 보탠 시간(직전 주기의 Bridge)이 합쳐서 10분(6000주기)보다 적으면서 집 한도에서 집의 다른 전류를 뺀 것이 12A 이상이거나 다른 커넥터에 충전하려는 차가 없고(시작 요청이 없거나 요구하지 않음), 다른 커넥터가 태양광 모드이면서 예약 시간 밖이면 집 한도에서 집의 다른 전류를 뺀 것이 12A 이상이면서 이 커넥터는 태양광으로 제한하지 않거나 남는 전기가 12A 이상이거나 그 시간이 10분보다 적으며, 차가 계속 요구하며 대고 있는 카드가 직전 주기에 이 커넥터에 인증되어 있던 카드가 아니면 전기가 계속 통한다 | `implies((not PrioB or (HomeLimit if HomeLimit >= 100 else 200) - HomeLoad >= 180) and not LeakA and TempA <= 900 and not ClosedA and pre(RelayA) and pre(RelayB) and HomeOk and HomeLoad + MeasA + MeasB <= (HomeLimit if HomeLimit >= 100 else 200) and pre(OverCountA) < 50 and (HomeLimit if HomeLimit >= 100 else 200) - HomeLoad >= 60 and (not SolarOnA or WindowA or SolarSpare >= 60 or (pre(BridgeA) < 6000 and ((HomeLimit if HomeLimit >= 100 else 200) - HomeLoad >= 120 or not (RequestB and CarB == 'Wants')))) and (not SolarOnB or WindowB or ((HomeLimit if HomeLimit >= 100 else 200) - HomeLoad >= 120 and (not SolarOnA or WindowA or SolarSpare >= 120 or pre(BridgeA) < 6000))) and CarA == 'Wants' and CardId != pre(UserA), RelayA)` | 증명됨 (2단계 귀납) |
| CHG-P46-B | 커넥터 B: 다른 커넥터에 우선이 걸려 있지 않거나 집 한도에서 집의 다른 전류를 뺀 것이 18A 이상이고, 누설이 감지되지 않고 온도가 90도(900) 이하이고, 예약을 켜 둔 채 예약 시간 밖인 것(Closed)이 아닐 때, 두 커넥터에 모두 전기가 통하던 중 차가 내준 전류를 넘겨 써도, 두 차가 실제로 쓰는 전류와 집의 다른 전류를 합쳐 집 한도를 넘지 않고(10.0A보다 작게 들어온 집 한도는 20A로 본다) 넘겨 쓴 것이 아직 5초(50주기)를 넘기지 않았으면(직전 주기의 OverCount가 50보다 작음), 집 전류 센서가 정상이고 집 한도에서 집의 다른 전류를 뺀 것이 6A 이상이고, 이 커넥터가 태양광 모드이면서 예약 시간 밖(Window가 거짓)이면 태양광에서 남는 전기가 6A 이상이거나 사 온 전기를 보탠 시간(직전 주기의 Bridge)이 합쳐서 10분(6000주기)보다 적으면서 집 한도에서 집의 다른 전류를 뺀 것이 12A 이상이거나 다른 커넥터에 충전하려는 차가 없고(시작 요청이 없거나 요구하지 않음), 다른 커넥터가 태양광 모드이면서 예약 시간 밖이면 집 한도에서 집의 다른 전류를 뺀 것이 12A 이상이면서 이 커넥터는 태양광으로 제한하지 않거나 남는 전기가 12A 이상이거나 그 시간이 10분보다 적으며, 차가 계속 요구하며 대고 있는 카드가 직전 주기에 이 커넥터에 인증되어 있던 카드가 아니면 전기가 계속 통한다 | `implies((not PrioA or (HomeLimit if HomeLimit >= 100 else 200) - HomeLoad >= 180) and not LeakB and TempB <= 900 and not ClosedB and pre(RelayA) and pre(RelayB) and HomeOk and HomeLoad + MeasA + MeasB <= (HomeLimit if HomeLimit >= 100 else 200) and pre(OverCountB) < 50 and (HomeLimit if HomeLimit >= 100 else 200) - HomeLoad >= 60 and (not SolarOnB or WindowB or SolarSpare >= 60 or (pre(BridgeB) < 6000 and ((HomeLimit if HomeLimit >= 100 else 200) - HomeLoad >= 120 or not (RequestA and CarA == 'Wants')))) and (not SolarOnA or WindowA or ((HomeLimit if HomeLimit >= 100 else 200) - HomeLoad >= 120 and (not SolarOnB or WindowB or SolarSpare >= 120 or pre(BridgeB) < 6000))) and CarB == 'Wants' and CardId != pre(UserB), RelayB)` | 증명됨 (2단계 귀납) |
| CHG-P47-A | 커넥터 A: 전기가 통하는 동안에는 등록된 카드(1에서 50까지)가 인증되어 있다 | `implies(RelayA, 1 <= UserA and UserA <= 50)` | 증명됨 (1단계 귀납) |
| CHG-P47-B | 커넥터 B: 전기가 통하는 동안에는 등록된 카드(1에서 50까지)가 인증되어 있다 | `implies(RelayB, 1 <= UserB and UserB <= 50)` | 증명됨 (1단계 귀납) |
| CHG-P48-A | 커넥터 A: 인증되어 있는 카드가 바뀌면, 없음(0)이 되었거나 이번 주기에 리더에 대고 있는 등록된 카드(1에서 50까지)로 바뀐 것이다 | `implies(UserA != pre(UserA) and UserA != 0, UserA == CardId and CardId <= 50)` | 증명됨 (1단계 귀납) |
| CHG-P48-B | 커넥터 B: 인증되어 있는 카드가 바뀌면, 없음(0)이 되었거나 이번 주기에 리더에 대고 있는 등록된 카드(1에서 50까지)로 바뀐 것이다 | `implies(UserB != pre(UserB) and UserB != 0, UserB == CardId and CardId <= 50)` | 증명됨 (1단계 귀납) |
| CHG-P49-A | 커넥터 A: 전기가 통하지 않던 커넥터에 전기가 통하기 시작하면, 직전 주기에 이미 카드가 인증되어 있었거나 이번 주기에 등록된 카드를 대고 있다 | `implies(RelayA and not pre(RelayA), pre(UserA) != 0 or (1 <= CardId and CardId <= 50))` | 증명됨 (1단계 귀납) |
| CHG-P49-B | 커넥터 B: 전기가 통하지 않던 커넥터에 전기가 통하기 시작하면, 직전 주기에 이미 카드가 인증되어 있었거나 이번 주기에 등록된 카드를 대고 있다 | `implies(RelayB and not pre(RelayB), pre(UserB) != 0 or (1 <= CardId and CardId <= 50))` | 증명됨 (1단계 귀납) |
| CHG-P50-A | 커넥터 A: 카드를 마지막으로 댄 뒤 10분(6000주기)이 지났고, 직전 주기에 살아 있는 시작 요청도 잠금도 없었고 시작 버튼까지 눌러 걸어 둔 것(Armed)도 아니었으며, 리더에 카드가 없으면(CardId가 0), 예약이 켜져 있어도 인증된 카드가 없고 시작 버튼을 눌러도 전기가 통하지 않는다 | `implies(pre(CardAgeA) >= 6000 and not pre(RequestA) and not pre(LockA) and not pre(ArmedA) and CardId == 0, UserA == 0 and not RelayA)` | 증명됨 (1단계 귀납) |
| CHG-P50-B | 커넥터 B: 카드를 마지막으로 댄 뒤 10분(6000주기)이 지났고, 직전 주기에 살아 있는 시작 요청도 잠금도 없었고 시작 버튼까지 눌러 걸어 둔 것(Armed)도 아니었으며, 리더에 카드가 없으면(CardId가 0), 예약이 켜져 있어도 인증된 카드가 없고 시작 버튼을 눌러도 전기가 통하지 않는다 | `implies(pre(CardAgeB) >= 6000 and not pre(RequestB) and not pre(LockB) and not pre(ArmedB) and CardId == 0, UserB == 0 and not RelayB)` | 증명됨 (1단계 귀납) |
| CHG-P51-A | 커넥터 A: 전기가 통하는 동안에는 커넥터가 잠겨 있다 | `implies(RelayA, LockA)` | 증명됨 (1단계 귀납) |
| CHG-P51-B | 커넥터 B: 전기가 통하는 동안에는 커넥터가 잠겨 있다 | `implies(RelayB, LockB)` | 증명됨 (1단계 귀납) |
| CHG-P52-A | 커넥터 A: 직전 주기에 잠겨 있었고 이번 주기에 고장 상태가 아니면(Fault가 NoFault), 직전 주기에 인증되어 있던 카드를 대고 있거나 차가 없지 않은 한 계속 잠겨 있고 인증된 카드도 바뀌지 않는다 | `implies(pre(LockA) and FaultA == 'NoFault' and CardId != pre(UserA) and CarA != 'NoCar', LockA and UserA == pre(UserA))` | 증명됨 (1단계 귀납) |
| CHG-P52-B | 커넥터 B: 직전 주기에 잠겨 있었고 이번 주기에 고장 상태가 아니면(Fault가 NoFault), 직전 주기에 인증되어 있던 카드를 대고 있거나 차가 없지 않은 한 계속 잠겨 있고 인증된 카드도 바뀌지 않는다 | `implies(pre(LockB) and FaultB == 'NoFault' and CardId != pre(UserB) and CarB != 'NoCar', LockB and UserB == pre(UserB))` | 증명됨 (1단계 귀납) |
| CHG-P53-A | 커넥터 A: 잠겨 있는 동안 표시등은 충전 중이나 기다림이다. 다 찬 때(완료 기록 Finished가 참)만 완료이다 | `implies(LockA, (LampA == 'Done' if FinishedA else LampA in {'Charging','Waiting'}))` | 증명됨 (1단계 귀납) |
| CHG-P53-B | 커넥터 B: 잠겨 있는 동안 표시등은 충전 중이나 기다림이다. 다 찬 때(완료 기록 Finished가 참)만 완료이다 | `implies(LockB, (LampB == 'Done' if FinishedB else LampB in {'Charging','Waiting'}))` | 증명됨 (1단계 귀납) |
| CHG-P54-A | 커넥터 A: 직전 주기에 잠겨 있었고, 직전 주기에 리더에 없던 카드로서 인증되어 있던 카드를 이번 주기에 대면, 같은 주기에 전기가 끊기고 잠금이 풀린다 | `implies(pre(LockA) and (pre(UserA) != 0 and CardId == pre(UserA)) and CardId != pre(CardSeen), not RelayA and not LockA)` | 증명됨 (1단계 귀납) |
| CHG-P54-B | 커넥터 B: 직전 주기에 잠겨 있었고, 직전 주기에 리더에 없던 카드로서 인증되어 있던 카드를 이번 주기에 대면, 같은 주기에 전기가 끊기고 잠금이 풀린다 | `implies(pre(LockB) and (pre(UserB) != 0 and CardId == pre(UserB)) and CardId != pre(CardSeen), not RelayB and not LockB)` | 증명됨 (1단계 귀납) |
| CHG-P55 | 어느 커넥터든 잠겨 있거나 시작 요청이 살아 있으면 두 커넥터의 인증된 카드(User)가 서로 다르고, 그 커넥터의 User는 0이 아니다 | `implies(LockA or RequestA or LockB or RequestB, UserA != UserB) and implies(LockA or RequestA, UserA != 0) and implies(LockB or RequestB, UserB != 0)` | 증명됨 (1단계 귀납) |
| CHG-P56-A | 커넥터 A: 고장 상태가 아니고(Fault가 NoFault), 예약한 시각을 기다리는 중(직전 주기의 Awaiting)에 예약이 꺼지고 차가 요구하며, 어느 버튼도 눌리지 않고 카드를 대고 있지 않으며(CardId가 0) 인증된 카드가 이번 주기에도 남아 있고(User가 0이 아님), 집 전류 센서가 정상이고 집 한도에서 집의 다른 전류를 뺀 것이 6A 이상이고(10.0A보다 작게 들어온 집 한도는 20A로 본다), 태양광 모드이면서 예약 시간 밖(Window가 거짓)이면 태양광에서 남는 전기도 이미 599주기 이어서 6A 이상이었고 이번 주기에도 그러며(합쳐서 60초), 다른 커넥터에 직전 주기에 전기가 통하지 않았고 같은 순간에 충전할 수 있게 된 것도 아니면(Can이 아님), 같은 주기에 전기가 통한다 | `implies(FaultA == 'NoFault' and pre(AwaitingA) and not SchedOnA and CarA == 'Wants' and CardId == 0 and UserA != 0 and not StartBtnA and not StopBtnA and not StartBtnB and not StopBtnB and HomeOk and (HomeLimit if HomeLimit >= 100 else 200) - HomeLoad >= 60 and (not SolarOnA or WindowA or (SolarSpare >= 60 and pre(SunCount) >= 599)) and not pre(RelayB) and not CanB, RelayA)` | 증명됨 (2단계 귀납) |
| CHG-P56-B | 커넥터 B: 고장 상태가 아니고(Fault가 NoFault), 예약한 시각을 기다리는 중(직전 주기의 Awaiting)에 예약이 꺼지고 차가 요구하며, 어느 버튼도 눌리지 않고 카드를 대고 있지 않으며(CardId가 0) 인증된 카드가 이번 주기에도 남아 있고(User가 0이 아님), 집 전류 센서가 정상이고 집 한도에서 집의 다른 전류를 뺀 것이 6A 이상이고(10.0A보다 작게 들어온 집 한도는 20A로 본다), 태양광 모드이면서 예약 시간 밖(Window가 거짓)이면 태양광에서 남는 전기도 이미 599주기 이어서 6A 이상이었고 이번 주기에도 그러며(합쳐서 60초), 다른 커넥터에 직전 주기에 전기가 통하지 않았고 같은 순간에 충전할 수 있게 된 것도 아니면(Can이 아님), 같은 주기에 전기가 통한다 | `implies(FaultB == 'NoFault' and pre(AwaitingB) and not SchedOnB and CarB == 'Wants' and CardId == 0 and UserB != 0 and not StartBtnA and not StopBtnA and not StartBtnB and not StopBtnB and HomeOk and (HomeLimit if HomeLimit >= 100 else 200) - HomeLoad >= 60 and (not SolarOnB or WindowB or (SolarSpare >= 60 and pre(SunCount) >= 599)) and not pre(RelayA) and not CanA, RelayB)` | 증명됨 (2단계 귀납) |
| CHG-P57 | 직전 주기에 카드 하나가 두 커넥터에 함께 인증되어 있었고(두 User가 0이 아니면서 같음) 두 커넥터 모두 잠겨 있지도 시작 요청이 살아 있지도 않았고, 이번 주기에 한쪽이라도 차가 없고 리더에 카드가 없으면(CardId가 0), 두 커넥터에 모두 인증된 카드가 없다 | `implies(pre(UserA) == pre(UserB) and pre(UserA) != 0 and not pre(LockA) and not pre(LockB) and not pre(RequestA) and not pre(RequestB) and (CarA == 'NoCar' or CarB == 'NoCar') and CardId == 0, UserA == 0 and UserB == 0)` | 증명됨 (1단계 귀납) |
| CHG-P58-A | 커넥터 A: 직전 주기에 걸어 두었거나 충전을 시작한 상태(Armed)였고 카드가 이 커넥터에만 인증되어 있었으며, 차가 꽂혀 있고 태양광 모드로 24시간을 기다리기만 한 것(DayOver)이 아니며 리더에 카드가 없으면(CardId가 0), 예약이 켜져 있든 아니든, 카드를 댄 지 얼마나 지났든 인증된 카드가 그대로이다 | `implies(pre(ArmedA) and pre(UserA) != 0 and pre(UserA) != pre(UserB) and CarA != 'NoCar' and not DayOverA and CardId == 0, UserA == pre(UserA))` | 증명됨 (1단계 귀납) |
| CHG-P58-B | 커넥터 B: 직전 주기에 걸어 두었거나 충전을 시작한 상태(Armed)였고 카드가 이 커넥터에만 인증되어 있었으며, 차가 꽂혀 있고 태양광 모드로 24시간을 기다리기만 한 것(DayOver)이 아니며 리더에 카드가 없으면(CardId가 0), 예약이 켜져 있든 아니든, 카드를 댄 지 얼마나 지났든 인증된 카드가 그대로이다 | `implies(pre(ArmedB) and pre(UserB) != 0 and pre(UserB) != pre(UserA) and CarB != 'NoCar' and not DayOverB and CardId == 0, UserB == pre(UserB))` | 증명됨 (1단계 귀납) |
| CHG-P59-A | 커넥터 A: 카드 하나가 두 커넥터에 함께 인증되어 있고(두 User가 0이 아니면서 같음) 두 커넥터 모두 잠겨 있지도 시작 요청이 살아 있지도 않았는데, 카드를 댄 지 10분이 지나지 않았고 이번 주기에 이 커넥터가 예약 시간 안이 되었고(직전 주기에는 아니었음) 다른 커넥터는 예약 시간 안이 아니며, 예약을 건너뛰는 중이 아니고, 두 차가 요구하고, 어느 버튼도 눌리지 않았고 리더에 카드가 없으면(CardId가 0), 카드가 이 커넥터의 것으로 정해지고 전기가 통하거나 기다림 표시가 켜진다 | `implies(pre(UserA) == pre(UserB) and pre(UserA) != 0 and not pre(LockA) and not pre(LockB) and not pre(RequestA) and not pre(RequestB) and pre(CardAgeA) < 6000 and pre(CardAgeB) < 6000 and WindowA and not pre(WindowA) and not WindowB and not SkipA and CarA == 'Wants' and CarB == 'Wants' and not StartBtnA and not StopBtnA and not StartBtnB and not StopBtnB and CardId == 0, UserA == pre(UserA) and UserB == 0 and (RelayA or LampA == 'Waiting'))` | 증명됨 (1단계 귀납) |
| CHG-P59-B | 커넥터 B: 카드 하나가 두 커넥터에 함께 인증되어 있고(두 User가 0이 아니면서 같음) 두 커넥터 모두 잠겨 있지도 시작 요청이 살아 있지도 않았는데, 카드를 댄 지 10분이 지나지 않았고 이번 주기에 이 커넥터가 예약 시간 안이 되었고(직전 주기에는 아니었음) 다른 커넥터는 예약 시간 안이 아니며, 예약을 건너뛰는 중이 아니고, 두 차가 요구하고, 어느 버튼도 눌리지 않았고 리더에 카드가 없으면(CardId가 0), 카드가 이 커넥터의 것으로 정해지고 전기가 통하거나 기다림 표시가 켜진다 | `implies(pre(UserB) == pre(UserA) and pre(UserB) != 0 and not pre(LockB) and not pre(LockA) and not pre(RequestB) and not pre(RequestA) and pre(CardAgeB) < 6000 and pre(CardAgeA) < 6000 and WindowB and not pre(WindowB) and not WindowA and not SkipB and CarB == 'Wants' and CarA == 'Wants' and not StartBtnB and not StopBtnB and not StartBtnA and not StopBtnA and CardId == 0, UserB == pre(UserB) and UserA == 0 and (RelayB or LampB == 'Waiting'))` | 증명됨 (1단계 귀납) |
| CHG-P60-A | 커넥터 A: 차가 없으면 같은 주기에 전기가 끊겨 있고 잠금이 풀려 있으며 인증된 카드가 없고 표시등이 꺼져 있다 | `implies(CarA == 'NoCar', not RelayA and not LockA and UserA == 0 and LampA == 'Off')` | 증명됨 (1단계 귀납) |
| CHG-P60-B | 커넥터 B: 차가 없으면 같은 주기에 전기가 끊겨 있고 잠금이 풀려 있으며 인증된 카드가 없고 표시등이 꺼져 있다 | `implies(CarB == 'NoCar', not RelayB and not LockB and UserB == 0 and LampB == 'Off')` | 증명됨 (1단계 귀납) |
| CHG-P61-A | 커넥터 A: 직전 주기에 잠겨 있었고 카드가 이 커넥터에만 인증되어 있었으며(User가 0이 아니고 다른 커넥터의 User와 다름) 차가 꽂혀 있으면, 리더에 어떤 카드를 대든(시작한 카드를 새로 대어 잠금이 풀려도) 인증된 카드가 그대로이고, 다음 날 예약에 쓸 수 있게 걸어 둔 상태(Armed)이다 | `implies(pre(LockA) and pre(UserA) != 0 and pre(UserA) != pre(UserB) and CarA != 'NoCar', UserA == pre(UserA) and ArmedA)` | 증명됨 (1단계 귀납) |
| CHG-P61-B | 커넥터 B: 직전 주기에 잠겨 있었고 카드가 이 커넥터에만 인증되어 있었으며(User가 0이 아니고 다른 커넥터의 User와 다름) 차가 꽂혀 있으면, 리더에 어떤 카드를 대든(시작한 카드를 새로 대어 잠금이 풀려도) 인증된 카드가 그대로이고, 다음 날 예약에 쓸 수 있게 걸어 둔 상태(Armed)이다 | `implies(pre(LockB) and pre(UserB) != 0 and pre(UserB) != pre(UserA) and CarB != 'NoCar', UserB == pre(UserB) and ArmedB)` | 증명됨 (1단계 귀납) |
| CHG-P62-A | 커넥터 A: 누설이 감지되었거나 온도가 90도(900)를 넘는 동안에는 전기가 끊겨 있고 차에 알려 주는 전류도 0이며 고장 표시가 켜져 있다 | `implies(LeakA or TempA > 900, not RelayA and OfferA == 0 and FaultA != 'NoFault')` | 증명됨 (1단계 귀납) |
| CHG-P62-B | 커넥터 B: 누설이 감지되었거나 온도가 90도(900)를 넘는 동안에는 전기가 끊겨 있고 차에 알려 주는 전류도 0이며 고장 표시가 켜져 있다 | `implies(LeakB or TempB > 900, not RelayB and OfferB == 0 and FaultB != 'NoFault')` | 증명됨 (1단계 귀납) |
| CHG-P63-A | 커넥터 A: 고장 표시가 켜져 있는 동안에는 전기가 끊겨 있고 잠금이 풀려 있다 | `implies(FaultA != 'NoFault', not RelayA and not LockA)` | 증명됨 (1단계 귀납) |
| CHG-P63-B | 커넥터 B: 고장 표시가 켜져 있는 동안에는 전기가 끊겨 있고 잠금이 풀려 있다 | `implies(FaultB != 'NoFault', not RelayB and not LockB)` | 증명됨 (1단계 귀납) |
| CHG-P64-A | 커넥터 A: 직전 주기에 사람의 리셋을 기다리고 있었으면(NeedReset), 이번 주기에 리셋 버튼이 눌려 있고 직전 주기에는 눌려 있지 않았던 때가 아닌 한 계속 리셋을 기다리며 고장 표시가 켜져 있고 전기가 통하지 않는다 | `implies(pre(NeedResetA) and not (ResetBtn and not pre(ResetSeen)), NeedResetA and FaultA != 'NoFault' and not RelayA)` | 증명됨 (3단계 귀납) |
| CHG-P64-B | 커넥터 B: 직전 주기에 사람의 리셋을 기다리고 있었으면(NeedReset), 이번 주기에 리셋 버튼이 눌려 있고 직전 주기에는 눌려 있지 않았던 때가 아닌 한 계속 리셋을 기다리며 고장 표시가 켜져 있고 전기가 통하지 않는다 | `implies(pre(NeedResetB) and not (ResetBtn and not pre(ResetSeen)), NeedResetB and FaultB != 'NoFault' and not RelayB)` | 증명됨 (3단계 귀납) |
| CHG-P65-A | 커넥터 A: 지금 꽂힌 차를 충전하는 중에 이미 두 번 고장이 났고(직전 주기의 FaultCount가 2 이상) 직전 주기에 전기가 통했으며 차가 꽂혀 있는데 누설이 감지되거나 온도가 90도(900)를 넘으면, 같은 주기에 사람의 리셋을 기다리게 된다 | `implies(pre(FaultCountA) >= 2 and pre(RelayA) and CarA != 'NoCar' and (LeakA or TempA > 900), NeedResetA)` | 증명됨 (2단계 귀납) |
| CHG-P65-B | 커넥터 B: 지금 꽂힌 차를 충전하는 중에 이미 두 번 고장이 났고(직전 주기의 FaultCount가 2 이상) 직전 주기에 전기가 통했으며 차가 꽂혀 있는데 누설이 감지되거나 온도가 90도(900)를 넘으면, 같은 주기에 사람의 리셋을 기다리게 된다 | `implies(pre(FaultCountB) >= 2 and pre(RelayB) and CarB != 'NoCar' and (LeakB or TempB > 900), NeedResetB)` | 증명됨 (2단계 귀납) |
| CHG-P66-A | 커넥터 A: 고장 표시가 켜져 있고 사람의 리셋을 기다리는 중이 아니며 누설이 없고 온도가 90도(900) 이하이고 1분이 다 지났으면(직전 주기의 FaultLeft가 1 이하) 같은 주기에 고장 표시가 꺼진다 | `implies(pre(FaultA) != 'NoFault' and not pre(NeedResetA) and not LeakA and TempA <= 900 and pre(FaultLeftA) <= 1, FaultA == 'NoFault')` | 증명됨 (2단계 귀납) |
| CHG-P66-B | 커넥터 B: 고장 표시가 켜져 있고 사람의 리셋을 기다리는 중이 아니며 누설이 없고 온도가 90도(900) 이하이고 1분이 다 지났으면(직전 주기의 FaultLeft가 1 이하) 같은 주기에 고장 표시가 꺼진다 | `implies(pre(FaultB) != 'NoFault' and not pre(NeedResetB) and not LeakB and TempB <= 900 and pre(FaultLeftB) <= 1, FaultB == 'NoFault')` | 증명됨 (2단계 귀납) |
| CHG-P67-A | 커넥터 A: 누설이나 과열로 끊긴 충전의 시작 요청은 남는다. 직전 주기에 전기가 통했고 이번 주기에 누설이 감지되었거나 온도가 90도(900)를 넘었어도, 차가 계속 요구하고 예약을 켜 둔 채 예약 시간 밖인 것(Closed)도 과전류 지속도 아니며 대고 있는 카드가 직전 주기에 이 커넥터에 인증되어 있던 카드가 아니면, 이 커넥터는 쉬는 중(Resting)이 되고 기다림 표시가 켜진다 | `implies(pre(RelayA) and (LeakA or TempA > 900) and CarA == 'Wants' and not ClosedA and not OverTripA and CardId != pre(UserA), RestingA and LampA == 'Waiting')` | 증명됨 (2단계 귀납) |
| CHG-P67-B | 커넥터 B: 누설이나 과열로 끊긴 충전의 시작 요청은 남는다. 직전 주기에 전기가 통했고 이번 주기에 누설이 감지되었거나 온도가 90도(900)를 넘었어도, 차가 계속 요구하고 예약을 켜 둔 채 예약 시간 밖인 것(Closed)도 과전류 지속도 아니며 대고 있는 카드가 직전 주기에 이 커넥터에 인증되어 있던 카드가 아니면, 이 커넥터는 쉬는 중(Resting)이 되고 기다림 표시가 켜진다 | `implies(pre(RelayB) and (LeakB or TempB > 900) and CarB == 'Wants' and not ClosedB and not OverTripB and CardId != pre(UserB), RestingB and LampB == 'Waiting')` | 증명됨 (2단계 귀납) |
| CHG-P68-A | 커넥터 A: 전기가 계속 통하는 동안 새로 뜨거워지면(이번 주기에 온도가 80도(800)를 넘고 직전 주기의 Hot은 거짓) 차에 알려 주는 전류가 직전 주기의 절반과 6A 가운데 큰 값 이하이고, 뜨거운 채로 있는 동안에는(직전 주기와 이번 주기의 Hot이 모두 참) 온도 때문에 정한 한계(HeatCap)가 바뀌지 않으며 알려 주는 전류가 그 한계 이하이다 | `implies(pre(RelayA) and RelayA and TempA > 800 and not pre(HotA), OfferA <= max(pre(OfferA) // 2, 60)) and implies(pre(RelayA) and RelayA and pre(HotA) and HotA, HeatCapA == pre(HeatCapA) and OfferA <= HeatCapA)` | 증명됨 (1단계 귀납) |
| CHG-P68-B | 커넥터 B: 전기가 계속 통하는 동안 새로 뜨거워지면(이번 주기에 온도가 80도(800)를 넘고 직전 주기의 Hot은 거짓) 차에 알려 주는 전류가 직전 주기의 절반과 6A 가운데 큰 값 이하이고, 뜨거운 채로 있는 동안에는(직전 주기와 이번 주기의 Hot이 모두 참) 온도 때문에 정한 한계(HeatCap)가 바뀌지 않으며 알려 주는 전류가 그 한계 이하이다 | `implies(pre(RelayB) and RelayB and TempB > 800 and not pre(HotB), OfferB <= max(pre(OfferB) // 2, 60)) and implies(pre(RelayB) and RelayB and pre(HotB) and HotB, HeatCapB == pre(HeatCapB) and OfferB <= HeatCapB)` | 증명됨 (1단계 귀납) |
| CHG-P69-A | 커넥터 A: 두 커넥터에 전기가 계속 통하는 동안 다른 커넥터가 뜨거워도(이번 주기의 Hot이 참), 이 커넥터가 뜨겁지 않고 직전 주기에도 이번 주기에도 어느 쪽에도 우선이 걸려 있지 않으면 차에 알려 주는 전류는 두 케이블이 버티는 값이나 집의 여유(Room)의 절반이나 두 커넥터의 태양광 한계(SunLimit) 때문이 아닌 한 직전 주기보다 낮아지지 않는다 | `implies(pre(RelayA) and pre(RelayB) and RelayA and RelayB and HotB and not HotA and not PrioA and not PrioB and not pre(PrioA) and not pre(PrioB), OfferA >= min(min(pre(OfferA), min(CableA, CableB)), min(Room // 2, min(SunLimitA, SunLimitB))))` | 증명됨 (2단계 귀납) |
| CHG-P69-B | 커넥터 B: 두 커넥터에 전기가 계속 통하는 동안 다른 커넥터가 뜨거워도(이번 주기의 Hot이 참), 이 커넥터가 뜨겁지 않고 직전 주기에도 이번 주기에도 어느 쪽에도 우선이 걸려 있지 않으면 차에 알려 주는 전류는 두 케이블이 버티는 값이나 집의 여유(Room)의 절반이나 두 커넥터의 태양광 한계(SunLimit) 때문이 아닌 한 직전 주기보다 낮아지지 않는다 | `implies(pre(RelayA) and pre(RelayB) and RelayA and RelayB and HotA and not HotB and not PrioA and not PrioB and not pre(PrioA) and not pre(PrioB), OfferB >= min(min(pre(OfferB), min(CableA, CableB)), min(Room // 2, min(SunLimitA, SunLimitB))))` | 증명됨 (2단계 귀납) |
| CHG-P70-A | 커넥터 A: 주인이 충전을 멈춘 뒤이고(직전 주기의 NeedTap) 카드를 다시 댄 적이 없거나 다시 댄 지 10분이 지났고(직전 주기의 CardAge가 6000 이상) 리더에 카드가 없으면(CardId가 0), 시작 버튼을 눌러도 전기가 통하지 않는다. 다만 예약한 시각을 기다리던 중(직전 주기의 Awaiting)이었을 때, 예약 시간 안이면서 직전 주기에 예약을 건너뛰는 중(Skip)이 아니었거나 예약 시각이 바뀐 때는 따지지 않는다 | `implies(pre(NeedTapA) and pre(CardAgeA) >= 6000 and CardId == 0 and not pre(AwaitingA) and (not WindowA or (pre(SkipA) and SchedStartA == pre(SchedStartA) and SchedEndA == pre(SchedEndA))), not RelayA)` | 증명됨 (2단계 귀납) |
| CHG-P70-B | 커넥터 B: 주인이 충전을 멈춘 뒤이고(직전 주기의 NeedTap) 카드를 다시 댄 적이 없거나 다시 댄 지 10분이 지났고(직전 주기의 CardAge가 6000 이상) 리더에 카드가 없으면(CardId가 0), 시작 버튼을 눌러도 전기가 통하지 않는다. 다만 예약한 시각을 기다리던 중(직전 주기의 Awaiting)이었을 때, 예약 시간 안이면서 직전 주기에 예약을 건너뛰는 중(Skip)이 아니었거나 예약 시각이 바뀐 때는 따지지 않는다 | `implies(pre(NeedTapB) and pre(CardAgeB) >= 6000 and CardId == 0 and not pre(AwaitingB) and (not WindowB or (pre(SkipB) and SchedStartB == pre(SchedStartB) and SchedEndB == pre(SchedEndB))), not RelayB)` | 증명됨 (2단계 귀납) |
| CHG-P71-A | 커넥터 A: 직전 주기에 전기가 통했고 직전 주기에 인증되어 있던 카드를 대고 있으며, 그 카드를 이번 주기에 새로 댔거나 정지 버튼이 눌려 있고 차가 꽂혀 있으면, 카드를 다시 대야 시작할 수 있는 상태가 된다(NeedTap이 참이고 CardAge가 6001) | `implies(pre(RelayA) and CardId == pre(UserA) and (CardId != pre(CardSeen) or StopBtnA) and CarA != 'NoCar', NeedTapA and CardAgeA == 6001)` | 증명됨 (2단계 귀납) |
| CHG-P71-B | 커넥터 B: 직전 주기에 전기가 통했고 직전 주기에 인증되어 있던 카드를 대고 있으며, 그 카드를 이번 주기에 새로 댔거나 정지 버튼이 눌려 있고 차가 꽂혀 있으면, 카드를 다시 대야 시작할 수 있는 상태가 된다(NeedTap이 참이고 CardAge가 6001) | `implies(pre(RelayB) and CardId == pre(UserB) and (CardId != pre(CardSeen) or StopBtnB) and CarB != 'NoCar', NeedTapB and CardAgeB == 6001)` | 증명됨 (2단계 귀납) |
| CHG-P73-A | 커넥터 A: 고장 상태인 동안에는 버튼으로 충전이 취소되지 않는다. 직전 주기에 시작 요청이 살아 있었고 쉬는 중이었으며(Resting) 이번 주기에 고장 상태이면(Fault가 NoFault가 아님), 차가 꽂혀 있고 다 차지 않았으며 예약을 켜 둔 채 예약 시간 밖인 것(Closed)도 태양광 모드로 24시간을 기다리기만 한 것(DayOver)도 아니고 대고 있는 카드가 직전 주기에 이 커넥터에 인증되어 있던 카드가 아닌 한, 시작 버튼이나 정지 버튼을 누가 어떻게 누르든 계속 쉬는 중이고 기다림 표시가 켜져 있다 | `implies(pre(RequestA) and pre(RestingA) and FaultA != 'NoFault' and CarA in {'NotReady','Wants'} and not ClosedA and not DayOverA and CardId != pre(UserA), RestingA and LampA == 'Waiting')` | 증명됨 (2단계 귀납) |
| CHG-P73-B | 커넥터 B: 고장 상태인 동안에는 버튼으로 충전이 취소되지 않는다. 직전 주기에 시작 요청이 살아 있었고 쉬는 중이었으며(Resting) 이번 주기에 고장 상태이면(Fault가 NoFault가 아님), 차가 꽂혀 있고 다 차지 않았으며 예약을 켜 둔 채 예약 시간 밖인 것(Closed)도 태양광 모드로 24시간을 기다리기만 한 것(DayOver)도 아니고 대고 있는 카드가 직전 주기에 이 커넥터에 인증되어 있던 카드가 아닌 한, 시작 버튼이나 정지 버튼을 누가 어떻게 누르든 계속 쉬는 중이고 기다림 표시가 켜져 있다 | `implies(pre(RequestB) and pre(RestingB) and FaultB != 'NoFault' and CarB in {'NotReady','Wants'} and not ClosedB and not DayOverB and CardId != pre(UserB), RestingB and LampB == 'Waiting')` | 증명됨 (2단계 귀납) |
| CHG-P76-A | 커넥터 A: 시작 요청이 살아 있지 않으면 그 시작 요청으로 충전했다는 기억(Began)도 없다 | `implies(BeganA, RequestA)` | 증명됨 (1단계 귀납) |
| CHG-P76-B | 커넥터 B: 시작 요청이 살아 있지 않으면 그 시작 요청으로 충전했다는 기억(Began)도 없다 | `implies(BeganB, RequestB)` | 증명됨 (1단계 귀납) |
| CHG-P74-A | 커넥터 A: 사람의 리셋을 기다리는 동안(직전 주기와 이번 주기의 NeedReset이 참) 살아 있는 시작 요청이 없는 채 예약 시간 안이 되거나(시작 시각이 되었든 예약을 켰든), 예약 시간 안에서 이미 예약을 건너뛰는 중(Skip)이었으면, 시작 버튼이 눌려 있지 않는 한 예약을 건너뛰는 중이다 | `implies(pre(NeedResetA) and NeedResetA and WindowA and not StartBtnA and ((not pre(WindowA) and not pre(RequestA)) or (pre(WindowA) and pre(SkipA))), SkipA)` | 증명됨 (1단계 귀납) |
| CHG-P74-B | 커넥터 B: 사람의 리셋을 기다리는 동안(직전 주기와 이번 주기의 NeedReset이 참) 살아 있는 시작 요청이 없는 채 예약 시간 안이 되거나(시작 시각이 되었든 예약을 켰든), 예약 시간 안에서 이미 예약을 건너뛰는 중(Skip)이었으면, 시작 버튼이 눌려 있지 않는 한 예약을 건너뛰는 중이다 | `implies(pre(NeedResetB) and NeedResetB and WindowB and not StartBtnB and ((not pre(WindowB) and not pre(RequestB)) or (pre(WindowB) and pre(SkipB))), SkipB)` | 증명됨 (1단계 귀납) |
| CHG-P75-A | 커넥터 A: 차가 없으면, 직전 주기에 사람의 리셋을 기다리고 있지 않은 한 고장 횟수(FaultCount)가 0이다. 또 직전 주기에 전기가 통하지 않았으면 고장 횟수가 늘지 않는다 | `implies(CarA == 'NoCar' and not pre(NeedResetA), FaultCountA == 0) and implies(not pre(RelayA), FaultCountA <= pre(FaultCountA))` | 증명됨 (1단계 귀납) |
| CHG-P75-B | 커넥터 B: 차가 없으면, 직전 주기에 사람의 리셋을 기다리고 있지 않은 한 고장 횟수(FaultCount)가 0이다. 또 직전 주기에 전기가 통하지 않았으면 고장 횟수가 늘지 않는다 | `implies(CarB == 'NoCar' and not pre(NeedResetB), FaultCountB == 0) and implies(not pre(RelayB), FaultCountB <= pre(FaultCountB))` | 증명됨 (1단계 귀납) |
| CHG-P72-A | 커넥터 A: 고장 표시가 켜져 있는 것은 사람의 리셋을 기다리는 중(NeedReset)이거나 원인이 없어진 뒤의 1분이 남은 때(FaultLeft가 0보다 큼)와 정확히 같고, 사람의 리셋을 기다리는 것은 고장 횟수(FaultCount)가 3인 때와 정확히 같다 | `iff(FaultA != 'NoFault', NeedResetA or FaultLeftA > 0) and iff(NeedResetA, FaultCountA == 3)` | 증명됨 (1단계 귀납) |
| CHG-P72-B | 커넥터 B: 고장 표시가 켜져 있는 것은 사람의 리셋을 기다리는 중(NeedReset)이거나 원인이 없어진 뒤의 1분이 남은 때(FaultLeft가 0보다 큼)와 정확히 같고, 사람의 리셋을 기다리는 것은 고장 횟수(FaultCount)가 3인 때와 정확히 같다 | `iff(FaultB != 'NoFault', NeedResetB or FaultLeftB > 0) and iff(NeedResetB, FaultCountB == 3)` | 증명됨 (1단계 귀납) |
| CHG-P77-A | 커넥터 A: 태양광 모드이면서 예약 시간 밖(Window가 거짓)이고 우선이 걸려 있지 않으면 차에 알려 주는 전류는 태양광에서 남는 전기와 6A 가운데 큰 값을 넘지 않는다 | `implies(SolarOnA and not WindowA and not PrioA, OfferA <= max(SolarSpare, 60))` | 증명됨 (1단계 귀납) |
| CHG-P77-B | 커넥터 B: 태양광 모드이면서 예약 시간 밖(Window가 거짓)이고 우선이 걸려 있지 않으면 차에 알려 주는 전류는 태양광에서 남는 전기와 6A 가운데 큰 값을 넘지 않는다 | `implies(SolarOnB and not WindowB and not PrioB, OfferB <= max(SolarSpare, 60))` | 증명됨 (1단계 귀납) |
| CHG-P78-A | 커넥터 A: 태양광 모드이면서 예약 시간 밖(Window가 거짓)이고 우선이 걸려 있지 않은 커넥터에 전기가 통하는데, 알려 준 전류(다른 커넥터도 태양광 모드이면서 예약 시간 밖이고 우선이 걸려 있지 않으면 두 전류를 합친 값)가 태양광에서 남는 전기보다 많으면, 사 온 전기를 보탠 시간(Bridge)이 직전 주기보다 1 늘었고 6000(10분) 이하이다 | `implies(RelayA and SolarOnA and not WindowA and not PrioA and OfferA + (OfferB if SolarOnB and not WindowB and not PrioB else 0) > SolarSpare, BridgeA == pre(BridgeA) + 1 and BridgeA <= 6000)` | 증명됨 (1단계 귀납) |
| CHG-P78-B | 커넥터 B: 태양광 모드이면서 예약 시간 밖(Window가 거짓)이고 우선이 걸려 있지 않은 커넥터에 전기가 통하는데, 알려 준 전류(다른 커넥터도 태양광 모드이면서 예약 시간 밖이고 우선이 걸려 있지 않으면 두 전류를 합친 값)가 태양광에서 남는 전기보다 많으면, 사 온 전기를 보탠 시간(Bridge)이 직전 주기보다 1 늘었고 6000(10분) 이하이다 | `implies(RelayB and SolarOnB and not WindowB and not PrioB and OfferB + (OfferA if SolarOnA and not WindowA and not PrioA else 0) > SolarSpare, BridgeB == pre(BridgeB) + 1 and BridgeB <= 6000)` | 증명됨 (1단계 귀납) |
| CHG-P79-A | 커넥터 A: 태양광 모드이면서 예약 시간 밖(Window가 거짓)이고 우선이 걸려 있지 않으며 태양광에서 남는 전기가 6A보다 적으면, 직전 주기에 전기가 통하지 않았거나 이미 합쳐서 10분(6000주기) 동안 사 온 전기를 보탠 뒤이면(직전 주기의 Bridge가 6000 이상) 전기가 통하지 않는다 | `implies(SolarOnA and not WindowA and not PrioA and SolarSpare < 60 and (not pre(RelayA) or pre(BridgeA) >= 6000), not RelayA)` | 증명됨 (1단계 귀납) |
| CHG-P79-B | 커넥터 B: 태양광 모드이면서 예약 시간 밖(Window가 거짓)이고 우선이 걸려 있지 않으며 태양광에서 남는 전기가 6A보다 적으면, 직전 주기에 전기가 통하지 않았거나 이미 합쳐서 10분(6000주기) 동안 사 온 전기를 보탠 뒤이면(직전 주기의 Bridge가 6000 이상) 전기가 통하지 않는다 | `implies(SolarOnB and not WindowB and not PrioB and SolarSpare < 60 and (not pre(RelayB) or pre(BridgeB) >= 6000), not RelayB)` | 증명됨 (1단계 귀납) |
| CHG-P80-A | 커넥터 A: 쉬던 중(직전 주기의 Resting)이고 태양광 모드이면서 예약 시간 밖(Window가 거짓)이고 우선이 걸려 있지 않으면, 직전 주기까지 태양광에서 남는 전기가 6A 이상으로 599주기 이어지지 않은 한 전기가 통하지 않는다 | `implies(pre(RestingA) and SolarOnA and not WindowA and not PrioA and pre(SunCount) < 599, not RelayA)` | 증명됨 (2단계 귀납) |
| CHG-P80-B | 커넥터 B: 쉬던 중(직전 주기의 Resting)이고 태양광 모드이면서 예약 시간 밖(Window가 거짓)이고 우선이 걸려 있지 않으면, 직전 주기까지 태양광에서 남는 전기가 6A 이상으로 599주기 이어지지 않은 한 전기가 통하지 않는다 | `implies(pre(RestingB) and SolarOnB and not WindowB and not PrioB and pre(SunCount) < 599, not RelayB)` | 증명됨 (2단계 귀납) |
| CHG-P81-A | 커넥터 A: 예약 시간 안이고(Window) 전기가 새로 통했고(직전 주기에는 통하지 않음) 다른 커넥터와 나눠 쓰지 않으면(Both가 아님), 온도 때문에 낮추기 전의 전류(Base)는 케이블이 버티는 값과 집 한도에서 집의 다른 전류를 뺀 값 가운데 작은 값이다(10.0A보다 작게 들어온 집 한도는 20A로, 센서가 이상하면 집의 다른 전류는 마지막 정상값으로 본다) | `implies(WindowA and RelayA and not pre(RelayA) and not Both, BaseA == min(CableA, (HomeLimit if HomeLimit >= 100 else 200) - (HomeLoad if HomeOk else pre(LastLoad))))` | 증명됨 (1단계 귀납) |
| CHG-P81-B | 커넥터 B: 예약 시간 안이고(Window) 전기가 새로 통했고(직전 주기에는 통하지 않음) 다른 커넥터와 나눠 쓰지 않으면(Both가 아님), 온도 때문에 낮추기 전의 전류(Base)는 케이블이 버티는 값과 집 한도에서 집의 다른 전류를 뺀 값 가운데 작은 값이다(10.0A보다 작게 들어온 집 한도는 20A로, 센서가 이상하면 집의 다른 전류는 마지막 정상값으로 본다) | `implies(WindowB and RelayB and not pre(RelayB) and not Both, BaseB == min(CableB, (HomeLimit if HomeLimit >= 100 else 200) - (HomeLoad if HomeOk else pre(LastLoad))))` | 증명됨 (1단계 귀납) |
| CHG-P82-A | 커넥터 A: 전기가 계속 통하는 동안 집 한도에서 집의 다른 전류를 뺀 값이 12A 이상이면(10.0A보다 작게 들어온 집 한도는 20A로, 센서가 이상하면 집의 다른 전류는 마지막 정상값으로 본다), 6A 이상이던 전류를 6A 밑으로 내리지 않는다. 또 다른 커넥터가 전기를 붙일 차례를 기다리는 중이면(JoinLeft가 0보다 큼) 그 남은 시간은 다 찼던 차의 10분에서 남은 시간(RefillLeft)보다 짧지 않다 | `implies(pre(RelayA) and RelayA and (HomeLimit if HomeLimit >= 100 else 200) - (HomeLoad if HomeOk else pre(LastLoad)) >= 120 and pre(OfferA) >= 60, OfferA >= 60) and implies(JoinLeftB > 0, JoinLeftB >= RefillLeftB)` | 증명됨 (2단계 귀납) |
| CHG-P82-B | 커넥터 B: 전기가 계속 통하는 동안 집 한도에서 집의 다른 전류를 뺀 값이 12A 이상이면(10.0A보다 작게 들어온 집 한도는 20A로, 센서가 이상하면 집의 다른 전류는 마지막 정상값으로 본다), 6A 이상이던 전류를 6A 밑으로 내리지 않는다. 또 다른 커넥터가 전기를 붙일 차례를 기다리는 중이면(JoinLeft가 0보다 큼) 그 남은 시간은 다 찼던 차의 10분에서 남은 시간(RefillLeft)보다 짧지 않다 | `implies(pre(RelayB) and RelayB and (HomeLimit if HomeLimit >= 100 else 200) - (HomeLoad if HomeOk else pre(LastLoad)) >= 120 and pre(OfferB) >= 60, OfferB >= 60) and implies(JoinLeftA > 0, JoinLeftA >= RefillLeftA)` | 증명됨 (2단계 귀납) |
| CHG-P83-A | 커넥터 A: 어느 커넥터에도 우선이 걸려 있지 않고 이 커넥터만 태양광 모드이면서 예약 시간 밖이고(다른 커넥터는 태양광 모드가 꺼져 있거나 예약 시간 안) 전기가 통하는데 집 한도에서 집의 다른 전류를 뺀 값이 12A보다 적으면(10.0A보다 작게 들어온 집 한도는 20A로, 센서가 이상하면 집의 다른 전류는 마지막 정상값으로 본다) 다른 커넥터에는 전기가 통하지 않는다. 또 전기를 붙일 차례를 기다리는 중이면(JoinLeft가 0보다 큼) 시작 요청이 살아 있고, 그 남은 시간은 다 찼던 차의 10분에서 남은 시간(RefillLeft)보다 짧지 않다 | `implies(SolarOnA and not WindowA and not PrioA and not PrioB and (not SolarOnB or WindowB) and RelayA and (HomeLimit if HomeLimit >= 100 else 200) - (HomeLoad if HomeOk else pre(LastLoad)) < 120, not RelayB) and implies(JoinLeftA > 0, RequestA and JoinLeftA >= RefillLeftA)` | 증명됨 (2단계 귀납) |
| CHG-P83-B | 커넥터 B: 어느 커넥터에도 우선이 걸려 있지 않고 이 커넥터만 태양광 모드이면서 예약 시간 밖이고(다른 커넥터는 태양광 모드가 꺼져 있거나 예약 시간 안) 전기가 통하는데 집 한도에서 집의 다른 전류를 뺀 값이 12A보다 적으면(10.0A보다 작게 들어온 집 한도는 20A로, 센서가 이상하면 집의 다른 전류는 마지막 정상값으로 본다) 다른 커넥터에는 전기가 통하지 않는다. 또 전기를 붙일 차례를 기다리는 중이면(JoinLeft가 0보다 큼) 시작 요청이 살아 있고, 그 남은 시간은 다 찼던 차의 10분에서 남은 시간(RefillLeft)보다 짧지 않다 | `implies(SolarOnB and not WindowB and not PrioB and not PrioA and (not SolarOnA or WindowA) and RelayB and (HomeLimit if HomeLimit >= 100 else 200) - (HomeLoad if HomeOk else pre(LastLoad)) < 120, not RelayA) and implies(JoinLeftB > 0, RequestB and JoinLeftB >= RefillLeftB)` | 증명됨 (2단계 귀납) |
| CHG-P84-A | 커넥터 A: 시작 요청이 이어지는 동안(직전 주기와 이번 주기의 Request가 참) 사 온 전기를 보탠 시간(Bridge)은 줄어들지 않는다 | `implies(pre(RequestA) and RequestA, BridgeA >= pre(BridgeA))` | 증명됨 (1단계 귀납) |
| CHG-P84-B | 커넥터 B: 시작 요청이 이어지는 동안(직전 주기와 이번 주기의 Request가 참) 사 온 전기를 보탠 시간(Bridge)은 줄어들지 않는다 | `implies(pre(RequestB) and RequestB, BridgeB >= pre(BridgeB))` | 증명됨 (1단계 귀납) |
| CHG-P85-A | 커넥터 A: 태양광 모드이면서 예약 시간 밖(Window가 거짓)이고 우선으로 다루지 않으며(Urgent가 거짓. 직전 주기에 우선이 걸려 있지 않았고 이번 주기에 받아들인 우선 버튼도 없음), 태양광에서 남는 전기가 이번 주기에 6A보다 적거나 직전 주기까지 6A 이상으로 599주기 이어지지 않았고, 직전 주기에 시작 요청이 살아 있었지만 전기가 통하지도, 전기를 붙일 차례를 기다리지도 않았고(JoinLeft가 0) 이 카드로 전기가 통한 적도 없으며(직전 주기의 Served, Lock, Began이 모두 거짓) 카드를 댄 지 시계로 24시간이 되었고(CardMin이 1440. 카드를 댄 뒤 시계가 한 번도 바뀌지 않아 CardMin이 0이면 대신 CardDay가 864001) 카드를 대고 있지 않으면(CardId가 0), 인증과 시작 요청이 모두 지워져 있다 | `implies(SolarOnA and not WindowA and not UrgentA and (SolarSpare < 60 or pre(SunCount) < 599) and pre(RequestA) and not pre(RelayA) and pre(JoinLeftA) == 0 and not pre(ServedA) and not pre(LockA) and not pre(BeganA) and (CardDayA == 864001 if CardMinA == 0 else CardMinA == 1440) and CardId == 0, UserA == 0 and not RequestA)` | 증명됨 (1단계 귀납) |
| CHG-P85-B | 커넥터 B: 태양광 모드이면서 예약 시간 밖(Window가 거짓)이고 우선으로 다루지 않으며(Urgent가 거짓. 직전 주기에 우선이 걸려 있지 않았고 이번 주기에 받아들인 우선 버튼도 없음), 태양광에서 남는 전기가 이번 주기에 6A보다 적거나 직전 주기까지 6A 이상으로 599주기 이어지지 않았고, 직전 주기에 시작 요청이 살아 있었지만 전기가 통하지도, 전기를 붙일 차례를 기다리지도 않았고(JoinLeft가 0) 이 카드로 전기가 통한 적도 없으며(직전 주기의 Served, Lock, Began이 모두 거짓) 카드를 댄 지 시계로 24시간이 되었고(CardMin이 1440. 카드를 댄 뒤 시계가 한 번도 바뀌지 않아 CardMin이 0이면 대신 CardDay가 864001) 카드를 대고 있지 않으면(CardId가 0), 인증과 시작 요청이 모두 지워져 있다 | `implies(SolarOnB and not WindowB and not UrgentB and (SolarSpare < 60 or pre(SunCount) < 599) and pre(RequestB) and not pre(RelayB) and pre(JoinLeftB) == 0 and not pre(ServedB) and not pre(LockB) and not pre(BeganB) and (CardDayB == 864001 if CardMinB == 0 else CardMinB == 1440) and CardId == 0, UserB == 0 and not RequestB)` | 증명됨 (1단계 귀납) |
| CHG-P86-A | 커넥터 A: 잠겨 있거나(Lock) 지금 시작 요청으로 전기가 통한 적이 있으면(Began), 이 카드로 충전한 적이 있다고 기억하고 있다(Served) | `implies(LockA or BeganA, ServedA)` | 증명됨 (2단계 귀납) |
| CHG-P86-B | 커넥터 B: 잠겨 있거나(Lock) 지금 시작 요청으로 전기가 통한 적이 있으면(Began), 이 카드로 충전한 적이 있다고 기억하고 있다(Served) | `implies(LockB or BeganB, ServedB)` | 증명됨 (2단계 귀납) |
| CHG-P87-A | 커넥터 A: 태양광 모드이면서 예약 시간 밖(Window가 거짓)이고 우선이 걸려 있지 않은 커넥터에 전기가 통하는데 집 한도에서 집의 다른 전류를 뺀 값이 12A보다 적고(10.0A보다 작게 들어온 집 한도는 20A로, 센서가 이상하면 집의 다른 전류는 마지막 정상값으로 본다), 다른 커넥터의 시작 요청이 살아 있고 차가 충전을 요구하며 고장이 아니고, 다른 커넥터에 다 찼던 차의 10분(RefillLeft)이 남지 않았고, 직전 주기에 다른 커넥터에도 전기가 통했거나 다른 커넥터가 태양광으로 제한하지 않으면서 쉬던 중이 아니었거나 쉼이 끝났으면(RestDone), 태양광에서 남는 전기가 6A 이상이다 | `implies(SolarOnA and not WindowA and not PrioA and RelayA and (HomeLimit if HomeLimit >= 100 else 200) - (HomeLoad if HomeOk else pre(LastLoad)) < 120 and RequestB and CarB == 'Wants' and FaultB == 'NoFault' and RefillLeftB == 0 and (pre(RelayB) or (not SunOnB and (not pre(RestingB) or RestDoneB))), SolarSpare >= 60)` | 증명됨 (1단계 귀납) |
| CHG-P87-B | 커넥터 B: 태양광 모드이면서 예약 시간 밖(Window가 거짓)이고 우선이 걸려 있지 않은 커넥터에 전기가 통하는데 집 한도에서 집의 다른 전류를 뺀 값이 12A보다 적고(10.0A보다 작게 들어온 집 한도는 20A로, 센서가 이상하면 집의 다른 전류는 마지막 정상값으로 본다), 다른 커넥터의 시작 요청이 살아 있고 차가 충전을 요구하며 고장이 아니고, 다른 커넥터에 다 찼던 차의 10분(RefillLeft)이 남지 않았고, 직전 주기에 다른 커넥터에도 전기가 통했거나 다른 커넥터가 태양광으로 제한하지 않으면서 쉬던 중이 아니었거나 쉼이 끝났으면(RestDone), 태양광에서 남는 전기가 6A 이상이다 | `implies(SolarOnB and not WindowB and not PrioB and RelayB and (HomeLimit if HomeLimit >= 100 else 200) - (HomeLoad if HomeOk else pre(LastLoad)) < 120 and RequestA and CarA == 'Wants' and FaultA == 'NoFault' and RefillLeftA == 0 and (pre(RelayA) or (not SunOnA and (not pre(RestingA) or RestDoneA))), SolarSpare >= 60)` | 증명됨 (1단계 귀납) |
| CHG-P88-A | 커넥터 A: 두 커넥터에 모두 전기가 통하고 이 커넥터에 우선이 걸려 있으면, 이 커넥터에 알려 준 전류는 다른 커넥터의 두 배 이상이다. 다만 이 커넥터가 자기 케이블이 버티는 값이나 온도 때문에 정한 한계(HeatCap)까지 받고 있을 때는 따지지 않는다. 또 이 커넥터가 직전 주기에도 전기가 통했고 그때보다 0.1A 올라가는 중이면서 다른 커넥터의 전류가 6A 이하일 때도 따지지 않는다 | `implies(RelayA and RelayB and PrioA, OfferA >= 2 * OfferB or OfferA == CableA or OfferA == HeatCapA or (pre(RelayA) and BaseA == pre(BaseA) + 1 and OfferB <= 60))` | 증명됨 (1단계 귀납) |
| CHG-P88-B | 커넥터 B: 두 커넥터에 모두 전기가 통하고 이 커넥터에 우선이 걸려 있으면, 이 커넥터에 알려 준 전류는 다른 커넥터의 두 배 이상이다. 다만 이 커넥터가 자기 케이블이 버티는 값이나 온도 때문에 정한 한계(HeatCap)까지 받고 있을 때는 따지지 않는다. 또 이 커넥터가 직전 주기에도 전기가 통했고 그때보다 0.1A 올라가는 중이면서 다른 커넥터의 전류가 6A 이하일 때도 따지지 않는다 | `implies(RelayB and RelayA and PrioB, OfferB >= 2 * OfferA or OfferB == CableB or OfferB == HeatCapB or (pre(RelayB) and BaseB == pre(BaseB) + 1 and OfferA <= 60))` | 증명됨 (1단계 귀납) |
| CHG-P89-A | 커넥터 A: 이 커넥터에 전기가 통하고 우선이 걸려 있으면, 이 커넥터에 알려 준 전류는 다음 가운데 하나이다. 자기 케이블이 버티는 값과 같다. 온도 때문에 정한 한계(HeatCap)와 같다. 직전 주기에 전기가 통했고 온도 때문에 낮추기 전의 전류(Base)가 그때보다 0.1A 올라가는 중이다. 둘로 나눌 때(Both) 집 한도에서 집의 다른 전류를 뺀 값의 3분의 2 이상이다. 둘로 나누지 않을 때 집 한도에서 집의 다른 전류를 뺀 값과 같거나, 6A보다 적다가 6A로 올라선 것이다. 집의 다른 전류는 센서가 이상하면 마지막 정상값이다(10.0A보다 작게 들어온 집 한도는 20A로 본다) | `implies(RelayA and PrioA, OfferA == CableA or OfferA == HeatCapA or (pre(RelayA) and BaseA == pre(BaseA) + 1) or (not Both and OfferA == 60) or (3 * OfferA >= 2 * ((HomeLimit if HomeLimit >= 100 else 200) - (HomeLoad if HomeOk else pre(LastLoad))) if Both else OfferA == (HomeLimit if HomeLimit >= 100 else 200) - (HomeLoad if HomeOk else pre(LastLoad))))` | 증명됨 (1단계 귀납) |
| CHG-P89-B | 커넥터 B: 이 커넥터에 전기가 통하고 우선이 걸려 있으면, 이 커넥터에 알려 준 전류는 다음 가운데 하나이다. 자기 케이블이 버티는 값과 같다. 온도 때문에 정한 한계(HeatCap)와 같다. 직전 주기에 전기가 통했고 온도 때문에 낮추기 전의 전류(Base)가 그때보다 0.1A 올라가는 중이다. 둘로 나눌 때(Both) 집 한도에서 집의 다른 전류를 뺀 값의 3분의 2 이상이다. 둘로 나누지 않을 때 집 한도에서 집의 다른 전류를 뺀 값과 같거나, 6A보다 적다가 6A로 올라선 것이다. 집의 다른 전류는 센서가 이상하면 마지막 정상값이다(10.0A보다 작게 들어온 집 한도는 20A로 본다) | `implies(RelayB and PrioB, OfferB == CableB or OfferB == HeatCapB or (pre(RelayB) and BaseB == pre(BaseB) + 1) or (not Both and OfferB == 60) or (3 * OfferB >= 2 * ((HomeLimit if HomeLimit >= 100 else 200) - (HomeLoad if HomeOk else pre(LastLoad))) if Both else OfferB == (HomeLimit if HomeLimit >= 100 else 200) - (HomeLoad if HomeOk else pre(LastLoad))))` | 증명됨 (1단계 귀납) |
| CHG-P90-A | 커넥터 A: 직전 주기에 우선이 걸린 채 전기가 통했고, 누설이 없고 온도가 90도(900) 이하이고 차가 계속 충전을 요구하며, 집 전류 센서가 정상이고 집 한도에서 집의 다른 전류를 뺀 것이 6A 이상이고(10.0A보다 작게 들어온 집 한도는 20A로 본다), 과전류 지속이 아니고 대고 있는 카드가 직전 주기에 이 커넥터에 인증되어 있던 카드가 아니면, 예약과 태양광이 어떻든, 다른 커넥터의 우선 버튼이 눌려 있지 않으면 이 커넥터의 우선 버튼을 누가 다시 누르든 우선이 걸린 채 전기가 계속 통한다 | `implies(pre(PrioA) and pre(RelayA) and not LeakA and TempA <= 900 and CarA == 'Wants' and HomeOk and (HomeLimit if HomeLimit >= 100 else 200) - HomeLoad >= 60 and not OverTripA and not PrioBtnB and CardId != pre(UserA), RelayA and PrioA)` | 증명됨 (2단계 귀납) |
| CHG-P90-B | 커넥터 B: 직전 주기에 우선이 걸린 채 전기가 통했고, 누설이 없고 온도가 90도(900) 이하이고 차가 계속 충전을 요구하며, 집 전류 센서가 정상이고 집 한도에서 집의 다른 전류를 뺀 것이 6A 이상이고(10.0A보다 작게 들어온 집 한도는 20A로 본다), 과전류 지속이 아니고 대고 있는 카드가 직전 주기에 이 커넥터에 인증되어 있던 카드가 아니면, 예약과 태양광이 어떻든, 다른 커넥터의 우선 버튼이 눌려 있지 않으면 이 커넥터의 우선 버튼을 누가 다시 누르든 우선이 걸린 채 전기가 계속 통한다 | `implies(pre(PrioB) and pre(RelayB) and not LeakB and TempB <= 900 and CarB == 'Wants' and HomeOk and (HomeLimit if HomeLimit >= 100 else 200) - HomeLoad >= 60 and not OverTripB and not PrioBtnA and CardId != pre(UserB), RelayB and PrioB)` | 증명됨 (2단계 귀납) |
| CHG-P91-A | 커넥터 A: 고장 상태도(Fault가 NoFault) 사람의 리셋을 기다리는 것(NeedReset)도 아니고, 직전 주기에 예약한 시각을 기다리는 중(Awaiting)이었고 주인이 충전을 멈춘 뒤가 아니며(직전 주기의 NeedTap이 거짓) 우선 버튼을 새로 누르고(직전 주기에는 눌려 있지 않았음) 차가 요구하며, 다른 버튼은 눌리지 않고 카드를 대고 있지 않으며(CardId가 0) 인증된 카드가 이번 주기에도 남아 있고(User가 0이 아님), 집 전류 센서가 정상이고 집 한도에서 집의 다른 전류를 뺀 것이 6A 이상이고(10.0A보다 작게 들어온 집 한도는 20A로 본다), 다른 커넥터에 직전 주기에 전기가 통하지 않았고 같은 순간에 충전할 수 있게 된 것도 아니면(Can이 아님), 예약과 태양광이 어떻든 같은 주기에 우선이 걸리고 전기가 통한다 | `implies(FaultA == 'NoFault' and not NeedResetA and pre(AwaitingA) and not pre(NeedTapA) and PrioBtnA and not pre(PrioSeenA) and CarA == 'Wants' and CardId == 0 and UserA != 0 and not StartBtnA and not StopBtnA and not StartBtnB and not StopBtnB and not PrioBtnB and HomeOk and (HomeLimit if HomeLimit >= 100 else 200) - HomeLoad >= 60 and not pre(RelayB) and not CanB, RelayA and PrioA)` | 증명됨 (2단계 귀납) |
| CHG-P91-B | 커넥터 B: 고장 상태도(Fault가 NoFault) 사람의 리셋을 기다리는 것(NeedReset)도 아니고, 직전 주기에 예약한 시각을 기다리는 중(Awaiting)이었고 주인이 충전을 멈춘 뒤가 아니며(직전 주기의 NeedTap이 거짓) 우선 버튼을 새로 누르고(직전 주기에는 눌려 있지 않았음) 차가 요구하며, 다른 버튼은 눌리지 않고 카드를 대고 있지 않으며(CardId가 0) 인증된 카드가 이번 주기에도 남아 있고(User가 0이 아님), 집 전류 센서가 정상이고 집 한도에서 집의 다른 전류를 뺀 것이 6A 이상이고(10.0A보다 작게 들어온 집 한도는 20A로 본다), 다른 커넥터에 직전 주기에 전기가 통하지 않았고 같은 순간에 충전할 수 있게 된 것도 아니면(Can이 아님), 예약과 태양광이 어떻든 같은 주기에 우선이 걸리고 전기가 통한다 | `implies(FaultB == 'NoFault' and not NeedResetB and pre(AwaitingB) and not pre(NeedTapB) and PrioBtnB and not pre(PrioSeenB) and CarB == 'Wants' and CardId == 0 and UserB != 0 and not StartBtnB and not StopBtnB and not StartBtnA and not StopBtnA and not PrioBtnA and HomeOk and (HomeLimit if HomeLimit >= 100 else 200) - HomeLoad >= 60 and not pre(RelayA) and not CanA, RelayB and PrioB)` | 증명됨 (2단계 귀납) |
| CHG-P92-A | 커넥터 A: 차가 다 찼거나 없으면 우선이 걸려 있지 않다. 또 우선이 걸려 있으면 시작 요청이 살아 있다 | `implies(CarA in {'Full','NoCar'}, not PrioA) and implies(PrioA, RequestA)` | 증명됨 (1단계 귀납) |
| CHG-P92-B | 커넥터 B: 차가 다 찼거나 없으면 우선이 걸려 있지 않다. 또 우선이 걸려 있으면 시작 요청이 살아 있다 | `implies(CarB in {'Full','NoCar'}, not PrioB) and implies(PrioB, RequestB)` | 증명됨 (1단계 귀납) |
| CHG-P93-A | 커넥터 A: 우선이 걸려 있지 않다가 걸리면, 이번 주기에 이 커넥터의 우선 버튼을 새로 눌렀고(직전 주기에는 눌려 있지 않았음. 전원을 켠 첫 주기에는 직전에 눌려 있었던 것으로 봄) 인증된 카드가 있다(User가 0이 아님) | `implies(PrioA and not pre(PrioA), PrioBtnA and not pre(PrioSeenA) and UserA != 0)` | 증명됨 (1단계 귀납) |
| CHG-P93-B | 커넥터 B: 우선이 걸려 있지 않다가 걸리면, 이번 주기에 이 커넥터의 우선 버튼을 새로 눌렀고(직전 주기에는 눌려 있지 않았음. 전원을 켠 첫 주기에는 직전에 눌려 있었던 것으로 봄) 인증된 카드가 있다(User가 0이 아님) | `implies(PrioB and not pre(PrioB), PrioBtnB and not pre(PrioSeenB) and UserB != 0)` | 증명됨 (1단계 귀납) |
| CHG-P94-A | 커넥터 A: 이 커넥터에 우선이 걸려 전기가 통하는 동안 다른 커넥터에도 전기가 통하면, 집 한도에서 집의 다른 전류를 뺀 값이 18A 이상이거나 거기서 이 커넥터에 알려 준 전류를 뺀 나머지가 6A 이상이다. 집의 다른 전류는 센서가 이상하면 마지막 정상값이다(10.0A보다 작게 들어온 집 한도는 20A로 본다). 또 이 커넥터가 전기를 붙일 차례를 기다리는 중이면(JoinLeft가 0보다 큼) 그 남은 시간은 다 찼던 차의 10분에서 남은 시간(RefillLeft)보다 짧지 않다 | `implies(PrioA and RelayA and RelayB, (HomeLimit if HomeLimit >= 100 else 200) - (HomeLoad if HomeOk else pre(LastLoad)) >= 180 or (HomeLimit if HomeLimit >= 100 else 200) - (HomeLoad if HomeOk else pre(LastLoad)) - OfferA >= 60) and implies(JoinLeftA > 0, JoinLeftA >= RefillLeftA)` | 증명됨 (2단계 귀납) |
| CHG-P94-B | 커넥터 B: 이 커넥터에 우선이 걸려 전기가 통하는 동안 다른 커넥터에도 전기가 통하면, 집 한도에서 집의 다른 전류를 뺀 값이 18A 이상이거나 거기서 이 커넥터에 알려 준 전류를 뺀 나머지가 6A 이상이다. 집의 다른 전류는 센서가 이상하면 마지막 정상값이다(10.0A보다 작게 들어온 집 한도는 20A로 본다). 또 이 커넥터가 전기를 붙일 차례를 기다리는 중이면(JoinLeft가 0보다 큼) 그 남은 시간은 다 찼던 차의 10분에서 남은 시간(RefillLeft)보다 짧지 않다 | `implies(PrioB and RelayB and RelayA, (HomeLimit if HomeLimit >= 100 else 200) - (HomeLoad if HomeOk else pre(LastLoad)) >= 180 or (HomeLimit if HomeLimit >= 100 else 200) - (HomeLoad if HomeOk else pre(LastLoad)) - OfferB >= 60) and implies(JoinLeftB > 0, JoinLeftB >= RefillLeftB)` | 증명됨 (2단계 귀납) |
| CHG-P95-A | 커넥터 A: 두 커넥터에 함께 우선이 걸리지 않고, 이 커넥터가 사람의 리셋을 기다리는 동안(NeedReset)에는 이 커넥터에 우선이 걸려 있지 않다 | `not (PrioA and PrioB) and implies(NeedResetA, not PrioA)` | 증명됨 (1단계 귀납) |
| CHG-P95-B | 커넥터 B: 두 커넥터에 함께 우선이 걸리지 않고, 이 커넥터가 사람의 리셋을 기다리는 동안(NeedReset)에는 이 커넥터에 우선이 걸려 있지 않다 | `not (PrioB and PrioA) and implies(NeedResetB, not PrioB)` | 증명됨 (1단계 귀납) |

## 상황 예

솔버가 조건마다 경계의 안팎에서 고른 예이고, 마지막 칸은 사람이 확인했는지입니다. 빌드할 때마다 계약이 지금도 같은 결과를 내는지 다시 증명합니다.

| ID | 상황 | 결과 | 사람 확인 |
|---|---|---|---|
| CHG-S30 | 태양광 모드가 두 커넥터 모두 꺼져 있음. 누설이 없고 온도가 25도이며 고장 난 적도 뜨거웠던 적도 없음. 등록된 카드로 인증된 채(카드는 리더에 없음), 예약은 꺼져 있음. 커넥터 B는 비어 있음. 커넥터 A: 집 한도 50A에 집의 다른 전류 10A, 케이블 16A, 차가 충전을 요구하고 있고 끊겨 있던 중 시작 버튼을 새로 누름 → 바로 충전 시작, 차에 16A를 알려 주고 충전 중 표시 (`pre(RestingA)`=거짓, `CarA`=Wants, `StartBtnA`=참, `StopBtnA`=거짓, `CableA`=160, `pre(RelayA)`=거짓, `pre(StartSeenA)`=거짓, `HomeLimit`=500, `HomeLoad`=100, `CarB`=NoCar, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(UserA)`=1, `pre(CardAgeA)`=100, `pre(LockA)`=거짓, `pre(UserB)`=0, `pre(LockB)`=거짓, `CardId`=0, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatCapA)`=320, `pre(NeedTapA)`=거짓, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatCapB)`=320, `SolarOnA`=거짓, `SolarOnB`=거짓) | `RelayA`=참, `OfferA`=160, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| CHG-S31 | 누설이 없고 온도가 25도이며 고장 난 적도 뜨거웠던 적도 없음. 시작할 때 댄 카드를 떼지 않은 채 충전 중 시작 버튼과 정지 버튼이 함께 눌림 → 바로 끊기고 잠긴 채 기다리는 중 표시 (예전에는 꽂혀 있음) (`CarA`=Wants, `StartBtnA`=참, `StopBtnA`=참, `pre(RelayA)`=참, `pre(UserA)`=1, `pre(LockA)`=참, `pre(RequestA)`=참, `pre(UserB)`=2, `pre(CardAgeB)`=100, `pre(LockB)`=거짓, `CardId`=1, `pre(CardSeen)`=1, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatCapA)`=320, `pre(NeedTapA)`=거짓, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatCapB)`=320) | `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |
| CHG-S32 | 누설이 없고 온도가 25도이며 고장 난 적도 뜨거웠던 적도 없음. 등록된 카드로 인증된 채(카드는 리더에 없음), 예약은 꺼져 있음. 커넥터 B는 비어 있음. 커넥터 A: 집 한도 50A에 집의 다른 전류 10A, 케이블 16A, 시작한 사람이 카드를 대고 정지 버튼으로 멈춘 뒤, 멈추기 전부터 누르고 있던 시작 버튼은 그대로 두고 정지 버튼만 뗌 → 충전하지 않음 (예전에는 바로 다시 충전) (`CarA`=Wants, `StartBtnA`=참, `StopBtnA`=거짓, `CableA`=160, `pre(RelayA)`=거짓, `HomeLimit`=500, `HomeLoad`=100, `CarB`=NoCar, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(UserA)`=1, `pre(CardAgeA)`=6001, `pre(LockA)`=참, `pre(UserB)`=0, `pre(LockB)`=거짓, `CardId`=0, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatCapA)`=320, `pre(NeedTapA)`=참, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatCapB)`=320, `pre(RequestA)`=거짓, `pre(StartSeenA)`=참, `pre(AwaitingA)`=거짓) | `RelayA`=거짓, `OfferA`=0 | 승인 · 담당자 · 2026-12-26 |
| CHG-S33 | 태양광 모드가 두 커넥터 모두 꺼져 있음. 누설이 없고 온도가 25도이며 고장 난 적도 뜨거웠던 적도 없음. 등록된 카드로 인증된 채(카드는 리더에 없음), 예약은 꺼져 있음. 커넥터 B는 비어 있음. 커넥터 A: 집 한도 50A에 집의 다른 전류 10A, 케이블 16A, 충전 중 차가 16.1A를 쓴 지 4.9초째이고 버튼은 누르지 않음 → 계속 충전 (`pre(RestingA)`=거짓, `CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=160, `MeasA`=161, `pre(RelayA)`=참, `pre(OfferA)`=160, `HomeLimit`=500, `HomeLoad`=100, `CarB`=NoCar, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(UserA)`=1, `pre(LockA)`=참, `pre(RequestA)`=참, `pre(UserB)`=0, `pre(LockB)`=거짓, `CardId`=0, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatCapA)`=320, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatCapB)`=320, `SolarOnA`=거짓, `SolarOnB`=거짓) | `RelayA`=참, `OfferA`=160, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| CHG-S34 | 태양광 모드가 두 커넥터 모두 꺼져 있음. 누설이 없고 온도가 25도이며 고장 난 적도 뜨거웠던 적도 없음. 등록된 카드로 인증된 채(카드는 리더에 없음), 예약은 꺼져 있음. 커넥터 B는 비어 있음. 커넥터 A: 집 한도 50A에 집의 다른 전류 10A, 케이블 16A, 차에 16A를 내주고 충전 중 차가 16.1A를 쓴 지 5초째이고 버튼은 누르지 않음 → 끊지 않고 계속 충전 (1.0A 넘게 많지 않으면 얼마나 이어져도 같음) (`pre(RestingA)`=거짓, `CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=160, `MeasA`=161, `pre(RelayA)`=참, `pre(OfferA)`=160, `HomeLimit`=500, `HomeLoad`=100, `CarB`=NoCar, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(UserA)`=1, `pre(LockA)`=참, `pre(RequestA)`=참, `pre(UserB)`=0, `pre(LockB)`=거짓, `CardId`=0, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatCapA)`=320, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatCapB)`=320, `SolarOnA`=거짓, `SolarOnB`=거짓) | `RelayA`=참, `OfferA`=160, `LampA`=Charging, `OverCountA`=0 | 승인 · 담당자 · 2026-12-26 |
| CHG-S35 | 누설이 없고 온도가 25도이며 고장 난 적도 뜨거웠던 적도 없음. 등록된 카드로 인증된 채(카드는 리더에 없음), 예약은 꺼져 있음. 충전 중 차가 준비 안 됨으로 바뀌고 시작 버튼은 누르지 않음 → 끊기고 잠긴 채 기다리는 중 표시 (예전에는 꽂혀 있음), 차에 0A를 알려 줌 (`CarA`=NotReady, `StartBtnA`=거짓, `pre(RelayA)`=참, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(UserA)`=1, `pre(LockA)`=참, `pre(RequestA)`=참, `pre(UserB)`=2, `pre(CardAgeB)`=100, `pre(LockB)`=거짓, `CardId`=0, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatCapA)`=320, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatCapB)`=320) | `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |
| CHG-S36 | 예약은 직전에 끈 것이 아니라 줄곧 꺼져 있음. 차가 요구를 거두어 충전이 끝나고 꽂힘 표시 중, 차가 다시 충전을 요구하지만 시작 버튼을 누르지 않음 → 끊긴 채 꽂힘 표시 (`CarA`=Wants, `StartBtnA`=거짓, `pre(LampA)`=Plugged, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(AwaitingA)`=거짓) | `RelayA`=거짓, `OfferA`=0, `LampA`=Plugged | 승인 · 담당자 · 2026-12-26 |
| CHG-S37 | 충전 중 차가 다 찼다고 함 → 바로 끊기고 완료 표시 (`CarA`=Full, `pre(RelayA)`=참) | `RelayA`=거짓, `OfferA`=0, `LampA`=Done | 승인 · 담당자 · 2026-12-26 |
| CHG-S38 | 카드로 잠금을 이미 푼 뒤, 예약은 꺼져 있음. 완료 표시 중 꽂아 둔 차가 다시 충전을 요구하지만 시작 버튼을 누르지 않음 → 끊긴 채 꽂힘 표시 (`CarA`=Wants, `SchedOnA`=거짓, `SchedOnB`=거짓, `StartBtnA`=거짓, `pre(LampA)`=Done, `pre(LockA)`=거짓) | `LampA`=Plugged, `OfferA`=0, `RelayA`=거짓 | 승인 · 담당자 · 2026-12-26 |
| CHG-S39 | 충전 중 차를 뽑음 → 바로 끊기고 표시등 꺼짐 (`CarA`=NoCar, `pre(RelayA)`=참) | `RelayA`=거짓, `OfferA`=0, `LampA`=Off | 승인 · 담당자 · 2026-12-26 |
| CHG-S40 | 태양광 모드가 두 커넥터 모두 꺼져 있음. 누설이 없고 온도가 25도이며 고장 난 적도 뜨거웠던 적도 없음. 등록된 카드로 인증된 채(카드는 리더에 없음), 예약은 꺼져 있음. 커넥터 B는 비어 있음. 커넥터 A: 집 한도 50A에 집의 다른 전류 10A, 케이블 16A, 차에 16A를 내주고 충전 중 차가 17.1A를 쓴 지 딱 5.0초이고 버튼은 누르지 않음 → 계속 충전 (`pre(RestingA)`=거짓, `CableA`=160, `CarA`=Wants, `MeasA`=171, `StartBtnA`=거짓, `StopBtnA`=거짓, `pre(OfferA)`=160, `pre(OverCountA)`=49, `pre(RelayA)`=참, `HomeLimit`=500, `HomeLoad`=100, `CarB`=NoCar, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(RelayB)`=거짓, `pre(UserA)`=1, `pre(LockA)`=참, `pre(RequestA)`=참, `pre(UserB)`=0, `pre(LockB)`=거짓, `CardId`=0, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatCapA)`=320, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatCapB)`=320, `SolarOnA`=거짓, `SolarOnB`=거짓) | `LampA`=Charging, `OfferA`=160, `RelayA`=참 | 승인 · 담당자 · 2026-12-26 |
| CHG-S41 | 누설이 없고 온도가 25도이며 고장 난 적도 뜨거웠던 적도 없음. 등록된 카드로 인증된 채(카드는 리더에 없음), 예약은 꺼져 있음. 차에 16A를 내주고 충전 중 차가 17.1A를 쓴 지 5.1초 → 끊기고 잠긴 채 기다리는 중 표시 (예전에는 꽂혀 있음) (`CarA`=Wants, `MeasA`=171, `pre(OfferA)`=160, `pre(OverCountA)`=50, `pre(RelayA)`=참, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(UserA)`=1, `pre(LockA)`=참, `pre(RequestA)`=참, `pre(UserB)`=2, `pre(CardAgeB)`=100, `pre(LockB)`=거짓, `CardId`=0, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatCapA)`=320, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatCapB)`=320) | `LampA`=Waiting, `OfferA`=0, `RelayA`=거짓 | 승인 · 담당자 · 2026-12-26 |
| CHG-S42 | 태양광 모드가 두 커넥터 모두 꺼져 있음. 누설이 없고 온도가 25도이며 고장 난 적도 뜨거웠던 적도 없음. 등록된 카드로 인증된 채(카드는 리더에 없음), 예약은 꺼져 있음. 커넥터 B는 비어 있음. 커넥터 A: 집 한도 50A에 집의 다른 전류 10A, 케이블 16A, 차가 준비되기 전에 시작 버튼을 눌러 기다리다 딱 60.0초 뒤에 차가 충전을 요구함, 버튼은 누르지 않음 → 바로 충전 (`CableA`=160, `CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `pre(LampA)`=Waiting, `pre(WaitCountA)`=599, `HomeLimit`=500, `HomeLoad`=100, `pre(RestingA)`=거짓, `CarB`=NoCar, `pre(JoinLeftA)`=0, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(RequestA)`=참, `pre(UserA)`=1, `pre(UserB)`=0, `pre(LockB)`=거짓, `CardId`=0, `pre(LockA)`=거짓, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatCapA)`=320, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatCapB)`=320, `SolarOnA`=거짓, `SolarOnB`=거짓) | `LampA`=Charging, `OfferA`=160, `RelayA`=참 | 승인 · 담당자 · 2026-12-26 |
| CHG-S43 | 등록된 카드로 인증된 채(카드는 리더에 없음), 예약은 꺼져 있음. 커넥터 B는 비어 있음. 커넥터 A: 집 한도 50A에 집의 다른 전류 10A, 차가 준비되기 전에 시작 버튼을 눌러 기다리다 60.1초 뒤에 차가 처음 충전을 요구함, 버튼은 누르지 않음 → 시작하지 않고 꽂힘 표시 (`CarA`=Wants, `StartBtnA`=거짓, `pre(LampA)`=Waiting, `pre(WaitCountA)`=600, `HomeLimit`=500, `HomeLoad`=100, `pre(RestingA)`=거짓, `CarB`=NoCar, `pre(JoinLeftA)`=0, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(UserA)`=1, `pre(CardAgeA)`=100, `pre(LockA)`=거짓, `pre(UserB)`=0, `pre(LockB)`=거짓, `CardId`=0, `pre(RequestA)`=참) | `LampA`=Plugged, `OfferA`=0, `RelayA`=거짓 | 승인 · 담당자 · 2026-12-26 |
| CHG-S44 | 완료 표시 중 차가 준비 안 됨으로 바뀌고 시작 버튼은 누르지 않음 → 끊긴 채 완료 표시가 남음 (`CarA`=NotReady, `StartBtnA`=거짓, `pre(LampA)`=Done) | `LampA`=Done, `OfferA`=0, `RelayA`=거짓 | 승인 · 담당자 · 2026-12-26 |
| CHG-S101 | 태양광 모드가 두 커넥터 모두 꺼져 있음. 누설이 없고 온도가 25도이며 고장 난 적도 뜨거웠던 적도 없음. 등록된 카드로 인증된 채(카드는 리더에 없음), 예약은 꺼져 있음. 커넥터 B는 비어 있음. 커넥터 A: 집 한도 30A, 케이블 16A로 충전 중 집의 다른 전류가 20A로 늘어남 → 끊지 않고 같은 순간 10A로 줄여서 계속 충전 (`pre(RestingA)`=거짓, `HomeLimit`=300, `HomeLoad`=200, `CableA`=160, `CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `pre(RelayA)`=참, `pre(OfferA)`=160, `pre(OverCountA)`=0, `CarB`=NoCar, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(RelayB)`=거짓, `pre(UserA)`=1, `pre(LockA)`=참, `pre(RequestA)`=참, `pre(UserB)`=0, `pre(LockB)`=거짓, `CardId`=0, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatCapA)`=320, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatCapB)`=320, `SolarOnA`=거짓, `SolarOnB`=거짓) | `RelayA`=참, `OfferA`=100, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| CHG-S102 | 태양광 모드가 두 커넥터 모두 꺼져 있음. 누설이 없고 온도가 25도이며 고장 난 적도 뜨거웠던 적도 없음. 등록된 카드로 인증된 채(카드는 리더에 없음), 예약은 꺼져 있음. 커넥터 B는 비어 있음. 커넥터 A: 집 한도 30A, 집의 다른 전류 24A로 딱 6A가 남음, 충전 중 차가 6A를 씀 → 6A로 계속 충전 (`pre(RestingA)`=거짓, `HomeLimit`=300, `HomeLoad`=240, `CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `MeasA`=60, `pre(RelayA)`=참, `pre(OfferA)`=60, `CarB`=NoCar, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(UserA)`=1, `pre(LockA)`=참, `pre(RequestA)`=참, `pre(UserB)`=0, `pre(LockB)`=거짓, `CardId`=0, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatCapA)`=320, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatCapB)`=320, `SolarOnA`=거짓, `SolarOnB`=거짓) | `RelayA`=참, `OfferA`=60, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| CHG-S103 | 등록된 카드로 인증된 채(카드는 리더에 없음), 예약은 꺼져 있음. 집 한도 30A, 충전 중 집의 다른 전류가 24.1A가 되어 5.9A만 남음, 차는 6A를 씀 → 바로 끊고 쉼, 기다리는 중 표시 (`pre(RestingA)`=거짓, `HomeLimit`=300, `HomeLoad`=241, `CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `MeasA`=60, `pre(RelayA)`=참, `pre(OfferA)`=60, `pre(OverCountA)`=0, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(UserA)`=1, `pre(LockA)`=참, `pre(RequestA)`=참, `pre(UserB)`=2, `pre(CardAgeB)`=100, `pre(LockB)`=거짓, `CardId`=0) | `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |
| CHG-S104 | 태양광 모드가 두 커넥터 모두 꺼져 있음. 등록된 카드로 인증된 채(카드는 리더에 없음), 예약은 꺼져 있음. 집 한도 30A, 다른 전류 25A라 5A만 남을 때 시작 버튼을 새로 누름 → 충전하지 않고 기다리는 중 표시 (`pre(RestingA)`=거짓, `HomeLimit`=300, `HomeLoad`=250, `CarA`=Wants, `StartBtnA`=참, `StopBtnA`=거짓, `pre(RelayA)`=거짓, `pre(StartSeenA)`=거짓, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(UserA)`=1, `pre(CardAgeA)`=100, `pre(LockA)`=거짓, `pre(UserB)`=2, `pre(CardAgeB)`=100, `pre(LockB)`=거짓, `CardId`=0, `SolarOnA`=거짓, `SolarOnB`=거짓) | `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |
| CHG-S105 | 태양광 모드가 두 커넥터 모두 꺼져 있음. 등록된 카드로 인증된 채(카드는 리더에 없음), 예약은 꺼져 있음. 집 한도 30A, 쉬는 중 여유가 10A로 돌아온 지 9.9초, 버튼은 누르지 않음 → 아직 쉼, 기다리는 중 표시 (`HomeLimit`=300, `CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `HomeLoad`=200, `pre(RelayA)`=거짓, `pre(RestingA)`=참, `pre(RequestA)`=참, `pre(RoomCount)`=98, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(UserA)`=1, `pre(UserB)`=2, `pre(CardAgeB)`=100, `pre(LockB)`=거짓, `CardId`=0, `SolarOnA`=거짓, `SolarOnB`=거짓) | `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |
| CHG-S106 | 태양광 모드가 두 커넥터 모두 꺼져 있음. 누설이 없고 온도가 25도이며 고장 난 적도 뜨거웠던 적도 없음. 등록된 카드로 인증된 채(카드는 리더에 없음), 예약은 꺼져 있음. 커넥터 B는 비어 있음. 커넥터 A(1시간 안의 첫 번째나 두 번째 쉼): 집 한도 30A, 케이블 16A, 쉬는 중 여유가 10A로 돌아와 10초 이어짐, 버튼은 누르지 않음 → 저절로 10A로 이어서 충전 (`HomeLimit`=300, `CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `HomeLoad`=200, `CableA`=160, `pre(RelayA)`=거짓, `pre(RequestA)`=참, `pre(RestingA)`=참, `pre(RoomCount)`=99, `CarB`=NoCar, `pre(LongRestA)`=거짓, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(UserA)`=1, `pre(UserB)`=0, `pre(LockB)`=거짓, `CardId`=0, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatCapA)`=320, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatCapB)`=320, `SolarOnA`=거짓, `SolarOnB`=거짓) | `RelayA`=참, `OfferA`=100, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| CHG-S107 | 태양광 모드가 두 커넥터 모두 꺼져 있음. 누설이 없고 온도가 25도이며 고장 난 적도 뜨거웠던 적도 없음. 등록된 카드로 인증된 채(카드는 리더에 없음), 예약은 꺼져 있음. 커넥터 B는 비어 있음. 커넥터 A: 집 한도 30A, 케이블 16A, 마지막 정상값 20A로 충전 중 집 전류 센서가 이상해져 -0.1A가 들어옴, 차가 전류를 넘겨 쓴 적은 없음 → 끊지 않고 10A로 계속 충전 (`HomeLimit`=300, `CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `HomeLoad`=-1, `CableA`=160, `pre(LastLoad)`=200, `pre(BadCount)`=0, `pre(RelayA)`=참, `pre(RestingA)`=거짓, `pre(OverCountA)`=0, `CarB`=NoCar, `pre(OfferA)`=100, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(RelayB)`=거짓, `pre(UserA)`=1, `pre(LockA)`=참, `pre(RequestA)`=참, `pre(UserB)`=0, `pre(LockB)`=거짓, `CardId`=0, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatCapA)`=320, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatCapB)`=320, `SolarOnA`=거짓, `SolarOnB`=거짓) | `RelayA`=참, `OfferA`=100, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| CHG-S108 | 태양광 모드가 두 커넥터 모두 꺼져 있음. 누설이 없고 온도가 25도이며 고장 난 적도 뜨거웠던 적도 없음. 등록된 카드로 인증된 채(카드는 리더에 없음), 예약은 꺼져 있음. 커넥터 B는 비어 있음. 커넥터 A: 집 한도 30A, 케이블 16A, 다른 전류 20A, 차에 10A를 내줬는데 10.1A를 쓴 지 5.1초 → 10A로 계속 충전 (`HomeLimit`=300, `CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `HomeLoad`=200, `CableA`=160, `MeasA`=101, `pre(RelayA)`=참, `pre(RestingA)`=거짓, `pre(OfferA)`=100, `CarB`=NoCar, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(UserA)`=1, `pre(LockA)`=참, `pre(RequestA)`=참, `pre(UserB)`=0, `pre(LockB)`=거짓, `CardId`=0, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatCapA)`=320, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatCapB)`=320, `SolarOnA`=거짓, `SolarOnB`=거짓) | `RelayA`=참, `OfferA`=100, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| CHG-S109 | 태양광 모드가 두 커넥터 모두 꺼져 있음. 등록된 카드로 인증된 채(카드는 리더에 없음), 예약은 꺼져 있음. 집의 여유가 모자라 쉬는 중 차가 준비 안 됨으로 바뀜, 버튼은 누르지 않음 → 끝내지 않고 기다리는 중 표시 (`CarA`=NotReady, `StartBtnA`=거짓, `StopBtnA`=거짓, `pre(RelayA)`=거짓, `pre(RestingA)`=참, `pre(RequestA)`=참, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(UserA)`=1, `pre(UserB)`=2, `pre(CardAgeB)`=100, `pre(LockB)`=거짓, `CardId`=0, `SolarOnA`=거짓, `SolarOnB`=거짓) | `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |
| CHG-S110 | 등록된 카드로 인증된 채(카드는 리더에 없음), 예약은 꺼져 있음. 다른 커넥터는 충전 중이 아님. 충전 중 집 전류 센서가 60초 넘게(60.1초) 이상함, 차가 전류를 넘겨 쓴 적은 없음 → 끊고 쉼, 기다리는 중 표시 (`HomeLoad`=-1, `CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `pre(BadCount)`=600, `pre(RelayA)`=참, `pre(RestingA)`=거짓, `pre(OverCountA)`=0, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(RelayB)`=거짓, `pre(UserA)`=1, `pre(LockA)`=참, `pre(RequestA)`=참, `pre(UserB)`=2, `pre(CardAgeB)`=100, `pre(LockB)`=거짓, `CardId`=0) | `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |
| CHG-S111 | 태양광 모드가 두 커넥터 모두 꺼져 있음. 누설이 없고 온도가 25도이며 고장 난 적도 뜨거웠던 적도 없음. 등록된 카드로 인증된 채(카드는 리더에 없음), 예약은 꺼져 있음. 커넥터 B는 비어 있음. 커넥터 A(1시간 안의 첫 번째나 두 번째 쉼): 집 한도 30A, 케이블 16A, 쉬는 동안 준비 안 됨이던 차가 다시 요구함, 여유는 10A로 이미 10초 넘게 이어짐, 버튼은 누르지 않음 → 바로 10A로 충전 (`HomeLimit`=300, `CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `HomeLoad`=200, `CableA`=160, `pre(CarA)`=NotReady, `pre(RelayA)`=거짓, `pre(RequestA)`=참, `pre(RestingA)`=참, `pre(RoomCount)`=100, `CarB`=NoCar, `pre(LongRestA)`=거짓, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(UserA)`=1, `pre(UserB)`=0, `pre(LockB)`=거짓, `CardId`=0, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatCapA)`=320, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatCapB)`=320, `SolarOnA`=거짓, `SolarOnB`=거짓) | `RelayA`=참, `OfferA`=100, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| CHG-S112 | 태양광 모드가 두 커넥터 모두 꺼져 있음. 등록된 카드로 인증된 채(카드는 리더에 없음), 예약은 꺼져 있음. 전원을 켠 뒤 집 전류를 한 번도 제대로 못 잰 채 시작 버튼을 새로 누름 → 충전하지 않고 기다리는 중 표시 (`HomeLoad`=-1, `CarA`=Wants, `StartBtnA`=참, `StopBtnA`=거짓, `pre(BadCount)`=601, `pre(RelayA)`=거짓, `pre(RestingA)`=거짓, `pre(StartSeenA)`=거짓, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(UserA)`=1, `pre(CardAgeA)`=100, `pre(LockA)`=거짓, `pre(UserB)`=2, `pre(CardAgeB)`=100, `pre(LockB)`=거짓, `CardId`=0, `SolarOnA`=거짓, `SolarOnB`=거짓) | `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |
| CHG-S113 | 태양광 모드가 두 커넥터 모두 꺼져 있음. 누설이 없고 온도가 25도이며 고장 난 적도 뜨거웠던 적도 없음. 등록된 카드로 인증된 채(카드는 리더에 없음), 예약은 꺼져 있음. 커넥터 B는 비어 있음. 커넥터 A: 집 한도 30A, 케이블 16A, 마지막 정상값 20A 뒤로 센서가 30초째 이상할 때 시작 버튼을 새로 누름 → 마지막 정상값으로 보고 10A로 충전 (`HomeLimit`=300, `HomeLoad`=-1, `CableA`=160, `CarA`=Wants, `StartBtnA`=참, `StopBtnA`=거짓, `pre(LastLoad)`=200, `pre(BadCount)`=299, `pre(RelayA)`=거짓, `pre(StartSeenA)`=거짓, `CarB`=NoCar, `pre(RestingA)`=거짓, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(UserA)`=1, `pre(CardAgeA)`=100, `pre(LockA)`=거짓, `pre(UserB)`=0, `pre(LockB)`=거짓, `CardId`=0, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatCapA)`=320, `pre(NeedTapA)`=거짓, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatCapB)`=320, `SolarOnA`=거짓, `SolarOnB`=거짓) | `RelayA`=참, `OfferA`=100, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| CHG-S201 | 어느 쪽에도 우선이 걸려 있지 않음. 태양광 모드가 두 커넥터 모두 꺼져 있음. 누설이 없고 온도가 25도이며 고장 난 적도 뜨거웠던 적도 없음. 등록된 카드로 인증된 채(카드는 리더에 없음), 예약은 꺼져 있음. 두 차 모두 다 찬 적이 없음. 집 한도 30A, 다른 전류 10A, 케이블 둘 다 32A. A는 20A를 받아 20A를 쓰며 충전 중. B의 시작 버튼을 새로 누름 → A는 바로 10A로 줄이라고 알리고, B는 전기를 붙일 차례(1초 뒤)를 기다리는 중 표시 (`CarA`=Wants, `CarB`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `StartBtnB`=참, `StopBtnB`=거짓, `HomeLimit`=300, `HomeLoad`=100, `CableA`=320, `CableB`=320, `MeasA`=200, `pre(RelayA)`=참, `pre(OfferA)`=200, `pre(OverCountA)`=0, `pre(RelayB)`=거짓, `pre(StartSeenB)`=거짓, `pre(RestingB)`=거짓, `pre(JoinLeftB)`=0, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(WasFullB)`=거짓, `pre(RefillLeftB)`=0, `pre(UserA)`=1, `pre(LockA)`=참, `pre(RequestA)`=참, `pre(UserB)`=2, `pre(CardAgeB)`=100, `pre(LockB)`=거짓, `CardId`=0, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatCapA)`=320, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatCapB)`=320, `pre(NeedTapB)`=거짓, `SolarOnA`=거짓, `SolarOnB`=거짓, `PrioBtnA`=거짓, `PrioBtnB`=거짓, `pre(PrioA)`=거짓, `pre(PrioB)`=거짓) | `RelayA`=참, `OfferA`=100, `LampA`=Charging, `RelayB`=거짓, `OfferB`=0, `LampB`=Waiting | 승인 · 담당자 · 2026-12-26 |
| CHG-S202 | 어느 쪽에도 우선이 걸려 있지 않음. 태양광 모드가 두 커넥터 모두 꺼져 있음. 누설이 없고 온도가 25도이며 고장 난 적도 뜨거웠던 적도 없음. 등록된 카드로 인증된 채(카드는 리더에 없음), 예약은 꺼져 있음. 위에서 1초가 지남, A가 실제로 줄였는지와 관계없음 → B를 붙여 둘 다 10A로 충전 (`CarA`=Wants, `CarB`=Wants, `StopBtnA`=거짓, `StopBtnB`=거짓, `StartBtnA`=거짓, `StartBtnB`=거짓, `HomeLimit`=300, `HomeLoad`=100, `CableA`=320, `CableB`=320, `MeasA`=200, `pre(RelayA)`=참, `pre(OfferA)`=100, `pre(OverCountA)`=8, `pre(RelayB)`=거짓, `pre(RequestB)`=참, `pre(RestingB)`=거짓, `pre(JoinLeftB)`=1, `pre(WaitCountB)`=0, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(UserA)`=1, `pre(LockA)`=참, `pre(RequestA)`=참, `pre(UserB)`=2, `CardId`=0, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatCapA)`=320, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatCapB)`=320, `SolarOnA`=거짓, `SolarOnB`=거짓, `PrioBtnA`=거짓, `PrioBtnB`=거짓, `pre(PrioA)`=거짓, `pre(PrioB)`=거짓) | `RelayA`=참, `OfferA`=100, `LampA`=Charging, `RelayB`=참, `OfferB`=100, `LampB`=Charging | 승인 · 담당자 · 2026-12-26 |
| CHG-S203 | 태양광 모드가 두 커넥터 모두 꺼져 있음. 누설이 없고 온도가 25도이며 고장 난 적도 뜨거웠던 적도 없음. 등록된 카드로 인증된 채(카드는 리더에 없음), 예약은 꺼져 있음. 두 차 모두 다 찬 적이 없음. 집 한도 50A, 다른 전류 10A, 케이블 A 16A와 B 32A. 두 시작 버튼을 같은 순간에 누름 → A는 바로 16A로 충전, B는 30초를 기다리기 시작하며 기다리는 중 표시 (`CarA`=Wants, `CarB`=Wants, `StopBtnA`=거짓, `StopBtnB`=거짓, `StartBtnA`=참, `StartBtnB`=참, `HomeLimit`=500, `HomeLoad`=100, `CableA`=160, `CableB`=320, `pre(RelayA)`=거짓, `pre(RelayB)`=거짓, `pre(StartSeenA)`=거짓, `pre(StartSeenB)`=거짓, `pre(RestingA)`=거짓, `pre(RestingB)`=거짓, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(RefillLeftA)`=0, `pre(RefillLeftB)`=0, `pre(UserA)`=1, `pre(CardAgeA)`=100, `pre(LockA)`=거짓, `pre(UserB)`=2, `pre(CardAgeB)`=100, `pre(LockB)`=거짓, `CardId`=0, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatCapA)`=320, `pre(NeedTapA)`=거짓, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatCapB)`=320, `pre(NeedTapB)`=거짓, `SolarOnA`=거짓, `SolarOnB`=거짓) | `RelayA`=참, `OfferA`=160, `LampA`=Charging, `RelayB`=거짓, `OfferB`=0, `LampB`=Waiting, `JoinLeftB`=300 | 승인 · 담당자 · 2026-12-26 |
| CHG-S211 | 어느 쪽에도 우선이 걸려 있지 않음. 태양광 모드가 두 커넥터 모두 꺼져 있음. 누설이 없고 온도가 25도이며 고장 난 적도 뜨거웠던 적도 없음. 등록된 카드로 인증된 채(카드는 리더에 없음), 예약은 꺼져 있음. 위에서 30초가 지남 → B도 붙어 둘 다 16A로 충전 (`CarA`=Wants, `CarB`=Wants, `StopBtnA`=거짓, `StopBtnB`=거짓, `StartBtnA`=거짓, `StartBtnB`=거짓, `HomeLimit`=500, `HomeLoad`=100, `CableA`=160, `CableB`=320, `pre(RelayA)`=참, `pre(OfferA)`=160, `pre(OverCountA)`=0, `pre(RelayB)`=거짓, `pre(RequestB)`=참, `pre(RestingB)`=거짓, `pre(JoinLeftB)`=1, `pre(WaitCountB)`=0, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(UserA)`=1, `pre(LockA)`=참, `pre(RequestA)`=참, `pre(UserB)`=2, `CardId`=0, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatCapA)`=320, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatCapB)`=320, `SolarOnA`=거짓, `SolarOnB`=거짓, `PrioBtnA`=거짓, `PrioBtnB`=거짓, `pre(PrioA)`=거짓, `pre(PrioB)`=거짓) | `RelayA`=참, `OfferA`=160, `LampA`=Charging, `RelayB`=참, `OfferB`=160, `LampB`=Charging | 승인 · 담당자 · 2026-12-26 |
| CHG-S204 | 어느 쪽에도 우선이 걸려 있지 않음. 태양광 모드가 두 커넥터 모두 꺼져 있음. 누설이 없고 온도가 25도이며 고장 난 적도 뜨거웠던 적도 없음. 등록된 카드로 인증된 채(카드는 리더에 없음), 예약은 꺼져 있음. 집 한도 30A. 두 대가 6A씩 충전 중 집의 다른 전류가 18.1A가 되어 11.9A만 남음 → 멈추지 않고 둘 다 5.9A로 계속 충전 (`CarA`=Wants, `CarB`=Wants, `StopBtnA`=거짓, `StopBtnB`=거짓, `StartBtnA`=거짓, `StartBtnB`=거짓, `HomeLimit`=300, `HomeLoad`=181, `MeasA`=60, `MeasB`=60, `pre(RelayA)`=참, `pre(OfferA)`=60, `pre(RelayB)`=참, `pre(OfferB)`=60, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(UserA)`=1, `pre(LockA)`=참, `pre(RequestA)`=참, `pre(UserB)`=2, `pre(LockB)`=참, `pre(RequestB)`=참, `CardId`=0, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatCapA)`=320, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatCapB)`=320, `SolarOnA`=거짓, `SolarOnB`=거짓, `PrioBtnA`=거짓, `PrioBtnB`=거짓, `pre(PrioA)`=거짓, `pre(PrioB)`=거짓) | `RelayA`=참, `OfferA`=59, `LampA`=Charging, `RelayB`=참, `OfferB`=59, `LampB`=Charging | 승인 · 담당자 · 2026-12-26 |
| CHG-S205 | 어느 쪽에도 우선이 걸려 있지 않음. 태양광 모드가 두 커넥터 모두 꺼져 있음. 누설이 없고 온도가 25도이며 고장 난 적도 뜨거웠던 적도 없음. 등록된 카드로 인증된 채(카드는 리더에 없음), 예약은 꺼져 있음. 집 한도 30A, 다른 전류 20A라 10A가 남음. A가 10A로 충전 중일 때 B의 시작 버튼을 누르고 1초가 지남 → 둘 다 5A로 충전 (`CarA`=Wants, `CarB`=Wants, `StopBtnA`=거짓, `StopBtnB`=거짓, `StartBtnA`=거짓, `StartBtnB`=거짓, `HomeLimit`=300, `HomeLoad`=200, `pre(RelayA)`=참, `pre(OfferA)`=50, `pre(OverCountA)`=8, `pre(RelayB)`=거짓, `pre(RequestB)`=참, `pre(RestingB)`=거짓, `pre(JoinLeftB)`=1, `pre(WaitCountB)`=0, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(UserA)`=1, `pre(LockA)`=참, `pre(RequestA)`=참, `pre(UserB)`=2, `CardId`=0, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatCapA)`=320, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatCapB)`=320, `SolarOnA`=거짓, `SolarOnB`=거짓, `PrioBtnA`=거짓, `PrioBtnB`=거짓, `pre(PrioA)`=거짓, `pre(PrioB)`=거짓) | `RelayA`=참, `OfferA`=50, `LampA`=Charging, `RelayB`=참, `OfferB`=50, `LampB`=Charging | 승인 · 담당자 · 2026-12-26 |
| CHG-S206 | 태양광 모드가 두 커넥터 모두 꺼져 있음. 누설이 없고 온도가 25도이며 고장 난 적도 뜨거웠던 적도 없음. 등록된 카드로 인증된 채(카드는 리더에 없음), 예약은 꺼져 있음. 집 한도 50A, 다른 전류 10A, 케이블 둘 다 16A. A는 1시간 안의 세 번째 쉼을 시작한 지 1분째이고 여유는 돌아온 지 오래임. B의 시작 버튼을 새로 누름 → B는 바로 16A로 충전하고 A만 기다리는 중 표시 (`CarA`=Wants, `CarB`=Wants, `StopBtnA`=거짓, `StopBtnB`=거짓, `StartBtnA`=거짓, `StartBtnB`=참, `HomeLimit`=500, `HomeLoad`=100, `CableB`=160, `pre(RestingA)`=참, `pre(RequestA)`=참, `pre(RelayA)`=거짓, `pre(LongRestA)`=참, `pre(RestAgeA)`=599, `pre(RelayB)`=거짓, `pre(StartSeenB)`=거짓, `pre(RestingB)`=거짓, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(UserA)`=1, `pre(UserB)`=2, `pre(CardAgeB)`=100, `pre(LockB)`=거짓, `CardId`=0, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatCapA)`=320, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatCapB)`=320, `pre(NeedTapB)`=거짓, `SolarOnA`=거짓, `SolarOnB`=거짓) | `RelayA`=거짓, `LampA`=Waiting, `RelayB`=참, `OfferB`=160, `LampB`=Charging | 승인 · 담당자 · 2026-12-26 |
| CHG-S212 | 어느 쪽에도 우선이 걸려 있지 않음. 태양광 모드가 두 커넥터 모두 꺼져 있음. 누설이 없고 온도가 25도이며 고장 난 적도 뜨거웠던 적도 없음. 등록된 카드로 인증된 채(카드는 리더에 없음), 예약은 꺼져 있음. 두 차 모두 다 찬 적이 없음. 집 한도 30A, 다른 전류 10A, 케이블 둘 다 16A. 두 대가 첫 번째 쉼에서 함께 쉬다가 여유가 10초 이어짐 → A는 바로 16A로 충전, B는 10초를 기다리기 시작하며 기다리는 중 표시 (`CarA`=Wants, `CarB`=Wants, `StopBtnA`=거짓, `StopBtnB`=거짓, `StartBtnA`=거짓, `StartBtnB`=거짓, `HomeLimit`=300, `HomeLoad`=100, `CableA`=160, `CableB`=160, `pre(RestingA)`=참, `pre(RequestA)`=참, `pre(RelayA)`=거짓, `pre(LongRestA)`=거짓, `pre(RestingB)`=참, `pre(RequestB)`=참, `pre(RelayB)`=거짓, `pre(LongRestB)`=거짓, `pre(RoomCount)`=99, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(RefillLeftA)`=0, `pre(RefillLeftB)`=0, `pre(UserA)`=1, `pre(UserB)`=2, `CardId`=0, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatCapA)`=320, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatCapB)`=320, `SolarOnA`=거짓, `SolarOnB`=거짓, `PrioBtnA`=거짓, `PrioBtnB`=거짓, `pre(PrioA)`=거짓, `pre(PrioB)`=거짓) | `RelayA`=참, `OfferA`=160, `LampA`=Charging, `RelayB`=거짓, `OfferB`=0, `LampB`=Waiting, `JoinLeftB`=100 | 승인 · 담당자 · 2026-12-26 |
| CHG-S213 | 태양광 모드가 두 커넥터 모두 꺼져 있음. 누설이 없고 온도가 25도이며 고장 난 적도 뜨거웠던 적도 없음. 예약은 꺼져 있음. 집 한도 30A, 다른 전류 20A, 케이블 16A. 둘 다 5A로 충전 중 B를 시작한 카드를 다시 댐 → B는 끊기고 잠금이 풀려 꽂혀 있음, A는 그 순간 6A가 됨(그 뒤 1초에 1.0A씩 10A까지) (예전에는 정지 버튼) (`CarA`=Wants, `CarB`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `StopBtnB`=거짓, `HomeLimit`=300, `HomeLoad`=200, `CableA`=160, `MeasA`=50, `pre(RelayA)`=참, `pre(OfferA)`=50, `pre(RelayB)`=참, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(UserA)`=1, `pre(LockA)`=참, `pre(RequestA)`=참, `pre(UserB)`=2, `pre(LockB)`=참, `pre(RequestB)`=참, `CardId`=2, `pre(CardSeen)`=0, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatCapA)`=320, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatCapB)`=320, `SolarOnA`=거짓, `SolarOnB`=거짓) | `RelayA`=참, `OfferA`=60, `LampA`=Charging, `RelayB`=거짓, `OfferB`=0, `LampB`=Plugged, `LockB`=거짓 | 승인 · 담당자 · 2026-12-26 |
| CHG-S214 | 누설이 없고 온도가 25도이며 고장 난 적도 뜨거웠던 적도 없음. 등록된 카드로 인증된 채(카드는 리더에 없음), 예약은 꺼져 있음. 두 대가 5.9A씩 충전 중 A의 차가 6A보다 낮은 전류를 받지 못해 준비 안 됨으로 바뀜 → A의 충전은 끝나고 잠긴 채 기다리는 중 표시 (예전에는 꽂혀 있음). 다시 요구해도 시작 버튼을 눌러야 함 (`CarA`=NotReady, `StartBtnA`=거짓, `pre(RelayA)`=참, `pre(OfferA)`=59, `pre(RelayB)`=참, `pre(OfferB)`=59, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(UserA)`=1, `pre(LockA)`=참, `pre(RequestA)`=참, `pre(UserB)`=2, `pre(LockB)`=참, `pre(RequestB)`=참, `CardId`=0, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatCapA)`=320, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatCapB)`=320) | `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting, `RequestA`=거짓 | 승인 · 담당자 · 2026-12-26 |
| CHG-S215 | 태양광 모드가 두 커넥터 모두 꺼져 있음. 등록된 카드로 인증된 채(카드는 리더에 없음), 예약은 꺼져 있음. 쉬는 중이던 A가 세 번째 쉼 1분째에 다시 충전을 요구하고, 옆의 B는 충전 중 → A는 5분을 채울 때까지 기다리는 중 표시 (`CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `pre(CarA)`=NotReady, `pre(RestingA)`=참, `pre(RequestA)`=참, `pre(RelayA)`=거짓, `pre(LongRestA)`=참, `pre(RestAgeA)`=599, `pre(RelayB)`=참, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(UserA)`=1, `pre(UserB)`=2, `pre(LockB)`=참, `pre(RequestB)`=참, `CardId`=0, `SolarOnA`=거짓, `SolarOnB`=거짓) | `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |
| CHG-S207 | 태양광 모드가 두 커넥터 모두 꺼져 있음. 누설이 없고 온도가 25도이며 고장 난 적도 뜨거웠던 적도 없음. 예약은 꺼져 있음. 집 한도 30A, 다른 전류 10A, 케이블 둘 다 32A. 두 대가 10A씩 충전 중 B를 시작한 카드를 다시 댐 → B는 바로 끊기고 잠금이 풀려 꽂혀 있음, A는 계속 충전하며 10A에서 1초에 1.0A씩 올라감(이 순간 10.1A) (예전에는 정지 버튼) (`CarA`=Wants, `CarB`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `StopBtnB`=거짓, `HomeLimit`=300, `HomeLoad`=100, `CableA`=320, `MeasA`=100, `pre(RelayA)`=참, `pre(OfferA)`=100, `pre(RelayB)`=참, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(UserA)`=1, `pre(LockA)`=참, `pre(RequestA)`=참, `pre(UserB)`=2, `pre(LockB)`=참, `pre(RequestB)`=참, `CardId`=2, `pre(CardSeen)`=0, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatCapA)`=320, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatCapB)`=320, `SolarOnA`=거짓, `SolarOnB`=거짓) | `RelayA`=참, `OfferA`=101, `LampA`=Charging, `RelayB`=거짓, `OfferB`=0, `LampB`=Plugged, `LockB`=거짓 | 승인 · 담당자 · 2026-12-26 |
| CHG-S208 | 누설이 없고 온도가 25도이며 고장 상태가 아님. 아직 전기가 통한 적이 없어 잠기지 않은 채, 집의 여유가 모자라 A가 쉬는 중 A의 시작 버튼을 새로 누름 → 취소되어 꽂혀 있음 표시 (`CarA`=Wants, `StartBtnA`=참, `StopBtnA`=거짓, `pre(RestingA)`=참, `pre(StartSeenA)`=거짓, `pre(UserA)`=1, `pre(RequestA)`=참, `pre(UserB)`=2, `pre(CardAgeB)`=100, `pre(LockB)`=거짓, `CardId`=0, `pre(LockA)`=거짓, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(NeedTapA)`=거짓) | `RelayA`=거짓, `OfferA`=0, `LampA`=Plugged | 승인 · 담당자 · 2026-12-26 |
| CHG-S209 | 태양광 모드가 두 커넥터 모두 꺼져 있음. 등록된 카드로 인증된 채(카드는 리더에 없음), 예약은 꺼져 있음. 커넥터 B는 비어 있음. A가 1시간 안의 세 번째 쉼을 시작한 지 4분 59.9초이고 여유 10A가 10초 넘게 이어짐, 버튼은 누르지 않음 → 아직 기다리는 중 (`CarB`=NoCar, `CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `HomeLimit`=300, `HomeLoad`=200, `pre(RestingA)`=참, `pre(RequestA)`=참, `pre(RelayA)`=거짓, `pre(LongRestA)`=참, `pre(RestAgeA)`=2998, `pre(RoomCount)`=100, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(UserA)`=1, `pre(UserB)`=0, `pre(LockB)`=거짓, `CardId`=0, `SolarOnA`=거짓, `SolarOnB`=거짓) | `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |
| CHG-S210 | 태양광 모드가 두 커넥터 모두 꺼져 있음. 누설이 없고 온도가 25도이며 고장 난 적도 뜨거웠던 적도 없음. 등록된 카드로 인증된 채(카드는 리더에 없음), 예약은 꺼져 있음. 위에서 딱 5분이 됨, 케이블 16A → 저절로 10A로 충전 (`CarB`=NoCar, `CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `HomeLimit`=300, `HomeLoad`=200, `CableA`=160, `pre(RestingA)`=참, `pre(RequestA)`=참, `pre(RelayA)`=거짓, `pre(LongRestA)`=참, `pre(RestAgeA)`=2999, `pre(RoomCount)`=100, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(UserA)`=1, `pre(UserB)`=0, `pre(LockB)`=거짓, `CardId`=0, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatCapA)`=320, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatCapB)`=320, `SolarOnA`=거짓, `SolarOnB`=거짓) | `RelayA`=참, `OfferA`=100, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| CHG-S301 | 누설이 없고 온도가 25도이며 고장 난 적도 뜨거웠던 적도 없음. 등록된 카드로 인증된 채(카드는 리더에 없음), 예약 23:00~07:00, 커넥터 B는 비어 있음, 집 한도 30A에 집의 다른 전류 10A, 케이블 16A. 꽂아 둔 A의 차가 요구하고 있고 버튼은 누르지 않음, 23:00이 됨 → 바로 16A로 충전, 충전 중 표시 (`SchedOnA`=참, `SchedStartA`=1380, `SchedEndA`=420, `Clock`=1380, `CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `HomeLimit`=300, `HomeLoad`=100, `CableA`=160, `CarB`=NoCar, `pre(SkipA)`=거짓, `pre(RelayA)`=거짓, `pre(RequestA)`=거짓, `pre(RestingA)`=거짓, `pre(UserA)`=1, `pre(CardAgeA)`=100, `pre(LockA)`=거짓, `pre(UserB)`=0, `pre(LockB)`=거짓, `CardId`=0, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatCapA)`=320, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatCapB)`=320) | `RelayA`=참, `OfferA`=160, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| CHG-S302 | 어느 쪽에도 우선이 걸려 있지 않음. 등록된 카드로 인증된 채(카드는 리더에 없음), 예약 23:00~07:00, 차가 덜 찬 채 충전 중에 07:00이 됨, 버튼은 누르지 않음 → 바로 끊기고 다음 날 예약을 기다리는 중 표시 (`SchedOnA`=참, `SchedStartA`=1380, `SchedEndA`=420, `Clock`=420, `CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `pre(RelayA)`=참, `pre(RestingA)`=거짓, `pre(WindowA)`=참, `pre(UserA)`=1, `pre(LockA)`=참, `pre(RequestA)`=참, `pre(UserB)`=2, `pre(CardAgeB)`=100, `pre(LockB)`=거짓, `CardId`=0, `PrioBtnA`=거짓, `PrioBtnB`=거짓, `pre(PrioA)`=거짓, `pre(PrioB)`=거짓) | `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |
| CHG-S303 | 어느 쪽에도 우선이 걸려 있지 않음. 태양광 모드가 두 커넥터 모두 꺼져 있음. 등록된 카드로 인증된 채(카드는 리더에 없음), 예약 23:00~07:00, 낮 12:00에 꽂아 둔 차가 요구하고 있고 시작 버튼을 새로 누름 → 충전하지 않고 기다리는 중 표시 (`SchedOnA`=참, `SchedStartA`=1380, `SchedEndA`=420, `Clock`=720, `CarA`=Wants, `StartBtnA`=참, `StopBtnA`=거짓, `pre(StartSeenA)`=거짓, `pre(RestingA)`=거짓, `pre(UserA)`=1, `pre(CardAgeA)`=100, `pre(LockA)`=거짓, `pre(UserB)`=2, `pre(CardAgeB)`=100, `pre(LockB)`=거짓, `CardId`=0, `SolarOnA`=거짓, `SolarOnB`=거짓, `PrioBtnA`=거짓, `PrioBtnB`=거짓, `pre(PrioA)`=거짓, `pre(PrioB)`=거짓) | `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |
| CHG-S304 | 누설이 없고 온도가 25도이며 고장 상태가 아님. 등록된 카드로 인증된 채(카드는 리더에 없음), 예약 23:00~07:00, 23:00이 되었는데 집 한도 30A에 집의 다른 전류가 24.1A라 5.9A만 남음, 버튼은 누르지 않음 → 충전하지 않고 기다리는 중 표시 (10분이 지나도 같음) (`SchedOnA`=참, `SchedStartA`=1380, `SchedEndA`=420, `Clock`=1380, `CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `HomeLimit`=300, `HomeLoad`=241, `pre(SkipA)`=거짓, `pre(RelayA)`=거짓, `pre(RequestA)`=거짓, `pre(RestingA)`=거짓, `pre(UserA)`=1, `pre(CardAgeA)`=100, `pre(LockA)`=거짓, `pre(UserB)`=2, `pre(CardAgeB)`=100, `pre(LockB)`=거짓, `CardId`=0, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(NeedTapA)`=거짓) | `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |
| CHG-S305 | 누설이 없고 온도가 25도이며 고장 난 적도 뜨거웠던 적도 없음. 시작할 때 댄 카드를 떼지 않은 채 예약 23:00~07:00, 01:00에 충전 중 정지 버튼을 누름 → 바로 끊기고 잠긴 채 기다리는 중 표시 (예전에는 꽂혀 있음) (`SchedOnA`=참, `SchedStartA`=1380, `SchedEndA`=420, `Clock`=60, `CarA`=Wants, `StopBtnA`=참, `pre(RelayA)`=참, `pre(UserA)`=1, `pre(LockA)`=참, `pre(RequestA)`=참, `pre(UserB)`=2, `pre(CardAgeB)`=100, `pre(LockB)`=거짓, `CardId`=1, `pre(CardSeen)`=1, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatCapA)`=320, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatCapB)`=320) | `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |
| CHG-S306 | 등록된 카드로 인증된 채(카드는 리더에 없음), 예약 23:00~07:00, 저녁에 정지 버튼을 눌렀다 뗐고(예약 건너뜀) 예약 시각은 바꾸지 않은 채 23:00이 됨, 차는 요구하고 버튼은 누르지 않음 → 그날 밤은 충전하지 않고 꽂혀 있음 표시 (`SchedOnA`=참, `SchedStartA`=1380, `SchedEndA`=420, `Clock`=1380, `CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `pre(SkipA)`=참, `pre(RequestA)`=거짓, `pre(RelayA)`=거짓, `pre(RestingA)`=거짓, `pre(SchedStartA)`=1380, `pre(SchedEndA)`=420, `pre(UserA)`=1, `pre(CardAgeA)`=100, `pre(LockA)`=거짓, `pre(UserB)`=2, `pre(CardAgeB)`=100, `pre(LockB)`=거짓, `CardId`=0) | `RelayA`=거짓, `OfferA`=0, `LampA`=Plugged | 승인 · 담당자 · 2026-12-26 |
| CHG-S307 | 누설이 없고 온도가 25도이며 고장 난 적도 뜨거웠던 적도 없음. 등록된 카드로 인증된 채(카드는 리더에 없음), 예약 23:00~07:00, 예약으로 충전하던 차가 잠시 멈췄다가 02:00에 다시 요구함, 예약 시각은 그대로이고 버튼은 누르지 않음 → 그날 밤은 다시 충전하지 않고 잠긴 채 기다리는 중 표시 (예전에는 꽂혀 있음) (`SchedOnA`=참, `SchedStartA`=1380, `SchedEndA`=420, `Clock`=120, `CarA`=Wants, `pre(CarA)`=NotReady, `StartBtnA`=거짓, `StopBtnA`=거짓, `pre(SkipA)`=참, `pre(RequestA)`=거짓, `pre(RelayA)`=거짓, `pre(RestingA)`=거짓, `pre(SchedStartA)`=1380, `pre(SchedEndA)`=420, `pre(UserA)`=1, `pre(CardAgeA)`=100, `pre(LockA)`=참, `pre(UserB)`=2, `pre(CardAgeB)`=100, `pre(LockB)`=거짓, `CardId`=0, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatCapA)`=320, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatCapB)`=320) | `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |
| CHG-S308 | 어느 쪽에도 우선이 걸려 있지 않음. 등록된 카드로 인증된 채(카드는 리더에 없음), 시작 시각과 끝 시각을 모두 23:00으로 해 둠, 23:00이 됨, 차는 요구하고 버튼은 누르지 않음 → 충전하지 않고 꽂혀 있음 표시 (`SchedOnA`=참, `SchedStartA`=1380, `SchedEndA`=1380, `Clock`=1380, `CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `pre(UserA)`=1, `pre(CardAgeA)`=100, `pre(LockA)`=거짓, `pre(UserB)`=2, `pre(CardAgeB)`=100, `pre(LockB)`=거짓, `CardId`=0, `PrioBtnA`=거짓, `PrioBtnB`=거짓, `pre(PrioA)`=거짓, `pre(PrioB)`=거짓) | `RelayA`=거짓, `OfferA`=0, `LampA`=Plugged | 승인 · 담당자 · 2026-12-26 |
| CHG-S309 | 태양광 모드가 두 커넥터 모두 꺼져 있음. 누설이 없고 온도가 25도이며 고장 난 적도 뜨거웠던 적도 없음. 등록된 카드로 인증된 채(카드는 리더에 없음), 예약 없음, 집 한도 40A에 집의 다른 전류 0A, 케이블 20A 둘. 두 대가 20A씩 충전 중 B가 25A를 쓰기 시작함 → B만 바로 끊기고 잠긴 채 기다리는 중 표시 (예전에는 꽂혀 있음), A는 20A 그대로 충전 (`SchedOnA`=거짓, `SchedOnB`=거짓, `HomeLimit`=400, `HomeLoad`=0, `CableA`=200, `CableB`=200, `CarA`=Wants, `CarB`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `StartBtnB`=거짓, `StopBtnB`=거짓, `MeasA`=200, `MeasB`=250, `pre(RelayA)`=참, `pre(RelayB)`=참, `pre(OfferA)`=200, `pre(OfferB)`=200, `pre(ObeyedA)`=200, `pre(ObeyedB)`=200, `pre(OverCountA)`=0, `pre(OverCountB)`=0, `pre(UserA)`=1, `pre(LockA)`=참, `pre(RequestA)`=참, `pre(UserB)`=2, `pre(LockB)`=참, `pre(RequestB)`=참, `CardId`=0, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatCapA)`=320, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatCapB)`=320, `SolarOnA`=거짓, `SolarOnB`=거짓) | `RelayA`=참, `OfferA`=200, `LampA`=Charging, `RelayB`=거짓, `OfferB`=0, `LampB`=Waiting | 승인 · 담당자 · 2026-12-26 |
| CHG-S310 | 태양광 모드가 두 커넥터 모두 꺼져 있음. 누설이 없고 온도가 25도이며 고장 난 적도 뜨거웠던 적도 없음. 등록된 카드로 인증된 채(카드는 리더에 없음), 예약 23:00~07:00, 다 찼던 A의 차가 23:00에 다시 요구하고 있고 버튼은 누르지 않음. B가 옆에서 20A 여유를 혼자 쓰며 16A로 충전 중 → A는 기다리는 중 표시로 10분 뒤에 붙고, 그동안 B는 16A 그대로 (`SchedOnA`=참, `SchedStartA`=1380, `SchedEndA`=420, `Clock`=1380, `SchedOnB`=거짓, `HomeLimit`=300, `HomeLoad`=100, `CableA`=160, `CableB`=160, `CarA`=Wants, `CarB`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `StartBtnB`=거짓, `StopBtnB`=거짓, `MeasB`=160, `pre(WasFullA)`=참, `pre(SkipA)`=거짓, `pre(RelayA)`=거짓, `pre(RequestA)`=거짓, `pre(RestingA)`=거짓, `pre(JoinLeftA)`=0, `pre(RelayB)`=참, `pre(OfferB)`=160, `pre(UserA)`=1, `pre(CardAgeA)`=100, `pre(LockA)`=거짓, `pre(UserB)`=2, `pre(LockB)`=참, `pre(RequestB)`=참, `CardId`=0, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatCapA)`=320, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatCapB)`=320, `SolarOnA`=거짓, `SolarOnB`=거짓) | `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting, `JoinLeftA`=6000, `RelayB`=참, `OfferB`=160, `LampB`=Charging | 승인 · 담당자 · 2026-12-26 |
| CHG-S311 | 태양광 모드가 두 커넥터 모두 꺼져 있음. 누설이 없고 온도가 25도이며 고장 난 적도 뜨거웠던 적도 없음. 등록된 카드로 인증된 채(카드는 리더에 없음), 예약 없음, 집 한도 40A에 집의 다른 전류 0A, 케이블 20A 둘. 두 대가 20A씩 충전 중 B의 측정값이 0.1초 동안 21.1A가 됨 → B만 바로 끊기고 잠긴 채 기다리는 중 표시 (예전에는 꽂혀 있음), A는 20A 그대로 충전 (`SchedOnA`=거짓, `SchedOnB`=거짓, `HomeLimit`=400, `HomeLoad`=0, `CableA`=200, `CableB`=200, `CarA`=Wants, `CarB`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `StartBtnB`=거짓, `StopBtnB`=거짓, `MeasA`=200, `MeasB`=211, `pre(RelayA)`=참, `pre(RelayB)`=참, `pre(OfferA)`=200, `pre(OfferB)`=200, `pre(ObeyedA)`=200, `pre(ObeyedB)`=200, `pre(OverCountA)`=0, `pre(OverCountB)`=0, `pre(UserA)`=1, `pre(LockA)`=참, `pre(RequestA)`=참, `pre(UserB)`=2, `pre(LockB)`=참, `pre(RequestB)`=참, `CardId`=0, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatCapA)`=320, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatCapB)`=320, `SolarOnA`=거짓, `SolarOnB`=거짓) | `RelayA`=참, `OfferA`=200, `LampA`=Charging, `RelayB`=거짓, `OfferB`=0, `LampB`=Waiting | 승인 · 담당자 · 2026-12-26 |
| CHG-S312 | 태양광 모드가 두 커넥터 모두 꺼져 있음. 누설이 없고 온도가 25도이며 고장 난 적도 뜨거웠던 적도 없음. 등록된 카드로 인증된 채(카드는 리더에 없음), 예약 없음, 집 한도 40A에 집의 다른 전류 0A, 케이블 20A 둘. 20A씩 내주는 중 A는 10A만 쓰고 B가 22A를 쓰기 시작함(실제 합은 32A) → 바로 끊지 않고 둘 다 20A 그대로 충전 (`SchedOnA`=거짓, `SchedOnB`=거짓, `HomeLimit`=400, `HomeLoad`=0, `CableA`=200, `CableB`=200, `CarA`=Wants, `CarB`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `StartBtnB`=거짓, `StopBtnB`=거짓, `MeasA`=100, `MeasB`=220, `pre(RelayA)`=참, `pre(RelayB)`=참, `pre(OfferA)`=200, `pre(OfferB)`=200, `pre(ObeyedA)`=200, `pre(ObeyedB)`=200, `pre(OverCountA)`=0, `pre(OverCountB)`=0, `pre(UserA)`=1, `pre(LockA)`=참, `pre(RequestA)`=참, `pre(UserB)`=2, `pre(LockB)`=참, `pre(RequestB)`=참, `CardId`=0, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatCapA)`=320, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatCapB)`=320, `SolarOnA`=거짓, `SolarOnB`=거짓) | `RelayA`=참, `OfferA`=200, `LampA`=Charging, `RelayB`=참, `OfferB`=200, `LampB`=Charging | 승인 · 담당자 · 2026-12-26 |
| CHG-S313 | 태양광 모드가 두 커넥터 모두 꺼져 있음. 누설이 없고 온도가 25도이며 고장 난 적도 뜨거웠던 적도 없음. 등록된 카드로 인증된 채(카드는 리더에 없음), 예약 없음, 집의 여유 8A. A 옆에 새로 붙어 처음부터 4A를 받은 B의 차가 6A를 씀, A는 4A를 씀 → B만 바로 끊기고 잠긴 채 기다리는 중 표시 (예전에는 꽂혀 있음), A는 바로 6A로 올라감 (`SchedOnA`=거짓, `SchedOnB`=거짓, `HomeLimit`=300, `HomeLoad`=220, `CableA`=160, `CableB`=160, `CarA`=Wants, `CarB`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `StartBtnB`=거짓, `StopBtnB`=거짓, `MeasA`=40, `MeasB`=60, `pre(RelayA)`=참, `pre(RelayB)`=참, `pre(OfferA)`=40, `pre(OfferB)`=40, `pre(ObeyedA)`=40, `pre(ObeyedB)`=40, `pre(OverCountA)`=0, `pre(OverCountB)`=0, `pre(UserA)`=1, `pre(LockA)`=참, `pre(RequestA)`=참, `pre(UserB)`=2, `pre(LockB)`=참, `pre(RequestB)`=참, `CardId`=0, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatCapA)`=320, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatCapB)`=320, `SolarOnA`=거짓, `SolarOnB`=거짓) | `RelayA`=참, `OfferA`=60, `LampA`=Charging, `RelayB`=거짓, `OfferB`=0, `LampB`=Waiting | 승인 · 담당자 · 2026-12-26 |
| CHG-S314 | 태양광 모드가 두 커넥터 모두 꺼져 있음. 누설이 없고 온도가 25도이며 고장 난 적도 뜨거웠던 적도 없음. 등록된 카드로 인증된 채(카드는 리더에 없음), 예약 없음, 집 한도 40A에 집의 다른 전류 0A, 케이블 20A 둘. 20A씩 내주는 중 A는 10A만 쓰고 B가 22A를 쓴 지 5초를 넘김(실제 합은 32A) → B만 끊기고 잠긴 채 기다리는 중 표시 (예전에는 꽂혀 있음), A는 20A 그대로 (`SchedOnA`=거짓, `SchedOnB`=거짓, `HomeLimit`=400, `HomeLoad`=0, `CableA`=200, `CableB`=200, `CarA`=Wants, `CarB`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `StartBtnB`=거짓, `StopBtnB`=거짓, `MeasA`=100, `MeasB`=220, `pre(RelayA)`=참, `pre(RelayB)`=참, `pre(OfferA)`=200, `pre(OfferB)`=200, `pre(ObeyedA)`=200, `pre(ObeyedB)`=200, `pre(OverCountA)`=0, `pre(OverCountB)`=50, `pre(UserA)`=1, `pre(LockA)`=참, `pre(RequestA)`=참, `pre(UserB)`=2, `pre(LockB)`=참, `pre(RequestB)`=참, `CardId`=0, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatCapA)`=320, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatCapB)`=320, `SolarOnA`=거짓, `SolarOnB`=거짓) | `RelayA`=참, `OfferA`=200, `LampA`=Charging, `RelayB`=거짓, `OfferB`=0, `LampB`=Waiting | 승인 · 담당자 · 2026-12-26 |
| CHG-S401 | 등록된 카드를 대지 않은 채 차를 꽂고 시작 버튼을 새로 누름 → 충전하지 않고 잠그지 않음 (`CarA`=Wants, `CardId`=0, `StartBtnA`=참, `StopBtnA`=거짓, `pre(FinishedA)`=거짓, `pre(LockA)`=거짓, `pre(RequestA)`=거짓, `pre(StartSeenA)`=거짓, `pre(UserA)`=0) | `LockA`=거짓, `RelayA`=거짓, `UserA`=0 | 승인 · 담당자 · 2026-12-26 |
| CHG-S402 | 태양광 모드가 두 커넥터 모두 꺼져 있음. 누설이 없고 온도가 25도이며 고장 난 적도 뜨거웠던 적도 없음. 예약 없음, 집 한도 30A에 집의 다른 전류 10A, 케이블 16A. 카드를 대고 딱 10분 뒤 시작 버튼을 누름 → 바로 16A로 충전하고 잠김 (`pre(RelayA)`=거짓, `pre(RequestA)`=거짓, `pre(RestingA)`=거짓, `pre(LockA)`=거짓, `CarB`=NoCar, `pre(LockB)`=거짓, `pre(UserB)`=0, `SchedOnA`=거짓, `SchedOnB`=거짓, `HomeLimit`=300, `HomeLoad`=100, `CableA`=160, `CarA`=Wants, `CardId`=0, `pre(AwaitingA)`=거짓, `StopBtnA`=거짓, `StartBtnA`=참, `pre(StartSeenA)`=거짓, `pre(UserA)`=1, `pre(CardAgeA)`=5999, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatCapA)`=320, `pre(NeedTapA)`=거짓, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatCapB)`=320, `SolarOnA`=거짓, `SolarOnB`=거짓) | `RelayA`=참, `OfferA`=160, `LampA`=Charging, `LockA`=참 | 승인 · 담당자 · 2026-12-26 |
| CHG-S403 | 예약 없음. 카드를 대고 10분하고 0.1초 뒤에 처음 시작 버튼을 누름 → 카드는 없던 것이 되어 충전하지 않고 꽂혀 있음 표시 (`CableA`=160, `CarA`=Wants, `CarB`=NoCar, `CardId`=0, `HomeLimit`=300, `HomeLoad`=100, `SchedOnA`=거짓, `SchedOnB`=거짓, `StartBtnA`=참, `StopBtnA`=거짓, `pre(ArmedA)`=거짓, `pre(AwaitingA)`=거짓, `pre(CardAgeA)`=6000, `pre(LockA)`=거짓, `pre(LockB)`=거짓, `pre(RelayA)`=거짓, `pre(RequestA)`=거짓, `pre(RestingA)`=거짓, `pre(StartSeenA)`=거짓, `pre(UserA)`=1, `pre(UserB)`=0) | `LampA`=Plugged, `LockA`=거짓, `RelayA`=거짓, `UserA`=0 | 승인 · 담당자 · 2026-12-26 |
| CHG-S404 | 태양광 모드가 두 커넥터 모두 꺼져 있음. 누설이 없고 온도가 25도이며 고장 난 적도 뜨거웠던 적도 없음. 예약 없음, 집 한도 30A에 집의 다른 전류 10A, 케이블 16A. A가 카드 1로 16A 충전 중인데 다른 사람이 카드 없이 정지 버튼을 누름 → 끊기지 않고 16A로 계속 충전, 잠긴 채 (`pre(RelayA)`=참, `pre(RequestA)`=참, `pre(LockA)`=참, `pre(UserA)`=1, `pre(RestingA)`=거짓, `pre(OfferA)`=160, `pre(OverCountA)`=0, `SchedOnA`=거짓, `SchedOnB`=거짓, `HomeLimit`=300, `HomeLoad`=100, `CableA`=160, `CarB`=NoCar, `pre(LockB)`=거짓, `pre(UserB)`=0, `pre(RelayB)`=거짓, `CarA`=Wants, `CardId`=0, `StartBtnA`=거짓, `StopBtnA`=참, `MeasA`=160, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatCapA)`=320, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatCapB)`=320, `SolarOnA`=거짓, `SolarOnB`=거짓) | `RelayA`=참, `OfferA`=160, `LampA`=Charging, `LockA`=참 | 승인 · 담당자 · 2026-12-26 |
| CHG-S405 | 예약 없음. A가 카드 1로 충전 중 카드 1을 다시 댐, 버튼은 누르지 않음 → 바로 끊기고 잠금이 풀리며 꽂혀 있음 표시, 카드 1의 인증은 남음 (`SchedOnA`=거짓, `SchedOnB`=거짓, `pre(RelayA)`=참, `pre(RequestA)`=참, `pre(LockA)`=참, `pre(UserA)`=1, `CarA`=Wants, `CardId`=1, `pre(CardSeen)`=0) | `RelayA`=거짓, `OfferA`=0, `LampA`=Plugged, `LockA`=거짓, `UserA`=1 | 승인 · 담당자 · 2026-12-26 |
| CHG-S406 | 다 차서 끊기고 아직 잠긴 채 완료 표시이던 A에 시작할 때 댄 카드를 다시 댐 → 잠금이 풀리고 완료 표시는 그대로 (`CarA`=Full, `CardId`=1, `pre(CardSeen)`=0, `pre(UserA)`=1, `pre(LockA)`=참) | `RelayA`=거짓, `LampA`=Done, `LockA`=거짓 | 승인 · 담당자 · 2026-12-26 |
| CHG-S407 | 예약 23:00~07:00, 커넥터 B는 비어 있음. 20:00에 차를 꽂고 카드만 대고 시작 버튼은 누르지 않음, 23:00이 됨 → 카드는 이미 없던 것이 되어 충전하지 않고 꽂혀 있음 표시 (`SchedOnA`=참, `SchedStartA`=1380, `SchedEndA`=420, `Clock`=1380, `CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `CardId`=0, `pre(SkipA)`=거짓, `pre(RelayA)`=거짓, `pre(RequestA)`=거짓, `pre(RestingA)`=거짓, `pre(LockA)`=거짓, `CarB`=NoCar, `pre(LockB)`=거짓, `pre(UserB)`=0, `HomeLimit`=300, `HomeLoad`=100, `CableA`=160, `pre(UserA)`=1, `pre(CardAgeA)`=6001, `pre(ArmedA)`=거짓) | `RelayA`=거짓, `LampA`=Plugged, `UserA`=0, `LockA`=거짓 | 승인 · 담당자 · 2026-12-26 |
| CHG-S408 | 예약 23:00~07:00, 차만 꽂고 카드는 대지 않은 채 23:00이 됨 → 충전하지 않고 꽂혀 있음 표시 (`SchedOnA`=참, `SchedStartA`=1380, `SchedEndA`=420, `Clock`=1380, `CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `CardId`=0, `pre(SkipA)`=거짓, `pre(RelayA)`=거짓, `pre(RequestA)`=거짓, `pre(RestingA)`=거짓, `pre(LockA)`=거짓, `pre(UserA)`=0) | `RelayA`=거짓, `LampA`=Plugged, `LockA`=거짓 | 승인 · 담당자 · 2026-12-26 |
| CHG-S409 | 태양광 모드가 두 커넥터 모두 꺼져 있음. 누설이 없고 온도가 25도이며 고장 난 적도 뜨거웠던 적도 없음. 예약 없음, 두 커넥터에 모두 차가 꽂혀 있고 카드 5를 대어 둠(둘 다 카드 5로 걸림), 집 한도 30A에 집의 다른 전류 10A, 케이블 B 16A. B의 시작 버튼을 새로 누름 → B만 카드 5로 16A 충전하고 잠김, A는 카드가 지워져 꽂혀 있음 표시 (`SchedOnA`=거짓, `SchedOnB`=거짓, `pre(RelayA)`=거짓, `pre(RequestA)`=거짓, `pre(RestingA)`=거짓, `pre(LockA)`=거짓, `pre(RelayB)`=거짓, `pre(RequestB)`=거짓, `pre(RestingB)`=거짓, `pre(LockB)`=거짓, `pre(AwaitingA)`=거짓, `pre(AwaitingB)`=거짓, `pre(UserA)`=5, `pre(UserB)`=5, `pre(CardAgeA)`=100, `pre(CardAgeB)`=100, `CardId`=0, `CarA`=Wants, `CarB`=Wants, `HomeLimit`=300, `HomeLoad`=100, `CableB`=160, `StartBtnA`=거짓, `StopBtnA`=거짓, `StartBtnB`=참, `StopBtnB`=거짓, `pre(StartSeenB)`=거짓, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatCapA)`=320, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatCapB)`=320, `pre(NeedTapB)`=거짓, `SolarOnA`=거짓, `SolarOnB`=거짓) | `RelayA`=거짓, `UserA`=0, `LampA`=Plugged, `RelayB`=참, `OfferB`=160, `UserB`=5, `LockB`=참 | 승인 · 담당자 · 2026-12-26 |
| CHG-S410 | 누설이 없고 온도가 25도이며 고장 난 적도 뜨거웠던 적도 없음. 예약 없음. 충전하다가 집의 여유가 모자라 쉬는 A의 시작 버튼을 다른 사람이 카드 없이 새로 누름 → 취소되고 잠긴 채 기다리는 중 표시 (`SchedOnA`=거짓, `SchedOnB`=거짓, `CarA`=Wants, `CardId`=0, `StartBtnA`=참, `StopBtnA`=거짓, `pre(StartSeenA)`=거짓, `pre(RestingA)`=참, `pre(RequestA)`=참, `pre(RelayA)`=거짓, `pre(LockA)`=참, `pre(UserA)`=1, `HomeLimit`=300, `HomeLoad`=250, `pre(FinishedA)`=거짓, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatCapA)`=320, `pre(NeedTapA)`=거짓, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatCapB)`=320) | `RelayA`=거짓, `LampA`=Waiting, `RestingA`=거짓, `RequestA`=거짓, `LockA`=참 | 승인 · 담당자 · 2026-12-26 |
| CHG-S411 | 태양광 모드가 두 커넥터 모두 꺼져 있음. 누설이 없고 온도가 25도이며 고장 난 적도 뜨거웠던 적도 없음. 예약 23:00~07:00, 커넥터 B는 비어 있음, 집 한도 30A에 집의 다른 전류 10A, 케이블 16A. 카드 1을 대고 시작 버튼까지 눌러 걸어 두고 낮에 예약 시각을 기다리던 A의 예약을 끔 → 바로 16A로 충전하고 잠김 (신고 4-1) (`SchedOnA`=거짓, `CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `CardId`=0, `pre(RelayA)`=거짓, `pre(RequestA)`=거짓, `pre(RestingA)`=거짓, `pre(LockA)`=거짓, `CarB`=NoCar, `pre(LockB)`=거짓, `pre(UserB)`=0, `HomeLimit`=300, `HomeLoad`=100, `CableA`=160, `pre(AwaitingA)`=참, `pre(UserA)`=1, `pre(CardAgeA)`=6001, `pre(ArmedA)`=참, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatCapA)`=320, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatCapB)`=320, `SolarOnA`=거짓, `SolarOnB`=거짓) | `RelayA`=참, `OfferA`=160, `LampA`=Charging, `LockA`=참 | 승인 · 담당자 · 2026-12-26 |
| CHG-S412 | 누설이 없고 온도가 25도이며 고장 난 적도 뜨거웠던 적도 없음. 예약 23:00~07:00, 커넥터 B는 비어 있음, 집 한도 30A에 집의 다른 전류 10A, 케이블 16A. 20:00에 카드를 대고 시작 버튼까지 눌러 걸어 둔 A, 23:00이 됨 → 바로 16A로 충전하고 잠김 (`SchedOnA`=참, `SchedStartA`=1380, `SchedEndA`=420, `Clock`=1380, `CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `CardId`=0, `pre(SkipA)`=거짓, `pre(RelayA)`=거짓, `pre(RequestA)`=거짓, `pre(RestingA)`=거짓, `pre(LockA)`=거짓, `CarB`=NoCar, `pre(LockB)`=거짓, `pre(UserB)`=0, `HomeLimit`=300, `HomeLoad`=100, `CableA`=160, `pre(UserA)`=1, `pre(CardAgeA)`=6001, `pre(ArmedA)`=참, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatCapA)`=320, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatCapB)`=320) | `RelayA`=참, `OfferA`=160, `LampA`=Charging, `LockA`=참 | 승인 · 담당자 · 2026-12-26 |
| CHG-S413 | 누설이 없고 온도가 25도이며 고장 난 적도 뜨거웠던 적도 없음. A만 예약 23:00~07:00, 두 커넥터에 모두 인증 없는 차가 꽂혀 있고 22:55에 카드 5만 댐, 집 한도 30A에 집의 다른 전류 10A, 케이블 A 16A. 버튼 없이 23:00이 됨 → A의 카드로 정해져 A가 16A로 충전하고 잠김, B에서는 카드가 지워지고 꽂혀 있음 표시 (`SchedOnA`=참, `SchedOnB`=거짓, `pre(RelayA)`=거짓, `pre(RequestA)`=거짓, `pre(RestingA)`=거짓, `pre(LockA)`=거짓, `pre(RelayB)`=거짓, `pre(RequestB)`=거짓, `pre(RestingB)`=거짓, `pre(LockB)`=거짓, `pre(AwaitingA)`=거짓, `pre(AwaitingB)`=거짓, `pre(UserA)`=5, `pre(UserB)`=5, `pre(CardAgeA)`=3000, `pre(CardAgeB)`=3000, `CardId`=0, `CarA`=Wants, `CarB`=Wants, `HomeLimit`=300, `HomeLoad`=100, `StartBtnA`=거짓, `StopBtnA`=거짓, `StartBtnB`=거짓, `StopBtnB`=거짓, `SchedStartA`=1380, `SchedEndA`=420, `pre(SkipA)`=거짓, `CableA`=160, `Clock`=1380, `pre(WindowA)`=거짓, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatCapA)`=320, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatCapB)`=320) | `RelayA`=참, `OfferA`=160, `UserA`=5, `LockA`=참, `RelayB`=거짓, `UserB`=0, `LampB`=Plugged | 승인 · 담당자 · 2026-12-26 |
| CHG-S416 | 누설이 없고 온도가 25도이며 고장 난 적도 뜨거웠던 적도 없음. 예약 23:00~07:00, 커넥터 B는 비어 있음, 집 한도 30A에 집의 다른 전류 10A, 케이블 16A. 전날 밤 덜 찬 채 끝나 잠긴 A가 카드도 버튼도 없이 다음 날 23:00이 됨 → 저절로 16A로 충전 (`SchedOnA`=참, `SchedStartA`=1380, `SchedEndA`=420, `Clock`=1380, `CarA`=Wants, `CardId`=0, `StartBtnA`=거짓, `StopBtnA`=거짓, `pre(SkipA)`=거짓, `pre(RelayA)`=거짓, `pre(RequestA)`=거짓, `pre(RestingA)`=거짓, `pre(LockA)`=참, `pre(UserA)`=1, `pre(CardAgeA)`=6001, `CarB`=NoCar, `pre(LockB)`=거짓, `pre(UserB)`=0, `HomeLimit`=300, `HomeLoad`=100, `CableA`=160, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatCapA)`=320, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatCapB)`=320) | `RelayA`=참, `OfferA`=160, `LampA`=Charging, `LockA`=참 | 승인 · 담당자 · 2026-12-26 |
| CHG-S417 | 누설이 없고 온도가 25도이며 고장 난 적도 뜨거웠던 적도 없음. 예약 23:00~07:00, 커넥터 B는 비어 있음, 집 한도 30A에 집의 다른 전류 10A, 케이블 16A. 전날 밤 덜 찬 채 끝난 뒤 주인이 카드로 잠금을 풀고 꽂아 둔 A가 카드도 버튼도 없이 다음 날 23:00이 됨 → 저절로 16A로 충전 (`SchedOnA`=참, `SchedStartA`=1380, `SchedEndA`=420, `Clock`=1380, `CarA`=Wants, `CardId`=0, `StartBtnA`=거짓, `StopBtnA`=거짓, `pre(SkipA)`=거짓, `pre(RelayA)`=거짓, `pre(RequestA)`=거짓, `pre(RestingA)`=거짓, `pre(LockA)`=거짓, `pre(UserA)`=1, `pre(CardAgeA)`=6001, `CarB`=NoCar, `pre(LockB)`=거짓, `pre(UserB)`=0, `HomeLimit`=300, `HomeLoad`=100, `CableA`=160, `pre(ArmedA)`=참, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatCapA)`=320, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatCapB)`=320) | `RelayA`=참, `OfferA`=160, `LampA`=Charging, `LockA`=참 | 승인 · 담당자 · 2026-12-26 |
| CHG-S418 | 한도 50A, 집의 다른 전류 10A, 케이블 16A, 옆 커넥터는 비어 있음. 16A로 충전하던 중 누설이 감지됨 → 바로 끊기고 잠금이 풀리며 고장 표시(누설), 표시등은 기다리는 중 (`CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `MeasA`=0, `CableA`=160, `HomeLimit`=500, `HomeLoad`=100, `CarB`=NoCar, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(UserA)`=1, `pre(UserB)`=0, `CardId`=0, `LeakA`=참, `TempA`=250, `pre(RelayA)`=참, `pre(OfferA)`=160, `pre(FaultA)`=NoFault, `pre(HeatCapA)`=320, `pre(FaultCountA)`=0, `pre(RequestA)`=참) | `RelayA`=거짓, `OfferA`=0, `LockA`=거짓, `FaultA`=Leaking, `NeedResetA`=거짓, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |
| CHG-S419 | 태양광 모드가 두 커넥터 모두 꺼져 있음. 한도 50A, 집의 다른 전류 10A, 케이블 16A, 옆 커넥터는 비어 있음. 충전하다가 누설로 끊긴 뒤 누설이 없어지고 1분이 지남, 버튼도 카드도 없음 → 고장 표시가 꺼지고 바로 16A로 다시 충전하며 다시 잠김 (`CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `MeasA`=0, `CableA`=160, `HomeLimit`=500, `HomeLoad`=100, `CarB`=NoCar, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(UserA)`=1, `pre(UserB)`=0, `CardId`=0, `LeakA`=거짓, `TempA`=250, `pre(RelayA)`=거짓, `pre(RequestA)`=참, `pre(RestingA)`=참, `pre(LongRestA)`=거짓, `pre(RoomCount)`=100, `pre(LockA)`=거짓, `pre(FaultA)`=Leaking, `pre(NeedResetA)`=거짓, `pre(FaultLeftA)`=1, `pre(CardAgeA)`=3000, `pre(ArmedA)`=참, `pre(RefillLeftA)`=0, `SolarOnA`=거짓, `SolarOnB`=거짓) | `RelayA`=참, `OfferA`=160, `LockA`=참, `FaultA`=NoFault, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| CHG-S420 | 태양광 모드가 두 커넥터 모두 꺼져 있음. 한도 50A, 집의 다른 전류 10A, 케이블 16A, 옆 커넥터는 비어 있음. 90도를 넘어 끊긴 뒤 88도로 내려와 1분이 지남 → 고장 표시가 꺼지고 절반인 8A로 다시 충전 (`CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `MeasA`=0, `CableA`=160, `HomeLimit`=500, `HomeLoad`=100, `CarB`=NoCar, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(UserA)`=1, `pre(UserB)`=0, `CardId`=0, `LeakA`=거짓, `TempA`=880, `pre(RelayA)`=거짓, `pre(RequestA)`=참, `pre(RestingA)`=참, `pre(LongRestA)`=거짓, `pre(RoomCount)`=100, `pre(LockA)`=거짓, `pre(FaultA)`=Overheated, `pre(NeedResetA)`=거짓, `pre(FaultLeftA)`=1, `pre(CardAgeA)`=3000, `pre(ArmedA)`=참, `pre(RefillLeftA)`=0, `SolarOnA`=거짓, `SolarOnB`=거짓) | `RelayA`=참, `OfferA`=80, `LockA`=참, `FaultA`=NoFault, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| CHG-S421 | 한도 50A, 집의 다른 전류 10A, 케이블 16A, 옆 커넥터는 비어 있음. 커넥터에서 두 번 고장 난 뒤 차를 바꿔 꽂고 16A로 충전하던 중 누설 → 첫 번째 고장으로 보아 바로 끊기고 잠금이 풀리며, 리셋을 기다리지 않음(누설이 없어지고 1분 뒤 이어서 충전) (`CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `MeasA`=0, `CableA`=160, `HomeLimit`=500, `HomeLoad`=100, `CarB`=NoCar, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(UserA)`=1, `pre(UserB)`=0, `CardId`=0, `LeakA`=참, `TempA`=250, `pre(RelayA)`=참, `pre(OfferA)`=160, `pre(FaultA)`=NoFault, `pre(HeatCapA)`=320, `pre(FaultCountA)`=0, `pre(RequestA)`=참, `pre(NeedResetA)`=거짓) | `RelayA`=거짓, `LockA`=거짓, `FaultA`=Leaking, `NeedResetA`=거짓, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |
| CHG-S422 | 태양광 모드가 두 커넥터 모두 꺼져 있음. 한도 50A, 집의 다른 전류 10A, 케이블 16A, 옆 커넥터는 비어 있음. 세 번째 고장 뒤 누설은 없어졌고 리셋 버튼을 새로 누름 → 고장 표시가 꺼지고 그 순간 바로 16A로 다시 충전 (예약 없음) (`CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `MeasA`=0, `CableA`=160, `HomeLimit`=500, `HomeLoad`=100, `CarB`=NoCar, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(UserA)`=1, `pre(UserB)`=0, `CardId`=0, `LeakA`=거짓, `TempA`=250, `pre(RelayA)`=거짓, `pre(RequestA)`=참, `pre(RestingA)`=참, `pre(LongRestA)`=거짓, `pre(RoomCount)`=100, `pre(LockA)`=거짓, `pre(FaultA)`=Leaking, `pre(NeedResetA)`=참, `pre(FaultLeftA)`=0, `pre(CardAgeA)`=3000, `pre(ArmedA)`=참, `pre(RefillLeftA)`=0, `ResetBtn`=참, `pre(ResetSeen)`=거짓, `SolarOnA`=거짓, `SolarOnB`=거짓) | `RelayA`=참, `OfferA`=160, `LockA`=참, `FaultA`=NoFault, `NeedResetA`=거짓 | 승인 · 담당자 · 2026-12-26 |
| CHG-S423 | 한도 50A, 집의 다른 전류 10A, 케이블 16A, 옆 커넥터는 비어 있음. 세 번째 고장 뒤 누설이 아직 있는데 리셋 버튼을 누름 → 그대로 멈춰 있고 고장 표시도 그대로 (`CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `MeasA`=0, `CableA`=160, `HomeLimit`=500, `HomeLoad`=100, `CarB`=NoCar, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(UserA)`=1, `pre(UserB)`=0, `CardId`=0, `LeakA`=참, `TempA`=250, `pre(RelayA)`=거짓, `pre(RequestA)`=참, `pre(RestingA)`=참, `pre(LongRestA)`=거짓, `pre(RoomCount)`=100, `pre(LockA)`=거짓, `pre(FaultA)`=Leaking, `pre(NeedResetA)`=참, `pre(FaultLeftA)`=601, `pre(CardAgeA)`=3000, `pre(ArmedA)`=참, `pre(RefillLeftA)`=0, `ResetBtn`=참, `pre(ResetSeen)`=거짓) | `RelayA`=거짓, `LockA`=거짓, `FaultA`=Leaking, `NeedResetA`=참 | 승인 · 담당자 · 2026-12-26 |
| CHG-S424 | 태양광 모드가 두 커넥터 모두 꺼져 있음. 한도 50A, 집의 다른 전류 10A, 케이블 16A, 옆 커넥터는 비어 있음. 16A로 충전하던 중 80.1도가 됨 → 끊지 않고 8A로 낮춰 계속 충전 (`CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `MeasA`=0, `CableA`=160, `HomeLimit`=500, `HomeLoad`=100, `CarB`=NoCar, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(UserA)`=1, `pre(UserB)`=0, `CardId`=0, `LeakA`=거짓, `TempA`=801, `pre(RelayA)`=참, `pre(OfferA)`=160, `pre(FaultA)`=NoFault, `pre(HeatCapA)`=320, `pre(FaultCountA)`=0, `pre(RequestA)`=참, `pre(HotA)`=거짓, `SolarOnA`=거짓, `SolarOnB`=거짓) | `RelayA`=참, `OfferA`=80, `LockA`=참, `FaultA`=NoFault, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| CHG-S425 | 태양광 모드가 두 커넥터 모두 꺼져 있음. 한도 50A, 집의 다른 전류 40A, 케이블 16A, 옆 커넥터는 비어 있음. 여유가 10A뿐이라 10A로 충전하던 중 80.1도가 됨 → 절반인 5A가 아니라 6A로 낮춰 계속 충전 (`CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `MeasA`=0, `CableA`=160, `HomeLimit`=500, `HomeLoad`=400, `CarB`=NoCar, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(UserA)`=1, `pre(UserB)`=0, `CardId`=0, `LeakA`=거짓, `TempA`=801, `pre(RelayA)`=참, `pre(OfferA)`=100, `pre(FaultA)`=NoFault, `pre(HeatCapA)`=320, `pre(FaultCountA)`=0, `pre(RequestA)`=참, `pre(HotA)`=거짓, `SolarOnA`=거짓, `SolarOnB`=거짓) | `RelayA`=참, `OfferA`=60, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| CHG-S426 | 어느 쪽에도 우선이 걸려 있지 않음. 태양광 모드가 두 커넥터 모두 꺼져 있음. 한도 50A, 집의 다른 전류 20A, 케이블 32A 둘. 두 대가 15A씩 충전하던 중 A만 80.1도가 됨 → A는 7.5A, B는 15A 그대로 (`CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `MeasA`=0, `CableA`=320, `HomeLimit`=500, `HomeLoad`=200, `CarB`=Wants, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(UserA)`=1, `pre(UserB)`=2, `CardId`=0, `LeakA`=거짓, `TempA`=801, `pre(RelayA)`=참, `pre(OfferA)`=150, `pre(FaultA)`=NoFault, `pre(HeatCapA)`=320, `pre(FaultCountA)`=0, `pre(RequestA)`=참, `CableB`=320, `pre(OfferB)`=150, `pre(RelayB)`=참, `MeasB`=0, `StartBtnB`=거짓, `StopBtnB`=거짓, `pre(RequestB)`=참, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatCapB)`=320, `pre(BaseA)`=150, `pre(BaseB)`=150, `pre(HotA)`=거짓, `SolarOnA`=거짓, `SolarOnB`=거짓, `PrioBtnA`=거짓, `PrioBtnB`=거짓, `pre(PrioA)`=거짓, `pre(PrioB)`=거짓) | `RelayA`=참, `OfferA`=75, `RelayB`=참, `OfferB`=150 | 승인 · 담당자 · 2026-12-26 |
| CHG-S427 | 한도 50A, 집의 다른 전류 10A, 케이블 16A, 옆 커넥터는 비어 있음. 주인이 카드로 충전을 멈춘 직후 카드를 다시 대지 않고 시작 버튼만 새로 누름 → 충전하지 않고 꽂혀 있음 표시 (`CarA`=Wants, `StartBtnA`=참, `StopBtnA`=거짓, `MeasA`=0, `CableA`=160, `HomeLimit`=500, `HomeLoad`=100, `CarB`=NoCar, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(UserA)`=1, `pre(UserB)`=0, `CardId`=0, `LeakA`=거짓, `TempA`=250, `pre(StartSeenA)`=거짓, `pre(RelayA)`=거짓, `pre(LockA)`=거짓, `pre(RequestA)`=거짓, `pre(NeedTapA)`=참, `pre(CardAgeA)`=6001, `pre(FinishedA)`=거짓, `pre(AwaitingA)`=거짓, `pre(FaultA)`=NoFault) | `RelayA`=거짓, `OfferA`=0, `LockA`=거짓, `LampA`=Plugged | 승인 · 담당자 · 2026-12-26 |
| CHG-S434 | 한도 50A, 집의 다른 전류 10A, 케이블 16A, 옆 커넥터는 비어 있음. 같은 차를 충전하는 중에 두 번 고장 났던 커넥터가 16A로 충전하던 중 다시 누설 → 바로 끊기고 잠금이 풀리며 리셋을 기다림 (`CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `MeasA`=0, `CableA`=160, `HomeLimit`=500, `HomeLoad`=100, `CarB`=NoCar, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(UserA)`=1, `pre(UserB)`=0, `CardId`=0, `LeakA`=참, `TempA`=250, `pre(RelayA)`=참, `pre(OfferA)`=160, `pre(FaultA)`=NoFault, `pre(HeatCapA)`=320, `pre(FaultCountA)`=2, `pre(RequestA)`=참) | `RelayA`=거짓, `LockA`=거짓, `FaultA`=Leaking, `NeedResetA`=참, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |
| CHG-S435 | 한도 50A, 집의 다른 전류 10A, 케이블 16A, 옆 커넥터는 비어 있음. 예약 23:00~07:00. 리셋을 기다리는 동안 23:00이 지나갔고 01:00에 원인 없이 리셋을 누름 → 고장 표시만 꺼지고 충전하지 않음, 꽂혀 있음 표시 (`CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `MeasA`=0, `CableA`=160, `HomeLimit`=500, `HomeLoad`=100, `CarB`=NoCar, `SchedOnB`=거짓, `pre(UserA)`=1, `pre(UserB)`=0, `CardId`=0, `LeakA`=거짓, `TempA`=250, `pre(RelayA)`=거짓, `pre(RequestA)`=거짓, `pre(RestingA)`=거짓, `pre(LongRestA)`=거짓, `pre(RoomCount)`=100, `pre(LockA)`=거짓, `pre(FaultA)`=Leaking, `pre(NeedResetA)`=참, `pre(FaultLeftA)`=0, `pre(CardAgeA)`=3000, `pre(ArmedA)`=참, `pre(RefillLeftA)`=0, `pre(BeganA)`=거짓, `SchedOnA`=참, `SchedStartA`=1380, `SchedEndA`=420, `pre(SchedStartA)`=1380, `pre(SchedEndA)`=420, `pre(SchedOnA)`=참, `Clock`=60, `pre(WindowA)`=참, `pre(SkipA)`=참, `pre(FinishedA)`=거짓, `ResetBtn`=참, `pre(ResetSeen)`=거짓) | `RelayA`=거짓, `FaultA`=NoFault, `NeedResetA`=거짓, `LampA`=Plugged | 승인 · 담당자 · 2026-12-26 |
| CHG-S436 | 한도 50A, 집의 다른 전류 10A, 케이블 16A, 옆 커넥터는 비어 있음. 위에서 이어서 카드 없이 시작 버튼을 새로 누름 → 바로 16A로 충전 (`CarA`=Wants, `StartBtnA`=참, `StopBtnA`=거짓, `MeasA`=0, `CableA`=160, `HomeLimit`=500, `HomeLoad`=100, `CarB`=NoCar, `SchedOnB`=거짓, `pre(UserA)`=1, `pre(UserB)`=0, `CardId`=0, `LeakA`=거짓, `TempA`=250, `pre(RelayA)`=거짓, `pre(RequestA)`=거짓, `pre(RestingA)`=거짓, `pre(LongRestA)`=거짓, `pre(RoomCount)`=100, `pre(LockA)`=거짓, `pre(FaultA)`=NoFault, `pre(NeedResetA)`=거짓, `pre(FaultLeftA)`=0, `pre(CardAgeA)`=3000, `pre(ArmedA)`=참, `pre(RefillLeftA)`=0, `pre(BeganA)`=거짓, `SchedOnA`=참, `SchedStartA`=1380, `SchedEndA`=420, `pre(SchedStartA)`=1380, `pre(SchedEndA)`=420, `pre(SchedOnA)`=참, `Clock`=60, `pre(WindowA)`=참, `pre(SkipA)`=참, `pre(FinishedA)`=거짓, `pre(StartSeenA)`=거짓, `pre(NeedTapA)`=거짓) | `RelayA`=참, `OfferA`=160, `LockA`=참 | 승인 · 담당자 · 2026-12-26 |
| CHG-S437 | 한도 50A, 집의 다른 전류 10A, 케이블 16A, 옆 커넥터는 비어 있음. 충전하다 난 첫 번째 고장으로 잠금이 풀린 동안 이웃이 카드 없이 시작 버튼을 새로 누름 → 취소되지 않고 기다리는 중 표시(고장이 끝나면 이어서 충전) (`CarA`=Wants, `StartBtnA`=참, `StopBtnA`=거짓, `MeasA`=0, `CableA`=160, `HomeLimit`=500, `HomeLoad`=100, `CarB`=NoCar, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(UserA)`=1, `pre(UserB)`=0, `CardId`=0, `LeakA`=거짓, `TempA`=250, `pre(RelayA)`=거짓, `pre(RequestA)`=참, `pre(RestingA)`=참, `pre(LongRestA)`=거짓, `pre(RoomCount)`=100, `pre(LockA)`=거짓, `pre(FaultA)`=Leaking, `pre(NeedResetA)`=거짓, `pre(FaultLeftA)`=300, `pre(CardAgeA)`=3000, `pre(ArmedA)`=참, `pre(RefillLeftA)`=0, `pre(BeganA)`=참, `pre(StartSeenA)`=거짓) | `RelayA`=거짓, `FaultA`=Leaking, `RequestA`=참, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |
| CHG-S438 | 한도 50A, 집의 다른 전류 10A, 케이블 16A, 옆 커넥터는 비어 있음. 같은 때에 이웃이 카드 없이 정지 버튼을 누름 → 취소되지 않고 기다리는 중 표시 (`CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=참, `MeasA`=0, `CableA`=160, `HomeLimit`=500, `HomeLoad`=100, `CarB`=NoCar, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(UserA)`=1, `pre(UserB)`=0, `CardId`=0, `LeakA`=거짓, `TempA`=250, `pre(RelayA)`=거짓, `pre(RequestA)`=참, `pre(RestingA)`=참, `pre(LongRestA)`=거짓, `pre(RoomCount)`=100, `pre(LockA)`=거짓, `pre(FaultA)`=Leaking, `pre(NeedResetA)`=거짓, `pre(FaultLeftA)`=300, `pre(CardAgeA)`=3000, `pre(ArmedA)`=참, `pre(RefillLeftA)`=0, `pre(BeganA)`=참) | `RelayA`=거짓, `FaultA`=Leaking, `RequestA`=참, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |
| CHG-S439 | 한도 50A, 집의 다른 전류 44.1A, 케이블 16A, 옆 커넥터는 비어 있음. 고장 표시는 꺼졌지만 집의 여유가 5.9A라 아직 다시 충전하지 못할 때 이웃이 카드 없이 정지 버튼을 누름 → 취소되지 않고 기다리는 중 표시 (`CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=참, `MeasA`=0, `CableA`=160, `HomeLimit`=500, `HomeLoad`=441, `CarB`=NoCar, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(UserA)`=1, `pre(UserB)`=0, `CardId`=0, `LeakA`=거짓, `TempA`=250, `pre(RelayA)`=거짓, `pre(RequestA)`=참, `pre(RestingA)`=참, `pre(LongRestA)`=거짓, `pre(RoomCount)`=100, `pre(LockA)`=거짓, `pre(FaultA)`=NoFault, `pre(NeedResetA)`=거짓, `pre(FaultLeftA)`=0, `pre(CardAgeA)`=3000, `pre(ArmedA)`=참, `pre(RefillLeftA)`=0, `pre(BeganA)`=참) | `RelayA`=거짓, `FaultA`=NoFault, `RequestA`=참, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |
| CHG-S440 | 한도 50A, 집의 다른 전류 10A, 케이블 16A, 옆 커넥터는 비어 있음. 리셋을 기다리는 동안 차를 뽑음, 누설은 없음 → 고장 표시와 리셋 기다림은 그대로 (`CarA`=NoCar, `StartBtnA`=거짓, `StopBtnA`=거짓, `MeasA`=0, `CableA`=160, `HomeLimit`=500, `HomeLoad`=100, `CarB`=NoCar, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(UserA)`=1, `pre(UserB)`=0, `CardId`=0, `LeakA`=거짓, `TempA`=250, `pre(RelayA)`=거짓, `pre(RequestA)`=참, `pre(RestingA)`=참, `pre(LongRestA)`=거짓, `pre(RoomCount)`=100, `pre(LockA)`=거짓, `pre(FaultA)`=Leaking, `pre(NeedResetA)`=참, `pre(FaultLeftA)`=0, `pre(CardAgeA)`=3000, `pre(ArmedA)`=참, `pre(RefillLeftA)`=0, `pre(BeganA)`=참, `ResetBtn`=거짓) | `RelayA`=거짓, `NeedResetA`=참, `FaultA`=Leaking, `LampA`=Off | 승인 · 담당자 · 2026-12-26 |
| CHG-S441 | 한도 50A, 집의 다른 전류 44.1A, 케이블 16A, 옆 커넥터는 비어 있음. 같은 차로 두 번 고장 난 뒤 집의 여유가 모자라 쉬는 동안(전기가 통하지 않음) 누설 → 고장 표시는 켜지지만 세 번째로 세지 않아 리셋을 기다리지 않음 (`CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `MeasA`=0, `CableA`=160, `HomeLimit`=500, `HomeLoad`=441, `CarB`=NoCar, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(UserA)`=1, `pre(UserB)`=0, `CardId`=0, `LeakA`=참, `TempA`=250, `pre(RelayA)`=거짓, `pre(RequestA)`=참, `pre(RestingA)`=참, `pre(LongRestA)`=거짓, `pre(RoomCount)`=100, `pre(LockA)`=거짓, `pre(FaultA)`=NoFault, `pre(NeedResetA)`=거짓, `pre(FaultLeftA)`=0, `pre(CardAgeA)`=3000, `pre(ArmedA)`=참, `pre(RefillLeftA)`=0, `pre(BeganA)`=참, `pre(FaultCountA)`=2) | `RelayA`=거짓, `FaultA`=Leaking, `NeedResetA`=거짓, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |
| CHG-S501 | 어느 쪽에도 우선이 걸려 있지 않음. 집 한도 40A, 집의 다른 전류 0A, 케이블 16A, 예약은 꺼져 있음. 태양광 모드로 10A로 충전 중 구름이 끼어 남는 전기가 0A가 됨 → 끊기지 않고 6A로 계속 충전 (`CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `MeasA`=100, `CableA`=160, `SolarOnA`=참, `SolarSpare`=0, `HomeLimit`=400, `HomeLoad`=0, `CarB`=NoCar, `StartBtnB`=거짓, `StopBtnB`=거짓, `MeasB`=0, `CableB`=160, `SolarOnB`=거짓, `SchedOnA`=거짓, `SchedOnB`=거짓, `CardId`=0, `LeakA`=거짓, `TempA`=250, `LeakB`=거짓, `TempB`=250, `pre(RelayA)`=참, `pre(RelayB)`=거짓, `pre(RequestA)`=참, `pre(RequestB)`=거짓, `pre(RestingA)`=거짓, `pre(RestingB)`=거짓, `pre(UserA)`=1, `pre(UserB)`=0, `pre(LockA)`=참, `pre(LockB)`=거짓, `pre(FaultA)`=NoFault, `pre(FaultB)`=NoFault, `pre(NeedResetA)`=거짓, `pre(NeedResetB)`=거짓, `pre(FaultLeftA)`=0, `pre(FaultLeftB)`=0, `pre(HotA)`=거짓, `pre(HotB)`=거짓, `pre(HeatCapA)`=320, `pre(HeatCapB)`=320, `pre(BaseA)`=100, `pre(BaseB)`=0, `pre(OfferA)`=100, `pre(OfferB)`=0, `pre(LongRestA)`=거짓, `pre(LongRestB)`=거짓, `pre(JoinLeftA)`=0, `pre(JoinLeftB)`=0, `pre(OverCountA)`=0, `pre(OverCountB)`=0, `pre(ObeyedA)`=100, `pre(ObeyedB)`=0, `pre(RefillLeftA)`=0, `pre(RefillLeftB)`=0, `pre(WasFullA)`=거짓, `pre(WasFullB)`=거짓, `pre(CardAgeA)`=1002, `pre(CardAgeB)`=6001, `pre(ArmedA)`=참, `pre(ArmedB)`=거짓, `pre(BridgeA)`=0, `pre(BridgeB)`=0, `pre(CardDayA)`=1002, `pre(CardDayB)`=864001, `pre(ServedA)`=참, `pre(ServedB)`=거짓, `pre(StartSeenA)`=거짓, `pre(StartSeenB)`=거짓, `pre(NeedTapA)`=거짓, `pre(NeedTapB)`=거짓, `pre(BeganA)`=참, `pre(BeganB)`=거짓, `pre(SkipA)`=거짓, `pre(SkipB)`=거짓, `pre(AwaitingA)`=거짓, `pre(AwaitingB)`=거짓, `pre(WindowA)`=거짓, `pre(WindowB)`=거짓, `pre(WaitCountA)`=0, `pre(WaitCountB)`=0, `pre(FinishedA)`=거짓, `pre(FinishedB)`=거짓, `pre(RoomCount)`=100, `pre(SunCount)`=600, `pre(PairCount)`=0, `pre(WideCount)`=600, `pre(LastLoad)`=0, `pre(BadCount)`=0, `pre(CardSeen)`=0, `PrioBtnA`=거짓, `PrioBtnB`=거짓, `pre(PrioA)`=거짓, `pre(PrioB)`=거짓) | `RelayA`=참, `OfferA`=60, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| CHG-S502 | 어느 쪽에도 우선이 걸려 있지 않음. 집 한도 40A, 집의 다른 전류 0A, 케이블 16A, 예약은 꺼져 있음. 태양광 모드로 충전 중 남는 전기가 모자란 지 딱 10분을 넘김 → 끊고 기다리는 중 표시 (`CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `MeasA`=60, `CableA`=160, `SolarOnA`=참, `SolarSpare`=0, `HomeLimit`=400, `HomeLoad`=0, `CarB`=NoCar, `StartBtnB`=거짓, `StopBtnB`=거짓, `MeasB`=0, `CableB`=160, `SolarOnB`=거짓, `SchedOnA`=거짓, `SchedOnB`=거짓, `CardId`=0, `LeakA`=거짓, `TempA`=250, `LeakB`=거짓, `TempB`=250, `pre(RelayA)`=참, `pre(RelayB)`=거짓, `pre(RequestA)`=참, `pre(RequestB)`=거짓, `pre(RestingA)`=거짓, `pre(RestingB)`=거짓, `pre(UserA)`=1, `pre(UserB)`=0, `pre(LockA)`=참, `pre(LockB)`=거짓, `pre(FaultA)`=NoFault, `pre(FaultB)`=NoFault, `pre(NeedResetA)`=거짓, `pre(NeedResetB)`=거짓, `pre(FaultLeftA)`=0, `pre(FaultLeftB)`=0, `pre(HotA)`=거짓, `pre(HotB)`=거짓, `pre(HeatCapA)`=320, `pre(HeatCapB)`=320, `pre(BaseA)`=60, `pre(BaseB)`=0, `pre(OfferA)`=60, `pre(OfferB)`=0, `pre(LongRestA)`=거짓, `pre(LongRestB)`=거짓, `pre(JoinLeftA)`=0, `pre(JoinLeftB)`=0, `pre(OverCountA)`=0, `pre(OverCountB)`=0, `pre(ObeyedA)`=60, `pre(ObeyedB)`=0, `pre(RefillLeftA)`=0, `pre(RefillLeftB)`=0, `pre(WasFullA)`=거짓, `pre(WasFullB)`=거짓, `pre(CardAgeA)`=6001, `pre(CardAgeB)`=6001, `pre(ArmedA)`=참, `pre(ArmedB)`=거짓, `pre(BridgeA)`=6000, `pre(BridgeB)`=0, `pre(CardDayA)`=7002, `pre(CardDayB)`=864001, `pre(ServedA)`=참, `pre(ServedB)`=거짓, `pre(StartSeenA)`=거짓, `pre(StartSeenB)`=거짓, `pre(NeedTapA)`=거짓, `pre(NeedTapB)`=거짓, `pre(BeganA)`=참, `pre(BeganB)`=거짓, `pre(SkipA)`=거짓, `pre(SkipB)`=거짓, `pre(AwaitingA)`=거짓, `pre(AwaitingB)`=거짓, `pre(WindowA)`=거짓, `pre(WindowB)`=거짓, `pre(WaitCountA)`=0, `pre(WaitCountB)`=0, `pre(FinishedA)`=거짓, `pre(FinishedB)`=거짓, `pre(RoomCount)`=100, `pre(SunCount)`=0, `pre(PairCount)`=0, `pre(WideCount)`=600, `pre(LastLoad)`=0, `pre(BadCount)`=0, `pre(CardSeen)`=0, `PrioBtnA`=거짓, `PrioBtnB`=거짓, `pre(PrioA)`=거짓, `pre(PrioB)`=거짓) | `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |
| CHG-S503 | 어느 쪽에도 우선이 걸려 있지 않음. 집 한도 40A, 집의 다른 전류 0A, 케이블 16A, 예약은 꺼져 있음. 태양광에서 5.9A가 남을 때 태양광 모드인 차의 시작 버튼을 누름 → 충전하지 않고 기다리는 중 표시 (`CarA`=Wants, `StartBtnA`=참, `StopBtnA`=거짓, `MeasA`=0, `CableA`=160, `SolarOnA`=참, `SolarSpare`=59, `HomeLimit`=400, `HomeLoad`=0, `CarB`=NoCar, `StartBtnB`=거짓, `StopBtnB`=거짓, `MeasB`=0, `CableB`=160, `SolarOnB`=거짓, `SchedOnA`=거짓, `SchedOnB`=거짓, `CardId`=0, `LeakA`=거짓, `TempA`=250, `LeakB`=거짓, `TempB`=250, `pre(RelayA)`=거짓, `pre(RelayB)`=거짓, `pre(RequestA)`=거짓, `pre(RequestB)`=거짓, `pre(RestingA)`=거짓, `pre(RestingB)`=거짓, `pre(UserA)`=1, `pre(UserB)`=0, `pre(LockA)`=거짓, `pre(LockB)`=거짓, `pre(FaultA)`=NoFault, `pre(FaultB)`=NoFault, `pre(NeedResetA)`=거짓, `pre(NeedResetB)`=거짓, `pre(FaultLeftA)`=0, `pre(FaultLeftB)`=0, `pre(HotA)`=거짓, `pre(HotB)`=거짓, `pre(HeatCapA)`=320, `pre(HeatCapB)`=320, `pre(BaseA)`=0, `pre(BaseB)`=0, `pre(OfferA)`=0, `pre(OfferB)`=0, `pre(LongRestA)`=거짓, `pre(LongRestB)`=거짓, `pre(JoinLeftA)`=0, `pre(JoinLeftB)`=0, `pre(OverCountA)`=0, `pre(OverCountB)`=0, `pre(ObeyedA)`=0, `pre(ObeyedB)`=0, `pre(RefillLeftA)`=0, `pre(RefillLeftB)`=0, `pre(WasFullA)`=거짓, `pre(WasFullB)`=거짓, `pre(CardAgeA)`=200, `pre(CardAgeB)`=6001, `pre(ArmedA)`=거짓, `pre(ArmedB)`=거짓, `pre(BridgeA)`=0, `pre(BridgeB)`=0, `pre(CardDayA)`=200, `pre(CardDayB)`=864001, `pre(ServedA)`=거짓, `pre(ServedB)`=거짓, `pre(StartSeenA)`=거짓, `pre(StartSeenB)`=거짓, `pre(NeedTapA)`=거짓, `pre(NeedTapB)`=거짓, `pre(BeganA)`=거짓, `pre(BeganB)`=거짓, `pre(SkipA)`=거짓, `pre(SkipB)`=거짓, `pre(AwaitingA)`=거짓, `pre(AwaitingB)`=거짓, `pre(WindowA)`=거짓, `pre(WindowB)`=거짓, `pre(WaitCountA)`=0, `pre(WaitCountB)`=0, `pre(FinishedA)`=거짓, `pre(FinishedB)`=거짓, `pre(RoomCount)`=100, `pre(SunCount)`=0, `pre(PairCount)`=0, `pre(WideCount)`=201, `pre(LastLoad)`=0, `pre(BadCount)`=0, `pre(CardSeen)`=0, `PrioBtnA`=거짓, `PrioBtnB`=거짓, `pre(PrioA)`=거짓, `pre(PrioB)`=거짓) | `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |
| CHG-S504 | 어느 쪽에도 우선이 걸려 있지 않음. 집 한도 40A, 집의 다른 전류 0A, 케이블 16A 둘. 태양광 모드인 차 두 대가 10A씩 충전 중 태양광에서 남는 전기가 10A가 됨 → 둘 다 6A로 낮춰 계속 충전 (합친 12A 가운데 2A를 사 옴) (`CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `MeasA`=100, `CableA`=160, `SolarOnA`=참, `SolarSpare`=100, `HomeLimit`=400, `HomeLoad`=0, `CarB`=Wants, `StartBtnB`=거짓, `StopBtnB`=거짓, `MeasB`=100, `CableB`=160, `SolarOnB`=참, `SchedOnA`=거짓, `SchedOnB`=거짓, `CardId`=0, `LeakA`=거짓, `TempA`=250, `LeakB`=거짓, `TempB`=250, `pre(RelayA)`=참, `pre(RelayB)`=참, `pre(RequestA)`=참, `pre(RequestB)`=참, `pre(RestingA)`=거짓, `pre(RestingB)`=거짓, `pre(UserA)`=1, `pre(UserB)`=2, `pre(LockA)`=참, `pre(LockB)`=참, `pre(FaultA)`=NoFault, `pre(FaultB)`=NoFault, `pre(NeedResetA)`=거짓, `pre(NeedResetB)`=거짓, `pre(FaultLeftA)`=0, `pre(FaultLeftB)`=0, `pre(HotA)`=거짓, `pre(HotB)`=거짓, `pre(HeatCapA)`=320, `pre(HeatCapB)`=320, `pre(BaseA)`=100, `pre(BaseB)`=100, `pre(OfferA)`=100, `pre(OfferB)`=100, `pre(LongRestA)`=거짓, `pre(LongRestB)`=거짓, `pre(JoinLeftA)`=0, `pre(JoinLeftB)`=0, `pre(OverCountA)`=0, `pre(OverCountB)`=0, `pre(ObeyedA)`=100, `pre(ObeyedB)`=100, `pre(RefillLeftA)`=0, `pre(RefillLeftB)`=0, `pre(WasFullA)`=거짓, `pre(WasFullB)`=거짓, `pre(CardAgeA)`=1255, `pre(CardAgeB)`=1253, `pre(ArmedA)`=참, `pre(ArmedB)`=참, `pre(BridgeA)`=0, `pre(BridgeB)`=0, `pre(CardDayA)`=1255, `pre(CardDayB)`=1253, `pre(ServedA)`=참, `pre(ServedB)`=참, `pre(StartSeenA)`=거짓, `pre(StartSeenB)`=거짓, `pre(NeedTapA)`=거짓, `pre(NeedTapB)`=거짓, `pre(BeganA)`=참, `pre(BeganB)`=참, `pre(SkipA)`=거짓, `pre(SkipB)`=거짓, `pre(AwaitingA)`=거짓, `pre(AwaitingB)`=거짓, `pre(WindowA)`=거짓, `pre(WindowB)`=거짓, `pre(WaitCountA)`=0, `pre(WaitCountB)`=0, `pre(FinishedA)`=거짓, `pre(FinishedB)`=거짓, `pre(RoomCount)`=100, `pre(SunCount)`=600, `pre(PairCount)`=600, `pre(WideCount)`=600, `pre(LastLoad)`=0, `pre(BadCount)`=0, `pre(CardSeen)`=0, `PrioBtnA`=거짓, `PrioBtnB`=거짓, `pre(PrioA)`=거짓, `pre(PrioB)`=거짓) | `RelayA`=참, `OfferA`=60, `LampA`=Charging, `RelayB`=참, `OfferB`=60, `LampB`=Charging | 승인 · 담당자 · 2026-12-26 |
| CHG-S505 | 어느 쪽에도 우선이 걸려 있지 않음. 집 한도 40A, 집의 다른 전류 0A, 케이블 16A 둘. 태양광 모드인 차 두 대가 6A씩 충전 중 남는 전기가 0A가 됨 → 끊기지 않고 둘 다 6A로 계속 충전 (`CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `MeasA`=60, `CableA`=160, `SolarOnA`=참, `SolarSpare`=0, `HomeLimit`=400, `HomeLoad`=0, `CarB`=Wants, `StartBtnB`=거짓, `StopBtnB`=거짓, `MeasB`=60, `CableB`=160, `SolarOnB`=참, `SchedOnA`=거짓, `SchedOnB`=거짓, `CardId`=0, `LeakA`=거짓, `TempA`=250, `LeakB`=거짓, `TempB`=250, `pre(RelayA)`=참, `pre(RelayB)`=참, `pre(RequestA)`=참, `pre(RequestB)`=참, `pre(RestingA)`=거짓, `pre(RestingB)`=거짓, `pre(UserA)`=1, `pre(UserB)`=2, `pre(LockA)`=참, `pre(LockB)`=참, `pre(FaultA)`=NoFault, `pre(FaultB)`=NoFault, `pre(NeedResetA)`=거짓, `pre(NeedResetB)`=거짓, `pre(FaultLeftA)`=0, `pre(FaultLeftB)`=0, `pre(HotA)`=거짓, `pre(HotB)`=거짓, `pre(HeatCapA)`=320, `pre(HeatCapB)`=320, `pre(BaseA)`=60, `pre(BaseB)`=60, `pre(OfferA)`=60, `pre(OfferB)`=60, `pre(LongRestA)`=거짓, `pre(LongRestB)`=거짓, `pre(JoinLeftA)`=0, `pre(JoinLeftB)`=0, `pre(OverCountA)`=0, `pre(OverCountB)`=0, `pre(ObeyedA)`=100, `pre(ObeyedB)`=100, `pre(RefillLeftA)`=0, `pre(RefillLeftB)`=0, `pre(WasFullA)`=거짓, `pre(WasFullB)`=거짓, `pre(CardAgeA)`=1256, `pre(CardAgeB)`=1254, `pre(ArmedA)`=참, `pre(ArmedB)`=참, `pre(BridgeA)`=1, `pre(BridgeB)`=1, `pre(CardDayA)`=1256, `pre(CardDayB)`=1254, `pre(ServedA)`=참, `pre(ServedB)`=참, `pre(StartSeenA)`=거짓, `pre(StartSeenB)`=거짓, `pre(NeedTapA)`=거짓, `pre(NeedTapB)`=거짓, `pre(BeganA)`=참, `pre(BeganB)`=참, `pre(SkipA)`=거짓, `pre(SkipB)`=거짓, `pre(AwaitingA)`=거짓, `pre(AwaitingB)`=거짓, `pre(WindowA)`=거짓, `pre(WindowB)`=거짓, `pre(WaitCountA)`=0, `pre(WaitCountB)`=0, `pre(FinishedA)`=거짓, `pre(FinishedB)`=거짓, `pre(RoomCount)`=100, `pre(SunCount)`=600, `pre(PairCount)`=0, `pre(WideCount)`=600, `pre(LastLoad)`=0, `pre(BadCount)`=0, `pre(CardSeen)`=0, `PrioBtnA`=거짓, `PrioBtnB`=거짓, `pre(PrioA)`=거짓, `pre(PrioB)`=거짓) | `RelayA`=참, `OfferA`=60, `LampA`=Charging, `RelayB`=참, `OfferB`=60, `LampB`=Charging | 승인 · 담당자 · 2026-12-26 |
| CHG-S506 | 어느 쪽에도 우선이 걸려 있지 않음. 집 한도 20A, 집의 다른 전류 0A, 케이블 16A 둘. A만 태양광 모드이고 태양광에서 6A가 남음. 함께 충전 중 → A도 B도 6A (`CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `MeasA`=0, `CableA`=160, `SolarOnA`=참, `SolarSpare`=60, `HomeLimit`=200, `HomeLoad`=0, `CarB`=Wants, `StartBtnB`=거짓, `StopBtnB`=거짓, `MeasB`=0, `CableB`=160, `SolarOnB`=거짓, `SchedOnA`=거짓, `SchedOnB`=거짓, `CardId`=0, `LeakA`=거짓, `TempA`=250, `LeakB`=거짓, `TempB`=250, `pre(RelayA)`=참, `pre(RelayB)`=참, `pre(RequestA)`=참, `pre(RequestB)`=참, `pre(RestingA)`=거짓, `pre(RestingB)`=거짓, `pre(UserA)`=1, `pre(UserB)`=2, `pre(LockA)`=참, `pre(LockB)`=참, `pre(FaultA)`=NoFault, `pre(FaultB)`=NoFault, `pre(NeedResetA)`=거짓, `pre(NeedResetB)`=거짓, `pre(FaultLeftA)`=0, `pre(FaultLeftB)`=0, `pre(HotA)`=거짓, `pre(HotB)`=거짓, `pre(HeatCapA)`=320, `pre(HeatCapB)`=320, `pre(BaseA)`=60, `pre(BaseB)`=60, `pre(OfferA)`=60, `pre(OfferB)`=60, `pre(LongRestA)`=거짓, `pre(LongRestB)`=거짓, `pre(JoinLeftA)`=0, `pre(JoinLeftB)`=0, `pre(OverCountA)`=0, `pre(OverCountB)`=0, `pre(ObeyedA)`=60, `pre(ObeyedB)`=60, `pre(RefillLeftA)`=0, `pre(RefillLeftB)`=0, `pre(WasFullA)`=거짓, `pre(WasFullB)`=거짓, `pre(CardAgeA)`=1055, `pre(CardAgeB)`=1053, `pre(ArmedA)`=참, `pre(ArmedB)`=참, `pre(BridgeA)`=0, `pre(BridgeB)`=0, `pre(CardDayA)`=1055, `pre(CardDayB)`=1053, `pre(ServedA)`=참, `pre(ServedB)`=참, `pre(StartSeenA)`=거짓, `pre(StartSeenB)`=거짓, `pre(NeedTapA)`=거짓, `pre(NeedTapB)`=거짓, `pre(BeganA)`=참, `pre(BeganB)`=참, `pre(SkipA)`=거짓, `pre(SkipB)`=거짓, `pre(AwaitingA)`=거짓, `pre(AwaitingB)`=거짓, `pre(WindowA)`=거짓, `pre(WindowB)`=거짓, `pre(WaitCountA)`=0, `pre(WaitCountB)`=0, `pre(FinishedA)`=거짓, `pre(FinishedB)`=거짓, `pre(RoomCount)`=100, `pre(SunCount)`=600, `pre(PairCount)`=0, `pre(WideCount)`=600, `pre(LastLoad)`=0, `pre(BadCount)`=0, `pre(CardSeen)`=0, `PrioBtnA`=거짓, `PrioBtnB`=거짓, `pre(PrioA)`=거짓, `pre(PrioB)`=거짓) | `RelayA`=참, `OfferA`=60, `LampA`=Charging, `RelayB`=참, `OfferB`=60, `LampB`=Charging | 승인 · 담당자 · 2026-12-26 |
| CHG-S507 | 어느 쪽에도 우선이 걸려 있지 않음. 집 한도 40A, 집의 다른 전류 0A, 케이블 16A 둘. A만 태양광 모드이고 태양광에서 10A가 남음. 함께 충전 중 → A도 B도 10A (`CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `MeasA`=100, `CableA`=160, `SolarOnA`=참, `SolarSpare`=100, `HomeLimit`=400, `HomeLoad`=0, `CarB`=Wants, `StartBtnB`=거짓, `StopBtnB`=거짓, `MeasB`=100, `CableB`=160, `SolarOnB`=거짓, `SchedOnA`=거짓, `SchedOnB`=거짓, `CardId`=0, `LeakA`=거짓, `TempA`=250, `LeakB`=거짓, `TempB`=250, `pre(RelayA)`=참, `pre(RelayB)`=참, `pre(RequestA)`=참, `pre(RequestB)`=참, `pre(RestingA)`=거짓, `pre(RestingB)`=거짓, `pre(UserA)`=1, `pre(UserB)`=2, `pre(LockA)`=참, `pre(LockB)`=참, `pre(FaultA)`=NoFault, `pre(FaultB)`=NoFault, `pre(NeedResetA)`=거짓, `pre(NeedResetB)`=거짓, `pre(FaultLeftA)`=0, `pre(FaultLeftB)`=0, `pre(HotA)`=거짓, `pre(HotB)`=거짓, `pre(HeatCapA)`=320, `pre(HeatCapB)`=320, `pre(BaseA)`=100, `pre(BaseB)`=100, `pre(OfferA)`=100, `pre(OfferB)`=100, `pre(LongRestA)`=거짓, `pre(LongRestB)`=거짓, `pre(JoinLeftA)`=0, `pre(JoinLeftB)`=0, `pre(OverCountA)`=0, `pre(OverCountB)`=0, `pre(ObeyedA)`=100, `pre(ObeyedB)`=100, `pre(RefillLeftA)`=0, `pre(RefillLeftB)`=0, `pre(WasFullA)`=거짓, `pre(WasFullB)`=거짓, `pre(CardAgeA)`=1056, `pre(CardAgeB)`=1054, `pre(ArmedA)`=참, `pre(ArmedB)`=참, `pre(BridgeA)`=0, `pre(BridgeB)`=0, `pre(CardDayA)`=1056, `pre(CardDayB)`=1054, `pre(ServedA)`=참, `pre(ServedB)`=참, `pre(StartSeenA)`=거짓, `pre(StartSeenB)`=거짓, `pre(NeedTapA)`=거짓, `pre(NeedTapB)`=거짓, `pre(BeganA)`=참, `pre(BeganB)`=참, `pre(SkipA)`=거짓, `pre(SkipB)`=거짓, `pre(AwaitingA)`=거짓, `pre(AwaitingB)`=거짓, `pre(WindowA)`=거짓, `pre(WindowB)`=거짓, `pre(WaitCountA)`=0, `pre(WaitCountB)`=0, `pre(FinishedA)`=거짓, `pre(FinishedB)`=거짓, `pre(RoomCount)`=100, `pre(SunCount)`=600, `pre(PairCount)`=0, `pre(WideCount)`=600, `pre(LastLoad)`=0, `pre(BadCount)`=0, `pre(CardSeen)`=0, `PrioBtnA`=거짓, `PrioBtnB`=거짓, `pre(PrioA)`=거짓, `pre(PrioB)`=거짓) | `RelayA`=참, `OfferA`=100, `LampA`=Charging, `RelayB`=참, `OfferB`=100, `LampB`=Charging | 승인 · 담당자 · 2026-12-26 |
| CHG-S508 | 예약 23:00~07:00과 태양광 모드를 모두 켬. 카드를 대고 시작 버튼까지 눌러 걸어 둠. 집 한도 40A, 집의 다른 전류 0A, 케이블 16A. 23:00이 되고 태양광에서 남는 전기는 0A → 바로 16A로 충전 (`CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `MeasA`=0, `CableA`=160, `SolarOnA`=참, `SolarSpare`=0, `HomeLimit`=400, `HomeLoad`=0, `CarB`=NoCar, `StartBtnB`=거짓, `StopBtnB`=거짓, `MeasB`=0, `CableB`=160, `SolarOnB`=거짓, `SchedOnA`=참, `SchedOnB`=거짓, `CardId`=0, `LeakA`=거짓, `TempA`=250, `LeakB`=거짓, `TempB`=250, `Clock`=1380, `SchedStartA`=1380, `SchedEndA`=420, `pre(RelayA)`=거짓, `pre(RelayB)`=거짓, `pre(RequestA)`=거짓, `pre(RequestB)`=거짓, `pre(RestingA)`=거짓, `pre(RestingB)`=거짓, `pre(UserA)`=1, `pre(UserB)`=0, `pre(LockA)`=거짓, `pre(LockB)`=거짓, `pre(FaultA)`=NoFault, `pre(FaultB)`=NoFault, `pre(NeedResetA)`=거짓, `pre(NeedResetB)`=거짓, `pre(FaultLeftA)`=0, `pre(FaultLeftB)`=0, `pre(HotA)`=거짓, `pre(HotB)`=거짓, `pre(HeatCapA)`=320, `pre(HeatCapB)`=320, `pre(BaseA)`=0, `pre(BaseB)`=0, `pre(OfferA)`=0, `pre(OfferB)`=0, `pre(LongRestA)`=거짓, `pre(LongRestB)`=거짓, `pre(JoinLeftA)`=0, `pre(JoinLeftB)`=0, `pre(OverCountA)`=0, `pre(OverCountB)`=0, `pre(ObeyedA)`=0, `pre(ObeyedB)`=0, `pre(RefillLeftA)`=0, `pre(RefillLeftB)`=0, `pre(WasFullA)`=거짓, `pre(WasFullB)`=거짓, `pre(CardAgeA)`=902, `pre(CardAgeB)`=6001, `pre(ArmedA)`=참, `pre(ArmedB)`=거짓, `pre(BridgeA)`=0, `pre(BridgeB)`=0, `pre(CardDayA)`=902, `pre(CardDayB)`=864001, `pre(ServedA)`=거짓, `pre(ServedB)`=거짓, `pre(StartSeenA)`=거짓, `pre(StartSeenB)`=거짓, `pre(NeedTapA)`=거짓, `pre(NeedTapB)`=거짓, `pre(BeganA)`=거짓, `pre(BeganB)`=거짓, `pre(SkipA)`=거짓, `pre(SkipB)`=거짓, `pre(AwaitingA)`=참, `pre(AwaitingB)`=거짓, `pre(WindowA)`=거짓, `pre(WindowB)`=거짓, `pre(WaitCountA)`=0, `pre(WaitCountB)`=0, `pre(FinishedA)`=거짓, `pre(FinishedB)`=거짓, `pre(RoomCount)`=100, `pre(SunCount)`=0, `pre(PairCount)`=0, `pre(WideCount)`=600, `pre(LastLoad)`=0, `pre(BadCount)`=0, `pre(CardSeen)`=0, `pre(SchedStartA)`=1380, `pre(SchedEndA)`=420) | `RelayA`=참, `OfferA`=160, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| CHG-S509 | 어느 쪽에도 우선이 걸려 있지 않음. 예약 23:00~07:00과 태양광 모드를 모두 켬. 카드를 대고 시작 버튼까지 눌러 걸어 둠. 집 한도 40A, 집의 다른 전류 0A, 케이블 16A. 낮 12:00에 태양광에서 15A가 남음 → 충전하지 않고 기다리는 중 표시 (`CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `MeasA`=0, `CableA`=160, `SolarOnA`=참, `SolarSpare`=150, `HomeLimit`=400, `HomeLoad`=0, `CarB`=NoCar, `StartBtnB`=거짓, `StopBtnB`=거짓, `MeasB`=0, `CableB`=160, `SolarOnB`=거짓, `SchedOnA`=참, `SchedOnB`=거짓, `CardId`=0, `LeakA`=거짓, `TempA`=250, `LeakB`=거짓, `TempB`=250, `Clock`=720, `SchedStartA`=1380, `SchedEndA`=420, `pre(RelayA)`=거짓, `pre(RelayB)`=거짓, `pre(RequestA)`=거짓, `pre(RequestB)`=거짓, `pre(RestingA)`=거짓, `pre(RestingB)`=거짓, `pre(UserA)`=1, `pre(UserB)`=0, `pre(LockA)`=거짓, `pre(LockB)`=거짓, `pre(FaultA)`=NoFault, `pre(FaultB)`=NoFault, `pre(NeedResetA)`=거짓, `pre(NeedResetB)`=거짓, `pre(FaultLeftA)`=0, `pre(FaultLeftB)`=0, `pre(HotA)`=거짓, `pre(HotB)`=거짓, `pre(HeatCapA)`=320, `pre(HeatCapB)`=320, `pre(BaseA)`=0, `pre(BaseB)`=0, `pre(OfferA)`=0, `pre(OfferB)`=0, `pre(LongRestA)`=거짓, `pre(LongRestB)`=거짓, `pre(JoinLeftA)`=0, `pre(JoinLeftB)`=0, `pre(OverCountA)`=0, `pre(OverCountB)`=0, `pre(ObeyedA)`=0, `pre(ObeyedB)`=0, `pre(RefillLeftA)`=0, `pre(RefillLeftB)`=0, `pre(WasFullA)`=거짓, `pre(WasFullB)`=거짓, `pre(CardAgeA)`=902, `pre(CardAgeB)`=6001, `pre(ArmedA)`=참, `pre(ArmedB)`=거짓, `pre(BridgeA)`=0, `pre(BridgeB)`=0, `pre(CardDayA)`=902, `pre(CardDayB)`=864001, `pre(ServedA)`=거짓, `pre(ServedB)`=거짓, `pre(StartSeenA)`=거짓, `pre(StartSeenB)`=거짓, `pre(NeedTapA)`=거짓, `pre(NeedTapB)`=거짓, `pre(BeganA)`=거짓, `pre(BeganB)`=거짓, `pre(SkipA)`=거짓, `pre(SkipB)`=거짓, `pre(AwaitingA)`=참, `pre(AwaitingB)`=거짓, `pre(WindowA)`=거짓, `pre(WindowB)`=거짓, `pre(WaitCountA)`=0, `pre(WaitCountB)`=0, `pre(FinishedA)`=거짓, `pre(FinishedB)`=거짓, `pre(RoomCount)`=100, `pre(SunCount)`=200, `pre(PairCount)`=200, `pre(WideCount)`=600, `pre(LastLoad)`=0, `pre(BadCount)`=0, `pre(CardSeen)`=0, `pre(SchedStartA)`=1380, `pre(SchedEndA)`=420, `PrioBtnA`=거짓, `PrioBtnB`=거짓, `pre(PrioA)`=거짓, `pre(PrioB)`=거짓) | `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |
| CHG-S510 | 어느 쪽에도 우선이 걸려 있지 않음. 예약 23:00~07:00과 태양광 모드를 모두 켬. 카드를 대고 시작 버튼까지 눌러 걸어 둠. 집 한도 40A, 집의 다른 전류 0A, 케이블 16A. 예약으로 16A로 충전 중 01:00에 예약을 끔, 태양광에서 남는 전기는 0A → 6A로 낮아짐 (10분 뒤 끊고 해를 기다림) (`CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `MeasA`=160, `CableA`=160, `SolarOnA`=참, `SolarSpare`=0, `HomeLimit`=400, `HomeLoad`=0, `CarB`=NoCar, `StartBtnB`=거짓, `StopBtnB`=거짓, `MeasB`=0, `CableB`=160, `SolarOnB`=거짓, `SchedOnA`=거짓, `SchedOnB`=거짓, `CardId`=0, `LeakA`=거짓, `TempA`=250, `LeakB`=거짓, `TempB`=250, `pre(RelayA)`=참, `pre(RelayB)`=거짓, `pre(RequestA)`=참, `pre(RequestB)`=거짓, `pre(RestingA)`=거짓, `pre(RestingB)`=거짓, `pre(UserA)`=1, `pre(UserB)`=0, `pre(LockA)`=참, `pre(LockB)`=거짓, `pre(FaultA)`=NoFault, `pre(FaultB)`=NoFault, `pre(NeedResetA)`=거짓, `pre(NeedResetB)`=거짓, `pre(FaultLeftA)`=0, `pre(FaultLeftB)`=0, `pre(HotA)`=거짓, `pre(HotB)`=거짓, `pre(HeatCapA)`=320, `pre(HeatCapB)`=320, `pre(BaseA)`=160, `pre(BaseB)`=0, `pre(OfferA)`=160, `pre(OfferB)`=0, `pre(LongRestA)`=거짓, `pre(LongRestB)`=거짓, `pre(JoinLeftA)`=0, `pre(JoinLeftB)`=0, `pre(OverCountA)`=0, `pre(OverCountB)`=0, `pre(ObeyedA)`=160, `pre(ObeyedB)`=0, `pre(RefillLeftA)`=0, `pre(RefillLeftB)`=0, `pre(WasFullA)`=거짓, `pre(WasFullB)`=거짓, `pre(CardAgeA)`=902, `pre(CardAgeB)`=6001, `pre(ArmedA)`=참, `pre(ArmedB)`=거짓, `pre(BridgeA)`=0, `pre(BridgeB)`=0, `pre(CardDayA)`=902, `pre(CardDayB)`=864001, `pre(ServedA)`=참, `pre(ServedB)`=거짓, `pre(StartSeenA)`=거짓, `pre(StartSeenB)`=거짓, `pre(NeedTapA)`=거짓, `pre(NeedTapB)`=거짓, `pre(BeganA)`=참, `pre(BeganB)`=거짓, `pre(SkipA)`=거짓, `pre(SkipB)`=거짓, `pre(AwaitingA)`=거짓, `pre(AwaitingB)`=거짓, `pre(WindowA)`=참, `pre(WindowB)`=거짓, `pre(WaitCountA)`=0, `pre(WaitCountB)`=0, `pre(FinishedA)`=거짓, `pre(FinishedB)`=거짓, `pre(RoomCount)`=100, `pre(SunCount)`=0, `pre(PairCount)`=0, `pre(WideCount)`=600, `pre(LastLoad)`=0, `pre(BadCount)`=0, `pre(CardSeen)`=0, `PrioBtnA`=거짓, `PrioBtnB`=거짓, `pre(PrioA)`=거짓, `pre(PrioB)`=거짓) | `RelayA`=참, `OfferA`=60, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| CHG-S511 | 어느 쪽에도 우선이 걸려 있지 않음. 집 한도 40A, 집의 다른 전류 0A, 케이블 16A 둘. 태양광 모드인 차 두 대가 합쳐서 10분 동안 6A씩 이어 간 뒤에도 남는 전기가 10A임 → A만 계속 충전하며 10A까지 올리고, B는 끊고 기다리는 중 표시 (`CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `MeasA`=60, `CableA`=160, `SolarOnA`=참, `SolarSpare`=100, `HomeLimit`=400, `HomeLoad`=0, `CarB`=Wants, `StartBtnB`=거짓, `StopBtnB`=거짓, `MeasB`=60, `CableB`=160, `SolarOnB`=참, `SchedOnA`=거짓, `SchedOnB`=거짓, `CardId`=0, `LeakA`=거짓, `TempA`=250, `LeakB`=거짓, `TempB`=250, `pre(RelayA)`=참, `pre(RelayB)`=참, `pre(RequestA)`=참, `pre(RequestB)`=참, `pre(RestingA)`=거짓, `pre(RestingB)`=거짓, `pre(UserA)`=1, `pre(UserB)`=2, `pre(LockA)`=참, `pre(LockB)`=참, `pre(FaultA)`=NoFault, `pre(FaultB)`=NoFault, `pre(NeedResetA)`=거짓, `pre(NeedResetB)`=거짓, `pre(FaultLeftA)`=0, `pre(FaultLeftB)`=0, `pre(HotA)`=거짓, `pre(HotB)`=거짓, `pre(HeatCapA)`=320, `pre(HeatCapB)`=320, `pre(BaseA)`=60, `pre(BaseB)`=60, `pre(OfferA)`=60, `pre(OfferB)`=60, `pre(LongRestA)`=거짓, `pre(LongRestB)`=거짓, `pre(JoinLeftA)`=0, `pre(JoinLeftB)`=0, `pre(OverCountA)`=0, `pre(OverCountB)`=0, `pre(ObeyedA)`=60, `pre(ObeyedB)`=60, `pre(RefillLeftA)`=0, `pre(RefillLeftB)`=0, `pre(WasFullA)`=거짓, `pre(WasFullB)`=거짓, `pre(CardAgeA)`=6001, `pre(CardAgeB)`=6001, `pre(ArmedA)`=참, `pre(ArmedB)`=참, `pre(BridgeA)`=6000, `pre(BridgeB)`=6000, `pre(CardDayA)`=7255, `pre(CardDayB)`=7253, `pre(ServedA)`=참, `pre(ServedB)`=참, `pre(StartSeenA)`=거짓, `pre(StartSeenB)`=거짓, `pre(NeedTapA)`=거짓, `pre(NeedTapB)`=거짓, `pre(BeganA)`=참, `pre(BeganB)`=참, `pre(SkipA)`=거짓, `pre(SkipB)`=거짓, `pre(AwaitingA)`=거짓, `pre(AwaitingB)`=거짓, `pre(WindowA)`=거짓, `pre(WindowB)`=거짓, `pre(WaitCountA)`=0, `pre(WaitCountB)`=0, `pre(FinishedA)`=거짓, `pre(FinishedB)`=거짓, `pre(RoomCount)`=100, `pre(SunCount)`=1, `pre(PairCount)`=0, `pre(WideCount)`=600, `pre(LastLoad)`=0, `pre(BadCount)`=0, `pre(CardSeen)`=0, `PrioBtnA`=거짓, `PrioBtnB`=거짓, `pre(PrioA)`=거짓, `pre(PrioB)`=거짓) | `RelayA`=참, `OfferA`=61, `LampA`=Charging, `RelayB`=거짓, `OfferB`=0, `LampB`=Waiting | 승인 · 담당자 · 2026-12-26 |
| CHG-S512 | 어느 쪽에도 우선이 걸려 있지 않음. 집 한도 40A, 집의 다른 전류 0A, 케이블 16A 둘. 태양광에서 10A가 남고 태양광 모드인 A가 10A로 충전 중, 역시 태양광 모드인 B의 시작 버튼을 누름 → A는 10A 그대로, B는 기다리는 중 표시 (`CarA`=Wants, `StartBtnA`=참, `StopBtnA`=거짓, `MeasA`=0, `CableA`=160, `SolarOnA`=참, `SolarSpare`=100, `HomeLimit`=400, `HomeLoad`=0, `CarB`=Wants, `StartBtnB`=참, `StopBtnB`=거짓, `MeasB`=0, `CableB`=160, `SolarOnB`=참, `SchedOnA`=거짓, `SchedOnB`=거짓, `CardId`=0, `LeakA`=거짓, `TempA`=250, `LeakB`=거짓, `TempB`=250, `pre(RelayA)`=참, `pre(RelayB)`=거짓, `pre(RequestA)`=참, `pre(RequestB)`=거짓, `pre(RestingA)`=거짓, `pre(RestingB)`=거짓, `pre(UserA)`=1, `pre(UserB)`=2, `pre(LockA)`=참, `pre(LockB)`=거짓, `pre(FaultA)`=NoFault, `pre(FaultB)`=NoFault, `pre(NeedResetA)`=거짓, `pre(NeedResetB)`=거짓, `pre(FaultLeftA)`=0, `pre(FaultLeftB)`=0, `pre(HotA)`=거짓, `pre(HotB)`=거짓, `pre(HeatCapA)`=320, `pre(HeatCapB)`=320, `pre(BaseA)`=100, `pre(BaseB)`=0, `pre(OfferA)`=100, `pre(OfferB)`=0, `pre(LongRestA)`=거짓, `pre(LongRestB)`=거짓, `pre(JoinLeftA)`=0, `pre(JoinLeftB)`=0, `pre(OverCountA)`=0, `pre(OverCountB)`=0, `pre(ObeyedA)`=100, `pre(ObeyedB)`=0, `pre(RefillLeftA)`=0, `pre(RefillLeftB)`=0, `pre(WasFullA)`=거짓, `pre(WasFullB)`=거짓, `pre(CardAgeA)`=754, `pre(CardAgeB)`=752, `pre(ArmedA)`=참, `pre(ArmedB)`=거짓, `pre(BridgeA)`=0, `pre(BridgeB)`=0, `pre(CardDayA)`=754, `pre(CardDayB)`=752, `pre(ServedA)`=참, `pre(ServedB)`=거짓, `pre(StartSeenA)`=참, `pre(StartSeenB)`=거짓, `pre(NeedTapA)`=거짓, `pre(NeedTapB)`=거짓, `pre(BeganA)`=참, `pre(BeganB)`=거짓, `pre(SkipA)`=거짓, `pre(SkipB)`=거짓, `pre(AwaitingA)`=거짓, `pre(AwaitingB)`=거짓, `pre(WindowA)`=거짓, `pre(WindowB)`=거짓, `pre(WaitCountA)`=0, `pre(WaitCountB)`=0, `pre(FinishedA)`=거짓, `pre(FinishedB)`=거짓, `pre(RoomCount)`=100, `pre(SunCount)`=600, `pre(PairCount)`=0, `pre(WideCount)`=600, `pre(LastLoad)`=0, `pre(BadCount)`=0, `pre(CardSeen)`=0, `PrioBtnA`=거짓, `PrioBtnB`=거짓, `pre(PrioA)`=거짓, `pre(PrioB)`=거짓) | `RelayA`=참, `OfferA`=100, `LampA`=Charging, `RelayB`=거짓, `OfferB`=0, `LampB`=Waiting | 승인 · 담당자 · 2026-12-26 |
| CHG-S513 | 어느 쪽에도 우선이 걸려 있지 않음. 집 한도 10A, 집의 다른 전류 0A, 케이블 16A 둘. 보통 차 A가 10A로 충전 중 태양광 모드인 B의 시작 버튼을 누름, 태양광에서 8A가 남음 → A는 끊고 기다리는 중, B가 8A로 충전 (`CarA`=Wants, `StartBtnA`=참, `StopBtnA`=거짓, `MeasA`=100, `CableA`=160, `SolarOnA`=거짓, `SolarSpare`=80, `HomeLimit`=100, `HomeLoad`=0, `CarB`=Wants, `StartBtnB`=참, `StopBtnB`=거짓, `MeasB`=0, `CableB`=160, `SolarOnB`=참, `SchedOnA`=거짓, `SchedOnB`=거짓, `CardId`=0, `LeakA`=거짓, `TempA`=250, `LeakB`=거짓, `TempB`=250, `pre(RelayA)`=참, `pre(RelayB)`=거짓, `pre(RequestA)`=참, `pre(RequestB)`=거짓, `pre(RestingA)`=거짓, `pre(RestingB)`=거짓, `pre(UserA)`=1, `pre(UserB)`=2, `pre(LockA)`=참, `pre(LockB)`=거짓, `pre(FaultA)`=NoFault, `pre(FaultB)`=NoFault, `pre(NeedResetA)`=거짓, `pre(NeedResetB)`=거짓, `pre(FaultLeftA)`=0, `pre(FaultLeftB)`=0, `pre(HotA)`=거짓, `pre(HotB)`=거짓, `pre(HeatCapA)`=320, `pre(HeatCapB)`=320, `pre(BaseA)`=100, `pre(BaseB)`=0, `pre(OfferA)`=100, `pre(OfferB)`=0, `pre(LongRestA)`=거짓, `pre(LongRestB)`=거짓, `pre(JoinLeftA)`=0, `pre(JoinLeftB)`=0, `pre(OverCountA)`=0, `pre(OverCountB)`=0, `pre(ObeyedA)`=100, `pre(ObeyedB)`=0, `pre(RefillLeftA)`=0, `pre(RefillLeftB)`=0, `pre(WasFullA)`=거짓, `pre(WasFullB)`=거짓, `pre(CardAgeA)`=754, `pre(CardAgeB)`=752, `pre(ArmedA)`=참, `pre(ArmedB)`=거짓, `pre(BridgeA)`=0, `pre(BridgeB)`=0, `pre(CardDayA)`=754, `pre(CardDayB)`=752, `pre(ServedA)`=참, `pre(ServedB)`=거짓, `pre(StartSeenA)`=참, `pre(StartSeenB)`=거짓, `pre(NeedTapA)`=거짓, `pre(NeedTapB)`=거짓, `pre(BeganA)`=참, `pre(BeganB)`=거짓, `pre(SkipA)`=거짓, `pre(SkipB)`=거짓, `pre(AwaitingA)`=거짓, `pre(AwaitingB)`=거짓, `pre(WindowA)`=거짓, `pre(WindowB)`=거짓, `pre(WaitCountA)`=0, `pre(WaitCountB)`=0, `pre(FinishedA)`=거짓, `pre(FinishedB)`=거짓, `pre(RoomCount)`=100, `pre(SunCount)`=600, `pre(PairCount)`=0, `pre(WideCount)`=0, `pre(LastLoad)`=0, `pre(BadCount)`=0, `pre(CardSeen)`=0, `PrioBtnA`=거짓, `PrioBtnB`=거짓, `pre(PrioA)`=거짓, `pre(PrioB)`=거짓) | `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting, `RelayB`=참, `OfferB`=80, `LampB`=Charging | 승인 · 담당자 · 2026-12-26 |
| CHG-S514 | 어느 쪽에도 우선이 걸려 있지 않음. 집 한도 40A, 집의 다른 전류 0A, 케이블 16A, 예약은 꺼져 있음. 태양광 모드로 시작 버튼을 눌렀지만 해가 없어 한 번도 충전하지 못하고 기다림. 낮 12시에 카드를 댔고 시계가 다음 날 12시가 됨 → 인증이 지워지고 꽂혀 있음 표시 (`CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `MeasA`=0, `CableA`=160, `SolarOnA`=참, `SolarSpare`=0, `HomeLimit`=400, `HomeLoad`=0, `CarB`=NoCar, `StartBtnB`=거짓, `StopBtnB`=거짓, `MeasB`=0, `CableB`=160, `SolarOnB`=거짓, `SchedOnA`=거짓, `SchedOnB`=거짓, `CardId`=0, `LeakA`=거짓, `TempA`=250, `LeakB`=거짓, `TempB`=250, `pre(RelayA)`=거짓, `pre(RelayB)`=거짓, `pre(RequestA)`=참, `pre(RequestB)`=거짓, `pre(RestingA)`=참, `pre(RestingB)`=거짓, `pre(UserA)`=1, `pre(UserB)`=0, `pre(LockA)`=거짓, `pre(LockB)`=거짓, `pre(FaultA)`=NoFault, `pre(FaultB)`=NoFault, `pre(NeedResetA)`=거짓, `pre(NeedResetB)`=거짓, `pre(FaultLeftA)`=0, `pre(FaultLeftB)`=0, `pre(HotA)`=거짓, `pre(HotB)`=거짓, `pre(HeatCapA)`=320, `pre(HeatCapB)`=320, `pre(BaseA)`=0, `pre(BaseB)`=0, `pre(OfferA)`=0, `pre(OfferB)`=0, `pre(LongRestA)`=거짓, `pre(LongRestB)`=거짓, `pre(JoinLeftA)`=0, `pre(JoinLeftB)`=0, `pre(OverCountA)`=0, `pre(OverCountB)`=0, `pre(ObeyedA)`=0, `pre(ObeyedB)`=0, `pre(RefillLeftA)`=0, `pre(RefillLeftB)`=0, `pre(WasFullA)`=거짓, `pre(WasFullB)`=거짓, `pre(CardAgeA)`=3, `pre(CardAgeB)`=6001, `pre(ArmedA)`=참, `pre(ArmedB)`=거짓, `pre(BridgeA)`=0, `pre(BridgeB)`=0, `pre(CardDayA)`=863000, `pre(CardDayB)`=864001, `pre(ServedA)`=거짓, `pre(ServedB)`=거짓, `pre(StartSeenA)`=거짓, `pre(StartSeenB)`=거짓, `pre(NeedTapA)`=거짓, `pre(NeedTapB)`=거짓, `pre(BeganA)`=거짓, `pre(BeganB)`=거짓, `pre(SkipA)`=거짓, `pre(SkipB)`=거짓, `pre(AwaitingA)`=거짓, `pre(AwaitingB)`=거짓, `pre(WindowA)`=거짓, `pre(WindowB)`=거짓, `pre(WaitCountA)`=0, `pre(WaitCountB)`=0, `pre(FinishedA)`=거짓, `pre(FinishedB)`=거짓, `pre(RoomCount)`=4, `pre(SunCount)`=0, `pre(PairCount)`=0, `pre(WideCount)`=4, `pre(LastLoad)`=0, `pre(BadCount)`=0, `pre(CardSeen)`=0, `PrioBtnA`=거짓, `PrioBtnB`=거짓, `pre(PrioA)`=거짓, `pre(PrioB)`=거짓, `pre(CardMinA)`=1439, `Clock`=720, `pre(Clock)`=719) | `RelayA`=거짓, `UserA`=0, `LampA`=Plugged | 승인 · 담당자 · 2026-12-26 |
| CHG-S515 | 어느 쪽에도 우선이 걸려 있지 않음. 집 한도 10A, 집의 다른 전류 0A, 케이블 16A 둘. 태양광 모드인 B가 8A로 충전하고 보통 차 A는 쉬는 중 구름이 끼어 남는 전기가 5A가 됨 → B는 이어 가지 않고 바로 쉬고, A가 바로 10A로 충전 (`CarA`=Wants, `StartBtnA`=참, `StopBtnA`=거짓, `MeasA`=0, `CableA`=160, `SolarOnA`=거짓, `SolarSpare`=50, `HomeLimit`=100, `HomeLoad`=0, `CarB`=Wants, `StartBtnB`=거짓, `StopBtnB`=거짓, `MeasB`=80, `CableB`=160, `SolarOnB`=참, `SchedOnA`=거짓, `SchedOnB`=거짓, `CardId`=0, `LeakA`=거짓, `TempA`=250, `LeakB`=거짓, `TempB`=250, `pre(RelayA)`=거짓, `pre(RelayB)`=참, `pre(RequestA)`=참, `pre(RequestB)`=참, `pre(RestingA)`=참, `pre(RestingB)`=거짓, `pre(UserA)`=1, `pre(UserB)`=2, `pre(LockA)`=참, `pre(LockB)`=참, `pre(FaultA)`=NoFault, `pre(FaultB)`=NoFault, `pre(NeedResetA)`=거짓, `pre(NeedResetB)`=거짓, `pre(FaultLeftA)`=0, `pre(FaultLeftB)`=0, `pre(HotA)`=거짓, `pre(HotB)`=거짓, `pre(HeatCapA)`=320, `pre(HeatCapB)`=320, `pre(BaseA)`=0, `pre(BaseB)`=80, `pre(OfferA)`=0, `pre(OfferB)`=80, `pre(LongRestA)`=거짓, `pre(LongRestB)`=거짓, `pre(JoinLeftA)`=0, `pre(JoinLeftB)`=0, `pre(OverCountA)`=0, `pre(OverCountB)`=0, `pre(ObeyedA)`=0, `pre(ObeyedB)`=80, `pre(RefillLeftA)`=0, `pre(RefillLeftB)`=0, `pre(WasFullA)`=거짓, `pre(WasFullB)`=거짓, `pre(CardAgeA)`=775, `pre(CardAgeB)`=773, `pre(ArmedA)`=참, `pre(ArmedB)`=참, `pre(BridgeA)`=0, `pre(BridgeB)`=0, `pre(CardDayA)`=775, `pre(CardDayB)`=773, `pre(ServedA)`=참, `pre(ServedB)`=참, `pre(StartSeenA)`=참, `pre(StartSeenB)`=거짓, `pre(NeedTapA)`=거짓, `pre(NeedTapB)`=거짓, `pre(BeganA)`=참, `pre(BeganB)`=참, `pre(SkipA)`=거짓, `pre(SkipB)`=거짓, `pre(AwaitingA)`=거짓, `pre(AwaitingB)`=거짓, `pre(WindowA)`=거짓, `pre(WindowB)`=거짓, `pre(WaitCountA)`=0, `pre(WaitCountB)`=0, `pre(FinishedA)`=거짓, `pre(FinishedB)`=거짓, `pre(RoomCount)`=100, `pre(SunCount)`=600, `pre(PairCount)`=0, `pre(WideCount)`=0, `pre(LastLoad)`=0, `pre(BadCount)`=0, `pre(CardSeen)`=0, `PrioBtnA`=거짓, `PrioBtnB`=거짓, `pre(PrioA)`=거짓, `pre(PrioB)`=거짓) | `RelayA`=참, `OfferA`=100, `LampA`=Charging, `RelayB`=거짓, `OfferB`=0, `LampB`=Waiting | 승인 · 담당자 · 2026-12-26 |
| CHG-S516 | 어느 쪽에도 우선이 걸려 있지 않음. 집 한도 40A, 집의 다른 전류 0A, 케이블 16A, 예약은 꺼져 있음. 태양광에서 10A가 남기 시작한 지 30초일 때 태양광 모드인 차의 시작 버튼을 누름 → 아직 충전하지 않고 기다리는 중 (30초 뒤 저절로 시작) (`CarA`=Wants, `StartBtnA`=참, `StopBtnA`=거짓, `MeasA`=0, `CableA`=160, `SolarOnA`=참, `SolarSpare`=100, `HomeLimit`=400, `HomeLoad`=0, `CarB`=NoCar, `StartBtnB`=거짓, `StopBtnB`=거짓, `MeasB`=0, `CableB`=160, `SolarOnB`=거짓, `SchedOnA`=거짓, `SchedOnB`=거짓, `CardId`=0, `LeakA`=거짓, `TempA`=250, `LeakB`=거짓, `TempB`=250, `pre(RelayA)`=거짓, `pre(RelayB)`=거짓, `pre(RequestA)`=거짓, `pre(RequestB)`=거짓, `pre(RestingA)`=거짓, `pre(RestingB)`=거짓, `pre(UserA)`=1, `pre(UserB)`=0, `pre(LockA)`=거짓, `pre(LockB)`=거짓, `pre(FaultA)`=NoFault, `pre(FaultB)`=NoFault, `pre(NeedResetA)`=거짓, `pre(NeedResetB)`=거짓, `pre(FaultLeftA)`=0, `pre(FaultLeftB)`=0, `pre(HotA)`=거짓, `pre(HotB)`=거짓, `pre(HeatCapA)`=320, `pre(HeatCapB)`=320, `pre(BaseA)`=0, `pre(BaseB)`=0, `pre(OfferA)`=0, `pre(OfferB)`=0, `pre(LongRestA)`=거짓, `pre(LongRestB)`=거짓, `pre(JoinLeftA)`=0, `pre(JoinLeftB)`=0, `pre(OverCountA)`=0, `pre(OverCountB)`=0, `pre(ObeyedA)`=0, `pre(ObeyedB)`=0, `pre(RefillLeftA)`=0, `pre(RefillLeftB)`=0, `pre(WasFullA)`=거짓, `pre(WasFullB)`=거짓, `pre(CardAgeA)`=401, `pre(CardAgeB)`=6001, `pre(ArmedA)`=거짓, `pre(ArmedB)`=거짓, `pre(BridgeA)`=0, `pre(BridgeB)`=0, `pre(CardDayA)`=401, `pre(CardDayB)`=864001, `pre(ServedA)`=거짓, `pre(ServedB)`=거짓, `pre(StartSeenA)`=거짓, `pre(StartSeenB)`=거짓, `pre(NeedTapA)`=거짓, `pre(NeedTapB)`=거짓, `pre(BeganA)`=거짓, `pre(BeganB)`=거짓, `pre(SkipA)`=거짓, `pre(SkipB)`=거짓, `pre(AwaitingA)`=거짓, `pre(AwaitingB)`=거짓, `pre(WindowA)`=거짓, `pre(WindowB)`=거짓, `pre(WaitCountA)`=0, `pre(WaitCountB)`=0, `pre(FinishedA)`=거짓, `pre(FinishedB)`=거짓, `pre(RoomCount)`=100, `pre(SunCount)`=300, `pre(PairCount)`=0, `pre(WideCount)`=402, `pre(LastLoad)`=0, `pre(BadCount)`=0, `pre(CardSeen)`=0, `PrioBtnA`=거짓, `PrioBtnB`=거짓, `pre(PrioA)`=거짓, `pre(PrioB)`=거짓) | `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |
| CHG-S517 | 예약 23:00~07:00, 낮 12:00. 집 한도 40A, 집의 다른 전류 0A, 케이블 16A, 태양광 모드는 꺼져 있음. 카드만 대고 시작 버튼은 누르지 않은 지 5분일 때 예약을 끔 → 바로 16A로 충전 (`CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `MeasA`=0, `CableA`=160, `SolarOnA`=거짓, `SolarSpare`=0, `HomeLimit`=400, `HomeLoad`=0, `CarB`=NoCar, `StartBtnB`=거짓, `StopBtnB`=거짓, `MeasB`=0, `CableB`=160, `SolarOnB`=거짓, `SchedOnA`=거짓, `SchedOnB`=거짓, `CardId`=0, `LeakA`=거짓, `TempA`=250, `LeakB`=거짓, `TempB`=250, `pre(RelayA)`=거짓, `pre(RelayB)`=거짓, `pre(RequestA)`=거짓, `pre(RequestB)`=거짓, `pre(RestingA)`=거짓, `pre(RestingB)`=거짓, `pre(UserA)`=1, `pre(UserB)`=0, `pre(LockA)`=거짓, `pre(LockB)`=거짓, `pre(FaultA)`=NoFault, `pre(FaultB)`=NoFault, `pre(NeedResetA)`=거짓, `pre(NeedResetB)`=거짓, `pre(FaultLeftA)`=0, `pre(FaultLeftB)`=0, `pre(HotA)`=거짓, `pre(HotB)`=거짓, `pre(HeatCapA)`=320, `pre(HeatCapB)`=320, `pre(BaseA)`=0, `pre(BaseB)`=0, `pre(OfferA)`=0, `pre(OfferB)`=0, `pre(LongRestA)`=거짓, `pre(LongRestB)`=거짓, `pre(JoinLeftA)`=0, `pre(JoinLeftB)`=0, `pre(OverCountA)`=0, `pre(OverCountB)`=0, `pre(ObeyedA)`=0, `pre(ObeyedB)`=0, `pre(RefillLeftA)`=0, `pre(RefillLeftB)`=0, `pre(WasFullA)`=거짓, `pre(WasFullB)`=거짓, `pre(CardAgeA)`=3001, `pre(CardAgeB)`=6001, `pre(ArmedA)`=거짓, `pre(ArmedB)`=거짓, `pre(BridgeA)`=0, `pre(BridgeB)`=0, `pre(CardDayA)`=3001, `pre(CardDayB)`=864001, `pre(ServedA)`=거짓, `pre(ServedB)`=거짓, `pre(StartSeenA)`=거짓, `pre(StartSeenB)`=거짓, `pre(NeedTapA)`=거짓, `pre(NeedTapB)`=거짓, `pre(BeganA)`=거짓, `pre(BeganB)`=거짓, `pre(SkipA)`=거짓, `pre(SkipB)`=거짓, `pre(AwaitingA)`=참, `pre(AwaitingB)`=거짓, `pre(WindowA)`=거짓, `pre(WindowB)`=거짓, `pre(WaitCountA)`=0, `pre(WaitCountB)`=0, `pre(FinishedA)`=거짓, `pre(FinishedB)`=거짓, `pre(RoomCount)`=100, `pre(SunCount)`=0, `pre(PairCount)`=0, `pre(WideCount)`=600, `pre(LastLoad)`=0, `pre(BadCount)`=0, `pre(CardSeen)`=0) | `RelayA`=참, `OfferA`=160, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| CHG-S582 | 집의 다른 전류는 0A, 두 케이블 모두 32A. 두 대가 함께 충전 중. 한도 30A라 15A씩 받던 중 A의 우선 버튼을 누름 → A는 15.1A로 오르기 시작하고 B는 바로 7.5A로 낮아짐 (5초 뒤 A 20A, B 10A) (`CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=320, `MeasA`=0, `SchedOnA`=거짓, `LeakA`=거짓, `TempA`=250, `SolarOnA`=거짓, `PrioBtnA`=참, `pre(RelayA)`=참, `pre(OfferA)`=150, `pre(BaseA)`=150, `pre(HeatCapA)`=320, `pre(HotA)`=거짓, `pre(PrioA)`=거짓, `pre(PrioSeenA)`=거짓, `pre(RequestA)`=참, `pre(RestingA)`=거짓, `pre(UserA)`=1, `pre(FaultA)`=NoFault, `pre(LockA)`=참, `pre(JoinLeftA)`=0, `pre(RefillLeftA)`=0, `pre(NeedTapA)`=거짓, `pre(AwaitingA)`=거짓, `pre(WindowA)`=거짓, `pre(SkipA)`=거짓, `pre(CardAgeA)`=426, `pre(LongRestA)`=거짓, `pre(BeganA)`=참, `pre(ObeyedA)`=150, `pre(BridgeA)`=0, `pre(FinishedA)`=거짓, `pre(StartSeenA)`=거짓, `CarB`=Wants, `StartBtnB`=거짓, `StopBtnB`=거짓, `CableB`=320, `MeasB`=0, `SchedOnB`=거짓, `LeakB`=거짓, `TempB`=250, `SolarOnB`=거짓, `PrioBtnB`=거짓, `pre(RelayB)`=참, `pre(OfferB)`=150, `pre(BaseB)`=150, `pre(HeatCapB)`=320, `pre(HotB)`=거짓, `pre(PrioB)`=거짓, `pre(PrioSeenB)`=거짓, `pre(RequestB)`=참, `pre(RestingB)`=거짓, `pre(UserB)`=2, `pre(FaultB)`=NoFault, `pre(LockB)`=참, `pre(JoinLeftB)`=0, `pre(RefillLeftB)`=0, `pre(NeedTapB)`=거짓, `pre(AwaitingB)`=거짓, `pre(WindowB)`=거짓, `pre(SkipB)`=거짓, `pre(CardAgeB)`=423, `pre(LongRestB)`=거짓, `pre(BeganB)`=참, `pre(ObeyedB)`=150, `pre(BridgeB)`=0, `pre(FinishedB)`=거짓, `pre(StartSeenB)`=거짓, `HomeLimit`=300, `HomeLoad`=0, `CardId`=0, `ResetBtn`=거짓, `pre(RoomCount)`=100, `pre(CardSeen)`=0, `pre(SunCount)`=0) | `RelayA`=참, `OfferA`=151, `PrioA`=참, `RelayB`=참, `OfferB`=75, `PrioB`=거짓 | 승인 · 담당자 · 2026-12-26 |
| CHG-S583 | 두 케이블 모두 32A. 집의 여유 30A. A에 걸려 있던 우선이 10초 전에 B로 옮겨 감 → A 10A, B 20A로 충전, 우선은 B에만 걸림 (`CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=320, `MeasA`=0, `SchedOnA`=거짓, `LeakA`=거짓, `TempA`=250, `SolarOnA`=거짓, `PrioBtnA`=거짓, `pre(RelayA)`=참, `pre(OfferA)`=100, `pre(BaseA)`=100, `pre(HeatCapA)`=320, `pre(HotA)`=거짓, `pre(PrioA)`=거짓, `pre(PrioSeenA)`=거짓, `pre(RequestA)`=참, `pre(RestingA)`=거짓, `pre(UserA)`=1, `pre(FaultA)`=NoFault, `pre(LockA)`=참, `pre(JoinLeftA)`=0, `pre(RefillLeftA)`=0, `pre(NeedTapA)`=거짓, `pre(ArmedA)`=참, `pre(ServedA)`=참, `pre(CardMinA)`=0, `pre(CardDayA)`=627, `pre(NeedResetA)`=거짓, `pre(FaultCountA)`=0, `pre(FaultLeftA)`=0, `pre(WasFullA)`=거짓, `pre(ChargedA)`=거짓, `pre(AwaitingA)`=거짓, `pre(WindowA)`=거짓, `pre(SkipA)`=거짓, `pre(CardAgeA)`=627, `pre(LongRestA)`=거짓, `pre(BeganA)`=참, `pre(ObeyedA)`=99, `pre(BridgeA)`=0, `pre(FinishedA)`=거짓, `pre(StartSeenA)`=거짓, `CarB`=Wants, `StartBtnB`=거짓, `StopBtnB`=거짓, `CableB`=320, `MeasB`=0, `SchedOnB`=거짓, `LeakB`=거짓, `TempB`=250, `SolarOnB`=거짓, `PrioBtnB`=거짓, `pre(RelayB)`=참, `pre(OfferB)`=200, `pre(BaseB)`=200, `pre(HeatCapB)`=320, `pre(HotB)`=거짓, `pre(PrioB)`=참, `pre(PrioSeenB)`=거짓, `pre(RequestB)`=참, `pre(RestingB)`=거짓, `pre(UserB)`=2, `pre(FaultB)`=NoFault, `pre(LockB)`=참, `pre(JoinLeftB)`=0, `pre(RefillLeftB)`=0, `pre(NeedTapB)`=거짓, `pre(ArmedB)`=참, `pre(ServedB)`=참, `pre(CardMinB)`=0, `pre(CardDayB)`=624, `pre(NeedResetB)`=거짓, `pre(FaultCountB)`=0, `pre(FaultLeftB)`=0, `pre(WasFullB)`=거짓, `pre(ChargedB)`=거짓, `pre(AwaitingB)`=거짓, `pre(WindowB)`=거짓, `pre(SkipB)`=거짓, `pre(CardAgeB)`=624, `pre(LongRestB)`=거짓, `pre(BeganB)`=참, `pre(ObeyedB)`=199, `pre(BridgeB)`=0, `pre(FinishedB)`=거짓, `pre(StartSeenB)`=거짓, `HomeLimit`=300, `HomeLoad`=0, `CardId`=0, `ResetBtn`=거짓, `pre(RoomCount)`=100, `pre(CardSeen)`=0, `pre(SunCount)`=0, `pre(SpareCount)`=100, `pre(ResetSeen)`=거짓) | `RelayA`=참, `OfferA`=100, `LampA`=Charging, `PrioA`=거짓, `RelayB`=참, `OfferB`=200, `LampB`=Charging, `PrioB`=참 | 승인 · 담당자 · 2026-12-26 |
| CHG-S584 | 두 케이블 모두 32A. 집의 여유 15A, A에 우선이 걸려 있음 → A 15A로 충전, B는 쉼(기다리는 중) (`CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=320, `MeasA`=0, `SchedOnA`=거짓, `LeakA`=거짓, `TempA`=250, `SolarOnA`=거짓, `PrioBtnA`=거짓, `pre(RelayA)`=참, `pre(OfferA)`=150, `pre(BaseA)`=150, `pre(HeatCapA)`=320, `pre(HotA)`=거짓, `pre(PrioA)`=참, `pre(PrioSeenA)`=거짓, `pre(RequestA)`=참, `pre(RestingA)`=거짓, `pre(UserA)`=1, `pre(FaultA)`=NoFault, `pre(LockA)`=참, `pre(JoinLeftA)`=0, `pre(RefillLeftA)`=0, `pre(NeedTapA)`=거짓, `pre(ArmedA)`=참, `pre(ServedA)`=참, `pre(CardMinA)`=0, `pre(CardDayA)`=527, `pre(NeedResetA)`=거짓, `pre(FaultCountA)`=0, `pre(FaultLeftA)`=0, `pre(WasFullA)`=거짓, `pre(ChargedA)`=거짓, `pre(AwaitingA)`=거짓, `pre(WindowA)`=거짓, `pre(SkipA)`=거짓, `pre(CardAgeA)`=527, `pre(LongRestA)`=거짓, `pre(BeganA)`=참, `pre(ObeyedA)`=150, `pre(BridgeA)`=0, `pre(FinishedA)`=거짓, `pre(StartSeenA)`=거짓, `CarB`=Wants, `StartBtnB`=거짓, `StopBtnB`=거짓, `CableB`=320, `MeasB`=0, `SchedOnB`=거짓, `LeakB`=거짓, `TempB`=250, `SolarOnB`=거짓, `PrioBtnB`=거짓, `pre(RelayB)`=거짓, `pre(OfferB)`=0, `pre(BaseB)`=0, `pre(HeatCapB)`=320, `pre(HotB)`=거짓, `pre(PrioB)`=거짓, `pre(PrioSeenB)`=거짓, `pre(RequestB)`=참, `pre(RestingB)`=참, `pre(UserB)`=2, `pre(FaultB)`=NoFault, `pre(LockB)`=참, `pre(JoinLeftB)`=0, `pre(RefillLeftB)`=0, `pre(NeedTapB)`=거짓, `pre(ArmedB)`=참, `pre(ServedB)`=참, `pre(CardMinB)`=0, `pre(CardDayB)`=524, `pre(NeedResetB)`=거짓, `pre(FaultCountB)`=0, `pre(FaultLeftB)`=0, `pre(WasFullB)`=거짓, `pre(ChargedB)`=거짓, `pre(AwaitingB)`=거짓, `pre(WindowB)`=거짓, `pre(SkipB)`=거짓, `pre(CardAgeB)`=524, `pre(LongRestB)`=거짓, `pre(BeganB)`=참, `pre(ObeyedB)`=0, `pre(BridgeB)`=0, `pre(FinishedB)`=거짓, `pre(StartSeenB)`=거짓, `HomeLimit`=150, `HomeLoad`=0, `CardId`=0, `ResetBtn`=거짓, `pre(RoomCount)`=100, `pre(CardSeen)`=0, `pre(SunCount)`=0, `pre(SpareCount)`=0, `pre(ResetSeen)`=거짓) | `RelayA`=참, `OfferA`=150, `LampA`=Charging, `PrioA`=참, `RelayB`=거짓, `OfferB`=0, `LampB`=Waiting, `PrioB`=거짓 | 승인 · 담당자 · 2026-12-26 |
| CHG-S585 | 두 케이블 모두 32A. 집의 여유 8A, A에 우선이 걸려 있음 → A 8A로 충전, B는 쉼(기다리는 중) (`CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=320, `MeasA`=0, `SchedOnA`=거짓, `LeakA`=거짓, `TempA`=250, `SolarOnA`=거짓, `PrioBtnA`=거짓, `pre(RelayA)`=참, `pre(OfferA)`=80, `pre(BaseA)`=80, `pre(HeatCapA)`=320, `pre(HotA)`=거짓, `pre(PrioA)`=참, `pre(PrioSeenA)`=거짓, `pre(RequestA)`=참, `pre(RestingA)`=거짓, `pre(UserA)`=1, `pre(FaultA)`=NoFault, `pre(LockA)`=참, `pre(JoinLeftA)`=0, `pre(RefillLeftA)`=0, `pre(NeedTapA)`=거짓, `pre(ArmedA)`=참, `pre(ServedA)`=참, `pre(CardMinA)`=0, `pre(CardDayA)`=527, `pre(NeedResetA)`=거짓, `pre(FaultCountA)`=0, `pre(FaultLeftA)`=0, `pre(WasFullA)`=거짓, `pre(ChargedA)`=거짓, `pre(AwaitingA)`=거짓, `pre(WindowA)`=거짓, `pre(SkipA)`=거짓, `pre(CardAgeA)`=527, `pre(LongRestA)`=거짓, `pre(BeganA)`=참, `pre(ObeyedA)`=80, `pre(BridgeA)`=0, `pre(FinishedA)`=거짓, `pre(StartSeenA)`=거짓, `CarB`=Wants, `StartBtnB`=거짓, `StopBtnB`=거짓, `CableB`=320, `MeasB`=0, `SchedOnB`=거짓, `LeakB`=거짓, `TempB`=250, `SolarOnB`=거짓, `PrioBtnB`=거짓, `pre(RelayB)`=거짓, `pre(OfferB)`=0, `pre(BaseB)`=0, `pre(HeatCapB)`=320, `pre(HotB)`=거짓, `pre(PrioB)`=거짓, `pre(PrioSeenB)`=거짓, `pre(RequestB)`=참, `pre(RestingB)`=참, `pre(UserB)`=2, `pre(FaultB)`=NoFault, `pre(LockB)`=참, `pre(JoinLeftB)`=0, `pre(RefillLeftB)`=0, `pre(NeedTapB)`=거짓, `pre(ArmedB)`=참, `pre(ServedB)`=참, `pre(CardMinB)`=0, `pre(CardDayB)`=524, `pre(NeedResetB)`=거짓, `pre(FaultCountB)`=0, `pre(FaultLeftB)`=0, `pre(WasFullB)`=거짓, `pre(ChargedB)`=거짓, `pre(AwaitingB)`=거짓, `pre(WindowB)`=거짓, `pre(SkipB)`=거짓, `pre(CardAgeB)`=524, `pre(LongRestB)`=거짓, `pre(BeganB)`=참, `pre(ObeyedB)`=0, `pre(BridgeB)`=0, `pre(FinishedB)`=거짓, `pre(StartSeenB)`=거짓, `HomeLimit`=200, `HomeLoad`=120, `CardId`=0, `ResetBtn`=거짓, `pre(RoomCount)`=100, `pre(CardSeen)`=0, `pre(SunCount)`=0, `pre(SpareCount)`=0, `pre(ResetSeen)`=거짓) | `RelayA`=참, `OfferA`=80, `LampA`=Charging, `PrioA`=참, `RelayB`=거짓, `OfferB`=0, `LampB`=Waiting, `PrioB`=거짓 | 승인 · 담당자 · 2026-12-26 |
| CHG-S586 | 집의 다른 전류 0A, 한도 40A, A의 케이블 10A, B의 케이블 32A. A에 우선이 걸려 있음 → A는 10A, B는 남은 30A를 받음 (`CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=100, `MeasA`=0, `SchedOnA`=거짓, `LeakA`=거짓, `TempA`=250, `SolarOnA`=거짓, `PrioBtnA`=거짓, `pre(RelayA)`=참, `pre(OfferA)`=100, `pre(BaseA)`=100, `pre(HeatCapA)`=320, `pre(HotA)`=거짓, `pre(PrioA)`=참, `pre(PrioSeenA)`=거짓, `pre(RequestA)`=참, `pre(RestingA)`=거짓, `pre(UserA)`=1, `pre(FaultA)`=NoFault, `pre(LockA)`=참, `pre(JoinLeftA)`=0, `pre(RefillLeftA)`=0, `pre(NeedTapA)`=거짓, `pre(AwaitingA)`=거짓, `pre(WindowA)`=거짓, `pre(SkipA)`=거짓, `pre(CardAgeA)`=727, `pre(LongRestA)`=거짓, `pre(BeganA)`=참, `pre(ObeyedA)`=100, `pre(BridgeA)`=0, `pre(FinishedA)`=거짓, `pre(StartSeenA)`=거짓, `CarB`=Wants, `StartBtnB`=거짓, `StopBtnB`=거짓, `CableB`=320, `MeasB`=0, `SchedOnB`=거짓, `LeakB`=거짓, `TempB`=250, `SolarOnB`=거짓, `PrioBtnB`=거짓, `pre(RelayB)`=참, `pre(OfferB)`=300, `pre(BaseB)`=300, `pre(HeatCapB)`=320, `pre(HotB)`=거짓, `pre(PrioB)`=거짓, `pre(PrioSeenB)`=거짓, `pre(RequestB)`=참, `pre(RestingB)`=거짓, `pre(UserB)`=2, `pre(FaultB)`=NoFault, `pre(LockB)`=참, `pre(JoinLeftB)`=0, `pre(RefillLeftB)`=0, `pre(NeedTapB)`=거짓, `pre(AwaitingB)`=거짓, `pre(WindowB)`=거짓, `pre(SkipB)`=거짓, `pre(CardAgeB)`=724, `pre(LongRestB)`=거짓, `pre(BeganB)`=참, `pre(ObeyedB)`=300, `pre(BridgeB)`=0, `pre(FinishedB)`=거짓, `pre(StartSeenB)`=거짓, `HomeLimit`=400, `HomeLoad`=0, `CardId`=0, `ResetBtn`=거짓, `pre(RoomCount)`=100, `pre(CardSeen)`=0, `pre(SunCount)`=0) | `RelayA`=참, `OfferA`=100, `PrioA`=참, `RelayB`=참, `OfferB`=300, `PrioB`=거짓 | 승인 · 담당자 · 2026-12-26 |
| CHG-S587 | 집의 다른 전류는 0A, 두 케이블 모두 32A. 두 대가 함께 충전 중. 한도 30A, A에 우선이 걸려 A 20A, B 10A를 받던 중 A가 80.1도가 됨 → A는 바로 10A로 낮아지고, B는 10.1A부터 천천히 올라 20A까지 받음 (`CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=320, `MeasA`=0, `SchedOnA`=거짓, `LeakA`=거짓, `TempA`=801, `SolarOnA`=거짓, `PrioBtnA`=거짓, `pre(RelayA)`=참, `pre(OfferA)`=200, `pre(BaseA)`=200, `pre(HeatCapA)`=320, `pre(HotA)`=거짓, `pre(PrioA)`=참, `pre(PrioSeenA)`=거짓, `pre(RequestA)`=참, `pre(RestingA)`=거짓, `pre(UserA)`=1, `pre(FaultA)`=NoFault, `pre(LockA)`=참, `pre(JoinLeftA)`=0, `pre(RefillLeftA)`=0, `pre(NeedTapA)`=거짓, `pre(AwaitingA)`=거짓, `pre(WindowA)`=거짓, `pre(SkipA)`=거짓, `pre(CardAgeA)`=527, `pre(LongRestA)`=거짓, `pre(BeganA)`=참, `pre(ObeyedA)`=200, `pre(BridgeA)`=0, `pre(FinishedA)`=거짓, `pre(StartSeenA)`=거짓, `CarB`=Wants, `StartBtnB`=거짓, `StopBtnB`=거짓, `CableB`=320, `MeasB`=0, `SchedOnB`=거짓, `LeakB`=거짓, `TempB`=250, `SolarOnB`=거짓, `PrioBtnB`=거짓, `pre(RelayB)`=참, `pre(OfferB)`=100, `pre(BaseB)`=100, `pre(HeatCapB)`=320, `pre(HotB)`=거짓, `pre(PrioB)`=거짓, `pre(PrioSeenB)`=거짓, `pre(RequestB)`=참, `pre(RestingB)`=거짓, `pre(UserB)`=2, `pre(FaultB)`=NoFault, `pre(LockB)`=참, `pre(JoinLeftB)`=0, `pre(RefillLeftB)`=0, `pre(NeedTapB)`=거짓, `pre(AwaitingB)`=거짓, `pre(WindowB)`=거짓, `pre(SkipB)`=거짓, `pre(CardAgeB)`=524, `pre(LongRestB)`=거짓, `pre(BeganB)`=참, `pre(ObeyedB)`=100, `pre(BridgeB)`=0, `pre(FinishedB)`=거짓, `pre(StartSeenB)`=거짓, `HomeLimit`=300, `HomeLoad`=0, `CardId`=0, `ResetBtn`=거짓, `pre(RoomCount)`=100, `pre(CardSeen)`=0, `pre(SunCount)`=0) | `RelayA`=참, `OfferA`=100, `PrioA`=참, `RelayB`=참, `OfferB`=101, `PrioB`=거짓 | 승인 · 담당자 · 2026-12-26 |
| CHG-S588 | 집의 여유 30A, 케이블 16A, 옆 커넥터는 비어 있음. 예약 23:00~07:00. 낮 12시에 예약을 기다리던 차의 우선 버튼을 누름 → 바로 16A로 충전 (`CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=160, `MeasA`=0, `SchedOnA`=참, `LeakA`=거짓, `TempA`=250, `SolarOnA`=거짓, `PrioBtnA`=참, `SchedStartA`=1380, `pre(SchedStartA)`=1380, `SchedEndA`=420, `pre(SchedEndA)`=420, `pre(RelayA)`=거짓, `pre(OfferA)`=0, `pre(BaseA)`=0, `pre(HeatCapA)`=320, `pre(HotA)`=거짓, `pre(PrioA)`=거짓, `pre(PrioSeenA)`=거짓, `pre(RequestA)`=거짓, `pre(RestingA)`=거짓, `pre(UserA)`=1, `pre(FaultA)`=NoFault, `pre(LockA)`=거짓, `pre(JoinLeftA)`=0, `pre(RefillLeftA)`=0, `pre(NeedTapA)`=거짓, `pre(AwaitingA)`=참, `pre(WindowA)`=거짓, `pre(SkipA)`=거짓, `pre(CardAgeA)`=102, `pre(LongRestA)`=거짓, `pre(BeganA)`=거짓, `pre(ObeyedA)`=0, `pre(BridgeA)`=0, `pre(FinishedA)`=거짓, `pre(StartSeenA)`=거짓, `CarB`=NoCar, `pre(UserB)`=0, `PrioBtnB`=거짓, `pre(PrioB)`=거짓, `LeakB`=거짓, `TempB`=250, `HomeLimit`=300, `HomeLoad`=0, `CardId`=0, `ResetBtn`=거짓, `Clock`=720, `pre(RoomCount)`=100, `pre(CardSeen)`=0, `pre(SunCount)`=0) | `RelayA`=참, `OfferA`=160, `LampA`=Charging, `PrioA`=참 | 승인 · 담당자 · 2026-12-26 |
| CHG-S589 | 집의 여유 30A, 케이블 16A, 옆 커넥터는 비어 있음. 예약 23:00~07:00. 낮 12시에 우선으로 충전 중 누군가 우선 버튼을 다시 누름 → 우선이 풀리지 않고 16A로 계속 충전 (`CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=160, `MeasA`=0, `SchedOnA`=참, `LeakA`=거짓, `TempA`=250, `SolarOnA`=거짓, `PrioBtnA`=참, `SchedStartA`=1380, `pre(SchedStartA)`=1380, `SchedEndA`=420, `pre(SchedEndA)`=420, `pre(RelayA)`=참, `pre(OfferA)`=160, `pre(BaseA)`=160, `pre(HeatCapA)`=320, `pre(HotA)`=거짓, `pre(PrioA)`=참, `pre(PrioSeenA)`=거짓, `pre(RequestA)`=참, `pre(RestingA)`=거짓, `pre(UserA)`=1, `pre(FaultA)`=NoFault, `pre(LockA)`=참, `pre(JoinLeftA)`=0, `pre(RefillLeftA)`=0, `pre(NeedTapA)`=거짓, `pre(AwaitingA)`=거짓, `pre(WindowA)`=거짓, `pre(SkipA)`=거짓, `pre(CardAgeA)`=108, `pre(LongRestA)`=거짓, `pre(BeganA)`=참, `pre(ObeyedA)`=160, `pre(BridgeA)`=0, `pre(FinishedA)`=거짓, `pre(StartSeenA)`=거짓, `CarB`=NoCar, `pre(UserB)`=0, `PrioBtnB`=거짓, `pre(PrioB)`=거짓, `LeakB`=거짓, `TempB`=250, `HomeLimit`=300, `HomeLoad`=0, `CardId`=0, `ResetBtn`=거짓, `Clock`=720, `pre(RoomCount)`=100, `pre(CardSeen)`=0, `pre(SunCount)`=0) | `RelayA`=참, `OfferA`=160, `LampA`=Charging, `PrioA`=참 | 승인 · 담당자 · 2026-12-26 |
| CHG-S590 | 집의 여유 30A, 케이블 16A, 옆 커넥터는 비어 있음. 예약 23:00~07:00. 밤에 우선을 걸고 충전하던 중 07:00이 됨 → 멈추지 않고 16A로 계속 충전 (`CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=160, `MeasA`=0, `SchedOnA`=참, `LeakA`=거짓, `TempA`=250, `SolarOnA`=거짓, `PrioBtnA`=거짓, `SchedStartA`=1380, `pre(SchedStartA)`=1380, `SchedEndA`=420, `pre(SchedEndA)`=420, `pre(RelayA)`=참, `pre(OfferA)`=160, `pre(BaseA)`=160, `pre(HeatCapA)`=320, `pre(HotA)`=거짓, `pre(PrioA)`=참, `pre(PrioSeenA)`=거짓, `pre(RequestA)`=참, `pre(RestingA)`=거짓, `pre(UserA)`=1, `pre(FaultA)`=NoFault, `pre(LockA)`=참, `pre(JoinLeftA)`=0, `pre(RefillLeftA)`=0, `pre(NeedTapA)`=거짓, `pre(AwaitingA)`=거짓, `pre(WindowA)`=참, `pre(SkipA)`=거짓, `pre(CardAgeA)`=108, `pre(LongRestA)`=거짓, `pre(BeganA)`=참, `pre(ObeyedA)`=160, `pre(BridgeA)`=0, `pre(FinishedA)`=거짓, `pre(StartSeenA)`=거짓, `CarB`=NoCar, `pre(UserB)`=0, `PrioBtnB`=거짓, `pre(PrioB)`=거짓, `LeakB`=거짓, `TempB`=250, `HomeLimit`=300, `HomeLoad`=0, `CardId`=0, `ResetBtn`=거짓, `Clock`=420, `pre(RoomCount)`=100, `pre(CardSeen)`=0, `pre(SunCount)`=0) | `RelayA`=참, `OfferA`=160, `LampA`=Charging, `PrioA`=참 | 승인 · 담당자 · 2026-12-26 |
| CHG-S591 | 집의 여유 30A, 케이블 16A, 옆 커넥터는 비어 있음. 태양광 모드이고 남는 태양광이 0A라 기다리던 차의 우선 버튼을 누름 → 바로 16A로 충전 (`CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=160, `MeasA`=0, `SchedOnA`=거짓, `LeakA`=거짓, `TempA`=250, `SolarOnA`=참, `PrioBtnA`=참, `pre(RelayA)`=거짓, `pre(OfferA)`=0, `pre(BaseA)`=0, `pre(HeatCapA)`=320, `pre(HotA)`=거짓, `pre(PrioA)`=거짓, `pre(PrioSeenA)`=거짓, `pre(RequestA)`=참, `pre(RestingA)`=참, `pre(UserA)`=1, `pre(FaultA)`=NoFault, `pre(LockA)`=거짓, `pre(JoinLeftA)`=0, `pre(RefillLeftA)`=0, `pre(NeedTapA)`=거짓, `pre(AwaitingA)`=거짓, `pre(WindowA)`=거짓, `pre(SkipA)`=거짓, `pre(CardAgeA)`=102, `pre(LongRestA)`=거짓, `pre(BeganA)`=거짓, `pre(ObeyedA)`=0, `pre(BridgeA)`=0, `pre(FinishedA)`=거짓, `pre(StartSeenA)`=거짓, `CarB`=NoCar, `pre(UserB)`=0, `PrioBtnB`=거짓, `pre(PrioB)`=거짓, `LeakB`=거짓, `TempB`=250, `HomeLimit`=300, `HomeLoad`=0, `CardId`=0, `ResetBtn`=거짓, `SolarSpare`=0, `Clock`=720, `pre(RoomCount)`=100, `pre(CardSeen)`=0, `pre(SunCount)`=0) | `RelayA`=참, `OfferA`=160, `LampA`=Charging, `PrioA`=참 | 승인 · 담당자 · 2026-12-26 |
| CHG-S701 | A의 케이블 8A, B의 케이블 32A, 집의 여유 15A. A에 우선이 걸려 있음 → A 8A, 남는 7A는 B가 받음 (`CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=80, `MeasA`=0, `SchedOnA`=거짓, `LeakA`=거짓, `TempA`=250, `SolarOnA`=거짓, `PrioBtnA`=거짓, `pre(RelayA)`=참, `pre(OfferA)`=80, `pre(BaseA)`=80, `pre(HeatCapA)`=320, `pre(HotA)`=거짓, `pre(PrioA)`=참, `pre(PrioSeenA)`=거짓, `pre(RequestA)`=참, `pre(RestingA)`=거짓, `pre(UserA)`=1, `pre(FaultA)`=NoFault, `pre(LockA)`=참, `pre(JoinLeftA)`=0, `pre(RefillLeftA)`=0, `pre(NeedTapA)`=거짓, `pre(ArmedA)`=참, `pre(ServedA)`=참, `pre(CardMinA)`=0, `pre(CardDayA)`=527, `pre(NeedResetA)`=거짓, `pre(FaultCountA)`=0, `pre(FaultLeftA)`=0, `pre(WasFullA)`=거짓, `pre(ChargedA)`=거짓, `pre(AwaitingA)`=거짓, `pre(WindowA)`=거짓, `pre(SkipA)`=거짓, `pre(CardAgeA)`=527, `pre(LongRestA)`=거짓, `pre(BeganA)`=참, `pre(ObeyedA)`=80, `pre(BridgeA)`=0, `pre(FinishedA)`=거짓, `pre(StartSeenA)`=거짓, `CarB`=Wants, `StartBtnB`=거짓, `StopBtnB`=거짓, `CableB`=320, `MeasB`=0, `SchedOnB`=거짓, `LeakB`=거짓, `TempB`=250, `SolarOnB`=거짓, `PrioBtnB`=거짓, `pre(RelayB)`=참, `pre(OfferB)`=70, `pre(BaseB)`=70, `pre(HeatCapB)`=320, `pre(HotB)`=거짓, `pre(PrioB)`=거짓, `pre(PrioSeenB)`=거짓, `pre(RequestB)`=참, `pre(RestingB)`=거짓, `pre(UserB)`=2, `pre(FaultB)`=NoFault, `pre(LockB)`=참, `pre(JoinLeftB)`=0, `pre(RefillLeftB)`=0, `pre(NeedTapB)`=거짓, `pre(ArmedB)`=참, `pre(ServedB)`=참, `pre(CardMinB)`=0, `pre(CardDayB)`=524, `pre(NeedResetB)`=거짓, `pre(FaultCountB)`=0, `pre(FaultLeftB)`=0, `pre(WasFullB)`=거짓, `pre(ChargedB)`=거짓, `pre(AwaitingB)`=거짓, `pre(WindowB)`=거짓, `pre(SkipB)`=거짓, `pre(CardAgeB)`=524, `pre(LongRestB)`=거짓, `pre(BeganB)`=참, `pre(ObeyedB)`=70, `pre(BridgeB)`=0, `pre(FinishedB)`=거짓, `pre(StartSeenB)`=거짓, `HomeLimit`=150, `HomeLoad`=0, `CardId`=0, `ResetBtn`=거짓, `pre(RoomCount)`=100, `pre(CardSeen)`=0, `pre(SunCount)`=0, `pre(SpareCount)`=100, `pre(ResetSeen)`=거짓) | `RelayA`=참, `OfferA`=80, `LampA`=Charging, `PrioA`=참, `RelayB`=참, `OfferB`=70, `LampB`=Charging, `PrioB`=거짓 | 승인 · 담당자 · 2026-12-26 |
| CHG-S702 | A의 케이블 8A, B의 케이블 32A, 집의 여유 13A. A에 우선이 걸려 있음 → A 8A, 남는 5A는 쓰지 않고 B는 쉼 (`CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=80, `MeasA`=0, `SchedOnA`=거짓, `LeakA`=거짓, `TempA`=250, `SolarOnA`=거짓, `PrioBtnA`=거짓, `pre(RelayA)`=참, `pre(OfferA)`=80, `pre(BaseA)`=80, `pre(HeatCapA)`=320, `pre(HotA)`=거짓, `pre(PrioA)`=참, `pre(PrioSeenA)`=거짓, `pre(RequestA)`=참, `pre(RestingA)`=거짓, `pre(UserA)`=1, `pre(FaultA)`=NoFault, `pre(LockA)`=참, `pre(JoinLeftA)`=0, `pre(RefillLeftA)`=0, `pre(NeedTapA)`=거짓, `pre(ArmedA)`=참, `pre(ServedA)`=참, `pre(CardMinA)`=0, `pre(CardDayA)`=527, `pre(NeedResetA)`=거짓, `pre(FaultCountA)`=0, `pre(FaultLeftA)`=0, `pre(WasFullA)`=거짓, `pre(ChargedA)`=거짓, `pre(AwaitingA)`=거짓, `pre(WindowA)`=거짓, `pre(SkipA)`=거짓, `pre(CardAgeA)`=527, `pre(LongRestA)`=거짓, `pre(BeganA)`=참, `pre(ObeyedA)`=80, `pre(BridgeA)`=0, `pre(FinishedA)`=거짓, `pre(StartSeenA)`=거짓, `CarB`=Wants, `StartBtnB`=거짓, `StopBtnB`=거짓, `CableB`=320, `MeasB`=0, `SchedOnB`=거짓, `LeakB`=거짓, `TempB`=250, `SolarOnB`=거짓, `PrioBtnB`=거짓, `pre(RelayB)`=거짓, `pre(OfferB)`=0, `pre(BaseB)`=0, `pre(HeatCapB)`=320, `pre(HotB)`=거짓, `pre(PrioB)`=거짓, `pre(PrioSeenB)`=거짓, `pre(RequestB)`=참, `pre(RestingB)`=참, `pre(UserB)`=2, `pre(FaultB)`=NoFault, `pre(LockB)`=참, `pre(JoinLeftB)`=0, `pre(RefillLeftB)`=0, `pre(NeedTapB)`=거짓, `pre(ArmedB)`=참, `pre(ServedB)`=참, `pre(CardMinB)`=0, `pre(CardDayB)`=524, `pre(NeedResetB)`=거짓, `pre(FaultCountB)`=0, `pre(FaultLeftB)`=0, `pre(WasFullB)`=거짓, `pre(ChargedB)`=거짓, `pre(AwaitingB)`=거짓, `pre(WindowB)`=거짓, `pre(SkipB)`=거짓, `pre(CardAgeB)`=524, `pre(LongRestB)`=거짓, `pre(BeganB)`=참, `pre(ObeyedB)`=0, `pre(BridgeB)`=0, `pre(FinishedB)`=거짓, `pre(StartSeenB)`=거짓, `HomeLimit`=130, `HomeLoad`=0, `CardId`=0, `ResetBtn`=거짓, `pre(RoomCount)`=100, `pre(CardSeen)`=0, `pre(SunCount)`=0, `pre(SpareCount)`=0, `pre(ResetSeen)`=거짓) | `RelayA`=참, `OfferA`=80, `LampA`=Charging, `PrioA`=참, `RelayB`=거짓, `OfferB`=0, `LampB`=Waiting, `PrioB`=거짓 | 승인 · 담당자 · 2026-12-26 |
| CHG-S703 | 두 케이블 모두 32A. 집의 여유 20A에서 A가 우선으로 13.4A, B가 6.6A를 받던 중 여유가 17A로 줄어듦 → B는 바로 끊겨 쉬고, A는 13.5A부터 올라 17A까지 받음 (`CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=320, `MeasA`=0, `SchedOnA`=거짓, `LeakA`=거짓, `TempA`=250, `SolarOnA`=거짓, `PrioBtnA`=거짓, `pre(RelayA)`=참, `pre(OfferA)`=134, `pre(BaseA)`=134, `pre(HeatCapA)`=320, `pre(HotA)`=거짓, `pre(PrioA)`=참, `pre(PrioSeenA)`=거짓, `pre(RequestA)`=참, `pre(RestingA)`=거짓, `pre(UserA)`=1, `pre(FaultA)`=NoFault, `pre(LockA)`=참, `pre(JoinLeftA)`=0, `pre(RefillLeftA)`=0, `pre(NeedTapA)`=거짓, `pre(ArmedA)`=참, `pre(ServedA)`=참, `pre(CardMinA)`=0, `pre(CardDayA)`=527, `pre(NeedResetA)`=거짓, `pre(FaultCountA)`=0, `pre(FaultLeftA)`=0, `pre(WasFullA)`=거짓, `pre(ChargedA)`=거짓, `pre(AwaitingA)`=거짓, `pre(WindowA)`=거짓, `pre(SkipA)`=거짓, `pre(CardAgeA)`=527, `pre(LongRestA)`=거짓, `pre(BeganA)`=참, `pre(ObeyedA)`=134, `pre(BridgeA)`=0, `pre(FinishedA)`=거짓, `pre(StartSeenA)`=거짓, `CarB`=Wants, `StartBtnB`=거짓, `StopBtnB`=거짓, `CableB`=320, `MeasB`=0, `SchedOnB`=거짓, `LeakB`=거짓, `TempB`=250, `SolarOnB`=거짓, `PrioBtnB`=거짓, `pre(RelayB)`=참, `pre(OfferB)`=66, `pre(BaseB)`=66, `pre(HeatCapB)`=320, `pre(HotB)`=거짓, `pre(PrioB)`=거짓, `pre(PrioSeenB)`=거짓, `pre(RequestB)`=참, `pre(RestingB)`=거짓, `pre(UserB)`=2, `pre(FaultB)`=NoFault, `pre(LockB)`=참, `pre(JoinLeftB)`=0, `pre(RefillLeftB)`=0, `pre(NeedTapB)`=거짓, `pre(ArmedB)`=참, `pre(ServedB)`=참, `pre(CardMinB)`=0, `pre(CardDayB)`=524, `pre(NeedResetB)`=거짓, `pre(FaultCountB)`=0, `pre(FaultLeftB)`=0, `pre(WasFullB)`=거짓, `pre(ChargedB)`=거짓, `pre(AwaitingB)`=거짓, `pre(WindowB)`=거짓, `pre(SkipB)`=거짓, `pre(CardAgeB)`=524, `pre(LongRestB)`=거짓, `pre(BeganB)`=참, `pre(ObeyedB)`=66, `pre(BridgeB)`=0, `pre(FinishedB)`=거짓, `pre(StartSeenB)`=거짓, `HomeLimit`=170, `HomeLoad`=0, `CardId`=0, `ResetBtn`=거짓, `pre(RoomCount)`=100, `pre(CardSeen)`=0, `pre(SunCount)`=0, `pre(SpareCount)`=100, `pre(ResetSeen)`=거짓) | `RelayA`=참, `OfferA`=135, `LampA`=Charging, `PrioA`=참, `RelayB`=거짓, `OfferB`=0, `LampB`=Waiting, `PrioB`=거짓 | 승인 · 담당자 · 2026-12-26 |
| CHG-S704 | 두 케이블 모두 32A. 집의 여유 15A에서 A가 우선으로 15A를 받고 B는 쉬던 중 A가 다 참 → A의 우선이 풀리고 B가 바로 15A로 충전 (`CarA`=Full, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=320, `MeasA`=0, `SchedOnA`=거짓, `LeakA`=거짓, `TempA`=250, `SolarOnA`=거짓, `PrioBtnA`=거짓, `pre(RelayA)`=참, `pre(OfferA)`=150, `pre(BaseA)`=150, `pre(HeatCapA)`=320, `pre(HotA)`=거짓, `pre(PrioA)`=참, `pre(PrioSeenA)`=거짓, `pre(RequestA)`=참, `pre(RestingA)`=거짓, `pre(UserA)`=1, `pre(FaultA)`=NoFault, `pre(LockA)`=참, `pre(JoinLeftA)`=0, `pre(RefillLeftA)`=0, `pre(NeedTapA)`=거짓, `pre(ArmedA)`=참, `pre(ServedA)`=참, `pre(CardMinA)`=0, `pre(CardDayA)`=527, `pre(NeedResetA)`=거짓, `pre(FaultCountA)`=0, `pre(FaultLeftA)`=0, `pre(WasFullA)`=거짓, `pre(ChargedA)`=거짓, `pre(AwaitingA)`=거짓, `pre(WindowA)`=거짓, `pre(SkipA)`=거짓, `pre(CardAgeA)`=527, `pre(LongRestA)`=거짓, `pre(BeganA)`=참, `pre(ObeyedA)`=150, `pre(BridgeA)`=0, `pre(FinishedA)`=거짓, `pre(StartSeenA)`=거짓, `CarB`=Wants, `StartBtnB`=거짓, `StopBtnB`=거짓, `CableB`=320, `MeasB`=0, `SchedOnB`=거짓, `LeakB`=거짓, `TempB`=250, `SolarOnB`=거짓, `PrioBtnB`=거짓, `pre(RelayB)`=거짓, `pre(OfferB)`=0, `pre(BaseB)`=0, `pre(HeatCapB)`=320, `pre(HotB)`=거짓, `pre(PrioB)`=거짓, `pre(PrioSeenB)`=거짓, `pre(RequestB)`=참, `pre(RestingB)`=참, `pre(UserB)`=2, `pre(FaultB)`=NoFault, `pre(LockB)`=참, `pre(JoinLeftB)`=0, `pre(RefillLeftB)`=0, `pre(NeedTapB)`=거짓, `pre(ArmedB)`=참, `pre(ServedB)`=참, `pre(CardMinB)`=0, `pre(CardDayB)`=524, `pre(NeedResetB)`=거짓, `pre(FaultCountB)`=0, `pre(FaultLeftB)`=0, `pre(WasFullB)`=거짓, `pre(ChargedB)`=거짓, `pre(AwaitingB)`=거짓, `pre(WindowB)`=거짓, `pre(SkipB)`=거짓, `pre(CardAgeB)`=524, `pre(LongRestB)`=거짓, `pre(BeganB)`=참, `pre(ObeyedB)`=0, `pre(BridgeB)`=0, `pre(FinishedB)`=거짓, `pre(StartSeenB)`=거짓, `HomeLimit`=150, `HomeLoad`=0, `CardId`=0, `ResetBtn`=거짓, `pre(RoomCount)`=100, `pre(CardSeen)`=0, `pre(SunCount)`=0, `pre(SpareCount)`=0, `pre(ResetSeen)`=거짓) | `RelayA`=거짓, `OfferA`=0, `LampA`=Done, `PrioA`=거짓, `RelayB`=참, `OfferB`=150, `LampB`=Charging, `PrioB`=거짓 | 승인 · 담당자 · 2026-12-26 |
| CHG-S705 | 집의 여유 30A. 낮 12시에 예약(23:00~07:00)해 둔 A가 우선으로 충전 중인데 옆의 B가 우선 버튼을 누름 → 우선이 B로 옮겨 가고, A는 바로 끊겨 밤 예약을 기다림 (`CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=160, `MeasA`=0, `SchedOnA`=참, `LeakA`=거짓, `TempA`=250, `SolarOnA`=거짓, `PrioBtnA`=거짓, `SchedStartA`=1380, `pre(SchedStartA)`=1380, `SchedEndA`=420, `pre(SchedEndA)`=420, `pre(RelayA)`=참, `pre(OfferA)`=160, `pre(BaseA)`=160, `pre(HeatCapA)`=320, `pre(HotA)`=거짓, `pre(PrioA)`=참, `pre(PrioSeenA)`=거짓, `pre(RequestA)`=참, `pre(RestingA)`=거짓, `pre(UserA)`=1, `pre(FaultA)`=NoFault, `pre(LockA)`=참, `pre(JoinLeftA)`=0, `pre(RefillLeftA)`=0, `pre(NeedTapA)`=거짓, `pre(ArmedA)`=참, `pre(ServedA)`=참, `pre(CardMinA)`=0, `pre(CardDayA)`=212, `pre(NeedResetA)`=거짓, `pre(FaultCountA)`=0, `pre(FaultLeftA)`=0, `pre(WasFullA)`=거짓, `pre(ChargedA)`=거짓, `pre(AwaitingA)`=거짓, `pre(WindowA)`=거짓, `pre(SkipA)`=거짓, `pre(CardAgeA)`=212, `pre(LongRestA)`=거짓, `pre(BeganA)`=참, `pre(ObeyedA)`=160, `pre(BridgeA)`=0, `pre(FinishedA)`=거짓, `pre(StartSeenA)`=거짓, `CarB`=Wants, `StartBtnB`=거짓, `StopBtnB`=거짓, `CableB`=320, `MeasB`=0, `SchedOnB`=거짓, `LeakB`=거짓, `TempB`=250, `SolarOnB`=거짓, `PrioBtnB`=참, `pre(RelayB)`=참, `pre(OfferB)`=140, `pre(BaseB)`=140, `pre(HeatCapB)`=320, `pre(HotB)`=거짓, `pre(PrioB)`=거짓, `pre(PrioSeenB)`=거짓, `pre(RequestB)`=참, `pre(RestingB)`=거짓, `pre(UserB)`=2, `pre(FaultB)`=NoFault, `pre(LockB)`=참, `pre(JoinLeftB)`=0, `pre(RefillLeftB)`=0, `pre(NeedTapB)`=거짓, `pre(ArmedB)`=참, `pre(ServedB)`=참, `pre(CardMinB)`=0, `pre(CardDayB)`=209, `pre(NeedResetB)`=거짓, `pre(FaultCountB)`=0, `pre(FaultLeftB)`=0, `pre(WasFullB)`=거짓, `pre(ChargedB)`=거짓, `pre(AwaitingB)`=거짓, `pre(WindowB)`=거짓, `pre(SkipB)`=거짓, `pre(CardAgeB)`=209, `pre(LongRestB)`=거짓, `pre(BeganB)`=참, `pre(ObeyedB)`=140, `pre(BridgeB)`=0, `pre(FinishedB)`=거짓, `pre(StartSeenB)`=거짓, `HomeLimit`=300, `HomeLoad`=0, `CardId`=0, `ResetBtn`=거짓, `Clock`=720, `pre(RoomCount)`=100, `pre(CardSeen)`=0, `pre(SunCount)`=0, `pre(SpareCount)`=100, `pre(ResetSeen)`=거짓) | `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting, `PrioA`=거짓, `RelayB`=참, `OfferB`=141, `LampB`=Charging, `PrioB`=참 | 승인 · 담당자 · 2026-12-26 |
| CHG-S706 | 집의 여유 30A, 케이블 16A, 옆 커넥터는 비어 있음. 낮 12시에 예약(23:00~07:00)해 둔 차가 우선으로 충전하다 세 번째 고장이 남 → 끊기고 우선이 바로 풀리며 리셋을 기다림 (`CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=160, `MeasA`=0, `SchedOnA`=참, `LeakA`=참, `TempA`=250, `SolarOnA`=거짓, `PrioBtnA`=거짓, `SchedStartA`=1380, `pre(SchedStartA)`=1380, `SchedEndA`=420, `pre(SchedEndA)`=420, `pre(RelayA)`=참, `pre(OfferA)`=160, `pre(BaseA)`=160, `pre(HeatCapA)`=320, `pre(HotA)`=거짓, `pre(PrioA)`=참, `pre(PrioSeenA)`=거짓, `pre(RequestA)`=참, `pre(RestingA)`=거짓, `pre(UserA)`=1, `pre(FaultA)`=NoFault, `pre(LockA)`=참, `pre(JoinLeftA)`=0, `pre(RefillLeftA)`=0, `pre(NeedTapA)`=거짓, `pre(ArmedA)`=참, `pre(ServedA)`=참, `pre(CardMinA)`=0, `pre(CardDayA)`=1512, `pre(NeedResetA)`=거짓, `pre(FaultCountA)`=2, `pre(FaultLeftA)`=0, `pre(WasFullA)`=거짓, `pre(ChargedA)`=거짓, `pre(AwaitingA)`=거짓, `pre(WindowA)`=거짓, `pre(SkipA)`=거짓, `pre(CardAgeA)`=1512, `pre(LongRestA)`=거짓, `pre(BeganA)`=참, `pre(ObeyedA)`=160, `pre(BridgeA)`=0, `pre(FinishedA)`=거짓, `pre(StartSeenA)`=거짓, `CarB`=NoCar, `pre(UserB)`=0, `PrioBtnB`=거짓, `pre(PrioB)`=거짓, `LeakB`=거짓, `TempB`=250, `HomeLimit`=300, `HomeLoad`=0, `CardId`=0, `ResetBtn`=거짓, `Clock`=720, `pre(RoomCount)`=100, `pre(CardSeen)`=0, `pre(SunCount)`=0, `pre(SpareCount)`=100, `pre(ResetSeen)`=거짓) | `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting, `PrioA`=거짓, `NeedResetA`=참 | 승인 · 담당자 · 2026-12-26 |
| CHG-S707 | 집의 여유 30A, 케이블 16A, 옆 커넥터는 비어 있음. 이어서 23:00이 지나고 새벽 1시에 리셋을 누름 → 고장만 풀리고 충전하지 않음(꽂혀 있음) (`CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=160, `MeasA`=0, `SchedOnA`=참, `LeakA`=거짓, `TempA`=250, `SolarOnA`=거짓, `PrioBtnA`=거짓, `SchedStartA`=1380, `pre(SchedStartA)`=1380, `SchedEndA`=420, `pre(SchedEndA)`=420, `pre(RelayA)`=거짓, `pre(OfferA)`=0, `pre(BaseA)`=0, `pre(HeatCapA)`=320, `pre(HotA)`=거짓, `pre(PrioA)`=거짓, `pre(PrioSeenA)`=거짓, `pre(RequestA)`=거짓, `pre(RestingA)`=거짓, `pre(UserA)`=1, `pre(FaultA)`=Leaking, `pre(LockA)`=거짓, `pre(JoinLeftA)`=0, `pre(RefillLeftA)`=0, `pre(NeedTapA)`=거짓, `pre(ArmedA)`=참, `pre(ServedA)`=참, `pre(CardMinA)`=780, `pre(CardDayA)`=1524, `pre(NeedResetA)`=참, `pre(FaultCountA)`=3, `pre(FaultLeftA)`=590, `pre(WasFullA)`=거짓, `pre(ChargedA)`=거짓, `pre(AwaitingA)`=거짓, `pre(WindowA)`=참, `pre(SkipA)`=참, `pre(CardAgeA)`=1524, `pre(LongRestA)`=거짓, `pre(BeganA)`=거짓, `pre(ObeyedA)`=0, `pre(BridgeA)`=0, `pre(FinishedA)`=거짓, `pre(StartSeenA)`=거짓, `CarB`=NoCar, `pre(UserB)`=0, `PrioBtnB`=거짓, `pre(PrioB)`=거짓, `LeakB`=거짓, `TempB`=250, `HomeLimit`=300, `HomeLoad`=0, `CardId`=0, `ResetBtn`=참, `Clock`=60, `pre(RoomCount)`=100, `pre(CardSeen)`=0, `pre(SunCount)`=0, `pre(SpareCount)`=0, `pre(ResetSeen)`=거짓) | `RelayA`=거짓, `OfferA`=0, `LampA`=Plugged, `PrioA`=거짓, `NeedResetA`=거짓 | 승인 · 담당자 · 2026-12-26 |
| CHG-S708 | 집의 여유 30A, 케이블 16A, 옆 커넥터는 비어 있음. 이어서 카드 없이 시작 버튼을 누름 → 바로 16A로 충전하고 07:00에 끝남 (`CarA`=Wants, `StartBtnA`=참, `StopBtnA`=거짓, `CableA`=160, `MeasA`=0, `SchedOnA`=참, `LeakA`=거짓, `TempA`=250, `SolarOnA`=거짓, `PrioBtnA`=거짓, `SchedStartA`=1380, `pre(SchedStartA)`=1380, `SchedEndA`=420, `pre(SchedEndA)`=420, `pre(RelayA)`=거짓, `pre(OfferA)`=0, `pre(BaseA)`=0, `pre(HeatCapA)`=320, `pre(HotA)`=거짓, `pre(PrioA)`=거짓, `pre(PrioSeenA)`=거짓, `pre(RequestA)`=거짓, `pre(RestingA)`=거짓, `pre(UserA)`=1, `pre(FaultA)`=NoFault, `pre(LockA)`=거짓, `pre(JoinLeftA)`=0, `pre(RefillLeftA)`=0, `pre(NeedTapA)`=거짓, `pre(ArmedA)`=참, `pre(ServedA)`=참, `pre(CardMinA)`=780, `pre(CardDayA)`=1530, `pre(NeedResetA)`=거짓, `pre(FaultCountA)`=0, `pre(FaultLeftA)`=0, `pre(WasFullA)`=거짓, `pre(ChargedA)`=거짓, `pre(AwaitingA)`=거짓, `pre(WindowA)`=참, `pre(SkipA)`=참, `pre(CardAgeA)`=1530, `pre(LongRestA)`=거짓, `pre(BeganA)`=거짓, `pre(ObeyedA)`=0, `pre(BridgeA)`=0, `pre(FinishedA)`=거짓, `pre(StartSeenA)`=거짓, `CarB`=NoCar, `pre(UserB)`=0, `PrioBtnB`=거짓, `pre(PrioB)`=거짓, `LeakB`=거짓, `TempB`=250, `HomeLimit`=300, `HomeLoad`=0, `CardId`=0, `ResetBtn`=거짓, `Clock`=60, `pre(RoomCount)`=100, `pre(CardSeen)`=0, `pre(SunCount)`=0, `pre(SpareCount)`=0, `pre(ResetSeen)`=거짓) | `RelayA`=참, `OfferA`=160, `LampA`=Charging, `PrioA`=거짓 | 승인 · 담당자 · 2026-12-26 |
| CHG-S709 | 집의 여유 30A, 케이블 16A, 옆 커넥터는 비어 있음. 예약 없이 우선으로 충전하다 고장 세 번으로 멈춘 차의 리셋을 누름 → 우선은 풀린 채 바로 16A로 충전 (`CarA`=Wants, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=160, `MeasA`=0, `SchedOnA`=거짓, `LeakA`=거짓, `TempA`=250, `SolarOnA`=거짓, `PrioBtnA`=거짓, `pre(RelayA)`=거짓, `pre(OfferA)`=0, `pre(BaseA)`=0, `pre(HeatCapA)`=320, `pre(HotA)`=거짓, `pre(PrioA)`=거짓, `pre(PrioSeenA)`=거짓, `pre(RequestA)`=참, `pre(RestingA)`=참, `pre(UserA)`=1, `pre(FaultA)`=Leaking, `pre(LockA)`=거짓, `pre(JoinLeftA)`=0, `pre(RefillLeftA)`=0, `pre(NeedTapA)`=거짓, `pre(ArmedA)`=참, `pre(ServedA)`=참, `pre(CardMinA)`=0, `pre(CardDayA)`=2214, `pre(NeedResetA)`=참, `pre(FaultCountA)`=3, `pre(FaultLeftA)`=0, `pre(WasFullA)`=거짓, `pre(ChargedA)`=거짓, `pre(AwaitingA)`=거짓, `pre(WindowA)`=거짓, `pre(SkipA)`=거짓, `pre(CardAgeA)`=2214, `pre(LongRestA)`=거짓, `pre(BeganA)`=참, `pre(ObeyedA)`=0, `pre(BridgeA)`=0, `pre(FinishedA)`=거짓, `pre(StartSeenA)`=거짓, `CarB`=NoCar, `pre(UserB)`=0, `PrioBtnB`=거짓, `pre(PrioB)`=거짓, `LeakB`=거짓, `TempB`=250, `HomeLimit`=300, `HomeLoad`=0, `CardId`=0, `ResetBtn`=참, `pre(RoomCount)`=100, `pre(CardSeen)`=0, `pre(SunCount)`=0, `pre(SpareCount)`=0, `pre(ResetSeen)`=거짓) | `RelayA`=참, `OfferA`=160, `LampA`=Charging, `PrioA`=거짓, `NeedResetA`=거짓 | 승인 · 담당자 · 2026-12-26 |

사람이 보지 않고 자동 보관한 상황 711개는 `situations/CHG.yaml`에 있습니다. 결과가 바뀌면 빌드가 알려 줍니다.

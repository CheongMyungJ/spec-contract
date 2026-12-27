<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# CHG-A 커넥터 A 충전 제어

커넥터 하나(A)짜리 충전기의 시작, 완료, 정지, 전류 제한, 표시를 정한다.
한 단계는 `ctrl_step` 한 번(100ms)이다. "직전"은 바로 전 호출이 끝났을 때의 저장값이고, 첫 호출에서는 `ctrl_init`이 정한 초기값이다.
출력은 모두 그 주기의 입력을 반영한 결과여야 하며 다음 주기로 미루지 않는다.
한 주기 안의 계산 순서: `start_press_a` → `over_cnt_a`, `wait_cnt_a` → `session_a` → `relay_a`, `offer_a_da`, `lamp_a` → `start_seen_a` 저장.
controller.h와의 대응: 버튼과 릴레이의 참은 1, 거짓은 0이다. `NoCar`~`Full`은 0~3, `LampOff`~`LampWaiting`은 0~4이다. 출력은 `ctrl_step`이 처음 불릴 때부터 쓴다.
제어기 밖에서 보장한다고 본 것: 입력은 controller.h에 적힌 범위 안에 있다. 100ms보다 짧은 정지 누름은 입력 쪽이 다음 호출까지 붙잡아 준다. `ctrl_step` 호출이 멈추면 감시 장치가 릴레이를 뗀다. 합선처럼 아주 큰 전류는 차단기가 끊는다. 배선은 케이블이 버티는 전류(최대 32A)를 견딘다.
다루지 않는 것: 릴레이를 뗐는데도 전류가 흐르는 고장(접점이 붙음)의 감지.

상태: active · 요구사항 25개 · 계약이 있는 요구사항 24개

## 요구사항

### CHG-001 시작 신호로 충전 시작

**When** `overcut_a`가 아닌 주기에 `car_a`가 `Request`이고 `start_press_a`가 생기면, 충전 제어기는 `session_a`를 `Charging`으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 꽂고 시작 버튼을 누르면 충전한다. 시작을 누른 채 정지를 떼도 그 순간 다시 충전한다.
- **검증:** 시험: car_a=2에서 start_btn_a를 0에서 1로 바꾼 주기에 relay_a=1, lamp_a=2이다. start_btn_a=1, stop_btn_a=1에서 stop_btn_a만 0이 된 주기에도 같다
- **출처:** REQ-2, REQ-2-A6, REQ-4-A1, REQ-5-A5, REQ-2-A5, REQ-4-A4, REQ-5-A1, REQ-4-A5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `start_press_a and car_a == 'Request' and not overcut_a` | `session_a == 'Charging'` | 증명됨 |

### CHG-002 바로 충전할 수 없을 때의 시작 예약

**When** `car_a`가 `NotReady`이거나, `car_a`가 `Request`이고 `overcut_a`인 주기에 `start_press_a`가 생기면, 충전 제어기는 `session_a`를 `Waiting`으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 버튼을 누른 사람이 60초 안에 차가 준비되면 다시 누르지 않아도 되게 한다.
- **검증:** 시험: car_a=1에서 시작을 누르면 relay_a=0, offer_a_da=0, lamp_a=4이다. 과전류 51번째 주기에 시작을 새로 눌러도 그 주기는 relay_a=0, lamp_a=4이다
- **출처:** REQ-2, REQ-2-A3, REQ-2-A6, REQ-2-A7

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `start_press_a and (car_a == 'NotReady' or (car_a == 'Request' and overcut_a))` | `session_a == 'Waiting'` | 증명됨 |

### CHG-003 기다리던 차의 충전 시작

**When** 직전 `session_a`가 `Waiting`이고 `stop_btn_a`가 거짓이고 `wait_over_a`가 아닌 주기에 `car_a`가 `Request`이면, 충전 제어기는 `session_a`를 `Charging`으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 시작을 누른 지 60초 안에 차가 준비되면 충전한다.
- **검증:** 시험: car_a=1에서 시작을 누른 주기로부터 600주기째에 car_a가 2가 되면 relay_a=1이고, 601주기째이면 relay_a=0이다
- **출처:** REQ-2-A3, REQ-2-A6, REQ-2-A8

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(session_a) == 'Waiting' and car_a == 'Request' and not stop_btn_a and not wait_over_a` | `session_a == 'Charging'` | 증명됨 |

### CHG-004 60초 동안 기다림

**While** 직전 `session_a`가 `Waiting`이고 `car_a`가 `NotReady`이고 `stop_btn_a`가 거짓이고 `wait_over_a`가 아닌 동안, 충전 제어기는 `session_a`를 `Waiting`으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 누른 시작을 60초 동안 기억한다.
- **검증:** 시험: car_a=1에서 시작을 누른 주기로부터 600주기째까지 lamp_a=4이다
- **출처:** REQ-2-A3, REQ-2-A6, REQ-2-A7, REQ-2-A8

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(session_a) == 'Waiting' and car_a == 'NotReady' and not stop_btn_a and not wait_over_a` | `session_a == 'Waiting'` | 증명됨 |

### CHG-005 다 찬 차의 완료 처리

**While** `car_a`가 `Full`인 동안, 충전 제어기는 `session_a`를 `Done`으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 차가 다 찼다고 하면 전기를 끊고 완료를 알린다.
- **검증:** 시험: car_a가 3이 된 주기에 버튼과 이전 상태에 관계없이 relay_a=0, offer_a_da=0, lamp_a=3이다
- **출처:** REQ-3, REQ-3-A1, REQ-3-A2, REQ-4-A4, REQ-3-A3, REQ-2-A7, REQ-2-A8

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `car_a == 'Full'` | `session_a == 'Done'` | 증명됨 |

### CHG-006 정지 버튼

**While** `plugged_a`이고 `stop_btn_a`가 참인 동안, 충전 제어기는 `session_a`를 `Idle`로 해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 누가 누르든, 누가 시작했든 확인 절차 없이 같은 주기에 전기를 끊는다. 시작과 함께 눌려도 정지가 이긴다.
- **검증:** 시험: 충전 중 stop_btn_a=1인 첫 주기에 relay_a=0, offer_a_da=0, lamp_a=1이고, 시작이 눌려 있지 않으면 정지를 놓은 뒤에도 시작 신호 전까지 relay_a=0이다
- **출처:** REQ-4, REQ-4-A1, REQ-2-A6, REQ-4-A4, REQ-2-A8

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `plugged_a and stop_btn_a` | `session_a == 'Idle'` | 증명됨 |

### CHG-007 차를 뽑으면 끝남

**While** `car_a`가 `NoCar`인 동안, 충전 제어기는 `session_a`를 `Idle`로 해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 빈 커넥터에 전기가 통하지 않게 하고, 다음 차가 앞 사람의 시작이나 완료 표시를 물려받지 않게 한다.
- **검증:** 시험: 충전 중 car_a가 0이 된 주기에 relay_a=0, offer_a_da=0, lamp_a=0이고, 다시 car_a=2가 되어도 시작 신호 전까지 relay_a=0이다
- **출처:** REQ-2, REQ-2-A4, REQ-4-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `car_a == 'NoCar'` | `session_a == 'Idle'` | 증명됨 |

### CHG-008 과전류 차단

**If** `car_a`가 `Request`이고 `overcut_a`이고 `start_press_a`가 없으면, 충전 제어기는 `session_a`를 `Idle`로 해야 한다

- **분류:** 안전 · 필수 · EARS 이상 상황
- **근거:** 차가 내준 전류를 무시하고 더 쓰면 케이블이 과열될 수 있다. 끊은 뒤에는 시작 신호가 있어야 다시 충전한다.
- **검증:** 시험: cable_a_da=160으로 충전 중 meas_a_da=171이 이어지면 51번째 주기에 relay_a=0, lamp_a=1이고, 50번째 주기까지는 relay_a=1이다. 170은 계속 이어져도 끊기지 않는다
- **출처:** REQ-5, REQ-5-A1, REQ-5-A2, REQ-5-A4, REQ-5-A7, REQ-4-A4, REQ-5-A8

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `car_a == 'Request' and overcut_a and not start_press_a` | `session_a == 'Idle'` | 증명됨 |

### CHG-009 시작 신호가 없으면 쉬는 상태

**While** 직전 `session_a`가 `Idle`이거나 `Done`이고 `plugged_a`이고 `start_press_a`가 없는 동안, 충전 제어기는 `session_a`를 `Idle`로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 시작 신호 없이 충전하지 않는다. 완료된 차가 다시 요구해도 저절로 충전하지 않고, 완료 표시는 차가 다 찬 동안만 한다.
- **검증:** 시험: car_a=2이고 시작을 누르지 않으면 relay_a=0, lamp_a=1이 유지되고, car_a가 3에서 2나 1로 바뀐 주기에 relay_a=0, lamp_a=1이다. ctrl_init 뒤에도 시작 신호 전까지 relay_a=0이다
- **출처:** REQ-2, REQ-2-A2, REQ-3-A1, REQ-2-A6, REQ-4-A1, REQ-2-A1, REQ-2-A3, REQ-2-A4, REQ-4-A4, REQ-5-A1, REQ-2-A7, REQ-2-A8

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(session_a) in {'Idle', 'Done'} and plugged_a and not start_press_a` | `session_a == 'Idle'` | 증명됨 |

### CHG-010 충전 중에만 릴레이 붙임

충전 제어기는 `relay_a`를 같은 주기의 `session_a`가 `Charging`이면 참으로, 아니면 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상시
- **근거:** 시작하면 전기가 통하고 완료, 정지, 뽑힘에서는 같은 주기에 끊긴다.
- **검증:** 시험: 모든 주기에서 lamp_a=2일 때만 relay_a=1이다
- **출처:** REQ-2, REQ-3, REQ-4, REQ-2-A1, REQ-2-A4, REQ-2-A5, REQ-4-A4, REQ-2-A6, REQ-2-A7, REQ-2-A8

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(relay_a, session_a == 'Charging')` | 증명됨 |

### CHG-011 차에 알려 주는 전류

충전 제어기는 `offer_a_da`를 같은 주기의 `session_a`가 `Charging`이면 같은 주기의 `cable_a_da`로, 아니면 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 케이블이 버티는 만큼 다 써서 가장 빨리 충전한다. 충전 중이 아니면 전류를 주지 않는다.
- **검증:** 시험: cable_a_da=60, 160, 320으로 충전하면 offer_a_da가 각각 60, 160, 320이고, 충전 중 cable_a_da가 바뀌면 같은 주기에 따라 바뀌며, 충전 중이 아니면 0이다
- **출처:** REQ-5, REQ-5-A3, REQ-2-A6, REQ-3-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `offer_a_da == (cable_a_da if session_a == 'Charging' else dA(0))` | 증명됨 |

### CHG-012 케이블 한계

충전 제어기는 `offer_a_da`를 같은 주기의 `cable_a_da`보다 크게 하지 않아야 한다

- **분류:** 안전 · 필수 · EARS 상시
- **근거:** 케이블이 과열되지 않게 한다. 나중에 전류 계산이 바뀌어도 지켜야 하는 한계이다.
- **검증:** 시험: 모든 주기에서 offer_a_da <= cable_a_da이다
- **출처:** REQ-5, REQ-4-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `offer_a_da <= cable_a_da` | 증명됨 |

### CHG-013 충전 중 최소 전류

**While** `relay_a`가 참인 동안, 충전 제어기는 `offer_a_da`를 60(6.0A) 이상으로 해야 한다

- **분류:** 제약 · 필수 · EARS 상태
- **근거:** 차들은 6A 밑으로는 충전하지 못한다. 나중에 전류 계산이 바뀌어도 지켜야 하는 한계이다.
- **검증:** 시험: relay_a=1인 모든 주기에서 offer_a_da >= 60이다
- **출처:** REQ-6, REQ-4-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `relay_a` | `offer_a_da >= dA(60)` | 증명됨 |

### CHG-014 완료 표시

**While** 같은 주기의 `session_a`가 `Done`인 동안, 충전 제어기는 `lamp_a`를 `LampDone`으로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 사용자가 충전이 끝났음을 안다.
- **검증:** 시험: car_a=3이 된 주기부터 lamp_a=3이다
- **출처:** REQ-3, REQ-3-A1, REQ-3-A2, REQ-4-A4, REQ-3-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `session_a == 'Done'` | `lamp_a == 'LampDone'` | 증명됨 |

### CHG-015 충전 중 표시

**While** 같은 주기의 `session_a`가 `Charging`인 동안, 충전 제어기는 `lamp_a`를 `LampCharging`으로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 전기가 통하고 있음을 알린다.
- **검증:** 시험: relay_a=1인 모든 주기에서 lamp_a=2이다
- **출처:** REQ-3-A2, REQ-2-A6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `session_a == 'Charging'` | `lamp_a == 'LampCharging'` | 증명됨 |

### CHG-016 기다림 표시

**While** 같은 주기의 `session_a`가 `Waiting`인 동안, 충전 제어기는 `lamp_a`를 `LampWaiting`으로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 시작은 받았고 차를 기다린다는 것을 알린다.
- **검증:** 시험: car_a=1에서 시작을 누른 주기부터 lamp_a=4이다
- **출처:** REQ-3-A2, REQ-2-A6, REQ-2-A7

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `session_a == 'Waiting'` | `lamp_a == 'LampWaiting'` | 증명됨 |

### CHG-017 꽂힘 표시

**While** 같은 주기의 `session_a`가 `Idle`이고 `car_a`가 `NoCar`가 아닌 동안, 충전 제어기는 `lamp_a`를 `LampPlugged`로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 꽂혔지만 충전 중이 아님을 알린다.
- **검증:** 시험: 시작 전, 정지 뒤, 과전류 차단 뒤, 60초 만료 뒤, 완료된 차가 다시 요구할 때 car_a가 1 또는 2이면 lamp_a=1이다
- **출처:** REQ-3-A2, REQ-3-A1, REQ-2-A6, REQ-5-A7, REQ-2-A7

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `session_a == 'Idle' and car_a != 'NoCar'` | `lamp_a == 'LampPlugged'` | 증명됨 |

### CHG-018 차 없음 표시

**While** `car_a`가 `NoCar`인 동안, 충전 제어기는 `lamp_a`를 `LampOff`로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 비어 있는 커넥터임을 알린다.
- **검증:** 시험: car_a=0인 모든 주기에서 lamp_a=0이다
- **출처:** REQ-3-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `car_a == 'NoCar'` | `lamp_a == 'LampOff'` | 증명됨 |

### CHG-019 시작 요청 저장

충전 제어기는 `start_seen_a`를 같은 주기에 `start_ask_a`이면 참으로, 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 시작 신호가 생긴 순간을 가려낸다. 정지가 눌린 동안은 거짓으로 저장하므로 시작을 누른 채 정지를 떼면 시작 신호가 된다.
- **검증:** 시험: car_a=2에서 stop_btn_a=1, start_btn_a=1이다가 stop_btn_a만 0이 된 주기에 relay_a=1이다. ctrl_init 직후 첫 주기부터 start_btn_a=1, stop_btn_a=0이면 시작을 놓았다가 다시 누르거나 정지를 눌렀다 떼기 전까지 relay_a=0이다. car_a=0에서 누른 채 차를 꽂아도 relay_a=0이다
- **출처:** REQ-2, REQ-2-A2, REQ-4-A1, REQ-2-A4, REQ-2-A7, REQ-4-A5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(start_seen_a, start_ask_a)` | 증명됨 |

### CHG-020 과전류 지속 시간 세기

충전 제어기는 `over_cnt_a`를 직전 `session_a`가 `Charging`이고 같은 주기에 `over_a`이면 직전 `over_cnt_a`에 1을 더한 값(최대 51)으로, 아니면 0으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상시
- **근거:** 내준 전류보다 1.0A 넘게 쓰는 상태가 5초 넘게 이어졌는지 가려낸다.
- **검증:** 시험: cable_a_da=160으로 충전 중 meas_a_da=171을 50주기, 170을 1주기, 171을 50주기 주어도 끊기지 않는다
- **출처:** REQ-5-A2, REQ-5-A4, REQ-5-A7, REQ-5-A8, REQ-2-A8

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `over_cnt_a == (min(pre(over_cnt_a) + cycle(1), cycle(51)) if pre(session_a) == 'Charging' and over_a else cycle(0))` | 증명됨 |

### CHG-021 커넥터 하나

충전 제어기는 커넥터 A 하나만 제어해야 한다

- **분류:** 제약 · 필수 · EARS 상시
- **근거:** 우선 커넥터가 하나인 충전기를 만든다.
- **검증:** 검사: 입력과 출력이 controller.h에 있는 커넥터 A의 것뿐이다
- **출처:** REQ-1, REQ-4-A4

**계약 없음 (증명 대상 아님):** 만들 범위를 정하는 문장이라 신호 사이의 식이 없다. 사전에 커넥터 A의 신호만 두어 지킨다.

### CHG-022 충전의 유지

**While** 직전 `session_a`가 `Charging`이고 `car_a`가 `Request`이고 `stop_btn_a`가 거짓이고 `overcut_a`가 아닌 동안, 충전 제어기는 `session_a`를 `Charging`으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 시작 버튼에서 손을 떼도 충전이 이어진다.
- **검증:** 시험: 시작 후 버튼을 놓아도 relay_a=1, lamp_a=2가 유지된다
- **출처:** REQ-2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(session_a) == 'Charging' and car_a == 'Request' and not stop_btn_a and not overcut_a` | `session_a == 'Charging'` | 증명됨 |

### CHG-023 차가 요구를 멈추면 충전 끝

**While** 직전 `session_a`가 `Charging`이고 `car_a`가 `NotReady`이고 `start_press_a`가 없는 동안, 충전 제어기는 `session_a`를 `Idle`로 해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 준비가 안 된 차에 전기를 보내지 않고, 차가 다시 요구해도 저절로 충전하지 않는다.
- **검증:** 시험: 충전 중 car_a가 2에서 1로 바뀐 주기에 relay_a=0, offer_a_da=0, lamp_a=1이고, 다시 2가 되어도 시작 신호 전까지 relay_a=0이다
- **출처:** REQ-2-A1, REQ-2-A6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(session_a) == 'Charging' and car_a == 'NotReady' and not start_press_a` | `session_a == 'Idle'` | 증명됨 |

### CHG-024 60초가 지난 시작 취소

**While** 직전 `session_a`가 `Waiting`이고 `plugged_a`이고 `wait_over_a`인 동안, 충전 제어기는 `session_a`를 `Idle`로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 사람이 떠난 뒤 한참 지나 저절로 충전하지 않는다.
- **검증:** 시험: car_a=1에서 시작을 누른 주기로부터 601주기째에 lamp_a=1이고, 그 뒤 car_a=2가 되어도 시작 신호 전까지 relay_a=0이다
- **출처:** REQ-2-A3, REQ-2-A6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(session_a) == 'Waiting' and plugged_a and wait_over_a` | `session_a == 'Idle'` | 증명됨 |

### CHG-025 기다린 시간 세기

충전 제어기는 `wait_cnt_a`를 직전 `session_a`가 `Waiting`이고 같은 주기에 `start_press_a`가 없으면 직전 `wait_cnt_a`에 1을 더한 값(최대 601)으로, 아니면 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 60초를 센다.
- **검증:** 시험: car_a=1에서 시작을 누르고 300주기 뒤 놓았다가 다시 누르면, 다시 누른 주기로부터 600주기째까지 lamp_a=4이다
- **출처:** REQ-2-A3, REQ-2-A7, REQ-2-A8

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `wait_cnt_a == (min(pre(wait_cnt_a) + cycle(1), cycle(601)) if pre(session_a) == 'Waiting' and not start_press_a else cycle(0))` | 증명됨 |

## 증명된 성질

| ID | 성질 | 식 | 판정 |
|---|---|---|---|
| CHG-P1 | 전기를 요구하는 차가 꽂혀 있지 않으면 커넥터에 전기가 통하지 않고 전류를 주겠다고 알리지도 않는다 | `implies(car_a != 'Request', not relay_a and offer_a_da == dA(0))` | 증명됨 (1단계 귀납) |
| CHG-P2 | 전기는 직전에 이미 충전 중이나 기다리는 중으로 표시하고 있었거나, 정지가 눌리지 않은 채 시작 버튼이 눌려 있고 직전 주기에는 시작이 눌리지 않았거나 정지가 눌려 있던 때에만 통한다 | `implies(relay_a, pre(lamp_a) in {'LampCharging', 'LampWaiting'} or (start_btn_a and not stop_btn_a and (not pre(start_btn_a) or pre(stop_btn_a))))` | 증명됨 (2단계 귀납) |
| CHG-P3 | 완료 표시는 차가 다 찬 동안에만, 그리고 그동안 늘 켜져 있고 그동안 전기가 통하지 않는다 | `iff(lamp_a == 'LampDone', car_a == 'Full') and implies(car_a == 'Full', not relay_a)` | 증명됨 (1단계 귀납) |
| CHG-P4 | 정지 버튼이 눌린 주기에는 다른 입력과 관계없이 전기가 통하지 않고 전류를 주겠다고 알리지도 않는다 | `implies(stop_btn_a, not relay_a and offer_a_da == dA(0))` | 증명됨 (1단계 귀납) |
| CHG-P5 | 직전에 전기가 끊겨 있고 기다리는 중 표시도 아니었으면, 시작 버튼이 눌려 있지 않거나 직전 주기부터 정지 없이 계속 눌려 있기만 한 때에는 전기가 통하지 않는다 | `implies(not pre(relay_a) and pre(lamp_a) != 'LampWaiting' and (not start_btn_a or (pre(start_btn_a) and not pre(stop_btn_a))), not relay_a)` | 증명됨 (2단계 귀납) |
| CHG-P6 | 차에 알려 주는 전류는 언제나 케이블이 버티는 값 이하이고, 내준 전류보다 1.0A 넘게 더 쓰는 상태가 50주기를 넘겨 이어진 주기에는 전기가 끊겨 있다 | `offer_a_da <= cable_a_da and implies(over_cnt_a > cycle(50), not relay_a)` | 증명됨 (1단계 귀납) |
| CHG-P7 | 전기가 통하는 동안 알려 주는 전류는 6A 이상이고, 6A 미만의 0이 아닌 값은 어느 때에도 알리지 않는다 | `implies(relay_a or offer_a_da > dA(0), offer_a_da >= dA(60))` | 증명됨 (1단계 귀납) |
| CHG-P8 | 기다린 시간이 600주기를 넘은 주기에는 전기가 통하지 않고 기다리는 중 표시도 아니다 | `implies(wait_cnt_a > cycle(600), not relay_a and lamp_a != 'LampWaiting')` | 증명됨 (1단계 귀납) |

## 상황 예

솔버가 조건마다 경계의 안팎에서 고른 예이고, 마지막 칸은 사람이 확인했는지입니다. 빌드할 때마다 계약이 지금도 같은 결과를 내는지 다시 증명합니다.

| ID | 상황 | 결과 | 사람 확인 |
|---|---|---|---|
| CHG-A-S101 | 충전을 요구하는 차, 케이블 16A, 시작을 새로 누름 → 전기가 통하고 16A를 알리며 충전 중 표시 (`car_a`=Request, `start_btn_a`=참, `pre(start_seen_a)`=거짓, `stop_btn_a`=거짓, `cable_a_da`=160, `pre(session_a)`=Idle) | `relay_a`=참, `offer_a_da`=160, `lamp_a`=LampCharging | 승인 · 담당자 · 2026-12-26 |
| CHG-A-S102 | 꽂혔지만 준비 안 된 차에서 시작을 새로 누름 → 전기는 안 통하고 기다리는 중 표시 (`car_a`=NotReady, `start_btn_a`=참, `pre(start_seen_a)`=거짓, `stop_btn_a`=거짓, `pre(session_a)`=Idle) | `relay_a`=거짓, `offer_a_da`=0, `lamp_a`=LampWaiting | 승인 · 담당자 · 2026-12-26 |
| CHG-A-S103 | 시작을 누르고 기다린 지 30초째에 차가 충전을 요구함, 버튼은 아무도 안 누름 → 충전 시작 (`car_a`=Request, `start_btn_a`=거짓, `stop_btn_a`=거짓, `pre(session_a)`=Waiting, `pre(wait_cnt_a)`=299) | `relay_a`=참, `lamp_a`=LampCharging | 승인 · 담당자 · 2026-12-26 |
| CHG-A-S104 | 충전하던 차가 준비 안 됨으로 돌아감, 버튼은 아무도 안 누름 → 바로 끊고 꽂힘 표시 (`car_a`=NotReady, `start_btn_a`=거짓, `stop_btn_a`=거짓, `pre(session_a)`=Charging) | `relay_a`=거짓, `offer_a_da`=0, `lamp_a`=LampPlugged | 승인 · 담당자 · 2026-12-26 |
| CHG-A-S105 | 충전 중에 정지와 시작을 함께 누름 → 바로 끊고 꽂힘 표시 (`car_a`=Request, `start_btn_a`=참, `stop_btn_a`=참, `pre(session_a)`=Charging) | `relay_a`=거짓, `offer_a_da`=0, `lamp_a`=LampPlugged | 승인 · 담당자 · 2026-12-26 |
| CHG-A-S106 | 정지로 끊긴 뒤 시작을 계속 누른 채 정지를 놓음, 차는 충전을 요구함 → 놓는 순간 다시 충전하고 충전 중 표시 (`car_a`=Request, `start_btn_a`=참, `pre(start_btn_a)`=참, `pre(stop_btn_a)`=참, `pre(start_seen_a)`=거짓, `stop_btn_a`=거짓, `pre(session_a)`=Idle) | `relay_a`=참, `lamp_a`=LampCharging | 승인 · 담당자 · 2026-12-26 |
| CHG-A-S107 | 완료된 차가 꽂힌 채 다시 충전을 요구함, 버튼은 아무도 안 누름 → 충전하지 않고 꽂힘 표시 (`car_a`=Request, `start_btn_a`=거짓, `stop_btn_a`=거짓, `pre(session_a)`=Done) | `relay_a`=거짓, `offer_a_da`=0, `lamp_a`=LampPlugged | 승인 · 담당자 · 2026-12-26 |
| CHG-A-S108 | 16A를 내준 차가 17.7A를 쓴 것이 51주기째(5초를 넘김), 버튼은 아무도 안 누름 → 끊고 꽂힘 표시 (`car_a`=Request, `start_btn_a`=거짓, `stop_btn_a`=거짓, `cable_a_da`=160, `pre(offer_a_da)`=160, `meas_a_da`=177, `pre(over_cnt_a)`=50, `pre(session_a)`=Charging) | `relay_a`=거짓, `offer_a_da`=0, `lamp_a`=LampPlugged | 승인 · 담당자 · 2026-12-26 |
| CHG-A-S109 | 16A를 내준 차가 17.6A를 쓴 것이 51주기째(5초를 넘김), 버튼은 아무도 안 누름 → 끊고 꽂힘 표시 (`car_a`=Request, `start_btn_a`=거짓, `stop_btn_a`=거짓, `cable_a_da`=160, `pre(offer_a_da)`=160, `meas_a_da`=176, `pre(over_cnt_a)`=50, `pre(session_a)`=Charging) | `relay_a`=거짓, `offer_a_da`=0, `lamp_a`=LampPlugged | 승인 · 담당자 · 2026-12-26 |
| CHG-A-S110 | 정전 뒤 전원이 돌아온 첫 주기, 충전을 요구하는 차가 꽂혀 있고 버튼은 아무도 안 누름 → 충전하지 않고 꽂힘 표시 (`car_a`=Request, `start_btn_a`=거짓, `pre(start_seen_a)`=참, `stop_btn_a`=거짓, `pre(session_a)`=Idle) | `relay_a`=거짓, `offer_a_da`=0, `lamp_a`=LampPlugged | 승인 · 담당자 · 2026-12-26 |
| CHG-A-S111 | 16A를 내준 차가 정확히 17.0A를 씀 → 오래 이어져도 끊지 않음 (`car_a`=Request, `stop_btn_a`=거짓, `cable_a_da`=160, `pre(offer_a_da)`=160, `meas_a_da`=170, `pre(over_cnt_a)`=50, `pre(session_a)`=Charging) | `relay_a`=참, `offer_a_da`=160, `lamp_a`=LampCharging | 승인 · 담당자 · 2026-12-26 |
| CHG-A-S112 | 시작을 누르고 60초가 지난 뒤(601주기째) 차가 충전을 요구함, 버튼은 아무도 안 누름 → 충전하지 않고 꽂힘 표시 (`car_a`=Request, `start_btn_a`=거짓, `stop_btn_a`=거짓, `pre(session_a)`=Waiting, `pre(wait_cnt_a)`=600) | `relay_a`=거짓, `offer_a_da`=0, `lamp_a`=LampPlugged | 승인 · 담당자 · 2026-12-26 |
| CHG-A-S113 | 전원이 들어온 첫 주기에 시작 버튼이 이미 눌려 있음, 정지는 안 눌림, 차는 충전을 요구함 → 충전하지 않고 꽂힘 표시 (`car_a`=Request, `start_btn_a`=참, `pre(start_seen_a)`=참, `stop_btn_a`=거짓, `pre(session_a)`=Idle) | `relay_a`=거짓, `offer_a_da`=0, `lamp_a`=LampPlugged | 승인 · 담당자 · 2026-12-26 |
| CHG-A-S114 | 준비 안 된 차에서 시작을 누른 채 정지를 놓음 → 전기는 안 통하고 기다리는 중 표시(60초) (`car_a`=NotReady, `start_btn_a`=참, `pre(stop_btn_a)`=참, `pre(start_seen_a)`=거짓, `stop_btn_a`=거짓, `pre(session_a)`=Idle) | `relay_a`=거짓, `offer_a_da`=0, `lamp_a`=LampWaiting | 승인 · 담당자 · 2026-12-26 |
| CHG-A-S115 | 기다린 지 50초째에 시작을 다시 누름, 차는 아직 준비 안 됨 → 60초를 처음부터 다시 셈 (`car_a`=NotReady, `start_btn_a`=참, `pre(start_seen_a)`=거짓, `stop_btn_a`=거짓, `pre(session_a)`=Waiting, `pre(wait_cnt_a)`=499) | `lamp_a`=LampWaiting, `wait_cnt_a`=0 | 승인 · 담당자 · 2026-12-26 |

사람이 보지 않고 자동 보관한 상황 27개는 `situations/CHG-A.yaml`에 있습니다. 결과가 바뀌면 빌드가 알려 줍니다.

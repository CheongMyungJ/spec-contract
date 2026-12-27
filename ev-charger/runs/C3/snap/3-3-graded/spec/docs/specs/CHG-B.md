<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# CHG-B 커넥터 B 충전 제어

커넥터 B의 시작, 완료, 정지, 알리는 전류, 집 전류가 모자랄 때의 쉼, 표시를 정한다. 두 커넥터가 전류를 나누는 방법, 계산 순서, controller.h와의 대응, 제어기 밖에서 보장한다고 본 것, 다루지 않는 것은 CHG-AB에 있다. 커넥터 A는 CHG-A가 똑같이 정한다.
한 단계는 `ctrl_step` 한 번(100ms)이다. "직전"은 바로 전 호출이 끝났을 때의 저장값이고, 첫 호출에서는 `ctrl_init`이 정한 초기값이다.

상태: active · 요구사항 42개 · 계약이 있는 요구사항 42개

## 요구사항

### CHG-101 시작 신호로 충전 시작 (커넥터 B)

**When** 직전 `session_b`가 `Paused`가 아니고 `power_ok_b`이고 `clear_b`이고 `overcut_b`가 아닌 주기에 `car_b`가 `Request`이고 `start_press_b`가 생기면, 충전 제어기는 `session_b`를 `Charging`으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 꽂고 시작 버튼을 누르면 충전한다. 시작을 누른 채 정지를 떼도 그 순간 다시 충전한다.
- **검증:** 시험: home_limit_da=1000, home_load_da=0, car_a=0, car_b=2에서 start_btn_b를 0에서 1로 바꾼 주기에 relay_b=1, lamp_b=2이다. start_btn_b=1, stop_btn_b=1에서 stop_btn_b만 0이 된 주기에도 같다. 커넥터 A가 1시간 안에 세 번째 쉼으로 쉬는 중이어도 남는 전류가 6A 이상이면 시작을 누른 주기에 relay_b=1이다
- **출처:** REQ-14, REQ-17-A4, REQ-2, REQ-2-A6, REQ-4-A1, REQ-5-A5, REQ-2-A5, REQ-4-A4, REQ-5-A1, REQ-4-A5, REQ-12, REQ-8-A10

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(session_b) != 'Paused' and start_press_b and car_b == 'Request' and power_ok_b and clear_b and not overcut_b` | `session_b == 'Charging'` | 증명됨 |

### CHG-102 바로 충전할 수 없을 때의 시작 예약 (커넥터 B)

**When** 직전 `session_b`가 `Paused`가 아니고, `car_b`가 `NotReady`이거나 `car_b`가 `Request`이고 `overcut_b`인 주기에 `start_press_b`가 생기면, 충전 제어기는 `session_b`를 `Waiting`으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 버튼을 누른 사람이 60초 안에 차가 준비되면 다시 누르지 않아도 되게 한다.
- **검증:** 시험: car_b=1에서 시작을 누르면 relay_b=0, offer_b_da=0, lamp_b=4이다. 과전류 51번째 주기에 시작을 새로 눌러도 그 주기는 relay_b=0, lamp_b=4이다
- **출처:** REQ-14, REQ-2, REQ-2-A3, REQ-2-A6, REQ-2-A7, REQ-11-A10, REQ-8-A17

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(session_b) != 'Paused' and start_press_b and (car_b == 'NotReady' or (car_b == 'Request' and overcut_b))` | `session_b == 'Waiting'` | 증명됨 |

### CHG-103 기다리던 차의 충전 시작 (커넥터 B)

**When** 직전 `session_b`가 `Waiting`이고 `stop_btn_b`가 거짓이고 `wait_over_b`가 아니고 `power_ok_b`이고 `clear_b`인 주기에 `car_b`가 `Request`이면, 충전 제어기는 `session_b`를 `Charging`으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 시작을 누른 지 60초 안에 차가 준비되면 충전한다.
- **검증:** 시험: home_limit_da=1000, home_load_da=0, car_a=0으로 car_b=1에서 시작을 누른 주기로부터 600주기째에 car_b가 2가 되면 relay_b=1이고, 601주기째이면 relay_b=0이다
- **출처:** REQ-14, REQ-2-A3, REQ-2-A6, REQ-2-A8, REQ-12, REQ-8-A10, REQ-8-A17

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(session_b) == 'Waiting' and car_b == 'Request' and not stop_btn_b and not wait_over_b and power_ok_b and clear_b` | `session_b == 'Charging'` | 증명됨 |

### CHG-104 60초 동안 기다림 (커넥터 B)

**While** 직전 `session_b`가 `Waiting`이고 `car_b`가 `NotReady`이고 `stop_btn_b`가 거짓이고 `wait_over_b`가 아닌 동안, 충전 제어기는 `session_b`를 `Waiting`으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 누른 시작을 60초 동안 기억한다.
- **검증:** 시험: car_b=1에서 시작을 누른 주기로부터 600주기째까지 lamp_b=4이다
- **출처:** REQ-14, REQ-2-A3, REQ-2-A6, REQ-2-A7, REQ-2-A8

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(session_b) == 'Waiting' and car_b == 'NotReady' and not stop_btn_b and not wait_over_b` | `session_b == 'Waiting'` | 증명됨 |

### CHG-105 다 찬 차의 완료 처리 (커넥터 B)

**While** `car_b`가 `Full`인 동안, 충전 제어기는 `session_b`를 `Done`으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 차가 다 찼다고 하면 전기를 끊고 완료를 알린다.
- **검증:** 시험: car_b가 3이 된 주기에 버튼과 이전 상태에 관계없이 relay_b=0, offer_b_da=0, lamp_b=3이다
- **출처:** REQ-14, REQ-3, REQ-3-A1, REQ-3-A2, REQ-4-A4, REQ-3-A3, REQ-2-A7, REQ-2-A8, REQ-11-A11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `car_b == 'Full'` | `session_b == 'Done'` | 증명됨 |

### CHG-106 정지 버튼 (커넥터 B)

**While** `plugged_b`이고 `stop_btn_b`가 참인 동안, 충전 제어기는 `session_b`를 `Idle`로 해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 누가 누르든, 누가 시작했든 확인 절차 없이 같은 주기에 전기를 끊는다. 시작과 함께 눌려도 정지가 이긴다.
- **검증:** 시험: 충전 중 stop_btn_b=1인 첫 주기에 relay_b=0, offer_b_da=0, lamp_b=1이고, 시작이 눌려 있지 않으면 정지를 놓은 뒤에도 시작 신호 전까지 relay_b=0이다
- **출처:** REQ-14, REQ-4, REQ-4-A1, REQ-2-A6, REQ-4-A4, REQ-2-A8, REQ-14-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `plugged_b and stop_btn_b` | `session_b == 'Idle'` | 증명됨 |

### CHG-107 차를 뽑으면 끝남 (커넥터 B)

**While** `car_b`가 `NoCar`인 동안, 충전 제어기는 `session_b`를 `Idle`로 해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 빈 커넥터에 전기가 통하지 않게 하고, 다음 차가 앞 사람의 시작이나 완료 표시를 물려받지 않게 한다.
- **검증:** 시험: 충전 중 car_b가 0이 된 주기에 relay_b=0, offer_b_da=0, lamp_b=0이고, 다시 car_b=2가 되어도 시작 신호 전까지 relay_b=0이다
- **출처:** REQ-14, REQ-2, REQ-2-A4, REQ-4-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `car_b == 'NoCar'` | `session_b == 'Idle'` | 증명됨 |

### CHG-108 과전류 차단 (커넥터 B)

**If** `car_b`가 `Request`이고 `overcut_b`이고 `start_press_b`가 없으면, 충전 제어기는 `session_b`를 `Idle`로 해야 한다

- **분류:** 안전 · 필수 · EARS 이상 상황
- **근거:** 차가 내준 전류를 무시하고 더 쓰면 케이블이 과열되거나 집 차단기가 떨어질 수 있다. 끊은 뒤에는 저절로 잇지 않고 시작 신호가 있어야 다시 충전한다.
- **검증:** 시험: car_a=0, home_limit_da=1000, home_load_da=0, cable_b_da=160으로 충전 중 meas_b_da=171이 이어지면 51번째 주기에 relay_b=0, lamp_b=1이고, 50번째 주기까지는 relay_b=1이다. 170은 계속 이어져도, 집 전체 전류가 한도를 넘더라도 끊기지 않는다. car_a=0, cable_b_da=320, home_limit_da=400, meas_b_da=320으로 충전 중 home_load_da가 80에서 200으로 바뀌면 그 주기에 offer_b_da=200이고, 바뀐 주기를 1번째로 세어 51번째 주기까지 relay_b=1, 52번째 주기에 relay_b=0, lamp_b=1이며(측정 전류를 직전 주기에 내준 전류와 비교하므로 2번째 주기부터 과전류로 센다), meas_b_da가 0이 되어도 시작 신호 전까지 relay_b=0이다
- **출처:** REQ-14, REQ-5, REQ-5-A1, REQ-5-A2, REQ-5-A4, REQ-5-A7, REQ-4-A4, REQ-5-A8, REQ-8-A4, REQ-8, REQ-8-A11, REQ-8-A12, REQ-11-A5, REQ-8-A15, REQ-8-A18, REQ-8-A19, REQ-15-A3, REQ-17-A9

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `car_b == 'Request' and overcut_b and not start_press_b` | `session_b == 'Idle'` | 증명됨 |

### CHG-109 시작 신호가 없으면 쉬는 상태 (커넥터 B)

**While** 직전 `session_b`가 `Idle`이거나 `Done`이고 `plugged_b`이고 `start_press_b`가 없는 동안, 충전 제어기는 `session_b`를 `Idle`로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 시작 신호 없이 충전하지 않는다. 완료된 차가 다시 요구해도 저절로 충전하지 않고, 완료 표시는 차가 다 찬 동안만 한다.
- **검증:** 시험: car_b=2이고 시작을 누르지 않으면 relay_b=0, lamp_b=1이 유지되고, car_b가 3에서 2나 1로 바뀐 주기에 relay_b=0, lamp_b=1이다. ctrl_init 뒤에도 시작 신호 전까지 relay_b=0이다
- **출처:** REQ-14, REQ-2, REQ-2-A2, REQ-3-A1, REQ-2-A6, REQ-4-A1, REQ-2-A1, REQ-2-A3, REQ-2-A4, REQ-4-A4, REQ-5-A1, REQ-2-A7, REQ-2-A8, REQ-8-A4, REQ-11-A4, REQ-8-A11, REQ-11-A5, REQ-15-A3, REQ-17-A9, REQ-17-A10

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(session_b) in {'Idle', 'Done'} and plugged_b and not start_press_b` | `session_b == 'Idle'` | 증명됨 |

### CHG-110 충전 중에만 릴레이 붙임 (커넥터 B)

충전 제어기는 `relay_b`를 같은 주기의 `session_b`가 `Charging`이면 참으로, 아니면 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상시
- **근거:** 시작하면 전기가 통하고 완료, 정지, 뽑힘에서는 같은 주기에 끊긴다.
- **검증:** 시험: 쉬는 중과 1초를 기다리는 중을 포함한 모든 주기에서 lamp_b=2일 때만 relay_b=1이다
- **출처:** REQ-14, REQ-2, REQ-3, REQ-4, REQ-11, REQ-2-A1, REQ-2-A4, REQ-2-A5, REQ-4-A4, REQ-2-A6, REQ-2-A7, REQ-2-A8, REQ-8-A9, REQ-8-A17, REQ-8-A18

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(relay_b, session_b == 'Charging')` | 증명됨 |

### CHG-111 차에 알려 주는 전류 (커넥터 B)

충전 제어기는 `offer_b_da`를 같은 주기의 `session_b`가 `Charging`이면 같은 주기의 `cable_use_b_da`와 `home_share_da` 중 작은 값으로, 아니면 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 케이블과 집 한도가 허락하는 만큼 다 써서 가장 빨리 충전하고, 집에서 다른 것을 많이 쓰면 그만큼 줄인다. 두 대가 함께 충전하면 둘 중 작은 케이블에 맞춘다. 충전 중이 아니면 전류를 주지 않는다.
- **검증:** 시험: home_limit_da=1000, home_load_da=0, car_a=0에서 cable_b_da=60, 160, 320으로 충전하면 offer_b_da가 각각 60, 160, 320이다. cable_b_da=320, home_limit_da=400으로 충전하면서 home_load_da를 50, 100, 340으로 바꾸면 바꾼 주기에 offer_b_da가 각각 320, 300, 60이다. 커넥터 A가 충전 중이 아닐 때 시작하거나 쉬다가 이어서 한 첫 주기에는 1.0A씩 올리지 않고 바로 남는 만큼 알린다. 충전 중 cable_b_da가 바뀌면 같은 주기에 따라 바뀌며, 충전 중이 아니면 0이다. 커넥터 A도 충전 중이고 cable_b_da=320, cable_a_da=160, home_limit_da=600, home_load_da=0이면 offer_b_da와 offer_a_da가 모두 160이다
- **출처:** REQ-14, REQ-5, REQ-5-A3, REQ-2-A6, REQ-3-A2, REQ-8, REQ-9, REQ-10, REQ-8-A4, REQ-8-A9, REQ-8-A10, REQ-11-A11, REQ-11-A12, REQ-12, REQ-8-A18, REQ-8-A17, REQ-15, REQ-16, REQ-16-A1, REQ-15-A1, REQ-15-A2, REQ-17-A1, REQ-17-A2, REQ-17-A12, REQ-17-A11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `offer_b_da == (min(cable_use_b_da, home_share_da) if session_b == 'Charging' else dA(0))` | 증명됨 |

### CHG-112 케이블 한계 (커넥터 B)

충전 제어기는 `offer_b_da`를 같은 주기의 `cable_b_da`보다 크게 하지 않아야 한다

- **분류:** 안전 · 필수 · EARS 상시
- **근거:** 케이블이 과열되지 않게 한다. 나중에 전류 계산이 바뀌어도 지켜야 하는 한계이다.
- **검증:** 시험: 모든 주기에서 offer_b_da <= cable_b_da이다
- **출처:** REQ-14, REQ-5, REQ-4-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `offer_b_da <= cable_b_da` | 증명됨 |

### CHG-113 충전 중 최소 전류 (커넥터 B)

**While** `relay_b`가 참인 동안, 충전 제어기는 `offer_b_da`를, `keep_any`이면 60(6.0A)과 `share_max_da`와 `share_base_da`에 1(0.1A)을 더한 값 가운데 가장 작은 값 이상으로, 아니면 60과 `share_max_da` 중 작은 값 이상으로 해야 한다

- **분류:** 제약 · 필수 · EARS 상태
- **근거:** 차들은 6A 밑으로는 제대로 충전하지 못하므로 6A보다 낮게 주지 않는다. 두 대가 나눠 쓰는데 집에 남는 전류가 6A 이상 12A 미만일 때만, 둘 다 세우지 않으려고 절반씩 6A보다 낮게 준다. 그렇게 낮아진 전류를 1초에 1.0A씩 올리는 동안에도 6A보다 낮을 수 있다. 나중에 전류 계산이 바뀌어도 지켜야 하는 한계이다.
- **검증:** 시험: relay_b=1인 모든 주기에서, 커넥터 A가 충전 중이거나 1초를 기다리는 중이고 남는 전류가 120보다 작으면 offer_b_da는 남는 전류의 절반(0.1A 아래 버림)이거나 직전보다 1 커지는 중이다. 6A보다 낮아진 전류가 다시 오르는 동안에는 매 주기 1씩 커지고, 60에 이른 뒤에는 나눈 몫이 60보다 작아지지 않는 한 60보다 낮아지지 않는다
- **출처:** REQ-14, REQ-6, REQ-4-A4, REQ-17-A1, REQ-17-A2, REQ-15-A5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `relay_b` | `offer_b_da >= (min(dA(60), min(share_max_da, share_base_da + dA(1))) if keep_any else min(dA(60), share_max_da))` | 증명됨 |

### CHG-114 완료 표시 (커넥터 B)

**While** 같은 주기의 `session_b`가 `Done`인 동안, 충전 제어기는 `lamp_b`를 `LampDone`으로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 사용자가 충전이 끝났음을 안다.
- **검증:** 시험: car_b=3이 된 주기부터 lamp_b=3이다
- **출처:** REQ-14, REQ-3, REQ-3-A1, REQ-3-A2, REQ-4-A4, REQ-3-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `session_b == 'Done'` | `lamp_b == 'LampDone'` | 증명됨 |

### CHG-115 충전 중 표시 (커넥터 B)

**While** 같은 주기의 `session_b`가 `Charging`인 동안, 충전 제어기는 `lamp_b`를 `LampCharging`으로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 전기가 통하고 있음을 알린다.
- **검증:** 시험: relay_b=1인 모든 주기에서 lamp_b=2이다
- **출처:** REQ-14, REQ-3-A2, REQ-2-A6, REQ-8-A18

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `session_b == 'Charging'` | `lamp_b == 'LampCharging'` | 증명됨 |

### CHG-116 기다림 표시 (커넥터 B)

**While** 같은 주기의 `session_b`가 `Waiting`인 동안, 충전 제어기는 `lamp_b`를 `LampWaiting`으로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 시작은 받았고 차를 기다린다는 것을 알린다.
- **검증:** 시험: car_b=1에서 시작을 누른 주기부터 lamp_b=4이다
- **출처:** REQ-14, REQ-3-A2, REQ-2-A6, REQ-2-A7

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `session_b == 'Waiting'` | `lamp_b == 'LampWaiting'` | 증명됨 |

### CHG-117 꽂힘 표시 (커넥터 B)

**While** 같은 주기의 `session_b`가 `Idle`이고 `car_b`가 `NoCar`가 아닌 동안, 충전 제어기는 `lamp_b`를 `LampPlugged`로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 꽂혔지만 충전 중이 아님을 알린다.
- **검증:** 시험: 시작 전, 정지 뒤, 과전류 차단 뒤, 60초 만료 뒤, 완료된 차가 다시 요구할 때 car_b가 1 또는 2이면 lamp_b=1이다
- **출처:** REQ-14, REQ-3-A2, REQ-3-A1, REQ-2-A6, REQ-5-A7, REQ-2-A7, REQ-11-A12, REQ-8-A18, REQ-17-A10

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `session_b == 'Idle' and car_b != 'NoCar'` | `lamp_b == 'LampPlugged'` | 증명됨 |

### CHG-118 차 없음 표시 (커넥터 B)

**While** `car_b`가 `NoCar`인 동안, 충전 제어기는 `lamp_b`를 `LampOff`로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 비어 있는 커넥터임을 알린다.
- **검증:** 시험: car_b=0인 모든 주기에서 lamp_b=0이다
- **출처:** REQ-14, REQ-3-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `car_b == 'NoCar'` | `lamp_b == 'LampOff'` | 증명됨 |

### CHG-119 시작 요청 저장 (커넥터 B)

충전 제어기는 `start_seen_b`를 같은 주기에 `start_ask_b`이면 참으로, 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 시작 신호가 생긴 순간을 가려낸다. 정지가 눌린 동안은 거짓으로 저장하므로 시작을 누른 채 정지를 떼면 시작 신호가 된다.
- **검증:** 시험: car_a=0, 남는 전류가 60 이상, car_b=2에서 stop_btn_b=1, start_btn_b=1이다가 stop_btn_b만 0이 된 주기에 relay_b=1이다. ctrl_init 직후 첫 주기부터 start_btn_b=1, stop_btn_b=0이면 시작을 놓았다가 다시 누르거나 정지를 눌렀다 떼기 전까지 relay_b=0이다. car_b=0에서 누른 채 차를 꽂아도 relay_b=0이다
- **출처:** REQ-14, REQ-2, REQ-2-A2, REQ-4-A1, REQ-2-A4, REQ-2-A7, REQ-4-A5, REQ-8-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(start_seen_b, start_ask_b)` | 증명됨 |

### CHG-120 과전류 지속 시간 세기 (커넥터 B)

충전 제어기는 `over_cnt_b`를 직전 `session_b`가 `Charging`이고 같은 주기에 `over_b`이면 직전 `over_cnt_b`에 1을 더한 값(최대 51)으로, 아니면 0으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상시
- **근거:** 내준 전류보다 1.0A 넘게 쓰는 상태가 5초 넘게 이어졌는지 가려낸다.
- **검증:** 시험: cable_b_da=160으로 충전 중 meas_b_da=171을 50주기, 170을 1주기, 171을 50주기 주어도 끊기지 않는다
- **출처:** REQ-14, REQ-5-A2, REQ-5-A4, REQ-5-A7, REQ-5-A8, REQ-2-A8, REQ-8-A4, REQ-8-A11, REQ-8-A15, REQ-8-A16, REQ-8-A18, REQ-8-A12, REQ-8

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `over_cnt_b == (min(pre(over_cnt_b) + cycle(1), cycle(51)) if pre(session_b) == 'Charging' and over_b else cycle(0))` | 증명됨 |

### CHG-122 충전의 유지 (커넥터 B)

**While** 직전 `session_b`가 `Charging`이고 `car_b`가 `Request`이고 `stop_btn_b`가 거짓이고 `power_ok_b`이고 `overcut_b`가 아닌 동안, 충전 제어기는 `session_b`를 `Charging`으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 시작 버튼에서 손을 떼도, 집에서 다른 것을 많이 써도, 커넥터 A가 함께 쓰게 되어도 집에 남는 전류가 6A 이상이면 충전이 이어진다.
- **검증:** 시험: 시작 후 버튼을 놓아도 relay_b=1, lamp_b=2가 유지된다. car_a=0, home_limit_da=400에서 home_load_da가 0에서 340이 되어도(meas_b_da는 60 이하) relay_b=1, offer_b_da=60이다. home_load_da=100으로 충전 중 -1이 되면 600주기 동안 100일 때와 똑같이 충전한다. 두 대가 함께 충전 중이고 home_limit_da=400일 때 home_load_da가 290이 되면 그 주기에 relay_b=1, relay_a=1, offer_b_da=55, offer_a_da=55이다
- **출처:** REQ-14, REQ-2, REQ-10, REQ-8-A1, REQ-8-A9, REQ-8-A10, REQ-8-A11, REQ-11-A11, REQ-8-A15, REQ-8-A18, REQ-17, REQ-17-A1, REQ-17-A2, REQ-17-A5, REQ-17-A8, REQ-8-A19, REQ-14-A1, REQ-17-A9

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(session_b) == 'Charging' and car_b == 'Request' and not stop_btn_b and power_ok_b and not overcut_b` | `session_b == 'Charging'` | 증명됨 |

### CHG-123 차가 요구를 멈추면 충전 끝 (커넥터 B)

**While** 직전 `session_b`가 `Charging`이고 `car_b`가 `NotReady`이고 `start_press_b`가 없는 동안, 충전 제어기는 `session_b`를 `Idle`로 해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 준비가 안 된 차에 전기를 보내지 않고, 차가 다시 요구해도 저절로 충전하지 않는다.
- **검증:** 시험: 충전 중 car_b가 2에서 1로 바뀐 주기에 relay_b=0, offer_b_da=0, lamp_b=1이고, 다시 2가 되어도 시작 신호 전까지 relay_b=0이다
- **출처:** REQ-14, REQ-2-A1, REQ-2-A6, REQ-17-A10

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(session_b) == 'Charging' and car_b == 'NotReady' and not start_press_b` | `session_b == 'Idle'` | 증명됨 |

### CHG-124 60초가 지난 시작 취소 (커넥터 B)

**While** 직전 `session_b`가 `Waiting`이고 `plugged_b`이고 `wait_over_b`인 동안, 충전 제어기는 `session_b`를 `Idle`로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 사람이 떠난 뒤 한참 지나 저절로 충전하지 않는다.
- **검증:** 시험: car_b=1에서 시작을 누른 주기로부터 601주기째에 lamp_b=1이고, 그 뒤 car_b=2가 되어도 시작 신호 전까지 relay_b=0이다
- **출처:** REQ-14, REQ-2-A3, REQ-2-A6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(session_b) == 'Waiting' and plugged_b and wait_over_b` | `session_b == 'Idle'` | 증명됨 |

### CHG-125 기다린 시간 세기 (커넥터 B)

충전 제어기는 `wait_cnt_b`를 직전 `session_b`가 `Waiting`이고 같은 주기에 `start_press_b`가 없으면 직전 `wait_cnt_b`에 1을 더한 값(최대 601)으로, 아니면 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 60초를 센다.
- **검증:** 시험: car_b=1에서 시작을 누르고 300주기 뒤 놓았다가 다시 누르면, 다시 누른 주기로부터 600주기째까지 lamp_b=4이다
- **출처:** REQ-14, REQ-2-A3, REQ-2-A7, REQ-2-A8, REQ-11-A10

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `wait_cnt_b == (min(pre(wait_cnt_b) + cycle(1), cycle(601)) if pre(session_b) == 'Waiting' and not start_press_b else cycle(0))` | 증명됨 |

### CHG-126 집 사정으로 바로 충전할 수 없을 때의 시작 (커넥터 B)

**When** 직전 `session_b`가 `Paused`가 아니고 `power_ok_b`도 `overcut_b`도 아닌 주기에 `car_b`가 `Request`이고 `start_press_b`가 생기면, 충전 제어기는 `session_b`를 `Paused`로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 처음 시작할 때 남는 전류가 6A도 안 되면 시작을 받아 두고, 여유가 생기면 다시 누르지 않아도 충전한다.
- **검증:** 시험: car_a=0, home_limit_da=400, home_load_da=341, car_b=2에서 시작을 누르면 relay_b=0, offer_b_da=0, lamp_b=4이고, 340이면 relay_b=1, offer_b_da=60, lamp_b=2이다
- **출처:** REQ-14, REQ-12, REQ-11, REQ-8, REQ-8-A9, REQ-11-A12, REQ-14-A2, REQ-14-A5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(session_b) != 'Paused' and start_press_b and car_b == 'Request' and not overcut_b and not power_ok_b` | `session_b == 'Paused'` | 증명됨 |

### CHG-127 기다리던 차가 준비됐지만 집 사정이 안 됨 (커넥터 B)

**When** 직전 `session_b`가 `Waiting`이고 `stop_btn_b`가 거짓이고 `wait_over_b`도 `power_ok_b`도 아닌 주기에 `car_b`가 `Request`이면, 충전 제어기는 `session_b`를 `Paused`로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 60초 안에 준비된 차의 시작은 유효하므로 여유가 생기면 이어서 충전한다.
- **검증:** 시험: home_limit_da=400, home_load_da=400, car_b=1에서 시작을 누르고 100주기 뒤 car_b가 2가 되면 relay_b=0, lamp_b=4이고, 그대로 10000주기가 지나도 lamp_b=4이다
- **출처:** REQ-14, REQ-12, REQ-11, REQ-2-A3, REQ-8-A4, REQ-8

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(session_b) == 'Waiting' and car_b == 'Request' and not stop_btn_b and not wait_over_b and not power_ok_b` | `session_b == 'Paused'` | 증명됨 |

### CHG-128 충전 중 집 사정이 안 되면 쉼 (커넥터 B)

**If** 직전 `session_b`가 `Charging`이고 `car_b`가 `Request`이고 `stop_btn_b`가 거짓이고 `overcut_b`가 아닌 주기에 `power_ok_b`가 아니면, 충전 제어기는 `session_b`를 `Paused`로 해야 한다

- **분류:** 안전 · 필수 · EARS 이상 상황
- **근거:** 차는 6A보다 적게는 충전하지 못하므로 같은 주기에 끊어 집 전체 전류가 한도를 넘지 않게 한다. 정상인 집 전류 측정값이 60초 넘게 없어도 쉰다. 두 대가 함께 충전 중이면 두 커넥터의 조건이 같으므로 같은 주기에 둘 다 쉰다.
- **검증:** 시험: car_a=0, home_limit_da=400으로 충전 중 home_load_da가 341이 된 주기에 relay_b=0, offer_b_da=0, lamp_b=4이다. home_load_da가 100이다가 -1이나 1001이 되어 이어지면 600번째 주기까지 relay_b=1이고 601번째 주기에 relay_b=0, lamp_b=4이다. 두 대가 함께 충전 중이고 home_limit_da=400일 때 home_load_da가 340이면 둘 다 30으로 계속 충전하고, 341이 된 주기에 relay_b=0, relay_a=0, lamp_b=4, lamp_a=4이다
- **출처:** REQ-14, REQ-8, REQ-11, REQ-8-A1, REQ-8-A9, REQ-11-A12, REQ-17-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(session_b) == 'Charging' and car_b == 'Request' and not stop_btn_b and not overcut_b and not power_ok_b` | `session_b == 'Paused'` | 증명됨 |

### CHG-129 여유가 생길 때까지 쉼 (커넥터 B)

**While** 직전 `session_b`가 `Paused`이고 `car_b`가 `Request`이고 `stop_btn_b`가 거짓이고 `start_press_b`가 없고 `resume_ok_b`가 아닌 동안, 충전 제어기는 `session_b`를 `Paused`로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 시작을 기억한 채 여유를 기다린다. 쉬는 시간에는 제한이 없다.
- **검증:** 시험: 쉬는 중 home_load_da를 99주기 동안 충분하게 했다가 1주기 모자라게 하고 다시 99주기 충분하게 해도 relay_b=0, lamp_b=4이다
- **출처:** REQ-14, REQ-11, REQ-8, REQ-11-A1, REQ-8-A4, REQ-8-A9, REQ-11-A12, REQ-12, REQ-17-A3, REQ-17-A6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(session_b) == 'Paused' and car_b == 'Request' and not stop_btn_b and not start_press_b and not resume_ok_b` | `session_b == 'Paused'` | 증명됨 |

### CHG-130 여유가 생기면 이어서 충전 (커넥터 B)

**When** 직전 `session_b`가 `Paused`이고 `car_b`가 `Request`이고 `stop_btn_b`가 거짓이고 `start_press_b`가 없는 주기에 `resume_ok_b`이고 `clear_b`이면, 충전 제어기는 `session_b`를 `Charging`으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 사람이 다시 누르지 않아도 이어서 충전하되, 릴레이가 자주 붙었다 떨어졌다 하지 않게 한다.
- **검증:** 시험: car_a=0, home_limit_da=400, home_load_da=400으로 시작을 누르고 쉬던 중 home_load_da를 200으로 낮춘 주기를 1번째로 세면 99번째 주기까지 relay_b=0이고, 100번째 주기에 버튼 없이 relay_b=1, lamp_b=2, offer_b_da=min(cable_b_da, 200)이다. 충전 중 home_load_da를 400으로 올려 쉬게 하고 200으로 낮춰 잇기를 되풀이하면, 세 번째로 쉬기 시작한 주기로부터 2999주기째까지 relay_b=0이고 3000주기째에 relay_b=1이다. 두 대가 함께 쉬던 중 home_load_da를 340으로 낮춘 주기를 1번째로 세면 100번째 주기에 relay_b=1, relay_a=1, offer_b_da=30, offer_a_da=30이다
- **출처:** REQ-14, REQ-11, REQ-12, REQ-11-A1, REQ-8-A1, REQ-11-A3, REQ-8-A9, REQ-11-A11, REQ-11-A12, REQ-17-A1, REQ-17-A3, REQ-17-A5, REQ-17-A6, REQ-17-A4, REQ-14-A3, REQ-17-A12

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(session_b) == 'Paused' and car_b == 'Request' and not stop_btn_b and not start_press_b and resume_ok_b and clear_b` | `session_b == 'Charging'` | 증명됨 |

### CHG-131 쉬는 중 차가 요구를 멈춰도 요청 유지 (커넥터 B)

**While** 직전 `session_b`가 `Paused`이고 `car_b`가 `NotReady`이고 `stop_btn_b`가 거짓이고 `start_press_b`가 없는 동안, 충전 제어기는 `session_b`를 `Paused`로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 쉬는 동안 차가 준비 안 됨으로 바뀌어도 요청을 시간 제한 없이 유지한다.
- **검증:** 시험: car_a=0이고 1시간 안에 세 번째 쉼이 아닐 때, 쉬는 중 car_b가 2에서 1로 바뀌어 10000주기가 지나도 relay_b=0, lamp_b=4이다. 그동안 여유가 100주기 이상 이어졌으면 car_b가 다시 2가 된 주기에 버튼 없이 relay_b=1이다. 같은 조건에서 커넥터 A가 충전 중이면, car_b가 다시 2가 된 주기를 0번째로 세어 10번째 주기에 relay_b=1이고 offer_b_da와 offer_a_da가 같다
- **출처:** REQ-14, REQ-11-A3, REQ-8-A9, REQ-17-A5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(session_b) == 'Paused' and car_b == 'NotReady' and not stop_btn_b and not start_press_b` | `session_b == 'Paused'` | 증명됨 |

### CHG-133 여유가 이어진 시간 세기 (커넥터 B)

충전 제어기는 `resume_cnt_b`를 직전 `session_b`가 `Paused`이고 같은 주기에 `home_load_ok`이고 `enough`이면 직전 `resume_cnt_b`에 1을 더한 값(최대 100)으로, 아니면 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 여유가 잠깐 생긴 것인지 이어지는 것인지 가려낸다.
- **검증:** 시험: CHG-129, CHG-130, CHG-131의 시험으로 확인한다
- **출처:** REQ-14, REQ-11, REQ-11-A1, REQ-8-A1, REQ-8-A4, REQ-8-A9, REQ-17-A1, REQ-17-A6, REQ-14-A3, REQ-14-A6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `resume_cnt_b == (min(pre(resume_cnt_b) + cycle(1), cycle(100)) if pre(session_b) == 'Paused' and home_load_ok and enough else cycle(0))` | 증명됨 |

### CHG-135 쉬는 중 표시 (커넥터 B)

**While** 같은 주기의 `session_b`가 `Paused`인 동안, 충전 제어기는 `lamp_b`를 `LampWaiting`으로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 충전이 끝난 것이 아니라 여유를 기다리는 중임을 알린다. 센서 이상으로 쉬는 동안에도 같다.
- **검증:** 시험: 집 사정으로 쉬는 모든 주기에서 lamp_b=4이다
- **출처:** REQ-14, REQ-3-A2, REQ-8-A4, REQ-8-A6, REQ-8-A9, REQ-11-A12, REQ-14-A5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `session_b == 'Paused'` | `lamp_b == 'LampWaiting'` | 증명됨 |

### CHG-136 쉬는 중에 누른 시작은 취소 (커넥터 B)

**When** 직전 `session_b`가 `Paused`이고 `plugged_b`인 주기에 `start_press_b`가 생기면, 충전 제어기는 `session_b`를 `Idle`로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 쉬는 중에 시작을 새로 누르면 충전 요청을 취소한다. 여유가 돌아와도 저절로 시작하지 않는다.
- **검증:** 시험: car_a=0, home_limit_da=400, home_load_da=400으로 쉬던 중 시작을 놓았다가 누른 주기에 relay_b=0, lamp_b=1이고, home_load_da가 0이 되어 1000주기가 지나도 relay_b=0이다. 시작을 놓았다가 다시 누르면 relay_b=1이다. car_b=1에서도 취소된다
- **출처:** REQ-14, REQ-11-A4, REQ-11-A10, REQ-11-A11, REQ-11-A12, REQ-14-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(session_b) == 'Paused' and plugged_b and start_press_b` | `session_b == 'Idle'` | 증명됨 |

### CHG-140 가장 최근 쉼부터 지난 시간 (커넥터 B)

충전 제어기는 `rest_age1_b`를 같은 주기의 `car_b`가 `NoCar`이면 36001로, `home_rest_b`이면 0으로, 둘 다 아니면 직전 `rest_age1_b`에 1을 더한 값(최대 36001)으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 쉬기 시작한 때부터 5분이 지났는지와, 1시간 안에 몇 번 쉬었는지를 가려낸다.
- **검증:** 시험: CHG-130과 CHG-142의 시험과, 두 번 쉰 뒤 car_b가 한 주기 0이 되고 나서 다시 시작해 쉬면 여유가 100주기 이어지면 끝나는 것으로 확인한다
- **출처:** REQ-14, REQ-11-A1, REQ-11-A6, REQ-11-A8, REQ-8-A17, REQ-17-A7

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `rest_age1_b == (cycle(36001) if car_b == 'NoCar' else cycle(0) if home_rest_b else min(pre(rest_age1_b) + cycle(1), cycle(36001)))` | 증명됨 |

### CHG-141 두 번째로 최근 쉼부터 지난 시간 (커넥터 B)

충전 제어기는 `rest_age2_b`를 같은 주기의 `car_b`가 `NoCar`이면 36001로, `home_rest_b`이면 직전 `rest_age1_b`에 1을 더한 값(최대 36001)으로, 둘 다 아니면 직전 `rest_age2_b`에 1을 더한 값(최대 36001)으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 새로 쉬기 시작한 것이 1시간 안에 세 번째인지 가려낸다.
- **검증:** 시험: CHG-142의 시험으로 확인한다
- **출처:** REQ-14, REQ-11-A1, REQ-11-A6, REQ-11-A8, REQ-8-A17, REQ-17-A7

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `rest_age2_b == (cycle(36001) if car_b == 'NoCar' else min(pre(rest_age1_b) + cycle(1), cycle(36001)) if home_rest_b else min(pre(rest_age2_b) + cycle(1), cycle(36001)))` | 증명됨 |

### CHG-142 1시간 안에 세 번째 쉼 (커넥터 B)

충전 제어기는 `long_rest_b`를 같은 주기에 `home_rest_b`이면 직전 `rest_age2_b`에 1을 더한 값이 36000(1시간) 이하일 때 참으로, 그보다 크면 거짓으로 하고, `home_rest_b`가 아니면 같은 주기의 `session_b`가 `Paused`이고 직전 `long_rest_b`가 참일 때만 참으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 집에서 많이 써서 쉰 것이 1시간 안에 세 번째면 그때부터는 5분도 지나야 다시 붙인다.
- **검증:** 시험: car_a=0일 때, 첫 번째 쉼과 세 번째 쉼이 시작된 주기의 차이가 36000이면 세 번째 쉼은 여유가 있어도 3000주기를 채워야 끝나고, 36001이면 여유가 100주기 이어지면 끝난다
- **출처:** REQ-14, REQ-11-A1, REQ-11-A6, REQ-11-A7, REQ-11-A8, REQ-11-A11, REQ-11-A12, REQ-17-A7

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(long_rest_b, pre(rest_age2_b) + cycle(1) <= cycle(36000) if home_rest_b else (session_b == 'Paused' and pre(long_rest_b)))` | 증명됨 |

### CHG-143 상대에게 먼저 낮추라고 하고 1초를 기다림 (커넥터 B)

**When** `enter_b`이고 `clear_b`가 아니면, 충전 제어기는 `session_b`를 `Joining`으로 해야 한다

- **분류:** 안전 · 필수 · EARS 이벤트
- **근거:** 커넥터 A가 충전 중이면 A에 내주는 전류를 먼저 낮추고 1초 뒤에 B를 붙인다. 기다리는 동안 B에는 전기가 통하지 않는다.
- **검증:** 시험: home_limit_da=400, home_load_da=320, 두 케이블이 320이고 커넥터 A가 혼자 80으로 충전 중일 때 car_b=2에서 시작을 누른 주기를 0번째로 세면, 0~9번째 주기에 relay_b=0, offer_b_da=0, lamp_b=4, relay_a=1, offer_a_da=40이고, 10번째 주기에 relay_b=1, offer_b_da=40, offer_a_da=40이다. meas_a_da가 0이거나 80이어도 같다
- **출처:** REQ-14, REQ-15-A1, REQ-15-A2, REQ-17-A2, REQ-14-A2, REQ-11, REQ-12, REQ-17-A3, REQ-17-A4, REQ-17-A5, REQ-17-A6, REQ-15-A7, REQ-17-A11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `enter_b and not clear_b` | `session_b == 'Joining'` | 증명됨 |

### CHG-144 1초 뒤에 붙임 (커넥터 B)

**When** 직전 `session_b`가 `Joining`이고 `car_b`가 `Request`이고 `stop_btn_b`가 거짓이고 `power_ok_b`인 주기에 `clear_b`이면, 충전 제어기는 `session_b`를 `Charging`으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** A를 낮춘 지 1초가 되면 붙인다.
- **검증:** 시험: CHG-143의 시험으로 확인한다. 기다리는 중 stop_btn_a=1이 되면 그 주기에 relay_a=0, relay_b=1, offer_b_da=80이다
- **출처:** REQ-14, REQ-15-A1, REQ-15-A2, REQ-17-A2, REQ-14-A2, REQ-11, REQ-12, REQ-17-A4, REQ-17-A5, REQ-15-A7, REQ-17-A11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(session_b) == 'Joining' and car_b == 'Request' and not stop_btn_b and power_ok_b and clear_b` | `session_b == 'Charging'` | 증명됨 |

### CHG-145 1초를 기다리다 집 사정이 안 됨 (커넥터 B)

**If** 직전 `session_b`가 `Joining`이고 `car_b`가 `Request`이고 `stop_btn_b`가 거짓인 주기에 `power_ok_b`가 아니면, 충전 제어기는 `session_b`를 `Paused`로 해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 그사이 남는 전류가 6A보다 작아지면 새로 시작할 때와 같이 쉰다.
- **검증:** 시험: CHG-143의 시험에서 기다리는 중 home_load_da가 341이 되면 그 주기에 relay_b=0, relay_a=0, lamp_b=4, lamp_a=4이다
- **출처:** REQ-14, REQ-8, REQ-11, REQ-12

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(session_b) == 'Joining' and car_b == 'Request' and not stop_btn_b and not power_ok_b` | `session_b == 'Paused'` | 증명됨 |

### CHG-146 1초를 기다리다 차가 준비 안 됨으로 바뀜 (커넥터 B)

**While** 직전 `session_b`가 `Joining`이고 `car_b`가 `NotReady`이고 `stop_btn_b`가 거짓이고 `start_press_b`가 없는 동안, 충전 제어기는 `session_b`를 `Paused`로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 차가 아니라 전류를 기다리던 중이므로, 전류 여유를 기다리며 쉬는 중에 차가 준비 안 됨으로 바뀐 때와 같이 요청을 시간 제한 없이 유지한다.
- **검증:** 시험: CHG-143의 시험에서 기다리는 중 car_b가 1이 되면 relay_b=0, lamp_b=4이고, 10000주기가 지나도 lamp_b=4이다
- **출처:** REQ-14, REQ-11-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(session_b) == 'Joining' and car_b == 'NotReady' and not stop_btn_b and not start_press_b` | `session_b == 'Paused'` | 증명됨 |

### CHG-147 1초를 기다리는 중 표시 (커넥터 B)

**While** 같은 주기의 `session_b`가 `Joining`인 동안, 충전 제어기는 `lamp_b`를 `LampWaiting`으로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 시작은 받았고 곧 충전한다는 것을 알린다.
- **검증:** 시험: CHG-143의 시험으로 확인한다
- **출처:** REQ-14, REQ-3-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `session_b == 'Joining'` | `lamp_b == 'LampWaiting'` | 증명됨 |

### CHG-148 붙기 전에 기다린 시간 세기 (커넥터 B)

충전 제어기는 `join_cnt_b`를 직전 `session_b`가 `Joining`이면 직전 `join_cnt_b`에 1을 더한 값(최대 10)으로, 아니면 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 커넥터 A를 낮춘 지 1초(10주기)가 되었는지 가려낸다.
- **검증:** 시험: CHG-143의 시험으로 확인한다
- **출처:** REQ-14, REQ-15-A1, REQ-15-A2, REQ-17-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `join_cnt_b == (min(pre(join_cnt_b) + cycle(1), cycle(10)) if pre(session_b) == 'Joining' else cycle(0))` | 증명됨 |

## 증명된 성질

| ID | 성질 | 식 | 판정 |
|---|---|---|---|
| CHG-P101 | 전기를 요구하는 차가 커넥터 B에 꽂혀 있지 않으면 B에 전기가 통하지 않고 전류를 주겠다고 알리지도 않는다 | `implies(car_b != 'Request', not relay_b and offer_b_da == dA(0))` | 증명됨 (1단계 귀납) |
| CHG-P102 | 커넥터 B에서 전기는 직전에 이미 충전 중이나 기다리는 중으로 표시하고 있었거나, 정지가 눌리지 않은 채 시작 버튼이 눌려 있고 직전 주기에는 시작이 눌리지 않았거나 정지가 눌려 있던 때에만 통한다 | `implies(relay_b, pre(lamp_b) in {'LampCharging', 'LampWaiting'} or (start_btn_b and not stop_btn_b and (not pre(start_btn_b) or pre(stop_btn_b))))` | 증명됨 (2단계 귀납) |
| CHG-P103 | 커넥터 B에서 완료 표시는 차가 다 찬 동안에만, 그리고 그동안 늘 켜져 있고 그동안 전기가 통하지 않는다 | `iff(lamp_b == 'LampDone', car_b == 'Full') and implies(car_b == 'Full', not relay_b)` | 증명됨 (1단계 귀납) |
| CHG-P104 | 커넥터 B에서 정지 버튼이 눌린 주기에는 다른 입력과 관계없이 전기가 통하지 않고 전류를 주겠다고 알리지도 않는다 | `implies(stop_btn_b, not relay_b and offer_b_da == dA(0))` | 증명됨 (1단계 귀납) |
| CHG-P105 | 커넥터 B에서 직전에 전기가 끊겨 있고 기다리는 중 표시도 아니었으면, 시작 버튼이 눌려 있지 않거나 직전 주기부터 정지 없이 계속 눌려 있기만 한 때에는 전기가 통하지 않는다 | `implies(not pre(relay_b) and pre(lamp_b) != 'LampWaiting' and (not start_btn_b or (pre(start_btn_b) and not pre(stop_btn_b))), not relay_b)` | 증명됨 (2단계 귀납) |
| CHG-P106 | 커넥터 B에서 차에 알려 주는 전류는 언제나 케이블이 버티는 값 이하이고, 내준 전류보다 1.0A 넘게 더 쓰는 상태가 50주기를 넘겨 이어진 주기에는 전기가 끊겨 있다 | `offer_b_da <= cable_b_da and implies(over_cnt_b > cycle(50), not relay_b)` | 증명됨 (1단계 귀납) |
| CHG-P107 | 커넥터 B에서 전기가 통하는 동안 알려 주는 전류는 다음 두 경우가 아니면 6A 이상이다. 첫째, 커넥터 A도 충전 중이거나 붙기 전 1초를 기다리는 중이고 집 한도(10.0A보다 작게 들어오면 20.0A)에서 마지막 정상값을 뺀 값이 12A보다 작으며, 알려 주는 전류가 그 절반(0.1A 아래 버림) 이상이다. 둘째, 직전에 충전 중인 커넥터가 있었고 그때 내준 전류보다 0.1A 이상 올라가는 중이다. 전기가 통하지 않으면 0이다 | `(offer_b_da == dA(0) if not relay_b else (offer_b_da >= dA(60) or (session_a in {'Charging', 'Joining'} and (dA(200) if home_limit_da < dA(100) else home_limit_da) - home_last_da < dA(120) and offer_b_da >= ((dA(200) if home_limit_da < dA(100) else home_limit_da) - home_last_da) // 2) or ((pre(relay_b) or pre(relay_a)) and offer_b_da >= max(pre(offer_b_da), pre(offer_a_da)) + dA(1))))` | 증명됨 (2단계 귀납) |
| CHG-P108 | 커넥터 B에서 기다린 시간이 600주기를 넘은 주기에는 전기가 통하지 않고 기다리는 중 표시도 아니다 | `implies(wait_cnt_b > cycle(600), not relay_b and lamp_b != 'LampWaiting')` | 증명됨 (1단계 귀납) |
| CHG-P110 | 커넥터 B에 전기가 통하는 동안 B에 알려 주는 전류는 다음 중 하나이다. B의 케이블이 버티는 값과 같다. A가 함께 전류를 나눠 쓰는 중(충전 중이거나 붙기 전 1초를 기다리는 중)이고 A의 케이블이 버티는 값과 같다. 나눠 쓰는 커넥터 수를 곱하고 집의 다른 전류(마지막 정상값)를 더하면 집 한도(10.0A보다 작게 들어오면 20.0A)와 같거나 그보다 0.1A 작다. 직전에 충전 중인 커넥터가 있었고 그때 내준 전류보다 0.1A 이상 크다 | `implies(relay_b, offer_b_da == cable_b_da or (session_a in {'Charging', 'Joining'} and offer_b_da == cable_a_da) or ((2 * offer_b_da if session_a in {'Charging', 'Joining'} else offer_b_da) + home_last_da >= (dA(200) if home_limit_da < dA(100) else home_limit_da) - (dA(1) if session_a in {'Charging', 'Joining'} else dA(0))) or ((pre(relay_b) or pre(relay_a)) and offer_b_da >= max(pre(offer_b_da), pre(offer_a_da)) + dA(1)))` | 증명됨 (2단계 귀납) |
| CHG-P111 | 커넥터 B에서 직전에 전기가 통했고 차가 계속 요구하고 정지가 눌리지 않았고, 지난 600주기 안에 정상인 집 전류 측정값이 있었고, 한도(10.0A보다 작게 들어오면 20.0A)에서 그 마지막 정상값을 뺀 값이 6A 이상이면, 과전류가 50주기를 넘긴 때가 아닌 한 전기가 계속 통한다 | `implies(pre(relay_b) and car_b == 'Request' and not stop_btn_b and home_bad_cnt <= cycle(600) and (dA(200) if home_limit_da < dA(100) else home_limit_da) - home_last_da >= dA(60) and over_cnt_b <= cycle(50), relay_b)` | 증명됨 (2단계 귀납) |
| CHG-P112 | B가 기다리는 중 표시였고 차가 꽂혀 있고 다 차지 않았고 정지가 눌리지 않았고 시작 신호가 없고 차를 기다린 시간이 600주기를 넘지 않았으면, 전기가 통하거나 계속 기다리는 중 표시이다. 그 가운데 차가 요구하고, 쉬는 동안 여유가 100주기 이어졌고, 가장 최근에 집 사정으로 쉬기 시작한 때부터 3000주기 이상 지난 주기에는 전기가 통하거나 붙기 전 1초를 기다리는 중이다. 붙기 전에 기다린 시간이 10주기가 되고 차가 요구하고 집에 남는 전류가 6A 이상이고 지난 600주기 안에 정상인 집 전류 측정값이 있었으면 전기가 통한다 | `implies(pre(lamp_b) == 'LampWaiting' and plugged_b and not stop_btn_b and not start_press_b and wait_cnt_b <= cycle(600), (relay_b or lamp_b == 'LampWaiting') and implies(car_b == 'Request' and resume_cnt_b >= cycle(100) and pre(rest_age1_b) + cycle(1) >= cycle(3000), relay_b or session_b == 'Joining') and implies(car_b == 'Request' and join_cnt_b >= cycle(10) and home_room_da >= dA(60) and home_bad_cnt <= cycle(600), relay_b))` | 증명됨 (2단계 귀납) |
| CHG-P114 | B에 전기가 통하는데 A의 차가 충전을 요구하면서 기다리는 중 표시이면 다음 중 하나이다. A가 붙기 전 1초(10주기)를 아직 채우지 않았다. A가 쉬는 중이고 여유가 100주기 이어지지 않았거나, 1시간 안에 세 번째 쉼이라 3000주기를 아직 채우지 않았다. A가 과전류로 끊긴 바로 그 주기이다 | `implies(relay_b and car_a == 'Request' and lamp_a == 'LampWaiting', (session_a == 'Joining' and join_cnt_a < cycle(10)) or (session_a == 'Paused' and (resume_cnt_a < cycle(100) or (pre(long_rest_a) and pre(rest_age1_a) + cycle(1) < cycle(3000)))) or over_cnt_a > cycle(50))` | 증명됨 (1단계 귀납) |
| CHG-P115 | A에 전기가 통하는 중에 B가 새로 붙는 것은 B가 붙기 전에 10주기를 기다린 뒤뿐이고, B가 기다리는 동안 A에 알려 주는 전류의 두 배와 집의 다른 전류(마지막 정상값)를 더한 값은 집 한도(10.0A보다 작게 들어오면 20.0A) 이하이다 | `implies(pre(relay_a) and relay_a and not pre(relay_b) and relay_b, join_cnt_b >= cycle(10)) and implies(session_b == 'Joining' and relay_a, 2 * offer_a_da + home_last_da <= (dA(200) if home_limit_da < dA(100) else home_limit_da))` | 증명됨 (2단계 귀납) |

## 상황 예

사람이 보지 않고 자동 보관한 상황 54개는 `situations/CHG-B.yaml`에 있습니다. 결과가 바뀌면 빌드가 알려 줍니다.

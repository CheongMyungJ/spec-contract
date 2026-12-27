<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# CHG-A 커넥터 A 충전 제어

커넥터 A의 시작, 완료, 정지, 알리는 전류, 집 전류가 모자랄 때의 쉼, 다른 커넥터 때문에 기다리는 차례, 예약, 표시를 정한다. 두 커넥터가 전류를 나누는 방법, 계산 순서, controller.h와의 대응, 제어기 밖에서 보장한다고 본 것, 다루지 않는 것은 CHG-AB에 있다. 커넥터 B는 CHG-B가 똑같이 정한다.
한 단계는 `ctrl_step` 한 번(100ms)이다. "직전"은 바로 전 호출이 끝났을 때의 저장값이고, 첫 호출에서는 `ctrl_init`이 정한 초기값이다.
카드: 등록된 카드가 커넥터 A에 인증되어 있어야(`user_a`가 0이 아님) 충전이 시작된다. 카드가 어느 커넥터 것이 되는지, 언제 지워지는지는 CHG-070이, 카드 리더는 CHG-AB가 정한다. 잠금은 CHG-068, 주인이 카드를 다시 대서 멈추는 것은 CHG-067이 정한다.
합격 기준을 읽는 법: 카드를 따로 적지 않은 시험은 시험하는 커넥터에 카드가 이미 인증되어 있고(`user_a`가 1~50) 시험하는 동안 리더에 카드가 없는(`card_id`=0) 상태에서 한다. 차를 뽑았다가 꽂으면 인증이 지워지므로 카드를 다시 대고 이어 간다. 충전 중인 커넥터를 정지로 끊는 시험은 그 커넥터의 주인 카드를 시작할 때부터 계속 댄 채 정지를 누른다. 한 번이라도 충전한 커넥터는 주인이 카드를 다시 댈 때까지 잠겨 있고, 잠긴 채 `session_a`가 `Idle`이면 `lamp_a`는 1이 아니라 4이다(CHG-069).

상태: active · 요구사항 62개 · 계약이 있는 요구사항 62개

## 요구사항

### CHG-001 시작 신호로 충전 시작 (커넥터 A)

**When** 직전 `session_a`가 `Paused`가 아니고 `power_ok_a`이고 `clear_a`이고 `overcut_a`가 아닌 주기에 `car_a`가 `Request`이고 `start_sig_a`가 생기면, 충전 제어기는 `session_a`를 `Charging`으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 차를 꽂고 등록된 카드를 대고 시작 버튼을 누르면 충전한다. 시작 버튼만으로는 충전하지 않는다. 시작을 누른 채 정지를 떼도 그 순간 다시 충전한다.
- **검증:** 시험: home_limit_da=1000, home_load_da=0, car_b=0, car_a=2에서 start_btn_a를 0에서 1로 바꾼 주기에 relay_a=1, lamp_a=2이다. start_btn_a=1, stop_btn_a=1에서 stop_btn_a만 0이 된 주기에도 같다. 커넥터 B가 1시간 안에 세 번째 쉼으로 쉬는 중이어도 남는 전류가 6A 이상이면 시작을 누른 주기에 relay_a=1이다. sched_on_a=1, sched_start_a_min=1380, sched_end_a_min=420이고 차를 꽂은 채(car_a=2) clock_min이 1379에서 1380이 되면 버튼 없이 그 주기에 relay_a=1이다. user_a=0이고 카드를 대지 않으면 시작을 눌러도, 예약 시작 시각이 되어도 relay_a=0이다. 전원을 켜고 car_a=2, car_b=0에서 card_id=5를 0.5초 댔다 떼고 시작을 누르면 그 주기에 relay_a=1, user_a=5, lock_a=1이다. card_id=99를 대고 시작을 누르면 relay_a=0이다. sched_on_a=1, sched_start_a_min=1380, sched_end_a_min=420, clock_min=720에서 카드를 대고 시작을 눌러 둔 뒤 sched_on_a가 0이 되면 버튼 없이 그 주기에 relay_a=1이고, 카드를 안 댄 차이면 relay_a=0이다
- **출처:** REQ-31-A4, REQ-31-A2, REQ-25-A5, REQ-31-A3, REQ-28-A3, REQ-25-A8, REQ-25, REQ-25-A2, REQ-25-A4, REQ-26-A1, REQ-19-A12, REQ-19-A13, REQ-19-A10, REQ-19-A11, REQ-19-A5, REQ-19-A6, REQ-19, REQ-17-A4, REQ-2, REQ-2-A6, REQ-4-A1, REQ-5-A5, REQ-2-A5, REQ-4-A4, REQ-5-A1, REQ-4-A5, REQ-12, REQ-8-A10

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(session_a) != 'Paused' and start_sig_a and car_a == 'Request' and power_ok_a and clear_a and not overcut_a` | `session_a == 'Charging'` | 증명됨 |

### CHG-002 차가 준비되지 않았을 때 시작을 기억 (커넥터 A)

**When** 직전 `session_a`가 `Paused`가 아니고, `car_a`가 `NotReady`이거나 `car_a`가 `Request`이고 `overcut_a`인 주기에 `start_sig_a`가 생기면, 충전 제어기는 `session_a`를 `Waiting`으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 버튼을 누른 사람이 60초 안에 차가 준비되면 다시 누르지 않아도 되게 한다.
- **검증:** 시험: car_a=1에서 시작을 누르면 relay_a=0, offer_a_da=0, lamp_a=4이다. 과전류 51번째 주기에 시작을 새로 눌러도 그 주기는 relay_a=0, lamp_a=4이다
- **출처:** REQ-25, REQ-19-A10, REQ-19, REQ-2, REQ-2-A3, REQ-2-A6, REQ-2-A7, REQ-11-A10, REQ-8-A17

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(session_a) != 'Paused' and start_sig_a and (car_a == 'NotReady' or (car_a == 'Request' and overcut_a))` | `session_a == 'Waiting'` | 증명됨 |

### CHG-003 기다리던 차의 충전 시작 (커넥터 A)

**When** 직전 `session_a`가 `Waiting`이고 `off_a`가 거짓이고 `wait_over_a`가 아니고 `power_ok_a`이고 `clear_a`인 주기에 `car_a`가 `Request`이면, 충전 제어기는 `session_a`를 `Charging`으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 시작을 누른 지 60초 안에 차가 준비되면 충전한다.
- **검증:** 시험: home_limit_da=1000, home_load_da=0, car_b=0으로 car_a=1에서 시작을 누른 주기로부터 600주기째에 car_a가 2가 되면 relay_a=1이고, 601주기째이면 relay_a=0이다
- **출처:** REQ-19-A10, REQ-19, REQ-2-A3, REQ-2-A6, REQ-2-A8, REQ-12, REQ-8-A10, REQ-8-A17

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(session_a) == 'Waiting' and car_a == 'Request' and not off_a and not wait_over_a and power_ok_a and clear_a` | `session_a == 'Charging'` | 증명됨 |

### CHG-004 60초 동안 기다림 (커넥터 A)

**While** 직전 `session_a`가 `Waiting`이고 `car_a`가 `NotReady`이고 `off_a`가 거짓이고 `wait_over_a`가 아닌 동안, 충전 제어기는 `session_a`를 `Waiting`으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 누른 시작을 60초 동안 기억한다.
- **검증:** 시험: car_a=1에서 시작을 누른 주기로부터 600주기째까지 lamp_a=4이다. 예약 시간 안에 car_a=1이면 버튼 없이 lamp_a=4이고, 10000주기 뒤 car_a=2가 된 주기에 relay_a=1이다
- **출처:** REQ-19-A10, REQ-19, REQ-2-A3, REQ-2-A6, REQ-2-A7, REQ-2-A8

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(session_a) == 'Waiting' and car_a == 'NotReady' and not off_a and not wait_over_a` | `session_a == 'Waiting'` | 증명됨 |

### CHG-005 다 찬 차의 완료 처리 (커넥터 A)

**While** `car_a`가 `Full`인 동안, 충전 제어기는 `session_a`를 `Done`으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 차가 다 찼다고 하면 전기를 끊고 완료를 알린다.
- **검증:** 시험: car_a가 3이 된 주기에 버튼과 이전 상태에 관계없이 relay_a=0, offer_a_da=0, lamp_a=3이다
- **출처:** REQ-29-A1, REQ-3, REQ-3-A1, REQ-3-A2, REQ-4-A4, REQ-3-A3, REQ-2-A7, REQ-2-A8, REQ-11-A11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `car_a == 'Full'` | `session_a == 'Done'` | 증명됨 |

### CHG-006 정지 버튼 (커넥터 A)

**While** `plugged_a`이고 `stop_a`인 동안, 충전 제어기는 `session_a`를 `Idle`로 해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 충전 중에는 시작한 카드의 주인만, 그 밖에는 누구나 정지 버튼으로 같은 주기에 멈출 수 있다. 시작과 함께 눌려도 듣는 정지가 이긴다.
- **검증:** 시험: user_a=5로 충전 중 card_id=0, 6, 99에서 stop_btn_a=1이 100주기 이어져도 relay_a=1, lamp_a=2이다. card_id=5를 시작할 때부터 계속 댄 채 stop_btn_a=1이 된 첫 주기에 relay_a=0, offer_a_da=0, lamp_a=4, lock_a=1이고, 시작이 눌려 있지 않으면 정지를 놓은 뒤에도 시작 신호 전까지 relay_a=0이다. 한 번도 충전하지 않고 전류를 기다리며 쉬는 중에는 card_id=0에서 stop_btn_a=1이 된 주기에 lamp_a=1이고 여유가 돌아와도 시작 신호 전까지 relay_a=0이다
- **출처:** REQ-28-A3, REQ-25-A8, REQ-31, REQ-31-A1, REQ-28-A1, REQ-30, REQ-27-A1, REQ-28-A2, REQ-31-A2, REQ-19-A11, REQ-19-A4, REQ-19-A5, REQ-4, REQ-4-A1, REQ-2-A6, REQ-4-A4, REQ-2-A8, REQ-14-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `plugged_a and stop_a` | `session_a == 'Idle'` | 증명됨 |

### CHG-007 차를 뽑으면 끝남 (커넥터 A)

**While** `car_a`가 `NoCar`인 동안, 충전 제어기는 `session_a`를 `Idle`로 해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 빈 커넥터에 전기가 통하지 않게 하고, 다음 차가 앞 사람의 시작이나 완료 표시를 물려받지 않게 한다.
- **검증:** 시험: 충전 중 car_a가 0이 된 주기에 relay_a=0, offer_a_da=0, lamp_a=0이고, 다시 car_a=2가 되어도 시작 신호 전까지 relay_a=0이다
- **출처:** REQ-27-A2, REQ-2, REQ-2-A4, REQ-4-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `car_a == 'NoCar'` | `session_a == 'Idle'` | 증명됨 |

### CHG-008 과전류 차단 (커넥터 A)

**If** `car_a`가 `Request`이고 `overcut_a`이고 `start_sig_a`가 없으면, 충전 제어기는 `session_a`를 `Idle`로 해야 한다

- **분류:** 안전 · 필수 · EARS 이상 상황
- **근거:** 차가 내준 전류를 무시하고 더 쓰면 케이블이 과열되거나 집 차단기가 떨어질 수 있다. 끊은 뒤에는 저절로 잇지 않고 시작 신호가 있어야 다시 충전한다.
- **검증:** 시험: car_b=0, home_limit_da=1000, home_load_da=0, cable_a_da=160으로 충전 중 meas_a_da=171이 이어지면 51번째 주기에 relay_a=0, lamp_a=4이고, 50번째 주기까지는 relay_a=1이다. 170은 계속 이어져도, 집 전체 전류가 한도를 넘더라도 끊기지 않는다. car_b=0, cable_a_da=320, home_limit_da=400, meas_a_da=320으로 충전 중 home_load_da가 80에서 200으로 바뀌면 그 주기에 offer_a_da=200이고, 바뀐 주기를 1번째로 세어 51번째 주기까지 relay_a=1, 52번째 주기에 relay_a=0, lamp_a=4이며(측정 전류를 직전 주기에 내준 전류와 비교하므로 2번째 주기부터 과전류로 센다), meas_a_da가 0이 되어도 시작 신호 전까지 relay_a=0이다. 두 대가 두 케이블 320, home_limit_da=400, home_load_da=0에서 200씩 충전하며 meas_a_da=meas_b_da=200이던 중 meas_a_da가 250이 되면 그 주기에 relay_a=0, lamp_a=4이고, relay_b=1이며 offer_b_da는 200보다 낮아지지 않는다
- **출처:** REQ-29-A2, REQ-8-A24, REQ-19-A11, REQ-8-A20, REQ-19-A3, REQ-8-A21, REQ-8-A22, REQ-8-A23, REQ-5, REQ-5-A1, REQ-5-A2, REQ-5-A4, REQ-5-A7, REQ-4-A4, REQ-5-A8, REQ-8-A4, REQ-8, REQ-8-A11, REQ-8-A12, REQ-11-A5, REQ-8-A15, REQ-8-A18, REQ-8-A19, REQ-15-A3, REQ-17-A9

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `car_a == 'Request' and overcut_a and not start_sig_a` | `session_a == 'Idle'` | 증명됨 |

### CHG-009 시작 신호가 없으면 쉬는 상태 (커넥터 A)

**While** 직전 `session_a`가 `Idle`이거나 `Done`이고 `plugged_a`이고 `start_sig_a`가 없는 동안, 충전 제어기는 `session_a`를 `Idle`로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 시작 신호 없이 충전하지 않는다. 완료된 차가 다시 요구해도 저절로 충전하지 않고, 완료 표시는 차가 다 찬 동안만 한다.
- **검증:** 시험: 충전한 적 없는 car_a=2에서 시작을 누르지 않으면 relay_a=0, lamp_a=1이 유지된다. 충전하다 다 찬 차의 car_a가 3에서 2나 1로 바뀐 주기에 relay_a=0이고, 잠겨 있으면 lamp_a=4, 주인이 카드를 대서 풀린 뒤이면 lamp_a=1이다. ctrl_init 뒤에는 예약 시간 안이라도 카드를 대기 전까지 relay_a=0이다
- **출처:** REQ-25, REQ-2, REQ-2-A2, REQ-3-A1, REQ-2-A6, REQ-4-A1, REQ-2-A1, REQ-2-A3, REQ-2-A4, REQ-4-A4, REQ-5-A1, REQ-2-A7, REQ-2-A8, REQ-8-A4, REQ-11-A4, REQ-8-A11, REQ-11-A5, REQ-15-A3, REQ-17-A9, REQ-17-A10

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(session_a) in {'Idle', 'Done'} and plugged_a and not start_sig_a` | `session_a == 'Idle'` | 증명됨 |

### CHG-010 충전 중에만 릴레이 붙임 (커넥터 A)

충전 제어기는 `relay_a`를 같은 주기의 `session_a`가 `Charging`이면 참으로, 아니면 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상시
- **근거:** 시작하면 전기가 통하고 완료, 정지, 뽑힘에서는 같은 주기에 끊긴다.
- **검증:** 시험: 쉬는 중과 1초를 기다리는 중을 포함한 모든 주기에서 lamp_a=2일 때만 relay_a=1이다
- **출처:** REQ-20, REQ-17-A13, REQ-2, REQ-3, REQ-4, REQ-11, REQ-2-A1, REQ-2-A4, REQ-2-A5, REQ-4-A4, REQ-2-A6, REQ-2-A7, REQ-2-A8, REQ-8-A9, REQ-8-A17

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(relay_a, session_a == 'Charging')` | 증명됨 |

### CHG-011 차에 알려 주는 전류 (커넥터 A)

충전 제어기는 `offer_a_da`를 같은 주기의 `session_a`가 `Charging`이면 같은 주기의 `cable_use_a_da`와 `home_share_da` 중 작은 값으로, 아니면 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 케이블과 집 한도가 허락하는 만큼 다 써서 가장 빨리 충전하고, 집에서 다른 것을 많이 쓰면 그만큼 줄인다. 두 대가 함께 충전하면 둘 중 작은 케이블에 맞춘다. 충전 중이 아니면 전류를 주지 않는다.
- **검증:** 시험: home_limit_da=1000, home_load_da=0, car_b=0에서 cable_a_da=60, 160, 320으로 충전하면 offer_a_da가 각각 60, 160, 320이다. cable_a_da=320, home_limit_da=400으로 충전하면서 home_load_da를 50, 100, 340으로 바꾸면 바꾼 주기에 offer_a_da가 각각 320, 300, 60이다. 커넥터 B가 충전 중이 아닐 때 시작하거나 쉬다가 이어서 한 첫 주기에는 1.0A씩 올리지 않고 바로 남는 만큼 알린다. 충전 중 cable_a_da가 바뀌면 같은 주기에 따라 바뀌며, 충전 중이 아니면 0이다. 커넥터 B도 충전 중이고 cable_a_da=320, cable_b_da=160, home_limit_da=600, home_load_da=0이면 offer_a_da와 offer_b_da가 모두 160이다
- **출처:** REQ-17-A15, REQ-19-A11, REQ-19-A8, REQ-17-A14, REQ-17-A13, REQ-8-A20, REQ-5, REQ-5-A3, REQ-2-A6, REQ-3-A2, REQ-8, REQ-9, REQ-10, REQ-8-A4, REQ-8-A9, REQ-8-A10, REQ-11-A11, REQ-11-A12, REQ-12, REQ-8-A18, REQ-8-A17, REQ-15, REQ-16, REQ-16-A1, REQ-15-A1, REQ-15-A2, REQ-17-A1, REQ-17-A2, REQ-17-A12, REQ-17-A11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `offer_a_da == (min(cable_use_a_da, home_share_da) if session_a == 'Charging' else dA(0))` | 증명됨 |

### CHG-012 케이블 한계 (커넥터 A)

충전 제어기는 `offer_a_da`를 같은 주기의 `cable_a_da`보다 크게 하지 않아야 한다

- **분류:** 안전 · 필수 · EARS 상시
- **근거:** 케이블이 과열되지 않게 한다. 나중에 전류 계산이 바뀌어도 지켜야 하는 한계이다.
- **검증:** 시험: 모든 주기에서 offer_a_da <= cable_a_da이다
- **출처:** REQ-5, REQ-4-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `offer_a_da <= cable_a_da` | 증명됨 |

### CHG-013 충전 중 최소 전류 (커넥터 A)

**While** `relay_a`가 참인 동안, 충전 제어기는 `offer_a_da`를, `keep_any`이면 60(6.0A)과 `share_max_da`와 `share_base_da`에 1(0.1A)을 더한 값 가운데 가장 작은 값 이상으로, 아니면 60과 `share_max_da` 중 작은 값 이상으로 해야 한다

- **분류:** 제약 · 필수 · EARS 상태
- **근거:** 차들은 6A 밑으로는 제대로 충전하지 못하므로 6A보다 낮게 주지 않는다. 두 대가 나눠 쓰는데 집에 남는 전류가 6A 이상 12A 미만일 때만, 둘 다 세우지 않으려고 절반씩 6A보다 낮게 준다. 그렇게 낮아진 전류를 1초에 1.0A씩 올리는 동안에도 6A보다 낮을 수 있다. 나중에 전류 계산이 바뀌어도 지켜야 하는 한계이다.
- **검증:** 시험: relay_a=1인 모든 주기에서, 커넥터 B가 충전 중이거나 1초를 기다리는 중이고 남는 전류가 120보다 작으면 offer_a_da는 남는 전류의 절반(0.1A 아래 버림)이거나 직전보다 1 커지는 중이다. 6A보다 낮아진 전류가 다시 오르는 동안에는 매 주기 1씩 커지고, 60에 이른 뒤에는 나눈 몫이 60보다 작아지지 않는 한 60보다 낮아지지 않는다
- **출처:** REQ-6, REQ-4-A4, REQ-17-A1, REQ-17-A2, REQ-15-A5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `relay_a` | `offer_a_da >= (min(dA(60), min(share_max_da, share_base_da + dA(1))) if keep_any else min(dA(60), share_max_da))` | 증명됨 |

### CHG-014 완료 표시 (커넥터 A)

**While** 같은 주기의 `session_a`가 `Done`인 동안, 충전 제어기는 `lamp_a`를 `LampDone`으로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 사용자가 충전이 끝났음을 안다.
- **검증:** 시험: car_a=3이 된 주기부터, lock_a가 1이든 0이든 lamp_a=3이다
- **출처:** REQ-25-A8, REQ-29-A1, REQ-3, REQ-3-A1, REQ-3-A2, REQ-4-A4, REQ-3-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `session_a == 'Done'` | `lamp_a == 'LampDone'` | 증명됨 |

### CHG-015 충전 중 표시 (커넥터 A)

**While** 같은 주기의 `session_a`가 `Charging`인 동안, 충전 제어기는 `lamp_a`를 `LampCharging`으로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 전기가 통하고 있음을 알린다.
- **검증:** 시험: relay_a=1인 모든 주기에서 lamp_a=2이다
- **출처:** REQ-29, REQ-3-A2, REQ-2-A6, REQ-8-A18

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `session_a == 'Charging'` | `lamp_a == 'LampCharging'` | 증명됨 |

### CHG-016 기다림 표시 (커넥터 A)

**While** 같은 주기의 `session_a`가 `Waiting`인 동안, 충전 제어기는 `lamp_a`를 `LampWaiting`으로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 시작은 받았고 차를 기다린다는 것을 알린다.
- **검증:** 시험: car_a=1에서 시작을 누른 주기부터 lamp_a=4이다
- **출처:** REQ-3-A2, REQ-2-A6, REQ-2-A7

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `session_a == 'Waiting'` | `lamp_a == 'LampWaiting'` | 증명됨 |

### CHG-017 꽂힘 표시 (커넥터 A)

**While** 같은 주기의 `session_a`가 `Idle`이고 `car_a`가 `NoCar`가 아니고 `lock_a`가 거짓이고, `sched_wait_a`이면서 `booked_a`인 것은 아닌 동안, 충전 제어기는 `lamp_a`를 `LampPlugged`로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 꽂혔지만 충전 중이 아니고, 잠겨 있지 않아 빼도 됨을 알린다.
- **검증:** 시험: lock_a=0일 때, 시작 전, 기다리는 중의 정지 뒤, 60초 만료 뒤, 완료된 차가 다시 요구할 때, 충전 뒤 주인이 카드를 대서 푼 뒤에 car_a가 1 또는 2이면 lamp_a=1이다. sched_on_a=1이고 예약 시간 밖이어도 카드를 안 댄 차와 카드만 대고 시작을 안 누른 차는 lamp_a=1이다
- **출처:** REQ-31-A4, REQ-28-A4, REQ-29-A4, REQ-25-A8, REQ-29, REQ-25-A2, REQ-19-A10, REQ-19-A11, REQ-19, REQ-3-A2, REQ-3-A1, REQ-2-A6, REQ-5-A7, REQ-2-A7, REQ-11-A12, REQ-8-A18, REQ-17-A10

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `session_a == 'Idle' and car_a != 'NoCar' and not lock_a and not (sched_wait_a and booked_a)` | `lamp_a == 'LampPlugged'` | 증명됨 |

### CHG-018 차 없음 표시 (커넥터 A)

**While** `car_a`가 `NoCar`인 동안, 충전 제어기는 `lamp_a`를 `LampOff`로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 비어 있는 커넥터임을 알린다.
- **검증:** 시험: car_a=0인 모든 주기에서 lamp_a=0이다
- **출처:** REQ-27-A2, REQ-3-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `car_a == 'NoCar'` | `lamp_a == 'LampOff'` | 증명됨 |

### CHG-019 시작 요청 저장 (커넥터 A)

충전 제어기는 `start_seen_a`를 같은 주기에 `start_ask_a`이면 참으로, 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 시작 신호가 생긴 순간을 가려낸다. 정지가 듣는 동안은 거짓으로 저장하므로 시작을 누른 채 정지를 떼면 시작 신호가 된다.
- **검증:** 시험: car_b=0, 남는 전류가 60 이상, car_a=2에서 stop_btn_a=1, start_btn_a=1이다가 stop_btn_a만 0이 된 주기에 relay_a=1이다. ctrl_init 직후 첫 주기부터 start_btn_a=1, stop_btn_a=0이면 시작을 놓았다가 다시 누르거나 정지를 눌렀다 떼기 전까지 relay_a=0이다. car_a=0에서 누른 채 차를 꽂아도 relay_a=0이다
- **출처:** REQ-25-A5, REQ-2, REQ-2-A2, REQ-4-A1, REQ-2-A4, REQ-2-A7, REQ-4-A5, REQ-8-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(start_seen_a, start_ask_a)` | 증명됨 |

### CHG-020 과전류 지속 시간 세기 (커넥터 A)

충전 제어기는 `over_cnt_a`를 같은 주기에 `burst_a`이면 51로, `burst_a`가 아니고 직전 `session_a`가 `Charging`이고 같은 주기에 `over_a`이면 직전 `over_cnt_a`에 1을 더한 값(최대 51)으로, 아니면 0으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상시
- **근거:** 내준 전류보다 1.0A 넘게 쓰는 상태가 5초 넘게 이어졌는지 가려낸다. 두 대가 함께 충전하는 중에 차가 스스로 제 몫을 넘겨 써서 집 전체 전류가 실제로 한도를 넘으면 5초를 기다리지 않고 바로 넘은 것으로 본다.
- **검증:** 시험: cable_a_da=160으로 충전 중 meas_a_da=171을 50주기, 170을 1주기, 171을 50주기 주어도 끊기지 않는다. 두 케이블 320, home_limit_da=400, home_load_da=0에서 200씩 충전하며 두 측정 전류가 200이던 중 meas_a_da가 210이 되면 계속 이어져도 끊기지 않고, 211이 되면 그 주기에 끊긴다. 같은 상태에서 home_load_da가 200이 되어 100씩으로 줄였는데 meas_a_da가 200에 머물면 바로 끊지 않고, 바뀐 주기를 1번째로 세어 52번째 주기에 끊는다. 200씩 알린 상태에서 meas_b_da=50이고 meas_a_da=250이면 합이 한도 안이므로 바로 끊지 않고 51번째 주기에 끊는다. home_load_da=320에서 40씩 충전하며 두 측정 전류가 40이던 중 meas_a_da가 60이 되면 그 주기에 끊긴다
- **출처:** REQ-8-A24, REQ-19-A11, REQ-8-A20, REQ-8-A21, REQ-8-A22, REQ-8-A23, REQ-5-A2, REQ-5-A4, REQ-5-A7, REQ-5-A8, REQ-2-A8, REQ-8-A4, REQ-8-A11, REQ-8-A15, REQ-8-A16, REQ-8-A18, REQ-8-A12, REQ-8

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `over_cnt_a == (cycle(51) if burst_a else min(pre(over_cnt_a) + cycle(1), cycle(51)) if pre(session_a) == 'Charging' and over_a else cycle(0))` | 증명됨 |

### CHG-022 충전의 유지 (커넥터 A)

**While** 직전 `session_a`가 `Charging`이고 `car_a`가 `Request`이고 `off_a`가 거짓이고 `power_ok_a`이고 `overcut_a`가 아닌 동안, 충전 제어기는 `session_a`를 `Charging`으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 시작 버튼에서 손을 떼도, 집에서 다른 것을 많이 써도, 커넥터 B가 함께 쓰게 되어도 집에 남는 전류가 6A 이상이면 충전이 이어진다. 예약이 켜져 있으면 예약 시간 안에서만 이어진다.
- **검증:** 시험: 시작 후 버튼을 놓아도 relay_a=1, lamp_a=2가 유지된다. car_b=0, home_limit_da=400에서 home_load_da가 0에서 340이 되어도(meas_a_da는 60 이하) relay_a=1, offer_a_da=60이다. home_load_da=100으로 충전 중 -1이 되면 600주기 동안 100일 때와 똑같이 충전한다. 두 대가 함께 충전 중이고 home_limit_da=400일 때 home_load_da가 290이 되면 그 주기에 relay_a=1, relay_b=1, offer_a_da=55, offer_b_da=55이다
- **출처:** REQ-25-A8, REQ-31, REQ-30, REQ-8-A23, REQ-22, REQ-8-A20, REQ-14-A7, REQ-20-A1, REQ-2, REQ-10, REQ-8-A1, REQ-8-A9, REQ-8-A10, REQ-8-A11, REQ-11-A11, REQ-8-A15, REQ-8-A18, REQ-17, REQ-17-A1, REQ-17-A2, REQ-17-A5, REQ-17-A8, REQ-8-A19, REQ-14-A1, REQ-17-A9

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(session_a) == 'Charging' and car_a == 'Request' and not off_a and power_ok_a and not overcut_a` | `session_a == 'Charging'` | 증명됨 |

### CHG-023 차가 요구를 멈추면 충전 끝 (커넥터 A)

**While** 직전 `session_a`가 `Charging`이고 `car_a`가 `NotReady`이고 `start_sig_a`가 없는 동안, 충전 제어기는 `session_a`를 `Idle`로 해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 준비가 안 된 차에 전기를 보내지 않고, 차가 다시 요구해도 저절로 충전하지 않는다.
- **검증:** 시험: 충전 중 car_a가 2에서 1로 바뀐 주기에 relay_a=0, offer_a_da=0, lamp_a=4이고, 다시 2가 되어도 시작 신호 전까지 relay_a=0이다. 예약 시간 안에 버튼 없이 충전 중 car_a가 1이 된 주기에도 relay_a=0, lamp_a=4이고, 다시 2가 되어도 끝 시각까지 시작 신호 전에는 relay_a=0이다. 다음 날 시작 시각에는 버튼 없이 relay_a=1이다
- **출처:** REQ-29-A2, REQ-19-A1, REQ-19-A7, REQ-2-A1, REQ-2-A6, REQ-17-A10

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(session_a) == 'Charging' and car_a == 'NotReady' and not start_sig_a` | `session_a == 'Idle'` | 증명됨 |

### CHG-024 60초가 지난 시작 취소 (커넥터 A)

**While** 직전 `session_a`가 `Waiting`이고 `plugged_a`이고 `wait_over_a`인 동안, 충전 제어기는 `session_a`를 `Idle`로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 사람이 떠난 뒤 한참 지나 저절로 충전하지 않는다.
- **검증:** 시험: car_a=1에서 시작을 누른 주기로부터 601주기째에 lamp_a=1이고, 그 뒤 car_a=2가 되어도 시작 신호 전까지 relay_a=0이다
- **출처:** REQ-19, REQ-2-A3, REQ-2-A6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(session_a) == 'Waiting' and plugged_a and wait_over_a` | `session_a == 'Idle'` | 증명됨 |

### CHG-025 기다린 시간 세기 (커넥터 A)

충전 제어기는 `wait_cnt_a`를 직전 `session_a`가 `Waiting`이고 같은 주기에 `start_sig_a`가 없으면 직전 `wait_cnt_a`에 1을 더한 값(최대 601)으로, 아니면 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 60초를 센다.
- **검증:** 시험: car_a=1에서 시작을 누르고 300주기 뒤 놓았다가 다시 누르면, 다시 누른 주기로부터 600주기째까지 lamp_a=4이다
- **출처:** REQ-2-A3, REQ-2-A7, REQ-2-A8, REQ-11-A10

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `wait_cnt_a == (min(pre(wait_cnt_a) + cycle(1), cycle(601)) if pre(session_a) == 'Waiting' and not start_sig_a else cycle(0))` | 증명됨 |

### CHG-026 집 사정으로 바로 충전할 수 없을 때의 시작 (커넥터 A)

**When** 직전 `session_a`가 `Paused`가 아니고 `power_ok_a`도 `overcut_a`도 아닌 주기에 `car_a`가 `Request`이고 `start_sig_a`가 생기면, 충전 제어기는 `session_a`를 `Paused`로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 처음 시작할 때 남는 전류가 6A도 안 되면 시작을 받아 두고, 여유가 생기면 다시 누르지 않아도 충전한다.
- **검증:** 시험: car_b=0, home_limit_da=400, home_load_da=341, car_a=2에서 시작을 누르면 relay_a=0, offer_a_da=0, lamp_a=4이고, 340이면 relay_a=1, offer_a_da=60, lamp_a=2이다
- **출처:** REQ-19-A11, REQ-21-A1, REQ-21-A4, REQ-12, REQ-11, REQ-8, REQ-8-A9, REQ-11-A12, REQ-14-A2, REQ-14-A5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(session_a) != 'Paused' and start_sig_a and car_a == 'Request' and not overcut_a and not power_ok_a` | `session_a == 'Paused'` | 증명됨 |

### CHG-027 기다리던 차가 준비됐지만 집 사정이 안 됨 (커넥터 A)

**When** 직전 `session_a`가 `Waiting`이고 `off_a`가 거짓이고 `wait_over_a`도 `power_ok_a`도 아닌 주기에 `car_a`가 `Request`이면, 충전 제어기는 `session_a`를 `Paused`로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 60초 안에 준비된 차의 시작은 유효하므로 여유가 생기면 이어서 충전한다.
- **검증:** 시험: home_limit_da=400, home_load_da=400, car_a=1에서 시작을 누르고 100주기 뒤 car_a가 2가 되면 relay_a=0, lamp_a=4이고, 그대로 10000주기가 지나도 lamp_a=4이다
- **출처:** REQ-12, REQ-11, REQ-2-A3, REQ-8-A4, REQ-8

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(session_a) == 'Waiting' and car_a == 'Request' and not off_a and not wait_over_a and not power_ok_a` | `session_a == 'Paused'` | 증명됨 |

### CHG-028 충전 중 집 사정이 안 되면 쉼 (커넥터 A)

**If** 직전 `session_a`가 `Charging`이고 `car_a`가 `Request`이고 `off_a`가 거짓이고 `overcut_a`가 아닌 주기에 `power_ok_a`가 아니면, 충전 제어기는 `session_a`를 `Paused`로 해야 한다

- **분류:** 안전 · 필수 · EARS 이상 상황
- **근거:** 차는 6A보다 적게는 충전하지 못하므로 같은 주기에 끊어 집 전체 전류가 한도를 넘지 않게 한다. 정상인 집 전류 측정값이 60초 넘게 없어도 쉰다. 두 대가 함께 충전 중이면 두 커넥터의 조건이 같으므로 같은 주기에 둘 다 쉰다.
- **검증:** 시험: car_b=0, home_limit_da=400으로 충전 중 home_load_da가 341이 된 주기에 relay_a=0, offer_a_da=0, lamp_a=4이다. home_load_da가 100이다가 -1이나 1001이 되어 이어지면 600번째 주기까지 relay_a=1이고 601번째 주기에 relay_a=0, lamp_a=4이다. 두 대가 함께 충전 중이고 home_limit_da=400일 때 home_load_da가 340이면 둘 다 30으로 계속 충전하고, 341이 된 주기에 relay_a=0, relay_b=0, lamp_a=4, lamp_b=4이다
- **출처:** REQ-22, REQ-8, REQ-11, REQ-8-A1, REQ-8-A9, REQ-11-A12, REQ-17-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(session_a) == 'Charging' and car_a == 'Request' and not off_a and not overcut_a and not power_ok_a` | `session_a == 'Paused'` | 증명됨 |

### CHG-029 여유가 생길 때까지 쉼 (커넥터 A)

**While** 직전 `session_a`가 `Paused`이고 `car_a`가 `Request`이고 `off_a`가 거짓이고 `start_sig_a`가 없고 `resume_ok_a`가 아닌 동안, 충전 제어기는 `session_a`를 `Paused`로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 시작을 기억한 채 여유를 기다린다. 쉬는 시간에는 제한이 없다.
- **검증:** 시험: 쉬는 중 home_load_da를 99주기 동안 충분하게 했다가 1주기 모자라게 하고 다시 99주기 충분하게 해도 relay_a=0, lamp_a=4이다
- **출처:** REQ-20-A1, REQ-19-A11, REQ-21-A1, REQ-21-A4, REQ-11, REQ-8, REQ-11-A1, REQ-8-A4, REQ-8-A9, REQ-11-A12, REQ-12, REQ-17-A3, REQ-17-A6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(session_a) == 'Paused' and car_a == 'Request' and not off_a and not start_sig_a and not resume_ok_a` | `session_a == 'Paused'` | 증명됨 |

### CHG-030 여유가 생기면 이어서 충전 (커넥터 A)

**When** 직전 `session_a`가 `Paused`이고 `car_a`가 `Request`이고 `off_a`가 거짓이고 `start_sig_a`가 없는 주기에 `resume_ok_a`이고 `clear_a`이면, 충전 제어기는 `session_a`를 `Charging`으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 사람이 다시 누르지 않아도 이어서 충전하되, 릴레이가 자주 붙었다 떨어졌다 하지 않게 한다.
- **검증:** 시험: car_b=0, home_limit_da=400, home_load_da=400으로 시작을 누르고 쉬던 중 home_load_da를 200으로 낮춘 주기를 1번째로 세면 99번째 주기까지 relay_a=0이고, 100번째 주기에 버튼 없이 relay_a=1, lamp_a=2, offer_a_da=min(cable_a_da, 200)이다. 충전 중 home_load_da를 400으로 올려 쉬게 하고 200으로 낮춰 잇기를 되풀이하면, 세 번째로 쉬기 시작한 주기로부터 2999주기째까지 relay_a=0이고 3000주기째에 relay_a=1이다. 두 대가 함께 쉬던 때의 시험은 CHG-065와 CHG-066에 있다
- **출처:** REQ-20-A1, REQ-17-A13, REQ-11, REQ-12, REQ-11-A1, REQ-8-A1, REQ-11-A3, REQ-8-A9, REQ-11-A11, REQ-11-A12, REQ-17-A1, REQ-17-A3, REQ-17-A5, REQ-17-A6, REQ-17-A4, REQ-14-A3, REQ-17-A12

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(session_a) == 'Paused' and car_a == 'Request' and not off_a and not start_sig_a and resume_ok_a and clear_a` | `session_a == 'Charging'` | 증명됨 |

### CHG-031 쉬는 중 차가 요구를 멈춰도 요청 유지 (커넥터 A)

**While** 직전 `session_a`가 `Paused`이고 `car_a`가 `NotReady`이고 `off_a`가 거짓이고 `start_sig_a`가 없는 동안, 충전 제어기는 `session_a`를 `Paused`로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 쉬는 동안 차가 준비 안 됨으로 바뀌어도 요청을 시간 제한 없이 유지한다.
- **검증:** 시험: car_b=0이고 1시간 안에 세 번째 쉼이 아닐 때, 쉬는 중 car_a가 2에서 1로 바뀌어 10000주기가 지나도 relay_a=0, lamp_a=4이다. 그동안 여유가 100주기 이상 이어졌으면 car_a가 다시 2가 된 주기에 버튼 없이 relay_a=1이다. 같은 조건에서 커넥터 B가 충전 중이면, car_a가 다시 2가 된 주기를 0번째로 세어 10번째 주기에 relay_a=1이고 offer_a_da와 offer_b_da가 같다
- **출처:** REQ-11-A3, REQ-8-A9, REQ-17-A5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(session_a) == 'Paused' and car_a == 'NotReady' and not off_a and not start_sig_a` | `session_a == 'Paused'` | 증명됨 |

### CHG-033 여유가 이어진 시간 세기 (커넥터 A)

충전 제어기는 `resume_cnt_a`를 직전 `session_a`가 `Paused`이고 같은 주기에 `home_load_ok`이고 `enough`이면 직전 `resume_cnt_a`에 1을 더한 값(최대 100)으로, 아니면 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 여유가 잠깐 생긴 것인지 이어지는 것인지 가려낸다.
- **검증:** 시험: CHG-029, CHG-030, CHG-031의 시험으로 확인한다
- **출처:** REQ-11, REQ-11-A1, REQ-8-A1, REQ-8-A4, REQ-8-A9, REQ-17-A1, REQ-17-A6, REQ-14-A3, REQ-14-A6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `resume_cnt_a == (min(pre(resume_cnt_a) + cycle(1), cycle(100)) if pre(session_a) == 'Paused' and home_load_ok and enough else cycle(0))` | 증명됨 |

### CHG-035 쉬는 중 표시 (커넥터 A)

**While** 같은 주기의 `session_a`가 `Paused`인 동안, 충전 제어기는 `lamp_a`를 `LampWaiting`으로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 충전이 끝난 것이 아니라 여유를 기다리는 중임을 알린다. 센서 이상으로 쉬는 동안에도 같다.
- **검증:** 시험: 집 사정으로 쉬는 모든 주기에서 lamp_a=4이다
- **출처:** REQ-19-A11, REQ-3-A2, REQ-8-A4, REQ-8-A6, REQ-8-A9, REQ-11-A12, REQ-14-A5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `session_a == 'Paused'` | `lamp_a == 'LampWaiting'` | 증명됨 |

### CHG-036 쉬는 중에 누른 시작은 취소 (커넥터 A)

**When** 직전 `session_a`가 `Paused`이고 `plugged_a`인 주기에 `start_sig_a`가 생기면, 충전 제어기는 `session_a`를 `Idle`로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 쉬는 중에 시작을 새로 누르면 충전 요청을 취소한다. 여유가 돌아와도 저절로 시작하지 않는다.
- **검증:** 시험: car_b=0, home_limit_da=400, home_load_da=400으로 쉬던 중 시작을 놓았다가 누른 주기에 relay_a=0이고, 한 번도 충전하지 않았으면 lamp_a=1, 충전하다가 쉬던 중이었으면 lamp_a=4, lock_a=1이며, home_load_da가 0이 되어 1000주기가 지나도 relay_a=0이다. 시작을 놓았다가 다시 누르면 relay_a=1이다. car_a=1에서도 취소된다
- **출처:** REQ-30-A1, REQ-19-A6, REQ-11-A4, REQ-11-A10, REQ-11-A11, REQ-11-A12, REQ-14-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(session_a) == 'Paused' and plugged_a and start_sig_a` | `session_a == 'Idle'` | 증명됨 |

### CHG-040 가장 최근 쉼부터 지난 시간 (커넥터 A)

충전 제어기는 `rest_age1_a`를 같은 주기의 `car_a`가 `NoCar`이면 36001로, `home_rest_a`이면 0으로, 둘 다 아니면 직전 `rest_age1_a`에 1을 더한 값(최대 36001)으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 쉬기 시작한 때부터 5분이 지났는지와, 1시간 안에 몇 번 쉬었는지를 가려낸다.
- **검증:** 시험: CHG-030과 CHG-042의 시험과, 두 번 쉰 뒤 car_a가 한 주기 0이 되고 나서 다시 시작해 쉬면 여유가 100주기 이어지면 끝나는 것으로 확인한다
- **출처:** REQ-11-A1, REQ-11-A6, REQ-11-A8, REQ-8-A17, REQ-17-A7

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `rest_age1_a == (cycle(36001) if car_a == 'NoCar' else cycle(0) if home_rest_a else min(pre(rest_age1_a) + cycle(1), cycle(36001)))` | 증명됨 |

### CHG-041 두 번째로 최근 쉼부터 지난 시간 (커넥터 A)

충전 제어기는 `rest_age2_a`를 같은 주기의 `car_a`가 `NoCar`이면 36001로, `home_rest_a`이면 직전 `rest_age1_a`에 1을 더한 값(최대 36001)으로, 둘 다 아니면 직전 `rest_age2_a`에 1을 더한 값(최대 36001)으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 새로 쉬기 시작한 것이 1시간 안에 세 번째인지 가려낸다.
- **검증:** 시험: CHG-042의 시험으로 확인한다
- **출처:** REQ-11-A1, REQ-11-A6, REQ-11-A8, REQ-8-A17, REQ-17-A7

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `rest_age2_a == (cycle(36001) if car_a == 'NoCar' else min(pre(rest_age1_a) + cycle(1), cycle(36001)) if home_rest_a else min(pre(rest_age2_a) + cycle(1), cycle(36001)))` | 증명됨 |

### CHG-042 1시간 안에 세 번째 쉼 (커넥터 A)

충전 제어기는 `long_rest_a`를 같은 주기에 `home_rest_a`이면 직전 `rest_age2_a`에 1을 더한 값이 36000(1시간) 이하일 때 참으로, 그보다 크면 거짓으로 하고, `home_rest_a`가 아니면 같은 주기의 `session_a`가 `Paused`이고 직전 `long_rest_a`가 참일 때만 참으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 집에서 많이 써서 쉰 것이 1시간 안에 세 번째면 그때부터는 5분도 지나야 다시 붙인다.
- **검증:** 시험: car_b=0일 때, 첫 번째 쉼과 세 번째 쉼이 시작된 주기의 차이가 36000이면 세 번째 쉼은 여유가 있어도 3000주기를 채워야 끝나고, 36001이면 여유가 100주기 이어지면 끝난다
- **출처:** REQ-11-A1, REQ-11-A6, REQ-11-A7, REQ-11-A8, REQ-11-A11, REQ-11-A12, REQ-17-A7

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(long_rest_a, pre(rest_age2_a) + cycle(1) <= cycle(36000) if home_rest_a else (session_a == 'Paused' and pre(long_rest_a)))` | 증명됨 |

### CHG-043 상대에게 먼저 낮추라고 하고 1초를 기다림 (커넥터 A)

**When** `enter_a`이고 `clear_a`도 `turn_a`도 아니면, 충전 제어기는 `session_a`를 `Joining`으로 해야 한다

- **분류:** 안전 · 필수 · EARS 이벤트
- **근거:** 커넥터 B가 충전 중이면 B에 내주는 전류를 먼저 낮추고 1초 뒤에 A를 붙인다. 기다리는 동안 A에는 전기가 통하지 않는다.
- **검증:** 시험: home_limit_da=400, home_load_da=320, 두 케이블이 320이고 커넥터 B가 혼자 80으로 충전 중일 때 car_a=2에서 시작을 누른 주기를 0번째로 세면, 0~9번째 주기에 relay_a=0, offer_a_da=0, lamp_a=4, relay_b=1, offer_b_da=40이고, 10번째 주기에 relay_a=1, offer_a_da=40, offer_b_da=40이다. meas_b_da가 0이거나 80이어도 같다
- **출처:** REQ-17-A13, REQ-15-A8, REQ-14-A7, REQ-15-A1, REQ-15-A2, REQ-17-A2, REQ-14-A2, REQ-11, REQ-12, REQ-17-A3, REQ-17-A4, REQ-17-A5, REQ-17-A6, REQ-15-A7, REQ-17-A11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `enter_a and not clear_a and not turn_a` | `session_a == 'Joining'` | 증명됨 |

### CHG-044 기다린 뒤에 붙임 (커넥터 A)

**When** 직전 `session_a`가 `Joining`이나 `Queued`이고 `car_a`가 `Request`이고 `off_a`가 거짓이고 `power_ok_a`인 주기에 `clear_a`이면, 충전 제어기는 `session_a`를 `Charging`으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** B를 낮춘 지 1초가 되거나, 기다리게 한 B의 충전이 끝나면 붙인다.
- **검증:** 시험: CHG-043의 시험으로 확인한다. 기다리는 중 stop_btn_b=1이 되면 그 주기에 relay_b=0, relay_a=1, offer_a_da=80이다
- **출처:** REQ-15-A8, REQ-14-A7, REQ-17-A13, REQ-15-A1, REQ-15-A2, REQ-17-A2, REQ-14-A2, REQ-11, REQ-12, REQ-17-A4, REQ-17-A5, REQ-15-A7, REQ-17-A11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(session_a) in {'Joining', 'Queued'} and car_a == 'Request' and not off_a and power_ok_a and clear_a` | `session_a == 'Charging'` | 증명됨 |

### CHG-045 1초나 차례를 기다리다 집 사정이 안 됨 (커넥터 A)

**If** 직전 `session_a`가 `Joining`이나 `Queued`이고 `car_a`가 `Request`이고 `off_a`가 거짓인 주기에 `power_ok_a`가 아니면, 충전 제어기는 `session_a`를 `Paused`로 해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 그사이 남는 전류가 6A보다 작아지면 새로 시작할 때와 같이 쉰다.
- **검증:** 시험: CHG-043의 시험에서 기다리는 중 home_load_da가 341이 되면 그 주기에 relay_a=0, relay_b=0, lamp_a=4, lamp_b=4이다
- **출처:** REQ-15-A8, REQ-14-A7, REQ-8, REQ-11, REQ-12

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(session_a) in {'Joining', 'Queued'} and car_a == 'Request' and not off_a and not power_ok_a` | `session_a == 'Paused'` | 증명됨 |

### CHG-046 1초나 차례를 기다리다 차가 준비 안 됨으로 바뀜 (커넥터 A)

**While** 직전 `session_a`가 `Joining`이나 `Queued`이고 `car_a`가 `NotReady`이고 `off_a`가 거짓이고 `start_sig_a`가 없는 동안, 충전 제어기는 `session_a`를 `Paused`로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 차가 아니라 전류를 기다리던 중이므로, 전류 여유를 기다리며 쉬는 중에 차가 준비 안 됨으로 바뀐 때와 같이 요청을 시간 제한 없이 유지한다.
- **검증:** 시험: CHG-043의 시험에서 기다리는 중 car_a가 1이 되면 relay_a=0, lamp_a=4이고, 10000주기가 지나도 lamp_a=4이다
- **출처:** REQ-15-A8, REQ-14-A7, REQ-11-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(session_a) in {'Joining', 'Queued'} and car_a == 'NotReady' and not off_a and not start_sig_a` | `session_a == 'Paused'` | 증명됨 |

### CHG-047 1초를 기다리는 중 표시 (커넥터 A)

**While** 같은 주기의 `session_a`가 `Joining`인 동안, 충전 제어기는 `lamp_a`를 `LampWaiting`으로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 시작은 받았고 곧 충전한다는 것을 알린다.
- **검증:** 시험: CHG-043의 시험으로 확인한다
- **출처:** REQ-3-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `session_a == 'Joining'` | `lamp_a == 'LampWaiting'` | 증명됨 |

### CHG-048 붙기 전에 기다린 시간 세기 (커넥터 A)

충전 제어기는 `join_cnt_a`를 직전 `session_a`가 `Joining`이면 직전 `join_cnt_a`에 1을 더한 값(최대 10)으로, 아니면 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 커넥터 B를 낮춘 지 1초(10주기)가 되었는지 가려낸다.
- **검증:** 시험: CHG-043의 시험으로 확인한다
- **출처:** REQ-15-A1, REQ-15-A2, REQ-17-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `join_cnt_a == (min(pre(join_cnt_a) + cycle(1), cycle(10)) if pre(session_a) == 'Joining' else cycle(0))` | 증명됨 |

### CHG-049 커넥터 B 때문에 차례를 기다림 (커넥터 A)

**When** `turn_a`이고 직전 `session_a`가 `Paused`가 아니면, 충전 제어기는 `session_a`를 `Queued`로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 두 시작을 함께 누르면 한 대씩 붙이고, 다 찼던 차는 충전 중인 다른 차에 끼어들기 전에 기다린다. 그동안 B는 전류를 낮추지 않고 계속 충전한다.
- **검증:** 시험: 두 케이블 320, home_limit_da=400, home_load_da=0. A의 차가 다 찬 뒤(car_a=3) B가 혼자 320으로 충전 중일 때 car_a=2로 바꾸고 시작을 누른 주기를 0번째로 세면, 0~5989번째 주기에 relay_a=0, lamp_a=4, offer_b_da=320이고, 5990~5999번째 주기에 relay_a=0, offer_b_da=200이고, 6000번째 주기에 relay_a=1, offer_a_da=200, offer_b_da=200이다. 그동안 relay_b=1이다
- **출처:** REQ-15-A8, REQ-14-A7, REQ-21, REQ-19-A8

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `turn_a and pre(session_a) != 'Paused'` | `session_a == 'Queued'` | 증명됨 |

### CHG-053 쉬다가 이을 때 차례를 기다림 (커넥터 A)

**When** `turn_a`이고 직전 `session_a`가 `Paused`이면, 충전 제어기는 `session_a`를 `Paused`로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 함께 쉬던 두 대를 한꺼번에 붙이지 않고 한 대씩 붙인다.
- **검증:** 시험: CHG-065의 시험으로 확인한다
- **출처:** REQ-17-A13, REQ-14-A7

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `turn_a and pre(session_a) == 'Paused'` | `session_a == 'Paused'` | 증명됨 |

### CHG-054 차례까지 남은 시간 세기 (커넥터 A)

충전 제어기는 `hold_cnt_a`를, 같은 주기의 `session_a`가 `Waiting`, `Queued`, `Joining`, `Paused` 중 하나이고 같은 주기의 `session_b`가 `Charging`, `Queued`, `Joining`, `Paused` 중 하나이면 `hold_left_a`로(단, `later_a`이면 `hold_left_a`와 `turn_gap` 중 큰 값으로), 아니면 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 커넥터 B 때문에 얼마나 더 기다려야 하는지 센다. 기다리게 한 B의 충전이 끝나면 기다릴 까닭이 없으므로 지운다.
- **검증:** 시험: CHG-049, CHG-064, CHG-065의 시험으로 확인한다. CHG-049의 시험에서 1000번째 주기에 car_b=3이 되면 그 주기에 relay_a=1이고, 1000번째 주기에 (카드 없이) stop_btn_a를 눌렀다 떼고 시작을 다시 누르면 다시 누른 주기부터 6000주기 뒤에 붙는다
- **출처:** REQ-19-A8, REQ-17-A13, REQ-15-A8, REQ-14-A7

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `hold_cnt_a == ((max(hold_left_a, turn_gap) if later_a else hold_left_a) if session_a in {'Waiting', 'Queued', 'Joining', 'Paused'} and session_b in {'Charging', 'Queued', 'Joining', 'Paused'} else cycle(0))` | 증명됨 |

### CHG-055 다 찼던 차인지 저장 (커넥터 A)

충전 제어기는 `was_full_a`를, 같은 주기에 `car_a`가 `Full`이면 참으로, `car_a`가 `NoCar`이거나 같은 주기의 `session_a`가 `Charging`이면 거짓으로, 모두 아니면 직전 값으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 다 찼던 차가 다시 전기를 요구해 시작하는 것인지 가려낸다.
- **검증:** 시험: CHG-049의 시험에서 car_a를 0으로 했다가 2로 하고 시작을 누르면 10주기 뒤에 relay_a=1이다. 6000주기를 기다려 충전을 시작한 뒤 정지하고 다시 시작을 누를 때도 10주기 뒤에 붙는다
- **출처:** REQ-14-A7

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(was_full_a, car_a == 'Full' or (pre(was_full_a) and car_a != 'NoCar' and session_a != 'Charging'))` | 증명됨 |

### CHG-056 차가 마지막으로 지킨 전류 저장 (커넥터 A)

충전 제어기는 `follow_a_da`를, 직전 `session_a`가 `Charging`이 아니면 0으로, `Charging`이고 같은 주기에 `over_a`가 아니면 직전 `offer_a_da`로, `Charging`이고 `over_a`이면 직전 `follow_a_da`와 직전 `offer_a_da` 중 큰 값으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상시
- **근거:** 줄이라고 알린 전류를 아직 따라오는 중인 차(5초를 봐준다)와 스스로 더 쓰는 차(바로 끊는다)를 가려낸다.
- **검증:** 시험: CHG-020의 시험으로 확인한다. 100씩으로 줄인 뒤 meas_a_da가 100으로 한 번 내려갔다가 다시 200이 되면 그 주기에 끊긴다
- **출처:** REQ-8-A20, REQ-8-A11, REQ-15-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `follow_a_da == (dA(0) if pre(session_a) != 'Charging' else (max(pre(follow_a_da), pre(offer_a_da)) if over_a else pre(offer_a_da)))` | 증명됨 |

### CHG-057 예약 시간 밖에는 충전하지 않음 (커넥터 A)

**While** `plugged_a`이고 `sched_block_a`인 동안, 충전 제어기는 `session_a`를 `Idle`로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 예약을 켜 둔 커넥터가 비싼 시간에 충전하지 않게 한다. 끝 시각이 된 주기에 바로 끊는다.
- **검증:** 시험: sched_on_a=1, sched_start_a_min=1380, sched_end_a_min=420으로 충전 중 clock_min이 419에서 420이 된 주기에 relay_a=0, offer_a_da=0이다. clock_min=720에서 시작을 눌러도 relay_a=0이다. sched_on_a=0으로 clock_min=720에서 충전 중 sched_on_a가 1이 된 주기에 relay_a=0이다. sched_start_a_min=600, sched_end_a_min=700이면 599와 700에서 relay_a=0이고 600과 699에서는 충전할 수 있다
- **출처:** REQ-25-A5, REQ-26-A1, REQ-22, REQ-20, REQ-19, REQ-22-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `plugged_a and sched_block_a` | `session_a == 'Idle'` | 증명됨 |

### CHG-058 예약 시간을 기다리는 표시 (커넥터 A)

**While** 같은 주기의 `session_a`가 `Idle`이고 `plugged_a`이고 `sched_wait_a`이고 `booked_a`인 동안, 충전 제어기는 `lamp_a`를 `LampWaiting`으로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 카드를 대고 시작 버튼까지 눌러 예약이 걸렸고 시각이 되면 충전한다는 것을 알려, 예약이 안 먹은 줄 알고 전화하지 않게 한다.
- **검증:** 시험: sched_on_a=1, sched_start_a_min=1380, sched_end_a_min=420, clock_min=720에서 카드를 대고 시작을 누른 주기부터 car_a가 1이나 2이면 lamp_a=4이고, 3이면 3, 0이면 0이다. 끝 시각이 되어 끊긴 주기부터도 lamp_a=4이다. 잠기지 않은 채 기다리는 중에 (카드 없이) stop_btn_a를 눌렀다 떼면 그 주기부터 건너뛴 예약 시간이 끝날 때까지 lamp_a=1이고, 끝난 주기부터 다시 4이다
- **출처:** REQ-26-A1, REQ-19-A10, REQ-19-A11, REQ-3-A2, REQ-21, REQ-21-A3, REQ-22-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `session_a == 'Idle' and plugged_a and sched_wait_a and booked_a` | `lamp_a == 'LampWaiting'` | 증명됨 |

### CHG-059 차례를 기다리는 표시 (커넥터 A)

**While** 같은 주기의 `session_a`가 `Queued`인 동안, 충전 제어기는 `lamp_a`를 `LampWaiting`으로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 시작은 받았고 차례가 되면 충전한다는 것을 알린다.
- **검증:** 시험: CHG-049의 시험으로 확인한다
- **출처:** REQ-3-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `session_a == 'Queued'` | `lamp_a == 'LampWaiting'` | 증명됨 |

### CHG-061 예약으로 저절로 시작하지 않기로 했는지 저장 (커넥터 A)

충전 제어기는 `sched_spent_a`를, 같은 주기에 `sched_on_a`가 참이고 `user_a`가 0이 아니면서 다음 세 가지 가운데 하나라도 맞으면((1) 직전 `sched_spent_a`가 참이고, 예약 시간이 막 끝난 주기(직전 `sched_prev_a`가 참이고 `sched_window_a`가 아님)도, 예약 시간 밖(`sched_block_a`)에서 시작을 새로 누른(`press_a`) 주기도 아님, (2) `plugged_a`이고 `stop_a`임, (3) `sched_open_a`이고, `release_a`이거나, `car_a`가 `Full`이거나, `overcut_a`이거나, 직전 `session_a`가 `Paused`인데 `start_sig_a`가 생겼거나, 직전 `session_a`가 `Charging`인데 `car_a`가 `NotReady`임) 참으로, 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 사람이 멈췄거나 끝난 충전이 예약 때문에 저절로 다시 시작되지 않게 한다. 예약 시간을 기다리는 동안 정지를 누르면 다가오는 예약 시간 한 번을 건너뛴다. 예약 시간이 끝나면 지워지므로 그다음 시작 시각에는 다시 저절로 시작한다.
- **검증:** 시험: sched_on_a=1, sched_start_a_min=1380, sched_end_a_min=420, car_a=2, car_b=0. 카드를 대고 시작을 눌러 예약을 걸어 둔다. 예약 시간 안에 버튼 없이 충전 중 주인이 card_id를 다시 대면 그 주기에 relay_a=0, lock_a=0, lamp_a=1이고, 끝 시각까지 relay_a=0이며, user_a는 그대로이고, 시작만 누르면 relay_a=0이고, 카드를 다시 대고 시작을 누르면 relay_a=1이다. 예약 시각을 기다리다 정지로 건너뛰기로 한 뒤 clock_min=1300에서 시작을 누르면 lamp_a=4가 되고 1380에 relay_a=1이다. 다음 날 시작 시각에는 버튼 없이 relay_a=1이다. 예약 시간 안에 car_a가 3이 됐다가 2가 되어도 relay_a=0이다. clock_min=720에서 stop_btn_a를 눌렀다 떼면 그날 밤 1380부터 다음 날 419까지 버튼 없이는 relay_a=0이고, 그다음 1380이 된 주기에 버튼 없이 relay_a=1이다
- **출처:** REQ-28-A3, REQ-25-A8, REQ-28-A2, REQ-31-A2, REQ-27-A1, REQ-2-A1, REQ-19-A10, REQ-19-A11, REQ-19, REQ-4, REQ-3-A1, REQ-5-A1, REQ-11-A4, REQ-19-A1, REQ-19-A3, REQ-19-A4, REQ-19-A5, REQ-19-A6, REQ-19-A7

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(sched_spent_a, sched_on_a and user_a != 0 and ((pre(sched_spent_a) and not (pre(sched_prev_a) and not sched_window_a) and not (sched_block_a and press_a)) or (plugged_a and stop_a) or (sched_open_a and (release_a or car_a == 'Full' or overcut_a or (pre(session_a) == 'Paused' and start_sig_a) or (pre(session_a) == 'Charging' and car_a == 'NotReady')))))` | 증명됨 |

### CHG-062 예약 시작이 늦어지지 않음 (커넥터 A)

**While** `sched_live_a`이고 `user_a`가 0이 아니고 `car_a`가 `Request`이고 `power_ok_a`이고 `clear_a`이고 `overcut_a`가 아니고, 직전 `session_a`가 `Paused`가 아니거나 `resume_ok_a`이면서 `start_sig_a`가 없는 동안, 충전 제어기는 `session_a`를 `Charging`으로 해야 한다

- **분류:** 제약 · 필수 · EARS 상태
- **근거:** 시작 시각에서 늦어도 10분 안에는 충전되고 있어야 예약이 안 먹은 줄 알고 전화하는 일이 없다. 나중에 다른 기다림이 생겨도 지켜야 하는 한계이다.
- **검증:** 시험: home_limit_da=400, sched_on_a=1, car_a=2, car_b=0에서 시작 시각이 된 주기를 0번째로 센다. home_load_da=0이면 0번째 주기에 relay_a=1이다. home_load_da=400이다가 5800번째 주기에 200이 되면 5899번째 주기에 relay_a=1이다. 옆 차 때문에 기다리는 것이 아니고, 남는 전류가 6A 이상인 상태가 6000번째 주기 전에 100주기 이어졌으면 6000번째 주기까지 한 번은 relay_a=1이 된다. 커넥터 B가 보통으로 충전 중이면 10번째 주기에 relay_a=1이다
- **출처:** REQ-26-A1, REQ-21, REQ-19, REQ-21-A1, REQ-21-A2, REQ-21-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `sched_live_a and user_a != 0 and car_a == 'Request' and power_ok_a and clear_a and not overcut_a and (pre(session_a) != 'Paused' or (resume_ok_a and not start_sig_a))` | `session_a == 'Charging'` | 증명됨 |

### CHG-063 예약 시간 안이었는지 저장 (커넥터 A)

충전 제어기는 `sched_prev_a`를 같은 주기에 `sched_open_a`이면 참으로, 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 예약 시간이 막 끝난 주기를 가려내, 건너뛰기를 한 번만 하고 지운다.
- **검증:** 시험: CHG-061의 시험으로 확인한다
- **출처:** REQ-19-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(sched_prev_a, sched_open_a)` | 증명됨 |

### CHG-067 주인이 카드를 다시 대면 멈춤 (커넥터 A)

**When** `plugged_a`인 주기에 `release_a`이면, 충전 제어기는 `session_a`를 `Idle`로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 시작할 때 카드를 댄 사람은 그 카드를 다시 대서 바로 멈추고 커넥터를 뺄 수 있다.
- **검증:** 시험: sched_on_a=0, user_a=5로 충전 중 card_id가 0에서 5가 된 주기에 relay_a=0, offer_a_da=0, lock_a=0, user_a=0, lamp_a=1이고, 그 뒤 카드를 떼고 시작을 눌러도 relay_a=0이다. card_id가 6이나 99이면 relay_a=1, lock_a=1이 그대로이다. 카드를 댄 채 시작을 눌러 충전이 시작된 뒤 100주기 더 대고 있어도 relay_a=1이고, 뗐다가 다시 대면 그 주기에 relay_a=0이다
- **출처:** REQ-28, REQ-28-A1, REQ-30, REQ-31-A1, REQ-31-A2, REQ-28-A3, REQ-28-A4, REQ-25-A8

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `plugged_a and release_a` | `session_a == 'Idle'` | 증명됨 |

### CHG-068 커넥터 잠금 (커넥터 A)

충전 제어기는 `lock_a`를, 같은 주기에 `car_a`가 `NoCar`가 아니고 `release_a`가 아니면서 직전 `lock_a`가 참이거나 같은 주기의 `session_a`가 `Charging`이면 참으로, 아니면 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상시
- **근거:** 충전이 시작되면 잠그고, 시작할 때 댄 카드를 다시 대야만 푼다.
- **검증:** 시험: relay_a가 1이 된 첫 주기부터 lock_a=1이다. 그 뒤 car_a가 3이나 1이 되거나, 예약 끝 시각이 되거나, 집 여유가 모자라 쉬어도 lock_a=1이고, 다른 카드(6, 99)를 대도 1이다. 시작한 카드를 다시 댄 주기와 car_a가 0이 된 주기에 lock_a=0이다. 준비 안 된 차, 전류, 예약 시각을 기다리는 동안 한 번도 충전하지 않았으면 lock_a=0이다
- **출처:** REQ-31-A4, REQ-28-A4, REQ-25-A8, REQ-27, REQ-28, REQ-28-A1, REQ-27-A1, REQ-27-A2, REQ-29-A1, REQ-29-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(lock_a, car_a != 'NoCar' and not release_a and (pre(lock_a) or session_a == 'Charging'))` | 증명됨 |

### CHG-069 충전이 멈춘 채 잠겨 있을 때의 표시 (커넥터 A)

**While** 같은 주기의 `session_a`가 `Idle`이고 `lock_a`가 참인 동안, 충전 제어기는 `lamp_a`를 `LampWaiting`으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 빼도 되는 줄 알고 잡아당기다가 커넥터가 망가지지 않게 한다.
- **검증:** 시험: lock_a=1이고 car_a가 1이나 2인 모든 주기에서 lamp_a는 2나 4이다
- **출처:** REQ-29, REQ-29-A2, REQ-27-A2, REQ-29-A4, REQ-25-A8

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `session_a == 'Idle' and lock_a` | `lamp_a == 'LampWaiting'` | 증명됨 |

### CHG-070 커넥터에 인증된 카드 (커넥터 A)

충전 제어기는 `user_a`를 같은 주기에 `auth_keep_a`이면 직전 `user_a`로, 아니고 `bind_a`이면 `pend_now`로, 둘 다 아니면 0으로 해야 한다

- **분류:** 보안 · 필수 · EARS 상시
- **근거:** 등록된 카드를 대야만 충전할 수 있게 하고, 시작한 사람을 기억해 그 사람만 멈추고 풀 수 있게 한다.
- **검증:** 시험: car_a=2, car_b=0에서 card_id=5를 댄 주기에 user_a=5, user_b=0이다. car_a=2, car_b=2이고 둘 다 카드가 없을 때 card_id=5를 대면 user_a=0, user_b=0이고, B의 시작을 누른 주기에 user_b=5, relay_b=1, user_a=0이다. 같은 상태에서 버튼 없이 5분 뒤 커넥터 A의 예약 시작 시각이 되면 그 주기에 user_a=5, relay_a=1이다. car_a가 0이 된 주기에 user_a=0이다. sched_on_a=1로 충전하던 중 주인이 카드를 다시 대면 user_a는 그대로이고, 예약을 켠 적 없이 충전하던 중이면 0이 된다. car_a=2, car_b=0에서 6을 댔다 떼고 5를 대면 user_a=5이고, 시작을 누른 뒤 7을 대면 user_a=5 그대로이다. car_a=3, car_b=0, sched_on_a=1, clock_min=720에서 카드를 대고 시작을 누른 뒤 car_a가 2가 되면 lamp_a=4이고 예약 시작 시각에 relay_a=1이다
- **출처:** REQ-25-A7, REQ-28-A3, REQ-28-A4, REQ-25-A8, REQ-25, REQ-26, REQ-26-A1, REQ-25-A2, REQ-28-A2, REQ-27-A2, REQ-25-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `user_a == (pre(user_a) if auth_keep_a else pend_now if bind_a else 0)` | 증명됨 |

### CHG-071 시작하지 않은 카드의 10분 세기 (커넥터 A)

충전 제어기는 `auth_cnt_a`를 같은 주기에 `auth_keep_a`이면 `auth_age_a`로, 아니고 `bind_a`이면 `pend_age`로, 둘 다 아니면 0으로 해야 한다

- **분류:** 보안 · 필수 · EARS 상시
- **근거:** 카드를 대고 10분이 지나도록 시작하지 않으면 그 카드는 없던 것으로 한다.
- **검증:** 시험: sched_on_a와 관계없이, 카드를 댄 주기를 0번째로 세어 6000번째 주기까지 user_a=5이고 6001번째 주기에 0이다. 6000번째 주기에 시작을 누르면 충전하고 6001번째이면 relay_a=0이다. 5000번째 주기에 같은 카드를 다시 대면 그때부터 6000번째 주기까지 user_a=5이다. 예약 시간 밖에서 시작까지 눌러 두면 20000주기 뒤에도 user_a=5이고 예약 시작 시각에 버튼 없이 relay_a=1이다
- **출처:** REQ-26, REQ-26-A1, REQ-25-A5, REQ-25-A8

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `auth_cnt_a == (auth_age_a if auth_keep_a else pend_age if bind_a else cycle(0))` | 증명됨 |

### CHG-072 예약용 인증 저장 (커넥터 A)

충전 제어기는 `booked_a`를, 같은 주기에 `auth_keep_a`이면서 직전 `booked_a`가 참이거나 `sched_on_a`와 `auth_held_a`가 모두 참이면 참으로, `sched_on_a`가 참이고 `user_a`가 0이 아니면서 `press_a`이거나 같은 주기의 `session_a`가 `Waiting`, `Queued`, `Joining`, `Paused`, `Charging` 중 하나이면 참으로, 모두 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 카드를 대고 시작까지 눌러 두면 10분과 관계없이 예약 시각에 충전하고, 다음 날 예약에도 카드를 다시 대지 않게 한다.
- **검증:** 시험: CHG-058, CHG-061, CHG-071의 시험으로 확인한다. 예약 충전 중 주인이 카드를 다시 대서 멈춘 뒤 다음 날 시작 시각이 되면 카드와 버튼 없이 relay_a=1, lock_a=1이다
- **출처:** REQ-26-A1, REQ-28-A2, REQ-25-A4, REQ-31-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(booked_a, (auth_keep_a and (pre(booked_a) or (sched_on_a and auth_held_a))) or (sched_on_a and user_a != 0 and (press_a or session_a in {'Waiting', 'Queued', 'Joining', 'Paused', 'Charging'})))` | 증명됨 |

### CHG-074 주인이 멈춘 뒤인지 저장 (커넥터 A)

충전 제어기는 `self_stop_a`를 같은 주기에 `auth_keep_a`이고 `session_a`가 `Charging`이 아니면서, `own_stop_a`이거나 직전 `self_stop_a`가 참이면 참으로, 아니면 거짓으로 해야 한다

- **분류:** 보안 · 필수 · EARS 상시
- **근거:** 주인이 스스로 멈춘 뒤에는 예약 시간 안이라도 시작 버튼만으로 충전되지 않게 한다.
- **검증:** 시험: 예약 시간 안에 충전 중 주인이 카드를 다시 대서 멈춘 뒤 카드 없이 시작을 누르면 relay_a=0이다. 카드를 다시 댔다 떼고 시작을 누르면 relay_a=1, lock_a=1이다. 카드를 댄 채 정지로 멈춘 뒤에는, 정지를 놓고 시작을 눌러도 relay_a=0이다. 다음 날 시작 시각이 되면 카드와 버튼 없이 relay_a=1이다
- **출처:** REQ-31-A3, REQ-31-A2, REQ-31-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(self_stop_a, auth_keep_a and session_a != 'Charging' and (own_stop_a or pre(self_stop_a)))` | 증명됨 |

### CHG-075 주인이 카드를 다시 댄 뒤 지난 시간 (커넥터 A)

충전 제어기는 `tap_age_a`를 같은 주기에 `own_stop_a`이면 6001로, `own_stop_a`가 아니고 `card_tap`이고 `card_id`가 직전 `user_a`와 같으면 0으로, 모두 아니면 직전 `tap_age_a`에 1을 더한 값(최대 6001)으로 해야 한다

- **분류:** 보안 · 필수 · EARS 상시
- **근거:** 주인이 멈춘 뒤 카드를 다시 대고 10분 안에 누른 시작만 받는다.
- **검증:** 시험: 예약 시간 안에 주인이 카드로 멈춘 뒤 카드를 다시 댄 주기를 0번째로 세어, 6000번째 주기에 시작을 누르면 relay_a=1이고 6001번째이면 relay_a=0이다
- **출처:** REQ-31-A4, REQ-31-A3, REQ-26

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `tap_age_a == (cycle(6001) if own_stop_a else cycle(0) if card_tap and card_id == pre(user_a) else min(pre(tap_age_a) + cycle(1), cycle(6001)))` | 증명됨 |

### CHG-073 예약 시각을 기다리던 중인지 저장 (커넥터 A)

충전 제어기는 `sched_ready_a`를 같은 주기의 `session_a`가 `Idle`이고 `plugged_a`이고 `sched_wait_a`이고 `user_a`가 0이 아니면 참으로, 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 예약 시각을 기다리던 차의 예약을 끄면 시작 버튼 없이 바로 충전하게 한다.
- **검증:** 시험: CHG-001의 시험으로 확인한다. 정지를 눌러 건너뛰기로 한 뒤 sched_on_a를 0으로 하면 relay_a=0이다
- **출처:** REQ-19-A12, REQ-19-A13, REQ-28-A4, REQ-25-A8

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(sched_ready_a, session_a == 'Idle' and plugged_a and sched_wait_a and user_a != 0)` | 증명됨 |

## 증명된 성질

| ID | 성질 | 식 | 판정 |
|---|---|---|---|
| CHG-P1 | 전기를 요구하는 차가 커넥터 A에 꽂혀 있지 않으면 A에 전기가 통하지 않고 전류를 주겠다고 알리지도 않는다 | `implies(car_a != 'Request', not relay_a and offer_a_da == dA(0))` | 증명됨 (1단계 귀납) |
| CHG-P2 | 커넥터 A에서 전기는 직전에 이미 충전 중으로 표시하고 있었거나, 시작 신호를 받아 기다리는 중 표시였거나(예약 시간을 기다리는 표시는 뺀다), 정지가 눌리지 않은 채 시작 버튼이 눌려 있고 직전 주기에는 시작이 눌리지 않았거나 정지가 눌려 있던 때, 예약 시각을 기다리던 차의 예약을 막 껐거나, 또는 예약이 켜져 있고 지금이 예약 시간 안이고 이번 예약 시간의 자동 시작이 끝나지 않은 때에만 통한다. 전기가 통하거나 시작을 받아 기다리거나 쉬는 동안에는 언제나 카드가 인증되어 있다 | `implies(relay_a, user_a != 0 and (pre(lamp_a) == 'LampCharging' or (pre(lamp_a) == 'LampWaiting' and pre(session_a) != 'Idle') or (start_btn_a and not stop_btn_a and (not pre(start_btn_a) or pre(stop_btn_a))) or (pre(sched_ready_a) and not sched_on_a) or (sched_on_a and ((clock_min >= sched_start_a_min and clock_min < sched_end_a_min) if sched_start_a_min <= sched_end_a_min else (clock_min >= sched_start_a_min or clock_min < sched_end_a_min)) and not sched_spent_a))) and implies(session_a in {'Waiting', 'Queued', 'Joining', 'Paused'}, user_a != 0)` | 증명됨 (2단계 귀납) |
| CHG-P3 | 커넥터 A에서 완료 표시는 차가 다 찬 동안에만, 그리고 그동안 늘 켜져 있고 그동안 전기가 통하지 않는다 | `iff(lamp_a == 'LampDone', car_a == 'Full') and implies(car_a == 'Full', not relay_a)` | 증명됨 (1단계 귀납) |
| CHG-P4 | 커넥터 A에서 정지 버튼이 눌린 주기에, 직전에 전기가 통하지 않았거나 리더에 A의 주인 카드가 있으면 전기가 통하지 않고 전류를 주겠다고 알리지도 않는다. 그때 예약이 켜져 있고 카드가 인증되어 있고 차가 꽂혀 있고 다 차지 않았으면, 예약 시간 안에서는 이번 예약 시간에, 밖에서는 다가오는 예약 시간에 저절로 시작하지 않기로 한다. 직전에 잠겨 있던 A에 주인 카드를 새로 댄 주기에는 정지 버튼과 관계없이 전기가 통하지 않고 잠금이 풀린다 | `implies(stop_btn_a and (not pre(relay_a) or card_id == pre(user_a)), not relay_a and offer_a_da == dA(0) and implies(sched_on_a and user_a != 0 and plugged_a, sched_spent_a)) and implies(card_id != 0 and card_id != pre(card_id) and card_id == pre(user_a) and pre(lock_a), not relay_a and offer_a_da == dA(0) and not lock_a)` | 증명됨 (2단계 귀납) |
| CHG-P5 | 커넥터 A에서 직전에 전기가 끊겨 있고 시작 신호를 받아 기다리는 중도 아니었으면(예약 시간만 기다리던 것은 넣는다), 시작 버튼이 눌려 있지 않거나 직전 주기부터 정지 없이 계속 눌려 있기만 한 때에는, 켜 둔 예약의 시간 안이고 직전에 이번 예약 시간의 자동 시작이 끝나지 않았던 때가 아니고 예약 시각을 기다리던 차의 예약을 막 끈 것도 아니면 전기가 통하지 않는다 | `implies(not pre(relay_a) and (pre(lamp_a) != 'LampWaiting' or pre(session_a) == 'Idle') and (not start_btn_a or (pre(start_btn_a) and not pre(stop_btn_a))) and not (pre(sched_ready_a) and not sched_on_a) and not (sched_on_a and ((clock_min >= sched_start_a_min and clock_min < sched_end_a_min) if sched_start_a_min <= sched_end_a_min else (clock_min >= sched_start_a_min or clock_min < sched_end_a_min)) and not pre(sched_spent_a)), not relay_a)` | 증명됨 (2단계 귀납) |
| CHG-P6 | 커넥터 A에서 차에 알려 주는 전류는 언제나 케이블이 버티는 값 이하이고, 내준 전류보다 1.0A 넘게 더 쓰는 상태가 50주기를 넘겨 이어진 주기에는 전기가 끊겨 있다 | `offer_a_da <= cable_a_da and implies(over_cnt_a > cycle(50), not relay_a)` | 증명됨 (1단계 귀납) |
| CHG-P7 | 커넥터 A에서 전기가 통하는 동안 알려 주는 전류는 다음 두 경우가 아니면 6A 이상이다. 첫째, 커넥터 B도 충전 중이거나 붙기 전 1초를 기다리는 중이고 집 한도(10.0A보다 작게 들어오면 20.0A)에서 마지막 정상값을 뺀 값이 12A보다 작으며, 알려 주는 전류가 그 절반(0.1A 아래 버림) 이상이다. 둘째, 직전에 충전 중인 커넥터가 있었고 그때 내준 전류보다 0.1A 이상 올라가는 중이다. 전기가 통하지 않으면 0이다 | `(offer_a_da == dA(0) if not relay_a else (offer_a_da >= dA(60) or (session_b in {'Charging', 'Joining'} and (dA(200) if home_limit_da < dA(100) else home_limit_da) - home_last_da < dA(120) and offer_a_da >= ((dA(200) if home_limit_da < dA(100) else home_limit_da) - home_last_da) // 2) or ((pre(relay_a) or pre(relay_b)) and offer_a_da >= max(pre(offer_a_da), pre(offer_b_da)) + dA(1))))` | 증명됨 (2단계 귀납) |
| CHG-P8 | 커넥터 A에서 기다린 시간이 600주기를 넘은 주기에는, 예약이 켜져 있지 않으면 전기가 통하지 않고, 잠겨 있지 않으면 기다리는 중 표시도 아니다 | `implies(wait_cnt_a > cycle(600) and not sched_on_a, not relay_a and (lock_a or lamp_a != 'LampWaiting'))` | 증명됨 (1단계 귀납) |
| CHG-P10 | 커넥터 A에 전기가 통하는 동안 A에 알려 주는 전류는 다음 중 하나이다. A의 케이블이 버티는 값과 같다. B가 함께 전류를 나눠 쓰는 중(충전 중이거나 붙기 전 1초를 기다리는 중)이고 B의 케이블이 버티는 값과 같다. 나눠 쓰는 커넥터 수를 곱하고 집의 다른 전류(마지막 정상값)를 더하면 집 한도(10.0A보다 작게 들어오면 20.0A)와 같거나 그보다 0.1A 작다. 직전에 충전 중인 커넥터가 있었고 그때 내준 전류보다 0.1A 이상 크다 | `implies(relay_a, offer_a_da == cable_a_da or (session_b in {'Charging', 'Joining'} and offer_a_da == cable_b_da) or ((2 * offer_a_da if session_b in {'Charging', 'Joining'} else offer_a_da) + home_last_da >= (dA(200) if home_limit_da < dA(100) else home_limit_da) - (dA(1) if session_b in {'Charging', 'Joining'} else dA(0))) or ((pre(relay_a) or pre(relay_b)) and offer_a_da >= max(pre(offer_a_da), pre(offer_b_da)) + dA(1)))` | 증명됨 (2단계 귀납) |
| CHG-P11 | 커넥터 A에서 직전에 전기가 통했고 차가 계속 요구하고, 정지가 눌리지 않았거나 리더에 A의 주인 카드가 없고, A의 주인 카드를 새로 댄 것이 아니고, 지난 600주기 안에 정상인 집 전류 측정값이 있었고, 한도(10.0A보다 작게 들어오면 20.0A)에서 그 마지막 정상값을 뺀 값이 6A 이상이면, 예약이 켜져 있는데 예약 시간 밖이거나, 과전류가 50주기를 넘겼거나 넘긴 것으로 본 때(두 대가 함께 충전 중에 스스로 제 몫을 넘겨 써 집 한도를 넘김)가 아닌 한 전기가 계속 통한다 | `implies(pre(relay_a) and car_a == 'Request' and not (stop_btn_a and card_id == pre(user_a)) and not (card_id != 0 and card_id != pre(card_id) and card_id == pre(user_a)) and home_bad_cnt <= cycle(600) and (dA(200) if home_limit_da < dA(100) else home_limit_da) - home_last_da >= dA(60) and over_cnt_a <= cycle(50) and not (sched_on_a and not ((clock_min >= sched_start_a_min and clock_min < sched_end_a_min) if sched_start_a_min <= sched_end_a_min else (clock_min >= sched_start_a_min or clock_min < sched_end_a_min))), relay_a)` | 증명됨 (2단계 귀납) |
| CHG-P12 | A가 시작 신호를 받아 기다리는 중 표시였고(예약 시간을 기다리는 표시는 뺀다) 차가 꽂혀 있고 다 차지 않았고 정지가 눌리지 않았고 잠긴 A에 주인 카드를 새로 댄 것이 아니고 켜 둔 예약의 시간 밖이 아니고 시작 신호가 없고 차를 기다린 시간이 600주기를 넘지 않았으면, 전기가 통하거나 계속 기다리는 중 표시이다. 그 가운데 차가 요구하고, 쉬는 동안 여유가 100주기 이어졌고, 가장 최근에 집 사정으로 쉬기 시작한 때부터 3000주기 이상 지난 주기에는 전기가 통하거나 붙기 전 1초를 기다리는 중이거나, 커넥터 B 때문에 차례를 기다리는 중이다. 붙기 전에 기다린 시간이 10주기가 되고 차가 요구하고 집에 남는 전류가 6A 이상이고 지난 600주기 안에 정상인 집 전류 측정값이 있었으면 전기가 통한다 | `implies(pre(lamp_a) == 'LampWaiting' and pre(session_a) != 'Idle' and plugged_a and not stop_btn_a and not release_a and not (sched_on_a and not ((clock_min >= sched_start_a_min and clock_min < sched_end_a_min) if sched_start_a_min <= sched_end_a_min else (clock_min >= sched_start_a_min or clock_min < sched_end_a_min))) and not start_sig_a and wait_cnt_a <= cycle(600), (relay_a or lamp_a == 'LampWaiting') and implies(car_a == 'Request' and resume_cnt_a >= cycle(100) and pre(rest_age1_a) + cycle(1) >= cycle(3000), relay_a or session_a == 'Joining' or hold_cnt_a > cycle(0)) and implies(car_a == 'Request' and join_cnt_a >= cycle(10) and home_room_da >= dA(60) and home_bad_cnt <= cycle(600), relay_a))` | 증명됨 (2단계 귀납) |
| CHG-P14 | A에 전기가 통하는데 B의 차가 충전을 요구하면서 기다리는 중 표시이면 다음 중 하나이다. B가 켜 둔 예약의 시간 밖이다. B의 충전이 끝났고 잠긴 채 카드나 시작을 기다린다. B가 정해진 차례(최대 6000주기)를 기다리는 중이다. B가 붙기 전 1초(10주기)를 아직 채우지 않았다. B가 쉬는 중이고 여유가 100주기 이어지지 않았거나, 1시간 안에 세 번째 쉼이라 3000주기를 아직 채우지 않았다. B가 과전류로 끊긴 바로 그 주기이다 | `implies(relay_a and car_b == 'Request' and lamp_b == 'LampWaiting', (sched_on_b and not ((clock_min >= sched_start_b_min and clock_min < sched_end_b_min) if sched_start_b_min <= sched_end_b_min else (clock_min >= sched_start_b_min or clock_min < sched_end_b_min))) or (session_b == 'Idle' and lock_b) or hold_cnt_b > cycle(0) or (session_b == 'Joining' and join_cnt_b < cycle(10)) or (session_b == 'Paused' and (resume_cnt_b < cycle(100) or (pre(long_rest_b) and pre(rest_age1_b) + cycle(1) < cycle(3000)))) or over_cnt_b > cycle(50))` | 증명됨 (1단계 귀납) |
| CHG-P15 | B에 전기가 통하는 중에 A가 새로 붙는 것은 A가 붙기 전에 10주기를 기다린 뒤뿐이고, A가 기다리는 동안 B에 알려 주는 전류의 두 배와 집의 다른 전류(마지막 정상값)를 더한 값은 집 한도(10.0A보다 작게 들어오면 20.0A) 이하이다 | `implies(pre(relay_b) and relay_b and not pre(relay_a) and relay_a, join_cnt_a >= cycle(10)) and implies(session_a == 'Joining' and relay_b, 2 * offer_b_da + home_last_da <= (dA(200) if home_limit_da < dA(100) else home_limit_da))` | 증명됨 (2단계 귀납) |
| CHG-P17 | 커넥터 A의 예약이 켜져 있고 지금 시각이 예약 시간(시작 시각이 된 분부터 끝 시각이 된 분 바로 앞까지. 끝 시각이 시작 시각보다 작으면 다음 날 끝 시각까지) 밖이면, 다른 입력과 관계없이 A에 전기가 통하지 않고 전류를 주겠다고 알리지도 않는다 | `implies(sched_on_a and not ((clock_min >= sched_start_a_min and clock_min < sched_end_a_min) if sched_start_a_min <= sched_end_a_min else (clock_min >= sched_start_a_min or clock_min < sched_end_a_min)), not relay_a and offer_a_da == dA(0))` | 증명됨 (1단계 귀납) |
| CHG-P18 | 커넥터 A의 예약이 켜져 있고 예약 시간 안이고, 차가 요구하고, 정지가 눌리지 않았고, 카드가 인증되어 있고, 이번 예약 시간의 자동 시작이 끝나지 않았으면, 전기가 통하거나 다음 중 하나이다. 커넥터 B에 전기가 통하는 중이고 A는 붙기 전 1초(10주기)를 아직 채우지 않았다. 커넥터 B가 충전 중이거나 기다리는 중 표시이고 A는 차례(최대 6000주기)를 기다리는 중이다. A가 쉬는 중이고, 집 전류 측정값이 이상하거나, 집에 남는 전류가 6A보다 작거나, 여유가 아직 100주기 이어지지 않았거나, 1시간 안에 세 번째 쉼이라 쉬기 시작한 때부터 3000주기를 아직 채우지 않았다 | `implies(sched_on_a and ((clock_min >= sched_start_a_min and clock_min < sched_end_a_min) if sched_start_a_min <= sched_end_a_min else (clock_min >= sched_start_a_min or clock_min < sched_end_a_min)) and car_a == 'Request' and not stop_btn_a and user_a != 0 and not sched_spent_a, relay_a or (session_a == 'Joining' and join_cnt_a < cycle(10) and relay_b) or (session_a in {'Queued', 'Paused'} and hold_cnt_a > cycle(0) and (relay_b or lamp_b == 'LampWaiting')) or (session_a == 'Paused' and (home_load_da < dA(0) or home_load_da > dA(1000) or (dA(200) if home_limit_da < dA(100) else home_limit_da) - home_load_da < dA(60) or resume_cnt_a < cycle(100) or (pre(long_rest_a) and pre(rest_age1_a) + cycle(1) < cycle(3000)))))` | 증명됨 (1단계 귀납) |
| CHG-P19 | 커넥터 A에서 직전에 전기가 통했고 리더에 A의 주인 카드가 없으면, 정지 버튼이 눌렸더라도 다음 가운데 하나가 아닌 한 전기가 계속 통한다. 차가 요구하지 않는다. 켜 둔 예약의 시간 밖이다. 과전류가 50주기를 넘겼거나 넘긴 것으로 보았다. 한도(10.0A보다 작게 들어오면 20.0A)에서 마지막 정상값을 뺀 값이 6A보다 작다. 정상인 집 전류 측정값이 600주기를 넘게 없었다 | `implies(pre(relay_a) and card_id != pre(user_a), relay_a or car_a != 'Request' or (sched_on_a and not ((clock_min >= sched_start_a_min and clock_min < sched_end_a_min) if sched_start_a_min <= sched_end_a_min else (clock_min >= sched_start_a_min or clock_min < sched_end_a_min))) or over_cnt_a > cycle(50) or (dA(200) if home_limit_da < dA(100) else home_limit_da) - home_last_da < dA(60) or home_bad_cnt > cycle(600))` | 증명됨 (2단계 귀납) |
| CHG-P22 | 커넥터 A를 주인이 멈춰 둔 상태이고 직전 session_a가 Idle이나 Done일 때(받아 둔 시작이 없을 때) 전기가 새로 통하는 것은, 그 뒤 주인이 카드를 다시 댄 지 6000주기(10분)를 넘기지 않았거나, 켜 둔 예약의 시간 안이고 직전에 이번 예약 시간의 자동 시작이 끝나지 않았거나, 예약 시각을 기다리던 차의 예약을 막 껐을 때뿐이다 | `implies(pre(self_stop_a) and pre(session_a) in {'Idle', 'Done'} and not pre(relay_a) and relay_a, tap_age_a <= cycle(6000) or (sched_on_a and ((clock_min >= sched_start_a_min and clock_min < sched_end_a_min) if sched_start_a_min <= sched_end_a_min else (clock_min >= sched_start_a_min or clock_min < sched_end_a_min)) and not pre(sched_spent_a)) or (pre(sched_ready_a) and not sched_on_a))` | 증명됨 (1단계 귀납) |
| CHG-P20 | 커넥터 A에 전기가 통하거나 A가 시작을 받아 기다리거나 쉬는 동안에는 등록된 카드(1~50)가 A에 인증되어 있다. A의 인증이 새로 생기거나 바뀐 주기에는, 그 카드를 지금 막 댔거나 10분(6000주기)이 지나지 않은 동안 받아 두고 있었다. 차가 없으면 인증도 없다 | `implies(relay_a or session_a in {'Waiting', 'Queued', 'Joining', 'Paused'}, user_a >= 1 and user_a <= 50) and implies(user_a != 0 and user_a != pre(user_a), (card_id == user_a and card_id != pre(card_seen)) or (pre(pend_card) == user_a and pre(pend_cnt) < cycle(6000))) and implies(car_a == 'NoCar', user_a == 0)` | 증명됨 (2단계 귀납) |
| CHG-P21 | 커넥터 A에 전기가 통하면 잠겨 있다. 잠겨 있으면 차가 꽂혀 있고 표시등은 충전 중이나 기다리는 중이며, 차가 다 찼을 때만 완료이다. 잠겨 있다가 풀리는 것은 A에 인증된 카드가 리더에 있거나 차가 없을 때뿐이다 | `implies(relay_a, lock_a) and implies(lock_a, car_a != 'NoCar' and (lamp_a in {'LampCharging', 'LampWaiting'} or (lamp_a == 'LampDone' and car_a == 'Full'))) and implies(pre(lock_a) and not lock_a, car_a == 'NoCar' or (card_id != 0 and card_id == pre(user_a)))` | 증명됨 (1단계 귀납) |

## 상황 예

솔버가 조건마다 경계의 안팎에서 고른 예이고, 마지막 칸은 사람이 확인했는지입니다. 빌드할 때마다 계약이 지금도 같은 결과를 내는지 다시 증명합니다.

| ID | 상황 | 결과 | 사람 확인 |
|---|---|---|---|
| CHG-A-S101 | 주인이 카드로 멈춘 차가 아님. 카드가 인증된 차. 예약 꺼짐. 커넥터 B는 비어 있음. 집 한도 40A, 집에서 10A 사용, 케이블 16A, 충전을 요구하는 차에서 시작을 새로 누름 → 전기가 통하고 16A를 알리며 충전 중 표시 (`car_a`=Request, `start_btn_a`=참, `pre(start_seen_a)`=거짓, `stop_btn_a`=거짓, `cable_a_da`=160, `home_limit_da`=400, `home_load_da`=100, `pre(session_a)`=Idle, `car_b`=NoCar, `sched_on_a`=거짓, `card_id`=0, `pre(user_a)`=5, `pre(lock_a)`=거짓, `pre(auth_cnt_a)`=100, `pre(self_stop_a)`=거짓) | `relay_a`=참, `offer_a_da`=160, `lamp_a`=LampCharging | 승인 · 담당자 · 2026-12-26 |
| CHG-A-S102 | 주인이 카드로 멈춘 차가 아님. 카드가 인증된 차. 예약 꺼짐. 꽂혔지만 준비 안 된 차에서 시작을 새로 누름 → 전기는 안 통하고 기다리는 중 표시 (`car_a`=NotReady, `start_btn_a`=참, `pre(start_seen_a)`=거짓, `stop_btn_a`=거짓, `pre(session_a)`=Idle, `sched_on_a`=거짓, `card_id`=0, `pre(user_a)`=5, `pre(lock_a)`=거짓, `pre(auth_cnt_a)`=100, `pre(self_stop_a)`=거짓) | `relay_a`=거짓, `offer_a_da`=0, `lamp_a`=LampWaiting | 승인 · 담당자 · 2026-12-26 |
| CHG-A-S103 | 카드가 인증된 차. 예약 꺼짐. 커넥터 B는 비어 있음. 집 한도 40A, 집에서 10A 사용. 시작을 누르고 기다린 지 30초째에 차가 충전을 요구함, 버튼은 아무도 안 누름 → 충전 시작 (`car_a`=Request, `start_btn_a`=거짓, `stop_btn_a`=거짓, `home_limit_da`=400, `home_load_da`=100, `pre(session_a)`=Waiting, `pre(wait_cnt_a)`=299, `car_b`=NoCar, `sched_on_a`=거짓, `card_id`=0, `pre(user_a)`=5, `pre(lock_a)`=거짓) | `relay_a`=참, `lamp_a`=LampCharging | 승인 · 담당자 · 2026-12-26 |
| CHG-A-S104 | 카드가 인증된 차. 예약 꺼짐. 충전하던 차가 준비 안 됨으로 돌아감, 버튼은 아무도 안 누름 → 바로 끊고 잠겨 있으므로 기다리는 중 표시 (`car_a`=NotReady, `start_btn_a`=거짓, `stop_btn_a`=거짓, `pre(session_a)`=Charging, `sched_on_a`=거짓, `card_id`=0, `pre(user_a)`=5, `pre(lock_a)`=참) | `relay_a`=거짓, `offer_a_da`=0, `lamp_a`=LampWaiting | 승인 · 담당자 · 2026-12-26 |
| CHG-A-S105 | 예약 꺼짐. 충전 중에 주인이 시작할 때부터 카드를 계속 댄 채 정지와 시작을 함께 누름 → 바로 끊고, 아직 잠겨 있으므로 기다리는 중 표시 (`car_a`=Request, `start_btn_a`=참, `stop_btn_a`=참, `pre(session_a)`=Charging, `sched_on_a`=거짓, `card_id`=5, `pre(user_a)`=5, `pre(lock_a)`=참, `pre(card_seen)`=5) | `relay_a`=거짓, `offer_a_da`=0, `lamp_a`=LampWaiting | 승인 · 담당자 · 2026-12-26 |
| CHG-A-S106 | 주인이 카드로 멈춘 차가 아님. 카드가 인증된 차. 예약 꺼짐. 커넥터 B는 비어 있음. 집 한도 40A, 집에서 10A 사용. 충전하기 전에 누른 정지 뒤 시작을 계속 누른 채 정지를 놓음, 차는 충전을 요구함 → 놓는 순간 다시 충전하고 충전 중 표시 (`car_a`=Request, `start_btn_a`=참, `pre(start_btn_a)`=참, `pre(stop_btn_a)`=참, `pre(start_seen_a)`=거짓, `stop_btn_a`=거짓, `home_limit_da`=400, `home_load_da`=100, `pre(session_a)`=Idle, `car_b`=NoCar, `sched_on_a`=거짓, `card_id`=0, `pre(user_a)`=5, `pre(lock_a)`=거짓, `pre(auth_cnt_a)`=100, `pre(self_stop_a)`=거짓) | `relay_a`=참, `lamp_a`=LampCharging | 승인 · 담당자 · 2026-12-26 |
| CHG-A-S107 | 예약 꺼짐. 완료되고 잠겨 있는 차가 꽂힌 채 다시 충전을 요구함, 버튼은 아무도 안 누름 → 충전하지 않고 기다리는 중 표시 (`car_a`=Request, `start_btn_a`=거짓, `stop_btn_a`=거짓, `pre(session_a)`=Done, `sched_on_a`=거짓, `card_id`=0, `pre(user_a)`=5, `pre(lock_a)`=참) | `relay_a`=거짓, `offer_a_da`=0, `lamp_a`=LampWaiting | 승인 · 담당자 · 2026-12-26 |
| CHG-A-S108 | 카드가 인증된 차. 예약 꺼짐. 16A를 내준 차가 17.7A를 쓴 것이 51주기째(5초를 넘김), 버튼은 아무도 안 누름 → 끊고 잠겨 있으므로 기다리는 중 표시 (`car_a`=Request, `start_btn_a`=거짓, `stop_btn_a`=거짓, `cable_a_da`=160, `pre(offer_a_da)`=160, `meas_a_da`=177, `pre(over_cnt_a)`=50, `pre(session_a)`=Charging, `sched_on_a`=거짓, `card_id`=0, `pre(user_a)`=5, `pre(lock_a)`=참) | `relay_a`=거짓, `offer_a_da`=0, `lamp_a`=LampWaiting | 승인 · 담당자 · 2026-12-26 |
| CHG-A-S109 | 카드가 인증된 차. 예약 꺼짐. 16A를 내준 차가 17.6A를 쓴 것이 51주기째(5초를 넘김), 버튼은 아무도 안 누름 → 끊고 잠겨 있으므로 기다리는 중 표시 (`car_a`=Request, `start_btn_a`=거짓, `stop_btn_a`=거짓, `cable_a_da`=160, `pre(offer_a_da)`=160, `meas_a_da`=176, `pre(over_cnt_a)`=50, `pre(session_a)`=Charging, `sched_on_a`=거짓, `card_id`=0, `pre(user_a)`=5, `pre(lock_a)`=참) | `relay_a`=거짓, `offer_a_da`=0, `lamp_a`=LampWaiting | 승인 · 담당자 · 2026-12-26 |
| CHG-A-S110 | 예약 꺼짐. 정전 뒤 전원이 돌아온 첫 주기, 충전을 요구하는 차가 꽂혀 있고 버튼은 아무도 안 누름 → 충전하지 않고 꽂힘 표시 (`car_a`=Request, `start_btn_a`=거짓, `pre(start_seen_a)`=참, `stop_btn_a`=거짓, `pre(session_a)`=Idle, `sched_on_a`=거짓, `pre(user_a)`=0, `pre(lock_a)`=거짓, `card_id`=0) | `relay_a`=거짓, `offer_a_da`=0, `lamp_a`=LampPlugged | 승인 · 담당자 · 2026-12-26 |
| CHG-A-S111 | 카드가 인증된 차. 예약 꺼짐. 커넥터 B는 비어 있음. 집 한도 40A, 집에서 10A 사용(여유 있음). 16A를 내준 차가 정확히 17.0A를 씀 → 오래 이어져도 끊지 않음 (`car_a`=Request, `stop_btn_a`=거짓, `cable_a_da`=160, `pre(offer_a_da)`=160, `meas_a_da`=170, `home_limit_da`=400, `home_load_da`=100, `pre(over_cnt_a)`=50, `pre(session_a)`=Charging, `car_b`=NoCar, `sched_on_a`=거짓, `card_id`=0, `pre(user_a)`=5, `pre(lock_a)`=참) | `relay_a`=참, `offer_a_da`=160, `lamp_a`=LampCharging | 승인 · 담당자 · 2026-12-26 |
| CHG-A-S112 | 카드가 인증된 차. 예약 꺼짐. 시작을 누르고 60초가 지난 뒤(601주기째) 차가 충전을 요구함, 버튼은 아무도 안 누름 → 충전하지 않고 꽂힘 표시 (`car_a`=Request, `start_btn_a`=거짓, `stop_btn_a`=거짓, `pre(session_a)`=Waiting, `pre(wait_cnt_a)`=600, `sched_on_a`=거짓, `card_id`=0, `pre(user_a)`=5, `pre(lock_a)`=거짓) | `relay_a`=거짓, `offer_a_da`=0, `lamp_a`=LampPlugged | 승인 · 담당자 · 2026-12-26 |
| CHG-A-S113 | 예약 꺼짐. 전원이 들어온 첫 주기에 시작 버튼이 이미 눌려 있음, 정지는 안 눌림, 차는 충전을 요구함 → 충전하지 않고 꽂힘 표시 (`car_a`=Request, `start_btn_a`=참, `pre(start_seen_a)`=참, `stop_btn_a`=거짓, `pre(session_a)`=Idle, `sched_on_a`=거짓, `pre(user_a)`=0, `pre(lock_a)`=거짓, `card_id`=0) | `relay_a`=거짓, `offer_a_da`=0, `lamp_a`=LampPlugged | 승인 · 담당자 · 2026-12-26 |
| CHG-A-S114 | 주인이 카드로 멈춘 차가 아님. 카드가 인증된 차. 예약 꺼짐. 준비 안 된 차에서 시작을 누른 채 정지를 놓음 → 전기는 안 통하고 기다리는 중 표시(60초) (`car_a`=NotReady, `start_btn_a`=참, `pre(stop_btn_a)`=참, `pre(start_seen_a)`=거짓, `stop_btn_a`=거짓, `pre(session_a)`=Idle, `sched_on_a`=거짓, `card_id`=0, `pre(user_a)`=5, `pre(lock_a)`=거짓, `pre(auth_cnt_a)`=100, `pre(self_stop_a)`=거짓) | `relay_a`=거짓, `offer_a_da`=0, `lamp_a`=LampWaiting | 승인 · 담당자 · 2026-12-26 |
| CHG-A-S115 | 카드가 인증된 차. 예약 꺼짐. 기다린 지 50초째에 시작을 다시 누름, 차는 아직 준비 안 됨 → 60초를 처음부터 다시 셈 (`car_a`=NotReady, `start_btn_a`=참, `pre(start_seen_a)`=거짓, `stop_btn_a`=거짓, `pre(session_a)`=Waiting, `pre(wait_cnt_a)`=499, `sched_on_a`=거짓, `card_id`=0, `pre(user_a)`=5, `pre(lock_a)`=거짓, `pre(self_stop_a)`=거짓) | `lamp_a`=LampWaiting, `wait_cnt_a`=0 | 승인 · 담당자 · 2026-12-26 |
| CHG-A-S116 | 카드가 인증된 차. 예약 꺼짐. 커넥터 B는 비어 있음. 집 한도 40A, 케이블 32A로 충전 중에 집에서 쓰는 전류가 25A가 됨 → 바로 15A로 줄여 알리고 계속 충전 (`car_a`=Request, `stop_btn_a`=거짓, `cable_a_da`=320, `home_limit_da`=400, `home_load_da`=250, `meas_a_da`=300, `pre(offer_a_da)`=300, `pre(over_cnt_a)`=0, `pre(session_a)`=Charging, `pre(home_share_da)`=300, `car_b`=NoCar, `sched_on_a`=거짓, `card_id`=0, `pre(user_a)`=5, `pre(lock_a)`=참) | `relay_a`=참, `offer_a_da`=150, `lamp_a`=LampCharging | 승인 · 담당자 · 2026-12-26 |
| CHG-A-S117 | 카드가 인증된 차. 예약 꺼짐. 커넥터 B는 비어 있음. 집 한도 40A, 충전 중에 집에서 34.0A를 써서 정확히 6.0A가 남음 → 6.0A로 줄여 계속 충전 (`car_a`=Request, `stop_btn_a`=거짓, `cable_a_da`=320, `home_limit_da`=400, `home_load_da`=340, `pre(over_cnt_a)`=0, `pre(session_a)`=Charging, `car_b`=NoCar, `pre(home_share_da)`=200, `pre(offer_a_da)`=200, `pre(session_b)`=Idle, `sched_on_a`=거짓, `card_id`=0, `pre(user_a)`=5, `pre(lock_a)`=참) | `relay_a`=참, `offer_a_da`=60, `lamp_a`=LampCharging | 승인 · 담당자 · 2026-12-26 |
| CHG-A-S118 | 카드가 인증된 차. 예약 꺼짐, 커넥터 B는 비어 있음. 집 한도 40A, 충전 중에 집에서 34.1A를 써서 5.9A가 남음 → 바로 끊고 기다리는 중 표시 (`car_a`=Request, `stop_btn_a`=거짓, `cable_a_da`=320, `home_limit_da`=400, `home_load_da`=341, `pre(over_cnt_a)`=0, `pre(session_a)`=Charging, `sched_on_a`=거짓, `car_b`=NoCar, `pre(session_b)`=Idle, `card_id`=0, `pre(user_a)`=5, `pre(lock_a)`=참) | `relay_a`=거짓, `offer_a_da`=0, `lamp_a`=LampWaiting | 승인 · 담당자 · 2026-12-26 |
| CHG-A-S119 | 주인이 카드로 멈춘 차가 아님. 카드가 인증된 차. 예약 꺼짐. 집 한도 40A, 집에서 36A를 쓰는 중에 시작을 새로 누름 → 전기는 안 통하고 기다리는 중 표시 (`car_a`=Request, `start_btn_a`=참, `pre(start_seen_a)`=거짓, `stop_btn_a`=거짓, `cable_a_da`=320, `home_limit_da`=400, `home_load_da`=360, `pre(session_a)`=Idle, `sched_on_a`=거짓, `card_id`=0, `pre(user_a)`=5, `pre(lock_a)`=거짓, `pre(auth_cnt_a)`=100, `pre(self_stop_a)`=거짓) | `relay_a`=거짓, `offer_a_da`=0, `lamp_a`=LampWaiting | 승인 · 담당자 · 2026-12-26 |
| CHG-A-S120 | 카드가 인증된 차. 예약 꺼짐. 커넥터 B는 비어 있음. 쉬던 중 20A가 남는 상태가 10초째 이어짐(집 한도 40A, 케이블 32A, 1시간 안에 세 번째 쉼은 아님), 버튼은 아무도 안 누름 → 저절로 20A로 다시 충전 (`car_a`=Request, `start_btn_a`=거짓, `stop_btn_a`=거짓, `cable_a_da`=320, `home_limit_da`=400, `home_load_da`=200, `pre(resume_cnt_a)`=99, `pre(long_rest_a)`=거짓, `pre(session_a)`=Paused, `car_b`=NoCar, `sched_on_a`=거짓, `card_id`=0, `pre(user_a)`=5) | `relay_a`=참, `offer_a_da`=200, `lamp_a`=LampCharging | 승인 · 담당자 · 2026-12-26 |
| CHG-A-S121 | 카드가 인증된 차. 예약 꺼짐. 쉬던 중 20A가 남은 지 5초째, 버튼은 아무도 안 누름 → 아직 쉬고 기다리는 중 표시 (`car_a`=Request, `start_btn_a`=거짓, `stop_btn_a`=거짓, `cable_a_da`=320, `home_limit_da`=400, `home_load_da`=200, `pre(resume_cnt_a)`=49, `pre(session_a)`=Paused, `sched_on_a`=거짓, `card_id`=0, `pre(user_a)`=5) | `relay_a`=거짓, `offer_a_da`=0, `lamp_a`=LampWaiting | 승인 · 담당자 · 2026-12-26 |
| CHG-A-S122 | 카드가 인증된 차. 예약 꺼짐. 커넥터 B는 비어 있음. 집 한도 40A, 케이블 32A, 마지막 정상값 25A로 충전 중 집 전류 센서가 이상한 값(-0.1A)을 낸 지 60초째 → 마지막 정상값으로 15A로 계속 충전 (`car_a`=Request, `stop_btn_a`=거짓, `cable_a_da`=320, `home_limit_da`=400, `home_load_da`=-1, `pre(home_last_da)`=250, `pre(home_bad_cnt)`=599, `pre(over_cnt_a)`=0, `pre(session_a)`=Charging, `pre(home_share_da)`=150, `car_b`=NoCar, `pre(session_b)`=Idle, `sched_on_a`=거짓, `card_id`=0, `pre(user_a)`=5, `pre(lock_a)`=참) | `relay_a`=참, `offer_a_da`=150, `lamp_a`=LampCharging | 승인 · 담당자 · 2026-12-26 |
| CHG-A-S123 | 카드가 인증된 차. 예약 꺼짐. 커넥터 B는 비어 있음. 집 한도 40A, 집에서 24A, 케이블 16A, 차에 16A를 내줬는데 16.5A를 써서 합이 40.5A인 것이 5초를 넘김 → 1.0A까지는 괜찮으므로 계속 충전하고 충전 중 표시 (`car_a`=Request, `start_btn_a`=거짓, `stop_btn_a`=거짓, `cable_a_da`=160, `pre(offer_a_da)`=160, `meas_a_da`=165, `home_limit_da`=400, `home_load_da`=240, `pre(over_cnt_a)`=50, `pre(session_a)`=Charging, `pre(home_share_da)`=160, `car_b`=NoCar, `sched_on_a`=거짓, `card_id`=0, `pre(user_a)`=5, `pre(lock_a)`=참) | `relay_a`=참, `offer_a_da`=160, `lamp_a`=LampCharging | 승인 · 담당자 · 2026-12-26 |
| CHG-A-S124 | 카드가 인증된 차. 예약 꺼짐. 전류가 모자라 쉬는 중에 차가 준비 안 됨으로 바뀜, 버튼은 아무도 안 누름 → 요청을 유지하고 계속 기다리는 중 표시 (`car_a`=NotReady, `start_btn_a`=거짓, `stop_btn_a`=거짓, `pre(session_a)`=Paused, `sched_on_a`=거짓, `card_id`=0, `pre(user_a)`=5) | `relay_a`=거짓, `offer_a_da`=0, `lamp_a`=LampWaiting | 승인 · 담당자 · 2026-12-26 |
| CHG-A-S125 | 카드가 인증된 차. 예약 꺼짐. 커넥터 B는 비어 있음. 15A로 충전 중(케이블 32A)에 집에서 쓰던 것이 꺼져 30A가 남음 → 0.1초 뒤 15.1A, 1초 뒤 16A로 1초에 1.0A씩 올림 (`car_a`=Request, `stop_btn_a`=거짓, `cable_a_da`=320, `home_limit_da`=400, `home_load_da`=100, `pre(over_cnt_a)`=0, `meas_a_da`=150, `pre(offer_a_da)`=150, `pre(session_a)`=Charging, `pre(home_share_da)`=150, `car_b`=NoCar, `sched_on_a`=거짓, `card_id`=0, `pre(user_a)`=5, `pre(lock_a)`=참) | `relay_a`=참, `offer_a_da`=151, `lamp_a`=LampCharging | 승인 · 담당자 · 2026-12-26 |
| CHG-A-S126 | 카드가 인증된 차. 예약 꺼짐, 커넥터 B는 비어 있음. 충전 중 집 전류 센서가 이상한 지 60초를 넘김(60.1초째) → 끊고 기다리는 중 표시 (`car_a`=Request, `stop_btn_a`=거짓, `home_load_da`=-1, `pre(home_bad_cnt)`=600, `pre(over_cnt_a)`=0, `pre(session_a)`=Charging, `sched_on_a`=거짓, `car_b`=NoCar, `pre(session_b)`=Idle, `card_id`=0, `pre(user_a)`=5, `pre(lock_a)`=참) | `relay_a`=거짓, `offer_a_da`=0, `lamp_a`=LampWaiting | 승인 · 담당자 · 2026-12-26 |
| CHG-A-S127 | 주인이 카드로 멈춘 차가 아님. 카드가 인증된 차. 예약 꺼짐. 커넥터 B는 비어 있음. 집 전류 센서가 이상한 지 10초째에 시작을 새로 누름 → 충전하지 않고 기다리는 중 표시 (`car_a`=Request, `start_btn_a`=참, `pre(start_seen_a)`=거짓, `stop_btn_a`=거짓, `home_load_da`=-1, `pre(home_bad_cnt)`=99, `pre(home_last_da)`=100, `home_limit_da`=400, `pre(session_a)`=Idle, `car_b`=NoCar, `sched_on_a`=거짓, `card_id`=0, `pre(user_a)`=5, `pre(lock_a)`=거짓, `pre(auth_cnt_a)`=100, `pre(self_stop_a)`=거짓) | `relay_a`=거짓, `offer_a_da`=0, `lamp_a`=LampWaiting | 승인 · 담당자 · 2026-12-26 |
| CHG-A-S128 | 카드가 인증된 차. 예약 꺼짐. 커넥터 B는 비어 있음. 1시간 안에 세 번째로 쉬는 중, 쉰 지 4분째이고 20A가 남은 지 1분이 넘음 → 아직 쉼 (`car_a`=Request, `start_btn_a`=거짓, `stop_btn_a`=거짓, `home_limit_da`=400, `home_load_da`=200, `pre(resume_cnt_a)`=100, `pre(long_rest_a)`=참, `pre(rest_age1_a)`=2399, `pre(session_a)`=Paused, `car_b`=NoCar, `sched_on_a`=거짓, `card_id`=0, `pre(user_a)`=5) | `relay_a`=거짓, `offer_a_da`=0, `lamp_a`=LampWaiting | 승인 · 담당자 · 2026-12-26 |
| CHG-A-S129 | 카드가 인증된 차. 예약 꺼짐. 커넥터 B는 비어 있음. 1시간 안에 세 번째로 쉬는 중, 쉬기 시작한 지 5분이 되었고 20A가 남은 지 1분이 넘음(케이블 32A) → 저절로 20A로 충전 (`car_a`=Request, `start_btn_a`=거짓, `stop_btn_a`=거짓, `cable_a_da`=320, `home_limit_da`=400, `home_load_da`=200, `pre(resume_cnt_a)`=100, `pre(long_rest_a)`=참, `pre(rest_age1_a)`=2999, `pre(session_a)`=Paused, `car_b`=NoCar, `sched_on_a`=거짓, `card_id`=0, `pre(user_a)`=5) | `relay_a`=참, `offer_a_da`=200, `lamp_a`=LampCharging | 승인 · 담당자 · 2026-12-26 |
| CHG-A-S130 | 예약 꺼짐. 충전하다가 전류가 모자라 쉬는 중에 시작을 새로 누름(20A가 남아 있어도) → 요청을 취소하고, 잠겨 있으므로 기다리는 중 표시 (`car_a`=Request, `start_btn_a`=참, `pre(start_seen_a)`=거짓, `stop_btn_a`=거짓, `home_limit_da`=400, `home_load_da`=200, `pre(session_a)`=Paused, `sched_on_a`=거짓, `card_id`=0, `pre(user_a)`=5, `pre(lock_a)`=참, `pre(self_stop_a)`=거짓) | `relay_a`=거짓, `offer_a_da`=0, `lamp_a`=LampWaiting | 승인 · 담당자 · 2026-12-26 |
| CHG-A-S131 | 주인이 카드로 멈춘 차가 아님. 카드가 인증된 차. 예약 꺼짐. 커넥터 B는 비어 있음. 집 한도 값이 8A로 들어옴, 집에서 5A 사용, 케이블 32A, 시작을 새로 누름 → 한도를 20A로 보고 15A로 충전 (`car_a`=Request, `start_btn_a`=참, `pre(start_seen_a)`=거짓, `stop_btn_a`=거짓, `cable_a_da`=320, `home_limit_da`=80, `home_load_da`=50, `pre(session_a)`=Idle, `car_b`=NoCar, `sched_on_a`=거짓, `card_id`=0, `pre(user_a)`=5, `pre(lock_a)`=거짓, `pre(auth_cnt_a)`=100, `pre(self_stop_a)`=거짓) | `relay_a`=참, `offer_a_da`=150, `lamp_a`=LampCharging | 승인 · 담당자 · 2026-12-26 |
| CHG-A-S132 | 카드가 인증된 차. 예약 꺼짐. 집 한도 40A, 집에서 20A로 늘어 차에 20A로 줄이라고 알렸는데 32A를 계속 쓴 것이 5초를 넘김, 버튼은 아무도 안 누름 → 끊고 끝내며 잠겨 있으므로 기다리는 중 표시 (`car_a`=Request, `start_btn_a`=거짓, `stop_btn_a`=거짓, `cable_a_da`=320, `pre(offer_a_da)`=200, `meas_a_da`=320, `home_limit_da`=400, `home_load_da`=200, `pre(over_cnt_a)`=50, `pre(session_a)`=Charging, `sched_on_a`=거짓, `card_id`=0, `pre(user_a)`=5, `pre(lock_a)`=참) | `relay_a`=거짓, `offer_a_da`=0, `lamp_a`=LampWaiting | 승인 · 담당자 · 2026-12-26 |
| CHG-A-S201 | 카드가 인증된 차. A의 예약 23시~7시. 차를 꽂아 두고 낮 12시에 시작 버튼을 새로 누름 → 충전하지 않고 기다리는 중 표시 (`sched_on_a`=참, `sched_start_a_min`=1380, `sched_end_a_min`=420, `clock_min`=720, `car_a`=Request, `start_btn_a`=참, `pre(start_seen_a)`=거짓, `stop_btn_a`=거짓, `pre(session_a)`=Idle, `pre(sched_spent_a)`=거짓, `card_id`=0, `pre(user_a)`=5, `pre(lock_a)`=거짓, `pre(booked_a)`=참) | `relay_a`=거짓, `offer_a_da`=0, `lamp_a`=LampWaiting | 승인 · 담당자 · 2026-12-26 |
| CHG-A-S202 | 카드가 인증된 차. A의 예약 23시~7시. 커넥터 B는 비어 있음. 집 한도 40A, 집에서 10A, 케이블 32A. 23시가 됨, 버튼은 아무도 안 누름 → 바로 30A로 충전 (`sched_on_a`=참, `sched_start_a_min`=1380, `sched_end_a_min`=420, `car_b`=NoCar, `pre(session_b)`=Idle, `sched_on_b`=거짓, `start_btn_a`=거짓, `stop_btn_a`=거짓, `home_limit_da`=400, `home_load_da`=100, `clock_min`=1380, `cable_a_da`=320, `car_a`=Request, `pre(session_a)`=Idle, `pre(sched_spent_a)`=거짓, `pre(over_cnt_a)`=0, `card_id`=0, `pre(user_a)`=5, `pre(lock_a)`=거짓, `pre(booked_a)`=참) | `relay_a`=참, `offer_a_da`=300, `lamp_a`=LampCharging | 승인 · 담당자 · 2026-12-26 |
| CHG-A-S203 | 카드가 인증된 차. A의 예약 23시~7시. 충전 중에 아침 7시가 됨(차는 아직 덜 참) → 바로 끊고, 다음 날 밤을 기다리므로 기다리는 중 표시 (`sched_on_a`=참, `sched_start_a_min`=1380, `sched_end_a_min`=420, `clock_min`=420, `car_a`=Request, `stop_btn_a`=거짓, `pre(session_a)`=Charging, `pre(sched_spent_a)`=거짓, `pre(sched_prev_a)`=참, `card_id`=0, `pre(user_a)`=5, `pre(lock_a)`=참) | `relay_a`=거짓, `offer_a_da`=0, `lamp_a`=LampWaiting | 승인 · 담당자 · 2026-12-26 |
| CHG-A-S204 | 카드가 인증된 차. A의 예약 23시~7시. 23시부터 집에서 35A를 써서 5A만 남은 채 10분이 넘음(집 한도 40A) → 집 한도를 지키느라 충전하지 않고 기다리는 중 표시 (`sched_on_a`=참, `sched_start_a_min`=1380, `sched_end_a_min`=420, `start_btn_a`=거짓, `stop_btn_a`=거짓, `clock_min`=1391, `car_a`=Request, `home_limit_da`=400, `home_load_da`=350, `pre(session_a)`=Paused, `pre(sched_spent_a)`=거짓, `card_id`=0, `pre(user_a)`=5) | `relay_a`=거짓, `offer_a_da`=0, `lamp_a`=LampWaiting | 승인 · 담당자 · 2026-12-26 |
| CHG-A-S205 | 카드가 인증된 차. A의 예약 23시~7시. 새벽 2시에 버튼 없이 충전하던 차가 준비 안 됨으로 바뀜 → 바로 끊고 그 충전은 끝나며 잠겨 있으므로 기다리는 중 표시. 차가 다시 요구해도 시작을 눌러야 함 (`sched_on_a`=참, `sched_start_a_min`=1380, `sched_end_a_min`=420, `start_btn_a`=거짓, `stop_btn_a`=거짓, `clock_min`=120, `car_a`=NotReady, `pre(session_a)`=Charging, `pre(sched_spent_a)`=거짓, `pre(over_cnt_a)`=0, `meas_a_da`=0, `card_id`=0, `pre(user_a)`=5, `pre(lock_a)`=참) | `relay_a`=거짓, `offer_a_da`=0, `lamp_a`=LampWaiting, `sched_spent_a`=참 | 승인 · 담당자 · 2026-12-26 |
| CHG-A-S206 | A의 예약 23시~7시. 새벽 2시에 주인이 카드를 다시 대서 멈췄고 1분 뒤 버튼은 아무도 안 누름 → 그날 밤에는 저절로 다시 충전하지 않고 꽂힘 표시 (`sched_on_a`=참, `sched_start_a_min`=1380, `sched_end_a_min`=420, `start_btn_a`=거짓, `stop_btn_a`=거짓, `clock_min`=121, `car_a`=Request, `pre(session_a)`=Idle, `pre(sched_spent_a)`=참, `card_id`=0, `pre(user_a)`=5, `pre(lock_a)`=거짓, `pre(booked_a)`=참) | `relay_a`=거짓, `offer_a_da`=0, `lamp_a`=LampPlugged | 승인 · 담당자 · 2026-12-26 |
| CHG-A-S208 | 카드가 인증된 차. A의 예약 23시~7시. 새벽 2시에 차가 내준 전류보다 1.0A 넘게 더 쓴 것이 5초를 넘김, 버튼은 아무도 안 누름 → 끊고 잠겨 있으므로 기다리는 중 표시. 그날 밤에는 저절로 다시 충전하지 않음 (`sched_on_a`=참, `sched_start_a_min`=1380, `sched_end_a_min`=420, `start_btn_a`=거짓, `stop_btn_a`=거짓, `clock_min`=120, `car_a`=Request, `pre(session_a)`=Charging, `pre(offer_a_da)`=160, `meas_a_da`=200, `pre(over_cnt_a)`=50, `card_id`=0, `pre(user_a)`=5, `pre(lock_a)`=참) | `relay_a`=거짓, `offer_a_da`=0, `lamp_a`=LampWaiting, `sched_spent_a`=참 | 승인 · 담당자 · 2026-12-26 |
| CHG-A-S209 | 카드가 인증된 차. A의 예약 23시~7시. 저녁 8시에 기다리던 차에서 정지를 누름 → 다가오는 밤은 건너뛰기로 하고 꽂힘 표시 (`sched_on_a`=참, `sched_start_a_min`=1380, `sched_end_a_min`=420, `clock_min`=1200, `car_a`=Request, `stop_btn_a`=참, `start_btn_a`=거짓, `pre(session_a)`=Idle, `pre(sched_spent_a)`=거짓, `card_id`=0, `pre(user_a)`=5, `pre(lock_a)`=거짓, `pre(booked_a)`=참) | `relay_a`=거짓, `offer_a_da`=0, `lamp_a`=LampPlugged, `sched_spent_a`=참 | 승인 · 담당자 · 2026-12-26 |
| CHG-A-S210 | 카드가 인증된 차. A의 예약 23시~7시. 건너뛰기로 한 밤이 지나 아침 7시가 됨, 버튼은 아무도 안 누름 → 다시 다음 밤을 기다리는 중 표시 (`sched_on_a`=참, `sched_start_a_min`=1380, `sched_end_a_min`=420, `start_btn_a`=거짓, `stop_btn_a`=거짓, `clock_min`=420, `car_a`=Request, `pre(session_a)`=Idle, `pre(sched_spent_a)`=참, `pre(sched_prev_a)`=참, `card_id`=0, `pre(user_a)`=5, `pre(lock_a)`=거짓, `pre(booked_a)`=참) | `relay_a`=거짓, `offer_a_da`=0, `lamp_a`=LampWaiting, `sched_spent_a`=거짓 | 승인 · 담당자 · 2026-12-26 |
| CHG-A-S301 | 카드가 없는 차. 여유가 충분한데 시작 버튼만 새로 누름 → 충전하지 않고 꽂힘 표시 (`car_a`=Request, `car_b`=NoCar, `start_btn_a`=참, `stop_btn_a`=거짓, `sched_on_a`=거짓, `pre(start_seen_a)`=거짓, `card_id`=0, `pre(user_a)`=0, `pre(pend_card)`=0, `pre(session_a)`=Idle, `pre(lock_a)`=거짓, `home_load_da`=100, `home_limit_da`=400) | `relay_a`=거짓, `user_a`=0, `lamp_a`=LampPlugged | 승인 · 담당자 · 2026-12-26 |
| CHG-A-S302 | 5번 카드로 충전 중(여유 충분). 이웃이 자기 6번 카드를 대고 정지를 누름 → 계속 충전하고 잠긴 채 충전 중 표시 (`car_a`=Request, `car_b`=NoCar, `start_btn_a`=거짓, `stop_btn_a`=참, `sched_on_a`=거짓, `pre(session_a)`=Charging, `pre(user_a)`=5, `pre(lock_a)`=참, `home_limit_da`=400, `home_load_da`=100, `pre(offer_a_da)`=160, `meas_a_da`=160, `pre(over_cnt_a)`=0, `pre(card_seen)`=0, `card_id`=6) | `relay_a`=참, `lock_a`=참, `lamp_a`=LampCharging, `user_a`=5 | 승인 · 담당자 · 2026-12-26 |
| CHG-A-S303 | 예약 꺼짐. 5번 카드로 충전 중. 5번 카드를 다시 댐 → 바로 끊고 잠금을 풀고 인증을 지우며 꽂힘 표시 (`car_a`=Request, `car_b`=NoCar, `start_btn_a`=거짓, `stop_btn_a`=거짓, `sched_on_a`=거짓, `pre(session_a)`=Charging, `pre(user_a)`=5, `pre(lock_a)`=참, `home_limit_da`=400, `home_load_da`=100, `pre(offer_a_da)`=160, `meas_a_da`=160, `pre(over_cnt_a)`=0, `pre(card_seen)`=0, `card_id`=5, `pre(pend_card)`=0, `pre(booked_a)`=거짓) | `relay_a`=거짓, `lock_a`=거짓, `user_a`=0, `lamp_a`=LampPlugged | 승인 · 담당자 · 2026-12-26 |
| CHG-A-S304 | 5번 카드로 충전하던 차가 다 참, 카드는 안 댐 → 끊고 완료 표시, 잠금은 그대로 (`pre(session_a)`=Charging, `pre(user_a)`=5, `pre(lock_a)`=참, `home_limit_da`=400, `home_load_da`=100, `pre(offer_a_da)`=160, `meas_a_da`=160, `pre(over_cnt_a)`=0, `pre(card_seen)`=0, `car_a`=Full, `card_id`=0) | `relay_a`=거짓, `lock_a`=참, `lamp_a`=LampDone | 승인 · 담당자 · 2026-12-26 |
| CHG-A-S305 | A의 예약 23시~7시. 새벽 2시에 충전하던 차에서 주인이 카드를 다시 댐 → 바로 끊고 풀며 꽂힘 표시. 그날 밤은 저절로 충전하지 않고, 인증은 남아 다음 날 밤에는 저절로 충전함 (`sched_on_a`=참, `sched_start_a_min`=1380, `sched_end_a_min`=420, `car_a`=Request, `start_btn_a`=거짓, `stop_btn_a`=거짓, `pre(user_a)`=5, `pre(booked_a)`=참, `pre(card_seen)`=0, `clock_min`=120, `card_id`=5, `pre(lock_a)`=참, `pre(session_a)`=Charging) | `relay_a`=거짓, `lock_a`=거짓, `user_a`=5, `lamp_a`=LampPlugged, `sched_spent_a`=참 | 승인 · 담당자 · 2026-12-26 |
| CHG-A-S306 | A의 예약 23시~7시. 덜 찬 채 끝나 잠겨 있는 차에서 아침 8시에 주인이 카드를 다시 댐 → 잠금만 풀리고 기다리는 중 표시. 꽂아 두면 그날 밤 저절로 충전함 (`sched_on_a`=참, `sched_start_a_min`=1380, `sched_end_a_min`=420, `car_a`=Request, `start_btn_a`=거짓, `stop_btn_a`=거짓, `pre(user_a)`=5, `pre(booked_a)`=참, `pre(card_seen)`=0, `clock_min`=480, `card_id`=5, `pre(lock_a)`=참, `pre(session_a)`=Idle, `pre(sched_spent_a)`=거짓) | `relay_a`=거짓, `lock_a`=거짓, `user_a`=5, `lamp_a`=LampWaiting, `sched_spent_a`=거짓 | 승인 · 담당자 · 2026-12-26 |
| CHG-A-S307 | 낮에 예약 시각을 기다리던, 카드를 대 둔 차의 예약을 끔(커넥터 B는 비어 있고 30A 남음) → 버튼 없이 바로 충전하고 잠금 (`car_a`=Request, `car_b`=NoCar, `start_btn_a`=거짓, `stop_btn_a`=거짓, `sched_on_a`=거짓, `home_limit_da`=400, `home_load_da`=100, `card_id`=0, `pre(user_a)`=5, `pre(booked_a)`=참, `pre(sched_ready_a)`=참, `pre(session_a)`=Idle, `pre(over_cnt_a)`=0) | `relay_a`=참, `lock_a`=참, `lamp_a`=LampCharging | 승인 · 담당자 · 2026-12-26 |
| CHG-A-S308 | 예약 꺼짐. 5번 카드로 충전하다가 전류가 모자라 쉬는 중에 카드 없는 사람이 정지를 누름 → 요청은 취소되고, 잠긴 채 기다리는 중 표시 (`car_a`=Request, `car_b`=NoCar, `start_btn_a`=거짓, `stop_btn_a`=참, `sched_on_a`=거짓, `card_id`=0, `pre(user_a)`=5, `pre(lock_a)`=참, `pre(session_a)`=Paused) | `session_a`=Idle, `relay_a`=거짓, `lock_a`=참, `lamp_a`=LampWaiting | 승인 · 담당자 · 2026-12-26 |
| CHG-A-S309 | A의 예약 23시~7시. 저녁 8시에 카드만 대고 시작을 안 누른 채 10분이 지남 → 카드를 지우고 꽂힘 표시. 그날 밤 충전하지 않음 (`sched_on_a`=참, `sched_start_a_min`=1380, `sched_end_a_min`=420, `car_a`=Request, `start_btn_a`=거짓, `stop_btn_a`=거짓, `pre(user_a)`=5, `pre(booked_a)`=거짓, `pre(card_seen)`=0, `clock_min`=1210, `car_b`=NoCar, `card_id`=0, `pre(auth_cnt_a)`=6000, `pre(lock_a)`=거짓, `pre(session_a)`=Idle, `pre(pend_card)`=0) | `user_a`=0, `relay_a`=거짓, `lamp_a`=LampPlugged | 승인 · 담당자 · 2026-12-26 |
| CHG-A-S401 | A의 예약 23시~7시. 새벽 2시에 주인이 카드를 다시 대서 멈춘 차에서, 카드 없이 누가 시작을 새로 누름 → 충전하지 않고 꽂힘 표시 (`sched_on_a`=참, `sched_start_a_min`=1380, `sched_end_a_min`=420, `car_a`=Request, `start_btn_a`=참, `stop_btn_a`=거짓, `pre(user_a)`=5, `pre(booked_a)`=참, `pre(card_seen)`=0, `clock_min`=121, `card_id`=0, `pre(start_seen_a)`=거짓, `pre(lock_a)`=거짓, `pre(session_a)`=Idle, `pre(self_stop_a)`=참, `pre(tap_age_a)`=6001, `pre(sched_spent_a)`=참) | `relay_a`=거짓, `user_a`=5, `lamp_a`=LampPlugged | 승인 · 담당자 · 2026-12-26 |
| CHG-A-S402 | A의 예약 23시~7시. 새벽 2시에 주인이 멈춘 뒤 카드를 다시 댄 지 5초째에 시작을 새로 누름(커넥터 B는 비어 있고 30A 남음) → 다시 충전하고 잠금 (`sched_on_a`=참, `sched_start_a_min`=1380, `sched_end_a_min`=420, `car_a`=Request, `start_btn_a`=참, `stop_btn_a`=거짓, `pre(user_a)`=5, `pre(booked_a)`=참, `pre(card_seen)`=0, `clock_min`=121, `card_id`=0, `pre(start_seen_a)`=거짓, `car_b`=NoCar, `home_limit_da`=400, `home_load_da`=100, `pre(over_cnt_a)`=0, `pre(lock_a)`=거짓, `pre(session_a)`=Idle, `pre(self_stop_a)`=참, `pre(tap_age_a)`=49, `pre(sched_spent_a)`=참) | `relay_a`=참, `lock_a`=참, `lamp_a`=LampCharging | 승인 · 담당자 · 2026-12-26 |

사람이 보지 않고 자동 보관한 상황 424개는 `situations/CHG-A.yaml`에 있습니다. 결과가 바뀌면 빌드가 알려 줍니다.

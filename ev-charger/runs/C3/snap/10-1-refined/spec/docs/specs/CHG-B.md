<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# CHG-B 커넥터 B 충전 제어

커넥터 B의 시작, 완료, 정지, 알리는 전류, 집 전류가 모자랄 때의 쉼, 다른 커넥터 때문에 기다리는 차례, 예약, 표시, 고장과 과열, 태양광 모드를 정한다. 두 커넥터가 전류를 나누는 방법, 계산 순서, controller.h와의 대응, 제어기 밖에서 보장한다고 본 것, 다루지 않는 것은 CHG-AB에 있다. 커넥터 A는 CHG-A가 똑같이 정한다.
한 단계는 `ctrl_step` 한 번(100ms)이다. "직전"은 바로 전 호출이 끝났을 때의 저장값이고, 첫 호출에서는 `ctrl_init`이 정한 초기값이다.
카드: 등록된 카드가 커넥터 B에 인증되어 있어야(`user_b`가 0이 아님) 충전이 시작된다. 카드가 어느 커넥터 것이 되는지, 언제 지워지는지는 CHG-170이, 카드 리더는 CHG-AB가 정한다. 잠금은 CHG-168과 CHG-177, 주인이 카드를 다시 대서 멈추는 것은 CHG-167이 정한다.
고장: 누설이 감지되거나 90.0도를 넘으면 고장(`faulted_b`)이다. 고장이면 바로 끊고 잠금을 풀고(CHG-177) `fault_b`로 표시한다(CHG-176). 충전 요청과 카드 인증은 남기고 쉬는 상태(`Paused`)로 둔다. 원인이 없어지고 1분이 지나면 풀려 이어서 충전하고, 세 번째 고장부터는 정비 모드에서 리셋 버튼을 눌러야 풀린다(CHG-186). 80.0도를 넘으면 끊지 않고 전류만 낮춘다(CHG-187, CHG-188).
태양광: 태양광 모드를 켠(`solar_on_b`) 커넥터 B는 켜 둔 예약의 시간 안이 아니면(`solar_mode_b`) 태양광에서 남는 전류(`solar_spare_da`)까지만 받는다(CHG-195, CHG-201). 새로 시작할 때도 쉬다가 이을 때도, 태양광에서 남는 전류가 6.0A 이상인 상태가 끊기지 않고 60초 이어져 있어야 충전한다. 시작을 누른 때 이미 60초가 채워져 있으면 바로 충전하고, 아니면 쉬는 상태(`Paused`)로 기다리다가 60초가 채워지는 주기에 충전한다(CHG-126, CHG-130). 충전하던 중이면 6.0A로 이어 가되, 그렇게 버틴 시간이 충전을 걸어서 끝낼 때까지 합쳐 10분을 넘으면 쉰다(CHG-193). 한 번도 충전하지 못한 채 카드를 댄 지 24시간이 되면 요청과 인증을 지운다(CHG-197). 옆 차만 태양광 모드이고 집에 남는 전류가 둘에 6A씩 줄 만큼이 안 되면, 보통 차가 양보하고 쉰다(CHG-403). 태양광 모드여도 카드를 대고 시작 버튼을 누르는 것은 같다. 아래에서 "여유"는 따로 적지 않으면 집에 남는 전류를 말한다.
우선 충전: 충전이 걸려 있는 차에서 우선 충전 버튼(`prio_btn_b`)을 누르면 `prio_b`가 참이 되고, 다 차거나 충전 요청이 끝나면 저절로 풀린다(CHG-402). 우선이 걸린 동안 커넥터 B는 예약과 태양광 모드가 꺼진 것처럼 움직인다. 우선은 한 번에 한 대만 갖고, 나중에 누른 쪽으로 옮겨 간다. 두 대가 함께 충전하면 우선이 걸린 쪽이 다른 쪽의 두 배 이상을 받고(CHG-205, CHG-206), 집에 남는 전류가 18.0A보다 작으면 우선이 걸린 쪽이 먼저 받고, 그쪽이 케이블이나 온도 때문에 못 쓰고 남는 전류가 6.0A보다 작으면 다른 쪽은 쉰다(CHG-403). 리셋을 기다리게 되면 우선은 풀린다.
정전: 정전 때 표시등이 충전 중이거나 기다리는 중이고 카드 기록이 있던 커넥터 B는 전원이 들어온 첫 주기에 요청을 되살려(`cut_back_b`, CHG-405) 쉬는 상태로 기다리다가 5분 뒤에 저절로 충전한다. 정전 때 리셋을 기다리던 것은 그대로 기다린다(`reset_back_b`). 자세한 것은 CHG-AB에 있다.
시험: 정비 모드에서 시험 버튼(`test_btn_b`)을 새로 누르면, 커넥터 B가 충전 중이 아닌 한 6.0A를 2분 동안 내보낸다(`test_on_b`, CHG-410~CHG-412). 조건은 정의 `test_try_b`에 모두 있다. 시험 중에는 이 커넥터에서 충전을 시작하지 않고, 걸려 있던 요청은 쉬는 상태로 기다린다(`test_shut_b`).
합격 기준을 읽는 법: 고장과 온도와 태양광을 따로 적지 않은 시험은 처음부터 끝까지 두 커넥터 모두 누설이 없고(`leak_b`=0, `leak_a`=0) 25.0도(`temp_b_dc`=250, `temp_a_dc`=250)이고 `reset_btn`=0이고 정비 열쇠를 돌리지 않고(`service_key`=0) 시험 버튼도 누르지 않고(`test_btn_a`=0, `test_btn_b`=0) 두 커넥터의 태양광 모드가 꺼지고(`solar_on_a`=0, `solar_on_b`=0) 우선 충전 버튼을 누르지 않고 정전 직전의 기록이 없는(`saved_ok`=0) 상태에서 한다. 리셋 버튼을 누르는 시험은 정비 열쇠를 돌리고(`service_key`=1) 한다. 태양광 모드의 시험에서 시작할 때의 `solar_spare_da`는, 따로 적지 않으면 시작을 누르기 전에 이미 600주기 넘게 그 값이었던 것으로 한다. 카드를 따로 적지 않은 시험은 시험하는 커넥터에 카드가 이미 인증되어 있고(`user_b`가 1~50) 시험하는 동안 리더에 카드가 없는(`card_id`=0) 상태에서 한다. 차를 뽑았다가 꽂으면 인증이 지워지므로 카드를 다시 대고 이어 간다. 충전 중인 커넥터를 정지로 끊는 시험은 그 커넥터의 주인 카드를 시작할 때부터 계속 댄 채 정지를 누른다. 한 번이라도 충전한 커넥터는 주인이 카드를 다시 댈 때까지 잠겨 있고, 잠긴 채 `session_b`가 `Idle`이면 `lamp_b`는 1이 아니라 4이다(CHG-169).

상태: active · 요구사항 94개 · 계약이 있는 요구사항 94개

## 요구사항

### CHG-101 시작 신호로 충전 시작 (커넥터 B)

**When** 직전 `session_b`가 `Paused`가 아니고 `power_ok_b`이고 `clear_b`이고 `overcut_b`가 아닌 주기에 `car_b`가 `Request`이고 `start_sig_b`가 생기면, 충전 제어기는 `session_b`를 `Charging`으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 차를 꽂고 등록된 카드를 대고 시작 버튼을 누르면 충전한다. 시작 버튼만으로는 충전하지 않는다. 시작을 누른 채 정지를 떼도 그 순간 다시 충전한다.
- **검증:** 시험: home_limit_da=1000, home_load_da=0, car_a=0, car_b=2에서 start_btn_b를 0에서 1로 바꾼 주기에 relay_b=1, lamp_b=2이다. start_btn_b=1, stop_btn_b=1에서 stop_btn_b만 0이 된 주기에도 같다. 커넥터 A가 1시간 안에 세 번째 쉼으로 쉬는 중이어도 남는 전류가 6A 이상이면 시작을 누른 주기에 relay_b=1이다. sched_on_b=1, sched_start_b_min=1380, sched_end_b_min=420이고 차를 꽂은 채(car_b=2) clock_min이 1379에서 1380이 되면 버튼 없이 그 주기에 relay_b=1이다. user_b=0이고 카드를 대지 않으면 시작을 눌러도, 예약 시작 시각이 되어도 relay_b=0이다. 전원을 켜고 car_b=2, car_a=0에서 card_id=5를 0.5초 댔다 떼고 시작을 누르면 그 주기에 relay_b=1, user_b=5, lock_b=1이다. card_id=99를 대고 시작을 누르면 relay_b=0이다. sched_on_b=1, sched_start_b_min=1380, sched_end_b_min=420, clock_min=720에서 카드를 대고 시작을 눌러 둔 뒤 sched_on_b가 0이 되면 버튼 없이 그 주기에 relay_b=1이고, 카드를 안 댄 차이면 relay_b=0이다 leak_b=1인 동안 시작을 눌렀다 떼면 relay_b=0이고, 고장이 풀린 뒤에도 시작을 다시 누르기 전까지 relay_b=0이다. 고장이 풀린 뒤 시작을 누르면 그 주기에 relay_b=1이다. solar_on_b=1이고 solar_spare_da=60이 이번 주기까지 600주기 이상 이어진 때 시작을 누르면 그 주기에 relay_b=1, offer_b_da=60이다
- **출처:** REQ-49-A4, REQ-46, REQ-49, REQ-42-A6, REQ-40-A1, REQ-42, REQ-40, REQ-36-A2, REQ-36-A6, REQ-34-A1, REQ-36-A7, REQ-33-A1, REQ-31-A4, REQ-31-A2, REQ-14, REQ-25-A5, REQ-31-A3, REQ-28-A3, REQ-25-A8, REQ-25, REQ-25-A2, REQ-25-A4, REQ-26-A1, REQ-19-A12, REQ-19-A13, REQ-19-A10, REQ-19-A11, REQ-19-A5, REQ-19-A6, REQ-19, REQ-17-A4, REQ-2, REQ-2-A6, REQ-4-A1, REQ-5-A5, REQ-2-A5, REQ-4-A4, REQ-5-A1, REQ-4-A5, REQ-12, REQ-8-A10

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(session_b) != 'Paused' and start_sig_b and car_b == 'Request' and power_ok_b and clear_b and not overcut_b` | `session_b == 'Charging'` | 조건부 증명 |

### CHG-102 차가 준비되지 않았을 때 시작을 기억 (커넥터 B)

**When** 직전 `session_b`가 `Paused`가 아니고, `car_b`가 `NotReady`이면서 `cut_again_b`가 아니거나 `car_b`가 `Request`이고 `overcut_b`인 주기에 `start_sig_b`가 생기면, 충전 제어기는 `session_b`를 `Waiting`으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 버튼을 누른 사람이 60초 안에 차가 준비되면 다시 누르지 않아도 되게 한다.
- **검증:** 시험: car_b=1에서 시작을 누르면 relay_b=0, offer_b_da=0, lamp_b=4이다. 과전류 51번째 주기에 시작을 새로 눌러도 그 주기는 relay_b=0, lamp_b=4이다
- **출처:** REQ-52-A14, REQ-49, REQ-14, REQ-25, REQ-19-A10, REQ-19, REQ-2, REQ-2-A3, REQ-2-A6, REQ-2-A7, REQ-11-A10, REQ-8-A17

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(session_b) != 'Paused' and start_sig_b and ((car_b == 'NotReady' and not cut_again_b) or (car_b == 'Request' and overcut_b))` | `session_b == 'Waiting'` | 조건부 증명 |

### CHG-103 기다리던 차의 충전 시작 (커넥터 B)

**When** 직전 `session_b`가 `Waiting`이고 `off_b`가 거짓이고 `wait_over_b`가 아니고 `power_ok_b`이고 `clear_b`인 주기에 `car_b`가 `Request`이면, 충전 제어기는 `session_b`를 `Charging`으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 시작을 누른 지 60초 안에 차가 준비되면 충전한다.
- **검증:** 시험: home_limit_da=1000, home_load_da=0, car_a=0으로 car_b=1에서 시작을 누른 주기로부터 600주기째에 car_b가 2가 되면 relay_b=1이고, 601주기째이면 relay_b=0이다
- **출처:** REQ-14, REQ-19-A10, REQ-19, REQ-2-A3, REQ-2-A6, REQ-2-A8, REQ-12, REQ-8-A10, REQ-8-A17

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(session_b) == 'Waiting' and car_b == 'Request' and not off_b and not wait_over_b and power_ok_b and clear_b` | `session_b == 'Charging'` | 조건부 증명 |

### CHG-104 60초 동안 기다림 (커넥터 B)

**While** 직전 `session_b`가 `Waiting`이고 `car_b`가 `NotReady`이고 `off_b`가 거짓이고 `wait_over_b`가 아닌 동안, 충전 제어기는 `session_b`를 `Waiting`으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 누른 시작을 60초 동안 기억한다.
- **검증:** 시험: car_b=1에서 시작을 누른 주기로부터 600주기째까지 lamp_b=4이다. 예약 시간 안에 car_b=1이면 버튼 없이 lamp_b=4이고, 10000주기 뒤 car_b=2가 된 주기에 relay_b=1이다
- **출처:** REQ-35, REQ-33-A1, REQ-14, REQ-19-A10, REQ-19, REQ-2-A3, REQ-2-A6, REQ-2-A7, REQ-2-A8

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(session_b) == 'Waiting' and car_b == 'NotReady' and not off_b and not wait_over_b` | `session_b == 'Waiting'` | 조건부 증명 |

### CHG-105 다 찬 차의 완료 처리 (커넥터 B)

**While** `car_b`가 `Full`인 동안, 충전 제어기는 `session_b`를 `Done`으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 차가 다 찼다고 하면 전기를 끊고 완료를 알린다.
- **검증:** 시험: car_b가 3이 된 주기에 버튼과 이전 상태에 관계없이 relay_b=0, offer_b_da=0, lamp_b=3이다
- **출처:** REQ-14, REQ-29-A1, REQ-3, REQ-3-A1, REQ-3-A2, REQ-4-A4, REQ-3-A3, REQ-2-A7, REQ-2-A8, REQ-11-A11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `car_b == 'Full'` | `session_b == 'Done'` | 조건부 증명 |

### CHG-106 정지 버튼 (커넥터 B)

**While** `plugged_b`이고 `stop_b`인 동안, 충전 제어기는 `session_b`를 `Idle`로 해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 충전 중에는 시작한 카드의 주인만, 그 밖에는 누구나 정지 버튼으로 같은 주기에 멈출 수 있다. 시작과 함께 눌려도 듣는 정지가 이긴다.
- **검증:** 시험: user_b=5로 충전 중 card_id=0, 6, 99에서 stop_btn_b=1이 100주기 이어져도 relay_b=1, lamp_b=2이다. card_id=5를 시작할 때부터 계속 댄 채 stop_btn_b=1이 된 첫 주기에 relay_b=0, offer_b_da=0, lamp_b=4, lock_b=1이고, 시작이 눌려 있지 않으면 정지를 놓은 뒤에도 시작 신호 전까지 relay_b=0이다. 한 번도 충전하지 않고 전류를 기다리며 쉬는 중에는 card_id=0에서 stop_btn_b=1이 된 주기에 lamp_b=1이고 여유가 돌아와도 시작 신호 전까지 relay_b=0이다
- **출처:** REQ-62-A1, REQ-59-A3, REQ-35, REQ-34-A1, REQ-14, REQ-28-A3, REQ-25-A8, REQ-31, REQ-31-A1, REQ-28-A1, REQ-30, REQ-27-A1, REQ-28-A2, REQ-31-A2, REQ-19-A11, REQ-19-A4, REQ-19-A5, REQ-4, REQ-4-A1, REQ-2-A6, REQ-4-A4, REQ-2-A8, REQ-14-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `plugged_b and stop_b` | `session_b == 'Idle'` | 조건부 증명 |

### CHG-107 차를 뽑으면 끝남 (커넥터 B)

**While** `car_b`가 `NoCar`인 동안, 충전 제어기는 `session_b`를 `Idle`로 해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 빈 커넥터에 전기가 통하지 않게 하고, 다음 차가 앞 사람의 시작이나 완료 표시를 물려받지 않게 한다.
- **검증:** 시험: 충전 중 car_b가 0이 된 주기에 relay_b=0, offer_b_da=0, lamp_b=0이고, 다시 car_b=2가 되어도 시작 신호 전까지 relay_b=0이다
- **출처:** REQ-14, REQ-27-A2, REQ-2, REQ-2-A4, REQ-4-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `car_b == 'NoCar'` | `session_b == 'Idle'` | 조건부 증명 |

### CHG-108 과전류 차단 (커넥터 B)

**If** `car_b`가 `Request`이고 `overcut_b`이고 `start_sig_b`가 없으면, 충전 제어기는 `session_b`를 `Idle`로 해야 한다

- **분류:** 안전 · 필수 · EARS 이상 상황
- **근거:** 차가 내준 전류를 무시하고 더 쓰면 케이블이 과열되거나 집 차단기가 떨어질 수 있다. 끊은 뒤에는 저절로 잇지 않고 시작 신호가 있어야 다시 충전한다.
- **검증:** 시험: car_a=0, home_limit_da=1000, home_load_da=0, cable_b_da=160으로 충전 중 meas_b_da=171이 이어지면 51번째 주기에 relay_b=0, lamp_b=4이고, 50번째 주기까지는 relay_b=1이다. 170은 계속 이어져도, 집 전체 전류가 한도를 넘더라도 끊기지 않는다. car_a=0, cable_b_da=320, home_limit_da=400, meas_b_da=320으로 충전 중 home_load_da가 80에서 200으로 바뀌면 그 주기에 offer_b_da=200이고, 바뀐 주기를 1번째로 세어 51번째 주기까지 relay_b=1, 52번째 주기에 relay_b=0, lamp_b=4이며(측정 전류를 직전 주기에 내준 전류와 비교하므로 2번째 주기부터 과전류로 센다), meas_b_da가 0이 되어도 시작 신호 전까지 relay_b=0이다. 두 대가 두 케이블 320, home_limit_da=400, home_load_da=0에서 200씩 충전하며 meas_b_da=meas_a_da=200이던 중 meas_b_da가 250이 되면 그 주기에 relay_b=0, lamp_b=4이고, relay_a=1이며 offer_a_da는 200보다 낮아지지 않는다
- **출처:** REQ-41-A4, REQ-37, REQ-14, REQ-29-A2, REQ-8-A24, REQ-19-A11, REQ-8-A20, REQ-19-A3, REQ-8-A21, REQ-8-A22, REQ-8-A23, REQ-5, REQ-5-A1, REQ-5-A2, REQ-5-A4, REQ-5-A7, REQ-4-A4, REQ-5-A8, REQ-8-A4, REQ-8, REQ-8-A11, REQ-8-A12, REQ-11-A5, REQ-8-A15, REQ-8-A18, REQ-8-A19, REQ-15-A3, REQ-17-A9

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `car_b == 'Request' and overcut_b and not start_sig_b` | `session_b == 'Idle'` | 조건부 증명 |

### CHG-109 시작 신호가 없으면 쉬는 상태 (커넥터 B)

**While** 직전 `session_b`가 `Idle`이거나 `Done`이고 `plugged_b`이고 `start_sig_b`가 없고 `cut_back_b`가 아닌 동안, 충전 제어기는 `session_b`를 `Idle`로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 시작 신호 없이 충전하지 않는다. 완료된 차가 다시 요구해도 저절로 충전하지 않고, 완료 표시는 차가 다 찬 동안만 한다.
- **검증:** 시험: 충전한 적 없는 car_b=2에서 시작을 누르지 않으면 relay_b=0, lamp_b=1이 유지된다. 충전하다 다 찬 차의 car_b가 3에서 2나 1로 바뀐 주기에 relay_b=0이고, 잠겨 있으면 lamp_b=4, 주인이 카드를 대서 풀린 뒤이면 lamp_b=1이다. saved_ok=0이면 ctrl_init 뒤에는 예약 시간 안이라도 카드를 대기 전까지 relay_b=0이다
- **출처:** REQ-14, REQ-25, REQ-2, REQ-2-A2, REQ-3-A1, REQ-2-A6, REQ-4-A1, REQ-2-A1, REQ-2-A3, REQ-2-A4, REQ-4-A4, REQ-5-A1, REQ-2-A7, REQ-2-A8, REQ-8-A4, REQ-11-A4, REQ-8-A11, REQ-11-A5, REQ-15-A3, REQ-17-A9, REQ-17-A10

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(session_b) in {'Idle', 'Done'} and plugged_b and not start_sig_b and not cut_back_b` | `session_b == 'Idle'` | 조건부 증명 |

### CHG-110 충전 중과 시험 중에만 릴레이 붙임 (커넥터 B)

충전 제어기는 `relay_b`를 같은 주기의 `session_b`가 `Charging`이거나 `test_on_b`가 참이면 참으로, 아니면 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상시
- **근거:** 시작하면 전기가 통하고 완료, 정지, 뽑힘에서는 같은 주기에 끊긴다. 시험 전류를 내보내는 동안에도 붙는다.
- **검증:** 시험: 쉬는 중과 1초를 기다리는 중을 포함한 모든 주기에서 lamp_b=2이거나 test_on_b=1일 때만 relay_b=1이다
- **출처:** REQ-60-A1, REQ-59, REQ-14, REQ-20, REQ-17-A13, REQ-2, REQ-3, REQ-4, REQ-11, REQ-2-A1, REQ-2-A4, REQ-2-A5, REQ-4-A4, REQ-2-A6, REQ-2-A7, REQ-2-A8, REQ-8-A9, REQ-8-A17

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(relay_b, session_b == 'Charging' or test_on_b)` | 조건부 증명 |

### CHG-111 차에 알려 주는 전류 (커넥터 B)

충전 제어기는 `offer_b_da`를 같은 주기의 `session_b`가 `Charging`이면 같은 주기의 `cable_use_b_da`와 `share_use_b_da`와 `heat_lim_b_da`와 `solar_cap_da` 가운데 가장 작은 값으로, `Charging`이 아니고 `test_on_b`가 참이면 60(6.0A)으로, 모두 아니면 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 케이블과 집 한도가 허락하는 만큼 다 써서 가장 빨리 충전하고, 집에서 다른 것을 많이 쓰면 그만큼 줄인다. 두 대가 함께 충전하면 둘 중 작은 케이블에 맞추되, 한쪽에만 우선이 걸려 있으면 저마다 자기 케이블에 맞춘다. 커넥터가 뜨거우면 그 커넥터만 낮추고, 태양광 모드이면 태양광에서 남는 만큼만 준다. 태양광 모드인 차와 함께 충전하는 차에도 똑같이 그만큼만 준다. 충전 중도 시험 중도 아니면 전류를 주지 않는다. 시험 전류는 언제나 6.0A이다.
- **검증:** 시험: home_limit_da=1000, home_load_da=0, car_a=0에서 cable_b_da=60, 160, 320으로 충전하면 offer_b_da가 각각 60, 160, 320이다. cable_b_da=320, home_limit_da=400으로 충전하면서 home_load_da를 50, 100, 340으로 바꾸면 바꾼 주기에 offer_b_da가 각각 320, 300, 60이다. 커넥터 A가 충전 중이 아닐 때 시작하거나 쉬다가 이어서 한 첫 주기에는 1.0A씩 올리지 않고 바로 남는 만큼 알린다. 충전 중 cable_b_da가 바뀌면 같은 주기에 따라 바뀌며, 충전 중이 아니면 0이다. 커넥터 A도 충전 중이고 cable_b_da=320, cable_a_da=160, home_limit_da=600, home_load_da=0이면 offer_b_da와 offer_a_da가 모두 160이다
- **출처:** REQ-60-A1, REQ-59, REQ-48-A1, REQ-49-A4, REQ-47, REQ-48, REQ-49, REQ-42-A10, REQ-42-A4, REQ-41-A1, REQ-41-A2, REQ-41, REQ-44, REQ-37, REQ-38, REQ-37-A3, REQ-14, REQ-17-A15, REQ-19-A11, REQ-19-A8, REQ-17-A14, REQ-17-A13, REQ-8-A20, REQ-5, REQ-5-A3, REQ-2-A6, REQ-3-A2, REQ-8, REQ-9, REQ-10, REQ-8-A4, REQ-8-A9, REQ-8-A10, REQ-11-A11, REQ-11-A12, REQ-12, REQ-8-A18, REQ-8-A17, REQ-15, REQ-16, REQ-16-A1, REQ-15-A1, REQ-15-A2, REQ-17-A1, REQ-17-A2, REQ-17-A12, REQ-17-A11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `offer_b_da == (min(cable_use_b_da, min(share_use_b_da, min(heat_lim_b_da, solar_cap_da))) if session_b == 'Charging' else dA(60) if test_on_b else dA(0))` | 조건부 증명 |

### CHG-112 케이블 한계 (커넥터 B)

충전 제어기는 `offer_b_da`를 같은 주기의 `cable_b_da`보다 크게 하지 않아야 한다

- **분류:** 안전 · 필수 · EARS 상시
- **근거:** 케이블이 과열되지 않게 한다. 나중에 전류 계산이 바뀌어도 지켜야 하는 한계이다.
- **검증:** 시험: 모든 주기에서 offer_b_da <= cable_b_da이다
- **출처:** REQ-14, REQ-5, REQ-4-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `offer_b_da <= cable_b_da` | 조건부 증명 |

### CHG-113 충전 중 최소 전류 (커넥터 B)

**While** `relay_b`가 참인 동안, 충전 제어기는 `offer_b_da`를, `prio_lead_a`가 아니면 60(6.0A)과 `share_max_da`와 (`share_keep`일 때만) `share_base_da`에 1(0.1A)을 더한 값 가운데 가장 작은 값 이상으로, `prio_lead_a`이면 60과 `low_max_da`와 (`low_keep`일 때만) `low_base_da`에 1을 더한 값 가운데 가장 작은 값 이상으로 해야 한다

- **분류:** 제약 · 필수 · EARS 상태
- **근거:** 차들은 6A 밑으로는 제대로 충전하지 못하므로 6A보다 낮게 주지 않는다. 두 대가 나눠 쓰는데 집에 남는 전류가 6A 이상 12A 미만일 때만, 둘 다 세우지 않으려고 절반씩 6A보다 낮게 준다. 그렇게 낮아진 전류를 1초에 1.0A씩 올리는 동안에도 6A보다 낮을 수 있다. 나중에 전류 계산이 바뀌어도 지켜야 하는 한계이다.
- **검증:** 시험: 우선이 걸리지 않았을 때 relay_b=1인 모든 주기에서, 커넥터 A가 충전 중이거나 1초를 기다리는 중이고 남는 전류가 120보다 작으면 offer_b_da는 남는 전류의 절반(0.1A 아래 버림)이거나 직전보다 1 커지는 중이다. 6A보다 낮아진 전류가 다시 오르는 동안에는 매 주기 1씩 커지고, 60에 이른 뒤에는 나눈 몫이 60보다 작아지지 않는 한 60보다 낮아지지 않는다. 한쪽에만 우선이 걸렸을 때는 CHG-206의 시험으로 확인한다
- **출처:** REQ-60, REQ-47-A3, REQ-47, REQ-42-A4, REQ-42-A1, REQ-43-A1, REQ-43, REQ-37, REQ-14, REQ-6, REQ-4-A4, REQ-17-A1, REQ-17-A2, REQ-15-A5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `relay_b and not prio_lead_a` | `offer_b_da >= (min(dA(60), min(share_max_da, share_base_da + dA(1))) if share_keep else min(dA(60), share_max_da))` | 조건부 증명 |
| C2 | `relay_b and prio_lead_a` | `offer_b_da >= (min(dA(60), min(low_max_da, low_base_da + dA(1))) if low_keep else min(dA(60), low_max_da))` | 조건부 증명 |

### CHG-114 완료 표시 (커넥터 B)

**While** 같은 주기의 `session_b`가 `Done`인 동안, 충전 제어기는 `lamp_b`를 `LampDone`으로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 사용자가 충전이 끝났음을 안다.
- **검증:** 시험: car_b=3이 된 주기부터, lock_b가 1이든 0이든 lamp_b=3이다
- **출처:** REQ-59-A3, REQ-52-A9, REQ-50-A1, REQ-14, REQ-25-A8, REQ-29-A1, REQ-3, REQ-3-A1, REQ-3-A2, REQ-4-A4, REQ-3-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `session_b == 'Done'` | `lamp_b == 'LampDone'` | 조건부 증명 |

### CHG-115 충전 중 표시 (커넥터 B)

**While** 같은 주기의 `session_b`가 `Charging`인 동안, 충전 제어기는 `lamp_b`를 `LampCharging`으로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 전기가 통하고 있음을 알린다. 시험 전류는 표시등을 바꾸지 않고 `test_on_b`로만 알린다(D-356).
- **검증:** 시험: test_on_b=0이고 relay_b=1인 모든 주기에서 lamp_b=2이다
- **출처:** REQ-14, REQ-29, REQ-3-A2, REQ-2-A6, REQ-8-A18

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `session_b == 'Charging'` | `lamp_b == 'LampCharging'` | 조건부 증명 |

### CHG-116 기다림 표시 (커넥터 B)

**While** 같은 주기의 `session_b`가 `Waiting`인 동안, 충전 제어기는 `lamp_b`를 `LampWaiting`으로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 시작은 받았고 차를 기다린다는 것을 알린다.
- **검증:** 시험: car_b=1에서 시작을 누른 주기부터 lamp_b=4이다
- **출처:** REQ-59-A3, REQ-14, REQ-3-A2, REQ-2-A6, REQ-2-A7

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `session_b == 'Waiting'` | `lamp_b == 'LampWaiting'` | 조건부 증명 |

### CHG-117 꽂힘 표시 (커넥터 B)

**While** 같은 주기의 `session_b`가 `Idle`이고 `car_b`가 `NoCar`가 아니고 `lock_b`가 거짓이고, `sched_wait_b`이면서 `booked_b`인 것은 아닌 동안, 충전 제어기는 `lamp_b`를 `LampPlugged`로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 꽂혔지만 충전 중이 아니고, 잠겨 있지 않아 빼도 됨을 알린다.
- **검증:** 시험: lock_b=0일 때, 시작 전, 기다리는 중의 정지 뒤, 60초 만료 뒤, 완료된 차가 다시 요구할 때, 충전 뒤 주인이 카드를 대서 푼 뒤에 car_b가 1 또는 2이면 lamp_b=1이다. sched_on_b=1이고 예약 시간 밖이어도 카드를 안 댄 차와 카드만 대고 시작을 안 누른 차는 lamp_b=1이다
- **출처:** REQ-59-A3, REQ-31-A4, REQ-14, REQ-28-A4, REQ-29-A4, REQ-25-A8, REQ-29, REQ-25-A2, REQ-19-A10, REQ-19-A11, REQ-19, REQ-3-A2, REQ-3-A1, REQ-2-A6, REQ-5-A7, REQ-2-A7, REQ-11-A12, REQ-8-A18, REQ-17-A10

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `session_b == 'Idle' and car_b != 'NoCar' and not lock_b and not (sched_wait_b and booked_b)` | `lamp_b == 'LampPlugged'` | 조건부 증명 |

### CHG-118 차 없음 표시 (커넥터 B)

**While** `car_b`가 `NoCar`인 동안, 충전 제어기는 `lamp_b`를 `LampOff`로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 비어 있는 커넥터임을 알린다.
- **검증:** 시험: car_b=0인 모든 주기에서 lamp_b=0이다
- **출처:** REQ-59-A3, REQ-14, REQ-27-A2, REQ-3-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `car_b == 'NoCar'` | `lamp_b == 'LampOff'` | 조건부 증명 |

### CHG-119 시작 요청 저장 (커넥터 B)

충전 제어기는 `start_seen_b`를 같은 주기에 `start_ask_b`이고, `release_b`이고 `plugged_b`이면서 직전 `cut_wait_b`가 참이고 `on_cnt`가 3000보다 작은 주기가 아니면 참으로, 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 시작 신호가 생긴 순간을 가려낸다. 정지가 듣는 동안은 거짓으로 저장하므로 시작을 누른 채 정지를 떼면 시작 신호가 된다.
- **검증:** 시험: car_a=0, 남는 전류가 60 이상, car_b=2에서 stop_btn_b=1, start_btn_b=1이다가 stop_btn_b만 0이 된 주기에 relay_b=1이다. ctrl_init 직후 첫 주기부터 start_btn_b=1, stop_btn_b=0이면 시작을 놓았다가 다시 누르거나 정지를 눌렀다 떼기 전까지 relay_b=0이다. car_b=0에서 누른 채 차를 꽂아도 relay_b=0이다
- **출처:** REQ-52-A14, REQ-14, REQ-25-A5, REQ-2, REQ-2-A2, REQ-4-A1, REQ-2-A4, REQ-2-A7, REQ-4-A5, REQ-8-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(start_seen_b, start_ask_b and not (release_b and plugged_b and pre(cut_wait_b) and on_cnt < cycle(3000)))` | 조건부 증명 |

### CHG-120 과전류 지속 시간 세기 (커넥터 B)

충전 제어기는 `over_cnt_b`를 같은 주기에 `burst_b`이면 51로, `burst_b`가 아니고 직전 `session_b`가 `Charging`이고 같은 주기에 `over_b`이면 직전 `over_cnt_b`에 1을 더한 값(최대 51)으로, 아니면 0으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상시
- **근거:** 내준 전류보다 1.0A 넘게 쓰는 상태가 5초 넘게 이어졌는지 가려낸다. 두 대가 함께 충전하는 중에 차가 스스로 제 몫을 넘겨 써서 집 전체 전류가 실제로 한도를 넘으면 5초를 기다리지 않고 바로 넘은 것으로 본다.
- **검증:** 시험: cable_b_da=160으로 충전 중 meas_b_da=171을 50주기, 170을 1주기, 171을 50주기 주어도 끊기지 않는다. 두 케이블 320, home_limit_da=400, home_load_da=0에서 200씩 충전하며 두 측정 전류가 200이던 중 meas_b_da가 210이 되면 계속 이어져도 끊기지 않고, 211이 되면 그 주기에 끊긴다. 같은 상태에서 home_load_da가 200이 되어 100씩으로 줄였는데 meas_b_da가 200에 머물면 바로 끊지 않고, 바뀐 주기를 1번째로 세어 52번째 주기에 끊는다. 200씩 알린 상태에서 meas_a_da=50이고 meas_b_da=250이면 합이 한도 안이므로 바로 끊지 않고 51번째 주기에 끊는다. home_load_da=320에서 40씩 충전하며 두 측정 전류가 40이던 중 meas_b_da가 60이 되면 그 주기에 끊긴다
- **출처:** REQ-41-A4, REQ-41, REQ-14, REQ-8-A24, REQ-19-A11, REQ-8-A20, REQ-8-A21, REQ-8-A22, REQ-8-A23, REQ-5-A2, REQ-5-A4, REQ-5-A7, REQ-5-A8, REQ-2-A8, REQ-8-A4, REQ-8-A11, REQ-8-A15, REQ-8-A16, REQ-8-A18, REQ-8-A12, REQ-8

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `over_cnt_b == (cycle(51) if burst_b else min(pre(over_cnt_b) + cycle(1), cycle(51)) if pre(session_b) == 'Charging' and over_b else cycle(0))` | 조건부 증명 |

### CHG-122 충전의 유지 (커넥터 B)

**While** 직전 `session_b`가 `Charging`이고 `car_b`가 `Request`이고 `off_b`가 거짓이고 `power_ok_b`이고 `overcut_b`가 아닌 동안, 충전 제어기는 `session_b`를 `Charging`으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 시작 버튼에서 손을 떼도, 집에서 다른 것을 많이 써도, 커넥터 A가 함께 쓰게 되어도 집에 남는 전류가 6A 이상이고 고장이 아니면 충전이 이어진다. 예약이 켜져 있으면 예약 시간 안에서만 이어진다.
- **검증:** 시험: 시작 후 버튼을 놓아도 relay_b=1, lamp_b=2가 유지된다. car_a=0, home_limit_da=400에서 home_load_da가 0에서 340이 되어도(meas_b_da는 60 이하) relay_b=1, offer_b_da=60이다. home_load_da=100으로 충전 중 -1이 되면 600주기 동안 100일 때와 똑같이 충전한다. 두 대가 함께 충전 중이고 home_limit_da=400일 때 home_load_da가 290이 되면 그 주기에 relay_b=1, relay_a=1, offer_b_da=55, offer_a_da=55이다 충전 중 temp_b_dc가 801이나 900이 되어도 relay_b=1이다. sched_on_b=1(1380~420), solar_on_b=1, solar_spare_da=0이고 prio_b=1로 충전 중 clock_min이 419에서 420이 되어도 relay_b=1이다
- **출처:** REQ-62-A1, REQ-49-A5, REQ-49-A4, REQ-47-A2, REQ-42-A10, REQ-49, REQ-40-A1, REQ-42-A4, REQ-43-A2, REQ-42, REQ-43, REQ-37, REQ-14, REQ-25-A8, REQ-31, REQ-30, REQ-8-A23, REQ-22, REQ-8-A20, REQ-14-A7, REQ-20-A1, REQ-2, REQ-10, REQ-8-A1, REQ-8-A9, REQ-8-A10, REQ-8-A11, REQ-11-A11, REQ-8-A15, REQ-8-A18, REQ-17, REQ-17-A1, REQ-17-A2, REQ-17-A5, REQ-17-A8, REQ-8-A19, REQ-14-A1, REQ-17-A9

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(session_b) == 'Charging' and car_b == 'Request' and not off_b and power_ok_b and not overcut_b` | `session_b == 'Charging'` | 조건부 증명 |

### CHG-123 차가 요구를 멈추면 충전 끝 (커넥터 B)

**While** 직전 `session_b`가 `Charging`이고 `car_b`가 `NotReady`이고 `start_sig_b`가 없는 동안, 충전 제어기는 `session_b`를 `Idle`로 해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 준비가 안 된 차에 전기를 보내지 않고, 차가 다시 요구해도 저절로 충전하지 않는다.
- **검증:** 시험: 충전 중 car_b가 2에서 1로 바뀐 주기에 relay_b=0, offer_b_da=0, lamp_b=4이고, 다시 2가 되어도 시작 신호 전까지 relay_b=0이다. 예약 시간 안에 버튼 없이 충전 중 car_b가 1이 된 주기에도 relay_b=0, lamp_b=4이고, 다시 2가 되어도 끝 시각까지 시작 신호 전에는 relay_b=0이다. 다음 날 시작 시각에는 버튼 없이 relay_b=1이다
- **출처:** REQ-14, REQ-29-A2, REQ-19-A1, REQ-19-A7, REQ-2-A1, REQ-2-A6, REQ-17-A10

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(session_b) == 'Charging' and car_b == 'NotReady' and not start_sig_b` | `session_b == 'Idle'` | 조건부 증명 |

### CHG-124 60초가 지난 시작 취소 (커넥터 B)

**While** 직전 `session_b`가 `Waiting`이고 `plugged_b`이고 `wait_over_b`인 동안, 충전 제어기는 `session_b`를 `Idle`로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 사람이 떠난 뒤 한참 지나 저절로 충전하지 않는다.
- **검증:** 시험: car_b=1에서 시작을 누른 주기로부터 601주기째에 lamp_b=1이고, 그 뒤 car_b=2가 되어도 시작 신호 전까지 relay_b=0이다
- **출처:** REQ-49, REQ-14, REQ-19, REQ-2-A3, REQ-2-A6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(session_b) == 'Waiting' and plugged_b and wait_over_b` | `session_b == 'Idle'` | 조건부 증명 |

### CHG-125 기다린 시간 세기 (커넥터 B)

충전 제어기는 `wait_cnt_b`를 직전 `session_b`가 `Waiting`이고 같은 주기에 `start_sig_b`가 없으면 직전 `wait_cnt_b`에 1을 더한 값(최대 601)으로, 아니면 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 60초를 센다.
- **검증:** 시험: car_b=1에서 시작을 누르고 300주기 뒤 놓았다가 다시 누르면, 다시 누른 주기로부터 600주기째까지 lamp_b=4이다
- **출처:** REQ-14, REQ-2-A3, REQ-2-A7, REQ-2-A8, REQ-11-A10

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `wait_cnt_b == (min(pre(wait_cnt_b) + cycle(1), cycle(601)) if pre(session_b) == 'Waiting' and not start_sig_b else cycle(0))` | 조건부 증명 |

### CHG-126 집 사정이나 태양광이나 고장으로 바로 충전할 수 없을 때의 시작 (커넥터 B)

**When** 직전 `session_b`가 `Paused`가 아니고 `power_ok_b`도 `overcut_b`도 아닌 주기에 `car_b`가 `Request`이고 `start_sig_b`가 생기면, 충전 제어기는 `session_b`를 `Paused`로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 처음 시작할 때 남는 전류가 6A도 안 되면 시작을 받아 두고, 여유가 생기면 다시 누르지 않아도 충전한다. 태양광 모드인 차는 태양광에서 남는 전류가 6A 이상인 상태가 60초 이어지지 않았을 때도 그렇게 기다린다.
- **검증:** 시험: car_a=0, home_limit_da=400, home_load_da=341, car_b=2에서 시작을 누르면 relay_b=0, offer_b_da=0, lamp_b=4이고, 340이면 relay_b=1, offer_b_da=60, lamp_b=2이다 예약을 걸어 둔 차에서 leak_b=1인 채 예약 시작 시각이 되면 relay_b=0, lamp_b=4이고, leak_b가 0이 된 주기를 0번째로 세어 600번째 주기에 버튼 없이 relay_b=1이다. solar_on_b=1이고 집 여유가 충분해도 solar_spare_da=59에서 시작을 누르면 relay_b=0, lamp_b=4, lock_b=0이다. solar_on_b=1이고 solar_spare_da가 0에서 80이 된 주기를 1번째로 세어 300번째 주기에 시작을 누르면 relay_b=0, lamp_b=4이고, 599번째 주기까지 그대로이다가 600번째 주기에 버튼 없이 relay_b=1, offer_b_da=80이다. 700번째 주기에 시작을 누르면 그 주기에 relay_b=1이다
- **출처:** REQ-42-A10, REQ-42-A6, REQ-42-A4, REQ-42-A1, REQ-42, REQ-43, REQ-35, REQ-14, REQ-19-A11, REQ-21-A1, REQ-21-A4, REQ-12, REQ-11, REQ-8, REQ-8-A9, REQ-11-A12, REQ-14-A2, REQ-14-A5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(session_b) != 'Paused' and start_sig_b and car_b == 'Request' and not overcut_b and not power_ok_b` | `session_b == 'Paused'` | 조건부 증명 |

### CHG-127 기다리던 차가 준비됐지만 집 사정이나 태양광이 안 되거나 고장임 (커넥터 B)

**When** 직전 `session_b`가 `Waiting`이고 `off_b`가 거짓이고 `wait_over_b`도 `power_ok_b`도 아닌 주기에 `car_b`가 `Request`이면, 충전 제어기는 `session_b`를 `Paused`로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 60초 안에 준비된 차의 시작은 유효하므로 여유가 생기면 이어서 충전한다.
- **검증:** 시험: home_limit_da=400, home_load_da=400, car_b=1에서 시작을 누르고 100주기 뒤 car_b가 2가 되면 relay_b=0, lamp_b=4이고, 그대로 10000주기가 지나도 lamp_b=4이다
- **출처:** REQ-42-A10, REQ-42-A6, REQ-42, REQ-35, REQ-14, REQ-12, REQ-11, REQ-2-A3, REQ-8-A4, REQ-8

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(session_b) == 'Waiting' and car_b == 'Request' and not off_b and not wait_over_b and not power_ok_b` | `session_b == 'Paused'` | 조건부 증명 |

### CHG-128 충전 중 집 사정이나 태양광이 안 되거나 고장이 나면 쉼 (커넥터 B)

**If** 직전 `session_b`가 `Charging`이고 `car_b`가 `Request`이고 `off_b`가 거짓이고 `overcut_b`가 아닌 주기에 `power_ok_b`가 아니면, 충전 제어기는 `session_b`를 `Paused`로 해야 한다

- **분류:** 안전 · 필수 · EARS 이상 상황
- **근거:** 차는 6A보다 적게는 충전하지 못하므로 같은 주기에 끊어 집 전체 전류가 한도를 넘지 않게 한다. 정상인 집 전류 측정값이 60초 넘게 없어도 쉰다. 두 대가 함께 충전 중이면 두 커넥터의 조건이 같으므로 같은 주기에 둘 다 쉰다. 누설이나 90.0도를 넘는 과열로 고장이 나도 같은 주기에 끊고, 고장이 풀리면 이어서 충전하도록 요청을 남긴다. 태양광 모드인 차는 태양광이 모자란 채 6A로 버틴 시간이 합쳐서 10분을 넘으면 그 차만 쉰다.
- **검증:** 시험: car_a=0, home_limit_da=400으로 충전 중 home_load_da가 341이 된 주기에 relay_b=0, offer_b_da=0, lamp_b=4이다. home_load_da가 100이다가 -1이나 1001이 되어 이어지면 600번째 주기까지 relay_b=1이고 601번째 주기에 relay_b=0, lamp_b=4이다. 두 대가 함께 충전 중이고 home_limit_da=400일 때 home_load_da가 340이면 둘 다 30으로 계속 충전하고, 341이 된 주기에 relay_b=0, relay_a=0, lamp_b=4, lamp_a=4이다 충전 중 leak_b가 1이 되거나 temp_b_dc가 901이 된 주기에 relay_b=0, offer_b_da=0, lock_b=0, lamp_b=4이고, 커넥터 A가 충전 중이었으면 relay_a=1 그대로이다. solar_on_b=1, solar_spare_da=160으로 충전 중 solar_spare_da가 0이 되어 이어지면 600초(6000번째 주기)까지 relay_b=1, offer_b_da=60이고 6001번째 주기에 relay_b=0, lamp_b=4, lock_b=1이며, 커넥터 A가 태양광 모드가 아니면 relay_a=1 그대로이다
- **출처:** REQ-48-A4, REQ-48-A3, REQ-48-A2, REQ-47-A2, REQ-42-A10, REQ-42-A8, REQ-42-A5, REQ-40-A1, REQ-42-A4, REQ-43-A2, REQ-42-A1, REQ-42, REQ-43, REQ-33, REQ-35, REQ-36, REQ-14, REQ-22, REQ-8, REQ-11, REQ-8-A1, REQ-8-A9, REQ-11-A12, REQ-17-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(session_b) == 'Charging' and car_b == 'Request' and not off_b and not overcut_b and not power_ok_b` | `session_b == 'Paused'` | 조건부 증명 |

### CHG-129 여유가 생기고 고장이 풀릴 때까지 쉼 (커넥터 B)

**While** 직전 `session_b`가 `Paused`이고 `car_b`가 `Request`이고 `off_b`가 거짓이고 `start_sig_b`가 없고 `resume_ok_b`가 아닌 동안, 충전 제어기는 `session_b`를 `Paused`로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 시작을 기억한 채 여유를 기다린다. 쉬는 시간에는 제한이 없다.
- **검증:** 시험: 쉬는 중 home_load_da를 99주기 동안 충분하게 했다가 1주기 모자라게 하고 다시 99주기 충분하게 해도 relay_b=0, lamp_b=4이다
- **출처:** REQ-60-A1, REQ-42-A2, REQ-42, REQ-35, REQ-36, REQ-14, REQ-20-A1, REQ-19-A11, REQ-21-A1, REQ-21-A4, REQ-11, REQ-8, REQ-11-A1, REQ-8-A4, REQ-8-A9, REQ-11-A12, REQ-12, REQ-17-A3, REQ-17-A6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(session_b) == 'Paused' and car_b == 'Request' and not off_b and not start_sig_b and not resume_ok_b` | `session_b == 'Paused'` | 조건부 증명 |

### CHG-130 여유가 생기고 고장이 풀리면 이어서 충전 (커넥터 B)

**When** 직전 `session_b`가 `Paused`이고 `car_b`가 `Request`이고 `off_b`가 거짓이고 `start_sig_b`가 없는 주기에 `resume_ok_b`이고 `clear_b`이면, 충전 제어기는 `session_b`를 `Charging`으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 사람이 다시 누르지 않아도 이어서 충전하되, 릴레이가 자주 붙었다 떨어졌다 하지 않게 한다.
- **검증:** 시험: car_a=0, home_limit_da=400, home_load_da=400으로 시작을 누르고 쉬던 중 home_load_da를 200으로 낮춘 주기를 1번째로 세면 99번째 주기까지 relay_b=0이고, 100번째 주기에 버튼 없이 relay_b=1, lamp_b=2, offer_b_da=min(cable_b_da, 200)이다. 충전 중 home_load_da를 400으로 올려 쉬게 하고 200으로 낮춰 잇기를 되풀이하면, 세 번째로 쉬기 시작한 주기로부터 2999주기째까지 relay_b=0이고 3000주기째에 relay_b=1이다. 두 대가 함께 쉬던 때의 시험은 CHG-065와 CHG-066에 있다 car_a=0이고 여유가 있을 때, 충전 중 leak_b가 1이 되었다가 0이 된 주기를 0번째로 세면 599번째 주기까지 relay_b=0, fault_b=1이고, 600번째 주기에 버튼과 카드 없이 fault_b=0, relay_b=1, lock_b=1이다. 커넥터 A가 충전 중이면 610번째 주기에 relay_b=1이다. solar_on_b=1, solar_spare_da=0으로 쉬던 중 solar_spare_da가 80이 된 주기를 1번째로 세면 599번째 주기까지 relay_b=0이고 600번째 주기에 relay_b=1, offer_b_da=80이다. 300번째 주기에 한 번 59가 되면 그다음 주기부터 다시 600주기를 센다. solar_spare_da=0으로 쉬던 중 solar_on_b가 0이 되면 그 주기에 relay_b=1이고 offer_b_da는 케이블과 집 여유 중 작은 값이다
- **출처:** REQ-60-A1, REQ-59-A3, REQ-54-A3, REQ-52-A9, REQ-52, REQ-54, REQ-55, REQ-52-A1, REQ-52-A2, REQ-52-A3, REQ-51-A2, REQ-49-A4, REQ-46-A1, REQ-42-A10, REQ-49, REQ-42-A6, REQ-40-A1, REQ-42-A4, REQ-40-A2, REQ-42-A1, REQ-34-A2, REQ-42, REQ-43, REQ-35, REQ-35-A1, REQ-14, REQ-20-A1, REQ-17-A13, REQ-11, REQ-12, REQ-11-A1, REQ-8-A1, REQ-11-A3, REQ-8-A9, REQ-11-A11, REQ-11-A12, REQ-17-A1, REQ-17-A3, REQ-17-A5, REQ-17-A6, REQ-17-A4, REQ-14-A3, REQ-17-A12

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(session_b) == 'Paused' and car_b == 'Request' and not off_b and not start_sig_b and resume_ok_b and clear_b` | `session_b == 'Charging'` | 조건부 증명 |

### CHG-131 쉬는 중 차가 요구를 멈춰도 요청 유지 (커넥터 B)

**While** 직전 `session_b`가 `Paused`이고 `car_b`가 `NotReady`이고 `off_b`가 거짓이고 `start_sig_b`가 없는 동안, 충전 제어기는 `session_b`를 `Paused`로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 쉬는 동안 차가 준비 안 됨으로 바뀌어도 요청을 시간 제한 없이 유지한다.
- **검증:** 시험: car_a=0이고 1시간 안에 세 번째 쉼이 아닐 때, 쉬는 중 car_b가 2에서 1로 바뀌어 10000주기가 지나도 relay_b=0, lamp_b=4이다. 그동안 여유가 100주기 이상 이어졌으면 car_b가 다시 2가 된 주기에 버튼 없이 relay_b=1이다. 같은 조건에서 커넥터 A가 충전 중이면, car_b가 다시 2가 된 주기를 0번째로 세어 10번째 주기에 relay_b=1이고 offer_b_da와 offer_a_da가 같다
- **출처:** REQ-35, REQ-14, REQ-11-A3, REQ-8-A9, REQ-17-A5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(session_b) == 'Paused' and car_b == 'NotReady' and not off_b and not start_sig_b` | `session_b == 'Paused'` | 조건부 증명 |

### CHG-133 여유가 이어진 시간 세기 (커넥터 B)

충전 제어기는 `resume_cnt_b`를 `test_shut_b`이면 0으로, `test_shut_b`가 아니고 직전 `session_b`가 `Paused`이고 같은 주기에 `home_load_ok`이고 `enough`이면 직전 `resume_cnt_b`에 1을 더한 값(최대 100)으로, `test_shut_b`가 아니고 직전 `session_b`가 `Paused`가 아니고 같은 주기에 `home_load_ok`이고 `enough`이면서 (`solar_ok_b`가 아니거나 `yield_b`이거나 `cut_again_b`)이면 100으로, 모두 아니면 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 여유가 잠깐 생긴 것인지 이어지는 것인지 가려낸다.
- **검증:** 시험: CHG-129, CHG-130, CHG-131의 시험으로 확인한다
- **출처:** REQ-60-A1, REQ-59-A3, REQ-52-A14, REQ-59, REQ-42-A10, REQ-42-A6, REQ-40-A2, REQ-42, REQ-43, REQ-14, REQ-11, REQ-11-A1, REQ-8-A1, REQ-8-A4, REQ-8-A9, REQ-17-A1, REQ-17-A6, REQ-14-A3, REQ-14-A6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `resume_cnt_b == (cycle(0) if test_shut_b else min(pre(resume_cnt_b) + cycle(1), cycle(100)) if pre(session_b) == 'Paused' and home_load_ok and enough else cycle(100) if pre(session_b) != 'Paused' and home_load_ok and enough and (not solar_ok_b or yield_b or cut_again_b) else cycle(0))` | 조건부 증명 |

### CHG-135 쉬는 중 표시 (커넥터 B)

**While** 같은 주기의 `session_b`가 `Paused`인 동안, 충전 제어기는 `lamp_b`를 `LampWaiting`으로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 충전이 끝난 것이 아니라 여유를 기다리는 중임을 알린다. 센서 이상이나 고장으로 쉬는 동안에도 같다.
- **검증:** 시험: 집 사정으로 쉬는 모든 주기에서 lamp_b=4이다
- **출처:** REQ-59-A3, REQ-60-A1, REQ-52-A3, REQ-42-A4, REQ-42, REQ-35, REQ-33-A2, REQ-14, REQ-19-A11, REQ-3-A2, REQ-8-A4, REQ-8-A6, REQ-8-A9, REQ-11-A12, REQ-14-A5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `session_b == 'Paused'` | `lamp_b == 'LampWaiting'` | 조건부 증명 |

### CHG-136 쉬는 중에 누른 시작은 취소 (커넥터 B)

**When** 직전 `session_b`가 `Paused`이고 `plugged_b`인 주기에 `start_sig_b`가 생기면, 충전 제어기는 `session_b`를 `Idle`로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 쉬는 중에 시작을 새로 누르면 충전 요청을 취소한다. 여유가 돌아와도 저절로 시작하지 않는다.
- **검증:** 시험: car_a=0, home_limit_da=400, home_load_da=400으로 쉬던 중 시작을 놓았다가 누른 주기에 relay_b=0이고, 한 번도 충전하지 않았으면 lamp_b=1, 충전하다가 쉬던 중이었으면 lamp_b=4, lock_b=1이며, home_load_da가 0이 되어 1000주기가 지나도 relay_b=0이다. 시작을 놓았다가 다시 누르면 relay_b=1이다. car_b=1에서도 취소된다
- **출처:** REQ-52-A14, REQ-42, REQ-35, REQ-33-A1, REQ-14, REQ-30-A1, REQ-19-A6, REQ-11-A4, REQ-11-A10, REQ-11-A11, REQ-11-A12, REQ-14-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(session_b) == 'Paused' and plugged_b and start_sig_b` | `session_b == 'Idle'` | 조건부 증명 |

### CHG-140 가장 최근 쉼부터 지난 시간 (커넥터 B)

충전 제어기는 `rest_age1_b`를 같은 주기의 `car_b`가 `NoCar`이면 36001로, `home_rest_b`이면 0으로, 둘 다 아니면 직전 `rest_age1_b`에 1을 더한 값(최대 36001)으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 쉬기 시작한 때부터 5분이 지났는지와, 1시간 안에 몇 번 쉬었는지를 가려낸다.
- **검증:** 시험: CHG-130과 CHG-142의 시험과, 두 번 쉰 뒤 car_b가 한 주기 0이 되고 나서 다시 시작해 쉬면 여유가 100주기 이어지면 끝나는 것으로 확인한다
- **출처:** REQ-42-A10, REQ-42-A3, REQ-42, REQ-35, REQ-35-A1, REQ-14, REQ-11-A1, REQ-11-A6, REQ-11-A8, REQ-8-A17, REQ-17-A7

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `rest_age1_b == (cycle(36001) if car_b == 'NoCar' else cycle(0) if home_rest_b else min(pre(rest_age1_b) + cycle(1), cycle(36001)))` | 조건부 증명 |

### CHG-141 두 번째로 최근 쉼부터 지난 시간 (커넥터 B)

충전 제어기는 `rest_age2_b`를 같은 주기의 `car_b`가 `NoCar`이면 36001로, `home_rest_b`이면 직전 `rest_age1_b`에 1을 더한 값(최대 36001)으로, 둘 다 아니면 직전 `rest_age2_b`에 1을 더한 값(최대 36001)으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 새로 쉬기 시작한 것이 1시간 안에 세 번째인지 가려낸다.
- **검증:** 시험: CHG-142의 시험으로 확인한다
- **출처:** REQ-14, REQ-11-A1, REQ-11-A6, REQ-11-A8, REQ-8-A17, REQ-17-A7

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `rest_age2_b == (cycle(36001) if car_b == 'NoCar' else min(pre(rest_age1_b) + cycle(1), cycle(36001)) if home_rest_b else min(pre(rest_age2_b) + cycle(1), cycle(36001)))` | 조건부 증명 |

### CHG-142 1시간 안에 세 번째 쉼 (커넥터 B)

충전 제어기는 `long_rest_b`를 같은 주기에 `home_rest_b`이면 직전 `rest_age2_b`에 1을 더한 값이 36000(1시간) 이하일 때 참으로, 그보다 크면 거짓으로 하고, `home_rest_b`가 아니면 같은 주기의 `session_b`가 `Paused`이고 직전 `long_rest_b`가 참일 때만 참으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 집에서 많이 써서 쉰 것이 1시간 안에 세 번째면 그때부터는 5분도 지나야 다시 붙인다.
- **검증:** 시험: car_a=0일 때, 첫 번째 쉼과 세 번째 쉼이 시작된 주기의 차이가 36000이면 세 번째 쉼은 여유가 있어도 3000주기를 채워야 끝나고, 36001이면 여유가 100주기 이어지면 끝난다
- **출처:** REQ-14, REQ-11-A1, REQ-11-A6, REQ-11-A7, REQ-11-A8, REQ-11-A11, REQ-11-A12, REQ-17-A7

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(long_rest_b, pre(rest_age2_b) + cycle(1) <= cycle(36000) if home_rest_b else (session_b == 'Paused' and pre(long_rest_b)))` | 조건부 증명 |

### CHG-143 상대에게 먼저 낮추라고 하고 1초를 기다림 (커넥터 B)

**When** `enter_b`이고 `clear_b`도 `turn_b`도 아니면, 충전 제어기는 `session_b`를 `Joining`으로 해야 한다

- **분류:** 안전 · 필수 · EARS 이벤트
- **근거:** 커넥터 A가 충전 중이면 A에 내주는 전류를 먼저 낮추고 1초 뒤에 B를 붙인다. 기다리는 동안 B에는 전기가 통하지 않는다.
- **검증:** 시험: home_limit_da=400, home_load_da=320, 두 케이블이 320이고 커넥터 A가 혼자 80으로 충전 중일 때 car_b=2에서 시작을 누른 주기를 0번째로 세면, 0~9번째 주기에 relay_b=0, offer_b_da=0, lamp_b=4, relay_a=1, offer_a_da=40이고, 10번째 주기에 relay_b=1, offer_b_da=40, offer_a_da=40이다. meas_a_da가 0이거나 80이어도 같다
- **출처:** REQ-14, REQ-17-A13, REQ-15-A8, REQ-14-A7, REQ-15-A1, REQ-15-A2, REQ-17-A2, REQ-14-A2, REQ-11, REQ-12, REQ-17-A3, REQ-17-A4, REQ-17-A5, REQ-17-A6, REQ-15-A7, REQ-17-A11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `enter_b and not clear_b and not turn_b` | `session_b == 'Joining'` | 조건부 증명 |

### CHG-144 기다린 뒤에 붙임 (커넥터 B)

**When** 직전 `session_b`가 `Joining`이나 `Queued`이고 `car_b`가 `Request`이고 `off_b`가 거짓이고 `power_ok_b`인 주기에 `clear_b`이면, 충전 제어기는 `session_b`를 `Charging`으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** A를 낮춘 지 1초가 되거나, 기다리게 한 A의 충전이 끝나면 붙인다.
- **검증:** 시험: CHG-143의 시험으로 확인한다. 기다리는 중 stop_btn_a=1이 되면 그 주기에 relay_a=0, relay_b=1, offer_b_da=80이다
- **출처:** REQ-14, REQ-15-A8, REQ-14-A7, REQ-17-A13, REQ-15-A1, REQ-15-A2, REQ-17-A2, REQ-14-A2, REQ-11, REQ-12, REQ-17-A4, REQ-17-A5, REQ-15-A7, REQ-17-A11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(session_b) in {'Joining', 'Queued'} and car_b == 'Request' and not off_b and power_ok_b and clear_b` | `session_b == 'Charging'` | 조건부 증명 |

### CHG-145 1초나 차례를 기다리다 집 사정이 안 되거나 고장임 (커넥터 B)

**If** 직전 `session_b`가 `Joining`이나 `Queued`이고 `car_b`가 `Request`이고 `off_b`가 거짓인 주기에 `power_ok_b`가 아니면, 충전 제어기는 `session_b`를 `Paused`로 해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 그사이 남는 전류가 6A보다 작아지면 새로 시작할 때와 같이 쉰다.
- **검증:** 시험: CHG-143의 시험에서 기다리는 중 home_load_da가 341이 되면 그 주기에 relay_b=0, relay_a=0, lamp_b=4, lamp_a=4이다
- **출처:** REQ-42-A10, REQ-42-A1, REQ-42, REQ-33, REQ-35, REQ-14, REQ-15-A8, REQ-14-A7, REQ-8, REQ-11, REQ-12

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(session_b) in {'Joining', 'Queued'} and car_b == 'Request' and not off_b and not power_ok_b` | `session_b == 'Paused'` | 조건부 증명 |

### CHG-146 1초나 차례를 기다리다 차가 준비 안 됨으로 바뀜 (커넥터 B)

**While** 직전 `session_b`가 `Joining`이나 `Queued`이고 `car_b`가 `NotReady`이고 `off_b`가 거짓이고 `start_sig_b`가 없는 동안, 충전 제어기는 `session_b`를 `Paused`로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 차가 아니라 전류를 기다리던 중이므로, 전류 여유를 기다리며 쉬는 중에 차가 준비 안 됨으로 바뀐 때와 같이 요청을 시간 제한 없이 유지한다.
- **검증:** 시험: CHG-143의 시험에서 기다리는 중 car_b가 1이 되면 relay_b=0, lamp_b=4이고, 10000주기가 지나도 lamp_b=4이다
- **출처:** REQ-35, REQ-14, REQ-15-A8, REQ-14-A7, REQ-11-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(session_b) in {'Joining', 'Queued'} and car_b == 'NotReady' and not off_b and not start_sig_b` | `session_b == 'Paused'` | 조건부 증명 |

### CHG-147 1초를 기다리는 중 표시 (커넥터 B)

**While** 같은 주기의 `session_b`가 `Joining`인 동안, 충전 제어기는 `lamp_b`를 `LampWaiting`으로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 시작은 받았고 곧 충전한다는 것을 알린다.
- **검증:** 시험: CHG-143의 시험으로 확인한다
- **출처:** REQ-14, REQ-3-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `session_b == 'Joining'` | `lamp_b == 'LampWaiting'` | 조건부 증명 |

### CHG-148 붙기 전에 기다린 시간 세기 (커넥터 B)

충전 제어기는 `join_cnt_b`를 직전 `session_b`가 `Joining`이면 직전 `join_cnt_b`에 1을 더한 값(최대 10)으로, 아니면 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 커넥터 A를 낮춘 지 1초(10주기)가 되었는지 가려낸다.
- **검증:** 시험: CHG-143의 시험으로 확인한다
- **출처:** REQ-14, REQ-15-A1, REQ-15-A2, REQ-17-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `join_cnt_b == (min(pre(join_cnt_b) + cycle(1), cycle(10)) if pre(session_b) == 'Joining' else cycle(0))` | 조건부 증명 |

### CHG-149 커넥터 A 때문에 차례를 기다림 (커넥터 B)

**When** `turn_b`이고 직전 `session_b`가 `Paused`가 아니면, 충전 제어기는 `session_b`를 `Queued`로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 두 시작을 함께 누르면 한 대씩 붙이고, 다 찼던 차는 충전 중인 다른 차에 끼어들기 전에 기다린다. 그동안 A는 전류를 낮추지 않고 계속 충전한다.
- **검증:** 시험: 두 케이블 320, home_limit_da=400, home_load_da=0. B의 차가 다 찬 뒤(car_b=3) A가 혼자 320으로 충전 중일 때 car_b=2로 바꾸고 시작을 누른 주기를 0번째로 세면, 0~5989번째 주기에 relay_b=0, lamp_b=4, offer_a_da=320이고, 5990~5999번째 주기에 relay_b=0, offer_a_da=200이고, 6000번째 주기에 relay_b=1, offer_b_da=200, offer_a_da=200이다. 그동안 relay_a=1이다
- **출처:** REQ-46-A1, REQ-14, REQ-15-A8, REQ-14-A7, REQ-21, REQ-19-A8

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `turn_b and pre(session_b) != 'Paused'` | `session_b == 'Queued'` | 조건부 증명 |

### CHG-153 쉬다가 이을 때 차례를 기다림 (커넥터 B)

**When** `turn_b`이고 직전 `session_b`가 `Paused`이면, 충전 제어기는 `session_b`를 `Paused`로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 함께 쉬던 두 대를 한꺼번에 붙이지 않고 한 대씩 붙인다.
- **검증:** 시험: CHG-065의 시험으로 확인한다
- **출처:** REQ-14, REQ-17-A13, REQ-14-A7

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `turn_b and pre(session_b) == 'Paused'` | `session_b == 'Paused'` | 조건부 증명 |

### CHG-154 차례까지 남은 시간 세기 (커넥터 B)

충전 제어기는 `hold_cnt_b`를, 같은 주기의 `session_b`가 `Waiting`, `Queued`, `Joining`, `Paused` 중 하나이고 같은 주기의 `session_a`가 `Charging`, `Queued`, `Joining`, `Paused` 중 하나이면 다음 값으로(곧, `later_b`이면 `hold_left_b`와 `turn_gap`과 `cut_gap_b` 중 가장 큰 값으로, `later_b`가 아니면 `hold_left_b`와 `cut_gap_b` 중 큰 값으로), 아니면 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 커넥터 A 때문에 얼마나 더 기다려야 하는지 센다. 기다리게 한 A의 충전이 끝나면 기다릴 까닭이 없으므로 지운다.
- **검증:** 시험: CHG-149, CHG-064, CHG-065의 시험으로 확인한다. CHG-149의 시험에서 1000번째 주기에 car_a=3이 되면 그 주기에 relay_b=1이고, 1000번째 주기에 (카드 없이) stop_btn_b를 눌렀다 떼고 시작을 다시 누르면 다시 누른 주기부터 6000주기 뒤에 붙는다
- **출처:** REQ-54, REQ-54-A1, REQ-14, REQ-19-A8, REQ-17-A13, REQ-15-A8, REQ-14-A7

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `hold_cnt_b == (max(max(hold_left_b, turn_gap) if later_b else hold_left_b, cut_gap_b) if session_b in {'Waiting', 'Queued', 'Joining', 'Paused'} and session_a in {'Charging', 'Queued', 'Joining', 'Paused'} else cycle(0))` | 조건부 증명 |

### CHG-155 다 찼던 차인지 저장 (커넥터 B)

충전 제어기는 `was_full_b`를, 같은 주기에 `car_b`가 `Full`이면 참으로, `car_b`가 `NoCar`이거나 같은 주기의 `session_b`가 `Charging`이면 거짓으로, 모두 아니면 직전 값으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 다 찼던 차가 다시 전기를 요구해 시작하는 것인지 가려낸다.
- **검증:** 시험: CHG-149의 시험에서 car_b를 0으로 했다가 2로 하고 시작을 누르면 10주기 뒤에 relay_b=1이다. 6000주기를 기다려 충전을 시작한 뒤 정지하고 다시 시작을 누를 때도 10주기 뒤에 붙는다
- **출처:** REQ-14, REQ-14-A7

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(was_full_b, car_b == 'Full' or (pre(was_full_b) and car_b != 'NoCar' and session_b != 'Charging'))` | 조건부 증명 |

### CHG-156 차가 마지막으로 지킨 전류 저장 (커넥터 B)

충전 제어기는 `follow_b_da`를, 직전 `session_b`가 `Charging`이 아니면 0으로, `Charging`이고 같은 주기에 `over_b`가 아니면 직전 `offer_b_da`로, `Charging`이고 `over_b`이면 직전 `follow_b_da`와 직전 `offer_b_da` 중 큰 값으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상시
- **근거:** 줄이라고 알린 전류를 아직 따라오는 중인 차(5초를 봐준다)와 스스로 더 쓰는 차(바로 끊는다)를 가려낸다.
- **검증:** 시험: CHG-120의 시험으로 확인한다. 100씩으로 줄인 뒤 meas_b_da가 100으로 한 번 내려갔다가 다시 200이 되면 그 주기에 끊긴다
- **출처:** REQ-14, REQ-8-A20, REQ-8-A11, REQ-15-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `follow_b_da == (dA(0) if pre(session_b) != 'Charging' else (max(pre(follow_b_da), pre(offer_b_da)) if over_b else pre(offer_b_da)))` | 조건부 증명 |

### CHG-157 예약 시간 밖에는 충전하지 않음 (커넥터 B)

**While** `plugged_b`이고 `sched_block_b`인 동안, 충전 제어기는 `session_b`를 `Idle`로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 예약을 켜 둔 커넥터가 비싼 시간에 충전하지 않게 한다. 끝 시각이 된 주기에 바로 끊는다.
- **검증:** 시험: sched_on_b=1, sched_start_b_min=1380, sched_end_b_min=420으로 충전 중 clock_min이 419에서 420이 된 주기에 relay_b=0, offer_b_da=0이다. clock_min=720에서 시작을 눌러도 relay_b=0이다. sched_on_b=0으로 clock_min=720에서 충전 중 sched_on_b가 1이 된 주기에 relay_b=0이다. sched_start_b_min=600, sched_end_b_min=700이면 599와 700에서 relay_b=0이고 600과 699에서는 충전할 수 있다. solar_on_b=1, solar_spare_da=300이고 sched_on_b=1이면 clock_min=720에서 relay_b=0이다. clock_min=720에서 예약을 걸어 둔 차에 우선 버튼을 누르면 relay_b=1이고 clock_min이 1380, 420을 지나도 이어지며, car_b가 3이 되었다가 2가 되면 relay_b=0이다
- **출처:** REQ-53, REQ-53-A1, REQ-49-A5, REQ-49-A4, REQ-49, REQ-42-A4, REQ-44-A1, REQ-44, REQ-14, REQ-25-A5, REQ-26-A1, REQ-22, REQ-20, REQ-19, REQ-22-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `plugged_b and sched_block_b` | `session_b == 'Idle'` | 조건부 증명 |

### CHG-158 예약 시간을 기다리는 표시 (커넥터 B)

**While** 같은 주기의 `session_b`가 `Idle`이고 `plugged_b`이고 `sched_wait_b`이고 `booked_b`인 동안, 충전 제어기는 `lamp_b`를 `LampWaiting`으로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 카드를 대고 시작 버튼까지 눌러 예약이 걸렸고 시각이 되면 충전한다는 것을 알려, 예약이 안 먹은 줄 알고 전화하지 않게 한다.
- **검증:** 시험: sched_on_b=1, sched_start_b_min=1380, sched_end_b_min=420, clock_min=720에서 카드를 대고 시작을 누른 주기부터 car_b가 1이나 2이면 lamp_b=4이고, 3이면 3, 0이면 0이다. 끝 시각이 되어 끊긴 주기부터도 lamp_b=4이다. 잠기지 않은 채 기다리는 중에 (카드 없이) stop_btn_b를 눌렀다 떼면 그 주기부터 건너뛴 예약 시간이 끝날 때까지 lamp_b=1이고, 끝난 주기부터 다시 4이다
- **출처:** REQ-59-A3, REQ-14, REQ-26-A1, REQ-19-A10, REQ-19-A11, REQ-3-A2, REQ-21, REQ-21-A3, REQ-22-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `session_b == 'Idle' and plugged_b and sched_wait_b and booked_b` | `lamp_b == 'LampWaiting'` | 조건부 증명 |

### CHG-159 차례를 기다리는 표시 (커넥터 B)

**While** 같은 주기의 `session_b`가 `Queued`인 동안, 충전 제어기는 `lamp_b`를 `LampWaiting`으로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 시작은 받았고 차례가 되면 충전한다는 것을 알린다.
- **검증:** 시험: CHG-149의 시험으로 확인한다
- **출처:** REQ-14, REQ-3-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `session_b == 'Queued'` | `lamp_b == 'LampWaiting'` | 조건부 증명 |

### CHG-161 예약으로 저절로 시작하지 않기로 했는지 저장 (커넥터 B)

충전 제어기는 `sched_spent_b`를, 같은 주기에 `sched_on_b`가 참이고 `user_b`가 0이 아니면서 다음 네 가지 가운데 하나라도 맞으면((1) 직전 `sched_spent_b`가 참이고, 예약 시간이 막 끝난 주기(직전 `sched_prev_b`가 참이고 `sched_window_b`가 아님)도, 예약 시간 밖(`sched_block_b`)에서 시작을 새로 누른(`press_b`) 주기도 아님, (2) `plugged_b`이고 `stop_b`임, (3) `sched_open_b`이고, `release_b`이거나, `car_b`가 `Full`이거나, `overcut_b`이거나, 직전 `session_b`가 `Paused`인데 `start_sig_b`가 생겼거나, 직전 `session_b`가 `Charging`인데 `car_b`가 `NotReady`임, (4) `skip_back_b`임) 참으로, 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 사람이 멈췄거나 끝난 충전이 예약 때문에 저절로 다시 시작되지 않게 한다. 예약 시간을 기다리는 동안 정지를 누르면 다가오는 예약 시간 한 번을 건너뛴다. 예약 시간이 끝나면 지워지므로 그다음 시작 시각에는 다시 저절로 시작한다.
- **검증:** 시험: sched_on_b=1, sched_start_b_min=1380, sched_end_b_min=420, car_b=2, car_a=0. 카드를 대고 시작을 눌러 예약을 걸어 둔다. 예약 시간 안에 버튼 없이 충전 중 주인이 card_id를 다시 대면 그 주기에 relay_b=0, lock_b=0, lamp_b=1이고, 끝 시각까지 relay_b=0이며, user_b는 그대로이고, 시작만 누르면 relay_b=0이고, 카드를 다시 대고 시작을 누르면 relay_b=1이다. 예약 시각을 기다리다 정지로 건너뛰기로 한 뒤 clock_min=1300에서 시작을 누르면 lamp_b=4가 되고 1380에 relay_b=1이다. 다음 날 시작 시각에는 버튼 없이 relay_b=1이다. 예약 시간 안에 car_b가 3이 됐다가 2가 되어도 relay_b=0이다. clock_min=720에서 stop_btn_b를 눌렀다 떼면 그날 밤 1380부터 다음 날 419까지 버튼 없이는 relay_b=0이고, 그다음 1380이 된 주기에 버튼 없이 relay_b=1이다
- **출처:** REQ-52-A15, REQ-52-A6, REQ-52-A7, REQ-52-A11, REQ-52-A12, REQ-49-A1, REQ-49, REQ-34-A2, REQ-14, REQ-28-A3, REQ-25-A8, REQ-28-A2, REQ-31-A2, REQ-27-A1, REQ-2-A1, REQ-19-A10, REQ-19-A11, REQ-19, REQ-4, REQ-3-A1, REQ-5-A1, REQ-11-A4, REQ-19-A1, REQ-19-A3, REQ-19-A4, REQ-19-A5, REQ-19-A6, REQ-19-A7

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(sched_spent_b, sched_on_b and user_b != 0 and (skip_back_b or (pre(sched_spent_b) and not (pre(sched_prev_b) and not sched_window_b) and not (sched_block_b and press_b)) or (plugged_b and stop_b) or (sched_open_b and (release_b or car_b == 'Full' or overcut_b or (pre(session_b) == 'Paused' and start_sig_b) or (pre(session_b) == 'Charging' and car_b == 'NotReady')))))` | 조건부 증명 |

### CHG-162 예약 시작이 늦어지지 않음 (커넥터 B)

**While** `cut_back_b`가 아니고 `sched_live_b`이고 `user_b`가 0이 아니고 `car_b`가 `Request`이고 `power_ok_b`이고 `clear_b`이고 `overcut_b`가 아니고, 직전 `session_b`가 `Paused`가 아니거나 `resume_ok_b`이면서 `start_sig_b`가 없는 동안, 충전 제어기는 `session_b`를 `Charging`으로 해야 한다

- **분류:** 제약 · 필수 · EARS 상태
- **근거:** 시작 시각에서 늦어도 10분 안에는 충전되고 있어야 예약이 안 먹은 줄 알고 전화하는 일이 없다. 나중에 다른 기다림이 생겨도 지켜야 하는 한계이다.
- **검증:** 시험: home_limit_da=400, sched_on_b=1, car_b=2, car_a=0에서 시작 시각이 된 주기를 0번째로 센다. home_load_da=0이면 0번째 주기에 relay_b=1이다. home_load_da=400이다가 5800번째 주기에 200이 되면 5899번째 주기에 relay_b=1이다. 옆 차 때문에 기다리는 것이 아니고, 남는 전류가 6A 이상인 상태가 6000번째 주기 전에 100주기 이어졌으면 6000번째 주기까지 한 번은 relay_b=1이 된다. 커넥터 A가 보통으로 충전 중이면 10번째 주기에 relay_b=1이다. solar_on_b=1, solar_spare_da=0이어도 결과가 모두 같다
- **출처:** REQ-54, REQ-52-A9, REQ-49-A5, REQ-47-A2, REQ-41-A4, REQ-42-A4, REQ-44, REQ-33, REQ-36-A2, REQ-14, REQ-26-A1, REQ-21, REQ-19, REQ-21-A1, REQ-21-A2, REQ-21-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not cut_back_b and sched_live_b and user_b != 0 and car_b == 'Request' and power_ok_b and clear_b and not overcut_b and (pre(session_b) != 'Paused' or (resume_ok_b and not start_sig_b))` | `session_b == 'Charging'` | 조건부 증명 |

### CHG-163 예약 시간 안이었는지 저장 (커넥터 B)

충전 제어기는 `sched_prev_b`를 같은 주기에 `sched_open_b`이면 참으로, 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 예약 시간이 막 끝난 주기를 가려내, 건너뛰기를 한 번만 하고 지운다.
- **검증:** 시험: CHG-161의 시험으로 확인한다
- **출처:** REQ-14, REQ-19-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(sched_prev_b, sched_open_b)` | 증명됨 |

### CHG-167 주인이 카드를 다시 대면 멈춤 (커넥터 B)

**When** `plugged_b`인 주기에 `release_b`이면, 충전 제어기는 `session_b`를 `Idle`로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 시작할 때 카드를 댄 사람은 그 카드를 다시 대서 바로 멈추고 커넥터를 뺄 수 있다. 고장으로 끊겨 풀리기를 기다리는 충전도 그 카드를 다시 대면 취소된다.
- **검증:** 시험: sched_on_b=0, user_b=5로 충전 중 card_id가 0에서 5가 된 주기에 relay_b=0, offer_b_da=0, lock_b=0, user_b=0, lamp_b=1이고, 그 뒤 카드를 떼고 시작을 눌러도 relay_b=0이다. card_id가 6이나 99이면 relay_b=1, lock_b=1이 그대로이다. 카드를 댄 채 시작을 눌러 충전이 시작된 뒤 100주기 더 대고 있어도 relay_b=1이고, 뗐다가 다시 대면 그 주기에 relay_b=0이다. user_b=3으로 충전 중 leak_b=1로 끊기고 leak_b=0이 된 뒤 600주기가 지나기 전에 card_id=3을 댔다 떼면, 댄 주기에 lamp_b=1이고 fault_b=1은 그대로이며, 고장이 풀린 뒤에도 relay_b=0이고 시작만 눌러도 relay_b=0이다. 카드를 다시 댔다 떼고 시작을 누르면 relay_b=1이다. card_id=4를 대면 취소되지 않고 고장이 풀린 주기에 relay_b=1이다
- **출처:** REQ-42-A4, REQ-34-A3, REQ-34-A2, REQ-34, REQ-14, REQ-28, REQ-28-A1, REQ-30, REQ-31-A1, REQ-31-A2, REQ-28-A3, REQ-28-A4, REQ-25-A8

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `plugged_b and release_b` | `session_b == 'Idle'` | 조건부 증명 |

### CHG-168 커넥터 잠금 (커넥터 B)

충전 제어기는 `lock_b`를, 같은 주기에 `car_b`가 `NoCar`가 아니고 `release_b`도 `faulted_b`도 아니면서 직전 `lock_b`가 참이거나 `lock_back_b`이거나 같은 주기의 `session_b`가 `Charging`이면 참으로, 아니면 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상시
- **근거:** 충전이 시작되면 잠그고, 시작할 때 댄 카드를 다시 대야만 푼다. 고장이 나면 차를 뺄 수 있게 카드 없이도 바로 푼다.
- **검증:** 시험: relay_b가 1이 된 첫 주기부터 lock_b=1이다. 그 뒤 car_b가 3이나 1이 되거나, 예약 끝 시각이 되거나, 집 여유가 모자라 쉬어도 lock_b=1이고, 다른 카드(6, 99)를 대도 1이다. 시작한 카드를 다시 댄 주기와 car_b가 0이 된 주기에 lock_b=0이다. 준비 안 된 차, 전류, 예약 시각을 기다리는 동안 한 번도 충전하지 않았으면 lock_b=0이다 leak_b가 1이 되거나 temp_b_dc가 901이 된 주기에 카드 없이 lock_b=0이고, 고장이 풀려 relay_b=1이 된 주기에 다시 1이다.
- **출처:** REQ-60-A1, REQ-59-A3, REQ-52-A5, REQ-52-A9, REQ-52, REQ-52-A1, REQ-52-A3, REQ-51-A2, REQ-49-A5, REQ-49-A4, REQ-42-A4, REQ-34, REQ-35, REQ-35-A1, REQ-33-A1, REQ-31-A4, REQ-14, REQ-28-A4, REQ-25-A8, REQ-27, REQ-28, REQ-28-A1, REQ-27-A1, REQ-27-A2, REQ-29-A1, REQ-29-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(lock_b, car_b != 'NoCar' and not release_b and not faulted_b and (pre(lock_b) or lock_back_b or session_b == 'Charging'))` | 조건부 증명 |

### CHG-169 충전이 멈춘 채 잠겨 있을 때의 표시 (커넥터 B)

**While** 같은 주기의 `session_b`가 `Idle`이고 `lock_b`가 참인 동안, 충전 제어기는 `lamp_b`를 `LampWaiting`으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 빼도 되는 줄 알고 잡아당기다가 커넥터가 망가지지 않게 한다.
- **검증:** 시험: lock_b=1이고 car_b가 1이나 2인 모든 주기에서 lamp_b는 2나 4이다
- **출처:** REQ-59-A3, REQ-49-A5, REQ-14, REQ-29, REQ-29-A2, REQ-27-A2, REQ-29-A4, REQ-25-A8

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `session_b == 'Idle' and lock_b` | `lamp_b == 'LampWaiting'` | 조건부 증명 |

### CHG-170 커넥터에 인증된 카드 (커넥터 B)

충전 제어기는 `user_b`를 같은 주기에 `card_back_b`이면 `saved_user_b`로, 아니고 `auth_keep_b`이면 직전 `user_b`로, 아니고 `bind_b`이면 `pend_now`로, 모두 아니면 0으로 해야 한다

- **분류:** 보안 · 필수 · EARS 상시
- **근거:** 등록된 카드를 대야만 충전할 수 있게 하고, 시작한 사람을 기억해 그 사람만 멈추고 풀 수 있게 한다.
- **검증:** 시험: car_b=2, car_a=0에서 card_id=5를 댄 주기에 user_b=5, user_a=0이다. car_b=2, car_a=2이고 둘 다 카드가 없을 때 card_id=5를 대면 user_b=0, user_a=0이고, A의 시작을 누른 주기에 user_a=5, relay_a=1, user_b=0이다. 같은 상태에서 버튼 없이 5분 뒤 커넥터 B의 예약 시작 시각이 되면 그 주기에 user_b=5, relay_b=1이다. car_b가 0이 된 주기에 user_b=0이다. sched_on_b=1로 충전하던 중 주인이 카드를 다시 대면 user_b는 그대로이고, 예약을 켠 적 없이 충전하던 중이면 0이 된다. car_b=2, car_a=0에서 6을 댔다 떼고 5를 대면 user_b=5이고, 시작을 누른 뒤 7을 대면 user_b=5 그대로이다. car_b=3, car_a=0, sched_on_b=1, clock_min=720에서 카드를 대고 시작을 누른 뒤 car_b가 2가 되면 lamp_b=4이고 예약 시작 시각에 relay_b=1이다. car_b=3, car_a=0, sched_on_b=0에서 card_id=5를 댄 주기에 user_b=5이고, 10분 안에 car_b가 2가 되고 시작을 누르면 relay_b=1이다. car_b=3, sched_on_b=0이고 커넥터 A가 6번 카드로 충전 중일 때 5를 대면 user_b=5이고, 6을 대면 user_b=0이다. car_b=3, sched_on_b=0이고 car_a=2에 카드가 없으면 5를 댄 주기에 user_a=5, user_b=0이다
- **출처:** REQ-52-A16, REQ-52-A14, REQ-52-A6, REQ-52-A12, REQ-52-A9, REQ-52, REQ-52-A1, REQ-52-A3, REQ-56, REQ-51-A2, REQ-42-A9, REQ-25-A9, REQ-42-A7, REQ-42-A2, REQ-34-A2, REQ-14, REQ-25-A7, REQ-28-A3, REQ-28-A4, REQ-25-A8, REQ-25, REQ-26, REQ-26-A1, REQ-25-A2, REQ-28-A2, REQ-27-A2, REQ-25-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `user_b == (saved_user_b if card_back_b else pre(user_b) if auth_keep_b else pend_now if bind_b else 0)` | 조건부 증명 |

### CHG-171 시작하지 않은 카드의 10분 세기 (커넥터 B)

충전 제어기는 `auth_cnt_b`를 같은 주기에 `auth_keep_b`이면 `auth_age_b`로, 아니고 `bind_b`이면 `pend_age`로, 둘 다 아니면 0으로 해야 한다

- **분류:** 보안 · 필수 · EARS 상시
- **근거:** 카드를 대고 10분이 지나도록 시작하지 않으면 그 카드는 없던 것으로 한다.
- **검증:** 시험: sched_on_b와 관계없이, 카드를 댄 주기를 0번째로 세어 6000번째 주기까지 user_b=5이고 6001번째 주기에 0이다. 6000번째 주기에 시작을 누르면 충전하고 6001번째이면 relay_b=0이다. 5000번째 주기에 같은 카드를 다시 대면 그때부터 6000번째 주기까지 user_b=5이다. 예약 시간 밖에서 시작까지 눌러 두면 20000주기 뒤에도 user_b=5이고 예약 시작 시각에 버튼 없이 relay_b=1이다
- **출처:** REQ-52-A12, REQ-14, REQ-26, REQ-26-A1, REQ-25-A5, REQ-25-A8

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `auth_cnt_b == (auth_age_b if auth_keep_b else pend_age if bind_b else cycle(0))` | 조건부 증명 |

### CHG-172 예약용 인증 저장 (커넥터 B)

충전 제어기는 `booked_b`를, 같은 주기에 `auth_keep_b`이면서 직전 `booked_b`가 참이거나 `sched_on_b`와 `auth_held_b`가 모두 참이면 참으로, `sched_on_b`가 참이고 `user_b`가 0이 아니면서 `press_b`이거나 `card_back_b`이거나 같은 주기의 `session_b`가 `Waiting`, `Queued`, `Joining`, `Paused`, `Charging` 중 하나이면 참으로, 모두 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 카드를 대고 시작까지 눌러 두면 10분과 관계없이 예약 시각에 충전하고, 다음 날 예약에도 카드를 다시 대지 않게 한다.
- **검증:** 시험: CHG-158, CHG-161, CHG-171의 시험으로 확인한다. 예약 충전 중 주인이 카드를 다시 대서 멈춘 뒤 다음 날 시작 시각이 되면 카드와 버튼 없이 relay_b=1, lock_b=1이다
- **출처:** REQ-52-A15, REQ-52-A6, REQ-52-A12, REQ-52-A11, REQ-52, REQ-52-A1, REQ-14, REQ-26-A1, REQ-28-A2, REQ-25-A4, REQ-31-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(booked_b, (auth_keep_b and (pre(booked_b) or (sched_on_b and auth_held_b))) or (sched_on_b and user_b != 0 and (press_b or card_back_b or session_b in {'Waiting', 'Queued', 'Joining', 'Paused', 'Charging'})))` | 조건부 증명 |

### CHG-174 주인이 멈춘 뒤인지 저장 (커넥터 B)

충전 제어기는 `self_stop_b`를 같은 주기에 `skip_back_b`이고 `cut_open_b`이고 `saved_lamp_b`가 `LampPlugged`이고 `saved_need_reset_b`가 거짓이거나, `auth_keep_b`이고 `session_b`가 `Charging`이 아니면서 다음 둘 중 하나이면(`own_stop_b`이거나, 직전 `self_stop_b`가 참이고, `miss_new_b`이면서 직전 `fault_rest_b`가 거짓인 주기가 아님) 참으로, 아니면 거짓으로 해야 한다

- **분류:** 보안 · 필수 · EARS 상시
- **근거:** 주인이 스스로 멈춘 뒤에는 예약 시간 안이라도 시작 버튼만으로 충전되지 않게 한다.
- **검증:** 시험: 예약 시간 안에 충전 중 주인이 카드를 다시 대서 멈춘 뒤 카드 없이 시작을 누르면 relay_b=0이다. 카드를 다시 댔다 떼고 시작을 누르면 relay_b=1, lock_b=1이다. 카드를 댄 채 정지로 멈춘 뒤에는, 정지를 놓고 시작을 눌러도 relay_b=0이다. 다음 날 시작 시각이 되면 카드와 버튼 없이 relay_b=1이다 user_b=5로 충전 중 leak_b=1로 끊긴 뒤 card_id=5를 댄 채 정지를 눌렀다 떼고, 카드를 떼고, 고장이 풀린 뒤 시작을 누르면 relay_b=0이고, 카드를 다시 댔다 떼고 시작을 누르면 relay_b=1이다. 세 번째 고장이고 예약이 켜져 있어 리셋을 기다리는 동안 예약 시작 시각이 지나간 뒤 리셋해도 같다.
- **출처:** REQ-52-A6, REQ-52-A11, REQ-34-A2, REQ-36-A2, REQ-36-A6, REQ-34-A1, REQ-14, REQ-31-A3, REQ-31-A2, REQ-31-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(self_stop_b, (skip_back_b and cut_open_b and saved_lamp_b == 'LampPlugged' and not saved_need_reset_b) or (auth_keep_b and session_b != 'Charging' and (own_stop_b or (pre(self_stop_b) and not (miss_new_b and not pre(fault_rest_b))))))` | 조건부 증명 |

### CHG-175 주인이 카드를 다시 댄 뒤 지난 시간 (커넥터 B)

충전 제어기는 `tap_age_b`를 같은 주기에 `own_stop_b`이고 (`release_b`이고 `cut_hold_b`)가 아니면 6001로, 그렇지 않고 `card_tap`이고 `card_id`가 직전 `user_b`와 같으면 0으로, 모두 아니면 직전 `tap_age_b`에 1을 더한 값(최대 6001)으로 해야 한다

- **분류:** 보안 · 필수 · EARS 상시
- **근거:** 주인이 멈춘 뒤 카드를 다시 대고 10분 안에 누른 시작만 받는다.
- **검증:** 시험: saved_ok=1, saved_lamp_b=2, saved_user_b=3으로 전원이 들어온 뒤 1000번째 주기에 card_id=3을 대면 lock_b=0, lamp_b가 4가 아니고, 카드를 떼고 시작을 누르면 lamp_b=4이고 3000번째 주기까지 relay_b=0, 3001번째 주기에 relay_b=1, lock_b=1이다. saved_lamp_b=4이면 카드를 대도 lamp_b=4 그대로이고 시작을 눌러도 같으며 3001번째 주기에 relay_b=1이다. 예약 시간 안에 주인이 카드로 멈춘 뒤 카드를 다시 댄 주기를 0번째로 세어, 6000번째 주기에 시작을 누르면 relay_b=1이고 6001번째이면 relay_b=0이다
- **출처:** REQ-52-A16, REQ-52-A14, REQ-31-A4, REQ-14, REQ-31-A3, REQ-26

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `tap_age_b == (cycle(6001) if own_stop_b and not (release_b and cut_hold_b) else cycle(0) if card_tap and card_id == pre(user_b) else min(pre(tap_age_b) + cycle(1), cycle(6001)))` | 조건부 증명 |

### CHG-173 예약 시각을 기다리던 중인지 저장 (커넥터 B)

충전 제어기는 `sched_ready_b`를 같은 주기의 `session_b`가 `Idle`이고 `plugged_b`이고 `sched_wait_b`이고 `user_b`가 0이 아니면 참으로, 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 예약 시각을 기다리던 차의 예약을 끄면 시작 버튼 없이 바로 충전하게 한다.
- **검증:** 시험: CHG-101의 시험으로 확인한다. 정지를 눌러 건너뛰기로 한 뒤 sched_on_b를 0으로 하면 relay_b=0이다
- **출처:** REQ-14, REQ-19-A12, REQ-19-A13, REQ-28-A4, REQ-25-A8

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(sched_ready_b, session_b == 'Idle' and plugged_b and sched_wait_b and user_b != 0)` | 조건부 증명 |

### CHG-176 고장 표시 (커넥터 B)

충전 제어기는 `fault_b`를, 같은 주기에 `faulted_b`가 아니면 `NoFault`로, `faulted_b`이고 `leak_b`이면 `Leak`으로, `faulted_b`이고 `leak_b`가 아니고 `temp_b_dc`가 900(90.0도)보다 크면 `Overheat`로, `faulted_b`이고 둘 다 아니면 `reset_back_b`일 때 `saved_fault_b`로, `reset_back_b`가 아닐 때 직전 `fault_b`로 해야 한다

- **분류:** 안전 · 필수 · EARS 상시
- **근거:** 누설이나 과열이 생긴 커넥터를 사람이 알아보게 하고, 원인이 없어진 뒤에도 1분 동안, 세 번째 고장이면 리셋할 때까지 표시를 남긴다.
- **검증:** 시험: leak_b=1인 주기에 fault_b=1, temp_b_dc=901인 주기에 fault_b=2, 둘 다이면 1이고, temp_b_dc=900이면 0이다. leak_b가 1이다가 0이 된 주기를 0번째로 세면 599번째 주기까지 fault_b=1이고 600번째 주기에 0이다. 300번째 주기에 leak_b가 한 주기 1이 되면 그 뒤 0이 된 주기부터 다시 600주기를 센다. car_b=0이어도 같다. 커넥터 B의 고장은 fault_a를 바꾸지 않는다
- **출처:** REQ-62, REQ-56, REQ-14, REQ-33, REQ-35, REQ-36, REQ-33-A1, REQ-33-A2, REQ-36-A4, REQ-36-A7

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `((fault_b == 'Leak' if leak_b else (fault_b == 'Overheat' if temp_b_dc > dC(900) else fault_b == (saved_fault_b if reset_back_b else pre(fault_b)))) if faulted_b else fault_b == 'NoFault')` | 조건부 증명 |

### CHG-177 고장이면 바로 끊고 풂 (커넥터 B)

**While** `faulted_b`인 동안, 충전 제어기는 `relay_b`를 거짓으로, `offer_b_da`를 0으로, `lock_b`를 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 누설이나 과열이 있는 커넥터에 전기를 보내지 않고, 차를 바로 뺄 수 있게 한다. 나중에 다른 동작이 바뀌어도 지켜야 하는 한계이다.
- **검증:** 시험: fault_b가 0이 아닌 모든 주기에서 relay_b=0, offer_b_da=0, lock_b=0이다. leak_b=1이나 temp_b_dc=901인 모든 주기에서도 같다
- **출처:** REQ-14, REQ-33, REQ-34, REQ-36, REQ-33-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `faulted_b` | `not relay_b and offer_b_da == dA(0) and not lock_b` | 조건부 증명 |

### CHG-178 고장 원인이 없는 시간 세기 (커넥터 B)

충전 제어기는 `safe_cnt_b`를 같은 주기에 `cause_b`이면 0으로, 아니면 직전 `safe_cnt_b`에 1을 더한 값(최대 601)으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상시
- **근거:** 원인이 없어진 뒤 1분이 지났는지 가려낸다.
- **검증:** 시험: CHG-176의 시험으로 확인한다
- **출처:** REQ-14, REQ-35

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `safe_cnt_b == (cycle(0) if cause_b else min(pre(safe_cnt_b) + cycle(1), cycle(601)))` | 조건부 증명 |

### CHG-179 꽂혀 있는 차에서 고장 난 횟수 세기 (커넥터 B)

충전 제어기는 `fault_cnt_b`를, `reset_back_b`이면 3으로 하고, `reset_back_b`가 아니고 직전 `need_reset_b`가 참이면 같은 주기에 `fault_end_b`일 때 0으로 아닐 때 직전 `fault_cnt_b`로 하고, `reset_back_b`가 아니고 직전 `need_reset_b`가 거짓이면 같은 주기의 `car_b`가 `NoCar`일 때 0으로, `car_b`가 `NoCar`가 아니고 `new_fault_b`일 때 직전 `fault_cnt_b`에 1을 더한 값(최대 3)으로, 둘 다 아닐 때 직전 `fault_cnt_b`로 해야 한다

- **분류:** 안전 · 필수 · EARS 상시
- **근거:** 같은 커넥터에서 고장이 세 번 되풀이되었는지 가려낸다. 차를 꽂은 때부터 뽑을 때까지만 센다.
- **검증:** 시험: CHG-186의 시험으로 확인한다. 같은 차에서 두 번 고장 난 뒤 car_b를 0으로 했다가 2로 하면 그 뒤 세 번째 고장에서 need_reset_b=0이고, 그 차에서 고장이 세 번째가 되어야 1이다. 차를 뽑지 않으면 100000주기가 지나도 다음 고장이 세 번째이다. car_b=0에서는 고장이 몇 번 나도 need_reset_b=0이다
- **출처:** REQ-62-A1, REQ-56, REQ-52-A3, REQ-51-A2, REQ-14, REQ-36, REQ-36-A1, REQ-36-A4, REQ-36-A7

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `fault_cnt_b == (3 if reset_back_b else (0 if fault_end_b else pre(fault_cnt_b)) if pre(need_reset_b) else (0 if car_b == 'NoCar' else (min(pre(fault_cnt_b) + 1, 3) if new_fault_b else pre(fault_cnt_b))))` | 조건부 증명 |

### CHG-186 세 번째 고장부터 리셋을 기다림 (커넥터 B)

충전 제어기는 `need_reset_b`를 같은 주기에 `faulted_b`이고 `fault_cnt_b`가 3 이상이면 참으로, 아니면 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상시
- **근거:** 되풀이되는 고장은 사람이 보기 전에는 다시 전기를 보내지 않는다.
- **검증:** 시험: 리셋을 누르는 시험은 service_key=1에서 한다. car_b=2에서 leak_b를 1로 했다가 0으로 하고 700주기 기다리기를 두 번 한 뒤 다시 1이 된 주기에 fault_b=1, need_reset_b=1이고, leak_b=0으로 100000주기가 지나도 fault_b=1, need_reset_b=1, relay_b=0, lock_b=0이다. leak_b=1에서 reset_btn을 눌렀다 떼도 그대로이고, leak_b=0에서 새로 누른 주기에 fault_b=0, need_reset_b=0이며 끊긴 충전이 있고 여유가 이어지고 있었으면 relay_b=1이다. 그 뒤의 고장은 다시 첫 번째이다. ctrl_init 뒤 첫 주기에 saved_ok=1, saved_need_reset_b=1, saved_fault_b=2, leak_b=0, temp_b_dc=250이면 fault_b=2, need_reset_b=1, relay_b=0, lock_b=0이고, reset_btn을 새로 누를 때까지 그대로이다. saved_ok=0이면 fault_b=0, need_reset_b=0이다
- **출처:** REQ-62, REQ-56, REQ-52-A3, REQ-51-A2, REQ-14, REQ-36, REQ-36-A1, REQ-36-A4, REQ-33-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(need_reset_b, faulted_b and fault_cnt_b >= 3)` | 조건부 증명 |

### CHG-189 고장 때문에 풀린 뒤 아직 다시 충전하지 않았는지 저장 (커넥터 B)

충전 제어기는 `fault_rest_b`를, 같은 주기의 `session_b`가 `Charging`이 아니면서, `auth_keep_b`이고 (직전 `fault_rest_b`가 참이거나 `faulted_b`이면서 직전 `lock_b`가 참임)이거나, `cut_back_b`이고 `faulted_b`이면 참으로, 아니면 거짓으로 해야 한다

- **분류:** 보안 · 필수 · EARS 상시
- **근거:** 충전하다 고장으로 잠금이 풀린 뒤에도, 주인이 카드를 다시 대거나 카드를 댄 채 정지로 그만둔 것을 알아본다.
- **검증:** 시험: CHG-174의 시험으로 확인한다. 고장 표시가 꺼진 뒤 여유가 없어 쉬는 중에, 또는 예약 끝 시각이 지나 요청이 지워진 뒤에 주인 카드를 댄 채 정지를 눌러도 결과가 같다
- **출처:** REQ-56, REQ-34-A2, REQ-14, REQ-34, REQ-35, REQ-34-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(fault_rest_b, session_b != 'Charging' and ((auth_keep_b and (pre(fault_rest_b) or (faulted_b and pre(lock_b)))) or (cut_back_b and faulted_b)))` | 조건부 증명 |

### CHG-191 리셋을 기다리다 시작 시각을 놓친 예약인지 저장 (커넥터 B)

충전 제어기는 `sched_miss_b`를, 같은 주기에 `sched_open_b`이면서, `miss_new_b`이거나, 직전 `sched_miss_b`가 참이고 같은 주기에 `need_reset_b`가 참이거나 `car_b`가 `NoCar`가 아니면 참으로, 아니면 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상시
- **근거:** 리셋을 기다리는 동안 예약 시작 시각이 지나갔으면, 예약 시간 안에 리셋해도 저절로 충전하지 않고 사람이 시작 버튼을 눌러야 한다.
- **검증:** 시험: 리셋을 누르는 시험은 service_key=1에서 한다. sched_on_b=1, sched_start_b_min=1380, sched_end_b_min=420, clock_min=720에서 카드를 대고 시작을 눌러 예약을 건 차가 need_reset_b=1, 원인 없음으로 있다. clock_min이 1380이 된 뒤 1400에서 리셋을 누르면 need_reset_b=0, fault_b=0이고 relay_b=0, lamp_b=1이 419까지 이어진다. 그사이 카드 없이 시작을 누르면 그 주기에 relay_b=1이다. 누르지 않으면 다음 날 1380에 버튼 없이 relay_b=1이다. 1379에서 리셋하면 1380에 버튼 없이 relay_b=1이다
- **출처:** REQ-52-A3, REQ-49-A2, REQ-49, REQ-14, REQ-36-A2, REQ-36-A7, REQ-21

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(sched_miss_b, sched_open_b and (miss_new_b or (pre(sched_miss_b) and (need_reset_b or car_b != 'NoCar'))))` | 조건부 증명 |

### CHG-192 리셋을 기다리다 예약 시작 시각이 지나면 요청을 지움 (커넥터 B)

**When** `plugged_b`인 주기에 `miss_new_b`이면, 충전 제어기는 `session_b`를 `Idle`로 해야 한다

- **분류:** 안전 · 필수 · EARS 이벤트
- **근거:** 예약 시간 안에 리셋해도 남아 있던 요청 때문에 저절로 충전하지 않게 한다.
- **검증:** 시험: sched_on_b=0, clock_min=1350에서 충전하던 차가 need_reset_b=1로 쉬는 중 clock_min이 1390이 되고 sched_on_b=1(1380~420)이 되면 그 주기에 lamp_b=1이고, 원인이 없을 때 리셋해도 relay_b=0이며, 시작을 누르면 카드 없이 relay_b=1이다
- **출처:** REQ-52-A3, REQ-49-A2, REQ-49, REQ-14, REQ-36-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `plugged_b and miss_new_b` | `session_b == 'Idle'` | 조건부 증명 |

### CHG-187 뜨거운지 저장 (커넥터 B)

충전 제어기는 `hot_b`를, 같은 주기의 `temp_b_dc`가 800(80.0도)보다 크면 참으로, 750(75.0도)보다 작으면 거짓으로, 둘 다 아니면 직전 `hot_b`로 해야 한다

- **분류:** 안전 · 필수 · EARS 상시
- **근거:** 80도를 넘으면 전류를 낮추고, 75도 밑으로 식을 때까지 낮춘 채로 둔다.
- **검증:** 시험: CHG-188의 시험으로 확인한다
- **출처:** REQ-14, REQ-37

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(hot_b, temp_b_dc > dC(800) or (pre(hot_b) and temp_b_dc >= dC(750)))` | 조건부 증명 |

### CHG-188 뜨거우면 그 커넥터의 전류만 절반으로 낮춤 (커넥터 B)

충전 제어기는 `heat_lim_b_da`를, 같은 주기에 `car_b`가 `NoCar`이면 320으로, `hot_b`이면 직전 `hot_b`가 참이고 직전 `heat_lim_b_da`가 320보다 작을 때 직전 `heat_lim_b_da`로, 그렇지 않고 직전이나 같은 주기의 `session_b`가 `Charging`일 때 `heat_half_b_da`로, 그 밖에는 320으로 하고, `hot_b`가 아니면 직전과 같은 주기의 `session_b`가 모두 `Charging`일 때 직전 `heat_lim_b_da`에 1(0.1A)을 더한 값(최대 320)으로, 그 밖에는 320으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상시
- **근거:** 90도에 이르러 끊기기 전에 전류를 낮춰 식히면서 충전을 이어 간다. 식으면 되돌린다.
- **검증:** 시험: car_a=0, 케이블 320, home_limit_da=1000, home_load_da=0으로 충전 중(offer_b_da=320) temp_b_dc가 800이면 320 그대로이고, 801이 된 주기에 offer_b_da=160, relay_b=1이다. 750까지 내려가도 160이고, 749가 된 주기에 161, 그때부터 100번째 주기에 260, 160번째 주기에 320이다. 100을 주던 중이면 60, 131을 주던 중이면 65, 40을 주던 중이면 40 그대로이다. 두 대가 200씩 충전 중 temp_b_dc만 801이 되면 그 주기에 offer_b_da=100, offer_a_da=200이다. 충전 전에 801이던 커넥터에서 시작하면 첫 주기에 offer_b_da=160이다
- **출처:** REQ-48-A2, REQ-41, REQ-14, REQ-37, REQ-38, REQ-6, REQ-37-A1, REQ-37-A2, REQ-37-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `heat_lim_b_da == (dA(320) if car_b == 'NoCar' else ((pre(heat_lim_b_da) if pre(hot_b) and pre(heat_lim_b_da) < dA(320) else (heat_half_b_da if pre(session_b) == 'Charging' or session_b == 'Charging' else dA(320))) if hot_b else (min(pre(heat_lim_b_da) + dA(1), dA(320)) if pre(session_b) == 'Charging' and session_b == 'Charging' else dA(320))))` | 조건부 증명 |

### CHG-193 태양광이 모자란 채 6A로 버틴 시간을 모두 합침 (커넥터 B)

충전 제어기는 `solar_low_cnt_b`를 직전 `session_b`가 `Idle`, `Done`, `Waiting` 중 하나이면 0으로, 직전 `session_b`가 `Charging`이고 같은 주기에 `solar_mode_b`이고 `sun_low_b`이면 직전 `solar_low_cnt_b`에 1을 더한 값(최대 6001)으로, 모두 아니면 직전 값으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 구름이 지나가는 동안 끊겼다 붙었다 하지 않게 사 온 전기를 보태 6A로 이어 가되, 충전을 걸어서 끝낼 때까지 모두 합쳐 10분까지만 보탠다.
- **검증:** 시험: car_a=0, solar_on_b=1, solar_spare_da=160으로 충전 중 solar_spare_da를 59로 4000주기, 160으로 1000주기, 다시 59로 2000주기 주어도 relay_b=1이 이어지고, 그다음 주기에도 59이면 relay_b=0이다. 그 뒤 160이 600주기 이어지면 relay_b=1이고, 다시 59가 된 주기에 바로 relay_b=0이다. 정지로 끝내고 새로 시작하면 다시 6000주기까지 버틴다
- **출처:** REQ-49, REQ-40-A1, REQ-42-A4, REQ-43-A2, REQ-42-A1, REQ-43-A1, REQ-43

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `solar_low_cnt_b == (cycle(0) if pre(session_b) in {'Idle', 'Done', 'Waiting'} else min(pre(solar_low_cnt_b) + cycle(1), cycle(6001)) if pre(session_b) == 'Charging' and solar_mode_b and sun_low_b else pre(solar_low_cnt_b))` | 조건부 증명 |

### CHG-195 태양광에서 남는 것보다 더 주지 않음 (커넥터 B)

**While** `relay_b`가 참이고 `solar_mode_b`인 동안, 충전 제어기는 `offer_b_da`를, `solar_enough`이면 `solar_spare_da` 이하로, 아니면 60(6.0A) 이하로 해야 한다

- **분류:** 제약 · 필수 · EARS 상태
- **근거:** 태양광 모드인 차에 산 전기를 쓰지 않는다. 충전하다가 모자라지면 합쳐서 10분까지만 6A로 보탠다. 나중에 전류 계산이 바뀌어도 지켜야 하는 한계이다.
- **검증:** 시험: relay_b=1이고 solar_on_b=1이고 켜 둔 예약의 시간 안이 아닌 모든 주기에서 offer_b_da는 solar_spare_da와 60 중 큰 값 이하이다
- **출처:** REQ-49, REQ-40-A1, REQ-42-A4, REQ-43-A1, REQ-41, REQ-43

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `relay_b and solar_mode_b` | `offer_b_da <= (solar_spare_da if solar_enough else dA(60))` | 조건부 증명 |

### CHG-197 태양광만 기다리다 24시간이 지나면 요청을 지움 (커넥터 B)

**When** `plugged_b`인 주기에 `sun_expire_b`이면, 충전 제어기는 `session_b`를 `Idle`로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 태양광이 모자라 한 번도 충전하지 못하고 기다리기만 한 차가 끝없이 카드를 붙들고 있지 않게 한다.
- **검증:** 시험: car_a=0, solar_on_b=1, solar_spare_da=0, car_b=2, clock_min=720에서 card_id=5를 대고 바로 시작을 누른 뒤 clock_min을 1씩 올려 자정을 넘기면, 다음 날 719까지 user_b=5, lamp_b=4이고 720이 된 주기에 user_b=0, lamp_b=1이다. 그 뒤 solar_spare_da=200이 되어도 relay_b=0이다. 한 번 충전한 뒤 태양광이 모자라 쉬는 차는 24시간이 지나도 lamp_b=4이다
- **출처:** REQ-42-A9, REQ-42-A7, REQ-42-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `plugged_b and sun_expire_b` | `session_b == 'Idle'` | 조건부 증명 |

### CHG-198 지금 카드로 충전한 적이 있는지 저장 (커넥터 B)

충전 제어기는 `ran_b`를 같은 주기에 `session_b`가 `Charging`이거나, `card_back_b`이거나, `auth_keep_b`이고 직전 `ran_b`가 참이면 참으로, 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 한 번도 충전하지 못한 차만 24시간 뒤에 지우기 위해 가려낸다.
- **검증:** 시험: CHG-197의 시험으로 확인한다
- **출처:** REQ-52, REQ-52-A7, REQ-42-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(ran_b, session_b == 'Charging' or card_back_b or (auth_keep_b and pre(ran_b)))` | 조건부 증명 |

### CHG-199 카드를 댄 때부터 지난 시간 세기 (커넥터 B)

충전 제어기는 `day_cnt_b`를 같은 주기에 `auth_keep_b`이면 `day_age_b`로, 아니고 `bind_b`이면 `pend_min_now`로, 둘 다 아니면 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 카드를 댄 때부터 24시간이 지났는지 가려낸다.
- **검증:** 시험: CHG-197의 시험으로 확인한다
- **출처:** REQ-42-A9, REQ-42-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `day_cnt_b == (day_age_b if auth_keep_b else pend_min_now if bind_b else minute(0))` | 조건부 증명 |

### CHG-401 우선 충전 버튼이 눌려 있었는지 저장 (커넥터 B)

충전 제어기는 `prio_seen_b`를 같은 주기에 `prio_btn_b`가 참이면 참으로, 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 우선 충전 버튼을 새로 누른 순간만 누른 것으로 본다.
- **검증:** 시험: CHG-402의 시험으로 확인한다. ctrl_init 직후 첫 주기부터 prio_btn_b=1이면 놓았다가 다시 누르기 전까지 prio_b=0이다
- **출처:** REQ-45

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(prio_seen_b, prio_btn_b)` | 증명됨 |

### CHG-402 우선 충전이 걸리고 풀림 (커넥터 B)

충전 제어기는 `prio_b`를 같은 주기에 `prio_now_b`이고 같은 주기의 `session_b`가 `Waiting`, `Queued`, `Joining`, `Paused`, `Charging` 중 하나이면 참으로, 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 카드를 대고 충전을 걸어 둔 차가 갑자기 급해졌을 때 버튼 한 번으로 우선을 걸고, 다 차면 저절로 풀리게 한다.
- **검증:** 시험: home_limit_da=400, home_load_da=0, 두 케이블 320에서 두 대가 200씩 충전 중 prio_btn_b를 0에서 1로 바꾼 주기에 prio_b=1이고, 버튼을 놓아도, 다시 눌러도 1이다. car_b가 3이 된 주기에 prio_b=0이고, 다시 2가 되어 시작을 눌러도 0이다. car_b가 1이나 0이 된 주기, 주인이 카드를 다시 댄 주기에도 0이다. 카드를 대기 전이나 카드만 대고 시작을 누르기 전, 차가 다 찬 뒤에 누르면 prio_b=0 그대로이다. 충전 중 leak_b가 1이 되었다가 0이 되어 600주기 뒤 다시 충전할 때까지 prio_b=1이다. 세 번째 고장이 난 주기에 prio_b=0, need_reset_b=1이고 리셋해도 0이다. prio_b=1일 때 A의 우선 버튼을 누른 주기에 prio_b=0, prio_a=1이다. sched_on_b=1, sched_start_b_min=1380, sched_end_b_min=420, clock_min=720에서 카드를 대고 시작을 눌러 둔 차에서 우선 버튼을 누르면 그 주기에 prio_b=1, relay_b=1이다. solar_on_b=1, solar_spare_da=0으로 쉬던 차에서 누르면 그 주기에 prio_b=1, relay_b=1이고 offer_b_da는 케이블과 집 여유 중 작은 값이다
- **출처:** REQ-52, REQ-52-A1, REQ-49-A5, REQ-45-A1, REQ-49-A1, REQ-50-A1, REQ-47-A1, REQ-49-A2, REQ-45, REQ-46, REQ-49, REQ-50

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(prio_b, prio_now_b and session_b in {'Waiting', 'Queued', 'Joining', 'Paused', 'Charging'})` | 조건부 증명 |

### CHG-403 우선이 걸렸거나 태양광 모드인 옆 차에 전류를 내줌 (커넥터 B)

충전 제어기는 `yield_cnt_b`를, 같은 주기에 `need_yield_b`이고 `sun_take_a`이고 `enough`이면 100으로, 그렇지 않고 `may_yield_b`이고 `sun_take_a`이고 직전 `session_b`가 `Paused`이면 직전 `yield_cnt_b`에서 1을 뺀 값(0보다 작아지지 않음)으로, 모두 아니면 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 우선이 걸린 차에 두 배를 주면 옆 차가 6A보다 낮게 받게 될 때는, 급한 차가 다 받고 옆 차는 쉰다. 또 집에 남는 전류를 둘에 6A씩 줄 수 없는데 태양광에서 남는 전기가 충분하면, 태양광 모드인 차가 다 받고 보통 차는 쉰다.
- **검증:** 시험: 두 케이블 320, home_limit_da=400, home_load_da=300, solar_on_a=1, solar_spare_da=200(600주기 넘게 이어짐)에서 보통 차 B가 100으로 혼자 충전 중일 때 A의 시작을 누르면, 그 주기부터 relay_b=0, offer_b_da=0, lamp_b=4, relay_a=1, offer_a_da=100이고 이것이 이어진다. A가 먼저 충전 중일 때 B의 시작을 눌러도 relay_b=0, lamp_b=4이고 offer_a_da=100 그대로이다. A의 충전이 끝난 주기에 relay_b=1이다. home_load_da가 100이 된 주기를 1번째로 세면 99번째 주기까지 relay_b=0, 100번째 주기부터 A를 낮추고 110번째 주기에 relay_b=1이다. home_load_da=300으로 쉬던 중 B의 우선 버튼을 누르면 그 주기에 relay_b=1, relay_a=0이고, A의 우선 버튼을 누르면 relay_b=0, offer_a_da=100 그대로이다. 두 대 모두 태양광 모드가 아니고 home_load_da=220(18A 남음)에서 A에 우선이 걸려 있으면 B는 60, A는 120이고, 221이 된 주기에 relay_b=0이고 A는 121부터 179까지 오른다. 다시 220이 되면 100번째 주기에 A를 낮추고 110번째 주기에 relay_b=1이다. cable_a_da=60, home_load_da=240(16A 남음)에서 둘 다 60으로 충전 중 A의 우선 버튼을 누르면 A는 60 그대로이고 B는 61부터 100까지 오른다. home_load_da=280(12A 남음)이면 둘 다 60이고, 281이 된 주기에 relay_b=0이다
- **출처:** REQ-48-A5, REQ-48-A3, REQ-48-A4, REQ-42-A11, REQ-48-A2, REQ-47-A2, REQ-49-A3, REQ-42-A10, REQ-42-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `yield_cnt_b == (cycle(100) if need_yield_b and sun_take_a and enough else max(pre(yield_cnt_b) - cycle(1), cycle(0)) if may_yield_b and sun_take_a and pre(session_b) == 'Paused' else cycle(0))` | 조건부 증명 |

### CHG-404 우선으로 나누는 중인지 저장 (커넥터 B)

충전 제어기는 `prio_lead_b`를 같은 주기에 `split`이고 `prio_b`이고 `prio_room_b`이면 참으로, 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** B에 우선이 걸려 있고 A에도 6A 이상을 줄 수 있을 때만 우선으로 나눈다.
- **검증:** 시험: CHG-206과 CHG-403의 시험으로 확인한다
- **출처:** REQ-48-A5, REQ-47, REQ-47-A2, REQ-48-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(prio_lead_b, split and prio_b and prio_room_b)` | 조건부 증명 |
| C2 | 항상 | `not prio_lead_b or (split and prio_b)` | 조건부 증명 |

### CHG-405 정전 때 충전하거나 기다리던 차의 요청을 되살림 (커넥터 B)

**When** `cut_back_b`이고 `plugged_b`이고 `off_b`가 거짓이면, 충전 제어기는 `session_b`를 `Paused`로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 정전이 지나가도 카드를 다시 대지 않고 하던 충전을 이어, 아침에 차가 차 있게 한다.
- **검증:** 시험: ctrl_init 뒤 첫 주기부터 saved_ok=1, saved_lamp_b=2, saved_user_b=5, outage_min=60, car_b=2, car_a=0, sched_on_b=0, home_limit_da=400, home_load_da=0, cable_b_da=320이면 첫 주기에 user_b=5, lock_b=1, lamp_b=4, relay_b=0이고, 첫 주기를 1번째로 세어 3000번째 주기까지 relay_b=0, 3001번째 주기에 카드와 버튼 없이 relay_b=1, offer_b_da=320, lamp_b=2이다. saved_lamp_b=4이면 첫 주기부터 3000번째 주기까지 lock_b=0이고 3001번째 주기에 lock_b=1인 것 말고는 결과가 모두 같다. saved_ok=0이면 user_b=0이고 카드를 대기 전까지 relay_b=0이다. saved_lamp_b=1이거나, saved_lamp_b=3인데 car_b=2이면 user_b=5이고, 시작을 누르지 않으면 relay_b=0이 이어진다(sched_on_b=0). saved_lamp_b=3, car_b=3이면 user_b=5, lock_b=1, lamp_b=3이고 card_id=5를 새로 댄 주기에 lock_b=0이다. sched_on_b=1, 1380~420, saved_lamp_b=1, outage_min=60이고 clock_min=240에 들어오면 user_b=5, lamp_b=1, lock_b=0, relay_b=0이고, clock_min이 420을 지난 뒤 lamp_b=4가 되어 1380이 된 주기에 카드와 버튼 없이 relay_b=1, lock_b=1이다. 같은 예약에서 saved_lamp_b=1, outage_min=5이고 clock_min=1200에 들어오면 user_b=5, lamp_b=1이고, clock_min이 1380이 되어도 relay_b=0이며, 420이 되면 lamp_b=4가 되고 다시 1380이 된 주기에 카드와 버튼 없이 relay_b=1이다. 첫날 1380이 되기 전에 시작을 누르면 lamp_b=4가 되고 첫날 1380이 된 주기에 relay_b=1이다. outage_min=900이고 clock_min=660에 들어오면(20시에 정전, 다음 날 11시) lamp_b=4이고 1380이 된 주기에 relay_b=1이다. saved_prio_b=1이면 첫 주기부터 prio_b=1이다. sched_on_b=1, 1380~420, saved_need_reset_b=1, saved_lamp_b=4, saved_fault_b=1이고 clock_min=1410에 들어오면, outage_min=1050(정전 시작 360)일 때 리셋을 눌러도 relay_b=0이고, outage_min=10이면 리셋을 누른 뒤 3001번째 주기부터 relay_b=1이다. saved_lamp_b=4, sched_on_b=1, 1380~420이고 clock_min=1350에 들어오면 user_b=5, lamp_b=4, relay_b=0, lock_b=0이 이어지다가 clock_min이 1380이 된 주기에 relay_b=1, lock_b=1이다. clock_min=1378에 들어와 1200주기 뒤에 1380이 되면 3001번째 주기에 relay_b=1이다
- **출처:** REQ-52, REQ-54, REQ-56, REQ-52-A1, REQ-52-A2, REQ-52-A3, REQ-52-A6, REQ-52-A7, REQ-51-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cut_back_b and plugged_b and not off_b` | `session_b == 'Paused'` | 조건부 증명 |

### CHG-406 정전으로 끊긴 충전을 아직 잇지 못했는지 저장 (커넥터 B)

충전 제어기는 `cut_rest_b`를, (`card_back_b`이거나 `cut_hold_b`)이고, 같은 주기의 `session_b`가 `Waiting`, `Queued`, `Joining`, `Paused` 중 하나이거나 (`sched_ready_b`이고 `on_cnt`가 3000보다 작음)이면 참으로, 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 정전으로 끊긴 충전만 전원이 들어온 지 5분 뒤에, 두 대이면 1분 간격으로 잇기 위해 가려낸다.
- **검증:** 시험: CHG-405의 시험에서 home_load_da=380이다가 4000번째 주기에 0이 되면 4099번째 주기에 relay_b=1이다. solar_on_b=1, solar_spare_da=100이면 3001번째 주기에 relay_b=1, offer_b_da=100이고, solar_spare_da=0이면 6001번째 주기에도 relay_b=0, lamp_b=4이다. 두 커넥터 모두 saved_lamp가 2이고 카드 번호가 다르고 두 차가 모두 2이고 예약이 모두 꺼져 있으면 3001번째 주기에 relay_b=1, relay_a=0, lamp_a=4이고 3601번째 주기에 처음 relay_a=1이다. saved_prio_a=1이면 B와 A가 바뀐다. 우선이 없고 두 예약이 모두 켜져 있고 예약 시간 안이면 끝 시각이 먼저 오는 쪽이 3001번째, 다른 쪽이 3601번째이고, A의 예약만 켜져 있으면 A가 3001번째이다. 두 끝 시각이 같으면 B가 3001번째이다
- **출처:** REQ-52-A14, REQ-54, REQ-55, REQ-54-A1, REQ-54-A3, REQ-52-A9, REQ-52-A1, REQ-52-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(cut_rest_b, (card_back_b or cut_hold_b) and (session_b in {'Waiting', 'Queued', 'Joining', 'Paused'} or (sched_ready_b and on_cnt < cycle(3000))))` | 조건부 증명 |

### CHG-407 정전된 시간만큼 예약을 이어 줄 남은 시간 세기 (커넥터 B)

충전 제어기는 `ext_left_b`를, 같은 주기에 `card_back_b`이고 `saved_lamp_b`가 `LampCharging`이나 `LampWaiting`이고 `saved_need_reset_b`가 거짓이고 `cut_open_b`이면 `cut_left_b`로, 아니고 `sched_on_b`가 참이면서 (직전 `session_b`가 `Waiting`, `Queued`, `Joining`, `Paused`, `Charging` 중 하나이거나 직전 `cut_wait_b`가 참)이면 직전 `ext_left_b`에서 `passed_min`을 뺀 값(0보다 작아지지 않음)으로, 모두 아니면 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 정전으로 못 채운 시간만큼 더 충전해, 정전이 없었을 때와 같은 시간을 충전하게 한다.
- **검증:** 시험: sched_on_b=1, sched_start_b_min=1380, sched_end_b_min=420, saved_ok=1, saved_lamp_b=2, saved_user_b=5, outage_min=120이고 전원이 clock_min=240에 들어오면 420을 지나도 relay_b=1이고 clock_min이 539에서 540이 된 주기에 relay_b=0, lamp_b=4이다. outage_min=360이고 clock_min=480(정전 시작 120)에 들어오면 5분 뒤 충전하고 780이 된 주기에 끊는다. 이어 주는 중에 car_b가 3이 되었다가 2가 되면 relay_b=0이다. 이어 주는 동안에는 solar_on_b=1, solar_spare_da=0이어도 충전한다
- **출처:** REQ-52-A14, REQ-53, REQ-53-A1, REQ-53-A2, REQ-52-A9, REQ-52-A1, REQ-52-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `ext_left_b == (cut_left_b if card_back_b and saved_lamp_b in {'LampCharging', 'LampWaiting'} and not saved_need_reset_b and cut_open_b else max(pre(ext_left_b) - passed_min, minute(0)) if sched_on_b and (pre(session_b) in {'Waiting', 'Queued', 'Joining', 'Paused', 'Charging'} or pre(cut_wait_b)) else minute(0))` | 조건부 증명 |

### CHG-408 정전 뒤 10분 안에는 다시 충전 (커넥터 B)

**While** `on_cnt`가 6000(10분)보다 크고, 직전 `session_b`가 `Paused`이면서 직전 `cut_rest_b`가 참이고 직전 `long_rest_b`가 거짓이고, `car_b`가 `Request`이고, `faulted_b`가 아니고, `sun_ready_b`이고, `yield_b`가 아니고 `clear_b`이고, `resume_next_b`가 100 이상이고, `off_b`가 거짓이고 `start_sig_b`가 없는 동안, 충전 제어기는 `session_b`를 `Charging`으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 전기가 들어왔는데 까닭 없이 멈춰 있으면 또 멈춰 있다고 전화가 온다. 나중에 다른 기다림이 생겨도 지켜야 하는 한계이다.
- **검증:** 시험: CHG-405, CHG-406의 시험에서 옆 차, 태양광, 고장이 없고 남는 전류가 6A 이상인 상태가 6001번째 주기 전에 100주기 이어졌으면 6001번째 주기까지 한 번은 relay_b=1이 된다. home_load_da=400이다가 5901번째 주기에 0이 되면 6000번째 주기에 relay_b=1이다
- **출처:** REQ-55, REQ-55-A1, REQ-52-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `on_cnt > cycle(6000) and pre(session_b) == 'Paused' and pre(cut_rest_b) and not pre(long_rest_b) and car_b == 'Request' and not faulted_b and sun_ready_b and not yield_b and clear_b and resume_next_b >= cycle(100) and not off_b and not start_sig_b` | `session_b == 'Charging'` | 조건부 증명 |

### CHG-409 시험 버튼이 눌려 있었는지 저장 (커넥터 B)

충전 제어기는 `test_seen_b`를 같은 주기에 `test_btn_b`가 참이면 참으로, 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 시험 버튼을 새로 누른 순간만 시험 시작으로 본다.
- **검증:** 시험: test_btn_b=1인 채 service_key가 0에서 1이 되면 test_on_b=0이고, 버튼을 놓았다가 다시 누른 주기에 test_on_b=1이다
- **출처:** REQ-59

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(test_seen_b, test_btn_b)` | 증명됨 |

### CHG-410 시험 전류를 내보내고 끝냄 (커넥터 B)

충전 제어기는 `test_on_b`를, 같은 주기에 `test_busy_b`이면서 다음 셋 중 하나이면(직전 `test_left_b`가 1보다 크거나, `stay_a`가 아니거나, 직전 `test_wait_b`가 10 이상) 참으로, 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 설치 기사가 계측기로 재는 2분 동안 시험 전류가 끊기지 않게 하고, 정해진 까닭이 있을 때만 바로 끊는다.
- **검증:** 시험: service_key=1, home_limit_da=400, home_load_da=0, 카드 없음, sched_on_b=1이고 예약 시간 밖이고 car_b가 0, 1, 2, 3인 각각에서 test_btn_b를 누른 주기를 1번째로 세면 1~1200번째 주기에 test_on_b=1, relay_b=1, offer_b_da=60이고 1201번째 주기에 모두 0이다. 도중에 stop_btn_b=1, leak_b=1, temp_b_dc=901, service_key=0, home_load_da=341 중 하나가 되면 그 주기에 모두 0이고, 되돌려도 버튼을 새로 누르기 전에는 0이다. home_load_da=340이면 계속된다. service_key=0이면 눌러도 0이다. 시험 중 meas_b_da가 400이어도 계속된다. 커넥터 A가 200으로 충전 중이면 누른 주기부터 10주기 동안 test_on_b=0이고 11번째 주기에 1이 되어 1200주기 이어진다
- **출처:** REQ-59-A1, REQ-59-A3, REQ-57, REQ-58, REQ-59

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(test_on_b, test_busy_b and (pre(test_left_b) > cycle(1) or not stay_a or pre(test_wait_b) >= cycle(10)))` | 조건부 증명 |

### CHG-411 시험 전에 옆 차의 전류를 낮추고 기다린 시간 세기 (커넥터 B)

충전 제어기는 `test_wait_b`를 같은 주기에 `test_busy_b`이고 `test_on_b`가 거짓이면 직전 `test_wait_b`에 1을 더한 값(최대 10)으로, 아니면 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 옆에서 충전 중인 차의 전류를 먼저 낮춘 뒤 시험 전류를 내보내, 둘을 합친 전류가 집 한도를 넘지 않게 한다.
- **검증:** 시험: home_limit_da=400, home_load_da=0, 두 케이블 320, 커넥터 A가 320으로 충전 중일 때 시험 버튼을 누르면 누른 주기부터 offer_a_da=320(남는 전류 340보다 작음), home_load_da=100이면 240이고, 10주기 동안 relay_b=0, 11번째 주기에 relay_b=1이다
- **출처:** REQ-60, REQ-8

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `test_wait_b == (min(pre(test_wait_b) + cycle(1), cycle(10)) if test_busy_b and not test_on_b else cycle(0))` | 조건부 증명 |

### CHG-412 시험 전류의 2분 세기 (커넥터 B)

충전 제어기는 `test_left_b`를 같은 주기에 `test_on_b`가 거짓이면 0으로, `test_on_b`가 참이고 직전 `test_left_b`가 1보다 크면 직전 `test_left_b`에서 1을 뺀 값으로, `test_on_b`가 참이고 직전 `test_left_b`가 1 이하이면 1200으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 시험 전류를 2분 동안 내보내고 끝낸다.
- **검증:** 시험: CHG-410의 시험으로 확인한다. 600번째 주기에 버튼을 놓았다가 다시 눌러도 1201번째 주기에 test_on_b=0이다
- **출처:** REQ-59

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `test_left_b == (cycle(0) if not test_on_b else pre(test_left_b) - cycle(1) if pre(test_left_b) > cycle(1) else cycle(1200))` | 조건부 증명 |

### CHG-413 넉넉하면 커넥터 B를 시험해도 커넥터 A의 충전을 끊지 않음

**While** `test_busy_b`이고 `home_room_da`가 120(12.0A) 이상이고 `stay_own_a`이고 `yield_a`가 아닌 동안, 충전 제어기는 `session_a`를 `Charging`으로 해야 한다

- **분류:** 신뢰성 · 필수 · EARS 상태
- **근거:** 집에 시험과 충전을 함께 할 전류가 있으면 손님의 충전이 시험 때문에 끊기지 않게 한다. 나중에 시험이나 전류 계산이 바뀌어도 지켜야 하는 한계이다.
- **검증:** 시험: home_limit_da=400, home_load_da=280이고 커넥터 A가 혼자 120으로 충전 중에 B를 시험하면 누른 주기부터 끝까지 relay_a=1, offer_a_da=60이고, 시험이 끝난 주기부터 1씩 올라 120까지 간다
- **출처:** REQ-60, REQ-60-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `test_busy_b and home_room_da >= dA(120) and stay_own_a and not yield_a` | `session_a == 'Charging'` | 조건부 증명 |

### CHG-418 모자라면 커넥터 A를 시험하는 동안 커넥터 B의 충전을 쉼

**While** `test_busy_a`이고 `home_room_da`가 120(12.0A)보다 작고, 직전 `session_b`가 `Charging`이고 `car_b`가 `Request`이고 `off_b`도 `overcut_b`도 아닌 동안, 충전 제어기는 `session_b`를 `Paused`로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 충전기 몫이 시험과 충전을 함께 하기에 모자라면 시험을 먼저 하고, 손님 차는 6.0A보다 낮추지 않고 쉬게 했다가 저절로 잇는다.
- **검증:** 시험: home_limit_da=400이고 커넥터 B가 혼자 충전 중에 home_load_da=300이나 340에서 A의 시험 버튼을 누르면 그 주기에 test_on_a=1, offer_a_da=60, relay_b=0, offer_b_da=0, lamp_b=4, lock_b=1이고, 시험하는 1200주기 내내 그대로이다. 시험이 끝난 첫 주기를 1번째로 세면 101번째 주기까지 버튼과 카드 없이 relay_b=1이 된다. 시험 중 home_load_da가 0이 되면 시험은 계속되고 101주기 안에 relay_b=1이 된다
- **출처:** REQ-60-A1, REQ-60-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `test_busy_a and home_room_da < dA(120) and pre(session_b) == 'Charging' and car_b == 'Request' and not off_b and not overcut_b` | `session_b == 'Paused'` | 조건부 증명 |

### CHG-414 정전 뒤 5분이 지나지 않은 차인지 저장 (커넥터 B)

충전 제어기는 `cut_wait_b`를 같은 주기에 `on_cnt`가 3000 이하이고 `car_b`가 `NoCar`가 아니고 (`cut_rest_b`이거나 직전 `cut_wait_b`가 참)이면 참으로, 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 이어서 하기를 기다리던 사람이 카드를 대고 시작을 다시 눌러도, 전기가 들어온 지 5분이 되기 전에는 충전하지 않고 5분이 되면 충전하게 한다.
- **검증:** 시험: CHG-175의 시험으로 확인한다. 카드로 멈춘 뒤 car_b를 0으로 했다가 2로 하고 카드를 대고 시작을 누르면 3000번째 주기 전에도 relay_b=1이다
- **출처:** REQ-52-A16, REQ-52-A14, REQ-54

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(cut_wait_b, on_cnt <= cycle(3000) and car_b != 'NoCar' and (cut_rest_b or pre(cut_wait_b)))` | 조건부 증명 |

### CHG-417 정전 뒤 다시 시작한 차가 준비 안 됨이면 쉬며 기다림 (커넥터 B)

**While** `cut_again_b`이고 `car_b`가 `NotReady`인 동안, 충전 제어기는 `session_b`를 `Paused`로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 정전 뒤 차가 늦게 깨어나도, 카드를 다시 대고 시작을 누른 사람의 충전이 60초 만에 취소되지 않게 한다.
- **검증:** 시험: saved_ok=1, saved_lamp_b=4, saved_user_b=3, car_b=1로 전원이 들어온 뒤 100번째 주기에 card_id=3을 댔다 떼고 정지를 눌렀다 뗀 다음 시작을 누르면 lamp_b=4이고, 5000번째 주기까지 그대로이다가 car_b가 2가 된 주기에 버튼 없이 relay_b=1이다
- **출처:** REQ-52-A14

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cut_again_b and car_b == 'NotReady'` | `session_b == 'Paused'` | 조건부 증명 |

### CHG-419 시험 중에는 충전 중으로 표시하지 않음 (커넥터 B)

**While** `test_on_b`가 참인 동안, 충전 제어기는 `lamp_b`를 `LampCharging`이 아닌 값으로 두어야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 시험은 표시등을 바꾸지 않는다. 시험 중에 정전됐을 때 기다리던 손님 차를 충전하던 차로 잘못 되살리지 않게 한다.
- **검증:** 시험: car_b=0에서 시험하면 lamp_b=0, car_b=2이고 카드가 없으면 lamp_b=1, 예약 시각을 기다리는 차이면 lamp_b=4이고, 시험 전과 끝난 뒤에도 같다
- **출처:** REQ-59-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `test_on_b` | `lamp_b != 'LampCharging'` | 조건부 증명 |

## 증명된 성질

| ID | 성질 | 식 | 판정 |
|---|---|---|---|
| CHG-P101 | 시험 전류(test_on_b)로 통하는 전기는 빼고 본다. 전기를 요구하는 차가 커넥터 B에 꽂혀 있지 않으면 B에 전기가 통하지 않고 전류를 주겠다고 알리지도 않는다 | `implies(car_b != 'Request', test_on_b or (not relay_b and offer_b_da == dA(0)))` | 증명됨 (1단계 귀납) |
| CHG-P102 | 시험 전류(test_on_b)로 통하는 전기는 빼고 본다. 커넥터 B에서 전기는 직전에 이미 충전 중으로 표시하고 있었거나, 시작 신호를 받아 기다리는 중 표시였거나(예약 시간을 기다리는 표시는 뺀다), 정지가 눌리지 않은 채 시작 버튼이 눌려 있고 직전 주기에는 시작이 눌리지 않았거나 정지가 눌려 있던 때, 예약 시각을 기다리던 차의 예약을 막 껐거나, 걸어 둔 예약의 시각을 기다리던 차에서 우선 충전 버튼을 새로 눌렀거나, 또는 예약이 켜져 있고 지금이 예약 시간 안이고 이번 예약 시간의 자동 시작이 끝나지 않은 때에만 통한다. 전기가 통하거나 시작을 받아 기다리거나 쉬는 동안에는 언제나 카드가 인증되어 있다 | `implies(relay_b and not test_on_b, user_b != 0 and (pre(lamp_b) == 'LampCharging' or (pre(lamp_b) == 'LampWaiting' and pre(session_b) != 'Idle') or (start_btn_b and not stop_btn_b and (not pre(start_btn_b) or pre(stop_btn_b))) or (pre(sched_ready_b) and not sched_on_b) or (prio_btn_b and not pre(prio_btn_b) and pre(sched_ready_b) and pre(booked_b)) or (sched_on_b and ((clock_min >= sched_start_b_min and clock_min < sched_end_b_min) if sched_start_b_min <= sched_end_b_min else (clock_min >= sched_start_b_min or clock_min < sched_end_b_min)) and not sched_spent_b))) and implies(session_b in {'Waiting', 'Queued', 'Joining', 'Paused'}, user_b != 0)` | 증명됨 (2단계 귀납) |
| CHG-P103 | 시험 전류(test_on_b)로 통하는 전기는 빼고 본다. 커넥터 B에서 완료 표시는 차가 다 찬 동안에만, 그리고 그동안 늘 켜져 있고 그동안 전기가 통하지 않는다 | `iff(lamp_b == 'LampDone', car_b == 'Full') and implies(car_b == 'Full', not relay_b or test_on_b)` | 증명됨 (1단계 귀납) |
| CHG-P104 | 커넥터 B에서 정지 버튼이 눌린 주기에, 직전에 전기가 통하지 않았거나 시험 전류가 통하고 있었거나 리더에 B의 주인 카드가 있으면 전기가 통하지 않고 전류를 주겠다고 알리지도 않는다. 그때 예약이 켜져 있고 카드가 인증되어 있고 차가 꽂혀 있고 다 차지 않았으면, 예약 시간 안에서는 이번 예약 시간에, 밖에서는 다가오는 예약 시간에 저절로 시작하지 않기로 한다. 직전에 잠겨 있던 B에 주인 카드를 새로 댄 주기에는 정지 버튼과 관계없이 (시험 전류를 빼면) 전기가 통하지 않고 잠금이 풀린다. 고장 표시가 켜져 있거나 충전하다 고장으로 잠금이 풀린 채 쉬던 B에 주인 카드를 새로 댄 주기에는 (시험 전류를 빼면) 전기가 통하지 않고 충전 요청도 남지 않는다 | `implies(stop_btn_b and (not pre(relay_b) or pre(test_on_b) or card_id == pre(user_b)), not relay_b and offer_b_da == dA(0) and implies(sched_on_b and user_b != 0 and plugged_b, sched_spent_b)) and implies(card_id != 0 and card_id != pre(card_id) and card_id == pre(user_b) and pre(lock_b), (test_on_b or (not relay_b and offer_b_da == dA(0))) and not lock_b) and implies(card_id != 0 and card_id != pre(card_id) and card_id == pre(user_b) and (pre(fault_b) != 'NoFault' or pre(fault_rest_b)) and pre(session_b) == 'Paused', (not relay_b or test_on_b) and session_b in {'Idle', 'Done'})` | 증명됨 (2단계 귀납) |
| CHG-P105 | 시험 전류(test_on_b)로 통하는 전기는 빼고 본다. 커넥터 B에서 직전에 전기가 끊겨 있고 시작 신호를 받아 기다리는 중도 아니었으면(예약 시간만 기다리던 것은 넣는다), 시작 버튼이 눌려 있지 않거나 직전 주기부터 정지 없이 계속 눌려 있기만 한 때에는, 켜 둔 예약의 시간 안이고 직전에 이번 예약 시간의 자동 시작이 끝나지 않았던 때가 아니고 예약 시각을 기다리던 차의 예약을 막 끈 것도, 걸어 둔 예약의 시각을 기다리던 차에서 우선 충전 버튼을 새로 누른 것도 아니면 전기가 통하지 않는다 | `implies((not pre(relay_b) or pre(test_on_b)) and (pre(lamp_b) != 'LampWaiting' or pre(session_b) == 'Idle') and (not start_btn_b or (pre(start_btn_b) and not pre(stop_btn_b))) and not (pre(sched_ready_b) and not sched_on_b) and not (prio_btn_b and not pre(prio_btn_b) and pre(sched_ready_b) and pre(booked_b)) and not (sched_on_b and ((clock_min >= sched_start_b_min and clock_min < sched_end_b_min) if sched_start_b_min <= sched_end_b_min else (clock_min >= sched_start_b_min or clock_min < sched_end_b_min)) and not pre(sched_spent_b)), not relay_b or test_on_b)` | 증명됨 (2단계 귀납) |
| CHG-P106 | 커넥터 B에서 차에 알려 주는 전류는 언제나 케이블이 버티는 값 이하이고, 내준 전류보다 1.0A 넘게 더 쓰는 상태가 50주기를 넘겨 이어진 주기에는 전기가 끊겨 있다 | `offer_b_da <= cable_b_da and implies(over_cnt_b > cycle(50), not relay_b)` | 증명됨 (1단계 귀납) |
| CHG-P107 | 커넥터 B에서 전기가 통하는 동안 알려 주는 전류는 다음 다섯 경우가 아니면 6A 이상이다. 첫째, 커넥터 A도 충전 중이거나 붙기 전 1초를 기다리는 중이고 집 한도(10.0A보다 작게 들어오면 20.0A)에서 마지막 정상값을 뺀 값이 12A보다 작으며, 알려 주는 전류가 그 절반(0.1A 아래 버림) 이상이다. 둘째, 직전에 충전 중인 커넥터가 있었고 그때 내준 전류보다 0.1A 이상 올라가는 중이다. 셋째, A에만 우선이 걸려 있고, 알려 주는 전류가 집 한도에서 마지막 정상값을 뺀 값의 3분의 1(0.1A 아래 버림) 이상이거나 A에 알려 주는 전류의 절반(0.1A 아래 버림) 이상이다. 넷째, 우선이 걸린 커넥터가 있거나 직전에 한쪽에만 있었고, 직전에 B에 내준 전류보다(직전에 한쪽에만 있었으면 A에 내준 전류보다여도 된다) 0.1A 이상 올라가는 중이다. 다섯째, 직전에 A에서 시험 전류가 나갔고 B에 직전에 내준 전류보다 0.1A 이상 올라가는 중이다. 전기가 통하지 않으면 0이다 | `(offer_b_da == dA(0) if not relay_b else (offer_b_da >= dA(60) or (pre(test_on_a) and pre(relay_b) and not pre(test_on_b) and offer_b_da >= pre(offer_b_da) + dA(1)) or (session_a in {'Charging', 'Joining'} and (dA(200) if home_limit_da < dA(100) else home_limit_da) - home_last_da < dA(120) and offer_b_da >= ((dA(200) if home_limit_da < dA(100) else home_limit_da) - home_last_da) // 2) or ((pre(relay_b) or pre(relay_a)) and offer_b_da >= max(pre(offer_b_da), pre(offer_a_da)) + dA(1)) or (not iff(pre(prio_b), pre(prio_a)) and ((pre(relay_b) and offer_b_da >= pre(offer_b_da) + dA(1)) or (pre(relay_a) and offer_b_da >= pre(offer_a_da) + dA(1)))) or ((prio_b or prio_a) and pre(relay_b) and offer_b_da >= pre(offer_b_da) + dA(1)) or (prio_a and not prio_b and session_a in {'Charging', 'Joining'} and (offer_b_da >= ((dA(200) if home_limit_da < dA(100) else home_limit_da) - home_last_da) // 3 or (relay_a and offer_b_da >= offer_a_da // 2)))))` | 증명됨 (2단계 귀납) |
| CHG-P108 | 시험 전류(test_on_b)로 통하는 전기는 빼고 본다. 커넥터 B에서 기다린 시간이 600주기를 넘은 주기에는, 예약이 켜져 있지 않으면 전기가 통하지 않고, 잠겨 있지 않으면 기다리는 중 표시도 아니다 | `implies(wait_cnt_b > cycle(600) and not sched_on_b, (not relay_b or test_on_b) and (lock_b or lamp_b != 'LampWaiting'))` | 증명됨 (1단계 귀납) |
| CHG-P110 | 시험 전류(test_on_b)로 통하는 전기는 빼고 본다. 커넥터 B에 전기가 통하는 동안 B에 알려 주는 전류는 다음 중 하나이다. 한쪽에만 우선이 걸려 나누는 중이고, B에만 걸려 있으면 B에 알려 주는 전류에 집의 다른 전류와 A에 남겨 두는 전류(집에 남는 전류의 3분의 1 이하)를 더한 값이 집 한도 이상이고, A에만 걸려 있으면 B가 집에 남는 전류의 3분의 1 이상이거나 A의 절반(0.1A 아래 버림) 이상이다. B의 케이블이 버티는 값과 같다. A가 함께 전류를 나눠 쓰는 중(충전 중이거나 붙기 전 1초를 기다리는 중)이고 A의 케이블이 버티는 값과 같다. 나눠 쓰는 커넥터 수를 곱하고 집의 다른 전류(마지막 정상값)를 더하면 집 한도(10.0A보다 작게 들어오면 20.0A)와 같거나 그보다 0.1A 작다. 직전에 충전 중인 커넥터가 있었고 그때 내준 전류보다 0.1A 이상 크다(우선이 걸린 커넥터가 있거나 직전에 한쪽에만 있었으면 직전에 B에 내준 전류보다, 직전에 한쪽에만 있었으면 A에 내준 전류보다 커도 된다). B가 뜨거워서 낮춘 상한(320보다 작은 heat_lim_b_da)과 같다. B나 함께 전류를 나눠 쓰는 A의 태양광 모드가 듣고 있고, 태양광에서 남는 전류(둘 다 태양광 모드이면 그 절반, 0.1A 아래 버림)와 6A 중 큰 값과 같다. 커넥터 A를 시험하는 중(시험 전류를 내보내거나 그 전 1초를 기다림)이고, B에 알려 주는 전류에 시험 전류 6A와 집의 다른 전류를 더하면 집 한도 이상이거나, 직전에 A에서 시험 전류가 나갔고 B에 직전에 내준 전류보다 0.1A 이상 올라가는 중이다 | `implies(relay_b and not test_on_b, offer_b_da == cable_b_da or ((test_on_a or test_wait_a > cycle(0)) and offer_b_da >= ((dA(200) if home_limit_da < dA(100) else home_limit_da) - home_last_da) - dA(60)) or (pre(test_on_a) and pre(relay_b) and not pre(test_on_b) and offer_b_da >= pre(offer_b_da) + dA(1)) or (session_a in {'Charging', 'Joining'} and offer_b_da == cable_a_da) or ((2 * offer_b_da if session_a in {'Charging', 'Joining'} else offer_b_da) + home_last_da >= (dA(200) if home_limit_da < dA(100) else home_limit_da) - (dA(1) if session_a in {'Charging', 'Joining'} else dA(0))) or ((pre(relay_b) or pre(relay_a)) and offer_b_da >= max(pre(offer_b_da), pre(offer_a_da)) + dA(1)) or (not iff(pre(prio_b), pre(prio_a)) and ((pre(relay_b) and offer_b_da >= pre(offer_b_da) + dA(1)) or (pre(relay_a) and offer_b_da >= pre(offer_a_da) + dA(1)))) or ((prio_b or prio_a) and pre(relay_b) and offer_b_da >= pre(offer_b_da) + dA(1)) or (session_a in {'Charging', 'Joining'} and ((prio_b and not prio_a and offer_b_da + low_goal_da + home_last_da >= (dA(200) if home_limit_da < dA(100) else home_limit_da)) or (prio_a and not prio_b and (offer_b_da >= ((dA(200) if home_limit_da < dA(100) else home_limit_da) - home_last_da) // 3 or (relay_a and offer_b_da >= offer_a_da // 2))))) or (heat_lim_b_da < dA(320) and offer_b_da == heat_lim_b_da) or ((solar_mode_b or (solar_mode_a and session_a in {'Charging', 'Joining'})) and offer_b_da == max(solar_spare_da // 2 if solar_mode_b and solar_mode_a and session_a in {'Charging', 'Joining'} else solar_spare_da, dA(60))))` | 증명됨 (2단계 귀납) |
| CHG-P111 | 직전에 통하던 전기가 시험 전류였던 때는 뺀다. 커넥터 B에서 직전에 전기가 통했고 차가 계속 요구하고, 정지가 눌리지 않았거나 리더에 B의 주인 카드가 없고, B의 주인 카드를 새로 댄 것이 아니고, 지난 600주기 안에 정상인 집 전류 측정값이 있었고, 한도(10.0A보다 작게 들어오면 20.0A)에서 그 마지막 정상값을 뺀 값이 6A 이상이면, 이번 주기에 B를 우선으로 다루지 않고(prio_now_b가 거짓) 정전된 시간만큼 이어 주는 중(ext_left_b가 0보다 큼)이 아닌 채 예약이 켜져 있는데 예약 시간 밖이거나, A에 우선이 걸려 있고 A가 충전 중이고 한도에서 마지막 정상값을 뺀 값이 18A보다 작고, 거기서 A가 케이블과 온도 때문에 넘지 못하는 전류(own_cap_a_da)를 뺀 값도 6A보다 작거나, 보통 차인 B가 태양광 모드인 A에 양보하는 때(B의 태양광 모드는 듣지 않고, B가 켜 둔 예약의 시간 안도 정전된 시간만큼 이어 주는 중도 아니고, A의 태양광 모드가 듣고 있고 A가 충전 중이고, 한도에서 마지막 정상값을 뺀 값이 12A보다 작고, 태양광에서 남는 전류가 6A 이상인 상태가 600주기 이어졌고, 이번 주기에 B를 우선으로 다루지 않음)이거나, B에 누설이 감지되거나 90.0도를 넘었거나, B의 태양광 모드가 듣고 있고 태양광에서 남는 전류가 6A(직전에 A도 전기가 통했고 태양광 모드가 듣고 있으면 12A)보다 작은데 그렇게 모자란 채 충전한 시간이 합쳐서 6000주기(10분)를 넘었거나, 과전류가 50주기를 넘겼거나 넘긴 것으로 본 때(두 대가 함께 충전 중에 스스로 제 몫을 넘겨 써 집 한도를 넘김)가 아닌 한 전기가 계속 통한다. 커넥터 A를 시험하는 중(시험 전류를 내보내거나 그 전 1초를 기다림)이고 집 한도에서 마지막 정상값을 뺀 값이 12A보다 작은 때도 뺀다 | `implies(pre(relay_b) and not pre(test_on_b) and not ((test_on_a or test_wait_a > cycle(0)) and ((dA(200) if home_limit_da < dA(100) else home_limit_da) - home_last_da) < dA(120)) and car_b == 'Request' and not (stop_btn_b and card_id == pre(user_b)) and not (card_id != 0 and card_id != pre(card_id) and card_id == pre(user_b)) and home_bad_cnt <= cycle(600) and (dA(200) if home_limit_da < dA(100) else home_limit_da) - home_last_da >= dA(60) and over_cnt_b <= cycle(50) and not (solar_mode_b and solar_low_cnt_b > cycle(6000) and solar_spare_da < (dA(120) if solar_mode_a and pre(relay_a) else dA(60))) and not (prio_a and session_a == 'Charging' and (dA(200) if home_limit_da < dA(100) else home_limit_da) - home_last_da < dA(180) and (dA(200) if home_limit_da < dA(100) else home_limit_da) - home_last_da - own_cap_a_da < dA(60)) and not (solar_mode_a and not solar_mode_b and not prio_now_b and not sched_open_b and ext_left_b == minute(0) and session_a == 'Charging' and (dA(200) if home_limit_da < dA(100) else home_limit_da) - home_last_da < dA(120) and sun_cnt >= cycle(600)) and not leak_b and temp_b_dc <= dC(900) and not (sched_on_b and not prio_now_b and ext_left_b == minute(0) and not ((clock_min >= sched_start_b_min and clock_min < sched_end_b_min) if sched_start_b_min <= sched_end_b_min else (clock_min >= sched_start_b_min or clock_min < sched_end_b_min))), relay_b)` | 증명됨 (2단계 귀납) |
| CHG-P112 | B가 시작 신호를 받아 기다리는 중 표시였고(예약 시간을 기다리는 표시는 뺀다) 차가 꽂혀 있고 다 차지 않았고 정지가 눌리지 않았고 B가 잠겨 있거나 고장 뒤에 받아 둔 시작이 남아 있을 때 주인 카드를 새로 댄 것이 아니고 태양광만 기다리다 24시간이 지난 주기(sun_expire_b)가 아니고 우선으로 다루지도 정전된 시간만큼 이어 주지도 않는 채(prio_now_b가 거짓이고 ext_left_b가 0) 켜 둔 예약의 시간 밖인 것이 아니고 리셋을 기다리는 동안 예약 시작 시각이 막 지나간 주기(sched_miss_b가 막 참이 됨)가 아니고 시작 신호가 없고 차를 기다린 시간이 600주기를 넘지 않았으면, 전기가 통하거나 계속 기다리는 중 표시이다. 그 가운데 차가 요구하고, B에 고장 표시가 없고, A에 양보하는 중(yield_b)이 아니고, 쉬는 동안 집 여유가 100주기 이어졌고(resume_cnt_b가 100), 태양광 때문에 더 기다릴 까닭이 없고(sun_ready_b), 가장 최근에 집 사정으로 쉬기 시작한 때부터 3000주기 이상 지났고, 정전으로 끊긴 충전을 잇는 것이면(직전 cut_rest_b가 참) 전원이 들어온 첫 주기에서 3000주기가 지난 주기에는 전기가 통하거나 붙기 전 1초를 기다리는 중이거나, 커넥터 A 때문에 차례를 기다리는 중이다. 붙기 전에 기다린 시간이 10주기가 되고 시험 때문에 막혀 있지 않고(test_shut_b가 거짓) 차가 요구하고 B에 고장 표시가 없고 A에 양보하는 중이 아니고 집에 남는 전류가 6A 이상이고 B의 태양광 모드가 듣고 있으면 태양광 때문에 더 기다릴 까닭도 없고(sun_ready_b) 지난 600주기 안에 정상인 집 전류 측정값이 있었으면 전기가 통한다 | `implies(pre(lamp_b) == 'LampWaiting' and pre(session_b) != 'Idle' and plugged_b and not stop_btn_b and not release_b and not sun_expire_b and not (sched_on_b and not prio_now_b and ext_left_b == minute(0) and not ((clock_min >= sched_start_b_min and clock_min < sched_end_b_min) if sched_start_b_min <= sched_end_b_min else (clock_min >= sched_start_b_min or clock_min < sched_end_b_min))) and not (sched_miss_b and not pre(sched_miss_b)) and not start_sig_b and wait_cnt_b <= cycle(600), (relay_b or lamp_b == 'LampWaiting') and implies(car_b == 'Request' and fault_b == 'NoFault' and not yield_b and resume_cnt_b >= cycle(100) and sun_ready_b and pre(rest_age1_b) + cycle(1) >= cycle(3000) and (not pre(cut_rest_b) or on_cnt > cycle(3000)), relay_b or session_b == 'Joining' or hold_cnt_b > cycle(0)) and implies(car_b == 'Request' and fault_b == 'NoFault' and not yield_b and join_cnt_b >= cycle(10) and not test_shut_b and home_room_da >= dA(60) and sun_ready_b and home_bad_cnt <= cycle(600), relay_b))` | 증명됨 (2단계 귀납) |
| CHG-P114 | B에 전기가 통하는데 A의 차가 충전을 요구하면서 기다리는 중 표시이면 다음 중 하나이다. A에 우선이 걸려 있지 않고, 정전된 시간만큼 이어 줄 시간이 없거나(ext_left_a가 0) 받아 둔 충전 요청이 없고, 켜 둔 예약의 시간 밖이다. 우선이 걸렸거나 태양광 모드인 B에 A가 양보하는 중이다(yield_a). A의 충전이 끝났고 잠긴 채 카드나 시작을 기다린다. A가 정해진 차례(최대 6000주기)를 기다리는 중이다. A가 붙기 전 1초(10주기)를 아직 채우지 않았다. A가 쉬는 중이고 집 여유가 100주기 이어지지 않았거나, 태양광을 아직 기다려야 하거나(sun_ready_a가 거짓), 1시간 안에 세 번째 쉼이라 3000주기를 아직 채우지 않았거나, 정전으로 끊긴 충전을 잇는 것인데 전원이 들어온 첫 주기에서 3000주기가 지나지 않았다. A가 과전류로 끊긴 바로 그 주기이다. A에 고장 표시가 켜져 있다 | `implies(relay_b and car_a == 'Request' and lamp_a == 'LampWaiting', (sched_on_a and not prio_a and (ext_left_a == minute(0) or session_a == 'Idle') and not ((clock_min >= sched_start_a_min and clock_min < sched_end_a_min) if sched_start_a_min <= sched_end_a_min else (clock_min >= sched_start_a_min or clock_min < sched_end_a_min))) or (session_a == 'Idle' and lock_a) or hold_cnt_a > cycle(0) or (session_a == 'Joining' and join_cnt_a < cycle(10)) or (session_a == 'Paused' and (resume_cnt_a < cycle(100) or not sun_ready_a or (pre(long_rest_a) and pre(rest_age1_a) + cycle(1) < cycle(3000)) or ((pre(cut_rest_a) or cut_rest_a) and on_cnt <= cycle(3000)))) or yield_a or over_cnt_a > cycle(50) or fault_a != 'NoFault')` | 증명됨 (1단계 귀납) |
| CHG-P115 | 시험 전류(test_on_b, test_on_a)로 통하는 전기는 빼고 본다. A에 전기가 통하는 중에 B가 새로 붙는 것은 B가 붙기 전에 10주기를 기다린 뒤뿐이고, B가 기다리는 동안 A에 알려 주는 전류와, B가 붙으면 받을 전류(우선으로 나누는 때(prio_split)가 아니면 A와 같은 전류, 그런 때이면 B의 케이블 값과 B의 몫 중 작은 값)와, 집의 다른 전류(마지막 정상값)를 더한 값은 집 한도(10.0A보다 작게 들어오면 20.0A) 이하이다 | `implies(pre(relay_a) and not pre(test_on_a) and relay_a and not test_on_a and not pre(relay_b) and relay_b and not test_on_b, join_cnt_b >= cycle(10)) and implies(session_b == 'Joining' and relay_a, offer_a_da + (offer_a_da if not prio_split else min(cable_b_da, low_share_da if prio_a else home_share_da)) + home_last_da <= (dA(200) if home_limit_da < dA(100) else home_limit_da))` | 증명됨 (2단계 귀납) |
| CHG-P117 | 시험 전류(test_on_b)로 통하는 전기는 빼고 본다. 커넥터 B에 우선이 걸려 있지 않고 정전된 시간만큼 이어 주는 중(ext_left_b가 0보다 큼)도 아니고 예약이 켜져 있고 지금 시각이 예약 시간(시작 시각이 된 분부터 끝 시각이 된 분 바로 앞까지. 끝 시각이 시작 시각보다 작으면 다음 날 끝 시각까지) 밖이면, 우선 충전 버튼 말고는 다른 입력과 관계없이 B에 전기가 통하지 않고 전류를 주겠다고 알리지도 않는다 | `implies(sched_on_b and not prio_b and ext_left_b == minute(0) and not ((clock_min >= sched_start_b_min and clock_min < sched_end_b_min) if sched_start_b_min <= sched_end_b_min else (clock_min >= sched_start_b_min or clock_min < sched_end_b_min)), test_on_b or (not relay_b and offer_b_da == dA(0)))` | 증명됨 (1단계 귀납) |
| CHG-P118 | 커넥터 B의 예약이 켜져 있고 예약 시간 안이고, 차가 요구하고, 정지가 눌리지 않았고, 카드가 인증되어 있고, 이번 예약 시간의 자동 시작이 끝나지 않았으면, 전기가 통하거나 다음 중 하나이다. B에 고장 표시가 켜져 있다. 리셋을 기다리는 동안 이번 예약의 시작 시각이 지나갔다(sched_miss_b). 커넥터 A에 우선이 걸려 전기가 통하는 중이고 B는 양보하고 쉰다(yield_b). 커넥터 A에 전기가 통하는 중이고 B는 붙기 전 1초(10주기)를 아직 채우지 않았다. 커넥터 A가 충전 중이거나 기다리는 중 표시이고 B는 차례(최대 6000주기)를 기다리는 중이다. B가 쉬는 중이고, 집 전류 측정값이 이상하거나, 집에 남는 전류가 6A보다 작거나, 여유가 아직 100주기 이어지지 않았거나, 1시간 안에 세 번째 쉼이라 쉬기 시작한 때부터 3000주기를 아직 채우지 않았거나, 정전으로 끊긴 충전을 잇는 것인데(cut_rest_b) 전원이 들어온 첫 주기에서 3000주기가 지나지 않았다 | `implies(sched_on_b and ((clock_min >= sched_start_b_min and clock_min < sched_end_b_min) if sched_start_b_min <= sched_end_b_min else (clock_min >= sched_start_b_min or clock_min < sched_end_b_min)) and car_b == 'Request' and not stop_btn_b and user_b != 0 and not sched_spent_b, relay_b or fault_b != 'NoFault' or sched_miss_b or (yield_b and prio_a and relay_a) or (session_b == 'Joining' and join_cnt_b < cycle(10) and relay_a) or (session_b in {'Queued', 'Paused'} and hold_cnt_b > cycle(0) and (relay_a or lamp_a == 'LampWaiting')) or (session_b == 'Paused' and (home_load_da < dA(0) or home_load_da > dA(1000) or (dA(200) if home_limit_da < dA(100) else home_limit_da) - home_load_da < dA(60) or resume_cnt_b < cycle(100) or (pre(long_rest_b) and pre(rest_age1_b) + cycle(1) < cycle(3000)) or (cut_rest_b and on_cnt <= cycle(3000)))))` | 증명됨 (1단계 귀납) |
| CHG-P119 | 직전에 통하던 전기가 시험 전류였던 때는 뺀다. 커넥터 B에서 직전에 전기가 통했고 리더에 B의 주인 카드가 없으면, 정지 버튼이 눌렸더라도 다음 가운데 하나가 아닌 한 전기가 계속 통한다. 차가 요구하지 않는다. B에 누설이 감지되거나 90.0도를 넘었다. 이번 주기에 B를 우선으로 다루지도 정전된 시간만큼 이어 주지도 않고(prio_now_b가 거짓이고 ext_left_b가 0) 켜 둔 예약의 시간 밖이다. A에 우선이 걸려 있고 A가 충전 중이고 한도에서 마지막 정상값을 뺀 값이 18A보다 작고, 거기서 A가 케이블과 온도 때문에 넘지 못하는 전류(own_cap_a_da)를 뺀 값도 6A보다 작거나, 보통 차인 B가 태양광 모드인 A에 양보하는 때(B의 태양광 모드는 듣지 않고, B가 켜 둔 예약의 시간 안도 정전된 시간만큼 이어 주는 중도 아니고, A의 태양광 모드가 듣고 있고 A가 충전 중이고, 한도에서 마지막 정상값을 뺀 값이 12A보다 작고, 태양광에서 남는 전류가 6A 이상인 상태가 600주기 이어졌고, 이번 주기에 B를 우선으로 다루지 않음)이다. B의 태양광 모드가 듣고 있고 태양광에서 남는 전류가 6A(직전에 A도 전기가 통했고 태양광 모드가 듣고 있으면 12A)보다 작은데 그렇게 모자란 채 충전한 시간이 합쳐서 6000주기(10분)를 넘었다. 과전류가 50주기를 넘겼거나 넘긴 것으로 보았다. 한도(10.0A보다 작게 들어오면 20.0A)에서 마지막 정상값을 뺀 값이 6A보다 작다. 정상인 집 전류 측정값이 600주기를 넘게 없었다. 커넥터 A를 시험하는 중(시험 전류를 내보내거나 그 전 1초를 기다림)이고 집 한도에서 마지막 정상값을 뺀 값이 12A보다 작다 | `implies(pre(relay_b) and not pre(test_on_b) and card_id != pre(user_b), relay_b or ((test_on_a or test_wait_a > cycle(0)) and ((dA(200) if home_limit_da < dA(100) else home_limit_da) - home_last_da) < dA(120)) or car_b != 'Request' or leak_b or temp_b_dc > dC(900) or (sched_on_b and not prio_now_b and ext_left_b == minute(0) and not ((clock_min >= sched_start_b_min and clock_min < sched_end_b_min) if sched_start_b_min <= sched_end_b_min else (clock_min >= sched_start_b_min or clock_min < sched_end_b_min))) or (solar_mode_b and solar_low_cnt_b > cycle(6000) and solar_spare_da < (dA(120) if solar_mode_a and pre(relay_a) else dA(60))) or (prio_a and session_a == 'Charging' and (dA(200) if home_limit_da < dA(100) else home_limit_da) - home_last_da < dA(180) and (dA(200) if home_limit_da < dA(100) else home_limit_da) - home_last_da - own_cap_a_da < dA(60)) or (solar_mode_a and not solar_mode_b and not prio_now_b and not sched_open_b and ext_left_b == minute(0) and session_a == 'Charging' and (dA(200) if home_limit_da < dA(100) else home_limit_da) - home_last_da < dA(120) and sun_cnt >= cycle(600)) or over_cnt_b > cycle(50) or (dA(200) if home_limit_da < dA(100) else home_limit_da) - home_last_da < dA(60) or home_bad_cnt > cycle(600))` | 증명됨 (2단계 귀납) |
| CHG-P122 | 시험 전류(test_on_b)로 통하는 전기는 빼고 본다. 커넥터 B를 주인이 멈춰 둔 상태이고 직전 session_b가 Idle이나 Done일 때(받아 둔 시작이 없을 때) 전기가 새로 통하는 것은, 그 뒤 주인이 카드를 다시 댄 지 6000주기(10분)를 넘기지 않았거나, 켜 둔 예약의 시간 안이고 직전에 이번 예약 시간의 자동 시작이 끝나지 않았거나, 예약 시각을 기다리던 차의 예약을 막 껐을 때뿐이다 | `implies(pre(self_stop_b) and pre(session_b) in {'Idle', 'Done'} and (not pre(relay_b) or pre(test_on_b)) and relay_b and not test_on_b, tap_age_b <= cycle(6000) or (sched_on_b and ((clock_min >= sched_start_b_min and clock_min < sched_end_b_min) if sched_start_b_min <= sched_end_b_min else (clock_min >= sched_start_b_min or clock_min < sched_end_b_min)) and not pre(sched_spent_b)) or (pre(sched_ready_b) and not sched_on_b))` | 증명됨 (1단계 귀납) |
| CHG-P120 | 시험 전류(test_on_b)로 통하는 전기는 빼고 본다. 커넥터 B에 전기가 통하거나 B가 시작을 받아 기다리거나 쉬는 동안에는 등록된 카드(1~50)가 B에 인증되어 있다. B의 인증이 새로 생기거나 바뀐 주기에는, 그 카드를 지금 막 댔거나 10분(6000주기)이 지나지 않은 동안 받아 두고 있었다. 전원이 들어온 첫 주기에는 정전 직전에 B에 인증되어 있던 카드일 수도 있다. 차가 없으면 인증도 없다 | `implies((relay_b and not test_on_b) or session_b in {'Waiting', 'Queued', 'Joining', 'Paused'}, user_b >= 1 and user_b <= 50) and implies(user_b != 0 and user_b != pre(user_b), (card_id == user_b and card_id != pre(card_seen)) or (pre(pend_card) == user_b and pre(pend_cnt) < cycle(6000)) or (pre(on_cnt) == cycle(0) and saved_ok and user_b == saved_user_b)) and implies(car_b == 'NoCar', user_b == 0)` | 증명됨 (2단계 귀납) |
| CHG-P121 | 시험 전류(test_on_b)로 통하는 전기는 빼고 본다. 커넥터 B에 전기가 통하면 잠겨 있다. 잠겨 있으면 차가 꽂혀 있고 표시등은 충전 중이나 기다리는 중이며, 차가 다 찼을 때만 완료이다. 잠겨 있다가 풀리는 것은 B에 인증된 카드가 리더에 있거나 차가 없거나 B에 고장 표시가 켜졌을 때뿐이다 | `implies(relay_b and not test_on_b, lock_b) and implies(lock_b, car_b != 'NoCar' and (lamp_b in {'LampCharging', 'LampWaiting'} or (lamp_b == 'LampDone' and car_b == 'Full'))) and implies(pre(lock_b) and not lock_b, car_b == 'NoCar' or fault_b != 'NoFault' or (card_id != 0 and card_id == pre(user_b)))` | 증명됨 (1단계 귀납) |
| CHG-P124 | 커넥터 B에 누설이 감지되거나 90.0도를 넘은 주기에는 고장 표시가 켜져 있다. 고장 표시가 켜져 있는 동안에는 언제나 B에 전기가 통하지 않고 전류를 주겠다고 알리지도 않는다. 리셋을 기다리던 중이 아니었으면, 고장 표시는 누설도 없고 90.0도를 넘지도 않은 상태가 600주기(1분)를 넘겨 이어진 뒤에만 꺼진다 | `implies(leak_b or temp_b_dc > dC(900), fault_b != 'NoFault') and implies(fault_b != 'NoFault', not relay_b and offer_b_da == dA(0)) and implies(pre(fault_b) != 'NoFault' and fault_b == 'NoFault' and not pre(need_reset_b), safe_cnt_b > cycle(600))` | 증명됨 (1단계 귀납) |
| CHG-P125 | 커넥터 B에 고장 표시가 켜져 있으면 B는 잠겨 있지 않다 | `implies(fault_b != 'NoFault', not lock_b)` | 증명됨 (1단계 귀납) |
| CHG-P126 | 커넥터 B가 리셋을 기다리는 동안에는 고장 표시가 켜져 있고 전기가 통하지 않는다. 리셋을 기다리는 상태는 정비 열쇠가 돌려져 있으면서 리셋 버튼을 새로 눌렀고(직전 주기에는 눌려 있지 않았음) 누설이 없고 90.0도를 넘지 않은 주기에만 끝난다. 차가 꽂혀 있고, 그 차에서 이미 두 번 고장이 났는데 고장 표시가 새로 켜지면 리셋을 기다린다 | `implies(need_reset_b, fault_b != 'NoFault' and not relay_b) and implies(pre(need_reset_b) and not need_reset_b, service_key and reset_btn and not pre(reset_btn) and not leak_b and temp_b_dc <= dC(900)) and implies(pre(fault_b) == 'NoFault' and fault_b != 'NoFault' and pre(fault_cnt_b) >= 2 and car_b != 'NoCar', need_reset_b)` | 증명됨 (2단계 귀납) |
| CHG-P127 | 직전에 통하던 전기가 시험 전류였던 때는 뺀다. 커넥터 B에 전기가 통하던 중 고장 표시가 켜지면, 차가 요구하고, 정지가 눌리지 않았고, 주인 카드를 새로 댄 것이 아니고, 우선으로 다루지도 정전된 시간만큼 이어 주지도 않는 채(prio_now_b가 거짓이고 ext_left_b가 0) 켜 둔 예약의 시간 밖인 것도, 리셋을 기다리며 예약 시작 시각이 막 지나간 주기(sched_miss_b가 막 참이 됨)도 아니고, 과전류가 50주기를 넘기지 않은 한 충전 요청이 남아 쉬는 중이 된다. 쉬는 중에 고장 표시가 꺼진 주기에는, 차가 요구하고, 정지도 시작도 눌리지 않았고, 주인 카드를 새로 댄 것이 아니고, 우선으로 다루지도 정전된 시간만큼 이어 주지도 않는 채(prio_now_b가 거짓이고 ext_left_b가 0) 켜 둔 예약의 시간 밖인 것이 아니고, 쉬는 동안 집 여유가 100주기 이어졌고, 태양광 때문에 더 기다릴 까닭이 없고(sun_ready_b), A에 양보하는 중(yield_b)이 아니고, 태양광만 기다리다 24시간이 지난 것(sun_expire_b)이 아니고, 1시간 안에 세 번째 쉼이 아니고, 정전으로 끊긴 충전을 잇는 것이면(직전 cut_rest_b가 참) 전원이 들어온 첫 주기에서 3000주기가 지났으면, 전기가 통하거나 붙기 전 1초를 기다리거나 커넥터 A 때문에 차례를 기다린다 | `implies(pre(relay_b) and not pre(test_on_b) and fault_b != 'NoFault' and car_b == 'Request' and not stop_btn_b and not (card_id != 0 and card_id != pre(card_id) and card_id == pre(user_b)) and not (sched_on_b and not prio_now_b and ext_left_b == minute(0) and not ((clock_min >= sched_start_b_min and clock_min < sched_end_b_min) if sched_start_b_min <= sched_end_b_min else (clock_min >= sched_start_b_min or clock_min < sched_end_b_min))) and not (sched_miss_b and not pre(sched_miss_b)) and over_cnt_b <= cycle(50), session_b == 'Paused') and implies(pre(session_b) == 'Paused' and pre(fault_b) != 'NoFault' and fault_b == 'NoFault' and car_b == 'Request' and not stop_btn_b and not start_btn_b and not (card_id != 0 and card_id != pre(card_id) and card_id == pre(user_b)) and not (sched_on_b and not prio_now_b and ext_left_b == minute(0) and not ((clock_min >= sched_start_b_min and clock_min < sched_end_b_min) if sched_start_b_min <= sched_end_b_min else (clock_min >= sched_start_b_min or clock_min < sched_end_b_min))) and resume_cnt_b >= cycle(100) and not yield_b and sun_ready_b and not sun_expire_b and not pre(long_rest_b) and (not pre(cut_rest_b) or on_cnt > cycle(3000)), relay_b or session_b == 'Joining' or hold_cnt_b > cycle(0))` | 증명됨 (2단계 귀납) |
| CHG-P128 | 커넥터 B가 80.0도를 넘는데 전기가 통하면 B에 알려 주는 전류는 16.0A 이하이다. 직전에 전기가 통했고 뜨겁지 않다가 이번 주기에 80.0도를 넘었으면, 전기가 통하는 한 알려 주는 전류는 직전의 절반 이하이거나 6.0A 이하이다. 뜨거운 동안(hot_b) 정해 둔 상한은 16.0A 이하이거나, 아직 정하지 않은 값(32.0A)이면서 (시험 전류를 빼면) 전기가 통하지 않는다 | `implies(temp_b_dc > dC(800) and relay_b, offer_b_da <= dA(160)) and implies(temp_b_dc > dC(800) and pre(relay_b) and not pre(hot_b) and relay_b, 2 * offer_b_da <= pre(offer_b_da) or offer_b_da <= dA(60)) and implies(hot_b, heat_lim_b_da <= dA(160) or (heat_lim_b_da == dA(320) and (not relay_b or test_on_b)))` | 증명됨 (2단계 귀납) |
| CHG-P129 | 커넥터 B가 리셋을 기다리는 동안 켜 둔 예약의 시작 시각이 지나간 뒤, 그 예약 시간이 끝나기 전에 차를 뽑지 않은 채 쉬는 중도 기다리는 중도 아니던 B에 전기가 새로 통하거나 B가 충전을 시작하려고 기다리기 시작하는 것은 정지 없이 시작 버튼이 새로 눌린 주기뿐이다. 단, 정전 뒤 5분을 기다리는 동안에는(직전 cut_wait_b가 참) 직전부터 눌려 있던 시작 버튼이어도 된다(카드를 댄 주기에 함께 누른 시작을 다음 주기에 받는다) | `implies(sched_miss_b and pre(sched_miss_b) and pre(session_b) in {'Idle', 'Done'} and session_b not in {'Idle', 'Done'}, start_btn_b and not stop_btn_b and (not pre(start_btn_b) or pre(stop_btn_b) or pre(cut_wait_b)))` | 증명됨 (2단계 귀납) |
| CHG-P130 | 시험 전류(test_on_b)로 통하는 전기는 빼고 본다. 커넥터 B의 태양광 모드가 켜져 있고 B에 우선이 걸려 있지도 정전된 시간만큼 이어 주는 중(ext_left_b가 0보다 큼)도 아니고 켜 둔 예약의 시간 안이 아닌데 전기가 통하면, B에 알려 주는 전류는 태양광에서 남는 전류 이하이다. 단, 직전에도 전기가 통했고 모자란 채 충전한 시간이 합쳐서 6000주기(10분)를 넘기지 않았으면 6A 이하이다 | `implies(relay_b and not test_on_b and solar_on_b and not prio_b and ext_left_b == minute(0) and not (sched_on_b and ((clock_min >= sched_start_b_min and clock_min < sched_end_b_min) if sched_start_b_min <= sched_end_b_min else (clock_min >= sched_start_b_min or clock_min < sched_end_b_min))), offer_b_da <= solar_spare_da or (pre(relay_b) and solar_low_cnt_b >= cycle(1) and solar_low_cnt_b <= cycle(6000) and offer_b_da <= dA(60)))` | 증명됨 (2단계 귀납) |
| CHG-P131 | 시험 전류(test_on_b)로 통하는 전기는 빼고 본다. 커넥터 B의 태양광 모드가 켜져 있고 B에 우선이 걸려 있지도 정전된 시간만큼 이어 주는 중(ext_left_b가 0보다 큼)도 아니고 켜 둔 예약의 시간 안이 아닐 때 전기가 새로 통하는 것은 태양광에서 남는 전류가 6A 이상인 상태가 600주기(60초) 이상 끊기지 않고 이어진 뒤뿐이다. 새로 시작할 때도 쉬다가 이을 때도 같다 | `implies(solar_on_b and not prio_b and ext_left_b == minute(0) and not (sched_on_b and ((clock_min >= sched_start_b_min and clock_min < sched_end_b_min) if sched_start_b_min <= sched_end_b_min else (clock_min >= sched_start_b_min or clock_min < sched_end_b_min))) and (not pre(relay_b) or pre(test_on_b)) and relay_b and not test_on_b, solar_spare_da >= dA(60) and sun_cnt >= cycle(600))` | 증명됨 (2단계 귀납) |
| CHG-P132 | 시험 전류(test_on_b)로 통하는 전기는 빼고 본다. 커넥터 B의 태양광 모드가 꺼져 있거나 B에 우선이 걸려 있거나 정전된 시간만큼 이어 주는 중(ext_left_b가 0보다 큼)이거나 켜 둔 예약의 시간 안인데 전기가 통하면, B에 알려 주는 전류는 다음 중 하나이다. 케이블 한계(똑같이 나눠 충전하면 두 케이블 중 작은 값)와 B가 쓰기로 한 전류(share_use_b_da)와 뜨거워서 낮춘 상한 가운데 가장 작은 값 이상이다. 직전에 내준 전류보다 0.1A 이상 올라가는 중이다. 태양광 모드가 듣고 있는 A가 충전 중이거나 붙기 전 1초를 기다리는 중이고, 그 상한(태양광에서 남는 전류와 6A 중 큰 값) 이상이거나 직전에 A에 내준 전류보다 0.1A 이상 올라가는 중이다 | `implies(relay_b and not test_on_b and not (solar_on_b and not prio_b and ext_left_b == minute(0) and not (sched_on_b and ((clock_min >= sched_start_b_min and clock_min < sched_end_b_min) if sched_start_b_min <= sched_end_b_min else (clock_min >= sched_start_b_min or clock_min < sched_end_b_min)))), offer_b_da >= min(cable_use_b_da, min(share_use_b_da, heat_lim_b_da)) or (pre(relay_b) and offer_b_da >= pre(offer_b_da) + dA(1)) or (solar_mode_a and session_a in {'Charging', 'Joining'} and offer_b_da >= max(solar_spare_da, dA(60))) or (pre(relay_a) and offer_b_da >= pre(offer_a_da) + dA(1)))` | 증명됨 (2단계 귀납) |
| CHG-P135 | 커넥터 B에서 태양광 모드가 듣고 있고, 태양광이 모자라 지금 인증된 카드로 한 번도 충전하지 못한 채 쉬던 차는, 카드를 댄 지 들어오는 시각(clock_min)으로 24시간이 되면 그 주기에 요청과 그 카드의 인증이 모두 지워진다. 커넥터가 아직 정해지지 않은 카드는 B에 인증된 카드와 다르다 | `implies(sun_expire_b, session_b in {'Idle', 'Done'} and user_b != pre(user_b)) and implies(pend_card != 0, pend_card != user_b)` | 증명됨 (2단계 귀납) |
| CHG-P136 | 커넥터 B에 우선이 걸린 채 시험 전류가 아닌 전기가 통하고 있었으면, 차가 계속 요구하고, 고장 표시가 없고, 정지가 눌리지 않았거나 리더에 B의 주인 카드가 없고, 주인 카드를 새로 댄 것이 아니고, 과전류가 50주기를 넘기지 않았고, 지난 600주기 안에 정상인 집 전류 측정값이 있었고, 집 한도(10.0A보다 작게 들어오면 20.0A)에서 그 값을 뺀 값이 6A 이상이고, A의 우선 버튼을 새로 누르지 않았고, 집에 남는 전류가 12A보다 작은 채 A를 시험하는 중(시험 전류를 내보내거나 그 전 1초를 기다림)이 아닌 한, 시각과 예약 설정과 태양광이 어떻든 전기가 계속 통하고 우선도 그대로이다. 걸어 둔 예약의 시각을 기다리던 차에서 우선 충전 버튼을 새로 누르면, 정전 뒤에 되살린 요청으로 전원이 들어온 지 5분을 기다리는 중이 아니고, 차가 요구하고, 주인이 멈춘 뒤가 아니고, 고장 표시와 정지와 카드가 없고, A의 우선 버튼을 새로 누르지 않았고, 집 전류 측정값이 정상이고 6A 이상 남고 시험 때문에 막혀 있지 않는(test_shut_b가 거짓) 한, 시각과 관계없이 그 주기에 전기가 통하거나 커넥터 A 때문에 잠깐 기다린다 | `implies(pre(relay_b) and not pre(test_on_b) and not ((test_on_a or test_wait_a > cycle(0)) and ((dA(200) if home_limit_da < dA(100) else home_limit_da) - home_last_da) < dA(120)) and pre(prio_b) and car_b == 'Request' and fault_b == 'NoFault' and not (stop_btn_b and card_id == pre(user_b)) and not (card_id != 0 and card_id != pre(card_id) and card_id == pre(user_b)) and over_cnt_b <= cycle(50) and home_bad_cnt <= cycle(600) and (dA(200) if home_limit_da < dA(100) else home_limit_da) - home_last_da >= dA(60) and not (prio_btn_a and not pre(prio_btn_a)), relay_b and prio_b) and implies(prio_btn_b and not pre(prio_btn_b) and pre(sched_ready_b) and pre(booked_b) and not (pre(cut_rest_b) and on_cnt <= cycle(3000)) and not pre(self_stop_b) and not (prio_btn_a and not pre(prio_btn_a)) and car_b == 'Request' and fault_b == 'NoFault' and not stop_btn_b and card_id == 0 and not test_shut_b and home_load_da >= dA(0) and home_load_da <= dA(1000) and (dA(200) if home_limit_da < dA(100) else home_limit_da) - home_load_da >= dA(60), prio_b and (relay_b or session_b in {'Joining', 'Queued'}))` | 증명됨 (2단계 귀납) |
| CHG-P137 | 시험 전류(test_on_b)로 통하는 전기는 빼고 본다. 커넥터 B에만 우선이 걸려 있고 전기가 통하면, B에 알려 주는 전류는 다음 가운데 가장 작은 값 이상이거나 직전보다 0.1A 이상 올라가는 중이다. B의 케이블 값, 뜨거워서 낮춘 상한, 집에 남는 전류(집 한도에서 마지막 정상값을 뺀 값. A가 함께 쓰면 그 3분의 2, A를 시험하는 중이면 거기서 6A를 뺀 값) | `implies(relay_b and not test_on_b and prio_b and not prio_a, offer_b_da >= min(min(cable_b_da, heat_lim_b_da), 2 * ((dA(200) if home_limit_da < dA(100) else home_limit_da) - home_last_da) // 3 if session_a in {'Charging', 'Joining'} else (dA(200) if home_limit_da < dA(100) else home_limit_da) - home_last_da - (dA(60) if (test_on_a or test_wait_a > cycle(0)) else dA(0))) or (pre(relay_b) and offer_b_da >= pre(offer_b_da) + dA(1)))` | 증명됨 (2단계 귀납) |
| CHG-P138 | 시험 전류(test_on_b, test_on_a)로 통하는 전기는 빼고 본다. 두 커넥터에 전기가 통하고 B에만 우선이 걸려 있는데 B가 케이블이 버티는 값을 다 받고 있거나, 직전부터 전기가 통하고 뜨거워서 낮춘 상한만큼 받고 있으면(상한이 직전과 같음), A는 자기 케이블 값과 뜨거워서 낮춘 상한과 (태양광 모드가 듣고 있으면) 태양광에서 남는 전류와 6A 중 큰 값 가운데 가장 작은 값 이상을 받거나, 두 대와 집의 다른 전류를 더하면 집 한도(10.0A보다 작게 들어오면 20.0A)와 같거나, 직전에 A에 내준 전류보다 0.1A 이상 올라가는 중이다 | `implies(relay_b and not test_on_b and relay_a and not test_on_a and prio_b and not prio_a and (offer_b_da == cable_b_da or (pre(relay_b) and offer_b_da == heat_lim_b_da and hot_b and pre(hot_b) and pre(heat_lim_b_da) == heat_lim_b_da)), offer_a_da >= min(min(cable_a_da, heat_lim_a_da), max(solar_spare_da, dA(60)) if solar_mode_a else dA(320)) or offer_b_da + offer_a_da + home_last_da == (dA(200) if home_limit_da < dA(100) else home_limit_da) or (pre(relay_a) and offer_a_da >= pre(offer_a_da) + dA(1)))` | 증명됨 (2단계 귀납) |
| CHG-P139 | 커넥터 B의 차가 다 찼거나 뽑혔거나 B가 리셋을 기다리면 B에는 우선이 걸려 있지 않다. 우선이 걸려 있으면 표시등은 충전 중이나 기다리는 중이다 | `implies(car_b in {'Full', 'NoCar'} or need_reset_b, not prio_b) and implies(prio_b, lamp_b in {'LampCharging', 'LampWaiting'})` | 증명됨 (1단계 귀납) |
| CHG-P140 | 커넥터 B가 A에 양보하는 동안(yield_b) B에는 (시험 전류를 빼면) 전기가 통하지 않고 A에는 전기가 통하며, A에 우선이 걸려 있거나 A의 태양광 모드가 듣고 있고, A에 알려 주는 전류는 6A 이상이거나 직전보다 0.1A 이상 올라가는 중이다 | `implies(yield_b, (not relay_b or test_on_b) and relay_a and (prio_a or solar_mode_a) and (offer_a_da >= dA(60) or offer_a_da >= pre(offer_a_da) + dA(1)))` | 증명됨 (2단계 귀납) |
| CHG-P142 | 정전 직전에 커넥터 B에 카드가 인증되어 있었으면, 전원이 들어온 첫 주기에 차가 꽂혀 있는 한 그 카드의 인증이 살아 있고, 예약이 켜져 있으면 예약도 걸려 있다. 그때 B에 고장 표시가 없으면, 정전 직전에 충전 중이었던 차와 고장 없이 완료였던 차는 잠겨 있고, 기다리는 중이거나 꽂혀 있음이었던 차는 잠겨 있지 않다. 그 가운데 정전 직전에 충전 중이거나 기다리는 중 표시였고 리셋을 기다리던 것이 아니고 다 차지 않았고 정지가 눌리지 않은 차는, 걸려 있던 우선이 그대로이고, 예약이 꺼져 있거나 지금이 예약 시간 안이면 충전 요청이 남아 쉬는 중(session_b가 Paused)이다. 예약의 시작 시각과 끝 시각이 다르면 기다리는 중 표시이다 | `implies(pre(on_cnt) == cycle(0) and saved_ok and saved_user_b != 0 and car_b != 'NoCar', user_b == saved_user_b and implies(sched_on_b, booked_b) and implies(fault_b == 'NoFault', implies(saved_lamp_b == 'LampCharging' or (saved_lamp_b == 'LampDone' and saved_fault_b == 'NoFault'), lock_b) and implies(saved_lamp_b in {'LampWaiting', 'LampPlugged'}, not lock_b) and implies(saved_lamp_b in {'LampCharging', 'LampWaiting'} and not saved_need_reset_b and car_b != 'Full' and not stop_btn_b, implies(saved_prio_b, prio_b) and implies(not sched_on_b or ((clock_min >= sched_start_b_min and clock_min < sched_end_b_min) if sched_start_b_min <= sched_end_b_min else (clock_min >= sched_start_b_min or clock_min < sched_end_b_min)), session_b == 'Paused') and implies(sched_start_b_min != sched_end_b_min, lamp_b == 'LampWaiting'))))` | 증명됨 (1단계 귀납) |
| CHG-P150 | 정전 직전에 커넥터 B가 꽂혀 있음 표시였고 카드가 인증되어 있었고 예약이 켜져 있고, 정전이 시작된 뒤 처음 오는 예약 끝 시각이 되기 전에 전원이 들어왔으면, 전원이 들어온 첫 주기에 충전 요청도 전기도 없고 이번 예약 시간에는 저절로 시작하지 않기로 되어 있다. 그 끝 시각이 지난 뒤에 들어왔으면 더 건너뛰지 않는다(그 주기에 정지가 눌려 있거나 차가 다 찼으면 뺀다) | `implies(pre(on_cnt) == cycle(0) and saved_ok and saved_user_b != 0 and car_b != 'NoCar' and saved_lamp_b == 'LampPlugged' and sched_on_b and outage_min < cut_left_b, sched_spent_b and not relay_b and session_b in {'Idle', 'Done'}) and implies(pre(on_cnt) == cycle(0) and saved_ok and saved_user_b != 0 and car_b != 'NoCar' and saved_lamp_b == 'LampPlugged' and sched_on_b and outage_min >= cut_left_b and not stop_btn_b and car_b != 'Full', not sched_spent_b)` | 증명됨 (1단계 귀납) |
| CHG-P143 | 전원이 들어온 첫 주기에서 6000주기(10분)가 지난 뒤에도 커넥터 B가 정전으로 끊긴 충전을 아직 잇지 못했고 차가 요구하고 있으면 다음 중 하나이다. B에 고장 표시가 켜져 있다. 태양광을 기다린다(sun_ready_b가 거짓). 커넥터 A에 전기가 통하는 중이고, B가 A에 양보하거나(yield_b), 정해진 차례를 기다리거나(hold_cnt_b가 0보다 큼), 붙기 전 1초를 기다린다. 집 전류 측정값이 이상하거나, 집 한도(10.0A보다 작게 들어오면 20.0A)에서 그 값을 뺀 값이 6A보다 작거나, 6A 이상인 상태가 아직 100주기(10초) 이어지지 않았다. 정전으로 끊긴 충전을 잇기 전에는 1시간 안에 세 번째 쉼(long_rest_b)의 5분이 걸려 있지 않다. 정전으로 끊긴 충전을 가지고 있던 차가 뽑히지 않은 채 전원이 들어온 지 5분이 지나지 않은 동안(cut_wait_b)에는 충전 중 상태가 아니다 | `implies(on_cnt > cycle(6000) and cut_rest_b and car_b == 'Request', fault_b != 'NoFault' or not sun_ready_b or (relay_a and (yield_b or hold_cnt_b > cycle(0) or session_b == 'Joining')) or home_load_da < dA(0) or home_load_da > dA(1000) or (dA(200) if home_limit_da < dA(100) else home_limit_da) - home_load_da < dA(60) or resume_cnt_b < cycle(100)) and implies(cut_rest_b, not long_rest_b) and implies(cut_wait_b, session_b != 'Charging')` | 증명됨 (2단계 귀납) |
| CHG-P144 | 정전 직전에 커넥터 B가 리셋을 기다리고 있었으면, 전원이 들어온 첫 주기부터 리셋을 기다리고 고장 표시가 켜져 있고 전기가 통하지 않고 잠겨 있지 않다. 지금 고장 원인이 없으면 고장 표시도 정전 전과 같다 | `implies(pre(on_cnt) == cycle(0) and saved_ok and saved_need_reset_b, need_reset_b and fault_b != 'NoFault' and not relay_b and not lock_b and implies(not leak_b and temp_b_dc <= dC(900), fault_b == saved_fault_b))` | 증명됨 (1단계 귀납) |
| CHG-P145 | 시험 전류(test_on_b)로 통하는 전기는 빼고 본다. 정전으로 끊긴 커넥터 B의 충전(그 뒤 차를 뽑지 않은 채 사람이 멈췄다가 다시 시작한 것도 넣는다)에 전기가 다시 통하는 것은 전원이 들어온 첫 주기에서 3000주기(5분)가 지난 뒤뿐이다. 그 전에는 요청이 쉬거나 차를 기다리는 상태(session_b가 Paused나 Waiting)로 남아 있거나, 예약 시각을 기다린다(session_b가 Idle이고 sched_ready_b가 참) | `implies((pre(cut_rest_b) or pre(cut_wait_b)) and relay_b and not test_on_b, on_cnt > cycle(3000)) and implies(cut_rest_b and on_cnt <= cycle(3000), session_b in {'Paused', 'Waiting'} or (session_b == 'Idle' and sched_ready_b))` | 증명됨 (2단계 귀납) |
| CHG-P146 | 커넥터 B에서 정전 때문에 예약 끝 시각을 넘겨 이어 주는 시간(ext_left_b)이 새로 생기거나 느는 것은, 예약이 켜져 있고 정전 때 충전 중이나 기다리는 중 표시였고 리셋을 기다리지 않던 차에 전원이 들어온 첫 주기뿐이고, 그 시간이 끝나는 시각은 예약 끝 시각에 정전된 시간을 더한 시각이다. 직전에 시험 전류가 아닌 전기가 통했고 예약이 켜져 있으면 지난 시간만큼만 준다(0보다 작아지지 않음) | `implies(ext_left_b > pre(ext_left_b), pre(on_cnt) == cycle(0) and saved_ok and saved_lamp_b in {'LampCharging', 'LampWaiting'} and not saved_need_reset_b and sched_on_b and (clock_min + ext_left_b + minute(11520) - sched_end_b_min - outage_min) % 1440 == minute(0)) and implies(pre(ext_left_b) > minute(0) and pre(relay_b) and not pre(test_on_b) and sched_on_b, ext_left_b == max(pre(ext_left_b) - passed_min, minute(0)))` | 증명됨 (2단계 귀납) |
| CHG-P151 | 커넥터 B에서 시험 전류를 내보내던 중이고 아직 2분을 채우지 않았으면, 정비 열쇠가 돌려져 있고, B의 정지 버튼이 눌리지 않았고, B에 고장 표시가 없고, 지난 600주기 안에 정상인 집 전류 측정값이 있었고, 집 한도(10.0A보다 작게 들어오면 20.0A)에서 그 값을 뺀 값이 6A 이상(A에서도 시험 전류가 나가고 있으면 12A 이상)인 한, 차와 카드와 예약과 태양광과 우선과 계측기가 쓰는 전류가 어떻든 시험 전류가 계속 6.0A로 나간다. 같은 조건에서 시험 버튼을 새로 누르면(전원이 들어온 첫 주기에는 이미 눌려 있던 것으로 본다), 직전에 B가 충전 중이 아니었고 A가 시험 중이 아니면, 그 주기에 시험 전류가 나가거나, 충전 중인 A의 전류를 먼저 낮추느라 10주기까지만 기다린다. 그렇게 기다리는 중에도 같은 조건이면 계속 그렇다 | `implies(service_key and not stop_btn_b and fault_b == 'NoFault' and home_bad_cnt <= cycle(600), implies(pre(test_on_b) and pre(test_left_b) > cycle(1) and ((dA(200) if home_limit_da < dA(100) else home_limit_da) - home_last_da) >= (dA(120) if test_on_a else dA(60)), test_on_b and relay_b and offer_b_da == dA(60)) and implies(((dA(200) if home_limit_da < dA(100) else home_limit_da) - home_last_da) >= dA(60) and not test_on_a and test_wait_a == cycle(0) and ((test_btn_b and not pre(test_seen_b) and pre(session_b) != 'Charging') or (pre(test_wait_b) > cycle(0) and pre(session_b) != 'Charging')), (test_on_b and relay_b and offer_b_da == dA(60)) or (relay_a and test_wait_b > pre(test_wait_b) and test_wait_b <= cycle(10))))` | 증명됨 (2단계 귀납) |
| CHG-P152 | 커넥터 B에 시험 전류가 나가는 동안에는 정비 열쇠가 돌려져 있고, B의 정지 버튼이 눌려 있지 않고, 고장 표시가 없고, 릴레이가 붙어 있고 알려 주는 전류는 6.0A이며, B는 충전 중 상태가 아니다. 시험 전류가 새로 나가는 것은 시험 버튼을 새로 눌렀거나 누른 뒤 옆 차의 전류를 낮추고 기다리던 때뿐이고, 남은 시간은 1200주기(2분)에서 매 주기 1씩 줄어, 다 되면 버튼을 새로 누르지 않는 한 끝난다 | `implies(test_on_b, service_key and not stop_btn_b and fault_b == 'NoFault' and relay_b and offer_b_da == dA(60) and session_b != 'Charging' and test_left_b >= cycle(1) and (test_left_b == pre(test_left_b) - cycle(1) or (test_left_b == cycle(1200) and ((test_btn_b and not pre(test_btn_b)) or pre(test_wait_b) > cycle(0)))))` | 증명됨 (2단계 귀납) |
| CHG-P153 | 정전으로 끊긴 충전을 잇기를 기다리며 쉬는 커넥터 B에서는(직전 cut_rest_b가 참이고 직전 session_b가 Paused), 차가 꽂혀 있고 다 차지 않았고, 정지가 눌리지 않았고, B의 카드를 새로 댄 것이 아니고, 예약 시간 밖이 되어 멈추거나 태양광만 기다리다 24시간이 지났거나 리셋을 기다리며 예약 시작 시각이 막 지나간 것이 아니면, 시작 버튼을 눌러도 충전 요청이 없어지지 않는다. 잠긴 채 그렇게 기다리다가 B의 카드를 새로 대서 멈춰도, 태양광만 기다리다 24시간이 된 주기가 아니면 카드 인증은 남고, 전원이 들어온 지 5분이 되기 전에 시작을 새로 누르면(차가 꽂혀 있고 다 차지 않았고, 앞에 든 멈출 까닭이 없고, 고장도 리더의 카드도 없고, 충전 요청이 없고, 카드를 대거나 인증된 지 10분이 지나지 않았으면) 다시 충전을 기다린다 | `implies(pre(cut_rest_b) and pre(session_b) == 'Paused' and plugged_b and not stop_btn_b and not release_b and not sched_block_b and not sun_expire_b and not miss_new_b, session_b in {'Paused', 'Charging', 'Joining', 'Queued'}) and implies(pre(cut_wait_b) and pre(session_b) == 'Paused' and pre(cut_rest_b) and release_b and plugged_b and card_id == pre(user_b) and not sun_expire_b, tap_age_b == cycle(0) and user_b == pre(user_b)) and implies(pre(session_b) == 'Idle' and pre(tap_age_b) < cycle(6000) and pre(user_b) != 0 and pre(auth_cnt_b) < cycle(6000) and pre(cut_wait_b) and on_cnt <= cycle(3000) and not pre(cut_rest_b) and plugged_b and start_btn_b and not pre(start_btn_b) and not stop_btn_b and not sched_block_b and fault_b == 'NoFault' and card_id == 0 and not miss_new_b and not sun_expire_b, session_b == 'Paused')` | 증명됨 (2단계 귀납) |
| CHG-P156 | 커넥터 A에서 시험 전류가 나가는 중이고 집 한도(10.0A보다 작게 들어오면 20.0A)에서 마지막 정상값을 뺀 값이 12A보다 작으면, 요구하던 차를 충전하던 커넥터 B는 멈출 다른 까닭(off_b)이 없고 과전류가 50주기를 넘기지 않은 한, 전기를 끊고 쉰다. 충전 요청과 카드 인증은 남고, 고장이 없으면 잠금도 그대로이며, 표시등은 기다리는 중이고, 이번 예약 시간의 자동 시작도 새로 끝나지 않는다 | `implies(pre(session_b) == 'Charging' and car_b == 'Request' and test_on_a and ((dA(200) if home_limit_da < dA(100) else home_limit_da) - home_last_da) < dA(120) and not off_b and over_cnt_b <= cycle(50), session_b == 'Paused' and not relay_b and offer_b_da == dA(0) and lamp_b == 'LampWaiting' and implies(pre(user_b) != 0, user_b == pre(user_b)) and implies(pre(lock_b) and fault_b == 'NoFault', lock_b) and implies(not pre(sched_spent_b), not sched_spent_b))` | 증명됨 (1단계 귀납) |

## 상황 예

사람이 보지 않고 자동 보관한 상황 712개는 `situations/CHG-B.yaml`에 있습니다. 결과가 바뀌면 빌드가 알려 줍니다.

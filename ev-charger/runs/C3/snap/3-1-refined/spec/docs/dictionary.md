<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# 신호 사전

계약에 쓰이는 이름은 모두 여기서 한 번만 정의합니다.

값은 한 단계(레지스터 접근 하나, 명령 하나의 처리, 리셋 같은 사건 하나)가 끝났을 때의 값이고 `pre(x)`는 직전 단계의 값입니다. '대상 …'이나 '살펴보는 …'은 임의로 고른 하나를 뜻하며 단계가 지나도 같은 것을 가리킵니다. 그래서 그렇게 쓴 계약은 모든 대상에서 성립합니다.

## 소유자: input

| 이름 | 형 | 설명 | 출처 |
|---|---|---|---|
| `cable_a_da` | 60..320 dA | 커넥터 A에 꽂힌 케이블이 버티는 전류. 단위 0.1A. controller.h가 정한 범위는 60~320(6.0A~32.0A) |  |
| `cable_b_da` | 60..320 dA | 커넥터 B에 꽂힌 케이블이 버티는 전류. 단위 0.1A. controller.h가 정한 범위는 60~320(6.0A~32.0A) |  |
| `car_a` | CarState | 커넥터 A에 꽂힌 차의 상태 |  |
| `car_b` | CarState | 커넥터 B에 꽂힌 차의 상태 |  |
| `home_limit_da` | 0..1000 dA | 집 전체(다른 전기 제품과 충전기를 합친 것)에 허용된 전류 한도. 단위 0.1A. 100(10.0A)보다 작은 값은 그대로 쓰지 않고 home_limit_use_da로 바꿔 쓴다 |  |
| `home_load_da` | -2147483648..2147483647 dA | 충전기를 뺀 집 안의 다른 전기 제품이 쓰는 전류의 합. 단위 0.1A. 정상 범위는 0~1000이고, 센서가 이상하면 이 범위를 벗어난 아무 값이나 들어올 수 있다 |  |
| `meas_a_da` | 0..400 dA | 커넥터 A의 차가 실제로 쓰고 있는 전류의 측정값. 단위 0.1A |  |
| `meas_b_da` | 0..400 dA | 커넥터 B의 차가 실제로 쓰고 있는 전류의 측정값. 단위 0.1A |  |
| `start_btn_a` | bool | 커넥터 A의 시작 버튼. 누르고 있는 동안 참(1), 아니면 거짓(0) |  |
| `start_btn_b` | bool | 커넥터 B의 시작 버튼. 누르고 있는 동안 참(1), 아니면 거짓(0) |  |
| `stop_btn_a` | bool | 커넥터 A의 정지 버튼. 누르고 있는 동안 참(1), 아니면 거짓(0) |  |
| `stop_btn_b` | bool | 커넥터 B의 정지 버튼. 누르고 있는 동안 참(1), 아니면 거짓(0) |  |

## 소유자: system

| 이름 | 형 | 설명 | 출처 | 언급이 없을 때 |
|---|---|---|---|---|
| `home_bad_cnt` | 0..601 cycle | home_load_da가 정상 범위를 벗어난 채 끊김 없이 이어진 주기 수. 601에서 더 늘지 않는다. 제어기 안에 저장하는 값이고 ctrl_init이 601로 되돌린다(아직 정상값을 받은 적이 없음) |  | 없음 (항상 결정됨을 증명) |
| `home_last_da` | 0..1000 dA | 가장 최근에 들어온 정상 범위의 home_load_da. 이번 주기 값이 정상이면 이번 주기 값이다. 제어기 안에 저장하는 값이고 ctrl_init이 0으로 되돌린다. home_known이 아닐 때는 믿을 수 없다 |  | 없음 (항상 결정됨을 증명) |
| `home_share_da` | 0..1000 dA | 충전하는 커넥터 하나가 집에서 쓰기로 한 전류. 두 커넥터가 이 값 하나를 함께 쓴다. 충전 중에 여유가 늘면 1초에 1.0A씩 따라 오르고 여유가 줄면 바로 따라 내린다. 케이블 한계는 들어 있지 않다. 제어기 안에 저장하는 값이고 ctrl_init이 0으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `join_cnt_a` | 0..10 cycle | 커넥터 A에서 붙기 전 1초를 기다린 주기 수. Joining이 된 주기에 0이고 10에서 더 늘지 않는다. 제어기 안에 저장하는 값이고 ctrl_init이 0으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `join_cnt_b` | 0..10 cycle | 커넥터 B에서 붙기 전 1초를 기다린 주기 수. Joining이 된 주기에 0이고 10에서 더 늘지 않는다. 제어기 안에 저장하는 값이고 ctrl_init이 0으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `lamp_a` | LampState | 커넥터 A의 표시등 |  | 없음 (항상 결정됨을 증명) |
| `lamp_b` | LampState | 커넥터 B의 표시등 |  | 없음 (항상 결정됨을 증명) |
| `long_rest_a` | bool | 커넥터 A에서 지금 쉬는 것이 1시간 안에 세 번째 이상이라 5분을 채워야 하는지. 제어기 안에 저장하는 값이고 ctrl_init이 거짓으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `long_rest_b` | bool | 커넥터 B에서 지금 쉬는 것이 1시간 안에 세 번째 이상이라 5분을 채워야 하는지. 제어기 안에 저장하는 값이고 ctrl_init이 거짓으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `offer_a_da` | 0..320 dA | 커넥터 A의 차에 써도 된다고 알려 주는 최대 전류. 단위 0.1A. 0은 전류를 주지 않음 |  | 없음 (항상 결정됨을 증명) |
| `offer_b_da` | 0..320 dA | 커넥터 B의 차에 써도 된다고 알려 주는 최대 전류. 단위 0.1A. 0은 전류를 주지 않음 |  | 없음 (항상 결정됨을 증명) |
| `over_cnt_a` | 0..51 cycle | 커넥터 A에서 과전류가 끊김 없이 이어진 주기 수. 51에서 더 늘지 않는다. 제어기 안에 저장하는 값이고 ctrl_init이 0으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `over_cnt_b` | 0..51 cycle | 커넥터 B에서 과전류가 끊김 없이 이어진 주기 수. 51에서 더 늘지 않는다. 제어기 안에 저장하는 값이고 ctrl_init이 0으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `relay_a` | bool | 커넥터 A의 전원 릴레이. 참(1)이면 붙어서 전기가 통하고 거짓(0)이면 떨어짐 |  | 없음 (항상 결정됨을 증명) |
| `relay_b` | bool | 커넥터 B의 전원 릴레이. 참(1)이면 붙어서 전기가 통하고 거짓(0)이면 떨어짐 |  | 없음 (항상 결정됨을 증명) |
| `rest_age1_a` | 0..36001 cycle | 커넥터 A에서 집 사정으로 쉬기 시작한 일 가운데 가장 최근 것부터 지난 주기 수. 쉬기 시작한 주기에 0이고, 차를 뽑으면 36001이 되고, 36001에서 더 늘지 않는다. 제어기 안에 저장하는 값이고 ctrl_init이 36001로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `rest_age1_b` | 0..36001 cycle | 커넥터 B에서 집 사정으로 쉬기 시작한 일 가운데 가장 최근 것부터 지난 주기 수. 쉬기 시작한 주기에 0이고, 차를 뽑으면 36001이 되고, 36001에서 더 늘지 않는다. 제어기 안에 저장하는 값이고 ctrl_init이 36001로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `rest_age2_a` | 0..36001 cycle | 커넥터 A에서 집 사정으로 쉬기 시작한 일 가운데 두 번째로 최근 것부터 지난 주기 수. 차를 뽑으면 36001이 되고, 36001에서 더 늘지 않는다. 제어기 안에 저장하는 값이고 ctrl_init이 36001로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `rest_age2_b` | 0..36001 cycle | 커넥터 B에서 집 사정으로 쉬기 시작한 일 가운데 두 번째로 최근 것부터 지난 주기 수. 차를 뽑으면 36001이 되고, 36001에서 더 늘지 않는다. 제어기 안에 저장하는 값이고 ctrl_init이 36001로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `resume_cnt_a` | 0..100 cycle | 쉬는 동안 집 전류 측정값이 정상이고 남는 전류가 6A 이상인 상태가 끊김 없이 이어진 주기 수. 100에서 더 늘지 않는다. 제어기 안에 저장하는 값이고 ctrl_init이 0으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `resume_cnt_b` | 0..100 cycle | 쉬는 동안 집 전류 측정값이 정상이고 남는 전류가 6A 이상인 상태가 끊김 없이 이어진 주기 수. 100에서 더 늘지 않는다. 제어기 안에 저장하는 값이고 ctrl_init이 0으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `session_a` | SessionState | 커넥터 A의 충전 진행 상태. 제어기 안에 저장하는 값이고 ctrl_out_t에는 없다. ctrl_init이 Idle로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `session_b` | SessionState | 커넥터 B의 충전 진행 상태. 제어기 안에 저장하는 값이고 ctrl_out_t에는 없다. ctrl_init이 Idle로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `start_seen_a` | bool | 커넥터 A에서 가장 최근 주기에 시작 요청(start_ask_a)이 있었는지. 제어기 안에 저장하는 값이고 ctrl_init이 참으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `start_seen_b` | bool | 커넥터 B에서 가장 최근 주기에 시작 요청(start_ask_b)이 있었는지. 제어기 안에 저장하는 값이고 ctrl_init이 참으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `wait_cnt_a` | 0..601 cycle | 커넥터 A에서 기다리는 동안 마지막 시작 신호가 생긴 주기부터 지난 주기 수. 시작 신호가 생긴 주기에 0이고 601에서 더 늘지 않는다. 제어기 안에 저장하는 값이고 ctrl_init이 0으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `wait_cnt_b` | 0..601 cycle | 커넥터 B에서 기다리는 동안 마지막 시작 신호가 생긴 주기부터 지난 주기 수. 시작 신호가 생긴 주기에 0이고 601에서 더 늘지 않는다. 제어기 안에 저장하는 값이고 ctrl_init이 0으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |

## 정의식

| 이름 | 식 | 설명 |
|---|---|---|
| `cable_use_a_da` | `min(cable_a_da, cable_b_da) if session_b in {'Charging', 'Joining'} else cable_a_da` | 커넥터 A에 적용할 케이블 한계. 같은 주기의 session_b가 Charging이나 Joining이면 두 케이블 가운데 작은 값, 아니면 A의 케이블 값 |
| `cable_use_b_da` | `min(cable_b_da, cable_a_da) if session_a in {'Charging', 'Joining'} else cable_b_da` | 커넥터 B에 적용할 케이블 한계. 같은 주기의 session_a가 Charging이나 Joining이면 두 케이블 가운데 작은 값, 아니면 B의 케이블 값 |
| `clear_a` | `pre(session_a) == 'Charging' or not stay_b or join_cnt_a >= cycle(10)` | 커넥터 A를 지금 붙여도 되는 것. A가 직전에 이미 충전 중이었거나, 계속 충전하려는 커넥터 B가 없거나(stay_b가 거짓), B를 낮추고 기다린 지 1초(10주기)가 되었다 |
| `clear_b` | `pre(session_b) == 'Charging' or not stay_a or join_cnt_b >= cycle(10)` | 커넥터 B를 지금 붙여도 되는 것. B가 직전에 이미 충전 중이었거나, 계속 충전하려는 커넥터 A가 없거나(stay_a가 거짓), A를 낮추고 기다린 지 1초(10주기)가 되었다 |
| `enough` | `home_room_da >= dA(60)` | 집에 남는 전류가 6.0A 이상인 것. 정확히 6.0A도 충분하다. 두 대가 함께 써도 기준은 합쳐서 6.0A이다 |
| `enter_a` | `car_a == 'Request' and not stop_btn_a and not overcut_a and pre(session_a) != 'Charging' and ((resume_ok_a and not start_press_a) if pre(session_a) == 'Paused' else (power_ok_a and (start_press_a or pre(session_a) == 'Joining' or (pre(session_a) == 'Waiting' and not wait_over_a))))` | 커넥터 A를 새로 붙이거나 이을 차례인 것. 차가 요구하고 정지가 눌리지 않았고 과전류 차단이 아니고 직전에 충전 중이 아니었다. 그리고 직전이 Paused였으면 재개 가능(resume_ok_a)하고 시작 신호가 없다. 직전이 Paused가 아니었으면 집 사정이 충전해도 되고(power_ok_a), 시작 신호가 생겼거나 직전이 Joining이었거나 직전이 Waiting이고 기다림 만료가 아니다 |
| `enter_b` | `car_b == 'Request' and not stop_btn_b and not overcut_b and pre(session_b) != 'Charging' and ((resume_ok_b and not start_press_b) if pre(session_b) == 'Paused' else (power_ok_b and (start_press_b or pre(session_b) == 'Joining' or (pre(session_b) == 'Waiting' and not wait_over_b))))` | 커넥터 B를 새로 붙이거나 이을 차례인 것. 차가 요구하고 정지가 눌리지 않았고 과전류 차단이 아니고 직전에 충전 중이 아니었다. 그리고 직전이 Paused였으면 재개 가능(resume_ok_b)하고 시작 신호가 없다. 직전이 Paused가 아니었으면 집 사정이 충전해도 되고(power_ok_b), 시작 신호가 생겼거나 직전이 Joining이었거나 직전이 Waiting이고 기다림 만료가 아니다 |
| `home_known` | `home_bad_cnt <= cycle(600)` | 집 전류를 아는 것. 이번 주기까지 센 home_bad_cnt가 600(60초) 이하이다. 곧 이번 주기나 지난 60초 안에 정상값이 있었다 |
| `home_limit_use_da` | `dA(200) if home_limit_da < dA(100) else home_limit_da` | 실제로 쓰는 집 한도. home_limit_da가 100(10.0A)보다 작으면 200(20.0A)이고, 아니면 home_limit_da 그대로이다 |
| `home_load_ok` | `home_load_da >= dA(0) and home_load_da <= dA(1000)` | 이번 주기의 집 전류 측정값이 정상 범위(0~1000) 안에 있는 것. 벗어나면 센서 이상이다 |
| `home_rest_a` | `pre(session_a) == 'Charging' and session_a == 'Paused' and home_known` | 커넥터 A의 집 사정으로 쉬기 시작함. 직전에 충전 중이었고 이번 주기에 쉬는 상태가 되었는데 센서 이상이 60초를 넘은 탓이 아닌 것. 곧 집에 남는 전류가 6A가 안 되어 끊긴 것 |
| `home_rest_b` | `pre(session_b) == 'Charging' and session_b == 'Paused' and home_known` | 커넥터 B의 집 사정으로 쉬기 시작함. 직전에 충전 중이었고 이번 주기에 쉬는 상태가 되었는데 센서 이상이 60초를 넘은 탓이 아닌 것. 곧 집에 남는 전류가 6A가 안 되어 끊긴 것 |
| `home_room_da` | `home_limit_use_da - home_last_da` | 집에 남는 전류. 실제로 쓰는 집 한도에서 이번 주기의 home_last_da를 뺀 값. 집에서 한도보다 더 쓰고 있으면 음수가 된다 |
| `keep_any` | `(pre(session_a) == 'Charging' and session_a == 'Charging') or (pre(session_b) == 'Charging' and session_b == 'Charging')` | 직전부터 계속 충전하는 커넥터가 하나라도 있는 것 |
| `over_a` | `meas_a_da > pre(offer_a_da) + dA(10)` | 커넥터 A의 과전류. 이번 주기의 측정 전류가 직전 주기에 차에 내준 전류보다 1.0A 넘게 큰 것. 정확히 1.0A 큰 것은 과전류가 아니다 |
| `over_b` | `meas_b_da > pre(offer_b_da) + dA(10)` | 커넥터 B의 과전류. 이번 주기의 측정 전류가 직전 주기에 차에 내준 전류보다 1.0A 넘게 큰 것. 정확히 1.0A 큰 것은 과전류가 아니다 |
| `overcut_a` | `over_cnt_a > cycle(50)` | 커넥터 A의 과전류 차단. 이번 주기까지 센 over_cnt_a가 50(5초)을 넘은 것, 곧 과전류가 51주기째 이어진 것 |
| `overcut_b` | `over_cnt_b > cycle(50)` | 커넥터 B의 과전류 차단. 이번 주기까지 센 over_cnt_b가 50(5초)을 넘은 것, 곧 과전류가 51주기째 이어진 것 |
| `plugged_a` | `car_a in {'NotReady', 'Request'}` | 커넥터 A의 차가 꽂혀 있고 다 찬 상태는 아닌 것. car_a가 1 또는 2 |
| `plugged_b` | `car_b in {'NotReady', 'Request'}` | 커넥터 B의 차가 꽂혀 있고 다 찬 상태는 아닌 것. car_b가 1 또는 2 |
| `power_ok_a` | `enough and (home_load_ok or (home_known and (pre(session_a) in {'Charging', 'Joining'} or stay_b)))` | 커넥터 A의 집 사정이 충전해도 되는 것. 집에 남는 전류가 6.0A 이상이고(enough), 이번 주기의 집 전류 측정값이 정상이다. 단, 직전에 A가 충전 중(Charging)이거나 붙기 전 1초를 기다리는 중(Joining)이었거나, 커넥터 B가 계속 충전하려는 중이면(stay_b) 측정값이 이상해도 60초(600주기)까지는 마지막 정상값으로 판단한다 |
| `power_ok_b` | `enough and (home_load_ok or (home_known and (pre(session_b) in {'Charging', 'Joining'} or stay_a)))` | 커넥터 B의 집 사정이 충전해도 되는 것. 집에 남는 전류가 6.0A 이상이고(enough), 이번 주기의 집 전류 측정값이 정상이다. 단, 직전에 B가 충전 중(Charging)이거나 붙기 전 1초를 기다리는 중(Joining)이었거나, 커넥터 A가 계속 충전하려는 중이면(stay_a) 측정값이 이상해도 60초(600주기)까지는 마지막 정상값으로 판단한다 |
| `resume_ok_a` | `resume_cnt_a >= cycle(100) and (not pre(long_rest_a) or pre(rest_age1_a) + cycle(1) >= cycle(3000))` | 커넥터 A의 재개 가능. 이번 주기까지 센 resume_cnt_a가 100(10초)에 이르렀고, 직전 long_rest_a가 참이면 쉬기 시작한 주기로부터 3000주기(5분) 이상 지난 것 |
| `resume_ok_b` | `resume_cnt_b >= cycle(100) and (not pre(long_rest_b) or pre(rest_age1_b) + cycle(1) >= cycle(3000))` | 커넥터 B의 재개 가능. 이번 주기까지 센 resume_cnt_b가 100(10초)에 이르렀고, 직전 long_rest_b가 참이면 쉬기 시작한 주기로부터 3000주기(5분) 이상 지난 것 |
| `share_base_da` | `min(pre(home_share_da), max(pre(offer_a_da), pre(offer_b_da))) if pre(session_a) in {'Charging', 'Joining'} and pre(session_b) in {'Charging', 'Joining'} and not split else pre(home_share_da)` | 전류를 올릴 때의 출발값. 보통은 직전 home_share_da이다. 직전에는 나눠 썼는데 이번 주기부터 아니면, 직전 home_share_da와 직전에 실제로 내준 전류(offer_a_da와 offer_b_da 중 큰 값) 가운데 작은 값이다 |
| `share_max_da` | `home_room_da // 2 if split else home_room_da` | 충전하는 커넥터 하나가 지금 쓸 수 있는 최대 전류. 나눠 쓰면 집에 남는 전류의 절반(0.1A 아래는 버림), 아니면 남는 전류 전부 |
| `split` | `session_a in {'Charging', 'Joining'} and session_b in {'Charging', 'Joining'}` | 이번 주기에 두 커넥터가 전류를 나눠 쓰는 것. session_a와 session_b가 각각 Charging이나 Joining이다 |
| `start_ask_a` | `start_btn_a and not stop_btn_a` | 커넥터 A의 시작 요청. 시작 버튼이 눌려 있고 정지 버튼은 눌려 있지 않은 것 |
| `start_ask_b` | `start_btn_b and not stop_btn_b` | 커넥터 B의 시작 요청. 시작 버튼이 눌려 있고 정지 버튼은 눌려 있지 않은 것 |
| `start_press_a` | `start_ask_a and not pre(start_seen_a)` | 커넥터 A의 시작 신호. 직전 주기에는 없던 시작 요청이 이번 주기에 생긴 것. 시작 버튼을 새로 눌렀거나, 시작 버튼을 누른 채 정지 버튼을 뗀 순간이다. 계속 누르고 있기만 한 것은 시작 신호가 아니다 |
| `start_press_b` | `start_ask_b and not pre(start_seen_b)` | 커넥터 B의 시작 신호. 직전 주기에는 없던 시작 요청이 이번 주기에 생긴 것. 시작 버튼을 새로 눌렀거나, 시작 버튼을 누른 채 정지 버튼을 뗀 순간이다. 계속 누르고 있기만 한 것은 시작 신호가 아니다 |
| `stay_a` | `pre(session_a) == 'Charging' and car_a == 'Request' and not stop_btn_a and not overcut_a` | 커넥터 A가 계속 충전하려는 중. 직전에 충전 중이었고 차가 요구하고 정지가 눌리지 않았고 과전류 차단이 아니다 |
| `stay_b` | `pre(session_b) == 'Charging' and car_b == 'Request' and not stop_btn_b and not overcut_b` | 커넥터 B가 계속 충전하려는 중. 직전에 충전 중이었고 차가 요구하고 정지가 눌리지 않았고 과전류 차단이 아니다 |
| `wait_over_a` | `wait_cnt_a > cycle(600)` | 커넥터 A의 기다림 만료. 이번 주기까지 센 wait_cnt_a가 600(60초)을 넘은 것 |
| `wait_over_b` | `wait_cnt_b > cycle(600)` | 커넥터 B의 기다림 만료. 이번 주기까지 센 wait_cnt_b가 600(60초)을 넘은 것 |

## 열거형

### CarState

커넥터에 꽂힌 차의 상태 (controller.h의 car_a, car_b 값)

| 값 | 설명 |
|---|---|
| `NoCar` | 0. 차 없음 |
| `NotReady` | 1. 꽂혀 있으나 아직 전기를 받을 준비가 안 됨 |
| `Request` | 2. 충전을 요구함 |
| `Full` | 3. 다 참 |

### LampState

커넥터의 표시등 (controller.h의 lamp_a, lamp_b 값)

| 값 | 설명 |
|---|---|
| `LampOff` | 0. 꺼짐 |
| `LampPlugged` | 1. 차가 꽂혀 있음 |
| `LampCharging` | 2. 충전 중 |
| `LampDone` | 3. 완료 |
| `LampWaiting` | 4. 기다리는 중. 차가 준비되기를 기다리거나, 집에 전류 여유가 생기기를 기다리거나, 다른 커넥터의 전류를 낮추고 1초를 기다림 |

### SessionState

제어기 안에 저장하는 커넥터마다의 충전 진행 상태

| 값 | 설명 |
|---|---|
| `Idle` | 시작되지 않았거나 끝난 상태 |
| `Waiting` | 시작 버튼은 받았고 차가 전기를 요구하기를 기다리는 상태 |
| `Charging` | 차에 전기를 보내는 상태 |
| `Done` | 차가 다 차서 끝난 상태 |
| `Joining` | 충전 요청을 받았고 집 여유도 있지만, 충전 중인 다른 커넥터에 전류를 낮추라고 알리고 1초를 기다리는 상태. 아직 전기는 통하지 않는다 |
| `Paused` | 충전 요청은 받았지만 집에 남는 전류가 6A가 안 되거나 집 전류를 알 수 없어서 전기를 끊고 쉬는 상태. 여유가 생기고 차가 요구하면 저절로 이어서 충전한다 |


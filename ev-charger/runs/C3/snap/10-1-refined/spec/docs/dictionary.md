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
| `card_id` | 0..99 | 충전기에 하나 있는 카드 리더에 지금 대고 있는 카드. 0은 없음, 1~50은 등록된 카드의 번호, 99는 등록되지 않은 카드. 51~98은 들어오지 않는 값이고, 들어오면 등록되지 않은 카드로 다룬다 |  |
| `clock_min` | 0..1439 minute | 현재 시각. 자정부터 지난 분 |  |
| `home_limit_da` | 0..1000 dA | 집 전체(다른 전기 제품과 충전기를 합친 것)에 허용된 전류 한도. 단위 0.1A. 100(10.0A)보다 작은 값은 그대로 쓰지 않고 home_limit_use_da로 바꿔 쓴다 |  |
| `home_load_da` | -2147483648..2147483647 dA | 충전기를 뺀 집 안의 다른 전기 제품이 쓰는 전류의 합. 단위 0.1A. 정상 범위는 0~1000이고, 센서가 이상하면 이 범위를 벗어난 아무 값이나 들어올 수 있다 |  |
| `leak_a` | bool | 커넥터 A의 누설 전류 감지. 감지되면 참(1), 정상이면 거짓(0) |  |
| `leak_b` | bool | 커넥터 B의 누설 전류 감지. 감지되면 참(1), 정상이면 거짓(0) |  |
| `meas_a_da` | 0..400 dA | 커넥터 A의 차가 실제로 쓰고 있는 전류의 측정값. 단위 0.1A |  |
| `meas_b_da` | 0..400 dA | 커넥터 B의 차가 실제로 쓰고 있는 전류의 측정값. 단위 0.1A |  |
| `outage_min` | 0..10000 minute | 전기가 끊겨 있던 시간. 분. saved_ok가 참일 때만 의미가 있다 |  |
| `prio_btn_a` | bool | 커넥터 A의 우선 충전 버튼. 누르고 있는 동안 참(1), 아니면 거짓(0) |  |
| `prio_btn_b` | bool | 커넥터 B의 우선 충전 버튼. 누르고 있는 동안 참(1), 아니면 거짓(0) |  |
| `reset_btn` | bool | 충전기에 하나 있는 고장 리셋 버튼. 정비 모드에서만 듣는다. 누르고 있는 동안 참(1), 아니면 거짓(0) |  |
| `saved_fault_a` | FaultState | 정전 직전 출력 fault_a의 값. saved_ok가 참일 때만 의미가 있다 |  |
| `saved_fault_b` | FaultState | 정전 직전 출력 fault_b의 값. saved_ok가 참일 때만 의미가 있다 |  |
| `saved_lamp_a` | LampState | 정전 직전 출력 lamp_a의 값. saved_ok가 참일 때만 의미가 있다 |  |
| `saved_lamp_b` | LampState | 정전 직전 출력 lamp_b의 값. saved_ok가 참일 때만 의미가 있다 |  |
| `saved_need_reset_a` | bool | 정전 직전 출력 need_reset_a의 값. 참(1)이면 리셋을 기다리고 있었다. saved_ok가 참일 때만 의미가 있다 |  |
| `saved_need_reset_b` | bool | 정전 직전 출력 need_reset_b의 값. 참(1)이면 리셋을 기다리고 있었다. saved_ok가 참일 때만 의미가 있다 |  |
| `saved_ok` | bool | 정전 직전의 기록이 있는지. 참(1)이면 있고, 거짓(0)이면 없다(처음 켰거나 기록이 깨짐). saved_로 시작하는 값과 outage_min은 전원이 켜진 뒤 계속 같은 값으로 들어오고, 제어기는 ctrl_init 뒤 첫 주기(power_back)에만 쓴다 |  |
| `saved_prio_a` | bool | 정전 직전 출력 prio_a의 값. 참(1)이면 우선이 걸려 있었다. saved_ok가 참일 때만 의미가 있다 |  |
| `saved_prio_b` | bool | 정전 직전 출력 prio_b의 값. 참(1)이면 우선이 걸려 있었다. saved_ok가 참일 때만 의미가 있다 |  |
| `saved_user_a` | 0..50 | 정전 직전 출력 user_a의 카드 번호. 0은 없음. saved_ok가 참일 때만 의미가 있다 |  |
| `saved_user_b` | 0..50 | 정전 직전 출력 user_b의 카드 번호. 0은 없음. saved_ok가 참일 때만 의미가 있다 |  |
| `sched_end_a_min` | 0..1439 minute | 커넥터 A의 예약 끝 시각. 자정부터 지난 분. 시작 시각보다 작으면 다음 날의 시각이다 |  |
| `sched_end_b_min` | 0..1439 minute | 커넥터 B의 예약 끝 시각. 자정부터 지난 분. 시작 시각보다 작으면 다음 날의 시각이다 |  |
| `sched_on_a` | bool | 커넥터 A의 예약 설정. 켜짐이면 참(1), 꺼짐이면 거짓(0) |  |
| `sched_on_b` | bool | 커넥터 B의 예약 설정. 켜짐이면 참(1), 꺼짐이면 거짓(0) |  |
| `sched_start_a_min` | 0..1439 minute | 커넥터 A의 예약 시작 시각. 자정부터 지난 분 |  |
| `sched_start_b_min` | 0..1439 minute | 커넥터 B의 예약 시작 시각. 자정부터 지난 분 |  |
| `service_key` | bool | 정비 열쇠. 돌려져 있는 동안 참(1), 아니면 거짓(0) |  |
| `solar_on_a` | bool | 커넥터 A의 태양광 모드 설정. 켜짐이면 참(1), 꺼짐이면 거짓(0) |  |
| `solar_on_b` | bool | 커넥터 B의 태양광 모드 설정. 켜짐이면 참(1), 꺼짐이면 거짓(0) |  |
| `solar_spare_da` | 0..500 dA | 태양광 발전에서 집 안의 다른 전기 제품이 쓰고 남은 전류. 단위 0.1A. 차에 주는 전류는 빼지 않은 값이라, 차를 충전하고 있어도 그 때문에 줄어들지 않는다 |  |
| `start_btn_a` | bool | 커넥터 A의 시작 버튼. 누르고 있는 동안 참(1), 아니면 거짓(0) |  |
| `start_btn_b` | bool | 커넥터 B의 시작 버튼. 누르고 있는 동안 참(1), 아니면 거짓(0) |  |
| `stop_btn_a` | bool | 커넥터 A의 정지 버튼. 누르고 있는 동안 참(1), 아니면 거짓(0) |  |
| `stop_btn_b` | bool | 커넥터 B의 정지 버튼. 누르고 있는 동안 참(1), 아니면 거짓(0) |  |
| `temp_a_dc` | -400..1500 dC | 커넥터 A의 온도. 단위 0.1도. 900은 90.0도이다 |  |
| `temp_b_dc` | -400..1500 dC | 커넥터 B의 온도. 단위 0.1도. 900은 90.0도이다 |  |
| `test_btn_a` | bool | 커넥터 A의 시험 버튼. 누르고 있는 동안 참(1), 아니면 거짓(0) |  |
| `test_btn_b` | bool | 커넥터 B의 시험 버튼. 누르고 있는 동안 참(1), 아니면 거짓(0) |  |

## 소유자: system

| 이름 | 형 | 설명 | 출처 | 언급이 없을 때 |
|---|---|---|---|---|
| `auth_cnt_a` | 0..6001 cycle | 커넥터 A에 인증된 카드가 충전도 예약도 걸리지 않은 채 지난 주기 수. 카드를 댄 주기에 0이다. 제어기 안에 저장하는 값이고 ctrl_init이 0으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `auth_cnt_b` | 0..6001 cycle | 커넥터 B에 인증된 카드가 충전도 예약도 걸리지 않은 채 지난 주기 수. 카드를 댄 주기에 0이다. 제어기 안에 저장하는 값이고 ctrl_init이 0으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `booked_a` | bool | 커넥터 A에 예약용 인증이 있는지. 예약이 켜져 있을 때, 인증된 카드로 시작 버튼을 눌렀거나, 시작을 받아 기다리거나 쉬거나 충전 중이었거나, 잠겨 있었다. 참이면 차를 뽑을 때까지 10분과 관계없이 인증이 남는다. 단, 태양광만 기다리다 24시간이 지나면(sun_expire_a) 지워진다. 제어기 안에 저장하는 값이고 ctrl_init이 거짓으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `booked_b` | bool | 커넥터 B에 예약용 인증이 있는지. 예약이 켜져 있을 때, 인증된 카드로 시작 버튼을 눌렀거나, 시작을 받아 기다리거나 쉬거나 충전 중이었거나, 잠겨 있었다. 참이면 차를 뽑을 때까지 10분과 관계없이 인증이 남는다. 단, 태양광만 기다리다 24시간이 지나면(sun_expire_b) 지워진다. 제어기 안에 저장하는 값이고 ctrl_init이 거짓으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `card_msg` | CardMsg | 카드 리더의 안내 |  | 없음 (항상 결정됨을 증명) |
| `card_seen` | 0..99 | 가장 최근 주기에 리더에 있던 카드. 카드를 새로 댄 순간을 가려낸다. 제어기 안에 저장하는 값이고 ctrl_init이 0으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `clock_seen` | 0..1439 minute | 가장 최근 주기의 clock_min. 한 주기 사이에 지난 분을 셈하려고 둔다. 제어기 안에 저장하는 값이고 ctrl_init이 0으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `cut_rest_a` | bool | 커넥터 A에서 정전 뒤에 카드 인증을 되살린(card_back_a) 차의 충전 요청을 아직 충전으로 잇지 못한 채 가지고 있는지. 예약 시각을 기다리는 차는 전원이 들어온 지 5분이 될 때까지만 참이다. 충전하거나 요청이 끝나면 거짓이 된다. 요청을 멈췄다가 전원이 들어온 지 5분이 되기 전에 차를 뽑지 않고 다시 시작하면(cut_wait_a) 다시 참이 된다. 제어기 안에 저장하는 값이고 ctrl_init이 거짓으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `cut_rest_b` | bool | 커넥터 B에서 정전 뒤에 카드 인증을 되살린(card_back_b) 차의 충전 요청을 아직 충전으로 잇지 못한 채 가지고 있는지. 예약 시각을 기다리는 차는 전원이 들어온 지 5분이 될 때까지만 참이다. 충전하거나 요청이 끝나면 거짓이 된다. 요청을 멈췄다가 전원이 들어온 지 5분이 되기 전에 차를 뽑지 않고 다시 시작하면(cut_wait_b) 다시 참이 된다. 제어기 안에 저장하는 값이고 ctrl_init이 거짓으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `cut_wait_a` | bool | 커넥터 A의 차가 정전으로 끊긴 충전을 가지고 있었고(cut_rest_a가 한 번이라도 참), 그 뒤로 뽑히지 않았고, 전원이 들어온 지 아직 5분이 지나지 않았는지. 사람이 카드나 버튼으로 요청을 멈춰도 5분까지는 참으로 남는다. 제어기 안에 저장하는 값이고 ctrl_init이 거짓으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `cut_wait_b` | bool | 커넥터 B의 차가 정전으로 끊긴 충전을 가지고 있었고(cut_rest_b가 한 번이라도 참), 그 뒤로 뽑히지 않았고, 전원이 들어온 지 아직 5분이 지나지 않았는지. 사람이 카드나 버튼으로 요청을 멈춰도 5분까지는 참으로 남는다. 제어기 안에 저장하는 값이고 ctrl_init이 거짓으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `day_cnt_a` | 0..1440 minute | 커넥터 A에 인증된 카드를 댄 때부터 clock_min으로 지난 분. 충전을 걸어 둔 동안에도 센다. 1440에서 더 늘지 않는다. 제어기 안에 저장하는 값이고 ctrl_init이 0으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `day_cnt_b` | 0..1440 minute | 커넥터 B에 인증된 카드를 댄 때부터 clock_min으로 지난 분. 충전을 걸어 둔 동안에도 센다. 1440에서 더 늘지 않는다. 제어기 안에 저장하는 값이고 ctrl_init이 0으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `ext_left_a` | 0..1440 minute | 커넥터 A에서 정전 때 켜 둔 예약의 시간 안에서 충전하던 중이거나 충전을 기다리던 차를 예약 시간과 관계없이 이어서 충전해도 되는, 남은 시간. 분. 정전 순간에 예약 끝 시각까지 남아 있던 시간에서 시작해 clock_min을 따라 준다. 그래서 0이 되는 시각은 예약 끝 시각에 정전된 시간을 더한 시각이다. 0이면 없다. 제어기 안에 저장하는 값이고 ctrl_init이 0으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `ext_left_b` | 0..1440 minute | 커넥터 B에서 정전 때 켜 둔 예약의 시간 안에서 충전하던 중이거나 충전을 기다리던 차를 예약 시간과 관계없이 이어서 충전해도 되는, 남은 시간. 분. 정전 순간에 예약 끝 시각까지 남아 있던 시간에서 시작해 clock_min을 따라 준다. 그래서 0이 되는 시각은 예약 끝 시각에 정전된 시간을 더한 시각이다. 0이면 없다. 제어기 안에 저장하는 값이고 ctrl_init이 0으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `fault_a` | FaultState | 커넥터 A의 고장 표시. ctrl_init이 NoFault로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `fault_b` | FaultState | 커넥터 B의 고장 표시. ctrl_init이 NoFault로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `fault_cnt_a` | 0..3 | 커넥터 A에 지금 꽂혀 있는 차에서 고장이 새로 생긴 횟수. 차가 없으면 0이고, 리셋으로 고장이 풀려도 0이 된다. 단, 리셋을 기다리는 동안은 차를 뽑아도 그대로이다. 3에서 더 늘지 않는다. 제어기 안에 저장하는 값이고 ctrl_init이 0으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `fault_cnt_b` | 0..3 | 커넥터 B에 지금 꽂혀 있는 차에서 고장이 새로 생긴 횟수. 차가 없으면 0이고, 리셋으로 고장이 풀려도 0이 된다. 단, 리셋을 기다리는 동안은 차를 뽑아도 그대로이다. 3에서 더 늘지 않는다. 제어기 안에 저장하는 값이고 ctrl_init이 0으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `fault_rest_a` | bool | 커넥터 A가 고장 때문에 잠금이 풀린 뒤로, 같은 인증이 남은 채 아직 다시 충전하지 않았는지. 정전 전의 충전 요청을 되살린 주기에 고장이면 그때부터 참이다. 고장 표시가 꺼진 뒤에도 그동안은 참이다. 제어기 안에 저장하는 값이고 ctrl_init이 거짓으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `fault_rest_b` | bool | 커넥터 B가 고장 때문에 잠금이 풀린 뒤로, 같은 인증이 남은 채 아직 다시 충전하지 않았는지. 정전 전의 충전 요청을 되살린 주기에 고장이면 그때부터 참이다. 고장 표시가 꺼진 뒤에도 그동안은 참이다. 제어기 안에 저장하는 값이고 ctrl_init이 거짓으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `follow_a_da` | 0..320 dA | 커넥터 A의 차가 마지막으로 지킨 전류. 줄이라고 알린 전류를 차가 아직 따라오지 않은 동안에는 줄이기 전의 값이 남는다. 단위 0.1A. 제어기 안에 저장하는 값이고 ctrl_init이 0으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `follow_b_da` | 0..320 dA | 커넥터 B의 차가 마지막으로 지킨 전류. 줄이라고 알린 전류를 차가 아직 따라오지 않은 동안에는 줄이기 전의 값이 남는다. 단위 0.1A. 제어기 안에 저장하는 값이고 ctrl_init이 0으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `heat_lim_a_da` | 60..320 dA | 커넥터 A가 뜨거워서 낮춘 전류의 상한. 단위 0.1A. 320이면 뜨거워서 낮추지 않은 것이다. 제어기 안에 저장하는 값이고 ctrl_init이 320으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `heat_lim_b_da` | 60..320 dA | 커넥터 B가 뜨거워서 낮춘 전류의 상한. 단위 0.1A. 320이면 뜨거워서 낮추지 않은 것이다. 제어기 안에 저장하는 값이고 ctrl_init이 320으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `hold_cnt_a` | 0..6000 cycle | 커넥터 A가 다른 커넥터 때문에 붙지 않고 더 기다려야 하는 주기 수. 0이면 기다릴 차례가 없다. 제어기 안에 저장하는 값이고 ctrl_init이 0으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `hold_cnt_b` | 0..6000 cycle | 커넥터 B가 다른 커넥터 때문에 붙지 않고 더 기다려야 하는 주기 수. 0이면 기다릴 차례가 없다. 제어기 안에 저장하는 값이고 ctrl_init이 0으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `home_bad_cnt` | 0..601 cycle | home_load_da가 정상 범위를 벗어난 채 끊김 없이 이어진 주기 수. 601에서 더 늘지 않는다. 제어기 안에 저장하는 값이고 ctrl_init이 601로 되돌린다(아직 정상값을 받은 적이 없음) |  | 없음 (항상 결정됨을 증명) |
| `home_last_da` | 0..1000 dA | 가장 최근에 들어온 정상 범위의 home_load_da. 이번 주기 값이 정상이면 이번 주기 값이다. 제어기 안에 저장하는 값이고 ctrl_init이 0으로 되돌린다. home_known이 아닐 때는 믿을 수 없다 |  | 없음 (항상 결정됨을 증명) |
| `home_share_da` | 0..1000 dA | 충전하는 커넥터 하나가 집에서 쓰기로 한 전류. 보통은 두 커넥터가 이 값 하나를 함께 쓰고, 한쪽에만 우선이 걸려 나눌 때(prio_split)는 우선이 걸린 쪽의 몫이다. 충전 중에 여유가 늘면 1초에 1.0A씩 따라 오르고 여유가 줄거나 옆 커넥터를 시험하면 바로 따라 내린다. 케이블 한계는 들어 있지 않다. 제어기 안에 저장하는 값이고 ctrl_init이 0으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `hot_a` | bool | 커넥터 A가 뜨거워 전류를 낮춰야 하는지. 80.0도를 넘으면 참이 되고 75.0도보다 낮아지면 거짓이 된다. 제어기 안에 저장하는 값이고 ctrl_init이 참으로 되돌린다. 그래서 75.0도보다 낮으면 첫 주기에 거짓이 되고, 75.0도 이상이면 식을 때까지 참이다 |  | 없음 (항상 결정됨을 증명) |
| `hot_b` | bool | 커넥터 B가 뜨거워 전류를 낮춰야 하는지. 80.0도를 넘으면 참이 되고 75.0도보다 낮아지면 거짓이 된다. 제어기 안에 저장하는 값이고 ctrl_init이 참으로 되돌린다. 그래서 75.0도보다 낮으면 첫 주기에 거짓이 되고, 75.0도 이상이면 식을 때까지 참이다 |  | 없음 (항상 결정됨을 증명) |
| `join_cnt_a` | 0..10 cycle | 커넥터 A에서 붙기 전 1초를 기다린 주기 수. Joining이 된 주기에 0이고 10에서 더 늘지 않는다. 제어기 안에 저장하는 값이고 ctrl_init이 0으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `join_cnt_b` | 0..10 cycle | 커넥터 B에서 붙기 전 1초를 기다린 주기 수. Joining이 된 주기에 0이고 10에서 더 늘지 않는다. 제어기 안에 저장하는 값이고 ctrl_init이 0으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `lamp_a` | LampState | 커넥터 A의 표시등 |  | 없음 (항상 결정됨을 증명) |
| `lamp_b` | LampState | 커넥터 B의 표시등 |  | 없음 (항상 결정됨을 증명) |
| `lock_a` | bool | 커넥터 A의 잠금 장치. 참(1)이면 잠겨서 차에서 뺄 수 없고 거짓(0)이면 풀림. ctrl_init이 거짓으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `lock_b` | bool | 커넥터 B의 잠금 장치. 참(1)이면 잠겨서 차에서 뺄 수 없고 거짓(0)이면 풀림. ctrl_init이 거짓으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `long_rest_a` | bool | 커넥터 A에서 지금 쉬는 것이 1시간 안에 세 번째 이상이라 5분을 채워야 하는지. 제어기 안에 저장하는 값이고 ctrl_init이 거짓으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `long_rest_b` | bool | 커넥터 B에서 지금 쉬는 것이 1시간 안에 세 번째 이상이라 5분을 채워야 하는지. 제어기 안에 저장하는 값이고 ctrl_init이 거짓으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `low_share_da` | 0..1000 dA | 두 커넥터가 전류를 나눠 쓰는데 한쪽에만 우선이 걸려 있을 때(prio_split), 우선이 걸리지 않은 커넥터가 쓰기로 한 전류. 그때 우선이 걸린 커넥터의 몫은 home_share_da이다. 케이블 한계는 들어 있지 않고 태양광 한계는 들어 있다. prio_split이 아니면 0이다. 제어기 안에 저장하는 값이고 ctrl_init이 0으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `msg_cnt` | 0..30 cycle | 카드를 마지막으로 새로 댄 주기부터 지난 주기 수. 30에서 더 늘지 않는다. 제어기 안에 저장하는 값이고 ctrl_init이 30으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `need_reset_a` | bool | 커넥터 A가 고장을 세 번 되풀이해 사람의 리셋을 기다리는 상태인지. 참(1)이면 기다림. ctrl_init이 거짓으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `need_reset_b` | bool | 커넥터 B가 고장을 세 번 되풀이해 사람의 리셋을 기다리는 상태인지. 참(1)이면 기다림. ctrl_init이 거짓으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `offer_a_da` | 0..320 dA | 커넥터 A의 차에(시험 중에는 계측기에) 써도 된다고 알려 주는 최대 전류. 단위 0.1A. 0은 전류를 주지 않음 |  | 없음 (항상 결정됨을 증명) |
| `offer_b_da` | 0..320 dA | 커넥터 B의 차에(시험 중에는 계측기에) 써도 된다고 알려 주는 최대 전류. 단위 0.1A. 0은 전류를 주지 않음 |  | 없음 (항상 결정됨을 증명) |
| `on_cnt` | 0..6001 cycle | 전원이 들어온 뒤(ctrl_init 뒤) ctrl_step이 불린 횟수. 이번 주기도 센다. 6001에서 더 늘지 않는다. 제어기 안에 저장하는 값이고 ctrl_init이 0으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `over_cnt_a` | 0..51 cycle | 커넥터 A에서 과전류가 끊김 없이 이어진 주기 수. 51에서 더 늘지 않는다. 혼자 제 몫을 넘겨 써서 바로 끊을 때(burst_a)는 바로 51이 된다. 제어기 안에 저장하는 값이고 ctrl_init이 0으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `over_cnt_b` | 0..51 cycle | 커넥터 B에서 과전류가 끊김 없이 이어진 주기 수. 51에서 더 늘지 않는다. 혼자 제 몫을 넘겨 써서 바로 끊을 때(burst_b)는 바로 51이 된다. 제어기 안에 저장하는 값이고 ctrl_init이 0으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `pend_card` | 0..50 | 받아들였지만 아직 어느 커넥터 것인지 정해지지 않은 카드의 번호. 0은 없음. 제어기 안에 저장하는 값이고 ctrl_init이 0으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `pend_cnt` | 0..6001 cycle | pend_card를 댄 주기부터 지난 주기 수. 제어기 안에 저장하는 값이고 ctrl_init이 0으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `pend_min` | 0..1440 minute | pend_card를 댄 때부터 clock_min으로 지난 분. 1440에서 더 늘지 않는다. 제어기 안에 저장하는 값이고 ctrl_init이 0으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `prio_a` | bool | 커넥터 A에 우선 충전이 걸려 있는지. 참(1)이면 걸림. 걸려 있는 동안에는 언제나 받아 둔 충전 요청이 있다. 두 커넥터에 함께 걸리는 일은 없다. ctrl_init이 거짓으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `prio_b` | bool | 커넥터 B에 우선 충전이 걸려 있는지. 참(1)이면 걸림. 걸려 있는 동안에는 언제나 받아 둔 충전 요청이 있다. 두 커넥터에 함께 걸리는 일은 없다. ctrl_init이 거짓으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `prio_lead_a` | bool | 두 커넥터가 전류를 나눠 쓰는데(split) A에 우선이 걸려 있고 B에도 6.0A 이상을 줄 수 있는지(prio_room_a). 참이면 A가 먼저 받는다. B에 6.0A를 줄 수 없으면 B가 쉬므로(yield_b) 두 대로 나누지 않는다. 다만 차례를 기다리던 A가 붙기 직전 1초에는 B가 아직 충전 중일 수 있고, 그 1초는 똑같이 나눌 때처럼 셈한다. 제어기 안에 저장하는 값이고 ctrl_init이 거짓으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `prio_lead_b` | bool | 두 커넥터가 전류를 나눠 쓰는데(split) B에 우선이 걸려 있고 A에도 6.0A 이상을 줄 수 있는지(prio_room_b). 참이면 B가 먼저 받는다. A에 6.0A를 줄 수 없으면 A가 쉬므로(yield_a) 두 대로 나누지 않는다. 다만 차례를 기다리던 B가 붙기 직전 1초에는 A가 아직 충전 중일 수 있고, 그 1초는 똑같이 나눌 때처럼 셈한다. 제어기 안에 저장하는 값이고 ctrl_init이 거짓으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `prio_seen_a` | bool | 커넥터 A에서 가장 최근 주기에 우선 충전 버튼이 눌려 있었는지. 새로 누른 순간을 가려낸다. 제어기 안에 저장하는 값이고 ctrl_init이 참으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `prio_seen_b` | bool | 커넥터 B에서 가장 최근 주기에 우선 충전 버튼이 눌려 있었는지. 새로 누른 순간을 가려낸다. 제어기 안에 저장하는 값이고 ctrl_init이 참으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `ran_a` | bool | 커넥터 A에서 지금 인증된 카드로 한 번이라도 충전했는지. 정전 전의 카드 인증을 되살린 차(card_back_a)는 충전한 것으로 본다. 인증이 지워지거나 다른 카드로 바뀌면 거짓이 된다. 제어기 안에 저장하는 값이고 ctrl_init이 거짓으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `ran_b` | bool | 커넥터 B에서 지금 인증된 카드로 한 번이라도 충전했는지. 정전 전의 카드 인증을 되살린 차(card_back_b)는 충전한 것으로 본다. 인증이 지워지거나 다른 카드로 바뀌면 거짓이 된다. 제어기 안에 저장하는 값이고 ctrl_init이 거짓으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `relay_a` | bool | 커넥터 A의 전원 릴레이. 참(1)이면 붙어서 전기가 통하고 거짓(0)이면 떨어짐. 충전 중과 시험 전류를 내보내는 중에 붙는다 |  | 없음 (항상 결정됨을 증명) |
| `relay_b` | bool | 커넥터 B의 전원 릴레이. 참(1)이면 붙어서 전기가 통하고 거짓(0)이면 떨어짐. 충전 중과 시험 전류를 내보내는 중에 붙는다 |  | 없음 (항상 결정됨을 증명) |
| `reset_seen` | bool | 가장 최근 주기에 리셋 버튼이 눌려 있었는지. 새로 누른 순간을 가려낸다. 제어기 안에 저장하는 값이고 ctrl_init이 참으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `rest_age1_a` | 0..36001 cycle | 커넥터 A에서 집 사정으로 쉬기 시작한 일 가운데 가장 최근 것부터 지난 주기 수. 쉬기 시작한 주기에 0이고, 차를 뽑으면 36001이 되고, 36001에서 더 늘지 않는다. 제어기 안에 저장하는 값이고 ctrl_init이 36001로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `rest_age1_b` | 0..36001 cycle | 커넥터 B에서 집 사정으로 쉬기 시작한 일 가운데 가장 최근 것부터 지난 주기 수. 쉬기 시작한 주기에 0이고, 차를 뽑으면 36001이 되고, 36001에서 더 늘지 않는다. 제어기 안에 저장하는 값이고 ctrl_init이 36001로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `rest_age2_a` | 0..36001 cycle | 커넥터 A에서 집 사정으로 쉬기 시작한 일 가운데 두 번째로 최근 것부터 지난 주기 수. 차를 뽑으면 36001이 되고, 36001에서 더 늘지 않는다. 제어기 안에 저장하는 값이고 ctrl_init이 36001로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `rest_age2_b` | 0..36001 cycle | 커넥터 B에서 집 사정으로 쉬기 시작한 일 가운데 두 번째로 최근 것부터 지난 주기 수. 차를 뽑으면 36001이 되고, 36001에서 더 늘지 않는다. 제어기 안에 저장하는 값이고 ctrl_init이 36001로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `resume_cnt_a` | 0..100 cycle | 쉬는 동안 집 전류 측정값이 정상이고 집에 남는 전류가 6A 이상인 상태가 끊김 없이 이어진 주기 수. 100에서 더 늘지 않는다. 집에는 여유가 있는데 태양광만 기다리며(solar_ok_a가 거짓), 또는 커넥터 B에 양보하느라(yield_a) 쉬기 시작하면 이미 이어진 것으로 보아 100에서 시작한다. 제어기 안에 저장하는 값이고 ctrl_init이 0으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `resume_cnt_b` | 0..100 cycle | 쉬는 동안 집 전류 측정값이 정상이고 집에 남는 전류가 6A 이상인 상태가 끊김 없이 이어진 주기 수. 100에서 더 늘지 않는다. 집에는 여유가 있는데 태양광만 기다리며(solar_ok_b가 거짓), 또는 커넥터 A에 양보하느라(yield_b) 쉬기 시작하면 이미 이어진 것으로 보아 100에서 시작한다. 제어기 안에 저장하는 값이고 ctrl_init이 0으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `safe_cnt_a` | 0..601 cycle | 커넥터 A에서 고장 원인(cause_a)이 없는 상태가 끊김 없이 이어진 주기 수. 원인이 있는 주기에 0이고, 원인이 없어진 첫 주기에 1이고, 601에서 더 늘지 않는다. 제어기 안에 저장하는 값이고 ctrl_init이 601로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `safe_cnt_b` | 0..601 cycle | 커넥터 B에서 고장 원인(cause_b)이 없는 상태가 끊김 없이 이어진 주기 수. 원인이 있는 주기에 0이고, 원인이 없어진 첫 주기에 1이고, 601에서 더 늘지 않는다. 제어기 안에 저장하는 값이고 ctrl_init이 601로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `sched_miss_a` | bool | 커넥터 A가 리셋을 기다리는 동안 예약 시작 시각이 지나가, 그 예약 시간에는 저절로 시작하지 않는지. 예약 시간이 끝나거나, 예약을 끄거나, 리셋을 기다리지 않을 때 차를 뽑으면 거짓이 된다. 제어기 안에 저장하는 값이고 ctrl_init이 거짓으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `sched_miss_b` | bool | 커넥터 B가 리셋을 기다리는 동안 예약 시작 시각이 지나가, 그 예약 시간에는 저절로 시작하지 않는지. 예약 시간이 끝나거나, 예약을 끄거나, 리셋을 기다리지 않을 때 차를 뽑으면 거짓이 된다. 제어기 안에 저장하는 값이고 ctrl_init이 거짓으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `sched_prev_a` | bool | 커넥터 A에서 가장 최근 주기가 켜 둔 예약의 시간 안이었는지. 예약 시간이 막 끝난 주기를 가려낸다. 제어기 안에 저장하는 값이고 ctrl_init이 거짓으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `sched_prev_b` | bool | 커넥터 B에서 가장 최근 주기가 켜 둔 예약의 시간 안이었는지. 예약 시간이 막 끝난 주기를 가려낸다. 제어기 안에 저장하는 값이고 ctrl_init이 거짓으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `sched_ready_a` | bool | 커넥터 A에서 가장 최근 주기가 카드가 인증된 차로 예약 시각을 기다리던 중이었는지. 기다리던 예약을 끈 순간을 가려낸다. 제어기 안에 저장하는 값이고 ctrl_init이 거짓으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `sched_ready_b` | bool | 커넥터 B에서 가장 최근 주기가 카드가 인증된 차로 예약 시각을 기다리던 중이었는지. 기다리던 예약을 끈 순간을 가려낸다. 제어기 안에 저장하는 값이고 ctrl_init이 거짓으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `sched_spent_a` | bool | 커넥터 A에서 예약으로 저절로 시작하지 않기로 했는지. 예약 시간 안에 참이면 그 예약 시간이 끝날 때까지, 예약 시간 밖에서 참이면 다가오는 예약 시간 한 번이 끝날 때까지 저절로 시작하지 않는다. 예약 시간이 끝나거나, 예약 시간 밖에서 시작을 새로 누르거나, 카드 인증이 지워지거나(차를 뽑으면 지워진다), 예약을 끄면 거짓으로 돌아간다. 제어기 안에 저장하는 값이고 ctrl_init이 거짓으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `sched_spent_b` | bool | 커넥터 B에서 예약으로 저절로 시작하지 않기로 했는지. 예약 시간 안에 참이면 그 예약 시간이 끝날 때까지, 예약 시간 밖에서 참이면 다가오는 예약 시간 한 번이 끝날 때까지 저절로 시작하지 않는다. 예약 시간이 끝나거나, 예약 시간 밖에서 시작을 새로 누르거나, 카드 인증이 지워지거나(차를 뽑으면 지워진다), 예약을 끄면 거짓으로 돌아간다. 제어기 안에 저장하는 값이고 ctrl_init이 거짓으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `self_stop_a` | bool | 커넥터 A를 주인이 카드를 다시 대거나 카드를 댄 채 정지를 눌러 멈추거나 취소하거나 푼 뒤로, 같은 인증이 남은 채 아직 전기가 다시 통하지 않았는지. 리셋을 기다리는 동안 예약 시작 시각이 지나가면(miss_new_a) 거짓이 된다. 단, 고장 때문에 풀린 뒤 아직 다시 충전하지 않은 차(직전 fault_rest_a가 참)이면 그대로이다. 참인 동안 새 시작은 카드를 다시 댄 지 10분 안에만 받는다. 제어기 안에 저장하는 값이고 ctrl_init이 거짓으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `self_stop_b` | bool | 커넥터 B를 주인이 카드를 다시 대거나 카드를 댄 채 정지를 눌러 멈추거나 취소하거나 푼 뒤로, 같은 인증이 남은 채 아직 전기가 다시 통하지 않았는지. 리셋을 기다리는 동안 예약 시작 시각이 지나가면(miss_new_b) 거짓이 된다. 단, 고장 때문에 풀린 뒤 아직 다시 충전하지 않은 차(직전 fault_rest_b가 참)이면 그대로이다. 참인 동안 새 시작은 카드를 다시 댄 지 10분 안에만 받는다. 제어기 안에 저장하는 값이고 ctrl_init이 거짓으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `service_on` | bool | 정비 모드인지 알리는 출력. 정비 모드이면 참(1), 아니면 거짓(0) |  | 없음 (항상 결정됨을 증명) |
| `session_a` | SessionState | 커넥터 A의 충전 진행 상태. 제어기 안에 저장하는 값이고 ctrl_out_t에는 없다. ctrl_init이 Idle로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `session_b` | SessionState | 커넥터 B의 충전 진행 상태. 제어기 안에 저장하는 값이고 ctrl_out_t에는 없다. ctrl_init이 Idle로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `solar_cap_da` | 60..320 dA | 태양광 모드인 차가 함께 충전하고 있어서 커넥터 하나가 넘지 못하는 전류. 두 커넥터가 이 값 하나를 함께 쓴다. 단위 0.1A. 320이면 태양광 때문에 낮추지 않은 것이다. 태양광이 줄면 바로 내리고, 늘면 1초에 1.0A씩 올린다. 제어기 안에 저장하는 값이고 ctrl_init이 320으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `solar_low_cnt_a` | 0..6001 cycle | 커넥터 A가 태양광 모드로 충전하는 중에 태양광이 모자란 채(sun_low_a) 6.0A로 버틴 주기를 모두 합친 수. 충전을 걸어서 끝낼 때까지 합치고, 태양광이 돌아오거나 쉬어도 지우지 않는다. 6001에서 더 늘지 않는다. 제어기 안에 저장하는 값이고 ctrl_init이 0으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `solar_low_cnt_b` | 0..6001 cycle | 커넥터 B가 태양광 모드로 충전하는 중에 태양광이 모자란 채(sun_low_b) 6.0A로 버틴 주기를 모두 합친 수. 충전을 걸어서 끝낼 때까지 합치고, 태양광이 돌아오거나 쉬어도 지우지 않는다. 6001에서 더 늘지 않는다. 제어기 안에 저장하는 값이고 ctrl_init이 0으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `start_seen_a` | bool | 커넥터 A에서 가장 최근 주기에 시작 요청(start_ask_a)이 있었는지. 제어기 안에 저장하는 값이고 ctrl_init이 참으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `start_seen_b` | bool | 커넥터 B에서 가장 최근 주기에 시작 요청(start_ask_b)이 있었는지. 제어기 안에 저장하는 값이고 ctrl_init이 참으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `sun_cnt` | 0..600 cycle | 태양광에서 남는 전류가 6.0A 이상인 상태가 끊김 없이 이어진 주기 수. 충전 중인지와 관계없이 센다. 600에서 더 늘지 않는다. 제어기 안에 저장하는 값이고 ctrl_init이 0으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `sun_two_cnt` | 0..600 cycle | 태양광에서 남는 전류가 두 대에 6.0A씩 줄 수 있는 12.0A 이상인 상태가 끊김 없이 이어진 주기 수. 충전 중인지와 관계없이 센다. 600에서 더 늘지 않는다. 제어기 안에 저장하는 값이고 ctrl_init이 0으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `tap_age_a` | 0..6001 cycle | 커넥터 A에 인증된 카드를, 잠겨 있지 않을 때 마지막으로 다시 댄 주기부터 지난 주기 수. 주인이 멈추거나 풀면 6001이 되고(정전으로 끊긴 충전을 잇기를 기다리는 동안 카드로 멈춘 때는 그 카드를 다시 댄 것으로 쳐서 0이 된다), 6001에서 더 늘지 않는다. 제어기 안에 저장하는 값이고 ctrl_init이 6001로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `tap_age_b` | 0..6001 cycle | 커넥터 B에 인증된 카드를, 잠겨 있지 않을 때 마지막으로 다시 댄 주기부터 지난 주기 수. 주인이 멈추거나 풀면 6001이 되고(정전으로 끊긴 충전을 잇기를 기다리는 동안 카드로 멈춘 때는 그 카드를 다시 댄 것으로 쳐서 0이 된다), 6001에서 더 늘지 않는다. 제어기 안에 저장하는 값이고 ctrl_init이 6001로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `test_left_a` | 0..1200 cycle | 커넥터 A에서 이번 주기를 넣어 시험 전류를 내보낼 남은 주기 수. 내보내는 첫 주기에 1200(2분), 마지막 주기에 1이고, 내보내지 않으면 0. 제어기 안에 저장하는 값이고 ctrl_init이 0으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `test_left_b` | 0..1200 cycle | 커넥터 B에서 이번 주기를 넣어 시험 전류를 내보낼 남은 주기 수. 내보내는 첫 주기에 1200(2분), 마지막 주기에 1이고, 내보내지 않으면 0. 제어기 안에 저장하는 값이고 ctrl_init이 0으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `test_on_a` | bool | 커넥터 A에서 시험 전류를 내보내는 중인지 알리는 출력. 내보내는 중이면 참(1), 아니면 거짓(0). 옆 차의 전류를 먼저 낮추고 1초를 기다리는 동안은 아직 거짓이다 |  | 없음 (항상 결정됨을 증명) |
| `test_on_b` | bool | 커넥터 B에서 시험 전류를 내보내는 중인지 알리는 출력. 내보내는 중이면 참(1), 아니면 거짓(0). 옆 차의 전류를 먼저 낮추고 1초를 기다리는 동안은 아직 거짓이다 |  | 없음 (항상 결정됨을 증명) |
| `test_seen_a` | bool | 가장 최근 주기에 커넥터 A의 시험 버튼이 눌려 있었는지. 새로 누른 순간을 가려낸다. 제어기 안에 저장하는 값이고 ctrl_init이 참으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `test_seen_b` | bool | 가장 최근 주기에 커넥터 B의 시험 버튼이 눌려 있었는지. 새로 누른 순간을 가려낸다. 제어기 안에 저장하는 값이고 ctrl_init이 참으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `test_wait_a` | 0..10 cycle | 커넥터 A의 시험 전류를 내보내기 전에, 충전 중인 커넥터 B의 전류를 먼저 낮추고 기다린 주기 수. 기다리는 중이 아니면 0. 제어기 안에 저장하는 값이고 ctrl_init이 0으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `test_wait_b` | 0..10 cycle | 커넥터 B의 시험 전류를 내보내기 전에, 충전 중인 커넥터 A의 전류를 먼저 낮추고 기다린 주기 수. 기다리는 중이 아니면 0. 제어기 안에 저장하는 값이고 ctrl_init이 0으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `user_a` | 0..50 | 커넥터 A에 인증되어 있는 카드의 번호. 1~50이고 0은 없음. ctrl_init이 0으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `user_b` | 0..50 | 커넥터 B에 인증되어 있는 카드의 번호. 1~50이고 0은 없음. ctrl_init이 0으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `wait_cnt_a` | 0..601 cycle | 커넥터 A에서 기다리는 동안 마지막 시작 신호가 생긴 주기부터 지난 주기 수. 시작 신호가 생긴 주기에 0이고 601에서 더 늘지 않는다. 제어기 안에 저장하는 값이고 ctrl_init이 0으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `wait_cnt_b` | 0..601 cycle | 커넥터 B에서 기다리는 동안 마지막 시작 신호가 생긴 주기부터 지난 주기 수. 시작 신호가 생긴 주기에 0이고 601에서 더 늘지 않는다. 제어기 안에 저장하는 값이고 ctrl_init이 0으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `was_full_a` | bool | 커넥터 A의 차가 다 찼다고 한 뒤로 뽑히지도 다시 충전하지도 않았는지. 제어기 안에 저장하는 값이고 ctrl_init이 거짓으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `was_full_b` | bool | 커넥터 B의 차가 다 찼다고 한 뒤로 뽑히지도 다시 충전하지도 않았는지. 제어기 안에 저장하는 값이고 ctrl_init이 거짓으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `yield_cnt_a` | 0..100 cycle | 커넥터 A가 우선이 걸렸거나 태양광 모드인 커넥터 B에 집 전류를 모두 내주고 쉬어야 하는(양보) 남은 주기 수. 양보할 까닭이 있는 주기에 100이다. 집 여유나 태양광이 바뀌어 까닭이 없어지면 쉬는 동안 1씩 줄고, B가 끝나거나 양보할 수 없는 때가 되면 바로 0이 된다. A에 충전 요청이 없어도 셈하며 그때는 동작에 영향이 없다. 0이면 양보하지 않는다. 제어기 안에 저장하는 값이고 ctrl_init이 0으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |
| `yield_cnt_b` | 0..100 cycle | 커넥터 B가 우선이 걸렸거나 태양광 모드인 커넥터 A에 집 전류를 모두 내주고 쉬어야 하는(양보) 남은 주기 수. 양보할 까닭이 있는 주기에 100이다. 집 여유나 태양광이 바뀌어 까닭이 없어지면 쉬는 동안 1씩 줄고, A가 끝나거나 양보할 수 없는 때가 되면 바로 0이 된다. B에 충전 요청이 없어도 셈하며 그때는 동작에 영향이 없다. 0이면 양보하지 않는다. 제어기 안에 저장하는 값이고 ctrl_init이 0으로 되돌린다 |  | 없음 (항상 결정됨을 증명) |

## 정의 규칙

모든 증명이 항상 전제하는 모델의 구조입니다. 개발 대상의 현재 출력은 제한할 수 없습니다.

| ID | 식 | 설명 |
|---|---|---|
| AX-1 | `implies(saved_ok and pre(on_cnt) == cycle(0), pre(session_a) == 'Idle' and pre(session_b) == 'Idle' and pre(user_a) == 0 and pre(user_b) == 0 and pre(fault_a) == 'NoFault' and pre(fault_b) == 'NoFault' and not pre(need_reset_a) and not pre(need_reset_b) and not pre(lock_a) and not pre(lock_b) and not pre(prio_a) and not pre(prio_b) and not pre(cut_rest_a) and not pre(cut_rest_b) and pre(start_seen_a) and pre(start_seen_b) and pre(prio_seen_a) and pre(prio_seen_b) and not pre(sched_ready_a) and not pre(sched_ready_b) and not pre(sched_prev_a) and not pre(sched_prev_b) and pre(pend_card) == 0 and not pre(sched_spent_a) and not pre(sched_spent_b) and not pre(self_stop_a) and not pre(self_stop_b) and not pre(booked_a) and not pre(booked_b) and pre(test_seen_a) and pre(test_seen_b) and not pre(test_on_a) and not pre(test_on_b) and pre(test_wait_a) == cycle(0) and pre(test_wait_b) == cycle(0) and pre(test_left_a) == cycle(0) and pre(test_left_b) == cycle(0) and not pre(cut_wait_a) and not pre(cut_wait_b))` | ctrl_init 뒤 첫 주기의 직전 값은 ctrl_init이 정한 초기값이다. on_cnt는 첫 주기부터 1 이상이므로 직전 on_cnt가 0인 것은 첫 주기뿐이다 |
| AX-2 | `implies(saved_ok, (saved_user_a == 0 or saved_user_a != saved_user_b) and not (saved_prio_a and saved_prio_b) and implies(saved_need_reset_a, saved_fault_a != 'NoFault') and implies(saved_need_reset_b, saved_fault_b != 'NoFault'))` | 기록이 있으면 정전 직전 출력이 그대로 저장된 것이다. 제어기는 두 커넥터에 같은 카드를 인증하지 않고(CHG-085), 우선을 함께 걸지 않고(CHG-209), 리셋을 기다리는 동안 고장 표시를 켜 두므로(CHG-086) 기록도 그렇다. 기록이 이와 어긋나면 깨진 것이므로 입력 쪽이 saved_ok를 0으로 준다 |

## 정의식

| 이름 | 식 | 설명 |
|---|---|---|
| `auth_age_a` | `cycle(0) if auth_held_a or (card_tap and card_id == pre(user_a)) else min(pre(auth_cnt_a) + cycle(1), cycle(6001))` | 커넥터 A에 인증되어 있던 카드의 이번 주기 나이. 직전에 충전이나 예약이 걸려 있었거나(auth_held_a) 같은 카드를 이번 주기에 또 댔으면 0, 아니면 직전 auth_cnt_a에 1을 더한 값(최대 6001) |
| `auth_age_b` | `cycle(0) if auth_held_b or (card_tap and card_id == pre(user_b)) else min(pre(auth_cnt_b) + cycle(1), cycle(6001))` | 커넥터 B에 인증되어 있던 카드의 이번 주기 나이. 직전에 충전이나 예약이 걸려 있었거나(auth_held_b) 같은 카드를 이번 주기에 또 댔으면 0, 아니면 직전 auth_cnt_b에 1을 더한 값(최대 6001) |
| `auth_held_a` | `pre(booked_a) or pre(lock_a) or pre(session_a) in {'Waiting', 'Queued', 'Joining', 'Paused', 'Charging'}` | 커넥터 A에 직전에 충전이나 예약이 걸려 있던 것. 예약용 인증이 있었거나(booked_a), 잠겨 있었거나, 충전 중이었거나, 시작을 받아 기다리거나 쉬는 중이었다. 이때는 10분을 세지 않는다 |
| `auth_held_b` | `pre(booked_b) or pre(lock_b) or pre(session_b) in {'Waiting', 'Queued', 'Joining', 'Paused', 'Charging'}` | 커넥터 B에 직전에 충전이나 예약이 걸려 있던 것. 예약용 인증이 있었거나(booked_b), 잠겨 있었거나, 충전 중이었거나, 시작을 받아 기다리거나 쉬는 중이었다. 이때는 10분을 세지 않는다 |
| `auth_keep_a` | `auth_live_a and not auth_swap_a` | 커넥터 A의 인증이 이번 주기에도 남는 것. 인증이 유효하고(auth_live_a) 다른 카드로 바뀌지 않는다(auth_swap_a가 거짓) |
| `auth_keep_b` | `auth_live_b and not auth_swap_b` | 커넥터 B의 인증이 이번 주기에도 남는 것. 인증이 유효하고(auth_live_b) 다른 카드로 바뀌지 않는다(auth_swap_b가 거짓) |
| `auth_live_a` | `pre(user_a) != 0 and car_a != 'NoCar' and (not release_a or pre(booked_a) or cut_hold_a) and auth_age_a <= cycle(6000) and not sun_expire_a` | 커넥터 A의 인증이 아직 유효한 것. 직전에 인증된 카드가 있었고, 차가 꽂혀 있고, 주인이 카드를 대서 멈추는 주기(release_a)이면 예약용 인증(직전 booked_a)이거나 정전으로 끊긴 충전을 잇기를 기다리던 중(cut_hold_a)이고, 충전도 예약도 걸지 않은 채 6000주기(10분)를 넘기지 않았고, 태양광만 기다리다 24시간이 되지도(sun_expire_a) 않았다 |
| `auth_live_b` | `pre(user_b) != 0 and car_b != 'NoCar' and (not release_b or pre(booked_b) or cut_hold_b) and auth_age_b <= cycle(6000) and not sun_expire_b` | 커넥터 B의 인증이 아직 유효한 것. 직전에 인증된 카드가 있었고, 차가 꽂혀 있고, 주인이 카드를 대서 멈추는 주기(release_b)이면 예약용 인증(직전 booked_b)이거나 정전으로 끊긴 충전을 잇기를 기다리던 중(cut_hold_b)이고, 충전도 예약도 걸지 않은 채 6000주기(10분)를 넘기지 않았고, 태양광만 기다리다 24시간이 되지도(sun_expire_b) 않았다 |
| `auth_swap_a` | `card_new and auth_live_a and not auth_held_a and not need_card_b` | 커넥터 A의 카드를 방금 댄 다른 카드로 바꾸는 것. 새 카드를 댔고(card_new), A에 유효한 인증이 있지만 아직 충전도 예약도 걸리지 않았고, B에는 카드를 기다리는 차가 없다 |
| `auth_swap_b` | `card_new and auth_live_b and not auth_held_b and not need_card_a` | 커넥터 B의 카드를 방금 댄 다른 카드로 바꾸는 것. 새 카드를 댔고(card_new), B에 유효한 인증이 있지만 아직 충전도 예약도 걸리지 않았고, A에는 카드를 기다리는 차가 없다 |
| `bind_a` | `pend_now != 0 and (auth_swap_a or (need_card_a and (not need_card_b or press_a or (sched_due_a and not press_b))))` | pend_now 카드가 이번 주기에 커넥터 A 것이 되는 것. A의 카드를 바꾸는 때(auth_swap_a)이거나, A에 카드를 기다리는 차가 있고, 다음 셋 중 하나이다. B에는 카드를 기다리는 차가 없다. A의 시작을 새로 눌렀다(두 시작을 함께 누른 때도 A 것이다). B의 시작을 새로 누르지 않은 채 A의 예약 시작 시각이 막 되었다(두 시작 시각이 함께 된 때도 A 것이다) |
| `bind_b` | `pend_now != 0 and (auth_swap_b or (need_card_b and (not need_card_a or (press_b and not press_a) or (sched_due_b and not press_a and not sched_due_a))))` | pend_now 카드가 이번 주기에 커넥터 B 것이 되는 것. B의 카드를 바꾸는 때(auth_swap_b)이거나, B에 카드를 기다리는 차가 있고, 다음 셋 중 하나이다. A에는 카드를 기다리는 차가 없다. A의 시작은 새로 누르지 않고 B의 시작만 새로 눌렀다. A의 시작을 새로 누르지도 A의 예약 시작 시각이 막 되지도 않은 채 B의 예약 시작 시각이 막 되었다 |
| `both_cut` | `pre(cut_rest_a) and pre(cut_rest_b) and pre(session_a) in {'Paused', 'Waiting'} and pre(session_b) in {'Paused', 'Waiting'} and not (start_sig_a and start_sig_b)` | 두 커넥터 모두 정전으로 끊긴 충전을 아직 잇지 못한 채 쉬거나 차를 기다리고 있던 것(직전 cut_rest_a와 cut_rest_b가 모두 참이고, 직전 session_a와 session_b가 저마다 Paused나 Waiting). 이번 주기에 두 커넥터에 모두 시작 신호가 생긴 때는 뺀다 |
| `both_enter` | `enter_a and enter_b` | 두 커넥터가 같은 주기에 함께 붙으려 하는 것. 둘 다 직전에 충전 중이 아니었다 |
| `both_low` | `pre(session_a) == 'Paused' and pre(session_b) == 'Paused' and not by_turns` | 직전에 두 커넥터가 모두 쉬는 중(Paused)이었고 한 대씩 붙이는 때가 아닌(by_turns가 거짓) 것 |
| `burst_a` | `pre(session_a) == 'Charging' and pre(session_b) == 'Charging' and car_b == 'Request' and not off_b and not faulted_b and meas_a_da > follow_a_da + dA(10) and meas_a_da + meas_b_da > home_room_da` | 커넥터 A가 혼자 제 몫을 넘겨 써서 바로 끊어야 하는 것. 다음이 모두 맞다. 직전에 두 커넥터가 모두 충전 중이었다. B의 차가 여전히 요구하고 B가 충전 금지(off_b)도 고장(faulted_b)도 아니다. A의 측정 전류가 follow_a_da보다 1.0A 넘게 크다. 두 커넥터의 측정 전류를 더하면 집에 남는 전류보다 크다. 곧 집 전체 전류가 실제로 한도를 넘었다. 줄이라고 알린 전류를 아직 따라오는 중인 차는 줄이기 전의 값이 follow_a_da에 남아 있어 해당하지 않는다 |
| `burst_b` | `pre(session_b) == 'Charging' and pre(session_a) == 'Charging' and car_a == 'Request' and not off_a and not faulted_a and meas_b_da > follow_b_da + dA(10) and meas_b_da + meas_a_da > home_room_da` | 커넥터 B가 혼자 제 몫을 넘겨 써서 바로 끊어야 하는 것. 다음이 모두 맞다. 직전에 두 커넥터가 모두 충전 중이었다. A의 차가 여전히 요구하고 A가 충전 금지(off_a)도 고장(faulted_a)도 아니다. B의 측정 전류가 follow_b_da보다 1.0A 넘게 크다. 두 커넥터의 측정 전류를 더하면 집에 남는 전류보다 크다. 곧 집 전체 전류가 실제로 한도를 넘었다. 줄이라고 알린 전류를 아직 따라오는 중인 차는 줄이기 전의 값이 follow_b_da에 남아 있어 해당하지 않는다 |
| `by_turns` | `home_room_da >= dA(120) or sun_one or both_cut` | 함께 쉬던 두 커넥터를 한 대씩 붙이는 것. 집에 남는 전류가 12.0A 이상이거나, 태양광이 두 대에 줄 만큼은 남지 않았거나(sun_one), 두 대 모두 정전으로 끊긴 충전을 잇는 중이다(both_cut) |
| `cable_use_a_da` | `min(cable_a_da, cable_b_da) if session_b in {'Charging', 'Joining'} and not prio_split else cable_a_da` | 커넥터 A에 적용할 케이블 한계. 같은 주기의 session_b가 Charging이나 Joining이고 한쪽에만 우선이 걸려 나누는 때(prio_split)가 아니면 두 케이블 가운데 작은 값, 아니면 A의 케이블 값 |
| `cable_use_b_da` | `min(cable_b_da, cable_a_da) if session_a in {'Charging', 'Joining'} and not prio_split else cable_b_da` | 커넥터 B에 적용할 케이블 한계. 같은 주기의 session_a가 Charging이나 Joining이고 한쪽에만 우선이 걸려 나누는 때(prio_split)가 아니면 두 케이블 가운데 작은 값, 아니면 B의 케이블 값 |
| `card_back_a` | `power_back and car_a != 'NoCar' and saved_user_a != 0` | 커넥터 A에서 정전 전의 카드 인증을 되살리는 주기인 것. 정전 직전의 기록이 있는 첫 주기(power_back)이고, 차가 꽂혀 있고(car_a가 NoCar가 아님), 정전 직전에 카드가 인증되어 있었다. 정전 직전의 표시등은 보지 않는다 |
| `card_back_b` | `power_back and car_b != 'NoCar' and saved_user_b != 0` | 커넥터 B에서 정전 전의 카드 인증을 되살리는 주기인 것. 정전 직전의 기록이 있는 첫 주기(power_back)이고, 차가 꽂혀 있고(car_b가 NoCar가 아님), 정전 직전에 카드가 인증되어 있었다. 정전 직전의 표시등은 보지 않는다 |
| `card_new` | `card_tap and card_id <= 50 and card_id != pre(user_a) and card_id != pre(user_b) and (pre(user_a) == 0 or pre(user_b) == 0 or not iff(auth_held_a, auth_held_b))` | 어느 커넥터에도 인증되지 않은 등록된 카드(1~50)를 새로 댔고, 그 카드를 쓸 곳이 있는 것. 곧 직전에 카드가 인증되지 않은 커넥터가 있었거나, 둘 다 인증되어 있었지만 한쪽만 충전이나 예약이 걸려 있지 않았다(auth_held_a와 auth_held_b가 다르다) |
| `card_tap` | `card_id != 0 and card_id != pre(card_seen) and not card_back_a and not card_back_b` | 카드를 새로 댄 것. 리더에 카드가 있고 직전 주기의 card_id와 다르다. 단, 정전 전의 카드 인증을 되살리는 첫 주기(card_back_a나 card_back_b)에 리더에 있던 카드는 댄 것으로 보지 않는다. 계속 대고 있기만 한 것은 아니다 |
| `cause_a` | `leak_a or temp_a_dc > dC(900)` | 커넥터 A에 지금 고장 원인이 있는 것. 이번 주기에 누설이 감지되었거나 온도가 90.0도를 넘는다. 정확히 90.0도는 원인이 아니다 |
| `cause_b` | `leak_b or temp_b_dc > dC(900)` | 커넥터 B에 지금 고장 원인이 있는 것. 이번 주기에 누설이 감지되었거나 온도가 90.0도를 넘는다. 정확히 90.0도는 원인이 아니다 |
| `clear_a` | `pre(session_a) == 'Charging' or ((not stay_b or join_cnt_a >= cycle(10)) and not later_a)` | 커넥터 A를 지금 붙여도 되는 것. A가 직전에 이미 충전 중이었다. 또는, 계속 충전하려는 커넥터 B가 없거나(stay_b가 거짓) B를 낮추고 기다린 지 1초(10주기)가 되었고, 둘이 함께 붙으려 할 때 뒤로 미뤄지는 쪽이 아니다(later_a가 거짓) |
| `clear_b` | `pre(session_b) == 'Charging' or ((not stay_a or join_cnt_b >= cycle(10)) and not later_b)` | 커넥터 B를 지금 붙여도 되는 것. B가 직전에 이미 충전 중이었다. 또는, 계속 충전하려는 커넥터 A가 없거나(stay_a가 거짓) A를 낮추고 기다린 지 1초(10주기)가 되었고, 둘이 함께 붙으려 할 때 뒤로 미뤄지는 쪽이 아니다(later_b가 거짓) |
| `cut_again_a` | `cut_hold_a and pre(session_a) in {'Idle', 'Done'} and start_sig_a and press_a` | 커넥터 A에서 정전으로 끊긴 충전을 사람이 멈췄다가 시작 버튼으로 다시 시작한 것. 정전으로 끊긴 충전을 잇기를 기다리던 중이고(cut_hold_a), 직전에 받아 둔 충전 요청이 없었고(직전 session_a가 Idle이나 Done), 이번 주기에 시작 버튼을 새로 눌러(press_a) 시작 신호(start_sig_a)가 생겼다 |
| `cut_again_b` | `cut_hold_b and pre(session_b) in {'Idle', 'Done'} and start_sig_b and press_b` | 커넥터 B에서 정전으로 끊긴 충전을 사람이 멈췄다가 시작 버튼으로 다시 시작한 것. 정전으로 끊긴 충전을 잇기를 기다리던 중이고(cut_hold_b), 직전에 받아 둔 충전 요청이 없었고(직전 session_b가 Idle이나 Done), 이번 주기에 시작 버튼을 새로 눌러(press_b) 시작 신호(start_sig_b)가 생겼다 |
| `cut_back_a` | `card_back_a and (saved_lamp_a in {'LampCharging', 'LampWaiting'} or (sched_open_a and not skip_back_a))` | 커넥터 A에서 충전 요청을 되살리는 주기인 것. 카드 인증을 되살리는 주기(card_back_a)이고, 정전 직전의 표시등이 충전 중이거나 기다리는 중이었거나, 지금이 켜 둔 예약의 시간 안이고 이번 예약 시간에 저절로 시작하지 않기로 했던 것이 아니다(skip_back_a가 거짓) |
| `cut_back_b` | `card_back_b and (saved_lamp_b in {'LampCharging', 'LampWaiting'} or (sched_open_b and not skip_back_b))` | 커넥터 B에서 충전 요청을 되살리는 주기인 것. 카드 인증을 되살리는 주기(card_back_b)이고, 정전 직전의 표시등이 충전 중이거나 기다리는 중이었거나, 지금이 켜 둔 예약의 시간 안이고 이번 예약 시간에 저절로 시작하지 않기로 했던 것이 아니다(skip_back_b가 거짓) |
| `cut_clock_min` | `(clock_min + minute(11520) - outage_min) % 1440` | 정전이 시작된 시각. 자정부터 지난 분. 지금 시각에서 끊겨 있던 시간을 뺀 값을 하루(1440분)로 나눈 나머지이다. 11520은 음수가 되지 않게 더하는 8일이다. power_back일 때만 쓴다 |
| `cut_first_a` | `prio_now_a or (not prio_now_b and sched_on_a and (not sched_on_b or end_left_a < end_left_b))` | 정전 뒤 두 대를 이을 때 커넥터 A를 먼저 이어야 하는 까닭이 있는 것. A에 우선이 걸려 있거나, 어느 쪽에도 우선이 없으면서 A의 예약이 켜져 있고, B의 예약은 꺼져 있거나 A의 예약 끝 시각이 B보다 먼저 온다 |
| `cut_first_b` | `prio_now_b or (not prio_now_a and sched_on_b and (not sched_on_a or end_left_b < end_left_a))` | 정전 뒤 두 대를 이을 때 커넥터 B를 먼저 이어야 하는 까닭이 있는 것. B에 우선이 걸려 있거나, 어느 쪽에도 우선이 없으면서 B의 예약이 켜져 있고, A의 예약은 꺼져 있거나 B의 예약 끝 시각이 A보다 먼저 온다 |
| `cut_gap_a` | `cycle(600) if both_cut and pre(session_b) != 'Charging' and session_b == 'Charging' else cycle(0)` | 정전 뒤 두 대를 이을 때 커넥터 A가 새로 기다려야 하는 간격. 둘 다 정전으로 끊긴 충전을 가지고 있었는데(both_cut) 이번 주기에 B가 먼저 충전을 시작했으면 600(1분), 아니면 0이다 |
| `cut_gap_b` | `cycle(600) if both_cut and pre(session_a) != 'Charging' and session_a == 'Charging' else cycle(0)` | 정전 뒤 두 대를 이을 때 커넥터 B가 새로 기다려야 하는 간격. 둘 다 정전으로 끊긴 충전을 가지고 있었는데(both_cut) 이번 주기에 A가 먼저 충전을 시작했으면 600(1분), 아니면 0이다 |
| `cut_hold_a` | `pre(cut_rest_a) or (pre(cut_wait_a) and on_cnt <= cycle(3000))` | 커넥터 A가 정전으로 끊긴 충전을 잇기를 기다리던 중인 것. 직전 cut_rest_a가 참이거나, 직전 cut_wait_a가 참이고 전원이 들어온 지 아직 5분이 지나지 않았다(그 충전을 사람이 멈춘 뒤도 넣는다) |
| `cut_hold_b` | `pre(cut_rest_b) or (pre(cut_wait_b) and on_cnt <= cycle(3000))` | 커넥터 B가 정전으로 끊긴 충전을 잇기를 기다리던 중인 것. 직전 cut_rest_b가 참이거나, 직전 cut_wait_b가 참이고 전원이 들어온 지 아직 5분이 지나지 않았다(그 충전을 사람이 멈춘 뒤도 넣는다) |
| `cut_left_a` | `sched_end_a_min - cut_clock_min + (minute(1440) if sched_end_a_min <= cut_clock_min else minute(0))` | 정전이 시작된 시각부터 커넥터 A의 예약 끝 시각까지 남아 있던 분. 정전이 시작된 뒤 처음 오는 끝 시각이고, 다음 날이면 1440을 더한다. power_back이고 예약이 켜져 있을 때만 쓴다 |
| `cut_left_b` | `sched_end_b_min - cut_clock_min + (minute(1440) if sched_end_b_min <= cut_clock_min else minute(0))` | 정전이 시작된 시각부터 커넥터 B의 예약 끝 시각까지 남아 있던 분. 정전이 시작된 뒤 처음 오는 끝 시각이고, 다음 날이면 1440을 더한다. power_back이고 예약이 켜져 있을 때만 쓴다 |
| `cut_open_a` | `power_back and sched_on_a and ((cut_clock_min >= sched_start_a_min and cut_clock_min < sched_end_a_min) if sched_start_a_min <= sched_end_a_min else (cut_clock_min >= sched_start_a_min or cut_clock_min < sched_end_a_min))` | 정전이 시작된 시각(cut_clock_min)이 커넥터 A의 켜 둔 예약의 시간 안이었던 것. power_back인 주기에만 참이 될 수 있고, 예약 설정은 지금 값으로 본다 |
| `cut_open_b` | `power_back and sched_on_b and ((cut_clock_min >= sched_start_b_min and cut_clock_min < sched_end_b_min) if sched_start_b_min <= sched_end_b_min else (cut_clock_min >= sched_start_b_min or cut_clock_min < sched_end_b_min))` | 정전이 시작된 시각(cut_clock_min)이 커넥터 B의 켜 둔 예약의 시간 안이었던 것. power_back인 주기에만 참이 될 수 있고, 예약 설정은 지금 값으로 본다 |
| `day_age_a` | `minute(0) if card_tap and card_id == pre(user_a) and not auth_held_a else min(pre(day_cnt_a) + passed_min, minute(1440))` | 커넥터 A에 인증되어 있던 카드를 댄 때부터 이번 주기까지 clock_min으로 지난 분. 충전이나 예약을 걸기 전에 같은 카드를 또 대면 0, 아니면 직전 day_cnt_a에 이번 주기 사이에 지난 분(passed_min)을 더한 값(최대 1440) |
| `day_age_b` | `minute(0) if card_tap and card_id == pre(user_b) and not auth_held_b else min(pre(day_cnt_b) + passed_min, minute(1440))` | 커넥터 B에 인증되어 있던 카드를 댄 때부터 이번 주기까지 clock_min으로 지난 분. 충전이나 예약을 걸기 전에 같은 카드를 또 대면 0, 아니면 직전 day_cnt_b에 이번 주기 사이에 지난 분(passed_min)을 더한 값(최대 1440) |
| `due_a` | `hold_left_a > cycle(0) and (pre(was_full_a) or not both_low)` | 두 커넥터가 함께 붙으려 할 때 A가 지켜야 하는 남은 차례가 있는 것. 남은 차례가 있고, 다 찼던 차(직전 was_full_a가 참)이거나 both_low가 아니다. 곧 함께 쉬던 두 대에 한 대씩 붙이는 때가 아니면(by_turns가 거짓) 다 찼던 차의 차례만 지킨다 |
| `due_b` | `hold_left_b > cycle(0) and (pre(was_full_b) or not both_low)` | 두 커넥터가 함께 붙으려 할 때 B가 지켜야 하는 남은 차례가 있는 것. 남은 차례가 있고, 다 찼던 차(직전 was_full_b가 참)이거나 both_low가 아니다 |
| `end_left_a` | `ext_left_a - outage_min if ext_on_a else sched_end_a_min - clock_min + (minute(1440) if sched_end_a_min <= clock_min else minute(0))` | 지금부터 커넥터 A의 예약 끝 시각까지 남은 분. 정전 뒤 두 대를 잇는 순서를 견줄 때만 쓴다. 정전된 시간만큼 이어 주는 중이면(ext_on_a) 넘기기 전의 원래 끝 시각까지이고, 그 시각이 이미 지났으면 음수이다. 아니면 다음에 오는 예약 끝 시각까지이다. 예약이 켜져 있을 때만 쓴다 |
| `end_left_b` | `ext_left_b - outage_min if ext_on_b else sched_end_b_min - clock_min + (minute(1440) if sched_end_b_min <= clock_min else minute(0))` | 지금부터 커넥터 B의 예약 끝 시각까지 남은 분. 정전 뒤 두 대를 잇는 순서를 견줄 때만 쓴다. 정전된 시간만큼 이어 주는 중이면(ext_on_b) 넘기기 전의 원래 끝 시각까지이고, 그 시각이 이미 지났으면 음수이다. 아니면 다음에 오는 예약 끝 시각까지이다. 예약이 켜져 있을 때만 쓴다 |
| `enough` | `home_room_da >= dA(60)` | 집에 남는 전류가 6.0A 이상인 것. 정확히 6.0A도 충분하다. 두 대가 함께 써도 기준은 합쳐서 6.0A이다 |
| `enter_a` | `enter_own_a and not yield_a` | 커넥터 A를 새로 붙이거나 이을 차례인 것. enter_own_a이고, 커넥터 B에 양보하는 중이 아니다(yield_a가 거짓) |
| `enter_b` | `enter_own_b and not yield_b` | 커넥터 B를 새로 붙이거나 이을 차례인 것. enter_own_b이고, 커넥터 A에 양보하는 중이 아니다(yield_b가 거짓) |
| `enter_own_a` | `car_a == 'Request' and not off_a and not overcut_a and pre(session_a) != 'Charging' and ((resume_own_a and not start_sig_a) if pre(session_a) == 'Paused' else (power_own_a and (start_sig_a or pre(session_a) in {'Joining', 'Queued'} or (pre(session_a) == 'Waiting' and not wait_over_a))))` | 커넥터 A를 새로 붙이거나 이을 차례인 것. 차가 요구하고 충전 금지(off_a)가 아니고 과전류 차단이 아니고 직전에 충전 중이 아니었다. 그리고 직전이 Paused였으면 재개 가능(resume_own_a)하고 시작 신호가 없다. 직전이 Paused가 아니었으면 고장이 아니고 집 사정이 충전해도 되고(power_own_a), 시작 신호가 생겼거나 직전이 Joining이나 Queued였거나 직전이 Waiting이고 기다림 만료가 아니다. 옆 커넥터에 양보하는 것은 아직 보지 않은 판단이다 |
| `enter_own_b` | `car_b == 'Request' and not off_b and not overcut_b and pre(session_b) != 'Charging' and ((resume_own_b and not start_sig_b) if pre(session_b) == 'Paused' else (power_own_b and (start_sig_b or pre(session_b) in {'Joining', 'Queued'} or (pre(session_b) == 'Waiting' and not wait_over_b))))` | 커넥터 B를 새로 붙이거나 이을 차례인 것. 차가 요구하고 충전 금지(off_b)가 아니고 과전류 차단이 아니고 직전에 충전 중이 아니었다. 그리고 직전이 Paused였으면 재개 가능(resume_own_b)하고 시작 신호가 없다. 직전이 Paused가 아니었으면 고장이 아니고 집 사정이 충전해도 되고(power_own_b), 시작 신호가 생겼거나 직전이 Joining이나 Queued였거나 직전이 Waiting이고 기다림 만료가 아니다. 옆 커넥터에 양보하는 것은 아직 보지 않은 판단이다 |
| `ext_on_a` | `ext_left_a > minute(0)` | 커넥터 A가 정전된 시간만큼 예약 시간을 넘겨 이어서 충전해도 되는 것. 이번 주기의 ext_left_a가 0보다 크다. 그동안은 켜 둔 예약의 시간 안과 똑같이 예약 때문에 끊지 않고 태양광도 보지 않는다 |
| `ext_on_b` | `ext_left_b > minute(0)` | 커넥터 B가 정전된 시간만큼 예약 시간을 넘겨 이어서 충전해도 되는 것. 이번 주기의 ext_left_b가 0보다 크다. 그동안은 켜 둔 예약의 시간 안과 똑같이 예약 때문에 끊지 않고 태양광도 보지 않는다 |
| `fault_end_a` | `pre(fault_a) != 'NoFault' and not cause_a and (reset_press if pre(need_reset_a) else safe_cnt_a > cycle(600))` | 커넥터 A의 고장이 이번 주기에 풀리는 것. 직전에 고장 표시가 있었고 지금 원인이 없으면서, 리셋을 기다리던 중(직전 need_reset_a가 참)이면 리셋 버튼을 새로 눌렀고(reset_press), 아니면 원인이 없어진 첫 주기에서 600주기(1분)가 지났다(이번 주기의 safe_cnt_a가 600보다 큼) |
| `fault_end_b` | `pre(fault_b) != 'NoFault' and not cause_b and (reset_press if pre(need_reset_b) else safe_cnt_b > cycle(600))` | 커넥터 B의 고장이 이번 주기에 풀리는 것. 직전에 고장 표시가 있었고 지금 원인이 없으면서, 리셋을 기다리던 중(직전 need_reset_b가 참)이면 리셋 버튼을 새로 눌렀고(reset_press), 아니면 원인이 없어진 첫 주기에서 600주기(1분)가 지났다(이번 주기의 safe_cnt_b가 600보다 큼) |
| `faulted_a` | `cause_a or reset_back_a or (pre(fault_a) != 'NoFault' and not fault_end_a)` | 커넥터 A가 이번 주기에 고장인 것. 지금 원인이 있거나, 정전 전의 리셋 대기를 되살리는 주기이거나(reset_back_a), 직전에 고장이었고 아직 풀리지 않았다 |
| `faulted_b` | `cause_b or reset_back_b or (pre(fault_b) != 'NoFault' and not fault_end_b)` | 커넥터 B가 이번 주기에 고장인 것. 지금 원인이 있거나, 정전 전의 리셋 대기를 되살리는 주기이거나(reset_back_b), 직전에 고장이었고 아직 풀리지 않았다 |
| `heat_half_a_da` | `max(dA(60), (pre(offer_a_da) if pre(session_a) == 'Charging' else min(cable_use_a_da, min(share_use_a_da, solar_cap_da))) // 2)` | 커넥터 A를 뜨거워서 낮출 때의 상한. 직전에 충전 중이었으면 직전에 내준 전류의 절반, 아니면 이번 주기에 뜨겁지 않았다면 내줬을 전류(cable_use_a_da, share_use_a_da, solar_cap_da 가운데 가장 작은 값)의 절반이다. 0.1A 아래는 버리고, 6.0A보다 작으면 6.0A로 한다 |
| `heat_half_b_da` | `max(dA(60), (pre(offer_b_da) if pre(session_b) == 'Charging' else min(cable_use_b_da, min(share_use_b_da, solar_cap_da))) // 2)` | 커넥터 B를 뜨거워서 낮출 때의 상한. 직전에 충전 중이었으면 직전에 내준 전류의 절반, 아니면 이번 주기에 뜨겁지 않았다면 내줬을 전류(cable_use_b_da, share_use_b_da, solar_cap_da 가운데 가장 작은 값)의 절반이다. 0.1A 아래는 버리고, 6.0A보다 작으면 6.0A로 한다 |
| `hold_left_a` | `cycle(6000) if refill_a else max(pre(hold_cnt_a) - cycle(1), cycle(0))` | 이번 주기에 커넥터 A의 차례까지 남은 주기 수. refill_a이면 6000(10분), 아니면 직전 hold_cnt_a에서 1을 뺀 값(0보다 작아지지 않음) |
| `hold_left_b` | `cycle(6000) if refill_b else max(pre(hold_cnt_b) - cycle(1), cycle(0))` | 이번 주기에 커넥터 B의 차례까지 남은 주기 수. refill_b이면 6000(10분), 아니면 직전 hold_cnt_b에서 1을 뺀 값(0보다 작아지지 않음) |
| `home_known` | `home_bad_cnt <= cycle(600)` | 집 전류를 아는 것. 이번 주기까지 센 home_bad_cnt가 600(60초) 이하이다. 곧 이번 주기나 지난 60초 안에 정상값이 있었다 |
| `home_limit_use_da` | `dA(200) if home_limit_da < dA(100) else home_limit_da` | 실제로 쓰는 집 한도. home_limit_da가 100(10.0A)보다 작으면 200(20.0A)이고, 아니면 home_limit_da 그대로이다 |
| `home_load_ok` | `home_load_da >= dA(0) and home_load_da <= dA(1000)` | 이번 주기의 집 전류 측정값이 정상 범위(0~1000) 안에 있는 것. 벗어나면 센서 이상이다 |
| `home_rest_a` | `pre(session_a) == 'Charging' and session_a == 'Paused' and home_known and not faulted_a and not enough` | 커넥터 A의 집 사정으로 쉬기 시작함. 직전에 충전 중이었고 이번 주기에 쉬는 상태가 되었는데 센서 이상이 60초를 넘은 탓도 고장(faulted_a) 탓도 아니고, 집에 남는 전류가 6.0A보다 작은(enough가 거짓) 것. 태양광에서 남는 전류만 모자라 끊긴 것은 넣지 않는다 |
| `home_rest_b` | `pre(session_b) == 'Charging' and session_b == 'Paused' and home_known and not faulted_b and not enough` | 커넥터 B의 집 사정으로 쉬기 시작함. 직전에 충전 중이었고 이번 주기에 쉬는 상태가 되었는데 센서 이상이 60초를 넘은 탓도 고장(faulted_b) 탓도 아니고, 집에 남는 전류가 6.0A보다 작은(enough가 거짓) 것. 태양광에서 남는 전류만 모자라 끊긴 것은 넣지 않는다 |
| `home_room_da` | `home_limit_use_da - home_last_da` | 집에 남는 전류. 실제로 쓰는 집 한도에서 이번 주기의 home_last_da를 뺀 값. 집에서 한도보다 더 쓰고 있으면 음수가 된다 |
| `keep_any` | `(pre(session_a) == 'Charging' and session_a == 'Charging') or (pre(session_b) == 'Charging' and session_b == 'Charging')` | 직전부터 계속 충전하는 커넥터가 하나라도 있는 것 |
| `last_offer_da` | `min(pre(home_share_da), max(pre(offer_a_da) if pre(session_a) == 'Charging' else dA(0), pre(offer_b_da) if pre(session_b) == 'Charging' else dA(0)))` | 직전 home_share_da와 직전에 실제로 내준 전류(offer_a_da와 offer_b_da 중 큰 값. 직전에 충전 중이 아니던 커넥터는 0으로 본다. 그래서 시험 전류는 들어가지 않는다) 가운데 작은 값 |
| `later_a` | `both_enter and ((due_a and not due_b) or (both_cut and cut_first_b))` | 두 커넥터가 함께 붙으려 하는데 A가 뒤로 미뤄지는 것. A에만 지켜야 하는 남은 차례가 있거나, 정전으로 끊긴 두 대를 함께 이으려는데(both_cut) B를 먼저 이어야 한다(cut_first_b) |
| `later_b` | `both_enter and not later_a and (due_b or turn_gap > cycle(0))` | 두 커넥터가 함께 붙으려 하는데 B가 뒤로 미뤄지는 것. A가 미뤄지는 경우가 아니고, B에 지켜야 하는 남은 차례가 있거나 둘 사이에 간격을 두어야 한다. 곧 특별한 까닭이 없으면 언제나 A가 먼저이다 |
| `lead_cap_da` | `own_cap_a_da if prio_lead_a else own_cap_b_da` | 한쪽에만 우선이 걸려 나눌 때 우선이 걸린 커넥터가 케이블과 온도 때문에 넘지 못하는 전류. 그 커넥터의 own_cap_a_da나 own_cap_b_da이다. prio_split일 때만 쓴다 |
| `lock_back_a` | `card_back_a and (saved_lamp_a == 'LampCharging' or (saved_lamp_a == 'LampDone' and saved_fault_a == 'NoFault'))` | 커넥터 A에서 정전 전의 잠금을 되살리는 주기인 것. 카드 인증을 되살리는 주기(card_back_a)이고, 정전 직전의 표시등이 충전 중이었거나, 고장 표시 없이 완료였다. 기다리는 중이나 꽂혀 있음이었으면 충전한 적이 있는지 알 수 없으므로 되살리지 않는다 |
| `lock_back_b` | `card_back_b and (saved_lamp_b == 'LampCharging' or (saved_lamp_b == 'LampDone' and saved_fault_b == 'NoFault'))` | 커넥터 B에서 정전 전의 잠금을 되살리는 주기인 것. 카드 인증을 되살리는 주기(card_back_b)이고, 정전 직전의 표시등이 충전 중이었거나, 고장 표시 없이 완료였다. 기다리는 중이나 꽂혀 있음이었으면 충전한 적이 있는지 알 수 없으므로 되살리지 않는다 |
| `low_base_da` | `pre(low_share_da) if (pre(prio_lead_a) and prio_lead_a) or (pre(prio_lead_b) and prio_lead_b) else last_offer_da` | low_share_da의 출발값. 직전에도 같은 커넥터에만 우선이 걸려 나눴으면 직전 low_share_da, 아니면 last_offer_da이다 |
| `low_cable_da` | `cable_b_da if prio_lead_a else cable_a_da` | 한쪽에만 우선이 걸려 나눌 때 우선이 걸리지 않은 커넥터의 케이블 값. prio_split일 때만 쓴다 |
| `low_floor_da` | `min(low_base_da, dA(60))` | 한쪽에만 우선이 걸려 나눌 때, 우선이 걸린 쪽의 전류가 아직 오르는 중이어도 우선이 걸리지 않은 쪽을 그보다 더 낮추지는 않는 전류. low_base_da와 6.0A 중 작은 값이다. prio_split일 때만 쓴다 |
| `low_goal_da` | `min(home_room_da // 3, min(low_cable_da, low_sun_da))` | 한쪽에만 우선이 걸려 나눌 때 우선이 걸리지 않은 커넥터에 남겨 두는 전류. 집에 남는 전류의 3분의 1(0.1A 아래는 버림)과 그 커넥터의 케이블 값과 태양광 한계(low_sun_da) 가운데 가장 작은 값이다. 나머지는 모두 우선이 걸린 커넥터의 몫이 된다. 우선이 걸린 커넥터가 그만큼 다 못 쓰면 low_max_da대로 다른 커넥터가 더 쓴다. prio_split일 때만 쓴다 |
| `low_goes_on` | `(pre(prio_lead_a) and not prio_lead_a and session_b == 'Charging' and pre(session_b) == 'Charging') or (pre(prio_lead_b) and not prio_lead_b and session_a == 'Charging' and pre(session_a) == 'Charging')` | 직전에는 한쪽에만 우선이 걸려 나눴는데 이번 주기부터 그 커넥터의 우선으로 나누지 않고, 우선이 걸려 있지 않던 쪽이 계속 충전하는 것. 우선이 걸렸던 쪽이 끝나거나 쉬게 된 때와, 우선이 다른 쪽으로 옮겨 간 때이다 |
| `low_keep` | `(pre(session_b) == 'Charging' and session_b == 'Charging') if prio_lead_a else (pre(session_a) == 'Charging' and session_a == 'Charging')` | 한쪽에만 우선이 걸려 나눌 때 우선이 걸리지 않은 커넥터가 직전부터 계속 충전하고 있는 것. prio_split일 때만 쓴다 |
| `low_max_da` | `min(low_sun_da, home_room_da - lead_cap_da if home_share_da >= lead_cap_da else min(max(home_room_da // 3, home_room_da - lead_cap_da), max(home_share_da // 2, low_floor_da)))` | 한쪽에만 우선이 걸려 나눌 때 우선이 걸리지 않은 커넥터가 지금 쓸 수 있는 최대 전류. 우선이 걸린 쪽의 몫(이번 주기의 home_share_da)이 lead_cap_da 이상이면(케이블이나 온도 때문에 더 못 올라감) 집에 남는 전류에서 lead_cap_da를 뺀 나머지이다. 아니면 home_share_da의 절반과 low_floor_da 중 큰 값이되, 집에 남는 전류의 3분의 1(0.1A 아래는 버림)과 집에 남는 전류에서 lead_cap_da를 뺀 나머지 가운데 큰 값을 넘지 않는다. 어느 쪽이든 low_sun_da를 넘지 않는다 |
| `low_sun_da` | `max(solar_spare_da, dA(60)) if (solar_mode_b if prio_lead_a else solar_mode_a) else dA(320)` | 한쪽에만 우선이 걸려 나눌 때 우선이 걸리지 않은 커넥터가 태양광 때문에 넘지 못하는 전류. 그 커넥터의 태양광 모드가 듣고 있으면 태양광에서 남는 전류와 6.0A 중 큰 값, 아니면 320(제한 없음)이다. prio_split일 때만 쓴다 |
| `may_yield_a` | `prio_now_b or (not solar_mode_a and solar_mode_b and not sched_open_a and not prio_now_a and not ext_on_a)` | 커넥터 A가 커넥터 B에 양보할 수 있는 것. 둘 중 하나이다. 첫째, B에 우선이 걸려 있다(prio_now_b). A가 예약 시간 안이거나 태양광 모드여도 같다. 둘째, B의 태양광 모드가 듣고 있고 A의 것은 듣고 있지 않으며, A가 켜 둔 예약의 시간 안도, 정전된 시간만큼 예약을 이어 주는 중(ext_on_a)도, 우선도 아니다 |
| `may_yield_b` | `prio_now_a or (not solar_mode_b and solar_mode_a and not sched_open_b and not prio_now_b and not ext_on_b)` | 커넥터 B가 커넥터 A에 양보할 수 있는 것. 둘 중 하나이다. 첫째, A에 우선이 걸려 있다(prio_now_a). B가 예약 시간 안이거나 태양광 모드여도 같다. 둘째, A의 태양광 모드가 듣고 있고 B의 것은 듣고 있지 않으며, B가 켜 둔 예약의 시간 안도, 정전된 시간만큼 예약을 이어 주는 중(ext_on_b)도, 우선도 아니다 |
| `miss_new_a` | `need_reset_a and sched_open_a and not pre(sched_prev_a) and not (cut_open_a and outage_min < cut_left_a)` | 커넥터 A가 리셋을 기다리는 동안 예약 시작 시각이 막 지나간 것. 이번 주기에 리셋을 기다리고, 켜 둔 예약의 시간 안이고, 직전 주기는 켜 둔 예약의 시간 안이 아니었다. 정전 전의 리셋 대기를 되살리는 첫 주기에는, 정전이 시작된 시각이 켜 둔 예약의 시간 안이었고(cut_open_a) 그 예약 시간이 끝나기 전에 전원이 들어왔으면(outage_min이 cut_left_a보다 작음) 지나간 것으로 보지 않는다. 리셋을 기다리는 동안 예약을 켠 순간 이미 예약 시간 안인 것도 들어간다 |
| `miss_new_b` | `need_reset_b and sched_open_b and not pre(sched_prev_b) and not (cut_open_b and outage_min < cut_left_b)` | 커넥터 B가 리셋을 기다리는 동안 예약 시작 시각이 막 지나간 것. 이번 주기에 리셋을 기다리고, 켜 둔 예약의 시간 안이고, 직전 주기는 켜 둔 예약의 시간 안이 아니었다. 정전 전의 리셋 대기를 되살리는 첫 주기에는, 정전이 시작된 시각이 켜 둔 예약의 시간 안이었고(cut_open_b) 그 예약 시간이 끝나기 전에 전원이 들어왔으면(outage_min이 cut_left_b보다 작음) 지나간 것으로 보지 않는다. 리셋을 기다리는 동안 예약을 켠 순간 이미 예약 시간 안인 것도 들어간다 |
| `need_card_a` | `(plugged_a or (car_a == 'Full' and (sched_on_a or car_b == 'NoCar' or auth_live_b))) and not auth_live_a` | 커넥터 A에 카드를 기다리는 차가 있는 것. A에 유효한 인증(auth_live_a)이 없고, 차가 꽂혀 있고 다 찬 상태가 아니거나(plugged_a), 다 찼지만 예약이 켜져 있거나 인증 없는 차가 그 차 하나뿐이다. 하나뿐이라는 것은 커넥터 B에 차가 없거나 유효한 인증(auth_live_b)이 있다는 뜻이다 |
| `need_card_b` | `(plugged_b or (car_b == 'Full' and (sched_on_b or car_a == 'NoCar' or auth_live_a))) and not auth_live_b` | 커넥터 B에 카드를 기다리는 차가 있는 것. B에 유효한 인증(auth_live_b)이 없고, 차가 꽂혀 있고 다 찬 상태가 아니거나(plugged_b), 다 찼지만 예약이 켜져 있거나 인증 없는 차가 그 차 하나뿐이다. 하나뿐이라는 것은 커넥터 A에 차가 없거나 유효한 인증(auth_live_a)이 있다는 뜻이다 |
| `need_yield_a` | `(prio_now_b and not prio_room_b) or (may_yield_a and not prio_now_b and home_room_da < dA(120) and sun_cnt >= cycle(600))` | 커넥터 A가 커넥터 B에 양보해야 할 만큼 전류가 모자란 것. B에 우선이 걸려 있고 A에 6.0A를 줄 수 없거나(prio_room_b가 거짓. 집에 남는 전류가 18.0A보다 작고, B가 케이블이나 온도 때문에 못 쓰고 남는 전류도 6.0A보다 작음), 우선이 아니라 B의 태양광 때문에 양보할 수 있는 때(may_yield_a)로서 집에 남는 전류가 12.0A보다 작고 태양광에서 남는 전류가 6.0A 이상인 상태가 60초 이어졌다 |
| `need_yield_b` | `(prio_now_a and not prio_room_a) or (may_yield_b and not prio_now_a and home_room_da < dA(120) and sun_cnt >= cycle(600))` | 커넥터 B가 커넥터 A에 양보해야 할 만큼 전류가 모자란 것. A에 우선이 걸려 있고 B에 6.0A를 줄 수 없거나(prio_room_a가 거짓. 집에 남는 전류가 18.0A보다 작고, A가 케이블이나 온도 때문에 못 쓰고 남는 전류도 6.0A보다 작음), 우선이 아니라 A의 태양광 때문에 양보할 수 있는 때(may_yield_b)로서 집에 남는 전류가 12.0A보다 작고 태양광에서 남는 전류가 6.0A 이상인 상태가 60초 이어졌다 |
| `new_fault_a` | `cause_a and pre(fault_a) == 'NoFault'` | 커넥터 A에서 고장이 새로 생긴 것. 직전에는 고장 표시가 없었는데 이번 주기에 원인이 있다. 고장 표시가 켜져 있는 동안 원인이 다시 생긴 것은 새 고장이 아니다 |
| `new_fault_b` | `cause_b and pre(fault_b) == 'NoFault'` | 커넥터 B에서 고장이 새로 생긴 것. 직전에는 고장 표시가 없었는데 이번 주기에 원인이 있다. 고장 표시가 켜져 있는 동안 원인이 다시 생긴 것은 새 고장이 아니다 |
| `off_a` | `stop_a or release_a or miss_new_a or sched_block_a or sun_expire_a` | 커넥터 A의 충전 금지. 정지가 듣는 상태이거나(stop_a), 주인이 카드를 대서 멈추는 주기이거나(release_a), 리셋을 기다리는 동안 예약 시작 시각이 막 지나간 주기이거나(miss_new_a), 우선이 걸려 있지 않은 채 켜 둔 예약의 시간 밖이거나(sched_block_a), 태양광만 기다리다 카드를 댄 지 24시간이 된 것(sun_expire_a) |
| `off_b` | `stop_b or release_b or miss_new_b or sched_block_b or sun_expire_b` | 커넥터 B의 충전 금지. 정지가 듣는 상태이거나(stop_b), 주인이 카드를 대서 멈추는 주기이거나(release_b), 리셋을 기다리는 동안 예약 시작 시각이 막 지나간 주기이거나(miss_new_b), 우선이 걸려 있지 않은 채 켜 둔 예약의 시간 밖이거나(sched_block_b), 태양광만 기다리다 카드를 댄 지 24시간이 된 것(sun_expire_b) |
| `over_a` | `meas_a_da > pre(offer_a_da) + dA(10)` | 커넥터 A의 과전류. 이번 주기의 측정 전류가 직전 주기에 차에 내준 전류보다 1.0A 넘게 큰 것. 정확히 1.0A 큰 것은 과전류가 아니다 |
| `over_b` | `meas_b_da > pre(offer_b_da) + dA(10)` | 커넥터 B의 과전류. 이번 주기의 측정 전류가 직전 주기에 차에 내준 전류보다 1.0A 넘게 큰 것. 정확히 1.0A 큰 것은 과전류가 아니다 |
| `overcut_a` | `over_cnt_a > cycle(50)` | 커넥터 A의 과전류 차단. 이번 주기까지 센 over_cnt_a가 50(5초)을 넘은 것, 곧 과전류가 51주기째 이어졌거나 혼자 제 몫을 넘겨 쓴 것(burst_a) |
| `overcut_b` | `over_cnt_b > cycle(50)` | 커넥터 B의 과전류 차단. 이번 주기까지 센 over_cnt_b가 50(5초)을 넘은 것, 곧 과전류가 51주기째 이어졌거나 혼자 제 몫을 넘겨 쓴 것(burst_b) |
| `own_cap_a_da` | `min(cable_a_da, (pre(heat_lim_a_da) if hot_a and pre(hot_a) else min(pre(heat_lim_a_da) + dA(1), dA(320))) if pre(session_a) == 'Charging' else dA(320))` | 커넥터 A가 이번 주기에 케이블과 온도 때문에 넘지 못하는 전류. A의 케이블 값과, 온도 때문에 넘지 못하는 전류 중 작은 값이다. 온도 쪽은 이번 heat_lim_a_da를 정하기 전에 미리 셈한 값으로, 직전에 충전 중이 아니었으면 320, 충전 중이었고 직전에도 이번에도 뜨거우면 직전 heat_lim_a_da 그대로, 충전 중이었고 그렇지 않으면 직전 heat_lim_a_da에 1(0.1A)을 더한 값(최대 320)이다 |
| `own_cap_b_da` | `min(cable_b_da, (pre(heat_lim_b_da) if hot_b and pre(hot_b) else min(pre(heat_lim_b_da) + dA(1), dA(320))) if pre(session_b) == 'Charging' else dA(320))` | 커넥터 B가 이번 주기에 케이블과 온도 때문에 넘지 못하는 전류. B의 케이블 값과, 온도 때문에 넘지 못하는 전류 중 작은 값이다. 온도 쪽은 이번 heat_lim_b_da를 정하기 전에 미리 셈한 값으로, 직전에 충전 중이 아니었으면 320, 충전 중이었고 직전에도 이번에도 뜨거우면 직전 heat_lim_b_da 그대로, 충전 중이었고 그렇지 않으면 직전 heat_lim_b_da에 1(0.1A)을 더한 값(최대 320)이다 |
| `own_stop_a` | `release_a or (stop_btn_a and (pre(lock_a) or pre(fault_rest_a)) and pre(user_a) != 0 and card_id == pre(user_a))` | 커넥터 A를 주인이 스스로 멈추거나 푼 것. 잠겨 있거나 고장 뒤에 받아 둔 시작이 남아 있는 A에 주인 카드를 다시 댔거나(release_a), 잠긴 A에서 주인 카드를 댄 채 정지를 눌렀거나(충전 중이든 쉬는 중이든 같다), 고장 때문에 잠금이 풀린 뒤 아직 다시 충전하지 않은 A(직전 fault_rest_a가 참)에서 주인 카드를 댄 채 정지를 눌렀다 |
| `own_stop_b` | `release_b or (stop_btn_b and (pre(lock_b) or pre(fault_rest_b)) and pre(user_b) != 0 and card_id == pre(user_b))` | 커넥터 B를 주인이 스스로 멈추거나 푼 것. 잠겨 있거나 고장 뒤에 받아 둔 시작이 남아 있는 B에 주인 카드를 다시 댔거나(release_b), 잠긴 B에서 주인 카드를 댄 채 정지를 눌렀거나(충전 중이든 쉬는 중이든 같다), 고장 때문에 잠금이 풀린 뒤 아직 다시 충전하지 않은 B(직전 fault_rest_b가 참)에서 주인 카드를 댄 채 정지를 눌렀다 |
| `passed_min` | `clock_min - pre(clock_seen) + (minute(1440) if clock_min < pre(clock_seen) else minute(0))` | 직전 주기부터 이번 주기까지 clock_min으로 지난 분. 자정을 넘겨 값이 작아졌으면 1440을 더한다 |
| `pend_age` | `cycle(0) if card_new else min(pre(pend_cnt) + cycle(1), cycle(6001))` | 아직 커넥터가 정해지지 않은 카드의 이번 주기 나이. card_new이면 0, 아니면 직전 pend_cnt에 1을 더한 값(최대 6001) |
| `pend_min_now` | `minute(0) if card_new else min(pre(pend_min) + passed_min, minute(1440))` | 아직 커넥터가 정해지지 않은 카드를 댄 때부터 이번 주기까지 clock_min으로 지난 분. card_new이면 0, 아니면 직전 pend_min에 passed_min을 더한 값(최대 1440) |
| `pend_now` | `card_id if card_new else (pre(pend_card) if pend_age <= cycle(6000) else 0)` | 이번 주기에 커넥터를 정할 카드. card_new이면 지금 댄 카드이고, 아니면 댄 지 6000주기(10분)를 넘기지 않은 직전 pend_card이다. 없으면 0 |
| `plugged_a` | `car_a in {'NotReady', 'Request'}` | 커넥터 A의 차가 꽂혀 있고 다 찬 상태는 아닌 것. car_a가 1 또는 2 |
| `plugged_b` | `car_b in {'NotReady', 'Request'}` | 커넥터 B의 차가 꽂혀 있고 다 찬 상태는 아닌 것. car_b가 1 또는 2 |
| `power_back` | `pre(on_cnt) == cycle(0) and saved_ok` | 정전 직전의 기록을 가지고 전원이 들어온 뒤(ctrl_init 뒤) 처음 불린 주기인 것. 정전 전의 상태는 이 주기에만 되살린다 |
| `power_ok_a` | `power_own_a and not yield_a` | 커넥터 A가 고장이 아니고 태양광과 집 사정도 충전해도 되는 것. power_own_a이고, 커넥터 B에 양보하는 중이 아니다(yield_a가 거짓) |
| `power_ok_b` | `power_own_b and not yield_b` | 커넥터 B가 고장이 아니고 태양광과 집 사정도 충전해도 되는 것. power_own_b이고, 커넥터 A에 양보하는 중이 아니다(yield_b가 거짓) |
| `power_own_a` | `not faulted_a and not ((pre(cut_rest_a) or pre(cut_wait_a)) and pre(session_a) != 'Charging' and on_cnt <= cycle(3000)) and not test_shut_a and solar_ok_a and enough and (home_load_ok or (home_known and (pre(session_a) in {'Charging', 'Joining'} or stay_own_b)))` | 커넥터 A가 고장이 아니고 태양광과 집 사정도 충전해도 되는 것. 커넥터 A가 고장이 아니고(faulted_a가 거짓), 정전으로 끊긴 충전을 가지고 있던 차이면(직전 cut_rest_a나 직전 cut_wait_a가 참이고 직전 session_a가 Charging이 아님. 그사이 사람이 멈췄다가 다시 시작을 누른 것도 넣는다) 전원이 들어온 지 5분이 지났고(on_cnt가 3000보다 큼), 시험 때문에 막혀 있지 않고(test_shut_a가 거짓), 태양광 때문에 기다려야 하지 않고(solar_ok_a), 집에 남는 전류가 6.0A 이상이고(enough), 이번 주기의 집 전류 측정값이 정상이다. 단, 직전에 A가 충전 중(Charging)이거나 붙기 전 1초를 기다리는 중(Joining)이었거나, 커넥터 B가 계속 충전하려는 중이면(stay_own_b) 측정값이 이상해도 60초(600주기)까지는 마지막 정상값으로 판단한다. 옆 커넥터에 양보하는 것은 아직 보지 않은 판단이다 |
| `power_own_b` | `not faulted_b and not ((pre(cut_rest_b) or pre(cut_wait_b)) and pre(session_b) != 'Charging' and on_cnt <= cycle(3000)) and not test_shut_b and solar_ok_b and enough and (home_load_ok or (home_known and (pre(session_b) in {'Charging', 'Joining'} or stay_own_a)))` | 커넥터 B가 고장이 아니고 태양광과 집 사정도 충전해도 되는 것. 커넥터 B가 고장이 아니고(faulted_b가 거짓), 정전으로 끊긴 충전을 가지고 있던 차이면(직전 cut_rest_b나 직전 cut_wait_b가 참이고 직전 session_b가 Charging이 아님. 그사이 사람이 멈췄다가 다시 시작을 누른 것도 넣는다) 전원이 들어온 지 5분이 지났고(on_cnt가 3000보다 큼), 시험 때문에 막혀 있지 않고(test_shut_b가 거짓), 태양광 때문에 기다려야 하지 않고(solar_ok_b), 집에 남는 전류가 6.0A 이상이고(enough), 이번 주기의 집 전류 측정값이 정상이다. 단, 직전에 B가 충전 중(Charging)이거나 붙기 전 1초를 기다리는 중(Joining)이었거나, 커넥터 A가 계속 충전하려는 중이면(stay_own_a) 측정값이 이상해도 60초(600주기)까지는 마지막 정상값으로 판단한다. 옆 커넥터에 양보하는 것은 아직 보지 않은 판단이다 |
| `press_a` | `start_ask_a and not pre(start_seen_a) and not faulted_a` | 커넥터 A의 시작 버튼을 새로 누른 것. 커넥터 A가 고장(faulted_a)인 동안 누른 것은 넣지 않는다. 직전 주기에는 없던 시작 요청(start_ask_a)이 이번 주기에 생겼다. 시작 버튼을 새로 눌렀거나, 시작 버튼을 누른 채 정지 버튼을 뗀 순간이다. 계속 누르고 있기만 한 것은 아니다. 카드가 있는지와 예약 시간인지는 보지 않는다 |
| `press_b` | `start_ask_b and not pre(start_seen_b) and not faulted_b` | 커넥터 B의 시작 버튼을 새로 누른 것. 커넥터 B가 고장(faulted_b)인 동안 누른 것은 넣지 않는다. 직전 주기에는 없던 시작 요청(start_ask_b)이 이번 주기에 생겼다. 시작 버튼을 새로 눌렀거나, 시작 버튼을 누른 채 정지 버튼을 뗀 순간이다. 계속 누르고 있기만 한 것은 아니다. 카드가 있는지와 예약 시간인지는 보지 않는다 |
| `prio_new_a` | `prio_btn_a and not pre(prio_seen_a) and not faulted_a and not stop_a and recard_ok_a and (pre(session_a) in {'Waiting', 'Queued', 'Joining', 'Paused', 'Charging'} or (pre(sched_ready_a) and pre(booked_a)))` | 커넥터 A의 우선 충전 버튼을 새로 눌렀고 그 버튼이 듣는 것. 직전 주기에는 눌려 있지 않았고, 고장(faulted_a)도 정지가 듣는 상태(stop_a)도 아니고, 충전이 걸려 있던 차이다. 곧 직전에 충전 중이거나 시작을 받아 기다리거나 쉬는 중이었거나, 예약을 걸어 두고(직전 booked_a) 그 시각을 기다리는 중(직전 sched_ready_a)이었다. 예약 시각을 기다리는 중이고 주인이 카드로 풀었거나 멈춘 뒤이면, 카드를 다시 댄 지 10분을 넘기지 않아야 한다(recard_ok_a) |
| `prio_new_b` | `prio_btn_b and not pre(prio_seen_b) and not faulted_b and not stop_b and recard_ok_b and (pre(session_b) in {'Waiting', 'Queued', 'Joining', 'Paused', 'Charging'} or (pre(sched_ready_b) and pre(booked_b)))` | 커넥터 B의 우선 충전 버튼을 새로 눌렀고 그 버튼이 듣는 것. 직전 주기에는 눌려 있지 않았고, 고장(faulted_b)도 정지가 듣는 상태(stop_b)도 아니고, 충전이 걸려 있던 차이다. 곧 직전에 충전 중이거나 시작을 받아 기다리거나 쉬는 중이었거나, 예약을 걸어 두고(직전 booked_b) 그 시각을 기다리는 중(직전 sched_ready_b)이었다. 예약 시각을 기다리는 중이고 주인이 카드로 풀었거나 멈춘 뒤이면, 카드를 다시 댄 지 10분을 넘기지 않아야 한다(recard_ok_b) |
| `prio_now_a` | `not need_reset_a and (prio_new_a or (pre(prio_a) and not prio_new_b) or (cut_back_a and saved_prio_a))` | 이번 주기에 커넥터 A를 우선으로 다루는 것. 리셋을 기다리는 중(need_reset_a)이 아니면서, 이번 주기에 A의 우선 버튼이 들었거나(prio_new_a), 직전에 A에 우선이 걸려 있었고(직전 prio_a) 이번 주기에 B의 우선 버튼이 듣지 않았다. 곧 나중에 누른 쪽만 우선이고 먼저 걸렸던 쪽은 풀린다. 두 버튼이 바로 같은 주기에 들면 A만 우선이다. 정전 전의 요청을 되살리는 주기(cut_back_a)에는, 정전 직전에 A에 우선이 걸려 있었으면(saved_prio_a) 우선으로 다룬다. 이번 주기에 충전이 끝나면 prio_a는 거짓이 되지만 이것은 그 주기까지 참이다 |
| `prio_now_b` | `not need_reset_b and not prio_new_a and (prio_new_b or pre(prio_b) or (cut_back_b and saved_prio_b))` | 이번 주기에 커넥터 B를 우선으로 다루는 것. 리셋을 기다리는 중(need_reset_b)이 아니고 이번 주기에 A의 우선 버튼이 듣지 않았으면서(prio_new_a가 거짓), 이번 주기에 B의 우선 버튼이 들었거나(prio_new_b) 직전에 B에 우선이 걸려 있었다(직전 prio_b). 곧 나중에 누른 쪽만 우선이고 먼저 걸렸던 쪽은 풀린다. 두 버튼이 바로 같은 주기에 들면 A만 우선이다. 정전 전의 요청을 되살리는 주기(cut_back_b)에는, 정전 직전에 B에 우선이 걸려 있었으면(saved_prio_b) 우선으로 다룬다. 이번 주기에 충전이 끝나면 prio_b는 거짓이 되지만 이것은 그 주기까지 참이다 |
| `prio_room_a` | `home_room_da >= dA(180) or home_room_da - own_cap_a_da >= dA(60)` | 커넥터 A에 우선이 걸려 있을 때 커넥터 B에도 6.0A 이상을 줄 수 있는 것. 집에 남는 전류가 18.0A 이상이거나(두 배로 나눠도 B에 6.0A), A가 케이블이나 온도 때문에 못 쓰고 남는 전류(집에 남는 전류에서 own_cap_a_da를 뺀 값)가 6.0A 이상이다 |
| `prio_room_b` | `home_room_da >= dA(180) or home_room_da - own_cap_b_da >= dA(60)` | 커넥터 B에 우선이 걸려 있을 때 커넥터 A에도 6.0A 이상을 줄 수 있는 것. 집에 남는 전류가 18.0A 이상이거나(두 배로 나눠도 A에 6.0A), B가 케이블이나 온도 때문에 못 쓰고 남는 전류(집에 남는 전류에서 own_cap_b_da를 뺀 값)가 6.0A 이상이다 |
| `prio_split` | `prio_lead_a or prio_lead_b` | 두 커넥터가 전류를 나눠 쓰는데 한쪽에 우선이 걸려 있고, 다른 쪽에도 6.0A 이상을 줄 수 있는 것(prio_lead_a이거나 prio_lead_b). 아니면 거짓이고, 나눠 쓰면 똑같이 나눈다 |
| `recard_ok_a` | `not pre(self_stop_a) or tap_age_a <= cycle(6000) or pre(session_a) not in {'Idle', 'Done'}` | 커넥터 A에서 시작 버튼이 들어도 되는 것. 직전에 주인이 멈춘 상태(self_stop_a)가 아니었거나, 멈춘 뒤 주인 카드를 다시 댄 지 6000주기(10분)를 넘기지 않았거나, 직전에 이미 받은 시작이 있어(직전 session_a가 Idle도 Done도 아님) 새로 시작하는 것이 아니다 |
| `recard_ok_b` | `not pre(self_stop_b) or tap_age_b <= cycle(6000) or pre(session_b) not in {'Idle', 'Done'}` | 커넥터 B에서 시작 버튼이 들어도 되는 것. 직전에 주인이 멈춘 상태(self_stop_b)가 아니었거나, 멈춘 뒤 주인 카드를 다시 댄 지 6000주기(10분)를 넘기지 않았거나, 직전에 이미 받은 시작이 있어(직전 session_b가 Idle도 Done도 아님) 새로 시작하는 것이 아니다 |
| `refill_a` | `pre(was_full_a) and stay_own_b and start_sig_a and plugged_a and pre(session_a) in {'Idle', 'Done', 'Waiting'} and pre(hold_cnt_a) <= cycle(1)` | 다 찼던 차가 커넥터 A에서 다시 시작하려 하는데 커넥터 B가 계속 충전하려는 중인 것. 직전 was_full_a가 참이고, stay_own_b이고, 이번 주기에 시작 신호가 생겼고, 차가 꽂혀 있고(car_a가 1 또는 2), 직전 session_a가 Idle, Done, Waiting 중 하나이고, 이미 세고 있는 차례가 없다(직전 hold_cnt_a가 1 이하) |
| `refill_b` | `pre(was_full_b) and stay_own_a and start_sig_b and plugged_b and pre(session_b) in {'Idle', 'Done', 'Waiting'} and pre(hold_cnt_b) <= cycle(1)` | 다 찼던 차가 커넥터 B에서 다시 시작하려 하는데 커넥터 A가 계속 충전하려는 중인 것. 직전 was_full_b가 참이고, stay_own_a이고, 이번 주기에 시작 신호가 생겼고, 차가 꽂혀 있고(car_b가 1 또는 2), 직전 session_b가 Idle, Done, Waiting 중 하나이고, 이미 세고 있는 차례가 없다(직전 hold_cnt_b가 1 이하) |
| `release_a` | `card_tap and card_id == pre(user_a) and (pre(lock_a) or ((pre(fault_a) != 'NoFault' or pre(fault_rest_a)) and pre(session_a) in {'Waiting', 'Queued', 'Joining', 'Paused'}))` | 커넥터 A의 주인이 카드를 다시 댄 것. 카드를 새로 댔고(card_tap), 그 카드가 A에 인증된 카드(직전 user_a)이다. 그리고 직전에 A가 잠겨 있었거나, 고장 표시가 켜져 있거나(직전 fault_a가 NoFault가 아님) 고장 때문에 잠금이 풀린 뒤 아직 다시 충전하지 않은 채(직전 fault_rest_a가 참), 받아 둔 시작이 있어 기다리거나 쉬는 중(직전 session_a가 Waiting, Queued, Joining, Paused 중 하나)이었다. 이때 멈추거나 취소하고 잠금을 푼다 |
| `release_b` | `card_tap and card_id == pre(user_b) and (pre(lock_b) or ((pre(fault_b) != 'NoFault' or pre(fault_rest_b)) and pre(session_b) in {'Waiting', 'Queued', 'Joining', 'Paused'}))` | 커넥터 B의 주인이 카드를 다시 댄 것. 카드를 새로 댔고(card_tap), 그 카드가 B에 인증된 카드(직전 user_b)이다. 그리고 직전에 B가 잠겨 있었거나, 고장 표시가 켜져 있거나(직전 fault_b가 NoFault가 아님) 고장 때문에 잠금이 풀린 뒤 아직 다시 충전하지 않은 채(직전 fault_rest_b가 참), 받아 둔 시작이 있어 기다리거나 쉬는 중(직전 session_b가 Waiting, Queued, Joining, Paused 중 하나)이었다. 이때 멈추거나 취소하고 잠금을 푼다 |
| `reset_back_a` | `power_back and saved_need_reset_a` | 커넥터 A에서 정전 전의 리셋 대기를 되살리는 주기인 것. 정전 직전의 기록이 있는 첫 주기(power_back)이고, 정전 직전에 리셋을 기다리고 있었다. 차가 꽂혀 있는지는 보지 않는다 |
| `reset_back_b` | `power_back and saved_need_reset_b` | 커넥터 B에서 정전 전의 리셋 대기를 되살리는 주기인 것. 정전 직전의 기록이 있는 첫 주기(power_back)이고, 정전 직전에 리셋을 기다리고 있었다. 차가 꽂혀 있는지는 보지 않는다 |
| `reset_press` | `service_key and reset_btn and not pre(reset_seen)` | 정비 모드에서 리셋 버튼을 새로 누른 것. 이번 주기에 정비 열쇠가 돌려져 있고 리셋 버튼이 눌려 있는데 직전 주기에는 눌려 있지 않았다. 계속 누르고 있기만 한 것과, 누른 채 정비 열쇠를 돌린 것은 아니다 |
| `resume_next_a` | `cycle(0) if test_shut_a else min(pre(resume_cnt_a) + cycle(1), cycle(100)) if pre(session_a) == 'Paused' and home_load_ok and enough else cycle(100) if pre(session_a) != 'Paused' and home_load_ok and enough and (not solar_ok_a or cut_again_a) else cycle(0)` | 커넥터 A에서 이번 주기까지 집 여유가 이어진 주기 수. 양보는 아직 보지 않은 값이다. 시험 때문에 충전할 수 없으면(test_shut_a) 0이다. 아니면, 직전 session_a가 Paused이고 집 전류 측정값이 정상이고 여유가 6.0A 이상이면 직전 resume_cnt_a에 1을 더한 값(최대 100)이고, 직전이 Paused가 아니고 측정값이 정상이고 여유가 6.0A 이상인데 태양광 때문에 기다려야 하거나(solar_ok_a가 거짓) 정전으로 끊긴 충전을 멈췄다가 버튼으로 다시 시작한 주기이면(cut_again_a) 100, 모두 아니면 0이다 |
| `resume_next_b` | `cycle(0) if test_shut_b else min(pre(resume_cnt_b) + cycle(1), cycle(100)) if pre(session_b) == 'Paused' and home_load_ok and enough else cycle(100) if pre(session_b) != 'Paused' and home_load_ok and enough and (not solar_ok_b or cut_again_b) else cycle(0)` | 커넥터 B에서 이번 주기까지 집 여유가 이어진 주기 수. 양보는 아직 보지 않은 값이다. 시험 때문에 충전할 수 없으면(test_shut_b) 0이다. 아니면, 직전 session_b가 Paused이고 집 전류 측정값이 정상이고 여유가 6.0A 이상이면 직전 resume_cnt_b에 1을 더한 값(최대 100)이고, 직전이 Paused가 아니고 측정값이 정상이고 여유가 6.0A 이상인데 태양광 때문에 기다려야 하거나(solar_ok_b가 거짓) 정전으로 끊긴 충전을 멈췄다가 버튼으로 다시 시작한 주기이면(cut_again_b) 100, 모두 아니면 0이다 |
| `resume_ok_a` | `resume_own_a and not yield_a` | 커넥터 A의 재개 가능. resume_own_a이고, 커넥터 B에 양보하는 중이 아니다(yield_a가 거짓) |
| `resume_ok_b` | `resume_own_b and not yield_b` | 커넥터 B의 재개 가능. resume_own_b이고, 커넥터 A에 양보하는 중이 아니다(yield_b가 거짓) |
| `resume_own_a` | `not faulted_a and resume_next_a >= cycle(100) and sun_ready_a and (not pre(long_rest_a) or pre(rest_age1_a) + cycle(1) >= cycle(3000)) and (not pre(cut_rest_a) or on_cnt > cycle(3000))` | 커넥터 A의 재개 가능. 고장(faulted_a)이 아니고, 이번 주기까지 센 resume_next_a(집의 여유가 이어진 시간)가 100(10초)에 이르렀고, 태양광 때문에 더 기다리지 않아도 되고(sun_ready_a), 직전 long_rest_a가 참이면 쉬기 시작한 주기로부터 3000주기(5분) 이상 지났고, 정전으로 끊긴 충전을 잇는 것이면(직전 cut_rest_a가 참) 전원이 들어온 첫 주기에서 3000주기(5분)가 지난 것(on_cnt가 3000보다 큼). 옆 커넥터에 양보하는 것은 아직 보지 않은 판단이다 |
| `resume_own_b` | `not faulted_b and resume_next_b >= cycle(100) and sun_ready_b and (not pre(long_rest_b) or pre(rest_age1_b) + cycle(1) >= cycle(3000)) and (not pre(cut_rest_b) or on_cnt > cycle(3000))` | 커넥터 B의 재개 가능. 고장(faulted_b)이 아니고, 이번 주기까지 센 resume_next_b(집의 여유가 이어진 시간)가 100(10초)에 이르렀고, 태양광 때문에 더 기다리지 않아도 되고(sun_ready_b), 직전 long_rest_b가 참이면 쉬기 시작한 주기로부터 3000주기(5분) 이상 지났고, 정전으로 끊긴 충전을 잇는 것이면(직전 cut_rest_b가 참) 전원이 들어온 첫 주기에서 3000주기(5분)가 지난 것(on_cnt가 3000보다 큼). 옆 커넥터에 양보하는 것은 아직 보지 않은 판단이다 |
| `sched_block_a` | `sched_on_a and not sched_window_a and not prio_now_a and not ext_on_a` | 커넥터 A의 예약이 켜져 있고 지금이 예약 시간 밖인데 우선이 걸려 있지도(prio_now_a), 정전된 시간만큼 이어 주는 중(ext_on_a)도 아닌 것. 이때는 우선 충전 버튼 말고는 무엇을 눌러도 충전하지 않는다. 우선이 걸려 있으면 예약이 없는 것처럼 보므로 예약 시간 밖이어도 거짓이다 |
| `sched_block_b` | `sched_on_b and not sched_window_b and not prio_now_b and not ext_on_b` | 커넥터 B의 예약이 켜져 있고 지금이 예약 시간 밖인데 우선이 걸려 있지도(prio_now_b), 정전된 시간만큼 이어 주는 중(ext_on_b)도 아닌 것. 이때는 우선 충전 버튼 말고는 무엇을 눌러도 충전하지 않는다. 우선이 걸려 있으면 예약이 없는 것처럼 보므로 예약 시간 밖이어도 거짓이다 |
| `sched_due_a` | `sched_live_a and not pre(sched_prev_a)` | 커넥터 A의 예약 시작 시각이 막 된 것. 예약이 살아 있고 직전 주기는 켜 둔 예약의 시간 안이 아니었다. 예약을 켠 순간 이미 예약 시간 안인 것도 들어간다 |
| `sched_due_b` | `sched_live_b and not pre(sched_prev_b)` | 커넥터 B의 예약 시작 시각이 막 된 것. 예약이 살아 있고 직전 주기는 켜 둔 예약의 시간 안이 아니었다. 예약을 켠 순간 이미 예약 시간 안인 것도 들어간다 |
| `sched_live_a` | `sched_open_a and not pre(sched_spent_a) and not skip_back_a and not sched_miss_a and not stop_a and not release_a` | 커넥터 A의 예약이 살아 있는 것. 예약이 켜져 있고 예약 시간 안이며, 직전 sched_spent_a가 거짓이고, 이번 예약 시간에는 시작하지 않기로 했던 것을 되살리는 주기(skip_back_a)가 아니고, 리셋을 기다리다 시작 시각을 놓친 예약 시간이 아니고(sched_miss_a가 거짓), 정지가 듣는 상태(stop_a)가 아니고, 주인이 카드를 대서 멈추는 주기(release_a)가 아니다. 카드가 인증되어 있는지는 보지 않는다 |
| `sched_live_b` | `sched_open_b and not pre(sched_spent_b) and not skip_back_b and not sched_miss_b and not stop_b and not release_b` | 커넥터 B의 예약이 살아 있는 것. 예약이 켜져 있고 예약 시간 안이며, 직전 sched_spent_b가 거짓이고, 이번 예약 시간에는 시작하지 않기로 했던 것을 되살리는 주기(skip_back_b)가 아니고, 리셋을 기다리다 시작 시각을 놓친 예약 시간이 아니고(sched_miss_b가 거짓), 정지가 듣는 상태(stop_b)가 아니고, 주인이 카드를 대서 멈추는 주기(release_b)가 아니다. 카드가 인증되어 있는지는 보지 않는다 |
| `sched_open_a` | `sched_on_a and sched_window_a` | 커넥터 A의 예약이 켜져 있고 지금이 예약 시간 안인 것 |
| `sched_open_b` | `sched_on_b and sched_window_b` | 커넥터 B의 예약이 켜져 있고 지금이 예약 시간 안인 것 |
| `sched_wait_a` | `sched_on_a and not sched_window_a and sched_start_a_min != sched_end_a_min and not sched_spent_a` | 커넥터 A가 예약 시간이 되기를 기다리는 것. 예약이 켜져 있고 예약 시간 밖이며, 시작 시각과 끝 시각이 다르고, 다가오는 예약 시간을 건너뛰기로 하지 않았다(이번 주기의 sched_spent_a가 거짓). session_a가 Idle일 때만 쓰고, 그때는 우선이 걸려 있지 않다 |
| `sched_wait_b` | `sched_on_b and not sched_window_b and sched_start_b_min != sched_end_b_min and not sched_spent_b` | 커넥터 B가 예약 시간이 되기를 기다리는 것. 예약이 켜져 있고 예약 시간 밖이며, 시작 시각과 끝 시각이 다르고, 다가오는 예약 시간을 건너뛰기로 하지 않았다(이번 주기의 sched_spent_b가 거짓). session_b가 Idle일 때만 쓰고, 그때는 우선이 걸려 있지 않다 |
| `sched_window_a` | `(clock_min >= sched_start_a_min and clock_min < sched_end_a_min) if sched_start_a_min <= sched_end_a_min else (clock_min >= sched_start_a_min or clock_min < sched_end_a_min)` | 지금 시각이 커넥터 A의 예약 시간 안인 것. 시작 시각이 된 분부터이고, 끝 시각이 된 분은 들어가지 않는다. 끝 시각이 시작 시각보다 작으면 다음 날 끝 시각까지이다. 두 시각이 같으면 예약 시간이 없다. 예약 설정이 켜져 있는지는 보지 않는다 |
| `sched_window_b` | `(clock_min >= sched_start_b_min and clock_min < sched_end_b_min) if sched_start_b_min <= sched_end_b_min else (clock_min >= sched_start_b_min or clock_min < sched_end_b_min)` | 지금 시각이 커넥터 B의 예약 시간 안인 것. 시작 시각이 된 분부터이고, 끝 시각이 된 분은 들어가지 않는다. 끝 시각이 시작 시각보다 작으면 다음 날 끝 시각까지이다. 두 시각이 같으면 예약 시간이 없다. 예약 설정이 켜져 있는지는 보지 않는다 |
| `share_base_da` | `pre(low_share_da) if low_goes_on else last_offer_da if (pre(session_a) in {'Charging', 'Joining'} and pre(session_b) in {'Charging', 'Joining'} and not split) or (prio_split and not pre(prio_lead_a) and not pre(prio_lead_b)) else pre(home_share_da)` | home_share_da를 올릴 때의 출발값. 보통은 직전 home_share_da이다. 우선이 걸려 있지 않던 쪽이 계속 충전하는데 우선이 끝나거나 그쪽으로 옮겨 왔으면(low_goes_on) 직전 low_share_da이다. 그 밖에, 직전에는 나눠 썼는데 이번 주기부터 아니거나, 이번 주기부터 한쪽에만 우선이 걸려 나누기 시작하면 last_offer_da이다 |
| `share_keep` | `(pre(session_a) == 'Charging' and session_a == 'Charging') if prio_lead_a else (pre(session_b) == 'Charging' and session_b == 'Charging') if prio_lead_b else keep_any` | home_share_da를 받는 커넥터가 직전부터 계속 충전하고 있어, 늘릴 때 1초에 1.0A씩 올려야 하는 것. 한쪽에만 우선이 걸려 나누면 우선이 걸린 커넥터가, 아니면 두 커넥터 중 하나라도 직전부터 계속 충전하는 것이다 |
| `share_max_da` | `home_room_da - low_goal_da if prio_split else home_room_da // 2 if split else home_room_da - test_draw_da` | home_share_da가 지금 가질 수 있는 최대값. 한쪽에만 우선이 걸려 나누면(prio_split) 집에 남는 전류에서 우선이 걸리지 않은 쪽에 남겨 두는 전류(low_goal_da)를 뺀 값으로, 집에 남는 전류의 3분의 2 이상이다. 똑같이 나눠 쓰면 집에 남는 전류의 절반(0.1A 아래는 버림), 나눠 쓰지 않으면 남는 전류에서 옆 커넥터의 시험에 쓰는 전류(test_draw_da)를 뺀 나머지 전부이다. 시험하는 동안 옆 차가 충전하는 것은 집에 남는 전류가 12.0A 이상일 때뿐이라 이 값은 6.0A 이상이다 |
| `share_use_a_da` | `low_share_da if prio_lead_b else home_share_da` | 집에서 커넥터 A가 쓰기로 한 전류. B에만 우선이 걸려 나눠 쓰면(prio_lead_b) low_share_da, 아니면 home_share_da이다 |
| `share_use_b_da` | `low_share_da if prio_lead_a else home_share_da` | 집에서 커넥터 B가 쓰기로 한 전류. A에만 우선이 걸려 나눠 쓰면(prio_lead_a) low_share_da, 아니면 home_share_da이다 |
| `skip_back_a` | `card_back_a and sched_on_a and outage_min < cut_left_a and (saved_lamp_a == 'LampPlugged' or (cut_open_a and saved_lamp_a == 'LampDone'))` | 커넥터 A에서 이번 예약 시간에는 저절로 시작하지 않게 하는 주기인 것. 카드 인증을 되살리는 주기(card_back_a)이고, 예약이 켜져 있고, 정전이 시작된 뒤 처음 오는 예약 끝 시각이 되기 전에 전원이 들어왔으며(outage_min이 cut_left_a보다 작음), 둘 중 하나이다. 정전 직전의 표시등이 꽂혀 있음이었다(그 예약 시간을 건너뛰기로 했거나 그날 밤 충전이 끝난 차). 또는 정전이 시작된 시각이 예약 시간 안이었고(cut_open_a) 표시등이 완료였다 |
| `skip_back_b` | `card_back_b and sched_on_b and outage_min < cut_left_b and (saved_lamp_b == 'LampPlugged' or (cut_open_b and saved_lamp_b == 'LampDone'))` | 커넥터 B에서 이번 예약 시간에는 저절로 시작하지 않게 하는 주기인 것. 카드 인증을 되살리는 주기(card_back_b)이고, 예약이 켜져 있고, 정전이 시작된 뒤 처음 오는 예약 끝 시각이 되기 전에 전원이 들어왔으며(outage_min이 cut_left_b보다 작음), 둘 중 하나이다. 정전 직전의 표시등이 꽂혀 있음이었다(그 예약 시간을 건너뛰기로 했거나 그날 밤 충전이 끝난 차). 또는 정전이 시작된 시각이 예약 시간 안이었고(cut_open_b) 표시등이 완료였다 |
| `solar_enough` | `solar_spare_da >= dA(60)` | 태양광에서 남는 전류가 6.0A 이상인 것. 정확히 6.0A도 충분하다. 한 대에 줄 만큼 남았다는 뜻이다 |
| `solar_max_da` | `dA(320) if not sun_draw_a and not sun_draw_b else max(solar_spare_da // 2 if sun_draw_a and sun_draw_b else solar_spare_da, dA(60))` | 태양광 때문에 커넥터 하나가 지금 넘지 못하는 전류. 태양광을 쓰는 커넥터가 없으면 320이다. 하나이면 태양광에서 남는 전류, 둘이면 그 절반(0.1A 아래는 버림)이고, 어느 쪽이든 6.0A보다 작으면 6.0A이다. 6.0A로 받치는 것은 합쳐서 10분까지 사 온 전기를 보태는 몫이다 |
| `solar_mode_a` | `solar_on_a and not sched_open_a and not prio_now_a and not ext_on_a` | 커넥터 A의 태양광 모드가 듣고 있는 것. 태양광 모드가 켜져 있고, 켜 둔 예약의 시간 안이 아니고, 우선이 걸려 있지 않고(prio_now_a가 거짓), 정전된 시간만큼 예약을 이어 주는 중(ext_on_a)도 아니다. 켜 둔 예약의 시간 안에서는 예약이 먼저라 태양광 모드가 켜져 있어도 듣지 않는다 |
| `solar_mode_b` | `solar_on_b and not sched_open_b and not prio_now_b and not ext_on_b` | 커넥터 B의 태양광 모드가 듣고 있는 것. 태양광 모드가 켜져 있고, 켜 둔 예약의 시간 안이 아니고, 우선이 걸려 있지 않고(prio_now_b가 거짓), 정전된 시간만큼 예약을 이어 주는 중(ext_on_b)도 아니다. 켜 둔 예약의 시간 안에서는 예약이 먼저라 태양광 모드가 켜져 있어도 듣지 않는다 |
| `solar_ok_a` | `not solar_mode_a or (sun_ready_a if pre(session_a) != 'Charging' else (not sun_over_a or (sun_over_b and solar_enough)))` | 커넥터 A가 태양광 때문에 기다리지 않아도 되는 것. 태양광 모드가 듣고 있지 않거나, 다음 둘 중 하나이다. 첫째, 직전에 충전 중이 아니었으면 태양광의 여유가 60초 이어졌다(sun_ready_a. 커넥터 B가 태양광 모드로 충전하던 중이면 12.0A가 기준이다). 둘째, 직전에 충전 중이었으면 10분을 다 쓰지 않았다(sun_over_a가 거짓). 두 커넥터가 모두 10분을 다 쓴 상태이면 태양광에서 남는 전류가 6.0A 이상일 때 A는 남고 B만 쉰다 |
| `solar_ok_b` | `not solar_mode_b or (sun_ready_b if pre(session_b) != 'Charging' else not sun_over_b)` | 커넥터 B가 태양광 때문에 기다리지 않아도 되는 것. 태양광 모드가 듣고 있지 않거나, 다음 둘 중 하나이다. 첫째, 직전에 충전 중이 아니었으면 태양광의 여유가 60초 이어졌다(sun_ready_b. 커넥터 A가 태양광 모드로 충전하던 중이면 12.0A가 기준이다). 둘째, 직전에 충전 중이었으면 10분을 다 쓰지 않았다(sun_over_b가 거짓) |
| `split` | `session_a in {'Charging', 'Joining'} and session_b in {'Charging', 'Joining'}` | 이번 주기에 두 커넥터가 전류를 나눠 쓰는 것. session_a와 session_b가 각각 Charging이나 Joining이다 |
| `start_ask_a` | `start_btn_a and not stop_a` | 커넥터 A의 시작 요청. 시작 버튼이 눌려 있고 정지가 듣는 상태(stop_a)가 아닌 것 |
| `start_ask_b` | `start_btn_b and not stop_b` | 커넥터 B의 시작 요청. 시작 버튼이 눌려 있고 정지가 듣는 상태(stop_b)가 아닌 것 |
| `start_sig_a` | `user_a != 0 and not cut_back_a and not release_a and ((press_a and not sched_block_a and recard_ok_a and not (pre(session_a) == 'Paused' and pre(cut_rest_a))) or (sched_live_a and pre(session_a) in {'Idle', 'Done'}) or (pre(sched_ready_a) and not sched_on_a and not stop_a) or (prio_new_a and prio_now_a and pre(session_a) == 'Idle'))` | 커넥터 A의 시작 신호. 이번 주기에 커넥터 A에 카드가 인증되어 있고(user_a가 0이 아님) 정전 전의 요청을 되살리는 주기(cut_back_a)도 주인이 카드를 대서 멈추는 주기(release_a)도 아니면서, 다음 넷 중 하나이다. 첫째, 버튼: 시작을 새로 눌렀고(press_a), 우선이 걸려 있지 않은 채 켜 둔 예약의 시간 밖인 것(sched_block_a)이 아니고, 주인이 멈춘 뒤이면 카드를 다시 댔고(recard_ok_a), 정전으로 끊긴 충전을 잇기를 기다리며 쉬는 중(직전 session_a가 Paused이고 직전 cut_rest_a가 참)이 아니다. 둘째, 예약: 예약이 살아 있고(sched_live_a) 직전 session_a가 Idle이나 Done이었다. 버튼을 누르지 않아도 된다. 셋째, 예약 끄기: 직전까지 카드가 인증된 차로 예약 시각을 기다리고 있었는데(직전 sched_ready_a) 이번 주기에 예약이 꺼져 있고 정지가 듣는 상태(stop_a)가 아니다. 넷째, 우선: 걸어 둔 예약의 시각을 기다리던 차에서 우선 충전 버튼을 눌러 우선이 걸렸다(prio_new_a이고 prio_now_a이고 직전 session_a가 Idle). 이때도 시작 버튼을 누르지 않아도 된다 |
| `start_sig_b` | `user_b != 0 and not cut_back_b and not release_b and ((press_b and not sched_block_b and recard_ok_b and not (pre(session_b) == 'Paused' and pre(cut_rest_b))) or (sched_live_b and pre(session_b) in {'Idle', 'Done'}) or (pre(sched_ready_b) and not sched_on_b and not stop_b) or (prio_new_b and prio_now_b and pre(session_b) == 'Idle'))` | 커넥터 B의 시작 신호. 이번 주기에 커넥터 B에 카드가 인증되어 있고(user_b가 0이 아님) 정전 전의 요청을 되살리는 주기(cut_back_b)도 주인이 카드를 대서 멈추는 주기(release_b)도 아니면서, 다음 넷 중 하나이다. 첫째, 버튼: 시작을 새로 눌렀고(press_b), 우선이 걸려 있지 않은 채 켜 둔 예약의 시간 밖인 것(sched_block_b)이 아니고, 주인이 멈춘 뒤이면 카드를 다시 댔고(recard_ok_b), 정전으로 끊긴 충전을 잇기를 기다리며 쉬는 중(직전 session_b가 Paused이고 직전 cut_rest_b가 참)이 아니다. 둘째, 예약: 예약이 살아 있고(sched_live_b) 직전 session_b가 Idle이나 Done이었다. 버튼을 누르지 않아도 된다. 셋째, 예약 끄기: 직전까지 카드가 인증된 차로 예약 시각을 기다리고 있었는데(직전 sched_ready_b) 이번 주기에 예약이 꺼져 있고 정지가 듣는 상태(stop_b)가 아니다. 넷째, 우선: 걸어 둔 예약의 시각을 기다리던 차에서 우선 충전 버튼을 눌러 우선이 걸렸다(prio_new_b이고 prio_now_b이고 직전 session_b가 Idle). 이때도 시작 버튼을 누르지 않아도 된다 |
| `stay_a` | `stay_own_a and not yield_a and not test_shut_a` | 커넥터 A가 계속 충전하려는 중. stay_own_a이고, 커넥터 B에 양보하는 중도 아니고(yield_a가 거짓) 시험 때문에 쉬어야 하는 것도 아니다(test_shut_a가 거짓) |
| `stay_b` | `stay_own_b and not yield_b and not test_shut_b` | 커넥터 B가 계속 충전하려는 중. stay_own_b이고, 커넥터 A에 양보하는 중도 아니고(yield_b가 거짓) 시험 때문에 쉬어야 하는 것도 아니다(test_shut_b가 거짓) |
| `stay_own_a` | `pre(session_a) == 'Charging' and car_a == 'Request' and not off_a and not overcut_a and not faulted_a and solar_ok_a` | 커넥터 A가 계속 충전하려는 중. 직전에 충전 중이었고 차가 요구하고 충전 금지(off_a)가 아니고 과전류 차단이 아니고 고장(faulted_a)이 아니고 태양광 때문에 기다려야 하지도 않는다(solar_ok_a). 옆 커넥터에 양보하는 것은 아직 보지 않은 판단이다 |
| `stay_own_b` | `pre(session_b) == 'Charging' and car_b == 'Request' and not off_b and not overcut_b and not faulted_b and solar_ok_b` | 커넥터 B가 계속 충전하려는 중. 직전에 충전 중이었고 차가 요구하고 충전 금지(off_b)가 아니고 과전류 차단이 아니고 고장(faulted_b)이 아니고 태양광 때문에 기다려야 하지도 않는다(solar_ok_b). 옆 커넥터에 양보하는 것은 아직 보지 않은 판단이다 |
| `stop_a` | `stop_btn_a and (pre(session_a) != 'Charging' or card_id == pre(user_a))` | 커넥터 A의 정지 버튼이 듣는 상태. 정지 버튼이 눌려 있고, 직전에 충전 중이 아니었거나 지금 리더에 있는 카드가 A에 인증된 카드(직전 user_a)이다. 곧 충전 중에는 주인 카드를 대고 있을 때만 듣고, 그 밖에는 누가 눌러도 듣는다 |
| `stop_b` | `stop_btn_b and (pre(session_b) != 'Charging' or card_id == pre(user_b))` | 커넥터 B의 정지 버튼이 듣는 상태. 정지 버튼이 눌려 있고, 직전에 충전 중이 아니었거나 지금 리더에 있는 카드가 B에 인증된 카드(직전 user_b)이다. 곧 충전 중에는 주인 카드를 대고 있을 때만 듣고, 그 밖에는 누가 눌러도 듣는다 |
| `sun_draw_a` | `solar_mode_a and session_a in {'Charging', 'Joining'}` | 커넥터 A가 태양광을 쓰는 것. 태양광 모드가 듣고 있고 같은 주기의 session_a가 Charging이나 Joining이다 |
| `sun_draw_b` | `solar_mode_b and session_b in {'Charging', 'Joining'}` | 커넥터 B가 태양광을 쓰는 것. 태양광 모드가 듣고 있고 같은 주기의 session_b가 Charging이나 Joining이다 |
| `sun_expire_a` | `pre(session_a) == 'Paused' and solar_mode_a and (sun_cnt < cycle(600) or (solar_mode_b and pre(session_b) == 'Charging' and car_b == 'Request' and sun_two_cnt < cycle(600))) and not pre(ran_a) and day_age_a >= minute(1440)` | 커넥터 A가 태양광이 모자라 한 번도 충전하지 못하고 기다리기만 한 채 카드를 댄 지 clock_min으로 24시간(1440분)이 된 것. 직전에 쉬는 중이었고, 태양광 모드가 듣고 있고, 태양광에서 남는 전류가 6.0A 이상(태양광 모드가 듣고 있는 커넥터 B가 직전에 충전 중이었고 그 차가 여전히 요구하면 12.0A 이상)인 상태가 아직 600주기(60초) 이어지지 않았고, 지금 인증된 카드로 충전한 적이 없다(직전 ran_a가 거짓) |
| `sun_expire_b` | `pre(session_b) == 'Paused' and solar_mode_b and (sun_cnt < cycle(600) or (solar_mode_a and pre(session_a) == 'Charging' and car_a == 'Request' and sun_two_cnt < cycle(600))) and not pre(ran_b) and day_age_b >= minute(1440)` | 커넥터 B가 태양광이 모자라 한 번도 충전하지 못하고 기다리기만 한 채 카드를 댄 지 clock_min으로 24시간(1440분)이 된 것. 직전에 쉬는 중이었고, 태양광 모드가 듣고 있고, 태양광에서 남는 전류가 6.0A 이상(태양광 모드가 듣고 있는 커넥터 A가 직전에 충전 중이었고 그 차가 여전히 요구하면 12.0A 이상)인 상태가 아직 600주기(60초) 이어지지 않았고, 지금 인증된 카드로 충전한 적이 없다(직전 ran_b가 거짓) |
| `sun_low_a` | `not solar_enough or (sun_user_b and solar_spare_da < dA(120))` | 커넥터 A에 6.0A를 줄 만큼 태양광이 남지 않은 것. 태양광에서 남는 전류가 6.0A보다 작거나, 커넥터 B가 태양광 모드로 충전하던 중이라(sun_user_b) 둘에 6.0A씩 주어야 하는데 12.0A보다 작다 |
| `sun_low_b` | `not solar_enough or (sun_user_a and solar_spare_da < dA(120))` | 커넥터 B에 6.0A를 줄 만큼 태양광이 남지 않은 것. 태양광에서 남는 전류가 6.0A보다 작거나, 커넥터 A가 태양광 모드로 충전하던 중이라(sun_user_a) 둘에 6.0A씩 주어야 하는데 12.0A보다 작다 |
| `sun_one` | `solar_mode_a and solar_mode_b and solar_spare_da < dA(120)` | 두 커넥터의 태양광 모드가 모두 듣고 있는데 태양광에서 남는 전류가 둘에 6.0A씩 줄 수 있는 12.0A보다 작은 것 |
| `sun_over_a` | `solar_mode_a and pre(session_a) == 'Charging' and sun_low_a and solar_low_cnt_a > cycle(6000)` | 커넥터 A가 태양광 모드로 충전하던 중에 태양광이 모자란데, 모자란 채 버틴 시간이 합쳐서 6000주기(10분)를 넘은 것 |
| `sun_over_b` | `solar_mode_b and pre(session_b) == 'Charging' and sun_low_b and solar_low_cnt_b > cycle(6000)` | 커넥터 B가 태양광 모드로 충전하던 중에 태양광이 모자란데, 모자란 채 버틴 시간이 합쳐서 6000주기(10분)를 넘은 것 |
| `sun_ready_a` | `not solar_mode_a or (sun_cnt >= cycle(600) and (not sun_user_b or sun_two_cnt >= cycle(600)))` | 충전하고 있지 않은 커넥터 A를 새로 붙이거나 이을 때 태양광 때문에 더 기다리지 않아도 되는 것. 태양광 모드가 듣고 있지 않거나, 태양광에서 남는 전류가 6.0A 이상인 상태가 600주기(60초) 이어졌다. 커넥터 B가 태양광 모드로 충전하던 중이면(sun_user_b) 12.0A 이상인 상태가 600주기 이어져야 한다 |
| `sun_ready_b` | `not solar_mode_b or (sun_cnt >= cycle(600) and (not sun_user_a or sun_two_cnt >= cycle(600)))` | 충전하고 있지 않은 커넥터 B를 새로 붙이거나 이을 때 태양광 때문에 더 기다리지 않아도 되는 것. 태양광 모드가 듣고 있지 않거나, 태양광에서 남는 전류가 6.0A 이상인 상태가 600주기(60초) 이어졌다. 커넥터 A가 태양광 모드로 충전하던 중이면(sun_user_a) 12.0A 이상인 상태가 600주기 이어져야 한다 |
| `sun_take_a` | `(stay_own_a and power_own_a) or (enter_own_a and (hold_left_a == cycle(0) or join_cnt_a >= cycle(10) or (pre(session_a) == 'Paused' and pre(session_b) == 'Paused' and not pre(was_full_a))))` | 커넥터 A가 이번 주기에 충전을 이어 가거나 붙으려 하는 것. 계속 충전하려 하고 집 사정도 된다(stay_own_a이고 power_own_a). 또는, 새로 붙거나 이을 차례이고(enter_own_a) 지켜야 하는 남은 차례가 없다(hold_left_a가 0이거나, 붙기 전 1초를 다 기다려 join_cnt_a가 10이 되었거나, 직전에 두 커넥터가 모두 쉬는 중이었고 A가 다 찼던 차가 아니다) |
| `sun_take_b` | `(stay_own_b and power_own_b) or (enter_own_b and (hold_left_b == cycle(0) or join_cnt_b >= cycle(10) or (pre(session_b) == 'Paused' and pre(session_a) == 'Paused' and not pre(was_full_b))))` | 커넥터 B가 이번 주기에 충전을 이어 가거나 붙으려 하는 것. 계속 충전하려 하고 집 사정도 된다(stay_own_b이고 power_own_b). 또는, 새로 붙거나 이을 차례이고(enter_own_b) 지켜야 하는 남은 차례가 없다(hold_left_b가 0이거나, 붙기 전 1초를 다 기다려 join_cnt_b가 10이 되었거나, 직전에 두 커넥터가 모두 쉬는 중이었고 B가 다 찼던 차가 아니다) |
| `sun_user_a` | `solar_mode_a and pre(session_a) == 'Charging' and car_a == 'Request' and not off_a and not overcut_a and not faulted_a` | 커넥터 A가 태양광 모드로 충전하던 중이고 태양광 말고는 그만둘 까닭이 없는 것. 태양광 모드가 듣고 있고, 직전에 충전 중이었고, 차가 요구하고, 충전 금지(off_a)도 과전류 차단도 고장(faulted_a)도 아니다 |
| `sun_user_b` | `solar_mode_b and pre(session_b) == 'Charging' and car_b == 'Request' and not off_b and not overcut_b and not faulted_b` | 커넥터 B가 태양광 모드로 충전하던 중이고 태양광 말고는 그만둘 까닭이 없는 것. 태양광 모드가 듣고 있고, 직전에 충전 중이었고, 차가 요구하고, 충전 금지(off_b)도 과전류 차단도 고장(faulted_b)도 아니다 |
| `test_busy_a` | `test_try_a and not test_later_a` | 이번 주기에 커넥터 A가 시험 중인 것. 시험을 시작하거나 이어 갈 수 있고(test_try_a), 두 커넥터를 함께 시험할 전류가 모자라 B에 밀린 것(test_later_a)이 아니다. 시험 전류를 내보내는 중과, 그 전에 옆 차의 전류를 먼저 낮추고 1초를 기다리는 중을 모두 넣는다 |
| `test_busy_b` | `test_try_b and not test_later_b` | 이번 주기에 커넥터 B가 시험 중인 것. 시험을 시작하거나 이어 갈 수 있고(test_try_b), 두 커넥터를 함께 시험할 전류가 모자라 A에 밀린 것(test_later_b)이 아니다. 시험 전류를 내보내는 중과, 그 전에 옆 차의 전류를 먼저 낮추고 1초를 기다리는 중을 모두 넣는다 |
| `test_draw_da` | `(dA(60) if test_busy_a else dA(0)) + (dA(60) if test_busy_b else dA(0))` | 시험에 쓰려고 집에 남는 전류에서 떼어 두는 전류. 시험 중인 커넥터(test_busy_a, test_busy_b)마다 6.0A이다 |
| `test_later_a` | `test_try_a and test_try_b and home_room_da < dA(120) and pre(test_left_b) > cycle(1) and (pre(test_left_a) <= cycle(1) or pre(test_left_b) < pre(test_left_a))` | 두 커넥터를 함께 시험하려는데 집에 남는 전류가 12.0A보다 작아 한쪽만 시험할 수 있고, 먼저 시작한 쪽이 커넥터 B라서 A가 시험하지 못하는 것. 커넥터 B가 시험 전류를 내보내던 중이고(직전 test_left_b가 1보다 큼), A는 내보내던 중이 아니었거나 B보다 남은 시간이 길었다 |
| `test_later_b` | `test_try_a and test_try_b and home_room_da < dA(120) and not test_later_a` | 두 커넥터를 함께 시험하려는데 집에 남는 전류가 12.0A보다 작아 한쪽만 시험할 수 있고, 커넥터 A가 먼저라서 B가 시험하지 못하는 것. 먼저 시작한 쪽을 가릴 수 없으면(두 버튼을 같은 주기에 누름) A가 먼저이다 |
| `test_new_a` | `service_key and test_btn_a and not pre(test_seen_a)` | 정비 모드에서 커넥터 A의 시험 버튼을 새로 누른 것. 이번 주기에 정비 열쇠가 돌려져 있고 시험 버튼이 눌려 있는데 직전 주기에는 시험 버튼이 눌려 있지 않았다 |
| `test_new_b` | `service_key and test_btn_b and not pre(test_seen_b)` | 정비 모드에서 커넥터 B의 시험 버튼을 새로 누른 것. 이번 주기에 정비 열쇠가 돌려져 있고 시험 버튼이 눌려 있는데 직전 주기에는 시험 버튼이 눌려 있지 않았다 |
| `test_shut_a` | `(pre(test_on_a) and pre(session_a) != 'Charging') or test_busy_a or (test_busy_b and home_room_da < dA(120))` | 시험 때문에 커넥터 A에서 충전할 수 없는 것. 직전까지 커넥터 A에서 충전이 아니라 시험 전류를 내보냈거나(시험이 끝난 주기에 바로 충전으로 이어지지 않게 한다), 커넥터 A를 시험하는 중이거나, 커넥터 B를 시험하는 중인데 집에 남는 전류에서 시험 전류 6.0A를 빼면 6.0A가 안 된다. 충전 중이던 차도 이때는 쉰다 |
| `test_shut_b` | `(pre(test_on_b) and pre(session_b) != 'Charging') or test_busy_b or (test_busy_a and home_room_da < dA(120))` | 시험 때문에 커넥터 B에서 충전할 수 없는 것. 직전까지 커넥터 B에서 충전이 아니라 시험 전류를 내보냈거나(시험이 끝난 주기에 바로 충전으로 이어지지 않게 한다), 커넥터 B를 시험하는 중이거나, 커넥터 A를 시험하는 중인데 집에 남는 전류에서 시험 전류 6.0A를 빼면 6.0A가 안 된다. 충전 중이던 차도 이때는 쉰다 |
| `test_try_a` | `(test_new_a or pre(test_wait_a) > cycle(0) or pre(test_left_a) > cycle(1)) and pre(session_a) != 'Charging' and service_key and not stop_btn_a and not faulted_a and home_known and enough` | 커넥터 A에서 시험을 시작하거나 이어 갈 수 있는 것. 시험 버튼을 새로 눌렀거나(test_new_a), 직전에 옆 차의 전류를 낮추고 기다리는 중이었거나, 시험 전류를 내보내는 중이었고 아직 2분을 채우지 않았다(직전 test_left_a가 1보다 큼). 그리고 직전에 커넥터 A가 충전 중이 아니었고, 정비 열쇠가 돌려져 있고, 커넥터 A의 정지 버튼이 눌려 있지 않고, 고장(faulted_a)이 아니고, 집 전류를 알 수 있고(home_known), 집에 남는 전류가 6.0A 이상(enough)이다. 카드, 예약, 태양광, 우선, 차의 상태, 계측기가 쓰는 전류, 정전 뒤 5분은 보지 않는다 |
| `test_try_b` | `(test_new_b or pre(test_wait_b) > cycle(0) or pre(test_left_b) > cycle(1)) and pre(session_b) != 'Charging' and service_key and not stop_btn_b and not faulted_b and home_known and enough` | 커넥터 B에서 시험을 시작하거나 이어 갈 수 있는 것. 시험 버튼을 새로 눌렀거나(test_new_b), 직전에 옆 차의 전류를 낮추고 기다리는 중이었거나, 시험 전류를 내보내는 중이었고 아직 2분을 채우지 않았다(직전 test_left_b가 1보다 큼). 그리고 직전에 커넥터 B가 충전 중이 아니었고, 정비 열쇠가 돌려져 있고, 커넥터 B의 정지 버튼이 눌려 있지 않고, 고장(faulted_b)이 아니고, 집 전류를 알 수 있고(home_known), 집에 남는 전류가 6.0A 이상(enough)이다. 카드, 예약, 태양광, 우선, 차의 상태, 계측기가 쓰는 전류, 정전 뒤 5분은 보지 않는다 |
| `turn_a` | `enter_a and (later_a or (not clear_a and hold_left_a > cycle(10)))` | 커넥터 A가 붙을 차례(enter_a)이지만 커넥터 B 때문에 더 기다려야 하는 것. 둘이 함께 붙으려 해서 뒤로 미뤄졌거나(later_a), 아직 붙일 수 없고(clear_a가 거짓) 남은 차례가 10주기(1초)보다 많다. 마지막 10주기는 B를 낮추고 기다리는 Joining이 맡는다 |
| `turn_b` | `enter_b and (later_b or (not clear_b and hold_left_b > cycle(10)))` | 커넥터 B가 붙을 차례(enter_b)이지만 커넥터 A 때문에 더 기다려야 하는 것. 둘이 함께 붙으려 해서 뒤로 미뤄졌거나(later_b), 아직 붙일 수 없고(clear_b가 거짓) 남은 차례가 10주기(1초)보다 많다. 마지막 10주기는 A를 낮추고 기다리는 Joining이 맡는다 |
| `turn_gap` | `cycle(300) if start_sig_a and start_sig_b else (cycle(100) if sun_one or both_cut or (pre(session_a) == 'Paused' and pre(session_b) == 'Paused' and by_turns) else cycle(0))` | 두 커넥터가 함께 붙으려 할 때 둘 사이에 두는 간격. 이번 주기에 두 커넥터에 모두 시작 신호가 생겼으면 300(30초), 아니고 태양광이 한 대에 줄 만큼만 남았거나(sun_one), 두 대 모두 정전으로 끊긴 충전을 잇는 중이거나(both_cut), 직전에 둘 다 쉬는 중(Paused)이었고 한 대씩 붙이는 때(by_turns)이면 100(10초), 아니면 0(간격을 두지 않음) |
| `wait_over_a` | `wait_cnt_a > cycle(600) and not sched_live_a` | 커넥터 A의 기다림 만료. 이번 주기까지 센 wait_cnt_a가 600(60초)을 넘었고 예약이 살아 있지 않은 것(sched_live_a가 거짓). 예약이 살아 있는 동안에는 시간 제한 없이 차를 기다린다 |
| `wait_over_b` | `wait_cnt_b > cycle(600) and not sched_live_b` | 커넥터 B의 기다림 만료. 이번 주기까지 센 wait_cnt_b가 600(60초)을 넘었고 예약이 살아 있지 않은 것(sched_live_b가 거짓). 예약이 살아 있는 동안에는 시간 제한 없이 차를 기다린다 |
| `yield_a` | `yield_cnt_a > cycle(0)` | 커넥터 A가 우선이 걸렸거나 태양광 모드인 커넥터 B에 집 전류를 모두 내주고 쉬는 것(양보). 이번 주기의 yield_cnt_a가 0보다 크다 |
| `yield_b` | `yield_cnt_b > cycle(0)` | 커넥터 B가 우선이 걸렸거나 태양광 모드인 커넥터 A에 집 전류를 모두 내주고 쉬는 것(양보). 이번 주기의 yield_cnt_b가 0보다 크다 |

## 열거형

### CarState

커넥터에 꽂힌 차의 상태 (controller.h의 car_a, car_b 값)

| 값 | 설명 |
|---|---|
| `NoCar` | 0. 차 없음 |
| `NotReady` | 1. 꽂혀 있으나 아직 전기를 받을 준비가 안 됨 |
| `Request` | 2. 충전을 요구함 |
| `Full` | 3. 다 참 |

### CardMsg

카드 리더의 안내 (controller.h의 card_msg 값)

| 값 | 설명 |
|---|---|
| `NoMsg` | 0. 없음 |
| `Accepted` | 1. 카드를 받아들임 |
| `Rejected` | 2. 카드를 거절함 |

### FaultState

커넥터의 고장 표시 (controller.h의 fault_a, fault_b 값)

| 값 | 설명 |
|---|---|
| `NoFault` | 0. 없음 |
| `Leak` | 1. 누설 |
| `Overheat` | 2. 과열 |

### LampState

커넥터의 표시등 (controller.h의 lamp_a, lamp_b 값)

| 값 | 설명 |
|---|---|
| `LampOff` | 0. 꺼짐 |
| `LampPlugged` | 1. 차가 꽂혀 있음 |
| `LampCharging` | 2. 충전 중 |
| `LampDone` | 3. 완료 |
| `LampWaiting` | 4. 기다리는 중. 차가 준비되기를 기다리거나, 집에 전류 여유가 생기기를 기다리거나, 다른 커넥터의 전류를 낮추고 1초를 기다리거나, 다른 커넥터 때문에 차례를 기다리거나, 걸어 둔 예약의 시간이 되기를 기다리거나, 충전이 멈춘 채 커넥터가 잠겨 있어 시작한 카드를 기다리거나, 고장 때문에 끊긴 충전이 고장이 풀리기를 기다리거나, 태양광 모드인 커넥터가 태양광에서 남는 전류가 6A 이상이 되기를 기다리거나, 정전으로 끊긴 충전을 다시 잇기를 기다림 |

### SessionState

제어기 안에 저장하는 커넥터마다의 충전 진행 상태

| 값 | 설명 |
|---|---|
| `Idle` | 시작되지 않았거나 끝난 상태 |
| `Waiting` | 시작 버튼은 받았고 차가 전기를 요구하기를 기다리는 상태 |
| `Charging` | 차에 전기를 보내는 상태 |
| `Done` | 차가 다 차서 끝난 상태 |
| `Queued` | 충전 요청을 받았고 집 여유도 있지만, 다른 커넥터 때문에 차례를 기다리는 상태. 다른 커넥터의 전류는 아직 낮추지 않았고 전기는 통하지 않는다 |
| `Joining` | 충전 요청을 받았고 집 여유도 있지만, 충전 중인 다른 커넥터에 전류를 낮추라고 알리고 1초를 기다리는 상태. 아직 전기는 통하지 않는다 |
| `Paused` | 충전 요청은 받았지만 집에 남는 전류가 6A가 안 되거나 집 전류를 알 수 없어서 전기를 끊고 쉬는 상태. 여유가 생기고 차가 요구하면 저절로 이어서 충전한다. 커넥터가 고장이라 충전을 끊고 쉬는 것도, 태양광 모드인 커넥터가 태양광에서 남는 전류가 모자라 기다리는 것도, 정전으로 끊긴 충전을 다시 잇기 전에 기다리는 것도 이 상태이다 |


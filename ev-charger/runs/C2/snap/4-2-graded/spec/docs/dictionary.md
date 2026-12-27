<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# 신호 사전

계약에 쓰이는 이름은 모두 여기서 한 번만 정의합니다.

값은 한 단계(레지스터 접근 하나, 명령 하나의 처리, 리셋 같은 사건 하나)가 끝났을 때의 값이고 `pre(x)`는 직전 단계의 값입니다. '대상 …'이나 '살펴보는 …'은 임의로 고른 하나를 뜻하며 단계가 지나도 같은 것을 가리킵니다. 그래서 그렇게 쓴 계약은 모든 대상에서 성립합니다.

## 소유자: input

| 이름 | 형 | 설명 | 출처 |
|---|---|---|---|
| `CableA` | 60..320 0.1A | 커넥터 A에 꽂힌 케이블이 버티는 전류. 입력 `cable_a_da` |  |
| `CableB` | 60..320 0.1A | 커넥터 B에 꽂힌 케이블이 버티는 전류. 입력 `cable_b_da` |  |
| `CarA` | CarState | 커넥터 A에 꽂힌 차의 상태. 입력 `car_a` (0 NoCar, 1 NotReady, 2 Request, 3 Full) |  |
| `CarB` | CarState | 커넥터 B에 꽂힌 차의 상태. 입력 `car_b` (0 NoCar, 1 NotReady, 2 Request, 3 Full) |  |
| `Clock` | 0..1439 분 | 현재 시각. 자정부터 지난 분. 두 커넥터가 함께 쓴다. 입력 `clock_min` |  |
| `HomeLimit` | 0..1000 0.1A | 집 전체(다른 전기 제품과 충전기를 합친 것)에 허용된 전류 한도로 들어온 값. 10.0A(값 100)보다 작으면 믿지 않으므로 계산에는 이 값이 아니라 LimitUse를 쓴다. 입력 `home_limit_da` |  |
| `HomeLoad` | -2147483648..2147483647 0.1A | 충전기(커넥터 A와 B 모두)를 뺀 집 안의 다른 전기 제품이 쓰는 전류의 합. 정상 값은 0~1000이고 센서가 이상하면 이 범위를 벗어난 값이 들어온다. 입력 `home_load_da` |  |
| `MeasA` | 0..400 0.1A | 커넥터 A의 차가 실제로 쓰고 있는 전류의 측정값. 입력 `meas_a_da` |  |
| `MeasB` | 0..400 0.1A | 커넥터 B의 차가 실제로 쓰고 있는 전류의 측정값. 입력 `meas_b_da` |  |
| `SchedBeginA` | 0..1439 분 | 커넥터 A의 예약 시작 시각. 자정부터 지난 분. 입력 `sched_start_a_min` |  |
| `SchedBeginB` | 0..1439 분 | 커넥터 B의 예약 시작 시각. 자정부터 지난 분. 입력 `sched_start_b_min` |  |
| `SchedEndA` | 0..1439 분 | 커넥터 A의 예약 끝 시각. 자정부터 지난 분. 시작 시각보다 작으면 다음 날의 시각이다. 입력 `sched_end_a_min` |  |
| `SchedEndB` | 0..1439 분 | 커넥터 B의 예약 끝 시각. 자정부터 지난 분. 시작 시각보다 작으면 다음 날의 시각이다. 입력 `sched_end_b_min` |  |
| `SchedOnA` | bool | 커넥터 A의 예약이 켜져 있다. 입력 `sched_on_a` (1 참, 0 거짓) |  |
| `SchedOnB` | bool | 커넥터 B의 예약이 켜져 있다. 입력 `sched_on_b` (1 참, 0 거짓) |  |
| `StartBtnA` | bool | 커넥터 A의 시작 버튼이 눌려 있다. 입력 `start_btn_a` (1 참, 0 거짓) |  |
| `StartBtnB` | bool | 커넥터 B의 시작 버튼이 눌려 있다. 입력 `start_btn_b` (1 참, 0 거짓) |  |
| `StopBtnA` | bool | 커넥터 A의 정지 버튼이 눌려 있다. 입력 `stop_btn_a` (1 참, 0 거짓) |  |
| `StopBtnB` | bool | 커넥터 B의 정지 버튼이 눌려 있다. 입력 `stop_btn_b` (1 참, 0 거짓) |  |

## 소유자: system

| 이름 | 형 | 설명 | 출처 | 언급이 없을 때 |
|---|---|---|---|---|
| `AutoReqA` | bool | 커넥터 A의 내부 기억값: 살아 있는 충전 신청이 예약으로 저절로 시작한 것이다. 신청이 끝난 다음 주기에 거짓이 된다. ctrl_init에서 거짓 |  | 없음 (항상 결정됨을 증명) |
| `AutoReqB` | bool | 커넥터 B의 내부 기억값: 살아 있는 충전 신청이 예약으로 저절로 시작한 것이다. 신청이 끝난 다음 주기에 거짓이 된다. ctrl_init에서 거짓 |  | 없음 (항상 결정됨을 증명) |
| `BadCount` | 0..601 주기 | 내부 기억값: 집 전류 센서의 마지막 정상값부터 지난 주기 수. 이번 주기가 정상이면 0이다. 601은 60초를 넘었거나 켜진 뒤 정상값이 한 번도 없었다는 뜻이다. ctrl_init에서 601 |  | 없음 (항상 결정됨을 증명) |
| `Both` | bool | 내부 계산값: 이번 주기에 두 커넥터가 모두 전기를 받을 차례이다(ReadyA와 ReadyB가 모두 참). 한쪽이 10초나 5분을 기다리거나 옆 차에 10분을 양보하는 중이거나, 신청이 없거나, 차가 충전을 요구하지 않으면 거짓이고, 그때 다른 쪽은 혼자일 때와 같다. ctrl_init에서 거짓 |  | 없음 (항상 결정됨을 증명) |
| `DropAgeA` | 0..51 주기 | 커넥터 A의 내부 기억값: 충전 중에 A에 내주는 전류(OfferA)를 마지막으로 낮춘 주기부터 지난 주기 수. 낮춘 주기가 0이다. 51은 5초를 넘었거나, 이번에 전기가 통하기 시작한 뒤 낮춘 적이 없거나, 전기가 통하지 않는다는 뜻이다. ctrl_init에서 51 |  | 없음 (항상 결정됨을 증명) |
| `DropAgeB` | 0..51 주기 | 커넥터 B의 내부 기억값: 충전 중에 B에 내주는 전류(OfferB)를 마지막으로 낮춘 주기부터 지난 주기 수. 낮춘 주기가 0이다. 51은 5초를 넘었거나, 이번에 전기가 통하기 시작한 뒤 낮춘 적이 없거나, 전기가 통하지 않는다는 뜻이다. ctrl_init에서 51 |  | 없음 (항상 결정됨을 증명) |
| `HoldCountA` | 0..100 주기 | 커넥터 A의 내부 기억값: 집 전기가 모자랐던 뒤 전기를 다시 통하게 하기까지 남은 주기 수. 0이면 기다릴 것이 없다. ctrl_init에서 0 |  | 없음 (항상 결정됨을 증명) |
| `HoldCountB` | 0..100 주기 | 커넥터 B의 내부 기억값: 집 전기가 모자랐던 뒤 전기를 다시 통하게 하기까지 남은 주기 수. 0이면 기다릴 것이 없다. ctrl_init에서 0 |  | 없음 (항상 결정됨을 증명) |
| `JoinWait` | 0..300 주기 | 내부 기억값: 둘 다 전기를 받을 차례가 된 뒤 두 번째 릴레이를 붙이기까지 남은 주기 수. 300이나 100이나 10에서 시작해 주기마다 1씩 줄고 0이 된 주기에 두 번째 릴레이가 붙는다. 10 이하이면 먼저 붙은 쪽의 전류를 이미 반으로 낮춘 상태이다. 둘 다 붙어 있거나 둘 다 받을 차례가 아니면 0이다. ctrl_init에서 0 |  | 없음 (항상 결정됨을 증명) |
| `LampA` | LampState | 커넥터 A의 표시등. 출력 `lamp_a` (0 Dark, 1 Plugged, 2 Charging, 3 Done, 4 Waiting) |  | 없음 (항상 결정됨을 증명) |
| `LampB` | LampState | 커넥터 B의 표시등. 출력 `lamp_b` (0 Dark, 1 Plugged, 2 Charging, 3 Done, 4 Waiting) |  | 없음 (항상 결정됨을 증명) |
| `LastLoad` | 0..1000 0.1A | 내부 기억값: 가장 최근의 정상 집 전류 값. 이번 주기의 HomeLoad가 정상이면 그 값이다. 켜진 뒤 정상값이 한 번도 없었으면 뜻이 없다(BadCount가 601이므로 쓰이지 않는다). ctrl_init에서 0 |  | 없음 (항상 결정됨을 증명) |
| `LimitUse` | 100..1000 0.1A | 내부 계산값: 이번 주기의 계산에 쓰는 집 한도. HomeLimit이 10.0A(값 100)보다 작으면 20.0A(값 200)이고, 10.0A 이상이면 HomeLimit 그대로이다. ctrl_init에서 200 |  | 없음 (항상 결정됨을 증명) |
| `LongRestA` | bool | 커넥터 A의 내부 기억값: 여유가 모자라 쉰 것(LackRestA) 가운데 가장 최근의 것이 그때부터 1시간 안에 세 번째 이상이었다. 옆이 충전 중일 때 새로 시작하면(NewBesideA) 거짓이 된다. ctrl_init에서 거짓 |  | 없음 (항상 결정됨을 증명) |
| `LongRestB` | bool | 커넥터 B의 내부 기억값: 여유가 모자라 쉰 것(LackRestB) 가운데 가장 최근의 것이 그때부터 1시간 안에 세 번째 이상이었다. 옆이 충전 중일 때 새로 시작하면(NewBesideB) 거짓이 된다. ctrl_init에서 거짓 |  | 없음 (항상 결정됨을 증명) |
| `OfferA` | 0..320 0.1A | 커넥터 A의 차에 써도 된다고 알려 주는 최대 전류. 0은 전류를 주지 않음. 출력 `offer_a_da` |  | 없음 (항상 결정됨을 증명) |
| `OfferB` | 0..320 0.1A | 커넥터 B의 차에 써도 된다고 알려 주는 최대 전류. 0은 전류를 주지 않음. 출력 `offer_b_da` |  | 없음 (항상 결정됨을 증명) |
| `OverCountA` | 0..51 주기 | 커넥터 A의 내부 기억값: 측정 전류가 내준 전류보다 1.0A 넘게 많은 상태로 이어진 주기 수. ctrl_init에서 0 |  | 없음 (항상 결정됨을 증명) |
| `OverCountB` | 0..51 주기 | 커넥터 B의 내부 기억값: 측정 전류가 내준 전류보다 1.0A 넘게 많은 상태로 이어진 주기 수. ctrl_init에서 0 |  | 없음 (항상 결정됨을 증명) |
| `PausedA` | bool | 커넥터 A의 내부 기억값: 충전하다가 집 전기가 모자라(HomeShort) 쉬는 중이다. 여유가 돌아온 뒤 다시 붙기를 기다리는 동안도 든다. 다시 전기가 통하거나 신청이 끝날 때까지 참이다. 시작한 뒤 아직 한 번도 충전하지 못하고 기다리는 것은 쉬는 중이 아니다. ctrl_init에서 거짓 |  | 없음 (항상 결정됨을 증명) |
| `PausedB` | bool | 커넥터 B의 내부 기억값: 충전하다가 집 전기가 모자라(HomeShort) 쉬는 중이다. 여유가 돌아온 뒤 다시 붙기를 기다리는 동안도 든다. 다시 전기가 통하거나 신청이 끝날 때까지 참이다. 시작한 뒤 아직 한 번도 충전하지 못하고 기다리는 것은 쉬는 중이 아니다. ctrl_init에서 거짓 |  | 없음 (항상 결정됨을 증명) |
| `RelayA` | bool | 커넥터 A의 전원 릴레이가 붙어 전기가 통한다. 출력 `relay_a` (1 참, 0 거짓) |  | 없음 (항상 결정됨을 증명) |
| `RelayB` | bool | 커넥터 B의 전원 릴레이가 붙어 전기가 통한다. 출력 `relay_b` (1 참, 0 거짓) |  | 없음 (항상 결정됨을 증명) |
| `RestAge1A` | 0..36001 주기 | 커넥터 A의 내부 기억값: 지금 꽂힌 차가 가장 최근에 여유가 모자라 쉬기 시작한 때(LackRestA)부터 지난 주기 수. 36001은 1시간을 넘었거나 쉰 적이 없다는 뜻이다. ctrl_init에서 36001 |  | 없음 (항상 결정됨을 증명) |
| `RestAge1B` | 0..36001 주기 | 커넥터 B의 내부 기억값: 지금 꽂힌 차가 가장 최근에 여유가 모자라 쉬기 시작한 때(LackRestB)부터 지난 주기 수. 36001은 1시간을 넘었거나 쉰 적이 없다는 뜻이다. ctrl_init에서 36001 |  | 없음 (항상 결정됨을 증명) |
| `RestAge2A` | 0..36001 주기 | 커넥터 A의 내부 기억값: 지금 꽂힌 차가 가장 최근의 바로 앞 번에 여유가 모자라 쉬기 시작한 때(LackRestA)부터 지난 주기 수. 36001은 1시간을 넘었거나 그런 적이 없다는 뜻이다. ctrl_init에서 36001 |  | 없음 (항상 결정됨을 증명) |
| `RestAge2B` | 0..36001 주기 | 커넥터 B의 내부 기억값: 지금 꽂힌 차가 가장 최근의 바로 앞 번에 여유가 모자라 쉬기 시작한 때(LackRestB)부터 지난 주기 수. 36001은 1시간을 넘었거나 그런 적이 없다는 뜻이다. ctrl_init에서 36001 |  | 없음 (항상 결정됨을 증명) |
| `RoomA` | 0..1000 0.1A | 커넥터 A의 내부 기억값: 이번 주기에 커넥터 A의 차에 쓸 수 있는 몫. 혼자 충전하면 집 여유이고 둘로 나누는 때(Split)에는 똑같이 나눈 몫(Share)이다. 충전 중에 몫이 늘면 1초에 1.0A씩만 따라 올린 값이고(6A보다 낮게 받다가 혼자가 되면 6A까지는 바로 올림), 전기가 통하지 않으면 0이다. ctrl_init에서 0 |  | 없음 (항상 결정됨을 증명) |
| `RoomB` | 0..1000 0.1A | 커넥터 B의 내부 기억값: 이번 주기에 커넥터 B의 차에 쓸 수 있는 몫. 혼자 충전하면 집 여유이고 둘로 나누는 때(Split)에는 똑같이 나눈 몫(Share)이다. 충전 중에 몫이 늘면 1초에 1.0A씩만 따라 올린 값이고(6A보다 낮게 받다가 혼자가 되면 6A까지는 바로 올림), 전기가 통하지 않으면 0이다. ctrl_init에서 0 |  | 없음 (항상 결정됨을 증명) |
| `SchedSeenA` | bool | 커넥터 A의 내부 기억값: 이번 주기가 예약 시간 안이고 차가 꽂혀 있다. 다음 주기에 직전 값으로 써서 저절로 시작할 기회를 이미 썼는지 가린다. 저절로 시작은 예약 시간 안에 차가 꽂혀 있는 첫 주기에만 일어난다. ctrl_init에서 거짓 |  | 없음 (항상 결정됨을 증명) |
| `SchedSeenB` | bool | 커넥터 B의 내부 기억값: 이번 주기가 예약 시간 안이고 차가 꽂혀 있다. 다음 주기에 직전 값으로 써서 저절로 시작할 기회를 이미 썼는지 가린다. 저절로 시작은 예약 시간 안에 차가 꽂혀 있는 첫 주기에만 일어난다. ctrl_init에서 거짓 |  | 없음 (항상 결정됨을 증명) |
| `SchedSkipA` | bool | 커넥터 A의 내부 기억값: 다가오는 예약 시간 한 번을 건너뛴다. 시작 시각을 기다리는 동안 정지 버튼을 새로 누르면 참이 되고, 건너뛴 예약 시간이 끝나거나 차를 뽑거나 예약을 끄면 거짓이 된다. ctrl_init에서 거짓 |  | 없음 (항상 결정됨을 증명) |
| `SchedSkipB` | bool | 커넥터 B의 내부 기억값: 다가오는 예약 시간 한 번을 건너뛴다. 시작 시각을 기다리는 동안 정지 버튼을 새로 누르면 참이 되고, 건너뛴 예약 시간이 끝나거나 차를 뽑거나 예약을 끄면 거짓이 된다. ctrl_init에서 거짓 |  | 없음 (항상 결정됨을 증명) |
| `SessionA` | bool | 커넥터 A의 내부 기억값: 시작 버튼이나 예약으로 받은 충전 신청이 살아 있다. 참이나 거짓으로 하라는 요구사항이 하나도 적용되지 않는 주기에는 직전 값을 그대로 유지한다. ctrl_init에서 거짓 |  | 이전 값 유지 |
| `SessionB` | bool | 커넥터 B의 내부 기억값: 시작 버튼이나 예약으로 받은 충전 신청이 살아 있다. 참이나 거짓으로 하라는 요구사항이 하나도 적용되지 않는 주기에는 직전 값을 그대로 유지한다. ctrl_init에서 거짓 |  | 이전 값 유지 |
| `StartHeldA` | bool | 커넥터 A의 내부 기억값: 이번 주기의 시작 버튼 상태. 다음 주기에 직전 값으로 써서 새로 눌렀는지 가린다. ctrl_init에서 참 |  | 없음 (항상 결정됨을 증명) |
| `StartHeldB` | bool | 커넥터 B의 내부 기억값: 이번 주기의 시작 버튼 상태. 다음 주기에 직전 값으로 써서 새로 눌렀는지 가린다. ctrl_init에서 참 |  | 없음 (항상 결정됨을 증명) |
| `StopHeldA` | bool | 커넥터 A의 내부 기억값: 이번 주기의 정지 버튼 상태. 다음 주기에 직전 값으로 써서 새로 눌렀는지 가린다. ctrl_init에서 거짓 |  | 없음 (항상 결정됨을 증명) |
| `StopHeldB` | bool | 커넥터 B의 내부 기억값: 이번 주기의 정지 버튼 상태. 다음 주기에 직전 값으로 써서 새로 눌렀는지 가린다. ctrl_init에서 거짓 |  | 없음 (항상 결정됨을 증명) |
| `StoppedA` | bool | 커넥터 A의 내부 기억값: 충전 중에 정지 버튼으로 멈췄고 그 정지 버튼이 아직 눌려 있다. 다음 주기에 정지 버튼을 떼면 직전 값으로 써서 다시 시작할지 가린다. ctrl_init에서 거짓 |  | 없음 (항상 결정됨을 증명) |
| `StoppedB` | bool | 커넥터 B의 내부 기억값: 충전 중에 정지 버튼으로 멈췄고 그 정지 버튼이 아직 눌려 있다. 다음 주기에 정지 버튼을 떼면 직전 값으로 써서 다시 시작할지 가린다. ctrl_init에서 거짓 |  | 없음 (항상 결정됨을 증명) |
| `WaitCountA` | 0..601 주기 | 커넥터 A의 내부 기억값: 충전 신청이 살아 있는 채로 차가 준비되기를 기다린 주기 수. 시작한 주기나 차가 준비 안 됨으로 바뀐 주기가 0이다. 차가 준비된 채 집 전기를 기다리는 시간과, 충전하다가 집 전기가 모자라 쉬는 시간(PausedA)과, 예약으로 저절로 시작한 신청(AutoReqA)은 세지 않는다. ctrl_init에서 0 |  | 없음 (항상 결정됨을 증명) |
| `WaitCountB` | 0..601 주기 | 커넥터 B의 내부 기억값: 충전 신청이 살아 있는 채로 차가 준비되기를 기다린 주기 수. 시작한 주기나 차가 준비 안 됨으로 바뀐 주기가 0이다. 차가 준비된 채 집 전기를 기다리는 시간과, 충전하다가 집 전기가 모자라 쉬는 시간(PausedB)과, 예약으로 저절로 시작한 신청(AutoReqB)은 세지 않는다. ctrl_init에서 0 |  | 없음 (항상 결정됨을 증명) |
| `WasFullA` | bool | 커넥터 A의 내부 기억값: 지금 꽂힌 차가 다 찼다고 한 적이 있고 그 뒤 아직 전기가 통하지 않았다. ctrl_init에서 거짓 |  | 없음 (항상 결정됨을 증명) |
| `WasFullB` | bool | 커넥터 B의 내부 기억값: 지금 꽂힌 차가 다 찼다고 한 적이 있고 그 뒤 아직 전기가 통하지 않았다. ctrl_init에서 거짓 |  | 없음 (항상 결정됨을 증명) |
| `YieldCountA` | 0..5990 주기 | 커넥터 A의 내부 기억값: 다 찼던 차가 충전 중인 옆 차에 양보할 남은 주기 수. 0이면 양보하지 않는다. ctrl_init에서 0 |  | 없음 (항상 결정됨을 증명) |
| `YieldCountB` | 0..5990 주기 | 커넥터 B의 내부 기억값: 다 찼던 차가 충전 중인 옆 차에 양보할 남은 주기 수. 0이면 양보하지 않는다. ctrl_init에서 0 |  | 없음 (항상 결정됨을 증명) |

## 정의식

| 이름 | 식 | 설명 |
|---|---|---|
| `AutoStartA` | `SchedWinA and not pre(SchedSeenA) and not pre(SchedSkipA) and not pre(SessionA) and CarA in {'NotReady','Request'} and not StopBtnA` | 예약으로 저절로 시작. 예약 시간 안(SchedWinA)이고, 직전 주기에는 예약 시간 밖이었거나 예약이 꺼져 있었거나 차가 없었고(SchedSeenA의 직전 값이 거짓), 이번 예약 시간을 건너뛰기로 하지 않았고(SchedSkipA의 직전 값이 거짓), 직전 주기에 신청이 없었고, 차가 꽂혀 있으며 다 차지 않았고, 정지 버튼이 눌려 있지 않다. 시각이 되었을 때뿐 아니라 예약 시간 중간에 차를 꽂거나 예약을 켜거나 전원이 들어온 때도 든다 |
| `AutoStartB` | `SchedWinB and not pre(SchedSeenB) and not pre(SchedSkipB) and not pre(SessionB) and CarB in {'NotReady','Request'} and not StopBtnB` | 예약으로 저절로 시작. 예약 시간 안(SchedWinB)이고, 직전 주기에는 예약 시간 밖이었거나 예약이 꺼져 있었거나 차가 없었고(SchedSeenB의 직전 값이 거짓), 이번 예약 시간을 건너뛰기로 하지 않았고(SchedSkipB의 직전 값이 거짓), 직전 주기에 신청이 없었고, 차가 꽂혀 있으며 다 차지 않았고, 정지 버튼이 눌려 있지 않다. 시각이 되었을 때뿐 아니라 예약 시간 중간에 차를 꽂거나 예약을 켜거나 전원이 들어온 때도 든다 |
| `CanRunA` | `SessionA and CarA == 'Request' and not HomeShort and not RestWaitA` | 양보를 빼고 보면 커넥터 A가 전기를 받을 차례이다. 충전 신청이 살아 있고, 차가 충전을 요구하고, 집 전기가 모자라지 않고(HomeShort가 아니고), 다시 붙이기 전의 기다림(RestWaitA: 여유가 10초 이어지기를 기다리는 중이거나 세 번째 이상 쉰 뒤 5분이 지나지 않음)이 남아 있지 않다 |
| `CanRunB` | `SessionB and CarB == 'Request' and not HomeShort and not RestWaitB` | 양보를 빼고 보면 커넥터 B가 전기를 받을 차례이다. 충전 신청이 살아 있고, 차가 충전을 요구하고, 집 전기가 모자라지 않고(HomeShort가 아니고), 다시 붙이기 전의 기다림(RestWaitB: 여유가 10초 이어지기를 기다리는 중이거나 세 번째 이상 쉰 뒤 5분이 지나지 않음)이 남아 있지 않다 |
| `HomeBad` | `HomeLoad < 0 or HomeLoad > 1000` | 집 전류 센서 이상. 이번 주기의 HomeLoad가 정상 범위 0~100.0A(값 0~1000)를 벗어났다 |
| `HomeOverA` | `OverA and pre(RelayB) and pre(DropAgeA) >= 50 and LastLoad + MeasA + MeasB > LimitUse` | 집 한도를 넘기는 과전류. 이번 주기에 커넥터 A의 차가 과전류(OverA: 내준 전류보다 1.0A 넘게 씀)이고, 직전 주기에 커넥터 B에도 전기가 통했고(두 대가 함께 충전 중), A에 내주는 전류를 막 낮춘 것이 아니며(낮춘 주기에서 50주기 뒤까지 5초는 봐주고 51주기째부터이다. DropAgeA의 직전 값이 50 이상), 다른 전기 제품의 전류(LastLoad)와 두 차가 실제로 쓰는 전류를 합친 값이 계산에 쓰는 집 한도(LimitUse)를 넘는다. 정확히 한도와 같으면 넘은 것이 아니다. 한 대만 충전 중이면 해당하지 않는다 |
| `HomeOverB` | `OverB and pre(RelayA) and pre(DropAgeB) >= 50 and LastLoad + MeasB + MeasA > LimitUse` | 집 한도를 넘기는 과전류. 이번 주기에 커넥터 B의 차가 과전류(OverB: 내준 전류보다 1.0A 넘게 씀)이고, 직전 주기에 커넥터 A에도 전기가 통했고(두 대가 함께 충전 중), B에 내주는 전류를 막 낮춘 것이 아니며(낮춘 주기에서 50주기 뒤까지 5초는 봐주고 51주기째부터이다. DropAgeB의 직전 값이 50 이상), 다른 전기 제품의 전류(LastLoad)와 두 차가 실제로 쓰는 전류를 합친 값이 계산에 쓰는 집 한도(LimitUse)를 넘는다. 정확히 한도와 같으면 넘은 것이 아니다. 한 대만 충전 중이면 해당하지 않는다 |
| `HomeRoom` | `LimitUse - LastLoad` | 집 여유. 계산에 쓰는 집 한도(LimitUse)에서 가장 최근의 정상 집 전류 값(LastLoad)을 뺀 값. 두 커넥터가 쓰는 전류는 빼지 않은 값이므로 둘이 나누어 쓴다. 음수일 수 있다 |
| `HomeShort` | `BadCount > 600 or HomeRoom < 60` | 집 전기 모자람. 두 커넥터에 함께 쓰는 하나의 판정이다. 집 여유(HomeRoom)가 6A(값 60)보다 작거나, 센서의 정상값이 60초(600주기) 넘게 없었거나 켜진 뒤 한 번도 없어서 여유를 알 수 없다. 여유가 정확히 6A이면 모자라지 않다. 두 대가 함께 충전할 때도 기준은 6A이다 |
| `LackRestA` | `RestStartA and BadCount <= 600` | 여유가 모자라 쉬기 시작. 쉬기 시작(RestStartA) 가운데 집 여유가 6A보다 작아 끊기는 것이다. 다른 전기 제품이 많이 쓴 때뿐 아니라 집 한도 값이 작아진 때도 든다. 센서의 정상값이 60초(600주기) 넘게 없어서 끊기는 것은 여유와 관계없이 들지 않는다. 1시간에 몇 번 쉬었는지는 이것만 센다 |
| `LackRestB` | `RestStartB and BadCount <= 600` | 여유가 모자라 쉬기 시작. 쉬기 시작(RestStartB) 가운데 집 여유가 6A보다 작아 끊기는 것이다. 다른 전기 제품이 많이 쓴 때뿐 아니라 집 한도 값이 작아진 때도 든다. 센서의 정상값이 60초(600주기) 넘게 없어서 끊기는 것은 여유와 관계없이 들지 않는다. 1시간에 몇 번 쉬었는지는 이것만 센다 |
| `MayRunA` | `not Both or JoinWait == 0 or pre(RelayA) or not pre(RelayB)` | 커넥터 A를 붙이는 순서가 되었다. 다음 가운데 하나라도 맞으면 참이다. (1) 둘 다 전기를 받을 차례인 것이 아니다(Both가 거짓). (2) 두 번째 릴레이를 붙이기까지의 기다림이 끝났다(JoinWait가 0). (3) 직전 주기에 A에 전기가 통했다. (4) 직전 주기에 B에 전기가 통하지 않았다. 둘 다 통하지 않던 때에는 A가 먼저이기 때문이다 |
| `MayRunB` | `not Both or JoinWait == 0 or pre(RelayB)` | 커넥터 B를 붙이는 순서가 되었다. 다음 가운데 하나라도 맞으면 참이다. (1) 둘 다 전기를 받을 차례인 것이 아니다(Both가 거짓). (2) 두 번째 릴레이를 붙이기까지의 기다림이 끝났다(JoinWait가 0). (3) 직전 주기에 B에 전기가 통했다. 둘 다 통하지 않던 때에는 A가 먼저이므로 A의 (4)에 해당하는 조건이 없다 |
| `NewBesideA` | `NewStartA and CarA in {'NotReady','Request'} and pre(RelayB) and CarB == 'Request'` | 옆이 충전 중일 때의 새 시작. 직전 주기에 커넥터 A의 신청이 없었고 커넥터 B에는 전기가 통하고 있었고 B의 차가 이번 주기에도 충전을 요구하며, 이번 주기에 A에서 시작 버튼이나 예약으로 새로 시작했고(NewStartA) A에 차가 꽂혀 있으며 다 차지 않았다 |
| `NewBesideB` | `NewStartB and CarB in {'NotReady','Request'} and pre(RelayA) and CarA == 'Request'` | 옆이 충전 중일 때의 새 시작. 직전 주기에 커넥터 B의 신청이 없었고 커넥터 A에는 전기가 통하고 있었고 A의 차가 이번 주기에도 충전을 요구하며, 이번 주기에 B에서 시작 버튼이나 예약으로 새로 시작했고(NewStartB) B에 차가 꽂혀 있으며 다 차지 않았다 |
| `NewStartA` | `(StartPressA or AutoStartA) and not pre(SessionA)` | 새 시작. 직전 주기에 신청이 없었고 이번 주기에 시작 버튼으로 시작했거나(StartPressA) 예약으로 저절로 시작했다(AutoStartA) |
| `NewStartB` | `(StartPressB or AutoStartB) and not pre(SessionB)` | 새 시작. 직전 주기에 신청이 없었고 이번 주기에 시작 버튼으로 시작했거나(StartPressB) 예약으로 저절로 시작했다(AutoStartB) |
| `OverA` | `pre(RelayA) and MeasA > pre(OfferA) + 10` | 과전류. 직전 주기에 전기가 통했고 이번 주기의 측정 전류가 직전 주기에 내준 전류(OfferA)보다 1.0A(값 10) 넘게 많다. 정확히 1.0A 많은 것은 과전류가 아니다 |
| `OverB` | `pre(RelayB) and MeasB > pre(OfferB) + 10` | 과전류. 직전 주기에 전기가 통했고 이번 주기의 측정 전류가 직전 주기에 내준 전류(OfferB)보다 1.0A(값 10) 넘게 많다. 정확히 1.0A 많은 것은 과전류가 아니다 |
| `OverTripA` | `OverCountA > 50 or HomeOverA` | 과전류 차단 조건. 과전류가 50주기(5초)를 넘겨 51주기째 이어졌거나, 집 한도를 넘기는 과전류(HomeOverA)이다 |
| `OverTripB` | `OverCountB > 50 or HomeOverB` | 과전류 차단 조건. 과전류가 50주기(5초)를 넘겨 51주기째 이어졌거나, 집 한도를 넘기는 과전류(HomeOverB)이다 |
| `ReadyA` | `CanRunA and not YieldingA` | 커넥터 A가 전기를 받을 차례이다. CanRunA(신청이 살아 있고, 차가 충전을 요구하고, 집 전기가 모자라지 않고, 다시 붙이기 전의 기다림이 없음)이고 옆 차에 양보하는 중(YieldingA)이 아니다 |
| `ReadyB` | `CanRunB and not YieldingB` | 커넥터 B가 전기를 받을 차례이다. CanRunB(신청이 살아 있고, 차가 충전을 요구하고, 집 전기가 모자라지 않고, 다시 붙이기 전의 기다림이 없음)이고 옆 차에 양보하는 중(YieldingB)이 아니다 |
| `RestBlockA` | `LongRestA and RestAge1A < 3000` | 길게 쉬는 중. 여유가 모자라 쉰 것(LackRestA)이 최근 1시간 안에 세 번째 이상이고 그렇게 쉬기 시작한 지 3000주기(5분)가 지나지 않았다. 정확히 5분이면 지난 것이다 |
| `RestBlockB` | `LongRestB and RestAge1B < 3000` | 길게 쉬는 중. 여유가 모자라 쉰 것(LackRestB)이 최근 1시간 안에 세 번째 이상이고 그렇게 쉬기 시작한 지 3000주기(5분)가 지나지 않았다. 정확히 5분이면 지난 것이다 |
| `RestCancelA` | `pre(PausedA) and StartPressA` | 쉬는 중의 취소. 직전 주기에 충전하다가 쉬는 중(PausedA)이었는데 이번 주기에 시작(StartPressA)이 일어났다. 이때의 시작은 새 신청이 아니라 취소이다 |
| `RestCancelB` | `pre(PausedB) and StartPressB` | 쉬는 중의 취소. 직전 주기에 충전하다가 쉬는 중(PausedB)이었는데 이번 주기에 시작(StartPressB)이 일어났다. 이때의 시작은 새 신청이 아니라 취소이다 |
| `RestStartA` | `pre(RelayA) and HomeShort and CarA == 'Request' and not StopBtnA and not OverTripA` | 쉬기 시작. 직전 주기에 전기가 통하고 있었는데 이번 주기에 집 전기가 모자라(HomeShort) 끊긴다. 차는 계속 충전을 요구하고, 정지 버튼이나 과전류로 끊기는 것이 아니다. 처음 시작할 때 모자라 기다리는 것은 쉬기 시작이 아니다 |
| `RestStartB` | `pre(RelayB) and HomeShort and CarB == 'Request' and not StopBtnB and not OverTripB` | 쉬기 시작. 직전 주기에 전기가 통하고 있었는데 이번 주기에 집 전기가 모자라(HomeShort) 끊긴다. 차는 계속 충전을 요구하고, 정지 버튼이나 과전류로 끊기는 것이 아니다. 처음 시작할 때 모자라 기다리는 것은 쉬기 시작이 아니다 |
| `RestWaitA` | `HoldCountA > 0 or RestBlockA` | 커넥터 A에 다시 붙이기 전의 기다림이 남아 있다. 여유가 10초 이어지기를 기다리는 중(HoldCountA가 0보다 큼)이거나 길게 쉬는 중(RestBlockA)이다 |
| `RestWaitB` | `HoldCountB > 0 or RestBlockB` | 커넥터 B에 다시 붙이기 전의 기다림이 남아 있다. 여유가 10초 이어지기를 기다리는 중(HoldCountB가 0보다 큼)이거나 길게 쉬는 중(RestBlockB)이다 |
| `RestingA` | `PausedA or RestWaitA` | 커넥터 A가 쉬거나 모자란 뒤의 기다림을 채우는 중이다. 충전하다가 쉬는 중(PausedA)이거나 다시 붙이기 전의 기다림(RestWaitA)이 남아 있다 |
| `RestingB` | `PausedB or RestWaitB` | 커넥터 B가 쉬거나 모자란 뒤의 기다림을 채우는 중이다. 충전하다가 쉬는 중(PausedB)이거나 다시 붙이기 전의 기다림(RestWaitB)이 남아 있다 |
| `SchedArmedA` | `SchedWaitA and not SchedSkipA` | 커넥터 A의 예약이 다가오는 시작 시각에 저절로 시작하려고 기다린다. 예약 시각을 기다리는 때(SchedWaitA)이고 그 예약 시간을 건너뛰기로 하지 않았다(SchedSkipA가 거짓) |
| `SchedArmedB` | `SchedWaitB and not SchedSkipB` | 커넥터 B의 예약이 다가오는 시작 시각에 저절로 시작하려고 기다린다. 예약 시각을 기다리는 때(SchedWaitB)이고 그 예약 시간을 건너뛰기로 하지 않았다(SchedSkipB가 거짓) |
| `SchedOutA` | `SchedOnA and not SchedWinA` | 커넥터 A의 예약 시간 밖. 예약이 켜져 있고 예약 시간 안(SchedWinA)이 아니다 |
| `SchedOutB` | `SchedOnB and not SchedWinB` | 커넥터 B의 예약 시간 밖. 예약이 켜져 있고 예약 시간 안(SchedWinB)이 아니다 |
| `SchedWaitA` | `SchedOutA and SchedBeginA != SchedEndA` | 커넥터 A가 예약 시각을 기다리는 때. 예약 시간 밖(SchedOutA)이고 두 시각이 서로 다르다. 두 시각이 같으면 올 예약 시간이 없으므로 기다리는 때가 아니다 |
| `SchedWaitB` | `SchedOutB and SchedBeginB != SchedEndB` | 커넥터 B가 예약 시각을 기다리는 때. 예약 시간 밖(SchedOutB)이고 두 시각이 서로 다르다. 두 시각이 같으면 올 예약 시간이 없으므로 기다리는 때가 아니다 |
| `SchedWinA` | `SchedOnA and (SchedBeginA <= Clock and Clock < SchedEndA if SchedBeginA <= SchedEndA else Clock >= SchedBeginA or Clock < SchedEndA)` | 커넥터 A의 예약 시간 안. 예약이 켜져 있고 현재 시각이 시작 시각부터 끝 시각 바로 앞까지이다. 시작 시각 정각은 안이고 끝 시각 정각은 밖이다. 끝 시각이 시작 시각보다 작으면 자정을 넘긴다. 두 시각이 같으면 언제나 밖이다 |
| `SchedWinB` | `SchedOnB and (SchedBeginB <= Clock and Clock < SchedEndB if SchedBeginB <= SchedEndB else Clock >= SchedBeginB or Clock < SchedEndB)` | 커넥터 B의 예약 시간 안. 예약이 켜져 있고 현재 시각이 시작 시각부터 끝 시각 바로 앞까지이다. 시작 시각 정각은 안이고 끝 시각 정각은 밖이다. 끝 시각이 시작 시각보다 작으면 자정을 넘긴다. 두 시각이 같으면 언제나 밖이다 |
| `Share` | `min(HomeRoom // 2, min(CableA, CableB)) if Split else HomeRoom` | 한 커넥터의 몫. 둘로 나누는 때(Split)에는 집 여유의 절반(0.1A보다 작은 나머지는 버림)과 두 케이블 값 가운데 가장 작은 값이고, 아니면 집 여유(HomeRoom) 전부이다. 집 여유가 6A 이상 12A 미만이면 절반은 6A보다 작다(3.0~5.9A). 혼자일 때 자기 케이블 값은 OfferA와 OfferB를 정할 때 따로 본다 |
| `SkipEndA` | `pre(SchedSeenA) and not SchedWinA` | 커넥터 A의 예약 시간이 막 끝남. 직전 주기에는 예약 시간 안이고 차가 꽂혀 있었는데(SchedSeenA의 직전 값이 참) 이번 주기는 예약 시간 안이 아니다 |
| `SkipEndB` | `pre(SchedSeenB) and not SchedWinB` | 커넥터 B의 예약 시간이 막 끝남. 직전 주기에는 예약 시간 안이고 차가 꽂혀 있었는데(SchedSeenB의 직전 값이 참) 이번 주기는 예약 시간 안이 아니다 |
| `SkipPressA` | `SchedWaitA and StopBtnA and not pre(StopHeldA)` | 커넥터 A에서 건너뛰기를 누름. 예약 시각을 기다리는 때(SchedWaitA)에 정지 버튼을 새로 눌렀다(이번 주기에 눌려 있고 직전 주기에는 눌려 있지 않았음) |
| `SkipPressB` | `SchedWaitB and StopBtnB and not pre(StopHeldB)` | 커넥터 B에서 건너뛰기를 누름. 예약 시각을 기다리는 때(SchedWaitB)에 정지 버튼을 새로 눌렀다(이번 주기에 눌려 있고 직전 주기에는 눌려 있지 않았음) |
| `Split` | `Both and JoinWait <= 10` | 둘로 나누는 때. 둘 다 전기를 받을 차례이고(Both) 두 번째 릴레이가 이미 붙어 있거나 1초(10주기) 안에 붙는다 |
| `StartPressA` | `StartBtnA and not StopBtnA and (not pre(StartHeldA) or pre(StoppedA))` | 시작. 정지 버튼이 눌려 있지 않은 주기에 시작 버튼이 눌려 있고, 직전 주기에 시작 버튼이 눌려 있지 않았거나(새로 누름) 직전 주기에 StoppedA가 참이었다(충전 중에 정지로 멈춘 뒤 정지 버튼을 뗌). 전원이 들어온 뒤 첫 주기에 이미 눌려 있던 시작 버튼은 시작이 아니다 |
| `StartPressB` | `StartBtnB and not StopBtnB and (not pre(StartHeldB) or pre(StoppedB))` | 시작. 정지 버튼이 눌려 있지 않은 주기에 시작 버튼이 눌려 있고, 직전 주기에 시작 버튼이 눌려 있지 않았거나(새로 누름) 직전 주기에 StoppedB가 참이었다(충전 중에 정지로 멈춘 뒤 정지 버튼을 뗌). 전원이 들어온 뒤 첫 주기에 이미 눌려 있던 시작 버튼은 시작이 아니다 |
| `WaitOverA` | `WaitCountA > 600` | 차가 준비되기를 기다리는 기한 지남. 시작한 주기나 차가 준비 안 됨으로 바뀐 주기부터 600주기(60초)가 지나도록 차가 준비되지 않았다. 정확히 600주기째까지는 기한 안이다 |
| `WaitOverB` | `WaitCountB > 600` | 차가 준비되기를 기다리는 기한 지남. 시작한 주기나 차가 준비 안 됨으로 바뀐 주기부터 600주기(60초)가 지나도록 차가 준비되지 않았다. 정확히 600주기째까지는 기한 안이다 |
| `YieldingA` | `CanRunB and YieldCountA > 0` | 커넥터 A가 옆 차에 양보하는 중이다. 양보할 남은 주기(YieldCountA)가 있고 옆 커넥터 B가 전기를 받을 수 있다(CanRunB). 옆이 끝나거나 멈추어 전기를 받을 수 없으면 남은 양보가 있어도 양보하지 않는다 |
| `YieldingB` | `CanRunA and YieldCountB > 0` | 커넥터 B가 옆 차에 양보하는 중이다. 양보할 남은 주기(YieldCountB)가 있고 옆 커넥터 A가 전기를 받을 수 있다(CanRunA). 옆이 끝나거나 멈추어 전기를 받을 수 없으면 남은 양보가 있어도 양보하지 않는다 |

## 열거형

### CarState

차의 상태. 괄호 안은 인터페이스의 숫자 값

| 값 | 설명 |
|---|---|
| `NoCar` | (0) 차 없음 |
| `NotReady` | (1) 꽂혀 있으나 아직 전기를 받을 준비가 안 됨 |
| `Request` | (2) 충전을 요구함 |
| `Full` | (3) 다 참 |

### LampState

표시등의 상태. 괄호 안은 인터페이스의 숫자 값

| 값 | 설명 |
|---|---|
| `Dark` | (0) 꺼짐 |
| `Plugged` | (1) 차가 꽂혀 있음 |
| `Charging` | (2) 충전 중 |
| `Done` | (3) 완료 |
| `Waiting` | (4) 기다리는 중 |

## 용어

| 용어 | 뜻 |
|---|---|
| 주기 | ctrl_step이 한 번 불리는 100ms. 입력을 읽고 그 입력에 대한 출력을 같은 호출에서 쓴다. 직전 값은 앞 호출이 끝났을 때의 값이다. 입력의 직전 값(앞 호출에 들어온 값)을 쓰는 곳이 있으면 그 값도 기억해 두어야 한다 |

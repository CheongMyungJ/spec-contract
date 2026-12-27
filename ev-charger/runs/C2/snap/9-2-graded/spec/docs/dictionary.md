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
| `CardId` | 0..99 | 충전기에 하나 있는 카드 리더에 지금 대고 있는 카드. 0은 없음, 1~50은 등록된 카드의 번호, 그 밖(99)은 등록되지 않은 카드. 입력 `card_id` |  |
| `Clock` | 0..1439 분 | 현재 시각. 자정부터 지난 분. 두 커넥터가 함께 쓴다. 입력 `clock_min` |  |
| `HomeLimit` | 0..1000 0.1A | 집 전체(다른 전기 제품과 충전기를 합친 것)에 허용된 전류 한도로 들어온 값. 10.0A(값 100)보다 작으면 믿지 않으므로 계산에는 이 값이 아니라 LimitUse를 쓴다. 입력 `home_limit_da` |  |
| `HomeLoad` | -2147483648..2147483647 0.1A | 충전기(커넥터 A와 B 모두)를 뺀 집 안의 다른 전기 제품이 쓰는 전류의 합. 정상 값은 0~1000이고 센서가 이상하면 이 범위를 벗어난 값이 들어온다. 입력 `home_load_da` |  |
| `LeakA` | bool | 커넥터 A의 누설 전류가 감지되었다. 입력 `leak_a` (1 참, 0 거짓) |  |
| `LeakB` | bool | 커넥터 B의 누설 전류가 감지되었다. 입력 `leak_b` (1 참, 0 거짓) |  |
| `MeasA` | 0..400 0.1A | 커넥터 A의 차가 실제로 쓰고 있는 전류의 측정값. 입력 `meas_a_da` |  |
| `MeasB` | 0..400 0.1A | 커넥터 B의 차가 실제로 쓰고 있는 전류의 측정값. 입력 `meas_b_da` |  |
| `OutageMin` | 0..10000 분 | 전기가 끊겨 있던 시간. SavedOk가 참일 때만 뜻이 있다. 전원이 켜진 뒤 첫 주기의 값만 쓴다. 입력 `outage_min` |  |
| `PrioBtnA` | bool | 커넥터 A의 우선 충전 버튼이 눌려 있다. 입력 `prio_btn_a` (1 참, 0 거짓) |  |
| `PrioBtnB` | bool | 커넥터 B의 우선 충전 버튼이 눌려 있다. 입력 `prio_btn_b` (1 참, 0 거짓) |  |
| `ResetBtn` | bool | 충전기에 하나 있는 고장 리셋 버튼이 눌려 있다. 두 커넥터가 함께 쓴다. 입력 `reset_btn` (1 참, 0 거짓) |  |
| `SavedFaultA` | FaultState | 정전 직전 커넥터 A의 고장 표시(출력 fault_a) 값. SavedOk가 참일 때만 뜻이 있고 전원이 켜진 뒤 첫 주기의 값만 쓴다. 입력 `saved_fault_a` (0 NoFault, 1 Leak, 2 Overheat) |  |
| `SavedFaultB` | FaultState | 정전 직전 커넥터 B의 고장 표시(출력 fault_b) 값. SavedOk가 참일 때만 뜻이 있고 전원이 켜진 뒤 첫 주기의 값만 쓴다. 입력 `saved_fault_b` (0 NoFault, 1 Leak, 2 Overheat) |  |
| `SavedLampA` | LampState | 정전 직전 커넥터 A의 표시등(출력 lamp_a) 값. SavedOk가 참일 때만 뜻이 있고 전원이 켜진 뒤 첫 주기의 값만 쓴다. 입력 `saved_lamp_a` (0 Dark, 1 Plugged, 2 Charging, 3 Done, 4 Waiting) |  |
| `SavedLampB` | LampState | 정전 직전 커넥터 B의 표시등(출력 lamp_b) 값. SavedOk가 참일 때만 뜻이 있고 전원이 켜진 뒤 첫 주기의 값만 쓴다. 입력 `saved_lamp_b` (0 Dark, 1 Plugged, 2 Charging, 3 Done, 4 Waiting) |  |
| `SavedNeedResetA` | bool | 정전 직전 커넥터 A가 사람의 리셋을 기다리고 있었다(출력 need_reset_a). SavedOk가 참일 때만 뜻이 있고 전원이 켜진 뒤 첫 주기의 값만 쓴다. 입력 `saved_need_reset_a` (1 참, 0 거짓) |  |
| `SavedNeedResetB` | bool | 정전 직전 커넥터 B가 사람의 리셋을 기다리고 있었다(출력 need_reset_b). SavedOk가 참일 때만 뜻이 있고 전원이 켜진 뒤 첫 주기의 값만 쓴다. 입력 `saved_need_reset_b` (1 참, 0 거짓) |  |
| `SavedOk` | bool | 정전 직전의 기록이 있다. 거짓이면 처음 켰거나 기록이 깨진 것이다. 전원이 켜진 뒤 첫 주기의 값만 쓴다. 입력 `saved_ok` (1 참, 0 거짓) |  |
| `SavedPrioA` | bool | 정전 직전 커넥터 A에 우선 충전이 걸려 있었다(출력 prio_a). SavedOk가 참일 때만 뜻이 있고 전원이 켜진 뒤 첫 주기의 값만 쓴다. 입력 `saved_prio_a` (1 참, 0 거짓) |  |
| `SavedPrioB` | bool | 정전 직전 커넥터 B에 우선 충전이 걸려 있었다(출력 prio_b). SavedOk가 참일 때만 뜻이 있고 전원이 켜진 뒤 첫 주기의 값만 쓴다. 입력 `saved_prio_b` (1 참, 0 거짓) |  |
| `SavedUserA` | 0..50 | 정전 직전 커넥터 A에 등록되어 있던 카드(출력 user_a)의 번호. 0은 없음. SavedOk가 참일 때만 뜻이 있고 전원이 켜진 뒤 첫 주기의 값만 쓴다. 입력 `saved_user_a` |  |
| `SavedUserB` | 0..50 | 정전 직전 커넥터 B에 등록되어 있던 카드(출력 user_b)의 번호. 0은 없음. SavedOk가 참일 때만 뜻이 있고 전원이 켜진 뒤 첫 주기의 값만 쓴다. 입력 `saved_user_b` |  |
| `SchedBeginA` | 0..1439 분 | 커넥터 A의 예약 시작 시각. 자정부터 지난 분. 입력 `sched_start_a_min` |  |
| `SchedBeginB` | 0..1439 분 | 커넥터 B의 예약 시작 시각. 자정부터 지난 분. 입력 `sched_start_b_min` |  |
| `SchedEndA` | 0..1439 분 | 커넥터 A의 예약 끝 시각. 자정부터 지난 분. 시작 시각보다 작으면 다음 날의 시각이다. 입력 `sched_end_a_min` |  |
| `SchedEndB` | 0..1439 분 | 커넥터 B의 예약 끝 시각. 자정부터 지난 분. 시작 시각보다 작으면 다음 날의 시각이다. 입력 `sched_end_b_min` |  |
| `SchedOnA` | bool | 커넥터 A의 예약이 켜져 있다. 입력 `sched_on_a` (1 참, 0 거짓) |  |
| `SchedOnB` | bool | 커넥터 B의 예약이 켜져 있다. 입력 `sched_on_b` (1 참, 0 거짓) |  |
| `SolarOnA` | bool | 커넥터 A의 태양광 모드가 켜져 있다. 입력 `solar_on_a` (1 참, 0 거짓) |  |
| `SolarOnB` | bool | 커넥터 B의 태양광 모드가 켜져 있다. 입력 `solar_on_b` (1 참, 0 거짓) |  |
| `SolarSpare` | 0..500 0.1A | 태양광 발전에서 집 안의 다른 전기 제품이 쓰고 남은 전류. 차에 주는 전류는 빼지 않은 값이므로 태양광 모드인 두 차가 나누어 쓴다. 입력 `solar_spare_da` |  |
| `StartBtnA` | bool | 커넥터 A의 시작 버튼이 눌려 있다. 입력 `start_btn_a` (1 참, 0 거짓) |  |
| `StartBtnB` | bool | 커넥터 B의 시작 버튼이 눌려 있다. 입력 `start_btn_b` (1 참, 0 거짓) |  |
| `StopBtnA` | bool | 커넥터 A의 정지 버튼이 눌려 있다. 입력 `stop_btn_a` (1 참, 0 거짓) |  |
| `StopBtnB` | bool | 커넥터 B의 정지 버튼이 눌려 있다. 입력 `stop_btn_b` (1 참, 0 거짓) |  |
| `TempA` | -400..1500 0.1도 | 커넥터 A의 온도. 입력 `temp_a_dc` |  |
| `TempB` | -400..1500 0.1도 | 커넥터 B의 온도. 입력 `temp_b_dc` |  |

## 소유자: system

| 이름 | 형 | 설명 | 출처 | 언급이 없을 때 |
|---|---|---|---|---|
| `AutoReqA` | bool | 커넥터 A의 내부 기억값: 예약 시간 안이고, 살아 있는 충전 신청이 예약으로 저절로 시작한 것이거나, 정전된 사이에 시작 시각이 지나 저절로 시작하려는 것이거나 우선이 걸린 채 시작 시각을 맞은 것이다. 신청이 끝난 다음 주기나 예약 시간이 끝난 주기에 거짓이 된다. ctrl_init에서 거짓 |  | 없음 (항상 결정됨을 증명) |
| `AutoReqB` | bool | 커넥터 B의 내부 기억값: 예약 시간 안이고, 살아 있는 충전 신청이 예약으로 저절로 시작한 것이거나, 정전된 사이에 시작 시각이 지나 저절로 시작하려는 것이거나 우선이 걸린 채 시작 시각을 맞은 것이다. 신청이 끝난 다음 주기나 예약 시간이 끝난 주기에 거짓이 된다. ctrl_init에서 거짓 |  | 없음 (항상 결정됨을 증명) |
| `BackLeftA` | 0..6000 주기 | 커넥터 A의 내부 기억값: 정전 뒤 이어서 하기를 기다리던 차를 주인이 시작한 카드로 멈춘 뒤, 카드를 다시 대지 않고 시작 버튼만으로 다시 시작할 수 있는 남은 주기 수. 멈춘 주기가 6000(10분)이다. 다시 시작하거나 차를 뽑거나 다 차면 0이다. ctrl_init에서 0 |  | 없음 (항상 결정됨을 증명) |
| `BackLeftB` | 0..6000 주기 | 커넥터 B의 내부 기억값: 정전 뒤 이어서 하기를 기다리던 차를 주인이 시작한 카드로 멈춘 뒤, 카드를 다시 대지 않고 시작 버튼만으로 다시 시작할 수 있는 남은 주기 수. 멈춘 주기가 6000(10분)이다. 다시 시작하거나 차를 뽑거나 다 차면 0이다. ctrl_init에서 0 |  | 없음 (항상 결정됨을 증명) |
| `BackPrioA` | bool | 커넥터 A의 내부 기억값: ResumeBackA가 참이고, 주인이 카드로 멈추기 전에 A에 우선이 걸려 있었다. ctrl_init에서 거짓 |  | 없음 (항상 결정됨을 증명) |
| `BackPrioB` | bool | 커넥터 B의 내부 기억값: ResumeBackB가 참이고, 주인이 카드로 멈추기 전에 B에 우선이 걸려 있었다. ctrl_init에서 거짓 |  | 없음 (항상 결정됨을 증명) |
| `BadCount` | 0..601 주기 | 내부 기억값: 집 전류 센서의 마지막 정상값부터 지난 주기 수. 이번 주기가 정상이면 0이다. 601은 60초를 넘었거나 켜진 뒤 정상값이 한 번도 없었다는 뜻이다. ctrl_init에서 601 |  | 없음 (항상 결정됨을 증명) |
| `BehindA` | bool | 커넥터 A의 내부 기억값: 집 여유가 적어, 태양광으로 충전하거나(YieldSunA) 우선이 걸린(YieldPrioA) 옆 차 B에 전기를 모두 내주고 쉰다. ctrl_init에서 거짓 |  | 없음 (항상 결정됨을 증명) |
| `BehindB` | bool | 커넥터 B의 내부 기억값: 집 여유가 적어, 태양광으로 충전하거나(YieldSunB) 우선이 걸린(YieldPrioB) 옆 차 A에 전기를 모두 내주고 쉰다. ctrl_init에서 거짓 |  | 없음 (항상 결정됨을 증명) |
| `BootAge` | 0..6001 주기 | 내부 기억값: 전원이 켜진 뒤 ctrl_step이 불린 횟수. 첫 주기가 1이고 6001에서 멈춘다. 1에서 3000까지는 전기가 들어온 지 5분이 되지 않은 것이다. ctrl_init에서 0 |  | 없음 (항상 결정됨을 증명) |
| `Both` | bool | 내부 계산값: 이번 주기에 두 커넥터가 모두 전기를 받을 차례이다(ReadyA와 ReadyB가 모두 참). 한쪽이 10초나 5분을 기다리거나 옆 차에 10분을 양보하는 중이거나, 신청이 없거나, 차가 충전을 요구하지 않으면 거짓이고, 그때 다른 쪽은 혼자일 때와 같다. ctrl_init에서 거짓 |  | 없음 (항상 결정됨을 증명) |
| `CardHeld` | 0..99 | 내부 기억값: 이번 주기에 리더에 대고 있는 카드. 다음 주기에 직전 값으로 써서 새로 댄 것인지 가린다. ctrl_init에서 0 |  | 없음 (항상 결정됨을 증명) |
| `CardMsg` | CardMsgState | 카드 리더의 안내. 출력 `card_msg` (0 Silent, 1 Accepted, 2 Rejected) |  | 없음 (항상 결정됨을 증명) |
| `DropAgeA` | 0..51 주기 | 커넥터 A의 내부 기억값: 충전 중에 A에 내주는 전류(OfferA)를 마지막으로 낮춘 주기부터 지난 주기 수. 낮춘 주기가 0이다. 51은 5초를 넘었거나, 이번에 전기가 통하기 시작한 뒤 낮춘 적이 없거나, 전기가 통하지 않는다는 뜻이다. ctrl_init에서 51 |  | 없음 (항상 결정됨을 증명) |
| `DropAgeB` | 0..51 주기 | 커넥터 B의 내부 기억값: 충전 중에 B에 내주는 전류(OfferB)를 마지막으로 낮춘 주기부터 지난 주기 수. 낮춘 주기가 0이다. 51은 5초를 넘었거나, 이번에 전기가 통하기 시작한 뒤 낮춘 적이 없거나, 전기가 통하지 않는다는 뜻이다. ctrl_init에서 51 |  | 없음 (항상 결정됨을 증명) |
| `ExtLeftA` | 0..1440 분 | 커넥터 A의 내부 기억값: 예약 시간에 충전하다 정전된 차를 예약 시각과 관계없이 이어서 충전할 수 있는 남은 분. 정전된 때부터 예약 끝 시각까지 남아 있던 분에서 시작하므로, 끝 시각이 정전된 시간만큼 늦춰지는 것과 같다. 이어서 하기를 기다리다 카드로 멈춘 차가 다시 시작할 수 있는 동안(ResumeBackA)에도 남는다. 0이면 예약 시각대만 따른다. ctrl_init에서 0 |  | 없음 (항상 결정됨을 증명) |
| `ExtLeftB` | 0..1440 분 | 커넥터 B의 내부 기억값: 예약 시간에 충전하다 정전된 차를 예약 시각과 관계없이 이어서 충전할 수 있는 남은 분. 정전된 때부터 예약 끝 시각까지 남아 있던 분에서 시작하므로, 끝 시각이 정전된 시간만큼 늦춰지는 것과 같다. 이어서 하기를 기다리다 카드로 멈춘 차가 다시 시작할 수 있는 동안(ResumeBackB)에도 남는다. 0이면 예약 시각대만 따른다. ctrl_init에서 0 |  | 없음 (항상 결정됨을 증명) |
| `FaultA` | FaultState | 커넥터 A의 고장 표시. 출력 `fault_a` (0 NoFault, 1 Leak, 2 Overheat). ctrl_init에서 NoFault |  | 없음 (항상 결정됨을 증명) |
| `FaultB` | FaultState | 커넥터 B의 고장 표시. 출력 `fault_b` (0 NoFault, 1 Leak, 2 Overheat). ctrl_init에서 NoFault |  | 없음 (항상 결정됨을 증명) |
| `FaultClearA` | 0..600 주기 | 커넥터 A의 내부 기억값: 고장 원인이 없어진 뒤 고장 표시를 끄기까지 남은 주기 수. 원인이 있는 주기에는 600이다. 0이면 기다릴 것이 없다. ctrl_init에서 0 |  | 없음 (항상 결정됨을 증명) |
| `FaultClearB` | 0..600 주기 | 커넥터 B의 내부 기억값: 고장 원인이 없어진 뒤 고장 표시를 끄기까지 남은 주기 수. 원인이 있는 주기에는 600이다. 0이면 기다릴 것이 없다. ctrl_init에서 0 |  | 없음 (항상 결정됨을 증명) |
| `FaultCountA` | 0..3 | 커넥터 A의 내부 기억값: 차를 꽂은 뒤(그 사이 리셋했으면 리셋한 뒤) 커넥터 A에 고장이 난 횟수. 지금 꽂힌 차가 있는 동안의 것만 센다. 차가 없으면 0이고, 시간이 지난다고 지워지지는 않는다. ctrl_init에서 0 |  | 없음 (항상 결정됨을 증명) |
| `FaultCountB` | 0..3 | 커넥터 B의 내부 기억값: 차를 꽂은 뒤(그 사이 리셋했으면 리셋한 뒤) 커넥터 B에 고장이 난 횟수. 지금 꽂힌 차가 있는 동안의 것만 센다. 차가 없으면 0이고, 시간이 지난다고 지워지지는 않는다. ctrl_init에서 0 |  | 없음 (항상 결정됨을 증명) |
| `FaultKeepA` | bool | 커넥터 A의 내부 기억값: 잠겨 있던 커넥터가 고장으로 풀렸거나 정전 뒤 시작한 카드에 다시 묶었지만(BoundBackA) 잠기지 않은 채이고 그 뒤 주인이 카드로 멈추지도 차를 뽑지도 않았고 카드 등록도 지워지지 않았다. 참이면 충전 신청이 끝났어도 카드를 다시 대지 않고 시작 버튼만으로 다시 시작할 수 있다. 다시 잠기면 거짓이 된다. ctrl_init에서 거짓 |  | 없음 (항상 결정됨을 증명) |
| `FaultKeepB` | bool | 커넥터 B의 내부 기억값: 잠겨 있던 커넥터가 고장으로 풀렸거나 정전 뒤 시작한 카드에 다시 묶었지만(BoundBackB) 잠기지 않은 채이고 그 뒤 주인이 카드로 멈추지도 차를 뽑지도 않았고 카드 등록도 지워지지 않았다. 참이면 충전 신청이 끝났어도 카드를 다시 대지 않고 시작 버튼만으로 다시 시작할 수 있다. 다시 잠기면 거짓이 된다. ctrl_init에서 거짓 |  | 없음 (항상 결정됨을 증명) |
| `GridUseA` | 0..6000 주기 | 커넥터 A의 내부 기억값: 지금 충전 신청에서 사 온 전기를 보태 태양광 모드로 충전한 주기 수를 모두 합친 것. 해가 다시 나거나 쉬었다 이어 가도 지우지 않고, 신청이 없어지면 0이다. 6000(10분)이면 다 쓴 것이다. 정전 뒤 이어서 하는 신청은 정전 전에 얼마나 썼는지 알 수 없으므로 다 쓴 것(6000)으로 시작한다. ctrl_init에서 0 |  | 없음 (항상 결정됨을 증명) |
| `GridUseB` | 0..6000 주기 | 커넥터 B의 내부 기억값: 지금 충전 신청에서 사 온 전기를 보태 태양광 모드로 충전한 주기 수를 모두 합친 것. 해가 다시 나거나 쉬었다 이어 가도 지우지 않고, 신청이 없어지면 0이다. 6000(10분)이면 다 쓴 것이다. 정전 뒤 이어서 하는 신청은 정전 전에 얼마나 썼는지 알 수 없으므로 다 쓴 것(6000)으로 시작한다. ctrl_init에서 0 |  | 없음 (항상 결정됨을 증명) |
| `GuardA` | bool | 커넥터 A의 내부 기억값: 커넥터가 시작한 카드에 묶여 있다. 잠겨 있거나(LockA), 고장이나 정전으로 잠금이 풀렸지만 이어서 할 신청이 아직 살아 있으면 참이다. 참인 동안 정지 버튼은 듣지 않고 시작한 카드로만 멈출 수 있다. ctrl_init에서 거짓 |  | 없음 (항상 결정됨을 증명) |
| `GuardB` | bool | 커넥터 B의 내부 기억값: 커넥터가 시작한 카드에 묶여 있다. 잠겨 있거나(LockB), 고장이나 정전으로 잠금이 풀렸지만 이어서 할 신청이 아직 살아 있으면 참이다. 참인 동안 정지 버튼은 듣지 않고 시작한 카드로만 멈출 수 있다. ctrl_init에서 거짓 |  | 없음 (항상 결정됨을 증명) |
| `HoldCountA` | 0..100 주기 | 커넥터 A의 내부 기억값: 집 전기가 모자랐거나 옆 차에 밀린(BehindA) 뒤 전기를 다시 통하게 하기까지 남은 주기 수. 0이면 기다릴 것이 없다. ctrl_init에서 0 |  | 없음 (항상 결정됨을 증명) |
| `HoldCountB` | 0..100 주기 | 커넥터 B의 내부 기억값: 집 전기가 모자랐거나 옆 차에 밀린(BehindB) 뒤 전기를 다시 통하게 하기까지 남은 주기 수. 0이면 기다릴 것이 없다. ctrl_init에서 0 |  | 없음 (항상 결정됨을 증명) |
| `HotA` | bool | 커넥터 A의 내부 기억값: 뜨거운 상태이다. 온도가 80.0도(값 800)를 넘으면 참이 되고 75.0도(값 750) 밑으로 식으면 거짓이 된다. 그 사이에서는 직전 값 그대로이다. ctrl_init에서 거짓 |  | 없음 (항상 결정됨을 증명) |
| `HotB` | bool | 커넥터 B의 내부 기억값: 뜨거운 상태이다. 온도가 80.0도(값 800)를 넘으면 참이 되고 75.0도(값 750) 밑으로 식으면 거짓이 된다. 그 사이에서는 직전 값 그대로이다. ctrl_init에서 거짓 |  | 없음 (항상 결정됨을 증명) |
| `HotCapA` | 60..320 0.1A | 커넥터 A의 내부 기억값: 뜨거워서 낮춘 전류의 상한. 320은 낮추지 않는다는 뜻이다. 뜨거워진 때 주던 전류의 절반(0.1A보다 작은 나머지는 버림, 6A보다 작으면 6A)이고, 식으면 1초에 1.0A씩 올라 상한이 없어진다. ctrl_init에서 320 |  | 없음 (항상 결정됨을 증명) |
| `HotCapB` | 60..320 0.1A | 커넥터 B의 내부 기억값: 뜨거워서 낮춘 전류의 상한. 320은 낮추지 않는다는 뜻이다. 뜨거워진 때 주던 전류의 절반(0.1A보다 작은 나머지는 버림, 6A보다 작으면 6A)이고, 식으면 1초에 1.0A씩 올라 상한이 없어진다. ctrl_init에서 320 |  | 없음 (항상 결정됨을 증명) |
| `JoinWait` | 0..300 주기 | 내부 기억값: 둘 다 전기를 받을 차례가 된 뒤 두 번째 릴레이를 붙이기까지 남은 주기 수. 300이나 100이나 10에서 시작해 주기마다 1씩 줄고 0이 된 주기에 두 번째 릴레이가 붙는다. 10 이하일 때 우선이 새로 걸리면 10으로 되돌아간다. 10 이하이면 먼저 붙은 쪽의 전류를 이미 나눈 몫으로 낮춘 상태이다. 둘 다 붙어 있거나 둘 다 받을 차례가 아니면 0이다. ctrl_init에서 0 |  | 없음 (항상 결정됨을 증명) |
| `LampA` | LampState | 커넥터 A의 표시등. 출력 `lamp_a` (0 Dark, 1 Plugged, 2 Charging, 3 Done, 4 Waiting) |  | 없음 (항상 결정됨을 증명) |
| `LampB` | LampState | 커넥터 B의 표시등. 출력 `lamp_b` (0 Dark, 1 Plugged, 2 Charging, 3 Done, 4 Waiting) |  | 없음 (항상 결정됨을 증명) |
| `LastLoad` | 0..1000 0.1A | 내부 기억값: 가장 최근의 정상 집 전류 값. 이번 주기의 HomeLoad가 정상이면 그 값이다. 켜진 뒤 정상값이 한 번도 없었으면 뜻이 없다(BadCount가 601이므로 쓰이지 않는다). ctrl_init에서 0 |  | 없음 (항상 결정됨을 증명) |
| `LimitUse` | 100..1000 0.1A | 내부 계산값: 이번 주기의 계산에 쓰는 집 한도. HomeLimit이 10.0A(값 100)보다 작으면 20.0A(값 200)이고, 10.0A 이상이면 HomeLimit 그대로이다. ctrl_init에서 200 |  | 없음 (항상 결정됨을 증명) |
| `LockA` | bool | 커넥터 A가 잠겨 차에서 뺄 수 없다. 고장 난 동안에는 언제나 거짓이다. 충전 중에 정전되었으면 전기가 들어온 첫 주기에 바로 다시 잠근다. 출력 `lock_a` (1 참, 0 거짓). ctrl_init에서 거짓 |  | 없음 (항상 결정됨을 증명) |
| `LockB` | bool | 커넥터 B가 잠겨 차에서 뺄 수 없다. 고장 난 동안에는 언제나 거짓이다. 충전 중에 정전되었으면 전기가 들어온 첫 주기에 바로 다시 잠근다. 출력 `lock_b` (1 참, 0 거짓). ctrl_init에서 거짓 |  | 없음 (항상 결정됨을 증명) |
| `LongRestA` | bool | 커넥터 A의 내부 기억값: 여유가 모자라 쉰 것(LackRestA) 가운데 가장 최근의 것이 그때부터 1시간 안에 세 번째 이상이었다. 옆이 충전 중일 때 새로 시작하면(NewBesideA) 거짓이 된다. ctrl_init에서 거짓 |  | 없음 (항상 결정됨을 증명) |
| `LongRestB` | bool | 커넥터 B의 내부 기억값: 여유가 모자라 쉰 것(LackRestB) 가운데 가장 최근의 것이 그때부터 1시간 안에 세 번째 이상이었다. 옆이 충전 중일 때 새로 시작하면(NewBesideB) 거짓이 된다. ctrl_init에서 거짓 |  | 없음 (항상 결정됨을 증명) |
| `NeedResetA` | bool | 커넥터 A가 세 번째 고장이 나서 사람이 리셋 버튼을 누를 때까지 멈춰 있다. 정전되었다 전기가 들어와도 이어진다(SavedResetA). 출력 `need_reset_a` (1 참, 0 거짓). ctrl_init에서 거짓 |  | 없음 (항상 결정됨을 증명) |
| `NeedResetB` | bool | 커넥터 B가 세 번째 고장이 나서 사람이 리셋 버튼을 누를 때까지 멈춰 있다. 정전되었다 전기가 들어와도 이어진다(SavedResetB). 출력 `need_reset_b` (1 참, 0 거짓). ctrl_init에서 거짓 |  | 없음 (항상 결정됨을 증명) |
| `OfferA` | 0..320 0.1A | 커넥터 A의 차에 써도 된다고 알려 주는 최대 전류. 0은 전류를 주지 않음. 출력 `offer_a_da` |  | 없음 (항상 결정됨을 증명) |
| `OfferB` | 0..320 0.1A | 커넥터 B의 차에 써도 된다고 알려 주는 최대 전류. 0은 전류를 주지 않음. 출력 `offer_b_da` |  | 없음 (항상 결정됨을 증명) |
| `OverCountA` | 0..51 주기 | 커넥터 A의 내부 기억값: 측정 전류가 내준 전류보다 1.0A 넘게 많은 상태로 이어진 주기 수. ctrl_init에서 0 |  | 없음 (항상 결정됨을 증명) |
| `OverCountB` | 0..51 주기 | 커넥터 B의 내부 기억값: 측정 전류가 내준 전류보다 1.0A 넘게 많은 상태로 이어진 주기 수. ctrl_init에서 0 |  | 없음 (항상 결정됨을 증명) |
| `OwnerA` | 0..50 | 커넥터 A에 등록되어 있는 카드의 번호. 이 커넥터의 시작 버튼을 누를 때 쓴 카드나, 예약이 시작 버튼 없이 가져다 쓴 카드(CardTakeA)이고 차를 뽑을 때까지 남는다. 충전 중이거나 기다리는 중에 정전되었으면 전기가 들어온 첫 주기에 되살린다(RestoreA). 다만 아직 잠긴 적 없는 신청을 예약이 꺼진 때 정지 버튼으로 취소하거나(StopCancelA) 태양광의 남는 전기를 24시간 기다리기만 했으면(SunExpireA) 지워진다. 0은 없음. 출력 `user_a`. ctrl_init에서 0 |  | 없음 (항상 결정됨을 증명) |
| `OwnerB` | 0..50 | 커넥터 B에 등록되어 있는 카드의 번호. 이 커넥터의 시작 버튼을 누를 때 쓴 카드나, 예약이 시작 버튼 없이 가져다 쓴 카드(CardTakeB)이고 차를 뽑을 때까지 남는다. 충전 중이거나 기다리는 중에 정전되었으면 전기가 들어온 첫 주기에 되살린다(RestoreB). 다만 아직 잠긴 적 없는 신청을 예약이 꺼진 때 정지 버튼으로 취소하거나(StopCancelB) 태양광의 남는 전기를 24시간 기다리기만 했으면(SunExpireB) 지워진다. 0은 없음. 출력 `user_b`. ctrl_init에서 0 |  | 없음 (항상 결정됨을 증명) |
| `OwnerBarA` | bool | 커넥터 A의 내부 기억값: 지금 이어지는 예약 시각대(SchedTimeA) 안에서 주인이 카드로 충전을 멈췄고 그 뒤 새 신청이 없다. 예약을 껐다 켜도 남고, 예약 시각대가 끝나면 거짓이 된다. ctrl_init에서 거짓 |  | 없음 (항상 결정됨을 증명) |
| `OwnerBarB` | bool | 커넥터 B의 내부 기억값: 지금 이어지는 예약 시각대(SchedTimeB) 안에서 주인이 카드로 충전을 멈췄고 그 뒤 새 신청이 없다. 예약을 껐다 켜도 남고, 예약 시각대가 끝나면 거짓이 된다. ctrl_init에서 거짓 |  | 없음 (항상 결정됨을 증명) |
| `OwnerStopA` | bool | 커넥터 A의 내부 기억값: 충전 신청이 살아 있을 때 주인이 시작한 카드를 대어 멈췄고 그 뒤 새로 시작하지 않았다. 다음 주기에 직전 값으로 써서, 예약을 꺼도 저절로 시작하지 않게 한다. ctrl_init에서 거짓 |  | 없음 (항상 결정됨을 증명) |
| `OwnerStopB` | bool | 커넥터 B의 내부 기억값: 충전 신청이 살아 있을 때 주인이 시작한 카드를 대어 멈췄고 그 뒤 새로 시작하지 않았다. 다음 주기에 직전 값으로 써서, 예약을 꺼도 저절로 시작하지 않게 한다. ctrl_init에서 거짓 |  | 없음 (항상 결정됨을 증명) |
| `PausedA` | bool | 커넥터 A의 내부 기억값: 충전하다가 집 전기가 모자라거나(HomeShort) 고장이 나거나(InFaultA) 태양광의 남는 전기가 모자라거나(SunRestA) 옆 차에 밀려서(BehindRestA) 쉬는 중이거나, 시작한 카드에 묶인 차(BoundBackA)가 정전 뒤 이어서 하기를 기다리는 중이다. 여유가 돌아오거나 고장 표시가 꺼진 뒤 다시 붙기를 기다리는 동안도 든다. 다시 전기가 통하거나 신청이 끝날 때까지 참이다. 시작한 뒤 아직 한 번도 충전하지 못하고 기다리는 것은 쉬는 중이 아니다. ctrl_init에서 거짓 |  | 없음 (항상 결정됨을 증명) |
| `PausedB` | bool | 커넥터 B의 내부 기억값: 충전하다가 집 전기가 모자라거나(HomeShort) 고장이 나거나(InFaultB) 태양광의 남는 전기가 모자라거나(SunRestB) 옆 차에 밀려서(BehindRestB) 쉬는 중이거나, 시작한 카드에 묶인 차(BoundBackB)가 정전 뒤 이어서 하기를 기다리는 중이다. 여유가 돌아오거나 고장 표시가 꺼진 뒤 다시 붙기를 기다리는 동안도 든다. 다시 전기가 통하거나 신청이 끝날 때까지 참이다. 시작한 뒤 아직 한 번도 충전하지 못하고 기다리는 것은 쉬는 중이 아니다. ctrl_init에서 거짓 |  | 없음 (항상 결정됨을 증명) |
| `PendAge` | 0..6000 주기 | 내부 기억값: 시작을 기다리는 카드(PendCard)를 새로 댄 주기부터 지난 주기 수. 새로 댄 주기가 0이다. 기다리는 카드가 없으면 0이다. ctrl_init에서 0 |  | 없음 (항상 결정됨을 증명) |
| `PendCard` | 0..50 | 내부 기억값: 댔지만 아직 어느 커넥터의 시작에도 쓰지 않아 시작 버튼이나 예약을 기다리는 카드의 번호. 0은 없음. ctrl_init에서 0 |  | 없음 (항상 결정됨을 증명) |
| `PrioA` | bool | 커넥터 A에 우선 충전이 걸려 있다. 걸려 있는 동안 A의 예약과 태양광 설정은 꺼진 것과 같다. 충전 신청이 살아 있는 동안만 참이고, 두 커넥터에 함께 걸리지 않는다. 리셋을 기다리게 된 주기에 풀린다. 출력 `prio_a` (1 참, 0 거짓). ctrl_init에서 거짓 |  | 없음 (항상 결정됨을 증명) |
| `PrioB` | bool | 커넥터 B에 우선 충전이 걸려 있다. 걸려 있는 동안 B의 예약과 태양광 설정은 꺼진 것과 같다. 충전 신청이 살아 있는 동안만 참이고, 두 커넥터에 함께 걸리지 않는다. 리셋을 기다리게 된 주기에 풀린다. 출력 `prio_b` (1 참, 0 거짓). ctrl_init에서 거짓 |  | 없음 (항상 결정됨을 증명) |
| `PrioHeldA` | bool | 커넥터 A의 내부 기억값: 이번 주기의 우선 충전 버튼 상태. 다음 주기에 직전 값으로 써서 새로 눌렀는지 가린다. ctrl_init에서 참 |  | 없음 (항상 결정됨을 증명) |
| `PrioHeldB` | bool | 커넥터 B의 내부 기억값: 이번 주기의 우선 충전 버튼 상태. 다음 주기에 직전 값으로 써서 새로 눌렀는지 가린다. ctrl_init에서 참 |  | 없음 (항상 결정됨을 증명) |
| `PrioOnA` | bool | 커넥터 A의 내부 계산값: 이번 주기에 우선이 걸린 것으로 본다. 충전 신청(SessionA)을 정하기 전에 정한다. 참이면 예약 시간 밖이어도 신청을 지우지 않고 태양광 모드도 작동하지 않는다. 신청까지 살아 있으면 PrioA가 참이 된다. ctrl_init에서 거짓 |  | 없음 (항상 결정됨을 증명) |
| `PrioOnB` | bool | 커넥터 B의 내부 계산값: 이번 주기에 우선이 걸린 것으로 본다. 충전 신청(SessionB)을 정하기 전에 정한다. 참이면 예약 시간 밖이어도 신청을 지우지 않고 태양광 모드도 작동하지 않는다. 신청까지 살아 있으면 PrioB가 참이 된다. ctrl_init에서 거짓 |  | 없음 (항상 결정됨을 증명) |
| `RelayA` | bool | 커넥터 A의 전원 릴레이가 붙어 전기가 통한다. 출력 `relay_a` (1 참, 0 거짓) |  | 없음 (항상 결정됨을 증명) |
| `RelayB` | bool | 커넥터 B의 전원 릴레이가 붙어 전기가 통한다. 출력 `relay_b` (1 참, 0 거짓) |  | 없음 (항상 결정됨을 증명) |
| `ResetHeld` | bool | 내부 기억값: 이번 주기의 리셋 버튼 상태. 다음 주기에 직전 값으로 써서 새로 눌렀는지 가린다. ctrl_init에서 참 |  | 없음 (항상 결정됨을 증명) |
| `RestAge1A` | 0..36001 주기 | 커넥터 A의 내부 기억값: 지금 꽂힌 차가 가장 최근에 여유가 모자라 쉬기 시작한 때(LackRestA)부터 지난 주기 수. 36001은 1시간을 넘었거나 쉰 적이 없다는 뜻이다. ctrl_init에서 36001 |  | 없음 (항상 결정됨을 증명) |
| `RestAge1B` | 0..36001 주기 | 커넥터 B의 내부 기억값: 지금 꽂힌 차가 가장 최근에 여유가 모자라 쉬기 시작한 때(LackRestB)부터 지난 주기 수. 36001은 1시간을 넘었거나 쉰 적이 없다는 뜻이다. ctrl_init에서 36001 |  | 없음 (항상 결정됨을 증명) |
| `RestAge2A` | 0..36001 주기 | 커넥터 A의 내부 기억값: 지금 꽂힌 차가 가장 최근의 바로 앞 번에 여유가 모자라 쉬기 시작한 때(LackRestA)부터 지난 주기 수. 36001은 1시간을 넘었거나 그런 적이 없다는 뜻이다. ctrl_init에서 36001 |  | 없음 (항상 결정됨을 증명) |
| `RestAge2B` | 0..36001 주기 | 커넥터 B의 내부 기억값: 지금 꽂힌 차가 가장 최근의 바로 앞 번에 여유가 모자라 쉬기 시작한 때(LackRestB)부터 지난 주기 수. 36001은 1시간을 넘었거나 그런 적이 없다는 뜻이다. ctrl_init에서 36001 |  | 없음 (항상 결정됨을 증명) |
| `ResumeBFirst` | bool | 내부 기억값: 정전 뒤 두 대를 이어서 할 때 B가 먼저이다. 첫 주기에 정하고 그 뒤 바꾸지 않는다. 거짓이면 A가 먼저이다. ctrl_init에서 거짓 |  | 없음 (항상 결정됨을 증명) |
| `ResumeDueA` | bool | 커넥터 A의 내부 기억값: 정전 뒤 이어서 할 충전 신청(주인이 카드로 멈췄다가 다시 시작한 것도 듦)이 살아 있고 전기가 들어온 뒤 아직 한 번도 통하지 않았다. ctrl_init에서 거짓 |  | 없음 (항상 결정됨을 증명) |
| `ResumeDueB` | bool | 커넥터 B의 내부 기억값: 정전 뒤 이어서 할 충전 신청(주인이 카드로 멈췄다가 다시 시작한 것도 듦)이 살아 있고 전기가 들어온 뒤 아직 한 번도 통하지 않았다. ctrl_init에서 거짓 |  | 없음 (항상 결정됨을 증명) |
| `ResumeGap` | 0..590 주기 | 내부 기억값: 정전 뒤 이어서 충전하는 한 대에 전기가 통한 뒤, 역시 이어서 충전할 다른 한 대가 있으면 기다리게 할 남은 주기 수. 다른 한 대가 있는지와 관계없이 590에서 시작하고, 이어서 할 것이 남은 커넥터만 이 값을 본다. 마지막 1초(10주기)는 먼저 붙은 쪽의 전류를 낮추는 JoinWait가 센다. ctrl_init에서 0 |  | 없음 (항상 결정됨을 증명) |
| `ResumeHoldA` | bool | 커넥터 A의 내부 계산값: 정전 뒤 이어서 하기 전에 정해진 시간을 기다리는 중이다. 전기가 들어온 지 5분이 되지 않았거나, 함께 이어서 하는 옆 차에 전기가 통한 지 1분이 되지 않았다. 다른 까닭으로 더 기다리는 것은 들지 않는다. 카드 등록만 되살리는 커넥터에서는 첫 주기에, 카드로 멈췄다가 다시 시작할 수 있는 커넥터(ResumeBackA)에서는 그동안에도 참이지만 신청이 없으므로 달라지는 것이 없다. ctrl_init에서 거짓 |  | 없음 (항상 결정됨을 증명) |
| `ResumeHoldB` | bool | 커넥터 B의 내부 계산값: 정전 뒤 이어서 하기 전에 정해진 시간을 기다리는 중이다. 전기가 들어온 지 5분이 되지 않았거나, 함께 이어서 하는 옆 차에 전기가 통한 지 1분이 되지 않았다. 다른 까닭으로 더 기다리는 것은 들지 않는다. 카드 등록만 되살리는 커넥터에서는 첫 주기에, 카드로 멈췄다가 다시 시작할 수 있는 커넥터(ResumeBackB)에서는 그동안에도 참이지만 신청이 없으므로 달라지는 것이 없다. ctrl_init에서 거짓 |  | 없음 (항상 결정됨을 증명) |
| `RoomA` | 0..1000 0.1A | 커넥터 A의 내부 기억값: 이번 주기에 커넥터 A의 차에 쓸 수 있는 몫. 혼자 충전하면 집 여유이고 둘로 나누는 때(Split)에는 똑같이 나눈 몫이며, 한쪽에 우선이 걸려 있으면 우선 쪽이 다른 쪽의 두 배 이상이 되게 나눈 몫이다(ShareA와 ShareB). 태양광 모드이면 태양광 몫까지이다. 충전 중에 몫이 늘면 1초에 1.0A씩만 따라 올린 값이고(6A보다 낮게 받다가 혼자가 되면 6A까지는 바로 올림), 전기가 통하지 않으면 0이다. 뜨거워서 전류를 낮추어도 이 몫은 줄지 않는다. 다만 한쪽에 우선이 걸려 나누는 때에는 낮춘 상한까지로 준다. ctrl_init에서 0 |  | 없음 (항상 결정됨을 증명) |
| `RoomB` | 0..1000 0.1A | 커넥터 B의 내부 기억값: 이번 주기에 커넥터 B의 차에 쓸 수 있는 몫. 혼자 충전하면 집 여유이고 둘로 나누는 때(Split)에는 똑같이 나눈 몫이며, 한쪽에 우선이 걸려 있으면 우선 쪽이 다른 쪽의 두 배 이상이 되게 나눈 몫이다(ShareA와 ShareB). 태양광 모드이면 태양광 몫까지이다. 충전 중에 몫이 늘면 1초에 1.0A씩만 따라 올린 값이고(6A보다 낮게 받다가 혼자가 되면 6A까지는 바로 올림), 전기가 통하지 않으면 0이다. 뜨거워서 전류를 낮추어도 이 몫은 줄지 않는다. 다만 한쪽에 우선이 걸려 나누는 때에는 낮춘 상한까지로 준다. ctrl_init에서 0 |  | 없음 (항상 결정됨을 증명) |
| `SchedMissA` | bool | 커넥터 A의 내부 기억값: 이번 예약 시간에 저절로 시작할 기회가 리셋을 기다리는 동안(NeedResetA) 지나갔고 그 뒤 아직 충전 신청이 없다. 참인 동안에는 사람이 손대기 전에 저절로 시작하지 않는다. 카드가 등록된 차이면 카드를 다시 대지 않고 시작 버튼만 눌러 시작하고, 등록되지 않은 차이면 카드를 대고 시작 버튼을 눌러 시작한다. 예약을 껐다 켜도 남고, 예약 시각대(SchedTimeA)가 끝나거나 차를 뽑거나 신청이 생기면 거짓이 된다. ctrl_init에서 거짓 |  | 없음 (항상 결정됨을 증명) |
| `SchedMissB` | bool | 커넥터 B의 내부 기억값: 이번 예약 시간에 저절로 시작할 기회가 리셋을 기다리는 동안(NeedResetB) 지나갔고 그 뒤 아직 충전 신청이 없다. 참인 동안에는 사람이 손대기 전에 저절로 시작하지 않는다. 카드가 등록된 차이면 카드를 다시 대지 않고 시작 버튼만 눌러 시작하고, 등록되지 않은 차이면 카드를 대고 시작 버튼을 눌러 시작한다. 예약을 껐다 켜도 남고, 예약 시각대(SchedTimeB)가 끝나거나 차를 뽑거나 신청이 생기면 거짓이 된다. ctrl_init에서 거짓 |  | 없음 (항상 결정됨을 증명) |
| `SchedSeenA` | bool | 커넥터 A의 내부 기억값: 이번 주기가 예약 시간 안이고 차가 꽂혀 있다. 다음 주기에 직전 값으로 써서 저절로 시작할 기회를 이미 썼는지 가린다. 이미 카드가 등록된 차의 저절로 시작은 예약 시간 안에 차가 꽂혀 있는 첫 주기에만 일어난다. ctrl_init에서 거짓 |  | 없음 (항상 결정됨을 증명) |
| `SchedSeenB` | bool | 커넥터 B의 내부 기억값: 이번 주기가 예약 시간 안이고 차가 꽂혀 있다. 다음 주기에 직전 값으로 써서 저절로 시작할 기회를 이미 썼는지 가린다. 이미 카드가 등록된 차의 저절로 시작은 예약 시간 안에 차가 꽂혀 있는 첫 주기에만 일어난다. ctrl_init에서 거짓 |  | 없음 (항상 결정됨을 증명) |
| `SchedSkipA` | bool | 커넥터 A의 내부 기억값: 다가오는 예약 시간 한 번을 건너뛴다. 카드가 등록되었거나 시작에 쓸 카드가 기다리는 채 시작 시각을 기다리는 동안 듣는 정지 버튼을 새로 누르면 참이 되고(우선이 걸린 동안의 정지 버튼은 빼고), 건너뛴 예약 시간이 끝나거나 차를 뽑거나 예약을 끄면 거짓이 된다. ctrl_init에서 거짓 |  | 없음 (항상 결정됨을 증명) |
| `SchedSkipB` | bool | 커넥터 B의 내부 기억값: 다가오는 예약 시간 한 번을 건너뛴다. 카드가 등록되었거나 시작에 쓸 카드가 기다리는 채 시작 시각을 기다리는 동안 듣는 정지 버튼을 새로 누르면 참이 되고(우선이 걸린 동안의 정지 버튼은 빼고), 건너뛴 예약 시간이 끝나거나 차를 뽑거나 예약을 끄면 거짓이 된다. ctrl_init에서 거짓 |  | 없음 (항상 결정됨을 증명) |
| `SessionA` | bool | 커넥터 A의 내부 기억값: 시작 버튼이나 예약(시작 시각이 되거나 예약을 끔)이나 우선 충전 버튼으로 받았거나 정전 전의 것을 이어받은(ResumeA) 충전 신청이 살아 있다. 신청이 있는 커넥터에는 언제나 카드가 등록되어 있다. 참이나 거짓으로 하라는 요구사항이 하나도 적용되지 않는 주기에는 직전 값을 그대로 유지한다. ctrl_init에서 거짓 |  | 이전 값 유지 |
| `SessionB` | bool | 커넥터 B의 내부 기억값: 시작 버튼이나 예약(시작 시각이 되거나 예약을 끔)이나 우선 충전 버튼으로 받았거나 정전 전의 것을 이어받은(ResumeB) 충전 신청이 살아 있다. 신청이 있는 커넥터에는 언제나 카드가 등록되어 있다. 참이나 거짓으로 하라는 요구사항이 하나도 적용되지 않는 주기에는 직전 값을 그대로 유지한다. ctrl_init에서 거짓 |  | 이전 값 유지 |
| `SessionMinA` | 0..1440 분 | 커넥터 A의 내부 기억값: 지금 충전 신청이 생긴 때나 그 뒤 시작 버튼을 다시 누른 때부터 현재 시각(Clock)으로 지난 분. 1440(24시간)에서 멈춘다. 신청이 생긴 주기와 시작 버튼을 다시 누른 주기와 신청이 없는 동안은 0이다. ctrl_init에서 0 |  | 없음 (항상 결정됨을 증명) |
| `SessionMinB` | 0..1440 분 | 커넥터 B의 내부 기억값: 지금 충전 신청이 생긴 때나 그 뒤 시작 버튼을 다시 누른 때부터 현재 시각(Clock)으로 지난 분. 1440(24시간)에서 멈춘다. 신청이 생긴 주기와 시작 버튼을 다시 누른 주기와 신청이 없는 동안은 0이다. ctrl_init에서 0 |  | 없음 (항상 결정됨을 증명) |
| `StartHeldA` | bool | 커넥터 A의 내부 기억값: 이번 주기의 시작 버튼 상태. 다음 주기에 직전 값으로 써서 새로 눌렀는지 가린다. ctrl_init에서 참 |  | 없음 (항상 결정됨을 증명) |
| `StartHeldB` | bool | 커넥터 B의 내부 기억값: 이번 주기의 시작 버튼 상태. 다음 주기에 직전 값으로 써서 새로 눌렀는지 가린다. ctrl_init에서 참 |  | 없음 (항상 결정됨을 증명) |
| `StopHeldA` | bool | 커넥터 A의 내부 기억값: 이번 주기의 정지 버튼 상태. 다음 주기에 직전 값으로 써서 새로 눌렀는지 가린다. ctrl_init에서 거짓 |  | 없음 (항상 결정됨을 증명) |
| `StopHeldB` | bool | 커넥터 B의 내부 기억값: 이번 주기의 정지 버튼 상태. 다음 주기에 직전 값으로 써서 새로 눌렀는지 가린다. ctrl_init에서 거짓 |  | 없음 (항상 결정됨을 증명) |
| `SunHoldA` | 0..600 주기 | 커넥터 A의 내부 기억값: 태양광의 남는 전기가 모자랐던 뒤 전기를 통하게 하기까지 남은 주기 수. 모자라 기다리는 동안은 600이고, 모자라지 않은 것이 이어지면 주기마다 1씩 준다. 0이면 기다릴 것이 없다. 태양광 모드가 아니거나 예약 시간 안이거나 우선이 걸려 있으면 0이다. ctrl_init에서 0 |  | 없음 (항상 결정됨을 증명) |
| `SunHoldB` | 0..600 주기 | 커넥터 B의 내부 기억값: 태양광의 남는 전기가 모자랐던 뒤 전기를 통하게 하기까지 남은 주기 수. 모자라 기다리는 동안은 600이고, 모자라지 않은 것이 이어지면 주기마다 1씩 준다. 0이면 기다릴 것이 없다. 태양광 모드가 아니거나 예약 시간 안이거나 우선이 걸려 있으면 0이다. ctrl_init에서 0 |  | 없음 (항상 결정됨을 증명) |
| `WaitCountA` | 0..601 주기 | 커넥터 A의 내부 기억값: 충전 신청이 살아 있는 채로 차가 준비되기를 기다린 주기 수. 시작한 주기나 차가 준비 안 됨으로 바뀐 주기가 0이다. 차가 준비된 채 집 전기를 기다리는 시간과, 충전하다가 집 전기가 모자라거나 고장이 나거나 태양광이 모자라서 쉬는 시간(PausedA)과, 고장 난 동안(InFaultA)과, 예약으로 저절로 시작한 신청(AutoReqA)은 세지 않는다. ctrl_init에서 0 |  | 없음 (항상 결정됨을 증명) |
| `WaitCountB` | 0..601 주기 | 커넥터 B의 내부 기억값: 충전 신청이 살아 있는 채로 차가 준비되기를 기다린 주기 수. 시작한 주기나 차가 준비 안 됨으로 바뀐 주기가 0이다. 차가 준비된 채 집 전기를 기다리는 시간과, 충전하다가 집 전기가 모자라거나 고장이 나거나 태양광이 모자라서 쉬는 시간(PausedB)과, 고장 난 동안(InFaultB)과, 예약으로 저절로 시작한 신청(AutoReqB)은 세지 않는다. ctrl_init에서 0 |  | 없음 (항상 결정됨을 증명) |
| `WasFullA` | bool | 커넥터 A의 내부 기억값: 지금 꽂힌 차가 다 찼다고 한 적이 있고 그 뒤 아직 전기가 통하지 않았다. 정전되면 잊는다. ctrl_init에서 거짓 |  | 없음 (항상 결정됨을 증명) |
| `WasFullB` | bool | 커넥터 B의 내부 기억값: 지금 꽂힌 차가 다 찼다고 한 적이 있고 그 뒤 아직 전기가 통하지 않았다. 정전되면 잊는다. ctrl_init에서 거짓 |  | 없음 (항상 결정됨을 증명) |
| `YieldCountA` | 0..5990 주기 | 커넥터 A의 내부 기억값: 다 찼던 차가 충전 중인 옆 차에 양보할 남은 주기 수. 0이면 양보하지 않는다. ctrl_init에서 0 |  | 없음 (항상 결정됨을 증명) |
| `YieldCountB` | 0..5990 주기 | 커넥터 B의 내부 기억값: 다 찼던 차가 충전 중인 옆 차에 양보할 남은 주기 수. 0이면 양보하지 않는다. ctrl_init에서 0 |  | 없음 (항상 결정됨을 증명) |

## 정의식

| 이름 | 식 | 설명 |
|---|---|---|
| `AgeNowA` | `min(pre(SessionMinA) + (Clock - pre(Clock) + 1440) % 1440, 1440)` | 커넥터 A의 충전 신청이 생긴 때나 그 뒤 시작 버튼을 다시 누른 때부터 이번 주기까지 지난 분(최대 1440). 직전 값에 이번 주기의 시각에서 직전 주기의 시각을 뺀 분을 더한다. 자정을 넘으면 1440을 더해 세고, 시각이 뒤로 가면 다음 날이 된 것으로 센다 |
| `AgeNowB` | `min(pre(SessionMinB) + (Clock - pre(Clock) + 1440) % 1440, 1440)` | 커넥터 B의 충전 신청이 생긴 때나 그 뒤 시작 버튼을 다시 누른 때부터 이번 주기까지 지난 분(최대 1440). 직전 값에 이번 주기의 시각에서 직전 주기의 시각을 뺀 분을 더한다. 자정을 넘으면 1440을 더해 세고, 시각이 뒤로 가면 다음 날이 된 것으로 센다 |
| `AutoStartA` | `CardTakeA or (SchedWinA and pre(OwnerA) != 0 and not pre(SchedSeenA) and not pre(SchedSkipA) and not pre(SessionA) and CarA in {'NotReady','Request'} and not StopActA and not UnlockTapA and not NeedResetA and not pre(OwnerBarA) and not pre(SchedMissA))` | 예약으로 저절로 시작. 시작 버튼을 누르지 않은 카드를 예약이 가져다 쓰거나(CardTakeA), 다음이 모두 맞을 때이다. 예약 시간 안(SchedWinA)이고, 직전 주기에 카드가 등록되어 있었고(OwnerA의 직전 값이 0이 아님), 직전 주기에는 예약 시간 밖이었거나 예약이 꺼져 있었고(SchedSeenA의 직전 값이 거짓), 이번 예약 시간을 건너뛰기로 하지 않았고(SchedSkipA의 직전 값이 거짓), 직전 주기에 신청이 없었고, 차가 꽂혀 있으며 다 차지 않았고, 듣는 정지 버튼도 시작한 카드를 다시 댄 것도 없고, 리셋을 기다리는 중(NeedResetA)도, 이번 예약 시각대에 주인이 카드로 멈춘 차(OwnerBarA의 직전 값이 참)도, 예약 시작이 리셋을 기다리는 동안 지나간 차(SchedMissA의 직전 값이 참)도 아니다. 시각이 되었을 때뿐 아니라 등록된 차의 예약을 예약 시간 중간에 켠 때도 든다 |
| `AutoStartB` | `CardTakeB or (SchedWinB and pre(OwnerB) != 0 and not pre(SchedSeenB) and not pre(SchedSkipB) and not pre(SessionB) and CarB in {'NotReady','Request'} and not StopActB and not UnlockTapB and not NeedResetB and not pre(OwnerBarB) and not pre(SchedMissB))` | 예약으로 저절로 시작. 시작 버튼을 누르지 않은 카드를 예약이 가져다 쓰거나(CardTakeB), 다음이 모두 맞을 때이다. 예약 시간 안(SchedWinB)이고, 직전 주기에 카드가 등록되어 있었고(OwnerB의 직전 값이 0이 아님), 직전 주기에는 예약 시간 밖이었거나 예약이 꺼져 있었고(SchedSeenB의 직전 값이 거짓), 이번 예약 시간을 건너뛰기로 하지 않았고(SchedSkipB의 직전 값이 거짓), 직전 주기에 신청이 없었고, 차가 꽂혀 있으며 다 차지 않았고, 듣는 정지 버튼도 시작한 카드를 다시 댄 것도 없고, 리셋을 기다리는 중(NeedResetB)도, 이번 예약 시각대에 주인이 카드로 멈춘 차(OwnerBarB의 직전 값이 참)도, 예약 시작이 리셋을 기다리는 동안 지나간 차(SchedMissB의 직전 값이 참)도 아니다. 시각이 되었을 때뿐 아니라 등록된 차의 예약을 예약 시간 중간에 켠 때도 든다 |
| `BehindRestA` | `pre(RelayA) and BehindA and CarA == 'Request' and not InFaultA and not UnlockTapA and not OverTripA` | 옆 차에 밀려 쉬기 시작. 직전 주기에 전기가 통하고 있었는데 이번 주기에 옆 차에 밀려(BehindA) 끊긴다. 차는 계속 충전을 요구하고, 고장이나 시작한 카드나 과전류로 끊기는 것이 아니다 |
| `BehindRestB` | `pre(RelayB) and BehindB and CarB == 'Request' and not InFaultB and not UnlockTapB and not OverTripB` | 옆 차에 밀려 쉬기 시작. 직전 주기에 전기가 통하고 있었는데 이번 주기에 옆 차에 밀려(BehindB) 끊긴다. 차는 계속 충전을 요구하고, 고장이나 시작한 카드나 과전류로 끊기는 것이 아니다 |
| `BootNow` | `pre(BootAge) == 0` | 전원이 켜진 뒤 첫 주기(ctrl_init 다음 처음 불린 ctrl_step)이다. 정전 직전의 기록(Saved로 시작하는 입력과 OutageMin)은 이 주기에만 읽는다 |
| `BoundBackA` | `RestoreA and (SavedLampA == 'Charging' or not SchedOnA or ResumePrioA or CutInA)` | 커넥터 A의 카드 등록을 되살리면서 시작한 카드에 다시 묶음. 카드 등록을 되살리고(RestoreA), 정전 직전 표시등이 충전 중이었거나, 예약이 꺼져 있거나, 우선을 되살리거나(ResumePrioA), 전기가 끊긴 때가 예약 시각대 안이었다(CutInA). 모두 아니면 예약의 시작 시각을 기다리던 차이므로 묶지 않아 누구나 정지 버튼으로 건너뛸 수 있다 |
| `BoundBackB` | `RestoreB and (SavedLampB == 'Charging' or not SchedOnB or ResumePrioB or CutInB)` | 커넥터 B의 카드 등록을 되살리면서 시작한 카드에 다시 묶음. 카드 등록을 되살리고(RestoreB), 정전 직전 표시등이 충전 중이었거나, 예약이 꺼져 있거나, 우선을 되살리거나(ResumePrioB), 전기가 끊긴 때가 예약 시각대 안이었다(CutInB). 모두 아니면 예약의 시작 시각을 기다리던 차이므로 묶지 않아 누구나 정지 버튼으로 건너뛸 수 있다 |
| `CanRunA` | `SessionA and CarA == 'Request' and not HomeShort and not RestWaitA and not InFaultA` | 양보를 빼고 보면 커넥터 A가 전기를 받을 차례이다. 충전 신청이 살아 있고, 차가 충전을 요구하고, 집 전기가 모자라지 않고(HomeShort가 아니고), 고장 난 상태가 아니고(InFaultA가 아니고), 다시 붙이기 전의 기다림(RestWaitA: 여유가 10초 이어지기를 기다리는 중이거나 세 번째 이상 쉰 뒤 5분이 지나지 않았거나 태양광의 남는 전기를 기다리는 중이거나 정전 뒤 이어서 하기를 기다리는 중임)이 남아 있지 않다 |
| `CanRunB` | `SessionB and CarB == 'Request' and not HomeShort and not RestWaitB and not InFaultB` | 양보를 빼고 보면 커넥터 B가 전기를 받을 차례이다. 충전 신청이 살아 있고, 차가 충전을 요구하고, 집 전기가 모자라지 않고(HomeShort가 아니고), 고장 난 상태가 아니고(InFaultB가 아니고), 다시 붙이기 전의 기다림(RestWaitB: 여유가 10초 이어지기를 기다리는 중이거나 세 번째 이상 쉰 뒤 5분이 지나지 않았거나 태양광의 남는 전기를 기다리는 중이거나 정전 뒤 이어서 하기를 기다리는 중임)이 남아 있지 않다 |
| `CardArm` | `CardTap and not UnlockTapA and not UnlockTapB` | 시작에 쓸 카드를 댐. 등록된 카드를 새로 댔고(CardTap) 잠긴 커넥터를 푸는 카드가 아니다(UnlockTapA도 UnlockTapB도 아님) |
| `CardNow` | `CardId if CardArm else 0 if pre(PendAge) >= 6000 or (CardTap and CardId == pre(PendCard)) else pre(PendCard)` | 이번 주기에 시작에 쓸 수 있는 카드의 번호. 0은 없음. 이번 주기에 시작에 쓸 카드를 댔으면(CardArm) 그 카드이다. 아니면 앞서 댄 카드(PendCard의 직전 값)이되, 새로 댄 지 6000주기(10분)를 넘었거나, 이번 주기에 같은 카드를 잠금을 풀려고 새로 댔으면 0이다. 정확히 6000주기째까지는 쓸 수 있다 |
| `CardStartA` | `StartBtnA and not pre(StartHeldA) and not StopActA and CardNow != 0 and (pre(OwnerA) == 0 or CardNow == pre(OwnerA)) and not pre(SessionA) and not pre(GuardA) and (CarA in {'NotReady','Request'} or (CarA == 'Full' and SchedOutA))` | 카드로 시작. 이번 주기에 시작에 쓸 수 있는 카드가 있고(CardNow가 0이 아님), 그 카드가 커넥터 A에 이미 등록되어 있던 카드이거나 등록되어 있던 카드가 없었고, 커넥터 A에 신청이 없고 시작한 카드에 묶여 있지 않았고(GuardA), 차가 꽂혀 있고(다 찬 차는 예약 시간 밖일 때만), 정지 버튼이 눌려 있지 않은 채 시작 버튼을 새로 눌렀다. 그 카드가 커넥터 A에 등록된다. 예약 시간 밖이면 충전 신청은 생기지 않고 등록만 된다. 같은 주기에 커넥터 B의 시작 버튼도 새로 눌리면 카드 한 장으로 둘 다 시작한다 |
| `CardStartB` | `StartBtnB and not pre(StartHeldB) and not StopActB and CardNow != 0 and (pre(OwnerB) == 0 or CardNow == pre(OwnerB)) and not pre(SessionB) and not pre(GuardB) and (CarB in {'NotReady','Request'} or (CarB == 'Full' and SchedOutB))` | 카드로 시작. 이번 주기에 시작에 쓸 수 있는 카드가 있고(CardNow가 0이 아님), 그 카드가 커넥터 B에 이미 등록되어 있던 카드이거나 등록되어 있던 카드가 없었고, 커넥터 B에 신청이 없고 시작한 카드에 묶여 있지 않았고(GuardB), 차가 꽂혀 있고(다 찬 차는 예약 시간 밖일 때만), 정지 버튼이 눌려 있지 않은 채 시작 버튼을 새로 눌렀다. 그 카드가 커넥터 B에 등록된다. 예약 시간 밖이면 충전 신청은 생기지 않고 등록만 된다. 같은 주기에 커넥터 A의 시작 버튼도 새로 눌리면 카드 한 장으로 둘 다 시작한다 |
| `CardTakeA` | `SchedWinA and pre(OwnerA) == 0 and CardNow != 0 and CarA in {'NotReady','Request'} and not pre(SessionA) and not pre(GuardA) and not pre(SchedSkipA) and not pre(SchedMissA) and not StopActA and not InFaultA and not CardStartB and not RestoreA and (not pre(SchedSeenA) or (CarA == 'Request' and pre(CarA) != 'Request') or (CardArm and (CarB == 'NoCar' or (pre(OwnerB) != 0 and CardId != pre(OwnerB)))))` | 예약이 시작 버튼 없이 카드를 가져다 씀. 예약 시간 안(SchedWinA)이고, 커넥터 A에 등록된 카드도 신청도 시작한 카드에 묶인 것(GuardA)도 건너뛰기(SchedSkipA)도 리셋을 기다리는 동안 지나간 예약 시작(SchedMissA)도 없었고, 시작에 쓸 수 있는 카드가 있고(CardNow가 0이 아님), 차가 꽂혀 있으며 다 차지 않았고, 듣는 정지 버튼도 없고, 고장 난 상태(InFaultA)도 아니고, 이번 주기에 커넥터 B의 시작 버튼으로 그 카드를 쓰지도 않았으며(CardStartB가 아님) 정전 전의 카드 등록을 되살리는 주기(RestoreA)도 아니고, 다음 가운데 하나이다. (1) 예약 시간 안에 차가 꽂혀 있는 첫 주기이다(SchedSeenA의 직전 값이 거짓. 시작 시각이 되었거나 차를 새로 꽂았거나 예약을 켰음). (2) 차가 이번 주기에 충전을 요구하기 시작했다. (3) 이번 주기에 시작에 쓸 카드를 댔고(CardArm), 커넥터 B에 차가 없거나 이미 다른 카드가 등록되어 있어 그 카드를 쓸 커넥터가 A뿐이다 |
| `CardTakeB` | `SchedWinB and pre(OwnerB) == 0 and CardNow != 0 and CarB in {'NotReady','Request'} and not pre(SessionB) and not pre(GuardB) and not pre(SchedSkipB) and not pre(SchedMissB) and not StopActB and not InFaultB and not CardStartA and not RestoreB and (not pre(SchedSeenB) or (CarB == 'Request' and pre(CarB) != 'Request') or (CardArm and (CarA == 'NoCar' or (pre(OwnerA) != 0 and CardId != pre(OwnerA)))))` | 예약이 시작 버튼 없이 카드를 가져다 씀. 예약 시간 안(SchedWinB)이고, 커넥터 B에 등록된 카드도 신청도 시작한 카드에 묶인 것(GuardB)도 건너뛰기(SchedSkipB)도 리셋을 기다리는 동안 지나간 예약 시작(SchedMissB)도 없었고, 시작에 쓸 수 있는 카드가 있고(CardNow가 0이 아님), 차가 꽂혀 있으며 다 차지 않았고, 듣는 정지 버튼도 없고, 고장 난 상태(InFaultB)도 아니고, 이번 주기에 커넥터 A의 시작 버튼으로 그 카드를 쓰지도 않았으며(CardStartA가 아님) 정전 전의 카드 등록을 되살리는 주기(RestoreB)도 아니고, 다음 가운데 하나이다. (1) 예약 시간 안에 차가 꽂혀 있는 첫 주기이다(SchedSeenB의 직전 값이 거짓. 시작 시각이 되었거나 차를 새로 꽂았거나 예약을 켰음). (2) 차가 이번 주기에 충전을 요구하기 시작했다. (3) 이번 주기에 시작에 쓸 카드를 댔고(CardArm), 커넥터 A에 차가 없거나 이미 다른 카드가 등록되어 있어 그 카드를 쓸 커넥터가 B뿐이다 |
| `CardTap` | `CardId >= 1 and CardId <= 50 and CardId != pre(CardHeld)` | 등록된 카드를 새로 댐. 이번 주기에 1~50 가운데 하나를 대고 있고 직전 주기에는 그 카드를 대고 있지 않았다. 계속 대고 있는 동안은 새로 댄 것이 아니다. 전원이 들어온 뒤 첫 주기에 대고 있으면 새로 댄 것이다 |
| `ClimbA` | `min(ShareA, pre(RoomA) + 1 if pre(RelayA) else ShareA)` | 커넥터 A의 몫(ShareA)을 향해 오르는 값. 직전 주기에 전기가 통했으면 RoomA의 직전 값보다 0.1A(값 1) 큰 값과 ShareA 가운데 작은 값이고, 아니면 바로 ShareA이다 |
| `ClimbB` | `min(ShareB, pre(RoomB) + 1 if pre(RelayB) else ShareB)` | 커넥터 B의 몫(ShareB)을 향해 오르는 값. 직전 주기에 전기가 통했으면 RoomB의 직전 값보다 0.1A(값 1) 큰 값과 ShareB 가운데 작은 값이고, 아니면 바로 ShareB이다 |
| `CutClock` | `(Clock - OutageMin % 1440 + 1440) % 1440` | 전기가 끊긴 때의 시각. 첫 주기의 현재 시각(Clock)에서 전기가 끊겨 있던 시간(OutageMin)을 뺀 것이고 자정부터 지난 분이다. 첫 주기(BootNow)에만 쓴다 |
| `CutInA` | `SchedOnA and OutageMin < 10000 and (SchedBeginA <= CutClock and CutClock < SchedEndA if SchedBeginA <= SchedEndA else CutClock >= SchedBeginA or CutClock < SchedEndA)` | 전기가 끊긴 때의 시각(CutClock)이 커넥터 A의 예약 시각대 안이었다. 예약이 켜져 있고, 전기가 끊긴 때가 시작 시각부터 끝 시각 바로 앞까지이다. 정전된 시간(OutageMin)이 잴 수 있는 가장 큰 값인 10000분이면 언제 끊겼는지 알 수 없으므로 거짓이다. 예약 설정은 정전 전과 같다고 본다. 두 시각이 같으면 언제나 거짓이다 |
| `CutInB` | `SchedOnB and OutageMin < 10000 and (SchedBeginB <= CutClock and CutClock < SchedEndB if SchedBeginB <= SchedEndB else CutClock >= SchedBeginB or CutClock < SchedEndB)` | 전기가 끊긴 때의 시각(CutClock)이 커넥터 B의 예약 시각대 안이었다. 예약이 켜져 있고, 전기가 끊긴 때가 시작 시각부터 끝 시각 바로 앞까지이다. 정전된 시간(OutageMin)이 잴 수 있는 가장 큰 값인 10000분이면 언제 끊겼는지 알 수 없으므로 거짓이다. 예약 설정은 정전 전과 같다고 본다. 두 시각이 같으면 언제나 거짓이다 |
| `EndLeftA` | `(SchedEndA - CutClock + 1440) % 1440 if CutInA else (SchedEndA - Clock + 1440) % 1440` | 커넥터 A의 예약이 끝나기까지 남은 분. 전기가 끊긴 때가 예약 시각대 안이었으면(CutInA) 정전된 시간만큼 늦춘 끝까지이고, 아니면 지금부터 예약 끝 시각까지이다. 첫 주기(BootNow)에만 쓴다 |
| `EndLeftB` | `(SchedEndB - CutClock + 1440) % 1440 if CutInB else (SchedEndB - Clock + 1440) % 1440` | 커넥터 B의 예약이 끝나기까지 남은 분. 전기가 끊긴 때가 예약 시각대 안이었으면(CutInB) 정전된 시간만큼 늦춘 끝까지이고, 아니면 지금부터 예약 끝 시각까지이다. 첫 주기(BootNow)에만 쓴다 |
| `FaultCauseA` | `LeakA or TempA > 900` | 커넥터 A의 고장 원인. 누설이 감지되었거나 온도가 90.0도(값 900)를 넘는다. 정확히 90.0도는 원인이 아니다. 충전 중이 아니거나 차가 없어도 본다 |
| `FaultCauseB` | `LeakB or TempB > 900` | 커넥터 B의 고장 원인. 누설이 감지되었거나 온도가 90.0도(값 900)를 넘는다. 정확히 90.0도는 원인이 아니다. 충전 중이 아니거나 차가 없어도 본다 |
| `FaultNewA` | `FaultCauseA and pre(FaultA) == 'NoFault'` | 커넥터 A에 새 고장이 남. 직전 주기에 고장 표시가 없었는데 이번 주기에 고장 원인(FaultCauseA)이 있다. 고장 표시가 켜진 동안 원인이 다시 생기거나 다른 원인이 더해지는 것은 새 고장이 아니다 |
| `FaultNewB` | `FaultCauseB and pre(FaultB) == 'NoFault'` | 커넥터 B에 새 고장이 남. 직전 주기에 고장 표시가 없었는데 이번 주기에 고장 원인(FaultCauseB)이 있다. 고장 표시가 켜진 동안 원인이 다시 생기거나 다른 원인이 더해지는 것은 새 고장이 아니다 |
| `FollowA` | `ShareA if LeadA else (max(60, ClimbB // 2) if ClimbB < ShareB else ShareA) if LeadB else pre(RoomB) + 1 if Both and pre(RelayB) else ShareA` | 옆 커넥터 때문에 커넥터 A의 몫이 넘지 못하는 값. A에 우선이 걸려 나누면(LeadA) 제한이 없다는 뜻의 ShareA이다. B에 우선이 걸려 나누면(LeadB) B가 아직 자기 몫까지 오르는 중(ClimbB가 ShareB보다 작음)일 때 그 값의 절반(버림)과 6A(값 60) 가운데 큰 값이고, 다 올랐으면 ShareA이다. 그 밖에는 둘 다 받을 차례이고(Both) 직전 주기에 B에 전기가 통했으면 RoomB의 직전 값보다 0.1A(값 1) 큰 값이고, 아니면 ShareA이다 |
| `FollowB` | `ShareB if LeadB else (max(60, ClimbA // 2) if ClimbA < ShareA else ShareB) if LeadA else pre(RoomA) + 1 if Both and pre(RelayA) else ShareB` | 옆 커넥터 때문에 커넥터 B의 몫이 넘지 못하는 값. B에 우선이 걸려 나누면(LeadB) 제한이 없다는 뜻의 ShareB이다. A에 우선이 걸려 나누면(LeadA) A가 아직 자기 몫까지 오르는 중(ClimbA가 ShareA보다 작음)일 때 그 값의 절반(버림)과 6A(값 60) 가운데 큰 값이고, 다 올랐으면 ShareB이다. 그 밖에는 둘 다 받을 차례이고(Both) 직전 주기에 A에 전기가 통했으면 RoomA의 직전 값보다 0.1A(값 1) 큰 값이고, 아니면 ShareB이다 |
| `HomeBad` | `HomeLoad < 0 or HomeLoad > 1000` | 집 전류 센서 이상. 이번 주기의 HomeLoad가 정상 범위 0~100.0A(값 0~1000)를 벗어났다 |
| `HomeOverA` | `OverA and pre(RelayB) and pre(DropAgeA) >= 50 and LastLoad + MeasA + MeasB > LimitUse` | 집 한도를 넘기는 과전류. 이번 주기에 커넥터 A의 차가 과전류(OverA: 내준 전류보다 1.0A 넘게 씀)이고, 직전 주기에 커넥터 B에도 전기가 통했고(두 대가 함께 충전 중), A에 내주는 전류를 막 낮춘 것이 아니며(낮춘 주기에서 50주기 뒤까지 5초는 봐주고 51주기째부터이다. DropAgeA의 직전 값이 50 이상), 다른 전기 제품의 전류(LastLoad)와 두 차가 실제로 쓰는 전류를 합친 값이 계산에 쓰는 집 한도(LimitUse)를 넘는다. 정확히 한도와 같으면 넘은 것이 아니다. 한 대만 충전 중이면 해당하지 않는다 |
| `HomeOverB` | `OverB and pre(RelayA) and pre(DropAgeB) >= 50 and LastLoad + MeasB + MeasA > LimitUse` | 집 한도를 넘기는 과전류. 이번 주기에 커넥터 B의 차가 과전류(OverB: 내준 전류보다 1.0A 넘게 씀)이고, 직전 주기에 커넥터 A에도 전기가 통했고(두 대가 함께 충전 중), B에 내주는 전류를 막 낮춘 것이 아니며(낮춘 주기에서 50주기 뒤까지 5초는 봐주고 51주기째부터이다. DropAgeB의 직전 값이 50 이상), 다른 전기 제품의 전류(LastLoad)와 두 차가 실제로 쓰는 전류를 합친 값이 계산에 쓰는 집 한도(LimitUse)를 넘는다. 정확히 한도와 같으면 넘은 것이 아니다. 한 대만 충전 중이면 해당하지 않는다 |
| `HomeRoom` | `LimitUse - LastLoad` | 집 여유. 계산에 쓰는 집 한도(LimitUse)에서 가장 최근의 정상 집 전류 값(LastLoad)을 뺀 값. 두 커넥터가 쓰는 전류는 빼지 않은 값이므로 둘이 나누어 쓴다. 음수일 수 있다 |
| `HomeShort` | `BadCount > 600 or HomeRoom < 60` | 집 전기 모자람. 두 커넥터에 함께 쓰는 하나의 판정이다. 집 여유(HomeRoom)가 6A(값 60)보다 작거나, 센서의 정상값이 60초(600주기) 넘게 없었거나 켜진 뒤 한 번도 없어서 여유를 알 수 없다. 여유가 정확히 6A이면 모자라지 않다. 두 대가 함께 충전할 때도 기준은 6A이다 |
| `HotLimA` | `((min(pre(HotCapA) + 1, 320) if pre(RelayA) else 320) if not HotA else max(60, pre(OfferA) // 2) if not pre(HotA) and pre(RelayA) else pre(HotCapA) if pre(HotA) else 320)` | 나눌 몫을 정할 때 쓰는 커넥터 A의 온도 상한. 뜨거운 상태(HotA)가 아니면, 직전 주기에 전기가 통했을 때 HotCapA의 직전 값보다 0.1A 큰 값(최대 320)이고 아니면 320이다. 이번 주기에 막 뜨거워졌으면, 직전 주기에 전기가 통했을 때 그때 내준 전류의 절반(버림)과 6A 가운데 큰 값이고 아니면 320이다. 전부터 뜨거웠으면 HotCapA의 직전 값이다. 전기가 통하는 동안 HotCapA는 이 값을 넘지 않는다 |
| `HotLimB` | `((min(pre(HotCapB) + 1, 320) if pre(RelayB) else 320) if not HotB else max(60, pre(OfferB) // 2) if not pre(HotB) and pre(RelayB) else pre(HotCapB) if pre(HotB) else 320)` | 나눌 몫을 정할 때 쓰는 커넥터 B의 온도 상한. 뜨거운 상태(HotB)가 아니면, 직전 주기에 전기가 통했을 때 HotCapB의 직전 값보다 0.1A 큰 값(최대 320)이고 아니면 320이다. 이번 주기에 막 뜨거워졌으면, 직전 주기에 전기가 통했을 때 그때 내준 전류의 절반(버림)과 6A 가운데 큰 값이고 아니면 320이다. 전부터 뜨거웠으면 HotCapB의 직전 값이다. 전기가 통하는 동안 HotCapB는 이 값을 넘지 않는다 |
| `InFaultA` | `FaultClearA > 0 or NeedResetA` | 커넥터 A가 고장 난 상태. 고장 원인이 있거나 없어진 지 1분이 지나지 않았거나(FaultClearA가 0보다 큼) 세 번째 고장으로 리셋을 기다린다(NeedResetA). 이 동안 고장 표시가 켜져 있다 |
| `InFaultB` | `FaultClearB > 0 or NeedResetB` | 커넥터 B가 고장 난 상태. 고장 원인이 있거나 없어진 지 1분이 지나지 않았거나(FaultClearB가 0보다 큼) 세 번째 고장으로 리셋을 기다린다(NeedResetB). 이 동안 고장 표시가 켜져 있다 |
| `LackRestA` | `RestStartA and BadCount <= 600` | 여유가 모자라 쉬기 시작. 쉬기 시작(RestStartA) 가운데 집 여유가 6A보다 작아 끊기는 것이다. 다른 전기 제품이 많이 쓴 때뿐 아니라 집 한도 값이 작아진 때도 든다. 옆 차에 밀려 끊긴 것(BehindRestA)은 들지 않는다. 센서의 정상값이 60초(600주기) 넘게 없어서 끊기는 것은 여유와 관계없이 들지 않는다. 1시간에 몇 번 쉬었는지는 이것만 센다 |
| `LackRestB` | `RestStartB and BadCount <= 600` | 여유가 모자라 쉬기 시작. 쉬기 시작(RestStartB) 가운데 집 여유가 6A보다 작아 끊기는 것이다. 다른 전기 제품이 많이 쓴 때뿐 아니라 집 한도 값이 작아진 때도 든다. 옆 차에 밀려 끊긴 것(BehindRestB)은 들지 않는다. 센서의 정상값이 60초(600주기) 넘게 없어서 끊기는 것은 여유와 관계없이 들지 않는다. 1시간에 몇 번 쉬었는지는 이것만 센다 |
| `LeadA` | `Split and PrioA and not PrioB` | 둘로 나누는 때(Split)이고 커넥터 A에 우선이 걸려 있다. 우선은 한쪽에만 걸리므로 이때 B에는 우선이 없다 |
| `LeadB` | `Split and PrioB and not PrioA` | 둘로 나누는 때(Split)이고 커넥터 B에 우선이 걸려 있다. 우선은 한쪽에만 걸리므로 이때 A에는 우선이 없다 |
| `MayRunA` | `not Both or JoinWait == 0 or pre(RelayA) or (not pre(RelayB) and not ResumeSwap)` | 커넥터 A를 붙이는 순서가 되었다. 다음 가운데 하나라도 맞으면 참이다. (1) 둘 다 전기를 받을 차례인 것이 아니다(Both가 거짓). (2) 두 번째 릴레이를 붙이기까지의 기다림이 끝났다(JoinWait가 0). (3) 직전 주기에 A에 전기가 통했다. (4) 직전 주기에 B에 전기가 통하지 않았고, 정전 뒤 이어서 하는 두 대 가운데 B가 먼저인 때(ResumeSwap)가 아니다. 그 밖에 둘 다 통하지 않던 때에는 A가 먼저이기 때문이다 |
| `MayRunB` | `not Both or JoinWait == 0 or pre(RelayB) or (not pre(RelayA) and ResumeSwap)` | 커넥터 B를 붙이는 순서가 되었다. 다음 가운데 하나라도 맞으면 참이다. (1) 둘 다 전기를 받을 차례인 것이 아니다(Both가 거짓). (2) 두 번째 릴레이를 붙이기까지의 기다림이 끝났다(JoinWait가 0). (3) 직전 주기에 B에 전기가 통했다. (4) 직전 주기에 A에 전기가 통하지 않았고, 정전 뒤 이어서 하는 두 대 가운데 B가 먼저이다(ResumeSwap). 그 밖에 둘 다 통하지 않던 때에는 A가 먼저이다 |
| `NewBesideA` | `NewStartA and CarA in {'NotReady','Request'} and pre(RelayB) and CarB == 'Request'` | 옆이 충전 중일 때의 새 시작. 직전 주기에 커넥터 A의 신청이 없었고 커넥터 B에는 전기가 통하고 있었고 B의 차가 이번 주기에도 충전을 요구하며, 이번 주기에 A에서 새로 시작했고(NewStartA) A에 차가 꽂혀 있으며 다 차지 않았다 |
| `NewBesideB` | `NewStartB and CarB in {'NotReady','Request'} and pre(RelayA) and CarA == 'Request'` | 옆이 충전 중일 때의 새 시작. 직전 주기에 커넥터 B의 신청이 없었고 커넥터 A에는 전기가 통하고 있었고 A의 차가 이번 주기에도 충전을 요구하며, 이번 주기에 B에서 새로 시작했고(NewStartB) B에 차가 꽂혀 있으며 다 차지 않았다 |
| `NewStartA` | `(StartPressA or AutoStartA or ReleaseStartA or PrioTakeA) and not pre(SessionA)` | 새 시작. 직전 주기에 신청이 없었고 이번 주기에 시작(StartPressA)했거나 예약으로 저절로 시작했거나(AutoStartA) 예약을 꺼서 시작했거나(ReleaseStartA) 우선 충전 버튼으로 시작했다(PrioTakeA) |
| `NewStartB` | `(StartPressB or AutoStartB or ReleaseStartB or PrioTakeB) and not pre(SessionB)` | 새 시작. 직전 주기에 신청이 없었고 이번 주기에 시작(StartPressB)했거나 예약으로 저절로 시작했거나(AutoStartB) 예약을 꺼서 시작했거나(ReleaseStartB) 우선 충전 버튼으로 시작했다(PrioTakeB) |
| `OverA` | `pre(SessionA) and pre(RelayA) and MeasA > pre(OfferA) + 10` | 과전류. 직전 주기에 신청이 살아 있고 전기가 통했고 이번 주기의 측정 전류가 직전 주기에 내준 전류(OfferA)보다 1.0A(값 10) 넘게 많다. 정확히 1.0A 많은 것은 과전류가 아니다 |
| `OverB` | `pre(SessionB) and pre(RelayB) and MeasB > pre(OfferB) + 10` | 과전류. 직전 주기에 신청이 살아 있고 전기가 통했고 이번 주기의 측정 전류가 직전 주기에 내준 전류(OfferB)보다 1.0A(값 10) 넘게 많다. 정확히 1.0A 많은 것은 과전류가 아니다 |
| `OverTripA` | `OverCountA > 50 or HomeOverA` | 과전류 차단 조건. 과전류가 50주기(5초)를 넘겨 51주기째 이어졌거나, 집 한도를 넘기는 과전류(HomeOverA)이다 |
| `OverTripB` | `OverCountB > 50 or HomeOverB` | 과전류 차단 조건. 과전류가 50주기(5초)를 넘겨 51주기째 이어졌거나, 집 한도를 넘기는 과전류(HomeOverB)이다 |
| `PrioAskA` | `PrioTapA and not ResetWaitA and CarA in {'NotReady','Request'} and not StopActA and not UnlockTapA and (pre(SessionA) or StartPressA or AutoStartA or ((pre(SchedOutA) or pre(SchedSkipA)) and pre(OwnerA) != 0 and not pre(OwnerStopA)))` | 우선을 걸 수 있는 버튼 누름. 우선 충전 버튼을 새로 눌렀고(PrioTapA), 이번 주기부터 리셋을 기다리게 된 것(ResetWaitA)이 아니고, 차가 꽂혀 있으며 다 차지 않았고, 듣는 정지 버튼도 시작한 카드를 다시 댄 것도 없고, 충전이 걸려 있다. 충전이 걸려 있다는 것은 다음 가운데 하나이다. (1) 직전 주기에 충전 신청이 살아 있었다. (2) 바로 이번 주기에 시작했다(StartPressA나 AutoStartA). (3) 직전 주기가 예약 시간 밖이거나(SchedOutA) 건너뛰는 예약 시간이었고(SchedSkipA) 카드가 등록되어 있었고(OwnerA의 직전 값이 0이 아님) 주인이 카드로 멈춘 차가 아니다(OwnerStopA의 직전 값이 거짓). 카드를 다시 댈 필요는 없다. 충전이 걸려 있지 않을 때 누른 것은 없는 것과 같고 기억하지도 않는다 |
| `PrioAskB` | `PrioTapB and not ResetWaitB and CarB in {'NotReady','Request'} and not StopActB and not UnlockTapB and (pre(SessionB) or StartPressB or AutoStartB or ((pre(SchedOutB) or pre(SchedSkipB)) and pre(OwnerB) != 0 and not pre(OwnerStopB)))` | 우선을 걸 수 있는 버튼 누름. 우선 충전 버튼을 새로 눌렀고(PrioTapB), 이번 주기부터 리셋을 기다리게 된 것(ResetWaitB)이 아니고, 차가 꽂혀 있으며 다 차지 않았고, 듣는 정지 버튼도 시작한 카드를 다시 댄 것도 없고, 충전이 걸려 있다. 충전이 걸려 있다는 것은 다음 가운데 하나이다. (1) 직전 주기에 충전 신청이 살아 있었다. (2) 바로 이번 주기에 시작했다(StartPressB나 AutoStartB). (3) 직전 주기가 예약 시간 밖이거나(SchedOutB) 건너뛰는 예약 시간이었고(SchedSkipB) 카드가 등록되어 있었고(OwnerB의 직전 값이 0이 아님) 주인이 카드로 멈춘 차가 아니다(OwnerStopB의 직전 값이 거짓). 카드를 다시 댈 필요는 없다. 충전이 걸려 있지 않을 때 누른 것은 없는 것과 같고 기억하지도 않는다 |
| `PrioTakeA` | `PrioAskA` | 우선을 걺. 이번 주기에 커넥터 A에서 우선을 걸 수 있게 버튼을 눌렀다(PrioAskA). 같은 주기에 커넥터 B에서도 그렇게 눌렀으면 A에 건다 |
| `PrioTakeB` | `PrioAskB and not PrioAskA` | 우선을 걺. 이번 주기에 커넥터 B에서 우선을 걸 수 있게 버튼을 눌렀다(PrioAskB). 같은 주기에 커넥터 A에서도 그렇게 눌렀으면 A가 먼저이므로 B는 걸지 못한다 |
| `PrioTapA` | `PrioBtnA and not pre(PrioHeldA)` | 커넥터 A의 우선 충전 버튼을 새로 누름. 이번 주기에 눌려 있고 직전 주기에는 눌려 있지 않았다. 전원이 들어온 뒤 첫 주기에 이미 눌려 있던 것은 새로 누른 것이 아니다 |
| `PrioTapB` | `PrioBtnB and not pre(PrioHeldB)` | 커넥터 B의 우선 충전 버튼을 새로 누름. 이번 주기에 눌려 있고 직전 주기에는 눌려 있지 않았다. 전원이 들어온 뒤 첫 주기에 이미 눌려 있던 것은 새로 누른 것이 아니다 |
| `ReadyA` | `CanRunA and not YieldingA` | 커넥터 A가 전기를 받을 차례이다. CanRunA(신청이 살아 있고, 차가 충전을 요구하고, 집 전기가 모자라지 않고, 고장 난 상태가 아니고, 다시 붙이기 전의 기다림이 없음)이고 옆 차에 양보하는 중(YieldingA)이 아니다 |
| `ReadyB` | `CanRunB and not YieldingB` | 커넥터 B가 전기를 받을 차례이다. CanRunB(신청이 살아 있고, 차가 충전을 요구하고, 집 전기가 모자라지 않고, 고장 난 상태가 아니고, 다시 붙이기 전의 기다림이 없음)이고 옆 차에 양보하는 중(YieldingB)이 아니다 |
| `ReleaseStartA` | `pre(SchedArmedA) and not pre(OwnerStopA) and not SchedOnA and CarA in {'NotReady','Request'} and not StopActA and not UnlockTapA` | 예약을 꺼서 시작. 직전 주기에 카드가 등록된 채 예약의 시작 시각을 기다리고 있었고(SchedArmedA의 직전 값이 참. 건너뛰기로 한 때는 아님), 주인이 카드로 멈춘 차가 아니고(OwnerStopA의 직전 값이 거짓), 이번 주기에 예약이 꺼졌으며, 차가 꽂혀 있고 다 차지 않았고, 듣는 정지 버튼도 시작한 카드를 다시 댄 것도 없다 |
| `ReleaseStartB` | `pre(SchedArmedB) and not pre(OwnerStopB) and not SchedOnB and CarB in {'NotReady','Request'} and not StopActB and not UnlockTapB` | 예약을 꺼서 시작. 직전 주기에 카드가 등록된 채 예약의 시작 시각을 기다리고 있었고(SchedArmedB의 직전 값이 참. 건너뛰기로 한 때는 아님), 주인이 카드로 멈춘 차가 아니고(OwnerStopB의 직전 값이 거짓), 이번 주기에 예약이 꺼졌으며, 차가 꽂혀 있고 다 차지 않았고, 듣는 정지 버튼도 시작한 카드를 다시 댄 것도 없다 |
| `ResetOkA` | `ResetPress and pre(NeedResetA) and not FaultCauseA` | 리셋이 들음. 직전 주기에 커넥터 A가 리셋을 기다리고 있었고(NeedResetA) 이번 주기에 고장 원인(FaultCauseA)이 없는데 리셋 버튼을 새로 눌렀다 |
| `ResetOkB` | `ResetPress and pre(NeedResetB) and not FaultCauseB` | 리셋이 들음. 직전 주기에 커넥터 B가 리셋을 기다리고 있었고(NeedResetB) 이번 주기에 고장 원인(FaultCauseB)이 없는데 리셋 버튼을 새로 눌렀다 |
| `ResetPress` | `ResetBtn and not pre(ResetHeld)` | 리셋 버튼을 새로 누름. 이번 주기에 눌려 있고 직전 주기에는 눌려 있지 않았다. 전원이 들어온 뒤 첫 주기에 이미 눌려 있던 것은 새로 누른 것이 아니다 |
| `ResetWaitA` | `NeedResetA and not pre(NeedResetA)` | 커넥터 A가 이번 주기부터 리셋을 기다리게 됨. 세 번째 고장이 났거나 정전 전의 리셋 기다림을 되살린 주기이다 |
| `ResetWaitB` | `NeedResetB and not pre(NeedResetB)` | 커넥터 B가 이번 주기부터 리셋을 기다리게 됨. 세 번째 고장이 났거나 정전 전의 리셋 기다림을 되살린 주기이다 |
| `RestBlockA` | `LongRestA and RestAge1A < 3000` | 길게 쉬는 중. 여유가 모자라 쉰 것(LackRestA)이 최근 1시간 안에 세 번째 이상이고 그렇게 쉬기 시작한 지 3000주기(5분)가 지나지 않았다. 정확히 5분이면 지난 것이다 |
| `RestBlockB` | `LongRestB and RestAge1B < 3000` | 길게 쉬는 중. 여유가 모자라 쉰 것(LackRestB)이 최근 1시간 안에 세 번째 이상이고 그렇게 쉬기 시작한 지 3000주기(5분)가 지나지 않았다. 정확히 5분이면 지난 것이다 |
| `RestCancelA` | `pre(SessionA) and pre(PausedA) and StartPressA and not InFaultA and not pre(ResumeHoldA)` | 쉬는 중의 취소. 직전 주기에 신청이 살아 있으면서 충전하다가 쉬는 중(PausedA)이었고 직전 주기에 정전 뒤 이어서 하기 전의 5분이나 1분을 기다리는 중(ResumeHoldA)이 아니었고 이번 주기에 고장 난 상태도 아닌데(InFaultA가 아님) 이번 주기에 시작(StartPressA)이 일어났다. 이때의 시작은 새 신청이 아니라 취소이다 |
| `RestCancelB` | `pre(SessionB) and pre(PausedB) and StartPressB and not InFaultB and not pre(ResumeHoldB)` | 쉬는 중의 취소. 직전 주기에 신청이 살아 있으면서 충전하다가 쉬는 중(PausedB)이었고 직전 주기에 정전 뒤 이어서 하기 전의 5분이나 1분을 기다리는 중(ResumeHoldB)이 아니었고 이번 주기에 고장 난 상태도 아닌데(InFaultB가 아님) 이번 주기에 시작(StartPressB)이 일어났다. 이때의 시작은 새 신청이 아니라 취소이다 |
| `RestStartA` | `pre(RelayA) and HomeShort and CarA == 'Request' and not UnlockTapA and not OverTripA` | 쉬기 시작. 직전 주기에 전기가 통하고 있었는데 이번 주기에 집 전기가 모자라(HomeShort) 끊긴다. 차는 계속 충전을 요구하고, 시작한 카드를 다시 대거나 과전류로 끊기는 것이 아니다. 처음 시작할 때 모자라 기다리는 것은 쉬기 시작이 아니다 |
| `RestStartB` | `pre(RelayB) and HomeShort and CarB == 'Request' and not UnlockTapB and not OverTripB` | 쉬기 시작. 직전 주기에 전기가 통하고 있었는데 이번 주기에 집 전기가 모자라(HomeShort) 끊긴다. 차는 계속 충전을 요구하고, 시작한 카드를 다시 대거나 과전류로 끊기는 것이 아니다. 처음 시작할 때 모자라 기다리는 것은 쉬기 시작이 아니다 |
| `RestWaitA` | `HoldCountA > 0 or RestBlockA or SunHoldA > 0 or ResumeHoldA` | 커넥터 A에 다시 붙이기 전의 기다림이 남아 있다. 여유가 10초 이어지기를 기다리거나 옆 차에 밀려 기다리는 중(HoldCountA가 0보다 큼)이거나 길게 쉬는 중(RestBlockA)이거나 태양광의 남는 전기를 기다리는 중(SunHoldA가 0보다 큼)이거나 정전 뒤 이어서 하기 전의 5분이나 1분을 기다리는 중(ResumeHoldA)이다 |
| `RestWaitB` | `HoldCountB > 0 or RestBlockB or SunHoldB > 0 or ResumeHoldB` | 커넥터 B에 다시 붙이기 전의 기다림이 남아 있다. 여유가 10초 이어지기를 기다리거나 옆 차에 밀려 기다리는 중(HoldCountB가 0보다 큼)이거나 길게 쉬는 중(RestBlockB)이거나 태양광의 남는 전기를 기다리는 중(SunHoldB가 0보다 큼)이거나 정전 뒤 이어서 하기 전의 5분이나 1분을 기다리는 중(ResumeHoldB)이다 |
| `RestingA` | `PausedA or HoldCountA > 0 or RestBlockA or SunHoldA > 0` | 커넥터 A가 쉬거나 모자란 뒤의 기다림을 채우는 중이다. 충전하다가 쉬는 중(PausedA. 고장이나 태양광 부족으로 쉬는 것과 옆 차에 밀려 쉬는 것과 정전 뒤 이어서 하기를 기다리는 것도 듦)이거나 집 전기나 태양광이 모자랐거나 옆 차에 밀린 뒤의 기다림(HoldCountA나 RestBlockA나 SunHoldA)이 남아 있다 |
| `RestingB` | `PausedB or HoldCountB > 0 or RestBlockB or SunHoldB > 0` | 커넥터 B가 쉬거나 모자란 뒤의 기다림을 채우는 중이다. 충전하다가 쉬는 중(PausedB. 고장이나 태양광 부족으로 쉬는 것과 옆 차에 밀려 쉬는 것과 정전 뒤 이어서 하기를 기다리는 것도 듦)이거나 집 전기나 태양광이 모자랐거나 옆 차에 밀린 뒤의 기다림(HoldCountB나 RestBlockB나 SunHoldB)이 남아 있다 |
| `RestoreA` | `BootNow and not pre(SessionA) and not pre(GuardA) and SavedOk and SavedUserA != 0 and SavedLampA in {'Charging','Waiting'} and CarA != 'NoCar'` | 커넥터 A의 정전 직전 카드 등록을 되살림. 전원이 켜진 뒤 첫 주기(BootNow)이고(그래서 직전 주기의 신청도 카드에 묶인 것(GuardA)도 없다), 기록이 있고(SavedOk), 등록된 카드가 있었고(SavedUserA가 0이 아님), 정전 직전 표시등(SavedLampA)이 충전 중이나 기다리는 중이었고, 지금 차가 꽂혀 있다 |
| `RestoreB` | `BootNow and not pre(SessionB) and not pre(GuardB) and SavedOk and SavedUserB != 0 and SavedLampB in {'Charging','Waiting'} and CarB != 'NoCar'` | 커넥터 B의 정전 직전 카드 등록을 되살림. 전원이 켜진 뒤 첫 주기(BootNow)이고(그래서 직전 주기의 신청도 카드에 묶인 것(GuardB)도 없다), 기록이 있고(SavedOk), 등록된 카드가 있었고(SavedUserB가 0이 아님), 정전 직전 표시등(SavedLampB)이 충전 중이나 기다리는 중이었고, 지금 차가 꽂혀 있다 |
| `ResumeA` | `RestoreA and CarA in {'NotReady','Request'} and (not SchedOnA or ResumePrioA or CutInA or (SchedTimeA and not SavedNeedResetA and (SavedLampA == 'Charging' or not StopBtnA)))` | 커넥터 A가 정전 전의 충전을 이어서 하기로 함. 카드 등록을 되살리고(RestoreA) 차가 다 차지 않았으며, 다음 가운데 하나이다. (1) 예약이 꺼져 있다. (2) 우선을 되살린다(ResumePrioA). (3) 전기가 끊긴 때가 예약 시각대 안이었다(CutInA). (4) 정전된 사이에 시작 시각이 지났거나, 충전하던 차인데 정전된 시간이 10000분이어서 끊긴 시각을 알 수 없으며, 지금 예약 시각대 안(SchedTimeA)이고, 리셋을 기다리던 커넥터가 아니다. 이때 정지 버튼이 눌려 있으면 정전 직전 표시등이 충전 중이던 차만 든다. 모두 아니면 카드 등록만 되살아나 다음 시작 시각을 기다린다 |
| `ResumeB` | `RestoreB and CarB in {'NotReady','Request'} and (not SchedOnB or ResumePrioB or CutInB or (SchedTimeB and not SavedNeedResetB and (SavedLampB == 'Charging' or not StopBtnB)))` | 커넥터 B가 정전 전의 충전을 이어서 하기로 함. 카드 등록을 되살리고(RestoreB) 차가 다 차지 않았으며, 다음 가운데 하나이다. (1) 예약이 꺼져 있다. (2) 우선을 되살린다(ResumePrioB). (3) 전기가 끊긴 때가 예약 시각대 안이었다(CutInB). (4) 정전된 사이에 시작 시각이 지났거나, 충전하던 차인데 정전된 시간이 10000분이어서 끊긴 시각을 알 수 없으며, 지금 예약 시각대 안(SchedTimeB)이고, 리셋을 기다리던 커넥터가 아니다. 이때 정지 버튼이 눌려 있으면 정전 직전 표시등이 충전 중이던 차만 든다. 모두 아니면 카드 등록만 되살아나 다음 시작 시각을 기다린다 |
| `ResumeBackA` | `BackLeftA > 0` | 정전 뒤 이어서 하기를 기다리다 카드로 멈춘 차를 아직 다시 시작할 수 있음. 남은 주기(BackLeftA)가 있다. 이때 커넥터 A의 시작 버튼을 새로 누르면 카드를 다시 대지 않아도 이어서 하기를 다시 기다린다 |
| `ResumeBackB` | `BackLeftB > 0` | 정전 뒤 이어서 하기를 기다리다 카드로 멈춘 차를 아직 다시 시작할 수 있음. 남은 주기(BackLeftB)가 있다. 이때 커넥터 B의 시작 버튼을 새로 누르면 카드를 다시 대지 않아도 이어서 하기를 다시 기다린다 |
| `ResumePrioA` | `RestoreA and SavedPrioA and not SavedPrioB and not SavedNeedResetA` | 커넥터 A의 정전 직전 우선을 되살림. 카드 등록을 되살리고(RestoreA) 정전 직전에 우선이 A에만 걸려 있었고 A가 리셋을 기다리지 않았다. 기록에 두 우선이 함께 걸려 있으면 틀린 기록이므로 어느 쪽도 되살리지 않는다 |
| `ResumePrioB` | `RestoreB and SavedPrioB and not SavedPrioA and not SavedNeedResetB` | 커넥터 B의 정전 직전 우선을 되살림. 카드 등록을 되살리고(RestoreB) 정전 직전에 우선이 B에만 걸려 있었고 B가 리셋을 기다리지 않았다. 기록에 두 우선이 함께 걸려 있으면 틀린 기록이므로 어느 쪽도 되살리지 않는다 |
| `ResumeSwap` | `ResumeBFirst and pre(ResumeDueA) and pre(ResumeDueB)` | 정전 뒤 이어서 할 것이 두 커넥터에 모두 남아 있고(ResumeDueA와 ResumeDueB의 직전 값이 참) B가 먼저이다(ResumeBFirst). 참이면 둘 다 받을 차례일 때 A 대신 B를 먼저 붙인다 |
| `SavedResetA` | `BootNow and SavedOk and SavedNeedResetA` | 커넥터 A가 정전 직전에 리셋을 기다리고 있었음을 첫 주기에 되살림. 차나 카드가 있는지와 관계없다 |
| `SavedResetB` | `BootNow and SavedOk and SavedNeedResetB` | 커넥터 B가 정전 직전에 리셋을 기다리고 있었음을 첫 주기에 되살림. 차나 카드가 있는지와 관계없다 |
| `SchedArmedA` | `SchedWaitA and not SchedSkipA and OwnerA != 0 and not SessionA` | 커넥터 A의 예약이 다가오는 시작 시각에 저절로 시작하려고 기다린다. 예약 시각을 기다리는 때(SchedWaitA)이고, 그 예약 시간을 건너뛰기로 하지 않았고(SchedSkipA가 거짓), 카드가 등록되어 있고(OwnerA가 0이 아님), 충전 신청이 없다(SessionA가 거짓. 우선이 걸려 예약 시간 밖에 충전하는 때가 아님) |
| `SchedArmedB` | `SchedWaitB and not SchedSkipB and OwnerB != 0 and not SessionB` | 커넥터 B의 예약이 다가오는 시작 시각에 저절로 시작하려고 기다린다. 예약 시각을 기다리는 때(SchedWaitB)이고, 그 예약 시간을 건너뛰기로 하지 않았고(SchedSkipB가 거짓), 카드가 등록되어 있고(OwnerB가 0이 아님), 충전 신청이 없다(SessionB가 거짓. 우선이 걸려 예약 시간 밖에 충전하는 때가 아님) |
| `SchedOutA` | `SchedOnA and not SchedWinA` | 커넥터 A의 예약 시간 밖. 예약이 켜져 있고 예약 시간 안(SchedWinA. 정전된 시간만큼 이어서 충전하는 중도 듦)이 아니다 |
| `SchedOutB` | `SchedOnB and not SchedWinB` | 커넥터 B의 예약 시간 밖. 예약이 켜져 있고 예약 시간 안(SchedWinB. 정전된 시간만큼 이어서 충전하는 중도 듦)이 아니다 |
| `SchedTimeA` | `(SchedBeginA <= Clock and Clock < SchedEndA if SchedBeginA <= SchedEndA else Clock >= SchedBeginA or Clock < SchedEndA)` | 커넥터 A의 예약 시각대 안. 예약이 켜져 있는지와 관계없이 현재 시각이 설정된 시작 시각부터 끝 시각 바로 앞까지이다. 끝 시각이 시작 시각보다 작으면 자정을 넘긴다. 두 시각이 같으면 언제나 밖이다 |
| `SchedTimeB` | `(SchedBeginB <= Clock and Clock < SchedEndB if SchedBeginB <= SchedEndB else Clock >= SchedBeginB or Clock < SchedEndB)` | 커넥터 B의 예약 시각대 안. 예약이 켜져 있는지와 관계없이 현재 시각이 설정된 시작 시각부터 끝 시각 바로 앞까지이다. 끝 시각이 시작 시각보다 작으면 자정을 넘긴다. 두 시각이 같으면 언제나 밖이다 |
| `SchedWaitA` | `SchedOutA and SchedBeginA != SchedEndA` | 커넥터 A가 예약 시각을 기다리는 때. 예약 시간 밖(SchedOutA)이고 두 시각이 서로 다르다. 두 시각이 같으면 올 예약 시간이 없으므로 기다리는 때가 아니다 |
| `SchedWaitB` | `SchedOutB and SchedBeginB != SchedEndB` | 커넥터 B가 예약 시각을 기다리는 때. 예약 시간 밖(SchedOutB)이고 두 시각이 서로 다르다. 두 시각이 같으면 올 예약 시간이 없으므로 기다리는 때가 아니다 |
| `SchedWinA` | `SchedOnA and (SchedTimeA or ExtLeftA > 0)` | 커넥터 A의 예약 시간 안. 예약이 켜져 있고, 현재 시각이 시작 시각부터 끝 시각 바로 앞까지이거나(SchedTimeA) 정전된 시간만큼 이어서 충전하는 중이다(ExtLeftA가 0보다 큼). 시작 시각 정각은 안이고 끝 시각 정각은 밖이다. 끝 시각이 시작 시각보다 작으면 자정을 넘긴다. 두 시각이 같으면 이어서 충전하는 중이 아닌 한 언제나 밖이다 |
| `SchedWinB` | `SchedOnB and (SchedTimeB or ExtLeftB > 0)` | 커넥터 B의 예약 시간 안. 예약이 켜져 있고, 현재 시각이 시작 시각부터 끝 시각 바로 앞까지이거나(SchedTimeB) 정전된 시간만큼 이어서 충전하는 중이다(ExtLeftB가 0보다 큼). 시작 시각 정각은 안이고 끝 시각 정각은 밖이다. 끝 시각이 시작 시각보다 작으면 자정을 넘긴다. 두 시각이 같으면 이어서 충전하는 중이 아닌 한 언제나 밖이다 |
| `ShareA` | `min(TopA, HomeRoom - min(HomeRoom // 3, TopB)) if LeadA else min(TopA, HomeRoom - min(TopB, HomeRoom - min(HomeRoom // 3, TopA))) if LeadB else min(min(HomeRoom // 2, min(CableA, CableB)), min(SunLimA, SunLimB)) if Split else min(HomeRoom, SunLimA)` | 커넥터 A의 몫. 다음 가운데 먼저 맞는 것이다. (1) 둘로 나누는데 A에 우선이 걸려 있으면(LeadA) 집 여유(HomeRoom)에서 B에 줄 값(집 여유의 3분의 1(버림)과 TopB 가운데 작은 값)을 뺀 값과 TopA 가운데 작은 값이다. (2) 둘로 나누는데 B에 우선이 걸려 있으면(LeadB) 집 여유에서 B의 몫(ShareB의 (1)과 같은 식)을 뺀 값과 TopA 가운데 작은 값이다. 그래서 우선 쪽은 케이블이나 온도로 정해진 상한(Top)에 걸리지 않으면 다른 쪽의 두 배 이상이고, 상한에 걸리면 남는 것을 다른 쪽이 받는다. (3) 그 밖에 둘로 나누는 때(Split)에는 집 여유의 절반(0.1A보다 작은 나머지는 버림)과 두 케이블 값과 두 커넥터의 태양광 몫(SunLimA와 SunLimB) 가운데 가장 작은 값이고 두 커넥터의 몫이 같다. (4) 나누지 않으면 집 여유와 자기 태양광 몫(SunLimA) 가운데 작은 값이다. 집 여유가 6A 이상 12A 미만이면 절반은 6A보다 작다(3.0~5.9A). 혼자일 때 자기 케이블 값은 OfferA를 정할 때 따로 본다 |
| `ShareB` | `min(TopB, HomeRoom - min(HomeRoom // 3, TopA)) if LeadB else min(TopB, HomeRoom - min(TopA, HomeRoom - min(HomeRoom // 3, TopB))) if LeadA else min(min(HomeRoom // 2, min(CableB, CableA)), min(SunLimB, SunLimA)) if Split else min(HomeRoom, SunLimB)` | 커넥터 B의 몫. 다음 가운데 먼저 맞는 것이다. (1) 둘로 나누는데 B에 우선이 걸려 있으면(LeadB) 집 여유(HomeRoom)에서 A에 줄 값(집 여유의 3분의 1(버림)과 TopA 가운데 작은 값)을 뺀 값과 TopB 가운데 작은 값이다. (2) 둘로 나누는데 A에 우선이 걸려 있으면(LeadA) 집 여유에서 A의 몫(ShareA의 (1)과 같은 식)을 뺀 값과 TopB 가운데 작은 값이다. 그래서 우선 쪽은 케이블이나 온도로 정해진 상한(Top)에 걸리지 않으면 다른 쪽의 두 배 이상이고, 상한에 걸리면 남는 것을 다른 쪽이 받는다. (3) 그 밖에 둘로 나누는 때(Split)에는 집 여유의 절반(0.1A보다 작은 나머지는 버림)과 두 케이블 값과 두 커넥터의 태양광 몫(SunLimB와 SunLimA) 가운데 가장 작은 값이고 두 커넥터의 몫이 같다. (4) 나누지 않으면 집 여유와 자기 태양광 몫(SunLimB) 가운데 작은 값이다. 집 여유가 6A 이상 12A 미만이면 절반은 6A보다 작다(3.0~5.9A). 혼자일 때 자기 케이블 값은 OfferB를 정할 때 따로 본다 |
| `SkipEndA` | `pre(SchedSeenA) and not SchedWinA` | 커넥터 A의 예약 시간이 막 끝남. 직전 주기에는 예약 시간 안이고 차가 꽂혀 있었는데(SchedSeenA의 직전 값이 참) 이번 주기는 예약 시간 안이 아니다 |
| `SkipEndB` | `pre(SchedSeenB) and not SchedWinB` | 커넥터 B의 예약 시간이 막 끝남. 직전 주기에는 예약 시간 안이고 차가 꽂혀 있었는데(SchedSeenB의 직전 값이 참) 이번 주기는 예약 시간 안이 아니다 |
| `SkipPressA` | `StopActA and not pre(PrioA) and (pre(OwnerA) != 0 or RestoreA or CardNow != 0) and ((SchedWaitA and not pre(StopHeldA)) or (SchedWinA and not pre(SchedSeenA)) or (SchedWinA and pre(ResumeDueA) and pre(AutoReqA)))` | 커넥터 A에서 건너뛰기를 누름. 묶여 있지 않은(GuardA가 거짓이던) 커넥터의 정지 버튼이 눌려 있고(StopActA), 직전 주기에 우선이 걸려 있지 않았고(PrioA), 카드가 등록되어 있거나 이번 주기에 등록을 되살리거나(RestoreA) 시작에 쓸 수 있는 카드가 기다리고 있으며(CardNow가 0이 아님), 다음 가운데 하나이다. (1) 예약 시각을 기다리는 때(SchedWaitA)에 새로 눌렀다(직전 주기에는 눌려 있지 않았음). (2) 예약 시간 안에 차가 꽂혀 있는 첫 주기(SchedSeenA의 직전 값이 거짓)에 눌려 있다. (3) 정전된 사이에 시작 시각이 지나 예약 시간 안에서 이어서 하기를 기다리는 중(ResumeDueA와 AutoReqA의 직전 값이 참)에 눌려 있다 |
| `SkipPressB` | `StopActB and not pre(PrioB) and (pre(OwnerB) != 0 or RestoreB or CardNow != 0) and ((SchedWaitB and not pre(StopHeldB)) or (SchedWinB and not pre(SchedSeenB)) or (SchedWinB and pre(ResumeDueB) and pre(AutoReqB)))` | 커넥터 B에서 건너뛰기를 누름. 묶여 있지 않은(GuardB가 거짓이던) 커넥터의 정지 버튼이 눌려 있고(StopActB), 직전 주기에 우선이 걸려 있지 않았고(PrioB), 카드가 등록되어 있거나 이번 주기에 등록을 되살리거나(RestoreB) 시작에 쓸 수 있는 카드가 기다리고 있으며(CardNow가 0이 아님), 다음 가운데 하나이다. (1) 예약 시각을 기다리는 때(SchedWaitB)에 새로 눌렀다(직전 주기에는 눌려 있지 않았음). (2) 예약 시간 안에 차가 꽂혀 있는 첫 주기(SchedSeenB의 직전 값이 거짓)에 눌려 있다. (3) 정전된 사이에 시작 시각이 지나 예약 시간 안에서 이어서 하기를 기다리는 중(ResumeDueB와 AutoReqB의 직전 값이 참)에 눌려 있다 |
| `SolarActA` | `SolarOnA and not SchedWinA and not PrioOnA` | 커넥터 A의 태양광 모드가 작동함. 태양광 모드가 켜져 있고(SolarOnA) 예약 시간 안(SchedWinA)도 아니고 우선이 걸린 것(PrioOnA)도 아니다 |
| `SolarActB` | `SolarOnB and not SchedWinB and not PrioOnB` | 커넥터 B의 태양광 모드가 작동함. 태양광 모드가 켜져 있고(SolarOnB) 예약 시간 안(SchedWinB)도 아니고 우선이 걸린 것(PrioOnB)도 아니다 |
| `Split` | `Both and JoinWait <= 10` | 둘로 나누는 때. 둘 다 전기를 받을 차례이고(Both) 두 번째 릴레이가 이미 붙어 있거나 1초(10주기) 안에 붙는다 |
| `StartPressA` | `StartBtnA and not pre(StartHeldA) and not StopActA and not UnlockTapA and (CardStartA or pre(SessionA) or pre(GuardA) or (pre(SchedMissA) and pre(OwnerA) != 0) or pre(FaultKeepA) or pre(ResumeBackA))` | 시작. 듣는 정지 버튼(StopActA)도 없고 시작한 카드를 다시 댄 것(UnlockTapA)도 아닌 주기에 시작 버튼을 새로 눌렀고(직전 주기에는 눌려 있지 않았음), 카드로 시작했거나(CardStartA) 직전 주기에 신청이 살아 있었거나 직전 주기에 시작한 카드에 묶여 있었거나(GuardA) 카드가 등록된 차의 예약 시작이 리셋을 기다리는 동안 지나갔거나(SchedMissA의 직전 값이 참) 고장으로 풀린 채 카드가 아직 유효했거나(FaultKeepA의 직전 값이 참) 정전 뒤 이어서 하기를 기다리다 카드로 멈춘 지 10분이 지나지 않았다(ResumeBackA의 직전 값이 참). 신청이 살아 있거나 묶여 있으면 이미 카드로 시작한 커넥터이므로 카드를 다시 대지 않아도 된다. 카드 없이 누른 시작 버튼과 전원이 들어온 뒤 첫 주기에 이미 눌려 있던 시작 버튼은 시작이 아니다 |
| `StartPressB` | `StartBtnB and not pre(StartHeldB) and not StopActB and not UnlockTapB and (CardStartB or pre(SessionB) or pre(GuardB) or (pre(SchedMissB) and pre(OwnerB) != 0) or pre(FaultKeepB) or pre(ResumeBackB))` | 시작. 듣는 정지 버튼(StopActB)도 없고 시작한 카드를 다시 댄 것(UnlockTapB)도 아닌 주기에 시작 버튼을 새로 눌렀고(직전 주기에는 눌려 있지 않았음), 카드로 시작했거나(CardStartB) 직전 주기에 신청이 살아 있었거나 직전 주기에 시작한 카드에 묶여 있었거나(GuardB) 카드가 등록된 차의 예약 시작이 리셋을 기다리는 동안 지나갔거나(SchedMissB의 직전 값이 참) 고장으로 풀린 채 카드가 아직 유효했거나(FaultKeepB의 직전 값이 참) 정전 뒤 이어서 하기를 기다리다 카드로 멈춘 지 10분이 지나지 않았다(ResumeBackB의 직전 값이 참). 신청이 살아 있거나 묶여 있으면 이미 카드로 시작한 커넥터이므로 카드를 다시 대지 않아도 된다. 카드 없이 누른 시작 버튼과 전원이 들어온 뒤 첫 주기에 이미 눌려 있던 시작 버튼은 시작이 아니다 |
| `StepMin` | `(Clock - pre(Clock) + 1440) % 1440` | 직전 주기부터 이번 주기까지 현재 시각(Clock)으로 지난 분. 자정을 넘으면 1440을 더해 세고, 시각이 뒤로 가면 다음 날이 된 것으로 센다. 첫 주기(BootNow)에는 쓰지 않는다 |
| `StopActA` | `StopBtnA and not pre(GuardA) and not BoundBackA` | 듣는 정지 버튼. 커넥터 A의 정지 버튼이 눌려 있고 직전 주기에 커넥터 A가 시작한 카드에 묶여 있지 않았고(GuardA) 이번 주기에 정전 전의 카드에 다시 묶는 것(BoundBackA)도 아니다. 묶여 있는 동안의 정지 버튼은 누가 눌러도 없는 것과 같다. 고장으로 잠금이 풀렸어도 충전하던 신청이 살아 있으면 묶여 있는 동안이다 |
| `StopActB` | `StopBtnB and not pre(GuardB) and not BoundBackB` | 듣는 정지 버튼. 커넥터 B의 정지 버튼이 눌려 있고 직전 주기에 커넥터 B가 시작한 카드에 묶여 있지 않았고(GuardB) 이번 주기에 정전 전의 카드에 다시 묶는 것(BoundBackB)도 아니다. 묶여 있는 동안의 정지 버튼은 누가 눌러도 없는 것과 같다. 고장으로 잠금이 풀렸어도 충전하던 신청이 살아 있으면 묶여 있는 동안이다 |
| `StopCancelA` | `StopActA and pre(SessionA) and not SchedOnA` | 정지 버튼으로 취소. 직전 주기에 한 번도 전기가 통하지 않은 채 기다리던 신청이 있었는데 이번 주기에 듣는 정지 버튼(StopActA)이 눌려 있고 예약이 꺼져 있다. 예약이 켜져 있으면 정지 버튼을 눌러 신청이 끝나도 카드 등록은 남으므로 여기에 들지 않는다 |
| `StopCancelB` | `StopActB and pre(SessionB) and not SchedOnB` | 정지 버튼으로 취소. 직전 주기에 한 번도 전기가 통하지 않은 채 기다리던 신청이 있었는데 이번 주기에 듣는 정지 버튼(StopActB)이 눌려 있고 예약이 꺼져 있다. 예약이 켜져 있으면 정지 버튼을 눌러 신청이 끝나도 카드 등록은 남으므로 여기에 들지 않는다 |
| `SunBoth` | `Both and SolarActA and SolarActB` | 둘 다 전기를 받을 차례이고(Both) 둘 다 태양광 모드가 작동한다(SolarActA와 SolarActB) |
| `SunBuyA` | `RelayA and SolarActA and SolarSpare < (SunNeedTwo if SunBoth and Split else 60)` | 커넥터 A가 사 온 전기를 보태 충전하는 주기. 전기가 통하고 태양광 모드가 작동하는데(SolarActA) 남는 전기가 6A보다 작거나, 둘 다 태양광 모드로 나누는 때(SunBoth이고 Split)에 두 대에 필요한 전기(SunNeedTwo)보다 작다 |
| `SunBuyB` | `RelayB and SolarActB and SolarSpare < (SunNeedTwo if SunBoth and Split else 60)` | 커넥터 B가 사 온 전기를 보태 충전하는 주기. 전기가 통하고 태양광 모드가 작동하는데(SolarActB) 남는 전기가 6A보다 작거나, 둘 다 태양광 모드로 나누는 때(SunBoth이고 Split)에 두 대에 필요한 전기(SunNeedTwo)보다 작다 |
| `SunExpireA` | `pre(SessionA) and not pre(GuardA) and pre(SunHoldA) > 0 and SolarActA and not StartPressA and AgeNowA >= 1440` | 태양광을 기다리다 하루가 지남. 직전 주기에 한 번도 충전하지 못한(시작한 카드에 묶이지 않은, GuardA가 거짓인) 신청이 태양광의 남는 전기를 기다리고 있었고(SunHoldA가 0보다 큼), 이번 주기에도 태양광 모드가 작동하고(SolarActA), 시작 버튼을 새로 누르지도 않았고(StartPressA가 아님), 신청한 때부터 1440분(24시간)이 지났다(AgeNowA). 낮 12:00에 신청했으면 다음 날 12:00이 된 주기부터이고 11:59까지는 아니다 |
| `SunExpireB` | `pre(SessionB) and not pre(GuardB) and pre(SunHoldB) > 0 and SolarActB and not StartPressB and AgeNowB >= 1440` | 태양광을 기다리다 하루가 지남. 직전 주기에 한 번도 충전하지 못한(시작한 카드에 묶이지 않은, GuardB가 거짓인) 신청이 태양광의 남는 전기를 기다리고 있었고(SunHoldB가 0보다 큼), 이번 주기에도 태양광 모드가 작동하고(SolarActB), 시작 버튼을 새로 누르지도 않았고(StartPressB가 아님), 신청한 때부터 1440분(24시간)이 지났다(AgeNowB). 낮 12:00에 신청했으면 다음 날 12:00이 된 주기부터이고 11:59까지는 아니다 |
| `SunLackA` | `SolarActA and SolarSpare < (SunNeedTwo if SunPairA else 60) and (not pre(RelayA) or pre(GridUseA) >= 6000)` | 커넥터 A가 태양광이 모자라 충전할 수 없음. 태양광 모드가 작동하고(SolarActA), 남는 전기(SolarSpare)가 6A(값 60)보다 작거나 B와 나누어야 할 때(SunPairA)는 두 대에 필요한 전기(SunNeedTwo)보다 작으며, 직전 주기에 전기가 통하지 않았거나 이번 충전에서 사 온 전기를 보탠 시간(GridUseA의 직전 값)을 6000주기(10분) 다 썼다. 정확히 6A이면 모자라지 않다. SunLackB를 먼저 정하고 SunLackA를 정한다 |
| `SunLackB` | `SolarActB and SolarSpare < (SunNeedTwo if SunPairB else 60) and (not pre(RelayB) or pre(GridUseB) >= 6000)` | 커넥터 B가 태양광이 모자라 충전할 수 없음. 태양광 모드가 작동하고(SolarActB), 남는 전기(SolarSpare)가 6A(값 60)보다 작거나 A와 나누어야 할 때(SunPairB)는 두 대에 필요한 전기(SunNeedTwo)보다 작으며, 직전 주기에 전기가 통하지 않았거나 이번 충전에서 사 온 전기를 보탠 시간(GridUseB의 직전 값)을 6000주기(10분) 다 썼다. 정확히 6A이면 모자라지 않다. 이것을 SunLackA보다 먼저 정한다 |
| `SunLimA` | `1000 if not SolarActA else max(60, SolarSpare // 2 if SunBoth and Split else SolarSpare)` | 커넥터 A의 태양광 몫. 태양광 모드가 작동하지 않으면(SolarActA가 아님) 제한이 없다는 뜻의 1000이다. 작동하면 남는 전기(SolarSpare)이고, 둘 다 태양광 모드로 나누는 때(SunBoth이고 Split)에는 그 절반(0.1A보다 작은 나머지는 버림)이며, 6A보다 작으면 사 온 전기를 보태 6A(값 60)이다 |
| `SunLimB` | `1000 if not SolarActB else max(60, SolarSpare // 2 if SunBoth and Split else SolarSpare)` | 커넥터 B의 태양광 몫. 태양광 모드가 작동하지 않으면(SolarActB가 아님) 제한이 없다는 뜻의 1000이다. 작동하면 남는 전기(SolarSpare)이고, 둘 다 태양광 모드로 나누는 때(SunBoth이고 Split)에는 그 절반(0.1A보다 작은 나머지는 버림)이며, 6A보다 작으면 사 온 전기를 보태 6A(값 60)이다 |
| `SunNeedTwo` | `min(120, HomeRoom)` | 태양광 모드인 두 대가 함께 충전하는 데 필요한 남는 전기. 한 대에 6A씩 12A(값 120)이고, 집 여유(HomeRoom)가 12A보다 작으면 어차피 그 이상 줄 수 없으므로 집 여유이다 |
| `SunPairA` | `SunWantB and pre(RelayB) and not SunLackB` | 커넥터 A가 태양광의 남는 전기를 B와 나누어야 함. B가 태양광 말고는 충전할 조건이 맞고(SunWantB) 직전 주기에 전기가 통했으며 이번 주기에 태양광이 모자라 끊기지 않는다(SunLackB가 아님) |
| `SunPairB` | `SunWantA and (pre(RelayA) or not pre(RelayB))` | 커넥터 B가 태양광의 남는 전기를 A와 나누어야 함. A가 태양광 말고는 충전할 조건이 맞고(SunWantA), 직전 주기에 A에 전기가 통했거나 B에 통하지 않았다. B만 충전하던 중이면 새로 온 A 때문에 비키지 않는다. 둘 다 충전 중이 아니면 A가 먼저이다 |
| `SunRestA` | `pre(RelayA) and SunLackA and CarA == 'Request' and not UnlockTapA and not OverTripA` | 태양광이 모자라 쉬기 시작. 직전 주기에 전기가 통하고 있었는데 이번 주기에 태양광이 모자라(SunLackA) 끊긴다. 차는 계속 충전을 요구하고, 시작한 카드를 다시 대거나 과전류로 끊기는 것이 아니다 |
| `SunRestB` | `pre(RelayB) and SunLackB and CarB == 'Request' and not UnlockTapB and not OverTripB` | 태양광이 모자라 쉬기 시작. 직전 주기에 전기가 통하고 있었는데 이번 주기에 태양광이 모자라(SunLackB) 끊긴다. 차는 계속 충전을 요구하고, 시작한 카드를 다시 대거나 과전류로 끊기는 것이 아니다 |
| `SunWantA` | `SolarActA and SessionA and CarA == 'Request' and not HomeShort and HoldCountA == 0 and not RestBlockA and not InFaultA and not ResumeHoldA` | 태양광 말고는 커넥터 A가 충전할 조건이 맞음. 태양광 모드가 작동하고(SolarActA) 신청이 살아 있고 차가 충전을 요구하고 집 전기가 모자라지 않고(HomeShort가 아님) 집 전기가 모자란 뒤의 기다림(HoldCountA와 RestBlockA)도 고장(InFaultA)도 정전 뒤 이어서 하기 전의 기다림(ResumeHoldA)도 없다. 옆 차에 양보하는 중인지는 보지 않는다 |
| `SunWantB` | `SolarActB and SessionB and CarB == 'Request' and not HomeShort and HoldCountB == 0 and not RestBlockB and not InFaultB and not ResumeHoldB` | 태양광 말고는 커넥터 B가 충전할 조건이 맞음. 태양광 모드가 작동하고(SolarActB) 신청이 살아 있고 차가 충전을 요구하고 집 전기가 모자라지 않고(HomeShort가 아님) 집 전기가 모자란 뒤의 기다림(HoldCountB와 RestBlockB)도 고장(InFaultB)도 정전 뒤 이어서 하기 전의 기다림(ResumeHoldB)도 없다. 옆 차에 양보하는 중인지는 보지 않는다 |
| `TopA` | `min(min(CableA, HotLimA), SunLimA)` | 한쪽에 우선이 걸려 나눌 때 커넥터 A가 받을 수 있는 상한. 케이블이 버티는 값(CableA)과 온도 상한(HotLimA)과 태양광 몫(SunLimA) 가운데 가장 작은 값이다. 우선이 걸린 쪽은 태양광 몫의 제한이 없다 |
| `TopB` | `min(min(CableB, HotLimB), SunLimB)` | 한쪽에 우선이 걸려 나눌 때 커넥터 B가 받을 수 있는 상한. 케이블이 버티는 값(CableB)과 온도 상한(HotLimB)과 태양광 몫(SunLimB) 가운데 가장 작은 값이다. 우선이 걸린 쪽은 태양광 몫의 제한이 없다 |
| `TripRestA` | `pre(RelayA) and InFaultA and CarA == 'Request' and not UnlockTapA and not OverTripA` | 고장으로 쉬기 시작. 직전 주기에 전기가 통하고 있었는데 이번 주기에 고장(InFaultA)으로 끊긴다. 차는 계속 충전을 요구하고, 시작한 카드를 다시 대거나 과전류로 끊기는 것이 아니다 |
| `TripRestB` | `pre(RelayB) and InFaultB and CarB == 'Request' and not UnlockTapB and not OverTripB` | 고장으로 쉬기 시작. 직전 주기에 전기가 통하고 있었는데 이번 주기에 고장(InFaultB)으로 끊긴다. 차는 계속 충전을 요구하고, 시작한 카드를 다시 대거나 과전류로 끊기는 것이 아니다 |
| `TurnNowA` | `SessionA and CarA == 'Request' and not HomeShort and not InFaultA and YieldCountA == 0 and not ResumeHoldA and pre(HoldCountA) <= 1 and (NewBesideA or not pre(LongRestA) or pre(RestAge1A) >= 2999) and (not SolarActA or (pre(SunHoldA) <= 1 and (SolarSpare >= 60 or (pre(RelayA) and pre(GridUseA) < 6000))))` | 커넥터 A가 이번 주기에 충전할 차례임. 신청이 살아 있고 차가 충전을 요구하고 집 전기가 모자라지 않고 고장도 없고 옆 차에 양보할 시간도 정전 뒤 이어서 하기 전의 기다림(ResumeHoldA)도 없으며, 다시 붙이기 전의 기다림이 이번 주기까지 끝난다(HoldCountA의 직전 값이 1 이하이고, 길게 쉬는 5분도 끝났거나 새로 시작해 없어졌음). 태양광 모드가 작동하면(SolarActA) 태양광을 기다리는 것도 끝나고(SunHoldA의 직전 값이 1 이하) 남는 전기가 6A 이상이거나, 충전하던 중이고 사 온 전기를 보탤 시간이 남아 있어야 한다. BehindB를 정할 때만 쓴다 |
| `TurnNowB` | `SessionB and CarB == 'Request' and not HomeShort and not InFaultB and YieldCountB == 0 and not ResumeHoldB and pre(HoldCountB) <= 1 and (NewBesideB or not pre(LongRestB) or pre(RestAge1B) >= 2999) and (not SolarActB or (pre(SunHoldB) <= 1 and (SolarSpare >= 60 or (pre(RelayB) and pre(GridUseB) < 6000))))` | 커넥터 B가 이번 주기에 충전할 차례임. 신청이 살아 있고 차가 충전을 요구하고 집 전기가 모자라지 않고 고장도 없고 옆 차에 양보할 시간도 정전 뒤 이어서 하기 전의 기다림(ResumeHoldB)도 없으며, 다시 붙이기 전의 기다림이 이번 주기까지 끝난다(HoldCountB의 직전 값이 1 이하이고, 길게 쉬는 5분도 끝났거나 새로 시작해 없어졌음). 태양광 모드가 작동하면(SolarActB) 태양광을 기다리는 것도 끝나고(SunHoldB의 직전 값이 1 이하) 남는 전기가 6A 이상이거나, 충전하던 중이고 사 온 전기를 보탤 시간이 남아 있어야 한다. BehindA를 정할 때만 쓴다 |
| `UnlockTapA` | `CardTap and pre(GuardA) and CardId == pre(OwnerA)` | 시작한 카드를 다시 댐. 직전 주기에 커넥터 A가 시작한 카드에 묶여 있었고(GuardA. 고장으로 잠금이 풀렸지만 신청이 살아 있는 동안도 듦), 이번 주기에 새로 댄 등록된 카드(CardTap)가 커넥터 A에 등록되어 있던 카드이다 |
| `UnlockTapB` | `CardTap and pre(GuardB) and CardId == pre(OwnerB)` | 시작한 카드를 다시 댐. 직전 주기에 커넥터 B가 시작한 카드에 묶여 있었고(GuardB. 고장으로 잠금이 풀렸지만 신청이 살아 있는 동안도 듦), 이번 주기에 새로 댄 등록된 카드(CardTap)가 커넥터 B에 등록되어 있던 카드이다 |
| `WaitOverA` | `WaitCountA > 600` | 차가 준비되기를 기다리는 기한 지남. 시작한 주기나 차가 준비 안 됨으로 바뀐 주기부터 600주기(60초)가 지나도록 차가 준비되지 않았다. 정확히 600주기째까지는 기한 안이다 |
| `WaitOverB` | `WaitCountB > 600` | 차가 준비되기를 기다리는 기한 지남. 시작한 주기나 차가 준비 안 됨으로 바뀐 주기부터 600주기(60초)가 지나도록 차가 준비되지 않았다. 정확히 600주기째까지는 기한 안이다 |
| `YieldPrioA` | `SessionA and TurnNowB and PrioOnB and HomeRoom < 180 and HomeRoom - min(CableB, HotLimB) < 60` | 커넥터 A가 우선이 걸린 옆 차에 밀림. 다음이 모두 맞을 때이다. A의 신청이 살아 있고, B에 우선이 걸렸고(PrioOnB) B가 충전할 차례이고(TurnNowB), 집 여유(HomeRoom)가 18A(값 180)보다 작고, 집 여유에서 B가 케이블과 온도 때문에 받을 수 있는 상한(CableB와 HotLimB 가운데 작은 값)을 뺀 나머지가 6A(값 60)보다 작다. 18A는 우선 쪽에 두 배인 12A를 주고도 다른 쪽에 6A가 남는 가장 작은 값이다. 급한 차가 다 받지 못해 6A 이상 남으면 밀리지 않고 A가 그 나머지를 받는다. A가 태양광 모드이거나 예약 시간 안이어도 같다 |
| `YieldPrioB` | `SessionB and TurnNowA and PrioOnA and HomeRoom < 180 and HomeRoom - min(CableA, HotLimA) < 60` | 커넥터 B가 우선이 걸린 옆 차에 밀림. 다음이 모두 맞을 때이다. B의 신청이 살아 있고, A에 우선이 걸렸고(PrioOnA) A가 충전할 차례이고(TurnNowA), 집 여유(HomeRoom)가 18A(값 180)보다 작고, 집 여유에서 A가 케이블과 온도 때문에 받을 수 있는 상한(CableA와 HotLimA 가운데 작은 값)을 뺀 나머지가 6A(값 60)보다 작다. 18A는 우선 쪽에 두 배인 12A를 주고도 다른 쪽에 6A가 남는 가장 작은 값이다. 급한 차가 다 받지 못해 6A 이상 남으면 밀리지 않고 B가 그 나머지를 받는다. B가 태양광 모드이거나 예약 시간 안이어도 같다 |
| `YieldSunA` | `SessionA and TurnNowB and SolarActB and not SolarActA and not SchedWinA and not PrioOnA and HomeRoom < 120 and (SolarSpare >= 60 or (pre(BehindA) and pre(RelayB)))` | 커넥터 A가 태양광으로 충전하는 옆 차에 밀림. 다음이 모두 맞을 때이다. A의 신청이 살아 있고, B의 태양광 모드가 작동하고(SolarActB) B가 충전할 차례이고(TurnNowB), A는 태양광 모드가 작동하지도(SolarActA) 예약 시간 안이지도(SchedWinA) 우선이 걸리지도(PrioOnA) 않았고, 집 여유(HomeRoom)가 두 대에 6A씩 줄 수 있는 12A(값 120)보다 작고, 태양광의 남는 전기(SolarSpare)가 6A(값 60) 이상이거나 직전 주기에도 밀려 있었고(BehindA) B에 전기가 통했다 |
| `YieldSunB` | `SessionB and TurnNowA and SolarActA and not SolarActB and not SchedWinB and not PrioOnB and HomeRoom < 120 and (SolarSpare >= 60 or (pre(BehindB) and pre(RelayA)))` | 커넥터 B가 태양광으로 충전하는 옆 차에 밀림. 다음이 모두 맞을 때이다. B의 신청이 살아 있고, A의 태양광 모드가 작동하고(SolarActA) A가 충전할 차례이고(TurnNowA), B는 태양광 모드가 작동하지도(SolarActB) 예약 시간 안이지도(SchedWinB) 우선이 걸리지도(PrioOnB) 않았고, 집 여유(HomeRoom)가 두 대에 6A씩 줄 수 있는 12A(값 120)보다 작고, 태양광의 남는 전기(SolarSpare)가 6A(값 60) 이상이거나 직전 주기에도 밀려 있었고(BehindB) A에 전기가 통했다 |
| `YieldingA` | `CanRunB and YieldCountA > 0` | 커넥터 A가 옆 차에 양보하는 중이다. 양보할 남은 주기(YieldCountA)가 있고 옆 커넥터 B가 전기를 받을 수 있다(CanRunB). 옆이 끝나거나 멈추거나 고장이 나서 전기를 받을 수 없으면 남은 양보가 있어도 양보하지 않는다 |
| `YieldingB` | `CanRunA and YieldCountB > 0` | 커넥터 B가 옆 차에 양보하는 중이다. 양보할 남은 주기(YieldCountB)가 있고 옆 커넥터 A가 전기를 받을 수 있다(CanRunA). 옆이 끝나거나 멈추거나 고장이 나서 전기를 받을 수 없으면 남은 양보가 있어도 양보하지 않는다 |

## 열거형

### CarState

차의 상태. 괄호 안은 인터페이스의 숫자 값

| 값 | 설명 |
|---|---|
| `NoCar` | (0) 차 없음 |
| `NotReady` | (1) 꽂혀 있으나 아직 전기를 받을 준비가 안 됨 |
| `Request` | (2) 충전을 요구함 |
| `Full` | (3) 다 참 |

### CardMsgState

카드 리더의 안내. 괄호 안은 인터페이스의 숫자 값

| 값 | 설명 |
|---|---|
| `Silent` | (0) 없음 |
| `Accepted` | (1) 카드를 받아들임 |
| `Rejected` | (2) 카드를 거절함 |

### FaultState

고장 표시의 값. 괄호 안은 인터페이스의 숫자 값

| 값 | 설명 |
|---|---|
| `NoFault` | (0) 고장 없음 |
| `Leak` | (1) 누설 |
| `Overheat` | (2) 과열 |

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
| 시작한다 | 합격 기준에서 커넥터를 시작한다고 하면 등록된 카드를 댄 뒤 그 커넥터의 시작 버튼을 새로 누르는 것이다. 이미 잠겨 있는 커넥터는 시작 버튼만 새로 누르면 된다 |
| 정지한다 | 합격 기준에서 커넥터를 정지한다고 하면, 잠겨 있을 때는 시작할 때 쓴 카드를 새로 대는 것이고 잠겨 있지 않을 때는 정지 버튼을 누르는 것이다 |
| 주기 | ctrl_step이 한 번 불리는 100ms. 입력을 읽고 그 입력에 대한 출력을 같은 호출에서 쓴다. 직전 값은 앞 호출이 끝났을 때의 값이다. 입력의 직전 값(앞 호출에 들어온 값)을 쓰는 곳이 있으면 그 값도 기억해 두어야 한다 |

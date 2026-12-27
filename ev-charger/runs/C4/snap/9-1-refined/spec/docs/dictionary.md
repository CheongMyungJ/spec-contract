<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# 신호 사전

계약에 쓰이는 이름은 모두 여기서 한 번만 정의합니다.

값은 한 단계(레지스터 접근 하나, 명령 하나의 처리, 리셋 같은 사건 하나)가 끝났을 때의 값이고 `pre(x)`는 직전 단계의 값입니다. '대상 …'이나 '살펴보는 …'은 임의로 고른 하나를 뜻하며 단계가 지나도 같은 것을 가리킵니다. 그래서 그렇게 쓴 계약은 모든 대상에서 성립합니다.

## 소유자: input

| 이름 | 형 | 설명 | 출처 |
|---|---|---|---|
| `CableA` | 60..320 dA | 커넥터 A. 꽂힌 케이블이 버티는 전류. 입력 cable_a_da. 1 dA = 0.1A |  |
| `CableB` | 60..320 dA | 커넥터 B. 꽂힌 케이블이 버티는 전류. 입력 cable_b_da. 1 dA = 0.1A |  |
| `CarA` | {NoCar, NotReady, Wants, Full} | 커넥터 A. 차의 상태. 입력 car_a. NoCar=0 차 없음, NotReady=1 꽂혀 있으나 전기를 받을 준비가 안 됨, Wants=2 충전을 요구함, Full=3 다 참 |  |
| `CarB` | {NoCar, NotReady, Wants, Full} | 커넥터 B. 차의 상태. 입력 car_b. NoCar=0 차 없음, NotReady=1 꽂혀 있으나 전기를 받을 준비가 안 됨, Wants=2 충전을 요구함, Full=3 다 참 |  |
| `CardId` | 0..99 | 카드 리더에 지금 대고 있는 카드. 입력 card_id. 리더는 하나이고 두 커넥터가 함께 쓴다. 0=없음, 1~50=등록된 카드의 번호, 99=등록되지 않은 카드. 51~98은 들어오지 않지만 들어오면 등록되지 않은 카드로 본다 |  |
| `Clock` | 0..1439 minute | 현재 시각. 자정부터 지난 분. 입력 clock_min. 두 커넥터가 함께 쓴다. 시계는 맞다고 본다 |  |
| `HomeLimit` | 0..1000 dA | 집 전체(다른 전기 제품과 충전기를 합친 것)에 허용된 전류 한도. 입력 home_limit_da. 1 dA = 0.1A. 10.0A(100)보다 작은 값은 잘못 들어온 것으로 보고 Limit에서 20A로 바꾼다 |  |
| `HomeLoad` | -2147483648..2147483647 dA | 충전기를 뺀 집 안의 다른 전기 제품이 쓰는 전류의 합. 입력 home_load_da. 1 dA = 0.1A. 정상이면 0~1000이고, 센서가 이상하면 이 범위를 벗어난 값이 들어온다 |  |
| `LeakA` | bool | 커넥터 A. 누설 전류가 감지되었는지. 입력 leak_a. 참=1 감지됨, 거짓=0 정상 |  |
| `LeakB` | bool | 커넥터 B. 누설 전류가 감지되었는지. 입력 leak_b. 참=1 감지됨, 거짓=0 정상 |  |
| `MeasA` | 0..400 dA | 커넥터 A. 차가 실제로 쓰고 있는 전류의 측정값. 입력 meas_a_da. 1 dA = 0.1A |  |
| `MeasB` | 0..400 dA | 커넥터 B. 차가 실제로 쓰고 있는 전류의 측정값. 입력 meas_b_da. 1 dA = 0.1A |  |
| `OutageMin` | 0..10000 minute | 전기가 끊겨 있던 시간. 입력 outage_min. SavedOk가 참일 때만 뜻이 있다 |  |
| `PrioBtnA` | bool | 커넥터 A. 우선 충전 버튼을 누르고 있는지. 입력 prio_btn_a. 참=1, 거짓=0 |  |
| `PrioBtnB` | bool | 커넥터 B. 우선 충전 버튼을 누르고 있는지. 입력 prio_btn_b. 참=1, 거짓=0 |  |
| `ResetBtn` | bool | 고장 리셋 버튼을 누르고 있는지. 입력 reset_btn. 충전기에 하나 있고 두 커넥터가 함께 쓴다. 참=1, 거짓=0 |  |
| `SavedFaultA` | {NoFault, Leaking, Overheated} | 커넥터 A. 정전 직전의 고장 표시(Fault) 값. 입력 saved_fault_a. NoFault=0, Leaking=1, Overheated=2 |  |
| `SavedFaultB` | {NoFault, Leaking, Overheated} | 커넥터 B. 정전 직전의 고장 표시(Fault) 값. 입력 saved_fault_b. NoFault=0, Leaking=1, Overheated=2 |  |
| `SavedLampA` | {Off, Plugged, Charging, Done, Waiting} | 커넥터 A. 정전 직전의 표시등(Lamp) 값. 입력 saved_lamp_a. Off=0, Plugged=1, Charging=2, Done=3, Waiting=4 |  |
| `SavedLampB` | {Off, Plugged, Charging, Done, Waiting} | 커넥터 B. 정전 직전의 표시등(Lamp) 값. 입력 saved_lamp_b. Off=0, Plugged=1, Charging=2, Done=3, Waiting=4 |  |
| `SavedNeedResetA` | bool | 커넥터 A. 정전 직전에 사람의 리셋을 기다리고 있었는지(NeedReset). 입력 saved_need_reset_a. 참=1, 거짓=0 |  |
| `SavedNeedResetB` | bool | 커넥터 B. 정전 직전에 사람의 리셋을 기다리고 있었는지(NeedReset). 입력 saved_need_reset_b. 참=1, 거짓=0 |  |
| `SavedOk` | bool | 정전 직전의 기록이 있는지. 입력 saved_ok. 참=1 있음, 거짓=0 없음(처음 켬 또는 기록이 깨짐). 거짓이면 이름이 Saved로 시작하는 다른 입력과 OutageMin을 쓰지 않는다 |  |
| `SavedPrioA` | bool | 커넥터 A. 정전 직전에 우선 충전(Prio)이 걸려 있었는지. 입력 saved_prio_a. 참=1, 거짓=0 |  |
| `SavedPrioB` | bool | 커넥터 B. 정전 직전에 우선 충전(Prio)이 걸려 있었는지. 입력 saved_prio_b. 참=1, 거짓=0 |  |
| `SavedUserA` | 0..50 | 커넥터 A. 정전 직전에 인증되어 있던 카드(User)의 번호. 입력 saved_user_a. 0=없음, 1~50=카드 번호 |  |
| `SavedUserB` | 0..50 | 커넥터 B. 정전 직전에 인증되어 있던 카드(User)의 번호. 입력 saved_user_b. 0=없음, 1~50=카드 번호 |  |
| `SchedEndA` | 0..1439 minute | 커넥터 A. 예약 끝 시각. 자정부터 지난 분. 입력 sched_end_a_min. 시작 시각보다 작으면 다음 날의 시각이다 |  |
| `SchedEndB` | 0..1439 minute | 커넥터 B. 예약 끝 시각. 자정부터 지난 분. 입력 sched_end_b_min. 시작 시각보다 작으면 다음 날의 시각이다 |  |
| `SchedOnA` | bool | 커넥터 A. 예약을 켜 두었는지. 입력 sched_on_a. 참=1, 거짓=0 |  |
| `SchedOnB` | bool | 커넥터 B. 예약을 켜 두었는지. 입력 sched_on_b. 참=1, 거짓=0 |  |
| `SchedStartA` | 0..1439 minute | 커넥터 A. 예약 시작 시각. 자정부터 지난 분. 입력 sched_start_a_min |  |
| `SchedStartB` | 0..1439 minute | 커넥터 B. 예약 시작 시각. 자정부터 지난 분. 입력 sched_start_b_min |  |
| `SolarOnA` | bool | 커넥터 A. 태양광 모드를 켜 두었는지. 입력 solar_on_a. 참=1, 거짓=0 |  |
| `SolarOnB` | bool | 커넥터 B. 태양광 모드를 켜 두었는지. 입력 solar_on_b. 참=1, 거짓=0 |  |
| `SolarSpare` | 0..500 dA | 태양광에서 남는 전기. 태양광 발전에서 집 안의 다른 전기 제품이 쓰고 남은 전류이고, 차에 주는 전류는 빼지 않은 값이다. 입력 solar_spare_da. 1 dA = 0.1A. 두 커넥터가 함께 쓴다 |  |
| `StartBtnA` | bool | 커넥터 A. 시작 버튼을 누르고 있는지. 입력 start_btn_a. 참=1, 거짓=0 |  |
| `StartBtnB` | bool | 커넥터 B. 시작 버튼을 누르고 있는지. 입력 start_btn_b. 참=1, 거짓=0 |  |
| `StopBtnA` | bool | 커넥터 A. 정지 버튼을 누르고 있는지. 입력 stop_btn_a. 참=1, 거짓=0 |  |
| `StopBtnB` | bool | 커넥터 B. 정지 버튼을 누르고 있는지. 입력 stop_btn_b. 참=1, 거짓=0 |  |
| `TempA` | -400..1500 dC | 커넥터 A. 온도. 입력 temp_a_dc. 1 dC = 0.1도이고 900이면 90.0도이다 |  |
| `TempB` | -400..1500 dC | 커넥터 B. 온도. 입력 temp_b_dc. 1 dC = 0.1도이고 900이면 90.0도이다 |  |

## 소유자: charger

| 이름 | 형 | 설명 | 출처 | 언급이 없을 때 |
|---|---|---|---|---|
| `ArmedA` | bool | 커넥터 A. 내부 상태. 걸어 둠. 카드를 대고 시작 버튼까지 눌렀거나 이미 이 카드로 충전을 시작해 잠겨 있던 것이거나, 정전 직전의 것을 이어받은 것(Back)이다. 참이면 카드의 10분이 지나도, 카드로 잠금을 풀어도, 차를 뽑을 때까지 인증을 지우지 않는다 |  | 없음 (항상 결정됨을 증명) |
| `ArmedB` | bool | 커넥터 B. 내부 상태. 걸어 둠. 카드를 대고 시작 버튼까지 눌렀거나 이미 이 카드로 충전을 시작해 잠겨 있던 것이거나, 정전 직전의 것을 이어받은 것(Back)이다. 참이면 카드의 10분이 지나도, 카드로 잠금을 풀어도, 차를 뽑을 때까지 인증을 지우지 않는다 |  | 없음 (항상 결정됨을 증명) |
| `AwaitingA` | bool | 커넥터 A. 내부 상태. 예약 시간 밖에서 카드가 인증된 채 예약한 시각을 기다리는 중인지. 우선이 걸려 이미 충전하거나 충전을 기다리는 중(Request가 참)이면 아니다. 시작 버튼까지 눌러 걸어 두었는지(Armed)는 따지지 않는다. 다음 주기에 예약이 꺼지거나 우선 버튼을 눌렀을 때 바로 충전할지 가려낸다 |  | 없음 (항상 결정됨을 증명) |
| `AwaitingB` | bool | 커넥터 B. 내부 상태. 예약 시간 밖에서 카드가 인증된 채 예약한 시각을 기다리는 중인지. 우선이 걸려 이미 충전하거나 충전을 기다리는 중(Request가 참)이면 아니다. 시작 버튼까지 눌러 걸어 두었는지(Armed)는 따지지 않는다. 다음 주기에 예약이 꺼지거나 우선 버튼을 눌렀을 때 바로 충전할지 가려낸다 |  | 없음 (항상 결정됨을 증명) |
| `BadCount` | 0..601 | 내부 상태. 집 전류 센서가 이상한 값을 낸 연속 주기 수. 1주기는 100ms이고 600이면 60초, 601이면 60초를 넘긴 것이다. 전원을 켜고 정상값을 받기 전에도 601로 본다 |  | 없음 (항상 결정됨을 증명) |
| `BaseA` | 0..320 dA | 커넥터 A. 내부 값. 온도 때문에 낮추기 전의 전류. 케이블, 집의 여유, 태양광, 두 대의 나눔, 올리는 속도로만 정한다. 1 dA = 0.1A |  | 없음 (항상 결정됨을 증명) |
| `BaseB` | 0..320 dA | 커넥터 B. 내부 값. 온도 때문에 낮추기 전의 전류. 케이블, 집의 여유, 태양광, 두 대의 나눔, 올리는 속도로만 정한다. 1 dA = 0.1A |  | 없음 (항상 결정됨을 증명) |
| `BeganA` | bool | 커넥터 A. 내부 상태. 지금 살아 있는 시작 요청으로 전기가 한 번이라도 통했는지. 정전 직전의 것을 이어받았으면(Back) 통한 것으로 본다. 고장으로 잠금이 풀리고 쉬는 동안에도 참으로 남는다. 시작 요청이 지워지면 거짓이다 |  | 없음 (항상 결정됨을 증명) |
| `BeganB` | bool | 커넥터 B. 내부 상태. 지금 살아 있는 시작 요청으로 전기가 한 번이라도 통했는지. 정전 직전의 것을 이어받았으면(Back) 통한 것으로 본다. 고장으로 잠금이 풀리고 쉬는 동안에도 참으로 남는다. 시작 요청이 지워지면 거짓이다 |  | 없음 (항상 결정됨을 증명) |
| `BridgeA` | 0..6001 | 커넥터 A. 내부 상태. 지금 시작 요청으로 충전하면서 사 온 전기를 보탠 주기를 모두 합친 수. 1주기는 100ms이고 6000이면 10분, 6001이면 10분을 넘긴 것이다. 해가 돌아와도, 쉬었다 이어도 0이 되지 않고 시작 요청이 끝나야 0이 된다 |  | 없음 (항상 결정됨을 증명) |
| `BridgeB` | 0..6001 | 커넥터 B. 내부 상태. 지금 시작 요청으로 충전하면서 사 온 전기를 보탠 주기를 모두 합친 수. 1주기는 100ms이고 6000이면 10분, 6001이면 10분을 넘긴 것이다. 해가 돌아와도, 쉬었다 이어도 0이 되지 않고 시작 요청이 끝나야 0이 된다 |  | 없음 (항상 결정됨을 증명) |
| `CardAgeA` | 0..6001 | 커넥터 A. 내부 상태. 인증된 카드를 마지막으로 댄 주기를 0으로 두고 그 뒤 지난 주기 수. 1주기는 100ms이고 6000이면 10분, 6001이면 10분이 지났거나, 카드를 댄 적이 없거나, 정전 뒤 이어받은 카드를 다시 대지 않았거나, 주인이 충전을 멈춘 뒤(OwnerStop) 카드를 다시 대지 않은 것이다. 다만 정전 뒤 이어서 하기를 기다리는 동안 대어 끝낸 카드(WaitTap)는 다시 댄 것으로 본다 |  | 없음 (항상 결정됨을 증명) |
| `CardAgeB` | 0..6001 | 커넥터 B. 내부 상태. 인증된 카드를 마지막으로 댄 주기를 0으로 두고 그 뒤 지난 주기 수. 1주기는 100ms이고 6000이면 10분, 6001이면 10분이 지났거나, 카드를 댄 적이 없거나, 정전 뒤 이어받은 카드를 다시 대지 않았거나, 주인이 충전을 멈춘 뒤(OwnerStop) 카드를 다시 대지 않은 것이다. 다만 정전 뒤 이어서 하기를 기다리는 동안 대어 끝낸 카드(WaitTap)는 다시 댄 것으로 본다 |  | 없음 (항상 결정됨을 증명) |
| `CardDayA` | 0..864001 | 커넥터 A. 내부 상태. 인증된 카드를 마지막으로 댄 주기를 0으로 두고 그 뒤 지난 주기 수. 1주기는 100ms이고 864000이면 24시간, 864001이면 24시간을 넘겼거나 카드를 댄 적이 없는 것이다. 시계가 멈춰 있을 때만 24시간을 재는 데 쓴다(DayOver). CardAge와 달리 충전을 멈추어도 바뀌지 않는다 |  | 없음 (항상 결정됨을 증명) |
| `CardDayB` | 0..864001 | 커넥터 B. 내부 상태. 인증된 카드를 마지막으로 댄 주기를 0으로 두고 그 뒤 지난 주기 수. 1주기는 100ms이고 864000이면 24시간, 864001이면 24시간을 넘겼거나 카드를 댄 적이 없는 것이다. 시계가 멈춰 있을 때만 24시간을 재는 데 쓴다(DayOver). CardAge와 달리 충전을 멈추어도 바뀌지 않는다 |  | 없음 (항상 결정됨을 증명) |
| `CardMinA` | 0..1440 minute | 커넥터 A. 내부 상태. 인증된 카드를 마지막으로 댄 뒤 시계(Clock)로 지난 분. 시계가 앞으로 간 만큼(자정을 넘기면 1440을 더해) 더하고 1440(24시간)에서 멈춘다. 카드를 댄 적이 없어도 1440이다 |  | 없음 (항상 결정됨을 증명) |
| `CardMinB` | 0..1440 minute | 커넥터 B. 내부 상태. 인증된 카드를 마지막으로 댄 뒤 시계(Clock)로 지난 분. 시계가 앞으로 간 만큼(자정을 넘기면 1440을 더해) 더하고 1440(24시간)에서 멈춘다. 카드를 댄 적이 없어도 1440이다 |  | 없음 (항상 결정됨을 증명) |
| `CardMsg` | {Quiet, Accepted, Rejected} | 카드 리더의 안내. 출력 card_msg. Quiet=0 없음, Accepted=1 카드를 받아들임, Rejected=2 카드를 거절함 |  | 없음 (항상 결정됨을 증명) |
| `CardSeen` | 0..99 | 내부 상태. 마지막 주기에 리더에 대고 있던 카드(CardId). 카드를 새로 댔는지 가려낸다 |  | 없음 (항상 결정됨을 증명) |
| `ChargedA` | bool | 커넥터 A. 내부 상태. 이번 예약 시간에 꽂혀 있는 차에 한 번이라도 전기가 통했는지. 예약 시간이 아니거나 차가 빠지면 거짓이다 |  | 없음 (항상 결정됨을 증명) |
| `ChargedB` | bool | 커넥터 B. 내부 상태. 이번 예약 시간에 꽂혀 있는 차에 한 번이라도 전기가 통했는지. 예약 시간이 아니거나 차가 빠지면 거짓이다 |  | 없음 (항상 결정됨을 증명) |
| `FaultA` | {NoFault, Leaking, Overheated} | 커넥터 A. 고장 표시. 출력 fault_a. NoFault=0 고장 없음, Leaking=1 누설, Overheated=2 과열. NoFault가 아니면 고장 상태이다. 표시등(Lamp)과 따로 있는 출력이다 |  | 없음 (항상 결정됨을 증명) |
| `FaultB` | {NoFault, Leaking, Overheated} | 커넥터 B. 고장 표시. 출력 fault_b. NoFault=0 고장 없음, Leaking=1 누설, Overheated=2 과열. NoFault가 아니면 고장 상태이다. 표시등(Lamp)과 따로 있는 출력이다 |  | 없음 (항상 결정됨을 증명) |
| `FaultCountA` | 0..3 | 커넥터 A. 내부 상태. 지금 꽂힌 차를 충전하는 중에 고장이 새로 난 횟수. 3이면 사람의 리셋이 있어야 한다. 리셋 기다림을 이어받으면(ResetBack) 3이다. 차를 뽑으면 0이 되지만, 사람의 리셋을 기다리는 동안에는 뽑아도 3으로 남는다 |  | 없음 (항상 결정됨을 증명) |
| `FaultCountB` | 0..3 | 커넥터 B. 내부 상태. 지금 꽂힌 차를 충전하는 중에 고장이 새로 난 횟수. 3이면 사람의 리셋이 있어야 한다. 리셋 기다림을 이어받으면(ResetBack) 3이다. 차를 뽑으면 0이 되지만, 사람의 리셋을 기다리는 동안에는 뽑아도 3으로 남는다 |  | 없음 (항상 결정됨을 증명) |
| `FaultLeftA` | 0..601 | 커넥터 A. 내부 상태. 고장 원인이 없어진 뒤 1분을 재는 남은 주기 수. 원인이 있는 동안 601이고, 없어진 첫 주기가 600이며, 1주기(100ms)마다 1씩 줄어 0이면 1분이 지났거나 고장이 없는 것이다 |  | 없음 (항상 결정됨을 증명) |
| `FaultLeftB` | 0..601 | 커넥터 B. 내부 상태. 고장 원인이 없어진 뒤 1분을 재는 남은 주기 수. 원인이 있는 동안 601이고, 없어진 첫 주기가 600이며, 1주기(100ms)마다 1씩 줄어 0이면 1분이 지났거나 고장이 없는 것이다 |  | 없음 (항상 결정됨을 증명) |
| `FinishedA` | bool | 커넥터 A. 내부 상태. 차가 다 찼다고 해서 끝난 뒤 아직 차가 다시 요구하지도, 차를 뽑지도, 다시 시작하지도 않았는지 |  | 없음 (항상 결정됨을 증명) |
| `FinishedB` | bool | 커넥터 B. 내부 상태. 차가 다 찼다고 해서 끝난 뒤 아직 차가 다시 요구하지도, 차를 뽑지도, 다시 시작하지도 않았는지 |  | 없음 (항상 결정됨을 증명) |
| `GapLeft` | 0..600 | 내부 상태. 정전 뒤 한 커넥터가 이어서 충전을 시작한 주기를 600으로 두고 1주기(100ms)마다 1씩 줄어드는 남은 주기 수. 600이면 1분이고, 0이면 1분이 지났거나 그런 시작이 없는 것이다. 두 커넥터가 함께 쓴다 |  | 없음 (항상 결정됨을 증명) |
| `GraceLeftA` | 0..1439 minute | 커넥터 A. 내부 상태. 예약 시간에 충전하던 중 정전되었던 차에 예약 시간을 정전된 시간만큼 늘려 줄 때, 늘린 끝 시각(예약 끝 시각에 OutageMin을 더한 때)까지 남은 분. 시계(Clock)가 간 만큼 줄어든다. 0이면 늘려 준 것이 없거나 끝난 것이다 |  | 없음 (항상 결정됨을 증명) |
| `GraceLeftB` | 0..1439 minute | 커넥터 B. 내부 상태. 예약 시간에 충전하던 중 정전되었던 차에 예약 시간을 정전된 시간만큼 늘려 줄 때, 늘린 끝 시각(예약 끝 시각에 OutageMin을 더한 때)까지 남은 분. 시계(Clock)가 간 만큼 줄어든다. 0이면 늘려 준 것이 없거나 끝난 것이다 |  | 없음 (항상 결정됨을 증명) |
| `HeatCapA` | 60..320 dA | 커넥터 A. 내부 상태. 온도 때문에 정한 전류의 한계. 뜨거워진 때 주던 전류의 절반(6A보다 작으면 6A)이고, 식으면 1주기에 0.1A씩 오른다. 320이면 온도로 낮추지 않는 것이다. 1 dA = 0.1A |  | 없음 (항상 결정됨을 증명) |
| `HeatCapB` | 60..320 dA | 커넥터 B. 내부 상태. 온도 때문에 정한 전류의 한계. 뜨거워진 때 주던 전류의 절반(6A보다 작으면 6A)이고, 식으면 1주기에 0.1A씩 오른다. 320이면 온도로 낮추지 않는 것이다. 1 dA = 0.1A |  | 없음 (항상 결정됨을 증명) |
| `HotA` | bool | 커넥터 A. 내부 상태. 뜨거움. 80도를 넘은 뒤 아직 75도 밑으로 식지 않았는지. 전기가 통하지 않는 동안에도 정한다 |  | 없음 (항상 결정됨을 증명) |
| `HotB` | bool | 커넥터 B. 내부 상태. 뜨거움. 80도를 넘은 뒤 아직 75도 밑으로 식지 않았는지. 전기가 통하지 않는 동안에도 정한다 |  | 없음 (항상 결정됨을 증명) |
| `JoinLeftA` | 0..6000 | 커넥터 A. 내부 상태. 충전할 수 있는데 다른 커넥터 때문에 전기를 늦춰 붙일 때, 붙일 때까지 남은 주기 수. 1주기는 100ms이고 10이면 1초, 100이면 10초, 300이면 30초, 600이면 1분, 6000이면 10분이다. 0이면 이런 차례를 기다리는 중이 아니다 |  | 없음 (항상 결정됨을 증명) |
| `JoinLeftB` | 0..6000 | 커넥터 B. 내부 상태. 충전할 수 있는데 다른 커넥터 때문에 전기를 늦춰 붙일 때, 붙일 때까지 남은 주기 수. 1주기는 100ms이고 10이면 1초, 100이면 10초, 300이면 30초, 600이면 1분, 6000이면 10분이다. 0이면 이런 차례를 기다리는 중이 아니다 |  | 없음 (항상 결정됨을 증명) |
| `LampA` | {Off, Plugged, Charging, Done, Waiting} | 커넥터 A. 표시등. 출력 lamp_a. Off=0 꺼짐, Plugged=1 차가 꽂혀 있음, Charging=2 충전 중, Done=3 완료, Waiting=4 기다리는 중 |  | 없음 (항상 결정됨을 증명) |
| `LampB` | {Off, Plugged, Charging, Done, Waiting} | 커넥터 B. 표시등. 출력 lamp_b. Off=0 꺼짐, Plugged=1 차가 꽂혀 있음, Charging=2 충전 중, Done=3 완료, Waiting=4 기다리는 중 |  | 없음 (항상 결정됨을 증명) |
| `LastLoad` | 0..1000 dA | 내부 상태. 집의 다른 전기 제품이 쓰는 전류(HomeLoad)의 마지막 정상값. 이번 주기가 정상이면 이번 값이다. 1 dA = 0.1A |  | 없음 (항상 결정됨을 증명) |
| `Limit` | 100..1000 dA | 내부 값. 실제로 지키는 집 한도. 이번 주기의 HomeLimit으로만 정한다. 쉰 까닭을 가릴 때(ShortStart) 직전 주기의 값도 쓴다. 1 dA = 0.1A |  | 없음 (항상 결정됨을 증명) |
| `LockA` | bool | 커넥터 A. 잠금 장치. 출력 lock_a. 참=1 잠김(차에서 뺄 수 없음), 거짓=0 풀림 |  | 없음 (항상 결정됨을 증명) |
| `LockB` | bool | 커넥터 B. 잠금 장치. 출력 lock_b. 참=1 잠김(차에서 뺄 수 없음), 거짓=0 풀림 |  | 없음 (항상 결정됨을 증명) |
| `LongRestA` | bool | 커넥터 A. 내부 상태. 가장 최근의 쉼이 횟수에 넣는 쉼(ShortStart)이고 1시간 안에 세 번째나 그 뒤의 것인지. 참이면 쉬기 시작한 때부터 5분이 지나야 다시 충전한다 |  | 없음 (항상 결정됨을 증명) |
| `LongRestB` | bool | 커넥터 B. 내부 상태. 가장 최근의 쉼이 횟수에 넣는 쉼(ShortStart)이고 1시간 안에 세 번째나 그 뒤의 것인지. 참이면 쉬기 시작한 때부터 5분이 지나야 다시 충전한다 |  | 없음 (항상 결정됨을 증명) |
| `NeedResetA` | bool | 커넥터 A. 사람의 리셋을 기다리는지. 출력 need_reset_a. 참=1 기다림, 거짓=0 아님 |  | 없음 (항상 결정됨을 증명) |
| `NeedResetB` | bool | 커넥터 B. 사람의 리셋을 기다리는지. 출력 need_reset_b. 참=1 기다림, 거짓=0 아님 |  | 없음 (항상 결정됨을 증명) |
| `NeedTapA` | bool | 커넥터 A. 내부 상태. 시작한 카드의 주인이 충전을 멈추거나 카드로 잠금을 푼 뒤 아직 다시 시작하지 않았는지. 참인 동안에는 카드를 다시 대고 10분 안에 누른 시작 버튼만 받는다 |  | 없음 (항상 결정됨을 증명) |
| `NeedTapB` | bool | 커넥터 B. 내부 상태. 시작한 카드의 주인이 충전을 멈추거나 카드로 잠금을 푼 뒤 아직 다시 시작하지 않았는지. 참인 동안에는 카드를 다시 대고 10분 안에 누른 시작 버튼만 받는다 |  | 없음 (항상 결정됨을 증명) |
| `ObeyedA` | 0..320 dA | 커넥터 A. 내부 상태. 차가 마지막으로 지킨 전류. 차가 내준 전류보다 1.0A 넘게 많이 쓰는 동안에는 줄어들지 않는다. 내준 전류를 막 줄여 차가 아직 따라 줄이는 중인 것과, 차가 스스로 넘겨 쓰는 것을 가려낸다. 1 dA = 0.1A |  | 없음 (항상 결정됨을 증명) |
| `ObeyedB` | 0..320 dA | 커넥터 B. 내부 상태. 차가 마지막으로 지킨 전류. 차가 내준 전류보다 1.0A 넘게 많이 쓰는 동안에는 줄어들지 않는다. 내준 전류를 막 줄여 차가 아직 따라 줄이는 중인 것과, 차가 스스로 넘겨 쓰는 것을 가려낸다. 1 dA = 0.1A |  | 없음 (항상 결정됨을 증명) |
| `OfferA` | 0..320 dA | 커넥터 A. 차에 써도 된다고 알려 주는 최대 전류. 온도 때문에 낮춘 뒤의 값이다. 출력 offer_a_da. 1 dA = 0.1A, 0은 전류를 주지 않음 |  | 없음 (항상 결정됨을 증명) |
| `OfferB` | 0..320 dA | 커넥터 B. 차에 써도 된다고 알려 주는 최대 전류. 온도 때문에 낮춘 뒤의 값이다. 출력 offer_b_da. 1 dA = 0.1A, 0은 전류를 주지 않음 |  | 없음 (항상 결정됨을 증명) |
| `OverCountA` | 0..51 | 커넥터 A. 내부 상태. 전기가 통하던 동안(직전 주기의 Relay가 참) 측정 전류가 직전 주기에 내준 전류보다 1.0A 넘게 많았던 연속 주기 수. 1주기는 100ms이고 50이면 5초, 51이면 5초를 넘긴 것이다 |  | 없음 (항상 결정됨을 증명) |
| `OverCountB` | 0..51 | 커넥터 B. 내부 상태. 전기가 통하던 동안(직전 주기의 Relay가 참) 측정 전류가 직전 주기에 내준 전류보다 1.0A 넘게 많았던 연속 주기 수. 1주기는 100ms이고 50이면 5초, 51이면 5초를 넘긴 것이다 |  | 없음 (항상 결정됨을 증명) |
| `PairCount` | 0..600 | 내부 상태. 태양광에서 남는 전기(SolarSpare)가 두 대가 함께 쓸 만큼(PairNeed) 이상이고 집의 여유도 6A 이상(RoomOk)인 것이 이어진 연속 주기 수. 두 커넥터가 함께 쓴다. 1주기는 100ms이며 600이면 60초 이상이다 |  | 없음 (항상 결정됨을 증명) |
| `PrevRestAgeA` | 0..36001 | 커넥터 A. 내부 상태. 횟수에 넣는 쉼 가운데 가장 최근 것의 바로 앞 것을 시작한 주기 뒤 지난 주기 수. 36001이면 1시간을 넘겼거나 그런 쉼이 없는 것이다. 차가 빠지면 36001이 된다 |  | 없음 (항상 결정됨을 증명) |
| `PrevRestAgeB` | 0..36001 | 커넥터 B. 내부 상태. 횟수에 넣는 쉼 가운데 가장 최근 것의 바로 앞 것을 시작한 주기 뒤 지난 주기 수. 36001이면 1시간을 넘겼거나 그런 쉼이 없는 것이다. 차가 빠지면 36001이 된다 |  | 없음 (항상 결정됨을 증명) |
| `PrioA` | bool | 커넥터 A. 우선 충전이 걸려 있는지. 출력 prio_a. 참=1 걸림, 거짓=0 아님. 살아 있는 시작 요청(Request)이 있을 때만 참이고, 두 커넥터에 함께 걸리지 않는다. 정전 직전에 걸려 있었으면 이어받는다 |  | 없음 (항상 결정됨을 증명) |
| `PrioB` | bool | 커넥터 B. 우선 충전이 걸려 있는지. 출력 prio_b. 참=1 걸림, 거짓=0 아님. 살아 있는 시작 요청(Request)이 있을 때만 참이고, 두 커넥터에 함께 걸리지 않는다. 정전 직전에 걸려 있었으면 이어받는다 |  | 없음 (항상 결정됨을 증명) |
| `PrioSeenA` | bool | 커넥터 A. 내부 상태. 마지막 주기에 우선 충전 버튼이 눌려 있었는지. 전원을 켤 때는 눌려 있었던 것으로 본다 |  | 없음 (항상 결정됨을 증명) |
| `PrioSeenB` | bool | 커넥터 B. 내부 상태. 마지막 주기에 우선 충전 버튼이 눌려 있었는지. 전원을 켤 때는 눌려 있었던 것으로 본다 |  | 없음 (항상 결정됨을 증명) |
| `RefillLeftA` | 0..6000 | 커넥터 A. 내부 상태. 다 찼던 차가 충전 중인 다른 커넥터 옆에서 다시 시작을 받은 뒤 10분에서 남은 주기 수. 1주기는 100ms이고 6000이면 10분이다. 0이면 이런 10분을 기다리는 중이 아니다 |  | 없음 (항상 결정됨을 증명) |
| `RefillLeftB` | 0..6000 | 커넥터 B. 내부 상태. 다 찼던 차가 충전 중인 다른 커넥터 옆에서 다시 시작을 받은 뒤 10분에서 남은 주기 수. 1주기는 100ms이고 6000이면 10분이다. 0이면 이런 10분을 기다리는 중이 아니다 |  | 없음 (항상 결정됨을 증명) |
| `RelayA` | bool | 커넥터 A. 전원 릴레이. 출력 relay_a. 참=1 붙음(전기가 통함), 거짓=0 떨어짐 |  | 없음 (항상 결정됨을 증명) |
| `RelayB` | bool | 커넥터 B. 전원 릴레이. 출력 relay_b. 참=1 붙음(전기가 통함), 거짓=0 떨어짐 |  | 없음 (항상 결정됨을 증명) |
| `RequestA` | bool | 커넥터 A. 내부 상태. 받아들인 시작 요청이 아직 살아 있는지 |  | 없음 (항상 결정됨을 증명) |
| `RequestB` | bool | 커넥터 B. 내부 상태. 받아들인 시작 요청이 아직 살아 있는지 |  | 없음 (항상 결정됨을 증명) |
| `ResetSeen` | bool | 내부 상태. 마지막 주기에 리셋 버튼이 눌려 있었는지. 전원을 켤 때는 눌려 있었던 것으로 본다 |  | 없음 (항상 결정됨을 증명) |
| `RestAgeA` | 0..36001 | 커넥터 A. 내부 상태. 가장 최근에 횟수에 넣는 쉼을 시작한 주기(ShortStart)를 0으로 두고 그 뒤 지난 주기 수. 1주기는 100ms이고 3000이면 5분, 36000이면 1시간, 36001이면 1시간을 넘겼거나 그런 쉼이 없는 것이다. 차가 빠지면 36001이 된다 |  | 없음 (항상 결정됨을 증명) |
| `RestAgeB` | 0..36001 | 커넥터 B. 내부 상태. 가장 최근에 횟수에 넣는 쉼을 시작한 주기(ShortStart)를 0으로 두고 그 뒤 지난 주기 수. 1주기는 100ms이고 3000이면 5분, 36000이면 1시간, 36001이면 1시간을 넘겼거나 그런 쉼이 없는 것이다. 차가 빠지면 36001이 된다 |  | 없음 (항상 결정됨을 증명) |
| `RestingA` | bool | 커넥터 A. 내부 상태. 쉬는 중. 시작 요청이 살아 있고 차도 충전을 요구했지만, 집의 여유가 6A보다 적거나, 태양광에서 남는 전기가 모자라거나, 태양광 모드이거나 우선이 걸린 옆 차 때문에 비켜 주거나(Yield), 돌아온 뒤 기다려야 할 시간(10초, 세 번째 쉼이면 5분)이 남았거나, 고장 상태이거나, 정전 뒤 이어서 할 때까지 기다리느라(Hold) 전기를 끊어 두고 있는지. 쉬는 동안 차가 준비 안 됨으로 바뀌어도, 쉼이 끝나고 전기를 붙일 차례(JoinLeft)를 기다리는 동안에도 전기가 통할 때까지 참이다 |  | 없음 (항상 결정됨을 증명) |
| `RestingB` | bool | 커넥터 B. 내부 상태. 쉬는 중. 시작 요청이 살아 있고 차도 충전을 요구했지만, 집의 여유가 6A보다 적거나, 태양광에서 남는 전기가 모자라거나, 태양광 모드이거나 우선이 걸린 옆 차 때문에 비켜 주거나(Yield), 돌아온 뒤 기다려야 할 시간(10초, 세 번째 쉼이면 5분)이 남았거나, 고장 상태이거나, 정전 뒤 이어서 할 때까지 기다리느라(Hold) 전기를 끊어 두고 있는지. 쉬는 동안 차가 준비 안 됨으로 바뀌어도, 쉼이 끝나고 전기를 붙일 차례(JoinLeft)를 기다리는 동안에도 전기가 통할 때까지 참이다 |  | 없음 (항상 결정됨을 증명) |
| `ResumeA` | bool | 커넥터 A. 내부 상태. 정전 뒤 이어서 할 차례. 정전 직전에 충전하거나 기다리던 것을 이어받았고(Back) 전원이 들어온 뒤 직전 주기까지 전기가 통하지 않았는지(전기가 처음 통한 주기에는 아직 참이고 다음 주기부터 거짓이다). 주인이 카드나 정지 버튼으로 끝내도 5분과 1분 간격이 지나기 전에는 참으로 남아, 다시 시작해도 그때까지 기다린다. 차가 다 차거나 빠지면, 인증된 카드가 없으면(User가 0), 또는 그 시간이 지났고 다른 커넥터도 이어서 할 차례로 시작 요청이 살아 있는 것이 아닌데 이 커넥터에 시작 요청이 없으면 거짓이다 |  | 없음 (항상 결정됨을 증명) |
| `ResumeB` | bool | 커넥터 B. 내부 상태. 정전 뒤 이어서 할 차례. 정전 직전에 충전하거나 기다리던 것을 이어받았고(Back) 전원이 들어온 뒤 직전 주기까지 전기가 통하지 않았는지(전기가 처음 통한 주기에는 아직 참이고 다음 주기부터 거짓이다). 주인이 카드나 정지 버튼으로 끝내도 5분과 1분 간격이 지나기 전에는 참으로 남아, 다시 시작해도 그때까지 기다린다. 차가 다 차거나 빠지면, 인증된 카드가 없으면(User가 0), 또는 그 시간이 지났고 다른 커넥터도 이어서 할 차례로 시작 요청이 살아 있는 것이 아닌데 이 커넥터에 시작 요청이 없으면 거짓이다 |  | 없음 (항상 결정됨을 증명) |
| `RoomCount` | 0..100 | 내부 상태. 집 전류 센서가 정상이면서 집의 여유가 6A 이상(RoomOk)으로 이어진 연속 주기 수. 두 커넥터가 함께 쓴다. 여유가 돌아온 첫 주기가 1이고, 1주기는 100ms이며 100이면 10초 이상이다. 쉬지 않는 동안에도 센다 |  | 없음 (항상 결정됨을 증명) |
| `SameCarA` | bool | 커넥터 A. 내부 상태. 정전 직전의 것을 이어받은(Back) 차가 그 뒤로 뽑히지 않고 꽂혀 있어 이어받은 카드가 인증되어 있는지. 충전을 끝내거나 차가 다 차도 남는다 |  | 없음 (항상 결정됨을 증명) |
| `SameCarB` | bool | 커넥터 B. 내부 상태. 정전 직전의 것을 이어받은(Back) 차가 그 뒤로 뽑히지 않고 꽂혀 있어 이어받은 카드가 인증되어 있는지. 충전을 끝내거나 차가 다 차도 남는다 |  | 없음 (항상 결정됨을 증명) |
| `ServedA` | bool | 커넥터 A. 내부 상태. 지금 인증된 카드로 한 번이라도 전기가 통했는지. 정전 직전의 것을 이어받았으면(Back) 통한 것으로 본다. 시작 요청이 끝나도 남고, 인증이 지워지면 거짓이다 |  | 없음 (항상 결정됨을 증명) |
| `ServedB` | bool | 커넥터 B. 내부 상태. 지금 인증된 카드로 한 번이라도 전기가 통했는지. 정전 직전의 것을 이어받았으면(Back) 통한 것으로 본다. 시작 요청이 끝나도 남고, 인증이 지워지면 거짓이다 |  | 없음 (항상 결정됨을 증명) |
| `SkipA` | bool | 커넥터 A. 내부 상태. 예약 건너뜀. 참이면 이번 예약 시간(예약 시간 밖이면 다음 예약 시간)이 끝날 때까지 예약으로 저절로 시작하지 않는다. 예약이 꺼져 있을 때는 쓰이지 않는다 |  | 없음 (항상 결정됨을 증명) |
| `SkipB` | bool | 커넥터 B. 내부 상태. 예약 건너뜀. 참이면 이번 예약 시간(예약 시간 밖이면 다음 예약 시간)이 끝날 때까지 예약으로 저절로 시작하지 않는다. 예약이 꺼져 있을 때는 쓰이지 않는다 |  | 없음 (항상 결정됨을 증명) |
| `SpareCount` | 0..100 | 내부 상태. 집 전류 센서가 정상이면서, 한 커넥터에 우선이 걸려 있고 다른 커넥터도 충전할 만큼 남는 것(SpareOk)이 이어진 연속 주기 수. 두 커넥터가 함께 쓴다. 우선이 없으면 0이다. 1주기는 100ms이며 100이면 10초 이상이다 |  | 없음 (항상 결정됨을 증명) |
| `StartSeenA` | bool | 커넥터 A. 내부 상태. 마지막 주기에 시작 버튼이 눌려 있었는지. 전원을 켤 때는 눌려 있었던 것으로 본다 |  | 없음 (항상 결정됨을 증명) |
| `StartSeenB` | bool | 커넥터 B. 내부 상태. 마지막 주기에 시작 버튼이 눌려 있었는지. 전원을 켤 때는 눌려 있었던 것으로 본다 |  | 없음 (항상 결정됨을 증명) |
| `SunCount` | 0..600 | 내부 상태. 태양광에서 남는 전기(SolarSpare)가 6A 이상으로 이어진 연속 주기 수. 두 커넥터가 함께 쓴다. 6A 이상이 된 첫 주기가 1이고, 1주기는 100ms이며 600이면 60초 이상이다. 태양광 모드가 꺼져 있을 때도 센다 |  | 없음 (항상 결정됨을 증명) |
| `UpCount` | 0..3001 | 내부 상태. 전원이 들어온 뒤 ctrl_step이 불린 횟수. 첫 호출이 1이고, 1주기는 100ms이며 3001이면 첫 호출에서 5분(3000주기)이 지난 것이다. 3001에서 멈춘다. 두 커넥터가 함께 쓴다 |  | 없음 (항상 결정됨을 증명) |
| `UserA` | 0..50 | 커넥터 A. 인증되어 있는 카드의 번호. 출력 user_a. 0=없음, 1~50=카드 번호. 두 커넥터의 값이 0이 아니면서 같으면, 카드를 댔을 때 두 커넥터가 모두 비어 있던 것이라 어느 커넥터에 쓸지 아직 정해지지 않은 것이다 |  | 없음 (항상 결정됨을 증명) |
| `UserB` | 0..50 | 커넥터 B. 인증되어 있는 카드의 번호. 출력 user_b. 0=없음, 1~50=카드 번호. 두 커넥터의 값이 0이 아니면서 같으면, 카드를 댔을 때 두 커넥터가 모두 비어 있던 것이라 어느 커넥터에 쓸지 아직 정해지지 않은 것이다 |  | 없음 (항상 결정됨을 증명) |
| `WaitCountA` | 0..601 | 커넥터 A. 내부 상태. 시작을 받은 뒤 차가 요구하기를 기다린 주기 수. 시작을 받은 주기가 0이고, 1주기는 100ms이며 600이면 60.0초, 601이면 60초가 지난 것이다. 집의 여유가 모자라 쉬는 동안(Resting)과 전기를 붙일 차례를 기다리는 동안(JoinLeft가 0보다 큼), 예약 시간 안(Window)에서는 세지 않는다 |  | 없음 (항상 결정됨을 증명) |
| `WaitCountB` | 0..601 | 커넥터 B. 내부 상태. 시작을 받은 뒤 차가 요구하기를 기다린 주기 수. 시작을 받은 주기가 0이고, 1주기는 100ms이며 600이면 60.0초, 601이면 60초가 지난 것이다. 집의 여유가 모자라 쉬는 동안(Resting)과 전기를 붙일 차례를 기다리는 동안(JoinLeft가 0보다 큼), 예약 시간 안(Window)에서는 세지 않는다 |  | 없음 (항상 결정됨을 증명) |
| `WasFullA` | bool | 커넥터 A. 내부 상태. 차가 다 찼다고 한 뒤 차가 빠지지도, 다시 전기가 통하지도 않았는지. 차가 다시 요구하면 거짓이 되는 Finished와 달리, 차가 다시 요구하거나 시작 버튼을 눌러도 남는다 |  | 없음 (항상 결정됨을 증명) |
| `WasFullB` | bool | 커넥터 B. 내부 상태. 차가 다 찼다고 한 뒤 차가 빠지지도, 다시 전기가 통하지도 않았는지. 차가 다시 요구하면 거짓이 되는 Finished와 달리, 차가 다시 요구하거나 시작 버튼을 눌러도 남는다 |  | 없음 (항상 결정됨을 증명) |
| `WideCount` | 0..600 | 내부 상태. 집 전류 센서가 정상이면서 집의 여유(Room)가 12A 이상으로 이어진 연속 주기 수. 두 커넥터가 함께 쓴다. 1주기는 100ms이며 600이면 60초 이상이다 |  | 없음 (항상 결정됨을 증명) |
| `WindowA` | bool | 커넥터 A. 내부 상태. 예약이 켜져 있고 지금 시각이 예약 시간(시작 시각부터 끝 시각 바로 앞까지) 안이거나, 정전 때문에 늘려 준 시간(GraceLeft)이 남았는지. 예약 시간이 끝났는지 가릴 때 직전 주기의 값도 쓴다 |  | 없음 (항상 결정됨을 증명) |
| `WindowB` | bool | 커넥터 B. 내부 상태. 예약이 켜져 있고 지금 시각이 예약 시간(시작 시각부터 끝 시각 바로 앞까지) 안이거나, 정전 때문에 늘려 준 시간(GraceLeft)이 남았는지. 예약 시간이 끝났는지 가릴 때 직전 주기의 값도 쓴다 |  | 없음 (항상 결정됨을 증명) |

## 정의 규칙

모든 증명이 항상 전제하는 모델의 구조입니다. 개발 대상의 현재 출력은 제한할 수 없습니다.

| ID | 식 | 설명 |
|---|---|---|
| AX-1 | `implies(SavedOk and SavedNeedResetA, SavedFaultA != 'NoFault') and implies(SavedOk and SavedNeedResetB, SavedFaultB != 'NoFault')` | 정전 직전에 사람의 리셋을 기다리고 있었으면 고장 표시도 켜져 있었다 |

## 정의식

| 이름 | 식 | 설명 |
|---|---|---|
| `AbleA` | `FaultA == 'NoFault' and not HoldA and DemandA and RoomOk and (pre(RelayA) or not pre(RestingA) or RestDoneA)` | 커넥터 A. 태양광과 옆 커넥터를 따지지 않으면 충전할 수 있음. 고장 상태가 아니고(Fault가 NoFault) 정전 뒤 5분을 기다리는 중도 아니며(Hold가 거짓) 전류가 필요하고(Demand) 집의 여유가 6A 이상이며(RoomOk), 다음 셋 가운데 하나이다. 직전 주기에 전기가 통했거나, 직전 주기에 쉬는 중이 아니었거나, 쉼이 끝났다(RestDone) |
| `AbleB` | `FaultB == 'NoFault' and not HoldB and DemandB and RoomOk and (pre(RelayB) or not pre(RestingB) or RestDoneB)` | 커넥터 B. 태양광과 옆 커넥터를 따지지 않으면 충전할 수 있음. 고장 상태가 아니고(Fault가 NoFault) 정전 뒤 5분을 기다리는 중도 아니며(Hold가 거짓) 전류가 필요하고(Demand) 집의 여유가 6A 이상이며(RoomOk), 다음 셋 가운데 하나이다. 직전 주기에 전기가 통했거나, 직전 주기에 쉬는 중이 아니었거나, 쉼이 끝났다(RestDone) |
| `AfterA` | `0 if not ResumeA else ((600 if FirstB else 0) if ResumeB else GapNow)` | 커넥터 A. 정전 뒤 시작을 늦출 주기 수. 이어서 할 차례(Resume)가 아니면 0이다. 두 커넥터가 모두 이어서 할 차례이면 먼저인 쪽(FirstB가 거짓이면 A, 참이면 B)은 0, 다른 쪽은 600(1분)이다. 이 커넥터만 이어서 할 차례이면 먼저 시작한 쪽에서 1분이 되기까지 남은 주기 수(GapNow)이다 |
| `AfterB` | `0 if not ResumeB else ((0 if FirstB else 600) if ResumeA else GapNow)` | 커넥터 B. 정전 뒤 시작을 늦출 주기 수. 이어서 할 차례(Resume)가 아니면 0이다. 두 커넥터가 모두 이어서 할 차례이면 먼저인 쪽(FirstB가 거짓이면 A, 참이면 B)은 0, 다른 쪽은 600(1분)이다. 이 커넥터만 이어서 할 차례이면 먼저 시작한 쪽에서 1분이 되기까지 남은 주기 수(GapNow)이다 |
| `ArriveA` | `WindowA and not pre(WindowA) and not SkipA and CarA != 'Full'` | 커넥터 A. 예약 시작 시각이 됨. 이번 주기에 예약 시간 안이 되었고(직전 주기에는 아니었음) 예약을 건너뛰는 중이 아니며 차가 다 찬 것도 아니다 |
| `ArriveB` | `WindowB and not pre(WindowB) and not SkipB and CarB != 'Full'` | 커넥터 B. 예약 시작 시각이 됨. 이번 주기에 예약 시간 안이 되었고(직전 주기에는 아니었음) 예약을 건너뛰는 중이 아니며 차가 다 찬 것도 아니다 |
| `AutoStartA` | `WindowA and not SkipA and CarA == 'Wants' and not pre(RequestA) and UserA != 0 and UserA != UserB` | 커넥터 A. 예약으로 시작함. 예약 시간 안이고(Window) 예약을 건너뛰는 중이 아니며(Skip이 거짓) 차가 충전을 요구하는데, 직전 주기에 살아 있는 시작 요청이 없고, 카드가 이 커넥터에만 인증되어 있다(User가 0이 아니고 다른 커넥터의 User와 다름) |
| `AutoStartB` | `WindowB and not SkipB and CarB == 'Wants' and not pre(RequestB) and UserB != 0 and UserB != UserA` | 커넥터 B. 예약으로 시작함. 예약 시간 안이고(Window) 예약을 건너뛰는 중이 아니며(Skip이 거짓) 차가 충전을 요구하는데, 직전 주기에 살아 있는 시작 요청이 없고, 카드가 이 커넥터에만 인증되어 있다(User가 0이 아니고 다른 커넥터의 User와 다름) |
| `BackA` | `Boot and SavedOk and SavedLampA in {'Charging','Waiting'} and SavedUserA != 0 and SavedUserA != SavedUserB and CarA != 'NoCar'` | 커넥터 A. 정전 직전의 것을 이어받음. 전원이 들어온 뒤 첫 주기(Boot)이고 정전 직전의 기록이 있으며(SavedOk), 그때 표시등이 충전 중이나 기다리는 중이었고, 이 커넥터에 카드가 인증되어 있었고 그 카드가 다른 커넥터의 카드와 달랐으며(SavedUser가 0이 아니고 다른 커넥터의 SavedUser와 다름) 지금 차가 꽂혀 있다 |
| `BackB` | `Boot and SavedOk and SavedLampB in {'Charging','Waiting'} and SavedUserB != 0 and SavedUserB != SavedUserA and CarB != 'NoCar'` | 커넥터 B. 정전 직전의 것을 이어받음. 전원이 들어온 뒤 첫 주기(Boot)이고 정전 직전의 기록이 있으며(SavedOk), 그때 표시등이 충전 중이나 기다리는 중이었고, 이 커넥터에 카드가 인증되어 있었고 그 카드가 다른 커넥터의 카드와 달랐으며(SavedUser가 0이 아니고 다른 커넥터의 SavedUser와 다름) 지금 차가 꽂혀 있다 |
| `BackRunA` | `BackA and SavedLampA == 'Charging'` | 커넥터 A. 충전하던 것을 이어받음. 이어받으면서(Back) 정전 직전의 표시등이 충전 중이었다 |
| `BackRunB` | `BackB and SavedLampB == 'Charging'` | 커넥터 B. 충전하던 것을 이어받음. 이어받으면서(Back) 정전 직전의 표시등이 충전 중이었다 |
| `BlockedA` | `CarA in {'NoCar','Full'} or StopOkA or OverTripA or ShutA or UserA == 0 or ReleaseA` | 커넥터 A. 시작을 받을 수 없는 상황. 차가 없거나, 다 찼거나, 받아들이는 정지(StopOk)이거나, 과전류로 끝냈거나(OverTrip), 예약 때문에 충전할 수 없거나(Shut), 인증된 카드가 없거나(User가 0), 카드로 끝냈다(Release) |
| `BlockedB` | `CarB in {'NoCar','Full'} or StopOkB or OverTripB or ShutB or UserB == 0 or ReleaseB` | 커넥터 B. 시작을 받을 수 없는 상황. 차가 없거나, 다 찼거나, 받아들이는 정지(StopOk)이거나, 과전류로 끝냈거나(OverTrip), 예약 때문에 충전할 수 없거나(Shut), 인증된 카드가 없거나(User가 0), 카드로 끝냈다(Release) |
| `Boot` | `pre(UpCount) == 0` | 전원이 들어온 뒤 첫 주기. ctrl_init 뒤 ctrl_step이 처음 불린 때이다 |
| `Both` | `(RelayA and RelayB) or (RelayA and 1 <= JoinLeftB and JoinLeftB <= 10) or (RelayB and 1 <= JoinLeftA and JoinLeftA <= 10)` | 전류를 둘로 나눌 때. 이번 주기에 두 커넥터에 모두 전기가 통하거나, 한쪽에 전기가 통하고 다른 쪽이 1초(10주기) 안에 붙을 차례이다(JoinLeft가 1 이상 10 이하). 그래서 새 커넥터가 붙기 1초 전에 충전 중인 쪽의 전류를 먼저 낮춘다 |
| `BuyingA` | `SunOnA and pre(RelayA) and not TightA and SolarSpare < (PairNeed if Pair else 60)` | 커넥터 A. 사 온 전기를 보태는 중. 태양광으로 제한하는 중이고(SunOn) 직전 주기에 전기가 통했고 옆 차와 나눠야 하는 때(Tight)가 아닌데 태양광에서 남는 전기가 모자란다. 모자란다는 것은 6A(60 dA)보다 적은 것이고, 태양광으로 제한하는 두 대가 함께 충전하던 중(Pair)이면 PairNeed보다 적은 것이다 |
| `BuyingB` | `SunOnB and pre(RelayB) and not TightB and SolarSpare < (PairNeed if Pair else 60)` | 커넥터 B. 사 온 전기를 보태는 중. 태양광으로 제한하는 중이고(SunOn) 직전 주기에 전기가 통했고 옆 차와 나눠야 하는 때(Tight)가 아닌데 태양광에서 남는 전기가 모자란다. 모자란다는 것은 6A(60 dA)보다 적은 것이고, 태양광으로 제한하는 두 대가 함께 충전하던 중(Pair)이면 PairNeed보다 적은 것이다 |
| `CanA` | `ReadyA and not YieldA` | 커넥터 A. 충전할 수 있음. 옆 커넥터를 따지지 않으면 충전할 수 있고(Ready) 옆 차 때문에 쉬어야 하는 것(Yield)도 아니다. 전기를 붙일 차례(JoinLeft)는 따지지 않는다 |
| `CanB` | `ReadyB and not YieldB` | 커넥터 B. 충전할 수 있음. 옆 커넥터를 따지지 않으면 충전할 수 있고(Ready) 옆 차 때문에 쉬어야 하는 것(Yield)도 아니다. 전기를 붙일 차례(JoinLeft)는 따지지 않는다 |
| `CancelA` | `pre(RestingA) and not ((pre(SameCarA) and pre(UpCount) <= 3000) or (pre(ResumeA) and (pre(JoinLeftA) > 0 or CarA == 'NotReady'))) and pre(FaultA) == 'NoFault' and FaultA == 'NoFault' and (StartPressA or (StartBtnA and not pre(StartSeenA)))` | 커넥터 A. 쉬는 중의 취소. 직전 주기에 쉬는 중(Resting)이었고, 정전 뒤 이어서 하려고 정해 둔 시간이나 차를 기다리는 중(직전 주기에 SameCar가 참이면서 UpCount가 3000 이하였거나, 직전 주기의 Resume이 참이면서 직전 주기의 JoinLeft가 0보다 크거나 차가 준비 안 됨)이 아니며, 직전 주기와 이번 주기에 모두 고장 상태가 아니며(Fault가 NoFault), 시작을 눌렀다(StartPress). 정지 버튼이 함께 눌려 있어도 시작 버튼을 새로 눌렀으면(직전 주기에는 눌려 있지 않았음) 같다. 잠겨 있는지, 카드를 대고 있는지는 따지지 않는다. 고장 때문에 쉬는 동안 누른 시작 버튼은 취소가 아니다 |
| `CancelB` | `pre(RestingB) and not ((pre(SameCarB) and pre(UpCount) <= 3000) or (pre(ResumeB) and (pre(JoinLeftB) > 0 or CarB == 'NotReady'))) and pre(FaultB) == 'NoFault' and FaultB == 'NoFault' and (StartPressB or (StartBtnB and not pre(StartSeenB)))` | 커넥터 B. 쉬는 중의 취소. 직전 주기에 쉬는 중(Resting)이었고, 정전 뒤 이어서 하려고 정해 둔 시간이나 차를 기다리는 중(직전 주기에 SameCar가 참이면서 UpCount가 3000 이하였거나, 직전 주기의 Resume이 참이면서 직전 주기의 JoinLeft가 0보다 크거나 차가 준비 안 됨)이 아니며, 직전 주기와 이번 주기에 모두 고장 상태가 아니며(Fault가 NoFault), 시작을 눌렀다(StartPress). 정지 버튼이 함께 눌려 있어도 시작 버튼을 새로 눌렀으면(직전 주기에는 눌려 있지 않았음) 같다. 잠겨 있는지, 카드를 대고 있는지는 따지지 않는다. 고장 때문에 쉬는 동안 누른 시작 버튼은 취소가 아니다 |
| `CapA` | `LeadCapA if LeadA else (FollowCapA if LeadB else (min(min(min(CableA, CableB), Room // 2), min(SunLimitA, SunLimitB)) if Both else min(min(CableA, Room), SunLimitA)))` | 커넥터 A. 줄 수 있는 가장 큰 전류(dA). 자기가 우선 쪽(Lead)이면 LeadCap, 다른 커넥터가 우선 쪽이면 FollowCap이다. 우선 쪽이 없으면 다음과 같다. 둘로 나눌 때(Both)는 두 케이블이 버티는 값, 집의 여유의 절반(0.1A 아래는 버림), 두 커넥터의 태양광 한계(SunLimit) 가운데 가장 작은 값이라 두 커넥터가 같다. 아니면 자기 케이블이 버티는 값, 집의 여유, 자기 태양광 한계 가운데 가장 작은 값이다. 둘로 나눌 때는 6A(60 dA)보다 작을 수 있고 가장 작으면 3A(30 dA)이다 |
| `CapB` | `LeadCapB if LeadB else (FollowCapB if LeadA else (min(min(min(CableA, CableB), Room // 2), min(SunLimitA, SunLimitB)) if Both else min(min(CableB, Room), SunLimitB)))` | 커넥터 B. 줄 수 있는 가장 큰 전류(dA). 자기가 우선 쪽(Lead)이면 LeadCap, 다른 커넥터가 우선 쪽이면 FollowCap이다. 우선 쪽이 없으면 다음과 같다. 둘로 나눌 때(Both)는 두 케이블이 버티는 값, 집의 여유의 절반(0.1A 아래는 버림), 두 커넥터의 태양광 한계(SunLimit) 가운데 가장 작은 값이라 두 커넥터가 같다. 아니면 자기 케이블이 버티는 값, 집의 여유, 자기 태양광 한계 가운데 가장 작은 값이다. 둘로 나눌 때는 6A(60 dA)보다 작을 수 있고 가장 작으면 3A(30 dA)이다 |
| `ChooseA` | `SharedCard and (StartPressA or (not StartPressB and ArriveA))` | 함께 걸린 카드를 커넥터 A로 정함. 카드 하나가 두 커넥터에 함께 걸려 있고(SharedCard), A의 시작을 눌렀거나, B의 시작을 누르지 않았는데 A의 예약 시작 시각이 되었다(ArriveA) |
| `ChooseB` | `SharedCard and not ChooseA and (StartPressB or ArriveB)` | 함께 걸린 카드를 커넥터 B로 정함. 카드 하나가 두 커넥터에 함께 걸려 있고(SharedCard), A로 정하지 않았으며, B의 시작을 눌렀거나 B의 예약 시작 시각이 되었다(ArriveB) |
| `ClosedA` | `SchedOnA and not WindowA` | 커넥터 A. 예약 시간 밖. 예약이 켜져 있는데 지금 시각이 예약 시간 안(정전 때문에 늘려 준 시간 포함)이 아니다. 시작 시각과 끝 시각이 같으면 예약 시간 밖이다 |
| `ClosedB` | `SchedOnB and not WindowB` | 커넥터 B. 예약 시간 밖. 예약이 켜져 있는데 지금 시각이 예약 시간 안(정전 때문에 늘려 준 시간 포함)이 아니다. 시작 시각과 끝 시각이 같으면 예약 시간 밖이다 |
| `DayOverA` | `SunOnA and SunCount < 600 and pre(RequestA) and not pre(RelayA) and pre(JoinLeftA) == 0 and not pre(ServedA) and not pre(LockA) and not pre(BeganA) and (CardDayA == 864001 if CardMinA == 0 else CardMinA == 1440)` | 커넥터 A. 24시간을 기다리기만 함. 태양광으로 제한하는 중이고(SunOn) 태양광에서 남는 전기가 6A 이상으로 60초 이어진 상태가 아니며(SunCount가 600보다 작음), 직전 주기에 시작 요청이 살아 있는데 전기는 통하지 않았고 전기를 붙일 차례를 기다리는 중도 아니었으며(JoinLeft가 0), 이 카드로 한 번도 전기가 통한 적이 없으며(직전 주기의 Served, Lock, Began이 모두 거짓), 카드를 댄 지 24시간이 되었다. 24시간은 시계로 재어 CardMin이 1440이 된 때이다. 카드를 댄 뒤 시계가 한 번도 바뀌지 않았을 때(CardMin이 0)만 주기 수로 재어 24시간(864000주기)을 넘긴 때(CardDay가 864001)이다 |
| `DayOverB` | `SunOnB and SunCount < 600 and pre(RequestB) and not pre(RelayB) and pre(JoinLeftB) == 0 and not pre(ServedB) and not pre(LockB) and not pre(BeganB) and (CardDayB == 864001 if CardMinB == 0 else CardMinB == 1440)` | 커넥터 B. 24시간을 기다리기만 함. 태양광으로 제한하는 중이고(SunOn) 태양광에서 남는 전기가 6A 이상으로 60초 이어진 상태가 아니며(SunCount가 600보다 작음), 직전 주기에 시작 요청이 살아 있는데 전기는 통하지 않았고 전기를 붙일 차례를 기다리는 중도 아니었으며(JoinLeft가 0), 이 카드로 한 번도 전기가 통한 적이 없으며(직전 주기의 Served, Lock, Began이 모두 거짓), 카드를 댄 지 24시간이 되었다. 24시간은 시계로 재어 CardMin이 1440이 된 때이다. 카드를 댄 뒤 시계가 한 번도 바뀌지 않았을 때(CardMin이 0)만 주기 수로 재어 24시간(864000주기)을 넘긴 때(CardDay가 864001)이다 |
| `DemandA` | `RequestA and CarA == 'Wants'` | 커넥터 A. 전류가 필요함. 이번 주기에 시작 요청이 살아 있고 차가 충전을 요구한다. 지금 전기가 통하는지는 따지지 않는다 |
| `DemandB` | `RequestB and CarB == 'Wants'` | 커넥터 B. 전류가 필요함. 이번 주기에 시작 요청이 살아 있고 차가 충전을 요구한다. 지금 전기가 통하는지는 따지지 않는다 |
| `EndLeftA` | `(SchedEndA - Clock + 1440) % 1440` | 커넥터 A. 지금부터 원래 예약 끝 시각이 다음에 올 때까지 남은 분. 예약 끝 시각에서 지금 시각(Clock)을 뺀 값이고 음수이면 1440을 더한다. 정전 때문에 늘려 준 시간(GraceLeft)은 더하지 않는다. 예약이 켜져 있을 때만 쓴다 |
| `EndLeftB` | `(SchedEndB - Clock + 1440) % 1440` | 커넥터 B. 지금부터 원래 예약 끝 시각이 다음에 올 때까지 남은 분. 예약 끝 시각에서 지금 시각(Clock)을 뺀 값이고 음수이면 1440을 더한다. 정전 때문에 늘려 준 시간(GraceLeft)은 더하지 않는다. 예약이 켜져 있을 때만 쓴다 |
| `ExpiredA` | `CardAgeA == 6001 and not pre(RequestA) and not pre(ArmedA)` | 커넥터 A. 카드의 10분이 지남. 카드를 마지막으로 댄 뒤 10분(6000주기)을 넘겼고(CardAge가 6001) 직전 주기에 살아 있는 시작 요청이 없으며 걸어 둔 상태(Armed)도 아니었다 |
| `ExpiredB` | `CardAgeB == 6001 and not pre(RequestB) and not pre(ArmedB)` | 커넥터 B. 카드의 10분이 지남. 카드를 마지막으로 댄 뒤 10분(6000주기)을 넘겼고(CardAge가 6001) 직전 주기에 살아 있는 시작 요청이 없으며 걸어 둔 상태(Armed)도 아니었다 |
| `FaultStartA` | `HazardA and pre(FaultA) == 'NoFault'` | 커넥터 A. 고장이 새로 남. 이번 주기에 고장 원인이 있고 직전 주기에는 고장 상태가 아니었다. 고장 상태인 동안 원인이 없어졌다 다시 생긴 것은 새로 난 것이 아니다 |
| `FaultStartB` | `HazardB and pre(FaultB) == 'NoFault'` | 커넥터 B. 고장이 새로 남. 이번 주기에 고장 원인이 있고 직전 주기에는 고장 상태가 아니었다. 고장 상태인 동안 원인이 없어졌다 다시 생긴 것은 새로 난 것이 아니다 |
| `FirstB` | `PrioB or (not PrioA and SchedOnB and (not SchedOnA or EndLeftB < EndLeftA))` | 정전 뒤 두 대가 이어서 할 때 커넥터 B가 먼저임. 다음 둘 가운데 하나이다. (가) 커넥터 B에 우선이 걸려 있다. (나) 어느 쪽에도 우선이 걸려 있지 않고 B의 예약이 켜져 있으며, A의 예약이 꺼져 있거나 B의 원래 예약 끝 시각이 지금부터 A보다 먼저 온다(EndLeft가 더 작음). 거짓이면 커넥터 A가 먼저이다(남은 시간이 같을 때도 A이다). 두 커넥터가 모두 이어서 할 차례(Resume)일 때만 쓴다 |
| `FollowCapA` | `min(min(CableA, SunLimitA), Room if not SpareOkA and not RelayB else (Room - TakeB if TakeB == CableB or (RelayB and TakeB == HeatLimB) else min(Room - TakeB, max(TakeB // 2, 60))))` | 커넥터 A. 다른 커넥터가 우선 쪽일 때 이 커넥터에 줄 수 있는 가장 큰 전류(dA). 자기 케이블이 버티는 값과 자기 태양광 한계(SunLimit)를 넘지 않으면서, 다음과 같다. 이 커넥터가 쓸 만큼 남지 않고(SpareOk가 거짓) 우선 쪽에 아직 전기가 통하지 않으면 집의 여유이다. 우선 쪽이 붙을 차례를 기다리는 1초 동안에만 생기는 일이고, 우선 쪽이 붙는 주기에 이 커넥터는 끊긴다. 그 밖에는, 우선 쪽이 케이블이 버티는 값이나(Take가 Cable과 같음) 온도 때문에 정한 한계(전기가 통하면서 Take가 HeatLim과 같음)까지 올라가 더 못 올라갈 때는 집의 여유에서 우선 쪽의 전류(Take)를 뺀 나머지이고, 아니면 우선 쪽 전류(Take)의 절반(0.1A 아래는 버림)과 6A(60 dA) 가운데 큰 값이되 그 나머지를 넘지 않는다 |
| `FollowCapB` | `min(min(CableB, SunLimitB), Room if not SpareOkB and not RelayA else (Room - TakeA if TakeA == CableA or (RelayA and TakeA == HeatLimA) else min(Room - TakeA, max(TakeA // 2, 60))))` | 커넥터 B. 다른 커넥터가 우선 쪽일 때 이 커넥터에 줄 수 있는 가장 큰 전류(dA). 자기 케이블이 버티는 값과 자기 태양광 한계(SunLimit)를 넘지 않으면서, 다음과 같다. 이 커넥터가 쓸 만큼 남지 않고(SpareOk가 거짓) 우선 쪽에 아직 전기가 통하지 않으면 집의 여유이다. 우선 쪽이 붙을 차례를 기다리는 1초 동안에만 생기는 일이고, 우선 쪽이 붙는 주기에 이 커넥터는 끊긴다. 그 밖에는, 우선 쪽이 케이블이 버티는 값이나(Take가 Cable과 같음) 온도 때문에 정한 한계(전기가 통하면서 Take가 HeatLim과 같음)까지 올라가 더 못 올라갈 때는 집의 여유에서 우선 쪽의 전류(Take)를 뺀 나머지이고, 아니면 우선 쪽 전류(Take)의 절반(0.1A 아래는 버림)과 6A(60 dA) 가운데 큰 값이되 그 나머지를 넘지 않는다 |
| `GapNow` | `max(pre(GapLeft) - 1, 0)` | 이번 주기에 새로 이어서 시작한 커넥터를 따지기 전의 GapLeft. 직전 주기의 값에서 1을 뺀 값과 0 가운데 큰 값이다 |
| `GrantA` | `TapCard and pre(UserA) == 0 and CarA != 'NoCar' and (pre(UserB) != CardId or (not pre(LockB) and not pre(RequestB) and not pre(ArmedB)))` | 커넥터 A. 새 카드를 인증함. 등록된 카드를 새로 댔고(TapCard), 직전 주기에 이 커넥터에 인증된 카드가 없었으며, 이 커넥터에 차가 꽂혀 있다. 다만 그 카드가 직전 주기에 다른 커넥터에 인증되어 있었으면, 직전 주기에 그 커넥터가 잠겨 있지도 시작 요청이 살아 있지도 않았고 다른 커넥터의 걸어 둔 상태(Armed)도 아니었을 때만이다. 이때는 카드가 두 커넥터에 함께 걸린다 |
| `GrantB` | `TapCard and pre(UserB) == 0 and CarB != 'NoCar' and (pre(UserA) != CardId or (not pre(LockA) and not pre(RequestA) and not pre(ArmedA)))` | 커넥터 B. 새 카드를 인증함. 등록된 카드를 새로 댔고(TapCard), 직전 주기에 이 커넥터에 인증된 카드가 없었으며, 이 커넥터에 차가 꽂혀 있다. 다만 그 카드가 직전 주기에 다른 커넥터에 인증되어 있었으면, 직전 주기에 그 커넥터가 잠겨 있지도 시작 요청이 살아 있지도 않았고 다른 커넥터의 걸어 둔 상태(Armed)도 아니었을 때만이다. 이때는 카드가 두 커넥터에 함께 걸린다 |
| `HalfNowA` | `max(BaseA // 2, 60)` | 커넥터 A. 지금 줄 전류의 절반(dA). 이번 주기의 Base의 절반(0.1A 아래는 버림)이다. 절반이 6A(60 dA)보다 작으면 6A이다 |
| `HalfNowB` | `max(BaseB // 2, 60)` | 커넥터 B. 지금 줄 전류의 절반(dA). 이번 주기의 Base의 절반(0.1A 아래는 버림)이다. 절반이 6A(60 dA)보다 작으면 6A이다 |
| `HalfPrevA` | `max(pre(OfferA) // 2, 60)` | 커넥터 A. 주던 전류의 절반(dA). 직전 주기의 Offer의 절반(0.1A 아래는 버림)이다. 절반이 6A(60 dA)보다 작으면 6A이다 |
| `HalfPrevB` | `max(pre(OfferB) // 2, 60)` | 커넥터 B. 주던 전류의 절반(dA). 직전 주기의 Offer의 절반(0.1A 아래는 버림)이다. 절반이 6A(60 dA)보다 작으면 6A이다 |
| `HazardA` | `LeakA or TempA > 900` | 커넥터 A. 고장 원인이 있음. 이번 주기에 누설이 감지되었거나 온도가 90.0도(900 dC)를 넘는다. 딱 90.0도는 넘은 것이 아니다 |
| `HazardB` | `LeakB or TempB > 900` | 커넥터 B. 고장 원인이 있음. 이번 주기에 누설이 감지되었거나 온도가 90.0도(900 dC)를 넘는다. 딱 90.0도는 넘은 것이 아니다 |
| `HeatLimA` | `max(LeadBaseA // 2, 60) if HotA and not pre(RelayA) else (320 if not pre(RelayA) else (min(pre(HeatCapA) + 1, 320) if not HotA else (pre(HeatCapA) if pre(HotA) else HalfPrevA)))` | 커넥터 A. 우선 쪽이면서 전기가 통할 때의 HeatCap(온도 때문에 정한 전류의 한계, dA)을 다른 커넥터의 전류보다 먼저 구한 것이다. 규칙은 HeatCap을 정하는 것과 같다. 뜨거운 채(Hot) 새로 붙으면(직전 주기에 전기가 통하지 않음) LeadBase의 절반(0.1A 아래는 버림)과 6A(60 dA) 가운데 큰 값, 뜨겁지 않은데 새로 붙으면 320, 뜨겁지 않고 계속 통하면 직전 주기의 HeatCap에 0.1A를 더한 값과 320 가운데 작은 값, 계속 뜨거우면 직전 주기의 HeatCap 그대로, 새로 뜨거워졌으면 HalfPrev이다 |
| `HeatLimB` | `max(LeadBaseB // 2, 60) if HotB and not pre(RelayB) else (320 if not pre(RelayB) else (min(pre(HeatCapB) + 1, 320) if not HotB else (pre(HeatCapB) if pre(HotB) else HalfPrevB)))` | 커넥터 B. 우선 쪽이면서 전기가 통할 때의 HeatCap(온도 때문에 정한 전류의 한계, dA)을 다른 커넥터의 전류보다 먼저 구한 것이다. 규칙은 HeatCap을 정하는 것과 같다. 뜨거운 채(Hot) 새로 붙으면(직전 주기에 전기가 통하지 않음) LeadBase의 절반(0.1A 아래는 버림)과 6A(60 dA) 가운데 큰 값, 뜨겁지 않은데 새로 붙으면 320, 뜨겁지 않고 계속 통하면 직전 주기의 HeatCap에 0.1A를 더한 값과 320 가운데 작은 값, 계속 뜨거우면 직전 주기의 HeatCap 그대로, 새로 뜨거워졌으면 HalfPrev이다 |
| `HoldA` | `SameCarA and UpCount <= 3000 and not pre(RelayA)` | 커넥터 A. 정전 뒤 5분을 기다림. 정전 직전의 것을 이어받은 차가 그대로 꽂혀 있고(SameCar) 전원이 들어온 첫 호출에서 아직 5분(3000주기)이 지나지 않았으며, 직전 주기에 전기가 통하지 않았다(5분 안에는 언제나 그렇다) |
| `HoldB` | `SameCarB and UpCount <= 3000 and not pre(RelayB)` | 커넥터 B. 정전 뒤 5분을 기다림. 정전 직전의 것을 이어받은 차가 그대로 꽂혀 있고(SameCar) 전원이 들어온 첫 호출에서 아직 5분(3000주기)이 지나지 않았으며, 직전 주기에 전기가 통하지 않았다(5분 안에는 언제나 그렇다) |
| `HomeOk` | `0 <= HomeLoad and HomeLoad <= 1000` | 집 전류 센서 정상. HomeLoad가 0 이상 1000 dA(100A) 이하이다 |
| `KeptA` | `0 if CarA == 'NoCar' or DayOverA else (SavedUserA if BackA else (pre(UserA) if pre(LockA) else (0 if ExpiredA or (pre(UserA) != 0 and pre(UserA) == pre(UserB) and not pre(RequestA) and CarB == 'NoCar') else (CardId if GrantA else pre(UserA)))))` | 커넥터 A. 한 커넥터로 고르는 것을 따지기 전의 인증 카드. 위에서부터 처음 맞는 것으로 정한다. 차가 없거나 24시간을 기다리기만 했으면(DayOver) 0, 정전 직전의 것을 이어받으면(Back) SavedUser, 직전 주기에 잠겨 있었으면 직전 주기의 User, 카드의 10분이 지났거나(Expired), 직전 주기에 두 커넥터에 함께 걸려 있던 카드인데(두 User가 0이 아니면서 같고 이 커넥터에 살아 있는 시작 요청이 없었음) 다른 커넥터의 차가 없으면 0, 새 카드를 인증했으면(Grant) 이번 주기의 CardId, 나머지는 직전 주기의 User이다 |
| `KeptB` | `0 if CarB == 'NoCar' or DayOverB else (SavedUserB if BackB else (pre(UserB) if pre(LockB) else (0 if ExpiredB or (pre(UserB) != 0 and pre(UserB) == pre(UserA) and not pre(RequestB) and CarA == 'NoCar') else (CardId if GrantB else pre(UserB)))))` | 커넥터 B. 한 커넥터로 고르는 것을 따지기 전의 인증 카드. 위에서부터 처음 맞는 것으로 정한다. 차가 없거나 24시간을 기다리기만 했으면(DayOver) 0, 정전 직전의 것을 이어받으면(Back) SavedUser, 직전 주기에 잠겨 있었으면 직전 주기의 User, 카드의 10분이 지났거나(Expired), 직전 주기에 두 커넥터에 함께 걸려 있던 카드인데(두 User가 0이 아니면서 같고 이 커넥터에 살아 있는 시작 요청이 없었음) 다른 커넥터의 차가 없으면 0, 새 카드를 인증했으면(Grant) 이번 주기의 CardId, 나머지는 직전 주기의 User이다 |
| `LatchMissA` | `NeedResetA and WindowA and not (StartPressA and CarA in {'NotReady','Wants'}) and ((not pre(WindowA) and not pre(RequestA) and not (BackA and OutInA and OutageMin < OutRemA)) or (pre(SkipA) and pre(WindowA)))` | 커넥터 A. 리셋을 기다리다 예약 시작 시각을 넘김. 사람의 리셋을 기다리는 중(NeedReset)이고 예약 시간 안이며, 꽂힌 차(준비 안 됨이나 요구함)의 시작을 누른 것(StartPress)이 아니고, 다음 둘 가운데 하나이다. (가) 이번 주기에 예약 시간 안이 되었고(직전 주기에는 아니었음. 시작 시각이 되었거나, 예약 시간 안에 예약을 켰거나, 예약 시간 안에 전원이 들어온 때 등이다) 직전 주기에 살아 있는 시작 요청이 없었다. 다만 정전 직전의 것을 이어받는 첫 주기(Back)이고, 정전이 시작될 때와 지금이 같은 예약 시간이면(OutIn이 참이고 OutageMin이 OutRem보다 작음) 아니다. (나) 직전 주기에도 예약 시간 안이면서 예약을 건너뛰는 중(Skip)이었다 |
| `LatchMissB` | `NeedResetB and WindowB and not (StartPressB and CarB in {'NotReady','Wants'}) and ((not pre(WindowB) and not pre(RequestB) and not (BackB and OutInB and OutageMin < OutRemB)) or (pre(SkipB) and pre(WindowB)))` | 커넥터 B. 리셋을 기다리다 예약 시작 시각을 넘김. 사람의 리셋을 기다리는 중(NeedReset)이고 예약 시간 안이며, 꽂힌 차(준비 안 됨이나 요구함)의 시작을 누른 것(StartPress)이 아니고, 다음 둘 가운데 하나이다. (가) 이번 주기에 예약 시간 안이 되었고(직전 주기에는 아니었음. 시작 시각이 되었거나, 예약 시간 안에 예약을 켰거나, 예약 시간 안에 전원이 들어온 때 등이다) 직전 주기에 살아 있는 시작 요청이 없었다. 다만 정전 직전의 것을 이어받는 첫 주기(Back)이고, 정전이 시작될 때와 지금이 같은 예약 시간이면(OutIn이 참이고 OutageMin이 OutRem보다 작음) 아니다. (나) 직전 주기에도 예약 시간 안이면서 예약을 건너뛰는 중(Skip)이었다 |
| `LeadA` | `Both and PrioA` | 커넥터 A. 우선 쪽임. 전류를 둘로 나눌 때(Both)이고 이 커넥터에 우선이 걸려 있다. 우선은 한 번에 한 커넥터에만 걸린다 |
| `LeadB` | `Both and PrioB` | 커넥터 B. 우선 쪽임. 전류를 둘로 나눌 때(Both)이고 이 커넥터에 우선이 걸려 있다. 우선은 한 번에 한 커넥터에만 걸린다 |
| `LeadBaseA` | `min(LeadCapA, RiseA)` | 커넥터 A. 우선 쪽일 때의 Base(온도 때문에 낮추기 전의 전류, dA). LeadCap과 자기 Rise 가운데 작은 값이다 |
| `LeadBaseB` | `min(LeadCapB, RiseB)` | 커넥터 B. 우선 쪽일 때의 Base(온도 때문에 낮추기 전의 전류, dA). LeadCap과 자기 Rise 가운데 작은 값이다 |
| `LeadCapA` | `min(CableA, Room - min(min(CableB, SunLimitB), Room // 3))` | 커넥터 A. 우선 쪽일 때 줄 수 있는 가장 큰 전류(dA). 자기 케이블이 버티는 값과, 집의 여유에서 다른 커넥터의 몫을 뺀 값 가운데 작은 값이다. 다른 커넥터의 몫은 집의 여유의 3분의 1(0.1A 아래는 버림), 그 케이블이 버티는 값, 그 태양광 한계(SunLimit) 가운데 가장 작은 값이다 |
| `LeadCapB` | `min(CableB, Room - min(min(CableA, SunLimitA), Room // 3))` | 커넥터 B. 우선 쪽일 때 줄 수 있는 가장 큰 전류(dA). 자기 케이블이 버티는 값과, 집의 여유에서 다른 커넥터의 몫을 뺀 값 가운데 작은 값이다. 다른 커넥터의 몫은 집의 여유의 3분의 1(0.1A 아래는 버림), 그 케이블이 버티는 값, 그 태양광 한계(SunLimit) 가운데 가장 작은 값이다 |
| `OutClock` | `(Clock - OutageMin + 10080) % 1440` | 정전이 시작된 시각. 이번 주기의 시계(Clock)에서 전기가 끊겨 있던 시간(OutageMin)을 뺀 시각을 자정부터 지난 분으로 나타낸 것이다. 음수가 되지 않게 10080(7일)을 더한 뒤 1440으로 나눈 나머지이다. 전원이 들어온 뒤 첫 주기(Boot)에만 쓴다 |
| `OutInA` | `SchedOnA and ((OutClock >= SchedStartA and OutClock < SchedEndA) if SchedStartA <= SchedEndA else (OutClock >= SchedStartA or OutClock < SchedEndA))` | 커넥터 A. 정전이 시작될 때 예약 시간이었음. 예약이 켜져 있고 정전이 시작된 시각(OutClock)이 예약 시작 시각부터 끝 시각 바로 앞까지(끝이 시작보다 작으면 자정을 넘김)이다. 시작 시각과 끝 시각이 같으면 언제나 거짓이다. 예약 설정은 이번 주기의 값을 쓴다 |
| `OutInB` | `SchedOnB and ((OutClock >= SchedStartB and OutClock < SchedEndB) if SchedStartB <= SchedEndB else (OutClock >= SchedStartB or OutClock < SchedEndB))` | 커넥터 B. 정전이 시작될 때 예약 시간이었음. 예약이 켜져 있고 정전이 시작된 시각(OutClock)이 예약 시작 시각부터 끝 시각 바로 앞까지(끝이 시작보다 작으면 자정을 넘김)이다. 시작 시각과 끝 시각이 같으면 언제나 거짓이다. 예약 설정은 이번 주기의 값을 쓴다 |
| `OutRemA` | `(SchedEndA - OutClock + 1440) % 1440` | 커넥터 A. 정전이 시작될 때 예약 끝 시각까지 남아 있던 분. 예약 끝 시각에서 정전이 시작된 시각(OutClock)을 뺀 값이고 음수이면 1440을 더한다. OutIn이 참일 때만 쓰며 그때는 1 이상 1439 이하이다 |
| `OutRemB` | `(SchedEndB - OutClock + 1440) % 1440` | 커넥터 B. 정전이 시작될 때 예약 끝 시각까지 남아 있던 분. 예약 끝 시각에서 정전이 시작된 시각(OutClock)을 뺀 값이고 음수이면 1440을 더한다. OutIn이 참일 때만 쓰며 그때는 1 이상 1439 이하이다 |
| `OverTripA` | `OverCountA == 51 or SurgeA` | 커넥터 A. 과전류로 끝냄. 측정 전류가 내준 전류보다 1.0A 넘게 많은 상태가 5초(50주기)를 넘겨 이어졌거나(OverCount가 51), 두 대가 충전 중일 때 넘겨 써서 집 한도를 넘긴다(Surge) |
| `OverTripB` | `OverCountB == 51 or SurgeB` | 커넥터 B. 과전류로 끝냄. 측정 전류가 내준 전류보다 1.0A 넘게 많은 상태가 5초(50주기)를 넘겨 이어졌거나(OverCount가 51), 두 대가 충전 중일 때 넘겨 써서 집 한도를 넘긴다(Surge) |
| `OwnerHereA` | `pre(UserA) != 0 and CardId == pre(UserA)` | 커넥터 A. 인증된 카드를 대고 있음. 이번 주기에 대고 있는 카드가 직전 주기에 이 커넥터에 인증되어 있던 카드이다. 새로 댔는지는 따지지 않는다 |
| `OwnerHereB` | `pre(UserB) != 0 and CardId == pre(UserB)` | 커넥터 B. 인증된 카드를 대고 있음. 이번 주기에 대고 있는 카드가 직전 주기에 이 커넥터에 인증되어 있던 카드이다. 새로 댔는지는 따지지 않는다 |
| `OwnerStopA` | `pre(RequestA) and (ReleaseA or (StopOkA and (pre(LockA) or pre(BeganA))))` | 커넥터 A. 주인이 멈춤. 직전 주기에 시작 요청이 살아 있었는데, 인증된 카드를 새로 대어 끝냈거나(Release), 받아들이는 정지(StopOk)이면서 직전 주기에 잠겨 있었거나 직전 주기의 Began이 참이었다(그 시작 요청으로 전기가 통한 적이 있음). 이때 받아들이는 정지는 인증된 카드를 대고 누른 것뿐이다. 전기가 통한 적 없이 잠기지도 않은 때 누른 정지 버튼과 쉬는 중 시작 버튼으로 취소한 것은 들지 않는다 |
| `OwnerStopB` | `pre(RequestB) and (ReleaseB or (StopOkB and (pre(LockB) or pre(BeganB))))` | 커넥터 B. 주인이 멈춤. 직전 주기에 시작 요청이 살아 있었는데, 인증된 카드를 새로 대어 끝냈거나(Release), 받아들이는 정지(StopOk)이면서 직전 주기에 잠겨 있었거나 직전 주기의 Began이 참이었다(그 시작 요청으로 전기가 통한 적이 있음). 이때 받아들이는 정지는 인증된 카드를 대고 누른 것뿐이다. 전기가 통한 적 없이 잠기지도 않은 때 누른 정지 버튼과 쉬는 중 시작 버튼으로 취소한 것은 들지 않는다 |
| `Pair` | `SunOnA and SunOnB and pre(RelayA) and pre(RelayB) and DemandA and DemandB and FaultA == 'NoFault' and FaultB == 'NoFault'` | 태양광으로 제한하는 두 대가 함께 충전하던 중. 두 커넥터가 모두 태양광으로 제한하는 중이고(SunOn), 직전 주기에 둘 다 전기가 통했고, 이번 주기에 둘 다 전류가 필요하며(Demand) 고장이 아니다 |
| `PairNeed` | `min(120, Room)` | 두 대가 모두 태양광 모드일 때 함께 쓰는 데 필요한 남는 전기(dA). 12A(120 dA)와 집의 여유 가운데 작은 값이다. 집의 여유가 12A보다 적으면 두 대가 합쳐 그 여유까지만 쓰므로 그만큼만 있으면 된다 |
| `PickUpA` | `BackA and not BlockedA and not LatchMissA and not CancelA and not WithdrawnA and not WaitOverA` | 커넥터 A. 시작 요청을 이어받음. 정전 직전의 것을 이어받는 첫 주기(Back)이고, 시작을 받을 수 없는 상황(Blocked)도 리셋을 기다리다 예약 시작 시각을 넘긴 것(LatchMiss)도 아니다. Cancel, Withdrawn, WaitOver도 아니어야 하지만 이 셋은 첫 주기에 일어나지 않는다 |
| `PickUpB` | `BackB and not BlockedB and not LatchMissB and not CancelB and not WithdrawnB and not WaitOverB` | 커넥터 B. 시작 요청을 이어받음. 정전 직전의 것을 이어받는 첫 주기(Back)이고, 시작을 받을 수 없는 상황(Blocked)도 리셋을 기다리다 예약 시작 시각을 넘긴 것(LatchMiss)도 아니다. Cancel, Withdrawn, WaitOver도 아니어야 하지만 이 셋은 첫 주기에 일어나지 않는다 |
| `PrioStartA` | `UrgentA and PrioTapA and pre(AwaitingA) and not pre(RelayA) and not pre(RestingA) and UserA != UserB` | 커넥터 A. 우선 버튼으로 시작함. 이번 주기에 받아들인 우선 버튼(PrioTap)으로 우선으로 다루고(Urgent) 직전 주기에 예약한 시각을 기다리는 중(Awaiting)이었으며 전기가 통하지도(Relay) 쉬는 중(Resting)도 아니었고, 인증된 카드가 다른 커넥터에 함께 걸려 있지 않다(두 User가 다름) |
| `PrioStartB` | `UrgentB and PrioTapB and pre(AwaitingB) and not pre(RelayB) and not pre(RestingB) and UserB != UserA` | 커넥터 B. 우선 버튼으로 시작함. 이번 주기에 받아들인 우선 버튼(PrioTap)으로 우선으로 다루고(Urgent) 직전 주기에 예약한 시각을 기다리는 중(Awaiting)이었으며 전기가 통하지도(Relay) 쉬는 중(Resting)도 아니었고, 인증된 카드가 다른 커넥터에 함께 걸려 있지 않다(두 User가 다름) |
| `PrioTapA` | `PrioBtnA and not pre(PrioSeenA) and not NeedResetA and CarA in {'NotReady','Wants'} and not StopOkA and not CancelA and not ReleaseA and (pre(RequestA) or (StartPressA and pre(UserA) != 0) or (pre(AwaitingA) and not (pre(NeedTapA) and CardAgeA == 6001)))` | 커넥터 A. 받아들이는 우선 버튼. 이번 주기에 우선 버튼을 새로 눌렀고(직전 주기에는 눌려 있지 않았음), 사람의 리셋을 기다리는 중(NeedReset)이 아니고, 차가 준비 안 됨이거나 충전을 요구하며, 같은 주기에 받아들이는 정지(StopOk), 쉬는 중의 취소(Cancel), 카드로 끝냄(Release)이 모두 아니고, 다음 셋 가운데 하나이다. (가) 직전 주기에 시작 요청이 살아 있었다. (나) 이번 주기에 시작을 눌렀고(StartPress) 직전 주기에 인증된 카드가 있었다(User가 0이 아님). (다) 직전 주기에 예약한 시각을 기다리는 중(Awaiting)이었고, 주인이 충전을 멈춘 뒤 카드를 다시 대지 않은 것이 아니다(직전 주기의 NeedTap이 참이면서 이번 주기의 CardAge가 6001인 때가 아님) |
| `PrioTapB` | `PrioBtnB and not pre(PrioSeenB) and not NeedResetB and CarB in {'NotReady','Wants'} and not StopOkB and not CancelB and not ReleaseB and (pre(RequestB) or (StartPressB and pre(UserB) != 0) or (pre(AwaitingB) and not (pre(NeedTapB) and CardAgeB == 6001)))` | 커넥터 B. 받아들이는 우선 버튼. 이번 주기에 우선 버튼을 새로 눌렀고(직전 주기에는 눌려 있지 않았음), 사람의 리셋을 기다리는 중(NeedReset)이 아니고, 차가 준비 안 됨이거나 충전을 요구하며, 같은 주기에 받아들이는 정지(StopOk), 쉬는 중의 취소(Cancel), 카드로 끝냄(Release)이 모두 아니고, 다음 셋 가운데 하나이다. (가) 직전 주기에 시작 요청이 살아 있었다. (나) 이번 주기에 시작을 눌렀고(StartPress) 직전 주기에 인증된 카드가 있었다(User가 0이 아님). (다) 직전 주기에 예약한 시각을 기다리는 중(Awaiting)이었고, 주인이 충전을 멈춘 뒤 카드를 다시 대지 않은 것이 아니다(직전 주기의 NeedTap이 참이면서 이번 주기의 CardAge가 6001인 때가 아님) |
| `QueuedA` | `JoinLeftA > 0` | 커넥터 A. 전기를 붙일 차례를 기다림. 충전할 수 있지만 다른 커넥터 때문에 1초, 10초, 30초나 10분을 늦춰 붙이려고 기다리는 중이다 |
| `QueuedB` | `JoinLeftB > 0` | 커넥터 B. 전기를 붙일 차례를 기다림. 충전할 수 있지만 다른 커넥터 때문에 1초, 10초, 30초나 10분을 늦춰 붙이려고 기다리는 중이다 |
| `ReadyA` | `AbleA and SunOkA` | 커넥터 A. 옆 커넥터를 따지지 않으면 충전할 수 있음. 태양광을 따지지 않으면 충전할 수 있고(Able) 태양광 때문에 기다리지 않아도 된다(SunOk) |
| `ReadyB` | `AbleB and SunOkB` | 커넥터 B. 옆 커넥터를 따지지 않으면 충전할 수 있음. 태양광을 따지지 않으면 충전할 수 있고(Able) 태양광 때문에 기다리지 않아도 된다(SunOk) |
| `ReleaseA` | `TapCard and OwnerHereA and (pre(LockA) or pre(RequestA))` | 커넥터 A. 카드로 끝냄. 충전과 잠금만 끝나고 인증은 남는다. 인증된 카드를 새로 댔고(TapCard, OwnerHere), 직전 주기에 잠겨 있었거나 시작 요청이 살아 있었다 |
| `ReleaseB` | `TapCard and OwnerHereB and (pre(LockB) or pre(RequestB))` | 커넥터 B. 카드로 끝냄. 충전과 잠금만 끝나고 인증은 남는다. 인증된 카드를 새로 댔고(TapCard, OwnerHere), 직전 주기에 잠겨 있었거나 시작 요청이 살아 있었다 |
| `ReservedA` | `SchedOnA and SchedStartA != SchedEndA and not SkipA and ArmedA` | 커넥터 A. 예약이 살아 있음. 예약이 켜져 있고 시작 시각과 끝 시각이 다르며 예약을 건너뛰는 중이 아니고, 걸어 둔 상태(Armed)이다 |
| `ReservedB` | `SchedOnB and SchedStartB != SchedEndB and not SkipB and ArmedB` | 커넥터 B. 예약이 살아 있음. 예약이 켜져 있고 시작 시각과 끝 시각이 다르며 예약을 건너뛰는 중이 아니고, 걸어 둔 상태(Armed)이다 |
| `ResetBackA` | `Boot and SavedOk and SavedNeedResetA` | 커넥터 A. 리셋 기다림을 이어받음. 전원이 들어온 뒤 첫 주기(Boot)이고 정전 직전의 기록이 있으며(SavedOk) 그때 사람의 리셋을 기다리고 있었다. 차가 꽂혀 있는지는 따지지 않는다 |
| `ResetBackB` | `Boot and SavedOk and SavedNeedResetB` | 커넥터 B. 리셋 기다림을 이어받음. 전원이 들어온 뒤 첫 주기(Boot)이고 정전 직전의 기록이 있으며(SavedOk) 그때 사람의 리셋을 기다리고 있었다. 차가 꽂혀 있는지는 따지지 않는다 |
| `ResetOkA` | `pre(NeedResetA) and ResetBtn and not pre(ResetSeen) and not HazardA` | 커넥터 A. 받아들이는 리셋. 직전 주기에 사람의 리셋을 기다리고 있었고(NeedReset), 이번 주기에 리셋 버튼을 새로 눌렀으며(직전 주기에는 눌려 있지 않았음), 고장 원인(Hazard)이 없다 |
| `ResetOkB` | `pre(NeedResetB) and ResetBtn and not pre(ResetSeen) and not HazardB` | 커넥터 B. 받아들이는 리셋. 직전 주기에 사람의 리셋을 기다리고 있었고(NeedReset), 이번 주기에 리셋 버튼을 새로 눌렀으며(직전 주기에는 눌려 있지 않았음), 고장 원인(Hazard)이 없다 |
| `RestDoneA` | `RoomCount == 100 and (not pre(LongRestA) or pre(RestAgeA) + 1 >= 3000) and (not SunOnA or SunCount == 600)` | 커넥터 A. 쉼이 끝남. 센서가 정상인 채 여유(RoomOk)가 100주기(10초) 이어졌고, 1시간 안에 세 번째나 그 뒤의 쉼이면 쉬기 시작한 주기에서 3000주기(5분)도 지났으며, 태양광으로 제한하는 중(SunOn)이면 태양광에서 남는 전기도 6A 이상으로 600주기(60초) 이어졌다(SunCount가 600) |
| `RestDoneB` | `RoomCount == 100 and (not pre(LongRestB) or pre(RestAgeB) + 1 >= 3000) and (not SunOnB or SunCount == 600)` | 커넥터 B. 쉼이 끝남. 센서가 정상인 채 여유(RoomOk)가 100주기(10초) 이어졌고, 1시간 안에 세 번째나 그 뒤의 쉼이면 쉬기 시작한 주기에서 3000주기(5분)도 지났으며, 태양광으로 제한하는 중(SunOn)이면 태양광에서 남는 전기도 6A 이상으로 600주기(60초) 이어졌다(SunCount가 600) |
| `RestStartA` | `RestingA and not pre(RestingA)` | 커넥터 A. 쉬기 시작함. 이번 주기에 쉬는 중이고 직전 주기에는 아니었다 |
| `RestStartB` | `RestingB and not pre(RestingB)` | 커넥터 B. 쉬기 시작함. 이번 주기에 쉬는 중이고 직전 주기에는 아니었다 |
| `RiseA` | `320 if not pre(RelayA) else (pre(BaseA) + 1 if Both else max(pre(BaseA) + 1, 60))` | 커넥터 A. 올릴 수 있는 한계(dA). 직전 주기에 전기가 통했으면 그때의 Base(온도 때문에 낮추기 전의 전류)에 0.1A를 더한 값이다. 1주기에 0.1A이면 1초에 1.0A이다. 다만 둘로 나누지 않을 때(Both가 아님)는 그 값이 6A(60 dA)보다 작으면 60이다. 직전 주기에 전기가 통하지 않았으면 한계가 없다는 뜻으로 가장 큰 값 320이다 |
| `RiseB` | `320 if not pre(RelayB) else (pre(BaseB) + 1 if Both else max(pre(BaseB) + 1, 60))` | 커넥터 B. 올릴 수 있는 한계(dA). 직전 주기에 전기가 통했으면 그때의 Base(온도 때문에 낮추기 전의 전류)에 0.1A를 더한 값이다. 1주기에 0.1A이면 1초에 1.0A이다. 다만 둘로 나누지 않을 때(Both가 아님)는 그 값이 6A(60 dA)보다 작으면 60이다. 직전 주기에 전기가 통하지 않았으면 한계가 없다는 뜻으로 가장 큰 값 320이다 |
| `Room` | `Limit - LastLoad if BadCount <= 600 else 0` | 집의 여유. 집 한도(Limit)에서 다른 전기 제품이 쓰는 전류를 뺀, 두 커넥터의 차가 합쳐서 쓸 수 있는 전류(dA). 이번 주기의 Limit, LastLoad, BadCount로 구하고 음수일 수 있다. 센서가 이상해도 60초까지는 마지막 정상값으로 구하고, 60초를 넘기거나 전원을 켠 뒤 정상값을 받은 적이 없으면 0으로 본다 |
| `RoomOk` | `Room >= 60` | 집의 여유가 6A(60 dA) 이상이다. 차가 한 대이든 두 대이든 같다 |
| `SchedOffA` | `pre(AwaitingA) and not pre(RestingA) and not SchedOnA and CarA == 'Wants' and UserA != UserB` | 커넥터 A. 기다리던 예약을 끔. 직전 주기에 예약한 시각을 기다리는 중(Awaiting)이었고 쉬는 중(Resting)은 아니었는데 이번 주기에 예약이 꺼졌고 차가 충전을 요구하며, 인증된 카드가 다른 커넥터에 함께 걸려 있지 않다(두 User가 다름) |
| `SchedOffB` | `pre(AwaitingB) and not pre(RestingB) and not SchedOnB and CarB == 'Wants' and UserB != UserA` | 커넥터 B. 기다리던 예약을 끔. 직전 주기에 예약한 시각을 기다리는 중(Awaiting)이었고 쉬는 중(Resting)은 아니었는데 이번 주기에 예약이 꺼졌고 차가 충전을 요구하며, 인증된 카드가 다른 커넥터에 함께 걸려 있지 않다(두 User가 다름) |
| `SharedCard` | `KeptA == KeptB and KeptA != 0 and not pre(LockA) and not pre(LockB) and not pre(RequestA) and not pre(RequestB)` | 카드 하나가 두 커넥터에 함께 걸려 있음. 두 커넥터의 Kept가 0이 아니면서 같고, 직전 주기에 두 커넥터 모두 잠겨 있지도 시작 요청이 살아 있지도 않았다. 시작 버튼을 누르거나 예약 시작 시각이 되면(ChooseA, ChooseB) 어느 커넥터에 쓸지 정해진다 |
| `ShortStartA` | `RestStartA and pre(RelayA) and BadCount <= 600 and pre(Limit) - LastLoad < 60` | 커넥터 A. 횟수에 넣는 쉼을 시작함. 이번 주기에 쉬기 시작했고(RestStart) 직전 주기까지 전기가 통하고 있었으며, 집 전류 센서가 60초 넘게 이상해서 쉬는 것이 아니다(BadCount가 600 이하), 직전 주기의 집 한도(Limit)로 따져도 이번 주기의 집의 다른 전류(LastLoad) 때문에 여유가 6A보다 적다. 곧 충전하다가 집의 다른 제품이 많이 써서 쉰 것이다. 시작할 때부터 모자라 쉰 것과, 직전 주기의 집 한도 그대로였으면 모자라지 않았을 것(집 한도 입력이 이번 주기에 줄어서 모자라게 된 것)은 세지 않는다 |
| `ShortStartB` | `RestStartB and pre(RelayB) and BadCount <= 600 and pre(Limit) - LastLoad < 60` | 커넥터 B. 횟수에 넣는 쉼을 시작함. 이번 주기에 쉬기 시작했고(RestStart) 직전 주기까지 전기가 통하고 있었으며, 집 전류 센서가 60초 넘게 이상해서 쉬는 것이 아니다(BadCount가 600 이하), 직전 주기의 집 한도(Limit)로 따져도 이번 주기의 집의 다른 전류(LastLoad) 때문에 여유가 6A보다 적다. 곧 충전하다가 집의 다른 제품이 많이 써서 쉰 것이다. 시작할 때부터 모자라 쉰 것과, 직전 주기의 집 한도 그대로였으면 모자라지 않았을 것(집 한도 입력이 이번 주기에 줄어서 모자라게 된 것)은 세지 않는다 |
| `ShutA` | `ClosedA and not UrgentA` | 커넥터 A. 예약 때문에 충전할 수 없음. 예약을 켜 둔 채 예약 시간 밖인데(Closed) 우선으로 다루지도 않는다(Urgent가 거짓) |
| `ShutB` | `ClosedB and not UrgentB` | 커넥터 B. 예약 때문에 충전할 수 없음. 예약을 켜 둔 채 예약 시간 밖인데(Closed) 우선으로 다루지도 않는다(Urgent가 거짓) |
| `SpareOkA` | `Room >= 180 or Room - TopB >= 60` | 커넥터 A. 다른 커넥터가 우선일 때 이 커넥터도 충전할 만큼 남음. 집의 여유가 18A(180 dA) 이상이라 두 배로 나눠도 6A 이상 받거나, 집의 여유에서 우선 쪽의 케이블과 온도가 허락하는 가장 큰 전류(Top)를 빼고도 6A(60 dA) 이상 남는다 |
| `SpareOkB` | `Room >= 180 or Room - TopA >= 60` | 커넥터 B. 다른 커넥터가 우선일 때 이 커넥터도 충전할 만큼 남음. 집의 여유가 18A(180 dA) 이상이라 두 배로 나눠도 6A 이상 받거나, 집의 여유에서 우선 쪽의 케이블과 온도가 허락하는 가장 큰 전류(Top)를 빼고도 6A(60 dA) 이상 남는다 |
| `StartPressA` | `StartBtnA and not StopBtnA and not pre(StartSeenA) and not (pre(NeedTapA) and CardAgeA == 6001)` | 커넥터 A. 시작을 누름. 이번 주기에 시작 버튼이 눌려 있고 정지 버튼은 눌려 있지 않으며, 직전 주기에는 시작 버튼이 눌려 있지 않았다(새로 누름). 계속 누르고 있던 버튼은 정지 버튼을 떼어도 새로 누른 것이 아니다. 주인이 충전을 멈춘 뒤(직전 주기의 NeedTap)이면 카드를 다시 댄 지 10분이 지나지 않았을 때만이다(CardAge가 6001이 아님) |
| `StartPressB` | `StartBtnB and not StopBtnB and not pre(StartSeenB) and not (pre(NeedTapB) and CardAgeB == 6001)` | 커넥터 B. 시작을 누름. 이번 주기에 시작 버튼이 눌려 있고 정지 버튼은 눌려 있지 않으며, 직전 주기에는 시작 버튼이 눌려 있지 않았다(새로 누름). 계속 누르고 있던 버튼은 정지 버튼을 떼어도 새로 누른 것이 아니다. 주인이 충전을 멈춘 뒤(직전 주기의 NeedTap)이면 카드를 다시 댄 지 10분이 지나지 않았을 때만이다(CardAge가 6001이 아님) |
| `StopOkA` | `StopBtnA and (OwnerHereA or (not pre(LockA) and not pre(BeganA) and FaultA == 'NoFault' and not BackA))` | 커넥터 A. 받아들이는 정지. 정지 버튼이 눌려 있고, 다음 둘 가운데 하나이다. (가) 인증된 카드를 대고 있다(OwnerHere). (나) 직전 주기에 잠겨 있지 않았고, 지금 시작 요청으로 전기가 통한 적도 없으며(직전 주기의 Began이 거짓), 이번 주기에 고장 상태도 아니며(Fault가 NoFault), 정전 직전의 것을 이어받는 첫 주기도 아니다(Back이 거짓). 잠겨 있거나, 고장 상태이거나, 고장으로 잠금이 풀린 채 다시 붙기를 기다리는 동안 인증된 카드 없이 누른 정지 버튼은 들지 않는다 |
| `StopOkB` | `StopBtnB and (OwnerHereB or (not pre(LockB) and not pre(BeganB) and FaultB == 'NoFault' and not BackB))` | 커넥터 B. 받아들이는 정지. 정지 버튼이 눌려 있고, 다음 둘 가운데 하나이다. (가) 인증된 카드를 대고 있다(OwnerHere). (나) 직전 주기에 잠겨 있지 않았고, 지금 시작 요청으로 전기가 통한 적도 없으며(직전 주기의 Began이 거짓), 이번 주기에 고장 상태도 아니며(Fault가 NoFault), 정전 직전의 것을 이어받는 첫 주기도 아니다(Back이 거짓). 잠겨 있거나, 고장 상태이거나, 고장으로 잠금이 풀린 채 다시 붙기를 기다리는 동안 인증된 카드 없이 누른 정지 버튼은 들지 않는다 |
| `SunLimitA` | `min(max(SolarSpare // 2, 60) if SunShare else max(SolarSpare, 60), 320) if SunOnA else 320` | 커넥터 A. 태양광 때문에 줄 수 있는 가장 큰 전류(dA). 태양광으로 제한하지 않으면(SunOn이 거짓) 320이다. 제한하면 태양광에서 남는 전기, 두 커넥터가 모두 태양광으로 제한하며 나눠 쓸 때(SunShare)는 그 절반(0.1A 아래는 버림)이되, 6A(60 dA)보다 작으면 60이고 320보다 크면 320이다 |
| `SunLimitB` | `min(max(SolarSpare // 2, 60) if SunShare else max(SolarSpare, 60), 320) if SunOnB else 320` | 커넥터 B. 태양광 때문에 줄 수 있는 가장 큰 전류(dA). 태양광으로 제한하지 않으면(SunOn이 거짓) 320이다. 제한하면 태양광에서 남는 전기, 두 커넥터가 모두 태양광으로 제한하며 나눠 쓸 때(SunShare)는 그 절반(0.1A 아래는 버림)이되, 6A(60 dA)보다 작으면 60이고 320보다 크면 320이다 |
| `SunOkA` | `not SunOnA or SunOwnA or (SolarSpare >= 60 and (pre(RelayA) or SunCount == 600))` | 커넥터 A. 태양광 때문에 기다리지 않아도 됨. 태양광으로 제한하지 않거나(SunOn이 거짓), 사 온 전기로 이어 갈 수 있거나(SunOwn), 태양광에서 남는 전기가 6A(60 dA) 이상이면서 직전 주기에 전기가 통했거나 6A 이상인 것이 600주기(60초) 이어졌다(SunCount가 600). 시작 버튼을 누르거나 예약을 꺼서 새로 시작할 때도 600주기가 이어졌어야 한다 |
| `SunOkB` | `not SunOnB or SunOwnB or (SolarSpare >= 60 and (pre(RelayB) or SunCount == 600))` | 커넥터 B. 태양광 때문에 기다리지 않아도 됨. 태양광으로 제한하지 않거나(SunOn이 거짓), 사 온 전기로 이어 갈 수 있거나(SunOwn), 태양광에서 남는 전기가 6A(60 dA) 이상이면서 직전 주기에 전기가 통했거나 6A 이상인 것이 600주기(60초) 이어졌다(SunCount가 600). 시작 버튼을 누르거나 예약을 꺼서 새로 시작할 때도 600주기가 이어졌어야 한다 |
| `SunOnA` | `SolarOnA and not WindowA and not UrgentA` | 커넥터 A. 태양광으로 제한함. 태양광 모드가 켜져 있고(SolarOn) 지금이 예약 시간 안(Window)이 아니며 우선으로 다루지 않는다(Urgent가 거짓). 예약 시간 안이나 우선이 걸린 동안에는 태양광 모드가 켜져 있어도 제한하지 않는다 |
| `SunOnB` | `SolarOnB and not WindowB and not UrgentB` | 커넥터 B. 태양광으로 제한함. 태양광 모드가 켜져 있고(SolarOn) 지금이 예약 시간 안(Window)이 아니며 우선으로 다루지 않는다(Urgent가 거짓). 예약 시간 안이나 우선이 걸린 동안에는 태양광 모드가 켜져 있어도 제한하지 않는다 |
| `SunOwnA` | `pre(RelayA) and BridgeA <= 6000 and not TightA` | 커넥터 A. 사 온 전기로 이어 갈 수 있음. 직전 주기에 전기가 통했고, 사 온 전기를 보탠 시간(Bridge)이 이번 주기까지 합쳐 10분(6000주기) 이하이며, 옆 차와 나눠야 하는 때(Tight)가 아니다 |
| `SunOwnB` | `pre(RelayB) and BridgeB <= 6000 and not TightB` | 커넥터 B. 사 온 전기로 이어 갈 수 있음. 직전 주기에 전기가 통했고, 사 온 전기를 보탠 시간(Bridge)이 이번 주기까지 합쳐 10분(6000주기) 이하이며, 옆 차와 나눠야 하는 때(Tight)가 아니다 |
| `SunShare` | `Both and SunOnA and SunOnB` | 태양광에서 남는 전기를 둘로 나눌 때. 전류를 둘로 나눌 때(Both)이고 두 커넥터가 모두 태양광으로 제한하는 중이다(SunOn) |
| `SurgeA` | `pre(RelayA) and pre(RelayB) and MeasA > ObeyedA + 10 and LastLoad + MeasA + MeasB > Limit` | 커넥터 A. 넘겨 써서 집 한도를 넘김. 직전 주기에 두 커넥터에 모두 전기가 통했고, 측정 전류가 차가 마지막으로 지킨 전류(Obeyed)보다 1.0A(10 dA) 넘게 많으며, 집의 다른 전류(LastLoad)와 두 커넥터의 측정 전류를 모두 합친 실제 집 전체 전류가 집 한도(Limit)를 넘는다. 모두 이번 주기의 값이고, 한 주기만 그래도 참이다 |
| `SurgeB` | `pre(RelayB) and pre(RelayA) and MeasB > ObeyedB + 10 and LastLoad + MeasB + MeasA > Limit` | 커넥터 B. 넘겨 써서 집 한도를 넘김. 직전 주기에 두 커넥터에 모두 전기가 통했고, 측정 전류가 차가 마지막으로 지킨 전류(Obeyed)보다 1.0A(10 dA) 넘게 많으며, 집의 다른 전류(LastLoad)와 두 커넥터의 측정 전류를 모두 합친 실제 집 전체 전류가 집 한도(Limit)를 넘는다. 모두 이번 주기의 값이고, 한 주기만 그래도 참이다 |
| `TakeA` | `min(LeadBaseA, HeatLimA) if RelayA else min(LeadCapA, TopA)` | 커넥터 A. 우선 쪽일 때 가져가는 전류(dA). 전기가 통하면 LeadBase와 HeatLim 가운데 작은 값이고 이번 주기의 Offer와 같다. 아직 붙을 차례를 기다리는 중이면 LeadCap과 Top 가운데 작은 값이다 |
| `TakeB` | `min(LeadBaseB, HeatLimB) if RelayB else min(LeadCapB, TopB)` | 커넥터 B. 우선 쪽일 때 가져가는 전류(dA). 전기가 통하면 LeadBase와 HeatLim 가운데 작은 값이고 이번 주기의 Offer와 같다. 아직 붙을 차례를 기다리는 중이면 LeadCap과 Top 가운데 작은 값이다 |
| `TapCard` | `1 <= CardId and CardId <= 50 and CardId != pre(CardSeen) and not (BackA or BackB)` | 등록된 카드를 새로 댐. 이번 주기에 등록된 카드(1~50)를 대고 있고 직전 주기에는 그 카드를 대고 있지 않았다. 다만 정전 직전의 것을 이어받는 첫 주기(어느 커넥터든 Back)에 대고 있던 카드는 새로 댄 것이 아니다. 계속 대고 있는 카드는 처음 한 주기만 새로 댄 것이다 |
| `TightA` | `Room < 120 and AbleB and RefillLeftB == 0 and (not SunOnB or pre(RelayB))` | 커넥터 A. 옆 차와 나눠야 함. 집의 여유가 12A(120 dA)보다 적은데 다른 커넥터도 충전할 수 있다(Able). 다만 다른 커넥터에 다 찼던 차의 10분(RefillLeft)이 남아 있거나, 다른 커넥터가 태양광으로 제한하는 중이면서 직전 주기에 전기가 통하지 않았으면 아니다 |
| `TightB` | `Room < 120 and AbleA and RefillLeftA == 0 and (not SunOnA or pre(RelayA))` | 커넥터 B. 옆 차와 나눠야 함. 집의 여유가 12A(120 dA)보다 적은데 다른 커넥터도 충전할 수 있다(Able). 다만 다른 커넥터에 다 찼던 차의 10분(RefillLeft)이 남아 있거나, 다른 커넥터가 태양광으로 제한하는 중이면서 직전 주기에 전기가 통하지 않았으면 아니다 |
| `TopA` | `min(CableA, max(min(CableA, Room) // 2, 60) if HotA and not pre(RelayA) else (320 if not pre(RelayA) else (min(pre(HeatCapA) + 1, 320) if not HotA else (pre(HeatCapA) if pre(HotA) else HalfPrevA))))` | 커넥터 A. 우선 쪽일 때 케이블과 온도가 허락하는 가장 큰 전류(dA). 자기 케이블이 버티는 값과 온도 때문에 정한 한계 가운데 작은 값이다. 온도 한계는 뜨거운 채(Hot) 새로 붙으면(직전 주기에 전기가 통하지 않음) 케이블과 집의 여유 가운데 작은 값의 절반(0.1A 아래는 버림)과 6A(60 dA) 가운데 큰 값, 뜨겁지 않은데 새로 붙으면 320, 뜨겁지 않고 계속 통하면 직전 주기의 HeatCap에 0.1A를 더한 값과 320 가운데 작은 값, 계속 뜨거우면 직전 주기의 HeatCap, 새로 뜨거워졌으면 HalfPrev이다 |
| `TopB` | `min(CableB, max(min(CableB, Room) // 2, 60) if HotB and not pre(RelayB) else (320 if not pre(RelayB) else (min(pre(HeatCapB) + 1, 320) if not HotB else (pre(HeatCapB) if pre(HotB) else HalfPrevB))))` | 커넥터 B. 우선 쪽일 때 케이블과 온도가 허락하는 가장 큰 전류(dA). 자기 케이블이 버티는 값과 온도 때문에 정한 한계 가운데 작은 값이다. 온도 한계는 뜨거운 채(Hot) 새로 붙으면(직전 주기에 전기가 통하지 않음) 케이블과 집의 여유 가운데 작은 값의 절반(0.1A 아래는 버림)과 6A(60 dA) 가운데 큰 값, 뜨겁지 않은데 새로 붙으면 320, 뜨겁지 않고 계속 통하면 직전 주기의 HeatCap에 0.1A를 더한 값과 320 가운데 작은 값, 계속 뜨거우면 직전 주기의 HeatCap, 새로 뜨거워졌으면 HalfPrev이다 |
| `UrgentA` | `(BackA and SavedPrioA and not NeedResetA) if Boot else (PrioTapA or (pre(PrioA) and not PrioTapB and not NeedResetA))` | 커넥터 A. 우선으로 다룸. 전원이 들어온 뒤 첫 주기(Boot)이면, 정전 직전의 것을 이어받고(Back) 그때 우선이 걸려 있었으며(SavedPrio) 사람의 리셋을 기다리지 않으면(NeedReset이 거짓) 우선으로 다룬다. 첫 주기가 아니면 다음과 같다. 이번 주기에 받아들이는 우선 버튼(PrioTap)이거나, 직전 주기에 우선이 걸려 있었고(Prio) 이번 주기에 커넥터 B의 우선 버튼을 받아들이지도 이 커넥터가 사람의 리셋을 기다리지도(NeedReset) 않는다. 걸려 있을 때 버튼을 다시 눌러도 바뀌지 않는다. 두 커넥터의 우선 버튼을 같은 주기에 받아들이면 A만 우선으로 다룬다. 참이면 예약 시간 밖이라도 막지 않고 태양광으로 제한하지 않는다 |
| `UrgentB` | `(BackB and SavedPrioB and not (BackA and SavedPrioA) and not NeedResetB) if Boot else (not PrioTapA and (PrioTapB or (pre(PrioB) and not NeedResetB)))` | 커넥터 B. 우선으로 다룸. 전원이 들어온 뒤 첫 주기(Boot)이면, 정전 직전의 것을 이어받고(Back) 그때 우선이 걸려 있었으며(SavedPrio) 사람의 리셋을 기다리지 않으면(NeedReset이 거짓) 우선으로 다룬다. 다만 커넥터 A도 정전 직전의 것을 이어받았고(BackA) 그때 A에 우선이 걸려 있었으면(SavedPrioA) B는 우선으로 다루지 않는다. 첫 주기가 아니면 다음과 같다. 이번 주기에 커넥터 A의 우선 버튼을 받아들이지 않았고(PrioTapA가 거짓), 다음 둘 가운데 하나이다. 이번 주기에 받아들이는 우선 버튼(PrioTap)이거나, 직전 주기에 우선이 걸려 있었고(Prio) 이 커넥터가 사람의 리셋을 기다리지 않는다(NeedReset이 거짓). 걸려 있을 때 버튼을 다시 눌러도 바뀌지 않는다. 두 커넥터의 우선 버튼을 같은 주기에 받아들이면 A만 우선으로 다룬다. 참이면 예약 시간 밖이라도 막지 않고 태양광으로 제한하지 않는다 |
| `WaitOverA` | `WaitCountA == 601` | 커넥터 A. 기다림 끝. 시작을 받은 뒤 차가 요구하지 않은 채 60초(600주기)가 지났다. 601번째 주기에 차가 처음 요구해도 지난 것으로 본다 |
| `WaitOverB` | `WaitCountB == 601` | 커넥터 B. 기다림 끝. 시작을 받은 뒤 차가 요구하지 않은 채 60초(600주기)가 지났다. 601번째 주기에 차가 처음 요구해도 지난 것으로 본다 |
| `WaitTapA` | `ReleaseA and pre(ResumeA) and not pre(RelayA) and (pre(UpCount) <= 3000 or pre(JoinLeftA) > 0)` | 커넥터 A. 정전 뒤 이어서 하기를 기다리다 주인이 카드를 댐. 카드로 끝냈고(Release), 직전 주기에 정전 뒤 이어서 할 차례(Resume)이면서 전기가 통하지 않았으며, 5분이 직전 주기까지 지나지 않았거나(직전 주기의 UpCount가 3000 이하) 직전 주기에 전기를 붙일 차례를 기다리고 있었다(JoinLeft가 0보다 큼). 이때 댄 카드는 다시 시작하는 데 쓸 수 있다 |
| `WaitTapB` | `ReleaseB and pre(ResumeB) and not pre(RelayB) and (pre(UpCount) <= 3000 or pre(JoinLeftB) > 0)` | 커넥터 B. 정전 뒤 이어서 하기를 기다리다 주인이 카드를 댐. 카드로 끝냈고(Release), 직전 주기에 정전 뒤 이어서 할 차례(Resume)이면서 전기가 통하지 않았으며, 5분이 직전 주기까지 지나지 않았거나(직전 주기의 UpCount가 3000 이하) 직전 주기에 전기를 붙일 차례를 기다리고 있었다(JoinLeft가 0보다 큼). 이때 댄 카드는 다시 시작하는 데 쓸 수 있다 |
| `WithdrawnA` | `pre(RelayA) and CarA == 'NotReady' and not StartPressA` | 커넥터 A. 차가 요구를 거둠. 직전 주기에 전기가 통했는데 이번 주기에 차가 준비 안 됨이고 시작 버튼을 새로 누르지도 않았다 |
| `WithdrawnB` | `pre(RelayB) and CarB == 'NotReady' and not StartPressB` | 커넥터 B. 차가 요구를 거둠. 직전 주기에 전기가 통했는데 이번 주기에 차가 준비 안 됨이고 시작 버튼을 새로 누르지도 않았다 |
| `YieldA` | `YieldMixA or YieldSunA or YieldPrioA` | 커넥터 A. 옆 차 때문에 쉼. 우선이 걸린 옆 차에 비켜 주거나(YieldPrio), 태양광 모드인 옆 차에 비켜 주거나(YieldMix), 둘 다 태양광 모드인데 남는 전기가 두 대에 모자라 이 커넥터가 기다린다(YieldSun) |
| `YieldB` | `YieldMixB or YieldSunB or YieldPrioB` | 커넥터 B. 옆 차 때문에 쉼. 우선이 걸린 옆 차에 비켜 주거나(YieldPrio), 태양광 모드인 옆 차에 비켜 주거나(YieldMix), 둘 다 태양광 모드인데 남는 전기가 두 대에 모자라 이 커넥터가 기다린다(YieldSun) |
| `YieldMixA` | `SunOnB and not SunOnA and not UrgentA and ReadyB and RefillLeftB == 0 and not (Room >= 120 and (pre(RelayA) or not pre(RestingA) or WideCount == 600))` | 커넥터 A. 태양광 모드인 옆 차에 비켜 줌. 다른 커넥터만 태양광으로 제한하는 중이고(SunOn) 충전할 수 있으며(Ready) 이 커넥터를 우선으로 다루지 않는데(Urgent가 거짓), 집의 여유가 12A(120 dA)보다 적거나, 이 커넥터가 쉬던 중이고 12A 이상이 아직 600주기(60초) 이어지지 않았다(WideCount). 다만 다른 커넥터에 다 찼던 차의 10분(RefillLeft)이 남아 있으면 비켜 주지 않는다 |
| `YieldMixB` | `SunOnA and not SunOnB and not UrgentB and ReadyA and RefillLeftA == 0 and not (Room >= 120 and (pre(RelayB) or not pre(RestingB) or WideCount == 600))` | 커넥터 B. 태양광 모드인 옆 차에 비켜 줌. 다른 커넥터만 태양광으로 제한하는 중이고(SunOn) 충전할 수 있으며(Ready) 이 커넥터를 우선으로 다루지 않는데(Urgent가 거짓), 집의 여유가 12A(120 dA)보다 적거나, 이 커넥터가 쉬던 중이고 12A 이상이 아직 600주기(60초) 이어지지 않았다(WideCount). 다만 다른 커넥터에 다 찼던 차의 10분(RefillLeft)이 남아 있으면 비켜 주지 않는다 |
| `YieldPrioA` | `PrioB and ReadyB and RefillLeftB == 0 and not (SpareOkA and (pre(RelayA) or not pre(RestingA) or SpareCount == 100))` | 커넥터 A. 우선이 걸린 옆 차에 비켜 줌. 다른 커넥터에 우선이 걸려 있고(Prio) 그쪽이 충전할 수 있는데(Ready), 이 커넥터가 쓸 만큼 남지 않거나(SpareOk가 거짓), 이 커넥터가 쉬던 중이고 충분히 남는 것이 아직 100주기(10초) 이어지지 않았다(SpareCount). 다만 다른 커넥터에 다 찼던 차의 10분(RefillLeft)이 남아 있으면 비켜 주지 않는다 |
| `YieldPrioB` | `PrioA and ReadyA and RefillLeftA == 0 and not (SpareOkB and (pre(RelayB) or not pre(RestingB) or SpareCount == 100))` | 커넥터 B. 우선이 걸린 옆 차에 비켜 줌. 다른 커넥터에 우선이 걸려 있고(Prio) 그쪽이 충전할 수 있는데(Ready), 이 커넥터가 쓸 만큼 남지 않거나(SpareOk가 거짓), 이 커넥터가 쉬던 중이고 충분히 남는 것이 아직 100주기(10초) 이어지지 않았다(SpareCount). 다만 다른 커넥터에 다 찼던 차의 10분(RefillLeft)이 남아 있으면 비켜 주지 않는다 |
| `YieldSunA` | `SunOnA and SunOnB and ReadyB and not (SolarSpare >= PairNeed and (pre(RelayA) or not pre(RestingA) or PairCount == 600)) and not SunOwnA and pre(RelayB) and (SunOwnB or not pre(RelayA))` | 커넥터 A. 둘 다 태양광 모드라 기다림. 두 커넥터가 모두 태양광으로 제한하는 중이고(SunOn) 다른 커넥터가 충전할 수 있는데(Ready), 남는 전기가 두 대에 모자라거나(PairNeed보다 적음) 이 커넥터가 쉬던 중이고 충분한 것이 아직 600주기(60초) 이어지지 않았으며(PairCount), 이 커넥터는 사 온 전기로 이어 갈 수 없고(SunOwn이 거짓), 직전 주기에 B에 전기가 통했고, B는 사 온 전기로 이어 갈 수 있거나(SunOwn) 직전 주기에 A에 전기가 통하지 않았다. 둘 다 이어 갈 수 없거나 둘 다 새로 붙으려 하면 A가 먼저이다 |
| `YieldSunB` | `SunOnB and SunOnA and ReadyA and not (SolarSpare >= PairNeed and (pre(RelayB) or not pre(RestingB) or PairCount == 600)) and not SunOwnB and (pre(RelayA) or not pre(RelayB))` | 커넥터 B. 둘 다 태양광 모드라 기다림. 두 커넥터가 모두 태양광으로 제한하는 중이고(SunOn) 다른 커넥터가 충전할 수 있는데(Ready), 남는 전기가 두 대에 모자라거나(PairNeed보다 적음) 이 커넥터가 쉬던 중이고 충분한 것이 아직 600주기(60초) 이어지지 않았으며(PairCount), 이 커넥터는 사 온 전기로 이어 갈 수 없고(SunOwn이 거짓), 직전 주기에 A에 전기가 통했거나 B에 전기가 통하지 않았다. 둘 다 이어 갈 수 없거나 둘 다 새로 붙으려 하면 A가 먼저이다 |

## 용어

| 용어 | 뜻 |
|---|---|
| Able | 살펴보는 커넥터의 AbleA 또는 AbleB |
| After | 살펴보는 커넥터의 AfterA 또는 AfterB |
| Armed | 살펴보는 커넥터의 ArmedA 또는 ArmedB |
| Arrive | 살펴보는 커넥터의 ArriveA 또는 ArriveB |
| AutoStart | 살펴보는 커넥터의 AutoStartA 또는 AutoStartB |
| Awaiting | 살펴보는 커넥터의 AwaitingA 또는 AwaitingB |
| Back | 살펴보는 커넥터의 BackA 또는 BackB |
| BackRun | 살펴보는 커넥터의 BackRunA 또는 BackRunB |
| Base | 살펴보는 커넥터의 BaseA 또는 BaseB |
| Began | 살펴보는 커넥터의 BeganA 또는 BeganB |
| Blocked | 살펴보는 커넥터의 BlockedA 또는 BlockedB |
| Bridge | 살펴보는 커넥터의 BridgeA 또는 BridgeB |
| Buying | 살펴보는 커넥터의 BuyingA 또는 BuyingB |
| Cable | 살펴보는 커넥터의 CableA 또는 CableB |
| Can | 살펴보는 커넥터의 CanA 또는 CanB |
| Cancel | 살펴보는 커넥터의 CancelA 또는 CancelB |
| Cap | 살펴보는 커넥터의 CapA 또는 CapB |
| Car | 살펴보는 커넥터의 CarA 또는 CarB |
| CardAge | 살펴보는 커넥터의 CardAgeA 또는 CardAgeB |
| CardDay | 살펴보는 커넥터의 CardDayA 또는 CardDayB |
| CardMin | 살펴보는 커넥터의 CardMinA 또는 CardMinB |
| Charged | 살펴보는 커넥터의 ChargedA 또는 ChargedB |
| Closed | 살펴보는 커넥터의 ClosedA 또는 ClosedB |
| DayOver | 살펴보는 커넥터의 DayOverA 또는 DayOverB |
| Demand | 살펴보는 커넥터의 DemandA 또는 DemandB |
| EndLeft | 살펴보는 커넥터의 EndLeftA 또는 EndLeftB |
| Expired | 살펴보는 커넥터의 ExpiredA 또는 ExpiredB |
| Fault | 살펴보는 커넥터의 FaultA 또는 FaultB |
| FaultCount | 살펴보는 커넥터의 FaultCountA 또는 FaultCountB |
| FaultLeft | 살펴보는 커넥터의 FaultLeftA 또는 FaultLeftB |
| FaultStart | 살펴보는 커넥터의 FaultStartA 또는 FaultStartB |
| Finished | 살펴보는 커넥터의 FinishedA 또는 FinishedB |
| FollowCap | 살펴보는 커넥터의 FollowCapA 또는 FollowCapB |
| GraceLeft | 살펴보는 커넥터의 GraceLeftA 또는 GraceLeftB |
| Grant | 살펴보는 커넥터의 GrantA 또는 GrantB |
| HalfNow | 살펴보는 커넥터의 HalfNowA 또는 HalfNowB |
| HalfPrev | 살펴보는 커넥터의 HalfPrevA 또는 HalfPrevB |
| Hazard | 살펴보는 커넥터의 HazardA 또는 HazardB |
| HeatCap | 살펴보는 커넥터의 HeatCapA 또는 HeatCapB |
| HeatLim | 살펴보는 커넥터의 HeatLimA 또는 HeatLimB |
| Hold | 살펴보는 커넥터의 HoldA 또는 HoldB |
| Hot | 살펴보는 커넥터의 HotA 또는 HotB |
| JoinLeft | 살펴보는 커넥터의 JoinLeftA 또는 JoinLeftB |
| Kept | 살펴보는 커넥터의 KeptA 또는 KeptB |
| Lamp | 살펴보는 커넥터의 LampA 또는 LampB |
| LatchMiss | 살펴보는 커넥터의 LatchMissA 또는 LatchMissB |
| Lead | 살펴보는 커넥터의 LeadA 또는 LeadB |
| LeadBase | 살펴보는 커넥터의 LeadBaseA 또는 LeadBaseB |
| LeadCap | 살펴보는 커넥터의 LeadCapA 또는 LeadCapB |
| Leak | 살펴보는 커넥터의 LeakA 또는 LeakB |
| Lock | 살펴보는 커넥터의 LockA 또는 LockB |
| LongRest | 살펴보는 커넥터의 LongRestA 또는 LongRestB |
| Meas | 살펴보는 커넥터의 MeasA 또는 MeasB |
| NeedReset | 살펴보는 커넥터의 NeedResetA 또는 NeedResetB |
| NeedTap | 살펴보는 커넥터의 NeedTapA 또는 NeedTapB |
| Obeyed | 살펴보는 커넥터의 ObeyedA 또는 ObeyedB |
| Offer | 살펴보는 커넥터의 OfferA 또는 OfferB |
| OutIn | 살펴보는 커넥터의 OutInA 또는 OutInB |
| OutRem | 살펴보는 커넥터의 OutRemA 또는 OutRemB |
| OverCount | 살펴보는 커넥터의 OverCountA 또는 OverCountB |
| OverTrip | 살펴보는 커넥터의 OverTripA 또는 OverTripB |
| OwnerHere | 살펴보는 커넥터의 OwnerHereA 또는 OwnerHereB |
| OwnerStop | 살펴보는 커넥터의 OwnerStopA 또는 OwnerStopB |
| PickUp | 살펴보는 커넥터의 PickUpA 또는 PickUpB |
| PrevRestAge | 살펴보는 커넥터의 PrevRestAgeA 또는 PrevRestAgeB |
| Prio | 살펴보는 커넥터의 PrioA 또는 PrioB |
| PrioBtn | 살펴보는 커넥터의 PrioBtnA 또는 PrioBtnB |
| PrioSeen | 살펴보는 커넥터의 PrioSeenA 또는 PrioSeenB |
| PrioStart | 살펴보는 커넥터의 PrioStartA 또는 PrioStartB |
| PrioTap | 살펴보는 커넥터의 PrioTapA 또는 PrioTapB |
| Queued | 살펴보는 커넥터의 QueuedA 또는 QueuedB |
| Ready | 살펴보는 커넥터의 ReadyA 또는 ReadyB |
| RefillLeft | 살펴보는 커넥터의 RefillLeftA 또는 RefillLeftB |
| Relay | 살펴보는 커넥터의 RelayA 또는 RelayB |
| Release | 살펴보는 커넥터의 ReleaseA 또는 ReleaseB |
| Request | 살펴보는 커넥터의 RequestA 또는 RequestB |
| Reserved | 살펴보는 커넥터의 ReservedA 또는 ReservedB |
| ResetBack | 살펴보는 커넥터의 ResetBackA 또는 ResetBackB |
| ResetOk | 살펴보는 커넥터의 ResetOkA 또는 ResetOkB |
| RestAge | 살펴보는 커넥터의 RestAgeA 또는 RestAgeB |
| RestDone | 살펴보는 커넥터의 RestDoneA 또는 RestDoneB |
| RestStart | 살펴보는 커넥터의 RestStartA 또는 RestStartB |
| Resting | 살펴보는 커넥터의 RestingA 또는 RestingB |
| Resume | 살펴보는 커넥터의 ResumeA 또는 ResumeB |
| Rise | 살펴보는 커넥터의 RiseA 또는 RiseB |
| SameCar | 살펴보는 커넥터의 SameCarA 또는 SameCarB |
| SavedFault | 살펴보는 커넥터의 SavedFaultA 또는 SavedFaultB |
| SavedLamp | 살펴보는 커넥터의 SavedLampA 또는 SavedLampB |
| SavedNeedReset | 살펴보는 커넥터의 SavedNeedResetA 또는 SavedNeedResetB |
| SavedPrio | 살펴보는 커넥터의 SavedPrioA 또는 SavedPrioB |
| SavedUser | 살펴보는 커넥터의 SavedUserA 또는 SavedUserB |
| SchedEnd | 살펴보는 커넥터의 SchedEndA 또는 SchedEndB |
| SchedOff | 살펴보는 커넥터의 SchedOffA 또는 SchedOffB |
| SchedOn | 살펴보는 커넥터의 SchedOnA 또는 SchedOnB |
| SchedStart | 살펴보는 커넥터의 SchedStartA 또는 SchedStartB |
| Served | 살펴보는 커넥터의 ServedA 또는 ServedB |
| ShortStart | 살펴보는 커넥터의 ShortStartA 또는 ShortStartB |
| Shut | 살펴보는 커넥터의 ShutA 또는 ShutB |
| Skip | 살펴보는 커넥터의 SkipA 또는 SkipB |
| SolarOn | 살펴보는 커넥터의 SolarOnA 또는 SolarOnB |
| SpareOk | 살펴보는 커넥터의 SpareOkA 또는 SpareOkB |
| StartBtn | 살펴보는 커넥터의 StartBtnA 또는 StartBtnB |
| StartPress | 살펴보는 커넥터의 StartPressA 또는 StartPressB |
| StartSeen | 살펴보는 커넥터의 StartSeenA 또는 StartSeenB |
| StopBtn | 살펴보는 커넥터의 StopBtnA 또는 StopBtnB |
| StopOk | 살펴보는 커넥터의 StopOkA 또는 StopOkB |
| SunLimit | 살펴보는 커넥터의 SunLimitA 또는 SunLimitB |
| SunOk | 살펴보는 커넥터의 SunOkA 또는 SunOkB |
| SunOn | 살펴보는 커넥터의 SunOnA 또는 SunOnB |
| SunOwn | 살펴보는 커넥터의 SunOwnA 또는 SunOwnB |
| Surge | 살펴보는 커넥터의 SurgeA 또는 SurgeB |
| Take | 살펴보는 커넥터의 TakeA 또는 TakeB |
| Temp | 살펴보는 커넥터의 TempA 또는 TempB |
| Tight | 살펴보는 커넥터의 TightA 또는 TightB |
| Top | 살펴보는 커넥터의 TopA 또는 TopB |
| Urgent | 살펴보는 커넥터의 UrgentA 또는 UrgentB |
| User | 살펴보는 커넥터의 UserA 또는 UserB |
| WaitCount | 살펴보는 커넥터의 WaitCountA 또는 WaitCountB |
| WaitOver | 살펴보는 커넥터의 WaitOverA 또는 WaitOverB |
| WaitTap | 살펴보는 커넥터의 WaitTapA 또는 WaitTapB |
| WasFull | 살펴보는 커넥터의 WasFullA 또는 WasFullB |
| Window | 살펴보는 커넥터의 WindowA 또는 WindowB |
| Withdrawn | 살펴보는 커넥터의 WithdrawnA 또는 WithdrawnB |
| Yield | 살펴보는 커넥터의 YieldA 또는 YieldB |
| YieldMix | 살펴보는 커넥터의 YieldMixA 또는 YieldMixB |
| YieldPrio | 살펴보는 커넥터의 YieldPrioA 또는 YieldPrioB |
| YieldSun | 살펴보는 커넥터의 YieldSunA 또는 YieldSunB |
| 계산 순서 | 한 주기 안에서 이번 주기의 값을 서로 쓰므로 다음 순서로 구한다. 여기 적지 않은 이름은 처음 쓰이는 곳 바로 앞에서 정의대로 구한다. (0) UpCount, Boot, OutClock, GapNow, 그다음 두 커넥터 모두 Back, BackRun, ResetBack, OutIn, OutRem, GraceLeft. (1) Limit, HomeOk, LastLoad, BadCount, Room, RoomOk, RoomCount, WideCount, SunCount, PairNeed, PairCount, 그다음 두 커넥터 모두 Hazard, FaultStart, ResetOk, FaultCount, NeedReset, FaultLeft, Fault, Hot. (2) TapCard, 두 커넥터 모두 OwnerHere, Release, Grant, StopOk, OwnerStop, WaitTap, CardAge, CardDay, CardMin, StartPress, Cancel, PrioTap, 그다음 두 커넥터 모두 Urgent(두 커넥터의 PrioTap을 함께 쓴다), Window, Closed, Shut, SunOn, DayOver, Charged, Obeyed, OverCount, OverTrip, Withdrawn, LatchMiss, Skip, WaitCount, Expired, Kept, Arrive, 그다음 SharedCard, ChooseA, ChooseB, 그다음 두 커넥터 모두 User(두 커넥터의 Kept를 함께 쓴다), 그다음 두 커넥터 모두 Armed, 그다음 두 커넥터 모두 AutoStart, SchedOff, PrioStart, Blocked, Request, Prio, NeedTap, Finished, WasFull, 그다음 두 커넥터 모두 RefillLeft(두 커넥터의 Request를 함께 쓴다), SameCar, Resume, Hold. (3) 두 커넥터 모두 Demand, 그다음 Pair, 두 커넥터 모두 RestDone, Able, 그다음 두 커넥터 모두 Tight(다른 커넥터의 Able을 쓴다), Buying, Bridge, SunOwn, SunOk, Ready, 그다음 두 커넥터 모두 HalfPrev, Top, SpareOk, 그다음 SpareCount, 그다음 두 커넥터 모두 YieldMix, YieldSun, YieldPrio, Yield, Can(두 커넥터의 Ready와 SunOwn을 함께 쓴다). (4) 두 커넥터 모두 EndLeft, 그다음 FirstB, 그다음 두 커넥터 모두 After, 그다음 두 커넥터 모두 JoinLeft, Relay, Lock, Began, Served, 그다음 GapLeft. (5) Both, SunShare, 두 커넥터 모두 SunLimit, Rise, 그다음 두 커넥터 모두 Lead, LeadCap, LeadBase, HeatLim, Take, 그다음 두 커넥터 모두 FollowCap, Cap, 그다음 두 커넥터 모두 Base, HalfNow, HeatCap, Offer. (6) 두 커넥터 모두 Resting, LongRest, PrevRestAge, RestAge, Lamp. (7) 마지막에 StartSeen, PrioSeen, Awaiting, CardMsg, CardSeen, ResetSeen. pre( )가 붙은 것과 '직전 주기의'라고 적은 것은 모두 앞 호출이 끝났을 때의 값이므로, 새 값을 구하는 동안 덮어쓰지 않는다 |
| 주기 | ctrl_step이 한 번 불리는 것. 100ms마다 한 번이다. 모든 요구사항은 이번 주기의 입력으로 같은 주기의 출력을 정한다. '직전 주기'의 값은 바로 앞 호출이 끝났을 때의 값이고, 첫 호출에서는 ctrl_init이 정한 처음 값이다 |
| 처음 값 | ctrl_init이 정하는 값. 커넥터마다 Request=거짓, Finished=거짓, StartSeen=참, Resting=거짓, JoinLeft=0, Window=거짓, Skip=거짓, Charged=거짓, Obeyed=0, WasFull=거짓, RefillLeft=0, Lock=거짓(0), User=0, CardAge=6001, Awaiting=거짓, Armed=거짓, Fault=NoFault(0), NeedReset=거짓(0), FaultLeft=0, FaultCount=0, Hot=거짓, Base=0, HeatCap=320, Bridge=0, CardDay=864001, CardMin=1440, PrioSeen=참, Prio=거짓, Served=거짓, NeedTap=거짓, Began=거짓, Resume=거짓, SameCar=거짓, GraceLeft=0, OverCount=0, WaitCount=0, RestAge=36001, PrevRestAge=36001, LongRest=거짓, Relay=거짓(0), Offer=0, Lamp=Off(0)이고, 함께 쓰는 RoomCount=0, WideCount=0, SpareCount=0, UpCount=0, GapLeft=0, SunCount=0, PairCount=0, LastLoad=0, BadCount=601, Limit=200, CardSeen=0, CardMsg=Quiet(0), ResetSeen=참이다. CardMin이 견주는 직전 주기의 Clock은 카드를 대기 전에는 결과에 쓰이지 않으므로 어떤 값으로 시작해도 된다. 전원이 다시 들어올 때도 언제나 이 값에서 시작하고, 정전 직전의 기록(saved_로 시작하는 입력)은 첫 ctrl_step에서 한 번만 읽어 이어받는다(Back, ResetBack) |
| 커넥터 이름 규칙 | 이름 끝의 A와 B는 커넥터이다(CarA는 입력 car_a, CarB는 car_b). 두 커넥터의 규칙은 똑같다. 다만 둘이 같은 주기에 붙을 수 있게 되면 B만 늦춰 붙일 수 있다(CHG-039). 다만 정전 뒤 두 대가 이어서 할 때는 우선과 예약 끝 시각으로 먼저인 쪽을 정하고(FirstB), 가릴 수 없을 때만 A가 먼저이다, 둘 다 태양광 모드인데 남는 전기가 한 대 몫뿐이면 A가 먼저이다(YieldSun). 두 우선 버튼을 같은 주기에 받아들이면 A에만 걸린다(Urgent). 문장에서 A, B를 뗀 이름(Car, Relay 등)은 살펴보는 한 커넥터의 것이고, 문장마다 커넥터 A에 한 번, B에 한 번 적용한다. '다른 커넥터의'가 붙으면 나머지 한 커넥터의 것이다. Clock, CardId, CardSeen, CardMsg, TapCard, SharedCard, ChooseA, ChooseB, HomeLimit, HomeLoad, Limit, LastLoad, BadCount, HomeOk, Room, RoomOk, RoomCount, Both, ResetBtn, ResetSeen, SolarSpare, SunCount, PairCount, WideCount, SpareCount, PairNeed, Pair, SunShare, SavedOk, OutageMin, UpCount, GapLeft, GapNow, Boot, OutClock은 두 커넥터가 함께 쓰는 하나이다 |
| 합격 기준 읽는 법 | 합격 기준의 _a는 _b로 바꾸어도 똑같이 합격해야 한다. 다만 두 커넥터가 같은 호출에서 함께 붙을 수 있게 되는 시험은 바꾸지 않는다(B만 늦춰 붙일 수 있다, CHG-039). 따로 적지 않으면 다른 커넥터는 차 없음(0)이고 버튼은 0(reset_btn, prio_btn_a, prio_btn_b 포함)이고 어느 커넥터에도 우선이 걸려 있지 않으며, 두 커넥터에 누설이 없고(leak_a와 leak_b가 0) 온도는 25.0도(temp_a_dc와 temp_b_dc가 250)이며, 전원을 켠 뒤 고장 난 적이 없고, 두 커넥터의 예약과 태양광 모드는 꺼져 있고(sched_on_a, sched_on_b, solar_on_a, solar_on_b가 0), 집 한도는 100(10.0A) 이상이다. 카드도 따로 적지 않으면 이렇게 둔다: 차를 꽂은 뒤 시험을 시작하기 전에, 커넥터 A에는 카드 1, B에는 카드 2를 한 번씩 대었다 떼어(card_id를 그 번호로 했다가 0으로) 인증해 두었고(A의 차만 꽂은 채 1을 대고, 그다음 B의 차를 꽂고 2를 댄다), 그 뒤로 card_id는 0이다. '새로 꽂으면'이나 '차를 뺐다 다시 꽂으면'에는 꽂은 뒤 그 카드를 다시 대는 것이 들어 있다. 시험 중 인증이 풀리면 시작 버튼을 누르기 전에 다시 댄다. 예약을 켜 둔 시험에서 예약 시간 밖에 준비했으면 따로 적지 않는 한 그때 시작 버튼까지 눌러 걸어 둔다(카드만 대면 10분 뒤 지워진다). '카드 1을 대면'은 card_id가 0에서 1이 되는 것이다. '카드 1을 댄 채'는 시작 버튼을 누르기 전부터 card_id를 1로 계속 두는 것이고, 이때는 새로 댄 것이 아니므로 충전이 끝나지 않는다. _a를 _b로 바꾸어 시험할 때는 카드 1과 카드 2도 서로 바꾼다. '우선 버튼을 누르면'은 그 커넥터의 prio_btn이 0에서 1이 되는 것이다. clock_min은 따로 적지 않으면 실제 시간대로 1분에 1씩 간다. '집의 여유'는 집 한도에서 집의 다른 전류를 뺀 값이다. 정전 직전의 기록은 따로 적지 않으면 없다(saved_ok가 0). 정전 시험에서 saved_로 시작하는 입력은 적은 것 말고는 0이고, 전원을 켤 때(ctrl_init 뒤 첫 호출)부터 계속 같은 값이며, 이때는 카드를 미리 대어 두지 않는다. 첫 호출을 0번째로 보고 'N번째 뒤 호출'을 센다. 태양광 시험에서 '남는 전기'는 solar_spare_da이고, 따로 적지 않으면 시작 버튼을 누르기 60초 전부터 처음 적은 값으로 이어져 있었다 |

<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# 신호 사전

계약에 쓰이는 이름은 모두 여기서 한 번만 정의합니다.

값은 한 단계(레지스터 접근 하나, 명령 하나의 처리, 리셋 같은 사건 하나)가 끝났을 때의 값이고 `pre(x)`는 직전 단계의 값입니다. '대상 …'이나 '살펴보는 …'은 임의로 고른 하나를 뜻하며 단계가 지나도 같은 것을 가리킵니다. 그래서 그렇게 쓴 계약은 모든 대상에서 성립합니다.

## 소유자: input

| 이름 | 형 | 설명 | 출처 |
|---|---|---|---|
| `CableA` | 60..320 dA | 커넥터 A: 꽂힌 케이블이 버티는 전류, 0.1A 단위. 인터페이스가 60~320을 보장하므로 6A보다 약한 케이블은 없다고 본다. 입력 `cable_a_da` |  |
| `CableB` | 60..320 dA | 커넥터 B: 꽂힌 케이블이 버티는 전류, 0.1A 단위. 인터페이스가 60~320을 보장하므로 6A보다 약한 케이블은 없다고 본다. 입력 `cable_b_da` |  |
| `CarA` | CarState | 커넥터 A: 커넥터에 꽂힌 차의 상태. 입력 `car_a` |  |
| `CarB` | CarState | 커넥터 B: 커넥터에 꽂힌 차의 상태. 입력 `car_b` |  |
| `CardId` | 0..99 | 카드 리더에 지금 대고 있는 카드의 번호. 0은 없음, 1~50은 등록된 카드, 나머지는 등록되지 않은 카드이다(인터페이스에서는 99만 들어온다). 리더는 두 커넥터에 하나이다. 입력 `card_id` (행동) |  |
| `Clock` | 0..1439 minute | 현재 시각, 자정부터 지난 분. 하루가 지나면 0으로 돌아간다. 입력 `clock_min` |  |
| `HomeLimit` | 0..1000 dA | 집 전체(다른 전기 제품과 두 커넥터를 합친 것)에 허용된 전류 한도의 입력값, 0.1A 단위. 100(10.0A)보다 작으면 잘못된 값으로 보므로, 계산에는 `Limit`을 쓴다. 입력 `home_limit_da` |  |
| `HomeLoad` | -2147483648..2147483647 dA | 충전기(두 커넥터 모두)를 뺀 집 안의 다른 전기 제품이 쓰는 전류의 합, 0.1A 단위. 0~1000이면 정상이고, 벗어난 값은 센서가 이상하다는 뜻이다. 아주 크거나 작은 값도 들어올 수 있으므로 범위를 먼저 확인한 뒤 계산에 쓴다. 입력 `home_load_da` |  |
| `LeakA` | bool | 커넥터 A: 누설 전류가 감지됨. 입력 `leak_a`가 1이면 참 |  |
| `LeakB` | bool | 커넥터 B: 누설 전류가 감지됨. 입력 `leak_b`가 1이면 참 |  |
| `MeasA` | 0..400 dA | 커넥터 A: 차가 실제로 쓰고 있는 전류의 측정값, 0.1A 단위. 입력 `meas_a_da` |  |
| `MeasB` | 0..400 dA | 커넥터 B: 차가 실제로 쓰고 있는 전류의 측정값, 0.1A 단위. 입력 `meas_b_da` |  |
| `OutageMin` | 0..10000 minute | 전기가 끊겨 있던 시간, 분. 입력 `outage_min` |  |
| `PrioBtnA` | bool | 커넥터 A: 우선 충전 버튼을 누르고 있음. 입력 `prio_btn_a`가 1이면 참 (행동) |  |
| `PrioBtnB` | bool | 커넥터 B: 우선 충전 버튼을 누르고 있음. 입력 `prio_btn_b`가 1이면 참 (행동) |  |
| `ResetBtn` | bool | 고장 리셋 버튼을 누르고 있음. 충전기에 하나이다. 입력 `reset_btn`이 1이면 참 (행동) |  |
| `SavedFaultA` | FaultKind | 커넥터 A: 정전 직전의 `FaultA`. 입력 `saved_fault_a` |  |
| `SavedFaultB` | FaultKind | 커넥터 B: 정전 직전의 `FaultB`. 입력 `saved_fault_b` |  |
| `SavedLampA` | LampState | 커넥터 A: 정전 직전의 `LampA`. 입력 `saved_lamp_a` |  |
| `SavedLampB` | LampState | 커넥터 B: 정전 직전의 `LampB`. 입력 `saved_lamp_b` |  |
| `SavedNeedResetA` | bool | 커넥터 A: 정전 직전의 `NeedResetA`. 입력 `saved_need_reset_a`가 1이면 참 |  |
| `SavedNeedResetB` | bool | 커넥터 B: 정전 직전의 `NeedResetB`. 입력 `saved_need_reset_b`가 1이면 참 |  |
| `SavedOk` | bool | 정전 직전의 기록이 있음. 거짓이면 처음 켰거나 기록이 깨진 것이다. 입력 `saved_ok`가 1이면 참. 이름이 `Saved`로 시작하는 값과 `OutageMin`은 이것이 참일 때만 뜻이 있고, 제어기는 첫 주기에만 읽어 쓴다 |  |
| `SavedPrioA` | bool | 커넥터 A: 정전 직전의 `PrioA`. 입력 `saved_prio_a`가 1이면 참 |  |
| `SavedPrioB` | bool | 커넥터 B: 정전 직전의 `PrioB`. 입력 `saved_prio_b`가 1이면 참 |  |
| `SavedUserA` | 0..50 | 커넥터 A: 정전 직전의 `UserA`. 입력 `saved_user_a` |  |
| `SavedUserB` | 0..50 | 커넥터 B: 정전 직전의 `UserB`. 입력 `saved_user_b` |  |
| `SchedEndA` | 0..1439 minute | 커넥터 A: 예약 끝 시각, 자정부터 지난 분. 시작 시각보다 작으면 다음 날의 시각이다. 입력 `sched_end_a_min` |  |
| `SchedEndB` | 0..1439 minute | 커넥터 B: 예약 끝 시각, 자정부터 지난 분. 시작 시각보다 작으면 다음 날의 시각이다. 입력 `sched_end_b_min` |  |
| `SchedOnA` | bool | 커넥터 A: 예약 설정이 켜짐. 입력 `sched_on_a`가 1이면 참 |  |
| `SchedOnB` | bool | 커넥터 B: 예약 설정이 켜짐. 입력 `sched_on_b`가 1이면 참 |  |
| `SchedStartA` | 0..1439 minute | 커넥터 A: 예약 시작 시각, 자정부터 지난 분. 입력 `sched_start_a_min` |  |
| `SchedStartB` | 0..1439 minute | 커넥터 B: 예약 시작 시각, 자정부터 지난 분. 입력 `sched_start_b_min` |  |
| `SolarOnA` | bool | 커넥터 A: 태양광 모드 설정이 켜짐. 예약 시간 안이거나 우선이 걸려 있으면 켜져 있어도 태양광에 맞추지 않으므로 계산에는 `SunModeA`를 쓴다. 입력 `solar_on_a`가 1이면 참 |  |
| `SolarOnB` | bool | 커넥터 B: 태양광 모드 설정이 켜짐. 예약 시간 안이거나 우선이 걸려 있으면 켜져 있어도 태양광에 맞추지 않으므로 계산에는 `SunModeB`를 쓴다. 입력 `solar_on_b`가 1이면 참 |  |
| `SolarSpare` | 0..500 dA | 태양광 발전에서 집 안의 다른 전기 제품이 쓰고 남은 전류, 0.1A 단위. 두 차에 주는 전류는 빼지 않은 값이다. 입력 `solar_spare_da` |  |
| `StartBtnA` | bool | 커넥터 A: 시작 버튼을 누르고 있음. 입력 `start_btn_a`가 1이면 참 (행동) |  |
| `StartBtnB` | bool | 커넥터 B: 시작 버튼을 누르고 있음. 입력 `start_btn_b`가 1이면 참 (행동) |  |
| `StopBtnA` | bool | 커넥터 A: 정지 버튼을 누르고 있음. 잠긴 커넥터에서는 듣지 않으므로 계산에는 `StopOnA`를 쓴다. 입력 `stop_btn_a`가 1이면 참 (행동) |  |
| `StopBtnB` | bool | 커넥터 B: 정지 버튼을 누르고 있음. 잠긴 커넥터에서는 듣지 않으므로 계산에는 `StopOnB`를 쓴다. 입력 `stop_btn_b`가 1이면 참 (행동) |  |
| `TempA` | -400..1500 dC | 커넥터 A: 커넥터의 온도, 0.1도 단위. 900이 90.0도이다. 입력 `temp_a_dc` |  |
| `TempB` | -400..1500 dC | 커넥터 B: 커넥터의 온도, 0.1도 단위. 900이 90.0도이다. 입력 `temp_b_dc` |  |

## 소유자: charger

| 이름 | 형 | 설명 | 출처 | 언급이 없을 때 |
|---|---|---|---|---|
| `AuthAgeA` | 0..1440 minute | 커넥터 A: `SunOnlyA`가 참인 동안, 인증된 카드를 댄 뒤 시계(`Clock`)로 흐른 시간. 1440(24시간)에서 멈춘다. `SunOnlyA`가 거짓이면 0이다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `AuthAgeB` | 0..1440 minute | 커넥터 B: `SunOnlyB`가 참인 동안, 인증된 카드를 댄 뒤 시계(`Clock`)로 흐른 시간. 1440(24시간)에서 멈춘다. `SunOnlyB`가 거짓이면 0이다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `BackA` | bool | 커넥터 A: 정전 직전에 충전하거나 기다리던 차가 전기가 돌아온 뒤 아직 한 번도 다시 충전하지 못하고 기다리는 중. 릴레이가 붙거나 기다림이 끝나면 거짓이 되고 다시 참이 되지 않는다. 내부 값. |  | 없음 (항상 결정됨을 증명) |
| `BackAge` | -100..600000 ms | 전원이 들어온 뒤 흐른 시간. 첫 주기에 0이고 주기마다 100ms씩 늘어 600000(10분)에서 멈춘다. 처음 값 -100은 아직 한 주기도 돌지 않았다는 뜻이다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `BackB` | bool | 커넥터 B: 정전 직전에 충전하거나 기다리던 차가 전기가 돌아온 뒤 아직 한 번도 다시 충전하지 못하고 기다리는 중. 릴레이가 붙거나 기다림이 끝나면 거짓이 되고 다시 참이 되지 않는다. 내부 값. |  | 없음 (항상 결정됨을 증명) |
| `BadTime` | 0..60100 ms | 마지막 정상값을 읽은 뒤 흐른 시간. 60100에서 멈춘다. 처음 값 60100은 켜진 뒤 정상값이 한 번도 없었다는 뜻이기도 하다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `BeenFullA` | bool | 커넥터 A: 지금 꽂힌 차가 다 찬 적이 있고 그 뒤로 전기가 통한 적이 없음. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `BeenFullB` | bool | 커넥터 B: 지금 꽂힌 차가 다 찬 적이 있고 그 뒤로 전기가 통한 적이 없음. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `BeenOnA` | bool | 커넥터 A: 지금 이어지는 충전에서 전기가 한 번이라도 통했음. 쉬거나 차례를 기다리는 동안 참이면 충전하다가 쉰 것이고, 거짓이면 아직 충전하지 못하고 기다리는 것이다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `BeenOnB` | bool | 커넥터 B: 지금 이어지는 충전에서 전기가 한 번이라도 통했음. 쉬거나 차례를 기다리는 동안 참이면 충전하다가 쉰 것이고, 거짓이면 아직 충전하지 못하고 기다리는 것이다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `CardAge` | 0..600000 ms | `CardWait`의 카드를 댄 뒤 흐른 시간. 댄 주기에 0이고 주기마다 100ms씩 는다. 카드가 없으면 0이다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `CardClock` | 0..1439 minute | `CardWait`의 카드를 댄 주기에 읽은 시각(`Clock`). 24시간을 시계로 재려고 기억한다. 기억할 카드가 없으면 0이다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `CardHeld` | 0..99 | 가장 최근에 읽은 카드의 번호. 대고 있는 동안 그 카드이고, 뗀 뒤에도 1초 동안 남아 같은 카드가 다시 읽히면 계속 댄 것으로 보게 한다. 0은 없음. 처음 값이 0이므로 전원이 들어올 때 이미 대고 있던 카드는 새로 댄 것이다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `CardMsg` | CardMsgState | 카드 리더의 안내. 출력 `card_msg` |  | 없음 (항상 결정됨을 증명) |
| `CardOff` | 0..1000 ms | 카드를 뗀 뒤 `CardHeld`를 아직 기억하는 동안 흐른 시간. 뗀 것이 처음 읽힌 주기에 100ms이다. 대고 있거나 기억할 카드가 없으면 0이다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `CardWait` | 0..50 | 대었으나 아직 어느 커넥터의 것도 아닌 등록된 카드의 번호. 0은 없음. 두 커넥터에 하나뿐이다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `ClearTimeA` | 0..60000 ms | 커넥터 A: 고장을 표시하는 동안 고장의 원인(`CauseA`)이 끊이지 않고 없었던 시간. 원인이 없는 것으로 읽힌 주기 하나를 100ms로 세고 60000에서 멈춘다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `ClearTimeB` | 0..60000 ms | 커넥터 B: 고장을 표시하는 동안 고장의 원인(`CauseB`)이 끊이지 않고 없었던 시간. 원인이 없는 것으로 읽힌 주기 하나를 100ms로 세고 60000에서 멈춘다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `ClockHeld` | 0..1439 minute | 이번 주기에 읽은 `Clock`을 다음 주기에 견주려고 기억한 내부 값. 시작 시각이 막 되었는지 가리는 데 쓴다 |  | 없음 (항상 결정됨을 증명) |
| `EvenTime` | 0..1100 ms | 한쪽에만 우선이 걸린 상태(`PrioOne`)가 끝난 뒤 흐른 시간. 그 상태인 동안 0이고, 끝난 주기에 100이며 1100에서 멈춘다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `ExtraA` | 0..1439 minute | 커넥터 A: 정전 때 예약 시간 안에서 충전하고 있던 차가 이어서 충전해도 되는 남은 시간(분). 정전된 때 남아 있던 예약 시간에서 시작해 시계를 따라 준다. 그 충전이 끝나거나 예약이 꺼지거나 예약 시각을 고치면 0이 된다. 내부 값. |  | 없음 (항상 결정됨을 증명) |
| `ExtraB` | 0..1439 minute | 커넥터 B: 정전 때 예약 시간 안에서 충전하고 있던 차가 이어서 충전해도 되는 남은 시간(분). 정전된 때 남아 있던 예약 시간에서 시작해 시계를 따라 준다. 그 충전이 끝나거나 예약이 꺼지거나 예약 시각을 고치면 0이 된다. 내부 값. |  | 없음 (항상 결정됨을 증명) |
| `FaultA` | FaultKind | 커넥터 A: 고장 표시. 출력 `fault_a` |  | 없음 (항상 결정됨을 증명) |
| `FaultB` | FaultKind | 커넥터 B: 고장 표시. 출력 `fault_b` |  | 없음 (항상 결정됨을 증명) |
| `FaultCountA` | 0..3 | 커넥터 A: 지금 꽂힌 차를 꽂은 때부터 고장이 새로 난 횟수. 3에서 멈춘다. 차를 뽑거나 리셋 버튼으로 풀리면 0이 된다. 다만 리셋을 기다리는 동안에는 차를 뽑아도 그대로이다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `FaultCountB` | 0..3 | 커넥터 B: 지금 꽂힌 차를 꽂은 때부터 고장이 새로 난 횟수. 3에서 멈춘다. 차를 뽑거나 리셋 버튼으로 풀리면 0이 된다. 다만 리셋을 기다리는 동안에는 차를 뽑아도 그대로이다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `GapLeft` | 0..60000 ms | 정전 뒤 이어서 충전하는 한 커넥터의 릴레이가 붙은 뒤, 다른 커넥터가 정전 뒤 처음 이어서 붙으려면 남은 시간. 붙은 주기에 60000이고 주기마다 100ms씩 줄어 0에서 멈춘다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `GoOkA` | bool | 커넥터 A: 충전해도 되는 형편임. `RoomOk`가 참이고 이번 주기에 이 커넥터에 고장 표시가 없고, 태양광 때문에 기다려야 하는 것도(`SunOkA`가 참) 태양광에 맞추는 상대 커넥터에 양보해야 하는 것도(`YieldA`가 거짓) 우선이 걸린 상대 커넥터에 양보해야 하는 것도(`GiveA`가 거짓) 정전에서 돌아온 뒤 5분을 기다려야 하는 것도(`BackHoldA`가 거짓) 아니다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `GoOkB` | bool | 커넥터 B: 충전해도 되는 형편임. `RoomOk`가 참이고 이번 주기에 이 커넥터에 고장 표시가 없고, 태양광 때문에 기다려야 하는 것도(`SunOkB`가 참) 태양광에 맞추는 상대 커넥터에 양보해야 하는 것도(`YieldB`가 거짓) 우선이 걸린 상대 커넥터에 양보해야 하는 것도(`GiveB`가 거짓) 정전에서 돌아온 뒤 5분을 기다려야 하는 것도(`BackHoldB`가 거짓) 아니다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `HeatLowA` | bool | 커넥터 A: 뜨거워서, 또는 식은 뒤 아직 다 되돌리지 못해서 `LevelA`보다 적게 허용하고 있음. 한쪽에만 우선이 걸려 나누는 동안에는(`LevelA`에 온도 상한이 이미 들어 있으므로) 뜨거워서 `HotCapA`만큼만 받는 것도 말한다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `HeatLowB` | bool | 커넥터 B: 뜨거워서, 또는 식은 뒤 아직 다 되돌리지 못해서 `LevelB`보다 적게 허용하고 있음. 한쪽에만 우선이 걸려 나누는 동안에는(`LevelB`에 온도 상한이 이미 들어 있으므로) 뜨거워서 `HotCapB`만큼만 받는 것도 말한다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `HoldLiveA` | bool | 커넥터 A: 지금 누르고 있는 시작을 정지를 떼는 순간 시작 요청으로 쓸 수 있음. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `HoldLiveB` | bool | 커넥터 B: 지금 누르고 있는 시작을 정지를 떼는 순간 시작 요청으로 쓸 수 있음. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `HotA` | bool | 커넥터 A: 뜨거워서 허용 전류를 낮춰야 함. 온도가 80.0도를 넘으면 참이 되고 75.0도보다 낮아지면 거짓이 된다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `HotB` | bool | 커넥터 B: 뜨거워서 허용 전류를 낮춰야 함. 온도가 80.0도를 넘으면 참이 되고 75.0도보다 낮아지면 거짓이 된다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `HotCapA` | 60..320 dA | 커넥터 A: 뜨거운 동안(`HotA`가 참) 허용 전류의 상한. 뜨거워진 때 주던 전류의 절반이고 60(6A)보다 작지 않다. 320은 상한이 없다는 뜻이다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `HotCapB` | 60..320 dA | 커넥터 B: 뜨거운 동안(`HotB`가 참) 허용 전류의 상한. 뜨거워진 때 주던 전류의 절반이고 60(6A)보다 작지 않다. 320은 상한이 없다는 뜻이다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `JoinHoldA` | bool | 커넥터 A: 이번 주기에 차례를 기다려야 하므로 릴레이를 붙이지 않음. B는 `JoinLate`나 `JoinPress`일 때도 기다린다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `JoinHoldB` | bool | 커넥터 B: 이번 주기에 차례를 기다려야 하므로 릴레이를 붙이지 않음. B는 `JoinLate`나 `JoinPress`일 때도 기다린다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `JoinLeftA` | 0..600000 ms | 커넥터 A: 차례를 기다리는 남은 시간. 충전할 수 있지만 상대 커넥터의 전류를 먼저 낮추거나 상대 커넥터를 먼저 붙이려고 릴레이를 아직 붙이지 않은 동안 0보다 크고, 주기마다 100ms씩 줄어 0이 되는 주기에 릴레이가 붙는다. 0은 차례를 기다리지 않는다는 뜻이다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `JoinLeftB` | 0..600000 ms | 커넥터 B: 차례를 기다리는 남은 시간. 충전할 수 있지만 상대 커넥터의 전류를 먼저 낮추거나 상대 커넥터를 먼저 붙이려고 릴레이를 아직 붙이지 않은 동안 0보다 크고, 주기마다 100ms씩 줄어 0이 되는 주기에 릴레이가 붙는다. 0은 차례를 기다리지 않는다는 뜻이다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `LampA` | LampState | 커넥터 A: 표시등. 출력 `lamp_a` |  | 없음 (항상 결정됨을 증명) |
| `LampB` | LampState | 커넥터 B: 표시등. 출력 `lamp_b` |  | 없음 (항상 결정됨을 증명) |
| `LastLoad` | 0..1000 dA | 마지막으로 읽은 `HomeLoad`의 정상값. 이번 주기의 값이 정상이면 그 값이다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `LockA` | bool | 커넥터 A: 잠금 장치가 잠겨 차에서 뺄 수 없음. 출력 `lock_a`에 참이면 1, 거짓이면 0 |  | 없음 (항상 결정됨을 증명) |
| `LockB` | bool | 커넥터 B: 잠금 장치가 잠겨 차에서 뺄 수 없음. 출력 `lock_b`에 참이면 1, 거짓이면 0 |  | 없음 (항상 결정됨을 증명) |
| `LongRestA` | bool | 커넥터 A: 지금 쉬는 것이 같은 차가 1시간 안에 충전하다가 집의 여유 때문에 쉰 세 번째이거나 그 뒤여서, 쉬기 시작한 지 5분도 지나야 이을 수 있음. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `LongRestB` | bool | 커넥터 B: 지금 쉬는 것이 같은 차가 1시간 안에 충전하다가 집의 여유 때문에 쉰 세 번째이거나 그 뒤여서, 쉬기 시작한 지 5분도 지나야 이을 수 있음. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `LowerAgeA` | 0..5100 ms | 커넥터 A: 충전하는 동안 `OfferA`를 가장 최근에 낮춘 뒤 흐른 시간. 낮춘 주기에 0이고 5100에서 멈춘다. 5100은 5초 안에 낮춘 적이 없다는 뜻이다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `LowerAgeB` | 0..5100 ms | 커넥터 B: 충전하는 동안 `OfferB`를 가장 최근에 낮춘 뒤 흐른 시간. 낮춘 주기에 0이고 5100에서 멈춘다. 5100은 5초 안에 낮춘 적이 없다는 뜻이다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `MissedA` | bool | 커넥터 A: 리셋 버튼을 기다리는 동안 예약 시작 시각이 지나, 이번 예약 시간에는 시작 버튼을 눌러야 충전함. 그동안 카드 인증을 유지한다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `MissedB` | bool | 커넥터 B: 리셋 버튼을 기다리는 동안 예약 시작 시각이 지나, 이번 예약 시간에는 시작 버튼을 눌러야 충전함. 그동안 카드 인증을 유지한다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `NeedPressA` | bool | 커넥터 A: `CutOtherA`로 충전이 끝난 뒤, 새 시작 요청을 받거나 예약으로 다시 충전을 원하거나(`Auto`) 차가 빠지거나 다 차기 전까지 참. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `NeedPressB` | bool | 커넥터 B: `CutOtherB`로 충전이 끝난 뒤, 새 시작 요청을 받거나 예약으로 다시 충전을 원하거나(`Auto`) 차가 빠지거나 다 차기 전까지 참. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `NeedResetA` | bool | 커넥터 A: 고장이 세 번째여서 사람이 리셋 버튼을 누를 때까지 멈춰 있음. 출력 `need_reset_a`에 참이면 1, 거짓이면 0 |  | 없음 (항상 결정됨을 증명) |
| `NeedResetB` | bool | 커넥터 B: 고장이 세 번째여서 사람이 리셋 버튼을 누를 때까지 멈춰 있음. 출력 `need_reset_b`에 참이면 1, 거짓이면 0 |  | 없음 (항상 결정됨을 증명) |
| `OfferA` | 0..320 dA | 커넥터 A: 차에 써도 된다고 알려 주는 최대 전류, 0.1A 단위. 0은 전류를 주지 않음. 출력 `offer_a_da` |  | 없음 (항상 결정됨을 증명) |
| `OfferB` | 0..320 dA | 커넥터 B: 차에 써도 된다고 알려 주는 최대 전류, 0.1A 단위. 0은 전류를 주지 않음. 출력 `offer_b_da` |  | 없음 (항상 결정됨을 증명) |
| `OverTimeA` | 0..5100 ms | 커넥터 A: `OverDrawA`가 끊이지 않고 이어진 시간. 이어진 주기 하나를 100ms로 센다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `OverTimeB` | 0..5100 ms | 커넥터 B: `OverDrawB`가 끊이지 않고 이어진 시간. 이어진 주기 하나를 100ms로 센다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `OwnerA` | 0..50 | 커넥터 A: 꽂혀 있는 차에 가장 최근에 인증된 카드의 번호. 0은 없음. 차가 빠지거나 태양광이 모자라 기다리기만 한 채 24시간이 지날(`ExpireA`) 때까지 남는다. 주인이 카드로 멈추거나 정지 버튼으로 건너뛰어 `UserA`가 0이 된 뒤에도, 다음 예약 시간에 저절로 충전할 때 쓴다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `OwnerB` | 0..50 | 커넥터 B: 꽂혀 있는 차에 가장 최근에 인증된 카드의 번호. 0은 없음. 차가 빠지거나 태양광이 모자라 기다리기만 한 채 24시간이 지날(`ExpireB`) 때까지 남는다. 주인이 카드로 멈추거나 정지 버튼으로 건너뛰어 `UserB`가 0이 된 뒤에도, 다음 예약 시간에 저절로 충전할 때 쓴다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `PauseAgeA` | 0..3600100 ms | 커넥터 A: 지금 꽂힌 차가 가장 최근에 충전하다가 집의 여유 때문에 쉬기 시작한 뒤 흐른 시간. 태양광 차나 우선이 걸린 차에 양보해 쉰 것은 넣고, 고장이나 자기의 태양광이 모자라 쉰 것은 넣지 않는다. 쉬기 시작한 주기에 0이고 3600100에서 멈춘다. 처음 값은 1시간 안에 쉰 적이 없다는 뜻이다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `PauseAgeB` | 0..3600100 ms | 커넥터 B: 지금 꽂힌 차가 가장 최근에 충전하다가 집의 여유 때문에 쉬기 시작한 뒤 흐른 시간. 태양광 차나 우선이 걸린 차에 양보해 쉰 것은 넣고, 고장이나 자기의 태양광이 모자라 쉰 것은 넣지 않는다. 쉬기 시작한 주기에 0이고 3600100에서 멈춘다. 처음 값은 1시간 안에 쉰 적이 없다는 뜻이다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `PausedA` | bool | 커넥터 A: 시작을 받았으나 집에 남는 전류가 6A보다 적거나 알 수 없어, 또는 고장이 나서, 또는 태양광에 맞추는데 남는 태양광이 모자라서, 또는 태양광에 맞추는 상대 커넥터에 양보해서(`Yield`), 또는 우선이 걸린 상대 커넥터에 양보해서(`Give`), 또는 정전에서 돌아온 뒤 5분을 기다리느라(`BackHoldA`), 또는 그 뒤 이을 기준을 아직 못 채워 쉬고 있음. 충전하다가 쉬는 것과 처음부터 여유나 남는 태양광이 없거나 양보하거나 고장이어서 아직 충전하지 못한 것을 모두 말한다. 쉬거나 차례를 기다리던 차가 준비 안 됨으로 바뀐 동안에도 참이다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `PausedB` | bool | 커넥터 B: 시작을 받았으나 집에 남는 전류가 6A보다 적거나 알 수 없어, 또는 고장이 나서, 또는 태양광에 맞추는데 남는 태양광이 모자라서, 또는 태양광에 맞추는 상대 커넥터에 양보해서(`Yield`), 또는 우선이 걸린 상대 커넥터에 양보해서(`Give`), 또는 정전에서 돌아온 뒤 5분을 기다리느라(`BackHoldB`), 또는 그 뒤 이을 기준을 아직 못 채워 쉬고 있음. 충전하다가 쉬는 것과 처음부터 여유나 남는 태양광이 없거나 양보하거나 고장이어서 아직 충전하지 못한 것을 모두 말한다. 쉬거나 차례를 기다리던 차가 준비 안 됨으로 바뀐 동안에도 참이다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `PendingA` | bool | 커넥터 A: 차가 준비되지 않았을 때 받은 시작 요청을 기억하고 있음. 출력이 아니라 제어기가 다음 주기까지 기억하는 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `PendingB` | bool | 커넥터 B: 차가 준비되지 않았을 때 받은 시작 요청을 기억하고 있음. 출력이 아니라 제어기가 다음 주기까지 기억하는 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `PrevPauseAgeA` | 0..3600100 ms | 커넥터 A: 지금 꽂힌 차가 가장 최근 바로 앞에 충전하다가 집의 여유 때문에 쉬기 시작한 뒤 흐른 시간. 3600100에서 멈춘다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `PrevPauseAgeB` | 0..3600100 ms | 커넥터 B: 지금 꽂힌 차가 가장 최근 바로 앞에 충전하다가 집의 여유 때문에 쉬기 시작한 뒤 흐른 시간. 3600100에서 멈춘다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `PrioA` | bool | 커넥터 A: 우선 충전이 걸려 있음. 출력 `prio_a`에 참이면 1, 거짓이면 0 |  | 없음 (항상 결정됨을 증명) |
| `PrioB` | bool | 커넥터 B: 우선 충전이 걸려 있음. 출력 `prio_b`에 참이면 1, 거짓이면 0 |  | 없음 (항상 결정됨을 증명) |
| `PrioHeldA` | bool | 커넥터 A: 이번 주기에 읽은 우선 충전 버튼 값을 다음 주기에 견주려고 기억한 내부 값. 처음 값이 참이므로 전원이 들어올 때 이미 눌려 있던 버튼은 새로 누른 것이 아니다 |  | 없음 (항상 결정됨을 증명) |
| `PrioHeldB` | bool | 커넥터 B: 이번 주기에 읽은 우선 충전 버튼 값을 다음 주기에 견주려고 기억한 내부 값. 처음 값이 참이므로 전원이 들어올 때 이미 눌려 있던 버튼은 새로 누른 것이 아니다 |  | 없음 (항상 결정됨을 증명) |
| `ReadyA` | bool | 커넥터 A: 충전을 원하고 `GoOkA`가 참이며, 쉬던 중이었다면 이을 기준도 채워 이번 주기에 충전할 수 있음. 차례를 기다려야 하는지는 따지지 않는다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `ReadyB` | bool | 커넥터 B: 충전을 원하고 `GoOkB`가 참이며, 쉬던 중이었다면 이을 기준도 채워 이번 주기에 충전할 수 있음. 차례를 기다려야 하는지는 따지지 않는다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `RefillLeftA` | 0..600000 ms | 커넥터 A: 다 찼던 차가 다시 시작한 때부터 세는 10분 가운데 남은 시간. 0이 아니면 충전 중인 상대 커넥터에 아직 끼어들 수 없다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `RefillLeftB` | 0..600000 ms | 커넥터 B: 다 찼던 차가 다시 시작한 때부터 세는 10분 가운데 남은 시간. 0이 아니면 충전 중인 상대 커넥터에 아직 끼어들 수 없다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `RelayA` | bool | 커넥터 A: 전원 릴레이가 붙어 전기가 통함. 출력 `relay_a`에 참이면 1, 거짓이면 0 |  | 없음 (항상 결정됨을 증명) |
| `RelayB` | bool | 커넥터 B: 전원 릴레이가 붙어 전기가 통함. 출력 `relay_b`에 참이면 1, 거짓이면 0 |  | 없음 (항상 결정됨을 증명) |
| `ResetHeld` | bool | 이번 주기에 읽은 `ResetBtn`을 다음 주기에 견주려고 기억한 내부 값. 처음 값이 참이므로 전원이 들어올 때 이미 눌려 있던 버튼은 새로 누른 것이 아니다 |  | 없음 (항상 결정됨을 증명) |
| `RoomTimeA` | 0..10000 ms | 커넥터 A: 쉬는 동안 `RoomOk`가 참이고 양보하지도 않는(`YieldA`와 `GiveA`가 거짓) 것이 끊이지 않고 이어진 시간. 이어진 주기 하나를 100ms로 세고 10000에서 멈춘다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `RoomTimeB` | 0..10000 ms | 커넥터 B: 쉬는 동안 `RoomOk`가 참이고 양보하지도 않는(`YieldB`와 `GiveB`가 거짓) 것이 끊이지 않고 이어진 시간. 이어진 주기 하나를 100ms로 세고 10000에서 멈춘다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `SchedHoldA` | bool | 커넥터 A: 이번 주기에 예약된 충전을 기다리고 있었음(`SchedWaitA`가 참). 다음 주기까지 카드 인증을 유지하고, 다음 주기에 예약이 꺼지면 바로 충전하려고 기억한다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `SchedHoldB` | bool | 커넥터 B: 이번 주기에 예약된 충전을 기다리고 있었음(`SchedWaitB`가 참). 다음 주기까지 카드 인증을 유지하고, 다음 주기에 예약이 꺼지면 바로 충전하려고 기억한다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `ShortTimeA` | 0..600100 ms | 커넥터 A: 이번 충전을 시작한 뒤 남는 태양광이 모자란 채(`SunLackA`) 이은 시간을 모두 합친 값. 그런 주기 하나를 100ms로 세고 600100에서 멈춘다. 해가 다시 나거나 쉬어도 줄지 않고, 충전이 끝나면 0이 된다. 600000(10분)까지만 사 온 전기를 보탠다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `ShortTimeB` | 0..600100 ms | 커넥터 B: 이번 충전을 시작한 뒤 남는 태양광이 모자란 채(`SunLackB`) 이은 시간을 모두 합친 값. 그런 주기 하나를 100ms로 세고 600100에서 멈춘다. 해가 다시 나거나 쉬어도 줄지 않고, 충전이 끝나면 0이 된다. 600000(10분)까지만 사 온 전기를 보탠다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `SkipA` | bool | 커넥터 A: 다가오는 예약 시간이나 지금 예약 시간에는 저절로 시작하지 않음. 카드로 인증된 커넥터에서, 예약 시간 밖에서 정지를 새로 눌렀거나, 예약 시간 안에 정지가 눌렸거나(충전 중이 아니었어도), 시작한 카드를 다시 대어 멈춘 차이거나, 초과 전류로 끊겼거나, 차가 다 찼거나, 충전하던 차가 준비 안 됨으로 바뀌었거나, 쉬던 요청이 취소되었거나, 리셋을 기다리는 중에 예약 시작 시각이 지났다는 뜻이다. 예약 시간 밖에서 시작을 새로 누르거나 예약 시간이 한 번 끝나면 거짓이 된다. 예약 시간 안에 시작을 새로 눌러 충전하는 것은 막지 않는다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `SkipB` | bool | 커넥터 B: 다가오는 예약 시간이나 지금 예약 시간에는 저절로 시작하지 않음. 카드로 인증된 커넥터에서, 예약 시간 밖에서 정지를 새로 눌렀거나, 예약 시간 안에 정지가 눌렸거나(충전 중이 아니었어도), 시작한 카드를 다시 대어 멈춘 차이거나, 초과 전류로 끊겼거나, 차가 다 찼거나, 충전하던 차가 준비 안 됨으로 바뀌었거나, 쉬던 요청이 취소되었거나, 리셋을 기다리는 중에 예약 시작 시각이 지났다는 뜻이다. 예약 시간 밖에서 시작을 새로 누르거나 예약 시간이 한 번 끝나면 거짓이 된다. 예약 시간 안에 시작을 새로 눌러 충전하는 것은 막지 않는다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `StartHeldA` | bool | 커넥터 A: 이번 주기에 읽은 시작 버튼 값을 다음 주기에 견주려고 기억한 내부 값. 처음 값이 참이므로 전원이 들어올 때 이미 눌려 있던 버튼은 새로 누른 것이 아니다 |  | 없음 (항상 결정됨을 증명) |
| `StartHeldB` | bool | 커넥터 B: 이번 주기에 읽은 시작 버튼 값을 다음 주기에 견주려고 기억한 내부 값. 처음 값이 참이므로 전원이 들어올 때 이미 눌려 있던 버튼은 새로 누른 것이 아니다 |  | 없음 (항상 결정됨을 증명) |
| `StopHeldA` | bool | 커넥터 A: 이번 주기의 `StopOnA`(잠기지 않은 커넥터에서 정지가 눌려 있음)를 다음 주기에 견주려고 기억한 내부 값. 처음 값은 거짓이다 |  | 없음 (항상 결정됨을 증명) |
| `StopHeldB` | bool | 커넥터 B: 이번 주기의 `StopOnB`(잠기지 않은 커넥터에서 정지가 눌려 있음)를 다음 주기에 견주려고 기억한 내부 값. 처음 값은 거짓이다 |  | 없음 (항상 결정됨을 증명) |
| `StoppedA` | bool | 커넥터 A: 주인이 카드로 멈추고 푼 차가 그대로 꽂혀 있고, 그 뒤로 아직 다시 인증되지 않았음. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `StoppedB` | bool | 커넥터 B: 주인이 카드로 멈추고 푼 차가 그대로 꽂혀 있고, 그 뒤로 아직 다시 인증되지 않았음. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `SunOnlyA` | bool | 커넥터 A: 예약을 켜지 않고 우선도 걸지 않은 태양광 모드의 차가 지금 카드로 시작한 뒤, 한 번도 충전하지 못하고 태양광이 모자라 기다리기만 했음. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `SunOnlyB` | bool | 커넥터 B: 예약을 켜지 않고 우선도 걸지 않은 태양광 모드의 차가 지금 카드로 시작한 뒤, 한 번도 충전하지 못하고 태양광이 모자라 기다리기만 했음. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `SunTimeA` | 0..60000 ms | 커넥터 A: 쉬는 동안 `SunEnoughA`(이 커넥터가 쓸 태양광이 넉넉함)가 끊이지 않고 이어진 시간. 이어진 주기 하나를 100ms로 세고 60000에서 멈춘다. 태양광 모드가 꺼져 있어도 센다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `SunTimeB` | 0..60000 ms | 커넥터 B: 쉬는 동안 `SunEnoughB`(이 커넥터가 쓸 태양광이 넉넉함)가 끊이지 않고 이어진 시간. 이어진 주기 하나를 100ms로 세고 60000에서 멈춘다. 태양광 모드가 꺼져 있어도 센다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `UserA` | 0..50 | 커넥터 A: 이 커넥터에 인증되어 있는 카드의 번호. 0은 없음. 충전하거나 충전을 기다리거나 잠겨 있는 동안 0이 아니다. 출력 `user_a` |  | 없음 (항상 결정됨을 증명) |
| `UserB` | 0..50 | 커넥터 B: 이 커넥터에 인증되어 있는 카드의 번호. 0은 없음. 충전하거나 충전을 기다리거나 잠겨 있는 동안 0이 아니다. 출력 `user_b` |  | 없음 (항상 결정됨을 증명) |
| `WaitTimeA` | 0..60000 ms | 커넥터 A: 시작 요청을 기억한 뒤 흐른 시간. 요청을 받은 주기에 0이고 주기마다 100ms씩 는다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `WaitTimeB` | 0..60000 ms | 커넥터 B: 시작 요청을 기억한 뒤 흐른 시간. 요청을 받은 주기에 0이고 주기마다 100ms씩 는다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `WantA` | bool | 커넥터 A: 차가 충전을 요구하고, 받아 둔 시작이 있거나 이번 주기에 시작 요청이 있거나 예약 때문에(`Auto`) 이번 주기에 충전을 원함. 정지(`StopOnA`)가 참이거나, 예약 시간 밖이거나, 초과 전류로 끊는 주기이거나, `RestCancelA`나 `ExpireA`가 참인 주기는 아니다. 전류가 모자라는지는 따지지 않는다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `WantB` | bool | 커넥터 B: 차가 충전을 요구하고, 받아 둔 시작이 있거나 이번 주기에 시작 요청이 있거나 예약 때문에(`Auto`) 이번 주기에 충전을 원함. 정지(`StopOnB`)가 참이거나, 예약 시간 밖이거나, 초과 전류로 끊는 주기이거나, `RestCancelB`나 `ExpireB`가 참인 주기는 아니다. 전류가 모자라는지는 따지지 않는다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `WasOpenA` | bool | 커넥터 A: 이번 주기에 예약이 켜져 있고 예약 시간 안이었음. 다음 주기에 예약 시간이 막 끝났는지 가리려고 기억한다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `WasOpenB` | bool | 커넥터 B: 이번 주기에 예약이 켜져 있고 예약 시간 안이었음. 다음 주기에 예약 시간이 막 끝났는지 가리려고 기억한다. 내부 값 |  | 없음 (항상 결정됨을 증명) |

## 정의식

| 이름 | 식 | 설명 |
|---|---|---|
| `AtStartA` | `SchedOnA and SlotA and not PrevWindowA` | 커넥터 A: 시각이 흘러 이번 주기에 예약 시작 시각이 되었음. 정전에서 돌아온 첫 주기에는 정전된 동안 시작 시각이 지나 지금 예약 시간 안이어도 참이다. 예약 시간 안에 예약을 켜거나 예약 시각을 고쳐서 예약 시간 안이 된 것은 아니다 |
| `AtStartB` | `SchedOnB and SlotB and not PrevWindowB` | 커넥터 B: 시각이 흘러 이번 주기에 예약 시작 시각이 되었음. 정전에서 돌아온 첫 주기에는 정전된 동안 시작 시각이 지나 지금 예약 시간 안이어도 참이다. 예약 시간 안에 예약을 켜거나 예약 시각을 고쳐서 예약 시간 안이 된 것은 아니다 |
| `AutoA` | `SchedOnA and WindowA and CarA == 'Request' and not PriorSkipA and UserA != 0 and not StopOnA and not pre(StopHeldA) and not OverCutA and not RestCancelA` | 커넥터 A: 예약 때문에 시작 버튼 없이 충전을 원함. 이 커넥터에 인증된 카드가 있고, 예약이 켜져 있고 예약 시간 안이고 차가 충전을 요구하며, 직전 주기의 `SkipA`가 거짓이고, 정지(`StopOnA`)가 이번 주기에도 직전 주기에도 거짓이고, 초과 전류로 끊거나 `RestCancelA`가 참인 주기가 아니다 |
| `AutoB` | `SchedOnB and WindowB and CarB == 'Request' and not PriorSkipB and UserB != 0 and not StopOnB and not pre(StopHeldB) and not OverCutB and not RestCancelB` | 커넥터 B: 예약 때문에 시작 버튼 없이 충전을 원함. 이 커넥터에 인증된 카드가 있고, 예약이 켜져 있고 예약 시간 안이고 차가 충전을 요구하며, 직전 주기의 `SkipB`가 거짓이고, 정지(`StopOnB`)가 이번 주기에도 직전 주기에도 거짓이고, 초과 전류로 끊거나 `RestCancelB`가 참인 주기가 아니다 |
| `BFirst` | `PrioB or (not PrioA and SchedOnB and (not SchedOnA or EndLeftB < EndLeftA))` | 정전 뒤 두 대가 함께 이어서 충전할 수 있게 되면 B를 먼저 붙여야 함. B에 우선이 걸려 있거나, 어느 쪽에도 우선이 없는데 B만 예약이 켜져 있거나 둘 다 켜져 있고 B의 원래 예약 끝 시각이 지금부터 먼저 온다(`EndLeft`). 거짓이면 A가 먼저이다. 둘 다 예약이 없거나 두 예약이 같은 때 끝나면 A가 먼저이다 |
| `BackBoth` | `PriorBackA and PriorBackB and ReadyA and ReadyB and not pre(RelayA) and not pre(RelayB) and pre(JoinLeftA) == ms(0) and pre(JoinLeftB) == ms(0) and not JoinRefillA and not JoinRefillB` | 정전 뒤 이어서 충전하려는 두 커넥터가 같은 주기에 충전할 수 있게 됨. 먼저 붙일 쪽은 `BFirst`가 정하고 다른 쪽은 1분 뒤에 붙인다 |
| `BackHoldA` | `PriorBackA and pre(BackAge) + ms(100) < ms(300000)` | 커넥터 A: 정전 직전에 충전하거나 기다리던 차가 전기가 돌아온 지 5분이 되지 않아 아직 충전하지 않아야 함. 딱 5분이 된 주기에는 거짓이다 |
| `BackHoldB` | `PriorBackB and pre(BackAge) + ms(100) < ms(300000)` | 커넥터 B: 정전 직전에 충전하거나 기다리던 차가 전기가 돌아온 지 5분이 되지 않아 아직 충전하지 않아야 함. 딱 5분이 된 주기에는 거짓이다 |
| `CapA` | `min(min(CableA, SunCapA), HeatTopA)` | 커넥터 A: 집의 여유와 상대 커넥터를 빼고 이 커넥터가 받을 수 있는 가장 큰 전류. 케이블 값과 태양광 상한(`SunCapA`)과 온도 상한(`HeatTopA`) 가운데 가장 작은 값이다. 우선이 걸려 있으면 태양광 상한은 없다 |
| `CapB` | `min(min(CableB, SunCapB), HeatTopB)` | 커넥터 B: 집의 여유와 상대 커넥터를 빼고 이 커넥터가 받을 수 있는 가장 큰 전류. 케이블 값과 태양광 상한(`SunCapB`)과 온도 상한(`HeatTopB`) 가운데 가장 작은 값이다. 우선이 걸려 있으면 태양광 상한은 없다 |
| `CardBindA` | `HeldUserA == 0 and CardLive != 0 and SchedOnA and WindowA and not PriorSkipA and not pre(StoppedA) and PluggedNotFullA and not StopOnA and not StartBindA and not StartBindB and not OwnerBindA and not ExpireA` | 커넥터 A: 대어 둔 카드가 시작 버튼 없이 예약 시간 안인 이 커넥터의 것이 됨. 예약이 켜져 있고 예약 시간 안이고 직전 주기의 `SkipA`가 거짓이고 차가 꽂혀 있고 다 차지 않았고 정지(`StopOnA`)가 거짓이다. 정지로 건너뛰기로 한 예약 시간이거나 주인이 카드로 멈춘 차(직전 주기의 `StoppedA`가 참)이면 거짓이다. 그 카드가 이번 주기에 어느 커넥터에서든 시작 버튼으로 쓰이거나, 이 커넥터가 `OwnerBindA`로 인증되면 거짓이다. 두 커넥터가 모두 해당하면 A의 것이 된다. `ExpireA`가 참인 주기에는 거짓이다 |
| `CardBindB` | `HeldUserB == 0 and CardLive != 0 and SchedOnB and WindowB and not PriorSkipB and not pre(StoppedB) and PluggedNotFullB and not StopOnB and not StartBindB and not StartBindA and not OwnerBindB and not CardBindA and not ExpireB` | 커넥터 B: 대어 둔 카드가 시작 버튼 없이 예약 시간 안인 이 커넥터의 것이 됨. 예약이 켜져 있고 예약 시간 안이고 직전 주기의 `SkipB`가 거짓이고 차가 꽂혀 있고 다 차지 않았고 정지(`StopOnB`)가 거짓이다. 정지로 건너뛰기로 한 예약 시간이거나 주인이 카드로 멈춘 차(직전 주기의 `StoppedB`가 참)이면 거짓이다. 그 카드가 이번 주기에 어느 커넥터에서든 시작 버튼으로 쓰이거나, 이 커넥터가 `OwnerBindB`로 인증되면 거짓이다. 두 커넥터가 모두 해당하면 A의 것이 된다. `ExpireB`가 참인 주기에는 거짓이다 |
| `CardDue` | `not CardNew and pre(CardAge) + ms(100) >= ms(600000)` | 대어 둔 카드가 이번 주기로 10분이 됨. 이번 주기까지는 쓸 수 있다 |
| `CardGood` | `CardReg and (HeldUserA == 0 or HeldUserB == 0 or CardId == HeldUserA or CardId == HeldUserB)` | 이번 주기에 읽은 카드를 받아들임. 등록된 카드이고, 어느 한 커넥터라도 인증된 카드가 없거나 이 카드가 어느 커넥터에 인증되어 있다 |
| `CardKeep` | `CardLive != 0 and not CardUsed and not CardDue` | 카드를 이번 주기 뒤에도 기억함. 쓸 수 있는 카드가 있고, 이번 주기에 어느 커넥터의 것도 되지 않았고 10분도 되지 않았다 |
| `CardLive` | `CardId if CardNew else pre(CardWait)` | 이번 주기에 커넥터를 인증하는 데 쓸 수 있는 카드의 번호. 이번 주기에 새로 댄 카드(`CardNew`)이거나, 아니면 직전 주기의 `CardWait`이다. 0은 없음 |
| `CardMinutes` | `minute(0) if CardNew else (Clock + minute(1440) - pre(CardClock)) % 1440` | `CardLive`의 카드를 댄 뒤 이번 주기까지 시계로 흐른 분. 이번 주기에 새로 댔으면 0이다 |
| `CardNew` | `CardTap and CardReg and CardId != HeldUserA and CardId != HeldUserB and (HeldUserA == 0 or HeldUserB == 0)` | 충전을 새로 시작하려고 등록된 카드를 댐. 이번 주기에 새로 댔고, 어느 커넥터에도 인증되어 있지 않은 카드이며, 인증된 카드가 없는 커넥터가 있다 |
| `CardOkA` | `not ExpireA and (UserA != 0 or (CardKeep and (not CardNew or StartPressA)))` | 커넥터 A: 누르고 있는 시작을 나중에 쓸 카드가 있음. 이번 주기에 이 커넥터에 인증된 카드가 있거나, 대어 둔 카드가 이번 주기 뒤에도 남는다(`CardKeep`). 다만 이번 주기에 카드를 새로 댔으면 시작도 이번 주기에 새로 누른 때만이다. 카드보다 먼저 누른 시작을 쓰지 않으려는 것이다. `ExpireA`가 참인 주기에는 거짓이다 |
| `CardOkB` | `not ExpireB and (UserB != 0 or (CardKeep and (not CardNew or StartPressB)))` | 커넥터 B: 누르고 있는 시작을 나중에 쓸 카드가 있음. 이번 주기에 이 커넥터에 인증된 카드가 있거나, 대어 둔 카드가 이번 주기 뒤에도 남는다(`CardKeep`). 다만 이번 주기에 카드를 새로 댔으면 시작도 이번 주기에 새로 누른 때만이다. 카드보다 먼저 누른 시작을 쓰지 않으려는 것이다. `ExpireB`가 참인 주기에는 거짓이다 |
| `CardReg` | `CardId >= 1 and CardId <= 50` | 이번 주기에 읽은 카드가 등록된 카드임 |
| `CardStopA` | `CardTap and CardId == HeldUserA and (PriorLockA or PriorBeenOnA)` | 커넥터 A: 잠긴 커넥터나, 충전하다가 고장으로 쉬어 잠금이 풀린 커넥터(직전 주기의 `BeenOnA`가 참)에 인증된 카드를 이번 주기에 새로 댐. 상대 커넥터가 같은 카드로 인증되어 있어도 아직 전기가 통하지 않고 기다리는 커넥터에서는 거짓이다. 주인이 충전을 멈추려는 것이다 |
| `CardStopB` | `CardTap and CardId == HeldUserB and (PriorLockB or PriorBeenOnB)` | 커넥터 B: 잠긴 커넥터나, 충전하다가 고장으로 쉬어 잠금이 풀린 커넥터(직전 주기의 `BeenOnB`가 참)에 인증된 카드를 이번 주기에 새로 댐. 상대 커넥터가 같은 카드로 인증되어 있어도 아직 전기가 통하지 않고 기다리는 커넥터에서는 거짓이다. 주인이 충전을 멈추려는 것이다 |
| `CardTap` | `CardId != 0 and CardId != pre(CardHeld)` | 카드를 새로 댐. 이번 주기에 읽은 카드가 있고 직전 주기의 `CardHeld`와 다르다. 계속 대고 있는 카드는 처음 한 주기만 새로 댄 것이고, 떼고 1초 안에 다시 읽힌 같은 카드는 새로 댄 것이 아니다 |
| `CardUsed` | `StartBindA or StartBindB or CardBindA or CardBindB or (OwnerBindA and PriorOwnerA == CardLive) or (OwnerBindB and PriorOwnerB == CardLive)` | 이번 주기에 `CardLive`의 카드가 어느 커넥터의 것이 됨 |
| `CauseA` | `LeakA or TempA > dC(900)` | 커넥터 A: 고장의 원인이 지금 있음. 누설이 감지되었거나 온도가 90.0도를 넘는다. 딱 90.0도는 아니다 |
| `CauseB` | `LeakB or TempB > dC(900)` | 커넥터 B: 고장의 원인이 지금 있음. 누설이 감지되었거나 온도가 90.0도를 넘는다. 딱 90.0도는 아니다 |
| `ChargeRestA` | `PausedA and not PriorPausedA and pre(RelayA) and (not RoomOk or YieldA or GiveA)` | 커넥터 A: 충전하다가 집의 여유 때문에(`RoomOk`가 거짓이거나 `YieldA`나 `GiveA`가 참) 이번 주기에 쉬기 시작함. 처음부터 여유가 없어 기다리기 시작한 것과 차례를 기다리다가 쉬는 것과 고장이나 자기의 태양광만으로 쉬는 것은 아니다 |
| `ChargeRestB` | `PausedB and not PriorPausedB and pre(RelayB) and (not RoomOk or YieldB or GiveB)` | 커넥터 B: 충전하다가 집의 여유 때문에(`RoomOk`가 거짓이거나 `YieldB`나 `GiveB`가 참) 이번 주기에 쉬기 시작함. 처음부터 여유가 없어 기다리기 시작한 것과 차례를 기다리다가 쉬는 것과 고장이나 자기의 태양광만으로 쉬는 것은 아니다 |
| `ClockStep` | `(Clock + minute(1440) - PriorClockHeld) % 1440` | 직전 주기에서 이번 주기까지 시계(`Clock`)가 나아간 분. 자정을 넘기면 하루를 더해 센다. 시각이 뒤로 간 것은 다음 날의 그 시각이 된 것으로 본다 |
| `ClosedA` | `SchedOnA and not WindowA and not PrioA` | 커넥터 A: 예약이 켜져 있고 지금이 예약 시간 밖(`WindowA`가 거짓)이고 우선이 걸려 있지 않아서 충전하면 안 됨. 시작 시각과 끝 시각이 같은 예약이 켜져 있으면 우선이 걸린 때를 빼고 늘 참이다 |
| `ClosedB` | `SchedOnB and not WindowB and not PrioB` | 커넥터 B: 예약이 켜져 있고 지금이 예약 시간 밖(`WindowB`가 거짓)이고 우선이 걸려 있지 않아서 충전하면 안 됨. 시작 시각과 끝 시각이 같은 예약이 켜져 있으면 우선이 걸린 때를 빼고 늘 참이다 |
| `CutClock` | `(Clock + minute(10080) - OutageMin) % 1440` | 정전된 시각, 자정부터 지난 분. 이번 주기의 `Clock`에서 `OutageMin`을 거꾸로 센 값이다. 첫 주기에만 쓴다 |
| `CutOpenA` | `SchedOnA and ((CutClock >= SchedStartA and CutClock < SchedEndA) if SchedStartA <= SchedEndA else (CutClock >= SchedStartA or CutClock < SchedEndA))` | 커넥터 A: 정전된 시각이 예약 시간 안이었음. 예약 설정은 정전 전과 같다고 보고 이번 주기의 설정으로 가린다. 첫 주기에만 쓴다 |
| `CutOpenB` | `SchedOnB and ((CutClock >= SchedStartB and CutClock < SchedEndB) if SchedStartB <= SchedEndB else (CutClock >= SchedStartB or CutClock < SchedEndB))` | 커넥터 B: 정전된 시각이 예약 시간 안이었음. 예약 설정은 정전 전과 같다고 보고 이번 주기의 설정으로 가린다. 첫 주기에만 쓴다 |
| `CutOtherA` | `OverCutA or (CarA == 'NotReady' and pre(RelayA) and not StartReqA)` | 커넥터 A: 하던 충전이 초과 전류로 끊기거나, 충전하던 차가 준비 안 됨으로 바뀌어 이번 주기에 끝남. 같은 주기에 정지가 함께 눌려 있어도 그렇게 본다. 준비 안 됨으로 바뀐 주기에 새 시작 요청이 있으면 제외한다. 60초가 지나 기다림이 취소된 것은 들어가지 않는다 |
| `CutOtherB` | `OverCutB or (CarB == 'NotReady' and pre(RelayB) and not StartReqB)` | 커넥터 B: 하던 충전이 초과 전류로 끊기거나, 충전하던 차가 준비 안 됨으로 바뀌어 이번 주기에 끝남. 같은 주기에 정지가 함께 눌려 있어도 그렇게 본다. 준비 안 됨으로 바뀐 주기에 새 시작 요청이 있으면 제외한다. 60초가 지나 기다림이 취소된 것은 들어가지 않는다 |
| `EndLeftA` | `(SchedEndA + minute(1440) - Clock) % 1440` | 커넥터 A: 지금부터 예약에 적힌 원래 끝 시각이 다시 올 때까지 남은 분. 정전된 시간만큼 늦춰 준 것(`ExtraNowA`)은 넣지 않는다. 끝 시각이 이미 지났으면 다음 날의 그 시각까지이고, 지금이 바로 끝 시각이면 0이다. 예약이 켜져 있을 때만 뜻이 있다 |
| `EndLeftB` | `(SchedEndB + minute(1440) - Clock) % 1440` | 커넥터 B: 지금부터 예약에 적힌 원래 끝 시각이 다시 올 때까지 남은 분. 정전된 시간만큼 늦춰 준 것(`ExtraNowB`)은 넣지 않는다. 끝 시각이 이미 지났으면 다음 날의 그 시각까지이고, 지금이 바로 끝 시각이면 0이다. 예약이 켜져 있을 때만 뜻이 있다 |
| `EndedOtherA` | `OverCutA or ClosedA or (CarA == 'NotReady' and (pre(RelayA) or WaitDueA) and not StartReqA)` | 커넥터 A: 충전이나 기다림이 정지 버튼이 아닌 까닭으로 이번 주기에 끝났거나 끝나 있어야 함. 같은 주기에 정지가 함께 눌려 있어도 그렇게 본다. 초과 전류로 끊기거나, 예약 시간 밖(`Closed`)이거나, 충전하던 차가 준비 안 됨으로 바뀌거나, 60초가 되도록 차가 준비되지 않았다. 뒤의 둘은 같은 주기에 새 시작 요청이 있으면 제외한다 |
| `EndedOtherB` | `OverCutB or ClosedB or (CarB == 'NotReady' and (pre(RelayB) or WaitDueB) and not StartReqB)` | 커넥터 B: 충전이나 기다림이 정지 버튼이 아닌 까닭으로 이번 주기에 끝났거나 끝나 있어야 함. 같은 주기에 정지가 함께 눌려 있어도 그렇게 본다. 초과 전류로 끊기거나, 예약 시간 밖(`Closed`)이거나, 충전하던 차가 준비 안 됨으로 바뀌거나, 60초가 되도록 차가 준비되지 않았다. 뒤의 둘은 같은 주기에 새 시작 요청이 있으면 제외한다 |
| `EvenHold` | `not PrioOne and EvenTime <= ms(1000)` | 우선이 걸린 커넥터가 없게 된 지 1초가 되지 않음. 우선 쪽의 차가 아직 전류를 줄이는 중일 수 있어, 뜨거워서 낮춘 상태이거나 6A보다 적게 받던 커넥터가 되돌리는 것을 빼면 어느 쪽도 올리지 않는다 |
| `ExpireA` | `pre(AuthAgeA) >= minute(1440) and SolarOnA and not SchedOnA` | 커넥터 A: 태양광 모드의 차가 카드를 댄 뒤 태양광이 모자라 한 번도 충전하지 못하고 기다리기만 한 지 직전 주기까지 시계로 24시간이 되어, 이번 주기에 인증과 요청을 지워야 함. 태양광 모드를 껐거나 예약을 켰으면 거짓이다 |
| `ExpireB` | `pre(AuthAgeB) >= minute(1440) and SolarOnB and not SchedOnB` | 커넥터 B: 태양광 모드의 차가 카드를 댄 뒤 태양광이 모자라 한 번도 충전하지 못하고 기다리기만 한 지 직전 주기까지 시계로 24시간이 되어, 이번 주기에 인증과 요청을 지워야 함. 태양광 모드를 껐거나 예약을 켰으면 거짓이다 |
| `ExtraNowA` | `(PriorExtraA if FirstStep else max(PriorExtraA - (ClockStep if ClockStep <= minute(720) else minute(0)), minute(0))) if SchedOnA and SchedStartA != SchedEndA and (FirstStep or (SchedStartA == pre(SchedStartA) and SchedEndA == pre(SchedEndA))) and CarA != 'NoCar' and (pre(RelayA) or pre(PendingA) or PriorPausedA or pre(JoinLeftA) > ms(0)) else minute(0)` | 커넥터 A: 정전 때 예약 시간 안에서 충전하고 있던 차가 이번 주기부터 더 충전해도 되는 시간(분). 직전 주기의 값에서 시계가 나아간 분(`ClockStep`)을 뺀 값이다(첫 주기에는 빼지 않고, 720분 넘게 나아간 것으로 세어지면 시계를 뒤로 맞춘 것으로 보아 빼지 않는다). 예약이 꺼졌거나 예약 시각을 이번 주기에 고쳤거나 시작 시각과 끝 시각이 같거나 차가 없거나, 직전 주기에 충전하거나 기다리던 충전이 없었으면 0이다 |
| `ExtraNowB` | `(PriorExtraB if FirstStep else max(PriorExtraB - (ClockStep if ClockStep <= minute(720) else minute(0)), minute(0))) if SchedOnB and SchedStartB != SchedEndB and (FirstStep or (SchedStartB == pre(SchedStartB) and SchedEndB == pre(SchedEndB))) and CarB != 'NoCar' and (pre(RelayB) or pre(PendingB) or PriorPausedB or pre(JoinLeftB) > ms(0)) else minute(0)` | 커넥터 B: 정전 때 예약 시간 안에서 충전하고 있던 차가 이번 주기부터 더 충전해도 되는 시간(분). 직전 주기의 값에서 시계가 나아간 분(`ClockStep`)을 뺀 값이다(첫 주기에는 빼지 않고, 720분 넘게 나아간 것으로 세어지면 시계를 뒤로 맞춘 것으로 보아 빼지 않는다). 예약이 꺼졌거나 예약 시각을 이번 주기에 고쳤거나 시작 시각과 끝 시각이 같거나 차가 없거나, 직전 주기에 충전하거나 기다리던 충전이 없었으면 0이다 |
| `FaultEndA` | `PriorFaultA != 'NoFault' and not CauseA and (ResetPress if PriorNeedResetA else pre(ClearTimeA) >= ms(60000))` | 커넥터 A: 고장이 이번 주기에 끝남. 고장을 표시하고 있었고 지금 원인이 없는데, 사람을 기다리던 때(직전 주기의 `NeedResetA`가 참)이면 리셋 버튼을 새로 눌렀고, 아니면 직전 주기까지 원인 없이 60초가 찼다 |
| `FaultEndB` | `PriorFaultB != 'NoFault' and not CauseB and (ResetPress if PriorNeedResetB else pre(ClearTimeB) >= ms(60000))` | 커넥터 B: 고장이 이번 주기에 끝남. 고장을 표시하고 있었고 지금 원인이 없는데, 사람을 기다리던 때(직전 주기의 `NeedResetB`가 참)이면 리셋 버튼을 새로 눌렀고, 아니면 직전 주기까지 원인 없이 60초가 찼다 |
| `FaultNewA` | `CauseA and PriorFaultA == 'NoFault'` | 커넥터 A: 고장이 이번 주기에 새로 남. 직전 주기에 고장 표시가 없었고 이번 주기에 원인이 있다. 고장을 표시하는 동안 원인이 없어졌다가 다시 생긴 것은 새 고장이 아니다 |
| `FaultNewB` | `CauseB and PriorFaultB == 'NoFault'` | 커넥터 B: 고장이 이번 주기에 새로 남. 직전 주기에 고장 표시가 없었고 이번 주기에 원인이 있다. 고장을 표시하는 동안 원인이 없어졌다가 다시 생긴 것은 새 고장이 아니다 |
| `FirstStep` | `pre(BackAge) < ms(0)` | 전원이 들어온 뒤 첫 주기임. 이 주기에는 직전 값이 없으므로 정전 직전의 기록으로 직전 값을 대신한다(이름이 `Prior`로 시작하는 정의식) |
| `GapNow` | `max(pre(GapLeft) - ms(100), ms(0))` | 정전 뒤 이어서 붙는 두 커넥터 사이의 1분 가운데 이번 주기에 남은 시간 |
| `GiveA` | `PrioCandB and not PrioA and RoomOk and Room < min(dA(180), CapB + dA(60))` | 커넥터 A: 우선이 걸린 상대 커넥터에 양보해 쉬어야 함. 상대에만 우선이 걸려 있고 상대가 충전할 수 있으며, 여유가 6A 이상이지만 18A보다 적어 이쪽에 6A, 상대에 그 두 배를 줄 수 없고, 상대가 받을 수 있는 가장 큰 전류(`CapB`)를 다 주고 남는 여유도 6A가 안 된다 |
| `GiveB` | `PrioCandA and not PrioB and RoomOk and Room < min(dA(180), CapA + dA(60))` | 커넥터 B: 우선이 걸린 상대 커넥터에 양보해 쉬어야 함. 상대에만 우선이 걸려 있고 상대가 충전할 수 있으며, 여유가 6A 이상이지만 18A보다 적어 이쪽에 6A, 상대에 그 두 배를 줄 수 없고, 상대가 받을 수 있는 가장 큰 전류(`CapA`)를 다 주고 남는 여유도 6A가 안 된다 |
| `HeatTopA` | `dA(320) if not HotA or CarA == 'NoCar' else (pre(HotCapA) if pre(HotCapA) < dA(320) else (max(pre(OfferA) // 2, dA(60)) if pre(RelayA) else dA(320)))` | 커넥터 A: 두 대의 몫을 정할 때 쓰는 온도 상한. 뜨거운 채로 이번 주기에 새로 시작하는 때를 빼면 `HotCapA`와 같다. 새로 시작하는 주기에는 아직 상한이 없다고 보아 320이다 |
| `HeatTopB` | `dA(320) if not HotB or CarB == 'NoCar' else (pre(HotCapB) if pre(HotCapB) < dA(320) else (max(pre(OfferB) // 2, dA(60)) if pre(RelayB) else dA(320)))` | 커넥터 B: 두 대의 몫을 정할 때 쓰는 온도 상한. 뜨거운 채로 이번 주기에 새로 시작하는 때를 빼면 `HotCapB`와 같다. 새로 시작하는 주기에는 아직 상한이 없다고 보아 320이다 |
| `HeldUserA` | `PriorUserA if CarA != 'NoCar' and not ExpireA and (PriorLockA or pre(PendingA) or PriorPausedA or pre(JoinLeftA) > ms(0) or pre(HoldLiveA) or pre(SchedHoldA) or PriorMissedA) else 0` | 커넥터 A: 직전 주기부터 이어지는 인증 카드의 번호. 0은 없음. 차가 꽂혀 있고, `ExpireA`가 거짓이고, 직전 주기에 잠겨 있었거나, 차의 준비나 집의 여유나 고장이 없어지기나 차례나 예약된 충전을 기다리고 있었거나, `HoldLiveA`나 `MissedA`가 참이었으면 직전 주기의 `UserA`이고 아니면 0이다 |
| `HeldUserB` | `PriorUserB if CarB != 'NoCar' and not ExpireB and (PriorLockB or pre(PendingB) or PriorPausedB or pre(JoinLeftB) > ms(0) or pre(HoldLiveB) or pre(SchedHoldB) or PriorMissedB) else 0` | 커넥터 B: 직전 주기부터 이어지는 인증 카드의 번호. 0은 없음. 차가 꽂혀 있고, `ExpireB`가 거짓이고, 직전 주기에 잠겨 있었거나, 차의 준비나 집의 여유나 고장이 없어지기나 차례나 예약된 충전을 기다리고 있었거나, `HoldLiveB`나 `MissedB`가 참이었으면 직전 주기의 `UserB`이고 아니면 0이다 |
| `HoldUpA` | `PrioOne and pre(RelayA) and pre(RelayB) and pre(OfferA) >= dA(60) and (pre(OfferB) > ShareB or pre(LowerAgeB) + ms(100) < ms(1000))` | 커넥터 A: 상대 커넥터의 전류를 이번 주기에 낮추거나 낮춘 지 1초가 되지 않아, 상대의 차가 아직 줄이는 중일 수 있으므로 이쪽을 올리지 않아야 함. 한쪽에만 우선이 걸린 채(`PrioOne`) 직전 주기에 두 커넥터가 모두 충전 중이었고 이쪽이 6A 이상 받던 때에만 참이다 |
| `HoldUpB` | `PrioOne and pre(RelayB) and pre(RelayA) and pre(OfferB) >= dA(60) and (pre(OfferA) > ShareA or pre(LowerAgeA) + ms(100) < ms(1000))` | 커넥터 B: 상대 커넥터의 전류를 이번 주기에 낮추거나 낮춘 지 1초가 되지 않아, 상대의 차가 아직 줄이는 중일 수 있으므로 이쪽을 올리지 않아야 함. 한쪽에만 우선이 걸린 채(`PrioOne`) 직전 주기에 두 커넥터가 모두 충전 중이었고 이쪽이 6A 이상 받던 때에만 참이다 |
| `JoinBackA` | `PriorBackA and ReadyA and not pre(RelayA) and pre(JoinLeftA) == ms(0) and not JoinRefillA and ((BackBoth and BFirst) or (not BackBoth and ReadyB and not JoinRefillB and GapNow > ms(0)))` | 커넥터 A: 정전 뒤 이어서 충전할 수 있게 되었으나, 상대 커넥터와 1분 간격을 두려고 차례를 기다리기 시작해야 함. 두 커넥터가 같은 주기에 충전할 수 있게 되었고 B가 먼저이거나(`BFirst`가 참), 정전 뒤 어느 커넥터가 이어서 붙은 지 1분이 되지 않았는데 상대 커넥터가 이번 주기에 충전할 수 있고(`ReadyB`가 참) 다 찼던 차로서 10분을 기다려야 하는 것(`JoinRefillB`)도 아니다 |
| `JoinBackB` | `PriorBackB and ReadyB and not pre(RelayB) and pre(JoinLeftB) == ms(0) and not JoinRefillB and ((BackBoth and not BFirst) or (not BackBoth and ReadyA and not JoinRefillA and GapNow > ms(0)))` | 커넥터 B: 정전 뒤 이어서 충전할 수 있게 되었으나, 상대 커넥터와 1분 간격을 두려고 차례를 기다리기 시작해야 함. 두 커넥터가 같은 주기에 충전할 수 있게 되었고 A가 먼저이거나(`BFirst`가 거짓), 정전 뒤 어느 커넥터가 이어서 붙은 지 1분이 되지 않았는데 상대 커넥터가 이번 주기에 충전할 수 있고(`ReadyA`가 참) 다 찼던 차로서 10분을 기다려야 하는 것(`JoinRefillA`)도 아니다 |
| `JoinCapA` | `max(Room - pre(OfferB), dA(60)) if pre(RelayB) and not pre(RelayA) else dA(320)` | 커넥터 A: 충전 중인 상대 커넥터 옆에 새로 붙는 주기의 상한. 상대가 직전 주기에 받던 전류를 `Room`에서 뺀 값과 60(6A) 가운데 큰 값이다. 새로 붙는 것이 아니면 상한이 없다는 뜻의 320이다 |
| `JoinCapB` | `max(Room - pre(OfferA), dA(60)) if pre(RelayA) and not pre(RelayB) else dA(320)` | 커넥터 B: 충전 중인 상대 커넥터 옆에 새로 붙는 주기의 상한. 상대가 직전 주기에 받던 전류를 `Room`에서 뺀 값과 60(6A) 가운데 큰 값이다. 새로 붙는 것이 아니면 상한이 없다는 뜻의 320이다 |
| `JoinKeepA` | `pre(JoinLeftA) > ms(100) and WantA and GoOkA and StayB` | 커넥터 A: 차례를 기다리던 커넥터가 이번 주기에도 더 기다림. 남은 시간이 이번 주기로 다 되지 않았고, 충전을 원하고, `GoOkA`가 참이며, 상대 커넥터가 계속 충전한다 |
| `JoinKeepB` | `pre(JoinLeftB) > ms(100) and WantB and GoOkB and StayA` | 커넥터 B: 차례를 기다리던 커넥터가 이번 주기에도 더 기다림. 남은 시간이 이번 주기로 다 되지 않았고, 충전을 원하고, `GoOkB`가 참이며, 상대 커넥터가 계속 충전한다 |
| `JoinLate` | `Room >= dA(120) and PriorPausedA and PriorPausedB and ReadyA and ReadyB and not JoinRefillA and not JoinRefillB and not JoinBackA and not JoinBackB` | 두 커넥터가 모두 쉬다가 같은 주기에 이을 수 있게 되었고 `Room`이 12A 이상이며 어느 쪽도 `JoinRefill`이나 `JoinBack`이 아니어서, A를 먼저 붙이고 B는 10초(B에 우선이 걸려 있으면 1초) 뒤에 붙여야 함 |
| `JoinNewA` | `ReadyA and not pre(RelayA) and pre(JoinLeftA) == ms(0) and StayB and (pre(OfferB) > ShareB or JustLoweredB) and not JoinRefillA and not JoinBackA` | 커넥터 A: 이번 주기부터 1초 동안 차례를 기다려야 함. 이 커넥터가 새로 충전할 수 있게 되었는데, 계속 충전하는 상대 커넥터에 직전 주기에 허용한 전류가 나눌 몫(`ShareB`)보다 커서 먼저 낮추어야 하거나, 상대 커넥터의 전류를 막 낮추어(`JustLoweredB`) 그 차가 아직 줄이는 중일 수 있다. 둘 다 아니거나 `JoinRefill`이나 `JoinBackA`가 참이면 거짓이다 |
| `JoinNewB` | `ReadyB and not pre(RelayB) and pre(JoinLeftB) == ms(0) and StayA and (pre(OfferA) > ShareA or JustLoweredA) and not JoinRefillB and not JoinBackB` | 커넥터 B: 이번 주기부터 1초 동안 차례를 기다려야 함. 이 커넥터가 새로 충전할 수 있게 되었는데, 계속 충전하는 상대 커넥터에 직전 주기에 허용한 전류가 나눌 몫(`ShareA`)보다 커서 먼저 낮추어야 하거나, 상대 커넥터의 전류를 막 낮추어(`JustLoweredA`) 그 차가 아직 줄이는 중일 수 있다. 둘 다 아니거나 `JoinRefill`이나 `JoinBackB`가 참이면 거짓이다 |
| `JoinPress` | `StartNewA and StartNewB and ReadyA and ReadyB and not pre(RelayA) and not pre(RelayB) and not PreWaitA and not PreWaitB and not JoinBackA and not JoinBackB` | 충전하거나 쉬거나 차례를 기다리던 중이 아닌 두 커넥터가 정전 뒤 1분 간격을 둘 때(`JoinBack`)가 아닌데 같은 주기에 새로 시작하여(시작을 새로 눌렀거나 예약으로), A를 먼저 붙이고 B는 30초(B에 우선이 걸려 있으면 1초) 뒤에 붙여야 함. 여유가 6A 이상이면 12A가 안 되어도 같다 |
| `JoinRefillA` | `ReadyA and not pre(RelayA) and pre(JoinLeftA) == ms(0) and RefillNowA > ms(0) and (StayB or ResumeNowB)` | 커넥터 A: 다 찼던 차가 다시 충전할 수 있게 되었으나 상대 커넥터가 계속 충전하거나 쉬던 충전을 이번 주기에 이으므로, 10분 가운데 남은 시간(우선이 걸려 있으면 1초)만큼 차례를 기다리기 시작해야 함 |
| `JoinRefillB` | `ReadyB and not pre(RelayB) and pre(JoinLeftB) == ms(0) and RefillNowB > ms(0) and (StayA or ResumeNowA)` | 커넥터 B: 다 찼던 차가 다시 충전할 수 있게 되었으나 상대 커넥터가 계속 충전하거나 쉬던 충전을 이번 주기에 이으므로, 10분 가운데 남은 시간(우선이 걸려 있으면 1초)만큼 차례를 기다리기 시작해야 함 |
| `JustLoweredA` | `pre(RelayA) and pre(LowerAgeA) + ms(100) <= ms(5000)` | 커넥터 A: 충전 중인 이 커넥터의 허용 전류를 막 낮추었음. 직전 주기에 충전 중이었고, 그 주기까지 낮춘 지 이번 주기로 5초 이하이다. 이번 주기에 처음 낮추는 것은 들어가지 않는다 |
| `JustLoweredB` | `pre(RelayB) and pre(LowerAgeB) + ms(100) <= ms(5000)` | 커넥터 B: 충전 중인 이 커넥터의 허용 전류를 막 낮추었음. 직전 주기에 충전 중이었고, 그 주기까지 낮춘 지 이번 주기로 5초 이하이다. 이번 주기에 처음 낮추는 것은 들어가지 않는다 |
| `KeepA` | `pre(OfferA) if pre(RelayA) and not pre(HeatLowA) and pre(OfferA) >= dA(60) else dA(320)` | 커넥터 A: 우선이 풀린 뒤 1초 동안(`EvenHold`) 두 커넥터에 함께 생기는 상한. 직전 주기에 충전 중이었고 뜨거워서 낮춘 상태가 아니었고 6A 이상 받았으면 그때의 전류이고, 아니면 제한이 없다는 뜻의 320이다 |
| `KeepB` | `pre(OfferB) if pre(RelayB) and not pre(HeatLowB) and pre(OfferB) >= dA(60) else dA(320)` | 커넥터 B: 우선이 풀린 뒤 1초 동안(`EvenHold`) 두 커넥터에 함께 생기는 상한. 직전 주기에 충전 중이었고 뜨거워서 낮춘 상태가 아니었고 6A 이상 받았으면 그때의 전류이고, 아니면 제한이 없다는 뜻의 320이다 |
| `KnownA` | `UserA != 0 or PriorOwnerA != 0` | 커넥터 A: 예약으로 저절로 충전할 카드가 있음. 이 커넥터에 인증된 카드가 있거나 직전 주기에 기억해 둔 카드(`OwnerA`)가 있다 |
| `KnownB` | `UserB != 0 or PriorOwnerB != 0` | 커넥터 B: 예약으로 저절로 충전할 카드가 있음. 이 커넥터에 인증된 카드가 있거나 직전 주기에 기억해 둔 카드(`OwnerB`)가 있다 |
| `LevelA` | `(ShareA if PrioOne else PairOffer) if Sharing else min(min(CableA, Room), SunCapA)` | 커넥터 A: 뜨겁지 않다면 허용할 전류(`PrioOne`일 때는 이미 정해진 온도 상한까지 넣은 값). `Sharing`이 참이면 `PrioOne`일 때 `ShareA`, 아닐 때 `PairOffer`이고, 아니면 케이블 값과 `Room`과 `SunCapA` 가운데 가장 작은 값이다 |
| `LevelB` | `(ShareB if PrioOne else PairOffer) if Sharing else min(min(CableB, Room), SunCapB)` | 커넥터 B: 뜨겁지 않다면 허용할 전류(`PrioOne`일 때는 이미 정해진 온도 상한까지 넣은 값). `Sharing`이 참이면 `PrioOne`일 때 `ShareB`, 아닐 때 `PairOffer`이고, 아니면 케이블 값과 `Room`과 `SunCapB` 가운데 가장 작은 값이다 |
| `Limit` | `HomeLimit if HomeLimit >= dA(100) else dA(200)` | 계산에 쓰는 집 전체 한도. 입력 `HomeLimit`이 100(10.0A) 이상이면 그 값이고, 100보다 작으면 200(20.0A)이다. 딱 100은 그대로 100이다 |
| `LoadOk` | `HomeLoad >= dA(0) and HomeLoad <= dA(1000)` | 집 안의 다른 전기 제품이 쓰는 전류의 측정값이 정상 범위(0~100A)에 있음 |
| `LockWaitA` | `LockA and not RelayA and (CarA == 'Request' or (CarA == 'NotReady' and PriorLampA != 'Done'))` | 커넥터 A: 잠겨 있으나 충전하지 않는 중. 이번 주기에 잠겨 있고 릴레이가 떨어져 있으며, 차가 충전을 요구하거나, 차가 준비 안 됨이고 직전 주기에 완료를 표시하고 있지 않았다 |
| `LockWaitB` | `LockB and not RelayB and (CarB == 'Request' or (CarB == 'NotReady' and PriorLampB != 'Done'))` | 커넥터 B: 잠겨 있으나 충전하지 않는 중. 이번 주기에 잠겨 있고 릴레이가 떨어져 있으며, 차가 충전을 요구하거나, 차가 준비 안 됨이고 직전 주기에 완료를 표시하고 있지 않았다 |
| `MissNowA` | `AtStartA and PriorNeedResetA and not pre(RelayA) and NeedResetA and FaultA != 'NoFault' and UserA != 0` | 커넥터 A: 카드가 인증된 커넥터가 직전 주기부터 충전하지 않은 채 고장을 표시하며 사람의 리셋을 기다리고 이번 주기에도 풀리지 않았는데, 시각이 흘러 이번 주기에 예약 시작 시각이 되었음 |
| `MissNowB` | `AtStartB and PriorNeedResetB and not pre(RelayB) and NeedResetB and FaultB != 'NoFault' and UserB != 0` | 커넥터 B: 카드가 인증된 커넥터가 직전 주기부터 충전하지 않은 채 고장을 표시하며 사람의 리셋을 기다리고 이번 주기에도 풀리지 않았는데, 시각이 흘러 이번 주기에 예약 시작 시각이 되었음 |
| `OverCutA` | `OverTimeA > ms(5000) or OverNowA` | 커넥터 A: 차가 전류를 너무 많이 써서 이번 주기에 끊어야 함. 허용한 전류보다 1.0A 넘게 많이 쓴 것이 5초 넘게 이어졌거나, `OverNowA`가 참이다 |
| `OverCutB` | `OverTimeB > ms(5000) or OverNowB` | 커넥터 B: 차가 전류를 너무 많이 써서 이번 주기에 끊어야 함. 허용한 전류보다 1.0A 넘게 많이 쓴 것이 5초 넘게 이어졌거나, `OverNowB`가 참이다 |
| `OverDrawA` | `pre(RelayA) and MeasA > pre(OfferA) + dA(10)` | 커넥터 A: 직전 주기에 전기가 통하고 있었고, 차가 그때 허용한 전류보다 1.0A 넘게 많이 쓰고 있음. 딱 1.0A 많은 것과 전기가 끊겨 있던 때는 아니다 |
| `OverDrawB` | `pre(RelayB) and MeasB > pre(OfferB) + dA(10)` | 커넥터 B: 직전 주기에 전기가 통하고 있었고, 차가 그때 허용한 전류보다 1.0A 넘게 많이 쓰고 있음. 딱 1.0A 많은 것과 전기가 끊겨 있던 때는 아니다 |
| `OverHome` | `LastLoad + MeasA + MeasB > Limit` | 마지막 정상값으로 본 다른 전기 제품의 전류와 두 커넥터의 측정값을 모두 더한 값이 계산에 쓰는 집 한도를 넘음. 딱 한도인 것은 아니다 |
| `OverNowA` | `OverDrawA and pre(RelayB) and OverHome and not JustLoweredA and pre(OfferA) <= ShareA` | 커넥터 A: 5초를 기다리지 않고 끊어야 하는 초과. 직전 주기에 두 커넥터가 모두 충전 중이었고, 막 낮춘 것도 이번 주기에 낮추는 것(직전에 허용한 전류가 `ShareA`보다 큼)도 아닌데 이 차가 허용한 전류보다 1.0A 넘게 많이 쓰고 있고 집 전체가 한도를 넘었다. 한 대만 충전 중이면 거짓이다 |
| `OverNowB` | `OverDrawB and pre(RelayA) and OverHome and not JustLoweredB and pre(OfferB) <= ShareB` | 커넥터 B: 5초를 기다리지 않고 끊어야 하는 초과. 직전 주기에 두 커넥터가 모두 충전 중이었고, 막 낮춘 것도 이번 주기에 낮추는 것(직전에 허용한 전류가 `ShareB`보다 큼)도 아닌데 이 차가 허용한 전류보다 1.0A 넘게 많이 쓰고 있고 집 전체가 한도를 넘었다. 한 대만 충전 중이면 거짓이다 |
| `OwnRampA` | `pre(OfferA) + dA(1) if pre(RelayA) else dA(320)` | 커넥터 A: 이 커넥터의 허용 전류를 이번 주기에 올릴 수 있는 상한. 직전 주기에 충전 중이었으면 그때 허용한 전류에 0.1A를 더한 값이고, 아니면 제한이 없다는 뜻의 320이다 |
| `OwnRampB` | `pre(OfferB) + dA(1) if pre(RelayB) else dA(320)` | 커넥터 B: 이 커넥터의 허용 전류를 이번 주기에 올릴 수 있는 상한. 직전 주기에 충전 중이었으면 그때 허용한 전류에 0.1A를 더한 값이고, 아니면 제한이 없다는 뜻의 320이다 |
| `OwnerBindA` | `HeldUserA == 0 and PriorOwnerA != 0 and SchedOnA and WindowA and not PriorSkipA and (not pre(StoppedA) or AtStartA) and PluggedNotFullA and not StopOnA and not StartBindA and not ExpireA` | 커넥터 A: 주인이 카드로 멈췄거나 정지 버튼으로 예약을 건너뛴 차가 꽂힌 채 다음 예약 시간이 되어, 기억해 둔 카드(직전 주기의 `OwnerA`)로 저절로 다시 인증됨. 예약 시간 안이고 직전 주기의 `SkipA`가 거짓이고 차가 꽂혀 있고 다 차지 않았고 정지(`StopOnA`)가 거짓이다. 주인이 카드로 멈춘 차(직전 주기의 `StoppedA`가 참)이면 시각이 흘러 시작 시각이 된 주기(`AtStartA`)에만 참이다. 그 카드를 상대 커넥터가 쓰고 있어도 참이 된다. `ExpireA`가 참인 주기에는 거짓이다 |
| `OwnerBindB` | `HeldUserB == 0 and PriorOwnerB != 0 and SchedOnB and WindowB and not PriorSkipB and (not pre(StoppedB) or AtStartB) and PluggedNotFullB and not StopOnB and not StartBindB and not ExpireB` | 커넥터 B: 주인이 카드로 멈췄거나 정지 버튼으로 예약을 건너뛴 차가 꽂힌 채 다음 예약 시간이 되어, 기억해 둔 카드(직전 주기의 `OwnerB`)로 저절로 다시 인증됨. 예약 시간 안이고 직전 주기의 `SkipB`가 거짓이고 차가 꽂혀 있고 다 차지 않았고 정지(`StopOnB`)가 거짓이다. 주인이 카드로 멈춘 차(직전 주기의 `StoppedB`가 참)이면 시각이 흘러 시작 시각이 된 주기(`AtStartB`)에만 참이다. 그 카드를 상대 커넥터가 쓰고 있어도 참이 된다. `ExpireB`가 참인 주기에는 거짓이다 |
| `PairOffer` | `min(min(PairShare, min(RampA, RampB)), min(min(dA(320) if JoinLeftA > ms(0) else JoinCapA, dA(320) if JoinLeftB > ms(0) else JoinCapB), min(KeepA, KeepB)) if EvenHold else dA(320))` | `Sharing`이고 우선이 한쪽에만 걸린 때(`PrioOne`)가 아닐 때 두 커넥터에 똑같이 허용하려는 전류. `PairShare`, `RampA`, `RampB` 가운데 가장 작은 값이다. 한쪽에만 걸렸던 우선이 풀린 지 1초가 되지 않았으면(`EvenHold`) `KeepA`와 `KeepB`, 그리고 이번 주기의 `JoinLeftA`가 0이면 `JoinCapA`, `JoinLeftB`가 0이면 `JoinCapB`도 넘지 않는다. 뜨거워서 낮춘 커넥터는 이보다 적게 받는다 |
| `PairShare` | `min(min(min(CableA, CableB), Room // 2), PairSun)` | 우선이 한쪽에만 걸린 때가 아니면서 두 대가 나눌 때 한 대의 몫. 두 케이블 가운데 작은 값과, `Room`을 2로 나누어 0.1A 아래를 버린 값과, `PairSun` 가운데 가장 작은 값이다. 한 대만 태양광에 맞추어도 두 대의 몫이 똑같이 이 값이다 |
| `PairSun` | `(max(SolarSpare // 2, dA(60)) if SunBoth else max(SolarSpare, dA(60))) if SunModeA or SunModeB else dA(320)` | 두 대가 나눌 때 태양광 때문에 생기는 한 대 몫의 상한. 두 커넥터가 모두 태양광에 맞추면 `SolarSpare`를 2로 나누어 0.1A 아래를 버린 값과 60(6A) 가운데 큰 값, 한쪽만 맞추면 `SolarSpare`와 60 가운데 큰 값, 아니면 상한이 없다는 뜻의 320이다 |
| `PluggedNotFullA` | `CarA in {'NotReady', 'Request'}` | 커넥터 A: 차가 꽂혀 있고 아직 다 차지 않음 |
| `PluggedNotFullB` | `CarB in {'NotReady', 'Request'}` | 커넥터 B: 차가 꽂혀 있고 아직 다 차지 않음 |
| `PreWaitA` | `PriorPausedA or pre(JoinLeftA) > ms(0)` | 커넥터 A: 직전 주기에 쉬고 있었거나 차례를 기다리고 있었음 |
| `PreWaitB` | `PriorPausedB or pre(JoinLeftB) > ms(0)` | 커넥터 B: 직전 주기에 쉬고 있었거나 차례를 기다리고 있었음 |
| `PrevWindowA` | `SameSlotA if FirstStep and SavedOk else ((PriorClockHeld >= SchedStartA and PriorClockHeld < SchedEndA) if SchedStartA <= SchedEndA else (PriorClockHeld >= SchedStartA or PriorClockHeld < SchedEndA))` | 커넥터 A: 직전 주기에 읽은 시각이, 이번 주기에 읽은 시작 시각과 끝 시각으로 보아 예약한 시각 사이였음. 정전에서 돌아온 첫 주기에는 정전된 때의 예약 시간이 아직 끝나지 않았는지(`SameSlotA`)로 본다 |
| `PrevWindowB` | `SameSlotB if FirstStep and SavedOk else ((PriorClockHeld >= SchedStartB and PriorClockHeld < SchedEndB) if SchedStartB <= SchedEndB else (PriorClockHeld >= SchedStartB or PriorClockHeld < SchedEndB))` | 커넥터 B: 직전 주기에 읽은 시각이, 이번 주기에 읽은 시작 시각과 끝 시각으로 보아 예약한 시각 사이였음. 정전에서 돌아온 첫 주기에는 정전된 때의 예약 시간이 아직 끝나지 않았는지(`SameSlotB`)로 본다 |
| `PrioCandA` | `PrioA and WantA and FaultA == 'NoFault' and not BackHoldA and (not PriorPausedA or (RoomOk and pre(RoomTimeA) + ms(100) >= ms(10000) and (not pre(LongRestA) or pre(PauseAgeA) + ms(100) >= ms(300000))))` | 커넥터 A: 우선이 걸린 이 커넥터가 이번 주기에 충전할 수 있음(집의 여유가 6A 이상일 때). 충전을 원하고 고장이 없고 정전에서 돌아온 뒤 5분을 기다리는 중(`BackHoldA`)이 아니며, 쉬던 중이었다면 이번 주기로 여유가 10초 이어졌고, 1시간 안에 충전하다가 쉰 세 번째이거나 그 뒤이면 쉬기 시작한 지 5분도 지났다 |
| `PrioCandB` | `PrioB and WantB and FaultB == 'NoFault' and not BackHoldB and (not PriorPausedB or (RoomOk and pre(RoomTimeB) + ms(100) >= ms(10000) and (not pre(LongRestB) or pre(PauseAgeB) + ms(100) >= ms(300000))))` | 커넥터 B: 우선이 걸린 이 커넥터가 이번 주기에 충전할 수 있음(집의 여유가 6A 이상일 때). 충전을 원하고 고장이 없고 정전에서 돌아온 뒤 5분을 기다리는 중(`BackHoldB`)이 아니며, 쉬던 중이었다면 이번 주기로 여유가 10초 이어졌고, 1시간 안에 충전하다가 쉰 세 번째이거나 그 뒤이면 쉬기 시작한 지 5분도 지났다 |
| `PrioKeepA` | `PriorPrioA and not PrioPressA and PluggedNotFullA and HeldUserA != 0 and not NeedResetA and not CardStopA and not StopOnA and PrioLiveA` | 커넥터 A: 이 커넥터만 보면 걸려 있던 우선을 이어 감. 직전 주기에 우선이 걸려 있었고 버튼을 다시 누르지 않았고, 차가 꽂혀 있고 다 차지 않았고, 이어지는 인증 카드가 있고, 사람의 리셋을 기다리지 않고, 주인이 카드로 멈춘 주기도 정지(`StopOnA`)가 눌린 주기도 아니며, 직전 주기에 걸어 둔 충전(`PrioLiveA`)이 있었다. 상대 커넥터에 새로 걸리는지는 따지지 않는다 |
| `PrioKeepB` | `PriorPrioB and not PrioPressB and PluggedNotFullB and HeldUserB != 0 and not NeedResetB and not CardStopB and not StopOnB and PrioLiveB` | 커넥터 B: 이 커넥터만 보면 걸려 있던 우선을 이어 감. 직전 주기에 우선이 걸려 있었고 버튼을 다시 누르지 않았고, 차가 꽂혀 있고 다 차지 않았고, 이어지는 인증 카드가 있고, 사람의 리셋을 기다리지 않고, 주인이 카드로 멈춘 주기도 정지(`StopOnB`)가 눌린 주기도 아니며, 직전 주기에 걸어 둔 충전(`PrioLiveB`)이 있었다. 상대 커넥터에 새로 걸리는지는 따지지 않는다 |
| `PrioLiveA` | `pre(RelayA) or pre(PendingA) or PriorPausedA or pre(JoinLeftA) > ms(0)` | 커넥터 A: 직전 주기에 충전 중이거나, 차의 준비나, 집의 여유나 태양광이나 고장이 풀리기나, 차례를 기다리는 충전이 있었음. 충전이 끝났거나 취소되었으면 거짓이다 |
| `PrioLiveB` | `pre(RelayB) or pre(PendingB) or PriorPausedB or pre(JoinLeftB) > ms(0)` | 커넥터 B: 직전 주기에 충전 중이거나, 차의 준비나, 집의 여유나 태양광이나 고장이 풀리기나, 차례를 기다리는 충전이 있었음. 충전이 끝났거나 취소되었으면 거짓이다 |
| `PrioNowA` | `min(PrioTopA, pre(OfferA) if pre(RelayA) else dA(320))` | 커넥터 A: 이쪽에만 우선이 걸렸을 때, 상대의 몫을 정하려고 보는 이쪽의 전류. `PrioTopA`와 직전 주기의 `OfferA`(직전 주기에 충전 중이 아니었으면 제한이 없다는 뜻의 320) 가운데 작은 값이다. 이번 주기에 이쪽에 허용하는 전류는 이보다 작지 않다(새로 붙는 주기는 뺀다) |
| `PrioNowB` | `min(PrioTopB, pre(OfferB) if pre(RelayB) else dA(320))` | 커넥터 B: 이쪽에만 우선이 걸렸을 때, 상대의 몫을 정하려고 보는 이쪽의 전류. `PrioTopB`와 직전 주기의 `OfferB`(직전 주기에 충전 중이 아니었으면 제한이 없다는 뜻의 320) 가운데 작은 값이다. 이번 주기에 이쪽에 허용하는 전류는 이보다 작지 않다(새로 붙는 주기는 뺀다) |
| `PrioOne` | `(PrioA and not PrioB) or (PrioB and not PrioA)` | 어느 한 커넥터에 우선이 걸려 있음. 우선은 한 번에 한 커넥터에만 걸리므로 둘 가운데 하나라도 걸려 있으면 참이다 |
| `PrioPressA` | `PrioBtnA and not pre(PrioHeldA)` | 커넥터 A: 우선 충전 버튼을 새로 누름. 직전 주기에는 눌려 있지 않았고 이번 주기에 눌려 있다 |
| `PrioPressB` | `PrioBtnB and not pre(PrioHeldB)` | 커넥터 B: 우선 충전 버튼을 새로 누름. 직전 주기에는 눌려 있지 않았고 이번 주기에 눌려 있다 |
| `PrioRestA` | `min(min(CapA, Room - PrioTopB), dA(320) if PrioNowB == CapB else max(PrioNowB // 2, dA(60)))` | 커넥터 A: 상대에만 우선이 걸렸을 때 이쪽의 몫. `CapA`와 `Room`에서 `PrioTopB`를 뺀 값을 넘지 않는다. 상대가 케이블이나 온도 때문에 더 못 올라가는 때(`PrioNowB`가 `CapB`와 같음)가 아니면, `PrioNowB`를 2로 나누어 0.1A 아래를 버린 값과 60(6A) 가운데 큰 값도 넘지 않는다 |
| `PrioRestB` | `min(min(CapB, Room - PrioTopA), dA(320) if PrioNowA == CapA else max(PrioNowA // 2, dA(60)))` | 커넥터 B: 상대에만 우선이 걸렸을 때 이쪽의 몫. `CapB`와 `Room`에서 `PrioTopA`를 뺀 값을 넘지 않는다. 상대가 케이블이나 온도 때문에 더 못 올라가는 때(`PrioNowA`가 `CapA`와 같음)가 아니면, `PrioNowA`를 2로 나누어 0.1A 아래를 버린 값과 60(6A) 가운데 큰 값도 넘지 않는다 |
| `PrioTakeA` | `PrioPressA and not PriorPrioA and PluggedNotFullA and HeldUserA != 0 and not NeedResetA and not CardStopA and not StopOnA and not pre(StopHeldA) and (PrioLiveA or pre(SchedHoldA))` | 커넥터 A: 우선 버튼으로 우선을 새로 걸 수 있음. 우선이 걸려 있지 않던 커넥터에서 버튼을 새로 눌렀고, 차가 꽂혀 있고 다 차지 않았고, 이어지는 인증 카드가 있고, 사람의 리셋을 기다리지 않고, 주인이 카드로 멈춘 주기도 정지(`StopOnA`)가 이번이나 직전 주기에 눌린 때도 아니며, 걸어 둔 충전(`PrioLiveA`)이 있거나 직전 주기에 예약 시각을 기다리고 있었다(`SchedHoldA`) |
| `PrioTakeB` | `PrioPressB and not PriorPrioB and PluggedNotFullB and HeldUserB != 0 and not NeedResetB and not CardStopB and not StopOnB and not pre(StopHeldB) and (PrioLiveB or pre(SchedHoldB))` | 커넥터 B: 우선 버튼으로 우선을 새로 걸 수 있음. 우선이 걸려 있지 않던 커넥터에서 버튼을 새로 눌렀고, 차가 꽂혀 있고 다 차지 않았고, 이어지는 인증 카드가 있고, 사람의 리셋을 기다리지 않고, 주인이 카드로 멈춘 주기도 정지(`StopOnB`)가 이번이나 직전 주기에 눌린 때도 아니며, 걸어 둔 충전(`PrioLiveB`)이 있거나 직전 주기에 예약 시각을 기다리고 있었다(`SchedHoldB`) |
| `PrioTopA` | `min(CapA, Room - min(CapB, Room // 3))` | 커넥터 A: 이쪽에만 우선이 걸렸을 때 이쪽의 몫. `Room`에서 상대의 몫(`Room`을 3으로 나누어 0.1A 아래를 버린 값과 `CapB` 가운데 작은 값)을 뺀 값이고 `CapA`를 넘지 않는다 |
| `PrioTopB` | `min(CapB, Room - min(CapA, Room // 3))` | 커넥터 B: 이쪽에만 우선이 걸렸을 때 이쪽의 몫. `Room`에서 상대의 몫(`Room`을 3으로 나누어 0.1A 아래를 버린 값과 `CapA` 가운데 작은 값)을 뺀 값이고 `CapB`를 넘지 않는다 |
| `PriorBackA` | `(SaveLiveA) if FirstStep else pre(BackA)` | 커넥터 A: 직전 주기의 `BackA`(정전 뒤 이어서 충전하려고 기다리고 있었는지). 첫 주기에는 정전 직전의 기록에서 정한다. 정전 직전에 충전하거나 기다리던 차는 정전 뒤 이어서 충전하려고 기다린다 |
| `PriorBackB` | `(SaveLiveB) if FirstStep else pre(BackB)` | 커넥터 B: 직전 주기의 `BackB`(정전 뒤 이어서 충전하려고 기다리고 있었는지). 첫 주기에는 정전 직전의 기록에서 정한다. 정전 직전에 충전하거나 기다리던 차는 정전 뒤 이어서 충전하려고 기다린다 |
| `PriorBeenFullA` | `(SaveDoneA) if FirstStep else pre(BeenFullA)` | 커넥터 A: 직전 주기의 `BeenFullA`(다 찼던 차인지). 첫 주기에는 정전 직전의 기록에서 정한다. 완료를 표시하고 있었으면 다 찼던 차이다 |
| `PriorBeenFullB` | `(SaveDoneB) if FirstStep else pre(BeenFullB)` | 커넥터 B: 직전 주기의 `BeenFullB`(다 찼던 차인지). 첫 주기에는 정전 직전의 기록에서 정한다. 완료를 표시하고 있었으면 다 찼던 차이다 |
| `PriorBeenOnA` | `(SaveRunA) if FirstStep else pre(BeenOnA)` | 커넥터 A: 직전 주기의 `BeenOnA`(이어지는 충전에서 전기가 통한 적이 있는지). 첫 주기에는 정전 직전의 기록에서 정한다. 정전 직전에 충전하고 있었으면 충전하다가 쉬는 것으로 본다 |
| `PriorBeenOnB` | `(SaveRunB) if FirstStep else pre(BeenOnB)` | 커넥터 B: 직전 주기의 `BeenOnB`(이어지는 충전에서 전기가 통한 적이 있는지). 첫 주기에는 정전 직전의 기록에서 정한다. 정전 직전에 충전하고 있었으면 충전하다가 쉬는 것으로 본다 |
| `PriorClockHeld` | `(CutClock if SavedOk else minute(0)) if FirstStep else pre(ClockHeld)` | 직전 주기의 `ClockHeld`(직전에 읽은 시각). 첫 주기에는 정전된 시각이고, 기록이 없으면 0이다 |
| `PriorExtraA` | `(((SchedEndA + minute(1440) - CutClock) % 1440 if SaveRunA and CutOpenA else minute(0))) if FirstStep else pre(ExtraA)` | 커넥터 A: 직전 주기의 `ExtraA`(더 충전해도 되는 남은 시간). 첫 주기에는 정전 직전의 기록에서 정한다. 예약 시간 안에서 충전하고 있던 차에는 정전된 때 남아 있던 예약 시간을 그대로 준다 |
| `PriorExtraB` | `(((SchedEndB + minute(1440) - CutClock) % 1440 if SaveRunB and CutOpenB else minute(0))) if FirstStep else pre(ExtraB)` | 커넥터 B: 직전 주기의 `ExtraB`(더 충전해도 되는 남은 시간). 첫 주기에는 정전 직전의 기록에서 정한다. 예약 시간 안에서 충전하고 있던 차에는 정전된 때 남아 있던 예약 시간을 그대로 준다 |
| `PriorFaultA` | `SavedFaultA if FirstStep and SavedOk and SavedFaultA != 'NoFault' else ('Leaking' if FirstStep and SavedOk and SavedNeedResetA else ('NoFault' if FirstStep else pre(FaultA)))` | 커넥터 A: 직전 주기의 `FaultA`(고장 표시). 첫 주기에는 정전 직전의 기록에서 정한다. 고장 표시는 정전 직전의 것이다. 리셋을 기다렸는데 고장 표시가 없는 기록(있을 수 없다)은 누설로 본다 |
| `PriorFaultB` | `SavedFaultB if FirstStep and SavedOk and SavedFaultB != 'NoFault' else ('Leaking' if FirstStep and SavedOk and SavedNeedResetB else ('NoFault' if FirstStep else pre(FaultB)))` | 커넥터 B: 직전 주기의 `FaultB`(고장 표시). 첫 주기에는 정전 직전의 기록에서 정한다. 고장 표시는 정전 직전의 것이다. 리셋을 기다렸는데 고장 표시가 없는 기록(있을 수 없다)은 누설로 본다 |
| `PriorFaultCountA` | `(((3 if SavedNeedResetA else (0 if SavedFaultA == 'NoFault' else 1)) if SavedOk else 0)) if FirstStep else pre(FaultCountA)` | 커넥터 A: 직전 주기의 `FaultCountA`(고장 횟수). 첫 주기에는 정전 직전의 기록에서 정한다. 고장 횟수는 리셋을 기다렸으면 3, 고장을 표시하고 있었으면 1, 아니면 0이다 |
| `PriorFaultCountB` | `(((3 if SavedNeedResetB else (0 if SavedFaultB == 'NoFault' else 1)) if SavedOk else 0)) if FirstStep else pre(FaultCountB)` | 커넥터 B: 직전 주기의 `FaultCountB`(고장 횟수). 첫 주기에는 정전 직전의 기록에서 정한다. 고장 횟수는 리셋을 기다렸으면 3, 고장을 표시하고 있었으면 1, 아니면 0이다 |
| `PriorLampA` | `'Done' if FirstStep and SaveDoneA else ('Dark' if FirstStep else pre(LampA))` | 커넥터 A: 직전 주기의 `LampA`(표시등). 첫 주기에는 정전 직전의 기록에서 정한다. 완료 표시는 그대로 두고, 다른 표시는 꺼짐에서 시작해 첫 주기에 새로 정한다 |
| `PriorLampB` | `'Done' if FirstStep and SaveDoneB else ('Dark' if FirstStep else pre(LampB))` | 커넥터 B: 직전 주기의 `LampB`(표시등). 첫 주기에는 정전 직전의 기록에서 정한다. 완료 표시는 그대로 두고, 다른 표시는 꺼짐에서 시작해 첫 주기에 새로 정한다 |
| `PriorLockA` | `(SaveRunA or (SaveDoneA and SavedUserA != 0 and SavedFaultA == 'NoFault' and not SavedNeedResetA)) if FirstStep else pre(LockA)` | 커넥터 A: 직전 주기의 `LockA`(잠겨 있었는지). 첫 주기에는 정전 직전의 기록에서 정한다. 정전 직전에 충전하고 있었거나, 카드가 인증된 채 완료를 표시하고 있었으면(잠긴 채 다 찬 차) 잠겨 있던 것으로 본다 |
| `PriorLockB` | `(SaveRunB or (SaveDoneB and SavedUserB != 0 and SavedFaultB == 'NoFault' and not SavedNeedResetB)) if FirstStep else pre(LockB)` | 커넥터 B: 직전 주기의 `LockB`(잠겨 있었는지). 첫 주기에는 정전 직전의 기록에서 정한다. 정전 직전에 충전하고 있었거나, 카드가 인증된 채 완료를 표시하고 있었으면(잠긴 채 다 찬 차) 잠겨 있던 것으로 본다 |
| `PriorMissedA` | `(SavedOk and SavedUserA != 0 and SavedLampA == 'Plugged' and SameSlotA) if FirstStep else pre(MissedA)` | 커넥터 A: 직전 주기의 `MissedA`(리셋을 기다리다 예약 시작 시각이 지난 차인지). 첫 주기에는 정전 직전의 기록에서 정한다. 예약 시간 안에 카드가 인증된 채 꽂혀 있음만 표시하던 차는, 리셋을 기다리다 예약 시작 시각이 지나 시작 버튼을 기다리던 차이다 |
| `PriorMissedB` | `(SavedOk and SavedUserB != 0 and SavedLampB == 'Plugged' and SameSlotB) if FirstStep else pre(MissedB)` | 커넥터 B: 직전 주기의 `MissedB`(리셋을 기다리다 예약 시작 시각이 지난 차인지). 첫 주기에는 정전 직전의 기록에서 정한다. 예약 시간 안에 카드가 인증된 채 꽂혀 있음만 표시하던 차는, 리셋을 기다리다 예약 시작 시각이 지나 시작 버튼을 기다리던 차이다 |
| `PriorNeedResetA` | `(SavedOk and SavedNeedResetA) if FirstStep else pre(NeedResetA)` | 커넥터 A: 직전 주기의 `NeedResetA`(리셋을 기다리고 있었는지). 첫 주기에는 정전 직전의 기록에서 정한다. 리셋을 기다리던 커넥터는 그대로 기다린다 |
| `PriorNeedResetB` | `(SavedOk and SavedNeedResetB) if FirstStep else pre(NeedResetB)` | 커넥터 B: 직전 주기의 `NeedResetB`(리셋을 기다리고 있었는지). 첫 주기에는 정전 직전의 기록에서 정한다. 리셋을 기다리던 커넥터는 그대로 기다린다 |
| `PriorOwnerA` | `((SavedUserA if SavedOk else 0)) if FirstStep else pre(OwnerA)` | 커넥터 A: 직전 주기의 `OwnerA`(기억해 둔 카드). 첫 주기에는 정전 직전의 기록에서 정한다. 기억해 둔 카드도 정전 직전에 인증되어 있던 카드이다 |
| `PriorOwnerB` | `((SavedUserB if SavedOk else 0)) if FirstStep else pre(OwnerB)` | 커넥터 B: 직전 주기의 `OwnerB`(기억해 둔 카드). 첫 주기에는 정전 직전의 기록에서 정한다. 기억해 둔 카드도 정전 직전에 인증되어 있던 카드이다 |
| `PriorPausedA` | `(SaveLiveA) if FirstStep else pre(PausedA)` | 커넥터 A: 직전 주기의 `PausedA`(쉬고 있었는지). 첫 주기에는 정전 직전의 기록에서 정한다. 정전 직전에 충전하거나 기다리던 차는 쉬던 중으로 본다 |
| `PriorPausedB` | `(SaveLiveB) if FirstStep else pre(PausedB)` | 커넥터 B: 직전 주기의 `PausedB`(쉬고 있었는지). 첫 주기에는 정전 직전의 기록에서 정한다. 정전 직전에 충전하거나 기다리던 차는 쉬던 중으로 본다 |
| `PriorPrioA` | `(SaveLiveA and SavedPrioA and not SavedNeedResetA) if FirstStep else pre(PrioA)` | 커넥터 A: 직전 주기의 `PrioA`(우선이 걸려 있었는지). 첫 주기에는 정전 직전의 기록에서 정한다. 정전 직전에 걸려 있던 우선은 그대로 걸려 있다 |
| `PriorPrioB` | `(SaveLiveB and SavedPrioB and not SavedNeedResetB and not (SaveLiveA and SavedPrioA and not SavedNeedResetA)) if FirstStep else pre(PrioB)` | 커넥터 B: 직전 주기의 `PrioB`(우선이 걸려 있었는지). 첫 주기에는 정전 직전의 기록에서 정한다. 정전 직전에 걸려 있던 우선은 그대로 걸려 있다. 우선은 한쪽에만 걸리므로 두 기록이 모두 참이면(있을 수 없다) A만 본다 |
| `PriorSkipA` | `(SavedOk and SavedUserA != 0 and SavedLampA in {'Plugged', 'Done'} and SameSlotA) if FirstStep else pre(SkipA)` | 커넥터 A: 직전 주기의 `SkipA`(예약을 저절로 시작하지 않기로 했는지). 첫 주기에는 정전 직전의 기록에서 정한다. 예약 시간 안에 이미 끝났거나 시작 버튼을 기다리던 차는 이번 예약 시간에 저절로 시작하지 않는다 |
| `PriorSkipB` | `(SavedOk and SavedUserB != 0 and SavedLampB in {'Plugged', 'Done'} and SameSlotB) if FirstStep else pre(SkipB)` | 커넥터 B: 직전 주기의 `SkipB`(예약을 저절로 시작하지 않기로 했는지). 첫 주기에는 정전 직전의 기록에서 정한다. 예약 시간 안에 이미 끝났거나 시작 버튼을 기다리던 차는 이번 예약 시간에 저절로 시작하지 않는다 |
| `PriorUserA` | `((SavedUserA if SavedOk else 0)) if FirstStep else pre(UserA)` | 커넥터 A: 직전 주기의 `UserA`(인증된 카드). 첫 주기에는 정전 직전의 기록에서 정한다. 인증된 카드는 정전 직전의 카드이다 |
| `PriorUserB` | `((SavedUserB if SavedOk else 0)) if FirstStep else pre(UserB)` | 커넥터 B: 직전 주기의 `UserB`(인증된 카드). 첫 주기에는 정전 직전의 기록에서 정한다. 인증된 카드는 정전 직전의 카드이다 |
| `PriorWasOpenA` | `(SavedOk and CutOpenA) if FirstStep else pre(WasOpenA)` | 커넥터 A: 직전 주기의 `WasOpenA`(예약 시간 안이었는지). 첫 주기에는 정전 직전의 기록에서 정한다. 정전된 때 예약 시간 안이었는지이다 |
| `PriorWasOpenB` | `(SavedOk and CutOpenB) if FirstStep else pre(WasOpenB)` | 커넥터 B: 직전 주기의 `WasOpenB`(예약 시간 안이었는지). 첫 주기에는 정전 직전의 기록에서 정한다. 정전된 때 예약 시간 안이었는지이다 |
| `RampA` | `pre(OfferA) + dA(1) if pre(RelayA) and not pre(HeatLowA) else dA(320)` | 커넥터 A: 나누어 충전할 때 이 커넥터 때문에 두 커넥터에 함께 생기는 올리는 빠르기의 상한. 직전 주기에 충전 중이었고 뜨거워서 낮춘 상태(직전 주기의 `HeatLowA`)가 아니었으면 그때 허용한 전류에 0.1A를 더한 값이고, 아니면 제한이 없다는 뜻의 320이다 |
| `RampB` | `pre(OfferB) + dA(1) if pre(RelayB) and not pre(HeatLowB) else dA(320)` | 커넥터 B: 나누어 충전할 때 이 커넥터 때문에 두 커넥터에 함께 생기는 올리는 빠르기의 상한. 직전 주기에 충전 중이었고 뜨거워서 낮춘 상태(직전 주기의 `HeatLowB`)가 아니었으면 그때 허용한 전류에 0.1A를 더한 값이고, 아니면 제한이 없다는 뜻의 320이다 |
| `RefillKeepA` | `PendingA or PausedA or JoinHoldA` | 커넥터 A: 이번 주기에 차의 준비나 집의 여유나 차례를 기다리고 있어 10분을 계속 세어야 함. B는 A보다 늦게 붙이려고 `JoinLate`나 `JoinPress`로 기다리는 때를 뺀다 |
| `RefillKeepB` | `PendingB or PausedB or (JoinHoldB and not JoinLate and not JoinPress)` | 커넥터 B: 이번 주기에 차의 준비나 집의 여유나 차례를 기다리고 있어 10분을 계속 세어야 함. B는 A보다 늦게 붙이려고 `JoinLate`나 `JoinPress`로 기다리는 때를 뺀다 |
| `RefillNowA` | `ms(600000) if PriorBeenFullA and not PreWaitA and (StartReqA or (AutoA and pre(RefillLeftA) == ms(0))) else max(pre(RefillLeftA) - ms(100), ms(0))` | 커넥터 A: 이번 주기에 10분 가운데 남은 시간. 다 찼던 차(직전 주기의 `BeenFullA`가 참)가 쉬거나 차례를 기다리던 중이 아닌데 이번 주기에 시작 요청(`StartReqA`)이 있거나, 직전 주기의 `RefillLeftA`가 0이고 `AutoA`가 참이면 600000이다. 아니면 직전 주기의 `RefillLeftA`에서 100ms를 뺀 값이고 0보다 작아지지 않는다 |
| `RefillNowB` | `ms(600000) if PriorBeenFullB and not PreWaitB and (StartReqB or (AutoB and pre(RefillLeftB) == ms(0))) else max(pre(RefillLeftB) - ms(100), ms(0))` | 커넥터 B: 이번 주기에 10분 가운데 남은 시간. 다 찼던 차(직전 주기의 `BeenFullB`가 참)가 쉬거나 차례를 기다리던 중이 아닌데 이번 주기에 시작 요청(`StartReqB`)이 있거나, 직전 주기의 `RefillLeftB`가 0이고 `AutoB`가 참이면 600000이다. 아니면 직전 주기의 `RefillLeftB`에서 100ms를 뺀 값이고 0보다 작아지지 않는다 |
| `ResetPress` | `ResetBtn and not pre(ResetHeld)` | 리셋 버튼을 새로 누름. 직전 주기에는 눌려 있지 않았고 이번 주기에 눌려 있다 |
| `RestCancelA` | `CardStopA or MissNowA or (PriorPausedA and StopOnA) or (PreWaitA and PriorBeenOnA and StartPressA and not PriorBackA)` | 커넥터 A: 충전이나 기다리던 요청이 이번 주기에 취소되어, 누르고 있는 시작도 다시 쓸 수 없음. 주인이 카드를 다시 댔거나(`CardStopA`), 리셋을 기다리는 중에 예약 시작 시각이 지났거나(`MissNowA`), 쉬던 중에 정지(`StopOnA`)가 참이거나, 충전하다가 쉰 요청으로 쉬거나 차례를 기다리던 중에 시작을 새로 눌렀다. 다만 정전에서 돌아온 뒤 아직 다시 충전하지 못한 동안(직전 주기의 `BackA`가 참)에는 시작을 눌러도 취소하지 않는다. 시작을 새로 누르는 것은 주인이 아니어도 된다. 아직 전기가 통한 적 없는 충전이 차례를 기다리던 중에 누른 정지는 들어가지 않는다 |
| `RestCancelB` | `CardStopB or MissNowB or (PriorPausedB and StopOnB) or (PreWaitB and PriorBeenOnB and StartPressB and not PriorBackB)` | 커넥터 B: 충전이나 기다리던 요청이 이번 주기에 취소되어, 누르고 있는 시작도 다시 쓸 수 없음. 주인이 카드를 다시 댔거나(`CardStopB`), 리셋을 기다리는 중에 예약 시작 시각이 지났거나(`MissNowB`), 쉬던 중에 정지(`StopOnB`)가 참이거나, 충전하다가 쉰 요청으로 쉬거나 차례를 기다리던 중에 시작을 새로 눌렀다. 다만 정전에서 돌아온 뒤 아직 다시 충전하지 못한 동안(직전 주기의 `BackB`가 참)에는 시작을 눌러도 취소하지 않는다. 시작을 새로 누르는 것은 주인이 아니어도 된다. 아직 전기가 통한 적 없는 충전이 차례를 기다리던 중에 누른 정지는 들어가지 않는다 |
| `RestDoneA` | `RoomTimeA >= ms(10000) and (not SunModeA or SunTimeA >= ms(60000)) and (not pre(LongRestA) or pre(PauseAgeA) + ms(100) >= ms(300000))` | 커넥터 A: 쉬던 충전을 이을 만큼 기다렸음. `RoomTimeA`가 10초가 되었고, 태양광에 맞추어야 하면 `SunTimeA`도 60초가 되었고, 1시간 안에 충전하다가 쉰 세 번째이거나 그 뒤이면 쉬기 시작한 지 5분도 지났다 |
| `RestDoneB` | `RoomTimeB >= ms(10000) and (not SunModeB or SunTimeB >= ms(60000)) and (not pre(LongRestB) or pre(PauseAgeB) + ms(100) >= ms(300000))` | 커넥터 B: 쉬던 충전을 이을 만큼 기다렸음. `RoomTimeB`가 10초가 되었고, 태양광에 맞추어야 하면 `SunTimeB`도 60초가 되었고, 1시간 안에 충전하다가 쉰 세 번째이거나 그 뒤이면 쉬기 시작한 지 5분도 지났다 |
| `RestKeepA` | `PreWaitA and not RestCancelA and not ExpireA and not StopOnA and not ClosedA and ((PriorPausedA and CarA == 'Request' and not ResumeOkA) or CarA == 'NotReady')` | 커넥터 A: `RestCancelA`과 `ExpireA`가 거짓이고 정지(`StopOnA`)가 거짓이고 예약 시간 밖(`Closed`)이 아니며, 쉬던 차가 충전을 요구하지만 이을 기준을 아직 못 채웠거나, 쉬거나 차례를 기다리던 차가 준비 안 됨 상태여서 이번 주기에 쉼 |
| `RestKeepB` | `PreWaitB and not RestCancelB and not ExpireB and not StopOnB and not ClosedB and ((PriorPausedB and CarB == 'Request' and not ResumeOkB) or CarB == 'NotReady')` | 커넥터 B: `RestCancelB`과 `ExpireB`가 거짓이고 정지(`StopOnB`)가 거짓이고 예약 시간 밖(`Closed`)이 아니며, 쉬던 차가 충전을 요구하지만 이을 기준을 아직 못 채웠거나, 쉬거나 차례를 기다리던 차가 준비 안 됨 상태여서 이번 주기에 쉼 |
| `RestStartA` | `not PriorPausedA and WantA and not GoOkA` | 커넥터 A: 쉬고 있지 않던 커넥터가 충전을 원하는데 `GoOkA`가 거짓(여유가 6A보다 적거나 정상값을 읽은 지 60초가 넘었거나 고장 표시가 있거나 태양광이 모자라거나 태양광 차나 우선이 걸린 차에 양보해야 함)이어서 이번 주기에 쉬기 시작함 |
| `RestStartB` | `not PriorPausedB and WantB and not GoOkB` | 커넥터 B: 쉬고 있지 않던 커넥터가 충전을 원하는데 `GoOkB`가 거짓(여유가 6A보다 적거나 정상값을 읽은 지 60초가 넘었거나 고장 표시가 있거나 태양광이 모자라거나 태양광 차나 우선이 걸린 차에 양보해야 함)이어서 이번 주기에 쉬기 시작함 |
| `ResumeNowA` | `ReadyA and PriorPausedA and PriorBeenOnA` | 커넥터 A: 충전하다가 쉬던 커넥터가 이번 주기에 충전을 이을 수 있게 됨 |
| `ResumeNowB` | `ReadyB and PriorPausedB and PriorBeenOnB` | 커넥터 B: 충전하다가 쉬던 커넥터가 이번 주기에 충전을 이을 수 있게 됨 |
| `ResumeOkA` | `GoOkA and RestDoneA` | 커넥터 A: 이 커넥터가 쉬던 충전을 이을 기준을 채움. `GoOkA`가 참이고 이을 만큼 기다렸다(`RestDoneA`). 커넥터마다 따로 센다 |
| `ResumeOkB` | `GoOkB and RestDoneB` | 커넥터 B: 이 커넥터가 쉬던 충전을 이을 기준을 채움. `GoOkB`가 참이고 이을 만큼 기다렸다(`RestDoneB`). 커넥터마다 따로 센다 |
| `RisingA` | `(pre(RelayA) and OfferA == pre(OfferA) + dA(1)) or (pre(RelayB) and OfferA == pre(OfferB) + dA(1))` | 커넥터 A: 이번 주기의 허용 전류가, 직전 주기에 충전 중이던 어느 커넥터의 직전 허용 전류에 0.1A를 더한 값임. 1초에 1.0A씩 올리는 중이다 |
| `RisingB` | `(pre(RelayA) and OfferB == pre(OfferA) + dA(1)) or (pre(RelayB) and OfferB == pre(OfferB) + dA(1))` | 커넥터 B: 이번 주기의 허용 전류가, 직전 주기에 충전 중이던 어느 커넥터의 직전 허용 전류에 0.1A를 더한 값임. 1초에 1.0A씩 올리는 중이다 |
| `Room` | `Limit - LastLoad` | 계산에 쓰는 집 전체 한도(`Limit`)에서 다른 전기 제품이 쓰는 전류(이번 주기의 `LastLoad`)를 뺀, 두 커넥터가 합쳐서 쓸 수 있는 전류. 0.1A 단위. 음수일 수 있다 |
| `RoomOk` | `BadTime <= ms(60000) and Room >= dA(60)` | 다른 전기 제품의 전류 정상값을 마지막으로 읽은 지 60초 이하이고, `Room`이 6A 이상임. 충전하려는 차가 한 대이든 두 대이든 같다. 딱 60초와 딱 6A도 참이다 |
| `SameSlotA` | `CutOpenA and OutageMin < (SchedEndA + minute(1440) - CutClock) % 1440` | 커넥터 A: 정전된 때의 예약 시간이 아직 끝나지 않았음. 정전된 시각이 예약 시간 안이었고 정전된 시간이 그때 남아 있던 예약 시간보다 짧다. 첫 주기에만 쓴다 |
| `SameSlotB` | `CutOpenB and OutageMin < (SchedEndB + minute(1440) - CutClock) % 1440` | 커넥터 B: 정전된 때의 예약 시간이 아직 끝나지 않았음. 정전된 시각이 예약 시간 안이었고 정전된 시간이 그때 남아 있던 예약 시간보다 짧다. 첫 주기에만 쓴다 |
| `SaveDoneA` | `SavedOk and SavedLampA == 'Done'` | 커넥터 A: 정전 직전에 완료를 표시하고 있었음. 첫 주기에만 쓴다 |
| `SaveDoneB` | `SavedOk and SavedLampB == 'Done'` | 커넥터 B: 정전 직전에 완료를 표시하고 있었음. 첫 주기에만 쓴다 |
| `SaveLiveA` | `SavedOk and SavedUserA != 0 and SavedLampA in {'Charging', 'Waiting'}` | 커넥터 A: 정전 직전에 카드가 인증된 채 충전 중이거나 기다리는 중을 표시하고 있었음. 첫 주기에만 쓴다 |
| `SaveLiveB` | `SavedOk and SavedUserB != 0 and SavedLampB in {'Charging', 'Waiting'}` | 커넥터 B: 정전 직전에 카드가 인증된 채 충전 중이거나 기다리는 중을 표시하고 있었음. 첫 주기에만 쓴다 |
| `SaveRunA` | `SaveLiveA and SavedLampA == 'Charging' and SavedFaultA == 'NoFault' and not SavedNeedResetA` | 커넥터 A: 정전 직전에 충전하고 있었음. 첫 주기에만 쓴다 |
| `SaveRunB` | `SaveLiveB and SavedLampB == 'Charging' and SavedFaultB == 'NoFault' and not SavedNeedResetB` | 커넥터 B: 정전 직전에 충전하고 있었음. 첫 주기에만 쓴다 |
| `SchedOffA` | `pre(SchedHoldA) and (not SchedOnA or (PrioA and not PriorPrioA)) and not pre(StopHeldA)` | 커넥터 A: 예약된 충전을 기다리던 중에 이번 주기에 예약이 꺼지거나 우선이 새로 걸림(직전 주기의 `PrioA`는 거짓). 직전 주기에 정지(`StopOnA`)가 눌려 있었으면 거짓이다 |
| `SchedOffB` | `pre(SchedHoldB) and (not SchedOnB or (PrioB and not PriorPrioB)) and not pre(StopHeldB)` | 커넥터 B: 예약된 충전을 기다리던 중에 이번 주기에 예약이 꺼지거나 우선이 새로 걸림(직전 주기의 `PrioB`는 거짓). 직전 주기에 정지(`StopOnB`)가 눌려 있었으면 거짓이다 |
| `SchedWaitA` | `SchedOnA and SchedStartA != SchedEndA and (UserA != 0 or OwnerA != 0) and not SkipA and not RelayA and (CarA == 'Request' or (CarA == 'NotReady' and PriorLampA != 'Done'))` | 커넥터 A: 예약된 충전을 기다리고 있음. 예약이 켜져 있고, 시작 시각과 끝 시각이 다르고, 이 커넥터에 인증되었거나 기억해 둔 카드가 있고(이번 주기의 `UserA`나 `OwnerA`가 0이 아님), 이번 주기의 `SkipA`와 `RelayA`가 거짓이며, 차가 충전을 요구하거나, 차가 준비 안 됨이고 직전 주기에 완료를 표시하고 있지 않았다 |
| `SchedWaitB` | `SchedOnB and SchedStartB != SchedEndB and (UserB != 0 or OwnerB != 0) and not SkipB and not RelayB and (CarB == 'Request' or (CarB == 'NotReady' and PriorLampB != 'Done'))` | 커넥터 B: 예약된 충전을 기다리고 있음. 예약이 켜져 있고, 시작 시각과 끝 시각이 다르고, 이 커넥터에 인증되었거나 기억해 둔 카드가 있고(이번 주기의 `UserB`나 `OwnerB`가 0이 아님), 이번 주기의 `SkipB`와 `RelayB`가 거짓이며, 차가 충전을 요구하거나, 차가 준비 안 됨이고 직전 주기에 완료를 표시하고 있지 않았다 |
| `ShareA` | `min(PrioTopA if PrioA else PrioRestA, JoinCapA) if PrioOne else PairShare` | 커넥터 A: 두 대가 나눌 때 올리는 빠르기를 빼고 정한 이 커넥터의 몫. 한쪽에만 우선이 걸렸으면(`PrioOne`) 우선이 걸린 쪽은 `PrioTopA`, 아닌 쪽은 `PrioRestA`이고 둘 다 `JoinCapA`를 넘지 않는다. 아니면 `PairShare`이다 |
| `ShareB` | `min(PrioTopB if PrioB else PrioRestB, JoinCapB) if PrioOne else PairShare` | 커넥터 B: 두 대가 나눌 때 올리는 빠르기를 빼고 정한 이 커넥터의 몫. 한쪽에만 우선이 걸렸으면(`PrioOne`) 우선이 걸린 쪽은 `PrioTopB`, 아닌 쪽은 `PrioRestB`이고 둘 다 `JoinCapB`를 넘지 않는다. 아니면 `PairShare`이다 |
| `Sharing` | `(RelayA and RelayB) or (RelayA and JoinLeftB > ms(0) and JoinLeftB <= ms(1000)) or (RelayB and JoinLeftA > ms(0) and JoinLeftA <= ms(1000))` | 집의 여유를 두 대의 몫으로 나누는 주기. 두 릴레이가 모두 붙어 있거나, 한쪽 릴레이가 붙어 있고 다른 쪽이 1초 안에 붙을 차례이다(이번 주기의 `JoinLeft`가 0보다 크고 1000 이하) |
| `ShortNowA` | `min(pre(ShortTimeA) + ms(100), ms(600100)) if SunLackA else pre(ShortTimeA)` | 커넥터 A: 이번 주기까지 합친, 태양광이 모자란 채 이은 시간. `SunLackA`가 참이면 직전 주기의 `ShortTimeA`보다 100ms 큰 값(600100까지)이고, 아니면 직전 주기의 값 그대로이다 |
| `ShortNowB` | `min(pre(ShortTimeB) + ms(100), ms(600100)) if SunLackB else pre(ShortTimeB)` | 커넥터 B: 이번 주기까지 합친, 태양광이 모자란 채 이은 시간. `SunLackB`가 참이면 직전 주기의 `ShortTimeB`보다 100ms 큰 값(600100까지)이고, 아니면 직전 주기의 값 그대로이다 |
| `SkipNewA` | `StoppedA or (KnownA and (StopOnA or OverCutA or RestCancelA or CarA == 'Full' or (CarA == 'NotReady' and pre(RelayA))))` | 커넥터 A: 이번 주기에 충전이 끝날 까닭이 생김. 주인이 카드로 멈춘 차가 아직 다시 인증되지 않았거나(`StoppedA`), 카드가 있는 커넥터(`KnownA`)에서 다음 중 하나가 일어났다(카드가 없으면 어느 것도 해당하지 않는다). 정지(`StopOnA`)가 참이거나, 초과 전류로 끊거나, 요청이 취소되었거나(`RestCancel`), 차가 다 찼거나, 충전하던 차가 준비 안 됨으로 바뀌었다 |
| `SkipNewB` | `StoppedB or (KnownB and (StopOnB or OverCutB or RestCancelB or CarB == 'Full' or (CarB == 'NotReady' and pre(RelayB))))` | 커넥터 B: 이번 주기에 충전이 끝날 까닭이 생김. 주인이 카드로 멈춘 차가 아직 다시 인증되지 않았거나(`StoppedB`), 카드가 있는 커넥터(`KnownB`)에서 다음 중 하나가 일어났다(카드가 없으면 어느 것도 해당하지 않는다). 정지(`StopOnB`)가 참이거나, 초과 전류로 끊거나, 요청이 취소되었거나(`RestCancel`), 차가 다 찼거나, 충전하던 차가 준비 안 됨으로 바뀌었다 |
| `SkipPressA` | `StopPressA and KnownA` | 커넥터 A: 카드가 있는 커넥터에서 정지를 새로 누름. 예약 시간 밖이면 다가오는 예약을 건너뛰라는 뜻이다 |
| `SkipPressB` | `StopPressB and KnownB` | 커넥터 B: 카드가 있는 커넥터에서 정지를 새로 누름. 예약 시간 밖이면 다가오는 예약을 건너뛰라는 뜻이다 |
| `SlotA` | `(Clock >= SchedStartA and Clock < SchedEndA) if SchedStartA <= SchedEndA else (Clock >= SchedStartA or Clock < SchedEndA)` | 커넥터 A: 현재 시각이 예약한 시각 사이임. 시작 시각이 된 1분부터 끝 시각이 되기 바로 전 1분까지이고, 끝 시각은 들어가지 않는다. 시작 시각이 끝 시각보다 크면 자정을 넘기는 시간이다. 시작 시각과 끝 시각이 같으면 늘 거짓이다 |
| `SlotB` | `(Clock >= SchedStartB and Clock < SchedEndB) if SchedStartB <= SchedEndB else (Clock >= SchedStartB or Clock < SchedEndB)` | 커넥터 B: 현재 시각이 예약한 시각 사이임. 시작 시각이 된 1분부터 끝 시각이 되기 바로 전 1분까지이고, 끝 시각은 들어가지 않는다. 시작 시각이 끝 시각보다 크면 자정을 넘기는 시간이다. 시작 시각과 끝 시각이 같으면 늘 거짓이다 |
| `SpareOk` | `SolarSpare >= dA(60)` | 태양광에서 남는 전류가 6A 이상임. 딱 6A도 참이다 |
| `SpareTwo` | `SolarSpare >= min(Room, dA(120))` | 태양광에서 남는 전류가 두 대에 필요한 만큼 있음. 필요한 만큼은 12A이고, `Room`이 12A보다 작으면 `Room`이다 |
| `SplitRampA` | `pre(OfferA) if HoldUpA else OwnRampA` | 커넥터 A: 한쪽에만 우선이 걸렸을 때 이 커넥터의 허용 전류를 이번 주기에 올릴 수 있는 상한. `HoldUpA`가 참이면 직전 주기의 `OfferA`, 아니면 `OwnRampA`이다 |
| `SplitRampB` | `pre(OfferB) if HoldUpB else OwnRampB` | 커넥터 B: 한쪽에만 우선이 걸렸을 때 이 커넥터의 허용 전류를 이번 주기에 올릴 수 있는 상한. `HoldUpB`가 참이면 직전 주기의 `OfferB`, 아니면 `OwnRampB`이다 |
| `StartBindA` | `StartUseA and PluggedNotFullA and HeldUserA == 0 and CardLive != 0 and not ExpireA` | 커넥터 A: 대어 둔 카드가 시작 버튼으로 이 커넥터의 것이 됨. 차가 꽂혀 있고 다 차지 않았고, 인증된 카드가 없고, 쓸 수 있는 카드가 있다. 두 커넥터에서 같은 주기에 시작을 누르면 두 커넥터가 모두 이 카드로 인증된다. `ExpireA`가 참인 주기에는 거짓이다 |
| `StartBindB` | `StartUseB and PluggedNotFullB and HeldUserB == 0 and CardLive != 0 and not ExpireB` | 커넥터 B: 대어 둔 카드가 시작 버튼으로 이 커넥터의 것이 됨. 차가 꽂혀 있고 다 차지 않았고, 인증된 카드가 없고, 쓸 수 있는 카드가 있다. 두 커넥터에서 같은 주기에 시작을 누르면 두 커넥터가 모두 이 카드로 인증된다. `ExpireB`가 참인 주기에는 거짓이다 |
| `StartNewA` | `StartPressA or AutoA or SchedOffA` | 커넥터 A: 이번 주기에 시작을 새로 눌렀거나, 예약 때문에 충전을 원하거나, 예약된 충전을 기다리던 중에 예약이 꺼지거나 우선이 걸렸음 |
| `StartNewB` | `StartPressB or AutoB or SchedOffB` | 커넥터 B: 이번 주기에 시작을 새로 눌렀거나, 예약 때문에 충전을 원하거나, 예약된 충전을 기다리던 중에 예약이 꺼지거나 우선이 걸렸음 |
| `StartPressA` | `StartBtnA and not pre(StartHeldA)` | 커넥터 A: 시작 버튼을 새로 누름. 직전 주기에는 눌려 있지 않았고 이번 주기에 눌려 있다 |
| `StartPressB` | `StartBtnB and not pre(StartHeldB)` | 커넥터 B: 시작 버튼을 새로 누름. 직전 주기에는 눌려 있지 않았고 이번 주기에 눌려 있다 |
| `StartReqA` | `UserA != 0 and not StopOnA and not OverCutA and not ClosedA and (StartUseA or SchedOffA)` | 커넥터 A: 시작 요청. 이 커넥터에 인증된 카드가 있고, 정지(`StopOnA`)가 거짓이고, 초과 전류로 끊는 주기도 예약 시간 밖(`Closed`)도 아닌데, 시작 버튼을 썼거나(`StartUseA`) 예약된 충전을 기다리던 중에 예약이 꺼지거나 우선이 걸렸다(`SchedOffA`) |
| `StartReqB` | `UserB != 0 and not StopOnB and not OverCutB and not ClosedB and (StartUseB or SchedOffB)` | 커넥터 B: 시작 요청. 이 커넥터에 인증된 카드가 있고, 정지(`StopOnB`)가 거짓이고, 초과 전류로 끊는 주기도 예약 시간 밖(`Closed`)도 아닌데, 시작 버튼을 썼거나(`StartUseB`) 예약된 충전을 기다리던 중에 예약이 꺼지거나 우선이 걸렸다(`SchedOffB`) |
| `StartUseA` | `StartBtnA and not StopOnA and (StartPressA or (pre(StopHeldA) and pre(HoldLiveA)))` | 커넥터 A: 시작 버튼을 쓰는 주기. 정지(`StopOnA`)가 거짓이고 시작이 눌려 있으며, 시작을 이번 주기에 새로 눌렀거나, 정지를 이번 주기에 떼었고 직전 주기의 `HoldLiveA`가 참이었다. 카드가 있는지는 따지지 않는다 |
| `StartUseB` | `StartBtnB and not StopOnB and (StartPressB or (pre(StopHeldB) and pre(HoldLiveB)))` | 커넥터 B: 시작 버튼을 쓰는 주기. 정지(`StopOnB`)가 거짓이고 시작이 눌려 있으며, 시작을 이번 주기에 새로 눌렀거나, 정지를 이번 주기에 떼었고 직전 주기의 `HoldLiveB`가 참이었다. 카드가 있는지는 따지지 않는다 |
| `StayA` | `pre(RelayA) and WantA and GoOkA` | 커넥터 A: 직전 주기에 충전 중이었고 이번 주기에도 계속 충전함 |
| `StayB` | `pre(RelayB) and WantB and GoOkB` | 커넥터 B: 직전 주기에 충전 중이었고 이번 주기에도 계속 충전함 |
| `StopOnA` | `StopBtnA and not PriorLockA` | 커넥터 A: 듣는 정지. 정지 버튼이 눌려 있고 직전 주기에 커넥터가 잠겨 있지 않았다. 잠긴 커넥터에서는 정지를 눌러도 거짓이다 |
| `StopOnB` | `StopBtnB and not PriorLockB` | 커넥터 B: 듣는 정지. 정지 버튼이 눌려 있고 직전 주기에 커넥터가 잠겨 있지 않았다. 잠긴 커넥터에서는 정지를 눌러도 거짓이다 |
| `StopPressA` | `StopOnA and not pre(StopHeldA)` | 커넥터 A: 듣는 정지(`StopOnA`)를 새로 누름. 직전 주기에는 눌려 있지 않았고 이번 주기에 눌려 있다 |
| `StopPressB` | `StopOnB and not pre(StopHeldB)` | 커넥터 B: 듣는 정지(`StopOnB`)를 새로 누름. 직전 주기에는 눌려 있지 않았고 이번 주기에 눌려 있다 |
| `SunBoth` | `SunModeA and SunModeB` | 두 커넥터가 모두 태양광에 맞추어야 함. 충전하고 있는지는 따지지 않는다 |
| `SunCandA` | `WantA and FaultA == 'NoFault' and not BackHoldA and (not PriorPausedA or (RoomOk and pre(RoomTimeA) + ms(100) >= ms(10000) and SunTimeA >= ms(60000) and (not pre(LongRestA) or pre(PauseAgeA) + ms(100) >= ms(300000))))` | 커넥터 A: 태양광에 맞추는 커넥터가 충전하려고 함(태양광에 맞추는 커넥터에만 쓴다). 충전을 원하고 고장이 없고 정전에서 돌아온 뒤 5분을 기다리는 중(`BackHoldA`)이 아니며, 쉬던 중이었다면 이번 주기로 여유가 10초, 쓸 태양광이 60초 이어졌고, 1시간 안에 충전하다가 쉰 세 번째이거나 그 뒤이면 쉬기 시작한 지 5분도 지났다 |
| `SunCandB` | `WantB and FaultB == 'NoFault' and not BackHoldB and (not PriorPausedB or (RoomOk and pre(RoomTimeB) + ms(100) >= ms(10000) and SunTimeB >= ms(60000) and (not pre(LongRestB) or pre(PauseAgeB) + ms(100) >= ms(300000))))` | 커넥터 B: 태양광에 맞추는 커넥터가 충전하려고 함(태양광에 맞추는 커넥터에만 쓴다). 충전을 원하고 고장이 없고 정전에서 돌아온 뒤 5분을 기다리는 중(`BackHoldB`)이 아니며, 쉬던 중이었다면 이번 주기로 여유가 10초, 쓸 태양광이 60초 이어졌고, 1시간 안에 충전하다가 쉰 세 번째이거나 그 뒤이면 쉬기 시작한 지 5분도 지났다 |
| `SunCapA` | `min(max(SolarSpare, dA(60)), dA(320)) if SunModeA else dA(320)` | 커넥터 A: 혼자 충전할 때 태양광 때문에 생기는 허용 전류의 상한. 태양광에 맞추면 `SolarSpare`와 60(6A) 가운데 큰 값이고 320을 넘지 않으며, 아니면 상한이 없다는 뜻의 320이다 |
| `SunCapB` | `min(max(SolarSpare, dA(60)), dA(320)) if SunModeB else dA(320)` | 커넥터 B: 혼자 충전할 때 태양광 때문에 생기는 허용 전류의 상한. 태양광에 맞추면 `SolarSpare`와 60(6A) 가운데 큰 값이고 320을 넘지 않으며, 아니면 상한이 없다는 뜻의 320이다 |
| `SunEnoughA` | `SpareOk and (not SunRivalA or SpareTwo)` | 커넥터 A: 이 커넥터가 쓸 태양광이 넉넉함. 남는 태양광이 6A 이상이고, 나누어 쓸 상대(`SunRivalA`)가 있으면 두 대에 필요한 만큼(`SpareTwo`) 있다 |
| `SunEnoughB` | `SpareOk and (not SunRivalB or SpareTwo)` | 커넥터 B: 이 커넥터가 쓸 태양광이 넉넉함. 남는 태양광이 6A 이상이고, 나누어 쓸 상대(`SunRivalB`)가 있으면 두 대에 필요한 만큼(`SpareTwo`) 있다 |
| `SunLackA` | `pre(RelayA) and SunModeA and not SunEnoughA` | 커넥터 A: 태양광에 맞추어 충전하던 중에 쓸 태양광이 모자람. 직전 주기에 충전 중이었고 `SunModeA`가 참인데 이번 주기에 `SunEnoughA`가 거짓이다 |
| `SunLackB` | `pre(RelayB) and SunModeB and not SunEnoughB` | 커넥터 B: 태양광에 맞추어 충전하던 중에 쓸 태양광이 모자람. 직전 주기에 충전 중이었고 `SunModeB`가 참인데 이번 주기에 `SunEnoughB`가 거짓이다 |
| `SunModeA` | `SolarOnA and not PrioA and not (SchedOnA and WindowA)` | 커넥터 A: 남는 태양광에 맞추어야 함. 태양광 모드가 켜져 있고, 우선이 걸려 있지 않고, 예약이 켜진 채 예약 시간 안인 때가 아니다 |
| `SunModeB` | `SolarOnB and not PrioB and not (SchedOnB and WindowB)` | 커넥터 B: 남는 태양광에 맞추어야 함. 태양광 모드가 켜져 있고, 우선이 걸려 있지 않고, 예약이 켜진 채 예약 시간 안인 때가 아니다 |
| `SunOkA` | `not SunModeA or SunEnoughA or (pre(RelayA) and ShortNowA <= ms(600000)) or (pre(RelayA) and SpareOk and ShortNowB > ms(600000))` | 커넥터 A: 태양광 때문에 기다리지 않아도 됨. 태양광에 맞추지 않거나, 쓸 태양광이 넉넉하거나, 직전 주기에 충전 중이었고 모자란 채 이은 시간이 합쳐서 10분 이하이다. 딱 10분도 참이다. 충전하고 있지 않던 차에는 10분을 주지 않는다. 직전 주기에 충전 중이었고 남는 태양광이 6A 이상인데 B의 10분이 다 되어 B가 멈출 때에도 참이다. 두 대의 10분이 같은 주기에 다 되면 A만 남긴다 |
| `SunOkB` | `not SunModeB or SunEnoughB or (pre(RelayB) and ShortNowB <= ms(600000))` | 커넥터 B: 태양광 때문에 기다리지 않아도 됨. 태양광에 맞추지 않거나, 쓸 태양광이 넉넉하거나, 직전 주기에 충전 중이었고 모자란 채 이은 시간이 합쳐서 10분 이하이다. 딱 10분도 참이다. 충전하고 있지 않던 차에는 10분을 주지 않는다 |
| `SunRivalA` | `SunBoth and pre(RelayB) and WantB and FaultB == 'NoFault'` | 커넥터 A: 남는 태양광을 나누어 써야 할 상대가 있음. 두 커넥터가 모두 태양광에 맞추고, 상대 커넥터가 직전 주기에 충전 중이었으며 이번 주기에도 충전을 원하고 고장이 없다 |
| `SunRivalB` | `SunBoth and ((pre(RelayA) and WantA and FaultA == 'NoFault') or (not pre(RelayB) and SunCandA))` | 커넥터 B: 남는 태양광을 나누어 써야 할 상대가 있음. 두 커넥터가 모두 태양광에 맞추고, 상대 커넥터가 직전 주기에 충전 중이었으며 이번 주기에도 충전을 원하고 고장이 없다. B가 충전 중이 아니었으면 이번 주기에 A가 충전할 수 있을 때도 그렇게 보아, 한 대만 쓸 수 있는 태양광은 A가 먼저 쓴다 |
| `SunWaitA` | `SunModeA and (not SunEnoughA or (PriorPausedA and SunTimeA < ms(60000)))` | 커넥터 A: 태양광이 모자라 기다려야 함. 태양광에 맞추어야 하는데 쓸 태양광이 넉넉하지 않거나(`SunEnoughA`가 거짓), 직전 주기부터 쉬고 있었고 넉넉해진 지 60초가 되지 않았다. 태양광은 넉넉한데 다른 까닭으로 막 쉬기 시작한 주기에는 거짓이다. 집의 여유나 고장도 함께 모자란지는 따지지 않는다 |
| `SunWaitB` | `SunModeB and (not SunEnoughB or (PriorPausedB and SunTimeB < ms(60000)))` | 커넥터 B: 태양광이 모자라 기다려야 함. 태양광에 맞추어야 하는데 쓸 태양광이 넉넉하지 않거나(`SunEnoughB`가 거짓), 직전 주기부터 쉬고 있었고 넉넉해진 지 60초가 되지 않았다. 태양광은 넉넉한데 다른 까닭으로 막 쉬기 시작한 주기에는 거짓이다. 집의 여유나 고장도 함께 모자란지는 따지지 않는다 |
| `UsablePressA` | `StartPressA and not (StopOnA and pre(NeedPressA))` | 커넥터 A: 시작을 새로 눌렀고, 듣는 정지(`StopOnA`)를 누르고 있는 동안이라면 직전 주기의 `NeedPressA`가 거짓이었음 |
| `UsablePressB` | `StartPressB and not (StopOnB and pre(NeedPressB))` | 커넥터 B: 시작을 새로 눌렀고, 듣는 정지(`StopOnB`)를 누르고 있는 동안이라면 직전 주기의 `NeedPressB`가 거짓이었음 |
| `WaitDueA` | `pre(PendingA) and pre(WaitTimeA) + ms(100) >= ms(60000)` | 커넥터 A: 기다리던 시작 요청을 받은 지 이번 주기로 60초가 됨 |
| `WaitDueB` | `pre(PendingB) and pre(WaitTimeB) + ms(100) >= ms(60000)` | 커넥터 B: 기다리던 시작 요청을 받은 지 이번 주기로 60초가 됨 |
| `WindowA` | `SlotA or ExtraNowA > minute(0)` | 커넥터 A: 예약 시간 안임. 현재 시각이 예약한 시각 사이이거나(`SlotA`), 정전 때 예약 시간 안에서 충전하고 있던 차가 정전된 시간만큼 끝 시각을 넘겨 더 충전해도 되는 동안(`ExtraNowA`가 0보다 큼)이다. 예약이 켜졌는지는 따지지 않는다 |
| `WindowB` | `SlotB or ExtraNowB > minute(0)` | 커넥터 B: 예약 시간 안임. 현재 시각이 예약한 시각 사이이거나(`SlotB`), 정전 때 예약 시간 안에서 충전하고 있던 차가 정전된 시간만큼 끝 시각을 넘겨 더 충전해도 되는 동안(`ExtraNowB`가 0보다 큼)이다. 예약이 켜졌는지는 따지지 않는다 |
| `YieldA` | `not PrioA and not SunModeA and RoomOk and Room < dA(120) and SpareOk and SunModeB and SunCandB and (pre(RelayB) or RefillNowB == ms(0) or not pre(RelayA))` | 커넥터 A: 태양광에 맞추는 상대 커넥터에 양보해 쉬어야 함. 이 커넥터에 우선이 걸려 있지 않고 태양광에 맞추지 않고(예약 시간 안이어도 같다), `Room`이 6A 이상 12A 미만이고 남는 태양광이 6A 이상인데, 태양광에 맞추는 상대 커넥터가 지금 충전할 수 있다. 다 찼던 상대가 10분을 기다리는 동안에는 충전하던 이 커넥터가 양보하지 않는다 |
| `YieldB` | `not PrioB and not SunModeB and RoomOk and Room < dA(120) and SpareOk and SunModeA and SunCandA and (pre(RelayA) or RefillNowA == ms(0) or not pre(RelayB))` | 커넥터 B: 태양광에 맞추는 상대 커넥터에 양보해 쉬어야 함. 이 커넥터에 우선이 걸려 있지 않고 태양광에 맞추지 않고(예약 시간 안이어도 같다), `Room`이 6A 이상 12A 미만이고 남는 태양광이 6A 이상인데, 태양광에 맞추는 상대 커넥터가 지금 충전할 수 있다. 다 찼던 상대가 10분을 기다리는 동안에는 충전하던 이 커넥터가 양보하지 않는다 |

## 열거형

### CarState

차의 상태. 괄호 안은 코드의 값이다

| 값 | 설명 |
|---|---|
| `NoCar` | (0) 차 없음 |
| `NotReady` | (1) 꽂혀 있으나 아직 전기를 받을 준비가 안 됨 |
| `Request` | (2) 충전을 요구함 |
| `Full` | (3) 다 참 |

### CardMsgState

카드 리더의 안내. 괄호 안은 코드의 값이다

| 값 | 설명 |
|---|---|
| `NoMsg` | (0) 없음 |
| `Accepted` | (1) 카드를 받아들임 |
| `Refused` | (2) 카드를 거절함 |

### FaultKind

고장 표시. 괄호 안은 코드의 값이다

| 값 | 설명 |
|---|---|
| `NoFault` | (0) 없음 |
| `Leaking` | (1) 누설 |
| `Overheated` | (2) 과열 |

### LampState

표시등의 표시. 괄호 안은 코드의 값이다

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
| AtStart | 말하고 있는 커넥터의 값. 커넥터 A는 `AtStartA`, 커넥터 B는 `AtStartB` |
| AuthAge | 말하고 있는 커넥터의 값. 커넥터 A는 `AuthAgeA`, 커넥터 B는 `AuthAgeB` |
| Auto | 말하고 있는 커넥터의 값. 커넥터 A는 `AutoA`, 커넥터 B는 `AutoB` |
| Back | 말하고 있는 커넥터의 값. 커넥터 A는 `BackA`, 커넥터 B는 `BackB` |
| BackHold | 말하고 있는 커넥터의 값. 커넥터 A는 `BackHoldA`, 커넥터 B는 `BackHoldB` |
| BeenFull | 말하고 있는 커넥터의 값. 커넥터 A는 `BeenFullA`, 커넥터 B는 `BeenFullB` |
| BeenOn | 말하고 있는 커넥터의 값. 커넥터 A는 `BeenOnA`, 커넥터 B는 `BeenOnB` |
| Cable | 말하고 있는 커넥터의 값. 커넥터 A는 `CableA`, 커넥터 B는 `CableB` |
| Cap | 말하고 있는 커넥터의 값. 커넥터 A는 `CapA`, 커넥터 B는 `CapB` |
| Car | 말하고 있는 커넥터의 값. 커넥터 A는 `CarA`, 커넥터 B는 `CarB` |
| CardBind | 말하고 있는 커넥터의 값. 커넥터 A는 `CardBindA`, 커넥터 B는 `CardBindB` |
| CardOk | 말하고 있는 커넥터의 값. 커넥터 A는 `CardOkA`, 커넥터 B는 `CardOkB` |
| CardStop | 말하고 있는 커넥터의 값. 커넥터 A는 `CardStopA`, 커넥터 B는 `CardStopB` |
| Cause | 말하고 있는 커넥터의 값. 커넥터 A는 `CauseA`, 커넥터 B는 `CauseB` |
| ChargeRest | 말하고 있는 커넥터의 값. 커넥터 A는 `ChargeRestA`, 커넥터 B는 `ChargeRestB` |
| ClearTime | 말하고 있는 커넥터의 값. 커넥터 A는 `ClearTimeA`, 커넥터 B는 `ClearTimeB` |
| Closed | 말하고 있는 커넥터의 값. 커넥터 A는 `ClosedA`, 커넥터 B는 `ClosedB` |
| CutOpen | 말하고 있는 커넥터의 값. 커넥터 A는 `CutOpenA`, 커넥터 B는 `CutOpenB` |
| CutOther | 말하고 있는 커넥터의 값. 커넥터 A는 `CutOtherA`, 커넥터 B는 `CutOtherB` |
| EndLeft | 말하고 있는 커넥터의 값. 커넥터 A는 `EndLeftA`, 커넥터 B는 `EndLeftB` |
| EndedOther | 말하고 있는 커넥터의 값. 커넥터 A는 `EndedOtherA`, 커넥터 B는 `EndedOtherB` |
| Expire | 말하고 있는 커넥터의 값. 커넥터 A는 `ExpireA`, 커넥터 B는 `ExpireB` |
| Extra | 말하고 있는 커넥터의 값. 커넥터 A는 `ExtraA`, 커넥터 B는 `ExtraB` |
| ExtraNow | 말하고 있는 커넥터의 값. 커넥터 A는 `ExtraNowA`, 커넥터 B는 `ExtraNowB` |
| Fault | 말하고 있는 커넥터의 값. 커넥터 A는 `FaultA`, 커넥터 B는 `FaultB` |
| FaultCount | 말하고 있는 커넥터의 값. 커넥터 A는 `FaultCountA`, 커넥터 B는 `FaultCountB` |
| FaultEnd | 말하고 있는 커넥터의 값. 커넥터 A는 `FaultEndA`, 커넥터 B는 `FaultEndB` |
| FaultNew | 말하고 있는 커넥터의 값. 커넥터 A는 `FaultNewA`, 커넥터 B는 `FaultNewB` |
| Give | 말하고 있는 커넥터의 값. 커넥터 A는 `GiveA`, 커넥터 B는 `GiveB` |
| GoOk | 말하고 있는 커넥터의 값. 커넥터 A는 `GoOkA`, 커넥터 B는 `GoOkB` |
| HeatLow | 말하고 있는 커넥터의 값. 커넥터 A는 `HeatLowA`, 커넥터 B는 `HeatLowB` |
| HeatTop | 말하고 있는 커넥터의 값. 커넥터 A는 `HeatTopA`, 커넥터 B는 `HeatTopB` |
| HeldUser | 말하고 있는 커넥터의 값. 커넥터 A는 `HeldUserA`, 커넥터 B는 `HeldUserB` |
| HoldLive | 말하고 있는 커넥터의 값. 커넥터 A는 `HoldLiveA`, 커넥터 B는 `HoldLiveB` |
| HoldUp | 말하고 있는 커넥터의 값. 커넥터 A는 `HoldUpA`, 커넥터 B는 `HoldUpB` |
| Hot | 말하고 있는 커넥터의 값. 커넥터 A는 `HotA`, 커넥터 B는 `HotB` |
| HotCap | 말하고 있는 커넥터의 값. 커넥터 A는 `HotCapA`, 커넥터 B는 `HotCapB` |
| JoinBack | 말하고 있는 커넥터의 값. 커넥터 A는 `JoinBackA`, 커넥터 B는 `JoinBackB` |
| JoinCap | 말하고 있는 커넥터의 값. 커넥터 A는 `JoinCapA`, 커넥터 B는 `JoinCapB` |
| JoinHold | 말하고 있는 커넥터의 값. 커넥터 A는 `JoinHoldA`, 커넥터 B는 `JoinHoldB` |
| JoinKeep | 말하고 있는 커넥터의 값. 커넥터 A는 `JoinKeepA`, 커넥터 B는 `JoinKeepB` |
| JoinLeft | 말하고 있는 커넥터의 값. 커넥터 A는 `JoinLeftA`, 커넥터 B는 `JoinLeftB` |
| JoinNew | 말하고 있는 커넥터의 값. 커넥터 A는 `JoinNewA`, 커넥터 B는 `JoinNewB` |
| JoinRefill | 말하고 있는 커넥터의 값. 커넥터 A는 `JoinRefillA`, 커넥터 B는 `JoinRefillB` |
| JustLowered | 말하고 있는 커넥터의 값. 커넥터 A는 `JustLoweredA`, 커넥터 B는 `JustLoweredB` |
| Keep | 말하고 있는 커넥터의 값. 커넥터 A는 `KeepA`, 커넥터 B는 `KeepB` |
| Known | 말하고 있는 커넥터의 값. 커넥터 A는 `KnownA`, 커넥터 B는 `KnownB` |
| Lamp | 말하고 있는 커넥터의 값. 커넥터 A는 `LampA`, 커넥터 B는 `LampB` |
| Leak | 말하고 있는 커넥터의 값. 커넥터 A는 `LeakA`, 커넥터 B는 `LeakB` |
| Level | 말하고 있는 커넥터의 값. 커넥터 A는 `LevelA`, 커넥터 B는 `LevelB` |
| Lock | 말하고 있는 커넥터의 값. 커넥터 A는 `LockA`, 커넥터 B는 `LockB` |
| LockWait | 말하고 있는 커넥터의 값. 커넥터 A는 `LockWaitA`, 커넥터 B는 `LockWaitB` |
| LongRest | 말하고 있는 커넥터의 값. 커넥터 A는 `LongRestA`, 커넥터 B는 `LongRestB` |
| LowerAge | 말하고 있는 커넥터의 값. 커넥터 A는 `LowerAgeA`, 커넥터 B는 `LowerAgeB` |
| Meas | 말하고 있는 커넥터의 값. 커넥터 A는 `MeasA`, 커넥터 B는 `MeasB` |
| MissNow | 말하고 있는 커넥터의 값. 커넥터 A는 `MissNowA`, 커넥터 B는 `MissNowB` |
| Missed | 말하고 있는 커넥터의 값. 커넥터 A는 `MissedA`, 커넥터 B는 `MissedB` |
| NeedPress | 말하고 있는 커넥터의 값. 커넥터 A는 `NeedPressA`, 커넥터 B는 `NeedPressB` |
| NeedReset | 말하고 있는 커넥터의 값. 커넥터 A는 `NeedResetA`, 커넥터 B는 `NeedResetB` |
| Offer | 말하고 있는 커넥터의 값. 커넥터 A는 `OfferA`, 커넥터 B는 `OfferB` |
| OverCut | 말하고 있는 커넥터의 값. 커넥터 A는 `OverCutA`, 커넥터 B는 `OverCutB` |
| OverDraw | 말하고 있는 커넥터의 값. 커넥터 A는 `OverDrawA`, 커넥터 B는 `OverDrawB` |
| OverNow | 말하고 있는 커넥터의 값. 커넥터 A는 `OverNowA`, 커넥터 B는 `OverNowB` |
| OverTime | 말하고 있는 커넥터의 값. 커넥터 A는 `OverTimeA`, 커넥터 B는 `OverTimeB` |
| OwnRamp | 말하고 있는 커넥터의 값. 커넥터 A는 `OwnRampA`, 커넥터 B는 `OwnRampB` |
| Owner | 말하고 있는 커넥터의 값. 커넥터 A는 `OwnerA`, 커넥터 B는 `OwnerB` |
| OwnerBind | 말하고 있는 커넥터의 값. 커넥터 A는 `OwnerBindA`, 커넥터 B는 `OwnerBindB` |
| PauseAge | 말하고 있는 커넥터의 값. 커넥터 A는 `PauseAgeA`, 커넥터 B는 `PauseAgeB` |
| Paused | 말하고 있는 커넥터의 값. 커넥터 A는 `PausedA`, 커넥터 B는 `PausedB` |
| Pending | 말하고 있는 커넥터의 값. 커넥터 A는 `PendingA`, 커넥터 B는 `PendingB` |
| PluggedNotFull | 말하고 있는 커넥터의 값. 커넥터 A는 `PluggedNotFullA`, 커넥터 B는 `PluggedNotFullB` |
| PreWait | 말하고 있는 커넥터의 값. 커넥터 A는 `PreWaitA`, 커넥터 B는 `PreWaitB` |
| PrevPauseAge | 말하고 있는 커넥터의 값. 커넥터 A는 `PrevPauseAgeA`, 커넥터 B는 `PrevPauseAgeB` |
| PrevWindow | 말하고 있는 커넥터의 값. 커넥터 A는 `PrevWindowA`, 커넥터 B는 `PrevWindowB` |
| Prio | 말하고 있는 커넥터의 값. 커넥터 A는 `PrioA`, 커넥터 B는 `PrioB` |
| PrioBtn | 말하고 있는 커넥터의 값. 커넥터 A는 `PrioBtnA`, 커넥터 B는 `PrioBtnB` |
| PrioCand | 말하고 있는 커넥터의 값. 커넥터 A는 `PrioCandA`, 커넥터 B는 `PrioCandB` |
| PrioHeld | 말하고 있는 커넥터의 값. 커넥터 A는 `PrioHeldA`, 커넥터 B는 `PrioHeldB` |
| PrioKeep | 말하고 있는 커넥터의 값. 커넥터 A는 `PrioKeepA`, 커넥터 B는 `PrioKeepB` |
| PrioLive | 말하고 있는 커넥터의 값. 커넥터 A는 `PrioLiveA`, 커넥터 B는 `PrioLiveB` |
| PrioNow | 말하고 있는 커넥터의 값. 커넥터 A는 `PrioNowA`, 커넥터 B는 `PrioNowB` |
| PrioPress | 말하고 있는 커넥터의 값. 커넥터 A는 `PrioPressA`, 커넥터 B는 `PrioPressB` |
| PrioRest | 말하고 있는 커넥터의 값. 커넥터 A는 `PrioRestA`, 커넥터 B는 `PrioRestB` |
| PrioTake | 말하고 있는 커넥터의 값. 커넥터 A는 `PrioTakeA`, 커넥터 B는 `PrioTakeB` |
| PrioTop | 말하고 있는 커넥터의 값. 커넥터 A는 `PrioTopA`, 커넥터 B는 `PrioTopB` |
| Prior | 이름이 `Prior`로 시작하는 정의식. 그 뒤의 이름을 가진 신호의 직전 주기의 값이고, 전원이 들어온 첫 주기에는 직전 값이 없으므로 정전 직전의 기록에서 정한 값이다. 문장에서 직전 주기의 값이라고 한 것은 이런 신호이면 이 값을 말한다 |
| PriorBack | 말하고 있는 커넥터의 값. 커넥터 A는 `PriorBackA`, 커넥터 B는 `PriorBackB` |
| PriorBeenFull | 말하고 있는 커넥터의 값. 커넥터 A는 `PriorBeenFullA`, 커넥터 B는 `PriorBeenFullB` |
| PriorBeenOn | 말하고 있는 커넥터의 값. 커넥터 A는 `PriorBeenOnA`, 커넥터 B는 `PriorBeenOnB` |
| PriorExtra | 말하고 있는 커넥터의 값. 커넥터 A는 `PriorExtraA`, 커넥터 B는 `PriorExtraB` |
| PriorFault | 말하고 있는 커넥터의 값. 커넥터 A는 `PriorFaultA`, 커넥터 B는 `PriorFaultB` |
| PriorFaultCount | 말하고 있는 커넥터의 값. 커넥터 A는 `PriorFaultCountA`, 커넥터 B는 `PriorFaultCountB` |
| PriorLamp | 말하고 있는 커넥터의 값. 커넥터 A는 `PriorLampA`, 커넥터 B는 `PriorLampB` |
| PriorLock | 말하고 있는 커넥터의 값. 커넥터 A는 `PriorLockA`, 커넥터 B는 `PriorLockB` |
| PriorMissed | 말하고 있는 커넥터의 값. 커넥터 A는 `PriorMissedA`, 커넥터 B는 `PriorMissedB` |
| PriorNeedReset | 말하고 있는 커넥터의 값. 커넥터 A는 `PriorNeedResetA`, 커넥터 B는 `PriorNeedResetB` |
| PriorOwner | 말하고 있는 커넥터의 값. 커넥터 A는 `PriorOwnerA`, 커넥터 B는 `PriorOwnerB` |
| PriorPaused | 말하고 있는 커넥터의 값. 커넥터 A는 `PriorPausedA`, 커넥터 B는 `PriorPausedB` |
| PriorPrio | 말하고 있는 커넥터의 값. 커넥터 A는 `PriorPrioA`, 커넥터 B는 `PriorPrioB` |
| PriorSkip | 말하고 있는 커넥터의 값. 커넥터 A는 `PriorSkipA`, 커넥터 B는 `PriorSkipB` |
| PriorUser | 말하고 있는 커넥터의 값. 커넥터 A는 `PriorUserA`, 커넥터 B는 `PriorUserB` |
| PriorWasOpen | 말하고 있는 커넥터의 값. 커넥터 A는 `PriorWasOpenA`, 커넥터 B는 `PriorWasOpenB` |
| Ramp | 말하고 있는 커넥터의 값. 커넥터 A는 `RampA`, 커넥터 B는 `RampB` |
| Ready | 말하고 있는 커넥터의 값. 커넥터 A는 `ReadyA`, 커넥터 B는 `ReadyB` |
| RefillKeep | 말하고 있는 커넥터의 값. 커넥터 A는 `RefillKeepA`, 커넥터 B는 `RefillKeepB` |
| RefillLeft | 말하고 있는 커넥터의 값. 커넥터 A는 `RefillLeftA`, 커넥터 B는 `RefillLeftB` |
| RefillNow | 말하고 있는 커넥터의 값. 커넥터 A는 `RefillNowA`, 커넥터 B는 `RefillNowB` |
| Relay | 말하고 있는 커넥터의 값. 커넥터 A는 `RelayA`, 커넥터 B는 `RelayB` |
| RestCancel | 말하고 있는 커넥터의 값. 커넥터 A는 `RestCancelA`, 커넥터 B는 `RestCancelB` |
| RestDone | 말하고 있는 커넥터의 값. 커넥터 A는 `RestDoneA`, 커넥터 B는 `RestDoneB` |
| RestKeep | 말하고 있는 커넥터의 값. 커넥터 A는 `RestKeepA`, 커넥터 B는 `RestKeepB` |
| RestStart | 말하고 있는 커넥터의 값. 커넥터 A는 `RestStartA`, 커넥터 B는 `RestStartB` |
| ResumeNow | 말하고 있는 커넥터의 값. 커넥터 A는 `ResumeNowA`, 커넥터 B는 `ResumeNowB` |
| ResumeOk | 말하고 있는 커넥터의 값. 커넥터 A는 `ResumeOkA`, 커넥터 B는 `ResumeOkB` |
| Rising | 말하고 있는 커넥터의 값. 커넥터 A는 `RisingA`, 커넥터 B는 `RisingB` |
| RoomTime | 말하고 있는 커넥터의 값. 커넥터 A는 `RoomTimeA`, 커넥터 B는 `RoomTimeB` |
| SameSlot | 말하고 있는 커넥터의 값. 커넥터 A는 `SameSlotA`, 커넥터 B는 `SameSlotB` |
| SaveDone | 말하고 있는 커넥터의 값. 커넥터 A는 `SaveDoneA`, 커넥터 B는 `SaveDoneB` |
| SaveLive | 말하고 있는 커넥터의 값. 커넥터 A는 `SaveLiveA`, 커넥터 B는 `SaveLiveB` |
| SaveRun | 말하고 있는 커넥터의 값. 커넥터 A는 `SaveRunA`, 커넥터 B는 `SaveRunB` |
| SavedFault | 말하고 있는 커넥터의 값. 커넥터 A는 `SavedFaultA`, 커넥터 B는 `SavedFaultB` |
| SavedLamp | 말하고 있는 커넥터의 값. 커넥터 A는 `SavedLampA`, 커넥터 B는 `SavedLampB` |
| SavedNeedReset | 말하고 있는 커넥터의 값. 커넥터 A는 `SavedNeedResetA`, 커넥터 B는 `SavedNeedResetB` |
| SavedPrio | 말하고 있는 커넥터의 값. 커넥터 A는 `SavedPrioA`, 커넥터 B는 `SavedPrioB` |
| SavedUser | 말하고 있는 커넥터의 값. 커넥터 A는 `SavedUserA`, 커넥터 B는 `SavedUserB` |
| SchedEnd | 말하고 있는 커넥터의 값. 커넥터 A는 `SchedEndA`, 커넥터 B는 `SchedEndB` |
| SchedHold | 말하고 있는 커넥터의 값. 커넥터 A는 `SchedHoldA`, 커넥터 B는 `SchedHoldB` |
| SchedOff | 말하고 있는 커넥터의 값. 커넥터 A는 `SchedOffA`, 커넥터 B는 `SchedOffB` |
| SchedOn | 말하고 있는 커넥터의 값. 커넥터 A는 `SchedOnA`, 커넥터 B는 `SchedOnB` |
| SchedStart | 말하고 있는 커넥터의 값. 커넥터 A는 `SchedStartA`, 커넥터 B는 `SchedStartB` |
| SchedWait | 말하고 있는 커넥터의 값. 커넥터 A는 `SchedWaitA`, 커넥터 B는 `SchedWaitB` |
| Share | 말하고 있는 커넥터의 값. 커넥터 A는 `ShareA`, 커넥터 B는 `ShareB` |
| ShortNow | 말하고 있는 커넥터의 값. 커넥터 A는 `ShortNowA`, 커넥터 B는 `ShortNowB` |
| ShortTime | 말하고 있는 커넥터의 값. 커넥터 A는 `ShortTimeA`, 커넥터 B는 `ShortTimeB` |
| Skip | 말하고 있는 커넥터의 값. 커넥터 A는 `SkipA`, 커넥터 B는 `SkipB` |
| SkipNew | 말하고 있는 커넥터의 값. 커넥터 A는 `SkipNewA`, 커넥터 B는 `SkipNewB` |
| SkipPress | 말하고 있는 커넥터의 값. 커넥터 A는 `SkipPressA`, 커넥터 B는 `SkipPressB` |
| Slot | 말하고 있는 커넥터의 값. 커넥터 A는 `SlotA`, 커넥터 B는 `SlotB` |
| SolarOn | 말하고 있는 커넥터의 값. 커넥터 A는 `SolarOnA`, 커넥터 B는 `SolarOnB` |
| SplitRamp | 말하고 있는 커넥터의 값. 커넥터 A는 `SplitRampA`, 커넥터 B는 `SplitRampB` |
| StartBind | 말하고 있는 커넥터의 값. 커넥터 A는 `StartBindA`, 커넥터 B는 `StartBindB` |
| StartBtn | 말하고 있는 커넥터의 값. 커넥터 A는 `StartBtnA`, 커넥터 B는 `StartBtnB` |
| StartHeld | 말하고 있는 커넥터의 값. 커넥터 A는 `StartHeldA`, 커넥터 B는 `StartHeldB` |
| StartNew | 말하고 있는 커넥터의 값. 커넥터 A는 `StartNewA`, 커넥터 B는 `StartNewB` |
| StartPress | 말하고 있는 커넥터의 값. 커넥터 A는 `StartPressA`, 커넥터 B는 `StartPressB` |
| StartReq | 말하고 있는 커넥터의 값. 커넥터 A는 `StartReqA`, 커넥터 B는 `StartReqB` |
| StartUse | 말하고 있는 커넥터의 값. 커넥터 A는 `StartUseA`, 커넥터 B는 `StartUseB` |
| Stay | 말하고 있는 커넥터의 값. 커넥터 A는 `StayA`, 커넥터 B는 `StayB` |
| StopBtn | 말하고 있는 커넥터의 값. 커넥터 A는 `StopBtnA`, 커넥터 B는 `StopBtnB` |
| StopHeld | 말하고 있는 커넥터의 값. 커넥터 A는 `StopHeldA`, 커넥터 B는 `StopHeldB` |
| StopOn | 말하고 있는 커넥터의 값. 커넥터 A는 `StopOnA`, 커넥터 B는 `StopOnB` |
| StopPress | 말하고 있는 커넥터의 값. 커넥터 A는 `StopPressA`, 커넥터 B는 `StopPressB` |
| Stopped | 말하고 있는 커넥터의 값. 커넥터 A는 `StoppedA`, 커넥터 B는 `StoppedB` |
| SunCand | 말하고 있는 커넥터의 값. 커넥터 A는 `SunCandA`, 커넥터 B는 `SunCandB` |
| SunCap | 말하고 있는 커넥터의 값. 커넥터 A는 `SunCapA`, 커넥터 B는 `SunCapB` |
| SunEnough | 말하고 있는 커넥터의 값. 커넥터 A는 `SunEnoughA`, 커넥터 B는 `SunEnoughB` |
| SunLack | 말하고 있는 커넥터의 값. 커넥터 A는 `SunLackA`, 커넥터 B는 `SunLackB` |
| SunMode | 말하고 있는 커넥터의 값. 커넥터 A는 `SunModeA`, 커넥터 B는 `SunModeB` |
| SunOk | 말하고 있는 커넥터의 값. 커넥터 A는 `SunOkA`, 커넥터 B는 `SunOkB` |
| SunOnly | 말하고 있는 커넥터의 값. 커넥터 A는 `SunOnlyA`, 커넥터 B는 `SunOnlyB` |
| SunRival | 말하고 있는 커넥터의 값. 커넥터 A는 `SunRivalA`, 커넥터 B는 `SunRivalB` |
| SunTime | 말하고 있는 커넥터의 값. 커넥터 A는 `SunTimeA`, 커넥터 B는 `SunTimeB` |
| SunWait | 말하고 있는 커넥터의 값. 커넥터 A는 `SunWaitA`, 커넥터 B는 `SunWaitB` |
| Temp | 말하고 있는 커넥터의 값. 커넥터 A는 `TempA`, 커넥터 B는 `TempB` |
| UsablePress | 말하고 있는 커넥터의 값. 커넥터 A는 `UsablePressA`, 커넥터 B는 `UsablePressB` |
| User | 말하고 있는 커넥터의 값. 커넥터 A는 `UserA`, 커넥터 B는 `UserB` |
| WaitDue | 말하고 있는 커넥터의 값. 커넥터 A는 `WaitDueA`, 커넥터 B는 `WaitDueB` |
| WaitTime | 말하고 있는 커넥터의 값. 커넥터 A는 `WaitTimeA`, 커넥터 B는 `WaitTimeB` |
| Want | 말하고 있는 커넥터의 값. 커넥터 A는 `WantA`, 커넥터 B는 `WantB` |
| WasOpen | 말하고 있는 커넥터의 값. 커넥터 A는 `WasOpenA`, 커넥터 B는 `WasOpenB` |
| Window | 말하고 있는 커넥터의 값. 커넥터 A는 `WindowA`, 커넥터 B는 `WindowB` |
| Yield | 말하고 있는 커넥터의 값. 커넥터 A는 `YieldA`, 커넥터 B는 `YieldB` |
| ctrl_init | 전원이 들어올 때 한 번 불리는 함수. 제어기의 모든 신호를 사전에 적힌 처음 값으로 되돌린다 |
| ctrl_step | 100ms마다 한 번 불려 입력을 읽고 같은 주기의 출력을 쓰는 함수 |

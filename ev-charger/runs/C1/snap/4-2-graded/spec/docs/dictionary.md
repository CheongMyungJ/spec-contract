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
| `Clock` | 0..1439 minute | 현재 시각, 자정부터 지난 분. 하루가 지나면 0으로 돌아간다. 입력 `clock_min` |  |
| `HomeLimit` | 0..1000 dA | 집 전체(다른 전기 제품과 두 커넥터를 합친 것)에 허용된 전류 한도의 입력값, 0.1A 단위. 100(10.0A)보다 작으면 잘못된 값으로 보므로, 계산에는 `Limit`을 쓴다. 입력 `home_limit_da` |  |
| `HomeLoad` | -2147483648..2147483647 dA | 충전기(두 커넥터 모두)를 뺀 집 안의 다른 전기 제품이 쓰는 전류의 합, 0.1A 단위. 0~1000이면 정상이고, 벗어난 값은 센서가 이상하다는 뜻이다. 아주 크거나 작은 값도 들어올 수 있으므로 범위를 먼저 확인한 뒤 계산에 쓴다. 입력 `home_load_da` |  |
| `MeasA` | 0..400 dA | 커넥터 A: 차가 실제로 쓰고 있는 전류의 측정값, 0.1A 단위. 입력 `meas_a_da` |  |
| `MeasB` | 0..400 dA | 커넥터 B: 차가 실제로 쓰고 있는 전류의 측정값, 0.1A 단위. 입력 `meas_b_da` |  |
| `SchedEndA` | 0..1439 minute | 커넥터 A: 예약 끝 시각, 자정부터 지난 분. 시작 시각보다 작으면 다음 날의 시각이다. 입력 `sched_end_a_min` |  |
| `SchedEndB` | 0..1439 minute | 커넥터 B: 예약 끝 시각, 자정부터 지난 분. 시작 시각보다 작으면 다음 날의 시각이다. 입력 `sched_end_b_min` |  |
| `SchedOnA` | bool | 커넥터 A: 예약 설정이 켜짐. 입력 `sched_on_a`가 1이면 참 |  |
| `SchedOnB` | bool | 커넥터 B: 예약 설정이 켜짐. 입력 `sched_on_b`가 1이면 참 |  |
| `SchedStartA` | 0..1439 minute | 커넥터 A: 예약 시작 시각, 자정부터 지난 분. 입력 `sched_start_a_min` |  |
| `SchedStartB` | 0..1439 minute | 커넥터 B: 예약 시작 시각, 자정부터 지난 분. 입력 `sched_start_b_min` |  |
| `StartBtnA` | bool | 커넥터 A: 시작 버튼을 누르고 있음. 입력 `start_btn_a`가 1이면 참 (행동) |  |
| `StartBtnB` | bool | 커넥터 B: 시작 버튼을 누르고 있음. 입력 `start_btn_b`가 1이면 참 (행동) |  |
| `StopBtnA` | bool | 커넥터 A: 정지 버튼을 누르고 있음. 입력 `stop_btn_a`가 1이면 참 (행동) |  |
| `StopBtnB` | bool | 커넥터 B: 정지 버튼을 누르고 있음. 입력 `stop_btn_b`가 1이면 참 (행동) |  |

## 소유자: charger

| 이름 | 형 | 설명 | 출처 | 언급이 없을 때 |
|---|---|---|---|---|
| `BadTime` | 0..60100 ms | 마지막 정상값을 읽은 뒤 흐른 시간. 60100에서 멈춘다. 처음 값 60100은 켜진 뒤 정상값이 한 번도 없었다는 뜻이기도 하다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `BeenFullA` | bool | 커넥터 A: 지금 꽂힌 차가 다 찬 적이 있고 그 뒤로 전기가 통한 적이 없음. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `BeenFullB` | bool | 커넥터 B: 지금 꽂힌 차가 다 찬 적이 있고 그 뒤로 전기가 통한 적이 없음. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `BeenOnA` | bool | 커넥터 A: 지금 이어지는 충전에서 전기가 한 번이라도 통했음. 쉬거나 차례를 기다리는 동안 참이면 충전하다가 쉰 것이고, 거짓이면 아직 충전하지 못하고 기다리는 것이다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `BeenOnB` | bool | 커넥터 B: 지금 이어지는 충전에서 전기가 한 번이라도 통했음. 쉬거나 차례를 기다리는 동안 참이면 충전하다가 쉰 것이고, 거짓이면 아직 충전하지 못하고 기다리는 것이다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `HoldLiveA` | bool | 커넥터 A: 지금 누르고 있는 시작을 정지를 떼는 순간 시작 요청으로 쓸 수 있음. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `HoldLiveB` | bool | 커넥터 B: 지금 누르고 있는 시작을 정지를 떼는 순간 시작 요청으로 쓸 수 있음. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `JoinLeftA` | 0..600000 ms | 커넥터 A: 차례를 기다리는 남은 시간. 충전할 수 있지만 상대 커넥터의 전류를 먼저 낮추거나 상대 커넥터를 먼저 붙이려고 릴레이를 아직 붙이지 않은 동안 0보다 크고, 주기마다 100ms씩 줄어 0이 되는 주기에 릴레이가 붙는다. 0은 차례를 기다리지 않는다는 뜻이다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `JoinLeftB` | 0..600000 ms | 커넥터 B: 차례를 기다리는 남은 시간. 충전할 수 있지만 상대 커넥터의 전류를 먼저 낮추거나 상대 커넥터를 먼저 붙이려고 릴레이를 아직 붙이지 않은 동안 0보다 크고, 주기마다 100ms씩 줄어 0이 되는 주기에 릴레이가 붙는다. 0은 차례를 기다리지 않는다는 뜻이다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `LampA` | LampState | 커넥터 A: 표시등. 출력 `lamp_a` |  | 없음 (항상 결정됨을 증명) |
| `LampB` | LampState | 커넥터 B: 표시등. 출력 `lamp_b` |  | 없음 (항상 결정됨을 증명) |
| `LastLoad` | 0..1000 dA | 마지막으로 읽은 `HomeLoad`의 정상값. 이번 주기의 값이 정상이면 그 값이다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `LongRestA` | bool | 커넥터 A: 지금 쉬는 것이 같은 차가 1시간 안에 충전하다가 쉰 세 번째이거나 그 뒤여서, 쉬기 시작한 지 5분도 지나야 이을 수 있음. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `LongRestB` | bool | 커넥터 B: 지금 쉬는 것이 같은 차가 1시간 안에 충전하다가 쉰 세 번째이거나 그 뒤여서, 쉬기 시작한 지 5분도 지나야 이을 수 있음. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `LowerAgeA` | 0..5100 ms | 커넥터 A: 충전하는 동안 `OfferA`를 가장 최근에 낮춘 뒤 흐른 시간. 낮춘 주기에 0이고 5100에서 멈춘다. 5100은 5초 안에 낮춘 적이 없다는 뜻이다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `LowerAgeB` | 0..5100 ms | 커넥터 B: 충전하는 동안 `OfferB`를 가장 최근에 낮춘 뒤 흐른 시간. 낮춘 주기에 0이고 5100에서 멈춘다. 5100은 5초 안에 낮춘 적이 없다는 뜻이다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `NeedPressA` | bool | 커넥터 A: `CutOtherA`로 충전이 끝난 뒤, 새 시작 요청을 받거나 예약으로 다시 충전을 원하거나(`Auto`) 차가 빠지거나 다 차기 전까지 참. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `NeedPressB` | bool | 커넥터 B: `CutOtherB`로 충전이 끝난 뒤, 새 시작 요청을 받거나 예약으로 다시 충전을 원하거나(`Auto`) 차가 빠지거나 다 차기 전까지 참. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `OfferA` | 0..320 dA | 커넥터 A: 차에 써도 된다고 알려 주는 최대 전류, 0.1A 단위. 0은 전류를 주지 않음. 출력 `offer_a_da` |  | 없음 (항상 결정됨을 증명) |
| `OfferB` | 0..320 dA | 커넥터 B: 차에 써도 된다고 알려 주는 최대 전류, 0.1A 단위. 0은 전류를 주지 않음. 출력 `offer_b_da` |  | 없음 (항상 결정됨을 증명) |
| `OverTimeA` | 0..5100 ms | 커넥터 A: `OverDrawA`가 끊이지 않고 이어진 시간. 이어진 주기 하나를 100ms로 센다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `OverTimeB` | 0..5100 ms | 커넥터 B: `OverDrawB`가 끊이지 않고 이어진 시간. 이어진 주기 하나를 100ms로 센다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `PauseAgeA` | 0..3600100 ms | 커넥터 A: 지금 꽂힌 차가 가장 최근에 충전하다가 쉬기 시작한 뒤 흐른 시간. 쉬기 시작한 주기에 0이고 3600100에서 멈춘다. 처음 값은 1시간 안에 쉰 적이 없다는 뜻이다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `PauseAgeB` | 0..3600100 ms | 커넥터 B: 지금 꽂힌 차가 가장 최근에 충전하다가 쉬기 시작한 뒤 흐른 시간. 쉬기 시작한 주기에 0이고 3600100에서 멈춘다. 처음 값은 1시간 안에 쉰 적이 없다는 뜻이다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `PausedA` | bool | 커넥터 A: 시작을 받았으나 집에 남는 전류가 6A보다 적거나 알 수 없어, 또는 그 뒤 이을 기준을 아직 못 채워 쉬고 있음. 충전하다가 쉬는 것과 처음부터 여유가 없어 아직 충전하지 못한 것을 모두 말한다. 쉬거나 차례를 기다리던 차가 준비 안 됨으로 바뀐 동안에도 참이다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `PausedB` | bool | 커넥터 B: 시작을 받았으나 집에 남는 전류가 6A보다 적거나 알 수 없어, 또는 그 뒤 이을 기준을 아직 못 채워 쉬고 있음. 충전하다가 쉬는 것과 처음부터 여유가 없어 아직 충전하지 못한 것을 모두 말한다. 쉬거나 차례를 기다리던 차가 준비 안 됨으로 바뀐 동안에도 참이다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `PendingA` | bool | 커넥터 A: 차가 준비되지 않았을 때 받은 시작 요청을 기억하고 있음. 출력이 아니라 제어기가 다음 주기까지 기억하는 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `PendingB` | bool | 커넥터 B: 차가 준비되지 않았을 때 받은 시작 요청을 기억하고 있음. 출력이 아니라 제어기가 다음 주기까지 기억하는 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `PrevPauseAgeA` | 0..3600100 ms | 커넥터 A: 지금 꽂힌 차가 가장 최근 바로 앞에 충전하다가 쉬기 시작한 뒤 흐른 시간. 3600100에서 멈춘다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `PrevPauseAgeB` | 0..3600100 ms | 커넥터 B: 지금 꽂힌 차가 가장 최근 바로 앞에 충전하다가 쉬기 시작한 뒤 흐른 시간. 3600100에서 멈춘다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `RefillLeftA` | 0..600000 ms | 커넥터 A: 다 찼던 차가 다시 시작한 때부터 세는 10분 가운데 남은 시간. 0이 아니면 충전 중인 상대 커넥터에 아직 끼어들 수 없다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `RefillLeftB` | 0..600000 ms | 커넥터 B: 다 찼던 차가 다시 시작한 때부터 세는 10분 가운데 남은 시간. 0이 아니면 충전 중인 상대 커넥터에 아직 끼어들 수 없다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `RelayA` | bool | 커넥터 A: 전원 릴레이가 붙어 전기가 통함. 출력 `relay_a`에 참이면 1, 거짓이면 0 |  | 없음 (항상 결정됨을 증명) |
| `RelayB` | bool | 커넥터 B: 전원 릴레이가 붙어 전기가 통함. 출력 `relay_b`에 참이면 1, 거짓이면 0 |  | 없음 (항상 결정됨을 증명) |
| `RoomTimeA` | 0..10000 ms | 커넥터 A: 쉬는 동안 `RoomOk`가 끊이지 않고 이어진 시간. 이어진 주기 하나를 100ms로 세고 10000에서 멈춘다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `RoomTimeB` | 0..10000 ms | 커넥터 B: 쉬는 동안 `RoomOk`가 끊이지 않고 이어진 시간. 이어진 주기 하나를 100ms로 세고 10000에서 멈춘다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `SkipA` | bool | 커넥터 A: 다가오는 예약 시간이나 지금 예약 시간에는 저절로 시작하지 않음. 예약 시간 밖에서 정지를 새로 눌렀거나, 예약 시간 안에 정지가 눌렸거나(충전 중이 아니었어도), 초과 전류로 끊겼거나, 차가 다 찼거나, 충전하던 차가 준비 안 됨으로 바뀌었거나, 쉬던 요청이 취소되었다는 뜻이다. 예약 시간 밖에서 시작을 새로 누르거나 예약 시간이 한 번 끝나면 거짓이 된다. 처음 값이 참이므로, 예약 시간 안에 전원이 들어오면 차를 새로 꽂거나 다음 예약 시간이 될 때까지 저절로 시작하지 않는다. 예약 시간 안에 시작을 새로 눌러 충전하는 것은 막지 않는다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `SkipB` | bool | 커넥터 B: 다가오는 예약 시간이나 지금 예약 시간에는 저절로 시작하지 않음. 예약 시간 밖에서 정지를 새로 눌렀거나, 예약 시간 안에 정지가 눌렸거나(충전 중이 아니었어도), 초과 전류로 끊겼거나, 차가 다 찼거나, 충전하던 차가 준비 안 됨으로 바뀌었거나, 쉬던 요청이 취소되었다는 뜻이다. 예약 시간 밖에서 시작을 새로 누르거나 예약 시간이 한 번 끝나면 거짓이 된다. 처음 값이 참이므로, 예약 시간 안에 전원이 들어오면 차를 새로 꽂거나 다음 예약 시간이 될 때까지 저절로 시작하지 않는다. 예약 시간 안에 시작을 새로 눌러 충전하는 것은 막지 않는다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `StartHeldA` | bool | 커넥터 A: 이번 주기에 읽은 시작 버튼 값을 다음 주기에 견주려고 기억한 내부 값. 처음 값이 참이므로 전원이 들어올 때 이미 눌려 있던 버튼은 새로 누른 것이 아니다 |  | 없음 (항상 결정됨을 증명) |
| `StartHeldB` | bool | 커넥터 B: 이번 주기에 읽은 시작 버튼 값을 다음 주기에 견주려고 기억한 내부 값. 처음 값이 참이므로 전원이 들어올 때 이미 눌려 있던 버튼은 새로 누른 것이 아니다 |  | 없음 (항상 결정됨을 증명) |
| `StopHeldA` | bool | 커넥터 A: 이번 주기에 읽은 정지 버튼 값을 다음 주기에 견주려고 기억한 내부 값. 처음 값은 거짓이다 |  | 없음 (항상 결정됨을 증명) |
| `StopHeldB` | bool | 커넥터 B: 이번 주기에 읽은 정지 버튼 값을 다음 주기에 견주려고 기억한 내부 값. 처음 값은 거짓이다 |  | 없음 (항상 결정됨을 증명) |
| `WaitTimeA` | 0..60000 ms | 커넥터 A: 시작 요청을 기억한 뒤 흐른 시간. 요청을 받은 주기에 0이고 주기마다 100ms씩 는다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `WaitTimeB` | 0..60000 ms | 커넥터 B: 시작 요청을 기억한 뒤 흐른 시간. 요청을 받은 주기에 0이고 주기마다 100ms씩 는다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `WasOpenA` | bool | 커넥터 A: 이번 주기에 예약이 켜져 있고 예약 시간 안이었음. 다음 주기에 예약 시간이 막 끝났는지 가리려고 기억한다. 처음 값이 참이므로, 예약 시간 밖에 전원이 들어오면 `SkipA`가 첫 주기에 거짓이 된다. 내부 값 |  | 없음 (항상 결정됨을 증명) |
| `WasOpenB` | bool | 커넥터 B: 이번 주기에 예약이 켜져 있고 예약 시간 안이었음. 다음 주기에 예약 시간이 막 끝났는지 가리려고 기억한다. 처음 값이 참이므로, 예약 시간 밖에 전원이 들어오면 `SkipB`가 첫 주기에 거짓이 된다. 내부 값 |  | 없음 (항상 결정됨을 증명) |

## 정의식

| 이름 | 식 | 설명 |
|---|---|---|
| `AutoA` | `SchedOnA and WindowA and CarA == 'Request' and not pre(SkipA) and not StopBtnA and not pre(StopHeldA) and not OverCutA and not RestCancelA` | 커넥터 A: 예약 때문에 시작 버튼 없이 충전을 원함. 예약이 켜져 있고 예약 시간 안이고 차가 충전을 요구하며, 직전 주기의 `SkipA`가 거짓이고, 정지가 이번 주기에도 직전 주기에도 눌려 있지 않고, 초과 전류로 끊거나 쉬던 요청이 취소된 주기가 아니다 |
| `AutoB` | `SchedOnB and WindowB and CarB == 'Request' and not pre(SkipB) and not StopBtnB and not pre(StopHeldB) and not OverCutB and not RestCancelB` | 커넥터 B: 예약 때문에 시작 버튼 없이 충전을 원함. 예약이 켜져 있고 예약 시간 안이고 차가 충전을 요구하며, 직전 주기의 `SkipB`가 거짓이고, 정지가 이번 주기에도 직전 주기에도 눌려 있지 않고, 초과 전류로 끊거나 쉬던 요청이 취소된 주기가 아니다 |
| `ChargeRestA` | `rise(PausedA) and pre(RelayA)` | 커넥터 A: 충전하다가 이번 주기에 쉬기 시작함. 처음부터 여유가 없어 기다리기 시작한 것과 차례를 기다리다가 쉬는 것은 아니다 |
| `ChargeRestB` | `rise(PausedB) and pre(RelayB)` | 커넥터 B: 충전하다가 이번 주기에 쉬기 시작함. 처음부터 여유가 없어 기다리기 시작한 것과 차례를 기다리다가 쉬는 것은 아니다 |
| `ClosedA` | `SchedOnA and not WindowA` | 커넥터 A: 예약이 켜져 있고 지금이 예약 시간 밖이어서 충전하면 안 됨. 시작 시각과 끝 시각이 같은 예약이 켜져 있으면 늘 참이다 |
| `ClosedB` | `SchedOnB and not WindowB` | 커넥터 B: 예약이 켜져 있고 지금이 예약 시간 밖이어서 충전하면 안 됨. 시작 시각과 끝 시각이 같은 예약이 켜져 있으면 늘 참이다 |
| `CutOtherA` | `OverCutA or (CarA == 'NotReady' and pre(RelayA) and not StartReqA)` | 커넥터 A: 하던 충전이 초과 전류로 끊기거나, 충전하던 차가 준비 안 됨으로 바뀌어 이번 주기에 끝남. 같은 주기에 정지가 함께 눌려 있어도 그렇게 본다. 준비 안 됨으로 바뀐 주기에 새 시작 요청이 있으면 제외한다. 60초가 지나 기다림이 취소된 것은 들어가지 않는다 |
| `CutOtherB` | `OverCutB or (CarB == 'NotReady' and pre(RelayB) and not StartReqB)` | 커넥터 B: 하던 충전이 초과 전류로 끊기거나, 충전하던 차가 준비 안 됨으로 바뀌어 이번 주기에 끝남. 같은 주기에 정지가 함께 눌려 있어도 그렇게 본다. 준비 안 됨으로 바뀐 주기에 새 시작 요청이 있으면 제외한다. 60초가 지나 기다림이 취소된 것은 들어가지 않는다 |
| `EndedOtherA` | `OverCutA or ClosedA or (CarA == 'NotReady' and (pre(RelayA) or WaitDueA) and not StartReqA)` | 커넥터 A: 충전이나 기다림이 정지 버튼이 아닌 까닭으로 이번 주기에 끝났거나 끝나 있어야 함. 같은 주기에 정지가 함께 눌려 있어도 그렇게 본다. 초과 전류로 끊기거나, 예약 시간 밖(`Closed`)이거나, 충전하던 차가 준비 안 됨으로 바뀌거나, 60초가 되도록 차가 준비되지 않았다. 뒤의 둘은 같은 주기에 새 시작 요청이 있으면 제외한다 |
| `EndedOtherB` | `OverCutB or ClosedB or (CarB == 'NotReady' and (pre(RelayB) or WaitDueB) and not StartReqB)` | 커넥터 B: 충전이나 기다림이 정지 버튼이 아닌 까닭으로 이번 주기에 끝났거나 끝나 있어야 함. 같은 주기에 정지가 함께 눌려 있어도 그렇게 본다. 초과 전류로 끊기거나, 예약 시간 밖(`Closed`)이거나, 충전하던 차가 준비 안 됨으로 바뀌거나, 60초가 되도록 차가 준비되지 않았다. 뒤의 둘은 같은 주기에 새 시작 요청이 있으면 제외한다 |
| `JoinHoldA` | `JoinNewA or JoinRefillA or JoinKeepA` | 커넥터 A: 이번 주기에 차례를 기다려야 하므로 릴레이를 붙이지 않음. B는 `JoinLate`나 `JoinPress`일 때도 기다린다 |
| `JoinHoldB` | `JoinNewB or JoinRefillB or JoinLate or JoinPress or JoinKeepB` | 커넥터 B: 이번 주기에 차례를 기다려야 하므로 릴레이를 붙이지 않음. B는 `JoinLate`나 `JoinPress`일 때도 기다린다 |
| `JoinKeepA` | `pre(JoinLeftA) > ms(100) and WantA and RoomOk and StayB` | 커넥터 A: 차례를 기다리던 커넥터가 이번 주기에도 더 기다림. 남은 시간이 이번 주기로 다 되지 않았고, 충전을 원하고, `RoomOk`가 참이며, 상대 커넥터가 계속 충전한다 |
| `JoinKeepB` | `pre(JoinLeftB) > ms(100) and WantB and RoomOk and StayA` | 커넥터 B: 차례를 기다리던 커넥터가 이번 주기에도 더 기다림. 남은 시간이 이번 주기로 다 되지 않았고, 충전을 원하고, `RoomOk`가 참이며, 상대 커넥터가 계속 충전한다 |
| `JoinLate` | `Room >= dA(120) and pre(PausedA) and pre(PausedB) and ReadyA and ReadyB and not JoinRefillA and not JoinRefillB` | 두 커넥터가 모두 쉬다가 같은 주기에 이을 수 있게 되었고 `Room`이 12A 이상이며 어느 쪽도 `JoinRefill`이 아니어서, A를 먼저 붙이고 B는 10초 뒤에 붙여야 함 |
| `JoinNewA` | `ReadyA and not pre(RelayA) and pre(JoinLeftA) == ms(0) and StayB and (pre(OfferB) > PairShare or JustLoweredB) and not JoinRefillA` | 커넥터 A: 이번 주기부터 1초 동안 차례를 기다려야 함. 이 커넥터가 새로 충전할 수 있게 되었는데, 계속 충전하는 상대 커넥터에 직전 주기에 허용한 전류가 나눌 몫(`PairShare`)보다 커서 먼저 낮추어야 하거나, 상대 커넥터의 전류를 막 낮추어(`JustLoweredB`) 그 차가 아직 줄이는 중일 수 있다. 둘 다 아니거나 `JoinRefill`이 참이면 거짓이다 |
| `JoinNewB` | `ReadyB and not pre(RelayB) and pre(JoinLeftB) == ms(0) and StayA and (pre(OfferA) > PairShare or JustLoweredA) and not JoinRefillB` | 커넥터 B: 이번 주기부터 1초 동안 차례를 기다려야 함. 이 커넥터가 새로 충전할 수 있게 되었는데, 계속 충전하는 상대 커넥터에 직전 주기에 허용한 전류가 나눌 몫(`PairShare`)보다 커서 먼저 낮추어야 하거나, 상대 커넥터의 전류를 막 낮추어(`JustLoweredA`) 그 차가 아직 줄이는 중일 수 있다. 둘 다 아니거나 `JoinRefill`이 참이면 거짓이다 |
| `JoinPress` | `StartNewA and StartNewB and ReadyA and ReadyB and not pre(RelayA) and not pre(RelayB) and not PreWaitA and not PreWaitB` | 충전하거나 쉬거나 차례를 기다리던 중이 아닌 두 커넥터가 같은 주기에 새로 시작하여(시작을 새로 눌렀거나 예약으로), A를 먼저 붙이고 B는 30초 뒤에 붙여야 함. 여유가 6A 이상이면 12A가 안 되어도 같다 |
| `JoinRefillA` | `ReadyA and not pre(RelayA) and pre(JoinLeftA) == ms(0) and RefillNowA > ms(0) and (StayB or ResumeNowB)` | 커넥터 A: 다 찼던 차가 다시 충전할 수 있게 되었으나 상대 커넥터가 계속 충전하거나 쉬던 충전을 이번 주기에 이으므로, 10분 가운데 남은 시간만큼 차례를 기다리기 시작해야 함 |
| `JoinRefillB` | `ReadyB and not pre(RelayB) and pre(JoinLeftB) == ms(0) and RefillNowB > ms(0) and (StayA or ResumeNowA)` | 커넥터 B: 다 찼던 차가 다시 충전할 수 있게 되었으나 상대 커넥터가 계속 충전하거나 쉬던 충전을 이번 주기에 이으므로, 10분 가운데 남은 시간만큼 차례를 기다리기 시작해야 함 |
| `JustLoweredA` | `pre(RelayA) and pre(LowerAgeA) + ms(100) <= ms(5000)` | 커넥터 A: 충전 중인 이 커넥터의 허용 전류를 막 낮추었음. 직전 주기에 충전 중이었고, 그 주기까지 낮춘 지 이번 주기로 5초 이하이다. 이번 주기에 처음 낮추는 것은 들어가지 않는다 |
| `JustLoweredB` | `pre(RelayB) and pre(LowerAgeB) + ms(100) <= ms(5000)` | 커넥터 B: 충전 중인 이 커넥터의 허용 전류를 막 낮추었음. 직전 주기에 충전 중이었고, 그 주기까지 낮춘 지 이번 주기로 5초 이하이다. 이번 주기에 처음 낮추는 것은 들어가지 않는다 |
| `Limit` | `HomeLimit if HomeLimit >= dA(100) else dA(200)` | 계산에 쓰는 집 전체 한도. 입력 `HomeLimit`이 100(10.0A) 이상이면 그 값이고, 100보다 작으면 200(20.0A)이다. 딱 100은 그대로 100이다 |
| `LoadOk` | `HomeLoad >= dA(0) and HomeLoad <= dA(1000)` | 집 안의 다른 전기 제품이 쓰는 전류의 측정값이 정상 범위(0~100A)에 있음 |
| `OverCutA` | `OverTimeA > ms(5000) or OverNowA` | 커넥터 A: 차가 전류를 너무 많이 써서 이번 주기에 끊어야 함. 허용한 전류보다 1.0A 넘게 많이 쓴 것이 5초 넘게 이어졌거나, `OverNowA`가 참이다 |
| `OverCutB` | `OverTimeB > ms(5000) or OverNowB` | 커넥터 B: 차가 전류를 너무 많이 써서 이번 주기에 끊어야 함. 허용한 전류보다 1.0A 넘게 많이 쓴 것이 5초 넘게 이어졌거나, `OverNowB`가 참이다 |
| `OverDrawA` | `pre(RelayA) and MeasA > pre(OfferA) + dA(10)` | 커넥터 A: 직전 주기에 전기가 통하고 있었고, 차가 그때 허용한 전류보다 1.0A 넘게 많이 쓰고 있음. 딱 1.0A 많은 것과 전기가 끊겨 있던 때는 아니다 |
| `OverDrawB` | `pre(RelayB) and MeasB > pre(OfferB) + dA(10)` | 커넥터 B: 직전 주기에 전기가 통하고 있었고, 차가 그때 허용한 전류보다 1.0A 넘게 많이 쓰고 있음. 딱 1.0A 많은 것과 전기가 끊겨 있던 때는 아니다 |
| `OverHome` | `LastLoad + MeasA + MeasB > Limit` | 마지막 정상값으로 본 다른 전기 제품의 전류와 두 커넥터의 측정값을 모두 더한 값이 계산에 쓰는 집 한도를 넘음. 딱 한도인 것은 아니다 |
| `OverNowA` | `OverDrawA and pre(RelayB) and OverHome and not JustLoweredA` | 커넥터 A: 5초를 기다리지 않고 끊어야 하는 초과. 직전 주기에 두 커넥터가 모두 충전 중이었고, 막 낮춘 것도 아닌데 이 차가 허용한 전류보다 1.0A 넘게 많이 쓰고 있고 집 전체가 한도를 넘었다. 한 대만 충전 중이면 거짓이다 |
| `OverNowB` | `OverDrawB and pre(RelayA) and OverHome and not JustLoweredB` | 커넥터 B: 5초를 기다리지 않고 끊어야 하는 초과. 직전 주기에 두 커넥터가 모두 충전 중이었고, 막 낮춘 것도 아닌데 이 차가 허용한 전류보다 1.0A 넘게 많이 쓰고 있고 집 전체가 한도를 넘었다. 한 대만 충전 중이면 거짓이다 |
| `PairOffer` | `min(PairShare, min(RampA, RampB))` | `Sharing`일 때 릴레이가 붙은 커넥터에 허용하는 전류. `PairShare`, `RampA`, `RampB` 가운데 가장 작은 값이다 |
| `PairShare` | `min(min(CableA, CableB), Room // 2)` | 두 대가 나눌 때 한 대의 몫. 두 케이블 가운데 작은 값과, `Room`을 2로 나누어 0.1A 아래를 버린 값 가운데 작은 값이다 |
| `PluggedNotFullA` | `CarA in {'NotReady', 'Request'}` | 커넥터 A: 차가 꽂혀 있고 아직 다 차지 않음 |
| `PluggedNotFullB` | `CarB in {'NotReady', 'Request'}` | 커넥터 B: 차가 꽂혀 있고 아직 다 차지 않음 |
| `PreWaitA` | `pre(PausedA) or pre(JoinLeftA) > ms(0)` | 커넥터 A: 직전 주기에 쉬고 있었거나 차례를 기다리고 있었음 |
| `PreWaitB` | `pre(PausedB) or pre(JoinLeftB) > ms(0)` | 커넥터 B: 직전 주기에 쉬고 있었거나 차례를 기다리고 있었음 |
| `RampA` | `pre(OfferA) + dA(1) if pre(RelayA) else dA(320)` | 커넥터 A: 나누어 충전할 때 이 커넥터 때문에 생기는 올리는 빠르기의 상한. 직전 주기에 충전 중이었으면 그때 허용한 전류에 0.1A를 더한 값이고, 아니면 제한이 없다는 뜻의 320이다 |
| `RampB` | `pre(OfferB) + dA(1) if pre(RelayB) else dA(320)` | 커넥터 B: 나누어 충전할 때 이 커넥터 때문에 생기는 올리는 빠르기의 상한. 직전 주기에 충전 중이었으면 그때 허용한 전류에 0.1A를 더한 값이고, 아니면 제한이 없다는 뜻의 320이다 |
| `ReadyA` | `WantA and RoomOk and (not pre(PausedA) or ResumeOkA)` | 커넥터 A: 충전을 원하고 `RoomOk`가 참이며, 쉬던 중이었다면 이을 기준도 채워 이번 주기에 충전할 수 있음. 차례를 기다려야 하는지는 따지지 않는다 |
| `ReadyB` | `WantB and RoomOk and (not pre(PausedB) or ResumeOkB)` | 커넥터 B: 충전을 원하고 `RoomOk`가 참이며, 쉬던 중이었다면 이을 기준도 채워 이번 주기에 충전할 수 있음. 차례를 기다려야 하는지는 따지지 않는다 |
| `RefillKeepA` | `PendingA or PausedA or JoinHoldA` | 커넥터 A: 이번 주기에 차의 준비나 집의 여유나 차례를 기다리고 있어 10분을 계속 세어야 함. B는 A보다 늦게 붙이려고 `JoinLate`나 `JoinPress`로 기다리는 때를 뺀다 |
| `RefillKeepB` | `PendingB or PausedB or (JoinHoldB and not JoinLate and not JoinPress)` | 커넥터 B: 이번 주기에 차의 준비나 집의 여유나 차례를 기다리고 있어 10분을 계속 세어야 함. B는 A보다 늦게 붙이려고 `JoinLate`나 `JoinPress`로 기다리는 때를 뺀다 |
| `RefillNowA` | `ms(600000) if pre(BeenFullA) and not PreWaitA and (StartReqA or (AutoA and pre(RefillLeftA) == ms(0))) else max(pre(RefillLeftA) - ms(100), ms(0))` | 커넥터 A: 이번 주기에 10분 가운데 남은 시간. 다 찼던 차(직전 주기의 `BeenFullA`가 참)가 쉬거나 차례를 기다리던 중이 아닌데 이번 주기에 시작 요청(`StartReqA`)이 있거나, 직전 주기의 `RefillLeftA`가 0이고 `AutoA`가 참이면 600000이다. 아니면 직전 주기의 `RefillLeftA`에서 100ms를 뺀 값이고 0보다 작아지지 않는다 |
| `RefillNowB` | `ms(600000) if pre(BeenFullB) and not PreWaitB and (StartReqB or (AutoB and pre(RefillLeftB) == ms(0))) else max(pre(RefillLeftB) - ms(100), ms(0))` | 커넥터 B: 이번 주기에 10분 가운데 남은 시간. 다 찼던 차(직전 주기의 `BeenFullB`가 참)가 쉬거나 차례를 기다리던 중이 아닌데 이번 주기에 시작 요청(`StartReqB`)이 있거나, 직전 주기의 `RefillLeftB`가 0이고 `AutoB`가 참이면 600000이다. 아니면 직전 주기의 `RefillLeftB`에서 100ms를 뺀 값이고 0보다 작아지지 않는다 |
| `RestCancelA` | `(pre(PausedA) and StopBtnA) or (PreWaitA and pre(BeenOnA) and (StopBtnA or StartPressA))` | 커넥터 A: 쉬거나 차례를 기다리던 요청이 이번 주기에 버튼으로 취소되어, 누르고 있는 시작도 다시 쓸 수 없음. 쉬던 중에 정지가 눌려 있거나, 충전하다가 쉰 요청으로 쉬거나 차례를 기다리던 중에 정지가 눌려 있거나 시작을 새로 눌렀다. 아직 전기가 통한 적 없는 충전이 차례를 기다리던 중에 누른 정지는 들어가지 않는다(정지로 멈춘 충전과 같다) |
| `RestCancelB` | `(pre(PausedB) and StopBtnB) or (PreWaitB and pre(BeenOnB) and (StopBtnB or StartPressB))` | 커넥터 B: 쉬거나 차례를 기다리던 요청이 이번 주기에 버튼으로 취소되어, 누르고 있는 시작도 다시 쓸 수 없음. 쉬던 중에 정지가 눌려 있거나, 충전하다가 쉰 요청으로 쉬거나 차례를 기다리던 중에 정지가 눌려 있거나 시작을 새로 눌렀다. 아직 전기가 통한 적 없는 충전이 차례를 기다리던 중에 누른 정지는 들어가지 않는다(정지로 멈춘 충전과 같다) |
| `RestKeepA` | `PreWaitA and not RestCancelA and not StopBtnA and not ClosedA and ((pre(PausedA) and CarA == 'Request' and not ResumeOkA) or CarA == 'NotReady')` | 커넥터 A: `RestCancelA`이 거짓이고 정지가 눌려 있지 않고 예약 시간 밖(`Closed`)이 아니며, 쉬던 차가 충전을 요구하지만 이을 기준을 아직 못 채웠거나, 쉬거나 차례를 기다리던 차가 준비 안 됨 상태여서 이번 주기에 쉼 |
| `RestKeepB` | `PreWaitB and not RestCancelB and not StopBtnB and not ClosedB and ((pre(PausedB) and CarB == 'Request' and not ResumeOkB) or CarB == 'NotReady')` | 커넥터 B: `RestCancelB`이 거짓이고 정지가 눌려 있지 않고 예약 시간 밖(`Closed`)이 아니며, 쉬던 차가 충전을 요구하지만 이을 기준을 아직 못 채웠거나, 쉬거나 차례를 기다리던 차가 준비 안 됨 상태여서 이번 주기에 쉼 |
| `RestStartA` | `not pre(PausedA) and WantA and not RoomOk` | 커넥터 A: 쉬고 있지 않던 커넥터가 충전을 원하는데 `RoomOk`가 거짓(여유가 6A보다 적거나 정상값을 읽은 지 60초가 넘음)이어서 이번 주기에 쉬기 시작함 |
| `RestStartB` | `not pre(PausedB) and WantB and not RoomOk` | 커넥터 B: 쉬고 있지 않던 커넥터가 충전을 원하는데 `RoomOk`가 거짓(여유가 6A보다 적거나 정상값을 읽은 지 60초가 넘음)이어서 이번 주기에 쉬기 시작함 |
| `ResumeNowA` | `ReadyA and pre(PausedA) and pre(BeenOnA)` | 커넥터 A: 충전하다가 쉬던 커넥터가 이번 주기에 충전을 이을 수 있게 됨 |
| `ResumeNowB` | `ReadyB and pre(PausedB) and pre(BeenOnB)` | 커넥터 B: 충전하다가 쉬던 커넥터가 이번 주기에 충전을 이을 수 있게 됨 |
| `ResumeOkA` | `RoomOk and RoomTimeA >= ms(10000) and (not pre(LongRestA) or pre(PauseAgeA) + ms(100) >= ms(300000))` | 커넥터 A: 이 커넥터가 쉬던 충전을 이을 기준을 채움. `RoomOk`가 이번 주기까지 10초 이어졌고, 이 커넥터가 1시간 안에 충전하다가 쉰 세 번째이거나 그 뒤이면 쉬기 시작한 지 5분도 지났다. 커넥터마다 따로 센다 |
| `ResumeOkB` | `RoomOk and RoomTimeB >= ms(10000) and (not pre(LongRestB) or pre(PauseAgeB) + ms(100) >= ms(300000))` | 커넥터 B: 이 커넥터가 쉬던 충전을 이을 기준을 채움. `RoomOk`가 이번 주기까지 10초 이어졌고, 이 커넥터가 1시간 안에 충전하다가 쉰 세 번째이거나 그 뒤이면 쉬기 시작한 지 5분도 지났다. 커넥터마다 따로 센다 |
| `RisingA` | `(pre(RelayA) and OfferA == pre(OfferA) + dA(1)) or (pre(RelayB) and OfferA == pre(OfferB) + dA(1))` | 커넥터 A: 이번 주기의 허용 전류가, 직전 주기에 충전 중이던 어느 커넥터의 직전 허용 전류에 0.1A를 더한 값임. 1초에 1.0A씩 올리는 중이다 |
| `RisingB` | `(pre(RelayA) and OfferB == pre(OfferA) + dA(1)) or (pre(RelayB) and OfferB == pre(OfferB) + dA(1))` | 커넥터 B: 이번 주기의 허용 전류가, 직전 주기에 충전 중이던 어느 커넥터의 직전 허용 전류에 0.1A를 더한 값임. 1초에 1.0A씩 올리는 중이다 |
| `Room` | `Limit - LastLoad` | 계산에 쓰는 집 전체 한도(`Limit`)에서 다른 전기 제품이 쓰는 전류(이번 주기의 `LastLoad`)를 뺀, 두 커넥터가 합쳐서 쓸 수 있는 전류. 0.1A 단위. 음수일 수 있다 |
| `RoomOk` | `BadTime <= ms(60000) and Room >= dA(60)` | 다른 전기 제품의 전류 정상값을 마지막으로 읽은 지 60초 이하이고, `Room`이 6A 이상임. 충전하려는 차가 한 대이든 두 대이든 같다. 딱 60초와 딱 6A도 참이다 |
| `SchedWaitA` | `SchedOnA and SchedStartA != SchedEndA and not SkipA and not RelayA and (CarA == 'Request' or (CarA == 'NotReady' and pre(LampA) != 'Done'))` | 커넥터 A: 예약된 충전을 기다리고 있음. 예약이 켜져 있고, 시작 시각과 끝 시각이 다르고, 이번 주기의 `SkipA`와 `RelayA`가 거짓이며, 차가 충전을 요구하거나, 차가 준비 안 됨이고 직전 주기에 완료를 표시하고 있지 않았다 |
| `SchedWaitB` | `SchedOnB and SchedStartB != SchedEndB and not SkipB and not RelayB and (CarB == 'Request' or (CarB == 'NotReady' and pre(LampB) != 'Done'))` | 커넥터 B: 예약된 충전을 기다리고 있음. 예약이 켜져 있고, 시작 시각과 끝 시각이 다르고, 이번 주기의 `SkipB`와 `RelayB`가 거짓이며, 차가 충전을 요구하거나, 차가 준비 안 됨이고 직전 주기에 완료를 표시하고 있지 않았다 |
| `Sharing` | `(RelayA and RelayB) or (RelayA and JoinLeftB > ms(0) and JoinLeftB <= ms(1000)) or (RelayB and JoinLeftA > ms(0) and JoinLeftA <= ms(1000))` | 집의 여유를 두 대의 몫으로 나누는 주기. 두 릴레이가 모두 붙어 있거나, 한쪽 릴레이가 붙어 있고 다른 쪽이 1초 안에 붙을 차례이다(이번 주기의 `JoinLeft`가 0보다 크고 1000 이하) |
| `SkipNewA` | `StopBtnA or OverCutA or RestCancelA or CarA == 'Full' or (CarA == 'NotReady' and pre(RelayA))` | 커넥터 A: 이번 주기에 충전이 끝날 까닭이 생김. 정지가 눌려 있거나, 초과 전류로 끊거나, 쉬던 요청이 취소되었거나, 차가 다 찼거나, 충전하던 차가 준비 안 됨으로 바뀌었다 |
| `SkipNewB` | `StopBtnB or OverCutB or RestCancelB or CarB == 'Full' or (CarB == 'NotReady' and pre(RelayB))` | 커넥터 B: 이번 주기에 충전이 끝날 까닭이 생김. 정지가 눌려 있거나, 초과 전류로 끊거나, 쉬던 요청이 취소되었거나, 차가 다 찼거나, 충전하던 차가 준비 안 됨으로 바뀌었다 |
| `StartNewA` | `StartPressA or AutoA` | 커넥터 A: 이번 주기에 시작을 새로 눌렀거나 예약 때문에 충전을 원함 |
| `StartNewB` | `StartPressB or AutoB` | 커넥터 B: 이번 주기에 시작을 새로 눌렀거나 예약 때문에 충전을 원함 |
| `StartPressA` | `StartBtnA and not pre(StartHeldA)` | 커넥터 A: 시작 버튼을 새로 누름. 직전 주기에는 눌려 있지 않았고 이번 주기에 눌려 있다 |
| `StartPressB` | `StartBtnB and not pre(StartHeldB)` | 커넥터 B: 시작 버튼을 새로 누름. 직전 주기에는 눌려 있지 않았고 이번 주기에 눌려 있다 |
| `StartReqA` | `StartBtnA and not StopBtnA and not OverCutA and not ClosedA and (StartPressA or (pre(StopHeldA) and pre(HoldLiveA)))` | 커넥터 A: 시작 요청. 정지가 눌려 있지 않고 초과 전류로 끊는 주기도 예약 시간 밖(`Closed`)도 아닌데 시작이 눌려 있으며, 시작을 이번 주기에 새로 눌렀거나, 정지를 이번 주기에 떼었고 직전 주기의 `HoldLiveA`가 참이었다 |
| `StartReqB` | `StartBtnB and not StopBtnB and not OverCutB and not ClosedB and (StartPressB or (pre(StopHeldB) and pre(HoldLiveB)))` | 커넥터 B: 시작 요청. 정지가 눌려 있지 않고 초과 전류로 끊는 주기도 예약 시간 밖(`Closed`)도 아닌데 시작이 눌려 있으며, 시작을 이번 주기에 새로 눌렀거나, 정지를 이번 주기에 떼었고 직전 주기의 `HoldLiveB`가 참이었다 |
| `StayA` | `pre(RelayA) and WantA and RoomOk` | 커넥터 A: 직전 주기에 충전 중이었고 이번 주기에도 계속 충전함 |
| `StayB` | `pre(RelayB) and WantB and RoomOk` | 커넥터 B: 직전 주기에 충전 중이었고 이번 주기에도 계속 충전함 |
| `StopPressA` | `StopBtnA and not pre(StopHeldA)` | 커넥터 A: 정지 버튼을 새로 누름. 직전 주기에는 눌려 있지 않았고 이번 주기에 눌려 있다 |
| `StopPressB` | `StopBtnB and not pre(StopHeldB)` | 커넥터 B: 정지 버튼을 새로 누름. 직전 주기에는 눌려 있지 않았고 이번 주기에 눌려 있다 |
| `UsablePressA` | `StartPressA and not (StopBtnA and pre(NeedPressA))` | 커넥터 A: 시작을 새로 눌렀고, 정지를 누르고 있는 동안이라면 직전 주기의 `NeedPressA`가 거짓이었음 |
| `UsablePressB` | `StartPressB and not (StopBtnB and pre(NeedPressB))` | 커넥터 B: 시작을 새로 눌렀고, 정지를 누르고 있는 동안이라면 직전 주기의 `NeedPressB`가 거짓이었음 |
| `WaitDueA` | `pre(PendingA) and pre(WaitTimeA) + ms(100) >= ms(60000)` | 커넥터 A: 기다리던 시작 요청을 받은 지 이번 주기로 60초가 됨 |
| `WaitDueB` | `pre(PendingB) and pre(WaitTimeB) + ms(100) >= ms(60000)` | 커넥터 B: 기다리던 시작 요청을 받은 지 이번 주기로 60초가 됨 |
| `WantA` | `CarA == 'Request' and not StopBtnA and not OverCutA and not RestCancelA and not ClosedA and (StartReqA or AutoA or pre(RelayA) or pre(PendingA) or PreWaitA)` | 커넥터 A: 차가 충전을 요구하고, 받아 둔 시작이 있거나 이번 주기에 시작 요청이 있거나 예약 때문에(`Auto`) 이번 주기에 충전을 원함. 정지가 눌려 있거나, 예약 시간 밖이거나, 초과 전류로 끊는 주기이거나, 기다리던 요청이 취소된 주기는 아니다. 전류가 모자라는지는 따지지 않는다 |
| `WantB` | `CarB == 'Request' and not StopBtnB and not OverCutB and not RestCancelB and not ClosedB and (StartReqB or AutoB or pre(RelayB) or pre(PendingB) or PreWaitB)` | 커넥터 B: 차가 충전을 요구하고, 받아 둔 시작이 있거나 이번 주기에 시작 요청이 있거나 예약 때문에(`Auto`) 이번 주기에 충전을 원함. 정지가 눌려 있거나, 예약 시간 밖이거나, 초과 전류로 끊는 주기이거나, 기다리던 요청이 취소된 주기는 아니다. 전류가 모자라는지는 따지지 않는다 |
| `WindowA` | `(Clock >= SchedStartA and Clock < SchedEndA) if SchedStartA <= SchedEndA else (Clock >= SchedStartA or Clock < SchedEndA)` | 커넥터 A: 현재 시각이 예약 시간 안임. 시작 시각이 된 1분부터 끝 시각이 되기 바로 전 1분까지이고, 끝 시각은 들어가지 않는다. 시작 시각이 끝 시각보다 크면 자정을 넘기는 시간이다. 시작 시각과 끝 시각이 같으면 늘 거짓이다. 예약이 켜졌는지는 따지지 않는다 |
| `WindowB` | `(Clock >= SchedStartB and Clock < SchedEndB) if SchedStartB <= SchedEndB else (Clock >= SchedStartB or Clock < SchedEndB)` | 커넥터 B: 현재 시각이 예약 시간 안임. 시작 시각이 된 1분부터 끝 시각이 되기 바로 전 1분까지이고, 끝 시각은 들어가지 않는다. 시작 시각이 끝 시각보다 크면 자정을 넘기는 시간이다. 시작 시각과 끝 시각이 같으면 늘 거짓이다. 예약이 켜졌는지는 따지지 않는다 |

## 열거형

### CarState

차의 상태. 괄호 안은 코드의 값이다

| 값 | 설명 |
|---|---|
| `NoCar` | (0) 차 없음 |
| `NotReady` | (1) 꽂혀 있으나 아직 전기를 받을 준비가 안 됨 |
| `Request` | (2) 충전을 요구함 |
| `Full` | (3) 다 참 |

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
| Auto | 말하고 있는 커넥터의 값. 커넥터 A는 `AutoA`, 커넥터 B는 `AutoB` |
| BeenFull | 말하고 있는 커넥터의 값. 커넥터 A는 `BeenFullA`, 커넥터 B는 `BeenFullB` |
| BeenOn | 말하고 있는 커넥터의 값. 커넥터 A는 `BeenOnA`, 커넥터 B는 `BeenOnB` |
| Cable | 말하고 있는 커넥터의 값. 커넥터 A는 `CableA`, 커넥터 B는 `CableB` |
| Car | 말하고 있는 커넥터의 값. 커넥터 A는 `CarA`, 커넥터 B는 `CarB` |
| ChargeRest | 말하고 있는 커넥터의 값. 커넥터 A는 `ChargeRestA`, 커넥터 B는 `ChargeRestB` |
| Closed | 말하고 있는 커넥터의 값. 커넥터 A는 `ClosedA`, 커넥터 B는 `ClosedB` |
| CutOther | 말하고 있는 커넥터의 값. 커넥터 A는 `CutOtherA`, 커넥터 B는 `CutOtherB` |
| EndedOther | 말하고 있는 커넥터의 값. 커넥터 A는 `EndedOtherA`, 커넥터 B는 `EndedOtherB` |
| HoldLive | 말하고 있는 커넥터의 값. 커넥터 A는 `HoldLiveA`, 커넥터 B는 `HoldLiveB` |
| JoinHold | 말하고 있는 커넥터의 값. 커넥터 A는 `JoinHoldA`, 커넥터 B는 `JoinHoldB` |
| JoinKeep | 말하고 있는 커넥터의 값. 커넥터 A는 `JoinKeepA`, 커넥터 B는 `JoinKeepB` |
| JoinLeft | 말하고 있는 커넥터의 값. 커넥터 A는 `JoinLeftA`, 커넥터 B는 `JoinLeftB` |
| JoinNew | 말하고 있는 커넥터의 값. 커넥터 A는 `JoinNewA`, 커넥터 B는 `JoinNewB` |
| JoinRefill | 말하고 있는 커넥터의 값. 커넥터 A는 `JoinRefillA`, 커넥터 B는 `JoinRefillB` |
| JustLowered | 말하고 있는 커넥터의 값. 커넥터 A는 `JustLoweredA`, 커넥터 B는 `JustLoweredB` |
| Lamp | 말하고 있는 커넥터의 값. 커넥터 A는 `LampA`, 커넥터 B는 `LampB` |
| LongRest | 말하고 있는 커넥터의 값. 커넥터 A는 `LongRestA`, 커넥터 B는 `LongRestB` |
| LowerAge | 말하고 있는 커넥터의 값. 커넥터 A는 `LowerAgeA`, 커넥터 B는 `LowerAgeB` |
| Meas | 말하고 있는 커넥터의 값. 커넥터 A는 `MeasA`, 커넥터 B는 `MeasB` |
| NeedPress | 말하고 있는 커넥터의 값. 커넥터 A는 `NeedPressA`, 커넥터 B는 `NeedPressB` |
| Offer | 말하고 있는 커넥터의 값. 커넥터 A는 `OfferA`, 커넥터 B는 `OfferB` |
| OverCut | 말하고 있는 커넥터의 값. 커넥터 A는 `OverCutA`, 커넥터 B는 `OverCutB` |
| OverDraw | 말하고 있는 커넥터의 값. 커넥터 A는 `OverDrawA`, 커넥터 B는 `OverDrawB` |
| OverNow | 말하고 있는 커넥터의 값. 커넥터 A는 `OverNowA`, 커넥터 B는 `OverNowB` |
| OverTime | 말하고 있는 커넥터의 값. 커넥터 A는 `OverTimeA`, 커넥터 B는 `OverTimeB` |
| PauseAge | 말하고 있는 커넥터의 값. 커넥터 A는 `PauseAgeA`, 커넥터 B는 `PauseAgeB` |
| Paused | 말하고 있는 커넥터의 값. 커넥터 A는 `PausedA`, 커넥터 B는 `PausedB` |
| Pending | 말하고 있는 커넥터의 값. 커넥터 A는 `PendingA`, 커넥터 B는 `PendingB` |
| PluggedNotFull | 말하고 있는 커넥터의 값. 커넥터 A는 `PluggedNotFullA`, 커넥터 B는 `PluggedNotFullB` |
| PreWait | 말하고 있는 커넥터의 값. 커넥터 A는 `PreWaitA`, 커넥터 B는 `PreWaitB` |
| PrevPauseAge | 말하고 있는 커넥터의 값. 커넥터 A는 `PrevPauseAgeA`, 커넥터 B는 `PrevPauseAgeB` |
| Ramp | 말하고 있는 커넥터의 값. 커넥터 A는 `RampA`, 커넥터 B는 `RampB` |
| Ready | 말하고 있는 커넥터의 값. 커넥터 A는 `ReadyA`, 커넥터 B는 `ReadyB` |
| RefillKeep | 말하고 있는 커넥터의 값. 커넥터 A는 `RefillKeepA`, 커넥터 B는 `RefillKeepB` |
| RefillLeft | 말하고 있는 커넥터의 값. 커넥터 A는 `RefillLeftA`, 커넥터 B는 `RefillLeftB` |
| RefillNow | 말하고 있는 커넥터의 값. 커넥터 A는 `RefillNowA`, 커넥터 B는 `RefillNowB` |
| Relay | 말하고 있는 커넥터의 값. 커넥터 A는 `RelayA`, 커넥터 B는 `RelayB` |
| RestCancel | 말하고 있는 커넥터의 값. 커넥터 A는 `RestCancelA`, 커넥터 B는 `RestCancelB` |
| RestKeep | 말하고 있는 커넥터의 값. 커넥터 A는 `RestKeepA`, 커넥터 B는 `RestKeepB` |
| RestStart | 말하고 있는 커넥터의 값. 커넥터 A는 `RestStartA`, 커넥터 B는 `RestStartB` |
| ResumeNow | 말하고 있는 커넥터의 값. 커넥터 A는 `ResumeNowA`, 커넥터 B는 `ResumeNowB` |
| ResumeOk | 말하고 있는 커넥터의 값. 커넥터 A는 `ResumeOkA`, 커넥터 B는 `ResumeOkB` |
| Rising | 말하고 있는 커넥터의 값. 커넥터 A는 `RisingA`, 커넥터 B는 `RisingB` |
| RoomTime | 말하고 있는 커넥터의 값. 커넥터 A는 `RoomTimeA`, 커넥터 B는 `RoomTimeB` |
| SchedEnd | 말하고 있는 커넥터의 값. 커넥터 A는 `SchedEndA`, 커넥터 B는 `SchedEndB` |
| SchedOn | 말하고 있는 커넥터의 값. 커넥터 A는 `SchedOnA`, 커넥터 B는 `SchedOnB` |
| SchedStart | 말하고 있는 커넥터의 값. 커넥터 A는 `SchedStartA`, 커넥터 B는 `SchedStartB` |
| SchedWait | 말하고 있는 커넥터의 값. 커넥터 A는 `SchedWaitA`, 커넥터 B는 `SchedWaitB` |
| Skip | 말하고 있는 커넥터의 값. 커넥터 A는 `SkipA`, 커넥터 B는 `SkipB` |
| SkipNew | 말하고 있는 커넥터의 값. 커넥터 A는 `SkipNewA`, 커넥터 B는 `SkipNewB` |
| StartBtn | 말하고 있는 커넥터의 값. 커넥터 A는 `StartBtnA`, 커넥터 B는 `StartBtnB` |
| StartHeld | 말하고 있는 커넥터의 값. 커넥터 A는 `StartHeldA`, 커넥터 B는 `StartHeldB` |
| StartNew | 말하고 있는 커넥터의 값. 커넥터 A는 `StartNewA`, 커넥터 B는 `StartNewB` |
| StartPress | 말하고 있는 커넥터의 값. 커넥터 A는 `StartPressA`, 커넥터 B는 `StartPressB` |
| StartReq | 말하고 있는 커넥터의 값. 커넥터 A는 `StartReqA`, 커넥터 B는 `StartReqB` |
| Stay | 말하고 있는 커넥터의 값. 커넥터 A는 `StayA`, 커넥터 B는 `StayB` |
| StopBtn | 말하고 있는 커넥터의 값. 커넥터 A는 `StopBtnA`, 커넥터 B는 `StopBtnB` |
| StopHeld | 말하고 있는 커넥터의 값. 커넥터 A는 `StopHeldA`, 커넥터 B는 `StopHeldB` |
| StopPress | 말하고 있는 커넥터의 값. 커넥터 A는 `StopPressA`, 커넥터 B는 `StopPressB` |
| UsablePress | 말하고 있는 커넥터의 값. 커넥터 A는 `UsablePressA`, 커넥터 B는 `UsablePressB` |
| WaitDue | 말하고 있는 커넥터의 값. 커넥터 A는 `WaitDueA`, 커넥터 B는 `WaitDueB` |
| WaitTime | 말하고 있는 커넥터의 값. 커넥터 A는 `WaitTimeA`, 커넥터 B는 `WaitTimeB` |
| Want | 말하고 있는 커넥터의 값. 커넥터 A는 `WantA`, 커넥터 B는 `WantB` |
| WasOpen | 말하고 있는 커넥터의 값. 커넥터 A는 `WasOpenA`, 커넥터 B는 `WasOpenB` |
| Window | 말하고 있는 커넥터의 값. 커넥터 A는 `WindowA`, 커넥터 B는 `WindowB` |
| ctrl_init | 전원이 들어올 때 한 번 불리는 함수. 제어기의 모든 신호를 사전에 적힌 처음 값으로 되돌린다 |
| ctrl_step | 100ms마다 한 번 불려 입력을 읽고 같은 주기의 출력을 쓰는 함수 |

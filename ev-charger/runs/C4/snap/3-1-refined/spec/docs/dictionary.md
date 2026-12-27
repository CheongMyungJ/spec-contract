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
| `HomeLimit` | 0..1000 dA | 집 전체(다른 전기 제품과 충전기를 합친 것)에 허용된 전류 한도. 입력 home_limit_da. 1 dA = 0.1A. 10.0A(100)보다 작은 값은 잘못 들어온 것으로 보고 Limit에서 20A로 바꾼다 |  |
| `HomeLoad` | -2147483648..2147483647 dA | 충전기를 뺀 집 안의 다른 전기 제품이 쓰는 전류의 합. 입력 home_load_da. 1 dA = 0.1A. 정상이면 0~1000이고, 센서가 이상하면 이 범위를 벗어난 값이 들어온다 |  |
| `MeasA` | 0..400 dA | 커넥터 A. 차가 실제로 쓰고 있는 전류의 측정값. 입력 meas_a_da. 1 dA = 0.1A |  |
| `MeasB` | 0..400 dA | 커넥터 B. 차가 실제로 쓰고 있는 전류의 측정값. 입력 meas_b_da. 1 dA = 0.1A |  |
| `StartBtnA` | bool | 커넥터 A. 시작 버튼을 누르고 있는지. 입력 start_btn_a. 참=1, 거짓=0 |  |
| `StartBtnB` | bool | 커넥터 B. 시작 버튼을 누르고 있는지. 입력 start_btn_b. 참=1, 거짓=0 |  |
| `StopBtnA` | bool | 커넥터 A. 정지 버튼을 누르고 있는지. 입력 stop_btn_a. 참=1, 거짓=0 |  |
| `StopBtnB` | bool | 커넥터 B. 정지 버튼을 누르고 있는지. 입력 stop_btn_b. 참=1, 거짓=0 |  |

## 소유자: charger

| 이름 | 형 | 설명 | 출처 | 언급이 없을 때 |
|---|---|---|---|---|
| `BadCount` | 0..601 | 내부 상태. 집 전류 센서가 이상한 값을 낸 연속 주기 수. 1주기는 100ms이고 600이면 60초, 601이면 60초를 넘긴 것이다. 전원을 켜고 정상값을 받기 전에도 601로 본다 |  | 없음 (항상 결정됨을 증명) |
| `FinishedA` | bool | 커넥터 A. 내부 상태. 차가 다 찼다고 해서 끝난 뒤 아직 차가 다시 요구하지도, 차를 뽑지도, 다시 시작하지도 않았는지 |  | 없음 (항상 결정됨을 증명) |
| `FinishedB` | bool | 커넥터 B. 내부 상태. 차가 다 찼다고 해서 끝난 뒤 아직 차가 다시 요구하지도, 차를 뽑지도, 다시 시작하지도 않았는지 |  | 없음 (항상 결정됨을 증명) |
| `HeldStartA` | bool | 커넥터 A. 내부 상태. 시작 버튼이 눌린 채 정지 버튼이 충전을 끊었고, 그 뒤 지금까지 두 버튼이 계속 눌려 있으며 차가 빠지거나 다 차지도 않았는지 |  | 없음 (항상 결정됨을 증명) |
| `HeldStartB` | bool | 커넥터 B. 내부 상태. 시작 버튼이 눌린 채 정지 버튼이 충전을 끊었고, 그 뒤 지금까지 두 버튼이 계속 눌려 있으며 차가 빠지거나 다 차지도 않았는지 |  | 없음 (항상 결정됨을 증명) |
| `JoinLeftA` | 0..300 | 커넥터 A. 내부 상태. 충전할 수 있는데 다른 커넥터 때문에 전기를 늦춰 붙일 때, 붙일 때까지 남은 주기 수. 1주기는 100ms이고 10이면 1초, 100이면 10초, 300이면 30초이다. 0이면 이런 차례를 기다리는 중이 아니다 |  | 없음 (항상 결정됨을 증명) |
| `JoinLeftB` | 0..300 | 커넥터 B. 내부 상태. 충전할 수 있는데 다른 커넥터 때문에 전기를 늦춰 붙일 때, 붙일 때까지 남은 주기 수. 1주기는 100ms이고 10이면 1초, 100이면 10초, 300이면 30초이다. 0이면 이런 차례를 기다리는 중이 아니다 |  | 없음 (항상 결정됨을 증명) |
| `LampA` | {Off, Plugged, Charging, Done, Waiting} | 커넥터 A. 표시등. 출력 lamp_a. Off=0 꺼짐, Plugged=1 차가 꽂혀 있음, Charging=2 충전 중, Done=3 완료, Waiting=4 기다리는 중 |  | 없음 (항상 결정됨을 증명) |
| `LampB` | {Off, Plugged, Charging, Done, Waiting} | 커넥터 B. 표시등. 출력 lamp_b. Off=0 꺼짐, Plugged=1 차가 꽂혀 있음, Charging=2 충전 중, Done=3 완료, Waiting=4 기다리는 중 |  | 없음 (항상 결정됨을 증명) |
| `LastLoad` | 0..1000 dA | 내부 상태. 집의 다른 전기 제품이 쓰는 전류(HomeLoad)의 마지막 정상값. 이번 주기가 정상이면 이번 값이다. 1 dA = 0.1A |  | 없음 (항상 결정됨을 증명) |
| `Limit` | 100..1000 dA | 내부 값. 실제로 지키는 집 한도. 이번 주기의 HomeLimit으로만 정한다. 쉰 까닭을 가릴 때(ShortStart) 직전 주기의 값도 쓴다. 1 dA = 0.1A |  | 없음 (항상 결정됨을 증명) |
| `LongRestA` | bool | 커넥터 A. 내부 상태. 가장 최근의 쉼이 횟수에 넣는 쉼(ShortStart)이고 1시간 안에 세 번째나 그 뒤의 것인지. 참이면 쉬기 시작한 때부터 5분이 지나야 다시 충전한다 |  | 없음 (항상 결정됨을 증명) |
| `LongRestB` | bool | 커넥터 B. 내부 상태. 가장 최근의 쉼이 횟수에 넣는 쉼(ShortStart)이고 1시간 안에 세 번째나 그 뒤의 것인지. 참이면 쉬기 시작한 때부터 5분이 지나야 다시 충전한다 |  | 없음 (항상 결정됨을 증명) |
| `OfferA` | 0..320 dA | 커넥터 A. 차에 써도 된다고 알려 주는 최대 전류. 출력 offer_a_da. 1 dA = 0.1A, 0은 전류를 주지 않음 |  | 없음 (항상 결정됨을 증명) |
| `OfferB` | 0..320 dA | 커넥터 B. 차에 써도 된다고 알려 주는 최대 전류. 출력 offer_b_da. 1 dA = 0.1A, 0은 전류를 주지 않음 |  | 없음 (항상 결정됨을 증명) |
| `OverCountA` | 0..51 | 커넥터 A. 내부 상태. 전기가 통하던 동안(직전 주기의 Relay가 참) 측정 전류가 직전 주기에 내준 전류보다 1.0A 넘게 많았던 연속 주기 수. 1주기는 100ms이고 50이면 5초, 51이면 5초를 넘긴 것이다 |  | 없음 (항상 결정됨을 증명) |
| `OverCountB` | 0..51 | 커넥터 B. 내부 상태. 전기가 통하던 동안(직전 주기의 Relay가 참) 측정 전류가 직전 주기에 내준 전류보다 1.0A 넘게 많았던 연속 주기 수. 1주기는 100ms이고 50이면 5초, 51이면 5초를 넘긴 것이다 |  | 없음 (항상 결정됨을 증명) |
| `PrevRestAgeA` | 0..36001 | 커넥터 A. 내부 상태. 횟수에 넣는 쉼 가운데 가장 최근 것의 바로 앞 것을 시작한 주기 뒤 지난 주기 수. 36001이면 1시간을 넘겼거나 그런 쉼이 없는 것이다. 차가 빠지면 36001이 된다 |  | 없음 (항상 결정됨을 증명) |
| `PrevRestAgeB` | 0..36001 | 커넥터 B. 내부 상태. 횟수에 넣는 쉼 가운데 가장 최근 것의 바로 앞 것을 시작한 주기 뒤 지난 주기 수. 36001이면 1시간을 넘겼거나 그런 쉼이 없는 것이다. 차가 빠지면 36001이 된다 |  | 없음 (항상 결정됨을 증명) |
| `RelayA` | bool | 커넥터 A. 전원 릴레이. 출력 relay_a. 참=1 붙음(전기가 통함), 거짓=0 떨어짐 |  | 없음 (항상 결정됨을 증명) |
| `RelayB` | bool | 커넥터 B. 전원 릴레이. 출력 relay_b. 참=1 붙음(전기가 통함), 거짓=0 떨어짐 |  | 없음 (항상 결정됨을 증명) |
| `RequestA` | bool | 커넥터 A. 내부 상태. 받아들인 시작 요청이 아직 살아 있는지 |  | 없음 (항상 결정됨을 증명) |
| `RequestB` | bool | 커넥터 B. 내부 상태. 받아들인 시작 요청이 아직 살아 있는지 |  | 없음 (항상 결정됨을 증명) |
| `RestAgeA` | 0..36001 | 커넥터 A. 내부 상태. 가장 최근에 횟수에 넣는 쉼을 시작한 주기(ShortStart)를 0으로 두고 그 뒤 지난 주기 수. 1주기는 100ms이고 3000이면 5분, 36000이면 1시간, 36001이면 1시간을 넘겼거나 그런 쉼이 없는 것이다. 차가 빠지면 36001이 된다 |  | 없음 (항상 결정됨을 증명) |
| `RestAgeB` | 0..36001 | 커넥터 B. 내부 상태. 가장 최근에 횟수에 넣는 쉼을 시작한 주기(ShortStart)를 0으로 두고 그 뒤 지난 주기 수. 1주기는 100ms이고 3000이면 5분, 36000이면 1시간, 36001이면 1시간을 넘겼거나 그런 쉼이 없는 것이다. 차가 빠지면 36001이 된다 |  | 없음 (항상 결정됨을 증명) |
| `RestingA` | bool | 커넥터 A. 내부 상태. 쉬는 중. 시작 요청이 살아 있고 차도 충전을 요구했지만, 집의 여유가 6A보다 적거나, 돌아온 뒤 기다려야 할 시간(10초, 세 번째 쉼이면 5분)이 남아 전기를 끊어 두고 있는지. 쉬는 동안 차가 준비 안 됨으로 바뀌어도, 쉼이 끝나고 전기를 붙일 차례(JoinLeft)를 기다리는 동안에도 전기가 통할 때까지 참이다 |  | 없음 (항상 결정됨을 증명) |
| `RestingB` | bool | 커넥터 B. 내부 상태. 쉬는 중. 시작 요청이 살아 있고 차도 충전을 요구했지만, 집의 여유가 6A보다 적거나, 돌아온 뒤 기다려야 할 시간(10초, 세 번째 쉼이면 5분)이 남아 전기를 끊어 두고 있는지. 쉬는 동안 차가 준비 안 됨으로 바뀌어도, 쉼이 끝나고 전기를 붙일 차례(JoinLeft)를 기다리는 동안에도 전기가 통할 때까지 참이다 |  | 없음 (항상 결정됨을 증명) |
| `RoomCount` | 0..100 | 내부 상태. 집 전류 센서가 정상이면서 집의 여유가 6A 이상(RoomOk)으로 이어진 연속 주기 수. 두 커넥터가 함께 쓴다. 여유가 돌아온 첫 주기가 1이고, 1주기는 100ms이며 100이면 10초 이상이다. 쉬지 않는 동안에도 센다 |  | 없음 (항상 결정됨을 증명) |
| `StartSeenA` | bool | 커넥터 A. 내부 상태. 마지막 주기에 시작 버튼이 눌려 있었는지. 전원을 켤 때는 눌려 있었던 것으로 본다 |  | 없음 (항상 결정됨을 증명) |
| `StartSeenB` | bool | 커넥터 B. 내부 상태. 마지막 주기에 시작 버튼이 눌려 있었는지. 전원을 켤 때는 눌려 있었던 것으로 본다 |  | 없음 (항상 결정됨을 증명) |
| `WaitCountA` | 0..601 | 커넥터 A. 내부 상태. 시작을 받은 뒤 차가 요구하기를 기다린 주기 수. 시작을 받은 주기가 0이고, 1주기는 100ms이며 600이면 60.0초, 601이면 60초가 지난 것이다. 집의 여유가 모자라 쉬는 동안(Resting)과 전기를 붙일 차례를 기다리는 동안(JoinLeft가 0보다 큼)은 세지 않는다 |  | 없음 (항상 결정됨을 증명) |
| `WaitCountB` | 0..601 | 커넥터 B. 내부 상태. 시작을 받은 뒤 차가 요구하기를 기다린 주기 수. 시작을 받은 주기가 0이고, 1주기는 100ms이며 600이면 60.0초, 601이면 60초가 지난 것이다. 집의 여유가 모자라 쉬는 동안(Resting)과 전기를 붙일 차례를 기다리는 동안(JoinLeft가 0보다 큼)은 세지 않는다 |  | 없음 (항상 결정됨을 증명) |

## 정의식

| 이름 | 식 | 설명 |
|---|---|---|
| `BlockedA` | `CarA in {'NoCar','Full'} or StopBtnA or OverTripA` | 커넥터 A. 시작을 받을 수 없는 상황. 차가 없거나, 다 찼거나, 정지 버튼이 눌려 있거나, 과전류 지속이다 |
| `BlockedB` | `CarB in {'NoCar','Full'} or StopBtnB or OverTripB` | 커넥터 B. 시작을 받을 수 없는 상황. 차가 없거나, 다 찼거나, 정지 버튼이 눌려 있거나, 과전류 지속이다 |
| `Both` | `(RelayA and RelayB) or (RelayA and 1 <= JoinLeftB and JoinLeftB <= 10) or (RelayB and 1 <= JoinLeftA and JoinLeftA <= 10)` | 전류를 둘로 나눌 때. 이번 주기에 두 커넥터에 모두 전기가 통하거나, 한쪽에 전기가 통하고 다른 쪽이 1초(10주기) 안에 붙을 차례이다(JoinLeft가 1 이상 10 이하). 그래서 새 커넥터가 붙기 1초 전에 충전 중인 쪽의 전류를 먼저 낮춘다 |
| `CanA` | `DemandA and RoomOk and (pre(RelayA) or not pre(RestingA) or RestDoneA)` | 커넥터 A. 충전할 수 있음. 전류가 필요하고(Demand) 집의 여유가 6A 이상이며(RoomOk), 직전 주기에 전기가 통했거나, 쉬는 중이 아니었거나, 쉼이 끝났다(RestDone). 다른 커넥터는 따지지 않는다 |
| `CanB` | `DemandB and RoomOk and (pre(RelayB) or not pre(RestingB) or RestDoneB)` | 커넥터 B. 충전할 수 있음. 전류가 필요하고(Demand) 집의 여유가 6A 이상이며(RoomOk), 직전 주기에 전기가 통했거나, 쉬는 중이 아니었거나, 쉼이 끝났다(RestDone). 다른 커넥터는 따지지 않는다 |
| `CapA` | `min(min(CableA, CableB), Room // 2) if Both else min(CableA, Room)` | 커넥터 A. 줄 수 있는 가장 큰 전류(dA). 둘로 나눌 때(Both)는 두 케이블이 버티는 값과 집의 여유의 절반(0.1A 아래는 버림) 가운데 가장 작은 값, 아니면 자기 케이블이 버티는 값과 집의 여유 가운데 작은 값이다. 둘로 나눌 때는 6A(60 dA)보다 작을 수 있고 가장 작으면 3A(30 dA)이다 |
| `CapB` | `min(min(CableA, CableB), Room // 2) if Both else min(CableB, Room)` | 커넥터 B. 줄 수 있는 가장 큰 전류(dA). 둘로 나눌 때(Both)는 두 케이블이 버티는 값과 집의 여유의 절반(0.1A 아래는 버림) 가운데 가장 작은 값, 아니면 자기 케이블이 버티는 값과 집의 여유 가운데 작은 값이다. 둘로 나눌 때는 6A(60 dA)보다 작을 수 있고 가장 작으면 3A(30 dA)이다 |
| `DemandA` | `RequestA and CarA == 'Wants'` | 커넥터 A. 전류가 필요함. 이번 주기에 시작 요청이 살아 있고 차가 충전을 요구한다. 지금 전기가 통하는지는 따지지 않는다 |
| `DemandB` | `RequestB and CarB == 'Wants'` | 커넥터 B. 전류가 필요함. 이번 주기에 시작 요청이 살아 있고 차가 충전을 요구한다. 지금 전기가 통하는지는 따지지 않는다 |
| `HomeOk` | `0 <= HomeLoad and HomeLoad <= 1000` | 집 전류 센서 정상. HomeLoad가 0 이상 1000 dA(100A) 이하이다 |
| `OverTripA` | `OverCountA == 51` | 커넥터 A. 과전류 지속. 측정 전류가 내준 전류보다 1.0A 넘게 많은 상태가 5초(50주기)를 넘겨 이어졌다 |
| `OverTripB` | `OverCountB == 51` | 커넥터 B. 과전류 지속. 측정 전류가 내준 전류보다 1.0A 넘게 많은 상태가 5초(50주기)를 넘겨 이어졌다 |
| `QueuedA` | `JoinLeftA > 0` | 커넥터 A. 전기를 붙일 차례를 기다림. 충전할 수 있지만 다른 커넥터 때문에 1초나 10초나 30초를 늦춰 붙이려고 기다리는 중이다 |
| `QueuedB` | `JoinLeftB > 0` | 커넥터 B. 전기를 붙일 차례를 기다림. 충전할 수 있지만 다른 커넥터 때문에 1초나 10초나 30초를 늦춰 붙이려고 기다리는 중이다 |
| `RestDoneA` | `RoomCount == 100 and (not pre(LongRestA) or pre(RestAgeA) + 1 >= 3000)` | 커넥터 A. 쉼이 끝남. 센서가 정상인 채 여유(RoomOk)가 100주기(10초) 이어졌고, 1시간 안에 세 번째나 그 뒤의 쉼이면 쉬기 시작한 주기에서 3000주기(5분)도 지났다 |
| `RestDoneB` | `RoomCount == 100 and (not pre(LongRestB) or pre(RestAgeB) + 1 >= 3000)` | 커넥터 B. 쉼이 끝남. 센서가 정상인 채 여유(RoomOk)가 100주기(10초) 이어졌고, 1시간 안에 세 번째나 그 뒤의 쉼이면 쉬기 시작한 주기에서 3000주기(5분)도 지났다 |
| `RestStartA` | `RestingA and not pre(RestingA)` | 커넥터 A. 쉬기 시작함. 이번 주기에 쉬는 중이고 직전 주기에는 아니었다 |
| `RestStartB` | `RestingB and not pre(RestingB)` | 커넥터 B. 쉬기 시작함. 이번 주기에 쉬는 중이고 직전 주기에는 아니었다 |
| `RiseA` | `320 if not pre(RelayA) else (pre(OfferA) + 1 if Both else max(pre(OfferA) + 1, 60))` | 커넥터 A. 올릴 수 있는 한계(dA). 직전 주기에 전기가 통했으면 그때 내준 전류에 0.1A를 더한 값이다. 1주기에 0.1A이면 1초에 1.0A이다. 다만 둘로 나누지 않을 때(Both가 아님)는 그 값이 6A(60 dA)보다 작으면 60이다. 직전 주기에 전기가 통하지 않았으면 한계가 없다는 뜻으로 가장 큰 값 320이다 |
| `RiseB` | `320 if not pre(RelayB) else (pre(OfferB) + 1 if Both else max(pre(OfferB) + 1, 60))` | 커넥터 B. 올릴 수 있는 한계(dA). 직전 주기에 전기가 통했으면 그때 내준 전류에 0.1A를 더한 값이다. 1주기에 0.1A이면 1초에 1.0A이다. 다만 둘로 나누지 않을 때(Both가 아님)는 그 값이 6A(60 dA)보다 작으면 60이다. 직전 주기에 전기가 통하지 않았으면 한계가 없다는 뜻으로 가장 큰 값 320이다 |
| `Room` | `Limit - LastLoad if BadCount <= 600 else 0` | 집의 여유. 집 한도(Limit)에서 다른 전기 제품이 쓰는 전류를 뺀, 두 커넥터의 차가 합쳐서 쓸 수 있는 전류(dA). 이번 주기의 Limit, LastLoad, BadCount로 구하고 음수일 수 있다. 센서가 이상해도 60초까지는 마지막 정상값으로 구하고, 60초를 넘기거나 전원을 켠 뒤 정상값을 받은 적이 없으면 0으로 본다 |
| `RoomOk` | `Room >= 60` | 집의 여유가 6A(60 dA) 이상이다. 차가 한 대이든 두 대이든 같다 |
| `ShortStartA` | `RestStartA and pre(RelayA) and BadCount <= 600 and pre(Limit) - LastLoad < 60` | 커넥터 A. 횟수에 넣는 쉼을 시작함. 이번 주기에 쉬기 시작했고(RestStart) 직전 주기까지 전기가 통하고 있었으며, 집 전류 센서가 60초 넘게 이상해서 쉬는 것이 아니다(BadCount가 600 이하), 직전 주기의 집 한도(Limit)로 따져도 이번 주기의 집의 다른 전류(LastLoad) 때문에 여유가 6A보다 적다. 곧 충전하다가 집의 다른 제품이 많이 써서 쉰 것이다. 시작할 때부터 모자라 쉰 것과, 직전 주기의 집 한도 그대로였으면 모자라지 않았을 것(집 한도 입력이 이번 주기에 줄어서 모자라게 된 것)은 세지 않는다 |
| `ShortStartB` | `RestStartB and pre(RelayB) and BadCount <= 600 and pre(Limit) - LastLoad < 60` | 커넥터 B. 횟수에 넣는 쉼을 시작함. 이번 주기에 쉬기 시작했고(RestStart) 직전 주기까지 전기가 통하고 있었으며, 집 전류 센서가 60초 넘게 이상해서 쉬는 것이 아니다(BadCount가 600 이하), 직전 주기의 집 한도(Limit)로 따져도 이번 주기의 집의 다른 전류(LastLoad) 때문에 여유가 6A보다 적다. 곧 충전하다가 집의 다른 제품이 많이 써서 쉰 것이다. 시작할 때부터 모자라 쉰 것과, 직전 주기의 집 한도 그대로였으면 모자라지 않았을 것(집 한도 입력이 이번 주기에 줄어서 모자라게 된 것)은 세지 않는다 |
| `StartPressA` | `StartBtnA and not StopBtnA and (not pre(StartSeenA) or pre(HeldStartA))` | 커넥터 A. 시작을 누름. 이번 주기에 시작 버튼이 눌려 있고 정지 버튼은 눌려 있지 않으며, 직전 주기에 시작 버튼이 눌려 있지 않았거나(새로 누름) 직전 주기의 HeldStart가 참이다(시작 버튼을 누른 채 정지 버튼으로 충전을 끊었다가 지금 정지 버튼을 뗌) |
| `StartPressB` | `StartBtnB and not StopBtnB and (not pre(StartSeenB) or pre(HeldStartB))` | 커넥터 B. 시작을 누름. 이번 주기에 시작 버튼이 눌려 있고 정지 버튼은 눌려 있지 않으며, 직전 주기에 시작 버튼이 눌려 있지 않았거나(새로 누름) 직전 주기의 HeldStart가 참이다(시작 버튼을 누른 채 정지 버튼으로 충전을 끊었다가 지금 정지 버튼을 뗌) |
| `StopCutA` | `pre(RelayA) and StopBtnA and CarA == 'Wants' and not OverTripA` | 커넥터 A. 정지 버튼이 충전을 끊음. 직전 주기에 전기가 통했고 이번 주기에 정지 버튼이 눌려 있으며, 차는 계속 요구하고 있고 과전류 지속도 아니다 |
| `StopCutB` | `pre(RelayB) and StopBtnB and CarB == 'Wants' and not OverTripB` | 커넥터 B. 정지 버튼이 충전을 끊음. 직전 주기에 전기가 통했고 이번 주기에 정지 버튼이 눌려 있으며, 차는 계속 요구하고 있고 과전류 지속도 아니다 |
| `WaitOverA` | `WaitCountA == 601` | 커넥터 A. 기다림 끝. 시작을 받은 뒤 차가 요구하지 않은 채 60초(600주기)가 지났다. 601번째 주기에 차가 처음 요구해도 지난 것으로 본다 |
| `WaitOverB` | `WaitCountB == 601` | 커넥터 B. 기다림 끝. 시작을 받은 뒤 차가 요구하지 않은 채 60초(600주기)가 지났다. 601번째 주기에 차가 처음 요구해도 지난 것으로 본다 |
| `WithdrawnA` | `pre(RelayA) and CarA == 'NotReady' and not StartPressA` | 커넥터 A. 차가 요구를 거둠. 직전 주기에 전기가 통했는데 이번 주기에 차가 준비 안 됨이고 시작 버튼을 새로 누르지도 않았다 |
| `WithdrawnB` | `pre(RelayB) and CarB == 'NotReady' and not StartPressB` | 커넥터 B. 차가 요구를 거둠. 직전 주기에 전기가 통했는데 이번 주기에 차가 준비 안 됨이고 시작 버튼을 새로 누르지도 않았다 |

## 용어

| 용어 | 뜻 |
|---|---|
| Blocked | 살펴보는 커넥터의 BlockedA 또는 BlockedB |
| Cable | 살펴보는 커넥터의 CableA 또는 CableB |
| Can | 살펴보는 커넥터의 CanA 또는 CanB |
| Cap | 살펴보는 커넥터의 CapA 또는 CapB |
| Car | 살펴보는 커넥터의 CarA 또는 CarB |
| Demand | 살펴보는 커넥터의 DemandA 또는 DemandB |
| Finished | 살펴보는 커넥터의 FinishedA 또는 FinishedB |
| HeldStart | 살펴보는 커넥터의 HeldStartA 또는 HeldStartB |
| JoinLeft | 살펴보는 커넥터의 JoinLeftA 또는 JoinLeftB |
| Lamp | 살펴보는 커넥터의 LampA 또는 LampB |
| LongRest | 살펴보는 커넥터의 LongRestA 또는 LongRestB |
| Meas | 살펴보는 커넥터의 MeasA 또는 MeasB |
| Offer | 살펴보는 커넥터의 OfferA 또는 OfferB |
| OverCount | 살펴보는 커넥터의 OverCountA 또는 OverCountB |
| OverTrip | 살펴보는 커넥터의 OverTripA 또는 OverTripB |
| PrevRestAge | 살펴보는 커넥터의 PrevRestAgeA 또는 PrevRestAgeB |
| Queued | 살펴보는 커넥터의 QueuedA 또는 QueuedB |
| Relay | 살펴보는 커넥터의 RelayA 또는 RelayB |
| Request | 살펴보는 커넥터의 RequestA 또는 RequestB |
| RestAge | 살펴보는 커넥터의 RestAgeA 또는 RestAgeB |
| RestDone | 살펴보는 커넥터의 RestDoneA 또는 RestDoneB |
| RestStart | 살펴보는 커넥터의 RestStartA 또는 RestStartB |
| Resting | 살펴보는 커넥터의 RestingA 또는 RestingB |
| Rise | 살펴보는 커넥터의 RiseA 또는 RiseB |
| ShortStart | 살펴보는 커넥터의 ShortStartA 또는 ShortStartB |
| StartBtn | 살펴보는 커넥터의 StartBtnA 또는 StartBtnB |
| StartPress | 살펴보는 커넥터의 StartPressA 또는 StartPressB |
| StartSeen | 살펴보는 커넥터의 StartSeenA 또는 StartSeenB |
| StopBtn | 살펴보는 커넥터의 StopBtnA 또는 StopBtnB |
| StopCut | 살펴보는 커넥터의 StopCutA 또는 StopCutB |
| WaitCount | 살펴보는 커넥터의 WaitCountA 또는 WaitCountB |
| WaitOver | 살펴보는 커넥터의 WaitOverA 또는 WaitOverB |
| Withdrawn | 살펴보는 커넥터의 WithdrawnA 또는 WithdrawnB |
| 계산 순서 | 한 주기 안에서 이번 주기의 값을 서로 쓰므로 다음 순서로 구한다. (1) Limit, LastLoad, BadCount, Room, RoomOk, RoomCount. (2) 두 커넥터 모두 OverCount, WaitCount, Request, Finished. (3) 두 커넥터 모두 Demand, RestDone, Can. (4) 두 커넥터 모두 JoinLeft, Relay. (5) Both, 두 커넥터 모두 Cap, Rise, Offer. (6) 두 커넥터 모두 Resting, LongRest, PrevRestAge, RestAge, Lamp. (7) 마지막에 HeldStart와 StartSeen. pre( )가 붙은 것과 '직전 주기의'라고 적은 것은 모두 앞 호출이 끝났을 때의 값이므로, 새 값을 구하는 동안 덮어쓰지 않는다 |
| 주기 | ctrl_step이 한 번 불리는 것. 100ms마다 한 번이다. 모든 요구사항은 이번 주기의 입력으로 같은 주기의 출력을 정한다. '직전 주기'의 값은 바로 앞 호출이 끝났을 때의 값이고, 첫 호출에서는 ctrl_init이 정한 처음 값이다 |
| 처음 값 | ctrl_init이 정하는 값. 커넥터마다 Request=거짓, Finished=거짓, StartSeen=참, HeldStart=거짓, Resting=거짓, JoinLeft=0, OverCount=0, WaitCount=0, RestAge=36001, PrevRestAge=36001, LongRest=거짓, Relay=거짓(0), Offer=0, Lamp=Off(0)이고, 함께 쓰는 RoomCount=0, LastLoad=0, BadCount=601, Limit=200이다. 전원이 다시 들어올 때도 언제나 이 값에서 시작한다 |
| 커넥터 이름 규칙 | 이름 끝의 A와 B는 커넥터이다(CarA는 입력 car_a, CarB는 car_b). 두 커넥터의 규칙은 똑같다. 다만 둘이 같은 주기에 붙을 수 있게 되면 B만 늦춰 붙일 수 있다(CHG-039). 문장에서 A, B를 뗀 이름(Car, Relay 등)은 살펴보는 한 커넥터의 것이고, 문장마다 커넥터 A에 한 번, B에 한 번 적용한다. '다른 커넥터의'가 붙으면 나머지 한 커넥터의 것이다. HomeLimit, HomeLoad, Limit, LastLoad, BadCount, HomeOk, Room, RoomOk, RoomCount, Both는 두 커넥터가 함께 쓰는 하나이다 |
| 합격 기준 읽는 법 | 합격 기준의 _a는 _b로 바꾸어도 똑같이 합격해야 한다. 다만 두 커넥터가 같은 호출에서 함께 붙을 수 있게 되는 시험은 바꾸지 않는다(B만 늦춰 붙일 수 있다, CHG-039). 따로 적지 않으면 다른 커넥터는 차 없음(0)이고 버튼은 0이며, 집 한도는 100(10.0A) 이상이다. '집의 여유'는 집 한도에서 집의 다른 전류를 뺀 값이다 |

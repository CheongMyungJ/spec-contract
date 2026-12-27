<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# 신호 사전

계약에 쓰이는 이름은 모두 여기서 한 번만 정의합니다.

값은 한 단계(레지스터 접근 하나, 명령 하나의 처리, 리셋 같은 사건 하나)가 끝났을 때의 값이고 `pre(x)`는 직전 단계의 값입니다. '대상 …'이나 '살펴보는 …'은 임의로 고른 하나를 뜻하며 단계가 지나도 같은 것을 가리킵니다. 그래서 그렇게 쓴 계약은 모든 대상에서 성립합니다.

## 소유자: input

| 이름 | 형 | 설명 | 출처 |
|---|---|---|---|
| `Cable` | 60..320 dA | 꽂힌 케이블이 버티는 전류. 입력 cable_a_da. 1 dA = 0.1A |  |
| `Car` | {NoCar, NotReady, Wants, Full} | 차의 상태. 입력 car_a. NoCar=0 차 없음, NotReady=1 꽂혀 있으나 전기를 받을 준비가 안 됨, Wants=2 충전을 요구함, Full=3 다 참 |  |
| `HomeLimit` | 0..1000 dA | 집 전체(다른 전기 제품과 충전기를 합친 것)에 허용된 전류 한도. 입력 home_limit_da. 1 dA = 0.1A |  |
| `HomeLoad` | -2147483648..2147483647 dA | 충전기를 뺀 집 안의 다른 전기 제품이 쓰는 전류의 합. 입력 home_load_da. 1 dA = 0.1A. 정상이면 0~1000이고, 센서가 이상하면 이 범위를 벗어난 값이 들어온다 |  |
| `Meas` | 0..400 dA | 차가 실제로 쓰고 있는 전류의 측정값. 입력 meas_a_da. 1 dA = 0.1A |  |
| `StartBtn` | bool | 시작 버튼을 누르고 있는지. 입력 start_btn_a. 참=1, 거짓=0 |  |
| `StopBtn` | bool | 정지 버튼을 누르고 있는지. 입력 stop_btn_a. 참=1, 거짓=0 |  |

## 소유자: charger

| 이름 | 형 | 설명 | 출처 | 언급이 없을 때 |
|---|---|---|---|---|
| `BadCount` | 0..601 | 내부 상태. 집 전류 센서가 이상한 값을 낸 연속 주기 수. 1주기는 100ms이고 600이면 60초, 601이면 60초를 넘긴 것이다. 전원을 켜고 정상값을 받기 전에도 601로 본다 |  | 없음 (항상 결정됨을 증명) |
| `Finished` | bool | 내부 상태. 차가 다 찼다고 해서 끝난 뒤 아직 차가 다시 요구하지도, 차를 뽑지도, 다시 시작하지도 않았는지 |  | 없음 (항상 결정됨을 증명) |
| `HeldStart` | bool | 내부 상태. 시작 버튼이 눌린 채 정지 버튼이 충전을 끊었고, 그 뒤 지금까지 두 버튼이 계속 눌려 있으며 차가 빠지거나 다 차지도 않았는지 |  | 없음 (항상 결정됨을 증명) |
| `Lamp` | {Off, Plugged, Charging, Done, Waiting} | 표시등. 출력 lamp_a. Off=0 꺼짐, Plugged=1 차가 꽂혀 있음, Charging=2 충전 중, Done=3 완료, Waiting=4 기다리는 중 |  | 없음 (항상 결정됨을 증명) |
| `LastLoad` | 0..1000 dA | 내부 상태. 집의 다른 전기 제품이 쓰는 전류(HomeLoad)의 마지막 정상값. 이번 주기가 정상이면 이번 값이다. 1 dA = 0.1A |  | 없음 (항상 결정됨을 증명) |
| `Offer` | 0..320 dA | 차에 써도 된다고 알려 주는 최대 전류. 출력 offer_a_da. 1 dA = 0.1A, 0은 전류를 주지 않음 |  | 없음 (항상 결정됨을 증명) |
| `OverCount` | 0..51 | 내부 상태. 전기가 통하던 동안(직전 주기의 Relay가 참) 측정 전류가 직전 주기에 내준 전류보다 1.0A 넘게 많았던 연속 주기 수. 1주기는 100ms이고 50이면 5초, 51이면 5초를 넘긴 것이다 |  | 없음 (항상 결정됨을 증명) |
| `Relay` | bool | 전원 릴레이. 출력 relay_a. 참=1 붙음(전기가 통함), 거짓=0 떨어짐 |  | 없음 (항상 결정됨을 증명) |
| `Request` | bool | 내부 상태. 받아들인 시작 요청이 아직 살아 있는지 |  | 없음 (항상 결정됨을 증명) |
| `Resting` | bool | 내부 상태. 쉬는 중. 시작 요청이 살아 있고 차도 충전을 요구했지만, 집의 여유가 모자라거나 모자랐다가 돌아온 지 얼마 되지 않아 전기를 끊어 두고 있는지. 쉬는 동안 차가 준비 안 됨으로 바뀌면 여유가 돌아온 뒤에도 차가 다시 요구할 때까지 참이다 |  | 없음 (항상 결정됨을 증명) |
| `RoomCount` | 0..100 | 내부 상태. 쉬는 동안 집 전류 센서가 정상이면서 집의 여유가 6A 이상으로 이어진 연속 주기 수. 여유가 돌아온 첫 주기가 1이고, 1주기는 100ms이며 100이면 10초이다 |  | 없음 (항상 결정됨을 증명) |
| `StartSeen` | bool | 내부 상태. 마지막 주기에 시작 버튼이 눌려 있었는지. 전원을 켤 때는 눌려 있었던 것으로 본다 |  | 없음 (항상 결정됨을 증명) |
| `WaitCount` | 0..601 | 내부 상태. 시작을 받은 뒤 차가 요구하기를 기다린 주기 수. 시작을 받은 주기가 0이고, 1주기는 100ms이며 600이면 60.0초, 601이면 60초가 지난 것이다. 집의 여유가 모자라 쉬는 동안은 세지 않는다 |  | 없음 (항상 결정됨을 증명) |

## 정의식

| 이름 | 식 | 설명 |
|---|---|---|
| `Blocked` | `Car in {'NoCar','Full'} or StopBtn or OverTrip` | 시작을 받을 수 없는 상황. 차가 없거나, 다 찼거나, 정지 버튼이 눌려 있거나, 과전류 지속이다 |
| `HomeOk` | `0 <= HomeLoad and HomeLoad <= 1000` | 집 전류 센서 정상. HomeLoad가 0 이상 1000 dA(100A) 이하이다 |
| `OverTrip` | `OverCount == 51` | 과전류 지속. 측정 전류가 내준 전류보다 1.0A 넘게 많은 상태가 5초(50주기)를 넘겨 이어졌다 |
| `PowerOk` | `RoomOk and (not pre(Resting) or StartPress or RoomCount == 100)` | 차에 전기를 주어도 됨. 집의 여유가 6A 이상이고, 직전 주기에 쉬는 중이 아니었거나, 시작 버튼을 지금 눌렀거나, 센서가 정상인 채 여유가 6A 이상으로 100주기(10초) 이어졌다 |
| `Room` | `HomeLimit - LastLoad if BadCount <= 600 else 0` | 집의 여유. 집 한도에서 다른 전기 제품이 쓰는 전류를 뺀, 차가 쓸 수 있는 전류(dA). 이번 주기의 HomeLimit, LastLoad, BadCount로 구하고 음수일 수 있다. 센서가 이상해도 60초까지는 마지막 정상값으로 구하고, 60초를 넘기거나 전원을 켠 뒤 정상값을 받은 적이 없으면 0으로 본다 |
| `RoomOk` | `Room >= 60` | 집의 여유가 6A(60 dA) 이상이다 |
| `StartPress` | `StartBtn and not StopBtn and (not pre(StartSeen) or pre(HeldStart))` | 시작을 누름. 이번 주기에 시작 버튼이 눌려 있고 정지 버튼은 눌려 있지 않으며, 직전 주기에 시작 버튼이 눌려 있지 않았거나(새로 누름) 직전 주기의 HeldStart가 참이다(시작 버튼을 누른 채 정지 버튼으로 충전을 끊었다가 지금 정지 버튼을 뗌) |
| `StopCut` | `pre(Relay) and StopBtn and Car == 'Wants' and not OverTrip` | 정지 버튼이 충전을 끊음. 직전 주기에 전기가 통했고 이번 주기에 정지 버튼이 눌려 있으며, 차는 계속 요구하고 있고 과전류 지속도 아니다 |
| `WaitOver` | `WaitCount == 601` | 기다림 끝. 시작을 받은 뒤 차가 요구하지 않은 채 60초(600주기)가 지났다. 601번째 주기에 차가 처음 요구해도 지난 것으로 본다 |
| `Withdrawn` | `pre(Relay) and Car == 'NotReady' and not StartPress` | 차가 요구를 거둠. 직전 주기에 전기가 통했는데 이번 주기에 차가 준비 안 됨이고 시작 버튼을 새로 누르지도 않았다 |

## 용어

| 용어 | 뜻 |
|---|---|
| 계산 순서 | 한 주기 안에서 이번 주기의 값을 서로 쓰므로 LastLoad와 BadCount, Room, OverCount와 WaitCount와 RoomCount, Request와 Finished, Relay, Offer와 Resting, Lamp 순서로 구하면 된다. StartPress에는 직전 주기의 StartSeen과 HeldStart를, StopCut과 Withdrawn에는 직전 주기의 Relay를, PowerOk와 Resting에는 직전 주기의 Resting을 쓴다. HeldStart와 StartSeen은 마지막에 바꾼다 |
| 주기 | ctrl_step이 한 번 불리는 것. 100ms마다 한 번이다. 모든 요구사항은 이번 주기의 입력으로 같은 주기의 출력을 정한다. '직전 주기'의 값은 바로 앞 호출이 끝났을 때의 값이고, 첫 호출에서는 ctrl_init이 정한 처음 값이다 |
| 처음 값 | ctrl_init이 정하는 값. Request=거짓, Finished=거짓, StartSeen=참, HeldStart=거짓, Resting=거짓, OverCount=0, WaitCount=0, RoomCount=0, LastLoad=0, BadCount=601, Relay=거짓(0), Offer=0, Lamp=Off(0). 전원이 다시 들어올 때도 언제나 이 값에서 시작한다 |

<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# 신호 사전

계약에 쓰이는 이름은 모두 여기서 한 번만 정의합니다.

값은 한 단계(레지스터 접근 하나, 명령 하나의 처리, 리셋 같은 사건 하나)가 끝났을 때의 값이고 `pre(x)`는 직전 단계의 값입니다. '대상 …'이나 '살펴보는 …'은 임의로 고른 하나를 뜻하며 단계가 지나도 같은 것을 가리킵니다. 그래서 그렇게 쓴 계약은 모든 대상에서 성립합니다.

## 소유자: input

| 이름 | 형 | 설명 | 출처 |
|---|---|---|---|
| `boiler_temp_dc` | -100..2000 | 보일러 온도 센서 측정값. 0.1℃ 단위 (930 = 93.0℃) |  |
| `btn_espresso` | 0..1 | 이번 주기의 에스프레소 버튼. 누르고 있는 동안 1, 아니면 0 |  |
| `btn_hot_water` | 0..1 | 이번 주기의 온수 버튼. 누르고 있는 동안 1, 아니면 0 |  |
| `btn_power` | 0..1 | 이번 주기의 전원 버튼. 누르고 있는 동안 1, 아니면 0 |  |
| `btn_steam` | 0..1 | 이번 주기의 스팀 버튼. 누르고 있는 동안 1, 아니면 0 |  |
| `flow_dml` | 0..20 | 직전 100ms 동안 펌프를 지나간 물의 양. 0.1mL 단위 |  |
| `unit_at_home` | 0..1 | 추출 유닛 원위치 스위치. 1 = 원위치에 있음 |  |
| `unit_at_press` | 0..1 | 추출 유닛 압착 위치 스위치. 1 = 압착 위치에 있음 |  |

## 소유자: controller

| 이름 | 형 | 설명 | 출처 | 언급이 없을 때 |
|---|---|---|---|---|
| `dry_ms` | 0..5000 ms | 온수 밸브를 열고 펌프를 돌리는데 유량이 0인 채 이어진 시간 (내부 값) |  | 없음 (항상 결정됨을 증명) |
| `espresso_seen` | 0..1 | 다음 주기에 비교할 에스프레소 버튼 값 (내부 값). 처음 전기가 들어올 때는 눌려 있던 것으로 본다 |  | 없음 (항상 결정됨을 증명) |
| `flush_on` | 0..1 | 식히는 중에 물을 흘리고 있는지 (내부 값). 1 = 흘리는 중. 식히는 중에 0이면 물이 없다고 판단한 것이다 |  | 없음 (항상 결정됨을 증명) |
| `grinder_on` | 0..1 | 원두 그라인더 모터. 0 = 정지, 1 = 회전 |  | 없음 (항상 결정됨을 증명) |
| `heater_on` | 0..1 | 보일러 히터. 0 = 끔, 1 = 켬 |  | 이전 값 유지 |
| `hot_water_dml` | 0..2020 | 이번 온수에서 지금까지 내보낸 물의 양 (내부 값). 0.1mL 단위 (2000 = 200.0mL) |  | 없음 (항상 결정됨을 증명) |
| `hot_water_seen` | 0..1 | 다음 주기에 비교할 온수 버튼 값 (내부 값). 처음 전기가 들어올 때는 눌려 있던 것으로 본다 |  | 없음 (항상 결정됨을 증명) |
| `machine_state` | 0..3 | 기기 상태 표시. 0 = 꺼짐, 1 = 예열 중, 2 = 준비, 3 = 동작 중 (커피, 온수, 스팀, 식히기) |  | 이전 값 유지 |
| `move_ms` | 0..10000 ms | 추출 유닛 모터를 같은 방향으로 켜기 시작한 주기부터 지난 시간 (내부 값). 켜기 시작한 주기와 정지 중에는 0이다 |  | 없음 (항상 결정됨을 증명) |
| `off_pending` | 0..1 | 만드는 중에 전원 버튼을 눌러 이번 잔 뒤에 꺼질 예정인지 (내부 값). 1 = 꺼질 예정 |  | 없음 (항상 결정됨을 증명) |
| `phase` | {Idle, WaitHome, Grind, Press, Brew, Rest, Return} | 한 잔을 만드는 단계 (내부 값). Idle = 만들지 않음, WaitHome = 분쇄 전 원위치 대기, Grind = 분쇄, Press = 압착 위치로 이동, Brew = 추출, Rest = 압력 빼기, Return = 원위치로 복귀 |  | 이전 값 유지 |
| `phase_ms` | 0..60000 ms | 지금 단계가 시작된 주기부터 지난 시간 (내부 값). 시작한 주기에 0이다 |  | 없음 (항상 결정됨을 증명) |
| `power_seen` | 0..1 | 다음 주기에 비교할 전원 버튼 값 (내부 값). 처음 전기가 들어올 때는 눌려 있던 것으로 본다 |  | 없음 (항상 결정됨을 증명) |
| `pump_off_ms` | 0..2000 ms | 커피 추출이 멈춘 뒤 지난 시간 (내부 값). 추출 쪽 밸브가 열린 동안 0이고 2000에서 더 늘지 않는다. 꺼진 동안에도 잰다. 온수나 식히기로 펌프가 도는 것은 관계없다 |  | 없음 (항상 결정됨을 증명) |
| `pump_on` | 0..1 | 물 펌프. 0 = 정지, 1 = 가동 |  | 없음 (항상 결정됨을 증명) |
| `service_ms` | 0..300000 ms | `service_state`가 지금 값으로 바뀐 주기부터 지난 시간 (내부 값). 바뀐 주기에 0이고 300000에서 더 늘지 않는다 |  | 없음 (항상 결정됨을 증명) |
| `service_state` | 0..5 | 온수와 스팀 상태 표시. 0 = 없음, 1 = 온수 나오는 중, 2 = 스팀 데우는 중, 3 = 스팀 준비, 4 = 스팀 분출 중, 5 = 추출 온도로 식히는 중 |  | 없음 (항상 결정됨을 증명) |
| `steam_seen` | 0..1 | 다음 주기에 비교할 스팀 버튼 값 (내부 값). 처음 전기가 들어올 때는 눌려 있던 것으로 본다 |  | 없음 (항상 결정됨을 증명) |
| `unit_motor` | 0..2 | 추출 유닛 모터. 0 = 정지, 1 = 압착 방향, 2 = 원위치 방향 |  | 없음 (항상 결정됨을 증명) |
| `valve_brew` | 0..1 | 추출 쪽 물 밸브. 0 = 닫힘, 1 = 열림 |  | 없음 (항상 결정됨을 증명) |
| `valve_hot_water` | 0..1 | 온수 노즐 밸브. 0 = 닫힘, 1 = 열림 |  | 없음 (항상 결정됨을 증명) |
| `valve_steam` | 0..1 | 스팀 밸브. 0 = 닫힘, 1 = 열림. 스팀은 보일러 압력으로 나오며 펌프와 무관하다 |  | 없음 (항상 결정됨을 증명) |
| `water_dml` | 0..420 | 이번 추출에서 지금까지 내린 물의 양 (내부 값). 0.1mL 단위 (400 = 40.0mL) |  | 없음 (항상 결정됨을 증명) |

## 정의식

| 이름 | 식 | 설명 |
|---|---|---|
| `CupDone` | `pre(phase) == 'Return' and unit_at_home == 1` | 한 잔 끝. 직전 주기에 Return 단계였고 이번 주기에 유닛이 원위치에 있다 |
| `EspressoPress` | `btn_espresso == 1 and pre(espresso_seen) == 0` | 에스프레소 버튼 누름. 직전 주기에 안 눌려 있던 에스프레소 버튼이 이번 주기에 눌려 있다 |
| `HeatFail` | `pre(service_state) == 2 and pre(service_ms) + ms(100) >= ms(300000) and boiler_temp_dc <= 950` | 가열 이상. 스팀을 데운 지 300초가 되었는데 보일러 온도 측정값이 95.0℃ 이하이다 |
| `HotWaterDone` | `pre(service_state) == 1 and (pre(hot_water_dml) + flow_dml >= 2000 or HotWaterPress or pre(service_ms) + ms(100) >= ms(120000) or NoWater)` | 온수 끝. 직전 주기에 온수가 나오는 중이었고, 이번 주기의 유량을 더한 양이 200.0mL 이상이거나, 온수 버튼을 새로 눌렀거나, 시작한 지 120초가 되었거나, 물 없음이다 |
| `HotWaterPress` | `btn_hot_water == 1 and pre(hot_water_seen) == 0` | 온수 버튼 누름. 직전 주기에 안 눌려 있던 온수 버튼이 이번 주기에 눌려 있다 |
| `MoveTimeout` | `pre(move_ms) + ms(100) >= ms(10000) and ((pre(unit_motor) == 1 and unit_at_press == 0) or (pre(unit_motor) == 2 and unit_at_home == 0))` | 유닛 걸림. 유닛 모터를 한 방향으로 10초 동안 켰는데 가려던 위치의 스위치가 이번 주기에도 0이다 |
| `NoWater` | `flow_dml == 0 and pre(dry_ms) + ms(100) >= ms(5000)` | 물 없음. 온수 밸브를 열고 펌프를 돌리는데 유량 0이 5초 이어졌다. 이번 주기의 `flow_dml`이 0이고 직전 주기의 `dry_ms`에 100 ms를 더한 값이 5000 ms 이상이다 |
| `OrderPress` | `EspressoPress or HotWaterPress or SteamPress` | 주문 버튼 누름. 에스프레소, 온수, 스팀 버튼 누름 가운데 하나라도 일어났다 |
| `PowerPress` | `btn_power == 1 and pre(power_seen) == 0` | 전원 버튼 누름. 직전 주기에 안 눌려 있던 전원 버튼이 이번 주기에 눌려 있다 |
| `SafetyStop` | `TempFault or MoveTimeout or SwitchFault or HeatFail` | 안전 정지 조건. 온도 이상, 유닛 걸림, 스위치 이상, 가열 이상 가운데 하나라도 맞다 |
| `ServiceDone` | `HotWaterDone or (SteamEnd and boiler_temp_dc <= 950) or (pre(service_state) == 5 and not SteamAgain and boiler_temp_dc <= 950)` | 온수와 스팀 기능이 모두 끝남. 온수가 끝났거나, 스팀이 끝났는데 95.0℃ 이하이거나, 식히는 중에 `SteamAgain`이 아니고 95.0℃ 이하가 되었다 |
| `SteamAgain` | `pre(service_state) == 5 and SteamPress and pre(flush_on) == 1 and not NoWater` | 식히는 중 다시 데우기. 직전 주기에 물을 흘리며 식히는 중이었고, 이번 주기에 물 없음이 아니며 스팀 버튼을 새로 눌렀다 |
| `SteamEnd` | `(pre(service_state) == 2 and (SteamPress or pre(service_ms) + ms(100) >= ms(300000))) or (pre(service_state) == 3 and pre(service_ms) + ms(100) >= ms(180000) and not SteamPress) or (pre(service_state) == 4 and (SteamPress or pre(service_ms) + ms(100) >= ms(120000)))` | 스팀 끝. 데우는 중에 스팀 버튼을 새로 눌렀거나 데운 지 300초가 되었다, 또는 스팀 준비가 된 지 180초가 되었고 이번 주기에 스팀 버튼을 새로 누르지 않았다, 또는 분출 중에 스팀 버튼을 새로 눌렀거나 분출한 지 120초가 되었다 |
| `SteamPress` | `btn_steam == 1 and pre(steam_seen) == 0` | 스팀 버튼 누름. 직전 주기에 안 눌려 있던 스팀 버튼이 이번 주기에 눌려 있다 |
| `StepDone` | `(pre(phase) == 'WaitHome' and unit_at_home == 1) or (pre(phase) == 'Grind' and pre(phase_ms) + ms(100) >= ms(7000)) or (pre(phase) == 'Press' and unit_at_press == 1) or (pre(phase) == 'Brew' and (pre(water_dml) + flow_dml >= 400 or pre(phase_ms) + ms(100) >= ms(60000) or unit_at_press == 0)) or (pre(phase) == 'Rest' and pre(phase_ms) + ms(100) >= ms(2000))` | 단계가 끝나는 조건. 직전 주기의 단계에 따라 BREW-006부터 BREW-010, SAFE-004, SAFE-005 가운데 하나의 조건이 맞는다 |
| `SwitchFault` | `unit_at_home == 1 and unit_at_press == 1` | 스위치 이상. 원위치 스위치와 압착 위치 스위치가 이번 주기에 모두 1이다 |
| `TempFault` | `boiler_temp_dc <= 0 or boiler_temp_dc >= 1500 or (boiler_temp_dc >= 1100 and pre(machine_state) != 0 and pre(service_state) in {0, 1})` | 온도 이상. 보일러 온도 측정값이 0.0℃ 이하이거나 과열 한도 이상이다. 과열 한도는 직전 주기의 상태가 꺼짐이거나 스팀 데우는 중, 스팀 준비, 스팀 분출 중, 식히는 중이면 150.0℃이고, 그 밖(예열 중, 준비, 커피, 온수)이면 110.0℃이다 |

## 용어

| 용어 | 뜻 |
|---|---|
| ctrl_init | `controller.h`의 함수. 전원이 들어올 때 한 번 불린다 |
| ctrl_step | `controller.h`의 함수. 100ms마다 한 번 불린다 |
| in | `ctrl_step`이 받는 입력 구조체 `ctrl_in_t` |
| out | `ctrl_step`이 쓰는 출력 구조체 `ctrl_out_t` |
| 주기 | `ctrl_step` 호출 한 번. 100ms이다 |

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
| `grounds_present` | 0..1 | 찌꺼기통 장착 감지. 1 = 장착됨, 0 = 빠져 있음 |  |
| `tank_level_ml` | 0..1800 | 물통에 남은 물. mL 단위 |  |
| `tank_present` | 0..1 | 물통 장착 감지. 1 = 장착됨, 0 = 빠져 있음 |  |
| `tray_full` | 0..1 | 물받이 만수 감지. 1 = 가득 참 |  |
| `tray_present` | 0..1 | 물받이 장착 감지. 1 = 장착됨, 0 = 빠져 있음 |  |
| `unit_at_home` | 0..1 | 추출 유닛 원위치 스위치. 1 = 원위치에 있음 |  |
| `unit_at_press` | 0..1 | 추출 유닛 압착 위치 스위치. 1 = 압착 위치에 있음 |  |

## 소유자: controller

| 이름 | 형 | 설명 | 출처 | 언급이 없을 때 |
|---|---|---|---|---|
| `cup_ground` | 0..1 | 지금 만드는 잔에서 그라인더가 한 번이라도 돌았는지 (내부 값). 1 = 돌았음 |  | 없음 (항상 결정됨을 증명) |
| `dry_ms` | 0..5000 ms | 온수 밸브를 열고 펌프를 돌리는데 유량이 0인 채 이어진 시간 (내부 값) |  | 없음 (항상 결정됨을 증명) |
| `espresso_seen` | 0..1 | 다음 주기에 비교할 에스프레소 버튼 값 (내부 값). 처음 전기가 들어올 때는 눌려 있던 것으로 본다 |  | 없음 (항상 결정됨을 증명) |
| `flush_dry` | 0..1 | 이번 식히기에서 물을 흘렸는데 물이 나오지 않는다고 판단했는지 (내부 값). 1 = 판단함 |  | 없음 (항상 결정됨을 증명) |
| `flush_on` | 0..1 | 식히는 중에 물을 흘리고 있는지 (내부 값). 1 = 흘리는 중 |  | 없음 (항상 결정됨을 증명) |
| `grinder_on` | 0..1 | 원두 그라인더 모터. 0 = 정지, 1 = 회전 |  | 없음 (항상 결정됨을 증명) |
| `grounds_count` | 0..10 | 찌꺼기통을 비운 뒤 원두를 간 커피 잔 수 (내부 값). 도중에 취소된 잔도 든다. 꺼진 동안에도 유지한다 |  | 없음 (항상 결정됨을 증명) |
| `grounds_out_ms` | 0..5000 ms | 찌꺼기통이 빠진 채 이어진 시간 (내부 값). 이번 주기를 포함하며 5000에서 더 늘지 않는다. 꺼진 동안에도 잰다 |  | 없음 (항상 결정됨을 증명) |
| `heater_on` | 0..1 | 보일러 히터. 0 = 끔, 1 = 켬 |  | 이전 값 유지 |
| `hot_water_dml` | 0..2020 | 이번 온수에서 지금까지 내보낸 물의 양 (내부 값). 0.1mL 단위 (2000 = 200.0mL) |  | 없음 (항상 결정됨을 증명) |
| `hot_water_seen` | 0..1 | 다음 주기에 비교할 온수 버튼 값 (내부 값). 처음 전기가 들어올 때는 눌려 있던 것으로 본다 |  | 없음 (항상 결정됨을 증명) |
| `machine_state` | 0..3 | 기기 상태 표시. 0 = 꺼짐, 1 = 예열 중, 2 = 준비, 3 = 동작 중 (커피, 온수, 스팀, 식히기) |  | 이전 값 유지 |
| `move_ms` | 0..10000 ms | 추출 유닛 모터를 같은 방향으로 켜기 시작한 주기부터 지난 시간 (내부 값). 켜기 시작한 주기와 정지 중에는 0이다 |  | 없음 (항상 결정됨을 증명) |
| `need_grounds` | 0..1 | 찌꺼기통 비우기 표시등. 0 = 꺼짐, 1 = 켜짐 |  | 없음 (항상 결정됨을 증명) |
| `need_tray` | 0..1 | 물받이 표시등. 0 = 꺼짐, 1 = 켜짐 |  | 없음 (항상 결정됨을 증명) |
| `need_water` | 0..1 | 물 보충 표시등. 0 = 꺼짐, 1 = 켜짐 |  | 없음 (항상 결정됨을 증명) |
| `off_pending` | 0..1 | 만드는 중에 전원 버튼을 눌러 이번 잔 뒤에 꺼질 예정인지 (내부 값). 1 = 꺼질 예정 |  | 없음 (항상 결정됨을 증명) |
| `phase` | {Idle, WaitHome, Grind, Press, Brew, Rest, Return} | 한 잔을 만드는 단계 (내부 값). Idle = 만들지 않음, WaitHome = 분쇄 전 원위치 대기, Grind = 분쇄, Press = 압착 위치로 이동, Brew = 추출, Rest = 압력 빼기, Return = 원위치로 복귀 |  | 이전 값 유지 |
| `phase_ms` | 0..60000 ms | 지금 단계에서 지난 시간 (내부 값). 단계를 시작한 주기에 0이다. Grind에서는 그라인더가 돈 시간만, Brew에서는 추출 밸브가 열려 있던 시간만 센다 |  | 없음 (항상 결정됨을 증명) |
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
| `BinEmptied` | `grounds_present == 1 and pre(grounds_out_ms) >= ms(5000)` | 찌꺼기통 비움. 5초 이상 이어서 빠져 있던 찌꺼기통이 이번 주기에 끼워져 있다 |
| `BrewHold` | `tray_present == 0 or grounds_present == 0` | 커피 멈춤 조건. 이번 주기에 물받이나 찌꺼기통이 빠져 있다. 물받이가 가득 찬 것은 들지 않는다 |
| `CupDone` | `pre(phase) == 'Return' and unit_at_home == 1` | 한 잔 끝. 직전 주기에 Return 단계였고 이번 주기에 유닛이 원위치에 있다 |
| `EspressoOrder` | `EspressoPress and not WaterLow and not TrayBad and not GroundsBad` | 받는 에스프레소 주문. `EspressoPress`가 일어났고 `WaterLow`, `TrayBad`, `GroundsBad`가 모두 아니다 |
| `EspressoPress` | `btn_espresso == 1 and pre(espresso_seen) == 0` | 에스프레소 버튼 누름. 직전 주기에 안 눌려 있던 에스프레소 버튼이 이번 주기에 눌려 있다 |
| `GroundsBad` | `grounds_present == 0 or (pre(grounds_count) >= 10 and not BinEmptied)` | 찌꺼기통 문제. 이번 주기에 찌꺼기통이 빠져 있거나, 직전 주기의 `grounds_count`가 10인데 이번 주기에 `BinEmptied`가 아니다 |
| `HeatFail` | `pre(service_state) == 2 and pre(service_ms) + ms(100) >= ms(300000) and boiler_temp_dc <= 950` | 가열 이상. 스팀을 데운 지 300초가 되었는데 보일러 온도 측정값이 95.0℃ 이하이다 |
| `HotWaterDone` | `pre(service_state) == 1 and (pre(hot_water_dml) + flow_dml >= 2000 or HotWaterPress or pre(service_ms) + ms(100) >= ms(120000) or NoWater or tank_present == 0 or tray_present == 0)` | 온수 끝. 직전 주기에 온수가 나오는 중이었고, 이번 주기의 유량을 더한 양이 200.0mL 이상이거나, 온수 버튼을 새로 눌렀거나, 시작한 지 120초가 되었거나, 물 없음이거나, 물통이나 물받이가 빠져 있다 |
| `HotWaterOrder` | `HotWaterPress and not WaterLow and not TrayBad` | 받는 온수 주문. `HotWaterPress`가 일어났고 `WaterLow`와 `TrayBad`가 모두 아니다. 찌꺼기통은 관계없다 |
| `HotWaterPress` | `btn_hot_water == 1 and pre(hot_water_seen) == 0` | 온수 버튼 누름. 직전 주기에 안 눌려 있던 온수 버튼이 이번 주기에 눌려 있다 |
| `MoveTimeout` | `pre(move_ms) + ms(100) >= ms(10000) and ((pre(unit_motor) == 1 and unit_at_press == 0) or (pre(unit_motor) == 2 and unit_at_home == 0))` | 유닛 걸림. 유닛 모터를 한 방향으로 10초 동안 켰는데 가려던 위치의 스위치가 이번 주기에도 0이다 |
| `NoWater` | `flow_dml == 0 and pre(dry_ms) + ms(100) >= ms(5000)` | 물 없음. 온수 밸브를 열고 펌프를 돌리는데 유량 0이 5초 이어졌다. 이번 주기의 `flow_dml`이 0이고 직전 주기의 `dry_ms`에 100 ms를 더한 값이 5000 ms 이상이다 |
| `OrderPress` | `EspressoOrder or HotWaterOrder or SteamPress` | 받는 주문. `EspressoOrder`, `HotWaterOrder`, `SteamPress` 가운데 하나라도 일어났다 |
| `PowerPress` | `btn_power == 1 and pre(power_seen) == 0` | 전원 버튼 누름. 직전 주기에 안 눌려 있던 전원 버튼이 이번 주기에 눌려 있다 |
| `SafetyStop` | `TempFault or MoveTimeout or SwitchFault or HeatFail` | 안전 정지 조건. 온도 이상, 유닛 걸림, 스위치 이상, 가열 이상 가운데 하나라도 맞다 |
| `ServiceDone` | `HotWaterDone or (SteamEnd and boiler_temp_dc <= 950) or (pre(service_state) == 5 and not SteamAgain and boiler_temp_dc <= 950)` | 온수와 스팀 기능이 모두 끝남. 온수가 끝났거나, 스팀이 끝났는데 95.0℃ 이하이거나, 식히는 중에 `SteamAgain`이 아니고 95.0℃ 이하가 되었다 |
| `SteamAgain` | `pre(service_state) == 5 and SteamPress and pre(flush_dry) == 0 and not NoWater` | 식히는 중 다시 데우기. 직전 주기에 식히는 중이었고 `flush_dry`가 0이었으며, 이번 주기에 물 없음이 아니고 스팀 버튼을 새로 눌렀다 |
| `SteamEnd` | `(pre(service_state) == 2 and (SteamPress or pre(service_ms) + ms(100) >= ms(300000))) or (pre(service_state) == 3 and pre(service_ms) + ms(100) >= ms(180000) and not SteamPress) or (pre(service_state) == 4 and (SteamPress or pre(service_ms) + ms(100) >= ms(120000)))` | 스팀 끝. 데우는 중에 스팀 버튼을 새로 눌렀거나 데운 지 300초가 되었다, 또는 스팀 준비가 된 지 180초가 되었고 이번 주기에 스팀 버튼을 새로 누르지 않았다, 또는 분출 중에 스팀 버튼을 새로 눌렀거나 분출한 지 120초가 되었다 |
| `SteamPress` | `btn_steam == 1 and pre(steam_seen) == 0` | 스팀 버튼 누름. 직전 주기에 안 눌려 있던 스팀 버튼이 이번 주기에 눌려 있다 |
| `StepDone` | `(pre(phase) == 'WaitHome' and unit_at_home == 1) or (pre(phase) == 'Grind' and StepTime >= ms(7000)) or (pre(phase) == 'Press' and unit_at_press == 1) or (pre(phase) == 'Brew' and ((pre(valve_brew) == 1 and pre(water_dml) + flow_dml >= 400) or StepTime >= ms(60000) or (unit_at_press == 0 and not BrewHold))) or (pre(phase) == 'Rest' and StepTime >= ms(2000)) or (pre(phase) in {'WaitHome', 'Grind', 'Press', 'Brew'} and tank_present == 0)` | 단계가 끝나는 조건. 직전 주기의 단계에 따라 BREW-006부터 BREW-010, SAFE-004, SAFE-005, SUP-009, SUP-010 가운데 하나의 조건이 맞는다 |
| `StepTime` | `pre(phase_ms) + (ms(0) if (pre(phase) == 'Grind' and pre(grinder_on) == 0) or (pre(phase) == 'Brew' and pre(valve_brew) == 0) else ms(100))` | 직전 주기의 단계에서 지금까지 지난 시간. 직전 주기의 `phase_ms`에 100 ms를 더한 값이다. 다만 직전 주기가 Grind인데 그라인더가 멈춰 있었거나 Brew인데 추출 밸브가 닫혀 있었으면 더하지 않는다 |
| `SwitchFault` | `unit_at_home == 1 and unit_at_press == 1` | 스위치 이상. 원위치 스위치와 압착 위치 스위치가 이번 주기에 모두 1이다 |
| `TempFault` | `boiler_temp_dc <= 0 or boiler_temp_dc >= 1500 or (boiler_temp_dc >= 1100 and pre(machine_state) != 0 and pre(service_state) in {0, 1})` | 온도 이상. 보일러 온도 측정값이 0.0℃ 이하이거나 과열 한도 이상이다. 과열 한도는 직전 주기의 상태가 꺼짐이거나 스팀 데우는 중, 스팀 준비, 스팀 분출 중, 식히는 중이면 150.0℃이고, 그 밖(예열 중, 준비, 커피, 온수)이면 110.0℃이다 |
| `TrayBad` | `tray_present == 0 or tray_full == 1` | 물받이 문제. 이번 주기에 물받이가 빠져 있거나 가득 찼다 |
| `WaterLow` | `tank_present == 0 or tank_level_ml < 100` | 물 부족. 이번 주기에 물통이 빠져 있거나 남은 물이 100mL 미만이다 |

## 용어

| 용어 | 뜻 |
|---|---|
| ctrl_init | `controller.h`의 함수. 전원이 들어올 때 한 번 불린다 |
| ctrl_step | `controller.h`의 함수. 100ms마다 한 번 불린다 |
| in | `ctrl_step`이 받는 입력 구조체 `ctrl_in_t` |
| out | `ctrl_step`이 쓰는 출력 구조체 `ctrl_out_t` |
| 주기 | `ctrl_step` 호출 한 번. 100ms이다 |

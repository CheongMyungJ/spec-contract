<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# safety 고장 대응



상태: draft · 요구사항 7개 · 계약이 있는 요구사항 7개

## 요구사항

### SAFE-001 온도 이상이면 정지

**If** `TempFault`이면, 제어기는 버튼, 만드는 단계, 온수와 스팀 상태와 관계없이 같은 주기에 `machine_state`를 0(꺼짐)으로 해야 한다

- **분류:** 안전 · 필수 · EARS 이상 상황
- **근거:** 과열이나 센서 고장인 채로 데우지 않는다. 고장 표시가 없으므로 꺼짐으로 알린다
- **검증:** 시험: 예열 중, 준비, 커피, 온수에서는 110.0℃와 0.0℃에서 바로 꺼지고 109.9℃와 0.1℃에서는 꺼지지 않는다. 스팀과 식히기에서는 150.0℃에서 꺼지고 149.9℃에서는 꺼지지 않는다. 온도 이상인 동안 전원 버튼을 눌러도 켜지지 않는다
- **출처:** REQ-1-A3, REQ-2-A3, REQ-5-A5, REQ-11-A1, REQ-16-A1, REQ-13-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `TempFault` | `machine_state == 0` | 조건부 증명 |

### SAFE-002 유닛이 걸리면 정지

**If** `MoveTimeout`이면, 제어기는 버튼이나 만드는 단계와 관계없이 같은 주기에 `machine_state`를 0(꺼짐)으로 해야 한다

- **분류:** 안전 · 필수 · EARS 이상 상황
- **근거:** 걸린 유닛을 계속 밀어 모터나 기구가 상하지 않게 한다
- **검증:** 시험: 모터를 100주기 켠 다음 주기에도 스위치가 0이면 꺼지고, 그 주기에 스위치가 1이면 정상으로 이어진다. 압착 방향과 원위치 방향 모두 확인한다
- **출처:** REQ-7-A1, REQ-2-A3, REQ-5-A5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `MoveTimeout` | `machine_state == 0` | 조건부 증명 |

### SAFE-003 유닛 이동 시간 재기

**While** `unit_motor`가 0이 아니고 직전 주기와 같은 동안, 제어기는 `move_ms`를 직전 값에 100 ms를 더한 값(10000 ms를 넘으면 10000 ms)으로 하고, 그 밖의 경우에는 0 ms로 해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 유닛이 걸렸는지 가려낸다
- **검증:** 분석: 모터를 켠 첫 주기에 0이고 연속 100번째 주기에 9900이다
- **출처:** REQ-7-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `unit_motor != 0 and unit_motor == pre(unit_motor)` | `move_ms == min(pre(move_ms) + ms(100), ms(10000))` | 조건부 증명 |
| C2 | `not (unit_motor != 0 and unit_motor == pre(unit_motor))` | `move_ms == ms(0)` | 조건부 증명 |

### SAFE-004 물이 나오지 않으면 추출 끝

**While** `machine_state`가 3(동작 중)이고 직전 주기의 `phase`가 Brew인 동안, **If** `StepTime`이 `BrewLimit` 이상이면, 제어기는 같은 주기에 `phase`를 Rest로 해야 한다

- **분류:** 안전 · 필수 · EARS 복합
- **근거:** 물통이 비었을 때 펌프가 끝없이 돌지 않게 한다
- **검증:** 시험: 유량이 0이면 펌프가 1잔은 600주기, 2잔은 1200주기 돌고 다음 주기에 단계가 끝난다
- **출처:** REQ-5-A3, REQ-5-A5, REQ-26-A8, REQ-26-A15

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `machine_state == 3 and pre(phase) == 'Brew' and StepTime >= BrewLimit` | `phase == 'Rest'` | 조건부 증명 |

### SAFE-005 추출 중 유닛이 압착 위치를 벗어나면 추출 끝

**While** `machine_state`가 3(동작 중)이고 직전 주기의 `phase`가 Brew이며 `BrewHold`가 아닌 동안, **If** `unit_at_press`가 0이면, 제어기는 같은 주기에 `phase`를 Rest로 해야 한다

- **분류:** 안전 · 필수 · EARS 복합
- **근거:** 닫히지 않은 유닛으로 물을 보내면 기기 안으로 샌다
- **검증:** 시험: 추출 중 압착 스위치가 0이 된 주기에 펌프가 멈추고, 펌프가 20주기 멈춰 있은 다음 주기에 원위치 방향으로 움직인다. 멈춘 동안 스위치가 잠깐 0이 되었다가 1로 돌아온 뒤 통을 끼우면 남은 물을 이어서 내린다
- **출처:** REQ-5-A5, REQ-20-A1, REQ-24-A1, REQ-26-A8, REQ-26-A15

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `machine_state == 3 and pre(phase) == 'Brew' and not BrewHold and unit_at_press == 0` | `phase == 'Rest'` | 조건부 증명 |

### SAFE-006 두 위치 스위치가 모두 1이면 정지

**If** `SwitchFault`이면, 제어기는 버튼이나 만드는 단계와 관계없이 같은 주기에 `machine_state`를 0(꺼짐)으로 해야 한다

- **분류:** 안전 · 필수 · EARS 이상 상황
- **근거:** 유닛은 두 위치에 동시에 있을 수 없으므로 스위치 하나는 고장이다. 그대로 만들면 압착되지 않은 유닛으로 물을 보내 샐 수 있다
- **검증:** 시험: 예열 중, 준비, 동작 중에 두 스위치가 모두 1이 된 주기에 꺼지고, 그대로이면 전원 버튼을 눌러도 켜지지 않는다
- **출처:** REQ-4-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SwitchFault` | `machine_state == 0` | 조건부 증명 |

### SAFE-007 스팀을 데워도 온도가 오르지 않으면 정지

**If** `HeatFail`이면, 제어기는 버튼과 관계없이 같은 주기에 `machine_state`를 0(꺼짐)으로 해야 한다

- **분류:** 안전 · 필수 · EARS 이상 상황
- **근거:** 센서가 멈췄거나 히터가 고장이면 측정값을 믿고 준비로 돌아갈 수 없다. 실제 보일러는 훨씬 뜨거울 수 있다
- **검증:** 시험: 93.0℃에 머문 채 스팀을 데우면 연속 3000주기 동안 히터가 켜지고 다음 주기에 0이 나온다. 그 주기에 95.0℃이면 꺼지고 95.1℃이면 식히는 중이 된다
- **출처:** REQ-11-A3, REQ-13-A1, REQ-16-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `HeatFail` | `machine_state == 0` | 조건부 증명 |

## 증명된 성질

| ID | 성질 | 식 | 판정 |
|---|---|---|---|
| SAFE-P1 | 커피를 추출하는 펌프는 한 번에 1잔이면 60초, 2잔이면 120초를 넘겨 돌지 않는다 | `implies(valve_brew == 1 and rinse_active == 0, phase_ms < (ms(120000) if two_cup == 1 else ms(60000)))` | 증명됨 (1단계 귀납) |
| SAFE-P2 | 유닛 모터는 한 방향으로 10초를 넘겨 돌지 않는다 | `implies(unit_motor != 0, move_ms < ms(10000))` | 증명됨 (1단계 귀납) |
| SAFE-P3 | 보일러가 110.0℃ 이상이면 커피를 추출하지 않고, 스팀을 데우거나 준비하거나 내보내는 중이 아니면 히터도 켜지 않는다. 이를 위해 내부 값은 늘 `StateOk`를 지킨다 | `implies(boiler_temp_dc >= 1100, valve_brew == 0 and (heater_on == 0 or service_state in {2, 3, 4})) and StateOk` | 증명됨 (2단계 귀납) |

## 확인한 상황

솔버가 조건마다 경계의 안팎을 골라 사람에게 보여 준 예입니다. 빌드할 때마다 계약이 지금도 같은 결과를 내는지 다시 증명합니다.

| ID | 상황 | 결과 | 사람 확인 |
|---|---|---|---|
| safety-S1 | 전원 버튼 안 눌림, 에스프레소 버튼 눌림, 보일러 110.0℃, 압착 위치 스위치 0, 직전 주기에 상태 준비, 직전 주기에 모터 구동 0.1초, 직전 주기에 기억하는 에스프레소 버튼 값 안 눌림 → 상태 꺼짐, 히터 꺼짐 (`btn_power`=0, `btn_espresso`=1, `boiler_temp_dc`=1100, `unit_at_press`=0, `pre(machine_state)`=2, `pre(move_ms)`=100, `pre(espresso_seen)`=0) | `machine_state`=0, `heater_on`=0 | 확인 필요 |
| safety-S2 | 전원 버튼 안 눌림, 에스프레소 버튼 눌림, 보일러 109.9℃, 원위치 스위치 1, 압착 위치 스위치 0, 직전 주기에 유닛 모터 원위치 방향, 직전 주기에 단계 원위치 복귀, 직전 주기에 모터 구동 9.9초, 직전 주기에 꺼질 예정 아님, 직전 주기에 기억하는 전원 버튼 값 안 눌림, 직전 주기에 기억하는 에스프레소 버튼 값 안 눌림 (남은 아메리카노 온수 없음) → 상태 준비 (`btn_power`=0, `btn_espresso`=1, `boiler_temp_dc`=1099, `unit_at_home`=1, `unit_at_press`=0, `pre(unit_motor)`=2, `pre(phase)`=Return, `pre(move_ms)`=9900, `pre(off_pending)`=0, `pre(power_seen)`=0, `pre(espresso_seen)`=0, `pre(pour)`=NoPour) | `machine_state`=2 | 확인 필요 |
| safety-S3 | 전원 버튼 안 눌림, 에스프레소 버튼 눌림, 보일러 0.0℃, 압착 위치 스위치 0, 직전 주기에 상태 준비, 직전 주기에 모터 구동 0.1초, 직전 주기에 기억하는 에스프레소 버튼 값 안 눌림 → 상태 꺼짐, 히터 꺼짐 (`btn_power`=0, `btn_espresso`=1, `boiler_temp_dc`=0, `unit_at_press`=0, `pre(machine_state)`=2, `pre(move_ms)`=100, `pre(espresso_seen)`=0) | `machine_state`=0, `heater_on`=0 | 확인 필요 |
| safety-S5 | 보일러 0.1℃, 원위치 스위치 1, 압착 위치 스위치 0, 직전 주기에 유닛 모터 압착 방향, 직전 주기에 모터 구동 9.9초, 직전 주기에 꺼질 예정 → 상태 꺼짐 (`boiler_temp_dc`=1, `unit_at_home`=1, `unit_at_press`=0, `pre(unit_motor)`=1, `pre(move_ms)`=9900, `pre(off_pending)`=1) | `machine_state`=0 | 확인 필요 |
| safety-S6 | 전원 버튼 안 눌림, 에스프레소 버튼 안 눌림, 보일러 109.9℃, 원위치 스위치 1, 압착 위치 스위치 0, 직전 주기에 유닛 모터 압착 방향, 직전 주기에 단계 경과 6.9초, 직전 주기에 모터 구동 9.899초, 직전 주기에 꺼질 예정 아님 (물통, 물받이, 찌꺼기통 정상) → 상태 동작 중, 유닛 모터 압착 방향, 단계 압착 위치로 이동, 모터 구동 9.999초 (`btn_power`=0, `btn_espresso`=0, `boiler_temp_dc`=1099, `unit_at_home`=1, `unit_at_press`=0, `pre(unit_motor)`=1, `pre(phase_ms)`=6900, `pre(move_ms)`=9899, `pre(off_pending)`=0, `tank_present`=1, `tank_level_ml`=1000, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `pre(grounds_count)`=0, `pre(grounds_out_ms)`=0) | `machine_state`=3, `unit_motor`=1, `phase`=Press, `move_ms`=9999 | 확인 필요 |
| safety-S7 | 전원 버튼 안 눌림, 에스프레소 버튼 안 눌림, 보일러 0.1℃, 단계 압착 위치로 이동, 직전 주기에 유닛 모터 원위치 방향, 직전 주기에 모터 구동 9.901초 (물통, 물받이, 찌꺼기통 정상) → 상태 동작 중, 유닛 모터 압착 방향, 모터 구동 0초 (`btn_power`=0, `btn_espresso`=0, `boiler_temp_dc`=1, `phase`=Press, `pre(unit_motor)`=2, `pre(move_ms)`=9901, `tank_present`=1, `tank_level_ml`=1000, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `pre(grounds_count)`=0, `pre(grounds_out_ms)`=0) | `machine_state`=3, `unit_motor`=1, `move_ms`=0 | 확인 필요 |
| safety-S8 | 펌프 켜짐, 직전 주기에 유닛 모터 압착 방향, 직전 주기에 모터 구동 9.901초 → 상태 동작 중, 단계 추출 (`pump_on`=1, `pre(unit_motor)`=1, `pre(move_ms)`=9901) | `machine_state`=3, `phase`=Brew | 확인 필요 |
| safety-S9 | 전원 버튼 안 눌림, 에스프레소 버튼 눌림, 보일러 109.9℃, 압착 위치 스위치 0, 단계 경과 0.2초, 직전 주기에 상태 준비, 직전 주기에 모터 구동 9.9초, 직전 주기에 펌프가 멈춘 지 2초, 직전 주기에 기억하는 에스프레소 버튼 값 안 눌림 (물통, 물받이, 찌꺼기통 정상) → 상태 꺼짐, 유닛 모터 정지, 단계 만들지 않음 (`btn_power`=0, `btn_espresso`=1, `boiler_temp_dc`=1099, `unit_at_press`=0, `phase_ms`=200, `pre(machine_state)`=2, `pre(move_ms)`=9900, `pre(pump_off_ms)`=2000, `pre(espresso_seen)`=0, `tank_present`=1, `tank_level_ml`=1000, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `pre(grounds_count)`=0, `pre(grounds_out_ms)`=0) | `machine_state`=0, `unit_motor`=0, `phase`=Idle | 확인 필요 |
| safety-S11 | 직전 100ms 유량 1.0mL, 압착 위치 스위치 0, 꺼질 예정, 직전 주기에 단계 추출, 직전 주기에 단계 경과 59.9초, 직전 주기에 내린 물 39.0mL (물통, 물받이, 찌꺼기통 정상) → 상태 동작 중, 단계 압력 빼기, 내린 물 0.0mL (`flow_dml`=10, `unit_at_press`=0, `off_pending`=1, `pre(phase)`=Brew, `pre(phase_ms)`=59900, `pre(water_dml)`=390, `tank_present`=1, `tank_level_ml`=1000, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `pre(grounds_count)`=0, `pre(grounds_out_ms)`=0) | `machine_state`=3, `phase`=Rest, `water_dml`=0 | 확인 필요 |
| safety-S12 | 보일러 110.0℃, 직전 100ms 유량 1.0mL, 압착 위치 스위치 0, 직전 주기에 단계 추출, 직전 주기에 단계 경과 59.9초, 직전 주기에 내린 물 39.0mL → 상태 꺼짐, 단계 만들지 않음 (`boiler_temp_dc`=1100, `flow_dml`=10, `unit_at_press`=0, `pre(phase)`=Brew, `pre(phase_ms)`=59900, `pre(water_dml)`=390) | `machine_state`=0, `phase`=Idle | 확인 필요 |
| safety-S13 | 보일러 109.9℃, 직전 100ms 유량 1.0mL, 원위치 스위치 0, 압착 위치 스위치 1, 직전 주기에 단계 원위치 대기, 직전 주기에 단계 경과 59.9초, 직전 주기에 모터 구동 9.899초, 직전 주기에 내린 물 39.0mL (물통, 물받이, 찌꺼기통 정상) → 상태 동작 중, 단계 원위치 대기, 단계 경과 60초 (`boiler_temp_dc`=1099, `flow_dml`=10, `unit_at_home`=0, `unit_at_press`=1, `pre(phase)`=WaitHome, `pre(phase_ms)`=59900, `pre(move_ms)`=9899, `pre(water_dml)`=390, `tank_present`=1, `tank_level_ml`=1000, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `pre(grounds_count)`=0, `pre(grounds_out_ms)`=0) | `machine_state`=3, `phase`=WaitHome, `phase_ms`=60000 | 확인 필요 |
| safety-S15 | 전원 버튼 안 눌림, 에스프레소 버튼 눌림, 보일러 109.9℃, 원위치 스위치 1, 압착 위치 스위치 1, 직전 주기에 상태 준비, 직전 주기에 기억하는 에스프레소 버튼 값 안 눌림 → 상태 꺼짐 (`btn_power`=0, `btn_espresso`=1, `boiler_temp_dc`=1099, `unit_at_home`=1, `unit_at_press`=1, `pre(machine_state)`=2, `pre(espresso_seen)`=0) | `machine_state`=0 | 확인 필요 |
| safety-S4 | 전원 버튼 눌림, 에스프레소 버튼 안 눌림, 보일러 150.0℃, 직전 주기에 온수/스팀 상태 식히는 중, 직전 주기에 기억하는 전원 버튼 값 안 눌림, 직전 주기에 기억하는 에스프레소 버튼 값 안 눌림 → 상태 꺼짐, 히터 꺼짐, 온수/스팀 상태 없음, 커피 단계 만들지 않음 (`btn_power`=1, `btn_espresso`=0, `boiler_temp_dc`=1500, `pre(service_state)`=5, `pre(power_seen)`=0, `pre(espresso_seen)`=0) | `machine_state`=0, `heater_on`=0, `service_state`=0, `phase`=Idle | 확인 필요 |
| safety-S10 | 보일러 149.9℃, 압착 위치 스위치 0, 유닛 모터 원위치 방향, 직전 주기에 온수/스팀 상태 없음, 직전 주기에 모터 구동 시간 9.9초 (물통, 물받이, 찌꺼기통 정상) → 상태 동작 중, 히터 꺼짐, 온수/스팀 상태 식히는 중, 식히는 물 흘림 (`boiler_temp_dc`=1499, `unit_at_press`=0, `unit_motor`=2, `pre(service_state)`=0, `pre(move_ms)`=9900, `tank_present`=1, `tank_level_ml`=1000, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `pre(grounds_count)`=0, `pre(grounds_out_ms)`=0) | `machine_state`=3, `heater_on`=0, `service_state`=5, `flush_on`=1 | 확인 필요 |
| safety-S16 | 에스프레소 버튼 눌림, 보일러 129.9℃, 압착 위치 스위치 1, 온수/스팀 상태가 된 지 299.999초, 직전 주기에 히터 꺼짐, 직전 주기에 유닛 모터 원위치 방향, 직전 주기에 온수/스팀 상태 스팀 데우는 중, 직전 주기에 모터 구동 시간 9.899초, 직전 주기에 기억하는 전원 버튼 값 안 눌림, 직전 주기에 기억하는 에스프레소 버튼 값 안 눌림, 직전 주기에 기억하는 스팀 버튼 값 안 눌림 → 상태 동작 중, 히터 켜짐, 온수/스팀 상태 스팀 데우는 중 (`btn_espresso`=1, `boiler_temp_dc`=1299, `unit_at_press`=1, `service_ms`=299999, `pre(heater_on)`=0, `pre(unit_motor)`=2, `pre(service_state)`=2, `pre(move_ms)`=9899, `pre(power_seen)`=0, `pre(espresso_seen)`=0, `pre(steam_seen)`=0) | `machine_state`=3, `heater_on`=1, `service_state`=2 | 확인 필요 |
| safety-S17 | 전원 버튼 눌림, 보일러 129.9℃, 이번 주기 유량 1.0mL, 직전 주기에 온수/스팀 상태 온수 나오는 중, 직전 주기에 기억하는 전원 버튼 값 안 눌림 → 상태 꺼짐, 온수/스팀 상태 없음, 온수/스팀 상태가 된 지 0초, 내보낸 온수 0.0mL (`btn_power`=1, `boiler_temp_dc`=1299, `flow_dml`=10, `pre(service_state)`=1, `pre(power_seen)`=0) | `machine_state`=0, `service_state`=0, `service_ms`=0, `hot_water_dml`=0 | 확인 필요 |
| safety-S18 | 전원 버튼 안 눌림, 보일러 95.0℃, 압착 위치 스위치 0, 스팀 버튼 눌림, 직전 주기에 온수/스팀 상태 스팀 데우는 중, 직전 주기에 모터 구동 시간 0.1초, 직전 주기에 기억하는 스팀 버튼 값 안 눌림, 직전 주기에 온수/스팀 상태가 된 지 299.9초 → 상태 꺼짐 (`btn_power`=0, `boiler_temp_dc`=950, `unit_at_press`=0, `btn_steam`=1, `pre(service_state)`=2, `pre(move_ms)`=100, `pre(steam_seen)`=0, `pre(service_ms)`=299900) | `machine_state`=0 | 확인 필요 |
| safety-S19 | 보일러 95.1℃, 스팀 버튼 안 눌림, 온수 밸브 열림, 직전 주기에 유닛 모터 원위치 방향, 직전 주기에 온수/스팀 상태 스팀 데우는 중, 직전 주기에 모터 구동 시간 9.901초, 직전 주기에 온수/스팀 상태가 된 지 299.9초 → 상태 동작 중, 온수/스팀 상태 식히는 중 (`boiler_temp_dc`=951, `btn_steam`=0, `valve_hot_water`=1, `pre(unit_motor)`=2, `pre(service_state)`=2, `pre(move_ms)`=9901, `pre(service_ms)`=299900) | `machine_state`=3, `service_state`=5 | 확인 필요 |
| safety-S14 | 이번 주기 유량 1.0mL, 물통 빠짐, 잔이 끝나면 꺼질 예정 맞음, 직전 주기에 추출 밸브 열림, 직전 주기에 단계 경과 59.9초, 직전 주기에 내린 물 39.0mL → 상태 동작 중, 단계 압력 빼기, 내린 물 0.0mL (`flow_dml`=10, `tank_present`=0, `off_pending`=1, `pre(valve_brew)`=1, `pre(phase_ms)`=59900, `pre(water_dml)`=390) | `machine_state`=3, `phase`=Rest, `water_dml`=0 | 확인 필요 |
| safety-S20 | 보일러 110.0℃, 이번 주기 유량 1.0mL, 압착 위치 스위치 0, 물통 빠짐, 물받이 끼워짐, 찌꺼기통 끼워짐, 직전 주기에 추출 밸브 열림, 직전 주기에 단계 경과 59.9초, 직전 주기에 내린 물 39.0mL → 상태 꺼짐, 단계 만들지 않음 (`boiler_temp_dc`=1100, `flow_dml`=10, `unit_at_press`=0, `tank_present`=0, `tray_present`=1, `grounds_present`=1, `pre(valve_brew)`=1, `pre(phase_ms)`=59900, `pre(water_dml)`=390) | `machine_state`=0, `phase`=Idle | 확인 필요 |
| safety-S21 | 이번 주기 유량 1.0mL, 압착 위치 스위치 0, 물통 끼워짐, 물받이 빠짐, 찌꺼기통 끼워짐, 잔이 끝나면 꺼질 예정 맞음, 직전 주기에 추출 밸브 닫힘, 직전 주기에 단계 추출, 직전 주기에 단계 경과 59.999초, 직전 주기에 내린 물 39.0mL → 상태 동작 중, 단계 추출, 단계 경과 59.999초, 내린 물 39.0mL (`flow_dml`=10, `unit_at_press`=0, `tank_present`=1, `tray_present`=0, `grounds_present`=1, `off_pending`=1, `pre(valve_brew)`=0, `pre(phase)`=Brew, `pre(phase_ms)`=59999, `pre(water_dml)`=390) | `machine_state`=3, `phase`=Brew, `phase_ms`=59999, `water_dml`=390 | 확인 필요 |
| safety-S22 | 전원 버튼 안 눌림, 에스프레소 버튼 눌림, 이번 주기 유량 1.0mL, 압착 위치 스위치 0, 온수 버튼 눌림, 물통 끼워짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참 아님, 찌꺼기통 빠짐, 이번 잔에서 분쇄함 맞음, 직전 주기에 추출 밸브 열림, 직전 주기에 단계 경과 0초, 직전 주기에 내린 물 38.9mL, 직전 주기에 기억하는 에스프레소 버튼 값 안 눌림, 직전 주기에 기억하는 온수 버튼 값 안 눌림, 직전 주기에 쌓인 잔 수 5 → 상태 동작 중, 추출 밸브 닫힘, 온수/스팀 상태 없음, 단계 추출, 단계 경과 0.1초, 내린 물 39.9mL, 쌓인 잔 수 5, 찌꺼기통이 빠져 있던 시간 0.1초 (`btn_power`=0, `btn_espresso`=1, `flow_dml`=10, `unit_at_press`=0, `btn_hot_water`=1, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `grounds_present`=0, `cup_ground`=1, `pre(valve_brew)`=1, `pre(phase_ms)`=0, `pre(water_dml)`=389, `pre(espresso_seen)`=0, `pre(hot_water_seen)`=0, `pre(grounds_count)`=5) | `machine_state`=3, `valve_brew`=0, `service_state`=0, `phase`=Brew, `phase_ms`=100, `water_dml`=399, `grounds_count`=5, `grounds_out_ms`=100 | 확인 필요 |
| safety-S23 | 전원 버튼 안 눌림, 에스프레소 버튼 눌림, 이번 주기 유량 1.0mL, 온수 버튼 안 눌림, 남은 물 100mL, 물받이 가득 참 아님, 추출 밸브 열림, 이번 잔에서 분쇄함 맞음, 직전 주기에 단계 추출, 직전 주기에 기억하는 에스프레소 버튼 값 안 눌림, 직전 주기에 온수/스팀 상태가 된 지 0.1초, 직전 주기에 내보낸 온수 10.0mL, 직전 주기에 쌓인 잔 수 5, 직전 주기에 찌꺼기통이 빠져 있던 시간 5초 → 상태 동작 중, 온수/스팀 상태 없음, 단계 추출, 쌓인 잔 수 0 (`btn_power`=0, `btn_espresso`=1, `flow_dml`=10, `btn_hot_water`=0, `tank_level_ml`=100, `tray_full`=0, `valve_brew`=1, `cup_ground`=1, `pre(phase)`=Brew, `pre(espresso_seen)`=0, `pre(service_ms)`=100, `pre(hot_water_dml)`=100, `pre(grounds_count)`=5, `pre(grounds_out_ms)`=5000) | `machine_state`=3, `service_state`=0, `phase`=Brew, `grounds_count`=0 | 확인 필요 |
| safety-S1001 | 원위치 스위치 1, 압착 위치 스위치 1, 찌꺼기통 끼워짐, 직전에 단계 추출, 직전에 단계 경과 120초, 직전에 만드는 잔 수 2잔, 직전에 쌓인 잔 수 5, 직전에 찌꺼기통이 빠져 있던 시간 5초, 직전에 이번 음료에서 분쇄함 → 기기 꺼짐, 단계 만들지 않음, 만드는 잔 수 1잔, 쌓인 잔 수 2 (`unit_at_home`=1, `unit_at_press`=1, `grounds_present`=1, `pre(phase)`=Brew, `pre(phase_ms)`=120000, `pre(two_cup)`=1, `pre(grounds_count)`=5, `pre(grounds_out_ms)`=5000, `pre(cup_ground)`=1) | `machine_state`=0, `phase`=Idle, `two_cup`=0, `grounds_count`=2 | 확인 필요 |
| safety-S1002 | 보일러 130.0℃, 원위치 스위치 1, 2잔 스위치 켜짐, 온수/스팀 상태 스팀 준비, 단계 경과 120초, 직전에 꺼질 예정 아님 → 기기 동작 중, 단계 만들지 않음, 만드는 잔 수 1잔 (`boiler_temp_dc`=1300, `unit_at_home`=1, `two_cup_sw`=1, `service_state`=3, `phase_ms`=120000, `pre(off_pending)`=0) | `machine_state`=3, `phase`=Idle, `two_cup`=0 | 확인 필요 |
| safety-S1003 | 이번 주기 유량 1.0mL, 2잔 스위치 켜짐, 아메리카노 온수 추출 끝나기를 기다림, 직전에 추출 밸브 닫힘, 직전에 단계 추출, 직전에 단계 경과 59.999초, 직전에 추출한 물 39.0mL, 직전에 만드는 잔 수 1잔 → 기기 동작 중, 단계 추출, 만드는 잔 수 1잔 (`flow_dml`=10, `two_cup_sw`=1, `pour`=Wait, `pre(valve_brew)`=0, `pre(phase)`=Brew, `pre(phase_ms)`=59999, `pre(water_dml)`=390, `pre(two_cup)`=0) | `machine_state`=3, `phase`=Brew, `two_cup`=0 | 확인 필요 |

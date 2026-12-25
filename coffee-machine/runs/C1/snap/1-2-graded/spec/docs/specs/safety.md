<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# safety 고장 대응



상태: draft · 요구사항 6개 · 계약이 있는 요구사항 6개

## 요구사항

### SAFE-001 온도 이상이면 정지

**If** `TempFault`이면, 제어기는 버튼이나 만드는 단계와 관계없이 같은 주기에 `machine_state`를 0(꺼짐)으로 해야 한다

- **분류:** 안전 · 필수 · EARS 이상 상황
- **근거:** 과열이나 센서 고장인 채로 데우지 않는다. 고장 표시가 없으므로 꺼짐으로 알린다
- **검증:** 시험: 110.0℃와 0.0℃에서 바로 꺼지고 109.9℃와 0.1℃에서는 꺼지지 않는다. 온도 이상인 동안 전원 버튼을 눌러도 켜지지 않는다
- **출처:** REQ-1-A3, REQ-2-A3, REQ-5-A5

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

**While** `machine_state`가 3(동작 중)이고 직전 주기의 `phase`가 Brew인 동안, **If** 직전 주기의 `phase_ms`에 100 ms를 더한 값이 60000 ms 이상이면, 제어기는 같은 주기에 `phase`를 Rest로 해야 한다

- **분류:** 안전 · 필수 · EARS 복합
- **근거:** 물통이 비었을 때 펌프가 끝없이 돌지 않게 한다
- **검증:** 시험: 유량이 0이면 펌프가 연속 600주기 돌고 601번째 주기에 멈춘다
- **출처:** REQ-5-A3, REQ-5-A5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `machine_state == 3 and pre(phase) == 'Brew' and pre(phase_ms) + ms(100) >= ms(60000)` | `phase == 'Rest'` | 조건부 증명 |

### SAFE-005 추출 중 유닛이 압착 위치를 벗어나면 추출 끝

**While** `machine_state`가 3(동작 중)이고 직전 주기의 `phase`가 Brew인 동안, **If** `unit_at_press`가 0이면, 제어기는 같은 주기에 `phase`를 Rest로 해야 한다

- **분류:** 안전 · 필수 · EARS 복합
- **근거:** 닫히지 않은 유닛으로 물을 보내면 기기 안으로 샌다
- **검증:** 시험: 추출 중 압착 스위치가 0이 된 주기에 펌프가 멈추고, 20주기 뒤 원위치 방향으로 움직인다
- **출처:** REQ-4, REQ-7-A1, REQ-5-A5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `machine_state == 3 and pre(phase) == 'Brew' and unit_at_press == 0` | `phase == 'Rest'` | 조건부 증명 |

### SAFE-006 두 위치 스위치가 모두 1이면 정지

**If** `SwitchFault`이면, 제어기는 버튼이나 만드는 단계와 관계없이 같은 주기에 `machine_state`를 0(꺼짐)으로 해야 한다

- **분류:** 안전 · 필수 · EARS 이상 상황
- **근거:** 유닛은 두 위치에 동시에 있을 수 없으므로 스위치 하나는 고장이다. 그대로 만들면 압착되지 않은 유닛으로 물을 보내 샐 수 있다
- **검증:** 시험: 예열 중, 준비, 동작 중에 두 스위치가 모두 1이 된 주기에 꺼지고, 그대로이면 전원 버튼을 눌러도 켜지지 않는다
- **출처:** REQ-4-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SwitchFault` | `machine_state == 0` | 조건부 증명 |

## 증명된 성질

| ID | 성질 | 식 | 판정 |
|---|---|---|---|
| SAFE-P1 | 펌프는 한 번에 60초를 넘겨 돌지 않는다 | `implies(pump_on == 1, phase_ms < ms(60000))` | 증명됨 (1단계 귀납) |
| SAFE-P2 | 유닛 모터는 한 방향으로 10초를 넘겨 돌지 않는다 | `implies(unit_motor != 0, move_ms < ms(10000))` | 증명됨 (1단계 귀납) |
| SAFE-P3 | 보일러가 110.0℃ 이상으로 과열되면 히터와 펌프가 돌지 않는다 | `implies(boiler_temp_dc >= 1100, heater_on == 0 and pump_on == 0)` | 증명됨 (1단계 귀납) |

## 확인한 상황

솔버가 조건마다 경계의 안팎을 골라 사람에게 보여 준 예입니다. 빌드할 때마다 계약이 지금도 같은 결과를 내는지 다시 증명합니다.

| ID | 상황 | 결과 | 사람 확인 |
|---|---|---|---|
| safety-S1 | 전원 버튼 안 눌림, 에스프레소 버튼 눌림, 보일러 110.0℃, 압착 위치 스위치 0, 직전 주기에 상태 준비, 직전 주기에 모터 구동 0.1초, 직전 주기에 기억하는 에스프레소 버튼 값 안 눌림 → 상태 꺼짐, 히터 꺼짐 (`btn_power`=0, `btn_espresso`=1, `boiler_temp_dc`=1100, `unit_at_press`=0, `pre(machine_state)`=2, `pre(move_ms)`=100, `pre(espresso_seen)`=0) | `machine_state`=0, `heater_on`=0 | 확인 필요 |
| safety-S2 | 전원 버튼 안 눌림, 에스프레소 버튼 눌림, 보일러 109.9℃, 원위치 스위치 1, 압착 위치 스위치 0, 직전 주기에 유닛 모터 원위치 방향, 직전 주기에 단계 원위치 복귀, 직전 주기에 모터 구동 9.9초, 직전 주기에 꺼질 예정 아님, 직전 주기에 기억하는 전원 버튼 값 안 눌림, 직전 주기에 기억하는 에스프레소 버튼 값 안 눌림 → 상태 준비 (`btn_power`=0, `btn_espresso`=1, `boiler_temp_dc`=1099, `unit_at_home`=1, `unit_at_press`=0, `pre(unit_motor)`=2, `pre(phase)`=Return, `pre(move_ms)`=9900, `pre(off_pending)`=0, `pre(power_seen)`=0, `pre(espresso_seen)`=0) | `machine_state`=2 | 확인 필요 |
| safety-S3 | 전원 버튼 안 눌림, 에스프레소 버튼 눌림, 보일러 0.0℃, 압착 위치 스위치 0, 직전 주기에 상태 준비, 직전 주기에 모터 구동 0.1초, 직전 주기에 기억하는 에스프레소 버튼 값 안 눌림 → 상태 꺼짐, 히터 꺼짐 (`btn_power`=0, `btn_espresso`=1, `boiler_temp_dc`=0, `unit_at_press`=0, `pre(machine_state)`=2, `pre(move_ms)`=100, `pre(espresso_seen)`=0) | `machine_state`=0, `heater_on`=0 | 확인 필요 |
| safety-S4 | 에스프레소 버튼 안 눌림, 보일러 0.1℃, 히터 켜짐, 직전 주기에 상태 준비, 직전 주기에 유닛 모터 원위치 방향, 직전 주기에 모터 구동 9.9초, 직전 주기에 꺼질 예정 아님, 직전 주기에 기억하는 전원 버튼 값 안 눌림, 직전 주기에 기억하는 에스프레소 버튼 값 안 눌림 → 상태 예열 중 (`btn_espresso`=0, `boiler_temp_dc`=1, `heater_on`=1, `pre(machine_state)`=2, `pre(unit_motor)`=2, `pre(move_ms)`=9900, `pre(off_pending)`=0, `pre(power_seen)`=0, `pre(espresso_seen)`=0) | `machine_state`=1 | 확인 필요 |
| safety-S5 | 보일러 0.1℃, 원위치 스위치 1, 압착 위치 스위치 0, 직전 주기에 유닛 모터 압착 방향, 직전 주기에 모터 구동 9.9초, 직전 주기에 꺼질 예정 → 상태 꺼짐 (`boiler_temp_dc`=1, `unit_at_home`=1, `unit_at_press`=0, `pre(unit_motor)`=1, `pre(move_ms)`=9900, `pre(off_pending)`=1) | `machine_state`=0 | 확인 필요 |
| safety-S6 | 전원 버튼 안 눌림, 에스프레소 버튼 안 눌림, 보일러 109.9℃, 원위치 스위치 1, 압착 위치 스위치 0, 직전 주기에 유닛 모터 압착 방향, 직전 주기에 단계 경과 6.9초, 직전 주기에 모터 구동 9.899초, 직전 주기에 꺼질 예정 아님 → 상태 동작 중, 유닛 모터 압착 방향, 단계 압착 위치로 이동, 모터 구동 9.999초 (`btn_power`=0, `btn_espresso`=0, `boiler_temp_dc`=1099, `unit_at_home`=1, `unit_at_press`=0, `pre(unit_motor)`=1, `pre(phase_ms)`=6900, `pre(move_ms)`=9899, `pre(off_pending)`=0) | `machine_state`=3, `unit_motor`=1, `phase`=Press, `move_ms`=9999 | 확인 필요 |
| safety-S7 | 전원 버튼 안 눌림, 에스프레소 버튼 안 눌림, 보일러 0.1℃, 단계 압착 위치로 이동, 직전 주기에 유닛 모터 원위치 방향, 직전 주기에 모터 구동 9.901초 → 상태 동작 중, 유닛 모터 압착 방향, 모터 구동 0초 (`btn_power`=0, `btn_espresso`=0, `boiler_temp_dc`=1, `phase`=Press, `pre(unit_motor)`=2, `pre(move_ms)`=9901) | `machine_state`=3, `unit_motor`=1, `move_ms`=0 | 확인 필요 |
| safety-S8 | 펌프 켜짐, 직전 주기에 유닛 모터 압착 방향, 직전 주기에 모터 구동 9.901초 → 상태 동작 중, 단계 추출 (`pump_on`=1, `pre(unit_motor)`=1, `pre(move_ms)`=9901) | `machine_state`=3, `phase`=Brew | 확인 필요 |
| safety-S9 | 전원 버튼 안 눌림, 에스프레소 버튼 눌림, 보일러 109.9℃, 압착 위치 스위치 0, 단계 경과 0.2초, 직전 주기에 상태 준비, 직전 주기에 모터 구동 9.9초, 직전 주기에 펌프가 멈춘 지 2초, 직전 주기에 기억하는 에스프레소 버튼 값 안 눌림 → 상태 꺼짐, 유닛 모터 정지, 단계 만들지 않음 (`btn_power`=0, `btn_espresso`=1, `boiler_temp_dc`=1099, `unit_at_press`=0, `phase_ms`=200, `pre(machine_state)`=2, `pre(move_ms)`=9900, `pre(pump_off_ms)`=2000, `pre(espresso_seen)`=0) | `machine_state`=0, `unit_motor`=0, `phase`=Idle | 확인 필요 |
| safety-S10 | 전원 버튼 눌림, 에스프레소 버튼 눌림, 보일러 87.9℃, 압착 위치 스위치 1, 히터 켜짐, 단계 만들지 않음, 직전 주기에 상태 준비, 직전 주기에 모터 구동 9.901초, 직전 주기에 펌프가 멈춘 지 1.999초 → 상태 예열 중, 유닛 모터 정지, 모터 구동 0초 (`btn_power`=1, `btn_espresso`=1, `boiler_temp_dc`=879, `unit_at_press`=1, `heater_on`=1, `phase`=Idle, `pre(machine_state)`=2, `pre(move_ms)`=9901, `pre(pump_off_ms)`=1999) | `machine_state`=1, `unit_motor`=0, `move_ms`=0 | 확인 필요 |
| safety-S11 | 직전 100ms 유량 1.0mL, 압착 위치 스위치 0, 꺼질 예정, 직전 주기에 단계 추출, 직전 주기에 단계 경과 59.9초, 직전 주기에 내린 물 39.0mL → 상태 동작 중, 단계 압력 빼기, 내린 물 0.0mL (`flow_dml`=10, `unit_at_press`=0, `off_pending`=1, `pre(phase)`=Brew, `pre(phase_ms)`=59900, `pre(water_dml)`=390) | `machine_state`=3, `phase`=Rest, `water_dml`=0 | 확인 필요 |
| safety-S12 | 보일러 110.0℃, 직전 100ms 유량 1.0mL, 압착 위치 스위치 0, 직전 주기에 단계 추출, 직전 주기에 단계 경과 59.9초, 직전 주기에 내린 물 39.0mL → 상태 꺼짐, 단계 만들지 않음 (`boiler_temp_dc`=1100, `flow_dml`=10, `unit_at_press`=0, `pre(phase)`=Brew, `pre(phase_ms)`=59900, `pre(water_dml)`=390) | `machine_state`=0, `phase`=Idle | 확인 필요 |
| safety-S13 | 보일러 109.9℃, 직전 100ms 유량 1.0mL, 원위치 스위치 0, 압착 위치 스위치 1, 직전 주기에 단계 원위치 대기, 직전 주기에 단계 경과 59.9초, 직전 주기에 모터 구동 9.899초, 직전 주기에 내린 물 39.0mL → 상태 동작 중, 단계 원위치 대기, 단계 경과 60초 (`boiler_temp_dc`=1099, `flow_dml`=10, `unit_at_home`=0, `unit_at_press`=1, `pre(phase)`=WaitHome, `pre(phase_ms)`=59900, `pre(move_ms)`=9899, `pre(water_dml)`=390) | `machine_state`=3, `phase`=WaitHome, `phase_ms`=60000 | 확인 필요 |
| safety-S14 | 직전 100ms 유량 1.0mL, 펌프 켜짐, 직전 주기에 단계 추출, 직전 주기에 단계 경과 59.899초, 직전 주기에 내린 물 38.9mL → 상태 동작 중, 단계 추출, 내린 물 39.9mL (`flow_dml`=10, `pump_on`=1, `pre(phase)`=Brew, `pre(phase_ms)`=59899, `pre(water_dml)`=389) | `machine_state`=3, `phase`=Brew, `water_dml`=399 | 확인 필요 |
| safety-S15 | 전원 버튼 안 눌림, 에스프레소 버튼 눌림, 보일러 109.9℃, 원위치 스위치 1, 압착 위치 스위치 1, 직전 주기에 상태 준비, 직전 주기에 기억하는 에스프레소 버튼 값 안 눌림 → 상태 꺼짐 (`btn_power`=0, `btn_espresso`=1, `boiler_temp_dc`=1099, `unit_at_home`=1, `unit_at_press`=1, `pre(machine_state)`=2, `pre(espresso_seen)`=0) | `machine_state`=0 | 확인 필요 |

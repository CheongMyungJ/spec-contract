<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# power 전원, 상태 표시, 히터



상태: draft · 요구사항 15개 · 계약이 있는 요구사항 15개

## 요구사항

### PWR-001 켜면서 예열 시작

**While** 직전 주기의 `machine_state`가 0(꺼짐)이고 `boiler_temp_dc`가 930(93.0℃) 미만이며 `SafetyStop`이 아닌 동안, **When** `PowerPress`가 일어나면, 제어기는 같은 주기에 `machine_state`를 1(예열 중)로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 보일러를 데우는 동안 아직 커피를 만들 수 없음을 알린다
- **검증:** 시험: 꺼짐에서 25.0℃와 92.9℃로 전원 버튼을 누른 주기에 1이 나온다
- **출처:** REQ-1, REQ-9-A2, REQ-2-A3, REQ-5-A5, REQ-8-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(machine_state) == 0 and PowerPress and boiler_temp_dc < 930 and not SafetyStop` | `machine_state == 1` | 조건부 증명 |

### PWR-002 이미 데워진 채로 켜기

**While** 직전 주기의 `machine_state`가 0(꺼짐)이고 `boiler_temp_dc`가 930(93.0℃) 이상 950(95.0℃) 이하이며 `SafetyStop`이 아닌 동안, **When** `PowerPress`가 일어나면, 제어기는 같은 주기에 `machine_state`를 2(준비)로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 준비 표시의 조건은 93도뿐이므로 이미 뜨거우면 예열을 거칠 까닭이 없다. 95.0℃를 넘으면 SVC-018에 따라 먼저 식힌다. 켤 때 60.0℃ 이상이므로 헹구지 않는다
- **검증:** 시험: 꺼짐에서 93.0℃와 95.0℃로 전원 버튼을 누른 주기에 2가 나온다
- **출처:** REQ-1, REQ-2-A1, REQ-2-A3, REQ-9-A2, REQ-2-A4, REQ-5-A5, REQ-8-A1, REQ-16-A2, REQ-13-A2, REQ-30-A3, REQ-31-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(machine_state) == 0 and PowerPress and boiler_temp_dc >= 930 and boiler_temp_dc <= 950 and not SafetyStop` | `machine_state == 2` | 조건부 증명 |

### PWR-003 끄기

**While** 직전 주기의 `machine_state`가 1(예열 중) 또는 2(준비)이고 `RinseNeeded`가 아닌 동안, **When** `PowerPress`나 `AutoOff`가 일어나면, 제어기는 같은 주기에 다른 버튼과 관계없이 `machine_state`를 0(꺼짐)으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 켠 뒤로 커피를 뽑지 않았으면 끝낼 잔도 헹굴 것도 없으므로 바로 꺼도 된다. `RinseNeeded`이면 RIN-006부터 RIN-009에 따라 헹구고 끈다
- **검증:** 시험: 켠 뒤로 커피를 뽑지 않았을 때 예열 중과 준비에서 전원 버튼을 누른 주기에 0이 나온다. 에스프레소, 아메리카노, 온수, 스팀 버튼을 함께 눌러도 같다. 온수만 쓴 뒤 준비로 30분이 지나도 헹구지 않고 꺼진다
- **출처:** REQ-9, REQ-9-A2, REQ-2-A4, REQ-8-A1, REQ-10-A3, REQ-26-A15, REQ-31, REQ-32, REQ-34, REQ-34-A1, REQ-31-A3, REQ-30-A6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(machine_state) in {1, 2} and (PowerPress or AutoOff) and not RinseNeeded` | `machine_state == 0` | 조건부 증명 |

### PWR-004 다 데워지면 준비 표시

**While** 직전 주기의 `machine_state`가 1(예열 중)이고 `PowerPress`와 `AutoOff`와 `SafetyStop`이 모두 아니며, 직전 주기의 `rinse`가 NoRinse이거나 직전 주기의 `rinse`가 Due인데 직전 주기의 `bean_ms`가 0보다 큰 동안, **When** `boiler_temp_dc`가 930(93.0℃) 이상이면, 제어기는 유닛 위치와 관계없이 `machine_state`를 2(준비)로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 커피를 주문할 수 있음을 알린다
- **검증:** 시험: 60.0℃에서 켠 예열 중 92.9℃에서는 1, 93.0℃가 된 주기에는 2가 나온다. 유닛이 원위치에 없어도 같다
- **출처:** REQ-2, REQ-2-A1, REQ-2-A2, REQ-2-A4, REQ-8-A1, REQ-30, REQ-30-A2, REQ-30-A3, REQ-31-A3, REQ-30-A6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(machine_state) == 1 and not PowerPress and not AutoOff and not SafetyStop and boiler_temp_dc >= 930 and (pre(rinse) == 'NoRinse' or (pre(rinse) == 'Due' and pre(bean_ms) > 0))` | `machine_state == 2` | 조건부 증명 |

### PWR-005 식으면 예열 중으로 복귀

**While** 직전 주기의 `machine_state`가 2(준비)이고 `PowerPress`와 `AutoOff`와 `OrderPress`와 `SafetyStop`이 모두 아닌 동안, **When** `boiler_temp_dc`가 880(88.0℃) 미만이면, 제어기는 `machine_state`를 1(예열 중)로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 식은 보일러를 준비로 알리지 않는다
- **검증:** 시험: 준비에서 88.0℃이면 2, 87.9℃이면 1이 나온다
- **출처:** REQ-2-A2, REQ-20-A2, REQ-3-A2, REQ-34

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(machine_state) == 2 and not PowerPress and not AutoOff and not OrderPress and not SafetyStop and boiler_temp_dc < 880` | `machine_state == 1` | 조건부 증명 |

### PWR-006 꺼진 동안 히터 끔

**While** `machine_state`가 0(꺼짐)인 동안, 제어기는 `heater_on`을 0으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 꺼진 기기가 가열되지 않게 한다
- **검증:** 시험: 꺼진 주기부터 온도와 관계없이 히터 출력이 0이다
- **출처:** REQ-9, REQ-1-A3, REQ-7-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `machine_state == 0` | `heater_on == 0` | 조건부 증명 |

### PWR-007 히터 끄는 온도

**While** `machine_state`가 1, 2, 3 중 하나이고 `service_state`가 0 또는 1인 동안, **When** `boiler_temp_dc`가 930(93.0℃) 이상이면, 제어기는 `heater_on`을 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 목표 온도를 넘겨 데우지 않는다. 스팀과 식히기의 히터는 SVC-019부터 SVC-023이 정한다
- **검증:** 시험: 예열 중, 준비, 동작 중 모두 93.0℃에서 히터가 꺼진다
- **출처:** REQ-1, REQ-1-A2, REQ-1-A6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `machine_state != 0 and service_state in {0, 1} and boiler_temp_dc >= 930` | `heater_on == 0` | 조건부 증명 |

### PWR-008 히터 켜는 온도

**While** `machine_state`가 1, 2, 3 중 하나이고 `service_state`가 0 또는 1인 동안, **When** `boiler_temp_dc`가 920(92.0℃) 미만이면, 제어기는 `heater_on`을 1로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 추출 온도로 데우고 유지한다
- **검증:** 시험: 예열 중, 준비, 동작 중 모두 91.9℃에서 히터가 켜진다
- **출처:** REQ-1, REQ-1-A2, REQ-1-A6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `machine_state != 0 and service_state in {0, 1} and boiler_temp_dc < 920` | `heater_on == 1` | 조건부 증명 |

### PWR-009 히터 직전 상태 유지

**While** 직전 주기와 이번 주기의 `machine_state`가 모두 1, 2, 3 중 하나이고 이번 주기의 `service_state`가 0 또는 1인 동안, **When** `boiler_temp_dc`가 920(92.0℃) 이상 930(93.0℃) 미만이면, 제어기는 `heater_on`을 직전 주기의 값으로 유지해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 히터가 자주 켜지고 꺼지지 않게 한다
- **검증:** 시험: 92.0℃와 92.9℃에서 켜져 있던 히터는 켜진 채, 꺼져 있던 히터는 꺼진 채 남는다
- **출처:** REQ-1, REQ-1-A2, REQ-1-A6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(machine_state) != 0 and machine_state != 0 and service_state in {0, 1} and boiler_temp_dc >= 920 and boiler_temp_dc < 930` | `heater_on == pre(heater_on)` | 조건부 증명 |

### PWR-010 전원 버튼 직전 값 기억

제어기는 매 주기 `power_seen`을 이번 주기의 `btn_power` 값으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 누르고 있는 동안 켜짐과 꺼짐이 되풀이되지 않게 누르는 순간만 가려낸다
- **검증:** 시험: 전원 버튼을 3초 누르고 있어도 한 번만 인정한다. 첫 주기부터 눌려 있던 버튼은 뗐다가 다시 눌러야 인정한다
- **출처:** REQ-8-A1, REQ-1-A5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `power_seen == btn_power` | 증명됨 |

### PWR-011 에스프레소 버튼 직전 값 기억

제어기는 매 주기 `espresso_seen`을 이번 주기의 `btn_espresso` 값으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 예열 중부터 누르고 있던 버튼이 준비가 되는 순간 주문으로 바뀌지 않게 한다
- **검증:** 시험: 예열 중부터 누르고 있으면 준비가 되어도 시작하지 않고, 뗐다가 다시 누르면 시작한다
- **출처:** REQ-8-A1, REQ-1-A5, REQ-20-A2, REQ-10-A3, REQ-13-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `espresso_seen == btn_espresso` | 증명됨 |

### PWR-012 켤 때 바로 데우기

**While** `boiler_temp_dc`가 930(93.0℃) 미만인 동안, **When** `machine_state`가 0(꺼짐)에서 0이 아닌 값으로 바뀌면, 제어기는 같은 주기에 `heater_on`을 1로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 92.0℃와 93.0℃ 사이에서 켜도 식기를 기다리지 않고 93.0℃까지 데운다. 켜진 히터는 PWR-009에 따라 93.0℃까지 유지된다
- **검증:** 시험: 92.0℃와 92.9℃에서 켠 주기에 히터가 켜지고 93.0℃가 될 때까지 켜져 있다. 93.0℃에서 켜면 히터는 꺼져 있다
- **출처:** REQ-1-A6, REQ-1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(machine_state) == 0 and machine_state != 0 and boiler_temp_dc < 930` | `heater_on == 1` | 조건부 증명 |

### PWR-013 꺼짐 유지

**While** 직전 주기의 `machine_state`가 0(꺼짐)이고 `PowerPress`가 아닌 동안, 제어기는 `machine_state`를 0(꺼짐)으로 유지해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 전원 버튼을 새로 누르기 전에는 고장이 사라져도 저절로 켜지지 않는다
- **검증:** 시험: 고장으로 꺼진 뒤 입력이 정상으로 돌아와도 0이 유지되고, 전원 버튼을 새로 눌러야 켜진다
- **출처:** REQ-9, REQ-1-A5, REQ-2-A3, REQ-5-A5, REQ-10-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(machine_state) == 0 and not PowerPress` | `machine_state == 0` | 조건부 증명 |

### PWR-014 예열 중 유지

**While** 직전 주기의 `machine_state`가 1(예열 중)이고 `PowerPress`와 `AutoOff`와 `SafetyStop`과 `StartHeated`가 모두 아니며 `boiler_temp_dc`가 930(93.0℃) 미만인 동안, 제어기는 `btn_espresso`, `btn_americano`, `btn_hot_water`, `btn_steam`의 값과 관계없이 `machine_state`를 1(예열 중)로 유지해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 다 데워지기 전에 준비로 알리지 않는다
- **검증:** 시험: 예열 중 92.9℃에서 에스프레소, 아메리카노, 온수, 스팀 버튼을 눌러도 1이 유지된다
- **출처:** REQ-2, REQ-2-A2, REQ-8-A1, REQ-10-A3, REQ-26-A9, REQ-34, REQ-30-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(machine_state) == 1 and not PowerPress and not AutoOff and not SafetyStop and not StartHeated and boiler_temp_dc < 930` | `machine_state == 1` | 조건부 증명 |

### PWR-015 준비 유지

**While** 직전 주기의 `machine_state`가 2(준비)이고 `PowerPress`와 `AutoOff`와 `OrderPress`와 `SafetyStop`이 모두 아니며 `boiler_temp_dc`가 880(88.0℃) 이상인 동안, 제어기는 `machine_state`를 2(준비)로 유지해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 표시가 자주 바뀌지 않고, 새로 누르지 않은 커피를 만들지 않는다
- **검증:** 시험: 예열 중에 눌렀다 뗀 에스프레소 버튼은 준비가 된 뒤에도 만들기를 시작하지 않는다. 88.0℃에서 2가 유지된다. 물 보충 표시가 켜진 채 에스프레소, 아메리카노, 온수 버튼을 눌러도 2가 유지된다
- **출처:** REQ-2-A2, REQ-8-A1, REQ-20-A2, REQ-24-A2, REQ-26-A9, REQ-26-A7, REQ-34

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(machine_state) == 2 and not PowerPress and not AutoOff and not OrderPress and not SafetyStop and boiler_temp_dc >= 880` | `machine_state == 2` | 조건부 증명 |

## 증명된 성질

| ID | 성질 | 식 | 판정 |
|---|---|---|---|
| PWR-P1 | 기기가 꺼져 있으면 히터, 그라인더, 유닛 모터, 펌프, 추출 밸브, 온수 밸브, 스팀 밸브가 모두 멈추거나 닫혀 있다 | `implies(machine_state == 0, heater_on == 0 and grinder_on == 0 and unit_motor == 0 and pump_on == 0 and valve_brew == 0 and valve_hot_water == 0 and valve_steam == 0)` | 증명됨 (1단계 귀납) |
| PWR-P2 | 준비로 표시된 동안 보일러는 88.0℃ 이상이다 | `implies(machine_state == 2, boiler_temp_dc >= 880)` | 증명됨 (1단계 귀납) |

## 확인한 상황

솔버가 조건마다 경계의 안팎을 골라 사람에게 보여 준 예입니다. 빌드할 때마다 계약이 지금도 같은 결과를 내는지 다시 증명합니다.

| ID | 상황 | 결과 | 사람 확인 |
|---|---|---|---|
| power-S1 | 예열 중, 보일러 93.0℃, 유닛이 원위치로 돌아오는 중이고 걸리지 않음, 버튼 안 눌림, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초 → 준비로 표시하고 유닛은 계속 원위치로 돌아간다 (`btn_power`=0, `boiler_temp_dc`=930, `unit_at_home`=0, `pre(machine_state)`=1, `pre(unit_motor)`=2, `pre(move_ms)`=5000, `pre(pump_off_ms)`=2000, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0) | `machine_state`=2, `unit_motor`=2 | 승인 · 담당자 · 2026-12-24 |
| power-S2 | 꺼져 있고 보일러가 이미 93.0℃일 때 전원 버튼을 누름 → 예열 중을 거치지 않고 바로 준비로 표시한다 (`btn_power`=1, `boiler_temp_dc`=930, `unit_at_press`=0, `pre(machine_state)`=0, `pre(power_seen)`=0, `pre(unit_motor)`=0) | `machine_state`=2 | 승인 · 담당자 · 2026-12-24 |
| power-S3 | 꺼져 있고 보일러가 92.9℃일 때 전원 버튼을 누름 → 예열 중으로 표시하고 바로 히터를 켠다 (`btn_power`=1, `boiler_temp_dc`=929, `unit_at_press`=0, `pre(machine_state)`=0, `pre(power_seen)`=0, `pre(unit_motor)`=0) | `machine_state`=1, `heater_on`=1 | 승인 · 담당자 · 2026-12-24 |
| power-S4 | 전원 버튼 안 눌림, 보일러 92.9℃, 압착 위치 스위치 0, 직전 주기에 상태 꺼짐, 직전 주기에 기억하는 전원 버튼 값 안 눌림 → 상태 꺼짐, 히터 꺼짐 (`btn_power`=0, `boiler_temp_dc`=929, `unit_at_press`=0, `pre(machine_state)`=0, `pre(power_seen)`=0) | `machine_state`=0, `heater_on`=0 | 확인 필요 |
| power-S5 | 전원 버튼 눌림, 보일러 92.9℃, 압착 위치 스위치 0, 히터 꺼짐, 직전 주기에 상태 꺼짐 → 상태 꺼짐 (`btn_power`=1, `boiler_temp_dc`=929, `unit_at_press`=0, `heater_on`=0, `pre(machine_state)`=0) | `machine_state`=0 | 확인 필요 |
| power-S6 | 전원 버튼 눌림, 보일러 0.0℃, 압착 위치 스위치 0, 직전 주기에 상태 꺼짐, 직전 주기에 기억하는 전원 버튼 값 안 눌림 → 상태 꺼짐 (`btn_power`=1, `boiler_temp_dc`=0, `unit_at_press`=0, `pre(machine_state)`=0, `pre(power_seen)`=0) | `machine_state`=0 | 확인 필요 |
| power-S7 | 압착 위치 스위치 1, 히터 켜짐, 직전 주기에 상태 꺼짐 → 상태 예열 중 (`unit_at_press`=1, `heater_on`=1, `pre(machine_state)`=0) | `machine_state`=1 | 확인 필요 |
| power-S8 | 전원 버튼 눌림, 보일러 92.9℃, 원위치 스위치 1, 압착 위치 스위치 1, 직전 주기에 상태 꺼짐, 직전 주기에 기억하는 전원 버튼 값 안 눌림 → 상태 꺼짐 (`btn_power`=1, `boiler_temp_dc`=929, `unit_at_home`=1, `unit_at_press`=1, `pre(machine_state)`=0, `pre(power_seen)`=0) | `machine_state`=0 | 확인 필요 |
| power-S9 | 전원 버튼 눌림, 보일러 92.9℃, 원위치 스위치 1, 압착 위치 스위치 0, 직전 주기에 상태 꺼짐, 직전 주기에 기억하는 전원 버튼 값 안 눌림 → 상태 예열 중 (`btn_power`=1, `boiler_temp_dc`=929, `unit_at_home`=1, `unit_at_press`=0, `pre(machine_state)`=0, `pre(power_seen)`=0) | `machine_state`=1 | 확인 필요 |
| power-S10 | 전원 버튼 눌림, 보일러 93.0℃, 압착 위치 스위치 0, 직전 주기에 상태 예열 중, 직전 주기에 모터 구동 0.1초, 직전 주기에 기억하는 전원 버튼 값 안 눌림, 직전 주기에 헹굼과 관계없음, 켠 뒤로 커피를 뽑지 않음 → 상태 꺼짐 (`btn_power`=1, `boiler_temp_dc`=930, `unit_at_press`=0, `pre(machine_state)`=1, `pre(move_ms)`=100, `pre(power_seen)`=0, `pre(rinse)`=NoRinse, `pre(coffee_made)`=0) | `machine_state`=0 | 확인 필요 |
| power-S11 | 전원 버튼 안 눌림, 보일러 93.0℃, 압착 위치 스위치 0, 직전 주기에 상태 꺼짐, 직전 주기에 기억하는 전원 버튼 값 안 눌림 → 상태 꺼짐 (`btn_power`=0, `boiler_temp_dc`=930, `unit_at_press`=0, `pre(machine_state)`=0, `pre(power_seen)`=0) | `machine_state`=0 | 확인 필요 |
| power-S12 | 전원 버튼 눌림, 보일러 93.0℃, 압착 위치 스위치 0, 직전 주기에 상태 꺼짐, 직전 주기에 기억하는 전원 버튼 값 눌림 → 상태 꺼짐 (`btn_power`=1, `boiler_temp_dc`=930, `unit_at_press`=0, `pre(machine_state)`=0, `pre(power_seen)`=1) | `machine_state`=0 | 확인 필요 |
| power-S15 | 전원 버튼 눌림, 보일러 109.9℃, 원위치 스위치 1, 압착 위치 스위치 1, 직전 주기에 상태 꺼짐, 직전 주기에 기억하는 전원 버튼 값 안 눌림 → 상태 꺼짐 (`btn_power`=1, `boiler_temp_dc`=1099, `unit_at_home`=1, `unit_at_press`=1, `pre(machine_state)`=0, `pre(power_seen)`=0) | `machine_state`=0 | 확인 필요 |
| power-S16 | 전원 버튼 안 눌림, 보일러 109.9℃, 원위치 스위치 0, 압착 위치 스위치 1, 직전 주기에 상태 예열 중, 직전 주기에 유닛 모터 원위치 방향, 직전 주기에 모터 구동 9.899초, 직전 주기에 기억하는 전원 버튼 값 안 눌림, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초 → 상태 준비 (`btn_power`=0, `boiler_temp_dc`=1099, `unit_at_home`=0, `unit_at_press`=1, `pre(machine_state)`=1, `pre(unit_motor)`=2, `pre(move_ms)`=9899, `pre(power_seen)`=0, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0) | `machine_state`=2 | 확인 필요 |
| power-S17 | 전원 버튼 눌림, 보일러 109.9℃, 원위치 스위치 0, 압착 위치 스위치 0, 직전 주기에 상태 예열 중, 직전 주기에 유닛 모터 정지, 직전 주기에 모터 구동 9.9초, 직전 주기에 기억하는 전원 버튼 값 눌림, 직전 주기에 헹굼과 관계없음, 켠 뒤로 커피를 뽑지 않음, 쓰지 않은 시간은 0초 → 상태 준비 (`btn_power`=1, `boiler_temp_dc`=1099, `unit_at_home`=0, `unit_at_press`=0, `pre(machine_state)`=1, `pre(unit_motor)`=0, `pre(move_ms)`=9900, `pre(power_seen)`=1, `pre(rinse)`=NoRinse, `pre(coffee_made)`=0, `pre(idle_ms)`=0) | `machine_state`=2 | 확인 필요 |
| power-S18 | 전원 버튼 안 눌림, 보일러 110.0℃, 압착 위치 스위치 0, 직전 주기에 상태 예열 중, 직전 주기에 모터 구동 0.1초 → 상태 꺼짐 (`btn_power`=0, `boiler_temp_dc`=1100, `unit_at_press`=0, `pre(machine_state)`=1, `pre(move_ms)`=100) | `machine_state`=0 | 확인 필요 |
| power-S19 | 전원 버튼 안 눌림, 보일러 109.9℃, 원위치 스위치 0, 직전 주기에 상태 예열 중, 직전 주기에 유닛 모터 원위치 방향, 직전 주기에 모터 구동 9.9초 → 상태 꺼짐 (`btn_power`=0, `boiler_temp_dc`=1099, `unit_at_home`=0, `pre(machine_state)`=1, `pre(unit_motor)`=2, `pre(move_ms)`=9900) | `machine_state`=0 | 확인 필요 |
| power-S20 | 전원 버튼 안 눌림, 보일러 109.9℃, 원위치 스위치 1, 압착 위치 스위치 0, 직전 주기에 상태 예열 중, 직전 주기에 유닛 모터 원위치 방향, 직전 주기에 모터 구동 9.9초, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초 → 상태 준비 (`btn_power`=0, `boiler_temp_dc`=1099, `unit_at_home`=1, `unit_at_press`=0, `pre(machine_state)`=1, `pre(unit_motor)`=2, `pre(move_ms)`=9900, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0) | `machine_state`=2 | 확인 필요 |
| power-S21 | 전원 버튼 안 눌림, 보일러 109.9℃, 원위치 스위치 1, 압착 위치 스위치 1, 직전 주기에 상태 예열 중 → 상태 꺼짐 (`btn_power`=0, `boiler_temp_dc`=1099, `unit_at_home`=1, `unit_at_press`=1, `pre(machine_state)`=1) | `machine_state`=0 | 확인 필요 |
| power-S22 | 전원 버튼 안 눌림, 보일러 92.9℃, 원위치 스위치 0, 압착 위치 스위치 1, 직전 주기에 상태 예열 중, 직전 주기에 히터 꺼짐, 직전 주기에 유닛 모터 원위치 방향, 직전 주기에 모터 구동 9.899초, 직전 주기에 기억하는 전원 버튼 값 안 눌림, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초 → 상태 예열 중, 히터 꺼짐 (`btn_power`=0, `boiler_temp_dc`=929, `unit_at_home`=0, `unit_at_press`=1, `pre(machine_state)`=1, `pre(heater_on)`=0, `pre(unit_motor)`=2, `pre(move_ms)`=9899, `pre(power_seen)`=0, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0) | `machine_state`=1, `heater_on`=0 | 확인 필요 |
| power-S23 | 에스프레소 버튼 안 눌림, 보일러 87.9℃, 압착 위치 스위치 0, 히터 꺼짐, 직전 주기에 상태 준비, 직전 주기에 모터 구동 0.1초 → 상태 꺼짐 (`btn_espresso`=0, `boiler_temp_dc`=879, `unit_at_press`=0, `heater_on`=0, `pre(machine_state)`=2, `pre(move_ms)`=100) | `machine_state`=0 | 확인 필요 |
| power-S24 | 전원 버튼 안 눌림, 에스프레소 버튼 안 눌림, 보일러 0.0℃, 압착 위치 스위치 0, 직전 주기에 상태 준비, 직전 주기에 모터 구동 0.1초 → 상태 꺼짐 (`btn_power`=0, `btn_espresso`=0, `boiler_temp_dc`=0, `unit_at_press`=0, `pre(machine_state)`=2, `pre(move_ms)`=100) | `machine_state`=0 | 확인 필요 |
| power-S26 | 전원 버튼 안 눌림, 에스프레소 버튼 안 눌림, 보일러 0.1℃, 원위치 스위치 0, 직전 주기에 상태 준비, 직전 주기에 유닛 모터 원위치 방향, 직전 주기에 모터 구동 9.9초 → 상태 꺼짐 (`btn_power`=0, `btn_espresso`=0, `boiler_temp_dc`=1, `unit_at_home`=0, `pre(machine_state)`=2, `pre(unit_motor)`=2, `pre(move_ms)`=9900) | `machine_state`=0 | 확인 필요 |
| power-S27 | 전원 버튼 안 눌림, 에스프레소 버튼 안 눌림, 보일러 0.1℃, 원위치 스위치 1, 압착 위치 스위치 1, 직전 주기에 상태 준비 → 상태 꺼짐 (`btn_power`=0, `btn_espresso`=0, `boiler_temp_dc`=1, `unit_at_home`=1, `unit_at_press`=1, `pre(machine_state)`=2) | `machine_state`=0 | 확인 필요 |
| power-S29 | 전원 버튼 눌림, 보일러 0.1℃, 원위치 스위치 0, 압착 위치 스위치 0, 히터 켜짐, 직전 주기에 상태 예열 중, 직전 주기에 모터 구동 9.9초, 직전 주기에 헹굼과 관계없음, 켠 뒤로 커피를 뽑지 않음 → 상태 예열 중 (`btn_power`=1, `boiler_temp_dc`=1, `unit_at_home`=0, `unit_at_press`=0, `heater_on`=1, `pre(machine_state)`=1, `pre(move_ms)`=9900, `pre(rinse)`=NoRinse, `pre(coffee_made)`=0) | `machine_state`=1 | 확인 필요 |
| power-S30 | 전원 버튼 안 눌림, 보일러 0.0℃, 압착 위치 스위치 0, 직전 주기에 상태 예열 중, 직전 주기에 모터 구동 0.1초 → 상태 꺼짐 (`btn_power`=0, `boiler_temp_dc`=0, `unit_at_press`=0, `pre(machine_state)`=1, `pre(move_ms)`=100) | `machine_state`=0 | 확인 필요 |
| power-S31 | 전원 버튼 안 눌림, 보일러 0.1℃, 원위치 스위치 0, 직전 주기에 상태 예열 중, 직전 주기에 유닛 모터 원위치 방향, 직전 주기에 모터 구동 9.9초 → 상태 꺼짐 (`btn_power`=0, `boiler_temp_dc`=1, `unit_at_home`=0, `pre(machine_state)`=1, `pre(unit_motor)`=2, `pre(move_ms)`=9900) | `machine_state`=0 | 확인 필요 |
| power-S32 | 히터 켜짐, 직전 주기에 상태 예열 중, 직전 주기에 유닛 모터 원위치 방향, 직전 주기에 모터 구동 9.9초, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 상태 예열 중 (`heater_on`=1, `pre(machine_state)`=1, `pre(unit_motor)`=2, `pre(move_ms)`=9900, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `machine_state`=1 | 확인 필요 |
| power-S33 | 전원 버튼 안 눌림, 보일러 0.1℃, 원위치 스위치 1, 압착 위치 스위치 1, 직전 주기에 상태 예열 중 → 상태 꺼짐 (`btn_power`=0, `boiler_temp_dc`=1, `unit_at_home`=1, `unit_at_press`=1, `pre(machine_state)`=1) | `machine_state`=0 | 확인 필요 |
| power-S34 | 에스프레소 버튼 안 눌림, 보일러 88.0℃, 압착 위치 스위치 0, 히터 꺼짐, 직전 주기에 상태 준비, 직전 주기에 모터 구동 0.1초 → 상태 꺼짐 (`btn_espresso`=0, `boiler_temp_dc`=880, `unit_at_press`=0, `heater_on`=0, `pre(machine_state)`=2, `pre(move_ms)`=100) | `machine_state`=0 | 확인 필요 |
| power-S36 | 전원 버튼 안 눌림, 에스프레소 버튼 안 눌림, 보일러 110.0℃, 압착 위치 스위치 0, 직전 주기에 상태 준비, 직전 주기에 모터 구동 0.1초 → 상태 꺼짐 (`btn_power`=0, `btn_espresso`=0, `boiler_temp_dc`=1100, `unit_at_press`=0, `pre(machine_state)`=2, `pre(move_ms)`=100) | `machine_state`=0 | 확인 필요 |
| power-S37 | 전원 버튼 안 눌림, 에스프레소 버튼 안 눌림, 보일러 109.9℃, 원위치 스위치 0, 직전 주기에 상태 준비, 직전 주기에 유닛 모터 원위치 방향, 직전 주기에 모터 구동 9.9초 → 상태 꺼짐 (`btn_power`=0, `btn_espresso`=0, `boiler_temp_dc`=1099, `unit_at_home`=0, `pre(machine_state)`=2, `pre(unit_motor)`=2, `pre(move_ms)`=9900) | `machine_state`=0 | 확인 필요 |
| power-S39 | 전원 버튼 안 눌림, 에스프레소 버튼 안 눌림, 보일러 92.9℃, 원위치 스위치 1, 압착 위치 스위치 1, 직전 주기에 상태 준비 → 상태 꺼짐 (`btn_power`=0, `btn_espresso`=0, `boiler_temp_dc`=929, `unit_at_home`=1, `unit_at_press`=1, `pre(machine_state)`=2) | `machine_state`=0 | 확인 필요 |
| power-S13 | 전원 버튼 눌림, 보일러 95.0℃, 원위치 스위치 0, 압착 위치 스위치 0, 직전 주기에 상태 꺼짐, 직전 주기에 모터 구동 시간 9.9초, 직전 주기에 기억하는 전원 버튼 값 안 눌림, 직전 주기에 온수/스팀 상태가 된 지 299.901초 → 상태 준비, 온수/스팀 상태 없음, 온수/스팀 상태가 된 지 300초 (`btn_power`=1, `boiler_temp_dc`=950, `unit_at_home`=0, `unit_at_press`=0, `pre(machine_state)`=0, `pre(move_ms)`=9900, `pre(power_seen)`=0, `pre(service_ms)`=299901) | `machine_state`=2, `service_state`=0, `service_ms`=300000 | 확인 필요 |
| power-S14 | 전원 버튼 눌림, 보일러 95.1℃, 압착 위치 스위치 1, 온수 밸브 열림, 직전 주기에 기억하는 전원 버튼 값 안 눌림 (남은 아메리카노 온수 없음) → 상태 동작 중, 히터 꺼짐, 온수/스팀 상태 식히는 중 (`btn_power`=1, `boiler_temp_dc`=951, `unit_at_press`=1, `valve_hot_water`=1, `pre(power_seen)`=0, `pre(pour)`=NoPour) | `machine_state`=3, `heater_on`=0, `service_state`=5 | 확인 필요 |
| power-S25 | 전원 버튼 눌림, 보일러 95.0℃, 원위치 스위치 0, 압착 위치 스위치 1, 직전 주기에 상태 꺼짐, 직전 주기에 기억하는 전원 버튼 값 안 눌림 → 상태 준비 (`btn_power`=1, `boiler_temp_dc`=950, `unit_at_home`=0, `unit_at_press`=1, `pre(machine_state)`=0, `pre(power_seen)`=0) | `machine_state`=2 | 확인 필요 |
| power-S28 | 전원 버튼 눌림, 보일러 95.0℃, 원위치 스위치 1, 압착 위치 스위치 1, 직전 주기에 상태 꺼짐, 직전 주기에 기억하는 전원 버튼 값 안 눌림 → 상태 꺼짐 (`btn_power`=1, `boiler_temp_dc`=950, `unit_at_home`=1, `unit_at_press`=1, `pre(machine_state)`=0, `pre(power_seen)`=0) | `machine_state`=0 | 확인 필요 |
| power-S35 | 전원 버튼 눌림, 보일러 95.0℃, 원위치 스위치 1, 압착 위치 스위치 0, 직전 주기에 상태 꺼짐, 직전 주기에 기억하는 전원 버튼 값 안 눌림 → 상태 준비 (`btn_power`=1, `boiler_temp_dc`=950, `unit_at_home`=1, `unit_at_press`=0, `pre(machine_state)`=0, `pre(power_seen)`=0) | `machine_state`=2 | 확인 필요 |
| power-S38 | 에스프레소 버튼 안 눌림, 보일러 87.9℃, 압착 위치 스위치 0, 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 히터 꺼짐, 직전 주기에 상태 준비, 직전 주기에 모터 구동 시간 0.1초 → 상태 꺼짐 (`btn_espresso`=0, `boiler_temp_dc`=879, `unit_at_press`=0, `btn_hot_water`=0, `btn_steam`=0, `heater_on`=0, `pre(machine_state)`=2, `pre(move_ms)`=100) | `machine_state`=0 | 확인 필요 |
| power-S40 | 보일러 87.9℃, 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 커피 단계 원위치 대기, 직전 주기에 상태 준비 → 상태 동작 중 (`boiler_temp_dc`=879, `btn_hot_water`=0, `btn_steam`=0, `phase`=WaitHome, `pre(machine_state)`=2) | `machine_state`=3 | 확인 필요 |
| power-S41 | 전원 버튼 안 눌림, 에스프레소 버튼 안 눌림, 보일러 0.1℃, 원위치 스위치 0, 압착 위치 스위치 1, 스팀 버튼 눌림, 온수 밸브 닫힘, 직전 주기에 상태 준비, 직전 주기에 유닛 모터 원위치 방향, 직전 주기에 모터 구동 시간 9.899초, 직전 주기에 기억하는 전원 버튼 값 안 눌림, 직전 주기에 기억하는 에스프레소 버튼 값 안 눌림, 직전 주기에 기억하는 온수 버튼 값 안 눌림, 직전 주기에 기억하는 스팀 버튼 값 안 눌림 (아메리카노 버튼 안 눌림) → 상태 동작 중, 히터 켜짐, 온수/스팀 상태 스팀 데우는 중 (`btn_power`=0, `btn_espresso`=0, `boiler_temp_dc`=1, `unit_at_home`=0, `unit_at_press`=1, `btn_steam`=1, `valve_hot_water`=0, `pre(machine_state)`=2, `pre(unit_motor)`=2, `pre(move_ms)`=9899, `pre(power_seen)`=0, `pre(espresso_seen)`=0, `pre(hot_water_seen)`=0, `pre(steam_seen)`=0, `btn_americano`=0) | `machine_state`=3, `heater_on`=1, `service_state`=2 | 확인 필요 |
| power-S42 | 전원 버튼 안 눌림, 에스프레소 버튼 안 눌림, 보일러 0.0℃, 압착 위치 스위치 0, 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 직전 주기에 상태 준비, 직전 주기에 모터 구동 시간 0.1초 → 상태 꺼짐 (`btn_power`=0, `btn_espresso`=0, `boiler_temp_dc`=0, `unit_at_press`=0, `btn_hot_water`=0, `btn_steam`=0, `pre(machine_state)`=2, `pre(move_ms)`=100) | `machine_state`=0 | 확인 필요 |
| power-S43 | 전원 버튼 안 눌림, 에스프레소 버튼 안 눌림, 보일러 0.1℃, 압착 위치 스위치 0, 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 히터 꺼짐, 직전 주기에 상태 준비, 직전 주기에 모터 구동 시간 9.9초 → 상태 꺼짐 (`btn_power`=0, `btn_espresso`=0, `boiler_temp_dc`=1, `unit_at_press`=0, `btn_hot_water`=0, `btn_steam`=0, `heater_on`=0, `pre(machine_state)`=2, `pre(move_ms)`=9900) | `machine_state`=0 | 확인 필요 |
| power-S44 | 에스프레소 버튼 안 눌림, 보일러 0.1℃, 히터 켜짐, 온수/스팀 상태 없음, 직전 주기에 상태 준비, 직전 주기에 유닛 모터 원위치 방향, 직전 주기에 모터 구동 시간 9.9초 (아메리카노 버튼 안 눌림), 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 상태 예열 중 (`btn_espresso`=0, `boiler_temp_dc`=1, `heater_on`=1, `service_state`=0, `pre(machine_state)`=2, `pre(unit_motor)`=2, `pre(move_ms)`=9900, `btn_americano`=0, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `machine_state`=1 | 확인 필요 |
| power-S45 | 전원 버튼 안 눌림, 에스프레소 버튼 안 눌림, 보일러 0.2℃, 원위치 스위치 1, 압착 위치 스위치 1, 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 직전 주기에 상태 준비 → 상태 꺼짐 (`btn_power`=0, `btn_espresso`=0, `boiler_temp_dc`=2, `unit_at_home`=1, `unit_at_press`=1, `btn_hot_water`=0, `btn_steam`=0, `pre(machine_state)`=2) | `machine_state`=0 | 확인 필요 |
| power-S46 | 전원 버튼 안 눌림, 에스프레소 버튼 안 눌림, 보일러 88.0℃, 원위치 스위치 0, 압착 위치 스위치 1, 온수/스팀 상태 없음, 직전 주기에 상태 준비, 직전 주기에 유닛 모터 원위치 방향, 직전 주기에 모터 구동 시간 9.899초, 직전 주기에 기억하는 전원 버튼 값 안 눌림, 직전 주기에 기억하는 에스프레소 버튼 값 안 눌림, 직전 주기에 기억하는 온수 버튼 값 안 눌림, 직전 주기에 기억하는 스팀 버튼 값 안 눌림 (아메리카노 버튼 안 눌림), 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초 → 상태 준비 (`btn_power`=0, `btn_espresso`=0, `boiler_temp_dc`=880, `unit_at_home`=0, `unit_at_press`=1, `service_state`=0, `pre(machine_state)`=2, `pre(unit_motor)`=2, `pre(move_ms)`=9899, `pre(power_seen)`=0, `pre(espresso_seen)`=0, `pre(hot_water_seen)`=0, `pre(steam_seen)`=0, `btn_americano`=0, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0) | `machine_state`=2 | 확인 필요 |
| power-S47 | 전원 버튼 눌림, 에스프레소 버튼 안 눌림, 보일러 92.0℃, 원위치 스위치 0, 압착 위치 스위치 0, 온수 버튼 안 눌림, 온수/스팀 상태가 된 지 299.999초, 직전 주기에 히터 꺼짐, 직전 주기에 온수/스팀 상태 스팀 데우는 중, 직전 주기에 모터 구동 시간 9.9초, 직전 주기에 기억하는 스팀 버튼 값 안 눌림 → 상태 동작 중, 히터 켜짐, 온수/스팀 상태 스팀 데우는 중 (`btn_power`=1, `btn_espresso`=0, `boiler_temp_dc`=920, `unit_at_home`=0, `unit_at_press`=0, `btn_hot_water`=0, `service_ms`=299999, `pre(heater_on)`=0, `pre(service_state)`=2, `pre(move_ms)`=9900, `pre(steam_seen)`=0) | `machine_state`=3, `heater_on`=1, `service_state`=2 | 확인 필요 |
| power-S48 | 보일러 92.0℃, 원위치 스위치 0, 스팀 버튼 눌림, 온수 밸브 열림, 직전 주기에 히터 꺼짐, 직전 주기에 온수/스팀 상태 없음, 직전 주기에 모터 구동 시간 9.9초, 직전 주기에 기억하는 스팀 버튼 값 안 눌림 (남은 아메리카노 온수 없음) → 상태 동작 중, 히터 꺼짐, 온수/스팀 상태 온수 나오는 중 (`boiler_temp_dc`=920, `unit_at_home`=0, `btn_steam`=1, `valve_hot_water`=1, `pre(heater_on)`=0, `pre(service_state)`=0, `pre(move_ms)`=9900, `pre(steam_seen)`=0, `pre(pour)`=NoPour) | `machine_state`=3, `heater_on`=0, `service_state`=1 | 확인 필요 |
| power-S49 | 전원 버튼 눌림, 에스프레소 버튼 안 눌림, 보일러 92.0℃, 압착 위치 스위치 0, 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 직전 주기에 상태 준비, 직전 주기에 모터 구동 시간 0.1초, 직전 주기에 기억하는 전원 버튼 값 안 눌림, 직전 주기에 헹굼과 관계없음, 켠 뒤로 커피를 뽑지 않음 → 상태 꺼짐 (`btn_power`=1, `btn_espresso`=0, `boiler_temp_dc`=920, `unit_at_press`=0, `btn_hot_water`=0, `btn_steam`=0, `pre(machine_state)`=2, `pre(move_ms)`=100, `pre(power_seen)`=0, `pre(rinse)`=NoRinse, `pre(coffee_made)`=0) | `machine_state`=0 | 확인 필요 |
| power-S50 | 전원 버튼 눌림, 에스프레소 버튼 눌림, 보일러 109.9℃, 원위치 스위치 0, 압착 위치 스위치 0, 온수 버튼 눌림, 스팀 버튼 눌림, 직전 주기에 상태 준비, 직전 주기에 유닛 모터 정지, 직전 주기에 모터 구동 시간 9.9초, 직전 주기에 기억하는 전원 버튼 값 눌림, 직전 주기에 기억하는 에스프레소 버튼 값 눌림, 직전 주기에 기억하는 온수 버튼 값 눌림, 직전 주기에 기억하는 스팀 버튼 값 눌림 (아메리카노 버튼 안 눌림), 직전 주기에 헹굼과 관계없음, 켠 뒤로 커피를 뽑지 않음, 쓰지 않은 시간은 0초 → 상태 준비 (`btn_power`=1, `btn_espresso`=1, `boiler_temp_dc`=1099, `unit_at_home`=0, `unit_at_press`=0, `btn_hot_water`=1, `btn_steam`=1, `pre(machine_state)`=2, `pre(unit_motor)`=0, `pre(move_ms)`=9900, `pre(power_seen)`=1, `pre(espresso_seen)`=1, `pre(hot_water_seen)`=1, `pre(steam_seen)`=1, `btn_americano`=0, `pre(rinse)`=NoRinse, `pre(coffee_made)`=0, `pre(idle_ms)`=0) | `machine_state`=2 | 확인 필요 |
| power-S51 | 전원 버튼 안 눌림, 에스프레소 버튼 눌림, 보일러 91.9℃, 압착 위치 스위치 0, 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 직전 주기에 상태 준비, 직전 주기에 모터 구동 시간 0.1초, 직전 주기에 기억하는 에스프레소 버튼 값 안 눌림 (물통, 물받이, 찌꺼기통 정상) → 상태 동작 중 (`btn_power`=0, `btn_espresso`=1, `boiler_temp_dc`=919, `unit_at_press`=0, `btn_hot_water`=0, `btn_steam`=0, `pre(machine_state)`=2, `pre(move_ms)`=100, `pre(espresso_seen)`=0, `tank_present`=1, `tank_level_ml`=1000, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `pre(grounds_count)`=0, `pre(grounds_out_ms)`=0) | `machine_state`=3 | 확인 필요 |
| power-S52 | 전원 버튼 눌림, 에스프레소 버튼 눌림, 보일러 109.9℃, 원위치 스위치 0, 압착 위치 스위치 0, 온수 버튼 눌림, 히터 켜짐, 직전 주기에 온수/스팀 상태 없음, 직전 주기에 모터 구동 시간 9.9초 → 상태 동작 중, 온수/스팀 상태 스팀 데우는 중 (`btn_power`=1, `btn_espresso`=1, `boiler_temp_dc`=1099, `unit_at_home`=0, `unit_at_press`=0, `btn_hot_water`=1, `heater_on`=1, `pre(service_state)`=0, `pre(move_ms)`=9900) | `machine_state`=3, `service_state`=2 | 확인 필요 |
| power-S53 | 전원 버튼 안 눌림, 에스프레소 버튼 안 눌림, 보일러 110.0℃, 압착 위치 스위치 0, 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 직전 주기에 상태 준비, 직전 주기에 모터 구동 시간 0.1초 → 상태 꺼짐 (`btn_power`=0, `btn_espresso`=0, `boiler_temp_dc`=1100, `unit_at_press`=0, `btn_hot_water`=0, `btn_steam`=0, `pre(machine_state)`=2, `pre(move_ms)`=100) | `machine_state`=0 | 확인 필요 |
| power-S54 | 전원 버튼 안 눌림, 에스프레소 버튼 안 눌림, 보일러 109.9℃, 원위치 스위치 0, 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 직전 주기에 상태 준비, 직전 주기에 유닛 모터 원위치 방향, 직전 주기에 모터 구동 시간 9.9초 → 상태 꺼짐 (`btn_power`=0, `btn_espresso`=0, `boiler_temp_dc`=1099, `unit_at_home`=0, `btn_hot_water`=0, `btn_steam`=0, `pre(machine_state)`=2, `pre(unit_motor)`=2, `pre(move_ms)`=9900) | `machine_state`=0 | 확인 필요 |
| power-S55 | 에스프레소 버튼 안 눌림, 보일러 91.9℃, 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 히터 켜짐, 직전 주기에 상태 준비, 직전 주기에 유닛 모터 원위치 방향, 직전 주기에 모터 구동 시간 9.9초 (아메리카노 버튼 안 눌림), 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 상태 준비 (`btn_espresso`=0, `boiler_temp_dc`=919, `btn_hot_water`=0, `btn_steam`=0, `heater_on`=1, `pre(machine_state)`=2, `pre(unit_motor)`=2, `pre(move_ms)`=9900, `btn_americano`=0, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `machine_state`=2 | 확인 필요 |
| power-S56 | 전원 버튼 안 눌림, 에스프레소 버튼 안 눌림, 보일러 91.9℃, 원위치 스위치 1, 압착 위치 스위치 1, 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 직전 주기에 상태 준비 → 상태 꺼짐 (`btn_power`=0, `btn_espresso`=0, `boiler_temp_dc`=919, `unit_at_home`=1, `unit_at_press`=1, `btn_hot_water`=0, `btn_steam`=0, `pre(machine_state)`=2) | `machine_state`=0 | 확인 필요 |
| power-S57 | 전원 버튼 눌림, 보일러 92.9℃, 압착 위치 스위치 0, 직전 주기에 상태 꺼짐, 직전 주기에 기억하는 전원 버튼 값 안 눌림, 직전 주기에 온수/스팀 상태가 된 지 299.901초 → 상태 예열 중 (`btn_power`=1, `boiler_temp_dc`=929, `unit_at_press`=0, `pre(machine_state)`=0, `pre(power_seen)`=0, `pre(service_ms)`=299901) | `machine_state`=1 | 확인 필요 |
| power-S58 | 전원 버튼 안 눌림, 보일러 93.0℃, 압착 위치 스위치 0, 직전 주기에 상태 예열 중, 직전 주기에 모터 구동 시간 0.1초, 직전 주기에 온수/스팀 상태가 된 지 299.901초, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초 → 상태 준비 (`btn_power`=0, `boiler_temp_dc`=930, `unit_at_press`=0, `pre(machine_state)`=1, `pre(move_ms)`=100, `pre(service_ms)`=299901, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0) | `machine_state`=2 | 확인 필요 |
| power-S59 | 히터 켜짐, 직전 주기에 상태 예열 중, 직전 주기에 온수/스팀 상태가 된 지 299.901초, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 상태 예열 중 (`heater_on`=1, `pre(machine_state)`=1, `pre(service_ms)`=299901, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `machine_state`=1 | 확인 필요 |
| power-S60 | 전원 버튼 안 눌림, 에스프레소 버튼 안 눌림, 보일러 91.9℃, 압착 위치 스위치 0, 온수/스팀 상태 없음, 직전 주기에 상태 준비, 직전 주기에 모터 구동 시간 0.1초, 직전 주기에 온수/스팀 상태가 된 지 299.901초 (아메리카노 버튼 안 눌림), 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초 → 상태 준비 (`btn_power`=0, `btn_espresso`=0, `boiler_temp_dc`=919, `unit_at_press`=0, `service_state`=0, `pre(machine_state)`=2, `pre(move_ms)`=100, `pre(service_ms)`=299901, `btn_americano`=0, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0) | `machine_state`=2 | 확인 필요 |
| power-S61 | 에스프레소 버튼 안 눌림, 보일러 88.1℃, 물통 끼워짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참 아님, 찌꺼기통 끼워짐, 히터 켜짐, 온수/스팀 상태 없음, 직전 주기에 상태 준비, 직전 주기에 찌꺼기통 비우기 표시 꺼짐, 직전 주기에 기억하는 에스프레소 버튼 값 안 눌림, 직전 주기에 기억하는 온수 버튼 값 안 눌림, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 상태 준비 (`btn_espresso`=0, `boiler_temp_dc`=881, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `heater_on`=1, `service_state`=0, `pre(machine_state)`=2, `pre(need_grounds)`=0, `pre(espresso_seen)`=0, `pre(hot_water_seen)`=0, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `machine_state`=2 | 확인 필요 |
| power-S62 | 에스프레소 버튼 눌림, 보일러 88.1℃, 온수 버튼 눌림, 스팀 버튼 안 눌림, 물통 끼워짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참 아님, 찌꺼기통 끼워짐, 히터 켜짐, 직전 주기에 상태 준비, 직전 주기에 찌꺼기통 비우기 표시 꺼짐, 직전 주기에 기억하는 에스프레소 버튼 값 눌림, 직전 주기에 기억하는 온수 버튼 값 눌림, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 상태 준비 (`btn_espresso`=1, `boiler_temp_dc`=881, `btn_hot_water`=1, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `heater_on`=1, `pre(machine_state)`=2, `pre(need_grounds)`=0, `pre(espresso_seen)`=1, `pre(hot_water_seen)`=1, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `machine_state`=2 | 확인 필요 |
| power-S64 | 에스프레소 버튼 눌림, 보일러 88.1℃, 온수 버튼 눌림, 물통 끼워짐, 남은 물 99mL, 물받이 끼워짐, 물받이 가득 참 아님, 히터 켜짐, 온수/스팀 상태가 된 지 0.2초, 직전 주기에 상태 준비, 직전 주기에 기억하는 에스프레소 버튼 값 눌림, 직전 주기에 기억하는 온수 버튼 값 안 눌림, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 상태 준비, 온수/스팀 상태 없음, 단계 만들지 않음 (`btn_espresso`=1, `boiler_temp_dc`=881, `btn_hot_water`=1, `tank_present`=1, `tank_level_ml`=99, `tray_present`=1, `tray_full`=0, `heater_on`=1, `service_ms`=200, `pre(machine_state)`=2, `pre(espresso_seen)`=1, `pre(hot_water_seen)`=0, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `machine_state`=2, `service_state`=0, `phase`=Idle | 확인 필요 |
| power-S65 | 보일러 88.1℃, 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 남은 물 100mL, 단계 원위치 대기, 쌓인 잔 수 9, 직전 주기에 상태 준비 → 상태 동작 중 (`boiler_temp_dc`=881, `btn_hot_water`=0, `btn_steam`=0, `tank_level_ml`=100, `phase`=WaitHome, `grounds_count`=9, `pre(machine_state)`=2) | `machine_state`=3 | 확인 필요 |
| power-S66 | 보일러 88.1℃, 온수 버튼 눌림, 물통 끼워짐, 남은 물 100mL, 물받이 가득 참 아님, 찌꺼기통 빠짐, 히터 켜짐, 온수/스팀 상태가 된 지 0.2초, 직전 주기에 상태 준비, 직전 주기에 기억하는 온수 버튼 값 안 눌림, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 상태 준비, 온수/스팀 상태 없음 (`boiler_temp_dc`=881, `btn_hot_water`=1, `tank_present`=1, `tank_level_ml`=100, `tray_full`=0, `grounds_present`=0, `heater_on`=1, `service_ms`=200, `pre(machine_state)`=2, `pre(hot_water_seen)`=0, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `machine_state`=2, `service_state`=0 | 확인 필요 |
| power-S67 | 전원 버튼 안 눌림, 보일러 92.0℃, 원위치 스위치 0, 온수 버튼 눌림, 물통 끼워짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참 맞음, 찌꺼기통 빠짐, 히터 꺼짐, 직전 주기에 상태 준비, 직전 주기에 유닛 모터 정지, 직전 주기에 기억하는 온수 버튼 값 안 눌림, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초 → 상태 준비, 온수/스팀 상태 없음 (`btn_power`=0, `boiler_temp_dc`=920, `unit_at_home`=0, `btn_hot_water`=1, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=1, `grounds_present`=0, `heater_on`=0, `pre(machine_state)`=2, `pre(unit_motor)`=0, `pre(hot_water_seen)`=0, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0) | `machine_state`=2, `service_state`=0 | 확인 필요 |
| power-S68 | 전원 버튼 안 눌림, 에스프레소 버튼 눌림, 보일러 92.0℃, 원위치 스위치 0, 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 물통 끼워짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참 아님, 찌꺼기통 빠짐, 직전 주기에 상태 준비, 직전 주기에 유닛 모터 정지, 직전 주기에 찌꺼기통 비우기 표시 꺼짐, 직전 주기에 기억하는 에스프레소 버튼 값 안 눌림, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초 → 상태 준비 (`btn_power`=0, `btn_espresso`=1, `boiler_temp_dc`=920, `unit_at_home`=0, `btn_hot_water`=0, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `grounds_present`=0, `pre(machine_state)`=2, `pre(unit_motor)`=0, `pre(need_grounds)`=0, `pre(espresso_seen)`=0, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0) | `machine_state`=2 | 확인 필요 |
| power-S69 | 에스프레소 버튼 눌림, 보일러 92.0℃, 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 찌꺼기통 끼워짐, 물 보충 표시 꺼짐, 물받이 표시 꺼짐, 찌꺼기통 비우기 표시 켜짐, 직전 주기에 상태 준비, 직전 주기에 기억하는 에스프레소 버튼 값 안 눌림, 직전 주기에 찌꺼기통이 빠져 있던 시간 4.999초, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 상태 준비 (`btn_espresso`=1, `boiler_temp_dc`=920, `btn_hot_water`=0, `btn_steam`=0, `grounds_present`=1, `need_water`=0, `need_tray`=0, `need_grounds`=1, `pre(machine_state)`=2, `pre(espresso_seen)`=0, `pre(grounds_out_ms)`=4999, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `machine_state`=2 | 확인 필요 |
| power-S70 | 보일러 92.0℃, 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 단계 원위치 대기, 직전 주기에 쌓인 잔 수 10 → 상태 동작 중 (`boiler_temp_dc`=920, `btn_hot_water`=0, `btn_steam`=0, `phase`=WaitHome, `pre(grounds_count)`=10) | `machine_state`=3 | 확인 필요 |
| power-S1001 | 전원 버튼 눌림, 보일러 109.9℃, 압착 위치 스위치 0, 스팀 버튼 안 눌림, 물통 빠짐, 직전에 기기 준비, 직전에 모터 구동 0.1초, 직전에 기억하는 전원 버튼 값 안 눌림, 직전 주기에 헹굼과 관계없음, 켠 뒤로 커피를 뽑지 않음 → 기기 꺼짐 (`btn_power`=1, `boiler_temp_dc`=1099, `unit_at_press`=0, `btn_steam`=0, `tank_present`=0, `pre(machine_state)`=2, `pre(move_ms)`=100, `pre(power_seen)`=0, `pre(rinse)`=NoRinse, `pre(coffee_made)`=0) | `machine_state`=0 | 확인 필요 |
| power-S1002 | 온수 버튼 눌림, 물통 빠짐, 남은 물 100mL, 찌꺼기통 빠짐, 히터 꺼짐, 유닛 모터 원위치 방향, 물받이 표시 꺼짐, 직전에 기기 준비, 직전에 기억하는 온수 버튼 값 안 눌림, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 기기 준비, 온수/스팀 상태 없음 (`btn_hot_water`=1, `tank_present`=0, `tank_level_ml`=100, `grounds_present`=0, `heater_on`=0, `unit_motor`=2, `need_tray`=0, `pre(machine_state)`=2, `pre(hot_water_seen)`=0, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `machine_state`=2, `service_state`=0 | 확인 필요 |
| power-S1003 | 에스프레소 버튼 안 눌림, 보일러 92.9℃, 물통 끼워짐, 남은 물 160mL, 찌꺼기통 끼워짐, 아메리카노 버튼 안 눌림, 2잔 스위치 꺼짐, 온수/스팀 상태 없음, 물 보충 표시 켜짐, 물받이 표시 꺼짐, 직전에 기기 준비, 직전에 기억하는 아메리카노 버튼 값 안 눌림, 직전에 쌓인 잔 수 5, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 기기 준비 (`btn_espresso`=0, `boiler_temp_dc`=929, `tank_present`=1, `tank_level_ml`=160, `grounds_present`=1, `btn_americano`=0, `two_cup_sw`=0, `service_state`=0, `need_water`=1, `need_tray`=0, `pre(machine_state)`=2, `pre(americano_seen)`=0, `pre(grounds_count)`=5, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `machine_state`=2 | 확인 필요 |
| power-S1004 | 에스프레소 버튼 안 눌림, 보일러 92.9℃, 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 남은 물 160mL, 단계 원위치 대기, 직전에 단계 만들지 않음 → 기기 동작 중 (`btn_espresso`=0, `boiler_temp_dc`=929, `btn_hot_water`=0, `btn_steam`=0, `tank_level_ml`=160, `phase`=WaitHome, `pre(phase)`=Idle) | `machine_state`=3 | 확인 필요 |
| power-S1005 | 전원 버튼 안 눌림, 에스프레소 버튼 안 눌림, 보일러 92.9℃, 압착 위치 스위치 0, 물통 끼워짐, 남은 물 161mL, 찌꺼기통 끼워짐, 아메리카노 버튼 눌림, 2잔 스위치 꺼짐, 온수/스팀 상태 없음, 물받이 표시 꺼짐, 직전에 기기 준비, 직전에 모터 구동 0.1초, 직전에 기억하는 아메리카노 버튼 값 눌림, 직전에 쌓인 잔 수 5, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초 → 기기 준비 (`btn_power`=0, `btn_espresso`=0, `boiler_temp_dc`=929, `unit_at_press`=0, `tank_present`=1, `tank_level_ml`=161, `grounds_present`=1, `btn_americano`=1, `two_cup_sw`=0, `service_state`=0, `need_tray`=0, `pre(machine_state)`=2, `pre(move_ms)`=100, `pre(americano_seen)`=1, `pre(grounds_count)`=5, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0) | `machine_state`=2 | 확인 필요 |
| power-S1006 | 에스프레소 버튼 안 눌림, 보일러 92.9℃, 물통 끼워짐, 남은 물 100mL, 찌꺼기통 끼워짐, 아메리카노 버튼 눌림, 유닛 모터 원위치 방향, 온수/스팀 상태 없음, 물받이 표시 꺼짐, 직전에 기기 준비, 직전에 기억하는 아메리카노 버튼 값 안 눌림, 직전에 쌓인 잔 수 5, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 기기 준비 (`btn_espresso`=0, `boiler_temp_dc`=929, `tank_present`=1, `tank_level_ml`=100, `grounds_present`=1, `btn_americano`=1, `unit_motor`=2, `service_state`=0, `need_tray`=0, `pre(machine_state)`=2, `pre(americano_seen)`=0, `pre(grounds_count)`=5, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `machine_state`=2 | 확인 필요 |
| power-S1007 | 보일러 92.9℃, 남은 물 159mL, 찌꺼기통 끼워짐, 2잔 스위치 꺼짐, 온수/스팀 상태 없음, 물받이 표시 꺼짐, 물 모자람 표시 남은 시간 5초, 직전에 쌓인 잔 수 5 → 기기 준비 (`boiler_temp_dc`=929, `tank_level_ml`=159, `grounds_present`=1, `two_cup_sw`=0, `service_state`=0, `need_tray`=0, `notice_ms`=5000, `pre(grounds_count)`=5) | `machine_state`=2 | 확인 필요 |
| power-S1008 | 전원 버튼 안 눌림, 보일러 110.0℃, 압착 위치 스위치 0, 스팀 버튼 안 눌림, 물통 빠짐, 직전에 기기 준비, 직전에 모터 구동 0.1초 → 기기 꺼짐 (`btn_power`=0, `boiler_temp_dc`=1100, `unit_at_press`=0, `btn_steam`=0, `tank_present`=0, `pre(machine_state)`=2, `pre(move_ms)`=100) | `machine_state`=0 | 확인 필요 |
| power-S1009 | 전원 버튼 안 눌림, 보일러 109.9℃, 원위치 스위치 0, 스팀 버튼 안 눌림, 물통 빠짐, 직전에 기기 준비, 직전에 유닛 모터 원위치 방향, 직전에 모터 구동 9.9초 → 기기 꺼짐 (`btn_power`=0, `boiler_temp_dc`=1099, `unit_at_home`=0, `btn_steam`=0, `tank_present`=0, `pre(machine_state)`=2, `pre(unit_motor)`=2, `pre(move_ms)`=9900) | `machine_state`=0 | 확인 필요 |
| power-S1010 | 전원 버튼 안 눌림, 보일러 109.9℃, 원위치 스위치 1, 압착 위치 스위치 1, 스팀 버튼 안 눌림, 물통 빠짐, 직전에 기기 준비 → 기기 꺼짐 (`btn_power`=0, `boiler_temp_dc`=1099, `unit_at_home`=1, `unit_at_press`=1, `btn_steam`=0, `tank_present`=0, `pre(machine_state)`=2) | `machine_state`=0 | 확인 필요 |
| power-S1011 | 전원 버튼 눌림, 보일러 0.6℃, 압착 위치 스위치 0, 스팀 버튼 안 눌림, 물통 끼워짐, 남은 물 100mL, 물받이 빠짐, 아메리카노 버튼 눌림, 직전에 기기 준비, 직전에 모터 구동 0.1초, 직전에 기억하는 전원 버튼 값 안 눌림, 직전에 기억하는 아메리카노 버튼 값 안 눌림, 직전 주기에 헹굼과 관계없음, 켠 뒤로 커피를 뽑지 않음 → 기기 꺼짐, 물 모자람 표시 남은 시간 0초 (`btn_power`=1, `boiler_temp_dc`=6, `unit_at_press`=0, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=0, `btn_americano`=1, `pre(machine_state)`=2, `pre(move_ms)`=100, `pre(power_seen)`=0, `pre(americano_seen)`=0, `pre(rinse)`=NoRinse, `pre(coffee_made)`=0) | `machine_state`=0, `notice_ms`=0 | 확인 필요 |
| power-S1012 | 전원 버튼 안 눌림, 보일러 0.0℃, 압착 위치 스위치 0, 스팀 버튼 안 눌림, 물통 끼워짐, 남은 물 100mL, 물받이 빠짐, 아메리카노 버튼 눌림, 직전에 기기 준비, 직전에 유닛 모터 정지, 직전에 기억하는 아메리카노 버튼 값 안 눌림 → 기기 꺼짐, 물 모자람 표시 남은 시간 0초 (`btn_power`=0, `boiler_temp_dc`=0, `unit_at_press`=0, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=0, `btn_americano`=1, `pre(machine_state)`=2, `pre(unit_motor)`=0, `pre(americano_seen)`=0) | `machine_state`=0, `notice_ms`=0 | 확인 필요 |
| power-S1013 | 전원 버튼 안 눌림, 보일러 0.1℃, 압착 위치 스위치 0, 스팀 버튼 안 눌림, 물통 끼워짐, 남은 물 100mL, 물받이 빠짐, 아메리카노 버튼 눌림, 히터 꺼짐, 직전에 기기 준비, 직전에 모터 구동 9.9초, 직전에 기억하는 아메리카노 버튼 값 안 눌림 → 기기 꺼짐, 물 모자람 표시 남은 시간 0초 (`btn_power`=0, `boiler_temp_dc`=1, `unit_at_press`=0, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=0, `btn_americano`=1, `heater_on`=0, `pre(machine_state)`=2, `pre(move_ms)`=9900, `pre(americano_seen)`=0) | `machine_state`=0, `notice_ms`=0 | 확인 필요 |
| power-S1014 | 전원 버튼 안 눌림, 보일러 0.2℃, 원위치 스위치 1, 압착 위치 스위치 1, 스팀 버튼 안 눌림, 물통 끼워짐, 남은 물 100mL, 물받이 빠짐, 아메리카노 버튼 눌림, 직전에 기기 준비, 직전에 기억하는 아메리카노 버튼 값 안 눌림 → 기기 꺼짐, 물 모자람 표시 남은 시간 0초 (`btn_power`=0, `boiler_temp_dc`=2, `unit_at_home`=1, `unit_at_press`=1, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=0, `btn_americano`=1, `pre(machine_state)`=2, `pre(americano_seen)`=0) | `machine_state`=0, `notice_ms`=0 | 확인 필요 |
| power-S1015 | 전원 버튼 안 눌림, 보일러 87.9℃, 압착 위치 스위치 0, 스팀 버튼 안 눌림, 물통 끼워짐, 남은 물 100mL, 물받이 빠짐, 아메리카노 버튼 눌림, 히터 꺼짐, 직전에 기기 동작 중, 직전에 온수/스팀 상태 없음, 직전에 기억하는 아메리카노 버튼 값 안 눌림, 직전에 찌꺼기통이 빠져 있던 시간 0.1초 → 기기 꺼짐, 물 모자람 표시 남은 시간 0초 (`btn_power`=0, `boiler_temp_dc`=879, `unit_at_press`=0, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=0, `btn_americano`=1, `heater_on`=0, `pre(machine_state)`=3, `pre(service_state)`=0, `pre(americano_seen)`=0, `pre(grounds_out_ms)`=100) | `machine_state`=0, `notice_ms`=0 | 확인 필요 |
| power-S1016 | 보일러 87.9℃, 압착 위치 스위치 0, 스팀 버튼 안 눌림, 물통 끼워짐, 남은 물 100mL, 물받이 빠짐, 아메리카노 버튼 눌림, 히터 꺼짐, 직전에 기기 준비, 직전에 모터 구동 0.1초, 직전에 기억하는 아메리카노 버튼 값 안 눌림 → 기기 꺼짐, 물 모자람 표시 남은 시간 0초 (`boiler_temp_dc`=879, `unit_at_press`=0, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=0, `btn_americano`=1, `heater_on`=0, `pre(machine_state)`=2, `pre(move_ms)`=100, `pre(americano_seen)`=0) | `machine_state`=0, `notice_ms`=0 | 확인 필요 |
| power-S1017 | 에스프레소 버튼 안 눌림, 보일러 87.9℃, 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 물통 끼워짐, 남은 물 161mL, 물받이 끼워짐, 물받이 가득 참 아님, 찌꺼기통 끼워짐, 아메리카노 버튼 안 눌림, 2잔 스위치 꺼짐, 물 모자람 표시 남은 시간 0.001초, 직전에 기기 준비, 직전에 기억하는 에스프레소 버튼 값 안 눌림, 직전에 기억하는 아메리카노 버튼 값 안 눌림, 직전에 쌓인 잔 수 5, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 기기 예열 중 (`btn_espresso`=0, `boiler_temp_dc`=879, `btn_hot_water`=0, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=161, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `btn_americano`=0, `two_cup_sw`=0, `notice_ms`=1, `pre(machine_state)`=2, `pre(espresso_seen)`=0, `pre(americano_seen)`=0, `pre(grounds_count)`=5, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `machine_state`=1 | 확인 필요 |
| power-S1018 | 에스프레소 버튼 안 눌림, 보일러 87.9℃, 물통 끼워짐, 남은 물 161mL, 아메리카노 버튼 눌림, 2잔 스위치 꺼짐, 히터 켜짐, 온수/스팀 상태 없음, 물받이 표시 꺼짐, 찌꺼기통이 빠져 있던 시간 0초, 직전에 기기 준비, 직전에 기억하는 아메리카노 버튼 값 눌림, 직전에 쌓인 잔 수 5, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 기기 예열 중 (`btn_espresso`=0, `boiler_temp_dc`=879, `tank_present`=1, `tank_level_ml`=161, `btn_americano`=1, `two_cup_sw`=0, `heater_on`=1, `service_state`=0, `need_tray`=0, `grounds_out_ms`=0, `pre(machine_state)`=2, `pre(americano_seen)`=1, `pre(grounds_count)`=5, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `machine_state`=1 | 확인 필요 |
| power-S1019 | 에스프레소 버튼 안 눌림, 보일러 0.1℃, 압착 위치 스위치 1, 물통 끼워짐, 남은 물 100mL, 아메리카노 버튼 눌림, 히터 켜짐, 온수/스팀 상태 없음, 물받이 표시 꺼짐, 찌꺼기통이 빠져 있던 시간 0초, 직전에 기기 준비, 직전에 유닛 모터 원위치 방향, 직전에 모터 구동 9.899초, 직전에 기억하는 전원 버튼 값 안 눌림, 직전에 기억하는 아메리카노 버튼 값 안 눌림, 직전에 온수/스팀 상태가 된 지 299.9초, 직전에 쌓인 잔 수 5, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 기기 예열 중, 물 모자람 표시 남은 시간 5초 (`btn_espresso`=0, `boiler_temp_dc`=1, `unit_at_press`=1, `tank_present`=1, `tank_level_ml`=100, `btn_americano`=1, `heater_on`=1, `service_state`=0, `need_tray`=0, `grounds_out_ms`=0, `pre(machine_state)`=2, `pre(unit_motor)`=2, `pre(move_ms)`=9899, `pre(power_seen)`=0, `pre(americano_seen)`=0, `pre(service_ms)`=299900, `pre(grounds_count)`=5, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `machine_state`=1, `notice_ms`=5000 | 확인 필요 |
| power-S1020 | 전원 버튼 눌림, 보일러 0.1℃, 원위치 스위치 0, 압착 위치 스위치 0, 물통 끼워짐, 남은 물 159mL, 아메리카노 버튼 눌림, 2잔 스위치 꺼짐, 히터 켜짐, 온수/스팀 상태 없음, 물받이 표시 꺼짐, 단계 만들지 않음, 찌꺼기통이 빠져 있던 시간 0초, 직전에 기기 준비, 직전에 모터 구동 9.901초, 직전에 기억하는 아메리카노 버튼 값 안 눌림, 직전에 쌓인 잔 수 5, 직전 주기에 헹굼과 관계없음, 켠 뒤로 커피를 뽑지 않음 → 기기 예열 중, 물 모자람 표시 남은 시간 5초 (`btn_power`=1, `boiler_temp_dc`=1, `unit_at_home`=0, `unit_at_press`=0, `tank_present`=1, `tank_level_ml`=159, `btn_americano`=1, `two_cup_sw`=0, `heater_on`=1, `service_state`=0, `need_tray`=0, `phase`=Idle, `grounds_out_ms`=0, `pre(machine_state)`=2, `pre(move_ms)`=9901, `pre(americano_seen)`=0, `pre(grounds_count)`=5, `pre(rinse)`=NoRinse, `pre(coffee_made)`=0) | `machine_state`=1, `notice_ms`=5000 | 확인 필요 |
| power-S1021 | 전원 버튼 안 눌림, 보일러 0.0℃, 압착 위치 스위치 0, 스팀 버튼 안 눌림, 물통 끼워짐, 남은 물 100mL, 물받이 빠짐, 아메리카노 버튼 눌림, 직전에 기기 준비, 직전에 모터 구동 0.1초, 직전에 기억하는 아메리카노 버튼 값 안 눌림 → 기기 꺼짐, 물 모자람 표시 남은 시간 0초 (`btn_power`=0, `boiler_temp_dc`=0, `unit_at_press`=0, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=0, `btn_americano`=1, `pre(machine_state)`=2, `pre(move_ms)`=100, `pre(americano_seen)`=0) | `machine_state`=0, `notice_ms`=0 | 확인 필요 |
| power-S1022 | 전원 버튼 안 눌림, 보일러 0.1℃, 압착 위치 스위치 0, 스팀 버튼 안 눌림, 물통 끼워짐, 남은 물 100mL, 물받이 빠짐, 아메리카노 버튼 눌림, 히터 꺼짐, 직전에 기기 준비, 직전에 모터 구동 9.9초, 직전에 기억하는 아메리카노 버튼 값 안 눌림 → 기기 꺼짐, 물 모자람 표시 남은 시간 0초 (`btn_power`=0, `boiler_temp_dc`=1, `unit_at_press`=0, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=0, `btn_americano`=1, `heater_on`=0, `pre(machine_state)`=2, `pre(move_ms)`=9900, `pre(americano_seen)`=0) | `machine_state`=0, `notice_ms`=0 | 확인 필요 |
| power-S1023 | 전원 버튼 안 눌림, 보일러 0.1℃, 원위치 스위치 1, 압착 위치 스위치 1, 스팀 버튼 안 눌림, 물통 끼워짐, 남은 물 100mL, 물받이 빠짐, 아메리카노 버튼 눌림, 직전에 기기 준비, 직전에 기억하는 아메리카노 버튼 값 안 눌림 → 기기 꺼짐, 물 모자람 표시 남은 시간 0초 (`btn_power`=0, `boiler_temp_dc`=1, `unit_at_home`=1, `unit_at_press`=1, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=0, `btn_americano`=1, `pre(machine_state)`=2, `pre(americano_seen)`=0) | `machine_state`=0, `notice_ms`=0 | 확인 필요 |
| power-S63 | 이번 주기에 전원 버튼 안 눌림, 보일러 93.0℃, 원위치 스위치 1, 물통 끼워짐, 물 100mL, 물받이 끼워짐, 물받이 가득 차지 않음, 물 보충 표시를 더 켜 둘 시간 0.001초, 직전 주기에 온수/스팀 상태 없음, 유닛에 든 원두 0초, 헹굼 단계는 관계없음, 켠 뒤로 준비가 된 적 없음, 쓰지 않은 시간 1799.9초 → 상태 준비, 온수/스팀 상태 없음, 헹굼 단계는 관계없음 (`btn_power`=0, `boiler_temp_dc`=930, `unit_at_home`=1, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `notice_ms`=1, `pre(service_state)`=0, `pre(bean_ms)`=0, `pre(rinse)`=NoRinse, `pre(ready_seen)`=0, `pre(idle_ms)`=1799900) | `machine_state`=2, `service_state`=0, `rinse`=NoRinse | 확인 필요 |
| power-S71 | 이번 주기에 보일러 93.0℃, 물통 빠짐, 물 보충 표시를 더 켜 둘 시간 0.001초, 직전 주기에 상태 예열 중, 유닛에 든 원두 0초, 지금 헹굼 단계가 된 지 0.1초, 켠 뒤로 커피를 뽑지 않음, 켠 뒤로 준비가 된 적 있음, 쓰지 않은 시간 1799.9초 → 상태 준비, 헹굼 단계는 관계없음, 쓰지 않은 시간 1800초 (`boiler_temp_dc`=930, `tank_present`=0, `notice_ms`=1, `pre(machine_state)`=1, `pre(bean_ms)`=0, `pre(rinse_ms)`=100, `pre(coffee_made)`=0, `pre(ready_seen)`=1, `pre(idle_ms)`=1799899) | `machine_state`=2, `rinse`=NoRinse, `idle_ms`=1799999 | 확인 필요 |
| power-S72 | 이번 주기에 전원 버튼 안 눌림, 보일러 87.9℃, 원위치 스위치 0, 물통 끼워짐, 물 161mL, 물받이 끼워짐, 물받이 가득 차지 않음, 찌꺼기통 끼워짐, 1잔 스위치, 히터 꺼짐, 직전 주기에 상태 준비, 유닛 모터 정지, 에스프레소 버튼 안 눌려 있었음, 온수 버튼 안 눌려 있었음, 스팀 버튼 안 눌려 있었음, 아메리카노 버튼 안 눌려 있었음, 유닛에 든 원두 0초, 쌓인 잔 5잔, 쓰지 않은 시간 1799.9초 → 상태 꺼짐, 온수/스팀 상태 없음, 헹굼 단계는 관계없음 (`btn_power`=0, `boiler_temp_dc`=879, `unit_at_home`=0, `tank_present`=1, `tank_level_ml`=161, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `two_cup_sw`=0, `heater_on`=0, `pre(machine_state)`=2, `pre(unit_motor)`=0, `pre(espresso_seen)`=0, `pre(hot_water_seen)`=0, `pre(steam_seen)`=0, `pre(americano_seen)`=0, `pre(bean_ms)`=0, `pre(grounds_count)`=5, `pre(idle_ms)`=1799900) | `machine_state`=0, `service_state`=0, `rinse`=NoRinse | 확인 필요 |
| power-S73 | 이번 주기에 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 물 100mL, 이번 음료에 쓸 원두 7초, 쌓인 잔 9잔, 직전 주기에 상태 준비, 켠 뒤로 커피를 뽑지 않음, 쓰지 않은 시간 1799.9초 → 상태 동작 중 (`btn_hot_water`=0, `btn_steam`=0, `tank_level_ml`=100, `grind_ms`=7000, `grounds_count`=9, `pre(machine_state)`=2, `pre(coffee_made)`=0, `pre(idle_ms)`=1799900) | `machine_state`=3 | 확인 필요 |
| power-S74 | 이번 주기에 전원 버튼 안 눌림, 에스프레소 버튼 눌림, 보일러 109.9℃, 원위치 스위치 0, 온수 버튼 눌림, 스팀 버튼 눌림, 물통 끼워짐, 물 161mL, 물받이 끼워짐, 물받이 가득 차지 않음, 찌꺼기통 끼워짐, 아메리카노 버튼 눌림, 1잔 스위치, 커피 단계는 만들지 않음, 온수/스팀 상태가 된 지 0.2초, 직전 주기에 상태 준비, 유닛 모터 정지, 유닛에 든 원두 0.001초, 쌓인 잔 5잔, 켠 뒤로 커피를 뽑음, 쓰지 않은 시간 1799.9초 → 상태 꺼짐, 온수/스팀 상태 없음, 헹굼 단계는 관계없음 (`btn_power`=0, `btn_espresso`=1, `boiler_temp_dc`=1099, `unit_at_home`=0, `btn_hot_water`=1, `btn_steam`=1, `tank_present`=1, `tank_level_ml`=161, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `btn_americano`=1, `two_cup_sw`=0, `phase`=Idle, `service_ms`=200, `pre(machine_state)`=2, `pre(unit_motor)`=0, `pre(bean_ms)`=1, `pre(grounds_count)`=5, `pre(coffee_made)`=1, `pre(idle_ms)`=1799900) | `machine_state`=0, `service_state`=0, `rinse`=NoRinse | 확인 필요 |
| power-S75 | 이번 주기에 전원 버튼 안 눌림, 온수 버튼 눌림, 스팀 버튼 안 눌림, 물통 빠짐, 물 100mL, 물받이 끼워짐, 물받이 가득 차지 않음, 직전 주기에 상태 준비, 온수 버튼 안 눌려 있었음, 켠 뒤로 커피를 뽑지 않음, 쓰지 않은 시간 1799.9초 → 상태 꺼짐 (`btn_power`=0, `btn_hot_water`=1, `btn_steam`=0, `tank_present`=0, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `pre(machine_state)`=2, `pre(hot_water_seen)`=0, `pre(coffee_made)`=0, `pre(idle_ms)`=1799900) | `machine_state`=0 | 확인 필요 |
| power-S76 | 이번 주기에 전원 버튼 안 눌림, 온수 버튼 눌림, 스팀 버튼 안 눌림, 물통 끼워짐, 물 99mL, 물받이 끼워짐, 물받이 가득 차지 않음, 직전 주기에 상태 준비, 온수 버튼 안 눌려 있었음, 켠 뒤로 커피를 뽑지 않음, 쓰지 않은 시간 1799.9초 → 상태 꺼짐 (`btn_power`=0, `btn_hot_water`=1, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=99, `tray_present`=1, `tray_full`=0, `pre(machine_state)`=2, `pre(hot_water_seen)`=0, `pre(coffee_made)`=0, `pre(idle_ms)`=1799900) | `machine_state`=0 | 확인 필요 |
| power-S77 | 이번 주기에 전원 버튼 안 눌림, 보일러 109.9℃, 압착 위치 스위치 0, 온수 버튼 눌림, 물통 끼워짐, 물 100mL, 물받이 가득 차지 않음, 찌꺼기통 빠짐, 아메리카노 버튼 눌림, 켠 뒤로 준비가 된 적 없음, 직전 주기에 상태 준비, 유닛 모터 정지, 온수 버튼 안 눌려 있었음, 스팀 버튼 안 눌려 있었음, 아메리카노 버튼 안 눌려 있었음, 쓰지 않은 시간 1799.9초 → 상태 꺼짐, 물 보충 표시를 더 켜 둘 시간 0초 (`btn_power`=0, `boiler_temp_dc`=1099, `unit_at_press`=0, `btn_hot_water`=1, `tank_present`=1, `tank_level_ml`=100, `tray_full`=0, `grounds_present`=0, `btn_americano`=1, `ready_seen`=0, `pre(machine_state)`=2, `pre(unit_motor)`=0, `pre(hot_water_seen)`=0, `pre(steam_seen)`=0, `pre(americano_seen)`=0, `pre(idle_ms)`=1799900) | `machine_state`=0, `notice_ms`=0 | 확인 필요 |
| power-S78 | 이번 주기에 전원 버튼 안 눌림, 보일러 109.9℃, 압착 위치 스위치 0, 온수 버튼 눌림, 스팀 버튼 눌림, 물통 끼워짐, 물 100mL, 물받이 끼워짐, 찌꺼기통 빠짐, 아메리카노 버튼 눌림, 켠 뒤로 준비가 된 적 없음, 직전 주기에 상태 준비, 유닛 모터 정지, 온수 버튼 안 눌려 있었음, 아메리카노 버튼 안 눌려 있었음 → 상태 꺼짐, 물 보충 표시를 더 켜 둘 시간 0초 (`btn_power`=0, `boiler_temp_dc`=1099, `unit_at_press`=0, `btn_hot_water`=1, `btn_steam`=1, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `grounds_present`=0, `btn_americano`=1, `ready_seen`=0, `pre(machine_state)`=2, `pre(unit_motor)`=0, `pre(hot_water_seen)`=0, `pre(americano_seen)`=0) | `machine_state`=0, `notice_ms`=0 | 확인 필요 |
| power-S79 | 이번 주기에 전원 버튼 안 눌림, 에스프레소 버튼 눌림, 보일러 109.9℃, 압착 위치 스위치 0, 물통 끼워짐, 물 100mL, 물받이 끼워짐, 물받이 가득 차지 않음, 아메리카노 버튼 눌림, 켠 뒤로 준비가 된 적 없음, 직전 주기에 상태 준비, 유닛 모터 정지, 에스프레소 버튼 안 눌려 있었음, 온수 버튼 안 눌려 있었음, 아메리카노 버튼 안 눌려 있었음, 쌓인 잔 5잔 → 상태 꺼짐, 물 보충 표시를 더 켜 둘 시간 0초 (`btn_power`=0, `btn_espresso`=1, `boiler_temp_dc`=1099, `unit_at_press`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `btn_americano`=1, `ready_seen`=0, `pre(machine_state)`=2, `pre(unit_motor)`=0, `pre(espresso_seen)`=0, `pre(hot_water_seen)`=0, `pre(americano_seen)`=0, `pre(grounds_count)`=5) | `machine_state`=0, `notice_ms`=0 | 확인 필요 |
| power-S80 | 이번 주기에 전원 버튼 안 눌림, 에스프레소 버튼 눌림, 보일러 109.9℃, 압착 위치 스위치 0, 온수 버튼 눌림, 물통 끼워짐, 물 100mL, 물받이 끼워짐, 물받이 가득 차지 않음, 찌꺼기통 끼워짐, 아메리카노 버튼 눌림, 켠 뒤로 준비가 된 적 없음, 직전 주기에 상태 준비, 유닛 모터 정지, 에스프레소 버튼 안 눌려 있었음, 아메리카노 버튼 안 눌려 있었음, 찌꺼기통이 빠진 시간 4.999초 → 상태 꺼짐, 물 보충 표시를 더 켜 둘 시간 0초 (`btn_power`=0, `btn_espresso`=1, `boiler_temp_dc`=1099, `unit_at_press`=0, `btn_hot_water`=1, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `btn_americano`=1, `ready_seen`=0, `pre(machine_state)`=2, `pre(unit_motor)`=0, `pre(espresso_seen)`=0, `pre(americano_seen)`=0, `pre(grounds_out_ms)`=4999) | `machine_state`=0, `notice_ms`=0 | 확인 필요 |
| power-S81 | 이번 주기에 에스프레소 버튼 안 눌림, 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 물 160mL, 히터 켜짐, 직전 주기에 상태 준비, 쌓인 잔 10잔, 켠 뒤로 커피를 뽑지 않음, 쓰지 않은 시간 1799.9초 → 상태 동작 중 (`btn_espresso`=0, `btn_hot_water`=0, `btn_steam`=0, `tank_level_ml`=160, `heater_on`=1, `pre(machine_state)`=2, `pre(grounds_count)`=10, `pre(coffee_made)`=0, `pre(idle_ms)`=1799900) | `machine_state`=3 | 확인 필요 |
| power-S82 | 이번 주기에 전원 버튼 안 눌림, 에스프레소 버튼 안 눌림, 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 물통 끼워짐, 물 100mL, 물받이 끼워짐, 물받이 가득 차지 않음, 찌꺼기통 끼워짐, 아메리카노 버튼 눌림, 직전 주기에 상태 준비, 아메리카노 버튼 안 눌려 있었음, 쌓인 잔 5잔, 켠 뒤로 커피를 뽑지 않음, 쓰지 않은 시간 1799.9초 → 상태 꺼짐 (`btn_power`=0, `btn_espresso`=0, `btn_hot_water`=0, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `btn_americano`=1, `pre(machine_state)`=2, `pre(americano_seen)`=0, `pre(grounds_count)`=5, `pre(coffee_made)`=0, `pre(idle_ms)`=1799900) | `machine_state`=0 | 확인 필요 |
| power-S83 | 이번 주기에 전원 버튼 안 눌림, 에스프레소 버튼 안 눌림, 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 물통 끼워짐, 물 159mL, 물받이 끼워짐, 물받이 가득 차지 않음, 찌꺼기통 끼워짐, 아메리카노 버튼 눌림, 1잔 스위치, 직전 주기에 상태 준비, 아메리카노 버튼 안 눌려 있었음, 쌓인 잔 5잔, 켠 뒤로 커피를 뽑지 않음, 쓰지 않은 시간 1799.9초 → 상태 꺼짐 (`btn_power`=0, `btn_espresso`=0, `btn_hot_water`=0, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=159, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `btn_americano`=1, `two_cup_sw`=0, `pre(machine_state)`=2, `pre(americano_seen)`=0, `pre(grounds_count)`=5, `pre(coffee_made)`=0, `pre(idle_ms)`=1799900) | `machine_state`=0 | 확인 필요 |
| power-S84 | 이번 주기에 스팀 버튼 안 눌림, 물 100mL, 아메리카노 버튼 눌림, 온수/스팀 상태 온수 나오는 중, 직전 주기에 온수/스팀 상태 없음, 아메리카노 버튼 안 눌려 있었음, 켠 뒤로 커피를 뽑지 않음, 쓰지 않은 시간 1799.9초 → 상태 동작 중, 물 보충 표시를 더 켜 둘 시간 5초 (`btn_steam`=0, `tank_level_ml`=100, `btn_americano`=1, `service_state`=1, `pre(service_state)`=0, `pre(americano_seen)`=0, `pre(coffee_made)`=0, `pre(idle_ms)`=1799900) | `machine_state`=3, `notice_ms`=5000 | 확인 필요 |
| power-S85 | 이번 주기에 물통 끼워짐, 물 100mL, 아메리카노 버튼 눌림, 온수/스팀 상태 스팀 데우는 중, 직전 주기에 온수/스팀 상태 없음, 아메리카노 버튼 안 눌려 있었음, 켠 뒤로 커피를 뽑지 않음, 쓰지 않은 시간 1799.9초 → 상태 동작 중, 물 보충 표시를 더 켜 둘 시간 5초 (`tank_present`=1, `tank_level_ml`=100, `btn_americano`=1, `service_state`=2, `pre(service_state)`=0, `pre(americano_seen)`=0, `pre(coffee_made)`=0, `pre(idle_ms)`=1799900) | `machine_state`=3, `notice_ms`=5000 | 확인 필요 |
| power-S86 | 이번 주기에 보일러 109.9℃, 추출 밸브 열림, 켠 뒤로 커피를 뽑음, 직전 주기에 상태 예열 중, 쓰지 않은 시간 0.1초 → 상태 동작 중, 온수/스팀 상태 없음, 헹굼 단계는 끄기 전에 헹구는 중 (`boiler_temp_dc`=1099, `valve_brew`=1, `coffee_made`=1, `pre(machine_state)`=1, `pre(idle_ms)`=100) | `machine_state`=3, `service_state`=0, `rinse`=OffRinse | 확인 필요 |
| power-S87 | 이번 주기에 전원 버튼 안 눌림, 보일러 109.9℃, 스팀 버튼 눌림, 추출 밸브 열림, 켠 뒤로 커피를 뽑음, 직전 주기에 상태 예열 중, 스팀 버튼 안 눌려 있었음, 쓰지 않은 시간 1799.9초 → 상태 동작 중, 온수/스팀 상태 없음, 헹굼 단계는 끄기 전에 헹구는 중 (`btn_power`=0, `boiler_temp_dc`=1099, `btn_steam`=1, `valve_brew`=1, `coffee_made`=1, `pre(machine_state)`=1, `pre(steam_seen)`=0, `pre(idle_ms)`=1799900) | `machine_state`=3, `service_state`=0, `rinse`=OffRinse | 확인 필요 |
| power-S88 | 이번 주기에 전원 버튼 안 눌림, 보일러 110.0℃, 압착 위치 스위치 0, 직전 주기에 유닛 모터 정지, 유닛에 든 원두 0.1초, 헹굼 단계는 켤 때 헹굼 예정 → 상태 꺼짐 (`btn_power`=0, `boiler_temp_dc`=1100, `unit_at_press`=0, `pre(unit_motor)`=0, `pre(bean_ms)`=100, `pre(rinse)`=Due) | `machine_state`=0 | 확인 필요 |
| power-S89 | 이번 주기에 전원 버튼 안 눌림, 보일러 109.9℃, 압착 위치 스위치 0, 물통 빠짐, 물 보충 표시 꺼짐, 직전 주기에 유닛 모터가 돈 시간 9.9초, 유닛에 든 원두 0.1초, 헹굼 단계는 켤 때 헹굼 예정 → 상태 꺼짐 (`btn_power`=0, `boiler_temp_dc`=1099, `unit_at_press`=0, `tank_present`=0, `need_water`=0, `pre(move_ms)`=9900, `pre(bean_ms)`=100, `pre(rinse)`=Due) | `machine_state`=0 | 확인 필요 |
| power-S90 | 이번 주기에 전원 버튼 안 눌림, 보일러 109.9℃, 원위치 스위치 1, 압착 위치 스위치 1, 직전 주기에 유닛에 든 원두 0.1초, 헹굼 단계는 켤 때 헹굼 예정 → 상태 꺼짐 (`btn_power`=0, `boiler_temp_dc`=1099, `unit_at_home`=1, `unit_at_press`=1, `pre(bean_ms)`=100, `pre(rinse)`=Due) | `machine_state`=0 | 확인 필요 |
| power-S91 | 이번 주기에 보일러 93.0℃, 원위치 스위치 1, 물통 끼워짐, 물 100mL, 물받이 끼워짐, 물받이 가득 차지 않음, 물 보충 표시를 더 켜 둘 시간 0.001초, 직전 주기에 유닛에 든 원두 0.001초, 헹굼 단계는 켤 때 헹굼 예정 → 상태 준비, 온수/스팀 상태 없음, 헹굼 단계는 관계없음 (`boiler_temp_dc`=930, `unit_at_home`=1, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `notice_ms`=1, `pre(bean_ms)`=1, `pre(rinse)`=Due) | `machine_state`=2, `service_state`=0, `rinse`=NoRinse | 확인 필요 |
| power-S92 | 이번 주기에 보일러 0.1℃, 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 물 100mL, 찌꺼기통 빠짐, 아메리카노 버튼 눌림, 추출 밸브 열림, 직전 주기에 상태 준비, 아메리카노 버튼 안 눌려 있었음, 물 보충 표시를 더 켜 둘 시간 0.2초, 쓰지 않은 시간 0.1초 → 상태 동작 중, 온수/스팀 상태 없음, 물 보충 표시를 더 켜 둘 시간 0.1초, 헹굼 단계는 끄기 전에 헹구는 중 (`boiler_temp_dc`=1, `btn_hot_water`=0, `btn_steam`=0, `tank_level_ml`=100, `grounds_present`=0, `btn_americano`=1, `valve_brew`=1, `pre(machine_state)`=2, `pre(americano_seen)`=0, `pre(notice_ms)`=200, `pre(idle_ms)`=100) | `machine_state`=3, `service_state`=0, `notice_ms`=100, `rinse`=OffRinse | 확인 필요 |
| power-S93 | 이번 주기에 보일러 0.1℃, 원위치 스위치 1, 압착 위치 스위치 0, 물통 끼워짐, 물 100mL, 물받이 끼워짐, 물받이 가득 차지 않음, 찌꺼기통 빠짐, 아메리카노 버튼 눌림, 온수/스팀 상태가 된 지 0.2초, 헹굼 표시 꺼짐, 직전 주기에 상태 준비, 꺼질 예정, 아메리카노 버튼 안 눌려 있었음, 유닛에 든 원두 0초, 켠 뒤로 커피를 뽑음, 쓰지 않은 시간 1799.9초 → 상태 예열 중, 추출 밸브 닫힘, 온수/스팀 상태 없음, 커피 단계는 만들지 않음, 물 보충 표시를 더 켜 둘 시간 5초, 헹굼 단계는 관계없음, 켠 뒤로 커피를 뽑음 (`boiler_temp_dc`=1, `unit_at_home`=1, `unit_at_press`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `grounds_present`=0, `btn_americano`=1, `service_ms`=200, `rinse_active`=0, `pre(machine_state)`=2, `pre(off_pending)`=1, `pre(americano_seen)`=0, `pre(bean_ms)`=0, `pre(coffee_made)`=1, `pre(idle_ms)`=1799899) | `machine_state`=1, `valve_brew`=0, `service_state`=0, `phase`=Idle, `notice_ms`=5000, `rinse`=NoRinse, `coffee_made`=1 | 확인 필요 |
| power-S94 | 이번 주기에 보일러 0.1℃, 원위치 스위치 0, 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 물 160mL, 음료 아메리카노, 직전 주기에 상태 준비, 전원 버튼 안 눌려 있었음, 유닛에 든 원두 0초, 켠 뒤로 커피를 뽑음, 쓰지 않은 시간 0.1초 → 상태 동작 중, 온수/스팀 상태 없음, 헹굼 단계는 관계없음 (`boiler_temp_dc`=1, `unit_at_home`=0, `btn_hot_water`=0, `btn_steam`=0, `tank_level_ml`=160, `drink_type`=2, `pre(machine_state)`=2, `pre(power_seen)`=0, `pre(bean_ms)`=0, `pre(coffee_made)`=1, `pre(idle_ms)`=100) | `machine_state`=3, `service_state`=0, `rinse`=NoRinse | 확인 필요 |
| power-S95 | 이번 주기에 전원 버튼 눌림, 보일러 0.2℃, 원위치 스위치 0, 스팀 버튼 안 눌림, 찌꺼기통 빠짐, 온수 밸브 열림, 직전 주기에 온수/스팀 상태 없음, 유닛에 든 원두 0초, 켠 뒤로 커피를 뽑음, 쓰지 않은 시간 0.1초 → 상태 동작 중, 온수/스팀 상태 온수 나오는 중, 헹굼 단계는 관계없음 (`btn_power`=1, `boiler_temp_dc`=2, `unit_at_home`=0, `btn_steam`=0, `grounds_present`=0, `valve_hot_water`=1, `pre(service_state)`=0, `pre(bean_ms)`=0, `pre(coffee_made)`=1, `pre(idle_ms)`=100) | `machine_state`=3, `service_state`=1, `rinse`=NoRinse | 확인 필요 |
| power-S96 | 이번 주기에 전원 버튼 안 눌림, 보일러 0.2℃, 원위치 스위치 1, 압착 위치 스위치 0, 물통 빠짐, 쓰지 않은 시간 0초, 직전 주기에 상태 준비, 꺼질 예정, 유닛에 든 원두 0초, 켠 뒤로 커피를 뽑음, 쓰지 않은 시간 0.1초 → 상태 동작 중, 온수/스팀 상태 스팀 데우는 중, 헹굼 단계는 관계없음 (`btn_power`=0, `boiler_temp_dc`=2, `unit_at_home`=1, `unit_at_press`=0, `tank_present`=0, `idle_ms`=0, `pre(machine_state)`=2, `pre(off_pending)`=1, `pre(bean_ms)`=0, `pre(coffee_made)`=1, `pre(idle_ms)`=100) | `machine_state`=3, `service_state`=2, `rinse`=NoRinse | 확인 필요 |
| power-S97 | 이번 주기에 전원 버튼 안 눌림, 보일러 0.0℃, 압착 위치 스위치 0, 스팀 버튼 안 눌림, 물통 끼워짐, 물 100mL, 물받이 빠짐, 아메리카노 버튼 눌림, 직전 주기에 상태 준비, 유닛 모터 정지, 아메리카노 버튼 안 눌려 있었음, 쓰지 않은 시간 0.1초 → 상태 꺼짐, 물 보충 표시를 더 켜 둘 시간 0초 (`btn_power`=0, `boiler_temp_dc`=0, `unit_at_press`=0, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=0, `btn_americano`=1, `pre(machine_state)`=2, `pre(unit_motor)`=0, `pre(americano_seen)`=0, `pre(idle_ms)`=100) | `machine_state`=0, `notice_ms`=0 | 확인 필요 |
| power-S98 | 이번 주기에 전원 버튼 안 눌림, 보일러 0.1℃, 압착 위치 스위치 0, 스팀 버튼 안 눌림, 물통 끼워짐, 물 100mL, 물받이 빠짐, 아메리카노 버튼 눌림, 켠 뒤로 준비가 된 적 없음, 직전 주기에 상태 준비, 유닛 모터가 돈 시간 9.9초, 아메리카노 버튼 안 눌려 있었음, 쓰지 않은 시간 0.1초 → 상태 꺼짐, 물 보충 표시를 더 켜 둘 시간 0초 (`btn_power`=0, `boiler_temp_dc`=1, `unit_at_press`=0, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=0, `btn_americano`=1, `ready_seen`=0, `pre(machine_state)`=2, `pre(move_ms)`=9900, `pre(americano_seen)`=0, `pre(idle_ms)`=100) | `machine_state`=0, `notice_ms`=0 | 확인 필요 |
| power-S99 | 이번 주기에 전원 버튼 안 눌림, 보일러 0.1℃, 원위치 스위치 1, 압착 위치 스위치 1, 스팀 버튼 안 눌림, 물통 끼워짐, 물 100mL, 물받이 빠짐, 아메리카노 버튼 눌림, 직전 주기에 상태 준비, 아메리카노 버튼 안 눌려 있었음, 쓰지 않은 시간 0.1초 → 상태 꺼짐, 물 보충 표시를 더 켜 둘 시간 0초 (`btn_power`=0, `boiler_temp_dc`=1, `unit_at_home`=1, `unit_at_press`=1, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=0, `btn_americano`=1, `pre(machine_state)`=2, `pre(americano_seen)`=0, `pre(idle_ms)`=100) | `machine_state`=0, `notice_ms`=0 | 확인 필요 |
| power-S100 | 이번 주기에 전원 버튼 안 눌림, 스팀 버튼 눌림, 물통 끼워짐, 물 99mL, 물받이 끼워짐, 물받이 가득 차지 않음, 히터 켜짐, 직전 주기에 상태 예열 중, 유닛 모터 원위치 방향, 유닛 모터가 돈 시간 9.901초, 스팀 버튼 안 눌려 있었음, 켠 뒤로 준비가 된 적 있음, 쓰지 않은 시간 1799.9초 → 상태 동작 중, 온수/스팀 상태 없음, 헹굼 단계는 끄기 전에 기다리는 중 (`btn_power`=0, `btn_steam`=1, `tank_present`=1, `tank_level_ml`=99, `tray_present`=1, `tray_full`=0, `heater_on`=1, `pre(machine_state)`=1, `pre(unit_motor)`=2, `pre(move_ms)`=9901, `pre(steam_seen)`=0, `pre(ready_seen)`=1, `pre(idle_ms)`=1799900) | `machine_state`=3, `service_state`=0, `rinse`=OffWait | 확인 필요 |
| power-S101 | 이번 주기에 히터 켜짐, 직전 주기에 상태 예열 중, 헹굼 단계는 관계없음, 켠 뒤로 준비가 된 적 없음, 쓰지 않은 시간 1799.9초 → 상태 예열 중 (`heater_on`=1, `pre(machine_state)`=1, `pre(rinse)`=NoRinse, `pre(ready_seen)`=0, `pre(idle_ms)`=1799900) | `machine_state`=1 | 확인 필요 |
| power-S102 | 이번 주기에 전원 버튼 안 눌림, 원위치 스위치 1, 물통 빠짐, 히터 켜짐, 직전 주기에 상태 예열 중, 꺼질 예정, 전원 버튼 안 눌려 있었음, 유닛에 든 원두 0초, 켠 뒤로 커피를 뽑음, 쓰지 않은 시간 1799.9초 → 상태 예열 중, 온수/스팀 상태 없음, 헹굼 단계는 관계없음 (`btn_power`=0, `unit_at_home`=1, `tank_present`=0, `heater_on`=1, `pre(machine_state)`=1, `pre(off_pending)`=1, `pre(power_seen)`=0, `pre(bean_ms)`=0, `pre(coffee_made)`=1, `pre(idle_ms)`=1799899) | `machine_state`=1, `service_state`=0, `rinse`=NoRinse | 확인 필요 |
| power-S103 | 이번 주기에 전원 버튼 안 눌림, 보일러 0.0℃, 압착 위치 스위치 0, 직전 주기에 유닛 모터 정지, 헹굼 단계는 켤 때 헹굼 예정 → 상태 꺼짐 (`btn_power`=0, `boiler_temp_dc`=0, `unit_at_press`=0, `pre(unit_motor)`=0, `pre(rinse)`=Due) | `machine_state`=0 | 확인 필요 |
| power-S104 | 이번 주기에 전원 버튼 안 눌림, 보일러 0.1℃, 압착 위치 스위치 0, 물통 빠짐, 물 보충 표시 꺼짐, 직전 주기에 유닛 모터가 돈 시간 9.9초, 헹굼 단계는 켤 때 헹굼 예정 → 상태 꺼짐, 헹굼 단계는 관계없음 (`btn_power`=0, `boiler_temp_dc`=1, `unit_at_press`=0, `tank_present`=0, `need_water`=0, `pre(move_ms)`=9900, `pre(rinse)`=Due) | `machine_state`=0, `rinse`=NoRinse | 확인 필요 |
| power-S105 | 이번 주기에 전원 버튼 안 눌림, 보일러 0.1℃, 원위치 스위치 1, 압착 위치 스위치 1, 직전 주기에 헹굼 단계는 켤 때 헹굼 예정 → 상태 꺼짐, 헹굼 단계는 관계없음 (`btn_power`=0, `boiler_temp_dc`=1, `unit_at_home`=1, `unit_at_press`=1, `pre(rinse)`=Due) | `machine_state`=0, `rinse`=NoRinse | 확인 필요 |
| power-S106 | 이번 주기에 전원 버튼 안 눌림, 보일러 92.9℃, 원위치 스위치 0, 압착 위치 스위치 1, 직전 주기에 유닛 모터 원위치 방향, 유닛 모터가 돈 시간 9.899초, 유닛에 든 원두 0초, 온수/스팀 상태가 된 지 299.9초, 헹굼 단계는 켤 때 헹굼 예정 → 상태 예열 중, 헹굼 단계는 켤 때 헹굼 예정 (`btn_power`=0, `boiler_temp_dc`=929, `unit_at_home`=0, `unit_at_press`=1, `pre(unit_motor)`=2, `pre(move_ms)`=9899, `pre(bean_ms)`=0, `pre(service_ms)`=299900, `pre(rinse)`=Due) | `machine_state`=1, `rinse`=Due | 확인 필요 |
| power-S107 | 이번 주기에 보일러 88.0℃, 물 100mL, 추출 밸브 열림, 직전 주기에 유닛 모터 원위치 방향, 유닛 모터가 돈 시간 9.9초, 전원 버튼 안 눌려 있었음, 온수/스팀 상태가 된 지 299.9초, 헹굼 단계는 켤 때 헹굼을 기다림 → 상태 동작 중, 온수/스팀 상태 없음, 헹굼 단계는 켤 때 헹구는 중 (`boiler_temp_dc`=880, `tank_level_ml`=100, `valve_brew`=1, `pre(unit_motor)`=2, `pre(move_ms)`=9900, `pre(power_seen)`=0, `pre(service_ms)`=299900, `pre(rinse)`=StartWait) | `machine_state`=3, `service_state`=0, `rinse`=StartRinse | 확인 필요 |
| power-S108 | 이번 주기에 보일러 87.9℃, 물통 끼워짐, 물 100mL, 물받이 끼워짐, 물받이 가득 차지 않음, 히터 켜짐, 직전 주기에 유닛 모터 원위치 방향, 유닛 모터가 돈 시간 9.9초, 헹굼 단계는 켤 때 헹굼을 기다림 → 상태 예열 중, 온수/스팀 상태 없음, 헹굼 단계는 켤 때 헹굼 예정 (`boiler_temp_dc`=879, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `heater_on`=1, `pre(unit_motor)`=2, `pre(move_ms)`=9900, `pre(rinse)`=StartWait) | `machine_state`=1, `service_state`=0, `rinse`=Due | 확인 필요 |
| power-S109 | 이번 주기에 보일러 109.9℃, 원위치 스위치 1, 스팀 버튼 안 눌림, 물통 끼워짐, 물 100mL, 물받이 빠짐, 물받이 가득 차지 않음, 켠 뒤로 커피를 뽑음, 쓰지 않은 시간 0초, 직전 주기에 상태 준비, 쓰지 않은 시간 0.1초 → 상태 동작 중, 온수/스팀 상태 없음, 헹굼 단계는 끄기 전에 기다리는 중 (`boiler_temp_dc`=1099, `unit_at_home`=1, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=0, `tray_full`=0, `coffee_made`=1, `idle_ms`=0, `pre(machine_state)`=2, `pre(idle_ms)`=100) | `machine_state`=3, `service_state`=0, `rinse`=OffWait | 확인 필요 |
| power-S110 | 이번 주기에 전원 버튼 눌림, 보일러 92.9℃, 물통 빠짐, 온수/스팀 상태 없음, 물 보충 표시 켜짐, 헹굼 단계는 관계없음, 직전 주기에 상태 준비, 유닛에 든 원두 0초, 켠 뒤로 커피를 뽑음, 쓰지 않은 시간 1799.9초 → 상태 준비 (`btn_power`=1, `boiler_temp_dc`=929, `tank_present`=0, `service_state`=0, `need_water`=1, `rinse`=NoRinse, `pre(machine_state)`=2, `pre(bean_ms)`=0, `pre(coffee_made)`=1, `pre(idle_ms)`=1799899) | `machine_state`=2 | 확인 필요 |
| power-S111 | 이번 주기에 전원 버튼 안 눌림, 보일러 91.9℃, 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 물 100mL, 히터 켜짐, 쌓인 잔 9잔, 쓰지 않은 시간 0초, 직전 주기에 상태 준비, 쓰지 않은 시간 0.1초 → 상태 동작 중 (`btn_power`=0, `boiler_temp_dc`=919, `btn_hot_water`=0, `btn_steam`=0, `tank_level_ml`=100, `heater_on`=1, `grounds_count`=9, `idle_ms`=0, `pre(machine_state)`=2, `pre(idle_ms)`=100) | `machine_state`=3 | 확인 필요 |
| power-S112 | 이번 주기에 에스프레소 버튼 안 눌림, 보일러 92.0℃, 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 물 160mL, 커피 단계는 원위치 대기, 직전 주기에 쌓인 잔 10잔, 쓰지 않은 시간 0.1초 → 상태 동작 중 (`btn_espresso`=0, `boiler_temp_dc`=920, `btn_hot_water`=0, `btn_steam`=0, `tank_level_ml`=160, `phase`=WaitHome, `pre(grounds_count)`=10, `pre(idle_ms)`=100) | `machine_state`=3 | 확인 필요 |
| power-S113 | 이번 주기에 보일러 92.0℃, 스팀 버튼 안 눌림, 온수/스팀 상태 온수 나오는 중, 직전 주기에 온수/스팀 상태 없음, 쓰지 않은 시간 0.1초 → 상태 동작 중 (`boiler_temp_dc`=920, `btn_steam`=0, `service_state`=1, `pre(service_state)`=0, `pre(idle_ms)`=100) | `machine_state`=3 | 확인 필요 |
| power-S114 | 이번 주기에 전원 버튼 안 눌림, 보일러 110.0℃, 압착 위치 스위치 0, 스팀 버튼 안 눌림, 물통 끼워짐, 물 100mL, 물받이 빠짐, 아메리카노 버튼 눌림, 직전 주기에 상태 준비, 유닛 모터 정지, 아메리카노 버튼 안 눌려 있었음, 쓰지 않은 시간 0.1초 → 상태 꺼짐, 물 보충 표시를 더 켜 둘 시간 0초 (`btn_power`=0, `boiler_temp_dc`=1100, `unit_at_press`=0, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=0, `btn_americano`=1, `pre(machine_state)`=2, `pre(unit_motor)`=0, `pre(americano_seen)`=0, `pre(idle_ms)`=100) | `machine_state`=0, `notice_ms`=0 | 확인 필요 |
| power-S115 | 이번 주기에 전원 버튼 안 눌림, 보일러 109.9℃, 압착 위치 스위치 0, 스팀 버튼 안 눌림, 물통 빠짐, 켠 뒤로 준비가 된 적 없음, 직전 주기에 상태 준비, 유닛 모터가 돈 시간 9.9초, 쓰지 않은 시간 0.1초 → 상태 꺼짐 (`btn_power`=0, `boiler_temp_dc`=1099, `unit_at_press`=0, `btn_steam`=0, `tank_present`=0, `ready_seen`=0, `pre(machine_state)`=2, `pre(move_ms)`=9900, `pre(idle_ms)`=100) | `machine_state`=0 | 확인 필요 |
| power-S116 | 이번 주기에 전원 버튼 안 눌림, 보일러 109.9℃, 원위치 스위치 1, 압착 위치 스위치 1, 스팀 버튼 안 눌림, 물통 빠짐, 직전 주기에 상태 준비, 쓰지 않은 시간 0.1초 → 상태 꺼짐 (`btn_power`=0, `boiler_temp_dc`=1099, `unit_at_home`=1, `unit_at_press`=1, `btn_steam`=0, `tank_present`=0, `pre(machine_state)`=2, `pre(idle_ms)`=100) | `machine_state`=0 | 확인 필요 |

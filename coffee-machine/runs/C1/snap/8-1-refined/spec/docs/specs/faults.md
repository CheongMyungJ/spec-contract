<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# faults 고장 감지와 해제

고장 번호는 1(온도 센서 고장), 2(과열), 3(급수 이상), 4(추출 유닛 걸림)이다. 1, 2, 3(`HardFault`)이면 기기는 켜진 채 모든 구동을 멈추고 예열 중으로 표시하며, 해제하면 95.0℃ 초과이면 식히기, 아니면 예열이나 준비로 이어 간다. 4이면 커피만 막고 히터, 온수, 스팀은 그대로 쓴다. 고장 번호는 기기를 꺼도 남고 확인 버튼으로만 지운다. 통이 빠진 채 해제하면 통을 모두 끼울 때까지 유닛을 멈춰 둔다. 유닛은 목표 쪽 8초 → 반대쪽 1초 → 목표 쪽 8초 → 반대쪽 1초 → 목표 쪽 8초를 보내 보고, 그래도 닿지 않으면 4이다. 한 주기에 여러 조건이 겹치면 안전 정지, 고장 중 끄기(`FaultOff`), 고장, 그 밖의 조건 순서로 따른다. 내부 값은 동작을 설명하기 위한 것이므로, 출력이 모든 주기에 같다면 다른 방식으로 구현해도 된다. 합격 기준은 따로 적지 않으면 `power_save_sw`가 0(절전 꺼짐)인 때의 것이다. 절전일 때 달라지는 것은 powersave에 모아 적었다.

상태: draft · 요구사항 21개 · 계약이 있는 요구사항 21개

## 요구사항

### FLT-001 온도 센서 고장

**While** `FaultScan`이고 `FaultKeep`이 아닌 동안, **If** `SensorBad`이면, 제어기는 같은 주기에 `fault_code`를 1(온도 센서 고장)로 해야 한다

- **분류:** 안전 · 필수 · EARS 복합
- **근거:** 온도를 믿을 수 없는 채 데우지 않고, 무엇이 고장인지 알린다
- **검증:** 시험: 켜진 상태에서 0.0℃와 160.1℃이면 그 주기에 1이 나오고, 0.1℃에서는 0이다. 꺼져 있을 때 160.1℃이면 0이고, 그대로 전원 버튼을 누른 주기에 1이 나온다
- **출처:** REQ-35, REQ-40, REQ-35-A2, REQ-35-A3, REQ-40-A1, REQ-40-A3, REQ-36-A1, REQ-1-A3, REQ-40-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `FaultScan and not FaultKeep and SensorBad` | `fault_code == 1` | 조건부 증명 |

### FLT-002 과열

**While** `FaultScan`이고 `FaultKeep`이 아닌 동안, **If** `OverHot`이면, 제어기는 같은 주기에 `fault_code`를 2(과열)로 해야 한다

- **분류:** 안전 · 필수 · EARS 복합
- **근거:** 과열된 기기를 더 데우지 않고, 무엇이 고장인지 알린다
- **검증:** 시험: 켜진 상태에서 145.0℃이면 0, 145.1℃와 160.0℃이면 그 주기에 2가 나온다. 준비, 커피, 스팀 분출 모두 같다. 120.0℃에서는 커피를 계속 만든다
- **출처:** REQ-16-A1, REQ-36, REQ-40, REQ-36-A1, REQ-35-A2, REQ-35-A3, REQ-40-A1, REQ-40-A3, REQ-11-A1, REQ-1-A3, REQ-42-A4, REQ-41-A7, REQ-40-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `FaultScan and not FaultKeep and OverHot` | `fault_code == 2` | 조건부 증명 |

### FLT-003 급수 이상

**While** `FaultScan`이고 `FaultKeep`과 `SensorBad`와 `OverHot`이 모두 아닌 동안, **If** `FlowFail`이면, 제어기는 같은 주기에 `fault_code`를 3(급수 이상)으로 해야 한다

- **분류:** 안전 · 필수 · EARS 복합
- **근거:** 물 없이 펌프를 돌리지 않고, 무엇이 고장인지 알린다
- **검증:** 시험: 커피, 아메리카노 온수, 온수, 식히기, 헹굼, 우유 세척 각각에서 유량이 0이면 펌프가 연속 30주기 돌고 31번째 주기에 멈추면서 3이 나온다. 29주기 동안 0이다가 한 번 0.1mL가 흐르면 처음부터 다시 잰다
- **출처:** REQ-37, REQ-48, REQ-40, REQ-37-A1, REQ-35-A2, REQ-40-A3, REQ-41-A7, REQ-40-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `FaultScan and not FaultKeep and not SensorBad and not OverHot and FlowFail` | `fault_code == 3` | 조건부 증명 |

### FLT-004 유닛 걸림

**While** `FaultScan`이고 `FaultKeep`과 `HardCause`가 모두 아닌 동안, **If** `UnitJam`이면, 제어기는 같은 주기에 `fault_code`를 4(추출 유닛 걸림)로 해야 한다

- **분류:** 안전 · 필수 · EARS 복합
- **근거:** 걸린 유닛을 계속 밀지 않고, 무엇이 고장인지 알린다
- **검증:** 시험: 목표 스위치가 계속 0이면 모터가 목표 쪽 80주기, 반대쪽 10주기, 목표 쪽 80주기, 반대쪽 10주기, 목표 쪽 80주기 돌고 처음부터 261번째 주기에 멈추면서 4가 나온다. 그 주기에 스위치가 1이면 고장이 아니다
- **출처:** REQ-39, REQ-38, REQ-40, REQ-38-A1, REQ-40-A3, REQ-7-A1, REQ-41-A7, REQ-40-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `FaultScan and not FaultKeep and not HardCause and UnitJam` | `fault_code == 4` | 조건부 증명 |

### FLT-005 기기를 멈추는 고장 유지

**When** `FaultKeep`이면, 제어기는 `machine_state`와 관계없이 `fault_code`를 직전 값으로 유지해야 한다

- **분류:** 안전 · 필수 · EARS 이벤트
- **근거:** 사람이 확인하기 전에 저절로 다시 움직이지 않는다
- **검증:** 시험: 과열 뒤 130.1℃에서 확인 버튼을 누르면 2가 남고, 누른 채 130.0℃가 되어도 남으며, 뗐다가 130.0℃에서 다시 누르면 0이 된다. 급수 이상인 채 전원을 껐다 켜도 3이 계속 나온다. 원인이 없어져도 확인 버튼을 누르지 않으면 유지된다
- **출처:** REQ-42, REQ-37-A1, REQ-40-A1, REQ-42-A2, REQ-40-A3, REQ-35-A2, REQ-42-A4, REQ-41-A7, REQ-40-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `FaultKeep` | `fault_code == pre(fault_code)` | 조건부 증명 |

### FLT-006 유닛 걸림 유지

**While** 직전 주기의 `fault_code`가 4이고 `FaultClear`와 `HardCause`가 모두 아닌 동안, 제어기는 `machine_state`와 관계없이 `fault_code`를 4로 유지해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 사람이 확인하기 전에 걸린 유닛을 다시 움직이지 않는다
- **검증:** 시험: 4인 채 전원을 껐다 켜도 4가 나온다. 4인 채 온수를 내보내다가 3초 동안 물이 흐르지 않으면 3으로 바뀌고 온수가 멈춘다
- **출처:** REQ-42, REQ-40-A1, REQ-42-A1, REQ-40-A3, REQ-41-A7

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(fault_code) == 4 and not FaultClear and not HardCause` | `fault_code == 4` | 조건부 증명 |

### FLT-007 고장 해제와 고장 없음

**While** `HardCause`가 아니고, `FaultScan`이 아니거나 `UnitJam`이 아닌 동안, **When** 직전 주기의 `fault_code`가 0이거나 `FaultClear`이면, 제어기는 같은 주기에 `fault_code`를 0(없음)으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 사람이 확인하면 다시 쓸 수 있게 한다
- **검증:** 시험: 센서 고장은 0.1℃와 145.0℃에서 해제된다. 급수 이상과 유닛 걸림은 언제 눌러도 그 주기에 0이 된다. 꺼진 상태에서 눌러도 같다
- **출처:** REQ-42, REQ-42-A1, REQ-42-A2, REQ-37-A1, REQ-40-A1, REQ-35-A2, REQ-42-A4, REQ-42-A5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `(pre(fault_code) == 0 or FaultClear) and not HardCause and not (FaultScan and UnitJam)` | `fault_code == 0` | 조건부 증명 |

### FLT-008 확인 버튼 직전 값 기억

제어기는 매 주기 `ack_seen`을 이번 주기의 `btn_ack` 값으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 누르고 있던 버튼이 뒤늦게 해제로 바뀌지 않게 누르는 순간만 가려낸다
- **검증:** 시험: 고장이 나기 전부터 확인 버튼을 누르고 있으면 해제되지 않고, 뗐다가 다시 누르면 해제된다
- **출처:** REQ-42, REQ-35-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `ack_seen == btn_ack` | 증명됨 |

### FLT-009 고장 번호 1, 2, 3 동안의 기기 상태

**While** `HardFault`이고 `SafetyStop`과 `FaultOff`가 모두 아닌 동안, **When** 직전 주기의 `machine_state`가 0이 아니었거나 `PowerPress`가 일어나면, 제어기는 커피, 온수, 스팀 버튼과 관계없이 `machine_state`를 1(예열 중)로 해야 한다

- **분류:** 안전 · 필수 · EARS 복합
- **근거:** 고장이 났다고 기기가 꺼지지는 않지만 해제할 때까지 아무것도 쓸 수 없다
- **검증:** 시험: 준비, 커피와 라떼의 각 단계, 우유 세척, 온수, 스팀의 각 상태, 식히기에서 고장 1, 2, 3이 나면 그 주기에 `machine_state`가 1, `service_state`가 0, `drink_type`과 `latte_active`와 `milk_state`가 0이 된다. 고장이 남은 채 켜도 1이고 버튼을 눌러도 아무것도 시작하지 않는다
- **출처:** REQ-41, REQ-43-A4, REQ-41-A1, REQ-40-A1, REQ-37-A1, REQ-41-A3, REQ-41-A7

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `HardFault and not SafetyStop and not FaultOff and (pre(machine_state) != 0 or PowerPress)` | `machine_state == 1` | 조건부 증명 |

### FLT-010 고장 중에 끄기

**When** `FaultOff`이면, 제어기는 헹구거나 식히지 않고 같은 주기에 `machine_state`를 0(꺼짐)으로 해야 한다

- **분류:** 안전 · 필수 · EARS 이벤트
- **근거:** 고장 난 기기를 바로 끌 수 있게 한다
- **검증:** 시험: 커피를 뽑은 뒤 고장 1부터 4까지 각각에서 전원 버튼을 누른 주기에 헹구지 않고 0이 나오고 고장 번호는 그대로 남는다. 끌 때 헹굼 중 유량이 0이면 31번째 주기에 꺼지고 3이 나온다. 만드는 중에 전원 버튼을 눌러 두었는데 고장이 나면 그 주기에 꺼진다
- **출처:** REQ-41-A5, REQ-37-A1, REQ-34, REQ-41-A7, REQ-40-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `FaultOff` | `machine_state == 0` | 조건부 증명 |

### FLT-011 고장 번호 1, 2, 3이면 모든 구동 멈춤

**While** `HardFault`인 동안, 제어기는 `heater_on`, `grinder_on`, `pump_on`, `unit_motor`, `valve_brew`, `valve_hot_water`, `valve_steam`, `valve_milk`를 모두 0으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 고장 난 채 데우거나 움직이거나 물과 스팀을 내보내지 않는다
- **검증:** 시험: 고장 1, 2, 3이 난 주기부터 해제할 때까지 여덟 출력이 모두 0이다
- **출처:** REQ-41, REQ-43-A4, REQ-41-A1, REQ-41-A4, REQ-37-A1, REQ-1-A3, REQ-41-A7

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `HardFault` | `heater_on == 0` | 조건부 증명 |
| C2 | `HardFault` | `grinder_on == 0 and pump_on == 0 and unit_motor == 0 and valve_brew == 0 and valve_hot_water == 0 and valve_steam == 0 and valve_milk == 0` | 조건부 증명 |

### FLT-012 해제했는데 뜨거우면 먼저 식히기

**When** `ReleaseHot`이면, 제어기는 같은 주기에 `service_state`를 5(식히는 중)로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 너무 뜨거운 보일러로 커피를 만들지 않게 한다
- **검증:** 시험: 과열을 130.0℃에서 해제한 주기에 5가 나오고 온수 밸브로 물이 나오며, 95.0℃가 된 주기에 준비가 된다. 95.0℃에서 해제하면 5가 나오지 않는다
- **출처:** REQ-41-A1, REQ-16, REQ-16-A2, REQ-30-A2, REQ-41-A7

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `ReleaseHot` | `service_state == 5` | 조건부 증명 |

### FLT-013 커피를 만들다 유닛이 걸리면 취소하고 준비로

**While** `LatteCooling`이 아닌 동안, **When** `JamCancel`이면, 제어기는 같은 주기에 `machine_state`를 `boiler_temp_dc`가 880(88.0℃) 이상이면 2(준비)로, 미만이면 1(예열 중)로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 커피만 막고 온수와 스팀은 바로 쓸 수 있게 한다
- **검증:** 시험: 압착 위치로 가다가 걸리면 261번째 주기에 4와 함께 88.0℃이면 2, 87.9℃이면 1이 나오고 `drink_type`은 0이다. 이어서 온수와 스팀 버튼을 누르면 동작하고 커피 버튼은 듣지 않는다
- **출처:** REQ-41-A2, REQ-43-A4, REQ-7-A1, REQ-41-A7

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `JamCancel and not LatteCooling and boiler_temp_dc >= 880` | `machine_state == 2` | 조건부 증명 |
| C2 | `JamCancel and not LatteCooling and boiler_temp_dc < 880` | `machine_state == 1` | 조건부 증명 |

### FLT-014 취소한 커피의 유닛 복귀를 기다리는지 기억

**While** `machine_state`가 0(꺼짐)이 아니고 `unit_at_home`이 0이며 `fault_code`가 4가 아닌데, 직전 주기의 `return_wait`이 1이거나, 직전 주기의 `phase`가 Idle이 아니고 `HardFault`인 동안, 제어기는 `return_wait`을 1로 하고, 그 밖의 경우에는 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 커피를 취소했으면 유닛이 원위치로 돌아온 뒤에 준비가 되게 한다
- **검증:** 시험: 추출 중에 난 고장을 해제하면 유닛이 돌아오는 동안 1이고 원위치 스위치가 1이 된 주기에 0이다
- **출처:** REQ-41-A1, REQ-41-A8

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `machine_state != 0 and unit_at_home == 0 and fault_code != 4 and (pre(return_wait) == 1 or (pre(phase) != 'Idle' and HardFault))` | `return_wait == 1` | 조건부 증명 |
| C2 | `not (machine_state != 0 and unit_at_home == 0 and fault_code != 4 and (pre(return_wait) == 1 or (pre(phase) != 'Idle' and HardFault)))` | `return_wait == 0` | 조건부 증명 |

### FLT-015 유닛이 원위치에 올 때까지 준비 미루기

**While** 직전 주기의 `machine_state`가 1(예열 중)이고 `return_wait`이 1이며, `PowerPress`와 `AutoOff`와 `WorkStop`과 `ReleaseHot`과 `StartHeated`가 모두 아닌 동안, **When** `boiler_temp_dc`가 930(93.0℃) 이상이면, 제어기는 `machine_state`를 1(예열 중)로 유지해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 만들던 커피의 찌꺼기를 떨어뜨리고 유닛이 돌아온 뒤에 준비로 알린다
- **검증:** 시험: 추출 중에 급수 이상이 나고 94.0℃에서 해제하면 유닛이 원위치 방향으로 돌고, 원위치 스위치가 1이 된 주기에 2가 나온다
- **출처:** REQ-41-A1, REQ-41-A7, REQ-41-A8

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(machine_state) == 1 and return_wait == 1 and not PowerPress and not AutoOff and not WorkStop and not ReleaseHot and not StartHeated and boiler_temp_dc >= 930` | `machine_state == 1` | 조건부 증명 |

### FLT-016 유닛을 보낼 위치

**While** `fault_code`가 0이고, `phase`가 Press이며 `unit_at_press`가 0인 동안, 제어기는 `unit_goal`을 1(압착 위치)로 하고, `fault_code`가 0이고 `unit_at_home`이 0이며 직전 주기의 `pump_off_ms`가 2000 ms 이상이고 `LatteKeep`이 아닌데 `machine_state`가 1 또는 2이거나 `service_state`가 0이 아니거나 `rinse`가 NoRinse가 아니거나 `phase`가 WaitHome 또는 Return이거나 `milk`가 Wash이면 2(원위치)로, 그 밖의 경우에는 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 압착 단계에서는 압착 위치로, 그 밖에는 켜자마자 유닛을 제자리로 보낸다. 고장이면 유닛을 움직이지 않는다
- **검증:** 시험: 유닛 걸림을 해제한 주기에 원위치가 아니면 원위치 방향 모터가 켜진다. 고장 번호가 0이 아닌 동안 모터는 멈춰 있다. 절전인 라떼에서 유닛 모터는 데우기와 우유 거품 동안 멈춰 있고, 히터가 켜져 있었으면 `milk_state`가 0이 된 주기부터 10주기 뒤에 원위치 방향으로 켜진다
- **출처:** REQ-54-A1, REQ-56, REQ-53-A1, REQ-4, REQ-6, REQ-7, REQ-1-A1, REQ-7-A3, REQ-10-A1, REQ-2-A4, REQ-18-A2, REQ-26-A1, REQ-33, REQ-38-A1, REQ-41, REQ-41-A2, REQ-41-A1, REQ-53-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `fault_code == 0 and phase == 'Press' and unit_at_press == 0` | `unit_goal == 1` | 조건부 증명 |
| C2 | `fault_code == 0 and unit_at_home == 0 and pre(pump_off_ms) >= ms(2000) and not LatteKeep and (machine_state in {1, 2} or service_state != 0 or rinse != 'NoRinse' or phase in {'WaitHome', 'Return'} or milk == 'Wash')` | `unit_goal == 2` | 조건부 증명 |
| C3 | `not (fault_code == 0 and phase == 'Press' and unit_at_press == 0) and not (fault_code == 0 and unit_at_home == 0 and pre(pump_off_ms) >= ms(2000) and not LatteKeep and (machine_state in {1, 2} or service_state != 0 or rinse != 'NoRinse' or phase in {'WaitHome', 'Return'} or milk == 'Wash'))` | `unit_goal == 0` | 조건부 증명 |

### FLT-017 통이 빠졌거나 절전으로 기다릴 때 유닛 이동 멈춤

**While** `BinPause`이거나 `MoveWait`인 동안, 제어기는 `unit_paused`를 1로 하고, 그 밖의 경우에는 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 커피를 만드는 중에 물받이나 찌꺼기통이 빠져 있거나, 통이 빠진 채 고장을 해제했으면 유닛을 멈춘다. 절전이면 히터가 꺼진 지 1초가 지난 뒤에 유닛을 돌리기 시작한다
- **검증:** 시험: 압착 위치로 가거나 커피 뒤 돌아오는 중에 물받이나 찌꺼기통을 뺀 주기에 모터가 멈추고 끼운 주기에 다시 켜진다. 절전이고 추출 뒤 압력을 빼는 동안 히터가 켜져 있었으면, 펌프가 멈춘 주기부터 21번째 주기에 히터가 꺼지고 31번째 주기에 원위치 방향으로 켜진다. 히터가 10주기 이상 꺼져 있었으면 21번째 주기에 켜진다. 유닛이 도는 중에 절전 스위치를 켜면 모터는 멈추지 않는다
- **출처:** REQ-54, REQ-56, REQ-52-A1, REQ-54-A1, REQ-54-A3, REQ-56-A1, REQ-20-A1, REQ-45-A3, REQ-24-A1, REQ-20-A3, REQ-18-A6, REQ-42-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `BinPause or MoveWait` | `unit_paused == 1` | 조건부 증명 |
| C2 | `not (BinPause or MoveWait)` | `unit_paused == 0` | 조건부 증명 |

### FLT-018 닿지 못하면 반대쪽으로 1초 빼기

**While** `BackStart`이거나, `SameMove`이고 직전 주기의 `unit_back`이 1이며 `BackEnd`가 아닌 동안, 제어기는 `unit_back`을 1로 하고, 그 밖의 경우에는 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 잠깐 걸린 유닛은 반대쪽으로 살짝 빼서 스스로 풀리게 한다
- **검증:** 시험: 8초 안에 닿지 않으면 81번째 주기부터 10주기 동안 반대쪽으로 돌고 91번째 주기부터 다시 목표 쪽으로 돈다. 80번째 주기 다음에 스위치가 1이면 빼지 않는다
- **출처:** REQ-38, REQ-38-A1, REQ-35-A3, REQ-40-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `BackStart or (SameMove and pre(unit_back) == 1 and not BackEnd)` | `unit_back == 1` | 조건부 증명 |
| C2 | `not (BackStart or (SameMove and pre(unit_back) == 1 and not BackEnd))` | `unit_back == 0` | 조건부 증명 |

### FLT-019 반대쪽으로 뺀 횟수 세기

**While** `SameMove`인 동안, 제어기는 `unit_tries`를 `BackStart`이면 직전 값에 1을 더한 값으로, 아니면 직전 값으로 하고, `SameMove`가 아니면 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 두 번 빼고 다시 보내도 닿지 않을 때만 걸림으로 본다
- **검증:** 시험: 두 번째 시도에서 닿으면 고장이 나지 않고 다음 이동은 처음부터 센다
- **출처:** REQ-38, REQ-39, REQ-38-A1, REQ-35-A3, REQ-40-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SameMove and BackStart` | `unit_tries == pre(unit_tries) + 1` | 조건부 증명 |
| C2 | `SameMove and not BackStart` | `unit_tries == pre(unit_tries)` | 조건부 증명 |
| C3 | `not SameMove` | `unit_tries == 0` | 조건부 증명 |

### FLT-020 유닛 걸림이면 커피와 유닛 멈춤

**While** `fault_code`가 4인 동안, 제어기는 `phase`를 Idle로, `grinder_on`과 `unit_motor`를 0으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 걸린 유닛을 움직이거나 그 위에 원두를 갈지 않는다
- **검증:** 시험: 4인 동안 그라인더와 유닛 모터가 돌지 않고, 히터는 92.0℃ 미만에서 켜지고 93.0℃에서 꺼진다
- **출처:** REQ-41, REQ-41-A2, REQ-7-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `fault_code == 4` | `phase == 'Idle' and grinder_on == 0 and unit_motor == 0` | 조건부 증명 |

### FLT-021 통이 빠진 채 해제하면 통을 끼울 때까지 유닛 멈춤

**While** `BrewHold`이고, `FaultClear`이거나 직전 주기의 `unit_hold`가 1인 동안, 제어기는 `machine_state`와 관계없이 `unit_hold`를 1로 하고, 그 밖의 경우에는 0으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 통을 빼고 걸린 유닛을 손보던 사람의 손이 다치거나 통이 없는 자리에 찌꺼기가 떨어지지 않게 한다
- **검증:** 시험: 유닛 걸림 뒤 찌꺼기통을 뺀 채 확인 버튼을 누르면 고장 번호는 0이 되고 유닛 모터는 멈춰 있다가, 통을 끼운 주기에 원위치 방향으로 켜진다. 멈춰 있는 동안 껐다 켜도 모터는 멈춰 있다
- **출처:** REQ-42-A3, REQ-41-A1, REQ-41-A2, REQ-24, REQ-41-A8

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `BrewHold and (FaultClear or pre(unit_hold) == 1)` | `unit_hold == 1` | 조건부 증명 |
| C2 | `not (BrewHold and (FaultClear or pre(unit_hold) == 1))` | `unit_hold == 0` | 조건부 증명 |

## 증명된 성질

| ID | 성질 | 식 | 판정 |
|---|---|---|---|
| FLT-P6 | 물받이나 찌꺼기통이 빠진 채 확인 버튼으로 고장 번호가 없어진 주기에는 유닛 모터가 돌지 않는다. 통이 빠져 있는 한 그 뒤에도 돌지 않는다 | `implies((tray_present == 0 or grounds_present == 0) and ((pre(fault_code) != 0 and fault_code == 0) or pre(unit_hold) == 1), unit_motor == 0)` | 증명됨 (1단계 귀납) |
| FLT-P1 | 고장 번호 1, 2, 3이 떠 있는 동안에는 히터, 그라인더, 펌프, 유닛 모터가 멈춰 있고 모든 밸브가 닫혀 있으며, 4가 떠 있는 동안에는 유닛 모터와 그라인더가 멈춰 있다. 이를 위해 내부 값은 늘 `StateOk`를 지킨다 | `implies(fault_code in {1, 2, 3}, heater_on + grinder_on + pump_on + unit_motor + valve_brew + valve_hot_water + valve_steam + valve_milk == 0) and implies(fault_code == 4, unit_motor == 0 and grinder_on == 0) and StateOk` | 증명됨 (2단계 귀납) |
| FLT-P2 | 펌프는 물이 전혀 흐르지 않는 채 3초를 넘겨 돌지 않는다. 이를 위해 내부 값은 늘 `StateOk`를 지킨다 | `implies(pump_on == 1, dry_ms < ms(3000)) and StateOk` | 증명됨 (2단계 귀납) |
| FLT-P3 | 떠 있던 고장 번호는 사람이 확인 버튼을 새로 눌러야만 없어진다 | `implies(pre(fault_code) != 0 and fault_code == 0, AckPress)` | 증명됨 (1단계 귀납) |
| FLT-P4 | 기기가 켜져 있는데 보일러 온도가 0.0℃ 이하이거나 145.0℃를 넘으면 고장 번호가 떠 있고, 만들던 커피가 유닛이 원위치에 오기 전에 끊겼는데 기기가 켜져 있으면 고장 번호가 떠 있다 | `implies(machine_state != 0 and (boiler_temp_dc <= 0 or boiler_temp_dc > 1450), fault_code != 0) and implies(pre(phase) != 'Idle' and phase == 'Idle' and machine_state != 0 and not (pre(phase) == 'Return' and unit_at_home == 1), fault_code != 0)` | 증명됨 (2단계 귀납) |
| FLT-P5 | 유닛 걸림은 같은 위치로 보내면서 반대쪽으로 두 번 뺀 뒤 다시 보냈는데도 닿지 않은 때에만 새로 뜬다 | `implies(fault_code == 4 and pre(fault_code) != 4, pre(unit_tries) == 2 and pre(unit_back) == 0 and ((pre(unit_goal) == 1 and unit_at_press == 0) or (pre(unit_goal) == 2 and unit_at_home == 0)))` | 증명됨 (1단계 귀납) |

## 확인한 상황

솔버가 조건마다 경계의 안팎을 골라 사람에게 보여 준 예입니다. 빌드할 때마다 계약이 지금도 같은 결과를 내는지 다시 증명합니다.

| ID | 상황 | 결과 | 사람 확인 |
|---|---|---|---|
| faults-S6001 | 전원 버튼 안 눌림, 보일러 160.1℃, 직전 주기에 상태 예열 중, 직전 주기에 고장 번호 없음 → 고장 번호 1(온도 센서) (`btn_power`=0, `boiler_temp_dc`=1601, `pre(machine_state)`=1, `pre(fault_code)`=0) | `fault_code`=1 | 확인 필요 |
| faults-S6002 | 전원 버튼 안 눌림, 보일러 0.0℃, 원위치 스위치 0, 직전 주기에 상태 꺼짐, 직전 주기에 고장 번호 없음, 직전 주기에 기억한 전원 버튼 안 눌림 → 고장 번호 없음 (`btn_power`=0, `boiler_temp_dc`=0, `unit_at_home`=0, `pre(machine_state)`=0, `pre(fault_code)`=0, `pre(power_seen)`=0) | `fault_code`=0 | 확인 필요 |
| faults-S6003 | 전원 버튼 눌림, 보일러 0.0℃, 원위치 스위치 0, 압착 위치 스위치 1, 확인 버튼 안 눌림, 직전 주기에 상태 꺼짐, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 기억한 전원 버튼 안 눌림, 직전 주기에 온수·스팀 상태 경과 299.901초 → 고장 번호 1(온도 센서) (`btn_power`=1, `boiler_temp_dc`=0, `unit_at_home`=0, `unit_at_press`=1, `btn_ack`=0, `pre(machine_state)`=0, `pre(fault_code)`=4, `pre(power_seen)`=0, `pre(service_ms)`=299901) | `fault_code`=1 | 확인 필요 |
| faults-S6004 | 전원 버튼 눌림, 보일러 0.0℃, 원위치 스위치 0, 확인 버튼 안 눌림, 직전 주기에 상태 꺼짐, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 기억한 전원 버튼 눌림 → 고장 번호 4(유닛 걸림) (`btn_power`=1, `boiler_temp_dc`=0, `unit_at_home`=0, `btn_ack`=0, `pre(machine_state)`=0, `pre(fault_code)`=4, `pre(power_seen)`=1) | `fault_code`=4 | 확인 필요 |
| faults-S6005 | 전원 버튼 눌림, 보일러 0.0℃, 원위치 스위치 1, 압착 위치 스위치 1, 직전 주기에 상태 꺼짐, 직전 주기에 고장 번호 없음, 직전 주기에 기억한 전원 버튼 안 눌림 → 고장 번호 없음 (`btn_power`=1, `boiler_temp_dc`=0, `unit_at_home`=1, `unit_at_press`=1, `pre(machine_state)`=0, `pre(fault_code)`=0, `pre(power_seen)`=0) | `fault_code`=0 | 확인 필요 |
| faults-S6006 | 전원 버튼 눌림, 보일러 0.0℃, 원위치 스위치 1, 압착 위치 스위치 0, 확인 버튼 눌림, 직전 주기에 상태 꺼짐, 직전 주기에 고장 번호 2(과열), 직전 주기에 기억한 전원 버튼 안 눌림, 직전 주기에 기억한 확인 버튼 안 눌림 → 고장 번호 1(온도 센서) (`btn_power`=1, `boiler_temp_dc`=0, `unit_at_home`=1, `unit_at_press`=0, `btn_ack`=1, `pre(machine_state)`=0, `pre(fault_code)`=2, `pre(power_seen)`=0, `pre(ack_seen)`=0) | `fault_code`=1 | 확인 필요 |
| faults-S6007 | 보일러 0.0℃, 직전 주기에 상태 예열 중, 직전 주기에 고장 번호 1(온도 센서) → 고장 번호 1(온도 센서) (`boiler_temp_dc`=0, `pre(machine_state)`=1, `pre(fault_code)`=1) | `fault_code`=1 | 확인 필요 |
| faults-S6008 | 보일러 160.1℃, 확인 버튼 눌림, 직전 주기에 상태 예열 중, 직전 주기에 고장 번호 2(과열), 직전 주기에 기억한 확인 버튼 안 눌림 → 고장 번호 2(과열) (`boiler_temp_dc`=1601, `btn_ack`=1, `pre(machine_state)`=1, `pre(fault_code)`=2, `pre(ack_seen)`=0) | `fault_code`=2 | 확인 필요 |
| faults-S6009 | 보일러 0.0℃, 확인 버튼 안 눌림, 직전 주기에 상태 예열 중, 직전 주기에 고장 번호 2(과열), 직전 주기에 기억한 확인 버튼 안 눌림 → 고장 번호 2(과열) (`boiler_temp_dc`=0, `btn_ack`=0, `pre(machine_state)`=1, `pre(fault_code)`=2, `pre(ack_seen)`=0) | `fault_code`=2 | 확인 필요 |
| faults-S6010 | 보일러 0.0℃, 확인 버튼 눌림, 직전 주기에 상태 예열 중, 직전 주기에 고장 번호 2(과열), 직전 주기에 기억한 확인 버튼 눌림 → 고장 번호 2(과열) (`boiler_temp_dc`=0, `btn_ack`=1, `pre(machine_state)`=1, `pre(fault_code)`=2, `pre(ack_seen)`=1) | `fault_code`=2 | 확인 필요 |
| faults-S6011 | 보일러 160.0℃, 직전 주기에 온수·스팀 상태 식히는 중 → 고장 번호 2(과열) (`boiler_temp_dc`=1600, `pre(service_state)`=5) | `fault_code`=2 | 확인 필요 |
| faults-S6012 | 전원 버튼 안 눌림, 보일러 145.1℃, 원위치 스위치 0, 확인 버튼 안 눌림, 직전 주기에 상태 예열 중, 직전 주기에 이번 유닛 동작 시간 7.9초, 직전 주기에 반대쪽으로 뺀 횟수 2번, 직전 주기에 유닛을 멈춰 둠 아님 → 고장 번호 2(과열) (`btn_power`=0, `boiler_temp_dc`=1451, `unit_at_home`=0, `btn_ack`=0, `pre(machine_state)`=1, `pre(move_ms)`=7900, `pre(unit_tries)`=2, `pre(unit_paused)`=0) | `fault_code`=2 | 확인 필요 |
| faults-S6013 | 전원 버튼 안 눌림, 보일러 160.0℃, 원위치 스위치 0, 확인 버튼 눌림, 직전 주기에 상태 꺼짐, 직전 주기에 고장 번호 1(온도 센서), 직전 주기에 기억한 전원 버튼 안 눌림, 직전 주기에 기억한 확인 버튼 안 눌림 → 고장 번호 없음 (`btn_power`=0, `boiler_temp_dc`=1600, `unit_at_home`=0, `btn_ack`=1, `pre(machine_state)`=0, `pre(fault_code)`=1, `pre(power_seen)`=0, `pre(ack_seen)`=0) | `fault_code`=0 | 확인 필요 |
| faults-S6014 | 전원 버튼 눌림, 보일러 160.0℃, 원위치 스위치 0, 압착 위치 스위치 1, 확인 버튼 안 눌림, 직전 주기에 상태 꺼짐, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 기억한 전원 버튼 안 눌림 → 고장 번호 2(과열) (`btn_power`=1, `boiler_temp_dc`=1600, `unit_at_home`=0, `unit_at_press`=1, `btn_ack`=0, `pre(machine_state)`=0, `pre(fault_code)`=4, `pre(power_seen)`=0) | `fault_code`=2 | 확인 필요 |
| faults-S6015 | 전원 버튼 눌림, 보일러 160.0℃, 원위치 스위치 0, 확인 버튼 안 눌림, 직전 주기에 상태 꺼짐, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 기억한 전원 버튼 눌림, 직전 주기에 기억한 확인 버튼 안 눌림 → 고장 번호 4(유닛 걸림) (`btn_power`=1, `boiler_temp_dc`=1600, `unit_at_home`=0, `btn_ack`=0, `pre(machine_state)`=0, `pre(fault_code)`=4, `pre(power_seen)`=1, `pre(ack_seen)`=0) | `fault_code`=4 | 확인 필요 |
| faults-S6016 | 전원 버튼 눌림, 보일러 160.0℃, 원위치 스위치 1, 압착 위치 스위치 1, 확인 버튼 눌림, 직전 주기에 상태 꺼짐, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 기억한 전원 버튼 안 눌림, 직전 주기에 기억한 확인 버튼 안 눌림 → 고장 번호 없음 (`btn_power`=1, `boiler_temp_dc`=1600, `unit_at_home`=1, `unit_at_press`=1, `btn_ack`=1, `pre(machine_state)`=0, `pre(fault_code)`=4, `pre(power_seen)`=0, `pre(ack_seen)`=0) | `fault_code`=0 | 확인 필요 |
| faults-S6017 | 전원 버튼 눌림, 보일러 160.0℃, 원위치 스위치 1, 확인 버튼 눌림, 상태 예열 중, 직전 주기에 고장 번호 1(온도 센서), 직전 주기에 기억한 전원 버튼 안 눌림, 직전 주기에 기억한 확인 버튼 안 눌림 → 고장 번호 2(과열) (`btn_power`=1, `boiler_temp_dc`=1600, `unit_at_home`=1, `btn_ack`=1, `machine_state`=1, `pre(fault_code)`=1, `pre(power_seen)`=0, `pre(ack_seen)`=0) | `fault_code`=2 | 확인 필요 |
| faults-S6018 | 보일러 159.9℃, 확인 버튼 안 눌림, 직전 주기에 상태 예열 중, 직전 주기에 고장 번호 1(온도 센서), 직전 주기에 기억한 확인 버튼 안 눌림 → 고장 번호 1(온도 센서) (`boiler_temp_dc`=1599, `btn_ack`=0, `pre(machine_state)`=1, `pre(fault_code)`=1, `pre(ack_seen)`=0) | `fault_code`=1 | 확인 필요 |
| faults-S6019 | 보일러 159.9℃, 확인 버튼 눌림, 직전 주기에 상태 예열 중, 직전 주기에 고장 번호 2(과열), 직전 주기에 기억한 확인 버튼 안 눌림 → 고장 번호 2(과열) (`boiler_temp_dc`=1599, `btn_ack`=1, `pre(machine_state)`=1, `pre(fault_code)`=2, `pre(ack_seen)`=0) | `fault_code`=2 | 확인 필요 |
| faults-S6020 | 보일러 159.9℃, 확인 버튼 눌림, 직전 주기에 상태 예열 중, 직전 주기에 고장 번호 3(급수 이상), 직전 주기에 기억한 확인 버튼 눌림 → 고장 번호 3(급수 이상) (`boiler_temp_dc`=1599, `btn_ack`=1, `pre(machine_state)`=1, `pre(fault_code)`=3, `pre(ack_seen)`=1) | `fault_code`=3 | 확인 필요 |
| faults-S6021 | 전원 버튼 안 눌림, 보일러 145.0℃, 이번 0.1초 유량 0.0mL, 원위치 스위치 0, 확인 버튼 안 눌림, 직전 주기에 이번 유닛 동작 시간 7.9초, 직전 주기에 반대쪽으로 뺀 횟수 2번, 직전 주기에 물이 안 흐른 시간 2.9초 → 고장 번호 3(급수 이상) (`btn_power`=0, `boiler_temp_dc`=1450, `flow_dml`=0, `unit_at_home`=0, `btn_ack`=0, `pre(move_ms)`=7900, `pre(unit_tries)`=2, `pre(dry_ms)`=2900) | `fault_code`=3 | 확인 필요 |
| faults-S6022 | 보일러 160.1℃, 이번 0.1초 유량 0.0mL, 직전 주기에 물이 안 흐른 시간 2.9초 → 고장 번호 1(온도 센서) (`boiler_temp_dc`=1601, `flow_dml`=0, `pre(dry_ms)`=2900) | `fault_code`=1 | 확인 필요 |
| faults-S6023 | 보일러 0.1℃, 이번 0.1초 유량 0.0mL, 확인 버튼 안 눌림, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 물이 안 흐른 시간 2.9초 → 고장 번호 3(급수 이상) (`boiler_temp_dc`=1, `flow_dml`=0, `btn_ack`=0, `pre(fault_code)`=4, `pre(dry_ms)`=2900) | `fault_code`=3 | 확인 필요 |
| faults-S6024 | 보일러 0.0℃, 이번 0.1초 유량 0.0mL, 직전 주기에 물이 안 흐른 시간 2.9초 → 고장 번호 1(온도 센서) (`boiler_temp_dc`=0, `flow_dml`=0, `pre(dry_ms)`=2900) | `fault_code`=1 | 확인 필요 |
| faults-S6025 | 보일러 145.1℃, 이번 0.1초 유량 0.0mL, 직전 주기에 물이 안 흐른 시간 2.9초 → 고장 번호 2(과열) (`boiler_temp_dc`=1451, `flow_dml`=0, `pre(dry_ms)`=2900) | `fault_code`=2 | 확인 필요 |
| faults-S6026 | 보일러 160.0℃, 이번 0.1초 유량 0.0mL, 직전 주기에 물이 안 흐른 시간 2.9초 → 고장 번호 2(과열) (`boiler_temp_dc`=1600, `flow_dml`=0, `pre(dry_ms)`=2900) | `fault_code`=2 | 확인 필요 |
| faults-S6027 | 보일러 0.1℃, 이번 0.1초 유량 0.1mL, 원위치 스위치 0, 확인 버튼 안 눌림, 직전 주기에 이번 유닛 동작 시간 7.9초, 직전 주기에 반대쪽으로 뺀 횟수 2번, 직전 주기에 물이 안 흐른 시간 2.9초, 직전 주기에 유닛을 멈춰 둠 아님 → 고장 번호 4(유닛 걸림) (`boiler_temp_dc`=1, `flow_dml`=1, `unit_at_home`=0, `btn_ack`=0, `pre(move_ms)`=7900, `pre(unit_tries)`=2, `pre(dry_ms)`=2900, `pre(unit_paused)`=0) | `fault_code`=4 | 확인 필요 |
| faults-S6028 | 보일러 145.0℃, 이번 0.1초 유량 0.0mL, 원위치 스위치 0, 직전 주기에 이번 유닛 동작 시간 7.9초, 직전 주기에 반대쪽으로 뺀 횟수 2번, 직전 주기에 물이 안 흐른 시간 2.899초, 직전 주기에 유닛을 멈춰 둠 아님 → 고장 번호 4(유닛 걸림) (`boiler_temp_dc`=1450, `flow_dml`=0, `unit_at_home`=0, `pre(move_ms)`=7900, `pre(unit_tries)`=2, `pre(dry_ms)`=2899, `pre(unit_paused)`=0) | `fault_code`=4 | 확인 필요 |
| faults-S6029 | 전원 버튼 안 눌림, 보일러 145.0℃, 원위치 스위치 0, 직전 주기에 상태 예열 중, 직전 주기에 이번 유닛 동작 시간 7.9초, 직전 주기에 반대쪽으로 뺀 횟수 2번, 직전 주기에 유닛을 멈춰 둠 아님 → 고장 번호 4(유닛 걸림) (`btn_power`=0, `boiler_temp_dc`=1450, `unit_at_home`=0, `pre(machine_state)`=1, `pre(move_ms)`=7900, `pre(unit_tries)`=2, `pre(unit_paused)`=0) | `fault_code`=4 | 확인 필요 |
| faults-S6030 | 보일러 0.0℃, 원위치 스위치 0, 직전 주기에 이번 유닛 동작 시간 7.9초, 직전 주기에 반대쪽으로 뺀 횟수 2번, 직전 주기에 물이 안 흐른 시간 0.1초 → 고장 번호 1(온도 센서) (`boiler_temp_dc`=0, `unit_at_home`=0, `pre(move_ms)`=7900, `pre(unit_tries)`=2, `pre(dry_ms)`=100) | `fault_code`=1 | 확인 필요 |
| faults-S6031 | 보일러 160.1℃, 원위치 스위치 0, 직전 주기에 이번 유닛 동작 시간 7.9초, 직전 주기에 반대쪽으로 뺀 횟수 2번, 직전 주기에 물이 안 흐른 시간 0.1초 → 고장 번호 1(온도 센서) (`boiler_temp_dc`=1601, `unit_at_home`=0, `pre(move_ms)`=7900, `pre(unit_tries)`=2, `pre(dry_ms)`=100) | `fault_code`=1 | 확인 필요 |
| faults-S6032 | 보일러 160.0℃, 원위치 스위치 0, 직전 주기에 이번 유닛 동작 시간 7.9초, 직전 주기에 반대쪽으로 뺀 횟수 2번, 직전 주기에 물이 안 흐른 시간 0.1초 → 고장 번호 2(과열) (`boiler_temp_dc`=1600, `unit_at_home`=0, `pre(move_ms)`=7900, `pre(unit_tries)`=2, `pre(dry_ms)`=100) | `fault_code`=2 | 확인 필요 |
| faults-S6033 | 원위치 스위치 0, 온수·스팀 상태 스팀 데우는 중, 직전 주기에 이번 유닛 동작 시간 7.9초, 직전 주기에 반대쪽으로 뺀 횟수 1번, 직전 주기에 유닛을 멈춰 둠 아님 → 고장 번호 없음 (`unit_at_home`=0, `service_state`=2, `pre(move_ms)`=7900, `pre(unit_tries)`=1, `pre(unit_paused)`=0) | `fault_code`=0 | 확인 필요 |
| faults-S6034 | 유닛 모터 압착 방향, 직전 주기에 이번 유닛 동작 시간 7.9초, 직전 주기에 유닛 목표 압착 위치, 직전 주기에 반대쪽으로 뺀 횟수 2번 → 고장 번호 없음 (`unit_motor`=1, `pre(move_ms)`=7900, `pre(unit_goal)`=1, `pre(unit_tries)`=2) | `fault_code`=0 | 확인 필요 |
| faults-S6035 | 원위치 스위치 0, 히터 켜짐, 직전 주기에 온수·스팀 상태 식히는 중, 직전 주기에 이번 유닛 동작 시간 7.899초, 직전 주기에 반대쪽으로 뺀 횟수 2번, 직전 주기에 유닛을 멈춰 둠 아님 → 고장 번호 없음 (`unit_at_home`=0, `heater_on`=1, `pre(service_state)`=5, `pre(move_ms)`=7899, `pre(unit_tries)`=2, `pre(unit_paused)`=0) | `fault_code`=0 | 확인 필요 |
| faults-S6036 | 보일러 87.9℃, 압착 위치 스위치 0, 직전 주기에 이번 유닛 동작 시간 7.9초, 직전 주기에 유닛 목표 압착 위치, 직전 주기에 반대쪽으로 뺀 횟수 2번, 직전 주기에 유닛을 멈춰 둠 아님 → 고장 번호 4(유닛 걸림) (`boiler_temp_dc`=879, `unit_at_press`=0, `pre(move_ms)`=7900, `pre(unit_goal)`=1, `pre(unit_tries)`=2, `pre(unit_paused)`=0) | `fault_code`=4 | 확인 필요 |
| faults-S6037 | 원위치 스위치 1, 히터 켜짐, 직전 주기에 이번 유닛 동작 시간 7.9초, 직전 주기에 반대쪽으로 뺀 횟수 2번, 직전 주기에 쌓인 잔 수 10잔, 직전 주기에 유닛을 멈춰 둠 아님 → 고장 번호 없음 (`unit_at_home`=1, `heater_on`=1, `pre(move_ms)`=7900, `pre(unit_tries)`=2, `pre(grounds_count)`=10, `pre(unit_paused)`=0) | `fault_code`=0 | 확인 필요 |
| faults-S6038 | 압착 위치 스위치 1, 아메리카노 온수 추출 끝나기를 기다림, 직전 주기에 이번 유닛 동작 시간 7.9초, 직전 주기에 반대쪽으로 뺀 횟수 2번, 직전 주기에 유닛을 멈춰 둠 아님 → 고장 번호 없음 (`unit_at_press`=1, `pour`=Wait, `pre(move_ms)`=7900, `pre(unit_tries)`=2, `pre(unit_paused)`=0) | `fault_code`=0 | 확인 필요 |
| faults-S6039 | 보일러 0.0℃, 확인 버튼 눌림, 직전 주기에 고장 번호 1(온도 센서), 직전 주기에 기억한 확인 버튼 안 눌림 → 고장 번호 1(온도 센서) (`boiler_temp_dc`=0, `btn_ack`=1, `pre(fault_code)`=1, `pre(ack_seen)`=0) | `fault_code`=1 | 확인 필요 |
| faults-S6040 | 보일러 0.1℃, 확인 버튼 눌림, 직전 주기에 고장 번호 1(온도 센서), 직전 주기에 기억한 확인 버튼 안 눌림 → 고장 번호 없음 (`boiler_temp_dc`=1, `btn_ack`=1, `pre(fault_code)`=1, `pre(ack_seen)`=0) | `fault_code`=0 | 확인 필요 |
| faults-S6041 | 보일러 160.1℃, 확인 버튼 눌림, 직전 주기에 고장 번호 1(온도 센서), 직전 주기에 기억한 확인 버튼 안 눌림 → 고장 번호 1(온도 센서) (`boiler_temp_dc`=1601, `btn_ack`=1, `pre(fault_code)`=1, `pre(ack_seen)`=0) | `fault_code`=1 | 확인 필요 |
| faults-S6042 | 보일러 130.1℃, 확인 버튼 눌림, 직전 주기에 고장 번호 2(과열), 직전 주기에 기억한 확인 버튼 안 눌림 → 고장 번호 2(과열) (`boiler_temp_dc`=1301, `btn_ack`=1, `pre(fault_code)`=2, `pre(ack_seen)`=0) | `fault_code`=2 | 확인 필요 |
| faults-S6043 | 보일러 130.0℃, 확인 버튼 눌림, 직전 주기에 고장 번호 2(과열), 직전 주기에 기억한 확인 버튼 안 눌림 → 고장 번호 없음 (`boiler_temp_dc`=1300, `btn_ack`=1, `pre(fault_code)`=2, `pre(ack_seen)`=0) | `fault_code`=0 | 확인 필요 |
| faults-S6044 | 전원 버튼 안 눌림, 확인 버튼 안 눌림, 직전 주기에 상태 꺼짐, 직전 주기에 고장 번호 3(급수 이상) → 고장 번호 3(급수 이상) (`btn_power`=0, `btn_ack`=0, `pre(machine_state)`=0, `pre(fault_code)`=3) | `fault_code`=3 | 확인 필요 |
| faults-S6045 | 보일러 0.1℃, 이번 0.1초 유량 0.1mL, 확인 버튼 눌림, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 기억한 확인 버튼 눌림, 직전 주기에 물이 안 흐른 시간 2.9초 → 고장 번호 4(유닛 걸림) (`boiler_temp_dc`=1, `flow_dml`=1, `btn_ack`=1, `pre(fault_code)`=4, `pre(ack_seen)`=1, `pre(dry_ms)`=2900) | `fault_code`=4 | 확인 필요 |
| faults-S6046 | 전원 버튼 안 눌림, 보일러 0.0℃, 확인 버튼 안 눌림, 직전 주기에 상태 예열 중, 직전 주기에 고장 번호 4(유닛 걸림) → 고장 번호 1(온도 센서) (`btn_power`=0, `boiler_temp_dc`=0, `btn_ack`=0, `pre(machine_state)`=1, `pre(fault_code)`=4) | `fault_code`=1 | 확인 필요 |
| faults-S6047 | 전원 버튼 눌림, 보일러 160.1℃, 원위치 스위치 1, 압착 위치 스위치 0, 확인 버튼 안 눌림, 직전 주기에 상태 꺼짐, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 기억한 전원 버튼 안 눌림 → 고장 번호 1(온도 센서) (`btn_power`=1, `boiler_temp_dc`=1601, `unit_at_home`=1, `unit_at_press`=0, `btn_ack`=0, `pre(machine_state)`=0, `pre(fault_code)`=4, `pre(power_seen)`=0) | `fault_code`=1 | 확인 필요 |
| faults-S6048 | 전원 버튼 안 눌림, 보일러 0.0℃, 원위치 스위치 0, 확인 버튼 안 눌림, 직전 주기에 상태 꺼짐, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 기억한 전원 버튼 안 눌림 → 고장 번호 4(유닛 걸림) (`btn_power`=0, `boiler_temp_dc`=0, `unit_at_home`=0, `btn_ack`=0, `pre(machine_state)`=0, `pre(fault_code)`=4, `pre(power_seen)`=0) | `fault_code`=4 | 확인 필요 |
| faults-S6049 | 전원 버튼 눌림, 보일러 0.0℃, 원위치 스위치 1, 압착 위치 스위치 1, 확인 버튼 안 눌림, 직전 주기에 상태 꺼짐, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 기억한 전원 버튼 안 눌림 → 고장 번호 4(유닛 걸림) (`btn_power`=1, `boiler_temp_dc`=0, `unit_at_home`=1, `unit_at_press`=1, `btn_ack`=0, `pre(machine_state)`=0, `pre(fault_code)`=4, `pre(power_seen)`=0) | `fault_code`=4 | 확인 필요 |
| faults-S6050 | 전원 버튼 눌림, 보일러 0.0℃, 원위치 스위치 0, 확인 버튼 안 눌림, 직전 주기에 상태 꺼짐, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 기억한 전원 버튼 안 눌림, 직전 주기에 온수·스팀 상태 경과 299.901초 → 고장 번호 1(온도 센서) (`btn_power`=1, `boiler_temp_dc`=0, `unit_at_home`=0, `btn_ack`=0, `pre(machine_state)`=0, `pre(fault_code)`=4, `pre(power_seen)`=0, `pre(service_ms)`=299901) | `fault_code`=1 | 확인 필요 |
| faults-S6051 | 보일러 145.0℃, 이번 0.1초 유량 0.0mL, 확인 버튼 안 눌림, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 물이 안 흐른 시간 2.899초 → 고장 번호 4(유닛 걸림) (`boiler_temp_dc`=1450, `flow_dml`=0, `btn_ack`=0, `pre(fault_code)`=4, `pre(dry_ms)`=2899) | `fault_code`=4 | 확인 필요 |
| faults-S6052 | 보일러 145.1℃, 이번 0.1초 유량 1.0mL, 확인 버튼 안 눌림, 직전 주기에 상태 동작 중, 직전 주기에 고장 번호 4(유닛 걸림) → 고장 번호 2(과열) (`boiler_temp_dc`=1451, `flow_dml`=10, `btn_ack`=0, `pre(machine_state)`=3, `pre(fault_code)`=4) | `fault_code`=2 | 확인 필요 |
| faults-S6053 | 보일러 87.9℃, 압착 위치 스위치 0, 상태 꺼짐, 직전 주기에 유닛 목표 압착 위치 → 그라인더 정지, 유닛 모터 정지, 고장 번호 4(유닛 걸림), 단계 만들지 않음 (`boiler_temp_dc`=879, `unit_at_press`=0, `machine_state`=0, `pre(unit_goal)`=1) | `grinder_on`=0, `unit_motor`=0, `fault_code`=4, `phase`=Idle | 확인 필요 |
| faults-S6054 | 보일러 130.0℃, 이번 0.1초 유량 0.0mL, 직전 주기에 물이 안 흐른 시간 2.9초 → 유닛 모터 정지, 고장 번호 3(급수 이상) (`boiler_temp_dc`=1300, `flow_dml`=0, `pre(dry_ms)`=2900) | `unit_motor`=0, `fault_code`=3 | 확인 필요 |
| faults-S6055 | 단계 압착 위치로 이동, 반대쪽으로 빼는 중 예, 직전 주기에 이번 유닛 동작 시간 7.9초, 직전 주기에 반대쪽으로 뺀 횟수 1번 → 유닛 목표 압착 위치, 반대쪽으로 뺀 횟수 2번 (`phase`=Press, `unit_back`=1, `pre(move_ms)`=7900, `pre(unit_tries)`=1) | `unit_goal`=1, `unit_tries`=2 | 확인 필요 |
| faults-S6056 | 단계 추출, 직전 주기에 이번 유닛 동작 시간 7.9초, 직전 주기에 유닛 목표 없음 → 유닛 목표 없음, 반대쪽으로 뺀 횟수 0번 (`phase`=Brew, `pre(move_ms)`=7900, `pre(unit_goal)`=0) | `unit_goal`=0, `unit_tries`=0 | 확인 필요 |
| faults-S6057 | 단계 압착 위치로 이동, 반대쪽으로 빼는 중 아님, 유닛을 멈춰 둠 예, 직전 주기에 이번 유닛 동작 시간 7.9초, 직전 주기에 반대쪽으로 뺀 횟수 1번, 직전 주기에 유닛을 멈춰 둠 아님 → 유닛 목표 압착 위치, 반대쪽으로 뺀 횟수 0번 (`phase`=Press, `unit_back`=0, `unit_paused`=1, `pre(move_ms)`=7900, `pre(unit_tries)`=1, `pre(unit_paused)`=0) | `unit_goal`=1, `unit_tries`=0 | 확인 필요 |
| faults-S6058 | 단계 압착 위치로 이동, 직전 주기에 이번 유닛 동작 시간 7.899초, 직전 주기에 유닛 목표 압착 위치, 직전 주기에 반대쪽으로 뺀 횟수 1번, 직전 주기에 유닛을 멈춰 둠 아님 → 유닛 목표 압착 위치, 반대쪽으로 뺀 횟수 1번 (`phase`=Press, `pre(move_ms)`=7899, `pre(unit_goal)`=1, `pre(unit_tries)`=1, `pre(unit_paused)`=0) | `unit_goal`=1, `unit_tries`=1 | 확인 필요 |
| faults-S6059 | 단계 만들지 않음, 직전 주기에 이번 유닛 동작 시간 0.1초, 직전 주기에 유닛 목표 없음, 직전 주기에 추출이 멈춘 시간 1.999초 → 유닛 목표 없음, 반대쪽으로 뺀 횟수 0번 (`phase`=Idle, `pre(move_ms)`=100, `pre(unit_goal)`=0, `pre(pump_off_ms)`=1999) | `unit_goal`=0, `unit_tries`=0 | 확인 필요 |
| faults-S6060 | 단계 압착 위치로 이동, 유닛을 멈춰 둠 예, 직전 주기에 이번 유닛 동작 시간 0.1초, 직전 주기에 유닛 목표 원위치, 직전 주기에 반대쪽으로 뺀 횟수 1번 → 유닛 목표 압착 위치, 반대쪽으로 뺀 횟수 0번 (`phase`=Press, `unit_paused`=1, `pre(move_ms)`=100, `pre(unit_goal)`=2, `pre(unit_tries)`=1) | `unit_goal`=1, `unit_tries`=0 | 확인 필요 |
| faults-S6061 | 보일러 94.9℃, 이번 0.1초 유량 0.0mL, 압착 위치 스위치 1, 물 보충 표시 켜짐, 직전 주기에 고장 번호 없음, 직전 주기에 반대쪽으로 뺀 횟수 1번, 직전 주기에 기억한 전원 버튼 안 눌림, 직전 주기에 온수·스팀 상태 경과 299.9초, 직전 주기에 물이 안 흐른 시간 2.9초, 직전 주기에 켠 뒤로 준비가 된 적 있음, 직전 주기에 쓰지 않은 시간 1799.9초 → 상태 예열 중, 고장 번호 3(급수 이상) (`boiler_temp_dc`=949, `flow_dml`=0, `unit_at_press`=1, `need_water`=1, `pre(fault_code)`=0, `pre(unit_tries)`=1, `pre(power_seen)`=0, `pre(service_ms)`=299900, `pre(dry_ms)`=2900, `pre(ready_seen)`=1, `pre(idle_ms)`=1799900) | `machine_state`=1, `fault_code`=3 | 확인 필요 |
| faults-S6062 | 전원 버튼 눌림, 보일러 95.1℃, 확인 버튼 안 눌림, 켠 뒤로 준비가 된 적 있음, 직전 주기에 온수·스팀 상태 없음, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 기억한 확인 버튼 안 눌림, 직전 주기에 헹굼 단계 관계없음, 직전 주기에 켠 뒤로 준비가 된 적 없음, 직전 주기에 쓰지 않은 시간 1799.9초 → 상태 준비, 온수·스팀 상태 없음, 고장 번호 4(유닛 걸림) (`btn_power`=1, `boiler_temp_dc`=951, `btn_ack`=0, `ready_seen`=1, `pre(service_state)`=0, `pre(fault_code)`=4, `pre(ack_seen)`=0, `pre(rinse)`=NoRinse, `pre(ready_seen)`=0, `pre(idle_ms)`=1799900) | `machine_state`=2, `service_state`=0, `fault_code`=4 | 확인 필요 |
| faults-S6063 | 보일러 0.0℃, 원위치 스위치 1, 물 보충 표시 켜짐, 직전 주기에 온수·스팀 상태 스팀 데우는 중, 직전 주기에 고장 번호 없음, 직전 주기에 온수·스팀 상태 경과 299.899초 → 상태 예열 중, 고장 번호 1(온도 센서) (`boiler_temp_dc`=0, `unit_at_home`=1, `need_water`=1, `pre(service_state)`=2, `pre(fault_code)`=0, `pre(service_ms)`=299899) | `machine_state`=1, `fault_code`=1 | 확인 필요 |
| faults-S6064 | 전원 버튼 안 눌림, 보일러 0.0℃, 압착 위치 스위치 0, 직전 주기에 온수·스팀 상태 스팀 데우는 중, 직전 주기에 온수·스팀 상태 경과 299.9초 → 상태 꺼짐, 고장 번호 1(온도 센서) (`btn_power`=0, `boiler_temp_dc`=0, `unit_at_press`=0, `pre(service_state)`=2, `pre(service_ms)`=299900) | `machine_state`=0, `fault_code`=1 | 확인 필요 |
| faults-S6065 | 전원 버튼 눌림, 보일러 160.1℃, 압착 위치 스위치 0, 직전 주기에 상태 예열 중, 직전 주기에 고장 번호 없음, 직전 주기에 반대쪽으로 뺀 횟수 1번, 직전 주기에 기억한 전원 버튼 안 눌림 → 상태 꺼짐, 고장 번호 1(온도 센서) (`btn_power`=1, `boiler_temp_dc`=1601, `unit_at_press`=0, `pre(machine_state)`=1, `pre(fault_code)`=0, `pre(unit_tries)`=1, `pre(power_seen)`=0) | `machine_state`=0, `fault_code`=1 | 확인 필요 |
| faults-S6066 | 전원 버튼 안 눌림, 보일러 145.0℃, 압착 위치 스위치 0, 확인 버튼 눌림, 직전 주기에 상태 예열 중, 직전 주기에 고장 번호 1(온도 센서), 직전 주기에 기억한 확인 버튼 눌림, 직전 주기에 켠 뒤로 준비가 된 적 있음, 직전 주기에 쓰지 않은 시간 1799.9초 → 상태 꺼짐, 고장 번호 1(온도 센서) (`btn_power`=0, `boiler_temp_dc`=1450, `unit_at_press`=0, `btn_ack`=1, `pre(machine_state)`=1, `pre(fault_code)`=1, `pre(ack_seen)`=1, `pre(ready_seen)`=1, `pre(idle_ms)`=1799900) | `machine_state`=0, `fault_code`=1 | 확인 필요 |
| faults-S6067 | 전원 버튼 안 눌림, 보일러 0.0℃, 압착 위치 스위치 0, 스팀 버튼 눌림, 켠 뒤로 준비가 된 적 없음, 직전 주기에 상태 준비, 직전 주기에 기억한 스팀 버튼 안 눌림 → 상태 꺼짐, 고장 번호 1(온도 센서) (`btn_power`=0, `boiler_temp_dc`=0, `unit_at_press`=0, `btn_steam`=1, `ready_seen`=0, `pre(machine_state)`=2, `pre(steam_seen)`=0) | `machine_state`=0, `fault_code`=1 | 확인 필요 |
| faults-S6069 | 보일러 145.1℃, 물 보충 표시 켜짐, 직전 주기에 상태 예열 중, 직전 주기에 고장 번호 없음, 직전 주기에 반대쪽으로 뺀 횟수 1번, 직전 주기에 켠 뒤로 준비가 된 적 있음, 직전 주기에 쓰지 않은 시간 1799.9초 → 상태 예열 중, 고장 번호 2(과열) (`boiler_temp_dc`=1451, `need_water`=1, `pre(machine_state)`=1, `pre(fault_code)`=0, `pre(unit_tries)`=1, `pre(ready_seen)`=1, `pre(idle_ms)`=1799899) | `machine_state`=1, `fault_code`=2 | 확인 필요 |
| faults-S6070 | 전원 버튼 안 눌림, 보일러 160.0℃, 압착 위치 스위치 0, 켠 뒤로 준비가 된 적 없음, 직전 주기에 온수·스팀 상태 없음, 직전 주기에 반대쪽으로 뺀 횟수 1번, 직전 주기에 물이 안 흐른 시간 0.1초, 직전 주기에 유닛을 멈춰 둠 아님 (우유 단계나 우유 세척 중 아님) → 상태 꺼짐, 고장 번호 2(과열) (`btn_power`=0, `boiler_temp_dc`=1600, `unit_at_press`=0, `ready_seen`=0, `pre(service_state)`=0, `pre(unit_tries)`=1, `pre(dry_ms)`=100, `pre(unit_paused)`=0, `pre(milk)`=NoMilk) | `machine_state`=0, `fault_code`=2 | 확인 필요 |
| faults-S6071 | 전원 버튼 안 눌림, 보일러 0.0℃, 압착 위치 스위치 0, 직전 주기에 헹굼 단계 끄기 전에 기다림 → 상태 꺼짐, 고장 번호 1(온도 센서) (`btn_power`=0, `boiler_temp_dc`=0, `unit_at_press`=0, `pre(rinse)`=OffWait) | `machine_state`=0, `fault_code`=1 | 확인 필요 |
| faults-S6072 | 전원 버튼 안 눌림, 보일러 0.0℃, 압착 위치 스위치 0, 직전 주기에 헹굼 단계 끄기 전에 헹구는 중 → 상태 꺼짐, 고장 번호 1(온도 센서) (`btn_power`=0, `boiler_temp_dc`=0, `unit_at_press`=0, `pre(rinse)`=OffRinse) | `machine_state`=0, `fault_code`=1 | 확인 필요 |
| faults-S6073 | 보일러 145.0℃, 압착 위치 스위치 0, 물통 빠짐, 확인 버튼 눌림, 물 보충 표시 꺼짐, 직전 주기에 고장 번호 1(온도 센서), 직전 주기에 기억한 확인 버튼 안 눌림, 직전 주기에 헹굼 단계 켤 때 헹굼 예정 → 상태 꺼짐, 온수·스팀 상태 없음, 고장 번호 없음 (`boiler_temp_dc`=1450, `unit_at_press`=0, `tank_present`=0, `btn_ack`=1, `need_water`=0, `pre(fault_code)`=1, `pre(ack_seen)`=0, `pre(rinse)`=Due) | `machine_state`=0, `service_state`=0, `fault_code`=0 | 확인 필요 |
| faults-S6074 | 전원 버튼 안 눌림, 에스프레소 버튼 안 눌림, 보일러 145.0℃, 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 물통 있음, 남은 물 160mL, 물받이 있음, 물받이 가득 참 아님, 찌꺼기통 있음, 아메리카노 버튼 안 눌림, 2잔 스위치 꺼짐, 확인 버튼 눌림, 직전 주기에 상태 준비, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 기억한 에스프레소 버튼 안 눌림, 직전 주기에 기억한 온수 버튼 안 눌림, 직전 주기에 기억한 스팀 버튼 안 눌림, 직전 주기에 기억한 확인 버튼 안 눌림, 직전 주기에 기억한 아메리카노 버튼 안 눌림, 직전 주기에 쌓인 잔 수 5잔, 직전 주기에 쓰지 않은 시간 1799.9초 (라떼 버튼 안 누름, 우유 세척 버튼 안 누름) → 상태 꺼짐, 고장 번호 없음 (`btn_power`=0, `btn_espresso`=0, `boiler_temp_dc`=1450, `btn_hot_water`=0, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=160, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `btn_americano`=0, `two_cup_sw`=0, `btn_ack`=1, `pre(machine_state)`=2, `pre(fault_code)`=4, `pre(espresso_seen)`=0, `pre(hot_water_seen)`=0, `pre(steam_seen)`=0, `pre(ack_seen)`=0, `pre(americano_seen)`=0, `pre(grounds_count)`=5, `pre(idle_ms)`=1799900, `btn_latte`=0, `btn_milk_clean`=0) | `machine_state`=0, `fault_code`=0 | 확인 필요 |
| faults-S6075 | 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 남은 물 100mL, 그라인더 회전, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 쌓인 잔 수 9잔, 직전 주기에 찌꺼기통이 빠진 시간 0.1초, 직전 주기에 쓰지 않은 시간 1799.9초 → 상태 동작 중, 고장 번호 없음 (`btn_hot_water`=0, `btn_steam`=0, `tank_level_ml`=100, `grinder_on`=1, `pre(fault_code)`=4, `pre(grounds_count)`=9, `pre(grounds_out_ms)`=100, `pre(idle_ms)`=1799900) | `machine_state`=3, `fault_code`=0 | 확인 필요 |
| faults-S6076 | 전원 버튼 안 눌림, 에스프레소 버튼 눌림, 보일러 91.9℃, 온수 버튼 눌림, 스팀 버튼 눌림, 물통 있음, 남은 물 160mL, 물받이 있음, 물받이 가득 참 아님, 찌꺼기통 있음, 아메리카노 버튼 눌림, 2잔 스위치 꺼짐, 확인 버튼 눌림, 직전 주기에 상태 준비, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 기억한 에스프레소 버튼 눌림, 직전 주기에 기억한 온수 버튼 눌림, 직전 주기에 기억한 스팀 버튼 눌림, 직전 주기에 기억한 확인 버튼 안 눌림, 직전 주기에 기억한 아메리카노 버튼 눌림, 직전 주기에 쌓인 잔 수 5잔, 직전 주기에 쓰지 않은 시간 1799.9초 (라떼 버튼 안 누름, 우유 세척 버튼 안 누름) → 상태 꺼짐, 고장 번호 없음 (`btn_power`=0, `btn_espresso`=1, `boiler_temp_dc`=919, `btn_hot_water`=1, `btn_steam`=1, `tank_present`=1, `tank_level_ml`=160, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `btn_americano`=1, `two_cup_sw`=0, `btn_ack`=1, `pre(machine_state)`=2, `pre(fault_code)`=4, `pre(espresso_seen)`=1, `pre(hot_water_seen)`=1, `pre(steam_seen)`=1, `pre(ack_seen)`=0, `pre(americano_seen)`=1, `pre(grounds_count)`=5, `pre(idle_ms)`=1799900, `btn_latte`=0, `btn_milk_clean`=0) | `machine_state`=0, `fault_code`=0 | 확인 필요 |
| faults-S6077 | 전원 버튼 안 눌림, 보일러 130.0℃, 원위치 스위치 0, 온수 버튼 눌림, 남은 물 100mL, 물받이 있음, 물받이 가득 참 아님, 켠 뒤로 준비가 된 적 없음, 직전 주기에 상태 준비, 직전 주기에 이번 유닛 동작 시간 7.9초, 직전 주기에 반대쪽으로 뺀 횟수 2번, 직전 주기에 기억한 온수 버튼 안 눌림, 직전 주기에 통이 빠져 유닛 멈춤 아님 → 상태 꺼짐, 고장 번호 4(유닛 걸림) (`btn_power`=0, `boiler_temp_dc`=1300, `unit_at_home`=0, `btn_hot_water`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `ready_seen`=0, `pre(machine_state)`=2, `pre(move_ms)`=7900, `pre(unit_tries)`=2, `pre(hot_water_seen)`=0, `pre(unit_paused)`=0) | `machine_state`=0, `fault_code`=4 | 확인 필요 |
| faults-S6078 | 전원 버튼 안 눌림, 보일러 130.0℃, 온수 버튼 눌림, 스팀 버튼 안 눌림, 물통 있음, 남은 물 99mL, 물받이 있음, 물받이 가득 참 아님, 확인 버튼 안 눌림, 직전 주기에 상태 준비, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 기억한 온수 버튼 안 눌림, 직전 주기에 쓰지 않은 시간 1799.9초 → 상태 꺼짐, 고장 번호 4(유닛 걸림) (`btn_power`=0, `boiler_temp_dc`=1300, `btn_hot_water`=1, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=99, `tray_present`=1, `tray_full`=0, `btn_ack`=0, `pre(machine_state)`=2, `pre(fault_code)`=4, `pre(hot_water_seen)`=0, `pre(idle_ms)`=1799901) | `machine_state`=0, `fault_code`=4 | 확인 필요 |
| faults-S6079 | 전원 버튼 안 눌림, 보일러 130.0℃, 온수 버튼 눌림, 스팀 버튼 안 눌림, 물통 있음, 남은 물 100mL, 물받이 빠짐, 물받이 가득 참 아님, 확인 버튼 안 눌림, 직전 주기에 상태 준비, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 기억한 온수 버튼 안 눌림, 직전 주기에 쓰지 않은 시간 1799.9초 → 상태 꺼짐, 고장 번호 4(유닛 걸림) (`btn_power`=0, `boiler_temp_dc`=1300, `btn_hot_water`=1, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=0, `tray_full`=0, `btn_ack`=0, `pre(machine_state)`=2, `pre(fault_code)`=4, `pre(hot_water_seen)`=0, `pre(idle_ms)`=1799901) | `machine_state`=0, `fault_code`=4 | 확인 필요 |
| faults-S6080 | 전원 버튼 안 눌림, 보일러 130.0℃, 온수 버튼 눌림, 스팀 버튼 안 눌림, 물통 있음, 남은 물 100mL, 물받이 있음, 물받이 가득 참 예, 확인 버튼 안 눌림, 직전 주기에 상태 준비, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 기억한 온수 버튼 안 눌림, 직전 주기에 쓰지 않은 시간 1799.9초 → 상태 꺼짐, 고장 번호 4(유닛 걸림) (`btn_power`=0, `boiler_temp_dc`=1300, `btn_hot_water`=1, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=1, `btn_ack`=0, `pre(machine_state)`=2, `pre(fault_code)`=4, `pre(hot_water_seen)`=0, `pre(idle_ms)`=1799901) | `machine_state`=0, `fault_code`=4 | 확인 필요 |
| faults-S6081 | 전원 버튼 안 눌림, 에스프레소 버튼 눌림, 보일러 130.0℃, 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 물통 있음, 남은 물 100mL, 물받이 있음, 물받이 가득 참 아님, 찌꺼기통 빠짐, 확인 버튼 눌림, 직전 주기에 상태 준비, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 기억한 에스프레소 버튼 안 눌림, 직전 주기에 기억한 확인 버튼 안 눌림, 직전 주기에 쌓인 잔 수 5잔, 직전 주기에 쓰지 않은 시간 1799.9초 (우유 세척 버튼 안 누름) → 상태 꺼짐, 고장 번호 없음 (`btn_power`=0, `btn_espresso`=1, `boiler_temp_dc`=1300, `btn_hot_water`=0, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `grounds_present`=0, `btn_ack`=1, `pre(machine_state)`=2, `pre(fault_code)`=4, `pre(espresso_seen)`=0, `pre(ack_seen)`=0, `pre(grounds_count)`=5, `pre(idle_ms)`=1799901, `btn_milk_clean`=0) | `machine_state`=0, `fault_code`=0 | 확인 필요 |
| faults-S6082 | 전원 버튼 안 눌림, 에스프레소 버튼 눌림, 보일러 130.0℃, 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 물통 있음, 남은 물 100mL, 물받이 있음, 물받이 가득 참 아님, 찌꺼기통 있음, 확인 버튼 눌림, 직전 주기에 상태 준비, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 기억한 에스프레소 버튼 안 눌림, 직전 주기에 기억한 확인 버튼 안 눌림, 직전 주기에 쌓인 잔 수 10잔, 직전 주기에 찌꺼기통이 빠진 시간 4.999초, 직전 주기에 쓰지 않은 시간 1799.9초 (우유 세척 버튼 안 누름) → 상태 꺼짐, 고장 번호 없음 (`btn_power`=0, `btn_espresso`=1, `boiler_temp_dc`=1300, `btn_hot_water`=0, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `btn_ack`=1, `pre(machine_state)`=2, `pre(fault_code)`=4, `pre(espresso_seen)`=0, `pre(ack_seen)`=0, `pre(grounds_count)`=10, `pre(grounds_out_ms)`=4999, `pre(idle_ms)`=1799901, `btn_milk_clean`=0) | `machine_state`=0, `fault_code`=0 | 확인 필요 |
| faults-S6083 | 에스프레소 버튼 안 눌림, 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 남은 물 160mL, 그라인더 회전, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 쌓인 잔 수 10잔, 직전 주기에 쓰지 않은 시간 1799.9초 → 상태 동작 중, 고장 번호 없음 (`btn_espresso`=0, `btn_hot_water`=0, `btn_steam`=0, `tank_level_ml`=160, `grinder_on`=1, `pre(fault_code)`=4, `pre(grounds_count)`=10, `pre(idle_ms)`=1799901) | `machine_state`=3, `fault_code`=0 | 확인 필요 |
| faults-S6084 | 전원 버튼 안 눌림, 에스프레소 버튼 안 눌림, 보일러 93.0℃, 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 물통 있음, 남은 물 100mL, 물받이 있음, 물받이 가득 참 아님, 찌꺼기통 있음, 아메리카노 버튼 눌림, 확인 버튼 눌림, 직전 주기에 상태 준비, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 기억한 확인 버튼 안 눌림, 직전 주기에 기억한 아메리카노 버튼 안 눌림, 직전 주기에 쌓인 잔 수 5잔, 직전 주기에 쓰지 않은 시간 1799.9초 (라떼 버튼 안 누름, 우유 세척 버튼 안 누름) → 상태 꺼짐, 고장 번호 없음 (`btn_power`=0, `btn_espresso`=0, `boiler_temp_dc`=930, `btn_hot_water`=0, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `btn_americano`=1, `btn_ack`=1, `pre(machine_state)`=2, `pre(fault_code)`=4, `pre(ack_seen)`=0, `pre(americano_seen)`=0, `pre(grounds_count)`=5, `pre(idle_ms)`=1799901, `btn_latte`=0, `btn_milk_clean`=0) | `machine_state`=0, `fault_code`=0 | 확인 필요 |
| faults-S6085 | 전원 버튼 안 눌림, 에스프레소 버튼 안 눌림, 보일러 130.0℃, 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 물통 있음, 남은 물 159mL, 물받이 있음, 물받이 가득 참 아님, 찌꺼기통 있음, 아메리카노 버튼 눌림, 2잔 스위치 꺼짐, 확인 버튼 눌림, 직전 주기에 상태 준비, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 기억한 확인 버튼 안 눌림, 직전 주기에 기억한 아메리카노 버튼 안 눌림, 직전 주기에 쌓인 잔 수 5잔, 직전 주기에 쓰지 않은 시간 1799.9초 (라떼 버튼 안 누름, 우유 세척 버튼 안 누름) → 상태 꺼짐, 고장 번호 없음 (`btn_power`=0, `btn_espresso`=0, `boiler_temp_dc`=1300, `btn_hot_water`=0, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=159, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `btn_americano`=1, `two_cup_sw`=0, `btn_ack`=1, `pre(machine_state)`=2, `pre(fault_code)`=4, `pre(ack_seen)`=0, `pre(americano_seen)`=0, `pre(grounds_count)`=5, `pre(idle_ms)`=1799901, `btn_latte`=0, `btn_milk_clean`=0) | `machine_state`=0, `fault_code`=0 | 확인 필요 |
| faults-S6086 | 원위치 스위치 0, 스팀 버튼 안 눌림, 온수 밸브 열림, 직전 주기에 상태 준비, 직전 주기에 이번 유닛 동작 시간 7.9초, 직전 주기에 반대쪽으로 뺀 횟수 2번, 직전 주기에 쓰지 않은 시간 1799.9초, 직전 주기에 유닛을 멈춰 둠 아님 → 상태 동작 중, 고장 번호 4(유닛 걸림) (`unit_at_home`=0, `btn_steam`=0, `valve_hot_water`=1, `pre(machine_state)`=2, `pre(move_ms)`=7900, `pre(unit_tries)`=2, `pre(idle_ms)`=1799901, `pre(unit_paused)`=0) | `machine_state`=3, `fault_code`=4 | 확인 필요 |
| faults-S6087 | 확인 버튼 안 눌림, 온수·스팀 상태 스팀 데우는 중, 직전 주기에 상태 준비, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 쓰지 않은 시간 1799.9초 → 상태 동작 중, 고장 번호 4(유닛 걸림) (`btn_ack`=0, `service_state`=2, `pre(machine_state)`=2, `pre(fault_code)`=4, `pre(idle_ms)`=1799901) | `machine_state`=3, `fault_code`=4 | 확인 필요 |
| faults-S6088 | 전원 버튼 안 눌림, 보일러 145.1℃, 스팀 버튼 눌림, 직전 주기에 상태 준비, 직전 주기에 기억한 스팀 버튼 안 눌림, 직전 주기에 쓰지 않은 시간 1799.9초 → 상태 꺼짐, 고장 번호 2(과열) (`btn_power`=0, `boiler_temp_dc`=1451, `btn_steam`=1, `pre(machine_state)`=2, `pre(steam_seen)`=0, `pre(idle_ms)`=1799901) | `machine_state`=0, `fault_code`=2 | 확인 필요 |
| faults-S6089 | 확인 버튼 안 눌림, 직전 주기에 고장 번호 3(급수 이상) → 히터 꺼짐, 그라인더 정지, 유닛 모터 정지, 펌프 꺼짐, 추출 밸브 닫힘, 온수 밸브 닫힘, 스팀 밸브 닫힘, 고장 번호 3(급수 이상) (`btn_ack`=0, `pre(fault_code)`=3) | `heater_on`=0, `grinder_on`=0, `unit_motor`=0, `pump_on`=0, `valve_brew`=0, `valve_hot_water`=0, `valve_steam`=0, `fault_code`=3 | 확인 필요 |
| faults-S6090 | 보일러 87.9℃, 이번 0.1초 유량 0.1mL, 확인 버튼 안 눌림, 상태 예열 중, 직전 주기에 고장 번호 4(유닛 걸림) → 히터 켜짐, 고장 번호 4(유닛 걸림) (`boiler_temp_dc`=879, `flow_dml`=1, `btn_ack`=0, `machine_state`=1, `pre(fault_code)`=4) | `heater_on`=1, `fault_code`=4 | 확인 필요 |
| faults-S6091 | 원위치 스위치 0, 온수 밸브 열림, 직전 주기에 이번 유닛 동작 시간 7.9초, 직전 주기에 반대쪽으로 뺀 횟수 2번, 직전 주기에 유닛을 멈춰 둠 아님 → 펌프 켜짐, 고장 번호 4(유닛 걸림) (`unit_at_home`=0, `valve_hot_water`=1, `pre(move_ms)`=7900, `pre(unit_tries)`=2, `pre(unit_paused)`=0) | `pump_on`=1, `fault_code`=4 | 확인 필요 |
| faults-S6092 | 원위치 스위치 0, 상태 예열 중, 히터 켜짐, 직전 주기에 상태 동작 중, 직전 주기에 온수·스팀 상태 없음, 직전 주기에 헹굼 단계 관계없음 (우유 단계나 우유 세척 중 아님) → 유닛 모터 정지, 고장 번호 4(유닛 걸림) (`unit_at_home`=0, `machine_state`=1, `heater_on`=1, `pre(machine_state)`=3, `pre(service_state)`=0, `pre(rinse)`=NoRinse, `pre(milk)`=NoMilk) | `unit_motor`=0, `fault_code`=4 | 확인 필요 |
| faults-S6093 | 확인 버튼 안 눌림, 헹굼 단계 켤 때 헹구는 중, 직전 주기에 고장 번호 4(유닛 걸림) → 추출 밸브 열림, 고장 번호 4(유닛 걸림) (`btn_ack`=0, `rinse`=StartRinse, `pre(fault_code)`=4) | `valve_brew`=1, `fault_code`=4 | 확인 필요 |
| faults-S6094 | 확인 버튼 안 눌림, 펌프 켜짐, 온수·스팀 상태 식히는 중, 직전 주기에 고장 번호 4(유닛 걸림) → 온수 밸브 열림, 고장 번호 4(유닛 걸림) (`btn_ack`=0, `pump_on`=1, `service_state`=5, `pre(fault_code)`=4) | `valve_hot_water`=1, `fault_code`=4 | 확인 필요 |
| faults-S6095 | 온수·스팀 상태 스팀 분출 중, 직전 주기에 고장 번호 없음, 직전 주기에 이번 유닛 동작 시간 7.899초 → 스팀 밸브 열림, 고장 번호 없음 (`service_state`=4, `pre(fault_code)`=0, `pre(move_ms)`=7899) | `valve_steam`=1, `fault_code`=0 | 확인 필요 |
| faults-S6096 | 원위치 스위치 0, 온수·스팀 상태 스팀 분출 중, 직전 주기에 이번 유닛 동작 시간 7.9초, 직전 주기에 반대쪽으로 뺀 횟수 2번, 직전 주기에 유닛을 멈춰 둠 아님 → 스팀 밸브 열림, 고장 번호 4(유닛 걸림) (`unit_at_home`=0, `service_state`=4, `pre(move_ms)`=7900, `pre(unit_tries)`=2, `pre(unit_paused)`=0) | `valve_steam`=1, `fault_code`=4 | 확인 필요 |
| faults-S6097 | 보일러 160.0℃, 압착 위치 스위치 0, 확인 버튼 눌림, 상태 꺼짐, 직전 주기에 상태 꺼짐, 직전 주기에 고장 번호 1(온도 센서), 직전 주기에 기억한 전원 버튼 안 눌림, 직전 주기에 기억한 확인 버튼 안 눌림 → 온수·스팀 상태 없음, 고장 번호 없음 (`boiler_temp_dc`=1600, `unit_at_press`=0, `btn_ack`=1, `machine_state`=0, `pre(machine_state)`=0, `pre(fault_code)`=1, `pre(power_seen)`=0, `pre(ack_seen)`=0) | `service_state`=0, `fault_code`=0 | 확인 필요 |
| faults-S6098 | 전원 버튼 안 눌림, 보일러 130.0℃, 압착 위치 스위치 1, 상태 동작 중, 직전 주기에 고장 번호 2(과열), 직전 주기에 기억한 전원 버튼 안 눌림, 직전 주기에 헹굼 단계 관계없음, 직전 주기에 쓰지 않은 시간 1799.9초 → 온수·스팀 상태 식히는 중, 고장 번호 없음 (`btn_power`=0, `boiler_temp_dc`=1300, `unit_at_press`=1, `machine_state`=3, `pre(fault_code)`=2, `pre(power_seen)`=0, `pre(rinse)`=NoRinse, `pre(idle_ms)`=1799900) | `service_state`=5, `fault_code`=0 | 확인 필요 |
| faults-S6099 | 전원 버튼 안 눌림, 보일러 0.0℃, 확인 버튼 눌림, 직전 주기에 상태 꺼짐, 직전 주기에 고장 번호 1(온도 센서), 직전 주기에 기억한 확인 버튼 안 눌림 → 고장 번호 1(온도 센서) (`btn_power`=0, `boiler_temp_dc`=0, `btn_ack`=1, `pre(machine_state)`=0, `pre(fault_code)`=1, `pre(ack_seen)`=0) | `fault_code`=1 | 확인 필요 |
| faults-S6100 | 전원 버튼 눌림, 보일러 0.0℃, 압착 위치 스위치 0, 확인 버튼 눌림, 직전 주기에 상태 꺼짐, 직전 주기에 고장 번호 3(급수 이상), 직전 주기에 기억한 전원 버튼 눌림, 직전 주기에 기억한 확인 버튼 안 눌림 → 고장 번호 없음 (`btn_power`=1, `boiler_temp_dc`=0, `unit_at_press`=0, `btn_ack`=1, `pre(machine_state)`=0, `pre(fault_code)`=3, `pre(power_seen)`=1, `pre(ack_seen)`=0) | `fault_code`=0 | 확인 필요 |
| faults-S6101 | 전원 버튼 눌림, 보일러 0.0℃, 압착 위치 스위치 1, 상태 예열 중, 직전 주기에 고장 번호 없음, 직전 주기에 기억한 전원 버튼 안 눌림, 직전 주기에 온수·스팀 상태 경과 299.901초 → 고장 번호 1(온도 센서) (`btn_power`=1, `boiler_temp_dc`=0, `unit_at_press`=1, `machine_state`=1, `pre(fault_code)`=0, `pre(power_seen)`=0, `pre(service_ms)`=299901) | `fault_code`=1 | 확인 필요 |
| faults-S6102 | 전원 버튼 눌림, 보일러 0.0℃, 원위치 스위치 1, 압착 위치 스위치 0, 직전 주기에 상태 꺼짐, 직전 주기에 고장 번호 없음, 직전 주기에 기억한 전원 버튼 안 눌림 → 고장 번호 1(온도 센서) (`btn_power`=1, `boiler_temp_dc`=0, `unit_at_home`=1, `unit_at_press`=0, `pre(machine_state)`=0, `pre(fault_code)`=0, `pre(power_seen)`=0) | `fault_code`=1 | 확인 필요 |
| faults-S6104 | 이번 0.1초 유량 0.0mL, 원위치 스위치 0, 상태 준비, 직전 주기에 이번 유닛 동작 시간 7.899초, 직전 주기에 반대쪽으로 뺀 횟수 2번, 직전 주기에 물이 안 흐른 시간 2.899초, 직전 주기에 유닛을 멈춰 둠 아님 → 고장 번호 없음 (`flow_dml`=0, `unit_at_home`=0, `machine_state`=2, `pre(move_ms)`=7899, `pre(unit_tries)`=2, `pre(dry_ms)`=2899, `pre(unit_paused)`=0) | `fault_code`=0 | 확인 필요 |
| faults-S6105 | 단계 압착 위치로 이동, 직전 주기에 이번 유닛 동작 시간 7.9초, 직전 주기에 유닛 목표 압착 위치, 직전 주기에 반대쪽으로 뺀 횟수 2번 → 고장 번호 없음 (`phase`=Press, `pre(move_ms)`=7900, `pre(unit_goal)`=1, `pre(unit_tries)`=2) | `fault_code`=0 | 확인 필요 |
| faults-S6106 | 원위치 스위치 1, 히터 켜짐, 직전 주기에 온수·스팀 상태 식히는 중, 직전 주기에 이번 유닛 동작 시간 7.9초, 직전 주기에 반대쪽으로 뺀 횟수 2번, 직전 주기에 유닛을 멈춰 둠 아님 → 고장 번호 없음 (`unit_at_home`=1, `heater_on`=1, `pre(service_state)`=5, `pre(move_ms)`=7900, `pre(unit_tries)`=2, `pre(unit_paused)`=0) | `fault_code`=0 | 확인 필요 |
| faults-S6107 | 보일러 91.9℃, 압착 위치 스위치 0, 직전 주기에 이번 유닛 동작 시간 7.9초, 직전 주기에 유닛 목표 압착 위치, 직전 주기에 반대쪽으로 뺀 횟수 2번, 직전 주기에 유닛을 멈춰 둠 아님 → 고장 번호 4(유닛 걸림) (`boiler_temp_dc`=919, `unit_at_press`=0, `pre(move_ms)`=7900, `pre(unit_goal)`=1, `pre(unit_tries)`=2, `pre(unit_paused)`=0) | `fault_code`=4 | 확인 필요 |
| faults-S6108 | 압착 위치 스위치 1, 추출 밸브 열림, 직전 주기에 이번 유닛 동작 시간 7.9초, 직전 주기에 반대쪽으로 뺀 횟수 2번, 직전 주기에 유닛을 멈춰 둠 아님 → 고장 번호 없음 (`unit_at_press`=1, `valve_brew`=1, `pre(move_ms)`=7900, `pre(unit_tries)`=2, `pre(unit_paused)`=0) | `fault_code`=0 | 확인 필요 |
| faults-S6109 | 전원 버튼 눌림, 보일러 95.1℃, 원위치 스위치 1, 상태 동작 중, 직전 주기에 고장 번호 1(온도 센서), 직전 주기에 기억한 전원 버튼 눌림, 직전 주기에 켠 뒤로 준비가 된 적 있음, 직전 주기에 쓰지 않은 시간 1799.9초 → 온수·스팀 상태 식히는 중, 고장 번호 없음 (`btn_power`=1, `boiler_temp_dc`=951, `unit_at_home`=1, `machine_state`=3, `pre(fault_code)`=1, `pre(power_seen)`=1, `pre(ready_seen)`=1, `pre(idle_ms)`=1799899) | `service_state`=5, `fault_code`=0 | 확인 필요 |
| faults-S6110 | 전원 버튼 안 눌림, 원위치 스위치 0, 상태 동작 중, 직전 주기에 고장 번호 3(급수 이상) → 온수·스팀 상태 식히는 중, 고장 번호 없음 (`btn_power`=0, `unit_at_home`=0, `machine_state`=3, `pre(fault_code)`=3) | `service_state`=5, `fault_code`=0 | 확인 필요 |
| faults-S6111 | 전원 버튼 안 눌림, 보일러 95.1℃, 원위치 스위치 1, 압착 위치 스위치 1, 확인 버튼 눌림, 직전 주기에 고장 번호 2(과열), 직전 주기에 기억한 확인 버튼 안 눌림, 직전 주기에 헹굼 단계 켤 때 헹굼을 기다림 → 온수·스팀 상태 없음, 고장 번호 없음 (`btn_power`=0, `boiler_temp_dc`=951, `unit_at_home`=1, `unit_at_press`=1, `btn_ack`=1, `pre(fault_code)`=2, `pre(ack_seen)`=0, `pre(rinse)`=StartWait) | `service_state`=0, `fault_code`=0 | 확인 필요 |
| faults-S6112 | 전원 버튼 안 눌림, 보일러 160.1℃, 상태 예열 중, 직전 주기에 고장 번호 1(온도 센서) → 온수·스팀 상태 없음, 고장 번호 1(온도 센서) (`btn_power`=0, `boiler_temp_dc`=1601, `machine_state`=1, `pre(fault_code)`=1) | `service_state`=0, `fault_code`=1 | 확인 필요 |
| faults-S6113 | 전원 버튼 안 눌림, 보일러 160.1℃, 확인 버튼 안 눌림, 상태 예열 중, 직전 주기에 고장 번호 3(급수 이상) → 온수·스팀 상태 없음, 고장 번호 3(급수 이상) (`btn_power`=0, `boiler_temp_dc`=1601, `btn_ack`=0, `machine_state`=1, `pre(fault_code)`=3) | `service_state`=0, `fault_code`=3 | 확인 필요 |
| faults-S6114 | 전원 버튼 안 눌림, 보일러 130.0℃, 압착 위치 스위치 0, 스팀 버튼 눌림, 확인 버튼 눌림, 상태 꺼짐, 직전 주기에 상태 예열 중, 직전 주기에 고장 번호 2(과열), 직전 주기에 기억한 스팀 버튼 안 눌림, 직전 주기에 기억한 확인 버튼 안 눌림, 직전 주기에 쓰지 않은 시간 1799.9초 → 온수·스팀 상태 없음, 고장 번호 없음 (`btn_power`=0, `boiler_temp_dc`=1300, `unit_at_press`=0, `btn_steam`=1, `btn_ack`=1, `machine_state`=0, `pre(machine_state)`=1, `pre(fault_code)`=2, `pre(steam_seen)`=0, `pre(ack_seen)`=0, `pre(idle_ms)`=1799900) | `service_state`=0, `fault_code`=0 | 확인 필요 |
| faults-S6115 | 보일러 95.0℃, 확인 버튼 눌림, 상태 예열 중, 직전 주기에 고장 번호 2(과열), 직전 주기에 기억한 확인 버튼 안 눌림 → 온수·스팀 상태 없음, 고장 번호 없음 (`boiler_temp_dc`=950, `btn_ack`=1, `machine_state`=1, `pre(fault_code)`=2, `pre(ack_seen)`=0) | `service_state`=0, `fault_code`=0 | 확인 필요 |
| faults-S6116 | 보일러 88.0℃, 압착 위치 스위치 1, 스팀 버튼 안 눌림, 물통 빠짐, 히터 켜짐, 직전 주기에 온수·스팀 상태 없음, 직전 주기에 이번 유닛 동작 시간 7.9초, 직전 주기에 유닛 목표 원위치, 직전 주기에 반대쪽으로 뺀 횟수 2번, 직전 주기에 유닛을 멈춰 둠 아님, 직전 주기에 기억한 전원 버튼 안 눌림, 직전 주기에 온수·스팀 상태 경과 299.901초, 직전 주기에 켠 뒤로 준비가 된 적 있음, 직전 주기에 쓰지 않은 시간 1799.9초 → 상태 준비, 고장 번호 4(유닛 걸림) (`boiler_temp_dc`=880, `unit_at_press`=1, `btn_steam`=0, `tank_present`=0, `heater_on`=1, `pre(service_state)`=0, `pre(move_ms)`=7900, `pre(unit_goal)`=2, `pre(unit_tries)`=2, `pre(unit_paused)`=0, `pre(power_seen)`=0, `pre(service_ms)`=299901, `pre(ready_seen)`=1, `pre(idle_ms)`=1799900) | `machine_state`=2, `fault_code`=4 | 확인 필요 |
| faults-S6117 | 보일러 92.0℃, 원위치 스위치 0, 물 보충 표시 켜짐, 직전 주기에 상태 예열 중, 직전 주기에 이번 유닛 동작 시간 7.9초, 직전 주기에 반대쪽으로 뺀 횟수 2번, 직전 주기에 취소한 커피의 유닛 복귀를 기다림 예, 직전 주기에 유닛을 멈춰 둠 아님 (직전 주기에 헹굼 단계 관계없음) → 상태 예열 중, 고장 번호 4(유닛 걸림), 취소한 커피의 유닛 복귀를 기다림 아님 (`boiler_temp_dc`=920, `unit_at_home`=0, `need_water`=1, `pre(machine_state)`=1, `pre(move_ms)`=7900, `pre(unit_tries)`=2, `pre(return_wait)`=1, `pre(unit_paused)`=0, `pre(rinse)`=NoRinse) | `machine_state`=1, `fault_code`=4, `return_wait`=0 | 확인 필요 |
| faults-S6118 | 전원 버튼 눌림, 보일러 92.0℃, 원위치 스위치 1, 물 보충 표시 켜짐, 직전 주기에 유닛 모터 압착 방향, 직전 주기에 이번 유닛 동작 시간 7.9초, 직전 주기에 반대쪽으로 뺀 횟수 2번 → 상태 준비, 고장 번호 4(유닛 걸림) (`btn_power`=1, `boiler_temp_dc`=920, `unit_at_home`=1, `need_water`=1, `pre(unit_motor)`=1, `pre(move_ms)`=7900, `pre(unit_tries)`=2) | `machine_state`=2, `fault_code`=4 | 확인 필요 |
| faults-S6119 | 보일러 92.0℃, 압착 위치 스위치 0, 켠 뒤로 준비가 된 적 없음, 직전 주기에 유닛 목표 압착 위치, 직전 주기에 끝나면 꺼질 예정 아님 → 상태 꺼짐, 고장 번호 4(유닛 걸림) (`boiler_temp_dc`=920, `unit_at_press`=0, `ready_seen`=0, `pre(unit_goal)`=1, `pre(off_pending)`=0) | `machine_state`=0, `fault_code`=4 | 확인 필요 |
| faults-S6120 | 전원 버튼 안 눌림, 보일러 92.0℃, 원위치 스위치 0, 켠 뒤로 준비가 된 적 없음, 직전 주기에 펌프 꺼짐, 직전 주기에 끝나면 꺼질 예정 예 (라떼를 만들던 중 아님) → 상태 꺼짐, 고장 번호 4(유닛 걸림) (`btn_power`=0, `boiler_temp_dc`=920, `unit_at_home`=0, `ready_seen`=0, `pre(pump_on)`=0, `pre(off_pending)`=1, `pre(latte_active)`=0) | `machine_state`=0, `fault_code`=4 | 확인 필요 |
| faults-S6121 | 보일러 87.9℃, 압착 위치 스위치 1, 스팀 버튼 안 눌림, 물통 빠짐, 히터 켜짐, 직전 주기에 온수·스팀 상태 없음, 직전 주기에 이번 유닛 동작 시간 7.9초, 직전 주기에 유닛 목표 원위치, 직전 주기에 반대쪽으로 뺀 횟수 2번, 직전 주기에 유닛을 멈춰 둠 아님, 직전 주기에 기억한 전원 버튼 안 눌림, 직전 주기에 온수·스팀 상태 경과 299.901초, 직전 주기에 켠 뒤로 준비가 된 적 있음, 직전 주기에 쓰지 않은 시간 1799.9초 → 상태 예열 중, 고장 번호 4(유닛 걸림) (`boiler_temp_dc`=879, `unit_at_press`=1, `btn_steam`=0, `tank_present`=0, `heater_on`=1, `pre(service_state)`=0, `pre(move_ms)`=7900, `pre(unit_goal)`=2, `pre(unit_tries)`=2, `pre(unit_paused)`=0, `pre(power_seen)`=0, `pre(service_ms)`=299901, `pre(ready_seen)`=1, `pre(idle_ms)`=1799900) | `machine_state`=1, `fault_code`=4 | 확인 필요 |
| faults-S6122 | 보일러 0.0℃, 원위치 스위치 0, 물통 빠짐, 확인 버튼 안 눌림, 물 보충 표시 꺼짐, 직전 주기에 상태 꺼짐, 직전 주기에 고장 번호 4(유닛 걸림) → 상태 꺼짐, 고장 번호 4(유닛 걸림) (`boiler_temp_dc`=0, `unit_at_home`=0, `tank_present`=0, `btn_ack`=0, `need_water`=0, `pre(machine_state)`=0, `pre(fault_code)`=4) | `machine_state`=0, `fault_code`=4 | 확인 필요 |
| faults-S6123 | 전원 버튼 눌림, 보일러 0.1℃, 원위치 스위치 1, 히터 켜짐, 직전 주기에 유닛 모터 압착 방향, 직전 주기에 이번 유닛 동작 시간 7.9초, 직전 주기에 반대쪽으로 뺀 횟수 2번 → 상태 예열 중, 고장 번호 4(유닛 걸림) (`btn_power`=1, `boiler_temp_dc`=1, `unit_at_home`=1, `heater_on`=1, `pre(unit_motor)`=1, `pre(move_ms)`=7900, `pre(unit_tries)`=2) | `machine_state`=1, `fault_code`=4 | 확인 필요 |
| faults-S6124 | 보일러 0.1℃, 이번 0.1초 유량 0.1mL, 원위치 스위치 0, 켠 뒤로 준비가 된 적 없음, 직전 주기에 상태 동작 중, 직전 주기에 온수·스팀 상태 없음, 직전 주기에 끝나면 꺼질 예정 아님, 직전 주기에 헹굼 단계 관계없음 (우유 단계나 우유 세척 중 아님) → 상태 꺼짐, 고장 번호 4(유닛 걸림) (`boiler_temp_dc`=1, `flow_dml`=1, `unit_at_home`=0, `ready_seen`=0, `pre(machine_state)`=3, `pre(service_state)`=0, `pre(off_pending)`=0, `pre(rinse)`=NoRinse, `pre(milk)`=NoMilk) | `machine_state`=0, `fault_code`=4 | 확인 필요 |
| faults-S6125 | 전원 버튼 안 눌림, 보일러 0.1℃, 이번 0.1초 유량 0.1mL, 원위치 스위치 0, 켠 뒤로 준비가 된 적 없음, 직전 주기에 끝나면 꺼질 예정 예 (라떼를 만들던 중 아님) → 상태 꺼짐, 고장 번호 4(유닛 걸림) (`btn_power`=0, `boiler_temp_dc`=1, `flow_dml`=1, `unit_at_home`=0, `ready_seen`=0, `pre(off_pending)`=1, `pre(latte_active)`=0) | `machine_state`=0, `fault_code`=4 | 확인 필요 |
| faults-S6126 | 보일러 93.0℃, 원위치 스위치 0, 확인 버튼 안 눌림, 물 모자람 알림 남은 시간 0.001초, 직전 주기에 고장 번호 3(급수 이상), 직전 주기에 취소한 커피의 유닛 복귀를 기다림 예 → 상태 예열 중, 고장 번호 3(급수 이상), 취소한 커피의 유닛 복귀를 기다림 예 (`boiler_temp_dc`=930, `unit_at_home`=0, `btn_ack`=0, `notice_ms`=1, `pre(fault_code)`=3, `pre(return_wait)`=1) | `machine_state`=1, `fault_code`=3, `return_wait`=1 | 확인 필요 |
| faults-S6127 | 보일러 93.0℃, 원위치 스위치 0, 확인 버튼 눌림, 유닛 모터 정지, 직전 주기에 상태 예열 중, 직전 주기에 이번 유닛 동작 시간 0.999초, 직전 주기에 취소한 커피의 유닛 복귀를 기다림 예, 직전 주기에 추출이 멈춘 시간 2초, 직전 주기에 기억한 확인 버튼 안 눌림, 직전 주기에 통을 끼울 때까지 유닛을 멈춰 둠 아님, 직전 주기에 고장 번호 없음, 절전 꺼짐, 직전 주기에 유닛을 멈춰 두지 않음 → 상태 꺼짐, 온수·스팀 상태 없음, 고장 번호 없음, 단계 만들지 않음, 유닛 목표 없음, 취소한 커피의 유닛 복귀를 기다림 아님, 헹굼 단계 관계없음 (`pre(unit_paused)`=0, `power_save_sw`=0, `boiler_temp_dc`=930, `unit_at_home`=0, `btn_ack`=1, `unit_motor`=0, `pre(machine_state)`=1, `pre(move_ms)`=999, `pre(return_wait)`=1, `pre(pump_off_ms)`=2000, `pre(ack_seen)`=0, `pre(unit_hold)`=0, `pre(fault_code)`=0) | `machine_state`=0, `service_state`=0, `fault_code`=0, `phase`=Idle, `unit_goal`=0, `return_wait`=0, `rinse`=NoRinse | 확인 필요 |
| faults-S6128 | 원위치 스위치 1, 확인 버튼 안 눌림, 물 모자람 알림 남은 시간 0.001초, 직전 주기에 고장 번호 2(과열), 직전 주기에 취소한 커피의 유닛 복귀를 기다림 예 → 상태 예열 중, 고장 번호 2(과열), 취소한 커피의 유닛 복귀를 기다림 아님 (`unit_at_home`=1, `btn_ack`=0, `notice_ms`=1, `pre(fault_code)`=2, `pre(return_wait)`=1) | `machine_state`=1, `fault_code`=2, `return_wait`=0 | 확인 필요 |
| faults-S6129 | 보일러 0.0℃, 원위치 스위치 0, 물 보충 표시 켜짐, 직전 주기에 단계 압착 위치로 이동, 직전 주기에 추출이 멈춘 시간 2초 → 상태 예열 중, 온수·스팀 상태 없음, 고장 번호 1(온도 센서), 단계 만들지 않음, 유닛 목표 없음, 취소한 커피의 유닛 복귀를 기다림 예, 헹굼 단계 관계없음 (`boiler_temp_dc`=0, `unit_at_home`=0, `need_water`=1, `pre(phase)`=Press, `pre(pump_off_ms)`=2000) | `machine_state`=1, `service_state`=0, `fault_code`=1, `phase`=Idle, `unit_goal`=0, `return_wait`=1, `rinse`=NoRinse | 확인 필요 |
| faults-S6130 | 원위치 스위치 0, 헹굼 단계 켤 때 헹굼 예정, 직전 주기에 고장 번호 2(과열), 직전 주기에 기억한 확인 버튼 눌림 (직전 주기에 켠 뒤로 준비가 된 적 없음) → 상태 예열 중, 고장 번호 2(과열), 취소한 커피의 유닛 복귀를 기다림 아님 (`unit_at_home`=0, `rinse`=Due, `pre(fault_code)`=2, `pre(ack_seen)`=1, `pre(ready_seen)`=0) | `machine_state`=1, `fault_code`=2, `return_wait`=0 | 확인 필요 |
| faults-S6131 | 보일러 145.1℃, 원위치 스위치 0, 물 보충 표시 켜짐, 직전 주기에 단계 원위치 대기 → 상태 예열 중, 고장 번호 2(과열), 취소한 커피의 유닛 복귀를 기다림 예 (`boiler_temp_dc`=1451, `unit_at_home`=0, `need_water`=1, `pre(phase)`=WaitHome) | `machine_state`=1, `fault_code`=2, `return_wait`=1 | 확인 필요 |
| faults-S6132 | 보일러 145.0℃, 이번 0.1초 유량 0.0mL, 원위치 스위치 0, 물 보충 표시 켜짐, 직전 주기에 추출 밸브 열림, 직전 주기에 물이 안 흐른 시간 2.9초, 직전 주기에 헹굼 단계 관계없음 → 상태 예열 중, 고장 번호 3(급수 이상), 취소한 커피의 유닛 복귀를 기다림 예 (`boiler_temp_dc`=1450, `flow_dml`=0, `unit_at_home`=0, `need_water`=1, `pre(valve_brew)`=1, `pre(dry_ms)`=2900, `pre(rinse)`=NoRinse) | `machine_state`=1, `fault_code`=3, `return_wait`=1 | 확인 필요 |
| faults-S6133 | 보일러 95.0℃, 압착 위치 스위치 1, 확인 버튼 눌림, 물 보충 표시 켜짐, 직전 주기에 고장 번호 2(과열), 직전 주기에 취소한 커피의 유닛 복귀를 기다림 예, 직전 주기에 추출이 멈춘 시간 1.999초, 직전 주기에 기억한 전원 버튼 안 눌림, 직전 주기에 기억한 확인 버튼 안 눌림, 직전 주기에 온수·스팀 상태 경과 299.901초, 직전 주기에 쓰지 않은 시간 1799.9초 (직전 주기에 헹굼 단계 관계없음) → 상태 예열 중, 온수·스팀 상태 없음, 고장 번호 없음, 단계 만들지 않음, 유닛 목표 없음, 취소한 커피의 유닛 복귀를 기다림 예, 헹굼 단계 관계없음 (`boiler_temp_dc`=950, `unit_at_press`=1, `btn_ack`=1, `need_water`=1, `pre(fault_code)`=2, `pre(return_wait)`=1, `pre(pump_off_ms)`=1999, `pre(power_seen)`=0, `pre(ack_seen)`=0, `pre(service_ms)`=299901, `pre(idle_ms)`=1799899, `pre(rinse)`=NoRinse) | `machine_state`=1, `service_state`=0, `fault_code`=0, `phase`=Idle, `unit_goal`=0, `return_wait`=1, `rinse`=NoRinse | 확인 필요 |
| faults-S6134 | 보일러 95.0℃, 유닛 모터 원위치 방향, 온수 밸브 열림, 직전 주기에 취소한 커피의 유닛 복귀를 기다림 예, 직전 주기에 쓰지 않은 시간 0.1초 (우유 단계나 우유 세척 중 아님, 기억한 우유 세척 없음, 우유 세척 버튼 안 누름) → 상태 동작 중, 온수·스팀 상태 온수 나오는 중, 고장 번호 없음, 단계 만들지 않음, 유닛 목표 원위치, 취소한 커피의 유닛 복귀를 기다림 예, 헹굼 단계 관계없음 (`boiler_temp_dc`=950, `unit_motor`=2, `valve_hot_water`=1, `pre(return_wait)`=1, `pre(idle_ms)`=100, `pre(milk)`=NoMilk, `pre(wash_wait)`=0, `btn_milk_clean`=0) | `machine_state`=3, `service_state`=1, `fault_code`=0, `phase`=Idle, `unit_goal`=2, `return_wait`=1, `rinse`=NoRinse | 확인 필요 |
| faults-S6135 | 전원 버튼 눌림, 보일러 95.0℃, 유닛 모터 원위치 방향, 직전 주기에 상태 예열 중, 직전 주기에 취소한 커피의 유닛 복귀를 기다림 예, 직전 주기에 기억한 전원 버튼 안 눌림, 직전 주기에 쓰지 않은 시간 0.1초 → 상태 동작 중, 온수·스팀 상태 없음, 고장 번호 없음, 단계 만들지 않음, 유닛 목표 원위치, 취소한 커피의 유닛 복귀를 기다림 예, 헹굼 단계 끄기 전에 기다림 (`btn_power`=1, `boiler_temp_dc`=950, `unit_motor`=2, `pre(machine_state)`=1, `pre(return_wait)`=1, `pre(power_seen)`=0, `pre(idle_ms)`=100) | `machine_state`=3, `service_state`=0, `fault_code`=0, `phase`=Idle, `unit_goal`=2, `return_wait`=1, `rinse`=OffWait | 확인 필요 |
| faults-S6136 | 전원 버튼 눌림, 보일러 95.1℃, 유닛 모터 원위치 방향, 직전 주기에 상태 예열 중, 직전 주기에 고장 번호 없음, 직전 주기에 취소한 커피의 유닛 복귀를 기다림 예, 직전 주기에 기억한 전원 버튼 눌림, 직전 주기에 쓰지 않은 시간 0.1초 → 상태 예열 중, 고장 번호 없음, 취소한 커피의 유닛 복귀를 기다림 예 (`btn_power`=1, `boiler_temp_dc`=951, `unit_motor`=2, `pre(machine_state)`=1, `pre(fault_code)`=0, `pre(return_wait)`=1, `pre(power_seen)`=1, `pre(idle_ms)`=100) | `machine_state`=1, `fault_code`=0, `return_wait`=1 | 확인 필요 |
| faults-S6137 | 전원 버튼 안 눌림, 보일러 95.1℃, 원위치 스위치 0, 스팀 버튼 눌림, 헹굼 단계 끄기 전에 기다림, 직전 주기에 취소한 커피의 유닛 복귀를 기다림 예, 직전 주기에 기억한 스팀 버튼 안 눌림, 직전 주기에 헹굼 단계 관계없음, 직전 주기에 쓰지 않은 시간 1799.9초 → 상태 동작 중, 고장 번호 없음, 취소한 커피의 유닛 복귀를 기다림 예 (`btn_power`=0, `boiler_temp_dc`=951, `unit_at_home`=0, `btn_steam`=1, `rinse`=OffWait, `pre(return_wait)`=1, `pre(steam_seen)`=0, `pre(rinse)`=NoRinse, `pre(idle_ms)`=1799900) | `machine_state`=3, `fault_code`=0, `return_wait`=1 | 확인 필요 |
| faults-S6138 | 보일러 160.1℃, 원위치 스위치 0, 물 보충 표시 켜짐, 직전 주기에 상태 예열 중, 직전 주기에 고장 번호 없음, 직전 주기에 취소한 커피의 유닛 복귀를 기다림 예 → 상태 예열 중, 고장 번호 1(온도 센서), 취소한 커피의 유닛 복귀를 기다림 예 (`boiler_temp_dc`=1601, `unit_at_home`=0, `need_water`=1, `pre(machine_state)`=1, `pre(fault_code)`=0, `pre(return_wait)`=1) | `machine_state`=1, `fault_code`=1, `return_wait`=1 | 확인 필요 |
| faults-S6139 | 보일러 160.0℃, 원위치 스위치 0, 물 모자람 알림 남은 시간 0.001초, 직전 주기에 그라인더 회전, 직전 주기에 온수·스팀 상태 없음, 직전 주기에 취소한 커피의 유닛 복귀를 기다림 예 → 상태 예열 중, 고장 번호 2(과열), 취소한 커피의 유닛 복귀를 기다림 예 (`boiler_temp_dc`=1600, `unit_at_home`=0, `notice_ms`=1, `pre(grinder_on)`=1, `pre(service_state)`=0, `pre(return_wait)`=1) | `machine_state`=1, `fault_code`=2, `return_wait`=1 | 확인 필요 |
| faults-S6140 | 보일러 95.1℃, 원위치 스위치 0, 온수·스팀 상태 식히는 중, 직전 주기에 고장 번호 1(온도 센서), 직전 주기에 취소한 커피의 유닛 복귀를 기다림 예 → 상태 동작 중, 고장 번호 없음, 취소한 커피의 유닛 복귀를 기다림 예 (`boiler_temp_dc`=951, `unit_at_home`=0, `service_state`=5, `pre(fault_code)`=1, `pre(return_wait)`=1) | `machine_state`=3, `fault_code`=0, `return_wait`=1 | 확인 필요 |
| faults-S6141 | 원위치 스위치 0, 온수·스팀 상태 식히는 중, 직전 주기에 고장 번호 2(과열), 직전 주기에 취소한 커피의 유닛 복귀를 기다림 예 → 상태 동작 중, 고장 번호 없음, 취소한 커피의 유닛 복귀를 기다림 예 (`unit_at_home`=0, `service_state`=5, `pre(fault_code)`=2, `pre(return_wait)`=1) | `machine_state`=3, `fault_code`=0, `return_wait`=1 | 확인 필요 |
| faults-S6142 | 유닛 모터 원위치 방향, 온수·스팀 상태 식히는 중, 직전 주기에 고장 번호 3(급수 이상), 직전 주기에 취소한 커피의 유닛 복귀를 기다림 예 → 상태 동작 중, 고장 번호 없음, 취소한 커피의 유닛 복귀를 기다림 예 (`unit_motor`=2, `service_state`=5, `pre(fault_code)`=3, `pre(return_wait)`=1) | `machine_state`=3, `fault_code`=0, `return_wait`=1 | 확인 필요 |
| faults-S6143 | 전원 버튼 안 눌림, 보일러 93.0℃, 원위치 스위치 0, 직전 주기에 상태 예열 중, 직전 주기에 고장 번호 없음, 직전 주기에 이번 유닛 동작 시간 0.9초, 직전 주기에 취소한 커피의 유닛 복귀를 기다림 예, 직전 주기에 쓰지 않은 시간 0.1초 → 상태 예열 중, 고장 번호 없음, 취소한 커피의 유닛 복귀를 기다림 예 (`btn_power`=0, `boiler_temp_dc`=930, `unit_at_home`=0, `pre(machine_state)`=1, `pre(fault_code)`=0, `pre(move_ms)`=900, `pre(return_wait)`=1, `pre(idle_ms)`=100) | `machine_state`=1, `fault_code`=0, `return_wait`=1 | 확인 필요 |
| faults-S6144 | 전원 버튼 안 눌림, 보일러 92.9℃, 원위치 스위치 0, 직전 주기에 그라인더 회전, 직전 주기에 온수·스팀 상태 없음, 직전 주기에 취소한 커피의 유닛 복귀를 기다림 예, 직전 주기에 헹굼 단계 관계없음, 직전 주기에 쓰지 않은 시간 0.1초 → 상태 예열 중, 고장 번호 없음, 취소한 커피의 유닛 복귀를 기다림 예 (`btn_power`=0, `boiler_temp_dc`=929, `unit_at_home`=0, `pre(grinder_on)`=1, `pre(service_state)`=0, `pre(return_wait)`=1, `pre(rinse)`=NoRinse, `pre(idle_ms)`=100) | `machine_state`=1, `fault_code`=0, `return_wait`=1 | 확인 필요 |
| faults-S6145 | 압착 위치 스위치 0, 유닛 모터 정지, 단계 압착 위치로 이동, 유닛을 멈춰 둠 아님, 직전 주기에 이번 유닛 동작 시간 7.9초, 직전 주기에 반대쪽으로 뺀 횟수 1번 → 유닛 목표 압착 위치, 반대쪽으로 빼는 중 예 (`unit_at_press`=0, `unit_motor`=0, `phase`=Press, `unit_paused`=0, `pre(move_ms)`=7900, `pre(unit_tries)`=1) | `unit_goal`=1, `unit_back`=1 | 확인 필요 |
| faults-S6146 | 고장 번호 4(유닛 걸림), 직전 주기에 이번 유닛 동작 시간 7.9초, 직전 주기에 반대쪽으로 뺀 횟수 0번 → 유닛 목표 없음, 반대쪽으로 빼는 중 아님 (`fault_code`=4, `pre(move_ms)`=7900, `pre(unit_tries)`=0) | `unit_goal`=0, `unit_back`=0 | 확인 필요 |
| faults-S6147 | 유닛 모터 압착 방향, 단계 압착 위치로 이동, 직전 주기에 이번 유닛 동작 시간 0.1초, 직전 주기에 반대쪽으로 빼는 중 예 → 유닛 목표 압착 위치, 반대쪽으로 빼는 중 아님 (`unit_motor`=1, `phase`=Press, `pre(move_ms)`=100, `pre(unit_back)`=1) | `unit_goal`=1, `unit_back`=0 | 확인 필요 |
| faults-S6148 | 단계 압착 위치로 이동, 반대쪽으로 뺀 횟수 1번, 직전 주기에 이번 유닛 동작 시간 7.899초, 직전 주기에 유닛을 멈춰 둠 아님 → 유닛 목표 압착 위치, 반대쪽으로 빼는 중 아님 (`phase`=Press, `unit_tries`=1, `pre(move_ms)`=7899, `pre(unit_paused)`=0) | `unit_goal`=1, `unit_back`=0 | 확인 필요 |
| faults-S6149 | 유닛 모터 원위치 방향, 단계 압착 위치로 이동, 직전 주기에 이번 유닛 동작 시간 0.899초, 직전 주기에 유닛을 멈춰 둠 아님 → 유닛 목표 압착 위치, 반대쪽으로 빼는 중 예 (`unit_motor`=2, `phase`=Press, `pre(move_ms)`=899, `pre(unit_paused)`=0) | `unit_goal`=1, `unit_back`=1 | 확인 필요 |
| faults-S6150 | 유닛 모터 압착 방향, 단계 압착 위치로 이동, 반대쪽으로 뺀 횟수 1번, 직전 주기에 이번 유닛 동작 시간 0.1초 → 유닛 목표 압착 위치, 반대쪽으로 빼는 중 아님 (`unit_motor`=1, `phase`=Press, `unit_tries`=1, `pre(move_ms)`=100) | `unit_goal`=1, `unit_back`=0 | 확인 필요 |
| faults-S6151 | 단계 압착 위치로 이동, 반대쪽으로 뺀 횟수 1번, 직전 주기에 이번 유닛 동작 시간 0.9초, 직전 주기에 반대쪽으로 빼는 중 예, 직전 주기에 유닛을 멈춰 둠 아님 → 유닛 목표 압착 위치, 반대쪽으로 빼는 중 아님 (`phase`=Press, `unit_tries`=1, `pre(move_ms)`=900, `pre(unit_back)`=1, `pre(unit_paused)`=0) | `unit_goal`=1, `unit_back`=0 | 확인 필요 |
| faults-S1 | 스팀이 나오는 중 보일러가 145.1℃가 됨 → 고장 번호 2를 띄우고 예열 중으로 표시하며 스팀 밸브, 히터, 펌프, 모터를 모두 멈춘다 (`btn_power`=0, `boiler_temp_dc`=1451, `unit_at_home`=1, `unit_at_press`=0, `pre(machine_state)`=3, `pre(service_state)`=4, `pre(rinse)`=NoRinse, `pre(fault_code)`=0) | `fault_code`=2, `machine_state`=1, `service_state`=0, `heater_on`=0, `grinder_on`=0, `pump_on`=0, `unit_motor`=0, `valve_brew`=0, `valve_hot_water`=0, `valve_steam`=0 | 승인 · 담당자 · 2026-12-24 |
| faults-S2 | 과열(2)로 멈춘 뒤 130.1℃에서 확인 버튼을 누름 → 해제되지 않는다 (`btn_ack`=1, `pre(ack_seen)`=0, `boiler_temp_dc`=1301, `pre(fault_code)`=2) | `fault_code`=2 | 승인 · 담당자 · 2026-12-24 |
| faults-S3 | 과열(2)로 멈춘 뒤 130.0℃에서 확인 버튼을 누름, 물통과 물받이 정상 → 해제되고, 바로 준비가 되지 않고 온수 노즐로 물을 흘려 95.0℃까지 식힌다 (`btn_ack`=1, `pre(ack_seen)`=0, `btn_power`=0, `boiler_temp_dc`=1300, `unit_at_home`=1, `unit_at_press`=0, `tank_present`=1, `tank_level_ml`=1000, `tray_present`=1, `tray_full`=0, `pre(machine_state)`=1, `pre(fault_code)`=2, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0) | `fault_code`=0, `machine_state`=3, `service_state`=5, `valve_hot_water`=1 | 승인 · 담당자 · 2026-12-24 |
| faults-S4 | 1잔 추출을 시작한 뒤 물이 3초 동안 전혀 흐르지 않음 → 고장 번호 3, 커피를 취소하고 펌프를 멈춘다 (`btn_power`=0, `boiler_temp_dc`=930, `flow_dml`=0, `unit_at_home`=0, `unit_at_press`=1, `pre(phase)`=Brew, `pre(valve_brew)`=1, `pre(pump_on)`=1, `pre(dry_ms)`=2900, `pre(off_pending)`=0, `pre(fault_code)`=0) | `fault_code`=3, `machine_state`=1, `drink_type`=0, `pump_on`=0 | 승인 · 담당자 · 2026-12-24 |
| faults-S6 | 압착 위치로 세 번째 보낸 지 8초인데 닿지 않음, 93.0℃ → 고장 번호 4, 커피를 취소하고 바로 준비로 표시하며 유닛은 그 자리에 멈춘다 (`btn_power`=0, `boiler_temp_dc`=930, `unit_at_home`=0, `unit_at_press`=0, `pre(phase)`=Press, `pre(unit_goal)`=1, `pre(unit_back)`=0, `pre(unit_tries)`=2, `pre(unit_paused)`=0, `pre(move_ms)`=7900, `pre(off_pending)`=0, `pre(fault_code)`=0, `pre(pump_on)`=0) | `fault_code`=4, `machine_state`=2, `unit_motor`=0, `drink_type`=0 | 승인 · 담당자 · 2026-12-24 |
| faults-S7 | 유닛 걸림(4)인 채 준비 상태에서 온수 버튼을 누름, 물통과 물받이 정상 → 4가 뜬 채 온수가 나온다 (`btn_power`=0, `btn_espresso`=0, `btn_americano`=0, `btn_hot_water`=1, `btn_ack`=0, `boiler_temp_dc`=930, `unit_at_home`=0, `unit_at_press`=0, `tank_present`=1, `tank_level_ml`=1000, `tray_present`=1, `tray_full`=0, `pre(machine_state)`=2, `pre(fault_code)`=4, `pre(hot_water_seen)`=0, `pre(pump_on)`=0) | `fault_code`=4, `service_state`=1, `pump_on`=1 | 승인 · 담당자 · 2026-12-24 |
| faults-S8 | 커피를 뽑은 뒤 급수 이상(3)인 채 전원 버튼을 누름 → 헹구지 않고 바로 꺼지고 3은 계속 떠 있다 (`btn_power`=1, `btn_ack`=0, `boiler_temp_dc`=930, `pre(power_seen)`=0, `pre(machine_state)`=1, `pre(fault_code)`=3, `pre(coffee_made)`=1) | `machine_state`=0, `fault_code`=3, `rinse_active`=0 | 승인 · 담당자 · 2026-12-24 |
| faults-S9 | 25.0℃에서 켜 예열하는 동안 유닛이 걸림(4), 유닛이 원위치가 아닌 채 93.0℃가 됨 (직전 주기에 켠 뒤로 준비가 된 적 없음) → 켤 때 헹굼을 건너뛰고 준비가 된다 (`btn_power`=0, `btn_ack`=0, `boiler_temp_dc`=930, `unit_at_home`=0, `unit_at_press`=0, `pre(machine_state)`=1, `pre(rinse)`=Due, `pre(fault_code)`=4, `pre(bean_ms)`=0, `pre(pump_on)`=0, `pre(ready_seen)`=0) | `machine_state`=2, `rinse`=NoRinse, `rinse_active`=0, `fault_code`=4 | 확인 필요 |
| faults-S5 | 추출 중 급수 이상(3)이 나고 10초 뒤 94.0℃에서 해제, 유닛은 아직 압착 위치, 절전 꺼짐 → 예열 중인 채 유닛을 원위치로 돌리고, 닿은 뒤에 준비가 된다 (`power_save_sw`=0, `btn_ack`=1, `pre(ack_seen)`=0, `btn_power`=0, `boiler_temp_dc`=940, `unit_at_home`=0, `unit_at_press`=1, `pre(machine_state)`=1, `pre(fault_code)`=3, `pre(return_wait)`=1, `pre(pump_off_ms)`=2000, `pre(idle_ms)`=10000, `tray_present`=1, `grounds_present`=1, `pre(unit_hold)`=0, `pre(pump_on)`=0, `pre(unit_goal)`=0) | `fault_code`=0, `machine_state`=1, `unit_motor`=2 | 승인 · 담당자 · 2026-12-24 |
| faults-S11 | 유닛 걸림(4)인 채 온수를 내보내다가 물이 3초 동안 전혀 흐르지 않음 → 고장 번호가 3으로 바뀌고 모두 멈춘다 (`btn_power`=0, `boiler_temp_dc`=930, `flow_dml`=0, `unit_at_home`=0, `unit_at_press`=0, `pre(machine_state)`=3, `pre(service_state)`=1, `pre(rinse)`=NoRinse, `pre(fault_code)`=4, `pre(pump_on)`=1, `pre(dry_ms)`=2900) | `fault_code`=3, `machine_state`=1, `service_state`=0, `heater_on`=0, `grinder_on`=0, `pump_on`=0, `unit_motor`=0, `valve_brew`=0, `valve_hot_water`=0, `valve_steam`=0 | 승인 · 담당자 · 2026-12-24 |
| faults-S12 | 커피가 끝나면 꺼질 예정으로 만드는 중에 과열(2)이 남 → 커피를 끝내지 않고 바로 꺼진다 (`boiler_temp_dc`=1451, `pre(phase)`=Grind, `pre(off_pending)`=1, `pre(fault_code)`=0) | `machine_state`=0, `fault_code`=2, `grinder_on`=0 | 승인 · 담당자 · 2026-12-24 |
| faults-S10 | 찌꺼기통이 빠진 채 유닛 걸림(4)을 해제함, 유닛은 원위치가 아님 (우유 세척 버튼 안 누름) → 고장은 해제되고 준비를 유지하지만, 통을 끼울 때까지 유닛 모터는 멈춰 있다 (`btn_ack`=1, `pre(ack_seen)`=0, `btn_power`=0, `btn_espresso`=0, `btn_americano`=0, `btn_hot_water`=0, `btn_steam`=0, `boiler_temp_dc`=930, `unit_at_home`=0, `unit_at_press`=0, `grounds_present`=0, `pre(machine_state)`=2, `pre(fault_code)`=4, `pre(pump_off_ms)`=2000, `pre(idle_ms)`=0, `pre(pump_on)`=0, `pre(unit_goal)`=0, `btn_milk_clean`=0) | `fault_code`=0, `unit_motor`=0, `unit_hold`=1, `machine_state`=2 | 확인 필요 |
| faults-S20001 | 보일러 145.0℃, 확인 버튼 안 눌림, 취소한 커피의 유닛 복귀를 기다림 예, 직전 주기에 이번 유닛 동작 시간 7.9초, 직전 주기에 반대쪽으로 뺀 횟수 2번, 직전 주기에 유닛을 멈춰 둠 아님, 직전 주기에 물이 안 흐른 시간 2.9초 → 고장 번호 3(급수 이상) (`boiler_temp_dc`=1450, `btn_ack`=0, `return_wait`=1, `pre(move_ms)`=7900, `pre(unit_tries)`=2, `pre(unit_paused)`=0, `pre(dry_ms)`=2900) | `fault_code`=3 | 확인 필요 |
| faults-S20002 | 보일러 0.0℃, 원위치 스위치 0, 직전 주기에 이번 유닛 동작 시간 7.9초, 직전 주기에 반대쪽으로 뺀 횟수 2번, 직전 주기에 유닛을 멈춰 둠 아님, 직전 주기에 물이 안 흐른 시간 0.1초 → 고장 번호 1(온도 센서) (`boiler_temp_dc`=0, `unit_at_home`=0, `pre(move_ms)`=7900, `pre(unit_tries)`=2, `pre(unit_paused)`=0, `pre(dry_ms)`=100) | `fault_code`=1 | 확인 필요 |
| faults-S20003 | 보일러 160.1℃, 원위치 스위치 0, 직전 주기에 이번 유닛 동작 시간 7.9초, 직전 주기에 반대쪽으로 뺀 횟수 2번, 직전 주기에 유닛을 멈춰 둠 아님, 직전 주기에 물이 안 흐른 시간 0.1초 → 고장 번호 1(온도 센서) (`boiler_temp_dc`=1601, `unit_at_home`=0, `pre(move_ms)`=7900, `pre(unit_tries)`=2, `pre(unit_paused)`=0, `pre(dry_ms)`=100) | `fault_code`=1 | 확인 필요 |
| faults-S20004 | 보일러 160.0℃, 원위치 스위치 0, 직전 주기에 이번 유닛 동작 시간 7.9초, 직전 주기에 반대쪽으로 뺀 횟수 2번, 직전 주기에 유닛을 멈춰 둠 아님, 직전 주기에 물이 안 흐른 시간 0.1초 → 고장 번호 2(과열) (`boiler_temp_dc`=1600, `unit_at_home`=0, `pre(move_ms)`=7900, `pre(unit_tries)`=2, `pre(unit_paused)`=0, `pre(dry_ms)`=100) | `fault_code`=2 | 확인 필요 |
| faults-S20005 | 보일러 145.0℃, 이번 0.1초 유량 0.1mL, 직전 주기에 고장 번호 없음, 직전 주기에 반대쪽으로 뺀 횟수 1번, 직전 주기에 물이 안 흐른 시간 2.9초 → 고장 번호 없음 (`boiler_temp_dc`=1450, `flow_dml`=1, `pre(fault_code)`=0, `pre(unit_tries)`=1, `pre(dry_ms)`=2900) | `fault_code`=0 | 확인 필요 |
| faults-S20006 | 압착 위치 스위치 0, 물받이 빠짐, 찌꺼기통 있음, 이번 음료에서 원두를 씀 예, 직전 주기에 통을 끼울 때까지 유닛을 멈춰 둠 아님, 직전 주기에 이번 음료에서 원두를 씀 아님 → 단계 압착 위치로 이동, 유닛 목표 압착 위치, 유닛을 멈춰 둠 예, 통을 끼울 때까지 유닛을 멈춰 둠 아님 (`unit_at_press`=0, `tray_present`=0, `grounds_present`=1, `cup_ground`=1, `pre(unit_hold)`=0, `pre(cup_ground)`=0) | `phase`=Press, `unit_goal`=1, `unit_paused`=1, `unit_hold`=0 | 확인 필요 |
| faults-S20007 | 압착 위치 스위치 0, 찌꺼기통 빠짐, 물받이 표시 꺼짐, 이번 음료에서 원두를 씀 예, 직전 주기에 통을 끼울 때까지 유닛을 멈춰 둠 아님, 직전 주기에 이번 음료에서 원두를 씀 아님 → 단계 압착 위치로 이동, 유닛 목표 압착 위치, 유닛을 멈춰 둠 예, 통을 끼울 때까지 유닛을 멈춰 둠 아님 (`unit_at_press`=0, `grounds_present`=0, `need_tray`=0, `cup_ground`=1, `pre(unit_hold)`=0, `pre(cup_ground)`=0) | `phase`=Press, `unit_goal`=1, `unit_paused`=1, `unit_hold`=0 | 확인 필요 |
| faults-S20008 | 확인 버튼 안 눌림, 물 보충 표시 켜짐, 헹굼 단계 관계없음, 직전 주기에 상태 예열 중, 직전 주기에 고장 번호 2(과열), 직전 주기에 쓰지 않은 시간 1799.9초 → 상태 예열 중, 고장 번호 2(과열) (`btn_ack`=0, `need_water`=1, `rinse`=NoRinse, `pre(machine_state)`=1, `pre(fault_code)`=2, `pre(idle_ms)`=1799900) | `machine_state`=1, `fault_code`=2 | 확인 필요 |
| faults-S20009 | 보일러 0.1℃, 물받이 빠짐, 고장 번호 없음, 직전 주기에 고장 번호 1(온도 센서), 직전 주기에 통을 끼울 때까지 유닛을 멈춰 둠 아님 → 통을 끼울 때까지 유닛을 멈춰 둠 예 (`boiler_temp_dc`=1, `tray_present`=0, `fault_code`=0, `pre(fault_code)`=1, `pre(unit_hold)`=0) | `unit_hold`=1 | 확인 필요 |
| faults-S20010 | 보일러 93.0℃, 물받이 빠짐, 건너뛴 켤 때 헹굼이 남음 예, 직전 주기에 상태 예열 중, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 통을 끼울 때까지 유닛을 멈춰 둠 아님, 직전 주기에 건너뛴 켤 때 헹굼이 남음 예, 직전 주기에 기억한 확인 버튼 안 눌림, 확인 버튼 안 눌림 → 상태 준비, 고장 번호 4(유닛 걸림), 통을 끼울 때까지 유닛을 멈춰 둠 아님, 취소한 커피의 유닛 복귀를 기다림 아님 (`boiler_temp_dc`=930, `tray_present`=0, `rinse_owed`=1, `pre(machine_state)`=1, `pre(fault_code)`=4, `pre(unit_hold)`=0, `pre(rinse_owed)`=1, `pre(ack_seen)`=0, `btn_ack`=0) | `machine_state`=2, `fault_code`=4, `unit_hold`=0, `return_wait`=0 | 확인 필요 |
| faults-S20011 | 보일러 0.0℃, 물받이 빠짐, 확인 버튼 눌림, 직전 주기에 고장 번호 2(과열), 직전 주기에 통을 끼울 때까지 유닛을 멈춰 둠 아님, 직전 주기에 기억한 확인 버튼 눌림 → 통을 끼울 때까지 유닛을 멈춰 둠 아님 (`boiler_temp_dc`=0, `tray_present`=0, `btn_ack`=1, `pre(fault_code)`=2, `pre(unit_hold)`=0, `pre(ack_seen)`=1) | `unit_hold`=0 | 확인 필요 |
| faults-S20012 | 보일러 130.1℃, 물받이 빠짐, 확인 버튼 눌림, 고장 번호 2(과열), 직전 주기에 통을 끼울 때까지 유닛을 멈춰 둠 아님, 직전 주기에 기억한 확인 버튼 안 눌림 → 통을 끼울 때까지 유닛을 멈춰 둠 아님 (`boiler_temp_dc`=1301, `tray_present`=0, `btn_ack`=1, `fault_code`=2, `pre(unit_hold)`=0, `pre(ack_seen)`=0) | `unit_hold`=0 | 확인 필요 |
| faults-S20013 | 보일러 0.0℃, 원위치 스위치 1, 압착 위치 스위치 1, 물받이 빠짐, 확인 버튼 눌림, 고장 번호 1(온도 센서), 직전 주기에 상태 꺼짐, 직전 주기에 통을 끼울 때까지 유닛을 멈춰 둠 아님, 직전 주기에 기억한 확인 버튼 안 눌림 → 통을 끼울 때까지 유닛을 멈춰 둠 아님 (`boiler_temp_dc`=0, `unit_at_home`=1, `unit_at_press`=1, `tray_present`=0, `btn_ack`=1, `fault_code`=1, `pre(machine_state)`=0, `pre(unit_hold)`=0, `pre(ack_seen)`=0) | `unit_hold`=0 | 확인 필요 |
| faults-S20014 | 보일러 160.0℃, 물받이 빠짐, 고장 번호 없음, 직전 주기에 고장 번호 1(온도 센서), 직전 주기에 통을 끼울 때까지 유닛을 멈춰 둠 아님 → 통을 끼울 때까지 유닛을 멈춰 둠 예 (`boiler_temp_dc`=1600, `tray_present`=0, `fault_code`=0, `pre(fault_code)`=1, `pre(unit_hold)`=0) | `unit_hold`=1 | 확인 필요 |
| faults-S20015 | 보일러 160.1℃, 원위치 스위치 1, 압착 위치 스위치 1, 물받이 빠짐, 확인 버튼 눌림, 고장 번호 1(온도 센서), 직전 주기에 상태 꺼짐, 직전 주기에 통을 끼울 때까지 유닛을 멈춰 둠 아님, 직전 주기에 기억한 확인 버튼 안 눌림 → 통을 끼울 때까지 유닛을 멈춰 둠 아님 (`boiler_temp_dc`=1601, `unit_at_home`=1, `unit_at_press`=1, `tray_present`=0, `btn_ack`=1, `fault_code`=1, `pre(machine_state)`=0, `pre(unit_hold)`=0, `pre(ack_seen)`=0) | `unit_hold`=0 | 확인 필요 |
| faults-S20016 | 보일러 130.0℃, 물받이 빠짐, 고장 번호 없음, 직전 주기에 고장 번호 2(과열), 직전 주기에 통을 끼울 때까지 유닛을 멈춰 둠 아님 → 통을 끼울 때까지 유닛을 멈춰 둠 예 (`boiler_temp_dc`=1300, `tray_present`=0, `fault_code`=0, `pre(fault_code)`=2, `pre(unit_hold)`=0) | `unit_hold`=1 | 확인 필요 |
| faults-S20018 | 물받이 빠짐, 확인 버튼 눌림, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 통을 끼울 때까지 유닛을 멈춰 둠 아님, 직전 주기에 기억한 확인 버튼 안 눌림 → 통을 끼울 때까지 유닛을 멈춰 둠 예 (`tray_present`=0, `btn_ack`=1, `pre(fault_code)`=4, `pre(unit_hold)`=0, `pre(ack_seen)`=0) | `unit_hold`=1 | 확인 필요 |
| faults-S20019 | 물받이 빠짐, 확인 버튼 안 눌림, 직전 주기에 통을 끼울 때까지 유닛을 멈춰 둠 예 → 통을 끼울 때까지 유닛을 멈춰 둠 예 (`tray_present`=0, `btn_ack`=0, `pre(unit_hold)`=1) | `unit_hold`=1 | 확인 필요 |
| faults-S13 | 켤 때 유닛이 걸려 헹굼을 건너뛴 준비 상태에서 고장을 해제함, 유닛은 원위치가 아님, 절전 꺼짐 → 예열 중으로 돌아가 유닛을 원위치로 보내고, 헹군 뒤에 준비가 된다 (`power_save_sw`=0, `btn_ack`=1, `pre(ack_seen)`=0, `btn_power`=0, `boiler_temp_dc`=940, `unit_at_home`=0, `unit_at_press`=0, `tank_present`=1, `tank_level_ml`=1000, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `pre(machine_state)`=2, `pre(fault_code)`=4, `pre(rinse_owed)`=1, `pre(rinse)`=NoRinse, `pre(pump_off_ms)`=2000, `pre(idle_ms)`=0, `pre(pump_on)`=0, `pre(unit_goal)`=0) | `fault_code`=0, `machine_state`=1, `rinse`=StartWait, `unit_motor`=2 | 확인 필요 |
| faults-S30001 | 물통 있음, 남은 물 100mL, 물받이 가득 참 아님, 찌꺼기통 있음, 건너뛴 켤 때 헹굼이 남음 예, 켠 뒤로 준비가 된 적 있음, 직전 주기에 고장 번호 3(급수 이상), 직전 주기에 통을 끼울 때까지 유닛을 멈춰 둠 아님, 직전 주기에 켠 뒤로 준비가 된 적 없음 → 상태 준비, 고장 번호 없음, 통을 끼울 때까지 유닛을 멈춰 둠 예, 취소한 커피의 유닛 복귀를 기다림 아님 (`tank_present`=1, `tank_level_ml`=100, `tray_full`=0, `grounds_present`=1, `rinse_owed`=1, `ready_seen`=1, `pre(fault_code)`=3, `pre(unit_hold)`=0, `pre(ready_seen)`=0) | `machine_state`=2, `fault_code`=0, `unit_hold`=1, `return_wait`=0 | 확인 필요 |
| faults-S5001 | 전원 버튼 눌림, 에스프레소 버튼 눌림, 보일러 0.0℃, 원위치 스위치 1, 아메리카노 버튼 안 눌림, 확인 버튼 안 눌림, 라떼 버튼 안 눌림, 헹굼 단계 켤 때 헹굼 예정, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 기억한 전원 버튼 안 눌림, 직전 주기에 기억한 에스프레소 버튼 안 눌림, 직전 주기에 켠 뒤로 커피를 뽑음 아님, 직전 주기에 이번 우유 단계 시간 299.9초 → 상태 예열 중, 고장 번호 1(온도 센서), 커피 단계 없음 (`btn_power`=1, `btn_espresso`=1, `boiler_temp_dc`=0, `unit_at_home`=1, `btn_americano`=0, `btn_ack`=0, `btn_latte`=0, `rinse`=Due, `pre(fault_code)`=4, `pre(power_seen)`=0, `pre(espresso_seen)`=0, `pre(coffee_made)`=0, `pre(milk_ms)`=299900) | `machine_state`=1, `fault_code`=1, `phase`=Idle | 확인 필요 |
| faults-S5002 | 전원 버튼 안 눌림, 에스프레소 버튼 안 눌림, 보일러 0.0℃, 원위치 스위치 0, 물통 빠짐, 아메리카노 버튼 안 눌림, 라떼 버튼 안 눌림, 물 보충 표시 꺼짐, 직전 주기에 꺼질 예정 아님, 직전 주기에 기억한 에스프레소 버튼 안 눌림, 직전 주기에 기억한 아메리카노 버튼 안 눌림, 직전 주기에 만드는 잔 수 2잔, 직전 주기에 기억한 라떼 버튼 안 눌림, 직전 주기에 이번 우유 단계 시간 299.9초 → 상태 꺼짐, 고장 번호 1(온도 센서), 커피 단계 없음 (`btn_power`=0, `btn_espresso`=0, `boiler_temp_dc`=0, `unit_at_home`=0, `tank_present`=0, `btn_americano`=0, `btn_latte`=0, `need_water`=0, `pre(off_pending)`=0, `pre(espresso_seen)`=0, `pre(americano_seen)`=0, `pre(two_cup)`=1, `pre(latte_seen)`=0, `pre(milk_ms)`=299900) | `machine_state`=0, `fault_code`=1, `phase`=Idle | 확인 필요 |
| faults-S5003 | 에스프레소 버튼 눌림, 보일러 0.0℃, 아메리카노 버튼 눌림, 라떼 버튼 눌림, 물 보충 표시 켜짐, 직전 주기에 기억한 에스프레소 버튼 눌림, 직전 주기에 기억한 아메리카노 버튼 눌림, 직전 주기에 기억한 라떼 버튼 눌림, 직전 주기에 우유 단계 스팀 온도로 데우는 중, 직전 주기에 이번 우유 단계 시간 299.899초 → 상태 예열 중, 고장 번호 1(온도 센서), 커피 단계 없음 (`btn_espresso`=1, `boiler_temp_dc`=0, `btn_americano`=1, `btn_latte`=1, `need_water`=1, `pre(espresso_seen)`=1, `pre(americano_seen)`=1, `pre(latte_seen)`=1, `pre(milk)`=MilkHeat, `pre(milk_ms)`=299899) | `machine_state`=1, `fault_code`=1, `phase`=Idle | 확인 필요 |
| faults-S5004 | 전원 버튼 안 눌림, 에스프레소 버튼 안 눌림, 보일러 145.0℃, 원위치 스위치 0, 스팀 버튼 눌림, 아메리카노 버튼 눌림, 라떼 버튼 안 눌림, 켠 뒤로 준비가 된 적 없음, 직전 주기에 온수·스팀 상태 식히는 중, 직전 주기에 기억한 스팀 버튼 안 눌림, 직전 주기에 기억한 아메리카노 버튼 안 눌림, 직전 주기에 헹굼 단계 관계없음, 직전 주기에 켠 뒤로 커피를 뽑음 아님, 직전 주기에 켠 뒤로 준비가 된 적 있음, 직전 주기에 쓰지 않은 시간 1799.9초 → 상태 꺼짐, 고장 번호 3(급수 이상), 커피 단계 없음 (`btn_power`=0, `btn_espresso`=0, `boiler_temp_dc`=1450, `unit_at_home`=0, `btn_steam`=1, `btn_americano`=1, `btn_latte`=0, `ready_seen`=0, `pre(service_state)`=5, `pre(steam_seen)`=0, `pre(americano_seen)`=0, `pre(rinse)`=NoRinse, `pre(coffee_made)`=0, `pre(ready_seen)`=1, `pre(idle_ms)`=1799900) | `machine_state`=0, `fault_code`=3, `phase`=Idle | 확인 필요 |
| faults-S5005 | 보일러 94.9℃, 압착 위치 스위치 1, 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 남은 물 100mL, 라떼 버튼 눌림, 우유 세척 버튼 안 눌림, 우유통 빠짐, 음료 표시 에스프레소, 우유 단계 없음, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 기억한 전원 버튼 안 눌림, 직전 주기에 찌꺼기 잔 수 9잔, 직전 주기에 찌꺼기통이 빠진 시간 0.1초, 직전 주기에 쓰지 않은 시간 1799.9초, 직전 주기에 기억한 라떼 버튼 안 눌림, 직전 주기에 이번 우유 단계 시간 299.9초 → 상태 동작 중, 온수·스팀 상태 없음, 고장 번호 없음, 커피 단계 원위치 대기 (`boiler_temp_dc`=949, `unit_at_press`=1, `btn_hot_water`=0, `btn_steam`=0, `tank_level_ml`=100, `btn_latte`=1, `btn_milk_clean`=0, `milk_present`=0, `drink_type`=1, `milk`=NoMilk, `pre(fault_code)`=4, `pre(power_seen)`=0, `pre(grounds_count)`=9, `pre(grounds_out_ms)`=100, `pre(idle_ms)`=1799900, `pre(latte_seen)`=0, `pre(milk_ms)`=299900) | `machine_state`=3, `service_state`=0, `fault_code`=0, `phase`=WaitHome | 확인 필요 |
| faults-S5006 | 원위치 스위치 0, 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 남은 물 160mL, 라떼 버튼 눌림, 우유 세척 버튼 안 눌림, 우유통 빠짐, 히터 켜짐, 아메리카노 온수 추출을 기다림, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 찌꺼기 잔 수 10잔, 직전 주기에 쓰지 않은 시간 1799.9초, 직전 주기에 기억한 라떼 버튼 안 눌림, 직전 주기에 이번 우유 단계 시간 299.9초 → 상태 동작 중, 온수·스팀 상태 없음, 고장 번호 없음, 커피 단계 원위치 대기 (`unit_at_home`=0, `btn_hot_water`=0, `btn_steam`=0, `tank_level_ml`=160, `btn_latte`=1, `btn_milk_clean`=0, `milk_present`=0, `heater_on`=1, `pour`=Wait, `pre(fault_code)`=4, `pre(grounds_count)`=10, `pre(idle_ms)`=1799900, `pre(latte_seen)`=0, `pre(milk_ms)`=299900) | `machine_state`=3, `service_state`=0, `fault_code`=0, `phase`=WaitHome | 확인 필요 |
| faults-S5007 | 전원 버튼 안 눌림, 보일러 92.9℃, 원위치 스위치 0, 물통 끼워짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참 아님, 찌꺼기통 끼워짐, 확인 버튼 눌림, 우유통 끼워짐, 켠 뒤로 준비가 된 적 없음, 직전 주기에 상태 준비, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 건너뛴 켤 때 헹굼이 남음 아님, 직전 주기에 기억한 확인 버튼 안 눌림, 직전 주기에 찌꺼기 잔 수 5잔, 직전 주기에 기억한 라떼 버튼 안 눌림, 직전 주기에 기억한 우유 세척 버튼 안 눌림, 직전 주기에 씻지 않고 지난 시간 0.1초 → 상태 꺼짐, 온수·스팀 상태 없음, 고장 번호 없음 (`btn_power`=0, `boiler_temp_dc`=929, `unit_at_home`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `btn_ack`=1, `milk_present`=1, `ready_seen`=0, `pre(machine_state)`=2, `pre(fault_code)`=4, `pre(rinse_owed)`=0, `pre(ack_seen)`=0, `pre(grounds_count)`=5, `pre(latte_seen)`=0, `pre(milk_clean_seen)`=0, `pre(milk_dirty_ms)`=100) | `machine_state`=0, `service_state`=0, `fault_code`=0 | 확인 필요 |
| faults-S5008 | 에스프레소 버튼 안 눌림, 압착 위치 스위치 1, 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 남은 물 160mL, 2잔 스위치 1잔, 우유 세척 버튼 안 눌림, 히터 켜짐, 커피 단계 원위치 대기, 아메리카노 온수 없음, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 기억한 전원 버튼 안 눌림, 직전 주기에 기억한 에스프레소 버튼 안 눌림, 직전 주기에 기억한 아메리카노 버튼 안 눌림, 직전 주기에 이번 온수·스팀 상태 시간 299.9초, 직전 주기에 찌꺼기 잔 수 9잔, 직전 주기에 찌꺼기통이 빠진 시간 0.1초, 직전 주기에 쓰지 않은 시간 1799.9초, 직전 주기에 이번 우유 단계 시간 299.9초, 직전 주기에 씻지 않고 지난 시간 599.9초 → 상태 동작 중, 온수·스팀 상태 없음, 음료 표시 없음, 고장 번호 없음, 헹굼 단계 관계없음 (`btn_espresso`=0, `unit_at_press`=1, `btn_hot_water`=0, `btn_steam`=0, `tank_level_ml`=160, `two_cup_sw`=0, `btn_milk_clean`=0, `heater_on`=1, `phase`=WaitHome, `pour`=NoPour, `pre(fault_code)`=4, `pre(power_seen)`=0, `pre(espresso_seen)`=0, `pre(americano_seen)`=0, `pre(service_ms)`=299900, `pre(grounds_count)`=9, `pre(grounds_out_ms)`=100, `pre(idle_ms)`=1799900, `pre(milk_ms)`=299900, `pre(milk_dirty_ms)`=599900) | `machine_state`=3, `service_state`=0, `drink_type`=0, `fault_code`=0, `rinse`=NoRinse | 확인 필요 |
| faults-S5009 | 전원 버튼 안 눌림, 보일러 95.1℃, 원위치 스위치 0, 물통 끼워짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참 아님, 찌꺼기통 끼워짐, 확인 버튼 눌림, 라떼 버튼 눌림, 우유 세척 버튼 눌림, 우유통 끼워짐, 켠 뒤로 준비가 된 적 없음, 직전 주기에 상태 준비, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 건너뛴 켤 때 헹굼이 남음 아님, 직전 주기에 기억한 확인 버튼 안 눌림, 직전 주기에 찌꺼기 잔 수 5잔, 직전 주기에 씻지 않고 지난 시간 0.1초 → 상태 꺼짐, 온수·스팀 상태 없음, 고장 번호 없음 (`btn_power`=0, `boiler_temp_dc`=951, `unit_at_home`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `btn_ack`=1, `btn_latte`=1, `btn_milk_clean`=1, `milk_present`=1, `ready_seen`=0, `pre(machine_state)`=2, `pre(fault_code)`=4, `pre(rinse_owed)`=0, `pre(ack_seen)`=0, `pre(grounds_count)`=5, `pre(milk_dirty_ms)`=100) | `machine_state`=0, `service_state`=0, `fault_code`=0 | 확인 필요 |
| faults-S5010 | 전원 버튼 안 눌림, 보일러 92.9℃, 원위치 스위치 0, 물통 끼워짐, 남은 물 160mL, 물받이 끼워짐, 물받이 가득 참 아님, 찌꺼기통 끼워짐, 2잔 스위치 1잔, 확인 버튼 눌림, 라떼 버튼 눌림, 켠 뒤로 준비가 된 적 없음, 직전 주기에 상태 준비, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 건너뛴 켤 때 헹굼이 남음 아님, 직전 주기에 기억한 에스프레소 버튼 안 눌림, 직전 주기에 기억한 확인 버튼 안 눌림, 직전 주기에 기억한 아메리카노 버튼 안 눌림, 직전 주기에 찌꺼기 잔 수 5잔, 직전 주기에 기억한 라떼 버튼 안 눌림, 직전 주기에 씻지 않고 지난 시간 0.1초 → 상태 꺼짐, 온수·스팀 상태 없음, 고장 번호 없음, 커피 단계 없음 (`btn_power`=0, `boiler_temp_dc`=929, `unit_at_home`=0, `tank_present`=1, `tank_level_ml`=160, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `two_cup_sw`=0, `btn_ack`=1, `btn_latte`=1, `ready_seen`=0, `pre(machine_state)`=2, `pre(fault_code)`=4, `pre(rinse_owed)`=0, `pre(espresso_seen)`=0, `pre(ack_seen)`=0, `pre(americano_seen)`=0, `pre(grounds_count)`=5, `pre(latte_seen)`=0, `pre(milk_dirty_ms)`=100) | `machine_state`=0, `service_state`=0, `fault_code`=0, `phase`=Idle | 확인 필요 |
| faults-S5011 | 전원 버튼 안 눌림, 에스프레소 버튼 눌림, 보일러 92.9℃, 원위치 스위치 0, 물통 끼워짐, 남은 물 160mL, 물받이 끼워짐, 물받이 가득 참 아님, 찌꺼기통 끼워짐, 아메리카노 버튼 눌림, 2잔 스위치 1잔, 확인 버튼 눌림, 라떼 버튼 눌림, 우유통 끼워짐, 켠 뒤로 준비가 된 적 없음, 직전 주기에 상태 준비, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 건너뛴 켤 때 헹굼이 남음 아님, 직전 주기에 기억한 확인 버튼 안 눌림, 직전 주기에 찌꺼기 잔 수 5잔, 직전 주기에 기억한 라떼 버튼 안 눌림, 직전 주기에 씻지 않고 지난 시간 599.9초 → 상태 꺼짐, 온수·스팀 상태 없음, 고장 번호 없음, 커피 단계 없음 (`btn_power`=0, `btn_espresso`=1, `boiler_temp_dc`=929, `unit_at_home`=0, `tank_present`=1, `tank_level_ml`=160, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `btn_americano`=1, `two_cup_sw`=0, `btn_ack`=1, `btn_latte`=1, `milk_present`=1, `ready_seen`=0, `pre(machine_state)`=2, `pre(fault_code)`=4, `pre(rinse_owed)`=0, `pre(ack_seen)`=0, `pre(grounds_count)`=5, `pre(latte_seen)`=0, `pre(milk_dirty_ms)`=599900) | `machine_state`=0, `service_state`=0, `fault_code`=0, `phase`=Idle | 확인 필요 |
| faults-S5012 | 전원 버튼 눌림, 에스프레소 버튼 눌림, 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 남은 물 160mL, 아메리카노 버튼 눌림, 우유 세척 버튼 안 눌림, 갈 원두 양 7초, 아메리카노 온수 없음, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 기억한 에스프레소 버튼 눌림, 직전 주기에 찌꺼기 잔 수 10잔, 직전 주기에 쓰지 않은 시간 1799.9초, 직전 주기에 우유 라인 안 씻은 상태, 직전 주기에 씻지 않고 지난 시간 599.899초 → 상태 동작 중, 온수·스팀 상태 없음, 음료 표시 없음, 고장 번호 없음, 헹굼 단계 관계없음 (`btn_power`=1, `btn_espresso`=1, `btn_hot_water`=0, `btn_steam`=0, `tank_level_ml`=160, `btn_americano`=1, `btn_milk_clean`=0, `grind_ms`=7000, `pour`=NoPour, `pre(fault_code)`=4, `pre(espresso_seen)`=1, `pre(grounds_count)`=10, `pre(idle_ms)`=1799900, `pre(milk_line)`=Dirty, `pre(milk_dirty_ms)`=599899) | `machine_state`=3, `service_state`=0, `drink_type`=0, `fault_code`=0, `rinse`=NoRinse | 확인 필요 |
| faults-S5013 | 에스프레소 버튼 안 눌림, 스팀 버튼 안 눌림, 남은 물 100mL, 라떼 버튼 눌림, 우유 세척 버튼 안 눌림, 우유통 끼워짐, 온수 밸브 열림, 유닛을 보낼 위치 원위치, 직전 주기에 상태 준비, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 찌꺼기 잔 수 5잔, 직전 주기에 쓰지 않은 시간 1799.9초, 직전 주기에 기억한 라떼 버튼 안 눌림, 직전 주기에 씻지 않고 지난 시간 0.1초 → 상태 동작 중, 온수·스팀 상태 온수 나오는 중, 고장 번호 없음, 커피 단계 없음 (`btn_espresso`=0, `btn_steam`=0, `tank_level_ml`=100, `btn_latte`=1, `btn_milk_clean`=0, `milk_present`=1, `valve_hot_water`=1, `unit_goal`=2, `pre(machine_state)`=2, `pre(fault_code)`=4, `pre(grounds_count)`=5, `pre(idle_ms)`=1799900, `pre(latte_seen)`=0, `pre(milk_dirty_ms)`=100) | `machine_state`=3, `service_state`=1, `fault_code`=0, `phase`=Idle | 확인 필요 |
| faults-S5015 | 에스프레소 버튼 눌림, 원위치 스위치 1, 확인 버튼 눌림, 라떼 버튼 안 눌림, 우유 밸브 열림, 직전 주기에 상태 준비, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 기억한 에스프레소 버튼 안 눌림, 직전 주기에 기억한 확인 버튼 안 눌림, 직전 주기에 찌꺼기 잔 수 5잔, 직전 주기에 쓰지 않은 시간 1799.9초, 직전 주기에 기억한 라떼 버튼 안 눌림 → 상태 동작 중, 온수·스팀 상태 없음, 음료 표시 없음, 고장 번호 없음, 커피 단계 없음, 헹굼 단계 관계없음, 우유 단계 우유 라인 세척 중 (`btn_espresso`=1, `unit_at_home`=1, `btn_ack`=1, `btn_latte`=0, `valve_milk`=1, `pre(machine_state)`=2, `pre(fault_code)`=4, `pre(espresso_seen)`=0, `pre(ack_seen)`=0, `pre(grounds_count)`=5, `pre(idle_ms)`=1799900, `pre(latte_seen)`=0) | `machine_state`=3, `service_state`=0, `drink_type`=0, `fault_code`=0, `phase`=Idle, `rinse`=NoRinse, `milk`=Wash | 확인 필요 |
| faults-S5016 | 스팀 밸브 열림, 우유 단계 우유 거품 중 → 고장 번호 없음, 우유 밸브 열림 (`valve_steam`=1, `milk`=Froth) | `fault_code`=0, `valve_milk`=1 | 확인 필요 |
| faults-S5017 | 물받이 끼워짐, 찌꺼기통 끼워짐, 우유 단계 우유 거품 중 → 고장 번호 없음, 우유 밸브 열림 (`tray_present`=1, `grounds_present`=1, `milk`=Froth) | `fault_code`=0, `valve_milk`=1 | 확인 필요 |
| faults-S5018 | 확인 버튼 안 눌림, 우유 단계 우유 라인 세척 중, 직전 주기에 고장 번호 4(유닛 걸림) → 고장 번호 4(유닛 걸림), 우유 밸브 열림 (`btn_ack`=0, `milk`=Wash, `pre(fault_code)`=4) | `fault_code`=4, `valve_milk`=1 | 확인 필요 |
| faults-S5019 | 보일러 0.0℃, 상태 예열 중, 직전 주기에 상태 꺼짐, 직전 주기에 고장 번호 없음, 직전 주기에 이번 우유 단계 시간 299.9초 → 고장 번호 1(온도 센서) (`boiler_temp_dc`=0, `machine_state`=1, `pre(machine_state)`=0, `pre(fault_code)`=0, `pre(milk_ms)`=299900) | `fault_code`=1 | 확인 필요 |
| faults-S5020 | 보일러 95.0℃, 원위치 스위치 0, 스팀 버튼 안 눌림, 물통 빠짐, 물 보충 표시 켜짐, 직전 주기에 이번 유닛 동작 시간 7.9초, 직전 주기에 유닛을 보낼 위치 원위치, 직전 주기에 반대쪽으로 뺀 횟수 2번, 직전 주기에 유닛 이동 멈춤 아님, 직전 주기에 기억한 전원 버튼 안 눌림, 직전 주기에 이번 온수·스팀 상태 시간 299.9초, 직전 주기에 쓰지 않은 시간 1799.9초, 직전 주기에 우유 단계 추출이 끝나기를 기다림, 직전 주기에 이번 우유 단계 시간 299.9초 → 상태 준비, 고장 번호 4(유닛 걸림) (`boiler_temp_dc`=950, `unit_at_home`=0, `btn_steam`=0, `tank_present`=0, `need_water`=1, `pre(move_ms)`=7900, `pre(unit_goal)`=2, `pre(unit_tries)`=2, `pre(unit_paused)`=0, `pre(power_seen)`=0, `pre(service_ms)`=299900, `pre(idle_ms)`=1799900, `pre(milk)`=MilkWait, `pre(milk_ms)`=299900) | `machine_state`=2, `fault_code`=4 | 확인 필요 |
| faults-S5021 | 전원 버튼 안 눌림, 보일러 95.0℃, 원위치 스위치 0, 직전 주기에 이번 유닛 동작 시간 7.9초, 직전 주기에 반대쪽으로 뺀 횟수 2번, 직전 주기에 유닛 이동 멈춤 아님, 직전 주기에 꺼질 예정 아님, 직전 주기에 우유 라인 표시 데우는 중, 직전 주기에 이번 우유 단계 시간 299.9초 → 상태 꺼짐, 고장 번호 4(유닛 걸림) (`btn_power`=0, `boiler_temp_dc`=950, `unit_at_home`=0, `pre(move_ms)`=7900, `pre(unit_tries)`=2, `pre(unit_paused)`=0, `pre(off_pending)`=0, `pre(milk_state)`=1, `pre(milk_ms)`=299900) | `machine_state`=0, `fault_code`=4 | 확인 필요 |
| faults-S5022 | 보일러 91.9℃, 원위치 스위치 0, 히터 켜짐, 직전 주기에 이번 유닛 동작 시간 7.9초, 직전 주기에 반대쪽으로 뺀 횟수 2번, 직전 주기에 유닛 이동 멈춤 아님, 직전 주기에 우유 단계 스팀 온도로 데우는 중, 직전 주기에 이번 우유 단계 시간 299.899초 → 상태 준비, 고장 번호 4(유닛 걸림) (`boiler_temp_dc`=919, `unit_at_home`=0, `heater_on`=1, `pre(move_ms)`=7900, `pre(unit_tries)`=2, `pre(unit_paused)`=0, `pre(milk)`=MilkHeat, `pre(milk_ms)`=299899) | `machine_state`=2, `fault_code`=4 | 확인 필요 |
| faults-S5023 | 보일러 95.1℃, 원위치 스위치 0, 물 보충 표시 켜짐, 직전 주기에 커피 단계 분쇄, 직전 주기에 이번 유닛 동작 시간 7.9초, 직전 주기에 반대쪽으로 뺀 횟수 2번, 직전 주기에 유닛 이동 멈춤 아님, 직전 주기에 라떼 제조 표시 꺼짐 → 상태 준비, 고장 번호 4(유닛 걸림) (`boiler_temp_dc`=951, `unit_at_home`=0, `need_water`=1, `pre(phase)`=Grind, `pre(move_ms)`=7900, `pre(unit_tries)`=2, `pre(unit_paused)`=0, `pre(latte_active)`=0) | `machine_state`=2, `fault_code`=4 | 확인 필요 |
| faults-S5024 | 보일러 87.9℃, 압착 위치 스위치 1, 스팀 버튼 안 눌림, 물통 빠짐, 히터 켜짐, 직전 주기에 이번 유닛 동작 시간 7.9초, 직전 주기에 유닛을 보낼 위치 원위치, 직전 주기에 반대쪽으로 뺀 횟수 2번, 직전 주기에 유닛 이동 멈춤 아님, 직전 주기에 기억한 전원 버튼 안 눌림, 직전 주기에 이번 온수·스팀 상태 시간 299.901초, 직전 주기에 쓰지 않은 시간 1799.9초, 직전 주기에 우유 단계 추출이 끝나기를 기다림, 직전 주기에 이번 우유 단계 시간 299.9초 → 상태 예열 중, 고장 번호 4(유닛 걸림) (`boiler_temp_dc`=879, `unit_at_press`=1, `btn_steam`=0, `tank_present`=0, `heater_on`=1, `pre(move_ms)`=7900, `pre(unit_goal)`=2, `pre(unit_tries)`=2, `pre(unit_paused)`=0, `pre(power_seen)`=0, `pre(service_ms)`=299901, `pre(idle_ms)`=1799900, `pre(milk)`=MilkWait, `pre(milk_ms)`=299900) | `machine_state`=1, `fault_code`=4 | 확인 필요 |
| faults-S5025 | 전원 버튼 안 눌림, 보일러 87.9℃, 원위치 스위치 0, 직전 주기에 이번 유닛 동작 시간 7.9초, 직전 주기에 반대쪽으로 뺀 횟수 2번, 직전 주기에 유닛 이동 멈춤 아님, 직전 주기에 꺼질 예정 아님, 직전 주기에 우유 라인 표시 데우는 중, 직전 주기에 이번 우유 단계 시간 299.9초 → 상태 꺼짐, 고장 번호 4(유닛 걸림) (`btn_power`=0, `boiler_temp_dc`=879, `unit_at_home`=0, `pre(move_ms)`=7900, `pre(unit_tries)`=2, `pre(unit_paused)`=0, `pre(off_pending)`=0, `pre(milk_state)`=1, `pre(milk_ms)`=299900) | `machine_state`=0, `fault_code`=4 | 확인 필요 |
| faults-S5026 | 보일러 87.9℃, 원위치 스위치 0, 히터 켜짐, 직전 주기에 이번 유닛 동작 시간 7.9초, 직전 주기에 반대쪽으로 뺀 횟수 2번, 직전 주기에 유닛 이동 멈춤 아님, 직전 주기에 우유 단계 스팀 온도로 데우는 중, 직전 주기에 이번 우유 단계 시간 299.899초 → 상태 예열 중, 고장 번호 4(유닛 걸림) (`boiler_temp_dc`=879, `unit_at_home`=0, `heater_on`=1, `pre(move_ms)`=7900, `pre(unit_tries)`=2, `pre(unit_paused)`=0, `pre(milk)`=MilkHeat, `pre(milk_ms)`=299899) | `machine_state`=1, `fault_code`=4 | 확인 필요 |
| faults-S5027 | 보일러 93.1℃, 유닛 모터 원위치 방향, 직전 주기에 상태 예열 중, 직전 주기에 취소 뒤 유닛 복귀 대기 맞음, 직전 주기에 켠 뒤로 커피를 뽑음 아님, 직전 주기에 이번 우유 단계 시간 299.9초 → 상태 예열 중, 고장 번호 없음, 취소 뒤 유닛 복귀 대기 맞음 (`boiler_temp_dc`=931, `unit_motor`=2, `pre(machine_state)`=1, `pre(return_wait)`=1, `pre(coffee_made)`=0, `pre(milk_ms)`=299900) | `machine_state`=1, `fault_code`=0, `return_wait`=1 | 확인 필요 |
| faults-S8001 | 에스프레소 버튼 안 눌림, 아메리카노 버튼 안 눌림, 확인 버튼 눌림, 라떼 버튼 눌림, 온수·스팀 상태 스팀 데우는 중, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 기억한 확인 버튼 안 눌림, 직전 주기에 켠 뒤로 커피를 뽑음 아님, 직전 주기에 켠 뒤로 준비가 된 적 있음, 직전 주기에 쓰지 않은 시간 1799.9초, 직전 주기에 기억한 라떼 버튼 안 눌림, 직전 주기에 쓰지 않은 시간으로 치는 식히기 맞음 → 상태 동작 중, 고장 번호 없음, 커피 단계 없음 (`btn_espresso`=0, `btn_americano`=0, `btn_ack`=1, `btn_latte`=1, `service_state`=2, `pre(fault_code)`=4, `pre(ack_seen)`=0, `pre(coffee_made)`=0, `pre(ready_seen)`=1, `pre(idle_ms)`=1799900, `pre(latte_seen)`=0, `pre(idle_cool)`=1) | `machine_state`=3, `fault_code`=0, `phase`=Idle | 확인 필요 |
| faults-S8002 | 전원 버튼 눌림, 보일러 94.9℃, 유닛 모터 원위치 방향, 직전 주기에 취소 뒤 유닛 복귀 대기 맞음, 직전 주기에 유닛에 든 원두 0.001초, 직전 주기에 헹굼 단계 켤 때 헹굼 예정, 직전 주기에 이번 우유 단계 시간 299.9초 → 상태 예열 중, 고장 번호 없음, 취소 뒤 유닛 복귀 대기 맞음 (`btn_power`=1, `boiler_temp_dc`=949, `unit_motor`=2, `pre(return_wait)`=1, `pre(bean_ms)`=1, `pre(rinse)`=Due, `pre(milk_ms)`=299900) | `machine_state`=1, `fault_code`=0, `return_wait`=1 | 확인 필요 |
| faults-S8003 | 보일러 160.1℃, 원위치 스위치 0, 헹굼 단계 켤 때 헹굼 예정, 직전 주기에 취소 뒤 유닛 복귀 대기 맞음, 직전 주기에 유닛에 든 원두 0.1초 → 상태 예열 중, 고장 번호 1(온도 센서), 취소 뒤 유닛 복귀 대기 맞음 (`boiler_temp_dc`=1601, `unit_at_home`=0, `rinse`=Due, `pre(return_wait)`=1, `pre(bean_ms)`=100) | `machine_state`=1, `fault_code`=1, `return_wait`=1 | 확인 필요 |
| faults-S8004 | 보일러 159.9℃, 원위치 스위치 0, 헹굼 단계 켤 때 헹굼 예정, 직전 주기에 취소 뒤 유닛 복귀 대기 맞음, 직전 주기에 유닛에 든 원두 0.1초 → 상태 예열 중, 고장 번호 2(과열), 취소 뒤 유닛 복귀 대기 맞음 (`boiler_temp_dc`=1599, `unit_at_home`=0, `rinse`=Due, `pre(return_wait)`=1, `pre(bean_ms)`=100) | `machine_state`=1, `fault_code`=2, `return_wait`=1 | 확인 필요 |
| faults-S8005 | 보일러 94.9℃, 원위치 스위치 0, 확인 버튼 안 눌림, 물 보충 표시 켜짐, 헹굼 단계 관계없음, 직전 주기에 고장 번호 3(급수 이상), 직전 주기에 취소 뒤 유닛 복귀 대기 맞음 → 상태 예열 중, 고장 번호 3(급수 이상), 취소 뒤 유닛 복귀 대기 맞음 (`boiler_temp_dc`=949, `unit_at_home`=0, `btn_ack`=0, `need_water`=1, `rinse`=NoRinse, `pre(fault_code)`=3, `pre(return_wait)`=1) | `machine_state`=1, `fault_code`=3, `return_wait`=1 | 확인 필요 |
| faults-S8006 | 보일러 130.1℃, 원위치 스위치 0, 물 보충 표시 켜짐, 건너뛴 켤 때 헹굼이 남음 아님, 헹굼 단계 관계없음, 직전 주기에 취소 뒤 유닛 복귀 대기 맞음, 직전 주기에 헹굼 단계 켤 때 헹굼 예정 → 상태 예열 중, 고장 번호 없음, 취소 뒤 유닛 복귀 대기 맞음 (`boiler_temp_dc`=1301, `unit_at_home`=0, `need_water`=1, `rinse_owed`=0, `rinse`=NoRinse, `pre(return_wait)`=1, `pre(rinse)`=Due) | `machine_state`=1, `fault_code`=0, `return_wait`=1 | 확인 필요 |
| faults-S8007 | 보일러 95.1℃, 원위치 스위치 0, 온수·스팀 상태 식히는 중, 헹굼 단계 관계없음, 직전 주기에 고장 번호 1(온도 센서), 직전 주기에 취소 뒤 유닛 복귀 대기 맞음 → 상태 동작 중, 고장 번호 없음, 취소 뒤 유닛 복귀 대기 맞음 (`boiler_temp_dc`=951, `unit_at_home`=0, `service_state`=5, `rinse`=NoRinse, `pre(fault_code)`=1, `pre(return_wait)`=1) | `machine_state`=3, `fault_code`=0, `return_wait`=1 | 확인 필요 |
| faults-S8008 | 원위치 스위치 0, 온수·스팀 상태 식히는 중, 헹굼 단계 관계없음, 직전 주기에 고장 번호 2(과열), 직전 주기에 취소 뒤 유닛 복귀 대기 맞음 → 상태 동작 중, 고장 번호 없음, 취소 뒤 유닛 복귀 대기 맞음 (`unit_at_home`=0, `service_state`=5, `rinse`=NoRinse, `pre(fault_code)`=2, `pre(return_wait)`=1) | `machine_state`=3, `fault_code`=0, `return_wait`=1 | 확인 필요 |
| faults-S8009 | 원위치 스위치 0, 온수·스팀 상태 식히는 중, 헹굼 단계 관계없음, 직전 주기에 고장 번호 3(급수 이상), 직전 주기에 취소 뒤 유닛 복귀 대기 맞음 → 상태 동작 중, 고장 번호 없음, 취소 뒤 유닛 복귀 대기 맞음 (`unit_at_home`=0, `service_state`=5, `rinse`=NoRinse, `pre(fault_code)`=3, `pre(return_wait)`=1) | `machine_state`=3, `fault_code`=0, `return_wait`=1 | 확인 필요 |
| faults-S8010 | 원위치 스위치 0, 헹굼 단계 켤 때 헹굼을 기다리는 중, 직전 주기에 취소 뒤 유닛 복귀 대기 맞음, 직전 주기에 헹굼 단계 켤 때 헹굼 예정 → 상태 예열 중, 고장 번호 없음, 취소 뒤 유닛 복귀 대기 맞음 (`unit_at_home`=0, `rinse`=StartWait, `pre(return_wait)`=1, `pre(rinse)`=Due) | `machine_state`=1, `fault_code`=0, `return_wait`=1 | 확인 필요 |
| faults-S8011 | 보일러 93.0℃, 유닛 이동 멈춤 맞음, 헹굼 단계 관계없음, 직전 주기에 상태 예열 중, 직전 주기에 취소 뒤 유닛 복귀 대기 맞음 → 상태 예열 중, 고장 번호 없음, 취소 뒤 유닛 복귀 대기 맞음 (`boiler_temp_dc`=930, `unit_paused`=1, `rinse`=NoRinse, `pre(machine_state)`=1, `pre(return_wait)`=1) | `machine_state`=1, `fault_code`=0, `return_wait`=1 | 확인 필요 |
| faults-S8012 | 보일러 93.1℃, 원위치 스위치 0, 헹굼 단계 켤 때 헹굼을 기다리는 중, 직전 주기에 취소 뒤 유닛 복귀 대기 맞음, 직전 주기에 헹굼 단계 켤 때 헹굼을 기다리는 중 → 상태 예열 중, 고장 번호 없음, 취소 뒤 유닛 복귀 대기 맞음 (`boiler_temp_dc`=931, `unit_at_home`=0, `rinse`=StartWait, `pre(return_wait)`=1, `pre(rinse)`=StartWait) | `machine_state`=1, `fault_code`=0, `return_wait`=1 | 확인 필요 |
| faults-S9006 | 고장 번호 4(유닛 걸림), 직전 주기에 이번 유닛 동작 시간 7.9초, 직전 주기에 반대쪽으로 뺀 횟수 0번, 직전 주기에 유닛을 멈춰 두지 않음 → 유닛 목표 없음, 반대쪽으로 빼는 중 아님 (`fault_code`=4, `pre(move_ms)`=7900, `pre(unit_tries)`=0, `pre(unit_paused)`=0) | `unit_goal`=0, `unit_back`=0 | 확인 필요 |
| faults-S9043 | 유닛 모터 원위치 방향, 우유 라인 표시 데우는 중, 히터가 꺼진 시간 0초, 직전 주기에 유닛 목표 없음 → 상태 동작 중, 히터 켜짐, 온수·스팀 상태 없음, 고장 번호 없음, 커피 단계 원위치로 복귀, 유닛 목표 원위치, 통을 끼울 때까지 유닛을 멈춰 두는 중 아님, 정한 분쇄 시간 0초, 헹굼 단계 관계없음, 우유 단계 스팀 온도로 데우는 중 (`unit_motor`=2, `milk_state`=1, `heater_off_ms`=0, `pre(unit_goal)`=0) | `machine_state`=3, `heater_on`=1, `service_state`=0, `fault_code`=0, `phase`=Return, `unit_goal`=2, `unit_hold`=0, `grind_ms`=0, `rinse`=NoRinse, `milk`=MilkHeat | 확인 필요 |
| faults-S9044 | 보일러 129.0℃, 원위치 스위치 0, 유닛 모터 정지, 스팀 밸브 열림, 반대쪽으로 빼는 중 아님, 우유 밸브 열림, 절전이 아니어도 히터가 꺼져 있을 때, 직전 주기에 이번 유닛 동작 시간 7.9초, 직전 주기에 유닛을 멈춰 두지 않음, 직전 주기에 추출이 멈춘 시간 2초 → 상태 동작 중, 히터 꺼짐, 온수·스팀 상태 없음, 고장 번호 없음, 커피 단계 원위치로 복귀, 유닛 목표 없음, 반대쪽으로 뺀 횟수 0번, 통을 끼울 때까지 유닛을 멈춰 두는 중 아님, 정한 분쇄 시간 0초, 헹굼 단계 관계없음, 우유 단계 우유 거품 중 (`boiler_temp_dc`=1290, `unit_at_home`=0, `unit_motor`=0, `valve_steam`=1, `unit_back`=0, `valve_milk`=1, `heat_want`=0, `pre(move_ms)`=7900, `pre(unit_paused)`=0, `pre(pump_off_ms)`=2000) | `machine_state`=3, `heater_on`=0, `service_state`=0, `fault_code`=0, `phase`=Return, `unit_goal`=0, `unit_tries`=0, `unit_hold`=0, `grind_ms`=0, `rinse`=NoRinse, `milk`=Froth | 확인 필요 |
| faults-S9045 | 원위치 스위치 0, 유닛을 멈춰 두지 않음, 통을 끼울 때까지 유닛을 멈춰 두는 중, 끝낸 우유 거품 1번, 직전 주기에 유닛 목표 원위치, 직전 주기에 추출이 멈춘 시간 2초, 직전 주기에 끝낸 우유 거품 0번 → 상태 동작 중, 온수·스팀 상태 없음, 고장 번호 없음, 커피 단계 원위치로 복귀, 유닛 목표 없음, 헹굼 단계 관계없음, 우유 단계 두 거품 사이 쉬는 중 (`unit_at_home`=0, `unit_paused`=0, `unit_hold`=1, `milk_count`=1, `pre(unit_goal)`=2, `pre(pump_off_ms)`=2000, `pre(milk_count)`=0) | `machine_state`=3, `service_state`=0, `fault_code`=0, `phase`=Return, `unit_goal`=0, `rinse`=NoRinse, `milk`=MilkGap | 확인 필요 |
| faults-S9046 | 보일러 128.9℃, 절전 켜짐, 유닛 모터 원위치 방향, 우유 라인 표시 데우는 중 → 상태 동작 중, 히터 꺼짐, 온수·스팀 상태 없음, 고장 번호 없음, 커피 단계 원위치로 복귀, 유닛 목표 원위치, 통을 끼울 때까지 유닛을 멈춰 두는 중 아님, 정한 분쇄 시간 0초, 헹굼 단계 관계없음, 우유 단계 스팀 온도로 데우는 중 (`boiler_temp_dc`=1289, `power_save_sw`=1, `unit_motor`=2, `milk_state`=1) | `machine_state`=3, `heater_on`=0, `service_state`=0, `fault_code`=0, `phase`=Return, `unit_goal`=2, `unit_hold`=0, `grind_ms`=0, `rinse`=NoRinse, `milk`=MilkHeat | 확인 필요 |
| faults-S9060 | 보일러 91.9℃, 압착 위치 스위치 0, 물통 끼워짐, 찌꺼기통 끼워짐, 절전 켜짐, 유닛 모터 정지, 반대쪽으로 빼는 중 아님, 꺼질 예정, 직전 주기에 유닛 모터 압착 방향, 직전 주기에 유닛 목표 압착 위치, 직전 주기에 통을 끼울 때까지 유닛을 멈춰 두는 중 아님, 직전 주기에 우유 단계 추출이 끝나기를 기다림 → 상태 동작 중, 히터 켜짐, 온수·스팀 상태 없음, 고장 번호 없음, 커피 단계 압착 위치로 이동, 유닛 목표 압착 위치, 유닛을 멈춰 둠, 통을 끼울 때까지 유닛을 멈춰 두는 중 아님, 정한 분쇄 시간 0초, 우유 단계 추출이 끝나기를 기다림 (`boiler_temp_dc`=919, `unit_at_press`=0, `tank_present`=1, `grounds_present`=1, `power_save_sw`=1, `unit_motor`=0, `unit_back`=0, `off_pending`=1, `pre(unit_motor)`=1, `pre(unit_goal)`=1, `pre(unit_hold)`=0, `pre(milk)`=MilkWait) | `machine_state`=3, `heater_on`=1, `service_state`=0, `fault_code`=0, `phase`=Press, `unit_goal`=1, `unit_paused`=1, `unit_hold`=0, `grind_ms`=0, `milk`=MilkWait | 확인 필요 |
| faults-S9061 | 물받이 끼워짐, 절전 꺼짐, 유닛 모터 정지, 반대쪽으로 빼는 중 아님, 반대쪽으로 뺀 횟수 1번, 이번 음료에서 분쇄함, 절전이 아니어도 히터가 꺼져 있을 때, 직전 주기에 통을 끼울 때까지 유닛을 멈춰 두는 중 아님, 직전 주기에 이번 음료에서 분쇄 안 함, 직전 주기에 히터가 꺼진 시간 0.901초 → 히터 꺼짐, 커피 단계 압착 위치로 이동, 유닛 목표 압착 위치, 유닛을 멈춰 둠, 통을 끼울 때까지 유닛을 멈춰 두는 중 아님, 히터가 꺼진 시간 1초 (`tray_present`=1, `power_save_sw`=0, `unit_motor`=0, `unit_back`=0, `unit_tries`=1, `cup_ground`=1, `heat_want`=0, `pre(unit_hold)`=0, `pre(cup_ground)`=0, `pre(heater_off_ms)`=901) | `heater_on`=0, `phase`=Press, `unit_goal`=1, `unit_paused`=1, `unit_hold`=0, `heater_off_ms`=1000 | 확인 필요 |
| faults-S9062 | 보일러 87.9℃, 원위치 스위치 0, 절전 켜짐, 히터가 꺼진 시간 0초, 직전 주기에 고장 번호 2(과열), 직전 주기에 추출이 멈춘 시간 2초, 직전 주기에 히터가 꺼진 시간 1초 → 상태 예열 중, 히터 켜짐, 온수·스팀 상태 없음, 고장 번호 없음, 커피 단계 없음, 유닛 목표 원위치, 유닛을 멈춰 둠, 통을 끼울 때까지 유닛을 멈춰 두는 중, 정한 분쇄 시간 0초, 우유 단계 없음 (`boiler_temp_dc`=879, `unit_at_home`=0, `power_save_sw`=1, `heater_off_ms`=0, `pre(fault_code)`=2, `pre(pump_off_ms)`=2000, `pre(heater_off_ms)`=1000) | `machine_state`=1, `heater_on`=1, `service_state`=0, `fault_code`=0, `phase`=Idle, `unit_goal`=2, `unit_paused`=1, `unit_hold`=1, `grind_ms`=0, `milk`=NoMilk | 확인 필요 |
| faults-S9063 | 보일러 95.1℃, 스팀 버튼 안 눌림, 유닛 모터 원위치 방향, 히터가 꺼진 시간 0초, 직전 주기에 유닛 모터 정지, 직전 주기에 온수/스팀 상태 스팀 준비, 직전 주기에 히터가 꺼진 시간 0.5초 → 히터 켜짐, 온수·스팀 상태 스팀 준비, 커피 단계 없음, 유닛 목표 원위치, 유닛을 멈춰 두지 않음, 통을 끼울 때까지 유닛을 멈춰 두는 중 아님, 정한 분쇄 시간 0초 (`boiler_temp_dc`=951, `btn_steam`=0, `unit_motor`=2, `heater_off_ms`=0, `pre(unit_motor)`=0, `pre(service_state)`=3, `pre(heater_off_ms)`=500) | `heater_on`=1, `service_state`=3, `phase`=Idle, `unit_goal`=2, `unit_paused`=0, `unit_hold`=0, `grind_ms`=0 | 확인 필요 |
| faults-S9064 | 보일러 91.9℃, 원위치 스위치 0, 물받이 빠짐, 유닛 모터 정지, 반대쪽으로 빼는 중 아님, 헹굼 단계 켤 때 헹굼 예정, 직전 주기에 유닛 모터 정지, 직전 주기에 고장 번호 없음, 직전 주기에 통을 끼울 때까지 유닛을 멈춰 두는 중 아님, 직전 주기에 추출이 멈춘 시간 2초, 직전 주기에 헹굼 단계 켤 때 헹굼 예정, 직전 주기에 히터가 꺼진 시간 0.999초 → 상태 예열 중, 히터 꺼짐, 온수·스팀 상태 없음, 고장 번호 없음, 커피 단계 없음, 유닛 목표 원위치, 유닛을 멈춰 둠, 통을 끼울 때까지 유닛을 멈춰 두는 중 아님, 정한 분쇄 시간 0초, 우유 단계 없음 (`boiler_temp_dc`=919, `unit_at_home`=0, `tray_present`=0, `unit_motor`=0, `unit_back`=0, `rinse`=Due, `pre(unit_motor)`=0, `pre(fault_code)`=0, `pre(unit_hold)`=0, `pre(pump_off_ms)`=2000, `pre(rinse)`=Due, `pre(heater_off_ms)`=999) | `machine_state`=1, `heater_on`=0, `service_state`=0, `fault_code`=0, `phase`=Idle, `unit_goal`=2, `unit_paused`=1, `unit_hold`=0, `grind_ms`=0, `milk`=NoMilk | 확인 필요 |
| faults-S9065 | 보일러 91.9℃, 스팀 버튼 안 눌림, 물받이 빠짐, 절전 켜짐, 상태 동작 중, 유닛 모터 압착 방향, 직전 주기에 유닛 모터 압착 방향, 직전 주기에 온수/스팀 상태 스팀 준비, 직전 주기에 기억한 전원 버튼 눌림, 직전 주기에 히터가 꺼진 시간 0.5초 → 히터 꺼짐, 온수·스팀 상태 스팀 준비, 커피 단계 없음, 유닛 목표 원위치, 유닛을 멈춰 두지 않음, 통을 끼울 때까지 유닛을 멈춰 두는 중 아님, 정한 분쇄 시간 0초 (`boiler_temp_dc`=919, `btn_steam`=0, `tray_present`=0, `power_save_sw`=1, `machine_state`=3, `unit_motor`=1, `pre(unit_motor)`=1, `pre(service_state)`=3, `pre(power_seen)`=1, `pre(heater_off_ms)`=500) | `heater_on`=0, `service_state`=3, `phase`=Idle, `unit_goal`=2, `unit_paused`=0, `unit_hold`=0, `grind_ms`=0 | 확인 필요 |

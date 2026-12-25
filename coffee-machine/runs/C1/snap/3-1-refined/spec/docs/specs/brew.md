<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# brew 에스프레소 한 잔

한 잔은 (원위치가 아니면 WaitHome) → Grind → Press → Brew → Rest → Return 순서로 만든다. 단계가 바뀌는 조건이 없으면 `phase`는 그대로이다. 물받이나 찌꺼기통이 빠져 있으면(`BrewHold`) 그라인더, 펌프, 유닛 모터를 멈추었다가 다시 끼우면 이어서 만들고, 물통이 빠지면 만들던 잔을 취소하고 유닛을 원위치로 돌린다. 내부 값은 동작을 설명하기 위한 것이므로, 출력이 모든 주기에 같다면 다른 방식으로 구현해도 된다.

상태: draft · 요구사항 24개 · 계약이 있는 요구사항 24개

## 요구사항

### BREW-001 만들기 시작

**While** 직전 주기의 `machine_state`가 2(준비)이고 `PowerPress`와 `SafetyStop`이 모두 아닌 동안, **When** `EspressoOrder`가 일어나면, 제어기는 온수 버튼, 스팀 버튼과 관계없이 같은 주기에 `machine_state`를 3(동작 중)으로 하고 `service_state`를 0(없음)으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 주문을 받았음을 알린다
- **검증:** 시험: 준비에서 에스프레소 버튼을 누른 주기에 3이 나온다. 전원 버튼을 함께 누르면 0이 나온다. 온수나 스팀 버튼을 함께 누르면 커피만 만든다
- **출처:** REQ-3, REQ-9-A2, REQ-8-A1, REQ-3-A2, REQ-2-A4, REQ-10-A3, REQ-24

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(machine_state) == 2 and EspressoOrder and not PowerPress and not SafetyStop` | `machine_state == 3 and service_state == 0` | 조건부 증명 |

### BREW-002 준비가 아닐 때 누른 버튼 무시

**While** 직전 주기의 `machine_state`가 2(준비)가 아닌 동안, **When** `EspressoPress`가 일어나면, 제어기는 직전 주기의 `phase`가 Idle이면 `phase`를 Idle로 두어야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 준비되기 전이나 만드는 중의 버튼이 다음 잔으로 이어지지 않게 한다
- **검증:** 시험: 꺼짐, 예열 중, 동작 중(온수, 스팀, 식히기 포함)에 버튼을 눌러도 누르지 않았을 때와 모든 출력이 같다
- **출처:** REQ-8, REQ-8-A1, REQ-10-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `EspressoPress and pre(machine_state) != 2` | `phase == 'Idle' or pre(phase) != 'Idle'` | 조건부 증명 |

### BREW-003 만들지 않는 동안의 단계

**While** `machine_state`가 0, 1, 2 중 하나이거나 `service_state`가 0이 아닌 동안, 제어기는 `phase`를 Idle로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 만드는 단계는 커피를 만드는 동안에만 있다
- **검증:** 분석: 커피를 만들지 않는 주기에 그라인더가 돌지 않고 추출 밸브가 닫혀 있다
- **출처:** REQ-7, REQ-1-A3, REQ-7-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `machine_state != 3 or service_state != 0` | `phase == 'Idle'` | 조건부 증명 |

### BREW-004 원위치에서 바로 분쇄

**While** `unit_at_home`이 1이고 `service_state`가 0인 동안, **When** `machine_state`가 3이 아닌 값에서 3(동작 중)으로 바뀌면, 제어기는 같은 주기에 `phase`를 Grind로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 원두를 받을 자리에 유닛이 있으므로 기다릴 까닭이 없다
- **검증:** 시험: 원위치에서 버튼을 누른 주기에 그라인더가 돈다
- **출처:** REQ-3, REQ-3-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `machine_state == 3 and pre(machine_state) != 3 and service_state == 0 and unit_at_home == 1` | `phase == 'Grind'` | 조건부 증명 |

### BREW-005 원위치가 아니면 분쇄 대기

**While** `unit_at_home`이 0이고 `service_state`가 0인 동안, **When** `machine_state`가 3이 아닌 값에서 3(동작 중)으로 바뀌면, 제어기는 같은 주기에 `phase`를 WaitHome으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 유닛이 제자리에 없을 때 갈면 원두가 밖으로 떨어진다
- **검증:** 시험: 원위치가 아닐 때 버튼을 누르면 상태는 3이고 그라인더는 멈춰 있다
- **출처:** REQ-3, REQ-3-A1, REQ-2-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `machine_state == 3 and pre(machine_state) != 3 and service_state == 0 and unit_at_home == 0` | `phase == 'WaitHome'` | 조건부 증명 |

### BREW-006 원위치에 온 뒤 분쇄

**While** `machine_state`가 3(동작 중)이고 직전 주기의 `phase`가 WaitHome이며 `tank_present`가 1인 동안, **When** `unit_at_home`이 1이면, 제어기는 같은 주기에 `phase`를 Grind로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 유닛이 원두를 받을 수 있게 된 뒤에 간다
- **검증:** 시험: 원위치 스위치가 1이 된 주기에 그라인더가 돌기 시작한다
- **출처:** REQ-3, REQ-3-A1, REQ-2-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `machine_state == 3 and pre(phase) == 'WaitHome' and tank_present == 1 and unit_at_home == 1` | `phase == 'Grind'` | 조건부 증명 |

### BREW-007 7초 뒤 압착 단계로

**While** `machine_state`가 3(동작 중)이고 직전 주기의 `phase`가 Grind인 동안, **When** `tank_present`가 1이고 `StepTime`이 7000 ms 이상이면, 제어기는 같은 주기에 `phase`를 Press로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 한 잔에 쓸 원두 양을 가는 시간으로 맞춘다
- **검증:** 시험: 그라인더가 연속 70주기 돌고, 71번째 주기에 멈추면서 압착 방향 모터가 켜진다. 분쇄 3초째에 물받이나 찌꺼기통을 뺐다가 끼우면 다시 40주기를 더 돌아 모두 70주기가 된다
- **출처:** REQ-3, REQ-4, REQ-20-A1, REQ-24-A1, REQ-20-A3, REQ-18-A6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `machine_state == 3 and pre(phase) == 'Grind' and tank_present == 1 and StepTime >= ms(7000)` | `phase == 'Press'` | 조건부 증명 |

### BREW-008 압착 위치에 닿으면 추출

**While** `machine_state`가 3(동작 중)이고 직전 주기의 `phase`가 Press이며 `tank_present`가 1인 동안, **When** `unit_at_press`가 1이면, 제어기는 보일러 온도와 관계없이 같은 주기에 `phase`를 Brew로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 온도가 낮아도 기다리지 않고 바로 내린다
- **검증:** 시험: 압착 스위치가 1이 된 주기에 80.0℃여도 모터가 멈추고 펌프가 돈다
- **출처:** REQ-4, REQ-5, REQ-5-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `machine_state == 3 and pre(phase) == 'Press' and tank_present == 1 and unit_at_press == 1` | `phase == 'Brew'` | 조건부 증명 |

### BREW-009 40mL를 내리면 추출 끝

**While** `machine_state`가 3(동작 중)이고 직전 주기의 `phase`가 Brew이며 직전 주기의 `valve_brew`가 1인 동안, **When** 직전 주기의 `water_dml`에 이번 주기의 `flow_dml`을 더한 값이 400(40.0mL) 이상이면, 제어기는 같은 주기에 `phase`를 Rest로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 한 잔의 양을 맞춘다
- **검증:** 시험: 펌프를 켠 다음 주기부터 더한 양이 39.9mL이면 펌프가 돌고 40.0mL가 된 주기에 멈춘다. 15.0mL에서 물받이나 찌꺼기통을 뺐다가 끼우면 남은 25.0mL를 더 내린다
- **출처:** REQ-5, REQ-6, REQ-5-A4, REQ-20-A1, REQ-24-A1, REQ-18-A1, REQ-20-A3, REQ-18-A6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `machine_state == 3 and pre(phase) == 'Brew' and pre(valve_brew) == 1 and pre(water_dml) + flow_dml >= 400` | `phase == 'Rest'` | 조건부 증명 |

### BREW-010 2초 뒤 원위치로

**While** `machine_state`가 3(동작 중)이고 직전 주기의 `phase`가 Rest인 동안, **When** `StepTime`이 2000 ms 이상이면, 제어기는 같은 주기에 `phase`를 Return으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 압력이 남은 채 유닛을 움직이지 않는다
- **검증:** 시험: 펌프가 멈춘 주기부터 20주기 동안 모터가 멈춰 있고 21번째 주기에 원위치 방향으로 켜진다
- **출처:** REQ-6, REQ-7, REQ-5-A3, REQ-18-A2, REQ-18-A6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `machine_state == 3 and pre(phase) == 'Rest' and StepTime >= ms(2000)` | `phase == 'Return'` | 조건부 증명 |

### BREW-011 한 잔 끝나고 준비로

**While** 직전 주기의 `off_pending`이 0이고 `PowerPress`와 `SafetyStop`이 모두 아니며 `boiler_temp_dc`가 880(88.0℃) 이상인 동안, **When** `CupDone`이 되면, 제어기는 같은 주기에 `machine_state`를 2(준비)로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 다음 잔을 주문할 수 있음을 알린다
- **검증:** 시험: 88.0℃에서 원위치 스위치가 1이 된 주기에 2가 나온다
- **출처:** REQ-7, REQ-7-A2, REQ-5-A3, REQ-18-A2, REQ-18-A6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CupDone and pre(off_pending) == 0 and not PowerPress and not SafetyStop and boiler_temp_dc >= 880` | `machine_state == 2` | 조건부 증명 |

### BREW-012 한 잔 끝났는데 식었으면 예열 중으로

**While** 직전 주기의 `off_pending`이 0이고 `PowerPress`와 `SafetyStop`이 모두 아니며 `boiler_temp_dc`가 880(88.0℃) 미만인 동안, **When** `CupDone`이 되면, 제어기는 같은 주기에 `machine_state`를 1(예열 중)로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 식은 보일러를 준비로 알리지 않는다
- **검증:** 시험: 87.9℃에서 원위치 스위치가 1이 된 주기에 1이 나온다
- **출처:** REQ-7-A2, REQ-2-A2, REQ-7, REQ-5-A3, REQ-2-A4, REQ-18-A2, REQ-18-A6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CupDone and pre(off_pending) == 0 and not PowerPress and not SafetyStop and boiler_temp_dc < 880` | `machine_state == 1` | 조건부 증명 |

### BREW-013 만드는 중 누른 전원 버튼 기억

**While** `machine_state`가 3이고 직전 주기의 `machine_state`도 3이며, 직전 주기의 `off_pending`이 1이거나 이번 주기에 `PowerPress`가 일어난 동안, 제어기는 `off_pending`을 1로 하고, 그 밖의 경우에는 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 만들던 잔을 버리지 않고 끝낸 뒤 끈다
- **검증:** 시험: 분쇄 중에 전원 버튼을 눌러도 나머지 단계가 그대로 이어진다
- **출처:** REQ-9-A1, REQ-9-A2, REQ-9-A3, REQ-9, REQ-9-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `machine_state == 3 and pre(machine_state) == 3 and (pre(off_pending) == 1 or PowerPress)` | `off_pending == 1` | 조건부 증명 |
| C2 | `not (machine_state == 3 and pre(machine_state) == 3 and (pre(off_pending) == 1 or PowerPress))` | `off_pending == 0` | 조건부 증명 |

### BREW-014 한 잔 끝내고 끄기

**While** 직전 주기의 `off_pending`이 1이거나 `PowerPress`가 일어난 동안, **When** `CupDone`이 되면, 제어기는 같은 주기에 `machine_state`를 0(꺼짐)으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 만드는 중에 받은 끄기 요청을 잔이 끝난 뒤 따른다
- **검증:** 시험: 만드는 중에 전원 버튼을 누르면 원위치 스위치가 1이 된 주기에 0이 나온다
- **출처:** REQ-9-A1, REQ-9, REQ-7, REQ-5-A3, REQ-9-A2, REQ-2-A4, REQ-9-A3, REQ-18-A2, REQ-9-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CupDone and (pre(off_pending) == 1 or PowerPress)` | `machine_state == 0` | 조건부 증명 |

### BREW-015 그라인더 구동

**While** `phase`가 Grind이고 `BrewHold`가 아닌 동안, 제어기는 `grinder_on`을 1로 하고, 그 밖의 경우에는 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 분쇄 단계에서만 원두를 갈고, 물받이나 찌꺼기통이 빠져 있으면 멈춘다
- **검증:** 시험: 분쇄 단계에서 두 통이 끼워진 모든 주기에 1, 나머지 주기에 0이다
- **출처:** REQ-3, REQ-1-A3, REQ-7-A1, REQ-3-A1, REQ-20-A1, REQ-24-A1, REQ-20-A3, REQ-18-A6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `phase == 'Grind' and not BrewHold` | `grinder_on == 1` | 조건부 증명 |
| C2 | `not (phase == 'Grind' and not BrewHold)` | `grinder_on == 0` | 조건부 증명 |

### BREW-016 유닛 압착 방향 구동

**While** `phase`가 Press이고 `unit_at_press`가 0이며 `BrewHold`가 아닌 동안, 제어기는 `unit_motor`를 1(압착 방향)로 하고, 그 밖의 경우에는 1로 하지 않아야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 압착 위치에 닿으면 더 밀지 않고, 물받이나 찌꺼기통이 빠져 있으면 멈춘다
- **검증:** 시험: 압착 스위치가 1이 된 주기에 모터가 멈춘다. 이동 중 물받이나 찌꺼기통을 빼면 그 주기에 멈추고 끼운 주기에 다시 켜진다
- **출처:** REQ-6, REQ-4, REQ-1-A3, REQ-7-A1, REQ-20-A1, REQ-24-A1, REQ-20-A3, REQ-18-A6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `phase == 'Press' and unit_at_press == 0 and not BrewHold` | `unit_motor == 1` | 조건부 증명 |
| C2 | `not (phase == 'Press' and unit_at_press == 0 and not BrewHold)` | `unit_motor != 1` | 조건부 증명 |

### BREW-017 유닛 원위치 방향 구동

**While** `unit_at_home`이 0이고, 직전 주기의 `pump_off_ms`가 2000 ms 이상이며, `machine_state`가 1 또는 2이거나, `service_state`가 0이 아니거나, `phase`가 WaitHome 또는 Return인데 `BrewHold`가 아닌 동안, 제어기는 `unit_motor`를 2(원위치 방향)로 하고, 그 밖의 경우에는 2로 하지 않아야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 켜자마자 유닛을 제자리로 돌리고, 한 잔이 끝나면 찌꺼기를 떨어뜨린다
- **검증:** 시험: 원위치가 아닐 때 켜면 그 주기부터 2가 나오고 스위치가 1이 된 주기에 0이 나온다. 커피가 끝나 돌아오는 중에 물받이나 찌꺼기통을 빼면 그 주기에 멈추고 끼운 주기에 다시 켜진다
- **출처:** REQ-6, REQ-1-A1, REQ-7, REQ-1-A3, REQ-5-A3, REQ-7-A1, REQ-2-A4, REQ-7-A3, REQ-10-A1, REQ-20-A1, REQ-24-A1, REQ-18-A2, REQ-20-A3, REQ-18-A6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `unit_at_home == 0 and pre(pump_off_ms) >= ms(2000) and (machine_state in {1, 2} or service_state != 0 or (phase in {'WaitHome', 'Return'} and not BrewHold))` | `unit_motor == 2` | 조건부 증명 |
| C2 | `not (unit_at_home == 0 and pre(pump_off_ms) >= ms(2000) and (machine_state in {1, 2} or service_state != 0 or (phase in {'WaitHome', 'Return'} and not BrewHold)))` | `unit_motor != 2` | 조건부 증명 |

### BREW-018 펌프 구동

**While** `valve_brew`가 1이거나 `valve_hot_water`가 1인 동안, 제어기는 `pump_on`을 1로 하고, 그 밖의 경우에는 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 커피를 추출하거나 온수 노즐로 물을 내보낼 때만 펌프가 필요하다
- **검증:** 시험: 추출 밸브나 온수 밸브가 열린 모든 주기에 1, 나머지 주기에 0이다
- **출처:** REQ-6, REQ-5, REQ-1-A3, REQ-5-A1, REQ-5-A3, REQ-7-A1, REQ-5-A5, REQ-5-A2, REQ-10, REQ-10-A1, REQ-10-A5, REQ-16-A3, REQ-18-A2, REQ-20-A1, REQ-24-A1, REQ-20-A3, REQ-18-A6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `valve_brew == 1 or valve_hot_water == 1` | `pump_on == 1` | 조건부 증명 |
| C2 | `not (valve_brew == 1 or valve_hot_water == 1)` | `pump_on == 0` | 조건부 증명 |

### BREW-019 추출 밸브

**While** `phase`가 Brew이고 `BrewHold`가 아닌 동안, 제어기는 `valve_brew`를 1로 하고, 그 밖의 경우에는 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 커피를 추출하는 동안만 추출 쪽으로 물길을 연다
- **검증:** 시험: 추출 단계에서 물받이와 찌꺼기통이 끼워진 모든 주기에 1, 온수와 식히기를 포함한 나머지 주기에 0이다
- **출처:** REQ-5-A1, REQ-1-A3, REQ-7-A1, REQ-10-A1, REQ-20-A1, REQ-24-A1, REQ-20-A3, REQ-18-A6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `phase == 'Brew' and not BrewHold` | `valve_brew == 1` | 조건부 증명 |
| C2 | `not (phase == 'Brew' and not BrewHold)` | `valve_brew == 0` | 조건부 증명 |

### BREW-020 단계 시간 재기

**While** `phase`가 직전 주기와 다른 동안, 제어기는 `phase_ms`를 0 ms로 하고, `phase`가 직전 주기와 같으면 `StepTime` 값(60000 ms를 넘으면 60000 ms)으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 분쇄 7초, 압력 빼기 2초, 추출 한도 60초를 잰다. 멈춰 있던 분쇄와 추출의 시간은 넣지 않아 남은 시간부터 이어 간다
- **검증:** 분석: 7초는 출력 70주기, 2초는 20주기가 된다
- **출처:** REQ-3, REQ-6, REQ-20-A1, REQ-24-A1, REQ-20-A3, REQ-18-A6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `changed(phase)` | `phase_ms == ms(0)` | 조건부 증명 |
| C2 | `not (changed(phase))` | `phase_ms == min(StepTime, ms(60000))` | 조건부 증명 |

### BREW-021 내린 물의 양 재기

**While** `phase`가 Brew이고 직전 주기의 `valve_brew`가 1인 동안, 제어기는 `water_dml`을 직전 값에 이번 주기의 `flow_dml`을 더한 값(420을 넘으면 420)으로 하고, `phase`와 직전 주기의 `phase`가 모두 Brew인데 직전 주기의 `valve_brew`가 0이면 직전 값을 유지하고, 그 밖의 경우에는 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** `flow_dml`은 직전 100ms의 양이므로 펌프를 켠 첫 주기의 값은 이번 추출의 물이 아니다. 멈췄다가 이어 갈 때도 이미 내린 양을 기억해 40mL를 맞춘다
- **검증:** 시험: 펌프를 켠 첫 주기의 유량은 더하지 않고 다음 주기부터 더한다. 물받이나 찌꺼기통이 빠져 멈춘 첫 주기의 유량은 더하고, 다시 켠 첫 주기의 유량은 더하지 않는다
- **출처:** REQ-5, REQ-5-A4, REQ-20-A1, REQ-24-A1, REQ-20-A3, REQ-18-A6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `phase == 'Brew' and pre(valve_brew) == 1` | `water_dml == min(pre(water_dml) + flow_dml, 420)` | 조건부 증명 |
| C2 | `phase == 'Brew' and pre(phase) == 'Brew' and pre(valve_brew) == 0` | `water_dml == pre(water_dml)` | 조건부 증명 |
| C3 | `not (phase == 'Brew' and pre(phase) == 'Brew')` | `water_dml == 0` | 조건부 증명 |

### BREW-022 만드는 중에는 버튼과 관계없이 계속

**While** 직전 주기의 `machine_state`가 3(동작 중)이고 `service_state`가 0(없음)이며 `SafetyStop`과 `CupDone`이 모두 아닌 동안, 제어기는 모든 버튼의 값과 관계없이 `machine_state`를 3(동작 중)으로 유지해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 만드는 중에 누른 버튼 때문에 잔이 끊기지 않게 한다
- **검증:** 시험: 각 단계에서 네 버튼을 눌러도 상태가 3으로 남는다. 물이 99mL가 되거나 물받이가 가득 차도 잔을 끝까지 만든다
- **출처:** REQ-8, REQ-9-A1, REQ-9-A2, REQ-9-A3, REQ-10-A3, REQ-18-A1, REQ-20-A1, REQ-24-A1, REQ-9-A4, REQ-18-A7, REQ-18-A6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(machine_state) == 3 and pre(service_state) == 0 and not SafetyStop and not CupDone` | `machine_state == 3` | 조건부 증명 |

### BREW-023 단계 유지

**While** `machine_state`가 3이고 직전 주기의 `machine_state`도 3이며 `StepDone`이 아닌 동안, 제어기는 모든 버튼의 값과 관계없이 `phase`를 직전 주기의 값으로 유지해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 단계를 일찍 끝내거나 처음부터 다시 시작하지 않는다
- **검증:** 시험: 분쇄 3초째에 에스프레소 버튼을 다시 눌러도 분쇄는 처음부터 7초에 끝난다
- **출처:** REQ-3, REQ-6, REQ-8, REQ-4, REQ-3-A1, REQ-9-A1, REQ-9-A3, REQ-20-A1, REQ-24-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `machine_state == 3 and pre(machine_state) == 3 and not StepDone` | `phase == pre(phase)` | 조건부 증명 |

### BREW-024 추출이 멈춘 시간 재기

**While** `valve_brew`가 1인 동안, 제어기는 `pump_off_ms`를 0 ms로 하고, `valve_brew`가 0이면 꺼진 동안에도 직전 값에 100 ms를 더한 값(2000 ms를 넘으면 2000 ms)으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 고장으로 꺼졌다가 바로 켜도 압력이 빠질 2초를 지킨다
- **검증:** 시험: 추출 중 온도 이상으로 꺼지고 0.5초 뒤 다시 켜면, 유닛 모터는 펌프가 멈춘 주기부터 20주기 동안 멈춰 있고 21번째 주기에 원위치 방향으로 켜진다
- **출처:** REQ-7-A3, REQ-6, REQ-1-A1, REQ-10-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `valve_brew == 1` | `pump_off_ms == ms(0)` | 조건부 증명 |
| C2 | `not (valve_brew == 1)` | `pump_off_ms == min(pre(pump_off_ms) + ms(100), ms(2000))` | 조건부 증명 |

## 증명된 성질

| ID | 성질 | 식 | 판정 |
|---|---|---|---|
| BREW-P1 | 추출 밸브가 열린 동안 유닛은 압착 위치에 있고 유닛 모터는 멈춰 있다 | `implies(valve_brew == 1, unit_at_press == 1 and unit_motor == 0)` | 증명됨 (1단계 귀납) |
| BREW-P2 | 유닛 모터는 커피 추출이 멈추고 2초가 지난 뒤에만 돈다. 고장으로 꺼졌다가 바로 다시 켠 때도 같다. 이를 위해 분쇄 중에는 추출이 멈춘 시간이 분쇄 시간에 100 ms를 더한 값과 2초 중 작은 값 이상이고, 압착 위치로 이동하는 단계에서는 2초 이상이다 | `implies(unit_motor != 0, valve_brew == 0 and pre(pump_off_ms) >= ms(2000)) and implies(phase == 'Grind', pump_off_ms >= min(phase_ms + ms(100), ms(2000))) and implies(phase == 'Press', pump_off_ms >= ms(2000))` | 증명됨 (2단계 귀납) |
| BREW-P7 | 추출 밸브가 열린 동안 원위치 스위치는 0이다 | `implies(valve_brew == 1, unit_at_home == 0)` | 증명됨 (1단계 귀납) |
| BREW-P3 | 커피 만들기는 준비 상태에서 에스프레소 버튼을 새로 눌렀을 때만 시작한다 | `implies(phase != 'Idle' and pre(phase) == 'Idle', pre(machine_state) == 2 and EspressoPress)` | 증명됨 (1단계 귀납) |
| BREW-P4 | 안전 정지가 아니면 만들던 잔은 유닛이 원위치로 돌아올 때까지 끊기지 않는다 | `implies(pre(phase) != 'Idle' and phase == 'Idle' and not SafetyStop, pre(phase) == 'Return' and unit_at_home == 1)` | 증명됨 (2단계 귀납) |
| BREW-P5 | 이번 추출에서 이미 40.0mL를 내렸으면 추출 단계가 아니고 추출 밸브가 닫혀 있다 | `implies(valve_brew == 1 or phase == 'Brew', water_dml < 400)` | 증명됨 (1단계 귀납) |
| BREW-P6 | 그라인더가 도는 동안 유닛 모터와 펌프는 멈춰 있다 | `implies(grinder_on == 1, unit_motor == 0 and pump_on == 0)` | 증명됨 (1단계 귀납) |

## 확인한 상황

솔버가 조건마다 경계의 안팎을 골라 사람에게 보여 준 예입니다. 빌드할 때마다 계약이 지금도 같은 결과를 내는지 다시 증명합니다.

| ID | 상황 | 결과 | 사람 확인 |
|---|---|---|---|
| brew-S1 | 준비 상태에서 유닛이 원위치로 돌아오는 중에 에스프레소 버튼을 누름 (물통, 물받이, 찌꺼기통 정상) → 동작 중으로 표시하고 분쇄하지 않고 원위치를 기다린다 (`btn_power`=0, `btn_espresso`=1, `boiler_temp_dc`=930, `unit_at_home`=0, `pre(machine_state)`=2, `pre(unit_motor)`=2, `pre(move_ms)`=5000, `pre(pump_off_ms)`=2000, `pre(espresso_seen)`=0, `tank_present`=1, `tank_level_ml`=1000, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `pre(grounds_count)`=0, `pre(grounds_out_ms)`=0) | `machine_state`=3, `unit_motor`=2, `phase`=WaitHome, `grinder_on`=0 | 확인 필요 |
| brew-S2 | 분쇄 전 원위치를 기다리던 중 유닛이 원위치에 옴, 온도 정상 (물통, 물받이, 찌꺼기통 정상) → 동작 중 그대로 분쇄를 시작한다 (`boiler_temp_dc`=930, `unit_at_home`=1, `unit_at_press`=0, `pre(phase)`=WaitHome, `pre(unit_motor)`=2, `tank_present`=1, `tank_level_ml`=1000, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `pre(grounds_count)`=0, `pre(grounds_out_ms)`=0) | `machine_state`=3, `phase`=Grind, `grinder_on`=1 | 확인 필요 |
| brew-S3 | 한 잔이 끝나 유닛이 원위치에 왔는데 보일러가 87.9℃, 전원 버튼을 누른 적 없음 → 예열 중으로 표시한다 (`btn_power`=0, `boiler_temp_dc`=879, `unit_at_home`=1, `unit_at_press`=0, `pre(phase)`=Return, `pre(unit_motor)`=2, `pre(off_pending)`=0) | `machine_state`=1 | 승인 · 담당자 · 2026-12-24 |
| brew-S4 | 한 잔이 끝나 유닛이 원위치에 온 순간 전원 버튼을 누름 → 바로 꺼진다 (`btn_power`=1, `unit_at_home`=1, `pre(phase)`=Return, `pre(power_seen)`=0) | `machine_state`=0 | 승인 · 담당자 · 2026-12-24 |
| brew-S5 | 준비 상태에서 전원 버튼과 에스프레소 버튼을 동시에 누름 → 꺼지고 커피는 만들지 않는다 (`btn_power`=1, `btn_espresso`=1, `pre(machine_state)`=2, `pre(power_seen)`=0, `pre(espresso_seen)`=0) | `machine_state`=0, `phase`=Idle | 승인 · 담당자 · 2026-12-24 |
| brew-S6 | 커피를 만드는 중에 전원 버튼을 이미 한 번 눌러 꺼질 예정인데 다시 누름, 고장 없음, 잔은 아직 안 끝남 → 만들기를 계속하고 꺼질 예정도 그대로이다 (`btn_power`=1, `boiler_temp_dc`=930, `unit_at_home`=0, `pre(machine_state)`=3, `pre(service_state)`=0, `pre(unit_motor)`=0, `pre(power_seen)`=0, `pre(off_pending)`=1) | `machine_state`=3, `off_pending`=1 | 승인 · 담당자 · 2026-12-24 |
| brew-S7 | 단계 추출 (물통, 물받이, 찌꺼기통 정상) → 펌프 켜짐, 추출 밸브 열림, 펌프가 멈춘 지 0초 (`phase`=Brew, `tank_present`=1, `tank_level_ml`=1000, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `pre(grounds_count)`=0, `pre(grounds_out_ms)`=0) | `pump_on`=1, `valve_brew`=1, `pump_off_ms`=0 | 확인 필요 |
| brew-S8 | 추출 밸브 열림, 직전 주기에 펌프가 멈춘 지 2초 → 상태 동작 중, 유닛 모터 정지, 펌프 켜짐, 단계 추출, 펌프가 멈춘 지 0초 (`valve_brew`=1, `pre(pump_off_ms)`=2000) | `machine_state`=3, `unit_motor`=0, `pump_on`=1, `phase`=Brew, `pump_off_ms`=0 | 확인 필요 |
| brew-S11 | 전원 버튼 안 눌림, 에스프레소 버튼 눌림, 보일러 109.9℃, 원위치 스위치 0, 압착 위치 스위치 1, 직전 주기에 상태 준비, 직전 주기에 유닛 모터 원위치 방향, 직전 주기에 모터 구동 9.899초, 직전 주기에 펌프가 멈춘 지 1.999초, 직전 주기에 꺼질 예정, 직전 주기에 기억하는 전원 버튼 값 안 눌림, 직전 주기에 기억하는 에스프레소 버튼 값 안 눌림 (물통, 물받이, 찌꺼기통 정상) → 상태 동작 중, 유닛 모터 정지, 단계 원위치 대기, 꺼질 예정 아님 (`btn_power`=0, `btn_espresso`=1, `boiler_temp_dc`=1099, `unit_at_home`=0, `unit_at_press`=1, `pre(machine_state)`=2, `pre(unit_motor)`=2, `pre(move_ms)`=9899, `pre(pump_off_ms)`=1999, `pre(off_pending)`=1, `pre(power_seen)`=0, `pre(espresso_seen)`=0, `tank_present`=1, `tank_level_ml`=1000, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `pre(grounds_count)`=0, `pre(grounds_out_ms)`=0) | `machine_state`=3, `unit_motor`=0, `phase`=WaitHome, `off_pending`=0 | 확인 필요 |
| brew-S12 | 전원 버튼 눌림, 에스프레소 버튼 눌림, 보일러 92.9℃, 압착 위치 스위치 0, 직전 주기에 상태 준비, 직전 주기에 히터 켜짐, 직전 주기에 모터 구동 0.1초, 직전 주기에 기억하는 전원 버튼 값 안 눌림, 직전 주기에 기억하는 에스프레소 버튼 값 안 눌림 → 상태 꺼짐, 히터 꺼짐 (`btn_power`=1, `btn_espresso`=1, `boiler_temp_dc`=929, `unit_at_press`=0, `pre(machine_state)`=2, `pre(heater_on)`=1, `pre(move_ms)`=100, `pre(power_seen)`=0, `pre(espresso_seen)`=0) | `machine_state`=0, `heater_on`=0 | 확인 필요 |
| brew-S13 | 전원 버튼 눌림, 보일러 0.1℃, 압착 위치 스위치 0, 단계 원위치 대기, 직전 주기에 상태 준비, 직전 주기에 모터 구동 9.9초 → 상태 동작 중 (`btn_power`=1, `boiler_temp_dc`=1, `unit_at_press`=0, `phase`=WaitHome, `pre(machine_state)`=2, `pre(move_ms)`=9900) | `machine_state`=3 | 확인 필요 |
| brew-S14 | 보일러 91.9℃, 그라인더 켜짐, 직전 주기에 히터 꺼짐, 직전 주기에 유닛 모터 원위치 방향, 직전 주기에 단계 만들지 않음, 직전 주기에 모터 구동 9.9초 → 상태 동작 중, 히터 켜짐, 단계 분쇄 (`boiler_temp_dc`=919, `grinder_on`=1, `pre(heater_on)`=0, `pre(unit_motor)`=2, `pre(phase)`=Idle, `pre(move_ms)`=9900) | `machine_state`=3, `heater_on`=1, `phase`=Grind | 확인 필요 |
| brew-S15 | 전원 버튼 안 눌림, 에스프레소 버튼 눌림, 보일러 92.0℃, 유닛 모터 압착 방향, 단계 경과 0초, 직전 주기에 히터 꺼짐, 직전 주기에 단계 경과 6.9초, 직전 주기에 꺼질 예정, 직전 주기에 기억하는 에스프레소 버튼 값 안 눌림 → 상태 동작 중, 히터 꺼짐, 단계 압착 위치로 이동, 꺼질 예정 (`btn_power`=0, `btn_espresso`=1, `boiler_temp_dc`=920, `unit_motor`=1, `phase_ms`=0, `pre(heater_on)`=0, `pre(phase_ms)`=6900, `pre(off_pending)`=1, `pre(espresso_seen)`=0) | `machine_state`=3, `heater_on`=0, `phase`=Press, `off_pending`=1 | 확인 필요 |
| brew-S17 | 전원 버튼 안 눌림, 에스프레소 버튼 눌림, 보일러 92.9℃, 원위치 스위치 0, 그라인더 켜짐, 직전 주기에 히터 꺼짐, 직전 주기에 단계 경과 6.899초, 직전 주기에 꺼질 예정 아님, 직전 주기에 기억하는 전원 버튼 값 안 눌림, 직전 주기에 기억하는 에스프레소 버튼 값 눌림 → 상태 동작 중, 히터 꺼짐, 단계 분쇄, 꺼질 예정 아님 (`btn_power`=0, `btn_espresso`=1, `boiler_temp_dc`=929, `unit_at_home`=0, `grinder_on`=1, `pre(heater_on)`=0, `pre(phase_ms)`=6899, `pre(off_pending)`=0, `pre(power_seen)`=0, `pre(espresso_seen)`=1) | `machine_state`=3, `heater_on`=0, `phase`=Grind, `off_pending`=0 | 확인 필요 |
| brew-S18 | 에스프레소 버튼 눌림, 보일러 91.9℃, 압착 위치 스위치 0, 히터 꺼짐, 직전 주기에 상태 예열 중, 직전 주기에 모터 구동 0.1초, 직전 주기에 기억하는 에스프레소 버튼 값 안 눌림 → 상태 꺼짐 (`btn_espresso`=1, `boiler_temp_dc`=919, `unit_at_press`=0, `heater_on`=0, `pre(machine_state)`=1, `pre(move_ms)`=100, `pre(espresso_seen)`=0) | `machine_state`=0 | 확인 필요 |
| brew-S19 | 보일러 0.0℃, 원위치 스위치 1, 압착 위치 스위치 0, 직전 주기에 단계 원위치 대기 → 상태 꺼짐, 단계 만들지 않음 (`boiler_temp_dc`=0, `unit_at_home`=1, `unit_at_press`=0, `pre(phase)`=WaitHome) | `machine_state`=0, `phase`=Idle | 확인 필요 |
| brew-S20 | 유닛 모터 압착 방향, 직전 주기에 단계 분쇄, 직전 주기에 단계 경과 6.9초 → 상태 동작 중, 단계 압착 위치로 이동 (`unit_motor`=1, `pre(phase)`=Grind, `pre(phase_ms)`=6900) | `machine_state`=3, `phase`=Press | 확인 필요 |
| brew-S21 | 보일러 0.2℃, 원위치 스위치 1, 압착 위치 스위치 1, 직전 주기에 단계 분쇄, 직전 주기에 단계 경과 6.9초 → 상태 꺼짐, 단계 만들지 않음 (`boiler_temp_dc`=2, `unit_at_home`=1, `unit_at_press`=1, `pre(phase)`=Grind, `pre(phase_ms)`=6900) | `machine_state`=0, `phase`=Idle | 확인 필요 |
| brew-S22 | 그라인더 켜짐, 직전 주기에 단계 분쇄, 직전 주기에 단계 경과 6.899초 → 상태 동작 중, 단계 분쇄 (`grinder_on`=1, `pre(phase)`=Grind, `pre(phase_ms)`=6899) | `machine_state`=3, `phase`=Grind | 확인 필요 |
| brew-S23 | 보일러 109.9℃, 원위치 스위치 0, 압착 위치 스위치 1, 펌프 꺼짐, 직전 주기에 단계 압착 위치로 이동 (물통, 물받이, 찌꺼기통 정상) → 상태 꺼짐, 단계 만들지 않음 (`boiler_temp_dc`=1099, `unit_at_home`=0, `unit_at_press`=1, `pump_on`=0, `pre(phase)`=Press, `tank_present`=1, `tank_level_ml`=1000, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `pre(grounds_count)`=0, `pre(grounds_out_ms)`=0) | `machine_state`=0, `phase`=Idle | 확인 필요 |
| brew-S24 | 보일러 109.9℃, 압착 위치 스위치 0, 직전 주기에 단계 압력 빼기, 직전 주기에 단계 경과 1.9초, 직전 주기에 모터 구동 9.899초 → 상태 동작 중, 단계 원위치 복귀 (`boiler_temp_dc`=1099, `unit_at_press`=0, `pre(phase)`=Rest, `pre(phase_ms)`=1900, `pre(move_ms)`=9899) | `machine_state`=3, `phase`=Return | 확인 필요 |
| brew-S25 | 원위치 스위치 1, 압착 위치 스위치 1, 직전 주기에 단계 압력 빼기, 직전 주기에 단계 경과 1.9초 → 상태 꺼짐, 단계 만들지 않음 (`unit_at_home`=1, `unit_at_press`=1, `pre(phase)`=Rest, `pre(phase_ms)`=1900) | `machine_state`=0, `phase`=Idle | 확인 필요 |
| brew-S26 | 꺼질 예정, 직전 주기에 단계 압력 빼기, 직전 주기에 단계 경과 1.899초 → 상태 동작 중, 단계 압력 빼기 (`off_pending`=1, `pre(phase)`=Rest, `pre(phase_ms)`=1899) | `machine_state`=3, `phase`=Rest | 확인 필요 |
| brew-S27 | 전원 버튼 눌림, 보일러 92.0℃, 원위치 스위치 0, 압착 위치 스위치 0, 직전 주기에 히터 꺼짐, 직전 주기에 유닛 모터 정지, 직전 주기에 단계 원위치 복귀, 직전 주기에 단계 경과 59.901초, 직전 주기에 펌프가 멈춘 지 2초, 직전 주기에 꺼질 예정 아님, 직전 주기에 기억하는 전원 버튼 값 눌림 (물통, 물받이, 찌꺼기통 정상) → 상태 동작 중, 히터 꺼짐, 유닛 모터 원위치 방향, 단계 원위치 복귀, 단계 경과 60초, 꺼질 예정 아님 (`btn_power`=1, `boiler_temp_dc`=920, `unit_at_home`=0, `unit_at_press`=0, `pre(heater_on)`=0, `pre(unit_motor)`=0, `pre(phase)`=Return, `pre(phase_ms)`=59901, `pre(pump_off_ms)`=2000, `pre(off_pending)`=0, `pre(power_seen)`=1, `tank_present`=1, `tank_level_ml`=1000, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `pre(grounds_count)`=0, `pre(grounds_out_ms)`=0) | `machine_state`=3, `heater_on`=0, `unit_motor`=2, `phase`=Return, `phase_ms`=60000, `off_pending`=0 | 확인 필요 |
| brew-S28 | 전원 버튼 안 눌림, 보일러 92.0℃, 원위치 스위치 1, 압착 위치 스위치 0, 직전 주기에 단계 원위치 복귀, 직전 주기에 꺼질 예정 → 상태 꺼짐 (`btn_power`=0, `boiler_temp_dc`=920, `unit_at_home`=1, `unit_at_press`=0, `pre(phase)`=Return, `pre(off_pending)`=1) | `machine_state`=0 | 확인 필요 |
| brew-S29 | 전원 버튼 눌림, 보일러 92.0℃, 원위치 스위치 1, 압착 위치 스위치 0, 직전 주기에 단계 원위치 복귀, 직전 주기에 꺼질 예정 아님, 직전 주기에 기억하는 전원 버튼 값 안 눌림 → 상태 꺼짐 (`btn_power`=1, `boiler_temp_dc`=920, `unit_at_home`=1, `unit_at_press`=0, `pre(phase)`=Return, `pre(off_pending)`=0, `pre(power_seen)`=0) | `machine_state`=0 | 확인 필요 |
| brew-S30 | 전원 버튼 눌림, 보일러 88.0℃, 원위치 스위치 1, 히터 켜짐, 직전 주기에 단계 원위치 복귀, 직전 주기에 펌프가 멈춘 지 2초 → 상태 준비, 유닛 모터 정지, 단계 만들지 않음 (`btn_power`=1, `boiler_temp_dc`=880, `unit_at_home`=1, `heater_on`=1, `pre(phase)`=Return, `pre(pump_off_ms)`=2000) | `machine_state`=2, `unit_motor`=0, `phase`=Idle | 확인 필요 |
| brew-S31 | 전원 버튼 안 눌림, 보일러 110.0℃, 원위치 스위치 1, 압착 위치 스위치 0, 직전 주기에 단계 원위치 복귀, 직전 주기에 꺼질 예정 아님, 직전 주기에 기억하는 전원 버튼 값 안 눌림 → 상태 꺼짐 (`btn_power`=0, `boiler_temp_dc`=1100, `unit_at_home`=1, `unit_at_press`=0, `pre(phase)`=Return, `pre(off_pending)`=0, `pre(power_seen)`=0) | `machine_state`=0 | 확인 필요 |
| brew-S32 | 전원 버튼 안 눌림, 보일러 109.9℃, 원위치 스위치 1, 압착 위치 스위치 1, 직전 주기에 단계 원위치 복귀, 직전 주기에 꺼질 예정 아님 → 상태 꺼짐 (`btn_power`=0, `boiler_temp_dc`=1099, `unit_at_home`=1, `unit_at_press`=1, `pre(phase)`=Return, `pre(off_pending)`=0) | `machine_state`=0 | 확인 필요 |
| brew-S33 | 전원 버튼 안 눌림, 보일러 87.9℃, 압착 위치 스위치 0, 단계 원위치 복귀, 직전 주기에 단계 원위치 복귀, 직전 주기에 꺼질 예정 아님 → 상태 동작 중 (`btn_power`=0, `boiler_temp_dc`=879, `unit_at_press`=0, `phase`=Return, `pre(phase)`=Return, `pre(off_pending)`=0) | `machine_state`=3 | 확인 필요 |
| brew-S34 | 전원 버튼 안 눌림, 보일러 87.9℃, 원위치 스위치 1, 압착 위치 스위치 0, 히터 꺼짐, 직전 주기에 단계 원위치 복귀 → 상태 꺼짐 (`btn_power`=0, `boiler_temp_dc`=879, `unit_at_home`=1, `unit_at_press`=0, `heater_on`=0, `pre(phase)`=Return) | `machine_state`=0 | 확인 필요 |
| brew-S35 | 보일러 0.1℃, 히터 켜짐, 직전 주기에 유닛 모터 원위치 방향, 직전 주기에 단계 원위치 복귀, 직전 주기에 모터 구동 9.9초, 직전 주기에 기억하는 전원 버튼 값 안 눌림 → 상태 예열 중 (`boiler_temp_dc`=1, `heater_on`=1, `pre(unit_motor)`=2, `pre(phase)`=Return, `pre(move_ms)`=9900, `pre(power_seen)`=0) | `machine_state`=1 | 확인 필요 |
| brew-S36 | 전원 버튼 눌림, 보일러 0.1℃, 원위치 스위치 1, 압착 위치 스위치 0, 직전 주기에 단계 원위치 복귀, 직전 주기에 꺼질 예정 아님, 직전 주기에 기억하는 전원 버튼 값 안 눌림 → 상태 꺼짐 (`btn_power`=1, `boiler_temp_dc`=1, `unit_at_home`=1, `unit_at_press`=0, `pre(phase)`=Return, `pre(off_pending)`=0, `pre(power_seen)`=0) | `machine_state`=0 | 확인 필요 |
| brew-S37 | 전원 버튼 눌림, 보일러 0.1℃, 원위치 스위치 1, 히터 켜짐, 직전 주기에 단계 원위치 복귀 → 상태 예열 중 (`btn_power`=1, `boiler_temp_dc`=1, `unit_at_home`=1, `heater_on`=1, `pre(phase)`=Return) | `machine_state`=1 | 확인 필요 |
| brew-S38 | 전원 버튼 안 눌림, 보일러 0.0℃, 원위치 스위치 1, 압착 위치 스위치 0, 직전 주기에 단계 원위치 복귀, 직전 주기에 꺼질 예정 아님 → 상태 꺼짐 (`btn_power`=0, `boiler_temp_dc`=0, `unit_at_home`=1, `unit_at_press`=0, `pre(phase)`=Return, `pre(off_pending)`=0) | `machine_state`=0 | 확인 필요 |
| brew-S39 | 전원 버튼 안 눌림, 보일러 0.1℃, 원위치 스위치 1, 압착 위치 스위치 1, 직전 주기에 단계 원위치 복귀, 직전 주기에 꺼질 예정 아님 → 상태 꺼짐 (`btn_power`=0, `boiler_temp_dc`=1, `unit_at_home`=1, `unit_at_press`=1, `pre(phase)`=Return, `pre(off_pending)`=0) | `machine_state`=0 | 확인 필요 |
| brew-S40 | 전원 버튼 눌림, 보일러 93.0℃, 단계 원위치 복귀, 직전 주기에 히터 켜짐, 직전 주기에 단계 원위치 복귀, 직전 주기에 꺼질 예정 아님, 직전 주기에 기억하는 전원 버튼 값 안 눌림 → 상태 동작 중, 히터 꺼짐, 꺼질 예정 (`btn_power`=1, `boiler_temp_dc`=930, `phase`=Return, `pre(heater_on)`=1, `pre(phase)`=Return, `pre(off_pending)`=0, `pre(power_seen)`=0) | `machine_state`=3, `heater_on`=0, `off_pending`=1 | 확인 필요 |
| brew-S41 | 압착 위치 스위치 1, 상태 동작 중, 직전 주기에 단계 분쇄, 직전 주기에 단계 경과 59.901초 (물통, 물받이, 찌꺼기통 정상) → 유닛 모터 정지, 단계 압착 위치로 이동 (`unit_at_press`=1, `machine_state`=3, `pre(phase)`=Grind, `pre(phase_ms)`=59901, `tank_present`=1, `tank_level_ml`=1000, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `pre(grounds_count)`=0, `pre(grounds_out_ms)`=0) | `unit_motor`=0, `phase`=Press | 확인 필요 |
| brew-S42 | 유닛 모터 압착 방향, 단계 만들지 않음 → 이 조합은 나오면 안 된다 (`unit_motor`=1, `phase`=Idle) | 허용 안 됨 | 확인 필요 |
| brew-S43 | 보일러 0.1℃, 원위치 스위치 0, 압착 위치 스위치 0, 히터 켜짐, 직전 주기에 상태 꺼짐, 직전 주기에 모터 구동 9.9초, 직전 주기에 펌프가 멈춘 지 2초 → 상태 예열 중, 유닛 모터 원위치 방향, 단계 만들지 않음 (`boiler_temp_dc`=1, `unit_at_home`=0, `unit_at_press`=0, `heater_on`=1, `pre(machine_state)`=0, `pre(move_ms)`=9900, `pre(pump_off_ms)`=2000) | `machine_state`=1, `unit_motor`=2, `phase`=Idle | 확인 필요 |
| brew-S44 | 유닛 모터 원위치 방향, 직전 주기에 펌프가 멈춘 지 0.1초 → 이 조합은 나오면 안 된다 (`unit_motor`=2, `pre(pump_off_ms)`=100) | 허용 안 됨 | 확인 필요 |
| brew-S45 | 추출 밸브 열림 → 펌프 켜짐, 단계 추출 (`valve_brew`=1) | `pump_on`=1, `phase`=Brew | 확인 필요 |
| brew-S46 | 추출 밸브 열림 → 펌프 켜짐, 단계 추출 (`valve_brew`=1) | `pump_on`=1, `phase`=Brew | 확인 필요 |
| brew-S47 | 단계 추출 (물통, 물받이, 찌꺼기통 정상) → 펌프 켜짐, 추출 밸브 열림 (`phase`=Brew, `tank_present`=1, `tank_level_ml`=1000, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `pre(grounds_count)`=0, `pre(grounds_out_ms)`=0) | `pump_on`=1, `valve_brew`=1 | 확인 필요 |
| brew-S48 | 직전 100ms 유량 1.0mL, 압착 위치 스위치 1, 상태 동작 중, 직전 주기에 단계 압착 위치로 이동 (물통, 물받이, 찌꺼기통 정상) → 단계 추출, 내린 물 0.0mL (`flow_dml`=10, `unit_at_press`=1, `machine_state`=3, `pre(phase)`=Press, `tank_present`=1, `tank_level_ml`=1000, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `pre(grounds_count)`=0, `pre(grounds_out_ms)`=0) | `phase`=Brew, `water_dml`=0 | 확인 필요 |
| brew-S9 | 펌프 꺼짐, 직전 주기에 추출이 멈춘 지 1.9초 → 추출 밸브 닫힘, 추출이 멈춘 지 2초 (`pump_on`=0, `pre(pump_off_ms)`=1900) | `valve_brew`=0, `pump_off_ms`=2000 | 확인 필요 |
| brew-S10 | 직전 주기에 커피 단계 압력 빼기, 직전 주기에 추출이 멈춘 지 1.901초 → 추출 밸브 닫힘, 추출이 멈춘 지 2초 (`pre(phase)`=Rest, `pre(pump_off_ms)`=1901) | `valve_brew`=0, `pump_off_ms`=2000 | 확인 필요 |
| brew-S16 | 에스프레소 버튼 안 눌림, 보일러 0.1℃, 이번 주기 유량 1.0mL, 압착 위치 스위치 1, 스팀 버튼 안 눌림, 히터 켜짐, 온수 밸브 닫힘, 직전 주기에 상태 준비, 직전 주기에 유닛 모터 원위치 방향, 직전 주기에 모터 구동 시간 9.899초, 직전 주기에 기억하는 전원 버튼 값 안 눌림, 직전 주기에 기억하는 에스프레소 버튼 값 안 눌림, 직전 주기에 기억하는 온수 버튼 값 안 눌림, 직전 주기에 기억하는 스팀 버튼 값 안 눌림, 직전 주기에 온수/스팀 상태가 된 지 0.1초, 직전 주기에 내보낸 온수 10.0mL → 상태 예열 중, 온수/스팀 상태 없음 (`btn_espresso`=0, `boiler_temp_dc`=1, `flow_dml`=10, `unit_at_press`=1, `btn_steam`=0, `heater_on`=1, `valve_hot_water`=0, `pre(machine_state)`=2, `pre(unit_motor)`=2, `pre(move_ms)`=9899, `pre(power_seen)`=0, `pre(espresso_seen)`=0, `pre(hot_water_seen)`=0, `pre(steam_seen)`=0, `pre(service_ms)`=100, `pre(hot_water_dml)`=100) | `machine_state`=1, `service_state`=0 | 확인 필요 |
| brew-S52 | 전원 버튼 눌림, 에스프레소 버튼 눌림, 보일러 87.9℃, 원위치 스위치 0, 압착 위치 스위치 0, 온수 버튼 눌림, 스팀 버튼 눌림, 히터 켜짐, 온수 밸브 닫힘, 직전 주기에 상태 준비, 직전 주기에 모터 구동 시간 9.9초, 직전 주기에 기억하는 에스프레소 버튼 값 눌림, 직전 주기에 기억하는 스팀 버튼 값 눌림, 직전 주기에 온수/스팀 상태가 된 지 299.9초 → 상태 예열 중, 온수/스팀 상태 없음, 온수/스팀 상태가 된 지 300초 (`btn_power`=1, `btn_espresso`=1, `boiler_temp_dc`=879, `unit_at_home`=0, `unit_at_press`=0, `btn_hot_water`=1, `btn_steam`=1, `heater_on`=1, `valve_hot_water`=0, `pre(machine_state)`=2, `pre(move_ms)`=9900, `pre(espresso_seen)`=1, `pre(steam_seen)`=1, `pre(service_ms)`=299900) | `machine_state`=1, `service_state`=0, `service_ms`=300000 | 확인 필요 |
| brew-S53 | 보일러 0.1℃, 이번 주기 유량 1.0mL, 스팀 버튼 안 눌림, 온수 밸브 열림, 직전 주기에 유닛 모터 원위치 방향, 직전 주기에 온수/스팀 상태 없음, 직전 주기에 모터 구동 시간 9.9초, 직전 주기에 기억하는 전원 버튼 값 안 눌림, 직전 주기에 기억하는 에스프레소 버튼 값 안 눌림 → 상태 동작 중, 히터 켜짐, 온수/스팀 상태 온수 나오는 중, 커피 단계 만들지 않음, 내보낸 온수 0.0mL (`boiler_temp_dc`=1, `flow_dml`=10, `btn_steam`=0, `valve_hot_water`=1, `pre(unit_motor)`=2, `pre(service_state)`=0, `pre(move_ms)`=9900, `pre(power_seen)`=0, `pre(espresso_seen)`=0) | `machine_state`=3, `heater_on`=1, `service_state`=1, `phase`=Idle, `hot_water_dml`=0 | 확인 필요 |
| brew-S54 | 전원 버튼 눌림, 에스프레소 버튼 눌림, 보일러 109.9℃, 압착 위치 스위치 1, 스팀 버튼 안 눌림, 온수 밸브 열림, 모터 구동 시간 9.999초, 직전 주기에 온수/스팀 상태 없음 → 상태 동작 중, 히터 꺼짐, 유닛 모터 원위치 방향, 온수/스팀 상태 온수 나오는 중, 커피 단계 만들지 않음 (`btn_power`=1, `btn_espresso`=1, `boiler_temp_dc`=1099, `unit_at_press`=1, `btn_steam`=0, `valve_hot_water`=1, `move_ms`=9999, `pre(service_state)`=0) | `machine_state`=3, `heater_on`=0, `unit_motor`=2, `service_state`=1, `phase`=Idle | 확인 필요 |
| brew-S55 | 온수 밸브 열림, 식히는 물 안 흘림 → 상태 동작 중, 온수/스팀 상태 온수 나오는 중, 커피 단계 만들지 않음 (`valve_hot_water`=1, `flush_on`=0) | `machine_state`=3, `service_state`=1, `phase`=Idle | 확인 필요 |
| brew-S56 | 전원 버튼 안 눌림, 에스프레소 버튼 안 눌림, 보일러 109.9℃, 이번 주기 유량 1.0mL, 원위치 스위치 0, 압착 위치 스위치 1, 스팀 버튼 눌림, 온수 밸브 닫힘, 직전 주기에 유닛 모터 원위치 방향, 직전 주기에 온수/스팀 상태 온수 나오는 중, 직전 주기에 모터 구동 시간 9.899초, 직전 주기에 잔이 끝나면 꺼질 예정 맞음, 직전 주기에 기억하는 전원 버튼 값 안 눌림, 직전 주기에 기억하는 스팀 버튼 값 안 눌림, 직전 주기에 온수/스팀 상태가 된 지 0.1초, 직전 주기에 내보낸 온수 10.0mL → 상태 준비, 온수/스팀 상태 없음, 잔이 끝나면 꺼질 예정 아님 (`btn_power`=0, `btn_espresso`=0, `boiler_temp_dc`=1099, `flow_dml`=10, `unit_at_home`=0, `unit_at_press`=1, `btn_steam`=1, `valve_hot_water`=0, `pre(unit_motor)`=2, `pre(service_state)`=1, `pre(move_ms)`=9899, `pre(off_pending)`=1, `pre(power_seen)`=0, `pre(steam_seen)`=0, `pre(service_ms)`=100, `pre(hot_water_dml)`=100) | `machine_state`=2, `service_state`=0, `off_pending`=0 | 확인 필요 |
| brew-S57 | 식히는 물 흘림 → 펌프 켜짐, 온수 밸브 열림, 커피 단계 만들지 않음 (`flush_on`=1) | `pump_on`=1, `valve_hot_water`=1, `phase`=Idle | 확인 필요 |
| brew-S58 | 식히는 물 흘림 → 펌프 켜짐, 온수 밸브 열림, 커피 단계 만들지 않음 (`flush_on`=1) | `pump_on`=1, `valve_hot_water`=1, `phase`=Idle | 확인 필요 |
| brew-S59 | 전원 버튼 안 눌림, 에스프레소 버튼 눌림, 보일러 92.9℃, 압착 위치 스위치 0, 직전 주기에 상태 준비, 직전 주기에 모터 구동 시간 0.1초, 직전 주기에 기억하는 에스프레소 버튼 값 안 눌림, 직전 주기에 온수/스팀 상태가 된 지 299.9초 (물통, 물받이, 찌꺼기통 정상) → 상태 동작 중, 온수/스팀 상태 없음 (`btn_power`=0, `btn_espresso`=1, `boiler_temp_dc`=929, `unit_at_press`=0, `pre(machine_state)`=2, `pre(move_ms)`=100, `pre(espresso_seen)`=0, `pre(service_ms)`=299900, `tank_present`=1, `tank_level_ml`=1000, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `pre(grounds_count)`=0, `pre(grounds_out_ms)`=0) | `machine_state`=3, `service_state`=0 | 확인 필요 |
| brew-S60 | 전원 버튼 안 눌림, 보일러 92.9℃, 원위치 스위치 1, 압착 위치 스위치 0, 직전 주기에 커피 단계 원위치로 복귀, 직전 주기에 잔이 끝나면 꺼질 예정 아님, 직전 주기에 온수/스팀 상태가 된 지 299.9초 → 상태 준비 (`btn_power`=0, `boiler_temp_dc`=929, `unit_at_home`=1, `unit_at_press`=0, `pre(phase)`=Return, `pre(off_pending)`=0, `pre(service_ms)`=299900) | `machine_state`=2 | 확인 필요 |
| brew-S61 | 전원 버튼 안 눌림, 보일러 87.9℃, 원위치 스위치 1, 압착 위치 스위치 0, 직전 주기에 커피 단계 원위치로 복귀, 직전 주기에 잔이 끝나면 꺼질 예정 아님, 직전 주기에 온수/스팀 상태가 된 지 299.9초 → 상태 예열 중 (`btn_power`=0, `boiler_temp_dc`=879, `unit_at_home`=1, `unit_at_press`=0, `pre(phase)`=Return, `pre(off_pending)`=0, `pre(service_ms)`=299900) | `machine_state`=1 | 확인 필요 |
| brew-S62 | 히터 켜짐, 커피 단계 압착 위치로 이동, 직전 주기에 온수/스팀 상태가 된 지 299.9초 → 상태 동작 중 (`heater_on`=1, `phase`=Press, `pre(service_ms)`=299900) | `machine_state`=3 | 확인 필요 |
| brew-S49 | 전원 버튼 안 눌림, 에스프레소 버튼 눌림, 보일러 93.0℃, 이번 주기 유량 1.0mL, 원위치 스위치 0, 온수 버튼 안 눌림, 물통 끼워짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참 아님, 찌꺼기통 끼워짐, 직전 주기에 유닛 모터 정지, 직전 주기에 온수/스팀 상태 온수 나오는 중, 직전 주기에 기억하는 에스프레소 버튼 값 안 눌림, 직전 주기에 온수/스팀 상태가 된 지 0.1초, 직전 주기에 내보낸 온수 199.0mL, 직전 주기에 쌓인 잔 수 5, 직전 주기에 찌꺼기통이 빠져 있던 시간 5초, 직전 주기에 이번 잔에서 분쇄함 맞음 → 상태 준비, 온수/스팀 상태 없음, 물 보충 표시 꺼짐, 단계 만들지 않음, 쌓인 잔 수 1 (`btn_power`=0, `btn_espresso`=1, `boiler_temp_dc`=930, `flow_dml`=10, `unit_at_home`=0, `btn_hot_water`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `pre(unit_motor)`=0, `pre(service_state)`=1, `pre(espresso_seen)`=0, `pre(service_ms)`=100, `pre(hot_water_dml)`=1990, `pre(grounds_count)`=5, `pre(grounds_out_ms)`=5000, `pre(cup_ground)`=1) | `machine_state`=2, `service_state`=0, `need_water`=0, `phase`=Idle, `grounds_count`=1 | 확인 필요 |
| brew-S50 | 보일러 87.9℃, 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 물통 끼워짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참 아님, 찌꺼기통 끼워짐, 찌꺼기통 비우기 표시 켜짐, 직전 주기에 상태 준비, 직전 주기에 찌꺼기통 비우기 표시 꺼짐, 직전 주기에 기억하는 에스프레소 버튼 값 안 눌림, 직전 주기에 기억하는 온수 버튼 값 안 눌림, 직전 주기에 찌꺼기통이 빠져 있던 시간 4.999초 → 상태 예열 중, 온수/스팀 상태 없음, 단계 만들지 않음, 쌓인 잔 수 10 (`boiler_temp_dc`=879, `btn_hot_water`=0, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `need_grounds`=1, `pre(machine_state)`=2, `pre(need_grounds)`=0, `pre(espresso_seen)`=0, `pre(hot_water_seen)`=0, `pre(grounds_out_ms)`=4999) | `machine_state`=1, `service_state`=0, `phase`=Idle, `grounds_count`=10 | 확인 필요 |
| brew-S51 | 에스프레소 버튼 눌림, 보일러 87.9℃, 온수 버튼 눌림, 스팀 버튼 안 눌림, 물통 끼워짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참 아님, 찌꺼기통 끼워짐, 히터 켜짐, 직전 주기에 상태 준비, 직전 주기에 기억하는 에스프레소 버튼 값 눌림, 직전 주기에 기억하는 온수 버튼 값 눌림, 직전 주기에 찌꺼기통이 빠져 있던 시간 5초, 직전 주기에 이번 잔에서 분쇄함 아님 → 상태 예열 중, 온수/스팀 상태 없음, 단계 만들지 않음, 쌓인 잔 수 0 (`btn_espresso`=1, `boiler_temp_dc`=879, `btn_hot_water`=1, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `heater_on`=1, `pre(machine_state)`=2, `pre(espresso_seen)`=1, `pre(hot_water_seen)`=1, `pre(grounds_out_ms)`=5000, `pre(cup_ground)`=0) | `machine_state`=1, `service_state`=0, `phase`=Idle, `grounds_count`=0 | 확인 필요 |
| brew-S63 | 에스프레소 버튼 눌림, 보일러 87.9℃, 온수 버튼 눌림, 스팀 버튼 안 눌림, 물통 빠짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참 아님, 찌꺼기통 끼워짐, 히터 켜짐, 직전 주기에 상태 준비, 직전 주기에 기억하는 에스프레소 버튼 값 안 눌림, 직전 주기에 기억하는 온수 버튼 값 안 눌림, 직전 주기에 쌓인 잔 수 5, 직전 주기에 찌꺼기통이 빠져 있던 시간 4.999초, 직전 주기에 이번 잔에서 분쇄함 아님 → 상태 예열 중, 온수/스팀 상태 없음, 물 보충 표시 켜짐, 단계 만들지 않음, 쌓인 잔 수 5 (`btn_espresso`=1, `boiler_temp_dc`=879, `btn_hot_water`=1, `btn_steam`=0, `tank_present`=0, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `heater_on`=1, `pre(machine_state)`=2, `pre(espresso_seen)`=0, `pre(hot_water_seen)`=0, `pre(grounds_count)`=5, `pre(grounds_out_ms)`=4999, `pre(cup_ground)`=0) | `machine_state`=1, `service_state`=0, `need_water`=1, `phase`=Idle, `grounds_count`=5 | 확인 필요 |
| brew-S64 | 에스프레소 버튼 눌림, 보일러 87.9℃, 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 물통 끼워짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참 아님, 찌꺼기통 끼워짐, 유닛 모터 원위치 방향, 쌓인 잔 수 9, 직전 주기에 상태 준비, 직전 주기에 기억하는 에스프레소 버튼 값 안 눌림 → 상태 동작 중, 온수/스팀 상태 없음, 단계 원위치 대기 (`btn_espresso`=1, `boiler_temp_dc`=879, `btn_hot_water`=0, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `unit_motor`=2, `grounds_count`=9, `pre(machine_state)`=2, `pre(espresso_seen)`=0) | `machine_state`=3, `service_state`=0, `phase`=WaitHome | 확인 필요 |
| brew-S65 | 에스프레소 버튼 눌림, 보일러 87.9℃, 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 물통 끼워짐, 남은 물 99mL, 물받이 끼워짐, 물받이 가득 참 아님, 찌꺼기통 끼워짐, 히터 켜짐, 직전 주기에 상태 준비, 직전 주기에 기억하는 에스프레소 버튼 값 안 눌림, 직전 주기에 기억하는 온수 버튼 값 안 눌림, 직전 주기에 쌓인 잔 수 5 → 상태 예열 중, 온수/스팀 상태 없음, 물 보충 표시 켜짐, 단계 만들지 않음 (`btn_espresso`=1, `boiler_temp_dc`=879, `btn_hot_water`=0, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=99, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `heater_on`=1, `pre(machine_state)`=2, `pre(espresso_seen)`=0, `pre(hot_water_seen)`=0, `pre(grounds_count)`=5) | `machine_state`=1, `service_state`=0, `need_water`=1, `phase`=Idle | 확인 필요 |
| brew-S66 | 에스프레소 버튼 눌림, 보일러 87.9℃, 온수 버튼 눌림, 스팀 버튼 안 눌림, 물통 끼워짐, 남은 물 100mL, 물받이 빠짐, 물받이 가득 참 아님, 찌꺼기통 끼워짐, 히터 켜짐, 직전 주기에 상태 준비, 직전 주기에 찌꺼기통 비우기 표시 꺼짐, 직전 주기에 기억하는 에스프레소 버튼 값 안 눌림, 직전 주기에 기억하는 온수 버튼 값 눌림 → 상태 예열 중, 온수/스팀 상태 없음, 물받이 표시 켜짐, 단계 만들지 않음 (`btn_espresso`=1, `boiler_temp_dc`=879, `btn_hot_water`=1, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=0, `tray_full`=0, `grounds_present`=1, `heater_on`=1, `pre(machine_state)`=2, `pre(need_grounds)`=0, `pre(espresso_seen)`=0, `pre(hot_water_seen)`=1) | `machine_state`=1, `service_state`=0, `need_tray`=1, `phase`=Idle | 확인 필요 |
| brew-S67 | 에스프레소 버튼 눌림, 보일러 87.9℃, 온수 버튼 눌림, 스팀 버튼 안 눌림, 물통 끼워짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참 맞음, 찌꺼기통 끼워짐, 히터 켜짐, 직전 주기에 상태 준비, 직전 주기에 찌꺼기통 비우기 표시 꺼짐, 직전 주기에 기억하는 에스프레소 버튼 값 안 눌림, 직전 주기에 기억하는 온수 버튼 값 안 눌림 → 상태 예열 중, 온수/스팀 상태 없음, 물받이 표시 켜짐, 단계 만들지 않음 (`btn_espresso`=1, `boiler_temp_dc`=879, `btn_hot_water`=1, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=1, `grounds_present`=1, `heater_on`=1, `pre(machine_state)`=2, `pre(need_grounds)`=0, `pre(espresso_seen)`=0, `pre(hot_water_seen)`=0) | `machine_state`=1, `service_state`=0, `need_tray`=1, `phase`=Idle | 확인 필요 |
| brew-S68 | 에스프레소 버튼 눌림, 보일러 87.9℃, 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 물통 끼워짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참 아님, 찌꺼기통 빠짐, 히터 켜짐, 직전 주기에 상태 준비, 직전 주기에 찌꺼기통 비우기 표시 꺼짐, 직전 주기에 기억하는 에스프레소 버튼 값 안 눌림, 직전 주기에 찌꺼기통이 빠져 있던 시간 4.9초 → 상태 예열 중, 온수/스팀 상태 없음, 단계 만들지 않음, 찌꺼기통이 빠져 있던 시간 5초 (`btn_espresso`=1, `boiler_temp_dc`=879, `btn_hot_water`=0, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `grounds_present`=0, `heater_on`=1, `pre(machine_state)`=2, `pre(need_grounds)`=0, `pre(espresso_seen)`=0, `pre(grounds_out_ms)`=4900) | `machine_state`=1, `service_state`=0, `phase`=Idle, `grounds_out_ms`=5000 | 확인 필요 |
| brew-S69 | 에스프레소 버튼 눌림, 보일러 87.9℃, 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 찌꺼기통 끼워짐, 유닛 모터 원위치 방향, 물 보충 표시 꺼짐, 물받이 표시 꺼짐, 직전 주기에 상태 준비, 직전 주기에 기억하는 에스프레소 버튼 값 안 눌림, 직전 주기에 쌓인 잔 수 10, 직전 주기에 찌꺼기통이 빠져 있던 시간 4.999초, 직전 주기에 이번 잔에서 분쇄함 맞음 → 상태 예열 중, 온수/스팀 상태 없음, 단계 만들지 않음, 쌓인 잔 수 10 (`btn_espresso`=1, `boiler_temp_dc`=879, `btn_hot_water`=0, `btn_steam`=0, `grounds_present`=1, `unit_motor`=2, `need_water`=0, `need_tray`=0, `pre(machine_state)`=2, `pre(espresso_seen)`=0, `pre(grounds_count)`=10, `pre(grounds_out_ms)`=4999, `pre(cup_ground)`=1) | `machine_state`=1, `service_state`=0, `phase`=Idle, `grounds_count`=10 | 확인 필요 |
| brew-S70 | 에스프레소 버튼 눌림, 보일러 87.9℃, 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 찌꺼기통 끼워짐, 히터 켜짐, 그라인더 정지, 물 보충 표시 꺼짐, 물받이 표시 꺼짐, 직전 주기에 상태 준비, 직전 주기에 기억하는 에스프레소 버튼 값 안 눌림, 직전 주기에 쌓인 잔 수 10, 직전 주기에 찌꺼기통이 빠져 있던 시간 5초 → 상태 동작 중, 온수/스팀 상태 없음, 단계 원위치 대기 (`btn_espresso`=1, `boiler_temp_dc`=879, `btn_hot_water`=0, `btn_steam`=0, `grounds_present`=1, `heater_on`=1, `grinder_on`=0, `need_water`=0, `need_tray`=0, `pre(machine_state)`=2, `pre(espresso_seen)`=0, `pre(grounds_count)`=10, `pre(grounds_out_ms)`=5000) | `machine_state`=3, `service_state`=0, `phase`=WaitHome | 확인 필요 |
| brew-S71 | 에스프레소 버튼 눌림, 보일러 87.9℃, 원위치 스위치 0, 온수 버튼 눌림, 물통 끼워짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참 아님, 찌꺼기통 끼워짐, 단계 만들지 않음, 직전 주기에 상태 준비, 직전 주기에 유닛 모터 정지, 직전 주기에 찌꺼기통 비우기 표시 꺼짐, 직전 주기에 기억하는 에스프레소 버튼 값 안 눌림, 직전 주기에 기억하는 온수 버튼 값 안 눌림 → 상태 꺼짐, 온수/스팀 상태 없음 (`btn_espresso`=1, `boiler_temp_dc`=879, `unit_at_home`=0, `btn_hot_water`=1, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `phase`=Idle, `pre(machine_state)`=2, `pre(unit_motor)`=0, `pre(need_grounds)`=0, `pre(espresso_seen)`=0, `pre(hot_water_seen)`=0) | `machine_state`=0, `service_state`=0 | 확인 필요 |
| brew-S72 | 전원 버튼 안 눌림, 에스프레소 버튼 눌림, 보일러 0.0℃, 원위치 스위치 0, 물통 끼워짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참 아님, 찌꺼기통 끼워짐, 직전 주기에 상태 준비, 직전 주기에 유닛 모터 정지, 직전 주기에 찌꺼기통 비우기 표시 꺼짐, 직전 주기에 기억하는 에스프레소 버튼 값 안 눌림 → 상태 꺼짐, 온수/스팀 상태 없음 (`btn_power`=0, `btn_espresso`=1, `boiler_temp_dc`=0, `unit_at_home`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `pre(machine_state)`=2, `pre(unit_motor)`=0, `pre(need_grounds)`=0, `pre(espresso_seen)`=0) | `machine_state`=0, `service_state`=0 | 확인 필요 |
| brew-S73 | 전원 버튼 안 눌림, 에스프레소 버튼 눌림, 보일러 110.0℃, 원위치 스위치 0, 물통 끼워짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참 아님, 찌꺼기통 끼워짐, 직전 주기에 상태 준비, 직전 주기에 유닛 모터 정지, 직전 주기에 찌꺼기통 비우기 표시 꺼짐, 직전 주기에 기억하는 에스프레소 버튼 값 안 눌림 → 상태 꺼짐, 온수/스팀 상태 없음 (`btn_power`=0, `btn_espresso`=1, `boiler_temp_dc`=1100, `unit_at_home`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `pre(machine_state)`=2, `pre(unit_motor)`=0, `pre(need_grounds)`=0, `pre(espresso_seen)`=0) | `machine_state`=0, `service_state`=0 | 확인 필요 |
| brew-S74 | 전원 버튼 안 눌림, 에스프레소 버튼 눌림, 보일러 87.9℃, 원위치 스위치 1, 압착 위치 스위치 1, 물통 끼워짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참 아님, 찌꺼기통 끼워짐, 직전 주기에 상태 준비, 직전 주기에 찌꺼기통 비우기 표시 꺼짐, 직전 주기에 기억하는 에스프레소 버튼 값 안 눌림 → 상태 꺼짐, 온수/스팀 상태 없음 (`btn_power`=0, `btn_espresso`=1, `boiler_temp_dc`=879, `unit_at_home`=1, `unit_at_press`=1, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `pre(machine_state)`=2, `pre(need_grounds)`=0, `pre(espresso_seen)`=0) | `machine_state`=0, `service_state`=0 | 확인 필요 |
| brew-S75 | 보일러 -0.1℃, 원위치 스위치 1, 온수 버튼 눌림, 물통 끼워짐, 남은 물 99mL, 직전 주기에 단계 원위치 대기, 직전 주기에 기억하는 온수 버튼 값 안 눌림 → 상태 꺼짐, 온수/스팀 상태 없음, 물 보충 표시 꺼짐, 단계 만들지 않음 (`boiler_temp_dc`=-1, `unit_at_home`=1, `btn_hot_water`=1, `tank_present`=1, `tank_level_ml`=99, `pre(phase)`=WaitHome, `pre(hot_water_seen)`=0) | `machine_state`=0, `service_state`=0, `need_water`=0, `phase`=Idle | 확인 필요 |
| brew-S76 | 원위치 스위치 1, 물통 빠짐, 잔이 끝나면 꺼질 예정 맞음, 직전 주기에 단계 원위치 대기 → 상태 동작 중, 단계 원위치 복귀 (`unit_at_home`=1, `tank_present`=0, `off_pending`=1, `pre(phase)`=WaitHome) | `machine_state`=3, `phase`=Return | 확인 필요 |
| brew-S77 | 물통 끼워짐, 남은 물 99mL, 물 보충 표시 꺼짐, 직전 주기에 단계 분쇄, 직전 주기에 단계 경과 7초 → 상태 꺼짐, 단계 만들지 않음 (`tank_present`=1, `tank_level_ml`=99, `need_water`=0, `pre(phase)`=Grind, `pre(phase_ms)`=7000) | `machine_state`=0, `phase`=Idle | 확인 필요 |
| brew-S78 | 물통 빠짐, 히터 켜짐, 직전 주기에 단계 분쇄, 직전 주기에 단계 경과 7초 → 상태 동작 중, 단계 원위치 복귀 (`tank_present`=0, `heater_on`=1, `pre(phase)`=Grind, `pre(phase_ms)`=7000) | `machine_state`=3, `phase`=Return | 확인 필요 |
| brew-S79 | 물통 끼워짐, 히터 켜짐, 직전 주기에 물받이 끼워짐, 직전 주기에 찌꺼기통 끼워짐, 직전 주기에 단계 분쇄, 직전 주기에 단계 경과 6.899초 → 상태 동작 중, 단계 분쇄, 단계 경과 6.999초 (`tank_present`=1, `heater_on`=1, `pre(tray_present)`=1, `pre(grounds_present)`=1, `pre(phase)`=Grind, `pre(phase_ms)`=6899) | `machine_state`=3, `phase`=Grind, `phase_ms`=6999 | 확인 필요 |
| brew-S80 | 압착 위치 스위치 1, 물통 빠짐, 히터 켜짐, 직전 주기에 단계 압착 위치로 이동 → 상태 동작 중, 단계 원위치 복귀 (`unit_at_press`=1, `tank_present`=0, `heater_on`=1, `pre(phase)`=Press) | `machine_state`=3, `phase`=Return | 확인 필요 |
| brew-S81 | 원위치 스위치 1, 물통 끼워짐, 물받이 빠짐, 찌꺼기통 끼워짐, 상태 동작 중, 직전 주기에 단계 원위치 대기 → 그라인더 정지, 단계 분쇄 (`unit_at_home`=1, `tank_present`=1, `tray_present`=0, `grounds_present`=1, `machine_state`=3, `pre(phase)`=WaitHome) | `grinder_on`=0, `phase`=Grind | 확인 필요 |
| brew-S82 | 원위치 스위치 1, 물통 끼워짐, 물받이 끼워짐, 찌꺼기통 빠짐, 상태 동작 중, 직전 주기에 단계 원위치 대기, 직전 주기에 찌꺼기통이 빠져 있던 시간 4.901초 → 그라인더 정지, 단계 분쇄, 찌꺼기통이 빠져 있던 시간 5초 (`unit_at_home`=1, `tank_present`=1, `tray_present`=1, `grounds_present`=0, `machine_state`=3, `pre(phase)`=WaitHome, `pre(grounds_out_ms)`=4901) | `grinder_on`=0, `phase`=Grind, `grounds_out_ms`=5000 | 확인 필요 |
| brew-S83 | 압착 위치 스위치 0, 물통 끼워짐, 물받이 빠짐, 찌꺼기통 끼워짐, 상태 동작 중, 직전 주기에 단계 압착 위치로 이동 → 유닛 모터 정지, 단계 압착 위치로 이동 (`unit_at_press`=0, `tank_present`=1, `tray_present`=0, `grounds_present`=1, `machine_state`=3, `pre(phase)`=Press) | `unit_motor`=0, `phase`=Press | 확인 필요 |
| brew-S84 | 압착 위치 스위치 0, 물통 끼워짐, 물받이 끼워짐, 찌꺼기통 빠짐, 상태 동작 중, 직전 주기에 단계 압착 위치로 이동, 직전 주기에 쌓인 잔 수 5, 직전 주기에 찌꺼기통이 빠져 있던 시간 5초 → 유닛 모터 정지, 단계 압착 위치로 이동, 쌓인 잔 수 5 (`unit_at_press`=0, `tank_present`=1, `tray_present`=1, `grounds_present`=0, `machine_state`=3, `pre(phase)`=Press, `pre(grounds_count)`=5, `pre(grounds_out_ms)`=5000) | `unit_motor`=0, `phase`=Press, `grounds_count`=5 | 확인 필요 |
| brew-S85 | 보일러 91.9℃, 원위치 스위치 0, 물통 빠짐, 물받이 빠짐, 찌꺼기통 끼워짐, 직전 주기에 단계 원위치 대기, 직전 주기에 모터 구동 9.898초, 직전 주기에 추출이 멈춘 지 2초 → 상태 동작 중, 유닛 모터 정지, 온수/스팀 상태 없음, 단계 원위치 복귀 (`boiler_temp_dc`=919, `unit_at_home`=0, `tank_present`=0, `tray_present`=0, `grounds_present`=1, `pre(phase)`=WaitHome, `pre(move_ms)`=9898, `pre(pump_off_ms)`=2000) | `machine_state`=3, `unit_motor`=0, `service_state`=0, `phase`=Return | 확인 필요 |
| brew-S86 | 물받이 끼워짐, 찌꺼기통 빠짐, 단계 경과 60초, 직전 주기에 단계 원위치 대기, 직전 주기에 추출이 멈춘 지 2초 → 상태 동작 중, 유닛 모터 정지, 온수/스팀 상태 없음, 단계 원위치 대기 (`tray_present`=1, `grounds_present`=0, `phase_ms`=60000, `pre(phase)`=WaitHome, `pre(pump_off_ms)`=2000) | `machine_state`=3, `unit_motor`=0, `service_state`=0, `phase`=WaitHome | 확인 필요 |
| brew-S87 | 압착 위치 스위치 1, 물통 끼워짐, 물받이 빠짐, 찌꺼기통 끼워짐, 상태 동작 중, 직전 주기에 단계 압착 위치로 이동 → 추출 밸브 닫힘, 단계 추출 (`unit_at_press`=1, `tank_present`=1, `tray_present`=0, `grounds_present`=1, `machine_state`=3, `pre(phase)`=Press) | `valve_brew`=0, `phase`=Brew | 확인 필요 |
| brew-S88 | 이번 주기 유량 1.0mL, 물통 끼워짐, 물받이 빠짐, 상태 동작 중, 직전 주기에 추출 밸브 열림, 직전 주기에 단계 경과 0.099초, 직전 주기에 내린 물 20.0mL → 단계 추출, 내린 물 21.0mL (`flow_dml`=10, `tank_present`=1, `tray_present`=0, `machine_state`=3, `pre(valve_brew)`=1, `pre(phase_ms)`=99, `pre(water_dml)`=200) | `phase`=Brew, `water_dml`=210 | 확인 필요 |
| brew-S89 | 보일러 109.9℃, 압착 위치 스위치 0, 물통 끼워짐, 물받이 빠짐, 직전 주기에 단계 추출, 직전 주기에 단계 경과 60초, 직전 주기에 모터 구동 9.898초, 직전 주기에 내린 물 21.0mL → 상태 동작 중, 단계 압력 빼기, 내린 물 0.0mL (`boiler_temp_dc`=1099, `unit_at_press`=0, `tank_present`=1, `tray_present`=0, `pre(phase)`=Brew, `pre(phase_ms)`=60000, `pre(move_ms)`=9898, `pre(water_dml)`=210) | `machine_state`=3, `phase`=Rest, `water_dml`=0 | 확인 필요 |
| brew-S90 | 압착 위치 스위치 1, 물통 끼워짐, 상태 동작 중, 직전 주기에 단계 압착 위치로 이동, 직전 주기에 내린 물 21.0mL → 단계 추출, 내린 물 0.0mL (`unit_at_press`=1, `tank_present`=1, `machine_state`=3, `pre(phase)`=Press, `pre(water_dml)`=210) | `phase`=Brew, `water_dml`=0 | 확인 필요 |
| brew-S91 | 보일러 87.9℃, 이번 주기 유량 1.0mL, 압착 위치 스위치 0, 물통 끼워짐, 물받이 빠짐, 직전 주기에 추출 밸브 열림, 직전 주기에 단계 경과 0.1초, 직전 주기에 내린 물 39.0mL → 상태 동작 중, 단계 압력 빼기 (`boiler_temp_dc`=879, `flow_dml`=10, `unit_at_press`=0, `tank_present`=1, `tray_present`=0, `pre(valve_brew)`=1, `pre(phase_ms)`=100, `pre(water_dml)`=390) | `machine_state`=3, `phase`=Rest | 확인 필요 |
| brew-S92 | 물통 끼워짐, 물받이 끼워짐, 찌꺼기통 끼워짐, 추출 밸브 닫힘, 잔이 끝나면 꺼질 예정 맞음, 직전 주기에 추출 밸브 닫힘, 직전 주기에 단계 추출, 직전 주기에 단계 경과 0.1초 → 상태 동작 중, 단계 압력 빼기 (`tank_present`=1, `tray_present`=1, `grounds_present`=1, `valve_brew`=0, `off_pending`=1, `pre(valve_brew)`=0, `pre(phase)`=Brew, `pre(phase_ms)`=100) | `machine_state`=3, `phase`=Rest | 확인 필요 |

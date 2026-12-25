<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# brew 커피 만들기 (에스프레소, 아메리카노)

커피 음료는 1잔이든 2잔이든 (원위치가 아니면 WaitHome) → Grind → Press → Brew → Rest → Return 순서로 한 번만 거쳐 만든다. 1잔은 농도에 따라 5초, 7초, 9초를 갈아 40mL를 내리고, 2잔은 농도와 관계없이 10초를 갈아 80mL를 내린다. 앞 음료의 분쇄가 끊겨 유닛에 원두가 남아 있으면 그만큼 덜 간다. 아메리카노는 Return이 시작될 때 온수도 내보내기 시작하고(1잔 120mL, 2잔 240mL), 유닛 복귀와 온수가 모두 끝나야 끝난다. 단계가 바뀌는 조건이 없으면 `phase`는 그대로이다. 물받이나 찌꺼기통이 빠져 있으면(`BrewHold`) 그라인더, 펌프, 유닛 모터를 멈추었다가 다시 끼우면 이어서 만들고, 물통이 빠지면 만들던 잔을 취소하고 유닛을 원위치로 돌린다. 고장이 나면 만들던 잔을 취소하며 그 뒤의 동작은 faults의 FLT-009부터 FLT-015가 정한다. 내부 값은 동작을 설명하기 위한 것이므로, 출력이 모든 주기에 같다면 다른 방식으로 구현해도 된다.

상태: draft · 요구사항 33개 · 계약이 있는 요구사항 33개

## 요구사항

### BREW-001 에스프레소 만들기 시작

**While** 직전 주기의 `machine_state`가 2(준비)이고 `PowerPress`와 `OwedRinse`와 `WorkStop`이 모두 아닌 동안, **When** `EspressoOrder`가 일어나면, 제어기는 아메리카노 버튼, 온수 버튼, 스팀 버튼과 관계없이 같은 주기에 `machine_state`를 3(동작 중)으로 하고 `service_state`를 0(없음)으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 주문을 받았음을 알린다
- **검증:** 시험: 준비에서 에스프레소 버튼을 누른 주기에 3이 나온다. 전원 버튼을 함께 누르면 0이 나온다. 아메리카노, 온수, 스팀 버튼을 함께 누르면 에스프레소만 만든다
- **출처:** REQ-3, REQ-9-A2, REQ-8-A1, REQ-3-A2, REQ-2-A4, REQ-10-A3, REQ-24, REQ-26-A9, REQ-28-A3, REQ-26-A16, REQ-26-A15, REQ-31-A6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(machine_state) == 2 and EspressoOrder and not PowerPress and not OwedRinse and not WorkStop` | `machine_state == 3 and service_state == 0` | 조건부 증명 |

### BREW-002 준비가 아닐 때 누른 버튼 무시

**While** 직전 주기의 `machine_state`가 2(준비)가 아닌 동안, **When** `EspressoPress`나 `AmericanoPress`가 일어나면, 제어기는 직전 주기의 `phase`가 Idle이면 `phase`를 Idle로 두어야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 준비되기 전이나 만드는 중의 버튼이 다음 잔으로 이어지지 않게 한다
- **검증:** 시험: 꺼짐, 예열 중, 동작 중(온수, 스팀, 식히기 포함)에 에스프레소나 아메리카노 버튼을 눌러도 누르지 않았을 때와 모든 출력이 같다
- **출처:** REQ-8, REQ-8-A1, REQ-10-A3, REQ-26-A9

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `(EspressoPress or AmericanoPress) and pre(machine_state) != 2` | `phase == 'Idle' or pre(phase) != 'Idle'` | 조건부 증명 |

### BREW-003 만들지 않는 동안의 단계

**While** `machine_state`가 0, 1, 2 중 하나이거나 `service_state`가 0이 아니거나 `rinse`가 NoRinse가 아닌 동안, 제어기는 `phase`를 Idle로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 만드는 단계는 커피를 만드는 동안에만 있다
- **검증:** 분석: 커피를 만들지 않는 주기에 그라인더가 돌지 않고 추출 밸브가 닫혀 있다
- **출처:** REQ-7, REQ-1-A3, REQ-7-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `machine_state != 3 or service_state != 0 or rinse != 'NoRinse'` | `phase == 'Idle'` | 조건부 증명 |

### BREW-004 원위치에서 바로 분쇄

**While** `unit_at_home`이 1이고 `service_state`가 0이며 `rinse`가 NoRinse인 동안, **When** `machine_state`가 3이 아닌 값에서 3(동작 중)으로 바뀌면, 제어기는 같은 주기에 `phase`를 Grind로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 원두를 받을 자리에 유닛이 있으므로 기다릴 까닭이 없다
- **검증:** 시험: 원위치에서 버튼을 누른 주기에 그라인더가 돈다
- **출처:** REQ-3, REQ-3-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `machine_state == 3 and pre(machine_state) != 3 and service_state == 0 and rinse == 'NoRinse' and unit_at_home == 1` | `phase == 'Grind'` | 조건부 증명 |

### BREW-005 원위치가 아니면 분쇄 대기

**While** `unit_at_home`이 0이고 `service_state`가 0이며 `rinse`가 NoRinse인 동안, **When** `machine_state`가 3이 아닌 값에서 3(동작 중)으로 바뀌면, 제어기는 같은 주기에 `phase`를 WaitHome으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 유닛이 제자리에 없을 때 갈면 원두가 밖으로 떨어진다
- **검증:** 시험: 원위치가 아닐 때 버튼을 누르면 상태는 3이고 그라인더는 멈춰 있다
- **출처:** REQ-3, REQ-3-A1, REQ-2-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `machine_state == 3 and pre(machine_state) != 3 and service_state == 0 and rinse == 'NoRinse' and unit_at_home == 0` | `phase == 'WaitHome'` | 조건부 증명 |

### BREW-006 원위치에 온 뒤 분쇄

**While** `machine_state`가 3(동작 중)이고 직전 주기의 `phase`가 WaitHome이며 `tank_present`가 1인 동안, **When** `unit_at_home`이 1이면, 제어기는 같은 주기에 `phase`를 Grind로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 유닛이 원두를 받을 수 있게 된 뒤에 간다
- **검증:** 시험: 원위치 스위치가 1이 된 주기에 그라인더가 돌기 시작한다
- **출처:** REQ-3, REQ-3-A1, REQ-2-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `machine_state == 3 and pre(phase) == 'WaitHome' and tank_present == 1 and unit_at_home == 1` | `phase == 'Grind'` | 조건부 증명 |

### BREW-007 원두가 정한 양이 되면 압착 단계로

**While** `machine_state`가 3(동작 중)이고 직전 주기의 `phase`가 Grind인 동안, **When** `tank_present`가 1이고 직전 주기의 `bean_ms`가 직전 주기의 `grind_ms` 이상이면, 제어기는 같은 주기에 `phase`를 Press로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 음료에 쓸 원두 양을 가는 시간으로 맞춘다
- **검증:** 시험: 그라인더가 1잔이면 1단 50주기, 2단 70주기, 3단 90주기, 2잔이면 농도와 관계없이 100주기 이어서 돌고, 그다음 주기에 멈추면서 압착 방향 모터가 켜진다. 1잔 2단에서 분쇄 3초째에 물받이나 찌꺼기통을 뺐다가 끼우면 40주기를 더 돌아 모두 70주기가 된다. 유닛에 3초 분량이 남아 있으면 1잔 2단에서 40주기만 돈다
- **출처:** REQ-3, REQ-4, REQ-20-A1, REQ-24-A1, REQ-20-A3, REQ-18-A6, REQ-27, REQ-28-A1, REQ-28-A5, REQ-29-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `machine_state == 3 and pre(phase) == 'Grind' and tank_present == 1 and pre(bean_ms) >= pre(grind_ms)` | `phase == 'Press'` | 조건부 증명 |

### BREW-008 압착 위치에 닿으면 추출

**While** `machine_state`가 3(동작 중)이고 직전 주기의 `phase`가 Press이며 `tank_present`가 1인 동안, **When** `unit_at_press`가 1이면, 제어기는 보일러 온도와 관계없이 같은 주기에 `phase`를 Brew로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 온도가 낮아도 기다리지 않고 바로 내린다
- **검증:** 시험: 압착 스위치가 1이 된 주기에 80.0℃여도 모터가 멈추고 펌프가 돈다
- **출처:** REQ-4, REQ-5, REQ-5-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `machine_state == 3 and pre(phase) == 'Press' and tank_present == 1 and unit_at_press == 1` | `phase == 'Brew'` | 조건부 증명 |

### BREW-009 정한 양을 내리면 추출 끝

**While** `machine_state`가 3(동작 중)인 동안, **When** `BrewFull`이 되면, 제어기는 같은 주기에 `phase`를 Rest로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 1잔은 40.0mL, 2잔은 80.0mL로 양을 맞춘다
- **검증:** 시험: 펌프를 켠 다음 주기부터 더한 양이 1잔이면 39.9mL에서 펌프가 돌고 40.0mL가 된 주기에 멈춘다. 2잔이면 79.9mL에서 돌고 80.0mL가 된 주기에 멈춘다. 1잔을 15.0mL 내렸을 때 물받이나 찌꺼기통을 뺐다가 끼우면 남은 25.0mL를 더 내린다
- **출처:** REQ-5, REQ-6, REQ-5-A4, REQ-20-A1, REQ-24-A1, REQ-18-A1, REQ-20-A3, REQ-18-A6, REQ-26, REQ-28, REQ-28-A1, REQ-26-A2, REQ-28-A3, REQ-28-A5, REQ-26-A16

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `machine_state == 3 and BrewFull` | `phase == 'Rest'` | 조건부 증명 |

### BREW-010 2초 뒤 원위치로

**While** `machine_state`가 3(동작 중)이고 직전 주기의 `phase`가 Rest인 동안, **When** `StepTime`이 2000 ms 이상이면, 제어기는 같은 주기에 `phase`를 Return으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 압력이 남은 채 유닛을 움직이지 않는다
- **검증:** 시험: 추출이 끝나 펌프가 멈춘 주기부터 20주기 동안 모터가 멈춰 있고 21번째 주기에 원위치 방향으로 켜진다
- **출처:** REQ-6, REQ-7, REQ-5-A3, REQ-18-A2, REQ-18-A6, REQ-26-A1, REQ-26-A6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `machine_state == 3 and pre(phase) == 'Rest' and StepTime >= ms(2000)` | `phase == 'Return'` | 조건부 증명 |

### BREW-011 음료가 끝나고 준비로

**While** 직전 주기의 `off_pending`이 0이고 `PowerPress`와 `WorkStop`이 모두 아니며 `boiler_temp_dc`가 880(88.0℃) 이상인 동안, **When** `CupDone`이 되면, 제어기는 같은 주기에 `machine_state`를 2(준비)로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 다음 음료를 주문할 수 있음을 알린다
- **검증:** 시험: 88.0℃에서 에스프레소는 원위치 스위치가 1이 된 주기에 2가 나온다. 아메리카노는 유닛 복귀와 온수 가운데 늦은 쪽이 끝난 주기에 2가 나오고 그 전에는 3이다
- **출처:** REQ-7, REQ-7-A2, REQ-5-A3, REQ-18-A2, REQ-18-A6, REQ-26-A1, REQ-28-A5, REQ-26-A6, REQ-26-A16

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CupDone and pre(off_pending) == 0 and not PowerPress and not WorkStop and boiler_temp_dc >= 880` | `machine_state == 2` | 조건부 증명 |

### BREW-012 음료가 끝났는데 식었으면 예열 중으로

**While** 직전 주기의 `off_pending`이 0이고 `PowerPress`와 `WorkStop`이 모두 아니며 `boiler_temp_dc`가 880(88.0℃) 미만인 동안, **When** `CupDone`이 되면, 제어기는 같은 주기에 `machine_state`를 1(예열 중)로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 식은 보일러를 준비로 알리지 않는다
- **검증:** 시험: 87.9℃에서 음료가 끝난 주기에 1이 나온다
- **출처:** REQ-7-A2, REQ-2-A2, REQ-7, REQ-5-A3, REQ-2-A4, REQ-18-A2, REQ-18-A6, REQ-26-A1, REQ-28-A5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CupDone and pre(off_pending) == 0 and not PowerPress and not WorkStop and boiler_temp_dc < 880` | `machine_state == 1` | 조건부 증명 |

### BREW-013 만드는 중 누른 전원 버튼 기억

**While** `machine_state`가 3이고 `rinse`가 NoRinse이고 직전 주기의 `machine_state`도 3이며, 직전 주기의 `off_pending`이 1이거나 이번 주기에 `PowerPress`가 일어난 동안, 제어기는 `off_pending`을 1로 하고, 그 밖의 경우에는 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 만들던 음료를 버리지 않고 끝낸 뒤 끈다
- **검증:** 시험: 분쇄 중에 전원 버튼을 눌러도 나머지 단계와 아메리카노 온수가 그대로 이어진다
- **출처:** REQ-9-A1, REQ-9-A2, REQ-9-A3, REQ-9, REQ-9-A4, REQ-26-A4, REQ-31

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `machine_state == 3 and rinse == 'NoRinse' and pre(machine_state) == 3 and (pre(off_pending) == 1 or PowerPress)` | `off_pending == 1` | 조건부 증명 |
| C2 | `not (machine_state == 3 and rinse == 'NoRinse' and pre(machine_state) == 3 and (pre(off_pending) == 1 or PowerPress))` | `off_pending == 0` | 조건부 증명 |

### BREW-014 헹굴 필요가 없으면 음료를 끝내고 바로 끄기

**While** `RinseNeeded`가 아니고, 직전 주기의 `off_pending`이 1이거나 `PowerPress`가 일어난 동안, **When** `CupDone`이 되면, 제어기는 같은 주기에 `machine_state`를 0(꺼짐)으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 만드는 중에 받은 끄기 요청을 음료가 끝난 뒤 따른다
- **검증:** 시험: 켠 뒤 첫 커피의 분쇄 중에 전원 버튼을 누르고 물통을 빼면 다음 주기에 0이 나온다
- **출처:** REQ-9-A1, REQ-9, REQ-7, REQ-5-A3, REQ-9-A2, REQ-2-A4, REQ-9-A3, REQ-18-A2, REQ-9-A4, REQ-26-A4, REQ-32, REQ-31-A3, REQ-30-A6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CupDone and (pre(off_pending) == 1 or PowerPress) and not RinseNeeded` | `machine_state == 0` | 조건부 증명 |

### BREW-015 그라인더 구동

**While** `phase`가 Grind이고 `BrewHold`가 아니며 직전 주기의 `bean_ms`가 이번 주기의 `grind_ms`보다 작은 동안, 제어기는 `grinder_on`을 1로 하고, 그 밖의 경우에는 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 분쇄 단계에서만 원두를 갈고, 물받이나 찌꺼기통이 빠져 있으면 멈춘다. 유닛에 이미 든 원두가 이번 음료에 쓸 양만큼 있으면 더 갈지 않는다
- **검증:** 시험: 남은 원두가 없으면 분쇄 단계에서 두 통이 끼워진 모든 주기에 1, 나머지 주기에 0이다. 유닛에 8초 분량이 남아 있을 때 1잔 1단이나 2단을 주문하면 그라인더는 돌지 않고 분쇄 단계 1주기 뒤 압착으로 넘어간다
- **출처:** REQ-3, REQ-1-A3, REQ-7-A1, REQ-3-A1, REQ-20-A1, REQ-24-A1, REQ-20-A3, REQ-18-A6, REQ-29-A1, REQ-29, REQ-34-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `phase == 'Grind' and not BrewHold and pre(bean_ms) < grind_ms` | `grinder_on == 1` | 조건부 증명 |
| C2 | `not (phase == 'Grind' and not BrewHold and pre(bean_ms) < grind_ms)` | `grinder_on == 0` | 조건부 증명 |

### BREW-016 유닛 압착 방향 구동

**While** `unit_paused`가 0이고, `unit_goal`이 1(압착 위치)인데 `unit_back`이 0이거나, `unit_goal`이 2(원위치)인데 `unit_back`이 1이고 `unit_at_press`가 0인 동안, 제어기는 `unit_motor`를 1(압착 방향)로 하고, 그 밖의 경우에는 1로 하지 않아야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 압착 위치로 보내거나, 원위치로 가다 걸린 유닛을 반대쪽으로 잠깐 뺀다
- **검증:** 시험: 압착 스위치가 1이 된 주기에 모터가 멈춘다. 이동 중 물받이나 찌꺼기통을 빼면 그 주기에 멈추고 끼운 주기에 다시 켜진다. 원위치로 80주기를 보내도 닿지 않으면 다음 10주기 동안 1이 나온다
- **출처:** REQ-6, REQ-4, REQ-1-A3, REQ-7-A1, REQ-20-A1, REQ-24-A1, REQ-20-A3, REQ-18-A6, REQ-34-A3, REQ-38, REQ-38-A1, REQ-41, REQ-35-A3, REQ-40-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `unit_paused == 0 and ((unit_goal == 1 and unit_back == 0) or (unit_goal == 2 and unit_back == 1 and unit_at_press == 0))` | `unit_motor == 1` | 조건부 증명 |
| C2 | `not (unit_paused == 0 and ((unit_goal == 1 and unit_back == 0) or (unit_goal == 2 and unit_back == 1 and unit_at_press == 0)))` | `unit_motor != 1` | 조건부 증명 |

### BREW-017 유닛 원위치 방향 구동

**While** `unit_paused`가 0이고, `unit_goal`이 2(원위치)인데 `unit_back`이 0이거나, `unit_goal`이 1(압착 위치)인데 `unit_back`이 1이고 `unit_at_home`이 0인 동안, 제어기는 `unit_motor`를 2(원위치 방향)로 하고, 그 밖의 경우에는 2로 하지 않아야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 켜자마자 유닛을 제자리로 돌리고, 추출이 끝나면 찌꺼기를 떨어뜨리고, 압착 위치로 가다 걸린 유닛을 반대쪽으로 잠깐 뺀다
- **검증:** 시험: 원위치가 아닐 때 켜면 그 주기부터 2가 나오고 스위치가 1이 된 주기에 0이 나온다. 커피가 끝나 돌아오는 중에 물받이나 찌꺼기통을 빼면 그 주기에 멈추고 끼운 주기에 다시 켜진다. 압착 위치로 80주기를 보내도 닿지 않으면 다음 10주기 동안 2가 나온다
- **출처:** REQ-6, REQ-1-A1, REQ-7, REQ-1-A3, REQ-5-A3, REQ-7-A1, REQ-2-A4, REQ-7-A3, REQ-10-A1, REQ-20-A1, REQ-24-A1, REQ-18-A2, REQ-20-A3, REQ-18-A6, REQ-26-A1, REQ-26-A5, REQ-26-A6, REQ-33, REQ-34-A3, REQ-38, REQ-38-A1, REQ-41, REQ-35-A3, REQ-40-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `unit_paused == 0 and ((unit_goal == 2 and unit_back == 0) or (unit_goal == 1 and unit_back == 1 and unit_at_home == 0))` | `unit_motor == 2` | 조건부 증명 |
| C2 | `not (unit_paused == 0 and ((unit_goal == 2 and unit_back == 0) or (unit_goal == 1 and unit_back == 1 and unit_at_home == 0)))` | `unit_motor != 2` | 조건부 증명 |

### BREW-018 펌프 구동

**While** `valve_brew`가 1이거나 `valve_hot_water`가 1인 동안, 제어기는 `pump_on`을 1로 하고, 그 밖의 경우에는 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 커피를 추출하거나 헹구거나 온수 노즐로 물을 내보낼 때만 펌프가 필요하다
- **검증:** 시험: 추출 밸브나 온수 밸브가 열린 모든 주기에 1, 나머지 주기에 0이다
- **출처:** REQ-6, REQ-5, REQ-1-A3, REQ-5-A1, REQ-5-A3, REQ-7-A1, REQ-5-A5, REQ-5-A2, REQ-10, REQ-10-A1, REQ-10-A5, REQ-16-A3, REQ-18-A2, REQ-20-A1, REQ-24-A1, REQ-20-A3, REQ-18-A6, REQ-26, REQ-16-A5, REQ-10-A4, REQ-26-A5, REQ-30, REQ-31

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `valve_brew == 1 or valve_hot_water == 1` | `pump_on == 1` | 조건부 증명 |
| C2 | `not (valve_brew == 1 or valve_hot_water == 1)` | `pump_on == 0` | 조건부 증명 |

### BREW-019 추출 밸브

**While** `phase`가 Brew이고 `BrewHold`가 아니거나, `rinse`가 StartRinse 또는 OffRinse인 동안, 제어기는 `valve_brew`를 1로 하고, 그 밖의 경우에는 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 커피를 추출하거나 헹구는 동안만 추출 쪽으로 물길을 연다
- **검증:** 시험: 추출 단계에서 물받이와 찌꺼기통이 끼워진 모든 주기와 헹구는 물을 흘리는 모든 주기에 1, 온수와 식히기를 포함한 나머지 주기에 0이다
- **출처:** REQ-5-A1, REQ-1-A3, REQ-7-A1, REQ-10-A1, REQ-20-A1, REQ-24-A1, REQ-20-A3, REQ-18-A6, REQ-5, REQ-5-A3, REQ-5-A5, REQ-6, REQ-30, REQ-31, REQ-31-A3, REQ-33-A1, REQ-34-A3, REQ-31-A6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `(phase == 'Brew' and not BrewHold) or rinse in {'StartRinse', 'OffRinse'}` | `valve_brew == 1` | 조건부 증명 |
| C2 | `not ((phase == 'Brew' and not BrewHold) or rinse in {'StartRinse', 'OffRinse'})` | `valve_brew == 0` | 조건부 증명 |

### BREW-020 단계 시간 재기

**While** `phase`가 직전 주기와 다른 동안, 제어기는 `phase_ms`를 0 ms로 하고, `phase`가 직전 주기와 같으면 `StepTime` 값(120000 ms를 넘으면 120000 ms)으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 압력 빼기 2초, 추출 한도(1잔 60초, 2잔 120초)를 잰다. 멈춰 있던 분쇄와 추출의 시간은 넣지 않아 남은 시간부터 이어 간다
- **검증:** 분석: 2초는 20주기, 60초는 600주기가 된다
- **출처:** REQ-6, REQ-18-A6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `changed(phase)` | `phase_ms == ms(0)` | 조건부 증명 |
| C2 | `not (changed(phase))` | `phase_ms == min(StepTime, ms(120000))` | 조건부 증명 |

### BREW-021 내린 물의 양 재기

**While** `phase`가 Brew이고 직전 주기의 `valve_brew`가 1인 동안, 제어기는 `water_dml`을 직전 값에 이번 주기의 `flow_dml`을 더한 값(820을 넘으면 820)으로 하고, `phase`와 직전 주기의 `phase`가 모두 Brew인데 직전 주기의 `valve_brew`가 0이면 직전 값을 유지하고, 그 밖의 경우에는 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** `flow_dml`은 직전 100ms의 양이므로 펌프를 켠 첫 주기의 값은 이번 추출의 물이 아니다. 멈췄다가 이어 갈 때도 이미 내린 양을 기억해 정한 양을 맞춘다
- **검증:** 시험: 펌프를 켠 첫 주기의 유량은 더하지 않고 다음 주기부터 더한다. 물받이나 찌꺼기통이 빠져 멈춘 첫 주기의 유량은 더하고, 다시 켠 첫 주기의 유량은 더하지 않는다
- **출처:** REQ-5, REQ-5-A4, REQ-20-A1, REQ-24-A1, REQ-20-A3, REQ-18-A6, REQ-28-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `phase == 'Brew' and pre(valve_brew) == 1` | `water_dml == min(pre(water_dml) + flow_dml, 820)` | 조건부 증명 |
| C2 | `phase == 'Brew' and pre(phase) == 'Brew' and pre(valve_brew) == 0` | `water_dml == pre(water_dml)` | 조건부 증명 |
| C3 | `not (phase == 'Brew' and pre(phase) == 'Brew')` | `water_dml == 0` | 조건부 증명 |

### BREW-022 만드는 중에는 버튼과 관계없이 계속

**While** 직전 주기의 `machine_state`가 3(동작 중)이고 `service_state`가 0(없음)이고 `rinse`가 NoRinse이며 `WorkStop`과 `CupDone`과 `JamCancel`이 모두 아닌 동안, 제어기는 모든 버튼의 값과 관계없이 `machine_state`를 3(동작 중)으로 유지해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 만드는 중에 누른 버튼 때문에 음료가 끊기지 않게 한다
- **검증:** 시험: 각 단계에서 다섯 버튼을 눌러도 상태가 3으로 남는다. 물이 99mL가 되거나 물받이가 가득 차도 음료를 끝까지 만든다. 아메리카노 온수가 나오는 중에 온수 버튼을 눌러도 온수가 멈추지 않는다
- **출처:** REQ-8, REQ-9-A1, REQ-9-A2, REQ-9-A3, REQ-10-A3, REQ-18-A1, REQ-20-A1, REQ-24-A1, REQ-9-A4, REQ-18-A7, REQ-18-A6, REQ-26-A1, REQ-26-A4, REQ-26-A5, REQ-26-A9, REQ-26-A16, REQ-34-A3, REQ-31-A3, REQ-41-A1, REQ-41-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(machine_state) == 3 and pre(service_state) == 0 and pre(rinse) == 'NoRinse' and not WorkStop and not CupDone and not JamCancel` | `machine_state == 3` | 조건부 증명 |

### BREW-023 단계 유지

**While** `machine_state`가 3이고 `rinse`가 NoRinse이고 직전 주기의 `machine_state`도 3이며 `StepDone`이 아닌 동안, 제어기는 모든 버튼의 값과 관계없이 `phase`를 직전 주기의 값으로 유지해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 단계를 일찍 끝내거나 처음부터 다시 시작하지 않는다
- **검증:** 시험: 분쇄 3초째에 에스프레소 버튼을 다시 눌러도 분쇄는 처음 시작한 때부터 정한 시간에 끝난다
- **출처:** REQ-3, REQ-6, REQ-8, REQ-4, REQ-3-A1, REQ-9-A1, REQ-9-A3, REQ-20-A1, REQ-24-A1, REQ-26-A9, REQ-18-A6, REQ-34-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `machine_state == 3 and rinse == 'NoRinse' and pre(machine_state) == 3 and not StepDone` | `phase == pre(phase)` | 조건부 증명 |

### BREW-024 추출이 멈춘 시간 재기

**While** `valve_brew`가 1인 동안, 제어기는 `pump_off_ms`를 0 ms로 하고, `valve_brew`가 0이면 꺼진 동안에도 직전 값에 100 ms를 더한 값(2000 ms를 넘으면 2000 ms)으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 고장으로 멈췄다가 바로 해제하거나 다시 켜도 압력이 빠질 2초를 지킨다
- **검증:** 시험: 추출 중 과열로 멈추고 0.5초 뒤 고장을 해제하면, 유닛 모터는 펌프가 멈춘 주기부터 20주기 동안 멈춰 있고 21번째 주기에 원위치 방향으로 켜진다
- **출처:** REQ-7-A3, REQ-6, REQ-1-A1, REQ-10-A1, REQ-33

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `valve_brew == 1` | `pump_off_ms == ms(0)` | 조건부 증명 |
| C2 | `not (valve_brew == 1)` | `pump_off_ms == min(pre(pump_off_ms) + ms(100), ms(2000))` | 조건부 증명 |

### BREW-025 아메리카노 만들기 시작

**While** 직전 주기의 `machine_state`가 2(준비)이고 `PowerPress`와 `EspressoOrder`와 `OwedRinse`와 `WorkStop`이 모두 아닌 동안, **When** `AmericanoOrder`가 일어나면, 제어기는 온수 버튼, 스팀 버튼과 관계없이 같은 주기에 `machine_state`를 3(동작 중)으로 하고 `service_state`를 0(없음)으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 주문을 받았음을 알린다
- **검증:** 시험: 준비에서 아메리카노 버튼을 누른 주기에 3이 나온다. 온수나 스팀 버튼을 함께 누르면 아메리카노만 만든다. 예열 중이나 만드는 중에 누른 버튼은 무시하고 기억하지 않는다
- **출처:** REQ-26, REQ-26-A9, REQ-28-A3, REQ-26-A7, REQ-26-A16, REQ-26-A15

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(machine_state) == 2 and AmericanoOrder and not EspressoOrder and not PowerPress and not OwedRinse and not WorkStop` | `machine_state == 3 and service_state == 0` | 조건부 증명 |

### BREW-026 만들고 있는 음료 표시

**While** `machine_state`가 3이고 `service_state`가 0이고 `rinse`가 NoRinse이며 `DrinkCancel`이 아닌 동안, 제어기는 `drink_type`을, 직전 주기의 `machine_state`가 3이 아니면 `EspressoOrder`일 때 1(에스프레소), 아닐 때 2(아메리카노)로 하고, 직전 주기의 `machine_state`가 3이면 직전 값으로 유지하고, 그 밖의 경우(`machine_state`가 3이 아니거나 `service_state`가 0이 아니거나 `rinse`가 NoRinse가 아니거나 `DrinkCancel`)에는 0(없음)으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 무엇을 만들고 있는지 알린다
- **검증:** 시험: 에스프레소는 주문을 받은 주기부터 1, 아메리카노는 2이고 원위치를 기다리는 동안, 통이 빠져 멈춘 동안, 온수가 나오는 동안에도 같다. 음료가 끝난 주기, 물통이 빠져 취소된 주기, 고장으로 꺼진 주기에 0이 된다. 온수, 스팀, 식히기, 헹굼에서는 0이다
- **출처:** REQ-26-A10, REQ-26, REQ-26-A6, REQ-26-A14, REQ-26-A15, REQ-31-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `machine_state == 3 and service_state == 0 and rinse == 'NoRinse' and not DrinkCancel and pre(machine_state) != 3 and EspressoOrder` | `drink_type == 1` | 조건부 증명 |
| C2 | `machine_state == 3 and service_state == 0 and rinse == 'NoRinse' and not DrinkCancel and pre(machine_state) != 3 and not EspressoOrder` | `drink_type == 2` | 조건부 증명 |
| C3 | `machine_state == 3 and service_state == 0 and rinse == 'NoRinse' and not DrinkCancel and pre(machine_state) == 3` | `drink_type == pre(drink_type)` | 조건부 증명 |
| C4 | `not (machine_state == 3 and service_state == 0 and rinse == 'NoRinse' and not DrinkCancel)` | `drink_type == 0` | 조건부 증명 |

### BREW-027 잔 수 기억

**While** `phase`가 Idle이 아닌 동안, 제어기는 `two_cup`을, 직전 주기의 `phase`가 Idle이면 이번 주기의 `two_cup_sw` 값으로 하고, 아니면 직전 값으로 유지하고, `phase`가 Idle이면 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 버튼을 누른 순간의 잔 수로 끝까지 만든다
- **검증:** 시험: 버튼을 누른 주기의 스위치 값대로 1잔이나 2잔이 나온다. 원위치를 기다리거나 분쇄하는 중에 스위치를 바꿔도 만들던 음료의 양이 바뀌지 않는다
- **출처:** REQ-28, REQ-27-A1, REQ-26-A16

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `phase != 'Idle' and pre(phase) == 'Idle'` | `two_cup == two_cup_sw` | 조건부 증명 |
| C2 | `phase != 'Idle' and pre(phase) != 'Idle'` | `two_cup == pre(two_cup)` | 조건부 증명 |
| C3 | `phase == 'Idle'` | `two_cup == 0` | 조건부 증명 |

### BREW-028 농도와 잔 수에 따른 원두의 양

**While** `phase`가 Grind이고 직전 주기의 `cup_ground`가 0인 동안, 제어기는 `grind_ms`를, `two_cup`이 1이면 `strength`와 관계없이 10000 ms로, `two_cup`이 0이면 이번 주기의 `strength`가 1일 때 5000 ms, 3일 때 9000 ms, 그 밖의 값일 때 7000 ms로 하고, `phase`가 Grind이고 직전 주기의 `cup_ground`가 1이면 직전 값으로 유지하고, `phase`가 Grind가 아니면 0 ms로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 분쇄가 시작되는 순간의 농도로 원두 양을 정한다. 추출 유닛에는 한 번에 10초 동안 간 원두까지만 들어간다
- **검증:** 시험: 에스프레소와 아메리카노 모두 1잔이면 1단 5초, 2단 7초, 3단 9초, 2잔이면 세 농도 모두 10초를 간다. 버튼을 누른 뒤 원위치를 기다리는 동안 다이얼을 바꾸면 분쇄를 시작한 주기의 값을 따르고, 분쇄를 시작한 뒤에 바꾸면 영향이 없다. 유닛에 남은 원두가 없을 때의 시간이다. 다이얼 값이 0이나 4이면 7초를 간다
- **출처:** REQ-27, REQ-27-A1, REQ-28-A1, REQ-28-A5, REQ-29, REQ-3, REQ-26, REQ-29-A1, REQ-26-A16, REQ-26-A15

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `phase == 'Grind' and pre(cup_ground) == 0 and two_cup == 1` | `grind_ms == ms(10000)` | 조건부 증명 |
| C2 | `phase == 'Grind' and pre(cup_ground) == 0 and two_cup == 0 and strength == 1` | `grind_ms == ms(5000)` | 조건부 증명 |
| C3 | `phase == 'Grind' and pre(cup_ground) == 0 and two_cup == 0 and strength == 3` | `grind_ms == ms(9000)` | 조건부 증명 |
| C4 | `phase == 'Grind' and pre(cup_ground) == 0 and two_cup == 0 and strength != 1 and strength != 3` | `grind_ms == ms(7000)` | 조건부 증명 |
| C5 | `phase == 'Grind' and pre(cup_ground) == 1` | `grind_ms == pre(grind_ms)` | 조건부 증명 |
| C6 | `phase != 'Grind'` | `grind_ms == ms(0)` | 조건부 증명 |

### BREW-029 아메리카노 온수를 기다리고 시작하기

**While** `phase`가 Idle이 아니고 `DrinkCancel`과 `BrewFail`과 `PourDone`이 모두 아닌 동안, 제어기는 `pour`를, 직전 주기의 `phase`가 Idle이면 `drink_type`이 2일 때 Wait, 아닐 때 NoPour로 하고, 직전 주기의 `phase`가 Idle이 아니면 직전 주기의 `pour`가 Wait이고 `phase`가 Return일 때 Pour로, 아닐 때 직전 값으로 유지하고, 그 밖의 경우(`phase`가 Idle이거나 `DrinkCancel`이거나 `BrewFail`이거나 `PourDone`)에는 NoPour로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 추출이 끝나고 2초 뒤 유닛을 원위치로 돌리는 것과 동시에 온수를 내보내기 시작한다
- **검증:** 시험: 아메리카노의 추출이 끝나 펌프가 멈춘 주기부터 21번째 주기에 유닛 모터가 원위치 방향으로 켜지면서 온수 밸브와 펌프도 켜진다. 1잔은 119.9mL에서 켜져 있고 120.0mL가 된 주기에 꺼지며, 2잔은 이어서 240.0mL를 내보낸다. 유닛이 먼저 원위치에 와도 온수가 끝까지 나온다. 추출, 압력 빼기, 온수 중 언제든 물통을 뺐다 끼우면 온수가 다시 나오지 않는다. 온수 유량이 0이면 연속 30주기 켜지고 31번째 주기에 급수 이상으로 꺼진다(FLT-003)
- **출처:** REQ-26, REQ-26-A1, REQ-26-A6, REQ-26-A8, REQ-28, REQ-26-A2, REQ-26-A16, REQ-26-A15, REQ-37-A1, REQ-40-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `phase != 'Idle' and not DrinkCancel and not BrewFail and not PourDone and pre(phase) == 'Idle' and drink_type == 2` | `pour == 'Wait'` | 조건부 증명 |
| C2 | `phase != 'Idle' and not DrinkCancel and not BrewFail and not PourDone and pre(phase) == 'Idle' and drink_type != 2` | `pour == 'NoPour'` | 조건부 증명 |
| C3 | `phase != 'Idle' and not DrinkCancel and not BrewFail and not PourDone and pre(phase) != 'Idle' and pre(pour) == 'Wait' and phase == 'Return'` | `pour == 'Pour'` | 조건부 증명 |
| C4 | `phase != 'Idle' and not DrinkCancel and not BrewFail and not PourDone and pre(phase) != 'Idle' and not (pre(pour) == 'Wait' and phase == 'Return')` | `pour == pre(pour)` | 조건부 증명 |
| C5 | `phase == 'Idle' or DrinkCancel or BrewFail or PourDone` | `pour == 'NoPour'` | 조건부 증명 |

### BREW-030 아메리카노 온수의 양 재기

**While** `pour`와 직전 주기의 `pour`가 모두 Pour인 동안, 제어기는 `pour_dml`을, 직전 주기의 `valve_hot_water`가 1이면 직전 값에 이번 주기의 `flow_dml`을 더한 값(2420을 넘으면 2420)으로, 0이면 직전 값으로 하고, 그 밖의 경우에는 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** `flow_dml`은 직전 100ms의 양이므로 펌프를 켠 첫 주기의 값은 이 온수의 물이 아니다. 멈췄다가 이어 갈 때도 이미 내보낸 양을 기억한다
- **검증:** 시험: 펌프를 켠 첫 주기의 유량은 더하지 않는다. 50.0mL를 내보냈을 때 물받이나 찌꺼기통을 뺐다가 끼우면 1잔은 남은 70.0mL를 내보낸다
- **출처:** REQ-26, REQ-26-A2, REQ-26-A5, REQ-26-A16

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pour == 'Pour' and pre(pour) == 'Pour' and pre(valve_hot_water) == 1` | `pour_dml == min(pre(pour_dml) + flow_dml, 2420)` | 조건부 증명 |
| C2 | `pour == 'Pour' and pre(pour) == 'Pour' and pre(valve_hot_water) == 0` | `pour_dml == pre(pour_dml)` | 조건부 증명 |
| C3 | `not (pour == 'Pour' and pre(pour) == 'Pour')` | `pour_dml == 0` | 조건부 증명 |

### BREW-031 아메리카노 온수의 시간 재기

**While** `pour`와 직전 주기의 `pour`가 모두 Pour인 동안, 제어기는 `pour_ms`를, 직전 주기의 `valve_hot_water`가 1이면 직전 값에 100 ms를 더한 값(240000 ms를 넘으면 240000 ms)으로, 0이면 직전 값으로 하고, 그 밖의 경우에는 0 ms로 해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 물이 조금씩만 나올 때 온수가 끝없이 나오지 않게 한다. 멈춰 있던 시간은 넣지 않는다
- **검증:** 시험: 물이 조금씩만 나오면 온수 밸브가 1잔은 1200주기, 2잔은 2400주기 열려 있다가 다음 주기에 닫힌다
- **출처:** REQ-26-A8, REQ-26-A5, REQ-26-A15, REQ-40-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pour == 'Pour' and pre(pour) == 'Pour' and pre(valve_hot_water) == 1` | `pour_ms == min(pre(pour_ms) + ms(100), ms(240000))` | 조건부 증명 |
| C2 | `pour == 'Pour' and pre(pour) == 'Pour' and pre(valve_hot_water) == 0` | `pour_ms == pre(pour_ms)` | 조건부 증명 |
| C3 | `not (pour == 'Pour' and pre(pour) == 'Pour')` | `pour_ms == ms(0)` | 조건부 증명 |

### BREW-032 아메리카노 버튼 직전 값 기억

제어기는 매 주기 `americano_seen`을 이번 주기의 `btn_americano` 값으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 누르고 있던 버튼이 다음 주문으로 바뀌지 않게 누르는 순간만 가려낸다
- **검증:** 시험: 예열 중부터 누르고 있으면 준비가 되어도 시작하지 않고, 뗐다가 다시 누르면 시작한다
- **출처:** REQ-26-A9, REQ-1-A5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `americano_seen == btn_americano` | 증명됨 |

### BREW-033 유닛에 든 원두의 양 기억

**While** `grinder_on`이 1인 동안, 제어기는 `bean_ms`를 직전 값에 100 ms를 더한 값(10000 ms를 넘으면 10000 ms)으로 하고, `grinder_on`이 0이면 `phase`가 Grind가 아니고 `unit_at_home`이 0일 때 0 ms로, 아닐 때 직전 값으로 유지해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 분쇄가 끊겨 유닛에 남은 원두를 빼고 갈아, 다음 음료의 원두와 합쳐도 유닛에 들어가는 10초 분량을 넘지 않게 한다
- **검증:** 시험: 3단을 8초 갈다가 물통을 빼고, 다시 끼운 뒤 2잔을 주문하면 그라인더가 20주기만 돈다. 분쇄 3초째에 과열로 멈췄다가 해제해 준비가 된 뒤 1잔 2단을 주문해도 40주기만 돈다. 압착 위치로 가다가 취소되어 유닛이 원위치로 돌아왔으면 다음 음료는 정한 시간을 모두 간다
- **출처:** REQ-29, REQ-29-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `grinder_on == 1` | `bean_ms == min(pre(bean_ms) + ms(100), ms(10000))` | 조건부 증명 |
| C2 | `grinder_on == 0 and phase != 'Grind' and unit_at_home == 0` | `bean_ms == ms(0)` | 조건부 증명 |
| C3 | `grinder_on == 0 and not (phase != 'Grind' and unit_at_home == 0)` | `bean_ms == pre(bean_ms)` | 조건부 증명 |

## 증명된 성질

| ID | 성질 | 식 | 판정 |
|---|---|---|---|
| BREW-P1 | 커피를 추출하려고 추출 밸브를 연 동안 유닛은 압착 위치에 있고 유닛 모터는 멈춰 있다 | `implies(valve_brew == 1 and rinse_active == 0, unit_at_press == 1 and unit_motor == 0)` | 증명됨 (1단계 귀납) |
| BREW-P2 | 유닛 모터는 커피 추출이나 헹굼이 멈추고 2초가 지난 뒤에만 돈다. 고장으로 멈췄다가 바로 해제하거나 다시 켠 때도 같다. 이를 위해 압착 위치로 이동하는 단계에서는 추출이 멈춘 시간이 2초 이상이고, 내부 값은 늘 `StateOk`를 지킨다 | `implies(unit_motor != 0, valve_brew == 0 and pre(pump_off_ms) >= ms(2000)) and implies(phase == 'Press', pump_off_ms >= ms(2000)) and StateOk` | 증명됨 (2단계 귀납) |
| BREW-P7 | 커피를 추출하려고 추출 밸브를 연 동안 원위치 스위치는 0이다 | `implies(valve_brew == 1 and rinse_active == 0, unit_at_home == 0)` | 증명됨 (1단계 귀납) |
| BREW-P3 | 커피 만들기는 준비 상태에서 에스프레소나 아메리카노 버튼을 새로 눌렀을 때만 시작한다 | `implies(phase != 'Idle' and pre(phase) == 'Idle', pre(machine_state) == 2 and (EspressoPress or AmericanoPress))` | 증명됨 (1단계 귀납) |
| BREW-P4 | 하던 일 중단(`WorkStop`)이나 유닛 걸림이 아니면 만들던 잔은 유닛이 원위치로 돌아올 때까지 끊기지 않는다 | `implies(pre(phase) != 'Idle' and phase == 'Idle' and not WorkStop and fault_code != 4, pre(phase) == 'Return' and unit_at_home == 1)` | 증명됨 (2단계 귀납) |
| BREW-P5 | 이번 추출에서 이미 정한 양(1잔 40.0mL, 2잔 80.0mL)을 내렸으면 추출 단계가 아니고 추출 밸브가 닫혀 있다 | `implies(valve_brew == 1 or phase == 'Brew', water_dml < (800 if two_cup == 1 else 400))` | 증명됨 (1단계 귀납) |
| BREW-P6 | 그라인더가 도는 동안 유닛 모터와 펌프는 멈춰 있다. 이를 위해 내부 값은 늘 `StateOk`를 지킨다 | `implies(grinder_on == 1, unit_motor == 0 and pump_on == 0) and StateOk` | 증명됨 (2단계 귀납) |
| BREW-P8 | 유닛에 든 원두가, 앞 음료의 분쇄가 끊겨 남은 것까지 합쳐 10초 분량이 되면 그라인더는 더 돌지 않는다. 이미 원두를 쓴 음료에서 분쇄 단계를 다시 시작하지도 않는다. 이를 위해 내부 값은 늘 `StateOk`를 지킨다 | `implies(grinder_on == 1, pre(bean_ms) < ms(10000)) and implies(phase == 'Grind' and pre(phase) != 'Grind', pre(cup_ground) == 0) and StateOk` | 증명됨 (2단계 귀납) |
| BREW-P9 | 이번 아메리카노에서 이미 정한 온수(1잔 120.0mL, 2잔 240.0mL)를 내보냈으면 온수를 더 내보내지 않으며, 온수는 추출 밸브가 닫힌 뒤 원위치로 돌아가는 단계에서만 더한다. 이를 위해 내부 값은 늘 `StateOk`를 지킨다 | `implies(pour == 'Pour', pour_dml < (2400 if two_cup == 1 else 1200) and phase == 'Return' and drink_type == 2 and valve_brew == 0) and StateOk` | 증명됨 (2단계 귀납) |
| BREW-P10 | 아메리카노 온수는 한 번에 1잔 120초, 2잔 240초를 넘겨 나오지 않는다 | `implies(pour == 'Pour', pour_ms < (ms(240000) if two_cup == 1 else ms(120000)))` | 증명됨 (1단계 귀납) |
| BREW-P11 | 분쇄에서 압착으로 넘어가는 주기에 유닛에 든 원두는 정한 양 이상이고, 이번 음료에서 그라인더가 돌았으면 정한 양보다 100 ms 이상 많지 않다. 그라인더가 돌기 시작한 뒤 분쇄가 끝날 때까지 정한 양과 잔 수가 바뀌지 않는다. 이를 위해 내부 값은 늘 `StateOk`를 지킨다 | `implies(pre(phase) == 'Grind' and phase == 'Press', pre(bean_ms) >= pre(grind_ms) and implies(pre(cup_ground) == 1, pre(bean_ms) < pre(grind_ms) + ms(100))) and implies(phase == 'Grind' and pre(cup_ground) == 1, grind_ms == pre(grind_ms) and two_cup == pre(two_cup)) and StateOk` | 증명됨 (2단계 귀납) |
| BREW-P12 | 만들던 아메리카노가 끝났는데 하던 일 중단(`WorkStop`)도 유닛 걸림도 물통 빠짐도 아니면, 직전 주기에 남은 온수가 없었거나 이번 주기에 온수가 끝났다. 추출을 기다리던 온수를 빼먹고 끝나지 않는다 | `implies(pre(drink_type) == 2 and machine_state != 3 and not WorkStop and fault_code != 4 and tank_present == 1, pre(pour) == 'NoPour' or PourDone) and implies(pre(phase) == 'Rest' and phase == 'Return' and pre(pour) == 'Wait' and tank_present == 1, pour == 'Pour')` | 증명됨 (2단계 귀납) |

## 확인한 상황

솔버가 조건마다 경계의 안팎을 골라 사람에게 보여 준 예입니다. 빌드할 때마다 계약이 지금도 같은 결과를 내는지 다시 증명합니다.

| ID | 상황 | 결과 | 사람 확인 |
|---|---|---|---|
| brew-S1 | 준비 상태에서 유닛이 원위치로 돌아오는 중에 에스프레소 버튼을 누름 (물통, 물받이, 찌꺼기통 정상), 직전 주기에 건너뛴 켤 때 헹굼이 남음 아님 → 동작 중으로 표시하고 분쇄하지 않고 원위치를 기다린다 (`btn_power`=0, `btn_espresso`=1, `boiler_temp_dc`=930, `unit_at_home`=0, `pre(machine_state)`=2, `pre(unit_motor)`=2, `pre(move_ms)`=5000, `pre(pump_off_ms)`=2000, `pre(espresso_seen)`=0, `tank_present`=1, `tank_level_ml`=1000, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `pre(grounds_count)`=0, `pre(grounds_out_ms)`=0, `pre(rinse_owed)`=0) | `machine_state`=3, `unit_motor`=2, `phase`=WaitHome, `grinder_on`=0 | 확인 필요 |
| brew-S2 | 분쇄 전 원위치를 기다리던 중 유닛이 원위치에 옴, 온도 정상 (물통, 물받이, 찌꺼기통 정상) (유닛에 남은 원두 없음) → 동작 중 그대로 분쇄를 시작한다 (`boiler_temp_dc`=930, `unit_at_home`=1, `unit_at_press`=0, `pre(phase)`=WaitHome, `pre(unit_motor)`=2, `tank_present`=1, `tank_level_ml`=1000, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `pre(grounds_count)`=0, `pre(grounds_out_ms)`=0, `pre(bean_ms)`=0) | `machine_state`=3, `phase`=Grind, `grinder_on`=1 | 확인 필요 |
| brew-S3 | 한 잔이 끝나 유닛이 원위치에 왔는데 보일러가 87.9℃, 전원 버튼을 누른 적 없음 (남은 아메리카노 온수 없음) → 예열 중으로 표시한다 (`btn_power`=0, `boiler_temp_dc`=879, `unit_at_home`=1, `unit_at_press`=0, `pre(phase)`=Return, `pre(unit_motor)`=2, `pre(off_pending)`=0, `pre(pour)`=NoPour) | `machine_state`=1 | 승인 · 담당자 · 2026-12-24 |
| brew-S4 | 한 잔이 끝나 유닛이 원위치에 온 순간 전원 버튼을 누름 (남은 아메리카노 온수 없음), 직전 주기에 헹굼과 관계없음, 켠 뒤로 커피를 뽑지 않음 → 바로 꺼진다 (`btn_power`=1, `unit_at_home`=1, `pre(phase)`=Return, `pre(power_seen)`=0, `pre(pour)`=NoPour, `pre(rinse)`=NoRinse, `pre(coffee_made)`=0) | `machine_state`=0 | 승인 · 담당자 · 2026-12-24 |
| brew-S5 | 준비 상태에서 전원 버튼과 에스프레소 버튼을 동시에 누름, 직전 주기에 헹굼과 관계없음, 켠 뒤로 커피를 뽑지 않음 → 꺼지고 커피는 만들지 않는다 (`btn_power`=1, `btn_espresso`=1, `pre(machine_state)`=2, `pre(power_seen)`=0, `pre(espresso_seen)`=0, `pre(rinse)`=NoRinse, `pre(coffee_made)`=0) | `machine_state`=0, `phase`=Idle | 승인 · 담당자 · 2026-12-24 |
| brew-S6 | 커피를 만드는 중에 전원 버튼을 이미 한 번 눌러 꺼질 예정인데 다시 누름, 고장 없음, 잔은 아직 안 끝남, 직전 주기에 헹굼과 관계없음, 직전 주기에 물이 안 흐른 시간 0초 → 만들기를 계속하고 꺼질 예정도 그대로이다 (`btn_power`=1, `boiler_temp_dc`=930, `unit_at_home`=0, `pre(machine_state)`=3, `pre(service_state)`=0, `pre(unit_motor)`=0, `pre(power_seen)`=0, `pre(off_pending)`=1, `pre(rinse)`=NoRinse, `pre(dry_ms)`=0) | `machine_state`=3, `off_pending`=1 | 확인 필요 |
| brew-S7 | 단계 추출 (물통, 물받이, 찌꺼기통 정상) → 펌프 켜짐, 추출 밸브 열림, 펌프가 멈춘 지 0초 (`phase`=Brew, `tank_present`=1, `tank_level_ml`=1000, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `pre(grounds_count)`=0, `pre(grounds_out_ms)`=0) | `pump_on`=1, `valve_brew`=1, `pump_off_ms`=0 | 확인 필요 |
| brew-S8 | 추출 밸브 열림, 직전 주기에 펌프가 멈춘 지 2초, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 상태 동작 중, 유닛 모터 정지, 펌프 켜짐, 단계 추출, 펌프가 멈춘 지 0초 (`valve_brew`=1, `pre(pump_off_ms)`=2000, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `machine_state`=3, `unit_motor`=0, `pump_on`=1, `phase`=Brew, `pump_off_ms`=0 | 확인 필요 |
| brew-S12 | 전원 버튼 눌림, 에스프레소 버튼 눌림, 보일러 92.9℃, 압착 위치 스위치 0, 직전 주기에 상태 준비, 직전 주기에 히터 켜짐, 직전 주기에 모터 구동 0.1초, 직전 주기에 기억하는 전원 버튼 값 안 눌림, 직전 주기에 기억하는 에스프레소 버튼 값 안 눌림, 직전 주기에 헹굼과 관계없음, 켠 뒤로 커피를 뽑지 않음 → 상태 꺼짐, 히터 꺼짐 (`btn_power`=1, `btn_espresso`=1, `boiler_temp_dc`=929, `unit_at_press`=0, `pre(machine_state)`=2, `pre(heater_on)`=1, `pre(move_ms)`=100, `pre(power_seen)`=0, `pre(espresso_seen)`=0, `pre(rinse)`=NoRinse, `pre(coffee_made)`=0) | `machine_state`=0, `heater_on`=0 | 확인 필요 |
| brew-S15 | 전원 버튼 안 눌림, 에스프레소 버튼 눌림, 보일러 92.0℃, 유닛 모터 압착 방향, 단계 경과 0초, 직전 주기에 히터 꺼짐, 직전 주기에 단계 경과 6.9초, 직전 주기에 꺼질 예정, 직전 주기에 기억하는 에스프레소 버튼 값 안 눌림, 직전 주기에 반대쪽으로 뺀 횟수 0번, 직전 주기에 이번 유닛 동작 시간 0초 → 상태 동작 중, 히터 꺼짐, 단계 압착 위치로 이동, 꺼질 예정 (`btn_power`=0, `btn_espresso`=1, `boiler_temp_dc`=920, `unit_motor`=1, `phase_ms`=0, `pre(heater_on)`=0, `pre(phase_ms)`=6900, `pre(off_pending)`=1, `pre(espresso_seen)`=0, `pre(unit_tries)`=0, `pre(move_ms)`=0) | `machine_state`=3, `heater_on`=0, `phase`=Press, `off_pending`=1 | 확인 필요 |
| brew-S17 | 전원 버튼 안 눌림, 에스프레소 버튼 눌림, 보일러 92.9℃, 원위치 스위치 0, 그라인더 켜짐, 직전 주기에 히터 꺼짐, 직전 주기에 단계 경과 6.899초, 직전 주기에 꺼질 예정 아님, 직전 주기에 기억하는 전원 버튼 값 안 눌림, 직전 주기에 기억하는 에스프레소 버튼 값 눌림 → 상태 동작 중, 히터 꺼짐, 단계 분쇄, 꺼질 예정 아님 (`btn_power`=0, `btn_espresso`=1, `boiler_temp_dc`=929, `unit_at_home`=0, `grinder_on`=1, `pre(heater_on)`=0, `pre(phase_ms)`=6899, `pre(off_pending)`=0, `pre(power_seen)`=0, `pre(espresso_seen)`=1) | `machine_state`=3, `heater_on`=0, `phase`=Grind, `off_pending`=0 | 확인 필요 |
| brew-S18 | 에스프레소 버튼 눌림, 보일러 91.9℃, 압착 위치 스위치 0, 히터 꺼짐, 직전 주기에 상태 예열 중, 직전 주기에 모터 구동 0.1초, 직전 주기에 기억하는 에스프레소 버튼 값 안 눌림, 직전 주기에 고장 번호 없음 → 상태 꺼짐 (`btn_espresso`=1, `boiler_temp_dc`=919, `unit_at_press`=0, `heater_on`=0, `pre(machine_state)`=1, `pre(move_ms)`=100, `pre(espresso_seen)`=0, `pre(fault_code)`=0) | `machine_state`=0 | 확인 필요 |
| brew-S20 | 유닛 모터 압착 방향, 직전 주기에 단계 분쇄, 직전 주기에 단계 경과 6.9초, 직전 주기에 반대쪽으로 뺀 횟수 0번, 직전 주기에 이번 유닛 동작 시간 0초 → 상태 동작 중, 단계 압착 위치로 이동 (`unit_motor`=1, `pre(phase)`=Grind, `pre(phase_ms)`=6900, `pre(unit_tries)`=0, `pre(move_ms)`=0) | `machine_state`=3, `phase`=Press | 확인 필요 |
| brew-S21 | 보일러 0.2℃, 원위치 스위치 1, 압착 위치 스위치 1, 직전 주기에 단계 분쇄, 직전 주기에 단계 경과 6.9초 → 상태 꺼짐, 단계 만들지 않음 (`boiler_temp_dc`=2, `unit_at_home`=1, `unit_at_press`=1, `pre(phase)`=Grind, `pre(phase_ms)`=6900) | `machine_state`=0, `phase`=Idle | 확인 필요 |
| brew-S22 | 그라인더 켜짐, 직전 주기에 단계 분쇄, 직전 주기에 단계 경과 6.899초 → 상태 동작 중, 단계 분쇄 (`grinder_on`=1, `pre(phase)`=Grind, `pre(phase_ms)`=6899) | `machine_state`=3, `phase`=Grind | 확인 필요 |
| brew-S25 | 원위치 스위치 1, 압착 위치 스위치 1, 직전 주기에 단계 압력 빼기, 직전 주기에 단계 경과 1.9초 → 상태 꺼짐, 단계 만들지 않음 (`unit_at_home`=1, `unit_at_press`=1, `pre(phase)`=Rest, `pre(phase_ms)`=1900) | `machine_state`=0, `phase`=Idle | 확인 필요 |
| brew-S26 | 꺼질 예정, 직전 주기에 단계 압력 빼기, 직전 주기에 단계 경과 1.899초 → 상태 동작 중, 단계 압력 빼기 (`off_pending`=1, `pre(phase)`=Rest, `pre(phase_ms)`=1899) | `machine_state`=3, `phase`=Rest | 확인 필요 |
| brew-S27 | 전원 버튼 눌림, 보일러 92.0℃, 원위치 스위치 0, 압착 위치 스위치 0, 직전 주기에 히터 꺼짐, 직전 주기에 유닛 모터 정지, 직전 주기에 단계 원위치 복귀, 직전 주기에 단계 경과 59.901초, 직전 주기에 펌프가 멈춘 지 2초, 직전 주기에 꺼질 예정 아님, 직전 주기에 기억하는 전원 버튼 값 눌림 (물통, 물받이, 찌꺼기통 정상), 직전 주기에 반대쪽으로 뺀 횟수 0번, 직전 주기에 물이 안 흐른 시간 0초 → 상태 동작 중, 히터 꺼짐, 유닛 모터 원위치 방향, 단계 원위치 복귀, 단계 경과 60.001초, 꺼질 예정 아님 (`btn_power`=1, `boiler_temp_dc`=920, `unit_at_home`=0, `unit_at_press`=0, `pre(heater_on)`=0, `pre(unit_motor)`=0, `pre(phase)`=Return, `pre(phase_ms)`=59901, `pre(pump_off_ms)`=2000, `pre(off_pending)`=0, `pre(power_seen)`=1, `tank_present`=1, `tank_level_ml`=1000, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `pre(grounds_count)`=0, `pre(grounds_out_ms)`=0, `pre(unit_tries)`=0, `pre(dry_ms)`=0) | `machine_state`=3, `heater_on`=0, `unit_motor`=2, `phase`=Return, `phase_ms`=60001, `off_pending`=0 | 확인 필요 |
| brew-S28 | 전원 버튼 안 눌림, 보일러 92.0℃, 원위치 스위치 1, 압착 위치 스위치 0, 직전 주기에 단계 원위치 복귀, 직전 주기에 꺼질 예정 (남은 아메리카노 온수 없음), 직전 주기에 헹굼과 관계없음, 켠 뒤로 커피를 뽑지 않음 → 상태 꺼짐 (`btn_power`=0, `boiler_temp_dc`=920, `unit_at_home`=1, `unit_at_press`=0, `pre(phase)`=Return, `pre(off_pending)`=1, `pre(pour)`=NoPour, `pre(rinse)`=NoRinse, `pre(coffee_made)`=0) | `machine_state`=0 | 확인 필요 |
| brew-S29 | 전원 버튼 눌림, 보일러 92.0℃, 원위치 스위치 1, 압착 위치 스위치 0, 직전 주기에 단계 원위치 복귀, 직전 주기에 꺼질 예정 아님, 직전 주기에 기억하는 전원 버튼 값 안 눌림 (남은 아메리카노 온수 없음), 직전 주기에 헹굼과 관계없음, 켠 뒤로 커피를 뽑지 않음 → 상태 꺼짐 (`btn_power`=1, `boiler_temp_dc`=920, `unit_at_home`=1, `unit_at_press`=0, `pre(phase)`=Return, `pre(off_pending)`=0, `pre(power_seen)`=0, `pre(pour)`=NoPour, `pre(rinse)`=NoRinse, `pre(coffee_made)`=0) | `machine_state`=0 | 확인 필요 |
| brew-S30 | 전원 버튼 눌림, 보일러 88.0℃, 원위치 스위치 1, 히터 켜짐, 직전 주기에 단계 원위치 복귀, 직전 주기에 펌프가 멈춘 지 2초 (남은 아메리카노 온수 없음), 직전 주기에 헹굼과 관계없음, 켠 뒤로 커피를 뽑지 않음 → 상태 준비, 유닛 모터 정지, 단계 만들지 않음 (`btn_power`=1, `boiler_temp_dc`=880, `unit_at_home`=1, `heater_on`=1, `pre(phase)`=Return, `pre(pump_off_ms)`=2000, `pre(pour)`=NoPour, `pre(rinse)`=NoRinse, `pre(coffee_made)`=0) | `machine_state`=2, `unit_motor`=0, `phase`=Idle | 확인 필요 |
| brew-S32 | 전원 버튼 안 눌림, 보일러 109.9℃, 원위치 스위치 1, 압착 위치 스위치 1, 직전 주기에 단계 원위치 복귀, 직전 주기에 꺼질 예정 아님 → 상태 꺼짐 (`btn_power`=0, `boiler_temp_dc`=1099, `unit_at_home`=1, `unit_at_press`=1, `pre(phase)`=Return, `pre(off_pending)`=0) | `machine_state`=0 | 확인 필요 |
| brew-S33 | 전원 버튼 안 눌림, 보일러 87.9℃, 압착 위치 스위치 0, 단계 원위치 복귀, 직전 주기에 단계 원위치 복귀, 직전 주기에 꺼질 예정 아님 → 상태 동작 중 (`btn_power`=0, `boiler_temp_dc`=879, `unit_at_press`=0, `phase`=Return, `pre(phase)`=Return, `pre(off_pending)`=0) | `machine_state`=3 | 확인 필요 |
| brew-S34 | 전원 버튼 안 눌림, 보일러 87.9℃, 원위치 스위치 1, 압착 위치 스위치 0, 히터 꺼짐, 직전 주기에 단계 원위치 복귀, 직전 주기에 물이 안 흐른 시간 0초 → 상태 꺼짐 (`btn_power`=0, `boiler_temp_dc`=879, `unit_at_home`=1, `unit_at_press`=0, `heater_on`=0, `pre(phase)`=Return, `pre(dry_ms)`=0) | `machine_state`=0 | 확인 필요 |
| brew-S36 | 전원 버튼 눌림, 보일러 0.1℃, 원위치 스위치 1, 압착 위치 스위치 0, 직전 주기에 단계 원위치 복귀, 직전 주기에 꺼질 예정 아님, 직전 주기에 기억하는 전원 버튼 값 안 눌림 (남은 아메리카노 온수 없음), 직전 주기에 헹굼과 관계없음, 켠 뒤로 커피를 뽑지 않음 → 상태 꺼짐 (`btn_power`=1, `boiler_temp_dc`=1, `unit_at_home`=1, `unit_at_press`=0, `pre(phase)`=Return, `pre(off_pending)`=0, `pre(power_seen)`=0, `pre(pour)`=NoPour, `pre(rinse)`=NoRinse, `pre(coffee_made)`=0) | `machine_state`=0 | 확인 필요 |
| brew-S37 | 전원 버튼 눌림, 보일러 0.1℃, 원위치 스위치 1, 히터 켜짐, 직전 주기에 단계 원위치 복귀 (남은 아메리카노 온수 없음), 직전 주기에 헹굼과 관계없음, 켠 뒤로 커피를 뽑지 않음 → 상태 예열 중 (`btn_power`=1, `boiler_temp_dc`=1, `unit_at_home`=1, `heater_on`=1, `pre(phase)`=Return, `pre(pour)`=NoPour, `pre(rinse)`=NoRinse, `pre(coffee_made)`=0) | `machine_state`=1 | 확인 필요 |
| brew-S39 | 전원 버튼 안 눌림, 보일러 0.1℃, 원위치 스위치 1, 압착 위치 스위치 1, 직전 주기에 단계 원위치 복귀, 직전 주기에 꺼질 예정 아님 → 상태 꺼짐 (`btn_power`=0, `boiler_temp_dc`=1, `unit_at_home`=1, `unit_at_press`=1, `pre(phase)`=Return, `pre(off_pending)`=0) | `machine_state`=0 | 확인 필요 |
| brew-S40 | 전원 버튼 눌림, 보일러 93.0℃, 단계 원위치 복귀, 직전 주기에 히터 켜짐, 직전 주기에 단계 원위치 복귀, 직전 주기에 꺼질 예정 아님, 직전 주기에 기억하는 전원 버튼 값 안 눌림 → 상태 동작 중, 히터 꺼짐, 꺼질 예정 (`btn_power`=1, `boiler_temp_dc`=930, `phase`=Return, `pre(heater_on)`=1, `pre(phase)`=Return, `pre(off_pending)`=0, `pre(power_seen)`=0) | `machine_state`=3, `heater_on`=0, `off_pending`=1 | 확인 필요 |
| brew-S45 | 추출 밸브 열림, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 펌프 켜짐, 단계 추출 (`valve_brew`=1, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `pump_on`=1, `phase`=Brew | 확인 필요 |
| brew-S46 | 추출 밸브 열림, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 펌프 켜짐, 단계 추출 (`valve_brew`=1, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `pump_on`=1, `phase`=Brew | 확인 필요 |
| brew-S47 | 단계 추출 (물통, 물받이, 찌꺼기통 정상) → 펌프 켜짐, 추출 밸브 열림 (`phase`=Brew, `tank_present`=1, `tank_level_ml`=1000, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `pre(grounds_count)`=0, `pre(grounds_out_ms)`=0) | `pump_on`=1, `valve_brew`=1 | 확인 필요 |
| brew-S48 | 직전 100ms 유량 1.0mL, 압착 위치 스위치 1, 상태 동작 중, 직전 주기에 단계 압착 위치로 이동 (물통, 물받이, 찌꺼기통 정상) → 단계 추출, 내린 물 0.0mL (`flow_dml`=10, `unit_at_press`=1, `machine_state`=3, `pre(phase)`=Press, `tank_present`=1, `tank_level_ml`=1000, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `pre(grounds_count)`=0, `pre(grounds_out_ms)`=0) | `phase`=Brew, `water_dml`=0 | 확인 필요 |
| brew-S9 | 펌프 꺼짐, 직전 주기에 추출이 멈춘 지 1.9초 → 추출 밸브 닫힘, 추출이 멈춘 지 2초 (`pump_on`=0, `pre(pump_off_ms)`=1900) | `valve_brew`=0, `pump_off_ms`=2000 | 확인 필요 |
| brew-S10 | 직전 주기에 커피 단계 압력 빼기, 직전 주기에 추출이 멈춘 지 1.901초 → 추출 밸브 닫힘, 추출이 멈춘 지 2초 (`pre(phase)`=Rest, `pre(pump_off_ms)`=1901) | `valve_brew`=0, `pump_off_ms`=2000 | 확인 필요 |
| brew-S55 | 온수 밸브 열림, 식히는 물 안 흘림 (남은 아메리카노 온수 없음) → 상태 동작 중, 온수/스팀 상태 온수 나오는 중, 커피 단계 만들지 않음 (`valve_hot_water`=1, `flush_on`=0, `pre(pour)`=NoPour) | `machine_state`=3, `service_state`=1, `phase`=Idle | 확인 필요 |
| brew-S57 | 식히는 물 흘림 → 펌프 켜짐, 온수 밸브 열림, 커피 단계 만들지 않음 (`flush_on`=1) | `pump_on`=1, `valve_hot_water`=1, `phase`=Idle | 확인 필요 |
| brew-S58 | 식히는 물 흘림 → 펌프 켜짐, 온수 밸브 열림, 커피 단계 만들지 않음 (`flush_on`=1) | `pump_on`=1, `valve_hot_water`=1, `phase`=Idle | 확인 필요 |
| brew-S59 | 전원 버튼 안 눌림, 에스프레소 버튼 눌림, 보일러 92.9℃, 압착 위치 스위치 0, 직전 주기에 상태 준비, 직전 주기에 모터 구동 시간 0.1초, 직전 주기에 기억하는 에스프레소 버튼 값 안 눌림, 직전 주기에 온수/스팀 상태가 된 지 299.9초 (물통, 물받이, 찌꺼기통 정상), 직전 주기에 고장 번호 없음, 직전 주기에 건너뛴 켤 때 헹굼이 남음 아님 → 상태 동작 중, 온수/스팀 상태 없음 (`btn_power`=0, `btn_espresso`=1, `boiler_temp_dc`=929, `unit_at_press`=0, `pre(machine_state)`=2, `pre(move_ms)`=100, `pre(espresso_seen)`=0, `pre(service_ms)`=299900, `tank_present`=1, `tank_level_ml`=1000, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `pre(grounds_count)`=0, `pre(grounds_out_ms)`=0, `pre(fault_code)`=0, `pre(rinse_owed)`=0) | `machine_state`=3, `service_state`=0 | 확인 필요 |
| brew-S60 | 전원 버튼 안 눌림, 보일러 92.9℃, 원위치 스위치 1, 압착 위치 스위치 0, 직전 주기에 커피 단계 원위치로 복귀, 직전 주기에 잔이 끝나면 꺼질 예정 아님, 직전 주기에 온수/스팀 상태가 된 지 299.9초 (남은 아메리카노 온수 없음) → 상태 준비 (`btn_power`=0, `boiler_temp_dc`=929, `unit_at_home`=1, `unit_at_press`=0, `pre(phase)`=Return, `pre(off_pending)`=0, `pre(service_ms)`=299900, `pre(pour)`=NoPour) | `machine_state`=2 | 확인 필요 |
| brew-S61 | 전원 버튼 안 눌림, 보일러 87.9℃, 원위치 스위치 1, 압착 위치 스위치 0, 직전 주기에 커피 단계 원위치로 복귀, 직전 주기에 잔이 끝나면 꺼질 예정 아님, 직전 주기에 온수/스팀 상태가 된 지 299.9초 (남은 아메리카노 온수 없음) → 상태 예열 중 (`btn_power`=0, `boiler_temp_dc`=879, `unit_at_home`=1, `unit_at_press`=0, `pre(phase)`=Return, `pre(off_pending)`=0, `pre(service_ms)`=299900, `pre(pour)`=NoPour) | `machine_state`=1 | 확인 필요 |
| brew-S62 | 히터 켜짐, 커피 단계 압착 위치로 이동, 직전 주기에 온수/스팀 상태가 된 지 299.9초 → 상태 동작 중 (`heater_on`=1, `phase`=Press, `pre(service_ms)`=299900) | `machine_state`=3 | 확인 필요 |
| brew-S51 | 에스프레소 버튼 눌림, 보일러 87.9℃, 온수 버튼 눌림, 스팀 버튼 안 눌림, 물통 끼워짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참 아님, 찌꺼기통 끼워짐, 히터 켜짐, 직전 주기에 상태 준비, 직전 주기에 기억하는 에스프레소 버튼 값 눌림, 직전 주기에 기억하는 온수 버튼 값 눌림, 직전 주기에 찌꺼기통이 빠져 있던 시간 5초, 직전 주기에 이번 잔에서 분쇄함 아님, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 상태 예열 중, 온수/스팀 상태 없음, 단계 만들지 않음, 쌓인 잔 수 0 (`btn_espresso`=1, `boiler_temp_dc`=879, `btn_hot_water`=1, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `heater_on`=1, `pre(machine_state)`=2, `pre(espresso_seen)`=1, `pre(hot_water_seen)`=1, `pre(grounds_out_ms)`=5000, `pre(cup_ground)`=0, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `machine_state`=1, `service_state`=0, `phase`=Idle, `grounds_count`=0 | 확인 필요 |
| brew-S63 | 에스프레소 버튼 눌림, 보일러 87.9℃, 온수 버튼 눌림, 스팀 버튼 안 눌림, 물통 빠짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참 아님, 찌꺼기통 끼워짐, 히터 켜짐, 직전 주기에 상태 준비, 직전 주기에 기억하는 에스프레소 버튼 값 안 눌림, 직전 주기에 기억하는 온수 버튼 값 안 눌림, 직전 주기에 쌓인 잔 수 5, 직전 주기에 찌꺼기통이 빠져 있던 시간 4.999초, 직전 주기에 이번 잔에서 분쇄함 아님, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 상태 예열 중, 온수/스팀 상태 없음, 물 보충 표시 켜짐, 단계 만들지 않음, 쌓인 잔 수 5 (`btn_espresso`=1, `boiler_temp_dc`=879, `btn_hot_water`=1, `btn_steam`=0, `tank_present`=0, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `heater_on`=1, `pre(machine_state)`=2, `pre(espresso_seen)`=0, `pre(hot_water_seen)`=0, `pre(grounds_count)`=5, `pre(grounds_out_ms)`=4999, `pre(cup_ground)`=0, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `machine_state`=1, `service_state`=0, `need_water`=1, `phase`=Idle, `grounds_count`=5 | 확인 필요 |
| brew-S64 | 에스프레소 버튼 눌림, 보일러 87.9℃, 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 물통 끼워짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참 아님, 찌꺼기통 끼워짐, 유닛 모터 원위치 방향, 쌓인 잔 수 9, 직전 주기에 상태 준비, 직전 주기에 기억하는 에스프레소 버튼 값 안 눌림, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음, 직전 주기에 건너뛴 켤 때 헹굼이 남음 아님 → 상태 동작 중, 온수/스팀 상태 없음, 단계 원위치 대기 (`btn_espresso`=1, `boiler_temp_dc`=879, `btn_hot_water`=0, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `unit_motor`=2, `grounds_count`=9, `pre(machine_state)`=2, `pre(espresso_seen)`=0, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0, `pre(rinse_owed)`=0) | `machine_state`=3, `service_state`=0, `phase`=WaitHome | 확인 필요 |
| brew-S65 | 에스프레소 버튼 눌림, 보일러 87.9℃, 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 물통 끼워짐, 남은 물 99mL, 물받이 끼워짐, 물받이 가득 참 아님, 찌꺼기통 끼워짐, 히터 켜짐, 직전 주기에 상태 준비, 직전 주기에 기억하는 에스프레소 버튼 값 안 눌림, 직전 주기에 기억하는 온수 버튼 값 안 눌림, 직전 주기에 쌓인 잔 수 5, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 상태 예열 중, 온수/스팀 상태 없음, 물 보충 표시 켜짐, 단계 만들지 않음 (`btn_espresso`=1, `boiler_temp_dc`=879, `btn_hot_water`=0, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=99, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `heater_on`=1, `pre(machine_state)`=2, `pre(espresso_seen)`=0, `pre(hot_water_seen)`=0, `pre(grounds_count)`=5, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `machine_state`=1, `service_state`=0, `need_water`=1, `phase`=Idle | 확인 필요 |
| brew-S66 | 에스프레소 버튼 눌림, 보일러 87.9℃, 온수 버튼 눌림, 스팀 버튼 안 눌림, 물통 끼워짐, 남은 물 100mL, 물받이 빠짐, 물받이 가득 참 아님, 찌꺼기통 끼워짐, 히터 켜짐, 직전 주기에 상태 준비, 직전 주기에 찌꺼기통 비우기 표시 꺼짐, 직전 주기에 기억하는 에스프레소 버튼 값 안 눌림, 직전 주기에 기억하는 온수 버튼 값 눌림, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 상태 예열 중, 온수/스팀 상태 없음, 물받이 표시 켜짐, 단계 만들지 않음 (`btn_espresso`=1, `boiler_temp_dc`=879, `btn_hot_water`=1, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=0, `tray_full`=0, `grounds_present`=1, `heater_on`=1, `pre(machine_state)`=2, `pre(need_grounds)`=0, `pre(espresso_seen)`=0, `pre(hot_water_seen)`=1, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `machine_state`=1, `service_state`=0, `need_tray`=1, `phase`=Idle | 확인 필요 |
| brew-S67 | 에스프레소 버튼 눌림, 보일러 87.9℃, 온수 버튼 눌림, 스팀 버튼 안 눌림, 물통 끼워짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참 맞음, 찌꺼기통 끼워짐, 히터 켜짐, 직전 주기에 상태 준비, 직전 주기에 찌꺼기통 비우기 표시 꺼짐, 직전 주기에 기억하는 에스프레소 버튼 값 안 눌림, 직전 주기에 기억하는 온수 버튼 값 안 눌림, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 상태 예열 중, 온수/스팀 상태 없음, 물받이 표시 켜짐, 단계 만들지 않음 (`btn_espresso`=1, `boiler_temp_dc`=879, `btn_hot_water`=1, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=1, `grounds_present`=1, `heater_on`=1, `pre(machine_state)`=2, `pre(need_grounds)`=0, `pre(espresso_seen)`=0, `pre(hot_water_seen)`=0, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `machine_state`=1, `service_state`=0, `need_tray`=1, `phase`=Idle | 확인 필요 |
| brew-S68 | 에스프레소 버튼 눌림, 보일러 87.9℃, 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 물통 끼워짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참 아님, 찌꺼기통 빠짐, 히터 켜짐, 직전 주기에 상태 준비, 직전 주기에 찌꺼기통 비우기 표시 꺼짐, 직전 주기에 기억하는 에스프레소 버튼 값 안 눌림, 직전 주기에 찌꺼기통이 빠져 있던 시간 4.9초, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 상태 예열 중, 온수/스팀 상태 없음, 단계 만들지 않음, 찌꺼기통이 빠져 있던 시간 5초 (`btn_espresso`=1, `boiler_temp_dc`=879, `btn_hot_water`=0, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `grounds_present`=0, `heater_on`=1, `pre(machine_state)`=2, `pre(need_grounds)`=0, `pre(espresso_seen)`=0, `pre(grounds_out_ms)`=4900, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `machine_state`=1, `service_state`=0, `phase`=Idle, `grounds_out_ms`=5000 | 확인 필요 |
| brew-S70 | 에스프레소 버튼 눌림, 보일러 87.9℃, 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 찌꺼기통 끼워짐, 히터 켜짐, 그라인더 정지, 물 보충 표시 꺼짐, 물받이 표시 꺼짐, 직전 주기에 상태 준비, 직전 주기에 기억하는 에스프레소 버튼 값 안 눌림, 직전 주기에 쌓인 잔 수 10, 직전 주기에 찌꺼기통이 빠져 있던 시간 5초 (유닛에 남은 원두 없음), 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음, 직전 주기에 고장 번호 없음, 직전 주기에 반대쪽으로 뺀 횟수 0번, 직전 주기에 건너뛴 켤 때 헹굼이 남음 아님 → 상태 동작 중, 온수/스팀 상태 없음, 단계 원위치 대기 (`btn_espresso`=1, `boiler_temp_dc`=879, `btn_hot_water`=0, `btn_steam`=0, `grounds_present`=1, `heater_on`=1, `grinder_on`=0, `need_water`=0, `need_tray`=0, `pre(machine_state)`=2, `pre(espresso_seen)`=0, `pre(grounds_count)`=10, `pre(grounds_out_ms)`=5000, `pre(bean_ms)`=0, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0, `pre(fault_code)`=0, `pre(unit_tries)`=0, `pre(rinse_owed)`=0) | `machine_state`=3, `service_state`=0, `phase`=WaitHome | 확인 필요 |
| brew-S71 | 에스프레소 버튼 눌림, 보일러 87.9℃, 원위치 스위치 0, 온수 버튼 눌림, 물통 끼워짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참 아님, 찌꺼기통 끼워짐, 단계 만들지 않음, 직전 주기에 상태 준비, 직전 주기에 유닛 모터 정지, 직전 주기에 찌꺼기통 비우기 표시 꺼짐, 직전 주기에 기억하는 에스프레소 버튼 값 안 눌림, 직전 주기에 기억하는 온수 버튼 값 안 눌림, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음, 직전 주기에 고장 번호 없음, 직전 주기에 건너뛴 켤 때 헹굼이 남음 아님 → 상태 꺼짐, 온수/스팀 상태 없음 (`btn_espresso`=1, `boiler_temp_dc`=879, `unit_at_home`=0, `btn_hot_water`=1, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `phase`=Idle, `pre(machine_state)`=2, `pre(unit_motor)`=0, `pre(need_grounds)`=0, `pre(espresso_seen)`=0, `pre(hot_water_seen)`=0, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0, `pre(fault_code)`=0, `pre(rinse_owed)`=0) | `machine_state`=0, `service_state`=0 | 확인 필요 |
| brew-S74 | 전원 버튼 안 눌림, 에스프레소 버튼 눌림, 보일러 87.9℃, 원위치 스위치 1, 압착 위치 스위치 1, 물통 끼워짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참 아님, 찌꺼기통 끼워짐, 직전 주기에 상태 준비, 직전 주기에 찌꺼기통 비우기 표시 꺼짐, 직전 주기에 기억하는 에스프레소 버튼 값 안 눌림 → 상태 꺼짐, 온수/스팀 상태 없음 (`btn_power`=0, `btn_espresso`=1, `boiler_temp_dc`=879, `unit_at_home`=1, `unit_at_press`=1, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `pre(machine_state)`=2, `pre(need_grounds)`=0, `pre(espresso_seen)`=0) | `machine_state`=0, `service_state`=0 | 확인 필요 |
| brew-S76 | 원위치 스위치 1, 물통 빠짐, 잔이 끝나면 꺼질 예정 맞음, 직전 주기에 단계 원위치 대기 → 상태 동작 중, 단계 원위치 복귀 (`unit_at_home`=1, `tank_present`=0, `off_pending`=1, `pre(phase)`=WaitHome) | `machine_state`=3, `phase`=Return | 확인 필요 |
| brew-S77 | 물통 끼워짐, 남은 물 99mL, 물 보충 표시 꺼짐, 직전 주기에 단계 분쇄, 직전 주기에 단계 경과 7초 → 상태 꺼짐, 단계 만들지 않음 (`tank_present`=1, `tank_level_ml`=99, `need_water`=0, `pre(phase)`=Grind, `pre(phase_ms)`=7000) | `machine_state`=0, `phase`=Idle | 확인 필요 |
| brew-S81 | 원위치 스위치 1, 물통 끼워짐, 물받이 빠짐, 찌꺼기통 끼워짐, 상태 동작 중, 직전 주기에 단계 원위치 대기 → 그라인더 정지, 단계 분쇄 (`unit_at_home`=1, `tank_present`=1, `tray_present`=0, `grounds_present`=1, `machine_state`=3, `pre(phase)`=WaitHome) | `grinder_on`=0, `phase`=Grind | 확인 필요 |
| brew-S82 | 원위치 스위치 1, 물통 끼워짐, 물받이 끼워짐, 찌꺼기통 빠짐, 상태 동작 중, 직전 주기에 단계 원위치 대기, 직전 주기에 찌꺼기통이 빠져 있던 시간 4.901초 → 그라인더 정지, 단계 분쇄, 찌꺼기통이 빠져 있던 시간 5초 (`unit_at_home`=1, `tank_present`=1, `tray_present`=1, `grounds_present`=0, `machine_state`=3, `pre(phase)`=WaitHome, `pre(grounds_out_ms)`=4901) | `grinder_on`=0, `phase`=Grind, `grounds_out_ms`=5000 | 확인 필요 |
| brew-S83 | 압착 위치 스위치 0, 물통 끼워짐, 물받이 빠짐, 찌꺼기통 끼워짐, 상태 동작 중, 직전 주기에 단계 압착 위치로 이동 → 유닛 모터 정지, 단계 압착 위치로 이동 (`unit_at_press`=0, `tank_present`=1, `tray_present`=0, `grounds_present`=1, `machine_state`=3, `pre(phase)`=Press) | `unit_motor`=0, `phase`=Press | 확인 필요 |
| brew-S84 | 압착 위치 스위치 0, 물통 끼워짐, 물받이 끼워짐, 찌꺼기통 빠짐, 상태 동작 중, 직전 주기에 단계 압착 위치로 이동, 직전 주기에 쌓인 잔 수 5, 직전 주기에 찌꺼기통이 빠져 있던 시간 5초 → 유닛 모터 정지, 단계 압착 위치로 이동, 쌓인 잔 수 5 (`unit_at_press`=0, `tank_present`=1, `tray_present`=1, `grounds_present`=0, `machine_state`=3, `pre(phase)`=Press, `pre(grounds_count)`=5, `pre(grounds_out_ms)`=5000) | `unit_motor`=0, `phase`=Press, `grounds_count`=5 | 확인 필요 |
| brew-S86 | 물받이 끼워짐, 찌꺼기통 빠짐, 단계 경과 60초, 직전 주기에 단계 원위치 대기, 직전 주기에 추출이 멈춘 지 2초 → 상태 동작 중, 유닛 모터 정지, 온수/스팀 상태 없음, 단계 원위치 대기 (`tray_present`=1, `grounds_present`=0, `phase_ms`=60000, `pre(phase)`=WaitHome, `pre(pump_off_ms)`=2000) | `machine_state`=3, `unit_motor`=0, `service_state`=0, `phase`=WaitHome | 확인 필요 |
| brew-S87 | 압착 위치 스위치 1, 물통 끼워짐, 물받이 빠짐, 찌꺼기통 끼워짐, 상태 동작 중, 직전 주기에 단계 압착 위치로 이동 → 추출 밸브 닫힘, 단계 추출 (`unit_at_press`=1, `tank_present`=1, `tray_present`=0, `grounds_present`=1, `machine_state`=3, `pre(phase)`=Press) | `valve_brew`=0, `phase`=Brew | 확인 필요 |
| brew-S88 | 이번 주기 유량 1.0mL, 물통 끼워짐, 물받이 빠짐, 상태 동작 중, 직전 주기에 추출 밸브 열림, 직전 주기에 단계 경과 0.099초, 직전 주기에 내린 물 20.0mL → 단계 추출, 내린 물 21.0mL (`flow_dml`=10, `tank_present`=1, `tray_present`=0, `machine_state`=3, `pre(valve_brew)`=1, `pre(phase_ms)`=99, `pre(water_dml)`=200) | `phase`=Brew, `water_dml`=210 | 확인 필요 |
| brew-S90 | 압착 위치 스위치 1, 물통 끼워짐, 상태 동작 중, 직전 주기에 단계 압착 위치로 이동, 직전 주기에 내린 물 21.0mL → 단계 추출, 내린 물 0.0mL (`unit_at_press`=1, `tank_present`=1, `machine_state`=3, `pre(phase)`=Press, `pre(water_dml)`=210) | `phase`=Brew, `water_dml`=0 | 확인 필요 |
| brew-S91 | 보일러 87.9℃, 이번 주기 유량 1.0mL, 압착 위치 스위치 0, 물통 끼워짐, 물받이 빠짐, 직전 주기에 추출 밸브 열림, 직전 주기에 단계 경과 0.1초, 직전 주기에 내린 물 39.0mL (1잔), 직전 주기에 헹굼과 관계없음 → 상태 동작 중, 단계 압력 빼기 (`boiler_temp_dc`=879, `flow_dml`=10, `unit_at_press`=0, `tank_present`=1, `tray_present`=0, `pre(valve_brew)`=1, `pre(phase_ms)`=100, `pre(water_dml)`=390, `pre(two_cup)`=0, `pre(rinse)`=NoRinse) | `machine_state`=3, `phase`=Rest | 확인 필요 |
| brew-S92 | 물통 끼워짐, 물받이 끼워짐, 찌꺼기통 끼워짐, 추출 밸브 닫힘, 잔이 끝나면 꺼질 예정 맞음, 직전 주기에 추출 밸브 닫힘, 직전 주기에 단계 추출, 직전 주기에 단계 경과 0.1초 → 상태 동작 중, 단계 압력 빼기 (`tank_present`=1, `tray_present`=1, `grounds_present`=1, `valve_brew`=0, `off_pending`=1, `pre(valve_brew)`=0, `pre(phase)`=Brew, `pre(phase_ms)`=100) | `machine_state`=3, `phase`=Rest | 확인 필요 |
| brew-S1001 | 에스프레소 버튼 눌림, 보일러 93.0℃, 원위치 스위치 0, 물통 끼워짐, 남은 물 100mL, 아메리카노 버튼 안 눌림, 물받이 표시 꺼짐, 아메리카노 온수 없음, 찌꺼기통이 빠져 있던 시간 0초, 직전에 유닛 모터 정지, 직전에 꺼질 예정, 직전에 기억하는 에스프레소 버튼 값 안 눌림, 직전에 아메리카노 온수 내보내는 중, 직전 주기에 물이 안 흐른 시간 0초 → 기기 동작 중, 온수/스팀 상태 없음, 만드는 음료 아메리카노, 단계 원위치로 복귀 (`btn_espresso`=1, `boiler_temp_dc`=930, `unit_at_home`=0, `tank_present`=1, `tank_level_ml`=100, `btn_americano`=0, `need_tray`=0, `pour`=NoPour, `grounds_out_ms`=0, `pre(unit_motor)`=0, `pre(off_pending)`=1, `pre(espresso_seen)`=0, `pre(pour)`=Pour, `pre(dry_ms)`=0) | `machine_state`=3, `service_state`=0, `drink_type`=2, `phase`=Return | 확인 필요 |
| brew-S1002 | 에스프레소 버튼 안 눌림, 보일러 93.0℃, 원위치 스위치 1, 압착 위치 스위치 0, 물통 끼워짐, 남은 물 99mL, 아메리카노 버튼 안 눌림, 물 보충 표시 꺼짐, 직전에 단계 원위치로 복귀, 직전에 기억하는 에스프레소 버튼 값 안 눌림, 직전에 기억하는 아메리카노 버튼 값 안 눌림, 직전에 아메리카노 온수 없음 → 기기 꺼짐, 단계 만들지 않음 (`btn_espresso`=0, `boiler_temp_dc`=930, `unit_at_home`=1, `unit_at_press`=0, `tank_present`=1, `tank_level_ml`=99, `btn_americano`=0, `need_water`=0, `pre(phase)`=Return, `pre(espresso_seen)`=0, `pre(americano_seen)`=0, `pre(pour)`=NoPour) | `machine_state`=0, `phase`=Idle | 확인 필요 |
| brew-S1004 | 에스프레소 버튼 안 눌림, 보일러 109.9℃, 이번 주기 유량 1.0mL, 원위치 스위치 1, 압착 위치 스위치 0, 물통 끼워짐, 남은 물 99mL, 아메리카노 버튼 눌림, 물 보충 표시 꺼짐, 직전에 온수 밸브 열림, 직전에 온수/스팀 상태 없음, 직전에 기억하는 아메리카노 버튼 값 안 눌림, 직전에 더한 온수 119.0mL, 직전에 온수를 더한 시간 0.1초 → 기기 꺼짐, 단계 만들지 않음 (`btn_espresso`=0, `boiler_temp_dc`=1099, `flow_dml`=10, `unit_at_home`=1, `unit_at_press`=0, `tank_present`=1, `tank_level_ml`=99, `btn_americano`=1, `need_water`=0, `pre(valve_hot_water)`=1, `pre(service_state)`=0, `pre(americano_seen)`=0, `pre(pour_dml)`=1190, `pre(pour_ms)`=100) | `machine_state`=0, `phase`=Idle | 확인 필요 |
| brew-S1006 | 보일러 109.9℃, 이번 주기 유량 1.0mL, 원위치 스위치 1, 압착 위치 스위치 0, 물통 끼워짐, 단계 만들지 않음, 직전에 온수 밸브 열림, 직전에 온수/스팀 상태 없음, 직전에 꺼질 예정, 직전에 더한 온수 10.0mL, 직전에 온수를 더한 시간 119.9초, 직전 주기에 헹굼과 관계없음, 켠 뒤로 커피를 뽑지 않음 → 기기 꺼짐, 아메리카노 온수 없음, 더한 온수 0.0mL (`boiler_temp_dc`=1099, `flow_dml`=10, `unit_at_home`=1, `unit_at_press`=0, `tank_present`=1, `phase`=Idle, `pre(valve_hot_water)`=1, `pre(service_state)`=0, `pre(off_pending)`=1, `pre(pour_dml)`=100, `pre(pour_ms)`=119900, `pre(rinse)`=NoRinse, `pre(coffee_made)`=0) | `machine_state`=0, `pour`=NoPour, `pour_dml`=0 | 확인 필요 |
| brew-S1009 | 에스프레소 버튼 눌림, 보일러 109.9℃, 물통 끼워짐, 남은 물 100mL, 유닛 모터 원위치 방향, 물받이 표시 꺼짐, 찌꺼기통이 빠져 있던 시간 0초, 직전에 기기 예열 중, 직전에 기억하는 에스프레소 버튼 값 안 눌림, 직전에 물 모자람 표시 남은 시간 0초, 직전에 쌓인 잔 수 5, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음, 직전 주기에 취소한 커피의 유닛 복귀를 기다림 아님, 확인 버튼 안 눌림, 직전 주기에 건너뛴 켤 때 헹굼이 남음 아님 → 기기 준비, 온수/스팀 상태 없음, 물 보충 표시 꺼짐, 만드는 음료 없음, 물 모자람 표시 남은 시간 0초 (`btn_espresso`=1, `boiler_temp_dc`=1099, `tank_present`=1, `tank_level_ml`=100, `unit_motor`=2, `need_tray`=0, `grounds_out_ms`=0, `pre(machine_state)`=1, `pre(espresso_seen)`=0, `pre(notice_ms)`=0, `pre(grounds_count)`=5, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0, `pre(return_wait)`=0, `btn_ack`=0, `pre(rinse_owed)`=0) | `machine_state`=2, `service_state`=0, `need_water`=0, `drink_type`=0, `notice_ms`=0 | 확인 필요 |
| brew-S1011 | 아메리카노 온수 추출 끝나기를 기다림, 직전에 만드는 음료 에스프레소, 직전에 기억하는 에스프레소 버튼 값 안 눌림 → 기기 동작 중, 온수/스팀 상태 없음, 만드는 음료 아메리카노 (`pour`=Wait, `pre(drink_type)`=1, `pre(espresso_seen)`=0) | `machine_state`=3, `service_state`=0, `drink_type`=2 | 확인 필요 |
| brew-S1012 | 에스프레소 버튼 눌림, 아메리카노 온수 추출 끝나기를 기다림, 직전에 단계 만들지 않음 → 기기 동작 중, 온수/스팀 상태 없음, 만드는 음료 아메리카노 (`btn_espresso`=1, `pour`=Wait, `pre(phase)`=Idle) | `machine_state`=3, `service_state`=0, `drink_type`=2 | 확인 필요 |
| brew-S1013 | 물통 빠짐, 남은 물 100mL, 꺼질 예정, 직전에 만드는 음료 에스프레소, 직전에 단계 압력 빼기, 직전에 물 모자람 표시 남은 시간 0초 → 기기 동작 중, 온수/스팀 상태 없음, 물 보충 표시 켜짐, 만드는 음료 에스프레소, 물 모자람 표시 남은 시간 0초 (`tank_present`=0, `tank_level_ml`=100, `off_pending`=1, `pre(drink_type)`=1, `pre(phase)`=Rest, `pre(notice_ms)`=0) | `machine_state`=3, `service_state`=0, `need_water`=1, `drink_type`=1, `notice_ms`=0 | 확인 필요 |
| brew-S1014 | 보일러 95.1℃, 원위치 스위치 1, 물 모자람 표시 남은 시간 0.001초, 직전에 만드는 음료 에스프레소, 직전에 단계 원위치로 복귀, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 기기 준비, 온수/스팀 상태 없음, 만드는 음료 없음 (`boiler_temp_dc`=951, `unit_at_home`=1, `notice_ms`=1, `pre(drink_type)`=1, `pre(phase)`=Return, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `machine_state`=2, `service_state`=0, `drink_type`=0 | 확인 필요 |
| brew-S1015 | 온수 밸브 열림, 식히는 물 안 흘림, 직전에 기기 동작 중, 직전에 만드는 음료 에스프레소 → 기기 동작 중, 온수/스팀 상태 온수 나오는 중, 만드는 음료 없음 (`valve_hot_water`=1, `flush_on`=0, `pre(machine_state)`=3, `pre(drink_type)`=1) | `machine_state`=3, `service_state`=1, `drink_type`=0 | 확인 필요 |
| brew-S1016 | 물통 빠짐, 꺼질 예정, 직전에 만드는 음료 에스프레소, 직전에 단계 원위치 대기 → 기기 동작 중, 온수/스팀 상태 없음, 만드는 음료 없음 (`tank_present`=0, `off_pending`=1, `pre(drink_type)`=1, `pre(phase)`=WaitHome) | `machine_state`=3, `service_state`=0, `drink_type`=0 | 확인 필요 |
| brew-S1017 | 물통 빠짐, 꺼질 예정, 직전에 만드는 음료 에스프레소, 직전에 단계 분쇄 → 기기 동작 중, 온수/스팀 상태 없음, 만드는 음료 없음 (`tank_present`=0, `off_pending`=1, `pre(drink_type)`=1, `pre(phase)`=Grind) | `machine_state`=3, `service_state`=0, `drink_type`=0 | 확인 필요 |
| brew-S1018 | 물통 빠짐, 꺼질 예정, 직전에 만드는 음료 에스프레소, 직전에 단계 압착 위치로 이동 → 기기 동작 중, 온수/스팀 상태 없음, 만드는 음료 없음 (`tank_present`=0, `off_pending`=1, `pre(drink_type)`=1, `pre(phase)`=Press) | `machine_state`=3, `service_state`=0, `drink_type`=0 | 확인 필요 |
| brew-S1019 | 물통 빠짐, 꺼질 예정, 직전에 만드는 음료 에스프레소, 직전에 단계 추출 → 기기 동작 중, 온수/스팀 상태 없음, 만드는 음료 없음 (`tank_present`=0, `off_pending`=1, `pre(drink_type)`=1, `pre(phase)`=Brew) | `machine_state`=3, `service_state`=0, `drink_type`=0 | 확인 필요 |
| brew-S1020 | 물통 빠짐, 꺼질 예정, 직전에 단계 압력 빼기, 직전에 아메리카노 온수 추출 끝나기를 기다림 → 기기 동작 중, 온수/스팀 상태 없음, 만드는 음료 없음 (`tank_present`=0, `off_pending`=1, `pre(phase)`=Rest, `pre(pour)`=Wait) | `machine_state`=3, `service_state`=0, `drink_type`=0 | 확인 필요 |
| brew-S1021 | 이번 주기 유량 1.0mL, 펌프 켜짐, 직전에 온수 밸브 닫힘, 직전에 아메리카노 온수 내보내는 중, 직전에 더한 온수 10.0mL → 아메리카노 온수 내보내는 중, 더한 온수 10.0mL (`flow_dml`=10, `pump_on`=1, `pre(valve_hot_water)`=0, `pre(pour)`=Pour, `pre(pour_dml)`=100) | `pour`=Pour, `pour_dml`=100 | 확인 필요 |
| brew-S1022 | 압착 위치 스위치 0, 펌프 켜짐, 직전에 아메리카노 온수 추출 끝나기를 기다림, 직전에 더한 온수 10.0mL → 아메리카노 온수 내보내는 중, 더한 온수 0.0mL (`unit_at_press`=0, `pump_on`=1, `pre(pour)`=Wait, `pre(pour_dml)`=100) | `pour`=Pour, `pour_dml`=0 | 확인 필요 |
| brew-S1023 | 이번 주기 유량 0.1mL, 온수 밸브 열림, 온수/스팀 상태 없음, 직전에 온수 밸브 열림, 직전에 더한 온수 9.9mL → 아메리카노 온수 내보내는 중, 더한 온수 10.0mL (`flow_dml`=1, `valve_hot_water`=1, `service_state`=0, `pre(valve_hot_water)`=1, `pre(pour_dml)`=99) | `pour`=Pour, `pour_dml`=100 | 확인 필요 |
| brew-S1025 | 전원 버튼 안 눌림, 보일러 93.0℃, 원위치 스위치 0, 압착 위치 스위치 0, 물통 빠짐, 직전에 온수 밸브 열림, 직전에 온수/스팀 상태 없음, 직전에 모터 구동 0.1초, 직전에 꺼질 예정 아님, 직전 주기에 물이 안 흐른 시간 0초 → 기기 동작 중, 아메리카노 온수 없음, 온수를 더한 시간 0초 (`btn_power`=0, `boiler_temp_dc`=930, `unit_at_home`=0, `unit_at_press`=0, `tank_present`=0, `pre(valve_hot_water)`=1, `pre(service_state)`=0, `pre(move_ms)`=100, `pre(off_pending)`=0, `pre(dry_ms)`=0) | `machine_state`=3, `pour`=NoPour, `pour_ms`=0 | 확인 필요 |
| brew-S1028 | 온수 밸브 열림, 직전에 아메리카노 온수 추출 끝나기를 기다림, 직전에 온수를 더한 시간 0.1초 → 아메리카노 온수 내보내는 중, 온수를 더한 시간 0초 (`valve_hot_water`=1, `pre(pour)`=Wait, `pre(pour_ms)`=100) | `pour`=Pour, `pour_ms`=0 | 확인 필요 |
| brew-S1029 | 원위치 스위치 1, 압착 위치 스위치 1, 물통 끼워짐, 직전에 그라인더 회전, 직전에 단계 경과 9.999초 → 기기 꺼짐, 단계 만들지 않음 (`unit_at_home`=1, `unit_at_press`=1, `tank_present`=1, `pre(grinder_on)`=1, `pre(phase_ms)`=9999) | `machine_state`=0, `phase`=Idle | 확인 필요 |
| brew-S1030 | 전원 버튼 안 눌림, 보일러 109.9℃, 압착 위치 스위치 0, 스팀 버튼 안 눌림, 물통 빠짐, 직전에 그라인더 회전, 직전에 단계 경과 9.999초 (직전에 원위치 대기) → 기기 동작 중, 단계 원위치로 복귀 (`btn_power`=0, `boiler_temp_dc`=1099, `unit_at_press`=0, `btn_steam`=0, `tank_present`=0, `pre(grinder_on)`=1, `pre(phase_ms)`=9999, `pre(phase)`=WaitHome) | `machine_state`=3, `phase`=Return | 확인 필요 |
| brew-S1031 | 단계 경과 0초, 아메리카노 온수 추출 끝나기를 기다림, 직전에 단계 경과 9.9초, 직전에 정한 분쇄 시간 10초 → 기기 동작 중, 단계 압착 위치로 이동 (`phase_ms`=0, `pour`=Wait, `pre(phase_ms)`=9900, `pre(grind_ms)`=10000) | `machine_state`=3, `phase`=Press | 확인 필요 |
| brew-S1032 | 보일러 109.9℃, 물통 끼워짐, 찌꺼기통 비우기 표시 켜짐, 직전에 단계 원위치로 복귀, 직전에 만드는 잔 수 1잔, 직전에 아메리카노 온수 없음, 직전에 찌꺼기통이 빠져 있던 시간 5초, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 기기 준비, 단계 만들지 않음, 쌓인 잔 수 10 (`boiler_temp_dc`=1099, `tank_present`=1, `need_grounds`=1, `pre(phase)`=Return, `pre(two_cup)`=0, `pre(pour)`=NoPour, `pre(grounds_out_ms)`=5000, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `machine_state`=2, `phase`=Idle, `grounds_count`=10 | 확인 필요 |
| brew-S1033 | 보일러 92.9℃, 이번 주기 유량 1.0mL, 물통 끼워짐, 찌꺼기통 비우기 표시 켜짐, 직전에 온수 밸브 열림, 직전에 더한 온수 239.0mL, 직전에 온수를 더한 시간 0.1초, 직전에 쌓인 잔 수 9, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 기기 준비, 단계 만들지 않음, 쌓인 잔 수 10 (`boiler_temp_dc`=929, `flow_dml`=10, `tank_present`=1, `need_grounds`=1, `pre(valve_hot_water)`=1, `pre(pour_dml)`=2390, `pre(pour_ms)`=100, `pre(grounds_count)`=9, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `machine_state`=2, `phase`=Idle, `grounds_count`=10 | 확인 필요 |
| brew-S1034 | 전원 버튼 안 눌림, 보일러 91.9℃, 이번 주기 유량 1.0mL, 원위치 스위치 1, 압착 위치 스위치 0, 물통 끼워짐, 단계 경과 0초, 직전에 꺼질 예정 아님, 직전에 아메리카노 온수 내보내는 중, 직전에 더한 온수 10.0mL, 직전에 온수를 더한 시간 119.9초 → 기기 준비 (`btn_power`=0, `boiler_temp_dc`=919, `flow_dml`=10, `unit_at_home`=1, `unit_at_press`=0, `tank_present`=1, `phase_ms`=0, `pre(off_pending)`=0, `pre(pour)`=Pour, `pre(pour_dml)`=100, `pre(pour_ms)`=119900) | `machine_state`=2 | 확인 필요 |
| brew-S1037 | 전원 버튼 안 눌림, 보일러 109.9℃, 원위치 스위치 1, 압착 위치 스위치 1, 물통 빠짐, 직전에 단계 원위치로 복귀, 직전에 꺼질 예정 아님 → 기기 꺼짐 (`btn_power`=0, `boiler_temp_dc`=1099, `unit_at_home`=1, `unit_at_press`=1, `tank_present`=0, `pre(phase)`=Return, `pre(off_pending)`=0) | `machine_state`=0 | 확인 필요 |
| brew-S1038 | 이번 주기 유량 1.0mL, 단계 경과 0.2초, 직전에 추출 밸브 열림, 직전에 추출한 물 38.9mL, 직전에 만드는 잔 수 1잔, 직전 주기에 헹굼과 관계없음 → 기기 동작 중, 단계 추출 (`flow_dml`=10, `phase_ms`=200, `pre(valve_brew)`=1, `pre(water_dml)`=389, `pre(two_cup)`=0, `pre(rinse)`=NoRinse) | `machine_state`=3, `phase`=Brew | 확인 필요 |
| brew-S1039 | 원위치 스위치 0, 2잔 스위치 켜짐, 기기 동작 중, 온수/스팀 상태 없음, 직전에 단계 만들지 않음, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 단계 원위치 대기, 만드는 잔 수 2잔 (`unit_at_home`=0, `two_cup_sw`=1, `machine_state`=3, `service_state`=0, `pre(phase)`=Idle, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `phase`=WaitHome, `two_cup`=1 | 확인 필요 |
| brew-S1040 | 기기 동작 중, 직전에 단계 압력 빼기, 직전에 단계 경과 1.9초, 직전에 만드는 잔 수 2잔 → 단계 원위치로 복귀, 만드는 잔 수 2잔 (`machine_state`=3, `pre(phase)`=Rest, `pre(phase_ms)`=1900, `pre(two_cup)`=1) | `phase`=Return, `two_cup`=1 | 확인 필요 |
| brew-S1041 | 전원 버튼 안 눌림, 보일러 87.9℃, 원위치 스위치 0, 압착 위치 스위치 0, 물통 빠짐, 아메리카노 버튼 눌림, 직전에 단계 원위치로 복귀, 직전에 모터 구동 0.1초, 직전에 꺼질 예정 아님, 직전에 기억하는 아메리카노 버튼 값 안 눌림, 직전 주기에 물이 안 흐른 시간 0초 → 기기 동작 중, 단계 원위치로 복귀 (`btn_power`=0, `boiler_temp_dc`=879, `unit_at_home`=0, `unit_at_press`=0, `tank_present`=0, `btn_americano`=1, `pre(phase)`=Return, `pre(move_ms)`=100, `pre(off_pending)`=0, `pre(americano_seen)`=0, `pre(dry_ms)`=0) | `machine_state`=3, `phase`=Return | 확인 필요 |
| brew-S1042 | 전원 버튼 안 눌림, 보일러 87.9℃, 원위치 스위치 1, 압착 위치 스위치 0, 물통 끼워짐, 직전에 단계 원위치로 복귀, 직전에 꺼질 예정 아님, 직전에 아메리카노 온수 없음 → 기기 예열 중 (`btn_power`=0, `boiler_temp_dc`=879, `unit_at_home`=1, `unit_at_press`=0, `tank_present`=1, `pre(phase)`=Return, `pre(off_pending)`=0, `pre(pour)`=NoPour) | `machine_state`=1 | 확인 필요 |
| brew-S1044 | 보일러 87.9℃, 이번 주기 유량 1.0mL, 물통 끼워짐, 히터 켜짐, 만드는 음료 없음, 직전에 온수 밸브 열림, 직전에 온수/스팀 상태 없음, 직전에 더한 온수 119.0mL, 직전에 온수를 더한 시간 0.1초, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 기기 예열 중 (`boiler_temp_dc`=879, `flow_dml`=10, `tank_present`=1, `heater_on`=1, `drink_type`=0, `pre(valve_hot_water)`=1, `pre(service_state)`=0, `pre(pour_dml)`=1190, `pre(pour_ms)`=100, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `machine_state`=1 | 확인 필요 |
| brew-S1046 | 보일러 87.9℃, 이번 주기 유량 1.0mL, 물통 끼워짐, 물 보충 표시 켜짐, 만드는 음료 없음, 직전에 아메리카노 온수 내보내는 중, 직전에 더한 온수 10.0mL, 직전에 온수를 더한 시간 119.9초, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 기기 예열 중 (`boiler_temp_dc`=879, `flow_dml`=10, `tank_present`=1, `need_water`=1, `drink_type`=0, `pre(pour)`=Pour, `pre(pour_dml)`=100, `pre(pour_ms)`=119900, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `machine_state`=1 | 확인 필요 |
| brew-S1050 | 전원 버튼 안 눌림, 보일러 0.1℃, 원위치 스위치 1, 압착 위치 스위치 1, 물통 빠짐, 직전에 단계 원위치로 복귀, 직전에 꺼질 예정 아님 → 기기 꺼짐 (`btn_power`=0, `boiler_temp_dc`=1, `unit_at_home`=1, `unit_at_press`=1, `tank_present`=0, `pre(phase)`=Return, `pre(off_pending)`=0) | `machine_state`=0 | 확인 필요 |
| brew-S1051 | 압착 위치 스위치 1, 물받이 표시 꺼짐, 정한 분쇄 시간 0초, 아메리카노 온수 추출 끝나기를 기다림, 찌꺼기통이 빠져 있던 시간 0초, 직전에 단계 분쇄 → 유닛 모터 정지, 단계 압착 위치로 이동 (`unit_at_press`=1, `need_tray`=0, `grind_ms`=0, `pour`=Wait, `grounds_out_ms`=0, `pre(phase)`=Grind) | `unit_motor`=0, `phase`=Press | 확인 필요 |
| brew-S1052 | 농도 다이얼 1단, 그라인더 회전, 직전에 만드는 잔 수 2잔, 직전에 이번 음료에서 분쇄 안 함 → 단계 분쇄, 만드는 잔 수 2잔, 정한 분쇄 시간 10초 (`strength`=1, `grinder_on`=1, `pre(two_cup)`=1, `pre(cup_ground)`=0) | `phase`=Grind, `two_cup`=1, `grind_ms`=10000 | 확인 필요 |
| brew-S1053 | 물받이 끼워짐, 찌꺼기통 끼워짐, 기기 동작 중, 추출 밸브 닫힘, 직전에 단계 추출, 직전에 만드는 잔 수 2잔, 직전에 이번 음료에서 분쇄 안 함 → 단계 압력 빼기, 만드는 잔 수 2잔, 정한 분쇄 시간 0초 (`tray_present`=1, `grounds_present`=1, `machine_state`=3, `valve_brew`=0, `pre(phase)`=Brew, `pre(two_cup)`=1, `pre(cup_ground)`=0) | `phase`=Rest, `two_cup`=1, `grind_ms`=0 | 확인 필요 |
| brew-S1054 | 그라인더 회전, 직전에 만드는 잔 수 2잔, 직전에 정한 분쇄 시간 5.001초, 직전에 이번 음료에서 분쇄함 → 단계 분쇄, 만드는 잔 수 2잔, 정한 분쇄 시간 5.001초 (`grinder_on`=1, `pre(two_cup)`=1, `pre(grind_ms)`=5001, `pre(cup_ground)`=1) | `phase`=Grind, `two_cup`=1, `grind_ms`=5001 | 확인 필요 |
| brew-S1055 | 농도 다이얼 1단, 아메리카노 온수 추출 끝나기를 기다림, 직전에 단계 분쇄, 직전에 만드는 잔 수 1잔, 직전에 이번 음료에서 분쇄 안 함 (유닛에 남은 원두 없음) → 단계 분쇄, 만드는 잔 수 1잔, 정한 분쇄 시간 5초 (`strength`=1, `pour`=Wait, `pre(phase)`=Grind, `pre(two_cup)`=0, `pre(cup_ground)`=0, `pre(bean_ms)`=0) | `phase`=Grind, `two_cup`=0, `grind_ms`=5000 | 확인 필요 |
| brew-S1056 | 농도 다이얼 1단, 꺼질 예정 아님, 직전에 단계 압력 빼기, 직전에 꺼질 예정, 직전에 이번 음료에서 분쇄 안 함 → 단계 만들지 않음, 만드는 잔 수 1잔, 정한 분쇄 시간 0초 (`strength`=1, `off_pending`=0, `pre(phase)`=Rest, `pre(off_pending)`=1, `pre(cup_ground)`=0) | `phase`=Idle, `two_cup`=0, `grind_ms`=0 | 확인 필요 |
| brew-S1058 | 농도 다이얼 2단, 그라인더 회전, 직전에 기기 동작 중, 직전에 만드는 잔 수 1잔, 직전에 이번 음료에서 분쇄 안 함 → 단계 분쇄, 만드는 잔 수 1잔, 정한 분쇄 시간 7초 (`strength`=2, `grinder_on`=1, `pre(machine_state)`=3, `pre(two_cup)`=0, `pre(cup_ground)`=0) | `phase`=Grind, `two_cup`=0, `grind_ms`=7000 | 확인 필요 |
| brew-S1059 | 농도 다이얼 3단, 아메리카노 온수 추출 끝나기를 기다림, 직전에 단계 분쇄, 직전에 만드는 잔 수 1잔, 직전에 이번 음료에서 분쇄 안 함 (유닛에 남은 원두 없음) → 단계 분쇄, 만드는 잔 수 1잔, 정한 분쇄 시간 9초 (`strength`=3, `pour`=Wait, `pre(phase)`=Grind, `pre(two_cup)`=0, `pre(cup_ground)`=0, `pre(bean_ms)`=0) | `phase`=Grind, `two_cup`=0, `grind_ms`=9000 | 확인 필요 |
| brew-S1060 | 농도 다이얼 3단, 꺼질 예정 아님, 직전에 기기 동작 중, 직전에 꺼질 예정, 직전에 이번 음료에서 분쇄 안 함 → 단계 만들지 않음, 만드는 잔 수 1잔, 정한 분쇄 시간 0초 (`strength`=3, `off_pending`=0, `pre(machine_state)`=3, `pre(off_pending)`=1, `pre(cup_ground)`=0) | `phase`=Idle, `two_cup`=0, `grind_ms`=0 | 확인 필요 |
| brew-S1061 | 농도 다이얼 3단, 그라인더 회전, 직전에 만드는 잔 수 1잔, 직전에 정한 분쇄 시간 5.001초, 직전에 이번 음료에서 분쇄함 → 단계 분쇄, 만드는 잔 수 1잔, 정한 분쇄 시간 5.001초 (`strength`=3, `grinder_on`=1, `pre(two_cup)`=0, `pre(grind_ms)`=5001, `pre(cup_ground)`=1) | `phase`=Grind, `two_cup`=0, `grind_ms`=5001 | 확인 필요 |
| brew-S1062 | 농도 다이얼 3단, 그라인더 회전, 직전에 만드는 잔 수 2잔, 직전에 이번 음료에서 분쇄 안 함 → 단계 분쇄, 만드는 잔 수 2잔, 정한 분쇄 시간 10초 (`strength`=3, `grinder_on`=1, `pre(two_cup)`=1, `pre(cup_ground)`=0) | `phase`=Grind, `two_cup`=1, `grind_ms`=10000 | 확인 필요 |
| brew-S1063 | 농도 다이얼 2단, 꺼질 예정 아님, 직전에 기기 동작 중, 직전에 꺼질 예정, 직전에 이번 음료에서 분쇄 안 함 → 단계 만들지 않음, 만드는 잔 수 1잔, 정한 분쇄 시간 0초 (`strength`=2, `off_pending`=0, `pre(machine_state)`=3, `pre(off_pending)`=1, `pre(cup_ground)`=0) | `phase`=Idle, `two_cup`=0, `grind_ms`=0 | 확인 필요 |
| brew-S1064 | 농도 다이얼 2단, 그라인더 회전, 직전에 만드는 잔 수 1잔, 직전에 정한 분쇄 시간 5.001초, 직전에 이번 음료에서 분쇄함 → 단계 분쇄, 만드는 잔 수 1잔, 정한 분쇄 시간 5.001초 (`strength`=2, `grinder_on`=1, `pre(two_cup)`=0, `pre(grind_ms)`=5001, `pre(cup_ground)`=1) | `phase`=Grind, `two_cup`=0, `grind_ms`=5001 | 확인 필요 |
| brew-S1065 | 원위치 스위치 1, 물통 끼워짐, 농도 다이얼 2단, 기기 동작 중, 직전에 단계 원위치 대기, 직전에 만드는 잔 수 2잔 → 단계 분쇄, 만드는 잔 수 2잔, 정한 분쇄 시간 10초 (`unit_at_home`=1, `tank_present`=1, `strength`=2, `machine_state`=3, `pre(phase)`=WaitHome, `pre(two_cup)`=1) | `phase`=Grind, `two_cup`=1, `grind_ms`=10000 | 확인 필요 |
| brew-S1066 | 전원 버튼 안 눌림, 에스프레소 버튼 눌림, 보일러 87.9℃, 물통 끼워짐, 남은 물 100mL, 찌꺼기통 끼워짐, 온수/스팀 상태 없음, 물 보충 표시 켜짐, 물받이 표시 꺼짐, 단계 만들지 않음, 직전에 기억하는 에스프레소 버튼 값 안 눌림, 직전에 물 모자람 표시 남은 시간 0.101초, 직전에 쌓인 잔 수 5, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음, 직전 주기에 고장 번호 없음, 직전 주기에 반대쪽으로 뺀 횟수 0번 → 기기 예열 중, 물 모자람 표시 남은 시간 0.001초 (`btn_power`=0, `btn_espresso`=1, `boiler_temp_dc`=879, `tank_present`=1, `tank_level_ml`=100, `grounds_present`=1, `service_state`=0, `need_water`=1, `need_tray`=0, `phase`=Idle, `pre(espresso_seen)`=0, `pre(notice_ms)`=101, `pre(grounds_count)`=5, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0, `pre(fault_code)`=0, `pre(unit_tries)`=0) | `machine_state`=1, `notice_ms`=1 | 확인 필요 |
| brew-S1069 | 이번 주기 유량 1.0mL, 물통 끼워짐, 남은 물 99mL, 물 보충 표시 꺼짐, 직전에 추출 밸브 열림, 직전에 추출한 물 39.9mL, 직전에 만드는 잔 수 1잔, 직전에 아메리카노 온수 추출 끝나기를 기다림 → 기기 꺼짐, 단계 만들지 않음, 아메리카노 온수 없음 (`flow_dml`=10, `tank_present`=1, `tank_level_ml`=99, `need_water`=0, `pre(valve_brew)`=1, `pre(water_dml)`=399, `pre(two_cup)`=0, `pre(pour)`=Wait) | `machine_state`=0, `phase`=Idle, `pour`=NoPour | 확인 필요 |
| brew-S1070 | 이번 주기 유량 1.0mL, 물통 끼워짐, 물받이 빠짐, 물 보충 표시 켜짐, 직전에 추출 밸브 닫힘, 직전에 만드는 음료 아메리카노, 직전에 단계 추출, 직전에 단계 경과 59.999초, 직전에 추출한 물 39.9mL, 직전에 만드는 잔 수 1잔, 직전에 아메리카노 온수 없음, 보일러 94.0℃ → 기기 동작 중, 만드는 음료 아메리카노, 단계 추출, 아메리카노 온수 없음 (`flow_dml`=10, `tank_present`=1, `tray_present`=0, `need_water`=1, `pre(valve_brew)`=0, `pre(drink_type)`=2, `pre(phase)`=Brew, `pre(phase_ms)`=59999, `pre(water_dml)`=399, `pre(two_cup)`=0, `pre(pour)`=NoPour, `boiler_temp_dc`=940) | `machine_state`=3, `drink_type`=2, `phase`=Brew, `pour`=NoPour | 확인 필요 |
| brew-S1073 | 전원 버튼 안 눌림, 에스프레소 버튼 안 눌림, 보일러 88.0℃, 원위치 스위치 1, 압착 위치 스위치 0, 물통 끼워짐, 남은 물 160mL, 물받이 끼워짐, 물받이 가득 참 아님, 찌꺼기통 끼워짐, 아메리카노 버튼 눌림, 2잔 스위치 꺼짐, 꺼질 예정 아님, 직전에 단계 원위치로 복귀, 직전에 꺼질 예정, 직전에 기억하는 아메리카노 버튼 값 안 눌림, 직전에 물 모자람 표시 남은 시간 0.2초, 직전 주기에 헹굼과 관계없음, 켠 뒤로 커피를 뽑지 않음 → 기기 꺼짐, 온수/스팀 상태 없음, 물 모자람 표시 남은 시간 0초 (`btn_power`=0, `btn_espresso`=0, `boiler_temp_dc`=880, `unit_at_home`=1, `unit_at_press`=0, `tank_present`=1, `tank_level_ml`=160, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `btn_americano`=1, `two_cup_sw`=0, `off_pending`=0, `pre(phase)`=Return, `pre(off_pending)`=1, `pre(americano_seen)`=0, `pre(notice_ms)`=200, `pre(rinse)`=NoRinse, `pre(coffee_made)`=0) | `machine_state`=0, `service_state`=0, `notice_ms`=0 | 확인 필요 |
| brew-S1074 | 에스프레소 버튼 안 눌림, 보일러 87.9℃, 스팀 버튼 안 눌림, 물통 끼워짐, 남은 물 160mL, 찌꺼기통 끼워짐, 아메리카노 버튼 안 눌림, 2잔 스위치 꺼짐, 히터 켜짐, 온수 밸브 닫힘, 물받이 표시 꺼짐, 직전에 기기 준비, 직전에 기억하는 에스프레소 버튼 값 안 눌림, 직전에 기억하는 온수 버튼 값 안 눌림, 직전에 기억하는 아메리카노 버튼 값 안 눌림, 직전에 쌓인 잔 수 5, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 기기 예열 중, 온수/스팀 상태 없음 (`btn_espresso`=0, `boiler_temp_dc`=879, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=160, `grounds_present`=1, `btn_americano`=0, `two_cup_sw`=0, `heater_on`=1, `valve_hot_water`=0, `need_tray`=0, `pre(machine_state)`=2, `pre(espresso_seen)`=0, `pre(hot_water_seen)`=0, `pre(americano_seen)`=0, `pre(grounds_count)`=5, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `machine_state`=1, `service_state`=0 | 확인 필요 |
| brew-S1075 | 에스프레소 버튼 안 눌림, 보일러 87.9℃, 스팀 버튼 안 눌림, 물통 끼워짐, 남은 물 160mL, 찌꺼기통 끼워짐, 아메리카노 버튼 눌림, 2잔 스위치 꺼짐, 히터 켜짐, 온수 밸브 닫힘, 물받이 표시 꺼짐, 직전에 기기 준비, 직전에 기억하는 아메리카노 버튼 값 눌림, 직전에 쌓인 잔 수 5, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 기기 예열 중, 온수/스팀 상태 없음 (`btn_espresso`=0, `boiler_temp_dc`=879, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=160, `grounds_present`=1, `btn_americano`=1, `two_cup_sw`=0, `heater_on`=1, `valve_hot_water`=0, `need_tray`=0, `pre(machine_state)`=2, `pre(americano_seen)`=1, `pre(grounds_count)`=5, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `machine_state`=1, `service_state`=0 | 확인 필요 |
| brew-S1076 | 에스프레소 버튼 안 눌림, 보일러 87.9℃, 스팀 버튼 안 눌림, 물통 빠짐, 남은 물 100mL, 찌꺼기통 끼워짐, 아메리카노 버튼 눌림, 히터 켜짐, 물받이 표시 꺼짐, 직전에 기기 준비, 직전에 기억하는 아메리카노 버튼 값 안 눌림, 직전에 물 모자람 표시 남은 시간 0.2초, 직전에 쌓인 잔 수 5, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 기기 예열 중, 온수/스팀 상태 없음, 물 모자람 표시 남은 시간 0.1초 (`btn_espresso`=0, `boiler_temp_dc`=879, `btn_steam`=0, `tank_present`=0, `tank_level_ml`=100, `grounds_present`=1, `btn_americano`=1, `heater_on`=1, `need_tray`=0, `pre(machine_state)`=2, `pre(americano_seen)`=0, `pre(notice_ms)`=200, `pre(grounds_count)`=5, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `machine_state`=1, `service_state`=0, `notice_ms`=100 | 확인 필요 |
| brew-S1077 | 에스프레소 버튼 안 눌림, 보일러 87.9℃, 물통 끼워짐, 남은 물 99mL, 물받이 끼워짐, 물받이 가득 참 아님, 찌꺼기통 끼워짐, 아메리카노 버튼 눌림, 히터 켜짐, 쌓인 잔 수 5, 직전에 기기 준비, 직전에 기억하는 스팀 버튼 값 눌림, 직전에 기억하는 아메리카노 버튼 값 안 눌림, 직전에 물 모자람 표시 남은 시간 0.2초, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 기기 예열 중, 온수/스팀 상태 없음, 물 모자람 표시 남은 시간 0.1초 (`btn_espresso`=0, `boiler_temp_dc`=879, `tank_present`=1, `tank_level_ml`=99, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `btn_americano`=1, `heater_on`=1, `grounds_count`=5, `pre(machine_state)`=2, `pre(steam_seen)`=1, `pre(americano_seen)`=0, `pre(notice_ms)`=200, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `machine_state`=1, `service_state`=0, `notice_ms`=100 | 확인 필요 |
| brew-S1080 | 에스프레소 버튼 안 눌림, 보일러 0.2℃, 스팀 버튼 안 눌림, 물받이 빠짐, 물받이 가득 참 아님, 찌꺼기통 끼워짐, 아메리카노 버튼 눌림, 히터 켜짐, 물 보충 표시 꺼짐, 직전에 기기 준비, 직전에 기억하는 아메리카노 버튼 값 안 눌림, 직전에 쌓인 잔 수 5, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 기기 예열 중, 온수/스팀 상태 없음 (`btn_espresso`=0, `boiler_temp_dc`=2, `btn_steam`=0, `tray_present`=0, `tray_full`=0, `grounds_present`=1, `btn_americano`=1, `heater_on`=1, `need_water`=0, `pre(machine_state)`=2, `pre(americano_seen)`=0, `pre(grounds_count)`=5, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `machine_state`=1, `service_state`=0 | 확인 필요 |
| brew-S1081 | 에스프레소 버튼 안 눌림, 보일러 0.2℃, 스팀 버튼 안 눌림, 물받이 끼워짐, 물받이 가득 참, 찌꺼기통 끼워짐, 아메리카노 버튼 눌림, 히터 켜짐, 물 보충 표시 꺼짐, 직전에 기기 준비, 직전에 기억하는 아메리카노 버튼 값 안 눌림, 직전에 쌓인 잔 수 5, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 기기 예열 중, 온수/스팀 상태 없음 (`btn_espresso`=0, `boiler_temp_dc`=2, `btn_steam`=0, `tray_present`=1, `tray_full`=1, `grounds_present`=1, `btn_americano`=1, `heater_on`=1, `need_water`=0, `pre(machine_state)`=2, `pre(americano_seen)`=0, `pre(grounds_count)`=5, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `machine_state`=1, `service_state`=0 | 확인 필요 |
| brew-S1082 | 에스프레소 버튼 안 눌림, 보일러 87.9℃, 스팀 버튼 안 눌림, 찌꺼기통 빠짐, 아메리카노 버튼 눌림, 히터 켜짐, 물 보충 표시 꺼짐, 물받이 표시 꺼짐, 직전에 기기 준비, 직전에 기억하는 온수 버튼 값 눌림, 직전에 기억하는 아메리카노 버튼 값 안 눌림, 직전에 쌓인 잔 수 5, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 기기 예열 중, 온수/스팀 상태 없음 (`btn_espresso`=0, `boiler_temp_dc`=879, `btn_steam`=0, `grounds_present`=0, `btn_americano`=1, `heater_on`=1, `need_water`=0, `need_tray`=0, `pre(machine_state)`=2, `pre(hot_water_seen)`=1, `pre(americano_seen)`=0, `pre(grounds_count)`=5, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `machine_state`=1, `service_state`=0 | 확인 필요 |
| brew-S1083 | 에스프레소 버튼 안 눌림, 보일러 87.9℃, 스팀 버튼 안 눌림, 찌꺼기통 끼워짐, 아메리카노 버튼 눌림, 히터 켜짐, 온수 밸브 닫힘, 물 보충 표시 꺼짐, 물받이 표시 꺼짐, 직전에 기기 준비, 직전에 기억하는 아메리카노 버튼 값 안 눌림, 직전에 쌓인 잔 수 10, 직전에 찌꺼기통이 빠져 있던 시간 4.999초, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 기기 예열 중, 온수/스팀 상태 없음 (`btn_espresso`=0, `boiler_temp_dc`=879, `btn_steam`=0, `grounds_present`=1, `btn_americano`=1, `heater_on`=1, `valve_hot_water`=0, `need_water`=0, `need_tray`=0, `pre(machine_state)`=2, `pre(americano_seen)`=0, `pre(grounds_count)`=10, `pre(grounds_out_ms)`=4999, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `machine_state`=1, `service_state`=0 | 확인 필요 |
| brew-S1085 | 에스프레소 버튼 안 눌림, 보일러 109.9℃, 압착 위치 스위치 0, 물통 끼워짐, 남은 물 160mL, 물받이 끼워짐, 물받이 가득 참 아님, 찌꺼기통 끼워짐, 아메리카노 버튼 눌림, 2잔 스위치 꺼짐, 단계 만들지 않음, 직전에 기기 준비, 직전에 유닛 모터 정지, 직전에 기억하는 아메리카노 버튼 값 안 눌림, 직전에 쌓인 잔 수 5, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음, 직전 주기에 고장 번호 없음, 직전 주기에 건너뛴 켤 때 헹굼이 남음 아님 → 기기 꺼짐, 온수/스팀 상태 없음 (`btn_espresso`=0, `boiler_temp_dc`=1099, `unit_at_press`=0, `tank_present`=1, `tank_level_ml`=160, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `btn_americano`=1, `two_cup_sw`=0, `phase`=Idle, `pre(machine_state)`=2, `pre(unit_motor)`=0, `pre(americano_seen)`=0, `pre(grounds_count)`=5, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0, `pre(fault_code)`=0, `pre(rinse_owed)`=0) | `machine_state`=0, `service_state`=0 | 확인 필요 |
| brew-S1090 | 전원 버튼 안 눌림, 에스프레소 버튼 안 눌림, 보일러 109.9℃, 원위치 스위치 1, 압착 위치 스위치 1, 물통 끼워짐, 남은 물 160mL, 물받이 끼워짐, 물받이 가득 참 아님, 찌꺼기통 끼워짐, 아메리카노 버튼 눌림, 2잔 스위치 꺼짐, 직전에 기기 준비, 직전에 기억하는 아메리카노 버튼 값 안 눌림, 직전에 쌓인 잔 수 5 → 기기 꺼짐, 온수/스팀 상태 없음 (`btn_power`=0, `btn_espresso`=0, `boiler_temp_dc`=1099, `unit_at_home`=1, `unit_at_press`=1, `tank_present`=1, `tank_level_ml`=160, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `btn_americano`=1, `two_cup_sw`=0, `pre(machine_state)`=2, `pre(americano_seen)`=0, `pre(grounds_count)`=5) | `machine_state`=0, `service_state`=0 | 확인 필요 |
| brew-S1092 | 물통 빠짐, 기기 동작 중, 단계 경과 0초, 직전에 단계 압력 빼기, 직전에 아메리카노 온수 추출 끝나기를 기다림 → 단계 원위치로 복귀, 아메리카노 온수 없음 (`tank_present`=0, `machine_state`=3, `phase_ms`=0, `pre(phase)`=Rest, `pre(pour)`=Wait) | `phase`=Return, `pour`=NoPour | 확인 필요 |
| brew-S1093 | 물통 빠짐, 단계 경과 0.2초, 직전에 단계 원위치로 복귀, 직전에 아메리카노 온수 없음 → 단계 원위치로 복귀, 아메리카노 온수 없음 (`tank_present`=0, `phase_ms`=200, `pre(phase)`=Return, `pre(pour)`=NoPour) | `phase`=Return, `pour`=NoPour | 확인 필요 |
| brew-S1094 | 이번 주기 유량 1.0mL, 물통 끼워짐, 기기 동작 중, 직전에 추출 밸브 열림, 직전에 단계 경과 59.9초, 직전에 추출한 물 39.0mL, 직전에 만드는 잔 수 1잔, 직전에 아메리카노 온수 추출 끝나기를 기다림 → 단계 압력 빼기, 아메리카노 온수 추출 끝나기를 기다림 (`flow_dml`=10, `tank_present`=1, `machine_state`=3, `pre(valve_brew)`=1, `pre(phase_ms)`=59900, `pre(water_dml)`=390, `pre(two_cup)`=0, `pre(pour)`=Wait) | `phase`=Rest, `pour`=Wait | 확인 필요 |
| brew-S1095 | 물통 빠짐, 단계 경과 0.2초, 직전에 아메리카노 온수 추출 끝나기를 기다림 → 단계 압력 빼기, 아메리카노 온수 없음 (`tank_present`=0, `phase_ms`=200, `pre(pour)`=Wait) | `phase`=Rest, `pour`=NoPour | 확인 필요 |
| brew-S1096 | 물통 빠짐, 기기 동작 중, 직전에 단계 원위치 대기, 직전에 아메리카노 온수 없음 → 단계 원위치로 복귀, 아메리카노 온수 없음 (`tank_present`=0, `machine_state`=3, `pre(phase)`=WaitHome, `pre(pour)`=NoPour) | `phase`=Return, `pour`=NoPour | 확인 필요 |
| brew-S1097 | 물통 빠짐, 기기 동작 중, 직전에 단계 분쇄, 직전에 아메리카노 온수 없음 → 단계 원위치로 복귀, 아메리카노 온수 없음 (`tank_present`=0, `machine_state`=3, `pre(phase)`=Grind, `pre(pour)`=NoPour) | `phase`=Return, `pour`=NoPour | 확인 필요 |
| brew-S1098 | 물통 빠짐, 기기 동작 중, 직전에 단계 압착 위치로 이동, 직전에 아메리카노 온수 없음 → 단계 원위치로 복귀, 아메리카노 온수 없음 (`tank_present`=0, `machine_state`=3, `pre(phase)`=Press, `pre(pour)`=NoPour) | `phase`=Return, `pour`=NoPour | 확인 필요 |
| brew-S1099 | 이번 주기 유량 1.0mL, 물통 끼워짐, 물받이 빠짐, 기기 동작 중, 직전에 단계 추출, 직전에 단계 경과 60초, 직전에 추출한 물 39.0mL, 직전에 만드는 잔 수 1잔, 직전에 아메리카노 온수 추출 끝나기를 기다림 → 단계 압력 빼기, 아메리카노 온수 없음 (`flow_dml`=10, `tank_present`=1, `tray_present`=0, `machine_state`=3, `pre(phase)`=Brew, `pre(phase_ms)`=60000, `pre(water_dml)`=390, `pre(two_cup)`=0, `pre(pour)`=Wait) | `phase`=Rest, `pour`=NoPour | 확인 필요 |
| brew-S1100 | 이번 주기 유량 1.0mL, 압착 위치 스위치 0, 물통 끼워짐, 물받이 끼워짐, 찌꺼기통 끼워짐, 기기 동작 중, 직전에 추출 밸브 열림, 직전에 단계 경과 0.1초, 직전에 추출한 물 38.9mL, 직전에 만드는 잔 수 1잔, 직전에 아메리카노 온수 추출 끝나기를 기다림 → 단계 압력 빼기, 아메리카노 온수 없음 (`flow_dml`=10, `unit_at_press`=0, `tank_present`=1, `tray_present`=1, `grounds_present`=1, `machine_state`=3, `pre(valve_brew)`=1, `pre(phase_ms)`=100, `pre(water_dml)`=389, `pre(two_cup)`=0, `pre(pour)`=Wait) | `phase`=Rest, `pour`=NoPour | 확인 필요 |
| brew-S1101 | 이번 주기 유량 1.0mL, 물통 끼워짐, 단계 경과 0.2초, 더한 온수 0.0mL, 직전에 온수 밸브 열림, 직전에 온수/스팀 상태 없음, 직전에 더한 온수 119.0mL, 직전에 온수를 더한 시간 0.1초 → 단계 원위치로 복귀, 아메리카노 온수 없음 (`flow_dml`=10, `tank_present`=1, `phase_ms`=200, `pour_dml`=0, `pre(valve_hot_water)`=1, `pre(service_state)`=0, `pre(pour_dml)`=1190, `pre(pour_ms)`=100) | `phase`=Return, `pour`=NoPour | 확인 필요 |
| brew-S1104 | 이번 주기 유량 1.0mL, 물통 끼워짐, 단계 경과 0.2초, 더한 온수 0.0mL, 직전에 온수 밸브 열림, 직전에 온수/스팀 상태 없음, 직전에 더한 온수 10.0mL, 직전에 온수를 더한 시간 119.9초 → 단계 원위치로 복귀, 아메리카노 온수 없음 (`flow_dml`=10, `tank_present`=1, `phase_ms`=200, `pour_dml`=0, `pre(valve_hot_water)`=1, `pre(service_state)`=0, `pre(pour_dml)`=100, `pre(pour_ms)`=119900) | `phase`=Return, `pour`=NoPour | 확인 필요 |
| brew-S1106 | 추출 밸브 열림, 단계 경과 59.999초, 직전에 만드는 잔 수 1잔, 직전에 아메리카노 온수 추출 끝나기를 기다림 → 단계 추출, 아메리카노 온수 추출 끝나기를 기다림 (`valve_brew`=1, `phase_ms`=59999, `pre(two_cup)`=0, `pre(pour)`=Wait) | `phase`=Brew, `pour`=Wait | 확인 필요 |
| brew-S1107 | 압착 위치 스위치 0, 물통 끼워짐, 물받이 빠짐, 찌꺼기통 끼워짐, 기기 동작 중, 직전에 추출 밸브 닫힘, 직전에 단계 추출, 직전에 단계 경과 0.1초, 직전에 아메리카노 온수 추출 끝나기를 기다림 → 단계 추출, 아메리카노 온수 추출 끝나기를 기다림 (`unit_at_press`=0, `tank_present`=1, `tray_present`=0, `grounds_present`=1, `machine_state`=3, `pre(valve_brew)`=0, `pre(phase)`=Brew, `pre(phase_ms)`=100, `pre(pour)`=Wait) | `phase`=Brew, `pour`=Wait | 확인 필요 |
| brew-S1108 | 압착 위치 스위치 0, 물통 끼워짐, 찌꺼기통 빠짐, 기기 동작 중, 물받이 표시 꺼짐, 직전에 추출 밸브 닫힘, 직전에 단계 추출, 직전에 단계 경과 0.1초, 직전에 아메리카노 온수 추출 끝나기를 기다림 → 단계 추출, 아메리카노 온수 추출 끝나기를 기다림 (`unit_at_press`=0, `tank_present`=1, `grounds_present`=0, `machine_state`=3, `need_tray`=0, `pre(valve_brew)`=0, `pre(phase)`=Brew, `pre(phase_ms)`=100, `pre(pour)`=Wait) | `phase`=Brew, `pour`=Wait | 확인 필요 |
| brew-S1111 | 물통 빠짐, 기기 동작 중, 직전에 단계 압력 빼기, 직전에 단계 경과 1.9초, 직전에 아메리카노 온수 추출 끝나기를 기다림 → 단계 원위치로 복귀, 아메리카노 온수 없음 (`tank_present`=0, `machine_state`=3, `pre(phase)`=Rest, `pre(phase_ms)`=1900, `pre(pour)`=Wait) | `phase`=Return, `pour`=NoPour | 확인 필요 |
| brew-S1115 | 이번 주기 유량 1.0mL, 물통 끼워짐, 물받이 빠짐, 기기 동작 중, 직전에 단계 추출, 직전에 단계 경과 60초, 직전에 추출한 물 39.9mL, 직전에 만드는 잔 수 1잔, 직전에 아메리카노 온수 추출 끝나기를 기다림 → 단계 압력 빼기, 아메리카노 온수 없음 (`flow_dml`=10, `tank_present`=1, `tray_present`=0, `machine_state`=3, `pre(phase)`=Brew, `pre(phase_ms)`=60000, `pre(water_dml)`=399, `pre(two_cup)`=0, `pre(pour)`=Wait) | `phase`=Rest, `pour`=NoPour | 확인 필요 |
| brew-S1116 | 이번 주기 유량 1.0mL, 물통 끼워짐, 기기 동작 중, 직전에 추출 밸브 열림, 직전에 단계 경과 59.999초, 직전에 추출한 물 39.0mL, 직전에 만드는 잔 수 1잔, 직전에 아메리카노 온수 추출 끝나기를 기다림 → 단계 압력 빼기, 아메리카노 온수 추출 끝나기를 기다림 (`flow_dml`=10, `tank_present`=1, `machine_state`=3, `pre(valve_brew)`=1, `pre(phase_ms)`=59999, `pre(water_dml)`=390, `pre(two_cup)`=0, `pre(pour)`=Wait) | `phase`=Rest, `pour`=Wait | 확인 필요 |
| brew-S1117 | 이번 주기 유량 1.0mL, 압착 위치 스위치 0, 물통 끼워짐, 물받이 끼워짐, 찌꺼기통 끼워짐, 물 보충 표시 켜짐, 직전에 추출 밸브 열림, 직전에 단계 경과 0.1초, 직전에 추출한 물 38.9mL, 직전에 만드는 잔 수 1잔, 직전에 아메리카노 온수 추출 끝나기를 기다림, 보일러 94.0℃ → 단계 압력 빼기, 아메리카노 온수 없음 (`flow_dml`=10, `unit_at_press`=0, `tank_present`=1, `tray_present`=1, `grounds_present`=1, `need_water`=1, `pre(valve_brew)`=1, `pre(phase_ms)`=100, `pre(water_dml)`=389, `pre(two_cup)`=0, `pre(pour)`=Wait, `boiler_temp_dc`=940) | `phase`=Rest, `pour`=NoPour | 확인 필요 |
| brew-S1118 | 이번 주기 유량 1.0mL, 물통 끼워짐, 단계 경과 0.2초, 온수를 더한 시간 0초, 직전에 온수 밸브 열림, 직전에 온수/스팀 상태 없음, 직전에 더한 온수 119.0mL, 직전에 온수를 더한 시간 0.1초 → 단계 원위치로 복귀, 아메리카노 온수 없음 (`flow_dml`=10, `tank_present`=1, `phase_ms`=200, `pour_ms`=0, `pre(valve_hot_water)`=1, `pre(service_state)`=0, `pre(pour_dml)`=1190, `pre(pour_ms)`=100) | `phase`=Return, `pour`=NoPour | 확인 필요 |
| brew-S1119 | 이번 주기 유량 1.0mL, 물통 끼워짐, 온수를 더한 시간 0초, 이번 음료에서 분쇄함, 직전에 온수 밸브 열림, 직전에 더한 온수 10.0mL, 직전에 온수를 더한 시간 119.9초 → 단계 원위치로 복귀, 아메리카노 온수 없음 (`flow_dml`=10, `tank_present`=1, `pour_ms`=0, `cup_ground`=1, `pre(valve_hot_water)`=1, `pre(pour_dml)`=100, `pre(pour_ms)`=119900) | `phase`=Return, `pour`=NoPour | 확인 필요 |
| brew-S1120 | 추출 밸브 열림, 직전에 단계 추출, 직전에 아메리카노 온수 추출 끝나기를 기다림 → 단계 추출, 아메리카노 온수 추출 끝나기를 기다림 (`valve_brew`=1, `pre(phase)`=Brew, `pre(pour)`=Wait) | `phase`=Brew, `pour`=Wait | 확인 필요 |
| brew-S1121 | 압착 위치 스위치 0, 물통 끼워짐, 물받이 빠짐, 기기 동작 중, 찌꺼기통이 빠져 있던 시간 0초, 직전에 추출 밸브 닫힘, 직전에 단계 추출, 직전에 단계 경과 0.1초, 직전에 아메리카노 온수 추출 끝나기를 기다림 → 단계 추출, 아메리카노 온수 추출 끝나기를 기다림 (`unit_at_press`=0, `tank_present`=1, `tray_present`=0, `machine_state`=3, `grounds_out_ms`=0, `pre(valve_brew)`=0, `pre(phase)`=Brew, `pre(phase_ms)`=100, `pre(pour)`=Wait) | `phase`=Brew, `pour`=Wait | 확인 필요 |
| brew-S1122 | 압착 위치 스위치 0, 물통 끼워짐, 물받이 끼워짐, 찌꺼기통 빠짐, 기기 동작 중, 직전에 추출 밸브 닫힘, 직전에 단계 추출, 직전에 단계 경과 0.1초, 직전에 아메리카노 온수 추출 끝나기를 기다림 → 단계 추출, 아메리카노 온수 추출 끝나기를 기다림 (`unit_at_press`=0, `tank_present`=1, `tray_present`=1, `grounds_present`=0, `machine_state`=3, `pre(valve_brew)`=0, `pre(phase)`=Brew, `pre(phase_ms)`=100, `pre(pour)`=Wait) | `phase`=Brew, `pour`=Wait | 확인 필요 |
| brew-S1123 | 이번 주기 유량 1.0mL, 원위치 스위치 1, 압착 위치 스위치 1, 직전에 추출 밸브 열림, 직전에 추출한 물 39.0mL, 직전에 만드는 잔 수 1잔 → 기기 꺼짐, 단계 만들지 않음 (`flow_dml`=10, `unit_at_home`=1, `unit_at_press`=1, `pre(valve_brew)`=1, `pre(water_dml)`=390, `pre(two_cup)`=0) | `machine_state`=0, `phase`=Idle | 확인 필요 |
| brew-S1126 | 에스프레소 버튼 안 눌림, 물통 끼워짐, 남은 물 161mL, 물받이 끼워짐, 물받이 가득 참 아님, 찌꺼기통 끼워짐, 아메리카노 버튼 눌림, 2잔 스위치 꺼짐, 히터 켜짐, 직전에 기기 예열 중, 직전에 찌꺼기통 비우기 표시 꺼짐, 직전에 기억하는 아메리카노 버튼 값 안 눌림, 직전에 물 모자람 표시 남은 시간 0.2초, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 기기 예열 중, 온수/스팀 상태 없음, 물 모자람 표시 남은 시간 0.1초 (`btn_espresso`=0, `tank_present`=1, `tank_level_ml`=161, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `btn_americano`=1, `two_cup_sw`=0, `heater_on`=1, `pre(machine_state)`=1, `pre(need_grounds)`=0, `pre(americano_seen)`=0, `pre(notice_ms)`=200, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `machine_state`=1, `service_state`=0, `notice_ms`=100 | 확인 필요 |
| brew-S1127 | 에스프레소 버튼 안 눌림, 보일러 87.9℃, 스팀 버튼 안 눌림, 물통 빠짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참 아님, 찌꺼기통 끼워짐, 아메리카노 버튼 눌림, 히터 켜짐, 직전에 기기 준비, 직전에 찌꺼기통 비우기 표시 꺼짐, 직전에 기억하는 아메리카노 버튼 값 안 눌림, 직전에 물 모자람 표시 남은 시간 0.2초, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 기기 예열 중, 온수/스팀 상태 없음, 물 모자람 표시 남은 시간 0.1초 (`btn_espresso`=0, `boiler_temp_dc`=879, `btn_steam`=0, `tank_present`=0, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `btn_americano`=1, `heater_on`=1, `pre(machine_state)`=2, `pre(need_grounds)`=0, `pre(americano_seen)`=0, `pre(notice_ms)`=200, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `machine_state`=1, `service_state`=0, `notice_ms`=100 | 확인 필요 |
| brew-S1128 | 에스프레소 버튼 안 눌림, 보일러 87.9℃, 스팀 버튼 안 눌림, 물통 끼워짐, 남은 물 99mL, 물받이 끼워짐, 물받이 가득 참 아님, 찌꺼기통 끼워짐, 아메리카노 버튼 눌림, 히터 켜짐, 직전에 기기 준비, 직전에 찌꺼기통 비우기 표시 꺼짐, 직전에 기억하는 아메리카노 버튼 값 안 눌림, 직전에 물 모자람 표시 남은 시간 0.2초, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 기기 예열 중, 온수/스팀 상태 없음, 물 모자람 표시 남은 시간 0.1초 (`btn_espresso`=0, `boiler_temp_dc`=879, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=99, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `btn_americano`=1, `heater_on`=1, `pre(machine_state)`=2, `pre(need_grounds)`=0, `pre(americano_seen)`=0, `pre(notice_ms)`=200, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `machine_state`=1, `service_state`=0, `notice_ms`=100 | 확인 필요 |
| brew-S1129 | 에스프레소 버튼 안 눌림, 보일러 87.9℃, 스팀 버튼 안 눌림, 물통 끼워짐, 남은 물 161mL, 물받이 빠짐, 물받이 가득 참 아님, 찌꺼기통 끼워짐, 아메리카노 버튼 눌림, 2잔 스위치 꺼짐, 히터 켜짐, 찌꺼기통 비우기 표시 꺼짐, 직전에 기기 준비, 직전에 기억하는 아메리카노 버튼 값 안 눌림, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 기기 예열 중, 온수/스팀 상태 없음 (`btn_espresso`=0, `boiler_temp_dc`=879, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=161, `tray_present`=0, `tray_full`=0, `grounds_present`=1, `btn_americano`=1, `two_cup_sw`=0, `heater_on`=1, `need_grounds`=0, `pre(machine_state)`=2, `pre(americano_seen)`=0, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `machine_state`=1, `service_state`=0 | 확인 필요 |
| brew-S1130 | 에스프레소 버튼 안 눌림, 보일러 87.9℃, 스팀 버튼 안 눌림, 물통 끼워짐, 남은 물 161mL, 물받이 끼워짐, 물받이 가득 참, 찌꺼기통 끼워짐, 아메리카노 버튼 눌림, 2잔 스위치 꺼짐, 히터 켜짐, 찌꺼기통 비우기 표시 꺼짐, 직전에 기기 준비, 직전에 기억하는 아메리카노 버튼 값 안 눌림, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 기기 예열 중, 온수/스팀 상태 없음 (`btn_espresso`=0, `boiler_temp_dc`=879, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=161, `tray_present`=1, `tray_full`=1, `grounds_present`=1, `btn_americano`=1, `two_cup_sw`=0, `heater_on`=1, `need_grounds`=0, `pre(machine_state)`=2, `pre(americano_seen)`=0, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `machine_state`=1, `service_state`=0 | 확인 필요 |
| brew-S1131 | 에스프레소 버튼 안 눌림, 보일러 87.9℃, 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 물통 끼워짐, 남은 물 161mL, 물받이 끼워짐, 물받이 가득 참 아님, 찌꺼기통 빠짐, 아메리카노 버튼 눌림, 2잔 스위치 꺼짐, 히터 켜짐, 찌꺼기통 비우기 표시 꺼짐, 직전에 기기 준비, 직전에 기억하는 온수 버튼 값 안 눌림, 직전에 기억하는 아메리카노 버튼 값 안 눌림, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 기기 예열 중, 온수/스팀 상태 없음 (`btn_espresso`=0, `boiler_temp_dc`=879, `btn_hot_water`=0, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=161, `tray_present`=1, `tray_full`=0, `grounds_present`=0, `btn_americano`=1, `two_cup_sw`=0, `heater_on`=1, `need_grounds`=0, `pre(machine_state)`=2, `pre(hot_water_seen)`=0, `pre(americano_seen)`=0, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `machine_state`=1, `service_state`=0 | 확인 필요 |
| brew-S1133 | 에스프레소 버튼 안 눌림, 보일러 0.1℃, 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 물통 끼워짐, 남은 물 161mL, 물받이 끼워짐, 물받이 가득 참 아님, 찌꺼기통 끼워짐, 아메리카노 버튼 눌림, 2잔 스위치 꺼짐, 히터 켜짐, 직전에 기기 준비, 직전에 기억하는 아메리카노 버튼 값 안 눌림, 직전에 쌓인 잔 수 10, 직전에 찌꺼기통이 빠져 있던 시간 4.999초, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 기기 예열 중, 온수/스팀 상태 없음 (`btn_espresso`=0, `boiler_temp_dc`=1, `btn_hot_water`=0, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=161, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `btn_americano`=1, `two_cup_sw`=0, `heater_on`=1, `pre(machine_state)`=2, `pre(americano_seen)`=0, `pre(grounds_count)`=10, `pre(grounds_out_ms)`=4999, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `machine_state`=1, `service_state`=0 | 확인 필요 |
| brew-S1134 | 에스프레소 버튼 안 눌림, 보일러 0.2℃, 원위치 스위치 0, 물통 끼워짐, 남은 물 161mL, 물받이 끼워짐, 물받이 가득 참 아님, 찌꺼기통 끼워짐, 아메리카노 버튼 눌림, 2잔 스위치 꺼짐, 단계 만들지 않음, 직전에 기기 준비, 직전에 모터 구동 0.1초, 직전에 기억하는 아메리카노 버튼 값 안 눌림, 직전에 물 모자람 표시 남은 시간 0.101초, 직전에 쌓인 잔 수 5, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음, 직전 주기에 고장 번호 없음, 직전 주기에 건너뛴 켤 때 헹굼이 남음 아님 → 기기 꺼짐, 온수/스팀 상태 없음, 물 모자람 표시 남은 시간 0초 (`btn_espresso`=0, `boiler_temp_dc`=2, `unit_at_home`=0, `tank_present`=1, `tank_level_ml`=161, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `btn_americano`=1, `two_cup_sw`=0, `phase`=Idle, `pre(machine_state)`=2, `pre(move_ms)`=100, `pre(americano_seen)`=0, `pre(notice_ms)`=101, `pre(grounds_count)`=5, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0, `pre(fault_code)`=0, `pre(rinse_owed)`=0) | `machine_state`=0, `service_state`=0, `notice_ms`=0 | 확인 필요 |
| brew-S1140 | 전원 버튼 안 눌림, 에스프레소 버튼 안 눌림, 보일러 91.9℃, 원위치 스위치 1, 압착 위치 스위치 1, 물통 끼워짐, 남은 물 161mL, 물받이 끼워짐, 물받이 가득 참 아님, 아메리카노 버튼 눌림, 2잔 스위치 꺼짐, 찌꺼기통이 빠져 있던 시간 0초, 직전에 기기 준비, 직전에 기억하는 아메리카노 버튼 값 안 눌림, 직전에 쌓인 잔 수 5 → 기기 꺼짐, 온수/스팀 상태 없음 (`btn_power`=0, `btn_espresso`=0, `boiler_temp_dc`=919, `unit_at_home`=1, `unit_at_press`=1, `tank_present`=1, `tank_level_ml`=161, `tray_present`=1, `tray_full`=0, `btn_americano`=1, `two_cup_sw`=0, `grounds_out_ms`=0, `pre(machine_state)`=2, `pre(americano_seen)`=0, `pre(grounds_count)`=5) | `machine_state`=0, `service_state`=0 | 확인 필요 |
| brew-S3001 | 1단, 2잔 음료의 분쇄를 시작함 → 10초 분량을 간다 (`tank_present`=1, `tray_present`=1, `grounds_present`=1, `tray_full`=0, `boiler_temp_dc`=930, `unit_at_press`=0, `pre(unit_motor)`=0, `pre(service_state)`=0, `unit_at_home`=1, `pre(phase)`=WaitHome, `pre(bean_ms)`=0, `pre(two_cup)`=1, `strength`=1) | `phase`=Grind, `grind_ms`=10000, `grinder_on`=1 | 승인 · 담당자 · 2026-12-24 |
| brew-S3002 | 2잔 추출에서 내린 물이 79.9mL → 계속 추출한다 (`tank_present`=1, `tray_present`=1, `grounds_present`=1, `tray_full`=0, `boiler_temp_dc`=930, `unit_at_home`=0, `unit_at_press`=1, `pre(phase)`=Brew, `pre(two_cup)`=1, `pre(valve_brew)`=1, `pre(phase_ms)`=30000, `pre(unit_motor)`=0, `flow_dml`=10, `pre(water_dml)`=789) | `phase`=Brew, `valve_brew`=1 | 승인 · 담당자 · 2026-12-24 |
| brew-S3003 | 2잔 추출에서 내린 물이 80.0mL → 추출을 끝낸다 (`tank_present`=1, `tray_present`=1, `grounds_present`=1, `tray_full`=0, `boiler_temp_dc`=930, `unit_at_home`=0, `unit_at_press`=1, `pre(phase)`=Brew, `pre(two_cup)`=1, `pre(valve_brew)`=1, `pre(phase_ms)`=30000, `pre(unit_motor)`=0, `flow_dml`=10, `pre(water_dml)`=790) | `phase`=Rest, `valve_brew`=0 | 승인 · 담당자 · 2026-12-24 |
| brew-S3004 | 1잔 주문 뒤 유닛을 기다리는 동안 다이얼을 3단으로 돌렸고, 유닛이 원위치에 와 분쇄를 시작함 → 9초 분량을 간다 (`tank_present`=1, `tray_present`=1, `grounds_present`=1, `tray_full`=0, `boiler_temp_dc`=930, `unit_at_press`=0, `pre(unit_motor)`=0, `pre(service_state)`=0, `unit_at_home`=1, `pre(phase)`=WaitHome, `pre(bean_ms)`=0, `pre(two_cup)`=0, `strength`=3) | `phase`=Grind, `grind_ms`=9000, `grinder_on`=1 | 승인 · 담당자 · 2026-12-24 |
| brew-S3005 | 1단 1잔을 3초 갈았을 때 다이얼을 3단으로, 2잔 스위치를 켬으로 바꿈 → 이번 음료는 그대로 5초, 1잔이다 (`tank_present`=1, `tray_present`=1, `grounds_present`=1, `tray_full`=0, `boiler_temp_dc`=930, `unit_at_press`=0, `pre(unit_motor)`=0, `pre(service_state)`=0, `unit_at_home`=1, `pre(phase)`=Grind, `pre(cup_ground)`=1, `pre(bean_ms)`=3000, `pre(grind_ms)`=5000, `pre(two_cup)`=0, `strength`=3, `two_cup_sw`=1) | `phase`=Grind, `grind_ms`=5000, `two_cup`=0 | 승인 · 담당자 · 2026-12-24 |
| brew-S3006 | 1잔 아메리카노 온수가 100mL 나왔고 유닛은 이미 원위치 → 계속 동작 중이고 온수가 나온다 (`tank_present`=1, `tray_present`=1, `grounds_present`=1, `tray_full`=0, `boiler_temp_dc`=930, `unit_at_press`=0, `pre(unit_motor)`=0, `pre(service_state)`=0, `pre(phase)`=Return, `pre(pour)`=Pour, `pre(two_cup)`=0, `pre(drink_type)`=2, `pre(dry_ms)`=0, `pre(pour_ms)`=5000, `pre(valve_hot_water)`=1, `flow_dml`=10, `pre(off_pending)`=0, `btn_power`=0, `unit_at_home`=1, `pre(pour_dml)`=990) | `machine_state`=3, `valve_hot_water`=1 | 승인 · 담당자 · 2026-12-24 |
| brew-S3007 | 1잔 아메리카노 온수가 120mL가 되었고 유닛은 이미 원위치 → 준비로 표시한다 (`tank_present`=1, `tray_present`=1, `grounds_present`=1, `tray_full`=0, `boiler_temp_dc`=930, `unit_at_press`=0, `pre(unit_motor)`=0, `pre(service_state)`=0, `pre(phase)`=Return, `pre(pour)`=Pour, `pre(two_cup)`=0, `pre(drink_type)`=2, `pre(dry_ms)`=0, `pre(pour_ms)`=5000, `pre(valve_hot_water)`=1, `flow_dml`=10, `pre(off_pending)`=0, `btn_power`=0, `unit_at_home`=1, `pre(pour_dml)`=1190) | `machine_state`=2, `valve_hot_water`=0, `drink_type`=0 | 승인 · 담당자 · 2026-12-24 |
| brew-S3008 | 1잔 아메리카노 온수가 50mL 나왔을 때 물받이가 빠짐 → 온수를 멈추고 기다린다 (`tank_present`=1, `tray_present`=0, `grounds_present`=1, `tray_full`=0, `boiler_temp_dc`=930, `unit_at_press`=0, `pre(unit_motor)`=0, `pre(service_state)`=0, `pre(phase)`=Return, `pre(pour)`=Pour, `pre(two_cup)`=0, `pre(drink_type)`=2, `pre(dry_ms)`=0, `pre(pour_ms)`=5000, `pre(valve_hot_water)`=1, `flow_dml`=10, `pre(off_pending)`=0, `btn_power`=0, `unit_at_home`=1, `pre(pour_dml)`=490) | `machine_state`=3, `valve_hot_water`=0, `pour_dml`=500 | 승인 · 담당자 · 2026-12-24 |
| brew-S3009 | 1잔 아메리카노 온수를 50mL에서 멈췄다가 물받이를 다시 끼움 → 50mL부터 이어서 내보낸다 (`tank_present`=1, `tray_present`=1, `grounds_present`=1, `tray_full`=0, `boiler_temp_dc`=930, `unit_at_press`=0, `pre(unit_motor)`=0, `pre(service_state)`=0, `pre(phase)`=Return, `pre(pour)`=Pour, `pre(two_cup)`=0, `pre(drink_type)`=2, `pre(dry_ms)`=0, `pre(pour_ms)`=5000, `pre(valve_hot_water)`=0, `flow_dml`=10, `pre(off_pending)`=0, `btn_power`=0, `unit_at_home`=1, `pre(pour_dml)`=500) | `machine_state`=3, `valve_hot_water`=1, `pour_dml`=500 | 승인 · 담당자 · 2026-12-24 |
| brew-S3010 | 아메리카노 온수가 50mL 나왔고 유닛이 돌아오는 중에 물통이 빠짐, 직전 주기에 반대쪽으로 뺀 횟수 0번 → 온수를 취소하고 유닛은 계속 돌아온다 (`tank_present`=0, `tray_present`=1, `grounds_present`=1, `tray_full`=0, `boiler_temp_dc`=930, `unit_at_press`=0, `pre(unit_motor)`=0, `pre(service_state)`=0, `pre(phase)`=Return, `pre(pour)`=Pour, `pre(two_cup)`=0, `pre(drink_type)`=2, `pre(dry_ms)`=0, `pre(pour_ms)`=5000, `pre(valve_hot_water)`=1, `flow_dml`=10, `pre(off_pending)`=0, `btn_power`=0, `unit_at_home`=0, `pre(pour_dml)`=490, `pre(pump_off_ms)`=2000, `pre(move_ms)`=0, `pre(unit_tries)`=0) | `machine_state`=3, `phase`=Return, `pour`=NoPour, `valve_hot_water`=0, `unit_motor`=2 | 확인 필요 |
| brew-S3011 | 온수가 취소된 뒤 물통을 다시 끼웠고 유닛이 돌아오는 중 → 온수를 다시 내보내지 않는다 (`tank_present`=1, `tray_present`=1, `grounds_present`=1, `tray_full`=0, `boiler_temp_dc`=930, `unit_at_press`=0, `pre(unit_motor)`=0, `pre(service_state)`=0, `pre(phase)`=Return, `pre(pour)`=NoPour, `pre(two_cup)`=0, `pre(drink_type)`=0, `pre(dry_ms)`=0, `pre(pour_ms)`=0, `pre(valve_hot_water)`=0, `flow_dml`=10, `pre(off_pending)`=0, `btn_power`=0, `unit_at_home`=0, `pre(move_ms)`=0) | `machine_state`=3, `pour`=NoPour, `valve_hot_water`=0 | 승인 · 담당자 · 2026-12-24 |
| brew-S3012 | 온수가 취소된 뒤 물통을 다시 끼웠고 유닛이 원위치에 옴 → 준비로 표시한다 (`tank_present`=1, `tray_present`=1, `grounds_present`=1, `tray_full`=0, `boiler_temp_dc`=930, `unit_at_press`=0, `pre(unit_motor)`=0, `pre(service_state)`=0, `pre(phase)`=Return, `pre(pour)`=NoPour, `pre(two_cup)`=0, `pre(drink_type)`=0, `pre(dry_ms)`=0, `pre(pour_ms)`=0, `pre(valve_hot_water)`=0, `flow_dml`=10, `pre(off_pending)`=0, `btn_power`=0, `unit_at_home`=1) | `machine_state`=2, `valve_hot_water`=0 | 승인 · 담당자 · 2026-12-24 |
| brew-S1057 | 물받이 끼워짐, 찌꺼기통 끼워짐, 정한 원두 양 10초 분량, 직전에 유닛에 든 원두 9.9초 분량 → 그라인더 회전, 유닛에 든 원두 10초 분량 (`tray_present`=1, `grounds_present`=1, `grind_ms`=10000, `pre(bean_ms)`=9900) | `grinder_on`=1, `bean_ms`=10000 | 확인 필요 |
| brew-S1141 | 물받이 끼워짐, 찌꺼기통 끼워짐, 단계 분쇄, 만드는 잔 수 2잔, 직전에 유닛에 든 원두 9.901초 분량 → 그라인더 회전, 유닛에 든 원두 10초 분량 (`tray_present`=1, `grounds_present`=1, `phase`=Grind, `two_cup`=1, `pre(bean_ms)`=9901) | `grinder_on`=1, `bean_ms`=10000 | 확인 필요 |
| brew-S1142 | 원위치 스위치 0, 찌꺼기통 빠짐, 정한 원두 양 7초 분량, 직전에 유닛에 든 원두 0.1초 분량 → 그라인더 정지, 단계 분쇄, 유닛에 든 원두 0.1초 분량 (`unit_at_home`=0, `grounds_present`=0, `grind_ms`=7000, `pre(bean_ms)`=100) | `grinder_on`=0, `phase`=Grind, `bean_ms`=100 | 확인 필요 |
| brew-S1143 | 원위치 스위치 1, 물통 빠짐, 기기 동작 중, 직전에 단계 분쇄, 직전에 유닛에 든 원두 0.1초 분량 → 그라인더 정지, 단계 원위치로 복귀, 유닛에 든 원두 0.1초 분량 (`unit_at_home`=1, `tank_present`=0, `machine_state`=3, `pre(phase)`=Grind, `pre(bean_ms)`=100) | `grinder_on`=0, `phase`=Return, `bean_ms`=100 | 확인 필요 |
| brew-S1144 | 원위치 스위치 1, 압착 위치 스위치 1, 물통 끼워짐, 직전에 정한 원두 양 5초 분량, 직전에 유닛에 든 원두 5초 분량 → 기기 꺼짐, 단계 만들지 않음 (`unit_at_home`=1, `unit_at_press`=1, `tank_present`=1, `pre(grind_ms)`=5000, `pre(bean_ms)`=5000) | `machine_state`=0, `phase`=Idle | 확인 필요 |
| brew-S1145 | 물통 빠짐, 꺼질 예정, 직전에 정한 원두 양 5초 분량, 직전에 유닛에 든 원두 5초 분량 → 기기 동작 중, 단계 원위치로 복귀 (`tank_present`=0, `off_pending`=1, `pre(grind_ms)`=5000, `pre(bean_ms)`=5000) | `machine_state`=3, `phase`=Return | 확인 필요 |
| brew-S1146 | 찌꺼기통 끼워짐, 농도 다이얼 고장 값 0, 만드는 잔 수 1잔, 아메리카노 온수 추출 끝나기를 기다림, 이번 음료에서 분쇄 안 함, 직전에 정한 원두 양 5초 분량, 직전에 유닛에 든 원두 4.999초 분량 → 기기 동작 중, 그라인더 정지, 단계 분쇄, 정한 원두 양 7초 분량 (`grounds_present`=1, `strength`=0, `two_cup`=0, `pour`=Wait, `cup_ground`=0, `pre(grind_ms)`=5000, `pre(bean_ms)`=4999) | `machine_state`=3, `grinder_on`=0, `phase`=Grind, `grind_ms`=7000 | 확인 필요 |
| brew-S1147 | 원위치 스위치 1, 물통 끼워짐, 물받이 끼워짐, 찌꺼기통 빠짐, 농도 다이얼 고장 값 0, 기기 동작 중, 만드는 잔 수 1잔, 직전에 단계 원위치 대기, 직전에 유닛에 든 원두 0.1초 분량 → 그라인더 정지, 단계 분쇄, 정한 원두 양 7초 분량 (`unit_at_home`=1, `tank_present`=1, `tray_present`=1, `grounds_present`=0, `strength`=0, `machine_state`=3, `two_cup`=0, `pre(phase)`=WaitHome, `pre(bean_ms)`=100) | `grinder_on`=0, `phase`=Grind, `grind_ms`=7000 | 확인 필요 |
| brew-S1148 | 물받이 끼워짐, 찌꺼기통 끼워짐, 단계 경과 60초, 직전에 정한 원두 양 9.902초 분량, 직전에 유닛에 든 원두 9.901초 분량, 직전에 이번 음료에서 분쇄함 → 그라인더 회전, 단계 분쇄, 정한 원두 양 9.902초 분량 (`tray_present`=1, `grounds_present`=1, `phase_ms`=60000, `pre(grind_ms)`=9902, `pre(bean_ms)`=9901, `pre(cup_ground)`=1) | `grinder_on`=1, `phase`=Grind, `grind_ms`=9902 | 확인 필요 |
| brew-S1149 | 원위치 스위치 1, 물통 끼워짐, 물받이 끼워짐, 찌꺼기통 끼워짐, 만드는 잔 수 2잔, 이번 음료에서 분쇄 안 함, 직전에 단계 원위치 대기 → 그라인더 정지, 단계 분쇄, 정한 원두 양 10초 분량 (`unit_at_home`=1, `tank_present`=1, `tray_present`=1, `grounds_present`=1, `two_cup`=1, `cup_ground`=0, `pre(phase)`=WaitHome) | `grinder_on`=0, `phase`=Grind, `grind_ms`=10000 | 확인 필요 |
| brew-S1150 | 추출한 물 20.0mL, 직전에 그라인더 회전, 직전에 단계 경과 0.1초 → 단계 추출, 단계 경과 0.1초 (`water_dml`=200, `pre(grinder_on)`=1, `pre(phase_ms)`=100) | `phase`=Brew, `phase_ms`=100 | 확인 필요 |
| brew-S1151 | 농도 다이얼 1단, 그라인더 회전, 직전에 만드는 잔 수 1잔, 직전에 정한 원두 양 9.902초 분량, 직전에 이번 음료에서 분쇄함 → 단계 분쇄, 만드는 잔 수 1잔, 정한 원두 양 9.902초 분량 (`strength`=1, `grinder_on`=1, `pre(two_cup)`=0, `pre(grind_ms)`=9902, `pre(cup_ground)`=1) | `phase`=Grind, `two_cup`=0, `grind_ms`=9902 | 확인 필요 |
| brew-S1152 | 이번 음료에서 분쇄 안 함, 직전에 단계 분쇄, 직전에 이번 음료에서 분쇄함 → 단계 만들지 않음, 정한 원두 양 0초 분량 (`cup_ground`=0, `pre(phase)`=Grind, `pre(cup_ground)`=1) | `phase`=Idle, `grind_ms`=0 | 확인 필요 |
| brew-S69 | 이번 주기에 전원 버튼 안 눌림, 보일러 87.9℃, 이번 주기 유량 1.0mL, 원위치 스위치 1, 압착 위치 스위치 0, 물통 끼워짐, 물 100mL, 물받이 끼워짐, 물받이 가득 차지 않음, 찌꺼기통 빠짐, 아메리카노 버튼 눌림, 히터 꺼짐, 직전 주기에 커피 단계는 원위치 복귀, 아메리카노 버튼 안 눌려 있었음, 유닛에 든 원두 0초, 지금 헹굼 단계가 된 지 0.1초, 헹군 물 16.0mL, 쓰지 않은 시간 0.1초 → 상태 꺼짐, 온수/스팀 상태 없음, 물 보충 표시를 더 켜 둘 시간 0초, 헹굼 단계는 관계없음 (`btn_power`=0, `boiler_temp_dc`=879, `flow_dml`=10, `unit_at_home`=1, `unit_at_press`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `grounds_present`=0, `btn_americano`=1, `heater_on`=0, `pre(phase)`=Return, `pre(americano_seen)`=0, `pre(bean_ms)`=0, `pre(rinse_ms)`=100, `pre(rinse_dml)`=160, `pre(idle_ms)`=100) | `machine_state`=0, `service_state`=0, `notice_ms`=0, `rinse`=NoRinse | 확인 필요 |
| brew-S79 | 이번 주기에 보일러 109.9℃, 원위치 스위치 1, 압착 위치 스위치 0, 물통 끼워짐, 물 100mL, 물받이 끼워짐, 물받이 가득 차지 않음, 켠 뒤로 커피를 뽑지 않음, 직전 주기에 커피 단계는 원위치 복귀, 유닛에 든 원두 0.001초, 켠 뒤로 커피를 뽑음 → 상태 꺼짐, 온수/스팀 상태 없음, 헹굼 단계는 관계없음 (`boiler_temp_dc`=1099, `unit_at_home`=1, `unit_at_press`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `coffee_made`=0, `pre(phase)`=Return, `pre(bean_ms)`=1, `pre(coffee_made)`=1) | `machine_state`=0, `service_state`=0, `rinse`=NoRinse | 확인 필요 |
| brew-S93 | 이번 주기에 전원 버튼 눌림, 보일러 87.9℃, 원위치 스위치 0, 히터 켜짐, 켠 뒤로 준비가 된 적 없음, 직전 주기에 추출 쪽 물이 멈춘 지 2초, 전원 버튼 안 눌려 있었음, 직전 주기에 고장 번호 없음, 직전 주기에 반대쪽으로 뺀 횟수 0번, 직전 주기에 통을 끼울 때까지 유닛을 멈춰 둠 아님 → 상태 예열 중, 유닛 모터 원위치 방향, 온수/스팀 상태 없음, 커피 단계는 만들지 않음, 헹굼 단계는 관계없음 (`btn_power`=1, `boiler_temp_dc`=879, `unit_at_home`=0, `heater_on`=1, `ready_seen`=0, `pre(pump_off_ms)`=2000, `pre(power_seen)`=0, `pre(fault_code)`=0, `pre(unit_tries)`=0, `pre(unit_hold)`=0) | `machine_state`=1, `unit_motor`=2, `service_state`=0, `phase`=Idle, `rinse`=NoRinse | 확인 필요 |
| brew-S6001 | 보일러 0.0℃, 취소한 커피의 유닛 복귀를 기다림 예, 직전 주기에 상태 동작 중, 직전 주기에 온수·스팀 상태 없음 → 상태 예열 중, 고장 번호 1(온도 센서) (`boiler_temp_dc`=0, `return_wait`=1, `pre(machine_state)`=3, `pre(service_state)`=0) | `machine_state`=1, `fault_code`=1 | 확인 필요 |
| brew-S6002 | 보일러 145.1℃, 취소한 커피의 유닛 복귀를 기다림 예, 직전 주기에 취소한 커피의 유닛 복귀를 기다림 아님 → 상태 예열 중, 고장 번호 2(과열) (`boiler_temp_dc`=1451, `return_wait`=1, `pre(return_wait)`=0) | `machine_state`=1, `fault_code`=2 | 확인 필요 |
| brew-S6003 | 보일러 145.0℃, 취소한 커피의 유닛 복귀를 기다림 예, 직전 주기에 상태 동작 중, 직전 주기에 온수·스팀 상태 없음, 직전 주기에 헹굼 단계 관계없음 → 상태 예열 중, 고장 번호 3(급수 이상) (`boiler_temp_dc`=1450, `return_wait`=1, `pre(machine_state)`=3, `pre(service_state)`=0, `pre(rinse)`=NoRinse) | `machine_state`=1, `fault_code`=3 | 확인 필요 |
| brew-S6004 | 전원 버튼 안 눌림, 보일러 87.9℃, 원위치 스위치 1, 압착 위치 스위치 0, 물통 빠짐, 직전 주기에 온수 밸브 닫힘, 직전 주기에 끝나면 꺼질 예정 아님, 직전 주기에 아메리카노 온수 내보내는 중 → 상태 예열 중, 고장 번호 없음 (`btn_power`=0, `boiler_temp_dc`=879, `unit_at_home`=1, `unit_at_press`=0, `tank_present`=0, `pre(valve_hot_water)`=0, `pre(off_pending)`=0, `pre(pour)`=Pour) | `machine_state`=1, `fault_code`=0 | 확인 필요 |
| brew-S6005 | 원위치 스위치 1, 아메리카노 온수 내보내는 중, 직전 주기에 만드는 잔 수 1잔, 직전 주기에 아메리카노 온수 내보내는 중, 직전 주기에 더한 온수 시간 119.9초 → 상태 동작 중, 고장 번호 없음 (`unit_at_home`=1, `pour`=Pour, `pre(two_cup)`=0, `pre(pour)`=Pour, `pre(pour_ms)`=119900) | `machine_state`=3, `fault_code`=0 | 확인 필요 |
| brew-S6006 | 이번 0.1초 유량 1.0mL, 원위치 스위치 1, 아메리카노 온수 내보내는 중, 직전 주기에 온수 밸브 열림, 직전 주기에 만드는 잔 수 1잔, 직전 주기에 더한 온수 118.9mL, 직전 주기에 더한 온수 시간 119.899초 → 상태 동작 중, 고장 번호 없음 (`flow_dml`=10, `unit_at_home`=1, `pour`=Pour, `pre(valve_hot_water)`=1, `pre(two_cup)`=0, `pre(pour_dml)`=1189, `pre(pour_ms)`=119899) | `machine_state`=3, `fault_code`=0 | 확인 필요 |
| brew-S6007 | 보일러 87.9℃, 원위치 스위치 0, 히터 켜짐, 직전 주기에 상태 동작 중, 직전 주기에 온수·스팀 상태 없음, 직전 주기에 이번 유닛 동작 시간 7.9초, 직전 주기에 유닛 목표 원위치, 직전 주기에 반대쪽으로 뺀 횟수 2번, 직전 주기에 통이 빠져 유닛 멈춤 아님 → 상태 예열 중, 고장 번호 4(유닛 걸림) (`boiler_temp_dc`=879, `unit_at_home`=0, `heater_on`=1, `pre(machine_state)`=3, `pre(service_state)`=0, `pre(move_ms)`=7900, `pre(unit_goal)`=2, `pre(unit_tries)`=2, `pre(unit_paused)`=0) | `machine_state`=1, `fault_code`=4 | 확인 필요 |
| brew-S6008 | 원위치 스위치 1, 물통 있음, 물 보충 표시 켜짐, 쓸 원두의 양 0초, 직전 주기에 단계 원위치 대기 → 상태 예열 중, 단계 만들지 않음 (`unit_at_home`=1, `tank_present`=1, `need_water`=1, `grind_ms`=0, `pre(phase)`=WaitHome) | `machine_state`=1, `phase`=Idle | 확인 필요 |
| brew-S6009 | 보일러 92.0℃, 물통 있음, 물 보충 표시 켜짐, 고장 번호 4(유닛 걸림), 직전 주기에 쓸 원두의 양 5초, 직전 주기에 유닛에 든 원두 5초 분량 → 상태 준비, 단계 만들지 않음 (`boiler_temp_dc`=920, `tank_present`=1, `need_water`=1, `fault_code`=4, `pre(grind_ms)`=5000, `pre(bean_ms)`=5000) | `machine_state`=2, `phase`=Idle | 확인 필요 |
| brew-S6010 | 보일러 93.0℃, 압착 위치 스위치 1, 물통 있음, 물받이 있음, 찌꺼기통 있음, 추출 밸브 닫힘, 물 보충 표시 켜짐, 직전 주기에 단계 압착 위치로 이동 → 상태 준비, 단계 만들지 않음 (`boiler_temp_dc`=930, `unit_at_press`=1, `tank_present`=1, `tray_present`=1, `grounds_present`=1, `valve_brew`=0, `need_water`=1, `pre(phase)`=Press) | `machine_state`=2, `phase`=Idle | 확인 필요 |
| brew-S6011 | 압착 위치 스위치 1, 물통 빠짐, 끝나면 꺼질 예정 예, 직전 주기에 단계 압착 위치로 이동 → 상태 동작 중, 단계 원위치 복귀 (`unit_at_press`=1, `tank_present`=0, `off_pending`=1, `pre(phase)`=Press) | `machine_state`=3, `phase`=Return | 확인 필요 |
| brew-S6012 | 이번 0.1초 유량 1.0mL, 헹굼 단계 켤 때 헹구는 중, 직전 주기에 추출 밸브 열림, 직전 주기에 추출한 물 39.0mL → 상태 동작 중, 단계 만들지 않음 (`flow_dml`=10, `rinse`=StartRinse, `pre(valve_brew)`=1, `pre(water_dml)`=390) | `machine_state`=3, `phase`=Idle | 확인 필요 |
| brew-S6013 | 보일러 88.0℃, 히터 켜짐, 고장 번호 4(유닛 걸림), 직전 주기에 단계 압력 빼기, 직전 주기에 단계 경과 1.9초 → 상태 준비, 단계 만들지 않음 (`boiler_temp_dc`=880, `heater_on`=1, `fault_code`=4, `pre(phase)`=Rest, `pre(phase_ms)`=1900) | `machine_state`=2, `phase`=Idle | 확인 필요 |
| brew-S6014 | 전원 버튼 안 눌림, 보일러 88.0℃, 원위치 스위치 1, 음료 아메리카노, 직전 주기에 끝나면 꺼질 예정 아님, 직전 주기에 만드는 잔 수 1잔, 직전 주기에 아메리카노 온수 내보내는 중, 직전 주기에 더한 온수 시간 119.9초 → 상태 동작 중, 고장 번호 없음 (`btn_power`=0, `boiler_temp_dc`=880, `unit_at_home`=1, `drink_type`=2, `pre(off_pending)`=0, `pre(two_cup)`=0, `pre(pour)`=Pour, `pre(pour_ms)`=119900) | `machine_state`=3, `fault_code`=0 | 확인 필요 |
| brew-S6015 | 전원 버튼 안 눌림, 보일러 88.0℃, 이번 0.1초 유량 1.0mL, 원위치 스위치 1, 아메리카노 온수 내보내는 중, 직전 주기에 온수 밸브 열림, 직전 주기에 끝나면 꺼질 예정 아님, 직전 주기에 만드는 잔 수 1잔, 직전 주기에 더한 온수 118.9mL, 직전 주기에 더한 온수 시간 119.899초 → 상태 동작 중, 고장 번호 없음 (`btn_power`=0, `boiler_temp_dc`=880, `flow_dml`=10, `unit_at_home`=1, `pour`=Pour, `pre(valve_hot_water)`=1, `pre(off_pending)`=0, `pre(two_cup)`=0, `pre(pour_dml)`=1189, `pre(pour_ms)`=119899) | `machine_state`=3, `fault_code`=0 | 확인 필요 |
| brew-S6016 | 전원 버튼 안 눌림, 보일러 88.0℃, 원위치 스위치 1, 압착 위치 스위치 0, 물통 빠짐, 직전 주기에 온수 밸브 닫힘, 직전 주기에 끝나면 꺼질 예정 아님, 직전 주기에 기억한 전원 버튼 안 눌림, 직전 주기에 아메리카노 온수 내보내는 중 → 상태 준비, 고장 번호 없음 (`btn_power`=0, `boiler_temp_dc`=880, `unit_at_home`=1, `unit_at_press`=0, `tank_present`=0, `pre(valve_hot_water)`=0, `pre(off_pending)`=0, `pre(power_seen)`=0, `pre(pour)`=Pour) | `machine_state`=2, `fault_code`=0 | 확인 필요 |
| brew-S6017 | 전원 버튼 안 눌림, 보일러 88.0℃, 원위치 스위치 1, 압착 위치 스위치 1, 물통 빠짐, 직전 주기에 펌프 꺼짐, 직전 주기에 단계 원위치 복귀, 직전 주기에 끝나면 꺼질 예정 아님 → 상태 꺼짐, 고장 번호 없음 (`btn_power`=0, `boiler_temp_dc`=880, `unit_at_home`=1, `unit_at_press`=1, `tank_present`=0, `pre(pump_on)`=0, `pre(phase)`=Return, `pre(off_pending)`=0) | `machine_state`=0, `fault_code`=0 | 확인 필요 |
| brew-S6018 | 보일러 160.1℃, 원위치 스위치 1, 물통 빠짐, 물 모자람 알림 남은 시간 0.001초, 직전 주기에 단계 원위치 복귀 → 상태 예열 중, 고장 번호 1(온도 센서) (`boiler_temp_dc`=1601, `unit_at_home`=1, `tank_present`=0, `notice_ms`=1, `pre(phase)`=Return) | `machine_state`=1, `fault_code`=1 | 확인 필요 |
| brew-S6019 | 보일러 160.0℃, 원위치 스위치 1, 물통 빠짐, 물 모자람 알림 남은 시간 0.001초, 직전 주기에 단계 원위치 복귀 → 상태 예열 중, 고장 번호 2(과열) (`boiler_temp_dc`=1600, `unit_at_home`=1, `tank_present`=0, `notice_ms`=1, `pre(phase)`=Return) | `machine_state`=1, `fault_code`=2 | 확인 필요 |
| brew-S6020 | 보일러 145.0℃, 이번 0.1초 유량 0.0mL, 원위치 스위치 1, 물통 빠짐, 물 모자람 알림 남은 시간 0.001초, 직전 주기에 추출 밸브 닫힘, 직전 주기에 온수·스팀 상태 없음, 직전 주기에 물이 안 흐른 시간 2.9초 → 상태 예열 중, 고장 번호 3(급수 이상) (`boiler_temp_dc`=1450, `flow_dml`=0, `unit_at_home`=1, `tank_present`=0, `notice_ms`=1, `pre(valve_brew)`=0, `pre(service_state)`=0, `pre(dry_ms)`=2900) | `machine_state`=1, `fault_code`=3 | 확인 필요 |
| brew-S6021 | 보일러 87.9℃, 물통 있음, 남은 물 100mL, 물받이 있음, 물받이 가득 참 아님, 찌꺼기통 있음, 확인 버튼 눌림, 히터 켜짐, 온수·스팀 상태 없음, 단계 만들지 않음, 헹굼 단계 관계없음, 직전 주기에 상태 준비, 직전 주기에 반대쪽으로 뺀 횟수 0번, 직전 주기에 기억한 에스프레소 버튼 안 눌림, 직전 주기에 기억한 확인 버튼 안 눌림, 직전 주기에 쌓인 잔 수 5잔 → 상태 예열 중, 고장 번호 없음 (`boiler_temp_dc`=879, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `btn_ack`=1, `heater_on`=1, `service_state`=0, `phase`=Idle, `rinse`=NoRinse, `pre(machine_state)`=2, `pre(unit_tries)`=0, `pre(espresso_seen)`=0, `pre(ack_seen)`=0, `pre(grounds_count)`=5) | `machine_state`=1, `fault_code`=0 | 확인 필요 |
| brew-S6022 | 에스프레소 버튼 눌림, 보일러 87.9℃, 물통 있음, 남은 물 100mL, 물받이 있음, 물받이 가득 참 아님, 찌꺼기통 있음, 확인 버튼 눌림, 히터 켜짐, 온수·스팀 상태 없음, 단계 만들지 않음, 헹굼 단계 관계없음, 직전 주기에 상태 준비, 직전 주기에 반대쪽으로 뺀 횟수 0번, 직전 주기에 기억한 확인 버튼 안 눌림, 직전 주기에 쌓인 잔 수 5잔 → 상태 예열 중, 고장 번호 없음 (`btn_espresso`=1, `boiler_temp_dc`=879, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `btn_ack`=1, `heater_on`=1, `service_state`=0, `phase`=Idle, `rinse`=NoRinse, `pre(machine_state)`=2, `pre(unit_tries)`=0, `pre(ack_seen)`=0, `pre(grounds_count)`=5) | `machine_state`=1, `fault_code`=0 | 확인 필요 |
| brew-S6023 | 전원 버튼 안 눌림, 에스프레소 버튼 눌림, 보일러 87.9℃, 원위치 스위치 0, 스팀 버튼 안 눌림, 물통 빠짐, 남은 물 100mL, 물받이 있음, 물받이 가득 참 아님, 찌꺼기통 있음, 확인 버튼 눌림, 직전 주기에 상태 준비, 직전 주기에 반대쪽으로 뺀 횟수 0번, 직전 주기에 기억한 에스프레소 버튼 안 눌림, 직전 주기에 기억한 확인 버튼 안 눌림, 직전 주기에 쌓인 잔 수 5잔, 직전 주기에 쓰지 않은 시간 0.1초 → 상태 예열 중, 온수·스팀 상태 없음, 고장 번호 없음 (`btn_power`=0, `btn_espresso`=1, `boiler_temp_dc`=879, `unit_at_home`=0, `btn_steam`=0, `tank_present`=0, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `btn_ack`=1, `pre(machine_state)`=2, `pre(unit_tries)`=0, `pre(espresso_seen)`=0, `pre(ack_seen)`=0, `pre(grounds_count)`=5, `pre(idle_ms)`=100) | `machine_state`=1, `service_state`=0, `fault_code`=0 | 확인 필요 |
| brew-S6024 | 전원 버튼 안 눌림, 에스프레소 버튼 눌림, 보일러 87.9℃, 압착 위치 스위치 0, 스팀 버튼 안 눌림, 물통 있음, 남은 물 99mL, 물받이 있음, 물받이 가득 참 아님, 찌꺼기통 있음, 직전 주기에 상태 준비, 직전 주기에 고장 번호 없음, 직전 주기에 반대쪽으로 뺀 횟수 0번, 직전 주기에 기억한 에스프레소 버튼 안 눌림, 직전 주기에 쌓인 잔 수 5잔, 직전 주기에 쓰지 않은 시간 0.1초 → 상태 예열 중, 온수·스팀 상태 없음, 고장 번호 없음 (`btn_power`=0, `btn_espresso`=1, `boiler_temp_dc`=879, `unit_at_press`=0, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=99, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `pre(machine_state)`=2, `pre(fault_code)`=0, `pre(unit_tries)`=0, `pre(espresso_seen)`=0, `pre(grounds_count)`=5, `pre(idle_ms)`=100) | `machine_state`=1, `service_state`=0, `fault_code`=0 | 확인 필요 |
| brew-S6025 | 전원 버튼 안 눌림, 에스프레소 버튼 눌림, 보일러 87.9℃, 압착 위치 스위치 0, 스팀 버튼 안 눌림, 물통 있음, 남은 물 100mL, 물받이 빠짐, 물받이 가득 참 아님, 찌꺼기통 있음, 직전 주기에 상태 준비, 직전 주기에 고장 번호 없음, 직전 주기에 반대쪽으로 뺀 횟수 0번, 직전 주기에 기억한 에스프레소 버튼 안 눌림, 직전 주기에 쌓인 잔 수 5잔, 직전 주기에 쓰지 않은 시간 0.1초 → 상태 예열 중, 온수·스팀 상태 없음, 고장 번호 없음 (`btn_power`=0, `btn_espresso`=1, `boiler_temp_dc`=879, `unit_at_press`=0, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=0, `tray_full`=0, `grounds_present`=1, `pre(machine_state)`=2, `pre(fault_code)`=0, `pre(unit_tries)`=0, `pre(espresso_seen)`=0, `pre(grounds_count)`=5, `pre(idle_ms)`=100) | `machine_state`=1, `service_state`=0, `fault_code`=0 | 확인 필요 |
| brew-S6026 | 전원 버튼 안 눌림, 에스프레소 버튼 눌림, 보일러 87.9℃, 압착 위치 스위치 0, 스팀 버튼 안 눌림, 물통 있음, 남은 물 100mL, 물받이 있음, 물받이 가득 참 예, 찌꺼기통 있음, 직전 주기에 상태 준비, 직전 주기에 고장 번호 없음, 직전 주기에 반대쪽으로 뺀 횟수 0번, 직전 주기에 기억한 에스프레소 버튼 안 눌림, 직전 주기에 쌓인 잔 수 5잔, 직전 주기에 쓰지 않은 시간 0.1초 → 상태 예열 중, 온수·스팀 상태 없음, 고장 번호 없음 (`btn_power`=0, `btn_espresso`=1, `boiler_temp_dc`=879, `unit_at_press`=0, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=1, `grounds_present`=1, `pre(machine_state)`=2, `pre(fault_code)`=0, `pre(unit_tries)`=0, `pre(espresso_seen)`=0, `pre(grounds_count)`=5, `pre(idle_ms)`=100) | `machine_state`=1, `service_state`=0, `fault_code`=0 | 확인 필요 |
| brew-S6027 | 에스프레소 버튼 눌림, 보일러 87.9℃, 물통 있음, 남은 물 100mL, 물받이 있음, 물받이 가득 참 아님, 히터 켜짐, 온수·스팀 상태 없음, 단계 만들지 않음, 헹굼 단계 관계없음, 직전 주기에 상태 준비, 직전 주기에 고장 번호 없음, 직전 주기에 반대쪽으로 뺀 횟수 0번, 직전 주기에 기억한 에스프레소 버튼 안 눌림, 직전 주기에 쌓인 잔 수 5잔 → 상태 예열 중, 고장 번호 없음 (`btn_espresso`=1, `boiler_temp_dc`=879, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `heater_on`=1, `service_state`=0, `phase`=Idle, `rinse`=NoRinse, `pre(machine_state)`=2, `pre(fault_code)`=0, `pre(unit_tries)`=0, `pre(espresso_seen)`=0, `pre(grounds_count)`=5) | `machine_state`=1, `fault_code`=0 | 확인 필요 |
| brew-S6028 | 에스프레소 버튼 눌림, 보일러 87.9℃, 물통 있음, 남은 물 100mL, 물받이 있음, 물받이 가득 참 아님, 찌꺼기통 있음, 확인 버튼 눌림, 히터 켜짐, 온수·스팀 상태 없음, 단계 만들지 않음, 헹굼 단계 관계없음, 직전 주기에 상태 준비, 직전 주기에 반대쪽으로 뺀 횟수 0번, 직전 주기에 기억한 에스프레소 버튼 안 눌림, 직전 주기에 기억한 확인 버튼 안 눌림, 직전 주기에 찌꺼기통이 빠진 시간 4.999초 → 상태 예열 중, 고장 번호 없음 (`btn_espresso`=1, `boiler_temp_dc`=879, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `btn_ack`=1, `heater_on`=1, `service_state`=0, `phase`=Idle, `rinse`=NoRinse, `pre(machine_state)`=2, `pre(unit_tries)`=0, `pre(espresso_seen)`=0, `pre(ack_seen)`=0, `pre(grounds_out_ms)`=4999) | `machine_state`=1, `fault_code`=0 | 확인 필요 |
| brew-S6029 | 에스프레소 버튼 눌림, 보일러 87.9℃, 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 물통 있음, 남은 물 100mL, 물받이 있음, 물받이 가득 참 아님, 찌꺼기통 있음, 확인 버튼 안 눌림, 히터 켜짐, 직전 주기에 상태 준비, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 기억한 에스프레소 버튼 안 눌림, 직전 주기에 쌓인 잔 수 5잔 → 상태 예열 중, 온수·스팀 상태 없음, 고장 번호 4(유닛 걸림) (`btn_espresso`=1, `boiler_temp_dc`=879, `btn_hot_water`=0, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `btn_ack`=0, `heater_on`=1, `pre(machine_state)`=2, `pre(fault_code)`=4, `pre(espresso_seen)`=0, `pre(grounds_count)`=5) | `machine_state`=1, `service_state`=0, `fault_code`=4 | 확인 필요 |
| brew-S6030 | 압착 위치 스위치 1, 남은 물 100mL, 단계 원위치 대기, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 기억한 전원 버튼 안 눌림 → 상태 동작 중, 온수·스팀 상태 없음, 고장 번호 없음 (`unit_at_press`=1, `tank_level_ml`=100, `phase`=WaitHome, `pre(fault_code)`=4, `pre(power_seen)`=0) | `machine_state`=3, `service_state`=0, `fault_code`=0 | 확인 필요 |
| brew-S6031 | 전원 버튼 눌림, 남은 물 100mL, 단계 원위치 대기, 직전 주기에 상태 준비 → 상태 동작 중, 온수·스팀 상태 없음, 고장 번호 없음 (`btn_power`=1, `tank_level_ml`=100, `phase`=WaitHome, `pre(machine_state)`=2) | `machine_state`=3, `service_state`=0, `fault_code`=0 | 확인 필요 |
| brew-S6032 | 전원 버튼 안 눌림, 에스프레소 버튼 눌림, 보일러 87.9℃, 원위치 스위치 1, 압착 위치 스위치 1, 물통 있음, 남은 물 100mL, 물받이 있음, 물받이 가득 참 아님, 찌꺼기통 있음, 직전 주기에 상태 준비, 직전 주기에 비우기 표시 꺼짐, 직전 주기에 고장 번호 없음, 직전 주기에 기억한 에스프레소 버튼 안 눌림 → 상태 꺼짐, 온수·스팀 상태 없음, 고장 번호 없음 (`btn_power`=0, `btn_espresso`=1, `boiler_temp_dc`=879, `unit_at_home`=1, `unit_at_press`=1, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `pre(machine_state)`=2, `pre(need_grounds)`=0, `pre(fault_code)`=0, `pre(espresso_seen)`=0) | `machine_state`=0, `service_state`=0, `fault_code`=0 | 확인 필요 |
| brew-S6033 | 에스프레소 버튼 눌림, 아메리카노 버튼 눌림, 직전 주기에 상태 꺼짐, 직전 주기에 기억한 에스프레소 버튼 눌림, 직전 주기에 기억한 아메리카노 버튼 눌림 → 단계 만들지 않음 (`btn_espresso`=1, `btn_americano`=1, `pre(machine_state)`=0, `pre(espresso_seen)`=1, `pre(americano_seen)`=1) | `phase`=Idle | 확인 필요 |
| brew-S6034 | 전원 버튼 안 눌림, 보일러 87.9℃, 원위치 스위치 1, 물받이 빠짐, 단계 압착 위치로 이동, 직전 주기에 반대쪽으로 빼는 중 아님, 직전 주기에 통이 빠져 유닛 멈춤 예, 직전 주기에 끝나면 꺼질 예정 아님, 직전 주기에 아메리카노 온수 없음 → 상태 동작 중, 유닛 모터 정지, 고장 번호 없음, 유닛 목표 압착 위치, 반대쪽으로 빼는 중 아님, 통이 빠져 유닛 멈춤 예 (`btn_power`=0, `boiler_temp_dc`=879, `unit_at_home`=1, `tray_present`=0, `phase`=Press, `pre(unit_back)`=0, `pre(unit_paused)`=1, `pre(off_pending)`=0, `pre(pour)`=NoPour) | `machine_state`=3, `unit_motor`=0, `fault_code`=0, `unit_goal`=1, `unit_back`=0, `unit_paused`=1 | 확인 필요 |
| brew-S6035 | 전원 버튼 안 눌림, 보일러 87.9℃, 원위치 스위치 1, 아메리카노 온수 내보내는 중, 직전 주기에 끝나면 꺼질 예정 아님, 직전 주기에 만드는 잔 수 1잔, 직전 주기에 아메리카노 온수 내보내는 중, 직전 주기에 더한 온수 시간 119.901초 → 상태 동작 중, 고장 번호 없음 (`btn_power`=0, `boiler_temp_dc`=879, `unit_at_home`=1, `pour`=Pour, `pre(off_pending)`=0, `pre(two_cup)`=0, `pre(pour)`=Pour, `pre(pour_ms)`=119901) | `machine_state`=3, `fault_code`=0 | 확인 필요 |
| brew-S6036 | 보일러 87.9℃, 이번 0.1초 유량 1.0mL, 원위치 스위치 1, 물통 있음, 히터 켜짐, 단계 경과 0초, 직전 주기에 온수 밸브 열림, 직전 주기에 기억한 전원 버튼 안 눌림, 직전 주기에 더한 온수 119.0mL, 직전 주기에 더한 온수 시간 0.1초, 직전 주기에 켠 뒤로 커피를 뽑음 아님 → 상태 예열 중, 고장 번호 없음 (`boiler_temp_dc`=879, `flow_dml`=10, `unit_at_home`=1, `tank_present`=1, `heater_on`=1, `phase_ms`=0, `pre(valve_hot_water)`=1, `pre(power_seen)`=0, `pre(pour_dml)`=1190, `pre(pour_ms)`=100, `pre(coffee_made)`=0) | `machine_state`=1, `fault_code`=0 | 확인 필요 |
| brew-S6037 | 전원 버튼 안 눌림, 보일러 87.9℃, 이번 0.1초 유량 1.0mL, 원위치 스위치 1, 아메리카노 온수 내보내는 중, 직전 주기에 온수 밸브 열림, 직전 주기에 끝나면 꺼질 예정 아님, 직전 주기에 만드는 잔 수 1잔, 직전 주기에 더한 온수 118.9mL, 직전 주기에 더한 온수 시간 119.899초 → 상태 동작 중, 고장 번호 없음 (`btn_power`=0, `boiler_temp_dc`=879, `flow_dml`=10, `unit_at_home`=1, `pour`=Pour, `pre(valve_hot_water)`=1, `pre(off_pending)`=0, `pre(two_cup)`=0, `pre(pour_dml)`=1189, `pre(pour_ms)`=119899) | `machine_state`=3, `fault_code`=0 | 확인 필요 |
| brew-S6038 | 보일러 87.9℃, 원위치 스위치 1, 물통 있음, 히터 켜짐, 단계 경과 0초, 헹굼 단계 관계없음, 직전 주기에 아메리카노 온수 내보내는 중, 직전 주기에 더한 온수 10.0mL, 직전 주기에 더한 온수 시간 119.9초 → 상태 예열 중, 고장 번호 없음 (`boiler_temp_dc`=879, `unit_at_home`=1, `tank_present`=1, `heater_on`=1, `phase_ms`=0, `rinse`=NoRinse, `pre(pour)`=Pour, `pre(pour_dml)`=100, `pre(pour_ms)`=119900) | `machine_state`=1, `fault_code`=0 | 확인 필요 |
| brew-S6039 | 전원 버튼 안 눌림, 보일러 87.9℃, 원위치 스위치 1, 압착 위치 스위치 1, 물통 빠짐, 직전 주기에 펌프 꺼짐, 직전 주기에 단계 원위치 복귀, 직전 주기에 끝나면 꺼질 예정 아님 → 상태 꺼짐, 고장 번호 없음 (`btn_power`=0, `boiler_temp_dc`=879, `unit_at_home`=1, `unit_at_press`=1, `tank_present`=0, `pre(pump_on)`=0, `pre(phase)`=Return, `pre(off_pending)`=0) | `machine_state`=0, `fault_code`=0 | 확인 필요 |
| brew-S6040 | 보일러 0.0℃, 원위치 스위치 1, 물통 빠짐, 물 보충 표시 켜짐, 직전 주기에 단계 원위치 복귀 → 상태 예열 중, 고장 번호 1(온도 센서) (`boiler_temp_dc`=0, `unit_at_home`=1, `tank_present`=0, `need_water`=1, `pre(phase)`=Return) | `machine_state`=1, `fault_code`=1 | 확인 필요 |
| brew-S6041 | 보일러 0.1℃, 이번 0.1초 유량 0.0mL, 원위치 스위치 1, 물통 빠짐, 물 보충 표시 켜짐, 직전 주기에 추출 밸브 닫힘, 직전 주기에 온수·스팀 상태 없음, 직전 주기에 물이 안 흐른 시간 2.9초 → 상태 예열 중, 고장 번호 3(급수 이상) (`boiler_temp_dc`=1, `flow_dml`=0, `unit_at_home`=1, `tank_present`=0, `need_water`=1, `pre(valve_brew)`=0, `pre(service_state)`=0, `pre(dry_ms)`=2900) | `machine_state`=1, `fault_code`=3 | 확인 필요 |
| brew-S6042 | 원위치 스위치 1, 물받이 있음, 찌꺼기통 있음, 반대쪽으로 뺀 횟수 1번, 직전 주기에 반대쪽으로 빼는 중 예, 직전 주기에 통이 빠져 유닛 멈춤 예, 직전 주기에 끝나면 꺼질 예정 예, 직전 주기에 아메리카노 온수 없음, 직전 주기에 켠 뒤로 커피를 뽑음 아님 → 상태 동작 중, 유닛 모터 정지, 유닛 목표 압착 위치, 반대쪽으로 빼는 중 예, 통이 빠져 유닛 멈춤 아님 (`unit_at_home`=1, `tray_present`=1, `grounds_present`=1, `unit_tries`=1, `pre(unit_back)`=1, `pre(unit_paused)`=1, `pre(off_pending)`=1, `pre(pour)`=NoPour, `pre(coffee_made)`=0) | `machine_state`=3, `unit_motor`=0, `unit_goal`=1, `unit_back`=1, `unit_paused`=0 | 확인 필요 |
| brew-S6043 | 원위치 스위치 1, 히터 켜짐, 직전 주기에 끝나면 꺼질 예정 예, 직전 주기에 만드는 잔 수 1잔, 직전 주기에 아메리카노 온수 내보내는 중, 직전 주기에 더한 온수 시간 119.901초, 직전 주기에 켠 뒤로 커피를 뽑음 아님 → 상태 동작 중 (`unit_at_home`=1, `heater_on`=1, `pre(off_pending)`=1, `pre(two_cup)`=0, `pre(pour)`=Pour, `pre(pour_ms)`=119901, `pre(coffee_made)`=0) | `machine_state`=3 | 확인 필요 |
| brew-S6044 | 이번 0.1초 유량 1.0mL, 원위치 스위치 1, 히터 켜짐, 직전 주기에 온수 밸브 열림, 직전 주기에 끝나면 꺼질 예정 예, 직전 주기에 만드는 잔 수 1잔, 직전 주기에 더한 온수 118.9mL, 직전 주기에 더한 온수 시간 119.899초, 직전 주기에 켠 뒤로 커피를 뽑음 아님 → 상태 동작 중 (`flow_dml`=10, `unit_at_home`=1, `heater_on`=1, `pre(valve_hot_water)`=1, `pre(off_pending)`=1, `pre(two_cup)`=0, `pre(pour_dml)`=1189, `pre(pour_ms)`=119899, `pre(coffee_made)`=0) | `machine_state`=3 | 확인 필요 |
| brew-S6045 | 원위치 스위치 1, 물통 빠짐, 직전 주기에 온수 밸브 닫힘, 직전 주기에 끝나면 꺼질 예정 예, 직전 주기에 유닛에 든 원두 0.001초 분량, 직전 주기에 아메리카노 온수 내보내는 중, 직전 주기에 켠 뒤로 커피를 뽑음 예 → 상태 꺼짐 (`unit_at_home`=1, `tank_present`=0, `pre(valve_hot_water)`=0, `pre(off_pending)`=1, `pre(bean_ms)`=1, `pre(pour)`=Pour, `pre(coffee_made)`=1) | `machine_state`=0 | 확인 필요 |
| brew-S6046 | 원위치 스위치 0, 물받이 있음, 찌꺼기통 있음, 단계 압착 위치로 이동, 반대쪽으로 뺀 횟수 1번, 직전 주기에 반대쪽으로 뺀 횟수 0번 → 유닛 모터 원위치 방향, 유닛 목표 압착 위치, 반대쪽으로 빼는 중 예, 통이 빠져 유닛 멈춤 아님 (`unit_at_home`=0, `tray_present`=1, `grounds_present`=1, `phase`=Press, `unit_tries`=1, `pre(unit_tries)`=0) | `unit_motor`=2, `unit_goal`=1, `unit_back`=1, `unit_paused`=0 | 확인 필요 |
| brew-S6047 | 압착 위치 스위치 0, 물통 빠짐, 물받이 있음, 찌꺼기통 있음, 반대쪽으로 뺀 횟수 1번, 직전 주기에 반대쪽으로 뺀 횟수 0번 → 유닛 모터 압착 방향, 유닛 목표 원위치, 반대쪽으로 빼는 중 예, 통이 빠져 유닛 멈춤 아님 (`unit_at_press`=0, `tank_present`=0, `tray_present`=1, `grounds_present`=1, `unit_tries`=1, `pre(unit_tries)`=0) | `unit_motor`=1, `unit_goal`=2, `unit_back`=1, `unit_paused`=0 | 확인 필요 |
| brew-S6048 | 압착 위치 스위치 1, 단계 만들지 않음, 반대쪽으로 뺀 횟수 1번, 직전 주기에 반대쪽으로 뺀 횟수 0번 → 유닛 모터 정지, 유닛 목표 원위치, 반대쪽으로 빼는 중 예, 통이 빠져 유닛 멈춤 아님 (`unit_at_press`=1, `phase`=Idle, `unit_tries`=1, `pre(unit_tries)`=0) | `unit_motor`=0, `unit_goal`=2, `unit_back`=1, `unit_paused`=0 | 확인 필요 |
| brew-S6049 | 유닛 모터 압착 방향, 통이 빠져 유닛 멈춤 예 → 이렇게 되면 안 됨 (`unit_motor`=1, `unit_paused`=1) | 허용 안 됨 | 확인 필요 |
| brew-S6050 | 압착 위치 스위치 1, 찌꺼기통 빠짐, 단계 원위치 복귀, 직전 주기에 이번 유닛 동작 시간 7.899초, 직전 주기에 추출이 멈춘 시간 2초 → 유닛 모터 정지, 유닛 목표 원위치, 반대쪽으로 빼는 중 아님, 통이 빠져 유닛 멈춤 예 (`unit_at_press`=1, `grounds_present`=0, `phase`=Return, `pre(move_ms)`=7899, `pre(pump_off_ms)`=2000) | `unit_motor`=0, `unit_goal`=2, `unit_back`=0, `unit_paused`=1 | 확인 필요 |
| brew-S6051 | 원위치 스위치 0, 압착 위치 스위치 0, 물받이 있음, 찌꺼기통 있음, 단계 원위치 복귀, 직전 주기에 이번 유닛 동작 시간 7.9초, 직전 주기에 유닛 목표 원위치, 직전 주기에 통이 빠져 유닛 멈춤 아님, 직전 주기에 추출이 멈춘 시간 2초 → 유닛 모터 압착 방향, 유닛 목표 원위치, 반대쪽으로 빼는 중 예, 통이 빠져 유닛 멈춤 아님 (`unit_at_home`=0, `unit_at_press`=0, `tray_present`=1, `grounds_present`=1, `phase`=Return, `pre(move_ms)`=7900, `pre(unit_goal)`=2, `pre(unit_paused)`=0, `pre(pump_off_ms)`=2000) | `unit_motor`=1, `unit_goal`=2, `unit_back`=1, `unit_paused`=0 | 확인 필요 |
| brew-S6052 | 원위치 스위치 0, 물받이 있음, 찌꺼기통 있음, 단계 압착 위치로 이동, 직전 주기에 이번 유닛 동작 시간 7.9초, 직전 주기에 유닛 목표 압착 위치, 직전 주기에 통이 빠져 유닛 멈춤 아님 → 유닛 모터 원위치 방향, 유닛 목표 압착 위치, 반대쪽으로 빼는 중 예, 통이 빠져 유닛 멈춤 아님 (`unit_at_home`=0, `tray_present`=1, `grounds_present`=1, `phase`=Press, `pre(move_ms)`=7900, `pre(unit_goal)`=1, `pre(unit_paused)`=0) | `unit_motor`=2, `unit_goal`=1, `unit_back`=1, `unit_paused`=0 | 확인 필요 |
| brew-S6053 | 원위치 스위치 0, 압착 위치 스위치 0, 물받이 있음, 찌꺼기통 있음, 단계 압착 위치로 이동, 직전 주기에 이번 유닛 동작 시간 0.999초, 직전 주기에 반대쪽으로 빼는 중 아님 → 유닛 모터 압착 방향, 유닛 목표 압착 위치, 반대쪽으로 빼는 중 아님, 통이 빠져 유닛 멈춤 아님 (`unit_at_home`=0, `unit_at_press`=0, `tray_present`=1, `grounds_present`=1, `phase`=Press, `pre(move_ms)`=999, `pre(unit_back)`=0) | `unit_motor`=1, `unit_goal`=1, `unit_back`=0, `unit_paused`=0 | 확인 필요 |
| brew-S6054 | 유닛 모터 원위치 방향, 통이 빠져 유닛 멈춤 예 → 이렇게 되면 안 됨 (`unit_motor`=2, `unit_paused`=1) | 허용 안 됨 | 확인 필요 |
| brew-S6055 | 단계 만들지 않음, 직전 주기에 온수 밸브 닫힘, 직전 주기에 아메리카노 온수 내보내는 중, 직전 주기에 더한 온수 10.0mL, 직전 주기에 더한 온수 시간 0.1초 → 아메리카노 온수 없음, 더한 온수 0.0mL, 더한 온수 시간 0초 (`phase`=Idle, `pre(valve_hot_water)`=0, `pre(pour)`=Pour, `pre(pour_dml)`=100, `pre(pour_ms)`=100) | `pour`=NoPour, `pour_dml`=0, `pour_ms`=0 | 확인 필요 |
| brew-S6056 | 더한 온수 10.0mL, 직전 주기에 만드는 잔 수 1잔, 직전 주기에 더한 온수 시간 119.9초 → 단계 원위치 복귀, 아메리카노 온수 내보내는 중 (`pour_dml`=100, `pre(two_cup)`=0, `pre(pour_ms)`=119900) | `phase`=Return, `pour`=Pour | 확인 필요 |
| brew-S6057 | 이번 0.1초 유량 1.0mL, 원위치 스위치 1, 상태 동작 중, 온수·스팀 상태 없음, 헹굼 단계 관계없음, 직전 주기에 온수 밸브 열림, 직전 주기에 만드는 잔 수 1잔, 직전 주기에 더한 온수 118.9mL, 직전 주기에 더한 온수 시간 119.899초 → 단계 원위치 복귀, 아메리카노 온수 내보내는 중 (`flow_dml`=10, `unit_at_home`=1, `machine_state`=3, `service_state`=0, `rinse`=NoRinse, `pre(valve_hot_water)`=1, `pre(two_cup)`=0, `pre(pour_dml)`=1189, `pre(pour_ms)`=119899) | `phase`=Return, `pour`=Pour | 확인 필요 |
| brew-S6058 | 에스프레소 버튼 안 눌림, 물통 있음, 남은 물 160mL, 물받이 있음, 물받이 가득 참 아님, 찌꺼기통 있음, 아메리카노 버튼 눌림, 2잔 스위치 꺼짐, 헹굼 단계 켤 때 헹굼을 기다림, 직전 주기에 기억한 아메리카노 버튼 안 눌림, 직전 주기에 쌓인 잔 수 5잔 → 상태 예열 중, 온수·스팀 상태 없음, 고장 번호 없음 (`btn_espresso`=0, `tank_present`=1, `tank_level_ml`=160, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `btn_americano`=1, `two_cup_sw`=0, `rinse`=StartWait, `pre(americano_seen)`=0, `pre(grounds_count)`=5) | `machine_state`=1, `service_state`=0, `fault_code`=0 | 확인 필요 |
| brew-S6059 | 보일러 87.9℃, 물통 있음, 남은 물 160mL, 물받이 있음, 물받이 가득 참 아님, 찌꺼기통 있음, 2잔 스위치 꺼짐, 확인 버튼 눌림, 히터 켜짐, 온수·스팀 상태 없음, 단계 만들지 않음, 헹굼 단계 관계없음, 직전 주기에 상태 준비, 직전 주기에 반대쪽으로 뺀 횟수 0번, 직전 주기에 기억한 확인 버튼 안 눌림, 직전 주기에 기억한 아메리카노 버튼 안 눌림, 직전 주기에 쌓인 잔 수 5잔 → 상태 예열 중, 고장 번호 없음 (`boiler_temp_dc`=879, `tank_present`=1, `tank_level_ml`=160, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `two_cup_sw`=0, `btn_ack`=1, `heater_on`=1, `service_state`=0, `phase`=Idle, `rinse`=NoRinse, `pre(machine_state)`=2, `pre(unit_tries)`=0, `pre(ack_seen)`=0, `pre(americano_seen)`=0, `pre(grounds_count)`=5) | `machine_state`=1, `fault_code`=0 | 확인 필요 |
| brew-S6060 | 보일러 87.9℃, 물통 있음, 남은 물 160mL, 물받이 있음, 물받이 가득 참 아님, 찌꺼기통 있음, 아메리카노 버튼 눌림, 2잔 스위치 꺼짐, 확인 버튼 눌림, 히터 켜짐, 온수·스팀 상태 없음, 단계 만들지 않음, 헹굼 단계 관계없음, 직전 주기에 상태 준비, 직전 주기에 이번 유닛 동작 시간 0.999초, 직전 주기에 기억한 확인 버튼 안 눌림, 직전 주기에 쌓인 잔 수 5잔 → 상태 예열 중, 고장 번호 없음 (`boiler_temp_dc`=879, `tank_present`=1, `tank_level_ml`=160, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `btn_americano`=1, `two_cup_sw`=0, `btn_ack`=1, `heater_on`=1, `service_state`=0, `phase`=Idle, `rinse`=NoRinse, `pre(machine_state)`=2, `pre(move_ms)`=999, `pre(ack_seen)`=0, `pre(grounds_count)`=5) | `machine_state`=1, `fault_code`=0 | 확인 필요 |
| brew-S6061 | 전원 버튼 안 눌림, 에스프레소 버튼 안 눌림, 보일러 87.9℃, 원위치 스위치 0, 스팀 버튼 안 눌림, 물통 빠짐, 남은 물 100mL, 물받이 있음, 물받이 가득 참 아님, 찌꺼기통 있음, 아메리카노 버튼 눌림, 확인 버튼 눌림, 직전 주기에 상태 준비, 직전 주기에 이번 유닛 동작 시간 0.999초, 직전 주기에 기억한 확인 버튼 안 눌림, 직전 주기에 기억한 아메리카노 버튼 안 눌림, 직전 주기에 쌓인 잔 수 5잔, 직전 주기에 쓰지 않은 시간 0.1초 → 상태 예열 중, 온수·스팀 상태 없음, 고장 번호 없음 (`btn_power`=0, `btn_espresso`=0, `boiler_temp_dc`=879, `unit_at_home`=0, `btn_steam`=0, `tank_present`=0, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `btn_americano`=1, `btn_ack`=1, `pre(machine_state)`=2, `pre(move_ms)`=999, `pre(ack_seen)`=0, `pre(americano_seen)`=0, `pre(grounds_count)`=5, `pre(idle_ms)`=100) | `machine_state`=1, `service_state`=0, `fault_code`=0 | 확인 필요 |
| brew-S6062 | 전원 버튼 안 눌림, 에스프레소 버튼 안 눌림, 보일러 87.9℃, 압착 위치 스위치 0, 스팀 버튼 안 눌림, 물통 있음, 남은 물 99mL, 물받이 있음, 물받이 가득 참 아님, 찌꺼기통 있음, 아메리카노 버튼 눌림, 확인 버튼 눌림, 직전 주기에 상태 준비, 직전 주기에 이번 유닛 동작 시간 0.999초, 직전 주기에 기억한 확인 버튼 안 눌림, 직전 주기에 기억한 아메리카노 버튼 안 눌림, 직전 주기에 쌓인 잔 수 5잔, 직전 주기에 쓰지 않은 시간 0.1초 → 상태 예열 중, 온수·스팀 상태 없음, 고장 번호 없음 (`btn_power`=0, `btn_espresso`=0, `boiler_temp_dc`=879, `unit_at_press`=0, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=99, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `btn_americano`=1, `btn_ack`=1, `pre(machine_state)`=2, `pre(move_ms)`=999, `pre(ack_seen)`=0, `pre(americano_seen)`=0, `pre(grounds_count)`=5, `pre(idle_ms)`=100) | `machine_state`=1, `service_state`=0, `fault_code`=0 | 확인 필요 |
| brew-S6063 | 보일러 87.9℃, 물통 있음, 남은 물 159mL, 물받이 있음, 물받이 가득 참 아님, 찌꺼기통 있음, 아메리카노 버튼 눌림, 2잔 스위치 꺼짐, 확인 버튼 눌림, 히터 켜짐, 온수·스팀 상태 없음, 단계 만들지 않음, 헹굼 단계 관계없음, 직전 주기에 상태 준비, 직전 주기에 이번 유닛 동작 시간 0.999초, 직전 주기에 기억한 확인 버튼 안 눌림, 직전 주기에 기억한 아메리카노 버튼 안 눌림, 직전 주기에 쌓인 잔 수 5잔 → 상태 예열 중, 고장 번호 없음 (`boiler_temp_dc`=879, `tank_present`=1, `tank_level_ml`=159, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `btn_americano`=1, `two_cup_sw`=0, `btn_ack`=1, `heater_on`=1, `service_state`=0, `phase`=Idle, `rinse`=NoRinse, `pre(machine_state)`=2, `pre(move_ms)`=999, `pre(ack_seen)`=0, `pre(americano_seen)`=0, `pre(grounds_count)`=5) | `machine_state`=1, `fault_code`=0 | 확인 필요 |
| brew-S6064 | 전원 버튼 안 눌림, 에스프레소 버튼 안 눌림, 보일러 87.9℃, 스팀 버튼 안 눌림, 물통 있음, 남은 물 160mL, 물받이 빠짐, 물받이 가득 참 아님, 찌꺼기통 있음, 아메리카노 버튼 눌림, 확인 버튼 눌림, 물 모자람 알림 남은 시간 2.567초, 직전 주기에 상태 준비, 직전 주기에 이번 유닛 동작 시간 0.999초, 직전 주기에 기억한 확인 버튼 안 눌림, 직전 주기에 기억한 아메리카노 버튼 안 눌림, 직전 주기에 쌓인 잔 수 5잔, 직전 주기에 쓰지 않은 시간 0.1초 → 상태 예열 중, 온수·스팀 상태 없음, 고장 번호 없음 (`btn_power`=0, `btn_espresso`=0, `boiler_temp_dc`=879, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=160, `tray_present`=0, `tray_full`=0, `grounds_present`=1, `btn_americano`=1, `btn_ack`=1, `notice_ms`=2567, `pre(machine_state)`=2, `pre(move_ms)`=999, `pre(ack_seen)`=0, `pre(americano_seen)`=0, `pre(grounds_count)`=5, `pre(idle_ms)`=100) | `machine_state`=1, `service_state`=0, `fault_code`=0 | 확인 필요 |
| brew-S6065 | 전원 버튼 안 눌림, 에스프레소 버튼 안 눌림, 보일러 87.9℃, 압착 위치 스위치 0, 스팀 버튼 안 눌림, 물받이 있음, 물받이 가득 참 예, 찌꺼기통 있음, 아메리카노 버튼 눌림, 확인 버튼 눌림, 물 보충 표시 꺼짐, 직전 주기에 상태 준비, 직전 주기에 이번 유닛 동작 시간 0.999초, 직전 주기에 기억한 확인 버튼 안 눌림, 직전 주기에 기억한 아메리카노 버튼 안 눌림, 직전 주기에 쌓인 잔 수 5잔, 직전 주기에 쓰지 않은 시간 0.1초 → 상태 예열 중, 온수·스팀 상태 없음, 고장 번호 없음 (`btn_power`=0, `btn_espresso`=0, `boiler_temp_dc`=879, `unit_at_press`=0, `btn_steam`=0, `tray_present`=1, `tray_full`=1, `grounds_present`=1, `btn_americano`=1, `btn_ack`=1, `need_water`=0, `pre(machine_state)`=2, `pre(move_ms)`=999, `pre(ack_seen)`=0, `pre(americano_seen)`=0, `pre(grounds_count)`=5, `pre(idle_ms)`=100) | `machine_state`=1, `service_state`=0, `fault_code`=0 | 확인 필요 |
| brew-S6066 | 전원 버튼 안 눌림, 에스프레소 버튼 안 눌림, 보일러 87.9℃, 압착 위치 스위치 0, 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 물받이 있음, 물받이 가득 참 아님, 찌꺼기통 빠짐, 아메리카노 버튼 눌림, 확인 버튼 눌림, 물 보충 표시 꺼짐, 직전 주기에 상태 준비, 직전 주기에 이번 유닛 동작 시간 0.999초, 직전 주기에 기억한 확인 버튼 안 눌림, 직전 주기에 기억한 아메리카노 버튼 안 눌림, 직전 주기에 쌓인 잔 수 5잔, 직전 주기에 쓰지 않은 시간 0.1초 → 상태 예열 중, 온수·스팀 상태 없음, 고장 번호 없음 (`btn_power`=0, `btn_espresso`=0, `boiler_temp_dc`=879, `unit_at_press`=0, `btn_hot_water`=0, `btn_steam`=0, `tray_present`=1, `tray_full`=0, `grounds_present`=0, `btn_americano`=1, `btn_ack`=1, `need_water`=0, `pre(machine_state)`=2, `pre(move_ms)`=999, `pre(ack_seen)`=0, `pre(americano_seen)`=0, `pre(grounds_count)`=5, `pre(idle_ms)`=100) | `machine_state`=1, `service_state`=0, `fault_code`=0 | 확인 필요 |
| brew-S6067 | 전원 버튼 눌림, 압착 위치 스위치 1, 히터 켜짐, 음료 아메리카노, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 온수·스팀 상태 경과 299.901초, 직전 주기에 쌓인 잔 수 9잔, 직전 주기에 찌꺼기통이 빠진 시간 0.1초 → 상태 동작 중, 온수·스팀 상태 없음, 고장 번호 없음 (`btn_power`=1, `unit_at_press`=1, `heater_on`=1, `drink_type`=2, `pre(fault_code)`=4, `pre(service_ms)`=299901, `pre(grounds_count)`=9, `pre(grounds_out_ms)`=100) | `machine_state`=3, `service_state`=0, `fault_code`=0 | 확인 필요 |
| brew-S6068 | 전원 버튼 안 눌림, 에스프레소 버튼 안 눌림, 보일러 87.9℃, 원위치 스위치 0, 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 찌꺼기통 있음, 아메리카노 버튼 눌림, 물 보충 표시 꺼짐, 물받이 표시 꺼짐, 직전 주기에 상태 준비, 직전 주기에 고장 번호 없음, 직전 주기에 이번 유닛 동작 시간 0.999초, 직전 주기에 기억한 아메리카노 버튼 안 눌림, 직전 주기에 쌓인 잔 수 10잔, 직전 주기에 찌꺼기통이 빠진 시간 4.999초, 직전 주기에 쓰지 않은 시간 0.1초 → 상태 예열 중, 온수·스팀 상태 없음, 고장 번호 없음 (`btn_power`=0, `btn_espresso`=0, `boiler_temp_dc`=879, `unit_at_home`=0, `btn_hot_water`=0, `btn_steam`=0, `grounds_present`=1, `btn_americano`=1, `need_water`=0, `need_tray`=0, `pre(machine_state)`=2, `pre(fault_code)`=0, `pre(move_ms)`=999, `pre(americano_seen)`=0, `pre(grounds_count)`=10, `pre(grounds_out_ms)`=4999, `pre(idle_ms)`=100) | `machine_state`=1, `service_state`=0, `fault_code`=0 | 확인 필요 |
| brew-S6069 | 에스프레소 버튼 안 눌림, 보일러 87.9℃, 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 물통 있음, 남은 물 160mL, 물받이 있음, 물받이 가득 참 아님, 찌꺼기통 있음, 아메리카노 버튼 눌림, 확인 버튼 안 눌림, 물 모자람 알림 남은 시간 0.001초, 직전 주기에 상태 준비, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 기억한 아메리카노 버튼 안 눌림, 직전 주기에 쌓인 잔 수 5잔 → 상태 예열 중, 온수·스팀 상태 없음, 고장 번호 4(유닛 걸림) (`btn_espresso`=0, `boiler_temp_dc`=879, `btn_hot_water`=0, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=160, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `btn_americano`=1, `btn_ack`=0, `notice_ms`=1, `pre(machine_state)`=2, `pre(fault_code)`=4, `pre(americano_seen)`=0, `pre(grounds_count)`=5) | `machine_state`=1, `service_state`=0, `fault_code`=4 | 확인 필요 |
| brew-S6070 | 남은 물 160mL, 아메리카노 버튼 눌림, 2잔 스위치 꺼짐, 음료 에스프레소, 직전 주기에 상태 준비, 직전 주기에 기억한 아메리카노 버튼 안 눌림 → 상태 동작 중, 온수·스팀 상태 없음, 고장 번호 없음 (`tank_level_ml`=160, `btn_americano`=1, `two_cup_sw`=0, `drink_type`=1, `pre(machine_state)`=2, `pre(americano_seen)`=0) | `machine_state`=3, `service_state`=0, `fault_code`=0 | 확인 필요 |
| brew-S6071 | 전원 버튼 안 눌림, 에스프레소 버튼 안 눌림, 보일러 87.9℃, 원위치 스위치 1, 압착 위치 스위치 1, 물통 있음, 남은 물 160mL, 물받이 있음, 물받이 가득 참 아님, 아메리카노 버튼 눌림, 2잔 스위치 꺼짐, 찌꺼기통이 빠진 시간 0초, 직전 주기에 상태 준비, 직전 주기에 고장 번호 없음, 직전 주기에 기억한 아메리카노 버튼 안 눌림, 직전 주기에 쌓인 잔 수 5잔 → 상태 꺼짐, 온수·스팀 상태 없음, 고장 번호 없음 (`btn_power`=0, `btn_espresso`=0, `boiler_temp_dc`=879, `unit_at_home`=1, `unit_at_press`=1, `tank_present`=1, `tank_level_ml`=160, `tray_present`=1, `tray_full`=0, `btn_americano`=1, `two_cup_sw`=0, `grounds_out_ms`=0, `pre(machine_state)`=2, `pre(fault_code)`=0, `pre(americano_seen)`=0, `pre(grounds_count)`=5) | `machine_state`=0, `service_state`=0, `fault_code`=0 | 확인 필요 |
| brew-S6073 | 에스프레소 버튼 눌림, 찌꺼기통 있음, 추출 밸브 열림, 직전 주기에 고장 번호 2(과열), 직전 주기에 기억한 에스프레소 버튼 안 눌림, 직전 주기에 쌓인 잔 수 5잔 → 상태 동작 중, 온수·스팀 상태 없음, 음료 없음, 고장 번호 없음, 헹굼 단계 켤 때 헹구는 중 (`btn_espresso`=1, `grounds_present`=1, `valve_brew`=1, `pre(fault_code)`=2, `pre(espresso_seen)`=0, `pre(grounds_count)`=5) | `machine_state`=3, `service_state`=0, `drink_type`=0, `fault_code`=0, `rinse`=StartRinse | 확인 필요 |
| brew-S7001 | 에스프레소 버튼 눌림, 찌꺼기통 있음, 온수 밸브 열림, 직전 주기에 비우기 표시 꺼짐, 직전 주기에 기억한 에스프레소 버튼 안 눌림, 직전 주기에 유닛에 든 원두 0.001초 분량, 직전 주기에 헹굼 단계 켤 때 헹굼 예정 → 상태 동작 중, 온수·스팀 상태 식히는 중, 음료 없음, 고장 번호 없음, 헹굼 단계 관계없음 (`btn_espresso`=1, `grounds_present`=1, `valve_hot_water`=1, `pre(need_grounds)`=0, `pre(espresso_seen)`=0, `pre(bean_ms)`=1, `pre(rinse)`=Due) | `machine_state`=3, `service_state`=5, `drink_type`=0, `fault_code`=0, `rinse`=NoRinse | 확인 필요 |
| brew-S20001 | 전원 버튼 안 눌림, 에스프레소 버튼 눌림, 보일러 87.9℃, 스팀 버튼 안 눌림, 물통 빠짐, 남은 물 100mL, 물받이 있음, 물받이 가득 참 아님, 찌꺼기통 있음, 유닛 모터 원위치 방향, 직전 주기에 상태 준비, 직전 주기에 건너뛴 켤 때 헹굼이 남음 아님, 직전 주기에 기억한 에스프레소 버튼 안 눌림, 직전 주기에 쌓인 잔 수 5잔, 직전 주기에 쓰지 않은 시간 0.1초 → 상태 예열 중, 온수·스팀 상태 없음, 고장 번호 없음 (`btn_power`=0, `btn_espresso`=1, `boiler_temp_dc`=879, `btn_steam`=0, `tank_present`=0, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `unit_motor`=2, `pre(machine_state)`=2, `pre(rinse_owed)`=0, `pre(espresso_seen)`=0, `pre(grounds_count)`=5, `pre(idle_ms)`=100) | `machine_state`=1, `service_state`=0, `fault_code`=0 | 확인 필요 |
| brew-S20002 | 전원 버튼 안 눌림, 에스프레소 버튼 눌림, 보일러 87.9℃, 압착 위치 스위치 0, 스팀 버튼 안 눌림, 물통 있음, 남은 물 99mL, 물받이 있음, 물받이 가득 참 아님, 찌꺼기통 있음, 직전 주기에 상태 준비, 직전 주기에 고장 번호 없음, 직전 주기에 이번 유닛 동작 시간 0.999초, 직전 주기에 건너뛴 켤 때 헹굼이 남음 아님, 직전 주기에 기억한 에스프레소 버튼 안 눌림, 직전 주기에 쌓인 잔 수 5잔, 직전 주기에 쓰지 않은 시간 0.1초 → 상태 예열 중, 온수·스팀 상태 없음, 고장 번호 없음 (`btn_power`=0, `btn_espresso`=1, `boiler_temp_dc`=879, `unit_at_press`=0, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=99, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `pre(machine_state)`=2, `pre(fault_code)`=0, `pre(move_ms)`=999, `pre(rinse_owed)`=0, `pre(espresso_seen)`=0, `pre(grounds_count)`=5, `pre(idle_ms)`=100) | `machine_state`=1, `service_state`=0, `fault_code`=0 | 확인 필요 |
| brew-S20003 | 전원 버튼 안 눌림, 에스프레소 버튼 눌림, 보일러 87.9℃, 압착 위치 스위치 0, 스팀 버튼 안 눌림, 물통 있음, 남은 물 100mL, 물받이 빠짐, 물받이 가득 참 아님, 찌꺼기통 있음, 직전 주기에 상태 준비, 직전 주기에 비우기 표시 꺼짐, 직전 주기에 고장 번호 없음, 직전 주기에 이번 유닛 동작 시간 0.999초, 직전 주기에 건너뛴 켤 때 헹굼이 남음 아님, 직전 주기에 기억한 에스프레소 버튼 안 눌림, 직전 주기에 쓰지 않은 시간 0.1초 → 상태 예열 중, 온수·스팀 상태 없음, 고장 번호 없음 (`btn_power`=0, `btn_espresso`=1, `boiler_temp_dc`=879, `unit_at_press`=0, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=0, `tray_full`=0, `grounds_present`=1, `pre(machine_state)`=2, `pre(need_grounds)`=0, `pre(fault_code)`=0, `pre(move_ms)`=999, `pre(rinse_owed)`=0, `pre(espresso_seen)`=0, `pre(idle_ms)`=100) | `machine_state`=1, `service_state`=0, `fault_code`=0 | 확인 필요 |
| brew-S20004 | 전원 버튼 안 눌림, 에스프레소 버튼 눌림, 보일러 87.9℃, 압착 위치 스위치 0, 스팀 버튼 안 눌림, 물통 있음, 남은 물 100mL, 물받이 있음, 물받이 가득 참 예, 찌꺼기통 있음, 직전 주기에 상태 준비, 직전 주기에 비우기 표시 꺼짐, 직전 주기에 고장 번호 없음, 직전 주기에 이번 유닛 동작 시간 0.999초, 직전 주기에 건너뛴 켤 때 헹굼이 남음 아님, 직전 주기에 기억한 에스프레소 버튼 안 눌림, 직전 주기에 쓰지 않은 시간 0.1초 → 상태 예열 중, 온수·스팀 상태 없음, 고장 번호 없음 (`btn_power`=0, `btn_espresso`=1, `boiler_temp_dc`=879, `unit_at_press`=0, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=1, `grounds_present`=1, `pre(machine_state)`=2, `pre(need_grounds)`=0, `pre(fault_code)`=0, `pre(move_ms)`=999, `pre(rinse_owed)`=0, `pre(espresso_seen)`=0, `pre(idle_ms)`=100) | `machine_state`=1, `service_state`=0, `fault_code`=0 | 확인 필요 |
| brew-S20005 | 에스프레소 버튼 눌림, 보일러 87.9℃, 원위치 스위치 0, 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 물통 있음, 남은 물 100mL, 물받이 있음, 물받이 가득 참 아님, 찌꺼기통 있음, 히터 켜짐, 직전 주기에 상태 준비, 직전 주기에 이번 유닛 동작 시간 7.9초, 직전 주기에 반대쪽으로 뺀 횟수 2번, 직전 주기에 통이 빠져 유닛 멈춤 아님, 직전 주기에 건너뛴 켤 때 헹굼이 남음 아님, 직전 주기에 기억한 에스프레소 버튼 안 눌림, 직전 주기에 쌓인 잔 수 5잔 → 상태 예열 중, 온수·스팀 상태 없음, 고장 번호 4(유닛 걸림) (`btn_espresso`=1, `boiler_temp_dc`=879, `unit_at_home`=0, `btn_hot_water`=0, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `heater_on`=1, `pre(machine_state)`=2, `pre(move_ms)`=7900, `pre(unit_tries)`=2, `pre(unit_paused)`=0, `pre(rinse_owed)`=0, `pre(espresso_seen)`=0, `pre(grounds_count)`=5) | `machine_state`=1, `service_state`=0, `fault_code`=4 | 확인 필요 |
| brew-S20006 | 에스프레소 버튼 눌림, 물통 있음, 남은 물 100mL, 물받이 있음, 물받이 가득 참 아님, 찌꺼기통 있음, 헹굼 단계 켤 때 헹굼을 기다림, 직전 주기에 상태 준비, 직전 주기에 비우기 표시 꺼짐, 직전 주기에 기억한 에스프레소 버튼 안 눌림 → 상태 예열 중, 온수·스팀 상태 없음, 고장 번호 없음 (`btn_espresso`=1, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `rinse`=StartWait, `pre(machine_state)`=2, `pre(need_grounds)`=0, `pre(espresso_seen)`=0) | `machine_state`=1, `service_state`=0, `fault_code`=0 | 확인 필요 |
| brew-S20007 | 전원 버튼 안 눌림, 에스프레소 버튼 눌림, 보일러 87.9℃, 원위치 스위치 1, 압착 위치 스위치 1, 물통 있음, 남은 물 100mL, 물받이 있음, 물받이 가득 참 아님, 찌꺼기통 있음, 직전 주기에 상태 준비, 직전 주기에 비우기 표시 꺼짐, 직전 주기에 고장 번호 없음, 직전 주기에 건너뛴 켤 때 헹굼이 남음 아님, 직전 주기에 기억한 에스프레소 버튼 안 눌림 → 상태 꺼짐, 온수·스팀 상태 없음, 고장 번호 없음 (`btn_power`=0, `btn_espresso`=1, `boiler_temp_dc`=879, `unit_at_home`=1, `unit_at_press`=1, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `pre(machine_state)`=2, `pre(need_grounds)`=0, `pre(fault_code)`=0, `pre(rinse_owed)`=0, `pre(espresso_seen)`=0) | `machine_state`=0, `service_state`=0, `fault_code`=0 | 확인 필요 |
| brew-S20008 | 전원 버튼 안 눌림, 에스프레소 버튼 안 눌림, 물통 있음, 남은 물 160mL, 물받이 있음, 물받이 가득 참 아님, 찌꺼기통 있음, 아메리카노 버튼 눌림, 2잔 스위치 꺼짐, 히터 켜짐, 헹굼 단계 켤 때 헹굼 예정, 직전 주기에 고장 번호 2(과열), 직전 주기에 기억한 아메리카노 버튼 안 눌림, 직전 주기에 쌓인 잔 수 5잔 → 상태 예열 중, 온수·스팀 상태 없음, 고장 번호 없음 (`btn_power`=0, `btn_espresso`=0, `tank_present`=1, `tank_level_ml`=160, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `btn_americano`=1, `two_cup_sw`=0, `heater_on`=1, `rinse`=Due, `pre(fault_code)`=2, `pre(americano_seen)`=0, `pre(grounds_count)`=5) | `machine_state`=1, `service_state`=0, `fault_code`=0 | 확인 필요 |
| brew-S20009 | 전원 버튼 안 눌림, 에스프레소 버튼 안 눌림, 보일러 0.2℃, 압착 위치 스위치 0, 스팀 버튼 안 눌림, 물통 빠짐, 남은 물 100mL, 물받이 있음, 물받이 가득 참 아님, 찌꺼기통 있음, 아메리카노 버튼 눌림, 확인 버튼 눌림, 직전 주기에 상태 준비, 직전 주기에 비우기 표시 꺼짐, 직전 주기에 반대쪽으로 뺀 횟수 0번, 직전 주기에 건너뛴 켤 때 헹굼이 남음 아님, 직전 주기에 기억한 확인 버튼 안 눌림, 직전 주기에 기억한 아메리카노 버튼 안 눌림, 직전 주기에 쓰지 않은 시간 0.1초 → 상태 예열 중, 온수·스팀 상태 없음, 고장 번호 없음 (`btn_power`=0, `btn_espresso`=0, `boiler_temp_dc`=2, `unit_at_press`=0, `btn_steam`=0, `tank_present`=0, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `btn_americano`=1, `btn_ack`=1, `pre(machine_state)`=2, `pre(need_grounds)`=0, `pre(unit_tries)`=0, `pre(rinse_owed)`=0, `pre(ack_seen)`=0, `pre(americano_seen)`=0, `pre(idle_ms)`=100) | `machine_state`=1, `service_state`=0, `fault_code`=0 | 확인 필요 |
| brew-S20010 | 전원 버튼 안 눌림, 에스프레소 버튼 안 눌림, 보일러 87.9℃, 압착 위치 스위치 0, 스팀 버튼 안 눌림, 물통 있음, 남은 물 99mL, 물받이 있음, 물받이 가득 참 아님, 찌꺼기통 있음, 아메리카노 버튼 눌림, 직전 주기에 상태 준비, 직전 주기에 고장 번호 없음, 직전 주기에 반대쪽으로 뺀 횟수 0번, 직전 주기에 건너뛴 켤 때 헹굼이 남음 아님, 직전 주기에 기억한 아메리카노 버튼 안 눌림, 직전 주기에 쌓인 잔 수 5잔, 직전 주기에 쓰지 않은 시간 0.1초 → 상태 예열 중, 온수·스팀 상태 없음, 고장 번호 없음 (`btn_power`=0, `btn_espresso`=0, `boiler_temp_dc`=879, `unit_at_press`=0, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=99, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `btn_americano`=1, `pre(machine_state)`=2, `pre(fault_code)`=0, `pre(unit_tries)`=0, `pre(rinse_owed)`=0, `pre(americano_seen)`=0, `pre(grounds_count)`=5, `pre(idle_ms)`=100) | `machine_state`=1, `service_state`=0, `fault_code`=0 | 확인 필요 |
| brew-S20011 | 전원 버튼 안 눌림, 에스프레소 버튼 안 눌림, 보일러 87.9℃, 스팀 버튼 안 눌림, 물통 있음, 남은 물 160mL, 물받이 빠짐, 물받이 가득 참 아님, 찌꺼기통 있음, 아메리카노 버튼 눌림, 물 모자람 알림 남은 시간 0.1초, 직전 주기에 상태 준비, 직전 주기에 고장 번호 없음, 직전 주기에 반대쪽으로 뺀 횟수 0번, 직전 주기에 건너뛴 켤 때 헹굼이 남음 아님, 직전 주기에 기억한 아메리카노 버튼 안 눌림, 직전 주기에 쌓인 잔 수 5잔, 직전 주기에 쓰지 않은 시간 0.1초 → 상태 예열 중, 온수·스팀 상태 없음, 고장 번호 없음 (`btn_power`=0, `btn_espresso`=0, `boiler_temp_dc`=879, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=160, `tray_present`=0, `tray_full`=0, `grounds_present`=1, `btn_americano`=1, `notice_ms`=100, `pre(machine_state)`=2, `pre(fault_code)`=0, `pre(unit_tries)`=0, `pre(rinse_owed)`=0, `pre(americano_seen)`=0, `pre(grounds_count)`=5, `pre(idle_ms)`=100) | `machine_state`=1, `service_state`=0, `fault_code`=0 | 확인 필요 |
| brew-S20012 | 전원 버튼 안 눌림, 에스프레소 버튼 안 눌림, 보일러 87.9℃, 스팀 버튼 안 눌림, 물통 있음, 남은 물 160mL, 물받이 있음, 물받이 가득 참 예, 찌꺼기통 있음, 아메리카노 버튼 눌림, 확인 버튼 눌림, 물 모자람 알림 남은 시간 0.1초, 직전 주기에 상태 준비, 직전 주기에 비우기 표시 꺼짐, 직전 주기에 반대쪽으로 빼는 중 예, 직전 주기에 건너뛴 켤 때 헹굼이 남음 아님, 직전 주기에 기억한 확인 버튼 안 눌림, 직전 주기에 기억한 아메리카노 버튼 안 눌림, 직전 주기에 쓰지 않은 시간 0.1초 → 상태 예열 중, 온수·스팀 상태 없음, 고장 번호 없음 (`btn_power`=0, `btn_espresso`=0, `boiler_temp_dc`=879, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=160, `tray_present`=1, `tray_full`=1, `grounds_present`=1, `btn_americano`=1, `btn_ack`=1, `notice_ms`=100, `pre(machine_state)`=2, `pre(need_grounds)`=0, `pre(unit_back)`=1, `pre(rinse_owed)`=0, `pre(ack_seen)`=0, `pre(americano_seen)`=0, `pre(idle_ms)`=100) | `machine_state`=1, `service_state`=0, `fault_code`=0 | 확인 필요 |
| brew-S20013 | 전원 버튼 안 눌림, 에스프레소 버튼 안 눌림, 보일러 87.9℃, 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 물통 있음, 남은 물 160mL, 아메리카노 버튼 눌림, 유닛 모터 원위치 방향, 물받이 표시 꺼짐, 단계 만들지 않음, 물 모자람 알림 남은 시간 0.1초, 직전 주기에 상태 준비, 직전 주기에 건너뛴 켤 때 헹굼이 남음 아님, 직전 주기에 기억한 아메리카노 버튼 안 눌림, 직전 주기에 쌓인 잔 수 5잔, 직전 주기에 쓰지 않은 시간 0.1초 → 상태 예열 중, 온수·스팀 상태 없음, 고장 번호 없음 (`btn_power`=0, `btn_espresso`=0, `boiler_temp_dc`=879, `btn_hot_water`=0, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=160, `btn_americano`=1, `unit_motor`=2, `need_tray`=0, `phase`=Idle, `notice_ms`=100, `pre(machine_state)`=2, `pre(rinse_owed)`=0, `pre(americano_seen)`=0, `pre(grounds_count)`=5, `pre(idle_ms)`=100) | `machine_state`=1, `service_state`=0, `fault_code`=0 | 확인 필요 |
| brew-S20014 | 전원 버튼 안 눌림, 에스프레소 버튼 안 눌림, 보일러 87.9℃, 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 물통 있음, 남은 물 160mL, 물받이 있음, 물받이 가득 참 아님, 찌꺼기통 있음, 아메리카노 버튼 눌림, 유닛 모터 압착 방향, 단계 만들지 않음, 물 모자람 알림 남은 시간 0.1초, 직전 주기에 상태 준비, 직전 주기에 건너뛴 켤 때 헹굼이 남음 아님, 직전 주기에 기억한 아메리카노 버튼 안 눌림, 직전 주기에 찌꺼기통이 빠진 시간 4.999초, 직전 주기에 쓰지 않은 시간 0.1초 → 상태 예열 중, 온수·스팀 상태 없음, 고장 번호 없음 (`btn_power`=0, `btn_espresso`=0, `boiler_temp_dc`=879, `btn_hot_water`=0, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=160, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `btn_americano`=1, `unit_motor`=1, `phase`=Idle, `notice_ms`=100, `pre(machine_state)`=2, `pre(rinse_owed)`=0, `pre(americano_seen)`=0, `pre(grounds_out_ms)`=4999, `pre(idle_ms)`=100) | `machine_state`=1, `service_state`=0, `fault_code`=0 | 확인 필요 |
| brew-S20015 | 에스프레소 버튼 안 눌림, 보일러 87.9℃, 원위치 스위치 0, 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 물통 있음, 남은 물 160mL, 찌꺼기통 있음, 아메리카노 버튼 눌림, 물받이 표시 꺼짐, 물 모자람 알림 남은 시간 0.1초, 직전 주기에 상태 준비, 직전 주기에 이번 유닛 동작 시간 7.9초, 직전 주기에 반대쪽으로 뺀 횟수 2번, 직전 주기에 통이 빠져 유닛 멈춤 아님, 직전 주기에 건너뛴 켤 때 헹굼이 남음 아님, 직전 주기에 기억한 아메리카노 버튼 안 눌림, 직전 주기에 쌓인 잔 수 5잔 → 상태 예열 중, 온수·스팀 상태 없음, 고장 번호 4(유닛 걸림) (`btn_espresso`=0, `boiler_temp_dc`=879, `unit_at_home`=0, `btn_hot_water`=0, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=160, `grounds_present`=1, `btn_americano`=1, `need_tray`=0, `notice_ms`=100, `pre(machine_state)`=2, `pre(move_ms)`=7900, `pre(unit_tries)`=2, `pre(unit_paused)`=0, `pre(rinse_owed)`=0, `pre(americano_seen)`=0, `pre(grounds_count)`=5) | `machine_state`=1, `service_state`=0, `fault_code`=4 | 확인 필요 |
| brew-S20016 | 에스프레소 버튼 안 눌림, 물통 있음, 남은 물 160mL, 물받이 가득 참 아님, 아메리카노 버튼 눌림, 통을 끼울 때까지 유닛을 멈춰 둠 아님, 물 모자람 알림 남은 시간 0.1초, 헹굼 단계 켤 때 헹굼을 기다림, 직전 주기에 상태 준비, 직전 주기에 통을 끼울 때까지 유닛을 멈춰 둠 예, 직전 주기에 기억한 아메리카노 버튼 안 눌림, 직전 주기에 쌓인 잔 수 5잔 → 상태 예열 중, 온수·스팀 상태 없음, 고장 번호 없음 (`btn_espresso`=0, `tank_present`=1, `tank_level_ml`=160, `tray_full`=0, `btn_americano`=1, `unit_hold`=0, `notice_ms`=100, `rinse`=StartWait, `pre(machine_state)`=2, `pre(unit_hold)`=1, `pre(americano_seen)`=0, `pre(grounds_count)`=5) | `machine_state`=1, `service_state`=0, `fault_code`=0 | 확인 필요 |
| brew-S20017 | 전원 버튼 안 눌림, 에스프레소 버튼 안 눌림, 보일러 87.9℃, 원위치 스위치 1, 압착 위치 스위치 1, 물통 있음, 남은 물 160mL, 물받이 가득 참 아님, 아메리카노 버튼 눌림, 2잔 스위치 꺼짐, 통을 끼울 때까지 유닛을 멈춰 둠 아님, 직전 주기에 상태 준비, 직전 주기에 고장 번호 없음, 직전 주기에 통을 끼울 때까지 유닛을 멈춰 둠 예, 직전 주기에 건너뛴 켤 때 헹굼이 남음 아님, 직전 주기에 기억한 아메리카노 버튼 안 눌림, 직전 주기에 쌓인 잔 수 5잔 → 상태 꺼짐, 온수·스팀 상태 없음, 고장 번호 없음 (`btn_power`=0, `btn_espresso`=0, `boiler_temp_dc`=879, `unit_at_home`=1, `unit_at_press`=1, `tank_present`=1, `tank_level_ml`=160, `tray_full`=0, `btn_americano`=1, `two_cup_sw`=0, `unit_hold`=0, `pre(machine_state)`=2, `pre(fault_code)`=0, `pre(unit_hold)`=1, `pre(rinse_owed)`=0, `pre(americano_seen)`=0, `pre(grounds_count)`=5) | `machine_state`=0, `service_state`=0, `fault_code`=0 | 확인 필요 |

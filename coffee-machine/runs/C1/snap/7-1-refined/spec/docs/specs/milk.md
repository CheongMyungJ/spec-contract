<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# milk 라떼와 우유 세척

라떼는 에스프레소와 같은 단계(brew)로 커피를 내리고, 압력 빼기 2초가 끝나 유닛이 돌아가기 시작할 때 보일러를 130.0℃까지 데운 뒤(MilkHeat) 우유 밸브와 스팀 밸브를 함께 20초 연다(Froth). 2잔이면 3초 쉬고(MilkGap) 20초를 한 번 더 연다. 우유 거품과 유닛 복귀가 모두 끝나면 라떼가 끝나고, 95.0℃를 넘으면 스팀 뒤와 똑같이 온수 노즐로 물을 흘려 식힌다. 라떼가 끝나고 10분 동안 씻지 않으면 `need_milk_clean`을 켜고 라떼를 막는다. 10분이 되기 전에 시작했더라도 통이 빠져 오래 멈춰 20분이 지나면 우유를 내지 않고 끝낸다. 우유 세척은 15초이며, 식히는 중에 누르면 기억했다가 다 식은 뒤 한다. 한 주기에 여러 조건이 겹치면 안전 정지와 고장, 전원 버튼, 그 밖의 조건 순서로 따른다. 내부 값은 동작을 설명하기 위한 것이므로, 출력이 모든 주기에 같다면 다른 방식으로 구현해도 된다.

상태: draft · 요구사항 28개 · 계약이 있는 요구사항 28개

## 요구사항

### MILK-001 라떼 만들기 시작

**While** 직전 주기의 `machine_state`가 2(준비)이고 `PowerPress`와 `EspressoOrder`와 `AmericanoOrder`와 `OwedRinse`와 `WorkStop`이 모두 아닌 동안, **When** `LatteOrder`가 일어나면, 제어기는 온수, 스팀, 우유 세척 버튼과 관계없이 같은 주기에 `machine_state`를 3(동작 중)으로 하고 `service_state`를 0(없음)으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 주문을 받았음을 알린다
- **검증:** 시험: 준비에서 라떼 버튼을 누른 주기에 `machine_state`는 3, `latte_active`는 1, `drink_type`과 `service_state`는 0이 나온다. 온수나 스팀 버튼을 함께 누르면 라떼만 만든다
- **출처:** REQ-43, REQ-46, REQ-50, REQ-43-A4, REQ-43-A7

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(machine_state) == 2 and LatteOrder and not EspressoOrder and not AmericanoOrder and not PowerPress and not OwedRinse and not WorkStop` | `machine_state == 3 and service_state == 0` | 조건부 증명 |

### MILK-002 막힌 라떼 버튼

**While** 직전 주기의 `machine_state`가 2(준비)이고 `EspressoOrder`와 `AmericanoOrder`가 모두 아니며, `milk_present`가 0이거나 `CleanDue`이거나 `WaterLow`이거나 `TrayBad`이거나 `GroundsBad`이거나 `fault_code`가 0이 아닌 동안, **When** `LattePress`가 일어나면, 제어기는 `phase`를 Idle로 두어야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 우유가 없거나 상한 우유가 남아 있을 수 있는데 라떼를 만들지 않는다
- **검증:** 시험: 우유통 빠짐, 세척 필요, 물통 빠짐, 물 99mL, 물받이 빠짐, 물받이 가득 참, 찌꺼기통 빠짐, 10잔, 유닛 걸림 각각에서 라떼 버튼을 눌러도 누르지 않았을 때와 모든 출력이 같다. 버튼을 누른 채 원인을 없애도 시작하지 않는다
- **출처:** REQ-46, REQ-50, REQ-18, REQ-20, REQ-24, REQ-43-A4, REQ-49-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(machine_state) == 2 and LattePress and not EspressoOrder and not AmericanoOrder and (milk_present == 0 or CleanDue or WaterLow or TrayBad or GroundsBad or fault_code != 0)` | `phase == 'Idle'` | 조건부 증명 |

### MILK-003 라떼 제조 표시

**While** `phase`가 Idle이 아니고 `DrinkCancel`이 아니며, 직전 주기의 `phase`가 Idle이고 `EspressoOrder`와 `AmericanoOrder`가 모두 아니거나, 직전 주기의 `phase`가 Idle이 아니고 직전 주기의 `latte_active`가 1인 동안, 제어기는 `latte_active`를 1로 하고, 그 밖의 경우에는 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 라떼를 만들고 있음을 알린다
- **검증:** 시험: 라떼 주문을 받은 주기부터 우유 거품과 유닛 복귀가 모두 끝나기 직전 주기까지 1이고 끝난 주기에 0이다. 식히는 동안은 0이다
- **출처:** REQ-43, REQ-43-A3, REQ-43-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `phase != 'Idle' and not DrinkCancel and ((pre(phase) == 'Idle' and not EspressoOrder and not AmericanoOrder) or (pre(phase) != 'Idle' and pre(latte_active) == 1))` | `latte_active == 1` | 조건부 증명 |
| C2 | `not (phase != 'Idle' and not DrinkCancel and ((pre(phase) == 'Idle' and not EspressoOrder and not AmericanoOrder) or (pre(phase) != 'Idle' and pre(latte_active) == 1)))` | `latte_active == 0` | 조건부 증명 |

### MILK-004 추출한 뒤 우유 데우기로

**While** `phase`가 Idle이 아니고 `DrinkCancel`과 `BrewFail`이 모두 아니며, 직전 주기의 `phase`가 Idle이거나 직전 주기의 `milk`가 MilkWait 또는 NoMilk인 동안, 제어기는 `milk`를, 직전 주기의 `phase`가 Idle이면 `latte_active`가 1일 때 MilkWait, 아닐 때 NoMilk로 하고, 직전 주기의 `phase`가 Idle이 아니면 직전 주기의 `milk`가 MilkWait이고 `phase`가 Return일 때 MilkHeat로, 아닐 때 직전 값으로 유지해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 에스프레소를 다 내린 뒤에 스팀 온도로 올려 커피를 태우지 않는다
- **검증:** 시험: 라떼의 추출이 끝나 펌프가 멈춘 주기부터 21번째 주기에 유닛 모터가 원위치 방향으로 켜지면서 `milk_state`가 1이 되고 히터가 켜진다. 압력을 빼는 동안이나 그 뒤에 물통을 빼도 이어진다
- **출처:** REQ-43, REQ-44, REQ-44-A1, REQ-43-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `phase != 'Idle' and pre(phase) == 'Idle' and not DrinkCancel and not BrewFail and latte_active == 1` | `milk == 'MilkWait'` | 조건부 증명 |
| C2 | `phase != 'Idle' and pre(phase) == 'Idle' and not DrinkCancel and not BrewFail and latte_active == 0` | `milk == 'NoMilk'` | 조건부 증명 |
| C3 | `phase != 'Idle' and pre(phase) != 'Idle' and not DrinkCancel and not BrewFail and pre(milk) == 'MilkWait' and phase == 'Return'` | `milk == 'MilkHeat'` | 조건부 증명 |
| C4 | `phase != 'Idle' and pre(phase) != 'Idle' and not DrinkCancel and not BrewFail and pre(milk) in {'MilkWait', 'NoMilk'} and not (pre(milk) == 'MilkWait' and phase == 'Return')` | `milk == pre(milk)` | 조건부 증명 |

### MILK-005 스팀 온도가 되면 우유 거품

**While** `phase`가 Idle이 아니고 직전 주기의 `milk`가 MilkHeat이며 `MilkEnd`가 아닌 동안, 제어기는 `milk`를, `boiler_temp_dc`가 1300(130.0℃) 이상이면 Froth로, 미만이면 MilkHeat로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 덜 데워진 스팀으로 묽거나 찬 우유를 내지 않는다
- **검증:** 시험: 129.9℃에서는 `milk_state`가 1이고 두 밸브가 닫혀 있으며, 130.0℃가 된 주기에 `milk_state`가 2가 되고 우유 밸브와 스팀 밸브가 함께 열린다. 유닛이 아직 원위치에 오지 않았어도 같다
- **출처:** REQ-44, REQ-45, REQ-43-A4, REQ-43-A7

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `phase != 'Idle' and pre(milk) == 'MilkHeat' and not MilkEnd and boiler_temp_dc >= 1300` | `milk == 'Froth'` | 조건부 증명 |
| C2 | `phase != 'Idle' and pre(milk) == 'MilkHeat' and not MilkEnd and boiler_temp_dc < 1300` | `milk == 'MilkHeat'` | 조건부 증명 |

### MILK-006 우유 거품 20초와 2잔의 쉼

**While** `phase`가 Idle이 아니고 직전 주기의 `milk`가 Froth이며 `MilkEnd`가 아닌 동안, 제어기는 보일러 온도와 관계없이 `milk`를, `FrothDone`이면 MilkGap으로, 아니면 Froth로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 잔마다 우유 거품을 20초씩 낸다
- **검증:** 시험: 1잔은 두 밸브가 연속 200주기 열리고 다음 주기에 닫힌다. 2잔은 200주기 열리고, 30주기 닫혔다가, 다시 200주기 열린다. 거품 중 120.0℃로 내려가도 계속 나온다. 거품 5초째에 물받이를 뺐다가 끼우면 남은 15초를 낸다
- **출처:** REQ-45, REQ-47, REQ-47-A1, REQ-43-A4, REQ-45-A3, REQ-43-A7

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `phase != 'Idle' and pre(milk) == 'Froth' and not MilkEnd and FrothDone` | `milk == 'MilkGap'` | 조건부 증명 |
| C2 | `phase != 'Idle' and pre(milk) == 'Froth' and not MilkEnd and not FrothDone` | `milk == 'Froth'` | 조건부 증명 |

### MILK-007 3초 쉰 뒤 두 번째 우유 거품

**While** `phase`가 Idle이 아니고 직전 주기의 `milk`가 MilkGap이며 `MilkEnd`가 아닌 동안, 제어기는 `milk`를, `MilkTime`이 3000 ms 이상이면 Froth로, 미만이면 MilkGap으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 두 잔의 우유 거품 사이에 3초 쉰다
- **검증:** 시험: 첫 거품이 끝난 주기부터 30주기 동안 우유 밸브와 스팀 밸브가 닫혀 있고 `milk_state`는 2이며, 31번째 주기에 함께 열린다
- **출처:** REQ-47-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `phase != 'Idle' and pre(milk) == 'MilkGap' and not MilkEnd and MilkTime >= ms(3000)` | `milk == 'Froth'` | 조건부 증명 |
| C2 | `phase != 'Idle' and pre(milk) == 'MilkGap' and not MilkEnd and MilkTime < ms(3000)` | `milk == 'MilkGap'` | 조건부 증명 |

### MILK-008 우유 단계 끝과 취소

**When** `phase`가 Idle이고 `WashStart`와 `WashStay`가 모두 아니거나, `phase`가 Idle이 아니고 `DrinkCancel`이거나 `BrewFail`이거나 `MilkEnd`이면, 제어기는 같은 주기에 `milk`를 NoMilk로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 우유와 스팀을 정한 만큼만 내고, 우유통이 빠지면 바로 멈춘다
- **검증:** 시험: 거품 중 우유통을 뺀 주기에 두 밸브가 닫히고 `latte_active`가 0, `service_state`가 5가 되며, 다시 끼워도 우유가 나오지 않는다. 데우는 중에 뺐다가 130.0℃가 되기 전에 끼우면 정상으로 나온다. 뺀 채 130.0℃가 되면 두 밸브가 열리지 않고 식히기로 간다. 125.0℃에 머물면 데우기를 시작한 지 300초에 식히기로 간다. 씻지 않은 지 9분에 시작한 라떼의 물받이를 분쇄 중에 뺐다가 2시간 뒤 끼우면 커피는 이어서 만들고 우유는 나오지 않으며, 라떼가 끝난 주기에 `need_milk_clean`이 1이 된다. 9분 59초에 시작해 멈추지 않은 라떼는 우유가 정상으로 나온다
- **출처:** REQ-45, REQ-46-A1, REQ-43-A4, REQ-47-A1, REQ-43-A7

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `phase == 'Idle' and not WashStart and not WashStay` | `milk == 'NoMilk'` | 조건부 증명 |
| C2 | `phase != 'Idle' and (DrinkCancel or BrewFail or MilkEnd)` | `milk == 'NoMilk'` | 조건부 증명 |

### MILK-009 우유 밸브

**While** `milk`가 Froth인데 `BrewHold`가 아니거나, `milk`가 Wash인 동안, 제어기는 `valve_milk`를 1로 하고, 그 밖의 경우에는 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 우유 거품을 내거나 우유 라인을 씻을 때만 우유 라인을 연다
- **검증:** 시험: 우유 거품이 나오는 주기에는 `valve_steam`과 함께, 세척하는 주기에는 `valve_hot_water`와 함께 1이고 나머지 주기에 0이다. 거품 중 물받이나 찌꺼기통을 뺀 주기에 두 밸브가 닫히고 끼운 주기에 다시 열린다
- **출처:** REQ-45, REQ-48, REQ-45-A3, REQ-46-A1, REQ-47-A1, REQ-43-A7

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `(milk == 'Froth' and not BrewHold) or milk == 'Wash'` | `valve_milk == 1` | 조건부 증명 |
| C2 | `not ((milk == 'Froth' and not BrewHold) or milk == 'Wash')` | `valve_milk == 0` | 조건부 증명 |

### MILK-010 라떼가 끝나면 식히기

**When** `LatteCooling`이면, 제어기는 같은 주기에 `service_state`를 5(식히는 중)로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 라떼 뒤의 뜨거운 보일러로 다음 커피를 태우지 않는다
- **검증:** 시험: 라떼가 끝난 주기에 `latte_active`가 0, `service_state`가 5가 되고 온수 밸브와 펌프가 켜지며, 95.0℃가 된 주기에 준비가 된다
- **출처:** REQ-45-A1, REQ-43-A3, REQ-46-A1, REQ-43-A4, REQ-43-A7

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `LatteCooling` | `service_state == 5` | 조건부 증명 |

### MILK-011 우유용 스팀을 데우는 동안 히터 켬

**While** `milk`가 MilkHeat인 동안, **When** `boiler_temp_dc`가 1300(130.0℃) 미만이면, 제어기는 `heater_on`을 1로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 스팀 온도까지 쉬지 않고 올린다
- **검증:** 시험: 데우는 중 93.0℃부터 129.9℃까지 히터가 켜져 있다
- **출처:** REQ-44, REQ-43-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `milk == 'MilkHeat' and boiler_temp_dc < 1300` | `heater_on == 1` | 조건부 증명 |

### MILK-012 라떼 중 스팀 온도에서 히터 끔

**While** `milk`가 MilkHeat, Froth, MilkGap 중 하나인 동안, **When** `boiler_temp_dc`가 1300(130.0℃) 이상이면, 제어기는 `heater_on`을 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 스팀 온도를 넘겨 데우지 않는다
- **검증:** 시험: 데우기와 우유 거품 중 모두 130.0℃에서 히터가 꺼진다
- **출처:** REQ-44, REQ-43-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `milk in {'MilkHeat', 'Froth', 'MilkGap'} and boiler_temp_dc >= 1300` | `heater_on == 0` | 조건부 증명 |

### MILK-013 우유 거품 중 스팀 온도 유지

**While** `milk`가 Froth 또는 MilkGap인 동안, **When** `boiler_temp_dc`가 1290(129.0℃) 미만이면, 제어기는 `heater_on`을 1로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 우유 거품을 내는 동안 스팀이 약해지지 않게 한다
- **검증:** 시험: 우유 거품 중과 2잔 사이 3초 동안 128.9℃에서 히터가 켜진다
- **출처:** REQ-43-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `milk in {'Froth', 'MilkGap'} and boiler_temp_dc < 1290` | `heater_on == 1` | 조건부 증명 |

### MILK-014 우유 거품 중 히터 직전 상태 유지

**While** `milk`가 Froth 또는 MilkGap인 동안, **When** `boiler_temp_dc`가 1290(129.0℃) 이상 1300(130.0℃) 미만이면, 제어기는 `heater_on`을 직전 주기의 값으로 유지해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 히터가 자주 켜지고 꺼지지 않게 한다
- **검증:** 시험: 129.0℃와 129.9℃에서 켜져 있던 히터는 켜진 채, 꺼져 있던 히터는 꺼진 채 남는다
- **출처:** REQ-43-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `milk in {'Froth', 'MilkGap'} and boiler_temp_dc >= 1290 and boiler_temp_dc < 1300` | `heater_on == pre(heater_on)` | 조건부 증명 |

### MILK-015 우유 라인 상태 표시

**While** `milk`가 MilkHeat, Froth, MilkGap, Wash 중 하나인 동안, 제어기는 `milk_state`를 MilkHeat이면 1(우유용 스팀 데우는 중)로, Froth나 MilkGap이면 2(우유 거품 나오는 중)로, Wash이면 3(우유 라인 세척 중)으로 하고, 그 밖의 경우에는 0(없음)으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 라떼와 세척이 어디까지 갔는지 알린다
- **검증:** 시험: 커피를 내리는 동안 0, 데우는 동안 1, 거품과 쉬는 3초 동안 2, 세척하는 150주기 동안 3이고, 라떼가 끝나 식히는 동안 0이다
- **출처:** REQ-45

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `milk == 'MilkHeat'` | `milk_state == 1` | 조건부 증명 |
| C2 | `milk in {'Froth', 'MilkGap'}` | `milk_state == 2` | 조건부 증명 |
| C3 | `milk == 'Wash'` | `milk_state == 3` | 조건부 증명 |
| C4 | `not (milk in {'MilkHeat', 'Froth', 'MilkGap', 'Wash'})` | `milk_state == 0` | 조건부 증명 |

### MILK-016 우유 세척 시작과 계속

**When** `WashStart`이거나 `WashStay`이면, 제어기는 `milk`를 Wash로, `machine_state`를 3(동작 중)으로, `service_state`를 0(없음)으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 우유 라인에 남은 우유가 상하기 전에 씻어 낸다
- **검증:** 시험: 준비에서 우유 세척 버튼을 누른 주기부터 온수 밸브, 우유 밸브, 펌프가 연속 150주기 켜지고 다음 주기에 꺼진다. 세척 표시가 꺼져 있어도 씻는다. 물통 빠짐, 물 99mL, 물받이 빠짐, 물받이 가득 참이면 시작하지 않고, 고장 번호 4, 찌꺼기통 빠짐, 우유통 빠짐이면 시작한다. 식히는 중에 눌러 두면 95.0℃가 된 주기에 시작한다
- **출처:** REQ-48, REQ-48-A1, REQ-18, REQ-43-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `WashStart or WashStay` | `milk == 'Wash' and machine_state == 3 and service_state == 0` | 조건부 증명 |

### MILK-017 세척이 끝나거나 끊기면 준비로

**While** `PowerPress`와 `WorkStop`이 모두 아닌 동안, **When** `WashDone`이거나 `WashCut`이면, 제어기는 같은 주기에 `machine_state`를, `boiler_temp_dc`가 880(88.0℃) 이상이고 `return_wait`이 0이면 2(준비)로, 아니면 1(예열 중)로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 다시 음료를 주문할 수 있음을 알린다
- **검증:** 시험: 15초가 된 주기에 88.0℃이면 2, 87.9℃이면 1이 나온다. 세척 중 물통이나 물받이를 뺀 주기에 펌프와 두 밸브가 꺼지고 2가 나오며, 켜져 있던 세척 표시는 그대로이다
- **출처:** REQ-48, REQ-48-A2, REQ-43-A7

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `(WashDone or WashCut) and not PowerPress and not WorkStop and boiler_temp_dc >= 880 and return_wait == 0` | `machine_state == 2` | 조건부 증명 |
| C2 | `(WashDone or WashCut) and not PowerPress and not WorkStop and (boiler_temp_dc < 880 or return_wait == 1)` | `machine_state == 1` | 조건부 증명 |

### MILK-018 세척 중에 끄기

**While** 직전 주기의 `milk`가 Wash이고 `RinseNeeded`가 아닌 동안, **When** `PowerPress`가 일어나면, 제어기는 같은 주기에 `machine_state`를 0(꺼짐)으로 해야 한다

- **분류:** 안전 · 필수 · EARS 복합
- **근거:** 끝까지 기다리지 않고 바로 멈춘다
- **검증:** 시험: 켠 뒤로 커피를 뽑지 않았으면 세척 중 전원 버튼을 누른 주기에 0이 나오고 펌프와 모든 밸브가 꺼진다. 커피를 뽑았으면 그 주기에 헹굼을 시작한다
- **출처:** REQ-48-A2, REQ-43-A4, REQ-32

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(milk) == 'Wash' and PowerPress and not RinseNeeded` | `machine_state == 0` | 조건부 증명 |

### MILK-019 식히는 중에 누른 세척 버튼 기억

**While** 직전 주기와 이번 주기의 `service_state`가 모두 5(식히는 중)이고 `rinse`가 모두 NoRinse이며, 직전 주기의 `wash_wait`이 1이거나 이번 주기에 `WashPress`가 일어난 동안, 제어기는 `wash_wait`을 1로 하고, 그 밖의 경우에는 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 다 식을 때까지 기다렸다가 버튼을 다시 누르지 않아도 씻게 한다
- **검증:** 시험: 스팀이나 라떼 뒤 식히는 중에 세척 버튼을 눌렀다 떼면 95.0℃가 된 주기에 준비를 거치지 않고 `milk_state`가 3이 된다. 그 주기에 물통이 빠져 있으면 준비가 되고, 물통을 끼워도 저절로 씻지 않는다. 버튼을 누른 뒤 스팀 버튼으로 다시 데우면 그 스팀이 끝나 식은 뒤에는 씻지 않는다
- **출처:** REQ-48-A1, REQ-48-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `service_state == 5 and pre(service_state) == 5 and rinse == 'NoRinse' and pre(rinse) == 'NoRinse' and (pre(wash_wait) == 1 or WashPress)` | `wash_wait == 1` | 조건부 증명 |
| C2 | `not (service_state == 5 and pre(service_state) == 5 and rinse == 'NoRinse' and pre(rinse) == 'NoRinse' and (pre(wash_wait) == 1 or WashPress))` | `wash_wait == 0` | 조건부 증명 |

### MILK-020 우유 라인의 위생 상태 기억

**While** `latte_active`가 1이고, 직전 주기의 `milk_line`이 InUse이거나 이번 주기에 `milk`가 Froth이고 `valve_milk`가 1인 동안, 제어기는 `milk_line`을 InUse로 하고, 그렇지 않고 `WashDone`이면 Clean으로, 둘 다 아니고 직전 값이 InUse이면 Dirty로, 그 밖의 경우에는 `machine_state`와 관계없이 직전 값으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 우유가 지나간 뒤 씻었는지 가려낸다
- **검증:** 시험: 15초를 다 씻은 주기에만 Clean이 된다. 14.9초에 물통을 빼면 Dirty로 남는다. 우유 거품 중 고장으로 취소된 라떼도 10분 뒤 세척 표시가 켜지고, 분쇄 중에 취소된 라떼 때문에는 켜지지 않는다
- **출처:** REQ-49, REQ-50, REQ-48-A2, REQ-49-A3, REQ-49-A1, REQ-43-A7, REQ-48-A5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `latte_active == 1 and (pre(milk_line) == 'InUse' or (milk == 'Froth' and valve_milk == 1))` | `milk_line == 'InUse'` | 조건부 증명 |
| C2 | `not (latte_active == 1 and (pre(milk_line) == 'InUse' or (milk == 'Froth' and valve_milk == 1))) and WashDone` | `milk_line == 'Clean'` | 조건부 증명 |
| C3 | `not (latte_active == 1 and (pre(milk_line) == 'InUse' or (milk == 'Froth' and valve_milk == 1))) and not WashDone and pre(milk_line) == 'InUse'` | `milk_line == 'Dirty'` | 조건부 증명 |
| C4 | `not (latte_active == 1 and (pre(milk_line) == 'InUse' or (milk == 'Froth' and valve_milk == 1))) and not WashDone and pre(milk_line) != 'InUse'` | `milk_line == pre(milk_line)` | 조건부 증명 |

### MILK-021 씻지 않은 시간 재기

**While** `milk_line`과 직전 주기의 `milk_line`이 모두 Dirty인 동안, 제어기는 `machine_state`와 관계없이 `milk_dirty_ms`를 직전 값에 100 ms를 더한 값(1200000 ms를 넘으면 1200000 ms)으로 하고, 그 밖의 경우에는 0 ms로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 마지막 라떼가 끝난 때부터 10분과 20분을 잰다
- **검증:** 시험: 라떼가 끝나고 4분 뒤에 껐다가 6분 뒤에 켜면 켠 주기에 세척 표시가 켜진다. 9분째에 라떼를 다시 만들면 그 라떼가 끝난 지 10분에 켜진다
- **출처:** REQ-49, REQ-49-A1, REQ-49-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `milk_line == 'Dirty' and pre(milk_line) == 'Dirty'` | `milk_dirty_ms == min(pre(milk_dirty_ms) + ms(100), ms(1200000))` | 조건부 증명 |
| C2 | `not (milk_line == 'Dirty' and pre(milk_line) == 'Dirty')` | `milk_dirty_ms == ms(0)` | 조건부 증명 |

### MILK-022 우유 세척 표시

**While** `machine_state`가 0(꺼짐)이 아니고 `latte_active`가 0이며 `milk_line`이 Dirty이고 `milk_dirty_ms`가 600000 ms 이상인 동안, 제어기는 `need_milk_clean`을 1로 하고, 그 밖의 경우에는 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 우유 라인을 씻어야 라떼를 만들 수 있음을 알린다
- **검증:** 시험: 라떼가 끝난 주기부터 6000주기 동안 0이고 다음 주기에 1이다. 세척하는 동안 1이고 15초가 된 주기에 0이 된다
- **출처:** REQ-49, REQ-49-A1, REQ-48-A2, REQ-43-A7

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `machine_state != 0 and latte_active == 0 and milk_line == 'Dirty' and milk_dirty_ms >= ms(600000)` | `need_milk_clean == 1` | 조건부 증명 |
| C2 | `not (machine_state != 0 and latte_active == 0 and milk_line == 'Dirty' and milk_dirty_ms >= ms(600000))` | `need_milk_clean == 0` | 조건부 증명 |

### MILK-023 우유 단계의 시간 재기

**While** `milk`가 MilkHeat, Froth, MilkGap, Wash 중 하나이고 직전 주기와 같은 동안, 제어기는 `milk_ms`를 `MilkTime` 값(300000 ms를 넘으면 300000 ms)으로 하고, 그 밖의 경우에는 0 ms로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 우유 거품 20초, 쉬는 3초, 세척 15초, 데우기 한도 300초를 잰다
- **검증:** 분석: 20초는 200주기, 3초는 30주기, 15초는 150주기가 된다
- **출처:** REQ-45, REQ-48, REQ-47-A1, REQ-45-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `milk in {'MilkHeat', 'Froth', 'MilkGap', 'Wash'} and milk == pre(milk)` | `milk_ms == min(MilkTime, ms(300000))` | 조건부 증명 |
| C2 | `not (milk in {'MilkHeat', 'Froth', 'MilkGap', 'Wash'} and milk == pre(milk))` | `milk_ms == ms(0)` | 조건부 증명 |

### MILK-024 끝낸 우유 거품의 횟수

**While** `milk`가 MilkGap이거나, `milk`가 Froth이고 직전 주기의 `milk_count`가 1인 동안, 제어기는 `milk_count`를 1로 하고, 그 밖의 경우에는 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 2잔이면 거품을 두 번만 낸다
- **검증:** 분석: 첫 거품 동안 0, 쉬는 동안과 두 번째 거품 동안 1이다
- **출처:** REQ-47-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `milk == 'MilkGap' or (milk == 'Froth' and pre(milk_count) == 1)` | `milk_count == 1` | 조건부 증명 |
| C2 | `not (milk == 'MilkGap' or (milk == 'Froth' and pre(milk_count) == 1))` | `milk_count == 0` | 조건부 증명 |

### MILK-025 멈춘 우유 거품의 시간 재기

**While** `milk`와 직전 주기의 `milk`가 모두 Froth이고 `valve_milk`와 직전 주기의 `valve_milk`가 모두 0인 동안, 제어기는 `milk_halt_ms`를 직전 값에 100 ms를 더한 값(180000 ms를 넘으면 180000 ms)으로 하고, 그 밖의 경우에는 0 ms로 해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 통이 빠진 채 스팀 온도로 계속 데우지 않는다
- **검증:** 시험: 우유 거품 중 물받이를 빼면 두 밸브가 닫힌 채 `milk_state`가 2로 연속 1800주기 나오고, 끼우지 않으면 다음 주기에 우유 단계가 끝난다
- **출처:** REQ-45-A3, REQ-43-A7

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `milk == 'Froth' and pre(milk) == 'Froth' and valve_milk == 0 and pre(valve_milk) == 0` | `milk_halt_ms == min(pre(milk_halt_ms) + ms(100), ms(180000))` | 조건부 증명 |
| C2 | `not (milk == 'Froth' and pre(milk) == 'Froth' and valve_milk == 0 and pre(valve_milk) == 0)` | `milk_halt_ms == ms(0)` | 조건부 증명 |

### MILK-026 쓰지 않은 시간으로 치는 식히기인지 기억

**While** `service_state`가 5(식히는 중)이고 `rinse`가 NoRinse이며, `LatteCooling`이거나 `ReleaseHot`이거나 직전 주기의 `idle_cool`이 1인 동안, 제어기는 `idle_cool`을 1로 하고, 그 밖의 경우에는 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 라떼 뒤나 고장을 해제한 뒤의 식히는 시간을 30분에 넣기 위해 스팀 뒤의 식히기와 구별한다
- **검증:** 시험: 라떼가 끝난 주기부터 18000주기가 지나도록 식히는 중이면 다음 주기에 끄기 시작한다. 쓰지 않은 지 20분에 과열이 났다가 해제되어 식히면 모두 합쳐 30분에 끄기 시작한다. 스팀 뒤의 식히기는 30분에 넣지 않는다
- **출처:** REQ-43-A4, REQ-34-A1, REQ-34-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `service_state == 5 and rinse == 'NoRinse' and (LatteCooling or ReleaseHot or pre(idle_cool) == 1)` | `idle_cool == 1` | 조건부 증명 |
| C2 | `not (service_state == 5 and rinse == 'NoRinse' and (LatteCooling or ReleaseHot or pre(idle_cool) == 1))` | `idle_cool == 0` | 조건부 증명 |

### MILK-027 라떼와 우유 세척 버튼 직전 값 기억

제어기는 매 주기 `latte_seen`을 이번 주기의 `btn_latte` 값으로, `milk_clean_seen`을 이번 주기의 `btn_milk_clean` 값으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 누르고 있던 버튼이 다음 주문이나 세척으로 바뀌지 않게 누르는 순간만 가려낸다
- **검증:** 시험: 예열 중부터 누르고 있으면 준비가 되어도 시작하지 않고, 뗐다가 다시 누르면 시작한다
- **출처:** REQ-43-A4, REQ-48-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `latte_seen == btn_latte and milk_clean_seen == btn_milk_clean` | 증명됨 |

### MILK-028 우유 단계와 기기 상태의 짝

**While** `milk`가 NoMilk가 아니거나 `idle_cool`이 1인 동안, 제어기는 `milk`가 Wash이면 `machine_state`가 3(동작 중), `service_state`가 0(없음), `rinse`가 NoRinse, `phase`가 Idle이게, MilkWait, MilkHeat, Froth, MilkGap 중 하나이면 `latte_active`가 1이고 `pour`가 NoPour이게, MilkHeat, Froth, MilkGap 중 하나이면 `phase`가 Return이게, `idle_cool`이 1이면 `service_state`가 5(식히는 중)이고 `rinse`가 NoRinse이게 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 라떼와 세척이 커피, 온수, 스팀, 헹굼과 겹치지 않는다
- **검증:** 분석: `milk`, `idle_cool`과 `machine_state`, `service_state`, `rinse`, `phase`, `latte_active`의 짝을 모든 시험의 매 주기에 확인한다
- **출처:** REQ-43-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `milk == 'Wash'` | `machine_state == 3 and service_state == 0 and rinse == 'NoRinse' and phase == 'Idle'` | 조건부 증명 |
| C2 | `milk in {'MilkWait', 'MilkHeat', 'Froth', 'MilkGap'}` | `latte_active == 1 and pour == 'NoPour'` | 조건부 증명 |
| C3 | `milk in {'MilkHeat', 'Froth', 'MilkGap'}` | `phase == 'Return'` | 조건부 증명 |
| C4 | `idle_cool == 1` | `service_state == 5 and rinse == 'NoRinse'` | 조건부 증명 |

## 증명된 성질

| ID | 성질 | 식 | 판정 |
|---|---|---|---|
| MILK-P1 | 우유가 나온 라떼가 끝난 뒤 씻지 않은 채 10분이 지났으면 라떼를 시작하지 않는다. 우유 라인은 온수 밸브와 우유 밸브를 열어 펌프를 14.9초 넘게 돌린 세척이 있어야만 씻은 것이 된다. 꺼져 있는 동안에도 같다. 이를 위해 내부 값은 늘 `StateOk`를 지킨다 | `implies(latte_active == 1 and pre(latte_active) == 0, milk_line == 'Clean' or milk_dirty_ms < ms(600000)) and implies(milk_line == 'Clean' and pre(milk_line) != 'Clean', pre(milk) == 'Wash' and pre(milk_ms) >= ms(14900)) and implies(milk == 'Wash', valve_hot_water == 1 and valve_milk == 1 and pump_on == 1) and StateOk` | 증명됨 (2단계 귀납) |
| MILK-P8 | 앞의 라떼가 끝난 뒤 씻지 않은 우유 라인에서 우유가 스팀과 함께 나오기 시작하는 것은 20분이 지나기 전뿐이다. 도중에 오래 멈췄던 라떼도 같다. 이를 위해 2잔의 두 거품 사이에 쉴 때는 `milk_line`이 이미 InUse이다 | `implies(valve_milk == 1 and valve_steam == 1 and pre(milk_line) == 'Dirty', pre(milk_dirty_ms) + ms(100) < ms(1200000)) and implies(milk == 'MilkGap', milk_line == 'InUse')` | 증명됨 (2단계 귀납) |
| MILK-P2 | 켜져 있던 우유 세척 표시는 기기가 꺼지거나 세척이 끝난 주기에만 꺼진다. 이를 위해 세척이 필요한 동안에는 라떼를 만들고 있지 않으며 내부 값은 늘 `StateOk`를 지킨다 | `implies(pre(need_milk_clean) == 1 and need_milk_clean == 0, machine_state == 0 or WashDone) and StateOk` | 증명됨 (2단계 귀납) |
| MILK-P3 | 우유가 스팀과 함께 나오기 시작하는 첫 거품은 보일러가 130.0℃ 이상인 주기에 시작하고, 우유 거품이 나오는 동안 우유통은 끼워져 있다 | `implies(milk == 'Froth' and not (pre(milk) in {'Froth', 'MilkGap'}), boiler_temp_dc >= 1300) and implies(valve_milk == 1 and valve_steam == 1, milk_present == 1)` | 증명됨 (1단계 귀납) |
| MILK-P4 | 라떼의 우유와 스팀은 한 번에 20초를 넘겨 나오지 않고, 두 번째 거품은 2잔일 때만 나온다. 우유 밸브가 열린 동안 스팀 밸브와 온수 밸브 가운데 정확히 하나가 함께 열려 있다. 이를 위해 내부 값은 늘 `StateOk`를 지킨다 | `implies(milk == 'Froth', milk_ms < ms(20000)) and implies(milk_count == 1, two_cup == 1) and implies(valve_milk == 1, valve_steam + valve_hot_water == 1) and StateOk` | 증명됨 (2단계 귀납) |
| MILK-P5 | 우유 세척은 15초를 넘기지 않고, 식히던 기기가 세척을 시작하는 주기에 보일러는 95.0℃ 이하이다. 이를 위해 내부 값은 늘 `StateOk`를 지킨다 | `implies(milk == 'Wash', milk_ms < ms(15000)) and implies(milk == 'Wash' and pre(service_state) == 5, boiler_temp_dc <= 950) and StateOk` | 증명됨 (2단계 귀납) |
| MILK-P6 | 라떼에 쓸 스팀을 데우는 시간은 한 번에 300초, 통이 빠져 멈춘 우유 거품은 한 번에 180초를 넘지 않는다 | `implies(milk == 'MilkHeat', milk_ms < ms(300000)) and implies(milk == 'Froth', milk_halt_ms < ms(180000))` | 증명됨 (1단계 귀납) |
| MILK-P7 | 라떼가 끝나는 주기에 하던 일 중단(`WorkStop`)도 유닛 걸림도 아니면, 직전 주기에 남은 우유 단계가 없었거나 이번 주기에 우유 단계가 끝났다. 우유를 기다리다 빼먹고 끝나지 않는다. 이를 위해 내부 값은 늘 `StateOk`를 지킨다 | `implies(pre(latte_active) == 1 and phase == 'Idle' and not WorkStop and fault_code != 4, pre(milk) == 'NoMilk' or MilkEnd) and implies(pre(milk) == 'MilkWait' and pre(phase) == 'Rest' and phase == 'Return', milk == 'MilkHeat') and StateOk` | 증명됨 (2단계 귀납) |

## 확인한 상황

솔버가 조건마다 경계의 안팎을 골라 사람에게 보여 준 예입니다. 빌드할 때마다 계약이 지금도 같은 결과를 내는지 다시 증명합니다.

| ID | 상황 | 결과 | 사람 확인 |
|---|---|---|---|
| milk-S1 | 보일러 95.1℃, 원위치 스위치 0, 물통 빠짐, 물 보충 표시 꺼짐, 직전 주기에 펌프 켜짐, 직전 주기에 온수·스팀 상태 없음, 직전 주기에 고장 번호 없음, 직전 주기에 이번 유닛 동작 시간 0.999초, 직전 주기에 유닛에 든 원두 0초, 직전 주기에 물이 안 흐른 시간 0초, 직전 주기에 헹굼 단계 관계없음 → 상태 꺼짐, 고장 번호 없음 (`boiler_temp_dc`=951, `unit_at_home`=0, `tank_present`=0, `need_water`=0, `pre(pump_on)`=1, `pre(service_state)`=0, `pre(fault_code)`=0, `pre(move_ms)`=999, `pre(bean_ms)`=0, `pre(dry_ms)`=0, `pre(rinse)`=NoRinse) | `machine_state`=0, `fault_code`=0 | 확인 필요 |
| milk-S2 | 에스프레소 버튼 안 눌림, 보일러 87.9℃, 물통 끼워짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참 아님, 찌꺼기통 끼워짐, 라떼 버튼 눌림, 우유통 끼워짐, 히터 켜짐, 직전 주기에 고장 번호 없음, 직전 주기에 이번 유닛 동작 시간 0.999초, 직전 주기에 건너뛴 켤 때 헹굼이 남음 아님, 직전 주기에 기억한 전원 버튼 안 눌림, 직전 주기에 찌꺼기 잔 수 5잔, 직전 주기에 켠 뒤로 커피를 뽑음 아님, 직전 주기에 기억한 라떼 버튼 안 눌림, 직전 주기에 우유 단계 우유 라인 세척 중, 직전 주기에 이번 우유 단계 시간 14.9초, 직전 주기에 씻지 않고 지난 시간 0.1초 → 상태 예열 중, 고장 번호 없음 (`btn_espresso`=0, `boiler_temp_dc`=879, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `btn_latte`=1, `milk_present`=1, `heater_on`=1, `pre(fault_code)`=0, `pre(move_ms)`=999, `pre(rinse_owed)`=0, `pre(power_seen)`=0, `pre(grounds_count)`=5, `pre(coffee_made)`=0, `pre(latte_seen)`=0, `pre(milk)`=Wash, `pre(milk_ms)`=14900, `pre(milk_dirty_ms)`=100) | `machine_state`=1, `fault_code`=0 | 확인 필요 |
| milk-S3 | 전원 버튼 눌림, 보일러 87.9℃, 히터 켜짐, 직전 주기에 켠 뒤로 커피를 뽑음 아님, 직전 주기에 우유 단계 우유 라인 세척 중, 직전 주기에 이번 우유 단계 시간 14.9초 → 상태 예열 중 (`btn_power`=1, `boiler_temp_dc`=879, `heater_on`=1, `pre(coffee_made)`=0, `pre(milk)`=Wash, `pre(milk_ms)`=14900) | `machine_state`=1 | 확인 필요 |
| milk-S4 | 헹굼 단계 끄기 전 기다리는 중, 직전 주기에 우유 단계 우유 라인 세척 중 → 상태 동작 중 (`rinse`=OffWait, `pre(milk)`=Wash) | `machine_state`=3 | 확인 필요 |
| milk-S5 | 전원 버튼 눌림, 직전 주기에 기억한 전원 버튼 안 눌림, 직전 주기에 유닛에 든 원두 0.001초, 직전 주기에 켠 뒤로 커피를 뽑음 맞음, 직전 주기에 우유 단계 우유 라인 세척 중 → 상태 꺼짐 (`btn_power`=1, `pre(power_seen)`=0, `pre(bean_ms)`=1, `pre(coffee_made)`=1, `pre(milk)`=Wash) | `machine_state`=0 | 확인 필요 |
| milk-S6 | 보일러 95.1℃, 원위치 스위치 1, 물받이 빠짐, 꺼질 예정 맞음, 우유 라인 표시 우유 거품 나오는 중, 이번 우유 단계 시간 19.999초, 직전 주기에 만드는 잔 수 1잔, 직전 주기에 유닛에 든 원두 0초, 직전 주기에 켠 뒤로 커피를 뽑음 맞음, 직전 주기에 우유 밸브 닫힘, 직전 주기에 우유 거품이 멈춘 시간 179.899초 → 상태 동작 중, 온수·스팀 상태 없음, 고장 번호 없음, 헹굼 단계 관계없음, 우유 밸브 닫힘, 우유 단계 우유 거품 중, 우유 거품이 멈춘 시간 179.999초 (`boiler_temp_dc`=951, `unit_at_home`=1, `tray_present`=0, `off_pending`=1, `milk_state`=2, `milk_ms`=19999, `pre(two_cup)`=0, `pre(bean_ms)`=0, `pre(coffee_made)`=1, `pre(valve_milk)`=0, `pre(milk_halt_ms)`=179899) | `machine_state`=3, `service_state`=0, `fault_code`=0, `rinse`=NoRinse, `valve_milk`=0, `milk`=Froth, `milk_halt_ms`=179999 | 확인 필요 |
| milk-S7 | 전원 버튼 안 눌림, 보일러 95.1℃, 원위치 스위치 1, 물통 끼워짐, 물받이 빠짐, 우유통 끼워짐, 상태 동작 중, 찌꺼기통이 빠진 시간 0초, 직전 주기에 꺼질 예정 맞음, 직전 주기에 우유 밸브 닫힘, 직전 주기에 우유 단계 우유 거품 중, 직전 주기에 우유 거품이 멈춘 시간 179.9초 → 온수·스팀 상태 식히는 중, 고장 번호 없음, 헹굼 단계 끄기 전 식히는 중, 우유 밸브 닫힘, 우유 단계 없음, 우유 거품이 멈춘 시간 0초 (`btn_power`=0, `boiler_temp_dc`=951, `unit_at_home`=1, `tank_present`=1, `tray_present`=0, `milk_present`=1, `machine_state`=3, `grounds_out_ms`=0, `pre(off_pending)`=1, `pre(valve_milk)`=0, `pre(milk)`=Froth, `pre(milk_halt_ms)`=179900) | `service_state`=5, `fault_code`=0, `rinse`=OffCool, `valve_milk`=0, `milk`=NoMilk, `milk_halt_ms`=0 | 확인 필요 |
| milk-S8 | 보일러 95.1℃, 원위치 스위치 1, 물받이 빠짐, 우유 라인 표시 우유 거품 나오는 중, 직전 주기에 꺼질 예정 맞음, 직전 주기에 만드는 잔 수 1잔, 직전 주기에 유닛에 든 원두 0초, 직전 주기에 켠 뒤로 커피를 뽑음 맞음, 직전 주기에 이번 우유 단계 시간 299.9초 → 상태 동작 중, 온수·스팀 상태 없음, 고장 번호 없음, 헹굼 단계 관계없음, 우유 밸브 닫힘, 우유 단계 우유 거품 중, 우유 거품이 멈춘 시간 0초 (`boiler_temp_dc`=951, `unit_at_home`=1, `tray_present`=0, `milk_state`=2, `pre(off_pending)`=1, `pre(two_cup)`=0, `pre(bean_ms)`=0, `pre(coffee_made)`=1, `pre(milk_ms)`=299900) | `machine_state`=3, `service_state`=0, `fault_code`=0, `rinse`=NoRinse, `valve_milk`=0, `milk`=Froth, `milk_halt_ms`=0 | 확인 필요 |
| milk-S9 | 보일러 129.0℃, 원위치 스위치 1, 꺼질 예정 맞음, 직전 주기에 유닛에 든 원두 0초, 직전 주기에 켠 뒤로 커피를 뽑음 맞음, 직전 주기에 우유 밸브 닫힘, 직전 주기에 우유 단계 우유 거품 중, 직전 주기에 우유 거품이 멈춘 시간 179.901초 → 상태 동작 중, 온수·스팀 상태 없음, 고장 번호 없음, 헹굼 단계 관계없음, 우유 밸브 열림, 우유 단계 우유 거품 중, 우유 거품이 멈춘 시간 0초 (`boiler_temp_dc`=1290, `unit_at_home`=1, `off_pending`=1, `pre(bean_ms)`=0, `pre(coffee_made)`=1, `pre(valve_milk)`=0, `pre(milk)`=Froth, `pre(milk_halt_ms)`=179901) | `machine_state`=3, `service_state`=0, `fault_code`=0, `rinse`=NoRinse, `valve_milk`=1, `milk`=Froth, `milk_halt_ms`=0 | 확인 필요 |
| milk-S10 | 보일러 128.9℃, 원위치 스위치 1, 물받이 빠짐, 꺼질 예정 맞음, 끝낸 우유 거품 0번, 직전 주기에 유닛에 든 원두 0초, 직전 주기에 켠 뒤로 커피를 뽑음 맞음, 직전 주기에 우유 밸브 열림, 직전 주기에 우유 거품이 멈춘 시간 179.901초 → 상태 동작 중, 온수·스팀 상태 없음, 고장 번호 없음, 헹굼 단계 관계없음, 우유 밸브 닫힘, 우유 단계 우유 거품 중, 우유 거품이 멈춘 시간 0초 (`boiler_temp_dc`=1289, `unit_at_home`=1, `tray_present`=0, `off_pending`=1, `milk_count`=0, `pre(bean_ms)`=0, `pre(coffee_made)`=1, `pre(valve_milk)`=1, `pre(milk_halt_ms)`=179901) | `machine_state`=3, `service_state`=0, `fault_code`=0, `rinse`=NoRinse, `valve_milk`=0, `milk`=Froth, `milk_halt_ms`=0 | 확인 필요 |
| milk-S11 | 전원 버튼 안 눌림, 에스프레소 버튼 안 눌림, 보일러 87.9℃, 스팀 버튼 안 눌림, 물통 빠짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참 아님, 찌꺼기통 끼워짐, 아메리카노 버튼 안 눌림, 라떼 버튼 눌림, 우유통 끼워짐, 유닛 모터 압착 방향, 직전 주기에 상태 준비, 직전 주기에 건너뛴 켤 때 헹굼이 남음 아님, 직전 주기에 찌꺼기 잔 수 5잔, 직전 주기에 쓰지 않은 시간 0.1초, 직전 주기에 기억한 라떼 버튼 안 눌림, 직전 주기에 씻지 않고 지난 시간 0.1초 → 상태 예열 중, 온수·스팀 상태 없음, 고장 번호 없음, 커피 단계 없음 (`btn_power`=0, `btn_espresso`=0, `boiler_temp_dc`=879, `btn_steam`=0, `tank_present`=0, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `btn_americano`=0, `btn_latte`=1, `milk_present`=1, `unit_motor`=1, `pre(machine_state)`=2, `pre(rinse_owed)`=0, `pre(grounds_count)`=5, `pre(idle_ms)`=100, `pre(latte_seen)`=0, `pre(milk_dirty_ms)`=100) | `machine_state`=1, `service_state`=0, `fault_code`=0, `phase`=Idle | 확인 필요 |
| milk-S12 | 전원 버튼 안 눌림, 에스프레소 버튼 안 눌림, 보일러 87.9℃, 스팀 버튼 안 눌림, 물통 끼워짐, 남은 물 99mL, 물받이 끼워짐, 물받이 가득 참 아님, 찌꺼기통 끼워짐, 아메리카노 버튼 안 눌림, 라떼 버튼 눌림, 우유통 끼워짐, 유닛 모터 압착 방향, 직전 주기에 상태 준비, 직전 주기에 건너뛴 켤 때 헹굼이 남음 아님, 직전 주기에 찌꺼기 잔 수 5잔, 직전 주기에 쓰지 않은 시간 0.1초, 직전 주기에 기억한 라떼 버튼 안 눌림, 직전 주기에 씻지 않고 지난 시간 0.1초 → 상태 예열 중, 온수·스팀 상태 없음, 고장 번호 없음, 커피 단계 없음 (`btn_power`=0, `btn_espresso`=0, `boiler_temp_dc`=879, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=99, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `btn_americano`=0, `btn_latte`=1, `milk_present`=1, `unit_motor`=1, `pre(machine_state)`=2, `pre(rinse_owed)`=0, `pre(grounds_count)`=5, `pre(idle_ms)`=100, `pre(latte_seen)`=0, `pre(milk_dirty_ms)`=100) | `machine_state`=1, `service_state`=0, `fault_code`=0, `phase`=Idle | 확인 필요 |
| milk-S13 | 전원 버튼 안 눌림, 에스프레소 버튼 안 눌림, 보일러 87.9℃, 스팀 버튼 안 눌림, 물통 끼워짐, 남은 물 100mL, 물받이 빠짐, 물받이 가득 참 아님, 찌꺼기통 끼워짐, 라떼 버튼 눌림, 우유통 끼워짐, 유닛을 보낼 위치 원위치, 직전 주기에 상태 준비, 직전 주기에 건너뛴 켤 때 헹굼이 남음 아님, 직전 주기에 찌꺼기 잔 수 5잔, 직전 주기에 쓰지 않은 시간 0.1초, 직전 주기에 기억한 라떼 버튼 안 눌림, 직전 주기에 씻지 않고 지난 시간 0.1초 → 상태 예열 중, 온수·스팀 상태 없음, 고장 번호 없음, 커피 단계 없음 (`btn_power`=0, `btn_espresso`=0, `boiler_temp_dc`=879, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=0, `tray_full`=0, `grounds_present`=1, `btn_latte`=1, `milk_present`=1, `unit_goal`=2, `pre(machine_state)`=2, `pre(rinse_owed)`=0, `pre(grounds_count)`=5, `pre(idle_ms)`=100, `pre(latte_seen)`=0, `pre(milk_dirty_ms)`=100) | `machine_state`=1, `service_state`=0, `fault_code`=0, `phase`=Idle | 확인 필요 |
| milk-S14 | 전원 버튼 안 눌림, 에스프레소 버튼 안 눌림, 보일러 87.9℃, 스팀 버튼 안 눌림, 물통 끼워짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참 맞음, 찌꺼기통 끼워짐, 라떼 버튼 눌림, 우유통 끼워짐, 유닛 모터 압착 방향, 직전 주기에 상태 준비, 직전 주기에 건너뛴 켤 때 헹굼이 남음 아님, 직전 주기에 찌꺼기 잔 수 5잔, 직전 주기에 쓰지 않은 시간 0.1초, 직전 주기에 기억한 라떼 버튼 안 눌림, 직전 주기에 씻지 않고 지난 시간 0.1초 → 상태 예열 중, 온수·스팀 상태 없음, 고장 번호 없음, 커피 단계 없음 (`btn_power`=0, `btn_espresso`=0, `boiler_temp_dc`=879, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=1, `grounds_present`=1, `btn_latte`=1, `milk_present`=1, `unit_motor`=1, `pre(machine_state)`=2, `pre(rinse_owed)`=0, `pre(grounds_count)`=5, `pre(idle_ms)`=100, `pre(latte_seen)`=0, `pre(milk_dirty_ms)`=100) | `machine_state`=1, `service_state`=0, `fault_code`=0, `phase`=Idle | 확인 필요 |
| milk-S15 | 에스프레소 버튼 안 눌림, 보일러 87.9℃, 물통 끼워짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참 아님, 라떼 버튼 눌림, 우유통 끼워짐, 온수·스팀 상태 없음, 유닛을 보낼 위치 원위치, 헹굼 단계 관계없음, 우유 단계 없음, 직전 주기에 상태 준비, 직전 주기에 찌꺼기 잔 수 5잔, 직전 주기에 기억한 라떼 버튼 안 눌림, 직전 주기에 씻지 않고 지난 시간 0.1초 → 상태 예열 중, 고장 번호 없음 (`btn_espresso`=0, `boiler_temp_dc`=879, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `btn_latte`=1, `milk_present`=1, `service_state`=0, `unit_goal`=2, `rinse`=NoRinse, `milk`=NoMilk, `pre(machine_state)`=2, `pre(grounds_count)`=5, `pre(latte_seen)`=0, `pre(milk_dirty_ms)`=100) | `machine_state`=1, `fault_code`=0 | 확인 필요 |
| milk-S16 | 전원 버튼 안 눌림, 에스프레소 버튼 안 눌림, 보일러 87.9℃, 원위치 스위치 0, 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 물통 끼워짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참 아님, 찌꺼기통 끼워짐, 확인 버튼 눌림, 라떼 버튼 눌림, 우유 세척 버튼 안 눌림, 우유통 끼워짐, 직전 주기에 상태 준비, 직전 주기에 이번 유닛 동작 시간 0.899초, 직전 주기에 건너뛴 켤 때 헹굼이 남음 아님, 직전 주기에 기억한 확인 버튼 안 눌림, 직전 주기에 찌꺼기 잔 수 10잔, 직전 주기에 찌꺼기통이 빠진 시간 4.999초, 직전 주기에 쓰지 않은 시간 0.1초, 직전 주기에 기억한 라떼 버튼 안 눌림, 직전 주기에 씻지 않고 지난 시간 0.1초 → 상태 예열 중, 온수·스팀 상태 없음, 고장 번호 없음 (`btn_power`=0, `btn_espresso`=0, `boiler_temp_dc`=879, `unit_at_home`=0, `btn_hot_water`=0, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `btn_ack`=1, `btn_latte`=1, `btn_milk_clean`=0, `milk_present`=1, `pre(machine_state)`=2, `pre(move_ms)`=899, `pre(rinse_owed)`=0, `pre(ack_seen)`=0, `pre(grounds_count)`=10, `pre(grounds_out_ms)`=4999, `pre(idle_ms)`=100, `pre(latte_seen)`=0, `pre(milk_dirty_ms)`=100) | `machine_state`=1, `service_state`=0, `fault_code`=0 | 확인 필요 |
| milk-S17 | 에스프레소 버튼 안 눌림, 남은 물 100mL, 라떼 버튼 눌림, 우유통 끼워짐, 헹굼 단계 켤 때 헹굼을 기다리는 중, 직전 주기에 상태 준비, 직전 주기에 찌꺼기 잔 수 5잔, 직전 주기에 기억한 라떼 버튼 안 눌림, 직전 주기에 씻지 않고 지난 시간 0.1초 → 상태 예열 중, 온수·스팀 상태 없음, 고장 번호 없음 (`btn_espresso`=0, `tank_level_ml`=100, `btn_latte`=1, `milk_present`=1, `rinse`=StartWait, `pre(machine_state)`=2, `pre(grounds_count)`=5, `pre(latte_seen)`=0, `pre(milk_dirty_ms)`=100) | `machine_state`=1, `service_state`=0, `fault_code`=0 | 확인 필요 |
| milk-S18 | 에스프레소 버튼 안 눌림, 보일러 87.9℃, 물통 끼워짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참 아님, 찌꺼기통 끼워짐, 라떼 버튼 눌림, 우유통 끼워짐, 쓰지 않은 시간 0.2초, 씻지 않고 지난 시간 0.2초, 직전 주기에 상태 준비, 직전 주기에 건너뛴 켤 때 헹굼이 남음 아님, 직전 주기에 찌꺼기 잔 수 5잔, 직전 주기에 기억한 라떼 버튼 안 눌림 → 상태 예열 중, 온수·스팀 상태 없음, 고장 번호 4(유닛 걸림) (`btn_espresso`=0, `boiler_temp_dc`=879, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `btn_latte`=1, `milk_present`=1, `idle_ms`=200, `milk_dirty_ms`=200, `pre(machine_state)`=2, `pre(rinse_owed)`=0, `pre(grounds_count)`=5, `pre(latte_seen)`=0) | `machine_state`=1, `service_state`=0, `fault_code`=4 | 확인 필요 |
| milk-S19 | 남은 물 160mL, 라떼 버튼 눌림, 우유통 끼워짐, 음료 표시 아메리카노, 직전 주기에 상태 준비, 직전 주기에 기억한 라떼 버튼 안 눌림, 직전 주기에 씻지 않고 지난 시간 0.1초 → 상태 동작 중, 온수·스팀 상태 없음, 고장 번호 없음 (`tank_level_ml`=160, `btn_latte`=1, `milk_present`=1, `drink_type`=2, `pre(machine_state)`=2, `pre(latte_seen)`=0, `pre(milk_dirty_ms)`=100) | `machine_state`=3, `service_state`=0, `fault_code`=0 | 확인 필요 |
| milk-S20 | 에스프레소 버튼 안 눌림, 보일러 87.9℃, 원위치 스위치 0, 물통 끼워짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참 아님, 찌꺼기통 끼워짐, 확인 버튼 눌림, 라떼 버튼 눌림, 우유통 끼워짐, 켠 뒤로 준비가 된 적 없음, 직전 주기에 상태 준비, 직전 주기에 이번 유닛 동작 시간 0.999초, 직전 주기에 건너뛴 켤 때 헹굼이 남음 아님, 직전 주기에 기억한 확인 버튼 안 눌림, 직전 주기에 찌꺼기 잔 수 5잔, 직전 주기에 기억한 라떼 버튼 안 눌림, 직전 주기에 씻지 않고 지난 시간 0.1초 → 상태 꺼짐, 온수·스팀 상태 없음, 고장 번호 없음 (`btn_espresso`=0, `boiler_temp_dc`=879, `unit_at_home`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `btn_ack`=1, `btn_latte`=1, `milk_present`=1, `ready_seen`=0, `pre(machine_state)`=2, `pre(move_ms)`=999, `pre(rinse_owed)`=0, `pre(ack_seen)`=0, `pre(grounds_count)`=5, `pre(latte_seen)`=0, `pre(milk_dirty_ms)`=100) | `machine_state`=0, `service_state`=0, `fault_code`=0 | 확인 필요 |
| milk-S21 | 전원 버튼 안 눌림, 에스프레소 버튼 안 눌림, 보일러 87.9℃, 원위치 스위치 1, 압착 위치 스위치 1, 물통 끼워짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참 아님, 찌꺼기통 끼워짐, 라떼 버튼 눌림, 우유통 끼워짐, 직전 주기에 상태 준비, 직전 주기에 고장 번호 없음, 직전 주기에 건너뛴 켤 때 헹굼이 남음 아님, 직전 주기에 찌꺼기 잔 수 5잔, 직전 주기에 기억한 라떼 버튼 안 눌림, 직전 주기에 씻지 않고 지난 시간 0.1초 → 상태 꺼짐, 온수·스팀 상태 없음, 고장 번호 없음 (`btn_power`=0, `btn_espresso`=0, `boiler_temp_dc`=879, `unit_at_home`=1, `unit_at_press`=1, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `btn_latte`=1, `milk_present`=1, `pre(machine_state)`=2, `pre(fault_code)`=0, `pre(rinse_owed)`=0, `pre(grounds_count)`=5, `pre(latte_seen)`=0, `pre(milk_dirty_ms)`=100) | `machine_state`=0, `service_state`=0, `fault_code`=0 | 확인 필요 |
| milk-S22 | 보일러 160.1℃, 물통 끼워짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참 아님, 찌꺼기통 끼워짐, 라떼 버튼 눌림, 우유통 끼워짐, 직전 주기에 상태 준비, 직전 주기에 찌꺼기 잔 수 5잔, 직전 주기에 기억한 라떼 버튼 안 눌림, 직전 주기에 씻지 않고 지난 시간 0.1초 → 고장 번호 1(온도 센서), 커피 단계 없음 (`boiler_temp_dc`=1601, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `btn_latte`=1, `milk_present`=1, `pre(machine_state)`=2, `pre(grounds_count)`=5, `pre(latte_seen)`=0, `pre(milk_dirty_ms)`=100) | `fault_code`=1, `phase`=Idle | 확인 필요 |
| milk-S23 | 에스프레소 버튼 안 눌림, 보일러 145.0℃, 물통 끼워짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참 아님, 찌꺼기통 끼워짐, 아메리카노 버튼 눌림, 확인 버튼 눌림, 라떼 버튼 눌림, 우유통 빠짐, 직전 주기에 상태 준비, 직전 주기에 이번 유닛 동작 시간 0.999초, 직전 주기에 기억한 확인 버튼 안 눌림, 직전 주기에 기억한 아메리카노 버튼 안 눌림, 직전 주기에 찌꺼기 잔 수 5잔, 직전 주기에 기억한 라떼 버튼 안 눌림 → 고장 번호 없음, 커피 단계 없음 (`btn_espresso`=0, `boiler_temp_dc`=1450, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `btn_americano`=1, `btn_ack`=1, `btn_latte`=1, `milk_present`=0, `pre(machine_state)`=2, `pre(move_ms)`=999, `pre(ack_seen)`=0, `pre(americano_seen)`=0, `pre(grounds_count)`=5, `pre(latte_seen)`=0) | `fault_code`=0, `phase`=Idle | 확인 필요 |
| milk-S24 | 전원 버튼 안 눌림, 물통 끼워짐, 남은 물 159mL, 물받이 끼워짐, 물받이 가득 참 아님, 찌꺼기통 끼워짐, 아메리카노 버튼 눌림, 2잔 스위치 1잔, 라떼 버튼 눌림, 헹굼 단계 끄기 전 기다리는 중, 직전 주기에 상태 준비, 직전 주기에 기억한 아메리카노 버튼 안 눌림, 직전 주기에 찌꺼기 잔 수 5잔, 직전 주기에 기억한 라떼 버튼 안 눌림 → 고장 번호 없음, 커피 단계 없음 (`btn_power`=0, `tank_present`=1, `tank_level_ml`=159, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `btn_americano`=1, `two_cup_sw`=0, `btn_latte`=1, `rinse`=OffWait, `pre(machine_state)`=2, `pre(americano_seen)`=0, `pre(grounds_count)`=5, `pre(latte_seen)`=0) | `fault_code`=0, `phase`=Idle | 확인 필요 |
| milk-S25 | 에스프레소 버튼 안 눌림, 보일러 130.0℃, 압착 위치 스위치 0, 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 남은 물 160mL, 아메리카노 버튼 안 눌림, 2잔 스위치 1잔, 우유 세척 버튼 눌림, 유닛 모터 원위치 방향, 이번 커피 단계 시간 0초, 직전 주기에 커피 단계 없음, 직전 주기에 기억한 에스프레소 버튼 안 눌림, 직전 주기에 기억한 아메리카노 버튼 안 눌림, 직전 주기에 찌꺼기 잔 수 9잔, 직전 주기에 찌꺼기통이 빠진 시간 0.1초, 직전 주기에 기억한 우유 세척 버튼 안 눌림, 직전 주기에 이번 우유 단계 시간 14.899초, 직전 주기에 씻지 않고 지난 시간 599.9초 → 상태 동작 중, 온수·스팀 상태 없음, 고장 번호 없음, 커피 단계 원위치 대기, 라떼 제조 표시 켜짐, 우유 단계 추출이 끝나기를 기다림 (`btn_espresso`=0, `boiler_temp_dc`=1300, `unit_at_press`=0, `btn_hot_water`=0, `btn_steam`=0, `tank_level_ml`=160, `btn_americano`=0, `two_cup_sw`=0, `btn_milk_clean`=1, `unit_motor`=2, `phase_ms`=0, `pre(phase)`=Idle, `pre(espresso_seen)`=0, `pre(americano_seen)`=0, `pre(grounds_count)`=9, `pre(grounds_out_ms)`=100, `pre(milk_clean_seen)`=0, `pre(milk_ms)`=14899, `pre(milk_dirty_ms)`=599900) | `machine_state`=3, `service_state`=0, `fault_code`=0, `phase`=WaitHome, `latte_active`=1, `milk`=MilkWait | 확인 필요 |
| milk-S26 | 보일러 92.9℃, 압착 위치 스위치 1, 남은 물 100mL, 찌꺼기통 끼워짐, 아메리카노 버튼 눌림, 확인 버튼 눌림, 라떼 버튼 눌림, 우유통 끼워짐, 우유 라인 표시 세척 중, 직전 주기에 온수·스팀 상태 없음, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 기억한 전원 버튼 안 눌림, 직전 주기에 기억한 에스프레소 버튼 안 눌림, 직전 주기에 기억한 온수 버튼 안 눌림, 직전 주기에 기억한 스팀 버튼 안 눌림, 직전 주기에 기억한 확인 버튼 안 눌림, 직전 주기에 기억한 아메리카노 버튼 안 눌림, 직전 주기에 이번 온수·스팀 상태 시간 299.9초, 직전 주기에 찌꺼기 잔 수 5잔, 직전 주기에 기억한 라떼 버튼 안 눌림, 직전 주기에 이번 우유 단계 시간 299.9초, 직전 주기에 씻지 않고 지난 시간 599.9초 → 상태 동작 중, 온수·스팀 상태 없음, 고장 번호 없음, 커피 단계 없음, 우유 밸브 열림, 라떼 제조 표시 꺼짐, 우유 단계 우유 라인 세척 중 (`boiler_temp_dc`=929, `unit_at_press`=1, `tank_level_ml`=100, `grounds_present`=1, `btn_americano`=1, `btn_ack`=1, `btn_latte`=1, `milk_present`=1, `milk_state`=3, `pre(service_state)`=0, `pre(fault_code)`=4, `pre(power_seen)`=0, `pre(espresso_seen)`=0, `pre(hot_water_seen)`=0, `pre(steam_seen)`=0, `pre(ack_seen)`=0, `pre(americano_seen)`=0, `pre(service_ms)`=299900, `pre(grounds_count)`=5, `pre(latte_seen)`=0, `pre(milk_ms)`=299900, `pre(milk_dirty_ms)`=599900) | `machine_state`=3, `service_state`=0, `fault_code`=0, `phase`=Idle, `valve_milk`=1, `latte_active`=0, `milk`=Wash | 확인 필요 |
| milk-S27 | 에스프레소 버튼 눌림, 원위치 스위치 0, 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 남은 물 160mL, 아메리카노 버튼 눌림, 2잔 스위치 1잔, 우유 세척 버튼 눌림, 히터 켜짐, 이번 커피 단계 시간 0초, 직전 주기에 기억한 에스프레소 버튼 눌림, 직전 주기에 기억한 아메리카노 버튼 눌림, 직전 주기에 찌꺼기 잔 수 10잔, 직전 주기에 기억한 우유 세척 버튼 안 눌림, 직전 주기에 이번 우유 단계 시간 0.1초, 직전 주기에 우유 라인 안 씻은 상태, 직전 주기에 씻지 않고 지난 시간 599.899초 → 상태 동작 중, 온수·스팀 상태 없음, 고장 번호 없음, 커피 단계 원위치 대기, 라떼 제조 표시 켜짐, 우유 단계 추출이 끝나기를 기다림 (`btn_espresso`=1, `unit_at_home`=0, `btn_hot_water`=0, `btn_steam`=0, `tank_level_ml`=160, `btn_americano`=1, `two_cup_sw`=0, `btn_milk_clean`=1, `heater_on`=1, `phase_ms`=0, `pre(espresso_seen)`=1, `pre(americano_seen)`=1, `pre(grounds_count)`=10, `pre(milk_clean_seen)`=0, `pre(milk_ms)`=100, `pre(milk_line)`=Dirty, `pre(milk_dirty_ms)`=599899) | `machine_state`=3, `service_state`=0, `fault_code`=0, `phase`=WaitHome, `latte_active`=1, `milk`=MilkWait | 확인 필요 |
| milk-S28 | 전원 버튼 안 눌림, 보일러 95.1℃, 원위치 스위치 1, 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참 아님, 찌꺼기통 빠짐, 우유 세척 버튼 눌림, 우유통 끼워짐, 유닛을 보낼 위치 압착 위치, 만드는 잔 수 2잔, 직전 주기에 꺼질 예정 아님, 직전 주기에 라떼 제조 표시 켜짐, 직전 주기에 기억한 우유 세척 버튼 안 눌림, 직전 주기에 우유 단계 없음, 직전 주기에 이번 우유 단계 시간 299.9초, 직전 주기에 끝낸 우유 거품 0번, 직전 주기에 우유 거품이 멈춘 시간 0.1초 → 온수·스팀 상태 없음, 고장 번호 없음, 커피 단계 압착, 라떼 제조 표시 켜짐, 우유 단계 없음 (`btn_power`=0, `boiler_temp_dc`=951, `unit_at_home`=1, `btn_hot_water`=0, `btn_steam`=0, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `grounds_present`=0, `btn_milk_clean`=1, `milk_present`=1, `unit_goal`=1, `two_cup`=1, `pre(off_pending)`=0, `pre(latte_active)`=1, `pre(milk_clean_seen)`=0, `pre(milk)`=NoMilk, `pre(milk_ms)`=299900, `pre(milk_count)`=0, `pre(milk_halt_ms)`=100) | `service_state`=0, `fault_code`=0, `phase`=Press, `latte_active`=1, `milk`=NoMilk | 확인 필요 |
| milk-S29 | 물통 빠짐, 우유통 빠짐, 히터 꺼짐, 우유 라인 표시 데우는 중 → 고장 번호 없음, 커피 단계 원위치로 복귀, 라떼 제조 표시 켜짐, 우유 단계 스팀 온도로 데우는 중 (`tank_present`=0, `milk_present`=0, `heater_on`=0, `milk_state`=1) | `fault_code`=0, `phase`=Return, `latte_active`=1, `milk`=MilkHeat | 확인 필요 |
| milk-S30 | 물통 빠짐, 상태 동작 중, 온수·스팀 상태 없음, 직전 주기에 커피 단계 원위치 대기, 직전 주기에 우유 단계 추출이 끝나기를 기다림 → 고장 번호 없음, 커피 단계 원위치로 복귀, 라떼 제조 표시 꺼짐, 우유 단계 없음 (`tank_present`=0, `machine_state`=3, `service_state`=0, `pre(phase)`=WaitHome, `pre(milk)`=MilkWait) | `fault_code`=0, `phase`=Return, `latte_active`=0, `milk`=NoMilk | 확인 필요 |
| milk-S31 | 물통 빠짐, 유닛 이동 멈춤 맞음, 직전 주기에 커피 단계 분쇄, 직전 주기에 우유 단계 추출이 끝나기를 기다림 → 고장 번호 없음, 커피 단계 원위치로 복귀, 라떼 제조 표시 꺼짐, 우유 단계 없음 (`tank_present`=0, `unit_paused`=1, `pre(phase)`=Grind, `pre(milk)`=MilkWait) | `fault_code`=0, `phase`=Return, `latte_active`=0, `milk`=NoMilk | 확인 필요 |
| milk-S32 | 물통 빠짐, 유닛 이동 멈춤 맞음, 직전 주기에 커피 단계 압착, 직전 주기에 우유 단계 추출이 끝나기를 기다림 → 고장 번호 없음, 커피 단계 원위치로 복귀, 라떼 제조 표시 꺼짐, 우유 단계 없음 (`tank_present`=0, `unit_paused`=1, `pre(phase)`=Press, `pre(milk)`=MilkWait) | `fault_code`=0, `phase`=Return, `latte_active`=0, `milk`=NoMilk | 확인 필요 |
| milk-S33 | 물통 빠짐, 물받이 빠짐, 상태 동작 중, 직전 주기에 커피 단계 추출, 직전 주기에 이번 커피 단계 시간 0.1초, 직전 주기에 우유 단계 추출이 끝나기를 기다림 → 고장 번호 없음, 커피 단계 압력 빼기, 라떼 제조 표시 꺼짐, 우유 단계 없음 (`tank_present`=0, `tray_present`=0, `machine_state`=3, `pre(phase)`=Brew, `pre(phase_ms)`=100, `pre(milk)`=MilkWait) | `fault_code`=0, `phase`=Rest, `latte_active`=0, `milk`=NoMilk | 확인 필요 |
| milk-S34 | 남은 물 100mL, 아메리카노 버튼 눌림, 유닛을 보낼 위치 원위치, 우유 단계 추출이 끝나기를 기다림, 직전 주기에 상태 준비, 직전 주기에 기억한 아메리카노 버튼 안 눌림 → 고장 번호 없음, 커피 단계 원위치 대기, 라떼 제조 표시 켜짐 (`tank_level_ml`=100, `btn_americano`=1, `unit_goal`=2, `milk`=MilkWait, `pre(machine_state)`=2, `pre(americano_seen)`=0) | `fault_code`=0, `phase`=WaitHome, `latte_active`=1 | 확인 필요 |
| milk-S35 | 남은 물 159mL, 2잔 스위치 1잔, 유닛을 보낼 위치 원위치, 물 모자람 알림 남은 시간 5초, 우유 단계 추출이 끝나기를 기다림 → 고장 번호 없음, 커피 단계 원위치 대기, 라떼 제조 표시 켜짐 (`tank_level_ml`=159, `two_cup_sw`=0, `unit_goal`=2, `notice_ms`=5000, `milk`=MilkWait) | `fault_code`=0, `phase`=WaitHome, `latte_active`=1 | 확인 필요 |
| milk-S36 | 이번 주기 유량 1mL, 물통 끼워짐, 상태 동작 중, 직전 주기에 추출 밸브 열림, 직전 주기에 이번 커피 단계 시간 59.9초, 직전 주기에 내린 물 39mL, 직전 주기에 만드는 잔 수 1잔, 직전 주기에 우유 단계 추출이 끝나기를 기다림 → 커피 단계 압력 빼기, 우유 단계 추출이 끝나기를 기다림 (`flow_dml`=10, `tank_present`=1, `machine_state`=3, `pre(valve_brew)`=1, `pre(phase_ms)`=59900, `pre(water_dml)`=390, `pre(two_cup)`=0, `pre(milk)`=MilkWait) | `phase`=Rest, `milk`=MilkWait | 확인 필요 |
| milk-S37 | 보일러 95.1℃, 압착 위치 스위치 1, 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 우유 세척 버튼 눌림, 온수 밸브 열림, 직전 주기에 기억한 전원 버튼 안 눌림, 직전 주기에 쓰지 않은 시간 1799.9초, 직전 주기에 기억한 우유 세척 버튼 안 눌림, 직전 주기에 우유 단계 추출이 끝나기를 기다림, 직전 주기에 이번 우유 단계 시간 0.1초 → 온수·스팀 상태 식히는 중, 고장 번호 4(유닛 걸림), 커피 단계 없음, 우유 단계 없음 (`boiler_temp_dc`=951, `unit_at_press`=1, `btn_hot_water`=0, `btn_steam`=0, `btn_milk_clean`=1, `valve_hot_water`=1, `pre(power_seen)`=0, `pre(idle_ms)`=1799900, `pre(milk_clean_seen)`=0, `pre(milk)`=MilkWait, `pre(milk_ms)`=100) | `service_state`=5, `fault_code`=4, `phase`=Idle, `milk`=NoMilk | 확인 필요 |
| milk-S38 | 이번 주기 유량 1mL, 물통 끼워짐, 물받이 빠짐, 상태 동작 중, 내린 물 0mL, 직전 주기에 커피 단계 추출, 직전 주기에 이번 커피 단계 시간 60초, 직전 주기에 내린 물 39.9mL, 직전 주기에 우유 단계 추출이 끝나기를 기다림 → 커피 단계 압력 빼기, 우유 단계 없음 (`flow_dml`=10, `tank_present`=1, `tray_present`=0, `machine_state`=3, `water_dml`=0, `pre(phase)`=Brew, `pre(phase_ms)`=60000, `pre(water_dml)`=399, `pre(milk)`=MilkWait) | `phase`=Rest, `milk`=NoMilk | 확인 필요 |
| milk-S39 | 이번 주기 유량 1mL, 압착 위치 스위치 0, 물통 끼워짐, 물받이 끼워짐, 찌꺼기통 끼워짐, 상태 동작 중, 직전 주기에 추출 밸브 열림, 직전 주기에 이번 커피 단계 시간 0.1초, 직전 주기에 내린 물 38.9mL, 직전 주기에 만드는 잔 수 1잔, 직전 주기에 우유 단계 추출이 끝나기를 기다림 → 커피 단계 압력 빼기, 우유 단계 없음 (`flow_dml`=10, `unit_at_press`=0, `tank_present`=1, `tray_present`=1, `grounds_present`=1, `machine_state`=3, `pre(valve_brew)`=1, `pre(phase_ms)`=100, `pre(water_dml)`=389, `pre(two_cup)`=0, `pre(milk)`=MilkWait) | `phase`=Rest, `milk`=NoMilk | 확인 필요 |
| milk-S40 | 전원 버튼 안 눌림, 보일러 130.0℃, 원위치 스위치 1, 스팀 밸브 열림, 직전 주기에 꺼질 예정 아님, 직전 주기에 만드는 잔 수 1잔, 직전 주기에 우유 단계 스팀 온도로 데우는 중, 직전 주기에 이번 우유 단계 시간 299.9초 → 온수·스팀 상태 없음, 고장 번호 없음, 커피 단계 원위치로 복귀, 우유 밸브 열림, 우유 단계 우유 거품 중 (`btn_power`=0, `boiler_temp_dc`=1300, `unit_at_home`=1, `valve_steam`=1, `pre(off_pending)`=0, `pre(two_cup)`=0, `pre(milk)`=MilkHeat, `pre(milk_ms)`=299900) | `service_state`=0, `fault_code`=0, `phase`=Return, `valve_milk`=1, `milk`=Froth | 확인 필요 |
| milk-S41 | 보일러 130.1℃, 원위치 스위치 0, 우유통 끼워짐, 상태 꺼짐, 직전 주기에 꺼질 예정 아님, 직전 주기에 우유 단계 스팀 온도로 데우는 중 → 온수·스팀 상태 없음, 고장 번호 4(유닛 걸림), 커피 단계 없음, 우유 단계 없음 (`boiler_temp_dc`=1301, `unit_at_home`=0, `milk_present`=1, `machine_state`=0, `pre(off_pending)`=0, `pre(milk)`=MilkHeat) | `service_state`=0, `fault_code`=4, `phase`=Idle, `milk`=NoMilk | 확인 필요 |
| milk-S42 | 전원 버튼 안 눌림, 보일러 130.0℃, 압착 위치 스위치 0, 우유 라인 표시 없음, 라떼 제조 표시 켜짐, 직전 주기에 꺼질 예정 아님, 직전 주기에 우유 단계 스팀 온도로 데우는 중 → 온수·스팀 상태 없음, 고장 번호 없음, 커피 단계 원위치로 복귀, 우유 단계 없음 (`btn_power`=0, `boiler_temp_dc`=1300, `unit_at_press`=0, `milk_state`=0, `latte_active`=1, `pre(off_pending)`=0, `pre(milk)`=MilkHeat) | `service_state`=0, `fault_code`=0, `phase`=Return, `milk`=NoMilk | 확인 필요 |
| milk-S43 | 전원 버튼 안 눌림, 보일러 129.9℃, 원위치 스위치 1, 우유통 끼워짐, 이번 우유 단계 시간 299.999초, 직전 주기에 꺼질 예정 아님, 직전 주기에 만드는 잔 수 1잔 → 히터 켜짐, 온수·스팀 상태 없음, 고장 번호 없음, 커피 단계 원위치로 복귀, 우유 단계 스팀 온도로 데우는 중 (`btn_power`=0, `boiler_temp_dc`=1299, `unit_at_home`=1, `milk_present`=1, `milk_ms`=299999, `pre(off_pending)`=0, `pre(two_cup)`=0) | `heater_on`=1, `service_state`=0, `fault_code`=0, `phase`=Return, `milk`=MilkHeat | 확인 필요 |
| milk-S44 | 전원 버튼 눌림, 보일러 95.1℃, 스팀 버튼 안 눌림, 물통 빠짐, 라떼 뒤 식히기 맞음, 직전 주기에 쓰지 않은 시간 1799.9초, 직전 주기에 우유 단계 스팀 온도로 데우는 중, 직전 주기에 이번 우유 단계 시간 0.1초 (직전 주기에 우유 라인 씻은 상태) → 온수·스팀 상태 식히는 중, 고장 번호 4(유닛 걸림), 커피 단계 없음, 우유 단계 없음 (`btn_power`=1, `boiler_temp_dc`=951, `btn_steam`=0, `tank_present`=0, `idle_cool`=1, `pre(idle_ms)`=1799900, `pre(milk)`=MilkHeat, `pre(milk_ms)`=100, `pre(milk_line)`=Clean) | `service_state`=5, `fault_code`=4, `phase`=Idle, `milk`=NoMilk | 확인 필요 |
| milk-S45 | 보일러 129.9℃, 상태 동작 중, 온수·스팀 상태 없음, 직전 주기에 우유 단계 스팀 온도로 데우는 중, 직전 주기에 이번 우유 단계 시간 299.9초 → 커피 단계 원위치로 복귀, 우유 단계 없음 (`boiler_temp_dc`=1299, `machine_state`=3, `service_state`=0, `pre(milk)`=MilkHeat, `pre(milk_ms)`=299900) | `phase`=Return, `milk`=NoMilk | 확인 필요 |
| milk-S46 | 보일러 130.0℃, 물받이 빠짐, 찌꺼기통 끼워짐, 우유 라인 표시 우유 거품 나오는 중, 직전 주기에 히터 켜짐, 직전 주기에 우유 단계 스팀 온도로 데우는 중, 직전 주기에 이번 우유 단계 시간 0.1초 → 히터 꺼짐, 커피 단계 원위치로 복귀, 우유 밸브 닫힘, 우유 단계 우유 거품 중 (`boiler_temp_dc`=1300, `tray_present`=0, `grounds_present`=1, `milk_state`=2, `pre(heater_on)`=1, `pre(milk)`=MilkHeat, `pre(milk_ms)`=100) | `heater_on`=0, `phase`=Return, `valve_milk`=0, `milk`=Froth | 확인 필요 |
| milk-S47 | 전원 버튼 안 눌림, 보일러 129.9℃, 원위치 스위치 1, 우유통 빠짐, 우유 라인 표시 데우는 중, 직전 주기에 커피 단계 원위치로 복귀, 직전 주기에 꺼질 예정 아님 → 온수·스팀 상태 없음, 고장 번호 없음, 커피 단계 원위치로 복귀, 우유 단계 스팀 온도로 데우는 중 (`btn_power`=0, `boiler_temp_dc`=1299, `unit_at_home`=1, `milk_present`=0, `milk_state`=1, `pre(phase)`=Return, `pre(off_pending)`=0) | `service_state`=0, `fault_code`=0, `phase`=Return, `milk`=MilkHeat | 확인 필요 |
| milk-S48 | 전원 버튼 안 눌림, 보일러 130.1℃, 원위치 스위치 1, 물받이 빠짐, 만드는 잔 수 2잔, 직전 주기에 꺼질 예정 아님, 직전 주기에 우유 밸브 열림, 직전 주기에 이번 우유 단계 시간 19.9초, 직전 주기에 우유 거품이 멈춘 시간 179.9초 → 히터 꺼짐, 온수·스팀 상태 없음, 고장 번호 없음, 커피 단계 원위치로 복귀, 우유 단계 두 거품 사이 쉬는 중 (`btn_power`=0, `boiler_temp_dc`=1301, `unit_at_home`=1, `tray_present`=0, `two_cup`=1, `pre(off_pending)`=0, `pre(valve_milk)`=1, `pre(milk_ms)`=19900, `pre(milk_halt_ms)`=179900) | `heater_on`=0, `service_state`=0, `fault_code`=0, `phase`=Return, `milk`=MilkGap | 확인 필요 |
| milk-S49 | 전원 버튼 안 눌림, 보일러 95.1℃, 원위치 스위치 0, 우유통 끼워짐, 상태 꺼짐, 직전 주기에 만드는 잔 수 2잔, 직전 주기에 우유 밸브 열림, 직전 주기에 이번 우유 단계 시간 19.9초, 직전 주기에 끝낸 우유 거품 0번 → 온수·스팀 상태 없음, 고장 번호 4(유닛 걸림), 커피 단계 없음, 우유 단계 없음 (`btn_power`=0, `boiler_temp_dc`=951, `unit_at_home`=0, `milk_present`=1, `machine_state`=0, `pre(two_cup)`=1, `pre(valve_milk)`=1, `pre(milk_ms)`=19900, `pre(milk_count)`=0) | `service_state`=0, `fault_code`=4, `phase`=Idle, `milk`=NoMilk | 확인 필요 |
| milk-S50 | 우유통 빠짐, 만드는 잔 수 2잔, 직전 주기에 우유 밸브 열림, 직전 주기에 이번 우유 단계 시간 19.9초, 직전 주기에 끝낸 우유 거품 0번 → 커피 단계 원위치로 복귀, 우유 단계 없음 (`milk_present`=0, `two_cup`=1, `pre(valve_milk)`=1, `pre(milk_ms)`=19900, `pre(milk_count)`=0) | `phase`=Return, `milk`=NoMilk | 확인 필요 |
| milk-S51 | 보일러 128.9℃, 물받이 끼워짐, 찌꺼기통 빠짐, 만드는 잔 수 2잔, 우유 라인 표시 우유 거품 나오는 중, 이번 우유 단계 시간 19.999초, 끝낸 우유 거품 0번, 직전 주기에 히터 꺼짐, 직전 주기에 우유 거품이 멈춘 시간 179.9초 → 히터 켜짐, 커피 단계 원위치로 복귀, 우유 밸브 닫힘, 우유 단계 우유 거품 중 (`boiler_temp_dc`=1289, `tray_present`=1, `grounds_present`=0, `two_cup`=1, `milk_state`=2, `milk_ms`=19999, `milk_count`=0, `pre(heater_on)`=0, `pre(milk_halt_ms)`=179900) | `heater_on`=1, `phase`=Return, `valve_milk`=0, `milk`=Froth | 확인 필요 |
| milk-S52 | 우유통 끼워짐, 상태 동작 중, 온수·스팀 상태 없음, 헹굼 단계 관계없음, 직전 주기에 만드는 잔 수 1잔, 직전 주기에 우유 밸브 열림, 직전 주기에 이번 우유 단계 시간 19.9초 → 커피 단계 원위치로 복귀, 우유 단계 없음 (`milk_present`=1, `machine_state`=3, `service_state`=0, `rinse`=NoRinse, `pre(two_cup)`=0, `pre(valve_milk)`=1, `pre(milk_ms)`=19900) | `phase`=Return, `milk`=NoMilk | 확인 필요 |
| milk-S53 | 우유통 끼워짐, 만드는 잔 수 2잔, 끝낸 우유 거품 0번, 직전 주기에 우유 밸브 열림, 직전 주기에 이번 우유 단계 시간 19.9초 → 커피 단계 원위치로 복귀, 우유 단계 없음 (`milk_present`=1, `two_cup`=1, `milk_count`=0, `pre(valve_milk)`=1, `pre(milk_ms)`=19900) | `phase`=Return, `milk`=NoMilk | 확인 필요 |
| milk-S54 | 보일러 95.0℃, 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 물통 끼워짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참 아님, 우유 세척 버튼 눌림, 우유통 끼워짐, 이번 커피 단계 시간 0초, 물 모자람 알림 남은 시간 0.001초, 직전 주기에 우유 밸브 열림, 직전 주기에 기억한 우유 세척 버튼 안 눌림, 직전 주기에 이번 우유 단계 시간 0.1초 (직전 주기에 우유 라인 씻은 상태) → 상태 준비, 온수·스팀 상태 없음, 고장 번호 4(유닛 걸림), 커피 단계 없음, 우유 단계 없음 (`boiler_temp_dc`=950, `btn_hot_water`=0, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `btn_milk_clean`=1, `milk_present`=1, `phase_ms`=0, `notice_ms`=1, `pre(valve_milk)`=1, `pre(milk_clean_seen)`=0, `pre(milk_ms)`=100, `pre(milk_line)`=Clean) | `machine_state`=2, `service_state`=0, `fault_code`=4, `phase`=Idle, `milk`=NoMilk | 확인 필요 |
| milk-S55 | 원위치 스위치 0, 우유통 빠짐, 상태 동작 중, 직전 주기에 우유 밸브 닫힘, 직전 주기에 우유 단계 우유 거품 중, 직전 주기에 우유 거품이 멈춘 시간 0.1초 → 커피 단계 원위치로 복귀, 우유 단계 없음 (`unit_at_home`=0, `milk_present`=0, `machine_state`=3, `pre(valve_milk)`=0, `pre(milk)`=Froth, `pre(milk_halt_ms)`=100) | `phase`=Return, `milk`=NoMilk | 확인 필요 |
| milk-S56 | 원위치 스위치 0, 물받이 빠짐, 찌꺼기통 끼워짐, 우유통 끼워짐, 상태 동작 중, 직전 주기에 우유 밸브 닫힘, 직전 주기에 우유 단계 우유 거품 중, 직전 주기에 우유 거품이 멈춘 시간 179.9초 → 커피 단계 원위치로 복귀, 우유 단계 없음 (`unit_at_home`=0, `tray_present`=0, `grounds_present`=1, `milk_present`=1, `machine_state`=3, `pre(valve_milk)`=0, `pre(milk)`=Froth, `pre(milk_halt_ms)`=179900) | `phase`=Return, `milk`=NoMilk | 확인 필요 |
| milk-S57 | 전원 버튼 안 눌림, 보일러 129.0℃, 원위치 스위치 1, 스팀 밸브 열림, 이번 우유 단계 시간 19.999초, 직전 주기에 히터 꺼짐, 직전 주기에 꺼질 예정 아님, 직전 주기에 만드는 잔 수 1잔, 직전 주기에 우유 밸브 닫힘, 직전 주기에 우유 거품이 멈춘 시간 179.9초 → 히터 꺼짐, 온수·스팀 상태 없음, 고장 번호 없음, 커피 단계 원위치로 복귀, 우유 단계 우유 거품 중 (`btn_power`=0, `boiler_temp_dc`=1290, `unit_at_home`=1, `valve_steam`=1, `milk_ms`=19999, `pre(heater_on)`=0, `pre(off_pending)`=0, `pre(two_cup)`=0, `pre(valve_milk)`=0, `pre(milk_halt_ms)`=179900) | `heater_on`=0, `service_state`=0, `fault_code`=0, `phase`=Return, `milk`=Froth | 확인 필요 |
| milk-S58 | 원위치 스위치 0, 물받이 끼워짐, 우유통 끼워짐, 상태 동작 중, 우유 라인 표시 없음, 직전 주기에 우유 밸브 닫힘, 직전 주기에 우유 단계 우유 거품 중 → 커피 단계 원위치로 복귀, 우유 단계 없음 (`unit_at_home`=0, `tray_present`=1, `milk_present`=1, `machine_state`=3, `milk_state`=0, `pre(valve_milk)`=0, `pre(milk)`=Froth) | `phase`=Return, `milk`=NoMilk | 확인 필요 |
| milk-S60 | 전원 버튼 안 눌림, 보일러 128.9℃, 원위치 스위치 1, 우유 라인 표시 우유 거품 나오는 중, 직전 주기에 꺼질 예정 아님, 직전 주기에 만드는 잔 수 1잔, 직전 주기에 이번 우유 단계 시간 299.9초 → 온수·스팀 상태 없음, 고장 번호 없음, 커피 단계 원위치로 복귀, 우유 단계 우유 거품 중 (`btn_power`=0, `boiler_temp_dc`=1289, `unit_at_home`=1, `milk_state`=2, `pre(off_pending)`=0, `pre(two_cup)`=0, `pre(milk_ms)`=299900) | `service_state`=0, `fault_code`=0, `phase`=Return, `milk`=Froth | 확인 필요 |
| milk-S61 | 우유통 끼워짐, 상태 꺼짐, 직전 주기에 우유 단계 두 거품 사이 쉬는 중, 직전 주기에 이번 우유 단계 시간 2.9초 → 커피 단계 없음, 우유 단계 없음 (`milk_present`=1, `machine_state`=0, `pre(milk)`=MilkGap, `pre(milk_ms)`=2900) | `phase`=Idle, `milk`=NoMilk | 확인 필요 |
| milk-S62 | 우유통 빠짐, 라떼 제조 표시 켜짐, 직전 주기에 우유 단계 두 거품 사이 쉬는 중, 직전 주기에 이번 우유 단계 시간 2.9초 → 커피 단계 원위치로 복귀, 우유 단계 없음 (`milk_present`=0, `latte_active`=1, `pre(milk)`=MilkGap, `pre(milk_ms)`=2900) | `phase`=Return, `milk`=NoMilk | 확인 필요 |
| milk-S63 | 우유 라인 표시 우유 거품 나오는 중, 직전 주기에 우유 단계 두 거품 사이 쉬는 중, 직전 주기에 이번 우유 단계 시간 2.9초 → 커피 단계 원위치로 복귀, 우유 단계 우유 거품 중 (`milk_state`=2, `pre(milk)`=MilkGap, `pre(milk_ms)`=2900) | `phase`=Return, `milk`=Froth | 확인 필요 |
| milk-S64 | 보일러 95.1℃, 물받이 빠짐, 이번 우유 단계 시간 2.999초, 끝낸 우유 거품 1번, 직전 주기에 끝낸 우유 거품 0번, 직전 주기에 우유 거품이 멈춘 시간 179.9초 → 히터 켜짐, 커피 단계 원위치로 복귀, 우유 단계 두 거품 사이 쉬는 중 (`boiler_temp_dc`=951, `tray_present`=0, `milk_ms`=2999, `milk_count`=1, `pre(milk_count)`=0, `pre(milk_halt_ms)`=179900) | `heater_on`=1, `phase`=Return, `milk`=MilkGap | 확인 필요 |
| milk-S65 | 우유통 끼워짐, 상태 꺼짐, 직전 주기에 우유 단계 두 거품 사이 쉬는 중, 직전 주기에 이번 우유 단계 시간 0.1초 → 커피 단계 없음, 우유 단계 없음 (`milk_present`=1, `machine_state`=0, `pre(milk)`=MilkGap, `pre(milk_ms)`=100) | `phase`=Idle, `milk`=NoMilk | 확인 필요 |
| milk-S66 | 우유통 빠짐, 라떼 제조 표시 켜짐, 직전 주기에 우유 단계 두 거품 사이 쉬는 중, 직전 주기에 이번 우유 단계 시간 0.1초 → 커피 단계 원위치로 복귀, 우유 단계 없음 (`milk_present`=0, `latte_active`=1, `pre(milk)`=MilkGap, `pre(milk_ms)`=100) | `phase`=Return, `milk`=NoMilk | 확인 필요 |
| milk-S67 | 보일러 0.1℃, 원위치 스위치 0, 스팀 버튼 안 눌림, 물통 끼워짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참 아님, 확인 버튼 안 눌림, 온수 밸브 닫힘, 직전 주기에 펌프 꺼짐, 직전 주기에 온수·스팀 상태 식히는 중, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 헹굼 단계 관계없음, 직전 주기에 켠 뒤로 준비가 된 적 없음, 직전 주기에 기억한 우유 세척 있음 → 상태 꺼짐, 고장 번호 4(유닛 걸림), 커피 단계 없음, 우유 단계 없음 (`boiler_temp_dc`=1, `unit_at_home`=0, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `btn_ack`=0, `valve_hot_water`=0, `pre(pump_on)`=0, `pre(service_state)`=5, `pre(fault_code)`=4, `pre(rinse)`=NoRinse, `pre(ready_seen)`=0, `pre(wash_wait)`=1) | `machine_state`=0, `fault_code`=4, `phase`=Idle, `milk`=NoMilk | 확인 필요 |
| milk-S68 | 전원 버튼 눌림, 보일러 95.0℃, 원위치 스위치 1, 스팀 버튼 눌림, 확인 버튼 안 눌림, 우유 세척 버튼 안 눌림, 우유 밸브 열림, 직전 주기에 온수·스팀 상태 식히는 중, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 켠 뒤로 준비가 된 적 있음, 직전 주기에 쓰지 않은 시간 1799.9초 → 상태 동작 중, 온수·스팀 상태 없음, 고장 번호 4(유닛 걸림), 커피 단계 없음, 우유 단계 우유 라인 세척 중 (`btn_power`=1, `boiler_temp_dc`=950, `unit_at_home`=1, `btn_steam`=1, `btn_ack`=0, `btn_milk_clean`=0, `valve_milk`=1, `pre(service_state)`=5, `pre(fault_code)`=4, `pre(ready_seen)`=1, `pre(idle_ms)`=1799900) | `machine_state`=3, `service_state`=0, `fault_code`=4, `phase`=Idle, `milk`=Wash | 확인 필요 |
| milk-S69 | 전원 버튼 안 눌림, 보일러 0.1℃, 이번 주기 유량 0.1mL, 스팀 버튼 안 눌림, 물통 끼워짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참 아님, 확인 버튼 눌림, 온수 밸브 닫힘, 직전 주기에 온수·스팀 상태 식히는 중, 직전 주기에 기억한 확인 버튼 안 눌림, 직전 주기에 헹굼 단계 관계없음, 직전 주기에 켠 뒤로 준비가 된 적 없음, 직전 주기에 기억한 우유 세척 있음 → 상태 꺼짐, 고장 번호 없음, 커피 단계 없음, 우유 단계 없음 (`btn_power`=0, `boiler_temp_dc`=1, `flow_dml`=1, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `btn_ack`=1, `valve_hot_water`=0, `pre(service_state)`=5, `pre(ack_seen)`=0, `pre(rinse)`=NoRinse, `pre(ready_seen)`=0, `pre(wash_wait)`=1) | `machine_state`=0, `fault_code`=0, `phase`=Idle, `milk`=NoMilk | 확인 필요 |
| milk-S70 | 보일러 95.1℃, 원위치 스위치 0, 온수 밸브 열림, 헹굼 단계 관계없음, 직전 주기에 온수·스팀 상태 식히는 중, 직전 주기에 이번 유닛 동작 시간 7.9초, 직전 주기에 반대쪽으로 뺀 횟수 2번, 직전 주기에 유닛 이동 멈춤 아님, 직전 주기에 기억한 우유 세척 있음 → 상태 동작 중, 온수·스팀 상태 식히는 중, 고장 번호 4(유닛 걸림), 커피 단계 없음, 우유 단계 없음 (`boiler_temp_dc`=951, `unit_at_home`=0, `valve_hot_water`=1, `rinse`=NoRinse, `pre(service_state)`=5, `pre(move_ms)`=7900, `pre(unit_tries)`=2, `pre(unit_paused)`=0, `pre(wash_wait)`=1) | `machine_state`=3, `service_state`=5, `fault_code`=4, `phase`=Idle, `milk`=NoMilk | 확인 필요 |
| milk-S71 | 전원 버튼 안 눌림, 보일러 0.0℃, 원위치 스위치 0, 스팀 버튼 안 눌림, 물통 끼워짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참 아님, 직전 주기에 온수·스팀 상태 식히는 중, 직전 주기에 헹굼 단계 관계없음, 직전 주기에 켠 뒤로 준비가 된 적 없음, 직전 주기에 기억한 우유 세척 있음 → 상태 예열 중, 고장 번호 1(온도 센서), 커피 단계 없음, 우유 단계 없음 (`btn_power`=0, `boiler_temp_dc`=0, `unit_at_home`=0, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `pre(service_state)`=5, `pre(rinse)`=NoRinse, `pre(ready_seen)`=0, `pre(wash_wait)`=1) | `machine_state`=1, `fault_code`=1, `phase`=Idle, `milk`=NoMilk | 확인 필요 |
| milk-S72 | 보일러 145.1℃, 물통 끼워짐, 물받이 끼워짐, 물 모자람 알림 남은 시간 0.001초, 직전 주기에 우유 단계 우유 라인 세척 중, 직전 주기에 이번 우유 단계 시간 0.1초 → 상태 예열 중, 고장 번호 2(과열), 커피 단계 없음, 우유 단계 없음 (`boiler_temp_dc`=1451, `tank_present`=1, `tray_present`=1, `notice_ms`=1, `pre(milk)`=Wash, `pre(milk_ms)`=100) | `machine_state`=1, `fault_code`=2, `phase`=Idle, `milk`=NoMilk | 확인 필요 |
| milk-S73 | 보일러 0.1℃, 스팀 버튼 안 눌림, 물통 끼워짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참 아님, 온수 밸브 닫힘, 물 보충 표시 켜짐, 헹굼 단계 관계없음, 직전 주기에 온수·스팀 상태 식히는 중, 직전 주기에 헹굼 단계 관계없음, 직전 주기에 기억한 우유 세척 있음 → 상태 예열 중, 고장 번호 3(급수 이상), 커피 단계 없음, 우유 단계 없음 (`boiler_temp_dc`=1, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `valve_hot_water`=0, `need_water`=1, `rinse`=NoRinse, `pre(service_state)`=5, `pre(rinse)`=NoRinse, `pre(wash_wait)`=1) | `machine_state`=1, `fault_code`=3, `phase`=Idle, `milk`=NoMilk | 확인 필요 |
| milk-S74 | 에스프레소 버튼 안 눌림, 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 남은 물 100mL, 라떼 버튼 안 눌림, 우유 세척 버튼 눌림, 헹굼 단계 켤 때 헹굼을 기다리는 중, 직전 주기에 상태 준비, 직전 주기에 기억한 우유 세척 버튼 안 눌림 → 상태 예열 중, 고장 번호 없음, 커피 단계 없음, 우유 단계 없음 (`btn_espresso`=0, `btn_hot_water`=0, `btn_steam`=0, `tank_level_ml`=100, `btn_latte`=0, `btn_milk_clean`=1, `rinse`=StartWait, `pre(machine_state)`=2, `pre(milk_clean_seen)`=0) | `machine_state`=1, `fault_code`=0, `phase`=Idle, `milk`=NoMilk | 확인 필요 |
| milk-S75 | 온수 버튼 눌림, 찌꺼기통 끼워짐, 건너뛴 켤 때 헹굼이 남음 맞음, 우유 밸브 열림, 직전 주기에 상태 준비 → 상태 동작 중, 온수·스팀 상태 없음, 고장 번호 4(유닛 걸림), 커피 단계 없음, 우유 단계 우유 라인 세척 중 (`btn_hot_water`=1, `grounds_present`=1, `rinse_owed`=1, `valve_milk`=1, `pre(machine_state)`=2) | `machine_state`=3, `service_state`=0, `fault_code`=4, `phase`=Idle, `milk`=Wash | 확인 필요 |
| milk-S76 | 전원 버튼 안 눌림, 보일러 0.1℃, 이번 주기 유량 0.3mL, 원위치 스위치 0, 물통 끼워짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참 아님, 확인 버튼 안 눌림, 온수 밸브 닫힘, 온수·스팀 상태 없음, 직전 주기에 온수·스팀 상태 식히는 중, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 헹굼 단계 관계없음, 직전 주기에 쓰지 않은 시간 1799.9초, 직전 주기에 기억한 우유 세척 있음 → 상태 꺼짐, 고장 번호 4(유닛 걸림), 커피 단계 없음, 우유 단계 없음 (`btn_power`=0, `boiler_temp_dc`=1, `flow_dml`=3, `unit_at_home`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `btn_ack`=0, `valve_hot_water`=0, `service_state`=0, `pre(service_state)`=5, `pre(fault_code)`=4, `pre(rinse)`=NoRinse, `pre(idle_ms)`=1799900, `pre(wash_wait)`=1) | `machine_state`=0, `fault_code`=4, `phase`=Idle, `milk`=NoMilk | 확인 필요 |
| milk-S77 | 확인 버튼 안 눌림, 우유 밸브 열림, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 쓰지 않은 시간 1799.9초, 직전 주기에 라떼 뒤 식히기 맞음 → 상태 동작 중, 온수·스팀 상태 없음, 고장 번호 4(유닛 걸림), 커피 단계 없음, 우유 단계 우유 라인 세척 중 (`btn_ack`=0, `valve_milk`=1, `pre(fault_code)`=4, `pre(idle_ms)`=1799899, `pre(idle_cool)`=1) | `machine_state`=3, `service_state`=0, `fault_code`=4, `phase`=Idle, `milk`=Wash | 확인 필요 |
| milk-S78 | 에스프레소 버튼 눌림, 남은 물 160mL, 찌꺼기통 끼워짐, 2잔 스위치 1잔, 확인 버튼 눌림, 우유통 끼워짐, 우유 밸브 열림, 직전 주기에 온수·스팀 상태 없음, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 기억한 확인 버튼 안 눌림, 직전 주기에 기억한 아메리카노 버튼 안 눌림, 직전 주기에 찌꺼기 잔 수 5잔, 직전 주기에 기억한 라떼 버튼 안 눌림, 직전 주기에 우유 단계 없음, 직전 주기에 씻지 않고 지난 시간 0.1초 → 상태 동작 중, 온수·스팀 상태 없음, 고장 번호 없음, 커피 단계 없음, 우유 단계 우유 라인 세척 중 (`btn_espresso`=1, `tank_level_ml`=160, `grounds_present`=1, `two_cup_sw`=0, `btn_ack`=1, `milk_present`=1, `valve_milk`=1, `pre(service_state)`=0, `pre(fault_code)`=4, `pre(ack_seen)`=0, `pre(americano_seen)`=0, `pre(grounds_count)`=5, `pre(latte_seen)`=0, `pre(milk)`=NoMilk, `pre(milk_dirty_ms)`=100) | `machine_state`=3, `service_state`=0, `fault_code`=0, `phase`=Idle, `milk`=Wash | 확인 필요 |
| milk-S79 | 보일러 87.9℃, 원위치 스위치 0, 물통 빠짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참 아님, 히터 켜짐, 온수·스팀 상태 없음, 직전 주기에 온수·스팀 상태 식히는 중, 직전 주기에 이번 유닛 동작 시간 7.9초, 직전 주기에 반대쪽으로 뺀 횟수 2번, 직전 주기에 유닛 이동 멈춤 아님, 직전 주기에 헹굼 단계 관계없음, 직전 주기에 기억한 우유 세척 있음 → 상태 예열 중, 고장 번호 4(유닛 걸림), 커피 단계 없음, 우유 단계 없음 (`boiler_temp_dc`=879, `unit_at_home`=0, `tank_present`=0, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `heater_on`=1, `service_state`=0, `pre(service_state)`=5, `pre(move_ms)`=7900, `pre(unit_tries)`=2, `pre(unit_paused)`=0, `pre(rinse)`=NoRinse, `pre(wash_wait)`=1) | `machine_state`=1, `fault_code`=4, `phase`=Idle, `milk`=NoMilk | 확인 필요 |
| milk-S80 | 보일러 87.9℃, 물통 끼워짐, 남은 물 99mL, 물받이 끼워짐, 물받이 가득 참 아님, 유닛 모터 원위치 방향, 온수·스팀 상태 없음, 헹굼 단계 관계없음, 직전 주기에 온수·스팀 상태 식히는 중, 직전 주기에 기억한 우유 세척 있음 → 상태 예열 중, 고장 번호 없음, 커피 단계 없음, 우유 단계 없음 (`boiler_temp_dc`=879, `tank_present`=1, `tank_level_ml`=99, `tray_present`=1, `tray_full`=0, `unit_motor`=2, `service_state`=0, `rinse`=NoRinse, `pre(service_state)`=5, `pre(wash_wait)`=1) | `machine_state`=1, `fault_code`=0, `phase`=Idle, `milk`=NoMilk | 확인 필요 |
| milk-S81 | 보일러 87.9℃, 물통 끼워짐, 남은 물 100mL, 물받이 가득 참 아님, 확인 버튼 눌림, 히터 켜짐, 온수 밸브 닫힘, 온수·스팀 상태 없음, 헹굼 단계 관계없음, 직전 주기에 온수·스팀 상태 식히는 중, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 기억한 확인 버튼 안 눌림, 직전 주기에 기억한 우유 세척 있음 → 상태 예열 중, 고장 번호 없음, 커피 단계 없음, 우유 단계 없음 (`boiler_temp_dc`=879, `tank_present`=1, `tank_level_ml`=100, `tray_full`=0, `btn_ack`=1, `heater_on`=1, `valve_hot_water`=0, `service_state`=0, `rinse`=NoRinse, `pre(service_state)`=5, `pre(fault_code)`=4, `pre(ack_seen)`=0, `pre(wash_wait)`=1) | `machine_state`=1, `fault_code`=0, `phase`=Idle, `milk`=NoMilk | 확인 필요 |
| milk-S82 | 보일러 87.9℃, 물통 끼워짐, 남은 물 100mL, 물받이 끼워짐, 히터 켜짐, 온수 밸브 닫힘, 온수·스팀 상태 없음, 헹굼 단계 관계없음, 직전 주기에 온수·스팀 상태 식히는 중, 직전 주기에 고장 번호 없음, 직전 주기에 이번 유닛 동작 시간 0.899초, 직전 주기에 기억한 우유 세척 있음 → 상태 예열 중, 고장 번호 없음, 커피 단계 없음, 우유 단계 없음 (`boiler_temp_dc`=879, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `heater_on`=1, `valve_hot_water`=0, `service_state`=0, `rinse`=NoRinse, `pre(service_state)`=5, `pre(fault_code)`=0, `pre(move_ms)`=899, `pre(wash_wait)`=1) | `machine_state`=1, `fault_code`=0, `phase`=Idle, `milk`=NoMilk | 확인 필요 |
| milk-S83 | 라떼 버튼 눌림, 우유통 끼워짐, 유닛을 보낼 위치 원위치, 우유 밸브 열림, 직전 주기에 상태 준비, 직전 주기에 건너뛴 켤 때 헹굼이 남음 맞음, 직전 주기에 찌꺼기 잔 수 5잔, 직전 주기에 기억한 라떼 버튼 안 눌림, 직전 주기에 씻지 않고 지난 시간 0.1초 → 상태 동작 중, 온수·스팀 상태 없음, 고장 번호 없음, 커피 단계 없음, 우유 단계 우유 라인 세척 중 (`btn_latte`=1, `milk_present`=1, `unit_goal`=2, `valve_milk`=1, `pre(machine_state)`=2, `pre(rinse_owed)`=1, `pre(grounds_count)`=5, `pre(latte_seen)`=0, `pre(milk_dirty_ms)`=100) | `machine_state`=3, `service_state`=0, `fault_code`=0, `phase`=Idle, `milk`=Wash | 확인 필요 |
| milk-S84 | 찌꺼기통 끼워짐, 라떼 버튼 눌림, 우유통 끼워짐, 유닛 모터 압착 방향, 우유 밸브 열림, 직전 주기에 상태 준비, 직전 주기에 찌꺼기통이 빠진 시간 4.999초, 직전 주기에 기억한 라떼 버튼 안 눌림, 직전 주기에 씻지 않고 지난 시간 0.1초 → 상태 동작 중, 온수·스팀 상태 없음, 고장 번호 없음, 커피 단계 없음, 우유 단계 우유 라인 세척 중 (`grounds_present`=1, `btn_latte`=1, `milk_present`=1, `unit_motor`=1, `valve_milk`=1, `pre(machine_state)`=2, `pre(grounds_out_ms)`=4999, `pre(latte_seen)`=0, `pre(milk_dirty_ms)`=100) | `machine_state`=3, `service_state`=0, `fault_code`=0, `phase`=Idle, `milk`=Wash | 확인 필요 |
| milk-S85 | 남은 물 160mL, 찌꺼기통 끼워짐, 아메리카노 버튼 눌림, 2잔 스위치 1잔, 라떼 버튼 눌림, 우유통 끼워짐, 유닛 모터 압착 방향, 우유 밸브 열림, 직전 주기에 상태 준비, 직전 주기에 찌꺼기 잔 수 5잔, 직전 주기에 씻지 않고 지난 시간 0.1초 → 상태 동작 중, 온수·스팀 상태 없음, 고장 번호 없음, 커피 단계 없음, 우유 단계 우유 라인 세척 중 (`tank_level_ml`=160, `grounds_present`=1, `btn_americano`=1, `two_cup_sw`=0, `btn_latte`=1, `milk_present`=1, `unit_motor`=1, `valve_milk`=1, `pre(machine_state)`=2, `pre(grounds_count)`=5, `pre(milk_dirty_ms)`=100) | `machine_state`=3, `service_state`=0, `fault_code`=0, `phase`=Idle, `milk`=Wash | 확인 필요 |
| milk-S86 | 남은 물 159mL, 찌꺼기통 끼워짐, 2잔 스위치 1잔, 라떼 버튼 눌림, 물 모자람 알림 남은 시간 5초, 우유 밸브 열림, 직전 주기에 고장 번호 없음, 직전 주기에 이번 유닛 동작 시간 0.899초, 직전 주기에 찌꺼기 잔 수 5잔, 직전 주기에 기억한 라떼 버튼 안 눌림, 직전 주기에 씻지 않고 지난 시간 0.1초 → 상태 동작 중, 온수·스팀 상태 없음, 고장 번호 없음, 커피 단계 없음, 우유 단계 우유 라인 세척 중 (`tank_level_ml`=159, `grounds_present`=1, `two_cup_sw`=0, `btn_latte`=1, `notice_ms`=5000, `valve_milk`=1, `pre(fault_code)`=0, `pre(move_ms)`=899, `pre(grounds_count)`=5, `pre(latte_seen)`=0, `pre(milk_dirty_ms)`=100) | `machine_state`=3, `service_state`=0, `fault_code`=0, `phase`=Idle, `milk`=Wash | 확인 필요 |
| milk-S87 | 스팀 버튼 안 눌림, 확인 버튼 안 눌림, 우유 세척 버튼 눌림, 온수·스팀 상태 온수 나오는 중, 직전 주기에 온수·스팀 상태 없음, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 기억한 우유 세척 버튼 안 눌림 → 고장 번호 4(유닛 걸림), 커피 단계 없음, 우유 단계 없음 (`btn_steam`=0, `btn_ack`=0, `btn_milk_clean`=1, `service_state`=1, `pre(service_state)`=0, `pre(fault_code)`=4, `pre(milk_clean_seen)`=0) | `fault_code`=4, `phase`=Idle, `milk`=NoMilk | 확인 필요 |
| milk-S88 | 보일러 0.1℃, 스팀 버튼 눌림, 물통 끼워짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참 아님, 유닛 모터 압착 방향, 온수·스팀 상태 스팀 데우는 중, 직전 주기에 고장 번호 없음, 직전 주기에 기억한 스팀 버튼 안 눌림, 직전 주기에 켠 뒤로 준비가 된 적 없음, 직전 주기에 기억한 우유 세척 있음 → 고장 번호 없음, 커피 단계 없음, 우유 단계 없음 (`boiler_temp_dc`=1, `btn_steam`=1, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `unit_motor`=1, `service_state`=2, `pre(fault_code)`=0, `pre(steam_seen)`=0, `pre(ready_seen)`=0, `pre(wash_wait)`=1) | `fault_code`=0, `phase`=Idle, `milk`=NoMilk | 확인 필요 |
| milk-S89 | 원위치 스위치 0, 물통 끼워짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참 아님, 상태 준비, 직전 주기에 온수·스팀 상태 식히는 중, 직전 주기에 이번 유닛 동작 시간 7.9초, 직전 주기에 반대쪽으로 뺀 횟수 2번, 직전 주기에 유닛 이동 멈춤 아님, 직전 주기에 헹굼 단계 관계없음, 직전 주기에 기억한 우유 세척 버튼 안 눌림 → 고장 번호 4(유닛 걸림), 커피 단계 없음, 우유 단계 없음 (`unit_at_home`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `machine_state`=2, `pre(service_state)`=5, `pre(move_ms)`=7900, `pre(unit_tries)`=2, `pre(unit_paused)`=0, `pre(rinse)`=NoRinse, `pre(milk_clean_seen)`=0) | `fault_code`=4, `phase`=Idle, `milk`=NoMilk | 확인 필요 |
| milk-S90 | 원위치 스위치 0, 물통 끼워짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참 아님, 우유 세척 버튼 눌림, 상태 준비, 유닛을 보낼 위치 없음, 직전 주기에 온수·스팀 상태 식히는 중, 직전 주기에 추출이 멈춘 시간 2초, 직전 주기에 헹굼 단계 관계없음 → 고장 번호 4(유닛 걸림), 커피 단계 없음, 우유 단계 없음 (`unit_at_home`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `btn_milk_clean`=1, `machine_state`=2, `unit_goal`=0, `pre(service_state)`=5, `pre(pump_off_ms)`=2000, `pre(rinse)`=NoRinse) | `fault_code`=4, `phase`=Idle, `milk`=NoMilk | 확인 필요 |
| milk-S91 | 보일러 0.1℃, 스팀 버튼 안 눌림, 물통 끼워짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참 아님, 유닛 모터 원위치 방향, 온수·스팀 상태 스팀 분출 중, 직전 주기에 기억한 우유 세척 있음 → 고장 번호 없음, 커피 단계 없음, 우유 단계 없음 (`boiler_temp_dc`=1, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `unit_motor`=2, `service_state`=4, `pre(wash_wait)`=1) | `fault_code`=0, `phase`=Idle, `milk`=NoMilk | 확인 필요 |
| milk-S92 | 원위치 스위치 0, 우유 세척 버튼 안 눌림, 우유 밸브 열림, 직전 주기에 이번 유닛 동작 시간 7.9초, 직전 주기에 반대쪽으로 뺀 횟수 2번, 직전 주기에 유닛 이동 멈춤 아님, 직전 주기에 이번 우유 단계 시간 14.899초, 직전 주기에 기억한 우유 세척 없음 → 상태 동작 중, 온수·스팀 상태 없음, 고장 번호 4(유닛 걸림), 커피 단계 없음, 우유 단계 우유 라인 세척 중 (`unit_at_home`=0, `btn_milk_clean`=0, `valve_milk`=1, `pre(move_ms)`=7900, `pre(unit_tries)`=2, `pre(unit_paused)`=0, `pre(milk_ms)`=14899, `pre(wash_wait)`=0) | `machine_state`=3, `service_state`=0, `fault_code`=4, `phase`=Idle, `milk`=Wash | 확인 필요 |
| milk-S93 | 원위치 스위치 0, 물통 끼워짐, 물받이 끼워짐, 상태 준비, 유닛을 보낼 위치 없음, 직전 주기에 추출이 멈춘 시간 2초, 직전 주기에 우유 단계 우유 라인 세척 중, 직전 주기에 이번 우유 단계 시간 14.9초 → 고장 번호 4(유닛 걸림), 커피 단계 없음, 우유 단계 없음 (`unit_at_home`=0, `tank_present`=1, `tray_present`=1, `machine_state`=2, `unit_goal`=0, `pre(pump_off_ms)`=2000, `pre(milk)`=Wash, `pre(milk_ms)`=14900) | `fault_code`=4, `phase`=Idle, `milk`=NoMilk | 확인 필요 |
| milk-S94 | 추출 밸브 열림, 만드는 잔 수 1잔, 직전 주기에 커피 단계 추출, 직전 주기에 이번 커피 단계 시간 59.999초, 직전 주기에 우유 단계 추출이 끝나기를 기다림 → 커피 단계 추출, 우유 단계 추출이 끝나기를 기다림 (`valve_brew`=1, `two_cup`=0, `pre(phase)`=Brew, `pre(phase_ms)`=59999, `pre(milk)`=MilkWait) | `phase`=Brew, `milk`=MilkWait | 확인 필요 |
| milk-S95 | 보일러 95.1℃, 원위치 스위치 1, 물통 끼워짐, 라떼 뒤 식히기 맞음, 직전 주기에 우유 라인 표시 데우는 중, 직전 주기에 이번 우유 단계 시간 299.9초 → 온수·스팀 상태 식히는 중, 고장 번호 없음 (`boiler_temp_dc`=951, `unit_at_home`=1, `tank_present`=1, `idle_cool`=1, `pre(milk_state)`=1, `pre(milk_ms)`=299900) | `service_state`=5, `fault_code`=0 | 확인 필요 |
| milk-S96 | 전원 버튼 안 눌림, 보일러 130.1℃, 원위치 스위치 1, 압착 위치 스위치 1, 우유통 빠짐, 직전 주기에 꺼질 예정 아님, 직전 주기에 우유 단계 두 거품 사이 쉬는 중 → 온수·스팀 상태 없음, 고장 번호 없음 (`btn_power`=0, `boiler_temp_dc`=1301, `unit_at_home`=1, `unit_at_press`=1, `milk_present`=0, `pre(off_pending)`=0, `pre(milk)`=MilkGap) | `service_state`=0, `fault_code`=0 | 확인 필요 |
| milk-S97 | 보일러 160.1℃, 원위치 스위치 1, 우유통 빠짐, 상태 예열 중, 직전 주기에 우유 단계 두 거품 사이 쉬는 중 → 온수·스팀 상태 없음, 고장 번호 1(온도 센서) (`boiler_temp_dc`=1601, `unit_at_home`=1, `milk_present`=0, `machine_state`=1, `pre(milk)`=MilkGap) | `service_state`=0, `fault_code`=1 | 확인 필요 |
| milk-S98 | 보일러 159.9℃, 원위치 스위치 1, 우유통 빠짐, 상태 예열 중, 직전 주기에 우유 단계 스팀 온도로 데우는 중 → 온수·스팀 상태 없음, 고장 번호 2(과열) (`boiler_temp_dc`=1599, `unit_at_home`=1, `milk_present`=0, `machine_state`=1, `pre(milk)`=MilkHeat) | `service_state`=0, `fault_code`=2 | 확인 필요 |
| milk-S99 | 찌꺼기통 끼워짐, 우유통 끼워짐, 라떼 뒤 식히기 맞음, 직전 주기에 우유 밸브 닫힘, 직전 주기에 우유 단계 우유 거품 중, 직전 주기에 우유 거품이 멈춘 시간 179.9초 → 온수·스팀 상태 식히는 중, 고장 번호 없음 (`grounds_present`=1, `milk_present`=1, `idle_cool`=1, `pre(valve_milk)`=0, `pre(milk)`=Froth, `pre(milk_halt_ms)`=179900) | `service_state`=5, `fault_code`=0 | 확인 필요 |
| milk-S100 | 물받이 끼워짐, 우유통 끼워짐, 라떼 뒤 식히기 맞음, 직전 주기에 우유 밸브 닫힘, 직전 주기에 우유 단계 우유 거품 중 → 온수·스팀 상태 식히는 중, 고장 번호 없음 (`tray_present`=1, `milk_present`=1, `idle_cool`=1, `pre(valve_milk)`=0, `pre(milk)`=Froth) | `service_state`=5, `fault_code`=0 | 확인 필요 |
| milk-S101 | 원위치 스위치 1, 라떼 뒤 식히기 맞음, 직전 주기에 커피 단계 원위치로 복귀, 직전 주기에 우유 라인 표시 없음 → 온수·스팀 상태 식히는 중, 고장 번호 없음 (`unit_at_home`=1, `idle_cool`=1, `pre(phase)`=Return, `pre(milk_state)`=0) | `service_state`=5, `fault_code`=0 | 확인 필요 |
| milk-S102 | 보일러 129.9℃, 원위치 스위치 1, 라떼 뒤 식히기 맞음, 직전 주기에 우유 단계 스팀 온도로 데우는 중 → 온수·스팀 상태 식히는 중, 고장 번호 없음 (`boiler_temp_dc`=1299, `unit_at_home`=1, `idle_cool`=1, `pre(milk)`=MilkHeat) | `service_state`=5, `fault_code`=0 | 확인 필요 |
| milk-S103 | 라떼 뒤 식히기 맞음, 직전 주기에 반대쪽으로 뺀 횟수 0번, 직전 주기에 우유 단계 두 거품 사이 쉬는 중 → 온수·스팀 상태 식히는 중, 고장 번호 없음 (`idle_cool`=1, `pre(unit_tries)`=0, `pre(milk)`=MilkGap) | `service_state`=5, `fault_code`=0 | 확인 필요 |
| milk-S104 | 보일러 130.0℃, 라떼 뒤 식히기 맞음, 직전 주기에 이번 유닛 동작 시간 0.999초, 직전 주기에 우유 단계 스팀 온도로 데우는 중 → 온수·스팀 상태 식히는 중, 고장 번호 없음 (`boiler_temp_dc`=1300, `idle_cool`=1, `pre(move_ms)`=999, `pre(milk)`=MilkHeat) | `service_state`=5, `fault_code`=0 | 확인 필요 |
| milk-S105 | 우유통 끼워짐, 라떼 뒤 식히기 맞음, 직전 주기에 이번 유닛 동작 시간 0.999초, 직전 주기에 만드는 잔 수 1잔, 직전 주기에 우유 밸브 열림, 직전 주기에 이번 우유 단계 시간 19.9초 → 온수·스팀 상태 식히는 중, 고장 번호 없음 (`milk_present`=1, `idle_cool`=1, `pre(move_ms)`=999, `pre(two_cup)`=0, `pre(valve_milk)`=1, `pre(milk_ms)`=19900) | `service_state`=5, `fault_code`=0 | 확인 필요 |
| milk-S106 | 우유통 끼워짐, 라떼 뒤 식히기 맞음, 직전 주기에 이번 유닛 동작 시간 0.999초, 직전 주기에 만드는 잔 수 2잔, 직전 주기에 우유 밸브 열림 → 온수·스팀 상태 식히는 중, 고장 번호 없음 (`milk_present`=1, `idle_cool`=1, `pre(move_ms)`=999, `pre(two_cup)`=1, `pre(valve_milk)`=1) | `service_state`=5, `fault_code`=0 | 확인 필요 |
| milk-S107 | 전원 버튼 안 눌림, 헹굼 단계 끄기 전 식히는 중, 직전 주기에 꺼질 예정 맞음 → 온수·스팀 상태 식히는 중, 고장 번호 없음 (`btn_power`=0, `rinse`=OffCool, `pre(off_pending)`=1) | `service_state`=5, `fault_code`=0 | 확인 필요 |
| milk-S108 | 보일러 130.0℃, 물통 끼워짐, 커피 단계 원위치로 복귀, 직전 주기에 우유 단계 추출이 끝나기를 기다림 → 히터 꺼짐, 우유 단계 스팀 온도로 데우는 중 (`boiler_temp_dc`=1300, `tank_present`=1, `phase`=Return, `pre(milk)`=MilkWait) | `heater_on`=0, `milk`=MilkHeat | 확인 필요 |
| milk-S109 | 보일러 129.9℃, 끝낸 우유 거품 1번, 직전 주기에 히터 꺼짐, 직전 주기에 끝낸 우유 거품 0번 → 히터 꺼짐, 우유 단계 두 거품 사이 쉬는 중 (`boiler_temp_dc`=1299, `milk_count`=1, `pre(heater_on)`=0, `pre(milk_count)`=0) | `heater_on`=0, `milk`=MilkGap | 확인 필요 |
| milk-S111 | 온수 밸브 닫힘, 우유 밸브 열림 → 우유 라인 표시 우유 거품 나오는 중, 우유 단계 우유 거품 중 (`valve_hot_water`=0, `valve_milk`=1) | `milk_state`=2, `milk`=Froth | 확인 필요 |
| milk-S112 | 끝낸 우유 거품 1번, 직전 주기에 끝낸 우유 거품 0번 → 우유 라인 표시 우유 거품 나오는 중, 우유 단계 두 거품 사이 쉬는 중 (`milk_count`=1, `pre(milk_count)`=0) | `milk_state`=2, `milk`=MilkGap | 확인 필요 |
| milk-S113 | 스팀 밸브 닫힘, 우유 밸브 열림 → 상태 동작 중, 온수·스팀 상태 없음, 커피 단계 없음, 헹굼 단계 관계없음, 우유 라인 표시 세척 중, 우유 단계 우유 라인 세척 중 (`valve_steam`=0, `valve_milk`=1) | `machine_state`=3, `service_state`=0, `phase`=Idle, `rinse`=NoRinse, `milk_state`=3, `milk`=Wash | 확인 필요 |
| milk-S115 | 온수 밸브 닫힘, 우유 밸브 열림 → 우유 라인 표시 우유 거품 나오는 중, 우유 단계 우유 거품 중 (`valve_hot_water`=0, `valve_milk`=1) | `milk_state`=2, `milk`=Froth | 확인 필요 |
| milk-S116 | 끝낸 우유 거품 1번, 직전 주기에 끝낸 우유 거품 0번 → 우유 라인 표시 우유 거품 나오는 중, 우유 단계 두 거품 사이 쉬는 중 (`milk_count`=1, `pre(milk_count)`=0) | `milk_state`=2, `milk`=MilkGap | 확인 필요 |
| milk-S117 | 스팀 밸브 닫힘, 우유 밸브 열림 → 우유 라인 표시 세척 중, 우유 단계 우유 라인 세척 중 (`valve_steam`=0, `valve_milk`=1) | `milk_state`=3, `milk`=Wash | 확인 필요 |
| milk-S118 | 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 남은 물 100mL, 우유 세척 버튼 눌림, 우유통 빠짐, 커피 단계 원위치 대기, 직전 주기에 커피 단계 없음, 직전 주기에 기억한 우유 세척 버튼 안 눌림 → 상태 동작 중, 온수·스팀 상태 없음, 고장 번호 없음, 우유 단계 없음 (`btn_hot_water`=0, `btn_steam`=0, `tank_level_ml`=100, `btn_milk_clean`=1, `milk_present`=0, `phase`=WaitHome, `pre(phase)`=Idle, `pre(milk_clean_seen)`=0) | `machine_state`=3, `service_state`=0, `fault_code`=0, `milk`=NoMilk | 확인 필요 |
| milk-S119 | 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 남은 물 160mL, 라떼 버튼 안 눌림, 우유 세척 버튼 눌림, 음료 표시 아메리카노, 커피 단계 원위치 대기, 직전 주기에 커피 단계 없음, 직전 주기에 기억한 우유 세척 버튼 안 눌림 → 상태 동작 중, 온수·스팀 상태 없음, 고장 번호 없음, 우유 단계 없음 (`btn_hot_water`=0, `btn_steam`=0, `tank_level_ml`=160, `btn_latte`=0, `btn_milk_clean`=1, `drink_type`=2, `phase`=WaitHome, `pre(phase)`=Idle, `pre(milk_clean_seen)`=0) | `machine_state`=3, `service_state`=0, `fault_code`=0, `milk`=NoMilk | 확인 필요 |
| milk-S120 | 에스프레소 버튼 안 눌림, 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 남은 물 100mL, 우유 세척 버튼 눌림, 커피 단계 원위치 대기, 직전 주기에 찌꺼기 잔 수 10잔, 직전 주기에 기억한 우유 세척 버튼 안 눌림, 직전 주기에 이번 우유 단계 시간 0.1초, 직전 주기에 씻지 않고 지난 시간 599.9초 → 상태 동작 중, 온수·스팀 상태 없음, 고장 번호 없음, 우유 밸브 닫힘, 라떼 제조 표시 켜짐, 우유 단계 추출이 끝나기를 기다림, 우유 라인 씻은 상태 (`btn_espresso`=0, `btn_hot_water`=0, `btn_steam`=0, `tank_level_ml`=100, `btn_milk_clean`=1, `phase`=WaitHome, `pre(grounds_count)`=10, `pre(milk_clean_seen)`=0, `pre(milk_ms)`=100, `pre(milk_dirty_ms)`=599900) | `machine_state`=3, `service_state`=0, `fault_code`=0, `valve_milk`=0, `latte_active`=1, `milk`=MilkWait, `milk_line`=Clean | 확인 필요 |
| milk-S121 | 에스프레소 버튼 안 눌림, 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 아메리카노 버튼 안 눌림, 우유 세척 버튼 눌림, 커피 단계 원위치 대기, 직전 주기에 커피 단계 없음, 직전 주기에 기억한 우유 세척 버튼 안 눌림, 직전 주기에 이번 우유 단계 시간 14.9초, 직전 주기에 우유 라인 안 씻은 상태, 직전 주기에 씻지 않고 지난 시간 599.899초 → 상태 동작 중, 온수·스팀 상태 없음, 고장 번호 없음, 우유 밸브 닫힘, 라떼 제조 표시 켜짐, 우유 단계 추출이 끝나기를 기다림, 우유 라인 안 씻은 상태, 씻지 않고 지난 시간 599.999초 (`btn_espresso`=0, `btn_hot_water`=0, `btn_steam`=0, `btn_americano`=0, `btn_milk_clean`=1, `phase`=WaitHome, `pre(phase)`=Idle, `pre(milk_clean_seen)`=0, `pre(milk_ms)`=14900, `pre(milk_line)`=Dirty, `pre(milk_dirty_ms)`=599899) | `machine_state`=3, `service_state`=0, `fault_code`=0, `valve_milk`=0, `latte_active`=1, `milk`=MilkWait, `milk_line`=Dirty, `milk_dirty_ms`=599999 | 확인 필요 |
| milk-S122 | 스팀 버튼 안 눌림, 우유 세척 버튼 눌림, 온수 밸브 열림, 우유 라인 표시 없음, 직전 주기에 상태 준비, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 기억한 확인 버튼 눌림, 직전 주기에 기억한 우유 세척 버튼 안 눌림, 직전 주기에 우유 라인 씻은 상태 → 상태 동작 중, 온수·스팀 상태 온수 나오는 중, 고장 번호 4(유닛 걸림), 우유 밸브 닫힘, 라떼 제조 표시 꺼짐, 우유 단계 없음, 우유 라인 씻은 상태 (`btn_steam`=0, `btn_milk_clean`=1, `valve_hot_water`=1, `milk_state`=0, `pre(machine_state)`=2, `pre(fault_code)`=4, `pre(ack_seen)`=1, `pre(milk_clean_seen)`=0, `pre(milk_line)`=Clean) | `machine_state`=3, `service_state`=1, `fault_code`=4, `valve_milk`=0, `latte_active`=0, `milk`=NoMilk, `milk_line`=Clean | 확인 필요 |
| milk-S123 | 보일러 94.9℃, 물통 끼워짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참 아님, 히터 켜짐, 우유 세척 표시 켜짐, 직전 주기에 고장 번호 없음, 직전 주기에 이번 유닛 동작 시간 0.999초, 직전 주기에 쓰지 않은 시간 0.1초, 직전 주기에 씻지 않고 지난 시간 599.9초, 직전 주기에 기억한 우유 세척 있음, 직전 주기에 라떼 뒤 식히기 맞음 → 상태 동작 중, 온수·스팀 상태 스팀 데우는 중, 고장 번호 없음, 헹굼 단계 관계없음, 우유 라인 안 씻은 상태, 씻지 않고 지난 시간 600초, 기억한 우유 세척 없음, 라떼 뒤 식히기 아님 (`boiler_temp_dc`=949, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `heater_on`=1, `need_milk_clean`=1, `pre(fault_code)`=0, `pre(move_ms)`=999, `pre(idle_ms)`=100, `pre(milk_dirty_ms)`=599900, `pre(wash_wait)`=1, `pre(idle_cool)`=1) | `machine_state`=3, `service_state`=2, `fault_code`=0, `rinse`=NoRinse, `milk_line`=Dirty, `milk_dirty_ms`=600000, `wash_wait`=0, `idle_cool`=0 | 확인 필요 |
| milk-S125 | 전원 버튼 안 눌림, 보일러 87.9℃, 원위치 스위치 1, 압착 위치 스위치 0, 물통 끼워짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참 아님, 찌꺼기통 끼워짐, 우유 세척 버튼 눌림, 우유통 끼워짐, 켠 뒤로 커피를 뽑음 아님, 직전 주기에 상태 준비, 직전 주기에 찌꺼기통 비우기 표시 꺼짐, 직전 주기에 고장 번호 없음, 직전 주기에 유닛에 든 원두 0.001초, 직전 주기에 켠 뒤로 커피를 뽑음 맞음, 직전 주기에 기억한 라떼 버튼 안 눌림, 직전 주기에 씻지 않고 지난 시간 0.1초 → 상태 꺼짐, 온수·스팀 상태 없음, 고장 번호 없음, 헹굼 단계 관계없음 (`btn_power`=0, `boiler_temp_dc`=879, `unit_at_home`=1, `unit_at_press`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `btn_milk_clean`=1, `milk_present`=1, `coffee_made`=0, `pre(machine_state)`=2, `pre(need_grounds)`=0, `pre(fault_code)`=0, `pre(bean_ms)`=1, `pre(coffee_made)`=1, `pre(latte_seen)`=0, `pre(milk_dirty_ms)`=100) | `machine_state`=0, `service_state`=0, `fault_code`=0, `rinse`=NoRinse | 확인 필요 |
| milk-S126 | 보일러 87.9℃, 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 물통 끼워짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참 아님, 확인 버튼 안 눌림, 우유 세척 버튼 눌림, 히터 켜짐, 직전 주기에 온수·스팀 상태 스팀 분출 중, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 이번 온수·스팀 상태 시간 119.9초, 직전 주기에 기억한 우유 세척 버튼 안 눌림 → 상태 예열 중, 온수·스팀 상태 없음, 고장 번호 4(유닛 걸림) (`boiler_temp_dc`=879, `btn_hot_water`=0, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `btn_ack`=0, `btn_milk_clean`=1, `heater_on`=1, `pre(service_state)`=4, `pre(fault_code)`=4, `pre(service_ms)`=119900, `pre(milk_clean_seen)`=0) | `machine_state`=1, `service_state`=0, `fault_code`=4 | 확인 필요 |
| milk-S129 | 추출 밸브 열림, 직전 주기에 우유 단계 우유 라인 세척 중, 직전 주기에 이번 우유 단계 시간 14.899초, 직전 주기에 우유 라인 안 씻은 상태 → 상태 동작 중, 온수·스팀 상태 없음, 고장 번호 없음, 헹굼 단계 끄기 전 헹구는 중, 우유 밸브 닫힘, 라떼 제조 표시 꺼짐, 우유 단계 없음, 우유 라인 안 씻은 상태 (`valve_brew`=1, `pre(milk)`=Wash, `pre(milk_ms)`=14899, `pre(milk_line)`=Dirty) | `machine_state`=3, `service_state`=0, `fault_code`=0, `rinse`=OffRinse, `valve_milk`=0, `latte_active`=0, `milk`=NoMilk, `milk_line`=Dirty | 확인 필요 |
| milk-S130 | 전원 버튼 안 눌림, 보일러 0.1℃, 원위치 스위치 1, 압착 위치 스위치 1, 스팀 버튼 안 눌림, 물통 끼워짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참 아님, 확인 버튼 안 눌림, 직전 주기에 펌프 꺼짐, 직전 주기에 온수·스팀 상태 식히는 중, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 헹굼 단계 관계없음, 직전 주기에 기억한 우유 세척 있음, 직전 주기에 라떼 뒤 식히기 아님 → 온수·스팀 상태 없음, 고장 번호 4(유닛 걸림) (`btn_power`=0, `boiler_temp_dc`=1, `unit_at_home`=1, `unit_at_press`=1, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `btn_ack`=0, `pre(pump_on)`=0, `pre(service_state)`=5, `pre(fault_code)`=4, `pre(rinse)`=NoRinse, `pre(wash_wait)`=1, `pre(idle_cool)`=0) | `service_state`=0, `fault_code`=4 | 확인 필요 |
| milk-S131 | 보일러 0.0℃, 스팀 버튼 안 눌림, 물통 끼워짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참 아님, 상태 예열 중, 직전 주기에 온수·스팀 상태 식히는 중, 직전 주기에 헹굼 단계 관계없음, 직전 주기에 기억한 우유 세척 있음 → 온수·스팀 상태 없음, 고장 번호 1(온도 센서) (`boiler_temp_dc`=0, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `machine_state`=1, `pre(service_state)`=5, `pre(rinse)`=NoRinse, `pre(wash_wait)`=1) | `service_state`=0, `fault_code`=1 | 확인 필요 |
| milk-S132 | 보일러 145.1℃, 물통 끼워짐, 물받이 끼워짐, 상태 예열 중, 직전 주기에 우유 단계 우유 라인 세척 중, 직전 주기에 이번 우유 단계 시간 0.1초 → 온수·스팀 상태 없음, 고장 번호 2(과열) (`boiler_temp_dc`=1451, `tank_present`=1, `tray_present`=1, `machine_state`=1, `pre(milk)`=Wash, `pre(milk_ms)`=100) | `service_state`=0, `fault_code`=2 | 확인 필요 |
| milk-S133 | 보일러 0.1℃, 스팀 버튼 안 눌림, 물통 끼워짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참 아님, 상태 예열 중, 직전 주기에 온수·스팀 상태 식히는 중, 직전 주기에 헹굼 단계 관계없음, 직전 주기에 기억한 우유 세척 있음 → 온수·스팀 상태 없음, 고장 번호 3(급수 이상) (`boiler_temp_dc`=1, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `machine_state`=1, `pre(service_state)`=5, `pre(rinse)`=NoRinse, `pre(wash_wait)`=1) | `service_state`=0, `fault_code`=3 | 확인 필요 |
| milk-S134 | 전원 버튼 안 눌림, 추출 밸브 열림, 직전 주기에 온수·스팀 상태 식히는 중, 직전 주기에 헹굼 단계 관계없음, 직전 주기에 쓰지 않은 시간 1799.9초, 직전 주기에 이번 우유 단계 시간 299.9초, 직전 주기에 기억한 우유 세척 있음 → 상태 동작 중, 온수·스팀 상태 없음, 고장 번호 없음, 헹굼 단계 끄기 전 헹구는 중 (`btn_power`=0, `valve_brew`=1, `pre(service_state)`=5, `pre(rinse)`=NoRinse, `pre(idle_ms)`=1799900, `pre(milk_ms)`=299900, `pre(wash_wait)`=1) | `machine_state`=3, `service_state`=0, `fault_code`=0, `rinse`=OffRinse | 확인 필요 |
| milk-S135 | 전원 버튼 눌림, 원위치 스위치 1, 물받이 끼워짐, 확인 버튼 안 눌림, 켠 뒤로 준비가 된 적 있음, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 켠 뒤로 준비가 된 적 없음, 직전 주기에 우유 단계 우유 라인 세척 중, 직전 주기에 이번 우유 단계 시간 0.1초 → 상태 준비, 온수·스팀 상태 없음, 고장 번호 4(유닛 걸림), 취소 뒤 유닛 복귀 대기 아님 (`btn_power`=1, `unit_at_home`=1, `tray_present`=1, `btn_ack`=0, `ready_seen`=1, `pre(fault_code)`=4, `pre(ready_seen)`=0, `pre(milk)`=Wash, `pre(milk_ms)`=100) | `machine_state`=2, `service_state`=0, `fault_code`=4, `return_wait`=0 | 확인 필요 |
| milk-S136 | 전원 버튼 안 눌림, 보일러 87.9℃, 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 물통 끼워짐, 남은 물 99mL, 물받이 끼워짐, 물받이 가득 참 아님, 찌꺼기통 빠짐, 우유 세척 버튼 눌림, 유닛을 보낼 위치 원위치, 직전 주기에 상태 준비, 직전 주기에 쓰지 않은 시간 0.1초, 직전 주기에 기억한 우유 세척 버튼 안 눌림, 직전 주기에 이번 우유 단계 시간 299.9초 → 상태 예열 중, 온수·스팀 상태 없음, 고장 번호 없음 (`btn_power`=0, `boiler_temp_dc`=879, `btn_hot_water`=0, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=99, `tray_present`=1, `tray_full`=0, `grounds_present`=0, `btn_milk_clean`=1, `unit_goal`=2, `pre(machine_state)`=2, `pre(idle_ms)`=100, `pre(milk_clean_seen)`=0, `pre(milk_ms)`=299900) | `machine_state`=1, `service_state`=0, `fault_code`=0 | 확인 필요 |
| milk-S137 | 원위치 스위치 0, 물통 끼워짐, 켠 뒤로 준비가 된 적 있음, 직전 주기에 이번 유닛 동작 시간 7.9초, 직전 주기에 반대쪽으로 뺀 횟수 2번, 직전 주기에 유닛 이동 멈춤 아님, 직전 주기에 켠 뒤로 준비가 된 적 없음, 직전 주기에 우유 단계 우유 라인 세척 중, 직전 주기에 이번 우유 단계 시간 0.1초 → 상태 준비, 온수·스팀 상태 없음, 고장 번호 4(유닛 걸림), 취소 뒤 유닛 복귀 대기 아님 (`unit_at_home`=0, `tank_present`=1, `ready_seen`=1, `pre(move_ms)`=7900, `pre(unit_tries)`=2, `pre(unit_paused)`=0, `pre(ready_seen)`=0, `pre(milk)`=Wash, `pre(milk_ms)`=100) | `machine_state`=2, `service_state`=0, `fault_code`=4, `return_wait`=0 | 확인 필요 |
| milk-S138 | 전원 버튼 안 눌림, 보일러 88.0℃, 압착 위치 스위치 0, 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 물통 끼워짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참 맞음, 찌꺼기통 빠짐, 확인 버튼 눌림, 우유 세척 버튼 눌림, 직전 주기에 상태 준비, 직전 주기에 반대쪽으로 빼는 중 맞음, 직전 주기에 기억한 확인 버튼 안 눌림, 직전 주기에 쓰지 않은 시간 0.1초, 직전 주기에 기억한 우유 세척 버튼 안 눌림, 직전 주기에 이번 우유 단계 시간 299.9초 → 상태 준비, 온수·스팀 상태 없음, 고장 번호 없음 (`btn_power`=0, `boiler_temp_dc`=880, `unit_at_press`=0, `btn_hot_water`=0, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=1, `grounds_present`=0, `btn_ack`=1, `btn_milk_clean`=1, `pre(machine_state)`=2, `pre(unit_back)`=1, `pre(ack_seen)`=0, `pre(idle_ms)`=100, `pre(milk_clean_seen)`=0, `pre(milk_ms)`=299900) | `machine_state`=2, `service_state`=0, `fault_code`=0 | 확인 필요 |
| milk-S139 | 원위치 스위치 0, 히터 꺼짐, 온수 밸브 열림, 직전 주기에 고장 번호 없음, 직전 주기에 이번 유닛 동작 시간 0.999초, 직전 주기에 취소 뒤 유닛 복귀 대기 아님, 직전 주기에 우유 밸브 열림, 직전 주기에 이번 우유 단계 시간 14.899초 → 상태 동작 중, 고장 번호 없음, 취소 뒤 유닛 복귀 대기 아님, 우유 단계 우유 라인 세척 중, 이번 우유 단계 시간 14.999초 (`unit_at_home`=0, `heater_on`=0, `valve_hot_water`=1, `pre(fault_code)`=0, `pre(move_ms)`=999, `pre(return_wait)`=0, `pre(valve_milk)`=1, `pre(milk_ms)`=14899) | `machine_state`=3, `fault_code`=0, `return_wait`=0, `milk`=Wash, `milk_ms`=14999 | 확인 필요 |
| milk-S140 | 보일러 95.1℃, 이번 주기 유량 0.2mL, 원위치 스위치 0, 물통 빠짐, 확인 버튼 안 눌림, 물 보충 표시 꺼짐, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 우유 단계 우유 라인 세척 중, 직전 주기에 이번 우유 단계 시간 14.9초, 직전 주기에 우유 라인 안 씻은 상태 → 상태 꺼짐, 고장 번호 4(유닛 걸림), 취소 뒤 유닛 복귀 대기 아님, 우유 밸브 닫힘, 라떼 제조 표시 꺼짐, 우유 단계 없음, 우유 라인 씻은 상태 (`boiler_temp_dc`=951, `flow_dml`=2, `unit_at_home`=0, `tank_present`=0, `btn_ack`=0, `need_water`=0, `pre(fault_code)`=4, `pre(milk)`=Wash, `pre(milk_ms)`=14900, `pre(milk_line)`=Dirty) | `machine_state`=0, `fault_code`=4, `return_wait`=0, `valve_milk`=0, `latte_active`=0, `milk`=NoMilk, `milk_line`=Clean | 확인 필요 |
| milk-S141 | 전원 버튼 안 눌림, 보일러 95.1℃, 이번 주기 유량 0.2mL, 원위치 스위치 1, 압착 위치 스위치 1, 물통 빠짐, 직전 주기에 고장 번호 없음, 직전 주기에 우유 단계 우유 라인 세척 중 → 상태 꺼짐, 고장 번호 없음, 취소 뒤 유닛 복귀 대기 아님 (`btn_power`=0, `boiler_temp_dc`=951, `flow_dml`=2, `unit_at_home`=1, `unit_at_press`=1, `tank_present`=0, `pre(fault_code)`=0, `pre(milk)`=Wash) | `machine_state`=0, `fault_code`=0, `return_wait`=0 | 확인 필요 |
| milk-S142 | 보일러 92.9℃, 켠 뒤로 준비가 된 적 있음, 직전 주기에 고장 번호 없음, 직전 주기에 이번 유닛 동작 시간 0.999초, 직전 주기에 켠 뒤로 준비가 된 적 없음, 직전 주기에 우유 밸브 열림, 직전 주기에 이번 우유 단계 시간 299.9초 → 상태 준비, 고장 번호 없음, 취소 뒤 유닛 복귀 대기 아님 (`boiler_temp_dc`=929, `ready_seen`=1, `pre(fault_code)`=0, `pre(move_ms)`=999, `pre(ready_seen)`=0, `pre(valve_milk)`=1, `pre(milk_ms)`=299900) | `machine_state`=2, `fault_code`=0, `return_wait`=0 | 확인 필요 |
| milk-S146 | 전원 버튼 안 눌림, 보일러 87.9℃, 압착 위치 스위치 1, 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 물통 끼워짐, 물받이 끼워짐, 찌꺼기통 빠짐, 확인 버튼 눌림, 우유 세척 버튼 안 눌림, 히터 켜짐, 직전 주기에 온수·스팀 상태 없음, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 기억한 전원 버튼 안 눌림, 직전 주기에 기억한 확인 버튼 안 눌림, 직전 주기에 이번 온수·스팀 상태 시간 299.9초, 직전 주기에 켠 뒤로 준비가 된 적 있음, 직전 주기에 쓰지 않은 시간 1799.9초, 직전 주기에 이번 우유 단계 시간 14.9초 → 상태 예열 중, 고장 번호 없음, 취소 뒤 유닛 복귀 대기 아님 (`btn_power`=0, `boiler_temp_dc`=879, `unit_at_press`=1, `btn_hot_water`=0, `btn_steam`=0, `tank_present`=1, `tray_present`=1, `grounds_present`=0, `btn_ack`=1, `btn_milk_clean`=0, `heater_on`=1, `pre(service_state)`=0, `pre(fault_code)`=4, `pre(power_seen)`=0, `pre(ack_seen)`=0, `pre(service_ms)`=299900, `pre(ready_seen)`=1, `pre(idle_ms)`=1799900, `pre(milk_ms)`=14900) | `machine_state`=1, `fault_code`=0, `return_wait`=0 | 확인 필요 |
| milk-S147 | 전원 버튼 눌림, 보일러 93.1℃, 원위치 스위치 0, 물통 빠짐, 물받이 끼워짐, 직전 주기에 이번 유닛 동작 시간 7.899초, 직전 주기에 취소 뒤 유닛 복귀 대기 맞음, 직전 주기에 기억한 전원 버튼 눌림, 직전 주기에 물이 안 흐른 시간 2.899초, 직전 주기에 우유 단계 우유 라인 세척 중, 직전 주기에 이번 우유 단계 시간 0.1초 → 상태 예열 중, 고장 번호 없음, 취소 뒤 유닛 복귀 대기 맞음 (`btn_power`=1, `boiler_temp_dc`=931, `unit_at_home`=0, `tank_present`=0, `tray_present`=1, `pre(move_ms)`=7899, `pre(return_wait)`=1, `pre(power_seen)`=1, `pre(dry_ms)`=2899, `pre(milk)`=Wash, `pre(milk_ms)`=100) | `machine_state`=1, `fault_code`=0, `return_wait`=1 | 확인 필요 |
| milk-S148 | 보일러 87.9℃, 우유 단계 우유 라인 세척 중, 직전 주기에 고장 번호 없음, 직전 주기에 이번 유닛 동작 시간 7.899초, 직전 주기에 취소 뒤 유닛 복귀 대기 아님, 직전 주기에 우유 단계 우유 라인 세척 중, 직전 주기에 이번 우유 단계 시간 14.899초 → 상태 동작 중, 고장 번호 없음, 취소 뒤 유닛 복귀 대기 아님 (`boiler_temp_dc`=879, `milk`=Wash, `pre(fault_code)`=0, `pre(move_ms)`=7899, `pre(return_wait)`=0, `pre(milk)`=Wash, `pre(milk_ms)`=14899) | `machine_state`=3, `fault_code`=0, `return_wait`=0 | 확인 필요 |
| milk-S149 | 보일러 87.9℃, 원위치 스위치 1, 물통 끼워짐, 물받이 빠짐, 확인 버튼 안 눌림, 히터 켜짐, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 우유 단계 우유 라인 세척 중, 직전 주기에 이번 우유 단계 시간 0.1초 → 상태 예열 중, 고장 번호 4(유닛 걸림), 취소 뒤 유닛 복귀 대기 아님 (`boiler_temp_dc`=879, `unit_at_home`=1, `tank_present`=1, `tray_present`=0, `btn_ack`=0, `heater_on`=1, `pre(fault_code)`=4, `pre(milk)`=Wash, `pre(milk_ms)`=100) | `machine_state`=1, `fault_code`=4, `return_wait`=0 | 확인 필요 |
| milk-S150 | 보일러 87.9℃, 이번 주기 유량 0.1mL, 원위치 스위치 0, 물통 빠짐, 확인 버튼 눌림, 물 보충 표시 꺼짐, 직전 주기에 이번 유닛 동작 시간 7.899초, 직전 주기에 기억한 확인 버튼 안 눌림, 직전 주기에 우유 단계 우유 라인 세척 중 → 상태 꺼짐, 고장 번호 없음, 취소 뒤 유닛 복귀 대기 아님 (`boiler_temp_dc`=879, `flow_dml`=1, `unit_at_home`=0, `tank_present`=0, `btn_ack`=1, `need_water`=0, `pre(move_ms)`=7899, `pre(ack_seen)`=0, `pre(milk)`=Wash) | `machine_state`=0, `fault_code`=0, `return_wait`=0 | 확인 필요 |
| milk-S151 | 전원 버튼 안 눌림, 보일러 0.1℃, 이번 주기 유량 0.1mL, 원위치 스위치 1, 압착 위치 스위치 1, 물통 빠짐, 직전 주기에 고장 번호 없음, 직전 주기에 우유 단계 우유 라인 세척 중 → 상태 꺼짐, 고장 번호 없음, 취소 뒤 유닛 복귀 대기 아님 (`btn_power`=0, `boiler_temp_dc`=1, `flow_dml`=1, `unit_at_home`=1, `unit_at_press`=1, `tank_present`=0, `pre(fault_code)`=0, `pre(milk)`=Wash) | `machine_state`=0, `fault_code`=0, `return_wait`=0 | 확인 필요 |
| milk-S152 | 보일러 0.1℃, 원위치 스위치 0, 히터 켜짐, 직전 주기에 이번 유닛 동작 시간 7.9초, 직전 주기에 반대쪽으로 뺀 횟수 2번, 직전 주기에 유닛 이동 멈춤 아님, 직전 주기에 우유 밸브 열림, 직전 주기에 이번 우유 단계 시간 299.9초 → 상태 예열 중, 고장 번호 4(유닛 걸림), 취소 뒤 유닛 복귀 대기 아님 (`boiler_temp_dc`=1, `unit_at_home`=0, `heater_on`=1, `pre(move_ms)`=7900, `pre(unit_tries)`=2, `pre(unit_paused)`=0, `pre(valve_milk)`=1, `pre(milk_ms)`=299900) | `machine_state`=1, `fault_code`=4, `return_wait`=0 | 확인 필요 |
| milk-S153 | 보일러 0.0℃, 물통 빠짐, 물 보충 표시 켜짐, 직전 주기에 취소 뒤 유닛 복귀 대기 아님, 직전 주기에 우유 단계 우유 라인 세척 중 → 상태 예열 중, 고장 번호 1(온도 센서), 취소 뒤 유닛 복귀 대기 아님 (`boiler_temp_dc`=0, `tank_present`=0, `need_water`=1, `pre(return_wait)`=0, `pre(milk)`=Wash) | `machine_state`=1, `fault_code`=1, `return_wait`=0 | 확인 필요 |
| milk-S154 | 보일러 145.1℃, 원위치 스위치 0, 물통 빠짐, 물 보충 표시 켜짐, 직전 주기에 취소 뒤 유닛 복귀 대기 맞음, 직전 주기에 우유 단계 우유 라인 세척 중 → 상태 예열 중, 고장 번호 2(과열), 취소 뒤 유닛 복귀 대기 맞음 (`boiler_temp_dc`=1451, `unit_at_home`=0, `tank_present`=0, `need_water`=1, `pre(return_wait)`=1, `pre(milk)`=Wash) | `machine_state`=1, `fault_code`=2, `return_wait`=1 | 확인 필요 |
| milk-S155 | 보일러 0.1℃, 이번 주기 유량 0mL, 물통 빠짐, 물 보충 표시 켜짐, 켠 뒤로 준비가 된 적 없음, 직전 주기에 물이 안 흐른 시간 2.9초, 직전 주기에 우유 단계 우유 라인 세척 중 → 상태 예열 중, 고장 번호 3(급수 이상), 취소 뒤 유닛 복귀 대기 아님 (`boiler_temp_dc`=1, `flow_dml`=0, `tank_present`=0, `need_water`=1, `ready_seen`=0, `pre(dry_ms)`=2900, `pre(milk)`=Wash) | `machine_state`=1, `fault_code`=3, `return_wait`=0 | 확인 필요 |
| milk-S156 | 전원 버튼 안 눌림, 스팀 버튼 안 눌림, 물통 빠짐, 우유 세척 버튼 안 눌림, 상태 동작 중, 직전 주기에 고장 번호 없음, 직전 주기에 이번 유닛 동작 시간 7.899초, 직전 주기에 쓰지 않은 시간 0.1초, 직전 주기에 기억한 우유 세척 있음, 직전 주기에 라떼 뒤 식히기 맞음 → 온수·스팀 상태 식히는 중, 고장 번호 없음, 헹굼 단계 관계없음, 기억한 우유 세척 있음, 라떼 뒤 식히기 맞음 (`btn_power`=0, `btn_steam`=0, `tank_present`=0, `btn_milk_clean`=0, `machine_state`=3, `pre(fault_code)`=0, `pre(move_ms)`=7899, `pre(idle_ms)`=100, `pre(wash_wait)`=1, `pre(idle_cool)`=1) | `service_state`=5, `fault_code`=0, `rinse`=NoRinse, `wash_wait`=1, `idle_cool`=1 | 확인 필요 |
| milk-S157 | 고장 번호 4(유닛 걸림), 식히는 물 흐름, 직전 주기에 온수·스팀 상태 스팀 분출 중, 직전 주기에 기억한 우유 세척 있음 → 온수·스팀 상태 식히는 중, 헹굼 단계 관계없음, 기억한 우유 세척 없음 (`fault_code`=4, `flush_on`=1, `pre(service_state)`=4, `pre(wash_wait)`=1) | `service_state`=5, `rinse`=NoRinse, `wash_wait`=0 | 확인 필요 |
| milk-S158 | 전원 버튼 안 눌림, 이번 온수·스팀 상태 시간 0.2초, 이번 헹굼 단계 시간 0초, 직전 주기에 온수·스팀 상태 식히는 중, 직전 주기에 기억한 우유 세척 있음 → 온수·스팀 상태 식히는 중, 고장 번호 없음, 헹굼 단계 끄기 전 식히는 중, 기억한 우유 세척 없음, 라떼 뒤 식히기 아님 (`btn_power`=0, `service_ms`=200, `rinse_ms`=0, `pre(service_state)`=5, `pre(wash_wait)`=1) | `service_state`=5, `fault_code`=0, `rinse`=OffCool, `wash_wait`=0, `idle_cool`=0 | 확인 필요 |
| milk-S159 | 우유 세척 버튼 안 눌림, 고장 번호 4(유닛 걸림), 식히는 물 흐름, 직전 주기에 온수·스팀 상태 식히는 중, 직전 주기에 헹굼 단계 관계없음, 직전 주기에 기억한 우유 세척 버튼 안 눌림, 직전 주기에 기억한 우유 세척 없음 → 온수·스팀 상태 식히는 중, 헹굼 단계 관계없음, 기억한 우유 세척 없음 (`btn_milk_clean`=0, `fault_code`=4, `flush_on`=1, `pre(service_state)`=5, `pre(rinse)`=NoRinse, `pre(milk_clean_seen)`=0, `pre(wash_wait)`=0) | `service_state`=5, `rinse`=NoRinse, `wash_wait`=0 | 확인 필요 |
| milk-S160 | 우유 세척 버튼 눌림, 고장 번호 4(유닛 걸림), 식히는 물 흐름, 직전 주기에 온수·스팀 상태 식히는 중, 직전 주기에 헹굼 단계 관계없음, 직전 주기에 기억한 우유 세척 버튼 안 눌림, 직전 주기에 기억한 우유 세척 없음 → 온수·스팀 상태 식히는 중, 헹굼 단계 관계없음, 기억한 우유 세척 있음 (`btn_milk_clean`=1, `fault_code`=4, `flush_on`=1, `pre(service_state)`=5, `pre(rinse)`=NoRinse, `pre(milk_clean_seen)`=0, `pre(wash_wait)`=0) | `service_state`=5, `rinse`=NoRinse, `wash_wait`=1 | 확인 필요 |
| milk-S161 | 우유 세척 버튼 눌림, 고장 번호 4(유닛 걸림), 식히는 물 흐름, 직전 주기에 온수·스팀 상태 식히는 중, 직전 주기에 헹굼 단계 관계없음, 직전 주기에 기억한 우유 세척 버튼 눌림, 직전 주기에 기억한 우유 세척 없음 → 온수·스팀 상태 식히는 중, 헹굼 단계 관계없음, 기억한 우유 세척 없음 (`btn_milk_clean`=1, `fault_code`=4, `flush_on`=1, `pre(service_state)`=5, `pre(rinse)`=NoRinse, `pre(milk_clean_seen)`=1, `pre(wash_wait)`=0) | `service_state`=5, `rinse`=NoRinse, `wash_wait`=0 | 확인 필요 |
| milk-S162 | 보일러 92.9℃, 원위치 스위치 1, 압착 위치 스위치 0, 물통 끼워짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참 아님, 찌꺼기통 빠짐, 추출 밸브 닫힘, 직전 주기에 꺼질 예정 맞음, 직전 주기에 만드는 잔 수 1잔, 직전 주기에 유닛에 든 원두 0초, 직전 주기에 켠 뒤로 커피를 뽑음 맞음, 직전 주기에 우유 단계 두 거품 사이 쉬는 중, 직전 주기에 이번 우유 단계 시간 19.9초, 직전 주기에 우유 라인 지금 라떼에서 우유가 지나감 → 상태 동작 중, 온수·스팀 상태 없음, 고장 번호 없음, 헹굼 단계 관계없음, 우유 밸브 닫힘, 라떼 제조 표시 켜짐, 우유 단계 우유 거품 중, 우유 라인 지금 라떼에서 우유가 지나감 (`boiler_temp_dc`=929, `unit_at_home`=1, `unit_at_press`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `grounds_present`=0, `valve_brew`=0, `pre(off_pending)`=1, `pre(two_cup)`=0, `pre(bean_ms)`=0, `pre(coffee_made)`=1, `pre(milk)`=MilkGap, `pre(milk_ms)`=19900, `pre(milk_line)`=InUse) | `machine_state`=3, `service_state`=0, `fault_code`=0, `rinse`=NoRinse, `valve_milk`=0, `latte_active`=1, `milk`=Froth, `milk_line`=InUse | 확인 필요 |
| milk-S163 | 전원 버튼 안 눌림, 보일러 95.1℃, 원위치 스위치 1, 압착 위치 스위치 0, 물통 끼워짐, 직전 주기에 꺼질 예정 아님, 직전 주기에 기억한 전원 버튼 안 눌림, 직전 주기에 우유 라인 표시 데우는 중, 직전 주기에 이번 우유 단계 시간 299.9초, 직전 주기에 우유 라인 지금 라떼에서 우유가 지나감 → 온수·스팀 상태 식히는 중, 고장 번호 없음, 헹굼 단계 관계없음, 우유 밸브 닫힘, 라떼 제조 표시 꺼짐, 우유 단계 없음, 우유 라인 안 씻은 상태, 씻지 않고 지난 시간 0초, 라떼 뒤 식히기 맞음 (`btn_power`=0, `boiler_temp_dc`=951, `unit_at_home`=1, `unit_at_press`=0, `tank_present`=1, `pre(off_pending)`=0, `pre(power_seen)`=0, `pre(milk_state)`=1, `pre(milk_ms)`=299900, `pre(milk_line)`=InUse) | `service_state`=5, `fault_code`=0, `rinse`=NoRinse, `valve_milk`=0, `latte_active`=0, `milk`=NoMilk, `milk_line`=Dirty, `milk_dirty_ms`=0, `idle_cool`=1 | 확인 필요 |
| milk-S164 | 보일러 94.9℃, 원위치 스위치 1, 물통 끼워짐, 남은 물 100mL, 물받이 가득 참 아님, 꺼질 예정 맞음, 우유 라인 표시 우유 거품 나오는 중, 이번 우유 단계 시간 19.999초, 직전 주기에 만드는 잔 수 1잔, 직전 주기에 유닛에 든 원두 0초, 직전 주기에 켠 뒤로 커피를 뽑음 맞음, 직전 주기에 우유 밸브 닫힘, 직전 주기에 우유 거품이 멈춘 시간 179.9초, 직전 주기에 우유 라인 안 씻은 상태 → 상태 동작 중, 온수·스팀 상태 없음, 고장 번호 없음, 헹굼 단계 관계없음, 우유 밸브 열림, 라떼 제조 표시 켜짐, 우유 단계 우유 거품 중, 우유 라인 지금 라떼에서 우유가 지나감 (`boiler_temp_dc`=949, `unit_at_home`=1, `tank_present`=1, `tank_level_ml`=100, `tray_full`=0, `off_pending`=1, `milk_state`=2, `milk_ms`=19999, `pre(two_cup)`=0, `pre(bean_ms)`=0, `pre(coffee_made)`=1, `pre(valve_milk)`=0, `pre(milk_halt_ms)`=179900, `pre(milk_line)`=Dirty) | `machine_state`=3, `service_state`=0, `fault_code`=0, `rinse`=NoRinse, `valve_milk`=1, `latte_active`=1, `milk`=Froth, `milk_line`=InUse | 확인 필요 |
| milk-S165 | 보일러 94.9℃, 원위치 스위치 1, 물통 끼워짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참 아님, 찌꺼기통 빠짐, 꺼질 예정 맞음, 끝낸 우유 거품 0번, 직전 주기에 유닛에 든 원두 0초, 직전 주기에 켠 뒤로 커피를 뽑음 맞음, 직전 주기에 우유 밸브 열림, 직전 주기에 우유 거품이 멈춘 시간 179.9초, 직전 주기에 우유 라인 안 씻은 상태 → 고장 번호 없음, 헹굼 단계 관계없음, 우유 밸브 닫힘, 라떼 제조 표시 켜짐, 우유 단계 우유 거품 중, 우유 라인 안 씻은 상태 (`boiler_temp_dc`=949, `unit_at_home`=1, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `grounds_present`=0, `off_pending`=1, `milk_count`=0, `pre(bean_ms)`=0, `pre(coffee_made)`=1, `pre(valve_milk)`=1, `pre(milk_halt_ms)`=179900, `pre(milk_line)`=Dirty) | `fault_code`=0, `rinse`=NoRinse, `valve_milk`=0, `latte_active`=1, `milk`=Froth, `milk_line`=Dirty | 확인 필요 |
| milk-S166 | 보일러 87.9℃, 히터 켜짐, 고장 번호 4(유닛 걸림), 직전 주기에 상태 예열 중, 직전 주기에 우유 라인 안 씻은 상태, 직전 주기에 씻지 않고 지난 시간 599.9초 → 상태 예열 중, 우유 세척 표시 켜짐, 라떼 제조 표시 꺼짐, 우유 라인 안 씻은 상태, 씻지 않고 지난 시간 600초 (`boiler_temp_dc`=879, `heater_on`=1, `fault_code`=4, `pre(machine_state)`=1, `pre(milk_line)`=Dirty, `pre(milk_dirty_ms)`=599900) | `machine_state`=1, `need_milk_clean`=1, `latte_active`=0, `milk_line`=Dirty, `milk_dirty_ms`=600000 | 확인 필요 |
| milk-S172 | 헹굼 단계 켤 때 헹굼 예정, 직전 주기에 우유 라인 안 씻은 상태, 직전 주기에 씻지 않고 지난 시간 599.899초 → 상태 예열 중, 우유 세척 표시 꺼짐, 라떼 제조 표시 꺼짐, 우유 라인 안 씻은 상태, 씻지 않고 지난 시간 599.999초 (`rinse`=Due, `pre(milk_line)`=Dirty, `pre(milk_dirty_ms)`=599899) | `machine_state`=1, `need_milk_clean`=0, `latte_active`=0, `milk_line`=Dirty, `milk_dirty_ms`=599999 | 확인 필요 |
| milk-S178 | 히터 켜짐, 고장 번호 4(유닛 걸림), 직전 주기에 상태 예열 중, 직전 주기에 헹굼 단계 관계없음, 직전 주기에 우유 라인 안 씻은 상태, 직전 주기에 씻지 않고 지난 시간 599.899초 → 상태 예열 중, 우유 세척 표시 꺼짐, 라떼 제조 표시 꺼짐, 우유 라인 안 씻은 상태, 씻지 않고 지난 시간 599.999초 (`heater_on`=1, `fault_code`=4, `pre(machine_state)`=1, `pre(rinse)`=NoRinse, `pre(milk_line)`=Dirty, `pre(milk_dirty_ms)`=599899) | `machine_state`=1, `need_milk_clean`=0, `latte_active`=0, `milk_line`=Dirty, `milk_dirty_ms`=599999 | 확인 필요 |
| milk-S180 | 보일러 59.9℃, 원위치 스위치 1, 물통 끼워짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참 아님, 우유통 빠짐, 꺼질 예정 맞음, 우유 라인 표시 데우는 중, 직전 주기에 커피 단계 원위치로 복귀, 직전 주기에 유닛에 든 원두 0초, 직전 주기에 켠 뒤로 커피를 뽑음 맞음, 직전 주기에 이번 우유 단계 시간 0초 → 상태 동작 중, 온수·스팀 상태 없음, 고장 번호 없음, 헹굼 단계 관계없음, 우유 단계 스팀 온도로 데우는 중, 이번 우유 단계 시간 0.1초 (`boiler_temp_dc`=599, `unit_at_home`=1, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `milk_present`=0, `off_pending`=1, `milk_state`=1, `pre(phase)`=Return, `pre(bean_ms)`=0, `pre(coffee_made)`=1, `pre(milk_ms)`=0) | `machine_state`=3, `service_state`=0, `fault_code`=0, `rinse`=NoRinse, `milk`=MilkHeat, `milk_ms`=100 | 확인 필요 |
| milk-S181 | 보일러 59.9℃, 원위치 스위치 1, 물통 끼워짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참 아님, 찌꺼기통 빠짐, 꺼질 예정 맞음, 우유 라인 표시 우유 거품 나오는 중, 끝낸 우유 거품 0번, 직전 주기에 유닛에 든 원두 0초, 직전 주기에 켠 뒤로 커피를 뽑음 맞음, 직전 주기에 우유 밸브 닫힘, 직전 주기에 이번 우유 단계 시간 0.1초, 직전 주기에 우유 거품이 멈춘 시간 179.899초 → 고장 번호 없음, 헹굼 단계 관계없음, 우유 단계 우유 거품 중, 이번 우유 단계 시간 0.1초 (`boiler_temp_dc`=599, `unit_at_home`=1, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `grounds_present`=0, `off_pending`=1, `milk_state`=2, `milk_count`=0, `pre(bean_ms)`=0, `pre(coffee_made)`=1, `pre(valve_milk)`=0, `pre(milk_ms)`=100, `pre(milk_halt_ms)`=179899) | `fault_code`=0, `rinse`=NoRinse, `milk`=Froth, `milk_ms`=100 | 확인 필요 |
| milk-S182 | 물받이 끼워짐, 찌꺼기통 끼워짐, 우유 밸브 닫힘, 우유 라인 표시 우유 거품 나오는 중, 직전 주기에 이번 우유 단계 시간 0초 → 우유 단계 두 거품 사이 쉬는 중, 이번 우유 단계 시간 0.1초 (`tray_present`=1, `grounds_present`=1, `valve_milk`=0, `milk_state`=2, `pre(milk_ms)`=0) | `milk`=MilkGap, `milk_ms`=100 | 확인 필요 |
| milk-S183 | 보일러 87.9℃, 원위치 스위치 0, 온수 밸브 열림, 온수·스팀 상태 없음, 유닛을 보낼 위치 없음, 직전 주기에 상태 준비, 직전 주기에 추출이 멈춘 시간 2초, 직전 주기에 쓰지 않은 시간 0.1초 → 상태 동작 중, 고장 번호 4(유닛 걸림), 우유 단계 우유 라인 세척 중, 이번 우유 단계 시간 0초 (`boiler_temp_dc`=879, `unit_at_home`=0, `valve_hot_water`=1, `service_state`=0, `unit_goal`=0, `pre(machine_state)`=2, `pre(pump_off_ms)`=2000, `pre(idle_ms)`=100) | `machine_state`=3, `fault_code`=4, `milk`=Wash, `milk_ms`=0 | 확인 필요 |
| milk-S184 | 보일러 87.9℃, 원위치 스위치 1, 물통 끼워짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참 아님, 꺼질 예정 맞음, 이번 우유 단계 시간 0초, 직전 주기에 유닛에 든 원두 0초, 직전 주기에 켠 뒤로 커피를 뽑음 맞음, 직전 주기에 우유 밸브 열림 → 상태 동작 중, 온수·스팀 상태 없음, 고장 번호 없음, 헹굼 단계 관계없음, 우유 단계 두 거품 사이 쉬는 중, 끝낸 우유 거품 1번 (`boiler_temp_dc`=879, `unit_at_home`=1, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `off_pending`=1, `milk_ms`=0, `pre(bean_ms)`=0, `pre(coffee_made)`=1, `pre(valve_milk)`=1) | `machine_state`=3, `service_state`=0, `fault_code`=0, `rinse`=NoRinse, `milk`=MilkGap, `milk_count`=1 | 확인 필요 |
| milk-S185 | 스팀 밸브 열림, 직전 주기에 끝낸 우유 거품 1번 → 우유 단계 우유 거품 중, 끝낸 우유 거품 1번 (`valve_steam`=1, `pre(milk_count)`=1) | `milk`=Froth, `milk_count`=1 | 확인 필요 |
| milk-S186 | 전원 버튼 눌림, 원위치 스위치 0, 스팀 버튼 안 눌림, 물통 빠짐, 상태 동작 중, 커피 단계 없음, 직전 주기에 쓰지 않은 시간 1799.9초, 직전 주기에 끝낸 우유 거품 1번 → 온수·스팀 상태 식히는 중, 고장 번호 4(유닛 걸림), 헹굼 단계 관계없음, 우유 단계 없음, 끝낸 우유 거품 0번, 라떼 뒤 식히기 맞음 (`btn_power`=1, `unit_at_home`=0, `btn_steam`=0, `tank_present`=0, `machine_state`=3, `phase`=Idle, `pre(idle_ms)`=1799900, `pre(milk_count)`=1) | `service_state`=5, `fault_code`=4, `rinse`=NoRinse, `milk`=NoMilk, `milk_count`=0, `idle_cool`=1 | 확인 필요 |
| milk-S187 | 우유 라인 표시 우유 거품 나오는 중, 이번 우유 단계 시간 0초, 직전 주기에 우유 단계 두 거품 사이 쉬는 중, 직전 주기에 끝낸 우유 거품 0번 → 우유 단계 우유 거품 중, 끝낸 우유 거품 0번 (`milk_state`=2, `milk_ms`=0, `pre(milk)`=MilkGap, `pre(milk_count)`=0) | `milk`=Froth, `milk_count`=0 | 확인 필요 |
| milk-S188 | 전원 버튼 안 눌림, 원위치 스위치 1, 물받이 빠짐, 찌꺼기통 끼워짐, 우유통 끼워짐, 상태 동작 중, 직전 주기에 꺼질 예정 아님, 직전 주기에 우유 밸브 닫힘, 직전 주기에 우유 단계 우유 거품 중, 직전 주기에 우유 거품이 멈춘 시간 179.9초 → 온수·스팀 상태 식히는 중, 고장 번호 없음, 헹굼 단계 관계없음, 라떼 뒤 식히기 맞음 (`btn_power`=0, `unit_at_home`=1, `tray_present`=0, `grounds_present`=1, `milk_present`=1, `machine_state`=3, `pre(off_pending)`=0, `pre(valve_milk)`=0, `pre(milk)`=Froth, `pre(milk_halt_ms)`=179900) | `service_state`=5, `fault_code`=0, `rinse`=NoRinse, `idle_cool`=1 | 확인 필요 |
| milk-S189 | 전원 버튼 안 눌림, 원위치 스위치 1, 물받이 끼워짐, 찌꺼기통 빠짐, 우유통 끼워짐, 상태 동작 중, 직전 주기에 꺼질 예정 아님, 직전 주기에 우유 밸브 닫힘, 직전 주기에 우유 단계 우유 거품 중, 직전 주기에 우유 거품이 멈춘 시간 179.9초 → 온수·스팀 상태 식히는 중, 고장 번호 없음, 헹굼 단계 관계없음, 라떼 뒤 식히기 맞음 (`btn_power`=0, `unit_at_home`=1, `tray_present`=1, `grounds_present`=0, `milk_present`=1, `machine_state`=3, `pre(off_pending)`=0, `pre(valve_milk)`=0, `pre(milk)`=Froth, `pre(milk_halt_ms)`=179900) | `service_state`=5, `fault_code`=0, `rinse`=NoRinse, `idle_cool`=1 | 확인 필요 |
| milk-S190 | 전원 버튼 안 눌림, 원위치 스위치 1, 물통 빠짐, 상태 동작 중, 직전 주기에 커피 단계 원위치로 복귀, 직전 주기에 꺼질 예정 아님, 직전 주기에 우유 라인 표시 없음 → 온수·스팀 상태 식히는 중, 고장 번호 없음, 헹굼 단계 관계없음, 라떼 뒤 식히기 맞음 (`btn_power`=0, `unit_at_home`=1, `tank_present`=0, `machine_state`=3, `pre(phase)`=Return, `pre(off_pending)`=0, `pre(milk_state)`=0) | `service_state`=5, `fault_code`=0, `rinse`=NoRinse, `idle_cool`=1 | 확인 필요 |
| milk-S191 | 전원 버튼 안 눌림, 보일러 129.9℃, 원위치 스위치 1, 압착 위치 스위치 0, 이번 커피 단계 시간 0초, 직전 주기에 꺼질 예정 아님, 직전 주기에 우유 라인 표시 데우는 중 → 온수·스팀 상태 식히는 중, 고장 번호 없음, 헹굼 단계 관계없음, 라떼 뒤 식히기 맞음 (`btn_power`=0, `boiler_temp_dc`=1299, `unit_at_home`=1, `unit_at_press`=0, `phase_ms`=0, `pre(off_pending)`=0, `pre(milk_state)`=1) | `service_state`=5, `fault_code`=0, `rinse`=NoRinse, `idle_cool`=1 | 확인 필요 |
| milk-S192 | 전원 버튼 안 눌림, 원위치 스위치 1, 우유통 빠짐, 상태 동작 중, 직전 주기에 꺼질 예정 아님, 직전 주기에 우유 단계 두 거품 사이 쉬는 중 → 온수·스팀 상태 식히는 중, 고장 번호 없음, 헹굼 단계 관계없음, 라떼 뒤 식히기 맞음 (`btn_power`=0, `unit_at_home`=1, `milk_present`=0, `machine_state`=3, `pre(off_pending)`=0, `pre(milk)`=MilkGap) | `service_state`=5, `fault_code`=0, `rinse`=NoRinse, `idle_cool`=1 | 확인 필요 |
| milk-S193 | 전원 버튼 안 눌림, 보일러 130.0℃, 원위치 스위치 1, 압착 위치 스위치 0, 우유통 빠짐, 직전 주기에 꺼질 예정 아님, 직전 주기에 우유 라인 표시 데우는 중 → 온수·스팀 상태 식히는 중, 고장 번호 없음, 헹굼 단계 관계없음, 라떼 뒤 식히기 맞음 (`btn_power`=0, `boiler_temp_dc`=1300, `unit_at_home`=1, `unit_at_press`=0, `milk_present`=0, `pre(off_pending)`=0, `pre(milk_state)`=1) | `service_state`=5, `fault_code`=0, `rinse`=NoRinse, `idle_cool`=1 | 확인 필요 |
| milk-S194 | 전원 버튼 안 눌림, 원위치 스위치 1, 우유통 끼워짐, 상태 동작 중, 직전 주기에 꺼질 예정 아님, 직전 주기에 만드는 잔 수 1잔, 직전 주기에 우유 밸브 열림, 직전 주기에 이번 우유 단계 시간 19.9초 → 온수·스팀 상태 식히는 중, 고장 번호 없음, 헹굼 단계 관계없음, 라떼 뒤 식히기 맞음 (`btn_power`=0, `unit_at_home`=1, `milk_present`=1, `machine_state`=3, `pre(off_pending)`=0, `pre(two_cup)`=0, `pre(valve_milk)`=1, `pre(milk_ms)`=19900) | `service_state`=5, `fault_code`=0, `rinse`=NoRinse, `idle_cool`=1 | 확인 필요 |
| milk-S195 | 전원 버튼 안 눌림, 원위치 스위치 1, 우유통 끼워짐, 상태 동작 중, 이번 커피 단계 시간 0초, 직전 주기에 꺼질 예정 아님, 직전 주기에 만드는 잔 수 2잔, 직전 주기에 우유 밸브 열림 → 온수·스팀 상태 식히는 중, 고장 번호 없음, 헹굼 단계 관계없음, 라떼 뒤 식히기 맞음 (`btn_power`=0, `unit_at_home`=1, `milk_present`=1, `machine_state`=3, `phase_ms`=0, `pre(off_pending)`=0, `pre(two_cup)`=1, `pre(valve_milk)`=1) | `service_state`=5, `fault_code`=0, `rinse`=NoRinse, `idle_cool`=1 | 확인 필요 |
| milk-S196 | 음료 표시 없음, 커피 단계 원위치 대기, 직전 주기에 커피 단계 없음 → 아메리카노 온수 없음, 라떼 제조 표시 켜짐, 우유 단계 추출이 끝나기를 기다림 (`drink_type`=0, `phase`=WaitHome, `pre(phase)`=Idle) | `pour`=NoPour, `latte_active`=1, `milk`=MilkWait | 확인 필요 |
| milk-S197 | 우유 라인 표시 데우는 중 → 아메리카노 온수 없음, 라떼 제조 표시 켜짐, 우유 단계 스팀 온도로 데우는 중 (`milk_state`=1) | `pour`=NoPour, `latte_active`=1, `milk`=MilkHeat | 확인 필요 |
| milk-S198 | 온수 밸브 닫힘, 우유 밸브 열림 → 아메리카노 온수 없음, 라떼 제조 표시 켜짐, 우유 단계 우유 거품 중 (`valve_hot_water`=0, `valve_milk`=1) | `pour`=NoPour, `latte_active`=1, `milk`=Froth | 확인 필요 |
| milk-S199 | 물받이 끼워짐, 찌꺼기통 끼워짐, 우유 밸브 닫힘, 우유 라인 표시 우유 거품 나오는 중 → 아메리카노 온수 없음, 라떼 제조 표시 켜짐, 우유 단계 두 거품 사이 쉬는 중 (`tray_present`=1, `grounds_present`=1, `valve_milk`=0, `milk_state`=2) | `pour`=NoPour, `latte_active`=1, `milk`=MilkGap | 확인 필요 |
| milk-S201 | 온수 밸브 닫힘, 우유 밸브 열림 → 커피 단계 원위치로 복귀, 우유 단계 우유 거품 중 (`valve_hot_water`=0, `valve_milk`=1) | `phase`=Return, `milk`=Froth | 확인 필요 |
| milk-S202 | 물받이 끼워짐, 찌꺼기통 끼워짐, 우유 밸브 닫힘, 우유 라인 표시 우유 거품 나오는 중 → 커피 단계 원위치로 복귀, 우유 단계 두 거품 사이 쉬는 중 (`tray_present`=1, `grounds_present`=1, `valve_milk`=0, `milk_state`=2) | `phase`=Return, `milk`=MilkGap | 확인 필요 |
| milk-S203 | 상태 동작 중, 고장 번호 4(유닛 걸림), 직전 주기에 우유 단계 두 거품 사이 쉬는 중 → 온수·스팀 상태 식히는 중, 헹굼 단계 관계없음, 라떼 뒤 식히기 맞음 (`machine_state`=3, `fault_code`=4, `pre(milk)`=MilkGap) | `service_state`=5, `rinse`=NoRinse, `idle_cool`=1 | 확인 필요 |
| milk-S8001 | 확인 버튼 눌림, 우유 밸브 열림, 직전 주기에 유닛 모터 멈춤, 직전 주기에 기억한 확인 버튼 안 눌림, 직전 주기에 쓰지 않은 시간 1799.9초, 직전 주기에 쓰지 않은 시간으로 치는 식히기 맞음 → 상태 동작 중, 온수·스팀 상태 없음, 고장 번호 없음, 커피 단계 없음, 우유 단계 우유 라인 세척 중 (`btn_ack`=1, `valve_milk`=1, `pre(unit_motor)`=0, `pre(ack_seen)`=0, `pre(idle_ms)`=1799900, `pre(idle_cool)`=1) | `machine_state`=3, `service_state`=0, `fault_code`=0, `phase`=Idle, `milk`=Wash | 확인 필요 |
| milk-S8002 | 확인 버튼 눌림, 우유 밸브 열림, 직전 주기에 반대쪽으로 뺀 횟수 0번, 직전 주기에 기억한 확인 버튼 안 눌림, 직전 주기에 켠 뒤로 준비가 된 적 있음, 직전 주기에 쓰지 않은 시간 1799.9초, 직전 주기에 쓰지 않은 시간으로 치는 식히기 맞음 → 상태 동작 중, 온수·스팀 상태 없음, 고장 번호 없음, 커피 단계 없음, 우유 단계 우유 라인 세척 중 (`btn_ack`=1, `valve_milk`=1, `pre(unit_tries)`=0, `pre(ack_seen)`=0, `pre(ready_seen)`=1, `pre(idle_ms)`=1799899, `pre(idle_cool)`=1) | `machine_state`=3, `service_state`=0, `fault_code`=0, `phase`=Idle, `milk`=Wash | 확인 필요 |
| milk-S8003 | 전원 버튼 안 눌림, 보일러 88.0℃, 압착 위치 스위치 1, 스팀 버튼 안 눌림, 물받이 빠짐, 유닛을 보낼 위치 원위치, 직전 주기에 온수·스팀 상태 없음, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 기억한 전원 버튼 안 눌림, 직전 주기에 이번 온수·스팀 상태 시간 299.9초, 직전 주기에 켠 뒤로 준비가 된 적 있음, 직전 주기에 쓰지 않은 시간 1799.9초, 직전 주기에 이번 우유 단계 시간 14.9초, 직전 주기에 우유 라인 안 씻은 상태 → 상태 준비, 고장 번호 없음, 취소 뒤 유닛 복귀 대기 아님, 우유 밸브 닫힘, 라떼 제조 표시 꺼짐, 우유 단계 없음, 우유 라인 씻은 상태 (`btn_power`=0, `boiler_temp_dc`=880, `unit_at_press`=1, `btn_steam`=0, `tray_present`=0, `unit_goal`=2, `pre(service_state)`=0, `pre(fault_code)`=4, `pre(power_seen)`=0, `pre(service_ms)`=299900, `pre(ready_seen)`=1, `pre(idle_ms)`=1799900, `pre(milk_ms)`=14900, `pre(milk_line)`=Dirty) | `machine_state`=2, `fault_code`=0, `return_wait`=0, `valve_milk`=0, `latte_active`=0, `milk`=NoMilk, `milk_line`=Clean | 확인 필요 |
| milk-S8004 | 보일러 87.9℃, 압착 위치 스위치 1, 스팀 버튼 안 눌림, 물통 빠짐, 확인 버튼 안 눌림, 히터 켜짐, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 이번 온수·스팀 상태 시간 299.9초, 직전 주기에 켠 뒤로 준비가 된 적 있음, 직전 주기에 쓰지 않은 시간 1799.9초, 직전 주기에 우유 단계 우유 라인 세척 중 → 상태 예열 중, 고장 번호 4(유닛 걸림), 취소 뒤 유닛 복귀 대기 아님 (`boiler_temp_dc`=879, `unit_at_press`=1, `btn_steam`=0, `tank_present`=0, `btn_ack`=0, `heater_on`=1, `pre(fault_code)`=4, `pre(service_ms)`=299900, `pre(ready_seen)`=1, `pre(idle_ms)`=1799900, `pre(milk)`=Wash) | `machine_state`=1, `fault_code`=4, `return_wait`=0 | 확인 필요 |
| milk-S8005 | 전원 버튼 눌림, 상태 동작 중, 직전 주기에 고장 번호 2(과열), 직전 주기에 기억한 전원 버튼 안 눌림 → 온수·스팀 상태 식히는 중, 고장 번호 없음, 헹굼 단계 관계없음, 쓰지 않은 시간으로 치는 식히기 아님 (`btn_power`=1, `machine_state`=3, `pre(fault_code)`=2, `pre(power_seen)`=0) | `service_state`=5, `fault_code`=0, `rinse`=NoRinse, `idle_cool`=0 | 확인 필요 |
| milk-S8006 | 상태 동작 중, 직전 주기에 유닛에 든 원두 0.001초, 직전 주기에 헹굼 단계 켤 때 헹굼 예정, 직전 주기에 켠 뒤로 준비가 된 적 있음, 직전 주기에 쓰지 않은 시간 1799.9초 → 온수·스팀 상태 식히는 중, 고장 번호 없음, 헹굼 단계 관계없음, 쓰지 않은 시간으로 치는 식히기 맞음 (`machine_state`=3, `pre(bean_ms)`=1, `pre(rinse)`=Due, `pre(ready_seen)`=1, `pre(idle_ms)`=1799899) | `service_state`=5, `fault_code`=0, `rinse`=NoRinse, `idle_cool`=1 | 확인 필요 |
| milk-S901 | 라떼가 끝난 순간 보일러가 129.8℃, 물과 물받이 정상 → 온수 노즐로 바로 물을 흘려 식힌다 (`pre(latte_active)`=1, `CupDone`=참, `pre(off_pending)`=0, `boiler_temp_dc`=1298, `WaterLow`=거짓, `TrayBad`=거짓, `WorkStop`=거짓, `PowerPress`=거짓, `fault_code`=0) | `service_state`=5, `valve_hot_water`=1, `latte_active`=0 | 승인 · 담당자 · 2026-12-24 |
| milk-S902 | 라떼 뒤 식히는 중 보일러가 95.0℃가 됨, 눌러 둔 세척 없음 → 준비 (`pre(idle_cool)`=1, `pre(wash_wait)`=0, `btn_milk_clean`=0, `btn_steam`=0, `boiler_temp_dc`=950, `AutoOff`=거짓, `return_wait`=0, `WorkStop`=거짓, `PowerPress`=거짓, `fault_code`=0) | `machine_state`=2, `service_state`=0, `valve_hot_water`=0 | 승인 · 담당자 · 2026-12-24 |
| milk-S903 | 우유 거품 중에 전원 버튼을 누름 → 우유 거품은 그대로 나오고 라떼가 끝나면 꺼질 예정이 된다 (`pre(milk)`=Froth, `PowerPress`=참, `MilkEnd`=거짓, `FrothDone`=거짓, `BrewHold`=거짓, `WorkStop`=거짓, `fault_code`=0) | `machine_state`=3, `valve_milk`=1, `valve_steam`=1, `off_pending`=1 | 승인 · 담당자 · 2026-12-24 |
| milk-S904 | 꺼질 예정인 라떼가 129.8℃에서 끝남 → 끄기 전에 먼저 식힌다 (`pre(latte_active)`=1, `CupDone`=참, `pre(off_pending)`=1, `RinseNeeded`=참, `boiler_temp_dc`=1298, `WorkStop`=거짓) | `service_state`=5, `rinse`=OffCool | 승인 · 담당자 · 2026-12-24 |
| milk-S905 | 끄기 전에 식히던 중 95.0℃가 됨, 헹굴 수 있음 → 헹군다 (`pre(rinse)`=OffCool, `boiler_temp_dc`=950, `RinseOk`=참, `PowerPress`=거짓, `WorkStop`=거짓) | `rinse_active`=1, `machine_state`=3 | 승인 · 담당자 · 2026-12-24 |
| milk-S906 | 데우는 중 뺐던 우유통을 다시 끼운 채 130.0℃가 됨, 씻지 않은 지 20분 전 → 우유 거품을 낸다 (`pre(milk)`=MilkHeat, `milk_present`=1, `boiler_temp_dc`=1300, `MilkStale`=거짓, `BrewHold`=거짓, `WorkStop`=거짓, `PowerPress`=거짓, `fault_code`=0) | `valve_milk`=1, `valve_steam`=1, `milk_state`=2 | 승인 · 담당자 · 2026-12-24 |
| milk-S907 | 우유통을 뺀 채 130.0℃가 됨, 유닛은 원위치 → 우유 없이 라떼를 끝내고 식힌다 (`pre(milk)`=MilkHeat, `milk_present`=0, `boiler_temp_dc`=1300, `unit_at_home`=1, `pre(off_pending)`=0, `WorkStop`=거짓, `PowerPress`=거짓, `fault_code`=0) | `valve_milk`=0, `valve_steam`=0, `latte_active`=0, `service_state`=5 | 승인 · 담당자 · 2026-12-24 |
| milk-S908 | 우유 거품 5초째에 물받이를 뺌 → 우유와 스팀이 멈춘다 (`pre(milk)`=Froth, `pre(milk_ms)`=4900, `pre(valve_milk)`=1, `tray_present`=0, `MilkEnd`=거짓, `WorkStop`=거짓, `PowerPress`=거짓, `fault_code`=0) | `valve_milk`=0, `valve_steam`=0, `milk_ms`=5000, `milk`=Froth | 승인 · 담당자 · 2026-12-24 |
| milk-S909 | 우유 거품을 5초 내고 멈췄다가 물받이를 끼움 → 남은 15초를 이어서 낸다 (`pre(milk)`=Froth, `pre(milk_ms)`=5000, `pre(valve_milk)`=0, `tray_present`=1, `grounds_present`=1, `MilkEnd`=거짓, `WorkStop`=거짓, `PowerPress`=거짓, `fault_code`=0) | `valve_milk`=1, `valve_steam`=1, `milk_ms`=5000 | 승인 · 담당자 · 2026-12-24 |
| milk-S910 | 우유 거품 중 찌꺼기통이 빠진 채 3분이 됨, 보일러 129.8℃, 유닛은 원위치 → 라떼를 끝내고 식힌다 (`pre(milk)`=Froth, `pre(valve_milk)`=0, `pre(milk_halt_ms)`=179900, `grounds_present`=0, `unit_at_home`=1, `boiler_temp_dc`=1298, `pre(off_pending)`=0, `WorkStop`=거짓, `PowerPress`=거짓, `fault_code`=0) | `latte_active`=0, `service_state`=5 | 승인 · 담당자 · 2026-12-24 |
| milk-S911 | 세척 14.8초에 물통이 빠짐, 세척 표시가 켜져 있던 중 → 세척이 멈추고 표시는 켜진 채 준비가 된다 (`pre(milk)`=Wash, `pre(milk_ms)`=14700, `tank_present`=0, `pre(milk_line)`=Dirty, `pre(milk_dirty_ms)`=600000, `boiler_temp_dc`=930, `return_wait`=0, `WorkStop`=거짓, `PowerPress`=거짓, `fault_code`=0) | `pump_on`=0, `valve_milk`=0, `need_milk_clean`=1, `machine_state`=2 | 승인 · 담당자 · 2026-12-24 |
| milk-S912 | 안 씻은 지 9분 50초에 시작한 라떼가 추출 중에 취소됨, 이제 10분이 지남 → 세척 표시가 바로 켜진다 (`pre(milk)`=MilkWait, `DrinkCancel`=참, `pre(milk_line)`=Dirty, `pre(milk_dirty_ms)`=600000, `WorkStop`=거짓, `PowerPress`=거짓, `fault_code`=0) | `latte_active`=0, `need_milk_clean`=1 | 승인 · 담당자 · 2026-12-24 |
| milk-S913 | 준비에서 물 150mL일 때 1잔 아메리카노와 라떼 버튼을 함께 누름, 나머지 정상 → 라떼를 만들고 물 보충 표시를 5초 켠다 (`pre(machine_state)`=2, `AmericanoPress`=참, `LattePress`=참, `EspressoPress`=거짓, `tank_present`=1, `tank_level_ml`=150, `two_cup_sw`=0, `TrayBad`=거짓, `GroundsBad`=거짓, `milk_present`=1, `CleanDue`=거짓, `AutoOff`=거짓, `OwedRinse`=거짓, `WorkStop`=거짓, `PowerPress`=거짓, `fault_code`=0) | `latte_active`=1, `drink_type`=0, `notice_ms`=5000, `need_water`=1 | 승인 · 담당자 · 2026-12-24 |
| milk-S914 | 라떼 뒤 물통이 없어 식는 중 쓰지 않은 지 30분이 됨, 보일러 100.0℃ → 끄기 전 식히기로 바뀐다 (`pre(idle_cool)`=1, `pre(ready_seen)`=1, `pre(idle_ms)`=1799900, `boiler_temp_dc`=1000, `tank_present`=0, `RinseNeeded`=참, `btn_steam`=0, `WorkStop`=거짓, `PowerPress`=거짓, `fault_code`=0) | `rinse`=OffCool, `service_state`=5, `valve_hot_water`=0 | 승인 · 담당자 · 2026-12-24 |
| milk-S915 | 끄기 전에 물통을 기다린 지 60초가 되었는데 아직 없음 → 헹구지 않고 꺼진다 (`pre(rinse)`=OffWait, `pre(rinse_ms)`=59900, `tank_present`=0) | `machine_state`=0, `rinse_active`=0 | 승인 · 담당자 · 2026-12-24 |
| milk-S8501 | 우유통 끼워짐, 만드는 잔 수 2잔, 끝낸 우유 거품 0번, 직전 주기에 우유 밸브 열림, 직전 주기에 이번 우유 단계 시간 19.9초, 직전 주기에 우유 라인 지금 라떼에서 우유가 지나감 → 커피 단계 원위치로 복귀, 우유 단계 없음 (`milk_present`=1, `two_cup`=1, `milk_count`=0, `pre(valve_milk)`=1, `pre(milk_ms)`=19900, `pre(milk_line)`=InUse) | `phase`=Return, `milk`=NoMilk | 확인 필요 |
| milk-S8502 | 우유 라인 표시 우유 거품 나오는 중, 끝낸 우유 거품 0번, 직전 주기에 우유 단계 우유 거품 중, 직전 주기에 씻지 않고 지난 시간 1199.9초 → 커피 단계 원위치로 복귀, 우유 단계 우유 거품 중 (`milk_state`=2, `milk_count`=0, `pre(milk)`=Froth, `pre(milk_dirty_ms)`=1199901) | `phase`=Return, `milk`=Froth | 확인 필요 |
| milk-S8503 | 원위치 스위치 0, 우유통 끼워짐, 상태 동작 중, 우유 라인 표시 없음, 직전 주기에 우유 밸브 닫힘, 직전 주기에 우유 단계 우유 거품 중, 직전 주기에 우유 거품이 멈춘 시간 0.1초, 직전 주기에 씻지 않고 지난 시간 1199.9초 → 커피 단계 원위치로 복귀, 우유 단계 없음 (`unit_at_home`=0, `milk_present`=1, `machine_state`=3, `milk_state`=0, `pre(valve_milk)`=0, `pre(milk)`=Froth, `pre(milk_halt_ms)`=100, `pre(milk_dirty_ms)`=1199900) | `phase`=Return, `milk`=NoMilk | 확인 필요 |
| milk-S8504 | 우유 라인 표시 우유 거품 나오는 중, 끝낸 우유 거품 0번, 직전 주기에 우유 단계 우유 거품 중, 직전 주기에 우유 라인 안 씻은 상태, 직전 주기에 씻지 않고 지난 시간 1199.9초 → 커피 단계 원위치로 복귀, 우유 단계 우유 거품 중 (`milk_state`=2, `milk_count`=0, `pre(milk)`=Froth, `pre(milk_line)`=Dirty, `pre(milk_dirty_ms)`=1199899) | `phase`=Return, `milk`=Froth | 확인 필요 |
| milk-S8505 | 원위치 스위치 0, 우유통 빠짐, 상태 동작 중, 직전 주기에 우유 밸브 닫힘, 직전 주기에 우유 단계 우유 거품 중, 직전 주기에 우유 거품이 멈춘 시간 0.1초, 직전 주기에 우유 라인 지금 라떼에서 우유가 지나감 → 커피 단계 원위치로 복귀, 우유 단계 없음 (`unit_at_home`=0, `milk_present`=0, `machine_state`=3, `pre(valve_milk)`=0, `pre(milk)`=Froth, `pre(milk_halt_ms)`=100, `pre(milk_line)`=InUse) | `phase`=Return, `milk`=NoMilk | 확인 필요 |
| milk-S8506 | 원위치 스위치 0, 물받이 빠짐, 찌꺼기통 끼워짐, 우유통 끼워짐, 상태 동작 중, 직전 주기에 우유 밸브 닫힘, 직전 주기에 우유 단계 우유 거품 중, 직전 주기에 우유 거품이 멈춘 시간 179.9초, 직전 주기에 우유 라인 지금 라떼에서 우유가 지나감 → 커피 단계 원위치로 복귀, 우유 단계 없음 (`unit_at_home`=0, `tray_present`=0, `grounds_present`=1, `milk_present`=1, `machine_state`=3, `pre(valve_milk)`=0, `pre(milk)`=Froth, `pre(milk_halt_ms)`=179900, `pre(milk_line)`=InUse) | `phase`=Return, `milk`=NoMilk | 확인 필요 |
| milk-S8507 | 원위치 스위치 0, 물받이 끼워짐, 우유통 끼워짐, 상태 동작 중, 우유 라인 표시 없음, 직전 주기에 우유 밸브 닫힘, 직전 주기에 우유 단계 우유 거품 중, 직전 주기에 우유 라인 지금 라떼에서 우유가 지나감 → 커피 단계 원위치로 복귀, 우유 단계 없음 (`unit_at_home`=0, `tray_present`=1, `milk_present`=1, `machine_state`=3, `milk_state`=0, `pre(valve_milk)`=0, `pre(milk)`=Froth, `pre(milk_line)`=InUse) | `phase`=Return, `milk`=NoMilk | 확인 필요 |
| milk-S8508 | 끝낸 우유 거품 1번, 우유 라인 안 씻은 상태, 직전 주기에 끝낸 우유 거품 0번, 직전 주기에 씻지 않고 지난 시간 1199.9초 → 커피 단계 원위치로 복귀, 우유 단계 두 거품 사이 쉬는 중 (`milk_count`=1, `milk_line`=Dirty, `pre(milk_count)`=0, `pre(milk_dirty_ms)`=1199901) | `phase`=Return, `milk`=MilkGap | 확인 필요 |
| milk-S8509 | 보일러 129.9℃, 상태 동작 중, 온수·스팀 상태 없음, 직전 주기에 우유 라인 표시 데우는 중, 직전 주기에 이번 우유 단계 시간 299.9초, 직전 주기에 우유 라인 지금 라떼에서 우유가 지나감 → 커피 단계 원위치로 복귀, 우유 단계 없음 (`boiler_temp_dc`=1299, `machine_state`=3, `service_state`=0, `pre(milk_state)`=1, `pre(milk_ms)`=299900, `pre(milk_line)`=InUse) | `phase`=Return, `milk`=NoMilk | 확인 필요 |
| milk-S8510 | 보일러 130.0℃, 우유통 빠짐, 상태 동작 중, 온수·스팀 상태 없음, 직전 주기에 우유 라인 표시 데우는 중, 직전 주기에 우유 라인 지금 라떼에서 우유가 지나감 → 커피 단계 원위치로 복귀, 우유 단계 없음 (`boiler_temp_dc`=1300, `milk_present`=0, `machine_state`=3, `service_state`=0, `pre(milk_state)`=1, `pre(milk_line)`=InUse) | `phase`=Return, `milk`=NoMilk | 확인 필요 |
| milk-S8511 | 우유통 끼워짐, 고장 번호 2(과열), 직전 주기에 우유 단계 스팀 온도로 데우는 중, 직전 주기에 우유 라인 지금 라떼에서 우유가 지나감 → 커피 단계 없음, 우유 단계 없음 (`milk_present`=1, `fault_code`=2, `pre(milk)`=MilkHeat, `pre(milk_line)`=InUse) | `phase`=Idle, `milk`=NoMilk | 확인 필요 |
| milk-S8512 | 보일러 145.0℃, 우유통 끼워짐, 만드는 잔 수 2잔, 끝낸 우유 거품 0번, 직전 주기에 우유 단계 스팀 온도로 데우는 중, 직전 주기에 이번 우유 단계 시간 19.9초, 직전 주기에 우유 거품이 멈춘 시간 0.1초, 직전 주기에 우유 라인 지금 라떼에서 우유가 지나감, 직전 주기에 씻지 않고 지난 시간 1199.9초 → 커피 단계 원위치로 복귀, 우유 단계 우유 거품 중 (`boiler_temp_dc`=1450, `milk_present`=1, `two_cup`=1, `milk_count`=0, `pre(milk)`=MilkHeat, `pre(milk_ms)`=19900, `pre(milk_halt_ms)`=100, `pre(milk_line)`=InUse, `pre(milk_dirty_ms)`=1199900) | `phase`=Return, `milk`=Froth | 확인 필요 |
| milk-S8513 | 보일러 145.0℃, 우유통 끼워짐, 유닛 이동 멈춤 맞음, 우유 라인 표시 없음, 직전 주기에 우유 단계 스팀 온도로 데우는 중, 직전 주기에 씻지 않고 지난 시간 1199.9초 → 커피 단계 원위치로 복귀, 우유 단계 없음 (`boiler_temp_dc`=1450, `milk_present`=1, `unit_paused`=1, `milk_state`=0, `pre(milk)`=MilkHeat, `pre(milk_dirty_ms)`=1199900) | `phase`=Return, `milk`=NoMilk | 확인 필요 |
| milk-S8514 | 보일러 145.0℃, 우유통 끼워짐, 라떼 제조 표시 켜짐, 직전 주기에 우유 단계 스팀 온도로 데우는 중, 직전 주기에 우유 라인 안 씻은 상태, 직전 주기에 씻지 않고 지난 시간 1199.9초 → 커피 단계 원위치로 복귀, 우유 단계 우유 거품 중 (`boiler_temp_dc`=1450, `milk_present`=1, `latte_active`=1, `pre(milk)`=MilkHeat, `pre(milk_line)`=Dirty, `pre(milk_dirty_ms)`=1199899) | `phase`=Return, `milk`=Froth | 확인 필요 |
| milk-S8515 | 보일러 145.0℃, 유닛 이동 멈춤 맞음, 우유 라인 표시 없음, 씻지 않고 지난 시간 0.2초, 직전 주기에 우유 단계 스팀 온도로 데우는 중 → 커피 단계 원위치로 복귀, 우유 단계 없음 (`boiler_temp_dc`=1450, `unit_paused`=1, `milk_state`=0, `milk_dirty_ms`=200, `pre(milk)`=MilkHeat) | `phase`=Return, `milk`=NoMilk | 확인 필요 |
| milk-S8516 | 우유 라인 표시 데우는 중, 직전 주기에 우유 라인 표시 데우는 중, 직전 주기에 씻지 않고 지난 시간 1199.9초 → 커피 단계 원위치로 복귀, 우유 단계 스팀 온도로 데우는 중 (`milk_state`=1, `pre(milk_state)`=1, `pre(milk_dirty_ms)`=1199900) | `phase`=Return, `milk`=MilkHeat | 확인 필요 |
| milk-S8517 | 보일러 129.9℃, 히터 꺼짐, 유닛 이동 멈춤 맞음, 직전 주기에 우유 라인 표시 데우는 중, 직전 주기에 이번 우유 단계 시간 0.1초, 직전 주기에 씻지 않고 지난 시간 1199.9초 → 커피 단계 원위치로 복귀, 우유 단계 없음 (`boiler_temp_dc`=1299, `heater_on`=0, `unit_paused`=1, `pre(milk_state)`=1, `pre(milk_ms)`=100, `pre(milk_dirty_ms)`=1199900) | `phase`=Return, `milk`=NoMilk | 확인 필요 |
| milk-S8518 | 우유 라인 표시 데우는 중, 직전 주기에 우유 라인 표시 데우는 중, 직전 주기에 우유 라인 안 씻은 상태, 직전 주기에 씻지 않고 지난 시간 1199.9초 → 커피 단계 원위치로 복귀, 우유 단계 스팀 온도로 데우는 중 (`milk_state`=1, `pre(milk_state)`=1, `pre(milk_line)`=Dirty, `pre(milk_dirty_ms)`=1199899) | `phase`=Return, `milk`=MilkHeat | 확인 필요 |
| milk-S8519 | 보일러 129.9℃, 유닛 이동 멈춤 맞음, 직전 주기에 우유 라인 표시 데우는 중, 직전 주기에 이번 우유 단계 시간 299.9초, 직전 주기에 우유 라인 지금 라떼에서 우유가 지나감 → 커피 단계 원위치로 복귀, 우유 단계 없음 (`boiler_temp_dc`=1299, `unit_paused`=1, `pre(milk_state)`=1, `pre(milk_ms)`=299900, `pre(milk_line)`=InUse) | `phase`=Return, `milk`=NoMilk | 확인 필요 |
| milk-S8520 | 우유통 끼워짐, 라떼 제조 표시 꺼짐, 직전 주기에 만드는 잔 수 2잔, 직전 주기에 우유 밸브 열림, 직전 주기에 이번 우유 단계 시간 19.999초, 직전 주기에 끝낸 우유 거품 0번, 직전 주기에 우유 라인 지금 라떼에서 우유가 지나감 → 커피 단계 없음, 우유 단계 없음 (`milk_present`=1, `latte_active`=0, `pre(two_cup)`=1, `pre(valve_milk)`=1, `pre(milk_ms)`=19999, `pre(milk_count)`=0, `pre(milk_line)`=InUse) | `phase`=Idle, `milk`=NoMilk | 확인 필요 |
| milk-S8521 | 끝낸 우유 거품 1번, 직전 주기에 우유 밸브 열림, 직전 주기에 끝낸 우유 거품 0번, 직전 주기에 씻지 않고 지난 시간 1199.9초 → 커피 단계 원위치로 복귀, 우유 단계 두 거품 사이 쉬는 중 (`milk_count`=1, `pre(valve_milk)`=1, `pre(milk_count)`=0, `pre(milk_dirty_ms)`=1199900) | `phase`=Return, `milk`=MilkGap | 확인 필요 |
| milk-S8522 | 원위치 스위치 0, 우유통 끼워짐, 상태 동작 중, 온수·스팀 상태 없음, 끝낸 우유 거품 0번, 직전 주기에 만드는 잔 수 2잔, 직전 주기에 우유 밸브 열림, 직전 주기에 이번 우유 단계 시간 19.9초, 직전 주기에 끝낸 우유 거품 0번, 직전 주기에 씻지 않고 지난 시간 1199.9초 → 커피 단계 원위치로 복귀, 우유 단계 없음 (`unit_at_home`=0, `milk_present`=1, `machine_state`=3, `service_state`=0, `milk_count`=0, `pre(two_cup)`=1, `pre(valve_milk)`=1, `pre(milk_ms)`=19900, `pre(milk_count)`=0, `pre(milk_dirty_ms)`=1199900) | `phase`=Return, `milk`=NoMilk | 확인 필요 |
| milk-S8523 | 끝낸 우유 거품 1번, 직전 주기에 우유 밸브 열림, 직전 주기에 끝낸 우유 거품 0번, 직전 주기에 우유 라인 안 씻은 상태, 직전 주기에 씻지 않고 지난 시간 1199.9초 → 커피 단계 원위치로 복귀, 우유 단계 두 거품 사이 쉬는 중 (`milk_count`=1, `pre(valve_milk)`=1, `pre(milk_count)`=0, `pre(milk_line)`=Dirty, `pre(milk_dirty_ms)`=1199899) | `phase`=Return, `milk`=MilkGap | 확인 필요 |
| milk-S8524 | 우유통 빠짐, 만드는 잔 수 2잔, 직전 주기에 우유 밸브 열림, 직전 주기에 이번 우유 단계 시간 19.9초, 직전 주기에 끝낸 우유 거품 0번, 직전 주기에 우유 라인 지금 라떼에서 우유가 지나감 → 커피 단계 원위치로 복귀, 우유 단계 없음 (`milk_present`=0, `two_cup`=1, `pre(valve_milk)`=1, `pre(milk_ms)`=19900, `pre(milk_count)`=0, `pre(milk_line)`=InUse) | `phase`=Return, `milk`=NoMilk | 확인 필요 |
| milk-S8525 | 우유통 끼워짐, 유닛 이동 멈춤 맞음, 우유 라인 표시 없음, 직전 주기에 만드는 잔 수 1잔, 직전 주기에 우유 밸브 열림, 직전 주기에 우유 라인 지금 라떼에서 우유가 지나감 → 커피 단계 원위치로 복귀, 우유 단계 없음 (`milk_present`=1, `unit_paused`=1, `milk_state`=0, `pre(two_cup)`=0, `pre(valve_milk)`=1, `pre(milk_line)`=InUse) | `phase`=Return, `milk`=NoMilk | 확인 필요 |
| milk-S8526 | 보일러 93.1℃, 원위치 스위치 0, 우유통 끼워짐, 상태 동작 중, 히터 꺼짐, 직전 주기에 만드는 잔 수 1잔, 직전 주기에 우유 밸브 열림, 직전 주기에 우유 라인 지금 라떼에서 우유가 지나감 → 커피 단계 원위치로 복귀, 우유 단계 없음 (`boiler_temp_dc`=931, `unit_at_home`=0, `milk_present`=1, `machine_state`=3, `heater_on`=0, `pre(two_cup)`=0, `pre(valve_milk)`=1, `pre(milk_line)`=InUse) | `phase`=Return, `milk`=NoMilk | 확인 필요 |
| milk-S8527 | 보일러 93.1℃, 원위치 스위치 0, 우유통 끼워짐, 상태 동작 중, 히터 꺼짐, 직전 주기에 만드는 잔 수 2잔, 직전 주기에 우유 밸브 열림, 직전 주기에 우유 라인 지금 라떼에서 우유가 지나감 → 커피 단계 원위치로 복귀, 우유 단계 없음 (`boiler_temp_dc`=931, `unit_at_home`=0, `milk_present`=1, `machine_state`=3, `heater_on`=0, `pre(two_cup)`=1, `pre(valve_milk)`=1, `pre(milk_line)`=InUse) | `phase`=Return, `milk`=NoMilk | 확인 필요 |
| milk-S8528 | 원위치 스위치 0, 물받이 빠짐, 우유통 끼워짐, 상태 동작 중, 직전 주기에 우유 밸브 닫힘, 직전 주기에 우유 단계 우유 거품 중, 직전 주기에 우유 거품이 멈춘 시간 179.9초, 직전 주기에 우유 라인 지금 라떼에서 우유가 지나감 → 커피 단계 원위치로 복귀, 우유 단계 없음 (`unit_at_home`=0, `tray_present`=0, `milk_present`=1, `machine_state`=3, `pre(valve_milk)`=0, `pre(milk)`=Froth, `pre(milk_halt_ms)`=179900, `pre(milk_line)`=InUse) | `phase`=Return, `milk`=NoMilk | 확인 필요 |
| milk-S8529 | 찌꺼기통 끼워짐, 우유통 끼워짐, 쓰지 않은 시간으로 치는 식히기 맞음, 직전 주기에 우유 밸브 닫힘, 직전 주기에 우유 단계 우유 거품 중, 직전 주기에 우유 거품이 멈춘 시간 179.9초, 직전 주기에 우유 라인 지금 라떼에서 우유가 지나감 → 온수·스팀 상태 식히는 중, 고장 번호 없음 (`grounds_present`=1, `milk_present`=1, `idle_cool`=1, `pre(valve_milk)`=0, `pre(milk)`=Froth, `pre(milk_halt_ms)`=179900, `pre(milk_line)`=InUse) | `service_state`=5, `fault_code`=0 | 확인 필요 |
| milk-S8530 | 물받이 끼워짐, 우유통 끼워짐, 쓰지 않은 시간으로 치는 식히기 맞음, 직전 주기에 우유 밸브 닫힘, 직전 주기에 우유 단계 우유 거품 중, 직전 주기에 우유 라인 지금 라떼에서 우유가 지나감 → 온수·스팀 상태 식히는 중, 고장 번호 없음 (`tray_present`=1, `milk_present`=1, `idle_cool`=1, `pre(valve_milk)`=0, `pre(milk)`=Froth, `pre(milk_line)`=InUse) | `service_state`=5, `fault_code`=0 | 확인 필요 |
| milk-S8531 | 보일러 95.1℃, 쓰지 않은 시간으로 치는 식히기 맞음, 직전 주기에 이번 유닛 동작 시간 0.999초, 직전 주기에 우유 라인 표시 데우는 중, 직전 주기에 이번 우유 단계 시간 0.1초, 직전 주기에 씻지 않고 지난 시간 1199.9초 → 온수·스팀 상태 식히는 중, 고장 번호 없음 (`boiler_temp_dc`=951, `idle_cool`=1, `pre(move_ms)`=999, `pre(milk_state)`=1, `pre(milk_ms)`=100, `pre(milk_dirty_ms)`=1199900) | `service_state`=5, `fault_code`=0 | 확인 필요 |
| milk-S8532 | 전원 버튼 안 눌림, 보일러 95.1℃, 원위치 스위치 1, 물받이 빠짐, 우유 단계 우유 거품 중, 직전 주기에 꺼질 예정 아님, 직전 주기에 우유 밸브 닫힘, 직전 주기에 우유 단계 우유 거품 중, 직전 주기에 우유 거품이 멈춘 시간 179.899초, 직전 주기에 씻지 않고 지난 시간 1199.9초 → 온수·스팀 상태 없음, 고장 번호 없음 (`btn_power`=0, `boiler_temp_dc`=951, `unit_at_home`=1, `tray_present`=0, `milk`=Froth, `pre(off_pending)`=0, `pre(valve_milk)`=0, `pre(milk)`=Froth, `pre(milk_halt_ms)`=179899, `pre(milk_dirty_ms)`=1199900) | `service_state`=0, `fault_code`=0 | 확인 필요 |
| milk-S8533 | 전원 버튼 안 눌림, 보일러 95.1℃, 원위치 스위치 1, 우유 단계 스팀 온도로 데우는 중, 직전 주기에 커피 단계 원위치로 복귀, 직전 주기에 꺼질 예정 아님, 직전 주기에 우유 라인 안 씻은 상태, 직전 주기에 씻지 않고 지난 시간 1199.9초 → 온수·스팀 상태 없음, 고장 번호 없음 (`btn_power`=0, `boiler_temp_dc`=951, `unit_at_home`=1, `milk`=MilkHeat, `pre(phase)`=Return, `pre(off_pending)`=0, `pre(milk_line)`=Dirty, `pre(milk_dirty_ms)`=1199899) | `service_state`=0, `fault_code`=0 | 확인 필요 |
| milk-S8534 | 보일러 129.9℃, 쓰지 않은 시간으로 치는 식히기 맞음, 직전 주기에 이번 유닛 동작 시간 0.999초, 직전 주기에 우유 라인 표시 데우는 중, 직전 주기에 우유 라인 지금 라떼에서 우유가 지나감 → 온수·스팀 상태 식히는 중, 고장 번호 없음 (`boiler_temp_dc`=1299, `idle_cool`=1, `pre(move_ms)`=999, `pre(milk_state)`=1, `pre(milk_line)`=InUse) | `service_state`=5, `fault_code`=0 | 확인 필요 |
| milk-S8535 | 보일러 130.0℃, 쓰지 않은 시간으로 치는 식히기 맞음, 직전 주기에 이번 유닛 동작 시간 0.999초, 직전 주기에 우유 라인 표시 데우는 중, 직전 주기에 우유 라인 지금 라떼에서 우유가 지나감 → 온수·스팀 상태 식히는 중, 고장 번호 없음 (`boiler_temp_dc`=1300, `idle_cool`=1, `pre(move_ms)`=999, `pre(milk_state)`=1, `pre(milk_line)`=InUse) | `service_state`=5, `fault_code`=0 | 확인 필요 |
| milk-S8536 | 우유통 끼워짐, 쓰지 않은 시간으로 치는 식히기 맞음, 직전 주기에 이번 유닛 동작 시간 0.999초, 직전 주기에 만드는 잔 수 1잔, 직전 주기에 우유 밸브 열림, 직전 주기에 이번 우유 단계 시간 19.9초, 직전 주기에 우유 라인 지금 라떼에서 우유가 지나감 → 온수·스팀 상태 식히는 중, 고장 번호 없음 (`milk_present`=1, `idle_cool`=1, `pre(move_ms)`=999, `pre(two_cup)`=0, `pre(valve_milk)`=1, `pre(milk_ms)`=19900, `pre(milk_line)`=InUse) | `service_state`=5, `fault_code`=0 | 확인 필요 |
| milk-S8537 | 우유통 끼워짐, 쓰지 않은 시간으로 치는 식히기 맞음, 직전 주기에 이번 유닛 동작 시간 0.999초, 직전 주기에 만드는 잔 수 2잔, 직전 주기에 우유 밸브 열림, 직전 주기에 우유 라인 지금 라떼에서 우유가 지나감 → 온수·스팀 상태 식히는 중, 고장 번호 없음 (`milk_present`=1, `idle_cool`=1, `pre(move_ms)`=999, `pre(two_cup)`=1, `pre(valve_milk)`=1, `pre(milk_line)`=InUse) | `service_state`=5, `fault_code`=0 | 확인 필요 |
| milk-S8538 | 보일러 160.1℃, 물통 빠짐, 물 모자람 알림 남은 시간 0.006초, 켠 뒤로 준비가 된 적 없음, 직전 주기에 우유 단계 우유 라인 세척 중 → 상태 예열 중, 고장 번호 1(온도 센서), 취소 뒤 유닛 복귀 대기 아님 (`boiler_temp_dc`=1601, `tank_present`=0, `notice_ms`=6, `ready_seen`=0, `pre(milk)`=Wash) | `machine_state`=1, `fault_code`=1, `return_wait`=0 | 확인 필요 |
| milk-S8539 | 보일러 145.1℃, 물통 빠짐, 켠 뒤로 준비가 된 적 없음, 우유 세척 표시 켜짐, 직전 주기에 우유 단계 우유 라인 세척 중, 직전 주기에 씻지 않고 지난 시간 1199.9초 → 상태 예열 중, 고장 번호 2(과열), 취소 뒤 유닛 복귀 대기 아님, 우유 라인 안 씻은 상태, 씻지 않고 지난 시간 1200초 (`boiler_temp_dc`=1451, `tank_present`=0, `ready_seen`=0, `need_milk_clean`=1, `pre(milk)`=Wash, `pre(milk_dirty_ms)`=1199900) | `machine_state`=1, `fault_code`=2, `return_wait`=0, `milk_line`=Dirty, `milk_dirty_ms`=1200000 | 확인 필요 |
| milk-S8540 | 보일러 145.0℃, 물통 빠짐, 켠 뒤로 준비가 된 적 없음, 우유 세척 표시 켜짐, 직전 주기에 우유 단계 우유 라인 세척 중, 직전 주기에 씻지 않고 지난 시간 1199.9초 → 상태 예열 중, 고장 번호 3(급수 이상), 취소 뒤 유닛 복귀 대기 아님, 우유 라인 안 씻은 상태, 씻지 않고 지난 시간 1200초 (`boiler_temp_dc`=1450, `tank_present`=0, `ready_seen`=0, `need_milk_clean`=1, `pre(milk)`=Wash, `pre(milk_dirty_ms)`=1199901) | `machine_state`=1, `fault_code`=3, `return_wait`=0, `milk_line`=Dirty, `milk_dirty_ms`=1200000 | 확인 필요 |
| milk-S8541 | 물통 끼워짐, 만드는 잔 수 2잔, 우유 단계 없음, 직전 주기에 라떼 제조 표시 켜짐, 직전 주기에 우유 라인 안 씻은 상태, 직전 주기에 씻지 않고 지난 시간 1199.9초 → 상태 동작 중, 우유 세척 표시 꺼짐, 라떼 제조 표시 켜짐, 우유 라인 안 씻은 상태, 씻지 않고 지난 시간 1200초 (`tank_present`=1, `two_cup`=1, `milk`=NoMilk, `pre(latte_active)`=1, `pre(milk_line)`=Dirty, `pre(milk_dirty_ms)`=1199901) | `machine_state`=3, `need_milk_clean`=0, `latte_active`=1, `milk_line`=Dirty, `milk_dirty_ms`=1200000 | 확인 필요 |
| milk-S8542 | 우유 단계 두 거품 사이 쉬는 중, 직전 주기에 우유 라인 안 씻은 상태, 직전 주기에 씻지 않고 지난 시간 1199.9초 → 상태 동작 중, 우유 세척 표시 꺼짐, 라떼 제조 표시 켜짐, 우유 라인 안 씻은 상태, 씻지 않고 지난 시간 1200초 (`milk`=MilkGap, `pre(milk_line)`=Dirty, `pre(milk_dirty_ms)`=1199901) | `machine_state`=3, `need_milk_clean`=0, `latte_active`=1, `milk_line`=Dirty, `milk_dirty_ms`=1200000 | 확인 필요 |
| milk-S8543 | 전원 버튼 안 눌림, 원위치 스위치 1, 물받이 빠짐, 찌꺼기통 끼워짐, 우유통 끼워짐, 상태 동작 중, 직전 주기에 꺼질 예정 아님, 직전 주기에 우유 밸브 닫힘, 직전 주기에 우유 단계 우유 거품 중, 직전 주기에 우유 거품이 멈춘 시간 179.9초, 직전 주기에 우유 라인 지금 라떼에서 우유가 지나감 → 온수·스팀 상태 식히는 중, 고장 번호 없음, 헹굼 단계 관계없음, 쓰지 않은 시간으로 치는 식히기 맞음 (`btn_power`=0, `unit_at_home`=1, `tray_present`=0, `grounds_present`=1, `milk_present`=1, `machine_state`=3, `pre(off_pending)`=0, `pre(valve_milk)`=0, `pre(milk)`=Froth, `pre(milk_halt_ms)`=179900, `pre(milk_line)`=InUse) | `service_state`=5, `fault_code`=0, `rinse`=NoRinse, `idle_cool`=1 | 확인 필요 |
| milk-S8544 | 전원 버튼 안 눌림, 물받이 끼워짐, 우유통 끼워짐, 상태 동작 중, 커피 단계 없음, 직전 주기에 꺼질 예정 아님, 직전 주기에 우유 밸브 닫힘, 직전 주기에 우유 단계 우유 거품 중, 직전 주기에 우유 라인 지금 라떼에서 우유가 지나감 → 온수·스팀 상태 식히는 중, 고장 번호 없음, 헹굼 단계 관계없음, 쓰지 않은 시간으로 치는 식히기 맞음 (`btn_power`=0, `tray_present`=1, `milk_present`=1, `machine_state`=3, `phase`=Idle, `pre(off_pending)`=0, `pre(valve_milk)`=0, `pre(milk)`=Froth, `pre(milk_line)`=InUse) | `service_state`=5, `fault_code`=0, `rinse`=NoRinse, `idle_cool`=1 | 확인 필요 |
| milk-S8545 | 전원 버튼 안 눌림, 보일러 129.9℃, 압착 위치 스위치 0, 커피 단계 없음, 직전 주기에 이번 유닛 동작 시간 0.999초, 직전 주기에 꺼질 예정 아님, 직전 주기에 우유 라인 표시 데우는 중, 직전 주기에 이번 우유 단계 시간 0.1초, 직전 주기에 씻지 않고 지난 시간 1199.9초 → 온수·스팀 상태 식히는 중, 고장 번호 없음, 헹굼 단계 관계없음, 쓰지 않은 시간으로 치는 식히기 맞음 (`btn_power`=0, `boiler_temp_dc`=1299, `unit_at_press`=0, `phase`=Idle, `pre(move_ms)`=999, `pre(off_pending)`=0, `pre(milk_state)`=1, `pre(milk_ms)`=100, `pre(milk_dirty_ms)`=1199900) | `service_state`=5, `fault_code`=0, `rinse`=NoRinse, `idle_cool`=1 | 확인 필요 |
| milk-S8546 | 전원 버튼 안 눌림, 보일러 129.9℃, 압착 위치 스위치 0, 커피 단계 없음, 씻지 않고 지난 시간 0.2초, 직전 주기에 이번 유닛 동작 시간 0.999초, 직전 주기에 꺼질 예정 아님, 직전 주기에 우유 라인 표시 데우는 중 → 온수·스팀 상태 식히는 중, 고장 번호 없음, 헹굼 단계 관계없음, 쓰지 않은 시간으로 치는 식히기 맞음 (`btn_power`=0, `boiler_temp_dc`=1299, `unit_at_press`=0, `phase`=Idle, `milk_dirty_ms`=200, `pre(move_ms)`=999, `pre(off_pending)`=0, `pre(milk_state)`=1) | `service_state`=5, `fault_code`=0, `rinse`=NoRinse, `idle_cool`=1 | 확인 필요 |
| milk-S8547 | 전원 버튼 안 눌림, 보일러 130.0℃, 원위치 스위치 1, 압착 위치 스위치 0, 우유통 빠짐, 직전 주기에 꺼질 예정 아님, 직전 주기에 우유 라인 표시 데우는 중, 직전 주기에 우유 라인 지금 라떼에서 우유가 지나감 → 온수·스팀 상태 식히는 중, 고장 번호 없음, 헹굼 단계 관계없음, 쓰지 않은 시간으로 치는 식히기 맞음 (`btn_power`=0, `boiler_temp_dc`=1300, `unit_at_home`=1, `unit_at_press`=0, `milk_present`=0, `pre(off_pending)`=0, `pre(milk_state)`=1, `pre(milk_line)`=InUse) | `service_state`=5, `fault_code`=0, `rinse`=NoRinse, `idle_cool`=1 | 확인 필요 |
| milk-S8548 | 전원 버튼 안 눌림, 우유통 끼워짐, 상태 동작 중, 커피 단계 없음, 직전 주기에 이번 유닛 동작 시간 0.999초, 직전 주기에 꺼질 예정 아님, 직전 주기에 만드는 잔 수 1잔, 직전 주기에 우유 밸브 열림, 직전 주기에 이번 우유 단계 시간 19.9초, 직전 주기에 우유 라인 지금 라떼에서 우유가 지나감 → 온수·스팀 상태 식히는 중, 고장 번호 없음, 헹굼 단계 관계없음, 쓰지 않은 시간으로 치는 식히기 맞음 (`btn_power`=0, `milk_present`=1, `machine_state`=3, `phase`=Idle, `pre(move_ms)`=999, `pre(off_pending)`=0, `pre(two_cup)`=0, `pre(valve_milk)`=1, `pre(milk_ms)`=19900, `pre(milk_line)`=InUse) | `service_state`=5, `fault_code`=0, `rinse`=NoRinse, `idle_cool`=1 | 확인 필요 |
| milk-S8549 | 전원 버튼 안 눌림, 우유통 끼워짐, 상태 동작 중, 커피 단계 없음, 직전 주기에 이번 유닛 동작 시간 0.999초, 직전 주기에 꺼질 예정 아님, 직전 주기에 만드는 잔 수 2잔, 직전 주기에 우유 밸브 열림, 직전 주기에 우유 라인 지금 라떼에서 우유가 지나감 → 온수·스팀 상태 식히는 중, 고장 번호 없음, 헹굼 단계 관계없음, 쓰지 않은 시간으로 치는 식히기 맞음 (`btn_power`=0, `milk_present`=1, `machine_state`=3, `phase`=Idle, `pre(move_ms)`=999, `pre(off_pending)`=0, `pre(two_cup)`=1, `pre(valve_milk)`=1, `pre(milk_line)`=InUse) | `service_state`=5, `fault_code`=0, `rinse`=NoRinse, `idle_cool`=1 | 확인 필요 |
| milk-S8550 | 보일러 128.9℃, 상태 동작 중, 커피 단계 없음, 직전 주기에 이번 유닛 동작 시간 0.999초, 직전 주기에 켠 뒤로 커피를 뽑음 아님, 직전 주기에 우유 라인 표시 데우는 중, 직전 주기에 이번 우유 단계 시간 0.1초, 직전 주기에 씻지 않고 지난 시간 1199.9초 → 온수·스팀 상태 식히는 중, 고장 번호 없음, 헹굼 단계 관계없음, 쓰지 않은 시간으로 치는 식히기 맞음 (`boiler_temp_dc`=1289, `machine_state`=3, `phase`=Idle, `pre(move_ms)`=999, `pre(coffee_made)`=0, `pre(milk_state)`=1, `pre(milk_ms)`=100, `pre(milk_dirty_ms)`=1199900) | `service_state`=5, `fault_code`=0, `rinse`=NoRinse, `idle_cool`=1 | 확인 필요 |
| milk-S8551 | 보일러 129.9℃, 상태 동작 중, 커피 단계 없음, 씻지 않고 지난 시간 0.2초, 직전 주기에 이번 유닛 동작 시간 0.999초, 직전 주기에 켠 뒤로 커피를 뽑음 아님, 직전 주기에 우유 라인 표시 데우는 중 → 온수·스팀 상태 식히는 중, 고장 번호 없음, 헹굼 단계 관계없음, 쓰지 않은 시간으로 치는 식히기 맞음 (`boiler_temp_dc`=1299, `machine_state`=3, `phase`=Idle, `milk_dirty_ms`=200, `pre(move_ms)`=999, `pre(coffee_made)`=0, `pre(milk_state)`=1) | `service_state`=5, `fault_code`=0, `rinse`=NoRinse, `idle_cool`=1 | 확인 필요 |
| milk-S8552 | 전원 버튼 안 눌림, 보일러 130.0℃, 원위치 스위치 1, 압착 위치 스위치 0, 우유통 빠짐, 직전 주기에 꺼질 예정 아님, 직전 주기에 우유 라인 표시 데우는 중, 직전 주기에 우유 라인 지금 라떼에서 우유가 지나감 → 온수·스팀 상태 식히는 중, 고장 번호 없음, 헹굼 단계 관계없음, 쓰지 않은 시간으로 치는 식히기 맞음 (`btn_power`=0, `boiler_temp_dc`=1300, `unit_at_home`=1, `unit_at_press`=0, `milk_present`=0, `pre(off_pending)`=0, `pre(milk_state)`=1, `pre(milk_line)`=InUse) | `service_state`=5, `fault_code`=0, `rinse`=NoRinse, `idle_cool`=1 | 확인 필요 |
| milk-S8553 | 전원 버튼 안 눌림, 원위치 스위치 1, 우유통 끼워짐, 상태 동작 중, 직전 주기에 꺼질 예정 아님, 직전 주기에 만드는 잔 수 1잔, 직전 주기에 우유 밸브 열림, 직전 주기에 이번 우유 단계 시간 19.9초, 직전 주기에 우유 라인 지금 라떼에서 우유가 지나감 → 온수·스팀 상태 식히는 중, 고장 번호 없음, 헹굼 단계 관계없음, 쓰지 않은 시간으로 치는 식히기 맞음 (`btn_power`=0, `unit_at_home`=1, `milk_present`=1, `machine_state`=3, `pre(off_pending)`=0, `pre(two_cup)`=0, `pre(valve_milk)`=1, `pre(milk_ms)`=19900, `pre(milk_line)`=InUse) | `service_state`=5, `fault_code`=0, `rinse`=NoRinse, `idle_cool`=1 | 확인 필요 |
| milk-S8554 | 우유통 끼워짐, 상태 동작 중, 커피 단계 없음, 직전 주기에 이번 유닛 동작 시간 0.999초, 직전 주기에 만드는 잔 수 2잔, 직전 주기에 유닛에 든 원두 0.001초, 직전 주기에 우유 밸브 열림, 직전 주기에 우유 라인 지금 라떼에서 우유가 지나감 → 온수·스팀 상태 식히는 중, 고장 번호 없음, 헹굼 단계 관계없음, 쓰지 않은 시간으로 치는 식히기 맞음 (`milk_present`=1, `machine_state`=3, `phase`=Idle, `pre(move_ms)`=999, `pre(two_cup)`=1, `pre(bean_ms)`=1, `pre(valve_milk)`=1, `pre(milk_line)`=InUse) | `service_state`=5, `fault_code`=0, `rinse`=NoRinse, `idle_cool`=1 | 확인 필요 |
| milk-S8555 | 전원 버튼 안 눌림, 원위치 스위치 1, 물받이 빠짐, 우유통 끼워짐, 상태 동작 중, 직전 주기에 꺼질 예정 아님, 직전 주기에 우유 밸브 닫힘, 직전 주기에 우유 단계 우유 거품 중, 직전 주기에 우유 거품이 멈춘 시간 179.9초, 직전 주기에 우유 라인 지금 라떼에서 우유가 지나감 → 온수·스팀 상태 식히는 중, 고장 번호 없음, 헹굼 단계 관계없음, 쓰지 않은 시간으로 치는 식히기 맞음 (`btn_power`=0, `unit_at_home`=1, `tray_present`=0, `milk_present`=1, `machine_state`=3, `pre(off_pending)`=0, `pre(valve_milk)`=0, `pre(milk)`=Froth, `pre(milk_halt_ms)`=179900, `pre(milk_line)`=InUse) | `service_state`=5, `fault_code`=0, `rinse`=NoRinse, `idle_cool`=1 | 확인 필요 |

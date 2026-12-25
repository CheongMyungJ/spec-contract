<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# service 온수, 스팀, 식히기

준비 상태에서 온수는 1 → 끝, 스팀은 2(데우는 중) → 3(스팀 준비) → 4(분출 중) → 5(식히는 중) → 끝 순서로 간다. 숫자는 `service_state` 값이다. 스팀 준비로 표시한 뒤에는 온도가 내려가도 3을 유지하고 히터만 켠다. 끝나면 `machine_state`는 2(준비)가 되고, 88.0℃ 미만이면 1(예열 중)이 된다. 켠 뒤로 커피를 뽑았는데 온수나 스팀 중에 전원 버튼을 누르면 바로 멈추고, rinse의 RIN-005부터 RIN-009에 따라 필요하면 식힌 뒤 헹구고 끈다. 한 주기에 여러 조건이 겹치면 안전 정지와 고장, 전원 버튼, 그 밖의 조건 순서로 따른다. 내부 값은 동작을 설명하기 위한 것이므로, 출력이 모든 주기에 같다면 다른 방식으로 구현해도 된다.

상태: draft · 요구사항 30개 · 계약이 있는 요구사항 30개

## 요구사항

### SVC-001 온수 시작

**While** 직전 주기의 `machine_state`가 2(준비)이고 `PowerPress`와 `EspressoOrder`와 `AmericanoOrder`와 `OwedRinse`와 `WorkStop`이 모두 아닌 동안, **When** `HotWaterOrder`가 일어나면, 제어기는 스팀 버튼, 유닛 위치, 유닛 걸림과 관계없이 같은 주기에 `service_state`를 1(온수 나오는 중)로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 온수를 달라는 주문을 따른다
- **검증:** 시험: 준비에서 온수 버튼을 누른 주기에 1이 나오고 온수 밸브와 펌프가 켜진다. 유닛이 원위치에 없거나 찌꺼기통이 빠져 있거나 비우기 표시가 켜져 있어도 같다. 물이 100mL이면 나오고 99mL이면 나오지 않는다
- **출처:** REQ-10, REQ-10-A2, REQ-10-A3, REQ-10-A1, REQ-10-A6, REQ-18-A3, REQ-20-A2, REQ-24, REQ-18-A6, REQ-26-A9, REQ-26-A16, REQ-26-A15, REQ-41-A2, REQ-41-A5, REQ-41-A4, REQ-41-A7

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(machine_state) == 2 and HotWaterOrder and not EspressoOrder and not AmericanoOrder and not PowerPress and not OwedRinse and not WorkStop` | `service_state == 1` | 조건부 증명 |

### SVC-002 스팀 데우기 시작

**While** 직전 주기의 `machine_state`가 2(준비)이고 `PowerPress`와 `EspressoOrder`와 `AmericanoOrder`와 `HotWaterOrder`와 `OwedRinse`와 `WorkStop`이 모두 아닌 동안, **When** `SteamPress`가 일어나면, 제어기는 유닛 위치, 물통, 물받이, 찌꺼기통, 유닛 걸림과 관계없이 같은 주기에 `service_state`를 2(스팀 데우는 중)로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 스팀을 쓸 온도로 올리기 시작했음을 알린다
- **검증:** 시험: 준비에서 스팀 버튼을 누른 주기에 2가 나오고 히터가 켜진다. 예열 중이나 커피를 만드는 중에 누르면 아무 변화가 없다. 물통, 물받이, 찌꺼기통이 모두 빠져 있어도 시작한다
- **출처:** REQ-11, REQ-10-A2, REQ-10-A3, REQ-10-A1, REQ-18-A5, REQ-24, REQ-26-A9, REQ-26-A15, REQ-41-A2, REQ-41-A5, REQ-41-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(machine_state) == 2 and SteamPress and not EspressoOrder and not AmericanoOrder and not HotWaterOrder and not PowerPress and not OwedRinse and not WorkStop` | `service_state == 2` | 조건부 증명 |

### SVC-003 온수와 스팀 중의 기기 상태

**While** `service_state`가 1, 2, 3, 4, 5 중 하나인 동안, 제어기는 `machine_state`를 3(동작 중)으로 하고, `machine_state`가 0, 1, 2 중 하나이면 `service_state`를 0(없음)으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 준비 표시는 커피를 주문할 수 있을 때만 나온다
- **검증:** 시험: `service_state`가 1부터 5인 모든 주기에 `machine_state`가 3이다
- **출처:** REQ-10-A2, REQ-10-A5, REQ-18-A6, REQ-1-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `service_state != 0` | `machine_state == 3` | 조건부 증명 |
| C2 | `machine_state != 3` | `service_state == 0` | 조건부 증명 |

### SVC-004 커피를 만들거나 헹구는 동안 온수와 스팀 없음

**While** 직전 주기의 `machine_state`가 3(동작 중)이고 `service_state`가 0(없음)이어서 커피를 만들거나 헹구거나 끄기 전 헹굼을 기다리던 동안, 제어기는 `btn_hot_water`와 `btn_steam`의 값과 관계없이 `service_state`를 0(없음)으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 만드는 중에 누른 버튼이 커피를 끊거나 다음 동작으로 이어지지 않게 한다
- **검증:** 시험: 커피의 각 단계, 아메리카노 온수, 헹굼, 끄기 전 기다림 중에 온수와 스팀 버튼을 눌러도 모든 출력이 누르지 않았을 때와 같다
- **출처:** REQ-10-A3, REQ-26-A3, REQ-26-A9, REQ-26-A15, REQ-31-A2, REQ-31-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(machine_state) == 3 and pre(service_state) == 0` | `service_state == 0` | 조건부 증명 |

### SVC-005 온수 계속

**While** 직전 주기의 `service_state`가 1(온수 나오는 중)이고 `PowerPress`와 `WorkStop`과 `HotWaterDone`이 모두 아닌 동안, 제어기는 `btn_espresso`, `btn_americano`, `btn_steam`의 값과 관계없이 `service_state`를 1로 유지해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 200mL가 나올 때까지 이어 간다
- **검증:** 시험: 더한 양이 199.9mL이면 1이 유지되고, 그동안 에스프레소와 스팀 버튼을 눌러도 변화가 없다. 물이 99mL가 되거나 물받이가 가득 차거나 찌꺼기통이 빠져도 1이 유지된다
- **출처:** REQ-10, REQ-10-A3, REQ-18-A1, REQ-24, REQ-18-A7, REQ-18-A6, REQ-26-A9

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(service_state) == 1 and not PowerPress and not WorkStop and not HotWaterDone` | `service_state == 1` | 조건부 증명 |

### SVC-006 끝나고 준비로

**While** `PowerPress`와 `WorkStop`이 모두 아니고 `return_wait`이 0이며 `boiler_temp_dc`가 880(88.0℃) 이상인 동안, **When** `ServiceDone`이 되면, 제어기는 같은 주기에 `machine_state`를 2(준비)로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 다시 커피를 주문할 수 있음을 알린다
- **검증:** 시험: 온수가 200.0mL가 된 주기, 온수 버튼을 다시 누른 주기, 식히는 중 95.0℃가 된 주기, 데우는 중 95.0℃에서 취소한 주기, 온수 중에 물통이나 물받이가 빠진 주기에 2가 나온다. 다시 끼워도 온수가 이어지지 않는다. 온수 유량이 0이면 펌프가 연속 30주기 돌고 31번째 주기에 급수 이상이 된다(FLT-003). 물이 조금씩만 나오면 연속 1200주기 돌고 다음 주기에 2가 나온다
- **출처:** REQ-10, REQ-10-A4, REQ-16, REQ-16-A3, REQ-15, REQ-14, REQ-13-A1, REQ-16-A1, REQ-16-A2, REQ-13-A2, REQ-10-A6, REQ-18-A2, REQ-20-A1, REQ-18-A6, REQ-30-A3, REQ-37-A1, REQ-41-A1, REQ-40-A4, REQ-41-A7

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `ServiceDone and not PowerPress and not WorkStop and return_wait == 0 and boiler_temp_dc >= 880` | `machine_state == 2` | 조건부 증명 |

### SVC-007 끝났는데 식었거나 유닛을 기다리면 예열 중으로

**While** `PowerPress`와 `WorkStop`이 모두 아니고, `boiler_temp_dc`가 880(88.0℃) 미만이거나 `return_wait`이 1인 동안, **When** `ServiceDone`이 되면, 제어기는 같은 주기에 `machine_state`를 1(예열 중)로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 식은 보일러를 준비로 알리지 않는다
- **검증:** 시험: 온수가 끝난 주기에 87.9℃이면 1이 나온다
- **출처:** REQ-10, REQ-16-A3, REQ-10-A4, REQ-14, REQ-15, REQ-13-A1, REQ-16-A1, REQ-13-A2, REQ-18-A2, REQ-18-A6, REQ-41-A1, REQ-41-A7, REQ-41-A8

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `ServiceDone and not PowerPress and not WorkStop and (boiler_temp_dc < 880 or return_wait == 1)` | `machine_state == 1` | 조건부 증명 |

### SVC-008 온수와 스팀 중에 끄기

**While** 직전 주기의 `service_state`가 0이 아니고 직전 주기의 `rinse`가 OffCool이 아니며 `RinseNeeded`가 아닌 동안, **When** `PowerPress`가 일어나면, 제어기는 다른 버튼과 관계없이 같은 주기에 `machine_state`를 0(꺼짐)으로 해야 한다

- **분류:** 안전 · 필수 · EARS 복합
- **근거:** 끝까지 기다리지 않고 바로 멈춘다
- **검증:** 시험: 켠 뒤로 커피를 뽑지 않았을 때 온수, 데우기, 스팀 준비, 분출, 식히기 각각에서 전원 버튼을 누른 주기에 0이 나오고 펌프, 히터, 모든 밸브가 꺼진다
- **출처:** REQ-10-A5, REQ-9-A2, REQ-31-A1, REQ-31-A3, REQ-32, REQ-30-A6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(service_state) != 0 and pre(rinse) != 'OffCool' and PowerPress and not RinseNeeded` | `machine_state == 0` | 조건부 증명 |

### SVC-009 스팀 데우기 계속

**While** 직전 주기의 `service_state`가 2(스팀 데우는 중)이고 `PowerPress`와 `WorkStop`과 `SteamEnd`가 모두 아닌 동안, **When** `boiler_temp_dc`가 1300(130.0℃) 미만이면, 제어기는 `btn_espresso`, `btn_americano`, `btn_hot_water`의 값과 관계없이 `service_state`를 2로 유지해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 다 데워지기 전에 준비로 알리지 않는다
- **검증:** 시험: 129.9℃에서 2가 유지된다
- **출처:** REQ-11, REQ-10-A3, REQ-16-A1, REQ-18-A7, REQ-26-A9

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(service_state) == 2 and not PowerPress and not WorkStop and not SteamEnd and boiler_temp_dc < 1300` | `service_state == 2` | 조건부 증명 |

### SVC-010 스팀 준비 표시

**While** 직전 주기의 `service_state`가 2(스팀 데우는 중)이고 `PowerPress`와 `WorkStop`과 `SteamEnd`가 모두 아닌 동안, **When** `boiler_temp_dc`가 1300(130.0℃) 이상이면, 제어기는 같은 주기에 `service_state`를 3(스팀 준비)으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 스팀을 쓸 수 있음을 알린다
- **검증:** 시험: 130.0℃가 된 주기에 3이 나온다. 같은 주기에 스팀 버튼을 누르면 취소로 보고 5가 나온다
- **출처:** REQ-12, REQ-11, REQ-16-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(service_state) == 2 and not PowerPress and not WorkStop and not SteamEnd and boiler_temp_dc >= 1300` | `service_state == 3` | 조건부 증명 |

### SVC-011 스팀이 끝나면 식히기

**While** `PowerPress`와 `WorkStop`이 모두 아니고 `boiler_temp_dc`가 950(95.0℃)을 넘는 동안, **When** `SteamEnd`가 되면, 제어기는 같은 주기에 `service_state`를 5(식히는 중)로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 뜨거운 보일러로 커피를 만들지 않게 한다
- **검증:** 시험: 분출 중 버튼을 누른 주기, 분출한 지 120초, 스팀 준비가 된 지 180초, 95.0℃를 넘은 채 데우기를 시작한 지 300초, 데우는 중 95.1℃에서 취소한 주기에 5가 나온다
- **출처:** REQ-14, REQ-15, REQ-16, REQ-14-A1, REQ-16-A3, REQ-13-A1, REQ-16-A1, REQ-16-A4, REQ-13-A2, REQ-12-A3, REQ-18-A6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SteamEnd and not PowerPress and not WorkStop and boiler_temp_dc > 950` | `service_state == 5` | 조건부 증명 |

### SVC-012 스팀 분출 시작

**While** 직전 주기의 `service_state`가 3(스팀 준비)이고 `PowerPress`와 `WorkStop`이 모두 아닌 동안, **When** `SteamPress`가 일어나면, 제어기는 보일러 온도와 관계없이 같은 주기에 `service_state`를 4(스팀 분출 중)로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 사람이 누른 때만 스팀을 내보낸다
- **검증:** 시험: 스팀 준비에서 버튼을 누른 주기에 4가 나오고 스팀 밸브가 열린다. 124.9℃로 식은 주기나 180초가 되는 주기에 눌러도 같다
- **출처:** REQ-13, REQ-16-A1, REQ-13-A2, REQ-12-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(service_state) == 3 and SteamPress and not PowerPress and not WorkStop` | `service_state == 4` | 조건부 증명 |

### SVC-014 스팀 준비 유지

**While** 직전 주기의 `service_state`가 3(스팀 준비)이고 `PowerPress`와 `WorkStop`과 `SteamPress`와 `SteamEnd`가 모두 아닌 동안, 제어기는 보일러 온도, `btn_espresso`, `btn_americano`, `btn_hot_water`의 값과 관계없이 `service_state`를 3으로 유지해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 버튼을 누를 때까지 기다린다
- **검증:** 시험: 스팀 준비가 된 주기부터 연속 1800주기 동안 3이 나오고 다음 주기에 5가 나온다. 그동안 124.9℃로 식어도 3이 유지되고 히터가 켜지며, 스팀 버튼을 누르면 스팀이 나온다
- **출처:** REQ-12, REQ-13-A1, REQ-10-A3, REQ-12-A2, REQ-12-A3, REQ-16-A1, REQ-18-A7, REQ-26-A9, REQ-12-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(service_state) == 3 and not PowerPress and not WorkStop and not SteamPress and not SteamEnd` | `service_state == 3` | 조건부 증명 |

### SVC-015 스팀 분출 계속

**While** 직전 주기의 `service_state`가 4(스팀 분출 중)이고 `PowerPress`와 `WorkStop`과 `SteamEnd`가 모두 아닌 동안, 제어기는 보일러 온도, `btn_espresso`, `btn_americano`, `btn_hot_water`의 값과 관계없이 `service_state`를 4로 유지해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 다시 누를 때까지 스팀을 쓴다
- **검증:** 시험: 분출 중 124.0℃로 내려가도 스팀이 나온다. 연속 1200주기 나오고 다음 주기에 멈춘다
- **출처:** REQ-13, REQ-12-A1, REQ-13-A1, REQ-10-A3, REQ-13-A2, REQ-18-A7, REQ-26-A9

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(service_state) == 4 and not PowerPress and not WorkStop and not SteamEnd` | `service_state == 4` | 조건부 증명 |

### SVC-016 식히는 중에 다시 스팀 데우기

**While** 직전 주기의 `service_state`가 5(식히는 중)이고 `PowerPress`와 `WorkStop`이 모두 아닌 동안, **When** `SteamAgain`이면, 제어기는 보일러 온도와 관계없이 같은 주기에 `service_state`를 2(스팀 데우는 중)로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 스팀을 이어서 쓰려는 사람이 다 식기를 기다리지 않게 한다
- **검증:** 시험: 물을 흘려 식히는 중에 스팀 버튼을 누른 주기에 2가 나오고 온수 밸브와 펌프가 꺼지고 히터가 켜진다. 물통이 빠져 물을 흘리지 않는 중에 눌러도 2가 나온다.
- **출처:** REQ-10-A3, REQ-11-A2, REQ-13-A2, REQ-18-A5, REQ-18-A6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(service_state) == 5 and SteamAgain and not PowerPress and not WorkStop` | `service_state == 2` | 조건부 증명 |

### SVC-017 식히기 계속

**While** 직전 주기의 `service_state`가 5(식히는 중)이고 `PowerPress`와 `WorkStop`과 `SteamAgain`이 모두 아닌 동안, **When** `boiler_temp_dc`가 950(95.0℃)을 넘으면, 제어기는 `btn_espresso`, `btn_americano`, `btn_hot_water`의 값과 관계없이 `service_state`를 5로 유지해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 너무 뜨거운 물로 커피를 태우지 않는다
- **검증:** 시험: 95.1℃에서 5가 유지되고 에스프레소와 온수 버튼을 눌러도 변화가 없다.
- **출처:** REQ-16, REQ-16-A3, REQ-10-A3, REQ-16-A1, REQ-16-A2, REQ-11-A2, REQ-16-A5, REQ-13-A2, REQ-18-A4, REQ-18-A6, REQ-18-A7, REQ-26-A9

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(service_state) == 5 and not PowerPress and not WorkStop and not SteamAgain and boiler_temp_dc > 950` | `service_state == 5` | 조건부 증명 |

### SVC-018 뜨거운 채로 켜면 식히기

**While** 직전 주기의 `machine_state`가 0(꺼짐)이고 `boiler_temp_dc`가 950(95.0℃)을 넘으며 `WorkStop`이 아닌 동안, **When** `PowerPress`가 일어나면, 제어기는 같은 주기에 `service_state`를 5(식히는 중)로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 스팀을 쓴 뒤 껐다 켜도 식힌 다음에 커피를 만든다
- **검증:** 시험: 꺼짐에서 95.1℃와 130.0℃로 전원 버튼을 누른 주기에 `machine_state`는 3, `service_state`는 5가 나온다
- **출처:** REQ-16-A2, REQ-16, REQ-16-A1, REQ-16-A4, REQ-13-A2, REQ-9-A2, REQ-5-A5, REQ-30-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(machine_state) == 0 and PowerPress and boiler_temp_dc > 950 and not WorkStop` | `service_state == 5` | 조건부 증명 |

### SVC-019 스팀을 데우는 동안 히터 켬

**While** `service_state`가 2(스팀 데우는 중)인 동안, **When** `boiler_temp_dc`가 1300(130.0℃) 미만이면, 제어기는 `heater_on`을 1로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 130.0℃까지 쉬지 않고 올린다
- **검증:** 시험: 데우는 중 93.0℃부터 129.9℃까지 히터가 켜져 있다
- **출처:** REQ-11, REQ-12-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `service_state == 2 and boiler_temp_dc < 1300` | `heater_on == 1` | 조건부 증명 |

### SVC-020 스팀 온도에서 히터 끔

**While** `service_state`가 2, 3, 4 중 하나인 동안, **When** `boiler_temp_dc`가 1300(130.0℃) 이상이면, 제어기는 `heater_on`을 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 스팀 온도를 넘겨 데우지 않는다
- **검증:** 시험: 데우는 중, 스팀 준비, 분출 중 모두 130.0℃에서 히터가 꺼진다
- **출처:** REQ-11, REQ-12-A1, REQ-12-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `service_state in {2, 3, 4} and boiler_temp_dc >= 1300` | `heater_on == 0` | 조건부 증명 |

### SVC-021 스팀 온도 유지

**While** `service_state`가 3 또는 4인 동안, **When** `boiler_temp_dc`가 1290(129.0℃) 미만이면, 제어기는 `heater_on`을 1로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 스팀이 약해지지 않게 한다
- **검증:** 시험: 스팀 준비와 분출 중 128.9℃에서 히터가 켜진다
- **출처:** REQ-12-A1, REQ-13-A2, REQ-12-A2, REQ-12-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `service_state in {3, 4} and boiler_temp_dc < 1290` | `heater_on == 1` | 조건부 증명 |

### SVC-022 스팀 히터 직전 상태 유지

**While** `service_state`가 3 또는 4인 동안, **When** `boiler_temp_dc`가 1290(129.0℃) 이상 1300(130.0℃) 미만이면, 제어기는 `heater_on`을 직전 주기의 값으로 유지해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 히터가 자주 켜지고 꺼지지 않게 한다
- **검증:** 시험: 129.0℃와 129.9℃에서 켜져 있던 히터는 켜진 채, 꺼져 있던 히터는 꺼진 채 남는다
- **출처:** REQ-12-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `service_state in {3, 4} and boiler_temp_dc >= 1290 and boiler_temp_dc < 1300` | `heater_on == pre(heater_on)` | 조건부 증명 |

### SVC-023 식히는 동안 히터 끔

**While** `service_state`가 5(식히는 중)인 동안, 제어기는 `heater_on`을 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 식히는 중에 데우지 않는다
- **검증:** 시험: 식히는 모든 주기에 히터 출력이 0이다
- **출처:** REQ-16-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `service_state == 5` | `heater_on == 0` | 조건부 증명 |

### SVC-024 물을 흘려 식히기

**While** `service_state`가 5(식히는 중)이고 `WaterLow`와 `TrayBad`가 모두 아닌 동안, 제어기는 `flush_on`을 1로 하고, 그 밖의 경우에는 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 찬물을 흘리면 빨리 식는다. 물을 쓸 수 없거나 물받이가 넘칠 수 있으면 펌프를 멈추고 저절로 식기를 기다린다
- **검증:** 시험: 식히기를 시작한 주기부터 온수 밸브와 펌프가 켜진다. 유량이 0이면 연속 30주기 켜지고 31번째 주기에 급수 이상으로 꺼지며, 물이 나오면 300초를 넘겨도 95.0℃ 이하가 될 때까지 계속 켜져 있다. 물통이 빠져 물이 멈춘 동안에도 95.0℃ 이하가 될 때까지 `service_state`는 5이다. 흘리는 중에 물이 99mL가 되거나 물통이나 물받이가 빠지거나 물받이가 가득 차면 그 주기에 멈추고, 원인이 없어진 주기에 다시 흘린다
- **출처:** REQ-16-A3, REQ-16-A4, REQ-16-A5, REQ-18, REQ-18-A4, REQ-13-A2, REQ-18-A6, REQ-37-A1, REQ-41-A7, REQ-40-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `service_state == 5 and not WaterLow and not TrayBad` | `flush_on == 1` | 조건부 증명 |
| C2 | `not (service_state == 5 and not WaterLow and not TrayBad)` | `flush_on == 0` | 조건부 증명 |

### SVC-025 물이 흐르지 않는 시간 재기

**While** `flow_dml`이 0이고 `pump_on`과 직전 주기의 `pump_on`이 모두 1인 동안, 제어기는 `dry_ms`를 직전 값에 100 ms를 더한 값(3000 ms를 넘으면 3000 ms)으로 하고, 그 밖의 경우에는 0 ms로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 펌프를 돌리는데 물이 전혀 흐르지 않는 것을 가려낸다
- **검증:** 분석: 유량이 한 주기라도 0보다 크거나 펌프가 한 주기라도 멈추면 처음부터 다시 잰다
- **출처:** REQ-37, REQ-37-A1, REQ-35-A2, REQ-16-A3, REQ-13-A1, REQ-16-A5, REQ-26-A8, REQ-30-A5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pump_on == 1 and pre(pump_on) == 1 and flow_dml == 0` | `dry_ms == min(pre(dry_ms) + ms(100), ms(3000))` | 조건부 증명 |
| C2 | `not (pump_on == 1 and pre(pump_on) == 1 and flow_dml == 0)` | `dry_ms == ms(0)` | 조건부 증명 |

### SVC-026 온수 밸브

**While** `service_state`가 1(온수 나오는 중)이거나, `flush_on`이 1이거나, `pour`가 Pour인데 `BrewHold`가 아닌 동안, 제어기는 `valve_hot_water`를 1로 하고, 그 밖의 경우에는 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 온수를 내보내거나 아메리카노에 온수를 더하거나 물을 흘려 식힐 때만 노즐을 연다
- **검증:** 시험: 온수가 나오는 모든 주기, 아메리카노 온수를 내보내는 모든 주기, 식히려고 물을 흘리는 모든 주기에 1, 나머지 주기에 0이다. 아메리카노 온수 중에 물받이나 찌꺼기통이 빠진 주기에 닫히고 끼운 주기에 다시 열린다
- **출처:** REQ-10, REQ-10-A1, REQ-10-A4, REQ-10-A5, REQ-16-A3, REQ-16-A1, REQ-18-A6, REQ-26, REQ-26-A1, REQ-26-A5, REQ-1-A3, REQ-7-A1, REQ-16-A5, REQ-26-A2, REQ-26-A16, REQ-41-A7

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `service_state == 1 or flush_on == 1 or (pour == 'Pour' and not BrewHold)` | `valve_hot_water == 1` | 조건부 증명 |
| C2 | `not (service_state == 1 or flush_on == 1 or (pour == 'Pour' and not BrewHold))` | `valve_hot_water == 0` | 조건부 증명 |

### SVC-027 스팀 밸브

**While** `service_state`가 4(스팀 분출 중)인 동안, 제어기는 `valve_steam`을 1로 하고, 그 밖의 경우에는 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 분출 중에만 스팀을 내보낸다
- **검증:** 시험: 분출 중인 모든 주기에 1, 나머지 주기에 0이다
- **출처:** REQ-13, REQ-14, REQ-10-A5, REQ-16-A1, REQ-1-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `service_state == 4` | `valve_steam == 1` | 조건부 증명 |
| C2 | `not (service_state == 4)` | `valve_steam == 0` | 조건부 증명 |

### SVC-028 내보낸 온수의 양 재기

**While** `service_state`와 직전 주기의 `service_state`가 모두 1인 동안, 제어기는 `hot_water_dml`을 직전 값에 이번 주기의 `flow_dml`을 더한 값(2020을 넘으면 2020)으로 하고, 그 밖의 경우에는 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** `flow_dml`은 직전 100ms의 양이므로 펌프를 켠 첫 주기의 값은 이번 온수의 물이 아니다
- **검증:** 시험: 펌프를 켠 첫 주기의 유량은 더하지 않고 다음 주기부터 더한다
- **출처:** REQ-10, REQ-16-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `service_state == 1 and pre(service_state) == 1` | `hot_water_dml == min(pre(hot_water_dml) + flow_dml, 2020)` | 조건부 증명 |
| C2 | `not (service_state == 1 and pre(service_state) == 1)` | `hot_water_dml == 0` | 조건부 증명 |

### SVC-029 온수와 스팀 시간 재기

**While** `service_state`가 직전 주기와 다른 동안, 제어기는 `service_ms`를 0 ms로 하고, `service_state`가 직전 주기와 같으면 직전 값에 100 ms를 더한 값(300000 ms를 넘으면 300000 ms)으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 온수, 데우기, 스팀 준비, 분출의 시간 한도를 잰다. 식히기에는 시간 한도가 없다
- **검증:** 분석: 180초는 출력 1800주기, 120초는 1200주기가 된다
- **출처:** REQ-13-A1, REQ-12-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `changed(service_state)` | `service_ms == ms(0)` | 조건부 증명 |
| C2 | `not (changed(service_state))` | `service_ms == min(pre(service_ms) + ms(100), ms(300000))` | 조건부 증명 |

### SVC-030 온수 버튼 직전 값 기억

제어기는 매 주기 `hot_water_seen`을 이번 주기의 `btn_hot_water` 값으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 누르고 있는 동안 온수가 되풀이해 시작되거나 멈추지 않게 누르는 순간만 가려낸다
- **검증:** 시험: 온수 버튼을 3초 누르고 있어도 한 번만 인정한다. 예열 중부터 누르고 있으면 준비가 되어도 시작하지 않는다
- **출처:** REQ-10-A3, REQ-13-A2, REQ-20-A2, REQ-1-A5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `hot_water_seen == btn_hot_water` | 증명됨 |

### SVC-031 스팀 버튼 직전 값 기억

제어기는 매 주기 `steam_seen`을 이번 주기의 `btn_steam` 값으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 데우기 시작부터 누르고 있던 버튼이 취소나 분출로 이어지지 않게 한다
- **검증:** 시험: 스팀 버튼을 계속 누르고 있으면 스팀 준비까지 가도 분출하지 않고, 뗐다가 다시 누르면 분출한다
- **출처:** REQ-10-A3, REQ-13, REQ-1-A5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `steam_seen == btn_steam` | 증명됨 |

## 증명된 성질

| ID | 성질 | 식 | 판정 |
|---|---|---|---|
| SVC-P1 | 스팀을 데우거나 쓰거나 식히다가, 또는 꺼져 있다가, 또는 고장 번호 1, 2, 3으로 멈춰 있다가 준비로 바뀌는 주기에 보일러는 95.0℃ 이하이다 | `implies(machine_state == 2 and (pre(service_state) in {2, 3, 4, 5} or pre(machine_state) == 0 or pre(fault_code) in {1, 2, 3}), boiler_temp_dc <= 950)` | 증명됨 (2단계 귀납) |
| SVC-P2 | 닫혀 있던 스팀 밸브는 스팀 준비로 표시된 때 스팀 버튼을 새로 눌러야만 열린다 | `implies(valve_steam == 1 and pre(valve_steam) == 0, pre(service_state) == 3 and SteamPress)` | 증명됨 (2단계 귀납) |
| SVC-P3 | 닫혀 있던 온수 밸브는 준비 상태에서 온수 버튼을 새로 눌렀거나, 식히기를 시작했거나, 식히는 중에 직전 주기의 물 부족이나 물받이 문제가 없어졌거나, 아메리카노를 추출한 뒤 압력 빼기가 끝났거나, 아메리카노를 만드는 중에 빠졌던 물받이나 찌꺼기통을 끼운 주기에만 열린다. 이를 위해 내부 값은 늘 `StateOk`를 지킨다 | `implies(valve_hot_water == 1 and pre(valve_hot_water) == 0, (pre(machine_state) == 2 and HotWaterPress) or (service_state == 5 and pre(service_state) != 5) or (service_state == 5 and (pre(tank_present) == 0 or pre(tank_level_ml) < 100 or pre(tray_present) == 0 or pre(tray_full) == 1) and not WaterLow and not TrayBad) or (drink_type == 2 and pre(phase) == 'Rest' and phase == 'Return') or (drink_type == 2 and (pre(tray_present) == 0 or pre(grounds_present) == 0) and not BrewHold)) and StateOk` | 증명됨 (2단계 귀납) |
| SVC-P4 | 스팀과 온수는 한 번에 120초를 넘겨 나오지 않는다 | `implies(valve_steam == 1 or service_state == 1, service_ms < ms(120000))` | 증명됨 (1단계 귀납) |
| SVC-P5 | 스팀 준비 표시는 보일러가 130.0℃ 이상이 된 주기에 시작하고, 표시된 동안 보일러가 125.0℃ 미만이면 히터가 켜져 있다 | `implies(service_state == 3 and pre(service_state) != 3, boiler_temp_dc >= 1300) and implies(service_state == 3 and boiler_temp_dc < 1250, heater_on == 1)` | 증명됨 (1단계 귀납) |
| SVC-P6 | 이번 온수에서 이미 200.0mL를 내보냈으면 온수가 나오는 중이 아니다 | `implies(service_state == 1, hot_water_dml < 2000)` | 증명됨 (1단계 귀납) |
| SVC-P7 | 보일러가 130.0℃ 이상이면 히터가 꺼져 있고, 145.0℃를 넘으면 온수, 스팀, 식히기가 모두 멈춘다 | `implies(boiler_temp_dc >= 1300, heater_on == 0) and implies(boiler_temp_dc > 1450, service_state == 0)` | 증명됨 (1단계 귀납) |
| SVC-P8 | 스팀을 데우는 시간은 한 번에 300초, 스팀 준비로 기다리는 시간은 한 번에 180초를 넘지 않는다 | `implies(service_state == 2, service_ms < ms(300000)) and implies(service_state == 3, service_ms < ms(180000))` | 증명됨 (1단계 귀납) |
| SVC-P9 | 펌프가 도는 동안 추출 밸브와 온수 밸브 가운데 정확히 하나가 열려 있고, 펌프가 멈추면 둘 다 닫혀 있다. 이를 위해 내부 값은 늘 `StateOk`를 지킨다 | `(valve_brew + valve_hot_water == pump_on) and StateOk` | 증명됨 (2단계 귀납) |
| SVC-P10 | 온수나 아메리카노를 만드는 중이 아닌데 온수 밸브가 열려 있으면 보일러는 95.0℃를 넘고 히터는 꺼져 있다. 이를 위해 내부 값은 늘 `StateOk`를 지킨다 | `implies(valve_hot_water == 1 and service_state != 1 and drink_type != 2, boiler_temp_dc > 950 and heater_on == 0) and StateOk` | 증명됨 (2단계 귀납) |

## 확인한 상황

솔버가 조건마다 경계의 안팎을 골라 사람에게 보여 준 예입니다. 빌드할 때마다 계약이 지금도 같은 결과를 내는지 다시 증명합니다.

| ID | 상황 | 결과 | 사람 확인 |
|---|---|---|---|
| service-S2 | 온수 버튼 눌림, 상태 동작 중, 온수 밸브 닫힘, 직전 주기에 상태 준비, 직전 주기에 기억하는 온수 버튼 값 안 눌림 (물통, 물받이, 찌꺼기통 정상) → 온수/스팀 상태 없음 (`btn_hot_water`=1, `machine_state`=3, `valve_hot_water`=0, `pre(machine_state)`=2, `pre(hot_water_seen)`=0, `tank_present`=1, `tank_level_ml`=1000, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `pre(grounds_count)`=0, `pre(grounds_out_ms)`=0) | `service_state`=0 | 확인 필요 |
| service-S3 | 에스프레소 버튼 안 눌림, 보일러 93.0℃, 압착 위치 스위치 0, 온수 버튼 눌림, 온수 밸브 닫힘, 직전 주기에 상태 준비, 직전 주기에 모터 구동 시간 0.1초, 직전 주기에 기억하는 온수 버튼 값 안 눌림 (물통, 물받이, 찌꺼기통 정상) → 온수/스팀 상태 없음 (`btn_espresso`=0, `boiler_temp_dc`=930, `unit_at_press`=0, `btn_hot_water`=1, `valve_hot_water`=0, `pre(machine_state)`=2, `pre(move_ms)`=100, `pre(hot_water_seen)`=0, `tank_present`=1, `tank_level_ml`=1000, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `pre(grounds_count)`=0, `pre(grounds_out_ms)`=0) | `service_state`=0 | 확인 필요 |
| service-S4 | 전원 버튼 안 눌림, 에스프레소 버튼 안 눌림, 보일러 0.0℃, 압착 위치 스위치 0, 온수 버튼 눌림, 직전 주기에 상태 준비, 직전 주기에 모터 구동 시간 0.1초, 직전 주기에 기억하는 온수 버튼 값 안 눌림 → 온수/스팀 상태 없음 (`btn_power`=0, `btn_espresso`=0, `boiler_temp_dc`=0, `unit_at_press`=0, `btn_hot_water`=1, `pre(machine_state)`=2, `pre(move_ms)`=100, `pre(hot_water_seen)`=0) | `service_state`=0 | 확인 필요 |
| service-S7 | 전원 버튼 안 눌림, 에스프레소 버튼 안 눌림, 보일러 109.9℃, 원위치 스위치 1, 온수 버튼 눌림, 온수 밸브 닫힘, 직전 주기에 상태 준비, 직전 주기에 기억하는 온수 버튼 값 안 눌림 (물통, 물받이, 찌꺼기통 정상) → 온수/스팀 상태 없음 (`btn_power`=0, `btn_espresso`=0, `boiler_temp_dc`=1099, `unit_at_home`=1, `btn_hot_water`=1, `valve_hot_water`=0, `pre(machine_state)`=2, `pre(hot_water_seen)`=0, `tank_present`=1, `tank_level_ml`=1000, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `pre(grounds_count)`=0, `pre(grounds_out_ms)`=0) | `service_state`=0 | 확인 필요 |
| service-S9 | 에스프레소 버튼 눌림, 온수 버튼 안 눌림, 스팀 버튼 눌림, 상태 동작 중, 직전 주기에 상태 준비, 직전 주기에 기억하는 에스프레소 버튼 값 안 눌림, 직전 주기에 기억하는 스팀 버튼 값 안 눌림 (물통, 물받이, 찌꺼기통 정상), 직전 주기에 고장 번호 없음, 직전 주기에 반대쪽으로 뺀 횟수 0번 → 온수/스팀 상태 없음 (`btn_espresso`=1, `btn_hot_water`=0, `btn_steam`=1, `machine_state`=3, `pre(machine_state)`=2, `pre(espresso_seen)`=0, `pre(steam_seen)`=0, `tank_present`=1, `tank_level_ml`=1000, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `pre(grounds_count)`=0, `pre(grounds_out_ms)`=0, `pre(fault_code)`=0, `pre(unit_tries)`=0) | `service_state`=0 | 확인 필요 |
| service-S10 | 에스프레소 버튼 안 눌림, 보일러 91.9℃, 압착 위치 스위치 0, 온수 버튼 안 눌림, 스팀 버튼 눌림, 히터 꺼짐, 직전 주기에 상태 준비, 직전 주기에 모터 구동 시간 0.1초, 직전 주기에 기억하는 스팀 버튼 값 안 눌림 → 온수/스팀 상태 없음 (`btn_espresso`=0, `boiler_temp_dc`=919, `unit_at_press`=0, `btn_hot_water`=0, `btn_steam`=1, `heater_on`=0, `pre(machine_state)`=2, `pre(move_ms)`=100, `pre(steam_seen)`=0) | `service_state`=0 | 확인 필요 |
| service-S11 | 전원 버튼 안 눌림, 에스프레소 버튼 안 눌림, 보일러 0.0℃, 압착 위치 스위치 0, 온수 버튼 안 눌림, 스팀 버튼 눌림, 직전 주기에 상태 준비, 직전 주기에 모터 구동 시간 0.1초, 직전 주기에 기억하는 스팀 버튼 값 안 눌림 → 온수/스팀 상태 없음 (`btn_power`=0, `btn_espresso`=0, `boiler_temp_dc`=0, `unit_at_press`=0, `btn_hot_water`=0, `btn_steam`=1, `pre(machine_state)`=2, `pre(move_ms)`=100, `pre(steam_seen)`=0) | `service_state`=0 | 확인 필요 |
| service-S15 | 전원 버튼 안 눌림, 에스프레소 버튼 안 눌림, 보일러 91.9℃, 원위치 스위치 1, 압착 위치 스위치 1, 온수 버튼 안 눌림, 스팀 버튼 눌림, 직전 주기에 상태 준비, 직전 주기에 기억하는 스팀 버튼 값 안 눌림 → 온수/스팀 상태 없음 (`btn_power`=0, `btn_espresso`=0, `boiler_temp_dc`=919, `unit_at_home`=1, `unit_at_press`=1, `btn_hot_water`=0, `btn_steam`=1, `pre(machine_state)`=2, `pre(steam_seen)`=0) | `service_state`=0 | 확인 필요 |
| service-S16 | 온수 밸브 열림, 식히는 물 안 흘림 (남은 아메리카노 온수 없음) → 상태 동작 중, 온수/스팀 상태 온수 나오는 중 (`valve_hot_water`=1, `flush_on`=0, `pre(pour)`=NoPour) | `machine_state`=3, `service_state`=1 | 확인 필요 |
| service-S18 | 보일러 95.1℃, 이번 주기 유량 0.0mL, 압착 위치 스위치 0, 온수 버튼 안 눌림, 펌프 꺼짐, 직전 주기에 온수/스팀 상태 온수 나오는 중, 직전 주기에 모터 구동 시간 0.1초, 직전 주기에 온수/스팀 상태가 된 지 0.1초, 직전 주기에 유량 0이 이어진 시간 0.1초, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 온수 밸브 닫힘, 온수/스팀 상태 없음, 유량 0이 이어진 시간 0초 (`boiler_temp_dc`=951, `flow_dml`=0, `unit_at_press`=0, `btn_hot_water`=0, `pump_on`=0, `pre(service_state)`=1, `pre(move_ms)`=100, `pre(service_ms)`=100, `pre(dry_ms)`=100, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `valve_hot_water`=0, `service_state`=0, `dry_ms`=0 | 확인 필요 |
| service-S19 | 전원 버튼 안 눌림, 보일러 0.0℃, 이번 주기 유량 1.0mL, 압착 위치 스위치 0, 온수 버튼 안 눌림, 직전 주기에 온수/스팀 상태 온수 나오는 중, 직전 주기에 모터 구동 시간 0.1초, 직전 주기에 온수/스팀 상태가 된 지 0.1초, 직전 주기에 내보낸 온수 10.0mL → 온수/스팀 상태 없음 (`btn_power`=0, `boiler_temp_dc`=0, `flow_dml`=10, `unit_at_press`=0, `btn_hot_water`=0, `pre(service_state)`=1, `pre(move_ms)`=100, `pre(service_ms)`=100, `pre(hot_water_dml)`=100) | `service_state`=0 | 확인 필요 |
| service-S23 | 전원 버튼 안 눌림, 보일러 92.9℃, 이번 주기 유량 1.0mL, 원위치 스위치 1, 온수 버튼 안 눌림, 온수 밸브 닫힘, 직전 주기에 온수/스팀 상태 온수 나오는 중, 직전 주기에 온수/스팀 상태가 된 지 0.1초, 직전 주기에 내보낸 온수 10.0mL → 온수/스팀 상태 없음 (`btn_power`=0, `boiler_temp_dc`=929, `flow_dml`=10, `unit_at_home`=1, `btn_hot_water`=0, `valve_hot_water`=0, `pre(service_state)`=1, `pre(service_ms)`=100, `pre(hot_water_dml)`=100) | `service_state`=0 | 확인 필요 |
| service-S27 | 전원 버튼 안 눌림, 보일러 95.0℃, 압착 위치 스위치 0, 히터 꺼짐, 직전 주기에 온수/스팀 상태 스팀 데우는 중, 직전 주기에 모터 구동 시간 0.1초, 직전 주기에 온수/스팀 상태가 된 지 0.1초, 직전 주기에 취소한 커피의 유닛 복귀를 기다림 아님 → 상태 준비, 온수/스팀 상태 없음 (`btn_power`=0, `boiler_temp_dc`=950, `unit_at_press`=0, `heater_on`=0, `pre(service_state)`=2, `pre(move_ms)`=100, `pre(service_ms)`=100, `pre(return_wait)`=0) | `machine_state`=2, `service_state`=0 | 확인 필요 |
| service-S32 | 전원 버튼 안 눌림, 보일러 95.0℃, 압착 위치 스위치 0, 스팀 밸브 닫힘, 직전 주기에 온수/스팀 상태 스팀 분출 중, 직전 주기에 모터 구동 시간 0.1초, 직전 주기에 온수/스팀 상태가 된 지 0.1초, 직전 주기에 취소한 커피의 유닛 복귀를 기다림 아님 → 상태 준비, 온수/스팀 상태 없음 (`btn_power`=0, `boiler_temp_dc`=950, `unit_at_press`=0, `valve_steam`=0, `pre(service_state)`=4, `pre(move_ms)`=100, `pre(service_ms)`=100, `pre(return_wait)`=0) | `machine_state`=2, `service_state`=0 | 확인 필요 |
| service-S34 | 전원 버튼 안 눌림, 보일러 95.0℃, 압착 위치 스위치 0, 히터 꺼짐, 직전 주기에 온수/스팀 상태 식히는 중, 직전 주기에 모터 구동 시간 0.1초, 직전 주기에 기억하는 스팀 버튼 값 안 눌림, 직전 주기에 온수/스팀 상태가 된 지 0.1초, 직전 주기에 헹굼과 관계없음, 직전 주기에 취소한 커피의 유닛 복귀를 기다림 아님, 직전 주기에 물이 안 흐른 시간 0초 → 상태 준비, 온수/스팀 상태 없음 (`btn_power`=0, `boiler_temp_dc`=950, `unit_at_press`=0, `heater_on`=0, `pre(service_state)`=5, `pre(move_ms)`=100, `pre(steam_seen)`=0, `pre(service_ms)`=100, `pre(rinse)`=NoRinse, `pre(return_wait)`=0, `pre(dry_ms)`=0) | `machine_state`=2, `service_state`=0 | 확인 필요 |
| service-S36 | 전원 버튼 눌림, 보일러 95.0℃, 압착 위치 스위치 0, 스팀 버튼 안 눌림, 직전 주기에 온수/스팀 상태 식히는 중, 직전 주기에 모터 구동 시간 0.1초, 직전 주기에 기억하는 전원 버튼 값 안 눌림, 직전 주기에 헹굼과 관계없음, 켠 뒤로 커피를 뽑지 않음 → 상태 꺼짐 (`btn_power`=1, `boiler_temp_dc`=950, `unit_at_press`=0, `btn_steam`=0, `pre(service_state)`=5, `pre(move_ms)`=100, `pre(power_seen)`=0, `pre(rinse)`=NoRinse, `pre(coffee_made)`=0) | `machine_state`=0 | 확인 필요 |
| service-S39 | 전원 버튼 안 눌림, 보일러 95.0℃, 원위치 스위치 1, 압착 위치 스위치 1, 스팀 버튼 안 눌림, 직전 주기에 온수/스팀 상태 식히는 중 → 상태 꺼짐 (`btn_power`=0, `boiler_temp_dc`=950, `unit_at_home`=1, `unit_at_press`=1, `btn_steam`=0, `pre(service_state)`=5) | `machine_state`=0 | 확인 필요 |
| service-S45 | 보일러 0.2℃, 스팀 버튼 눌림, 히터 켜짐, 직전 주기에 온수/스팀 상태 스팀 데우는 중, 직전 주기에 기억하는 스팀 버튼 값 안 눌림, 직전 주기에 온수/스팀 상태가 된 지 0.1초, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 상태 예열 중 (`boiler_temp_dc`=2, `btn_steam`=1, `heater_on`=1, `pre(service_state)`=2, `pre(steam_seen)`=0, `pre(service_ms)`=100, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `machine_state`=1 | 확인 필요 |
| service-S51 | 보일러 0.2℃, 스팀 버튼 눌림, 히터 켜짐, 직전 주기에 온수/스팀 상태 식히는 중, 직전 주기에 기억하는 스팀 버튼 값 눌림, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 상태 예열 중, 온수/스팀 상태 없음 (`boiler_temp_dc`=2, `btn_steam`=1, `heater_on`=1, `pre(service_state)`=5, `pre(steam_seen)`=1, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `machine_state`=1, `service_state`=0 | 확인 필요 |
| service-S53 | 보일러 0.2℃, 압착 위치 스위치 0, 스팀 버튼 안 눌림, 히터 꺼짐, 직전 주기에 온수/스팀 상태 식히는 중, 직전 주기에 모터 구동 시간 0.1초, 직전 주기에 물이 안 흐른 시간 0초 → 상태 꺼짐 (`boiler_temp_dc`=2, `unit_at_press`=0, `btn_steam`=0, `heater_on`=0, `pre(service_state)`=5, `pre(move_ms)`=100, `pre(dry_ms)`=0) | `machine_state`=0 | 확인 필요 |
| service-S56 | 전원 버튼 안 눌림, 보일러 0.2℃, 원위치 스위치 1, 압착 위치 스위치 1, 스팀 버튼 안 눌림, 직전 주기에 온수/스팀 상태 식히는 중 → 상태 꺼짐 (`btn_power`=0, `boiler_temp_dc`=2, `unit_at_home`=1, `unit_at_press`=1, `btn_steam`=0, `pre(service_state)`=5) | `machine_state`=0 | 확인 필요 |
| service-S57 | 보일러 0.2℃, 압착 위치 스위치 0, 스팀 버튼 안 눌림, 상태 꺼짐, 직전 주기에 온수/스팀 상태 스팀 데우는 중, 직전 주기에 모터 구동 시간 0.1초, 직전 주기에 온수/스팀 상태가 된 지 0.1초 → 온수/스팀 상태 없음 (`boiler_temp_dc`=2, `unit_at_press`=0, `btn_steam`=0, `machine_state`=0, `pre(service_state)`=2, `pre(move_ms)`=100, `pre(service_ms)`=100) | `service_state`=0 | 확인 필요 |
| service-S63 | 보일러 149.9℃, 압착 위치 스위치 0, 스팀 버튼 안 눌림, 상태 꺼짐, 직전 주기에 온수/스팀 상태 스팀 데우는 중, 직전 주기에 모터 구동 시간 0.1초, 직전 주기에 온수/스팀 상태가 된 지 0.1초 → 온수/스팀 상태 없음 (`boiler_temp_dc`=1499, `unit_at_press`=0, `btn_steam`=0, `machine_state`=0, `pre(service_state)`=2, `pre(move_ms)`=100, `pre(service_ms)`=100) | `service_state`=0 | 확인 필요 |
| service-S65 | 전원 버튼 안 눌림, 보일러 150.0℃, 압착 위치 스위치 0, 스팀 버튼 안 눌림, 직전 주기에 온수/스팀 상태 스팀 데우는 중, 직전 주기에 모터 구동 시간 0.1초, 직전 주기에 온수/스팀 상태가 된 지 0.1초 → 온수/스팀 상태 없음 (`btn_power`=0, `boiler_temp_dc`=1500, `unit_at_press`=0, `btn_steam`=0, `pre(service_state)`=2, `pre(move_ms)`=100, `pre(service_ms)`=100) | `service_state`=0 | 확인 필요 |
| service-S68 | 전원 버튼 안 눌림, 보일러 149.9℃, 원위치 스위치 1, 압착 위치 스위치 1, 스팀 버튼 안 눌림, 직전 주기에 온수/스팀 상태 스팀 데우는 중, 직전 주기에 온수/스팀 상태가 된 지 0.1초 → 온수/스팀 상태 없음 (`btn_power`=0, `boiler_temp_dc`=1499, `unit_at_home`=1, `unit_at_press`=1, `btn_steam`=0, `pre(service_state)`=2, `pre(service_ms)`=100) | `service_state`=0 | 확인 필요 |
| service-S75 | 보일러 109.9℃, 압착 위치 스위치 0, 상태 꺼짐, 직전 주기에 온수/스팀 상태 스팀 데우는 중, 직전 주기에 모터 구동 시간 0.1초, 직전 주기에 온수/스팀 상태가 된 지 299.9초 → 온수/스팀 상태 없음 (`boiler_temp_dc`=1099, `unit_at_press`=0, `machine_state`=0, `pre(service_state)`=2, `pre(move_ms)`=100, `pre(service_ms)`=299900) | `service_state`=0 | 확인 필요 |
| service-S76 | 전원 버튼 안 눌림, 보일러 150.0℃, 압착 위치 스위치 0, 직전 주기에 온수/스팀 상태 스팀 데우는 중, 직전 주기에 모터 구동 시간 0.1초, 직전 주기에 온수/스팀 상태가 된 지 299.9초 → 온수/스팀 상태 없음 (`btn_power`=0, `boiler_temp_dc`=1500, `unit_at_press`=0, `pre(service_state)`=2, `pre(move_ms)`=100, `pre(service_ms)`=299900) | `service_state`=0 | 확인 필요 |
| service-S78 | 전원 버튼 안 눌림, 보일러 109.9℃, 원위치 스위치 1, 압착 위치 스위치 1, 직전 주기에 온수/스팀 상태 스팀 데우는 중, 직전 주기에 온수/스팀 상태가 된 지 299.9초 → 온수/스팀 상태 없음 (`btn_power`=0, `boiler_temp_dc`=1099, `unit_at_home`=1, `unit_at_press`=1, `pre(service_state)`=2, `pre(service_ms)`=299900) | `service_state`=0 | 확인 필요 |
| service-S80 | 보일러 149.9℃, 압착 위치 스위치 0, 스팀 버튼 눌림, 스팀 밸브 닫힘, 직전 주기에 온수/스팀 상태 스팀 준비, 직전 주기에 모터 구동 시간 0.1초, 직전 주기에 기억하는 스팀 버튼 값 안 눌림, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 온수/스팀 상태 없음 (`boiler_temp_dc`=1499, `unit_at_press`=0, `btn_steam`=1, `valve_steam`=0, `pre(service_state)`=3, `pre(move_ms)`=100, `pre(steam_seen)`=0, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `service_state`=0 | 확인 필요 |
| service-S82 | 전원 버튼 안 눌림, 보일러 150.0℃, 압착 위치 스위치 0, 스팀 버튼 눌림, 직전 주기에 온수/스팀 상태 스팀 준비, 직전 주기에 모터 구동 시간 0.1초, 직전 주기에 기억하는 스팀 버튼 값 안 눌림 → 온수/스팀 상태 없음 (`btn_power`=0, `boiler_temp_dc`=1500, `unit_at_press`=0, `btn_steam`=1, `pre(service_state)`=3, `pre(move_ms)`=100, `pre(steam_seen)`=0) | `service_state`=0 | 확인 필요 |
| service-S85 | 전원 버튼 안 눌림, 보일러 128.9℃, 원위치 스위치 1, 스팀 버튼 눌림, 스팀 밸브 닫힘, 직전 주기에 온수/스팀 상태 스팀 준비, 직전 주기에 기억하는 스팀 버튼 값 안 눌림 → 온수/스팀 상태 없음 (`btn_power`=0, `boiler_temp_dc`=1289, `unit_at_home`=1, `btn_steam`=1, `valve_steam`=0, `pre(service_state)`=3, `pre(steam_seen)`=0) | `service_state`=0 | 확인 필요 |
| service-S90 | 전원 버튼 안 눌림, 보일러 124.9℃, 원위치 스위치 1, 압착 위치 스위치 1, 직전 주기에 온수/스팀 상태 스팀 준비, 직전 주기에 온수/스팀 상태가 된 지 0.1초 → 온수/스팀 상태 없음 (`btn_power`=0, `boiler_temp_dc`=1249, `unit_at_home`=1, `unit_at_press`=1, `pre(service_state)`=3, `pre(service_ms)`=100) | `service_state`=0 | 확인 필요 |
| service-S91 | 보일러 125.0℃, 압착 위치 스위치 0, 스팀 버튼 안 눌림, 상태 꺼짐, 직전 주기에 온수/스팀 상태 스팀 준비, 직전 주기에 모터 구동 시간 0.1초, 직전 주기에 온수/스팀 상태가 된 지 0.1초 → 온수/스팀 상태 없음 (`boiler_temp_dc`=1250, `unit_at_press`=0, `btn_steam`=0, `machine_state`=0, `pre(service_state)`=3, `pre(move_ms)`=100, `pre(service_ms)`=100) | `service_state`=0 | 확인 필요 |
| service-S92 | 전원 버튼 안 눌림, 보일러 150.0℃, 압착 위치 스위치 0, 스팀 버튼 안 눌림, 직전 주기에 온수/스팀 상태 스팀 준비, 직전 주기에 모터 구동 시간 0.1초, 직전 주기에 온수/스팀 상태가 된 지 0.1초 → 온수/스팀 상태 없음 (`btn_power`=0, `boiler_temp_dc`=1500, `unit_at_press`=0, `btn_steam`=0, `pre(service_state)`=3, `pre(move_ms)`=100, `pre(service_ms)`=100) | `service_state`=0 | 확인 필요 |
| service-S95 | 전원 버튼 안 눌림, 보일러 129.9℃, 원위치 스위치 1, 압착 위치 스위치 1, 스팀 버튼 안 눌림, 직전 주기에 온수/스팀 상태 스팀 준비, 직전 주기에 온수/스팀 상태가 된 지 0.1초 → 온수/스팀 상태 없음 (`btn_power`=0, `boiler_temp_dc`=1299, `unit_at_home`=1, `unit_at_press`=1, `btn_steam`=0, `pre(service_state)`=3, `pre(service_ms)`=100) | `service_state`=0 | 확인 필요 |
| service-S96 | 전원 버튼 안 눌림, 보일러 129.9℃, 스팀 버튼 안 눌림, 식히는 물 흘림, 직전 주기에 온수/스팀 상태가 된 지 179.9초 → 온수/스팀 상태 식히는 중 (`btn_power`=0, `boiler_temp_dc`=1299, `btn_steam`=0, `flush_on`=1, `pre(service_ms)`=179900) | `service_state`=5 | 확인 필요 |
| service-S97 | 보일러 129.9℃, 압착 위치 스위치 0, 스팀 버튼 안 눌림, 스팀 밸브 닫힘, 직전 주기에 온수/스팀 상태 스팀 분출 중, 직전 주기에 모터 구동 시간 0.1초, 직전 주기에 온수/스팀 상태가 된 지 0.1초, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 온수/스팀 상태 없음 (`boiler_temp_dc`=1299, `unit_at_press`=0, `btn_steam`=0, `valve_steam`=0, `pre(service_state)`=4, `pre(move_ms)`=100, `pre(service_ms)`=100, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `service_state`=0 | 확인 필요 |
| service-S98 | 전원 버튼 안 눌림, 보일러 0.0℃, 압착 위치 스위치 0, 스팀 버튼 안 눌림, 직전 주기에 온수/스팀 상태 스팀 분출 중, 직전 주기에 모터 구동 시간 0.1초, 직전 주기에 온수/스팀 상태가 된 지 0.1초 → 온수/스팀 상태 없음 (`btn_power`=0, `boiler_temp_dc`=0, `unit_at_press`=0, `btn_steam`=0, `pre(service_state)`=4, `pre(move_ms)`=100, `pre(service_ms)`=100) | `service_state`=0 | 확인 필요 |
| service-S99 | 전원 버튼 안 눌림, 보일러 150.0℃, 압착 위치 스위치 0, 스팀 버튼 안 눌림, 직전 주기에 온수/스팀 상태 스팀 분출 중, 직전 주기에 모터 구동 시간 0.1초, 직전 주기에 온수/스팀 상태가 된 지 0.1초 → 온수/스팀 상태 없음 (`btn_power`=0, `boiler_temp_dc`=1500, `unit_at_press`=0, `btn_steam`=0, `pre(service_state)`=4, `pre(move_ms)`=100, `pre(service_ms)`=100) | `service_state`=0 | 확인 필요 |
| service-S101 | 전원 버튼 안 눌림, 보일러 149.9℃, 원위치 스위치 1, 스팀 버튼 안 눌림, 스팀 밸브 닫힘, 직전 주기에 온수/스팀 상태 스팀 분출 중, 직전 주기에 온수/스팀 상태가 된 지 0.1초 → 온수/스팀 상태 없음 (`btn_power`=0, `boiler_temp_dc`=1499, `unit_at_home`=1, `btn_steam`=0, `valve_steam`=0, `pre(service_state)`=4, `pre(service_ms)`=100) | `service_state`=0 | 확인 필요 |
| service-S102 | 보일러 149.9℃, 압착 위치 스위치 0, 스팀 버튼 눌림, 상태 꺼짐, 직전 주기에 온수/스팀 상태 식히는 중, 직전 주기에 모터 구동 시간 0.1초, 직전 주기에 기억하는 스팀 버튼 값 안 눌림 → 온수/스팀 상태 없음 (`boiler_temp_dc`=1499, `unit_at_press`=0, `btn_steam`=1, `machine_state`=0, `pre(service_state)`=5, `pre(move_ms)`=100, `pre(steam_seen)`=0) | `service_state`=0 | 확인 필요 |
| service-S103 | 전원 버튼 안 눌림, 보일러 0.0℃, 압착 위치 스위치 0, 스팀 버튼 눌림, 직전 주기에 온수/스팀 상태 식히는 중, 직전 주기에 모터 구동 시간 0.1초, 직전 주기에 기억하는 스팀 버튼 값 안 눌림 → 온수/스팀 상태 없음 (`btn_power`=0, `boiler_temp_dc`=0, `unit_at_press`=0, `btn_steam`=1, `pre(service_state)`=5, `pre(move_ms)`=100, `pre(steam_seen)`=0) | `service_state`=0 | 확인 필요 |
| service-S105 | 전원 버튼 안 눌림, 보일러 150.0℃, 압착 위치 스위치 0, 스팀 버튼 눌림, 직전 주기에 온수/스팀 상태 식히는 중, 직전 주기에 모터 구동 시간 0.1초, 직전 주기에 기억하는 스팀 버튼 값 안 눌림 → 온수/스팀 상태 없음 (`btn_power`=0, `boiler_temp_dc`=1500, `unit_at_press`=0, `btn_steam`=1, `pre(service_state)`=5, `pre(move_ms)`=100, `pre(steam_seen)`=0) | `service_state`=0 | 확인 필요 |
| service-S107 | 전원 버튼 안 눌림, 보일러 149.9℃, 원위치 스위치 1, 압착 위치 스위치 1, 스팀 버튼 눌림, 직전 주기에 온수/스팀 상태 식히는 중, 직전 주기에 기억하는 스팀 버튼 값 안 눌림 → 온수/스팀 상태 없음 (`btn_power`=0, `boiler_temp_dc`=1499, `unit_at_home`=1, `unit_at_press`=1, `btn_steam`=1, `pre(service_state)`=5, `pre(steam_seen)`=0) | `service_state`=0 | 확인 필요 |
| service-S109 | 보일러 149.9℃, 압착 위치 스위치 0, 스팀 버튼 안 눌림, 상태 꺼짐, 직전 주기에 온수/스팀 상태 식히는 중, 직전 주기에 모터 구동 시간 0.1초 → 온수/스팀 상태 없음 (`boiler_temp_dc`=1499, `unit_at_press`=0, `btn_steam`=0, `machine_state`=0, `pre(service_state)`=5, `pre(move_ms)`=100) | `service_state`=0 | 확인 필요 |
| service-S111 | 전원 버튼 안 눌림, 보일러 150.0℃, 압착 위치 스위치 0, 스팀 버튼 안 눌림, 직전 주기에 온수/스팀 상태 식히는 중, 직전 주기에 모터 구동 시간 0.1초 → 온수/스팀 상태 없음 (`btn_power`=0, `boiler_temp_dc`=1500, `unit_at_press`=0, `btn_steam`=0, `pre(service_state)`=5, `pre(move_ms)`=100) | `service_state`=0 | 확인 필요 |
| service-S114 | 전원 버튼 안 눌림, 보일러 95.1℃, 원위치 스위치 1, 압착 위치 스위치 1, 스팀 버튼 안 눌림, 직전 주기에 온수/스팀 상태 식히는 중 → 온수/스팀 상태 없음 (`btn_power`=0, `boiler_temp_dc`=951, `unit_at_home`=1, `unit_at_press`=1, `btn_steam`=0, `pre(service_state)`=5) | `service_state`=0 | 확인 필요 |
| service-S115 | 보일러 95.1℃, 압착 위치 스위치 0, 상태 꺼짐, 직전 주기에 상태 예열 중, 직전 주기에 모터 구동 시간 0.1초 → 온수/스팀 상태 없음 (`boiler_temp_dc`=951, `unit_at_press`=0, `machine_state`=0, `pre(machine_state)`=1, `pre(move_ms)`=100) | `service_state`=0 | 확인 필요 |
| service-S116 | 보일러 95.1℃, 압착 위치 스위치 0, 상태 꺼짐, 직전 주기에 상태 꺼짐, 직전 주기에 기억하는 전원 버튼 값 안 눌림 → 온수/스팀 상태 없음 (`boiler_temp_dc`=951, `unit_at_press`=0, `machine_state`=0, `pre(machine_state)`=0, `pre(power_seen)`=0) | `service_state`=0 | 확인 필요 |
| service-S117 | 전원 버튼 눌림, 보일러 95.1℃, 압착 위치 스위치 0, 상태 꺼짐, 직전 주기에 상태 꺼짐 → 온수/스팀 상태 없음 (`btn_power`=1, `boiler_temp_dc`=951, `unit_at_press`=0, `machine_state`=0, `pre(machine_state)`=0) | `service_state`=0 | 확인 필요 |
| service-S118 | 전원 버튼 눌림, 보일러 150.0℃, 압착 위치 스위치 0, 직전 주기에 상태 꺼짐, 직전 주기에 기억하는 전원 버튼 값 안 눌림 → 온수/스팀 상태 없음 (`btn_power`=1, `boiler_temp_dc`=1500, `unit_at_press`=0, `pre(machine_state)`=0, `pre(power_seen)`=0) | `service_state`=0 | 확인 필요 |
| service-S121 | 보일러 129.9℃, 스팀 버튼 눌림, 상태 동작 중, 직전 주기에 히터 꺼짐, 직전 주기에 온수/스팀 상태 스팀 준비, 직전 주기에 기억하는 스팀 버튼 값 안 눌림, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 히터 꺼짐, 온수/스팀 상태 스팀 분출 중 (`boiler_temp_dc`=1299, `btn_steam`=1, `machine_state`=3, `pre(heater_on)`=0, `pre(service_state)`=3, `pre(steam_seen)`=0, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `heater_on`=0, `service_state`=4 | 확인 필요 |
| service-S122 | 식히는 물 흘림 → 히터 꺼짐, 온수/스팀 상태 식히는 중 (`flush_on`=1) | `heater_on`=0, `service_state`=5 | 확인 필요 |
| service-S123 | 보일러 128.9℃, 스팀 밸브 열림 → 히터 켜짐, 온수/스팀 상태 스팀 분출 중 (`boiler_temp_dc`=1289, `valve_steam`=1) | `heater_on`=1, `service_state`=4 | 확인 필요 |
| service-S126 | 이번 주기 유량 0.0mL, 압착 위치 스위치 0, 펌프 켜짐, 직전 주기에 온수 밸브 닫힘, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 온수 밸브 열림, 유량 0이 이어진 시간 0초 (`flow_dml`=0, `unit_at_press`=0, `pump_on`=1, `pre(valve_hot_water)`=0, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `valve_hot_water`=1, `dry_ms`=0 | 확인 필요 |
| service-S128 | 압착 위치 스위치 0, 히터 켜짐, 펌프 켜짐 (남은 아메리카노 온수 없음), 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 온수 밸브 열림, 온수/스팀 상태 온수 나오는 중, 식히는 물 안 흘림 (`unit_at_press`=0, `heater_on`=1, `pump_on`=1, `pre(pour)`=NoPour, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `valve_hot_water`=1, `service_state`=1, `flush_on`=0 | 확인 필요 |
| service-S129 | 펌프 켜짐, 직전 주기에 온수/스팀 상태 스팀 데우는 중, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 온수 밸브 열림, 온수/스팀 상태 식히는 중, 식히는 물 흘림 (`pump_on`=1, `pre(service_state)`=2, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `valve_hot_water`=1, `service_state`=5, `flush_on`=1 | 확인 필요 |
| service-S130 | 히터 켜짐, 펌프 켜짐, 추출 밸브 닫힘 (남은 아메리카노 온수 없음) → 온수 밸브 열림, 온수/스팀 상태 온수 나오는 중, 식히는 물 안 흘림 (`heater_on`=1, `pump_on`=1, `valve_brew`=0, `pre(pour)`=NoPour) | `valve_hot_water`=1, `service_state`=1, `flush_on`=0 | 확인 필요 |
| service-S131 | 펌프 켜짐, 직전 주기에 온수/스팀 상태 스팀 데우는 중, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 온수 밸브 열림, 온수/스팀 상태 식히는 중, 식히는 물 흘림 (`pump_on`=1, `pre(service_state)`=2, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `valve_hot_water`=1, `service_state`=5, `flush_on`=1 | 확인 필요 |
| service-S132 | 보일러 125.0℃, 스팀 버튼 눌림, 상태 동작 중, 직전 주기에 온수/스팀 상태 스팀 준비, 직전 주기에 기억하는 스팀 버튼 값 안 눌림, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 스팀 밸브 열림, 온수/스팀 상태 스팀 분출 중 (`boiler_temp_dc`=1250, `btn_steam`=1, `machine_state`=3, `pre(service_state)`=3, `pre(steam_seen)`=0, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `valve_steam`=1, `service_state`=4 | 확인 필요 |
| service-S133 | 보일러 130.0℃, 스팀 버튼 안 눌림, 상태 동작 중, 직전 주기에 온수/스팀 상태 스팀 데우는 중, 직전 주기에 온수/스팀 상태가 된 지 179.9초, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 스팀 밸브 닫힘, 온수/스팀 상태 스팀 준비 (`boiler_temp_dc`=1300, `btn_steam`=0, `machine_state`=3, `pre(service_state)`=2, `pre(service_ms)`=179900, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `valve_steam`=0, `service_state`=3 | 확인 필요 |
| service-S134 | 식히는 물 흘림 → 스팀 밸브 닫힘, 온수/스팀 상태 식히는 중 (`flush_on`=1) | `valve_steam`=0, `service_state`=5 | 확인 필요 |
| service-S135 | 보일러 125.0℃, 스팀 버튼 눌림, 상태 동작 중, 직전 주기에 온수/스팀 상태 스팀 준비, 직전 주기에 기억하는 스팀 버튼 값 안 눌림, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 스팀 밸브 열림, 온수/스팀 상태 스팀 분출 중 (`boiler_temp_dc`=1250, `btn_steam`=1, `machine_state`=3, `pre(service_state)`=3, `pre(steam_seen)`=0, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `valve_steam`=1, `service_state`=4 | 확인 필요 |
| service-S136 | 꺼져 있고 보일러가 95.0℃일 때 전원 버튼을 누름, 직전 주기에 고장 번호 없음 → 바로 준비로 표시한다 (`btn_power`=1, `unit_at_press`=0, `pre(unit_motor)`=0, `pre(machine_state)`=0, `pre(power_seen)`=0, `boiler_temp_dc`=950, `pre(fault_code)`=0) | `machine_state`=2, `service_state`=0 | 확인 필요 |
| service-S137 | 꺼져 있고 보일러가 95.1℃일 때 전원 버튼을 누름 (물통, 물받이, 찌꺼기통 정상), 직전 주기에 고장 번호 없음 → 바로 온수 밸브를 열고 펌프로 물을 흘려 식힌다 (`btn_power`=1, `unit_at_press`=0, `pre(unit_motor)`=0, `pre(machine_state)`=0, `pre(power_seen)`=0, `boiler_temp_dc`=951, `tank_present`=1, `tank_level_ml`=1000, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `pre(grounds_count)`=0, `pre(grounds_out_ms)`=0, `pre(fault_code)`=0) | `machine_state`=3, `service_state`=5, `valve_hot_water`=1, `pump_on`=1, `heater_on`=0 | 확인 필요 |
| service-S138 | 스팀을 1초째 데우는 중 95.0℃에서 스팀 버튼을 다시 누름, 직전 주기에 취소한 커피의 유닛 복귀를 기다림 아님 → 취소하고 바로 준비로 표시한다 (`btn_power`=0, `unit_at_press`=0, `pre(unit_motor)`=0, `btn_steam`=1, `pre(steam_seen)`=0, `boiler_temp_dc`=950, `pre(service_state)`=2, `pre(machine_state)`=3, `pre(service_ms)`=1000, `pre(return_wait)`=0) | `machine_state`=2, `service_state`=0 | 확인 필요 |
| service-S139 | 스팀을 1초째 데우는 중 95.1℃에서 스팀 버튼을 다시 누름 (물통, 물받이, 찌꺼기통 정상) → 취소하고 물을 흘려 식힌다 (`btn_power`=0, `unit_at_press`=0, `pre(unit_motor)`=0, `btn_steam`=1, `pre(steam_seen)`=0, `boiler_temp_dc`=951, `pre(service_state)`=2, `pre(machine_state)`=3, `pre(service_ms)`=1000, `tank_present`=1, `tank_level_ml`=1000, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `pre(grounds_count)`=0, `pre(grounds_out_ms)`=0) | `machine_state`=3, `service_state`=5, `valve_hot_water`=1 | 확인 필요 |
| service-S140 | 스팀 준비 중 124.9℃로 식은 순간 스팀 버튼을 누름 → 스팀이 나온다 (`btn_power`=0, `unit_at_press`=0, `pre(unit_motor)`=0, `btn_steam`=1, `pre(steam_seen)`=0, `boiler_temp_dc`=1249, `pre(service_state)`=3, `pre(machine_state)`=3) | `service_state`=4, `valve_steam`=1, `heater_on`=1 | 승인 · 담당자 · 2026-12-24 |
| service-S141 | 스팀이 1초째 나오는 중 124.0℃로 내려감, 버튼 안 누름 → 스팀이 계속 나오고 히터가 켜진다 (`btn_power`=0, `unit_at_press`=0, `pre(unit_motor)`=0, `btn_steam`=0, `boiler_temp_dc`=1240, `pre(service_state)`=4, `pre(machine_state)`=3, `pre(service_ms)`=1000) | `service_state`=4, `valve_steam`=1, `heater_on`=1 | 승인 · 담당자 · 2026-12-24 |
| service-S142 | 100.0℃에서 식히는 중 에스프레소 버튼을 누름, 직전 주기에 고장 번호 없음, 직전 주기에 물이 안 흐른 시간 0초 → 무시하고 계속 식힌다 (`btn_power`=0, `unit_at_press`=0, `pre(unit_motor)`=0, `btn_espresso`=1, `pre(espresso_seen)`=0, `btn_steam`=0, `boiler_temp_dc`=1000, `pre(service_state)`=5, `pre(machine_state)`=3, `pre(fault_code)`=0, `pre(dry_ms)`=0) | `machine_state`=3, `service_state`=5, `phase`=Idle | 확인 필요 |
| service-S143 | 온수가 나오는 중 온수 버튼을 다시 눌러 끝났는데 보일러가 87.9℃ → 예열 중으로 표시한다 (`btn_power`=0, `unit_at_press`=0, `pre(unit_motor)`=0, `btn_hot_water`=1, `pre(hot_water_seen)`=0, `boiler_temp_dc`=879, `pre(service_state)`=1, `pre(machine_state)`=3) | `machine_state`=1, `service_state`=0, `valve_hot_water`=0 | 승인 · 담당자 · 2026-12-24 |
| service-S144 | 130.0℃ 스팀 준비로 표시된 지 3분이 되었고 아무 버튼도 안 누름 (물통, 물받이, 찌꺼기통 정상) → 바로 물을 흘려 식힌다 (`btn_power`=0, `unit_at_press`=0, `pre(unit_motor)`=0, `btn_steam`=0, `boiler_temp_dc`=1300, `pre(service_state)`=3, `pre(machine_state)`=3, `pre(service_ms)`=179900, `tank_present`=1, `tank_level_ml`=1000, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `pre(grounds_count)`=0, `pre(grounds_out_ms)`=0) | `service_state`=5, `valve_hot_water`=1, `pump_on`=1 | 확인 필요 |
| service-S145 | 준비 상태에서 온수 버튼을 새로 누름, 93.0℃ (물통, 물받이, 찌꺼기통 정상) (아메리카노 버튼 안 눌림), 직전 주기에 건너뛴 켤 때 헹굼이 남음 아님 → 온수가 나온다. 방금 온수가 끝난 뒤여도 같다 (`btn_power`=0, `unit_at_press`=0, `pre(unit_motor)`=0, `btn_hot_water`=1, `pre(hot_water_seen)`=0, `btn_espresso`=0, `boiler_temp_dc`=930, `pre(service_state)`=0, `pre(machine_state)`=2, `tank_present`=1, `tank_level_ml`=1000, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `pre(grounds_count)`=0, `pre(grounds_out_ms)`=0, `btn_americano`=0, `pre(rinse_owed)`=0) | `service_state`=1, `valve_hot_water`=1, `pump_on`=1 | 확인 필요 |
| service-S146 | 102.0℃에서 물을 흘려 식힌 지 200초, 물이 계속 나오는 중, 버튼 안 누름 (물통, 물받이, 찌꺼기통 정상), 직전 주기에 고장 번호 없음 → 계속 물을 흘려 식힌다 (`btn_power`=0, `unit_at_press`=0, `pre(unit_motor)`=0, `btn_steam`=0, `boiler_temp_dc`=1020, `flow_dml`=5, `pre(service_state)`=5, `pre(machine_state)`=3, `pre(service_ms)`=200000, `pre(flush_on)`=1, `tank_present`=1, `tank_level_ml`=1000, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `pre(grounds_count)`=0, `pre(grounds_out_ms)`=0, `pre(fault_code)`=0) | `service_state`=5, `valve_hot_water`=1, `pump_on`=1 | 확인 필요 |
| service-S17 | 보일러 91.9℃, 온수 밸브 열림, 직전 주기에 온수/스팀 상태가 된 지 299.901초 (남은 아메리카노 온수 없음) → 온수/스팀 상태 온수 나오는 중 (`boiler_temp_dc`=919, `valve_hot_water`=1, `pre(service_ms)`=299901, `pre(pour)`=NoPour) | `service_state`=1 | 확인 필요 |
| service-S29 | 에스프레소 버튼 안 눌림, 보일러 91.9℃, 온수 버튼 안 눌림, 상태 동작 중, 직전 주기에 상태 준비, 직전 주기에 온수/스팀 상태가 된 지 299.901초 (아메리카노 버튼 안 눌림), 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 온수/스팀 상태 스팀 데우는 중 (`btn_espresso`=0, `boiler_temp_dc`=919, `btn_hot_water`=0, `machine_state`=3, `pre(machine_state)`=2, `pre(service_ms)`=299901, `btn_americano`=0, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `service_state`=2 | 확인 필요 |
| service-S30 | 전원 버튼 안 눌림, 보일러 91.9℃, 압착 위치 스위치 0, 온수/스팀 상태 없음, 직전 주기에 온수/스팀 상태 스팀 데우는 중, 직전 주기에 모터 구동 시간 0.1초, 직전 주기에 온수/스팀 상태가 된 지 299.899초, 직전 주기에 취소한 커피의 유닛 복귀를 기다림 아님 → 상태 준비 (`btn_power`=0, `boiler_temp_dc`=919, `unit_at_press`=0, `service_state`=0, `pre(service_state)`=2, `pre(move_ms)`=100, `pre(service_ms)`=299899, `pre(return_wait)`=0) | `machine_state`=2 | 확인 필요 |
| service-S31 | 전원 버튼 안 눌림, 보일러 91.9℃, 압착 위치 스위치 0, 스팀 버튼 안 눌림, 직전 주기에 온수/스팀 상태 스팀 준비, 직전 주기에 모터 구동 시간 0.1초, 직전 주기에 온수/스팀 상태가 된 지 179.9초, 직전 주기에 취소한 커피의 유닛 복귀를 기다림 아님 → 상태 준비, 온수/스팀 상태 없음 (`btn_power`=0, `boiler_temp_dc`=919, `unit_at_press`=0, `btn_steam`=0, `pre(service_state)`=3, `pre(move_ms)`=100, `pre(service_ms)`=179900, `pre(return_wait)`=0) | `machine_state`=2, `service_state`=0 | 확인 필요 |
| service-S71 | 전원 버튼 안 눌림, 보일러 0.2℃, 압착 위치 스위치 0, 온수/스팀 상태 없음, 직전 주기에 온수/스팀 상태 스팀 데우는 중, 직전 주기에 모터 구동 시간 0.1초, 직전 주기에 온수/스팀 상태가 된 지 299.899초 → 상태 예열 중 (`btn_power`=0, `boiler_temp_dc`=2, `unit_at_press`=0, `service_state`=0, `pre(service_state)`=2, `pre(move_ms)`=100, `pre(service_ms)`=299899) | `machine_state`=1 | 확인 필요 |
| service-S88 | 전원 버튼 안 눌림, 보일러 0.2℃, 압착 위치 스위치 0, 스팀 버튼 눌림, 직전 주기에 온수/스팀 상태 스팀 데우는 중, 직전 주기에 모터 구동 시간 0.1초, 직전 주기에 기억하는 스팀 버튼 값 안 눌림, 직전 주기에 온수/스팀 상태가 된 지 299.9초 → 상태 꺼짐 (`btn_power`=0, `boiler_temp_dc`=2, `unit_at_press`=0, `btn_steam`=1, `pre(service_state)`=2, `pre(move_ms)`=100, `pre(steam_seen)`=0, `pre(service_ms)`=299900) | `machine_state`=0 | 확인 필요 |
| service-S104 | 전원 버튼 안 눌림, 보일러 0.2℃, 압착 위치 스위치 0, 스팀 버튼 안 눌림, 직전 주기에 온수/스팀 상태 스팀 준비, 직전 주기에 모터 구동 시간 0.1초, 직전 주기에 온수/스팀 상태가 된 지 179.9초 → 상태 예열 중 (`btn_power`=0, `boiler_temp_dc`=2, `unit_at_press`=0, `btn_steam`=0, `pre(service_state)`=3, `pre(move_ms)`=100, `pre(service_ms)`=179900) | `machine_state`=1 | 확인 필요 |
| service-S148 | 전원 버튼 안 눌림, 보일러 0.0℃, 압착 위치 스위치 0, 스팀 버튼 안 눌림, 직전 주기에 온수/스팀 상태 스팀 데우는 중, 직전 주기에 모터 구동 시간 0.1초, 직전 주기에 온수/스팀 상태가 된 지 0.1초 → 온수/스팀 상태 없음 (`btn_power`=0, `boiler_temp_dc`=0, `unit_at_press`=0, `btn_steam`=0, `pre(service_state)`=2, `pre(move_ms)`=100, `pre(service_ms)`=100) | `service_state`=0 | 확인 필요 |
| service-S150 | 전원 버튼 안 눌림, 보일러 0.1℃, 원위치 스위치 1, 압착 위치 스위치 1, 스팀 버튼 안 눌림, 직전 주기에 온수/스팀 상태 스팀 데우는 중, 직전 주기에 온수/스팀 상태가 된 지 0.1초 → 온수/스팀 상태 없음 (`btn_power`=0, `boiler_temp_dc`=1, `unit_at_home`=1, `unit_at_press`=1, `btn_steam`=0, `pre(service_state)`=2, `pre(service_ms)`=100) | `service_state`=0 | 확인 필요 |
| service-S152 | 보일러 0.1℃, 스팀 버튼 눌림, 상태 동작 중, 직전 주기에 온수/스팀 상태 스팀 준비, 직전 주기에 기억하는 스팀 버튼 값 안 눌림, 직전 주기에 온수/스팀 상태가 된 지 0.1초, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 온수/스팀 상태 스팀 분출 중 (`boiler_temp_dc`=1, `btn_steam`=1, `machine_state`=3, `pre(service_state)`=3, `pre(steam_seen)`=0, `pre(service_ms)`=100, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `service_state`=4 | 확인 필요 |
| service-S153 | 전원 버튼 안 눌림, 보일러 0.0℃, 압착 위치 스위치 0, 스팀 버튼 눌림, 직전 주기에 온수/스팀 상태 스팀 준비, 직전 주기에 모터 구동 시간 0.1초, 직전 주기에 기억하는 스팀 버튼 값 안 눌림 → 온수/스팀 상태 없음 (`btn_power`=0, `boiler_temp_dc`=0, `unit_at_press`=0, `btn_steam`=1, `pre(service_state)`=3, `pre(move_ms)`=100, `pre(steam_seen)`=0) | `service_state`=0 | 확인 필요 |
| service-S154 | 보일러 0.1℃, 압착 위치 스위치 0, 스팀 버튼 안 눌림, 상태 꺼짐, 직전 주기에 온수/스팀 상태 스팀 준비, 직전 주기에 모터 구동 시간 0.1초, 직전 주기에 온수/스팀 상태가 된 지 0.1초 → 온수/스팀 상태 없음 (`boiler_temp_dc`=1, `unit_at_press`=0, `btn_steam`=0, `machine_state`=0, `pre(service_state)`=3, `pre(move_ms)`=100, `pre(service_ms)`=100) | `service_state`=0 | 확인 필요 |
| service-S155 | 전원 버튼 안 눌림, 보일러 0.0℃, 압착 위치 스위치 0, 스팀 버튼 안 눌림, 직전 주기에 온수/스팀 상태 스팀 준비, 직전 주기에 모터 구동 시간 0.1초, 직전 주기에 온수/스팀 상태가 된 지 0.1초 → 온수/스팀 상태 없음 (`btn_power`=0, `boiler_temp_dc`=0, `unit_at_press`=0, `btn_steam`=0, `pre(service_state)`=3, `pre(move_ms)`=100, `pre(service_ms)`=100) | `service_state`=0 | 확인 필요 |
| service-S158 | 전원 버튼 안 눌림, 보일러 124.9℃, 원위치 스위치 1, 압착 위치 스위치 1, 스팀 버튼 안 눌림, 직전 주기에 온수/스팀 상태 스팀 준비, 직전 주기에 온수/스팀 상태가 된 지 0.1초 → 온수/스팀 상태 없음 (`btn_power`=0, `boiler_temp_dc`=1249, `unit_at_home`=1, `unit_at_press`=1, `btn_steam`=0, `pre(service_state)`=3, `pre(service_ms)`=100) | `service_state`=0 | 확인 필요 |
| service-S163 | 보일러 149.9℃, 이번 주기 유량 1.0mL, 압착 위치 스위치 0, 스팀 버튼 눌림, 상태 꺼짐, 직전 주기에 온수/스팀 상태 식히는 중, 직전 주기에 모터 구동 시간 0.1초, 직전 주기에 기억하는 스팀 버튼 값 안 눌림, 직전 주기에 식히는 물 흘림 → 온수/스팀 상태 없음 (`boiler_temp_dc`=1499, `flow_dml`=10, `unit_at_press`=0, `btn_steam`=1, `machine_state`=0, `pre(service_state)`=5, `pre(move_ms)`=100, `pre(steam_seen)`=0, `pre(flush_on)`=1) | `service_state`=0 | 확인 필요 |
| service-S164 | 전원 버튼 안 눌림, 보일러 0.0℃, 이번 주기 유량 1.0mL, 압착 위치 스위치 0, 스팀 버튼 눌림, 직전 주기에 온수/스팀 상태 식히는 중, 직전 주기에 모터 구동 시간 0.1초, 직전 주기에 기억하는 스팀 버튼 값 안 눌림, 직전 주기에 식히는 물 흘림 → 온수/스팀 상태 없음 (`btn_power`=0, `boiler_temp_dc`=0, `flow_dml`=10, `unit_at_press`=0, `btn_steam`=1, `pre(service_state)`=5, `pre(move_ms)`=100, `pre(steam_seen)`=0, `pre(flush_on)`=1) | `service_state`=0 | 확인 필요 |
| service-S165 | 전원 버튼 안 눌림, 보일러 150.0℃, 이번 주기 유량 1.0mL, 압착 위치 스위치 0, 스팀 버튼 눌림, 직전 주기에 온수/스팀 상태 식히는 중, 직전 주기에 모터 구동 시간 0.1초, 직전 주기에 기억하는 스팀 버튼 값 안 눌림, 직전 주기에 식히는 물 흘림 → 온수/스팀 상태 없음 (`btn_power`=0, `boiler_temp_dc`=1500, `flow_dml`=10, `unit_at_press`=0, `btn_steam`=1, `pre(service_state)`=5, `pre(move_ms)`=100, `pre(steam_seen)`=0, `pre(flush_on)`=1) | `service_state`=0 | 확인 필요 |
| service-S167 | 전원 버튼 안 눌림, 보일러 149.9℃, 이번 주기 유량 1.0mL, 원위치 스위치 1, 압착 위치 스위치 1, 스팀 버튼 눌림, 직전 주기에 온수/스팀 상태 식히는 중, 직전 주기에 기억하는 스팀 버튼 값 안 눌림, 직전 주기에 식히는 물 흘림 → 온수/스팀 상태 없음 (`btn_power`=0, `boiler_temp_dc`=1499, `flow_dml`=10, `unit_at_home`=1, `unit_at_press`=1, `btn_steam`=1, `pre(service_state)`=5, `pre(steam_seen)`=0, `pre(flush_on)`=1) | `service_state`=0 | 확인 필요 |
| service-S33 | 스팀 버튼 눌림, 남은 물 100mL, 찌꺼기통 끼워짐, 온수 밸브 열림, 직전 주기에 상태 준비, 직전 주기에 찌꺼기통 비우기 표시 꺼짐, 직전 주기에 기억하는 에스프레소 버튼 값 안 눌림, 직전 주기에 기억하는 스팀 버튼 값 안 눌림 → 온수/스팀 상태 온수 나오는 중 (`btn_steam`=1, `tank_level_ml`=100, `grounds_present`=1, `valve_hot_water`=1, `pre(machine_state)`=2, `pre(need_grounds)`=0, `pre(espresso_seen)`=0, `pre(steam_seen)`=0) | `service_state`=1 | 확인 필요 |
| service-S46 | 에스프레소 버튼 눌림, 찌꺼기통 끼워짐, 온수 밸브 열림, 직전 주기에 상태 준비, 직전 주기에 찌꺼기통 비우기 표시 꺼짐 → 온수/스팀 상태 온수 나오는 중 (`btn_espresso`=1, `grounds_present`=1, `valve_hot_water`=1, `pre(machine_state)`=2, `pre(need_grounds)`=0) | `service_state`=1 | 확인 필요 |
| service-S58 | 에스프레소 버튼 눌림, 온수 밸브 열림, 직전 주기에 상태 준비, 직전 주기에 찌꺼기통 비우기 표시 꺼짐, 직전 주기에 기억하는 에스프레소 버튼 값 안 눌림 → 온수/스팀 상태 온수 나오는 중 (`btn_espresso`=1, `valve_hot_water`=1, `pre(machine_state)`=2, `pre(need_grounds)`=0, `pre(espresso_seen)`=0) | `service_state`=1 | 확인 필요 |
| service-S59 | 에스프레소 버튼 눌림, 찌꺼기통 끼워짐, 온수 밸브 열림, 직전 주기에 상태 준비, 직전 주기에 기억하는 에스프레소 버튼 값 안 눌림, 직전 주기에 찌꺼기통이 빠져 있던 시간 4.999초 → 온수/스팀 상태 온수 나오는 중 (`btn_espresso`=1, `grounds_present`=1, `valve_hot_water`=1, `pre(machine_state)`=2, `pre(espresso_seen)`=0, `pre(grounds_out_ms)`=4999) | `service_state`=1 | 확인 필요 |
| service-S60 | 온수 버튼 눌림, 단계 원위치 대기, 쌓인 잔 수 9, 직전 주기에 상태 준비, 직전 주기에 기억하는 온수 버튼 값 안 눌림 → 온수/스팀 상태 없음 (`btn_hot_water`=1, `phase`=WaitHome, `grounds_count`=9, `pre(machine_state)`=2, `pre(hot_water_seen)`=0) | `service_state`=0 | 확인 필요 |
| service-S86 | 온수 버튼 눌림, 단계 원위치 대기, 직전 주기에 기억하는 온수 버튼 값 안 눌림, 직전 주기에 쌓인 잔 수 10 → 온수/스팀 상태 없음 (`btn_hot_water`=1, `phase`=WaitHome, `pre(hot_water_seen)`=0, `pre(grounds_count)`=10) | `service_state`=0 | 확인 필요 |
| service-S87 | 전원 버튼 안 눌림, 보일러 0.0℃, 원위치 스위치 0, 온수 버튼 눌림, 물통 끼워짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참 아님, 찌꺼기통 빠짐, 직전 주기에 상태 준비, 직전 주기에 유닛 모터 정지, 직전 주기에 기억하는 온수 버튼 값 안 눌림 → 온수/스팀 상태 없음 (`btn_power`=0, `boiler_temp_dc`=0, `unit_at_home`=0, `btn_hot_water`=1, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `grounds_present`=0, `pre(machine_state)`=2, `pre(unit_motor)`=0, `pre(hot_water_seen)`=0) | `service_state`=0 | 확인 필요 |
| service-S127 | 에스프레소 버튼 안 눌림, 온수 버튼 안 눌림, 물통 끼워짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참 아님, 찌꺼기통 끼워짐, 상태 동작 중, 직전 주기에 상태 준비, 직전 주기에 찌꺼기통 비우기 표시 꺼짐, 직전 주기에 기억하는 에스프레소 버튼 값 안 눌림, 직전 주기에 기억하는 온수 버튼 값 안 눌림, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 온수/스팀 상태 스팀 데우는 중 (`btn_espresso`=0, `btn_hot_water`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `machine_state`=3, `pre(machine_state)`=2, `pre(need_grounds)`=0, `pre(espresso_seen)`=0, `pre(hot_water_seen)`=0, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `service_state`=2 | 확인 필요 |
| service-S147 | 에스프레소 버튼 눌림, 온수 버튼 눌림, 물통 끼워짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참 아님, 찌꺼기통 끼워짐, 상태 동작 중, 직전 주기에 상태 준비, 직전 주기에 찌꺼기통 비우기 표시 꺼짐, 직전 주기에 기억하는 에스프레소 버튼 값 눌림, 직전 주기에 기억하는 온수 버튼 값 눌림, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 온수/스팀 상태 스팀 데우는 중 (`btn_espresso`=1, `btn_hot_water`=1, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `machine_state`=3, `pre(machine_state)`=2, `pre(need_grounds)`=0, `pre(espresso_seen)`=1, `pre(hot_water_seen)`=1, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `service_state`=2 | 확인 필요 |
| service-S156 | 온수 버튼 눌림, 물통 빠짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참 아님, 상태 동작 중, 직전 주기에 상태 준비, 직전 주기에 기억하는 온수 버튼 값 안 눌림, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 온수/스팀 상태 스팀 데우는 중 (`btn_hot_water`=1, `tank_present`=0, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `machine_state`=3, `pre(machine_state)`=2, `pre(hot_water_seen)`=0, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `service_state`=2 | 확인 필요 |
| service-S159 | 온수 버튼 눌림, 물통 끼워짐, 남은 물 99mL, 물받이 끼워짐, 물받이 가득 참 아님, 상태 동작 중, 직전 주기에 상태 준비, 직전 주기에 기억하는 온수 버튼 값 안 눌림, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 온수/스팀 상태 스팀 데우는 중 (`btn_hot_water`=1, `tank_present`=1, `tank_level_ml`=99, `tray_present`=1, `tray_full`=0, `machine_state`=3, `pre(machine_state)`=2, `pre(hot_water_seen)`=0, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `service_state`=2 | 확인 필요 |
| service-S168 | 온수 버튼 눌림, 물통 끼워짐, 남은 물 100mL, 물받이 빠짐, 물받이 가득 참 아님, 상태 동작 중, 직전 주기에 상태 준비, 직전 주기에 기억하는 온수 버튼 값 안 눌림, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 온수/스팀 상태 스팀 데우는 중 (`btn_hot_water`=1, `tank_present`=1, `tank_level_ml`=100, `tray_present`=0, `tray_full`=0, `machine_state`=3, `pre(machine_state)`=2, `pre(hot_water_seen)`=0, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `service_state`=2 | 확인 필요 |
| service-S170 | 온수 버튼 눌림, 물통 끼워짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참 맞음, 상태 동작 중, 직전 주기에 상태 준비, 직전 주기에 기억하는 온수 버튼 값 안 눌림, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 온수/스팀 상태 스팀 데우는 중 (`btn_hot_water`=1, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=1, `machine_state`=3, `pre(machine_state)`=2, `pre(hot_water_seen)`=0, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `service_state`=2 | 확인 필요 |
| service-S171 | 에스프레소 버튼 눌림, 온수 버튼 안 눌림, 물통 끼워짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참 아님, 찌꺼기통 빠짐, 상태 동작 중, 직전 주기에 상태 준비, 직전 주기에 찌꺼기통 비우기 표시 꺼짐, 직전 주기에 기억하는 에스프레소 버튼 값 안 눌림, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 온수/스팀 상태 스팀 데우는 중 (`btn_espresso`=1, `btn_hot_water`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `grounds_present`=0, `machine_state`=3, `pre(machine_state)`=2, `pre(need_grounds)`=0, `pre(espresso_seen)`=0, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `service_state`=2 | 확인 필요 |
| service-S172 | 에스프레소 버튼 눌림, 찌꺼기통 끼워짐, 상태 동작 중, 온수 밸브 닫힘, 물 보충 표시 꺼짐, 물받이 표시 꺼짐, 단계 만들지 않음, 직전 주기에 상태 준비, 직전 주기에 기억하는 에스프레소 버튼 값 안 눌림, 직전 주기에 찌꺼기통이 빠져 있던 시간 4.999초, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 온수/스팀 상태 스팀 데우는 중 (`btn_espresso`=1, `grounds_present`=1, `machine_state`=3, `valve_hot_water`=0, `need_water`=0, `need_tray`=0, `phase`=Idle, `pre(machine_state)`=2, `pre(espresso_seen)`=0, `pre(grounds_out_ms)`=4999, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `service_state`=2 | 확인 필요 |
| service-S173 | 온수 버튼 안 눌림, 스팀 버튼 눌림, 단계 원위치 대기, 쌓인 잔 수 9, 직전 주기에 상태 준비, 직전 주기에 기억하는 스팀 버튼 값 안 눌림 → 온수/스팀 상태 없음 (`btn_hot_water`=0, `btn_steam`=1, `phase`=WaitHome, `grounds_count`=9, `pre(machine_state)`=2, `pre(steam_seen)`=0) | `service_state`=0 | 확인 필요 |
| service-S174 | 온수 버튼 안 눌림, 스팀 버튼 눌림, 단계 원위치 대기, 직전 주기에 기억하는 스팀 버튼 값 안 눌림, 직전 주기에 쌓인 잔 수 10 → 온수/스팀 상태 없음 (`btn_hot_water`=0, `btn_steam`=1, `phase`=WaitHome, `pre(steam_seen)`=0, `pre(grounds_count)`=10) | `service_state`=0 | 확인 필요 |
| service-S175 | 전원 버튼 눌림, 보일러 93.1℃, 이번 주기 유량 1.0mL, 원위치 스위치 0, 온수 버튼 안 눌림, 물통 끼워짐, 물받이 끼워짐, 물받이 가득 참 맞음, 직전 주기에 유닛 모터 정지, 직전 주기에 온수/스팀 상태 온수 나오는 중, 직전 주기에 기억하는 전원 버튼 값 안 눌림, 직전 주기에 온수/스팀 상태가 된 지 0.1초, 직전 주기에 내보낸 온수 10.0mL, 직전 주기에 헹굼과 관계없음, 켠 뒤로 커피를 뽑지 않음 → 상태 꺼짐, 온수/스팀 상태 없음, 물받이 표시 꺼짐 (`btn_power`=1, `boiler_temp_dc`=931, `flow_dml`=10, `unit_at_home`=0, `btn_hot_water`=0, `tank_present`=1, `tray_present`=1, `tray_full`=1, `pre(unit_motor)`=0, `pre(service_state)`=1, `pre(power_seen)`=0, `pre(service_ms)`=100, `pre(hot_water_dml)`=100, `pre(rinse)`=NoRinse, `pre(coffee_made)`=0) | `machine_state`=0, `service_state`=0, `need_tray`=0 | 확인 필요 |
| service-S176 | 전원 버튼 안 눌림, 보일러 0.0℃, 이번 주기 유량 1.0mL, 원위치 스위치 0, 온수 버튼 안 눌림, 물통 끼워짐, 물받이 끼워짐, 직전 주기에 유닛 모터 정지, 직전 주기에 온수/스팀 상태 온수 나오는 중, 직전 주기에 온수/스팀 상태가 된 지 0.1초, 직전 주기에 내보낸 온수 10.0mL → 온수/스팀 상태 없음 (`btn_power`=0, `boiler_temp_dc`=0, `flow_dml`=10, `unit_at_home`=0, `btn_hot_water`=0, `tank_present`=1, `tray_present`=1, `pre(unit_motor)`=0, `pre(service_state)`=1, `pre(service_ms)`=100, `pre(hot_water_dml)`=100) | `service_state`=0 | 확인 필요 |
| service-S179 | 전원 버튼 안 눌림, 보일러 109.9℃, 이번 주기 유량 1.0mL, 원위치 스위치 1, 압착 위치 스위치 1, 온수 버튼 안 눌림, 물통 끼워짐, 물받이 끼워짐, 직전 주기에 온수/스팀 상태 온수 나오는 중, 직전 주기에 온수/스팀 상태가 된 지 0.1초, 직전 주기에 내보낸 온수 10.0mL → 온수/스팀 상태 없음 (`btn_power`=0, `boiler_temp_dc`=1099, `flow_dml`=10, `unit_at_home`=1, `unit_at_press`=1, `btn_hot_water`=0, `tank_present`=1, `tray_present`=1, `pre(service_state)`=1, `pre(service_ms)`=100, `pre(hot_water_dml)`=100) | `service_state`=0 | 확인 필요 |
| service-S180 | 보일러 92.0℃, 이번 주기 유량 1.0mL, 물통 끼워짐, 물받이 끼워짐, 히터 켜짐, 온수 밸브 닫힘, 직전 주기에 온수/스팀 상태 온수 나오는 중, 직전 주기에 온수/스팀 상태가 된 지 0.1초, 직전 주기에 내보낸 온수 10.0mL, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음, 직전 주기에 취소한 커피의 유닛 복귀를 기다림 아님 → 상태 준비, 온수/스팀 상태 없음 (`boiler_temp_dc`=920, `flow_dml`=10, `tank_present`=1, `tray_present`=1, `heater_on`=1, `valve_hot_water`=0, `pre(service_state)`=1, `pre(service_ms)`=100, `pre(hot_water_dml)`=100, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0, `pre(return_wait)`=0) | `machine_state`=2, `service_state`=0 | 확인 필요 |
| service-S181 | 보일러 92.0℃, 이번 주기 유량 1.0mL, 온수 버튼 안 눌림, 물통 끼워짐, 물받이 끼워짐, 히터 켜짐, 직전 주기에 온수/스팀 상태 온수 나오는 중, 직전 주기에 온수/스팀 상태가 된 지 119.9초, 직전 주기에 내보낸 온수 10.0mL, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음, 직전 주기에 취소한 커피의 유닛 복귀를 기다림 아님 → 상태 준비, 온수/스팀 상태 없음 (`boiler_temp_dc`=920, `flow_dml`=10, `btn_hot_water`=0, `tank_present`=1, `tray_present`=1, `heater_on`=1, `pre(service_state)`=1, `pre(service_ms)`=119900, `pre(hot_water_dml)`=100, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0, `pre(return_wait)`=0) | `machine_state`=2, `service_state`=0 | 확인 필요 |
| service-S183 | 보일러 92.0℃, 이번 주기 유량 1.0mL, 온수 버튼 안 눌림, 물받이 끼워짐, 히터 켜짐, 온수 밸브 닫힘, 직전 주기에 온수/스팀 상태 온수 나오는 중, 직전 주기에 온수/스팀 상태가 된 지 0.1초, 직전 주기에 내보낸 온수 10.0mL, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음, 직전 주기에 취소한 커피의 유닛 복귀를 기다림 아님 → 상태 준비, 온수/스팀 상태 없음 (`boiler_temp_dc`=920, `flow_dml`=10, `btn_hot_water`=0, `tray_present`=1, `heater_on`=1, `valve_hot_water`=0, `pre(service_state)`=1, `pre(service_ms)`=100, `pre(hot_water_dml)`=100, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0, `pre(return_wait)`=0) | `machine_state`=2, `service_state`=0 | 확인 필요 |
| service-S184 | 보일러 92.0℃, 이번 주기 유량 1.0mL, 온수 버튼 안 눌림, 물통 끼워짐, 히터 켜짐, 온수 밸브 닫힘, 직전 주기에 온수/스팀 상태 온수 나오는 중, 직전 주기에 온수/스팀 상태가 된 지 0.1초, 직전 주기에 내보낸 온수 10.0mL, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음, 직전 주기에 취소한 커피의 유닛 복귀를 기다림 아님 → 상태 준비, 온수/스팀 상태 없음 (`boiler_temp_dc`=920, `flow_dml`=10, `btn_hot_water`=0, `tank_present`=1, `heater_on`=1, `valve_hot_water`=0, `pre(service_state)`=1, `pre(service_ms)`=100, `pre(hot_water_dml)`=100, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0, `pre(return_wait)`=0) | `machine_state`=2, `service_state`=0 | 확인 필요 |
| service-S185 | 보일러 92.0℃, 온수/스팀 상태 스팀 준비, 직전 주기에 온수/스팀 상태가 된 지 179.899초 → 상태 동작 중 (`boiler_temp_dc`=920, `service_state`=3, `pre(service_ms)`=179899) | `machine_state`=3 | 확인 필요 |
| service-S186 | 보일러 87.9℃, 이번 주기 유량 1.0mL, 온수 버튼 안 눌림, 물통 끼워짐, 물받이 끼워짐, 히터 켜짐, 직전 주기에 온수/스팀 상태 온수 나오는 중, 직전 주기에 온수/스팀 상태가 된 지 0.1초, 직전 주기에 내보낸 온수 199.0mL, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 상태 예열 중 (`boiler_temp_dc`=879, `flow_dml`=10, `btn_hot_water`=0, `tank_present`=1, `tray_present`=1, `heater_on`=1, `pre(service_state)`=1, `pre(service_ms)`=100, `pre(hot_water_dml)`=1990, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `machine_state`=1 | 확인 필요 |
| service-S187 | 보일러 87.9℃, 이번 주기 유량 1.0mL, 물통 끼워짐, 물받이 끼워짐, 히터 켜짐, 온수/스팀 상태 없음, 직전 주기에 온수/스팀 상태 온수 나오는 중, 직전 주기에 온수/스팀 상태가 된 지 0.1초, 직전 주기에 내보낸 온수 10.0mL, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 상태 예열 중 (`boiler_temp_dc`=879, `flow_dml`=10, `tank_present`=1, `tray_present`=1, `heater_on`=1, `service_state`=0, `pre(service_state)`=1, `pre(service_ms)`=100, `pre(hot_water_dml)`=100, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `machine_state`=1 | 확인 필요 |
| service-S189 | 보일러 87.9℃, 이번 주기 유량 1.0mL, 온수 버튼 안 눌림, 물통 빠짐, 물받이 끼워짐, 히터 켜짐, 직전 주기에 온수/스팀 상태 온수 나오는 중, 직전 주기에 온수/스팀 상태가 된 지 0.1초, 직전 주기에 내보낸 온수 10.0mL, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 상태 예열 중 (`boiler_temp_dc`=879, `flow_dml`=10, `btn_hot_water`=0, `tank_present`=0, `tray_present`=1, `heater_on`=1, `pre(service_state)`=1, `pre(service_ms)`=100, `pre(hot_water_dml)`=100, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `machine_state`=1 | 확인 필요 |
| service-S190 | 보일러 87.9℃, 이번 주기 유량 1.0mL, 온수 버튼 안 눌림, 물통 끼워짐, 물받이 빠짐, 히터 켜짐, 직전 주기에 온수/스팀 상태 온수 나오는 중, 직전 주기에 온수/스팀 상태가 된 지 0.1초, 직전 주기에 내보낸 온수 10.0mL, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 상태 예열 중 (`boiler_temp_dc`=879, `flow_dml`=10, `btn_hot_water`=0, `tank_present`=1, `tray_present`=0, `heater_on`=1, `pre(service_state)`=1, `pre(service_ms)`=100, `pre(hot_water_dml)`=100, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `machine_state`=1 | 확인 필요 |
| service-S195 | 물통 끼워짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참 아님, 스팀 밸브 열림 → 온수/스팀 상태 스팀 분출 중, 식히는 물 안 흘림, 식히는 물이 안 나온다고 판단함 아님 (`tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `valve_steam`=1) | `service_state`=4, `flush_on`=0 | 확인 필요 |
| service-S197 | 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참 아님, 상태 동작 중, 온수 밸브 닫힘, 직전 주기에 온수/스팀 상태 스팀 데우는 중, 직전 주기에 온수/스팀 상태가 된 지 299.9초 → 온수/스팀 상태 식히는 중, 식히는 물 안 흘림, 식히는 물이 안 나온다고 판단함 아님 (`tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `machine_state`=3, `valve_hot_water`=0, `pre(service_state)`=2, `pre(service_ms)`=299900) | `service_state`=5, `flush_on`=0 | 확인 필요 |
| service-S198 | 물통 끼워짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참 아님, 상태 동작 중, 직전 주기에 온수/스팀 상태 스팀 데우는 중, 직전 주기에 온수/스팀 상태가 된 지 299.9초 → 온수/스팀 상태 식히는 중, 식히는 물 흘림, 식히는 물이 안 나온다고 판단함 아님 (`tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `machine_state`=3, `pre(service_state)`=2, `pre(service_ms)`=299900) | `service_state`=5, `flush_on`=1 | 확인 필요 |
| service-S200 | 물통 끼워짐, 남은 물 100mL, 물받이 가득 참 아님, 상태 동작 중, 온수 밸브 닫힘, 직전 주기에 온수/스팀 상태 스팀 데우는 중, 직전 주기에 온수/스팀 상태가 된 지 299.9초 → 온수/스팀 상태 식히는 중, 식히는 물 안 흘림, 식히는 물이 안 나온다고 판단함 아님 (`tank_present`=1, `tank_level_ml`=100, `tray_full`=0, `machine_state`=3, `valve_hot_water`=0, `pre(service_state)`=2, `pre(service_ms)`=299900) | `service_state`=5, `flush_on`=0 | 확인 필요 |
| service-S201 | 물통 끼워짐, 남은 물 100mL, 물받이 끼워짐, 상태 동작 중, 온수 밸브 닫힘, 직전 주기에 온수/스팀 상태 스팀 데우는 중, 직전 주기에 온수/스팀 상태가 된 지 299.9초 → 온수/스팀 상태 식히는 중, 식히는 물 안 흘림, 식히는 물이 안 나온다고 판단함 아님 (`tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `machine_state`=3, `valve_hot_water`=0, `pre(service_state)`=2, `pre(service_ms)`=299900) | `service_state`=5, `flush_on`=0 | 확인 필요 |
| service-S202 | 식히는 물 흘림, 직전 주기에 온수/스팀 상태 스팀 분출 중, 직전 주기에 식히는 물이 안 나온다고 판단함 맞음 → 온수/스팀 상태 식히는 중, 식히는 물이 안 나온다고 판단함 아님 (`flush_on`=1, `pre(service_state)`=4) | `service_state`=5 | 확인 필요 |
| service-S1001 | 보일러 109.9℃, 온수 버튼 눌림, 물통 끼워짐, 남은 물 99mL, 물받이 끼워짐, 물받이 가득 참 아님, 찌꺼기통 빠짐, 히터 켜짐, 직전에 기기 준비, 직전에 기억하는 온수 버튼 값 안 눌림 → 온수/스팀 상태 스팀 데우는 중 (`boiler_temp_dc`=1099, `btn_hot_water`=1, `tank_present`=1, `tank_level_ml`=99, `tray_present`=1, `tray_full`=0, `grounds_present`=0, `heater_on`=1, `pre(machine_state)`=2, `pre(hot_water_seen)`=0) | `service_state`=2 | 확인 필요 |
| service-S1002 | 온수 버튼 눌림, 남은 물 100mL, 단계 원위치 대기, 직전에 단계 만들지 않음, 직전에 기억하는 온수 버튼 값 안 눌림 → 온수/스팀 상태 없음 (`btn_hot_water`=1, `tank_level_ml`=100, `phase`=WaitHome, `pre(phase)`=Idle, `pre(hot_water_seen)`=0) | `service_state`=0 | 확인 필요 |
| service-S1003 | 남은 물 160mL, 찌꺼기통 끼워짐, 2잔 스위치 꺼짐, 온수 밸브 열림, 식히는 물 안 흘림, 직전에 온수/스팀 상태 없음, 직전에 기억하는 아메리카노 버튼 값 안 눌림, 직전에 아메리카노 온수 없음, 직전에 쌓인 잔 수 5 → 온수/스팀 상태 온수 나오는 중 (`tank_level_ml`=160, `grounds_present`=1, `two_cup_sw`=0, `valve_hot_water`=1, `flush_on`=0, `pre(service_state)`=0, `pre(americano_seen)`=0, `pre(pour)`=NoPour, `pre(grounds_count)`=5) | `service_state`=1 | 확인 필요 |
| service-S1004 | 에스프레소 버튼 안 눌림, 온수 버튼 눌림, 남은 물 160mL, 단계 원위치 대기, 직전에 기기 준비, 직전에 기억하는 온수 버튼 값 안 눌림 → 온수/스팀 상태 없음 (`btn_espresso`=0, `btn_hot_water`=1, `tank_level_ml`=160, `phase`=WaitHome, `pre(machine_state)`=2, `pre(hot_water_seen)`=0) | `service_state`=0 | 확인 필요 |
| service-S1005 | 남은 물 161mL, 찌꺼기통 끼워짐, 아메리카노 버튼 눌림, 2잔 스위치 꺼짐, 온수 밸브 열림, 직전에 기기 준비, 직전에 찌꺼기통 비우기 표시 꺼짐 → 온수/스팀 상태 온수 나오는 중 (`tank_level_ml`=161, `grounds_present`=1, `btn_americano`=1, `two_cup_sw`=0, `valve_hot_water`=1, `pre(machine_state)`=2, `pre(need_grounds)`=0) | `service_state`=1 | 확인 필요 |
| service-S1006 | 남은 물 100mL, 찌꺼기통 끼워짐, 아메리카노 버튼 눌림, 온수 밸브 열림, 식히는 물 안 흘림, 직전에 온수/스팀 상태 없음, 직전에 기억하는 아메리카노 버튼 값 안 눌림, 직전에 아메리카노 온수 없음, 직전에 쌓인 잔 수 5 → 온수/스팀 상태 온수 나오는 중 (`tank_level_ml`=100, `grounds_present`=1, `btn_americano`=1, `valve_hot_water`=1, `flush_on`=0, `pre(service_state)`=0, `pre(americano_seen)`=0, `pre(pour)`=NoPour, `pre(grounds_count)`=5) | `service_state`=1 | 확인 필요 |
| service-S1007 | 남은 물 159mL, 찌꺼기통 끼워짐, 2잔 스위치 꺼짐, 온수 밸브 열림, 물 모자람 표시 남은 시간 5초, 직전에 쌓인 잔 수 5 → 온수/스팀 상태 온수 나오는 중 (`tank_level_ml`=159, `grounds_present`=1, `two_cup_sw`=0, `valve_hot_water`=1, `notice_ms`=5000, `pre(grounds_count)`=5) | `service_state`=1 | 확인 필요 |
| service-S1008 | 보일러 95.1℃, 압착 위치 스위치 0, 온수 버튼 눌림, 물통 끼워짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참 아님, 찌꺼기통 빠짐, 기기 꺼짐, 직전에 기기 준비, 직전에 모터 구동 0.1초, 직전에 기억하는 온수 버튼 값 안 눌림 → 온수/스팀 상태 없음 (`boiler_temp_dc`=951, `unit_at_press`=0, `btn_hot_water`=1, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `grounds_present`=0, `machine_state`=0, `pre(machine_state)`=2, `pre(move_ms)`=100, `pre(hot_water_seen)`=0) | `service_state`=0 | 확인 필요 |
| service-S1010 | 전원 버튼 안 눌림, 보일러 95.1℃, 원위치 스위치 1, 압착 위치 스위치 1, 온수 버튼 눌림, 물통 끼워짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참 아님, 찌꺼기통 빠짐, 직전에 기기 준비, 직전에 기억하는 온수 버튼 값 안 눌림 → 온수/스팀 상태 없음 (`btn_power`=0, `boiler_temp_dc`=951, `unit_at_home`=1, `unit_at_press`=1, `btn_hot_water`=1, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `grounds_present`=0, `pre(machine_state)`=2, `pre(hot_water_seen)`=0) | `service_state`=0 | 확인 필요 |
| service-S1011 | 펌프 켜짐, 추출 밸브 닫힘, 직전에 기기 동작 중, 직전에 온수/스팀 상태 없음 → 온수 밸브 열림, 온수/스팀 상태 없음, 아메리카노 온수 내보내는 중, 식히는 물 안 흘림 (`pump_on`=1, `valve_brew`=0, `pre(machine_state)`=3, `pre(service_state)`=0) | `valve_hot_water`=1, `service_state`=0, `pour`=Pour, `flush_on`=0 | 확인 필요 |
| service-S1012 | 물통 끼워짐, 물받이 빠짐, 찌꺼기통 끼워짐, 단계 원위치로 복귀, 직전에 아메리카노 온수 추출 끝나기를 기다림 → 온수 밸브 닫힘, 온수/스팀 상태 없음, 아메리카노 온수 내보내는 중, 식히는 물 안 흘림 (`tank_present`=1, `tray_present`=0, `grounds_present`=1, `phase`=Return, `pre(pour)`=Wait) | `valve_hot_water`=0, `service_state`=0, `pour`=Pour, `flush_on`=0 | 확인 필요 |
| service-S1013 | 물통 끼워짐, 펌프 꺼짐, 물받이 표시 꺼짐, 단계 원위치로 복귀, 직전에 아메리카노 온수 추출 끝나기를 기다림 → 온수 밸브 닫힘, 온수/스팀 상태 없음, 아메리카노 온수 내보내는 중, 식히는 물 안 흘림 (`tank_present`=1, `pump_on`=0, `need_tray`=0, `phase`=Return, `pre(pour)`=Wait) | `valve_hot_water`=0, `service_state`=0, `pour`=Pour, `flush_on`=0 | 확인 필요 |
| service-S1014 | 원위치 스위치 0, 온수 버튼 안 눌림, 스팀 버튼 눌림, 남은 물 100mL, 아메리카노 버튼 눌림, 만드는 음료 에스프레소, 직전에 단계 만들지 않음, 직전에 기억하는 스팀 버튼 값 안 눌림, 직전에 기억하는 아메리카노 버튼 값 안 눌림, 직전에 쌓인 잔 수 9, 직전에 찌꺼기통이 빠져 있던 시간 0.1초 → 온수/스팀 상태 없음, 단계 원위치 대기 (`unit_at_home`=0, `btn_hot_water`=0, `btn_steam`=1, `tank_level_ml`=100, `btn_americano`=1, `drink_type`=1, `pre(phase)`=Idle, `pre(steam_seen)`=0, `pre(americano_seen)`=0, `pre(grounds_count)`=9, `pre(grounds_out_ms)`=100) | `service_state`=0, `phase`=WaitHome | 확인 필요 |
| service-S1015 | 에스프레소 버튼 안 눌림, 물통 끼워짐, 남은 물 160mL, 아메리카노 버튼 안 눌림, 2잔 스위치 꺼짐, 기기 동작 중, 온수 밸브 닫힘, 물받이 표시 꺼짐, 찌꺼기통이 빠져 있던 시간 0초, 직전에 기기 준비, 직전에 기억하는 아메리카노 버튼 값 안 눌림, 직전에 쌓인 잔 수 5, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 온수/스팀 상태 스팀 데우는 중 (`btn_espresso`=0, `tank_present`=1, `tank_level_ml`=160, `btn_americano`=0, `two_cup_sw`=0, `machine_state`=3, `valve_hot_water`=0, `need_tray`=0, `grounds_out_ms`=0, `pre(machine_state)`=2, `pre(americano_seen)`=0, `pre(grounds_count)`=5, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `service_state`=2 | 확인 필요 |
| service-S1016 | 원위치 스위치 0, 온수 버튼 안 눌림, 스팀 버튼 눌림, 남은 물 160mL, 아메리카노 온수 추출 끝나기를 기다림, 직전에 기억하는 스팀 버튼 값 안 눌림, 직전에 쌓인 잔 수 10 → 온수/스팀 상태 없음, 단계 원위치 대기 (`unit_at_home`=0, `btn_hot_water`=0, `btn_steam`=1, `tank_level_ml`=160, `pour`=Wait, `pre(steam_seen)`=0, `pre(grounds_count)`=10) | `service_state`=0, `phase`=WaitHome | 확인 필요 |
| service-S1017 | 보일러 93.0℃, 물통 끼워짐, 남은 물 160mL, 아메리카노 버튼 눌림, 2잔 스위치 꺼짐, 히터 켜짐, 물받이 표시 꺼짐, 찌꺼기통이 빠져 있던 시간 0초, 직전에 기기 준비, 직전에 쌓인 잔 수 5 → 온수/스팀 상태 스팀 데우는 중 (`boiler_temp_dc`=930, `tank_present`=1, `tank_level_ml`=160, `btn_americano`=1, `two_cup_sw`=0, `heater_on`=1, `need_tray`=0, `grounds_out_ms`=0, `pre(machine_state)`=2, `pre(grounds_count)`=5) | `service_state`=2 | 확인 필요 |
| service-S1018 | 온수 버튼 안 눌림, 스팀 버튼 눌림, 남은 물 100mL, 물받이 표시 꺼짐, 물 모자람 표시 남은 시간 5초, 찌꺼기통이 빠져 있던 시간 0초, 직전에 기억하는 에스프레소 버튼 값 안 눌림, 직전에 기억하는 스팀 버튼 값 안 눌림, 직전에 쌓인 잔 수 5, 직전 주기에 건너뛴 켤 때 헹굼이 남음 아님 → 온수/스팀 상태 스팀 데우는 중, 단계 만들지 않음 (`btn_hot_water`=0, `btn_steam`=1, `tank_level_ml`=100, `need_tray`=0, `notice_ms`=5000, `grounds_out_ms`=0, `pre(espresso_seen)`=0, `pre(steam_seen)`=0, `pre(grounds_count)`=5, `pre(rinse_owed)`=0) | `service_state`=2, `phase`=Idle | 확인 필요 |
| service-S1019 | 에스프레소 버튼 눌림, 온수 버튼 안 눌림, 남은 물 159mL, 2잔 스위치 꺼짐, 기기 동작 중, 물받이 표시 꺼짐, 물 모자람 표시 남은 시간 5초, 찌꺼기통이 빠져 있던 시간 0초, 직전에 쌓인 잔 수 5 → 온수/스팀 상태 스팀 데우는 중, 단계 만들지 않음 (`btn_espresso`=1, `btn_hot_water`=0, `tank_level_ml`=159, `two_cup_sw`=0, `machine_state`=3, `need_tray`=0, `notice_ms`=5000, `grounds_out_ms`=0, `pre(grounds_count)`=5) | `service_state`=2, `phase`=Idle | 확인 필요 |
| service-S1020 | 에스프레소 버튼 안 눌림, 보일러 87.9℃, 압착 위치 스위치 0, 스팀 버튼 눌림, 물통 빠짐, 아메리카노 버튼 안 눌림, 기기 꺼짐, 직전에 기기 준비, 직전에 모터 구동 0.1초, 직전에 기억하는 에스프레소 버튼 값 안 눌림, 직전에 기억하는 스팀 버튼 값 안 눌림, 직전에 기억하는 아메리카노 버튼 값 안 눌림 → 온수/스팀 상태 없음, 단계 만들지 않음 (`btn_espresso`=0, `boiler_temp_dc`=879, `unit_at_press`=0, `btn_steam`=1, `tank_present`=0, `btn_americano`=0, `machine_state`=0, `pre(machine_state)`=2, `pre(move_ms)`=100, `pre(espresso_seen)`=0, `pre(steam_seen)`=0, `pre(americano_seen)`=0) | `service_state`=0, `phase`=Idle | 확인 필요 |
| service-S1021 | 전원 버튼 안 눌림, 보일러 0.0℃, 압착 위치 스위치 0, 스팀 버튼 눌림, 물통 빠짐, 아메리카노 버튼 눌림, 직전에 기기 준비, 직전에 모터 구동 0.1초, 직전에 기억하는 스팀 버튼 값 안 눌림, 직전에 기억하는 아메리카노 버튼 값 눌림 → 온수/스팀 상태 없음, 단계 만들지 않음 (`btn_power`=0, `boiler_temp_dc`=0, `unit_at_press`=0, `btn_steam`=1, `tank_present`=0, `btn_americano`=1, `pre(machine_state)`=2, `pre(move_ms)`=100, `pre(steam_seen)`=0, `pre(americano_seen)`=1) | `service_state`=0, `phase`=Idle | 확인 필요 |
| service-S1024 | 전원 버튼 안 눌림, 보일러 109.9℃, 원위치 스위치 1, 압착 위치 스위치 1, 스팀 버튼 눌림, 물통 끼워짐, 남은 물 160mL, 물받이 빠짐, 물받이 가득 참 아님, 아메리카노 버튼 눌림, 2잔 스위치 꺼짐, 찌꺼기통이 빠져 있던 시간 0초, 직전에 기기 준비, 직전에 기억하는 스팀 버튼 값 안 눌림, 직전에 기억하는 아메리카노 버튼 값 안 눌림, 직전에 쌓인 잔 수 5 → 온수/스팀 상태 없음, 단계 만들지 않음 (`btn_power`=0, `boiler_temp_dc`=1099, `unit_at_home`=1, `unit_at_press`=1, `btn_steam`=1, `tank_present`=1, `tank_level_ml`=160, `tray_present`=0, `tray_full`=0, `btn_americano`=1, `two_cup_sw`=0, `grounds_out_ms`=0, `pre(machine_state)`=2, `pre(steam_seen)`=0, `pre(americano_seen)`=0, `pre(grounds_count)`=5) | `service_state`=0, `phase`=Idle | 확인 필요 |
| service-S1025 | 보일러 109.9℃, 이번 주기 유량 1.0mL, 온수 버튼 안 눌림, 물통 끼워짐, 물받이 끼워짐, 물 보충 표시 켜짐, 직전에 온수/스팀 상태 온수 나오는 중, 직전에 온수/스팀 상태가 된 지 0.1초, 직전에 내보낸 온수 199.0mL, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음, 직전 주기에 취소한 커피의 유닛 복귀를 기다림 아님 → 기기 준비 (`boiler_temp_dc`=1099, `flow_dml`=10, `btn_hot_water`=0, `tank_present`=1, `tray_present`=1, `need_water`=1, `pre(service_state)`=1, `pre(service_ms)`=100, `pre(hot_water_dml)`=1990, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0, `pre(return_wait)`=0) | `machine_state`=2 | 확인 필요 |
| service-S203 | 이번 주기에 전원 버튼 눌림, 물통 빠짐, 커피 단계는 원위치 복귀, 직전 주기에 커피 단계는 원위치 복귀, 전원 버튼 안 눌려 있었음, 켠 뒤로 커피를 뽑지 않음 → 상태 동작 중 (`btn_power`=1, `tank_present`=0, `phase`=Return, `pre(phase)`=Return, `pre(power_seen)`=0, `pre(coffee_made)`=0) | `machine_state`=3 | 확인 필요 |
| service-S204 | 이번 주기에 보일러 0.2℃, 원위치 스위치 1, 압착 위치 스위치 0, 물통 끼워짐, 물 100mL, 물받이 끼워짐, 물받이 가득 차지 않음, 추출 밸브 닫힘, 직전 주기에 헹굼 단계는 끄기 전에 식히는 중, 켠 뒤로 커피를 뽑지 않음 → 상태 꺼짐, 온수/스팀 상태 없음, 헹굼 단계는 관계없음 (`boiler_temp_dc`=2, `unit_at_home`=1, `unit_at_press`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `valve_brew`=0, `pre(rinse)`=OffCool, `pre(coffee_made)`=0) | `machine_state`=0, `service_state`=0, `rinse`=NoRinse | 확인 필요 |
| service-S206 | 이번 주기에 전원 버튼 안 눌림, 보일러 94.9℃, 원위치 스위치 1, 압착 위치 스위치 1, 스팀 버튼 안 눌림, 직전 주기에 온수/스팀 상태 식히는 중, 헹굼 단계는 관계없음 → 상태 꺼짐 (`btn_power`=0, `boiler_temp_dc`=949, `unit_at_home`=1, `unit_at_press`=1, `btn_steam`=0, `pre(service_state)`=5, `pre(rinse)`=NoRinse) | `machine_state`=0 | 확인 필요 |
| service-S207 | 이번 주기에 전원 버튼 안 눌림, 보일러 87.9℃, 스팀 버튼 안 눌림, 헹굼 단계는 끄기 전에 기다리는 중, 직전 주기에 온수/스팀 상태 식히는 중 → 상태 동작 중 (`btn_power`=0, `boiler_temp_dc`=879, `btn_steam`=0, `rinse`=OffWait, `pre(service_state)`=5) | `machine_state`=3 | 확인 필요 |
| service-S210 | 이번 주기에 전원 버튼 안 눌림, 보일러 0.1℃, 원위치 스위치 1, 압착 위치 스위치 1, 스팀 버튼 안 눌림, 직전 주기에 온수/스팀 상태 식히는 중, 헹굼 단계는 관계없음 → 상태 꺼짐 (`btn_power`=0, `boiler_temp_dc`=1, `unit_at_home`=1, `unit_at_press`=1, `btn_steam`=0, `pre(service_state)`=5, `pre(rinse)`=NoRinse) | `machine_state`=0 | 확인 필요 |
| service-S213 | 이번 주기에 스팀 버튼 안 눌림, 상태 동작 중, 헹굼 단계는 관계없음, 직전 주기에 온수/스팀 상태 스팀 분출 중, 온수/스팀 상태가 된 지 119.9초 → 온수/스팀 상태 식히는 중 (`btn_steam`=0, `machine_state`=3, `rinse`=NoRinse, `pre(service_state)`=4, `pre(service_ms)`=119900) | `service_state`=5 | 확인 필요 |
| service-S216 | 이번 주기에 전원 버튼 안 눌림, 보일러 0.0℃, 이번 주기 유량 1.0mL, 압착 위치 스위치 0, 스팀 버튼 눌림, 직전 주기에 유닛 모터 정지, 온수/스팀 상태 식히는 중, 스팀 버튼 안 눌려 있었음, 식히는 물 정상, 헹굼 단계는 관계없음 → 온수/스팀 상태 없음 (`btn_power`=0, `boiler_temp_dc`=0, `flow_dml`=10, `unit_at_press`=0, `btn_steam`=1, `pre(unit_motor)`=0, `pre(service_state)`=5, `pre(steam_seen)`=0, `pre(rinse)`=NoRinse) | `service_state`=0 | 확인 필요 |
| service-S217 | 이번 주기에 전원 버튼 안 눌림, 보일러 150.0℃, 이번 주기 유량 1.0mL, 압착 위치 스위치 0, 스팀 버튼 눌림, 직전 주기에 유닛 모터 정지, 온수/스팀 상태 식히는 중, 스팀 버튼 안 눌려 있었음, 식히는 물 정상, 헹굼 단계는 관계없음 → 온수/스팀 상태 없음 (`btn_power`=0, `boiler_temp_dc`=1500, `flow_dml`=10, `unit_at_press`=0, `btn_steam`=1, `pre(unit_motor)`=0, `pre(service_state)`=5, `pre(steam_seen)`=0, `pre(rinse)`=NoRinse) | `service_state`=0 | 확인 필요 |
| service-S219 | 이번 주기에 전원 버튼 안 눌림, 보일러 149.9℃, 이번 주기 유량 1.0mL, 원위치 스위치 1, 압착 위치 스위치 1, 스팀 버튼 눌림, 직전 주기에 온수/스팀 상태 식히는 중, 스팀 버튼 안 눌려 있었음, 식히는 물 정상, 헹굼 단계는 관계없음 → 온수/스팀 상태 없음 (`btn_power`=0, `boiler_temp_dc`=1499, `flow_dml`=10, `unit_at_home`=1, `unit_at_press`=1, `btn_steam`=1, `pre(service_state)`=5, `pre(steam_seen)`=0, `pre(rinse)`=NoRinse) | `service_state`=0 | 확인 필요 |
| service-S220 | 이번 주기에 압착 위치 스위치 1, 상태 동작 중, 직전 주기에 상태 꺼짐 → 온수/스팀 상태 식히는 중 (`unit_at_press`=1, `machine_state`=3, `pre(machine_state)`=0) | `service_state`=5 | 확인 필요 |
| service-S221 | 이번 주기에 전원 버튼 눌림, 원위치 스위치 1, 상태 동작 중, 커피 단계는 만들지 않음, 헹굼 단계는 관계없음, 직전 주기에 전원 버튼 안 눌려 있었음 → 온수/스팀 상태 식히는 중 (`btn_power`=1, `unit_at_home`=1, `machine_state`=3, `phase`=Idle, `rinse`=NoRinse, `pre(power_seen)`=0) | `service_state`=5 | 확인 필요 |
| service-S6001 | 압착 위치 스위치 1, 남은 물 160mL, 2잔 스위치 꺼짐, 확인 버튼 눌림, 온수 밸브 열림, 식히는 물 멈춤, 찌꺼기통이 빠진 시간 0초, 직전 주기에 온수·스팀 상태 없음, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 기억한 전원 버튼 안 눌림, 직전 주기에 기억한 에스프레소 버튼 안 눌림, 직전 주기에 기억한 확인 버튼 안 눌림, 직전 주기에 기억한 아메리카노 버튼 안 눌림, 직전 주기에 쌓인 잔 수 5잔 → 온수·스팀 상태 온수 나오는 중, 고장 번호 없음 (`unit_at_press`=1, `tank_level_ml`=160, `two_cup_sw`=0, `btn_ack`=1, `valve_hot_water`=1, `flush_on`=0, `grounds_out_ms`=0, `pre(service_state)`=0, `pre(fault_code)`=4, `pre(power_seen)`=0, `pre(espresso_seen)`=0, `pre(ack_seen)`=0, `pre(americano_seen)`=0, `pre(grounds_count)`=5) | `service_state`=1, `fault_code`=0 | 확인 필요 |
| service-S6002 | 에스프레소 버튼 눌림, 남은 물 160mL, 아메리카노 버튼 눌림, 2잔 스위치 꺼짐, 확인 버튼 눌림, 히터 켜짐, 온수 밸브 열림, 아메리카노 온수 없음, 찌꺼기통이 빠진 시간 0초, 직전 주기에 온수·스팀 상태 없음, 직전 주기에 반대쪽으로 뺀 횟수 0번, 직전 주기에 기억한 확인 버튼 안 눌림, 직전 주기에 쌓인 잔 수 5잔 → 온수·스팀 상태 온수 나오는 중, 고장 번호 없음 (`btn_espresso`=1, `tank_level_ml`=160, `btn_americano`=1, `two_cup_sw`=0, `btn_ack`=1, `heater_on`=1, `valve_hot_water`=1, `pour`=NoPour, `grounds_out_ms`=0, `pre(service_state)`=0, `pre(unit_tries)`=0, `pre(ack_seen)`=0, `pre(grounds_count)`=5) | `service_state`=1, `fault_code`=0 | 확인 필요 |
| service-S6003 | 에스프레소 버튼 눌림, 찌꺼기통 빠짐, 확인 버튼 눌림, 히터 켜짐, 온수 밸브 열림, 직전 주기에 온수·스팀 상태 없음, 직전 주기에 반대쪽으로 뺀 횟수 0번, 직전 주기에 기억한 에스프레소 버튼 안 눌림, 직전 주기에 기억한 확인 버튼 안 눌림, 직전 주기에 쌓인 잔 수 5잔 → 온수·스팀 상태 온수 나오는 중, 고장 번호 없음 (`btn_espresso`=1, `grounds_present`=0, `btn_ack`=1, `heater_on`=1, `valve_hot_water`=1, `pre(service_state)`=0, `pre(unit_tries)`=0, `pre(espresso_seen)`=0, `pre(ack_seen)`=0, `pre(grounds_count)`=5) | `service_state`=1, `fault_code`=0 | 확인 필요 |
| service-S6004 | 에스프레소 버튼 눌림, 찌꺼기통 있음, 히터 켜짐, 온수 밸브 열림, 아메리카노 온수 없음, 직전 주기에 온수·스팀 상태 없음, 직전 주기에 고장 번호 없음, 직전 주기에 반대쪽으로 뺀 횟수 0번, 직전 주기에 기억한 에스프레소 버튼 안 눌림, 직전 주기에 찌꺼기통이 빠진 시간 4.999초 → 온수·스팀 상태 온수 나오는 중, 고장 번호 없음 (`btn_espresso`=1, `grounds_present`=1, `heater_on`=1, `valve_hot_water`=1, `pour`=NoPour, `pre(service_state)`=0, `pre(fault_code)`=0, `pre(unit_tries)`=0, `pre(espresso_seen)`=0, `pre(grounds_out_ms)`=4999) | `service_state`=1, `fault_code`=0 | 확인 필요 |
| service-S6005 | 에스프레소 버튼 눌림, 히터 켜짐, 온수 밸브 열림, 아메리카노 온수 없음, 찌꺼기통이 빠진 시간 0초, 직전 주기에 온수·스팀 상태 없음, 직전 주기에 기억한 에스프레소 버튼 안 눌림, 직전 주기에 쌓인 잔 수 5잔 → 온수·스팀 상태 온수 나오는 중, 고장 번호 4(유닛 걸림) (`btn_espresso`=1, `heater_on`=1, `valve_hot_water`=1, `pour`=NoPour, `grounds_out_ms`=0, `pre(service_state)`=0, `pre(espresso_seen)`=0, `pre(grounds_count)`=5) | `service_state`=1, `fault_code`=4 | 확인 필요 |
| service-S6006 | 남은 물 100mL, 온수 밸브 열림, 물 모자람 알림 남은 시간 5초, 찌꺼기통이 빠진 시간 0초, 직전 주기에 고장 번호 없음, 직전 주기에 반대쪽으로 뺀 횟수 1번, 직전 주기에 쌓인 잔 수 5잔 → 온수·스팀 상태 온수 나오는 중, 고장 번호 없음 (`tank_level_ml`=100, `valve_hot_water`=1, `notice_ms`=5000, `grounds_out_ms`=0, `pre(fault_code)`=0, `pre(unit_tries)`=1, `pre(grounds_count)`=5) | `service_state`=1, `fault_code`=0 | 확인 필요 |
| service-S6007 | 남은 물 159mL, 2잔 스위치 꺼짐, 온수 밸브 열림, 물 모자람 알림 남은 시간 5초, 찌꺼기통이 빠진 시간 0초, 직전 주기에 고장 번호 없음, 직전 주기에 반대쪽으로 뺀 횟수 0번, 직전 주기에 쌓인 잔 수 5잔 → 온수·스팀 상태 온수 나오는 중, 고장 번호 없음 (`tank_level_ml`=159, `two_cup_sw`=0, `valve_hot_water`=1, `notice_ms`=5000, `grounds_out_ms`=0, `pre(fault_code)`=0, `pre(unit_tries)`=0, `pre(grounds_count)`=5) | `service_state`=1, `fault_code`=0 | 확인 필요 |
| service-S6008 | 보일러 145.1℃, 온수 버튼 눌림, 상태 예열 중, 물 보충 표시 꺼짐, 물받이 표시 꺼짐, 직전 주기에 상태 준비, 직전 주기에 기억한 온수 버튼 안 눌림 → 온수·스팀 상태 없음, 고장 번호 2(과열) (`boiler_temp_dc`=1451, `btn_hot_water`=1, `machine_state`=1, `need_water`=0, `need_tray`=0, `pre(machine_state)`=2, `pre(hot_water_seen)`=0) | `service_state`=0, `fault_code`=2 | 확인 필요 |
| service-S6009 | 보일러 129.9℃, 압착 위치 스위치 1, 물통 있음, 남은 물 160mL, 2잔 스위치 꺼짐, 확인 버튼 눌림, 히터 켜짐, 물받이 표시 꺼짐, 찌꺼기통이 빠진 시간 0초, 직전 주기에 온수·스팀 상태 없음, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 기억한 전원 버튼 안 눌림, 직전 주기에 기억한 에스프레소 버튼 안 눌림, 직전 주기에 기억한 확인 버튼 안 눌림, 직전 주기에 기억한 아메리카노 버튼 안 눌림, 직전 주기에 쌓인 잔 수 5잔 → 온수·스팀 상태 스팀 데우는 중, 고장 번호 없음 (`boiler_temp_dc`=1299, `unit_at_press`=1, `tank_present`=1, `tank_level_ml`=160, `two_cup_sw`=0, `btn_ack`=1, `heater_on`=1, `need_tray`=0, `grounds_out_ms`=0, `pre(service_state)`=0, `pre(fault_code)`=4, `pre(power_seen)`=0, `pre(espresso_seen)`=0, `pre(ack_seen)`=0, `pre(americano_seen)`=0, `pre(grounds_count)`=5) | `service_state`=2, `fault_code`=0 | 확인 필요 |
| service-S6010 | 전원 버튼 눌림, 에스프레소 버튼 눌림, 보일러 129.9℃, 물통 있음, 남은 물 160mL, 찌꺼기통 있음, 아메리카노 버튼 눌림, 2잔 스위치 꺼짐, 확인 버튼 눌림, 히터 켜짐, 물받이 표시 꺼짐, 직전 주기에 온수·스팀 상태 없음, 직전 주기에 반대쪽으로 뺀 횟수 0번, 직전 주기에 기억한 확인 버튼 안 눌림, 직전 주기에 쌓인 잔 수 5잔 → 온수·스팀 상태 스팀 데우는 중, 고장 번호 없음 (`btn_power`=1, `btn_espresso`=1, `boiler_temp_dc`=1299, `tank_present`=1, `tank_level_ml`=160, `grounds_present`=1, `btn_americano`=1, `two_cup_sw`=0, `btn_ack`=1, `heater_on`=1, `need_tray`=0, `pre(service_state)`=0, `pre(unit_tries)`=0, `pre(ack_seen)`=0, `pre(grounds_count)`=5) | `service_state`=2, `fault_code`=0 | 확인 필요 |
| service-S6011 | 전원 버튼 안 눌림, 에스프레소 버튼 눌림, 온수 버튼 안 눌림, 스팀 버튼 눌림, 물통 있음, 남은 물 100mL, 찌꺼기통 빠짐, 히터 켜짐, 물받이 표시 꺼짐, 직전 주기에 상태 준비, 직전 주기에 고장 번호 없음, 직전 주기에 반대쪽으로 뺀 횟수 1번, 직전 주기에 기억한 에스프레소 버튼 안 눌림, 직전 주기에 기억한 스팀 버튼 안 눌림, 직전 주기에 쌓인 잔 수 5잔, 보일러 94.0℃ → 온수·스팀 상태 스팀 데우는 중, 고장 번호 없음 (`btn_power`=0, `btn_espresso`=1, `btn_hot_water`=0, `btn_steam`=1, `tank_present`=1, `tank_level_ml`=100, `grounds_present`=0, `heater_on`=1, `need_tray`=0, `pre(machine_state)`=2, `pre(fault_code)`=0, `pre(unit_tries)`=1, `pre(espresso_seen)`=0, `pre(steam_seen)`=0, `pre(grounds_count)`=5, `boiler_temp_dc`=940) | `service_state`=2, `fault_code`=0 | 확인 필요 |
| service-S6012 | 에스프레소 버튼 눌림, 보일러 129.9℃, 물통 있음, 남은 물 100mL, 찌꺼기통 있음, 확인 버튼 눌림, 히터 켜짐, 물받이 표시 꺼짐, 직전 주기에 온수·스팀 상태 없음, 직전 주기에 반대쪽으로 뺀 횟수 0번, 직전 주기에 기억한 에스프레소 버튼 안 눌림, 직전 주기에 기억한 확인 버튼 안 눌림, 직전 주기에 찌꺼기통이 빠진 시간 4.999초 → 온수·스팀 상태 스팀 데우는 중, 고장 번호 없음 (`btn_espresso`=1, `boiler_temp_dc`=1299, `tank_present`=1, `tank_level_ml`=100, `grounds_present`=1, `btn_ack`=1, `heater_on`=1, `need_tray`=0, `pre(service_state)`=0, `pre(unit_tries)`=0, `pre(espresso_seen)`=0, `pre(ack_seen)`=0, `pre(grounds_out_ms)`=4999) | `service_state`=2, `fault_code`=0 | 확인 필요 |
| service-S6013 | 에스프레소 버튼 눌림, 보일러 129.9℃, 물통 있음, 남은 물 100mL, 찌꺼기통 있음, 히터 켜짐, 물받이 표시 꺼짐, 직전 주기에 온수·스팀 상태 없음, 직전 주기에 기억한 에스프레소 버튼 안 눌림, 직전 주기에 쌓인 잔 수 5잔 → 온수·스팀 상태 스팀 데우는 중, 고장 번호 4(유닛 걸림) (`btn_espresso`=1, `boiler_temp_dc`=1299, `tank_present`=1, `tank_level_ml`=100, `grounds_present`=1, `heater_on`=1, `need_tray`=0, `pre(service_state)`=0, `pre(espresso_seen)`=0, `pre(grounds_count)`=5) | `service_state`=2, `fault_code`=4 | 확인 필요 |
| service-S6014 | 온수 버튼 안 눌림, 스팀 버튼 눌림, 남은 물 100mL, 확인 버튼 눌림, 물받이 표시 꺼짐, 물 모자람 알림 남은 시간 5초, 찌꺼기통이 빠진 시간 0초, 직전 주기에 반대쪽으로 뺀 횟수 0번, 직전 주기에 기억한 스팀 버튼 안 눌림, 직전 주기에 기억한 확인 버튼 안 눌림, 직전 주기에 쌓인 잔 수 5잔, 직전 주기에 건너뛴 켤 때 헹굼이 남음 아님 → 온수·스팀 상태 스팀 데우는 중, 고장 번호 없음 (`btn_hot_water`=0, `btn_steam`=1, `tank_level_ml`=100, `btn_ack`=1, `need_tray`=0, `notice_ms`=5000, `grounds_out_ms`=0, `pre(unit_tries)`=0, `pre(steam_seen)`=0, `pre(ack_seen)`=0, `pre(grounds_count)`=5, `pre(rinse_owed)`=0) | `service_state`=2, `fault_code`=0 | 확인 필요 |
| service-S6015 | 온수 버튼 안 눌림, 스팀 버튼 눌림, 남은 물 159mL, 2잔 스위치 꺼짐, 물받이 표시 꺼짐, 물 모자람 알림 남은 시간 5초, 찌꺼기통이 빠진 시간 0초, 직전 주기에 고장 번호 없음, 직전 주기에 반대쪽으로 뺀 횟수 1번, 직전 주기에 기억한 스팀 버튼 안 눌림, 직전 주기에 쌓인 잔 수 5잔, 직전 주기에 건너뛴 켤 때 헹굼이 남음 아님 → 온수·스팀 상태 스팀 데우는 중, 고장 번호 없음 (`btn_hot_water`=0, `btn_steam`=1, `tank_level_ml`=159, `two_cup_sw`=0, `need_tray`=0, `notice_ms`=5000, `grounds_out_ms`=0, `pre(fault_code)`=0, `pre(unit_tries)`=1, `pre(steam_seen)`=0, `pre(grounds_count)`=5, `pre(rinse_owed)`=0) | `service_state`=2, `fault_code`=0 | 확인 필요 |
| service-S6016 | 보일러 145.1℃, 스팀 버튼 눌림, 물통 빠짐, 상태 예열 중, 직전 주기에 상태 준비, 직전 주기에 기억한 스팀 버튼 안 눌림 → 온수·스팀 상태 없음, 고장 번호 2(과열) (`boiler_temp_dc`=1451, `btn_steam`=1, `tank_present`=0, `machine_state`=1, `pre(machine_state)`=2, `pre(steam_seen)`=0) | `service_state`=0, `fault_code`=2 | 확인 필요 |
| service-S6017 | 보일러 129.9℃, 압착 위치 스위치 1, 물통 빠짐, 유닛 모터 원위치 방향, 온수·스팀 상태 경과 299.999초, 직전 주기에 온수·스팀 상태 스팀 데우는 중, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 기억한 전원 버튼 안 눌림, 직전 주기에 기억한 스팀 버튼 안 눌림, 직전 주기에 켠 뒤로 준비가 된 적 있음, 직전 주기에 쓰지 않은 시간 1799.9초 → 온수·스팀 상태 스팀 데우는 중, 고장 번호 없음 (`boiler_temp_dc`=1299, `unit_at_press`=1, `tank_present`=0, `unit_motor`=2, `service_ms`=299999, `pre(service_state)`=2, `pre(fault_code)`=4, `pre(power_seen)`=0, `pre(steam_seen)`=0, `pre(ready_seen)`=1, `pre(idle_ms)`=1799900) | `service_state`=2, `fault_code`=0 | 확인 필요 |
| service-S6018 | 전원 버튼 눌림, 보일러 129.9℃, 원위치 스위치 1, 스팀 버튼 눌림, 확인 버튼 안 눌림, 히터 켜짐, 직전 주기에 온수·스팀 상태 스팀 데우는 중, 직전 주기에 고장 번호 4(유닛 걸림) → 온수·스팀 상태 스팀 데우는 중, 고장 번호 4(유닛 걸림) (`btn_power`=1, `boiler_temp_dc`=1299, `unit_at_home`=1, `btn_steam`=1, `btn_ack`=0, `heater_on`=1, `pre(service_state)`=2, `pre(fault_code)`=4) | `service_state`=2, `fault_code`=4 | 확인 필요 |
| service-S6019 | 보일러 95.1℃, 압착 위치 스위치 1, 스팀 버튼 안 눌림, 유닛 모터 원위치 방향, 온수 밸브 닫힘, 직전 주기에 온수·스팀 상태 스팀 데우는 중, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 기억한 전원 버튼 안 눌림, 직전 주기에 온수·스팀 상태 경과 299.9초, 직전 주기에 켠 뒤로 준비가 된 적 있음, 직전 주기에 쓰지 않은 시간 1799.9초 → 온수·스팀 상태 식히는 중, 고장 번호 없음 (`boiler_temp_dc`=951, `unit_at_press`=1, `btn_steam`=0, `unit_motor`=2, `valve_hot_water`=0, `pre(service_state)`=2, `pre(fault_code)`=4, `pre(power_seen)`=0, `pre(service_ms)`=299900, `pre(ready_seen)`=1, `pre(idle_ms)`=1799900) | `service_state`=5, `fault_code`=0 | 확인 필요 |
| service-S6020 | 보일러 130.0℃, 압착 위치 스위치 1, 스팀 버튼 안 눌림, 물통 빠짐, 유닛 모터 원위치 방향, 직전 주기에 온수·스팀 상태 스팀 준비, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 기억한 전원 버튼 안 눌림, 직전 주기에 기억한 스팀 버튼 안 눌림, 직전 주기에 온수·스팀 상태 경과 179.899초, 직전 주기에 켠 뒤로 준비가 된 적 있음, 직전 주기에 쓰지 않은 시간 1799.9초 → 온수·스팀 상태 스팀 준비, 고장 번호 없음 (`boiler_temp_dc`=1300, `unit_at_press`=1, `btn_steam`=0, `tank_present`=0, `unit_motor`=2, `pre(service_state)`=3, `pre(fault_code)`=4, `pre(power_seen)`=0, `pre(steam_seen)`=0, `pre(service_ms)`=179899, `pre(ready_seen)`=1, `pre(idle_ms)`=1799900) | `service_state`=3, `fault_code`=0 | 확인 필요 |
| service-S6021 | 보일러 130.0℃, 압착 위치 스위치 1, 스팀 버튼 안 눌림, 물통 빠짐, 확인 버튼 눌림, 상태 동작 중, 직전 주기에 온수·스팀 상태 스팀 데우는 중, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 기억한 전원 버튼 안 눌림, 직전 주기에 기억한 스팀 버튼 안 눌림, 직전 주기에 기억한 확인 버튼 안 눌림, 직전 주기에 온수·스팀 상태 경과 299.899초, 직전 주기에 켠 뒤로 준비가 된 적 있음, 직전 주기에 쓰지 않은 시간 1799.9초 → 온수·스팀 상태 스팀 준비, 고장 번호 없음 (`boiler_temp_dc`=1300, `unit_at_press`=1, `btn_steam`=0, `tank_present`=0, `btn_ack`=1, `machine_state`=3, `pre(service_state)`=2, `pre(fault_code)`=4, `pre(power_seen)`=0, `pre(steam_seen)`=0, `pre(ack_seen)`=0, `pre(service_ms)`=299899, `pre(ready_seen)`=1, `pre(idle_ms)`=1799900) | `service_state`=3, `fault_code`=0 | 확인 필요 |
| service-S6022 | 보일러 130.0℃, 압착 위치 스위치 0, 스팀 버튼 안 눌림, 상태 꺼짐, 직전 주기에 온수·스팀 상태 스팀 데우는 중, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 기억한 확인 버튼 눌림, 직전 주기에 온수·스팀 상태 경과 0.1초 → 온수·스팀 상태 없음, 고장 번호 4(유닛 걸림) (`boiler_temp_dc`=1300, `unit_at_press`=0, `btn_steam`=0, `machine_state`=0, `pre(service_state)`=2, `pre(fault_code)`=4, `pre(ack_seen)`=1, `pre(service_ms)`=100) | `service_state`=0, `fault_code`=4 | 확인 필요 |
| service-S6023 | 전원 버튼 눌림, 보일러 130.0℃, 원위치 스위치 1, 스팀 버튼 눌림, 확인 버튼 안 눌림, 상태 동작 중, 직전 주기에 온수·스팀 상태 스팀 데우는 중, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 기억한 스팀 버튼 눌림, 직전 주기에 온수·스팀 상태 경과 0.1초 → 온수·스팀 상태 스팀 준비, 고장 번호 4(유닛 걸림) (`btn_power`=1, `boiler_temp_dc`=1300, `unit_at_home`=1, `btn_steam`=1, `btn_ack`=0, `machine_state`=3, `pre(service_state)`=2, `pre(fault_code)`=4, `pre(steam_seen)`=1, `pre(service_ms)`=100) | `service_state`=3, `fault_code`=4 | 확인 필요 |
| service-S6024 | 전원 버튼 안 눌림, 보일러 130.0℃, 원위치 스위치 1, 압착 위치 스위치 1, 스팀 버튼 안 눌림, 직전 주기에 온수·스팀 상태 스팀 데우는 중, 직전 주기에 고장 번호 없음, 직전 주기에 온수·스팀 상태 경과 0.1초 → 온수·스팀 상태 없음, 고장 번호 없음 (`btn_power`=0, `boiler_temp_dc`=1300, `unit_at_home`=1, `unit_at_press`=1, `btn_steam`=0, `pre(service_state)`=2, `pre(fault_code)`=0, `pre(service_ms)`=100) | `service_state`=0, `fault_code`=0 | 확인 필요 |
| service-S6025 | 전원 버튼 눌림, 보일러 130.0℃, 원위치 스위치 0, 스팀 버튼 안 눌림, 상태 동작 중, 직전 주기에 온수·스팀 상태 스팀 데우는 중, 직전 주기에 이번 유닛 동작 시간 7.9초, 직전 주기에 반대쪽으로 뺀 횟수 2번, 직전 주기에 온수·스팀 상태 경과 299.9초, 직전 주기에 통이 빠져 유닛 멈춤 아님 → 온수·스팀 상태 식히는 중, 고장 번호 4(유닛 걸림) (`btn_power`=1, `boiler_temp_dc`=1300, `unit_at_home`=0, `btn_steam`=0, `machine_state`=3, `pre(service_state)`=2, `pre(move_ms)`=7900, `pre(unit_tries)`=2, `pre(service_ms)`=299900, `pre(unit_paused)`=0) | `service_state`=5, `fault_code`=4 | 확인 필요 |
| service-S6026 | 보일러 160.1℃, 스팀 버튼 안 눌림, 상태 예열 중, 직전 주기에 온수·스팀 상태 스팀 데우는 중, 직전 주기에 온수·스팀 상태 경과 0.1초 → 온수·스팀 상태 없음, 고장 번호 1(온도 센서) (`boiler_temp_dc`=1601, `btn_steam`=0, `machine_state`=1, `pre(service_state)`=2, `pre(service_ms)`=100) | `service_state`=0, `fault_code`=1 | 확인 필요 |
| service-S6027 | 보일러 145.0℃, 원위치 스위치 0, 스팀 버튼 눌림, 상태 동작 중, 유닛 목표 없음, 직전 주기에 온수·스팀 상태 스팀 데우는 중, 직전 주기에 추출이 멈춘 시간 2초, 직전 주기에 기억한 스팀 버튼 안 눌림, 직전 주기에 온수·스팀 상태 경과 0.1초 → 온수·스팀 상태 식히는 중, 고장 번호 4(유닛 걸림) (`boiler_temp_dc`=1450, `unit_at_home`=0, `btn_steam`=1, `machine_state`=3, `unit_goal`=0, `pre(service_state)`=2, `pre(pump_off_ms)`=2000, `pre(steam_seen)`=0, `pre(service_ms)`=100) | `service_state`=5, `fault_code`=4 | 확인 필요 |
| service-S6028 | 보일러 130.0℃, 스팀 버튼 안 눌림, 유닛 모터 원위치 방향, 스팀 밸브 열림, 직전 주기에 온수·스팀 상태 경과 119.899초 → 온수·스팀 상태 스팀 분출 중, 고장 번호 없음 (`boiler_temp_dc`=1300, `btn_steam`=0, `unit_motor`=2, `valve_steam`=1, `pre(service_ms)`=119899) | `service_state`=4, `fault_code`=0 | 확인 필요 |
| service-S6029 | 보일러 160.1℃, 상태 예열 중, 직전 주기에 온수·스팀 상태 스팀 데우는 중, 직전 주기에 온수·스팀 상태 경과 299.9초 → 온수·스팀 상태 없음, 고장 번호 1(온도 센서) (`boiler_temp_dc`=1601, `machine_state`=1, `pre(service_state)`=2, `pre(service_ms)`=299900) | `service_state`=0, `fault_code`=1 | 확인 필요 |
| service-S6030 | 전원 버튼 눌림, 원위치 스위치 1, 스팀 버튼 눌림, 확인 버튼 안 눌림, 상태 동작 중, 히터 켜짐, 직전 주기에 온수·스팀 상태 스팀 준비, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 기억한 스팀 버튼 눌림 → 온수·스팀 상태 스팀 준비, 고장 번호 4(유닛 걸림) (`btn_power`=1, `unit_at_home`=1, `btn_steam`=1, `btn_ack`=0, `machine_state`=3, `heater_on`=1, `pre(service_state)`=3, `pre(fault_code)`=4, `pre(steam_seen)`=1) | `service_state`=3, `fault_code`=4 | 확인 필요 |
| service-S6031 | 압착 위치 스위치 1, 스팀 버튼 눌림, 확인 버튼 눌림, 스팀 밸브 열림, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 기억한 전원 버튼 안 눌림, 직전 주기에 기억한 스팀 버튼 안 눌림, 직전 주기에 기억한 확인 버튼 안 눌림, 직전 주기에 켠 뒤로 준비가 된 적 있음, 직전 주기에 쓰지 않은 시간 1799.9초 → 온수·스팀 상태 스팀 분출 중, 고장 번호 없음 (`unit_at_press`=1, `btn_steam`=1, `btn_ack`=1, `valve_steam`=1, `pre(fault_code)`=4, `pre(power_seen)`=0, `pre(steam_seen)`=0, `pre(ack_seen)`=0, `pre(ready_seen)`=1, `pre(idle_ms)`=1799900) | `service_state`=4, `fault_code`=0 | 확인 필요 |
| service-S6032 | 보일러 129.0℃, 압착 위치 스위치 0, 스팀 버튼 눌림, 상태 꺼짐, 직전 주기에 온수·스팀 상태 스팀 준비, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 기억한 스팀 버튼 안 눌림, 직전 주기에 기억한 확인 버튼 눌림 → 온수·스팀 상태 없음, 고장 번호 4(유닛 걸림) (`boiler_temp_dc`=1290, `unit_at_press`=0, `btn_steam`=1, `machine_state`=0, `pre(service_state)`=3, `pre(fault_code)`=4, `pre(steam_seen)`=0, `pre(ack_seen)`=1) | `service_state`=0, `fault_code`=4 | 확인 필요 |
| service-S6033 | 전원 버튼 눌림, 원위치 스위치 1, 스팀 버튼 눌림, 스팀 밸브 열림, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 기억한 스팀 버튼 안 눌림, 직전 주기에 기억한 확인 버튼 눌림 → 온수·스팀 상태 스팀 분출 중, 고장 번호 4(유닛 걸림) (`btn_power`=1, `unit_at_home`=1, `btn_steam`=1, `valve_steam`=1, `pre(fault_code)`=4, `pre(steam_seen)`=0, `pre(ack_seen)`=1) | `service_state`=4, `fault_code`=4 | 확인 필요 |
| service-S6034 | 전원 버튼 눌림, 직전 주기에 기억한 전원 버튼 안 눌림, 직전 주기에 헹굼 단계 끄기 전에 식히는 중, 직전 주기에 켠 뒤로 커피를 뽑음 아님 → 상태 꺼짐 (`btn_power`=1, `pre(power_seen)`=0, `pre(rinse)`=OffCool, `pre(coffee_made)`=0) | `machine_state`=0 | 확인 필요 |
| service-S6035 | 보일러 88.0℃, 압착 위치 스위치 1, 스팀 버튼 안 눌림, 찌꺼기통 빠짐, 확인 버튼 눌림, 내보낸 온수 199.9mL, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 기억한 전원 버튼 안 눌림, 직전 주기에 기억한 온수 버튼 안 눌림, 직전 주기에 기억한 확인 버튼 안 눌림, 직전 주기에 온수·스팀 상태 경과 119.899초, 직전 주기에 켠 뒤로 커피를 뽑음 아님, 직전 주기에 켠 뒤로 준비가 된 적 있음, 직전 주기에 쓰지 않은 시간 1799.9초 → 상태 동작 중, 온수·스팀 상태 온수 나오는 중, 고장 번호 없음, 취소한 커피의 유닛 복귀를 기다림 아님 (`boiler_temp_dc`=880, `unit_at_press`=1, `btn_steam`=0, `grounds_present`=0, `btn_ack`=1, `hot_water_dml`=1999, `pre(fault_code)`=4, `pre(power_seen)`=0, `pre(hot_water_seen)`=0, `pre(ack_seen)`=0, `pre(service_ms)`=119899, `pre(coffee_made)`=0, `pre(ready_seen)`=1, `pre(idle_ms)`=1799900) | `machine_state`=3, `service_state`=1, `fault_code`=0, `return_wait`=0 | 확인 필요 |
| service-S6036 | 전원 버튼 눌림, 보일러 92.0℃, 원위치 스위치 0, 온수 버튼 눌림, 스팀 버튼 눌림, 온수 밸브 열림, 켠 뒤로 준비가 된 적 없음, 직전 주기에 이번 유닛 동작 시간 7.9초, 직전 주기에 반대쪽으로 뺀 횟수 2번, 직전 주기에 기억한 스팀 버튼 안 눌림, 직전 주기에 통이 빠져 유닛 멈춤 아님 → 상태 동작 중, 온수·스팀 상태 온수 나오는 중, 고장 번호 4(유닛 걸림), 취소한 커피의 유닛 복귀를 기다림 아님 (`btn_power`=1, `boiler_temp_dc`=920, `unit_at_home`=0, `btn_hot_water`=1, `btn_steam`=1, `valve_hot_water`=1, `ready_seen`=0, `pre(move_ms)`=7900, `pre(unit_tries)`=2, `pre(steam_seen)`=0, `pre(unit_paused)`=0) | `machine_state`=3, `service_state`=1, `fault_code`=4, `return_wait`=0 | 확인 필요 |
| service-S6037 | 보일러 92.0℃, 원위치 스위치 0, 스팀 버튼 안 눌림, 물통 빠짐, 물 보충 표시 꺼짐, 직전 주기에 펌프 꺼짐, 직전 주기에 온수·스팀 상태 식히는 중, 직전 주기에 고장 번호 없음, 직전 주기에 반대쪽으로 뺀 횟수 1번, 직전 주기에 유닛에 든 원두 0초 분량, 직전 주기에 헹굼 단계 관계없음 → 상태 꺼짐, 고장 번호 없음, 취소한 커피의 유닛 복귀를 기다림 아님 (`boiler_temp_dc`=920, `unit_at_home`=0, `btn_steam`=0, `tank_present`=0, `need_water`=0, `pre(pump_on)`=0, `pre(service_state)`=5, `pre(fault_code)`=0, `pre(unit_tries)`=1, `pre(bean_ms)`=0, `pre(rinse)`=NoRinse) | `machine_state`=0, `fault_code`=0, `return_wait`=0 | 확인 필요 |
| service-S6038 | 보일러 145.1℃, 온수 버튼 안 눌림, 물통 있음, 상태 예열 중, 물받이 표시 꺼짐, 직전 주기에 온수·스팀 상태 온수 나오는 중, 직전 주기에 온수·스팀 상태 경과 0.1초, 직전 주기에 내보낸 온수 10.0mL → 온수·스팀 상태 없음, 고장 번호 2(과열) (`boiler_temp_dc`=1451, `btn_hot_water`=0, `tank_present`=1, `machine_state`=1, `need_tray`=0, `pre(service_state)`=1, `pre(service_ms)`=100, `pre(hot_water_dml)`=100) | `service_state`=0, `fault_code`=2 | 확인 필요 |
| service-S6039 | 보일러 145.0℃, 이번 0.1초 유량 0.0mL, 온수 버튼 안 눌림, 물통 있음, 물받이 있음, 상태 예열 중, 직전 주기에 온수·스팀 상태 온수 나오는 중, 직전 주기에 온수·스팀 상태 경과 0.1초 → 온수·스팀 상태 없음, 고장 번호 3(급수 이상) (`boiler_temp_dc`=1450, `flow_dml`=0, `btn_hot_water`=0, `tank_present`=1, `tray_present`=1, `machine_state`=1, `pre(service_state)`=1, `pre(service_ms)`=100) | `service_state`=0, `fault_code`=3 | 확인 필요 |
| service-S6040 | 보일러 95.0℃, 스팀 버튼 눌림, 온수·스팀 상태 스팀 데우는 중, 켠 뒤로 준비가 된 적 없음, 직전 주기에 고장 번호 없음, 직전 주기에 이번 유닛 동작 시간 0.999초, 직전 주기에 기억한 스팀 버튼 안 눌림 → 상태 동작 중, 고장 번호 없음, 취소한 커피의 유닛 복귀를 기다림 아님 (`boiler_temp_dc`=950, `btn_steam`=1, `service_state`=2, `ready_seen`=0, `pre(fault_code)`=0, `pre(move_ms)`=999, `pre(steam_seen)`=0) | `machine_state`=3, `fault_code`=0, `return_wait`=0 | 확인 필요 |
| service-S6041 | 보일러 95.0℃, 스팀 버튼 안 눌림, 온수·스팀 상태 스팀 데우는 중, 켠 뒤로 준비가 된 적 없음, 직전 주기에 고장 번호 없음, 직전 주기에 이번 유닛 동작 시간 0.999초, 직전 주기에 온수·스팀 상태 경과 299.899초 → 상태 동작 중, 고장 번호 없음, 취소한 커피의 유닛 복귀를 기다림 아님 (`boiler_temp_dc`=950, `btn_steam`=0, `service_state`=2, `ready_seen`=0, `pre(fault_code)`=0, `pre(move_ms)`=999, `pre(service_ms)`=299899) | `machine_state`=3, `fault_code`=0, `return_wait`=0 | 확인 필요 |
| service-S6042 | 보일러 95.0℃, 온수·스팀 상태 스팀 준비, 켠 뒤로 준비가 된 적 없음, 직전 주기에 고장 번호 없음, 직전 주기에 이번 유닛 동작 시간 0.999초, 직전 주기에 온수·스팀 상태 경과 179.899초 → 상태 동작 중, 고장 번호 없음, 취소한 커피의 유닛 복귀를 기다림 아님 (`boiler_temp_dc`=950, `service_state`=3, `ready_seen`=0, `pre(fault_code)`=0, `pre(move_ms)`=999, `pre(service_ms)`=179899) | `machine_state`=3, `fault_code`=0, `return_wait`=0 | 확인 필요 |
| service-S6043 | 보일러 95.1℃, 온수·스팀 상태 식히는 중, 켠 뒤로 준비가 된 적 없음, 직전 주기에 유닛 모터 원위치 방향, 직전 주기에 온수·스팀 상태 식히는 중, 직전 주기에 이번 유닛 동작 시간 0.999초, 직전 주기에 헹굼 단계 관계없음 → 상태 동작 중, 고장 번호 없음, 취소한 커피의 유닛 복귀를 기다림 아님 (`boiler_temp_dc`=951, `service_state`=5, `ready_seen`=0, `pre(unit_motor)`=2, `pre(service_state)`=5, `pre(move_ms)`=999, `pre(rinse)`=NoRinse) | `machine_state`=3, `fault_code`=0, `return_wait`=0 | 확인 필요 |
| service-S6044 | 보일러 95.0℃, 스팀 버튼 안 눌림, 온수·스팀 상태 스팀 분출 중, 켠 뒤로 준비가 된 적 없음, 직전 주기에 고장 번호 없음, 직전 주기에 이번 유닛 동작 시간 0.999초 → 상태 동작 중, 고장 번호 없음, 취소한 커피의 유닛 복귀를 기다림 아님 (`boiler_temp_dc`=950, `btn_steam`=0, `service_state`=4, `ready_seen`=0, `pre(fault_code)`=0, `pre(move_ms)`=999) | `machine_state`=3, `fault_code`=0, `return_wait`=0 | 확인 필요 |
| service-S6045 | 전원 버튼 안 눌림, 보일러 95.0℃, 원위치 스위치 0, 스팀 버튼 안 눌림, 물통 빠짐, 확인 버튼 눌림, 물 보충 표시 꺼짐, 직전 주기에 펌프 꺼짐, 직전 주기에 온수·스팀 상태 식히는 중, 직전 주기에 반대쪽으로 뺀 횟수 0번, 직전 주기에 기억한 확인 버튼 안 눌림 → 상태 꺼짐, 고장 번호 없음, 취소한 커피의 유닛 복귀를 기다림 아님 (`btn_power`=0, `boiler_temp_dc`=950, `unit_at_home`=0, `btn_steam`=0, `tank_present`=0, `btn_ack`=1, `need_water`=0, `pre(pump_on)`=0, `pre(service_state)`=5, `pre(unit_tries)`=0, `pre(ack_seen)`=0) | `machine_state`=0, `fault_code`=0, `return_wait`=0 | 확인 필요 |
| service-S6046 | 전원 버튼 안 눌림, 보일러 88.0℃, 압착 위치 스위치 1, 스팀 버튼 안 눌림, 물통 빠짐, 확인 버튼 눌림, 히터 켜짐, 온수·스팀 상태 없음, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 기억한 전원 버튼 안 눌림, 직전 주기에 기억한 확인 버튼 안 눌림, 직전 주기에 켠 뒤로 준비가 된 적 있음, 직전 주기에 쓰지 않은 시간 1799.9초 → 상태 준비, 고장 번호 없음, 취소한 커피의 유닛 복귀를 기다림 아님 (`btn_power`=0, `boiler_temp_dc`=880, `unit_at_press`=1, `btn_steam`=0, `tank_present`=0, `btn_ack`=1, `heater_on`=1, `service_state`=0, `pre(fault_code)`=4, `pre(power_seen)`=0, `pre(ack_seen)`=0, `pre(ready_seen)`=1, `pre(idle_ms)`=1799900) | `machine_state`=2, `fault_code`=0, `return_wait`=0 | 확인 필요 |
| service-S6047 | 전원 버튼 눌림, 확인 버튼 안 눌림, 켠 뒤로 준비가 된 적 있음, 직전 주기에 온수·스팀 상태 식히는 중, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 켠 뒤로 준비가 된 적 없음 → 상태 준비, 고장 번호 4(유닛 걸림), 취소한 커피의 유닛 복귀를 기다림 아님 (`btn_power`=1, `btn_ack`=0, `ready_seen`=1, `pre(service_state)`=5, `pre(fault_code)`=4, `pre(ready_seen)`=0) | `machine_state`=2, `fault_code`=4, `return_wait`=0 | 확인 필요 |
| service-S6048 | 전원 버튼 안 눌림, 보일러 93.0℃, 원위치 스위치 1, 압착 위치 스위치 1, 스팀 버튼 안 눌림, 직전 주기에 펌프 꺼짐, 직전 주기에 온수·스팀 상태 식히는 중, 직전 주기에 고장 번호 없음, 직전 주기에 헹굼 단계 관계없음 → 상태 꺼짐, 고장 번호 없음, 취소한 커피의 유닛 복귀를 기다림 아님 (`btn_power`=0, `boiler_temp_dc`=930, `unit_at_home`=1, `unit_at_press`=1, `btn_steam`=0, `pre(pump_on)`=0, `pre(service_state)`=5, `pre(fault_code)`=0, `pre(rinse)`=NoRinse) | `machine_state`=0, `fault_code`=0, `return_wait`=0 | 확인 필요 |
| service-S6049 | 보일러 160.1℃, 물통 빠짐, 물 모자람 알림 남은 시간 0.001초, 켠 뒤로 준비가 된 적 없음, 직전 주기에 온수·스팀 상태 온수 나오는 중 → 상태 예열 중, 고장 번호 1(온도 센서), 취소한 커피의 유닛 복귀를 기다림 아님 (`boiler_temp_dc`=1601, `tank_present`=0, `notice_ms`=1, `ready_seen`=0, `pre(service_state)`=1) | `machine_state`=1, `fault_code`=1, `return_wait`=0 | 확인 필요 |
| service-S6050 | 보일러 160.0℃, 물통 빠짐, 물 모자람 알림 남은 시간 0.001초, 켠 뒤로 준비가 된 적 없음, 직전 주기에 온수·스팀 상태 온수 나오는 중 → 상태 예열 중, 고장 번호 2(과열), 취소한 커피의 유닛 복귀를 기다림 아님 (`boiler_temp_dc`=1600, `tank_present`=0, `notice_ms`=1, `ready_seen`=0, `pre(service_state)`=1) | `machine_state`=1, `fault_code`=2, `return_wait`=0 | 확인 필요 |
| service-S6051 | 보일러 95.0℃, 스팀 버튼 안 눌림, 물 모자람 알림 남은 시간 0.001초, 켠 뒤로 준비가 된 적 없음, 직전 주기에 온수·스팀 상태 식히는 중, 직전 주기에 헹굼 단계 관계없음 → 상태 예열 중, 고장 번호 3(급수 이상), 취소한 커피의 유닛 복귀를 기다림 아님 (`boiler_temp_dc`=950, `btn_steam`=0, `notice_ms`=1, `ready_seen`=0, `pre(service_state)`=5, `pre(rinse)`=NoRinse) | `machine_state`=1, `fault_code`=3, `return_wait`=0 | 확인 필요 |
| service-S6052 | 전원 버튼 안 눌림, 보일러 95.0℃, 원위치 스위치 0, 압착 위치 스위치 1, 스팀 버튼 안 눌림, 직전 주기에 스팀 밸브 열림, 직전 주기에 이번 유닛 동작 시간 0.999초, 직전 주기에 취소한 커피의 유닛 복귀를 기다림 예, 직전 주기에 기억한 전원 버튼 안 눌림, 직전 주기에 온수·스팀 상태 경과 119.9초 → 상태 예열 중, 고장 번호 없음, 취소한 커피의 유닛 복귀를 기다림 예 (`btn_power`=0, `boiler_temp_dc`=950, `unit_at_home`=0, `unit_at_press`=1, `btn_steam`=0, `pre(valve_steam)`=1, `pre(move_ms)`=999, `pre(return_wait)`=1, `pre(power_seen)`=0, `pre(service_ms)`=119900) | `machine_state`=1, `fault_code`=0, `return_wait`=1 | 확인 필요 |
| service-S6053 | 전원 버튼 눌림, 보일러 87.9℃, 원위치 스위치 1, 스팀 버튼 안 눌림, 물통 빠짐, 확인 버튼 안 눌림, 히터 켜짐, 온수·스팀 상태 없음, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 기억한 전원 버튼 눌림, 직전 주기에 켠 뒤로 준비가 된 적 있음, 직전 주기에 쓰지 않은 시간 1799.9초 → 상태 예열 중, 고장 번호 4(유닛 걸림), 취소한 커피의 유닛 복귀를 기다림 아님 (`btn_power`=1, `boiler_temp_dc`=879, `unit_at_home`=1, `btn_steam`=0, `tank_present`=0, `btn_ack`=0, `heater_on`=1, `service_state`=0, `pre(fault_code)`=4, `pre(power_seen)`=1, `pre(ready_seen)`=1, `pre(idle_ms)`=1799900) | `machine_state`=1, `fault_code`=4, `return_wait`=0 | 확인 필요 |
| service-S6054 | 보일러 0.1℃, 내보낸 온수 199.9mL, 직전 주기에 고장 번호 없음, 직전 주기에 이번 유닛 동작 시간 0.999초, 직전 주기에 취소한 커피의 유닛 복귀를 기다림 아님, 직전 주기에 기억한 온수 버튼 안 눌림, 직전 주기에 온수·스팀 상태 경과 119.899초 → 상태 동작 중, 고장 번호 없음, 취소한 커피의 유닛 복귀를 기다림 아님 (`boiler_temp_dc`=1, `hot_water_dml`=1999, `pre(fault_code)`=0, `pre(move_ms)`=999, `pre(return_wait)`=0, `pre(hot_water_seen)`=0, `pre(service_ms)`=119899) | `machine_state`=3, `fault_code`=0, `return_wait`=0 | 확인 필요 |
| service-S6055 | 보일러 0.1℃, 온수 버튼 눌림, 확인 버튼 눌림, 온수 밸브 열림, 직전 주기에 온수·스팀 상태 온수 나오는 중, 직전 주기에 이번 유닛 동작 시간 0.999초, 직전 주기에 취소한 커피의 유닛 복귀를 기다림 아님, 직전 주기에 기억한 확인 버튼 안 눌림 → 상태 동작 중, 고장 번호 없음, 취소한 커피의 유닛 복귀를 기다림 아님 (`boiler_temp_dc`=1, `btn_hot_water`=1, `btn_ack`=1, `valve_hot_water`=1, `pre(service_state)`=1, `pre(move_ms)`=999, `pre(return_wait)`=0, `pre(ack_seen)`=0) | `machine_state`=3, `fault_code`=0, `return_wait`=0 | 확인 필요 |
| service-S6056 | 보일러 0.1℃, 확인 버튼 눌림, 온수·스팀 상태 스팀 데우는 중, 직전 주기에 온수·스팀 상태 식히는 중, 직전 주기에 이번 유닛 동작 시간 0.999초, 직전 주기에 취소한 커피의 유닛 복귀를 기다림 아님, 직전 주기에 기억한 확인 버튼 안 눌림 → 상태 동작 중, 고장 번호 없음, 취소한 커피의 유닛 복귀를 기다림 아님 (`boiler_temp_dc`=1, `btn_ack`=1, `service_state`=2, `pre(service_state)`=5, `pre(move_ms)`=999, `pre(return_wait)`=0, `pre(ack_seen)`=0) | `machine_state`=3, `fault_code`=0, `return_wait`=0 | 확인 필요 |
| service-S6057 | 보일러 0.1℃, 스팀 버튼 안 눌림, 온수·스팀 상태 스팀 데우는 중, 직전 주기에 고장 번호 없음, 직전 주기에 이번 유닛 동작 시간 0.999초, 직전 주기에 취소한 커피의 유닛 복귀를 기다림 아님, 직전 주기에 온수·스팀 상태 경과 179.9초 → 상태 동작 중, 고장 번호 없음, 취소한 커피의 유닛 복귀를 기다림 아님 (`boiler_temp_dc`=1, `btn_steam`=0, `service_state`=2, `pre(fault_code)`=0, `pre(move_ms)`=999, `pre(return_wait)`=0, `pre(service_ms)`=179900) | `machine_state`=3, `fault_code`=0, `return_wait`=0 | 확인 필요 |
| service-S6058 | 보일러 0.1℃, 온수·스팀 상태 스팀 준비, 직전 주기에 고장 번호 없음, 직전 주기에 이번 유닛 동작 시간 0.999초, 직전 주기에 취소한 커피의 유닛 복귀를 기다림 아님, 직전 주기에 온수·스팀 상태 경과 179.899초 → 상태 동작 중, 고장 번호 없음, 취소한 커피의 유닛 복귀를 기다림 아님 (`boiler_temp_dc`=1, `service_state`=3, `pre(fault_code)`=0, `pre(move_ms)`=999, `pre(return_wait)`=0, `pre(service_ms)`=179899) | `machine_state`=3, `fault_code`=0, `return_wait`=0 | 확인 필요 |
| service-S6059 | 전원 버튼 안 눌림, 보일러 95.1℃, 원위치 스위치 0, 온수·스팀 상태 식히는 중, 직전 주기에 온수·스팀 상태 식히는 중, 직전 주기에 이번 유닛 동작 시간 0.999초, 직전 주기에 취소한 커피의 유닛 복귀를 기다림 예, 직전 주기에 헹굼 단계 관계없음 → 상태 동작 중, 고장 번호 없음, 취소한 커피의 유닛 복귀를 기다림 예 (`btn_power`=0, `boiler_temp_dc`=951, `unit_at_home`=0, `service_state`=5, `pre(service_state)`=5, `pre(move_ms)`=999, `pre(return_wait)`=1, `pre(rinse)`=NoRinse) | `machine_state`=3, `fault_code`=0, `return_wait`=1 | 확인 필요 |
| service-S6060 | 보일러 0.1℃, 스팀 버튼 안 눌림, 온수·스팀 상태 스팀 분출 중, 직전 주기에 유닛 모터 압착 방향, 직전 주기에 취소한 커피의 유닛 복귀를 기다림 아님 → 상태 동작 중, 고장 번호 없음, 취소한 커피의 유닛 복귀를 기다림 아님 (`boiler_temp_dc`=1, `btn_steam`=0, `service_state`=4, `pre(unit_motor)`=1, `pre(return_wait)`=0) | `machine_state`=3, `fault_code`=0, `return_wait`=0 | 확인 필요 |
| service-S6061 | 전원 버튼 안 눌림, 보일러 0.1℃, 원위치 스위치 1, 압착 위치 스위치 1, 스팀 버튼 안 눌림, 직전 주기에 펌프 꺼짐, 직전 주기에 온수·스팀 상태 식히는 중, 직전 주기에 고장 번호 없음, 직전 주기에 헹굼 단계 관계없음 → 상태 꺼짐, 고장 번호 없음, 취소한 커피의 유닛 복귀를 기다림 아님 (`btn_power`=0, `boiler_temp_dc`=1, `unit_at_home`=1, `unit_at_press`=1, `btn_steam`=0, `pre(pump_on)`=0, `pre(service_state)`=5, `pre(fault_code)`=0, `pre(rinse)`=NoRinse) | `machine_state`=0, `fault_code`=0, `return_wait`=0 | 확인 필요 |
| service-S6062 | 보일러 0.0℃, 스팀 버튼 안 눌림, 물 보충 표시 켜짐, 직전 주기에 온수·스팀 상태 식히는 중, 직전 주기에 취소한 커피의 유닛 복귀를 기다림 아님 → 상태 예열 중, 고장 번호 1(온도 센서), 취소한 커피의 유닛 복귀를 기다림 아님 (`boiler_temp_dc`=0, `btn_steam`=0, `need_water`=1, `pre(service_state)`=5, `pre(return_wait)`=0) | `machine_state`=1, `fault_code`=1, `return_wait`=0 | 확인 필요 |
| service-S6063 | 보일러 145.1℃, 원위치 스위치 0, 물통 빠짐, 물 보충 표시 켜짐, 직전 주기에 온수·스팀 상태 온수 나오는 중, 직전 주기에 취소한 커피의 유닛 복귀를 기다림 예 → 상태 예열 중, 고장 번호 2(과열), 취소한 커피의 유닛 복귀를 기다림 예 (`boiler_temp_dc`=1451, `unit_at_home`=0, `tank_present`=0, `need_water`=1, `pre(service_state)`=1, `pre(return_wait)`=1) | `machine_state`=1, `fault_code`=2, `return_wait`=1 | 확인 필요 |
| service-S6064 | 보일러 0.1℃, 이번 0.1초 유량 0.0mL, 스팀 버튼 안 눌림, 물통 빠짐, 물 보충 표시 켜짐, 켠 뒤로 준비가 된 적 없음, 직전 주기에 추출 밸브 닫힘, 직전 주기에 물이 안 흐른 시간 2.9초 → 상태 예열 중, 고장 번호 3(급수 이상), 취소한 커피의 유닛 복귀를 기다림 아님 (`boiler_temp_dc`=1, `flow_dml`=0, `btn_steam`=0, `tank_present`=0, `need_water`=1, `ready_seen`=0, `pre(valve_brew)`=0, `pre(dry_ms)`=2900) | `machine_state`=1, `fault_code`=3, `return_wait`=0 | 확인 필요 |
| service-S6065 | 보일러 129.0℃, 압착 위치 스위치 0, 스팀 밸브 닫힘, 직전 주기에 히터 꺼짐, 직전 주기에 온수·스팀 상태 스팀 준비, 직전 주기에 기억한 전원 버튼 눌림, 직전 주기에 온수·스팀 상태 경과 19.093초 → 히터 꺼짐, 온수·스팀 상태 스팀 준비 (`boiler_temp_dc`=1290, `unit_at_press`=0, `valve_steam`=0, `pre(heater_on)`=0, `pre(service_state)`=3, `pre(power_seen)`=1, `pre(service_ms)`=19093) | `heater_on`=0, `service_state`=3 | 확인 필요 |
| service-S6066 | 보일러 129.0℃, 스팀 버튼 눌림, 상태 동작 중, 직전 주기에 온수·스팀 상태 식히는 중, 직전 주기에 기억한 전원 버튼 눌림, 직전 주기에 기억한 스팀 버튼 안 눌림, 직전 주기에 헹굼 단계 관계없음 → 히터 켜짐, 온수·스팀 상태 스팀 데우는 중 (`boiler_temp_dc`=1290, `btn_steam`=1, `machine_state`=3, `pre(service_state)`=5, `pre(power_seen)`=1, `pre(steam_seen)`=0, `pre(rinse)`=NoRinse) | `heater_on`=1, `service_state`=2 | 확인 필요 |
| service-S6067 | 보일러 129.0℃, 헹굼 단계 끄기 전에 식히는 중, 직전 주기에 히터 켜짐 → 히터 꺼짐, 온수·스팀 상태 식히는 중 (`boiler_temp_dc`=1290, `rinse`=OffCool, `pre(heater_on)`=1) | `heater_on`=0, `service_state`=5 | 확인 필요 |
| service-S6068 | 보일러 128.9℃, 압착 위치 스위치 0, 스팀 버튼 안 눌림, 직전 주기에 히터 꺼짐, 직전 주기에 온수·스팀 상태 스팀 준비, 직전 주기에 기억한 전원 버튼 눌림, 직전 주기에 온수·스팀 상태 경과 179.899초 → 히터 켜짐, 온수·스팀 상태 스팀 준비 (`boiler_temp_dc`=1289, `unit_at_press`=0, `btn_steam`=0, `pre(heater_on)`=0, `pre(service_state)`=3, `pre(power_seen)`=1, `pre(service_ms)`=179899) | `heater_on`=1, `service_state`=3 | 확인 필요 |
| service-S6069 | 보일러 130.0℃, 압착 위치 스위치 0, 스팀 버튼 안 눌림, 직전 주기에 히터 켜짐, 직전 주기에 온수·스팀 상태 스팀 데우는 중, 직전 주기에 기억한 전원 버튼 눌림, 직전 주기에 온수·스팀 상태 경과 179.899초 → 히터 꺼짐, 온수·스팀 상태 스팀 준비 (`boiler_temp_dc`=1300, `unit_at_press`=0, `btn_steam`=0, `pre(heater_on)`=1, `pre(service_state)`=2, `pre(power_seen)`=1, `pre(service_ms)`=179899) | `heater_on`=0, `service_state`=3 | 확인 필요 |
| service-S6070 | 물통 있음, 남은 물 99mL, 물받이 있음, 물받이 가득 참 아님, 상태 동작 중, 직전 주기에 온수·스팀 상태 스팀 데우는 중, 직전 주기에 온수·스팀 상태 경과 299.9초 → 온수·스팀 상태 식히는 중, 식히는 물 멈춤 (`tank_present`=1, `tank_level_ml`=99, `tray_present`=1, `tray_full`=0, `machine_state`=3, `pre(service_state)`=2, `pre(service_ms)`=299900) | `service_state`=5, `flush_on`=0 | 확인 필요 |
| service-S6071 | 보일러 130.0℃, 압착 위치 스위치 1, 스팀 버튼 안 눌림, 물통 빠짐, 유닛 모터 원위치 방향, 스팀 밸브 열림, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 기억한 전원 버튼 안 눌림, 직전 주기에 기억한 스팀 버튼 안 눌림, 직전 주기에 온수·스팀 상태 경과 119.899초, 직전 주기에 켠 뒤로 준비가 된 적 있음, 직전 주기에 쓰지 않은 시간 1799.9초 → 히터 꺼짐, 온수·스팀 상태 스팀 분출 중, 고장 번호 없음 (`boiler_temp_dc`=1300, `unit_at_press`=1, `btn_steam`=0, `tank_present`=0, `unit_motor`=2, `valve_steam`=1, `pre(fault_code)`=4, `pre(power_seen)`=0, `pre(steam_seen)`=0, `pre(service_ms)`=119899, `pre(ready_seen)`=1, `pre(idle_ms)`=1799900) | `heater_on`=0, `service_state`=4, `fault_code`=0 | 확인 필요 |
| service-S6072 | 전원 버튼 눌림, 보일러 129.9℃, 원위치 스위치 1, 스팀 버튼 눌림, 확인 버튼 안 눌림, 스팀 밸브 열림, 직전 주기에 히터 켜짐, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 기억한 스팀 버튼 눌림 → 히터 켜짐, 온수·스팀 상태 스팀 분출 중, 고장 번호 4(유닛 걸림) (`btn_power`=1, `boiler_temp_dc`=1299, `unit_at_home`=1, `btn_steam`=1, `btn_ack`=0, `valve_steam`=1, `pre(heater_on)`=1, `pre(fault_code)`=4, `pre(steam_seen)`=1) | `heater_on`=1, `service_state`=4, `fault_code`=4 | 확인 필요 |
| service-S6073 | 전원 버튼 안 눌림, 보일러 130.0℃, 원위치 스위치 1, 압착 위치 스위치 1, 스팀 버튼 안 눌림, 확인 버튼 안 눌림, 직전 주기에 온수·스팀 상태 스팀 분출 중, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 온수·스팀 상태 경과 0.1초 → 온수·스팀 상태 없음, 고장 번호 4(유닛 걸림) (`btn_power`=0, `boiler_temp_dc`=1300, `unit_at_home`=1, `unit_at_press`=1, `btn_steam`=0, `btn_ack`=0, `pre(service_state)`=4, `pre(fault_code)`=4, `pre(service_ms)`=100) | `service_state`=0, `fault_code`=4 | 확인 필요 |
| service-S6074 | 전원 버튼 안 눌림, 보일러 95.1℃, 압착 위치 스위치 1, 스팀 버튼 눌림, 헹굼 단계 끄기 전에 식히는 중, 직전 주기에 기억한 전원 버튼 안 눌림, 직전 주기에 기억한 스팀 버튼 안 눌림 → 온수·스팀 상태 식히는 중, 고장 번호 없음 (`btn_power`=0, `boiler_temp_dc`=951, `unit_at_press`=1, `btn_steam`=1, `rinse`=OffCool, `pre(power_seen)`=0, `pre(steam_seen)`=0) | `service_state`=5, `fault_code`=0 | 확인 필요 |
| service-S6075 | 보일러 95.0℃, 압착 위치 스위치 1, 확인 버튼 눌림, 상태 동작 중, 직전 주기에 온수·스팀 상태 식히는 중, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 기억한 전원 버튼 안 눌림, 직전 주기에 기억한 확인 버튼 안 눌림, 직전 주기에 온수·스팀 상태 경과 299.901초, 직전 주기에 켠 뒤로 준비가 된 적 있음, 직전 주기에 쓰지 않은 시간 1799.9초 → 온수·스팀 상태 스팀 데우는 중, 고장 번호 없음 (`boiler_temp_dc`=950, `unit_at_press`=1, `btn_ack`=1, `machine_state`=3, `pre(service_state)`=5, `pre(fault_code)`=4, `pre(power_seen)`=0, `pre(ack_seen)`=0, `pre(service_ms)`=299901, `pre(ready_seen)`=1, `pre(idle_ms)`=1799900) | `service_state`=2, `fault_code`=0 | 확인 필요 |
| service-S6077 | 전원 버튼 안 눌림, 보일러 130.0℃, 원위치 스위치 1, 압착 위치 스위치 1, 스팀 버튼 눌림, 직전 주기에 펌프 꺼짐, 직전 주기에 온수·스팀 상태 식히는 중, 직전 주기에 고장 번호 없음, 직전 주기에 기억한 스팀 버튼 안 눌림, 직전 주기에 헹굼 단계 관계없음 → 온수·스팀 상태 없음, 고장 번호 없음 (`btn_power`=0, `boiler_temp_dc`=1300, `unit_at_home`=1, `unit_at_press`=1, `btn_steam`=1, `pre(pump_on)`=0, `pre(service_state)`=5, `pre(fault_code)`=0, `pre(steam_seen)`=0, `pre(rinse)`=NoRinse) | `service_state`=0, `fault_code`=0 | 확인 필요 |
| service-S6078 | 보일러 130.0℃, 스팀 버튼 눌림, 상태 예열 중, 직전 주기에 온수·스팀 상태 식히는 중, 직전 주기에 기억한 스팀 버튼 안 눌림 → 온수·스팀 상태 없음, 고장 번호 3(급수 이상) (`boiler_temp_dc`=1300, `btn_steam`=1, `machine_state`=1, `pre(service_state)`=5, `pre(steam_seen)`=0) | `service_state`=0, `fault_code`=3 | 확인 필요 |
| service-S6079 | 보일러 130.0℃, 이번 0.1초 유량 0.1mL, 압착 위치 스위치 0, 상태 꺼짐, 직전 주기에 고장 번호 없음, 직전 주기에 반대쪽으로 뺀 횟수 0번, 직전 주기에 헹굼 단계 끄기 전에 식히는 중 → 온수·스팀 상태 없음, 고장 번호 없음 (`boiler_temp_dc`=1300, `flow_dml`=1, `unit_at_press`=0, `machine_state`=0, `pre(fault_code)`=0, `pre(unit_tries)`=0, `pre(rinse)`=OffCool) | `service_state`=0, `fault_code`=0 | 확인 필요 |
| service-S6080 | 전원 버튼 눌림, 원위치 스위치 1, 스팀 버튼 안 눌림, 물통 빠짐, 확인 버튼 안 눌림, 상태 동작 중, 직전 주기에 온수·스팀 상태 식히는 중, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 기억한 스팀 버튼 안 눌림, 직전 주기에 켠 뒤로 준비가 된 적 있음, 직전 주기에 쓰지 않은 시간 1799.9초 → 온수·스팀 상태 식히는 중, 고장 번호 4(유닛 걸림) (`btn_power`=1, `unit_at_home`=1, `btn_steam`=0, `tank_present`=0, `btn_ack`=0, `machine_state`=3, `pre(service_state)`=5, `pre(fault_code)`=4, `pre(steam_seen)`=0, `pre(ready_seen)`=1, `pre(idle_ms)`=1799900) | `service_state`=5, `fault_code`=4 | 확인 필요 |
| service-S6081 | 전원 버튼 안 눌림, 보일러 130.0℃, 이번 0.1초 유량 0.1mL, 원위치 스위치 1, 압착 위치 스위치 1, 직전 주기에 고장 번호 없음, 직전 주기에 헹굼 단계 끄기 전에 식히는 중 → 온수·스팀 상태 없음, 고장 번호 없음 (`btn_power`=0, `boiler_temp_dc`=1300, `flow_dml`=1, `unit_at_home`=1, `unit_at_press`=1, `pre(fault_code)`=0, `pre(rinse)`=OffCool) | `service_state`=0, `fault_code`=0 | 확인 필요 |
| service-S6082 | 보일러 160.1℃, 스팀 버튼 안 눌림, 상태 예열 중, 직전 주기에 온수·스팀 상태 식히는 중 → 온수·스팀 상태 없음, 고장 번호 1(온도 센서) (`boiler_temp_dc`=1601, `btn_steam`=0, `machine_state`=1, `pre(service_state)`=5) | `service_state`=0, `fault_code`=1 | 확인 필요 |
| service-S6083 | 보일러 160.0℃, 스팀 버튼 안 눌림, 상태 예열 중, 직전 주기에 온수·스팀 상태 식히는 중 → 온수·스팀 상태 없음, 고장 번호 2(과열) (`boiler_temp_dc`=1600, `btn_steam`=0, `machine_state`=1, `pre(service_state)`=5) | `service_state`=0, `fault_code`=2 | 확인 필요 |
| service-S6084 | 보일러 145.0℃, 스팀 버튼 안 눌림, 상태 예열 중, 직전 주기에 온수·스팀 상태 식히는 중 → 온수·스팀 상태 없음, 고장 번호 3(급수 이상) (`boiler_temp_dc`=1450, `btn_steam`=0, `machine_state`=1, `pre(service_state)`=5) | `service_state`=0, `fault_code`=3 | 확인 필요 |
| service-S6085 | 전원 버튼 안 눌림, 보일러 145.0℃, 이번 0.1초 유량 0.1mL, 압착 위치 스위치 0, 스팀 버튼 안 눌림, 확인 버튼 눌림, 상태 꺼짐, 직전 주기에 온수·스팀 상태 식히는 중, 직전 주기에 반대쪽으로 뺀 횟수 0번, 직전 주기에 기억한 확인 버튼 안 눌림 → 온수·스팀 상태 없음, 고장 번호 없음 (`btn_power`=0, `boiler_temp_dc`=1450, `flow_dml`=1, `unit_at_press`=0, `btn_steam`=0, `btn_ack`=1, `machine_state`=0, `pre(service_state)`=5, `pre(unit_tries)`=0, `pre(ack_seen)`=0) | `service_state`=0, `fault_code`=0 | 확인 필요 |
| service-S6086 | 전원 버튼 안 눌림, 보일러 145.0℃, 이번 0.1초 유량 0.1mL, 압착 위치 스위치 0, 상태 꺼짐, 직전 주기에 온수·스팀 상태 식히는 중, 직전 주기에 반대쪽으로 빼는 중 아님, 직전 주기에 반대쪽으로 뺀 횟수 2번, 직전 주기에 통이 빠져 유닛 멈춤 아님 → 온수·스팀 상태 없음, 고장 번호 4(유닛 걸림) (`btn_power`=0, `boiler_temp_dc`=1450, `flow_dml`=1, `unit_at_press`=0, `machine_state`=0, `pre(service_state)`=5, `pre(unit_back)`=0, `pre(unit_tries)`=2, `pre(unit_paused)`=0) | `service_state`=0, `fault_code`=4 | 확인 필요 |
| service-S6088 | 보일러 130.0℃, 압착 위치 스위치 0, 확인 버튼 눌림, 상태 꺼짐, 직전 주기에 상태 꺼짐, 직전 주기에 기억한 전원 버튼 안 눌림, 직전 주기에 기억한 확인 버튼 안 눌림 → 온수·스팀 상태 없음, 고장 번호 없음 (`boiler_temp_dc`=1300, `unit_at_press`=0, `btn_ack`=1, `machine_state`=0, `pre(machine_state)`=0, `pre(power_seen)`=0, `pre(ack_seen)`=0) | `service_state`=0, `fault_code`=0 | 확인 필요 |
| service-S6089 | 전원 버튼 눌림, 보일러 130.0℃, 압착 위치 스위치 0, 확인 버튼 눌림, 상태 꺼짐, 직전 주기에 상태 꺼짐, 직전 주기에 기억한 확인 버튼 안 눌림 → 온수·스팀 상태 없음, 고장 번호 없음 (`btn_power`=1, `boiler_temp_dc`=1300, `unit_at_press`=0, `btn_ack`=1, `machine_state`=0, `pre(machine_state)`=0, `pre(ack_seen)`=0) | `service_state`=0, `fault_code`=0 | 확인 필요 |
| service-S6090 | 전원 버튼 눌림, 보일러 130.0℃, 원위치 스위치 1, 압착 위치 스위치 1, 확인 버튼 눌림, 직전 주기에 상태 꺼짐, 직전 주기에 기억한 전원 버튼 안 눌림, 직전 주기에 기억한 확인 버튼 안 눌림 → 온수·스팀 상태 없음, 고장 번호 없음 (`btn_power`=1, `boiler_temp_dc`=1300, `unit_at_home`=1, `unit_at_press`=1, `btn_ack`=1, `pre(machine_state)`=0, `pre(power_seen)`=0, `pre(ack_seen)`=0) | `service_state`=0, `fault_code`=0 | 확인 필요 |
| service-S6091 | 전원 버튼 눌림, 보일러 160.1℃, 상태 예열 중, 직전 주기에 고장 번호 1(온도 센서), 직전 주기에 기억한 전원 버튼 안 눌림 → 온수·스팀 상태 없음, 고장 번호 1(온도 센서) (`btn_power`=1, `boiler_temp_dc`=1601, `machine_state`=1, `pre(fault_code)`=1, `pre(power_seen)`=0) | `service_state`=0, `fault_code`=1 | 확인 필요 |
| service-S6092 | 전원 버튼 눌림, 보일러 160.1℃, 상태 예열 중, 직전 주기에 고장 번호 2(과열), 직전 주기에 기억한 전원 버튼 안 눌림 → 온수·스팀 상태 없음, 고장 번호 2(과열) (`btn_power`=1, `boiler_temp_dc`=1601, `machine_state`=1, `pre(fault_code)`=2, `pre(power_seen)`=0) | `service_state`=0, `fault_code`=2 | 확인 필요 |
| service-S6093 | 전원 버튼 눌림, 확인 버튼 안 눌림, 상태 동작 중, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 기억한 전원 버튼 안 눌림 → 온수·스팀 상태 식히는 중, 고장 번호 4(유닛 걸림) (`btn_power`=1, `btn_ack`=0, `machine_state`=3, `pre(fault_code)`=4, `pre(power_seen)`=0) | `service_state`=5, `fault_code`=4 | 확인 필요 |
| service-S6094 | 전원 버튼 눌림, 보일러 144.9℃, 상태 예열 중, 직전 주기에 고장 번호 3(급수 이상), 직전 주기에 기억한 전원 버튼 안 눌림 → 온수·스팀 상태 없음, 고장 번호 3(급수 이상) (`btn_power`=1, `boiler_temp_dc`=1449, `machine_state`=1, `pre(fault_code)`=3, `pre(power_seen)`=0) | `service_state`=0, `fault_code`=3 | 확인 필요 |
| service-S6095 | 보일러 130.0℃, 압착 위치 스위치 0, 스팀 버튼 눌림, 고장 번호 4(유닛 걸림), 직전 주기에 온수·스팀 상태 식히는 중, 직전 주기에 기억한 전원 버튼 눌림, 직전 주기에 기억한 스팀 버튼 안 눌림, 직전 주기에 헹굼 단계 관계없음 → 히터 꺼짐, 온수·스팀 상태 스팀 데우는 중 (`boiler_temp_dc`=1300, `unit_at_press`=0, `btn_steam`=1, `fault_code`=4, `pre(service_state)`=5, `pre(power_seen)`=1, `pre(steam_seen)`=0, `pre(rinse)`=NoRinse) | `heater_on`=0, `service_state`=2 | 확인 필요 |
| service-S6096 | 보일러 130.0℃, 남은 물 99mL, 찌꺼기통 빠짐, 온수 밸브 열림 → 히터 꺼짐, 온수·스팀 상태 온수 나오는 중 (`boiler_temp_dc`=1300, `tank_level_ml`=99, `grounds_present`=0, `valve_hot_water`=1) | `heater_on`=0, `service_state`=1 | 확인 필요 |
| service-S6097 | 이번 0.1초 유량 1.0mL, 온수 밸브 열림, 아메리카노 온수 없음, 식히는 물 멈춤, 직전 주기에 온수·스팀 상태 없음 → 온수·스팀 상태 온수 나오는 중, 내보낸 온수 0.0mL (`flow_dml`=10, `valve_hot_water`=1, `pour`=NoPour, `flush_on`=0, `pre(service_state)`=0) | `service_state`=1, `hot_water_dml`=0 | 확인 필요 |
| service-S7001 | 보일러 91.9℃, 스팀 버튼 안 눌림, 헹굼 단계 켤 때 헹굼을 기다림, 직전 주기에 온수·스팀 상태 식히는 중, 직전 주기에 고장 번호 없음 → 상태 예열 중, 고장 번호 없음, 취소한 커피의 유닛 복귀를 기다림 아님 (`boiler_temp_dc`=919, `btn_steam`=0, `rinse`=StartWait, `pre(service_state)`=5, `pre(fault_code)`=0) | `machine_state`=1, `fault_code`=0, `return_wait`=0 | 확인 필요 |
| service-S7002 | 전원 버튼 눌림, 보일러 91.9℃, 확인 버튼 안 눌림, 히터 켜짐, 온수·스팀 상태 없음, 직전 주기에 온수·스팀 상태 식히는 중, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 헹굼 단계 관계없음 → 상태 준비, 고장 번호 4(유닛 걸림), 취소한 커피의 유닛 복귀를 기다림 아님 (`btn_power`=1, `boiler_temp_dc`=919, `btn_ack`=0, `heater_on`=1, `service_state`=0, `pre(service_state)`=5, `pre(fault_code)`=4, `pre(rinse)`=NoRinse) | `machine_state`=2, `fault_code`=4, `return_wait`=0 | 확인 필요 |
| service-S7003 | 보일러 0.1℃, 스팀 버튼 안 눌림, 헹굼 단계 켤 때 헹구는 중, 직전 주기에 유닛 모터 압착 방향 → 상태 동작 중, 고장 번호 없음, 취소한 커피의 유닛 복귀를 기다림 아님 (`boiler_temp_dc`=1, `btn_steam`=0, `rinse`=StartRinse, `pre(unit_motor)`=1) | `machine_state`=3, `fault_code`=0, `return_wait`=0 | 확인 필요 |
| service-S7004 | 보일러 0.0℃, 스팀 버튼 안 눌림, 물 보충 표시 켜짐, 직전 주기에 온수·스팀 상태 식히는 중, 직전 주기에 취소한 커피의 유닛 복귀를 기다림 아님, 직전 주기에 헹굼 단계 관계없음 → 상태 예열 중, 고장 번호 1(온도 센서), 취소한 커피의 유닛 복귀를 기다림 아님 (`boiler_temp_dc`=0, `btn_steam`=0, `need_water`=1, `pre(service_state)`=5, `pre(return_wait)`=0, `pre(rinse)`=NoRinse) | `machine_state`=1, `fault_code`=1, `return_wait`=0 | 확인 필요 |
| service-S7005 | 보일러 0.1℃, 이번 0.1초 유량 0.0mL, 스팀 버튼 안 눌림, 물 보충 표시 켜짐, 헹굼 단계 관계없음, 켠 뒤로 준비가 된 적 없음, 직전 주기에 온수·스팀 상태 식히는 중, 직전 주기에 물이 안 흐른 시간 2.9초 → 상태 예열 중, 고장 번호 3(급수 이상), 취소한 커피의 유닛 복귀를 기다림 아님 (`boiler_temp_dc`=1, `flow_dml`=0, `btn_steam`=0, `need_water`=1, `rinse`=NoRinse, `ready_seen`=0, `pre(service_state)`=5, `pre(dry_ms)`=2900) | `machine_state`=1, `fault_code`=3, `return_wait`=0 | 확인 필요 |
| service-S7007 | 전원 버튼 눌림, 보일러 95.1℃, 히터 켜짐, 직전 주기에 온수·스팀 상태 식히는 중, 직전 주기에 고장 번호 없음, 직전 주기에 이번 유닛 동작 시간 0.999초 → 온수·스팀 상태 스팀 데우는 중, 고장 번호 없음 (`btn_power`=1, `boiler_temp_dc`=951, `heater_on`=1, `pre(service_state)`=5, `pre(fault_code)`=0, `pre(move_ms)`=999) | `service_state`=2, `fault_code`=0 | 확인 필요 |
| service-S7008 | 보일러 95.1℃, 스팀 버튼 눌림, 상태 예열 중, 직전 주기에 온수·스팀 상태 식히는 중, 직전 주기에 기억한 스팀 버튼 안 눌림, 직전 주기에 헹굼 단계 관계없음 → 온수·스팀 상태 없음, 고장 번호 3(급수 이상) (`boiler_temp_dc`=951, `btn_steam`=1, `machine_state`=1, `pre(service_state)`=5, `pre(steam_seen)`=0, `pre(rinse)`=NoRinse) | `service_state`=0, `fault_code`=3 | 확인 필요 |
| service-S7009 | 보일러 95.1℃, 스팀 버튼 눌림, 히터 꺼짐, 유닛 모터 원위치 방향, 헹굼 단계 관계없음, 직전 주기에 온수·스팀 상태 식히는 중 → 온수·스팀 상태 식히는 중, 고장 번호 없음 (`boiler_temp_dc`=951, `btn_steam`=1, `heater_on`=0, `unit_motor`=2, `rinse`=NoRinse, `pre(service_state)`=5) | `service_state`=5, `fault_code`=0 | 확인 필요 |
| service-S20001 | 보일러 145.0℃, 원위치 스위치 0, 온수 버튼 눌림, 물통 있음, 남은 물 100mL, 물받이 있음, 물받이 가득 참 아님, 상태 꺼짐, 직전 주기에 상태 준비, 직전 주기에 이번 유닛 동작 시간 7.9초, 직전 주기에 반대쪽으로 뺀 횟수 2번, 직전 주기에 통이 빠져 유닛 멈춤 아님, 직전 주기에 기억한 온수 버튼 안 눌림 → 온수·스팀 상태 없음, 고장 번호 4(유닛 걸림) (`boiler_temp_dc`=1450, `unit_at_home`=0, `btn_hot_water`=1, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `machine_state`=0, `pre(machine_state)`=2, `pre(move_ms)`=7900, `pre(unit_tries)`=2, `pre(unit_paused)`=0, `pre(hot_water_seen)`=0) | `service_state`=0, `fault_code`=4 | 확인 필요 |
| service-S20003 | 전원 버튼 안 눌림, 보일러 144.9℃, 원위치 스위치 1, 압착 위치 스위치 1, 온수 버튼 눌림, 물통 있음, 남은 물 100mL, 물받이 있음, 물받이 가득 참 아님, 확인 버튼 안 눌림, 직전 주기에 상태 준비, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 기억한 온수 버튼 안 눌림 → 온수·스팀 상태 없음, 고장 번호 4(유닛 걸림) (`btn_power`=0, `boiler_temp_dc`=1449, `unit_at_home`=1, `unit_at_press`=1, `btn_hot_water`=1, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `btn_ack`=0, `pre(machine_state)`=2, `pre(fault_code)`=4, `pre(hot_water_seen)`=0) | `service_state`=0, `fault_code`=4 | 확인 필요 |
| service-S20004 | 보일러 145.0℃, 원위치 스위치 0, 스팀 버튼 눌림, 물통 빠짐, 확인 버튼 안 눌림, 상태 꺼짐, 직전 주기에 상태 준비, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 기억한 스팀 버튼 안 눌림 → 온수·스팀 상태 없음, 고장 번호 4(유닛 걸림) (`boiler_temp_dc`=1450, `unit_at_home`=0, `btn_steam`=1, `tank_present`=0, `btn_ack`=0, `machine_state`=0, `pre(machine_state)`=2, `pre(fault_code)`=4, `pre(steam_seen)`=0) | `service_state`=0, `fault_code`=4 | 확인 필요 |
| service-S20006 | 전원 버튼 안 눌림, 보일러 145.0℃, 원위치 스위치 1, 압착 위치 스위치 1, 스팀 버튼 눌림, 물통 빠짐, 직전 주기에 상태 준비, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 기억한 스팀 버튼 안 눌림, 직전 주기에 기억한 확인 버튼 눌림 → 온수·스팀 상태 없음, 고장 번호 4(유닛 걸림) (`btn_power`=0, `boiler_temp_dc`=1450, `unit_at_home`=1, `unit_at_press`=1, `btn_steam`=1, `tank_present`=0, `pre(machine_state)`=2, `pre(fault_code)`=4, `pre(steam_seen)`=0, `pre(ack_seen)`=1) | `service_state`=0, `fault_code`=4 | 확인 필요 |
| service-S20007 | 원위치 스위치 0, 스팀 버튼 눌림, 헹굼 단계 StartCool, 직전 주기에 이번 유닛 동작 시간 7.9초, 직전 주기에 반대쪽으로 뺀 횟수 2번, 직전 주기에 통이 빠져 유닛 멈춤 아님, 직전 주기에 기억한 스팀 버튼 안 눌림 → 온수·스팀 상태 식히는 중, 고장 번호 4(유닛 걸림) (`unit_at_home`=0, `btn_steam`=1, `rinse`=StartCool, `pre(move_ms)`=7900, `pre(unit_tries)`=2, `pre(unit_paused)`=0, `pre(steam_seen)`=0) | `service_state`=5, `fault_code`=4 | 확인 필요 |
| service-S30001 | 온수 밸브 열림, 건너뛴 켤 때 헹굼이 남음 예, 직전 주기에 상태 준비, 직전 주기에 고장 번호 없음, 직전 주기에 이번 유닛 동작 시간 0.999초 → 온수·스팀 상태 온수 나오는 중, 고장 번호 없음 (`valve_hot_water`=1, `rinse_owed`=1, `pre(machine_state)`=2, `pre(fault_code)`=0, `pre(move_ms)`=999) | `service_state`=1, `fault_code`=0 | 확인 필요 |
| service-S30002 | 에스프레소 버튼 안 눌림, 온수 버튼 눌림, 남은 물 100mL, 상태 예열 중, 헹굼 단계 경과 0초, 직전 주기에 상태 준비, 직전 주기에 기억한 온수 버튼 안 눌림 → 온수·스팀 상태 없음, 고장 번호 없음 (`btn_espresso`=0, `btn_hot_water`=1, `tank_level_ml`=100, `machine_state`=1, `rinse_ms`=0, `pre(machine_state)`=2, `pre(hot_water_seen)`=0) | `service_state`=0, `fault_code`=0 | 확인 필요 |
| service-S30003 | 물통 있음, 남은 물 100mL, 온수 밸브 닫힘, 물받이 표시 꺼짐, 건너뛴 켤 때 헹굼이 남음 예, 쓰지 않은 시간 0초, 직전 주기에 상태 준비, 직전 주기에 고장 번호 없음, 직전 주기에 이번 유닛 동작 시간 7.899초 → 온수·스팀 상태 스팀 데우는 중, 고장 번호 없음 (`tank_present`=1, `tank_level_ml`=100, `valve_hot_water`=0, `need_tray`=0, `rinse_owed`=1, `idle_ms`=0, `pre(machine_state)`=2, `pre(fault_code)`=0, `pre(move_ms)`=7899) | `service_state`=2, `fault_code`=0 | 확인 필요 |
| service-S30004 | 에스프레소 버튼 안 눌림, 보일러 145.0℃, 온수 버튼 안 눌림, 스팀 버튼 눌림, 아메리카노 버튼 안 눌림, 상태 예열 중, 직전 주기에 상태 준비, 직전 주기에 기억한 스팀 버튼 안 눌림 → 온수·스팀 상태 없음, 고장 번호 없음 (`btn_espresso`=0, `boiler_temp_dc`=1450, `btn_hot_water`=0, `btn_steam`=1, `btn_americano`=0, `machine_state`=1, `pre(machine_state)`=2, `pre(steam_seen)`=0) | `service_state`=0, `fault_code`=0 | 확인 필요 |

<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# supply 물통, 물받이, 찌꺼기통

세 통의 상태를 표시하고, 문제가 있으면 관련된 동작을 시작하지 않는다. 막힌 버튼은 누르지 않은 것과 같으며 기억하지 않는다. 만드는 중에 물통이 빠지면 취소하고, 물받이나 찌꺼기통이 빠지면 커피를 멈추었다가 이어서 만든다(멈춤은 brew의 BREW-015부터 BREW-021이 정한다). 온수 중에 물통이나 물받이가 빠지면 끝내는 것은 `HotWaterDone`과 SVC-006, SVC-007이 정하고, 아메리카노 온수는 BREW-029와 SVC-026이 정하고, 식히는 물은 SVC-024가 정한다. 합격 기준은 따로 적지 않으면 `power_save_sw`가 0(절전 꺼짐)인 때의 것이다. 절전일 때 달라지는 것은 powersave에 모아 적었다.

상태: draft · 요구사항 12개 · 계약이 있는 요구사항 12개

## 요구사항

### SUP-001 물 보충 표시

**While** `machine_state`가 0(꺼짐)이 아니고, `WaterLow`이거나 `notice_ms`가 0보다 큰 동안, 제어기는 `need_water`를 1로 하고, 그 밖의 경우에는 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 물을 채우거나 물통을 끼워야 함을 알린다
- **검증:** 시험: 켜진 상태에서 물이 99mL이거나 물통이 빠진 주기에 1, 물통이 끼워져 있고 100mL인 주기에 0이다. 아메리카노에 쓸 물이 모자라 시작하지 않으면 100mL 이상이어도 5초 동안 1이다. 꺼짐에서는 늘 0이다
- **출처:** REQ-17, REQ-25, REQ-25-A1, REQ-22-A1, REQ-18-A1, REQ-18-A7, REQ-26-A7, REQ-26-A13, REQ-26-A16, REQ-41-A3, REQ-59-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `machine_state != 0 and (WaterLow or notice_ms > ms(0))` | `need_water == 1` | 조건부 증명 |
| C2 | `not (machine_state != 0 and (WaterLow or notice_ms > ms(0)))` | `need_water == 0` | 조건부 증명 |

### SUP-002 물받이 표시

**While** `machine_state`가 0(꺼짐)이 아니고 `TrayBad`인 동안, 제어기는 `need_tray`를 1로 하고, 그 밖의 경우에는 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 물받이를 비우거나 끼워야 함을 알린다
- **검증:** 시험: 켜진 상태에서 물받이가 빠지거나 가득 찬 주기에 1, 끼워져 있고 가득 차지 않은 주기에 0이다. 꺼짐에서는 늘 0이다
- **출처:** REQ-19, REQ-25, REQ-25-A1, REQ-18-A6, REQ-26-A16, REQ-41-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `machine_state != 0 and TrayBad` | `need_tray == 1` | 조건부 증명 |
| C2 | `not (machine_state != 0 and TrayBad)` | `need_tray == 0` | 조건부 증명 |

### SUP-003 찌꺼기통 비우기 표시

**While** `machine_state`가 0(꺼짐)이 아니고 `grounds_count`가 10인 동안, 제어기는 `need_grounds`를 1로 하고, 그 밖의 경우에는 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 찌꺼기통을 비워야 함을 알린다
- **검증:** 시험: 10번째 잔이 끝나 준비나 예열 중이 된 주기에 1이고, 9번째 잔이 끝난 뒤와 10번째 잔을 만드는 동안에는 0이다. 9잔이 쌓인 상태에서 2잔을 만들면 만드는 동안 0이고 끝난 주기에 1이다. 10번째 잔 뒤에 꺼지면 다시 켠 주기에 1이다
- **출처:** REQ-21, REQ-25, REQ-25-A1, REQ-21-A1, REQ-21-A2, REQ-22-A1, REQ-21-A3, REQ-28-A3, REQ-28-A4, REQ-26-A16, REQ-41-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `machine_state != 0 and grounds_count >= 10` | `need_grounds == 1` | 조건부 증명 |
| C2 | `not (machine_state != 0 and grounds_count >= 10)` | `need_grounds == 0` | 조건부 증명 |

### SUP-004 찌꺼기통이 빠진 시간 재기

**While** `grounds_present`가 0인 동안, 제어기는 `machine_state`와 관계없이 `grounds_out_ms`를 직전 값에 100 ms를 더한 값(5000 ms를 넘으면 5000 ms)으로 하고, `grounds_present`가 1이면 0 ms로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 통을 비웠는지, 잠깐 건드렸는지 가려낸다
- **검증:** 시험: 꺼짐과 켜짐 모두에서 통이 연속 50주기 빠져 있다가 끼워지면 비운 것으로 보고, 49주기이면 아니다. 3초씩 두 번 빼면 비운 것이 아니다
- **출처:** REQ-22, REQ-23, REQ-23-A1, REQ-22-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `grounds_present == 0` | `grounds_out_ms == min(pre(grounds_out_ms) + ms(100), ms(5000))` | 증명됨 |
| C2 | `grounds_present == 1` | `grounds_out_ms == ms(0)` | 증명됨 |

### SUP-005 원두를 쓴 음료인지 기억

**While** `phase`가 Idle이 아니고, 직전 주기의 `cup_ground`가 1이거나 이번 주기의 `grinder_on`이 1이거나, 이번 주기의 `phase`가 Press인 동안, 제어기는 `cup_ground`를 1로 하고, 그 밖의 경우에는 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 원두를 간 잔은 취소되어도 찌꺼기가 나온다
- **검증:** 시험: 분쇄를 1주기라도 한 뒤 취소된 잔은 세고, 원위치를 기다리다 취소된 잔은 세지 않는다. 유닛에 남은 원두만으로 만들어 그라인더가 돌지 않은 음료도 센다
- **출처:** REQ-54-A3, REQ-21-A1, REQ-29-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `phase != 'Idle' and (pre(cup_ground) == 1 or grinder_on == 1 or phase == 'Press')` | `cup_ground == 1` | 조건부 증명 |
| C2 | `not (phase != 'Idle' and (pre(cup_ground) == 1 or grinder_on == 1 or phase == 'Press'))` | `cup_ground == 0` | 조건부 증명 |

### SUP-006 잔 수 세기

**While** 직전 주기의 `cup_ground`가 1이고 이번 주기의 `phase`가 Idle인 동안, 제어기는 `grounds_count`를, 만들던 잔의 수(직전 주기의 `two_cup`이 0이면 1, 1이면 2)로 세어, `BinEmptied`이면 그 수로, 아니면 직전 값에 그 수를 더한 값(10을 넘으면 10)으로 하고, 그 밖의 경우에는 `BinEmptied`이면 0으로, 아니면 직전 값으로 유지해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 통에 쌓인 찌꺼기의 양을 잔 수로 짐작한다
- **검증:** 시험: 음료가 끝날 때마다 1잔이면 1, 2잔이면 2가 늘고 10에서 멈춘다. 꺼진 동안 통을 5.0초 뺐다가 끼우면 0이 되고, 4.9초이면 그대로이다. 분쇄 중에 고장으로 멈추거나 물통이 빠져 취소된 잔도 센다
- **출처:** REQ-54-A3, REQ-21, REQ-43-A4, REQ-22, REQ-23, REQ-21-A1, REQ-22-A1, REQ-23-A1, REQ-24-A2, REQ-18-A6, REQ-28-A2, REQ-28-A3, REQ-28-A4, REQ-28-A5, REQ-26-A16, REQ-26-A15

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `BinEmptied and pre(cup_ground) == 1 and phase == 'Idle'` | `grounds_count == 1 + pre(two_cup)` | 조건부 증명 |
| C2 | `BinEmptied and not (pre(cup_ground) == 1 and phase == 'Idle')` | `grounds_count == 0` | 조건부 증명 |
| C3 | `not BinEmptied and pre(cup_ground) == 1 and phase == 'Idle'` | `grounds_count == min(pre(grounds_count) + 1 + pre(two_cup), 10)` | 조건부 증명 |
| C4 | `not BinEmptied and not (pre(cup_ground) == 1 and phase == 'Idle')` | `grounds_count == pre(grounds_count)` | 조건부 증명 |

### SUP-007 통에 문제가 있거나 고장이면 에스프레소를 시작하지 않음

**While** 직전 주기의 `machine_state`가 2(준비)이고 `WaterLow`이거나 `TrayBad`이거나 `GroundsBad`이거나 `fault_code`가 0이 아닌 동안, **When** `EspressoPress`가 일어나면, 제어기는 `phase`를 Idle로 두어야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 물이 없거나 물과 찌꺼기를 받을 곳이 없는데 커피를 만들지 않는다
- **검증:** 시험: 물통 빠짐, 물 99mL, 물받이 빠짐, 물받이 가득 참, 찌꺼기통 빠짐, 10잔, 유닛 걸림 각각에서 에스프레소 버튼을 눌러도 누르지 않았을 때와 모든 출력이 같다. 버튼을 누른 채 원인을 없애도 시작하지 않는다
- **출처:** REQ-18, REQ-20, REQ-24, REQ-20-A2, REQ-28-A3, REQ-41-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(machine_state) == 2 and EspressoPress and (WaterLow or TrayBad or GroundsBad or fault_code != 0)` | `phase == 'Idle'` | 조건부 증명 |

### SUP-008 물통이나 물받이에 문제가 있으면 온수를 시작하지 않음

**While** 직전 주기의 `machine_state`가 2(준비)이고 `WaterLow`이거나 `TrayBad`인 동안, **When** `HotWaterPress`가 일어나면, 제어기는 `service_state`를 1(온수 나오는 중)로 하지 않아야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 물 없이 펌프를 돌리거나 물받이를 넘치게 하지 않는다
- **검증:** 시험: 물통 빠짐, 물 99mL, 물받이 빠짐, 물받이 가득 참 각각에서 온수 버튼을 눌러도 누르지 않았을 때와 모든 출력이 같다
- **출처:** REQ-18, REQ-20, REQ-20-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(machine_state) == 2 and HotWaterPress and (WaterLow or TrayBad)` | `service_state != 1` | 조건부 증명 |

### SUP-009 추출 전에 물통이 빠지면 취소

**While** `machine_state`가 3(동작 중)이고 `service_state`가 0이며 직전 주기의 `phase`가 WaitHome, Grind, Press 중 하나인 동안, **If** `tank_present`가 0이면, 제어기는 다른 단계 조건과 관계없이 같은 주기에 `phase`를 Return으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 물 없이는 커피를 만들 수 없으므로 유닛을 제자리로 돌리고 끝낸다
- **검증:** 시험: 분쇄 3초째에 물통을 빼면 그 주기에 그라인더가 멈추고 다음 주기에 준비가 된다. 물받이와 찌꺼기통이 끼워진 채 압착 위치로 가는 중에 빼면 그 주기에 모터가 원위치 방향으로 바뀌고 원위치에 닿으면 준비가 된다. 아메리카노와 라떼도 같고 온수와 우유는 나오지 않는다. 물받이나 찌꺼기통도 빠져 있으면 끼운 주기부터 원위치 방향으로 켜진다
- **출처:** REQ-43-A4, REQ-18-A2, REQ-18-A6, REQ-26-A6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `machine_state == 3 and service_state == 0 and pre(phase) in {'WaitHome', 'Grind', 'Press'} and tank_present == 0` | `phase == 'Return'` | 조건부 증명 |

### SUP-010 추출 중에 물통이 빠지면 취소

**While** `machine_state`가 3(동작 중)이고 `service_state`가 0이며 직전 주기의 `phase`가 Brew인 동안, **If** `tank_present`가 0이면, 제어기는 같은 주기에 `phase`를 Rest로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 물 없이 펌프를 돌리지 않는다
- **검증:** 시험: 추출 중 물통을 뺀 주기에 펌프가 멈추고, 1초 뒤 다시 끼워도 펌프가 돌지 않는다. 물통을 뺀 주기부터 20주기 동안 모터가 멈춰 있고 21번째 주기에 원위치 방향으로 켜진다
- **출처:** REQ-43-A4, REQ-18-A2, REQ-18-A6, REQ-26-A6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `machine_state == 3 and service_state == 0 and pre(phase) == 'Brew' and tank_present == 0` | `phase == 'Rest'` | 조건부 증명 |

### SUP-011 통이나 물에 문제가 있거나 고장이면 아메리카노를 시작하지 않음

**While** 직전 주기의 `machine_state`가 2(준비)이고 `EspressoOrder`와 `LatteOrder`가 모두 아니며, `WaterLow`이거나 `AmericanoShort`이거나 `TrayBad`이거나 `GroundsBad`이거나 `fault_code`가 0이 아닌 동안, **When** `AmericanoPress`가 일어나면, 제어기는 `phase`를 Idle로 두어야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 물이 모자라거나 물과 찌꺼기를 받을 곳이 없는데 커피를 만들지 않는다
- **검증:** 시험: 1잔은 물이 159mL이면 시작하지 않고 160mL이면 시작한다. 2잔은 319mL이면 시작하지 않고 320mL이면 시작한다. 물통 빠짐, 물 99mL, 물받이 빠짐, 물받이 가득 참, 찌꺼기통 빠짐, 10잔, 유닛 걸림에서도 시작하지 않는다. 9잔이면 2잔도 시작한다
- **출처:** REQ-43-A4, REQ-26-A7, REQ-26-A9, REQ-18, REQ-20, REQ-24, REQ-26-A16, REQ-41-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(machine_state) == 2 and AmericanoPress and not EspressoOrder and not LatteOrder and (WaterLow or AmericanoShort or TrayBad or GroundsBad or fault_code != 0)` | `phase == 'Idle'` | 조건부 증명 |

### SUP-012 아메리카노에 쓸 물이 모자라면 5초 알림

**While** 직전 주기의 `machine_state`가 2(준비)이고 `PowerPress`와 `AutoOff`와 `EspressoOrder`와 `WorkStop`이 모두 아닌 동안, **When** `AmericanoShort`이면, 제어기는 `notice_ms`를 5000 ms로 하고, 그 밖의 경우에는 `machine_state`가 0(꺼짐)이면 0 ms로, 아니면 직전 값에서 100 ms를 뺀 값(0 ms보다 작으면 0 ms)으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 100mL 이상 남아 표시가 꺼져 있는데 아메리카노가 시작되지 않는 까닭을 알린다
- **검증:** 시험: 물이 150mL일 때 1잔 아메리카노를 누르면 누른 주기부터 연속 50주기 `need_water`가 1이고 51번째 주기에 0이다. 그동안 `machine_state`는 2이고, 에스프레소를 누르면 만든다
- **출처:** REQ-26-A7, REQ-26-A13, REQ-26-A16, REQ-43-A7

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(machine_state) == 2 and AmericanoShort and not PowerPress and not AutoOff and not EspressoOrder and not WorkStop` | `notice_ms == ms(5000)` | 조건부 증명 |
| C2 | `not (pre(machine_state) == 2 and AmericanoShort and not PowerPress and not AutoOff and not EspressoOrder and not WorkStop) and machine_state == 0` | `notice_ms == ms(0)` | 조건부 증명 |
| C3 | `not (pre(machine_state) == 2 and AmericanoShort and not PowerPress and not AutoOff and not EspressoOrder and not WorkStop) and machine_state != 0` | `notice_ms == max(pre(notice_ms) - ms(100), ms(0))` | 조건부 증명 |

## 증명된 성질

| ID | 성질 | 식 | 판정 |
|---|---|---|---|
| SUP-P1 | 물통이 빠져 있으면 펌프가 돌지 않고, 물이 100mL 미만이면 멈춰 있던 펌프는 만들던 커피나 이미 내보내기 시작한 석회 제거 물에서만 켜진다 | `implies(tank_present == 0, pump_on == 0) and implies(tank_level_ml < 100 and pump_on == 1 and pre(pump_on) == 0, pre(phase) != 'Idle' or (descale in {'Dose', 'Flush'} and pre(descale_dml) > 0))` | 증명됨 (2단계 귀납) |
| SUP-P2 | 물받이가 빠져 있으면 펌프가 돌지 않고, 물받이가 가득 차 있으면 식히는 물이 나오지 않는다 | `implies(tray_present == 0, pump_on == 0) and implies(tray_full == 1 and service_state == 5, valve_hot_water == 0)` | 증명됨 (1단계 귀납) |
| SUP-P3 | 그라인더가 도는 동안 찌꺼기통은 끼워져 있고, 커피를 만드는 동안 쌓인 잔 수는 9 이하이다 | `implies(grinder_on == 1, grounds_present == 1) and implies(phase != 'Idle', grounds_count <= 9)` | 증명됨 (2단계 귀납) |
| SUP-P4 | 커피를 만드는 중에 유닛이 원위치 방향으로 움직이는 동안 찌꺼기통은 끼워져 있다 | `implies(phase != 'Idle' and unit_motor == 2, grounds_present == 1)` | 증명됨 (1단계 귀납) |
| SUP-P5 | 준비 상태에서 에스프레소나 아메리카노 버튼을 눌렀는데 기기가 꺼지지도 동작하지도 않으면, 세 표시 가운데 하나가 켜져 있거나 찌꺼기통이 빠져 있거나 고장 번호가 떠 있거나, 건너뛴 켤 때 헹굼을 하려고 예열 중으로 바뀌었다 | `implies(pre(machine_state) == 2 and (EspressoPress or AmericanoPress) and machine_state in {1, 2}, need_water == 1 or need_tray == 1 or need_grounds == 1 or grounds_present == 0 or fault_code != 0 or (machine_state == 1 and rinse == 'StartWait'))` | 증명됨 (1단계 귀납) |
| SUP-P6 | 꺼지지 않은 준비 상태에서 스팀 버튼을 누르면, 고장 번호 1, 2, 3이거나 건너뛴 켤 때 헹굼을 하려고 예열 중으로 바뀐 때가 아닌 한 늘 커피, 온수, 스팀 가운데 하나가 시작된다 | `implies(pre(machine_state) == 2 and SteamPress and machine_state != 0 and not HardFault and rinse != 'StartWait', machine_state == 3)` | 증명됨 (1단계 귀납) |

## 확인한 상황

솔버가 조건마다 경계의 안팎을 골라 사람에게 보여 준 예입니다. 빌드할 때마다 계약이 지금도 같은 결과를 내는지 다시 증명합니다.

| ID | 상황 | 결과 | 사람 확인 |
|---|---|---|---|
| supply-S9 | 상태 준비, 직전 주기에 이번 잔에서 분쇄함 맞음 → 그라인더 정지, 단계 만들지 않음, 이번 잔에서 분쇄함 아님 (`machine_state`=2, `pre(cup_ground)`=1) | `grinder_on`=0, `phase`=Idle, `cup_ground`=0 | 확인 필요 |
| supply-S10 | 유닛 모터 압착 방향, 직전 주기에 이번 잔에서 분쇄함 맞음, 직전 주기에 반대쪽으로 뺀 횟수 0번, 직전 주기에 이번 유닛 동작 시간 0초 → 그라인더 정지, 단계 압착 위치로 이동, 이번 잔에서 분쇄함 맞음 (`unit_motor`=1, `pre(cup_ground)`=1, `pre(unit_tries)`=0, `pre(move_ms)`=0) | `grinder_on`=0, `phase`=Press, `cup_ground`=1 | 확인 필요 |
| supply-S12 | 원위치 스위치 1, 물통 끼워짐, 물받이 끼워짐, 찌꺼기통 끼워짐, 상태 동작 중, 직전 주기에 단계 원위치 대기, 직전 주기에 이번 잔에서 분쇄함 아님 (유닛에 남은 원두 없음), 절전 꺼짐 → 그라인더 회전, 단계 분쇄, 이번 잔에서 분쇄함 맞음 (`power_save_sw`=0, `unit_at_home`=1, `tank_present`=1, `tray_present`=1, `grounds_present`=1, `machine_state`=3, `pre(phase)`=WaitHome, `pre(cup_ground)`=0, `pre(bean_ms)`=0) | `grinder_on`=1, `phase`=Grind, `cup_ground`=1 | 확인 필요 |
| supply-S13 | 물통 빠짐, 물 보충 표시 꺼짐, 직전 주기에 단계 압착 위치로 이동 → 상태 꺼짐, 단계 만들지 않음 (`tank_present`=0, `need_water`=0, `pre(phase)`=Press) | `machine_state`=0, `phase`=Idle | 확인 필요 |
| supply-S901 | 추출하던 중 15mL에서 물통을 뺌, 직전 주기에 물이 안 흐른 시간 0초 → 바로 펌프를 멈추고 압력을 빼는 단계로 가며, 물통을 다시 끼워도 이어서 내리지 않는다 (`btn_power`=0, `boiler_temp_dc`=930, `flow_dml`=0, `unit_at_home`=0, `unit_at_press`=1, `tank_present`=0, `tray_present`=1, `grounds_present`=1, `pre(machine_state)`=3, `pre(phase)`=Brew, `pre(phase_ms)`=5000, `pre(valve_brew)`=1, `pre(unit_motor)`=0, `pre(water_dml)`=150, `pre(dry_ms)`=0) | `machine_state`=3, `phase`=Rest, `pump_on`=0 | 확인 필요 |
| supply-S902 | 유닛이 원위치인 채 분쇄 3초째에 물통을 뺌 → 바로 그라인더를 멈추고 취소한다 (`boiler_temp_dc`=930, `unit_at_home`=1, `unit_at_press`=0, `tank_present`=0, `pre(machine_state)`=3, `pre(phase)`=Grind, `pre(phase_ms)`=2900, `pre(unit_motor)`=0) | `machine_state`=3, `phase`=Return, `grinder_on`=0, `unit_motor`=0 | 승인 · 담당자 · 2026-12-24 |
| supply-S903 | 분쇄 3초를 마치고 찌꺼기통이 빠져 멈춰 있다가 다시 끼움 (지금까지 간 원두 3초 분량), 절전 꺼짐 → 남은 4초를 이어서 간다 (`power_save_sw`=0, `boiler_temp_dc`=930, `unit_at_home`=1, `unit_at_press`=0, `tank_present`=1, `tray_present`=1, `grounds_present`=1, `pre(machine_state)`=3, `pre(phase)`=Grind, `pre(phase_ms)`=3000, `pre(grinder_on)`=0, `pre(unit_motor)`=0, `pre(bean_ms)`=3000) | `machine_state`=3, `phase`=Grind, `grinder_on`=1, `phase_ms`=3000 | 승인 · 담당자 · 2026-12-24 |
| supply-S904 | 15mL를 내리고 물받이가 빠져 멈춰 있다가 다시 끼움 → 이미 내린 15mL를 기억하고 이어서 내린다 (`boiler_temp_dc`=930, `flow_dml`=0, `unit_at_home`=0, `unit_at_press`=1, `tank_present`=1, `tray_present`=1, `grounds_present`=1, `pre(machine_state)`=3, `pre(phase)`=Brew, `pre(phase_ms)`=5000, `pre(valve_brew)`=0, `pre(unit_motor)`=0, `pre(water_dml)`=150) | `machine_state`=3, `phase`=Brew, `pump_on`=1, `water_dml`=150 | 승인 · 담당자 · 2026-12-24 |
| supply-S905 | 커피를 만드는 중에 5초 이상 빠져 있던 찌꺼기통을 다시 끼움, 쌓인 잔 수 4 → 0잔으로 돌린다 (`boiler_temp_dc`=930, `unit_at_home`=1, `unit_at_press`=0, `tank_present`=1, `tray_present`=1, `grounds_present`=1, `pre(machine_state)`=3, `pre(phase)`=Grind, `pre(phase_ms)`=3000, `pre(grinder_on)`=0, `pre(unit_motor)`=0, `pre(cup_ground)`=1, `pre(grounds_out_ms)`=5000, `pre(grounds_count)`=4) | `machine_state`=3, `grounds_count`=0 | 승인 · 담당자 · 2026-12-24 |
| supply-S906 | 만드는 중에 찌꺼기통을 비워 0잔이 된 뒤 그 잔이 끝남 (남은 아메리카노 온수 없음, 1잔) (라떼를 만들던 중 아님) → 1잔으로 센다 (`btn_power`=0, `boiler_temp_dc`=930, `unit_at_home`=1, `unit_at_press`=0, `grounds_present`=1, `pre(phase)`=Return, `pre(unit_motor)`=0, `pre(off_pending)`=0, `pre(cup_ground)`=1, `pre(grounds_out_ms)`=0, `pre(grounds_count)`=0, `pre(pour)`=NoPour, `pre(two_cup)`=0, `pre(latte_active)`=0) | `machine_state`=2, `grounds_count`=1 | 확인 필요 |
| supply-S907 | 추출하던 중 15mL에서 물받이가 가득 참 → 물받이 표시를 켜고 계속 내린다 (`boiler_temp_dc`=930, `flow_dml`=5, `unit_at_home`=0, `unit_at_press`=1, `tank_present`=1, `tray_present`=1, `tray_full`=1, `grounds_present`=1, `pre(machine_state)`=3, `pre(phase)`=Brew, `pre(phase_ms)`=5000, `pre(valve_brew)`=1, `pre(unit_motor)`=0, `pre(water_dml)`=150) | `machine_state`=3, `phase`=Brew, `pump_on`=1, `need_tray`=1 | 승인 · 담당자 · 2026-12-24 |
| supply-S908 | 온수가 나오던 중 물받이가 가득 참 → 물받이 표시를 켜고 온수는 계속 나온다 (`btn_power`=0, `btn_hot_water`=0, `boiler_temp_dc`=930, `flow_dml`=10, `unit_at_home`=1, `unit_at_press`=0, `tank_present`=1, `tray_present`=1, `tray_full`=1, `pre(service_state)`=1, `pre(service_ms)`=5000, `pre(hot_water_dml)`=500, `pre(unit_motor)`=0) | `service_state`=1, `pump_on`=1, `need_tray`=1 | 승인 · 담당자 · 2026-12-24 |
| supply-S909 | 온수가 나오던 중 물받이를 뺌, 93.0℃, 직전 주기에 물이 안 흐른 시간 0초 → 바로 멈추고 준비로 돌아간다. 다시 끼워도 이어지지 않는다 (`btn_power`=0, `boiler_temp_dc`=930, `unit_at_home`=1, `unit_at_press`=0, `tray_present`=0, `pre(service_state)`=1, `pre(unit_motor)`=0, `pre(dry_ms)`=0) | `machine_state`=2, `service_state`=0, `pump_on`=0, `need_tray`=1 | 확인 필요 |
| supply-S910 | 물통이 빠진 채 스팀을 내보내다가 스팀 버튼을 다시 누름, 128.0℃ → 스팀을 멈추고 물을 흘리지 않은 채 저절로 식힌다 (`btn_power`=0, `btn_steam`=1, `boiler_temp_dc`=1280, `unit_at_home`=1, `unit_at_press`=0, `tank_present`=0, `pre(service_state)`=4, `pre(steam_seen)`=0, `pre(unit_motor)`=0) | `service_state`=5, `valve_steam`=0, `pump_on`=0, `valve_hot_water`=0, `need_water`=1 | 승인 · 담당자 · 2026-12-24 |
| supply-S911 | 물통이 빠져 저절로 식는 중에 스팀 버튼을 누름, 110.0℃, 직전 주기에 헹굼과 관계없음 → 다시 스팀을 데운다 (`btn_power`=0, `btn_steam`=1, `boiler_temp_dc`=1100, `unit_at_home`=1, `unit_at_press`=0, `tank_present`=0, `pre(service_state)`=5, `pre(steam_seen)`=0, `pre(dry_ms)`=0, `pre(unit_motor)`=0, `pre(rinse)`=NoRinse) | `service_state`=2, `heater_on`=1 | 승인 · 담당자 · 2026-12-24 |
| supply-S912 | 찌꺼기통이 빠져 커피가 막힌 준비 상태에서 에스프레소와 온수 버튼을 함께 누름, 직전 주기에 건너뛴 켤 때 헹굼이 남음 아님 → 온수가 나온다 (`btn_power`=0, `btn_espresso`=1, `btn_hot_water`=1, `boiler_temp_dc`=930, `unit_at_home`=1, `unit_at_press`=0, `tank_present`=1, `tank_level_ml`=1000, `tray_present`=1, `tray_full`=0, `grounds_present`=0, `pre(machine_state)`=2, `pre(espresso_seen)`=0, `pre(hot_water_seen)`=0, `pre(unit_motor)`=0, `pre(rinse_owed)`=0) | `service_state`=1, `pump_on`=1 | 확인 필요 |
| supply-S1001 | 찌꺼기통 끼워짐, 이번 음료에서 분쇄 안 함, 직전에 만드는 잔 수 1잔, 직전에 찌꺼기통이 빠져 있던 시간 5초, 직전에 이번 음료에서 분쇄함 → 단계 만들지 않음, 쌓인 잔 수 1 (`grounds_present`=1, `cup_ground`=0, `pre(two_cup)`=0, `pre(grounds_out_ms)`=5000, `pre(cup_ground)`=1) | `phase`=Idle, `grounds_count`=1 | 확인 필요 |
| supply-S1002 | 히터 켜짐, 직전에 기기 예열 중, 직전에 쌓인 잔 수 10, 직전에 찌꺼기통이 빠져 있던 시간 4.899초, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음, 직전 주기에 석회 제거 단계 없음 → 기기 예열 중, 찌꺼기통 비우기 표시 켜짐, 쌓인 잔 수 10 (`heater_on`=1, `pre(machine_state)`=1, `pre(grounds_count)`=10, `pre(grounds_out_ms)`=4899, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0, `pre(descale)`=NoDescale) | `machine_state`=1, `need_grounds`=1, `grounds_count`=10 | 확인 필요 |
| supply-S1003 | 전원 버튼 눌림, 직전에 기기 예열 중, 직전에 기억하는 전원 버튼 값 안 눌림, 직전에 쌓인 잔 수 10, 직전에 찌꺼기통이 빠져 있던 시간 4.899초, 직전 주기에 헹굼과 관계없음, 켠 뒤로 커피를 뽑지 않음 → 기기 꺼짐, 찌꺼기통 비우기 표시 꺼짐, 쌓인 잔 수 10 (`btn_power`=1, `pre(machine_state)`=1, `pre(power_seen)`=0, `pre(grounds_count)`=10, `pre(grounds_out_ms)`=4899, `pre(rinse)`=NoRinse, `pre(coffee_made)`=0) | `machine_state`=0, `need_grounds`=0, `grounds_count`=10 | 확인 필요 |
| supply-S1004 | 남은 물 99mL, 물 보충 표시 꺼짐, 직전에 쌓인 잔 수 10, 직전에 찌꺼기통이 빠져 있던 시간 4.899초 → 기기 꺼짐, 찌꺼기통 비우기 표시 꺼짐, 쌓인 잔 수 10 (`tank_level_ml`=99, `need_water`=0, `pre(grounds_count)`=10, `pre(grounds_out_ms)`=4899) | `machine_state`=0, `need_grounds`=0, `grounds_count`=10 | 확인 필요 |
| supply-S1005 | 물통 끼워짐, 남은 물 160mL, 물받이 끼워짐, 물받이 가득 참, 아메리카노 버튼 눌림, 물 모자람 표시 남은 시간 0.001초, 찌꺼기통이 빠져 있던 시간 0초, 직전에 기기 준비, 직전에 기억하는 아메리카노 버튼 값 안 눌림, 직전에 쌓인 잔 수 5 → 단계 만들지 않음 (`tank_present`=1, `tank_level_ml`=160, `tray_present`=1, `tray_full`=1, `btn_americano`=1, `notice_ms`=1, `grounds_out_ms`=0, `pre(machine_state)`=2, `pre(americano_seen)`=0, `pre(grounds_count)`=5) | `phase`=Idle | 확인 필요 |
| supply-S1006 | 물통 끼워짐, 남은 물 160mL, 물받이 끼워짐, 물받이 가득 참 아님, 찌꺼기통 빠짐, 아메리카노 버튼 눌림, 2잔 스위치 꺼짐, 직전에 기기 준비, 직전에 기억하는 아메리카노 버튼 값 안 눌림, 직전에 쌓인 잔 수 5 → 단계 만들지 않음 (`tank_present`=1, `tank_level_ml`=160, `tray_present`=1, `tray_full`=0, `grounds_present`=0, `btn_americano`=1, `two_cup_sw`=0, `pre(machine_state)`=2, `pre(americano_seen)`=0, `pre(grounds_count)`=5) | `phase`=Idle | 확인 필요 |
| supply-S1007 | 물통 끼워짐, 남은 물 160mL, 물받이 끼워짐, 물받이 가득 참 아님, 찌꺼기통 끼워짐, 아메리카노 버튼 눌림, 2잔 스위치 꺼짐, 직전에 기기 준비, 직전에 기억하는 아메리카노 버튼 값 안 눌림, 직전에 쌓인 잔 수 10, 직전에 찌꺼기통이 빠져 있던 시간 4.999초 → 단계 만들지 않음 (`tank_present`=1, `tank_level_ml`=160, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `btn_americano`=1, `two_cup_sw`=0, `pre(machine_state)`=2, `pre(americano_seen)`=0, `pre(grounds_count)`=10, `pre(grounds_out_ms)`=4999) | `phase`=Idle | 확인 필요 |
| supply-S1008 | 보일러 0.2℃, 스팀 버튼 안 눌림, 물통 끼워짐, 남은 물 100mL, 물받이 빠짐, 아메리카노 버튼 안 눌림, 물 보충 표시 켜짐, 직전에 기기 준비, 직전에 기억하는 아메리카노 버튼 값 안 눌림, 직전에 물 모자람 표시 남은 시간 0.2초, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 기기 예열 중, 물 모자람 표시 남은 시간 0.1초 (`boiler_temp_dc`=2, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=0, `btn_americano`=0, `need_water`=1, `pre(machine_state)`=2, `pre(americano_seen)`=0, `pre(notice_ms)`=200, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `machine_state`=1, `notice_ms`=100 | 확인 필요 |
| supply-S1009 | 보일러 0.2℃, 물통 끼워짐, 남은 물 100mL, 물받이 빠짐, 아메리카노 버튼 눌림, 온수/스팀 상태 없음, 물 보충 표시 켜짐, 직전에 기기 준비, 직전에 기억하는 아메리카노 버튼 값 눌림, 직전에 물 모자람 표시 남은 시간 0.2초, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 기기 예열 중, 물 모자람 표시 남은 시간 0.1초 (`boiler_temp_dc`=2, `tank_present`=1, `tank_level_ml`=100, `tray_present`=0, `btn_americano`=1, `service_state`=0, `need_water`=1, `pre(machine_state)`=2, `pre(americano_seen)`=1, `pre(notice_ms)`=200, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `machine_state`=1, `notice_ms`=100 | 확인 필요 |
| supply-S1011 | 에스프레소 버튼 눌림, 보일러 87.9℃, 물통 끼워짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참, 찌꺼기통 끼워짐, 아메리카노 버튼 눌림, 히터 켜짐, 온수/스팀 상태 없음, 직전에 기기 준비, 직전에 기억하는 에스프레소 버튼 값 안 눌림, 직전에 기억하는 아메리카노 버튼 값 안 눌림, 직전에 쌓인 잔 수 5, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 기기 예열 중, 물 모자람 표시 남은 시간 5초 (`btn_espresso`=1, `boiler_temp_dc`=879, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=1, `grounds_present`=1, `btn_americano`=1, `heater_on`=1, `service_state`=0, `pre(machine_state)`=2, `pre(espresso_seen)`=0, `pre(americano_seen)`=0, `pre(grounds_count)`=5, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `machine_state`=1, `notice_ms`=5000 | 확인 필요 |
| supply-S1012 | 에스프레소 버튼 눌림, 보일러 87.9℃, 물통 끼워짐, 남은 물 100mL, 찌꺼기통 빠짐, 아메리카노 버튼 눌림, 히터 켜짐, 온수/스팀 상태 없음, 물받이 표시 꺼짐, 직전에 기기 준비, 직전에 기억하는 에스프레소 버튼 값 안 눌림, 직전에 기억하는 아메리카노 버튼 값 안 눌림, 직전에 쌓인 잔 수 5, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 (우유 세척 버튼 안 누름) → 기기 예열 중, 물 모자람 표시 남은 시간 5초 (`btn_espresso`=1, `boiler_temp_dc`=879, `tank_present`=1, `tank_level_ml`=100, `grounds_present`=0, `btn_americano`=1, `heater_on`=1, `service_state`=0, `need_tray`=0, `pre(machine_state)`=2, `pre(espresso_seen)`=0, `pre(americano_seen)`=0, `pre(grounds_count)`=5, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0, `btn_milk_clean`=0) | `machine_state`=1, `notice_ms`=5000 | 확인 필요 |
| supply-S1013 | 에스프레소 버튼 눌림, 보일러 87.9℃, 물통 끼워짐, 남은 물 100mL, 찌꺼기통 끼워짐, 아메리카노 버튼 눌림, 히터 켜짐, 온수/스팀 상태 없음, 물받이 표시 꺼짐, 직전에 기기 준비, 직전에 기억하는 에스프레소 버튼 값 안 눌림, 직전에 기억하는 아메리카노 버튼 값 안 눌림, 직전에 쌓인 잔 수 10, 직전에 찌꺼기통이 빠져 있던 시간 4.999초, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 (우유 세척 버튼 안 누름) → 기기 예열 중, 물 모자람 표시 남은 시간 5초 (`btn_espresso`=1, `boiler_temp_dc`=879, `tank_present`=1, `tank_level_ml`=100, `grounds_present`=1, `btn_americano`=1, `heater_on`=1, `service_state`=0, `need_tray`=0, `pre(machine_state)`=2, `pre(espresso_seen)`=0, `pre(americano_seen)`=0, `pre(grounds_count)`=10, `pre(grounds_out_ms)`=4999, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0, `btn_milk_clean`=0) | `machine_state`=1, `notice_ms`=5000 | 확인 필요 |
| supply-S1014 | 남은 물 100mL, 아메리카노 버튼 눌림, 만드는 음료 에스프레소, 직전에 기억하는 아메리카노 버튼 값 안 눌림, 직전에 물 모자람 표시 남은 시간 0.2초, 직전에 쌓인 잔 수 10 → 기기 동작 중, 물 모자람 표시 남은 시간 0.1초 (`tank_level_ml`=100, `btn_americano`=1, `drink_type`=1, `pre(americano_seen)`=0, `pre(notice_ms)`=200, `pre(grounds_count)`=10) | `machine_state`=3, `notice_ms`=100 | 확인 필요 |
| supply-S1016 | 전원 버튼 안 눌림, 보일러 109.9℃, 원위치 스위치 1, 압착 위치 스위치 0, 물통 끼워짐, 남은 물 100mL, 물받이 빠짐, 아메리카노 버튼 눌림, 직전에 단계 원위치로 복귀, 직전에 꺼질 예정, 직전에 기억하는 아메리카노 버튼 값 안 눌림, 직전에 아메리카노 온수 없음, 직전 주기에 헹굼과 관계없음, 켠 뒤로 커피를 뽑지 않음 (라떼를 만들던 중 아님) → 기기 꺼짐, 물 모자람 표시 남은 시간 0초 (`btn_power`=0, `boiler_temp_dc`=1099, `unit_at_home`=1, `unit_at_press`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=0, `btn_americano`=1, `pre(phase)`=Return, `pre(off_pending)`=1, `pre(americano_seen)`=0, `pre(pour)`=NoPour, `pre(rinse)`=NoRinse, `pre(coffee_made)`=0, `pre(latte_active)`=0) | `machine_state`=0, `notice_ms`=0 | 확인 필요 |
| supply-S1017 | 보일러 0.1℃, 스팀 버튼 안 눌림, 물통 끼워짐, 남은 물 100mL, 물받이 빠짐, 아메리카노 버튼 안 눌림, 물 보충 표시 켜짐, 직전에 기기 준비, 직전에 기억하는 아메리카노 버튼 값 안 눌림, 직전에 물 모자람 표시 남은 시간 0.2초, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 기기 예열 중, 물 모자람 표시 남은 시간 0.1초 (`boiler_temp_dc`=1, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=0, `btn_americano`=0, `need_water`=1, `pre(machine_state)`=2, `pre(americano_seen)`=0, `pre(notice_ms)`=200, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `machine_state`=1, `notice_ms`=100 | 확인 필요 |
| supply-S1018 | 보일러 0.2℃, 스팀 버튼 안 눌림, 물통 끼워짐, 남은 물 100mL, 물받이 빠짐, 아메리카노 버튼 눌림, 물 보충 표시 켜짐, 직전에 기기 준비, 직전에 기억하는 아메리카노 버튼 값 눌림, 직전에 물 모자람 표시 남은 시간 0.2초, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 기기 예열 중, 물 모자람 표시 남은 시간 0.1초 (`boiler_temp_dc`=2, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=0, `btn_americano`=1, `need_water`=1, `pre(machine_state)`=2, `pre(americano_seen)`=1, `pre(notice_ms)`=200, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `machine_state`=1, `notice_ms`=100 | 확인 필요 |
| supply-S1020 | 에스프레소 버튼 눌림, 보일러 87.9℃, 스팀 버튼 안 눌림, 물통 끼워짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참, 찌꺼기통 끼워짐, 아메리카노 버튼 눌림, 히터 켜짐, 찌꺼기통 비우기 표시 꺼짐, 직전에 기기 준비, 직전에 기억하는 에스프레소 버튼 값 안 눌림, 직전에 기억하는 아메리카노 버튼 값 안 눌림, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 → 기기 예열 중, 물 모자람 표시 남은 시간 5초 (`btn_espresso`=1, `boiler_temp_dc`=879, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=1, `grounds_present`=1, `btn_americano`=1, `heater_on`=1, `need_grounds`=0, `pre(machine_state)`=2, `pre(espresso_seen)`=0, `pre(americano_seen)`=0, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0) | `machine_state`=1, `notice_ms`=5000 | 확인 필요 |
| supply-S1021 | 에스프레소 버튼 눌림, 보일러 87.9℃, 물통 끼워짐, 남은 물 100mL, 찌꺼기통 빠짐, 아메리카노 버튼 눌림, 히터 켜짐, 온수/스팀 상태 없음, 물받이 표시 꺼짐, 직전에 기기 준비, 직전에 기억하는 에스프레소 버튼 값 안 눌림, 직전에 기억하는 아메리카노 버튼 값 안 눌림, 직전에 쌓인 잔 수 5, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 (우유 세척 버튼 안 누름) → 기기 예열 중, 물 모자람 표시 남은 시간 5초 (`btn_espresso`=1, `boiler_temp_dc`=879, `tank_present`=1, `tank_level_ml`=100, `grounds_present`=0, `btn_americano`=1, `heater_on`=1, `service_state`=0, `need_tray`=0, `pre(machine_state)`=2, `pre(espresso_seen)`=0, `pre(americano_seen)`=0, `pre(grounds_count)`=5, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0, `btn_milk_clean`=0) | `machine_state`=1, `notice_ms`=5000 | 확인 필요 |
| supply-S1022 | 에스프레소 버튼 눌림, 보일러 87.9℃, 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 물통 끼워짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참 아님, 찌꺼기통 끼워짐, 아메리카노 버튼 눌림, 히터 켜짐, 직전에 기기 준비, 직전에 기억하는 에스프레소 버튼 값 안 눌림, 직전에 기억하는 아메리카노 버튼 값 안 눌림, 직전에 쌓인 잔 수 10, 직전에 찌꺼기통이 빠져 있던 시간 4.999초, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음 (우유 세척 버튼 안 누름) → 기기 예열 중, 물 모자람 표시 남은 시간 5초 (`btn_espresso`=1, `boiler_temp_dc`=879, `btn_hot_water`=0, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `btn_americano`=1, `heater_on`=1, `pre(machine_state)`=2, `pre(espresso_seen)`=0, `pre(americano_seen)`=0, `pre(grounds_count)`=10, `pre(grounds_out_ms)`=4999, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0, `btn_milk_clean`=0) | `machine_state`=1, `notice_ms`=5000 | 확인 필요 |
| supply-S1024 | 물통 끼워짐, 남은 물 100mL, 물받이 빠짐, 아메리카노 버튼 눌림, 히터 켜짐, 직전에 기기 예열 중, 직전에 기억하는 아메리카노 버튼 값 안 눌림, 직전에 물 모자람 표시 남은 시간 0.2초, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 켠 뒤로 커피를 뽑지 않음, 직전 주기에 석회 제거 단계 없음 → 기기 예열 중, 물 모자람 표시 남은 시간 0.1초 (`tank_present`=1, `tank_level_ml`=100, `tray_present`=0, `btn_americano`=1, `heater_on`=1, `pre(machine_state)`=1, `pre(americano_seen)`=0, `pre(notice_ms)`=200, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(coffee_made)`=0, `pre(descale)`=NoDescale) | `machine_state`=1, `notice_ms`=100 | 확인 필요 |
| supply-S3001 | 준비에서 물 159mL, 1잔 아메리카노를 누름, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 직전 주기에 건너뛴 켤 때 헹굼이 남음 아님 (라떼 버튼 안 누름, 우유 세척 버튼 안 누름), 직전 주기에 석회 제거 단계 없음, 직전 주기에 석회 제거 버튼을 누른 시간 0초 → 시작하지 않고 물 보충 표시를 5초 켠다 (`tank_present`=1, `tray_present`=1, `grounds_present`=1, `tray_full`=0, `boiler_temp_dc`=930, `unit_at_press`=0, `pre(unit_motor)`=0, `pre(service_state)`=0, `unit_at_home`=1, `pre(machine_state)`=2, `btn_power`=0, `tank_level_ml`=159, `pre(grounds_count)`=0, `btn_espresso`=0, `btn_americano`=1, `btn_hot_water`=0, `btn_steam`=0, `pre(phase)`=Idle, `pre(americano_seen)`=0, `two_cup_sw`=0, `pre(notice_ms)`=0, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(rinse_owed)`=0, `btn_latte`=0, `btn_milk_clean`=0, `pre(descale)`=NoDescale, `pre(descale_hold_ms)`=0) | `machine_state`=2, `phase`=Idle, `need_water`=1, `notice_ms`=5000 | 확인 필요 |
| supply-S3002 | 준비에서 물 160mL, 1잔 아메리카노를 누름, 직전 주기에 고장 번호 없음, 직전 주기에 건너뛴 켤 때 헹굼이 남음 아님 → 시작한다 (`tank_present`=1, `tray_present`=1, `grounds_present`=1, `tray_full`=0, `boiler_temp_dc`=930, `unit_at_press`=0, `pre(unit_motor)`=0, `pre(service_state)`=0, `unit_at_home`=1, `pre(machine_state)`=2, `btn_power`=0, `tank_level_ml`=160, `pre(grounds_count)`=0, `btn_espresso`=0, `btn_americano`=1, `btn_hot_water`=0, `btn_steam`=0, `pre(phase)`=Idle, `pre(americano_seen)`=0, `two_cup_sw`=0, `pre(notice_ms)`=0, `pre(fault_code)`=0, `pre(rinse_owed)`=0) | `machine_state`=3, `drink_type`=2, `need_water`=0 | 확인 필요 |
| supply-S3003 | 준비에서 물 319mL, 2잔 아메리카노를 누름, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 직전 주기에 건너뛴 켤 때 헹굼이 남음 아님 (라떼 버튼 안 누름, 우유 세척 버튼 안 누름), 직전 주기에 석회 제거 단계 없음, 직전 주기에 석회 제거 버튼을 누른 시간 0초 → 시작하지 않고 물 보충 표시를 5초 켠다 (`tank_present`=1, `tray_present`=1, `grounds_present`=1, `tray_full`=0, `boiler_temp_dc`=930, `unit_at_press`=0, `pre(unit_motor)`=0, `pre(service_state)`=0, `unit_at_home`=1, `pre(machine_state)`=2, `btn_power`=0, `tank_level_ml`=319, `pre(grounds_count)`=0, `btn_espresso`=0, `btn_americano`=1, `btn_hot_water`=0, `btn_steam`=0, `pre(phase)`=Idle, `pre(americano_seen)`=0, `two_cup_sw`=1, `pre(notice_ms)`=0, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(rinse_owed)`=0, `btn_latte`=0, `btn_milk_clean`=0, `pre(descale)`=NoDescale, `pre(descale_hold_ms)`=0) | `machine_state`=2, `phase`=Idle, `need_water`=1, `notice_ms`=5000 | 확인 필요 |
| supply-S3004 | 준비에서 물 320mL, 2잔 아메리카노를 누름, 직전 주기에 고장 번호 없음, 직전 주기에 건너뛴 켤 때 헹굼이 남음 아님 → 시작한다 (`tank_present`=1, `tray_present`=1, `grounds_present`=1, `tray_full`=0, `boiler_temp_dc`=930, `unit_at_press`=0, `pre(unit_motor)`=0, `pre(service_state)`=0, `unit_at_home`=1, `pre(machine_state)`=2, `btn_power`=0, `tank_level_ml`=320, `pre(grounds_count)`=0, `btn_espresso`=0, `btn_americano`=1, `btn_hot_water`=0, `btn_steam`=0, `pre(phase)`=Idle, `pre(americano_seen)`=0, `two_cup_sw`=1, `pre(notice_ms)`=0, `pre(fault_code)`=0, `pre(rinse_owed)`=0) | `machine_state`=3, `drink_type`=2, `need_water`=0 | 확인 필요 |
| supply-S3005 | 물이 모자라 켠 표시가 3초 남았을 때 에스프레소를 누름 (물 150mL), 직전 주기에 고장 번호 없음, 직전 주기에 건너뛴 켤 때 헹굼이 남음 아님 → 에스프레소를 만들고 표시는 이어서 켜 둔다 (`tank_present`=1, `tray_present`=1, `grounds_present`=1, `tray_full`=0, `boiler_temp_dc`=930, `unit_at_press`=0, `pre(unit_motor)`=0, `pre(service_state)`=0, `unit_at_home`=1, `pre(machine_state)`=2, `btn_power`=0, `tank_level_ml`=150, `pre(grounds_count)`=0, `btn_espresso`=1, `btn_americano`=0, `btn_hot_water`=0, `btn_steam`=0, `pre(phase)`=Idle, `pre(espresso_seen)`=0, `pre(notice_ms)`=3000, `pre(fault_code)`=0, `pre(rinse_owed)`=0) | `machine_state`=3, `drink_type`=1, `need_water`=1, `notice_ms`=2900 | 확인 필요 |
| supply-S3006 | 물이 모자라 켠 표시가 3초 남았을 때 온수를 누름 (물 150mL), 직전 주기에 건너뛴 켤 때 헹굼이 남음 아님 (라떼 버튼 안 누름) → 온수가 나오고 표시는 이어서 켜 둔다 (`tank_present`=1, `tray_present`=1, `grounds_present`=1, `tray_full`=0, `boiler_temp_dc`=930, `unit_at_press`=0, `pre(unit_motor)`=0, `pre(service_state)`=0, `unit_at_home`=1, `pre(machine_state)`=2, `btn_power`=0, `tank_level_ml`=150, `pre(grounds_count)`=0, `btn_espresso`=0, `btn_americano`=0, `btn_hot_water`=1, `btn_steam`=0, `pre(phase)`=Idle, `pre(hot_water_seen)`=0, `pre(notice_ms)`=3000, `pre(rinse_owed)`=0, `btn_latte`=0) | `service_state`=1, `need_water`=1, `notice_ms`=2900 | 확인 필요 |
| supply-S3007 | 물이 모자라 켠 표시가 3초 남았을 때 물을 1000mL로 채움, 직전 주기에 헹굼과 관계없음, 쓰지 않은 시간은 0초, 직전 주기에 건너뛴 켤 때 헹굼이 남음 아님 (라떼 버튼 안 누름, 우유 세척 버튼 안 누름), 직전 주기에 석회 제거 단계 없음, 직전 주기에 석회 제거 버튼을 누른 시간 0초 → 표시를 이어서 켜 둔다 (`tank_present`=1, `tray_present`=1, `grounds_present`=1, `tray_full`=0, `boiler_temp_dc`=930, `unit_at_press`=0, `pre(unit_motor)`=0, `pre(service_state)`=0, `unit_at_home`=1, `pre(machine_state)`=2, `btn_power`=0, `tank_level_ml`=1000, `pre(grounds_count)`=0, `btn_espresso`=0, `btn_americano`=0, `btn_hot_water`=0, `btn_steam`=0, `pre(phase)`=Idle, `pre(notice_ms)`=3000, `pre(rinse)`=NoRinse, `pre(idle_ms)`=0, `pre(rinse_owed)`=0, `btn_latte`=0, `btn_milk_clean`=0, `pre(descale)`=NoDescale, `pre(descale_hold_ms)`=0) | `machine_state`=2, `need_water`=1, `notice_ms`=2900 | 확인 필요 |
| supply-S3008 | 2잔 아메리카노 온수가 100mL 나왔을 때 물받이가 가득 참 → 표시만 켜고 계속 내보낸다 (`tank_present`=1, `tray_present`=1, `grounds_present`=1, `tray_full`=1, `boiler_temp_dc`=930, `unit_at_press`=0, `pre(unit_motor)`=0, `pre(service_state)`=0, `pre(phase)`=Return, `pre(pour)`=Pour, `pre(two_cup)`=1, `pre(drink_type)`=2, `pre(dry_ms)`=0, `pre(pour_ms)`=5000, `pre(valve_hot_water)`=1, `flow_dml`=10, `pre(off_pending)`=0, `btn_power`=0, `unit_at_home`=1, `pre(pour_dml)`=990) | `machine_state`=3, `valve_hot_water`=1, `need_tray`=1 | 승인 · 담당자 · 2026-12-24 |
| supply-S3009 | 9잔이 쌓인 준비 상태에서 2잔 에스프레소를 누름, 직전 주기에 고장 번호 없음, 직전 주기에 건너뛴 켤 때 헹굼이 남음 아님 → 만들기 시작하고 비우기 표시는 꺼져 있다 (`tank_present`=1, `tray_present`=1, `grounds_present`=1, `tray_full`=0, `boiler_temp_dc`=930, `unit_at_press`=0, `pre(unit_motor)`=0, `pre(service_state)`=0, `unit_at_home`=1, `pre(machine_state)`=2, `btn_power`=0, `tank_level_ml`=1000, `pre(grounds_count)`=9, `btn_espresso`=1, `btn_americano`=0, `btn_hot_water`=0, `btn_steam`=0, `pre(phase)`=Idle, `pre(grounds_out_ms)`=0, `two_cup_sw`=1, `pre(espresso_seen)`=0, `pre(fault_code)`=0, `pre(rinse_owed)`=0) | `machine_state`=3, `two_cup`=1, `need_grounds`=0 | 확인 필요 |
| supply-S3010 | 9잔이 쌓인 상태에서 만든 2잔 에스프레소가 끝남 → 비우기 표시가 켜진다 (`tank_present`=1, `tray_present`=1, `grounds_present`=1, `tray_full`=0, `boiler_temp_dc`=930, `unit_at_press`=0, `pre(unit_motor)`=0, `pre(service_state)`=0, `pre(phase)`=Return, `pre(pour)`=NoPour, `pre(two_cup)`=1, `pre(drink_type)`=1, `pre(dry_ms)`=0, `pre(pour_ms)`=0, `pre(valve_hot_water)`=0, `flow_dml`=10, `pre(off_pending)`=0, `btn_power`=0, `unit_at_home`=1, `pre(cup_ground)`=1, `pre(grounds_count)`=9, `pre(grounds_out_ms)`=0) | `machine_state`=2, `need_grounds`=1, `grounds_count`=10 | 승인 · 담당자 · 2026-12-24 |
| supply-S1025 | 유닛 모터 압착 방향, 직전에 이번 음료에서 분쇄 안 함, 직전 주기에 반대쪽으로 뺀 횟수 0번, 직전 주기에 이번 유닛 동작 시간 0초 → 그라인더 정지, 단계 압착 위치로 이동, 이번 음료에서 분쇄함 (`unit_motor`=1, `pre(cup_ground)`=0, `pre(unit_tries)`=0, `pre(move_ms)`=0) | `grinder_on`=0, `phase`=Press, `cup_ground`=1 | 확인 필요 |
| supply-S1 | 이번 주기에 물 100mL, 아메리카노 버튼 눌림, 커피 단계는 원위치 대기, 직전 주기에 아메리카노 버튼 안 눌려 있었음, 물 보충 표시를 더 켜 둘 시간 0.2초, 쌓인 잔 10잔, 쓰지 않은 시간 0.1초 (라떼 버튼 안 누름) → 상태 동작 중, 물 보충 표시를 더 켜 둘 시간 0.1초 (`tank_level_ml`=100, `btn_americano`=1, `phase`=WaitHome, `pre(americano_seen)`=0, `pre(notice_ms)`=200, `pre(grounds_count)`=10, `pre(idle_ms)`=100, `btn_latte`=0) | `machine_state`=3, `notice_ms`=100 | 확인 필요 |
| supply-S2 | 이번 주기에 보일러 94.9℃, 압착 위치 스위치 0, 물통 끼워짐, 물 100mL, 물받이 빠짐, 아메리카노 버튼 눌림, 켠 뒤로 준비가 된 적 없음, 직전 주기에 상태 준비, 유닛 모터 정지, 아메리카노 버튼 안 눌려 있었음, 쓰지 않은 시간 0.1초, 직전 주기에 건너뛴 켤 때 헹굼이 남음 아님 → 상태 꺼짐, 물 보충 표시를 더 켜 둘 시간 0초 (`boiler_temp_dc`=949, `unit_at_press`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=0, `btn_americano`=1, `ready_seen`=0, `pre(machine_state)`=2, `pre(unit_motor)`=0, `pre(americano_seen)`=0, `pre(idle_ms)`=100, `pre(rinse_owed)`=0) | `machine_state`=0, `notice_ms`=0 | 확인 필요 |
| supply-S6001 | 물통 있음, 남은 물 99mL, 히터 켜짐, 켠 뒤로 준비가 된 적 없음, 직전 주기에 상태 예열 중, 직전 주기에 물 모자람 알림 남은 시간 0초, 직전 주기에 석회 제거 단계 없음 → 상태 예열 중, 물 보충 표시 켜짐, 물 모자람 알림 남은 시간 0초 (`tank_present`=1, `tank_level_ml`=99, `heater_on`=1, `ready_seen`=0, `pre(machine_state)`=1, `pre(notice_ms)`=0, `pre(descale)`=NoDescale) | `machine_state`=1, `need_water`=1, `notice_ms`=0 | 확인 필요 |
| supply-S6002 | 찌꺼기통 있음, 이번 음료에서 원두를 씀 아님, 직전 주기에 만드는 잔 수 1잔, 직전 주기에 쌓인 잔 수 4잔, 직전 주기에 찌꺼기통이 빠진 시간 4.999초, 직전 주기에 이번 음료에서 원두를 씀 예 → 단계 만들지 않음, 쌓인 잔 수 5잔 (`grounds_present`=1, `cup_ground`=0, `pre(two_cup)`=0, `pre(grounds_count)`=4, `pre(grounds_out_ms)`=4999, `pre(cup_ground)`=1) | `phase`=Idle, `grounds_count`=5 | 확인 필요 |
| supply-S6003 | 전원 버튼 안 눌림, 에스프레소 버튼 눌림, 보일러 87.9℃, 원위치 스위치 0, 스팀 버튼 안 눌림, 물통 빠짐, 남은 물 100mL, 아메리카노 버튼 눌림, 물받이 표시 꺼짐, 찌꺼기통이 빠진 시간 0초, 직전 주기에 상태 준비, 직전 주기에 고장 번호 없음, 직전 주기에 반대쪽으로 뺀 횟수 0번, 직전 주기에 기억한 에스프레소 버튼 안 눌림, 직전 주기에 기억한 아메리카노 버튼 안 눌림, 직전 주기에 물 모자람 알림 남은 시간 0.1초, 직전 주기에 쌓인 잔 수 5잔, 직전 주기에 쓰지 않은 시간 0.1초 → 상태 예열 중, 고장 번호 없음, 단계 만들지 않음, 물 모자람 알림 남은 시간 0초 (`btn_power`=0, `btn_espresso`=1, `boiler_temp_dc`=879, `unit_at_home`=0, `btn_steam`=0, `tank_present`=0, `tank_level_ml`=100, `btn_americano`=1, `need_tray`=0, `grounds_out_ms`=0, `pre(machine_state)`=2, `pre(fault_code)`=0, `pre(unit_tries)`=0, `pre(espresso_seen)`=0, `pre(americano_seen)`=0, `pre(notice_ms)`=100, `pre(grounds_count)`=5, `pre(idle_ms)`=100) | `machine_state`=1, `fault_code`=0, `phase`=Idle, `notice_ms`=0 | 확인 필요 |
| supply-S6004 | 에스프레소 버튼 눌림, 보일러 87.9℃, 원위치 스위치 1, 물통 있음, 남은 물 99mL, 물받이 있음, 물받이 가득 참 아님, 찌꺼기통 있음, 아메리카노 버튼 눌림, 직전 주기에 상태 준비, 직전 주기에 고장 번호 없음, 직전 주기에 기억한 에스프레소 버튼 안 눌림, 직전 주기에 기억한 아메리카노 버튼 안 눌림, 직전 주기에 쌓인 잔 수 5잔 → 고장 번호 없음, 단계 만들지 않음 (`btn_espresso`=1, `boiler_temp_dc`=879, `unit_at_home`=1, `tank_present`=1, `tank_level_ml`=99, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `btn_americano`=1, `pre(machine_state)`=2, `pre(fault_code)`=0, `pre(espresso_seen)`=0, `pre(americano_seen)`=0, `pre(grounds_count)`=5) | `fault_code`=0, `phase`=Idle | 확인 필요 |
| supply-S6005 | 에스프레소 버튼 눌림, 보일러 87.9℃, 압착 위치 스위치 1, 스팀 버튼 안 눌림, 물통 있음, 남은 물 100mL, 물받이 빠짐, 물받이 가득 참 아님, 찌꺼기통 있음, 아메리카노 버튼 눌림, 유닛 목표 원위치, 직전 주기에 상태 준비, 직전 주기에 비우기 표시 꺼짐, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 기억한 전원 버튼 안 눌림, 직전 주기에 기억한 에스프레소 버튼 안 눌림, 직전 주기에 기억한 아메리카노 버튼 안 눌림, 직전 주기에 온수·스팀 상태 경과 299.9초, 직전 주기에 쓰지 않은 시간 1799.9초 → 상태 예열 중, 고장 번호 없음, 단계 만들지 않음, 물 모자람 알림 남은 시간 5초 (`btn_espresso`=1, `boiler_temp_dc`=879, `unit_at_press`=1, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=0, `tray_full`=0, `grounds_present`=1, `btn_americano`=1, `unit_goal`=2, `pre(machine_state)`=2, `pre(need_grounds)`=0, `pre(fault_code)`=4, `pre(power_seen)`=0, `pre(espresso_seen)`=0, `pre(americano_seen)`=0, `pre(service_ms)`=299900, `pre(idle_ms)`=1799899) | `machine_state`=1, `fault_code`=0, `phase`=Idle, `notice_ms`=5000 | 확인 필요 |
| supply-S6006 | 전원 버튼 눌림, 에스프레소 버튼 눌림, 보일러 87.9℃, 원위치 스위치 0, 스팀 버튼 안 눌림, 물통 있음, 남은 물 100mL, 물받이 있음, 물받이 가득 참 예, 아메리카노 버튼 눌림, 찌꺼기통이 빠진 시간 0초, 직전 주기에 상태 준비, 직전 주기에 고장 번호 없음, 직전 주기에 반대쪽으로 뺀 횟수 0번, 직전 주기에 기억한 전원 버튼 눌림, 직전 주기에 기억한 에스프레소 버튼 안 눌림, 직전 주기에 기억한 아메리카노 버튼 안 눌림, 직전 주기에 쌓인 잔 수 5잔, 직전 주기에 쓰지 않은 시간 0.1초 → 상태 예열 중, 고장 번호 없음, 단계 만들지 않음, 물 모자람 알림 남은 시간 5초 (`btn_power`=1, `btn_espresso`=1, `boiler_temp_dc`=879, `unit_at_home`=0, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=1, `btn_americano`=1, `grounds_out_ms`=0, `pre(machine_state)`=2, `pre(fault_code)`=0, `pre(unit_tries)`=0, `pre(power_seen)`=1, `pre(espresso_seen)`=0, `pre(americano_seen)`=0, `pre(grounds_count)`=5, `pre(idle_ms)`=100) | `machine_state`=1, `fault_code`=0, `phase`=Idle, `notice_ms`=5000 | 확인 필요 |
| supply-S6007 | 전원 버튼 안 눌림, 에스프레소 버튼 눌림, 보일러 0.0℃, 원위치 스위치 0, 스팀 버튼 눌림, 물통 있음, 남은 물 100mL, 물받이 있음, 물받이 가득 참 아님, 아메리카노 버튼 눌림, 찌꺼기통이 빠진 시간 0초, 켠 뒤로 준비가 된 적 없음, 직전 주기에 상태 준비, 직전 주기에 기억한 에스프레소 버튼 안 눌림, 직전 주기에 기억한 스팀 버튼 안 눌림, 직전 주기에 기억한 아메리카노 버튼 안 눌림, 직전 주기에 쌓인 잔 수 5잔 → 상태 꺼짐, 고장 번호 1(온도 센서), 단계 만들지 않음, 물 모자람 알림 남은 시간 0초 (`btn_power`=0, `btn_espresso`=1, `boiler_temp_dc`=0, `unit_at_home`=0, `btn_steam`=1, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `btn_americano`=1, `grounds_out_ms`=0, `ready_seen`=0, `pre(machine_state)`=2, `pre(espresso_seen)`=0, `pre(steam_seen)`=0, `pre(americano_seen)`=0, `pre(grounds_count)`=5) | `machine_state`=0, `fault_code`=1, `phase`=Idle, `notice_ms`=0 | 확인 필요 |
| supply-S6008 | 보일러 93.0℃, 온수 버튼 눌림, 물통 빠짐, 고장 번호 4(유닛 걸림), 물 모자람 알림 남은 시간 0.001초, 직전 주기에 단계 원위치 대기, 직전 주기에 기억한 온수 버튼 안 눌림 → 상태 준비, 온수·스팀 상태 없음, 단계 만들지 않음 (`boiler_temp_dc`=930, `btn_hot_water`=1, `tank_present`=0, `fault_code`=4, `notice_ms`=1, `pre(phase)`=WaitHome, `pre(hot_water_seen)`=0) | `machine_state`=2, `service_state`=0, `phase`=Idle | 확인 필요 |
| supply-S6009 | 물통 빠짐, 고장 번호 2(과열), 물 모자람 알림 남은 시간 0.001초, 직전 주기에 단계 추출 → 상태 예열 중, 단계 만들지 않음 (`tank_present`=0, `fault_code`=2, `notice_ms`=1, `pre(phase)`=Brew) | `machine_state`=1, `phase`=Idle | 확인 필요 |
| supply-S6010 | 보일러 87.9℃, 물통 있음, 남은 물 100mL, 아메리카노 버튼 눌림, 히터 켜짐, 온수·스팀 상태 없음, 물받이 표시 꺼짐, 음료 없음, 찌꺼기통이 빠진 시간 0초, 헹굼 단계 관계없음, 직전 주기에 상태 준비, 직전 주기에 유닛 모터 원위치 방향, 직전 주기에 반대쪽으로 뺀 횟수 0번, 직전 주기에 기억한 에스프레소 버튼 안 눌림, 직전 주기에 기억한 아메리카노 버튼 안 눌림, 직전 주기에 쌓인 잔 수 5잔 (라떼 버튼 안 누름, 우유 세척 버튼 안 누름) → 상태 예열 중, 고장 번호 없음, 단계 만들지 않음, 물 모자람 알림 남은 시간 5초 (`boiler_temp_dc`=879, `tank_present`=1, `tank_level_ml`=100, `btn_americano`=1, `heater_on`=1, `service_state`=0, `need_tray`=0, `drink_type`=0, `grounds_out_ms`=0, `rinse`=NoRinse, `pre(machine_state)`=2, `pre(unit_motor)`=2, `pre(unit_tries)`=0, `pre(espresso_seen)`=0, `pre(americano_seen)`=0, `pre(grounds_count)`=5, `btn_latte`=0, `btn_milk_clean`=0) | `machine_state`=1, `fault_code`=0, `phase`=Idle, `notice_ms`=5000 | 확인 필요 |
| supply-S6011 | 에스프레소 버튼 눌림, 보일러 87.9℃, 물통 있음, 남은 물 100mL, 아메리카노 버튼 눌림, 히터 켜짐, 온수·스팀 상태 없음, 물받이 표시 꺼짐, 음료 없음, 찌꺼기통이 빠진 시간 0초, 헹굼 단계 관계없음, 직전 주기에 상태 준비, 직전 주기에 유닛 모터 원위치 방향, 직전 주기에 반대쪽으로 뺀 횟수 0번, 직전 주기에 기억한 아메리카노 버튼 안 눌림, 직전 주기에 쌓인 잔 수 5잔 (라떼 버튼 안 누름, 우유 세척 버튼 안 누름) → 상태 예열 중, 고장 번호 없음, 단계 만들지 않음, 물 모자람 알림 남은 시간 5초 (`btn_espresso`=1, `boiler_temp_dc`=879, `tank_present`=1, `tank_level_ml`=100, `btn_americano`=1, `heater_on`=1, `service_state`=0, `need_tray`=0, `drink_type`=0, `grounds_out_ms`=0, `rinse`=NoRinse, `pre(machine_state)`=2, `pre(unit_motor)`=2, `pre(unit_tries)`=0, `pre(americano_seen)`=0, `pre(grounds_count)`=5, `btn_latte`=0, `btn_milk_clean`=0) | `machine_state`=1, `fault_code`=0, `phase`=Idle, `notice_ms`=5000 | 확인 필요 |
| supply-S6012 | 전원 버튼 안 눌림, 에스프레소 버튼 눌림, 보일러 87.9℃, 원위치 스위치 0, 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 물통 있음, 남은 물 100mL, 찌꺼기통 빠짐, 아메리카노 버튼 눌림, 물받이 표시 꺼짐, 직전 주기에 상태 준비, 직전 주기에 유닛 모터 원위치 방향, 직전 주기에 반대쪽으로 뺀 횟수 0번, 직전 주기에 기억한 에스프레소 버튼 안 눌림, 직전 주기에 기억한 아메리카노 버튼 안 눌림, 직전 주기에 쌓인 잔 수 5잔, 직전 주기에 쓰지 않은 시간 0.1초 (우유 세척 버튼 안 누름), 직전 주기에 석회 제거 단계 없음, 직전 주기에 석회 제거 버튼을 누른 시간 0초 → 상태 예열 중, 고장 번호 없음, 물 모자람 알림 남은 시간 5초 (`btn_power`=0, `btn_espresso`=1, `boiler_temp_dc`=879, `unit_at_home`=0, `btn_hot_water`=0, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=100, `grounds_present`=0, `btn_americano`=1, `need_tray`=0, `pre(machine_state)`=2, `pre(unit_motor)`=2, `pre(unit_tries)`=0, `pre(espresso_seen)`=0, `pre(americano_seen)`=0, `pre(grounds_count)`=5, `pre(idle_ms)`=100, `btn_milk_clean`=0, `pre(descale)`=NoDescale, `pre(descale_hold_ms)`=0) | `machine_state`=1, `fault_code`=0, `notice_ms`=5000 | 확인 필요 |
| supply-S6013 | 전원 버튼 안 눌림, 에스프레소 버튼 눌림, 보일러 87.9℃, 원위치 스위치 0, 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 물통 있음, 남은 물 100mL, 찌꺼기통 있음, 아메리카노 버튼 눌림, 물받이 표시 꺼짐, 직전 주기에 상태 준비, 직전 주기에 유닛 모터 원위치 방향, 직전 주기에 반대쪽으로 뺀 횟수 0번, 직전 주기에 기억한 에스프레소 버튼 안 눌림, 직전 주기에 기억한 아메리카노 버튼 안 눌림, 직전 주기에 쌓인 잔 수 10잔, 직전 주기에 찌꺼기통이 빠진 시간 4.999초, 직전 주기에 쓰지 않은 시간 0.1초 (우유 세척 버튼 안 누름), 직전 주기에 석회 제거 단계 없음, 직전 주기에 석회 제거 버튼을 누른 시간 0초 → 상태 예열 중, 고장 번호 없음, 물 모자람 알림 남은 시간 5초 (`btn_power`=0, `btn_espresso`=1, `boiler_temp_dc`=879, `unit_at_home`=0, `btn_hot_water`=0, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=100, `grounds_present`=1, `btn_americano`=1, `need_tray`=0, `pre(machine_state)`=2, `pre(unit_motor)`=2, `pre(unit_tries)`=0, `pre(espresso_seen)`=0, `pre(americano_seen)`=0, `pre(grounds_count)`=10, `pre(grounds_out_ms)`=4999, `pre(idle_ms)`=100, `btn_milk_clean`=0, `pre(descale)`=NoDescale, `pre(descale_hold_ms)`=0) | `machine_state`=1, `fault_code`=0, `notice_ms`=5000 | 확인 필요 |
| supply-S6014 | 에스프레소 버튼 눌림, 보일러 87.9℃, 물통 있음, 남은 물 100mL, 아메리카노 버튼 눌림, 히터 켜짐, 온수·스팀 상태 없음, 물받이 표시 꺼짐, 단계 만들지 않음, 찌꺼기통이 빠진 시간 0초, 헹굼 단계 관계없음, 직전 주기에 상태 준비, 직전 주기에 기억한 에스프레소 버튼 안 눌림, 직전 주기에 기억한 아메리카노 버튼 안 눌림, 직전 주기에 쌓인 잔 수 5잔 (우유 세척 버튼 안 누름) → 상태 예열 중, 고장 번호 4(유닛 걸림), 물 모자람 알림 남은 시간 5초 (`btn_espresso`=1, `boiler_temp_dc`=879, `tank_present`=1, `tank_level_ml`=100, `btn_americano`=1, `heater_on`=1, `service_state`=0, `need_tray`=0, `phase`=Idle, `grounds_out_ms`=0, `rinse`=NoRinse, `pre(machine_state)`=2, `pre(espresso_seen)`=0, `pre(americano_seen)`=0, `pre(grounds_count)`=5, `btn_milk_clean`=0) | `machine_state`=1, `fault_code`=4, `notice_ms`=5000 | 확인 필요 |
| supply-S6015 | 전원 버튼 안 눌림, 보일러 145.1℃, 원위치 스위치 0, 스팀 버튼 눌림, 물통 있음, 남은 물 100mL, 아메리카노 버튼 눌림, 켠 뒤로 준비가 된 적 없음, 직전 주기에 상태 준비, 직전 주기에 기억한 스팀 버튼 안 눌림, 직전 주기에 기억한 아메리카노 버튼 안 눌림 → 상태 꺼짐, 고장 번호 2(과열), 물 모자람 알림 남은 시간 0초 (`btn_power`=0, `boiler_temp_dc`=1451, `unit_at_home`=0, `btn_steam`=1, `tank_present`=1, `tank_level_ml`=100, `btn_americano`=1, `ready_seen`=0, `pre(machine_state)`=2, `pre(steam_seen)`=0, `pre(americano_seen)`=0) | `machine_state`=0, `fault_code`=2, `notice_ms`=0 | 확인 필요 |
| supply-S6016 | 보일러 0.0℃, 물통 있음, 남은 물 100mL, 아메리카노 버튼 눌림, 물 보충 표시 켜짐, 직전 주기에 상태 준비, 직전 주기에 기억한 아메리카노 버튼 안 눌림, 직전 주기에 물 모자람 알림 남은 시간 0.2초 → 상태 예열 중, 고장 번호 1(온도 센서), 물 모자람 알림 남은 시간 0.1초 (`boiler_temp_dc`=0, `tank_present`=1, `tank_level_ml`=100, `btn_americano`=1, `need_water`=1, `pre(machine_state)`=2, `pre(americano_seen)`=0, `pre(notice_ms)`=200) | `machine_state`=1, `fault_code`=1, `notice_ms`=100 | 확인 필요 |
| supply-S6017 | 보일러 145.1℃, 물통 있음, 남은 물 100mL, 아메리카노 버튼 눌림, 물 보충 표시 켜짐, 직전 주기에 상태 준비, 직전 주기에 기억한 아메리카노 버튼 안 눌림, 직전 주기에 물 모자람 알림 남은 시간 0.2초 → 상태 예열 중, 고장 번호 2(과열), 물 모자람 알림 남은 시간 0.1초 (`boiler_temp_dc`=1451, `tank_present`=1, `tank_level_ml`=100, `btn_americano`=1, `need_water`=1, `pre(machine_state)`=2, `pre(americano_seen)`=0, `pre(notice_ms)`=200) | `machine_state`=1, `fault_code`=2, `notice_ms`=100 | 확인 필요 |
| supply-S5001 | 물통 빠짐, 라떼 뒤 식히기 맞음, 직전 주기에 커피 단계 원위치 대기 → 상태 동작 중, 온수·스팀 상태 식히는 중, 커피 단계 없음 (`tank_present`=0, `idle_cool`=1, `pre(phase)`=WaitHome) | `machine_state`=3, `service_state`=5, `phase`=Idle | 확인 필요 |
| supply-S5002 | 전원 버튼 안 눌림, 에스프레소 버튼 안 눌림, 보일러 95.1℃, 원위치 스위치 0, 물통 끼워짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참 아님, 아메리카노 버튼 눌림, 확인 버튼 눌림, 라떼 버튼 눌림, 우유통 끼워짐, 헹굼 단계 관계없음, 켠 뒤로 준비가 된 적 없음, 씻지 않고 지난 시간 0.2초, 직전 주기에 상태 준비, 직전 주기에 반대쪽으로 뺀 횟수 0번, 직전 주기에 기억한 확인 버튼 안 눌림, 직전 주기에 기억한 아메리카노 버튼 안 눌림, 직전 주기에 찌꺼기 잔 수 5잔, 직전 주기에 기억한 라떼 버튼 안 눌림 → 상태 꺼짐, 고장 번호 없음, 물 모자람 알림 남은 시간 0초 (`btn_power`=0, `btn_espresso`=0, `boiler_temp_dc`=951, `unit_at_home`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `btn_americano`=1, `btn_ack`=1, `btn_latte`=1, `milk_present`=1, `rinse`=NoRinse, `ready_seen`=0, `milk_dirty_ms`=200, `pre(machine_state)`=2, `pre(unit_tries)`=0, `pre(ack_seen)`=0, `pre(americano_seen)`=0, `pre(grounds_count)`=5, `pre(latte_seen)`=0) | `machine_state`=0, `fault_code`=0, `notice_ms`=0 | 확인 필요 |
| supply-S5003 | 전원 버튼 안 눌림, 에스프레소 버튼 안 눌림, 보일러 95.1℃, 원위치 스위치 0, 물통 끼워짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참 아님, 찌꺼기통 끼워짐, 아메리카노 버튼 눌림, 확인 버튼 눌림, 라떼 버튼 눌림, 우유통 끼워짐, 헹굼 단계 관계없음, 켠 뒤로 준비가 된 적 없음, 씻지 않고 지난 시간 0.2초, 직전 주기에 상태 준비, 직전 주기에 반대쪽으로 뺀 횟수 0번, 직전 주기에 기억한 확인 버튼 안 눌림, 직전 주기에 기억한 아메리카노 버튼 안 눌림, 직전 주기에 찌꺼기통이 빠진 시간 4.999초, 직전 주기에 기억한 라떼 버튼 안 눌림 → 상태 꺼짐, 고장 번호 없음, 물 모자람 알림 남은 시간 0초 (`btn_power`=0, `btn_espresso`=0, `boiler_temp_dc`=951, `unit_at_home`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `btn_americano`=1, `btn_ack`=1, `btn_latte`=1, `milk_present`=1, `rinse`=NoRinse, `ready_seen`=0, `milk_dirty_ms`=200, `pre(machine_state)`=2, `pre(unit_tries)`=0, `pre(ack_seen)`=0, `pre(americano_seen)`=0, `pre(grounds_out_ms)`=4999, `pre(latte_seen)`=0) | `machine_state`=0, `fault_code`=0, `notice_ms`=0 | 확인 필요 |
| supply-S5004 | 전원 버튼 안 눌림, 에스프레소 버튼 안 눌림, 보일러 95.1℃, 원위치 스위치 0, 물통 끼워짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 참 아님, 찌꺼기통 끼워짐, 아메리카노 버튼 눌림, 라떼 버튼 눌림, 우유통 끼워짐, 헹굼 단계 관계없음, 켠 뒤로 준비가 된 적 없음, 씻지 않고 지난 시간 0.2초, 직전 주기에 상태 준비, 직전 주기에 기억한 아메리카노 버튼 안 눌림, 직전 주기에 찌꺼기 잔 수 5잔, 직전 주기에 기억한 라떼 버튼 안 눌림 → 상태 꺼짐, 고장 번호 4(유닛 걸림), 물 모자람 알림 남은 시간 0초 (`btn_power`=0, `btn_espresso`=0, `boiler_temp_dc`=951, `unit_at_home`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `btn_americano`=1, `btn_latte`=1, `milk_present`=1, `rinse`=NoRinse, `ready_seen`=0, `milk_dirty_ms`=200, `pre(machine_state)`=2, `pre(americano_seen)`=0, `pre(grounds_count)`=5, `pre(latte_seen)`=0) | `machine_state`=0, `fault_code`=4, `notice_ms`=0 | 확인 필요 |
| supply-S30001 | 전원 버튼 안 눌림, 보일러 92.9℃, 원위치 스위치 0, 물통 끼워짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 차지 않음, 아메리카노 버튼 눌림, 확인 버튼 안 눌림, 켠 뒤로 준비가 된 적 없음, 직전 주기에 상태 준비, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 기억한 아메리카노 버튼 안 눌림, 직전 주기에 석회 제거 버튼을 누른 시간 3초 → 상태 꺼짐, 고장 번호 4(유닛 걸림), 물 모자람 알림 남은 시간 0초 (`btn_power`=0, `boiler_temp_dc`=929, `unit_at_home`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `btn_americano`=1, `btn_ack`=0, `ready_seen`=0, `pre(machine_state)`=2, `pre(fault_code)`=4, `pre(americano_seen)`=0, `pre(descale_hold_ms)`=3000) | `machine_state`=0, `fault_code`=4, `notice_ms`=0 | 확인 필요 |
| supply-S30002 | 전원 버튼 안 눌림, 보일러 92.9℃, 원위치 스위치 0, 물통 끼워짐, 남은 물 100mL, 물받이 끼워짐, 물받이 가득 차지 않음, 아메리카노 버튼 눌림, 확인 버튼 안 눌림, 석회 제거 버튼 눌림, 켠 뒤로 준비가 된 적 없음, 직전 주기에 상태 준비, 직전 주기에 고장 번호 4(유닛 걸림), 직전 주기에 기억한 아메리카노 버튼 안 눌림, 직전 주기에 석회 제거 버튼을 누른 시간 2.999초 → 상태 꺼짐, 고장 번호 4(유닛 걸림), 물 모자람 알림 남은 시간 0초 (`btn_power`=0, `boiler_temp_dc`=929, `unit_at_home`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `btn_americano`=1, `btn_ack`=0, `btn_descale`=1, `ready_seen`=0, `pre(machine_state)`=2, `pre(fault_code)`=4, `pre(americano_seen)`=0, `pre(descale_hold_ms)`=2999) | `machine_state`=0, `fault_code`=4, `notice_ms`=0 | 확인 필요 |

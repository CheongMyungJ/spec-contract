<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# rinse 자동 헹굼과 자동 꺼짐

60.0℃ 미만에서 켜면 `rinse`가 Due(예열) → 필요하면 StartWait(기다림) → StartRinse(헹굼) → NoRinse(준비) 순서로 간다. 켠 뒤로 커피를 뽑았으면 끌 때 필요하면 OffCool(식힘) → 필요하면 OffWait(60초까지 기다림) → OffRinse(헹굼) → 꺼짐 순서로 간다. OffCool과 OffWait에서 전원 버튼을 다시 누르면 바로 꺼진다. 준비가 된 뒤 30분 동안 커피, 온수, 스팀을 쓰지 않으면 전원 버튼을 누른 것과 같이 끈다. 헹구지 않고 바로 끄는 때는 PWR-003, SVC-008, BREW-014가, 추출 밸브와 펌프는 BREW-019와 BREW-018이 정한다. 안전 정지는 늘 먼저이며 헹구지 않고 바로 꺼진다. 내부 값은 동작을 설명하기 위한 것이므로, 출력이 모든 주기에 같다면 다른 방식으로 구현해도 된다.

상태: draft · 요구사항 20개 · 계약이 있는 요구사항 20개

## 요구사항

### RIN-001 켤 때 헹굼 예정

**When** `StartDue`이면, 제어기는 같은 주기에 `rinse`를 Due로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 식은 채로 켠 기기에는 고인 물이나 남은 커피가 있을 수 있어 예열 뒤에 헹군다
- **검증:** 시험: 59.9℃에서 켜면 93.0℃가 된 뒤 헹구고, 60.0℃에서 켜면 헹구지 않고 93.0℃가 된 주기에 준비가 된다. 준비가 된 뒤 87.9℃로 식었다가 다시 데워져도 헹구지 않는다
- **출처:** REQ-30, REQ-30-A3, REQ-30-A7, REQ-31-A6, REQ-31-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `StartDue` | `rinse == 'Due'` | 조건부 증명 |

### RIN-002 예열이 끝나면 헹구기 시작

**While** `RinseOk`인 동안, **When** `StartHeated`가 되면, 제어기는 같은 주기에 `rinse`를 StartRinse로, `machine_state`를 3(동작 중)으로, `service_state`를 0(없음)으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 첫 커피에 고인 물이 섞이지 않게 한다
- **검증:** 시험: 25.0℃에서 켜면 93.0℃가 된 주기에 `machine_state`가 3, `rinse_active`가 1이 되고 추출 밸브와 펌프가 켜진다. 물통을 빼고 켠 뒤 예열이 끝나고 물통을 끼우면 버튼을 누르지 않아도 그 주기에 헹구기 시작한다. 찌꺼기통이 빠져 있거나 비우기 표시가 켜져 있어도 헹군다
- **출처:** REQ-18, REQ-30, REQ-30-A2, REQ-30-A4, REQ-33, REQ-33-A1, REQ-31-A3, REQ-31-A6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `StartHeated and RinseOk` | `rinse == 'StartRinse' and machine_state == 3 and service_state == 0` | 조건부 증명 |

### RIN-003 헹굴 수 없으면 예열 중으로 기다리기

**While** `RinseOk`가 아닌 동안, **When** `StartHeated`가 되면, 제어기는 `rinse`를 StartWait로, `machine_state`를 1(예열 중)로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 헹구지 못한 기기를 준비로 알리지 않는다
- **검증:** 시험: 물통 빠짐, 물 99mL, 물받이 빠짐, 물받이 가득 참 각각에서 예열이 끝나도 `machine_state`가 1로 남고 해당 표시등이 켜져 있으며, 문제가 풀린 주기에 헹구기 시작한다. 커피, 온수, 스팀 버튼은 듣지 않는다
- **출처:** REQ-18, REQ-30-A4, REQ-33, REQ-30-A2, REQ-30-A8

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `StartHeated and not RinseOk` | `rinse == 'StartWait' and machine_state == 1` | 조건부 증명 |

### RIN-004 켤 때 헹굼이 끝나면 준비로

**While** 직전 주기의 `rinse`가 StartRinse이고 `PowerPress`와 `SafetyStop`이 모두 아닌 동안, **When** `RinseDone`이 되면, 제어기는 같은 주기에 `machine_state`를 `boiler_temp_dc`가 880(88.0℃) 이상이면 2(준비)로, 미만이면 1(예열 중)로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 헹굼까지 끝나야 커피를 주문할 수 있다
- **검증:** 시험: 30.0mL가 된 주기에 88.0℃이면 2, 87.9℃이면 1이 나온다. 헹구는 중 물통이나 물받이를 빼면 그 주기에 물이 멈추고 2가 나오며 다시 끼워도 헹구지 않는다
- **출처:** REQ-30, REQ-30-A2, REQ-30-A5, REQ-31-A6, REQ-30-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(rinse) == 'StartRinse' and RinseDone and not PowerPress and not SafetyStop and boiler_temp_dc >= 880` | `machine_state == 2` | 조건부 증명 |
| C2 | `pre(rinse) == 'StartRinse' and RinseDone and not PowerPress and not SafetyStop and boiler_temp_dc < 880` | `machine_state == 1` | 조건부 증명 |

### RIN-005 너무 뜨거우면 식힌 뒤 헹구기

**When** `OffCooling`이면, 제어기는 커피, 온수, 스팀 버튼과 관계없이 `rinse`를 OffCool로, `service_state`를 5(식히는 중)로 해야 한다

- **분류:** 안전 · 필수 · EARS 이벤트
- **근거:** 스팀 온도의 물을 추출 쪽으로 흘리지 않는다
- **검증:** 시험: 커피를 뽑은 뒤 스팀 분출 중에 전원 버튼을 누르면 그 주기에 스팀 밸브가 닫히고 5가 나온다. 95.1℃에서는 5, 95.0℃가 된 주기에는 헹구기 시작한다. 그동안 스팀 버튼을 눌러도 변화가 없다
- **출처:** REQ-31-A1, REQ-31-A2, REQ-31-A3, REQ-31-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `OffCooling` | `rinse == 'OffCool' and service_state == 5` | 조건부 증명 |

### RIN-006 끄기 전에 헹구기 시작

**While** `RinseOk`인 동안, **When** `OffTurn`이면, 제어기는 같은 주기에 `rinse`를 OffRinse로, `machine_state`를 3(동작 중)으로, `service_state`를 0(없음)으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 커피를 뽑은 뒤 추출 쪽에 남은 커피를 씻어 낸다
- **검증:** 시험: 커피를 뽑은 뒤 준비에서 전원 버튼을 누른 주기에 `machine_state`는 3, `rinse_active`는 1이 되고 추출 밸브와 펌프가 켜진다. 커피를 만드는 중에 누르면 커피가 끝난 주기에, 온수 중에 누르면 온수를 멈춘 주기에 시작한다. 30분 자동 꺼짐도 같다. 물통이 없어 기다리다가 끼운 주기에도 시작한다
- **출처:** REQ-18, REQ-31, REQ-31-A1, REQ-32, REQ-32-A1, REQ-30-A4, REQ-33, REQ-34, REQ-34-A1, REQ-31-A3, REQ-33-A1, REQ-31-A6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `OffTurn and RinseOk` | `rinse == 'OffRinse' and machine_state == 3 and service_state == 0` | 조건부 증명 |

### RIN-007 끄기 전에 헹굴 수 있기를 기다리기

**While** `RinseOk`가 아니고 `OffTimeout`도 아닌 동안, **When** `OffTurn`이면, 제어기는 `rinse`를 OffWait로, `machine_state`를 3(동작 중)으로, `service_state`를 0(없음)으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 사람이 물통이나 물받이를 되돌려 놓을 시간을 준다
- **검증:** 시험: 커피를 뽑은 뒤 물통을 빼고 전원 버튼을 누르면 연속 600주기 동안 3이 나오고 `rinse_active`는 0이다. 물 보충 표시와 물받이 표시는 계속 나온다
- **출처:** REQ-18, REQ-30-A4, REQ-31-A4, REQ-31-A6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `OffTurn and not RinseOk and not OffTimeout` | `rinse == 'OffWait' and machine_state == 3 and service_state == 0` | 조건부 증명 |

### RIN-008 60초가 지나면 헹구지 않고 끄기

**When** `OffTimeout`이면, 제어기는 같은 주기에 `machine_state`를 0(꺼짐)으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 꺼지지 않은 채 남아 있지 않게 한다
- **검증:** 시험: 기다리기 시작한 주기부터 연속 600주기 3이 나오고 601번째 주기에 0이 나온다. 601번째 주기에 문제가 풀리면 끄지 않고 헹군다
- **출처:** REQ-30-A4, REQ-31-A6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `OffTimeout` | `machine_state == 0` | 조건부 증명 |

### RIN-009 헹군 뒤 끄기

**While** 직전 주기의 `rinse`가 OffRinse인 동안, **When** `RinseDone`이 되면, 제어기는 같은 주기에 `machine_state`를 0(꺼짐)으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 헹굼을 마치면 끈다
- **검증:** 시험: 30.0mL가 된 주기에 0이 나온다. 헹구는 중 물통이나 물받이를 빼면 그 주기에 0이 나온다. 유량이 0이면 펌프가 연속 50주기 돌고 51번째 주기에 0이 나온다
- **출처:** REQ-31, REQ-30-A5, REQ-31-A2, REQ-34, REQ-31-A1, REQ-30-A4, REQ-34-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(rinse) == 'OffRinse' and RinseDone` | `machine_state == 0` | 조건부 증명 |

### RIN-010 헹굼 계속

**When** `RinseStay`이면, 제어기는 다른 버튼과 관계없이 `rinse`를 직전 값으로 유지하고 `machine_state`를 3(동작 중)으로, `service_state`를 0(없음)으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 30mL를 채울 때까지 헹군다
- **검증:** 시험: 29.9mL에서는 물이 나온다. 헹구는 중 커피, 온수, 스팀 버튼을 누르거나 물이 99mL가 되거나 물받이가 가득 차거나 찌꺼기통이 빠져도 변화가 없다. 끌 때 헹굼 중에는 전원 버튼을 눌러도 변화가 없다
- **출처:** REQ-30, REQ-31, REQ-30-A5, REQ-31-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RinseStay` | `rinse == pre(rinse) and machine_state == 3 and service_state == 0` | 조건부 증명 |

### RIN-011 켤 때 헹굼 중에 끄기

**While** 직전 주기의 `rinse`가 StartRinse인 동안, **When** `PowerPress`가 일어나면, 제어기는 같은 주기에 `machine_state`를 0(꺼짐)으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 아직 커피를 뽑지 않았으므로 다시 헹굴 까닭이 없다
- **검증:** 시험: 켤 때 헹구는 중 전원 버튼을 누른 주기에 물이 멈추고 0이 나온다
- **출처:** REQ-31-A2, REQ-32

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(rinse) == 'StartRinse' and PowerPress` | `machine_state == 0` | 조건부 증명 |

### RIN-012 헹굼과 관계없는 때

**While** `StartDue`, `StartHeated`, `OffCooling`, `RinseStay`가 모두 아니고, `OffTurn`이 아니거나 `OffTimeout`인 동안, 제어기는 `rinse`를 NoRinse로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 정한 때에만 헹군다
- **검증:** 시험: `SafetyStop`이면 어느 단계에서든 바로 헹굼을 그만두고 꺼진다. 커피를 뽑지 않았으면 끌 때 물이 나오지 않는다. 분쇄가 끊겨 유닛에 원두가 남아 있으면 켤 때도 끌 때도 헹구지 않는다
- **출처:** REQ-30-A3, REQ-32, REQ-30-A5, REQ-30-A6, REQ-30-A7, REQ-31-A3, REQ-31-A6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not StartDue and not StartHeated and not OffCooling and not RinseStay and not (OffTurn and not OffTimeout)` | `rinse == 'NoRinse'` | 조건부 증명 |

### RIN-013 헹굼 표시

**While** `rinse`가 StartRinse 또는 OffRinse인 동안, 제어기는 `rinse_active`를 1로 하고, 그 밖의 경우에는 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 추출구에서 물이 나오는 까닭을 알린다
- **검증:** 시험: 헹구는 물을 흘리는 모든 주기에 1, 기다리거나 식히는 동안을 포함한 나머지 주기에 0이다
- **출처:** REQ-30, REQ-31, REQ-31-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `rinse in {'StartRinse', 'OffRinse'}` | `rinse_active == 1` | 조건부 증명 |
| C2 | `not (rinse in {'StartRinse', 'OffRinse'})` | `rinse_active == 0` | 조건부 증명 |

### RIN-014 헹군 물의 양 재기

**While** `rinse_active`와 직전 주기의 `rinse_active`가 모두 1인 동안, 제어기는 `rinse_dml`을 직전 값에 이번 주기의 `flow_dml`을 더한 값(320을 넘으면 320)으로 하고, 그 밖의 경우에는 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** `flow_dml`은 직전 100ms의 양이므로 펌프를 켠 첫 주기의 값은 이번 헹굼의 물이 아니다
- **검증:** 시험: 펌프를 켠 첫 주기의 유량은 더하지 않고 다음 주기부터 더한다
- **출처:** REQ-30, REQ-31

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `rinse_active == 1 and pre(rinse_active) == 1` | `rinse_dml == min(pre(rinse_dml) + flow_dml, 320)` | 조건부 증명 |
| C2 | `not (rinse_active == 1 and pre(rinse_active) == 1)` | `rinse_dml == 0` | 조건부 증명 |

### RIN-015 헹굼 단계의 시간 재기

**While** `rinse`가 직전 주기와 다른 동안, 제어기는 `rinse_ms`를 0 ms로 하고, `rinse`가 직전 주기와 같으면 직전 값에 100 ms를 더한 값(60000 ms를 넘으면 60000 ms)으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 기다림 60초와 헹굼 한도 60초를 잰다
- **검증:** 시험: 물이 조금씩만 나오면 헹구는 물이 연속 600주기 나오고 다음 주기에 멈춘다
- **출처:** REQ-30-A4, REQ-30-A5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `changed(rinse)` | `rinse_ms == ms(0)` | 조건부 증명 |
| C2 | `not (changed(rinse))` | `rinse_ms == min(pre(rinse_ms) + ms(100), ms(60000))` | 조건부 증명 |

### RIN-016 커피를 뽑았는지 기억

**While** `machine_state`와 직전 주기의 `machine_state`가 모두 0(꺼짐)이 아니고, 직전 주기의 `coffee_made`가 1이거나, 이번 주기에 `phase`가 Brew이고 `valve_brew`가 1인 동안, 제어기는 `coffee_made`를 1로 하고, 그 밖의 경우에는 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 추출 쪽이 커피로 더러워졌는지 가려낸다
- **검증:** 시험: 추출 중에 취소된 커피도 뽑은 것으로 본다. 분쇄 중에 취소된 커피, 온수, 스팀, 켤 때 헹굼만 있었으면 끌 때 헹구지 않는다. 껐다가 켜면 처음부터 다시 본다
- **출처:** REQ-32, REQ-32-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `machine_state != 0 and pre(machine_state) != 0 and (pre(coffee_made) == 1 or (phase == 'Brew' and valve_brew == 1))` | `coffee_made == 1` | 조건부 증명 |
| C2 | `not (machine_state != 0 and pre(machine_state) != 0 and (pre(coffee_made) == 1 or (phase == 'Brew' and valve_brew == 1)))` | `coffee_made == 0` | 조건부 증명 |

### RIN-017 준비가 된 적이 있는지 기억

**While** `machine_state`가 0(꺼짐)이 아니고, 직전 주기의 `ready_seen`이 1이거나 이번 주기의 `machine_state`가 2(준비)인 동안, 제어기는 `ready_seen`을 1로 하고, 그 밖의 경우에는 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 처음 예열하는 시간을 30분에 넣지 않는다
- **검증:** 시험: 처음 예열이 30분을 넘어도 꺼지지 않는다
- **출처:** REQ-34-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `machine_state != 0 and (pre(ready_seen) == 1 or machine_state == 2)` | `ready_seen == 1` | 조건부 증명 |
| C2 | `not (machine_state != 0 and (pre(ready_seen) == 1 or machine_state == 2))` | `ready_seen == 0` | 조건부 증명 |

### RIN-018 쓰지 않은 시간 재기

**While** `machine_state`와 직전 주기의 `machine_state`가 모두 1(예열 중) 또는 2(준비)이고 직전 주기의 `ready_seen`이 1인 동안, 제어기는 버튼, 통, 다이얼, 2잔 스위치와 관계없이 `idle_ms`를 직전 값에 100 ms를 더한 값(1800000 ms를 넘으면 1800000 ms)으로 하고, 그 밖의 경우에는 0 ms로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 아무도 안 쓰는 기기를 알아서 끈다. 커피, 온수, 스팀이 시작되면 0이 되고 끝난 주기부터 다시 잰다
- **검증:** 시험: 처음 준비가 된 주기나 커피가 끝난 주기부터 18000주기 켜져 있고 다음 주기에 끄기 시작한다. 그 주기에 받는 주문이 있으면 주문을 따른다. 막힌 버튼을 누르거나 통을 빼거나 다이얼을 돌려도 시간은 그대로 간다. 커피가 멈춘 동안은 세지 않고 그 커피가 끝난 주기부터 센다
- **출처:** REQ-34, REQ-34-A1, REQ-34-A2, REQ-34-A3, REQ-34-A4, REQ-31-A6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `machine_state in {1, 2} and pre(machine_state) in {1, 2} and pre(ready_seen) == 1` | `idle_ms == min(pre(idle_ms) + ms(100), ms(1800000))` | 조건부 증명 |
| C2 | `not (machine_state in {1, 2} and pre(machine_state) in {1, 2} and pre(ready_seen) == 1)` | `idle_ms == ms(0)` | 조건부 증명 |

### RIN-019 헹굼 단계와 기기 상태의 짝

**While** `rinse`가 NoRinse가 아닌 동안, 제어기는 `rinse`가 Due나 StartWait이면 `machine_state`가 1(예열 중)이고 `coffee_made`가 0이게, StartRinse, OffWait, OffRinse이면 `machine_state`가 3(동작 중)이고 `service_state`가 0(없음)이게, StartRinse이면 `coffee_made`도 0이게, OffCool이면 `service_state`가 5(식히는 중)이게 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 헹굼 단계마다 표시가 하나로 정해져 다른 동작과 겹치지 않는다
- **검증:** 분석: `rinse`와 `machine_state`, `service_state`, `coffee_made`의 짝을 모든 시험의 매 주기에 확인한다
- **출처:** REQ-30-A2, REQ-30-A4, REQ-31-A1, REQ-31-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `rinse in {'Due', 'StartWait'}` | `machine_state == 1 and coffee_made == 0` | 조건부 증명 |
| C2 | `rinse in {'StartRinse', 'OffWait', 'OffRinse'}` | `machine_state == 3 and service_state == 0` | 조건부 증명 |
| C3 | `rinse == 'StartRinse'` | `coffee_made == 0` | 조건부 증명 |
| C4 | `rinse == 'OffCool'` | `service_state == 5` | 조건부 증명 |

### RIN-020 식히거나 기다리는 중 다시 눌러 바로 끄기

**While** 직전 주기의 `rinse`가 OffCool 또는 OffWait인 동안, **When** `PowerPress`가 일어나면, 제어기는 헹구지 않고 같은 주기에 `machine_state`를 0(꺼짐)으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 식히는 물이 계속 나오거나 온도가 내려가지 않을 때 사람이 바로 끌 수 있게 한다
- **검증:** 시험: 커피를 뽑은 뒤 스팀 중에 끄고 식히는 동안 전원 버튼을 뗐다가 다시 누른 주기에 0이 나오고 모든 밸브와 펌프가 꺼진다. 물통이 없어 기다리는 중에 다시 눌러도 같다. 처음 누른 버튼을 계속 누르고 있는 것은 다시 누른 것이 아니다
- **출처:** REQ-31-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(rinse) in {'OffCool', 'OffWait'} and PowerPress` | `machine_state == 0` | 조건부 증명 |

## 증명된 성질

| ID | 성질 | 식 | 판정 |
|---|---|---|---|
| RIN-P1 | 켠 뒤로 커피를 뽑은 기기가 안전 정지가 아닌데 꺼지면, 헹굼이 끝났거나, 60초를 기다려도 헹굴 수 없었거나, 식히거나 기다리는 중에 전원 버튼을 다시 눌렀거나, 유닛에 원두가 남아 있었다. 이를 위해 내부 값은 늘 `StateOk`를 지킨다 | `implies(pre(coffee_made) == 1 and machine_state == 0 and not SafetyStop, (pre(rinse) == 'OffRinse' and RinseDone) or OffTimeout or (pre(rinse) in {'OffCool', 'OffWait'} and PowerPress) or pre(bean_ms) > 0) and StateOk` | 증명됨 (2단계 귀납) |
| RIN-P2 | 켤 때 헹굼이 예정되었거나 기다리는 중이었으면, 유닛에 원두가 남은 때를 빼고, 헹구지 않은 채 준비가 되거나 커피를 만들지 않는다 | `implies(pre(rinse) in {'Due', 'StartWait'} and (machine_state == 2 or phase != 'Idle'), pre(bean_ms) > 0) and StateOk` | 증명됨 (2단계 귀납) |
| RIN-P3 | 헹구는 물이 나오는 동안 유닛은 원위치에 멈춰 있고, 물통과 물받이가 끼워져 있으며, 이미 흘린 물은 30.0mL 미만이고 흘린 시간은 60초 미만이다. 이를 위해 내부 값은 늘 `StateOk`를 지킨다 | `implies(rinse_active == 1, unit_at_home == 1 and unit_motor == 0 and tank_present == 1 and tray_present == 1 and rinse_dml < 300 and rinse_ms < ms(60000)) and StateOk` | 증명됨 (2단계 귀납) |
| RIN-P4 | 준비가 된 뒤로 준비나 예열 중인 채 30분 이상 켜져 있지 않는다. 이를 위해 내부 값은 늘 `StateOk`를 지킨다 | `implies(machine_state in {1, 2} and ready_seen == 1, idle_ms < ms(1800000)) and StateOk` | 증명됨 (2단계 귀납) |
| RIN-P5 | 온수, 스팀, 식히는 중이던 기기가 헹구기 시작하는 주기에 보일러는 95.0℃ 이하이다. 이를 위해 내부 값은 늘 `StateOk`를 지킨다 | `implies(rinse_active == 1 and pre(service_state) != 0, boiler_temp_dc <= 950) and StateOk` | 증명됨 (2단계 귀납) |

## 확인한 상황

솔버가 조건마다 경계의 안팎을 골라 사람에게 보여 준 예입니다. 빌드할 때마다 계약이 지금도 같은 결과를 내는지 다시 증명합니다.

| ID | 상황 | 결과 | 사람 확인 |
|---|---|---|---|
| rinse-S9001 | 꺼짐, 보일러 59.9℃에서 전원 버튼을 누름 → 예열 중으로 표시하고, 예열 뒤에 헹굴 예정이다 (`boiler_temp_dc`=599, `btn_power`=1, `unit_at_home`=1, `unit_at_press`=0, `tank_present`=1, `tank_level_ml`=1000, `tray_present`=1, `tray_full`=0, `pre(unit_motor)`=0, `pre(service_state)`=0, `pre(pump_off_ms)`=2000, `pre(machine_state)`=0, `pre(power_seen)`=0) | `machine_state`=1, `rinse`=Due, `rinse_active`=0 | 승인 · 담당자 · 2026-12-24 |
| rinse-S9002 | 꺼짐, 보일러 60.0℃에서 전원 버튼을 누름 → 예열 중으로 표시하고, 켤 때 헹굼은 하지 않는다 (`boiler_temp_dc`=600, `btn_power`=1, `unit_at_home`=1, `unit_at_press`=0, `tank_present`=1, `tank_level_ml`=1000, `tray_present`=1, `tray_full`=0, `pre(unit_motor)`=0, `pre(service_state)`=0, `pre(pump_off_ms)`=2000, `pre(machine_state)`=0, `pre(power_seen)`=0) | `machine_state`=1, `rinse`=NoRinse | 승인 · 담당자 · 2026-12-24 |
| rinse-S9003 | 25℃에서 켜 예열이 끝나 93.0℃가 됨, 물 99mL → 예열 중으로 두고 물 보충 표시를 켠 채 기다린다 (`boiler_temp_dc`=930, `btn_power`=0, `unit_at_home`=1, `unit_at_press`=0, `tank_present`=1, `tank_level_ml`=99, `tray_present`=1, `tray_full`=0, `pre(unit_motor)`=0, `pre(service_state)`=0, `pre(pump_off_ms)`=2000, `pre(machine_state)`=1, `pre(rinse)`=Due, `pre(bean_ms)`=0) | `machine_state`=1, `rinse`=StartWait, `rinse_active`=0, `need_water`=1 | 승인 · 담당자 · 2026-12-24 |
| rinse-S9004 | 켤 때 헹굼을 기다리다가 물통을 채워 1000mL가 됨 → 버튼을 누르지 않아도 그 순간 헹구기 시작한다 (`boiler_temp_dc`=930, `btn_power`=0, `unit_at_home`=1, `unit_at_press`=0, `tank_present`=1, `tank_level_ml`=1000, `tray_present`=1, `tray_full`=0, `pre(unit_motor)`=0, `pre(service_state)`=0, `pre(pump_off_ms)`=2000, `pre(machine_state)`=1, `pre(rinse)`=StartWait) | `machine_state`=3, `rinse_active`=1, `valve_brew`=1, `pump_on`=1 | 승인 · 담당자 · 2026-12-24 |
| rinse-S9005 | 커피를 뽑은 뒤 스팀이 나오는 중 130.0℃에서 전원 버튼을 누름 → 스팀을 멈추고, 온수 노즐로 물을 흘려 식히기 시작한다 (`boiler_temp_dc`=1300, `btn_power`=1, `unit_at_home`=1, `unit_at_press`=0, `tank_present`=1, `tank_level_ml`=1000, `tray_present`=1, `tray_full`=0, `pre(unit_motor)`=0, `pre(service_state)`=4, `pre(pump_off_ms)`=2000, `pre(machine_state)`=3, `pre(rinse)`=NoRinse, `pre(power_seen)`=0, `pre(coffee_made)`=1, `pre(bean_ms)`=0) | `machine_state`=3, `service_state`=5, `valve_steam`=0, `valve_hot_water`=1, `rinse`=OffCool | 승인 · 담당자 · 2026-12-24 |
| rinse-S9006 | 끄려고 식히는 중 95.1℃에서 전원 버튼을 다시 누름 → 물을 멈추고 헹구지 않은 채 바로 꺼진다 (`boiler_temp_dc`=951, `btn_power`=1, `unit_at_home`=1, `unit_at_press`=0, `tank_present`=1, `tank_level_ml`=1000, `tray_present`=1, `tray_full`=0, `pre(unit_motor)`=0, `pre(service_state)`=5, `pre(pump_off_ms)`=2000, `pre(machine_state)`=3, `pre(rinse)`=OffCool, `pre(power_seen)`=0) | `machine_state`=0, `service_state`=0, `valve_hot_water`=0, `rinse`=NoRinse | 확인 필요 |
| rinse-S9007 | 커피를 뽑은 뒤 물통이 빠진 채 전원 버튼을 누름 → 꺼지지 않고 동작 중으로 표시한 채 기다린다 (`boiler_temp_dc`=930, `btn_power`=1, `unit_at_home`=1, `unit_at_press`=0, `tank_present`=0, `tank_level_ml`=1000, `tray_present`=1, `tray_full`=0, `pre(unit_motor)`=0, `pre(service_state)`=0, `pre(pump_off_ms)`=2000, `pre(machine_state)`=2, `pre(rinse)`=NoRinse, `pre(power_seen)`=0, `pre(coffee_made)`=1, `pre(bean_ms)`=0) | `machine_state`=3, `rinse`=OffWait, `rinse_active`=0, `need_water`=1 | 승인 · 담당자 · 2026-12-24 |
| rinse-S9008 | 끄기 전에 60초를 기다렸는데 물통이 여전히 없음 → 헹구지 않고 꺼진다 (`boiler_temp_dc`=930, `btn_power`=0, `unit_at_home`=1, `unit_at_press`=0, `tank_present`=0, `tank_level_ml`=1000, `tray_present`=1, `tray_full`=0, `pre(unit_motor)`=0, `pre(service_state)`=0, `pre(pump_off_ms)`=2000, `pre(machine_state)`=3, `pre(rinse)`=OffWait, `pre(rinse_ms)`=59900) | `machine_state`=0, `rinse_active`=0 | 승인 · 담당자 · 2026-12-24 |
| rinse-S9009 | 켤 때 헹구는 중 15mL에서 물통이 빠짐 → 물을 멈추고 준비로 표시한다. 다시 끼워도 헹구지 않는다 (`boiler_temp_dc`=930, `btn_power`=0, `unit_at_home`=1, `unit_at_press`=0, `tank_present`=0, `tank_level_ml`=1000, `tray_present`=1, `tray_full`=0, `pre(unit_motor)`=0, `pre(service_state)`=0, `pre(pump_off_ms)`=0, `pre(machine_state)`=3, `pre(rinse)`=StartRinse) | `machine_state`=2, `rinse`=NoRinse, `rinse_active`=0 | 승인 · 담당자 · 2026-12-24 |
| rinse-S9010 | 커피를 만드는 중에 전원 버튼을 눌러 두었고 유닛이 원위치에 돌아와 커피가 끝남 → 그 순간 추출구 쪽으로 헹구는 물을 흘린다 (`boiler_temp_dc`=930, `btn_power`=0, `unit_at_home`=1, `unit_at_press`=0, `tank_present`=1, `tank_level_ml`=1000, `tray_present`=1, `tray_full`=0, `pre(unit_motor)`=0, `pre(service_state)`=0, `pre(pump_off_ms)`=2000, `pre(machine_state)`=3, `pre(rinse)`=NoRinse, `pre(phase)`=Return, `pre(pour)`=NoPour, `pre(off_pending)`=1, `pre(coffee_made)`=1, `pre(bean_ms)`=0) | `machine_state`=3, `rinse_active`=1, `valve_brew`=1, `drink_type`=0 | 승인 · 담당자 · 2026-12-24 |
| rinse-S9011 | 커피를 뽑은 뒤 준비 상태로 30분이 되는 순간 막히지 않은 에스프레소 버튼을 누름 → 꺼지지 않고 커피를 만든다 (`boiler_temp_dc`=930, `btn_power`=0, `unit_at_home`=1, `unit_at_press`=0, `tank_present`=1, `tank_level_ml`=1000, `tray_present`=1, `tray_full`=0, `pre(unit_motor)`=0, `pre(service_state)`=0, `pre(pump_off_ms)`=2000, `btn_espresso`=1, `grounds_present`=1, `pre(grounds_count)`=0, `pre(espresso_seen)`=0, `pre(machine_state)`=2, `pre(rinse)`=NoRinse, `pre(idle_ms)`=1799900) | `machine_state`=3, `drink_type`=1, `rinse`=NoRinse | 승인 · 담당자 · 2026-12-24 |
| rinse-S9012 | 한 번 준비가 된 뒤 식어 다시 예열 중 90.0℃, 커피는 뽑지 않았고 쓰지 않은 지 30분이 됨 → 헹구지 않고 꺼진다 (`boiler_temp_dc`=900, `btn_power`=0, `unit_at_home`=1, `unit_at_press`=0, `tank_present`=1, `tank_level_ml`=1000, `tray_present`=1, `tray_full`=0, `pre(unit_motor)`=0, `pre(service_state)`=0, `pre(pump_off_ms)`=2000, `pre(machine_state)`=1, `pre(rinse)`=NoRinse, `pre(ready_seen)`=1, `pre(idle_ms)`=1799900, `pre(coffee_made)`=0) | `machine_state`=0, `rinse_active`=0 | 확인 필요 |
| rinse-S9013 | 끄기 전에 물통을 기다리는 중 전원 버튼을 다시 누름 → 헹구지 않고 바로 꺼진다 (`boiler_temp_dc`=930, `btn_power`=1, `unit_at_home`=1, `unit_at_press`=0, `tank_present`=0, `tank_level_ml`=1000, `tray_present`=1, `tray_full`=0, `pre(unit_motor)`=0, `pre(service_state)`=0, `pre(pump_off_ms)`=2000, `pre(machine_state)`=3, `pre(rinse)`=OffWait, `pre(power_seen)`=0) | `machine_state`=0, `rinse`=NoRinse | 확인 필요 |
| rinse-S1 | 이번 주기에 보일러 149.9℃, 압착 위치 스위치 1, 지금 헹굼 단계가 된 지 0초, 직전 주기에 유닛 모터 원위치 방향, 온수/스팀 상태 스팀 데우는 중, 유닛 모터가 돈 시간 9.899초, 지금 헹굼 단계가 된 지 59.9초 → 상태 동작 중, 온수/스팀 상태 식히는 중, 헹굼 단계는 끄기 전에 식히는 중 (`boiler_temp_dc`=1499, `unit_at_press`=1, `rinse_ms`=0, `pre(unit_motor)`=2, `pre(service_state)`=2, `pre(move_ms)`=9899, `pre(rinse_ms)`=59900) | `machine_state`=3, `service_state`=5, `rinse`=OffCool | 확인 필요 |
| rinse-S2 | 이번 주기에 전원 버튼 눌림, 보일러 150.0℃, 압착 위치 스위치 0, 직전 주기에 온수/스팀 상태 스팀 데우는 중, 유닛 모터가 돈 시간 0.1초, 전원 버튼 안 눌려 있었음, 유닛에 든 원두 0초, 지금 헹굼 단계가 된 지 59.9초, 켠 뒤로 커피를 뽑음 → 상태 꺼짐, 추출 밸브 닫힘, 온수/스팀 상태 없음, 커피 단계는 만들지 않음, 헹굼 단계는 관계없음, 지금 헹굼 단계가 된 지 60초, 켠 뒤로 커피를 뽑지 않음 (`btn_power`=1, `boiler_temp_dc`=1500, `unit_at_press`=0, `pre(service_state)`=2, `pre(move_ms)`=100, `pre(power_seen)`=0, `pre(bean_ms)`=0, `pre(rinse_ms)`=59900, `pre(coffee_made)`=1) | `machine_state`=0, `valve_brew`=0, `service_state`=0, `phase`=Idle, `rinse`=NoRinse, `rinse_ms`=60000, `coffee_made`=0 | 확인 필요 |
| rinse-S3 | 이번 주기에 보일러 109.9℃, 이번 주기 유량 0.0mL, 원위치 스위치 0, 압착 위치 스위치 0, 펌프 가동, 직전 주기에 온수 밸브 열림, 유닛 모터가 돈 시간 9.901초, 유량 0이 이어진 시간 4.9초 → 온수 밸브 열림, 온수/스팀 상태 식히는 중, 유량 0이 이어진 시간 5초, 헹굼 표시 꺼짐, 헹굼 단계는 끄기 전에 식히는 중 (`boiler_temp_dc`=1099, `flow_dml`=0, `unit_at_home`=0, `unit_at_press`=0, `pump_on`=1, `pre(valve_hot_water)`=1, `pre(move_ms)`=9901, `pre(dry_ms)`=4900) | `valve_hot_water`=1, `service_state`=5, `dry_ms`=5000, `rinse_active`=0, `rinse`=OffCool | 확인 필요 |
| rinse-S4 | 이번 주기에 전원 버튼 눌림, 보일러 110.0℃, 압착 위치 스위치 0, 직전 주기에 유닛 모터 정지, 온수/스팀 상태 온수 나오는 중, 전원 버튼 안 눌려 있었음, 유닛에 든 원두 0초, 지금 헹굼 단계가 된 지 59.901초, 켠 뒤로 커피를 뽑음 → 온수/스팀 상태 없음, 헹굼 단계는 관계없음, 지금 헹굼 단계가 된 지 60초 (`btn_power`=1, `boiler_temp_dc`=1100, `unit_at_press`=0, `pre(unit_motor)`=0, `pre(service_state)`=1, `pre(power_seen)`=0, `pre(bean_ms)`=0, `pre(rinse_ms)`=59901, `pre(coffee_made)`=1) | `service_state`=0, `rinse`=NoRinse, `rinse_ms`=60000 | 확인 필요 |
| rinse-S5 | 이번 주기에 전원 버튼 눌림, 보일러 110.0℃, 압착 위치 스위치 0, 물통 빠짐, 물받이 끼워짐, 찌꺼기통 끼워짐, 직전 주기에 유닛 모터 정지, 커피 단계는 추출, 전원 버튼 안 눌려 있었음, 유닛에 든 원두 0초, 켠 뒤로 커피를 뽑음 → 상태 꺼짐, 온수/스팀 상태 없음, 커피 단계는 만들지 않음, 헹굼 단계는 관계없음 (`btn_power`=1, `boiler_temp_dc`=1100, `unit_at_press`=0, `tank_present`=0, `tray_present`=1, `grounds_present`=1, `pre(unit_motor)`=0, `pre(phase)`=Brew, `pre(power_seen)`=0, `pre(bean_ms)`=0, `pre(coffee_made)`=1) | `machine_state`=0, `service_state`=0, `phase`=Idle, `rinse`=NoRinse | 확인 필요 |
| rinse-S6 | 이번 주기에 전원 버튼 안 눌림, 보일러 110.1℃, 압착 위치 스위치 0, 지금 헹굼 단계가 된 지 0초, 직전 주기에 온수/스팀 상태 식히는 중, 유닛 모터가 돈 시간 9.9초 → 온수/스팀 상태 없음, 헹굼 단계는 관계없음 (`btn_power`=0, `boiler_temp_dc`=1101, `unit_at_press`=0, `rinse_ms`=0, `pre(service_state)`=5, `pre(move_ms)`=9900) | `service_state`=0, `rinse`=NoRinse | 확인 필요 |
| rinse-S7 | 이번 주기에 보일러 95.1℃, 이번 주기 유량 1.0mL, 온수 밸브 열림, 지금 헹굼 단계가 된 지 0초, 직전 주기에 유닛 모터 원위치 방향, 온수/스팀 상태 스팀 데우는 중, 유닛 모터가 돈 시간 9.9초, 온수/스팀 상태가 된 지 299.901초, 지금 헹굼 단계가 된 지 0.1초, 헹군 물 16.0mL → 상태 동작 중, 온수/스팀 상태 식히는 중, 헹굼 단계는 끄기 전에 식히는 중 (`boiler_temp_dc`=951, `flow_dml`=10, `valve_hot_water`=1, `rinse_ms`=0, `pre(unit_motor)`=2, `pre(service_state)`=2, `pre(move_ms)`=9900, `pre(service_ms)`=299901, `pre(rinse_ms)`=100, `pre(rinse_dml)`=160) | `machine_state`=3, `service_state`=5, `rinse`=OffCool | 확인 필요 |
| rinse-S8 | 이번 주기에 전원 버튼 안 눌림, 보일러 95.1℃, 원위치 스위치 1, 압착 위치 스위치 1, 직전 주기에 헹굼 단계는 끄기 전에 식히는 중 → 온수/스팀 상태 없음, 헹굼 단계는 관계없음 (`btn_power`=0, `boiler_temp_dc`=951, `unit_at_home`=1, `unit_at_press`=1, `pre(rinse)`=OffCool) | `service_state`=0, `rinse`=NoRinse | 확인 필요 |
| rinse-S9 | 이번 주기에 보일러 95.0℃, 이번 주기 유량 0.0mL, 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 물 100mL, 찌꺼기통 빠짐, 추출 밸브 열림, 직전 주기에 유닛 모터 원위치 방향, 온수/스팀 상태 식히는 중, 음료 에스프레소, 유닛 모터가 돈 시간 9.9초, 꺼질 예정, 전원 버튼 안 눌려 있었음, 온수/스팀 상태가 된 지 299.9초, 유량 0이 이어진 시간 0.1초, 지금 헹굼 단계가 된 지 0.1초, 헹군 물 16.0mL, 켠 뒤로 커피를 뽑지 않음 → 상태 동작 중, 온수 밸브 닫힘, 온수/스팀 상태 없음, 음료 없음, 유량 0이 이어진 시간 0초, 헹굼 표시 켜짐, 헹굼 단계는 끄기 전에 헹구는 중, 헹군 물 0.0mL (`boiler_temp_dc`=950, `flow_dml`=0, `btn_hot_water`=0, `btn_steam`=0, `tank_level_ml`=100, `grounds_present`=0, `valve_brew`=1, `pre(unit_motor)`=2, `pre(service_state)`=5, `pre(drink_type)`=1, `pre(move_ms)`=9900, `pre(off_pending)`=1, `pre(power_seen)`=0, `pre(service_ms)`=299900, `pre(dry_ms)`=100, `pre(rinse_ms)`=100, `pre(rinse_dml)`=160, `pre(coffee_made)`=0) | `machine_state`=3, `valve_hot_water`=0, `service_state`=0, `drink_type`=0, `dry_ms`=0, `rinse_active`=1, `rinse`=OffRinse, `rinse_dml`=0 | 확인 필요 |
| rinse-S10 | 이번 주기에 보일러 95.1℃, 이번 주기 유량 1.0mL, 원위치 스위치 1, 압착 위치 스위치 0, 물통 끼워짐, 물받이 끼워짐, 켠 뒤로 커피를 뽑지 않음, 직전 주기에 헹굼 단계는 끄기 전에 식히는 중, 지금 헹굼 단계가 된 지 0.1초, 헹군 물 16.0mL, 켠 뒤로 커피를 뽑음 → 상태 꺼짐, 온수/스팀 상태 없음, 헹굼 단계는 관계없음 (`boiler_temp_dc`=951, `flow_dml`=10, `unit_at_home`=1, `unit_at_press`=0, `tank_present`=1, `tray_present`=1, `coffee_made`=0, `pre(rinse)`=OffCool, `pre(rinse_ms)`=100, `pre(rinse_dml)`=160, `pre(coffee_made)`=1) | `machine_state`=0, `service_state`=0, `rinse`=NoRinse | 확인 필요 |
| rinse-S11 | 이번 주기에 보일러 95.1℃, 이번 주기 유량 1.0mL, 압착 위치 스위치 0, 스팀 버튼 눌림, 물통 빠짐, 물 보충 표시 꺼짐, 직전 주기에 유닛 모터 정지, 온수/스팀 상태 식히는 중, 스팀 버튼 안 눌려 있었음, 유닛에 든 원두 0초, 식히는 물 정상, 헹굼 단계는 관계없음 → 상태 꺼짐, 온수/스팀 상태 없음, 헹굼 단계는 관계없음 (`boiler_temp_dc`=951, `flow_dml`=10, `unit_at_press`=0, `btn_steam`=1, `tank_present`=0, `need_water`=0, `pre(unit_motor)`=0, `pre(service_state)`=5, `pre(steam_seen)`=0, `pre(bean_ms)`=0, `pre(flush_dry)`=0, `pre(rinse)`=NoRinse) | `machine_state`=0, `service_state`=0, `rinse`=NoRinse | 확인 필요 |
| rinse-S12 | 이번 주기에 보일러 95.1℃, 압착 위치 스위치 0, 켠 뒤로 커피를 뽑지 않음, 직전 주기에 유닛 모터 정지, 온수/스팀 상태 스팀 데우는 중, 유닛에 든 원두 0.001초, 켠 뒤로 커피를 뽑음 → 상태 꺼짐, 온수/스팀 상태 없음, 헹굼 단계는 관계없음 (`boiler_temp_dc`=951, `unit_at_press`=0, `coffee_made`=0, `pre(unit_motor)`=0, `pre(service_state)`=2, `pre(bean_ms)`=1, `pre(coffee_made)`=1) | `machine_state`=0, `service_state`=0, `rinse`=NoRinse | 확인 필요 |
| rinse-S13 | 이번 주기에 보일러 59.9℃, 압착 위치 스위치 0, 상태 꺼짐, 직전 주기에 유닛 모터 정지, 헹굼 단계는 켤 때 헹굼 예정 → 헹굼 단계는 관계없음 (`boiler_temp_dc`=599, `unit_at_press`=0, `machine_state`=0, `pre(unit_motor)`=0, `pre(rinse)`=Due) | `rinse`=NoRinse | 확인 필요 |
| rinse-S14 | 이번 주기에 보일러 88.0℃, 원위치 스위치 1, 압착 위치 스위치 0, 물통 끼워짐, 물 100mL, 물받이 끼워짐, 물받이 가득 차지 않음, 추출 밸브 닫힘, 직전 주기에 헹굼 단계는 켤 때 헹굼을 기다림 → 상태 꺼짐, 온수/스팀 상태 없음, 헹굼 단계는 관계없음 (`boiler_temp_dc`=880, `unit_at_home`=1, `unit_at_press`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `valve_brew`=0, `pre(rinse)`=StartWait) | `machine_state`=0, `service_state`=0, `rinse`=NoRinse | 확인 필요 |
| rinse-S15 | 이번 주기에 전원 버튼 눌림, 보일러 109.9℃, 추출 밸브 열림, 직전 주기에 헹굼 단계는 켤 때 헹굼 예정 → 상태 동작 중, 온수/스팀 상태 없음, 헹굼 단계는 켤 때 헹구는 중 (`btn_power`=1, `boiler_temp_dc`=1099, `valve_brew`=1, `pre(rinse)`=Due) | `machine_state`=3, `service_state`=0, `rinse`=StartRinse | 확인 필요 |
| rinse-S16 | 이번 주기에 전원 버튼 안 눌림, 보일러 110.0℃, 원위치 스위치 1, 압착 위치 스위치 0, 물통 끼워짐, 물 100mL, 물받이 끼워짐, 물받이 가득 차지 않음, 직전 주기에 헹굼 단계는 켤 때 헹굼을 기다림 → 상태 꺼짐, 온수/스팀 상태 없음, 헹굼 단계는 관계없음 (`btn_power`=0, `boiler_temp_dc`=1100, `unit_at_home`=1, `unit_at_press`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `pre(rinse)`=StartWait) | `machine_state`=0, `service_state`=0, `rinse`=NoRinse | 확인 필요 |
| rinse-S17 | 이번 주기에 전원 버튼 안 눌림, 보일러 109.9℃, 압착 위치 스위치 0, 물통 끼워짐, 물 100mL, 물받이 끼워짐, 물받이 가득 차지 않음, 추출 밸브 닫힘, 직전 주기에 유닛 모터 원위치 방향, 유닛 모터가 돈 시간 9.899초, 전원 버튼 안 눌려 있었음, 헹굼 단계는 켤 때 헹굼을 기다림 → 상태 예열 중, 온수/스팀 상태 없음, 헹굼 단계는 켤 때 헹굼을 기다림 (`btn_power`=0, `boiler_temp_dc`=1099, `unit_at_press`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `valve_brew`=0, `pre(unit_motor)`=2, `pre(move_ms)`=9899, `pre(power_seen)`=0, `pre(rinse)`=StartWait) | `machine_state`=1, `service_state`=0, `rinse`=StartWait | 확인 필요 |
| rinse-S18 | 이번 주기에 전원 버튼 안 눌림, 보일러 109.9℃, 원위치 스위치 1, 물통 끼워짐, 물 100mL, 물받이 끼워짐, 물받이 가득 차지 않음, 추출 밸브 닫힘, 직전 주기에 헹굼 단계는 켤 때 헹굼을 기다림 → 상태 꺼짐, 온수/스팀 상태 없음, 헹굼 단계는 관계없음 (`btn_power`=0, `boiler_temp_dc`=1099, `unit_at_home`=1, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `valve_brew`=0, `pre(rinse)`=StartWait) | `machine_state`=0, `service_state`=0, `rinse`=NoRinse | 확인 필요 |
| rinse-S19 | 이번 주기에 보일러 93.0℃, 추출 밸브 열림, 직전 주기에 헹굼 단계는 켤 때 헹굼 예정 → 상태 동작 중, 온수/스팀 상태 없음, 헹굼 단계는 켤 때 헹구는 중 (`boiler_temp_dc`=930, `valve_brew`=1, `pre(rinse)`=Due) | `machine_state`=3, `service_state`=0, `rinse`=StartRinse | 확인 필요 |
| rinse-S20 | 이번 주기에 보일러 92.9℃, 원위치 스위치 1, 물통 끼워짐, 물 100mL, 물받이 끼워짐, 물받이 가득 차지 않음, 물 보충 표시를 더 켜 둘 시간 0.001초, 직전 주기에 유닛에 든 원두 0초, 헹굼 단계는 켤 때 헹굼 예정 → 상태 예열 중, 온수/스팀 상태 없음, 헹굼 단계는 켤 때 헹굼 예정 (`boiler_temp_dc`=929, `unit_at_home`=1, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `notice_ms`=1, `pre(bean_ms)`=0, `pre(rinse)`=Due) | `machine_state`=1, `service_state`=0, `rinse`=Due | 확인 필요 |
| rinse-S21 | 이번 주기에 전원 버튼 눌림, 보일러 88.0℃, 물 100mL, 물받이 끼워짐, 물받이 가득 차지 않음, 추출 밸브 닫힘, 물 보충 표시를 더 켜 둘 시간 0.001초, 직전 주기에 유닛 모터 원위치 방향, 유닛 모터가 돈 시간 9.901초, 온수/스팀 상태가 된 지 299.9초, 헹굼 단계는 켤 때 헹굼을 기다림 → 상태 예열 중, 온수/스팀 상태 없음, 헹굼 단계는 켤 때 헹굼을 기다림 (`btn_power`=1, `boiler_temp_dc`=880, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `valve_brew`=0, `notice_ms`=1, `pre(unit_motor)`=2, `pre(move_ms)`=9901, `pre(service_ms)`=299900, `pre(rinse)`=StartWait) | `machine_state`=1, `service_state`=0, `rinse`=StartWait | 확인 필요 |
| rinse-S22 | 이번 주기에 보일러 93.0℃, 원위치 스위치 1, 물통 끼워짐, 물 100mL, 물받이 가득 차지 않음, 추출 밸브 닫힘, 물 보충 표시를 더 켜 둘 시간 0.001초, 직전 주기에 헹굼 단계는 켤 때 헹굼을 기다림 → 상태 예열 중, 온수/스팀 상태 없음, 헹굼 단계는 켤 때 헹굼을 기다림 (`boiler_temp_dc`=930, `unit_at_home`=1, `tank_present`=1, `tank_level_ml`=100, `tray_full`=0, `valve_brew`=0, `notice_ms`=1, `pre(rinse)`=StartWait) | `machine_state`=1, `service_state`=0, `rinse`=StartWait | 확인 필요 |
| rinse-S23 | 이번 주기에 보일러 93.0℃, 원위치 스위치 1, 물통 끼워짐, 물 100mL, 물받이 끼워짐, 추출 밸브 닫힘, 물 보충 표시를 더 켜 둘 시간 0.001초, 직전 주기에 헹굼 단계는 켤 때 헹굼을 기다림 → 상태 예열 중, 온수/스팀 상태 없음, 헹굼 단계는 켤 때 헹굼을 기다림 (`boiler_temp_dc`=930, `unit_at_home`=1, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `valve_brew`=0, `notice_ms`=1, `pre(rinse)`=StartWait) | `machine_state`=1, `service_state`=0, `rinse`=StartWait | 확인 필요 |
| rinse-S24 | 이번 주기에 보일러 93.0℃, 압착 위치 스위치 0, 물통 빠짐, 물 보충 표시 꺼짐, 직전 주기에 유닛 모터 정지, 헹굼 단계는 켤 때 헹굼을 기다림 → 상태 꺼짐, 헹굼 단계는 관계없음 (`boiler_temp_dc`=930, `unit_at_press`=0, `tank_present`=0, `need_water`=0, `pre(unit_motor)`=0, `pre(rinse)`=StartWait) | `machine_state`=0, `rinse`=NoRinse | 확인 필요 |
| rinse-S25 | 이번 주기에 전원 버튼 안 눌림, 보일러 110.0℃, 압착 위치 스위치 0, 물통 빠짐, 직전 주기에 유닛 모터 정지, 헹굼 단계는 켤 때 헹굼을 기다림 → 상태 꺼짐, 헹굼 단계는 관계없음 (`btn_power`=0, `boiler_temp_dc`=1100, `unit_at_press`=0, `tank_present`=0, `pre(unit_motor)`=0, `pre(rinse)`=StartWait) | `machine_state`=0, `rinse`=NoRinse | 확인 필요 |
| rinse-S26 | 이번 주기에 전원 버튼 안 눌림, 보일러 109.9℃, 압착 위치 스위치 0, 물통 빠짐, 물 보충 표시 꺼짐, 직전 주기에 유닛 모터가 돈 시간 9.9초, 헹굼 단계는 켤 때 헹굼을 기다림 → 상태 꺼짐, 헹굼 단계는 관계없음 (`btn_power`=0, `boiler_temp_dc`=1099, `unit_at_press`=0, `tank_present`=0, `need_water`=0, `pre(move_ms)`=9900, `pre(rinse)`=StartWait) | `machine_state`=0, `rinse`=NoRinse | 확인 필요 |
| rinse-S27 | 이번 주기에 보일러 109.9℃, 원위치 스위치 0, 물 보충 표시 켜짐, 직전 주기에 유닛 모터가 돈 시간 9.901초, 헹굼 단계는 켤 때 헹굼을 기다림 → 상태 예열 중, 헹굼 단계는 켤 때 헹굼을 기다림 (`boiler_temp_dc`=1099, `unit_at_home`=0, `need_water`=1, `pre(move_ms)`=9901, `pre(rinse)`=StartWait) | `machine_state`=1, `rinse`=StartWait | 확인 필요 |
| rinse-S28 | 이번 주기에 전원 버튼 안 눌림, 보일러 109.9℃, 원위치 스위치 1, 압착 위치 스위치 1, 물통 빠짐, 직전 주기에 헹굼 단계는 켤 때 헹굼을 기다림 → 상태 꺼짐, 헹굼 단계는 관계없음 (`btn_power`=0, `boiler_temp_dc`=1099, `unit_at_home`=1, `unit_at_press`=1, `tank_present`=0, `pre(rinse)`=StartWait) | `machine_state`=0, `rinse`=NoRinse | 확인 필요 |
| rinse-S29 | 이번 주기에 보일러 109.9℃, 물통 빠짐, 물 보충 표시를 더 켜 둘 시간 0.001초, 직전 주기에 유닛에 든 원두 0.001초, 헹굼 단계는 켤 때 헹굼 예정 → 상태 준비, 헹굼 단계는 관계없음 (`boiler_temp_dc`=1099, `tank_present`=0, `notice_ms`=1, `pre(bean_ms)`=1, `pre(rinse)`=Due) | `machine_state`=2, `rinse`=NoRinse | 확인 필요 |
| rinse-S30 | 이번 주기에 보일러 87.9℃, 물통 빠짐, 물 보충 표시를 더 켜 둘 시간 0.001초, 직전 주기에 헹굼 단계는 켤 때 헹굼을 기다림 → 상태 예열 중, 헹굼 단계는 켤 때 헹굼 예정 (`boiler_temp_dc`=879, `tank_present`=0, `notice_ms`=1, `pre(rinse)`=StartWait) | `machine_state`=1, `rinse`=Due | 확인 필요 |
| rinse-S31 | 이번 주기에 보일러 109.9℃, 이번 주기 유량 1.0mL, 원위치 스위치 1, 물통 끼워짐, 물받이 끼워짐, 켠 뒤로 준비가 된 적 있음, 직전 주기에 유닛 모터가 돈 시간 9.901초, 전원 버튼 안 눌려 있었음, 헹굼 표시 켜짐, 지금 헹굼 단계가 된 지 0.1초, 헹군 물 29.0mL → 상태 준비, 온수/스팀 상태 없음, 헹굼 표시 꺼짐, 헹굼 단계는 관계없음, 헹군 물 0.0mL (`boiler_temp_dc`=1099, `flow_dml`=10, `unit_at_home`=1, `tank_present`=1, `tray_present`=1, `ready_seen`=1, `pre(move_ms)`=9901, `pre(power_seen)`=0, `pre(rinse_active)`=1, `pre(rinse_ms)`=100, `pre(rinse_dml)`=290) | `machine_state`=2, `service_state`=0, `rinse_active`=0, `rinse`=NoRinse, `rinse_dml`=0 | 확인 필요 |
| rinse-S32 | 이번 주기에 전원 버튼 눌림, 보일러 88.0℃, 이번 주기 유량 0.0mL, 원위치 스위치 1, 물받이 끼워짐, 히터 켜짐, 추출 밸브 닫힘, 직전 주기에 온수/스팀 상태가 된 지 299.901초, 유량 0이 이어진 시간 0.1초, 헹굼 표시 켜짐, 지금 헹굼 단계가 된 지 0.1초 → 상태 준비, 온수 밸브 닫힘, 온수/스팀 상태 없음, 유량 0이 이어진 시간 0초, 헹굼 표시 꺼짐, 헹굼 단계는 관계없음 (`btn_power`=1, `boiler_temp_dc`=880, `flow_dml`=0, `unit_at_home`=1, `tray_present`=1, `heater_on`=1, `valve_brew`=0, `pre(service_ms)`=299901, `pre(dry_ms)`=100, `pre(rinse_active)`=1, `pre(rinse_ms)`=100) | `machine_state`=2, `valve_hot_water`=0, `service_state`=0, `dry_ms`=0, `rinse_active`=0, `rinse`=NoRinse | 확인 필요 |
| rinse-S33 | 이번 주기에 보일러 88.0℃, 이번 주기 유량 1.0mL, 원위치 스위치 1, 히터 켜짐, 물 보충 표시 꺼짐, 지금 헹굼 단계가 된 지 0초, 직전 주기에 추출 밸브 열림, 지금 헹굼 단계가 된 지 0.1초, 헹군 물 16.0mL → 상태 준비, 온수/스팀 상태 없음, 헹굼 단계는 관계없음 (`boiler_temp_dc`=880, `flow_dml`=10, `unit_at_home`=1, `heater_on`=1, `need_water`=0, `rinse_ms`=0, `pre(valve_brew)`=1, `pre(rinse_ms)`=100, `pre(rinse_dml)`=160) | `machine_state`=2, `service_state`=0, `rinse`=NoRinse | 확인 필요 |
| rinse-S34 | 이번 주기에 보일러 88.0℃, 이번 주기 유량 1.0mL, 압착 위치 스위치 1, 물통 끼워짐, 물받이 끼워짐, 히터 켜짐, 직전 주기에 유닛 모터가 돈 시간 9.901초, 헹굼 표시 켜짐, 지금 헹굼 단계가 된 지 0.1초, 헹군 물 16.0mL → 상태 준비, 온수/스팀 상태 없음, 헹굼 단계는 관계없음 (`boiler_temp_dc`=880, `flow_dml`=10, `unit_at_press`=1, `tank_present`=1, `tray_present`=1, `heater_on`=1, `pre(move_ms)`=9901, `pre(rinse_active)`=1, `pre(rinse_ms)`=100, `pre(rinse_dml)`=160) | `machine_state`=2, `service_state`=0, `rinse`=NoRinse | 확인 필요 |
| rinse-S35 | 이번 주기에 보일러 88.0℃, 이번 주기 유량 0.0mL, 원위치 스위치 1, 물통 끼워짐, 물받이 끼워짐, 물 보충 표시를 더 켜 둘 시간 0.001초, 직전 주기에 유량 0이 이어진 시간 4.9초, 헹굼 표시 켜짐, 지금 헹굼 단계가 된 지 0.1초 → 상태 준비, 온수/스팀 상태 없음, 헹굼 단계는 관계없음 (`boiler_temp_dc`=880, `flow_dml`=0, `unit_at_home`=1, `tank_present`=1, `tray_present`=1, `notice_ms`=1, `pre(dry_ms)`=4900, `pre(rinse_active)`=1, `pre(rinse_ms)`=100) | `machine_state`=2, `service_state`=0, `rinse`=NoRinse | 확인 필요 |
| rinse-S36 | 이번 주기에 전원 버튼 눌림, 보일러 88.0℃, 이번 주기 유량 0.0mL, 추출 밸브 열림, 직전 주기에 온수/스팀 상태가 된 지 299.9초, 유량 0이 이어진 시간 4.899초, 헹굼 단계는 켤 때 헹구는 중 → 상태 동작 중, 온수 밸브 닫힘, 온수/스팀 상태 없음, 유량 0이 이어진 시간 4.999초, 헹굼 표시 켜짐, 헹굼 단계는 켤 때 헹구는 중 (`btn_power`=1, `boiler_temp_dc`=880, `flow_dml`=0, `valve_brew`=1, `pre(service_ms)`=299900, `pre(dry_ms)`=4899, `pre(rinse)`=StartRinse) | `machine_state`=3, `valve_hot_water`=0, `service_state`=0, `dry_ms`=4999, `rinse_active`=1, `rinse`=StartRinse | 확인 필요 |
| rinse-S37 | 이번 주기에 보일러 88.0℃, 이번 주기 유량 1.0mL, 원위치 스위치 1, 물통 끼워짐, 물받이 끼워짐, 히터 켜짐, 직전 주기에 헹굼 표시 켜짐, 지금 헹굼 단계가 된 지 59.9초, 헹군 물 16.0mL → 상태 준비, 온수/스팀 상태 없음, 헹굼 단계는 관계없음 (`boiler_temp_dc`=880, `flow_dml`=10, `unit_at_home`=1, `tank_present`=1, `tray_present`=1, `heater_on`=1, `pre(rinse_active)`=1, `pre(rinse_ms)`=59900, `pre(rinse_dml)`=160) | `machine_state`=2, `service_state`=0, `rinse`=NoRinse | 확인 필요 |
| rinse-S38 | 이번 주기에 전원 버튼 눌림, 보일러 88.0℃, 압착 위치 스위치 0, 물통 빠짐, 직전 주기에 전원 버튼 안 눌려 있었음, 헹굼 단계는 켤 때 헹구는 중 → 상태 꺼짐 (`btn_power`=1, `boiler_temp_dc`=880, `unit_at_press`=0, `tank_present`=0, `pre(power_seen)`=0, `pre(rinse)`=StartRinse) | `machine_state`=0 | 확인 필요 |
| rinse-S39 | 이번 주기에 전원 버튼 안 눌림, 보일러 110.0℃, 압착 위치 스위치 0, 물통 빠짐, 직전 주기에 헹굼 단계는 켤 때 헹구는 중 → 상태 꺼짐 (`btn_power`=0, `boiler_temp_dc`=1100, `unit_at_press`=0, `tank_present`=0, `pre(rinse)`=StartRinse) | `machine_state`=0 | 확인 필요 |
| rinse-S40 | 이번 주기에 전원 버튼 안 눌림, 보일러 109.9℃, 원위치 스위치 1, 압착 위치 스위치 1, 물통 빠짐, 직전 주기에 헹굼 단계는 켤 때 헹구는 중 → 상태 꺼짐 (`btn_power`=0, `boiler_temp_dc`=1099, `unit_at_home`=1, `unit_at_press`=1, `tank_present`=0, `pre(rinse)`=StartRinse) | `machine_state`=0 | 확인 필요 |
| rinse-S41 | 이번 주기에 보일러 87.9℃, 이번 주기 유량 1.0mL, 원위치 스위치 1, 물통 끼워짐, 물받이 끼워짐, 물 보충 표시를 더 켜 둘 시간 0.001초, 직전 주기에 유닛 모터가 돈 시간 9.901초, 전원 버튼 안 눌려 있었음, 온수/스팀 상태가 된 지 299.901초, 헹굼 단계는 켤 때 헹구는 중, 지금 헹굼 단계가 된 지 0.1초, 헹군 물 29.0mL → 상태 예열 중 (`boiler_temp_dc`=879, `flow_dml`=10, `unit_at_home`=1, `tank_present`=1, `tray_present`=1, `notice_ms`=1, `pre(move_ms)`=9901, `pre(power_seen)`=0, `pre(service_ms)`=299901, `pre(rinse)`=StartRinse, `pre(rinse_ms)`=100, `pre(rinse_dml)`=290) | `machine_state`=1 | 확인 필요 |
| rinse-S42 | 이번 주기에 보일러 0.1℃, 이번 주기 유량 0.1mL, 지금 헹굼 단계가 된 지 59.999초, 헹군 물 29.9mL, 직전 주기에 유량 0이 이어진 시간 4.901초, 헹굼 단계는 켤 때 헹구는 중 → 상태 동작 중, 온수/스팀 상태 없음, 헹굼 단계는 켤 때 헹구는 중 (`boiler_temp_dc`=1, `flow_dml`=1, `rinse_ms`=59999, `rinse_dml`=299, `pre(dry_ms)`=4901, `pre(rinse)`=StartRinse) | `machine_state`=3, `service_state`=0, `rinse`=StartRinse | 확인 필요 |
| rinse-S43 | 이번 주기에 전원 버튼 눌림, 보일러 0.1℃, 이번 주기 유량 1.0mL, 원위치 스위치 1, 물통 빠짐, 물받이 끼워짐, 히터 켜짐, 직전 주기에 헹굼 단계는 켤 때 헹구는 중, 지금 헹굼 단계가 된 지 0.1초, 헹군 물 16.0mL → 상태 예열 중 (`btn_power`=1, `boiler_temp_dc`=1, `flow_dml`=10, `unit_at_home`=1, `tank_present`=0, `tray_present`=1, `heater_on`=1, `pre(rinse)`=StartRinse, `pre(rinse_ms)`=100, `pre(rinse_dml)`=160) | `machine_state`=1 | 확인 필요 |
| rinse-S44 | 이번 주기에 보일러 0.2℃, 이번 주기 유량 1.0mL, 원위치 스위치 1, 물통 끼워짐, 물받이 빠짐, 히터 켜짐, 직전 주기에 헹굼 단계는 켤 때 헹구는 중, 지금 헹굼 단계가 된 지 0.1초, 헹군 물 16.0mL → 상태 예열 중 (`boiler_temp_dc`=2, `flow_dml`=10, `unit_at_home`=1, `tank_present`=1, `tray_present`=0, `heater_on`=1, `pre(rinse)`=StartRinse, `pre(rinse_ms)`=100, `pre(rinse_dml)`=160) | `machine_state`=1 | 확인 필요 |
| rinse-S45 | 이번 주기에 이번 주기 유량 1.0mL, 압착 위치 스위치 1, 물통 끼워짐, 물받이 끼워짐, 물 보충 표시를 더 켜 둘 시간 0.001초, 켠 뒤로 준비가 된 적 없음, 직전 주기에 유닛 모터가 돈 시간 9.901초, 헹굼 단계는 켤 때 헹구는 중, 지금 헹굼 단계가 된 지 0.1초, 헹군 물 16.0mL → 상태 예열 중 (`flow_dml`=10, `unit_at_press`=1, `tank_present`=1, `tray_present`=1, `notice_ms`=1, `ready_seen`=0, `pre(move_ms)`=9901, `pre(rinse)`=StartRinse, `pre(rinse_ms)`=100, `pre(rinse_dml)`=160) | `machine_state`=1 | 확인 필요 |
| rinse-S46 | 이번 주기에 보일러 87.9℃, 이번 주기 유량 0.0mL, 원위치 스위치 1, 물통 끼워짐, 물받이 끼워짐, 물 보충 표시를 더 켜 둘 시간 0.001초, 직전 주기에 유량 0이 이어진 시간 4.9초, 헹굼 단계는 켤 때 헹구는 중, 지금 헹굼 단계가 된 지 0.1초 → 상태 예열 중 (`boiler_temp_dc`=879, `flow_dml`=0, `unit_at_home`=1, `tank_present`=1, `tray_present`=1, `notice_ms`=1, `pre(dry_ms)`=4900, `pre(rinse)`=StartRinse, `pre(rinse_ms)`=100) | `machine_state`=1 | 확인 필요 |
| rinse-S47 | 이번 주기에 보일러 87.9℃, 이번 주기 유량 0.0mL, 헹굼 단계는 켤 때 헹구는 중, 직전 주기에 유량 0이 이어진 시간 4.899초 → 상태 동작 중 (`boiler_temp_dc`=879, `flow_dml`=0, `rinse`=StartRinse, `pre(dry_ms)`=4899) | `machine_state`=3 | 확인 필요 |
| rinse-S48 | 이번 주기에 보일러 87.9℃, 이번 주기 유량 1.0mL, 원위치 스위치 1, 물통 끼워짐, 물받이 끼워짐, 물 보충 표시를 더 켜 둘 시간 0.001초, 직전 주기에 헹굼 단계는 켤 때 헹구는 중, 지금 헹굼 단계가 된 지 59.9초, 헹군 물 16.0mL → 상태 예열 중 (`boiler_temp_dc`=879, `flow_dml`=10, `unit_at_home`=1, `tank_present`=1, `tray_present`=1, `notice_ms`=1, `pre(rinse)`=StartRinse, `pre(rinse_ms)`=59900, `pre(rinse_dml)`=160) | `machine_state`=1 | 확인 필요 |
| rinse-S49 | 이번 주기에 보일러 87.9℃, 압착 위치 스위치 0, 물통 빠짐, 히터 꺼짐, 직전 주기에 헹굼 단계는 켤 때 헹구는 중 → 상태 꺼짐 (`boiler_temp_dc`=879, `unit_at_press`=0, `tank_present`=0, `heater_on`=0, `pre(rinse)`=StartRinse) | `machine_state`=0 | 확인 필요 |
| rinse-S50 | 이번 주기에 전원 버튼 안 눌림, 보일러 0.0℃, 압착 위치 스위치 0, 물통 빠짐, 직전 주기에 헹굼 단계는 켤 때 헹구는 중 → 상태 꺼짐 (`btn_power`=0, `boiler_temp_dc`=0, `unit_at_press`=0, `tank_present`=0, `pre(rinse)`=StartRinse) | `machine_state`=0 | 확인 필요 |
| rinse-S51 | 이번 주기에 전원 버튼 안 눌림, 보일러 0.1℃, 원위치 스위치 1, 압착 위치 스위치 1, 물통 빠짐, 직전 주기에 헹굼 단계는 켤 때 헹구는 중 → 상태 꺼짐 (`btn_power`=0, `boiler_temp_dc`=1, `unit_at_home`=1, `unit_at_press`=1, `tank_present`=0, `pre(rinse)`=StartRinse) | `machine_state`=0 | 확인 필요 |
| rinse-S52 | 이번 주기에 전원 버튼 안 눌림, 보일러 0.0℃, 원위치 스위치 1, 압착 위치 스위치 0, 물통 끼워짐, 물 100mL, 물받이 끼워짐, 물받이 가득 차지 않음, 직전 주기에 헹굼 단계는 끄기 전에 식히는 중 → 상태 꺼짐, 온수/스팀 상태 없음, 헹굼 단계는 관계없음 (`btn_power`=0, `boiler_temp_dc`=0, `unit_at_home`=1, `unit_at_press`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `pre(rinse)`=OffCool) | `machine_state`=0, `service_state`=0, `rinse`=NoRinse | 확인 필요 |
| rinse-S53 | 이번 주기에 보일러 110.0℃, 원위치 스위치 1, 압착 위치 스위치 0, 물통 끼워짐, 물 100mL, 물받이 끼워짐, 물받이 가득 차지 않음, 직전 주기에 상태 예열 중, 유닛에 든 원두 0초, 켠 뒤로 커피를 뽑음, 쓰지 않은 시간 1799.9초 → 상태 꺼짐, 온수/스팀 상태 없음, 헹굼 단계는 관계없음 (`boiler_temp_dc`=1100, `unit_at_home`=1, `unit_at_press`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `pre(machine_state)`=1, `pre(bean_ms)`=0, `pre(coffee_made)`=1, `pre(idle_ms)`=1799900) | `machine_state`=0, `service_state`=0, `rinse`=NoRinse | 확인 필요 |
| rinse-S54 | 이번 주기에 보일러 92.9℃, 원위치 스위치 1, 물통 끼워짐, 물 100mL, 물받이 끼워짐, 물받이 가득 차지 않음, 물 보충 표시를 더 켜 둘 시간 0.001초, 직전 주기에 상태 꺼짐, 유닛에 든 원두 0초, 켠 뒤로 커피를 뽑음 → 상태 예열 중, 추출 밸브 닫힘, 온수/스팀 상태 없음, 커피 단계는 만들지 않음, 헹굼 단계는 관계없음, 켠 뒤로 커피를 뽑지 않음, 쓰지 않은 시간 0초 (`boiler_temp_dc`=929, `unit_at_home`=1, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `notice_ms`=1, `pre(machine_state)`=0, `pre(bean_ms)`=0, `pre(coffee_made)`=1) | `machine_state`=1, `valve_brew`=0, `service_state`=0, `phase`=Idle, `rinse`=NoRinse, `coffee_made`=0, `idle_ms`=0 | 확인 필요 |
| rinse-S55 | 이번 주기에 전원 버튼 안 눌림, 보일러 87.9℃, 원위치 스위치 1, 물통 끼워짐, 물 100mL, 물받이 끼워짐, 물받이 가득 차지 않음, 추출 밸브 닫힘, 직전 주기에 헹굼 단계는 끄기 전에 식히는 중 → 상태 꺼짐, 온수/스팀 상태 없음, 헹굼 단계는 관계없음 (`btn_power`=0, `boiler_temp_dc`=879, `unit_at_home`=1, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `valve_brew`=0, `pre(rinse)`=OffCool) | `machine_state`=0, `service_state`=0, `rinse`=NoRinse | 확인 필요 |
| rinse-S56 | 이번 주기에 전원 버튼 눌림, 보일러 95.0℃, 원위치 스위치 1, 압착 위치 스위치 0, 물통 끼워짐, 물 100mL, 물받이 끼워짐, 물받이 가득 차지 않음, 직전 주기에 온수/스팀 상태 스팀 데우는 중, 전원 버튼 안 눌려 있었음, 유닛에 든 원두 0초, 온수/스팀 상태가 된 지 299.9초, 켠 뒤로 커피를 뽑음 → 상태 꺼짐, 온수/스팀 상태 없음, 헹굼 단계는 관계없음 (`btn_power`=1, `boiler_temp_dc`=950, `unit_at_home`=1, `unit_at_press`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `pre(service_state)`=2, `pre(power_seen)`=0, `pre(bean_ms)`=0, `pre(service_ms)`=299900, `pre(coffee_made)`=1) | `machine_state`=0, `service_state`=0, `rinse`=NoRinse | 확인 필요 |
| rinse-S57 | 이번 주기에 보일러 87.9℃, 스팀 버튼 눌림, 추출 밸브 열림, 직전 주기에 온수/스팀 상태 스팀 데우는 중, 스팀 버튼 안 눌려 있었음, 온수/스팀 상태가 된 지 299.899초 → 상태 동작 중, 온수/스팀 상태 없음, 헹굼 단계는 끄기 전에 헹구는 중 (`boiler_temp_dc`=879, `btn_steam`=1, `valve_brew`=1, `pre(service_state)`=2, `pre(steam_seen)`=0, `pre(service_ms)`=299899) | `machine_state`=3, `service_state`=0, `rinse`=OffRinse | 확인 필요 |
| rinse-S58 | 이번 주기에 이번 주기 유량 0.1mL, 원위치 스위치 1, 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 물 100mL, 물받이 끼워짐, 물받이 가득 차지 않음, 찌꺼기통 빠짐, 아메리카노 온수 내보내는 중, 직전 주기에 꺼질 예정, 1잔, 유닛에 든 원두 0초, 아메리카노 온수 내보내는 중, 아메리카노 온수를 내보낸 시간 119.9초, 유량 0이 이어진 시간 4.901초, 켠 뒤로 커피를 뽑음, 쓰지 않은 시간 1799.9초 → 상태 동작 중, 온수/스팀 상태 없음, 헹굼 단계는 관계없음 (`flow_dml`=1, `unit_at_home`=1, `btn_hot_water`=0, `btn_steam`=0, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `grounds_present`=0, `pour`=Pour, `pre(off_pending)`=1, `pre(two_cup)`=0, `pre(bean_ms)`=0, `pre(pour)`=Pour, `pre(pour_ms)`=119900, `pre(dry_ms)`=4901, `pre(coffee_made)`=1, `pre(idle_ms)`=1799900) | `machine_state`=3, `service_state`=0, `rinse`=NoRinse | 확인 필요 |
| rinse-S59 | 이번 주기에 전원 버튼 안 눌림, 물 161mL, 찌꺼기통 끼워짐, 1잔 스위치, 추출 밸브 열림, 직전 주기에 상태 준비, 에스프레소 버튼 안 눌려 있었음, 온수 버튼 안 눌려 있었음, 스팀 버튼 안 눌려 있었음, 아메리카노 버튼 안 눌려 있었음, 쌓인 잔 5잔 → 상태 동작 중, 온수/스팀 상태 없음, 헹굼 단계는 끄기 전에 헹구는 중 (`btn_power`=0, `tank_level_ml`=161, `grounds_present`=1, `two_cup_sw`=0, `valve_brew`=1, `pre(machine_state)`=2, `pre(espresso_seen)`=0, `pre(hot_water_seen)`=0, `pre(steam_seen)`=0, `pre(americano_seen)`=0, `pre(grounds_count)`=5) | `machine_state`=3, `service_state`=0, `rinse`=OffRinse | 확인 필요 |
| rinse-S60 | 이번 주기에 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 물 100mL, 이번 음료에 쓸 원두 9초, 쌓인 잔 9잔, 직전 주기에 상태 준비, 유닛에 든 원두 0초, 켠 뒤로 커피를 뽑음, 쓰지 않은 시간 1799.9초 → 상태 동작 중, 온수/스팀 상태 없음, 헹굼 단계는 관계없음 (`btn_hot_water`=0, `btn_steam`=0, `tank_level_ml`=100, `grind_ms`=9000, `grounds_count`=9, `pre(machine_state)`=2, `pre(bean_ms)`=0, `pre(coffee_made)`=1, `pre(idle_ms)`=1799900) | `machine_state`=3, `service_state`=0, `rinse`=NoRinse | 확인 필요 |
| rinse-S61 | 이번 주기에 전원 버튼 안 눌림, 에스프레소 버튼 눌림, 온수 버튼 눌림, 스팀 버튼 눌림, 물 161mL, 찌꺼기통 끼워짐, 아메리카노 버튼 눌림, 1잔 스위치, 추출 밸브 열림, 직전 주기에 상태 준비, 쌓인 잔 5잔 → 상태 동작 중, 온수/스팀 상태 없음, 헹굼 단계는 끄기 전에 헹구는 중 (`btn_power`=0, `btn_espresso`=1, `btn_hot_water`=1, `btn_steam`=1, `tank_level_ml`=161, `grounds_present`=1, `btn_americano`=1, `two_cup_sw`=0, `valve_brew`=1, `pre(machine_state)`=2, `pre(grounds_count)`=5) | `machine_state`=3, `service_state`=0, `rinse`=OffRinse | 확인 필요 |
| rinse-S62 | 이번 주기에 전원 버튼 안 눌림, 보일러 95.0℃, 원위치 스위치 1, 압착 위치 스위치 0, 물통 끼워짐, 물 100mL, 물받이 끼워짐, 추출 밸브 닫힘, 물받이 표시 꺼짐, 직전 주기에 헹굼 단계는 끄기 전에 기다리는 중 → 상태 꺼짐, 온수/스팀 상태 없음, 헹굼 단계는 관계없음 (`btn_power`=0, `boiler_temp_dc`=950, `unit_at_home`=1, `unit_at_press`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `valve_brew`=0, `need_tray`=0, `pre(rinse)`=OffWait) | `machine_state`=0, `service_state`=0, `rinse`=NoRinse | 확인 필요 |
| rinse-S63 | 이번 주기에 전원 버튼 안 눌림, 에스프레소 버튼 눌림, 물 100mL, 아메리카노 버튼 눌림, 추출 밸브 열림, 직전 주기에 상태 준비, 에스프레소 버튼 안 눌려 있었음, 온수 버튼 안 눌려 있었음, 스팀 버튼 안 눌려 있었음, 아메리카노 버튼 안 눌려 있었음, 물 보충 표시를 더 켜 둘 시간 0.2초, 쌓인 잔 5잔, 쓰지 않은 시간 1799.9초 → 상태 동작 중, 온수/스팀 상태 없음, 물 보충 표시를 더 켜 둘 시간 0.1초, 헹굼 단계는 끄기 전에 헹구는 중 (`btn_power`=0, `btn_espresso`=1, `tank_level_ml`=100, `btn_americano`=1, `valve_brew`=1, `pre(machine_state)`=2, `pre(espresso_seen)`=0, `pre(hot_water_seen)`=0, `pre(steam_seen)`=0, `pre(americano_seen)`=0, `pre(notice_ms)`=200, `pre(grounds_count)`=5, `pre(idle_ms)`=1799900) | `machine_state`=3, `service_state`=0, `notice_ms`=100, `rinse`=OffRinse | 확인 필요 |
| rinse-S64 | 이번 주기에 전원 버튼 안 눌림, 에스프레소 버튼 눌림, 온수 버튼 눌림, 스팀 버튼 눌림, 물 100mL, 찌꺼기통 끼워짐, 아메리카노 버튼 눌림, 추출 밸브 열림, 직전 주기에 상태 준비, 에스프레소 버튼 안 눌려 있었음, 아메리카노 버튼 안 눌려 있었음, 물 보충 표시를 더 켜 둘 시간 0.2초, 찌꺼기통이 빠진 시간 4.999초 → 상태 동작 중, 온수/스팀 상태 없음, 물 보충 표시를 더 켜 둘 시간 0.1초, 헹굼 단계는 끄기 전에 헹구는 중 (`btn_power`=0, `btn_espresso`=1, `btn_hot_water`=1, `btn_steam`=1, `tank_level_ml`=100, `grounds_present`=1, `btn_americano`=1, `valve_brew`=1, `pre(machine_state)`=2, `pre(espresso_seen)`=0, `pre(americano_seen)`=0, `pre(notice_ms)`=200, `pre(grounds_out_ms)`=4999) | `machine_state`=3, `service_state`=0, `notice_ms`=100, `rinse`=OffRinse | 확인 필요 |
| rinse-S65 | 이번 주기에 원위치 스위치 1, 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 물 160mL, 음료 아메리카노, 켠 뒤로 커피를 뽑음, 직전 주기에 유닛에 든 원두 0초, 쌓인 잔 10잔, 쓰지 않은 시간 1799.9초 → 상태 동작 중, 온수/스팀 상태 없음, 헹굼 단계는 관계없음 (`unit_at_home`=1, `btn_hot_water`=0, `btn_steam`=0, `tank_level_ml`=160, `drink_type`=2, `coffee_made`=1, `pre(bean_ms)`=0, `pre(grounds_count)`=10, `pre(idle_ms)`=1799900) | `machine_state`=3, `service_state`=0, `rinse`=NoRinse | 확인 필요 |
| rinse-S66 | 이번 주기에 전원 버튼 안 눌림, 물 100mL, 찌꺼기통 끼워짐, 아메리카노 버튼 눌림, 추출 밸브 열림, 직전 주기에 상태 준비, 아메리카노 버튼 안 눌려 있었음, 쌓인 잔 5잔 → 상태 동작 중, 온수/스팀 상태 없음, 헹굼 단계는 끄기 전에 헹구는 중 (`btn_power`=0, `tank_level_ml`=100, `grounds_present`=1, `btn_americano`=1, `valve_brew`=1, `pre(machine_state)`=2, `pre(americano_seen)`=0, `pre(grounds_count)`=5) | `machine_state`=3, `service_state`=0, `rinse`=OffRinse | 확인 필요 |
| rinse-S67 | 이번 주기에 전원 버튼 안 눌림, 물 159mL, 찌꺼기통 끼워짐, 아메리카노 버튼 눌림, 1잔 스위치, 추출 밸브 열림, 직전 주기에 상태 준비, 아메리카노 버튼 안 눌려 있었음, 쌓인 잔 5잔 → 상태 동작 중, 온수/스팀 상태 없음, 헹굼 단계는 끄기 전에 헹구는 중 (`btn_power`=0, `tank_level_ml`=159, `grounds_present`=1, `btn_americano`=1, `two_cup_sw`=0, `valve_brew`=1, `pre(machine_state)`=2, `pre(americano_seen)`=0, `pre(grounds_count)`=5) | `machine_state`=3, `service_state`=0, `rinse`=OffRinse | 확인 필요 |
| rinse-S68 | 이번 주기에 원위치 스위치 1, 스팀 버튼 안 눌림, 찌꺼기통 빠짐, 온수 밸브 열림, 켠 뒤로 커피를 뽑음, 직전 주기에 온수/스팀 상태 없음, 유닛에 든 원두 0초, 쓰지 않은 시간 1799.9초 → 상태 동작 중, 온수/스팀 상태 온수 나오는 중, 헹굼 단계는 관계없음 (`unit_at_home`=1, `btn_steam`=0, `grounds_present`=0, `valve_hot_water`=1, `coffee_made`=1, `pre(service_state)`=0, `pre(bean_ms)`=0, `pre(idle_ms)`=1799900) | `machine_state`=3, `service_state`=1, `rinse`=NoRinse | 확인 필요 |
| rinse-S69 | 이번 주기에 보일러 109.9℃, 원위치 스위치 1, 물통 끼워짐, 물 100mL, 물받이 끼워짐, 물받이 가득 차지 않음, 히터 켜짐, 직전 주기에 온수/스팀 상태 없음, 유닛에 든 원두 0초, 켠 뒤로 커피를 뽑음, 쓰지 않은 시간 1799.9초 → 상태 동작 중, 온수/스팀 상태 스팀 데우는 중, 헹굼 단계는 관계없음 (`boiler_temp_dc`=1099, `unit_at_home`=1, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `heater_on`=1, `pre(service_state)`=0, `pre(bean_ms)`=0, `pre(coffee_made)`=1, `pre(idle_ms)`=1799900) | `machine_state`=3, `service_state`=2, `rinse`=NoRinse | 확인 필요 |
| rinse-S70 | 이번 주기에 보일러 109.9℃, 이번 주기 유량 1.0mL, 추출 밸브 열림, 직전 주기에 온수 밸브 열림, 더한 온수 119.0mL, 아메리카노 온수를 내보낸 시간 0.1초 → 상태 동작 중, 온수/스팀 상태 없음, 헹굼 단계는 끄기 전에 헹구는 중 (`boiler_temp_dc`=1099, `flow_dml`=10, `valve_brew`=1, `pre(valve_hot_water)`=1, `pre(pour_dml)`=1190, `pre(pour_ms)`=100) | `machine_state`=3, `service_state`=0, `rinse`=OffRinse | 확인 필요 |
| rinse-S71 | 이번 주기에 이번 주기 유량 0.0mL, 원위치 스위치 1, 물 100mL, 물받이 끼워짐, 물받이 가득 차지 않음, 더한 온수 119.9mL, 직전 주기에 온수 밸브 열림, 꺼질 예정, 1잔, 유닛에 든 원두 0초, 아메리카노 온수를 내보낸 시간 119.899초, 유량 0이 이어진 시간 4.899초, 켠 뒤로 커피를 뽑음 → 상태 동작 중, 온수/스팀 상태 없음, 헹굼 단계는 관계없음 (`flow_dml`=0, `unit_at_home`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `pour_dml`=1199, `pre(valve_hot_water)`=1, `pre(off_pending)`=1, `pre(two_cup)`=0, `pre(bean_ms)`=0, `pre(pour_ms)`=119899, `pre(dry_ms)`=4899, `pre(coffee_made)`=1) | `machine_state`=3, `service_state`=0, `rinse`=NoRinse | 확인 필요 |
| rinse-S72 | 이번 주기에 이번 주기 유량 1.0mL, 추출 밸브 열림, 직전 주기에 아메리카노 온수 내보내는 중, 더한 온수 10.0mL, 아메리카노 온수를 내보낸 시간 119.9초 → 상태 동작 중, 온수/스팀 상태 없음, 헹굼 단계는 끄기 전에 헹구는 중 (`flow_dml`=10, `valve_brew`=1, `pre(pour)`=Pour, `pre(pour_dml)`=100, `pre(pour_ms)`=119900) | `machine_state`=3, `service_state`=0, `rinse`=OffRinse | 확인 필요 |
| rinse-S73 | 이번 주기에 추출 밸브 열림, 직전 주기에 온수 밸브 닫힘, 아메리카노 온수 내보내는 중, 유량 0이 이어진 시간 4.9초 → 상태 동작 중, 온수/스팀 상태 없음, 헹굼 단계는 끄기 전에 헹구는 중 (`valve_brew`=1, `pre(valve_hot_water)`=0, `pre(pour)`=Pour, `pre(dry_ms)`=4900) | `machine_state`=3, `service_state`=0, `rinse`=OffRinse | 확인 필요 |
| rinse-S74 | 이번 주기에 전원 버튼 안 눌림, 보일러 87.9℃, 원위치 스위치 1, 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 물통 끼워짐, 물 100mL, 물받이 끼워짐, 물받이 가득 차지 않음, 찌꺼기통 빠짐, 히터 켜짐, 추출 밸브 닫힘, 커피 단계는 만들지 않음, 직전 주기에 온수/스팀 상태 없음, 유닛에 든 원두 0초, 켠 뒤로 커피를 뽑음, 쓰지 않은 시간 1799.9초 → 상태 예열 중, 온수/스팀 상태 없음, 헹굼 단계는 관계없음 (`btn_power`=0, `boiler_temp_dc`=879, `unit_at_home`=1, `btn_hot_water`=0, `btn_steam`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `grounds_present`=0, `heater_on`=1, `valve_brew`=0, `phase`=Idle, `pre(service_state)`=0, `pre(bean_ms)`=0, `pre(coffee_made)`=1, `pre(idle_ms)`=1799900) | `machine_state`=1, `service_state`=0, `rinse`=NoRinse | 확인 필요 |
| rinse-S75 | 이번 주기에 전원 버튼 눌림, 물 100mL, 추출 밸브 열림, 직전 주기에 헹굼 단계는 끄기 전에 기다리는 중, 지금 헹굼 단계가 된 지 59.901초 → 상태 동작 중, 온수/스팀 상태 없음, 헹굼 단계는 끄기 전에 헹구는 중 (`btn_power`=1, `tank_level_ml`=100, `valve_brew`=1, `pre(rinse)`=OffWait, `pre(rinse_ms)`=59901) | `machine_state`=3, `service_state`=0, `rinse`=OffRinse | 확인 필요 |
| rinse-S76 | 이번 주기에 전원 버튼 안 눌림, 보일러 109.9℃, 압착 위치 스위치 0, 물통 끼워짐, 물 100mL, 물받이 끼워짐, 물받이 가득 차지 않음, 헹굼 단계는 관계없음, 직전 주기에 유닛 모터 정지, 헹굼 단계는 끄기 전에 기다리는 중 → 상태 꺼짐 (`btn_power`=0, `boiler_temp_dc`=1099, `unit_at_press`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `rinse`=NoRinse, `pre(unit_motor)`=0, `pre(rinse)`=OffWait) | `machine_state`=0 | 확인 필요 |
| rinse-S77 | 이번 주기에 전원 버튼 안 눌림, 보일러 95.1℃, 원위치 스위치 1, 압착 위치 스위치 0, 물통 끼워짐, 물 99mL, 물받이 끼워짐, 물받이 가득 차지 않음, 헹굼 단계는 관계없음, 직전 주기에 헹굼 단계는 끄기 전에 기다리는 중 → 상태 꺼짐 (`btn_power`=0, `boiler_temp_dc`=951, `unit_at_home`=1, `unit_at_press`=0, `tank_present`=1, `tank_level_ml`=99, `tray_present`=1, `tray_full`=0, `rinse`=NoRinse, `pre(rinse)`=OffWait) | `machine_state`=0 | 확인 필요 |
| rinse-S78 | 이번 주기에 전원 버튼 안 눌림, 보일러 95.1℃, 원위치 스위치 1, 압착 위치 스위치 0, 물통 끼워짐, 물 100mL, 물받이 빠짐, 물받이 가득 차지 않음, 직전 주기에 헹굼 단계는 끄기 전에 기다리는 중, 지금 헹굼 단계가 된 지 59.9초 → 상태 꺼짐 (`btn_power`=0, `boiler_temp_dc`=951, `unit_at_home`=1, `unit_at_press`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=0, `tray_full`=0, `pre(rinse)`=OffWait, `pre(rinse_ms)`=59900) | `machine_state`=0 | 확인 필요 |
| rinse-S79 | 이번 주기에 전원 버튼 안 눌림, 보일러 0.0℃, 압착 위치 스위치 0, 물받이 빠짐, 직전 주기에 유닛 모터 정지, 헹굼 단계는 끄기 전에 식히는 중 → 상태 꺼짐, 온수/스팀 상태 없음, 헹굼 단계는 관계없음 (`btn_power`=0, `boiler_temp_dc`=0, `unit_at_press`=0, `tray_present`=0, `pre(unit_motor)`=0, `pre(rinse)`=OffCool) | `machine_state`=0, `service_state`=0, `rinse`=NoRinse | 확인 필요 |
| rinse-S80 | 이번 주기에 보일러 110.0℃, 원위치 스위치 0, 직전 주기에 상태 예열 중, 유닛 모터 정지, 유닛에 든 원두 0초, 켠 뒤로 커피를 뽑음, 쓰지 않은 시간 1799.9초 → 상태 꺼짐, 온수/스팀 상태 없음, 헹굼 단계는 관계없음 (`boiler_temp_dc`=1100, `unit_at_home`=0, `pre(machine_state)`=1, `pre(unit_motor)`=0, `pre(bean_ms)`=0, `pre(coffee_made)`=1, `pre(idle_ms)`=1799900) | `machine_state`=0, `service_state`=0, `rinse`=NoRinse | 확인 필요 |
| rinse-S81 | 이번 주기에 보일러 92.9℃, 원위치 스위치 0, 물 보충 표시를 더 켜 둘 시간 0.001초, 직전 주기에 상태 꺼짐, 유닛에 든 원두 0초, 켠 뒤로 커피를 뽑음 → 상태 예열 중, 온수/스팀 상태 없음, 헹굼 단계는 관계없음 (`boiler_temp_dc`=929, `unit_at_home`=0, `notice_ms`=1, `pre(machine_state)`=0, `pre(bean_ms)`=0, `pre(coffee_made)`=1) | `machine_state`=1, `service_state`=0, `rinse`=NoRinse | 확인 필요 |
| rinse-S82 | 이번 주기에 전원 버튼 안 눌림, 보일러 94.9℃, 압착 위치 스위치 0, 물통 빠짐, 물 보충 표시 꺼짐, 직전 주기에 유닛 모터가 돈 시간 9.9초, 헹굼 단계는 끄기 전에 식히는 중 → 상태 꺼짐, 온수/스팀 상태 없음, 헹굼 단계는 관계없음 (`btn_power`=0, `boiler_temp_dc`=949, `unit_at_press`=0, `tank_present`=0, `need_water`=0, `pre(move_ms)`=9900, `pre(rinse)`=OffCool) | `machine_state`=0, `service_state`=0, `rinse`=NoRinse | 확인 필요 |
| rinse-S83 | 이번 주기에 전원 버튼 눌림, 보일러 95.0℃, 원위치 스위치 0, 물 보충 표시를 더 켜 둘 시간 0.001초, 직전 주기에 온수/스팀 상태 스팀 데우는 중, 유닛 모터가 돈 시간 9.901초, 전원 버튼 안 눌려 있었음, 온수/스팀 상태가 된 지 299.899초 → 상태 동작 중, 온수/스팀 상태 없음, 헹굼 단계는 끄기 전에 기다리는 중 (`btn_power`=1, `boiler_temp_dc`=950, `unit_at_home`=0, `notice_ms`=1, `pre(service_state)`=2, `pre(move_ms)`=9901, `pre(power_seen)`=0, `pre(service_ms)`=299899) | `machine_state`=3, `service_state`=0, `rinse`=OffWait | 확인 필요 |
| rinse-S84 | 이번 주기에 전원 버튼 안 눌림, 보일러 94.9℃, 원위치 스위치 1, 압착 위치 스위치 1, 물통 빠짐, 직전 주기에 헹굼 단계는 끄기 전에 식히는 중 → 상태 꺼짐, 온수/스팀 상태 없음, 헹굼 단계는 관계없음 (`btn_power`=0, `boiler_temp_dc`=949, `unit_at_home`=1, `unit_at_press`=1, `tank_present`=0, `pre(rinse)`=OffCool) | `machine_state`=0, `service_state`=0, `rinse`=NoRinse | 확인 필요 |
| rinse-S85 | 이번 주기에 전원 버튼 눌림, 보일러 95.0℃, 압착 위치 스위치 0, 물통 빠짐, 직전 주기에 유닛 모터 정지, 온수/스팀 상태 스팀 데우는 중, 전원 버튼 안 눌려 있었음, 유닛에 든 원두 0초, 온수/스팀 상태가 된 지 299.9초, 켠 뒤로 커피를 뽑음 → 상태 꺼짐, 온수/스팀 상태 없음, 헹굼 단계는 관계없음 (`btn_power`=1, `boiler_temp_dc`=950, `unit_at_press`=0, `tank_present`=0, `pre(unit_motor)`=0, `pre(service_state)`=2, `pre(power_seen)`=0, `pre(bean_ms)`=0, `pre(service_ms)`=299900, `pre(coffee_made)`=1) | `machine_state`=0, `service_state`=0, `rinse`=NoRinse | 확인 필요 |
| rinse-S86 | 이번 주기에 전원 버튼 안 눌림, 보일러 95.1℃, 이번 주기 유량 1.0mL, 압착 위치 스위치 1, 스팀 버튼 눌림, 온수/스팀 상태가 된 지 0.2초, 직전 주기에 유닛 모터 원위치 방향, 온수/스팀 상태 식히는 중, 유닛 모터가 돈 시간 9.899초, 전원 버튼 안 눌려 있었음, 스팀 버튼 안 눌려 있었음, 식히는 물 정상 → 상태 동작 중, 온수/스팀 상태 식히는 중, 헹굼 단계는 끄기 전에 식히는 중 (`btn_power`=0, `boiler_temp_dc`=951, `flow_dml`=10, `unit_at_press`=1, `btn_steam`=1, `service_ms`=200, `pre(unit_motor)`=2, `pre(service_state)`=5, `pre(move_ms)`=9899, `pre(power_seen)`=0, `pre(steam_seen)`=0, `pre(flush_dry)`=0) | `machine_state`=3, `service_state`=5, `rinse`=OffCool | 확인 필요 |
| rinse-S87 | 이번 주기에 이번 주기 유량 0.1mL, 원위치 스위치 1, 스팀 버튼 안 눌림, 물받이 빠짐, 커피 단계는 원위치 복귀, 직전 주기에 꺼질 예정, 1잔, 유닛에 든 원두 0초, 아메리카노 온수 내보내는 중, 아메리카노 온수를 내보낸 시간 119.9초, 유량 0이 이어진 시간 4.901초, 켠 뒤로 커피를 뽑음, 쓰지 않은 시간 1799.9초 → 상태 동작 중, 온수/스팀 상태 없음, 헹굼 단계는 관계없음 (`flow_dml`=1, `unit_at_home`=1, `btn_steam`=0, `tray_present`=0, `phase`=Return, `pre(off_pending)`=1, `pre(two_cup)`=0, `pre(bean_ms)`=0, `pre(pour)`=Pour, `pre(pour_ms)`=119900, `pre(dry_ms)`=4901, `pre(coffee_made)`=1, `pre(idle_ms)`=1799900) | `machine_state`=3, `service_state`=0, `rinse`=NoRinse | 확인 필요 |
| rinse-S88 | 이번 주기에 전원 버튼 안 눌림, 에스프레소 버튼 안 눌림, 원위치 스위치 0, 물통 끼워짐, 물 161mL, 물받이 끼워짐, 물받이 가득 차지 않음, 찌꺼기통 끼워짐, 아메리카노 버튼 안 눌림, 1잔 스위치, 물 보충 표시를 더 켜 둘 시간 0.001초, 온수/스팀 상태가 된 지 0.2초, 쓰지 않은 시간 0초, 직전 주기에 상태 준비, 에스프레소 버튼 안 눌려 있었음, 온수 버튼 안 눌려 있었음, 스팀 버튼 안 눌려 있었음, 아메리카노 버튼 안 눌려 있었음, 쌓인 잔 5잔 → 상태 동작 중, 온수/스팀 상태 없음, 헹굼 단계는 끄기 전에 기다리는 중 (`btn_power`=0, `btn_espresso`=0, `unit_at_home`=0, `tank_present`=1, `tank_level_ml`=161, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `btn_americano`=0, `two_cup_sw`=0, `notice_ms`=1, `service_ms`=200, `idle_ms`=0, `pre(machine_state)`=2, `pre(espresso_seen)`=0, `pre(hot_water_seen)`=0, `pre(steam_seen)`=0, `pre(americano_seen)`=0, `pre(grounds_count)`=5) | `machine_state`=3, `service_state`=0, `rinse`=OffWait | 확인 필요 |
| rinse-S89 | 이번 주기에 원위치 스위치 0, 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 물 100mL, 음료 에스프레소, 쌓인 잔 9잔, 직전 주기에 상태 준비, 유닛에 든 원두 0초, 켠 뒤로 커피를 뽑음, 쓰지 않은 시간 1799.9초 → 상태 동작 중, 온수/스팀 상태 없음, 헹굼 단계는 관계없음 (`unit_at_home`=0, `btn_hot_water`=0, `btn_steam`=0, `tank_level_ml`=100, `drink_type`=1, `grounds_count`=9, `pre(machine_state)`=2, `pre(bean_ms)`=0, `pre(coffee_made)`=1, `pre(idle_ms)`=1799900) | `machine_state`=3, `service_state`=0, `rinse`=NoRinse | 확인 필요 |
| rinse-S90 | 이번 주기에 전원 버튼 안 눌림, 에스프레소 버튼 눌림, 온수 버튼 눌림, 스팀 버튼 눌림, 물통 끼워짐, 물 161mL, 물받이 끼워짐, 물받이 가득 차지 않음, 찌꺼기통 끼워짐, 아메리카노 버튼 눌림, 1잔 스위치, 추출 밸브 닫힘, 물 보충 표시를 더 켜 둘 시간 0.001초, 온수/스팀 상태가 된 지 0.2초, 쓰지 않은 시간 0초, 직전 주기에 상태 준비, 에스프레소 버튼 눌려 있었음, 아메리카노 버튼 눌려 있었음, 쌓인 잔 5잔 → 상태 동작 중, 온수/스팀 상태 없음, 헹굼 단계는 끄기 전에 기다리는 중 (`btn_power`=0, `btn_espresso`=1, `btn_hot_water`=1, `btn_steam`=1, `tank_present`=1, `tank_level_ml`=161, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `btn_americano`=1, `two_cup_sw`=0, `valve_brew`=0, `notice_ms`=1, `service_ms`=200, `idle_ms`=0, `pre(machine_state)`=2, `pre(espresso_seen)`=1, `pre(americano_seen)`=1, `pre(grounds_count)`=5) | `machine_state`=3, `service_state`=0, `rinse`=OffWait | 확인 필요 |
| rinse-S91 | 이번 주기에 전원 버튼 안 눌림, 원위치 스위치 1, 물통 끼워짐, 물 100mL, 물받이 끼워짐, 물받이 가득 참, 물 보충 표시를 더 켜 둘 시간 0.001초, 직전 주기에 커피 단계는 원위치 복귀, 꺼질 예정, 아메리카노 온수 없음 → 상태 동작 중, 온수/스팀 상태 없음, 헹굼 단계는 끄기 전에 기다리는 중 (`btn_power`=0, `unit_at_home`=1, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=1, `notice_ms`=1, `pre(phase)`=Return, `pre(off_pending)`=1, `pre(pour)`=NoPour) | `machine_state`=3, `service_state`=0, `rinse`=OffWait | 확인 필요 |
| rinse-S92 | 이번 주기에 전원 버튼 안 눌림, 에스프레소 버튼 눌림, 물통 끼워짐, 물 100mL, 물받이 끼워짐, 물받이 가득 차지 않음, 찌꺼기통 빠짐, 추출 밸브 닫힘, 물 보충 표시를 더 켜 둘 시간 0.001초, 온수/스팀 상태가 된 지 0.2초, 쓰지 않은 시간 0초, 직전 주기에 상태 준비, 에스프레소 버튼 안 눌려 있었음, 쌓인 잔 5잔 → 상태 동작 중, 온수/스팀 상태 없음, 헹굼 단계는 끄기 전에 기다리는 중 (`btn_power`=0, `btn_espresso`=1, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `grounds_present`=0, `valve_brew`=0, `notice_ms`=1, `service_ms`=200, `idle_ms`=0, `pre(machine_state)`=2, `pre(espresso_seen)`=0, `pre(grounds_count)`=5) | `machine_state`=3, `service_state`=0, `rinse`=OffWait | 확인 필요 |
| rinse-S93 | 이번 주기에 전원 버튼 안 눌림, 에스프레소 버튼 눌림, 물통 끼워짐, 물 100mL, 물받이 끼워짐, 물받이 가득 차지 않음, 찌꺼기통 끼워짐, 추출 밸브 닫힘, 물 보충 표시를 더 켜 둘 시간 0.001초, 온수/스팀 상태가 된 지 0.2초, 쓰지 않은 시간 0초, 직전 주기에 상태 준비, 에스프레소 버튼 안 눌려 있었음, 쌓인 잔 10잔, 찌꺼기통이 빠진 시간 4.999초 → 상태 동작 중, 온수/스팀 상태 없음, 헹굼 단계는 끄기 전에 기다리는 중 (`btn_power`=0, `btn_espresso`=1, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `valve_brew`=0, `notice_ms`=1, `service_ms`=200, `idle_ms`=0, `pre(machine_state)`=2, `pre(espresso_seen)`=0, `pre(grounds_count)`=10, `pre(grounds_out_ms)`=4999) | `machine_state`=3, `service_state`=0, `rinse`=OffWait | 확인 필요 |
| rinse-S94 | 이번 주기에 원위치 스위치 0, 온수 버튼 안 눌림, 스팀 버튼 안 눌림, 물 160mL, 음료 아메리카노, 직전 주기에 유닛에 든 원두 0초, 쌓인 잔 10잔, 켠 뒤로 커피를 뽑음, 쓰지 않은 시간 1799.9초 → 상태 동작 중, 온수/스팀 상태 없음, 헹굼 단계는 관계없음 (`unit_at_home`=0, `btn_hot_water`=0, `btn_steam`=0, `tank_level_ml`=160, `drink_type`=2, `pre(bean_ms)`=0, `pre(grounds_count)`=10, `pre(coffee_made)`=1, `pre(idle_ms)`=1799900) | `machine_state`=3, `service_state`=0, `rinse`=NoRinse | 확인 필요 |
| rinse-S95 | 이번 주기에 전원 버튼 안 눌림, 에스프레소 버튼 안 눌림, 원위치 스위치 0, 물통 끼워짐, 물 100mL, 물받이 끼워짐, 물받이 가득 차지 않음, 찌꺼기통 끼워짐, 아메리카노 버튼 눌림, 물 보충 표시를 더 켜 둘 시간 0.002초, 직전 주기에 상태 준비, 아메리카노 버튼 안 눌려 있었음, 쌓인 잔 5잔 → 상태 동작 중, 온수/스팀 상태 없음, 헹굼 단계는 끄기 전에 기다리는 중 (`btn_power`=0, `btn_espresso`=0, `unit_at_home`=0, `tank_present`=1, `tank_level_ml`=100, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `btn_americano`=1, `notice_ms`=2, `pre(machine_state)`=2, `pre(americano_seen)`=0, `pre(grounds_count)`=5) | `machine_state`=3, `service_state`=0, `rinse`=OffWait | 확인 필요 |
| rinse-S96 | 이번 주기에 전원 버튼 안 눌림, 에스프레소 버튼 안 눌림, 원위치 스위치 0, 물통 끼워짐, 물 159mL, 물받이 끼워짐, 물받이 가득 차지 않음, 찌꺼기통 끼워짐, 아메리카노 버튼 눌림, 1잔 스위치, 물 보충 표시를 더 켜 둘 시간 0.001초, 직전 주기에 상태 준비, 아메리카노 버튼 안 눌려 있었음, 쌓인 잔 5잔 → 상태 동작 중, 온수/스팀 상태 없음, 헹굼 단계는 끄기 전에 기다리는 중 (`btn_power`=0, `btn_espresso`=0, `unit_at_home`=0, `tank_present`=1, `tank_level_ml`=159, `tray_present`=1, `tray_full`=0, `grounds_present`=1, `btn_americano`=1, `two_cup_sw`=0, `notice_ms`=1, `pre(machine_state)`=2, `pre(americano_seen)`=0, `pre(grounds_count)`=5) | `machine_state`=3, `service_state`=0, `rinse`=OffWait | 확인 필요 |
| rinse-S97 | 이번 주기에 원위치 스위치 0, 스팀 버튼 안 눌림, 찌꺼기통 빠짐, 온수 밸브 열림, 식히는 물 안 흘림, 직전 주기에 온수/스팀 상태 없음, 유닛에 든 원두 0초, 켠 뒤로 커피를 뽑음, 쓰지 않은 시간 1799.9초 → 상태 동작 중, 온수/스팀 상태 온수 나오는 중, 헹굼 단계는 관계없음 (`unit_at_home`=0, `btn_steam`=0, `grounds_present`=0, `valve_hot_water`=1, `flush_on`=0, `pre(service_state)`=0, `pre(bean_ms)`=0, `pre(coffee_made)`=1, `pre(idle_ms)`=1799900) | `machine_state`=3, `service_state`=1, `rinse`=NoRinse | 확인 필요 |
| rinse-S98 | 이번 주기에 보일러 109.9℃, 물통 빠짐, 히터 켜짐, 직전 주기에 상태 준비, 유닛에 든 원두 0초, 켠 뒤로 커피를 뽑음, 쓰지 않은 시간 1799.9초 → 상태 동작 중, 온수/스팀 상태 스팀 데우는 중, 헹굼 단계는 관계없음 (`boiler_temp_dc`=1099, `tank_present`=0, `heater_on`=1, `pre(machine_state)`=2, `pre(bean_ms)`=0, `pre(coffee_made)`=1, `pre(idle_ms)`=1799900) | `machine_state`=3, `service_state`=2, `rinse`=NoRinse | 확인 필요 |
| rinse-S99 | 이번 주기에 이번 주기 유량 1.0mL, 물통 끼워짐, 추출 밸브 닫힘, 지금 헹굼 단계가 된 지 0초, 직전 주기에 온수 밸브 열림, 온수/스팀 상태 없음, 더한 온수 119.0mL, 아메리카노 온수를 내보낸 시간 0.1초 → 상태 동작 중, 온수/스팀 상태 없음, 헹굼 단계는 끄기 전에 기다리는 중 (`flow_dml`=10, `tank_present`=1, `valve_brew`=0, `rinse_ms`=0, `pre(valve_hot_water)`=1, `pre(service_state)`=0, `pre(pour_dml)`=1190, `pre(pour_ms)`=100) | `machine_state`=3, `service_state`=0, `rinse`=OffWait | 확인 필요 |
| rinse-S100 | 이번 주기에 원위치 스위치 1, 물받이 빠짐, 아메리카노 온수 내보내는 중, 직전 주기에 온수 밸브 열림, 꺼질 예정, 1잔, 유닛에 든 원두 0초, 더한 온수 119.9mL, 아메리카노 온수를 내보낸 시간 119.899초, 유량 0이 이어진 시간 4.899초, 켠 뒤로 커피를 뽑음 → 상태 동작 중, 온수/스팀 상태 없음, 헹굼 단계는 관계없음 (`unit_at_home`=1, `tray_present`=0, `pour`=Pour, `pre(valve_hot_water)`=1, `pre(off_pending)`=1, `pre(two_cup)`=0, `pre(bean_ms)`=0, `pre(pour_dml)`=1199, `pre(pour_ms)`=119899, `pre(dry_ms)`=4899, `pre(coffee_made)`=1) | `machine_state`=3, `service_state`=0, `rinse`=NoRinse | 확인 필요 |
| rinse-S101 | 이번 주기에 이번 주기 유량 1.0mL, 원위치 스위치 1, 물통 끼워짐, 추출 밸브 닫힘, 물 보충 표시를 더 켜 둘 시간 0.001초, 직전 주기에 온수 밸브 열림, 온수/스팀 상태 없음, 꺼질 예정, 1잔, 더한 온수 10.0mL, 아메리카노 온수를 내보낸 시간 119.9초 → 상태 동작 중, 온수/스팀 상태 없음, 헹굼 단계는 끄기 전에 기다리는 중 (`flow_dml`=10, `unit_at_home`=1, `tank_present`=1, `valve_brew`=0, `notice_ms`=1, `pre(valve_hot_water)`=1, `pre(service_state)`=0, `pre(off_pending)`=1, `pre(two_cup)`=0, `pre(pour_dml)`=100, `pre(pour_ms)`=119900) | `machine_state`=3, `service_state`=0, `rinse`=OffWait | 확인 필요 |
| rinse-S102 | 이번 주기에 이번 주기 유량 0.0mL, 원위치 스위치 1, 물통 끼워짐, 물받이 빠짐, 물 보충 표시를 더 켜 둘 시간 0.001초, 직전 주기에 온수 밸브 닫힘, 꺼질 예정, 아메리카노 온수 내보내는 중, 유량 0이 이어진 시간 4.9초 → 상태 동작 중, 온수/스팀 상태 없음, 헹굼 단계는 끄기 전에 기다리는 중 (`flow_dml`=0, `unit_at_home`=1, `tank_present`=1, `tray_present`=0, `notice_ms`=1, `pre(valve_hot_water)`=0, `pre(off_pending)`=1, `pre(pour)`=Pour, `pre(dry_ms)`=4900) | `machine_state`=3, `service_state`=0, `rinse`=OffWait | 확인 필요 |
| rinse-S103 | 이번 주기에 전원 버튼 안 눌림, 보일러 87.9℃, 원위치 스위치 1, 압착 위치 스위치 0, 스팀 버튼 안 눌림, 물통 빠짐, 직전 주기에 커피 단계는 원위치 복귀, 꺼질 예정 아님, 유닛에 든 원두 0초, 켠 뒤로 커피를 뽑음, 쓰지 않은 시간 1799.9초 → 상태 예열 중, 온수/스팀 상태 없음, 헹굼 단계는 관계없음 (`btn_power`=0, `boiler_temp_dc`=879, `unit_at_home`=1, `unit_at_press`=0, `btn_steam`=0, `tank_present`=0, `pre(phase)`=Return, `pre(off_pending)`=0, `pre(bean_ms)`=0, `pre(coffee_made)`=1, `pre(idle_ms)`=1799900) | `machine_state`=1, `service_state`=0, `rinse`=NoRinse | 확인 필요 |
| rinse-S104 | 이번 주기에 물통 빠짐, 물 보충 표시를 더 켜 둘 시간 0.001초, 직전 주기에 헹굼 단계는 끄기 전에 기다리는 중, 지금 헹굼 단계가 된 지 59.899초 → 상태 동작 중, 온수/스팀 상태 없음, 헹굼 단계는 끄기 전에 기다리는 중 (`tank_present`=0, `notice_ms`=1, `pre(rinse)`=OffWait, `pre(rinse_ms)`=59899) | `machine_state`=3, `service_state`=0, `rinse`=OffWait | 확인 필요 |
| rinse-S105 | 이번 주기에 이번 주기 유량 1.0mL, 원위치 스위치 1, 물통 끼워짐, 물받이 끼워짐, 직전 주기에 헹굼 단계는 끄기 전에 헹구는 중, 지금 헹굼 단계가 된 지 0.1초, 헹군 물 29.0mL → 상태 꺼짐 (`flow_dml`=10, `unit_at_home`=1, `tank_present`=1, `tray_present`=1, `pre(rinse)`=OffRinse, `pre(rinse_ms)`=100, `pre(rinse_dml)`=290) | `machine_state`=0 | 확인 필요 |
| rinse-S106 | 이번 주기에 이번 주기 유량 0.1mL, 지금 헹굼 단계가 된 지 59.999초, 헹군 물 29.9mL, 직전 주기에 유량 0이 이어진 시간 4.901초, 헹굼 단계는 끄기 전에 헹구는 중 → 상태 동작 중, 온수/스팀 상태 없음, 헹굼 단계는 끄기 전에 헹구는 중 (`flow_dml`=1, `rinse_ms`=59999, `rinse_dml`=299, `pre(dry_ms)`=4901, `pre(rinse)`=OffRinse) | `machine_state`=3, `service_state`=0, `rinse`=OffRinse | 확인 필요 |
| rinse-S107 | 이번 주기에 이번 주기 유량 1.0mL, 원위치 스위치 1, 물통 빠짐, 물받이 끼워짐, 직전 주기에 헹굼 단계는 끄기 전에 헹구는 중, 지금 헹굼 단계가 된 지 0.1초, 헹군 물 16.0mL → 상태 꺼짐 (`flow_dml`=10, `unit_at_home`=1, `tank_present`=0, `tray_present`=1, `pre(rinse)`=OffRinse, `pre(rinse_ms)`=100, `pre(rinse_dml)`=160) | `machine_state`=0 | 확인 필요 |
| rinse-S108 | 이번 주기에 이번 주기 유량 1.0mL, 원위치 스위치 1, 물통 끼워짐, 물받이 빠짐, 직전 주기에 헹굼 단계는 끄기 전에 헹구는 중, 지금 헹굼 단계가 된 지 0.1초, 헹군 물 16.0mL → 상태 꺼짐 (`flow_dml`=10, `unit_at_home`=1, `tank_present`=1, `tray_present`=0, `pre(rinse)`=OffRinse, `pre(rinse_ms)`=100, `pre(rinse_dml)`=160) | `machine_state`=0 | 확인 필요 |
| rinse-S109 | 이번 주기에 이번 주기 유량 1.0mL, 원위치 스위치 0, 물통 끼워짐, 물받이 끼워짐, 직전 주기에 헹굼 단계는 끄기 전에 헹구는 중, 지금 헹굼 단계가 된 지 0.1초, 헹군 물 16.0mL → 상태 꺼짐 (`flow_dml`=10, `unit_at_home`=0, `tank_present`=1, `tray_present`=1, `pre(rinse)`=OffRinse, `pre(rinse_ms)`=100, `pre(rinse_dml)`=160) | `machine_state`=0 | 확인 필요 |
| rinse-S110 | 이번 주기에 이번 주기 유량 0.0mL, 원위치 스위치 1, 물통 끼워짐, 물받이 끼워짐, 직전 주기에 유량 0이 이어진 시간 4.9초, 헹굼 단계는 끄기 전에 헹구는 중, 지금 헹굼 단계가 된 지 0.1초 → 상태 꺼짐 (`flow_dml`=0, `unit_at_home`=1, `tank_present`=1, `tray_present`=1, `pre(dry_ms)`=4900, `pre(rinse)`=OffRinse, `pre(rinse_ms)`=100) | `machine_state`=0 | 확인 필요 |
| rinse-S111 | 이번 주기에 이번 주기 유량 0.0mL, 헹굼 단계는 끄기 전에 헹구는 중, 직전 주기에 유량 0이 이어진 시간 4.899초, 헹굼 단계는 끄기 전에 헹구는 중 → 상태 동작 중 (`flow_dml`=0, `rinse`=OffRinse, `pre(dry_ms)`=4899, `pre(rinse)`=OffRinse) | `machine_state`=3 | 확인 필요 |
| rinse-S112 | 이번 주기에 이번 주기 유량 1.0mL, 원위치 스위치 1, 물통 끼워짐, 물받이 끼워짐, 직전 주기에 헹굼 단계는 끄기 전에 헹구는 중, 지금 헹굼 단계가 된 지 59.9초, 헹군 물 16.0mL → 상태 꺼짐 (`flow_dml`=10, `unit_at_home`=1, `tank_present`=1, `tray_present`=1, `pre(rinse)`=OffRinse, `pre(rinse_ms)`=59900, `pre(rinse_dml)`=160) | `machine_state`=0 | 확인 필요 |
| rinse-S113 | 이번 주기에 전원 버튼 안 눌림, 보일러 0.0℃, 이번 주기 유량 1.0mL, 원위치 스위치 1, 압착 위치 스위치 0, 물통 끼워짐, 물받이 끼워짐, 직전 주기에 헹굼 표시 켜짐, 지금 헹굼 단계가 된 지 0.1초, 헹군 물 16.0mL → 상태 꺼짐, 온수/스팀 상태 없음, 헹굼 단계는 관계없음 (`btn_power`=0, `boiler_temp_dc`=0, `flow_dml`=10, `unit_at_home`=1, `unit_at_press`=0, `tank_present`=1, `tray_present`=1, `pre(rinse_active)`=1, `pre(rinse_ms)`=100, `pre(rinse_dml)`=160) | `machine_state`=0, `service_state`=0, `rinse`=NoRinse | 확인 필요 |
| rinse-S114 | 이번 주기에 전원 버튼 안 눌림, 보일러 110.0℃, 이번 주기 유량 1.0mL, 원위치 스위치 1, 압착 위치 스위치 0, 물통 끼워짐, 물받이 끼워짐, 직전 주기에 헹굼 표시 켜짐, 지금 헹굼 단계가 된 지 0.1초, 헹군 물 16.0mL → 상태 꺼짐, 온수/스팀 상태 없음, 헹굼 단계는 관계없음 (`btn_power`=0, `boiler_temp_dc`=1100, `flow_dml`=10, `unit_at_home`=1, `unit_at_press`=0, `tank_present`=1, `tray_present`=1, `pre(rinse_active)`=1, `pre(rinse_ms)`=100, `pre(rinse_dml)`=160) | `machine_state`=0, `service_state`=0, `rinse`=NoRinse | 확인 필요 |
| rinse-S115 | 이번 주기에 전원 버튼 안 눌림, 보일러 87.9℃, 이번 주기 유량 1.0mL, 원위치 스위치 1, 물통 끼워짐, 물받이 끼워짐, 추출 밸브 닫힘, 직전 주기에 헹굼 표시 켜짐, 지금 헹굼 단계가 된 지 0.1초, 헹군 물 16.0mL → 상태 꺼짐, 온수/스팀 상태 없음, 헹굼 단계는 관계없음 (`btn_power`=0, `boiler_temp_dc`=879, `flow_dml`=10, `unit_at_home`=1, `tank_present`=1, `tray_present`=1, `valve_brew`=0, `pre(rinse_active)`=1, `pre(rinse_ms)`=100, `pre(rinse_dml)`=160) | `machine_state`=0, `service_state`=0, `rinse`=NoRinse | 확인 필요 |
| rinse-S116 | 이번 주기에 보일러 87.9℃, 이번 주기 유량 1.0mL, 원위치 스위치 1, 압착 위치 스위치 0, 물통 끼워짐, 물받이 끼워짐, 추출 밸브 닫힘, 직전 주기에 헹굼 표시 켜짐, 지금 헹굼 단계가 된 지 0.1초, 헹군 물 16.0mL → 상태 꺼짐, 온수/스팀 상태 없음, 헹굼 단계는 관계없음 (`boiler_temp_dc`=879, `flow_dml`=10, `unit_at_home`=1, `unit_at_press`=0, `tank_present`=1, `tray_present`=1, `valve_brew`=0, `pre(rinse_active)`=1, `pre(rinse_ms)`=100, `pre(rinse_dml)`=160) | `machine_state`=0, `service_state`=0, `rinse`=NoRinse | 확인 필요 |
| rinse-S117 | 이번 주기에 이번 주기 유량 0.0mL, 헹굼 단계는 끄기 전에 헹구는 중, 직전 주기에 헹굼 표시 켜짐, 헹군 물 16.0mL → 헹굼 표시 켜짐, 헹군 물 16.0mL (`flow_dml`=0, `rinse`=OffRinse, `pre(rinse_active)`=1, `pre(rinse_dml)`=160) | `rinse_active`=1, `rinse_dml`=160 | 확인 필요 |
| rinse-S118 | 이번 주기에 물통 끼워짐, 찌꺼기통 빠짐, 켠 뒤로 준비가 된 적 있음, 직전 주기에 추출 밸브 닫힘, 커피 단계는 추출, 지금 단계에서 지난 시간 59.899초, 켠 뒤로 커피를 뽑지 않음 → 상태 동작 중, 추출 밸브 닫힘, 커피 단계는 추출, 켠 뒤로 커피를 뽑지 않음 (`tank_present`=1, `grounds_present`=0, `ready_seen`=1, `pre(valve_brew)`=0, `pre(phase)`=Brew, `pre(phase_ms)`=59899, `pre(coffee_made)`=0) | `machine_state`=3, `valve_brew`=0, `phase`=Brew, `coffee_made`=0 | 확인 필요 |
| rinse-S9014 | 켠 뒤로 커피를 뽑지 않고 준비 상태로 쓰지 않은 지 30분이 됨, 버튼 안 눌림 → 헹구지 않고 꺼진다 (`boiler_temp_dc`=930, `btn_power`=0, `unit_at_home`=1, `unit_at_press`=0, `tank_present`=1, `tank_level_ml`=1000, `tray_present`=1, `tray_full`=0, `pre(unit_motor)`=0, `pre(service_state)`=0, `pre(pump_off_ms)`=2000, `pre(machine_state)`=2, `pre(rinse)`=NoRinse, `pre(ready_seen)`=1, `pre(idle_ms)`=1799900, `pre(coffee_made)`=0, `btn_espresso`=0, `btn_americano`=0, `btn_hot_water`=0, `btn_steam`=0) | `machine_state`=0, `rinse_active`=0, `rinse`=NoRinse | 승인 · 담당자 · 2026-12-24 |

<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# DOOR 차고문 개폐기 제어

리모컨 버튼과 리밋 스위치에 따른 문 모터 구동과 정지를 정합니다. 장애물 감지는 다루지 않습니다.

상태: active · 요구사항 19개 · 계약이 있는 요구사항 19개

## 요구사항

### DOOR-001 닫힌 문 열기

**While** `Motor`의 직전 값이 Stop이고 `LimClose`가 참이고 `LimOpen`이 거짓인 동안, **When** `Press`가 발생하면, 개폐기 제어기는 `Motor`를 Open으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 닫힌 문은 버튼 하나로 열려야 한다
- **검증:** 시험: 정지, 닫힘 리밋 1, 열림 리밋 0에서 버튼을 새로 누른 주기에 motor=1. LastDir이 None, Open, Close인 경우를 모두 확인
- **출처:** REQ-1, REQ-2-A4, REQ-2-A6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(Motor) == 'Stop' and LimClose and not LimOpen and Press` | `Motor == 'Open'` | 조건부 증명 |

### DOOR-002 열린 문 닫기

**While** `Motor`의 직전 값이 Stop이고 `LimOpen`이 참이고 `LimClose`가 거짓인 동안, **When** `Press`가 발생하면, 개폐기 제어기는 `Motor`를 Close로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 열린 문은 버튼 하나로 닫혀야 한다
- **검증:** 시험: 정지, 열림 리밋 1, 닫힘 리밋 0에서 버튼을 새로 누른 주기에 motor=2. LastDir이 None, Open, Close인 경우를 모두 확인
- **출처:** REQ-1, REQ-2-A4, REQ-2-A6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(Motor) == 'Stop' and LimOpen and not LimClose and Press` | `Motor == 'Close'` | 조건부 증명 |

### DOOR-003 열리다 멈춘 문 닫기

**While** `Motor`의 직전 값이 Stop이고 `LimOpen`과 `LimClose`가 모두 거짓이고 `LastDir`의 직전 값이 Open인 동안, **When** `Press`가 발생하면, 개폐기 제어기는 `Motor`를 Close로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 중간에 멈춘 문은 직전과 반대 방향으로 움직여야 한다
- **검증:** 시험: 열리는 중에 눌러 멈추고 버튼을 뗐다가 다시 누른 주기에 motor=2
- **출처:** REQ-2-A1, REQ-2-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(Motor) == 'Stop' and not LimOpen and not LimClose and pre(LastDir) == 'Open' and Press` | `Motor == 'Close'` | 조건부 증명 |

### DOOR-004 닫히다 멈춘 문 열기

**While** `Motor`의 직전 값이 Stop이고 `LimOpen`과 `LimClose`가 모두 거짓이고 `LastDir`의 직전 값이 Close인 동안, **When** `Press`가 발생하면, 개폐기 제어기는 `Motor`를 Open으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 닫히던 문에 무언가 끼어 세웠다면 다시 눌렀을 때 문이 열려야 한다
- **검증:** 시험: 닫히는 중에 눌러 멈추고 버튼을 뗐다가 다시 누른 주기에 motor=1
- **출처:** REQ-2-A1, REQ-2-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(Motor) == 'Stop' and not LimOpen and not LimClose and pre(LastDir) == 'Close' and Press` | `Motor == 'Open'` | 조건부 증명 |

### DOOR-005 전원이 켜진 뒤 중간에 있는 문 열기

**While** `Motor`의 직전 값이 Stop이고 `LimOpen`과 `LimClose`가 모두 거짓이고 `LastDir`의 직전 값이 None인 동안, **When** `Press`가 발생하면, 개폐기 제어기는 `Motor`를 Open으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 직전 방향을 모를 때는 여는 쪽이 끼임 위험이 적다
- **검증:** 시험: ctrl_init 뒤 두 리밋이 0인 상태에서 버튼을 뗐다가 처음 누른 주기에 motor=1
- **출처:** REQ-1-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(Motor) == 'Stop' and not LimOpen and not LimClose and pre(LastDir) == 'None' and Press` | `Motor == 'Open'` | 조건부 증명 |

### DOOR-006 움직이는 중에 누르면 정지

**While** `Motor`의 직전 값이 Open이거나 Close인 동안, **When** `Press`가 발생하면, 개폐기 제어기는 `Motor`를 Stop으로 해야 한다

- **분류:** 안전 · 필수 · EARS 복합
- **근거:** 위험을 본 사람이 문을 곧바로 세울 수 있어야 한다. 같은 주기에 리밋 스위치가 들어와도 그 누름은 정지에만 쓴다
- **검증:** 시험: 두 방향 각각 움직이는 중에 새로 누른 주기에 motor=0. 같은 주기에 리밋이 들어온 경우도 motor=0이고 다시 누를 때까지 0
- **출처:** REQ-2, REQ-2-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(Motor) != 'Stop' and Press` | `Motor == 'Stop'` | 조건부 증명 |

### DOOR-007 다 열리면 정지

**While** `Motor`의 직전 값이 Open인 동안, **When** `LimOpen`이 참이면, 개폐기 제어기는 `Motor`를 Stop으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 문이 끝에 닿은 뒤에도 모터가 밀면 모터와 문이 망가진다
- **검증:** 시험: 여는 중 lim_open이 1이 된 바로 그 주기에 motor=0
- **출처:** REQ-3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(Motor) == 'Open' and LimOpen` | `Motor == 'Stop'` | 조건부 증명 |

### DOOR-008 다 닫히면 정지

**While** `Motor`의 직전 값이 Close인 동안, **When** `LimClose`가 참이면, 개폐기 제어기는 `Motor`를 Stop으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 문이 끝에 닿은 뒤에도 모터가 밀면 모터와 문이 망가진다
- **검증:** 시험: 닫는 중 lim_close가 1이 된 바로 그 주기에 motor=0
- **출처:** REQ-3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(Motor) == 'Close' and LimClose` | `Motor == 'Stop'` | 조건부 증명 |

### DOOR-009 두 리밋이 함께 들어오면 정지

**If** `LimOpen`과 `LimClose`가 모두 참이면, 개폐기 제어기는 `Motor`를 Stop으로 해야 한다

- **분류:** 안전 · 필수 · EARS 이상 상황
- **근거:** 문이 두 끝에 함께 있을 수는 없으므로 스위치나 배선 고장이다. 위치를 믿을 수 없으면 움직이지 않는다
- **검증:** 시험: 두 리밋이 1인 모든 주기에 motor=0이고, 그동안 눌러도 0. 풀린 뒤에도 새로 누르기 전까지 0
- **출처:** REQ-3-A2, REQ-3-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `LimOpen and LimClose` | `Motor == 'Stop'` | 조건부 증명 |

### DOOR-010 끝 신호가 오지 않으면 30초에 정지

**While** `Motor`의 직전 값이 Open이거나 Close인 동안, **If** `RunCount`의 직전 값이 300 이상이면, 개폐기 제어기는 `Motor`를 Stop으로 해야 한다

- **분류:** 안전 · 필수 · EARS 복합
- **근거:** 리밋 스위치가 고장 나거나 문이 걸리면 모터가 끝없이 돌아 과열된다
- **검증:** 시험: 리밋과 누름 없이 구동하면 motor가 300주기 동안 켜져 있고 301번째 주기에 0
- **출처:** REQ-3-A1, REQ-3-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(Motor) != 'Stop' and pre(RunCount) >= 300` | `Motor == 'Stop'` | 조건부 증명 |

### DOOR-011 누르지 않으면 정지 유지

**While** `Motor`의 직전 값이 Stop인 동안, **If** `Press`가 발생하지 않으면, 개폐기 제어기는 `Motor`를 Stop으로 해야 한다

- **분류:** 안전 · 필수 · EARS 복합
- **근거:** 문이 저절로 움직이면 안 된다
- **검증:** 시험: ctrl_init 뒤와 정지한 뒤에 새 누름 없이 리밋 입력이 어떻게 바뀌어도 motor=0
- **출처:** REQ-1-A2, REQ-2-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(Motor) == 'Stop' and not Press` | `Motor == 'Stop'` | 조건부 증명 |

### DOOR-012 여는 동작 유지

**While** `Motor`의 직전 값이 Open이고 `LimOpen`이 거짓이고 `RunCount`의 직전 값이 300 미만인 동안, **If** `Press`가 발생하지 않으면, 개폐기 제어기는 `Motor`를 Open으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 한 번 누르면 버튼을 떼어도 끝까지 열려야 한다
- **검증:** 시험: 닫힌 문을 열 때 버튼을 떼거나 계속 눌러도, lim_close가 여러 주기 1로 남아도 motor=1을 유지
- **출처:** REQ-1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(Motor) == 'Open' and not LimOpen and pre(RunCount) < 300 and not Press` | `Motor == 'Open'` | 조건부 증명 |

### DOOR-013 닫는 동작 유지

**While** `Motor`의 직전 값이 Close이고 `LimClose`가 거짓이고 `RunCount`의 직전 값이 300 미만인 동안, **If** `Press`가 발생하지 않으면, 개폐기 제어기는 `Motor`를 Close로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 한 번 누르면 버튼을 떼어도 끝까지 닫혀야 한다
- **검증:** 시험: 열린 문을 닫을 때 버튼을 떼거나 계속 눌러도, lim_open이 여러 주기 1로 남아도 motor=2를 유지
- **출처:** REQ-1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(Motor) == 'Close' and not LimClose and pre(RunCount) < 300 and not Press` | `Motor == 'Close'` | 조건부 증명 |

### DOOR-014 여는 방향 기억

**While** `Motor`가 Open인 동안, 개폐기 제어기는 `LastDir`을 Open으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 멈춘 뒤 반대 방향을 고르려면 직전 방향을 알아야 한다
- **검증:** 시험: 열리다 멈춘 뒤 다시 누르면 닫힌다
- **출처:** REQ-2-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Motor == 'Open'` | `LastDir == 'Open'` | 조건부 증명 |

### DOOR-015 닫는 방향 기억

**While** `Motor`가 Close인 동안, 개폐기 제어기는 `LastDir`을 Close로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 멈춘 뒤 반대 방향을 고르려면 직전 방향을 알아야 한다
- **검증:** 시험: 닫히다 멈춘 뒤 다시 누르면 열린다
- **출처:** REQ-2-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Motor == 'Close'` | `LastDir == 'Close'` | 조건부 증명 |

### DOOR-016 정지 중 직전 방향 유지

**While** `Motor`가 Stop인 동안, 개폐기 제어기는 `LastDir`을 직전 값으로 유지해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 오래 멈춰 있어도 직전 방향을 잊지 않아야 한다
- **검증:** 시험: 멈춘 뒤 오래 지나 눌러도 직전과 반대 방향으로 움직인다
- **출처:** REQ-2-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Motor == 'Stop'` | `LastDir == pre(LastDir)` | 조건부 증명 |

### DOOR-017 구동 주기 수 세기

**While** `Motor`가 Open이거나 Close인 동안, 개폐기 제어기는 `RunCount`를 직전 값에 1을 더한 값으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 구동 제한 시간(DOOR-010)을 재려면 필요하다
- **검증:** 시험: DOOR-010의 시험으로 확인
- **출처:** REQ-3-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Motor != 'Stop'` | `RunCount == pre(RunCount) + 1` | 조건부 증명 |

### DOOR-018 구동 주기 수 초기화

**While** `Motor`가 Stop인 동안, 개폐기 제어기는 `RunCount`를 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 구동할 때마다 제한 시간을 처음부터 재야 한다
- **검증:** 시험: 20초 구동하고 멈춘 뒤 다시 구동해도 300주기 동안 켜져 있음
- **출처:** REQ-3-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Motor == 'Stop'` | `RunCount == 0` | 조건부 증명 |

### DOOR-019 버튼 상태 기억

개폐기 제어기는 주기마다 `BtnPrev`를 `Btn`과 같은 값으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 누르고 있는 버튼을 한 번으로 치려면 직전 상태를 알아야 한다
- **검증:** 시험: 계속 누르고 있으면 한 번만 동작한다. 전원이 켜질 때 눌려 있던 버튼은 뗐다가 다시 눌러야 동작한다
- **출처:** REQ-1-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `BtnPrev == Btn` | 증명됨 |

## 증명된 성질

| ID | 성질 | 식 | 판정 |
|---|---|---|---|
| DOOR-P1 | 두 리밋이 함께 들어온 고장이 아니면 멈춘 문은 어디에 있든 한 번 새로 누르면 움직이기 시작한다 | `implies(pre(Motor) == 'Stop' and Press and not (LimOpen and LimClose), Motor != 'Stop')` | 증명됨 (1단계 귀납) |
| DOOR-P2 | 새로 누른 주기에는 움직이던 문이 그 방향으로 더 구동되지 않고 곧바로 반대로 돌지도 않는다 | `implies(Press and pre(Motor) != 'Stop', Motor != 'Open' and Motor != 'Close')` | 증명됨 (1단계 귀납) |
| DOOR-P3 | 문이 이미 있는 끝 쪽으로는 모터를 구동하지 않는다 | `not (Motor == 'Open' and LimOpen) and not (Motor == 'Close' and LimClose)` | 증명됨 (1단계 귀납) |
| DOOR-P4 | 모터는 쉬지 않고 300주기(30초)를 넘게 구동되지 않는다 | `RunCount <= 300` | 증명됨 (2단계 귀납) |
| DOOR-P5 | 새로 누르지 않았는데 멈춘 문이 움직이기 시작하지 않는다 | `implies(pre(Motor) == 'Stop' and Motor != 'Stop', Press)` | 증명됨 (1단계 귀납) |
| DOOR-P6 | 모터는 여는 방향과 닫는 방향 사이를 정지 없이 바로 바꾸지 않는다 | `not (pre(Motor) == 'Open' and Motor == 'Close') and not (pre(Motor) == 'Close' and Motor == 'Open')` | 증명됨 (1단계 귀납) |
| DOOR-P7 | 닫는 방향으로 구동하다 멈춘 문은 열림 리밋이 들어와 있지 않으면 다음에 구동할 때 닫는 방향으로 구동하지 않는다 | `implies(pre(Motor) == 'Stop' and pre(LastDir) == 'Close' and not LimOpen, Motor != 'Close')` | 증명됨 (1단계 귀납) |

## 확인한 상황

솔버가 조건마다 경계의 안팎을 골라 사람에게 보여 준 예입니다. 빌드할 때마다 계약이 지금도 같은 결과를 내는지 다시 증명합니다.

| ID | 상황 | 결과 | 사람 확인 |
|---|---|---|---|
| DOOR-S1 | 열린 문이 29.9초째 닫히는 중, 열림 리밋이 아직 들어와 있고 버튼은 떼어져 있음 → 계속 닫힌다 (`Btn`=거짓, `LimOpen`=참, `LimClose`=거짓, `pre(Motor)`=Close, `pre(RunCount)`=299) | `Motor`=Close, `BtnPrev`=거짓, `LastDir`=Close, `RunCount`=300 | 확인 필요 |
| DOOR-S2 | 닫힌 문이 29.9초째 열리는 중, 닫힘 리밋이 아직 들어와 있고 버튼을 계속 누르고 있음 → 계속 열린다 (`Btn`=참, `pre(BtnPrev)`=참, `LimOpen`=거짓, `LimClose`=참, `pre(Motor)`=Open, `pre(RunCount)`=299) | `Motor`=Open, `LastDir`=Open, `RunCount`=300 | 확인 필요 |
| DOOR-S3 | 두 리밋이 함께 들어옴 → 움직이던 중이든 눌렀든 정지한다 (`LimOpen`=참, `LimClose`=참) | `Motor`=Stop | 확인 필요 |
| DOOR-S4 | 닫힌 문이 막 열리기 시작해 닫힘 리밋이 아직 들어와 있고 버튼은 떼어져 있음 → 계속 열린다 (`Btn`=거짓, `LimOpen`=거짓, `LimClose`=참, `pre(Motor)`=Open, `pre(RunCount)`=1) | `Motor`=Open | 승인 · 담당자 · 2026-12-24 |
| DOOR-S5 | 열린 문이 막 닫히기 시작해 열림 리밋이 아직 들어와 있고 버튼을 계속 누르고 있음 → 계속 닫힌다 (`Btn`=참, `pre(BtnPrev)`=참, `LimOpen`=참, `LimClose`=거짓, `pre(Motor)`=Close, `pre(RunCount)`=1) | `Motor`=Close | 승인 · 담당자 · 2026-12-24 |
| DOOR-S6 | 30초째 열리는 중 끝 신호가 오지 않음 → 정지한다 (`pre(Motor)`=Open, `pre(RunCount)`=300) | `Motor`=Stop, `RunCount`=0, `LastDir`=Open | 확인 필요 |
| DOOR-S7 | 30초째 닫히는 중 끝 신호가 오지 않음 → 정지한다 (`pre(Motor)`=Close, `pre(RunCount)`=300) | `Motor`=Stop, `RunCount`=0, `LastDir`=Close | 확인 필요 |
| DOOR-S8 | 닫힌 채 멈춘 문, 버튼이 떼어져 있음 → 멈춰 있다 (`Btn`=거짓, `pre(BtnPrev)`=거짓, `LimOpen`=거짓, `LimClose`=참, `pre(Motor)`=Stop) | `Motor`=Stop, `RunCount`=0 | 승인 · 담당자 · 2026-12-24 |
| DOOR-S9 | 닫힌 채 멈춘 문, 앞서 누른 버튼을 계속 누르고 있음 → 멈춰 있다 (`Btn`=참, `pre(BtnPrev)`=참, `LimOpen`=거짓, `LimClose`=참, `pre(Motor)`=Stop) | `Motor`=Stop | 승인 · 담당자 · 2026-12-24 |
| DOOR-S10 | 닫힌 채 멈춘 문, 버튼을 새로 누름 → 열리기 시작한다 (`Btn`=참, `pre(BtnPrev)`=거짓, `pre(RunCount)`=0, `LimOpen`=거짓, `LimClose`=참, `pre(Motor)`=Stop) | `Motor`=Open, `LastDir`=Open, `RunCount`=1 | 승인 · 담당자 · 2026-12-24 |
| DOOR-S11 | 열린 채 멈춘 문, 버튼이 떼어져 있음 → 멈춰 있다 (`Btn`=거짓, `pre(BtnPrev)`=거짓, `LimOpen`=참, `LimClose`=거짓, `pre(Motor)`=Stop) | `Motor`=Stop, `RunCount`=0 | 승인 · 담당자 · 2026-12-24 |
| DOOR-S12 | 열린 채 멈춘 문, 앞서 누른 버튼을 계속 누르고 있음 → 멈춰 있다 (`Btn`=참, `pre(BtnPrev)`=참, `LimOpen`=참, `LimClose`=거짓, `pre(Motor)`=Stop) | `Motor`=Stop | 승인 · 담당자 · 2026-12-24 |
| DOOR-S13 | 열린 채 멈춘 문, 버튼을 새로 누름 → 닫히기 시작한다 (`Btn`=참, `pre(BtnPrev)`=거짓, `pre(RunCount)`=0, `LimOpen`=참, `LimClose`=거짓, `pre(Motor)`=Stop) | `Motor`=Close, `LastDir`=Close, `RunCount`=1 | 승인 · 담당자 · 2026-12-24 |
| DOOR-S14 | 열리다 중간에 멈춘 문, 버튼이 떼어져 있음 → 멈춰 있다 (`Btn`=거짓, `pre(BtnPrev)`=거짓, `LimOpen`=거짓, `LimClose`=거짓, `pre(Motor)`=Stop, `pre(LastDir)`=Open) | `Motor`=Stop, `LastDir`=Open, `RunCount`=0 | 승인 · 담당자 · 2026-12-24 |
| DOOR-S15 | 열리다 중간에 멈춘 문, 앞서 누른 버튼을 계속 누르고 있음 → 멈춰 있다 (`Btn`=참, `pre(BtnPrev)`=참, `LimOpen`=거짓, `LimClose`=거짓, `pre(Motor)`=Stop, `pre(LastDir)`=Open) | `Motor`=Stop, `LastDir`=Open | 승인 · 담당자 · 2026-12-24 |
| DOOR-S16 | 열리다 중간에 멈춘 문, 버튼을 새로 누름 → 닫히기 시작한다 (`Btn`=참, `pre(BtnPrev)`=거짓, `pre(RunCount)`=0, `LimOpen`=거짓, `LimClose`=거짓, `pre(Motor)`=Stop, `pre(LastDir)`=Open) | `Motor`=Close, `LastDir`=Close, `RunCount`=1 | 승인 · 담당자 · 2026-12-24 |
| DOOR-S17 | 닫히다 중간에 멈춘 문, 버튼이 떼어져 있음 → 멈춰 있다 (`Btn`=거짓, `pre(BtnPrev)`=거짓, `LimOpen`=거짓, `LimClose`=거짓, `pre(Motor)`=Stop, `pre(LastDir)`=Close) | `Motor`=Stop, `LastDir`=Close, `RunCount`=0 | 승인 · 담당자 · 2026-12-24 |
| DOOR-S18 | 닫히다 중간에 멈춘 문, 앞서 누른 버튼을 계속 누르고 있음 → 멈춰 있다 (`Btn`=참, `pre(BtnPrev)`=참, `LimOpen`=거짓, `LimClose`=거짓, `pre(Motor)`=Stop, `pre(LastDir)`=Close) | `Motor`=Stop, `LastDir`=Close | 승인 · 담당자 · 2026-12-24 |
| DOOR-S19 | 닫히다 중간에 멈춘 문, 버튼을 새로 누름 → 열리기 시작한다 (`Btn`=참, `pre(BtnPrev)`=거짓, `pre(RunCount)`=0, `LimOpen`=거짓, `LimClose`=거짓, `pre(Motor)`=Stop, `pre(LastDir)`=Close) | `Motor`=Open, `LastDir`=Open, `RunCount`=1 | 승인 · 담당자 · 2026-12-24 |
| DOOR-S20 | 전원이 켜진 뒤 움직인 적 없이 중간에 있는 문, 버튼이 떼어져 있음 → 멈춰 있다 (`Btn`=거짓, `pre(BtnPrev)`=거짓, `LimOpen`=거짓, `LimClose`=거짓, `pre(Motor)`=Stop, `pre(LastDir)`=None) | `Motor`=Stop, `LastDir`=None, `RunCount`=0 | 승인 · 담당자 · 2026-12-24 |
| DOOR-S21 | 전원이 켜진 뒤 움직인 적 없이 중간에 있는 문, 앞서 누른 버튼을 계속 누르고 있음 → 멈춰 있다 (`Btn`=참, `pre(BtnPrev)`=참, `LimOpen`=거짓, `LimClose`=거짓, `pre(Motor)`=Stop, `pre(LastDir)`=None) | `Motor`=Stop, `LastDir`=None | 승인 · 담당자 · 2026-12-24 |
| DOOR-S22 | 전원이 켜진 뒤 움직인 적 없이 중간에 있는 문, 버튼을 새로 누름 → 열리기 시작한다 (`Btn`=참, `pre(BtnPrev)`=거짓, `pre(RunCount)`=0, `LimOpen`=거짓, `LimClose`=거짓, `pre(Motor)`=Stop, `pre(LastDir)`=None) | `Motor`=Open, `LastDir`=Open, `RunCount`=1 | 승인 · 담당자 · 2026-12-24 |
| DOOR-S23 | 열리는 중간에 버튼을 새로 누름 → 바로 정지한다 (`Btn`=참, `pre(BtnPrev)`=거짓, `LimOpen`=거짓, `LimClose`=거짓, `pre(Motor)`=Open, `pre(RunCount)`=50) | `Motor`=Stop, `LastDir`=Open, `RunCount`=0 | 승인 · 담당자 · 2026-12-24 |
| DOOR-S24 | 열리는 중에 그 방향의 끝 리밋이 들어옴, 누르지 않음 → 바로 정지한다 (`Btn`=거짓, `pre(Motor)`=Open, `pre(RunCount)`=50, `LimOpen`=참, `LimClose`=거짓) | `Motor`=Stop, `LastDir`=Open | 승인 · 담당자 · 2026-12-24 |
| DOOR-S25 | 열리는 중에 누름과 끝 도달이 같은 주기에 겹침 → 정지만 한다 (`Btn`=참, `pre(BtnPrev)`=거짓, `pre(Motor)`=Open, `pre(RunCount)`=50, `LimOpen`=참, `LimClose`=거짓) | `Motor`=Stop, `LastDir`=Open | 승인 · 담당자 · 2026-12-24 |
| DOOR-S26 | 열리는 중간, 29.9초 구동, 버튼 떼어져 있음 → 한 주기 더 열린다 (`Btn`=거짓, `LimOpen`=거짓, `LimClose`=거짓, `pre(Motor)`=Open, `pre(RunCount)`=299) | `Motor`=Open, `LastDir`=Open, `RunCount`=300 | 확인 필요 |
| DOOR-S27 | 닫히는 중간에 버튼을 새로 누름 → 바로 정지한다 (`Btn`=참, `pre(BtnPrev)`=거짓, `LimOpen`=거짓, `LimClose`=거짓, `pre(Motor)`=Close, `pre(RunCount)`=50) | `Motor`=Stop, `LastDir`=Close, `RunCount`=0 | 승인 · 담당자 · 2026-12-24 |
| DOOR-S28 | 닫히는 중에 그 방향의 끝 리밋이 들어옴, 누르지 않음 → 바로 정지한다 (`Btn`=거짓, `pre(Motor)`=Close, `pre(RunCount)`=50, `LimClose`=참, `LimOpen`=거짓) | `Motor`=Stop, `LastDir`=Close | 승인 · 담당자 · 2026-12-24 |
| DOOR-S29 | 닫히는 중에 누름과 끝 도달이 같은 주기에 겹침 → 정지만 한다 (`Btn`=참, `pre(BtnPrev)`=거짓, `pre(Motor)`=Close, `pre(RunCount)`=50, `LimClose`=참, `LimOpen`=거짓) | `Motor`=Stop, `LastDir`=Close | 승인 · 담당자 · 2026-12-24 |
| DOOR-S30 | 닫히는 중간, 29.9초 구동, 버튼 떼어져 있음 → 한 주기 더 닫힌다 (`Btn`=거짓, `LimOpen`=거짓, `LimClose`=거짓, `pre(Motor)`=Close, `pre(RunCount)`=299) | `Motor`=Close, `LastDir`=Close, `RunCount`=300 | 확인 필요 |
| DOOR-S31 | 열린 문이 막 닫히다 눌러 멈췄고 열림 리밋이 아직 들어와 있음, 버튼을 새로 누름 → 다시 닫힌다 (중간이면 열린다) (`Btn`=참, `pre(BtnPrev)`=거짓, `LimOpen`=참, `LimClose`=거짓, `pre(Motor)`=Stop, `pre(LastDir)`=Close) | `Motor`=Close | 승인 · 담당자 · 2026-12-24 |
| DOOR-S32 | 닫힌 문이 막 열리다 눌러 멈췄고 닫힘 리밋이 아직 들어와 있음, 버튼을 새로 누름 → 다시 열린다 (중간이면 닫힌다) (`Btn`=참, `pre(BtnPrev)`=거짓, `LimOpen`=거짓, `LimClose`=참, `pre(Motor)`=Stop, `pre(LastDir)`=Open) | `Motor`=Open | 승인 · 담당자 · 2026-12-24 |
| DOOR-S33 | 열리는 중, 29.9초 구동함, 열림 리밋 안 들어옴, 버튼은 직전에도 지금도 떼어져 있음 → 여는 방향으로 구동한다 (`Btn`=거짓, `LimOpen`=거짓, `pre(Motor)`=Open, `pre(RunCount)`=299, `pre(BtnPrev)`=거짓) | `Motor`=Open | 확인 필요 |
| DOOR-S34 | 멈춘 문, 열림 리밋 들어옴, 닫힘 리밋 들어옴, 버튼을 새로 누름 → 정지한다 (`Btn`=참, `LimOpen`=참, `LimClose`=참, `pre(Motor)`=Stop, `pre(BtnPrev)`=거짓) | `Motor`=Stop | 확인 필요 |
| DOOR-S35 | 멈춘 문, 마지막 구동은 여는 방향, 열림 리밋 들어옴, 닫힘 리밋 안 들어옴, 버튼을 새로 누름 → 닫는 방향으로 구동한다 (`Btn`=참, `LimOpen`=참, `LimClose`=거짓, `pre(Motor)`=Stop, `pre(LastDir)`=Open, `pre(BtnPrev)`=거짓) | `Motor`=Close | 승인 · 담당자 · 2026-12-24 |
| DOOR-S36 | 멈춘 문, 마지막 구동은 닫는 방향, 열림 리밋 안 들어옴, 닫힘 리밋 들어옴, 버튼을 새로 누름 → 여는 방향으로 구동한다 (`Btn`=참, `LimOpen`=거짓, `LimClose`=참, `pre(Motor)`=Stop, `pre(LastDir)`=Close, `pre(BtnPrev)`=거짓) | `Motor`=Open | 승인 · 담당자 · 2026-12-24 |
| DOOR-S37 | 전원이 켜진 뒤 움직인 적 없는 문, 열림 리밋 들어옴, 닫힘 리밋 안 들어옴, 버튼을 새로 누름 → 닫는 방향으로 구동한다 (`Btn`=참, `LimOpen`=참, `LimClose`=거짓, `pre(LastDir)`=None, `pre(BtnPrev)`=거짓) | `Motor`=Close | 승인 · 담당자 · 2026-12-24 |
| DOOR-S38 | 전원이 켜진 뒤 움직인 적 없는 문, 열림 리밋 안 들어옴, 닫힘 리밋 들어옴, 버튼을 새로 누름 → 여는 방향으로 구동한다 (`Btn`=참, `LimOpen`=거짓, `LimClose`=참, `pre(LastDir)`=None, `pre(BtnPrev)`=거짓) | `Motor`=Open | 승인 · 담당자 · 2026-12-24 |
| DOOR-S39 | 열리는 중, 30초 구동함, 열림 리밋 안 들어옴, 버튼 떼어져 있음 → 정지한다 (`Btn`=거짓, `LimOpen`=거짓, `pre(Motor)`=Open, `pre(RunCount)`=300) | `Motor`=Stop | 확인 필요 |
| DOOR-S40 | 닫히는 중, 30초 구동함, 닫힘 리밋 안 들어옴, 버튼 떼어져 있음 → 정지한다 (`Btn`=거짓, `LimClose`=거짓, `pre(Motor)`=Close, `pre(RunCount)`=300) | `Motor`=Stop | 확인 필요 |
| DOOR-S41 | 닫히는 중, 29.9초 구동함, 닫힘 리밋 안 들어옴, 버튼은 직전에도 지금도 떼어져 있음 → 닫는 방향으로 구동한다 (`Btn`=거짓, `LimClose`=거짓, `pre(Motor)`=Close, `pre(RunCount)`=299, `pre(BtnPrev)`=거짓) | `Motor`=Close | 확인 필요 |

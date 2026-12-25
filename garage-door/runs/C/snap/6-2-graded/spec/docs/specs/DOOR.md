<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# DOOR 차고문 개폐기 제어

리모컨 버튼과 리밋 스위치와 적외선 감지기와 외출 잠금 스위치에 따른 문 모터 구동과 정지, 열린 채 둔 문의 자동 닫힘, 경고음, 모터가 한 방향으로 30초를 다 돌았을 때의 고장 처리와 고장 램프를 정합니다.

상태: active · 요구사항 43개 · 계약이 있는 요구사항 43개

## 요구사항

### DOOR-001 닫힌 문 열기

**While** `Motor`의 직전 값이 Stop이고 `Fault`의 직전 값이 거짓이고 `LimClose`가 참이고 `LimOpen`과 `Lock`이 모두 거짓인 동안, **When** `Press`가 발생하고 그 누름이 `CancelPress`가 아니면, 개폐기 제어기는 `Motor`를 Open으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 닫힌 문은 버튼 하나로 열려야 한다
- **검증:** 시험: 정지, 닫힘 리밋 1, 열림 리밋 0, lock_sw 0에서 버튼을 새로 누른 주기에 motor=1. LastDir이 None, Open, Close인 경우를 모두 확인
- **출처:** REQ-1, REQ-2-A4, REQ-2-A6, REQ-9, REQ-9-A15, REQ-9-A16, REQ-16, REQ-15-A6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(Motor) == 'Stop' and not pre(Fault) and LimClose and not LimOpen and not Lock and Press and not CancelPress` | `Motor == 'Open'` | 조건부 증명 |

### DOOR-002 열린 문 닫기

**While** `Motor`의 직전 값이 Stop이고 `Fault`의 직전 값이 거짓이고 `LimOpen`이 참이고 `LimClose`가 거짓이고 `Beam`이 거짓인 동안, **When** `Press`가 발생하고 그 누름이 `CancelPress`가 아니면, 개폐기 제어기는 `Lock`이 참이든 거짓이든 `Motor`를 Close로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 열린 문은 버튼 하나로 닫혀야 한다
- **검증:** 시험: 정지, 열림 리밋 1, 닫힘 리밋 0, beam_blocked 0에서 버튼을 새로 누른 주기에 motor=2. LastDir이 None, Open, Close인 경우를 모두 확인. lock_sw가 0일 때와 1일 때가 같음. 조용히 기다리는 5분 안의 누름도 확인. 완전히 열려 멈춘 주기를 1번째로 세어 3001번째 주기에 새로 누르면 그 주기에 motor=2, buzzer=0. 경고음이 울리는 중에 눌러 취소하고 버튼을 뗀 바로 다음 주기에 다시 누르면 motor=2
- **출처:** REQ-1, REQ-2-A4, REQ-2-A6, REQ-8-A3, REQ-8-A4, REQ-9-A2, REQ-9-A7, REQ-9-A9, REQ-9-A3, REQ-9-A15, REQ-9-A16, REQ-16, REQ-15-A6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(Motor) == 'Stop' and not pre(Fault) and LimOpen and not LimClose and not Beam and Press and not CancelPress` | `Motor == 'Close'` | 조건부 증명 |

### DOOR-003 열리다 멈춘 문 닫기

**While** `Motor`의 직전 값이 Stop이고 `Fault`의 직전 값이 거짓이고 `LimOpen`과 `LimClose`와 `Beam`이 모두 거짓이고 `LastDir`의 직전 값이 Open인 동안, **When** `Press`가 발생하고 그 누름이 `CancelPress`가 아니면, 개폐기 제어기는 `Lock`이 참이든 거짓이든 `Motor`를 Close로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 열리다 멈춘 문은 직전과 반대 방향인 닫는 쪽으로 움직여야 한다
- **검증:** 시험: beam_blocked=0에서 열리는 중에 눌러 멈추고 버튼을 뗐다가 다시 누른 주기에 motor=2. lock_sw가 0일 때와 1일 때가 같음
- **출처:** REQ-2-A1, REQ-2-A4, REQ-4-A1, REQ-9-A2, REQ-9-A3, REQ-9-A16, REQ-16, REQ-15-A6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(Motor) == 'Stop' and not pre(Fault) and not LimOpen and not LimClose and not Beam and pre(LastDir) == 'Open' and Press and not CancelPress` | `Motor == 'Close'` | 조건부 증명 |

### DOOR-004 닫히다 멈춘 문 열기

**While** `Motor`의 직전 값이 Stop이고 `Fault`의 직전 값이 거짓이고 `LimOpen`과 `LimClose`와 `Lock`이 모두 거짓이고 `LastDir`의 직전 값이 Close인 동안, **When** `Press`가 발생하고 그 누름이 `CancelPress`가 아니면, 개폐기 제어기는 `Motor`를 Open으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 닫히던 문에 무언가 끼어 세웠다면 다시 눌렀을 때 문이 열려야 한다
- **검증:** 시험: lock_sw=0에서 닫히는 중에 눌러 멈추고 버튼을 뗐다가 다시 누른 주기에 motor=1
- **출처:** REQ-2-A1, REQ-2-A4, REQ-4-A13, REQ-9-A16, REQ-16, REQ-15-A6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(Motor) == 'Stop' and not pre(Fault) and not LimOpen and not LimClose and not Lock and pre(LastDir) == 'Close' and Press and not CancelPress` | `Motor == 'Open'` | 조건부 증명 |

### DOOR-005 전원이 켜진 뒤 중간에 있는 문 열기

**While** `Motor`의 직전 값이 Stop이고 `Fault`의 직전 값이 거짓이고 `LimOpen`과 `LimClose`와 `Lock`이 모두 거짓이고 `LastDir`의 직전 값이 None인 동안, **When** `Press`가 발생하고 그 누름이 `CancelPress`가 아니면, 개폐기 제어기는 `Motor`를 Open으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 직전 방향을 모를 때는 여는 쪽이 끼임 위험이 적다
- **검증:** 시험: ctrl_init 뒤 두 리밋과 lock_sw가 0인 상태에서 버튼을 뗐다가 처음 누른 주기에 motor=1
- **출처:** REQ-1-A2, REQ-9-A16, REQ-16, REQ-15-A6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(Motor) == 'Stop' and not pre(Fault) and not LimOpen and not LimClose and not Lock and pre(LastDir) == 'None' and Press and not CancelPress` | `Motor == 'Open'` | 조건부 증명 |

### DOOR-006 움직이는 중에 누르면 정지

**While** `Motor`의 직전 값이 Open이거나 Close인 동안, **When** `Press`가 발생하면, 개폐기 제어기는 `Lock`이 참이든 거짓이든 `Motor`를 Stop으로 해야 한다

- **분류:** 안전 · 필수 · EARS 복합
- **근거:** 위험을 본 사람이 문을 곧바로 세울 수 있어야 한다. 같은 주기에 리밋 스위치가 들어와도 그 누름은 정지에만 쓴다
- **검증:** 시험: 두 방향 각각 움직이는 중에 새로 누른 주기에 motor=0. 같은 주기에 리밋이 들어온 경우도 motor=0이고, 닫힘 리밋이면 다시 누를 때까지, 열림 리밋이면 다시 누르거나 자동으로 닫힐 때(DOOR-027)까지 0. lock_sw가 0일 때와 1일 때가 같음
- **출처:** REQ-2, REQ-2-A2, REQ-4-A3, REQ-4-A2, REQ-4-A14, REQ-9-A3, REQ-9-A15, REQ-9-A16, REQ-15-A5, REQ-15-A11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(Motor) != 'Stop' and Press` | `Motor == 'Stop'` | 조건부 증명 |

### DOOR-007 다 열리면 정지

**While** `Motor`의 직전 값이 Open인 동안, **When** `LimOpen`이 참이면, 개폐기 제어기는 `Motor`를 Stop으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 문이 끝에 닿은 뒤에도 모터가 밀면 모터와 문이 망가진다
- **검증:** 시험: 여는 중 lim_open이 1이 된 바로 그 주기에 motor=0
- **출처:** REQ-3, REQ-8-A4, REQ-9-A16, REQ-15-A5, REQ-15-A11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(Motor) == 'Open' and LimOpen` | `Motor == 'Stop'` | 조건부 증명 |

### DOOR-008 다 닫히면 정지

**While** `Motor`의 직전 값이 Close인 동안, **When** `LimClose`가 참이면, 개폐기 제어기는 `Motor`를 Stop으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 문이 끝에 닿은 뒤에도 모터가 밀면 모터와 문이 망가진다
- **검증:** 시험: 닫는 중 lim_close가 1이 된 바로 그 주기에 motor=0
- **출처:** REQ-3, REQ-4-A14, REQ-9-A16, REQ-15-A5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(Motor) == 'Close' and LimClose` | `Motor == 'Stop'` | 조건부 증명 |

### DOOR-009 두 리밋이 함께 들어오면 정지

**If** `LimOpen`과 `LimClose`가 모두 참이면, 개폐기 제어기는 `Motor`를 Stop으로 해야 한다

- **분류:** 안전 · 필수 · EARS 이상 상황
- **근거:** 문이 두 끝에 함께 있을 수는 없으므로 스위치나 배선 고장이다. 위치를 믿을 수 없으면 움직이지 않는다
- **검증:** 시험: 두 리밋이 1인 모든 주기에 motor=0이고, 그동안 눌러도 0. 풀린 뒤에도 새로 누르거나 자동으로 닫힐 때(DOOR-027)까지 0
- **출처:** REQ-3-A2, REQ-3-A4, REQ-4-A8, REQ-4-A14, REQ-9-A16, REQ-15-A5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `LimOpen and LimClose` | `Motor == 'Stop'` | 조건부 증명 |

### DOOR-010 끝 신호가 오지 않으면 30초에 정지

**While** `Motor`의 직전 값이 Open이거나 Close인 동안, **If** `RunCount`의 직전 값이 300 이상이고, `Beam`이 거짓이거나 `Motor`의 직전 값이 Open이면, 개폐기 제어기는 `Motor`를 Stop으로 해야 한다

- **분류:** 안전 · 필수 · EARS 복합
- **근거:** 리밋 스위치가 고장 나거나 문이 걸리면 모터가 끝없이 돌아 과열된다
- **검증:** 시험: 리밋과 누름과 감지 없이 구동하면 motor가 300주기 동안 켜져 있고 301번째 주기에 0. 두 방향 모두 확인
- **출처:** REQ-3-A1, REQ-3-A3, REQ-4-A8, REQ-4-A14, REQ-9-A16, REQ-15, REQ-15-A4, REQ-15-A5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(Motor) != 'Stop' and pre(RunCount) >= 300 and (not Beam or pre(Motor) == 'Open')` | `Motor == 'Stop'` | 조건부 증명 |

### DOOR-011 누르지 않으면 정지 유지

**While** `Motor`의 직전 값이 Stop인 동안, **If** `Press`가 발생하지 않고 `AutoClose`도 아니면, 개폐기 제어기는 `Motor`를 Stop으로 해야 한다

- **분류:** 안전 · 필수 · EARS 복합
- **근거:** 자동으로 닫을 때가 아니면 문이 저절로 움직이면 안 된다
- **검증:** 시험: ctrl_init 뒤와 정지한 뒤에 새 누름 없이 리밋 입력이 어떻게 바뀌어도 motor=0. 열림 리밋만 1이고 beam_blocked=0인 채 이어진 시간이 3050주기를 넘지 않게 시험하고, 넘는 경우는 DOOR-027의 시험으로 확인
- **출처:** REQ-1-A2, REQ-2-A2, REQ-7-A1, REQ-7-A3, REQ-7-A7, REQ-7-A10, REQ-8-A4, REQ-9-A7, REQ-9-A12, REQ-9-A15, REQ-9-A16, REQ-15-A1, REQ-17

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(Motor) == 'Stop' and not Press and not AutoClose` | `Motor == 'Stop'` | 조건부 증명 |

### DOOR-012 여는 동작 유지

**While** `Motor`의 직전 값이 Open이고 `LimOpen`이 거짓이고 `RunCount`의 직전 값이 300 미만인 동안, **If** `Press`가 발생하지 않으면, 개폐기 제어기는 `Beam`과 `Lock`이 각각 참이든 거짓이든 `Motor`를 Open으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 한 번 누르면 버튼을 떼어도 끝까지 열려야 한다. 감지되어 다시 열리는 문도 끝까지 열려야 한다
- **검증:** 시험: 닫힌 문을 열 때 버튼을 떼거나 계속 눌러도, lim_close가 여러 주기 1로 남아도, beam_blocked가 0이든 1이든 motor=1을 유지. 여는 중에 lock_sw가 1이 되어도 같음
- **출처:** REQ-1, REQ-4, REQ-5, REQ-8-A4, REQ-9-A4, REQ-9-A7, REQ-9-A13, REQ-9-A15, REQ-9-A16

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(Motor) == 'Open' and not LimOpen and pre(RunCount) < 300 and not Press` | `Motor == 'Open'` | 조건부 증명 |

### DOOR-013 닫는 동작 유지

**While** `Motor`의 직전 값이 Close이고 `LimClose`와 `Beam`이 모두 거짓이고 `RunCount`의 직전 값이 300 미만인 동안, **If** `Press`가 발생하지 않으면, 개폐기 제어기는 `Lock`이 참이든 거짓이든 `Motor`를 Close로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 한 번 누르면 버튼을 떼어도 끝까지 닫혀야 한다
- **검증:** 시험: 열린 문을 닫을 때 버튼을 떼거나 계속 눌러도, beam_blocked=0이면 lim_open이 여러 주기 1로 남아도 motor=2를 유지. 닫는 중에 lock_sw가 바뀌어도 같음
- **출처:** REQ-1, REQ-9-A7, REQ-9-A16

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(Motor) == 'Close' and not LimClose and not Beam and pre(RunCount) < 300 and not Press` | `Motor == 'Close'` | 조건부 증명 |

### DOOR-014 여는 방향 기억

**While** `Motor`가 Open인 동안, 개폐기 제어기는 `LastDir`을 Open으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 멈춘 뒤 반대 방향을 고르려면 직전 방향을 알아야 한다
- **검증:** 시험: 열리다 멈춘 뒤 다시 누르면 닫힌다
- **출처:** REQ-2-A1, REQ-9-A16

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Motor == 'Open'` | `LastDir == 'Open'` | 조건부 증명 |

### DOOR-015 닫는 방향 기억

**While** `Motor`가 Close인 동안, 개폐기 제어기는 `LastDir`을 Close로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 멈춘 뒤 반대 방향을 고르려면 직전 방향을 알아야 한다
- **검증:** 시험: lock_sw=0에서 닫히다 멈춘 뒤 다시 누르면 열린다
- **출처:** REQ-2-A1, REQ-9-A16

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Motor == 'Close'` | `LastDir == 'Close'` | 조건부 증명 |

### DOOR-016 정지 중 직전 방향 유지

**While** `Motor`가 Stop인 동안, 개폐기 제어기는 `LastDir`을 직전 값으로 유지해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 오래 멈춰 있어도 직전 방향을 잊지 않아야 한다
- **검증:** 시험: lock_sw=0에서 멈춘 뒤 오래 지나 눌러도 직전과 반대 방향으로 움직인다
- **출처:** REQ-2-A1, REQ-9-A16

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Motor == 'Stop'` | `LastDir == pre(LastDir)` | 조건부 증명 |

### DOOR-017 구동 주기 수 세기

**While** `Motor`가 Open이거나 Close이고 `Motor`의 직전 값이 Stop이거나 `Motor`와 같은 동안, 개폐기 제어기는 `RunCount`를 직전 값에 1을 더한 값으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 구동 제한 시간(DOOR-010)을 재려면 필요하다
- **검증:** 시험: DOOR-010의 시험으로 확인
- **출처:** REQ-3-A1, REQ-9-A16, REQ-15-A5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Motor != 'Stop' and (pre(Motor) == 'Stop' or pre(Motor) == Motor)` | `RunCount == pre(RunCount) + 1` | 조건부 증명 |

### DOOR-018 구동 주기 수 초기화

**While** `Motor`가 Stop인 동안, 개폐기 제어기는 `RunCount`를 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 구동할 때마다 제한 시간을 처음부터 재야 한다
- **검증:** 시험: 20초 구동하고 멈춘 뒤 다시 구동해도 300주기 동안 켜져 있음
- **출처:** REQ-3-A1, REQ-9-A16, REQ-15-A5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Motor == 'Stop'` | `RunCount == 0` | 조건부 증명 |

### DOOR-019 버튼 상태 기억

개폐기 제어기는 주기마다 `BtnPrev`를 `Btn`과 같은 값으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 누르고 있는 버튼을 한 번으로 치려면 직전 상태를 알아야 한다
- **검증:** 시험: 계속 누르고 있으면 한 번만 동작한다. 전원이 켜질 때 눌려 있던 버튼은 뗐다가 다시 눌러야 동작한다. 외출 잠금 때문에 열리지 않은 누름을 유지한 채 lock_sw가 0이 되어도 motor=0이고, 뗐다가 다시 누르면 motor=1. 고장을 푼 누름을 유지해도 그 누름으로는 움직이지 않고(자동으로 닫힐 때인 DOOR-027은 예외), 뗐다가 다시 누르면 평소대로 움직인다
- **출처:** REQ-1-A3, REQ-7-A9, REQ-9-A7, REQ-9-A15, REQ-9-A16, REQ-15-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `BtnPrev == Btn` | 증명됨 |

### DOOR-020 닫히는 중 감지되면 다시 열기

**While** `Motor`의 직전 값이 Close이고 `LimOpen`과 `LimClose`가 모두 거짓이고 `Press`가 발생하지 않은 동안, **When** `Beam`이 참이면, 개폐기 제어기는 `Lock`이 참이든 거짓이든 `Motor`를 Open으로 해야 한다

- **분류:** 안전 · 필수 · EARS 복합
- **근거:** 닫히는 문이 아래에 있는 사람이나 물건을 누르면 안 된다
- **검증:** 시험: 닫는 중간에 beam_blocked가 1이 된 바로 그 주기에 motor=1. 다음 주기에 0으로 돌아와도 lim_open이 1이 될 때까지 motor=1. 300주기 동안 닫힌 바로 다음 주기에 감지되어도 motor=1. lock_sw가 0일 때와 1일 때가 같음
- **출처:** REQ-4, REQ-4-A2, REQ-4-A12, REQ-4-A14, REQ-8-A4, REQ-9-A4, REQ-9-A13, REQ-9-A15, REQ-9-A16, REQ-15-A5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(Motor) == 'Close' and not LimOpen and not LimClose and not Press and Beam` | `Motor == 'Open'` | 조건부 증명 |

### DOOR-021 열린 끝에서 닫히기 시작하다 감지되면 정지

**While** `Motor`의 직전 값이 Close이고 `LimOpen`이 참인 동안, **When** `Beam`이 참이면, 개폐기 제어기는 `Motor`를 Stop으로 해야 한다

- **분류:** 안전 · 필수 · EARS 복합
- **근거:** 문이 아직 완전히 열린 위치에 있으므로 더 열 곳이 없고, 열면 끝에 닿은 문을 밀게 된다
- **검증:** 시험: 열린 문을 닫기 시작해 lim_open이 아직 1일 때 beam_blocked가 1이 된 바로 그 주기에 motor=0. 다시 누르거나 자동으로 닫힐 때(DOOR-027)까지 0
- **출처:** REQ-4, REQ-4-A5, REQ-4-A14, REQ-8-A4, REQ-9-A15, REQ-9-A16, REQ-15-A5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(Motor) == 'Close' and LimOpen and Beam` | `Motor == 'Stop'` | 조건부 증명 |

### DOOR-022 감지된 상태에서 닫으려 누르면 정지 유지

**While** `Beam`이 참인 동안, **When** `ClosePress`가 발생하면, 개폐기 제어기는 `Motor`를 Stop으로 해야 한다

- **분류:** 안전 · 필수 · EARS 복합
- **근거:** 문 아래에 무언가 있을 때 닫기 시작하면 안 된다
- **검증:** 시험: beam_blocked=1에서 열린 문, 그리고 열리다 중간에 멈춘 문을 각각 새로 누른 주기부터 motor=0. beam_blocked가 0이 된 뒤 10초 동안 누르지 않으면 0이고, 새로 누르면 motor=2. lock_sw=1에서도 같고, 이때는 닫히다 중간에 멈춘 문도 같음
- **출처:** REQ-6, REQ-4-A1, REQ-9-A6, REQ-9-A10, REQ-9-A15, REQ-9-A16

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Beam and ClosePress` | `Motor == 'Stop'` | 조건부 증명 |

### DOOR-023 감지된 상태에서 닫으려 누르면 경고음 1초 시작

**While** `Beam`이 참인 동안, **When** `ClosePress`가 발생하면, 개폐기 제어기는 `BuzzLeft`를 10으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 문이 움직이지 않는 까닭을 누른 사람에게 알린다
- **검증:** 시험: 새로 누른 주기부터 10주기 동안 buzzer=1, 11번째 주기에 0. 5번째 주기에 버튼을 뗐다가 6번째 주기에 다시 누르면 6번째부터 15번째까지 1이고 16번째에 0. lock_sw가 0일 때와 1일 때가 같음
- **출처:** REQ-6, REQ-4-A1, REQ-6-A1, REQ-9-A6, REQ-9-A9, REQ-9-A15, REQ-9-A16

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Beam and ClosePress` | `BuzzLeft == 10` | 조건부 증명 |

### DOOR-024 경고음 남은 시간 줄이기

**If** `BlockedOpen`과 `FaultPress`가 모두 발생하지 않고, `Beam`이 거짓이거나 `ClosePress`가 발생하지 않으면, 개폐기 제어기는 `BuzzLeft`를 직전 값이 1 이상이면 직전 값에서 1을 뺀 값으로, 아니면 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 경고음은 1초 뒤에 꺼져야 한다
- **검증:** 시험: 울리기 시작한 다음 주기에 beam_blocked가 0이 되거나 새로 눌러 문이 닫히기 시작해도 buzzer가 모두 합쳐 10주기 동안 1. 외출 잠금 때문에 울리기 시작한 뒤 lock_sw가 0이 되어도 같음
- **출처:** REQ-6, REQ-6-A1, REQ-4-A1, REQ-8-A2, REQ-8-A4, REQ-9-A6, REQ-9-A15, REQ-9-A16, REQ-16-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not (Beam and ClosePress) and not BlockedOpen and not FaultPress` | `BuzzLeft == (pre(BuzzLeft) - 1 if pre(BuzzLeft) >= 1 else 0)` | 조건부 증명 |

### DOOR-025 경고음 출력

개폐기 제어기는 주기마다 `Buzzer`를 `BuzzLeft`가 1 이상이거나 `WaitCount`가 3001 이상이면 참으로, 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 감지나 외출 잠금이나 고장 때문에 눌러도 움직이지 않은 뒤 1초와 자동으로 닫히기 전 5초 동안만 울려야 한다
- **검증:** 시험: DOOR-023과 DOOR-037과 DOOR-043의 시험으로 확인. ctrl_init 뒤와 닫히다 감지되어 다시 열리는 동안에는 buzzer=0. 완전히 열려 멈춘 주기를 1번째로 세어 3000번째까지 0, 3001번째부터 3050번째까지 1, 닫히기 시작하는 3051번째에 0
- **출처:** REQ-6, REQ-6-A1, REQ-4-A1, REQ-8, REQ-8-A1, REQ-8-A2, REQ-7-A1, REQ-7-A3, REQ-7-A7, REQ-7-A10, REQ-8-A4, REQ-9-A6, REQ-9-A12, REQ-9-A15, REQ-9-A16, REQ-16-A2, REQ-17, REQ-15-A2, REQ-15-A5, REQ-15-A7, REQ-15-A8

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `Buzzer == (BuzzLeft >= 1 or WaitCount >= 3001)` | 조건부 증명 |

### DOOR-026 방향을 바꾸면 구동 주기 수를 처음부터 세기

**While** `Motor`의 직전 값이 Close인 동안, **When** `Motor`가 Open이 되면, 개폐기 제어기는 `RunCount`를 1로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 닫히던 시간까지 이어서 재면 30초 제한에 먼저 걸려 문이 끝까지 열리지 못한다
- **검증:** 시험: 25초 닫히다 감지되면 감지된 주기부터 리밋과 누름 없이 300주기 동안 motor=1이고 301번째 주기에 0
- **출처:** REQ-4, REQ-4-A4, REQ-4-A14, REQ-3-A1, REQ-9-A16, REQ-15-A5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(Motor) == 'Close' and Motor == 'Open'` | `RunCount == 1` | 조건부 증명 |

### DOOR-027 열린 채 둔 문 자동으로 닫기

**While** `Motor`의 직전 값이 Stop이고 `LimOpen`이 참이고 `LimClose`와 `Beam`이 모두 거짓인 동안, **If** `WaitCount`의 직전 값이 3050 이상이고 `Press`가 발생하지 않으면, 개폐기 제어기는 `Lock`이 참이든 거짓이든 `Motor`를 Close로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 사람이 잊고 가도 문이 계속 열려 있지 않아야 한다
- **검증:** 시험: 여는 중 lim_open이 1이 되어 멈춘 주기를 1번째로 세어 누름과 감지 없이 3050번째까지 motor=0, 3051번째에 2. ctrl_init 뒤 처음부터 lim_open=1이면 첫 주기를 1번째로 세어 같음. 자동으로 닫히다 감지되어 끝까지 다시 열린 뒤에도 같음. 1번째 주기 전부터 btn이 계속 1이어도 같음. lock_sw가 0일 때와 1일 때가 같음
- **출처:** REQ-7, REQ-8, REQ-8-A1, REQ-7-A1, REQ-7-A4, REQ-7-A5, REQ-7-A7, REQ-7-A3, REQ-7-A9, REQ-8-A4, REQ-9-A4, REQ-9-A15, REQ-9-A16, REQ-17, REQ-15-A2, REQ-15-A5, REQ-15-A7, REQ-15-A8

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(Motor) == 'Stop' and LimOpen and not LimClose and not Beam and pre(WaitCount) >= 3050 and not Press` | `Motor == 'Close'` | 조건부 증명 |

### DOOR-028 닫히기 전 경고음이 울리는 중에 누르면 열어 두기

**When** `CancelPress`가 발생하면, 개폐기 제어기는 `Beam`과 `Lock`이 각각 참이든 거짓이든 `Motor`를 Stop으로 해야 한다

- **분류:** 안전 · 필수 · EARS 이벤트
- **근거:** 경고음을 듣고 누른 사람은 문을 열어 두려는 것이다
- **검증:** 시험: 완전히 열려 멈춘 주기를 1번째로 세어 3002번째, 3025번째, 3051번째 주기에 각각 새로 누르면 그 주기에 motor=0, buzzer=0. 같은 주기에 beam_blocked가 1이 되거나 lim_open이 0이 되어도 같음. lock_sw가 0일 때와 1일 때가 같음
- **출처:** REQ-8-A2, REQ-7-A3, REQ-8-A4, REQ-9-A5, REQ-9-A15, REQ-9-A16

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CancelPress` | `Motor == 'Stop'` | 조건부 증명 |

### DOOR-029 자동 닫힘을 기다린 시간 세기

**While** `Waiting`인 동안, **If** `CancelPress`가 발생하지 않으면, 개폐기 제어기는 `WaitCount`를 직전 값에 1을 더한 값으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 완전히 열린 채 지난 시간을 알아야 한다
- **검증:** 시험: DOOR-025와 DOOR-027의 시험으로 확인. 완전히 열린 채 고장 난 문의 고장이 풀리면, 풀린 주기를 1번째로 세어 3051번째 주기에 motor=2
- **출처:** REQ-7, REQ-8-A1, REQ-7-A3, REQ-7-A7, REQ-7-A4, REQ-8-A2, REQ-8-A4, REQ-9-A15, REQ-9-A16, REQ-17, REQ-15-A2, REQ-15-A1, REQ-15-A5, REQ-15-A7, REQ-15-A8, REQ-15-A11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Waiting and not CancelPress` | `WaitCount == pre(WaitCount) + 1` | 조건부 증명 |

### DOOR-030 취소하면 누른 때부터 다시 기다리기

**While** `Waiting`인 동안, **When** `CancelPress`가 발생하면, 개폐기 제어기는 `WaitCount`를 1로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 누른 때부터 5분을 처음부터 다시 재야 한다
- **검증:** 시험: 경고음이 울리는 중에 누른 주기를 1번째로 세어 3000번째까지 buzzer=0, 3001번째부터 3050번째까지 1, 3051번째에 motor=2. lock_sw가 0일 때와 1일 때가 같음
- **출처:** REQ-8-A2, REQ-8-A4, REQ-9-A5, REQ-9-A15, REQ-9-A16, REQ-17, REQ-15-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Waiting and CancelPress` | `WaitCount == 1` | 조건부 증명 |

### DOOR-031 기다릴 수 없으면 기다린 시간 지우기

**If** `Waiting`이 아니면, 개폐기 제어기는 `WaitCount`를 0으로 해야 한다

- **분류:** 안전 · 필수 · EARS 이상 상황
- **근거:** 무언가 감지되거나 문이 완전히 열려 있지 않거나 고장 상태이면 자동으로 닫을 시간을 재면 안 된다
- **검증:** 시험: 조용히 기다리는 중과 경고음이 울리는 중에 각각 한 주기만 beam_blocked=1이면 그 주기에 motor=0, buzzer=0이고, 0이 된 주기를 1번째로 세어 3051번째에 motor=2. lim_open이 한 주기 0이 된 경우와 lim_close가 한 주기 1이 된 경우도 같음. 다 열린 뒤 lim_open이 0이 되어 돌아오지 않으면 4000주기 동안 motor=0, buzzer=0. lim_open=1인 채 고장 난 문도 고장을 풀지 않으면 4000주기 동안 같음
- **출처:** REQ-7, REQ-7-A3, REQ-7-A4, REQ-7-A6, REQ-8-A2, REQ-7-A10, REQ-8-A4, REQ-9-A12, REQ-9-A16, REQ-15-A5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not Waiting` | `WaitCount == 0` | 조건부 증명 |

### DOOR-035 외출 잠금 중에는 중간에 멈춘 문을 늘 닫기

**While** `Motor`의 직전 값이 Stop이고 `Fault`의 직전 값이 거짓이고 `LimOpen`과 `LimClose`와 `Beam`이 모두 거짓이고 `Lock`이 참인 동안, **When** `Press`가 발생하고 그 누름이 `CancelPress`가 아니면, 개폐기 제어기는 `LastDir`의 직전 값이 무엇이든 `Motor`를 Close로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 외출 잠금 중에는 문을 열 수 없으므로 중간에 멈춘 문을 닫을 길이 있어야 한다
- **검증:** 시험: lock_sw=1, beam_blocked=0에서 닫히다 멈춘 문, 열리다 멈춘 문, ctrl_init 뒤 중간에 있는 문을 각각 새로 누른 주기에 motor=2. 멈춘 뒤에 lock_sw가 1이 된 경우와 누른 주기에 lock_sw가 1이 된 경우도 같음
- **출처:** REQ-9-A2, REQ-9-A3, REQ-9-A7, REQ-9-A9, REQ-9-A10, REQ-9-A13, REQ-9-A15, REQ-16, REQ-15-A6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(Motor) == 'Stop' and not pre(Fault) and not LimOpen and not LimClose and not Beam and Lock and Press and not CancelPress` | `Motor == 'Close'` | 조건부 증명 |

### DOOR-036 외출 잠금 중에는 닫힌 문을 버튼으로 열지 않기

**When** `BlockedOpen`이 발생하면, 개폐기 제어기는 `Motor`를 Stop으로 해야 한다

- **분류:** 보안 · 필수 · EARS 이벤트
- **근거:** 집이 빈 동안 남이 리모컨을 쓰거나 버튼이 잘못 눌려 문이 열리면 안 된다
- **검증:** 시험: lim_close=1, lim_open=0, lock_sw=1에서 새로 누른 주기부터 motor=0이고 되풀이해 눌러도 0. 누른 주기에 lock_sw가 1이 된 경우와 ctrl_init 뒤 첫 주기부터 lock_sw=1인 경우도 같음. 막 열리다 눌러 세워 lim_close가 아직 1인 문도 같음. beam_blocked가 1이어도 같음. lock_sw가 0이 된 뒤에도 새로 누르기 전에는 0
- **출처:** REQ-9, REQ-9-A2, REQ-9-A7, REQ-9-A9, REQ-9-A3, REQ-9-A11, REQ-9-A15

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `BlockedOpen` | `Motor == 'Stop'` | 조건부 증명 |

### DOOR-037 외출 잠금 때문에 열리지 않으면 경고음 1초 시작

**When** `BlockedOpen`이 발생하면, 개폐기 제어기는 `BuzzLeft`를 10으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 문이 고장 난 것이 아님을 누른 사람에게 알린다
- **검증:** 시험: lim_close=1, lim_open=0, lock_sw=1에서 새로 누른 주기부터 10주기 동안 buzzer=1, 11번째 주기에 0. 5번째 주기에 버튼을 뗐다가 6번째 주기에 다시 누르면 15번째까지 1이고 16번째에 0
- **출처:** REQ-9-A6, REQ-9-A9, REQ-9-A11, REQ-9-A15

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `BlockedOpen` | `BuzzLeft == 10` | 조건부 증명 |

### DOOR-038 한 방향으로 30초를 다 돌면 고장

**If** `Overrun`이면, 개폐기 제어기는 `Fault`를 참으로 해야 한다

- **분류:** 안전 · 필수 · EARS 이상 상황
- **근거:** 걸린 문을 모터가 되풀이해서 밀면 모터가 타 버린다
- **검증:** 시험: 리밋과 누름과 감지 없이 여는 방향과 닫는 방향으로 각각 구동하면 300주기 동안 fault_led=0, 301번째 주기에 motor=0, fault_led=1. 301번째 주기에 가던 쪽 리밋이 1이 되거나 새로 누르면 motor=0, fault_led=0. 닫다가 301번째 주기에 beam_blocked=1이면 lim_open=0일 때 motor=1, fault_led=0이고 lim_open=1일 때 motor=0, fault_led=1. 버튼을 처음부터 계속 누르고 있어도 301번째 주기에 fault_led=1
- **출처:** REQ-15, REQ-7-A6, REQ-15-A2, REQ-15-A4, REQ-15-A5, REQ-15-A11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Overrun` | `Fault` | 조건부 증명 |

### DOOR-039 고장 상태에서는 모터 정지

**While** `Motor`의 직전 값이 Stop이고 `Fault`의 직전 값이 참인 동안, 개폐기 제어기는 버튼을 누르든 누르지 않든 `Motor`를 Stop으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 고장 난 문이 조치하기 전에 움직이면 모터가 상하거나 사람이 다친다
- **검증:** 시험: 여는 중과 닫는 중에 각각 난 고장 상태에서, 리밋과 beam_blocked와 lock_sw를 어떻게 바꾸고 짧게 여러 번 눌러도 motor=0
- **출처:** REQ-16, REQ-7-A6, REQ-15-A1, REQ-15-A2, REQ-16-A1, REQ-15-A5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(Motor) == 'Stop' and pre(Fault)` | `Motor == 'Stop'` | 조건부 증명 |

### DOOR-040 5초 동안 누르고 있으면 고장 풀기

**When** `FaultClear`이면, 개폐기 제어기는 `Fault`를 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 전원을 껐다 켜지 않고도 조치를 마친 문을 다시 쓸 수 있어야 한다
- **검증:** 시험: 고장 상태에서 버튼을 새로 누른 주기를 1번째로 세어 계속 누르고 있으면 50번째까지 fault_led=1, 51번째에 0이고 motor는 계속 0. 그대로 100주기를 더 눌러도 motor=0이고, 뗐다가 다시 누르면 평소대로 움직인다. lock_sw나 beam_blocked가 1이어도 같은 때에 풀림
- **출처:** REQ-15-A1, REQ-15-A2, REQ-15-A5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `FaultClear` | `not Fault` | 조건부 증명 |

### DOOR-041 고장 상태 유지

**If** `Overrun`도 `FaultClear`도 아니면, 개폐기 제어기는 `Fault`를 직전 값으로 유지해야 한다

- **분류:** 안전 · 필수 · EARS 이상 상황
- **근거:** 고장은 사람이 풀기 전에 저절로 풀리면 안 되고 까닭 없이 생겨서도 안 된다
- **검증:** 시험: 고장 상태에서 누르지 않고 4000주기를 지나거나, 짧게 되풀이해 누르거나, lim_open, lim_close, beam_blocked, lock_sw를 바꿔도 fault_led=1. ctrl_init 뒤에는 fault_led=0
- **출처:** REQ-15, REQ-15-A1, REQ-15-A2, REQ-15-A5, REQ-15-A8, REQ-15-A11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not Overrun and not FaultClear` | `Fault == pre(Fault)` | 조건부 증명 |

### DOOR-042 고장 램프 출력

개폐기 제어기는 주기마다 `FaultLamp`를 `Fault`가 참이면 참으로, 거짓이면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 고장 난 것을 사람이 눈으로 알아볼 수 있어야 한다
- **검증:** 시험: DOOR-038과 DOOR-040과 DOOR-041의 시험으로 확인. 고장이 아닐 때 lim_open과 lim_close가 모두 1이어도 fault_led=0
- **출처:** REQ-15, REQ-15-A1, REQ-15-A5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `FaultLamp == Fault` | 조건부 증명 |

### DOOR-043 고장 상태에서 누르면 경고음 1초 시작

**When** `FaultPress`가 발생하면, 개폐기 제어기는 `BuzzLeft`를 10으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 고장 램프가 보이지 않는 곳에서도 누름이 전해졌음을 알 수 있어야 한다
- **검증:** 시험: 고장 상태에서 새로 누른 주기부터 10주기 동안 buzzer=1, 11번째 주기부터 0. 짧게 눌러도, 51주기 넘게 누르고 있어도 같음
- **출처:** REQ-16-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `FaultPress` | `BuzzLeft == 10` | 조건부 증명 |

### DOOR-044 고장을 푸는 누름 세기 시작

**When** `FaultPress`가 발생하면, 개폐기 제어기는 `HoldCount`를 1로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 고장 난 뒤에 새로 누른 때부터 5초를 재야 한다
- **검증:** 시험: DOOR-040의 시험으로 확인. 40주기 동안 눌렀다가 떼고 다시 누르면, 다시 누른 주기를 1번째로 세어 51번째에 풀림
- **출처:** REQ-15-A1, REQ-15-A11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `FaultPress` | `HoldCount == 1` | 증명됨 |

### DOOR-045 고장을 푸는 누름 이어서 세기

**While** `Fault`의 직전 값과 `Btn`이 모두 참이고 `HoldCount`의 직전 값이 1 이상이고 50 미만인 동안, **If** `Press`가 발생하지 않으면, 개폐기 제어기는 `HoldCount`를 직전 값에 1을 더한 값으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 버튼을 누르고 있는 시간을 알아야 한다
- **검증:** 시험: DOOR-040의 시험으로 확인
- **출처:** REQ-15-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(Fault) and Btn and pre(HoldCount) >= 1 and pre(HoldCount) < 50 and not Press` | `HoldCount == pre(HoldCount) + 1` | 증명됨 |

### DOOR-046 고장을 푸는 누름이 아니면 세지 않기

**If** `FaultPress`가 발생하지 않고, `Fault`의 직전 값이나 `Btn`이 거짓이거나 `HoldCount`의 직전 값이 0이거나 50 이상이면, 개폐기 제어기는 `HoldCount`를 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 5초가 되기 전에 떼면 고장이 풀리지 않아야 한다
- **검증:** 시험: 고장 상태에서 새로 눌러 50번째 주기까지 누르고 51번째 주기에 떼면 fault_led=1로 남음. 30주기 누르고 한 주기 뗐다가 30주기를 더 눌러도 1. 고장이 나기 전부터 누르고 있던 버튼은 고장 뒤 200주기를 더 눌러도 1이고, 뗐다가 새로 눌러 51번째 주기에 0
- **출처:** REQ-15-A1, REQ-15-A11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not FaultPress and (not pre(Fault) or not Btn or pre(HoldCount) == 0 or pre(HoldCount) >= 50)` | `HoldCount == 0` | 증명됨 |

## 증명된 성질

| ID | 성질 | 식 | 판정 |
|---|---|---|---|
| DOOR-P1 | 고장 상태도 아니고 두 리밋이 함께 들어온 고장이 아니고 감지된 것도 없고 자동으로 닫히기 전 경고음이 직전 주기에 울리고 있지 않았으면, 외출 잠금이 켜진 채 닫힘 리밋이 들어온 때 말고는 멈춘 문은 어디에 있든 한 번 새로 누르면 움직이기 시작한다 | `implies(pre(Motor) == 'Stop' and not pre(Fault) and Press and not (LimOpen and LimClose) and not Beam and not (Lock and LimClose) and pre(WaitCount) <= 3000, Motor != 'Stop')` | 증명됨 (1단계 귀납) |
| DOOR-P2 | 새로 누른 주기에는 움직이던 문이 그 방향으로 더 구동되지 않고 곧바로 반대로 돌지도 않는다 | `implies(Press and pre(Motor) != 'Stop', Motor != 'Open' and Motor != 'Close')` | 증명됨 (1단계 귀납) |
| DOOR-P3 | 문이 이미 있는 끝 쪽으로는 모터를 구동하지 않는다 | `not (Motor == 'Open' and LimOpen) and not (Motor == 'Close' and LimClose)` | 증명됨 (1단계 귀납) |
| DOOR-P4 | 모터는 한 방향으로 쉬지 않고 300주기(30초)를 넘게 구동되지 않는다 | `RunCount <= 300` | 증명됨 (2단계 귀납) |
| DOOR-P5 | 새로 누르지 않았는데 멈춘 문이 움직이기 시작하는 것은, 완전히 열린 문이 기다리는 5분과 경고음 5초를 모두 채우고 경고음이 울리던 끝에 닫히는 때뿐이다 | `implies(pre(Motor) == 'Stop' and Motor != 'Stop' and not Press, Motor == 'Close' and LimOpen and pre(Buzzer) and pre(WaitCount) >= 3050)` | 증명됨 (2단계 귀납) |
| DOOR-P6 | 모터는 여는 방향에서 닫는 방향으로 정지 없이 바로 바뀌지 않고 닫는 방향에서 여는 방향으로는 무언가 감지된 주기에만 바로 바뀐다 | `not (pre(Motor) == 'Open' and Motor == 'Close') and implies(pre(Motor) == 'Close' and Motor == 'Open', Beam)` | 증명됨 (1단계 귀납) |
| DOOR-P7 | 외출 잠금이 꺼져 있을 때 닫는 방향으로 구동하다 멈춘 문은 열림 리밋이 들어와 있지 않으면 다음에 구동할 때 닫는 방향으로 구동하지 않는다 | `implies(pre(Motor) == 'Stop' and pre(LastDir) == 'Close' and not LimOpen and not Lock, Motor != 'Close')` | 증명됨 (1단계 귀납) |
| DOOR-P8 | 무언가 감지된 주기에는 모터를 닫는 방향으로 구동하지 않는다 | `implies(Beam, Motor != 'Close')` | 증명됨 (1단계 귀납) |
| DOOR-P9 | 열리던 문은 새로 누르거나 열림 리밋이 들어오거나 30초 제한에 걸린 때가 아니면 감지되어도 계속 열린다 | `implies(pre(Motor) == 'Open' and Motor != 'Open', Press or LimOpen or pre(RunCount) >= 300)` | 증명됨 (1단계 귀납) |
| DOOR-P10 | 두 리밋이 함께 들어온 고장이 아닌데 멈춘 문을 새로 눌러도 움직이지 않으면 그 주기에 경고음이 울리거나 울리던 경고음이 그친다 | `implies(pre(Motor) == 'Stop' and Press and Motor == 'Stop' and not (LimOpen and LimClose), Buzzer != pre(Buzzer) or BuzzLeft >= 1)` | 증명됨 (2단계 귀납) |
| DOOR-P11 | 자동으로 닫으려고 기다리는 시간은 3050주기(5분 5초)를 넘지 않는다 | `WaitCount <= 3050` | 증명됨 (2단계 귀납) |
| DOOR-P12 | 완전히 열린 문이 감지된 것도 누름도 두 리밋이 함께 들어온 것도 고장 상태도 없이 멈춰 있으면, 닫히기 시작하거나 기다린 시간이 늘어난다 | `implies(LimOpen and not LimClose and not Beam and not Press and pre(Motor) == 'Stop' and not pre(Fault), Motor == 'Close' or WaitCount > pre(WaitCount))` | 증명됨 (1단계 귀납) |
| DOOR-P13 | 자동으로 닫히기 전 경고음이 울리던 중에 새로 누르면, 감지되었든 아니든, 열림 리밋이 풀렸든 아니든 문은 멈춰 있고 경고음이 그친다. 감지나 외출 잠금이나 고장 때문에 울린 1초 경고음이 남아 있는 동안에는 기다린 시간과 그 남은 시간의 합이 10주기를 넘지 않는다 | `implies(Press and pre(WaitCount) >= 3001, Motor == 'Stop' and not Buzzer) and implies(BuzzLeft >= 1, WaitCount + BuzzLeft <= 10)` | 증명됨 (2단계 귀납) |
| DOOR-P14 | 기다린 시간이 3001주기 이상인 주기에는 늘 경고음이 울리고, 기다린 시간은 한 주기에 1을 넘게 늘지 않는다 | `implies(WaitCount >= 3001, Buzzer) and WaitCount <= pre(WaitCount) + 1` | 증명됨 (1단계 귀납) |
| DOOR-P16 | 외출 잠금이 켜져 있는 주기에 문이 열리기 시작하는 것은, 닫히던 문이 감지되어 다시 열리는 때뿐이다 | `implies(Lock and Motor == 'Open' and pre(Motor) != 'Open', pre(Motor) == 'Close' and Beam)` | 증명됨 (1단계 귀납) |
| DOOR-P17 | 움직이던 문이 누르지도 않았고 가던 쪽 끝에 닿지도 않았고 열린 끝에서 감지된 것도 아닌데 멈추면 그 주기에 고장 램프가 켜진다. 켜진 램프는 버튼을 누르고 있지 않으면 꺼지지 않는다. 램프는 고장 상태일 때만 그리고 그때는 늘 켜져 있으며, 켜져 있는 동안 모터는 정지이다 | `iff(FaultLamp, Fault) and implies(FaultLamp, Motor == 'Stop') and implies(pre(Motor) != 'Stop' and Motor == 'Stop' and not Press and not (pre(Motor) == 'Open' and LimOpen) and not (pre(Motor) == 'Close' and LimClose) and not (LimOpen and Beam), FaultLamp) and implies(pre(FaultLamp) and not Btn, FaultLamp)` | 증명됨 (2단계 귀납) |
| DOOR-P18 | 고장 램프가 켜져 있는 주기에는 모터가 정지이고, 다음 주기에도 움직이지 않는다. 램프는 버튼을 5초(50주기) 이상 누르고 이번 주기에도 누르고 있을 때만 꺼진다. 누른 주기 수는 버튼을 떼면 0이 되고 한 주기에 1을 넘게 늘지 않는다 | `implies(FaultLamp, Motor == 'Stop') and implies(pre(FaultLamp), Motor == 'Stop') and implies(pre(FaultLamp) and not FaultLamp, Btn and pre(HoldCount) >= 50) and implies(not Btn, HoldCount == 0) and HoldCount <= pre(HoldCount) + 1` | 증명됨 (2단계 귀납) |
| DOOR-P19 | 누르지 않았는데 멈춘 문이 닫히기 시작하는 것은 기다린 시간이 5분 5초(3050주기) 이상일 때뿐이고, 1초 경고음이 아닌 경고음은 기다린 시간이 5분을 넘은 때(3001주기부터)에만 울린다. 기다린 시간은 한 주기에 1을 넘게 늘지 않고, 문이 완전히 열려 있지 않으면 0이다 | `implies(pre(Motor) == 'Stop' and Motor == 'Close' and not Press, pre(WaitCount) >= 3050) and implies(Buzzer and BuzzLeft == 0, WaitCount >= 3001) and WaitCount <= pre(WaitCount) + 1 and implies(not LimOpen, WaitCount == 0)` | 증명됨 (1단계 귀납) |
| DOOR-P20 | 고장 상태에서 새로 누른 버튼을 계속 누르고 있으면 누른 주기 수가 늘거나 고장이 풀린다. 누른 주기 수는 50을 넘지 않는다 | `implies(pre(Fault) and Btn and (pre(HoldCount) >= 1 or Press), HoldCount > pre(HoldCount) or not Fault) and HoldCount <= 50` | 증명됨 (2단계 귀납) |

## 확인한 상황

솔버가 조건마다 경계의 안팎을 골라 사람에게 보여 준 예입니다. 빌드할 때마다 계약이 지금도 같은 결과를 내는지 다시 증명합니다.

| ID | 상황 | 결과 | 사람 확인 |
|---|---|---|---|
| DOOR-S1 | 감지된 것 없음, 열린 문이 29.9초째 닫히는 중, 열림 리밋이 아직 들어와 있고 버튼은 떼어져 있음 → 계속 닫힌다 (`Beam`=거짓, `Btn`=거짓, `LimOpen`=참, `LimClose`=거짓, `pre(Motor)`=Close, `pre(RunCount)`=299) | `Motor`=Close, `BtnPrev`=거짓, `LastDir`=Close, `RunCount`=300 | 확인 필요 |
| DOOR-S2 | 닫힌 문이 29.9초째 열리는 중, 닫힘 리밋이 아직 들어와 있고 버튼을 계속 누르고 있음 → 계속 열린다 (`Btn`=참, `pre(BtnPrev)`=참, `LimOpen`=거짓, `LimClose`=참, `pre(Motor)`=Open, `pre(RunCount)`=299) | `Motor`=Open, `LastDir`=Open, `RunCount`=300 | 확인 필요 |
| DOOR-S3 | 두 리밋이 함께 들어옴 → 움직이던 중이든 눌렀든 정지한다 (`LimOpen`=참, `LimClose`=참) | `Motor`=Stop | 확인 필요 |
| DOOR-S4 | 닫힌 문이 막 열리기 시작해 닫힘 리밋이 아직 들어와 있고 버튼은 떼어져 있음 → 계속 열린다 (`Btn`=거짓, `LimOpen`=거짓, `LimClose`=참, `pre(Motor)`=Open, `pre(RunCount)`=1) | `Motor`=Open | 승인 · 담당자 · 2026-12-24 |
| DOOR-S5 | 감지된 것 없음, 열린 문이 막 닫히기 시작해 열림 리밋이 아직 들어와 있고 버튼을 계속 누르고 있음 → 계속 닫힌다 (`Beam`=거짓, `Btn`=참, `pre(BtnPrev)`=참, `LimOpen`=참, `LimClose`=거짓, `pre(Motor)`=Close, `pre(RunCount)`=1) | `Motor`=Close | 승인 · 담당자 · 2026-12-24 |
| DOOR-S6 | 30초째 열리는 중 끝 신호가 오지 않음 → 정지한다 (`pre(Motor)`=Open, `pre(RunCount)`=300) | `Motor`=Stop, `RunCount`=0, `LastDir`=Open | 확인 필요 |
| DOOR-S7 | 감지된 것 없음, 30초째 닫히는 중 끝 신호가 오지 않음 → 정지한다 (`Beam`=거짓, `pre(Motor)`=Close, `pre(RunCount)`=300) | `Motor`=Stop, `RunCount`=0, `LastDir`=Close | 확인 필요 |
| DOOR-S8 | 닫힌 채 멈춘 문, 버튼이 떼어져 있음 → 멈춰 있다 (`Btn`=거짓, `pre(BtnPrev)`=거짓, `LimOpen`=거짓, `LimClose`=참, `pre(Motor)`=Stop) | `Motor`=Stop, `RunCount`=0 | 승인 · 담당자 · 2026-12-24 |
| DOOR-S9 | 닫힌 채 멈춘 문, 앞서 누른 버튼을 계속 누르고 있음 → 멈춰 있다 (`Btn`=참, `pre(BtnPrev)`=참, `LimOpen`=거짓, `LimClose`=참, `pre(Motor)`=Stop) | `Motor`=Stop | 승인 · 담당자 · 2026-12-24 |
| DOOR-S10 | 고장 상태가 아님, 외출 잠금 꺼짐, 닫힌 채 멈춘 문, 버튼을 새로 누름, 자동으로 닫으려고 기다리던 중이 아님 → 열리기 시작한다 (`pre(Fault)`=거짓, `Lock`=거짓, `pre(WaitCount)`=0, `Btn`=참, `pre(BtnPrev)`=거짓, `pre(RunCount)`=0, `LimOpen`=거짓, `LimClose`=참, `pre(Motor)`=Stop) | `Motor`=Open, `LastDir`=Open, `RunCount`=1 | 승인 · 담당자 · 2026-12-24 |
| DOOR-S11 | 열린 채 멈춘 문, 버튼이 떼어져 있음, 자동으로 닫으려고 기다린 지 10초째 → 멈춰 있다 (`pre(WaitCount)`=100, `Btn`=거짓, `pre(BtnPrev)`=거짓, `LimOpen`=참, `LimClose`=거짓, `pre(Motor)`=Stop) | `Motor`=Stop, `RunCount`=0 | 승인 · 담당자 · 2026-12-24 |
| DOOR-S12 | 열린 채 멈춘 문, 앞서 누른 버튼을 계속 누르고 있음, 자동으로 닫으려고 기다린 지 10초째 → 멈춰 있다 (`pre(WaitCount)`=100, `Btn`=참, `pre(BtnPrev)`=참, `LimOpen`=참, `LimClose`=거짓, `pre(Motor)`=Stop) | `Motor`=Stop | 승인 · 담당자 · 2026-12-24 |
| DOOR-S13 | 감지된 것 없음, 열린 채 멈춘 문, 버튼을 새로 누름, 자동으로 닫으려고 기다린 지 10초째 → 닫히기 시작한다 (`pre(WaitCount)`=100, `Beam`=거짓, `Btn`=참, `pre(BtnPrev)`=거짓, `pre(RunCount)`=0, `LimOpen`=참, `LimClose`=거짓, `pre(Motor)`=Stop) | `Motor`=Close, `LastDir`=Close, `RunCount`=1 | 승인 · 담당자 · 2026-12-24 |
| DOOR-S14 | 열리다 중간에 멈춘 문, 버튼이 떼어져 있음 → 멈춰 있다 (`Btn`=거짓, `pre(BtnPrev)`=거짓, `LimOpen`=거짓, `LimClose`=거짓, `pre(Motor)`=Stop, `pre(LastDir)`=Open) | `Motor`=Stop, `LastDir`=Open, `RunCount`=0 | 승인 · 담당자 · 2026-12-24 |
| DOOR-S15 | 열리다 중간에 멈춘 문, 앞서 누른 버튼을 계속 누르고 있음 → 멈춰 있다 (`Btn`=참, `pre(BtnPrev)`=참, `LimOpen`=거짓, `LimClose`=거짓, `pre(Motor)`=Stop, `pre(LastDir)`=Open) | `Motor`=Stop, `LastDir`=Open | 승인 · 담당자 · 2026-12-24 |
| DOOR-S16 | 고장 상태가 아님, 감지된 것 없음, 열리다 중간에 멈춘 문, 버튼을 새로 누름, 자동으로 닫으려고 기다리던 중이 아님 → 닫히기 시작한다 (`pre(Fault)`=거짓, `pre(WaitCount)`=0, `Beam`=거짓, `Btn`=참, `pre(BtnPrev)`=거짓, `pre(RunCount)`=0, `LimOpen`=거짓, `LimClose`=거짓, `pre(Motor)`=Stop, `pre(LastDir)`=Open) | `Motor`=Close, `LastDir`=Close, `RunCount`=1 | 승인 · 담당자 · 2026-12-24 |
| DOOR-S17 | 닫히다 중간에 멈춘 문, 버튼이 떼어져 있음 → 멈춰 있다 (`Btn`=거짓, `pre(BtnPrev)`=거짓, `LimOpen`=거짓, `LimClose`=거짓, `pre(Motor)`=Stop, `pre(LastDir)`=Close) | `Motor`=Stop, `LastDir`=Close, `RunCount`=0 | 승인 · 담당자 · 2026-12-24 |
| DOOR-S18 | 닫히다 중간에 멈춘 문, 앞서 누른 버튼을 계속 누르고 있음 → 멈춰 있다 (`Btn`=참, `pre(BtnPrev)`=참, `LimOpen`=거짓, `LimClose`=거짓, `pre(Motor)`=Stop, `pre(LastDir)`=Close) | `Motor`=Stop, `LastDir`=Close | 승인 · 담당자 · 2026-12-24 |
| DOOR-S19 | 고장 상태가 아님, 외출 잠금 꺼짐, 닫히다 중간에 멈춘 문, 버튼을 새로 누름, 자동으로 닫으려고 기다리던 중이 아님 → 열리기 시작한다 (`pre(Fault)`=거짓, `Lock`=거짓, `pre(WaitCount)`=0, `Btn`=참, `pre(BtnPrev)`=거짓, `pre(RunCount)`=0, `LimOpen`=거짓, `LimClose`=거짓, `pre(Motor)`=Stop, `pre(LastDir)`=Close) | `Motor`=Open, `LastDir`=Open, `RunCount`=1 | 승인 · 담당자 · 2026-12-24 |
| DOOR-S20 | 전원이 켜진 뒤 움직인 적 없이 중간에 있는 문, 버튼이 떼어져 있음 → 멈춰 있다 (`Btn`=거짓, `pre(BtnPrev)`=거짓, `LimOpen`=거짓, `LimClose`=거짓, `pre(Motor)`=Stop, `pre(LastDir)`=None) | `Motor`=Stop, `LastDir`=None, `RunCount`=0 | 승인 · 담당자 · 2026-12-24 |
| DOOR-S21 | 전원이 켜진 뒤 움직인 적 없이 중간에 있는 문, 앞서 누른 버튼을 계속 누르고 있음 → 멈춰 있다 (`Btn`=참, `pre(BtnPrev)`=참, `LimOpen`=거짓, `LimClose`=거짓, `pre(Motor)`=Stop, `pre(LastDir)`=None) | `Motor`=Stop, `LastDir`=None | 승인 · 담당자 · 2026-12-24 |
| DOOR-S22 | 고장 상태가 아님, 외출 잠금 꺼짐, 전원이 켜진 뒤 움직인 적 없이 중간에 있는 문, 버튼을 새로 누름, 자동으로 닫으려고 기다리던 중이 아님 → 열리기 시작한다 (`pre(Fault)`=거짓, `Lock`=거짓, `pre(WaitCount)`=0, `Btn`=참, `pre(BtnPrev)`=거짓, `pre(RunCount)`=0, `LimOpen`=거짓, `LimClose`=거짓, `pre(Motor)`=Stop, `pre(LastDir)`=None) | `Motor`=Open, `LastDir`=Open, `RunCount`=1 | 승인 · 담당자 · 2026-12-24 |
| DOOR-S23 | 열리는 중간에 버튼을 새로 누름 → 바로 정지한다 (`Btn`=참, `pre(BtnPrev)`=거짓, `LimOpen`=거짓, `LimClose`=거짓, `pre(Motor)`=Open, `pre(RunCount)`=50) | `Motor`=Stop, `LastDir`=Open, `RunCount`=0 | 승인 · 담당자 · 2026-12-24 |
| DOOR-S24 | 열리는 중에 그 방향의 끝 리밋이 들어옴, 누르지 않음 → 바로 정지한다 (`Btn`=거짓, `pre(Motor)`=Open, `pre(RunCount)`=50, `LimOpen`=참, `LimClose`=거짓) | `Motor`=Stop, `LastDir`=Open | 승인 · 담당자 · 2026-12-24 |
| DOOR-S25 | 열리는 중에 누름과 끝 도달이 같은 주기에 겹침 → 정지만 한다 (`Btn`=참, `pre(BtnPrev)`=거짓, `pre(Motor)`=Open, `pre(RunCount)`=50, `LimOpen`=참, `LimClose`=거짓) | `Motor`=Stop, `LastDir`=Open | 승인 · 담당자 · 2026-12-24 |
| DOOR-S26 | 열리는 중간, 29.9초 구동, 버튼 떼어져 있음 → 한 주기 더 열린다 (`Btn`=거짓, `LimOpen`=거짓, `LimClose`=거짓, `pre(Motor)`=Open, `pre(RunCount)`=299) | `Motor`=Open, `LastDir`=Open, `RunCount`=300 | 확인 필요 |
| DOOR-S27 | 닫히는 중간에 버튼을 새로 누름 → 바로 정지한다 (`Btn`=참, `pre(BtnPrev)`=거짓, `LimOpen`=거짓, `LimClose`=거짓, `pre(Motor)`=Close, `pre(RunCount)`=50) | `Motor`=Stop, `LastDir`=Close, `RunCount`=0 | 승인 · 담당자 · 2026-12-24 |
| DOOR-S28 | 닫히는 중에 그 방향의 끝 리밋이 들어옴, 누르지 않음 → 바로 정지한다 (`Btn`=거짓, `pre(Motor)`=Close, `pre(RunCount)`=50, `LimClose`=참, `LimOpen`=거짓) | `Motor`=Stop, `LastDir`=Close | 승인 · 담당자 · 2026-12-24 |
| DOOR-S29 | 닫히는 중에 누름과 끝 도달이 같은 주기에 겹침 → 정지만 한다 (`Btn`=참, `pre(BtnPrev)`=거짓, `pre(Motor)`=Close, `pre(RunCount)`=50, `LimClose`=참, `LimOpen`=거짓) | `Motor`=Stop, `LastDir`=Close | 승인 · 담당자 · 2026-12-24 |
| DOOR-S30 | 감지된 것 없음, 닫히는 중간, 29.9초 구동, 버튼 떼어져 있음 → 한 주기 더 닫힌다 (`Beam`=거짓, `Btn`=거짓, `LimOpen`=거짓, `LimClose`=거짓, `pre(Motor)`=Close, `pre(RunCount)`=299) | `Motor`=Close, `LastDir`=Close, `RunCount`=300 | 확인 필요 |
| DOOR-S31 | 감지된 것 없음, 열린 문이 막 닫히다 눌러 멈췄고 열림 리밋이 아직 들어와 있음, 버튼을 새로 누름, 자동으로 닫으려고 기다린 지 10초째 → 다시 닫힌다 (중간이면 열린다) (`pre(WaitCount)`=100, `Beam`=거짓, `Btn`=참, `pre(BtnPrev)`=거짓, `LimOpen`=참, `LimClose`=거짓, `pre(Motor)`=Stop, `pre(LastDir)`=Close) | `Motor`=Close | 승인 · 담당자 · 2026-12-24 |
| DOOR-S32 | 고장 상태가 아님, 외출 잠금 꺼짐, 닫힌 문이 막 열리다 눌러 멈췄고 닫힘 리밋이 아직 들어와 있음, 버튼을 새로 누름, 자동으로 닫으려고 기다리던 중이 아님 → 다시 열린다 (중간이면 닫힌다) (`pre(Fault)`=거짓, `Lock`=거짓, `pre(WaitCount)`=0, `Btn`=참, `pre(BtnPrev)`=거짓, `LimOpen`=거짓, `LimClose`=참, `pre(Motor)`=Stop, `pre(LastDir)`=Open) | `Motor`=Open | 승인 · 담당자 · 2026-12-24 |
| DOOR-S33 | 열리는 중, 29.9초 구동함, 열림 리밋 안 들어옴, 버튼은 직전에도 지금도 떼어져 있음 → 여는 방향으로 구동한다 (`Btn`=거짓, `LimOpen`=거짓, `pre(Motor)`=Open, `pre(RunCount)`=299, `pre(BtnPrev)`=거짓) | `Motor`=Open | 확인 필요 |
| DOOR-S34 | 멈춘 문, 열림 리밋 들어옴, 닫힘 리밋 들어옴, 버튼을 새로 누름 → 정지한다 (`Btn`=참, `LimOpen`=참, `LimClose`=참, `pre(Motor)`=Stop, `pre(BtnPrev)`=거짓) | `Motor`=Stop | 확인 필요 |
| DOOR-S35 | 감지된 것 없음, 멈춘 문, 마지막 구동은 여는 방향, 열림 리밋 들어옴, 닫힘 리밋 안 들어옴, 버튼을 새로 누름, 자동으로 닫으려고 기다린 지 10초째 → 닫는 방향으로 구동한다 (`pre(WaitCount)`=100, `Beam`=거짓, `Btn`=참, `LimOpen`=참, `LimClose`=거짓, `pre(Motor)`=Stop, `pre(LastDir)`=Open, `pre(BtnPrev)`=거짓) | `Motor`=Close | 승인 · 담당자 · 2026-12-24 |
| DOOR-S36 | 고장 상태가 아님, 외출 잠금 꺼짐, 멈춘 문, 마지막 구동은 닫는 방향, 열림 리밋 안 들어옴, 닫힘 리밋 들어옴, 버튼을 새로 누름, 자동으로 닫으려고 기다리던 중이 아님 → 여는 방향으로 구동한다 (`pre(Fault)`=거짓, `Lock`=거짓, `pre(WaitCount)`=0, `Btn`=참, `LimOpen`=거짓, `LimClose`=참, `pre(Motor)`=Stop, `pre(LastDir)`=Close, `pre(BtnPrev)`=거짓) | `Motor`=Open | 승인 · 담당자 · 2026-12-24 |
| DOOR-S37 | 감지된 것 없음, 전원이 켜진 뒤 움직인 적 없는 문, 열림 리밋 들어옴, 닫힘 리밋 안 들어옴, 버튼을 새로 누름, 자동으로 닫으려고 기다린 지 10초째 → 닫는 방향으로 구동한다 (`pre(WaitCount)`=100, `Beam`=거짓, `Btn`=참, `LimOpen`=참, `LimClose`=거짓, `pre(LastDir)`=None, `pre(BtnPrev)`=거짓) | `Motor`=Close | 승인 · 담당자 · 2026-12-24 |
| DOOR-S38 | 고장 상태가 아님, 외출 잠금 꺼짐, 전원이 켜진 뒤 움직인 적 없는 문, 열림 리밋 안 들어옴, 닫힘 리밋 들어옴, 버튼을 새로 누름, 자동으로 닫으려고 기다리던 중이 아님 → 여는 방향으로 구동한다 (`pre(Fault)`=거짓, `Lock`=거짓, `pre(WaitCount)`=0, `Btn`=참, `LimOpen`=거짓, `LimClose`=참, `pre(LastDir)`=None, `pre(BtnPrev)`=거짓) | `Motor`=Open | 승인 · 담당자 · 2026-12-24 |
| DOOR-S39 | 열리는 중, 30초 구동함, 열림 리밋 안 들어옴, 버튼 떼어져 있음 → 정지한다 (`Btn`=거짓, `LimOpen`=거짓, `pre(Motor)`=Open, `pre(RunCount)`=300) | `Motor`=Stop | 확인 필요 |
| DOOR-S40 | 감지된 것 없음, 닫히는 중, 30초 구동함, 닫힘 리밋 안 들어옴, 버튼 떼어져 있음 → 정지한다 (`Beam`=거짓, `Btn`=거짓, `LimClose`=거짓, `pre(Motor)`=Close, `pre(RunCount)`=300) | `Motor`=Stop | 확인 필요 |
| DOOR-S41 | 감지된 것 없음, 닫히는 중, 29.9초 구동함, 닫힘 리밋 안 들어옴, 버튼은 직전에도 지금도 떼어져 있음 → 닫는 방향으로 구동한다 (`Beam`=거짓, `Btn`=거짓, `LimClose`=거짓, `pre(Motor)`=Close, `pre(RunCount)`=299, `pre(BtnPrev)`=거짓) | `Motor`=Close | 확인 필요 |
| DOOR-S42 | 닫히는 중간, 29.9초 구동, 누르지 않음, 막 감지됨, 경고음은 직전 주기에 끝남 → 바로 열리는 방향으로 바뀌고 30초 제한을 처음부터 다시 잰다 (`LastDir`=Open, `Buzzer`=거짓, `pre(Motor)`=Close, `pre(RunCount)`=299, `pre(BtnPrev)`=거짓, `pre(Buzzer)`=참) | `Motor`=Open, `RunCount`=1, `BuzzLeft`=0 | 확인 필요 |
| DOOR-S43 | 열리다 중간에 멈춘 문, 감지된 상태, 버튼은 떼어져 있고 경고음은 꺼져 있음 → 멈춰 있고 경고음도 울리지 않는다 (`LimOpen`=거짓, `LimClose`=거짓, `Beam`=참, `Buzzer`=거짓, `pre(Motor)`=Stop, `pre(LastDir)`=Open, `pre(BtnPrev)`=거짓, `pre(Buzzer)`=거짓) | `Motor`=Stop, `BuzzLeft`=0 | 승인 · 담당자 · 2026-12-24 |
| DOOR-S44 | 열린 문이 막 닫히기 시작해 열림 리밋이 아직 들어와 있음, 누르지 않음, 감지됨 → 다시 열지 않고 정지한다 (이미 열린 끝) (`Btn`=거짓, `LimOpen`=참, `LimClose`=거짓, `Beam`=참, `pre(Motor)`=Close, `pre(RunCount)`=0) | `Motor`=Stop | 확인 필요 |
| DOOR-S45 | 닫히던 문이 닫힘 리밋에 닿은 바로 그 주기에 감지됨, 누르지 않음 → 다시 열지 않고 정지한다 (`Btn`=거짓, `LimOpen`=거짓, `LimClose`=참, `Beam`=참, `pre(Motor)`=Close, `pre(RunCount)`=0) | `Motor`=Stop | 확인 필요 |
| DOOR-S46 | 중간에서 닫는 방향으로 30초 구동한 바로 그 주기에 감지됨, 누르지 않음 → 정지하지 않고 다시 연다 (`Btn`=거짓, `LimOpen`=거짓, `LimClose`=거짓, `Beam`=참, `pre(RunCount)`=300, `pre(Motor)`=Close) | `Motor`=Open, `RunCount`=1 | 확인 필요 |
| DOOR-S47 | 닫히는 중간, 29.9초 구동, 감지와 새 누름이 같은 주기에 겹침 → 다시 열지 않고 정지한다 (`LimOpen`=거짓, `LimClose`=거짓, `Beam`=참, `LastDir`=Close, `pre(RunCount)`=299) | `Motor`=Stop | 확인 필요 |
| DOOR-S48 | 닫히는 중간, 29.9초 구동, 앞서 누른 버튼을 계속 누르고 있음, 감지됨 → 바로 열리는 방향으로 바뀐다 (`Btn`=참, `LimOpen`=거짓, `LimClose`=거짓, `Beam`=참, `pre(Motor)`=Close, `pre(RunCount)`=299, `pre(BtnPrev)`=참) | `Motor`=Open | 승인 · 담당자 · 2026-12-24 |
| DOOR-S49 | 열린 채 멈춘 문(마지막 구동은 닫는 방향), 감지된 상태에서 버튼을 새로 누름, 자동으로 닫으려고 기다린 지 10초째 → 움직이지 않고 이번 주기부터 1초 동안 경고음이 울린다 (`pre(WaitCount)`=100, `Btn`=참, `LimOpen`=참, `LimClose`=거짓, `Beam`=참, `pre(Motor)`=Stop, `pre(LastDir)`=Close, `pre(BtnPrev)`=거짓) | `Motor`=Stop, `BuzzLeft`=10 | 승인 · 담당자 · 2026-12-24 |
| DOOR-S50 | 고장 상태가 아님, 열리는 중, 감지된 상태, 경고음이 0.6초 남음, 버튼을 새로 누름 → 문은 정지하고 경고음은 새로 시작하지 않고 남은 시간만 울린다 (`pre(Fault)`=거짓, `Btn`=참, `LimClose`=거짓, `Beam`=참, `pre(Motor)`=Open, `pre(BtnPrev)`=거짓, `pre(BuzzLeft)`=6) | `Motor`=Stop, `BuzzLeft`=5 | 승인 · 담당자 · 2026-12-24 |
| DOOR-S51 | 열리다 멈춘 문, 감지된 상태, 경고음이 0.6초 남음, 앞서 누른 버튼을 계속 누르고 있음 → 멈춰 있고 경고음은 남은 시간만 울린다 (`Btn`=참, `LimClose`=거짓, `Beam`=참, `pre(Motor)`=Stop, `pre(LastDir)`=Open, `pre(BtnPrev)`=참, `pre(BuzzLeft)`=6) | `Motor`=Stop, `BuzzLeft`=5 | 승인 · 담당자 · 2026-12-24 |
| DOOR-S52 | 닫힘 리밋이 들어온 채 멈춘 문(마지막 구동은 여는 방향), 감지된 상태, 경고음이 0.6초 남음, 버튼을 새로 누름 → 열리기 시작하고 경고음은 남은 시간만 울린다 (`Beam`=참, `RunCount`=1, `pre(Motor)`=Stop, `pre(LastDir)`=Open, `pre(BuzzLeft)`=6) | `Motor`=Open, `BuzzLeft`=5 | 승인 · 담당자 · 2026-12-24 |
| DOOR-S53 | 닫히다 중간에 멈춘 문, 감지된 상태, 경고음이 0.6초 남음, 버튼을 새로 누름 → 열리기 시작하고 경고음은 남은 시간만 울린다 (`LimClose`=거짓, `Beam`=참, `RunCount`=1, `pre(Motor)`=Stop, `pre(BuzzLeft)`=6) | `Motor`=Open, `BuzzLeft`=5 | 승인 · 담당자 · 2026-12-24 |
| DOOR-S54 | 열리다 중간에 멈춘 문, 감지된 상태에서 버튼을 새로 누름, 자동으로 닫으려고 기다리던 중이 아님 → 움직이지 않고 이번 주기부터 1초 동안 경고음이 울린다 (`pre(WaitCount)`=0, `Btn`=참, `LimOpen`=거짓, `LimClose`=거짓, `Beam`=참, `pre(Motor)`=Stop, `pre(LastDir)`=Open, `pre(BtnPrev)`=거짓) | `Motor`=Stop, `BuzzLeft`=10 | 승인 · 담당자 · 2026-12-24 |
| DOOR-S55 | 열린 문이 막 닫히기 시작해 열림 리밋이 아직 들어와 있음, 감지된 것 없음, 버튼을 새로 누름 → 정지한다 (`Btn`=참, `LimOpen`=참, `LimClose`=거짓, `Beam`=거짓, `pre(Motor)`=Close, `pre(RunCount)`=0, `pre(BtnPrev)`=거짓) | `Motor`=Stop | 승인 · 담당자 · 2026-12-24 |
| DOOR-S56 | 닫히다 중간에 멈춘 문, 감지된 것 없음, 버튼을 새로 누름 → 열리기 시작한다 (`LimClose`=거짓, `Beam`=거짓, `LastDir`=Open, `pre(LastDir)`=Close) | `Motor`=Open | 승인 · 담당자 · 2026-12-24 |
| DOOR-S57 | 멈춘 문, 두 리밋이 함께 들어옴, 감지된 것 없음, 버튼을 새로 누름 → 정지해 있다 (`Btn`=참, `LimOpen`=참, `LimClose`=참, `Beam`=거짓, `pre(Motor)`=Stop, `pre(BtnPrev)`=거짓) | `Motor`=Stop | 확인 필요 |
| DOOR-S58 | 열린 채 멈춘 문, 감지된 것 없음, 버튼은 떼어져 있음, 자동으로 닫으려고 기다린 지 10초째 → 멈춰 있다 (`pre(WaitCount)`=100, `Btn`=거짓, `LimOpen`=참, `LimClose`=거짓, `Beam`=거짓, `pre(Motor)`=Stop, `pre(BtnPrev)`=거짓) | `Motor`=Stop | 승인 · 담당자 · 2026-12-24 |
| DOOR-S59 | 열린 문, 감지된 것 없음, 전원이 켜진 뒤 첫 주기에 버튼이 이미 눌려 있음 → 멈춰 있다 (`Btn`=참, `LimOpen`=참, `LimClose`=거짓, `Beam`=거짓, `pre(Btn)`=거짓, `pre(BtnPrev)`=참) | `Motor`=Stop | 승인 · 담당자 · 2026-12-24 |
| DOOR-S60 | 열리는 중간, 감지된 것 없음, 버튼을 새로 누름 → 정지한다 (`Btn`=참, `LimOpen`=거짓, `LimClose`=거짓, `Beam`=거짓, `pre(Motor)`=Open, `pre(BtnPrev)`=거짓) | `Motor`=Stop | 승인 · 담당자 · 2026-12-24 |
| DOOR-S61 | 고장 상태가 아님, 외출 잠금 꺼짐, 닫힘 리밋이 들어온 채 멈춘 문(마지막 구동은 여는 방향), 감지된 것 없음, 버튼을 새로 누름, 자동으로 닫으려고 기다리던 중이 아님 → 열리기 시작한다 (`pre(Fault)`=거짓, `Lock`=거짓, `pre(WaitCount)`=0, `Btn`=참, `LimOpen`=거짓, `LimClose`=참, `Beam`=거짓, `pre(Motor)`=Stop, `pre(LastDir)`=Open, `pre(BtnPrev)`=거짓) | `Motor`=Open | 승인 · 담당자 · 2026-12-24 |
| DOOR-S62 | 열리다 중간에 멈춘 문, 감지된 것 없음, 버튼은 떼어져 있음 → 멈춰 있다 (`Btn`=거짓, `LimOpen`=거짓, `LimClose`=거짓, `Beam`=거짓, `pre(Motor)`=Stop, `pre(LastDir)`=Open, `pre(BtnPrev)`=거짓) | `Motor`=Stop | 승인 · 담당자 · 2026-12-24 |
| DOOR-S63 | 열리다 중간에 멈춘 문, 감지된 것 없음, 앞서 누른 버튼을 계속 누르고 있음 → 멈춰 있다 (`Btn`=참, `LimOpen`=거짓, `LimClose`=거짓, `Beam`=거짓, `pre(Motor)`=Stop, `pre(LastDir)`=Open, `pre(BtnPrev)`=참) | `Motor`=Stop | 승인 · 담당자 · 2026-12-24 |
| DOOR-S64 | 닫히는 중에 닫힘 리밋이 들어옴, 감지된 것 없음, 누르지 않음 → 정지한다 (`Btn`=거짓, `LimClose`=참, `Beam`=거짓, `pre(Motor)`=Close, `pre(RunCount)`=0) | `Motor`=Stop | 승인 · 담당자 · 2026-12-24 |
| DOOR-S65 | 닫는 방향으로 30초 구동함, 닫힘 리밋 안 들어옴, 감지된 것 없음, 누르지 않음 → 정지한다 (`Btn`=거짓, `LimClose`=거짓, `Beam`=거짓, `pre(Motor)`=Close, `pre(RunCount)`=300) | `Motor`=Stop | 확인 필요 |
| DOOR-S66 | 경고음 시간이 0.5초 남았는데 경고음이 꺼져 있음 → 있어서는 안 된다 (`Buzzer`=거짓, `BuzzLeft`=5) | 허용 안 됨 | 승인 · 담당자 · 2026-12-24 |
| DOOR-S67 | 경고음 시간이 남지 않았고 경고음이 꺼져 있음 → 맞는 동작이다 (`Buzzer`=거짓, `BuzzLeft`=0) | 허용됨 | 승인 · 담당자 · 2026-12-24 |
| DOOR-S68 | 경고음의 마지막 0.1초인데 경고음이 꺼져 있음 → 있어서는 안 된다 (`Buzzer`=거짓, `BuzzLeft`=1) | 허용 안 됨 | 승인 · 담당자 · 2026-12-24 |
| DOOR-S69 | 여는 방향으로 30초 구동한 문, 감지된 상태 → 정지한다 (`Beam`=참, `pre(Motor)`=Open, `pre(RunCount)`=300) | `Motor`=Stop | 확인 필요 |
| DOOR-S70 | 닫히는 중간, 5초 구동, 누르지 않음, 감지됨 → 바로 열리기 시작한다 (`Btn`=거짓, `LimOpen`=거짓, `LimClose`=거짓, `Beam`=참, `pre(RunCount)`=50, `pre(Motor)`=Close) | `Motor`=Open | 승인 · 담당자 · 2026-12-24 |
| DOOR-S71 | 열리는 중간, 5초 구동, 누르지 않음, 감지됨 → 계속 열린다 (`Btn`=거짓, `LimOpen`=거짓, `LimClose`=거짓, `Beam`=참, `pre(RunCount)`=50, `pre(Motor)`=Open) | `Motor`=Open | 승인 · 담당자 · 2026-12-24 |
| DOOR-S72 | 완전히 열린 채 5분 4.9초를 기다림(경고음이 울리는 중), 감지도 누름도 없음 → 한 주기 더 멈춰 있고 경고음이 울린다 (`Btn`=거짓, `LimOpen`=참, `LimClose`=거짓, `Beam`=거짓, `pre(BtnPrev)`=거짓, `pre(WaitCount)`=3049) | `Motor`=Stop, `WaitCount`=3050 | 승인 · 담당자 · 2026-12-24 |
| DOOR-S73 | 완전히 열린 채 5분 5초를 다 기다림, 감지도 누름도 없음 → 닫히기 시작한다 (`Btn`=거짓, `LimOpen`=참, `LimClose`=거짓, `Beam`=거짓, `pre(BtnPrev)`=거짓, `pre(WaitCount)`=3050) | `Motor`=Close | 승인 · 담당자 · 2026-12-24 |
| DOOR-S74 | 5분 5초를 다 기다린 바로 그 주기에 열림 리밋이 풀림, 누르지 않음 → 닫지 않고 멈춰 있다 (`Btn`=거짓, `LimOpen`=거짓, `LimClose`=거짓, `Beam`=거짓, `pre(WaitCount)`=3050) | `Motor`=Stop | 승인 · 담당자 · 2026-12-24 |
| DOOR-S75 | 5분 5초를 다 기다린 바로 그 주기에 두 리밋이 함께 들어옴, 감지도 누름도 없음 → 닫지 않고 기다린 시간을 지운다 (`Btn`=거짓, `LimOpen`=참, `LimClose`=참, `Beam`=거짓, `pre(WaitCount)`=3050) | `Motor`=Stop, `WaitCount`=0 | 확인 필요 |
| DOOR-S76 | 5분 5초를 다 기다린 바로 그 주기에 감지됨, 누르지 않음 → 닫지 않고 멈춰 있다 (`Btn`=거짓, `LimOpen`=참, `LimClose`=거짓, `Beam`=참, `pre(WaitCount)`=3050) | `Motor`=Stop | 승인 · 담당자 · 2026-12-24 |
| DOOR-S79 | 완전히 열린 채 딱 5분을 기다려 경고음이 막 울리려는 주기에 감지와 새 누름이 겹침 → 움직이지 않고 거부하는 경고음이 1초 울린다 (`Btn`=참, `LimOpen`=참, `LimClose`=거짓, `Beam`=참, `pre(BtnPrev)`=거짓, `pre(WaitCount)`=3000) | `Motor`=Stop, `BuzzLeft`=10 | 확인 필요 |
| DOOR-S80 | 자동으로 닫히기 전 경고음이 울리던 중에 감지와 새 누름이 같은 주기에 겹침, 거부 경고음이 0.6초 남은 것으로 둠(실제로는 겹치지 않음) → 취소로 보아 멈춰 있고, 거부 경고음을 새로 시작하지 않으며, 기다린 시간을 지운다 (`Btn`=참, `LimOpen`=참, `LimClose`=거짓, `Beam`=참, `pre(BtnPrev)`=거짓, `pre(BuzzLeft)`=6, `pre(WaitCount)`=3001) | `Motor`=Stop, `BuzzLeft`=5, `WaitCount`=0 | 확인 필요 |
| DOOR-S81 | 5분 5초를 다 기다림, 앞서 누른 버튼을 계속 누르고 있음, 감지된 것 없음 → 닫히기 시작한다 (`Btn`=참, `LimOpen`=참, `LimClose`=거짓, `Beam`=거짓, `WaitCount`=0, `pre(WaitCount)`=3050) | `Motor`=Close | 승인 · 담당자 · 2026-12-24 |
| DOOR-S82 | 완전히 열린 채 딱 5분을 기다려 경고음이 막 울리려는 주기에 새로 누름, 감지된 것 없음 → 취소가 아니라 바로 닫히기 시작한다 (`Btn`=참, `LimOpen`=참, `LimClose`=거짓, `Beam`=거짓, `pre(BtnPrev)`=거짓, `pre(WaitCount)`=3000) | `Motor`=Close | 승인 · 담당자 · 2026-12-24 |
| DOOR-S90 | 닫히다 중간에 멈춘 문, 감지된 것 없음, 버튼을 새로 누름 → 열리기 시작한다 (`LimClose`=거짓, `Beam`=거짓, `LastDir`=Open, `pre(LimOpen)`=거짓, `pre(LastDir)`=Close) | `Motor`=Open | 확인 필요 |
| DOOR-S91 | 멈춘 문, 두 리밋이 막 함께 들어옴, 감지된 것 없음, 버튼을 새로 누름 → 정지해 있다 (`Btn`=참, `LimOpen`=참, `LimClose`=참, `Beam`=거짓, `pre(LimOpen)`=거짓, `pre(Motor)`=Stop, `pre(BtnPrev)`=거짓) | `Motor`=Stop | 확인 필요 |
| DOOR-S92 | 자동으로 닫히기 전 경고음이 울리던 중에 새로 누름, 감지된 것 없음 → 문은 열린 채 멈춰 있고 누른 주기부터 5분을 처음부터 다시 잰다 (`Btn`=참, `LimOpen`=참, `LimClose`=거짓, `Beam`=거짓, `LastDir`=Open, `pre(BtnPrev)`=거짓, `pre(WaitCount)`=3001) | `Motor`=Stop, `WaitCount`=1 | 승인 · 담당자 · 2026-12-24 |
| DOOR-S93 | 거부 경고음 시간이 남지 않았고 완전히 열린 채 기다린 지 10초째, 경고음이 꺼져 있음 → 맞는 동작이다 (`Buzzer`=거짓, `BuzzLeft`=0, `WaitCount`=100) | 허용됨 | 승인 · 담당자 · 2026-12-24 |
| DOOR-S94 | 거부 경고음 시간이 0.5초 남았고 자동 닫힘은 아직 5분이 되지 않음, 경고음이 울림 → 맞는 동작이다 (`Buzzer`=참, `BuzzLeft`=5, `WaitCount`=3000) | 허용됨 | 확인 필요 |
| DOOR-S95 | 완전히 열린 채 5분이 막 지났는데 경고음이 꺼져 있음 → 있어서는 안 된다 (`Buzzer`=거짓, `WaitCount`=3001) | 허용 안 됨 | 승인 · 담당자 · 2026-12-24 |
| DOOR-S96 | 5분 5초를 다 기다려 닫히기 시작할 바로 그 주기에 새로 누름, 감지된 것 없음 → 닫지 않고 멈춰 있다 (`Btn`=참, `LimOpen`=참, `LimClose`=거짓, `Beam`=거짓, `pre(BtnPrev)`=거짓, `pre(WaitCount)`=3050) | `Motor`=Stop | 승인 · 담당자 · 2026-12-24 |
| DOOR-S97 | 완전히 열린 채 5분 4.9초를 기다림, 앞서 누른 버튼을 계속 누르고 있음, 감지된 것 없음 → 취소하지 않고 한 주기 더 멈춰 경고음이 울린다 (`Btn`=참, `LimOpen`=참, `LimClose`=거짓, `Beam`=거짓, `pre(BtnPrev)`=참, `pre(WaitCount)`=3049) | `Motor`=Stop, `WaitCount`=3050 | 승인 · 담당자 · 2026-12-24 |
| DOOR-S98 | 경고음이 울리던 중에 두 리밋이 함께 들어온 것과 새 누름이 겹침, 감지된 것 없음 → 정지하고 기다린 시간을 지운다 (`Btn`=참, `LimOpen`=참, `LimClose`=참, `Beam`=거짓, `pre(BtnPrev)`=거짓, `pre(WaitCount)`=3049) | `Motor`=Stop, `WaitCount`=0 | 확인 필요 |
| DOOR-S83 | 전원이 켜진 뒤 움직인 적 없이 닫혀 있는 문, 버튼은 떼어져 있음 → 멈춰 있다 (`LimOpen`=거짓, `LimClose`=참, `LastDir`=None, `pre(BtnPrev)`=거짓, `pre(WaitCount)`=0) | `Motor`=Stop | 확인 필요 |
| DOOR-S100 | 닫힌 문, 전원이 켜진 뒤 첫 주기에 버튼이 이미 눌려 있음 → 멈춰 있다 (`Btn`=참, `LimOpen`=거짓, `LimClose`=참, `pre(Btn)`=거짓, `pre(BtnPrev)`=참) | `Motor`=Stop | 확인 필요 |
| DOOR-S101 | 외출 잠금 꺼짐, 경고음이 막 울리려는 주기에 열림 리밋이 풀리고 닫힘 리밋이 들어오면서 새로 누름(실제로는 일어나기 어려움) → 닫힌 문으로 보고 열리기 시작한다 (`Lock`=거짓, `Btn`=참, `LimOpen`=거짓, `LimClose`=참, `pre(BtnPrev)`=거짓, `pre(WaitCount)`=3000) | `Motor`=Open | 확인 필요 |
| DOOR-S102 | 경고음이 울리던 중에 열림 리밋이 풀리고 닫힘 리밋이 들어오면서 새로 누름(실제로는 일어나기 어려움) → 취소로 보아 멈춰 있다 (`Btn`=참, `LimOpen`=거짓, `LimClose`=참, `pre(BtnPrev)`=거짓, `pre(WaitCount)`=3001) | `Motor`=Stop | 확인 필요 |
| DOOR-S103 | 열리다 중간에 멈춘 문, 감지된 것 없음, 버튼은 떼어져 있음, 기다리던 중이 아님 → 멈춰 있다 (`Btn`=거짓, `LimOpen`=거짓, `LimClose`=거짓, `Beam`=거짓, `LastDir`=Open, `pre(Motor)`=Stop, `pre(BtnPrev)`=거짓, `pre(WaitCount)`=0) | `Motor`=Stop | 확인 필요 |
| DOOR-S104 | 열리다 중간에 멈춘 문, 감지된 것 없음, 앞서 누른 버튼을 계속 누르고 있음, 기다리던 중이 아님 → 멈춰 있다 (`Btn`=참, `LimOpen`=거짓, `LimClose`=거짓, `Beam`=거짓, `LastDir`=Open, `pre(Motor)`=Stop, `pre(LastDir)`=Open, `pre(WaitCount)`=0) | `Motor`=Stop | 확인 필요 |
| DOOR-S105 | 열려서 딱 5분을 기다린 문, 경고음이 막 울리려는 주기에 열림 리밋이 풀리는 것과 새 누름이 겹침, 감지된 것 없음 → 닫히기 시작한다 (`Btn`=참, `LimOpen`=거짓, `LimClose`=거짓, `Beam`=거짓, `pre(LastDir)`=Open, `pre(BtnPrev)`=거짓, `pre(WaitCount)`=3000) | `Motor`=Close | 확인 필요 |
| DOOR-S106 | 열려서 기다리던 문, 경고음이 울리던 중에 열림 리밋이 풀리는 것과 새 누름이 겹침, 감지된 것 없음 → 취소로 보아 멈춰 있고 기다린 시간을 지운다 (`Btn`=참, `LimOpen`=거짓, `LimClose`=거짓, `Beam`=거짓, `pre(LastDir)`=Open, `pre(BtnPrev)`=거짓, `pre(WaitCount)`=3001) | `Motor`=Stop, `WaitCount`=0 | 확인 필요 |
| DOOR-S107 | 닫히다 중간에 멈춘 문, 버튼은 떼어져 있음, 기다리던 중이 아님 → 멈춰 있다 (`Btn`=거짓, `LimOpen`=거짓, `LimClose`=거짓, `LastDir`=Close, `pre(Motor)`=Stop, `pre(BtnPrev)`=거짓, `pre(WaitCount)`=0) | `Motor`=Stop | 확인 필요 |
| DOOR-S108 | 닫히다 중간에 멈춘 문, 앞서 누른 버튼을 계속 누르고 있음, 기다리던 중이 아님 → 멈춰 있다 (`Btn`=참, `pre(BtnPrev)`=참, `LimOpen`=거짓, `LimClose`=거짓, `LastDir`=Close, `pre(Motor)`=Stop, `pre(LastDir)`=Close, `pre(WaitCount)`=0) | `Motor`=Stop | 확인 필요 |
| DOOR-S109 | 외출 잠금 꺼짐, 닫히다 멈춘 뒤 열린 끝에서 딱 5분을 기다린 문, 경고음이 막 울리려는 주기에 열림 리밋이 풀리는 것과 새 누름이 겹침 → 열리기 시작한다 (`Lock`=거짓, `Btn`=참, `LimOpen`=거짓, `LimClose`=거짓, `pre(LastDir)`=Close, `pre(BtnPrev)`=거짓, `pre(WaitCount)`=3000) | `Motor`=Open | 확인 필요 |
| DOOR-S110 | 닫히다 멈춘 뒤 열린 끝에서 기다리던 문, 경고음이 울리던 중에 열림 리밋이 풀리는 것과 새 누름이 겹침 → 취소로 보아 멈춰 있다 (`Btn`=참, `LimOpen`=거짓, `LimClose`=거짓, `pre(LastDir)`=Close, `pre(BtnPrev)`=거짓, `pre(WaitCount)`=3001) | `Motor`=Stop | 확인 필요 |
| DOOR-S111 | 전원이 켜진 뒤 움직인 적 없이 중간에 있는 문, 버튼은 떼어져 있음 → 멈춰 있다 (`LimOpen`=거짓, `LimClose`=거짓, `LastDir`=None, `pre(BtnPrev)`=거짓, `pre(WaitCount)`=0) | `Motor`=Stop | 확인 필요 |
| DOOR-S112 | 중간에 있는 문, 전원이 켜진 뒤 첫 주기에 버튼이 이미 눌려 있음 → 멈춰 있다 (`Btn`=참, `LimOpen`=거짓, `LimClose`=거짓, `pre(Btn)`=거짓, `pre(BtnPrev)`=참) | `Motor`=Stop | 확인 필요 |
| DOOR-S113 | 외출 잠금 꺼짐, 전원이 켜진 뒤 움직인 적 없이 열려서 딱 5분을 기다린 문, 경고음이 막 울리려는 주기에 열림 리밋이 풀리는 것과 새 누름이 겹침 → 열리기 시작한다 (`Lock`=거짓, `Btn`=참, `LimOpen`=거짓, `LimClose`=거짓, `pre(LastDir)`=None, `pre(BtnPrev)`=거짓, `pre(WaitCount)`=3000) | `Motor`=Open | 확인 필요 |
| DOOR-S114 | 전원이 켜진 뒤 움직인 적 없이 열려서 기다리던 문, 경고음이 울리던 중에 열림 리밋이 풀리는 것과 새 누름이 겹침 → 취소로 보아 멈춰 있다 (`Btn`=참, `LimOpen`=거짓, `LimClose`=거짓, `pre(LastDir)`=None, `pre(BtnPrev)`=거짓, `pre(WaitCount)`=3001) | `Motor`=Stop | 확인 필요 |
| DOOR-S115 | 외출 잠금 꺼짐, 닫히다 열린 끝에서 멈춘 문, 감지된 채로 버튼을 새로 누름, 기다리던 중이 아님 → 움직이지 않고 1초 울리기 시작한다 (`Btn`=참, `LimOpen`=참, `LimClose`=거짓, `Beam`=참, `Lock`=거짓, `pre(Motor)`=Stop, `pre(LastDir)`=Close, `pre(BtnPrev)`=거짓, `pre(WaitCount)`=0) | `Motor`=Stop, `BuzzLeft`=10 | 확인 필요 |
| DOOR-S116 | 외출 잠금 꺼짐, 열리다 중간에 멈춘 문, 감지된 채로 버튼을 새로 누름, 기다리던 중이 아님 → 움직이지 않고 1초 울리기 시작한다 (`Btn`=참, `LimOpen`=거짓, `LimClose`=거짓, `Beam`=참, `Lock`=거짓, `pre(Motor)`=Stop, `pre(LastDir)`=Open, `pre(BtnPrev)`=거짓, `pre(WaitCount)`=0) | `Motor`=Stop, `BuzzLeft`=10 | 확인 필요 |
| DOOR-S117 | 중간에 멈춘 문, 이번 주기까지 마지막 구동 방향은 닫는 쪽, 감지된 채로 버튼을 새로 누름, 기다리던 중이 아님(잠금이 꺼져 있으면 열릴 누름이므로 외출 잠금이 켜진 경우) → 움직이지 않고 1초 울리기 시작한다 (`Btn`=참, `LimOpen`=거짓, `LimClose`=거짓, `Beam`=참, `LastDir`=Close, `pre(Motor)`=Stop, `pre(BtnPrev)`=거짓, `pre(WaitCount)`=0) | `Motor`=Stop, `BuzzLeft`=10 | 승인 · 담당자 · 2026-12-24 |
| DOOR-S118 | 외출 잠금 켜짐, 멈춘 문이 열린 끝에서 딱 5분을 기다렸고, 경고음이 막 울리려는 주기에 닫힘 리밋만 들어온 상태로 바뀌며 새로 누름, 감지된 것 없음(실제로는 일어나기 어려움) → 닫힌 문으로 보고 움직이지 않고 1초 울리기 시작한다 (`Btn`=참, `LimOpen`=거짓, `LimClose`=참, `Beam`=거짓, `Lock`=참, `pre(BtnPrev)`=거짓, `pre(WaitCount)`=3000) | `Motor`=Stop, `BuzzLeft`=10 | 확인 필요 |
| DOOR-S119 | 고장 상태가 아님, 외출 잠금 켜짐, 닫힌 문이 막 열리는 중, 닫힘 리밋이 아직 들어와 있고 1초 경고음이 0.6초 남음, 버튼을 새로 누름 → 멈추고, 경고음은 새로 시작하지 않고 남은 만큼만 울린다 (`pre(Fault)`=거짓, `Btn`=참, `LimOpen`=거짓, `LimClose`=참, `Lock`=참, `pre(Motor)`=Open, `pre(BtnPrev)`=거짓, `pre(BuzzLeft)`=6) | `Motor`=Stop, `BuzzLeft`=5 | 확인 필요 |
| DOOR-S120 | 외출 잠금 켜짐, 닫힌 채 멈춘 문, 버튼이 떼어져 있고 1초 경고음이 0.6초 남음, 기다리던 중이 아님 → 멈춰 있고, 경고음은 남은 만큼만 울린다 (`Btn`=거짓, `LimOpen`=거짓, `LimClose`=참, `Lock`=참, `pre(Motor)`=Stop, `pre(BtnPrev)`=거짓, `pre(BuzzLeft)`=6, `pre(WaitCount)`=0) | `Motor`=Stop, `BuzzLeft`=5 | 확인 필요 |
| DOOR-S121 | 외출 잠금 켜짐, 닫힌 채 멈춘 문, 앞서 누른 버튼을 계속 누르고 있고 1초 경고음이 0.6초 남음, 기다리던 중이 아님 → 멈춰 있고, 경고음은 남은 만큼만 울린다 (`Btn`=참, `LimOpen`=거짓, `LimClose`=참, `Lock`=참, `pre(Motor)`=Stop, `pre(BtnPrev)`=참, `pre(BuzzLeft)`=6, `pre(WaitCount)`=0) | `Motor`=Stop, `BuzzLeft`=5 | 확인 필요 |
| DOOR-S122 | 전원이 켜진 뒤 움직인 적 없이 열린 끝에서 딱 5분을 기다린 문, 경고음이 막 울리려는 주기에 열림 리밋이 풀리는 것과 새 누름이 겹쳐 닫는 쪽을 기억하게 됨(외출 잠금이 켜진 경우) → 닫히기 시작한다 (`LimOpen`=거짓, `LastDir`=Close, `pre(LastDir)`=None, `pre(WaitCount)`=3000) | `Motor`=Close | 확인 필요 |
| DOOR-S123 | 고장 상태가 아님, 외출 잠금 켜짐, 두 리밋이 함께 들어온 고장으로 멈춘 문, 1초 경고음이 0.6초 남음, 버튼을 새로 누름, 기다리던 중이 아님 → 멈춰 있고, 경고음은 새로 시작하지 않고 남은 만큼만 울린다 (`pre(Fault)`=거짓, `Btn`=참, `LimOpen`=참, `LimClose`=참, `Lock`=참, `pre(Motor)`=Stop, `pre(BtnPrev)`=거짓, `pre(BuzzLeft)`=6, `pre(WaitCount)`=0) | `Motor`=Stop, `BuzzLeft`=5 | 확인 필요 |
| DOOR-S124 | 외출 잠금 켜짐, 닫히기 전 경고음이 울리기 시작한 다음 주기에 닫힘 리밋만 들어온 상태로 바뀌며 새로 누름, 1초 경고음이 0.6초 남음(실제로는 일어나지 않음) → 취소로 보고 멈춰 있고, 경고음은 남은 만큼만 울린다 (`Btn`=참, `LimOpen`=거짓, `LimClose`=참, `Lock`=참, `pre(BtnPrev)`=거짓, `pre(BuzzLeft)`=6, `pre(WaitCount)`=3001) | `Motor`=Stop, `BuzzLeft`=5 | 확인 필요 |
| DOOR-S125 | 외출 잠금 꺼짐, 닫힌 문이 막 열리는 중, 닫힘 리밋이 아직 들어와 있음, 버튼을 새로 누름 → 멈춘다 (`Btn`=참, `LimOpen`=거짓, `LimClose`=참, `Lock`=거짓, `pre(Motor)`=Open, `pre(BtnPrev)`=거짓) | `Motor`=Stop | 확인 필요 |
| DOOR-S126 | 외출 잠금 꺼짐, 두 리밋이 함께 들어온 고장으로 멈춘 문, 버튼을 새로 누름, 기다리던 중이 아님 → 멈춰 있다 (`Btn`=참, `LimOpen`=참, `LimClose`=참, `Lock`=거짓, `pre(Motor)`=Stop, `pre(BtnPrev)`=거짓, `pre(WaitCount)`=0) | `Motor`=Stop | 확인 필요 |
| DOOR-S127 | 외출 잠금 꺼짐, 닫힌 채 멈춘 문, 버튼이 떼어져 있음, 기다리던 중이 아님 → 멈춰 있다 (`Btn`=거짓, `LimOpen`=거짓, `LimClose`=참, `Lock`=거짓, `pre(Motor)`=Stop, `pre(BtnPrev)`=거짓, `pre(WaitCount)`=0) | `Motor`=Stop | 확인 필요 |
| DOOR-S128 | 외출 잠금 꺼짐, 닫힘 리밋만 들어와 있음, 전원이 켜질 때 이미 눌려 있던 버튼을 계속 누르고 있음 → 멈춰 있다 (`Btn`=참, `LimOpen`=거짓, `LimClose`=참, `Lock`=거짓, `pre(Btn)`=거짓, `pre(BtnPrev)`=참) | `Motor`=Stop | 확인 필요 |
| DOOR-S129 | 외출 잠금 꺼짐, 닫히기 전 경고음이 울리기 시작한 다음 주기에 닫힘 리밋만 들어온 상태로 바뀌며 새로 누름(실제로는 일어나기 어려움) → 취소로 보고 멈춰 있다 (`Btn`=참, `LimOpen`=거짓, `LimClose`=참, `Lock`=거짓, `pre(BtnPrev)`=거짓, `pre(WaitCount)`=3001) | `Motor`=Stop | 확인 필요 |
| DOOR-S130 | 외출 잠금 꺼짐, 중간에서 닫히는 중, 버튼을 새로 누름 → 멈춘다 (`Btn`=참, `LimOpen`=거짓, `LimClose`=거짓, `Lock`=거짓, `pre(Motor)`=Close, `pre(BtnPrev)`=거짓) | `Motor`=Stop | 확인 필요 |
| DOOR-S131 | 외출 잠금 꺼짐, 닫히다 중간에 멈춘 문, 버튼이 떼어져 있음, 기다리던 중이 아님 → 멈춰 있다 (`Btn`=거짓, `LimOpen`=거짓, `LimClose`=거짓, `Lock`=거짓, `LastDir`=Close, `pre(Motor)`=Stop, `pre(BtnPrev)`=거짓, `pre(WaitCount)`=0) | `Motor`=Stop | 확인 필요 |
| DOOR-S132 | 외출 잠금 꺼짐, 닫히다 중간에 멈춘 문, 버튼이 눌려 있지만 새로 누른 것이 아님, 기다리던 중이 아님 → 멈춰 있다 (`Btn`=참, `LimOpen`=거짓, `LimClose`=거짓, `Lock`=거짓, `LastDir`=Close, `pre(Motor)`=Stop, `pre(LastDir)`=Close, `pre(WaitCount)`=0) | `Motor`=Stop | 확인 필요 |
| DOOR-S133 | 외출 잠금 꺼짐, 닫히다 멈춘 뒤 열린 끝에서 기다리던 문, 닫히기 전 경고음이 울리기 시작한 다음 주기에 열림 리밋이 풀리는 것과 새 누름이 겹침 → 취소로 보고 멈춰 있다 (`Btn`=참, `LimOpen`=거짓, `LimClose`=거짓, `Lock`=거짓, `pre(LastDir)`=Close, `pre(BtnPrev)`=거짓, `pre(WaitCount)`=3001) | `Motor`=Stop | 확인 필요 |
| DOOR-S134 | 외출 잠금 꺼짐, 전원이 켜진 뒤 움직인 적 없는 문, 감지된 채로 닫으려고 새로 눌러 1초 경고음이 막 시작됨 → 움직이지 않는다 (`Lock`=거짓, `BuzzLeft`=10, `pre(LastDir)`=None) | `Motor`=Stop | 확인 필요 |
| DOOR-S135 | 외출 잠금 꺼짐, 전원이 켜진 뒤 움직인 적 없이 중간에 있는 문, 버튼을 새로 누르지 않음, 기다리던 중이 아님 → 멈춰 있다 (`LimOpen`=거짓, `LimClose`=거짓, `Lock`=거짓, `LastDir`=None, `pre(BtnPrev)`=거짓, `pre(WaitCount)`=0) | `Motor`=Stop | 확인 필요 |
| DOOR-S136 | 외출 잠금 꺼짐, 중간에 있는 문, 전원이 켜질 때 이미 눌려 있던 버튼을 계속 누르고 있음 → 멈춰 있다 (`Btn`=참, `LimOpen`=거짓, `LimClose`=거짓, `Lock`=거짓, `pre(Btn)`=거짓, `pre(BtnPrev)`=참) | `Motor`=Stop | 확인 필요 |
| DOOR-S137 | 외출 잠금 꺼짐, 전원이 켜진 뒤 움직인 적 없이 열린 끝에서 기다리던 문, 닫히기 전 경고음이 울리기 시작한 다음 주기에 열림 리밋이 풀리는 것과 새 누름이 겹침 → 취소로 보고 멈춰 있다 (`Btn`=참, `LimOpen`=거짓, `LimClose`=거짓, `Lock`=거짓, `pre(LastDir)`=None, `pre(BtnPrev)`=거짓, `pre(WaitCount)`=3001) | `Motor`=Stop | 확인 필요 |
| DOOR-S138 | 외출 잠금 켜짐, 중간에서 열리는 중(마지막 구동 방향은 여는 쪽), 감지된 것 없음, 버튼을 새로 누름, 기다리던 중이 아님 → 멈춘다 (`Btn`=참, `LimOpen`=거짓, `LimClose`=거짓, `Beam`=거짓, `Lock`=참, `LastDir`=Open, `pre(BtnPrev)`=거짓, `pre(WaitCount)`=0) | `Motor`=Stop | 승인 · 담당자 · 2026-12-24 |
| DOOR-S139 | 고장 상태가 아님, 외출 잠금 켜짐, 열린 채 멈춘 문, 감지된 것 없음, 버튼을 새로 누름, 기다린 시간 0 → 닫히기 시작한다 (`pre(Fault)`=거짓, `Btn`=참, `LimOpen`=참, `LimClose`=거짓, `Beam`=거짓, `Lock`=참, `pre(Motor)`=Stop, `pre(BtnPrev)`=거짓, `pre(WaitCount)`=0) | `Motor`=Close | 승인 · 담당자 · 2026-12-24 |
| DOOR-S140 | 외출 잠금 켜짐, 열리다 중간에 멈춘 문, 감지된 것 없음, 버튼을 새로 누르지 않음, 기다리던 중이 아님 → 멈춰 있다 (`LimOpen`=거짓, `LimClose`=거짓, `Beam`=거짓, `Lock`=참, `LastDir`=Open, `pre(Motor)`=Stop, `pre(BtnPrev)`=거짓, `pre(WaitCount)`=0) | `Motor`=Stop | 승인 · 담당자 · 2026-12-24 |
| DOOR-S141 | 외출 잠금 켜짐, 중간에 있는 문, 감지된 것 없음, 전원이 켜질 때 이미 눌려 있던 버튼을 계속 누르고 있음 → 멈춰 있다 (`Btn`=참, `LimOpen`=거짓, `LimClose`=거짓, `Beam`=거짓, `Lock`=참, `pre(Btn)`=거짓, `pre(BtnPrev)`=참) | `Motor`=Stop | 확인 필요 |
| DOOR-S142 | 외출 잠금 켜짐, 닫히기 전 경고음이 울리기 시작한 다음 주기에 열림 리밋이 풀리는 것과 새 누름이 겹침, 감지된 것 없음 → 취소로 보고 멈춰 있다 (`Btn`=참, `LimOpen`=거짓, `LimClose`=거짓, `Beam`=거짓, `Lock`=참, `pre(BtnPrev)`=거짓, `pre(WaitCount)`=3001) | `Motor`=Stop | 확인 필요 |
| DOOR-S143 | 외출 잠금 켜짐, 닫힌 채 멈춘 문, 버튼을 새로 누름, 기다리던 중이 아님 → 열리지 않고 1초 울리기 시작한다 (`Lock`=참, `Btn`=참, `pre(BtnPrev)`=거짓, `LimOpen`=거짓, `LimClose`=참, `pre(Motor)`=Stop, `pre(WaitCount)`=0) | `Motor`=Stop, `BuzzLeft`=10 | 승인 · 담당자 · 2026-12-24 |
| DOOR-S144 | 고장 상태가 아님, 외출 잠금 켜짐, 닫히다 중간에 멈춘 문, 감지된 것 없음, 버튼을 새로 누름, 기다리던 중이 아님 → 닫히기 시작한다 (`pre(Fault)`=거짓, `Lock`=참, `Btn`=참, `pre(BtnPrev)`=거짓, `LimOpen`=거짓, `LimClose`=거짓, `Beam`=거짓, `pre(Motor)`=Stop, `pre(LastDir)`=Close, `pre(WaitCount)`=0) | `Motor`=Close | 승인 · 담당자 · 2026-12-24 |
| DOOR-S145 | 외출 잠금 켜짐, 열리는 중에 버튼은 떼어져 있고 열림 리밋이 들어오지 않았음, 10초째 열리는 중 → 계속 열린다 (`Lock`=참, `Btn`=거짓, `LimOpen`=거짓, `pre(Motor)`=Open, `pre(RunCount)`=100) | `Motor`=Open | 승인 · 담당자 · 2026-12-24 |
| DOOR-S146 | 닫힌 채 멈춘 문, 앞서 누른 버튼을 계속 누른 채 외출 잠금을 끔 → 열리지 않고 멈춰 있다 (`Lock`=거짓, `pre(Lock)`=참, `Btn`=참, `pre(BtnPrev)`=참, `LimOpen`=거짓, `LimClose`=참, `pre(Motor)`=Stop) | `Motor`=Stop | 승인 · 담당자 · 2026-12-24 |
| DOOR-S147 | 외출 잠금 켜짐, 막 열리다 멈춰 닫힘 리밋이 아직 들어와 있는 문, 버튼을 새로 누름, 기다리던 중이 아님 → 움직이지 않고 1초 울리기 시작한다 (`Lock`=참, `Btn`=참, `pre(BtnPrev)`=거짓, `LimOpen`=거짓, `LimClose`=참, `pre(Motor)`=Stop, `pre(LastDir)`=Open, `pre(WaitCount)`=0) | `Motor`=Stop, `BuzzLeft`=10 | 승인 · 담당자 · 2026-12-24 |
| DOOR-S148 | 외출 잠금 켜짐, 중간에서 닫히는 중, 버튼은 떼어져 있고 무언가 감지됨 → 바로 열리기 시작한다 (`Lock`=참, `Btn`=거짓, `LimOpen`=거짓, `LimClose`=거짓, `Beam`=참, `pre(Motor)`=Close) | `Motor`=Open | 승인 · 담당자 · 2026-12-24 |
| DOOR-S149 | 외출 잠금 켜짐, 완전히 열린 문, 닫히기 전 경고음이 2.5초째 울리는 중, 감지된 것 없음, 버튼을 새로 누름 → 닫지 않고 5분을 처음부터 다시 잰다 (`Lock`=참, `Btn`=참, `pre(BtnPrev)`=거짓, `LimOpen`=참, `LimClose`=거짓, `Beam`=거짓, `pre(WaitCount)`=3025) | `Motor`=Stop, `WaitCount`=1 | 승인 · 담당자 · 2026-12-24 |
| DOOR-S150 | 외출 잠금 켜짐, 완전히 열린 문, 5분을 기다리고 경고음 5초를 모두 울림, 감지된 것 없음, 버튼은 떼어져 있음 → 닫히기 시작한다 (`Lock`=참, `Btn`=거짓, `LimOpen`=참, `LimClose`=거짓, `Beam`=거짓, `pre(WaitCount)`=3050) | `Motor`=Close | 승인 · 담당자 · 2026-12-24 |
| DOOR-S88 | 고장 상태가 아님, 열린 문을 30초 다 닫았는데 열림 리밋이 그대로 들어와 있음, 감지도 누름도 없음 → 멈추고 고장이 되며 자동으로 닫을 시간을 재지 않는다 (`Btn`=거짓, `LimOpen`=참, `LimClose`=거짓, `Beam`=거짓, `pre(Motor)`=Close, `pre(RunCount)`=300, `pre(Fault)`=거짓) | `Motor`=Stop, `WaitCount`=0, `Fault`=참 | 승인 · 담당자 · 2026-12-24 |
| DOOR-S154 | 고장 상태가 아님, 30초를 다 열었는데 닫힘 리밋이 그대로이고 바로 그 순간 버튼을 새로 누름, 외출 잠금 꺼짐 → 멈추고 고장이 아니다 (`Btn`=참, `pre(BtnPrev)`=거짓, `LimOpen`=거짓, `LimClose`=참, `Lock`=거짓, `pre(Motor)`=Open, `pre(RunCount)`=300, `pre(Fault)`=거짓) | `Motor`=Stop, `Fault`=거짓 | 승인 · 담당자 · 2026-12-24 |
| DOOR-S156 | 고장 상태가 아님, 30초를 다 닫은 바로 그 순간 감지됨, 두 리밋 모두 안 들어옴, 누르지 않음 → 고장이 아니다(다시 열린다) (`Btn`=거짓, `LimOpen`=거짓, `LimClose`=거짓, `Beam`=참, `pre(Motor)`=Close, `pre(RunCount)`=300, `pre(Fault)`=거짓) | `Motor`=Open, `Fault`=거짓 | 승인 · 담당자 · 2026-12-24 |
| DOOR-S157 | 고장 상태가 아님, 30초를 다 연 바로 그 순간 열림 리밋이 들어옴, 누르지 않음 → 고장이 아니다 (`Btn`=거짓, `LimOpen`=참, `LimClose`=거짓, `pre(Motor)`=Open, `pre(RunCount)`=300, `pre(Fault)`=거짓) | `Motor`=Stop, `Fault`=거짓 | 승인 · 담당자 · 2026-12-24 |
| DOOR-S158 | 고장 상태가 아님, 30초를 다 닫은 바로 그 순간 닫힘 리밋이 들어옴, 감지도 누름도 없음 → 고장이 아니다 (`Btn`=거짓, `LimClose`=참, `Beam`=거짓, `pre(Motor)`=Close, `pre(RunCount)`=300, `pre(Fault)`=거짓) | `Motor`=Stop, `Fault`=거짓 | 승인 · 담당자 · 2026-12-24 |
| DOOR-S159 | 고장 상태가 아님, 30초를 다 닫았는데 두 리밋 모두 안 들어옴, 감지도 누름도 없음 → 고장이 된다 (`Btn`=거짓, `LimOpen`=거짓, `LimClose`=거짓, `Beam`=거짓, `pre(Motor)`=Close, `pre(RunCount)`=300, `pre(Fault)`=거짓) | `Motor`=Stop, `Fault`=참 | 승인 · 담당자 · 2026-12-24 |
| DOOR-S161 | 고장 상태, 새로 누른 버튼을 5초 채워 누르고 있고 지금도 떼지 않음 → 고장이 풀린다 (`Btn`=참, `pre(BtnPrev)`=참, `pre(Fault)`=참, `pre(HoldCount)`=50) | `Fault`=거짓, `HoldCount`=0 | 승인 · 담당자 · 2026-12-24 |
| DOOR-S162 | 고장 상태, 닫힌 채 멈춘 문, 외출 잠금 꺼짐, 버튼을 새로 누름 → 움직이지 않고 경고음이 1초 울린다 (`Btn`=참, `pre(BtnPrev)`=거짓, `LimOpen`=거짓, `LimClose`=참, `Lock`=거짓, `pre(Motor)`=Stop, `pre(Fault)`=참) | `Motor`=Stop, `BuzzLeft`=10 | 승인 · 담당자 · 2026-12-24 |
| DOOR-S166 | 고장 상태, 열린 채 멈춘 문, 감지된 것 없음, 버튼을 새로 누름 → 움직이지 않는다 (`Btn`=참, `pre(BtnPrev)`=거짓, `LimOpen`=참, `LimClose`=거짓, `Beam`=거짓, `pre(Motor)`=Stop, `pre(Fault)`=참) | `Motor`=Stop | 승인 · 담당자 · 2026-12-24 |
| DOOR-S168 | 고장 상태, 열리다 중간에 멈춘 문, 외출 잠금 켜짐, 감지된 것 없음, 버튼을 새로 누름 → 움직이지 않는다 (`Btn`=참, `pre(BtnPrev)`=거짓, `LimOpen`=거짓, `LimClose`=거짓, `Beam`=거짓, `Lock`=참, `pre(Motor)`=Stop, `pre(LastDir)`=Open, `pre(Fault)`=참) | `Motor`=Stop | 승인 · 담당자 · 2026-12-24 |
| DOOR-S172 | 고장 상태, 닫히다 중간에 멈춘 문, 외출 잠금 꺼짐, 버튼을 새로 누름 → 움직이지 않는다 (`Btn`=참, `pre(BtnPrev)`=거짓, `LimOpen`=거짓, `LimClose`=거짓, `Lock`=거짓, `pre(Motor)`=Stop, `pre(LastDir)`=Close, `pre(Fault)`=참) | `Motor`=Stop | 승인 · 담당자 · 2026-12-24 |
| DOOR-S77 | 고장 상태, 5초를 다 채워 누른 것으로 기록된 채 버튼을 새로 누름(실제로는 함께 일어나지 않음), 마지막 구동은 여는 방향, 감지된 상태, 닫힘 리밋 안 들어옴 → 고장은 풀리지 않고 누른 시간을 1주기부터 다시 세며 경고음이 1초 울린다 (`Btn`=참, `pre(BtnPrev)`=거짓, `LimClose`=거짓, `Beam`=참, `pre(Motor)`=Stop, `pre(LastDir)`=Open, `pre(Fault)`=참, `pre(HoldCount)`=50) | `Motor`=Stop, `BuzzLeft`=10, `Fault`=참, `HoldCount`=1 | 확인 필요 |
| DOOR-S78 | 고장 상태가 아님, 마지막 구동이 여는 방향인 멈춘 문, 감지된 상태, 1초 경고음이 0.6초 남음, 버튼은 떼어져 있음 → 멈춰 있고 경고음은 남은 만큼만 울린다 (`Btn`=거짓, `LimClose`=거짓, `Beam`=참, `pre(Motor)`=Stop, `pre(LastDir)`=Open, `pre(BtnPrev)`=거짓, `pre(BuzzLeft)`=6, `pre(WaitCount)`=0, `pre(Fault)`=거짓) | `Motor`=Stop, `BuzzLeft`=5 | 확인 필요 |
| DOOR-S84 | 고장 상태가 아님, 마지막 구동이 여는 방향인 멈춘 문, 감지된 상태, 1초 경고음이 0.6초 남음, 앞서 누른 버튼을 계속 누르고 있음, 고장을 푸는 누름 5초가 기록되어 있음(실제로는 고장이 아니면 기록되지 않음) → 멈춰 있고 경고음은 남은 만큼만 울리며 고장이 아니다 (`Btn`=참, `LimClose`=거짓, `Beam`=참, `pre(Motor)`=Stop, `pre(LastDir)`=Open, `pre(BtnPrev)`=참, `pre(BuzzLeft)`=6, `pre(WaitCount)`=0, `pre(Fault)`=거짓, `pre(HoldCount)`=50) | `Motor`=Stop, `BuzzLeft`=5, `Fault`=거짓 | 확인 필요 |
| DOOR-S85 | 고장 상태가 아님, 완전히 열려 멈춘 문(마지막 구동은 닫는 방향), 외출 잠금 꺼짐, 감지된 상태, 버튼을 새로 누름 → 움직이지 않고 경고음이 1초 울린다 (`Btn`=참, `pre(BtnPrev)`=거짓, `LimOpen`=참, `LimClose`=거짓, `Beam`=참, `Lock`=거짓, `pre(Motor)`=Stop, `pre(LastDir)`=Close, `pre(WaitCount)`=0, `pre(Fault)`=거짓) | `Motor`=Stop, `BuzzLeft`=10 | 확인 필요 |
| DOOR-S86 | 고장 상태가 아님, 열리다 중간에 멈춘 문, 외출 잠금 꺼짐, 감지된 상태, 버튼을 새로 누름 → 움직이지 않고 경고음이 1초 울린다 (`Btn`=참, `pre(BtnPrev)`=거짓, `LimOpen`=거짓, `LimClose`=거짓, `Beam`=참, `Lock`=거짓, `pre(Motor)`=Stop, `pre(LastDir)`=Open, `pre(WaitCount)`=0, `pre(Fault)`=거짓) | `Motor`=Stop, `BuzzLeft`=10 | 확인 필요 |
| DOOR-S87 | 고장 상태가 아님, 닫히다 중간에 멈춘 문, 외출 잠금 켜짐, 감지된 상태, 버튼을 새로 누름 → 움직이지 않고 경고음이 1초 울린다 (`Btn`=참, `pre(BtnPrev)`=거짓, `LimOpen`=거짓, `LimClose`=거짓, `Beam`=참, `Lock`=참, `pre(Motor)`=Stop, `pre(LastDir)`=Close, `pre(WaitCount)`=0, `pre(Fault)`=거짓) | `Motor`=Stop, `BuzzLeft`=10 | 확인 필요 |
| DOOR-S89 | 고장 상태, 닫힌 채 멈춘 문, 외출 잠금 켜짐, 4.9초 누른 것으로 기록된 채 버튼을 새로 누름(실제로는 함께 일어나지 않음) → 움직이지 않고 경고음이 1초 울리며 고장은 그대로이고 누른 시간을 1주기부터 다시 센다 (`Btn`=참, `pre(BtnPrev)`=거짓, `LimOpen`=거짓, `LimClose`=참, `Lock`=참, `pre(Motor)`=Stop, `pre(Fault)`=참, `pre(HoldCount)`=49) | `Motor`=Stop, `BuzzLeft`=10, `Fault`=참, `HoldCount`=1 | 확인 필요 |
| DOOR-S99 | 고장 상태가 아님, 닫힌 채 멈춘 문, 외출 잠금 켜짐, 1초 경고음이 0.6초 남음, 버튼은 떼어져 있음 → 멈춰 있고 경고음은 남은 만큼만 울린다 (`Btn`=거짓, `LimOpen`=거짓, `LimClose`=참, `Lock`=참, `pre(Motor)`=Stop, `pre(BtnPrev)`=거짓, `pre(BuzzLeft)`=6, `pre(WaitCount)`=0, `pre(Fault)`=거짓) | `Motor`=Stop, `BuzzLeft`=5 | 확인 필요 |
| DOOR-S151 | 고장 상태가 아님, 닫힌 채 멈춘 문, 외출 잠금 켜짐, 1초 경고음이 0.6초 남음, 앞서 누른 버튼을 계속 누르고 있음, 고장을 푸는 누름 1주기가 기록되어 있음(실제로는 고장이 아니면 기록되지 않음) → 멈춰 있고 경고음은 남은 만큼만 울리며 누른 시간은 지운다 (`Btn`=참, `LimOpen`=거짓, `LimClose`=참, `Lock`=참, `pre(Motor)`=Stop, `pre(BtnPrev)`=참, `pre(BuzzLeft)`=6, `pre(WaitCount)`=0, `pre(Fault)`=거짓, `pre(HoldCount)`=1) | `Motor`=Stop, `BuzzLeft`=5, `HoldCount`=0 | 확인 필요 |
| DOOR-S152 | 고장 상태, 30초를 다 열던 중으로 기록되어 있음(실제로는 고장이면 멈춰 있음), 두 리밋 모두 안 들어옴, 5초를 채워 누르던 버튼을 뗌 → 고장은 그대로이고 누른 시간은 지운다 (`Btn`=거짓, `LimOpen`=거짓, `LimClose`=거짓, `pre(Motor)`=Open, `pre(RunCount)`=300, `pre(BtnPrev)`=참, `pre(Fault)`=참, `pre(HoldCount)`=50) | `Fault`=참, `HoldCount`=0 | 확인 필요 |
| DOOR-S153 | 고장 상태가 아님, 29.9초째 닫히는 중, 닫힘 리밋 안 들어옴, 감지도 누름도 없음 → 아직 고장이 아니다 (`Btn`=거짓, `LimClose`=거짓, `Beam`=거짓, `pre(Motor)`=Close, `pre(RunCount)`=299, `pre(Fault)`=거짓) | `Fault`=거짓 | 확인 필요 |
| DOOR-S155 | 고장 상태가 아님, 버튼을 처음부터 계속 누른 채 30초를 다 열었는데 열림 리밋이 안 들어옴 → 고장이 된다 (`Btn`=참, `pre(BtnPrev)`=참, `LimOpen`=거짓, `pre(Motor)`=Open, `pre(RunCount)`=300, `pre(Fault)`=거짓) | `Fault`=참 | 승인 · 담당자 · 2026-12-24 |
| DOOR-S160 | 고장 상태, 닫는 중으로 기록되어 있음(실제로는 고장이면 멈춰 있음), 닫힘 리밋 안 들어옴, 감지된 것 없음, 구동한 지 10초, 1초 경고음이 0.6초 남음, 버튼을 4.9초 누르고 있음 → 닫는 방향을 유지하고 고장은 그대로이며 누른 시간은 5초가 된다 (`Btn`=참, `LimClose`=거짓, `Beam`=거짓, `pre(Motor)`=Close, `pre(RunCount)`=100, `pre(BtnPrev)`=참, `pre(BuzzLeft)`=6, `pre(Fault)`=참, `pre(HoldCount)`=49) | `Motor`=Close, `BuzzLeft`=5, `Fault`=참, `HoldCount`=50 | 확인 필요 |
| DOOR-S163 | 고장 상태가 아님, 두 리밋이 함께 들어온 채 멈춘 문, 외출 잠금 꺼짐, 감지된 것 없음, 버튼을 새로 누름 → 움직이지 않는다 (`Btn`=참, `pre(BtnPrev)`=거짓, `LimOpen`=참, `LimClose`=참, `Beam`=거짓, `Lock`=거짓, `pre(Motor)`=Stop, `pre(WaitCount)`=0, `pre(Fault)`=거짓) | `Motor`=Stop | 확인 필요 |
| DOOR-S164 | 고장 상태가 아님, 닫힌 채 멈춘 문, 외출 잠금 꺼짐, 버튼은 떼어져 있음 → 멈춰 있다 (`Btn`=거짓, `LimOpen`=거짓, `LimClose`=참, `Lock`=거짓, `pre(Motor)`=Stop, `pre(BtnPrev)`=거짓, `pre(WaitCount)`=0, `pre(Fault)`=거짓) | `Motor`=Stop | 확인 필요 |
| DOOR-S165 | 고장 상태가 아님, 열리던 문에 열림 리밋이 들어오는 순간 버튼을 새로 누름, 감지된 것 없음 → 멈추고 자동으로 닫을 시간을 1주기부터 재며 고장이 아니다 (`Btn`=참, `pre(BtnPrev)`=거짓, `LimOpen`=참, `LimClose`=거짓, `Beam`=거짓, `pre(Motor)`=Open, `pre(WaitCount)`=0, `pre(Fault)`=거짓) | `Motor`=Stop, `WaitCount`=1, `Fault`=거짓 | 승인 · 담당자 · 2026-12-24 |
| DOOR-S167 | 고장 상태가 아님, 중간에서 열리는 중, 외출 잠금 켜짐, 감지된 것 없음, 버튼을 새로 누름 → 멈춘다 (`Btn`=참, `pre(BtnPrev)`=거짓, `LimOpen`=거짓, `LimClose`=거짓, `Beam`=거짓, `Lock`=참, `pre(Motor)`=Open, `pre(LastDir)`=Open, `pre(WaitCount)`=0, `pre(Fault)`=거짓) | `Motor`=Stop | 확인 필요 |
| DOOR-S169 | 고장 상태가 아님, 열리다 중간에 멈춘 문, 외출 잠금 켜짐, 감지된 것 없음, 버튼은 떼어져 있음 → 멈춰 있다 (`Btn`=거짓, `LimOpen`=거짓, `LimClose`=거짓, `Beam`=거짓, `Lock`=참, `pre(Motor)`=Stop, `pre(LastDir)`=Open, `pre(BtnPrev)`=거짓, `pre(WaitCount)`=0, `pre(Fault)`=거짓) | `Motor`=Stop | 확인 필요 |
| DOOR-S170 | 고장 상태가 아님, 열리다 중간에 멈춘 문, 감지된 것 없음, 앞서 누른 버튼을 계속 누르고 있음 → 멈춰 있다 (`Btn`=참, `LimOpen`=거짓, `LimClose`=거짓, `Beam`=거짓, `pre(Motor)`=Stop, `pre(LastDir)`=Open, `pre(BtnPrev)`=참, `pre(WaitCount)`=0, `pre(Fault)`=거짓) | `Motor`=Stop | 확인 필요 |
| DOOR-S171 | 고장 상태가 아님, 중간에서 닫히는 중, 외출 잠금 꺼짐, 버튼을 새로 누름 → 멈춘다 (`Btn`=참, `pre(BtnPrev)`=거짓, `LimOpen`=거짓, `LimClose`=거짓, `Lock`=거짓, `pre(Motor)`=Close, `pre(LastDir)`=Close, `pre(WaitCount)`=0, `pre(Fault)`=거짓) | `Motor`=Stop | 확인 필요 |
| DOOR-S173 | 고장 상태가 아님, 닫히다 중간에 멈춘 문, 외출 잠금 꺼짐, 버튼은 떼어져 있음 → 멈춰 있다 (`Btn`=거짓, `LimOpen`=거짓, `LimClose`=거짓, `Lock`=거짓, `pre(Motor)`=Stop, `pre(LastDir)`=Close, `pre(BtnPrev)`=거짓, `pre(WaitCount)`=0, `pre(Fault)`=거짓) | `Motor`=Stop | 확인 필요 |
| DOOR-S174 | 고장 상태가 아님, 닫히다 중간에 멈춘 문, 외출 잠금 꺼짐, 앞서 누른 버튼을 계속 누르고 있음 → 멈춰 있다 (`Btn`=참, `LimOpen`=거짓, `LimClose`=거짓, `Lock`=거짓, `pre(Motor)`=Stop, `pre(LastDir)`=Close, `pre(BtnPrev)`=참, `pre(WaitCount)`=0, `pre(Fault)`=거짓) | `Motor`=Stop | 확인 필요 |
| DOOR-S175 | 고장 상태, 전원이 켜진 뒤 움직인 적 없이 중간에 있는 문으로 기록됨(실제로는 움직인 적이 없으면 고장도 없음), 외출 잠금 꺼짐, 버튼을 새로 누름 → 움직이지 않는다 (`Btn`=참, `pre(BtnPrev)`=거짓, `LimOpen`=거짓, `LimClose`=거짓, `Lock`=거짓, `pre(Motor)`=Stop, `pre(LastDir)`=None, `pre(Fault)`=참) | `Motor`=Stop | 확인 필요 |
| DOOR-S176 | 고장 상태가 아님, 전원이 켜진 뒤 움직인 적 없이 완전히 열려 있는 문, 외출 잠금 꺼짐, 감지된 상태, 버튼을 새로 누름 → 움직이지 않는다 (`Btn`=참, `pre(BtnPrev)`=거짓, `LimOpen`=참, `LimClose`=거짓, `Beam`=참, `Lock`=거짓, `pre(Motor)`=Stop, `pre(LastDir)`=None, `pre(WaitCount)`=0, `pre(Fault)`=거짓) | `Motor`=Stop | 확인 필요 |
| DOOR-S177 | 고장 상태가 아님, 전원이 켜진 뒤 움직인 적 없이 중간에 있는 문, 외출 잠금 꺼짐, 버튼은 떼어져 있음 → 멈춰 있다 (`Btn`=거짓, `LimOpen`=거짓, `LimClose`=거짓, `Lock`=거짓, `pre(Motor)`=Stop, `pre(LastDir)`=None, `pre(BtnPrev)`=거짓, `pre(WaitCount)`=0, `pre(Fault)`=거짓) | `Motor`=Stop | 확인 필요 |
| DOOR-S178 | 고장이 아닌데 고장 램프가 켜져 있음 → 있어서는 안 된다 (`Fault`=거짓, `FaultLamp`=참) | 허용 안 됨 | 확인 필요 |
| DOOR-S179 | 고장 상태, 버튼은 떼어져 있음, 1초 경고음이 0.6초 남음 → 경고음은 남은 만큼만 울리고 누른 시간은 0이다 (`Btn`=거짓, `pre(BtnPrev)`=거짓, `pre(BuzzLeft)`=6, `pre(Fault)`=참) | `BuzzLeft`=5, `HoldCount`=0 | 확인 필요 |
| DOOR-S180 | 고장 상태, 새로 누른 버튼을 한 주기 만에 뗌 → 누른 시간을 지운다 (`Btn`=거짓, `pre(BtnPrev)`=참, `pre(Fault)`=참, `pre(HoldCount)`=1) | `HoldCount`=0 | 확인 필요 |
| DOOR-S181 | 고장 상태, 버튼을 새로 누른 다음 주기에도 누르고 있음 → 누른 시간이 2주기가 된다 (`Btn`=참, `pre(BtnPrev)`=참, `pre(Fault)`=참, `pre(HoldCount)`=1) | `HoldCount`=2 | 확인 필요 |
| DOOR-S182 | 고장 상태, 고장이 나기 전부터 누르고 있던 버튼을 계속 누르고 있음 → 누른 시간을 세지 않는다 (`Btn`=참, `pre(BtnPrev)`=참, `pre(Fault)`=참, `pre(HoldCount)`=0) | `HoldCount`=0 | 승인 · 담당자 · 2026-12-24 |
| DOOR-S183 | 고장 상태가 아님, 30초를 다 열었는데 열림 리밋이 안 들어옴, 버튼은 떼어져 있음 → 멈추고 고장이 되며 고장 램프가 켜진다 (`Btn`=거짓, `pre(BtnPrev)`=거짓, `LimOpen`=거짓, `pre(Motor)`=Open, `pre(RunCount)`=300, `pre(Fault)`=거짓) | `Motor`=Stop, `Fault`=참, `FaultLamp`=참 | 승인 · 담당자 · 2026-12-24 |

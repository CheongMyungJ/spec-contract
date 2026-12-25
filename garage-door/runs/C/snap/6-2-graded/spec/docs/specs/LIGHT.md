<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# LIGHT 차고 조명

문의 움직임과 자동으로 닫히기 전 경고음에 따라 차고 조명을 켜고 끄고 깜빡이는 동작을 정합니다. 문과 경고음의 동작은 DOOR가 정하고 이 Spec은 바꾸지 않습니다.

상태: active · 요구사항 7개 · 계약이 있는 요구사항 7개

## 요구사항

### LIGHT-001 문이 움직이는 동안 켜기

**While** `Motor`가 Open이거나 Close인 동안, 개폐기 제어기는 `Light`를 참으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 문이 움직일 때 주변이 보여야 한다
- **검증:** 시험: motor가 1이나 2인 모든 주기에 light=1. 꺼져 있던 조명은 문이 움직이기 시작한 바로 그 주기에 켜짐. 감지되어 motor가 2에서 1로 바뀌는 주기에도 1. lock_sw가 0일 때와 1일 때가 같음
- **출처:** REQ-10, REQ-10-A3, REQ-10-A5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Motor != 'Stop'` | `Light` | 조건부 증명 |

### LIGHT-002 멈춘 뒤 남은 시간 동안 켜 두기

**While** `Motor`가 Stop이고 `LightLeft`가 1 이상인 동안, 개폐기 제어기는 `Light`를 참으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 문이 멈춘 뒤에도 사람이 드나들고 정리할 시간이 필요하다
- **검증:** 시험: 움직이던 문이 멈춘 주기를 1번째로 세어 문이 다시 움직이지 않으면 600번째까지 light=1, 601번째에 0. 그 사이에 beam_blocked나 lock_sw가 바뀌거나 문을 움직이지 않는 누름이 있어도 같음
- **출처:** REQ-10, REQ-10-A5, REQ-15-A5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Motor == 'Stop' and LightLeft >= 1` | `Light` | 조건부 증명 |

### LIGHT-003 멈춘 때부터 1분 재기 시작

**While** `Motor`의 직전 값이 Open이거나 Close인 동안, **When** `Motor`가 Stop이 되면, 개폐기 제어기는 `LightLeft`를 600으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 멈출 때마다 1분을 처음부터 재야 한다
- **검증:** 시험: 멈춘 지 300주기 뒤에 문을 다시 움직였다가 멈추면, 나중에 멈춘 주기를 1번째로 세어 600번째까지 light=1, 601번째에 0
- **출처:** REQ-10, REQ-11, REQ-10-A5, REQ-15-A5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(Motor) != 'Stop' and Motor == 'Stop'` | `LightLeft == 600` | 조건부 증명 |

### LIGHT-004 조명의 남은 시간 줄이기

**While** `Motor`와 `Motor`의 직전 값이 모두 Stop인 동안, 개폐기 제어기는 `LightLeft`를 직전 값이 1 이상이면 직전 값에서 1을 뺀 값으로, 아니면 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 조명은 1분 뒤에 꺼져야 한다
- **검증:** 시험: LIGHT-002와 LIGHT-007의 시험으로 확인
- **출처:** REQ-10, REQ-14, REQ-10-A5, REQ-15-A5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(Motor) == 'Stop' and Motor == 'Stop'` | `LightLeft == (pre(LightLeft) - 1 if pre(LightLeft) >= 1 else 0)` | 조건부 증명 |

### LIGHT-005 문이 움직이면 조명의 남은 시간 지우기

**While** `Motor`가 Open이거나 Close인 동안, 개폐기 제어기는 `LightLeft`를 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 전에 재던 1분이 남아 있으면 안 된다
- **검증:** 시험: LIGHT-003의 시험으로 확인
- **출처:** REQ-11, REQ-10-A5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Motor != 'Stop'` | `LightLeft == 0` | 조건부 증명 |

### LIGHT-006 자동으로 닫히기 전 경고음 동안 깜빡이기

**While** `Motor`가 Stop이고 `LightLeft`가 0이고 `WaitCount`가 3001 이상인 동안, 개폐기 제어기는 `Light`를 `WaitCount`에서 3001을 뺀 값을 10으로 나눈 몫이 짝수이면 참으로, 홀수이면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 문이 곧 닫힌다는 것을 눈으로도 알 수 있어야 한다
- **검증:** 시험: 완전히 열려 멈춘 주기를 1번째로 세어 3001~3010번째 light=1, 3011~3020번째 0, 3021~3030번째 1, 3031~3040번째 0, 3041~3050번째 1이고, 닫히기 시작하는 3051번째부터 움직이는 동안 1
- **출처:** REQ-12, REQ-10-A5, REQ-17, REQ-15-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Motor == 'Stop' and LightLeft == 0 and WaitCount >= 3001` | `Light == (((WaitCount - 3001) // 10) % 2 == 0)` | 조건부 증명 |

### LIGHT-007 그 밖에는 끄기

**While** `Motor`가 Stop이고 `LightLeft`가 0이고 `WaitCount`가 3000 이하인 동안, 개폐기 제어기는 `Light`를 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 멈춘 지 1분이 지났거나 경고가 취소되었거나 전원이 막 켜졌으면 조명을 켜 둘 까닭이 없다
- **검증:** 시험: ctrl_init 뒤 문이 움직이기 전까지, 조용히 기다리는 5분 가운데 1분이 지난 뒤에 각각 light=0. 완전히 열려 멈춘 주기를 1번째로 세어 3005번째 주기에 새로 누름, beam_blocked=1, lim_open=0, lim_close=1을 각각 넣으면 그 주기에 light=0, buzzer=0, motor=0. 3051번째 주기에 넣어도 같음
- **출처:** REQ-10, REQ-13, REQ-14, REQ-13-A1, REQ-10-A3, REQ-10-A5, REQ-15-A5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Motor == 'Stop' and LightLeft == 0 and WaitCount <= 3000` | `not Light` | 조건부 증명 |

## 증명된 성질

| ID | 성질 | 식 | 판정 |
|---|---|---|---|
| LIGHT-P1 | 문이 움직이는 주기와 움직이던 문이 멈춘 바로 그 주기에는 조명이 켜져 있다. 켜져 있던 조명은 문이 멈춘 뒤 1분의 남은 시간이 1주기 넘게 남았으면 다음 주기에도 켜져 있다 | `implies(Motor != 'Stop' or pre(Motor) != 'Stop', Light) and implies(pre(LightLeft) >= 2, Light)` | 증명됨 (1단계 귀납) |
| LIGHT-P2 | 문이 멈춰 있고 자동으로 닫히기 전 경고음도 울리지 않는데 조명이 켜져 있으면, 문이 이번 주기에 막 멈췄거나 남은 시간이 1주기 이상이면서 직전 주기보다 줄었다. 남은 시간은 600주기(1분)를 넘지 않는다 | `LightLeft <= 600 and implies(Motor == 'Stop' and WaitCount <= 3000 and Light, pre(Motor) != 'Stop' or (LightLeft >= 1 and LightLeft < pre(LightLeft)))` | 증명됨 (2단계 귀납) |
| LIGHT-P3 | 자동으로 닫히기 전 경고음이 울리기 시작하는 주기에 꺼져 있던 조명이 켜지고, 울리는 동안에는 울리기 시작한 때부터 10주기(1초)가 지날 때마다 그리고 그때만 켜짐과 꺼짐이 바뀐다. 문이 멈춘 뒤 1분의 남은 시간이 있는 동안에는 자동으로 닫으려고 기다린 시간과 그 남은 시간의 합이 601주기를 넘지 않는다 | `implies(WaitCount == 3001, Light and not pre(Light)) and implies(WaitCount >= 3002, iff(changed(Light), WaitCount in {3011, 3021, 3031, 3041})) and implies(LightLeft >= 1, WaitCount + LightLeft <= 601)` | 증명됨 (2단계 귀납) |
| LIGHT-P4 | 자동으로 닫히기 전 경고음이 울리던 문이 닫히지 않고 경고음이 그치면 그 주기에 조명이 꺼진다. 문이 멈춘 뒤 1분의 남은 시간이 있는 동안에는 자동으로 닫으려고 기다린 시간과 그 남은 시간의 합이 601주기를 넘지 않는다 | `implies(pre(WaitCount) >= 3001 and WaitCount <= 3000 and Motor == 'Stop', not Light) and implies(LightLeft >= 1, WaitCount + LightLeft <= 601)` | 증명됨 (2단계 귀납) |

## 확인한 상황

솔버가 조건마다 경계의 안팎을 골라 사람에게 보여 준 예입니다. 빌드할 때마다 계약이 지금도 같은 결과를 내는지 다시 증명합니다.

| ID | 상황 | 결과 | 사람 확인 |
|---|---|---|---|
| LIGHT-S1 | 문이 멈춘 채 조명의 남은 시간이 직전 주기에 2주기였음 → 문은 그대로 멈춰 있고 조명은 1분의 마지막 주기로 켜져 있다 (`WaitCount`=500, `pre(LightLeft)`=2) | `Motor`=Stop, `Light`=참, `LightLeft`=1 | 승인 · 담당자 · 2026-12-24 |
| LIGHT-S2 | 닫히다 중간에 멈춘 문, 외출 잠금 꺼짐, 조명의 남은 시간 50초에 다시 움직이기 시작함 → 문이 열리고 재던 1분은 지워진다 (`LimOpen`=거짓, `Lock`=거짓, `RunCount`=1, `pre(LastDir)`=Close, `pre(LightLeft)`=500) | `Motor`=Open, `LightLeft`=0 | 승인 · 담당자 · 2026-12-24 |
| LIGHT-S3 | 직전 주기가 1분의 마지막 주기였고 이번 주기에 조명이 꺼짐 → 문은 멈춰 있고 남은 시간은 0이다 (`Light`=거짓, `pre(LightLeft)`=1) | `Motor`=Stop, `LightLeft`=0 | 승인 · 담당자 · 2026-12-24 |
| LIGHT-S5 | 완전히 열린 문의 닫히기 전 경고음이 울린 지 딱 1초가 지남 → 조명이 꺼지고 경고음은 계속 울린다 (`Buzzer`=참, `BuzzLeft`=0, `pre(WaitCount)`=3010, `pre(LightLeft)`=0) | `Motor`=Stop, `WaitCount`=3011, `Light`=거짓, `LightLeft`=0 | 승인 · 담당자 · 2026-12-24 |
| LIGHT-S6 | (LIGHT-P4에 따라 실제로는 일어나지 않음) 1분 조명이 2주기 남은 채 닫히기 전 경고음이 울리기 시작함 → 조명은 켜져 있다 (`Btn`=거짓, `Buzzer`=참, `pre(Buzzer)`=거짓, `pre(LightLeft)`=2) | `Motor`=Stop, `WaitCount`=3001, `Light`=참, `LightLeft`=1 | 확인 필요 |
| LIGHT-S7 | 완전히 열린 채 5분이 지나 경고음이 막 울리기 시작함, 조명은 꺼져 있었음 → 조명이 켜진다 (`Btn`=거짓, `Buzzer`=참, `pre(Buzzer)`=거짓, `pre(LightLeft)`=0) | `Motor`=Stop, `WaitCount`=3001, `Light`=참, `LightLeft`=0 | 승인 · 담당자 · 2026-12-24 |
| LIGHT-S8 | 완전히 열린 문이 조용히 기다리는 5분의 마지막 주기, 버튼과 감지 없음, 1분 조명은 이미 끝남 → 조명은 꺼져 있다 (`Btn`=거짓, `LimOpen`=참, `LimClose`=거짓, `Beam`=거짓, `pre(WaitCount)`=2999, `pre(LightLeft)`=0) | `Motor`=Stop, `WaitCount`=3000, `Light`=거짓, `LightLeft`=0 | 승인 · 담당자 · 2026-12-24 |
| LIGHT-S9 | 닫히기 전 경고음이 막 울리기 시작한 주기에 조명이 꺼져 있음 → 허용되지 않는다. 켜는 것부터 시작한다 (`Motor`=Stop, `WaitCount`=3001, `Light`=거짓, `LightLeft`=0) | 허용 안 됨 | 승인 · 담당자 · 2026-12-24 |
| LIGHT-S11 | 완전히 열려 멈춘 문, 버튼과 감지 없음, 열린 채 기다린 시간 9.9초, 조명의 남은 시간 2주기 → 조명은 켜져 있고 1주기 남는다 (`Btn`=거짓, `LimOpen`=참, `LimClose`=거짓, `Beam`=거짓, `pre(WaitCount)`=99, `pre(LightLeft)`=2) | `Motor`=Stop, `WaitCount`=100, `Light`=참, `LightLeft`=1 | 승인 · 담당자 · 2026-12-24 |
| LIGHT-S14 | 닫히기 전 경고음이 2.5초째 울리며 조명이 켜져 있던 중 버튼 누름 없이 문 아래에 무언가 감지됨 → 문은 열린 채이고 경고음과 조명이 바로 꺼진다 (`Beam`=참, `Btn`=거짓, `pre(Motor)`=Stop, `pre(WaitCount)`=3025, `pre(BuzzLeft)`=0, `pre(LightLeft)`=0) | `Motor`=Stop, `WaitCount`=0, `Buzzer`=거짓, `Light`=거짓 | 승인 · 담당자 · 2026-12-24 |
| LIGHT-S15 | 닫히기 전 경고음이 2.5초째 울리며 조명이 켜져 있던 중 버튼을 새로 누름, 완전히 열려 있고 감지 없음 → 닫기가 취소되고 경고음과 조명이 바로 꺼지며 5분을 다시 잰다 (`Beam`=거짓, `Btn`=참, `pre(BtnPrev)`=거짓, `LimOpen`=참, `LimClose`=거짓, `pre(Motor)`=Stop, `pre(WaitCount)`=3025, `pre(BuzzLeft)`=0, `pre(LightLeft)`=0) | `Motor`=Stop, `WaitCount`=1, `Buzzer`=거짓, `Light`=거짓 | 승인 · 담당자 · 2026-12-24 |
| LIGHT-S16 | 닫히기 전 경고음 5초가 모두 끝남, 완전히 열려 있고 버튼과 감지 없음 → 문이 닫히기 시작하고 조명은 이어서 켜져 있다 (`Beam`=거짓, `Btn`=거짓, `LimOpen`=참, `LimClose`=거짓, `pre(Motor)`=Stop, `pre(WaitCount)`=3050) | `Motor`=Close, `Light`=참, `LightLeft`=0 | 승인 · 담당자 · 2026-12-24 |

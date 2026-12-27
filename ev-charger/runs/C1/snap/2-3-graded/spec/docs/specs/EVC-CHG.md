<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# EVC-CHG 커넥터 하나의 충전 제어

충전의 시작, 기다림, 완료, 정지, 차단과 그때의 전류와 표시등을 정하고, 집 전체 전류가 한도를 넘지 않게 합니다. 충전기를 끊어도 다른 전기 제품만으로 한도를 넘는 것은 제어기가 막을 수 없습니다. 검증 기준에 집의 여유를 따로 적지 않은 것은 여유가 넉넉한 때(집 한도 1000, 집 전류 0)를 말합니다. 여유는 집 한도에서 집 전류를 뺀 값입니다. 문장의 "직전 주기"는 100ms 전에 불린 `ctrl_step`, 직전 값이 없는 첫 주기에는 사전에 적힌 처음 값입니다. 모든 출력은 입력을 읽은 바로 그 주기에 냅니다.

상태: active · 요구사항 50개 · 계약이 있는 요구사항 49개

## 요구사항

### CHG-001 시작 요청으로 충전 시작

**While** `Car`가 `Request`이고 `RoomOk`가 참이고 직전 주기의 `Paused`가 거짓인 동안, **When** `StartReq`가 참이면, 충전 제어기는 같은 주기에 `Relay`를 참으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 사용자가 시작했고 차가 전기를 요구하며 집에 여유가 있으면 바로 충전되어야 한다
- **검증:** 시험: 집 한도 500, 집 전류 100, 차 상태 2에서 시작을 새로 누른 그 주기에 릴레이 1이 된다. 집 전류가 440이어도 1이고 441이면 0이다. 정지 버튼으로 멈춘 뒤 시작을 계속 누른 채 정지를 떼면 떼어진 것이 읽힌 그 주기에 1이 된다
- **출처:** REQ-1.2, REQ-1.4-A1, REQ-1.5-A1, REQ-1.2-A2, REQ-1.2-A3, REQ-1.3-A1, REQ-1.4-A5, REQ-2.4, REQ-2.7, REQ-2.2-A3, REQ-2.6-A11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `StartReq and Car == 'Request' and RoomOk and not pre(Paused)` | `Relay` | 조건부 증명 |

### CHG-018 기다리던 차가 준비되면 충전 시작

**While** 직전 주기의 `Pending`이 참이고 `StopBtn`이 거짓이고 `RoomOk`가 참인 동안, **When** `Car`가 `Request`이면, 충전 제어기는 시작 버튼과 관계없이 같은 주기에 `Relay`를 참으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 시작을 눌러 둔 사용자가 다시 돌아와 누르지 않아도 되게 한다
- **검증:** 시험: 차 상태 1에서 시작을 눌렀다 떼고 60.0초 안에 상태가 2가 되면 집의 여유가 60 이상일 때 그 주기에 릴레이 1이 된다
- **출처:** REQ-1.2-A1, REQ-1.2-A4, REQ-2.4, REQ-2.7

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(Pending) and Car == 'Request' and not StopBtn and RoomOk` | `Relay` | 조건부 증명 |

### CHG-006 충전 계속

**While** 직전 주기의 `Relay`가 참이고 `Car`가 `Request`이고 `RoomOk`가 참이고 `StopBtn`과 `OverCut`이 모두 거짓인 동안, 충전 제어기는 `Relay`를 참으로 유지해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 시작한 충전은 끊을 까닭이 생기기 전까지 이어져야 한다
- **검증:** 시험: 집에 여유가 넉넉하고 케이블 200이면 충전 중 측정값이 201이나 210으로 계속되어도 릴레이 1이다. 집 한도 500, 집 전류 300에서 허용 200, 측정값 201이 10초 이어져도 1이다. 충전 중 집의 여유가 200에서 60으로 줄어도, 차가 5초 안에 전류를 줄이면 릴레이는 계속 1이다. 집 전류가 -1로 60.0초 이어져도 1이다
- **출처:** REQ-1.2, REQ-1.5-A1, REQ-1.5-A4, REQ-1.6-A1, REQ-2.4, REQ-2.4-A1, REQ-2.2-A1, REQ-2.2-A2, REQ-2.2-A6, REQ-2.2-A7

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(Relay) and Car == 'Request' and RoomOk and not StopBtn and not OverCut` | `Relay` | 조건부 증명 |

### CHG-003 정지 버튼으로 충전 끝냄

**When** `StopBtn`이 참이면, 충전 제어기는 시작 버튼이나 차의 상태와 관계없이 같은 주기에 `Relay`와 `Pending`을 모두 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 이벤트
- **근거:** 누구나 바로 전기를 끊을 수 있어야 하고, 기다리던 요청도 함께 취소되어야 한다
- **검증:** 시험: 충전 중 정지가 읽힌 그 주기에 릴레이 0, 전류 0이 되고, 정지를 누르고 있는 동안 시작을 눌러도 0이다
- **출처:** REQ-1.4, REQ-1.4-A1, REQ-1.4-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `StopBtn` | `not Relay and not Pending` | 조건부 증명 |

### CHG-004 허용한 전류보다 많이 쓰는 차 차단

**If** `OverCut`이 참이면, 충전 제어기는 같은 주기에 `Relay`를 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 이상 상황
- **근거:** 차가 허용한 전류를 지키지 않으면 케이블이 과열되거나 집 차단기가 떨어진다
- **검증:** 시험: 케이블 200에서 측정값 211이 이어지면 50번째 주기까지 릴레이 1이고 51번째 주기에 0이 된다. 그 뒤 시작을 새로 누르기 전까지 0이다. 측정값 210이면 계속 이어져도 끊지 않는다. 집 한도 500, 케이블 320에서 집 전류가 100에서 300으로 늘고 차가 계속 320을 쓰면, 허용이 200으로 바뀐 다음 주기부터 세어 51번째 주기에 0이 된다
- **출처:** REQ-1.5-A1, REQ-1.5-A4, REQ-2.4-A1, REQ-2.2-A1, REQ-2.2-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `OverCut` | `not Relay` | 조건부 증명 |

### CHG-025 허용한 전류보다 많이 쓴 시간 세기

**While** `OverDraw`가 참인 동안, 충전 제어기는 `OverTime`을 직전 주기의 값보다 100ms 늘려야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 초과가 얼마나 이어졌는지 알아야 끊을 때를 정할 수 있다
- **검증:** 시험: 집에 여유가 넉넉하고 케이블 200일 때 충전 중 측정값 211이 처음 읽힌 주기에 100ms, 50번째 주기에 5000ms이다. 초과가 이어지는 중에 허용 전류가 또 내려가도 0으로 돌아가지 않고 이어서 센다
- **출처:** REQ-1.5-A1, REQ-2.2-A1, REQ-2.2-A5, REQ-2.4-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `OverDraw` | `OverTime == pre(OverTime) + ms(100)` | 조건부 증명 |

### CHG-026 많이 쓴 시간 되돌리기

**While** `OverDraw`가 거짓인 동안, 충전 제어기는 `OverTime`을 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 이어지지 않은 짧은 초과로 충전이 끊기지 않게 한다
- **검증:** 시험: 케이블 200일 때 측정값 211이 49주기 이어진 뒤 한 주기 210이면 다시 0부터 센다. 초과가 4초 이어지던 중 쉬면 0이 되고, 이은 뒤 0부터 센다
- **출처:** REQ-1.5-A1, REQ-2.2-A4, REQ-2.2-A5, REQ-2.6-A6, REQ-2.4-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not OverDraw` | `OverTime == ms(0)` | 조건부 증명 |

### CHG-005 차가 전기를 요구하지 않으면 끊음

**When** `Car`가 `Request`가 아니면, 충전 제어기는 같은 주기에 `Relay`를 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 이벤트
- **근거:** 다 찼거나 빠졌거나 준비되지 않은 차에 전기가 통하면 안 된다
- **검증:** 시험: 충전 중 차 상태가 3, 1, 0으로 바뀐 그 주기에 릴레이 0이 되고, 상태가 2로 돌아와도 시작을 새로 누르기 전까지 0이다
- **출처:** REQ-1.3, REQ-1.2-A3, REQ-1.2-A5, REQ-1.2-A9

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Car != 'Request'` | `not Relay` | 조건부 증명 |

### CHG-017 시작 요청 없이는 충전하지 않음

**While** `StartReq`가 거짓이고 직전 주기의 `Relay`, `Pending`, `Paused`가 모두 거짓이었던 동안, 충전 제어기는 차의 상태와 관계없이 `Relay`를 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 한 번 끝난 충전이 사람 없이 다시 시작되지 않게 한다
- **검증:** 시험: 시작을 누르지 않으면 상태 2에서도 0이다. 정지, 초과 전류, 완료, 준비 안 됨으로 끊긴 뒤 상태 2가 계속되어도 0이다
- **출처:** REQ-1.2, REQ-1.2-A1, REQ-1.2-A3, REQ-1.3-A1, REQ-1.3-A2, REQ-1.5-A1, REQ-1.2-A2, REQ-1.2-A4, REQ-1.4-A5, REQ-1.2-A9, REQ-2.2-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not StartReq and not pre(Relay) and not pre(Pending) and not pre(Paused)` | `not Relay` | 조건부 증명 |

### CHG-020 준비되지 않은 차의 시작 요청 기억

**While** `Car`가 `NotReady`이고 직전 주기의 `Paused`가 거짓인 동안, **When** `StartReq`가 참이면, 충전 제어기는 같은 주기에 `Pending`을 참으로, `WaitTime`을 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 차가 준비되는 데 시간이 걸려도 사용자가 한 번만 누르면 되게 한다
- **검증:** 시험: 차 상태 1에서 시작을 누른 그 주기에 표시등 4가 된다. 30초 뒤 다시 누르면 그때부터 60초를 새로 센다
- **출처:** REQ-1.2-A1, REQ-1.4-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `StartReq and Car == 'NotReady' and not pre(Paused)` | `Pending and WaitTime == ms(0)` | 조건부 증명 |

### CHG-021 60초 동안 기다림

**While** 직전 주기의 `Pending`이 참이고 `Car`가 `NotReady`이고 `StopBtn`, `StartReq`, `WaitDue`가 모두 거짓인 동안, 충전 제어기는 `Pending`을 참으로 유지하고 `WaitTime`을 직전 주기의 값보다 100ms 늘려야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 정해진 시간 동안 요청을 잊지 않아야 한다
- **검증:** 시험: 차 상태 1에서 시작을 누르고 59.9초가 된 주기까지 표시등 4이다
- **출처:** REQ-1.2-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(Pending) and Car == 'NotReady' and not StopBtn and not StartReq and not WaitDue` | `Pending and WaitTime == pre(WaitTime) + ms(100)` | 조건부 증명 |

### CHG-022 60초가 지나면 요청 취소

**While** `Car`가 `NotReady`이고 `StartReq`가 거짓인 동안, **When** `WaitDue`가 참이면, 충전 제어기는 `Pending`을 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 사용자가 잊은 뒤에 충전이 갑자기 시작되지 않게 한다
- **검증:** 시험: 차 상태 1에서 시작을 누르고 60.0초가 된 주기에도 상태 1이면 표시등 1이 되고, 그 뒤 상태가 2가 되어도 릴레이 0이다
- **출처:** REQ-1.2-A1, REQ-1.2-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `WaitDue and Car == 'NotReady' and not StartReq` | `not Pending` | 조건부 증명 |

### CHG-023 기억할 요청이 없는 때

**While** `Car`가 `NotReady`가 아니거나, 직전 주기의 `Paused`나 이번 주기의 `Paused`가 참이거나, `StartReq`와 직전 주기의 `Pending`이 모두 거짓인 동안, 충전 제어기는 `Pending`을 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 다음에 꽂힌 차가 앞사람의 요청으로 충전되지 않게 한다
- **검증:** 시험: 차가 없을 때나 다 찼을 때 시작을 눌렀다 떼고 차 상태가 1이나 2가 되어도 충전되지 않는다. 기다리는 중에 차를 뺐다 꽂아도 충전되지 않는다
- **출처:** REQ-1.2-A1, REQ-2.6-A2, REQ-2.6-A11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Car != 'NotReady' or pre(Paused) or (not StartReq and not pre(Pending))` | `not Pending` | 조건부 증명 |
| C2 | `Paused` | `not Pending` | 조건부 증명 |

### CHG-024 기다리지 않을 때의 시간

**While** `Pending`이 거짓인 동안, 충전 제어기는 `WaitTime`을 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 다음 요청의 60초를 처음부터 세기 위해서이다
- **검증:** 시험: 취소된 뒤 다시 시작을 누르면 다시 60초를 기다린다
- **출처:** REQ-1.2-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not Pending` | `WaitTime == ms(0)` | 조건부 증명 |

### CHG-002 시작 버튼의 직전 값 기억

충전 제어기는 매 주기에 `StartHeld`를 이번 주기의 `StartBtn`과 같게 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 눌러 둔 버튼 때문에 다음 차의 충전이 저절로 시작되지 않게 한다
- **검증:** 시험: 시작을 누른 채 차를 꽂거나, 누른 채 전원을 넣어도 충전이 시작되지 않는다
- **출처:** REQ-1.2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(StartHeld, StartBtn)` | 증명됨 |

### CHG-019 정지 버튼의 직전 값 기억

충전 제어기는 매 주기에 `StopHeld`를 이번 주기의 `StopBtn`과 같게 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 정지를 떼는 순간을 알아야 계속 누르고 있던 시작을 받을 수 있다
- **검증:** 시험: 정지 버튼으로 멈춘 뒤 시작을 계속 누른 채 정지를 떼면 그 주기에 충전이 시작된다
- **출처:** REQ-1.4-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(StopHeld, StopBtn)` | 조건부 증명 |

### CHG-028 정지를 뗄 때 쓸 수 있는 시작 누름

**While** `StartBtn`과 `PluggedNotFull`이 참이고 `EndedOther`와 `RestCancel`이 모두 거짓인 동안, **If** `UsablePress`나 직전 주기의 `HoldLive`가 참이면, 충전 제어기는 `HoldLive`를 참으로 해야 한다

- **분류:** 안전 · 필수 · EARS 복합
- **근거:** 정지 버튼으로 멈춘 충전은 시작을 계속 누르고 있으면 정지를 떼는 순간 다시 시작해야 한다
- **검증:** 시험: 시작을 누른 채 충전하다가 정지를 눌렀다 떼면 떼어진 것이 읽힌 그 주기에 릴레이 1이 된다. 충전한 적 없는 차 상태 2에서 정지를 누르고 있는 동안 시작을 새로 누르고 정지를 떼어도 1이 된다
- **출처:** REQ-1.4-A1, REQ-1.4-A5, REQ-2.6-A3, REQ-2.6-A11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `StartBtn and PluggedNotFull and not EndedOther and not RestCancel and (UsablePress or pre(HoldLive))` | `HoldLive` | 조건부 증명 |

### CHG-029 정지를 떼어도 쓸 수 없는 시작 누름

**If** `StartBtn`이나 `PluggedNotFull`이 거짓이거나, `EndedOther`나 `RestCancel`이 참이거나, `UsablePress`와 직전 주기의 `HoldLive`가 모두 거짓이면, 충전 제어기는 `HoldLive`를 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 이상 상황
- **근거:** 초과 전류나 차의 사정으로 끝난 충전이 정지 버튼을 눌렀다 떼는 것으로 다시 시작되면 안 된다
- **검증:** 시험: 시작을 누른 채 초과 전류로 끊긴 뒤, 충전 중 차 상태가 1이 되었다가 2가 된 뒤, 60초가 지나 취소된 뒤에 시작을 계속 누른 채 정지를 눌렀다 떼면 릴레이 0이다. 초과 전류로 끊긴 뒤에는 정지를 누르고 있는 동안 시작을 떼었다가 새로 누르고 정지를 떼어도 0이고, 정지를 뗀 뒤에 시작을 새로 누르면 1이 된다. 여유가 없어 쉬는 중에 시작을 누른 채 정지를 눌렀다 떼면, 여유가 생겨도 릴레이 0이고 표시등 1이다
- **출처:** REQ-1.4-A5, REQ-1.2-A9, REQ-1.4-A8, REQ-1.5-A1, REQ-2.6-A3, REQ-2.6-A7, REQ-2.2-A3, REQ-2.6-A11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not StartBtn or not PluggedNotFull or EndedOther or RestCancel or (not UsablePress and not pre(HoldLive))` | `not HoldLive` | 조건부 증명 |

### CHG-030 새로 눌러야 하는 상태로 들어감

**If** `CutOther`가 참이면, 충전 제어기는 같은 주기에 `NeedPress`를 참으로 해야 한다

- **분류:** 안전 · 필수 · EARS 이상 상황
- **근거:** 초과 전류나 준비 안 됨으로 끊겼음을 기억해야 정지를 떼는 순간 다시 시작하지 않게 할 수 있다
- **검증:** 시험: 초과 전류로 끊긴 뒤 정지를 누르고 있는 동안 시작을 새로 누르고 정지를 떼면 릴레이 0이다. 60초가 지나 취소된 뒤 차 상태 2에서 똑같이 하면 1이다
- **출처:** REQ-1.4-A5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CutOther` | `NeedPress` | 조건부 증명 |

### CHG-031 새로 눌러야 하는 상태에서 나옴

**If** `CutOther`가 거짓이고, `StartReq`가 참이거나 `PluggedNotFull`이 거짓이면, 충전 제어기는 같은 주기에 `NeedPress`를 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 새로 시작한 충전을 정지 버튼으로 멈추면 다시 정지를 떼는 순간 시작할 수 있어야 한다
- **검증:** 시험: 초과 전류로 끊긴 뒤 시작을 새로 눌러 충전하다가, 시작을 누른 채 정지를 눌렀다 떼면 릴레이 1이다
- **출처:** REQ-1.4-A5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not CutOther and (StartReq or not PluggedNotFull)` | `not NeedPress` | 조건부 증명 |

### CHG-032 새로 눌러야 하는 상태 유지

**While** `CutOther`와 `StartReq`가 거짓이고 `PluggedNotFull`이 참인 동안, 충전 제어기는 `NeedPress`를 직전 주기의 값과 같게 유지해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 끝난 뒤 시간이 지나도 정지를 떼는 것만으로 다시 시작되면 안 된다
- **검증:** 시험: 초과 전류로 끊긴 지 10분 뒤에 정지를 누르고, 누르고 있는 동안 시작을 새로 누르고, 정지를 떼어도 릴레이 0이다
- **출처:** REQ-1.4-A5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not CutOther and not StartReq and PluggedNotFull` | `iff(NeedPress, pre(NeedPress))` | 조건부 증명 |

### CHG-007 충전을 시작하거나 이을 때 허용 전류

**While** `Relay`가 참이고 직전 주기의 `Relay`가 거짓인 동안, 충전 제어기는 `Offer`를 이번 주기의 `Cable`과 `Room` 가운데 작은 값과 같게 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 케이블과 집 한도가 버티는 안에서 가장 빨리 충전한다
- **검증:** 시험: 집 한도 500, 집 전류 100이면 시작한 주기의 전류 출력이 케이블 200에서 200, 60에서 60, 320에서 320이다. 집 전류 300, 케이블 320이면 200이다
- **출처:** REQ-1.5, REQ-2.2, REQ-2.3, REQ-2.4, REQ-2.2-A2, REQ-2.2-A7

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Relay and not pre(Relay)` | `Offer == min(Cable, Room)` | 조건부 증명 |

### CHG-050 충전하는 동안 허용 전류

**While** 직전 주기와 이번 주기의 `Relay`가 모두 참인 동안, 충전 제어기는 `Offer`를 이번 주기의 `Cable`, 이번 주기의 `Room`, 직전 주기의 `Offer`에 0.1A를 더한 값 가운데 가장 작은 값과 같게 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 모자라면 바로 줄여 집 한도를 지키고, 여유가 늘면 천천히 올려 전류가 출렁이지 않게 한다
- **검증:** 시험: 차의 측정값이 허용 전류를 넘지 않을 때의 기준이다. 집 한도 500, 케이블 320, 집 전류 100으로 320을 주던 중 집 전류가 300이 된 그 주기에 200이 된다. 집 전류가 다시 100이 되면 그 주기에 201, 10주기째에 210, 120주기째에 320이 되고 더 오르지 않는다
- **출처:** REQ-1.5, REQ-2.2, REQ-2.2-A2, REQ-2.2-A7, REQ-2.3, REQ-2.3-A1, REQ-2.4, REQ-2.4-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Relay and pre(Relay)` | `Offer == min(Cable, min(Room, pre(Offer) + dA(1)))` | 조건부 증명 |

### CHG-008 충전 중이 아닐 때 허용 전류

**While** `Relay`가 거짓인 동안, 충전 제어기는 `Offer`를 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 전기가 끊긴 동안 차가 전류를 쓰려 하지 않게 한다
- **검증:** 시험: 릴레이 출력이 0인 모든 주기에 전류 출력도 0이다
- **출처:** REQ-1.3, REQ-1.4, REQ-1.5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not Relay` | `Offer == dA(0)` | 조건부 증명 |

### CHG-009 충전 중 최소 전류

**While** `Relay`가 참인 동안, 충전 제어기는 `Offer`를 60(6A) 이상으로 해야 한다

- **분류:** 제약 · 필수 · EARS 상태
- **근거:** 차들은 6A보다 낮은 전류로는 제대로 충전하지 못한다
- **검증:** 시험: 릴레이 출력이 1인 모든 주기에 전류 출력이 60 이상이다
- **출처:** REQ-1.6, REQ-1.6-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Relay` | `Offer >= dA(60)` | 조건부 증명 |

### CHG-010 차가 없을 때 표시

**While** `Car`가 `NoCar`인 동안, 충전 제어기는 `Lamp`를 `Dark`로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 비어 있는 충전기임을 보인다
- **검증:** 시험: 차 상태 0인 모든 주기에 표시등 0이다
- **출처:** REQ-1.2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Car == 'NoCar'` | `Lamp == 'Dark'` | 조건부 증명 |

### CHG-011 다 찬 차의 완료 표시

**While** `Car`가 `Full`인 동안, 충전 제어기는 충전을 시작한 적이 있는지와 관계없이 `Lamp`를 `Done`으로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 차를 빼도 되는 것을 사용자가 알아야 한다
- **검증:** 시험: 차 상태가 3이 된 그 주기부터 표시등 3이다
- **출처:** REQ-1.3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Car == 'Full'` | `Lamp == 'Done'` | 조건부 증명 |

### CHG-012 충전 중 표시

**While** `Relay`가 참인 동안, 충전 제어기는 `Lamp`를 `Charging`으로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 충전이 시작된 것을 사용자가 알아야 한다
- **검증:** 시험: 릴레이 출력이 1인 모든 주기에 표시등 2이다
- **출처:** REQ-1.5-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Relay` | `Lamp == 'Charging'` | 조건부 증명 |

### CHG-013 기다리는 중 표시

**While** `Pending`이나 `Paused`가 참인 동안, 충전 제어기는 `Lamp`를 `Waiting`으로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 시작 버튼이 먹혔고 차의 준비나 집의 여유를 기다리는 중임을 보인다
- **검증:** 시험: 차 상태 1에서 시작을 누른 그 주기부터 60초가 되기 전까지 표시등 4이다. 충전 중 집의 여유가 59가 된 그 주기부터 여유가 60이 되기 전까지도 4이다
- **출처:** REQ-1.2-A1, REQ-2.5, REQ-2.6-A5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Pending or Paused` | `Lamp == 'Waiting'` | 조건부 증명 |

### CHG-014 완료 표시 유지

**While** `Car`가 `NotReady`이고 `Pending`과 `Paused`가 모두 거짓이고 직전 주기의 `Lamp`가 `Done`이었던 동안, 충전 제어기는 `Lamp`를 `Done`으로 유지해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 다 찬 차가 준비 안 됨으로 바뀌어도 사용자가 끝난 것을 알 수 있어야 한다
- **검증:** 시험: 표시등 3에서 차 상태가 3에서 1로 바뀌면 3이고, 시작을 새로 누르면 4, 상태가 2가 되면 1, 차를 빼면 0이 된다
- **출처:** REQ-1.3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Car == 'NotReady' and not Pending and not Paused and pre(Lamp) == 'Done'` | `Lamp == 'Done'` | 조건부 증명 |

### CHG-015 준비 안 된 차의 꽂혀 있음 표시

**While** `Car`가 `NotReady`이고 `Pending`과 `Paused`가 모두 거짓이고 직전 주기의 `Lamp`가 `Done`이 아니었던 동안, 충전 제어기는 `Lamp`를 `Plugged`로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 차는 꽂혀 있지만 충전하거나 기다리고 있지 않음을 보인다
- **검증:** 시험: 차 상태 1에서 시작을 누르기 전, 충전 중 상태가 1로 바뀐 그 주기, 기다림이 취소된 그 주기에 표시등 1이다
- **출처:** REQ-1.2-A5, REQ-1.2-A1, REQ-2.6-A7, REQ-2.6-A13

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Car == 'NotReady' and not Pending and not Paused and pre(Lamp) != 'Done'` | `Lamp == 'Plugged'` | 조건부 증명 |

### CHG-027 요구하지만 충전하지 않는 차의 표시

**While** `Car`가 `Request`이고 `Relay`와 `Paused`가 모두 거짓인 동안, 충전 제어기는 직전 주기의 표시와 관계없이 `Lamp`를 `Plugged`로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 충전하거나 기다리고 있지 않아 시작을 눌러야 함을 보인다
- **검증:** 시험: 충전 중 정지를 누른 그 주기, 초과 전류로 끊은 그 주기, 완료된 차의 상태가 2로 바뀐 그 주기에 표시등 1이다
- **출처:** REQ-1.3-A2, REQ-1.5-A3, REQ-1.2, REQ-2.6-A7, REQ-2.6-A13

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Car == 'Request' and not Relay and not Paused` | `Lamp == 'Plugged'` | 조건부 증명 |

### CHG-016 전원이 들어올 때의 처음 상태

**When** 전원이 들어와 `ctrl_init`이 불리면, 충전 제어기는 이전 상태와 관계없이 `Relay`, `Pending`, `Paused`, `BeenOn`, `LongRest`, `StopHeld`, `HoldLive`, `NeedPress`를 거짓, `Offer`, `WaitTime`, `OverTime`, `RoomTime`, `LastLoad`를 0, `BadTime`을 60100, `PauseAge`와 `PrevPauseAge`를 3600100, `Lamp`를 `Dark`, `StartHeld`를 참으로 해야 한다

- **분류:** 안전 · 필수 · EARS 이벤트
- **근거:** 정전이 끝났을 때 사람이 없는 곳에서 충전이 저절로 시작되지 않게 한다
- **검증:** 시험: 충전 중 `ctrl_init`을 다시 부르면, 차 상태가 2이고 시작 버튼이 계속 눌려 있어도 다음 주기의 릴레이가 0이고 표시등은 1이다
- **출처:** REQ-1.2-A2, REQ-2.2-A2

**계약 없음 (증명 대상 아님):** 사전에 적은 처음 값으로 증명하므로 단계마다의 계약이 없다. `ctrl_init`에는 출력 인자가 없어 첫 `ctrl_step` 전의 실제 출력은 호출하는 쪽이 맡는다

### CHG-033 집에 여유가 모자라거나 알 수 없으면 끊음

**If** `RoomOk`가 거짓이면, 충전 제어기는 시작 버튼이나 차의 상태와 관계없이 같은 주기에 `Relay`를 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 이상 상황
- **근거:** 차는 6A보다 적게 받을 수 없으므로 남는 전류가 6A도 안 되거나 알 수 없으면 끊어야 집 한도를 지킨다
- **검증:** 시험: 집 한도 500에서 충전 중 집 전류가 440이면 릴레이 1, 441이 된 그 주기에 0이다. 집 전류가 이상한 값(-1, 1001, 32비트 정수의 가장 작은 값이나 가장 큰 값)으로 이어지면 600번째 주기(60.0초)까지 1이고 601번째 주기에 0이다. 켜진 뒤 정상값이 한 번도 없었으면 시작을 눌러도 0이다
- **출처:** REQ-2.2, REQ-2.5, REQ-2.7, REQ-2.2-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not RoomOk` | `not Relay` | 조건부 증명 |

### CHG-034 여유가 모자라면 쉬기 시작

**While** `Car`가 `Request`이고 `StopBtn`, `OverCut`, 직전 주기의 `Paused`가 모두 거짓이고, `StartReq`나 직전 주기의 `Relay`나 `Pending`이 참인 동안, **If** `RoomOk`가 거짓이면, 충전 제어기는 같은 주기에 `Paused`를 참으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 사람이 시작한 충전을 기억해야 여유가 생겼을 때 저절로 이어 갈 수 있다
- **검증:** 시험: 차 상태 2, 여유 59에서 시작을 눌렀다 떼면 릴레이 0, 표시등 4이다. 충전 중 여유가 59가 된 주기도 같다
- **출처:** REQ-2.5, REQ-2.6, REQ-2.7, REQ-2.2-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RestStart` | `Paused` | 조건부 증명 |

### CHG-048 이을 때까지 계속 쉼

**While** 직전 주기의 `Paused`가 참이고 `RestCancel`이 거짓인 동안, **If** `Car`가 `Request`인데 `ResumeOk`가 거짓이거나, `Car`가 `NotReady`이면, 충전 제어기는 `Paused`를 참으로 유지해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 쉬는 동안 차가 준비 안 됨으로 바뀌어도 사람이 다시 누르지 않고 충전이 이어져야 한다
- **검증:** 시험: 여유 59에서 쉬던 차는 10분이 지나도 표시등 4이다. 쉬던 차의 상태가 1로 바뀌어도 표시등 4이고, 몇 시간 뒤라도 기준을 채운 상태에서 2가 되면 그 주기에 릴레이 1이 된다. 충전하다가 쉬던 차와 아직 한 번도 충전하지 못한 차가 모두 같다. 아직 충전하지 못한 차에서는 시작을 다시 눌러도 표시등 4이고 세던 10초도 그대로 이어진다
- **출처:** REQ-2.5, REQ-2.6, REQ-2.6-A1, REQ-2.6-A2, REQ-2.6-A4, REQ-2.6-A5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RestKeep` | `Paused` | 조건부 증명 |

### CHG-035 기준을 채우면 저절로 충전

**While** 직전 주기의 `Paused`가 참이고 `Car`가 `Request`이고 `RestCancel`이 거짓인 동안, **When** `ResumeOk`가 참이면, 충전 제어기는 같은 주기에 `Relay`를 참으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 여유가 생겼을 때 사람이 다시 누르지 않아도 충전이 이어져야 한다
- **검증:** 시험: 1시간 안에 충전하다가 쉰 것이 두 번 이하인 때의 기준이다. 여유 59로 쉬던 중 버튼을 누르지 않아도, 여유가 60이 된 주기부터 세어 99번째 주기까지 릴레이 0, 100번째 주기에 릴레이 1, 전류 출력 60, 표시등 2가 된다. 처음부터 여유가 없어 기다리던 차도 같다
- **출처:** REQ-2.4, REQ-2.6, REQ-2.7, REQ-2.6-A1, REQ-2.6-A4, REQ-2.6-A6, REQ-2.2-A2, REQ-2.6-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(Paused) and Car == 'Request' and not RestCancel and ResumeOk` | `Relay` | 조건부 증명 |

### CHG-049 기준을 못 채우거나 취소되면 잇지 않음

**While** 직전 주기의 `Paused`가 참이고, `ResumeOk`가 거짓이거나 `RestCancel`이 참인 동안, 충전 제어기는 `Relay`를 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 여유가 오르내릴 때 릴레이가 자주 붙었다 떨어져 상하지 않게 하고, 취소한 충전이 이어지지 않게 한다
- **검증:** 시험: 1시간 안에 충전하다가 쉰 것이 두 번 이하이면, 쉬던 중 여유 60이 99주기 이어지다 한 주기 59가 되면 10초를 다시 센다. 다시 60이 된 주기부터 세어 99번째까지 릴레이 0이고 100번째에 1이다. 1시간 안에 세 번째로 충전하다가 쉰 때는 여유가 10초 이어져도 쉬기 시작한 지 299.9초까지 0이고 300.0초에 1이 된다
- **출처:** REQ-2.6-A1, REQ-2.6-A4, REQ-2.2-A2, REQ-2.6-A11, REQ-2.6-A13

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(Paused) and (not ResumeOk or RestCancel)` | `not Relay` | 조건부 증명 |

### CHG-036 쉬는 상태가 아닌 때

**If** `Relay`나 `OverCut`이나 `StopHeld`가 참이거나, `RestStart`와 `RestKeep`이 모두 거짓이면, 충전 제어기는 같은 주기에 `Paused`를 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 이상 상황
- **근거:** 끝난 충전이나 사람이 시작하지 않은 충전이 여유가 생겼을 때 저절로 시작되면 안 된다
- **검증:** 시험: 쉬는 중에 정지를 누른 그 주기에 표시등 1이 되고, 시작을 누른 채였더라도 정지를 뗀 뒤 여유가 생겨도 시작을 새로 누르기 전까지 릴레이 0이다. 충전하다가 쉬는 중에 시작을 새로 누른 그 주기에도 표시등 1이 되고, 그 시작을 계속 누르고 있거나 떼어도, 여유가 생겨도 0이다. 쉬는 중에 차 상태가 0이나 3이 되었다가 2가 된 때도 0이다
- **출처:** REQ-2.5, REQ-2.6, REQ-1.5-A1, REQ-2.6-A3, REQ-2.6-A7, REQ-2.6-A11, REQ-2.6-A13

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `OverCut` | `not Paused` | 조건부 증명 |
| C2 | `Relay` | `not Paused` | 조건부 증명 |
| C3 | `StopHeld` | `not Paused` | 조건부 증명 |
| C4 | `not RestStart and not RestKeep` | `not Paused` | 조건부 증명 |

### CHG-037 집 전체 전류 한도

**While** `Relay`가 참인 동안, 충전 제어기는 `LastLoad`와 `Offer`의 합을 `HomeLimit` 이하로 해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 집 전체 전류가 한도를 넘으면 차단기가 떨어진다
- **검증:** 시험: 입력을 어떻게 바꾸어도 릴레이 출력이 1인 모든 주기에, 마지막으로 읽은 집 전류의 정상값과 전류 출력의 합이 집 한도 이하이다
- **출처:** REQ-2.2, REQ-2.2-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Relay` | `LastLoad + Offer <= HomeLimit` | 조건부 증명 |

### CHG-039 집 전류의 정상값 기억

**While** `LoadOk`가 참인 동안, 충전 제어기는 `LastLoad`를 이번 주기의 `HomeLoad`와 같게 하고 `BadTime`을 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 센서가 이상할 때 쓸 마지막 정상값과 그 뒤 흐른 시간이 필요하다
- **검증:** 시험: 집 전류 0과 1000은 정상값으로 받고, 정상값이 한 번 읽히면 60초를 처음부터 다시 센다
- **출처:** REQ-2.2-A2, REQ-2.2-A7

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `LoadOk` | `LastLoad == HomeLoad and BadTime == ms(0)` | 조건부 증명 |

### CHG-040 집 전류 값이 이상한 시간 세기

**While** `LoadOk`가 거짓인 동안, 충전 제어기는 `LastLoad`를 직전 주기의 값으로 유지하고 `BadTime`을 직전 주기의 값보다 100ms 늘리되 60100에서 멈춰야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 60초가 넘도록 정상값이 없으면 더 믿을 수 없다
- **검증:** 시험: 집 전류 100 다음에 -1이 이어지면 100으로 계산하고, 첫 -1 주기에 100ms, 600번째에 60000ms이다. 1001도 같다
- **출처:** REQ-2.2-A2, REQ-2.2-A7

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not LoadOk` | `LastLoad == pre(LastLoad) and BadTime == min(pre(BadTime) + ms(100), ms(60100))` | 조건부 증명 |

### CHG-041 여유가 이어진 시간 세기

**While** 직전 주기의 `Paused`와 이번 주기의 `RoomOk`가 모두 참인 동안, 충전 제어기는 `RoomTime`을 직전 주기의 값보다 100ms 늘리되 10000에서 멈춰야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 여유가 10초 이어졌는지 알아야 이을 때를 정할 수 있다
- **검증:** 시험: 쉬던 중 여유가 60이 된 주기에 100ms, 100번째 주기에 10000ms이다
- **출처:** REQ-2.6-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(Paused) and RoomOk` | `RoomTime == min(pre(RoomTime) + ms(100), ms(10000))` | 조건부 증명 |

### CHG-042 여유가 이어진 시간 되돌리기

**While** 직전 주기의 `Paused`나 이번 주기의 `RoomOk`가 거짓인 동안, 충전 제어기는 `RoomTime`을 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 여유가 중간에 끊기면 10초를 처음부터 다시 세야 한다
- **검증:** 시험: 여유 60이 99주기 이어진 뒤 한 주기 59이면 0이 된다
- **출처:** REQ-2.6-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not pre(Paused) or not RoomOk` | `RoomTime == ms(0)` | 조건부 증명 |

### CHG-043 충전하다가 쉬기 시작한 때 기록

**When** `ChargeRest`가 참이면, 충전 제어기는 `PauseAge`를 0으로 하고, `PrevPauseAge`를 직전 주기의 `PauseAge`에 100ms를 더한 값으로 하되 3600100을 넘지 않게 하고, `LongRest`를 직전 주기의 `PrevPauseAge`에 100ms를 더한 값이 1시간 이하이면 참으로 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 앞의 두 번이 1시간 안이었는지 알아야 세 번째인지 가릴 수 있다
- **검증:** 시험: 같은 차가 0분, 20분, 40분에 충전하다가 쉬기 시작하면 세 번째에 `LongRest`가 참이다. 0분, 20분, 61분이면 거짓이다. 0분, 20분, 40분, 70분이면 네 번째도 참이다. 처음부터 여유가 없어 기다린 것은 세지 않는다
- **출처:** REQ-2.6-A1, REQ-2.6-A9, REQ-2.6-A10

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `ChargeRest` | `PauseAge == ms(0) and PrevPauseAge == min(pre(PauseAge) + ms(100), ms(3600100)) and iff(LongRest, pre(PrevPauseAge) + ms(100) <= ms(3600000))` | 조건부 증명 |

### CHG-044 쉬기 시작한 뒤의 시간 세기

**While** `ChargeRest`가 거짓이고 `Car`가 `NoCar`가 아닌 동안, 충전 제어기는 `PauseAge`와 `PrevPauseAge`를 각각 직전 주기의 값보다 100ms 늘리되 3600100에서 멈춰야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 5분과 1시간을 재야 한다
- **검증:** 시험: 충전하다가 쉬기 시작한 주기에 `PauseAge`는 0이고 3000주기 뒤에 300000이다. 같은 차가 꽂혀 있으면 충전 중이거나 정지한 때도 계속 는다
- **출처:** REQ-2.6-A1, REQ-2.6-A10

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not ChargeRest and Car != 'NoCar'` | `PauseAge == min(pre(PauseAge) + ms(100), ms(3600100)) and PrevPauseAge == min(pre(PrevPauseAge) + ms(100), ms(3600100))` | 조건부 증명 |

### CHG-051 차가 빠지면 쉰 횟수 지움

**While** `Car`가 `NoCar`인 동안, 충전 제어기는 `PauseAge`와 `PrevPauseAge`를 모두 3600100으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 쉰 횟수는 같은 차를 충전하는 동안만 센다
- **검증:** 시험: 같은 차가 충전하다가 0분, 20분에 쉬고 30분에 차 상태가 한 주기라도 0이 된 뒤, 다시 꽂은 차가 충전하다가 40분에 쉬면 여유가 10초 이어진 주기에 잇는다
- **출처:** REQ-2.6-A10

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Car == 'NoCar'` | `PauseAge == ms(3600100) and PrevPauseAge == ms(3600100)` | 조건부 증명 |

### CHG-045 세 번째 쉼 표시 유지

**While** 직전 주기와 이번 주기의 `Paused`가 모두 참인 동안, 충전 제어기는 `LongRest`를 직전 주기의 값과 같게 유지해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 쉬는 동안 5분 기준이 바뀌면 안 된다
- **검증:** 시험: 충전하다가 세 번째로 쉬는 중에 첫 번째로 쉰 때가 1시간을 넘어도 5분을 채워야 잇는다
- **출처:** REQ-2.6-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Paused and pre(Paused)` | `iff(LongRest, pre(LongRest))` | 조건부 증명 |

### CHG-046 5분을 기다리지 않아도 되는 때

**While** `Paused`가 거짓이거나, 직전 주기의 `Paused`와 `Relay`가 모두 거짓인 동안, 충전 제어기는 `LongRest`를 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 처음부터 여유가 없어 기다리는 차는 5분을 채우지 않아도 되고, 쉬지 않을 때는 뜻이 없는 값이다
- **검증:** 시험: 충전 중에 거짓이다. 1시간 안에 두 번 쉰 차를 정지한 뒤 여유가 없을 때 시작을 누르면, 여유가 10초 이어진 주기에 충전한다
- **출처:** REQ-2.6-A1, REQ-2.6-A9

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not Paused or (not pre(Paused) and not pre(Relay))` | `not LongRest` | 조건부 증명 |

### CHG-047 충전한 적이 있는지 기억

충전 제어기는 매 주기에 `BeenOn`을, `Relay`가 참이거나 `Paused`와 직전 주기의 `BeenOn`이 모두 참이면 참으로 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 충전하다가 쉬는 차와 아직 충전하지 못한 차는 시작을 다시 누를 때 다르게 다룬다
- **검증:** 시험: 충전하다가 쉬는 동안 참이고, 처음부터 여유가 없어 기다리는 동안 거짓이다. 정지를 누르거나 차가 빠지면 거짓이다
- **출처:** REQ-2.6-A2, REQ-2.6-A5, REQ-2.6-A9, REQ-2.6-A11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(BeenOn, Relay or (Paused and pre(BeenOn)))` | 조건부 증명 |

## 증명된 성질

| ID | 성질 | 식 | 판정 |
|---|---|---|---|
| CHG-P1 | 직전 주기까지 통하던 전기는 정지를 누르거나, 차가 더 요구하지 않거나, 전류를 너무 많이 쓴 시간이 5초를 넘거나, 집의 여유를 기다리며 쉬는 때가 아니면 끊기지 않는다 | `implies(pre(Relay) and Car == 'Request' and not StopBtn and OverTime <= ms(5000), Relay or Paused)` | 증명됨 (2단계 귀납) |
| CHG-P2 | 정지 버튼이 눌려 있으면 전기가 통하지 않고 차에 전류를 허용하지도 않는다 | `implies(StopBtn, not Relay and Offer == dA(0))` | 증명됨 (1단계 귀납) |
| CHG-P3 | 전기가 끊겨 있다가 통하는 것은 시작 버튼이 눌려 있거나 직전 주기에 차를 기다리는 중을 표시하고 있었을 때뿐이다 | `implies(rise(Relay), StartBtn or pre(Lamp) == 'Waiting')` | 증명됨 (2단계 귀납) |
| CHG-P9 | 직전 주기에 정지가 눌려 있었다면 시작 버튼이 눌려 있을 때만 전기가 통한다 | `implies(pre(StopHeld) and Relay, StartBtn)` | 증명됨 (2단계 귀납) |
| CHG-P4 | 전기가 통하는 동안 차에 허용한 전류는 케이블이 버티는 값 이하이고 차가 전류를 너무 많이 쓴 시간은 5초 이하이다 | `implies(Relay, Offer <= Cable and OverTime <= ms(5000))` | 증명됨 (1단계 귀납) |
| CHG-P5 | 차에 전류를 허용할 때는 언제나 6A 이상이다 | `Offer == dA(0) or Offer >= dA(60)` | 증명됨 (1단계 귀납) |
| CHG-P6 | 완료 표시가 켜진 동안에는 전기가 끊겨 있다 | `implies(Lamp == 'Done', not Relay)` | 증명됨 (1단계 귀납) |
| CHG-P8 | 차가 다 찼다고 하면 그 주기에 완료가 표시되고 전기가 끊긴다 | `implies(Car == 'Full', Lamp == 'Done' and not Relay)` | 증명됨 (1단계 귀납) |
| CHG-P7 | 차가 충전을 요구하고 있지 않으면 커넥터에 전기가 통하지 않는다 | `implies(Car != 'Request', not Relay)` | 증명됨 (1단계 귀납) |
| CHG-P10 | 차의 준비를 기다리는 동안 시작 요청을 받은 뒤 흐른 시간은 60초보다 짧다 | `implies(Pending, WaitTime < ms(60000))` | 증명됨 (1단계 귀납) |
| CHG-P11 | 시작을 새로 누르지 않았고 직전 주기에 `HoldLive`, `Pending`, `Paused`, `Relay`가 모두 거짓이었으면, 정지를 떼더라도 전기가 통하거나 차의 준비나 집의 여유를 기다리거나 `HoldLive`가 참이 되지 않는다 | `implies(not StartPress and not pre(HoldLive) and not pre(Pending) and not pre(Paused) and not pre(Relay), not Relay and not Pending and not Paused and not HoldLive)` | 증명됨 (1단계 귀납) |
| CHG-P12 | 초과 전류로 끊는 주기에는 전기가 끊기고 차의 준비나 집의 여유를 기다리지도 않으며 누르고 있던 시작도 쓸 수 없게 된다 | `implies(OverTime > ms(5000), not Relay and not Pending and not Paused and not HoldLive)` | 증명됨 (2단계 귀납) |
| CHG-P13 | `NeedPress`가 참인 동안에는 누르고 있는 시작을 정지를 떼는 순간 쓸 수 없다 | `implies(NeedPress, not HoldLive)` | 증명됨 (1단계 귀납) |
| CHG-P14 | `NeedPress`가 참인 동안에는 `HoldLive`가 거짓이고, 직전 주기에 `NeedPress`가 참이고 정지가 눌려 있었다면 이번 주기에 시작을 새로 누른 때에만 전기가 통한다 | `implies(NeedPress, not HoldLive) and implies(pre(NeedPress) and pre(StopHeld) and Relay, StartPress)` | 증명됨 (2단계 귀납) |
| CHG-P15 | 전기가 통하는 동안 다른 전기 제품의 전류 측정값이 정상이면 그 전류와 차에 허용한 전류의 합이 집 전체 한도 이하이고, 정상이 아니면 정상값이 없었던 시간이 60초 이하이다 | `implies(Relay, HomeLoad + Offer <= HomeLimit if HomeLoad >= dA(0) and HomeLoad <= dA(1000) else BadTime <= ms(60000))` | 증명됨 (1단계 귀납) |
| CHG-P16 | 직전 주기부터 전기가 통하고 있고 다른 전기 제품의 전류가 정상값이며 그 값과 집 한도가 직전 주기와 같은데, 다른 전기 제품과 차가 실제로 쓰는 전류의 합이 집 전체 한도보다 1.0A 넘게 많다면, 그 시간을 세고 있고 5초를 넘지 않았다 | `implies(pre(Relay) and Relay and HomeLoad == pre(LastLoad) and HomeLimit == pre(HomeLimit) and HomeLoad + Meas > HomeLimit + dA(10), OverTime == pre(OverTime) + ms(100) and OverTime <= ms(5000))` | 증명됨 (2단계 귀납) |
| CHG-P17 | 전기가 통하는 동안에는 차에 허용한 전류가 케이블이 버티는 값이거나, 마지막 정상값으로 계산한 집 전체가 딱 한도가 되는 값이거나, 직전 주기보다 0.1A 올린 값이다 | `implies(Relay, Offer == Cable or LastLoad + Offer == HomeLimit or (pre(Relay) and Offer == pre(Offer) + dA(1)))` | 증명됨 (1단계 귀납) |
| CHG-P19 | 차가 충전을 요구하는데 기다리는 중을 표시하는 것은, 정상값을 읽은 지 60초가 넘었거나, 차가 쓸 수 있는 전류가 6A보다 적거나, 여유가 이어진 시간이 10초보다 짧거나, 5분을 쉬어야 하는데 쉬기 시작한 지 5분이 안 되었을 때뿐이다 | `implies(Lamp == 'Waiting' and Car == 'Request', BadTime > ms(60000) or HomeLimit - LastLoad < dA(60) or RoomTime < ms(10000) or (LongRest and PauseAge < ms(300000)))` | 증명됨 (1단계 귀납) |
| CHG-P21 | 쉬던 충전에서 전기가 다시 통하는 것은 여유가 이어진 시간이 10초가 되었고, 5분을 쉬어야 했다면 쉬기 시작한 지 5분이 지난 때뿐이다 | `implies(pre(Paused) and Relay, RoomTime >= ms(10000) and (not pre(LongRest) or PauseAge >= ms(300000)))` | 증명됨 (1단계 귀납) |
| CHG-P18 | 충전 중이거나 기다리는 중을 표시하던 차가 충전을 요구하고 정지가 눌려 있지 않고 시작을 새로 누르지 않았고 허용한 전류보다 많이 쓴 시간이 5초 이하이면, 여전히 충전 중이거나 기다리는 중을 표시한다 | `implies(pre(Lamp) in {'Charging', 'Waiting'} and Car == 'Request' and not StopBtn and not StartPress and OverTime <= ms(5000), Lamp in {'Charging', 'Waiting'})` | 증명됨 (2단계 귀납) |
| CHG-P20 | 쉬던 차가 꽂혀 있고 다 차지 않았고 정지가 눌려 있지 않고 시작을 새로 누르지 않았으면, 계속 쉬거나 전기가 통한다 | `implies(pre(Paused) and Car in {'NotReady', 'Request'} and not StopBtn and not StartPress, Paused or Relay)` | 증명됨 (1단계 귀납) |
| CHG-P22 | 충전하다가 쉬던 중에 시작을 새로 누르면 그 주기에 전기가 통하지 않고, 차의 준비나 집의 여유를 기다리지도 않으며, 누르고 있는 시작을 정지를 떼는 순간 쓸 수도 없다 | `implies(pre(Paused) and pre(BeenOn) and StartPress, not Relay and not Pending and not Paused and not HoldLive)` | 증명됨 (1단계 귀납) |

## 상황 예

솔버가 조건마다 경계의 안팎에서 고른 예이고, 마지막 칸은 사람이 확인했는지입니다. 빌드할 때마다 계약이 지금도 같은 결과를 내는지 다시 증명합니다.

| ID | 상황 | 결과 | 사람 확인 |
|---|---|---|---|
| EVC-CHG-S1 | 20A 케이블로 충전 중에 정지 버튼을 누름 → 바로 끊기고 "차가 꽂혀 있음"을 표시한다 (`Car`=Request, `StopBtn`=참, `StartBtn`=거짓, `Meas`=200, `pre(Offer)`=200, `pre(Relay)`=참) | `Relay`=거짓, `Offer`=0, `Lamp`=Plugged, `Pending`=거짓 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S2 | 집에 여유가 넉넉할 때(한도 50A, 다른 전기 제품 10A) 20A 케이블로 충전 중에 차가 20.1A를 씀 → 끊지 않고 계속 충전하며 "충전 중"을 표시한다 (`Car`=Request, `StopBtn`=거짓, `Cable`=200, `HomeLimit`=500, `HomeLoad`=100, `Meas`=201, `pre(Offer)`=200, `pre(Relay)`=참) | `Relay`=참, `Offer`=200, `Lamp`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S3 | 집에 여유가 넉넉할 때(한도 50A, 다른 전기 제품 10A) 20A 케이블로 충전 중에 차가 딱 20A를 씀 → 20A를 허용하며 계속 충전한다 (`Car`=Request, `StopBtn`=거짓, `Cable`=200, `HomeLimit`=500, `HomeLoad`=100, `Meas`=200, `pre(Offer)`=200, `pre(Relay)`=참) | `Relay`=참, `Offer`=200, `Lamp`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S4 | 꽂혔지만 아직 준비되지 않은, 충전 중이거나 여유를 기다리며 쉬던 것도 아닌 차에서 시작을 누름 → 전기는 통하지 않고 "기다리는 중"을 표시한다 (`Car`=NotReady, `StopBtn`=거짓, `StartBtn`=참, `pre(StartHeld)`=거짓, `pre(Relay)`=거짓, `pre(Paused)`=거짓) | `Relay`=거짓, `Offer`=0, `Lamp`=Waiting, `Pending`=참 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S5 | 집에 여유가 넉넉할 때(한도 50A, 다른 전기 제품 10A) 시작을 누른 지 60초 안에, 기다리던 차가 충전을 요구함 → 20A 케이블이면 20A로 저절로 충전을 시작한다 (`Car`=Request, `StopBtn`=거짓, `StartBtn`=거짓, `Cable`=200, `HomeLimit`=500, `HomeLoad`=100, `pre(Pending)`=참, `pre(WaitTime)`=30000) | `Relay`=참, `Offer`=200, `Lamp`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S6 | 충전하던 차가 준비 안 됨으로 바뀜 → 전기를 끊고 "차가 꽂혀 있음"을 표시한다 (`Car`=NotReady, `StopBtn`=거짓, `StartBtn`=거짓, `pre(Relay)`=참) | `Relay`=거짓, `Offer`=0, `Lamp`=Plugged, `Pending`=거짓 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S7 | 완료된 차가 꽂힌 채로 다시 충전을 요구하고 버튼은 누르지 않음 → 충전하지 않고 "차가 꽂혀 있음"을 표시한다 (`Car`=Request, `StopBtn`=거짓, `StartBtn`=거짓, `pre(Lamp)`=Done) | `Relay`=거짓, `Offer`=0, `Lamp`=Plugged | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S8 | 충전한 적 없는 다 찬 차에서 시작을 누름 → 충전하지 않고 "완료"를 표시한다 (`Car`=Full, `StopBtn`=거짓, `StartBtn`=참, `pre(Lamp)`=Plugged, `pre(StartHeld)`=거짓) | `Relay`=거짓, `Offer`=0, `Lamp`=Done | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S9 | 충전을 요구하는 차에서 시작과 정지를 동시에 누름 → 충전하지 않고 "차가 꽂혀 있음"을 표시한다 (`Car`=Request, `StopBtn`=참, `StartBtn`=참, `pre(Relay)`=거짓, `pre(StartHeld)`=거짓) | `Relay`=거짓, `Offer`=0, `Lamp`=Plugged | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S10 | 집에 여유가 넉넉할 때(한도 50A, 다른 전기 제품 10A) 32A 케이블로 충전 중에 거의 다 찬 차가 스스로 3A만 씀 → 32A를 허용하며 계속 충전한다 (`Car`=Request, `StopBtn`=거짓, `Cable`=320, `HomeLimit`=500, `HomeLoad`=100, `Meas`=30, `pre(Offer)`=320, `pre(Relay)`=참) | `Relay`=참, `Offer`=320, `Lamp`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S17 | 집에 여유가 넉넉할 때(한도 50A, 다른 전기 제품 10A) 20A 케이블로 충전 중에 차가 21.1A를 쓴 것이 5.0초 이어짐 → 아직 끊지 않고 계속 충전한다 (`Car`=Request, `StopBtn`=거짓, `Cable`=200, `HomeLimit`=500, `HomeLoad`=100, `Meas`=211, `pre(Offer)`=200, `pre(Relay)`=참, `pre(OverTime)`=4900) | `Relay`=참, `Offer`=200, `Lamp`=Charging, `OverTime`=5000 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S18 | 20A 케이블로 충전 중에 차가 21.1A를 쓴 것이 5.1초 이어짐 → 끊기고 "차가 꽂혀 있음"을 표시한다 (`Car`=Request, `StopBtn`=거짓, `StartBtn`=거짓, `Meas`=211, `pre(Offer)`=200, `pre(Relay)`=참, `pre(OverTime)`=5000) | `Relay`=거짓, `Offer`=0, `Lamp`=Plugged | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S19 | 집에 여유가 넉넉할 때(한도 50A, 다른 전기 제품 10A) 차가 21.1A를 4.9초 동안 쓰다가 0.1초만 21.0A로 줄임 → 계속 충전하고 5초를 처음부터 다시 센다 (`Car`=Request, `StopBtn`=거짓, `Cable`=200, `HomeLimit`=500, `HomeLoad`=100, `Meas`=210, `pre(Offer)`=200, `pre(Relay)`=참, `pre(OverTime)`=4900) | `Relay`=참, `OverTime`=0 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S20 | 시작을 누르고 60초가 되었는데 차가 아직 준비되지 않음 → 요청을 취소하고 "차가 꽂혀 있음"을 표시한다 (`Car`=NotReady, `StopBtn`=거짓, `StartBtn`=거짓, `pre(Pending)`=참, `pre(WaitTime)`=59900) | `Relay`=거짓, `Lamp`=Plugged, `Pending`=거짓 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S21 | 집에 여유가 넉넉할 때(한도 50A, 다른 전기 제품 10A) 정지 버튼으로 멈춘 뒤 시작을 계속 누른 채 정지를 뗌, 차는 충전을 요구하는 중 → 떼는 순간 충전을 시작한다 (`Car`=Request, `StopBtn`=거짓, `StartBtn`=참, `Cable`=200, `HomeLimit`=500, `HomeLoad`=100, `pre(StartHeld)`=참, `pre(StopHeld)`=참, `pre(HoldLive)`=참) | `Relay`=참, `Offer`=200, `Lamp`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S22 | 정지 버튼으로 멈춘 뒤 시작을 계속 누른 채 정지를 뗌, 차는 준비 안 됨 → 전기는 통하지 않고 "기다리는 중"을 표시하며 60초를 센다 (`Car`=NotReady, `StopBtn`=거짓, `StartBtn`=참, `pre(StartHeld)`=참, `pre(StopHeld)`=참, `pre(HoldLive)`=참) | `Relay`=거짓, `Lamp`=Waiting, `Pending`=참, `WaitTime`=0 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S23 | 완료된 차가 준비 안 됨으로 바뀜 → "완료"를 계속 표시한다 (`Car`=NotReady, `StopBtn`=거짓, `StartBtn`=거짓, `pre(Lamp)`=Done) | `Relay`=거짓, `Lamp`=Done | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S24 | 차를 꽂지 않고 시작을 누름 → 표시등은 꺼져 있고 누른 것을 기억하지 않는다 (`Car`=NoCar, `StopBtn`=거짓, `StartBtn`=참, `pre(StartHeld)`=거짓) | `Relay`=거짓, `Lamp`=Dark, `Pending`=거짓 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S25 | 시작을 누르고 30초 기다리던 중에 시작을 다시 누름 → 계속 "기다리는 중"이고 60초를 처음부터 다시 센다 (`Car`=NotReady, `StopBtn`=거짓, `StartBtn`=참, `pre(StartHeld)`=거짓, `pre(Pending)`=참, `pre(WaitTime)`=30000) | `Relay`=거짓, `Lamp`=Waiting, `WaitTime`=0 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S48 | 초과 전류로 끊긴 뒤에도 시작을 계속 누른 채 정지를 눌렀다 뗌, 차는 충전을 요구하는 중이고 집의 여유를 기다리던 것은 아님 → 충전하지 않고 "차가 꽂혀 있음"을 표시한다 (`Car`=Request, `StopBtn`=거짓, `StartBtn`=참, `pre(Relay)`=거짓, `pre(Paused)`=거짓, `pre(StartHeld)`=참, `pre(StopHeld)`=참, `pre(HoldLive)`=거짓) | `Relay`=거짓, `Offer`=0, `Lamp`=Plugged, `HoldLive`=거짓 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S70 | 초과 전류로 끊긴 뒤 정지를 누르고 있는 동안 시작을 떼었다가 새로 누름 → 정지를 떼는 순간 쓸 수 있는 시작으로 치지 않아, 떼어도 충전하지 않는다 (`Car`=Request, `StopBtn`=참, `StartBtn`=참, `pre(Relay)`=거짓, `pre(StartHeld)`=거짓, `pre(StopHeld)`=참, `pre(NeedPress)`=참, `pre(HoldLive)`=거짓) | `Relay`=거짓, `HoldLive`=거짓, `Lamp`=Plugged | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S71 | 충전하고 있지 않던 차에서 정지를 누르고 있는 동안 시작을 누름 → 정지를 떼는 순간 쓸 수 있는 시작으로 쳐서, 시작을 누른 채 정지를 떼면 충전한다 (`Car`=Request, `StopBtn`=참, `StartBtn`=참, `pre(Relay)`=거짓, `pre(StartHeld)`=거짓, `pre(StopHeld)`=참, `pre(NeedPress)`=거짓) | `Relay`=거짓, `HoldLive`=참, `Lamp`=Plugged | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S80 | 집 한도 50A, 32A 케이블로 32A 충전 중에 다른 전기 제품이 10A에서 30A로 늘고 차는 아직 32A를 씀(합계 62A) → 끊지 않고 그 순간 20A로 줄이라고 알린다 (`Car`=Request, `StopBtn`=거짓, `Cable`=320, `HomeLimit`=500, `HomeLoad`=300, `Meas`=320, `pre(Offer)`=320, `pre(Relay)`=참, `pre(OverTime)`=0) | `Relay`=참, `Offer`=200, `Lamp`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S81 | 집 한도 50A, 다른 전기 제품 30A, 차에 20A를 허용했는데 차가 20.1A를 계속 씀(합계 50.1A) → 끊지 않고 계속 충전한다 (`Car`=Request, `StopBtn`=거짓, `Cable`=320, `HomeLimit`=500, `HomeLoad`=300, `Meas`=201, `pre(Offer)`=200, `pre(Relay)`=참) | `Relay`=참, `Offer`=200, `Lamp`=Charging, `OverTime`=0 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S82 | 집 한도 50A, 충전 중에 다른 전기 제품이 44A로 늘어 차에 딱 6A가 남음 → 끊지 않고 6A로 줄여 계속 충전한다 (`Car`=Request, `StopBtn`=거짓, `HomeLimit`=500, `HomeLoad`=440, `Meas`=60, `pre(Offer)`=320, `pre(Relay)`=참) | `Relay`=참, `Offer`=60, `Lamp`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S83 | 집 한도 50A, 충전 중에 다른 전기 제품이 44.1A로 늘어 차에 5.9A가 남음 → 끊고 쉬며 "기다리는 중"을 표시한다 (`Car`=Request, `StopBtn`=거짓, `HomeLimit`=500, `HomeLoad`=441, `Meas`=59, `pre(Offer)`=60, `pre(Relay)`=참) | `Relay`=거짓, `Offer`=0, `Lamp`=Waiting, `Paused`=참 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S84 | 집 한도 50A, 여유가 모자라 쉬던 중에 다른 전기 제품이 44A로 줄어 6A가 남음, 버튼은 누르지 않음 → 바로 잇지 않고 "기다리는 중"을 표시하며 10초를 세기 시작한다 (`Car`=Request, `StopBtn`=거짓, `StartBtn`=거짓, `HomeLimit`=500, `HomeLoad`=440, `pre(Relay)`=거짓, `pre(Paused)`=참, `pre(RoomTime)`=0) | `Relay`=거짓, `Offer`=0, `Lamp`=Waiting, `RoomTime`=100 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S85 | 집 한도 50A, 다른 전기 제품 45A라 5A만 남았을 때 충전을 요구하는 차에서 처음으로 시작을 누름 → 충전하지 않고 "기다리는 중"을 표시한다 (`Car`=Request, `StopBtn`=거짓, `StartBtn`=참, `HomeLimit`=500, `HomeLoad`=450, `pre(Relay)`=거짓, `pre(StartHeld)`=거짓, `pre(Paused)`=거짓) | `Relay`=거짓, `Offer`=0, `Lamp`=Waiting, `Paused`=참 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S86 | 집 한도 50A, 다른 전기 제품 30A일 때 20A로 충전 중에 집 전류 센서가 이상한 값(-0.1A)을 냄 → 마지막 정상값 30A로 계산해 20A로 계속 충전한다 (`Car`=Request, `StopBtn`=거짓, `Cable`=320, `HomeLimit`=500, `HomeLoad`=-1, `Meas`=200, `pre(Offer)`=200, `pre(Relay)`=참, `pre(LastLoad)`=300, `pre(BadTime)`=0) | `Relay`=참, `Offer`=200, `Lamp`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S87 | 충전하다가 여유가 모자라 쉬던 차가 준비 안 됨으로 바뀜, 버튼은 누르지 않음 → 끝내지 않고 "기다리는 중"을 표시하며 요청을 기억한다 (`Car`=NotReady, `StopBtn`=거짓, `pre(Relay)`=거짓, `pre(Paused)`=참, `pre(BeenOn)`=참, `StartBtn`=거짓) | `Relay`=거짓, `Offer`=0, `Lamp`=Waiting, `Paused`=참 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S88 | 여유가 모자라 쉬는 중에 정지를 누름 → 기다림을 끝내고 "차가 꽂혀 있음"을 표시한다 (`Car`=Request, `StopBtn`=참, `StartBtn`=거짓, `pre(Relay)`=거짓, `pre(Paused)`=참) | `Relay`=거짓, `Offer`=0, `Lamp`=Plugged, `Paused`=거짓 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S89 | 집 한도 50A, 쉬던 중 여유 6A가 9.9초째 이어짐, 버튼은 누르지 않음 → 아직 잇지 않는다. 쉬기 전에 전류를 넘겨 쓴 시간은 남아 있지 않다 (`Car`=Request, `StopBtn`=거짓, `StartBtn`=거짓, `HomeLimit`=500, `HomeLoad`=440, `pre(Relay)`=거짓, `pre(Paused)`=참, `pre(RoomTime)`=9800) | `Relay`=거짓, `Lamp`=Waiting, `RoomTime`=9900, `OverTime`=0 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S90 | 여유가 모자라 쉬던 중 시작을 계속 누른 채 정지를 누름 → 요청을 취소하고 "꽂혀 있음"을 표시하며, 누르고 있던 시작은 정지를 떼어도 쓰지 않는다 (`Car`=Request, `StopBtn`=참, `StartBtn`=참, `pre(Relay)`=거짓, `pre(Paused)`=참, `pre(StartHeld)`=참) | `Relay`=거짓, `Offer`=0, `Lamp`=Plugged, `Paused`=거짓, `HoldLive`=거짓 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S201 | 집 한도 50A, 이번 1시간 안에 처음 쉬는 차에서 여유 6A가 10초 이어짐 → 저절로 6A로 충전을 잇는다 (`Car`=Request, `StopBtn`=거짓, `StartBtn`=거짓, `HomeLimit`=500, `pre(Relay)`=거짓, `pre(Paused)`=참, `HomeLoad`=440, `pre(RoomTime)`=9900, `pre(LongRest)`=거짓) | `Relay`=참, `Offer`=60, `Lamp`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S202 | 1시간 안에 세 번째로 쉬는 차에서 여유 6A가 10초 넘게 이어졌지만 쉬기 시작한 지 4분 → 아직 잇지 않는다 (`Car`=Request, `StopBtn`=거짓, `StartBtn`=거짓, `HomeLimit`=500, `pre(Relay)`=거짓, `pre(Paused)`=참, `HomeLoad`=440, `pre(RoomTime)`=10000, `pre(LongRest)`=참, `pre(PauseAge)`=240000) | `Relay`=거짓, `Offer`=0, `Lamp`=Waiting | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S203 | 집 한도 50A, 10A로 충전 중에 다른 전기 제품이 줄어 여유가 32A가 됨 → 바로 32A로 올리지 않고 10.1A로 올리고, 0.1초마다 0.1A씩 더 올린다 (`Car`=Request, `StopBtn`=거짓, `Cable`=320, `HomeLimit`=500, `HomeLoad`=100, `Meas`=100, `pre(Offer)`=100, `pre(Relay)`=참) | `Relay`=참, `Offer`=101, `Lamp`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S204 | 충전 중에 집 전류 센서가 이상한 값을 낸 지 60초가 넘음 → 끊고 쉬며 "기다리는 중"을 표시한다 (`Car`=Request, `StopBtn`=거짓, `HomeLoad`=-1, `Meas`=60, `pre(Offer)`=60, `pre(Relay)`=참, `pre(BadTime)`=60000) | `Relay`=거짓, `Offer`=0, `Lamp`=Waiting, `Paused`=참 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S205 | 여유가 없어 아직 한 번도 충전하지 못하고 기다리던 차가 준비 안 됨으로 바뀜, 버튼은 누르지 않음 → 끝내지 않고 "기다리는 중"을 표시하며 요청을 기억한다 (`Car`=NotReady, `StopBtn`=거짓, `StartBtn`=거짓, `pre(Relay)`=거짓, `pre(Paused)`=참, `pre(BeenOn)`=거짓, `pre(Lamp)`=Waiting) | `Relay`=거짓, `Offer`=0, `Lamp`=Waiting, `Paused`=참 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S206 | 집 한도 50A, 충전하다가 쉬는 중에 여유가 막 6A가 된 때 시작을 새로 누름 → 요청을 취소하고 "꽂혀 있음"을 표시한다 (`Car`=Request, `StopBtn`=거짓, `StartBtn`=참, `HomeLimit`=500, `pre(Relay)`=거짓, `pre(Paused)`=참, `HomeLoad`=440, `pre(RoomTime)`=0, `pre(StartHeld)`=거짓, `pre(BeenOn)`=참) | `Relay`=거짓, `Offer`=0, `Lamp`=Plugged, `Paused`=거짓, `HoldLive`=거짓 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S207 | 집 한도 50A, 아직 한 번도 충전하지 못하고 기다리는 중에 여유가 막 6A가 된 때 시작을 다시 누름 → 취소하지 않고 "기다리는 중"을 표시하며 10초를 센다 (`Car`=Request, `StopBtn`=거짓, `StartBtn`=참, `HomeLimit`=500, `pre(Relay)`=거짓, `pre(Paused)`=참, `HomeLoad`=440, `pre(RoomTime)`=0, `pre(StartHeld)`=거짓, `pre(BeenOn)`=거짓) | `Relay`=거짓, `Offer`=0, `Lamp`=Waiting, `Paused`=참, `RoomTime`=100 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S208 | 집 한도 50A, 충전하다가 쉬는 중에 시작을 눌러 취소한 뒤 떼었다가 다시 누름, 여유는 6A → 기다리지 않고 바로 6A로 충전한다 (`Car`=Request, `StopBtn`=거짓, `StartBtn`=참, `HomeLimit`=500, `HomeLoad`=440, `pre(Relay)`=거짓, `pre(Paused)`=거짓, `pre(StartHeld)`=거짓) | `Relay`=참, `Offer`=60, `Lamp`=Charging | 승인 · 담당자 · 2026-12-26 |

사람이 보지 않고 자동 보관한 상황 84개는 `situations/EVC-CHG.yaml`에 있습니다. 결과가 바뀌면 빌드가 알려 줍니다.

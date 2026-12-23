<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# NVME-IOQ I/O 큐 생성과 삭제 명령

I/O 제출 큐와 완료 큐를 만들고 없애는 네 Admin 명령의 필드 조건, 오류 상태, 큐 상태의 변화를 정합니다 (5.3~5.6).

상태: active · 요구사항 30개 · 계약이 있는 요구사항 30개

## 요구사항

### NVME-IOQ-001 완료 큐 생성의 결과

**When** 생성된 I/O 완료 큐가 할당된 수보다 적은 상태에서 `CreateIOCQ` 명령이 성공하면, 컨트롤러는 지정된 번호의 I/O 완료 큐를 만들어 `IOCQ.Count`를 1 늘려야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 호스트는 성공 응답을 보고 그 번호의 완료 큐를 제출 큐에 연결한다
- **검증:** 시험: 완료 큐 5를 만든 뒤 CQID가 5인 제출 큐 생성이 성공한다
- **출처:** X5.3-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'CreateIOCQ' and Done and pre(IOCQ.Count) < pre(NQ.CqAllocated)` | `IOCQ.Count == pre(IOCQ.Count) + 1` | 조건부 증명 |
| C2 | `cmd.op == 'CreateIOCQ' and Done and cmd.QID == WQ.ID` | `WQ.CQ` | 조건부 증명 |

### NVME-IOQ-002 제출 큐 생성의 결과

**When** 생성된 I/O 제출 큐가 할당된 수보다 적은 상태에서 `CreateIOSQ` 명령이 성공하면, 컨트롤러는 지정된 번호의 I/O 제출 큐를 만들어 `IOSQ.Count`를 1 늘려야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 호스트는 성공 응답을 보고 그 번호의 Doorbell을 쓰기 시작한다
- **검증:** 시험: 제출 큐 3을 만든 뒤 3번 Doorbell로 제출한 Read가 완료된다
- **출처:** X5.4-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'CreateIOSQ' and Done and pre(IOSQ.Count) < pre(NQ.SqAllocated)` | `IOSQ.Count == pre(IOSQ.Count) + 1` | 조건부 증명 |
| C2 | `cmd.op == 'CreateIOSQ' and Done and cmd.QID == WQ.ID` | `WQ.SQ` | 조건부 증명 |

### NVME-IOQ-003 완료 큐 삭제의 결과

**When** `DeleteIOCQ` 명령이 성공하면, 컨트롤러는 지정된 번호의 I/O 완료 큐를 없애 `IOCQ.Count`를 1 줄여야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 삭제된 번호와 메모리를 호스트가 다시 쓸 수 있어야 한다
- **검증:** 시험: 완료 큐 5를 삭제한 뒤 같은 번호로 다시 만들면 성공한다
- **출처:** X5.5-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'DeleteIOCQ' and Done` | `IOCQ.Count == pre(IOCQ.Count) - 1` | 조건부 증명 |
| C2 | `cmd.op == 'DeleteIOCQ' and Done and cmd.QID == WQ.ID` | `not WQ.CQ` | 조건부 증명 |

### NVME-IOQ-004 제출 큐 삭제의 결과

**When** `DeleteIOSQ` 명령이 성공하면, 컨트롤러는 지정된 번호의 I/O 제출 큐를 없애 `IOSQ.Count`를 1 줄여야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 삭제된 번호와 메모리를 호스트가 다시 쓸 수 있어야 한다
- **검증:** 시험: 제출 큐 3을 삭제한 뒤 같은 번호로 다시 만들면 성공한다
- **출처:** X5.6-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'DeleteIOSQ' and Done` | `IOSQ.Count == pre(IOSQ.Count) - 1` | 조건부 증명 |
| C2 | `cmd.op == 'DeleteIOSQ' and Done and cmd.QID == WQ.ID` | `not WQ.SQ` | 조건부 증명 |

### NVME-IOQ-005 리셋에서 개별 큐의 소멸

**When** Controller Level Reset이 일어나면, 컨트롤러는 모든 번호의 I/O 제출 큐와 완료 큐를 생성되지 않은 상태로 되돌려야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 리셋 전의 번호가 사용 중으로 남으면 호스트가 큐를 다시 만들 수 없다. 큐 수를 0으로 만드는 규칙은 NVME-INIT-002에 있다
- **검증:** 시험: 큐 8쌍을 만든 뒤 리셋하고 같은 번호 8개로 다시 만들면 모두 성공한다
- **출처:** X7.3.2-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AnyReset` | `not WQ.SQ and not WQ.CQ and not WQ.SqList and not WQ.CqList` | 조건부 증명 |

### NVME-IOQ-006 큐를 설명하는 PRP List의 사용 기간

**When** I/O 큐를 만들거나 삭제하는 명령이 성공하면, 컨트롤러는 연속 비트가 0으로 만들어진 큐를 삭제될 때까지 PRP List를 사용하는 큐(`WQ.CqList`, `WQ.SqList`)로 두어야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 컨트롤러는 목록을 처음에 복사하지 않고 큐에 접근할 때마다 읽을 수도 있다
- **검증:** 시험: PRP List로 만든 큐가 여러 번 한 바퀴를 돈 뒤에도 목록이 가리키는 페이지에만 접근한다
- **출처:** S5.3-01, S5.4-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'CreateIOCQ' and Done and cmd.QID == WQ.ID` | `WQ.CqList == (not CreateCQ.PC)` | 증명됨 |
| C2 | `cmd.op == 'CreateIOSQ' and Done and cmd.QID == WQ.ID` | `WQ.SqList == (not CreateSQ.PC)` | 증명됨 |
| C3 | `cmd.op == 'DeleteIOCQ' and Done and cmd.QID == WQ.ID` | `not WQ.CqList` | 증명됨 |
| C4 | `cmd.op == 'DeleteIOSQ' and Done and cmd.QID == WQ.ID` | `not WQ.SqList` | 증명됨 |

### NVME-IOQ-007 완료 큐 PRP List의 보존

**While** PRP List로 만든 I/O 완료 큐가 삭제 성공이나 Controller Level Reset 없이 남아 있는 동안, 호스트는 그 PRP List의 메모리 위치와 값을 바꾸지 않아야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 목록이 바뀐 뒤의 동작은 정의되지 않으며 컨트롤러가 다른 메모리에 완료 항목을 쓸 수 있다
- **검증:** 시험: 큐 삭제 완료 전에는 드라이버가 PRP List 메모리를 해제하거나 다시 쓰지 않음을 메모리 감시로 확인한다
- **출처:** S5.3-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(WQ.CqList)` | `not Host.EditsCqList` | 증명됨 |

### NVME-IOQ-008 제출 큐 PRP List의 보존

**While** PRP List로 만든 I/O 제출 큐가 삭제나 Controller Level Reset 없이 남아 있는 동안, 호스트는 그 PRP List의 메모리 위치와 값을 바꾸지 않아야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 목록이 바뀐 뒤의 동작은 정의되지 않으며 컨트롤러가 다른 메모리에서 명령을 가져올 수 있다
- **검증:** 시험: 큐 삭제 완료 전에는 드라이버가 PRP List 메모리를 해제하거나 다시 쓰지 않음을 메모리 감시로 확인한다
- **출처:** S5.4-01, S7.2.5.1-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(WQ.SqList)` | `not Host.EditsSqList` | 증명됨 |

### NVME-IOQ-009 큐 시작 주소의 오프셋

**When** CMB 안에 dword 정렬이 허용된 연속 큐가 아닌 I/O 큐를 생성하면, 호스트는 `cmd.PRP1`을 `CC.MPS`가 정한 메모리 페이지의 시작 주소로 설정해야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** 큐 메모리와 PRP List는 모두 페이지 단위로 해석된다. CMB 안의 연속 큐에 대한 예외는 NVME-MEM-003이 다룬다
- **검증:** 시험: CC.MPS가 0과 4일 때 두 생성 명령의 PRP1 하위 12비트와 16비트가 각각 모두 0이다
- **출처:** S5.3-02, S5.4-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CreatesQ and not DwordAlignedQ` | `cmd.PRP1 % pow2(12 + pre(CC.MPS)) == 0` | 조건부 증명 |

### NVME-IOQ-010 큐 PRP List 항목의 오프셋

**When** 물리적으로 연속이 아닌 I/O 큐를 생성하면, 호스트는 PRP List의 모든 항목을 페이지 내 오프셋이 0인 주소로 채워야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** 항목 하나가 큐 메모리 한 페이지 전체를 가리킨다
- **검증:** 시험: 3페이지짜리 불연속 큐의 PRP List 항목 3개가 모두 페이지 크기의 배수이다
- **출처:** S5.3-03, S5.4-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CreatesQ and not QueuePC` | `Q.ListOffset == 0` | 조건부 증명 |

### NVME-IOQ-011 큐 PRP 오프셋 오류의 처리

**If** 큐를 설명하는 PRP Entry 가운데 페이지 내 오프셋이 0이어야 하는데 0이 아닌 것이 있는 생성 명령을 받으면, 컨트롤러는 명령을 `PrpOffsetInvalid` 상태로 중단하는 것이 권고된다

- **분류:** 기능 · 권고 · EARS 이상 상황
- **근거:** 잘못된 위치를 큐로 쓰면 호스트 메모리가 손상된다
- **검증:** 시험: PRP1에 4를 더한 생성 명령과 PRP List 두 번째 항목에 8을 더한 생성 명령이 모두 0h/13h로 끝난다
- **출처:** S5.3-04, S5.4-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `QueueOffsetBad` | `cqe.status`로 `PrpOffsetInvalid` 보고 | 조건부 증명 |

### NVME-IOQ-012 큐 크기의 상한

**When** I/O 큐를 생성하면, 호스트는 `cmd.QSIZE`를 `CAP.MQES` 이하로 설정해야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** 컨트롤러는 그보다 큰 포인터 값을 다루지 못한다. 두 필드 모두 0부터 세는 값이다
- **검증:** 시험: CAP.MQES가 127인 장치에서 드라이버가 만드는 큐가 모두 128개 항목 이하이다
- **출처:** S7.2.5.1-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CreatesQ` | `cmd.QSIZE <= CAP.MQES` | 증명됨 |

### NVME-IOQ-013 잘못된 큐 크기의 처리

**If** `cmd.QSIZE`가 0이거나 `CAP.MQES`보다 큰 I/O 큐 생성 명령을 받으면, 컨트롤러는 명령을 `InvalidQsize` 상태로 중단하는 것이 권고된다

- **분류:** 기능 · 권고 · EARS 이상 상황
- **근거:** 항목이 하나뿐인 큐는 가득 찬 상태와 빈 상태를 구분할 수 없다
- **검증:** 시험: 두 생성 명령 모두 QSIZE가 0과 CAP.MQES+1이면 1h/02h로 끝나고 1과 CAP.MQES이면 성공한다
- **출처:** S5.3-05, S5.4-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CreatesQ and (cmd.QSIZE == 0 or cmd.QSIZE > CAP.MQES)` | `cqe.status`로 `InvalidQsize` 보고 | 조건부 증명 |

### NVME-IOQ-014 생성하는 큐 번호의 범위

**When** I/O 큐를 생성하면, 호스트는 `cmd.QID`를 Number of Queues 기능이 그 종류의 큐로 할당한 수 이하로 설정해야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** 컨트롤러는 할당한 번호까지만 Doorbell과 내부 자원을 준비한다
- **검증:** 시험: 제출 큐 4개와 완료 큐 2개를 할당받은 드라이버가 제출 큐는 1~4번만 완료 큐는 1~2번만 만든다
- **출처:** S5.3-06, S5.4-06

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CreatesQ` | `cmd.QID <= QueuesAllocated` | 증명됨 |

### NVME-IOQ-015 잘못된 큐 번호로 생성할 때의 처리

**If** `cmd.QID`가 0이거나 할당된 수보다 크거나 이미 생성된 같은 종류의 큐 번호인 생성 명령을 받으면, 컨트롤러는 명령을 `InvalidQid` 상태로 중단하는 것이 권고된다

- **분류:** 기능 · 권고 · EARS 이상 상황
- **근거:** Admin 큐나 사용 중인 큐가 덮어써지는 것을 막는다
- **검증:** 시험: 4개를 할당한 장치에서 QID 0과 5와 이미 만든 번호로 보낸 두 생성 명령이 모두 1h/01h로 끝난다
- **출처:** S5.3-07, S5.4-07

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CreatesQ and (cmd.QID == 0 or cmd.QID > QueuesAllocated)` | `cqe.status`로 `InvalidQid` 보고 | 조건부 증명 |
| C2 | `cmd.op == 'CreateIOCQ' and cmd.QID == WQ.ID and pre(WQ.CQ)` | `cqe.status`로 `InvalidQid` 보고 | 조건부 증명 |
| C3 | `cmd.op == 'CreateIOSQ' and cmd.QID == WQ.ID and pre(WQ.SQ)` | `cqe.status`로 `InvalidQid` 보고 | 조건부 증명 |

### NVME-IOQ-016 벡터가 하나인 방식의 인터럽트 벡터

**While** 핀 기반 인터럽트나 단일 메시지 MSI를 사용하는 동안, **When** I/O 완료 큐를 생성하면, 호스트는 `cmd.IV`를 0으로 설정해야 한다

- **분류:** 인터페이스 · 필수 · EARS 복합
- **근거:** 두 방식에는 벡터가 하나뿐이다
- **검증:** 시험: 핀 방식과 단일 MSI로 설정한 드라이버의 모든 완료 큐 생성 명령에서 CDW11.IV가 0이다
- **출처:** S5.3-08

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'CreateIOCQ' and Int.Mode in {'Pin','MSI1'}` | `cmd.IV == 0` | 증명됨 |

### NVME-IOQ-017 인터럽트 벡터의 범위

**While** 다중 메시지 MSI나 MSI-X를 사용하는 동안, **When** I/O 완료 큐를 생성하면, 호스트는 `cmd.IV`를 쓸 수 있는 메시지 수인 `Int.Messages`보다 작은 값으로 설정해야 한다

- **분류:** 인터페이스 · 필수 · EARS 복합
- **근거:** 벡터 번호는 0부터 시작하므로 메시지 수와 같은 번호에는 해당하는 메시지가 없다
- **검증:** 시험: MSI-X 벡터가 8개인 장치에서 완료 큐 생성 명령의 IV가 0~7에서만 나온다
- **출처:** S5.3-09

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'CreateIOCQ' and Int.Mode in {'MSIn','MSIX'}` | `cmd.IV < Int.Messages` | 증명됨 |

### NVME-IOQ-018 잘못된 인터럽트 벡터의 처리

**While** 다중 메시지 MSI나 MSI-X를 사용하는 동안, **If** `cmd.IV`가 `Int.Messages` 이상인 완료 큐 생성 명령을 받으면, 컨트롤러는 명령을 `InvalidVector` 상태로 중단하는 것이 권고된다

- **분류:** 기능 · 권고 · EARS 복합
- **근거:** 큐를 만들어 주면 완료 인터럽트가 영원히 오지 않는다
- **검증:** 시험: MSI-X 벡터가 8개인 장치에서 IV 8로 보낸 생성 명령이 1h/08h로 끝나고 IV 7은 성공한다
- **출처:** S5.3-10

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'CreateIOCQ' and Int.Mode in {'MSIn','MSIX'} and cmd.IV >= Int.Messages` | `cqe.status`로 `InvalidVector` 보고 | 조건부 증명 |

### NVME-IOQ-019 지원하지 않는 불연속 큐의 처리

**While** `CAP.CQR`이 1인 동안, **If** 물리적 연속 비트가 0인 I/O 큐 생성 명령을 받으면, 컨트롤러는 명령을 `InvalidField` 상태로 중단하는 것이 권고된다

- **분류:** 기능 · 권고 · EARS 복합
- **근거:** 컨트롤러가 흩어진 큐 메모리를 따라갈 수 없다. 호스트의 의무는 NVME-REG-011에 있다
- **검증:** 시험: CAP.CQR이 1인 장치에서 CDW11.PC를 0으로 보낸 두 생성 명령이 0h/02h로 끝난다
- **출처:** S5.3-11, S5.4-11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CAP.CQR and CreatesQ and not QueuePC` | `cqe.status`로 `InvalidField` 보고 | 조건부 증명 |

### NVME-IOQ-020 제출 큐보다 먼저 만드는 완료 큐

**When** I/O 제출 큐를 생성하면, 호스트는 `cmd.CQID`에 이미 생성되어 있고 번호가 0이 아닌 I/O 완료 큐의 번호를 설정해야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** 완료 큐가 없으면 그 제출 큐의 명령을 완료할 곳이 없다. 0은 I/O 완료를 받을 수 없는 Admin 완료 큐의 번호이다
- **검증:** 시험: 초기화 기록과 제출 큐 두 개가 공유하는 완료 큐를 재설정한 기록에서 모든 제출 큐 생성보다 그 CQID의 완료 큐 생성 완료가 앞선다
- **출처:** S7.2.5.1-01, S4.1-05, S4.1-06, S7.3.3-03, S7.6.1-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'CreateIOSQ' and not pre(WQ.CQ)` | `cmd.CQID != WQ.ID` | 증명됨 |
| C2 | `cmd.op == 'CreateIOSQ'` | `cmd.CQID != 0` | 증명됨 |
| C3 | `pre(IOCQ.Count) == 0` | `cmd.op != 'CreateIOSQ'` | 증명됨 |

### NVME-IOQ-021 범위를 벗어난 완료 큐 번호의 처리

**If** `cmd.CQID`가 0이거나 할당된 I/O 완료 큐 수보다 큰 제출 큐 생성 명령을 받으면, 컨트롤러는 명령을 `InvalidQid` 상태로 중단하는 것이 권고된다

- **분류:** 기능 · 권고 · EARS 이상 상황
- **근거:** Admin 완료 큐에 I/O 완료가 섞이거나 존재할 수 없는 큐를 가리키게 된다
- **검증:** 시험: 완료 큐 2개를 할당한 장치에서 CQID 0과 3으로 보낸 제출 큐 생성이 1h/01h로 끝난다
- **출처:** S5.4-08, S5.4-09

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'CreateIOSQ' and (cmd.CQID == 0 or cmd.CQID > pre(NQ.CqAllocated))` | `cqe.status`로 `InvalidQid` 보고 | 조건부 증명 |

### NVME-IOQ-022 생성되지 않은 완료 큐의 처리

**If** `cmd.CQID`가 할당 범위 안이지만 아직 생성되지 않은 완료 큐 번호인 제출 큐 생성 명령을 받으면, 컨트롤러는 명령을 `CqInvalid` 상태로 중단하는 것이 권고된다

- **분류:** 기능 · 권고 · EARS 이상 상황
- **근거:** 번호 자체는 맞으므로 호스트가 생성 순서를 고치면 된다는 것을 구분해 알려 준다
- **검증:** 시험: 완료 큐 2개를 할당하고 1번만 만든 상태에서 CQID 2로 보낸 제출 큐 생성이 1h/00h로 끝난다
- **출처:** S5.4-10

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'CreateIOSQ' and cmd.CQID == WQ.ID and cmd.CQID <= pre(NQ.CqAllocated) and not pre(WQ.CQ)` | `cqe.status`로 `CqInvalid` 보고 | 조건부 증명 |

### NVME-IOQ-023 목록에 없는 NVM Set의 처리

**Where** SQ Associations를 지원하는 경우, **If** `cmd.NVMSETID`가 0이 아니면서 NVM Set List에 없는 제출 큐 생성 명령을 받으면, 컨트롤러는 명령을 `InvalidField` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 존재하지 않는 NVM Set에 연결된 큐로는 지연 시간을 관리할 수 없다
- **검증:** 시험: NVM Set 1과 2만 있는 장치에서 NVMSETID 3은 0h/02h로 끝나고 0과 1은 성공한다
- **출처:** S5.4-13

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'CreateIOSQ' and IDC.CTRATT_SqAssoc and cmd.NVMSETID != 0 and not Q.NvmSetListed` | `cqe.status`로 `InvalidField` 보고 | 조건부 증명 |

### NVME-IOQ-024 NVM Set에 연결된 큐의 사용

**While** I/O 제출 큐가 NVM Set 하나에 연결되어 있는 동안, **When** 그 큐에 I/O 명령을 제출하면, 호스트는 연결된 NVM Set에 속한 네임스페이스만 대상으로 하는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 복합
- **근거:** 다른 NVM Set의 명령이 섞이면 예측 가능한 지연 시간이 깨질 수 있다
- **검증:** 시험: NVM Set 1에 연결한 큐에 제출된 모든 명령의 네임스페이스가 NVM Set 1에 속한다
- **출처:** S5.4-14

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IsIO and Host.SqAssocSet != 0` | `IDNS.NVMSETID == Host.SqAssocSet` | 조건부 증명 |

### NVME-IOQ-026 사용 중인 완료 큐의 삭제 거부

**If** 완료 큐를 사용하는 I/O 제출 큐가 하나라도 남아 있을 때 그 완료 큐의 삭제 명령을 받으면, 컨트롤러는 명령을 `InvalidQueueDeletion` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 남은 제출 큐가 존재하지 않는 완료 큐를 가리키게 된다
- **검증:** 시험: 제출 큐 1이 연결된 완료 큐 1의 삭제가 1h/0Ch로 끝나고 제출 큐 1을 삭제한 뒤에는 성공한다
- **출처:** S5.4-16

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'DeleteIOCQ' and Q.SqUsers > 0` | `cqe.status`로 `InvalidQueueDeletion` 보고 | 조건부 증명 |

### NVME-IOQ-027 Admin 큐의 삭제 금지

**When** I/O 큐를 삭제하면, 호스트는 `cmd.QID`를 0이 아닌 값으로 설정해야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** 0은 Admin 큐의 번호이며 Admin 큐는 삭제할 수 없다
- **검증:** 시험: 드라이버가 보내는 모든 Delete I/O SQ와 CQ 명령의 QID가 1 이상이다
- **출처:** S5.5-01, S5.6-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `DeletesQ` | `cmd.QID != 0` | 증명됨 |

### NVME-IOQ-028 존재하지 않는 큐의 삭제 처리

**If** `cmd.QID`가 0이거나 생성되어 있지 않은 큐 번호인 삭제 명령을 받으면, 컨트롤러는 명령을 `InvalidQid` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 호스트가 삭제된 것으로 믿고 다른 큐의 메모리를 회수하는 일을 막는다
- **검증:** 시험: QID 0과 만들지 않은 번호로 보낸 두 삭제 명령이 모두 1h/01h로 끝난다
- **출처:** X5.5-B, X5.6-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `DeletesQ and cmd.QID == 0` | `cqe.status`로 `InvalidQid` 보고 | 조건부 증명 |
| C2 | `cmd.op == 'DeleteIOCQ' and cmd.QID == WQ.ID and not pre(WQ.CQ)` | `cqe.status`로 `InvalidQid` 보고 | 조건부 증명 |
| C3 | `cmd.op == 'DeleteIOSQ' and cmd.QID == WQ.ID and not pre(WQ.SQ)` | `cqe.status`로 `InvalidQid` 보고 | 조건부 증명 |
| C4 | `cmd.op == 'DeleteIOCQ' and cmd.QID != WQ.ID and pre(WQ.CQ) and pre(IOCQ.Count) == 1` | `cqe.status`로 `InvalidQid` 보고 | 조건부 증명 |
| C5 | `cmd.op == 'DeleteIOSQ' and cmd.QID != WQ.ID and pre(WQ.SQ) and pre(IOSQ.Count) == 1` | `cqe.status`로 `InvalidQid` 보고 | 조건부 증명 |
| C6 | `cmd.op == 'DeleteIOCQ' and pre(IOCQ.Count) == 0` | `cqe.status`로 `InvalidQid` 보고 | 조건부 증명 |
| C7 | `cmd.op == 'DeleteIOSQ' and pre(IOSQ.Count) == 0` | `cqe.status`로 `InvalidQid` 보고 | 조건부 증명 |

### NVME-IOQ-029 삭제된 제출 큐의 남은 명령 정리

**When** `DeleteIOSQ` 명령이 성공하면, 컨트롤러는 그 큐에 제출된 모든 I/O 명령을 완료 항목을 게시한 상태나 암묵적으로 완료된 상태로 끝내 `Q.Unsettled`를 0으로 만들어야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 호스트는 완료 항목이 없는 명령을 `AbortedSqDeletion`으로 끝난 것으로 처리하고 버퍼를 회수한다
- **검증:** 시험: 명령 256개가 쌓인 큐를 삭제한 뒤 데이터 버퍼를 감시하면 삭제 완료 이후 그 버퍼에 쓰기가 없다
- **출처:** S5.6-01, S7.6.2-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'DeleteIOSQ' and Done` | `Q.Unsettled == 0` | 증명됨 |

### NVME-IOQ-030 삭제된 제출 큐에 냈던 명령의 완료 게시 금지

**When** 완료 큐 항목을 게시하면, 컨트롤러는 그 항목이 이미 삭제된 I/O 제출 큐에 제출되었던 명령의 완료가 되지 않게 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 호스트는 삭제가 성공한 시점에 남은 명령을 이미 중단된 것으로 처리했다. 늦은 완료는 같은 번호로 다시 만든 큐의 새 명령을 끝난 것으로 오인하게 한다
- **검증:** 시험: 부하 중인 제출 큐를 삭제하고 바로 같은 번호로 다시 만든 뒤 명령을 내지 않은 채 완료 큐를 10초 동안 관찰하면 그 SQID의 항목이 나타나지 않는다
- **출처:** S5.6-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cqe.status != 'None' and not pre(WQ.SQ)` | `cqe.SQID != WQ.ID` | 증명됨 |
| C2 | `cqe.status != 'None' and pre(WQ.SQ) and cqe.SQID == WQ.ID` | `cqe.SqGen == WQ.Gen` | 증명됨 |

### NVME-IOQ-031 생성된 큐의 수와 큐의 존재

**While** 어떤 번호의 I/O 제출 큐나 I/O 완료 큐가 생성되어 있는 동안, 컨트롤러는 같은 종류의 생성된 큐의 수를 1 이상으로 유지해야 한다

- **분류:** 데이터 · 필수 · EARS 상태
- **근거:** 남아 있는 큐를 없는 것으로 세면 셧다운과 초기화의 조건을 잘못 판단한다
- **검증:** 시험: 큐 3과 5를 만들고 3을 지운 뒤에도 5에 보낸 명령이 처리되고 만들지 않은 큐 7의 삭제 요청은 성공하지 않는다
- **출처:** X5.3-A, X5.4-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `WQ.SQ` | `IOSQ.Count >= 1` | 조건부 증명 |
| C2 | `WQ.CQ` | `IOCQ.Count >= 1` | 조건부 증명 |

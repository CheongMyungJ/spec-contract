<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# NVME-INIT 리셋, 초기화, 셧다운

Controller Level Reset의 결과와 호스트의 초기화 순서, 큐 단위 리셋, 셧다운 절차를 정합니다 (7.3, 7.4, 7.6).

상태: active · 요구사항 38개 · 계약이 있는 요구사항 29개

## 요구사항

### NVME-INIT-001 리셋에서 준비 비트 해제

**When** Controller Reset 외의 Controller Level Reset이 일어나면, 컨트롤러는 `CSTS.RDY`를 0으로 지워야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 호스트가 이전 상태를 준비된 상태로 잘못 읽지 않게 한다. Controller Reset의 경우는 내부 정리에 시간이 걸리므로 NVME-REG-026이 다룬다
- **검증:** 시험: 세 종류의 외부 리셋 각각의 직후에 CSTS.RDY를 읽으면 0이다
- **출처:** X7.3.2-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Rst.Ext != 'None'` | `not CSTS.RDY` | 조건부 증명 |

### NVME-INIT-002 리셋에서 I/O 큐 삭제

**When** Controller Level Reset이 일어나면, 컨트롤러는 모든 I/O 제출 큐와 완료 큐를 삭제하여 `IOSQ.Count`와 `IOCQ.Count`를 0으로 만들어야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 호스트가 큐 메모리를 회수하고 처음부터 다시 만들 수 있어야 한다
- **검증:** 시험: 큐를 8쌍 만든 뒤 리셋하면 같은 번호로 큐 생성이 다시 성공한다
- **출처:** X7.3.2-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AnyReset` | `IOSQ.Count == 0 and IOCQ.Count == 0` | 조건부 증명 |

### NVME-INIT-003 리셋에서 큐 할당 수 초기화

**When** Controller Level Reset이 일어나면, 컨트롤러는 `NQ.SqAllocated`와 `NQ.CqAllocated`를 할당 전 상태인 0으로 되돌려야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 큐 할당 수는 리셋 때 초기화되는 내부 상태이다
- **검증:** 시험: 리셋 뒤 Number of Queues를 다시 설정하면 이전과 다른 수를 할당받을 수 있다
- **출처:** X7.3.2-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AnyReset` | `NQ.SqAllocated == 0 and NQ.CqAllocated == 0` | 조건부 증명 |

### NVME-INIT-004 리셋 이후 I/O 재개 조건

**When** 번호가 0이 아닌 제출 큐의 Tail Doorbell을 쓰거나 Shadow Doorbell로 명령을 제출하면, 호스트는 마지막 Controller Level Reset 이후에 I/O 제출 큐와 완료 큐를 생성해 둔 상태여야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** 리셋은 모든 I/O 큐를 삭제한다. 활성화와 준비 비트 대기는 NVME-REG-028이 다룬다
- **검증:** 시험: 리셋을 일으킨 뒤 큐 생성 명령이 완료되기 전에는 I/O Doorbell 쓰기가 관찰되지 않는다
- **출처:** S7.3.2-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RegSubmits and (pre(IOSQ.Count) == 0 or pre(IOCQ.Count) == 0)` | `Reg.DbQid == 0` | 증명됨 |
| C2 | `Sh.Submits and (pre(IOSQ.Count) == 0 or pre(IOCQ.Count) == 0)` | `Sh.Qid == 0` | 증명됨 |

### NVME-INIT-005 큐 삭제 전의 명령 완료 대기

**While** 큐의 명령을 한꺼번에 중단하려는 경우가 아닌 상태에서, **When** I/O 큐를 삭제하면, 호스트는 그 큐에 관련된 명령이 모두 완료된 상태로 두는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 복합
- **근거:** 남은 명령은 중단되며 완료 항목이 게시되지 않을 수도 있다
- **검증:** 시험: 정상적인 큐 재설정 과정에서 삭제 명령 이전에 제출한 모든 명령의 완료가 관찰된다
- **출처:** S7.3.3-01, S7.3.3-02, S7.6.2-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not Host.WantsMassAbort and Q.Outstanding > 0` | `cmd.op not in {'DeleteIOSQ','DeleteIOCQ'}` | 증명됨 |

### NVME-INIT-007 Admin 동작과 I/O 스레드의 조율

**When** I/O 큐에 영향을 주는 Admin 명령을 제출하면, 호스트는 그 큐를 사용하는 스레드와 미리 조율하는 것이 권고된다

- **분류:** 제약 · 권고 · EARS 이벤트
- **근거:** 조율하지 않으면 삭제된 큐에 명령을 제출하는 것과 같은 피할 수 있는 오류가 생긴다
- **검증:** 검사: 드라이버가 큐 삭제와 재설정 전에 해당 큐의 제출 경로를 잠그는지 확인한다
- **출처:** S7.4.2-01

**계약 없음 (증명 대상 아님):** 호스트 내부 스레드의 조율 방법이며 규격이 범위 밖이라고 밝혔다

### NVME-INIT-008 한 큐의 모든 명령 중단

**When** 한 I/O 제출 큐의 모든 명령을 중단하려고 하면, 호스트는 그 제출 큐를 삭제하고 삭제가 완료된 뒤 다시 생성하는 것이 권고된다

- **분류:** 기능 · 권고 · EARS 이벤트
- **근거:** 명령마다 Abort를 보내는 것보다 빠르고 중단 완료 시점이 분명하다
- **검증:** 시험: 256개가 쌓인 큐를 중단할 때 삭제 1회와 생성 1회만 관찰되고 삭제 완료가 생성보다 앞선다
- **출처:** S7.4.3-01, S7.4.3-02

**계약 없음 (증명 대상 아님):** 여러 단계에 걸친 절차의 순서이다. 각 단계의 조건은 NVME-INIT-005와 큐 생성과 삭제 명령의 요구사항이 계약으로 다룬다

### NVME-INIT-009 이전 리셋 완료 대기

**When** `CC.EN`을 0에서 1로 바꾸면, 호스트는 그 전에 `CSTS.RDY`가 0임을 확인한 상태로 두는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 이벤트
- **근거:** 이전 리셋이 끝나기 전에 활성화하면 두 과정이 겹친다
- **검증:** 시험: 비활성화 직후 다시 활성화할 때 CSTS.RDY가 0으로 읽힌 뒤에만 CC.EN 쓰기가 관찰된다
- **출처:** S7.6.1-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(CSTS.RDY) and not pre(CC.EN)` | `not CC.EN` | 증명됨 |

### NVME-INIT-010 큐 수를 알기 전의 인터럽트 설정

**While** I/O 큐 할당 수가 정해지지 않은 동안, 호스트는 인터럽트 벡터를 하나만 사용하는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 상태
- **근거:** 필요한 벡터 수는 큐 수가 정해져야 알 수 있다
- **검증:** 시험: Number of Queues 완료 전에는 활성화된 벡터가 하나뿐이다
- **출처:** S7.6.1-02, S7.6.1-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(NQ.CqAllocated) == 0` | `Int.VectorsUsed == 1` | 증명됨 |

### NVME-INIT-011 활성화 전의 Admin 큐 설정

**When** `CC.EN`을 0에서 1로 바꾸면, 호스트는 `AQA.ASQS`와 `AQA.ACQS`를 각각 1 이상으로 설정해 두는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 이벤트
- **근거:** 0부터 세는 값이므로 1이 최소 크기인 항목 두 개를 뜻하며 0인 채로 활성화한 결과는 정의되지 않는다
- **검증:** 시험: 활성화 시점의 AQA에서 두 크기 필드가 모두 1 이상이다
- **출처:** S7.6.1-03, S7.6.1-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `rise(CC.EN)` | `AQA.ASQS >= 1 and AQA.ACQS >= 1` | 증명됨 |

### NVME-INIT-012 첫 명령 제출 전의 준비 확인

**When** 활성화한 뒤 첫 명령을 제출하면, 호스트는 그 전에 `CSTS.RDY`가 1임을 확인해 두는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 이벤트
- **근거:** 준비되기 전에 제출한 명령의 결과는 정의되지 않는다
- **검증:** 시험: 활성화 과정에서 CSTS.RDY가 1로 읽힌 뒤에만 첫 Doorbell 쓰기가 관찰된다
- **출처:** S7.6.1-09, S7.6.1-01

**계약 없음 (증명 대상 아님):** NVME-REG-028이 같은 조건을 더 강한 의무로 이미 계약했다. 7.6.1절의 권고를 추적하기 위해 남긴다

### NVME-INIT-013 컨트롤러 구성 확인

**When** 활성화한 컨트롤러가 준비되면, 호스트는 I/O 큐의 수를 정하거나 I/O 큐를 만들기 전에 Identify Controller 자료 구조를 읽어 컨트롤러의 구성을 확인하는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 이벤트
- **근거:** 큐 항목 크기와 전송 크기의 한계가 그 자료 구조에 있다
- **검증:** 시험: 초기화 기록에서 Identify Controller 완료가 Number of Queues 설정과 첫 큐 생성보다 앞서며 I/O 큐가 없는 컨트롤러에서도 관찰된다
- **출처:** S7.6.1-10, S7.6.1-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not pre(Host.KnowsCtrl)` | `cmd.op not in {'CreateIOCQ','CreateIOSQ'} and not (cmd.op == 'SetFeatures' and cmd.FID == 'NumQueues')` | 조건부 증명 |

### NVME-INIT-014 네임스페이스 구성 확인

**When** 활성화한 컨트롤러가 준비되면, 호스트는 Identify Controller 자료 구조를 읽은 뒤에, 그리고 I/O 큐의 수를 정하거나 I/O 큐를 만들기 전에, 연결된 네임스페이스마다 Identify Namespace 자료 구조를 읽어 그 구성을 확인하는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 이벤트
- **근거:** 논리 블록 크기와 네임스페이스 크기가 그 자료 구조에 있다
- **검증:** 시험: 초기화 기록에서 연결된 네임스페이스마다 Identify Namespace 완료가 Identify Controller 완료보다 뒤에 있고 Number of Queues 설정과 첫 큐 생성보다 앞선다
- **출처:** S7.6.1-11, S7.6.1-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not pre(Host.KnowsNs)` | `cmd.op not in {'CreateIOCQ','CreateIOSQ'} and not (cmd.op == 'SetFeatures' and cmd.FID == 'NumQueues')` | 조건부 증명 |
| C2 | `cmd.op == 'Identify' and cmd.CNS == 'Namespace' and cmd.NsidKind == 'Active'` | `pre(Host.KnowsCtrl)` | 조건부 증명 |

### NVME-INIT-015 구성 정보의 폐기

**When** Controller Level Reset이 일어나면, 호스트는 `Host.KnowsCtrl`, `Host.KnowsNs`, `Host.IrqSetUp`을 모두 거짓으로 되돌리고 Controller Reset이 아니면 `Host.PciSetUp`도 거짓으로 되돌려야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** 새 펌웨어 활성화 등으로 구성이 달라졌을 수 있다
- **검증:** 시험: 리셋 뒤에 두 Identify 명령과 인터럽트 설정이 다시 관찰된다
- **출처:** 파생: S7.3.2-01은 리셋 뒤 구성을 다시 하도록 한다. 리셋 전에 읽은 정보를 계속 쓰면 NVME-INIT-013과 014가 의미를 잃는다. PCI 레지스터는 Controller Reset을 뺀 모든 리셋에서 초기화된다 (7.3.2절)

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AnyReset` | `not Host.KnowsCtrl and not Host.KnowsNs and not Host.IrqSetUp` | 증명됨 |
| C2 | `Rst.Ext != 'None'` | `not Host.PciSetUp` | 증명됨 |

### NVME-INIT-016 큐 할당 이후의 큐 생성

**When** I/O 큐를 생성하면, 호스트는 이미 만든 큐의 수가 Number of Queues 기능으로 할당받은 수보다 적은 상태로 두는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 이벤트
- **근거:** 할당받지 않은 큐는 생성에 실패한다
- **검증:** 시험: 4쌍만 할당하는 장치에서 드라이버가 제출 큐와 완료 큐를 각각 4개까지만 생성한다
- **출처:** S7.6.1-12, S7.6.1-14, S7.6.1-15, S7.6.1-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(IOSQ.Count) >= pre(NQ.SqAllocated)` | `cmd.op != 'CreateIOSQ'` | 증명됨 |
| C2 | `pre(IOCQ.Count) >= pre(NQ.CqAllocated)` | `cmd.op != 'CreateIOCQ'` | 증명됨 |

### NVME-INIT-017 큐 할당 이후의 인터럽트 설정

**When** I/O 완료 큐를 생성하면, 호스트는 그 전에 큐 수에 맞춰 MSI 또는 MSI-X 레지스터를 설정해 둔 상태로 두는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 이벤트
- **근거:** 완료 큐를 만들 때 지정하는 벡터가 이미 동작해야 한다
- **검증:** 시험: 초기화 기록에서 인터럽트 설정이 첫 완료 큐 생성보다 앞선다
- **출처:** S7.6.1-13, S7.6.1-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not pre(Host.IrqSetUp)` | `cmd.op != 'CreateIOCQ'` | 증명됨 |

### NVME-INIT-018 비동기 이벤트 알림 준비

**When** 컨트롤러가 준비되면, 호스트는 받으려는 선택 이벤트를 Set Features로 켜고 Asynchronous Event Request 명령을 하나 이상 제출해 두는 것이 권고된다

- **분류:** 기능 · 권고 · EARS 이벤트
- **근거:** 대기 중인 요청이 없으면 이벤트가 호스트에 전달되지 않는다
- **검증:** 시험: 초기화가 끝난 뒤 온도 임계값을 낮추면 이벤트 완료가 관찰된다
- **출처:** S7.6.1-16, S7.6.1-17, S7.6.1-01

**계약 없음 (증명 대상 아님):** 준비된 뒤 언제 해도 되는 동작이어서 특정 단계의 의무로 나타낼 수 없다

### NVME-INIT-019 D3 상태에서 나올 때의 초기화

**When** 컨트롤러가 D3 전원 상태에서 나오면, 호스트는 이 Spec의 초기화 순서를 처음부터 수행하는 것이 권고된다

- **분류:** 기능 · 권고 · EARS 이벤트
- **근거:** D3에 들어갈 때 셧다운 절차를 거쳤으므로 큐와 설정이 남아 있지 않다
- **검증:** 시험: 절전 모드에서 깨어난 뒤의 기록이 처음 부팅할 때의 초기화 기록과 같은 순서이다
- **출처:** S7.6.1-19

**계약 없음 (증명 대상 아님):** 여러 단계로 된 절차 전체를 다시 하라는 권고이며 각 단계는 NVME-INIT-009~018이 다룬다

### NVME-INIT-020 소프트웨어 진행 표시 갱신

**When** 초기화를 마치면, 호스트는 부팅 전 소프트웨어와 운영체제 드라이버 각각이 Software Progress Marker 기능을 갱신하는 것이 권고된다

- **분류:** 기능 · 권고 · EARS 이벤트
- **근거:** 운영체제 없이 반복 부팅된 횟수로 캐시 데이터의 신뢰도를 판단한다
- **검증:** 시험: 부팅 전 단계만 3번 반복하면 값이 3이고 운영체제가 올라온 뒤에는 0이다
- **출처:** S7.6.1.1-01

**계약 없음 (증명 대상 아님):** 부팅 전 소프트웨어와 드라이버라는 서로 다른 주체의 절차여서 한 호스트의 단계별 값으로 나타낼 수 없다

### NVME-INIT-021 셧다운 처리 시작 표시

**While** Controller Level Reset이 일어나지 않는 동안, **When** 호스트가 셧다운 알림을 새로 썼으나 내부 처리가 남아 있으면, 컨트롤러는 `CSTS.SHST`를 처리 중으로 설정해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 호스트가 전원을 끊어도 되는 시점을 구분할 수 있어야 한다
- **검증:** 시험: 쓰기 부하 직후 CC.SHN을 쓰면 SHST가 01b를 거쳐 10b가 된다
- **출처:** X3.1.6-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `ShnRequested and not Ctrl.ShutdownDone and not AnyReset` | `CSTS.SHST == 'Occurring'` | 증명됨 |

### NVME-INIT-022 셧다운 처리 완료 표시

**While** Controller Level Reset이 일어나지 않는 동안, **When** 호스트가 알린 셧다운에 필요한 내부 처리를 모두 마치면, 컨트롤러는 `CSTS.SHST`를 완료로 설정해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 이 값을 본 호스트는 전원을 끊어도 안전하다고 판단한다
- **검증:** 시험: SHST가 10b가 된 직후 전원을 끊는 시험을 1000회 반복해도 완료된 쓰기가 모두 남아 있다
- **출처:** X3.1.6-A, S7.6.2-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `(ShnRequested or pre(CSTS.SHST) == 'Occurring') and Ctrl.ShutdownDone and not AnyReset` | `CSTS.SHST == 'Complete'` | 증명됨 |

### NVME-INIT-023 리셋에서 셧다운 상태 초기화

**When** Controller Level Reset이 일어나면, 컨트롤러는 `CSTS.SHST`를 정상 동작으로 되돌려야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 셧다운 뒤 다시 명령을 처리하는 유일한 방법이 리셋이다
- **검증:** 시험: 셧다운 완료 뒤 CC.EN을 지우면 SHST가 00b가 된다
- **출처:** X7.3.2-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AnyReset` | `CSTS.SHST == 'Normal'` | 증명됨 |

### NVME-INIT-024 셧다운 이후의 명령 제출 조건

**While** `CSTS.SHST`가 셧다운 완료를 나타내는 동안, 호스트는 Controller Level Reset으로 `CSTS.SHST`를 정상 동작으로 되돌리기 전에는 명령을 제출하지 않아야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 셧다운된 컨트롤러는 리셋해야만 명령을 다시 처리한다
- **검증:** 시험: 셧다운 완료 뒤 CC.EN을 0으로 만들기 전에는 Doorbell 쓰기가 관찰되지 않는다
- **출처:** S3.1.6-01, S7.6.2-10

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(CSTS.SHST) == 'Complete'` | `not RegSubmits and not Sh.Submits` | 증명됨 |

### NVME-INIT-025 셧다운 시작 이후의 I/O 제출 중지

**While** `CC.SHN`에 셧다운 알림이 쓰여 있는 동안, 호스트는 I/O 제출 큐의 Doorbell을 쓰거나 Shadow Doorbell을 갱신하여 명령을 제출하지 않는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 상태
- **근거:** 새 명령은 셧다운 처리 시간을 늘리고 중단될 수 있다
- **검증:** 시험: 부하 중에 정상 셧다운과 비정상 셧다운을 시작하면 이후 I/O Doorbell 쓰기가 없다
- **출처:** S7.6.2-01, S7.6.2-06

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RegSubmits and pre(CC.SHN) != 'None'` | `Reg.DbQid == 0` | 증명됨 |
| C2 | `Sh.Submits and pre(CC.SHN) != 'None'` | `Sh.Qid == 0` | 증명됨 |

### NVME-INIT-026 정상 셧다운 전의 정리

**If** 완료되지 않은 I/O 명령이나 삭제하지 않은 I/O 큐가 있으면, 호스트는 `CC.SHN`을 정상 셧다운으로 바꾸지 않는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 이상 상황
- **근거:** 큐를 먼저 삭제하면 남은 명령의 결과가 모두 정해진 상태에서 셧다운한다
- **검증:** 시험: 정상 종료 기록에서 마지막 I/O 완료와 모든 큐 삭제 완료가 CC.SHN 쓰기보다 앞선다
- **출처:** S7.6.2-01, S7.6.2-02, S7.6.2-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Host.IoOutstanding > 0 or pre(IOSQ.Count) > 0 or pre(IOCQ.Count) > 0` | `not (changed(CC.SHN) and CC.SHN == 'Normal')` | 증명됨 |

### NVME-INIT-027 셧다운 종류의 표시

**When** 정상 셧다운이나 비정상 셧다운을 시작하면, 호스트는 `CC.SHN`에 그 종류에 맞는 값(정상 01b, 비정상 10b)을 쓰는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 이벤트
- **근거:** 컨트롤러는 종류에 따라 정리할 범위를 정한다
- **검증:** 시험: 운영체제 종료에서는 01b가, 전원 이상 처리에서는 10b가 관찰된다
- **출처:** S7.6.2-01, S7.6.2-04, S7.6.2-06, S7.6.2-07

**계약 없음 (증명 대상 아님):** 호스트가 어떤 종류를 의도했는지는 CC.SHN 값 외에 드러나지 않아 계약으로 쓰면 이름만 바꾼 같은 말이 된다

### NVME-INIT-028 D3 상태에 들어갈 때의 셧다운

**When** 컨트롤러를 D3 전원 상태로 바꾸려고 하면, 호스트는 정상 셧다운 절차를 먼저 수행하는 것이 권고된다

- **분류:** 기능 · 권고 · EARS 이벤트
- **근거:** D3에서 전원이 꺼질 수 있다
- **검증:** 시험: 절전 모드 진입 기록에서 SHST 완료가 PMCSR의 D3 쓰기보다 앞선다
- **출처:** S7.6.2-05

**계약 없음 (증명 대상 아님):** 여러 단계로 된 절차 전체를 가리키는 권고이며 각 단계는 NVME-INIT-025와 026이 다룬다

### NVME-INIT-029 전원을 끊기 전의 대기

**If** 셧다운이 완료되지 않았고 알림을 쓴 뒤 `IDC.RTD3E`가 보고한 시간(0이면 1초)이 지나지 않았으면, 호스트는 컨트롤러의 전원을 끊지 않는 것이 권고된다

- **분류:** 성능 · 권고 · EARS 이상 상황
- **근거:** 컨트롤러가 휘발성 데이터를 옮기기 전에 전원이 끊기면 데이터를 잃는다
- **검증:** 시험: RTD3E가 0인 장치에서는 1초, 3초를 보고한 장치에서는 3초 안에 전원을 끊지 않는다
- **출처:** S7.6.2-08

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(CC.SHN) != 'None' and pre(CSTS.SHST) != 'Complete' and T.SinceShn < ShutdownWait` | `not Host.CutsPower` | 증명됨 |

### NVME-INIT-030 셧다운 처리 중의 비활성화 금지

**While** `CSTS.SHST`가 처리 중이고 호스트가 마지막으로 읽은 `CSTS.CFS`가 1이 아닌 동안, 호스트는 `CC.EN`을 1에서 0으로 바꾸지 않는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 상태
- **근거:** Controller Reset이 겹치면 셧다운 처리 시간이 늘어난다
- **검증:** 시험: SHST가 01b이고 CFS가 0인 동안에는 CC.EN을 지우는 쓰기가 관찰되지 않는다
- **출처:** S7.6.2-09

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(CSTS.SHST) == 'Occurring' and not CfsRead` | `not CtrlReset` | 증명됨 |

### NVME-INIT-031 셧다운 시점의 Admin 명령

**If** Asynchronous Event Request가 아닌 Admin 명령이 완료되지 않았으면, 호스트는 전원 차단이나 PCI 전원 관리 상태 변경이 임박하여 비정상 셧다운을 알리는 경우 말고는 `CC.SHN`에 셧다운 알림을 새로 쓰지 않는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 이상 상황
- **근거:** 결과를 모르는 Admin 명령이 남으면 다음 초기화 때 상태를 알 수 없다
- **검증:** 시험: Identify 명령이 처리되는 중에 종료를 시작하면 완료를 확인한 뒤에 CC.SHN 쓰기가 관찰된다
- **출처:** S7.6.2-12

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Host.AdminOutstanding > 0 and ShnRequested` | `Host.PowerDownNext and CC.SHN == 'Abrupt'` | 증명됨 |

### NVME-INIT-032 리셋에서 명령 처리 중단

**When** Controller Level Reset이 일어나면, 컨트롤러는 리셋 전에 받은 Admin 명령과 I/O 명령의 처리를 모두 멈춰야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 호스트가 회수한 메모리에 이전 명령의 데이터가 쓰이는 것을 막는다
- **검증:** 시험: Read 256개를 처리하는 중에 리셋한 뒤 데이터 버퍼를 고정된 무늬로 채우면 10초 뒤에도 무늬가 그대로이다
- **출처:** X7.3.2-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AnyReset` | `not Ctrl.RunsOldCmd` | 증명됨 |

### NVME-INIT-033 리셋에서 레지스터와 내부 상태 초기화

**When** Controller Level Reset이 일어나면, 컨트롤러는 Controller Reset에서의 Admin 큐 레지스터(AQA, ASQ, ACQ)와 PMRMSCL과 PMRMSCU, Controller Reset과 Function Level Reset에서의 CMBMSC를 뺀 3장의 모든 컨트롤러 레지스터와 내부 컨트롤러 상태를 리셋 값으로 초기화해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 호스트가 리셋 뒤의 컨트롤러를 알려진 상태에서 다시 설정할 수 있다
- **검증:** 시험: 리셋 종류마다 리셋 전에 바꿔 둔 레지스터를 읽어 예외가 아닌 것은 모두 3장 표의 Reset 열과 같다
- **출처:** X7.3.2-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AnyReset and not ResetExempt` | `Rst.TargetAfter == 'Default'` | 증명됨 |

### NVME-INIT-034 Controller Reset에서 Admin 큐 레지스터 유지

**When** Controller Reset이 일어나면, 컨트롤러는 Admin 큐 레지스터(AQA, ASQ, ACQ)의 값을 그대로 유지해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 호스트가 Admin 큐를 다시 설정하지 않고 컨트롤러를 다시 활성화할 수 있다
- **검증:** 시험: CC.EN을 0으로 만든 전후에 읽은 AQA와 ASQ와 ACQ가 같다
- **출처:** X7.3.2-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CtrlReset and Rst.Target == 'AdminQRegs'` | `Rst.TargetAfter == 'Kept'` | 증명됨 |

### NVME-INIT-035 리셋 이후의 재개 순서

**When** Controller Level Reset 뒤에 컨트롤러를 다시 사용하려고 하면, 호스트는 필요한 레지스터를 다시 설정하고 `CC.EN`을 1로 쓰고 `CSTS.RDY`가 1이 되기를 기다린 다음 필요한 만큼 Admin 명령으로 컨트롤러를 구성하고 I/O 큐를 만든 뒤에 일반 I/O를 시작해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 리셋이 레지스터와 큐와 내부 상태를 지우므로 앞 단계를 거치지 않은 동작은 실패한다
- **검증:** 시험: 리셋 종류마다 리셋 뒤의 기록에서 다섯 단계가 이 순서로 관찰된 다음 첫 I/O Doorbell 쓰기가 나온다
- **출처:** S7.3.2-01

**계약 없음 (증명 대상 아님):** 여러 단계에 걸친 절차이다. 단계 사이의 순서는 NVME-REG-014와 REG-028과 REG-031, NVME-INIT-004와 011과 013과 016이 계약으로 정한다

### NVME-INIT-037 활성화 전의 PCI 설정

**When** `CC.EN`을 0에서 1로 바꾸면, 호스트는 그 전에 전원 관리 기능을 포함한 PCI와 PCI Express 레지스터를 시스템 구성에 맞게 설정해 둔 상태로 두는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 이벤트
- **근거:** 메모리 접근과 버스 마스터 기능이 꺼져 있으면 컨트롤러가 큐를 읽지 못한다
- **검증:** 시험: 초기화 기록에서 PCI 설정 공간의 쓰기가 CC.EN 쓰기보다 앞선다
- **출처:** S7.6.1-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `rise(CC.EN)` | `pre(Host.PciSetUp)` | 증명됨 |

### NVME-INIT-038 이전 리셋이 끝나기 전의 설정 보류

**While** `CSTS.RDY`가 1인 동안, **If** Controller Reset 외의 Controller Level Reset이 일어나지 않고 `CC.EN`을 0에서 1로 바꾸는 중도 아니면, 호스트는 Admin 큐의 크기(AQA)와 시작 주소(ASQ와 ACQ)를, 그리고 컨트롤러가 지원하는 값이 들어 있는 `CC.AMS`와 `CC.MPS`와 `CC.CSS`를 바꾸지 않는 것이 권고된다

- **분류:** 기능 · 권고 · EARS 복합
- **근거:** 이전 설정으로 아직 동작 중인 컨트롤러가 바뀐 주소나 크기를 읽으면 잘못된 메모리에 접근할 수 있다
- **검증:** 시험: CC.EN을 1에서 0으로 바꾼 뒤 CSTS.RDY가 0으로 읽히기 전에는 AQA와 ASQ와 ACQ와 CC의 설정 필드를 바꾸는 쓰기가 관찰되지 않는다
- **출처:** S7.6.1-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(CSTS.RDY) and Rst.Ext == 'None' and not rise(CC.EN)` | `stable(AQA.ASQS) and stable(AQA.ACQS) and stable(ASQ.Addr) and stable(ACQ.Addr)` | 조건부 증명 |
| C2 | `pre(CSTS.RDY) and Rst.Ext == 'None' and not rise(CC.EN)` | `implies(pre(AmsValid), stable(CC.AMS)) and implies(pre(MpsValid), stable(CC.MPS)) and implies(pre(CssValid), stable(CC.CSS))` | 조건부 증명 |

### NVME-INIT-039 PCI 설정 전의 컨트롤러 설정 보류

**While** PCI와 PCI Express 레지스터를 시스템 구성에 맞게 아직 설정하지 않은 동안, **If** Controller Reset 외의 Controller Level Reset이 일어나지 않고 `CC.EN`을 0에서 1로 바꾸는 중도 아니면, 호스트는 Admin 큐의 크기(AQA)와 시작 주소(ASQ와 ACQ)를, 그리고 컨트롤러가 지원하는 값이 들어 있는 `CC.AMS`와 `CC.MPS`와 `CC.CSS`를 바꾸지 않는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 복합
- **근거:** PCI 설정이 끝나기 전에는 레지스터 접근이 컨트롤러에 닿지 않을 수 있다
- **검증:** 시험: 전원을 켠 뒤의 초기화 기록에서 PCI 구성 공간의 마지막 설정 쓰기가 AQA와 ASQ와 ACQ와 CC에 대한 첫 쓰기보다 앞선다
- **출처:** S7.6.1-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not pre(Host.PciSetUp) and Rst.Ext == 'None' and not rise(CC.EN)` | `stable(AQA.ASQS) and stable(AQA.ACQS) and stable(ASQ.Addr) and stable(ACQ.Addr)` | 조건부 증명 |
| C2 | `not pre(Host.PciSetUp) and Rst.Ext == 'None' and not rise(CC.EN)` | `implies(pre(AmsValid), stable(CC.AMS)) and implies(pre(MpsValid), stable(CC.MPS)) and implies(pre(CssValid), stable(CC.CSS))` | 조건부 증명 |

### NVME-INIT-040 Admin 큐 설정 전의 CC 설정 보류

**While** Admin 제출 큐나 Admin 완료 큐의 크기 필드(`AQA.ASQS`와 `AQA.ACQS`)가 0h인 동안, **If** Controller Reset 외의 Controller Level Reset이 일어나지 않고 `CC.EN`을 0에서 1로 바꾸는 중도 아니면, 호스트는 컨트롤러가 지원하는 값이 들어 있는 `CC.AMS`와 `CC.MPS`와 `CC.CSS`를 바꾸지 않는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 복합
- **근거:** 정해진 순서로 설정하면 어느 단계에서 실패했는지 레지스터 값으로 알 수 있다
- **검증:** 시험: 전원을 켠 뒤의 초기화 기록에서 AQA와 ASQ와 ACQ에 대한 쓰기가 CC에 대한 첫 쓰기보다 앞선다
- **출처:** S7.6.1-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `(pre(AQA.ASQS) == 0 or pre(AQA.ACQS) == 0) and Rst.Ext == 'None' and not rise(CC.EN)` | `implies(pre(AmsValid), stable(CC.AMS)) and implies(pre(MpsValid), stable(CC.MPS)) and implies(pre(CssValid), stable(CC.CSS))` | 조건부 증명 |

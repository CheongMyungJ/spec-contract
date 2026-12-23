<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# NVME-LOG Get Log Page 명령과 기본 로그 페이지

Get Log Page 명령의 공통 규칙과 로그 01h~06h(오류, SMART, 펌웨어 슬롯, 바뀐 네임스페이스, 명령 영향, 자체 시험)의 내용을 정합니다 (5.14~5.14.1.6, 5.14.2).

상태: active · 요구사항 48개 · 계약이 있는 요구사항 47개

## 요구사항

### NVME-LOG-001 지원하지 않는 로그 요청의 거부

**If** 지원하지 않는 로그 식별자로 Get Log Page 명령을 받으면, 컨트롤러는 명령을 `InvalidField` 상태로 중단하는 것이 권고된다

- **분류:** 기능 · 권고 · EARS 이상 상황
- **근거:** 호스트가 의미 없는 버퍼 내용을 로그로 해석하지 않게 한다
- **검증:** 시험: 지원하지 않는 LID와 예약된 LID 10h를 요청하면 성공으로 끝나지 않고 0h/02h로 끝난다. 결정 기록 D-C01에 따라 1h/09h도 합격으로 본다
- **출처:** S5.14-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `ReadsLog and not LidSupported` | `cqe.status`로 `InvalidField` 보고 | 조건부 증명 |

### NVME-LOG-002 지원하지 않는 로그의 전용 상태 코드

**If** 지원하지 않거나 예약된 로그 식별자로 Get Log Page 명령을 받으면, 컨트롤러는 명령을 `InvalidLogPage` 상태로 중단할 수 있다

- **분류:** 기능 · 허용 · EARS 이상 상황
- **근거:** Figure 243이 이 상황의 명령 전용 상태를 따로 정의한다
- **검증:** 시험: 예약된 LID 10h를 요청한 명령의 상태가 1h/09h 또는 0h/02h 중 하나이다
- **출처:** X5.14.2-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `ReadsLog and not LidSupported` | `cqe.status == 'InvalidLogPage'` 허용 | 증명됨 |

### NVME-LOG-003 비동기 이벤트와 무관한 로그의 RAE 비트

**When** 비동기 이벤트와 함께 쓰이지 않는 로그를 요청하면, 호스트는 `cmd.RAE`를 0으로 지우는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 이벤트
- **근거:** 유지할 이벤트가 없는 로그에서는 비트에 의미가 없다
- **검증:** 시험: 로그 05h, 06h, 07h, 0Dh를 요청하는 드라이버 명령의 CDW10 비트 15가 0이다
- **출처:** S5.14-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `ReadsLog and cmd.LID in {'CmdEffects','SelfTest','TelemetryHost','PersistentEvent'}` | `not cmd.RAE` | 조건부 증명 |

### NVME-LOG-004 로그가 요구하는 식별자 지정

**When** Endurance Group Information 로그나 Predictable Latency Per NVM Set 로그를 요청하면, 호스트는 `cmd.LSI`에 읽으려는 Endurance Group 또는 NVM Set의 유효한 식별자를 넣어야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** 두 로그는 대상마다 따로 있어 식별자가 없으면 어느 것을 돌려줄지 정해지지 않는다. 식별자 0h는 예약되어 있다
- **검증:** 시험: 로그 09h와 0Ah를 요청하는 명령의 CDW11 상위 16비트가 1 이상이고 각각 ENDGIDMAX와 NSETIDMAX 이하이다
- **출처:** S5.14-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `ReadsLog and cmd.LID == 'EnduranceGroup'` | `1 <= cmd.LSI and cmd.LSI <= IDC.ENDGIDMAX` | 조건부 증명 |
| C2 | `ReadsLog and cmd.LID == 'PredLatPerSet'` | `1 <= cmd.LSI and cmd.LSI <= IDC.NSETIDMAX` | 조건부 증명 |

### NVME-LOG-005 로그 페이지 오프셋의 정렬

**When** Get Log Page 명령을 제출하면, 호스트는 `cmd.LPO`를 4바이트의 배수로 설정해야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** 로그 데이터는 dword 단위로 전송된다
- **검증:** 시험: 드라이버가 보내는 모든 Get Log Page 명령에서 CDW12의 비트 1:0이 00b이다
- **출처:** S5.14-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `ReadsLog` | `cmd.LPO % 4 == 0` | 조건부 증명 |

### NVME-LOG-006 정렬되지 않은 오프셋의 거부 허용

**Where** 로그 페이지 오프셋을 지원하는 경우, **If** `cmd.LPO`가 4바이트의 배수가 아닌 Get Log Page 명령을 받으면, 컨트롤러는 명령을 `InvalidField` 상태로 중단하거나 검사하지 않고 처리할 수 있다

- **분류:** 기능 · 허용 · EARS 복합
- **근거:** 컨트롤러에는 비트 1:0을 검사할 의무가 없다
- **검증:** 시험: 오프셋 2를 요청한 명령이 0h/02h로 끝나거나 성공으로 끝난다. 두 결과가 모두 합격이다
- **출처:** S5.14-06

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `ReadsLog and IDC.LPA_Extended and cmd.LPO % 4 != 0` | `cqe.status == 'InvalidField'` 허용 | 증명됨 |
| C2 | `ReadsLog and IDC.LPA_Extended and cmd.LPO % 4 != 0` | `Done` 허용 | 증명됨 |

### NVME-LOG-007 정렬되지 않은 오프셋의 처리

**Where** 로그 페이지 오프셋을 지원하는 경우, **If** `cmd.LPO`가 4바이트의 배수가 아닌 Get Log Page 명령을 오류로 중단하지 않고 완료하면, 컨트롤러는 비트 1:0을 00b로 본 위치부터 로그 데이터를 돌려주어야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 검사를 생략한 컨트롤러마다 다른 위치의 데이터를 돌려주지 않게 한다
- **검증:** 시험: 오프셋 5, 6, 7을 요청한 명령이 성공하면 돌려받은 데이터가 오프셋 4를 요청했을 때와 같다
- **출처:** S5.14-07

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `ReadsLog and IDC.LPA_Extended and cmd.LPO % 4 != 0 and Done` | `LOG.StartOffset == cmd.LPO - cmd.LPO % 4` | 증명됨 |

### NVME-LOG-008 로그 크기를 넘는 오프셋의 거부

**Where** 로그 페이지 오프셋을 지원하는 경우, **If** `cmd.LPO`가 요청한 로그 페이지의 크기보다 큰 Get Log Page 명령을 받으면, 컨트롤러는 명령을 `InvalidField` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 로그 밖의 위치에는 돌려줄 데이터가 없다
- **검증:** 시험: 512바이트인 로그 02h에서 오프셋 516을 요청하면 0h/02h로 끝나고 오프셋 508은 성공한다. 오프셋이 크기와 같은 512는 이 요구사항의 오류가 아니다
- **출처:** S5.14-08

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `ReadsLog and IDC.LPA_Extended and cmd.LPO > LogSize` | `cqe.status`로 `InvalidField` 보고 | 조건부 증명 |

### NVME-LOG-009 네임스페이스 범위가 아닌 로그의 NSID

**If** 범위가 NVM 서브시스템이나 컨트롤러인 로그를 NSID가 0h도 FFFFFFFFh도 아닌 명령으로 요청받으면, 컨트롤러는 명령을 `InvalidField` 상태로 중단하는 것이 권고된다

- **분류:** 기능 · 권고 · EARS 이상 상황
- **근거:** 호스트가 전체 정보를 네임스페이스 하나의 정보로 잘못 읽지 않게 한다
- **검증:** 시험: 로그 01h와 03h를 NSID 1로 요청하면 0h/02h로 끝나고 NSID 0h와 FFFFFFFFh로는 성공한다
- **출처:** S5.14.1-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `ReadsLog and LogIsGlobal and NsidNamesOne` | `cqe.status`로 `InvalidField` 보고 | 조건부 증명 |

### NVME-LOG-010 가득 찬 오류 로그의 항목 교체

**While** Error Information 로그가 최대 항목 수까지 찬 동안, **When** 리셋이 없는 단계에서 새 오류 항목이 생기면, 컨트롤러는 새 항목을 넣고 가장 오래된 항목을 버리는 것이 권고된다

- **분류:** 기능 · 권고 · EARS 복합
- **근거:** 최근 오류가 문제 분석에 더 쓸모 있다
- **검증:** 시험: ELPE에 1을 더한 수만큼 오류를 만든 뒤 하나를 더 만들면 첫 항목이 새 오류이고 처음 만든 오류가 로그에서 사라진다
- **출처:** S5.14.1.1-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Err.NewEntry and not AnyReset and pre(LOG.Error_Entries) == IDC.ELPE + 1` | `LOG.Error_Entries == IDC.ELPE + 1 and LOG.Error_Drops == 'Oldest'` | 증명됨 |

### NVME-LOG-011 빈 자리가 있는 오류 로그의 항목 추가

**While** Error Information 로그에 빈 항목이 있는 동안, **When** 리셋이 없는 단계에서 새 오류 항목이 생기면, 컨트롤러는 기존 항목을 버리지 않고 새 항목을 더하는 것이 권고된다

- **분류:** 기능 · 권고 · EARS 복합
- **근거:** 항목마다 고유한 오류를 나타내므로 자리가 있는데 버리면 오류 정보가 사라진다
- **검증:** 시험: 빈 로그에서 오류 두 개를 만들면 Error Count가 0h가 아닌 항목이 두 개이다
- **출처:** S5.14.1.1-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Err.NewEntry and not AnyReset and pre(LOG.Error_Entries) <= IDC.ELPE` | `LOG.Error_Entries == pre(LOG.Error_Entries) + 1 and LOG.Error_Drops == 'None'` | 증명됨 |

### NVME-LOG-012 오류 번호의 증가

**While** `LOG.Error_Count`가 FFFFFFFFh가 아닌 동안, **When** 새 오류 항목이 생기면, 컨트롤러는 `LOG.Error_Count`를 직전 값보다 1 큰 값으로 기록해야 한다

- **분류:** 데이터 · 필수 · EARS 복합
- **근거:** 이 값이 오류마다 고유한 번호이다
- **검증:** 시험: 오류를 세 번 만들면 새 항목의 Error Count가 그 전 항목의 값보다 매번 1 크다
- **출처:** X5.14.1.1-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Err.NewEntry and pre(LOG.Error_Count) != 0xFFFFFFFF` | `LOG.Error_Count == pre(LOG.Error_Count) + 1` | 증명됨 |

### NVME-LOG-013 오류 번호의 되돌아가기

**While** `LOG.Error_Count`가 FFFFFFFFh인 동안, **When** 새 오류 항목이 생기면, 컨트롤러는 `LOG.Error_Count`를 1h로 기록해야 한다

- **분류:** 데이터 · 필수 · EARS 복합
- **근거:** 0h는 유효하지 않은 항목을 뜻하므로 되돌아갈 때 건너뛰어야 한다
- **검증:** 시험: 내부 카운터를 FFFFFFFFh로 맞춘 뒤 만든 오류의 Error Count가 1h이다
- **출처:** S5.14.1.1-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Err.NewEntry and pre(LOG.Error_Count) == 0xFFFFFFFF` | `LOG.Error_Count == 1` | 증명됨 |

### NVME-LOG-042 오류 번호의 시작 값

**While** 지금까지 기록한 오류 항목이 없는 상태에서, **When** 첫 오류 항목이 생기면, 컨트롤러는 `LOG.Error_Count`를 1h로 기록해야 한다

- **분류:** 데이터 · 필수 · EARS 복합
- **근거:** 0h는 유효하지 않은 항목을 뜻해 첫 오류의 번호로 쓸 수 없다
- **검증:** 시험: 오류를 기록한 적이 없는 새 장치에서 만든 첫 오류의 Error Count가 1h이다
- **출처:** X5.14.1.1-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Err.NewEntry and pre(LOG.Error_Count) == 0` | `LOG.Error_Count == 1` | 증명됨 |

### NVME-LOG-043 오류 번호의 전원 차단 뒤 유지

**When** 새 오류 항목 없이 전원이 꺼졌다가 다시 들어오면, 컨트롤러는 `LOG.Error_Count`를 전원이 꺼지기 전의 값으로 유지해야 한다

- **분류:** 신뢰성 · 필수 · EARS 이벤트
- **근거:** 전원을 켤 때마다 처음부터 세면 서로 다른 오류가 같은 번호를 갖는다
- **검증:** 시험: Error Count가 5h인 오류를 만들고 전원을 껐다 켠 뒤 만든 오류의 Error Count가 6h이다
- **출처:** X5.14.1.1-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Power.Cycle and not Err.NewEntry` | `stable(LOG.Error_Count)` | 증명됨 |

### NVME-LOG-014 리셋 때의 오류 로그 비우기

**When** 전원 주기나 Controller Level Reset이 일어나면, 컨트롤러는 Error Information 로그의 모든 항목을 지우는 것이 권고된다

- **분류:** 기능 · 권고 · EARS 이벤트
- **근거:** 리셋 전의 오류를 리셋 뒤의 오류로 오해하지 않게 한다
- **검증:** 시험: 오류를 만든 뒤 전원 주기와 Controller Reset을 각각 일으키면 모든 항목의 Error Count가 0h이다
- **출처:** S5.14.1.1-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AnyReset` | `LOG.Error_Entries == 0` | 증명됨 |

### NVME-LOG-015 명령과 무관한 오류의 명령 식별 필드

**If** 특정 명령과 관련되지 않은 새 오류 항목이 생기면, 컨트롤러는 그 항목의 Submission Queue ID, Command ID, Parameter Error Location을 모두 FFFFh로 설정해야 한다

- **분류:** 데이터 · 필수 · EARS 이상 상황
- **근거:** 호스트가 관계없는 명령을 오류의 원인으로 지목하지 않게 한다
- **검증:** 시험: 잘못된 Doorbell 쓰기로 만든 오류 항목의 바이트 8~11과 14~15가 모두 FFh이다
- **출처:** S5.14.1.1-04, S5.14.1.1-05, S5.14.1.1-06

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Err.NewEntry and not Err.CmdSpecific` | `LOG.Error_SQID == 0xFFFF and LOG.Error_CID == 0xFFFF and LOG.Error_PEL == 0xFFFF` | 증명됨 |

### NVME-LOG-016 명령과 관련된 오류의 명령 식별 필드

**When** 특정 명령과 관련된 새 오류 항목이 생기면, 컨트롤러는 그 항목의 Submission Queue ID와 Command ID를 그 명령의 제출 큐 번호와 Command Identifier로 설정해야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 두 값의 조합이 호스트가 오류를 낸 명령을 찾는 유일한 열쇠이다
- **검증:** 시험: 큐 3에 보낸 CID 25h 명령을 실패시키면 첫 항목의 Submission Queue ID가 3이고 Command ID가 25h이다
- **출처:** X5.14.1.1-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Err.NewEntry and Err.CmdSpecific` | `LOG.Error_SQID == Err.CmdSQID and LOG.Error_CID == Err.CmdCID` | 증명됨 |

### NVME-LOG-017 전송 계층과 무관한 오류의 전송 종류

**If** 전송 계층과 관련되지 않은 새 오류 항목이 생기면, 컨트롤러는 `LOG.Error_TRTYPE`을 0h로 지워야 한다

- **분류:** 데이터 · 필수 · EARS 이상 상황
- **근거:** 0h가 전송 계층과 관련이 없음을 뜻하는 값이다
- **검증:** 시험: 잘못된 opcode로 만든 오류 항목의 바이트 29가 0h이다
- **출처:** S5.14.1.1-07

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Err.NewEntry and Err.Transport == 'None'` | `LOG.Error_TRTYPE == 0` | 증명됨 |

### NVME-LOG-018 전송 계층 오류의 전송 종류

**If** 전송 계층과 관련된 새 오류 항목이 생기면, 컨트롤러는 `LOG.Error_TRTYPE`을 그 전송 계층의 값(RDMA 1h, Fibre Channel 2h, TCP 3h, 호스트 내부 전송 FEh)이나 전송 종류를 나타내지 않음을 뜻하는 0h로 설정해야 한다

- **분류:** 데이터 · 필수 · EARS 이상 상황
- **근거:** 종류를 틀리게 적으면 호스트가 전송 계층별 추가 정보를 잘못 해석한다
- **검증:** 시험: TCP 전송에서 만든 헤더 오류의 항목에서 바이트 29가 3h나 0h이고 다른 값이 아니다
- **출처:** S5.14.1.1-08

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Err.NewEntry and Err.Transport == 'RDMA'` | `LOG.Error_TRTYPE in {0, 1}` | 증명됨 |
| C2 | `Err.NewEntry and Err.Transport == 'FC'` | `LOG.Error_TRTYPE in {0, 2}` | 증명됨 |
| C3 | `Err.NewEntry and Err.Transport == 'TCP'` | `LOG.Error_TRTYPE in {0, 3}` | 증명됨 |
| C4 | `Err.NewEntry and Err.Transport == 'Loopback'` | `LOG.Error_TRTYPE in {0, 0xFE}` | 증명됨 |

### NVME-LOG-019 컨트롤러 SMART 로그를 요청하는 NSID

**When** 컨트롤러 범위의 SMART 로그를 요청하면, 호스트는 `cmd.NSID`를 0h 대신 FFFFFFFFh로 설정하는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 이벤트
- **근거:** 1.4 이하 규격을 따르는 구현은 FFFFFFFFh로 컨트롤러 로그를 요청받는다
- **검증:** 시험: 드라이버가 보내는 로그 02h 요청에 NSID가 0h인 명령이 없고 네임스페이스별 로그를 지원하지 않는 장치에는 항상 FFFFFFFFh를 보낸다
- **출처:** S5.14.1.2-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `ReadsLog and cmd.LID == 'Smart'` | `cmd.NSID != 0` | 조건부 증명 |
| C2 | `ReadsLog and cmd.LID == 'Smart' and not IDC.LPA_SmartPerNs` | `cmd.NSID == 0xFFFFFFFF` | 조건부 증명 |

### NVME-LOG-020 네임스페이스별 SMART 로그 요청의 거부

**Where** SMART 로그를 네임스페이스별로 지원하지 않는 경우, **If** NSID가 0h도 FFFFFFFFh도 아닌 명령으로 SMART 로그를 요청받으면, 컨트롤러는 명령을 `InvalidField` 상태로 중단하는 것이 권고된다

- **분류:** 기능 · 권고 · EARS 복합
- **근거:** 호스트가 컨트롤러 전체의 값을 네임스페이스 하나의 값으로 읽지 않게 한다
- **검증:** 시험: LPA 비트 0이 0인 장치에서 로그 02h를 NSID 1로 요청하면 0h/02h로 끝난다
- **출처:** S5.14.1.2-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `ReadsLog and cmd.LID == 'Smart' and not IDC.LPA_SmartPerNs and NsidNamesOne` | `cqe.status`로 `InvalidField` 보고 | 조건부 증명 |

### NVME-LOG-022 254퍼센트를 넘는 수명 사용률

**If** `LOG.Smart_PercentUsed`를 갱신할 때 추정한 수명 사용률이 254퍼센트보다 크면, 컨트롤러는 `LOG.Smart_PercentUsed`를 255로 표시해야 한다

- **분류:** 데이터 · 필수 · EARS 이상 상황
- **근거:** 1바이트 필드가 넘쳐 작은 값으로 보이지 않게 한다
- **검증:** 시험: 추정값이 254이면 254로 보이고 255와 300이면 모두 255로 보인다
- **출처:** S5.14.1.2-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `T.PohTick and Life.UsedPct > 254` | `LOG.Smart_PercentUsed == 255` | 증명됨 |

### NVME-LOG-023 수명 사용률의 갱신 주기

**When** 절전 상태가 아닌 전원 인가 시간이 1시간 늘면, 컨트롤러는 `LOG.Smart_PercentUsed`를 그 시점에 추정한 수명 사용률과 255 중 작은 값으로 한 번 갱신해야 한다

- **분류:** 성능 · 필수 · EARS 이벤트
- **근거:** 호스트가 한 시간 단위로 수명 소모를 추적할 수 있다
- **검증:** 시험: 1시간 간격으로 읽은 값이 그 시점의 내부 추정값과 같거나 추정값이 254를 넘으면 255이고 두 경계 사이에는 값이 바뀌지 않는다
- **출처:** S5.14.1.2-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `T.PohTick` | `LOG.Smart_PercentUsed == min(Life.UsedPct, 255)` | 증명됨 |
| C2 | `not T.PohTick` | `stable(LOG.Smart_PercentUsed)` | 증명됨 |

### NVME-LOG-024 Endurance Group 경고의 요약

**When** 어떤 Critical Warning 비트가 1인 Endurance Group이 하나 이상이면, 컨트롤러는 SMART 로그의 Endurance Group Critical Warning Summary에서 같은 비트를 1로 설정해야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 호스트가 그룹마다 로그를 읽지 않고도 경고가 있음을 알 수 있다
- **검증:** 시험: 그룹 하나에서만 여분 용량 부족, 신뢰성 저하, 읽기 전용을 각각 만들면 로그 02h 바이트 6의 비트 0, 2, 3이 차례로 1이 된다
- **출처:** S5.14.1.2-06

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `LOG.EG_NumSpareLow >= 1` | `LOG.Smart_EGCW_SpareLow` | 증명됨 |
| C2 | `LOG.EG_NumDegraded >= 1` | `LOG.Smart_EGCW_Degraded` | 증명됨 |
| C3 | `LOG.EG_NumReadOnly >= 1` | `LOG.Smart_EGCW_ReadOnly` | 증명됨 |

### NVME-LOG-025 읽은 데이터 양의 집계

**When** Compare, Read, Verify 명령을 처리하면, 컨트롤러는 명령이 성공했는지와 관계없이 읽었거나 무결성을 검사한 논리 블록의 양을 512바이트 단위로 환산해 Data Units Read 집계에 더해야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 논리 블록 크기가 다른 장치끼리도 읽기 양을 같은 단위로 비교할 수 있다
- **검증:** 시험: 4096바이트 블록을 8개 읽은 Read 명령 하나가 집계를 64만큼 늘리고 Compare와 Verify도 같은 양을 늘린다. 8개를 모두 읽고 비교 결과가 달라 실패한 Compare도 64만큼 늘린다
- **출처:** S5.14.1.2-07, S5.14.1.2-08, S6.14-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op in {'Compare','Read','Verify'} and Done` | `LOG.Smart_ReadAdded == (cmd.NLB + 1) * pow2(IDNS.LBADS - 9)` | 증명됨 |
| C2 | `cmd.op in {'Compare','Read'} and not Done` | `LOG.Smart_ReadAdded == IO.NlbRead * pow2(IDNS.LBADS - 9)` | 증명됨 |
| C3 | `cmd.op == 'Verify' and not Done` | `LOG.Smart_ReadAdded == Vfy.CheckedBlocks * pow2(IDNS.LBADS - 9)` | 증명됨 |

### NVME-LOG-026 쓴 데이터 양의 집계

**When** Write 명령을 처리하면, 컨트롤러는 명령이 성공했는지와 관계없이 쓴 논리 블록의 양을 512바이트 단위로 환산해 Data Units Written 집계에 더해야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 논리 블록 크기가 다른 장치끼리도 쓰기 양을 같은 단위로 비교할 수 있다
- **검증:** 시험: 4096바이트 블록을 8개 쓴 Write 명령 하나가 집계를 64만큼 늘리고 3개를 쓴 뒤 오류로 끝난 Write는 24만큼 늘린다
- **출처:** S5.14.1.2-09, S5.14.1.2-10

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'Write' and Done` | `LOG.Smart_WriteAdded == (cmd.NLB + 1) * pow2(IDNS.LBADS - 9)` | 증명됨 |
| C2 | `cmd.op == 'Write' and not Done` | `LOG.Smart_WriteAdded == IO.NlbWritten * pow2(IDNS.LBADS - 9)` | 증명됨 |

### NVME-LOG-027 데이터를 보내지 않는 쓰기 명령의 집계 제외

**When** Write Uncorrectable 또는 Write Zeroes 명령을 처리하면, 컨트롤러는 Data Units Written 집계를 늘리지 않아야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 두 명령은 호스트에서 데이터를 전송하지 않는다
- **검증:** 시험: 두 명령으로 1GiB 범위를 처리한 뒤에도 Data Units Written이 그대로이다
- **출처:** S5.14.1.2-11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op in {'WriteUncorrectable','WriteZeroes'}` | `LOG.Smart_WriteAdded == 0` | 증명됨 |

### NVME-LOG-028 열 관리 전환 횟수와 시간의 누적

**Where** Thermal Management Temperature 전환 횟수와 누적 시간 필드를 구현한 경우, **When** 더한 값이 FFFFFFFFh를 넘지 않으면, 컨트롤러는 호스트 제어 열 관리 기능이 TMT1 때문에 성능 영향을 줄이며 한 동작과 TMT2 때문에 성능 영향과 관계없이 한 동작을 나누어 그 동작으로 전환한 횟수와 동작을 한 초만 해당 필드에 더해야 한다

- **분류:** 데이터 · 필수 · EARS 복합
- **근거:** 호스트가 설정한 두 온도 때문에 성능이 떨어진 빈도와 시간을 자체 보호 동작과 섞이지 않은 값으로 알 수 있다
- **검증:** 시험: TMT1을 넘는 전환을 3번 일으켜 총 10초를 보내면 바이트 219:216이 3만큼 늘고 바이트 227:224가 10만큼 는다. 두 온도를 0으로 끈 채 자체 보호 동작을 일으키면 네 필드가 모두 그대로이다
- **출처:** X5.14.1.2-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.TmtCounters and Therm.Tmt1Starts and pre(LOG.Smart_Tmt1Count) < 0xFFFFFFFF` | `LOG.Smart_Tmt1Count == pre(LOG.Smart_Tmt1Count) + 1` | 증명됨 |
| C2 | `Impl.TmtCounters and Therm.Tmt2Starts and pre(LOG.Smart_Tmt2Count) < 0xFFFFFFFF` | `LOG.Smart_Tmt2Count == pre(LOG.Smart_Tmt2Count) + 1` | 증명됨 |
| C3 | `Impl.TmtCounters and not Therm.Tmt1Starts` | `stable(LOG.Smart_Tmt1Count)` | 증명됨 |
| C4 | `Impl.TmtCounters and not Therm.Tmt2Starts` | `stable(LOG.Smart_Tmt2Count)` | 증명됨 |
| C5 | `Impl.TmtCounters and pre(LOG.Smart_Tmt1Time) + Therm.Tmt1Secs <= 0xFFFFFFFF` | `LOG.Smart_Tmt1Time == pre(LOG.Smart_Tmt1Time) + Therm.Tmt1Secs` | 증명됨 |
| C6 | `Impl.TmtCounters and pre(LOG.Smart_Tmt2Time) + Therm.Tmt2Secs <= 0xFFFFFFFF` | `LOG.Smart_Tmt2Time == pre(LOG.Smart_Tmt2Time) + Therm.Tmt2Secs` | 증명됨 |

### NVME-LOG-029 열 관리 전환 횟수의 상한 유지

**While** Thermal Management Temperature 1 또는 2의 전환 횟수가 FFFFFFFFh인 동안, 컨트롤러는 그 전환 횟수를 0h로 되돌리지 않고 FFFFFFFFh로 유지해야 한다

- **분류:** 데이터 · 필수 · EARS 상태
- **근거:** 되돌아가면 전환이 거의 없었던 장치로 보인다
- **검증:** 시험: 내부 카운터를 FFFFFFFFh로 맞춘 뒤 전환을 한 번 더 일으켜도 바이트 219:216과 223:220이 FFFFFFFFh이다
- **출처:** S5.14.1.2-12, S5.14.1.2-13

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(LOG.Smart_Tmt1Count) == 0xFFFFFFFF` | `LOG.Smart_Tmt1Count == 0xFFFFFFFF` | 증명됨 |
| C2 | `pre(LOG.Smart_Tmt2Count) == 0xFFFFFFFF` | `LOG.Smart_Tmt2Count == 0xFFFFFFFF` | 증명됨 |

### NVME-LOG-030 열 관리 누적 시간의 상한 유지

**Where** Thermal Management Temperature 전환 횟수와 누적 시간 필드를 구현한 경우, **When** Thermal Management Temperature 1 또는 2의 누적 시간이 FFFFFFFFh초에 이르거나 넘게 되면, 컨트롤러는 그 누적 시간을 0h로 되돌리지 않고 FFFFFFFFh로 유지해야 한다

- **분류:** 데이터 · 필수 · EARS 복합
- **근거:** 되돌아가면 열 관리 동작이 거의 없었던 장치로 보인다
- **검증:** 시험: 내부 값을 FFFFFFF0h로 맞춘 뒤 열 관리 동작을 20초와 다시 20초 일으키면 바이트 227:224와 231:228이 계속 FFFFFFFFh이다
- **출처:** S5.14.1.2-14, S5.14.1.2-15

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.TmtCounters and pre(LOG.Smart_Tmt1Time) + Therm.Tmt1Secs >= 0xFFFFFFFF` | `LOG.Smart_Tmt1Time == 0xFFFFFFFF` | 증명됨 |
| C2 | `Impl.TmtCounters and pre(LOG.Smart_Tmt2Time) + Therm.Tmt2Secs >= 0xFFFFFFFF` | `LOG.Smart_Tmt2Time == 0xFFFFFFFF` | 증명됨 |

### NVME-LOG-031 비어 있거나 없는 펌웨어 슬롯의 리비전

**If** 슬롯 1~7 중 어떤 슬롯을 지원하지 않거나 그 슬롯에 유효한 펌웨어 리비전이 없으면, 컨트롤러는 그 슬롯의 `LOG.FwSlot_FRS`를 0h로 지워야 한다

- **분류:** 데이터 · 필수 · EARS 이상 상황
- **근거:** 호스트가 쓸 수 없는 슬롯을 활성화 대상으로 고르지 않게 한다
- **검증:** 시험: 슬롯이 3개인 장치에서 슬롯 4~7의 필드가 모두 0h이고 지원하지만 비어 있는 슬롯의 필드도 0h이다
- **출처:** S5.14.1.3-01, S5.14.1.3-02, S5.14.1.3-03, S5.14.1.3-04, S5.14.1.3-05, S5.14.1.3-06, S5.14.1.3-07

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `LOG.FwSlot_Idx > IDC.FRMW_Slots or not FW.SlotValid` | `LOG.FwSlot_FRS == 0` | 증명됨 |

### NVME-LOG-032 넘친 네임스페이스 변경 목록

**If** 로그를 마지막으로 읽은 뒤 정보가 바뀌었거나 추가되었거나 삭제된 연결된 네임스페이스가 1,024개보다 많으면, 컨트롤러는 첫 번째 항목을 FFFFFFFFh로, 나머지 항목을 모두 0h로 설정해야 한다

- **분류:** 데이터 · 필수 · EARS 이상 상황
- **근거:** 일부만 담긴 목록을 전체 목록으로 오해하지 않고 모든 네임스페이스를 다시 조사하게 한다
- **검증:** 시험: 1,024개가 바뀌면 목록이 그대로 나오고 1,025개가 바뀌면 첫 항목이 FFFFFFFFh이고 바이트 4~4095가 모두 0h이다
- **출처:** S5.14.1.4-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `NsChg.Count > 1024` | `LOG.ChangedNs_Entry == (0xFFFFFFFF if LOG.ChangedNs_Idx == 1 else 0)` | 증명됨 |

### NVME-LOG-033 네임스페이스 변경 목록의 내용

**When** 로그를 마지막으로 읽은 뒤 정보가 바뀌었거나 추가되었거나 삭제된 연결된 네임스페이스가 1,024개 이하이면, 컨트롤러는 그 네임스페이스들의 NSID만 첫 번째 항목부터 빈 항목 없이 하나씩 담고 남는 항목을 0h로 두어야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 호스트가 다시 조사할 네임스페이스를 빠뜨리지 않는다
- **검증:** 시험: 바뀐 것이 없으면 모든 항목이 0h이다. NSID 2의 정보를 바꾸고 5를 추가하고 7을 삭제하면 1~3번째 항목이 2, 5, 7을 하나씩 담고 4번째부터 모두 0h이다
- **출처:** X5.14.1.4-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `NsChg.Count <= 1024` | `LOG.ChangedNs_HasNs == NsChg.Listable` | 증명됨 |
| C2 | `NsChg.Count <= 1024` | `LOG.ChangedNs_Entry != 0xFFFFFFFF and (LOG.ChangedNs_Entry != 0) == (LOG.ChangedNs_Idx <= NsChg.Count)` | 증명됨 |

### NVME-LOG-034 명령 제출과 실행 제한의 준수

**While** CSE가 001b나 010b인 명령을 보내려 하거나 그런 명령이 완료되지 않은 동안, 호스트는 제한이 가리키는 네임스페이스에 두 명령이 함께 처리 중이 되도록 명령을 제출하지 않는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 상태
- **근거:** 네임스페이스의 능력이나 목록을 바꾸는 명령이 다른 명령과 겹치면 결과를 예측할 수 없다
- **검증:** 시험: CSE가 001b인 명령은 같은 네임스페이스의 명령이 모두 끝난 뒤에만 나가고 완료될 때까지 그 네임스페이스에 다른 명령이 나가지 않는다. 010b이면 모든 네임스페이스에 대해 같다
- **출처:** S5.14.1.5-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Host.NextCSE == 'SameNs' and Host.OutSameNs > 0` | `not RegSubmits and not Sh.Submits` | 증명됨 |
| C2 | `Host.NextCSE == 'AnyNs' and Host.OutAnyNs > 0` | `not RegSubmits and not Sh.Submits` | 증명됨 |
| C3 | `Host.ExclSameNs` | `not RegSubmits and not Sh.Submits` | 증명됨 |
| C4 | `Host.ExclAnyNs and Host.NextTargetsNs` | `not RegSubmits and not Sh.Submits` | 증명됨 |

### NVME-LOG-035 여러 호스트 사이의 제한 조율

**Where** 네임스페이스가 여러 컨트롤러에 연결된 경우, 호스트는 그 컨트롤러들을 쓰는 다른 호스트와 명령 제출을 조율해 CSE 제한을 함께 지키는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 선택 기능
- **근거:** 한 호스트만 제한을 지켜서는 다른 컨트롤러로 들어온 명령과 겹치는 것을 막을 수 없다
- **검증:** 검사: 공유 네임스페이스에 CSE가 000b가 아닌 명령을 보내기 전에 다른 호스트의 명령 제출을 멈추는 절차가 관리 소프트웨어 설계에 있다
- **출처:** S5.14.1.5-01

**계약 없음 (증명 대상 아님):** 서로 다른 호스트의 합의 절차이며 규격이 조율 방법을 범위 밖이라고 밝혔다. 한 호스트가 지키는 제한은 NVME-LOG-034가 계약으로 다룬다

### NVME-LOG-036 지원하지 않는 명령의 영향 정보

**If** 어떤 opcode의 명령을 지원하지 않으면, 컨트롤러는 그 opcode의 Commands Supported and Effects 구조에 있는 모든 필드를 0h로 지워야 한다

- **분류:** 데이터 · 필수 · EARS 이상 상황
- **근거:** 호스트가 지원하지 않는 명령의 영향 정보를 근거로 동작하지 않게 한다
- **검증:** 시험: 지원하지 않는 opcode의 4바이트가 모두 0h이고 지원하는 opcode의 비트 0은 1이다
- **출처:** S5.14.1.5-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not Op.Supported` | `not LOG.CmdEffects_CSUPP and not LOG.CmdEffects_LBCC and not LOG.CmdEffects_NCC and not LOG.CmdEffects_NIC and not LOG.CmdEffects_CCC and LOG.CmdEffects_CSE == 'None' and not LOG.CmdEffects_UUID` | 증명됨 |

### NVME-LOG-037 지원하는 명령의 표시

**When** 어떤 opcode의 명령을 지원하면, 컨트롤러는 그 opcode의 `LOG.CmdEffects_CSUPP`를 1로 설정해야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 호스트가 이 비트로 선택 명령의 지원 여부를 판단한다
- **검증:** 시험: Identify(06h)와 Get Log Page(02h)의 비트 0이 1이고 실제로 성공하는 모든 opcode의 비트 0이 1이다
- **출처:** S5.14.1.5-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Op.Supported` | `LOG.CmdEffects_CSUPP` | 증명됨 |

### NVME-LOG-038 쓰이지 않은 자체 시험 결과 구조

**While** 결과 구조가 어떤 시험의 결과도 담고 있지 않은 동안, 컨트롤러는 그 구조의 Device Self-test Status 필드 전체를 Fh로, 곧 `LOG.SelfTest_Result`를 Fh로 `LOG.SelfTest_Code`를 0h로 설정하고, 시험의 결과를 담은 구조에는 Fh를 쓰지 않아야 한다

- **분류:** 데이터 · 필수 · EARS 상태
- **근거:** 0h는 오류 없이 끝난 시험을 뜻하므로 빈 구조를 구별할 값이 필요하다
- **검증:** 시험: 시험을 3번 마친 장치에서 1~3번째 구조의 상태는 Fh가 아니고 4~20번째 구조의 상태 바이트가 모두 0Fh이다
- **출처:** S5.14.1.6-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `LOG.SelfTest_Idx > LOG.SelfTest_Results` | `LOG.SelfTest_Result == 0xF and LOG.SelfTest_Code == 0` | 증명됨 |
| C2 | `LOG.SelfTest_Idx <= LOG.SelfTest_Results` | `LOG.SelfTest_Result != 0xF` | 증명됨 |

### NVME-LOG-041 쓰이지 않은 자체 시험 결과 구조의 무시

**While** 결과 구조의 `LOG.SelfTest_Result`가 Fh인 상태에서, 호스트는 그 구조의 다른 모든 필드를 사용하지 않아야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 시험 결과가 없는 구조의 값은 의미가 정해져 있지 않다
- **검증:** 시험: 상태가 Fh이고 나머지 바이트가 임의의 값인 구조를 해석한 도구의 출력에 그 구조의 시간이나 오류 위치가 나오지 않는다
- **출처:** S5.14.1.6-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(LOG.SelfTest_Result) == 0xF` | `not Host.UsesResultRest` | 증명됨 |

### NVME-LOG-039 자체 시험 종료 표시 전의 결과 기록

**While** 진행 중인 자체 시험의 결과 구조가 아직 만들어지지 않은 상태에서, 컨트롤러는 `St.State`를 `Short`나 `Extended`에서 `Idle`로 바꾸지 않아야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 시험이 끝났다고 본 호스트가 결과를 찾지 못하는 순간이 없어진다
- **검증:** 시험: 짧은 시험과 긴 시험을 완료시키거나 중단시키며 로그를 계속 읽을 때 바이트 0의 비트 3:0이 0h로 바뀐 순간의 로그에 새 결과 구조가 이미 있다
- **출처:** S5.14.1.6-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(St.State) in {'Short','Extended'} and not LOG.SelfTest_ResultMade` | `St.State != 'Idle'` | 증명됨 |

### NVME-LOG-040 의미 없는 Segment Number의 무시

**While** 결과 구조의 `LOG.SelfTest_Result`가 7h가 아닌 동안, 호스트는 그 구조의 Segment Number 필드를 사용하지 않는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 상태
- **근거:** 실패한 구간의 번호는 상태가 7h일 때만 기록된다
- **검증:** 시험: 상태가 0h와 6h인 결과를 해석한 도구의 출력에 구간 번호가 나오지 않고 7h일 때만 나온다
- **출처:** S5.14.1.6-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(LOG.SelfTest_Result) != 7` | `not Host.UsesSegNum` | 증명됨 |

### NVME-LOG-044 끝난 자체 시험의 결과 추가

**When** 이 컨트롤러가 시작한 자체 시험이 완료되거나 중단되어 `St.State`가 `Idle`로 바뀌거나, DSTO 비트 0이 1이고 같은 NVM 서브시스템의 다른 컨트롤러가 시작한 시험이 완료되거나 중단되면, 컨트롤러는 그 시험의 결과를 로그의 가장 최근 결과로 추가하여 지금까지 결과를 남긴 시험의 수를 하나 늘리고, 그렇게 끝난 시험이 없는 단계에는 그 수를 바꾸지 않아야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 중단된 시험의 결과가 빠지면 호스트가 이전 시험의 결과를 이번 시험의 결과로 읽는다
- **검증:** 시험: 짧은 시험을 각각 완료와 STC Fh와 Controller Reset과 Sanitize로 끝낼 때마다 로그 06h의 가장 최근 결과가 새 구조로 바뀌고 이전 결과가 한 칸씩 밀린다
- **출처:** X5.14.1.6-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `StActive and St.State == 'Idle'` | `LOG.SelfTest_Results == min(pre(LOG.SelfTest_Results) + 1, 0xFFFFFFFF) and St.LogChanged` | 증명됨 |
| C2 | `StSharedEnds` | `LOG.SelfTest_Results == min(pre(LOG.SelfTest_Results) + 1, 0xFFFFFFFF) and St.LogChanged` | 증명됨 |
| C3 | `(not StActive or St.State != 'Idle') and not StSharedEnds` | `stable(LOG.SelfTest_Results)` | 증명됨 |

### NVME-LOG-045 끝난 원인에 맞는 자체 시험 결과 값

**When** 이 컨트롤러가 시작한 자체 시험이 완료되거나 중단되면, 컨트롤러는 그 결과 구조의 `LOG.SelfTest_Result`를 실제로 일어난 원인에 대한 Figure 204의 값으로 설정하고, 8h(알 수 없는 이유로 중단됨)는 다른 값의 원인이 하나도 없을 때만 사용해야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 호스트는 이 값으로 장치의 고장과 외부 원인에 의한 중단을 구별한다
- **검증:** 시험: 짧은 시험을 오류 없이 마치면 0h, STC Fh로 중단하면 1h, Controller Reset으로 중단하면 2h, 시험하던 네임스페이스를 삭제해 중단하면 3h, Format NVM으로 중단하면 4h, Sanitize로 중단하면 9h가 가장 최근 결과의 비트 3:0에 보인다
- **출처:** X5.14.1.6-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `StEnds` | `LOG.SelfTest_Result <= 9` | 증명됨 |
| C2 | `StEnds and LOG.SelfTest_Result == 0` | `St.Finishes and St.Outcome == 'Passed'` | 증명됨 |
| C3 | `StEnds and LOG.SelfTest_Result == 1` | `StAbortCommand or St.PeerAborts` | 증명됨 |
| C4 | `StEnds and LOG.SelfTest_Result == 2` | `AnyReset` | 증명됨 |
| C5 | `StEnds and LOG.SelfTest_Result == 3` | `St.NsRemoved` | 증명됨 |
| C6 | `StEnds and LOG.SelfTest_Result == 4` | `StFormatHits` | 증명됨 |
| C7 | `StEnds and LOG.SelfTest_Result == 5` | `St.Finishes and St.Outcome == 'Fatal'` | 증명됨 |
| C8 | `StEnds and LOG.SelfTest_Result == 6` | `St.Finishes and St.Outcome == 'SegUnknown'` | 증명됨 |
| C9 | `StEnds and LOG.SelfTest_Result == 7` | `St.Finishes and St.Outcome == 'SegKnown'` | 증명됨 |
| C10 | `StEnds and LOG.SelfTest_Result == 9` | `SanBegins` | 증명됨 |
| C11 | `StEnds and LOG.SelfTest_Result == 8` | `not (St.Finishes or StAbortCommand or St.PeerAborts or AnyReset or St.NsRemoved or StFormatHits or SanBegins)` | 증명됨 |

### NVME-LOG-046 결과 구조의 시험 종류와 실패한 segment

**When** 이 컨트롤러가 시작한 자체 시험이 완료되거나 중단되면, 컨트롤러는 그 결과 구조의 `LOG.SelfTest_Code`를 짧은 시험이면 1h로, 긴 시험이면 2h로, 공급사 고유 시험이면 Eh로 설정하고, `LOG.SelfTest_Result`가 7h이면 `LOG.SelfTest_Segment`를 처음 실패한 segment의 번호로 설정해야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 호스트가 어떤 시험의 어느 부분이 실패했는지 알 수 있다
- **검증:** 시험: 짧은 시험과 긴 시험을 차례로 마치면 결과의 비트 7:4가 각각 1h와 2h이다. 3번 segment가 실패하도록 만든 시험의 결과는 비트 3:0이 7h이고 Segment Number가 3이다
- **출처:** X5.14.1.6-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `StEnds` | `LOG.SelfTest_Code == (1 if pre(St.State) == 'Short' else (2 if pre(St.State) == 'Extended' else 14))` | 증명됨 |
| C2 | `StEnds and LOG.SelfTest_Result == 7` | `LOG.SelfTest_Segment == St.FirstFailed` | 증명됨 |

### NVME-LOG-047 자체 시험 결과의 전원 인가 시간

**When** 이 컨트롤러가 시작한 자체 시험이 완료되거나 중단되면, 컨트롤러는 그 결과 구조의 `LOG.SelfTest_POH`를 그때까지 전원이 들어와 있던 시간의 시간(hour) 수로 설정하되 저전력 상태로 전원이 들어와 있던 시간은 빼야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 호스트가 시험을 한 때를 사용 시간과 견줄 수 있다
- **검증:** 시험: 시험이 끝난 직후 결과 구조의 바이트 11:4가 SMART 로그의 Power On Hours와 1 이내로 같다
- **출처:** X5.14.1.6-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `StEnds` | `LOG.SelfTest_POH == Life.PohNow` | 증명됨 |

### NVME-LOG-048 자체 시험 진단 정보의 유효 비트

**When** 이 컨트롤러가 시작한 자체 시험이 완료되거나 중단되면, 컨트롤러는 그 결과 구조의 유효 비트를 해당 필드가 사실과 맞을 때만, 곧 `LOG.SelfTest_FlbaValid`는 Failing LBA가 시험을 실패하게 한 논리 블록 가운데 하나를 가리킬 때만, `LOG.SelfTest_NsidValid`는 Namespace Identifier가 그 블록이 있는 네임스페이스일 때만, `LOG.SelfTest_SctValid`와 `LOG.SelfTest_ScValid`는 Status Code Type과 Status Code가 시험 중에 생긴 오류나 상태를 완료 큐 항목의 형식으로 나타낼 때만 1로 설정해야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 유효하지 않은 값을 유효하다고 표시하면 호스트가 멀쩡한 블록을 고장 난 것으로 다룬다
- **검증:** 시험: 읽을 수 없는 블록 하나를 심어 둔 장치에서 실패한 시험의 결과에 FLBA Valid가 1이면 Failing LBA가 그 블록의 주소이고 NSID Valid가 1이면 그 네임스페이스이다. 오류 없이 끝난 시험에서는 두 비트가 0이다
- **출처:** X5.14.1.6-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `StEnds and LOG.SelfTest_FlbaValid` | `LOG.SelfTest_FlbaTrue` | 증명됨 |
| C2 | `StEnds and LOG.SelfTest_NsidValid` | `LOG.SelfTest_NsidTrue` | 증명됨 |
| C3 | `StEnds and LOG.SelfTest_SctValid` | `LOG.SelfTest_SctTrue` | 증명됨 |
| C4 | `StEnds and LOG.SelfTest_ScValid` | `LOG.SelfTest_ScTrue` | 증명됨 |

### NVME-LOG-049 함께 쓰는 슬롯의 리비전 보고

**When** 살펴보는 슬롯이 지원하는 슬롯(번호가 `IDC.FRMW_Slots` 이하)이고 유효한 펌웨어 리비전이 있으면, 컨트롤러는 이미지를 어느 컨트롤러가 커밋했는지와 관계없이 `LOG.FwSlot_FRS`로 그 슬롯에 지금 들어 있는 이미지의 리비전인 `FW.SlotRev`를 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 호스트는 이 로그를 보고 활성화할 슬롯을 고른다
- **검증:** 시험: 컨트롤러가 둘인 NVM 서브시스템에서 한쪽에 CA 000b로 슬롯 2에 커밋한 뒤 두 컨트롤러에서 읽은 로그 03h의 FRS2가 모두 새 이미지의 리비전이다
- **출처:** X5.11-B, X5.14.1.3-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `LOG.FwSlot_Idx <= IDC.FRMW_Slots and FW.SlotValid` | `LOG.FwSlot_FRS == FW.SlotRev` | 증명됨 |

<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# NVME-LGA Telemetry, Endurance Group, 예측 지연, ANA 로그 페이지

로그 07h~0Ch(두 Telemetry 로그, Endurance Group Information, Predictable Latency, Asymmetric Namespace Access)의 내용과 읽는 방법을 정합니다 (5.14.1.7~5.14.1.12).

상태: active · 요구사항 39개 · 계약이 있는 요구사항 37개

## 요구사항

### NVME-LGA-001 호스트가 요청한 내부 상태 캡처

**When** Create Telemetry Host-Initiated Data 비트가 1인 Telemetry Host-Initiated 로그 요청을 성공으로 완료하면, 컨트롤러는 그 명령을 처리하는 시점의 컨트롤러 내부 상태를 Telemetry Host-Initiated Data에 캡처해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 호스트가 문제를 발견한 순간의 상태를 분석에 쓸 수 있다
- **검증:** 시험: 비트를 1로 두고 두 번 요청하는 사이에 내부 상태를 바꾸면 두 번째로 읽은 데이터가 바뀐 상태를 나타낸다
- **출처:** S5.14.1.7-01, S5.14.1.7-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CapturesTelemetry and Done` | `LOG.TelHost_Data == Ctrl.StateId` | 증명됨 |

### NVME-LGA-002 캡처를 요청하지 않은 읽기

**When** Create Telemetry Host-Initiated Data 비트가 0인 Telemetry Host-Initiated 로그 요청을 처리하면, 컨트롤러는 `LOG.TelHost_Data`를 바꾸지 않아야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 호스트가 여러 명령으로 나누어 읽는 동안 데이터가 섞이지 않는다
- **검증:** 시험: 캡처한 뒤 비트를 0으로 두고 전체를 두 번 읽은 데이터가 바이트 단위로 같다
- **출처:** S5.14.1.7-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `ReadsLog and cmd.LID == 'TelemetryHost' and not cmd.CreateTelemetry` | `stable(LOG.TelHost_Data)` | 증명됨 |

### NVME-LGA-003 호스트 요청 캡처의 유지

**While** 새 캡처 요청, Firmware Commit 명령, 전원 인가 리셋이 모두 없는 동안, 컨트롤러는 `LOG.TelHost_Data`를 그대로 유지해야 한다

- **분류:** 신뢰성 · 필수 · EARS 상태
- **근거:** 호스트가 데이터를 다 저장하기 전에 사라지면 드문 문제의 증거를 잃는다
- **검증:** 시험: 캡처한 뒤 I/O 부하와 Controller Reset과 Function Level Reset을 거쳐 읽은 데이터가 캡처 직후와 같다
- **출처:** S5.14.1.7-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not CapturesTelemetry and cmd.op != 'FwCommit' and not Power.Cycle` | `stable(LOG.TelHost_Data)` | 증명됨 |

### NVME-LGA-004 Telemetry 로그 오프셋의 정렬

**If** 두 Telemetry 로그 중 하나를 512바이트의 배수가 아닌 `cmd.LPO`로 요청받으면, 컨트롤러는 명령을 `InvalidField` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** Telemetry 데이터는 512바이트 블록 단위로 정의된다
- **검증:** 시험: 로그 07h와 08h에서 오프셋 0과 512는 성공하고 4와 508과 516은 0h/02h로 끝난다
- **출처:** S5.14.1.7-02, S5.14.1.8-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `ReadsTelemetry and cmd.LPO % 512 != 0` | `cqe.status`로 `InvalidField` 보고 | 조건부 증명 |

### NVME-LGA-005 Telemetry 로그 전송 길이의 단위

**If** 두 Telemetry 로그 중 하나를 512바이트의 배수가 아닌 길이로 요청받으면, 컨트롤러는 명령을 `InvalidField` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** Telemetry 데이터는 512바이트 블록 단위로 정의된다
- **검증:** 시험: 로그 07h와 08h에서 NUMD가 127과 255이면 성공하고 126과 128이면 0h/02h로 끝난다
- **출처:** S5.14.1.7-07, S5.14.1.8-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `ReadsTelemetry and (cmd.NUMD + 1) % 128 != 0` | `cqe.status`로 `InvalidField` 보고 | 조건부 증명 |

### NVME-LGA-006 요청한 Telemetry 블록의 전송

**When** 두 Telemetry 로그 중 하나의 요청을 성공으로 완료하면, 컨트롤러는 마지막 블록을 넘는 부분까지 포함해 요청받은 모든 블록의 데이터를 돌려주어야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 호스트가 버퍼의 어느 부분이 채워졌는지 따로 확인하지 않아도 된다
- **검증:** 시험: 마지막 블록보다 4블록 많은 길이를 요청한 명령이 성공하고 요청한 길이만큼 전송된다. 마지막 블록 뒤의 내용은 검사하지 않는다
- **출처:** S5.14.1.7-06, S5.14.1.8-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `ReadsTelemetry and Done` | `LOG.XferDwords == cmd.NUMD + 1` | 증명됨 |

### NVME-LGA-007 Telemetry Host-Initiated 로그의 식별자

컨트롤러는 `LOG.TelHost_LID`를 07h로 설정해야 한다

- **분류:** 데이터 · 필수 · EARS 상시
- **근거:** 저장된 로그 파일만 보고도 어떤 로그인지 구별할 수 있다
- **검증:** 시험: 로그 07h의 바이트 0이 07h이다
- **출처:** S5.14.1.7-08

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `LOG.TelHost_LID == 7` | 증명됨 |

### NVME-LGA-008 Telemetry Controller-Initiated 로그의 식별자

컨트롤러는 `LOG.TelCtrl_LID`를 08h로 설정해야 한다

- **분류:** 데이터 · 필수 · EARS 상시
- **근거:** 저장된 로그 파일만 보고도 어떤 로그인지 구별할 수 있다
- **검증:** 시험: 로그 08h의 바이트 0이 08h이다
- **출처:** S5.14.1.8-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `LOG.TelCtrl_LID == 8` | 증명됨 |

### NVME-LGA-009 Telemetry 로그의 공급사 식별자

**When** 두 Telemetry 로그에서 IEEE OUI Identifier 필드를 0h가 아닌 값으로 채우면, 컨트롤러는 IEEE Registration Authority에 등록된 OUI를 넣어야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 데이터를 해석할 수 있는 공급사를 이 값으로 찾는다
- **검증:** 검사: 로그 07h와 08h의 바이트 7:5가 0h이거나 IEEE 공개 등록 목록에서 해당 공급사 이름으로 조회된다
- **출처:** S5.14.1.7-09, S5.14.1.8-06

**계약 없음 (증명 대상 아님):** 값이 외부 등록 목록에 있는지는 장치의 상태가 아니라 등록 기관의 기록으로 확인해야 한다

### NVME-LGA-010 비어 있는 Telemetry Data Area 1

**If** 두 Telemetry 로그 중 어느 하나의 Data Area 1에 데이터가 없으면, 컨트롤러는 그 로그의 Data Area 1 Last Block 필드를 0h로 지워야 한다

- **분류:** 데이터 · 필수 · EARS 이상 상황
- **근거:** 영역이 블록 1에서 시작하므로 0h만이 데이터가 없음을 나타낸다
- **검증:** 시험: Data Area 2에만 데이터가 있는 캡처에서 바이트 9:8이 0h이다
- **출처:** S5.14.1.7-10, S5.14.1.8-07

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Tel.HostArea1Blocks == 0` | `LOG.TelHost_Area1Last == 0` | 증명됨 |
| C2 | `Tel.CtrlArea1Blocks == 0` | `LOG.TelCtrl_Area1Last == 0` | 증명됨 |

### NVME-LGA-011 Telemetry Host-Initiated 영역 크기의 순서

컨트롤러는 Telemetry Host-Initiated Data Area 1, 2, 3의 마지막 블록 값을 앞 영역의 값보다 작지 않게 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 상시
- **근거:** 세 영역이 모두 블록 1에서 시작하고 큰 영역이 작은 영역을 포함한다
- **검증:** 시험: 로그 07h의 바이트 9:8, 11:10, 13:12의 값이 차례로 작아지지 않는다. 65, 1000, 1000처럼 같은 값은 합격이다
- **출처:** S5.14.1.7-11, S5.14.1.7-12

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `LOG.TelHost_Area1Last <= LOG.TelHost_Area2Last and LOG.TelHost_Area2Last <= LOG.TelHost_Area3Last` | 증명됨 |

### NVME-LGA-012 Telemetry Controller-Initiated 영역 크기의 순서

컨트롤러는 Telemetry Controller-Initiated Data Area 1, 2, 3의 마지막 블록 값을 앞 영역의 값보다 작지 않게 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 상시
- **근거:** 세 영역이 모두 블록 1에서 시작하고 큰 영역이 작은 영역을 포함한다
- **검증:** 시험: 로그 08h의 바이트 9:8, 11:10, 13:12의 값이 차례로 작아지지 않는다. 0, 1000, 1000처럼 같은 값은 합격이다
- **출처:** S5.14.1.8-08, S5.14.1.8-09

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `LOG.TelCtrl_Area1Last <= LOG.TelCtrl_Area2Last and LOG.TelCtrl_Area2Last <= LOG.TelCtrl_Area3Last` | 증명됨 |

### NVME-LGA-013 캡처 원인의 식별

**When** 두 Telemetry 로그의 데이터를 캡처하면, 컨트롤러는 Reason Identifier 필드에 캡처 당시의 동작 조건을 다른 조건과 구별하는 식별자를 넣는 것이 권고된다

- **분류:** 데이터 · 권고 · EARS 이벤트
- **근거:** 같은 원인으로 생긴 캡처와 다른 원인으로 생긴 캡처를 구별해야 분석할 문제의 수를 알 수 있다
- **검증:** 분석: 공급사가 정한 식별자 표에서 서로 다른 고장 조건 두 개가 같은 식별자를 쓰지 않는다
- **출처:** S5.14.1.7-13, S5.14.1.8-12

**계약 없음 (증명 대상 아님):** 어떤 동작 조건을 서로 다른 것으로 볼지와 식별자의 형식을 모두 공급사가 정하므로 규격의 신호로 비교할 값이 없다

### NVME-LGA-014 컨트롤러 캡처의 리셋 유지

**When** 전원 인가 리셋을 포함해 어떤 리셋이든 일어나면, 컨트롤러는 `LOG.TelCtrl_Data`를 리셋 전과 같게 유지해야 한다

- **분류:** 신뢰성 · 필수 · EARS 이벤트
- **근거:** 컨트롤러가 멈춘 문제의 증거는 대개 리셋 뒤에 읽힌다
- **검증:** 시험: 캡처된 데이터를 저장한 뒤 Controller Reset과 Function Level Reset과 전원 주기를 각각 거쳐 읽은 데이터가 저장본과 같다
- **출처:** S5.14.1.8-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AnyReset` | `stable(LOG.TelCtrl_Data)` | 증명됨 |

### NVME-LGA-015 읽지 않은 컨트롤러 캡처의 표시 유지

**While** `LOG.TelCtrl_Avail`이 1이고 RAE가 0인 Telemetry Controller-Initiated 로그 요청이 성공으로 완료되지 않은 동안, 컨트롤러는 `LOG.TelCtrl_Avail`을 0으로 지우지 않아야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 호스트가 아직 가져가지 않은 데이터가 있음을 놓치지 않게 한다
- **검증:** 시험: 바이트 382가 1h인 상태에서 RAE가 1인 읽기와 실패한 읽기와 전원 주기를 거쳐도 1h이고 RAE가 0인 읽기가 성공한 뒤에만 0h가 된다
- **출처:** S5.14.1.8-10

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(LOG.TelCtrl_Avail) and not (ReadsLog and cmd.LID == 'TelemetryCtrl' and not cmd.RAE and Done)` | `LOG.TelCtrl_Avail` | 증명됨 |

### NVME-LGA-016 컨트롤러 캡처 번호의 증가

**While** `LOG.TelCtrl_Gen`이 FFh가 아닌 동안, **When** 컨트롤러가 스스로 내부 상태를 캡처하면, 컨트롤러는 `LOG.TelCtrl_Gen`을 직전 값보다 1 큰 값으로 바꾸어야 한다

- **분류:** 데이터 · 필수 · EARS 복합
- **근거:** 호스트가 읽는 도중 데이터가 교체되었는지 이 번호로 확인한다
- **검증:** 시험: 캡처를 한 번 일으킬 때마다 바이트 383이 1씩 는다
- **출처:** X5.14.1.8-A, S8.14-07

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `LOG.TelCtrl_Captures and pre(LOG.TelCtrl_Gen) != 0xFF` | `LOG.TelCtrl_Gen == pre(LOG.TelCtrl_Gen) + 1` | 증명됨 |

### NVME-LGA-017 컨트롤러 캡처 번호의 되돌아가기

**While** `LOG.TelCtrl_Gen`이 FFh인 동안, **When** 컨트롤러가 스스로 내부 상태를 캡처하면, 컨트롤러는 `LOG.TelCtrl_Gen`을 0h로 바꾸어야 한다

- **분류:** 데이터 · 필수 · EARS 복합
- **근거:** 1바이트 필드가 최댓값에 머물면 데이터가 교체되어도 번호가 바뀌지 않는다
- **검증:** 시험: 내부 값을 FFh로 맞춘 뒤 캡처를 한 번 일으키면 바이트 383이 0h이다
- **출처:** S5.14.1.8-11, S8.14-07

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `LOG.TelCtrl_Captures and pre(LOG.TelCtrl_Gen) == 0xFF` | `LOG.TelCtrl_Gen == 0` | 증명됨 |

### NVME-LGA-037 컨트롤러 캡처 번호의 전원 주기 유지

**When** 컨트롤러의 새 캡처 없이 전원이 꺼졌다가 다시 들어오면, 컨트롤러는 `LOG.TelCtrl_Gen`을 전원이 꺼지기 전의 값으로 유지해야 한다

- **분류:** 신뢰성 · 필수 · EARS 이벤트
- **근거:** 전원을 켤 때 번호가 처음으로 돌아가면 호스트가 이미 가져간 캡처와 새 캡처를 구별하지 못한다
- **검증:** 시험: 바이트 383이 7h인 상태에서 새 캡처 없이 전원을 껐다 켜면 바이트 383이 7h이다
- **출처:** X5.14.1.8-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Power.Cycle and not LOG.TelCtrl_Captures` | `stable(LOG.TelCtrl_Gen)` | 증명됨 |

### NVME-LGA-018 모든 Endurance Group에 공통인 경고

**When** NVM 서브시스템의 모든 Endurance Group에서 어떤 Critical Warning 비트가 1이면, 컨트롤러는 SMART 로그의 Critical Warning에서 같은 비트를 1로 설정해야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 모든 그룹의 문제는 NVM 서브시스템 전체의 문제이다
- **검증:** 시험: 그룹 두 개 중 하나에만 경고가 있으면 로그 02h 바이트 0의 같은 비트가 바뀌지 않고 두 그룹 모두에 있으면 1이 된다
- **출처:** S5.14.1.9-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.EndGroups >= 1 and LOG.EG_NumSpareLow == Impl.EndGroups` | `LOG.Smart_SpareLow` | 증명됨 |
| C2 | `Impl.EndGroups >= 1 and LOG.EG_NumDegraded == Impl.EndGroups` | `LOG.Smart_Degraded` | 증명됨 |
| C3 | `Impl.EndGroups >= 1 and LOG.EG_NumReadOnly == Impl.EndGroups` | `LOG.Smart_ReadOnly` | 증명됨 |

### NVME-LGA-019 쓰기 보호와 Endurance Group 읽기 전용 경고의 구분

**While** Endurance Group이 읽기 전용인 원인이 그룹에 있는 모든 네임스페이스의 쓰기 보호 상태 변경인 동안, 컨트롤러는 `LOG.EG_ReadOnly`를 1로 설정하지 않아야 한다

- **분류:** 데이터 · 필수 · EARS 상태
- **근거:** 호스트가 의도한 쓰기 보호가 매체 고장 경고로 보이지 않게 한다
- **검증:** 시험: 그룹의 모든 네임스페이스를 쓰기 보호 상태로 바꾼 뒤 로그 09h를 읽으면 바이트 0의 비트 3이 0이다
- **출처:** S5.14.1.9-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `EG.RoCause == 'WriteProtection'` | `not LOG.EG_ReadOnly` | 증명됨 |

### NVME-LGA-020 Endurance Group의 254퍼센트를 넘는 수명 사용률

**If** `LOG.EG_PercentUsed`를 갱신할 때 추정한 그룹 수명 사용률이 254퍼센트보다 크면, 컨트롤러는 `LOG.EG_PercentUsed`를 255로 표시해야 한다

- **분류:** 데이터 · 필수 · EARS 이상 상황
- **근거:** 1바이트 필드가 넘쳐 작은 값으로 보이지 않게 한다
- **검증:** 시험: 추정값이 254이면 254로 보이고 255와 300이면 모두 255로 보인다
- **출처:** S5.14.1.9-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `T.PohTick and Life.GroupUsedPct > 254` | `LOG.EG_PercentUsed == 255` | 증명됨 |

### NVME-LGA-021 Endurance Group 수명 사용률의 갱신 주기

**When** 절전 상태가 아닌 전원 인가 시간이 1시간 늘면, 컨트롤러는 `LOG.EG_PercentUsed`를 그 시점에 추정한 그룹 수명 사용률과 255 중 작은 값으로 한 번 갱신해야 한다

- **분류:** 성능 · 필수 · EARS 이벤트
- **근거:** 호스트가 한 시간 단위로 그룹의 수명 소모를 추적할 수 있다
- **검증:** 시험: 1시간 간격으로 읽은 값이 그 시점의 내부 추정값과 같거나 추정값이 254를 넘으면 255이고 두 경계 사이에는 값이 바뀌지 않는다
- **출처:** S5.14.1.9-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `T.PohTick` | `LOG.EG_PercentUsed == min(Life.GroupUsedPct, 255)` | 증명됨 |
| C2 | `not T.PohTick` | `stable(LOG.EG_PercentUsed)` | 증명됨 |

### NVME-LGA-022 예측 지연 이벤트 목록의 순서

**When** Predictable Latency Event Aggregate 로그에 항목이 둘 이상 있으면, 컨트롤러는 항목을 NVM Set Identifier가 커지는 순서로 늘어놓아야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 호스트가 목록을 한 번만 훑어 찾는 NVM Set이 있는지 판단할 수 있다
- **검증:** 시험: NVM Set 27, 13, 17에 이벤트가 있으면 항목이 13, 17, 27 순서이고 같은 번호가 두 번 나오지 않는다
- **출처:** S5.14.1.11-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `LOG.PredLatEvent_Idx < LOG.PredLatEvent_Num` | `LOG.PredLatEvent_Cur < LOG.PredLatEvent_Next` | 증명됨 |

### NVME-LGA-023 ANA Group Descriptor의 순서

**When** ANA 로그에 ANA Group Descriptor가 둘 이상 있으면, 컨트롤러는 설명자를 ANA Group Identifier가 커지는 순서로 늘어놓아야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 호스트가 두 번 읽은 로그를 앞에서부터 차례로 비교할 수 있다
- **검증:** 시험: 그룹 7, 2, 5에 연결된 네임스페이스가 있으면 설명자가 2, 5, 7 순서로 나온다
- **출처:** S5.14.1.12-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `LOG.ANA_DescIdx + 1 < LOG.ANA_NumDesc` | `LOG.ANA_GroupCur < LOG.ANA_GroupNext` | 증명됨 |

### NVME-LGA-024 NSID를 포함한 ANA 로그의 읽기 위치

**When** RGO가 0인 ANA 로그 요청을 보내면, 호스트는 `cmd.LPO`를 0h로 지우는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 이벤트
- **근거:** 설명자의 길이가 네임스페이스 수에 따라 바뀌어 중간 위치부터 읽은 데이터는 해석하기 어렵다
- **검증:** 시험: 드라이버가 보내는 로그 0Ch 요청 중 CDW10 비트 8이 0인 명령은 CDW12와 CDW13이 모두 0h이다
- **출처:** S5.14.1.12-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `ReadsAna and not cmd.RGO` | `cmd.LPO == 0` | 조건부 증명 |

### NVME-LGA-025 나누어 읽은 ANA 로그의 일관성 확인

**When** 둘 이상의 Get Log Page 명령으로 읽은 ANA 로그를 받아들이면, 호스트는 머리글을 다시 읽어 Change Count가 처음 읽은 값과 같음을 확인한 상태인 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 이벤트
- **근거:** 읽는 도중 로그가 바뀌면 앞부분과 뒷부분이 서로 다른 시점의 상태가 된다
- **검증:** 시험: 두 명령으로 나누어 읽는 드라이버가 마지막에 오프셋 0h를 다시 읽고 두 Change Count가 다르면 그 데이터를 쓰지 않는다
- **출처:** S5.14.1.12-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Host.AnaAccepts and Host.AnaReadCmds > 1` | `Host.AnaHeaderReread and Host.AnaCountLast == Host.AnaCountFirst` | 증명됨 |

### NVME-LGA-026 일관되지 않은 ANA 로그의 다시 읽기

**If** 다시 읽은 머리글의 Change Count가 처음 읽은 값과 다르면, 호스트는 읽은 데이터를 버리고 ANA 로그를 처음부터 다시 읽는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 이상 상황
- **근거:** 서로 다른 시점의 내용이 섞인 데이터로는 접근 상태를 판단할 수 없다
- **검증:** 시험: 읽는 도중 ANA 상태를 바꾸면 드라이버가 오프셋 0h부터 로그 전체를 다시 요청한다
- **출처:** S5.14.1.12-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Host.AnaHeaderReread and Host.AnaCountLast != Host.AnaCountFirst` | `not Host.AnaAccepts and Host.AnaRestarts` | 증명됨 |

### NVME-LGA-027 그룹 정보만 요청한 ANA 로그

**When** RGO가 1인 ANA 로그 요청을 처리하면, 컨트롤러는 모든 ANA Group Descriptor를 Namespace Identifier 없이 Number of NSID Values가 0h인 상태로 돌려주어야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 호스트가 네임스페이스가 많은 장치에서도 그룹 상태만 짧게 읽을 수 있다
- **검증:** 시험: 네임스페이스가 3개 연결된 그룹의 설명자가 32바이트이고 바이트 7:4가 0h이다
- **출처:** S5.14.1.12-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `ReadsAna and cmd.RGO` | `LOG.ANA_Desc_NumNsid == 0 and LOG.ANA_Desc_Listed == 0 and not LOG.ANA_Desc_HasNs` | 증명됨 |

### NVME-LGA-028 네임스페이스를 포함한 ANA 로그

**When** RGO가 0인 ANA 로그 요청을 처리하면, 컨트롤러는 ANA Group Descriptor마다 그 그룹에 속한 연결된 네임스페이스의 식별자만 빠짐없이 담고 그 수를 Number of NSID Values에 표시해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 호스트가 네임스페이스마다 접근 상태를 알 수 있다
- **검증:** 시험: 그룹에 속한 네임스페이스 5개 중 3개만 연결된 컨트롤러의 설명자에서 바이트 7:4가 3이고 연결된 3개의 NSID만 나온다
- **출처:** S5.14.1.12-06

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `ReadsAna and not cmd.RGO` | `LOG.ANA_Desc_HasNs == ANA.NsInGroup` | 증명됨 |
| C2 | `ReadsAna and not cmd.RGO and ANA.GroupMembers >= 1` | `LOG.ANA_Desc_Listed == ANA.GroupMembers and LOG.ANA_Desc_NumNsid == ANA.GroupMembers` | 증명됨 |

### NVME-LGA-029 ANA 로그 변경 번호의 증가와 초기화

**When** Controller Level Reset이 일어나거나 `LOG.ANA_ChangeCount`가 최댓값이 아닐 때 로그의 내용이 바뀌면, 컨트롤러는 `LOG.ANA_ChangeCount`를 리셋에서는 0h로, 내용 변경에서는 직전 값보다 1 큰 값으로 바꾸어야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 호스트가 두 번 읽은 로그가 같은 내용인지 이 번호로 비교한다
- **검증:** 시험: Controller Reset 뒤 처음 읽은 바이트 7:0이 0h이고 ANA 상태를 한 번 바꿀 때마다 1씩 는다
- **출처:** X5.14.1.12-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AnyReset` | `LOG.ANA_ChangeCount == 0` | 증명됨 |
| C2 | `ANA.LogChanged and not AnyReset and pre(LOG.ANA_ChangeCount) != 0xFFFFFFFFFFFFFFFF` | `LOG.ANA_ChangeCount == pre(LOG.ANA_ChangeCount) + 1` | 증명됨 |

### NVME-LGA-030 ANA 로그 변경 번호의 되돌아가기

**While** `LOG.ANA_ChangeCount`가 FFFFFFFF_FFFFFFFFh인 동안, **When** 리셋 없이 로그의 내용이 바뀌면, 컨트롤러는 `LOG.ANA_ChangeCount`를 0h로 바꾸어야 한다

- **분류:** 데이터 · 필수 · EARS 복합
- **근거:** 최댓값에 머물면 내용이 바뀌어도 번호가 같아 호스트가 변화를 놓친다
- **검증:** 시험: 내부 값을 최댓값으로 맞춘 뒤 ANA 상태를 한 번 바꾸면 바이트 7:0이 0h이다
- **출처:** S5.14.1.12-07

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `ANA.LogChanged and not AnyReset and pre(LOG.ANA_ChangeCount) == 0xFFFFFFFFFFFFFFFF` | `LOG.ANA_ChangeCount == 0` | 증명됨 |

### NVME-LGA-031 ANA 로그에 담는 그룹

컨트롤러는 연결된 네임스페이스가 하나 이상 있는 ANA Group마다 그 그룹의 설명자를 하나씩만 담고 Number of ANA Group Descriptors에 그 수를 표시해야 한다

- **분류:** 데이터 · 필수 · EARS 상시
- **근거:** 호스트가 접근할 네임스페이스가 있는 모든 그룹의 상태를 빠짐없이 한 번씩 얻는다
- **검증:** 시험: 연결된 네임스페이스가 그룹 2와 5에만 있으면 ANA Group ID가 2인 설명자와 5인 설명자가 하나씩만 있고 바이트 9:8이 2이다. 마지막 네임스페이스를 떼어 낸 그룹의 설명자는 사라진다
- **출처:** S5.14.1.12-08

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `LOG.ANA_GroupDescs == (1 if ANA.GroupMembers >= 1 else 0)` | 증명됨 |
| C2 | 항상 | `LOG.ANA_NumDesc == ANA.GroupsWithNs` | 증명됨 |

### NVME-LGA-032 ANA Group Descriptor 안의 NSID 순서

**When** ANA Group Descriptor에 Namespace Identifier가 둘 이상 있으면, 컨트롤러는 Namespace Identifier를 커지는 순서로 늘어놓아야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 호스트가 두 번 읽은 목록을 앞에서부터 차례로 비교할 수 있다
- **검증:** 시험: NSID 9, 1, 4를 같은 그룹에 연결하면 설명자의 목록이 1, 4, 9 순서이다
- **출처:** S5.14.1.12-09

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `LOG.ANA_NsidIdx + 1 < LOG.ANA_Desc_Listed` | `LOG.ANA_NsidCur < LOG.ANA_NsidNext` | 증명됨 |

### NVME-LGA-033 ANA Group 변경 번호의 증가와 초기화

**Where** 설명자의 Change Count를 보고하도록 구현한 경우, **When** Controller Level Reset이 일어나거나 `LOG.ANA_Desc_ChangeCount`가 최댓값이 아닐 때 설명자의 내용이 바뀌면, 컨트롤러는 `LOG.ANA_Desc_ChangeCount`를 리셋에서는 1h로, 내용 변경에서는 직전 값보다 1 큰 값으로 바꾸어야 한다

- **분류:** 데이터 · 필수 · EARS 복합
- **근거:** 호스트가 바뀐 그룹만 골라 다시 살펴볼 수 있다. 0h는 번호를 보고하지 않는다는 뜻이어서 쓰지 않는다
- **검증:** 시험: Controller Reset 뒤 설명자의 바이트 15:8이 1h이고 그 그룹의 상태를 한 번 바꿀 때마다 1씩 늘며 다른 그룹의 값은 그대로이다
- **출처:** X5.14.1.12-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.AnaDescCount and AnyReset` | `LOG.ANA_Desc_ChangeCount == 1` | 증명됨 |
| C2 | `Impl.AnaDescCount and ANA.DescChanged and not AnyReset and pre(LOG.ANA_Desc_ChangeCount) != 0xFFFFFFFFFFFFFFFF` | `LOG.ANA_Desc_ChangeCount == pre(LOG.ANA_Desc_ChangeCount) + 1` | 증명됨 |

### NVME-LGA-034 보고하지 않는 ANA Group 변경 번호

**Where** 설명자의 Change Count를 보고하지 않도록 구현한 경우, 컨트롤러는 `LOG.ANA_Desc_ChangeCount`를 0h로 표시해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 0h가 번호를 보고하지 않음을 뜻하는 값이다
- **검증:** 시험: 번호를 보고하지 않는 장치에서 ANA 상태를 바꾸기 전과 후의 바이트 15:8이 모두 0h이다
- **출처:** X5.14.1.12-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not Impl.AnaDescCount` | `LOG.ANA_Desc_ChangeCount == 0` | 증명됨 |

### NVME-LGA-035 ANA Group 변경 번호의 되돌아가기

**Where** 설명자의 Change Count를 보고하도록 구현한 경우, **While** `LOG.ANA_Desc_ChangeCount`가 FFFFFFFF_FFFFFFFFh인 동안, **When** 리셋 없이 설명자의 내용이 바뀌면, 컨트롤러는 `LOG.ANA_Desc_ChangeCount`를 1h로 바꾸어야 한다

- **분류:** 데이터 · 필수 · EARS 복합
- **근거:** 0h로 돌아가면 번호를 보고하지 않는 것으로 보인다
- **검증:** 시험: 내부 값을 최댓값으로 맞춘 뒤 그 그룹의 상태를 한 번 바꾸면 설명자의 바이트 15:8이 1h이다
- **출처:** S5.14.1.12-10

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.AnaDescCount and ANA.DescChanged and not AnyReset and pre(LOG.ANA_Desc_ChangeCount) == 0xFFFFFFFFFFFFFFFF` | `LOG.ANA_Desc_ChangeCount == 1` | 증명됨 |

### NVME-LGA-036 번호가 없는 ANA Group의 변화 판단

**While** 설명자의 Change Count가 0h인 동안, **When** 그 ANA Group Descriptor가 바뀌었는지 판단하면, 호스트는 Change Count 대신 설명자의 내용을 직접 비교하는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 복합
- **근거:** 0h는 바뀌지 않았다는 뜻이 아니라 번호를 보고하지 않는다는 뜻이다
- **검증:** 시험: 바이트 15:8이 계속 0h인 장치에서 ANA 상태를 바꾸면 드라이버가 변화를 알아차린다
- **출처:** S5.14.1.12-11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(LOG.ANA_Desc_ChangeCount) == 0 and Host.AnaChecksBy != 'None'` | `Host.AnaChecksBy == 'Content'` | 증명됨 |

### NVME-LGA-038 Endurance Group 경고 비트와 현재 상태의 일치

**Where** Endurance Group을 지원하는 경우, 컨트롤러는 살펴보는 Endurance Group의 남은 여분 용량이 임계값보다 낮은 동안에만 `LOG.EG_SpareLow`를, 신뢰성이 떨어져 있는 동안에만 `LOG.EG_Degraded`를, 모든 네임스페이스가 쓰기 보호 상태의 변화가 아닌 원인으로 읽기 전용인 동안에만 `LOG.EG_ReadOnly`를 1로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 이벤트를 받은 호스트가 이 로그에서 어떤 경고인지 찾는다
- **검증:** 시험: 여분 용량을 임계값 아래로 내린 뒤 Endurance Group 이벤트가 오면 로그 09h 바이트 0의 비트 0이 1이다
- **출처:** X5.14.1.9-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.CTRATT_EndGroups` | `LOG.EG_SpareLow == EG.SpareIsLow` | 증명됨 |
| C2 | `IDC.CTRATT_EndGroups` | `LOG.EG_Degraded == EG.IsDegraded` | 증명됨 |
| C3 | `IDC.CTRATT_EndGroups` | `LOG.EG_ReadOnly == (EG.RoCause == 'Fault')` | 증명됨 |

### NVME-LGA-039 Endurance Group의 경고 비트와 그룹 수의 일치

**Where** NVM 서브시스템에 Endurance Group이 하나 이상 있는 경우, 컨트롤러는 여분 용량 부족과 신뢰성 저하와 읽기 전용의 각 비트가 1인 그룹의 수를 전체 그룹의 수를 넘지 않게 하고, 살펴보는 그룹의 그 비트가 1이면 1 이상으로 0이면 전체 그룹의 수보다 작게 해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 그룹별 로그와 SMART 로그가 다른 상태를 알리면 호스트가 어느 쪽을 믿을지 정할 수 없다
- **검증:** 시험: Endurance Group이 둘인 장치에서 한 그룹만 여분 용량을 임계값 아래로 내리면 그 그룹의 로그 09h와 SMART 로그의 요약 비트는 1이고 SMART 로그의 Critical Warning 비트 0은 0이다
- **출처:** X5.14.1.9-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.EndGroups >= 1` | `LOG.EG_NumSpareLow <= Impl.EndGroups and implies(LOG.EG_SpareLow, LOG.EG_NumSpareLow >= 1) and implies(not LOG.EG_SpareLow, LOG.EG_NumSpareLow < Impl.EndGroups)` | 증명됨 |
| C2 | `Impl.EndGroups >= 1` | `LOG.EG_NumDegraded <= Impl.EndGroups and implies(LOG.EG_Degraded, LOG.EG_NumDegraded >= 1) and implies(not LOG.EG_Degraded, LOG.EG_NumDegraded < Impl.EndGroups)` | 증명됨 |
| C3 | `Impl.EndGroups >= 1` | `LOG.EG_NumReadOnly <= Impl.EndGroups and implies(LOG.EG_ReadOnly, LOG.EG_NumReadOnly >= 1) and implies(not LOG.EG_ReadOnly, LOG.EG_NumReadOnly < Impl.EndGroups)` | 증명됨 |

<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# NVME-EGN Endurance Group과 Predictable Latency Mode

Endurance Group의 지원 표시와 이벤트(8.17), Predictable Latency Mode의 지원 조건과 구간 운용과 추정값과 이벤트(8.18)를 정합니다.

상태: active · 요구사항 21개 · 계약이 있는 요구사항 20개

## 요구사항

### NVME-EGN-001 Endurance Group 번호 0h의 거부

**Where** `IDC.CTRATT_EndGroups`가 1인 경우, **If** Endurance Group 번호가 필요한 로그 09h를 요청한 `GetLogPage` 명령의 `cmd.LSI`가 0h이면, 컨트롤러는 명령을 `InvalidField` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 0h는 어떤 Endurance Group도 가리키지 않는 예약 값이다
- **검증:** 시험: 로그 식별자 09h와 Log Specific Identifier 0h로 보낸 Get Log Page가 0h/02h로 끝난다
- **출처:** S8.17-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.CTRATT_EndGroups and cmd.op == 'GetLogPage' and cmd.LID == 'EnduranceGroup' and cmd.LSI == 0` | `cqe.status`로 `InvalidField` 보고 | 조건부 증명 |

### NVME-EGN-002 Endurance Group 지원 표시

**Where** NVM 서브시스템이 Endurance Group을 지원하는 경우, NVM 서브시스템은 모든 컨트롤러가 `IDC.CTRATT_EndGroups`를 1로 보고하게 해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 호스트는 이 비트를 보고 Endurance Group 정보를 읽는다
- **검증:** 시험: Endurance Group을 지원하는 서브시스템의 모든 컨트롤러에서 CTRATT 비트 4가 1이다
- **출처:** S8.17-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.EgSupport` | `IDC.CTRATT_EndGroups` | 증명됨 |

### NVME-EGN-003 네임스페이스의 Endurance Group 번호

**Where** NVM 서브시스템이 Endurance Group을 지원하는 경우, 컨트롤러는 `IDNS.ENDGID`에 그 네임스페이스가 실제로 속한 Endurance Group의 번호를 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 호스트가 네임스페이스의 수명을 어느 로그에서 읽을지 정한다
- **검증:** 시험: 모든 네임스페이스의 ENDGID가 NVM Set List에서 그 네임스페이스의 NVM Set에 적힌 Endurance Group 번호와 같다
- **출처:** S8.17-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.EgSupport` | `IDNS.ENDGID == Impl.NsEndGroup` | 증명됨 |

### NVME-EGN-004 Endurance Group Information 로그 지원

**Where** NVM 서브시스템이 Endurance Group을 지원하는 경우, NVM 서브시스템은 모든 컨트롤러가 로그 09h(Endurance Group Information)를 지원하게 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 선택 기능
- **근거:** Endurance Group의 수명 정보는 이 로그에만 있다
- **검증:** 시험: 모든 컨트롤러에서 존재하는 각 Endurance Group 번호로 보낸 로그 09h 읽기가 성공한다
- **출처:** S8.17-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.EgSupport` | `Impl.LID_EnduranceGroup` | 증명됨 |

### NVME-EGN-005 설정된 Endurance Group 경고의 로그 항목 추가

**While** 그 Endurance Group의 항목이 Endurance Group Event Aggregate 로그에 없는 동안, **When** `FEAT.EnduranceEvent_EGCW`에서 1로 설정된 비트에 해당하는 경고가 Endurance Group에 생기면, 컨트롤러는 그 Endurance Group의 항목을 Endurance Group Event Aggregate 로그에 추가해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 호스트는 이 로그로 어느 그룹에 일이 생겼는지 안다
- **검증:** 시험: 기능 18h에서 비트 0만 1로 설정하고 여분 용량을 임계값 아래로 낮추면 로그 0Fh에 그 그룹의 번호가 나타난다
- **출처:** S8.17.1-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.CTRATT_EndGroups and EgEventOn and not EG.EntryPending` | `EG.AddsEntry` | 조건부 증명 |

### NVME-EGN-006 Endurance Group 이벤트 로그 변경 알림

**While** `FEAT.AsyncEventCfg_EnduranceEvent`가 1인 동안, **When** Endurance Group Event Aggregate 로그에 항목을 추가하면, 컨트롤러는 Endurance Group 이벤트 로그 변경 알림을 보내야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 호스트가 로그를 계속 읽지 않아도 경고를 알 수 있다
- **검증:** 시험: 알림을 켠 뒤 항목이 추가되면 대기 중인 Asynchronous Event Request가 유형 2h 정보 06h로 완료된다
- **출처:** S8.17.1-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.CTRATT_EndGroups and pre(FEAT.AsyncEventCfg_EnduranceEvent) and EG.AddsEntry` | `AE.Raised == 'EnduranceEvent'` | 조건부 증명 |

### NVME-EGN-007 NVM Set별 제출 큐 분리

**While** `PLM.SetObserved`번 NVM Set의 Predictable Latency Mode가 켜져 있는 동안, **When** 그 NVM Set에 속한 네임스페이스로 I/O 명령을 보내면, 호스트는 다른 NVM Set으로 가는 명령을 보낸 적이 없는 I/O 제출 큐를 사용하는 것이 권고된다

- **분류:** 성능 · 권고 · EARS 복합
- **근거:** 한 큐를 함께 쓰면 느린 NVM Set의 명령이 다른 NVM Set의 명령을 늦춘다
- **검증:** 시험: NVM Set 두 개에 부하를 주고 제출 큐마다 명령의 네임스페이스를 모으면 한 큐에 NVM Set이 하나씩만 나온다
- **출처:** S8.18-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(FEAT.PLMConfig_Enable) and IsIO and IDNS.NVMSETID == PLM.SetObserved` | `Host.SqSet == 0 or Host.SqSet == IDNS.NVMSETID` | 증명됨 |

### NVME-EGN-008 Predictable Latency Mode와 Read Recovery Level

**Where** NVM 서브시스템이 Predictable Latency Mode를 지원하는 경우, 컨트롤러는 Read Recovery Level을 지원하여 `IDC.CTRATT_RRL`을 1로 보고해야 한다

- **분류:** 인터페이스 · 필수 · EARS 선택 기능
- **근거:** 호스트가 지연 시간과 오류 복구 정도 사이의 균형을 정할 수 있어야 한다
- **검증:** 시험: Predictable Latency Mode를 지원하는 서브시스템의 모든 컨트롤러에서 CTRATT 비트 3이 1이다
- **출처:** S8.18-02, S8.18-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.PLM` | `IDC.CTRATT_RRL` | 증명됨 |

### NVME-EGN-009 Predictable Latency Mode와 NVM Set

**Where** NVM 서브시스템이 Predictable Latency Mode를 지원하는 경우, 컨트롤러는 NVM Set을 하나 이상 지원하고 `IDC.CTRATT_NvmSets`를 1로 보고해야 한다

- **분류:** 인터페이스 · 필수 · EARS 선택 기능
- **근거:** 이 모드의 구간은 NVM Set마다 따로 운용된다
- **검증:** 시험: Predictable Latency Mode를 지원하는 모든 컨트롤러에서 CTRATT 비트 2가 1이고 NVM Set List의 항목 수가 1 이상이다
- **출처:** S8.18-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.PLM` | `IDC.CTRATT_NvmSets and Impl.NvmSetCount >= 1` | 증명됨 |

### NVME-EGN-010 Predictable Latency Mode 로그 지원

**Where** NVM 서브시스템이 Predictable Latency Mode를 지원하는 경우, 컨트롤러는 NVM Set마다의 로그 0Ah와 이벤트 목록 로그 0Bh를 지원해야 한다

- **분류:** 인터페이스 · 필수 · EARS 선택 기능
- **근거:** 구간의 한도와 추정값과 이벤트를 두 로그로 알린다
- **검증:** 시험: 존재하는 모든 NVM Set 번호로 보낸 로그 0Ah 읽기와 로그 0Bh 읽기가 모든 컨트롤러에서 성공한다
- **출처:** S8.18-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.PLM` | `Impl.LID_PredLatPerSet and Impl.LID_PredLatEvent` | 증명됨 |

### NVME-EGN-011 Predictable Latency Mode 기능 지원

**Where** NVM 서브시스템이 Predictable Latency Mode를 지원하는 경우, 컨트롤러는 기능 13h(Predictable Latency Mode Config)와 기능 14h(Predictable Latency Mode Window)를 지원해야 한다

- **분류:** 인터페이스 · 필수 · EARS 선택 기능
- **근거:** 호스트가 모드를 켜고 구간을 바꾸는 수단이다
- **검증:** 시험: 모든 컨트롤러에서 기능 13h와 14h의 Set Features와 Get Features가 성공한다
- **출처:** S8.18-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.PLM` | `FCAP.PLMConfig_Supported and FCAP.PLMWindow_Supported` | 증명됨 |

### NVME-EGN-012 Predictable Latency 이벤트 알림 지원

**Where** NVM 서브시스템이 Predictable Latency Mode를 지원하는 경우, 컨트롤러는 Predictable Latency 이벤트 로그 변경 알림을 지원하여 `IDC.OAES_PredLatEvent`를 1로 보고해야 한다

- **분류:** 인터페이스 · 필수 · EARS 선택 기능
- **근거:** 호스트가 자율 전환을 피하려면 경고를 제때 받아야 한다
- **검증:** 시험: 모든 컨트롤러에서 OAES 비트 12가 1이다
- **출처:** S8.18-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.PLM` | `IDC.OAES_PredLatEvent` | 증명됨 |

### NVME-EGN-013 Predictable Latency Mode 지원 표시

**Where** NVM 서브시스템이 Predictable Latency Mode를 지원하는 경우, 컨트롤러는 `IDC.CTRATT_PLM`을 1로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 호스트가 모드를 켤 수 있는지 판단하는 비트이다
- **검증:** 시험: Predictable Latency Mode를 지원하는 서브시스템의 모든 컨트롤러에서 CTRATT 비트 5가 1이다
- **출처:** S8.18-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.PLM` | `IDC.CTRATT_PLM` | 증명됨 |

### NVME-EGN-014 DTWIN 유지를 위한 호스트의 사용량 제한

**While** NVM Set이 DTWIN에 있고 호스트가 DTWIN에 머물기를 원하는 동안, 호스트는 그 DTWIN의 읽기 횟수와 쓰기 횟수와 머무르는 시간을 각각 `LOG.PLPS_ReadsTypical`과 `LOG.PLPS_WritesTypical`과 `LOG.PLPS_DtwinTimeMax` 이하로 유지해야 한다

- **분류:** 제약 · 필수 · EARS 상태
- **근거:** 하나라도 넘으면 컨트롤러가 스스로 NDWIN으로 전환할 수 있다
- **검증:** 시험: DTWIN 동안 보낸 4KiB 읽기와 최적 크기 쓰기의 수와 경과 시간을 재면 로그 0Ah의 세 값을 넘지 않고 이벤트 비트 14가 0이다
- **출처:** S8.18-03, S8.18.1-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `InDtwin and Host.WantsWindow == 'DTWIN'` | `Host.DtwinReads <= LOG.PLPS_ReadsTypical and Host.DtwinWrites <= LOG.PLPS_WritesTypical and Host.DtwinPlanTime <= LOG.PLPS_DtwinTimeMax` | 조건부 증명 |

### NVME-EGN-015 DTWIN 추정값의 단조 감소

**While** NVM Set이 같은 DTWIN에 계속 머무는 동안, 컨트롤러는 `LOG.PLPS_ReadsEstimate`와 `LOG.PLPS_WritesEstimate`와 `LOG.PLPS_TimeEstimate`를 이전 값보다 크게 보고하지 않아야 한다

- **분류:** 데이터 · 필수 · EARS 상태
- **근거:** 남은 양이 다시 늘면 호스트가 구간을 바꿀 때를 정할 수 없다
- **검증:** 시험: DTWIN 하나 동안 로그 0Ah를 100ms마다 읽으면 세 추정값이 모두 늘지 않고 한도에 이르면 0h에 가까워진다
- **출처:** S8.18.1-02, S8.18.1-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(FEAT.PLMConfig_Enable) and StaysDtwin` | `LOG.PLPS_ReadsEstimate <= pre(LOG.PLPS_ReadsEstimate) and LOG.PLPS_WritesEstimate <= pre(LOG.PLPS_WritesEstimate) and LOG.PLPS_TimeEstimate <= pre(LOG.PLPS_TimeEstimate)` | 증명됨 |

### NVME-EGN-016 DTWIN 추정값의 급격한 변화 금지

**While** NVM Set이 같은 DTWIN에 계속 머무는 동안, **If** 동작 조건이 급격히 바뀌지 않았으면, 컨트롤러는 각 추정값이 한 번에 줄어드는 양을 그동안 쓴 양과 구현이 정한 허용량의 합 이하로 유지해야 한다

- **분류:** 데이터 · 필수 · EARS 복합
- **근거:** 추정값이 갑자기 떨어지면 호스트가 NDWIN으로 옮길 시간을 얻지 못한다
- **검증:** 시험: 일정한 부하에서 100ms마다 읽은 추정값의 감소량이 그동안 처리한 명령 수와 문서에 적힌 허용량의 합을 넘지 않는다
- **출처:** S8.18.1-02, S8.18.1-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(FEAT.PLMConfig_Enable) and StaysDtwin and not PLM.CondJump` | `LOG.PLPS_ReadsEstimate + PLM.StepReads + Impl.EstSlackReads >= pre(LOG.PLPS_ReadsEstimate)` | 증명됨 |
| C2 | `pre(FEAT.PLMConfig_Enable) and StaysDtwin and not PLM.CondJump` | `LOG.PLPS_WritesEstimate + PLM.StepWrites + Impl.EstSlackWrites >= pre(LOG.PLPS_WritesEstimate)` | 증명됨 |
| C3 | `pre(FEAT.PLMConfig_Enable) and StaysDtwin and not PLM.CondJump` | `LOG.PLPS_TimeEstimate + PLM.StepTime + Impl.EstSlackTime >= pre(LOG.PLPS_TimeEstimate)` | 증명됨 |

### NVME-EGN-017 DTWIN 추정값의 산출 방법

**While** NVM Set이 DTWIN에 있는 동안, 컨트롤러는 일정한 기간에 모은 자료를 평균하거나 평활한 결과로 추정값을 산출하는 것이 권고된다

- **분류:** 데이터 · 권고 · EARS 상태
- **근거:** 순간적인 부하 변화가 추정값에 그대로 드러나지 않게 한다
- **검증:** 검사: 추정값을 산출하는 설계 문서에서 표본을 모으는 기간과 평균 또는 평활 식을 확인한다
- **출처:** S8.18.1-05

**계약 없음 (증명 대상 아님):** 산출에 쓰는 내부 표본과 방법에 관한 권고이다. 밖에서 보이는 값의 제한은 NVME-EGN-015와 NVME-EGN-016이 정하며 평균을 썼는지는 보고된 값만으로 가려낼 수 없다

### NVME-EGN-018 유지 관리를 위한 NDWIN 전환

**While** Predictable Latency Mode가 켜진 NVM Set이 DTWIN에 있는 동안, **If** DTWIN에 들어간 뒤 지난 시간이 `LOG.PLPS_DtwinTimeMax` 이상이면, 호스트는 그 NVM Set을 NDWIN으로 전환하도록 요청하는 것이 권고된다

- **분류:** 성능 · 권고 · EARS 복합
- **근거:** NDWIN에서 유지 관리를 해야 다음 DTWIN이 약속한 시간만큼 이어진다
- **검증:** 시험: DTWIN Time Maximum이 1000ms인 장치에서 호스트가 DTWIN 시작 뒤 1000ms 안에 기능 14h로 NDWIN을 요청한다
- **출처:** S8.18.2-01, S8.18.2-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `InDtwin and T.InDtwin >= LOG.PLPS_DtwinTimeMax` | `Host.WantsWindow == 'NDWIN'` | 조건부 증명 |

### NVME-EGN-019 NDWIN에 머무르는 최소 시간

**While** Predictable Latency Mode가 켜진 NVM Set이 NDWIN에 있고 직전 DTWIN이 DTWIN Time Maximum만큼 이어진 상태에서, **If** NDWIN에 들어간 뒤 지난 시간이 `LOG.PLPS_NdwinTimeMinHigh`보다 짧으면, 호스트는 그 NVM Set을 DTWIN으로 전환하도록 요청하지 않는 것이 권고된다

- **분류:** 성능 · 권고 · EARS 복합
- **근거:** 이 시간이 지나야 다음 DTWIN을 최장 시간까지 유지할 준비가 끝난다
- **검증:** 시험: NDWIN Time Minimum High가 500ms인 장치에서 NDWIN 진입 뒤 500ms가 지나기 전에는 DTWIN 요청이 없다
- **출처:** S8.18.2-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(FEAT.PLMConfig_Enable) and pre(FEAT.PLMWindow_Window) == 'NDWIN' and PLM.LastDtwinFull and T.InNdwin < LOG.PLPS_NdwinTimeMinHigh` | `Host.WantsWindow != 'DTWIN'` | 조건부 증명 |

### NVME-EGN-020 Predictable Latency 이벤트 로그 변경 알림

**While** `FEAT.AsyncEventCfg_PredLatEvent`가 1이고 그 NVM Set의 항목이 이벤트 목록 로그에 없는 동안, **When** `FEAT.PLMConfig_EnableEvent`에서 1로 설정된 비트에 해당하는 사건이 NVM Set에 일어나면, 컨트롤러는 Predictable Latency 이벤트 로그 변경 알림을 보내야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 호스트가 한도에 이르기 전에 구간을 바꾸거나 자율 전환을 알아챌 수 있다
- **검증:** 시험: DTWIN Reads 경고와 임계값 1000을 설정하고 남은 읽기 추정값이 1000 아래로 내려가면 대기 중인 Asynchronous Event Request가 유형 2h 정보 04h로 완료된다
- **출처:** S8.18.3-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(FEAT.PLMConfig_Enable) and pre(FEAT.AsyncEventCfg_PredLatEvent) and PlmEventOn and not PLM.EntryPending` | `AE.Raised == 'PredLatEvent'` | 조건부 증명 |

### NVME-EGN-021 구간이 바뀌는 경우의 한정

**While** NVM Set의 Predictable Latency Mode가 켜져 있는 동안, **When** 속성이 한도를 넘거나 Deterministic Excursion이 일어나 스스로 구간을 옮기면, 컨트롤러는 그 NVM Set을 DTWIN에서 NDWIN으로 옮기고, 그런 사건도 리셋도 성공한 Predictable Latency Mode 설정 명령도 없는 동안에는 `FEAT.PLMWindow_Window`를 바꾸지 않아야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 이벤트 없이 구간이 바뀌면 호스트가 지연 시간이 보장된다고 잘못 믿는다
- **검증:** 시험: 읽기 횟수를 DTWIN Reads Typical보다 많게 하여 비트 14 이벤트가 생기면 로그 0Ah의 상태가 NDWIN이고 이벤트가 없으면 DTWIN이다
- **출처:** X8.18-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(FEAT.PLMConfig_Enable) and PlmAutoLeaves` | `FEAT.PLMWindow_Window == 'NDWIN'` | 증명됨 |
| C2 | `pre(FEAT.PLMConfig_Enable) and not PlmAutoLeaves and not AnyReset and not (SetFDone and cmd.FID in {'PLMConfig','PLMWindow'})` | `stable(FEAT.PLMWindow_Window)` | 증명됨 |

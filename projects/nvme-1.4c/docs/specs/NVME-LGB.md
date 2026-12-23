<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# NVME-LGB Persistent Event Log, LBA 상태, 예약 알림, Sanitize 로그

로그 0Dh(Persistent Event Log)의 이벤트 기록과 보고 맥락, 로그 0Eh(LBA Status Information), 0Fh(Endurance Group Event Aggregate), 80h(Reservation Notification), 81h(Sanitize Status)의 내용을 정합니다 (5.14.1.13~5.14.1.16).

상태: active · 요구사항 83개 · 계약이 있는 요구사항 81개

## 요구사항

### NVME-LGB-001 이벤트 로그의 전원 주기 보존

**While** Sanitize 작업이 진행 중이 아니고 이벤트를 지울 만큼 저장 공간이 모자라지 않은 동안, **When** 전원 주기나 리셋이 일어나면, 컨트롤러는 저장된 이벤트 항목을 모두 유지해야 한다

- **분류:** 신뢰성 · 필수 · EARS 복합
- **근거:** 전원이 꺼지기 전의 이벤트가 고장 분석의 주된 근거이다
- **검증:** 시험: 전원 주기와 NVM Subsystem Reset과 Controller Reset 전에 저장한 로그의 모든 이벤트가 리셋 뒤의 로그에도 있다
- **출처:** S5.14.1.13-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AnyReset and pre(LOG.PEL_EvStored) and not PEL.Full and pre(LOG.San_SSTAT) != 'InProgress'` | `LOG.PEL_EvStored` | 증명됨 |

### NVME-LGB-002 전원 차단 때의 이벤트 손실 최소화

**If** 이벤트를 기록하는 도중 전원이 꺼지면, NVM 서브시스템은 잃는 이벤트 정보가 가장 적도록 설계된 상태인 것이 권고된다

- **분류:** 신뢰성 · 권고 · EARS 이상 상황
- **근거:** 전원 차단 직전의 이벤트가 차단 원인을 가장 잘 설명한다
- **검증:** 분석: 기록 중이던 이벤트보다 먼저 기록을 마친 이벤트가 전원 차단으로 사라지지 않음을 설계 문서의 저장 순서로 보인다
- **출처:** S5.14.1.13-02

**계약 없음 (증명 대상 아님):** 규격이 허용하는 손실의 양을 숫자나 조건으로 정하지 않아 위반을 판정할 신호가 없다. 기록을 마친 이벤트의 보존은 NVME-LGB-001이 계약으로 다룬다

### NVME-LGB-003 최근 이벤트 우선 보고

**When** 로그에 이벤트가 둘 이상 있으면, 컨트롤러는 더 최근에 일어난 이벤트를 로그 데이터의 더 앞에 놓는 것이 권고된다

- **분류:** 데이터 · 권고 · EARS 이벤트
- **근거:** 호스트가 로그의 앞부분만 읽고도 최근 상황을 알 수 있다
- **검증:** 시험: 순서를 아는 이벤트 세 개를 만든 뒤 읽은 로그에서 마지막에 만든 이벤트가 가장 앞에 나온다
- **출처:** S5.14.1.13-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `LOG.PEL_Idx + 1 < LOG.PEL_Num` | `LOG.PEL_OrderCur > LOG.PEL_OrderNext` | 증명됨 |

### NVME-LGB-004 수명 동안 넘치지 않는 이벤트 로그 크기

**Where** Persistent Event Log를 지원하는 경우, NVM 서브시스템은 지원하는 최대 이벤트 수와 최대 로그 크기를 사용 수명 동안 쌓일 이벤트 수와 크기보다 크게 정하는 것이 권고된다

- **분류:** 제약 · 권고 · EARS 선택 기능
- **근거:** 한계에 이르면 이전 이벤트를 지워야 한다
- **검증:** 분석: 수명 시험의 이벤트 발생률로 계산한 수명 동안의 이벤트 수와 로그 크기가 지원 최대 이벤트 수와 PELS의 값보다 작다
- **출처:** S5.14.1.13-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.LPA_PersistentEvent` | `Life.PelSize < IDC.PELS and Life.PelEvents < Impl.PelMaxEvents` | 증명됨 |

### NVME-LGB-005 필수 이벤트의 지원

**Where** Persistent Event Log를 지원하는 경우, 컨트롤러는 Firmware Commit, Timestamp Change, Power-on or Reset, NVM Subsystem Hardware Error 이벤트를 지원하고 Supported Events Bitmap의 비트 2~5를 1로 보고해야 한다

- **분류:** 기능 · 필수 · EARS 선택 기능
- **근거:** 모든 구현에서 고장 분석에 쓸 최소한의 이벤트를 얻을 수 있다
- **검증:** 시험: 로그 바이트 511:480의 비트 2~5가 모두 1이다
- **출처:** X5.14.1.13.1-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.LPA_PersistentEvent` | `LOG.PEL_SEB_FwCommit and LOG.PEL_SEB_TimestampChange and LOG.PEL_SEB_PowerOnReset and LOG.PEL_SEB_HwError` | 증명됨 |

### NVME-LGB-006 지원 명령에 따르는 이벤트의 지원

**Where** Persistent Event Log와 함께 Namespace Management, Format NVM, Sanitize 명령 중 하나 이상을 지원하는 경우, 컨트롤러는 지원하는 명령이 시작하는 동작의 Change Namespace, Format NVM Start와 Completion, Sanitize Start와 Completion 이벤트를 지원해야 한다

- **분류:** 기능 · 필수 · EARS 선택 기능
- **근거:** 데이터를 없애는 명령의 이력이 로그에 남는다
- **검증:** 시험: OACS 비트 3이 1이면 비트맵의 비트 6이 1이고 OACS 비트 1이 1이면 비트 7과 8이 1이고 SANICAP 비트 2:0이 0h가 아니면 비트 9와 10이 1이다
- **출처:** X5.14.1.13.1-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.LPA_PersistentEvent and IDC.OACS_NsMgmt` | `LOG.PEL_SEB_ChangeNs` | 증명됨 |
| C2 | `IDC.LPA_PersistentEvent and IDC.OACS_Format` | `LOG.PEL_SEB_FormatStart and LOG.PEL_SEB_FormatDone` | 증명됨 |
| C3 | `IDC.LPA_PersistentEvent and AnySanitizeType` | `LOG.PEL_SEB_SanitizeStart and LOG.PEL_SEB_SanitizeDone` | 증명됨 |

### NVME-LGB-007 PCIe 구현의 SMART 스냅샷 이벤트 지원

**Where** NVMe over PCIe 구현이 Persistent Event Log를 지원하는 경우, 컨트롤러는 SMART / Health Log Snapshot 이벤트를 지원해야 한다

- **분류:** 기능 · 필수 · EARS 선택 기능
- **근거:** Figure 217이 이 이벤트를 PCIe 구현에서 필수로 정한다
- **검증:** 시험: PCIe 장치의 로그 바이트 511:480에서 비트 1이 1이다
- **출처:** X5.14.1.13.1-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.LPA_PersistentEvent and Impl.Transport == 'PCIe'` | `LOG.PEL_SEB_SmartSnapshot` | 증명됨 |

### NVME-LGB-008 지원하는 이벤트의 기록

**Where** 로그와 그 종류의 이벤트를 지원하는 경우, **When** 공급사의 빈도 기준을 넘지 않는 이벤트가 일어나면, 컨트롤러는 이벤트가 일어날 때마다 로그에 항목을 추가해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 빠진 이벤트가 있으면 이력으로 원인을 좁힐 수 없다
- **검증:** 시험: 비트맵이 지원을 알리는 이벤트를 종류마다 두 번씩 간격을 두고 일으키면 TNEV가 종류마다 2 이상 늘고 두 항목이 모두 보인다
- **출처:** S5.14.1.13-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `PEL.Occurs and PelDue` | `LOG.PEL_NewEntries >= 1` | 조건부 증명 |

### NVME-LGB-009 너무 잦은 이벤트의 기록 억제

**If** 같은 이벤트가 공급사의 빈도 기준보다 자주 일어나면, 컨트롤러는 이어지는 같은 이벤트를 로그에 추가하지 않을 수 있다

- **분류:** 기능 · 허용 · EARS 이상 상황
- **근거:** 반복되는 이벤트 하나가 다른 이벤트를 밀어내지 않게 한다
- **검증:** 시험: 같은 PCIe 정정 가능 오류를 짧은 간격으로 1,000번 일으켰을 때 추가된 항목이 1,000개보다 적거나 같다. 두 결과가 모두 합격이다
- **출처:** X5.14.1.13-D

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `PEL.Occurs and PEL.TooFrequent` | `LOG.PEL_NewEntries == 0` 허용 | 증명됨 |

### NVME-LGB-010 여러 컨트롤러에 걸친 이벤트의 단일 기록

**When** 여러 컨트롤러에 영향을 주는 이벤트가 하나 일어나면, NVM 서브시스템은 공급사가 고른 컨트롤러 하나만 이벤트를 기록해 항목이 둘 이상 생기지 않게 하는 것이 권고된다

- **분류:** 기능 · 권고 · EARS 이벤트
- **근거:** 호스트가 리셋 한 번을 여러 번으로 세지 않게 한다
- **검증:** 시험: 컨트롤러가 두 개인 장치에서 NVM Subsystem Reset을 한 번 일으키면 Power-on or Reset 항목이 정확히 하나 는다
- **출처:** S5.14.1.13-06

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `PEL.MultiCtrl` | `LOG.PEL_NewEntries <= 1` | 조건부 증명 |

### NVME-LGB-011 보고 맥락 만들기

**When** Action이 01b인 Persistent Event Log 요청을 성공으로 완료하면, 컨트롤러는 그 시점의 로그 데이터 길이와 보고할 이벤트의 모음을 정하고 두 값을 담은 보고 맥락을 만들어야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 여러 명령으로 나누어 읽는 동안 로그의 크기와 내용이 고정된다
- **검증:** 시험: Action 01b로 읽은 TLL과 TNEV가 그 시점에 저장된 이벤트와 일치하고 이어지는 Action 00b 요청이 성공한다
- **출처:** S5.14.1.13-11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `ReadsPel and cmd.PelAct == 'Establish' and Done` | `LOG.PEL_Ctx and LOG.PEL_Length == PEL.NowLength and LOG.PEL_Set == PEL.NowSet` | 조건부 증명 |

### NVME-LGB-078 보고 맥락의 로그 접근 추적

**When** Action이 01b인 Persistent Event Log 요청으로 보고 맥락을 만들면, 컨트롤러는 로그 데이터에 대한 접근을 그 맥락으로 추적해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 여러 명령으로 나누어 읽는 요청이 같은 맥락의 데이터에 대한 것임을 컨트롤러가 알 수 있다
- **검증:** 분석: 설계 문서에서 보고 맥락이 로그 데이터의 접근을 기록하는 정보를 갖고 Action 00b 요청을 처리할 때마다 그 정보가 갱신됨을 보인다
- **출처:** S5.14.1.13-11

**계약 없음 (증명 대상 아님):** 추적할 내용과 형식을 규격이 정하지 않고 추적한 결과를 알리는 필드나 상태 코드도 없어 밖에서 위반을 판정할 신호가 없다

### NVME-LGB-012 이미 있는 보고 맥락의 재생성 거부

**While** 보고 맥락이 이미 있는 동안, **If** Action이 01b인 Persistent Event Log 요청을 받으면, 컨트롤러는 명령을 `SequenceError` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 다른 소프트웨어가 읽고 있는 맥락을 바꾸지 않는다
- **검증:** 시험: Action 01b를 두 번 이어 보내면 두 번째 명령이 0h/0Ch로 끝나고 첫 맥락의 데이터를 계속 읽을 수 있다
- **출처:** S5.14.1.13-13

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `ReadsPel and cmd.PelAct == 'Establish' and pre(LOG.PEL_Ctx)` | `cqe.status`로 `SequenceError` 보고 | 조건부 증명 |

### NVME-LGB-013 보고 맥락 없는 읽기의 거부

**While** 보고 맥락이 없는 동안, **If** Action이 00b인 Persistent Event Log 요청을 받으면, 컨트롤러는 명령을 `SequenceError` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 맥락이 없으면 돌려줄 데이터의 범위가 정해지지 않는다
- **검증:** 시험: 맥락을 해제한 직후 보낸 Action 00b 명령이 0h/0Ch로 끝난다
- **출처:** S5.14.1.13-10

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `ReadsPel and cmd.PelAct == 'Read' and not pre(LOG.PEL_Ctx)` | `cqe.status`로 `SequenceError` 보고 | 조건부 증명 |

### NVME-LGB-014 이벤트 로그의 읽기 시작 위치

**When** Action이 00b나 01b이고 `cmd.LPO`가 4바이트의 배수인 Persistent Event Log 요청을 성공으로 완료하면, 컨트롤러는 로그 데이터를 `cmd.LPO`가 가리키는 위치부터 돌려주어야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 호스트가 큰 로그를 여러 명령으로 이어 붙일 수 있다
- **검증:** 시험: Action 01b에 오프셋 512를 지정해 읽은 데이터가 같은 맥락에서 오프셋 0부터 읽은 데이터의 바이트 512 이후와 같다
- **출처:** S5.14.1.13-12, X5.14.1.13-C

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `ReadsPel and cmd.PelAct in {'Read','Establish'} and cmd.LPO % 4 == 0 and Done` | `LOG.StartOffset == cmd.LPO` | 증명됨 |

### NVME-LGB-015 보고 맥락의 해제

**When** Action이 10b인 Persistent Event Log 요청을 성공으로 완료하면, 컨트롤러는 보고 맥락이 있으면 해제하고 맥락이 없는 상태로 끝나야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 맥락에 쓰인 자원을 돌려받고 새 이벤트를 담은 맥락을 만들 수 있게 한다
- **검증:** 시험: Action 10b 뒤에 보낸 Action 01b가 성공하고 맥락이 없을 때 보낸 Action 10b도 성공한다
- **출처:** S5.14.1.13-14

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `ReadsPel and cmd.PelAct == 'Release' and Done` | `not LOG.PEL_Ctx` | 조건부 증명 |

### NVME-LGB-016 보고 맥락의 유지 기간

**While** 맥락 해제 요청, NVM Subsystem Reset, Controller Level Reset이 없고 로그 데이터를 모두 가져가는 데 필요한 시간이 지나지 않은 동안, 컨트롤러는 만들어진 보고 맥락을 유지하는 것이 권고된다

- **분류:** 신뢰성 · 권고 · EARS 상태
- **근거:** 호스트가 로그 전체를 읽기 전에 맥락이 사라지면 처음부터 다시 읽어야 한다
- **검증:** 시험: 지원하는 최대 크기까지 이벤트를 쌓은 뒤 맥락을 만들고 4KiB씩 끝까지 읽는 동안 I/O 부하를 주어도 모든 Action 00b 명령이 성공한다
- **출처:** S5.14.1.13-07

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(LOG.PEL_Ctx) and not (ReadsPel and cmd.PelAct == 'Release') and not AnyReset and PEL.CtxAge <= PEL.CtxReadTime` | `LOG.PEL_Ctx` | 조건부 증명 |

### NVME-LGB-017 맥락이 있는 동안 일어난 이벤트

**While** 보고 맥락이 유지되는 동안, **When** 기록해야 하는 이벤트가 새로 일어나면, 컨트롤러는 맥락이 보고하는 길이와 이벤트의 모음은 그대로 두고 새 이벤트를 로그에 추가해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 나누어 읽는 데이터가 도중에 바뀌지 않으면서 이벤트도 잃지 않는다
- **검증:** 시험: 맥락을 만든 뒤 Timestamp를 바꾸면 그 맥락의 TNEV와 데이터가 그대로이고 해제한 뒤 새로 만든 맥락에는 Timestamp Change 이벤트가 있다
- **출처:** S5.14.1.13-08

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(LOG.PEL_Ctx) and LOG.PEL_Ctx and PEL.Occurs and PelDue` | `stable(LOG.PEL_Length) and stable(LOG.PEL_Set) and LOG.PEL_NewEntries >= 1` | 조건부 증명 |

### NVME-LGB-018 로그 머리글의 시각

**When** Action이 01b인 Persistent Event Log 요청을 성공으로 완료하면, 컨트롤러는 로그 머리글의 Timestamp에 보고 맥락을 만든 시각을 Timestamp 기능의 형식으로 넣어야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 이벤트의 시각과 비교해 얼마나 지난 이벤트인지 계산할 수 있다
- **검증:** 시험: 바이트 27:20의 시각이 맥락을 만들기 직전과 직후에 Get Features로 읽은 두 시각 사이에 있다
- **출처:** X5.14.1.13-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `ReadsPel and cmd.PelAct == 'Establish' and Done` | `LOG.PEL_Timestamp == PEL.NowTime` | 조건부 증명 |

### NVME-LGB-019 맥락이 유지되는 동안의 머리글 시각

**While** 보고 맥락이 유지되는 동안, 컨트롤러는 로그 머리글의 Timestamp를 바꾸지 않아야 한다

- **분류:** 데이터 · 필수 · EARS 상태
- **근거:** 이 필드는 읽은 시각이 아니라 맥락을 만든 시각이다
- **검증:** 시험: 맥락을 만들고 10초 뒤 Action 00b로 다시 읽은 바이트 27:20이 처음과 같다
- **출처:** X5.14.1.13-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(LOG.PEL_Ctx) and LOG.PEL_Ctx` | `stable(LOG.PEL_Timestamp)` | 조건부 증명 |

### NVME-LGB-020 Persistent Event Log의 식별자와 개정 번호

컨트롤러는 `LOG.PEL_LID`를 0Dh로, `LOG.PEL_Rev`를 01h로 설정해야 한다

- **분류:** 데이터 · 필수 · EARS 상시
- **근거:** 저장된 로그 파일만 보고도 종류와 구조를 알 수 있다
- **검증:** 시험: 로그의 바이트 0이 0Dh이고 바이트 16이 01h이다
- **출처:** S5.14.1.13-15, X5.14.1.13-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `LOG.PEL_LID == 0x0D and LOG.PEL_Rev == 1` | 증명됨 |

### NVME-LGB-021 이름이 없는 NVM 서브시스템의 SUBNQN

**If** Identify Controller의 NVM Subsystem NVMe Qualified Name을 지원하지 않으면, 컨트롤러는 로그 머리글의 SUBNQN 필드 전체를 0h로 지워야 한다

- **분류:** 데이터 · 필수 · EARS 이상 상황
- **근거:** 호스트가 쓰레기 값을 이름으로 읽지 않게 한다
- **검증:** 시험: Identify Controller의 바이트 1023:768이 모두 0h인 장치에서 로그의 바이트 371:116도 모두 0h이다
- **출처:** S5.14.1.13-16

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.SUBNQN_Length == 0` | `LOG.PEL_SUBNQN_Used == 0` | 증명됨 |

### NVME-LGB-022 공급사 고유 정보의 위치 계산

**When** 이벤트의 Vendor Specific Information 필드를 읽으면, 호스트는 필드의 시작 위치를 그 이벤트의 Event Header Length에 3을 더해 계산하는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 이벤트
- **근거:** 머리글이 길어진 이후 규격의 이벤트도 읽을 수 있다
- **검증:** 시험: Event Header Length를 21에서 29로 바꾼 시험 데이터에서 도구가 공급사 고유 정보를 바이트 24 대신 32부터 읽는다
- **출처:** S5.14.1.13-17

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Host.PelReadsVsi` | `Host.PelVsiOffset == pre(LOG.PEL_EHL) + 3` | 증명됨 |

### NVME-LGB-023 없는 공급사 고유 정보의 길이

**If** 이벤트에 Vendor Specific Information이 없으면, 컨트롤러는 그 이벤트의 `LOG.PEL_VSIL`을 0h로 지워야 한다

- **분류:** 데이터 · 필수 · EARS 이상 상황
- **근거:** 호스트가 이벤트 데이터의 시작 위치를 이 길이로 계산한다
- **검증:** 시험: 공급사 고유 정보가 없는 이벤트의 바이트 21:20이 0h이고 머리글 바로 뒤에 이벤트 데이터가 있다
- **출처:** S5.14.1.13-18

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not PEL.HasVsi` | `LOG.PEL_VSIL == 0` | 증명됨 |

### NVME-LGB-024 이벤트 종류의 코드

**When** 이벤트를 로그에 기록하면, 컨트롤러는 `LOG.PEL_EvType`을 `PelKind`의 설명에 적힌 그 종류의 코드(01h~0Dh, 공급사 고유 이벤트 DEh, TCG 이벤트 DFh)로 설정해야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 호스트가 이 코드로 이벤트 데이터의 구조를 고른다
- **검증:** 시험: SMART 스냅샷 01h, Firmware Commit 02h, Timestamp Change 03h, Power-on or Reset 04h, Hardware Error 05h, Change Namespace 06h, Format 시작 07h와 완료 08h, Sanitize 시작 09h와 완료 0Ah, Set Feature 0Bh, Telemetry 0Ch, Thermal 0Dh의 바이트 0이 각각 맞다
- **출처:** S5.14.1.13.1.1-02, S5.14.1.13.1.2-02, S5.14.1.13.1.3-01, S5.14.1.13.1.4-02, S5.14.1.13.1.5-02, S5.14.1.13.1.6-01, S5.14.1.13.1.7-02, S5.14.1.13.1.8-02, S5.14.1.13.1.9-02, S5.14.1.13.1.10-02, S5.14.1.13.1.11-01, S5.14.1.13.1.12-01, S5.14.1.13.1.13-02, S5.14.1.13.1.14-03, S5.14.1.13.1.15-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `PEL.Kind == 'SmartSnapshot'` | `LOG.PEL_EvType == 0x01` | 증명됨 |
| C2 | `PEL.Kind == 'FwCommit'` | `LOG.PEL_EvType == 0x02` | 증명됨 |
| C3 | `PEL.Kind == 'TimestampChange'` | `LOG.PEL_EvType == 0x03` | 증명됨 |
| C4 | `PEL.Kind == 'PowerOnReset'` | `LOG.PEL_EvType == 0x04` | 증명됨 |
| C5 | `PEL.Kind == 'HwError'` | `LOG.PEL_EvType == 0x05` | 증명됨 |
| C6 | `PEL.Kind == 'ChangeNs'` | `LOG.PEL_EvType == 0x06` | 증명됨 |
| C7 | `PEL.Kind == 'FormatStart'` | `LOG.PEL_EvType == 0x07` | 증명됨 |
| C8 | `PEL.Kind == 'FormatDone'` | `LOG.PEL_EvType == 0x08` | 증명됨 |
| C9 | `PEL.Kind == 'SanitizeStart'` | `LOG.PEL_EvType == 0x09` | 증명됨 |
| C10 | `PEL.Kind == 'SanitizeDone'` | `LOG.PEL_EvType == 0x0A` | 증명됨 |
| C11 | `PEL.Kind == 'SetFeature'` | `LOG.PEL_EvType == 0x0B` | 증명됨 |
| C12 | `PEL.Kind == 'TelemetryCreate'` | `LOG.PEL_EvType == 0x0C` | 증명됨 |
| C13 | `PEL.Kind == 'Thermal'` | `LOG.PEL_EvType == 0x0D` | 증명됨 |
| C14 | `PEL.Kind == 'Vendor'` | `LOG.PEL_EvType == 0xDE` | 증명됨 |
| C15 | `PEL.Kind == 'TCG'` | `LOG.PEL_EvType == 0xDF` | 증명됨 |

### NVME-LGB-025 이벤트 구조의 개정 번호

**When** TCG Defined 이벤트가 아닌 이벤트를 로그에 기록하면, 컨트롤러는 `LOG.PEL_EvRev`를 01h로 설정해야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 호스트가 이후 규격에서 바뀐 이벤트 구조와 구별할 수 있다. TCG Defined 이벤트의 값은 TCG에 예약되어 있다
- **검증:** 시험: Event Type이 DFh가 아닌 모든 이벤트의 바이트 1이 01h이다
- **출처:** S5.14.1.13.1.1-02, S5.14.1.13.1.2-02, S5.14.1.13.1.3-01, S5.14.1.13.1.4-02, S5.14.1.13.1.5-02, S5.14.1.13.1.6-01, S5.14.1.13.1.7-02, S5.14.1.13.1.8-02, S5.14.1.13.1.9-02, S5.14.1.13.1.10-02, S5.14.1.13.1.11-01, S5.14.1.13.1.12-01, S5.14.1.13.1.13-02, S5.14.1.13.1.14-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `PEL.Kind != 'TCG'` | `LOG.PEL_EvRev == 1` | 증명됨 |

### NVME-LGB-026 SMART 스냅샷 이벤트의 주기

**Where** Persistent Event Log와 SMART 스냅샷 이벤트를 지원하는 경우, NVM 서브시스템은 가상화 관리를 지원하지 않으면 모든 컨트롤러마다, 지원하면 모든 주 컨트롤러마다 전원 인가 시간 24시간 안에 한 번 이상 SMART 스냅샷 이벤트를 만들어야 한다

- **분류:** 성능 · 필수 · EARS 선택 기능
- **근거:** 고장 전의 건강 상태 변화를 하루 단위로 되짚을 수 있다
- **검증:** 시험: 전원을 72시간 켠 장치에서 대상 컨트롤러마다 이웃한 두 스냅샷 이벤트의 전원 인가 시간 차이가 24시간 이하이다
- **출처:** S5.14.1.13.1.1-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.LPA_PersistentEvent and LOG.PEL_SEB_SmartSnapshot and (not IDC.OACS_Virt or PEL.CtrlIsPrimary)` | `LOG.PEL_SnapshotAge <= 86400` | 증명됨 |

### NVME-LGB-027 Firmware Commit 이벤트의 기록

**Where** Persistent Event Log를 지원하는 경우, **When** Firmware Commit 명령이 성공이나 실패로 완료되면, 컨트롤러는 공급사의 빈도 기준을 넘지 않는 한 Firmware Commit 이벤트를 기록해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 실패한 펌웨어 교체도 고장 분석의 단서이다
- **검증:** 시험: 성공한 명령과 0h/02h로 실패한 명령 각각에 대해 이벤트가 하나씩 늘고 바이트 18과 19가 명령의 상태와 같다
- **출처:** S5.14.1.13.1.2-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'FwCommit' and cqe.status != 'None' and PEL.Kind == 'FwCommit' and PelDue` | `LOG.PEL_NewEntries >= 1` | 조건부 증명 |

### NVME-LGB-028 전원 인가와 리셋 이벤트의 기록

**Where** Persistent Event Log를 지원하는 경우, **When** NVM Subsystem Reset이나 Controller Level Reset이 일어나면, 컨트롤러는 공급사의 빈도 기준을 넘지 않는 한 리셋이 끝날 때 Power-on or Reset 이벤트를 기록해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 다른 이벤트를 리셋 전과 후로 나누어 해석할 수 있다
- **검증:** 시험: 전원 주기와 NSSR 쓰기와 CC.EN을 이용한 Controller Reset을 각각 일으킬 때마다 Event Type 04h 항목이 는다
- **출처:** S5.14.1.13.1.4-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AnyReset and PEL.Kind == 'PowerOnReset' and PelDue` | `LOG.PEL_NewEntries >= 1` | 조건부 증명 |

### NVME-LGB-029 리셋 이벤트의 컨트롤러 목록

**When** Power-on or Reset 이벤트를 기록하면, 컨트롤러는 가상화 관리를 지원하지 않으면 NVM 서브시스템의 모든 컨트롤러의, 지원하면 모든 주 컨트롤러의 Controller Reset Information 서술자를 목록에 넣어야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 컨트롤러 사이의 시각 차이를 맞추어 이벤트 순서를 비교할 수 있다
- **검증:** 시험: 컨트롤러가 두 개인 장치의 목록에 서술자 두 개가 있고 가상화 관리를 지원하는 장치의 목록에 모든 주 컨트롤러가 있다
- **출처:** S5.14.1.13.1.4-03, S5.14.1.13.1.4-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `PEL.Kind == 'PowerOnReset' and LOG.PEL_NewEntries >= 1 and (not IDC.OACS_Virt or PEL.CtrlIsPrimary)` | `LOG.PEL_RstListed` | 조건부 증명 |

### NVME-LGB-030 하드웨어 오류 이벤트의 기록

**Where** Persistent Event Log를 지원하는 경우, **When** 공급사의 빈도 기준을 넘지 않고 NVM 서브시스템이 지원하는 하드웨어 오류가 감지되면, 컨트롤러는 감지된 오류마다 NVM Subsystem Hardware Error 이벤트를 기록해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 명령 하나와 관련되지 않은 하드웨어 오류는 다른 로그에 남지 않는다
- **검증:** 시험: 지원 목록에 있는 오류 코드를 하나씩 일으키면 코드마다 Event Type 05h 항목이 하나 이상 는다
- **출처:** S5.14.1.13.1.5-01, S5.14.1.13.1.5-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `HwErrLogged` | `LOG.PEL_NewEntries >= 1` | 조건부 증명 |

### NVME-LGB-031 얻을 수 없는 하드웨어 오류 정보

**If** 하드웨어 오류 이벤트의 필드가 보고할 정보를 얻을 수 없고 이벤트 코드의 설명이 다른 값을 정하지 않으면, 컨트롤러는 그 필드를 0h로 설정해야 한다

- **분류:** 데이터 · 필수 · EARS 이상 상황
- **근거:** 호스트가 이전 값이나 임의의 값을 실제 정보로 읽지 않게 한다
- **검증:** 시험: PCIe AER을 구현하지 않은 장치의 PCIe 오류 이벤트에서 AER 관련 정보가 0h이거나 보고되지 않는다
- **출처:** S5.14.1.13.1.5-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not HwErr.FieldAvailable and not HwErr.FieldException` | `LOG.PEL_HwErrField == 0` | 증명됨 |

### NVME-LGB-032 하드웨어 오류 이벤트의 추가 정보

**When** 코드가 04h, 06h, 08h, 0Ah인 하드웨어 오류 이벤트를 기록하면, 컨트롤러는 Additional Hardware Error Information에 이벤트 시점의 PCI Express Link Status 레지스터(04h), SMART Critical Warning(06h), SMART Unsafe Shutdowns(08h), 완료 큐 항목(0Ah)의 값을 코드에 맞게 넣어야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 오류가 생긴 순간의 상태는 이벤트를 기록할 때 저장하지 않으면 다시 얻을 수 없다
- **검증:** 시험: Link 속도 변경, 온도 경고, 비정상 셧다운, 읽기 데이터 무결성 오류를 각각 일으키고 이벤트의 바이트 4부터를 그 시점에 따로 읽은 레지스터, 로그 02h, 완료 큐 항목과 비교하면 같다
- **출처:** S5.14.1.13.1.5-05, S5.14.1.13.1.5-06, S5.14.1.13.1.5-08, S5.14.1.13.1.5-09

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `HwErrLogged and HwErr.Code == 'LinkStatus'` | `LOG.PEL_HwErrInfo == HwErr.LinkStatus` | 증명됨 |
| C2 | `HwErrLogged and HwErr.Code == 'SmartWarning'` | `LOG.PEL_HwErrInfo == SmartWarningByte` | 증명됨 |
| C3 | `HwErrLogged and HwErr.Code == 'UnsafeShutdown'` | `LOG.PEL_HwErrInfo == LOG.Smart_UnsafeShutdowns` | 증명됨 |
| C4 | `HwErrLogged and HwErr.Code == 'DataIntegrity'` | `LOG.PEL_HwErrInfo == HwErr.CqeBytes` | 증명됨 |

### NVME-LGB-033 Endurance Group 경고 이벤트의 추가 정보

**When** 코드가 07h인 하드웨어 오류 이벤트를 기록하면, 컨트롤러는 Additional Hardware Error Information을 4바이트로 하고 바이트 3:2에 경고가 생긴 Endurance Group의 식별자를 넣고, 그 그룹이 살펴보는 그룹(`EG.Observed`)이면 바이트 0에 이벤트 시점의 그 그룹의 Critical Warning을 넣어야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 호스트가 어느 그룹에 어떤 경고가 생겼는지 로그 09h를 읽지 않고도 안다
- **검증:** 시험: 그룹 3의 여분 용량 경고를 일으키면 이벤트의 추가 정보가 4바이트이고 바이트 0이 01h이고 바이트 3:2가 0003h이다
- **출처:** S5.14.1.13.1.5-07, X5.14.1.13.1.5-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `HwErrLogged and HwErr.Code == 'GroupWarning'` | `LOG.PEL_HwErrInfoLen == 4 and LOG.PEL_HwErrInfo // 65536 == HwErr.GroupId and implies(HwErr.GroupId == EG.Observed, LOG.PEL_HwErrInfo % 256 == GroupWarningByte)` | 증명됨 |

### NVME-LGB-034 ANA를 지원하지 않는 네임스페이스 변경 이벤트

**Where** ANA 보고를 지원하지 않는 경우, 컨트롤러는 Change Namespace 이벤트의 ANAGRPID를 0h로 지워야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 0h가 속한 ANA Group이 없음을 뜻한다
- **검증:** 시험: CMIC 비트 3이 0인 장치에서 네임스페이스를 만들고 지우면 두 이벤트의 바이트 39:36이 0h이다
- **출처:** S5.14.1.13.1.6-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not IDC.CMIC_ANA` | `LOG.PEL_Ns_ANAGRPID == 0` | 증명됨 |

### NVME-LGB-035 Format 시작 이벤트의 기록 시점

**Where** Persistent Event Log를 지원하고 그 로그가 Format NVM Start 이벤트를 지원한다고 보고하는 경우, **When** Format NVM 명령의 파라미터가 모든 검사를 통과하면, 컨트롤러는 공급사의 빈도 기준을 넘지 않는 한 NVM의 내용을 바꾸기 전에, 내용을 바꾸지 못하고 끝나는 명령이면 명령을 완료하기 전에 Format NVM Start 이벤트를 기록해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 포맷 도중 전원이 꺼져도 데이터가 사라진 이유가 로그에 남는다
- **검증:** 시험: 포맷을 시작하고 바로 전원을 끊은 뒤 읽은 로그와 검사를 통과한 뒤 매체를 바꾸기 전에 실패를 주입한 로그에 모두 Event Type 07h 항목이 있다
- **출처:** S5.14.1.13.1.7-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Fmt.ModifiesMedia and PEL.Kind == 'FormatStart' and PelDue` | `pre(LOG.PEL_FmtStartMade)` | 증명됨 |
| C2 | `cmd.op == 'FormatNVM' and Fmt.ParamsValid and cqe.status != 'None' and PEL.Kind == 'FormatStart' and PelDue` | `LOG.PEL_FmtStartMade` | 증명됨 |

### NVME-LGB-036 검사에 실패한 Format의 시작 이벤트

**If** Format NVM 명령의 파라미터가 검사를 통과하지 못하면, 컨트롤러는 그 명령의 Format NVM Start 이벤트를 새로 기록하지 않아야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 시작하지 않은 포맷이 데이터 손실의 원인으로 보이지 않게 한다
- **검증:** 시험: 지원하지 않는 LBAF를 지정한 Format NVM이 오류로 끝난 뒤 Event Type 07h 항목의 수가 그대로이다
- **출처:** S5.14.1.13.1.7-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'FormatNVM' and not Fmt.ParamsValid` | `not rise(LOG.PEL_FmtStartMade)` | 증명됨 |

### NVME-LGB-037 Format 완료 이벤트의 기록

**Where** Persistent Event Log를 지원하는 경우, **When** NVM의 내용을 바꾼 Format NVM 명령이 완료되면, 컨트롤러는 공급사의 빈도 기준을 넘지 않는 한 Format NVM Completion 이벤트를 기록해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 시작 이벤트와 짝을 지어 포맷이 끝까지 되었는지 알 수 있다
- **검증:** 시험: 성공한 포맷과 도중에 실패한 포맷 뒤에 Event Type 08h 항목이 각각 하나 는다
- **출처:** S5.14.1.13.1.8-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'FormatNVM' and cqe.status != 'None' and Fmt.Modified and PEL.Kind == 'FormatDone' and PelDue` | `LOG.PEL_NewEntries >= 1` | 조건부 증명 |

### NVME-LGB-038 모든 네임스페이스 포맷의 진행 표시

**When** 모든 네임스페이스를 대상으로 한 Format NVM 명령이 성공이나 실패로 완료되어 Format NVM Completion 이벤트를 기록하면, 컨트롤러는 `LOG.PEL_Fmt_Progress`를 0h로 지워야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 네임스페이스마다 다른 진행률을 값 하나로 나타낼 수 없다
- **검증:** 시험: NSID FFFFFFFFh로 포맷한 이벤트의 이벤트 데이터 바이트 4가 0h이다
- **출처:** S5.14.1.13.1.8-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Fmt.AllNs and PEL.Kind == 'FormatDone' and LOG.PEL_NewEntries >= 1` | `LOG.PEL_Fmt_Progress == 0` | 조건부 증명 |

### NVME-LGB-039 끝나지 않은 포맷의 오류 표시

**When** `LOG.PEL_Fmt_Incomplete`가 1이면, 컨트롤러는 `LOG.PEL_Fmt_Error`도 1로 설정해야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** LBA를 바꾸고 끝나지 않은 포맷은 반드시 실패한 포맷이다
- **검증:** 시험: 포맷 도중 오류를 일으킨 이벤트의 이벤트 데이터 바이트 5에서 비트 1과 비트 0이 모두 1이다
- **출처:** S5.14.1.13.1.8-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `LOG.PEL_Fmt_Incomplete` | `LOG.PEL_Fmt_Error` | 증명됨 |

### NVME-LGB-040 완료 항목이 없는 포맷의 상태 필드

**If** Format NVM 명령의 완료 큐 항목이 게시되지 않았으면, 컨트롤러는 `LOG.PEL_Fmt_Status`를 0h로 지워야 한다

- **분류:** 데이터 · 필수 · EARS 이상 상황
- **근거:** 리셋으로 끝난 포맷에는 보고된 상태가 없다
- **검증:** 시험: 포맷 도중 전원 주기를 일으킨 이벤트의 이벤트 데이터 바이트 11:8이 0h이다
- **출처:** S5.14.1.13.1.8-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not Fmt.CqePosted` | `LOG.PEL_Fmt_Status == 0` | 증명됨 |

### NVME-LGB-041 Sanitize 시작 이벤트의 기록

**Where** Persistent Event Log를 지원하는 경우, **When** Sanitize Status 로그의 상태가 진행 중으로 바뀌어 작업이 시작되면, 컨트롤러는 공급사의 빈도 기준을 넘지 않는 한 Sanitize Start 이벤트를 기록해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 모든 사용자 데이터를 없애는 작업의 이력이 남는다
- **검증:** 시험: Block Erase 작업을 시작한 직후 Event Type 09h 항목이 하나 늘고 이벤트 데이터 바이트 7:4가 명령의 CDW10과 같다
- **출처:** S5.14.1.13.1.9-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(LOG.San_SSTAT) != 'InProgress' and LOG.San_SSTAT == 'InProgress' and PEL.Kind == 'SanitizeStart' and PelDue` | `LOG.PEL_NewEntries >= 1` | 조건부 증명 |

### NVME-LGB-042 Sanitize 완료 이벤트의 기록

**Where** Persistent Event Log를 지원하는 경우, **When** Sanitize Status 로그의 상태가 진행 중에서 다른 상태로 바뀌어 작업이 끝나면, 컨트롤러는 공급사의 빈도 기준을 넘지 않는 한 성공과 실패 모두 Sanitize Completion 이벤트를 기록해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 사용자 데이터가 실제로 지워졌는지 이력으로 확인할 수 있다
- **검증:** 시험: 성공한 작업과 실패한 작업 각각에 대해 Event Type 0Ah 항목이 하나 늘고 이벤트 데이터 바이트 3:2가 SSTAT와 같다
- **출처:** S5.14.1.13.1.10-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(LOG.San_SSTAT) == 'InProgress' and LOG.San_SSTAT != 'InProgress' and PEL.Kind == 'SanitizeDone' and PelDue` | `LOG.PEL_NewEntries >= 1` | 조건부 증명 |

### NVME-LGB-043 기능 설정 변경 이벤트의 기록

**Where** Persistent Event Log와 Set Feature 이벤트와 그 기능의 기록을 지원하는 경우, **When** 명령의 대상(`FvTargeted`)인 기능의 현재 값을 다른 값으로 바꾸거나 `cmd.SV`가 1이어서 저장 값을 다른 값으로 바꾸는 Set Features 명령이 성공으로 완료되면, 컨트롤러는 공급사의 빈도 기준을 넘지 않는 한 Set Feature 이벤트를 기록해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 성능이나 동작이 바뀐 시점을 설정 변경과 견줄 수 있다
- **검증:** 시험: 기록을 지원하는 기능의 현재 값을 바꾸면 Event Type 0Bh 항목이 하나 늘고 현재 값과 같은 값을 SV 1로 지정하여 저장 값만 바꾸어도 하나 는다. 현재 값과 저장 값이 모두 같은 값을 다시 설정한 경우의 기록 여부는 검사하지 않는다
- **출처:** S5.14.1.13.1.11-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SetsWatched and Done and FV.Logged and FvTargeted and (SfApplied != pre(FV.Current) or (cmd.SV and SfApplied != pre(FV.Saved))) and PEL.Kind == 'SetFeature' and PelDue` | `LOG.PEL_NewEntries >= 1` | 조건부 증명 |

### NVME-LGB-044 Set Feature 이벤트에 담는 Command Dword

**When** Set Feature 이벤트를 기록하면, 컨트롤러는 Command Dword 10부터 명령에서 예약되지 않은 마지막 Command Dword까지의 값을 명령과 같게 담고 담은 수인 `LOG.PEL_SF_DwordCount`를 1~6 사이의 값으로 설정해야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 일부가 빠지거나 다르면 바뀐 설정 값을 되살릴 수 없다
- **검증:** 시험: Command Dword 11과 12를 쓰는 기능의 이벤트에서 Dword Count가 3 이상 6 이하이고 담긴 값이 명령의 Command Dword 10~12와 같다
- **출처:** S5.14.1.13.1.11-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `PEL.Kind == 'SetFeature' and LOG.PEL_NewEntries >= 1` | `LOG.PEL_SF_DwordCount >= PEL.SfLastDword - 9 and LOG.PEL_SF_DwordCount <= 6` | 조건부 증명 |
| C2 | `PEL.Kind == 'SetFeature' and LOG.PEL_NewEntries >= 1 and PEL.SfIdx <= PEL.SfLastDword` | `LOG.PEL_SF_Dword == PEL.SfCmdDword` | 조건부 증명 |

### NVME-LGB-045 온도 초과 이벤트의 기록

**Where** Persistent Event Log와 Thermal Excursion 이벤트를 지원하는 경우, **When** Composite Temperature가 보고된 WCTEMP나 CCTEMP보다 낮은 값에서 그 임계값 이상으로 오르면, 컨트롤러는 그 임계값에 대한 공급사의 빈도 기준을 넘지 않는 한 Thermal Excursion 이벤트를 기록해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 과열이 고장의 원인인지 이력으로 판단할 수 있다
- **검증:** 시험: WCTEMP보다 1K 낮은 온도에서 WCTEMP로 올리면 Threshold가 1h인 이벤트가, CCTEMP로 올리면 2h인 이벤트가 하나씩 는다
- **출처:** S5.14.1.13.1.13-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.WCTEMP != 0 and pre(Temp.Composite) < IDC.WCTEMP and Temp.Composite >= IDC.WCTEMP and PEL.Kind == 'Thermal' and PelDue` | `LOG.PEL_NewEntries >= 1` | 조건부 증명 |
| C2 | `IDC.CCTEMP != 0 and pre(Temp.Composite) < IDC.CCTEMP and Temp.Composite >= IDC.CCTEMP and PEL.Kind == 'Thermal' and PelDue` | `LOG.PEL_NewEntries >= 1` | 조건부 증명 |

### NVME-LGB-046 UUID Index로 고른 공급사 고유 이벤트

**When** UUID Index가 0이 아닌 Persistent Event Log 요청으로 로그 데이터를 돌려주면, 컨트롤러는 그 UUID Index가 가리키는 공급사와 NVM 서브시스템 제조사가 정의한 공급사 고유 이벤트 가운데 맥락을 만들기 전에 저장된 것을 모두 로그 데이터에 넣어야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 호스트가 고른 공급사의 이벤트를 제조사의 이벤트와 함께 볼 수 있다
- **검증:** 시험: 공급사 A와 제조사의 이벤트가 저장된 장치에 A의 UUID Index를 지정해 읽으면 두 이벤트가 모두 나온다
- **출처:** S5.14.1.13.1.14-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `ReadsPel and Done and (cmd.PelAct == 'Establish' or (cmd.PelAct == 'Read' and PEL.EvBeforeCtx)) and cmd.UIDX != 0 and PEL.EvVendor in {'Selected','Manufacturer'} and pre(LOG.PEL_EvStored)` | `LOG.PEL_EvReported` | 증명됨 |

### NVME-LGB-047 같은 유형의 공급사 고유 이벤트 코드

**When** 두 공급사 고유 이벤트가 같은 유형의 이벤트를 나타내면, 컨트롤러는 두 이벤트의 Vendor Specific Event Code를 같은 값으로 보고하는 것이 권고된다

- **분류:** 데이터 · 권고 · EARS 이벤트
- **근거:** 분석 도구가 코드로 같은 이벤트의 횟수를 셀 수 있다
- **검증:** 시험: 같은 공급사 고유 이벤트를 두 번 일으키면 두 항목의 서술자 바이트 1:0이 같다
- **출처:** S5.14.1.13.1.14-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `PEL.VsSameType` | `LOG.PEL_Vs_CodeA == LOG.PEL_Vs_CodeB` | 증명됨 |

### NVME-LGB-048 코드가 같은 공급사 고유 이벤트의 이름

**When** 코드가 같은 두 공급사 고유 이벤트가 모두 Event Name 서술자를 가지면, 컨트롤러는 두 서술자의 이름을 같은 문자열로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 코드 하나가 이름 하나를 가리켜야 분석 도구가 이름을 사전처럼 쓸 수 있다
- **검증:** 시험: 로그의 모든 공급사 고유 이벤트를 코드별로 모으면 코드마다 이름이 하나뿐이다
- **출처:** S5.14.1.13.1.14-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `LOG.PEL_Vs_CodeA == LOG.PEL_Vs_CodeB and LOG.PEL_Vs_NameA != 0 and LOG.PEL_Vs_NameB != 0` | `LOG.PEL_Vs_NameA == LOG.PEL_Vs_NameB` | 증명됨 |

### NVME-LGB-049 Event Name 서술자의 위치

**When** 공급사 고유 이벤트에 Event Name 서술자가 있으면, 컨트롤러는 그 서술자를 이벤트의 첫 번째 Vendor Specific Event Descriptor로 놓아야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 호스트가 나머지 서술자를 해석하기 전에 이벤트의 이름을 안다
- **검증:** 시험: Vendor Specific Event Data Type이 01h인 서술자가 있는 모든 이벤트에서 01h가 첫 서술자에만 나온다
- **출처:** S5.14.1.13.1.14-06

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `LOG.PEL_Vs_NameA != 0` | `LOG.PEL_Vs_NamePos == 0` | 증명됨 |

### NVME-LGB-050 연결되지 않은 네임스페이스의 LBA 상태

**If** 네임스페이스가 컨트롤러에 연결되어 있지 않으면, 컨트롤러는 LBA Status Information 로그에 그 네임스페이스의 요소를 넣지 않아야 한다

- **분류:** 데이터 · 필수 · EARS 이상 상황
- **근거:** 호스트가 접근할 수 없는 네임스페이스를 조사하려 하지 않게 한다
- **검증:** 시험: 의심되는 논리 블록이 있는 네임스페이스를 컨트롤러에서 떼어 낸 뒤 읽은 로그에 그 NSID를 담은 요소가 없다
- **출처:** S5.14.1.14-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not LbaSt.NsAttached` | `not LOG.LbaSt_HasElement` | 증명됨 |

### NVME-LGB-051 로그가 가리키는 LBA 범위의 조사

**When** 범위 서술자가 있는 네임스페이스 요소의 조사를 마치면, 호스트는 그 요소의 모든 범위 서술자를 Get LBA Status 명령으로 조사한 상태인 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 이벤트
- **근거:** 조사하지 않은 범위의 손상된 데이터는 다른 사본에서 복구할 기회를 놓친다
- **검증:** 시험: 범위 서술자가 3개인 요소를 받은 호스트가 세 범위 모두에 Get LBA Status 명령을 보낸다
- **출처:** S5.14.1.14-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Host.LbaElementDone and pre(LOG.LbaSt_Reported) and pre(LOG.LbaSt_NLRD) != 0xFFFFFFFF and LbaSt.DescIdx < pre(LOG.LbaSt_NLRD)` | `Host.LbaDescScanned` | 증명됨 |

### NVME-LGB-052 위치 정보가 없는 네임스페이스의 전체 조사

**When** NLRD가 FFFFFFFFh인 네임스페이스 요소의 조사를 마치면, 호스트는 그 네임스페이스의 모든 LBA를 조사한 상태인 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 이벤트
- **근거:** FFFFFFFFh는 의심되는 블록이 있지만 위치를 모른다는 뜻이다
- **검증:** 시험: NLRD가 FFFFFFFFh인 요소를 받은 호스트의 Get LBA Status 명령들이 LBA 0부터 NSZE-1까지를 빈틈없이 덮는다
- **출처:** S5.14.1.14-08

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Host.LbaElementDone and pre(LOG.LbaSt_Reported) and pre(LOG.LbaSt_NLRD) == 0xFFFFFFFF` | `Host.LbaWholeNsScanned` | 증명됨 |

### NVME-LGB-053 권장 조사 방법의 사용

**When** 로그의 네임스페이스 요소에 있는 범위를 조사하려고 Get LBA Status 명령을 보내면, 호스트는 `cmd.ATYPE`을 그 요소의 `LOG.LbaSt_RATYPE`과 같은 값으로 설정하는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 이벤트
- **근거:** 컨트롤러가 의심되는 블록을 찾을 수 있는 방법을 이 값으로 알려 준다
- **검증:** 시험: RATYPE이 10h인 요소와 11h인 요소를 받은 호스트가 보내는 명령의 ATYPE이 각각 10h와 11h이다
- **출처:** S5.14.1.14-09, S5.14.1.14-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'GetLbaStatus' and Host.LbaFromLog` | `cmd.ATYPE == pre(LOG.LbaSt_RATYPE)` | 증명됨 |

### NVME-LGB-054 다시 쓴 논리 블록의 읽기

**When** 복구 불가 가능 논리 블록에 호스트가 복구한 데이터를 다시 써서 성공한 뒤 그 블록을 읽으면, 컨트롤러는 복구할 수 없는 읽기 오류 없이 데이터를 돌려주는 것이 권고된다

- **분류:** 신뢰성 · 권고 · EARS 이벤트
- **근거:** 다시 써도 오류가 남으면 호스트가 데이터를 복구할 방법이 없다
- **검증:** 시험: 읽기 오류를 일으킨 블록에 새 데이터를 쓴 뒤 100번 읽어도 2h/81h가 나오지 않고 새 데이터가 나온다
- **출처:** S5.14.1.14-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `LbaSt.Rewritten` | `not LbaSt.ReadFails` | 증명됨 |

### NVME-LGB-055 알림 뒤의 LBA 상태 로그 전체 읽기

**When** LBA Status Information Alert 이벤트를 받으면, 호스트는 LBA Status Information 로그 전체를 읽을 때까지 `cmd.RAE`가 1인 Get Log Page 명령을 보내는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 이벤트
- **근거:** 이벤트를 해제하면 컨트롤러가 로그를 갱신할 수 있어 나누어 읽는 데이터가 섞인다
- **검증:** 시험: 이벤트를 받은 호스트가 LSLPLEN까지 로그를 빠짐없이 읽고 그 명령이 모두 RAE를 1로 두며 해제하는 명령은 그 뒤에 나온다
- **출처:** S5.14.1.14-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `rise(Host.LsiAlertOpen)` | `Host.LsiReadDue` | 조건부 증명 |
| C2 | `pre(Host.LsiReadDue) and not Host.LbaLogAllRead` | `Host.LsiReadDue` | 조건부 증명 |
| C3 | `ReadsLog and cmd.LID == 'LbaStatus' and Host.LsiAlertOpen and not Host.LbaLogAllRead` | `cmd.RAE` | 조건부 증명 |

### NVME-LGB-056 요소 없이 추정값만 있는 로그의 조사 범위

**When** 최신 로그의 NLSLNE가 0h이고 ESTULB가 0h가 아닌 것을 보고 조사 범위를 정하면, 호스트는 연결된 모든 네임스페이스의 전체 LBA 범위를 Get LBA Status 명령으로 조사하는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 이벤트
- **근거:** 의심되는 블록이 있지만 어느 네임스페이스에 있는지 알 수 없다
- **검증:** 시험: NLSLNE가 0h이고 ESTULB가 5인 로그를 받은 호스트가 연결된 두 네임스페이스 모두의 LBA 0부터 끝까지 Get LBA Status를 보낸다
- **출처:** S5.14.1.14-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Host.LsiFresh and pre(LOG.LbaSt_NLSLNE) == 0 and pre(LOG.LbaSt_ESTULB) != 0 and Host.LbaScanPlan != 'None'` | `Host.LbaScanPlan == 'AllAttached'` | 조건부 증명 |

### NVME-LGB-057 의심되는 블록이 없을 때의 조사 생략

**While** 최신 로그의 NLSLNE와 ESTULB가 모두 0h인 동안, 호스트는 연결된 어느 네임스페이스에도 Get LBA Status 명령을 보내지 않는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 상태
- **근거:** 컨트롤러가 아는 의심 블록이 없으므로 조사가 성능만 떨어뜨린다
- **검증:** 시험: NLSLNE와 ESTULB가 모두 0h인 로그를 읽은 뒤 드라이버가 Get LBA Status 명령을 보내지 않는다
- **출처:** S5.14.1.14-06

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Host.LsiFresh and pre(LOG.LbaSt_NLSLNE) == 0 and pre(LOG.LbaSt_ESTULB) == 0` | `cmd.op != 'GetLbaStatus'` | 조건부 증명 |

### NVME-LGB-058 LBA 상태 세대 번호의 증가

**While** `LOG.LbaStatus_LSGC`가 FFFFh가 아닌 동안, **When** 호스트가 마지막으로 읽은 로그에 없던 의심 블록이 로그의 범위 서술자에 들어오면, 컨트롤러는 `LOG.LbaStatus_LSGC`를 직전 값보다 1 큰 값으로 바꾸어야 한다

- **분류:** 데이터 · 필수 · EARS 복합
- **근거:** 호스트가 새로 조사할 범위가 생겼는지 이 번호만 보고 안다
- **검증:** 시험: 새 의심 블록을 만들 때마다 바이트 15:14가 1씩 늘고 전원 주기 뒤에도 값이 이어진다
- **출처:** X5.14.1.14-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `LbaSt.NewRanges and pre(LOG.LbaStatus_LSGC) != 0xFFFF` | `LOG.LbaStatus_LSGC == pre(LOG.LbaStatus_LSGC) + 1` | 증명됨 |

### NVME-LGB-059 LBA 상태 세대 번호의 되돌아가기

**While** `LOG.LbaStatus_LSGC`가 FFFFh인 동안, **When** 호스트가 마지막으로 읽은 로그에 없던 의심 블록이 로그의 범위 서술자에 들어오면, 컨트롤러는 `LOG.LbaStatus_LSGC`를 0h로 지워야 한다

- **분류:** 데이터 · 필수 · EARS 복합
- **근거:** 최댓값에 머물면 새 범위가 생겨도 번호가 바뀌지 않는다
- **검증:** 시험: 내부 값을 FFFFh로 맞춘 뒤 새 의심 블록을 만들면 바이트 15:14가 0h이다
- **출처:** S5.14.1.14-07

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `LbaSt.NewRanges and pre(LOG.LbaStatus_LSGC) == 0xFFFF` | `LOG.LbaStatus_LSGC == 0` | 증명됨 |

### NVME-LGB-060 LBA 범위 서술자의 길이

컨트롤러는 이어지는 의심 블록의 수와 4,294,967,296 중 작은 값을 0부터 세는 방식으로 `LOG.LbaSt_RNLB`에 넣는 것이 권고된다

- **분류:** 데이터 · 권고 · EARS 상시
- **근거:** 서술자의 수가 줄어 호스트가 보내는 명령도 줄어든다
- **검증:** 시험: 이어진 의심 블록 100개를 만들면 서술자 하나의 RNLB가 99이고 길이가 1인 서술자 100개로 나뉘지 않는다
- **출처:** S5.14.1.14-10

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `LOG.LbaSt_RNLB + 1 == min(LbaSt.RunLength, 0x100000000)` | 증명됨 |

### NVME-LGB-061 해제한 요소의 보고 중단 시작

**When** 추가 부품 고장이 없는 상태에서 RATYPE이 10h인 요소가 담긴 로그를 RAE가 0인 Get Log Page로 읽는 데 성공하면, 컨트롤러는 그 요소를 이후의 로그에서 보고하지 않을 요소로 표시해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 호스트가 이미 처리한 추적되지 않는 LBA를 되풀이해 조사하지 않게 한다
- **검증:** 시험: RATYPE 10h 요소를 RAE 0으로 읽은 뒤 다시 읽은 로그에 같은 요소가 없고 RAE 1로만 읽은 뒤에는 그대로 있다
- **출처:** S5.14.1.14-11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `ReadsLog and cmd.LID == 'LbaStatus' and not cmd.RAE and Done and pre(LOG.LbaSt_Reported) and pre(LOG.LbaSt_RATYPE) == 'Scan' and not LbaSt.NewFailure` | `LOG.LbaSt_Retired` | 증명됨 |

### NVME-LGB-062 해제한 요소의 보고 중단 유지

**While** 요소가 해제된 뒤 추적되지 않는 LBA를 새로 만들 수 있는 추가 부품 고장이 생기지 않은 동안, 컨트롤러는 같은 네임스페이스 요소를 로그에 다시 보고하지 않아야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 새 고장이 없으면 같은 요소에는 새로운 정보가 없다
- **검증:** 시험: 해제한 뒤 I/O 부하와 전원 주기를 거쳐 읽은 로그에 같은 요소가 없다. 같은 범위에서 부품 고장을 더 일으킨 뒤에는 요소가 다시 나타나도 위반이 아니다
- **출처:** S5.14.1.14-11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(LOG.LbaSt_Retired) and not LbaSt.NewFailure` | `LOG.LbaSt_Retired` | 증명됨 |
| C2 | `LOG.LbaSt_Retired` | `not LOG.LbaSt_Reported` | 증명됨 |

### NVME-LGB-064 Endurance Group 이벤트 목록의 순서

**When** Endurance Group Event Aggregate 로그에 항목이 둘 이상 있으면, 컨트롤러는 항목을 Endurance Group Identifier가 커지는 순서로 늘어놓아야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 호스트가 목록을 한 번만 훑어 찾는 그룹이 있는지 판단할 수 있다
- **검증:** 시험: 그룹 2, 1, 7에 이벤트가 있으면 항목이 1, 2, 7 순서이고 같은 번호가 두 번 나오지 않는다
- **출처:** S5.14.1.15-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `LOG.EgEvent_Idx < LOG.EgEvent_Num` | `LOG.EgEvent_Cur < LOG.EgEvent_Next` | 증명됨 |

### NVME-LGB-065 비어 있는 예약 알림 로그

**While** 읽지 않은 예약 알림 로그 페이지가 없는 동안, **When** Reservation Notification 로그 요청을 성공으로 완료하면, 컨트롤러는 Log Page Count, 종류, 남은 페이지 수, Namespace ID를 포함한 모든 필드가 0h인 로그를 돌려주어야 한다

- **분류:** 데이터 · 필수 · EARS 복합
- **근거:** Log Page Count 0h가 더 읽을 알림이 없음을 뜻한다
- **검증:** 시험: 예약 알림을 모두 읽은 뒤 한 번 더 읽은 로그 80h의 64바이트가 모두 0h이고 명령은 성공한다
- **출처:** S5.14.1.16.1-01, S5.14.1.16.1-03, S5.14.1.16.1-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `ReadsLog and cmd.LID == 'ResvNotification' and Done and pre(LOG.Resv_Pages) == 0` | `LOG.Resv_Count == 0 and LOG.Resv_Type == 0 and LOG.Resv_Avail == 0 and LOG.Resv_NSID == 0` | 증명됨 |

### NVME-LGB-066 예약 알림 번호의 증가와 초기화

**When** Controller Level Reset이 일어나거나 가리지 않은 예약 알림이 생기면, 컨트롤러는 예약 알림 번호를 리셋에서는 0h로, 알림에서는 직전 값보다 1 큰 값이나 최댓값 다음의 1h로 바꾸어야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 번호가 이어지지 않으면 호스트가 잃어버린 알림이 있음을 안다. 0h는 빈 로그를 뜻해 번호로 쓰지 않는다
- **검증:** 시험: Controller Reset 뒤 처음 만든 알림의 Log Page Count가 1이고 알림마다 1씩 늘며 내부 값을 최댓값으로 맞춘 뒤 만든 알림은 1h이다
- **출처:** X5.14.1.16.1-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AnyReset` | `LOG.Resv_LastCount == 0` | 증명됨 |
| C2 | `Resv.Notifies and not AnyReset and pre(LOG.Resv_LastCount) != 0xFFFFFFFFFFFFFFFF` | `LOG.Resv_LastCount == pre(LOG.Resv_LastCount) + 1` | 증명됨 |
| C3 | `Resv.Notifies and not AnyReset and pre(LOG.Resv_LastCount) == 0xFFFFFFFFFFFFFFFF` | `LOG.Resv_LastCount == 1` | 증명됨 |

### NVME-LGB-067 잃어버린 예약 알림의 번호 반영

**If** 리셋이 없는 단계에서 생긴 예약 알림을 큐의 크기 때문에 저장하지 못하면, 컨트롤러는 큐의 마지막 로그 페이지에 있는 Log Page Count를 잃어버린 가장 최근 알림의 번호로 늘려야 한다

- **분류:** 데이터 · 필수 · EARS 이상 상황
- **근거:** 호스트가 마지막 페이지의 번호를 이전 페이지와 비교해 잃어버린 알림의 수를 안다
- **검증:** 시험: 큐가 가득 찬 뒤 알림을 3개 더 만들면 마지막 페이지의 Log Page Count가 저장될 때보다 3 크다
- **출처:** S5.14.1.16.1-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Resv.Notifies and Resv.NotifyLost and not AnyReset` | `LOG.Resv_TailCount == LOG.Resv_LastCount` | 증명됨 |

### NVME-LGB-068 끝난 Sanitize 결과의 리셋 유지

**While** Sanitize 작업이 진행 중이 아닌 동안, **When** Sanitize 상태를 바꾸지 않는 전원 주기나 리셋이 일어나면, 컨트롤러는 Sanitize Status 로그의 상태, 덮어쓰기 횟수, SCDW10을 리셋 전과 같게 유지해야 한다

- **분류:** 신뢰성 · 필수 · EARS 복합
- **근거:** 호스트가 전원을 껐다 켠 뒤에도 마지막 작업이 성공했는지 확인할 수 있다
- **검증:** 시험: 성공한 작업과 실패한 작업 뒤에 각각 전원 주기와 Controller Reset을 거쳐 읽은 바이트 7:0이 리셋 전과 같다
- **출처:** S5.14.1.16.2-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AnyReset and stable(San.State) and pre(San.State) != 'InProgress' and pre(SanLogConsistent)` | `stable(LOG.San_SSTAT) and stable(LOG.San_Passes) and stable(LOG.San_SCDW10)` | 조건부 증명 |

### NVME-LGB-069 진행 중인 Sanitize 정보의 리셋 유지

**While** Sanitize 작업이 진행 중인 동안, **When** 전원 주기나 리셋이 일어나면, 컨트롤러는 작업을 시작한 명령의 Command Dword 10인 `LOG.San_SCDW10`을 그대로 유지하고 이미 끝난 덮어쓰기의 횟수인 `LOG.San_Passes`를 줄이지 않아야 한다

- **분류:** 신뢰성 · 필수 · EARS 복합
- **근거:** 리셋 뒤에 이어지는 작업이 어떤 요청에서 시작되어 어디까지 끝났는지 호스트가 알 수 있다
- **검증:** 시험: 3회 덮어쓰기에서 첫 회가 끝난 뒤 전원 주기를 일으키고 읽은 로그의 바이트 7:4가 시작한 명령의 CDW10과 같고 바이트 3:2의 비트 7:3이 1 이상이다
- **출처:** S5.14.1.16.2-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AnyReset and pre(San.State) == 'InProgress'` | `stable(LOG.San_SCDW10)` | 조건부 증명 |
| C2 | `AnyReset and pre(San.State) == 'InProgress' and pre(SanLogConsistent)` | `LOG.San_Passes >= pre(LOG.San_Passes)` | 조건부 증명 |

### NVME-LGB-079 전체 삭제 표시와 예상 시간의 리셋 유지

**When** 전원 주기나 리셋이 일어나면, 컨트롤러는 Sanitize Status 로그의 여섯 개의 예상 시간 필드를 리셋 전과 같게, 그리고 Sanitize 상태가 그대로이고 새로 쓰인 데이터도 없으면 Global Data Erased 비트도 리셋 전과 같게 유지해야 한다

- **분류:** 신뢰성 · 필수 · EARS 이벤트
- **근거:** 전원을 껐다 켠 장치를 넘겨받은 호스트도 사용자 데이터가 없는 장치인지 확인할 수 있다
- **검증:** 시험: 성공한 작업 뒤 쓰기 없이 전원 주기와 Controller Reset을 각각 거쳐 읽은 바이트 3:2의 비트 8이 1이고 바이트 31:8이 리셋 전과 같다
- **출처:** S5.14.1.16.2-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AnyReset and stable(San.State) and stable(San.DataWritten) and pre(SanLogConsistent)` | `stable(LOG.San_GDE)` | 조건부 증명 |
| C2 | `AnyReset and pre(SanTimesValid)` | `stable(LOG.San_EstOverwrite) and stable(LOG.San_EstBlockErase) and stable(LOG.San_EstCryptoErase) and stable(LOG.San_EstOverwriteND) and stable(LOG.San_EstBlockEraseND) and stable(LOG.San_EstCryptoEraseND)` | 증명됨 |

### NVME-LGB-070 준비 상태에서의 Sanitize 로그 유효성

**While** `CSTS.RDY`가 1인 동안, 컨트롤러는 Sanitize Status 로그의 상태를 가장 최근 Sanitize 작업의 실제 상태와 맞게 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 상태
- **근거:** 호스트가 컨트롤러를 켠 직후 데이터가 지워졌는지 확인할 수 있다
- **검증:** 시험: CSTS.RDY가 1이 된 직후 읽은 바이트 3:2의 비트 2:0이 진행 중이면 010b이고 실패했으면 011b이다. 진행 중이던 작업이 성공한 뒤에는 001b나 100b이고 000b가 아니다
- **출처:** S5.14.1.16.2-02, X5.14.1.16.2-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CSTS.RDY` | `SanLogMatches` | 조건부 증명 |

### NVME-LGB-080 다음 작업 전까지의 Sanitize 결과 표시

**While** 진행 중인 Sanitize 작업이 없고 새 작업도 시작되지 않는 동안, 컨트롤러는 가장 최근 작업의 결과를 나타내는 `LOG.San_SSTAT`을 바꾸지 않아야 한다

- **분류:** 데이터 · 필수 · EARS 상태
- **근거:** 한 번도 지우지 않은 장치와 지우기에 성공한 장치와 실패한 장치를 호스트가 언제든 구별할 수 있다
- **검증:** 시험: 작업을 한 적이 없는 장치는 000b를 유지한다. 성공한 뒤에는 I/O 부하와 리셋을 거쳐도 000b로 돌아가지 않고 실패한 작업을 SANACT 001b로 복구한 뒤에도 011b이다
- **출처:** S5.14.1.16.2-01, S5.14.1.16.2-02, X5.14.1.16.2-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(San.State) != 'InProgress' and San.State != 'InProgress' and pre(SanLogMatches)` | `stable(LOG.San_SSTAT)` | 조건부 증명 |

### NVME-LGB-081 Global Data Erased 비트의 값

**While** `CSTS.RDY`가 1인 동안, 컨트롤러는 가장 최근에 성공한 Sanitize 작업 뒤로(작업을 한 적이 없으면 제조된 뒤로) 네임스페이스의 논리 블록이 쓰이거나 PMR이 활성화된 적이 없으면 `LOG.San_GDE`를 1로 있으면 0으로 표시해야 한다

- **분류:** 데이터 · 필수 · EARS 상태
- **근거:** 호스트가 이 비트로 장치에 사용자 데이터가 남아 있을 수 있는지 판단한다
- **검증:** 시험: 성공한 작업 직후 바이트 3:2의 비트 8이 1이고 논리 블록 하나를 쓰거나 PMR을 활성화하면 0이 되어 다음 작업이 성공할 때까지 0이다
- **출처:** S5.14.1.16.2-02, X5.14.1.16.2-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CSTS.RDY` | `LOG.San_GDE == (not San.DataWritten)` | 조건부 증명 |
| C2 | `cmd.op == 'Write' and Done` | `San.DataWritten` | 조건부 증명 |
| C3 | `cmd.op in {'Write','WriteZeroes'} and Lba.Altered` | `San.DataWritten` | 조건부 증명 |
| C4 | `Impl.PMR and PMRCTL.EN and fall(PMRSTS.NRDY)` | `San.DataWritten` | 조건부 증명 |
| C5 | `pre(San.DataWritten) and not (pre(San.State) == 'InProgress' and San.State == 'Idle')` | `San.DataWritten` | 조건부 증명 |

### NVME-LGB-082 시작한 Sanitize 명령의 Command Dword 10 표시

**When** 이 컨트롤러나 같은 NVM 서브시스템의 다른 컨트롤러가 성공으로 완료한 Sanitize 명령이 새 작업을 시작하면, 컨트롤러는 `LOG.San_SCDW10`을 그 명령의 Command Dword 10 값으로 설정하고 새 작업이 시작되지 않는 동안에는 바꾸지 않아야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 다른 호스트나 재시작한 호스트가 어떤 방식과 옵션의 작업인지 알 수 있다
- **검증:** 시험: 3회 덮어쓰기를 요청한 명령과 Block Erase를 요청한 명령이 완료된 직후 읽은 바이트 7:4가 각각 보낸 명령의 Command Dword 10과 같다
- **출처:** S5.14.1.16.2-02, X5.14.1.16.2-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SanBegins and not San.PeerBegins` | `LOG.San_SCDW10 == cmd.CDW10` | 조건부 증명 |
| C2 | `San.PeerBegins` | `LOG.San_SCDW10 == San.PeerCDW10` | 조건부 증명 |
| C3 | `not SanBegins` | `stable(LOG.San_SCDW10)` | 조건부 증명 |

### NVME-LGB-071 Sanitize Status 로그의 지원

**Where** SANICAP이 Sanitize 방식을 하나 이상 지원하면, 컨트롤러는 Sanitize Status 로그를 지원해야 한다

- **분류:** 기능 · 필수 · EARS 선택 기능
- **근거:** 배경에서 진행되는 작업의 결과를 알 수 있는 유일한 로그이다
- **검증:** 시험: SANICAP 비트 2:0이 0h가 아닌 장치에서 로그 81h 요청이 성공한다
- **출처:** S5.14.1.16.2-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AnySanitizeType` | `Impl.LID_SanitizeStatus` | 증명됨 |

### NVME-LGB-072 진행 중이 아닌 Sanitize의 진행률

**While** `LOG.San_SSTAT`이 `InProgress`가 아닌 동안, 컨트롤러는 `LOG.San_SPROG`를 FFFFh로 설정해야 한다

- **분류:** 데이터 · 필수 · EARS 상태
- **근거:** 0h로 두면 막 시작한 작업으로 보인다
- **검증:** 시험: 한 번도 Sanitize하지 않은 장치와 작업이 끝난 장치에서 바이트 1:0이 FFFFh이다
- **출처:** S5.14.1.16.2-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `LOG.San_SSTAT != 'InProgress'` | `LOG.San_SPROG == 0xFFFF` | 조건부 증명 |

### NVME-LGB-073 추가 매체 변경을 포함한 Sanitize 진행률

**Where** `IDC.SANICAP_NODMMAS`가 `Modified`인 경우, **While** No-Deallocate After Sanitize 비트가 1인 명령이 시작한 Sanitize 작업이 진행 중인 동안, 컨트롤러는 데이터를 지우는 시간과 추가 매체 변경에 걸리는 시간을 합한 전체 가운데 진행된 몫을 분모 65536으로 나타낸 분자로 `LOG.San_SPROG`를 계산해야 한다

- **분류:** 데이터 · 필수 · EARS 복합
- **근거:** 지우기만 끝난 시점에 작업이 끝난 것처럼 보이지 않게 한다
- **검증:** 시험: 데이터 지우기가 끝나고 추가 매체 변경이 시작된 시점의 SPROG가 두 시간의 비율에 맞게 65535보다 작다
- **출처:** S5.14.1.16.2-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `LOG.San_SSTAT == 'InProgress' and LOG.San_SCDW10 // 512 % 2 == 1 and IDC.SANICAP_NODMMAS == 'Modified'` | `LOG.San_ProgBase == San.EraseTime + San.ExtraTime` | 조건부 증명 |

### NVME-LGB-083 추가 매체 변경이 없는 Sanitize 진행률

**While** 추가 매체 변경이 딸리지 않은 Sanitize 작업이 진행 중인 동안, 컨트롤러는 데이터를 지우는 데 걸리는 전체 시간 가운데 진행된 몫을 분모 65536으로 나타낸 분자로 `LOG.San_SPROG`를 계산해야 한다

- **분류:** 데이터 · 필수 · EARS 상태
- **근거:** 호스트가 작업이 끝날 시점을 짐작하는 값이다
- **검증:** 시험: 1회 덮어쓰기에서 데이터의 절반을 지운 시점의 SPROG가 지난 시간의 비율에 맞게 0보다 크고 65535보다 작다
- **출처:** S5.14.1.16.2-02, X5.14.1.16.2-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `LOG.San_SSTAT == 'InProgress' and not (LOG.San_SCDW10 // 512 % 2 == 1 and IDC.SANICAP_NODMMAS == 'Modified')` | `LOG.San_ProgBase == San.EraseTime` | 조건부 증명 |

### NVME-LGB-084 끝난 덮어쓰기 패스의 수 보고

**While** 가장 최근 Sanitize 작업을 시작한 명령의 동작이 Overwrite(011b)인 동안, 컨트롤러는 그 작업에서 매체 전체를 덮어쓰기를 마친 횟수를 `LOG.San_Passes`로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 상태
- **근거:** 호스트는 이 값으로 요청한 횟수만큼 덮어썼는지 확인한다
- **검증:** 시험: 3회 덮어쓰기에서 바이트 3:2의 비트 7:3이 패스가 끝날 때마다 1씩 늘어 작업이 끝났을 때 3이다
- **출처:** X5.14.1.16.2-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `LOG.San_SCDW10 % 8 == 3` | `LOG.San_Passes == San.PassesDone` | 조건부 증명 |

### NVME-LGB-074 덮어쓰기가 아닌 Sanitize의 횟수

**If** 가장 최근 Sanitize 작업을 시작한 명령의 동작이 Overwrite(011b)가 아니면, 컨트롤러는 `LOG.San_Passes`를 0h로 지워야 한다

- **분류:** 데이터 · 필수 · EARS 이상 상황
- **근거:** 다른 방식의 작업에는 덮어쓰기 횟수가 없다
- **검증:** 시험: 3회 덮어쓰기 뒤에 Block Erase를 하면 바이트 3:2의 비트 7:3이 3에서 0h로 바뀐다
- **출처:** S5.14.1.16.2-06

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `LOG.San_SCDW10 % 8 != 3` | `LOG.San_Passes == 0` | 조건부 증명 |

### NVME-LGB-075 추가 매체 변경이 없는 Sanitize 예상 시간

**Where** `IDC.SANICAP_NODMMAS`가 `Modified`가 아니고 해당 Sanitize 방식을 지원하는 경우, 컨트롤러는 16회 덮어쓰기, Block Erase, Crypto Erase의 예상 시간 필드마다 그 방식의 작업을 배경에서 끝내는 데 걸리는 초를 표시하거나 보고하지 않음을 뜻하는 FFFFFFFFh를 표시해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 호스트가 작업을 시작하기 전에 장치를 쓸 수 없는 시간을 계획할 수 있다
- **검증:** 시험: 바이트 11:8, 15:12, 19:16의 값이 FFFFFFFFh이거나 실제로 잰 작업 시간과 같은 초 단위이고 0h이면 명령이 완료될 때 작업도 끝나 있다
- **출처:** S5.14.1.16.2-07, S5.14.1.16.2-08, S5.14.1.16.2-09

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.SANICAP_NODMMAS != 'Modified' and IDC.SANICAP_Overwrite` | `LOG.San_EstOverwrite == San.TimeOverwrite or LOG.San_EstOverwrite == 0xFFFFFFFF` | 증명됨 |
| C2 | `IDC.SANICAP_NODMMAS != 'Modified' and IDC.SANICAP_Block` | `LOG.San_EstBlockErase == San.TimeBlockErase or LOG.San_EstBlockErase == 0xFFFFFFFF` | 증명됨 |
| C3 | `IDC.SANICAP_NODMMAS != 'Modified' and IDC.SANICAP_Crypto` | `LOG.San_EstCryptoErase == San.TimeCryptoErase or LOG.San_EstCryptoErase == 0xFFFFFFFF` | 증명됨 |

### NVME-LGB-076 추가 매체 변경을 포함한 Sanitize 예상 시간

**Where** `IDC.SANICAP_NODMMAS`가 `Modified`이고 해당 Sanitize 방식을 지원하는 경우, 컨트롤러는 No-Deallocate After Sanitize 비트를 1로 요청한 16회 덮어쓰기, Block Erase, Crypto Erase의 예상 시간 필드마다 작업과 추가 매체 변경을 배경에서 모두 끝내는 데 걸리는 초를 표시하거나 보고하지 않음을 뜻하는 FFFFFFFFh를 표시해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 추가 매체 변경 시간이 빠지면 호스트가 장치를 쓸 수 없는 시간을 짧게 잡는다
- **검증:** 시험: 바이트 23:20, 27:24, 31:28의 값이 FFFFFFFFh이거나 No-Deallocate After Sanitize를 1로 요청해 추가 매체 변경까지 끝나는 데 걸린 시간과 같은 초 단위이다
- **출처:** S5.14.1.16.2-10, S5.14.1.16.2-11, S5.14.1.16.2-12

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.SANICAP_NODMMAS == 'Modified' and IDC.SANICAP_Overwrite` | `LOG.San_EstOverwriteND == San.TimeOverwrite + San.TimeExtra or LOG.San_EstOverwriteND == 0xFFFFFFFF` | 증명됨 |
| C2 | `IDC.SANICAP_NODMMAS == 'Modified' and IDC.SANICAP_Block` | `LOG.San_EstBlockEraseND == San.TimeBlockErase + San.TimeExtra or LOG.San_EstBlockEraseND == 0xFFFFFFFF` | 증명됨 |
| C3 | `IDC.SANICAP_NODMMAS == 'Modified' and IDC.SANICAP_Crypto` | `LOG.San_EstCryptoEraseND == San.TimeCryptoErase + San.TimeExtra or LOG.San_EstCryptoEraseND == 0xFFFFFFFF` | 증명됨 |

### NVME-LGB-077 LBA 상태 세대 번호의 유지

**While** 새로운 의심 블록이 로그에 들어오지 않는 동안, 컨트롤러는 `LOG.LbaStatus_LSGC`를 전원 주기와 리셋을 거쳐도 그대로 유지해야 한다

- **분류:** 데이터 · 필수 · EARS 상태
- **근거:** 호스트가 이전에 읽은 번호와 비교해 새 범위가 없음을 확인한다
- **검증:** 시험: 새 의심 블록 없이 전원 주기와 Controller Reset을 거친 뒤 읽은 바이트 15:14가 이전에 읽은 값과 같다
- **출처:** X5.14.1.14-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not LbaSt.NewRanges` | `stable(LOG.LbaStatus_LSGC)` | 증명됨 |

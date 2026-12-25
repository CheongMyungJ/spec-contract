<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# NVME-EXE 컨트롤러 구조와 공통 동작

컨트롤러 종류별로 지원해야 하는 명령과 로그와 기능, 명령 작성, 인터럽트, 기능 값, 이름과 식별자, Keep Alive, Shadow Doorbell 갱신을 정합니다 (7.1, 7.2, 7.5, 7.8, 7.9, 7.11~7.13).

상태: active · 요구사항 103개 · 계약이 있는 요구사항 103개

## 요구사항

### NVME-EXE-001 Administrative 컨트롤러의 관리 명령

**Where** 컨트롤러가 Administrative 컨트롤러인 경우, 컨트롤러는 NVMe-MI 명령이나 네임스페이스 관리 명령이나 Virtualization Management 명령 가운데 하나 이상을 지원하는 것이 권고된다

- **분류:** 기능 · 권고 · EARS 선택 기능
- **근거:** 이 종류의 컨트롤러는 NVM 서브시스템을 관리하는 통로로만 쓰인다
- **검증:** 시험: CNTRLTYPE이 3h인 컨트롤러의 OACS에서 비트 3, 6, 7 가운데 하나 이상이 1이다
- **출처:** S7.1-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.CNTRLTYPE == 'Admin'` | `IDC.OACS_MI or IDC.OACS_NsMgmt or IDC.OACS_Virt` | 증명됨 |

### NVME-EXE-003 I/O 컨트롤러의 필수 Admin 명령

**Where** 컨트롤러가 I/O 컨트롤러인 경우, **When** I/O 큐를 만들거나 지우는 네 명령과 Get Log Page, Identify, Abort, Set Features, Get Features, `AER` 가운데 하나를 받으면, 컨트롤러는 지원하지 않는 명령이라는 뜻의 `InvalidOpcode` 상태로 완료하지 않아야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 호스트는 이 열 명령만으로 컨트롤러를 식별하고 큐를 만들 수 있다고 기대한다
- **검증:** 시험: CNTRLTYPE이 1h인 컨트롤러에 열 명령을 하나씩 보내면 어느 것도 0h/01h로 끝나지 않는다
- **출처:** S7.1.1-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.CNTRLTYPE == 'IO' and cmd.op in {'DeleteIOSQ','CreateIOSQ','GetLogPage','DeleteIOCQ','CreateIOCQ','Identify','Abort','SetFeatures','GetFeatures','AER'}` | `cqe.status != 'InvalidOpcode'` | 조건부 증명 |

### NVME-EXE-004 I/O 컨트롤러의 필수 NVM 명령

**Where** 컨트롤러가 I/O 컨트롤러인 경우, **When** `CC.CSS`가 `NVM`인 상태에서 `Flush`나 `Write`나 `Read` 명령을 받으면, 컨트롤러는 `InvalidOpcode` 상태로 완료하지 않아야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 읽기와 쓰기와 비우기는 논리 블록을 다루는 최소한의 명령이다
- **검증:** 시험: CNTRLTYPE이 1h인 컨트롤러에서 opcode 00h와 01h와 02h가 0h/01h로 끝나지 않는다
- **출처:** X7.1.1-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.CNTRLTYPE == 'IO' and CC.CSS == 'NVM' and cmd.op in {'Flush','Write','Read'}` | `cqe.status != 'InvalidOpcode'` | 조건부 증명 |

### NVME-EXE-006 I/O 컨트롤러의 필수 로그

**Where** 컨트롤러가 I/O 컨트롤러인 경우, 컨트롤러는 Error Information, 컨트롤러 범위의 SMART / Health Information, Firmware Slot Information 로그를 모두 지원해야 한다

- **분류:** 기능 · 필수 · EARS 선택 기능
- **근거:** 오류 원인과 장치 상태와 펌웨어 버전을 표준 방법으로 확인할 수 있다
- **검증:** 시험: CNTRLTYPE이 1h인 컨트롤러에 로그 01h와 02h와 03h를 NSID FFFFFFFFh로 요청하면 모두 0h/00h로 끝난다
- **출처:** S7.1.1-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.CNTRLTYPE == 'IO'` | `Impl.LID_Error and Impl.LID_Smart and Impl.LID_FwSlot` | 증명됨 |

### NVME-EXE-007 I/O 컨트롤러의 필수 기능

**Where** 컨트롤러가 I/O 컨트롤러인 경우, 컨트롤러는 기능 식별자 01h, 02h, 04h, 05h, 07h, 0Ah, 0Bh인 기능을 모두 지원해야 한다

- **분류:** 기능 · 필수 · EARS 선택 기능
- **근거:** 중재와 전력과 온도와 큐 수와 이벤트 설정은 모든 I/O 드라이버가 초기화할 때 쓴다
- **검증:** 시험: CNTRLTYPE이 1h인 컨트롤러에 일곱 기능의 Get Features를 보내면 어느 것도 0h/02h로 끝나지 않는다
- **출처:** S7.1.1-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.CNTRLTYPE == 'IO' and FV.FID in {'Arbitration','PowerMgmt','TempThreshold','ErrorRecovery','NumQueues','WriteAtomicity','AsyncEventCfg'}` | `FV.Supported` | 증명됨 |

### NVME-EXE-008 예약을 지원할 때의 Host Identifier 기능

**Where** I/O 컨트롤러나 Administrative 컨트롤러가 예약을 지원한다고 알리는 경우, 컨트롤러는 Host Identifier 기능을 지원해야 한다

- **분류:** 기능 · 필수 · EARS 선택 기능
- **근거:** 예약은 호스트 식별자로 등록자와 보유자를 구분한다
- **검증:** 시험: ONCS 비트 5가 1인 I/O 컨트롤러와 Administrative 컨트롤러에서 기능 81h의 Get Features가 0h/02h로 끝나지 않는다
- **출처:** S7.1.1-04, S7.1.2-08

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.CNTRLTYPE in {'IO','Admin'} and IDC.ONCS_Resv and FV.FID == 'HostId'` | `FV.Supported` | 증명됨 |

### NVME-EXE-009 예약을 지원하는 네임스페이스의 기능

**Where** I/O 컨트롤러나 Administrative 컨트롤러에 예약을 지원하는 네임스페이스가 있는 경우, 컨트롤러는 Reservation Notification Mask 기능과 Reservation Persistence 기능을 지원해야 한다

- **분류:** 기능 · 필수 · EARS 선택 기능
- **근거:** 예약 통지를 조절하고 전원 차단 뒤의 예약 유지 여부를 정하는 데 필요하다
- **검증:** 시험: RESCAP이 0이 아닌 네임스페이스를 지정한 기능 82h와 83h의 Get Features가 0h/02h로 끝나지 않는다
- **출처:** S7.1.1-04, S7.1.2-08

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.CNTRLTYPE in {'IO','Admin'} and IDNS.RESCAP_Any and FV.FID in {'ResvNotMask','ResvPersist'}` | `FV.Supported` | 증명됨 |

### NVME-EXE-010 PCIe I/O 컨트롤러의 인터럽트 기능

**Where** NVMe over PCIe를 따르는 I/O 컨트롤러인 경우, 컨트롤러는 Interrupt Coalescing 기능과 Interrupt Vector Configuration 기능을 지원해야 한다

- **분류:** 기능 · 필수 · EARS 선택 기능
- **근거:** 병합 알고리즘은 구현이 정하더라도 호스트가 원하는 값을 전달할 방법은 같아야 한다
- **검증:** 시험: 인터럽트를 병합하지 않는 PCIe I/O 컨트롤러에서도 기능 08h와 09h의 Set Features와 Get Features가 0h/01h나 0h/02h로 끝나지 않는다
- **출처:** S7.1.1-05, S7.5-02, S7.1.1-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.Transport == 'PCIe' and IDC.CNTRLTYPE == 'IO' and FV.FID in {'IntCoalescing','IntVectorCfg'}` | `FV.Supported` | 증명됨 |

### NVME-EXE-011 Fabrics에서 인터럽트 기능 미지원

**Where** NVMe over Fabrics를 따르는 I/O 컨트롤러나 Administrative 컨트롤러인 경우, 컨트롤러는 Interrupt Coalescing 기능과 Interrupt Vector Configuration 기능을 지원하지 않아야 한다

- **분류:** 기능 · 필수 · EARS 선택 기능
- **근거:** 두 기능은 PCIe 인터럽트 벡터에만 의미가 있다
- **검증:** 시험: Fabrics 컨트롤러에서 기능 08h와 09h의 Get Features가 0h/02h로 끝난다
- **출처:** S7.1.1-04, S7.1.2-08

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.Transport == 'Fabrics' and IDC.CNTRLTYPE in {'IO','Admin'} and FV.FID in {'IntCoalescing','IntVectorCfg'}` | `not FV.Supported` | 증명됨 |

### NVME-EXE-012 I/O 컨트롤러가 영속 로그에 남기지 않는 기능

**Where** 컨트롤러가 I/O 컨트롤러인 경우, 컨트롤러는 Timestamp 기능과 Predictable Latency Mode Window 기능의 설정을 Persistent Event Log에 기록하지 않아야 한다

- **분류:** 기능 · 필수 · EARS 선택 기능
- **근거:** 자주 바뀌는 설정이 로그를 채우면 중요한 이벤트가 밀려난다
- **검증:** 시험: I/O 컨트롤러에서 기능 0Eh와 14h를 설정한 뒤 읽은 Persistent Event Log에 두 식별자의 Set Feature 이벤트가 없다
- **출처:** S7.1.1-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.CNTRLTYPE == 'IO' and FV.FID in {'Timestamp','PLMWindow'}` | `not FV.Logged` | 증명됨 |

### NVME-EXE-013 I/O 컨트롤러가 영속 로그에 남기지 않도록 권고된 기능

**Where** 컨트롤러가 I/O 컨트롤러인 경우, 컨트롤러는 기능 식별자 02h, 03h, 0Bh, 80h인 기능의 설정을 Persistent Event Log에 기록하지 않는 것이 권고된다

- **분류:** 기능 · 권고 · EARS 선택 기능
- **근거:** 운영 중에 되풀이되는 설정은 장애 분석에 도움이 되지 않으면서 로그의 공간을 쓴다
- **검증:** 시험: 네 기능을 설정한 뒤 읽은 Persistent Event Log에 해당 식별자의 Set Feature 이벤트가 없다
- **출처:** S7.1.1-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.CNTRLTYPE == 'IO' and FV.FID in {'PowerMgmt','LbaRange','AsyncEventCfg','SwProgress'}` | `not FV.Logged` | 증명됨 |

### NVME-EXE-014 Administrative 컨트롤러의 I/O 큐 금지

**Where** 컨트롤러가 Administrative 컨트롤러인 경우, 컨트롤러는 자신의 I/O 제출 큐와 I/O 완료 큐를 하나도 두지 않아야 한다

- **분류:** 제약 · 필수 · EARS 선택 기능
- **근거:** 관리용 컨트롤러로 사용자 데이터에 접근하는 길을 막는다
- **검증:** 시험: CNTRLTYPE이 3h인 컨트롤러에서 큐 생성 명령이 모두 실패한다
- **출처:** S7.1.2-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.CNTRLTYPE == 'Admin'` | `IOSQ.Count == 0 and IOCQ.Count == 0` | 조건부 증명 |

### NVME-EXE-092 Administrative 컨트롤러의 연결된 네임스페이스 금지

**Where** 컨트롤러가 Administrative 컨트롤러인 경우, 컨트롤러는 자신에게 연결된 네임스페이스를 하나도 두지 않아야 한다

- **분류:** 제약 · 필수 · EARS 선택 기능
- **근거:** 연결된 네임스페이스가 있으면 관리용 컨트롤러로 사용자 데이터에 접근할 수 있게 된다
- **검증:** 시험: 출하 상태와 네임스페이스를 만들고 연결한 뒤에 CNTRLTYPE이 3h인 컨트롤러에 CNS 02h를 요청하면 목록이 늘 비어 있다
- **출처:** S7.1.2-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.CNTRLTYPE == 'Admin'` | `Ctrl.AttachedCount == 0` | 증명됨 |

### NVME-EXE-015 Administrative 컨트롤러가 든 연결 목록의 거부

**If** Namespace Attachment 명령의 컨트롤러 목록에 Administrative 컨트롤러가 들어 있으면, 컨트롤러는 명령을 `CtrlListInvalid` 상태로 완료해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 연결을 허용하면 관리용 컨트롤러가 사용자 데이터에 접근할 수 있게 된다
- **검증:** 시험: 목록에 Administrative 컨트롤러의 CNTLID를 넣은 연결 명령이 1h/1Ch로 끝나고 그 컨트롤러의 활성 네임스페이스 목록이 비어 있다
- **출처:** S7.1.2-02, X5.19.1-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'NsAttach' and cmd.ListHasAdmin` | `cqe.status`로 `CtrlListInvalid` 보고 | 조건부 증명 |

### NVME-EXE-016 Administrative 컨트롤러의 필수 Admin 명령

**Where** 컨트롤러가 Administrative 컨트롤러인 경우, **When** Get Log Page 명령이나 Identify 명령을 받으면, 컨트롤러는 `InvalidOpcode` 상태로 완료하지 않아야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 관리 도구가 컨트롤러의 종류와 상태를 알아내는 데 필요하다
- **검증:** 시험: CNTRLTYPE이 3h인 컨트롤러에서 opcode 02h와 06h가 0h/01h로 끝나지 않는다
- **출처:** S7.1.2-03, S7.1.2-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.CNTRLTYPE == 'Admin' and cmd.op in {'GetLogPage','Identify'}` | `cqe.status != 'InvalidOpcode'` | 조건부 증명 |

### NVME-EXE-017 Administrative 컨트롤러의 이벤트 요청 지원

**Where** Administrative 컨트롤러가 Telemetry 로그나 Firmware Commit이나 SMART의 Critical Warning을 지원하는 경우, **When** `AER` 명령을 받으면, 컨트롤러는 `InvalidOpcode` 상태로 완료하지 않아야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 세 기능은 상태가 바뀌었음을 비동기 이벤트로 알린다
- **검증:** 시험: OACS 비트 2만 1인 Administrative 컨트롤러와 LPA 비트 3만 1인 Administrative 컨트롤러가 모두 opcode 0Ch를 0h/01h로 끝내지 않는다
- **출처:** S7.1.2-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.CNTRLTYPE == 'Admin' and AdminNeedsAer and cmd.op == 'AER'` | `cqe.status != 'InvalidOpcode'` | 조건부 증명 |

### NVME-EXE-018 Administrative 컨트롤러의 금지된 Admin 명령

**Where** 컨트롤러가 Administrative 컨트롤러인 경우, **If** I/O 큐를 만들거나 지우는 명령이나 Get LBA Status 명령을 받으면, 컨트롤러는 명령을 `InvalidOpcode` 상태로 완료해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** I/O 큐와 논리 블록 상태는 이 종류의 컨트롤러에 없는 대상이다
- **검증:** 시험: CNTRLTYPE이 3h인 컨트롤러에서 opcode 00h와 01h와 04h와 05h와 86h가 모두 0h/01h로 끝난다
- **출처:** S7.1.2-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.CNTRLTYPE == 'Admin' and cmd.op in {'DeleteIOSQ','CreateIOSQ','DeleteIOCQ','CreateIOCQ','GetLbaStatus'}` | `cqe.status`로 `InvalidOpcode` 보고 | 조건부 증명 |

### NVME-EXE-019 Administrative 컨트롤러의 필수 로그

**Where** 컨트롤러가 Administrative 컨트롤러인 경우, 컨트롤러는 Error Information 로그와 Commands Supported and Effects 로그를 지원해야 한다

- **분류:** 기능 · 필수 · EARS 선택 기능
- **근거:** 지원하는 명령이 컨트롤러마다 달라 호스트가 목록을 조회할 방법이 있어야 한다
- **검증:** 시험: CNTRLTYPE이 3h인 컨트롤러에서 로그 01h와 05h의 요청이 0h/00h로 끝나고 LPA 비트 1이 1이다
- **출처:** S7.1.2-07

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.CNTRLTYPE == 'Admin'` | `Impl.LID_Error and IDC.LPA_CmdEffects` | 증명됨 |

### NVME-EXE-020 Administrative 컨트롤러의 금지된 로그

**Where** 컨트롤러가 Administrative 컨트롤러인 경우, 컨트롤러는 Asymmetric Namespace Access, LBA Status Information, Reservation Notification 로그를 지원하지 않아야 한다

- **분류:** 기능 · 필수 · EARS 선택 기능
- **근거:** 세 로그는 연결된 네임스페이스가 있어야 내용이 생긴다
- **검증:** 시험: CNTRLTYPE이 3h인 컨트롤러에서 로그 0Ch와 0Eh와 80h의 요청이 1h/09h로 끝난다
- **출처:** S7.1.2-07

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.CNTRLTYPE == 'Admin'` | `not Impl.LID_ANA and not Impl.LID_LbaStatus and not Impl.LID_ResvNotification` | 증명됨 |

### NVME-EXE-021 Administrative 컨트롤러의 금지된 기능

**Where** 컨트롤러가 Administrative 컨트롤러인 경우, 컨트롤러는 기능 식별자 01h, 03h, 05h, 06h, 07h, 0Ah, 15h인 기능을 지원하지 않아야 한다

- **분류:** 기능 · 필수 · EARS 선택 기능
- **근거:** 일곱 기능은 I/O 큐나 연결된 네임스페이스의 동작을 바꾼다
- **검증:** 시험: CNTRLTYPE이 3h인 컨트롤러에서 일곱 기능의 Get Features와 Set Features가 0h/02h로 끝난다
- **출처:** S7.1.2-08

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.CNTRLTYPE == 'Admin' and FV.FID in {'Arbitration','LbaRange','ErrorRecovery','VWC','NumQueues','WriteAtomicity','LbaStatusInfo'}` | `not FV.Supported` | 증명됨 |

### NVME-EXE-022 Administrative 컨트롤러의 이벤트 설정 기능

**Where** Administrative 컨트롤러가 Telemetry 로그나 Firmware Commit이나 SMART의 Critical Warning을 지원하는 경우, 컨트롤러는 Asynchronous Event Configuration 기능을 지원해야 한다

- **분류:** 기능 · 필수 · EARS 선택 기능
- **근거:** 호스트가 받을 이벤트를 고를 수 있어야 한다
- **검증:** 시험: OACS 비트 2가 1인 Administrative 컨트롤러에서 기능 0Bh의 Set Features가 0h/00h로 끝난다
- **출처:** S7.1.2-08

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.CNTRLTYPE == 'Admin' and AdminNeedsAer and FV.FID == 'AsyncEventCfg'` | `FV.Supported` | 증명됨 |

### NVME-EXE-023 Administrative 컨트롤러가 영속 로그에 남기지 않는 기능

**Where** 컨트롤러가 Administrative 컨트롤러인 경우, 컨트롤러는 기능 식별자 01h, 03h, 05h, 06h, 07h, 0Ah, 0Eh, 13h인 기능의 설정을 Persistent Event Log에 기록하지 않아야 한다

- **분류:** 기능 · 필수 · EARS 선택 기능
- **근거:** 지원하지 않는 기능의 이벤트가 있으면 로그를 읽는 도구가 잘못 해석한다
- **검증:** 시험: Administrative 컨트롤러의 Persistent Event Log에 여덟 식별자의 Set Feature 이벤트가 없다
- **출처:** S7.1.2-08

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.CNTRLTYPE == 'Admin' and FV.FID in {'Arbitration','LbaRange','ErrorRecovery','VWC','NumQueues','WriteAtomicity','Timestamp','PLMConfig'}` | `not FV.Logged` | 증명됨 |

### NVME-EXE-024 Administrative 컨트롤러가 영속 로그에 남기지 않도록 권고된 기능

**Where** 컨트롤러가 Administrative 컨트롤러인 경우, 컨트롤러는 기능 식별자 02h, 0Bh, 80h인 기능의 설정을 Persistent Event Log에 기록하지 않는 것이 권고된다

- **분류:** 기능 · 권고 · EARS 선택 기능
- **근거:** 운영 중에 되풀이되는 설정은 장애 분석에 도움이 되지 않으면서 로그의 공간을 쓴다
- **검증:** 시험: Administrative 컨트롤러에서 세 기능을 설정한 뒤 읽은 Persistent Event Log에 해당 식별자의 Set Feature 이벤트가 없다
- **출처:** S7.1.2-08

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.CNTRLTYPE == 'Admin' and FV.FID in {'PowerMgmt','AsyncEventCfg','SwProgress'}` | `not FV.Logged` | 증명됨 |

### NVME-EXE-025 기능을 지원할 때의 Set Features와 Get Features

**Where** Administrative 컨트롤러가 기능을 하나라도 지원하는 경우, **When** Set Features 명령이나 Get Features 명령을 받으면, 컨트롤러는 `InvalidOpcode` 상태로 완료하지 않아야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 두 명령이 없으면 지원하는 기능을 읽거나 바꿀 수 없다
- **검증:** 시험: 기능 04h만 지원하는 Administrative 컨트롤러에서 opcode 09h와 0Ah가 0h/01h로 끝나지 않는다
- **출처:** S7.1.2-09

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.CNTRLTYPE == 'Admin' and FV.Supported and cmd.op in {'SetFeatures','GetFeatures'}` | `cqe.status != 'InvalidOpcode'` | 조건부 증명 |

### NVME-EXE-026 별도 메타데이터 버퍼의 주소 지정

**When** 메타데이터를 별도 버퍼로 전송하고 PSDT가 `PRP`나 `SGL`인 명령을 만들면, 호스트는 `cmd.MPTR`에 메타데이터 버퍼의 시작 주소를 넣어야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** 데이터 포인터는 메타데이터의 위치를 알려 주지 않으므로 이 필드가 비면 컨트롤러가 엉뚱한 메모리에 접근한다
- **검증:** 시험: 메타데이터 8바이트를 별도로 전송하는 형식에서 Read가 끝난 뒤 메타데이터가 MPTR에 넣은 버퍼에만 기록된다
- **출처:** S7.2.2-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `HasSepMeta and cmd.PSDT in {'PRP','SGL'}` | `cmd.MPTR == Host.MetaAddr` | 조건부 증명 |

### NVME-EXE-027 결합 명령의 같은 네임스페이스

**When** Compare and Write 결합 명령의 둘째 명령인 `Write`를 만들면, 호스트는 `cmd.NSID`를 첫 명령의 NSID와 같게 설정해야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** 비교한 네임스페이스와 쓰는 네임스페이스가 다르면 비교 결과가 쓰기를 보호하지 못한다
- **검증:** 시험: 호스트가 만든 모든 Compare and Write 쌍에서 두 명령의 CDW1이 같다
- **출처:** S7.2.5.2-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'Write' and cmd.FUSE == 'Second'` | `cmd.NSID == Fuse.PeerNSID` | 조건부 증명 |

### NVME-EXE-030 Admin 완료 큐 인터럽트의 지연 금지

컨트롤러는 Admin 완료 큐의 인터럽트를 일부러 미루지 않는 것이 권고된다

- **분류:** 성능 · 권고 · EARS 상시
- **근거:** Admin 명령은 수가 적어 병합할 항목이 모이지 않으므로 미루면 초기화와 관리 동작이 늦어진다
- **검증:** 시험: 병합 시간 25.5ms와 병합 항목 수 256을 설정한 뒤 보낸 Admin 명령 하나의 인터럽트가 병합을 끈 때와 같은 지연으로 온다
- **출처:** S7.5-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `Int.AdminHeld == 0` | 증명됨 |

### NVME-EXE-031 인터럽트 상태 비트의 값

**While** 핀 기반 인터럽트나 MSI를 사용하는 동안, 컨트롤러는 인터럽트를 켠(IEN이 1인) 완료 큐 가운데 그 벡터를 쓰는 큐에 확인하지 않은 항목이 있고 INTM 비트가 0이면 그 벡터의 `IS.Bit`를 1로 아니면 0으로 두어야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 이 비트가 인터럽트 선과 MSI 메시지를 모두 결정한다
- **검증:** 시험: 항목 하나를 게시한 채 INTMS로 가리면 선이 비활성이 되고 INTMC로 풀면 다시 활성이 되며 Head Doorbell을 쓰면 비활성이 된다. IEN이 0인 큐에만 항목이 있으면 선이 활성이 되지 않는다
- **출처:** X7.5.1-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `WireOrMsi` | `IS.Bit == (IntPending and not Int.Masked)` | 증명됨 |

### NVME-EXE-032 핀 기반 인터럽트 선의 구동

**While** 핀 기반 인터럽트를 사용하는 동안, 컨트롤러는 인터럽트 선을 `IS.Bit`가 1인 동안에만 활성 상태로 구동해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 핀 기반 인터럽트는 수준으로 알리므로 처리할 항목이 남아 있으면 선이 계속 활성이어야 한다
- **검증:** 시험: 항목 3개 가운데 2개만 확인하면 선이 활성으로 남고 셋째를 확인하면 비활성이 된다
- **출처:** S7.5.1-01, S7.5.1-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Int.Mode == 'Pin'` | `Int.LineActive == IS.Bit` | 증명됨 |

### NVME-EXE-033 새 완료 큐 항목에 대한 MSI 전송

**While** MSI를 사용하는 동안, **When** 인터럽트를 켠(IEN이 1인) 완료 큐가 쓰고 INTM으로 가리지 않은 벡터에 확인하지 않은 항목이 없다가 생기면, 컨트롤러는 그 벡터의 MSI 메시지를 새로 보내야 한다

- **분류:** 인터페이스 · 필수 · EARS 복합
- **근거:** MSI는 변화가 있을 때만 알리므로 한 번 놓치면 호스트가 항목을 발견하지 못한다
- **검증:** 시험: 벡터 0과 벡터 1에 차례로 항목을 게시하면 벡터 0의 항목을 확인하지 않았어도 벡터 1의 메시지가 따로 온다
- **출처:** S7.5.1-01, S7.5.1-02, S7.5.1-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Int.Mode in {'MSI1','MSIn'} and rise(IntPending) and not Int.Masked and not MMASK.MASK` | `Int.Sent == 'MSI'` | 증명됨 |

### NVME-EXE-034 마스크를 풀 때의 MSI 전송

**While** MSI를 사용하는 동안, **When** 인터럽트를 켠(IEN이 1인) 완료 큐에 확인하지 않은 항목이 있는 벡터의 INTM 비트가 1에서 0으로 바뀌면, 컨트롤러는 그 벡터의 MSI 메시지를 보내야 한다

- **분류:** 인터페이스 · 필수 · EARS 복합
- **근거:** 가려 둔 동안 생긴 항목을 호스트가 마스크를 푼 뒤에 알 수 있다
- **검증:** 시험: INTMS로 벡터 3을 가린 채 항목을 게시하면 메시지가 없고 INTMC에 08h를 쓰면 메시지가 한 번 온다
- **출처:** S7.5.1-02, S7.5.1-01, S7.5.1-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Int.Mode in {'MSI1','MSIn'} and fall(Int.Masked) and IntPending and not MMASK.MASK` | `Int.Sent == 'MSI'` | 증명됨 |

### NVME-EXE-113 항목 일부만 확인했을 때의 MSI 전송

**While** MSI를 사용하는 동안, **When** 호스트가 INTM으로 가리지 않은 벡터의 항목 일부를 확인했는데 인터럽트를 켠(IEN이 1인) 완료 큐에 확인하지 않은 항목이 남아 있으면, 컨트롤러는 그 벡터의 MSI 메시지를 새로 보내야 한다

- **분류:** 인터페이스 · 필수 · EARS 복합
- **근거:** 호스트가 확인하는 사이에 도착한 항목이 알려지지 않은 채 남는 것을 막는다
- **검증:** 시험: 마스크를 쓰지 않는 호스트가 게시된 항목 4개 가운데 2개만 Head Doorbell로 확인하면 같은 벡터의 MSI가 한 번 더 관찰되고 나머지 2개까지 확인하면 더 오지 않는다
- **출처:** S7.5.1-01, S7.5.1-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Int.Mode in {'MSI1','MSIn'} and Host.IntAcked > 0 and IntPending and not Int.Masked and not MMASK.MASK` | `Int.Sent == 'MSI'` | 증명됨 |

### NVME-EXE-088 상태 비트의 일부가 지워질 때의 MSI 전송

**While** MSI를 사용하고 살펴보는 벡터의 `IS.Bit`가 1로 남아 있는 동안, **When** 다른 벡터의 상태 비트가 1에서 0으로 바뀌면, 컨트롤러는 비트가 남아 있는 벡터의 MSI 메시지를 새로 보내야 한다

- **분류:** 인터페이스 · 필수 · EARS 복합
- **근거:** 변화만 알리는 MSI에서 호스트가 항목의 일부만 확인하고 처리를 끝내면 남은 항목을 알 방법이 없다
- **검증:** 시험: 벡터 0과 벡터 1에 항목을 하나씩 게시한 뒤 벡터 0의 항목만 확인하면 벡터 1의 메시지가 한 번 더 온다
- **출처:** X7.5.1-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Int.Mode in {'MSI1','MSIn'} and pre(IS.Bit) and IntPending and not Int.Masked and IS.OtherCleared and not MMASK.MASK` | `Int.Sent == 'MSI'` | 증명됨 |

### NVME-EXE-035 인터럽트 해제를 위한 전체 확인

**While** 핀 기반 인터럽트나 MSI를 사용하는 동안, **When** 한 벡터의 인터럽트를 해제하려 하면, 호스트는 그 벡터에 연결된 모든 완료 큐의 확인하지 않은 항목을 Head Doorbell을 써서 하나도 남김없이 확인해 주어야 한다

- **분류:** 인터페이스 · 필수 · EARS 복합
- **근거:** 항목이 하나라도 남으면 상태 비트가 1로 남아 핀은 계속 활성이고 MSI에서는 남은 비트 때문에 메시지가 다시 올 수 있다
- **검증:** 시험: 한 벡터를 함께 쓰는 완료 큐 두 개에 항목이 있을 때 호스트가 두 큐의 Head Doorbell을 모두 쓴다
- **출처:** S7.5.1-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `WireOrMsi and Host.WantsIntClear` | `Host.CqAcked == Int.CqUnacked` | 증명됨 |

### NVME-EXE-036 인터럽트 서비스 루틴에서 가리기

**While** 핀 기반 인터럽트나 MSI를 사용하는 동안, **When** 인터럽트 서비스 루틴을 실행하면, 호스트는 루틴을 마치기 전에 해당 벡터를 `INTMS` 레지스터로 가리는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 복합
- **근거:** 지연 처리 루틴이 항목을 처리하는 동안 같은 인터럽트가 되풀이되지 않는다
- **검증:** 시험: 벡터 3의 서비스 루틴이 끝나기 전에 INTMS에 08h를 쓴 기록이 있다
- **출처:** S7.5.1.1-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `WireOrMsi and pre(Host.IntStep) == 'Isr' and Host.IntStep != 'Isr'` | `Int.Masked` | 증명됨 |
| C2 | `WireOrMsi and Host.IntStep == 'Isr' and rise(Int.Masked)` | `Int.MaskVia == 'Register'` | 증명됨 |

### NVME-EXE-037 지연 처리 루틴의 전체 처리

**While** 핀 기반 인터럽트나 MSI를 사용하는 동안, **When** 지연 처리 루틴을 끝내면, 호스트는 벡터에 연결된 모든 완료 큐의 항목을 처리하고 Head Doorbell을 써서 확인해 두는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 복합
- **근거:** 확인하지 않은 항목이 남으면 마스크를 풀자마자 같은 항목으로 인터럽트가 다시 생긴다
- **검증:** 시험: 항목 5개를 처리한 루틴이 끝날 때 해당 큐의 Head Doorbell에 5만큼 나아간 값이 쓰여 있다
- **출처:** S7.5.1.1-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `WireOrMsi and Host.IntStep == 'Finish'` | `Host.CqAcked == Int.CqUnacked` | 증명됨 |

### NVME-EXE-038 처리를 마친 뒤 마스크 풀기

**While** 핀 기반 인터럽트나 MSI를 사용하는 동안, **When** 완료 큐 항목을 모두 처리하고 지연 처리 루틴을 끝내면, 호스트는 해당 벡터의 마스크를 `INTMC` 레지스터로 푸는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 복합
- **근거:** 마스크가 남으면 이후에 게시되는 항목의 인터럽트를 받지 못한다
- **검증:** 시험: 벡터 3의 지연 처리 루틴이 끝날 때 INTMC에 08h를 쓴 기록이 있고 다음 항목에서 인터럽트가 온다
- **출처:** S7.5.1.1-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `WireOrMsi and Host.IntStep == 'Finish'` | `not Int.Masked and Int.MaskVia == 'Register'` | 증명됨 |

### NVME-EXE-039 MSI 항목 처리 중의 마스크 유지

**While** MSI를 사용하고 지연 처리 루틴에서 완료 큐 항목을 처리하는 동안, 호스트는 해당 벡터를 `INTMS`와 `INTMC`가 다루는 마스크로 가려 두는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 상태
- **근거:** 처리하는 동안 오는 메시지는 불필요한 인터럽트나 놓치는 인터럽트의 원인이 된다
- **검증:** 시험: 단일 메시지와 다중 메시지 MSI에서 항목을 처리하는 동안 새 항목을 게시해도 메시지가 오지 않는다
- **출처:** S7.5.1.1-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Int.Mode in {'MSI1','MSIn'} and Host.IntStep == 'Deferred'` | `Int.Masked and Int.MaskVia != 'MsixTable'` | 증명됨 |

### NVME-EXE-040 요청하는 MSI 벡터 수의 표현

**Where** MSI Capability를 지원하는 경우, 컨트롤러는 `MC.MMC`를 요청하는 벡터 수 이상인 가장 작은 2의 거듭제곱의 지수로 보고해야 한다

- **분류:** 인터페이스 · 필수 · EARS 선택 기능
- **근거:** 필드는 2의 거듭제곱만 나타낼 수 있으며 작게 보고하면 필요한 벡터를 받지 못한다
- **검증:** 시험: 벡터 1, 2, 3, 4, 5, 32개를 요청하는 구성이 각각 000b, 001b, 010b, 010b, 011b, 101b를 보고한다
- **출처:** S7.5.1.1-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.MSI` | `Impl.MsiVectors <= pow2(MC.MMC) and pow2(MC.MMC) < 2 * Impl.MsiVectors` | 증명됨 |

### NVME-EXE-089 가려진 MSI-X 벡터의 전송 금지

**While** MSI-X를 사용하고 `MXC.FM`이나 벡터의 마스크 비트 `MTAB.VectorMask`가 1인 동안, 컨트롤러는 그 벡터의 MSI-X 메시지를 보내지 않아야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 호스트가 항목을 처리하는 동안 인터럽트가 끼어들지 않게 하려고 가려 둔 것이다
- **검증:** 시험: Function Mask만 1로 한 경우와 벡터 마스크만 1로 한 경우에 각각 항목을 게시해도 메시지가 오지 않는다
- **출처:** X7.5.2-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `MsixOn and MsixMasked` | `Int.Sent != 'MSIX'` | 증명됨 |

### NVME-EXE-105 설정된 방식으로만 알리는 인터럽트

**Where** PCI Express로 연결된 경우, 컨트롤러는 호스트가 `Int.Mode`로 설정한 인터럽트 방식의 수단으로만 인터럽트를 알려야 한다

- **분류:** 인터페이스 · 필수 · EARS 선택 기능
- **근거:** 호스트는 설정한 방식의 처리 루틴만 준비한다
- **검증:** 시험: 핀 기반과 MSI와 MSI-X로 차례로 설정하고 완료를 만들면 각 구간의 버스 기록에 그 방식의 알림만 나타난다
- **출처:** X7.5-A, X2.3.2-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.Transport == 'PCIe' and Int.Mode == 'Pin'` | `Int.Sent in {'None','INTx'}` | 증명됨 |
| C2 | `Impl.Transport == 'PCIe' and Int.Mode in {'MSI1','MSIn'}` | `Int.Sent in {'None','MSI'}` | 증명됨 |
| C3 | `Impl.Transport == 'PCIe' and Int.Mode == 'MSIX'` | `Int.Sent in {'None','MSIX'}` | 증명됨 |

### NVME-EXE-090 가려진 MSI-X 벡터의 대기 비트

**While** MSI-X를 사용하고 `MXC.FM`이나 벡터의 마스크 비트 `MTAB.VectorMask`가 1인 동안, **When** 그 벡터의 인터럽트를 알려야 하는 일이 생겼거나 이미 대기하고 있으면, 컨트롤러는 MSI-X PBA에서 그 벡터의 대기 비트 `MPBA.Pending`을 1로 두어야 한다

- **분류:** 인터페이스 · 필수 · EARS 복합
- **근거:** 가려 둔 동안 생긴 인터럽트를 기록하지 않으면 마스크를 푼 뒤에도 알릴 수 없다
- **검증:** 시험: 벡터 2를 가린 채 항목을 게시하면 PBA의 비트 2가 1로 읽히고 항목을 더 게시해도 1로 남는다
- **출처:** X7.5.2-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `MsixOn and MsixMasked and (Int.Due or pre(MPBA.Pending)) and not AnyReset` | `MPBA.Pending` | 증명됨 |

### NVME-EXE-091 마스크가 풀린 MSI-X 벡터의 전송

**While** MSI-X를 사용하고 `MXC.FM`과 벡터의 마스크 비트 `MTAB.VectorMask`가 모두 0인 동안, **When** 그 벡터의 대기 비트가 1이거나 인터럽트를 새로 알려야 하면, 컨트롤러는 그 벡터의 MSI-X 메시지를 보내고 대기 비트 `MPBA.Pending`을 0으로 두어야 한다

- **분류:** 인터페이스 · 필수 · EARS 복합
- **근거:** 가려 둔 동안 미룬 인터럽트를 호스트가 마스크를 푼 뒤에 받을 수 있다
- **검증:** 시험: 벡터 2를 가린 채 항목을 게시하고 마스크를 풀면 메시지가 한 번 오고 PBA의 비트 2가 0으로 읽힌다
- **출처:** X7.5.2-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `MsixOn and not MsixMasked and (Int.Due or pre(MPBA.Pending)) and not AnyReset` | `Int.Sent == 'MSIX' and not MPBA.Pending` | 증명됨 |

### NVME-EXE-042 컨트롤러 단위 기능의 조회

**When** 컨트롤러에 적용되는 기능의 현재 값을 읽는 Get Features 명령이 성공하면, 컨트롤러는 NSID가 0h인지 FFFFFFFFh인지 유효한 네임스페이스 번호인지와 관계없이 컨트롤러의 현재 값을 돌려주어야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 값이 하나뿐이므로 어느 네임스페이스를 지정해도 답이 같다
- **검증:** 시험: 기능 04h를 설정한 뒤 NSID 0h와 1h와 FFFFFFFFh로 읽은 값이 모두 설정한 값이다
- **출처:** S7.8-01, S7.8-02, X5.13-A, X5.13.1-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `GetsCurrent and not FV.NsScope and cmd.NsidKind != 'Invalid' and not FvMoves` | `FV.Shown == pre(FV.Current)` | 증명됨 |

### NVME-EXE-043 컨트롤러 단위 기능에 네임스페이스를 지정한 설정

**If** 컨트롤러에 적용되는 기능에 대해 NSID가 유효한 네임스페이스 번호인 Set Features 명령을 받으면, 컨트롤러는 명령을 `FeatNotNsSpecific` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 호스트가 한 네임스페이스만 바꾼다고 생각한 채 컨트롤러 전체의 동작을 바꾸는 일을 막는다
- **검증:** 시험: 기능 04h의 Set Features를 연결된 NSID와 연결되지 않은 유효한 NSID로 보내면 모두 1h/0Fh로 끝나고 값이 그대로이다
- **출처:** S7.8-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SetsWatched and FV.Supported and not FV.NsScope and cmd.NsidKind in {'Active','Inactive','Unallocated'}` | `cqe.status`로 `FeatNotNsSpecific` 보고 | 조건부 증명 |

### NVME-EXE-045 네임스페이스별 기능의 조회

**When** 네임스페이스에 적용되는 기능에 대해 NSID가 활성 네임스페이스인 Get Features 명령이 현재 값을 읽고 성공하면, 컨트롤러는 지정한 네임스페이스의 현재 값을 돌려주어야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 다른 네임스페이스의 값을 돌려주면 호스트가 보호 상태나 예약 설정을 잘못 판단한다
- **검증:** 시험: NSID 1만 쓰기 보호로 설정한 뒤 기능 84h를 NSID 1과 2로 읽으면 001b와 000b가 온다
- **출처:** S7.8-03, X5.13-A, X5.13.1-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `GetsCurrent and FV.NsScope and cmd.NsidKind == 'Active' and cmd.NSID == FV.NSID and not FvMoves` | `FV.Shown == pre(FV.Current)` | 증명됨 |

### NVME-EXE-046 모든 네임스페이스에 대한 기능 설정

**When** 네임스페이스에 적용되는 기능에 대해 NSID가 FFFFFFFFh인 Set Features 명령이 성공하면, 컨트롤러는 자신에게 연결된 모든 네임스페이스의 `FV.Current`를 명령이 지정한 값으로 바꾸어야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 일부 네임스페이스에만 적용되면 호스트가 전체 설정이 끝났다고 잘못 판단한다
- **검증:** 시험: 네임스페이스 3개가 연결된 상태에서 기능 82h를 NSID FFFFFFFFh로 설정한 뒤 예약을 지원하는 각 NSID에서 같은 값이 읽힌다
- **출처:** S7.8-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SetsWatched and Done and FV.NsScope and cmd.NsidKind == 'Broadcast' and FV.NsAttached and not FvAdjusted and (FV.NsResv or FV.FID not in {'ResvNotMask','ResvPersist'})` | `FV.Current == SF.Value` | 조건부 증명 |

### NVME-EXE-047 모든 네임스페이스에 대한 기능 조회의 거부

**If** 예약 기능이 아닌 네임스페이스별 기능에 대해 NSID가 FFFFFFFFh인 Get Features 명령을 받으면, 컨트롤러는 명령을 `InvalidNsOrFormat` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 네임스페이스마다 값이 다를 수 있어 하나의 응답으로 답할 수 없다
- **검증:** 시험: 기능 84h의 Get Features를 NSID FFFFFFFFh로 보내면 0h/0Bh로 끝난다
- **출처:** S7.8-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IsGetF and FV.Supported and FV.NsScope and cmd.NsidKind == 'Broadcast' and FV.FID not in {'ResvNotMask','ResvPersist'}` | `cqe.status`로 `InvalidNsOrFormat` 보고 | 조건부 증명 |

### NVME-EXE-048 네임스페이스별 기능에서 유효하지 않은 NSID의 거부

**If** 네임스페이스에 적용되는 기능에 대해 NSID가 0h이거나 유효 범위를 벗어난 Set Features 명령이나 Get Features 명령을 받으면, 컨트롤러는 명령을 `InvalidNsOrFormat` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 값을 적용하거나 읽을 네임스페이스가 존재할 수 없다
- **검증:** 시험: NN이 16인 장치에서 기능 84h를 NSID 0h와 17로 읽거나 쓰면 모두 0h/0Bh로 끝난다
- **출처:** S7.8-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `(SetsWatched or IsGetF) and FV.Supported and FV.NsScope and cmd.NsidKind in {'Zero','Invalid'}` | `cqe.status`로 `InvalidNsOrFormat` 보고 | 조건부 증명 |

### NVME-EXE-049 네임스페이스별 기능에서 연결되지 않은 NSID의 거부

**If** 네임스페이스에 적용되는 기능에 대해 NSID가 유효하지만 컨트롤러에 연결되지 않은 Set Features 명령이나 Get Features 명령을 받으면, 컨트롤러는 명령을 `InvalidField` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 연결되지 않은 네임스페이스의 설정을 다른 호스트가 바꾸지 못하게 한다
- **검증:** 시험: 할당만 되고 연결되지 않은 NSID로 기능 84h를 읽거나 쓰면 0h/02h로 끝난다
- **출처:** S7.8-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `(SetsWatched or IsGetF) and FV.Supported and FV.NsScope and cmd.NsidKind in {'Inactive','Unallocated'}` | `cqe.status`로 `InvalidField` 보고 | 조건부 증명 |

### NVME-EXE-050 지원하지 않는 기능 식별자의 거부

**If** 지원하지 않는 기능 식별자를 지정한 Set Features 명령이나 Get Features 명령을 받으면, 컨트롤러는 명령을 `InvalidField` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 호스트가 선택 기능의 지원 여부를 이 상태로 판별한다
- **검증:** 시험: 예약된 기능 식별자 7Fh와 지원하지 않는 선택 기능의 읽기와 쓰기가 모두 0h/02h로 끝난다
- **출처:** S7.8-07

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `(SetsWatched or IsGetF) and not FV.Supported` | `cqe.status`로 `InvalidField` 보고 | 조건부 증명 |

### NVME-EXE-051 NVM 서브시스템 이름의 날짜

**Where** NVM 서브시스템의 이름이 날짜와 역순 도메인 이름을 쓰는 형식인 경우, NVM 서브시스템은 이름을 정한 기관이 그 도메인 이름을 소유하던 기간에 드는 그레고리력의 연월을 날짜로 써야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 도메인의 주인이 바뀌어도 날짜로 이름을 정한 기관을 구별할 수 있다
- **검증:** 검사: SUBNQN의 yyyy-mm이 도메인 등록 기록의 시작 월 이상이고 소유가 끝난 월 이하이다
- **출처:** S7.9-01, X7.9-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.SUBNQN_Form == 'Domain'` | `Impl.DomainFrom <= IDC.SUBNQN_Month <= Impl.DomainTo` | 증명됨 |

### NVME-EXE-052 호스트 이름의 날짜

**Where** 호스트의 이름이 날짜와 역순 도메인 이름을 쓰는 형식인 경우, 호스트는 이름을 정한 기관이 그 도메인 이름을 소유하던 기간에 드는 그레고리력의 연월을 날짜로 써야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 도메인의 주인이 바뀌어도 날짜로 이름을 정한 기관을 구별할 수 있다
- **검증:** 검사: 호스트 NQN의 yyyy-mm이 도메인 등록 기록의 시작 월 이상이고 소유가 끝난 월 이하이다
- **출처:** S7.9-01, X7.9-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `HostNqn.Form == 'Domain'` | `HostNqn.OwnFrom <= HostNqn.Month <= HostNqn.OwnTo` | 증명됨 |

### NVME-EXE-053 NVM 서브시스템 이름의 날짜 표기

**Where** NVM 서브시스템의 이름이 날짜와 역순 도메인 이름을 쓰는 형식인 경우, NVM 서브시스템은 날짜를 연도 네 자리와 붙임표와 월 두 자리로 빠짐없이 써야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 이름은 바이트 단위로 비교하므로 자릿수를 줄이면 다른 이름이 된다
- **검증:** 시험: SUBNQN의 바이트 4~11이 정규식 [0-9]{4}-[0-9]{2}[.]과 맞는다
- **출처:** S7.9-02, X7.9-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.SUBNQN_Form == 'Domain'` | `IDC.SUBNQN_YearDigits == 4 and IDC.SUBNQN_Dash and IDC.SUBNQN_MonthDigits == 2` | 증명됨 |

### NVME-EXE-054 호스트 이름의 날짜 표기

**Where** 호스트의 이름이 날짜와 역순 도메인 이름을 쓰는 형식인 경우, 호스트는 날짜를 연도 네 자리와 붙임표와 월 두 자리로 빠짐없이 써야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 이름은 바이트 단위로 비교하므로 자릿수를 줄이면 다른 이름이 된다
- **검증:** 시험: 호스트 NQN의 바이트 4~11이 정규식 [0-9]{4}-[0-9]{2}[.]과 맞는다
- **출처:** S7.9-02, X7.9-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `HostNqn.Form == 'Domain'` | `HostNqn.YearDigits == 4 and HostNqn.Dash and HostNqn.MonthDigits == 2` | 증명됨 |

### NVME-EXE-055 NVM 서브시스템 이름의 길이 한계

**Where** NVM 서브시스템의 이름을 제공하는 경우, NVM 서브시스템은 끝의 널 문자를 뺀 이름의 길이를 223바이트 이하로 두어야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 이름을 저장하는 필드와 명령은 223바이트까지만 담도록 설계되어 있다
- **검증:** 시험: SUBNQN의 첫 널 문자가 바이트 223 이하의 위치에 있다
- **출처:** S7.9-02, X7.9-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.SUBNQN_Form != 'None'` | `IDC.SUBNQN_Length <= 223` | 증명됨 |

### NVME-EXE-056 호스트 이름의 길이 한계

**Where** 호스트의 이름을 제공하는 경우, 호스트는 끝의 널 문자를 뺀 이름의 길이를 223바이트 이하로 두어야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 이름을 저장하는 필드와 명령은 223바이트까지만 담도록 설계되어 있다
- **검증:** 시험: 223바이트인 호스트 NQN은 받아들이고 224바이트인 이름은 호스트 설정 도구가 거부한다
- **출처:** S7.9-02, X7.9-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `HostNqn.Form != 'None'` | `HostNqn.Length <= 223` | 증명됨 |

### NVME-EXE-057 NVM 서브시스템 이름의 도메인 제한

**Where** NVM 서브시스템의 이름이 날짜와 역순 도메인 이름을 쓰는 형식인 경우, NVM 서브시스템은 역순 도메인 이름으로 org.nvmexpress를 쓰지 않아야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 이 도메인은 UUID 형식과 규격이 정한 이름에 예약되어 있다
- **검증:** 시험: SUBNQN이 org.nvmexpress를 포함하면 그 뒤가 규격이 정한 uuid 형식이다
- **출처:** S7.9-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.SUBNQN_Form == 'Domain'` | `IDC.SUBNQN_Owner != 'NvmExpress'` | 증명됨 |

### NVME-EXE-058 호스트 이름의 도메인 제한

**Where** 호스트의 이름이 날짜와 역순 도메인 이름을 쓰는 형식인 경우, 호스트는 역순 도메인 이름으로 org.nvmexpress를 쓰지 않아야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 이 도메인은 UUID 형식과 규격이 정한 이름에 예약되어 있다
- **검증:** 시험: 호스트 NQN이 org.nvmexpress를 포함하면 그 뒤가 규격이 정한 uuid 형식이다
- **출처:** S7.9-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `HostNqn.Form == 'Domain'` | `HostNqn.Owner != 'NvmExpress'` | 증명됨 |

### NVME-EXE-093 NVM 서브시스템 이름의 부호화와 끝

**Where** NVM 서브시스템의 이름을 제공하는 경우, NVM 서브시스템은 이름을 UTF-8로 부호화하고 마지막 바이트 바로 뒤에 널 문자를 두어야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 부호화가 다르거나 끝이 표시되지 않으면 호스트가 읽은 바이트열이 이름과 달라진다
- **검증:** 시험: SUBNQN의 첫 널 문자 앞까지가 올바른 UTF-8이고 223바이트인 이름에서도 바이트 223이 00h이다
- **출처:** X7.9-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.SUBNQN_Form != 'None'` | `IDC.SUBNQN_Encoding == 'UTF8' and IDC.SUBNQN_NulAt == IDC.SUBNQN_Length` | 증명됨 |

### NVME-EXE-094 호스트 이름의 부호화와 끝

**Where** 호스트의 이름을 제공하는 경우, 호스트는 이름을 UTF-8로 부호화하고 마지막 바이트 바로 뒤에 널 문자를 두어야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 부호화가 다르거나 끝이 표시되지 않으면 컨트롤러가 읽은 바이트열이 이름과 달라진다
- **검증:** 시험: 호스트가 보낸 NQN 필드의 첫 널 문자 앞까지가 올바른 UTF-8이고 223바이트인 이름에서도 그 다음 바이트가 00h이다
- **출처:** X7.9-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `HostNqn.Form != 'None'` | `HostNqn.Encoding == 'UTF8' and HostNqn.NulAt == HostNqn.Length` | 증명됨 |

### NVME-EXE-095 NVM 서브시스템 이름의 시작

**Where** NVM 서브시스템의 이름을 제공하는 경우, NVM 서브시스템은 이름을 문자열 nqn과 마침표로 시작해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 시작 문자열이 있어야 다른 이름 체계와 구별된다
- **검증:** 시험: SUBNQN의 바이트 0~3이 6Eh와 71h와 6Eh와 2Eh이다
- **출처:** X7.9-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.SUBNQN_Form != 'None'` | `IDC.SUBNQN_Prefix == 'Nqn'` | 증명됨 |

### NVME-EXE-096 호스트 이름의 시작

**Where** 호스트의 이름을 제공하는 경우, 호스트는 이름을 문자열 nqn과 마침표로 시작해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 시작 문자열이 있어야 다른 이름 체계와 구별된다
- **검증:** 시험: 호스트 NQN의 바이트 0~3이 6Eh와 71h와 6Eh와 2Eh이다
- **출처:** X7.9-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `HostNqn.Form != 'None'` | `HostNqn.Prefix == 'Nqn'` | 증명됨 |

### NVME-EXE-111 도메인 형식인 NVM 서브시스템 이름의 구성

**Where** NVM 서브시스템의 이름이 도메인 이름을 쓰는 형식인 경우, NVM 서브시스템은 이름을 nqn과 마침표 뒤에 날짜와 마침표와 역순 도메인 이름과 콜론으로 시작하는 문자열이 이 차례로 이어지게 만들어야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 이름을 정한 기관을 이름만으로 가려낼 수 있어야 서로 다른 기관의 이름이 겹치지 않는다
- **검증:** 검사: SUBNQN이 nqn.2014-08.com.example:abc처럼 네 부분이 차례로 놓인 꼴이고 콜론 앞이 이름을 정한 기관의 역순 도메인 이름이다
- **출처:** X7.9-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.SUBNQN_Form == 'Domain'` | `IDC.SUBNQN_Parts == 'Ordered'` | 증명됨 |

### NVME-EXE-112 도메인 형식인 호스트 이름의 구성

**Where** 호스트의 이름이 도메인 이름을 쓰는 형식인 경우, 호스트는 이름을 nqn과 마침표 뒤에 날짜와 마침표와 역순 도메인 이름과 콜론으로 시작하는 문자열이 이 차례로 이어지게 만들어야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 이름을 정한 기관을 이름만으로 가려낼 수 있어야 서로 다른 기관의 이름이 겹치지 않는다
- **검증:** 검사: 호스트가 보낸 이름이 nqn.2014-08.com.example:abc처럼 네 부분이 차례로 놓인 꼴이고 콜론 앞이 이름을 정한 기관의 역순 도메인 이름이다
- **출처:** X7.9-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `HostNqn.Form == 'Domain'` | `HostNqn.Parts == 'Ordered'` | 증명됨 |

### NVME-EXE-097 UUID 형식인 NVM 서브시스템 이름

**Where** NVM 서브시스템의 이름이 UUID를 쓰는 형식인 경우, NVM 서브시스템은 이름을 nqn.2014-08.org.nvmexpress:uuid: 뒤에 UUID 문자열만 이어지는 68바이트로 만들어야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 정해진 앞부분이 없으면 UUID 문자열을 다른 기관이 정한 이름으로 해석한다
- **검증:** 시험: UUID 형식인 SUBNQN의 길이가 68이고 바이트 32~67이 정규식 [0-9a-f]{8}(-[0-9a-f]{4}){3}-[0-9a-f]{12}와 대소문자를 가리지 않고 맞는다
- **출처:** X7.9-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.SUBNQN_Form == 'Uuid'` | `IDC.SUBNQN_Month == 24175 and IDC.SUBNQN_YearDigits == 4 and IDC.SUBNQN_Dash and IDC.SUBNQN_MonthDigits == 2 and IDC.SUBNQN_Owner == 'NvmExpress' and IDC.SUBNQN_Parts == 'Ordered' and IDC.SUBNQN_UuidAt == 32 and IDC.SUBNQN_Length == 68` | 증명됨 |

### NVME-EXE-098 UUID 형식인 호스트 이름

**Where** 호스트의 이름이 UUID를 쓰는 형식인 경우, 호스트는 이름을 nqn.2014-08.org.nvmexpress:uuid: 뒤에 UUID 문자열만 이어지는 68바이트로 만들어야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 정해진 앞부분이 없으면 UUID 문자열을 다른 기관이 정한 이름으로 해석한다
- **검증:** 시험: UUID로 만든 호스트 NQN의 길이가 68이고 바이트 32~67이 정규식 [0-9a-f]{8}(-[0-9a-f]{4}){3}-[0-9a-f]{12}와 대소문자를 가리지 않고 맞는다
- **출처:** X7.9-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `HostNqn.Form == 'Uuid'` | `HostNqn.Month == 24175 and HostNqn.YearDigits == 4 and HostNqn.Dash and HostNqn.MonthDigits == 2 and HostNqn.Owner == 'NvmExpress' and HostNqn.Parts == 'Ordered' and HostNqn.UuidAt == 32 and HostNqn.Length == 68` | 증명됨 |

### NVME-EXE-099 호스트의 이름 비교

**When** 두 NVMe Qualified Name이 같은지 비교하면, 호스트는 대소문자 변환이나 정규화 없이 바이트열이 모두 같으면 같은 이름으로 하나라도 다르면 다른 이름으로 판정해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 문자 처리 방법은 지역 설정마다 달라 같은 두 이름을 호스트마다 다르게 판정하게 된다
- **검증:** 시험: 대소문자 한 글자만 다른 두 이름과 정규화 형식만 다른 두 이름을 호스트가 각각 다른 서브시스템으로 다룬다
- **출처:** X7.9-C

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Nqn.HostCompares` | `Host.NqnSame == (Nqn.CmpA == Nqn.CmpB)` | 증명됨 |

### NVME-EXE-100 컨트롤러의 이름 비교

**When** 두 NVMe Qualified Name이 같은지 비교하면, 컨트롤러는 대소문자 변환이나 정규화 없이 바이트열이 모두 같으면 같은 이름으로 하나라도 다르면 다른 이름으로 판정해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 접근을 허용할 호스트를 이름으로 고르므로 판정이 느슨하면 다른 호스트가 접근한다
- **검증:** 시험: 허용 목록의 이름과 대소문자 한 글자만 다른 호스트 NQN을 컨트롤러가 다른 호스트로 다룬다
- **출처:** X7.9-C

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Nqn.CtrlCompares` | `Ctrl.NqnSame == (Nqn.CmpA == Nqn.CmpB)` | 증명됨 |

### NVME-EXE-059 호스트가 받은 이름의 보존

**When** 컨트롤러에서 NVMe Qualified Name을 받으면, 호스트는 대소문자 변환이나 정규화 없이 받은 바이트열 그대로 사용하는 것이 권고된다

- **분류:** 데이터 · 권고 · EARS 이벤트
- **근거:** 이름은 이진 문자열로 비교하므로 한 바이트만 바뀌어도 다른 서브시스템으로 취급된다
- **검증:** 시험: SUBNQN에 대문자와 결합 문자가 섞여 있어도 호스트가 저장하고 다시 보내는 이름이 바이트 단위로 같다
- **출처:** S7.9-04, S7.9-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Nqn.HostReceives` | `Nqn.HostKept == Nqn.SentByCtrl` | 증명됨 |

### NVME-EXE-060 컨트롤러가 받은 이름의 보존

**When** 호스트에서 NVMe Qualified Name을 받으면, 컨트롤러는 대소문자 변환이나 정규화 없이 받은 바이트열 그대로 사용하는 것이 권고된다

- **분류:** 데이터 · 권고 · EARS 이벤트
- **근거:** 변환하면 접근 제어 목록에 등록된 이름과 달라져 허용된 호스트가 거부되거나 그 반대가 된다
- **검증:** 시험: 대소문자만 다른 두 호스트 NQN을 보내면 컨트롤러가 서로 다른 호스트로 다룬다
- **출처:** S7.9-04, S7.9-06

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Nqn.CtrlReceives` | `Nqn.CtrlKept == Nqn.SentByHost` | 증명됨 |

### NVME-EXE-061 NVM 서브시스템의 고유 식별자 선택

**Where** 컨트롤러가 SUBNQN 필드에 이름을 제공하는 경우, **When** NVM 서브시스템을 서로 구별하면, 호스트는 그 이름을 NVM 서브시스템의 고유 식별자로 쓰는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 복합
- **근거:** 일련번호와 모델 번호만으로는 제조사가 다른 장치가 겹칠 수 있다
- **검증:** 시험: SUBNQN이 같고 경로가 다른 두 컨트롤러를 호스트가 같은 서브시스템으로 묶는다
- **출처:** S7.11-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.SUBNQN_Length > 0 and Host.SubsysIdBy != 'None'` | `Host.SubsysIdBy == 'SUBNQN'` | 증명됨 |

### NVME-EXE-062 이름이 없는 서브시스템의 이름 구성

**Where** 컨트롤러가 SUBNQN 필드에 이름을 제공하지 않는 경우, **When** 호스트가 그 서브시스템의 이름을 만들면, 호스트는 시작 문자열 27바이트 뒤에 PCI Vendor ID, PCI Subsystem Vendor ID, 일련번호, 모델 번호를 차례로 바이트 27, 31, 35, 55부터 두고 바이트 95부터 222까지 공백으로 채우는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 복합
- **근거:** 호스트마다 만드는 방법이 다르면 같은 서브시스템에 서로 다른 이름이 붙는다
- **검증:** 시험: 1.2 규격 장치에 대해 두 운영체제가 만든 223바이트 이름이 서로 같다
- **출처:** S7.11-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.SUBNQN_Length == 0 and Host.SubsysIdBy == 'Built'` | `BuiltNqn.VidAt == 27 and BuiltNqn.SsvidAt == 31 and BuiltNqn.SnAt == 35 and BuiltNqn.MnAt == 55 and BuiltNqn.PadAt == 95 and BuiltNqn.Length == 223` | 증명됨 |

### NVME-EXE-101 한 서브시스템의 같은 고유 식별자

NVM 서브시스템은 자신에 속한 모든 컨트롤러가 같은 NVM 서브시스템 고유 식별자 `Impl.SubsysUid`를 알리게 해야 한다

- **분류:** 데이터 · 필수 · EARS 상시
- **근거:** 호스트가 여러 경로의 컨트롤러를 같은 서브시스템으로 묶는 근거이다
- **검증:** 시험: 한 서브시스템의 모든 컨트롤러에서 읽은 SUBNQN이 바이트 단위로 같고 SUBNQN이 없으면 VID와 SSVID와 SN과 MN이 모두 같다
- **출처:** X7.11-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `Impl.SubsysUid == Impl.PeerSubsysUid` | 증명됨 |

### NVME-EXE-102 이름이 없는 서브시스템의 이름 내용

**Where** 컨트롤러가 SUBNQN 필드에 이름을 제공하지 않는 경우, **When** 호스트가 그 서브시스템의 이름을 만들면, 호스트는 시작 문자열을 nqn.2014-08.org.nvmexpress와 쌍점으로 하고 두 Vendor ID를 네 자리 16진수 ASCII 문자열로, 일련번호와 모델 번호를 보고받은 ASCII 문자열 그대로 넣는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 복합
- **근거:** 번호를 이진수나 10진수로 넣는 호스트가 있으면 같은 서브시스템에 서로 다른 이름이 붙는다
- **검증:** 시험: VID가 144Dh이고 SSVID가 0A01h인 1.2 규격 장치의 이름에서 바이트 27~34가 문자 144D0A01이고 바이트 35~94가 SN과 MN 필드의 60바이트와 같다
- **출처:** S7.11-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.SUBNQN_Length == 0 and Host.SubsysIdBy == 'Built'` | `BuiltNqn.Start == 'Dash' and BuiltNqn.VID == IDC.VID and BuiltNqn.SSVID == IDC.SSVID and BuiltNqn.SN == IDC.SN and BuiltNqn.MN == IDC.MN` | 증명됨 |

### NVME-EXE-063 생성한 네임스페이스의 고유 식별자

**When** 네임스페이스를 생성하는 Namespace Management 명령이 성공하면, 컨트롤러는 새 네임스페이스의 EUI64, NGUID, UUID 가운데 하나 이상에 다른 어떤 네임스페이스와도 겹치지 않는 0이 아닌 값을 주어야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** NSID는 다시 쓰이므로 호스트가 네임스페이스를 영구히 구별할 다른 값이 필요하다
- **검증:** 시험: 네임스페이스 32개를 만들면 저마다 0이 아닌 식별자가 하나 이상 있고 같은 종류의 식별자끼리 겹치지 않는다
- **출처:** S7.11-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'NsMgmt' and cmd.NsOp == 'Create' and Done and NewNs.IdKind == 'EUI64'` | `NewNs.EUI64 != 0 and NewNs.EUI64 != OldNs.EUI64` | 증명됨 |
| C2 | `cmd.op == 'NsMgmt' and cmd.NsOp == 'Create' and Done and NewNs.IdKind == 'NGUID'` | `NewNs.NGUID != 0 and NewNs.NGUID != OldNs.NGUID` | 증명됨 |
| C3 | `cmd.op == 'NsMgmt' and cmd.NsOp == 'Create' and Done and NewNs.IdKind == 'UUID'` | `NewNs.UUID != 0 and NewNs.UUID != OldNs.UUID` | 증명됨 |

### NVME-EXE-064 다른 식별자가 없을 때의 UUID

**If** 네임스페이스의 `IDNS.EUI64`와 `IDNS.NGUID`가 모두 0h이면, 컨트롤러는 그 네임스페이스의 식별 서술자로 유효한 `IDNS.UUID`를 제공해야 한다

- **분류:** 데이터 · 필수 · EARS 이상 상황
- **근거:** 세 식별자가 모두 없으면 호스트가 네임스페이스를 구별할 수 없다
- **검증:** 시험: EUI64와 NGUID가 0인 네임스페이스에 CNS 03h를 요청하면 유형 3h이고 길이가 16인 서술자에 0이 아닌 값이 있다
- **출처:** S7.11-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDNS.EUI64 == 0 and IDNS.NGUID == 0` | `IDNS.UUID != 0` | 증명됨 |

### NVME-EXE-065 삭제한 네임스페이스의 식별자 재사용 금지

**Where** `IDNS.NSFEAT_UIDREUSE`가 1인 경우, **When** 네임스페이스를 생성하는 Namespace Management 명령이 성공하면, 컨트롤러는 삭제된 네임스페이스가 쓰던 0이 아닌 NGUID와 EUI64를 새 네임스페이스에 주지 않아야 한다

- **분류:** 데이터 · 필수 · EARS 복합
- **근거:** 같은 식별자가 다시 나타나면 호스트가 새 네임스페이스를 삭제된 것으로 잘못 알고 이전 데이터를 기대한다
- **검증:** 시험: 네임스페이스의 생성과 삭제를 1000번 되풀이해도 0이 아닌 NGUID와 EUI64가 한 번도 겹치지 않는다
- **출처:** S7.11-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'NsMgmt' and cmd.NsOp == 'Create' and Done and IDNS.NSFEAT_UIDREUSE and DelNs.NGUID != 0` | `NewNs.NGUID != DelNs.NGUID` | 증명됨 |
| C2 | `cmd.op == 'NsMgmt' and cmd.NsOp == 'Create' and Done and IDNS.NSFEAT_UIDREUSE and DelNs.EUI64 != 0` | `NewNs.EUI64 != DelNs.EUI64` | 증명됨 |

### NVME-EXE-066 비활성 타이머의 만료 금지

**While** Keep Alive 타이머의 활성 조건 `KaActive`가 하나라도 성립하지 않는 동안, 컨트롤러는 Keep Alive Timeout을 일으키지 않아야 한다

- **분류:** 신뢰성 · 필수 · EARS 상태
- **근거:** 초기화나 셧다운 중에 만료되면 정상적인 연결이 치명 오류로 끝난다
- **검증:** 시험: KATO를 1초로 둔 채 CC.EN을 0으로 하거나 CC.SHN을 01b로 하거나 KATO를 0으로 한 뒤 10초를 기다려도 CSTS.CFS가 0이다
- **출처:** S7.12-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not pre(KaActive) or not CC.EN or CC.SHN != 'None' or KA.KATO == 0` | `not KA.TimedOut` | 조건부 증명 |

### NVME-EXE-067 타이머를 활성화할 때의 초기값

**While** 활성 조건 `KaActive`가 성립하지 않아 타이머가 활성화를 기다리는 동안, 컨트롤러는 활성화한 때부터 KATO 전체를 세도록 남은 시간 `KA.Left`를 `KA.KATO`로 초기화해 두어야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 이전 구간의 남은 시간을 이어 쓰면 활성화한 직후에 만료될 수 있다
- **검증:** 시험: KATO 2초로 1.9초를 보낸 컨트롤러를 리셋하고 다시 활성화하면 활성화한 때부터 2초 안에는 만료되지 않는다
- **출처:** S7.12-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not pre(KaActive)` | `KA.Left == KA.KATO` | 조건부 증명 |

### NVME-EXE-068 Keep Alive 명령에 따른 구간 재시작

**While** Keep Alive 타이머가 활성인 동안, **When** `KeepAlive` 명령이나 KATO를 지정한 Set Features 명령을 성공으로 완료하면, 컨트롤러는 남은 시간 `KA.Left`를 `KA.KATO`로 되돌려 구간을 다시 시작해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 호스트와 컨트롤러가 같은 사건에서 구간을 세어야 서로 다른 시점에 만료되지 않는다
- **검증:** 시험: KATO 2초에서 1초마다 Keep Alive 명령을 보내면 60초 동안 만료되지 않는다
- **출처:** X7.12-A, X7.12-F

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(KaActive) and Done and (cmd.op == 'KeepAlive' or (cmd.op == 'SetFeatures' and cmd.FID == 'KATO'))` | `KA.Left == KA.KATO` | 조건부 증명 |

### NVME-EXE-085 다른 명령에 영향받지 않는 Keep Alive 타이머

**Where** 트래픽 기반 Keep Alive를 지원하지 않는 경우, **While** Keep Alive 타이머가 활성인 동안, **When** `KeepAlive` 명령도 아니고 성공한 KATO 설정 명령도 아닌 명령을 처리하면, 컨트롤러는 남은 시간 `KA.Left`를 늘리지 않아야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 다른 명령이 구간을 연장하면 호스트의 Keep Alive 동작이 멈춘 것을 제때 알아내지 못한다
- **검증:** 시험: TBKAS가 0이고 KATO가 2초인 컨트롤러에 Keep Alive 없이 Read를 0.1초마다 보내면 마지막 Keep Alive부터 KATO와 타이머 단위 하나가 지난 뒤에 만료된다
- **출처:** X7.12-F

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(KaActive) and not IDC.CTRATT_TBKAS and cmd.op not in {'None','KeepAlive'} and not (cmd.op == 'SetFeatures' and cmd.FID == 'KATO' and Done)` | `KA.Left <= pre(KA.Left)` | 조건부 증명 |

### NVME-EXE-086 구간이 끝나기 전의 만료 금지

**While** Keep Alive 타이머가 활성이고 현재 구간이 시작된 뒤 `KA.KATO`가 지나지 않은 동안, 컨트롤러는 Keep Alive Timeout을 일으키지 않아야 한다

- **분류:** 신뢰성 · 필수 · EARS 상태
- **근거:** 호스트는 이 시간 안에만 명령을 보내면 연결이 유지된다고 믿는다
- **검증:** 시험: KATO 10초에서 마지막 Keep Alive 명령이 완료된 뒤 9.9초에 읽은 CSTS.CFS가 0이다
- **출처:** X7.12-G, X7.12-F

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(KaActive) and T.SinceKaStart < pre(KA.KATO)` | `not KA.TimedOut` | 조건부 증명 |

### NVME-EXE-087 명령 없이 구간이 끝났을 때의 만료 판정

**While** 활성인 타이머의 구간이 시작된 뒤 `KA.KATO`가 지난 상태에서, **If** 트래픽 기반 Keep Alive를 지원하지 않거나 구간 안에 전달받은 Admin 명령과 I/O 명령이 없으면, 컨트롤러는 Keep Alive Timeout이 일어난 것으로 처리할 수 있다

- **분류:** 신뢰성 · 허용 · EARS 복합
- **근거:** 연결이 끊겼거나 호스트가 멈춘 것으로 보고 자원을 정리하기 시작하는 근거이다
- **검증:** 시험: KATO 2초에서 모든 명령을 멈추면 10초 안에 CSTS.CFS가 1이 된다
- **출처:** X7.12-G

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(KaActive) and KaActive and cmd.op == 'None' and T.SinceKaStart >= pre(KA.KATO) and (not IDC.CTRATT_TBKAS or KA.CmdsSeen == 0)` | `KA.TimedOut` 허용 | 증명됨 |

### NVME-EXE-110 구간이 끝나기 전의 호스트 만료 판정 금지

**While** Keep Alive 타이머가 활성이고 호스트의 현재 구간이 시작된 뒤 `KA.KATO`가 지나지 않은 동안, 호스트는 Keep Alive Timeout이 일어난 것으로 판정하지 않아야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 구간이 끝나기 전에 연결을 끊으면 정상 컨트롤러의 명령이 중단된다
- **검증:** 시험: KATO가 10초인 연결에서 마지막 Keep Alive 완료를 9초 늦춰도 드라이버가 만료로 처리하지 않는다
- **출처:** X7.12-G

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `KaHostOn and T.SinceHostKaStart < pre(KA.KATO)` | `not Host.KaTimedOut` | 증명됨 |

### NVME-EXE-082 Keep Alive 만료의 오류 로그 기록

**If** Keep Alive Timeout이 일어나면, 컨트롤러는 상태 코드가 `KeepAliveExpired`인 항목을 Error Information 로그에 기록해야 한다

- **분류:** 신뢰성 · 필수 · EARS 이상 상황
- **근거:** 컨트롤러가 멈춘 원인이 연결 끊김임을 다시 연결한 호스트가 알 수 있다
- **검증:** 시험: KATO 2초에서 모든 명령을 멈추어 CSTS.CFS가 1이 된 컨트롤러를 리셋하고 로그 01h를 읽으면 가장 최근 항목의 상태 코드가 0h/19h이다
- **출처:** X7.12-D

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `KA.TimedOut` | `LOG.Error_NewStatus == 'KeepAliveExpired'` | 조건부 증명 |

### NVME-EXE-083 Keep Alive 만료의 치명 상태 보고

**If** Keep Alive Timeout이 일어나면, 컨트롤러는 CSTS.CFS를 1로 해야 한다

- **분류:** 신뢰성 · 필수 · EARS 이상 상황
- **근거:** 명령을 더 받지 않는 상태임을 호스트가 레지스터만 읽고 알 수 있어야 한다
- **검증:** 시험: KATO 2초에서 모든 명령을 멈추면 만료 뒤에 읽은 CSTS의 비트 1이 1이고 리셋할 때까지 1로 남는다
- **출처:** X7.12-D

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `KA.TimedOut` | `Ctrl.SetsCfs` | 조건부 증명 |

### NVME-EXE-084 Keep Alive 만료 뒤 남은 명령의 처리

**If** Keep Alive Timeout이 일어난 것으로 처리할 때 완료를 받지 않은 명령이 남아 있으면, 호스트는 남아 있는 명령을 모두 완료되지 않은 것으로 처리해야 한다

- **분류:** 신뢰성 · 필수 · EARS 이상 상황
- **근거:** 완료되었다고 가정하면 매체에 기록되지 않은 데이터를 기록된 것으로 잘못 안다
- **검증:** 시험: Write 8개가 남아 있을 때 컨트롤러의 Keep Alive가 만료되면 드라이버가 상위 계층에 8개를 모두 성공으로 알리지 않고 다시 보내거나 실패로 알린다
- **출처:** X7.12-E

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Host.KaTimedOut and Host.WatchCmdOut` | `Host.WatchCmdAs == 'NotCompleted'` | 증명됨 |

### NVME-EXE-069 적용하는 Keep Alive Timeout

**When** Keep Alive Timer 기능의 Set Features 명령이 성공하면, 컨트롤러는 `SF.KATO`가 0이면 `KA.KATO`를 0으로 정하고, 0이 아니면 요청한 값과 지원하는 최솟값 가운데 큰 값 이상이면서 그 값과의 차이가 `IDC.KAS`가 정한 단위 하나보다 작은 그 단위의 배수로 정해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 요청보다 짧은 시간을 적용하면 호스트가 알고 있는 구간 안에서 만료된다
- **검증:** 시험: KAS가 10(1초 단위)이고 최솟값이 5초일 때 요청 0ms, 1ms, 5001ms가 각각 0ms, 5000ms, 6000ms로 읽힌다
- **출처:** X7.12-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'SetFeatures' and cmd.FID == 'KATO' and Done and SF.KATO == 0` | `KA.KATO == 0` | 조건부 증명 |
| C2 | `cmd.op == 'SetFeatures' and cmd.FID == 'KATO' and Done and SF.KATO > 0` | `KA.KATO >= max(SF.KATO, Impl.KaMin) and KA.KATO < max(SF.KATO, Impl.KaMin) + ms(max(100 * IDC.KAS, 1)) and KA.KATO_Rem == 0` | 조건부 증명 |

### NVME-EXE-070 리셋 뒤의 Keep Alive Timeout

**When** 리셋이 일어나면, 컨트롤러는 `KA.KATO`를 저장한 값이나 기본값으로 정해지는 `KA.AfterReset`으로 바꾸어야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 이전 호스트가 정한 시간이 남으면 새 호스트가 모르는 사이에 연결이 끊긴다
- **검증:** 시험: KATO를 저장하지 않고 5초로 설정한 PCIe 컨트롤러를 리셋하면 기능 0Fh의 현재 값이 0h로 읽힌다
- **출처:** X7.12-C

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AnyReset` | `KA.KATO == KA.AfterReset` | 조건부 증명 |

### NVME-EXE-071 가져온 Keep Alive 명령의 우선 처리

**While** 가져온 `KeepAlive` 명령이 처리를 기다리는 동안, 컨트롤러는 다른 명령보다 그 명령의 처리를 먼저 시작하는 것이 권고된다

- **분류:** 성능 · 권고 · EARS 상태
- **근거:** 오래 걸리는 명령 뒤에서 기다리면 연결이 정상인데도 타이머가 만료된다
- **검증:** 시험: Admin 큐에 시간이 걸리는 Admin 명령 8개와 Keep Alive 명령을 함께 넣으면 Keep Alive를 가져온 뒤에 처리를 시작한 다른 명령이 없다
- **출처:** S7.12-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Ctrl.KaWaiting` | `Ctrl.StartsOp == 'KeepAlive'` | 증명됨 |

### NVME-EXE-072 타이머를 끌 수 없는 전송 방식에서 0의 거부

**Where** 전송 방식이 Keep Alive 기능을 필수로 요구하는 경우, **If** KATO를 0h로 지정한 Set Features 명령을 받으면, 컨트롤러는 명령을 `KeepAliveInvalid` 상태로 완료해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 연결이 끊긴 것을 스스로 알아내지 못하는 전송 방식에서 타이머를 끄면 끊긴 연결이 영원히 남는다
- **검증:** 시험: Keep Alive가 필수인 전송 방식의 컨트롤러에서 KATO 0h의 설정이 0h/1Ah로 끝나고 타이머가 계속 동작한다
- **출처:** S7.12-06

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.KaRequired and cmd.op == 'SetFeatures' and cmd.FID == 'KATO' and SF.KATO == 0` | `cqe.status`로 `KeepAliveInvalid` 보고 | 조건부 증명 |

### NVME-EXE-073 최댓값을 넘는 Keep Alive Timeout의 거부

**Where** 전송 방식이 Keep Alive Timeout의 최댓값을 정한 경우, **If** KATO를 그 최댓값보다 크게 지정한 Set Features 명령을 받으면, 컨트롤러는 명령을 `KeepAliveInvalid` 상태로 완료해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 지나치게 긴 시간은 끊긴 연결을 제때 알아내지 못하게 한다
- **검증:** 시험: 전송 방식의 최댓값은 0h/00h로 끝나고 그보다 1ms 큰 값은 0h/1Ah로 끝난다
- **출처:** S7.12-06

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.KaHasMax and cmd.op == 'SetFeatures' and cmd.FID == 'KATO' and SF.KATO > Impl.KaMax` | `cqe.status`로 `KeepAliveInvalid` 보고 | 조건부 증명 |

### NVME-EXE-074 Keep Alive 명령의 전송 간격

**While** 트래픽 기반 Keep Alive를 지원하지 않는 컨트롤러의 타이머가 활성인 동안, **When** 마지막 Keep Alive 명령을 보내거나 타이머를 켠 뒤 `KA.KATO`의 절반이 지나면, 호스트는 `KeepAlive` 명령을 보내는 것이 권고된다

- **분류:** 신뢰성 · 권고 · EARS 복합
- **근거:** 전송과 처리의 지연과 타이머의 오차를 고려해도 구간이 끝나기 전에 명령이 처리된다
- **검증:** 시험: KATO 10초에서 다른 명령이 없을 때와 많을 때 모두 Keep Alive 명령의 간격이 5초를 넘지 않는다
- **출처:** S7.12.1-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `KaHostOn and not IDC.CTRATT_TBKAS and 2 * T.SinceKaCmd >= pre(KA.KATO)` | `Host.SendsKa` | 증명됨 |

### NVME-EXE-075 트래픽이 있는 구간 끝의 컨트롤러 타이머

**While** 트래픽 기반 Keep Alive를 지원하는 컨트롤러의 타이머가 활성인 동안, **When** 구간 안에 Admin 명령이나 I/O 명령을 하나 이상 전달받은 채 타이머가 만료 시점에 이르면, 컨트롤러는 Keep Alive Timeout을 일으키지 않고 남은 시간 `KA.Left`를 `KA.KATO`로 하여 타이머를 다시 시작해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 명령이 오가고 있으면 연결이 살아 있다는 것이 이미 확인된다
- **검증:** 시험: TBKAS가 1이고 KATO가 2초인 컨트롤러에 Keep Alive 없이 Read만 1.5초마다 보내면 60초 동안 만료되지 않는다
- **출처:** S7.12.2-01, S7.12.2-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(KaActive) and IDC.CTRATT_TBKAS and T.SinceKaStart >= pre(KA.KATO) and KA.CmdsSeen > 0` | `KA.Left == KA.KATO and not KA.TimedOut` | 조건부 증명 |

### NVME-EXE-076 완료가 있는 구간 끝의 호스트 타이머

**While** 트래픽 기반 Keep Alive를 지원하는 컨트롤러의 타이머가 활성인 동안, **When** 구간 안에 Admin 명령이나 I/O 명령이 하나 이상 완료된 채 호스트의 타이머가 만료 시점에 이르면, 호스트는 호스트 타이머의 남은 시간을 `KA.KATO`로 하여 다시 시작해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 응답을 받은 연결을 끊어진 것으로 보고 정리하면 진행 중인 명령을 잃는다
- **검증:** 시험: 구간마다 Read 하나만 완료되는 부하를 KATO의 30배 동안 주어도 호스트가 연결을 끊지 않는다
- **출처:** S7.12.2-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `KaHostOn and IDC.CTRATT_TBKAS and T.SinceHostKaStart >= pre(KA.KATO) and Host.CqesSeen > 0` | `Host.KaLeft == pre(KA.KATO)` | 증명됨 |

### NVME-EXE-077 구간 절반의 완료 확인

**While** 트래픽 기반 Keep Alive를 지원하는 컨트롤러의 타이머가 활성인 동안, **When** 호스트의 구간이 시작된 뒤 `KA.KATO`의 절반이 지나면, 호스트는 완료 큐에 Admin 명령이나 I/O 명령의 새 항목이 있는지 확인하는 것이 권고된다

- **분류:** 신뢰성 · 권고 · EARS 복합
- **근거:** 응답이 없었다면 남은 절반 동안 Keep Alive 명령을 보내고 그 완료를 받을 수 있다
- **검증:** 시험: KATO 10초에서 구간이 시작되고 5초가 지나기 전이나 지난 직후에 완료 큐를 확인한 기록이 있다
- **출처:** S7.12.2-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `KaHostOn and IDC.CTRATT_TBKAS and 2 * T.SinceHostKaStart >= pre(KA.KATO)` | `Host.CheckedCqes` | 증명됨 |

### NVME-EXE-078 쉬는 연결의 Keep Alive 명령

**While** 트래픽 기반 Keep Alive를 지원하는 컨트롤러의 타이머가 활성인 동안, **When** `KA.KATO`의 절반 동안 Admin 명령과 I/O 명령을 하나도 보내지 않았으면, 호스트는 `KeepAlive` 명령을 보내는 것이 권고된다

- **분류:** 신뢰성 · 권고 · EARS 복합
- **근거:** 보낼 명령이 없는 정상 연결을 컨트롤러가 끊어진 것으로 보지 않게 한다
- **검증:** 시험: KATO 10초에서 명령을 모두 멈춘 뒤 5초 안팎에 Keep Alive 명령이 나가고 컨트롤러가 만료되지 않는다
- **출처:** S7.12.2-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `KaHostOn and IDC.CTRATT_TBKAS and 2 * T.SinceHostCmd >= pre(KA.KATO)` | `Host.SendsKa` | 증명됨 |

### NVME-EXE-079 Shadow Doorbell을 통한 명령 제출

**While** Doorbell Buffer Config가 완료되어 `DbBuf.On`이 1인 동안, **When** 제출 큐에 명령을 넣어 제출하면, 호스트는 Shadow Doorbell 버퍼에서 그 큐의 항목을 새 Tail 값인 `Host.SqTail`로 갱신해야 한다

- **분류:** 인터페이스 · 필수 · EARS 복합
- **근거:** 컨트롤러는 레지스터 대신 이 버퍼를 읽어 새 명령을 발견한다
- **검증:** 시험: 버퍼를 설정한 뒤 명령 3개를 넣으면 제출 큐의 버퍼 항목이 Tail만큼 나아가고 모든 명령이 완료된다
- **출처:** S7.13.1-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(DbBuf.On) and Sh.Submits` | `Sh.Value == Host.SqTail` | 증명됨 |

### NVME-EXE-080 필요 없는 Doorbell 레지스터 쓰기 금지

**While** Doorbell Buffer Config가 완료되어 `DbBuf.On`이 1인 동안, **When** 제출 큐에 명령을 넣어 제출하면서 한 Shadow Doorbell 항목의 갱신이 EventIdx 이하에서 초과로 바뀌는 갱신이 아니면, 호스트는 그 제출 큐의 Tail Doorbell 레지스터를 쓰지 않아야 한다

- **분류:** 인터페이스 · 필수 · EARS 복합
- **근거:** 에뮬레이션되는 컨트롤러에서 레지스터 쓰기는 가상 머신의 실행을 멈추게 하는 비싼 동작이다
- **검증:** 시험: 컨트롤러가 EventIdx를 새 Tail보다 앞선 위치에 둔 동안 넣은 명령에 대해서는 Doorbell 레지스터 쓰기가 없다
- **출처:** S7.13.1-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(DbBuf.On) and Sh.Submits and not ShCrosses` | `not (RegSubmits and Reg.DbQid == Sh.Qid)` | 증명됨 |

### NVME-EXE-081 EventIdx를 넘을 때의 Doorbell 레지스터 쓰기

**While** Doorbell Buffer Config가 완료되어 `DbBuf.On`이 1인 동안, **When** 큐의 순환을 반영하여 볼 때 Shadow Doorbell 항목의 갱신이 EventIdx 값을 넘어서면, 호스트는 같은 큐의 Doorbell 레지스터에도 그 항목과 같은 값을 써야 한다

- **분류:** 인터페이스 · 필수 · EARS 복합
- **근거:** 컨트롤러가 버퍼를 살피지 않고 쉬는 중이면 레지스터 쓰기만이 새 항목을 알린다
- **검증:** 시험: 깊이 8인 큐에서 EventIdx가 7일 때 항목을 6에서 1로 바꾸면 레지스터에 1을 쓰고, EventIdx가 3일 때 같은 갱신에서는 쓰지 않는다
- **출처:** S7.13.1-02, S7.13.1-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(DbBuf.On) and Sh.IsSq and ShCrosses` | `RegSubmits and Reg.DbQid == Sh.Qid and Reg.Value == Sh.Value` | 증명됨 |
| C2 | `pre(DbBuf.On) and not Sh.IsSq and ShCrosses` | `Reg.Access == 'Write' and Reg.Name == 'CQHDBL' and Reg.DbQid == Sh.Qid and Reg.Value == Sh.Value` | 증명됨 |

### NVME-EXE-103 Shadow Doorbell 항목을 쓰는 위치

**While** Doorbell Buffer Config가 완료되어 `DbBuf.On`이 1인 동안, 호스트는 큐의 Shadow Doorbell 항목을 큐 번호의 2배에 완료 큐이면 1을 더한 수와 Doorbell 간격을 곱한 바이트 오프셋에 써야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 위치가 다르면 컨트롤러가 다른 큐의 포인터로 읽는다
- **검증:** 시험: DSTRD가 0인 장치에서 제출 큐 3의 Tail은 버퍼의 바이트 24에, 완료 큐 3의 Head는 바이트 28에 쓰인다
- **출처:** X5.7-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(DbBuf.On)` | `Sh.At == bytes(ShSlot)` | 증명됨 |

### NVME-EXE-104 버퍼 항목을 읽고 쓰는 컨트롤러의 위치

**While** Doorbell Buffer Config가 완료되어 `DbBuf.On`이 1인 동안, 컨트롤러는 큐의 Shadow Doorbell 항목을 읽는 위치와 EventIdx 항목을 쓰는 위치를 모두 큐 번호의 2배에 완료 큐이면 1을 더한 수와 Doorbell 간격을 곱한 바이트 오프셋으로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 두 버퍼의 배치가 같아야 호스트가 자신이 갱신한 항목과 견줄 EventIdx를 찾는다
- **검증:** 시험: DSTRD가 0인 장치에서 제출 큐 3의 EventIdx가 버퍼의 바이트 24에, 완료 큐 3의 EventIdx가 바이트 28에 나타난다
- **출처:** X5.7-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(DbBuf.On)` | `Sh.ReadAt == bytes(ShSlot) and Sh.EventAt == bytes(ShSlot)` | 증명됨 |

<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# NVME-DIR 지시어와 스트림

지시어의 지원과 사용 상태, I/O 명령에서의 처리, 스트림 자원의 할당과 해제를 정합니다 (9장).

상태: active · 요구사항 49개 · 계약이 있는 요구사항 49개

## 요구사항

### NVME-DIR-001 지시어 지원의 표시

컨트롤러는 지시어를 구현하면 `IDC.OACS_Directives`를 1로 표시하고 구현하지 않으면 0으로 표시해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상시
- **근거:** 호스트는 이 비트를 보고 지시어 명령을 쓸지 정한다
- **검증:** 시험: OACS 비트 5가 1인 장치에서만 Identify 지시어의 매개변수 읽기가 성공한다
- **출처:** S9-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `IDC.OACS_Directives == Impl.Directives` | 증명됨 |

### NVME-DIR-002 지시어 명령과 Identify 지시어의 지원

**Where** 컨트롤러가 지시어를 지원하는 구성이면, 컨트롤러는 Directive Send와 Directive Receive 명령, 그리고 Identify 지시어의 Return Parameters와 Enable Directive 동작을 모두 지원해야 한다

- **분류:** 기능 · 필수 · EARS 선택 기능
- **근거:** Identify 지시어가 없으면 다른 지시어의 지원을 확인하거나 켤 방법이 없다
- **검증:** 시험: DTYPE 00h와 DOPER 01h인 Directive Receive와 Directive Send가 모두 0h/01h가 아닌 상태로 끝난다
- **출처:** S9-01, S9.2-01, S9.2-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.OACS_Directives` | `Impl.DirSend and Impl.DirReceive and Impl.DirIdReturn and Impl.DirIdEnable` | 증명됨 |

### NVME-DIR-003 지원하지 않는 지시어의 거부

**Where** `IDC.OACS_Directives`가 1인 경우, **If** 컨트롤러가 지원하지 않는 종류의 지시어를 지정한 Directive Send나 Directive Receive를 받으면, 컨트롤러는 명령을 `InvalidField` 상태로 중단해야 한다

- **분류:** 인터페이스 · 필수 · EARS 복합
- **근거:** 호스트가 지원하지 않는 지시어의 응답을 정상 자료로 해석하지 않게 한다
- **검증:** 시험: DTYPE이 02h인 두 명령이 0h/02h로 끝나고 Streams를 지원하지 않는 장치에서는 DTYPE 01h도 0h/02h로 끝난다
- **출처:** S9-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `DirCmd and (cmd.DTYPE == 'Other' or (cmd.DTYPE == 'Streams' and not Impl.Streams))` | `cqe.status`로 `InvalidField` 보고 | 조건부 증명 |

### NVME-DIR-004 꺼진 지시어의 거부

**Where** `IDC.OACS_Directives`가 1인 경우, **While** 대상 네임스페이스에 Streams 지시어가 꺼져 있는 동안, **If** Streams 지시어의 Directive Send나 Directive Receive를 받으면, 컨트롤러는 명령을 `InvalidField` 상태로 중단해야 한다

- **분류:** 인터페이스 · 필수 · EARS 복합
- **근거:** 켜지 않은 네임스페이스에 자원을 할당하면 다른 호스트가 쓸 자원이 줄어든다
- **검증:** 시험: 켜기 전에 보낸 Streams의 Return Parameters가 0h/02h로 끝나고 켠 뒤에는 성공한다
- **출처:** S9-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `DirCmd and cmd.DTYPE == 'Streams' and cmd.NsidKind == 'Active' and not pre(DIR.StreamsOn)` | `cqe.status`로 `InvalidField` 보고 | 조건부 증명 |

### NVME-DIR-005 지시어 사용 전의 켜기

**While** 대상 네임스페이스에 Streams 지시어를 켜지 않은 상태에서, 호스트는 Streams 지시어를 지정한 명령을 보내지 않는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 상태
- **근거:** 켜지 않은 지시어를 지정한 명령은 중단되거나 지시어가 무시된다
- **검증:** 시험: 네임스페이스마다 첫 DTYPE 01h 명령보다 앞서 Streams를 켜는 Enable Directive의 성공 완료가 관찰된다
- **출처:** S9-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not pre(DIR.StreamsOn)` | `not (cmd.op in {'Write','DirSend','DirReceive'} and cmd.DTYPE == 'Streams')` | 조건부 증명 |

### NVME-DIR-006 지시어를 켜기 전의 지원 확인

**While** Streams 지시어의 지원을 확인하지 않은 상태에서, 호스트는 Streams 지시어를 켜는 명령을 보내지 않는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 상태
- **근거:** 지원 여부는 Identify 지시어의 Return Parameters 동작으로만 알 수 있다
- **검증:** 시험: 첫 Enable Directive보다 앞서 DTYPE 00h와 DOPER 01h인 Directive Receive의 성공 완료가 관찰된다
- **출처:** S9-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not Host.KnowsStreams` | `not (DirEnableOp and cmd.EnDtype == 'Streams' and cmd.ENDIR)` | 조건부 증명 |

### NVME-DIR-007 I/O 지시어의 유형 값

**Where** I/O 명령에서 쓸 수 있는 지시어인 경우, 컨트롤러는 지시어의 유형 값을 0Fh 이하로 두어야 한다

- **분류:** 제약 · 필수 · EARS 선택 기능
- **근거:** I/O 명령의 DTYPE 필드는 4비트이다
- **검증:** 검사: Write 명령에 쓸 수 있다고 문서화한 모든 지시어의 유형 값이 01h~0Fh이다
- **출처:** S9.1-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `DIR.ObsIsIo` | `DIR.ObsType <= 15` | 증명됨 |

### NVME-DIR-008 지시어를 쓰지 않는 Write의 처리

**If** 켜져 있는 I/O 지시어가 없는 네임스페이스에 Write를 받거나 Write의 `cmd.DTYPE`이 00h이면, 컨트롤러는 `cmd.DTYPE`과 `cmd.DSPEC`을 무시하고 일반 쓰기로 처리하며 다른 오류가 없으면 성공으로 완료해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 지시어를 모르는 이전 호스트 소프트웨어의 명령이 그대로 동작해야 한다
- **검증:** 시험: Streams를 끈 상태에서 DTYPE 01h와 02h와 DSPEC 5를 지정한 Write가 성공하고 Get Status의 열린 스트림 수가 늘지 않는다
- **출처:** S9.1-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'Write' and cmd.NsidKind == 'Active' and NoDirInWrite and cmd.OtherwiseOk` | `cqe.status`로 `Success` 보고 | 조건부 증명 |
| C2 | `cmd.op == 'Write' and cmd.NsidKind == 'Active' and NoDirInWrite and Done` | `STR.WriteId == 0` | 증명됨 |

### NVME-DIR-009 쓸 수 없는 지시어를 지정한 Write의 거부

**While** 대상 네임스페이스에 I/O 지시어가 하나 이상 켜져 있는 동안, **If** 지원하지 않거나 켜지 않은 지시어를 `cmd.DTYPE`에 지정한 Write를 받으면, 컨트롤러는 명령을 `InvalidField` 상태로 중단해야 한다

- **분류:** 인터페이스 · 필수 · EARS 복합
- **근거:** 지시어를 쓰는 호스트의 잘못된 요청은 알려야 고칠 수 있다
- **검증:** 시험: Streams를 켠 상태에서 DTYPE 02h인 Write가 0h/02h로 끝난다
- **출처:** S9.1-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'Write' and cmd.NsidKind == 'Active' and StreamsUsable and cmd.DTYPE == 'Other'` | `cqe.status`로 `InvalidField` 보고 | 조건부 증명 |

### NVME-DIR-010 스트림 식별자가 0인 Write의 처리

**If** Streams 지시어를 지정한 Write의 `cmd.DSPEC`이 0h이면, 컨트롤러는 데이터를 스트림에 연결하지 않고 일반 쓰기로 처리하며 다른 오류가 없으면 성공으로 완료해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 0h는 스트림 식별자로 쓸 수 없는 값이다
- **검증:** 시험: Streams를 켠 상태에서 DTYPE 01h와 DSPEC 0h인 Write가 성공하고 Get Status의 열린 스트림 수가 늘지 않는다
- **출처:** S9.1-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'Write' and cmd.NsidKind == 'Active' and cmd.DTYPE == 'Streams' and cmd.DSPEC == 0 and cmd.OtherwiseOk` | `cqe.status`로 `Success` 보고 | 조건부 증명 |
| C2 | `cmd.op == 'Write' and cmd.NsidKind == 'Active' and cmd.DTYPE == 'Streams' and cmd.DSPEC == 0 and Done` | `STR.WriteId == 0` | 증명됨 |

### NVME-DIR-011 스트림을 지정한 Write의 연결

**While** 대상 네임스페이스에 Streams 지시어가 켜져 있는 동안, **When** 0h가 아닌 스트림 식별자를 지정한 Write를 성공으로 완료하면, 컨트롤러는 데이터를 `cmd.DSPEC`이 가리키는 열린 스트림에 연결하고, 이 호스트의 전용 자원이 없으며 NVM 서브시스템의 자원이 모두 특정 네임스페이스에 전용으로 할당된 때에만 일반 쓰기로 처리해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 호스트는 식별자로 함께 지워질 데이터를 묶어 매체의 수명을 늘린다
- **검증:** 시험: DSPEC 7로 쓴 뒤 Get Status의 목록에 7이 있다. 자원이 모두 열린 스트림에 쓰이고 있을 때에도 새 식별자가 목록에 들어간다. NSA가 0이고 NSSA가 0이면 쓰기가 성공하되 새 식별자가 목록에 없다
- **출처:** X9.3-A, X9.3-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'Write' and cmd.NsidKind == 'Active' and StreamsUsable and cmd.DTYPE == 'Streams' and cmd.DSPEC != 0 and Done and (pre(STR.NSA) > 0 or STR.SubsysAvail > 0)` | `STR.WriteId == cmd.DSPEC and STR.DspecOpen` | 조건부 증명 |
| C2 | `cmd.op == 'Write' and cmd.NsidKind == 'Active' and StreamsUsable and cmd.DTYPE == 'Streams' and cmd.DSPEC != 0 and Done and pre(STR.NSA) == 0 and STR.SubsysAvail == 0` | `STR.WriteId == 0` | 증명됨 |

### NVME-DIR-012 전체 네임스페이스를 지정한 지시어 조회의 거부

**Where** `IDC.OACS_Directives`가 1인 경우, **If** Identify 지시어의 Return Parameters 동작이 NSID FFFFFFFFh를 지정하면, 컨트롤러는 명령을 `InvalidField` 상태로 중단해야 한다

- **분류:** 인터페이스 · 필수 · EARS 복합
- **근거:** 돌려주는 사용 상태는 네임스페이스마다 다르다
- **검증:** 시험: NSID가 FFFFFFFFh인 Return Parameters가 0h/02h로 끝난다
- **출처:** S9.2.1.1-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.OACS_Directives and DirReturnOp and cmd.NsidKind == 'Broadcast'` | `cqe.status`로 `InvalidField` 보고 | 조건부 증명 |

### NVME-DIR-013 지시어 매개변수의 내용

**When** Identify 지시어의 Return Parameters 동작이 성공하면, 컨트롤러는 Identify 지시어의 지원 비트와 사용 비트를 모두 1로 돌려주고 Streams 비트에는 실제 지원과 사용 상태를 돌려주어야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** Identify 지시어는 지시어를 지원하는 컨트롤러에서 언제나 켜져 있다
- **검증:** 시험: 바이트 0과 바이트 32의 비트 0이 언제나 1이고 바이트 32의 비트 1이 Streams를 켜고 끈 상태와 같다
- **출처:** S9.2.1.1-02, S9.2.1.1-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `DirReturnOp and cmd.NsidKind == 'Active' and Done` | `DIR.RetIdSupported and DIR.RetIdEnabled and DIR.RetStrSupported == Impl.Streams and DIR.RetStrEnabled == pre(DIR.StreamsOn)` | 증명됨 |

### NVME-DIR-014 Streams 지시어 사용 상태의 변경

**When** Streams 지시어를 대상으로 지정하고 활성 네임스페이스나 NSID FFFFFFFFh를 지정한 Enable Directive 동작이 성공하면, 컨트롤러는 `DIR.StreamsOn`을 `cmd.ENDIR`의 값으로 바꾸어야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 호스트가 네임스페이스마다 스트림을 쓸지 고를 수 있다
- **검증:** 시험: ENDIR 1로 켜면 Streams 동작이 성공하고 ENDIR 0으로 끄면 0h/02h로 끝난다
- **출처:** X9.2.2.1-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `StreamsSwitched` | `DIR.StreamsOn == cmd.ENDIR` | 조건부 증명 |

### NVME-DIR-055 모든 네임스페이스에 대한 사용 상태 변경의 범위

**When** NVM 서브시스템의 한 컨트롤러가 받은, NSID FFFFFFFFh와 Streams 지시어를 지정한 Enable Directive 동작이 성공하면, NVM 서브시스템은 그 서브시스템의 다른 모든 컨트롤러에서도 대상 네임스페이스의 Streams 사용 상태를 요청한 값으로 바꾸어야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 서브시스템 전체에 적용한다고 믿은 호스트가 컨트롤러마다 다른 상태를 만나지 않는다
- **검증:** 시험: Host Identifier가 다른 두 컨트롤러 가운데 하나에 NSID FFFFFFFFh로 Streams를 켜면 양쪽에서 읽은 Directives Enabled의 비트 1이 1이다
- **출처:** X9.2.2.1-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `StreamsSwitched and cmd.NsidKind == 'Broadcast'` | `DIR.PeerOn == cmd.ENDIR` | 증명됨 |
| C2 | `PeerStep and DIR.PeerSetsAll` | `DIR.StreamsOn == DIR.PeerAllOn` | 조건부 증명 |

### NVME-DIR-015 리셋에 따른 지시어 끄기

**When** Controller Level Reset이 일어나면, 컨트롤러는 `DIR.StreamsOn`을 0으로 바꾸어야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 리셋 뒤에는 지시어를 모르는 다른 호스트 소프트웨어가 컨트롤러를 쓸 수 있다
- **검증:** 시험: Streams를 켜고 Controller Reset을 한 뒤 읽은 Directives Enabled의 비트 1이 0이다
- **출처:** X9.2.2.1-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AnyReset` | `not DIR.StreamsOn` | 조건부 증명 |

### NVME-DIR-016 리셋의 영향을 받지 않는 다른 컨트롤러

**Where** 같은 Host Identifier를 쓰는 다른 컨트롤러가 활성화되어 있는 경우, **If** 이 컨트롤러에만 Controller Level Reset이 일어나면, NVM 서브시스템은 다른 컨트롤러의 지시어 사용 상태를 바꾸지 않아야 한다

- **분류:** 신뢰성 · 필수 · EARS 복합
- **근거:** 한 경로의 리셋이 다른 경로로 이어지는 쓰기를 실패하게 만들면 안 된다
- **검증:** 시험: 같은 Host Identifier를 쓰는 컨트롤러 1을 리셋한 뒤 컨트롤러 2에서 스트림을 지정한 Write와 Get Status가 성공한다
- **출처:** X9.2.2.1-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AnyReset and Rst.Ext != 'Subsystem' and SameHost.Enabled` | `stable(SameHost.DirOn)` | 조건부 증명 |

### NVME-DIR-017 NVM Subsystem Reset에 따른 전체 끄기

**When** NVM Subsystem Reset이 일어나면, NVM 서브시스템은 모든 컨트롤러에서 Identify가 아닌 지시어를 꺼야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 서브시스템 전체가 처음 상태로 돌아간다
- **검증:** 시험: 두 컨트롤러에서 Streams를 켜고 NVM Subsystem Reset을 한 뒤 양쪽에서 읽은 Directives Enabled의 비트 1이 0이다
- **출처:** X9.2.2.1-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Rst.Ext == 'Subsystem'` | `not DIR.StreamsOn and not SameHost.DirOn` | 조건부 증명 |

### NVME-DIR-018 Host Identifier 설정에 따른 사용 상태 일치

**When** Set Features로 컨트롤러의 Host Identifier를 다른 컨트롤러와 같은 0이 아닌 값으로 설정하면, 컨트롤러는 공유 네임스페이스의 지시어 사용 상태를 그 다른 컨트롤러와 같게 만들어야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 같은 Host Identifier를 쓰는 컨트롤러들은 하나의 호스트로 다룬다
- **검증:** 시험: 컨트롤러 1에서 Streams를 켠 뒤 컨트롤러 2에 같은 Host Identifier를 설정하면 컨트롤러 2의 Directives Enabled 비트 1이 1이다
- **출처:** S9.2.2.1-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'SetFeatures' and cmd.FID == 'HostId' and SF.HOSTID != 0 and SameHost.Exists and Done` | `DIR.StreamsOn == SameHost.DirOn` | 조건부 증명 |

### NVME-DIR-019 컨트롤러 활성화에 따른 사용 상태 일치

**Where** 같은 0이 아닌 Host Identifier를 쓰는 다른 컨트롤러가 있는 경우, **When** 호스트가 컨트롤러를 활성화하여 준비 상태가 되면, 컨트롤러는 공유 네임스페이스의 지시어 사용 상태를 그 다른 컨트롤러와 같게 만들어야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 리셋했던 경로가 돌아왔을 때 호스트가 지시어를 다시 켜지 않아도 된다
- **검증:** 시험: 컨트롤러 1에서 Streams를 켜고 같은 Host Identifier를 저장해 둔 컨트롤러 2를 활성화하면 컨트롤러 2의 Directives Enabled 비트 1이 1이다
- **출처:** S9.2.2.1-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `rise(CSTS.RDY) and SameHost.Exists` | `DIR.StreamsOn == SameHost.DirOn` | 조건부 증명 |

### NVME-DIR-020 사용 상태 변경의 전파

**Where** 같은 0이 아닌 Host Identifier를 쓰는 다른 컨트롤러가 있는 경우, **When** 호스트가 두 컨트롤러 가운데 하나에서 Controller Level Reset이 아닌 방법으로 공유 네임스페이스의 지시어 사용 상태를 바꾸면, NVM 서브시스템은 다른 컨트롤러의 사용 상태도 같은 값으로 바꾸어야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 호스트는 경로마다 지시어를 따로 켜지 않는다
- **검증:** 시험: 컨트롤러 1에서 Streams를 켜고 끌 때마다 같은 Host Identifier를 쓰는 컨트롤러 2의 Directives Enabled 비트 1이 같은 값이 된다
- **출처:** S9.2.2.1-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SameHost.Exists and StreamsSwitched` | `SameHost.DirOn == cmd.ENDIR` | 조건부 증명 |
| C2 | `SameHost.Exists and PeerStep and SameHost.SetsDir` | `DIR.StreamsOn == SameHost.NewDirOn and SameHost.DirOn == SameHost.NewDirOn` | 조건부 증명 |

### NVME-DIR-021 Identify 지시어의 변경 거부

**Where** `IDC.OACS_Directives`가 1인 경우, **If** Enable Directive 동작이 대상으로 Identify 지시어를 지정하면, 컨트롤러는 명령을 `InvalidField` 상태로 중단해야 한다

- **분류:** 인터페이스 · 필수 · EARS 복합
- **근거:** Identify 지시어를 끄면 다른 지시어를 다시 켤 방법이 없어진다
- **검증:** 시험: Command Dword 12의 DTYPE이 00h이면 ENDIR의 값과 관계없이 0h/02h로 끝난다
- **출처:** S9.2.2.1-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.OACS_Directives and DirEnableOp and cmd.EnDtype == 'Identify'` | `cqe.status`로 `InvalidField` 보고 | 조건부 증명 |

### NVME-DIR-022 지원하지 않는 지시어를 켜는 요청의 거부

**Where** `IDC.OACS_Directives`가 1인 경우, **If** `cmd.ENDIR`이 1인 Enable Directive 동작이 컨트롤러가 지원하지 않는 지시어를 지정하면, 컨트롤러는 명령을 `InvalidField` 상태로 중단해야 한다

- **분류:** 인터페이스 · 필수 · EARS 복합
- **근거:** 성공으로 끝나면 호스트가 지시어가 켜졌다고 잘못 안다
- **검증:** 시험: Command Dword 12의 DTYPE이 02h이고 ENDIR이 1이면 0h/02h로 끝난다
- **출처:** S9.2.2.1-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.OACS_Directives and DirEnableOp and cmd.ENDIR and (cmd.EnDtype == 'Other' or (cmd.EnDtype == 'Streams' and not Impl.Streams))` | `cqe.status`로 `InvalidField` 보고 | 조건부 증명 |

### NVME-DIR-023 조건을 갖춘 Streams 사용 상태 변경의 성공

**If** Streams 지시어를 지원하는 컨트롤러가 활성 네임스페이스나 NSID FFFFFFFFh에서 Streams를 켜거나 끄는 Enable Directive 동작을 받고 다른 오류가 없으면, 컨트롤러는 명령을 `Success` 상태로 완료해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 지원한다고 표시한 지시어를 켤 수 없으면 호스트가 스트림을 쓸 방법이 없다
- **검증:** 시험: Streams를 지원하는 장치에서 활성 네임스페이스와 NSID FFFFFFFFh를 지정한 켜기와 끄기가 모두 0h/00h로 끝난다
- **출처:** S9.2-02, X9.2.2.1-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.OACS_Directives and Impl.Streams and DirEnableOp and cmd.EnDtype == 'Streams' and cmd.NsidKind in {'Active','Broadcast'} and cmd.OtherwiseOk` | `cqe.status`로 `Success` 보고 | 조건부 증명 |

### NVME-DIR-030 스트림에 연결된 블록의 할당 해제 정렬

**If** Dataset Management로 스트림에 연결된 논리 블록의 할당을 해제하면, 호스트는 시작 LBA와 길이를 Stream Granularity Size의 배수로 지정하는 것이 권고된다

- **분류:** 성능 · 권고 · EARS 이상 상황
- **근거:** 단위 전체가 비어야 컨트롤러가 데이터를 옮기지 않고 매체를 지울 수 있다
- **검증:** 시험: 스트림에 쓴 영역의 할당을 해제하는 모든 범위의 시작 LBA와 길이가 SGS와 SWS의 곱으로 나누어떨어진다
- **출처:** S9.3-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'DSM' and cmd.AD and STR.Enabled and RNG.InStream and STR.SgsBlocks != 0` | `RNG.SLBA_RemSGS == 0 and RNG.Len_RemSGS == 0` | 증명됨 |

### NVME-DIR-031 Streams 지시어 동작의 지원

**Where** 컨트롤러가 Streams 지시어를 지원하는 구성이면, 컨트롤러는 Return Parameters, Get Status, Allocate Resources, Release Identifier, Release Resources 동작을 모두 지원해야 한다

- **분류:** 기능 · 필수 · EARS 선택 기능
- **근거:** 하나라도 없으면 자원을 확인하고 얻고 돌려주는 과정이 끊긴다
- **검증:** 시험: Streams를 켠 네임스페이스에서 Directive Receive의 01h와 02h와 03h, Directive Send의 01h와 02h 동작이 모두 성공한다
- **출처:** S9.3-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.Streams` | `Impl.StrReturn and Impl.StrStatus and Impl.StrAllocate and Impl.StrReleaseId and Impl.StrReleaseRes` | 증명됨 |

### NVME-DIR-032 컨트롤러 사이의 스트림 공유 방식 일치

NVM 서브시스템은 모든 컨트롤러가 NSSC 필드를 같은 값으로 보고하게 해야 한다

- **분류:** 제약 · 필수 · EARS 상시
- **근거:** 식별자를 함께 쓰는지가 경로마다 다르면 두 호스트의 데이터가 뜻하지 않게 섞인다
- **검증:** 시험: 모든 컨트롤러의 Streams Return Parameters에서 바이트 6이 같다
- **출처:** S9.3-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `STR.NSSC_Shared == Peer.NSSC_Shared` | 증명됨 |

### NVME-DIR-033 할당량을 바꾸기 전의 자원 해제

**While** 대상 네임스페이스에 이 호스트가 전용으로 할당받은 스트림 자원이 있는 동안, 호스트는 지금과 다른 수의 자원을 요청하는 Allocate Resources를 Release Resources보다 먼저 보내지 않아야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 할당한 수를 조금씩 늘리거나 줄이는 방법은 없다
- **검증:** 시험: 할당량을 바꿀 때마다 Release Resources의 성공 완료 뒤에 Allocate Resources가 관찰된다
- **출처:** S9.3-04, S9.3.1.3-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(STR.NSA) > 0` | `not (StrAllocateOp and cmd.NSR != pre(STR.NSA))` | 조건부 증명 |

### NVME-DIR-034 필요한 전체 자원의 요청

**When** Allocate Resources를 보내면, 호스트는 `cmd.NSR`에 더할 수가 아니라 필요한 전체 수를 지정하는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 이벤트
- **근거:** 할당은 이전 할당에 더해지지 않고 처음부터 다시 정해진다
- **검증:** 시험: 8개를 쓰던 호스트가 4개를 더 쓰려고 할 때 해제한 뒤 보낸 Allocate Resources의 NSR이 12이다
- **출처:** S9.3.1.3-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `StrAllocateOp` | `cmd.NSR == Host.StreamsWanted` | 조건부 증명 |

### NVME-DIR-035 지시어 끄기에 따른 스트림 자원 해제

**When** 호스트가 네임스페이스에서 Streams 지시어를 더는 쓸 수 없게 되면, 컨트롤러는 그 네임스페이스에서 이 호스트의 스트림 자원과 스트림 식별자를 모두 해제해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 쓰지 않는 자원이 묶여 있으면 다른 호스트가 스트림을 열 수 없다
- **검증:** 시험: 자원 8개를 할당하고 스트림 3개를 연 뒤 Streams를 끄고 다시 켜서 읽은 NSA와 NSO가 모두 0이고 NSSA가 할당 전의 값이다
- **출처:** S9.3-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `StreamsLost` | `STR.NSA == 0 and STR.HostOpen == 0` | 조건부 증명 |

### NVME-DIR-036 포맷에 따른 스트림 식별자 해제

**When** 대상 네임스페이스에 적용되는 Format NVM이 성공하거나, 실패했더라도 NVM의 내용을 바꾸었으면, 컨트롤러는 그 네임스페이스에 열려 있는 모든 스트림의 식별자를 해제해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 포맷 뒤에는 스트림에 연결된 데이터가 남아 있지 않다
- **검증:** 시험: 스트림 3개를 연 네임스페이스를 포맷한 뒤 Get Status의 열린 스트림 수가 0이다
- **출처:** S9.3-06

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `FmtRan and FmtScope` | `San.OpenStreams == 0 and STR.HostOpen == 0` | 조건부 증명 |

### NVME-DIR-037 네임스페이스 삭제에 따른 스트림 자원 해제

**When** 네임스페이스를 삭제하는 Namespace Management가 성공하면, 컨트롤러는 그 네임스페이스의 스트림 자원과 스트림 식별자를 모두 해제해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 없어진 네임스페이스에 묶인 자원은 돌려받을 방법이 없다
- **검증:** 시험: 자원 8개를 할당한 네임스페이스를 삭제하면 다른 네임스페이스에서 읽은 NSSA가 8만큼 늘어난다
- **출처:** S9.3-07

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'NsMgmt' and cmd.NsOp == 'Delete' and Done` | `STR.NsExclusive == 0 and San.OpenStreams == 0` | 조건부 증명 |

### NVME-DIR-038 쓰기 보호에 따른 스트림 자원 해제

**When** 보호하지 않는 네임스페이스를 보호하는 상태로 바꾸는 Set Features가 성공하면, 컨트롤러는 그 네임스페이스의 스트림 자원과 스트림 식별자를 모두 해제해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 쓸 수 없는 네임스페이스에는 스트림이 필요 없다
- **검증:** 시험: 자원 8개를 할당한 네임스페이스를 쓰기 보호로 바꾸면 NSA와 NSO가 0이 되고 NSSA가 8만큼 늘어난다
- **출처:** S9.3-08, X8.19-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'SetFeatures' and cmd.FID == 'NsWriteProtect' and cmd.WPS != 'None' and pre(NS.WPS) == 'None' and Done` | `STR.NsExclusive == 0 and San.OpenStreams == 0` | 조건부 증명 |

### NVME-DIR-039 스트림 쓰기 크기의 상한

**Where** 컨트롤러가 Streams 지시어를 지원하고 최대 데이터 전송 크기를 제한하는 구성이면, 컨트롤러는 `STR.SWS`를 최대 데이터 전송 크기 이하로 보고하는 것이 권고된다

- **분류:** 성능 · 권고 · EARS 선택 기능
- **근거:** 그래야 호스트가 명령 하나로 최적 크기의 쓰기를 할 수 있다
- **검증:** 시험: MDTS가 0이 아닌 장치에서 SWS에 논리 블록 크기를 곱한 값이 MDTS가 나타내는 바이트 수 이하이다
- **출처:** S9.3.1.1-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.Streams and IDC.MDTS != 0` | `STR.SWS <= MdtsBlocks` | 증명됨 |

### NVME-DIR-040 서브시스템 전체의 열린 스트림 조회

**When** NSID FFFFFFFFh를 지정한 Get Status 동작이 성공하면, 컨트롤러는 전용으로 할당되지 않은 자원을 쓰는 열린 스트림의 식별자를 빠짐없이 돌려주고 그 밖의 식별자는 돌려주지 않아야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 호스트가 공용 자원을 누가 쓰는지 확인하고 필요 없는 식별자를 해제할 수 있다
- **검증:** 시험: 전용 자원으로 식별자 1을 열고 공용 자원으로 식별자 2와 3을 열면 돌려준 목록이 2와 3이다
- **출처:** S9.3.1.2-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.OACS_Directives and cmd.op == 'DirReceive' and cmd.DTYPE == 'Streams' and cmd.DOPER == 2 and cmd.NsidKind == 'Broadcast' and Done` | `(STR.ObsListed > 0) == STR.ObsPooledOpen` | 증명됨 |

### NVME-DIR-041 여러 네임스페이스가 쓰는 식별자의 한 번 보고

**When** NSID FFFFFFFFh를 지정한 Get Status 동작이 성공하면, 컨트롤러는 같은 스트림 식별자 값을 목록에 한 번만 돌려주어야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 목록은 식별자의 오름차순이므로 같은 값이 되풀이되면 호스트의 처리가 틀어진다
- **검증:** 시험: 두 네임스페이스에서 식별자 5를 연 뒤 돌려준 목록에 5가 한 번만 있다
- **출처:** S9.3.1.2-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.OACS_Directives and cmd.op == 'DirReceive' and cmd.DTYPE == 'Streams' and cmd.DOPER == 2 and cmd.NsidKind == 'Broadcast' and Done` | `STR.ObsListed <= 1` | 증명됨 |

### NVME-DIR-042 할당한 자원의 반영

**When** Allocate Resources 동작이 성공하면, 컨트롤러는 완료 큐 항목의 `cqe.NSA`에 `cmd.NSR` 이하의 할당량을 돌려주고 이 호스트의 전용 자원을 그 수로 바꾸어야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 호스트가 요청한 수보다 적게 받았을 때 동시에 여는 스트림을 줄일 수 있다
- **검증:** 시험: 16개를 요청하여 성공한 명령의 DW0이 16 이하이고 이어서 읽은 NSA가 DW0과 같다
- **출처:** S9.3.1.3-01, X9.3.1.3-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `StrAllocateOp and Done` | `STR.NSA == cqe.NSA and cqe.NSA <= cmd.NSR` | 조건부 증명 |

### NVME-DIR-043 할당한 자원의 보고

**When** Streams 지시어의 Return Parameters 동작이 성공하면, 컨트롤러는 Namespace Streams Allocated 필드에 이 호스트의 전용 자원의 수를 돌려주어야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 호스트가 다시 시작한 뒤에도 자신에게 할당된 수를 알 수 있다
- **검증:** 시험: 8개를 할당한 뒤 읽은 NSA가 8이고 해제한 뒤 읽은 NSA가 0이다
- **출처:** S9.3.1.3-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `StrOp and cmd.op == 'DirReceive' and cmd.DOPER == 1 and Done` | `STR.RetNSA == pre(STR.NSA)` | 증명됨 |

### NVME-DIR-044 전용 자원을 할당할 수 없는 요청의 처리

**If** 전용 자원이 없는 호스트의 Allocate Resources에 대해 컨트롤러가 전용으로 할당할 자원이 하나도 없으면, 컨트롤러는 명령을 `StreamResourceFailed` 상태로 중단하거나 NVM 서브시스템의 공용 스트림 자원이 남아 있으면 `cqe.NSA`를 0h로 하여 성공으로 완료해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 호스트는 전용 자원이 없어도 공용 자원으로 스트림을 쓸 수 있다
- **검증:** 시험: 공용 자원까지 모두 할당한 뒤의 요청이 1h/7Fh로 끝나고 공용 자원이 남아 있을 때의 요청은 1h/7Fh로 끝나거나 DW0이 0인 성공으로 끝난다
- **출처:** S9.3.1.3-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `StrAllocateOp and pre(STR.NSA) == 0 and STR.Grantable == 0 and not (STR.SubsysAvail > 0 and STR.FallsBack)` | `cqe.status`로 `StreamResourceFailed` 보고 | 조건부 증명 |
| C2 | `StrAllocateOp and pre(STR.NSA) == 0 and STR.Grantable == 0 and STR.SubsysAvail > 0 and STR.FallsBack and cmd.OtherwiseOk` | `cqe.status`로 `Success` 보고 | 조건부 증명 |
| C3 | `StrAllocateOp and pre(STR.NSA) == 0 and STR.Grantable == 0 and Done` | `cqe.NSA == 0` | 조건부 증명 |

### NVME-DIR-045 이미 할당받은 호스트의 할당 요청 거부

**If** 대상 네임스페이스에 이미 전용 스트림 자원을 할당받은 호스트가 Allocate Resources를 보내면, 컨트롤러는 명령을 `InvalidField` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 두 번째 할당을 더할지 바꿀지 모호해지는 것을 막는다
- **검증:** 시험: 8개를 할당한 뒤 보낸 두 번째 Allocate Resources가 0h/02h로 끝나고 NSA가 8로 남는다
- **출처:** S9.3.1.3-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `StrAllocateOp and pre(STR.NSA) > 0` | `cqe.status`로 `InvalidField` 보고 | 조건부 증명 |

### NVME-DIR-046 전체 네임스페이스를 지정한 식별자 해제의 거부

**Where** `IDC.OACS_Directives`가 1인 경우, **If** Release Identifier 동작이 NSID FFFFFFFFh를 지정하면, 컨트롤러는 명령을 `InvalidField` 상태로 중단해야 한다

- **분류:** 인터페이스 · 필수 · EARS 복합
- **근거:** 같은 식별자가 네임스페이스마다 다른 스트림을 가리킬 수 있다
- **검증:** 시험: NSID가 FFFFFFFFh인 Release Identifier가 0h/02h로 끝나고 열린 스트림의 수가 그대로이다
- **출처:** S9.3.2.1-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.OACS_Directives and cmd.op == 'DirSend' and cmd.DTYPE == 'Streams' and cmd.DOPER == 1 and cmd.NsidKind == 'Broadcast'` | `cqe.status`로 `InvalidField` 보고 | 조건부 증명 |

### NVME-DIR-047 스트림 식별자의 해제

**When** Release Identifier 동작이 성공하면, 컨트롤러는 `cmd.DSPEC`이 가리키는 스트림을 닫고 이 호스트의 전용 자원의 수는 그대로 두어야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 돌려받은 자원은 같은 네임스페이스의 다음 스트림에 다시 쓴다
- **검증:** 시험: 식별자 5를 해제하면 Get Status의 목록에서 5가 없어지고 NSA가 해제 전과 같다
- **출처:** X9.3.2.1-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `StrOp and cmd.op == 'DirSend' and cmd.DOPER == 1 and Done` | `not STR.DspecOpen and STR.NSA == pre(STR.NSA)` | 조건부 증명 |

### NVME-DIR-048 전용 스트림 자원의 해제

**When** Release Resources 동작이 성공하면, 컨트롤러는 대상 네임스페이스에 이 호스트의 전용으로 할당된 스트림 자원의 수를 0으로 바꾸어야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 해제한 자원은 다른 네임스페이스와 호스트가 쓸 수 있는 공용 자원으로 돌아간다
- **검증:** 시험: 8개를 할당한 뒤 Release Resources가 성공하면 NSA가 0이고 NSSA가 8만큼 늘어난다
- **출처:** X9.3.2.2-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `StrReleaseResOp and Done` | `STR.NSA == 0` | 조건부 증명 |

### NVME-DIR-049 할당받은 자원이 없는 해제 요청의 성공

**If** 전용 스트림 자원을 할당받지 않은 호스트가 Release Resources를 보내고 다른 오류가 없으면, 컨트롤러는 명령을 `Success` 상태로 완료해야 한다

- **분류:** 인터페이스 · 필수 · EARS 이상 상황
- **근거:** 호스트가 할당 상태를 모른 채 초기화할 때 해제 요청을 안전하게 보낼 수 있다
- **검증:** 시험: 할당 없이 보낸 Release Resources와 연달아 두 번 보낸 Release Resources가 모두 0h/00h로 끝난다
- **출처:** S9.3.2.2-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `StrReleaseResOp and pre(STR.NSA) == 0` | `cqe.status`로 `Success` 보고 | 조건부 증명 |

### NVME-DIR-050 전용 자원의 수를 넘지 않는 열린 스트림

**If** 전용 스트림 자원을 할당받았고 열린 스트림의 수가 그 수 이하인 호스트가 스트림을 지정한 Write를 보내면, 컨트롤러는 이 호스트의 열린 스트림의 수를 전용으로 할당한 자원의 수 이하로 유지해야 한다

- **분류:** 제약 · 필수 · EARS 이상 상황
- **근거:** 한 네임스페이스가 할당받은 수보다 많은 스트림을 열면 다른 호스트에 전용으로 보장한 자원이 줄어든다
- **검증:** 시험: 자원 4개를 할당하고 식별자 1부터 4로 쓴 뒤 식별자 5로 쓰면 NSO가 4이고 Get Status의 목록에 5와 앞의 식별자 가운데 셋이 있다
- **출처:** X9.3-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'Write' and cmd.NsidKind == 'Active' and StreamsUsable and cmd.DTYPE == 'Streams' and pre(STR.NSA) > 0 and pre(STR.HostOpen) <= pre(STR.NSA)` | `STR.HostOpen <= pre(STR.NSA)` | 조건부 증명 |

### NVME-DIR-054 공용 자원이 다 찼을 때의 스트림 해제

**While** 이 호스트가 대상 네임스페이스에 전용으로 할당받은 스트림 자원이 없고 NVM 서브시스템의 공용 스트림 자원이 모두 쓰이고 있는 동안, **When** 열려 있지 않은 스트림의 식별자를 지정한 Write를 성공으로 완료하면, NVM 서브시스템은 공용 자원을 쓰는 네임스페이스의 스트림 하나를 해제하여 새 스트림에 자원을 주어야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 새로 쓰기 시작한 스트림이 오래된 스트림보다 앞으로 쓰일 가능성이 크다
- **검증:** 시험: 공용 자원이 4개인 장치에서 식별자 1~5로 차례로 쓴 뒤 Get Status가 돌려주는 열린 스트림이 4개이고 5가 들어 있다
- **출처:** X9.3-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'Write' and cmd.NsidKind == 'Active' and StreamsUsable and cmd.DTYPE == 'Streams' and cmd.DSPEC != 0 and Done and pre(STR.NSA) == 0 and STR.SubsysAvail > 0 and STR.SubsysFree == 0 and not STR.DspecWasOpen` | `STR.PooledReleased == 1` | 증명됨 |

### NVME-DIR-051 열리지 않은 식별자를 지정한 해제의 성공

**If** Release Identifier 동작이 대상 네임스페이스에서 열려 있거나 열려 있지 않은 스트림의 식별자를 지정하고 다른 오류가 없으면, 컨트롤러는 명령을 `Success` 상태로 완료해야 한다

- **분류:** 인터페이스 · 필수 · EARS 이상 상황
- **근거:** 자원이 모자라 컨트롤러가 먼저 해제한 식별자를 호스트가 다시 해제하는 것은 잘못이 아니다
- **검증:** 시험: 열린 식별자 5와 한 번도 쓰지 않은 식별자 6을 해제하는 명령과 식별자 5를 다시 해제하는 명령이 모두 0h/00h로 끝난다
- **출처:** X9.3.2.1-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `StrOp and cmd.op == 'DirSend' and cmd.DOPER == 1 and cmd.OtherwiseOk` | `cqe.status`로 `Success` 보고 | 조건부 증명 |

### NVME-DIR-052 조건을 갖춘 Streams 동작의 성공

**If** Streams 지시어가 켜진 네임스페이스에 Return Parameters나 Get Status나 Release Resources를 받거나 전용 자원이 없는 호스트가 할당할 수 있는 자원을 요청했고 다른 오류가 없으면, 컨트롤러는 명령을 `Success` 상태로 완료해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 지원한다고 표시한 동작이 실패하면 호스트가 스트림 자원을 확인하거나 얻거나 돌려줄 수 없다
- **검증:** 시험: Streams를 켠 뒤 Return Parameters와 NSSA 이하의 Allocate Resources와 Get Status와 Release Resources를 차례로 보내면 모두 0h/00h로 끝난다
- **출처:** S9.3-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `StrOp and cmd.op == 'DirReceive' and cmd.DOPER in {1, 2} and cmd.OtherwiseOk` | `cqe.status`로 `Success` 보고 | 조건부 증명 |
| C2 | `StrAllocateOp and pre(STR.NSA) == 0 and cmd.NSR > 0 and STR.Grantable > 0 and cmd.OtherwiseOk` | `cqe.status`로 `Success` 보고 | 조건부 증명 |
| C3 | `StrReleaseResOp and cmd.OtherwiseOk` | `cqe.status`로 `Success` 보고 | 조건부 증명 |

### NVME-DIR-053 호스트 몫과 네임스페이스 전체의 스트림 수

컨트롤러는 이 호스트가 열어 둔 스트림의 수와 전용으로 할당받은 자원의 수를 그 네임스페이스 전체의 수보다 크게 두지 않고, 명령이 지정한 스트림이 열려 있으면 전체 수도 1 이상으로 두어야 한다

- **분류:** 데이터 · 필수 · EARS 상시
- **근거:** 전체를 해제한 뒤에도 한 호스트의 스트림이 남으면 지운 데이터의 자리를 계속 붙잡는다
- **검증:** 시험: 스트림 2개를 연 뒤 Sanitize를 시작하고 끝난 다음 Streams의 Get Status를 보내면 열린 스트림의 수가 0이다
- **출처:** X9.3-A, X9.3-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `STR.HostOpen <= San.OpenStreams and STR.NSA <= STR.NsExclusive and implies(STR.DspecOpen, San.OpenStreams >= 1)` | 조건부 증명 |

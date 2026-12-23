<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# NVME-RSV 예약의 지원과 명령별 충돌

예약 기능의 지원 조건, 예약 종류별 접근 권한, 예약이 걸린 네임스페이스에서 명령이 충돌하는 조건을 정합니다 (8.8절, 8.8.3절).

상태: active · 요구사항 23개 · 계약이 있는 요구사항 22개

## 요구사항

### NVME-RSV-001 컨트롤러 사이의 예약 지원 일치

NVM 서브시스템은 모든 컨트롤러가 예약 기능의 지원 여부를 똑같이 표시하게 해야 한다

- **분류:** 제약 · 필수 · EARS 상시
- **근거:** 예약을 모르는 컨트롤러가 섞이면 그 경로로 들어온 쓰기가 예약을 어긴다
- **검증:** 시험: 모든 컨트롤러의 ONCS 비트 5가 같은 값이다
- **출처:** S8.8-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `IDC.ONCS_Resv == Peer.ONCS_Resv` | 증명됨 |

### NVME-RSV-002 네임스페이스별 예약 지원 차이의 허용

NVM 서브시스템은 예약 지원 여부를 네임스페이스마다 다르게 정할 수 있다

- **분류:** 제약 · 허용 · EARS 상시
- **근거:** 공유하지 않는 네임스페이스에는 예약이 필요 없다
- **검증:** 시험: RESCAP이 0인 네임스페이스와 0이 아닌 네임스페이스가 함께 있는 서브시스템이 적합성 시험을 통과한다
- **출처:** S8.8-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `IDNS.RESCAP_Any != OtherNs.RESCAP_Any` 허용 | 증명됨 |

### NVME-RSV-003 컨트롤러의 예약 지원 표시

컨트롤러는 예약 기능을 구현했으면 `IDC.ONCS_Resv`를 1로 표시하고 구현하지 않았으면 0으로 표시해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상시
- **근거:** 호스트는 이 비트를 보고 예약 명령을 쓸지 정한다
- **검증:** 시험: 예약 명령이 동작하는 컨트롤러의 ONCS 비트 5가 1이고 동작하지 않는 컨트롤러에서는 0이다
- **출처:** S8.8-03, X5.15.2.2-I

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `IDC.ONCS_Resv == Impl.Resv` | 증명됨 |

### NVME-RSV-004 예약에 딸린 로그와 이벤트와 기능의 지원

**Where** 컨트롤러가 예약 기능을 지원하면, 컨트롤러는 Reservation Notification 로그, 예약 로그 비동기 이벤트, 그리고 Reservation Notification Mask, Host Identifier, Reservation Persistence 기능을 모두 지원해야 한다

- **분류:** 인터페이스 · 필수 · EARS 선택 기능
- **근거:** 하나라도 없으면 호스트가 자기 신원을 알리거나 예약을 빼앗긴 사실을 알 수 없다
- **검증:** 시험: 로그 80h를 읽는 명령과 기능 81h와 82h와 83h를 읽는 명령이 모두 성공하고 예약이 해제되면 비동기 이벤트가 온다
- **출처:** S8.8-03, S5.21.1.27-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.ONCS_Resv` | `Impl.LID_ResvNotification and Impl.AE_ResvLog and FCAP.ResvNotMask_Supported and FCAP.HostId_Supported and FCAP.ResvPersist_Supported` | 증명됨 |

### NVME-RSV-005 예약 명령 네 가지의 지원

**Where** 컨트롤러와 대상 네임스페이스가 모두 예약을 지원하면, **While** `CC.CSS`가 I/O 명령 집합을 사용하도록 선택된 동안, **When** 활성 네임스페이스에 보낸 Reservation Report, Register, Acquire, Release를 받으면, 컨트롤러는 명령을 `InvalidOpcode` 상태로 끝내지 않아야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 네 명령 가운데 하나라도 없으면 예약을 얻고 풀고 확인하는 과정이 끊긴다
- **검증:** 시험: opcode 0Dh와 0Eh와 11h와 15h가 모두 0h/01h가 아닌 상태로 끝난다
- **출처:** S8.8-03, S5.15.2.2-43, X7.1.1-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IsResvOp and cmd.NsidKind == 'Active' and ResvSupported and CC.CSS != 'AdminOnly'` | `cqe.status != 'InvalidOpcode'` | 조건부 증명 |

### NVME-RSV-006 지원하지 않는 대상의 예약 명령 거부

**If** 컨트롤러나 대상 네임스페이스가 예약을 지원하지 않는데 활성 네임스페이스에 보낸 예약 명령을 받으면, 컨트롤러는 명령을 `InvalidOpcode` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 호스트가 예약으로 보호받는다고 잘못 믿지 않게 한다
- **검증:** 시험: ONCS 비트 5가 1인 컨트롤러에서 RESCAP이 0인 네임스페이스에 보낸 네 예약 명령이 모두 0h/01h로 끝난다
- **출처:** X8.8-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IsResvOp and cmd.NsidKind == 'Active' and not ResvSupported` | `cqe.status`로 `InvalidOpcode` 보고 | 조건부 증명 |

### NVME-RSV-007 네임스페이스의 예약 능력 표시

**Where** 네임스페이스가 예약 기능을 구현한 경우, NVM 서브시스템은 그 네임스페이스의 Reservation Capabilities 필드를 0이 아닌 값으로 표시해야 한다

- **분류:** 인터페이스 · 필수 · EARS 선택 기능
- **근거:** 0은 예약을 지원하지 않는다는 뜻이다
- **검증:** 시험: 예약 명령이 성공하는 네임스페이스의 RESCAP이 0이 아니다
- **출처:** S8.8-04, S8.8-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.NsResv` | `IDNS.RESCAP_Any` | 증명됨 |

### NVME-RSV-008 등록을 저장할 자원

**Where** 네임스페이스가 예약 기능을 구현한 경우, NVM 서브시스템은 그 네임스페이스에 접근할 수 있는 컨트롤러마다 등록 하나씩을 동시에 저장할 자원을 두어야 한다

- **분류:** 제약 · 필수 · EARS 선택 기능
- **근거:** 자원 부족으로 등록이 실패하면 그 호스트는 공유 데이터에 접근할 권한을 얻을 수 없다
- **검증:** 시험: 모든 컨트롤러에 서로 다른 Host Identifier를 두고 차례로 등록하면 전부 성공한다
- **출처:** S8.8-04, S8.8-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.NsResv` | `Resv.Capacity >= NS.Controllers` | 증명됨 |

### NVME-RSV-009 예약 종류별 보유자의 범위

**While** 모든 등록자를 보유자로 하는 종류의 예약이 걸려 있는 동안, 컨트롤러는 등록자이면 보유자로 다루고 등록자가 아니면 보유자로 다루지 않아야 한다

- **분류:** 제약 · 필수 · EARS 상태
- **근거:** 이 두 종류에서는 어느 등록자나 예약을 해제할 수 있다
- **검증:** 시험: 종류 5h의 예약에서 Reservation Report의 RCSTS 비트 0이 모든 등록자에서 1이다
- **출처:** X8.8.3-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Resv.Type in {'WEAR','EAAR'}` | `Resv.HostHolds == Resv.HostRegistered` | 조건부 증명 |

### NVME-RSV-010 보유자의 등록 유지

**While** 호스트가 예약 보유자인 동안, 컨트롤러는 그 호스트의 등록과 네임스페이스의 예약을 유지해야 한다

- **분류:** 제약 · 필수 · EARS 상태
- **근거:** 등록자만 예약을 얻을 수 있으므로 등록이나 예약 없이 보유자만 남은 상태는 해제할 방법이 없다
- **검증:** 시험: 임의의 예약 명령 순서 뒤에 Reservation Report에서 RCSTS 비트 0이 1인 항목이 있으면 RTYPE이 0h가 아니다
- **출처:** S8.8.5-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Resv.HostHolds` | `Resv.HostRegistered and Resv.Type != 'None'` | 조건부 증명 |

### NVME-RSV-011 예약 때문에 막히는 읽기

**While** 대상 네임스페이스에 `EA`, `EARO`, `EAAR` 가운데 한 종류의 예약이 걸려 있는 동안, **If** `EA` 예약의 보유자가 아닌 호스트나 `EARO` 또는 `EAAR` 예약에서 등록자가 아닌 호스트가 Compare, Read, Security Receive, Verify 가운데 하나를 그 네임스페이스에 보내면, 컨트롤러는 명령을 `ResvConflict` 상태로 중단해야 한다

- **분류:** 보안 · 필수 · EARS 복합
- **근거:** Exclusive Access 예약은 다른 호스트가 갱신 중인 데이터를 읽는 것까지 막는다
- **검증:** 시험: Exclusive Access에서는 등록자와 비등록자의 Read가 모두 0h/83h로 끝나고 종류 4h와 6h에서는 비등록자의 Read만 0h/83h로 끝난다
- **출처:** X8.8.3-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `ResvReads and ResvNamesNs and ReadBlocked` | `cqe.status`로 `ResvConflict` 보고 | 조건부 증명 |

### NVME-RSV-012 예약 때문에 막히는 쓰기

**While** 대상 네임스페이스에 예약이 걸려 있는 동안, **If** `WE` 또는 `EA` 예약의 보유자가 아닌 호스트나 나머지 네 종류의 예약에서 등록자가 아닌 호스트가 Figure 466의 쓰기 명령 가운데 하나를 그 네임스페이스에 보내면, 컨트롤러는 명령을 `ResvConflict` 상태로 중단해야 한다

- **분류:** 보안 · 필수 · EARS 복합
- **근거:** 권한 없는 호스트의 쓰기는 보유자의 데이터를 손상시킨다
- **검증:** 시험: 종류 1h와 2h에서는 보유자가 아닌 모든 호스트의 Write와 Flush와 Format NVM이 0h/83h로 끝나고 종류 3h~6h에서는 비등록자의 명령만 0h/83h로 끝난다
- **출처:** X8.8.3-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `ResvWrites and ResvNamesNs and WriteBlocked` | `cqe.status`로 `ResvConflict` 보고 | 조건부 증명 |

### NVME-RSV-013 권한이 있는 명령의 처리

**If** Reservation Acquire도 Reservation Release도 공급사 고유 명령도 아닌 명령이, 영향을 주는 네임스페이스 모두에서 예약의 종류와 보낸 호스트의 지위로 보아 Figure 466에 따라 허용되고(네임스페이스에 영향을 주지 않는 명령도 듦), Reservation Register이면 등록 여부와 키에 대한 규칙도 어기지 않으면, 컨트롤러는 명령을 `ResvConflict` 상태로 끝내지 않아야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 허용된 접근까지 막으면 예약을 지킨 호스트가 데이터를 쓸 수 없다
- **검증:** 시험: 종류 1h에서 비등록자의 Read가 성공하고 종류 3h~6h에서 등록자의 Read와 Write가 성공하며 모든 종류에서 Identify가 성공한다
- **출처:** X8.8.3-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op not in {'None','VendorAdmin','VendorIO','ResvRegister','ResvAcquire','ResvRelease'} and not (ResvNamesNs and ((ResvReads and ReadBlocked) or (ResvWrites and WriteBlocked))) and not (ResvWide and Peer.LacksWide)` | `cqe.status != 'ResvConflict'` | 조건부 증명 |
| C2 | `cmd.op == 'ResvRegister' and not (ResvNamesNs and RegKeyWrong)` | `cqe.status != 'ResvConflict'` | 조건부 증명 |

### NVME-RSV-014 여러 네임스페이스에 영향을 주는 명령의 충돌

**If** 여러 네임스페이스에 영향을 주는 읽기나 쓰기 명령을 받았고 그 가운데 예약이 걸려 있으며 호스트에 필요한 권한이 없는 네임스페이스가 있으면, 컨트롤러는 명령을 `ResvConflict` 상태로 중단해야 한다

- **분류:** 보안 · 필수 · EARS 이상 상황
- **근거:** 전체를 대상으로 한 Format NVM이나 Sanitize가 다른 호스트가 예약한 데이터를 지우면 안 된다
- **검증:** 시험: 다른 호스트가 네임스페이스 하나에 Write Exclusive 예약을 건 상태에서 NSID가 FFFFFFFFh인 Format NVM과 Sanitize가 0h/83h로 끝난다. FNA 비트 0이 1인 장치에서는 예약이 없는 네임스페이스 하나를 지정한 Format NVM도 0h/83h로 끝난다
- **출처:** X8.8-B, X8.8.3-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `ResvWide and Peer.LacksWide` | `cqe.status`로 `ResvConflict` 보고 | 조건부 증명 |

### NVME-RSV-015 리셋 뒤의 예약과 등록 유지

**If** 0이 아닌 Host Identifier를 쓰는 컨트롤러에 전원 차단이 아닌 원인으로 Controller Level Reset이 일어나면, 컨트롤러는 대상 네임스페이스의 예약을 유지하고 같은 Host Identifier를 쓰는 호스트의 등록과 보유자 지위를 바꾸지 않아야 한다

- **분류:** 신뢰성 · 필수 · EARS 이상 상황
- **근거:** 한 경로의 리셋으로 예약이 풀리면 다른 호스트가 갱신 중인 데이터에 쓸 수 있다
- **검증:** 시험: 예약을 얻은 뒤 Controller Reset과 Function Level Reset과 NVM Subsystem Reset을 각각 두 번씩 하고 Host Identifier를 다시 설정하면 Reservation Report의 RTYPE과 등록 목록이 그대로이다
- **출처:** X8.8.3-C

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AnyReset and not Power.Cycle and pre(FEAT.HostId_HOSTID) != 0` | `stable(Resv.Type)` | 조건부 증명 |
| C2 | `AnyReset and not Power.Cycle and pre(FEAT.HostId_HOSTID) != 0 and not HostRemapped` | `stable(Resv.HostRegistered) and stable(Resv.HostHolds) and stable(Resv.HostKey)` | 조건부 증명 |

### NVME-RSV-016 전원 차단에 따른 예약과 등록 제거

**While** 전원 차단 후 유지 상태인 `FEAT.ResvPersist_PTPL`이 0인 동안, **When** NVM 서브시스템의 전원이 꺼졌다가 들어오면, 컨트롤러는 대상 네임스페이스의 예약을 풀고 모든 등록을 지워야 한다

- **분류:** 신뢰성 · 필수 · EARS 복합
- **근거:** 호스트가 유지하지 않겠다고 정한 예약이 남으면 다른 호스트가 까닭 없이 막힌다
- **검증:** 시험: PTPL이 0이면 전원 재투입 뒤 Reservation Report의 RTYPE과 REGCTL이 0이고 PTPL이 1이면 전원 차단 전과 같다
- **출처:** X8.8.3-C, X6.11-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `PtplLost` | `Resv.Type == 'None' and not Resv.HostHolds and not Resv.HostRegistered and Resv.OtherRegs == 0` | 조건부 증명 |

### NVME-RSV-017 Host Identifier가 0인 호스트의 리셋

**While** 컨트롤러의 Host Identifier가 0인 동안, **When** Controller Level Reset이 일어나면, 컨트롤러는 그 호스트의 등록과 보유자 지위를 지우고 남은 보유자가 없으면 예약도 풀어야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** Host Identifier가 0인 호스트는 리셋 뒤에 다른 호스트로 다루므로 남은 예약을 풀 사람이 없다
- **검증:** 시험: Host Identifier를 0으로 둔 채 종류 1h의 예약을 얻고 Controller Reset을 하면 Reservation Report의 RTYPE이 0h이다
- **출처:** X5.21.1.26.1-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AnyReset and pre(FEAT.HostId_HOSTID) == 0 and not HostRemapped` | `not Resv.HostRegistered and not Resv.HostHolds` | 조건부 증명 |
| C2 | `AnyReset and pre(FEAT.HostId_HOSTID) == 0 and pre(Resv.HostHolds) and (not ResvAllRegs or pre(Resv.OtherRegs) == 0)` | `Resv.Type == 'None'` | 조건부 증명 |

### NVME-RSV-018 전원 차단 후 유지 상태의 변경

**When** `cmd.CPTPL`이 `Clear` 또는 `Set`인 Reservation Register가 성공하면, 컨트롤러는 `FEAT.ResvPersist_PTPL`을 요청한 값으로 바꾸어야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 예약을 전원 차단 뒤에도 유지할지는 네임스페이스마다 두는 상태이며 등록과 함께 정할 수 있어야 한다
- **검증:** 시험: CPTPL을 11b로 등록하면 Reservation Report의 PTPLS가 1이 되고 10b로 다시 등록하면 0이 된다
- **출처:** S8.8-04, S8.8-05, X6.11-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RegCmd and cmd.CPTPL == 'Set' and Done` | `FEAT.ResvPersist_PTPL` | 조건부 증명 |
| C2 | `RegCmd and cmd.CPTPL == 'Clear' and Done` | `not FEAT.ResvPersist_PTPL` | 조건부 증명 |

### NVME-RSV-019 Host Identifier 변경에 따른 등록 판단

**If** 컨트롤러의 Host Identifier가 다른 값으로 바뀌면, 컨트롤러는 등록 여부와 예약 키와 보유자 지위를 새 Host Identifier가 가리키는 호스트의 것으로 판단하고 새 값이 0h이면 등록하지 않은 호스트로 다루어야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** Set Features나 리셋으로 식별자가 바뀐 컨트롤러는 다른 호스트와 연관되므로 이전 호스트의 권한을 쓰면 안 된다
- **검증:** 시험: 식별자 A로 종류 1h의 예약을 얻은 컨트롤러의 식별자를 B로 바꾸면 Write가 0h/83h로 끝나고 다시 A로 바꾸면 성공한다
- **출처:** X5.21.1.26.1-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `HostRemapped and not PtplLost` | `Resv.HostRegistered == (FEAT.HostId_HOSTID != 0 and NewHost.Registered) and implies(Resv.HostRegistered, Resv.HostKey == NewHost.Key) and Resv.HostHolds == (Resv.HostRegistered and (Resv.Type in {'WEAR','EAAR'} or (Resv.Type != 'None' and NewHost.Holds)))` | 조건부 증명 |

### NVME-RSV-080 Host Identifier가 모두 0h인 컨트롤러의 구분

**While** 이 컨트롤러의 `FEAT.HostId_HOSTID`가 0h인 동안, **When** Host Identifier가 똑같이 0h인 다른 컨트롤러가 자기 호스트를 대상 네임스페이스에 등록하거나 등록을 해제하면, 컨트롤러는 다른 호스트의 일로 다루어 이 컨트롤러와 연관된 호스트의 등록 여부와 예약 키를 바꾸지 않아야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 0h끼리 같은 호스트로 다루면 등록하지 않은 호스트가 예약된 네임스페이스에 쓸 수 있다
- **검증:** 시험: 두 컨트롤러의 Host Identifier가 모두 0h일 때 한쪽으로 등록하고 Exclusive Access 예약을 얻어도 다른 쪽의 Write가 0h/83h로 끝난다
- **출처:** X5.21.1.26.1-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `FEAT.HostId_HOSTID == 0 and stable(FEAT.HostId_HOSTID) and PeerStep and Peer.Resv in {'None','Releases'} and Peer.ZeroIdRegs` | `stable(Resv.HostRegistered) and stable(Resv.HostKey)` | 조건부 증명 |

### NVME-RSV-020 전원 차단 뒤 유지 능력의 지원

**Where** 네임스페이스가 예약 기능을 구현한 경우, NVM 서브시스템은 그 네임스페이스에서 PTPL 상태를 지원하고 Reservation Capabilities의 비트 0인 `IDNS.RESCAP_PTPL`을 1로 표시해야 한다

- **분류:** 기능 · 필수 · EARS 선택 기능
- **근거:** 전원이 나간 사이에 예약이 사라지면 다른 호스트가 보호하던 데이터에 먼저 쓸 수 있다
- **검증:** 시험: RESCAP이 0이 아닌 모든 네임스페이스에서 비트 0이 1이고 CPTPL 11b를 담은 등록이 성공한다
- **출처:** S8.8-04, S8.8-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.NsResv` | `IDNS.RESCAP_PTPL` | 증명됨 |

### NVME-RSV-021 전원 차단 뒤에도 유지하는 예약과 등록

**While** 전원 차단 후 유지 상태인 `FEAT.ResvPersist_PTPL`이 1이고 컨트롤러의 Host Identifier가 0이 아닌 동안, **When** NVM 서브시스템의 전원이 꺼졌다가 들어오면, 컨트롤러는 대상 네임스페이스의 예약을 유지하고 같은 Host Identifier를 쓰는 호스트의 등록과 보유자 지위를 바꾸지 않아야 한다

- **분류:** 신뢰성 · 필수 · EARS 복합
- **근거:** 유지하겠다고 정한 예약이 전원 차단으로 풀리면 다른 호스트가 보유자보다 먼저 데이터를 바꿀 수 있다
- **검증:** 시험: CPTPL 11b로 등록하고 종류 1h의 예약을 얻은 뒤 전원을 끊었다 넣고 Host Identifier를 다시 설정하면 Reservation Report의 RTYPE과 등록 목록과 키가 전원 차단 전과 같다
- **출처:** X8.8.3-C, X6.11-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Power.Cycle and pre(FEAT.ResvPersist_PTPL) and pre(FEAT.HostId_HOSTID) != 0` | `stable(Resv.Type)` | 조건부 증명 |
| C2 | `Power.Cycle and pre(FEAT.ResvPersist_PTPL) and pre(FEAT.HostId_HOSTID) != 0 and not HostRemapped` | `stable(Resv.HostRegistered) and stable(Resv.HostHolds) and stable(Resv.HostKey)` | 조건부 증명 |

### NVME-RSV-022 네임스페이스 사이의 예약 지원 일치

NVM 서브시스템은 모든 네임스페이스가 예약을 똑같이 지원하게 하는 것이 권고된다

- **분류:** 제약 · 권고 · EARS 상시
- **근거:** 네임스페이스마다 지원이 다르면 호스트가 공유 데이터를 둘 네임스페이스를 따로 골라야 한다
- **검증:** 시험: 서브시스템에 있는 모든 네임스페이스의 RESCAP이 같은 값이다
- **출처:** S8.8-02

**계약 없음 (증명 대상 아님):** 같은 문장이 네임스페이스마다 지원이 달라도 된다고 허용한다(NVME-RSV-002). 권고를 계약으로 두면 허용한 구현이 위반으로 증명되므로 시험으로 확인한다

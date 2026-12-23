<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# NVME-ANA 비대칭 네임스페이스 접근 보고

비대칭 네임스페이스 접근(ANA) 상태의 보고, 상태별 명령 처리와 상태 코드, 호스트의 경로 선택과 재시도를 정합니다 (8.20, 8.21).

상태: active · 요구사항 46개 · 계약이 있는 요구사항 46개

## 요구사항

### NVME-ANA-001 ANA 보고 지원 표시

**Where** NVM 서브시스템이 ANA 보고를 지원하는 경우, 컨트롤러는 `IDC.CMIC_ANA`를 1로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 호스트는 이 비트로 ANA 로그와 상태 코드를 쓸 수 있는지 판단한다
- **검증:** 시험: ANA를 지원하는 서브시스템의 모든 컨트롤러에서 CMIC 비트 3이 1이다
- **출처:** S8.20.1-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.ANA` | `IDC.CMIC_ANA` | 증명됨 |

### NVME-ANA-002 ANA Optimized 상태의 보고 능력

**Where** `IDC.CMIC_ANA`가 1인 경우, 컨트롤러는 `IDC.ANACAP_Optimized`를 1로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 다른 상태의 보고는 선택이지만 Optimized 상태의 보고는 필수이다
- **검증:** 시험: CMIC 비트 3이 1인 컨트롤러에서 ANACAP 비트 0이 1이다
- **출처:** S8.20.1-02, S8.20.3.1-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.CMIC_ANA` | `IDC.ANACAP_Optimized` | 증명됨 |

### NVME-ANA-003 선택 ANA 상태의 보고 능력 표시

**If** ANACAP에서 어떤 ANA 상태를 보고할 수 있음을 나타내는 비트가 0이면, 컨트롤러는 그 상태를 `LOG.ANA_State`로 보고하지 않아야 한다

- **분류:** 데이터 · 필수 · EARS 이상 상황
- **근거:** 호스트는 ANACAP에 표시되지 않은 상태를 처리할 준비를 하지 않는다
- **검증:** 시험: 장애 전환 시험에서 로그 0Ch에 나타난 02h, 03h, 04h, 0Fh 각각에 대해 ANACAP 비트 1, 2, 3, 4가 1이다
- **출처:** S8.20.1-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.CMIC_ANA and not IDC.ANACAP_NonOptimized` | `LOG.ANA_State != 'NonOptimized'` | 조건부 증명 |
| C2 | `IDC.CMIC_ANA and not IDC.ANACAP_Inaccessible` | `LOG.ANA_State != 'Inaccessible'` | 조건부 증명 |
| C3 | `IDC.CMIC_ANA and not IDC.ANACAP_PersistentLoss` | `LOG.ANA_State != 'PersistentLoss'` | 조건부 증명 |
| C4 | `IDC.CMIC_ANA and not IDC.ANACAP_Change` | `LOG.ANA_State != 'Change'` | 조건부 증명 |

### NVME-ANA-004 현재 ANA 상태의 보고

**While** 이전에 보고한 상태가 ANA Persistent Loss가 아닌 동안, **If** `ANA.State`가 컨트롤러가 보고할 수 있는 상태이면, 컨트롤러는 `LOG.ANA_State`를 `ANA.State`와 같은 값으로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 복합
- **근거:** 호스트의 경로 선택이 이 로그에 달려 있다
- **검증:** 시험: 두 컨트롤러 사이에서 접근 권한을 옮긴 뒤 각 컨트롤러의 로그 0Ch가 01h와 구성에 맞는 상태를 돌려준다
- **출처:** S8.20.3.1-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.CMIC_ANA and pre(LOG.ANA_State) != 'PersistentLoss' and AnaReportable` | `LOG.ANA_State == ANA.State` | 조건부 증명 |

### NVME-ANA-005 ANA 변경 알림 지원

**Where** `IDC.CMIC_ANA`가 1인 경우, 컨트롤러는 ANA 변경 알림을 지원하여 `IDC.OAES_AnaChange`를 1로 보고해야 한다

- **분류:** 인터페이스 · 필수 · EARS 선택 기능
- **근거:** 호스트가 로그를 계속 읽지 않고도 경로 변화를 알 수 있어야 한다
- **검증:** 시험: CMIC 비트 3이 1인 컨트롤러에서 OAES 비트 11이 1이고 기능 0Bh의 비트 11을 1로 설정하는 명령이 성공한다
- **출처:** S8.20.1-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.CMIC_ANA` | `IDC.OAES_AnaChange` | 증명됨 |

### NVME-ANA-006 ANA 로그 지원

**Where** `IDC.CMIC_ANA`가 1인 경우, 컨트롤러는 로그 0Ch(Asymmetric Namespace Access)를 지원해야 한다

- **분류:** 인터페이스 · 필수 · EARS 선택 기능
- **근거:** 이 로그가 그룹별 상태를 알리는 유일한 자료이다
- **검증:** 시험: CMIC 비트 3이 1인 컨트롤러에서 로그 식별자 0Ch의 Get Log Page가 성공한다
- **출처:** S8.20.1-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.CMIC_ANA` | `Impl.LID_ANA` | 증명됨 |

### NVME-ANA-007 유효한 ANA 그룹 번호의 존재

**Where** `IDC.CMIC_ANA`가 1인 경우, 컨트롤러는 `IDC.ANAGRPMAX`를 1 이상으로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 0이면 유효한 그룹 번호가 하나도 없다
- **검증:** 시험: CMIC 비트 3이 1인 컨트롤러에서 ANAGRPMAX가 0이 아니다
- **출처:** 파생: S8.20.1-03은 연결된 네임스페이스마다 유효한 그룹 번호를 요구하고 유효한 번호는 1 이상 ANAGRPMAX 이하이다(8.20.2절). 따라서 ANAGRPMAX는 1 이상이어야 한다. Figure 251의 필드 설명도 같은 조건을 둔다

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.CMIC_ANA` | `IDC.ANAGRPMAX >= 1` | 증명됨 |

### NVME-ANA-008 네임스페이스의 ANA 그룹 번호

**Where** `IDC.CMIC_ANA`가 1인 경우, **While** 네임스페이스가 NVM 서브시스템의 컨트롤러 하나 이상에 연결되어 있는 동안, 컨트롤러는 그 네임스페이스를 ANA 그룹 하나에 넣고 `NS.ANAGRPID`를 1 이상 `IDC.ANAGRPMAX` 이하로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 복합
- **근거:** 그룹 번호가 없으면 호스트가 네임스페이스의 ANA 상태를 찾을 수 없다
- **검증:** 시험: 연결된 모든 네임스페이스의 ANAGRPID가 1과 ANAGRPMAX 사이이고 네임스페이스가 연결된 컨트롤러마다 로그 0Ch의 그룹 설명자 중 정확히 하나가 그 NSID를 담고 있다
- **출처:** S8.20.1-03, S5.15.2.1-23

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.CMIC_ANA and NS.AttachedAny` | `1 <= NS.ANAGRPID <= IDC.ANAGRPMAX` | 조건부 증명 |
| C2 | `IDC.CMIC_ANA and NS.AttachedHere` | `LOG.ANA_NsListings == 1` | 증명됨 |

### NVME-ANA-009 ANA 그룹 번호의 유일성

**When** NVM 서브시스템의 서로 다른 두 ANA 그룹을 비교하면, NVM 서브시스템은 두 그룹의 번호를 서로 다르게 두어야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 번호가 겹치면 여러 컨트롤러의 로그를 모아 경로를 판단할 수 없다
- **검증:** 시험: 모든 컨트롤러의 로그 0Ch를 모았을 때 같은 ANA 그룹 번호에 속한 NSID 집합의 상태가 컨트롤러마다 하나씩만 나온다
- **출처:** S8.20.2-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.CMIC_ANA and AnaPair.Distinct` | `AnaPair.IdA != AnaPair.IdB` | 증명됨 |

### NVME-ANA-010 연결된 동안의 ANA 그룹 번호 고정

**Where** `IDC.ANACAP_GrpIdFixed`가 1인 경우, **While** 네임스페이스가 NVM 서브시스템의 컨트롤러 하나 이상에 계속 연결되어 있는 동안, 컨트롤러는 `NS.ANAGRPID`를 바꾸지 않아야 한다

- **분류:** 데이터 · 필수 · EARS 복합
- **근거:** 호스트가 그룹 번호를 한 번만 읽고 계속 쓴다
- **검증:** 시험: ANACAP 비트 6이 1인 장치에서 상태 전이를 100회 일으켜도 연결된 네임스페이스의 ANAGRPID가 처음 값과 같다
- **출처:** S8.20.2-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.CMIC_ANA and IDC.ANACAP_GrpIdFixed and pre(NS.AttachedAny) and NS.AttachedAny` | `stable(NS.ANAGRPID)` | 조건부 증명 |

### NVME-ANA-011 ANA 그룹 번호 변경 알림

**While** `FEAT.AsyncEventCfg_AnaChange`가 1인 동안, **When** `NS.ANAGRPID`가 바뀌면, 컨트롤러는 ANA 변경 알림을 보내야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 호스트가 알고 있던 그룹과 상태의 대응이 더는 맞지 않는다
- **검증:** 시험: ANACAP 비트 6이 0인 장치에서 네임스페이스의 그룹을 옮기면 대기 중인 Asynchronous Event Request가 유형 2h 정보 03h로 완료된다
- **출처:** S8.20.2-03, S8.20.3.6-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.CMIC_ANA and pre(FEAT.AsyncEventCfg_AnaChange) and changed(NS.ANAGRPID)` | `AE.Raised == 'AnaChange'` | 조건부 증명 |

### NVME-ANA-012 ANA 상태 전이 실패 알림

**While** `FEAT.AsyncEventCfg_AnaChange`가 1인 동안, **If** 시작된 ANA 상태 전이가 끝나지 못하고 이전 상태로 되돌아가면, 컨트롤러는 ANA 변경 알림을 보내야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 전이를 기다리는 호스트가 새 상태를 끝없이 기다리지 않게 한다
- **검증:** 시험: 전이 도중에 상대 컨트롤러의 접근을 막아 전이를 실패시키면 이벤트가 유형 2h 정보 03h로 완료되고 로그 0Ch의 상태는 이전 값이다
- **출처:** S8.20.3.6-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.CMIC_ANA and pre(FEAT.AsyncEventCfg_AnaChange) and ANA.TransitionFailed` | `AE.Raised == 'AnaChange'` | 조건부 증명 |

### NVME-ANA-013 새 ANA 상태 진입 알림

**While** `FEAT.AsyncEventCfg_AnaChange`가 1인 동안, **When** 네임스페이스 연결이 아닌 이유로 ANA Change가 아닌 새 `ANA.State`에 들어가면, 컨트롤러는 ANA 변경 알림을 보내야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 호스트가 명령을 보낼 컨트롤러를 다시 골라야 한다
- **검증:** 시험: 01h, 02h, 03h, 04h로 들어갈 때마다 이벤트가 한 번씩 보고되고 0Fh로 들어갈 때와 네임스페이스를 연결할 때는 보고되지 않는다
- **출처:** S8.20.3.6-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.CMIC_ANA and pre(FEAT.AsyncEventCfg_AnaChange) and changed(ANA.State) and ANA.State != 'Change' and not ANA.EntryByAttach` | `AE.Raised == 'AnaChange'` | 조건부 증명 |

### NVME-ANA-014 접근 가능한 ANA 상태의 명령 처리

**While** `ANA.State`가 ANA Optimized이거나 ANA Non-Optimized인 동안, **When** 명령을 처리하면, 컨트롤러는 ANA 상태를 이유로 명령을 실패시키지 않아야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 두 상태는 성능만 다르고 모든 명령과 기능이 이 규격대로 동작해야 한다
- **검증:** 시험: 01h와 02h 상태의 컨트롤러에 같은 명령 묶음을 보내면 유형 3h의 상태 01h~03h가 나오지 않고 돌려받은 데이터가 같다
- **출처:** S8.20.3.1-02, S8.20.3.1-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.CMIC_ANA and cmd.op != 'None' and ANA.State in {'Optimized','NonOptimized'}` | `not AnaError` | 조건부 증명 |

### NVME-ANA-015 ANA Persistent Loss 상태의 고정

**If** 이전에 보고한 상태가 ANA Persistent Loss이고 네임스페이스의 ANA 그룹이 바뀌지 않았으면, 컨트롤러는 `LOG.ANA_State`를 ANA Persistent Loss로 유지해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 호스트는 이 상태를 본 경로를 버리고 다시 확인하지 않는다
- **검증:** 시험: 04h를 보고한 그룹에 대해 접근 구성을 바꾸고 리셋해도 로그 0Ch가 계속 04h를 돌려준다
- **출처:** S8.20.3.4-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.CMIC_ANA and pre(LOG.ANA_State) == 'PersistentLoss' and stable(NS.ANAGRPID) and IDC.ANACAP_PersistentLoss` | `LOG.ANA_State == 'PersistentLoss'` | 조건부 증명 |

### NVME-ANA-016 ANA Inaccessible 상태의 명령 실패

**While** 명령에 지정된 네임스페이스의 `ANA.State`가 ANA Inaccessible인 동안, **When** Figure 498에 따로 정해지지 않은 명령을 처리하면, 컨트롤러는 명령을 `AnaInaccessible` 상태로 실패시켜야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 호스트가 다른 컨트롤러로 명령을 옮길 수 있는 상태 코드이다
- **검증:** 시험: 03h 상태의 네임스페이스에 Read, Write, Flush, 예약 명령, Format NVM, Device Self-test를 보내면 모두 3h/02h로 끝난다
- **출처:** S8.20.3.3-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AnaInacc and AnaGated` | `cqe.status`로 `AnaInaccessible` 보고 | 조건부 증명 |

### NVME-ANA-017 ANA Persistent Loss 상태의 명령 실패

**While** 명령에 지정된 네임스페이스의 `ANA.State`가 ANA Persistent Loss인 동안, **When** Figure 498에 따로 정해지지 않은 명령을 처리하면, 컨트롤러는 명령을 `AnaPersistentLoss` 상태로 실패시켜야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 호스트가 이 경로를 다시 시도하지 않아도 됨을 안다
- **검증:** 시험: 04h 상태의 네임스페이스에 Read, Write, Flush, 예약 명령, Format NVM, Device Self-test를 보내면 모두 3h/01h로 끝난다
- **출처:** S8.20.3.4-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AnaLost and AnaGated` | `cqe.status`로 `AnaPersistentLoss` 보고 | 조건부 증명 |

### NVME-ANA-018 ANA Change 상태의 명령 실패

**While** 명령에 지정된 네임스페이스의 `ANA.State`가 ANA Change인 동안, **When** Figure 498에 따로 정해지지 않은 명령을 처리하면, 컨트롤러는 명령을 `AnaTransition` 상태로 실패시켜야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 호스트가 잠시 뒤 같은 컨트롤러에 다시 시도할 수 있음을 안다
- **검증:** 시험: 0Fh 상태의 네임스페이스에 Read, Write, Flush, 예약 명령, Format NVM, Device Self-test를 보내면 모두 3h/03h로 끝난다
- **출처:** S8.20.3.5-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AnaMoving and AnaGated` | `cqe.status`로 `AnaTransition` 보고 | 조건부 증명 |

### NVME-ANA-019 ANA 상태의 영향을 받지 않는 명령

**When** NSID를 쓰지 않는 공통 Admin 명령이나 `GetLogPage` 또는 `Identify` 명령을 처리하면, 컨트롤러는 ANA 상태를 이유로 명령을 실패시키지 않아야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 접근할 수 없는 상태에서도 호스트가 컨트롤러를 관리하고 상태를 확인할 수 있어야 한다
- **검증:** 시험: 모든 네임스페이스가 03h인 컨트롤러에서 큐 생성과 삭제, Abort, Keep Alive, Identify, 로그 0Ch 읽기가 모두 유형 3h가 아닌 상태로 끝난다
- **출처:** X8.20.4-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `NoNsidAdmin or cmd.op in {'GetLogPage','Identify'}` | `not AnaError` | 조건부 증명 |

### NVME-ANA-020 접근할 수 없는 네임스페이스의 오류 로그 항목

**While** `ANA.State`가 ANA Inaccessible, ANA Persistent Loss, ANA Change 중 하나인 동안, **When** 오류 정보 로그(01h)를 읽는 `GetLogPage` 명령을 처리하면, 컨트롤러는 그 네임스페이스에 관한 항목을 로그에서 뺄 수 있다

- **분류:** 데이터 · 허용 · EARS 복합
- **근거:** 다른 컨트롤러 쪽에 있는 오류 정보를 가져오지 못할 수 있다
- **검증:** 검사: 호스트 소프트웨어가 03h 상태인 네임스페이스의 오류 항목이 없어도 로그를 잘못된 것으로 처리하지 않는다
- **출처:** S8.20.4-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `(AnaInacc or AnaLost or AnaMoving) and cmd.op == 'GetLogPage' and cmd.LID == 'Error'` | `not LOG.Error_NsEntry` 허용 | 증명됨 |

### NVME-ANA-021 접근할 수 없는 상태의 기능 저장 거부

**While** `ANA.State`가 ANA Inaccessible이거나 ANA Change인 동안, **If** 그 네임스페이스를 지정한 `SetFeatures` 명령의 `cmd.SV`가 1이면, 컨트롤러는 명령을 `FidNotSaveable` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 이 상태에서는 저장한 값을 네임스페이스에 남길 수 없다
- **검증:** 시험: 03h와 0Fh 상태에서 Save 비트가 1인 Set Features가 1h/0Dh 또는 해당 ANA 상태 코드로 끝나고 전이 뒤에 읽은 저장 값이 그대로이다
- **출처:** S8.20.4-02, S8.20.4-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `(AnaInacc or AnaMoving) and cmd.op == 'SetFeatures' and cmd.NsidKind == 'Active' and cmd.SV` | `cqe.status`로 `FidNotSaveable` 보고 | 조건부 증명 |

### NVME-ANA-022 모든 네임스페이스를 향한 기능 설정 거부

**While** `ANA.State`가 ANA Inaccessible이거나 ANA Change인 동안, **If** `SetFeatures` 명령의 `cmd.NSID`가 FFFFFFFFh이면, 컨트롤러는 명령을 각각 `AnaInaccessible`과 `AnaTransition` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 일부 네임스페이스에만 적용된 설정이 성공으로 보고되지 않게 한다
- **검증:** 시험: 연결된 네임스페이스가 03h이면 NSID가 FFFFFFFFh인 Set Features가 3h/02h로 끝나고 0Fh이면 3h/03h로 끝난다
- **출처:** S8.20.4-03, S8.20.4-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AnaInacc and cmd.op == 'SetFeatures' and cmd.NsidKind == 'Broadcast'` | `cqe.status`로 `AnaInaccessible` 보고 | 조건부 증명 |
| C2 | `AnaMoving and cmd.op == 'SetFeatures' and cmd.NsidKind == 'Broadcast'` | `cqe.status`로 `AnaTransition` 보고 | 조건부 증명 |

### NVME-ANA-023 ANA Persistent Loss 상태의 기능 설정 거부

**While** `ANA.State`가 ANA Persistent Loss인 동안, **When** NSID로 그 네임스페이스나 FFFFFFFFh를 지정한 `SetFeatures` 명령을 처리하면, 컨트롤러는 기능의 종류와 관계없이 명령을 `AnaPersistentLoss` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 다시 접근할 수 없는 네임스페이스에는 어떤 설정도 의미가 없다
- **검증:** 시험: 04h 상태의 네임스페이스를 지정한 Set Features(84h)와 Set Features(05h)와 NSID가 FFFFFFFFh인 Set Features(05h)가 모두 3h/01h로 끝난다
- **출처:** S8.20.4-06

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AnaLost and cmd.op == 'SetFeatures' and cmd.NsidKind in {'Active','Broadcast'}` | `cqe.status`로 `AnaPersistentLoss` 보고 | 조건부 증명 |

### NVME-ANA-024 ANA Inaccessible 상태에서 쓸 수 없는 기능

**While** `ANA.State`가 ANA Inaccessible인 동안, **If** NSID로 그 네임스페이스나 FFFFFFFFh를 지정한 `SetFeatures`나 `GetFeatures` 명령이 기능 03h, 05h, 0Ah, 82h, 83h 중 하나를 지정하면, 컨트롤러는 명령을 `AnaInaccessible` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 다섯 기능의 값은 네임스페이스에 접근해야 읽거나 바꿀 수 있다
- **검증:** 시험: 03h 상태에서 다섯 기능의 Set Features와 Get Features가 모두 3h/02h로 끝나고 기능 84h의 Get Features는 성공한다
- **출처:** S8.20.4-02, S8.20.4-07

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AnaInacc and cmd.op in {'SetFeatures','GetFeatures'} and AnaFidBlocked` | `cqe.status`로 `AnaInaccessible` 보고 | 조건부 증명 |

### NVME-ANA-025 ANA Persistent Loss 상태에서 쓸 수 없는 기능

**While** `ANA.State`가 ANA Persistent Loss인 동안, **If** NSID로 그 네임스페이스나 FFFFFFFFh를 지정한 `GetFeatures` 명령이 기능 03h, 05h, 0Ah, 82h, 83h 중 하나를 지정하면, 컨트롤러는 명령을 `AnaPersistentLoss` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 다섯 기능의 값은 네임스페이스에 접근해야 읽을 수 있다
- **검증:** 시험: 04h 상태에서 다섯 기능의 Get Features가 모두 3h/01h로 끝난다
- **출처:** S8.20.4-08

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AnaLost and cmd.op == 'GetFeatures' and AnaFidBlocked` | `cqe.status`로 `AnaPersistentLoss` 보고 | 조건부 증명 |

### NVME-ANA-026 ANA Change 상태에서 쓸 수 없는 기능

**While** `ANA.State`가 ANA Change인 동안, **If** NSID로 그 네임스페이스나 FFFFFFFFh를 지정한 `SetFeatures`나 `GetFeatures` 명령이 기능 03h, 05h, 0Ah, 82h, 83h 중 하나를 지정하면, 컨트롤러는 명령을 `AnaTransition` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 전이가 끝난 뒤 다시 시도하면 성공할 수 있음을 알린다
- **검증:** 시험: 0Fh 상태에서 다섯 기능의 Set Features와 Get Features가 모두 3h/03h로 끝난다
- **출처:** S8.20.4-04, S8.20.4-09

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AnaMoving and cmd.op in {'SetFeatures','GetFeatures'} and AnaFidBlocked` | `cqe.status`로 `AnaTransition` 보고 | 조건부 증명 |

### NVME-ANA-027 용량 정보를 얻을 컨트롤러

**When** ANA를 보고하는 NVM 서브시스템에서 네임스페이스의 용량 정보(NUSE와 NVMCAP)를 사용하면, 호스트는 ANA Optimized나 ANA Non-Optimized 상태를 보고하는 컨트롤러가 돌려준 값을 쓰는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 이벤트
- **근거:** ANA Inaccessible이나 ANA Persistent Loss 상태의 컨트롤러는 두 필드를 0h로 돌려준다
- **검증:** 시험: 한 컨트롤러가 03h이고 다른 컨트롤러가 01h일 때 호스트가 표시하는 사용량이 01h 컨트롤러의 NUSE와 같다
- **출처:** S8.20.3.3-01, S8.20.3.4-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.CMIC_ANA and Host.UsesCapacity` | `Host.CapacityFrom in {'Optimized','NonOptimized'}` | 증명됨 |

### NVME-ANA-028 ANA Optimized 컨트롤러 우선 선택

**While** 이 컨트롤러나 다른 컨트롤러가 ANA Optimized 상태를 보고하는 동안, **When** 네임스페이스에 명령을 보낼 컨트롤러를 고르면, 호스트는 ANA Optimized 상태를 보고하는 컨트롤러를 고르는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 복합
- **근거:** 접근 특성이 가장 좋은 경로이다
- **검증:** 시험: 한 컨트롤러가 01h이고 다른 컨트롤러가 02h일 때 모든 I/O 명령이 01h 컨트롤러로 간다
- **출처:** S8.20.1-01, S8.21.1-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.CMIC_ANA and Host.PicksPath and (Host.AnaSeen == 'Optimized' or Path.OtherOptimized)` | `Host.PathState == 'Optimized'` | 증명됨 |

### NVME-ANA-029 ANA Non-Optimized 컨트롤러 선택

**While** ANA Optimized 상태를 보고하는 컨트롤러가 없고 ANA Non-Optimized 상태를 보고하는 컨트롤러가 있는 동안, **When** 네임스페이스에 명령을 보낼 컨트롤러를 고르면, 호스트는 ANA Non-Optimized 상태를 보고하는 컨트롤러를 고르는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 복합
- **근거:** 성능은 낮지만 모든 명령이 처리되는 경로이다
- **검증:** 시험: 컨트롤러 둘이 02h와 03h일 때 모든 I/O 명령이 02h 컨트롤러로 간다
- **출처:** S8.20.1-01, S8.21.1-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.CMIC_ANA and Host.PicksPath and Host.AnaSeen != 'Optimized' and not Path.OtherOptimized and (Host.AnaSeen == 'NonOptimized' or Path.OtherNonOptimized)` | `Host.PathState == 'NonOptimized'` | 증명됨 |

### NVME-ANA-030 ANA Inaccessible 컨트롤러의 선택

**While** ANA Optimized나 ANA Non-Optimized 상태를 보고하는 컨트롤러가 없고 ANA Inaccessible 상태를 보고하는 컨트롤러가 있는 동안, **When** 네임스페이스에 명령을 보낼 컨트롤러를 고르면, 호스트는 ANA Change 상태를 보고하는 컨트롤러를 고르는 경우가 아니면 ANA Inaccessible 상태를 보고하는 컨트롤러를 고르는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 복합
- **근거:** 상태 전이가 진행 중이어서 곧 접근할 수 있게 될 수 있다
- **검증:** 시험: 컨트롤러 둘이 03h와 04h이면 호스트가 03h 컨트롤러에만 다시 시도하고 01h로 바뀐 뒤 I/O를 재개한다
- **출처:** S8.21.1-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.CMIC_ANA and Host.PicksPath and Host.AnaSeen not in {'Optimized','NonOptimized'} and not OtherUsable and (Host.AnaSeen == 'Inaccessible' or Path.OtherInaccessible)` | `Host.PathState == 'Inaccessible' or (Host.PathState == 'Change' and (Host.AnaSeen == 'Change' or Path.OtherChange))` | 증명됨 |

### NVME-ANA-031 알고 있는 ANA 상태의 갱신

**When** ANA 로그 읽기가 성공하거나 명령이 ANA 상태 코드로 실패하면, 호스트는 `Host.AnaSeen`을 로그가 보고한 상태 또는 상태 코드가 뜻하는 상태로 바꾸는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 이벤트
- **근거:** 로그와 상태 코드는 모두 경로 사용 여부를 정하는 근거이다
- **검증:** 시험: 3h/01h, 3h/02h, 3h/03h로 끝난 명령 직후와 로그 0Ch를 읽은 직후에 드라이버가 기록한 경로 상태가 각각 04h, 03h, 0Fh와 로그의 값이다
- **출처:** S8.21.2-01, S8.21.3-01, S8.21.4-01, S8.21.4-03, S8.21.4-07

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.CMIC_ANA and AnaLogRead` | `Host.AnaSeen == pre(LOG.ANA_State)` | 증명됨 |
| C2 | `IDC.CMIC_ANA and pre(cqe.status) == 'AnaInaccessible'` | `Host.AnaSeen == 'Inaccessible'` | 증명됨 |
| C3 | `IDC.CMIC_ANA and pre(cqe.status) == 'AnaPersistentLoss'` | `Host.AnaSeen == 'PersistentLoss'` | 증명됨 |
| C4 | `IDC.CMIC_ANA and pre(cqe.status) == 'AnaTransition'` | `Host.AnaSeen == 'Change'` | 증명됨 |

### NVME-ANA-032 ANA Persistent Loss 컨트롤러 사용 중단

**While** `Host.AnaSeen`이 ANA Persistent Loss인 동안, 호스트는 이 컨트롤러로 그 ANA 그룹의 네임스페이스를 지정한 명령을 보내지 않는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 상태
- **근거:** 이 상태에서는 다른 상태로 바뀌지 않으므로 다시 시도해도 실패한다
- **검증:** 시험: 3h/01h로 끝난 명령이 있거나 로그가 04h를 보고한 뒤에는 그 컨트롤러로 가는 해당 그룹의 I/O 명령이 없다
- **출처:** S8.21.3-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.CMIC_ANA and pre(Host.AnaSeen) == 'PersistentLoss'` | `not AnaAimed` | 조건부 증명 |

### NVME-ANA-033 ANA Inaccessible 컨트롤러 사용 중단

**While** `Host.AnaSeen`이 ANA Inaccessible이고 접근할 수 있는 다른 컨트롤러가 있는 동안, 호스트는 이 컨트롤러로 그 ANA 그룹의 네임스페이스를 지정한 명령을 보내지 않는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 상태
- **근거:** 그룹의 모든 네임스페이스가 같은 상태이므로 모두 실패한다
- **검증:** 시험: 그룹에 네임스페이스가 3개일 때 하나가 3h/02h로 실패하면 나머지 둘의 I/O 명령도 다른 컨트롤러로 옮겨 간다
- **출처:** S8.21.2-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.CMIC_ANA and pre(Host.AnaSeen) == 'Inaccessible' and OtherUsable` | `not AnaAimed` | 조건부 증명 |

### NVME-ANA-034 다른 컨트롤러에서의 재시도

**While** ANA Optimized나 ANA Non-Optimized 상태를 보고하는 다른 컨트롤러가 있는 동안, **If** DNR이 0이고 재시도 지연이 지난 실패한 명령의 상태가 `AnaInaccessible`이나 `AnaPersistentLoss`이면, 호스트는 그 명령을 접근할 수 있는 다른 컨트롤러에 다시 보내는 것이 권고된다

- **분류:** 신뢰성 · 권고 · EARS 복합
- **근거:** 한 경로의 상태가 상위 소프트웨어의 I/O 오류로 이어지지 않게 한다
- **검증:** 시험: 쓰기 부하 중에 한 컨트롤러를 03h로 바꾸면 3h/02h로 끝난 명령이 모두 다른 컨트롤러에서 성공하고 상위에 보고된 오류가 없다
- **출처:** S8.20.3.3-03, S8.20.3.4-04, S8.21.2-01, S8.21.3-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.CMIC_ANA and OtherUsable and Retryable and Fail.Status in {'AnaInaccessible','AnaPersistentLoss'}` | `Host.RetryVia == 'Other'` | 증명됨 |

### NVME-ANA-035 접근할 수 있는 컨트롤러가 없을 때의 재시도

**While** ANA Optimized나 ANA Non-Optimized 상태를 보고하는 컨트롤러가 없고 처음 실패한 뒤 지난 시간이 `IDC.ANATT`초보다 짧은 동안, **If** ANA 상태 때문에 명령이 실패했고 DNR이 0이며, 이 컨트롤러가 ANA Inaccessible이거나 이 컨트롤러는 ANA Persistent Loss이고 다른 컨트롤러가 ANA Inaccessible 상태를 보고하면, 호스트는 재시도를 그만두지 않고 다시 보낼 때에는 ANA Inaccessible 상태를 보고하는 컨트롤러를 고르며, 이 컨트롤러가 ANA Persistent Loss이면 재시도 지연이 지났을 때 그 다른 컨트롤러에 다시 보내는 것이 권고된다

- **분류:** 신뢰성 · 권고 · EARS 복합
- **근거:** 전이는 길어도 ANATT 안에 끝나므로 그 전에 포기하면 피할 수 있는 오류가 된다
- **검증:** 시험: ANATT가 10인 장치에서 두 컨트롤러를 9초 동안 03h로 두었다가 01h로 바꾸면 명령이 성공하고 상위에 보고된 오류가 없다
- **출처:** S8.20.3.3-04, S8.20.3.4-05, S8.21.2-02, S8.21.4-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.CMIC_ANA and not OtherUsable and pre(Host.AnaSeen) == 'Inaccessible' and AnaWindow and FailIsAna and not Fail.DNR` | `Host.RetryVia != 'GiveUp' and implies(Host.RetryVia in {'Same','Other'}, Host.RetryState == 'Inaccessible')` | 증명됨 |
| C2 | `IDC.CMIC_ANA and not OtherUsable and Path.OtherInaccessible and pre(Host.AnaSeen) == 'PersistentLoss' and AnaWindow and FailIsAna and not Fail.DNR` | `Host.RetryVia != 'GiveUp' and implies(Host.RetryVia in {'Same','Other'}, Host.RetryState == 'Inaccessible')` | 증명됨 |
| C3 | `IDC.CMIC_ANA and not OtherUsable and Path.OtherInaccessible and pre(Host.AnaSeen) == 'PersistentLoss' and AnaWindow and FailIsAna and Retryable` | `Host.RetryVia == 'Other'` | 증명됨 |

### NVME-ANA-036 ANA Change 상태의 재시도

**While** 처음 실패한 뒤 지난 시간이 `IDC.ANATT`초보다 짧은 동안, **If** 명령이 `AnaInaccessible`이나 `AnaTransition` 상태로 실패했고 DNR이 0이며 `Host.AnaSeen`이 ANA Change이면, 호스트는 재시도를 그만두지 않고 재시도 지연과 `Host.RetryEvery`가 지나면 같은 컨트롤러나 접근할 수 있는 다른 컨트롤러에 다시 보내는 것이 권고된다

- **분류:** 신뢰성 · 권고 · EARS 복합
- **근거:** 이 상태는 새 상태로 가는 도중에만 나타난다
- **검증:** 시험: ANATT가 30인 장치에서 0Fh 상태를 29초 유지한 뒤 01h로 바꾸면 명령이 성공하고 상위에 보고된 오류가 없다
- **출처:** S8.20.3.5-02, S8.21.4-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.CMIC_ANA and pre(Host.AnaSeen) == 'Change' and AnaWindow and Fail.Status in {'AnaInaccessible','AnaTransition'} and not Fail.DNR` | `Host.RetryVia != 'GiveUp'` | 증명됨 |
| C2 | `IDC.CMIC_ANA and pre(Host.AnaSeen) == 'Change' and AnaWindow and Fail.Status in {'AnaInaccessible','AnaTransition'} and Retryable and T.SinceAnaTry >= pre(Host.RetryEvery)` | `Host.RetryVia == 'Same' or (Host.RetryVia == 'Other' and OtherUsable)` | 증명됨 |

### NVME-ANA-037 같은 컨트롤러에 다시 보내기 전의 대기

**While** `Host.AnaSeen`이 ANA Inaccessible이거나 ANA Change인 동안, **If** 이 컨트롤러의 그 상태를 명령의 완료 상태나 ANA 로그로 마지막으로 알게 된 뒤 지난 시간이 `Host.RetryEvery`보다 짧으면, 호스트는 이 컨트롤러로 그 ANA 그룹의 네임스페이스를 지정한 명령을 보내지 않는 것이 권고된다

- **분류:** 성능 · 권고 · EARS 복합
- **근거:** 전이 중에 곧바로 다시 보내면 같은 실패만 되풀이된다
- **검증:** 시험: ANATT가 30이고 간격이 10초이면 같은 명령의 재시도가 10초 이상 떨어져 관찰되고 그 사이에 그룹의 다른 명령도 가지 않는다
- **출처:** S8.20.3.5-02, S8.21.4-01, S8.21.4-05, S8.21.2-02, S8.21.4-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.CMIC_ANA and pre(Host.AnaSeen) in {'Inaccessible','Change'} and T.SinceAnaTry < pre(Host.RetryEvery)` | `not AnaAimed` | 조건부 증명 |
| C2 | `IDC.CMIC_ANA and pre(Host.AnaSeen) in {'Inaccessible','Change'} and T.SinceAnaTry < pre(Host.RetryEvery) and FailIsAna` | `Host.RetryVia != 'Same'` | 증명됨 |

### NVME-ANA-038 재시도 간격의 균등

**Where** ANA 보고를 지원하는(`IDC.CMIC_ANA`가 1인) 경우, **While** `Host.AnaSeen`이 ANA Inaccessible이거나 ANA Change이고 처음 실패한 뒤 지난 시간이 `IDC.ANATT`초보다 짧은 동안, 호스트는 `Host.RetryEvery`를 `IDC.ANATT`초를 나머지 없이 나누는 0보다 큰 한 값으로 유지하는 것이 권고된다

- **분류:** 성능 · 권고 · EARS 복합
- **근거:** ANATT를 같은 간격으로 나누면 전이가 언제 끝나도 늦지 않게 알아챈다
- **검증:** 시험: ANATT가 30인 장치에서 재시도 사이의 간격이 10초 3회 또는 3초 10회처럼 모두 같다
- **출처:** S8.21.4-05, S8.21.2-02, S8.21.4-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.CMIC_ANA and AnaWindow and Host.AnaSeen in {'Inaccessible','Change'}` | `Host.RetryEvery > 0 and Host.RetryEvery <= ms(1000 * IDC.ANATT) and Host.RetryRem == 0` | 증명됨 |
| C2 | `IDC.CMIC_ANA and AnaWindow and Host.AnaSeen in {'Inaccessible','Change'} and pre(AnaWindow) and pre(Host.AnaSeen) in {'Inaccessible','Change'} and pre(Host.RetryEvery) > 0 and pre(Host.RetryEvery) <= ms(1000 * IDC.ANATT) and pre(Host.RetryRem) == 0` | `stable(Host.RetryEvery)` | 증명됨 |

### NVME-ANA-039 ANA 변경 알림 뒤의 로그 읽기

**When** ANA 변경 알림을 받으면, 호스트는 ANA 로그를 읽어 ANA 상태의 변화와 ANA 그룹에 든 NSID의 추가와 제거와 이동을 모두 확인하는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 이벤트
- **근거:** 알림에는 어느 그룹이 어떻게 바뀌었는지가 들어 있지 않다
- **검증:** 시험: 알림을 받은 뒤 로그 0Ch 읽기가 관찰되고 첫 읽기가 실패하면 다시 읽으며 읽기가 성공하기 전에는 드라이버가 기록한 경로 상태가 확인된 것으로 표시되지 않는다
- **출처:** S8.21.4-03, S8.21.5-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.CMIC_ANA and Host.AnaNoticeOpen` | `not Host.AnaConfirmed` | 증명됨 |

### NVME-ANA-040 재시도 실패 뒤의 로그 읽기

**If** ANA 상태 때문에 다시 보낸 명령이 오류로 끝나면, 호스트는 네임스페이스에 접근을 제공하는 컨트롤러마다 ANA 로그를 읽어 새 ANA 상태를 확인하는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 이상 상황
- **근거:** 새 상태를 알아야 어느 컨트롤러로 명령을 다시 보낼지 정할 수 있다
- **검증:** 시험: 재시도가 3h/02h로 끝나면 그 네임스페이스에 연결된 모든 컨트롤러에서 로그 0Ch 읽기가 관찰된다
- **출처:** S8.21.4-07

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.CMIC_ANA and AnaRetryFailed` | `not Host.AnaConfirmed` | 증명됨 |
| C2 | `IDC.CMIC_ANA and Host.AnaRetryOpen and Path.LogsRead < Path.Count` | `not Host.AnaConfirmed` | 증명됨 |

### NVME-ANA-041 ANATT가 지난 뒤의 컨트롤러 변경

**While** `Host.AnaSeen`이 ANA Inaccessible이거나 ANA Change인 동안, **If** 처음 실패한 뒤 `IDC.ANATT`초가 지났으면, 호스트는 이 컨트롤러로 그 ANA 그룹의 네임스페이스를 지정한 명령을 새로 보내거나 다시 보내지 않는 것이 권고된다

- **분류:** 신뢰성 · 권고 · EARS 복합
- **근거:** 약속한 시간 안에 전이가 끝나지 않은 컨트롤러는 더 기다릴 근거가 없다
- **검증:** 시험: ANATT가 10인 장치를 0Fh 상태로 계속 두면 10초 이후의 명령이 다른 컨트롤러로만 간다
- **출처:** S8.21.4-08, S8.21.4-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.CMIC_ANA and pre(Host.AnaSeen) in {'Inaccessible','Change'} and not AnaWindow` | `not AnaAimed` | 조건부 증명 |
| C2 | `IDC.CMIC_ANA and pre(Host.AnaSeen) in {'Inaccessible','Change'} and not AnaWindow and FailIsAna` | `Host.RetryVia != 'Same'` | 증명됨 |

### NVME-ANA-042 상태 전이 시간의 보고

**Where** `IDC.CMIC_ANA`가 1인 경우, 컨트롤러는 `IDC.ANATT`를 상태 전이가 시작되어 새 상태를 알릴 때까지 걸리는 최장 시간 이상으로 보고하는 것이 권고된다

- **분류:** 성능 · 권고 · EARS 선택 기능
- **근거:** 호스트의 대기 시간이 다 지나기 전에 알림이나 새 상태를 받을 수 있어야 한다
- **검증:** 시험: 전이를 1000회 일으켜 잰 시작부터 변경 알림까지의 시간이 모두 ANATT초 이하이다
- **출처:** S8.21.4-04, S8.21.4-06, S8.21.4-09

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.CMIC_ANA` | `Impl.AnaSettleMax <= ms(1000 * IDC.ANATT)` | 증명됨 |

### NVME-ANA-043 ANA Persistent Loss 네임스페이스의 분리

**Where** 컨트롤러가 네임스페이스 관리를 지원하는 경우, **If** `Host.AnaSeen`이 ANA Persistent Loss이면, 호스트는 그 ANA 그룹의 모든 네임스페이스를 이 컨트롤러에서 분리하는 것이 권고된다

- **분류:** 기능 · 권고 · EARS 복합
- **근거:** 다시 쓸 수 없는 경로가 남아 있으면 경로 선택과 장애 판정을 어렵게 한다
- **검증:** 시험: 로그가 04h를 보고한 뒤 그 그룹의 모든 네임스페이스에 대해 동작 1h(분리)인 Namespace Attachment 명령이 관찰된다
- **출처:** S8.21.3-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.CMIC_ANA and IDC.OACS_NsMgmt and pre(Host.AnaSeen) == 'PersistentLoss' and Path.LossAttached > 0` | `not Host.LossHandled` | 증명됨 |

### NVME-ANA-044 모든 경로 단절 판정

**When** ANA 그룹에 이르는 모든 경로가 끊겼다고 판정하면, 호스트는 ANA Persistent Loss 상태가 아닌 모든 경로를 확인하고 접근 가능한 경로가 없는 상태로 `IDC.ANATT`초가 지난 뒤에 판정하는 것이 권고된다

- **분류:** 신뢰성 · 권고 · EARS 이벤트
- **근거:** 전이 중인 경로가 하나라도 있으면 곧 접근할 수 있게 될 수 있다
- **검증:** 시험: 컨트롤러 넷 중 하나가 04h이면 나머지 셋의 상태를 모두 읽고 ANATT초가 지나기 전에는 단절로 판정하지 않는다
- **출처:** S8.21.6-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.CMIC_ANA and Host.DeclaresAllDown` | `Host.PathsChecked >= Path.NotLost and T.NoPath >= ms(1000 * IDC.ANATT)` | 증명됨 |

### NVME-ANA-045 접근할 수 없는 ANA 상태의 사용량 보고

**Where** `IDC.CMIC_ANA`가 1인 경우, **While** `ANA.State`가 ANA Inaccessible이거나 ANA Persistent Loss인 동안, 컨트롤러는 `Idfy.NUSE`를 0h로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 복합
- **근거:** 접근할 수 없는 네임스페이스의 정확한 사용량을 얻지 못할 수 있어 남은 값을 보고하면 호스트가 틀린 용량을 믿는다
- **검증:** 시험: 블록이 할당된 네임스페이스를 03h와 04h 상태의 컨트롤러에서 Identify(CNS 00h)로 읽으면 바이트 23:16이 0h이고 01h 상태의 컨트롤러에서 읽으면 0h가 아니다
- **출처:** X8.20.3.3-A, X8.20.3.4-A, X8.20.4-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AnaInacc or AnaLost` | `Idfy.NUSE == 0` | 증명됨 |

### NVME-ANA-046 새 ANA 상태에 따른 명령 재개

**While** ANA 상태 때문에 보내기를 멈춘 명령이 남아 있는 동안, **When** 새 상태를 확인하는 데 필요한 ANA 로그를 모두 읽어 접근할 수 있는 컨트롤러가 있음을 알게 되면, 호스트는 ANA Optimized나 ANA Non-Optimized 상태를 보고하는 컨트롤러를 골라 명령 보내기를 다시 시작하는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 복합
- **근거:** 전이가 끝났는데도 멈추어 있으면 접근할 수 있는 네임스페이스의 I/O가 지연된다
- **검증:** 시험: 03h에서 멈춘 쓰기 부하가 알림을 받고 읽은 로그에서 01h를 확인한 뒤 그 컨트롤러로 재개되고 로그를 읽기 전에는 재개되지 않는다
- **출처:** S8.21.4-03, S8.21.4-07, S8.21.4-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.CMIC_ANA and Path.HeldCmds and AnaAllRead and (Host.AnaSeen in {'Optimized','NonOptimized'} or OtherUsable)` | `Host.AnaResumes and Host.PicksPath and Host.PathState in {'Optimized','NonOptimized'}` | 증명됨 |

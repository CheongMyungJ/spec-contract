<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# NVME-VRT 가상화 기능

주 컨트롤러와 부 컨트롤러의 구성, 가변 자원의 할당, 부 컨트롤러의 Online과 Offline 전이, SR-IOV 구성을 정합니다 (8.5절).

상태: active · 요구사항 40개 · 계약이 있는 요구사항 38개

## 요구사항

### NVME-VRT-001 부 컨트롤러 자원의 종류 통일

NVM 서브시스템은 부 컨트롤러 하나가 같은 종류의 자원에서 고정 자원과 가변 자원을 함께 갖지 않게 해야 한다

- **분류:** 제약 · 필수 · EARS 상시
- **근거:** 섞이면 0부터 빈틈없이 이어지는 자원 번호를 유지한 채 가변 자원을 할당하고 회수할 수 없다
- **검증:** 시험: 자원을 할당하기 전후 모두 부 컨트롤러마다 고정 큐 자원과 가변 큐 자원 가운데 하나는 0이고 인터럽트 자원도 같다
- **출처:** S8.5-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `SC.VqPrivate == 0 or SC.VqFlex == 0` | 조건부 증명 |
| C2 | 항상 | `SC.ViPrivate == 0 or SC.ViFlex == 0` | 조건부 증명 |

### NVME-VRT-002 할당을 지원하는 자원의 가변 구성

**Where** 주 컨트롤러가 어떤 종류의 자원 할당을 지원한다고 보고하는 경우, NVM 서브시스템은 모든 부 컨트롤러에서 그 종류의 고정 자원 수를 0으로 두어야 한다

- **분류:** 제약 · 필수 · EARS 선택 기능
- **근거:** 고정 자원은 Virtualization Management 명령으로 조절할 수 없다
- **검증:** 검사: CRT 비트 0이 1이면 모든 부 컨트롤러의 고정 큐 자원이 0이고 비트 1이 1이면 고정 인터럽트 자원이 0이다
- **출처:** S8.5-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `PCC.CRT_VQ` | `SC.VqPrivate == 0` | 증명됨 |
| C2 | `PCC.CRT_VI` | `SC.ViPrivate == 0` | 증명됨 |

### NVME-VRT-003 Offline 상태에서만 자원 할당

**If** Online 상태인 부 컨트롤러에 자원을 할당하는 Virtualization Management를 받으면, 컨트롤러는 명령을 `InvalidSecCtrlState` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 사용 중인 컨트롤러의 큐와 인터럽트 수가 바뀌면 그 호스트의 동작이 깨진다
- **검증:** 시험: Online 상태에서 ACT 8h를 보내면 1h/20h로 끝나고 Offline으로 바꾼 뒤에는 성공한다
- **출처:** S8.5-03, S8.5.3-06, X5.22-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `ScAct and cmd.ACT == 'ScAssign' and pre(SC.State) == 'Online'` | `cqe.status`로 `InvalidSecCtrlState` 보고 | 조건부 증명 |

### NVME-VRT-004 자원 할당의 반영

**When** 부 컨트롤러에 자원을 할당하는 Virtualization Management가 성공하면, 컨트롤러는 요청한 종류의 가변 자원 수를 완료 큐 항목이 알린 `cqe.NRM`과 같게 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 할당 수는 요청과 다를 수 있으므로 호스트는 완료 큐 항목의 값으로 구성을 판단한다
- **검증:** 시험: 큐 자원 4개를 요청한 명령의 Dword 0 값과 Secondary Controller List의 할당 수가 같다
- **출처:** X5.22-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `ScAct and cmd.ACT == 'ScAssign' and cmd.RT == 'VQ' and Done` | `SC.VqFlex == cqe.NRM` | 조건부 증명 |
| C2 | `ScAct and cmd.ACT == 'ScAssign' and cmd.RT == 'VI' and Done` | `SC.ViFlex == cqe.NRM` | 조건부 증명 |

### NVME-VRT-005 지원하지 않는 자원 종류의 할당 거부

**If** 할당을 지원하지 않는 종류의 자원을 요청하는 Virtualization Management를 받으면, 컨트롤러는 명령을 `InvalidResourceId` 상태로 중단해야 한다

- **분류:** 인터페이스 · 필수 · EARS 이상 상황
- **근거:** 지원하지 않는 종류의 자원은 모두 고정 자원이라 할당을 바꿀 수 없다
- **검증:** 시험: CRT 비트 1이 0인 주 컨트롤러에 RT 001b로 할당을 요청하면 1h/22h로 끝난다
- **출처:** X5.22-B, X5.22-G

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'VirtMgmt' and cmd.ACT in {'ScAssign','PrimaryAlloc'} and (cmd.RT == 'VQ' and not PCC.CRT_VQ or cmd.RT == 'VI' and not PCC.CRT_VI)` | `cqe.status`로 `InvalidResourceId` 보고 | 조건부 증명 |

### NVME-VRT-006 가상화 지원의 최소 컨트롤러 구성

**Where** NVM 서브시스템이 Virtualization Enhancements를 지원하면, NVM 서브시스템은 주 컨트롤러를 하나 이상 두어야 한다

- **분류:** 제약 · 필수 · EARS 선택 기능
- **근거:** 자원 할당 명령을 처리하는 것은 주 컨트롤러이다
- **검증:** 검사: 이 기능을 지원하는 제품에서 CNS 14h에 응답하는 컨트롤러가 하나 이상 있다
- **출처:** S8.5-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.Virt` | `Virt.Primaries >= 1` | 증명됨 |

### NVME-VRT-007 주 컨트롤러에 속한 부 컨트롤러

**Where** 컨트롤러가 주 컨트롤러인 경우, NVM 서브시스템은 그 컨트롤러에 속한 부 컨트롤러를 하나 이상 두어야 한다

- **분류:** 제약 · 필수 · EARS 선택 기능
- **근거:** 부 컨트롤러가 없으면 자원을 나누어 줄 대상이 없다
- **검증:** 시험: 각 주 컨트롤러가 돌려주는 Secondary Controller List의 항목 수가 1 이상이다
- **출처:** S8.5-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IsPrimary` | `Virt.Secondaries >= 1` | 증명됨 |

### NVME-VRT-008 가변 자원의 보유

**Where** 컨트롤러가 주 컨트롤러인 경우, NVM 서브시스템은 주 컨트롤러와 부 컨트롤러에 나누어 줄 가변 자원을 하나 이상 두어야 한다

- **분류:** 제약 · 필수 · EARS 선택 기능
- **근거:** 가변 자원이 없으면 할당 명령으로 바꿀 것이 없다
- **검증:** 시험: Primary Controller Capabilities의 VQFRT와 VIFRT 가운데 하나 이상이 0이 아니다
- **출처:** S8.5-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IsPrimary` | `PCC.VQFRT > 0 or PCC.VIFRT > 0` | 증명됨 |

### NVME-VRT-009 주 컨트롤러의 고정 큐 쌍

**Where** 컨트롤러가 주 컨트롤러인 경우, 컨트롤러는 고정 자원인 큐 쌍을 두 개 이상 두어야 한다

- **분류:** 제약 · 필수 · EARS 선택 기능
- **근거:** 가변 자원을 모두 나누어 주어도 주 컨트롤러가 Admin 큐 하나와 I/O 큐 하나로 계속 동작할 수 있다
- **검증:** 시험: VQPRT가 2 이상이고 가변 자원을 모두 부 컨트롤러에 할당한 뒤에도 주 컨트롤러에서 I/O 큐 하나를 만들 수 있다
- **출처:** S8.5-04, S8.5.1-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IsPrimary` | `PCC.VQPRT >= 2` | 증명됨 |

### NVME-VRT-010 주 컨트롤러의 지원 표시

**Where** 컨트롤러가 주 컨트롤러인 경우, 컨트롤러는 Virtualization Management와 네임스페이스 관리를 지원한다고 `IDC.OACS_Virt`와 `IDC.OACS_NsMgmt`로 표시해야 한다

- **분류:** 인터페이스 · 필수 · EARS 선택 기능
- **근거:** 호스트는 이 표시를 보고 구성 조회와 자원 할당을 시작한다
- **검증:** 시험: 주 컨트롤러의 OACS 비트 3과 비트 7이 모두 1이다
- **출처:** S8.5-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IsPrimary` | `IDC.OACS_Virt and IDC.OACS_NsMgmt` | 증명됨 |

### NVME-VRT-011 주 컨트롤러의 할당 명령 처리

**Where** 컨트롤러가 주 컨트롤러인 경우, **When** Virtualization Management를 받으면, 컨트롤러는 명령을 `InvalidOpcode` 상태로 끝내지 않아야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 이 명령이 자원을 할당하고 부 컨트롤러 상태를 바꾸는 유일한 수단이다
- **검증:** 시험: 주 컨트롤러에 opcode 1Ch를 보내면 0h/01h가 아닌 상태로 끝난다
- **출처:** S8.5-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IsPrimary and cmd.op == 'VirtMgmt'` | `cqe.status != 'InvalidOpcode'` | 조건부 증명 |

### NVME-VRT-012 가변 자원을 관리하는 주 컨트롤러의 유일성

**Where** NVM 서브시스템이 Virtualization Enhancements를 지원하면, NVM 서브시스템은 가변 자원마다 할당하고 회수할 수 있는 주 컨트롤러를 정확히 하나로 두어야 한다

- **분류:** 제약 · 필수 · EARS 선택 기능
- **근거:** 두 주 컨트롤러가 같은 자원을 다루면 할당 기록이 서로 어긋난다
- **검증:** 분석: 자원 관리 설계에서 모든 가변 자원이 주 컨트롤러 하나의 관리 목록에만 있다
- **출처:** S8.5-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.Virt` | `Flex.Managers == 1` | 증명됨 |

### NVME-VRT-013 가변 자원의 단일 할당

**Where** NVM 서브시스템이 Virtualization Enhancements를 지원하면, NVM 서브시스템은 가변 자원 하나를 같은 시점에 두 개 이상의 컨트롤러에 할당하지 않아야 한다

- **분류:** 안전 · 필수 · EARS 선택 기능
- **근거:** 큐 자원을 공유하면 서로 다른 호스트의 명령이 섞인다
- **검증:** 시험: 남은 자원 수보다 많이 요청한 할당이 실패하고 모든 컨트롤러의 할당 수 합이 VQFRT를 넘지 않는다
- **출처:** S8.5-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.Virt` | `Flex.Holders <= 1` | 증명됨 |

### NVME-VRT-014 Physical Function 컨트롤러의 역할

**Where** NVM 서브시스템이 Virtualization Enhancements와 SR-IOV를 함께 지원하고 컨트롤러가 Physical Function에 있는 경우, 컨트롤러는 주 컨트롤러여야 한다

- **분류:** 제약 · 필수 · EARS 선택 기능
- **근거:** Physical Function이 Virtual Function의 자원을 관리하는 SR-IOV 구조와 맞아야 한다
- **검증:** 검사: 모든 Physical Function의 컨트롤러가 Primary Controller Capabilities를 돌려준다
- **출처:** S8.5-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.Virt and Impl.SRIOV and Impl.PciFn == 'PF'` | `IsPrimary` | 증명됨 |

### NVME-VRT-015 Virtual Function 컨트롤러의 역할

**Where** NVM 서브시스템이 Virtualization Enhancements와 SR-IOV를 함께 지원하고 컨트롤러가 Virtual Function에 있는 경우, 컨트롤러는 그 Virtual Function이 딸린 Physical Function의 컨트롤러에 속한 부 컨트롤러여야 한다

- **분류:** 제약 · 필수 · EARS 선택 기능
- **근거:** 자원을 관리하는 컨트롤러와 PCI Express에서 Virtual Function을 켜고 끄는 Function이 같아야 한다
- **검증:** 검사: Secondary Controller List의 PCID가 각 Virtual Function이 딸린 Physical Function의 컨트롤러 번호와 같다
- **출처:** S8.5-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.Virt and Impl.SRIOV and Impl.PciFn == 'VF'` | `Impl.VirtRole == 'Secondary' and Virt.PrimaryId == Virt.PfId` | 증명됨 |

### NVME-VRT-016 인터럽트 자원의 벡터 종류 통일

**Where** 주 컨트롤러가 인터럽트 자원의 할당을 지원하면, NVM 서브시스템은 주 컨트롤러와 모든 부 컨트롤러의 인터럽트 자원을 같은 종류인 MSI-X 벡터로 구성해야 한다

- **분류:** 제약 · 필수 · EARS 선택 기능
- **근거:** 종류가 다르면 한 컨트롤러에서 회수한 자원을 다른 컨트롤러에 할당할 수 없다. 이 판이 지원하는 종류는 MSI-X뿐이다
- **검증:** 검사: CRT 비트 1이 1인 제품에서 모든 컨트롤러의 할당 가능한 벡터가 MSI-X이다
- **출처:** S8.5.2-01, X8.5.2-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `PCC.CRT_VI` | `SC.ViType == PC.ViType and PC.ViType == 'MSIX'` | 증명됨 |

### NVME-VRT-017 MSI-X 표 크기의 갱신 시점

**While** 부 컨트롤러가 Online 상태인 동안, 컨트롤러는 부 컨트롤러의 MSI-X 표 크기 필드를 바꾸지 않아야 한다

- **분류:** 데이터 · 필수 · EARS 상태
- **근거:** 표 크기는 읽기 전용이므로 사용 중에 바뀌면 호스트가 알 수 없다
- **검증:** 시험: Online 상태에서 반복해서 읽은 MXC.TS가 일정하고 새 할당 값은 Offline 상태를 거친 뒤에만 보인다
- **출처:** S8.5.2-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SC.State == 'Online'` | `SC.MsixTS == pre(SC.MsixTS)` | 조건부 증명 |

### NVME-VRT-018 새로 할당한 벡터의 표 항목 초기화

**When** 부 컨트롤러에 인터럽트 자원이 새로 할당되면, 컨트롤러는 새로 할당된 벡터의 MSI-X 표 항목을 모두 기본값으로 되돌려야 한다

- **분류:** 보안 · 필수 · EARS 이벤트
- **근거:** 이전 컨트롤러가 쓴 주소가 남으면 다른 호스트의 메모리로 인터럽트가 전달된다
- **검증:** 시험: 다른 부 컨트롤러가 설정했던 벡터를 회수하여 다시 할당한 뒤 읽은 표 항목이 PCI 규격의 기본값이다
- **출처:** S8.5.2-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(SC.ViFlex) <= SC.VecIdx and SC.VecIdx < SC.ViFlex` | `SC.VecIsDefault` | 조건부 증명 |

### NVME-VRT-019 주 컨트롤러의 고정 인터럽트

**Where** 주 컨트롤러가 인터럽트 자원의 할당을 지원하면, 컨트롤러는 고정 자원인 인터럽트를 하나 이상 두어야 한다

- **분류:** 제약 · 필수 · EARS 선택 기능
- **근거:** 주 컨트롤러가 항상 벡터 0으로 Admin 완료를 통지받을 수 있다
- **검증:** 시험: VIPRT가 1 이상이다
- **출처:** S8.5.2-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `PCC.CRT_VI` | `PCC.VIPRT >= 1` | 증명됨 |

### NVME-VRT-020 Online 상태의 최소 자원 유지

**Where** 주 컨트롤러가 큐 자원 또는 인터럽트 자원의 할당을 지원하면, 컨트롤러는 큐 자원 두 개와 인터럽트 자원 하나 가운데 지원하는 종류의 최소 수를 갖춘 부 컨트롤러만 Online 상태로 두고 나머지는 Offline 상태로 두어야 한다

- **분류:** 제약 · 필수 · EARS 선택 기능
- **근거:** 부 컨트롤러는 두 상태 가운데 하나에만 있고 Online은 호스트가 바로 사용할 수 있다는 약속이다
- **검증:** 시험: 임의의 순서로 할당과 상태 전환을 해도 큐 자원이 1개 이하이거나 인터럽트 자원이 0개인 부 컨트롤러가 Online으로 보고되지 않는다
- **출처:** S8.5.3-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `PCC.CRT_VQ` | `SC.State == 'Offline' or SC.VqFlex >= 2` | 조건부 증명 |
| C2 | `PCC.CRT_VI` | `SC.State == 'Offline' or SC.ViFlex >= 1` | 조건부 증명 |

### NVME-VRT-021 최소 자원 없는 Online 요청의 거부

**If** 최소 자원이 할당되지 않은 부 컨트롤러를 Online으로 바꾸는 요청을 받으면, 컨트롤러는 명령을 `InvalidSecCtrlState` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** Admin 큐나 벡터 0이 없는 컨트롤러는 초기화할 수 없다
- **검증:** 시험: 큐 자원이 0개와 1개일 때 ACT 9h가 1h/20h로 끝나고 2개이면 성공한다
- **출처:** S8.5.3-07, X5.22-C

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `ScAct and cmd.ACT == 'ScOnline' and not ScHasMinimum` | `cqe.status`로 `InvalidSecCtrlState` 보고 | 조건부 증명 |

### NVME-VRT-022 Online 요청의 반영

**When** 부 컨트롤러를 Online으로 바꾸는 요청이 성공하면, 컨트롤러는 그 부 컨트롤러를 Online 상태로 바꾸어야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 성공 완료 뒤에 다른 호스트가 부 컨트롤러를 활성화한다
- **검증:** 시험: ACT 9h가 성공한 뒤 Secondary Controller List의 SCS 비트 0이 1이다
- **출처:** S8.5.3-01, X5.22-C

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `ScAct and cmd.ACT == 'ScOnline' and Done` | `SC.State == 'Online'` | 조건부 증명 |

### NVME-VRT-023 Offline 요청의 반영

**When** 부 컨트롤러를 Offline으로 바꾸는 요청이 성공하면, 컨트롤러는 그 부 컨트롤러를 Offline 상태로 바꾸고 가변 자원을 모두 회수해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 회수한 자원을 다른 컨트롤러에 다시 할당할 수 있다
- **검증:** 시험: ACT 7h가 성공한 뒤 Secondary Controller List의 SCS 비트 0과 두 자원 수가 모두 0이다
- **출처:** S8.5.3-01, X5.22-D

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `ScAct and cmd.ACT == 'ScOffline' and Done` | `SC.State == 'Offline' and SC.VqFlex == 0 and SC.ViFlex == 0` | 조건부 증명 |

### NVME-VRT-024 암묵적 Offline 전이에서 자원 회수

**When** 부 컨트롤러가 Online에서 Offline으로 바뀌면, 컨트롤러는 원인과 관계없이 그 부 컨트롤러의 가변 자원을 모두 회수해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 자원이 남아 있으면 다음 구성에서 총수를 잘못 계산한다
- **검증:** 시험: 주 컨트롤러를 리셋하여 Offline이 된 부 컨트롤러의 두 자원 수가 0으로 보고된다
- **출처:** X8.5.3-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(SC.State) == 'Online' and SC.State == 'Offline'` | `SC.VqFlex == 0 and SC.ViFlex == 0` | 조건부 증명 |

### NVME-VRT-025 Offline 상태의 치명적 오류 표시

**While** 부 컨트롤러가 Offline 상태인 동안, 컨트롤러는 부 컨트롤러의 CSTS.CFS를 1로 두어야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 부 컨트롤러의 호스트가 사용할 수 없는 상태임을 레지스터만으로 알 수 있다
- **검증:** 시험: Offline으로 바꾼 부 컨트롤러의 CSTS를 읽으면 비트 1이 1이다
- **출처:** S8.5.3-02, S8.5.3-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SC.State == 'Offline'` | `SC.CFS` | 조건부 증명 |

### NVME-VRT-026 부 컨트롤러를 Online으로 바꾸는 절차

**If** 부 컨트롤러가 Offline 상태가 아니거나 최소 자원이 없거나 자원을 할당한 뒤에 리셋되지 않은 경우, 호스트는 그 부 컨트롤러를 Online으로 바꾸는 요청을 보내지 않는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 이상 상황
- **근거:** Offline 전환, 자원 할당, 리셋, Online 전환의 순서를 지켜야 할당 결과가 부 컨트롤러의 능력 표시에 반영된다
- **검증:** 시험: 부 컨트롤러마다 ACT 7h와 8h의 완료와 리셋이 차례로 관찰된 뒤에만 ACT 9h가 관찰된다
- **출처:** S8.5.3-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(SC.State) == 'Online' or not ScHasMinimum or not SC.ResetSinceAssign` | `not (ScAct and cmd.ACT == 'ScOnline')` | 증명됨 |

### NVME-VRT-027 Virtual Function인 부 컨트롤러의 리셋 방법

**Where** 부 컨트롤러가 Virtual Function인 경우, **When** 자원을 할당한 뒤 그 부 컨트롤러를 리셋하면, 호스트는 Function Level Reset을 사용하는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 복합
- **근거:** Function Level Reset은 새 MSI-X 표 크기를 PCI 구성 공간까지 반영하면서 다른 Function에는 영향을 주지 않는다
- **검증:** 시험: Virtual Function인 부 컨트롤러의 구성 과정에서 관찰되는 리셋이 그 Function의 Function Level Reset뿐이다
- **출처:** S8.5.3-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SC.VfNo != 0 and Host.ScReset != 'None'` | `Host.ScReset == 'FLR'` | 증명됨 |

### NVME-VRT-028 주 컨트롤러 정지에 따른 Offline 전이

**When** 주 컨트롤러가 비활성화되거나 Controller Level Reset을 겪으면, 컨트롤러는 그 주 컨트롤러에 속한 모든 부 컨트롤러를 Offline 상태로 바꾸어야 한다

- **분류:** 안전 · 필수 · EARS 이벤트
- **근거:** 자원을 관리하는 컨트롤러가 멈추면 부 컨트롤러의 할당을 보장할 수 없다
- **검증:** 시험: 주 컨트롤러의 CC.EN을 0으로 쓰면 부 컨트롤러의 CSTS.CFS가 1이 되고 다시 활성화한 뒤 SCS 비트 0이 0이다
- **출처:** S8.5.3-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IsPrimary and SC.OfThisPrimary and (AnyReset or not CC.EN)` | `SC.State == 'Offline'` | 조건부 증명 |

### NVME-VRT-029 SR-IOV 설정에 따른 Offline 전이

**Where** SR-IOV를 지원하는 구현인 경우, **If** VF Enable이 0이거나 NumVFs가 부 컨트롤러의 Virtual Function 번호보다 작으면, 컨트롤러는 그 부 컨트롤러를 Offline 상태로 두어야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** PCI Express에 나타나지 않는 Function의 컨트롤러는 호스트가 사용할 수 없다
- **검증:** 시험: NumVFs를 4에서 0으로 바꾼 뒤와 VF Enable을 0으로 지운 뒤 해당 부 컨트롤러가 모두 Offline으로 보고된다
- **출처:** S8.5.3-08

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.SRIOV and ScVfOff` | `SC.State == 'Offline'` | 조건부 증명 |

### NVME-VRT-030 Virtual Function 컨트롤러의 규격 준수

**Where** Virtual Function이 NVM Express Class Code를 표시하는 경우, 컨트롤러는 이 규격의 컨트롤러 요구사항을 모두 만족해야 한다

- **분류:** 인터페이스 · 필수 · EARS 선택 기능
- **근거:** 가상화하지 않은 환경의 호스트 소프트웨어가 수정 없이 동작해야 한다
- **검증:** 시험: Physical Function의 컨트롤러에 쓰는 적합성 시험 전체를 Virtual Function의 컨트롤러가 통과한다
- **출처:** S8.5.4-01

**계약 없음 (증명 대상 아님):** 다른 요구사항 전체를 Virtual Function의 컨트롤러에도 적용하라는 뜻이다. 내용은 각 요구사항의 계약이 담고 있다

### NVME-VRT-031 Physical Function 컨트롤러의 독립 동작

**Where** 컨트롤러가 Physical Function에 있고 호스트가 SR-IOV를 지원하지 않거나 사용하지 않는 경우, 컨트롤러는 SR-IOV 설정 없이 독립된 컨트롤러로 동작해야 한다

- **분류:** 인터페이스 · 필수 · EARS 선택 기능
- **근거:** SR-IOV를 모르는 호스트에서도 장치를 사용할 수 있어야 한다
- **검증:** 시험: SR-IOV Capability를 건드리지 않는 호스트에서 초기화와 모든 적합성 시험을 통과한다
- **출처:** S8.5.4-02

**계약 없음 (증명 대상 아님):** SR-IOV를 켜지 않아도 다른 요구사항 전체가 그대로 성립하라는 뜻이다. 내용은 각 요구사항의 계약이 담고 있다

### NVME-VRT-032 VF BAR2의 Index/Data Pair 금지

**Where** 컨트롤러가 Physical Function에 있는 경우, 컨트롤러는 SR-IOV Capability의 VF BAR2로 Index/Data Pair를 제공하지 않아야 한다

- **분류:** 인터페이스 · 필수 · EARS 선택 기능
- **근거:** Index/Data Pair는 I/O 공간을 쓰며 Virtual Function은 I/O 공간을 지원하지 않는다
- **검증:** 검사: VF BAR2의 비트 0이 0(메모리 공간)이고 Index/Data Pair 형식의 레지스터가 없다
- **출처:** S8.5.4-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.PciFn == 'PF'` | `SRIOV.VfBar2 != 'IndexData'` | 증명됨 |

### NVME-VRT-033 VF BAR2와 BAR3의 64비트 공간 허용

**Where** 컨트롤러가 Physical Function에 있는 경우, 컨트롤러는 VF BAR2와 VF BAR3을 64비트 prefetchable 메모리 공간으로 구현할 수 있다

- **분류:** 인터페이스 · 허용 · EARS 선택 기능
- **근거:** SR-IOV는 Virtual Function마다 분리된 주소 범위를 요구한다
- **검증:** 검사: 이 구성을 택한 제품에서 VF BAR2의 비트 3:1이 64비트 prefetchable을 나타낸다
- **출처:** S8.5.4-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.PciFn == 'PF'` | `SRIOV.VfBar23_Pref64` 허용 | 증명됨 |

### NVME-VRT-034 VF BAR2와 BAR3 공간의 용도 제한

**Where** VF BAR2와 VF BAR3을 64비트 prefetchable 메모리 공간으로 구현한 경우, 컨트롤러는 그 공간을 Virtual Function의 MSI-X 표와 PBA에만 사용해야 한다

- **분류:** 인터페이스 · 필수 · EARS 선택 기능
- **근거:** 다른 레지스터가 있으면 하이퍼바이저가 MSI-X 표만 따로 보호할 수 없다
- **검증:** 검사: 이 공간에서 MSI-X 표와 PBA가 아닌 주소에 정의된 레지스터가 없다
- **출처:** S8.5.4-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SRIOV.VfBar23_Pref64` | `SRIOV.VfBar2 == 'MsixOnly'` | 증명됨 |

### NVME-VRT-035 꺼진 Virtual Function의 Online 요청 거부

**Where** SR-IOV를 지원하는 구현인 경우, **If** SR-IOV 설정이 켜지 않은 Virtual Function의 부 컨트롤러를 Online으로 바꾸는 요청을 받으면, 컨트롤러는 명령을 `InvalidSecCtrlState` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 이 설정에서는 부 컨트롤러가 Offline 상태에 머물러야 하므로 Online으로 바꿀 구성이 갖추어지지 않은 것이다
- **검증:** 시험: VF Enable이 0일 때와 NumVFs가 대상 번호보다 작을 때 ACT 9h가 1h/20h로 끝난다
- **출처:** X5.22-C, S8.5.3-08

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.SRIOV and ScAct and cmd.ACT == 'ScOnline' and ScVfOff` | `cqe.status`로 `InvalidSecCtrlState` 보고 | 조건부 증명 |

### NVME-VRT-036 주 컨트롤러가 제공하는 조회와 관리 기능

**Where** 컨트롤러가 주 컨트롤러인 경우, 컨트롤러는 CNS 14h의 Primary Controller Capabilities 구조와 CNS 15h의 Secondary Controller List를 돌려주는 Identify, 그리고 Namespace Management와 Namespace Attachment 명령을 지원해야 한다

- **분류:** 기능 · 필수 · EARS 선택 기능
- **근거:** 하이퍼바이저는 두 구조로 나눌 자원과 부 컨트롤러를 찾고 네임스페이스 관리로 가상 머신마다 저장 공간을 나눈다
- **검증:** 시험: 주 컨트롤러에 보낸 CNS 14h와 15h의 Identify와 네임스페이스를 만들고 부 컨트롤러에 연결하는 명령이 모두 0h/00h로 끝난다
- **출처:** S8.5-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IsPrimary` | `Impl.CnsVirt and Impl.OpNsMgmt and Impl.OpNsAttach` | 증명됨 |

### NVME-VRT-037 Offline 상태에서 활성화 금지

**While** 부 컨트롤러가 Offline 상태인 동안, 컨트롤러는 그 부 컨트롤러의 CSTS.RDY인 `SC.RDY`를 0으로 두어야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 자원을 갖추지 못한 부 컨트롤러를 호스트가 준비된 것으로 보고 명령을 보내면 안 된다
- **검증:** 시험: Offline 상태의 부 컨트롤러에서 CC.EN에 1을 쓰고 CAP.TO가 나타내는 시간의 두 배를 기다려도 CSTS.RDY가 0이다
- **출처:** S8.5.3-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SC.State == 'Offline'` | `not SC.RDY` | 조건부 증명 |

### NVME-VRT-038 VF BAR0과 VF BAR1의 형식

**Where** 컨트롤러가 Physical Function에 있는 경우, 컨트롤러는 SR-IOV Capability의 VF BAR0을 비트 0과 비트 3과 비트 13:4가 모두 읽기 전용 0인 메모리 공간의 하위 주소로, VF BAR1을 32비트를 모두 쓸 수 있는 상위 주소로 구현해야 한다

- **분류:** 인터페이스 · 필수 · EARS 선택 기능
- **근거:** Virtual Function의 레지스터 공간도 같은 형식이어야 하이퍼바이저와 호스트 드라이버가 같은 방법으로 찾는다
- **검증:** 시험: VF BAR0과 VF BAR1에 FFFFFFFFh를 쓰고 읽으면 VF BAR0의 비트 0과 3과 13:4가 0이고 VF BAR1이 FFFFFFFFh이다
- **출처:** X8.5.4-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.PciFn == 'PF'` | `SRIOV.VfBar0_RwMask % 16384 == 0 and SRIOV.VfBar0_RoBits % 2 == 0 and SRIOV.VfBar0_RoBits // 8 == 0 and SRIOV.VfBar1_RwMask == 0xFFFFFFFF` | 증명됨 |

### NVME-VRT-039 조건을 갖춘 부 컨트롤러 관리 요청의 성공

**If** 주 컨트롤러가 자신에게 속한 부 컨트롤러를 Offline으로 바꾸거나, Offline 상태에서 지원하는 종류의 자원을 할당하거나, 최소 자원을 갖추고 SR-IOV 설정으로 꺼지지 않은 상태에서 Online으로 바꾸는 요청을 받고 다른 오류가 없으면, 컨트롤러는 명령을 `Success` 상태로 완료해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 절차를 지킨 요청이 거부되면 하이퍼바이저가 가상 머신에 컨트롤러를 줄 수 없다
- **검증:** 시험: 부 컨트롤러 하나에 ACT 7h와 큐 자원 2개와 인터럽트 자원 1개의 ACT 8h와 Function Level Reset과 ACT 9h를 차례로 수행하면 모든 명령이 0h/00h로 끝난다
- **출처:** X5.22-A, X5.22-C, X5.22-D

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IsPrimary and SC.OfThisPrimary and ScAct and cmd.ACT == 'ScOffline' and cmd.OtherwiseOk` | `cqe.status`로 `Success` 보고 | 조건부 증명 |
| C2 | `IsPrimary and SC.OfThisPrimary and ScAct and cmd.ACT == 'ScAssign' and pre(SC.State) == 'Offline' and (cmd.RT == 'VQ' and PCC.CRT_VQ or cmd.RT == 'VI' and PCC.CRT_VI) and cmd.OtherwiseOk` | `cqe.status`로 `Success` 보고 | 조건부 증명 |
| C3 | `IsPrimary and SC.OfThisPrimary and ScAct and cmd.ACT == 'ScOnline' and ScHasMinimum and not (Impl.SRIOV and ScVfOff) and cmd.OtherwiseOk` | `cqe.status`로 `Success` 보고 | 조건부 증명 |

### NVME-VRT-040 가변 자원 할당의 합

컨트롤러는 주 컨트롤러에 지금 할당했거나 다음 Controller Level Reset 뒤에 쓰도록 보관한 가변 자원의 수가, 그 주 컨트롤러에 속한 부 컨트롤러 전체에 할당한 수의 합을 더해도 `PCC.VQFRT`와 `PCC.VIFRT`를 넘지 않게 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 보관한 수를 빼고 부 컨트롤러에 나누어 주면 리셋 뒤에 같은 자원을 두 컨트롤러가 갖게 된다
- **검증:** 시험: 주 컨트롤러에 가변 큐 자원 전부를 ACT 1h로 할당한 뒤 리셋 전에 보낸 부 컨트롤러의 ACT 8h가 0h/00h로 끝나지 않거나 NRM이 0이다
- **출처:** X5.15.2.10-A, S8.5-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `PCC.VQRFAP + Flex.VqSecs <= PCC.VQFRT and PC.VqNext + Flex.VqSecs <= PCC.VQFRT` | 조건부 증명 |
| C2 | 항상 | `PCC.VIRFAP + Flex.ViSecs <= PCC.VIFRT and PC.ViNext + Flex.ViSecs <= PCC.VIFRT` | 조건부 증명 |

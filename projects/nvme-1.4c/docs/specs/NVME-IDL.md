<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# NVME-IDL 그 밖의 Identify 자료 구조

네임스페이스 목록과 식별 서술자, NVM Set, 컨트롤러 목록, 주 컨트롤러 능력, 네임스페이스 입도, UUID List의 내용과 잘못된 요청의 처리를 정합니다 (5.15.2.3~5.15.2.13).

상태: active · 요구사항 18개 · 계약이 있는 요구사항 18개

## 요구사항

### NVME-IDL-001 네임스페이스 목록의 시작 번호 검사

**If** CNS가 02h이거나 지원하는 10h인 `Identify` 명령의 `cmd.NSID`가 FFFFFFFEh 이상이면, 컨트롤러는 명령을 `InvalidNsOrFormat` 상태로 중단하는 것이 권고된다

- **분류:** 기능 · 권고 · EARS 이상 상황
- **근거:** 목록은 지정한 번호보다 큰 NSID를 담는데 이 값보다 큰 유효한 번호가 없다
- **검증:** 시험: 두 CNS 값에서 NSID를 FFFFFFFEh와 FFFFFFFFh로 보낸 명령이 모두 0h/0Bh로 끝난다
- **출처:** S5.15.2.3-01, S5.15.2.6-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `(cmd.CNS == 'ActiveNsList' or (cmd.CNS == 'AllocNsList' and Impl.CnsNsMgmtLists)) and cmd.NSID >= 0xFFFFFFFE` | `cqe.status`로 `InvalidNsOrFormat` 보고 | 조건부 증명 |

### NVME-IDL-002 식별 서술자 목록 뒤의 나머지 바이트

**When** CNS가 03h인 `Identify` 명령이 성공하면, 컨트롤러는 마지막 서술자 뒤의 모든 바이트를 0h로 지우는 것이 권고된다

- **분류:** 데이터 · 권고 · EARS 이벤트
- **근거:** 길이가 0h인 자리가 목록의 끝을 나타내고 남은 버퍼로 이전 데이터가 새지 않는다
- **검증:** 시험: 버퍼를 FFh로 채운 뒤 명령을 보내면 마지막 서술자 다음부터 4096바이트 끝까지 모두 00h이다
- **출처:** S5.15.2.4-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.CNS == 'NsDescriptors' and Done` | `Nid.TailByte == 0` | 증명됨 |

### NVME-IDL-003 식별 서술자 목록의 끝 해석

**When** 해석하는 서술자 자리의 `Nid.EntryNIDL`이 0h이면, 호스트는 그 자리를 목록의 끝으로 해석해야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** 멈추지 않으면 0으로 채워진 나머지를 서술자로 잘못 읽는다
- **검증:** 시험: 서술자 하나 뒤가 0으로 채워진 응답에서 호스트가 식별자를 하나만 표시한다
- **출처:** S5.15.2.4-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Host.ReadsNid and Nid.EntryNIDL == 0` | `Host.NidEnds` | 증명됨 |

### NVME-IDL-004 모르는 유형의 식별 서술자 무시

**If** 해석하는 서술자의 유형을 호스트가 지원하지 않으면, 호스트는 그 서술자를 네임스페이스의 식별자로 사용하지 않는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 이상 상황
- **근거:** 이후 개정판이 유형을 추가해도 기존 호스트가 계속 동작한다
- **검증:** 시험: 유형 7Fh인 서술자를 앞에 끼운 응답에서도 호스트가 뒤에 있는 NGUID를 바르게 읽는다
- **출처:** S5.15.2.4-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Host.ReadsNid and not Nid.EntryKnown` | `not Host.NidUses` | 증명됨 |

### NVME-IDL-005 같은 유형의 식별 서술자 중복 금지

**When** CNS가 03h인 `Identify` 명령이 성공하면, 컨트롤러는 유형마다 서술자를 하나 이하로 돌려주어야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 같은 유형이 둘이면 호스트가 어느 값이 식별자인지 정할 수 없다
- **검증:** 시험: 모든 활성 네임스페이스의 응답에서 NIDT 값이 서로 다르다
- **출처:** S5.15.2.4-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.CNS == 'NsDescriptors' and Done` | `Nid.EuiCount <= 1 and Nid.NguidCount <= 1 and Nid.UuidCount <= 1` | 증명됨 |

### NVME-IDL-006 최소 하나의 식별 서술자

**When** CNS가 03h인 `Identify` 명령이 성공하면, 컨트롤러는 네임스페이스를 식별하는 서술자를 하나 이상 돌려주어야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 호스트가 NSID와 관계없이 같은 네임스페이스를 알아볼 수 있어야 한다
- **검증:** 시험: 모든 활성 네임스페이스의 응답에서 첫 서술자의 NIDL이 0h가 아니다
- **출처:** S5.15.2.4-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.CNS == 'NsDescriptors' and Done` | `Nid.EuiCount + Nid.NguidCount + Nid.UuidCount >= 1` | 증명됨 |

### NVME-IDL-007 없는 식별자의 서술자 금지

**When** CNS가 03h인 `Identify` 명령이 성공하면, 컨트롤러는 네임스페이스의 `IDNS.EUI64`가 0h이면 유형 1h 서술자를 보고하지 않고 `IDNS.NGUID`가 0h이면 유형 2h 서술자를 보고하지 않아야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 0인 식별자를 여러 네임스페이스가 함께 보고하면 호스트가 하나의 네임스페이스로 합친다
- **검증:** 시험: Identify Namespace의 EUI64나 NGUID가 0인 네임스페이스에서 해당 유형의 서술자가 없다
- **출처:** S5.15.2.4-05, S5.15.2.4-06

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.CNS == 'NsDescriptors' and Done and IDNS.EUI64 == 0` | `Nid.EuiCount == 0` | 증명됨 |
| C2 | `cmd.CNS == 'NsDescriptors' and Done and IDNS.NGUID == 0` | `Nid.NguidCount == 0` | 증명됨 |

### NVME-IDL-008 UUID 서술자가 필수인 경우

**When** CNS가 03h인 `Identify` 명령이 성공하면, **If** 네임스페이스의 `IDNS.EUI64`와 `IDNS.NGUID`가 모두 0h이면, 컨트롤러는 유형 3h인 UUID 서술자를 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 복합
- **근거:** 다른 식별자가 없으면 UUID가 네임스페이스를 구별하는 유일한 값이다
- **검증:** 시험: 두 식별자가 0인 네임스페이스에서 NIDT 3h와 NIDL 10h인 서술자가 하나 있다
- **출처:** S5.15.2.4-07

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.CNS == 'NsDescriptors' and Done and IDNS.EUI64 == 0 and IDNS.NGUID == 0` | `Nid.UuidCount >= 1` | 증명됨 |

### NVME-IDL-009 형식이 섞인 NVM Set의 최적 쓰기 크기

**Where** NVM Set 안의 LBA 형식이 달라 최적 쓰기 크기를 정할 수 없는 경우, 컨트롤러는 `NVMSET.OptWriteSize`를 0h로 보고하는 것이 권고된다

- **분류:** 데이터 · 권고 · EARS 선택 기능
- **근거:** 0h는 지정하지 않는다는 뜻이고 다른 값은 일부 네임스페이스에서 틀린 값이 된다
- **검증:** 시험: 한 NVM Set에 512바이트와 4096바이트 형식의 네임스페이스를 함께 두면 항목의 바이트 15:12가 0h이거나 두 형식에 모두 맞는 값이다
- **출처:** S5.15.2.5-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `NVMSET.MixedFormats` | `NVMSET.OptWriteSize == 0` | 증명됨 |

### NVME-IDL-010 할당 네임스페이스 조회의 잘못된 NSID

**Where** CNS 11h를 지원하는 경우, **If** CNS가 11h인 `Identify` 명령이 잘못된 NSID를 지정하면, 컨트롤러는 명령을 `InvalidNsOrFormat` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 0으로 채운 응답은 할당되지 않은 유효한 번호에만 쓰므로 두 경우를 구별해야 한다
- **검증:** 시험: NSID 0h와 NN+1로 보낸 명령이 0h/0Bh로 끝나고 할당되지 않은 유효한 번호에서는 0으로 채운 자료가 돌아온다
- **출처:** S5.15.2.7-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.CnsNsMgmtLists and cmd.CNS == 'AllocNamespace' and cmd.NsidKind in {'Invalid','Zero'}` | `cqe.status`로 `InvalidNsOrFormat` 보고 | 조건부 증명 |

### NVME-IDL-011 할당 네임스페이스 조회의 전체 지정

**Where** CNS 11h를 지원하는 경우, **If** CNS가 11h인 `Identify` 명령의 NSID가 FFFFFFFFh이면, 컨트롤러는 명령을 `InvalidNsOrFormat` 상태로 중단하는 것이 권고된다

- **분류:** 기능 · 권고 · EARS 복합
- **근거:** 할당된 네임스페이스 하나의 정보를 요청하는 명령이다
- **검증:** 시험: NSID FFFFFFFFh로 보낸 CNS 11h 명령이 0h/0Bh로 끝난다
- **출처:** S5.15.2.7-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.CnsNsMgmtLists and cmd.CNS == 'AllocNamespace' and cmd.NsidKind == 'Broadcast'` | `cqe.status`로 `InvalidNsOrFormat` 보고 | 조건부 증명 |

### NVME-IDL-012 연결된 컨트롤러 목록의 전체 지정

**Where** CNS 12h를 지원하는 경우, **If** CNS가 12h인 `Identify` 명령의 NSID가 FFFFFFFFh이면, 컨트롤러는 명령을 `InvalidField` 상태로 중단하는 것이 권고된다

- **분류:** 기능 · 권고 · EARS 복합
- **근거:** 목록은 네임스페이스 하나에 연결된 컨트롤러를 담는다
- **검증:** 시험: NSID FFFFFFFFh로 보낸 CNS 12h 명령이 0h/02h로 끝난다
- **출처:** S5.15.2.7-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.CnsNsMgmtLists and cmd.CNS == 'NsCtrlList' and cmd.NsidKind == 'Broadcast'` | `cqe.status`로 `InvalidField` 보고 | 조건부 증명 |

### NVME-IDL-013 부 컨트롤러의 자원 유형 지원

**Where** 주 컨트롤러가 `PCC.CRT_VQ`나 `PCC.CRT_VI`로 자원 유형의 지원을 보고하는 경우, NVM 서브시스템은 그 주 컨트롤러에 속한 모든 부 컨트롤러가 같은 자원 유형을 지원하게 해야 한다

- **분류:** 기능 · 필수 · EARS 선택 기능
- **근거:** 호스트는 주 컨트롤러의 능력만 읽고 모든 부 컨트롤러에 자원을 배정한다
- **검증:** 시험: CRT 비트가 1인 자원 유형마다 모든 부 컨트롤러에 자원을 배정하는 Virtualization Management 명령이 성공한다
- **출처:** S5.15.2.10-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `PCC.CRT_VQ` | `SC.SupportsVQ` | 증명됨 |
| C2 | `PCC.CRT_VI` | `SC.SupportsVI` | 증명됨 |

### NVME-IDL-014 형식별 입도 디스크립터의 대응

**Where** 네임스페이스 입도 보고를 지원하고 `NGL.Mapping`이 1인 경우, 컨트롤러는 각 디스크립터를 번호가 같은 LBA 형식에 적용하고 `NGL.NumDesc`를 `IDNS.NLBAF`와 같게 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 형식마다 블록 크기가 달라 입도도 다를 수 있다
- **검증:** 시험: 매핑 비트가 1인 장치에서 디스크립터 수가 NLBAF와 같고 각 형식으로 만든 네임스페이스의 할당 단위가 같은 번호의 디스크립터와 맞는다
- **출처:** S5.15.2.12-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.CTRATT_NsGranularity and NGL.Mapping` | `NGL.NumDesc == IDNS.NLBAF and NGL.DescOfFormat == NGL.Format` | 증명됨 |

### NVME-IDL-015 공통 입도 디스크립터의 적용

**Where** 네임스페이스 입도 보고를 지원하고 `NGL.Mapping`이 0인 경우, 컨트롤러는 디스크립터 0을 모든 LBA 형식에 적용하고 `NGL.NumDesc`를 0h로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 입도가 형식과 관계없는 장치는 디스크립터 하나로 충분하다
- **검증:** 시험: 매핑 비트가 0인 장치에서 바이트 4가 0h이고 모든 형식의 할당 단위가 디스크립터 0과 맞는다
- **출처:** S5.15.2.12-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.CTRATT_NsGranularity and not NGL.Mapping` | `NGL.NumDesc == 0 and NGL.DescOfFormat == 0` | 증명됨 |

### NVME-IDL-016 유효 범위 밖 입도 디스크립터의 값

**Where** 네임스페이스 입도 보고를 지원하는 경우, 컨트롤러는 `NGL.NumDesc`보다 번호가 큰 디스크립터를 모두 0h로 지워야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 0h는 입도를 보고하지 않는다는 뜻이어서 호스트가 남은 값을 잘못 사용하지 않는다
- **검증:** 시험: 디스크립터 수 다음 번호부터 바이트 287까지 모두 0이다
- **출처:** S5.15.2.12-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.CTRATT_NsGranularity` | `NGL.LastNonzero <= NGL.NumDesc` | 증명됨 |

### NVME-IDL-017 UUID List의 유효한 항목

**Where** `IDC.CTRATT_UuidList`가 1인 경우, 컨트롤러는 유효한 UUID를 하나 이상 넣고 0h가 아닌 항목을 1번부터 빈 번호 없이 차례로 두어야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 0h인 항목이 목록의 끝을 나타내므로 앞쪽에 0h가 있으면 뒤의 항목을 찾지 못한다
- **검증:** 시험: CTRATT 비트 9가 1인 장치에서 UUID 1이 0이 아니고 처음 만난 0h 항목 뒤가 모두 0h이며 유효한 UUID가 하나 이상 있다
- **출처:** S5.15.2.13-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.CTRATT_UuidList` | `UUIDL.Valid >= 1 and UUIDL.LastNonzero >= 1` | 증명됨 |
| C2 | `IDC.CTRATT_UuidList` | `UUIDL.Nonzero == UUIDL.LastNonzero` | 증명됨 |

### NVME-IDL-018 UUID List의 마지막 자리

**Where** `IDC.CTRATT_UuidList`가 1인 경우, 컨트롤러는 UUID 127 자리를 0h로 지워 0h가 아닌 항목의 번호를 126 이하로 해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 목록이 가득 차도 끝을 나타내는 0h 항목이 하나 남는다
- **검증:** 시험: 바이트 4095:4064가 모두 0이다
- **출처:** S5.15.2.13-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.CTRATT_UuidList` | `UUIDL.LastNonzero <= 126` | 증명됨 |

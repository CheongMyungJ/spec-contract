<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# NVME-IDN Identify 명령과 Identify Namespace 자료 구조

Identify 명령의 필드 사용 규칙과 지원하지 않는 요청의 처리, Identify Namespace 자료 구조의 필드 값과 필드 사이의 관계를 정합니다 (5.15.1, 5.15.2.1).

상태: active · 요구사항 48개 · 계약이 있는 요구사항 48개

## 요구사항

### NVME-IDN-001 Identify의 PRP List 사용 금지

**While** 데이터 위치를 PRP로 지정한 상태에서, **When** `Identify` 명령을 제출하면, 호스트는 데이터 포인터가 PRP List를 가리키지 않게 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 복합
- **근거:** 4096바이트 버퍼는 페이지 경계를 한 번까지만 넘으므로 PRP 항목 두 개로 모두 나타낼 수 있다
- **검증:** 시험: 버퍼가 페이지 경계를 넘을 때에도 PRP2가 목록이 아닌 두 번째 데이터 페이지를 가리킨다
- **출처:** S5.15.1-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'Identify' and cmd.PSDT == 'PRP'` | `not Prp2IsList` | 조건부 증명 |

### NVME-IDN-002 쓰이지 않는 CNTID의 초기화

**When** CNTID를 사용하지 않는 자료 구조를 `Identify` 명령으로 요청하면, 호스트는 `cmd.CNTID`를 0h로 지워야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** 이 필드가 예약되어 있던 이전 개정판의 컨트롤러와 호환되어야 한다
- **검증:** 시험: CNS가 12h와 13h와 14h와 15h가 아닌 모든 Identify 명령에서 CDW10 비트 31:16이 0이다
- **출처:** S5.15.1-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'Identify' and not CnsUsesCntid` | `cmd.CNTID == 0` | 조건부 증명 |

### NVME-IDN-003 쓰이지 않는 CNTID의 무시

**When** CNTID를 사용하지 않는 자료 구조를 요청하는 `Identify` 명령을 처리하면, 컨트롤러는 `cmd.CNTID`의 값을 응답에 사용하지 않아야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** 호스트가 이 필드를 지우지 않았더라도 응답이 달라지면 안 된다
- **검증:** 시험: CNS 01h 명령을 CNTID 0h와 FFFFh로 한 번씩 보내면 상태와 데이터가 같다
- **출처:** S5.15.1-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'Identify' and not CnsUsesCntid` | `not Idfy.UsesCntid` | 증명됨 |

### NVME-IDN-004 CNTID 필드 지원

**Where** Namespace Management 기능을 지원하는 경우, **When** CNTID를 사용하는 `Identify` 명령이 성공하면, 컨트롤러는 명령이 지정한 `cmd.CNTID`를 응답에 적용해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 호스트가 2047개를 넘는 컨트롤러 목록을 나누어 읽으려면 시작 번호를 지정할 수 있어야 한다
- **검증:** 시험: CNS 13h에 CNTID를 목록의 두 번째 번호로 지정하면 그 번호부터 시작하는 목록이 돌아온다
- **출처:** S5.15.1-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'Identify' and IDC.OACS_NsMgmt and CnsUsesCntid and Done` | `Idfy.UsesCntid and Idfy.CNTID_Applied == cmd.CNTID` | 증명됨 |

### NVME-IDN-005 쓰이지 않는 NVMSETID의 초기화

**When** NVM Set List가 아닌 자료 구조를 `Identify` 명령으로 요청하면, 호스트는 `cmd.NVMSETID`를 0h로 지우는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 이벤트
- **근거:** 이 필드는 CNS가 04h일 때만 의미가 있다
- **검증:** 시험: CNS가 04h가 아닌 모든 Identify 명령에서 CDW11 비트 15:00이 0이다
- **출처:** S5.15.1-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'Identify' and cmd.CNS != 'NvmSetList'` | `cmd.NVMSETID == 0` | 조건부 증명 |

### NVME-IDN-006 지원하지 않는 CNS의 거부

**If** 지원하지 않는 CNS 값을 지정한 `Identify` 명령을 받으면, 컨트롤러는 명령을 `InvalidField` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 호스트가 의미 없는 데이터를 유효한 자료 구조로 해석하지 않게 한다
- **검증:** 시험: 예약 값인 CNS 05h와 지원하지 않는 선택 CNS 값이 모두 0h/02h로 끝난다
- **출처:** S5.15.1-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'Identify' and not CnsSupported` | `cqe.status`로 `InvalidField` 보고 | 조건부 증명 |

### NVME-IDN-007 기능 지원에 따른 필수 CNS

**Where** Namespace Management 또는 Virtualization Management 기능을 지원하는 경우, 컨트롤러는 Namespace Management를 지원하면 CNS 10h와 11h와 12h와 13h를, Virtualization Management를 지원하면 CNS 14h와 15h를 지원해야 한다

- **분류:** 기능 · 필수 · EARS 선택 기능
- **근거:** 네임스페이스와 부 컨트롤러를 관리하는 호스트는 이 목록들로 현재 구성을 알아낸다
- **검증:** 시험: OACS 비트 3이 1인 장치에서 CNS 10h와 11h와 12h와 13h가 성공하고 비트 7이 1인 장치에서 CNS 14h와 15h가 성공한다
- **출처:** X5.15.1-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.OACS_NsMgmt` | `Impl.CnsNsMgmtLists` | 증명됨 |
| C2 | `IDC.OACS_Virt` | `Impl.CnsVirt` | 증명됨 |

### NVME-IDN-008 1.0 컨트롤러에 보내는 CNS 값

**While** 컨트롤러가 규격 1.0을 따르는 동안, **When** `Identify` 명령을 제출하면, 호스트는 1.0에 정의된 CNS 값인 00h와 01h만 사용하는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 복합
- **근거:** 1.0에서는 CNS가 한 비트 필드여서 다른 값의 결과를 알 수 없다
- **검증:** 시험: VS가 00010000h인 장치에는 CNS 00h와 01h만 전송된다
- **출처:** S5.15.1-06

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `VS.Value == 0x10000 and cmd.op == 'Identify'` | `cmd.CNS in {'Namespace','Controller'}` | 조건부 증명 |

### NVME-IDN-009 1.1 컨트롤러에 보내는 CNS 값

**While** 컨트롤러가 규격 1.1을 따르는 동안, **When** `Identify` 명령을 제출하면, 호스트는 1.1에 정의된 CNS 값인 00h와 01h와 02h만 사용하는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 복합
- **근거:** 1.1에서는 CNS가 두 비트 필드여서 그 밖의 값은 결과를 알 수 없다
- **검증:** 시험: VS가 00010100h인 장치에는 CNS 00h와 01h와 02h만 전송된다
- **출처:** S5.15.1-07

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `VS.Value == 0x10100 and cmd.op == 'Identify'` | `cmd.CNS in {'Namespace','Controller','ActiveNsList'}` | 조건부 증명 |

### NVME-IDN-010 공통 능력 요청의 거부

**Where** Namespace Management 기능을 지원하지 않는 경우, **If** CNS가 00h이고 NSID가 FFFFFFFFh인 `Identify` 명령을 받으면, 컨트롤러는 명령을 `InvalidNsOrFormat` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 모든 네임스페이스에 공통인 능력은 네임스페이스를 생성하려는 호스트에게만 의미가 있다
- **검증:** 시험: OACS 비트 3이 0인 장치에서 이 명령이 0h/0Bh로 끝난다
- **출처:** S5.15.2.1-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not IDC.OACS_NsMgmt and cmd.CNS == 'Namespace' and cmd.NsidKind == 'Broadcast'` | `cqe.status`로 `InvalidNsOrFormat` 보고 | 조건부 증명 |

### NVME-IDN-011 권장 I/O 크기와 정렬의 사용

**Where** 대상 네임스페이스의 `IDNS.NSFEAT_OPTPERF`가 1인 경우, 호스트는 NPWG, NPWA, NPDG, NPDA, NOWS가 보고하는 값을 쓰기와 할당 해제의 크기와 정렬로 사용하는 것이 권고된다

- **분류:** 성능 · 권고 · EARS 선택 기능
- **근거:** 이 값에 맞지 않는 I/O는 내부 읽기와 다시 쓰기를 일으켜 성능과 수명을 낮춘다
- **검증:** 시험: NPWG가 7이고 NPWA가 7인 장치에서 드라이버가 알리는 쓰기 단위와 정렬이 모두 논리 블록 8개이다
- **출처:** S5.15.2.1-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDNS.NSFEAT_OPTPERF` | `Host.WriteGran == blocks(IDNS.NPWG + 1) and Host.WriteAlign == blocks(IDNS.NPWA + 1)` | 증명됨 |
| C2 | `IDNS.NSFEAT_OPTPERF` | `Host.DeallocGran == blocks(IDNS.NPDG + 1) and Host.DeallocAlign == blocks(IDNS.NPDA + 1)` | 증명됨 |
| C3 | `IDNS.NSFEAT_OPTPERF` | `Host.OptWriteSize == bytes((IDNS.NOWS + 1) * pow2(IDNS.LBADS))` | 증명됨 |

### NVME-IDN-012 식별자 재사용 금지 표시의 조건

**If** `IDNS.NGUID`와 `IDNS.EUI64`가 모두 0h이면, 컨트롤러는 `IDNS.NSFEAT_UIDREUSE`를 0으로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 이상 상황
- **근거:** 재사용하지 않는다고 약속할 식별자가 없다
- **검증:** 시험: 두 식별자가 모두 0인 네임스페이스에서 NSFEAT 비트 3이 0이다
- **출처:** S5.15.2.1-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDNS.NGUID == 0 and IDNS.EUI64 == 0` | `not IDNS.NSFEAT_UIDREUSE` | 증명됨 |

### NVME-IDN-013 네임스페이스별 원자 쓰기 크기의 사용

**Where** 대상 네임스페이스의 `IDNS.NSFEAT_NSABP`가 1인 경우, 호스트는 원자 쓰기 크기를 AWUN, AWUPF, ACWU 대신 NAWUN, NAWUPF, NACWU에서 얻고 값이 0h인 필드만 대응하는 AWUN, AWUPF, ACWU의 값으로 대신하는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 선택 기능
- **근거:** 네임스페이스 필드가 컨트롤러 전체의 최소 보장보다 큰 크기를 알려 준다
- **검증:** 시험: AWUN이 0이고 NAWUN이 7이면 드라이버가 알리는 원자 쓰기 크기가 논리 블록 8개이고 NAWUN이 0이면 1개이다
- **출처:** S5.15.2.1-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDNS.NSFEAT_NSABP` | `Host.AtomNormal == (IDNS.NAWUN if IDNS.NAWUN != 0 else IDC.AWUN)` | 증명됨 |
| C2 | `IDNS.NSFEAT_NSABP` | `Host.AtomPowerFail == (IDNS.NAWUPF if IDNS.NAWUPF != 0 else IDC.AWUPF)` | 증명됨 |
| C3 | `IDNS.NSFEAT_NSABP` | `Host.AtomCompareWrite == (IDNS.NACWU if IDNS.NACWU != 0 else IDC.ACWU)` | 증명됨 |

### NVME-IDN-014 컨트롤러 공통 원자 쓰기 크기의 사용

**Where** 대상 네임스페이스의 `IDNS.NSFEAT_NSABP`가 0인 경우, 호스트는 원자 쓰기 크기를 `IDC.AWUN`, `IDC.AWUPF`, `IDC.ACWU`에서 얻는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 선택 기능
- **근거:** 이 경우 네임스페이스의 NAWUN과 NAWUPF와 NACWU는 예약된 필드여서 의미가 없다
- **검증:** 시험: NSFEAT 비트 1이 0이고 NAWUN에 0이 아닌 값이 있어도 드라이버가 알리는 원자 쓰기 크기는 AWUN과 같다
- **출처:** S5.15.2.1-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not IDNS.NSFEAT_NSABP` | `Host.AtomNormal == IDC.AWUN and Host.AtomPowerFail == IDC.AWUPF and Host.AtomCompareWrite == IDC.ACWU` | 증명됨 |

### NVME-IDN-015 LBA 형식 표의 연속 배치

컨트롤러는 지원하는 LBA 형식을 표의 0번부터 빈 번호 없이 차례로 넣어 `LBAF.LastIndex`와 `IDNS.NLBAF`가 모두 `LBAF.Count`보다 1 작아야 한다

- **분류:** 데이터 · 필수 · EARS 상시
- **근거:** 호스트는 0번부터 NLBAF번까지만 읽으므로 중간이 비거나 뒤에 놓인 형식은 찾지 못한다
- **검증:** 시험: 형식 5개를 지원하는 장치에서 NLBAF가 4이고 LBAF0부터 LBAF4까지만 정의되어 있다
- **출처:** S5.15.2.1-06, X5.15.2.1-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `LBAF.LastIndex == LBAF.Count - 1 and IDNS.NLBAF == LBAF.Count - 1` | 증명됨 |

### NVME-IDN-017 기존 키 무시 방식의 개정판 표시

**Where** 규격 1.3 이상을 지원하는 경우, 컨트롤러는 `IDNS.RESCAP_IEKEY`를 1로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 기존 키 무시 비트의 의미가 1.3에서 바뀌어 호스트가 어느 정의를 쓰는지 알아야 한다
- **검증:** 시험: VS가 00010300h 이상인 장치의 모든 네임스페이스에서 RESCAP 비트 7이 1이다
- **출처:** S5.15.2.1-08

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `VS.Value >= 0x10300` | `IDNS.RESCAP_IEKEY` | 증명됨 |

### NVME-IDN-018 지원하지 않는 포맷 진행률의 값

**Where** 네임스페이스가 포맷 진행률 표시를 지원하지 않는 경우, 컨트롤러는 `Idfy.FPI_Percent`를 0h로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 호스트가 의미 없는 값을 남은 비율로 표시하지 않게 한다
- **검증:** 시험: FPI 비트 7이 0인 장치에서 포맷 중에 읽은 FPI 전체가 0h이다
- **출처:** S5.15.2.1-09

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not IDNS.FPI_Supported` | `Idfy.FPI_Percent == 0` | 증명됨 |

### NVME-IDN-019 Write Zeroes 할당 해제 지원 비트의 일치

NVM 서브시스템은 모든 네임스페이스의 `IDNS.DLFEAT_WzDealloc`를 서브시스템 하나에 정해진 `Subsys.WzDealloc`와 같은 값으로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 상시
- **근거:** 호스트는 한 네임스페이스에서 읽은 지원 여부를 서브시스템 전체에 적용한다
- **검증:** 시험: 할당된 모든 네임스페이스의 DLFEAT 비트 3을 읽어 비교하면 값이 하나뿐이다
- **출처:** S5.15.2.1-10

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `IDNS.DLFEAT_WzDealloc == Subsys.WzDealloc` | 증명됨 |

### NVME-IDN-021 최적 I/O 경계의 준수

**Where** 대상 네임스페이스의 `IDNS.NOIOB`가 0이 아닌 경우, **When** `Read`나 `Write` 명령을 제출하면, 호스트는 논리 블록 범위가 다음 최적 I/O 경계를 넘지 않게 하는 것이 권고된다

- **분류:** 성능 · 권고 · EARS 복합
- **근거:** 경계를 넘는 명령은 내부 자원을 둘 이상 사용하여 성능이 낮아진다
- **검증:** 시험: NOIOB가 256이면 LBA 250에서 시작하는 16블록 요청이 6블록과 10블록의 두 명령으로 나뉜다
- **출처:** S5.15.2.1-13

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDNS.NOIOB != 0 and cmd.op in {'Read','Write'}` | `cmd.NLB + 1 <= cmd.BlocksToNoiob` | 조건부 증명 |

### NVME-IDN-022 네임스페이스 NVM 용량의 보고

**Where** Namespace Management 기능을 지원하는 경우, **While** 대상 네임스페이스가 `AnaHidden`에 해당하지 않는 동안, 컨트롤러는 `Idfy.NVMCAP`으로 네임스페이스에 할당된 크기인 `NS.AllocBytes`를 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 복합
- **근거:** 호스트는 네임스페이스를 만들거나 지울 때 실제로 드는 용량을 이 필드로 안다
- **검증:** 시험: 네임스페이스를 생성하기 전과 후의 UNVMCAP 차이가 새 네임스페이스의 NVMCAP과 같다
- **출처:** S5.15.2.1-14

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.OACS_NsMgmt and not AnaHidden` | `Idfy.NVMCAP == NS.AllocBytes` | 증명됨 |

### NVME-IDN-023 접근할 수 없는 ANA 상태의 NVM 용량

**Where** ANA 보고를 지원하는 경우, **While** 대상 네임스페이스와의 관계가 ANA Inaccessible 또는 ANA Persistent Loss 상태인 동안, 컨트롤러는 `Idfy.NVMCAP`을 0h로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 복합
- **근거:** 이 상태의 컨트롤러는 네임스페이스의 용량 정보에 접근하지 못할 수 있다
- **검증:** 시험: 두 ANA 상태 각각에서 읽은 NVMCAP이 0h이고 ANA Optimized로 돌아오면 원래 값이다
- **출처:** S5.15.2.1-15, X8.20.3.3-A, X8.20.3.4-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AnaHidden` | `Idfy.NVMCAP == 0` | 증명됨 |

### NVME-IDN-024 권장 쓰기 크기 단위의 상한

**Where** `IDNS.NSFEAT_OPTPERF`가 1이고 `IDC.MDTS`가 0이 아닌 경우, 컨트롤러는 NPWG가 나타내는 논리 블록 수를 최대 데이터 전송 크기에 들어가는 블록 수인 `MdtsBlocks` 이하로 보고하는 것이 권고된다

- **분류:** 성능 · 권고 · EARS 선택 기능
- **근거:** 한 명령으로 보낼 수 없는 크기는 호스트가 쓰기 단위로 사용할 수 없다
- **검증:** 시험: MDTS가 5이고 MPSMIN이 0이고 LBADS가 12이면 NPWG가 31 이하이다
- **출처:** S5.15.2.1-16

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDNS.NSFEAT_OPTPERF and IDC.MDTS != 0` | `blocks(IDNS.NPWG + 1) <= MdtsBlocks` | 증명됨 |

### NVME-IDN-025 권장 쓰기 크기 단위와 정렬의 관계

**Where** `IDNS.NSFEAT_OPTPERF`가 1인 경우, 컨트롤러는 NPWG가 나타내는 블록 수를 NPWA가 나타내는 블록 수의 배수로 보고하는 것이 권고된다

- **분류:** 성능 · 권고 · EARS 선택 기능
- **근거:** 크기 단위를 지킨 쓰기가 이어질 때 다음 쓰기의 시작 위치도 정렬을 지키게 된다
- **검증:** 시험: (NPWG+1)을 (NPWA+1)로 나눈 나머지가 0이다
- **출처:** S5.15.2.1-17

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDNS.NSFEAT_OPTPERF` | `IDNS.NPWG_RemNPWA == 0` | 증명됨 |

### NVME-IDN-026 권장 할당 해제 크기 단위와 정렬의 관계

**Where** `IDNS.NSFEAT_OPTPERF`가 1인 경우, 컨트롤러는 NPDG가 나타내는 블록 수를 NPDA가 나타내는 블록 수의 배수로 보고하는 것이 권고된다

- **분류:** 성능 · 권고 · EARS 선택 기능
- **근거:** 크기 단위를 지킨 할당 해제 범위가 이어질 때 다음 범위의 시작 위치도 정렬을 지키게 된다
- **검증:** 시험: (NPDG+1)을 (NPDA+1)로 나눈 나머지가 0이다
- **출처:** S5.15.2.1-18

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDNS.NSFEAT_OPTPERF` | `IDNS.NPDG_RemNPDA == 0` | 증명됨 |

### NVME-IDN-027 최적 쓰기 크기의 상한

**Where** `IDNS.NSFEAT_OPTPERF`가 1이고 `IDC.MDTS`가 0이 아닌 경우, 컨트롤러는 NOWS가 나타내는 논리 블록 수를 `MdtsBlocks` 이하로 보고하는 것이 권고된다

- **분류:** 성능 · 권고 · EARS 선택 기능
- **근거:** 한 명령으로 보낼 수 없는 크기로는 호스트가 최고 쓰기 성능을 얻을 수 없다
- **검증:** 시험: MDTS가 5이고 MPSMIN이 0이고 LBADS가 12이면 NOWS가 31 이하이다
- **출처:** S5.15.2.1-19

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDNS.NSFEAT_OPTPERF and IDC.MDTS != 0` | `blocks(IDNS.NOWS + 1) <= MdtsBlocks` | 증명됨 |

### NVME-IDN-029 NVM Set과 최적 쓰기 크기의 일치

**Where** 대상 네임스페이스가 NVM Set에 속하고 그 NVM Set의 `NVMSET.OptWriteSize`가 0이 아닌 경우, **If** `IDNS.NSFEAT_OPTPERF`가 1이면, 컨트롤러는 NOWS가 나타내는 크기를 `NVMSET.OptWriteSize`와 같게 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 복합
- **근거:** 같은 매체의 최적 크기가 읽는 자료 구조에 따라 다르면 호스트가 하나를 고를 수 없다
- **검증:** 시험: NVM Set의 최적 쓰기 크기가 131072바이트이고 LBADS가 12이면 NOWS가 31이다
- **출처:** S5.15.2.1-21

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDNS.NVMSETID != 0 and NVMSET.OptWriteSize != 0 and IDNS.NSFEAT_OPTPERF` | `bytes((IDNS.NOWS + 1) * pow2(IDNS.LBADS)) == NVMSET.OptWriteSize` | 증명됨 |

### NVME-IDN-030 NOWS가 없을 때의 최적 쓰기 크기

**Where** 대상 네임스페이스가 `NVMSET.OptWriteSize`를 지정한 NVM Set에 속하는 경우, **If** `IDNS.NSFEAT_OPTPERF`가 0이어서 NOWS가 지원되지 않으면, 호스트는 `Host.OptWriteSize`로 `NVMSET.OptWriteSize`를 사용하는 것이 권고된다

- **분류:** 성능 · 권고 · EARS 복합
- **근거:** 네임스페이스에 값이 없어도 NVM Set의 값이 같은 매체의 최적 크기를 알려 준다
- **검증:** 시험: NSFEAT 비트 4가 0이고 NVM Set의 값이 131072바이트이면 드라이버가 알리는 최적 I/O 크기가 131072바이트이다
- **출처:** S5.15.2.1-22

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDNS.NVMSETID != 0 and NVMSET.OptWriteSize != 0 and not IDNS.NSFEAT_OPTPERF` | `Host.OptWriteSize == NVMSET.OptWriteSize` | 증명됨 |

### NVME-IDN-032 ANA 미지원 때의 그룹 번호

**Where** ANA 보고를 지원하지 않는 경우, 컨트롤러는 `NS.ANAGRPID`를 0h로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 0h는 어떤 그룹에도 속하지 않는다는 뜻이다
- **검증:** 시험: CMIC 비트 3이 0인 장치의 모든 네임스페이스에서 ANAGRPID가 0h이다
- **출처:** S5.15.2.1-24

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not IDC.CMIC_ANA` | `NS.ANAGRPID == 0` | 조건부 증명 |

### NVME-IDN-033 ANA 그룹 변경의 알림

**While** `IDC.OAES_AnaChange`와 `FEAT.AsyncEventCfg_AnaChange`가 모두 1인 동안, **When** `NS.ANAGRPID`가 바뀌면, 컨트롤러는 ANA 변경 알림 이벤트인 `AnaChange`를 발생시켜야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 호스트가 ANA 로그를 다시 읽어 새 그룹의 접근 상태를 확인해야 한다
- **검증:** 시험: 알림을 켠 상태에서 네임스페이스를 다른 ANA 그룹으로 옮기면 이벤트 유형 2h와 정보 03h인 완료 항목이 게시되고 알림을 끈 상태에서는 게시되지 않는다
- **출처:** S5.15.2.1-25

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `changed(NS.ANAGRPID) and IDC.OAES_AnaChange and pre(FEAT.AsyncEventCfg_AnaChange)` | `AE.Raised == 'AnaChange'` | 조건부 증명 |

### NVME-IDN-034 현재 쓰기 보호 여부의 보고

**If** 쓰기 보호 상태나 매체 오류를 비롯한 어떤 원인이든 대상 네임스페이스의 쓰기를 막고 있으면, 컨트롤러는 `Idfy.NSATTR_WP`를 1로 보고하고 막는 원인이 하나도 없으면 0으로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 이상 상황
- **근거:** 호스트가 원인을 구별하지 않고도 읽기 전용으로 다룰지를 정할 수 있다
- **검증:** 시험: 쓰기 보호 상태를 설정하면 NSATTR 비트 0이 1이 되고 해제하면 0이 되며 매체 오류로 읽기 전용이 된 장치에서도 1이다
- **출처:** S5.15.2.1-26

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `NS.WPS != 'None' or Media.RoCause == 'Fault'` | `Idfy.NSATTR_WP` | 조건부 증명 |
| C2 | `NS.WPS == 'None' and Media.RoCause != 'Fault'` | `not Idfy.NSATTR_WP` | 조건부 증명 |

### NVME-IDN-035 쓰기가 막힌 네임스페이스의 쓰기 실패

**While** 쓰기 보호 상태나 매체 오류를 비롯한 다른 원인으로 대상 네임스페이스의 쓰기가 막혀 있는 동안, **When** `WritesNs`에 해당하는 명령을 처리하면, 컨트롤러는 원인이 쓰기 보호 상태이면 `NsWriteProtected`로, 다른 원인이면 Write와 Write Uncorrectable과 Write Zeroes는 `WriteToReadOnly`로 나머지 명령은 성공이 아닌 상태로 실패시켜야 한다

- **분류:** 안전 · 필수 · EARS 복합
- **근거:** 쓰이지 않은 데이터를 호스트가 저장된 것으로 믿으면 데이터를 잃는다
- **검증:** 시험: 쓰기 보호를 설정한 네임스페이스에서 Write, Write Uncorrectable, Write Zeroes, Format NVM과 할당 해제를 요청한 Dataset Management가 0h/20h로 끝난다. 매체 오류로 읽기 전용이 된 네임스페이스에서는 앞의 세 명령이 1h/82h로 끝나고 나머지는 0h/00h로 끝나지 않는다
- **출처:** S5.15.2.1-26

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `WritesNs and pre(NS.WPS) != 'None'` | `cqe.status`로 `NsWriteProtected` 보고 | 조건부 증명 |
| C2 | `WritesNs and Media.RoCause == 'Fault' and cmd.op in {'Write','WriteUncorrectable','WriteZeroes'}` | `cqe.status`로 `WriteToReadOnly` 보고 | 조건부 증명 |
| C3 | `WritesNs and Media.RoCause == 'Fault' and cmd.op not in {'Write','WriteUncorrectable','WriteZeroes'}` | `not Done` | 조건부 증명 |

### NVME-IDN-036 NVM Set 미지원 때의 번호

**Where** NVM Set을 지원하지 않는 경우, 컨트롤러는 `IDNS.NVMSETID`를 0h로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 0h는 유효한 NVM Set 번호가 아니므로 속한 NVM Set이 없음을 나타낸다
- **검증:** 시험: CTRATT 비트 2가 0인 장치의 모든 네임스페이스에서 NVMSETID가 0h이다
- **출처:** S5.15.2.1-27

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not IDC.CTRATT_NvmSets` | `IDNS.NVMSETID == 0` | 증명됨 |

### NVME-IDN-037 Endurance Group 미지원 때의 번호

**Where** Endurance Group을 지원하지 않는 경우, 컨트롤러는 `IDNS.ENDGID`를 0h로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 호스트가 없는 그룹의 수명 로그를 찾지 않게 한다
- **검증:** 시험: CTRATT 비트 4가 0인 장치의 모든 네임스페이스에서 ENDGID가 0h이다
- **출처:** S5.15.2.1-28

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not IDC.CTRATT_EndGroups` | `IDNS.ENDGID == 0` | 증명됨 |

### NVME-IDN-038 전역 고유 식별자의 제공

컨트롤러는 네임스페이스마다 `IDNS.NGUID`, `IDNS.EUI64`, `IDNS.UUID` 가운데 하나 이상을 0이 아닌 전역 고유 값으로 제공해야 한다

- **분류:** 데이터 · 필수 · EARS 상시
- **근거:** NSID는 바뀔 수 있어 호스트가 여러 경로나 재부팅에 걸쳐 같은 네임스페이스를 알아보는 근거가 된다
- **검증:** 시험: 새로 생성한 네임스페이스에서 세 식별자 중 하나 이상이 0이 아니고 다른 네임스페이스의 값과 겹치지 않는다
- **출처:** S5.15.2.1-29, S5.15.2.1-31

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `IDNS.NGUID != 0 or IDNS.EUI64 != 0 or IDNS.UUID != 0` | 증명됨 |

### NVME-IDN-039 제공할 수 없는 NGUID의 값

**Where** 전역 고유한 128비트 식별자를 제공할 수 없는 경우, 컨트롤러는 `IDNS.NGUID`를 0h로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 고유하지 않은 값이 있으면 호스트가 서로 다른 네임스페이스를 같은 것으로 합칠 수 있다
- **검증:** 시험: 식별자를 기록하지 않은 시제품에서 NGUID 16바이트가 모두 0이다
- **출처:** S5.15.2.1-30

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not Impl.NguidUnique` | `IDNS.NGUID == 0` | 증명됨 |

### NVME-IDN-040 제공할 수 없는 EUI64의 값

**Where** 전역 고유한 64비트 식별자를 제공할 수 없는 경우, 컨트롤러는 `IDNS.EUI64`를 0h로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 고유하지 않은 값이 있으면 호스트가 서로 다른 네임스페이스를 같은 것으로 합칠 수 있다
- **검증:** 시험: 식별자를 기록하지 않은 시제품에서 EUI64 8바이트가 모두 0이다
- **출처:** S5.15.2.1-32

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not Impl.Eui64Unique` | `IDNS.EUI64 == 0` | 증명됨 |

### NVME-IDN-041 메타데이터 미지원 때의 크기

**Where** 네임스페이스가 메타데이터 전송 방식을 하나도 지원하지 않는 경우, 컨트롤러는 현재 형식의 `IDNS.MS`와 지원하는 모든 LBA 형식의 MS를 0h로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 0이 아닌 크기를 보면 호스트가 전달할 방법이 없는 메타데이터를 준비한다
- **검증:** 시험: MC 비트 1:0이 00b인 네임스페이스의 모든 유효한 LBA 형식에서 MS가 0이다
- **출처:** S5.15.2.1-33

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not IDNS.MC_Extended and not IDNS.MC_Separate` | `IDNS.MS == 0 and LBAF.AnyMS == 0` | 증명됨 |

### NVME-IDN-042 모든 컨트롤러의 필수 CNS

컨트롤러는 선택 기능의 지원 여부와 관계없이 CNS 00h와 01h와 02h와 03h를 모두 지원해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 호스트는 네 자료 구조로 컨트롤러와 활성 네임스페이스를 찾으므로 하나라도 없으면 초기화를 마칠 수 없다
- **검증:** 시험: 활성 네임스페이스가 있는 모든 장치에서 CNS 00h와 01h와 02h와 03h의 Identify가 0h/00h로 끝난다
- **출처:** X5.15.1-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `Impl.CnsBasic` | 증명됨 |

### NVME-IDN-043 네임스페이스의 크기와 용량

컨트롤러는 `IDNS.NSZE`로 네임스페이스에 실제로 있는 논리 블록의 수를, `IDNS.NCAP`으로 한꺼번에 할당할 수 있는 논리 블록의 최대 수를 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 상시
- **근거:** 호스트는 NSZE로 접근할 수 있는 마지막 블록을 정하고 NCAP으로 채울 수 있는 양을 정한다
- **검증:** 시험: NSZE보다 1 작은 LBA의 읽기는 성공하고 NSZE와 같은 LBA의 읽기는 0h/80h로 끝난다. 서로 다른 블록을 NCAP만큼 쓰는 명령이 모두 성공한다
- **출처:** X5.15.2.1-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `IDNS.NSZE == NS.SizeBlocks and IDNS.NCAP == NS.CapBlocks` | 증명됨 |

### NVME-IDN-044 네임스페이스 사용량의 보고

**While** 대상 네임스페이스가 `AnaHidden`에 해당하지 않는 동안, 컨트롤러는 `Idfy.NUSE`로 할당된 논리 블록의 수나, 씬 프로비저닝을 지원하지 않는 경우에 한해 `IDNS.NCAP`과 같은 값을 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 상태
- **근거:** 호스트는 이 값과 NCAP의 차이로 남은 공간을 계산한다
- **검증:** 시험: 씬 프로비저닝 네임스페이스의 빈 블록 1000개에 쓰면 NUSE가 1000 이상 늘고 지원하지 않는 네임스페이스의 NUSE는 그만큼 늘거나 처음부터 NCAP과 같다
- **출처:** X5.15.2.1-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not AnaHidden` | `Idfy.NUSE == NS.AllocBlocks or (not IDNS.NSFEAT_THINP and Idfy.NUSE == IDNS.NCAP)` | 증명됨 |

### NVME-IDN-045 네임스페이스 기능의 지원 표시

컨트롤러는 NSFEAT의 비트 0부터 4까지를 차례로 씬 프로비저닝, 네임스페이스별 원자 쓰기 크기, 할당 해제된 블록의 오류, 식별자를 다시 쓰지 않는 보장, 권장 I/O 크기와 정렬 필드를 대상 네임스페이스가 실제로 제공하면 1로 제공하지 않으면 0으로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 상시
- **근거:** 호스트는 이 비트가 0이면 대응하는 필드를 읽지 않고 1이면 그 값을 믿고 쓴다
- **검증:** 시험: 비트 1이나 4가 1인 네임스페이스에서 대응하는 크기 필드가 실제 동작과 맞고 비트 2가 1이면 Error Recovery 기능으로 켠 할당 해제 블록 오류가 발생한다
- **출처:** X5.15.2.1-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `IDNS.NSFEAT_THINP == NS.ThinProv and IDNS.NSFEAT_NSABP == NS.HasAtomics and IDNS.NSFEAT_DAE == NS.DeallocError and IDNS.NSFEAT_UIDREUSE == NS.IdsNeverReused and IDNS.NSFEAT_OPTPERF == NS.HasPerfHints` | 증명됨 |

### NVME-IDN-046 현재 LBA 형식의 번호와 필수 형식 0

컨트롤러는 FLBAS의 형식 번호인 `IDNS.FLBAS_Index`를 `IDNS.NLBAF` 이하로, `LBAF0.LBADS`를 0h나 9 이상으로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 상시
- **근거:** 호스트는 FLBAS가 가리키는 형식의 내용으로 블록의 크기를 계산하므로 표 밖의 번호로는 어떤 전송도 할 수 없다
- **검증:** 시험: 지원하는 형식마다 포맷한 뒤 FLBAS 비트 3:0이 고른 번호이고 NLBAF 이하이며 바이트 130이 0이거나 9 이상이다
- **출처:** X5.15.2.1-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `IDNS.FLBAS_Index <= IDNS.NLBAF and (LBAF0.LBADS == 0 or LBAF0.LBADS >= 9)` | 증명됨 |

### NVME-IDN-047 형식 0으로 포맷한 네임스페이스의 LBAF0

**Where** `IDNS.FLBAS_Index`가 0인 경우, 컨트롤러는 LBAF0의 `LBAF0.LBADS`와 `LBAF0.MS`로 네임스페이스에 적용된 데이터 크기와 메타데이터 크기를 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 블록의 크기를 잘못 알면 호스트가 버퍼보다 긴 전송을 요청한다
- **검증:** 시험: 형식 0으로 포맷한 네임스페이스에서 한 블록 읽기가 전송하는 데이터와 메타데이터의 크기가 LBAF0에서 계산한 값과 같다
- **출처:** X5.15.2.1-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDNS.FLBAS_Index == 0` | `LBAF0.LBADS == IDNS.LBADS and LBAF0.MS == IDNS.MS` | 증명됨 |

### NVME-IDN-048 메타데이터와 보호 정보의 능력과 현재 설정

**Where** 네임스페이스에 메타데이터가 있거나 보호 정보가 켜져 있는 경우, 컨트롤러는 메타데이터가 있으면 FLBAS 비트 4가 나타내는 전송 방식을 MC에서, 보호 정보가 켜져 있으면 DPS가 나타내는 유형과 위치를 DPC에서 지원한다고 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 능력과 현재 설정이 어긋나면 호스트가 이미 쓰고 있는 형식을 지원하지 않는 것으로 보고 네임스페이스를 버린다
- **검증:** 시험: 메타데이터 방식과 보호 정보 유형 세 가지와 위치 두 가지의 조합으로 성공한 포맷마다 MC와 DPC에서 대응하는 비트가 1이다
- **출처:** X5.15.2.1-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDNS.MS != 0` | `IDNS.MC_Extended if IDNS.MetaExtended else IDNS.MC_Separate` | 증명됨 |
| C2 | `IDNS.PI != 'None'` | `(IDNS.PI != 'Type1' or IDNS.DPC_Type1) and (IDNS.PI != 'Type2' or IDNS.DPC_Type2) and (IDNS.PI != 'Type3' or IDNS.DPC_Type3)` | 증명됨 |
| C3 | `IDNS.PI != 'None'` | `IDNS.DPC_First8 if IDNS.DPS_First8 else IDNS.DPC_Last8` | 증명됨 |

### NVME-IDN-049 포맷에서 남은 비율의 보고

**Where** 네임스페이스가 포맷 진행률 표시를 지원하는 경우, 컨트롤러는 `Idfy.FPI_Percent`로 그 네임스페이스의 포맷에서 남은 비율을 보고하되 포맷이 진행 중이면 0보다 큰 값을, 진행 중인 포맷이 없으면 0h를 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 호스트는 이 값이 0h인 것을 보고 포맷이 끝나 네임스페이스를 쓸 수 있다고 판단한다
- **검증:** 시험: FPI 비트 7이 1인 장치에서 포맷 중에 읽은 비트 6:0이 0보다 크고 줄어들며 Format NVM이 완료된 뒤에는 0h이다
- **출처:** X5.15.2.1-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDNS.FPI_Supported` | `Idfy.FPI_Percent == Fmt.FPI` | 증명됨 |
| C2 | `IDNS.FPI_Supported and not Fmt.InProgress` | `Idfy.FPI_Percent == 0` | 증명됨 |
| C3 | `IDNS.FPI_Supported and Fmt.InProgress` | `Idfy.FPI_Percent > 0` | 증명됨 |

### NVME-IDN-050 메타데이터와 보호 정보의 지원 표시

컨트롤러는 MC의 비트 0(이어 붙인 메타데이터)과 비트 1(별도 버퍼), DPC의 비트 0부터 2까지(보호 정보 유형 1, 2, 3)와 비트 3(처음 8바이트)과 비트 4(마지막 8바이트)를 대상 네임스페이스가 그 방식을 실제로 지원하면 1로 지원하지 않으면 0으로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 상시
- **근거:** 호스트는 이 비트를 보고 포맷에 쓸 설정을 고른다
- **검증:** 시험: MC와 DPC에서 1인 방식으로는 Format NVM이 성공하고 0인 방식으로는 1h/0Ah로 끝난다
- **출처:** X5.15.2.1-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `IDNS.MC_Extended == NS.TakesMetaExtended and IDNS.MC_Separate == NS.TakesMetaSeparate` | 증명됨 |
| C2 | 항상 | `IDNS.DPC_Type1 == NS.TakesPi1 and IDNS.DPC_Type2 == NS.TakesPi2 and IDNS.DPC_Type3 == NS.TakesPi3 and IDNS.DPC_First8 == NS.TakesPiFirst8 and IDNS.DPC_Last8 == NS.TakesPiLast8` | 증명됨 |

### NVME-IDN-051 현재 포맷의 표시

컨트롤러는 FLBAS의 형식 번호와 DPS의 보호 정보 유형을, 메타데이터가 있으면 FLBAS의 비트 4(이어 붙인 메타데이터)도, 보호 정보가 켜져 있으면 DPS의 비트 3(처음 8바이트)도 대상 네임스페이스를 실제로 포맷한 값과 같게 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 상시
- **근거:** 호스트가 실제와 다른 형식으로 전송 길이를 계산하면 메모리나 데이터가 손상된다
- **검증:** 시험: Format NVM으로 형식 번호와 메타데이터 방식과 보호 정보 설정을 바꿀 때마다 다시 읽은 FLBAS와 DPS가 지정한 값과 같다
- **출처:** X5.15.2.1-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `IDNS.FLBAS_Index == NS.FormatIndex and IDNS.PI == NS.FormatPi` | 증명됨 |
| C2 | 항상 | `implies(IDNS.MS > 0, IDNS.MetaExtended == NS.FormatExtended)` | 증명됨 |
| C3 | 항상 | `implies(IDNS.PI != 'None', IDNS.DPS_First8 == NS.FormatPiFirst8)` | 증명됨 |

### NVME-IDN-052 LBA 형식 0의 상대 성능

**Where** LBA 형식 0을 지금 쓸 수 있는 경우, 컨트롤러는 `LBAF0.RP`를 큐 깊이 32의 4 KiB 읽기로 다른 LBA 형식과 비교한 LBA 형식 0의 실제 성능 등급으로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 호스트는 포맷하기 전에 이 값을 보고 성능이 좋은 형식을 고른다
- **검증:** 시험: 지원하는 형식마다 포맷한 뒤 큐 깊이 32의 4 KiB 읽기 성능을 재면 RP가 작은 형식이 RP가 큰 형식보다 느리지 않다
- **출처:** X5.15.2.1-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `LBAF0.LBADS != 0` | `LBAF0.RP == Impl.Lbaf0Rank` | 증명됨 |

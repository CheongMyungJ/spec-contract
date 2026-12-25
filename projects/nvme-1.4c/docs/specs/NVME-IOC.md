<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# NVME-IOC NVM Command Set의 공통 규칙과 읽기·비교·할당 해제·Flush

NSID의 사용, 원자적 쓰기, 보호 정보의 검사 선택과 Compare·Dataset Management·Flush·Read 명령의 동작을 정합니다 (6장 도입부와 6.1~6.9절).

상태: active · 요구사항 77개 · 계약이 있는 요구사항 77개

## 요구사항

### NVME-IOC-001 I/O 명령을 제출할 수 있는 조건

**If** 컨트롤러가 준비되지 않았거나 사용할 I/O 제출 큐와 완료 큐가 생성되지 않았으면, 호스트는 I/O 명령을 제출하지 않아야 한다

- **분류:** 인터페이스 · 필수 · EARS 이상 상황
- **근거:** 준비되지 않은 컨트롤러는 제출 큐를 읽지 않으며 생성되지 않은 큐의 Doorbell 쓰기는 오류로 처리된다
- **검증:** 시험: CSTS.RDY가 1이 되기 전과 Create I/O Completion Queue와 Create I/O Submission Queue가 모두 성공하기 전에는 버스 추적에 I/O 큐의 Tail Doorbell 쓰기가 없다
- **출처:** S6-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not pre(CSTS.RDY) or pre(IOSQ.Count) == 0 or pre(IOCQ.Count) == 0` | `not IsIO` | 증명됨 |
| C2 | `not pre(CSTS.RDY) or pre(IOSQ.Count) == 0 or pre(IOCQ.Count) == 0` | `(not RegSubmits or Reg.DbQid == 0) and (not Sh.Submits or Sh.Qid == 0)` | 증명됨 |
| C3 | `IsIO and not pre(WQ.SQ)` | `cmd.SQID != WQ.ID` | 조건부 증명 |
| C4 | `not pre(WQ.SQ)` | `(not RegSubmits or Reg.DbQid != WQ.ID) and (not Sh.Submits or Sh.Qid != WQ.ID)` | 증명됨 |

### NVME-IOC-002 오류 복구 시간 제한의 요청

**When** Compare나 Read나 Verify나 Write나 Write Zeroes 명령을 보내면, 호스트는 `cmd.LR`을 1로 지정하여 오류 복구에 시간 한도를 두도록 요청할 수 있다

- **분류:** 인터페이스 · 허용 · EARS 이벤트
- **근거:** 다른 곳에 복사본이 있는 데이터는 오래 복구하기보다 빨리 실패하는 편이 낫다
- **검증:** 시험: LR이 1인 다섯 명령이 LR 비트 때문에 0h/02h로 거부되지 않는다
- **출처:** S6-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `LrCmd` | `cmd.LR` 허용 | 증명됨 |

### NVME-IOC-003 시간 제한이 없는 명령의 오류 복구

**If** `cmd.LR`이 0인 Compare나 Read나 Verify나 Write나 Write Zeroes 명령이 매체 오류를 만나면, 컨트롤러는 복구에 성공하거나 쓸 수 있는 오류 복구 수단을 모두 쓸 때까지 복구를 계속하는 것이 권고된다

- **분류:** 신뢰성 · 권고 · EARS 이상 상황
- **근거:** 호스트가 기다릴 수 있다고 알렸으므로 데이터를 잃지 않는 쪽이 중요하다
- **검증:** 시연: 오류를 주입한 블록을 LR 0으로 읽을 때 구현이 정의한 복구 단계를 모두 거친 뒤에만 2h/81h로 끝나는 것을 오류 복구 기록으로 확인한다
- **출처:** S6-04, S6.6-02, S6.9-02, S6.14-06, S6.15-02, S6.17-11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `LrCmd and not cmd.LR and Err.Hit` | `Err.Effort == 'Full'` | 증명됨 |

### NVME-IOC-004 시간 제한을 요청한 명령의 오류 복구

**If** `cmd.LR`이 1인 Compare나 Read나 Verify나 Write나 Write Zeroes 명령이 매체 오류를 만나면, 컨트롤러는 정해 둔 한도 안에서만 오류 복구를 시도하는 것이 권고된다

- **분류:** 성능 · 권고 · EARS 이상 상황
- **근거:** 복구를 오래 끌면 호스트가 다른 복사본을 쓸 시간을 잃는다. 한도는 Error Recovery 기능의 TLER이 정한다
- **검증:** 시연: 오류를 주입한 블록을 읽을 때 LR 1인 명령이 LR 0인 명령보다 적은 복구 단계를 거치고 끝나는 것을 오류 복구 기록으로 확인한다
- **출처:** S6.6-01, S6.9-01, S6.14-05, S6.15-01, S6.17-10

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `LrCmd and cmd.LR and Err.Hit` | `Err.Effort == 'Limited'` | 증명됨 |

### NVME-IOC-005 표준 명령의 데이터 전송 방향

**When** Figure 350이 정의한 명령을 처리하면, 컨트롤러는 명령의 필드 값과 관계없이 그 명령에 정해진 방향으로 데이터를 전송하거나 데이터를 전송하지 않아야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** 호스트와 전송 계층은 명령 코드만 보고 버퍼의 방향을 준비한다
- **검증:** 시험: 필드 값을 바꾸어 가며 보낸 Read와 Reservation Report에서는 호스트 메모리 쓰기만 관찰되고 Write와 Compare와 Dataset Management와 나머지 예약 명령에서는 호스트 메모리 읽기만 관찰되며 Flush와 Write Uncorrectable과 Write Zeroes와 Verify에서는 데이터 전송이 없다
- **출처:** S6-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op in {'Write','Compare','DSM','ResvRegister','ResvAcquire','ResvRelease'}` | `Xfer.Dir in {'None','ToCtrl'}` | 증명됨 |
| C2 | `cmd.op in {'Read','ResvReport'}` | `Xfer.Dir in {'None','FromCtrl'}` | 증명됨 |
| C3 | `cmd.op in {'Flush','WriteUncorrectable','WriteZeroes','Verify'}` | `Xfer.Dir == 'None'` | 증명됨 |

### NVME-IOC-006 명령 코드가 나타내는 전송 방향

**When** 공급사 고유 명령을 포함한 명령을 처리하면, 컨트롤러는 `cmd.OPC`의 비트 1:0이 00b이면 데이터를 전송하지 않고 01b이면 호스트에서 컨트롤러로 10b이면 컨트롤러에서 호스트로 전송하거나 전송하지 않아야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** 명령의 뜻을 모르는 드라이버도 비트 두 개로 버퍼를 준비할 수 있어야 한다
- **검증:** 시험: 지원하는 모든 표준 명령과 공급사 고유 명령의 실제 전송 방향이 명령 코드의 비트 1:0과 어긋나지 않는다
- **출처:** S6-06

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op != 'None' and cmd.OPC % 4 == 0` | `Xfer.Dir == 'None'` | 증명됨 |
| C2 | `cmd.op != 'None' and cmd.OPC % 4 == 1` | `Xfer.Dir in {'None','ToCtrl'}` | 증명됨 |
| C3 | `cmd.op != 'None' and cmd.OPC % 4 == 2` | `Xfer.Dir in {'None','FromCtrl'}` | 증명됨 |

### NVME-IOC-056 I/O 공급사 고유 명령의 opcode 규칙

컨트롤러는 I/O 공급사 고유 명령(80h~FFh)의 opcode 비트 1~0을 데이터를 전송하지 않으면 00b로, 호스트에서 컨트롤러로 전송하면 01b로, 반대 방향이면 10b로, 양방향이면 11b로 정해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상시
- **근거:** 명령의 뜻을 모르는 전송 계층도 opcode만 보고 전송 방향을 정한다
- **검증:** 검사: 공급사 명령 목록의 모든 I/O opcode에서 비트 1~0이 명세된 전송 방향과 일치한다
- **출처:** S6-06

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `(VIoCmd.OPC % 4 == 0) == (VIoCmd.Dir == 'None')` | 증명됨 |
| C2 | 항상 | `(VIoCmd.OPC % 4 == 1) == (VIoCmd.Dir == 'ToCtrl')` | 증명됨 |
| C3 | 항상 | `(VIoCmd.OPC % 4 == 2) == (VIoCmd.Dir == 'FromCtrl')` | 증명됨 |

### NVME-IOC-007 비활성 NSID의 상태 코드

**If** 연결된 네임스페이스를 대상으로 하는 명령의 NSID가 이 컨트롤러에서 비활성이거나 할당된 네임스페이스를 대상으로 하는 명령의 NSID가 할당되지 않은 번호이면, 컨트롤러는 명령을 `InvalidField` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 할당되지 않은 NSID도 모든 컨트롤러에서 비활성이므로 두 경우를 같은 상태로 알린다
- **검증:** 시험: 분리한 네임스페이스의 NSID와 1~NN 가운데 할당되지 않은 NSID로 보낸 Read와 Write와 Flush와 Get LBA Status와 로그 02h 읽기와 기능 05h의 Set Features가 0h/02h로 끝난다. 할당되지 않은 NSID로 보낸 Format NVM과 네임스페이스 삭제도 0h/02h로 끝난다
- **출처:** S6.1.5-01, S4.2-06

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `NamesAttachedNs and cmd.NsidKind in {'Inactive','Unallocated'}` | `cqe.status`로 `InvalidField` 보고 | 조건부 증명 |
| C2 | `NamesAllocNs and cmd.NsidKind == 'Unallocated'` | `cqe.status`로 `InvalidField` 보고 | 조건부 증명 |

### NVME-IOC-009 서브시스템 전체에서 고유한 NSID

**Where** Namespace Management와 ANA 보고와 NVM Set 가운데 하나 이상을 지원하는 구성이면, NVM 서브시스템은 어느 컨트롤러로 접근하든 같은 NSID는 같은 네임스페이스를 가리키고 다른 NSID는 다른 네임스페이스를 가리키게 해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 여러 컨트롤러에 걸쳐 네임스페이스를 관리하는 기능은 NSID만으로 대상을 지정한다
- **검증:** 시험: 모든 컨트롤러에서 활성 NSID마다 식별 서술자를 읽으면 NSID가 같은 네임스페이스는 식별자가 모두 같고 NSID가 다른 네임스페이스는 식별자가 다르다
- **출처:** S6.1.6-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `NsidSubsysWide` | `NsPair.SameNsid == NsPair.SameNs` | 증명됨 |

### NVME-IOC-010 공유 네임스페이스의 고유한 NSID

**Where** Namespace Management와 ANA 보고와 NVM Set을 모두 지원하지 않고 공유 네임스페이스가 있는 구성이면, NVM 서브시스템은 공유 네임스페이스의 NSID가 모든 컨트롤러에서 그 네임스페이스만 가리키게 해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 호스트가 두 경로로 본 네임스페이스가 같은지 NSID로 판단한다
- **검증:** 시험: 공유 네임스페이스에 연결된 모든 컨트롤러에서 NSID가 같고 그 NSID를 다른 네임스페이스에 쓰는 컨트롤러가 없다
- **출처:** S6.1.6-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not NsidSubsysWide and NsPair.Shared` | `NsPair.SameNsid == NsPair.SameNs` | 증명됨 |

### NVME-IOC-011 전용 네임스페이스끼리 같은 NSID의 허용

**Where** Namespace Management와 ANA 보고와 NVM Set을 모두 지원하지 않는 구성이면, NVM 서브시스템은 서로 다른 컨트롤러의 서로 다른 전용 네임스페이스에 같은 NSID를 쓸 수 있다

- **분류:** 데이터 · 허용 · EARS 선택 기능
- **근거:** 전용 네임스페이스는 한 컨트롤러로만 접근하므로 번호가 겹쳐도 혼동되지 않는다
- **검증:** 검사: 두 컨트롤러의 전용 네임스페이스가 모두 NSID 1을 쓰는 구성을 규격 위반으로 판정하지 않는다
- **출처:** S6.1.6-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not NsidSubsysWide and not NsPair.Shared` | `NsPair.SameNsid and not NsPair.SameNs` 허용 | 증명됨 |

### NVME-IOC-012 모든 I/O 제출 큐에서의 네임스페이스 접근

컨트롤러는 활성 네임스페이스마다 생성되어 있는 모든 I/O 제출 큐에서 온 명령을 받아 처리해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 네임스페이스를 어느 제출 큐로 접근할지는 호스트 소프트웨어가 정한다
- **검증:** 시험: I/O 제출 큐를 세 개 만들고 활성 네임스페이스마다 각 큐로 Read를 보내면 모든 조합이 성공한다
- **출처:** S6.1.6-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `NS.ReachSqs == IOSQ.Count` | 조건부 증명 |

### NVME-IOC-013 씬 프로비저닝 네임스페이스의 사용량 추적

**Where** `IDNS.NSFEAT_THINP`가 1인 경우, **While** ANA 상태가 Inaccessible이나 Persistent Loss가 아닌 동안, 컨트롤러는 `Idfy.NUSE`를 할당된 것으로 표시된 논리 블록의 수와 같게 유지해야 한다

- **분류:** 데이터 · 필수 · EARS 복합
- **근거:** 호스트가 용량이 바닥나기 전에 공간을 확보하려면 실제 사용량을 알아야 한다
- **검증:** 시험: 빈 네임스페이스에 블록 1,000개를 쓰면 NUSE가 1,000 이상으로 늘고 할당 해제한 뒤 보고 값이 할당 표시를 지운 블록 수만큼 준다
- **출처:** S6.1.7-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDNS.NSFEAT_THINP and not (IDC.CMIC_ANA and ANA.State in {'Inaccessible','PersistentLoss'})` | `Idfy.NUSE == NS.AllocBlocks` | 증명됨 |

### NVME-IOC-014 씬 프로비저닝 네임스페이스의 용량

**Where** `IDNS.NSFEAT_THINP`가 1인 경우, 컨트롤러는 `IDNS.NCAP`을 `IDNS.NSZE`보다 작은 값으로 보고할 수 있다

- **분류:** 데이터 · 허용 · EARS 선택 기능
- **근거:** 실제로 할당할 수 있는 양보다 큰 주소 공간을 제공하는 것이 씬 프로비저닝의 목적이다
- **검증:** 검사: THINP가 1이고 NCAP이 NSZE보다 작은 보고를 규격 위반으로 판정하지 않는다
- **출처:** S6.1.7-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDNS.NSFEAT_THINP` | `IDNS.NCAP < IDNS.NSZE` 허용 | 증명됨 |

### NVME-IOC-015 씬 프로비저닝이 없는 네임스페이스의 용량

**Where** `IDNS.NSFEAT_THINP`가 0인 경우, 컨트롤러는 `IDNS.NCAP`을 `IDNS.NSZE`와 같은 값으로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 호스트가 주소 공간 전체를 쓸 수 있다고 믿어도 되어야 한다
- **검증:** 시험: THINP가 0인 모든 네임스페이스에서 NCAP과 NSZE가 같다
- **출처:** S6.1.7-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not IDNS.NSFEAT_THINP` | `IDNS.NCAP == IDNS.NSZE` | 증명됨 |

### NVME-IOC-016 씬 프로비저닝이 없는 네임스페이스의 사용량

**Where** `IDNS.NSFEAT_THINP`가 0인 경우, 컨트롤러는 `Idfy.NUSE`를 항상 `IDNS.NCAP`과 같은 값으로 보고할 수 있다

- **분류:** 데이터 · 허용 · EARS 선택 기능
- **근거:** 모든 블록의 공간을 미리 확보해 둔 네임스페이스는 사용량을 따로 셀 필요가 없다
- **검증:** 검사: THINP가 0이고 쓰기 전에도 NUSE가 NCAP과 같은 보고를 규격 위반으로 판정하지 않는다
- **출처:** S6.1.7-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not IDNS.NSFEAT_THINP` | `Idfy.NUSE == IDNS.NCAP` 허용 | 증명됨 |

### NVME-IOC-017 크기와 용량과 사용량의 관계

컨트롤러는 `IDNS.NCAP`은 `IDNS.NSZE` 이하로 `Idfy.NUSE`는 `IDNS.NCAP` 이하로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 상시
- **근거:** 관계가 어긋난 보고로는 호스트가 남은 공간을 계산할 수 없다
- **검증:** 시험: 블록을 모두 쓴 때와 모두 할당 해제한 때를 포함하여 언제 읽어도 NSZE ≥ NCAP ≥ NUSE가 성립한다
- **출처:** 파생: 6.1.7절은 네임스페이스의 크기가 용량 이상이고 용량이 사용량 이상이라는 관계가 성립한다고 적었다

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `IDNS.NCAP <= IDNS.NSZE and Idfy.NUSE <= IDNS.NCAP` | 증명됨 |

### NVME-IOC-018 쓰인 블록의 할당 표시

**When** 논리 블록 하나를 지정한 Write나 Write Uncorrectable이나 그 블록을 할당 해제하지 않은 Write Zeroes 명령이 성공했거나, 실패했더라도 그 블록에서 읽히는 데이터나 메타데이터를 바꾸었으면, 컨트롤러는 그 논리 블록을 할당된 것으로 표시해야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 표시가 빠지면 NUSE가 실제보다 작아지고 데이터가 있는 블록을 빈 블록으로 다루게 된다
- **검증:** 시험: 할당 해제한 블록 8개에 세 명령을 각각 보내면 NUSE가 8 이상 늘고 DULBE를 켠 Read가 2h/87h로 끝나지 않는다
- **출처:** S6.1.7-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op in {'Write','WriteUncorrectable'} and (Done or Lba.Altered) and IoHasLba` | `Lba.Allocated` | 조건부 증명 |
| C2 | `cmd.op == 'WriteZeroes' and (Done or Lba.Altered) and IoHasLba and not Lba.Deallocs` | `Lba.Allocated` | 조건부 증명 |

### NVME-IOC-075 지정하지 않은 블록의 할당 표시

**When** Write나 Write Zeroes 명령이 성공하면, 컨트롤러는 명령이 지정하지 않은 논리 블록도 할당된 것으로 표시할 수 있다

- **분류:** 데이터 · 허용 · EARS 이벤트
- **근거:** 여러 논리 블록을 묶은 단위로 매체 공간을 할당하는 구현은 이웃 블록도 함께 할당한다
- **검증:** 검사: 할당 단위가 8블록인 장치에 1블록을 쓴 뒤 NUSE가 8 늘어도 규격 위반으로 판정하지 않는다
- **출처:** X6.1.7-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op in {'Write','WriteZeroes'} and Done and not IoHasLba` | `Lba.Allocated` 허용 | 증명됨 |

### NVME-IOC-019 원자적 Compare and Write의 크기와 위치

**If** 여러 호스트가 접근하는 블록에 보낸 Compare and Write 결합 명령이 다른 명령과 섞이지 않는다고 가정하면, 호스트는 크기를 `NsAcwu` 이하로 하고 범위가 정상 동작과 전원 차단의 원자 경계를 모두 넘지 않게 하는 것이 권고된다

- **분류:** 제약 · 권고 · EARS 이상 상황
- **근거:** 조건을 벗어나면 비교와 쓰기 사이에 다른 호스트의 쓰기가 끼어들어 잠금이 깨질 수 있다
- **검증:** 시험: ACWU와 NACWU가 7이고 원자 경계가 16블록이면 호스트가 보내는 결합 명령이 모두 8블록 이하이고 경계를 넘지 않는다
- **출처:** S6.2.1-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CmpWrite and Host.SharesLbas` | `implies(Host.NeedsAtomic, cmd.NLB <= NsAcwu and not CrossesAny)` | 조건부 증명 |

### NVME-IOC-020 원자 크기를 넘는 Compare and Write의 중단

**If** Compare and Write 결합 명령이 `NsAcwu`보다 크거나 정상 동작이나 전원 차단의 원자 경계를 넘으면, 컨트롤러는 명령을 `AtomicWriteExceeded` 상태로 중단할 수 있다

- **분류:** 기능 · 허용 · EARS 이상 상황
- **근거:** 원자성을 보장할 수 없는 명령을 성공으로 끝내면 호스트가 잠금을 얻었다고 믿는다
- **검증:** 시험: ACWU와 NACWU가 7일 때 9블록짜리 결합 명령이 성공하거나 0h/14h로 끝난다
- **출처:** X6.2.1-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CmpWrite and (cmd.NLB > NsAcwu or CrossesAny)` | `cqe.status == 'AtomicWriteExceeded'` 허용 | 증명됨 |

### NVME-IOC-057 비교에 성공한 Compare and Write의 갱신

**When** Compare and Write 결합 명령의 둘째 명령인 Write가 성공하면, 컨트롤러는 지정한 모든 블록을 그 Write가 전송한 데이터로 갱신해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 일부 블록만 갱신되면 비교로 얻은 잠금과 데이터가 어긋난다
- **검증:** 시험: 8블록 결합 명령의 비교 데이터가 매체와 같으면 완료 뒤에 읽은 8블록이 모두 Write가 전송한 데이터이다
- **출처:** X6.2.1-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'Write' and cmd.FUSE == 'Second' and Done` | `Write.NewBlocks == cmd.NLB + 1` | 증명됨 |

### NVME-IOC-058 짝인 Write의 실패와 Compare의 상태

**If** 결합 명령의 Compare가 오류 없이 모든 블록이 같다고 확인했고 짝인 Write가 실패하면, 컨트롤러는 Compare를 짝의 실패와 관계없이 `Success` 상태로 완료해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 호스트는 두 상태를 따로 보고 비교는 맞았으나 쓰기만 다시 해야 함을 안다
- **검증:** 시험: 비교 데이터가 같은 결합 명령에서 Write에만 쓰기 오류를 주입하면 Compare는 0h/00h로 끝나고 Write는 오류로 끝난다
- **출처:** X6.2.1-C

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'Compare' and cmd.FUSE == 'First' and Cw.CompareOk and Cw.WriteFailed` | `cqe.status`로 `Success` 보고 | 조건부 증명 |

### NVME-IOC-021 명령 사이의 순서 보장

**If** 새 명령이 같은 컨트롤러에 앞서 제출한 다른 명령보다 나중에 처리되어야 하고 그 명령이 결합 명령의 짝이 아니며 아직 완료되지 않았으면, 호스트는 앞선 명령의 완료를 확인할 때까지 새 명령을 제출하지 않아야 한다

- **분류:** 제약 · 필수 · EARS 이상 상황
- **근거:** 컨트롤러는 명령을 서로 독립으로 처리하므로 같은 제출 큐에서도 나중 명령이 먼저 끝날 수 있다
- **검증:** 시험: 같은 블록에 Write와 Read를 순서대로 요구한 응용의 추적에서 Read의 Doorbell 쓰기가 Write의 완료 큐 항목을 읽은 뒤에만 나타난다
- **출처:** S6.3-01, S7.1-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Order.DependsOn and not Order.EarlierDone` | `not RegSubmits and not Sh.Submits` | 증명됨 |

### NVME-IOC-022 전원 차단 원자 크기와 정상 원자 크기의 관계

컨트롤러는 전원 차단 원자 쓰기 크기를 컨트롤러 단위와 네임스페이스 단위 모두에서 정상 원자 쓰기 크기 이하로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 상시
- **근거:** 전원이 끊겨도 원자적인 쓰기는 정상 동작에서도 원자적이어야 한다
- **검증:** 시험: AWUPF ≤ AWUN이고 네임스페이스마다 0을 기본값으로 바꾼 NAWUPF ≤ NAWUN이 성립한다
- **출처:** S6.4-01, S5.15.2.2-48

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `IDC.AWUPF <= IDC.AWUN and NsAwupf <= NsAwun` | 증명됨 |

### NVME-IOC-023 네임스페이스별 원자 크기의 하한

**If** `IDNS.NSFEAT_NSABP`가 1인 네임스페이스에서 네임스페이스별 원자 쓰기 크기를 0이 아닌 값으로 보고하면, 컨트롤러는 `IDNS.NAWUN`과 `IDNS.NAWUPF`와 `IDNS.NACWU`를 각각 `IDC.AWUN`과 `IDC.AWUPF`와 `IDC.ACWU` 이상으로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 이상 상황
- **근거:** 컨트롤러 단위의 값은 어떤 네임스페이스에서나 믿을 수 있는 기본값이다
- **검증:** 시험: NSABP가 1인 네임스페이스마다 0이 아닌 NAWUN과 NAWUPF와 NACWU가 AWUN과 AWUPF와 ACWU보다 작지 않다
- **출처:** S6.4-01, S6.4-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDNS.NSFEAT_NSABP and IDNS.NAWUN != 0` | `IDNS.NAWUN >= IDC.AWUN` | 증명됨 |
| C2 | `IDNS.NSFEAT_NSABP and IDNS.NAWUPF != 0` | `IDNS.NAWUPF >= IDC.AWUPF` | 증명됨 |
| C3 | `IDNS.NSFEAT_NSABP and IDNS.NACWU != 0` | `IDNS.NACWU >= IDC.ACWU` | 증명됨 |

### NVME-IOC-024 원자 경계 크기의 하한

**Where** 원자 경계의 크기를 0이 아닌 값으로 보고하는 경우, 컨트롤러는 `IDNS.NABSN`을 `NsAwun` 이상으로 `IDNS.NABSPF`를 `NsAwupf` 이상으로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 경계가 원자 쓰기 크기보다 작으면 그 크기의 쓰기는 언제나 경계를 넘는다
- **검증:** 시험: NABSN이 0이 아닌 네임스페이스에서 NABSN ≥ NAWUN이고 NABSPF가 0이 아닌 네임스페이스에서 NABSPF ≥ NAWUPF이다. NAWUN과 NAWUPF의 0은 컨트롤러 값으로 바꾸어 비교한다
- **출처:** S6.4-01, S6.4.3-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDNS.NABSN != 0` | `IDNS.NABSN >= NsAwun` | 증명됨 |
| C2 | `IDNS.NABSPF != 0` | `IDNS.NABSPF >= NsAwupf` | 증명됨 |

### NVME-IOC-025 원자 경계 시작 위치의 상한

**Where** 원자 경계의 크기를 하나 이상 0h가 아닌 값으로 보고하는 경우, 컨트롤러는 `IDNS.NABO`를 `IDNS.NABSN`과 `IDNS.NABSPF` 가운데 0h가 아닌 값마다 그 값 이하로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 첫 경계가 경계 간격보다 뒤에 있으면 그 앞에 경계가 하나 더 있어야 한다
- **검증:** 시험: 네임스페이스마다 NABO가 0h가 아닌 NABSN과 NABSPF 가운데 작은 값 이하이다. NABSN이 7이고 NABSPF가 0h이면 NABO 3은 허용된다
- **출처:** S6.4-01, S6.4.3-04, S5.15.2.1-11, S5.15.2.1-12, X6.4.3-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDNS.NABSN != 0` | `IDNS.NABO <= IDNS.NABSN` | 증명됨 |
| C2 | `IDNS.NABSPF != 0` | `IDNS.NABO <= IDNS.NABSPF` | 증명됨 |

### NVME-IOC-059 경계 크기가 모두 0h일 때의 시작 위치

**Where** `IDNS.NABSN`과 `IDNS.NABSPF`를 모두 0h로 보고하는 경우, 컨트롤러는 `IDNS.NABO`를 0h로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 경계가 없는 네임스페이스에서 시작 위치가 남아 있으면 호스트가 쓰기를 잘못 나눈다
- **검증:** 시험: NABSN과 NABSPF가 모두 0h인 네임스페이스마다 NABO가 0h이다
- **출처:** X6.4.3-A, S5.15.2.1-11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDNS.NABSN == 0 and IDNS.NABSPF == 0` | `IDNS.NABO == 0` | 증명됨 |

### NVME-IOC-026 원자 경계가 없는 네임스페이스의 표시

**Where** 대상 네임스페이스가 원자 경계를 지원하지 않는 경우, 컨트롤러는 `IDNS.NABSN`과 `IDNS.NABSPF`를 0h로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 0이 아닌 값은 호스트에게 쓰기를 나누라는 신호가 된다
- **검증:** 시험: 원자 경계가 없다고 설계 문서에 적힌 네임스페이스에서 NABSN과 NABSPF가 모두 0h이다
- **출처:** S6.4-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not Impl.AtomBoundary` | `IDNS.NABSN == 0 and IDNS.NABSPF == 0` | 증명됨 |

### NVME-IOC-027 원자성이 필요한 쓰기의 정상 동작 경계 준수

**If** `IDC.AWUN`보다 큰 `Write`가 다른 명령과 섞이지 않는다고 가정하면, 호스트는 쓰기의 범위가 NABSN이 정한 원자 경계를 넘지 않게 해야 한다

- **분류:** 제약 · 필수 · EARS 이상 상황
- **근거:** 원자적 동작은 원자 경계를 넘을 수 없으므로 경계를 넘은 쓰기에는 네임스페이스별 원자성이 적용되지 않는다
- **검증:** 시험: AWUN이 0이고 NAWUN이 7이고 경계가 8블록이면 원자성을 가정한 8블록 쓰기의 시작 블록이 모두 NABO에 8의 배수를 더한 위치이다
- **출처:** S6.4-03, X6.4.3-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDNS.NABSN != 0 and cmd.op == 'Write' and cmd.NLB > IDC.AWUN` | `implies(Host.NeedsAtomic, not CrossesNabsn)` | 조건부 증명 |

### NVME-IOC-028 정상 원자성을 보장하지 않는 쓰기

**If** `IDC.AWUN`보다 큰 `Write`가 `NsAwun`보다 크거나 NABSN이 정한 원자 경계를 넘으면, 컨트롤러는 다른 명령의 데이터와 섞인 결과를 남길 수 있다

- **분류:** 기능 · 허용 · EARS 이상 상황
- **근거:** 매체의 기록 단위에 맞지 않는 쓰기를 묶어 처리하는 비용을 피한다
- **검증:** 검사: NABSN의 경계를 넘는 두 쓰기를 겹쳐 보낸 뒤 두 데이터가 섞인 결과를 규격 위반으로 판정하지 않는다. NABSPF의 경계만 넘는 NAWUN 이하의 두 쓰기가 섞인 결과는 위반으로 판정한다
- **출처:** S6.4-03, X6.4-B, X6.4.3-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'Write' and cmd.NLB > IDC.AWUN and (cmd.NLB > NsAwun or CrossesNabsn)` | `Write.Mixed` 허용 | 증명됨 |

### NVME-IOC-060 원자성이 필요한 쓰기의 전원 차단 경계 준수

**If** `IDC.AWUPF`보다 큰 `Write`가 전원 차단이나 오류로 중단되어도 일부 블록만 기록되는 일이 없다고 가정하면, 호스트는 쓰기의 범위가 NABSPF가 정한 원자 경계를 넘지 않게 해야 한다

- **분류:** 제약 · 필수 · EARS 이상 상황
- **근거:** 경계를 넘은 쓰기가 전원 차단으로 끊기면 이전 데이터와 새 데이터가 섞여 남을 수 있다
- **검증:** 시험: AWUPF가 0이고 NAWUPF가 7이고 NABSPF의 경계가 8블록이면 저널처럼 전원 차단 원자성을 가정한 8블록 쓰기의 시작 블록이 모두 NABO에 8의 배수를 더한 위치이다
- **출처:** S6.4-03, X6.4.3-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDNS.NABSPF != 0 and cmd.op == 'Write' and cmd.NLB > IDC.AWUPF` | `implies(Host.NeedsPfAtomic, not CrossesNabspf)` | 조건부 증명 |

### NVME-IOC-061 전원 차단 원자성을 보장하지 않는 쓰기

**If** `IDC.AWUPF`보다 큰 `Write`가 `NsAwupf`보다 크거나 NABSPF가 정한 원자 경계를 넘으면, 컨트롤러는 전원 차단이나 오류로 중단된 쓰기의 일부 블록만 새 데이터로 남길 수 있다

- **분류:** 신뢰성 · 허용 · EARS 이상 상황
- **근거:** 전원이 끊긴 뒤에 끝까지 기록할 수 있는 양에는 한계가 있다
- **검증:** 검사: NABSPF의 경계를 넘는 쓰기 도중 전원을 끊은 뒤 이전 데이터와 새 데이터가 섞여 있어도 규격 위반으로 판정하지 않는다
- **출처:** S6.4-03, X6.4-B, X6.4.3-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'Write' and cmd.NLB > IDC.AWUPF and (cmd.NLB > NsAwupf or CrossesNabspf)` | `Write.Torn` 허용 | 증명됨 |

### NVME-IOC-062 네임스페이스에 적용되는 Compare and Write의 원자성

**When** 크기가 `NsAcwu` 이하이고 원자 경계를 넘지 않는 Compare and Write 결합 명령을 처리하면, 컨트롤러는 비교와 쓰기 사이에 같은 블록을 바꾸는 다른 명령을 처리하지 않아야 한다

- **분류:** 신뢰성 · 필수 · EARS 이벤트
- **근거:** 여러 호스트가 이 명령으로 잠금을 구현하므로 사이에 끼어든 쓰기는 두 호스트에 같은 잠금을 준다
- **검증:** 시험: 두 호스트가 NACWU 크기의 결합 명령으로 같은 카운터를 각각 100만 번 올리면 마지막 값이 성공한 명령의 수와 같다
- **출처:** X6.4-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CmpWrite and cmd.NLB <= NsAcwu and not CrossesAny` | `not Write.CwSplit` | 증명됨 |

### NVME-IOC-029 중단된 쓰기 뒤에 읽는 데이터

**If** 크기가 `NsAwupf` 이하이고 NABSPF가 정한 원자 경계를 넘지 않는 쓰기가 전원 차단이나 다른 오류로 실패한 뒤 그 쓰기가 마지막 쓰기인 블록들을 읽는 Read가 성공하면, 컨트롤러는 그 블록들에 대해 실패한 쓰기 이전의 데이터 전체나 그 쓰기의 새 데이터 전체를 돌려주어야 한다

- **분류:** 신뢰성 · 필수 · EARS 이상 상황
- **근거:** 이전 데이터와 새 데이터가 섞이면 파일 시스템의 기록이 깨진다
- **검증:** 시험: NAWUPF가 1일 때 2블록 쓰기 도중 전원을 끊는 시험을 되풀이하면 다시 읽은 2블록이 언제나 모두 이전 데이터이거나 모두 새 데이터이다
- **출처:** S6.4.1-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'Read' and Done and Read.AfterFailedWrite and Read.FailedNlb <= NsAwupf and not Read.FailedCrosses` | `Read.Origin in {'Previous','Failed'}` | 증명됨 |

### NVME-IOC-030 완료된 쓰기 뒤에 읽는 데이터

**If** 읽기를 제출하기 전에 블록을 바꾸거나 지운 명령 가운데 마지막으로 완료된 것이 성공한 쓰기이고 그 뒤로 실패하면서 블록을 바꾸거나 지운 명령이 없으며 그 쓰기나 읽기와 겹쳐 처리된 그 블록을 바꾸거나 지우는 다른 명령이 없고 휘발성 캐시의 다섯 조건 때문에 매체에 기록하지 못하고 잃은 블록이 아닌데 그 블록의 Read가 성공하면, 컨트롤러는 완료된 마지막 쓰기의 데이터를 돌려주어야 한다

- **분류:** 신뢰성 · 필수 · EARS 이상 상황
- **근거:** 완료를 알린 쓰기가 사라지면 호스트가 데이터의 순서를 믿을 수 없다
- **검증:** 시험: 캐시를 켜고 FUA 0으로 쓴 뒤 읽으면 새 데이터가 나온다. FUA 1이거나 Flush가 성공했거나 급속 종료를 마쳤거나 이미 매체에 기록된 경우에는 전원을 끊었다가 켠 뒤에도 새 데이터가 나온다
- **출처:** S6.4.2.1-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'Read' and Done and Raw.Exists and not StaleAllowed` | `Read.Age == 'Latest'` | 증명됨 |

### NVME-IOC-031 비정상 종료로 잃은 캐시 데이터

**If** 읽기를 제출하기 전에 블록을 바꾸거나 지운 명령 가운데 마지막으로 완료된 것이 성공한 쓰기이고 그 뒤로 실패하면서 블록을 바꾸거나 지운 명령이 없으며 그 쓰기가 휘발성 쓰기 캐시가 켜져 있을 때 FUA 0으로 처리되었고 같은 네임스페이스에 대한 Flush의 성공이나 종료 절차의 완료 없이 컨트롤러가 종료되어 비휘발성 매체에 기록되지 못했으면, 컨트롤러는 그 블록의 Read에 더 오래된 쓰기(완료된 뒤에 시작된 다른 명령이 읽기를 제출하기 전에 그 블록을 바꾸거나 지우고 완료된 쓰기)의 데이터를 돌려줄 수 있다

- **분류:** 신뢰성 · 허용 · EARS 이상 상황
- **근거:** 휘발성 캐시의 내용은 전원이 끊기면 사라진다
- **검증:** 검사: 다섯 조건이 모두 성립하고 매체에 기록되지 못한 블록에서 읽은 이전 데이터를 규격 위반으로 판정하지 않는다
- **출처:** S6.4.2.1-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'Read' and Done and (Raw.Exists or Raw.Overlap) and StaleAllowed` | `Read.Age == 'Older'` 허용 | 증명됨 |

### NVME-IOC-078 겹쳐 처리된 쓰기가 있을 때 읽는 데이터

**If** 읽기를 제출하기 전에 블록을 바꾸거나 지운 명령 가운데 마지막으로 완료된 것이 성공한 쓰기이고 그 뒤로 실패하면서 블록을 바꾸거나 지운 명령이 없으며 그 쓰기나 읽기와 겹쳐 처리된 그 블록을 바꾸거나 지우는 다른 명령이 있고 휘발성 캐시의 다섯 조건 때문에 매체에 기록하지 못하고 잃은 블록이 아닌데 그 블록의 Read가 성공하면, 컨트롤러는 그 쓰기의 데이터나, 겹쳐 처리된 명령 가운데 그 명령이 완료된 뒤에 시작된 다른 명령이 읽기를 제출하기 전에 그 블록을 바꾸거나 지우고 완료된 일이 없는 것의 결과를 돌려주어야 한다

- **분류:** 신뢰성 · 필수 · EARS 이상 상황
- **근거:** 새 쓰기가 시작되었다고 이미 완료를 알린 쓰기가 사라지면 호스트가 데이터의 순서를 믿을 수 없다
- **검증:** 시험: 블록에 1을 쓴 다음 2를 쓰는 명령과 3을 쓰는 명령을 겹쳐 처리시키고, 둘 가운데 하나가 완료된 때부터 읽기를 되풀이하면 2나 3만 나오고 1은 나오지 않는다
- **출처:** S6.4.2.1-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'Read' and Done and Raw.Overlap and not StaleAllowed` | `Read.Age in {'Latest','Concurrent'}` | 증명됨 |

### NVME-IOC-032 원자 경계와 관계없는 기본 원자성

**When** 컨트롤러가 보고한 기본 원자 크기 이하의 쓰기를 처리하면, 컨트롤러는 쓰기가 원자 경계를 넘더라도 `IDC.AWUN`과 `IDC.AWUPF`와 `IDC.ACWU`가 나타내는 원자성을 지켜야 한다

- **분류:** 신뢰성 · 필수 · EARS 이벤트
- **근거:** 원자 경계를 모르는 이전 호스트는 컨트롤러 단위의 값만 보고 쓰기를 보낸다
- **검증:** 시험: AWUN 이하의 두 쓰기를 원자 경계를 걸쳐 겹쳐 보내도 섞인 결과가 없고 AWUPF 이하의 쓰기는 경계를 걸쳐도 전원 차단 뒤에 일부만 남지 않으며 ACWU 이하의 결합 명령에는 다른 쓰기가 끼어들지 않는다
- **출처:** S6.4.3-01, S5.21.1.9-04, S5.21.1.10-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'Write' and cmd.NLB <= IDC.AWUN and not pre(FEAT.WriteAtomicity_DN)` | `not Write.Mixed` | 증명됨 |
| C2 | `cmd.op == 'Write' and cmd.NLB <= IDC.AWUPF` | `not Write.Mixed and not Write.Torn` | 증명됨 |
| C3 | `CmpWrite and cmd.NLB <= IDC.ACWU` | `not Write.CwSplit` | 증명됨 |

### NVME-IOC-033 경계를 넘는 원자성이 없을 때의 기본값

**Where** 컨트롤러가 원자 경계를 넘는 쓰기의 원자성을 보장하지 않는 경우, 컨트롤러는 `IDC.AWUN`과 `IDC.AWUPF`와 `IDC.ACWU`를 0h로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 한 블록짜리 쓰기는 경계를 넘을 수 없으므로 0h(1블록)만이 지킬 수 있는 값이다
- **검증:** 시험: 원자 경계가 있고 경계를 넘는 원자성을 보장하지 않는 장치에서 AWUN과 AWUPF와 ACWU가 모두 0h이다
- **출처:** S6.4.3-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not Impl.AtomAcross` | `IDC.AWUN == 0 and IDC.AWUPF == 0 and IDC.ACWU == 0` | 증명됨 |

### NVME-IOC-034 PRCHK 비트에 따른 보호 정보 검사

**Where** 대상 네임스페이스의 `IDNS.PI`가 None이 아닌 경우, **When** 보호 정보를 매체에서 읽는 Read나 Compare나 Verify 또는 호스트에서 받는 Write가 태그 값이 검사를 끄지 않는 블록을 지정하면, 컨트롤러는 PRCHK 비트 2가 고른 Guard와 비트 1이 고른 Application Tag와 유형 1과 2에서 비트 0이 고른 Reference Tag를 명령을 성공으로 완료하기 전에 모두 검사하고 고르지 않은 필드는 검사하지 않아야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 호스트가 고르지 않은 필드를 검사하면 다른 용도로 쓰는 태그 때문에 명령이 실패한다
- **검증:** 시험: Guard만 틀리게 기록한 블록을 PRCHK 100b로 읽으면 2h/82h로 끝나고 011b로 읽으면 성공한다. Application Tag와 Reference Tag도 같은 방법으로 확인한다
- **출처:** S6.5-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `ChecksPi and IDNS.PI != 'None' and not Pi.Escaped` | `(cmd.PRCHK_Guard or not Pi.ChecksGuard) and (cmd.PRCHK_App or not Pi.ChecksApp)` | 증명됨 |
| C2 | `ChecksPi and IDNS.PI != 'None' and not Pi.Escaped and Done` | `implies(cmd.PRCHK_Guard, Pi.ChecksGuard) and implies(cmd.PRCHK_App, Pi.ChecksApp)` | 증명됨 |
| C3 | `ChecksPi and IDNS.PI in {'Type1','Type2'} and not Pi.Escaped` | `(cmd.PRCHK_Ref or not Pi.ChecksRef) and implies(Done and cmd.PRCHK_Ref, Pi.ChecksRef)` | 증명됨 |
| C4 | `ChecksPi and IDNS.PI != 'None' and not Pi.Escaped and not cmd.PRCHK_Guard and not cmd.PRCHK_App and not cmd.PRCHK_Ref` | `cqe.status not in {'GuardCheck','AppTagCheck','RefTagCheck'}` | 조건부 증명 |

### NVME-IOC-035 보호 정보가 없는 네임스페이스의 PRCHK 무시

**Where** 대상 네임스페이스의 `IDNS.PI`가 None인 경우, **When** PRCHK가 있는 Read나 Write나 Compare나 Verify나 Write Zeroes 명령을 처리하면, 컨트롤러는 PRCHK의 값과 관계없이 보호 정보를 검사하지 않아야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 보호 정보가 없는 메타데이터를 검사하면 정상 데이터가 오류로 보고된다
- **검증:** 시험: 보호 정보 없이 포맷한 네임스페이스에서 PRCHK 111b로 보낸 Read와 Write와 Compare와 Verify가 000b로 보낸 명령과 같은 상태로 끝난다. PRACT가 1인 Write도 같다
- **출처:** S6.5-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `LrCmd and IDNS.PI == 'None'` | `not Pi.ChecksGuard and not Pi.ChecksApp and not Pi.ChecksRef and cqe.status not in {'GuardCheck','AppTagCheck','RefTagCheck'}` | 조건부 증명 |

### NVME-IOC-063 보호 정보가 없는 네임스페이스의 태그 무시

**Where** 대상 네임스페이스의 `IDNS.PI`가 None인 경우, **When** Read나 Write나 Compare나 Verify나 Write Zeroes 명령을 처리하면, 컨트롤러는 명령의 첫 참조 태그와 Application Tag와 Application Tag 마스크 필드를 무시해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 견줄 보호 정보가 없는데 태그에 뜻을 주면 태그를 지우지 않은 호스트의 명령이 실패한다
- **검증:** 시험: 보호 정보 없이 포맷한 네임스페이스에서 CDW14와 CDW15를 0h와 임의의 값으로 바꾸어 보낸 다섯 명령의 완료 상태와 결과가 같다
- **출처:** X6.6-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `LrCmd and IDNS.PI == 'None'` | `not Pi.UsesRefTag and not Pi.UsesAppTag and not Pi.UsesAppMask` | 증명됨 |

### NVME-IOC-064 메타데이터가 보호 정보뿐인 쓰기의 보호 정보 삽입

**Where** 네임스페이스를 블록당 메타데이터 8바이트와 보호 정보를 쓰도록 포맷한 구성이면, **When** `cmd.PRACT`가 1인 `Write`가 성공하면, 컨트롤러는 호스트에서 메타데이터를 받지 않고 컨트롤러가 만든 보호 정보를 모든 블록에 넣어 기록해야 한다

- **분류:** 데이터 · 필수 · EARS 복합
- **근거:** 호스트가 보호 정보를 다루지 않아도 매체의 데이터를 보호할 수 있다
- **검증:** 시험: 메타데이터 버퍼 주소를 접근할 수 없는 곳으로 두고 PRACT 1로 쓴 8블록이 성공하고 PRACT 0으로 읽으면 8바이트의 보호 정보가 나온다
- **출처:** X6.5-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'Write' and Done and IDNS.PI != 'None' and cmd.PRACT and IDNS.MS == 8` | `Meta.HostPerBlock == 0 and Meta.PiStored == 'Generated'` | 증명됨 |

### NVME-IOC-065 메타데이터가 더 있는 쓰기의 보호 정보 교체

**Where** 네임스페이스를 블록당 메타데이터가 8바이트보다 크고 보호 정보를 쓰도록 포맷한 구성이면, **When** `cmd.PRACT`가 1인 `Write`가 성공하면, 컨트롤러는 호스트에서 메타데이터 전체를 받아 보호 정보 자리의 8바이트만 컨트롤러가 만든 값으로 바꾸고 나머지는 그대로 기록해야 한다

- **분류:** 데이터 · 필수 · EARS 복합
- **근거:** 응용이 쓰는 메타데이터를 지키면서 보호 정보만 새로 만든다
- **검증:** 시험: 메타데이터가 16바이트인 네임스페이스에 PRACT 1로 쓰고 PRACT 0으로 읽으면 보호 정보가 아닌 8바이트는 보낸 값이고 보호 정보 8바이트는 다시 계산한 값이다
- **출처:** X6.5-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'Write' and Done and IDNS.PI != 'None' and cmd.PRACT and IDNS.MS > 8` | `Meta.HostPerBlock == IDNS.MS and Meta.PiStored == 'Generated' and Meta.KeptPerBlock == IDNS.MS - 8` | 증명됨 |

### NVME-IOC-066 메타데이터를 그대로 기록하는 쓰기

**If** `cmd.PRACT`가 0이거나 네임스페이스가 보호 정보를 쓰지 않는데 `Write`가 성공하면, 컨트롤러는 호스트에서 받은 메타데이터 전체를 바꾸지 않고 기록해야 한다

- **분류:** 데이터 · 필수 · EARS 이상 상황
- **근거:** 호스트가 만든 보호 정보와 응용의 메타데이터가 경로 전체에서 보존된다
- **검증:** 시험: PRACT 0으로 쓴 메타데이터를 PRACT 0으로 읽으면 모든 바이트가 같다. 보호 정보 없이 포맷한 네임스페이스에서는 PRACT 1로 쓰고 읽어도 같다
- **출처:** X6.5-A, X6.5-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'Write' and Done and (IDNS.PI == 'None' or not cmd.PRACT)` | `Meta.HostPerBlock == IDNS.MS and Meta.KeptPerBlock == IDNS.MS` | 증명됨 |

### NVME-IOC-067 메타데이터가 보호 정보뿐인 읽기의 보호 정보 제거

**Where** 네임스페이스를 블록당 메타데이터 8바이트와 보호 정보를 쓰도록 포맷한 구성이면, **When** `cmd.PRACT`가 1인 `Read`가 성공하면, 컨트롤러는 메타데이터를 호스트로 전송하지 않고 논리 블록 데이터만 돌려주어야 한다

- **분류:** 데이터 · 필수 · EARS 복합
- **근거:** 보호 정보를 다루지 않는 호스트의 버퍼에 예상하지 않은 바이트가 끼어들지 않는다
- **검증:** 시험: 확장 LBA로 포맷한 네임스페이스에서 PRACT 1로 읽은 두 블록의 데이터가 버퍼에 8바이트 틈 없이 이어진다
- **출처:** X6.5-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'Read' and Done and IDNS.PI != 'None' and cmd.PRACT and IDNS.MS == 8` | `Meta.HostPerBlock == 0` | 증명됨 |

### NVME-IOC-068 메타데이터를 그대로 돌려주는 읽기

**If** `cmd.PRACT`가 0이거나 메타데이터가 8바이트보다 크거나 네임스페이스가 보호 정보를 쓰지 않는데 할당 해제된 블록이 없는 범위의 `Read`가 성공하면, 컨트롤러는 보호 정보를 포함하여 매체에 저장된 메타데이터 전체를 바꾸지 않고 호스트에 돌려주어야 한다

- **분류:** 데이터 · 필수 · EARS 이상 상황
- **근거:** 호스트가 저장된 보호 정보를 직접 확인할 수 있다
- **검증:** 시험: 메타데이터가 16바이트인 네임스페이스에 PRACT 0으로 쓴 메타데이터가 PRACT 0과 PRACT 1로 읽은 결과와 모두 같다
- **출처:** X6.5-A, X6.5-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'Read' and Done and not cmd.HitsDealloc and (IDNS.PI == 'None' or not cmd.PRACT or IDNS.MS > 8)` | `Meta.HostPerBlock == IDNS.MS and Meta.KeptPerBlock == IDNS.MS` | 증명됨 |

### NVME-IOC-069 컨트롤러가 만드는 보호 정보의 값

**Where** 네임스페이스를 보호 정보를 쓰도록 포맷한 구성이면, **When** `cmd.PRACT`가 1인 `Write`가 성공하면, 컨트롤러는 모든 블록의 Guard에 계산한 CRC-16을 Application Tag에 `cmd.LBAT`를 넣고 유형 1과 2의 Reference Tag에 `cmd.InitRefTag`와 블록 순번의 합을 2^32로 나눈 나머지를 넣어야 한다

- **분류:** 데이터 · 필수 · EARS 복합
- **근거:** 나중에 PRCHK로 검사하며 읽어도 통과해야 한다
- **검증:** 시험: 유형 1에서 ILBRT가 FFFFFFFEh인 PRACT 1의 4블록 쓰기를 PRACT 0으로 읽으면 Reference Tag가 FFFFFFFEh와 FFFFFFFFh와 0h와 1h이고 Application Tag가 모두 LBAT이며 Guard가 다시 계산한 CRC-16이다
- **출처:** X6.5-A, X8.3.2-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'Write' and Done and IoHasLba and IDNS.PI != 'None' and cmd.PRACT` | `Meta.PutGuard == 'Crc' and Meta.PutApp == cmd.LBAT` | 증명됨 |
| C2 | `cmd.op == 'Write' and Done and IoHasLba and IDNS.PI in {'Type1','Type2'} and cmd.PRACT` | `Meta.PutRef == (cmd.InitRefTag + Lba.Addr - cmd.SLBA) % 0x100000000` | 증명됨 |

### NVME-IOC-036 FUA를 지정한 읽기와 비교

**If** `cmd.FUA`가 1인 Read나 Compare 명령을 처리하면, 컨트롤러는 지정한 블록의 데이터와 메타데이터를 먼저 비휘발성 매체에 기록하고 그 매체에서 읽은 값을 돌려주거나 비교에 써야 한다

- **분류:** 신뢰성 · 필수 · EARS 이상 상황
- **근거:** 호스트는 캐시가 사라져도 남아 있을 데이터를 확인하려고 FUA를 쓴다
- **검증:** 시험: 캐시를 켜고 FUA 0으로 쓴 블록을 FUA 1로 읽은 직후 전원을 끊어도 다시 켠 뒤에 같은 데이터가 읽힌다. Compare도 같은 방법으로 확인한다
- **출처:** S6.6-03, S6.9-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `ReadsForHost and cmd.FUA` | `Fua.Unsaved == 0 and Fua.ReadFrom == 'Media'` | 증명됨 |

### NVME-IOC-055 비교 결과가 다른 Compare의 실패

**If** Compare 명령에서 매체에서 읽은 데이터나 보호 정보를 뺀 메타데이터가 호스트가 준 값과 한 바이트라도 다르면, 컨트롤러는 명령을 `CompareFailure` 상태로 완료해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** Compare and Write로 잠금을 구현하는 호스트는 이 상태로 잠금을 얻지 못했음을 안다
- **검증:** 시험: 8블록 가운데 마지막 바이트 하나만 다른 버퍼로 비교하면 2h/85h로 끝나고 같은 버퍼로 비교하면 0h/00h로 끝난다. 메타데이터도 같은 방법으로 확인한다
- **출처:** 파생: 6.6절과 6.6.1절은 매체의 데이터와 비교 버퍼가 다르면 명령이 Compare Failure로 끝나고 메타데이터를 주면 보호 정보를 뺀 메타데이터도 비교한다고 적었다

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'Compare' and Cmp.Differs` | `cqe.status`로 `CompareFailure` 보고 | 조건부 증명 |

### NVME-IOC-037 Compare의 PRACT 비트

**When** Compare 명령을 보내면, 호스트는 `cmd.PRACT`를 0으로 지정해야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** 비교 명령에는 보호 정보를 넣거나 빼는 동작이 정의되어 있지 않다
- **검증:** 시험: 호스트가 보낸 모든 Compare 명령의 CDW12 비트 29가 0이다
- **출처:** S6.6-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'Compare'` | `not cmd.PRACT` | 조건부 증명 |

### NVME-IOC-038 I/O 명령의 완료 큐 항목

**When** I/O 명령이 성공이나 실패로 완료되면, 컨트롤러는 명령을 받은 I/O 제출 큐에 연결된 I/O 완료 큐에 명령의 상태를 담은 완료 큐 항목을 게시해야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** 호스트는 제출 큐를 만들 때 정한 완료 큐에서만 결과를 찾는다
- **검증:** 시험: 완료 큐 1과 2에 각각 연결한 제출 큐로 명령을 보내면 성공한 명령과 실패한 명령의 완료 큐 항목이 모두 연결된 완료 큐에 하나씩 나타난다
- **출처:** S6.6.1-01, S6.7.2-01, S6.9.1-01, S6.10.1-01, S6.11.1-01, S6.12.1-01, S6.13.1-01, S6.15.1-01, S6.16.1-02, S6.17.1-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IsIO and cmd.SQID != 0 and cqe.status != 'None'` | `cqe.CQID == cmd.SqCqid` | 증명됨 |

### NVME-IOC-039 네임스페이스의 범위를 넘는 LBA

**If** 시작 블록과 블록 수를 지정하는 I/O 명령의 마지막 블록이 네임스페이스의 크기를 넘으면, 컨트롤러는 명령을 `LbaOutOfRange` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 범위를 벗어난 주소를 받아들이면 다른 네임스페이스의 데이터를 건드릴 수 있다
- **검증:** 시험: NSZE가 1,000일 때 SLBA 999에 NLB 0인 명령은 성공하고 SLBA 999에 NLB 1인 명령과 SLBA 1,000에 NLB 0인 명령은 0h/80h로 끝난다
- **출처:** 파생: Figure 129(82쪽)는 네임스페이스의 크기를 넘는 LBA를 지정한 명령의 상태를 0h/80h로 정하고 6.1.1절은 LBA의 범위를 0부터 NSZE보다 하나 작은 값까지로 정한다

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `LbaCmd and cmd.NsidKind == 'Active' and cmd.SLBA + cmd.NLB + 1 > IDNS.NSZE` | `cqe.status`로 `LbaOutOfRange` 보고 | 조건부 증명 |

### NVME-IOC-040 하나로 다루는 데이터 집합의 배치

**If** Dataset Management 명령의 IDW나 IDR 비트가 1이면, 컨트롤러는 IDW이면 모든 범위를 한 번에 쓰는 동작에 맞게 IDR이면 모든 범위를 한 번에 읽는 동작에 맞게 데이터 집합을 배치하는 것이 권고된다

- **분류:** 성능 · 권고 · EARS 이상 상황
- **근거:** 호스트가 일부를 접근하면 나머지도 곧 접근한다고 알린 데이터이다
- **검증:** 시연: 흩어진 범위 16개를 IDR 1로 알린 뒤 모두 읽는 시간이 알리지 않고 읽는 시간보다 길지 않다. IDW도 쓰기로 같은 비교를 한다
- **출처:** S6.7-01, S6.7-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'DSM' and cmd.IDW and Done` | `Dsm.TunedIdw` | 증명됨 |
| C2 | `cmd.op == 'DSM' and cmd.IDR and Done` | `Dsm.TunedIdr` | 증명됨 |

### NVME-IOC-041 순차 접근 범위의 배치

**If** Dataset Management 명령의 범위에 붙은 SW나 SR 속성이 1이면, 컨트롤러는 SW이면 순차 쓰기에 맞게 SR이면 순차 읽기에 맞게 그 범위를 배치하는 것이 권고된다

- **분류:** 성능 · 권고 · EARS 이상 상황
- **근거:** 순차 접근을 미리 알면 연속된 매체 구역을 쓰거나 미리 읽을 수 있다
- **검증:** 시연: SR 1로 알린 범위를 순차로 읽는 대역폭이 알리지 않은 범위보다 낮지 않다. SW도 순차 쓰기로 같은 비교를 한다
- **출처:** S6.7.1-03, S6.7.1-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'DSM' and cmd.RangeSW and Done` | `Dsm.TunedSw` | 증명됨 |
| C2 | `cmd.op == 'DSM' and cmd.RangeSR and Done` | `Dsm.TunedSr` | 증명됨 |

### NVME-IOC-042 데이터 집합 정보의 선택적 사용

**When** Dataset Management 명령을 처리하면, 컨트롤러는 호스트가 준 속성에 따른 동작을 하나도 하지 않고 명령을 성공으로 완료할 수 있다

- **분류:** 기능 · 허용 · EARS 이벤트
- **근거:** 이 명령은 조언이며 쓸모가 있는지는 구현이 판단한다
- **검증:** 검사: 속성을 모두 1로 지정한 명령이 성공한 뒤 배치와 성능이 달라지지 않은 장치를 규격 위반으로 판정하지 않는다
- **출처:** S6.7.1-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'DSM' and Done` | `not Dsm.TunedIdw and not Dsm.TunedIdr and not Dsm.TunedSw and not Dsm.TunedSr and not Lba.Deallocs` 허용 | 증명됨 |

### NVME-IOC-043 데이터 집합 정보와 무관한 데이터 보존

**When** Dataset Management 명령을 처리하면, 컨트롤러는 호스트가 준 속성이 실제 사용과 다르더라도 할당 해제하지 않은 모든 블록의 데이터와 메타데이터를 그대로 유지해야 한다

- **분류:** 신뢰성 · 필수 · EARS 이벤트
- **근거:** 속성은 힌트일 뿐이므로 틀린 힌트가 데이터 손상으로 이어지면 안 된다
- **검증:** 시험: 쓰지 않을 것이라고 알린 범위를 쓰고 순차라고 알린 범위를 무작위로 접근한 뒤에도 모든 블록의 데이터가 마지막에 쓴 값과 같다
- **출처:** S6.7.1-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'DSM'` | `not Lba.Altered or Lba.Deallocs` | 조건부 증명 |

### NVME-IOC-070 요청하지 않은 블록의 할당 해제 금지

**If** Dataset Management 명령의 AD 비트가 0이거나 블록이 명령이 준 어느 범위에도 들지 않으면, 컨트롤러는 그 명령 때문에 그 블록을 할당 해제하지 않아야 한다

- **분류:** 신뢰성 · 필수 · EARS 이상 상황
- **근거:** 호스트가 버리지 않은 데이터를 잃으면 되돌릴 수 없다
- **검증:** 시험: AD 비트가 0인 명령 뒤에는 어떤 블록도 할당 해제되지 않는다. 블록 8~15만 준 AD 비트 1의 명령 뒤에 블록 7과 16의 데이터가 그대로이다
- **출처:** X6.7-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'DSM' and not (cmd.AD and cmd.RangeHasLba)` | `not Lba.Deallocs` | 조건부 증명 |

### NVME-IOC-071 요청한 범위의 할당 해제

**When** AD 비트가 1인 Dataset Management 명령을 처리하면, 컨트롤러는 명령이 준 모든 범위의 블록을 할당 해제할 수 있다

- **분류:** 기능 · 허용 · EARS 이벤트
- **근거:** 호스트가 더 쓰지 않는 블록의 매체 공간을 되찾아 쓰기 성능과 수명을 늘린다
- **검증:** 검사: AD 비트 1로 준 범위의 블록이 할당 해제된 것도 할당 해제되지 않은 것도 규격 위반으로 판정하지 않는다
- **출처:** X6.7-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'DSM' and cmd.AD and cmd.RangeHasLba` | `Lba.Deallocs` 허용 | 증명됨 |

### NVME-IOC-044 할당 해제된 블록을 포함한 명령의 중단

**While** 대상 네임스페이스의 `FEAT.ErrorRecovery_DULBE`가 1인 동안, **If** Read나 Verify나 Compare 명령의 범위에 할당 해제되었거나 쓴 적이 없는 블록이 하나라도 있으면, 컨트롤러는 명령을 `DeallocatedBlock` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 호스트가 쓰지 않은 블록을 데이터로 잘못 읽는 일을 막으려고 켜 둔 오류이다
- **검증:** 시험: DULBE를 1로 설정하고 할당 해제한 블록 하나를 포함한 8블록 Read와 Verify와 Compare가 2h/87h로 끝난다
- **출처:** S6.7.1.1-01, S6.7.1.1-06

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `MediaReadCmd and cmd.HitsDealloc and pre(FEAT.ErrorRecovery_DULBE)` | `cqe.status`로 `DeallocatedBlock` 보고 | 조건부 증명 |

### NVME-IOC-072 켜지 않은 할당 해제 블록 오류의 금지

**While** 대상 네임스페이스의 `FEAT.ErrorRecovery_DULBE`가 0인 동안, **When** Read나 Verify나 Compare 명령을 처리하면, 컨트롤러는 명령을 `DeallocatedBlock` 상태로 끝내지 않아야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 이 오류를 모르는 이전 호스트 소프트웨어는 쓴 적 없는 블록의 읽기를 매체 고장으로 다룬다
- **검증:** 시험: DULBE가 0인 네임스페이스에서 할당 해제한 블록을 포함한 Read와 Verify와 Compare가 2h/87h로 끝나지 않는다
- **출처:** S6.7.1.1-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `MediaReadCmd and not pre(FEAT.ErrorRecovery_DULBE)` | `cqe.status != 'DeallocatedBlock'` | 조건부 증명 |

### NVME-IOC-045 할당 해제된 블록에서 읽는 값

**While** 대상 네임스페이스의 `FEAT.ErrorRecovery_DULBE`가 0인 동안, **When** 할당 해제되었거나 쓴 적이 없는 블록을 포함한 Read가 성공하면, 컨트롤러는 그 블록의 데이터와 보호 정보를 뺀 메타데이터를 DLFEAT 비트 2:0이 001b이면 모두 0h로 010b이면 모두 FFh로 000b이면 둘 가운데 하나로 돌려주어야 한다

- **분류:** 데이터 · 필수 · EARS 복합
- **근거:** 이전 데이터의 조각이 새 사용자에게 드러나지 않는다
- **검증:** 시험: 블록에 무작위 데이터를 쓰고 할당 해제한 뒤 읽으면 데이터와 메타데이터의 모든 바이트가 DLFEAT가 알린 값이다. 000b이면 모든 바이트가 0h이거나 모든 바이트가 FFh이다
- **출처:** S6.7.1.1-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `ReadsDealloc and not pre(FEAT.ErrorRecovery_DULBE) and IDNS.DLFEAT_ReadValue == 'Zeroes'` | `Lba.ReadValue == 'Zeroes'` | 증명됨 |
| C2 | `ReadsDealloc and not pre(FEAT.ErrorRecovery_DULBE) and IDNS.DLFEAT_ReadValue == 'Ones'` | `Lba.ReadValue == 'Ones'` | 증명됨 |
| C3 | `ReadsDealloc and not pre(FEAT.ErrorRecovery_DULBE) and IDNS.DLFEAT_ReadValue == 'NotReported'` | `Lba.ReadValue in {'Zeroes','Ones'}` | 증명됨 |

### NVME-IOC-046 할당 해제된 블록에서 읽는 값의 일관성

**If** 할당 해제되었거나 쓴 적이 없고 그 뒤로 쓰이지 않은 블록을 이미 읽은 적이 있으면, 컨트롤러는 그 블록을 다시 읽는 Read에 보호 정보를 뺀 데이터와 메타데이터로 앞서 읽은 것과 같은 값을 돌려주어야 한다

- **분류:** 신뢰성 · 필수 · EARS 이상 상황
- **근거:** 읽을 때마다 값이 달라지면 RAID 패리티 계산과 검증이 실패한다
- **검증:** 시험: 할당 해제한 블록을 100번 읽고 컨트롤러를 리셋한 뒤 다시 읽어도 모두 같은 값이다. 그 블록에 쓴 뒤에는 쓴 값이 나온다
- **출처:** S6.7.1.1-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `ReadsDealloc and Lba.ReadBefore` | `Lba.ReadValue == Lba.PrevValue` | 증명됨 |

### NVME-IOC-047 할당 해제된 블록의 보호 정보

**Where** 대상 네임스페이스가 보호 정보를 쓰도록 포맷된 경우, **When** 할당 해제되었거나 쓴 적이 없는 블록의 보호 정보를 돌려주는 Read가 성공하면, 컨트롤러는 Guard를 DLFEAT 비트 4에 따라 FFFFh나 돌려준 값의 CRC로 하고 Application Tag를 FFFFh로 Reference Tag를 FFFFFFFFh로 돌려주어야 한다

- **분류:** 데이터 · 필수 · EARS 복합
- **근거:** 태그가 모두 1이면 보호 정보를 검사하지 않으므로 쓴 적 없는 블록의 읽기가 검사 오류로 끝나지 않는다
- **검증:** 시험: 할당 해제한 블록을 PRACT 0으로 읽으면 Application Tag가 FFFFh이고 Reference Tag가 FFFFFFFFh이다. Guard는 DLFEAT 비트 4가 0이면 FFFFh이고 1이면 돌려준 값의 CRC-16이다
- **출처:** S6.7.1.1-04, S6.7.1.1-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `ReadsDealloc and PiReturned and not (Lba.WzLast and not Lba.WzDeac) and IDNS.DLFEAT_GuardCrc` | `Lba.ReadGuard == 'Crc'` | 증명됨 |
| C2 | `ReadsDealloc and PiReturned and not (Lba.WzLast and not Lba.WzDeac) and not IDNS.DLFEAT_GuardCrc` | `Lba.ReadGuard == 'AllOnes'` | 증명됨 |
| C3 | `ReadsDealloc and PiReturned and not (Lba.WzLast and not Lba.WzDeac)` | `Lba.ReadApp == 0xFFFF and Lba.ReadRef == 0xFFFFFFFF` | 증명됨 |

### NVME-IOC-073 읽기와 검증 뒤의 할당 해제 상태

**When** Read나 Verify 명령을 처리하면, 컨트롤러는 논리 블록이 할당 해제되었거나 쓴 적이 없는 상태인지를 명령을 처리하기 전과 같게 유지해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 읽기만 했는데 상태가 바뀌면 DULBE로 쓰지 않은 블록을 찾는 호스트가 틀린 결과를 얻는다
- **검증:** 시험: DULBE를 0으로 두고 할당 해제한 블록을 Read와 Verify로 100번 접근한 뒤 DULBE를 1로 하여 읽으면 여전히 2h/87h로 끝난다
- **출처:** X6.7.1.1-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op in {'Read','Verify'}` | `Lba.DeallocAfter == Lba.IsDealloc` | 조건부 증명 |

### NVME-IOC-074 쓰기 뒤에 풀리는 할당 해제 상태

**When** 논리 블록 하나를 지정한 Write나 Write Uncorrectable이나 그 블록을 할당 해제하지 않은 Write Zeroes 명령이 성공했거나, 실패했더라도 그 블록에서 읽히는 데이터나 메타데이터를 바꾸었으면, 컨트롤러는 그 논리 블록을 할당 해제되었거나 쓴 적이 없는 상태에서 벗어나게 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 새로 쓴 데이터를 쓴 적 없는 블록으로 다루면 읽기가 오류나 다른 값으로 끝난다
- **검증:** 시험: 할당 해제한 블록에 세 명령을 각각 보낸 뒤 DULBE를 1로 하여 읽어도 2h/87h로 끝나지 않는다
- **출처:** X6.7.1.1-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op in {'Write','WriteUncorrectable'} and (Done or Lba.Altered) and IoHasLba` | `not Lba.DeallocAfter` | 조건부 증명 |
| C2 | `cmd.op == 'WriteZeroes' and (Done or Lba.Altered) and IoHasLba and not Lba.Deallocs` | `not Lba.DeallocAfter` | 조건부 증명 |

### NVME-IOC-076 할당 해제한 블록의 표시

**When** 명령을 처리하거나 Sanitize 작업을 수행하면서 논리 블록을 할당 해제하면, 컨트롤러는 그 블록을 할당되지 않은 것으로 표시하고 할당 해제되었거나 쓴 적이 없는 상태로 두어야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 할당 해제한 블록이 사용량에 남거나 쓴 블록으로 읽히면 공간을 돌려받지 못하고 DULBE도 쓸 수 없다
- **검증:** 시험: Dataset Management와 DEAC가 1인 Write Zeroes로 할당 해제한 블록을 DULBE를 1로 하여 읽으면 2h/87h로 끝나고 NUSE가 그만큼 줄어든다
- **출처:** X6.1.7-B, X6.7.1.1-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Lba.Deallocs` | `not Lba.Allocated and Lba.DeallocAfter` | 조건부 증명 |

### NVME-IOC-077 완료한 쓰기의 보관

**When** Flush 명령을 처리하면, 컨트롤러는 Flush를 제출하기 전에 완료된 대상 네임스페이스의 쓰기 가운데 아직 매체에 기록하지 않은 블록의 수가 휘발성 쓰기 캐시에만 있는 그 네임스페이스의 블록의 수를 넘지 않게 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 캐시에도 매체에도 없는 블록은 이미 성공으로 알린 쓰기를 잃은 것이다
- **검증:** 시험: 캐시를 켜고 쓰기와 Flush를 번갈아 10만 번 수행하는 동안 모든 블록이 마지막으로 완료된 쓰기의 데이터로 읽힌다
- **출처:** S6.8-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'Flush'` | `Flush.UnsavedNs <= VWC.NsDirty` | 조건부 증명 |

### NVME-IOC-048 쓰기 보호된 네임스페이스의 할당 해제

**While** 대상 네임스페이스가 쓰기 보호된 동안, **If** 할당 해제처럼 매체를 바꾸려는 Dataset Management 명령을 받으면, 컨트롤러는 명령을 `NsWriteProtected` 상태로 중단해야 한다

- **분류:** 보안 · 필수 · EARS 복합
- **근거:** 할당 해제는 읽히는 데이터를 바꾸므로 쓰기 보호를 우회하는 길이 된다
- **검증:** 시험: 쓰기 보호 상태 세 가지마다 AD 비트가 1인 명령이 0h/20h로 끝나고 지정한 범위의 데이터가 그대로이다
- **출처:** S6.7.2-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'DSM' and cmd.WritesMedia and cmd.NsidKind == 'Active' and pre(NS.WPS) != 'None'` | `cqe.status`로 `NsWriteProtected` 보고 | 조건부 증명 |

### NVME-IOC-049 할당 해제 요청에 쓰지 않는 읽기 전용 상태

**If** 매체가 읽기 전용인 원인이 네임스페이스의 쓰기 보호뿐이면, 컨트롤러는 Dataset Management 명령을 `WriteToReadOnly` 상태로 완료하지 않아야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 호스트가 풀 수 있는 쓰기 보호를 매체의 수명이 다한 것으로 오해하지 않는다
- **검증:** 시험: 쓰기 보호만 설정한 네임스페이스에 보낸 할당 해제 요청이 1h/82h로 끝나지 않는다
- **출처:** S6.7.2-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'DSM' and Media.RoCause == 'WriteProtection'` | `cqe.status != 'WriteToReadOnly'` | 조건부 증명 |

### NVME-IOC-050 Flush에 따른 캐시의 기록

**Where** `IDC.VWC_Present`가 1인 경우, **While** 휘발성 쓰기 캐시가 켜져 있는 동안, **When** Flush 명령이 성공하면, 컨트롤러는 Flush를 제출하기 전에 완료된 지정한 네임스페이스의 쓰기 데이터와 메타데이터를 모두 비휘발성 매체에 기록해 두어야 한다

- **분류:** 신뢰성 · 필수 · EARS 복합
- **근거:** Flush의 성공은 전원이 끊겨도 데이터가 남는다는 약속이다
- **검증:** 시험: 캐시를 켜고 FUA 0으로 쓴 블록 1,000개 뒤에 보낸 Flush가 성공한 직후 전원을 끊어도 모두 새 데이터로 읽힌다. FFFFFFFFh를 지원하면 연결된 네임스페이스 모두에서 확인한다
- **출처:** S6.8-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'Flush' and cmd.NsidKind == 'Active' and CacheOn and Done` | `Flush.UnsavedNs == 0` | 조건부 증명 |
| C2 | `cmd.op == 'Flush' and cmd.NsidKind == 'Broadcast' and IDC.VWC_FlushAll == 'Supported' and CacheOn and Done` | `Flush.UnsavedAll == 0` | 증명됨 |

### NVME-IOC-051 전체 Flush 지원 여부의 표시

**Where** 컨트롤러가 규격 1.4 이상을 따르는 구성이면, 컨트롤러는 VWC 비트 2:1을 00b로 보고하지 않아야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 00b이면 NSID가 FFFFFFFFh인 Flush의 결과를 호스트가 알 수 없다
- **검증:** 시험: VS가 1.4 이상인 장치의 VWC 비트 2:1이 10b이거나 11b이다
- **출처:** S6.8-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.VER >= 0x10400` | `IDC.VWC_FlushAll != 'NotIndicated'` | 증명됨 |

### NVME-IOC-052 캐시가 없을 때 Flush의 성공

**While** Sanitize 작업이 진행 중이지 않은 상태에서, **If** 휘발성 쓰기 캐시가 없거나 꺼져 있을 때 활성 NSID나 컨트롤러가 지원하는 FFFFFFFFh를 지정한 Flush 명령을 받으면, 컨트롤러는 명령을 `Success` 상태로 완료해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 기록할 캐시가 없으므로 Flush의 약속은 이미 지켜져 있다
- **검증:** 시험: VWC 비트 0이 0인 장치와 캐시를 끈 장치에서 활성 NSID로 보낸 Flush가 0h/00h로 끝난다. VWC 비트 2:1이 11b이면 FFFFFFFFh로 보낸 Flush도 0h/00h로 끝난다
- **출처:** S6.8-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `FlushTargets and not CacheOn and pre(San.State) != 'InProgress'` | `cqe.status`로 `Success` 보고 | 조건부 증명 |

### NVME-IOC-053 캐시가 없을 때 Flush의 무효과

**If** 휘발성 쓰기 캐시가 없거나 꺼져 있을 때 Flush 명령을 받으면, 컨트롤러는 매체에 아무것도 기록하지 않고 블록의 값도 바꾸지 않아야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 효과가 없는 명령이 매체를 쓰면 수명이 줄어든다
- **검증:** 시험: 캐시를 끈 장치에 Flush를 10,000번 보내도 모든 블록의 데이터와 SMART 로그의 Data Units Written이 그대로이다
- **출처:** S6.8-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'Flush' and not CacheOn` | `Flush.Written == 0 and not Lba.Altered` | 조건부 증명 |

### NVME-IOC-054 Sanitize 작업 중 Flush의 성공

**While** Sanitize 작업이 진행 중인 동안, **If** 휘발성 쓰기 캐시가 없거나 꺼져 있을 때 활성 NSID나 컨트롤러가 지원하는 FFFFFFFFh를 지정한 Flush 명령을 받으면, 컨트롤러는 명령을 `Success` 상태로 완료할 수 있다

- **분류:** 기능 · 허용 · EARS 복합
- **근거:** 효과가 없는 명령은 Sanitize 작업을 방해하지 않는다
- **검증:** 시험: 작업 중에 캐시가 꺼진 장치로 보낸 Flush가 0h/00h나 0h/1Dh로 끝난다
- **출처:** S6.8-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `FlushTargets and not CacheOn and pre(San.State) == 'InProgress'` | `Done` 허용 | 증명됨 |

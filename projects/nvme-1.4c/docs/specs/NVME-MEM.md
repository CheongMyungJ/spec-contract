<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# NVME-MEM 부트 파티션, CMB, PMR 레지스터와 사용 조건

부트 파티션 읽기 레지스터와 두 메모리 영역(CMB, PMR)의 활성화, 주소 해석, 사용 조건을 정합니다 (3.1.11~3.1.24, 4.7, 4.8).

상태: active · 요구사항 55개 · 계약이 있는 요구사항 51개

## 요구사항

### NVME-MEM-001 CMB 지원 표시

**Where** CMB를 지원하는 경우, 컨트롤러는 `CAP.CMBS`를 1로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 호스트가 CMB 관련 레지스터를 쓸 수 있는지를 이 비트로 판단한다
- **검증:** 시험: CMB가 있는 장치에서 CAP의 CMBS 비트가 1이다
- **출처:** S3.1.1-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.CMB` | `CAP.CMBS` | 증명됨 |

### NVME-MEM-002 CMB 위치와 크기 레지스터의 0 값

**If** CMB를 지원하지 않거나 `CMBMSC.CRE`가 0이면, 컨트롤러는 CMBLOC과 CMBSZ를 0h로 보여야 한다

- **분류:** 데이터 · 필수 · EARS 이상 상황
- **근거:** 이전 버전의 호스트가 CMB를 뜻하지 않게 사용하지 않도록 한다
- **검증:** 시험: CMB가 없는 장치와 CRE가 0인 장치에서 두 레지스터를 읽으면 0h이다
- **출처:** S3.1.11-01, S3.1.12-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not Impl.CMB or not CMBMSC.CRE` | `CMBLOC.Read == 'Zero' and CMBSZ.Read == 'Zero'` | 증명됨 |

### NVME-MEM-003 CMB 안의 연속 큐 정렬

**While** `CMBLOC.CQDA`가 1인 동안, **When** 물리적으로 연속인 I/O 큐를 CMB에 생성하면, 호스트는 `cmd.PRP1`을 4바이트의 배수로 설정해야 한다

- **분류:** 인터페이스 · 필수 · EARS 복합
- **근거:** CQDA는 페이지 정렬 조건을 dword 정렬로 완화하는 비트이다
- **검증:** 시험: CQDA가 1인 장치에서 생성 명령의 PRP1 하위 2비트가 항상 00b이다
- **출처:** S3.1.11-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CMBLOC.CQDA and CreatesQ and QueuePC and Q.Place == 'CMB'` | `cmd.PRP1 % 4 == 0` | 조건부 증명 |

### NVME-MEM-004 명령과 떨어진 PRP List와 SGL의 배치

**While** `CMBLOC.CDPCILS`가 0인 동안, **When** CMB 밖의 제출 큐에 있는 명령을 제출하면, 호스트는 그 명령의 PRP List와 SGL을 CMB에 두지 않아야 한다

- **분류:** 인터페이스 · 필수 · EARS 복합
- **근거:** 컨트롤러가 명령과 다른 메모리에 있는 목록을 따라가는 기능을 지원하지 않는다
- **검증:** 시험: CDPCILS가 0인 장치에서 호스트 메모리 큐의 명령이 CMB 안의 목록을 가리키지 않는다
- **출처:** S3.1.11-03, S4.7-07

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not CMBLOC.CDPCILS and cmd.op != 'None' and not cmd.SqInCmb` | `not ListInCmb` | 조건부 증명 |

### NVME-MEM-005 PRP List와 SGL의 나누어 두기 금지

**While** `CMBLOC.CDPMLS`가 0인 동안, **When** 명령을 제출하면, 호스트는 그 명령의 PRP List와 SGL 각각을 전부 CMB 안에 두거나 전부 밖에 두어야 한다

- **분류:** 인터페이스 · 필수 · EARS 복합
- **근거:** 컨트롤러가 목록 중간에 메모리 종류를 바꿀 수 없다
- **검증:** 시험: CDPMLS가 0인 장치에서 목록 하나의 모든 세그먼트가 같은 쪽에 있다
- **출처:** S3.1.11-04, S4.7-06

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not CMBLOC.CDPMLS and cmd.op != 'None'` | `cmd.ListPlace != 'Split'` | 조건부 증명 |

### NVME-MEM-006 CMB 안의 큐 연속성

**While** `CMBLOC.CQPDS`가 0인 동안, **When** CMB를 사용하는 I/O 큐를 생성하면, 호스트는 큐 메모리를 물리적으로 연속이 되게 두어야 한다

- **분류:** 인터페이스 · 필수 · EARS 복합
- **근거:** 컨트롤러가 CMB 안에서 흩어진 큐를 따라갈 수 없다
- **검증:** 시험: CQPDS가 0인 장치에서 CMB에 만드는 큐의 CDW11.PC가 1이다
- **출처:** S3.1.11-05, S4.7-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not CMBLOC.CQPDS and CreatesQ and QueueInCmb` | `QueuePC` | 조건부 증명 |

### NVME-MEM-007 큐 메모리의 나누어 두기 금지

**While** `CMBLOC.CQMMS`가 0인 동안, **When** I/O 큐를 생성하거나 Admin 큐의 주소를 정해 컨트롤러를 활성화하면, 호스트는 큐마다 메모리를 전부 CMB 안에 두거나 전부 밖에 두어야 한다

- **분류:** 인터페이스 · 필수 · EARS 복합
- **근거:** 컨트롤러가 큐 중간에 메모리 종류를 바꿀 수 없다
- **검증:** 시험: CQMMS가 0인 장치에서 큐 하나의 모든 페이지가 같은 쪽에 있다
- **출처:** S3.1.11-06, S4.7-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not CMBLOC.CQMMS and CreatesQ` | `Q.Place != 'Mixed'` | 조건부 증명 |
| C2 | `not CMBLOC.CQMMS and rise(CC.EN)` | `AdminQ.SqPlace != 'Mixed' and AdminQ.CqPlace != 'Mixed'` | 조건부 증명 |

### NVME-MEM-008 CMB 시작 주소의 정렬

**Where** CMB를 지원하는 경우, 컨트롤러는 `CMB.PciAddr`가 4KiB의 배수가 되도록 CMB를 배치해야 한다

- **분류:** 인터페이스 · 필수 · EARS 선택 기능
- **근거:** 호스트가 CMB를 페이지 단위로 매핑한다
- **검증:** 시험: BAR 주소에 CMBLOC 오프셋을 더한 값의 하위 12비트가 0이다
- **출처:** S3.1.11-07, S4.7-10

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.CMB` | `CMB.PciAddr % 4096 == 0` | 증명됨 |

### NVME-MEM-009 호스트가 보내는 데이터의 CMB 배치

**While** `CMBSZ.WDS`가 0인 동안, **When** 호스트에서 컨트롤러로 데이터를 보내는 명령을 제출하면, 호스트는 그 데이터와 메타데이터를 CMB에 두지 않아야 한다

- **분류:** 인터페이스 · 필수 · EARS 복합
- **근거:** 컨트롤러가 CMB에서 쓰기 데이터를 가져오는 기능을 지원하지 않는다
- **검증:** 시험: WDS가 0인 장치에서 쓰기 명령의 데이터 주소가 CMB 범위 밖이다
- **출처:** S3.1.12-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not CMBSZ.WDS and cmd.Xfer == 'ToCtrl'` | `not DataInCmb` | 조건부 증명 |

### NVME-MEM-010 호스트가 받는 데이터의 CMB 배치

**While** `CMBSZ.RDS`가 0인 동안, **When** 컨트롤러에서 호스트로 데이터를 보내는 명령을 제출하면, 호스트는 그 데이터와 메타데이터를 받을 버퍼를 CMB에 두지 않아야 한다

- **분류:** 인터페이스 · 필수 · EARS 복합
- **근거:** 컨트롤러가 CMB에 읽기 데이터를 쓰는 기능을 지원하지 않는다
- **검증:** 시험: RDS가 0인 장치에서 읽기 명령의 데이터 주소가 CMB 범위 밖이다
- **출처:** S3.1.12-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not CMBSZ.RDS and cmd.Xfer == 'FromCtrl'` | `not DataInCmb` | 조건부 증명 |

### NVME-MEM-011 목록 지원과 제출 큐 지원의 관계

**If** `CMBSZ.LISTS`가 1이면, 컨트롤러는 `CMBSZ.SQS`를 1로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 이상 상황
- **근거:** 목록은 기본적으로 CMB 안의 제출 큐에 있는 명령과 함께 쓰인다
- **검증:** 시험: LISTS가 1인 장치에서 SQS도 1이다
- **출처:** S3.1.12-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CMBSZ.LISTS` | `CMBSZ.SQS` | 증명됨 |

### NVME-MEM-012 PRP List와 SGL의 CMB 배치 조건

**While** `CMBSZ.LISTS`가 0인 동안, **When** 명령을 제출하면, 호스트는 그 명령의 PRP List와 SGL을 CMB에 두지 않아야 한다

- **분류:** 인터페이스 · 필수 · EARS 복합
- **근거:** 컨트롤러가 CMB 안의 목록을 지원하지 않는다
- **검증:** 시험: LISTS가 0인 장치에서 모든 목록 주소가 CMB 범위 밖이다
- **출처:** S3.1.12-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not CMBSZ.LISTS and cmd.op != 'None'` | `not ListInCmb` | 조건부 증명 |

### NVME-MEM-013 완료 큐의 CMB 배치 조건

**While** `CMBSZ.CQS`가 0인 동안, **When** I/O 완료 큐를 생성하거나 Admin 완료 큐의 주소를 정해 컨트롤러를 활성화하면, 호스트는 완료 큐의 메모리를 CMB에 두지 않아야 한다

- **분류:** 인터페이스 · 필수 · EARS 복합
- **근거:** 컨트롤러가 CMB 안의 완료 큐를 지원하지 않는다
- **검증:** 시험: CQS가 0인 장치에서 완료 큐 주소가 CMB 범위 밖이다
- **출처:** S3.1.12-06

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not CMBSZ.CQS and cmd.op == 'CreateIOCQ'` | `not QueueInCmb` | 조건부 증명 |
| C2 | `not CMBSZ.CQS and rise(CC.EN)` | `AdminQ.CqPlace not in {'CMB','Mixed'}` | 증명됨 |

### NVME-MEM-014 제출 큐의 CMB 배치 조건

**While** `CMBSZ.SQS`가 0인 동안, **When** I/O 제출 큐를 생성하거나 Admin 제출 큐의 주소를 정해 컨트롤러를 활성화하면, 호스트는 제출 큐의 메모리를 CMB에 두지 않아야 한다

- **분류:** 인터페이스 · 필수 · EARS 복합
- **근거:** 컨트롤러가 CMB 안의 제출 큐를 지원하지 않는다
- **검증:** 시험: SQS가 0인 장치에서 제출 큐 주소가 CMB 범위 밖이다
- **출처:** S3.1.12-07

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not CMBSZ.SQS and cmd.op == 'CreateIOSQ'` | `not QueueInCmb` | 조건부 증명 |
| C2 | `not CMBSZ.SQS and rise(CC.EN)` | `AdminQ.SqPlace not in {'CMB','Mixed'}` | 조건부 증명 |

### NVME-MEM-015 데이터의 CMB 나누어 두기 금지

**While** `CMBLOC.CDMMMS`가 0인 동안, **When** 명령을 제출하면, 호스트는 그 명령의 데이터와 메타데이터를 전부 CMB 안에 두거나 전부 밖에 두어야 한다

- **분류:** 인터페이스 · 필수 · EARS 복합
- **근거:** 컨트롤러가 전송 중간에 메모리 종류를 바꿀 수 없다
- **검증:** 시험: CDMMMS가 0인 장치에서 명령 하나의 모든 데이터 버퍼가 같은 쪽에 있다
- **출처:** S4.7-08

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not CMBLOC.CDMMMS and cmd.op != 'None'` | `cmd.DataPlace != 'CmbMixed'` | 조건부 증명 |

### NVME-MEM-016 CMB 사용 조건 위반의 처리

**If** I/O 큐, PRP List, SGL, 데이터, 메타데이터 중 하나라도 CMB 사용 조건을 어긴 명령을 받으면, 컨트롤러는 명령을 `InvalidCmbUse` 상태로 완료해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 잘못된 메모리를 읽거나 쓰기 전에 호스트가 오류를 알 수 있어야 한다
- **검증:** 시험: MEM-004~007·009·010·012~015의 조건을 하나씩 어긴 명령이 모두 0h/12h로 끝난다
- **출처:** S4.7-09

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `QueueCmbMisuse or ListCmbMisuse or DataCmbMisuse` | `cqe.status`로 `InvalidCmbUse` 보고 | 조건부 증명 |

### NVME-MEM-017 부트 파티션 레지스터의 0 값

**Where** 부트 파티션을 지원하지 않는 경우, 컨트롤러는 BPINFO, BPRSEL, BPMBL을 0h로 보여야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 호스트가 크기 0으로 기능이 없음을 알 수 있다
- **검증:** 시험: 부트 파티션이 없는 장치에서 세 레지스터를 읽으면 0h이다
- **출처:** S3.1.13-01, S3.1.14-01, S3.1.15-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not Impl.BootPart` | `BPINFO.Read == 'Zero' and BPRSEL.Read == 'Zero' and BPMBL.Read == 'Zero'` | 증명됨 |

### NVME-MEM-018 부트 파티션 끝을 넘는 읽기

**If** 부트 파티션 읽기 요청의 끝 위치가 파티션 크기를 넘으면, 컨트롤러는 데이터를 전송하지 않고 `BPINFO.BRS`를 오류로 설정해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 다른 파티션의 데이터가 부트 이미지로 쓰이지 않게 한다
- **검증:** 시험: 끝에 딱 맞는 읽기는 성공하고 4KiB를 넘긴 읽기는 BRS가 11b가 되며 버퍼가 바뀌지 않는다
- **출처:** S3.1.14-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.BootPart and Reg.Access == 'Write' and Reg.Name == 'BPRSEL' and BPRSEL.BPROF + BPRSEL.BPRSZ > 32 * BPINFO.BPSZ` | `not BP.Transfers and BPINFO.BRS == 'Error'` | 증명됨 |

### NVME-MEM-019 CMB 제어와 상태 레지스터의 구현

**Where** CMB를 지원하는 경우, 컨트롤러는 CMBMSC와 CMBSTS 레지스터를 구현해야 한다

- **분류:** 기능 · 필수 · EARS 선택 기능
- **근거:** 호스트는 이 두 레지스터로만 CMB 주소 범위를 설정하고 결과를 확인한다
- **검증:** 시험: CAP.CMBS가 1인 장치에서 CMBMSC에 쓴 값이 다시 읽힌다
- **출처:** S3.1.16-01, S3.1.17-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.CMB` | `Impl.RegCMBMSC and Impl.RegCMBSTS` | 증명됨 |

### NVME-MEM-020 CMBMSC 쓰기의 반영

**When** 호스트가 CMBMSC를 쓰면, 컨트롤러는 `CMBMSC.CRE`, `CMBMSC.CMSE`, `CMBMSC.CBA`를 쓴 값으로 바꾸어야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 세 필드는 읽고 쓰는(RW) 필드로 정의되어 있다
- **검증:** 시험: 세 필드에 쓴 값이 그대로 읽힌다
- **출처:** X3.1.16-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Reg.Access == 'Write' and Reg.Name == 'CMBMSC'` | `CMBMSC.CRE == WCMBMSC.CRE and CMBMSC.CMSE == WCMBMSC.CMSE and CMBMSC.CBA == WCMBMSC.CBA` | 증명됨 |

### NVME-MEM-021 가벼운 리셋에서 CMBMSC 유지

**When** Controller Reset이나 Function Level Reset이 일어나면, 컨트롤러는 `CMBMSC.CRE`, `CMBMSC.CMSE`, `CMBMSC.CBA`를 그대로 유지해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 1.3 이전 버전만 아는 가상 머신이 리셋으로 CMB 설정을 지우지 않게 한다
- **검증:** 시험: 두 리셋 각각의 전후에 CMBMSC를 읽은 값이 같다
- **출처:** S3.1.16-02, X7.3.2-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CtrlReset or Rst.Ext == 'FLR'` | `stable(CMBMSC.CRE) and stable(CMBMSC.CMSE) and stable(CMBMSC.CBA)` | 증명됨 |

### NVME-MEM-022 그 밖의 리셋에서 CMBMSC 초기화

**When** NVM Subsystem Reset이나 Conventional Reset이 일어나면, 컨트롤러는 `CMBMSC.CRE`, `CMBMSC.CMSE`, `CMBMSC.CBA`를 0으로 초기화해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 새로 시작한 호스트가 이전 설정의 영향을 받지 않게 한다
- **검증:** 시험: 두 리셋 각각의 직후에 CMBMSC를 읽으면 0h이다
- **출처:** S3.1.16-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `FullReset` | `not CMBMSC.CRE and not CMBMSC.CMSE and CMBMSC.CBA == 0` | 증명됨 |

### NVME-MEM-023 CMB 메모리 공간의 활성화 조건

컨트롤러는 CMB를 지원하고 `CMBMSC.CRE`와 `CMBMSC.CMSE`가 1이며 `CMBMSC.CBA`에서 시작하는 CMB 범위의 끝이 2의 64제곱 이하이고 켜져 있는 PMR 범위와 겹치지 않으면 `CMB.SpaceOn`을 참으로 아니면 거짓으로 두어야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 주소 공간을 벗어나거나 PMR과 겹친 범위를 켜면 접근이 어느 메모리로 가는지 정해지지 않는다
- **검증:** 시험: 범위 끝이 정확히 2^64인 주소는 활성화되고 4KiB 더 큰 주소와 PMR과 겹친 주소는 활성화되지 않는다
- **출처:** S3.1.16-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `CMB.SpaceOn == (Impl.CMB and CMBMSC.CRE and CMBMSC.CMSE and CmbBaseValid)` | 증명됨 |

### NVME-MEM-024 CMB 주소 범위의 참조

**While** `CMB.SpaceOn`이 참인 동안, **When** 호스트가 준 주소가 CMB의 컨트롤러 주소 범위 안에 있으면, 컨트롤러는 그 주소로 하는 접근을 CMB로 보내야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 호스트가 CMB에 둔 큐와 데이터를 컨트롤러가 찾는 방법이다
- **검증:** 시험: 범위의 첫 바이트와 마지막 바이트를 가리킨 쓰기가 CMB 내용을 바꾼다
- **출처:** S3.1.16-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CMB.SpaceOn and AddrInCmb` | `Addr.Target == 'CMB'` | 증명됨 |

### NVME-MEM-025 비활성 CMB의 참조 금지

**While** `CMB.SpaceOn`이 거짓인 동안, 컨트롤러는 호스트가 준 주소로 하는 접근을 CMB가 아닌 메모리로 보내야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 호스트 메모리로 갈 데이터가 CMB로 잘못 들어가면 안 된다
- **검증:** 시험: CMSE가 0일 때 같은 주소를 가리킨 쓰기가 호스트 메모리에 나타나고 CMB는 바뀌지 않는다
- **출처:** S3.1.16-05, S3.1.16-06

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not CMB.SpaceOn` | `Addr.Target != 'CMB'` | 증명됨 |

### NVME-MEM-026 CMB 시작 주소 오류 표시

컨트롤러는 `CMBMSC.CRE`와 `CMBMSC.CMSE`가 1이고 `CMBMSC.CBA`에서 시작하는 CMB 범위의 끝이 2의 64제곱을 넘거나 켜져 있는 PMR 범위와 겹치면 `CMBSTS.CBAI`를 1로 아니면 0으로 두어야 한다

- **분류:** 데이터 · 필수 · EARS 상시
- **근거:** 호스트가 메모리 공간이 켜지지 않은 이유를 알 수 있다
- **검증:** 시험: 겹친 주소에서는 CBAI가 1이고 유효한 주소와 CMSE가 0인 상태에서는 0이다
- **출처:** S3.1.17-02, S3.1.17-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `CMBSTS.CBAI == (CMBMSC.CRE and CMBMSC.CMSE and not CmbBaseValid)` | 증명됨 |

### NVME-MEM-027 CMB 주소 범위와 DMA 주소의 분리

**When** CMSE를 1로 하여 CMBMSC를 쓰면, 호스트는 CMB의 컨트롤러 주소 범위를 DMA에 쓸 주소와 겹치지 않게 정하는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 이벤트
- **근거:** 겹치면 호스트 메모리로 갈 접근이 CMB로 향한다
- **검증:** 시험: 드라이버가 쓴 범위와 할당한 DMA 버퍼 목록을 비교하면 겹치는 주소가 없다
- **출처:** S4.7-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Reg.Access == 'Write' and Reg.Name == 'CMBMSC' and WCMBMSC.CMSE` | `not Host.CbaHitsDma` | 증명됨 |

### NVME-MEM-028 이전 버전 컨트롤러를 가상 머신에 할당할 때의 주소 관리

**Where** CMB 주소 범위가 고정된 이전 버전 컨트롤러를 가상 머신에 할당하는 경우, 호스트는 CMB의 PCI Express 주소 범위를 변환 대상에서 빼고 가상 머신이 DMA에 쓸 변환 전 주소와 겹치지 않게 하는 것이 권고된다

- **분류:** 제약 · 권고 · EARS 선택 기능
- **근거:** 이전 버전에서는 컨트롤러가 활성화되면 CMB 주소 해석이 항상 켜져 있다
- **검증:** 검사: 하이퍼바이저의 IOMMU 설정 코드에서 CMB 범위의 제외와 겹침 검사를 확인한다
- **출처:** S4.7-02

**계약 없음 (증명 대상 아님):** 이전 규격을 따르는 컨트롤러와 하이퍼바이저의 주소 변환 설정에 관한 권고여서 이 모델의 신호로 나타나지 않는다

### NVME-MEM-029 CMB 메모리의 초기화

**When** CMB의 메모리를 처음 참조하면, 호스트는 그보다 먼저 그 메모리를 초기화해 두는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 이벤트
- **근거:** CMSE가 켜진 직후와 리셋 직후의 CMB 내용은 정의되지 않는다
- **검증:** 검사: 드라이버가 CMB를 할당할 때 내용을 채운 뒤에만 주소를 넘기는지 확인한다
- **출처:** S4.7-03

**계약 없음 (증명 대상 아님):** 메모리 영역마다 달라지는 사용 이력이어서 단계별 값으로 나타낼 수 없다. 완료 큐의 경우는 NVME-MEM-030이 계약으로 다룬다

### NVME-MEM-030 CMB 안의 완료 큐 초기화

**When** 완료 큐를 CMB에 생성하면, 호스트는 큐 메모리의 Phase Tag를 모두 초기화한 상태여야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** 남아 있던 값이 새 완료 항목으로 잘못 읽힐 수 있다
- **검증:** 시험: CMB를 1로 채운 뒤 완료 큐를 만들어도 완료가 없을 때 새 항목으로 인식하지 않는다
- **출처:** S4.7-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'CreateIOCQ' and QueueInCmb` | `Q.PhaseReady` | 조건부 증명 |

### NVME-MEM-031 CMB 접근 방식 지원

**Where** CMB를 지원하는 경우, 컨트롤러는 최대 페이로드 크기까지의 묶음 전송, 바이트 단위 활성화, 임의의 바이트 정렬을 모두 지원해야 한다

- **분류:** 인터페이스 · 필수 · EARS 선택 기능
- **근거:** 호스트는 CMB를 일반 메모리처럼 접근한다
- **검증:** 시험: 1바이트부터 최대 페이로드까지의 크기와 0~7바이트 어긋난 주소의 모든 조합에서 쓴 값이 읽힌다
- **출처:** S4.7-11

**계약 없음 (증명 대상 아님):** PCI Express 전송 계층의 성질이며 이 모델은 개별 전송을 다루지 않는다

### NVME-MEM-032 Doorbell 이전의 CMB 쓰기 완료

**When** 제출 큐 Tail Doorbell을 쓰면, 호스트는 명령에 필요한 CMB 쓰기를 모두 보낸 상태여야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** 컨트롤러는 Doorbell을 본 뒤 바로 명령과 데이터를 읽는다
- **검증:** 시험: 버스 기록에서 명령과 데이터의 CMB 쓰기가 항상 Doorbell 쓰기보다 앞선다
- **출처:** S4.7-12

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RegSubmits` | `Host.CmbWritesSent` | 증명됨 |

### NVME-MEM-033 Doorbell 쓰기의 순서 보장

**When** 제출 큐 Tail Doorbell을 쓰면, 호스트는 쓰기 요청의 Relaxed Ordering 비트를 0으로 두어야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** 이 비트가 1이면 Doorbell이 앞선 CMB 쓰기를 앞지를 수 있다
- **검증:** 시험: 버스 기록에서 모든 Doorbell 쓰기의 Relaxed Ordering 비트가 0이다
- **출처:** S4.7-13

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RegSubmits` | `not Db.RelaxedOrdering` | 증명됨 |

### NVME-MEM-034 PMR 레지스터의 0 값

**Where** PMR을 지원하지 않는 경우, 컨트롤러는 PMRCAP, PMRCTL, PMRSTS를 0h로 보여야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 호스트가 없는 기능을 켜려고 하지 않게 한다
- **검증:** 시험: PMR이 없는 장치에서 세 레지스터를 읽으면 0h이다
- **출처:** S3.1.18-01, S3.1.19-01, S3.1.20-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not Impl.PMR` | `PMRCAP.Read == 'Zero' and PMRCTL.Read == 'Zero' and PMRSTS.Read == 'Zero'` | 증명됨 |

### NVME-MEM-035 PMR 주소 참조 지원 표시

컨트롤러는 호스트가 준 주소로 PMR을 참조하는 기능이 있으면 `PMRCAP.CMSS`를 1로 없으면 0으로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 상시
- **근거:** 이 비트가 1이면 PMRMSCL과 PMRMSCU를 쓸 수 있다
- **검증:** 검사: 설계 문서의 기능 목록과 CMSS 값이 일치한다
- **출처:** S3.1.18-02, S3.1.18-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `PMRCAP.CMSS == Impl.PmrHostAddr` | 증명됨 |

### NVME-MEM-036 PMR 준비 상태 대기 시간

**When** `PMRSTS.NRDY`의 전환을 더 기다리지 않기로 하면, 호스트는 `PMRCTL.EN`을 바꾼 뒤 PMRTO와 PMRTU가 정한 시간 이상을 기다린 상태로 두는 것이 권고된다

- **분류:** 성능 · 권고 · EARS 이벤트
- **근거:** PMR의 내용을 저장하거나 복원하는 데 시간이 걸린다
- **검증:** 시험: PMRTU가 분 단위이고 PMRTO가 2인 장치에서 119초에는 실패로 처리하지 않고 120초부터 처리한다
- **출처:** S3.1.18-04, S4.8-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Host.PmrGivesUp` | `T.SincePmrEn >= PmrTimeout` | 증명됨 |

### NVME-MEM-037 PMR 쓰기 장벽 방식

**Where** PMR을 지원하는 경우, 컨트롤러는 쓰기 완료를 보장하는 방식(PMRWBM)을 하나 이상 지원한다고 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 방식이 없으면 호스트가 PMR 쓰기의 영속을 확인할 수 없다
- **검증:** 시험: PMR이 있는 장치에서 PMRWBM의 비트 0과 1 중 하나 이상이 1이다
- **출처:** S3.1.18-05, S4.8-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.PMR` | `PMRCAP.WBM_MemRead or PMRCAP.WBM_StsRead` | 증명됨 |

### NVME-MEM-038 PMRSTS 읽기에 의한 쓰기 장벽

**While** `PMRCAP.WBM_StsRead`가 1인 동안, **When** 호스트의 PMRSTS 읽기를 완료하면, 컨트롤러는 그 이전의 모든 PMR 쓰기를 완료하고 영속시킨 상태여야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 호스트는 이 읽기의 완료를 영속의 증거로 사용한다
- **검증:** 시험: 쓰기와 PMRSTS 읽기 직후 전원을 끊는 시험을 1000회 반복해도 쓴 값이 모두 남아 있다
- **출처:** S3.1.18-06

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `PMRCAP.WBM_StsRead and Reg.Access == 'Read' and Reg.Name == 'PMRSTS'` | `PMR.PriorPersistent` | 증명됨 |

### NVME-MEM-039 호스트가 보내는 데이터의 PMR 배치

**While** `PMRCAP.WDS`가 0인 동안, **When** 호스트에서 컨트롤러로 데이터를 보내는 명령을 제출하면, 호스트는 그 데이터와 메타데이터를 PMR에 두지 않아야 한다

- **분류:** 인터페이스 · 필수 · EARS 복합
- **근거:** 컨트롤러가 PMR에서 쓰기 데이터를 가져오는 기능을 지원하지 않는다
- **검증:** 시험: WDS가 0인 장치에서 쓰기 명령의 데이터 주소가 PMR 범위 밖이다
- **출처:** S3.1.18-07

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not PMRCAP.WDS and cmd.Xfer == 'ToCtrl'` | `not DataInPmr` | 조건부 증명 |

### NVME-MEM-040 호스트가 받는 데이터의 PMR 배치

**While** `PMRCAP.RDS`가 0인 동안, **When** 컨트롤러에서 호스트로 데이터를 보내는 명령을 제출하면, 호스트는 그 데이터와 메타데이터를 받을 버퍼를 PMR에 두지 않아야 한다

- **분류:** 인터페이스 · 필수 · EARS 복합
- **근거:** 컨트롤러가 PMR에 읽기 데이터를 쓰는 기능을 지원하지 않는다
- **검증:** 시험: RDS가 0인 장치에서 읽기 명령의 데이터 주소가 PMR 범위 밖이다
- **출처:** S3.1.18-09

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not PMRCAP.RDS and cmd.Xfer == 'FromCtrl'` | `not DataInPmr` | 조건부 증명 |

### NVME-MEM-041 PMR 데이터 지원 비트의 전제

**If** `PMRCAP.CMSS`가 0이면, 컨트롤러는 `PMRCAP.WDS`와 `PMRCAP.RDS`를 0으로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 이상 상황
- **근거:** 주소로 PMR을 참조할 수 없으면 명령 데이터를 PMR에 둘 수 없다
- **검증:** 시험: CMSS가 0인 장치에서 두 비트가 모두 0이다
- **출처:** S3.1.18-08, S3.1.18-10

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not PMRCAP.CMSS` | `not PMRCAP.WDS and not PMRCAP.RDS` | 증명됨 |

### NVME-MEM-042 PMR 비활성화 완료 표시

**While** `PMRCTL.EN`이 0인 동안, **When** PMR을 다시 활성화할 준비가 끝나면, 컨트롤러는 `PMRSTS.NRDY`를 1로 설정해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 호스트는 이 비트로 내용 저장이 끝났음을 안다
- **검증:** 시험: EN을 지운 뒤 PMRTO 안에 NRDY가 1이 되고 다시 켠 뒤 내용이 그대로이다
- **출처:** S3.1.19-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.PMR and not PMRCTL.EN and PMR.Settled` | `PMRSTS.NRDY` | 조건부 증명 |

### NVME-MEM-043 PMR 활성화 완료 표시

**While** `PMRCTL.EN`이 1이고 진행 중이거나 실패한 Sanitize 작업이 없는 동안, **When** PMR이 읽기와 쓰기를 처리할 준비가 끝나면, 컨트롤러는 `PMRSTS.NRDY`를 0으로 지워야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 호스트는 이 비트가 0일 때만 PMR에 쓴 내용이 반영된다고 믿을 수 있다. Sanitize가 진행 중이거나 실패한 동안에는 8.15.1절이 PMR 활성화를 막는다
- **검증:** 시험: EN을 켠 뒤 NRDY가 0이 된 직후 쓴 값이 전원 순환 뒤에도 읽힌다
- **출처:** X4.8-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.PMR and PMRCTL.EN and PMR.Settled and pre(San.State) == 'Idle'` | `not PMRSTS.NRDY` | 조건부 증명 |

### NVME-MEM-044 PMR 시작 주소 오류 표시

컨트롤러는 `PMRCAP.CMSS`와 `PMRMSC.CMSE`가 1이고 `PMRMSC.CBA`에서 시작하는 PMR 범위의 끝이 2의 64제곱을 넘거나 켜져 있는 CMB 범위와 겹치면 `PMRSTS.CBAI`를 1로 아니면 0으로 두어야 한다

- **분류:** 데이터 · 필수 · EARS 상시
- **근거:** 호스트가 메모리 공간이 켜지지 않은 이유를 알 수 있다
- **검증:** 시험: 겹친 주소에서는 CBAI가 1이고 유효한 주소와 CMSE가 0인 상태에서는 0이다
- **출처:** S3.1.20-02, S3.1.20-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `PMRSTS.CBAI == (PMRCAP.CMSS and PMRMSC.CMSE and not PmrBaseValid)` | 증명됨 |

### NVME-MEM-045 겹치지 않는 PMR 읽기의 앞지르기

**While** `PMREBS.RBB`가 1인 동안, **When** 호스트가 탄력 버퍼의 쓰기와 겹치지 않는 PMR 주소를 읽으면, 컨트롤러는 그 읽기를 버퍼에 남은 쓰기보다 먼저 처리해야 한다

- **분류:** 성능 · 필수 · EARS 복합
- **근거:** 호스트는 이 비트를 보고 읽기 지연이 버퍼 크기에 좌우되지 않는다고 기대한다
- **검증:** 시험: 버퍼를 가득 채운 상태에서 겹치지 않는 읽기의 지연이 빈 버퍼일 때의 2배 이내이다
- **출처:** S3.1.21-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `PMREBS.RBB and PMR.HostReads and not PMR.ReadHitsBuffer` | `PMR.ReadBypasses` | 증명됨 |

### NVME-MEM-046 PMR 메모리 공간 제어 레지스터의 구현

**Where** `PMRCAP.CMSS`가 1인 경우, 컨트롤러는 PMRMSCL과 PMRMSCU 레지스터를 구현해야 한다

- **분류:** 기능 · 필수 · EARS 선택 기능
- **근거:** 호스트는 이 두 레지스터로만 PMR 주소 범위를 설정한다
- **검증:** 시험: CMSS가 1인 장치에서 두 레지스터에 쓴 값이 다시 읽힌다
- **출처:** S3.1.23-01, S3.1.24-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `PMRCAP.CMSS` | `Impl.RegPMRMSCL and Impl.RegPMRMSCU` | 증명됨 |

### NVME-MEM-047 PMR 메모리 공간 제어 레지스터의 접근 폭

**When** PMRMSCL이나 PMRMSCU에 접근하면, 호스트는 정렬된 32비트 폭으로 접근해야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** 두 레지스터는 64비트 주소를 나누어 담는 별개의 32비트 레지스터이다
- **검증:** 시험: 두 레지스터를 향한 모든 접근의 폭이 4바이트이고 주소가 4의 배수이다
- **출처:** S3.1.23-02, S3.1.24-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Reg.Name in {'PMRMSCL','PMRMSCU'}` | `Reg.Width == 4 and Reg.Offset % 4 == 0` | 증명됨 |

### NVME-MEM-048 Controller Reset에서 PMR 주소 설정 유지

**When** Controller Reset이 일어나면, 컨트롤러는 `PMRMSC.CMSE`와 `PMRMSC.CBA`를 그대로 유지해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 리셋 때문에 PMR 참조가 끊기지 않게 한다
- **검증:** 시험: Controller Reset 전후에 두 레지스터를 읽은 값이 같다
- **출처:** S3.1.23-03, S3.1.24-03, X7.3.2-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CtrlReset` | `stable(PMRMSC.CMSE) and stable(PMRMSC.CBA)` | 증명됨 |

### NVME-MEM-049 그 밖의 리셋에서 PMR 주소 설정 초기화

**When** NVM Subsystem Reset, Conventional Reset, Function Level Reset 중 하나가 일어나면, 컨트롤러는 `PMRMSC.CMSE`와 `PMRMSC.CBA`를 0으로 초기화해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 7.3.2절은 Controller Reset만 예외로 두고 나머지 리셋에서는 모든 레지스터를 초기화한다
- **검증:** 시험: 세 리셋 각각의 직후에 두 레지스터를 읽으면 0h이다
- **출처:** X7.3.2-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Rst.Ext != 'None'` | `not PMRMSC.CMSE and PMRMSC.CBA == 0` | 증명됨 |

### NVME-MEM-050 PMR 주소 설정 쓰기의 반영

**When** 호스트가 PMRMSCL이나 PMRMSCU를 쓰면, 컨트롤러는 `PMRMSC.CBA`와 PMRMSCL의 CMSE 비트를 쓴 값으로 바꾸어야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 두 필드는 읽고 쓰는(RW) 필드로 정의되어 있다
- **검증:** 시험: 두 레지스터에 쓴 값이 그대로 읽히고 PMRMSCU 쓰기는 CMSE를 바꾸지 않는다
- **출처:** X3.1.23-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Reg.Access == 'Write' and Reg.Name in {'PMRMSCL','PMRMSCU'}` | `PMRMSC.CBA == WPMRMSC.CBA` | 증명됨 |
| C2 | `Reg.Access == 'Write' and Reg.Name == 'PMRMSCL'` | `PMRMSC.CMSE == WPMRMSC.CMSE` | 증명됨 |

### NVME-MEM-051 PMR 메모리 공간의 활성화 조건

컨트롤러는 `PMRCAP.CMSS`와 `PMRMSC.CMSE`가 1이며 `PMRMSC.CBA`에서 시작하는 PMR 범위의 끝이 2의 64제곱 이하이고 켜져 있는 CMB 범위와 겹치지 않으면 `PMR.SpaceOn`을 참으로 아니면 거짓으로 두어야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 주소 공간을 벗어나거나 CMB와 겹친 범위를 켜면 접근이 어느 메모리로 가는지 정해지지 않는다
- **검증:** 시험: 범위 끝이 정확히 2^64인 주소는 활성화되고 CMB와 겹친 주소는 활성화되지 않는다
- **출처:** S3.1.23-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `PMR.SpaceOn == (PMRCAP.CMSS and PMRMSC.CMSE and PmrBaseValid)` | 증명됨 |

### NVME-MEM-052 PMR 주소 범위의 참조

**While** `PMR.SpaceOn`이 참인 동안, **When** 호스트가 준 주소가 PMR의 컨트롤러 주소 범위 안에 있으면, 컨트롤러는 그 주소로 하는 접근을 PMR로 보내야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 호스트가 PMR에 둔 데이터를 컨트롤러가 찾는 방법이다
- **검증:** 시험: 범위의 첫 바이트와 마지막 바이트를 가리킨 전송이 PMR 내용을 바꾼다
- **출처:** S3.1.23-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `PMR.SpaceOn and AddrInPmr` | `Addr.Target == 'PMR'` | 증명됨 |

### NVME-MEM-053 비활성 PMR의 참조 금지

**While** `PMR.SpaceOn`이 거짓인 동안, 컨트롤러는 호스트가 준 주소로 하는 접근을 PMR이 아닌 메모리로 보내야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 호스트 메모리로 갈 데이터가 PMR로 잘못 들어가면 안 된다
- **검증:** 시험: CMSE가 0일 때 같은 주소를 가리킨 전송이 호스트 메모리에 나타나고 PMR은 바뀌지 않는다
- **출처:** S3.1.23-06, S3.1.23-07

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not PMR.SpaceOn` | `Addr.Target != 'PMR'` | 증명됨 |

### NVME-MEM-054 데이터의 PMR 나누어 두기 금지

**When** 명령을 제출하면, 호스트는 그 명령의 데이터와 메타데이터를 전부 PMR 안에 두거나 전부 밖에 두어야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** 컨트롤러가 전송 중간에 메모리 종류를 바꾸는 것을 지원할 의무가 없다
- **검증:** 시험: 명령 하나의 모든 데이터 버퍼가 PMR 범위의 같은 쪽에 있다
- **출처:** S4.8-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op != 'None'` | `cmd.DataPlace != 'PmrMixed'` | 조건부 증명 |

### NVME-MEM-055 PMR 이상 알림을 받은 뒤의 판단

**When** PMR 상태 이상을 알리는 비동기 이벤트를 받으면, 호스트는 정상 상태를 마지막으로 확인한 이후의 모든 PMR 접근이 영향을 받았다고 보는 것이 권고된다

- **분류:** 신뢰성 · 권고 · EARS 이벤트
- **근거:** 이벤트는 실제 상태 변화보다 얼마든지 늦게 보고될 수 있다
- **검증:** 검사: 드라이버가 마지막 정상 확인 시점 이후의 기록을 모두 재검증 대상으로 표시함을 확인한다
- **출처:** S4.8-04

**계약 없음 (증명 대상 아님):** 과거 접근 전체에 대한 호스트의 판단을 요구하므로 한 단계의 값으로 나타낼 수 없다

## 증명된 성질

| ID | 성질 | 식 | 판정 |
|---|---|---|---|
| NVME-MEM-P1 | CMB와 PMR의 메모리 공간이 함께 활성화되면 두 주소 범위는 겹치지 않는다 | `implies(CMB.SpaceOn and PMR.SpaceOn, RangesDisjoint)` | 증명됨 (1단계 귀납) |
| NVME-MEM-P2 | CMB 시작 주소 오류 표시와 메모리 공간 활성화는 동시에 참일 수 없다 | `not (CMB.SpaceOn and CMBSTS.CBAI)` | 증명됨 (1단계 귀납) |

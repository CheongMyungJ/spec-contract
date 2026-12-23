<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# NVME-SEC Security Send와 Receive 그리고 Get LBA Status

보안 프로토콜 명령의 거부 조건과 복구할 수 없는 LBA를 돌려주는 방법을 정합니다 (5.25~5.27절).

상태: active · 요구사항 22개 · 계약이 있는 요구사항 22개

## 요구사항

### NVME-SEC-001 지원하지 않는 보안 프로토콜의 Security Receive

**If** Security Receive 명령이 컨트롤러가 지원하지 않는 보안 프로토콜을 지정하면, 컨트롤러는 명령을 `InvalidField` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 해석할 수 없는 프로토콜의 응답을 돌려주면 호스트가 잘못된 보안 상태를 믿게 된다
- **검증:** 시험: 보안 프로토콜 00h의 응답에 없는 SECP 값마다 Security Receive가 0h/02h로 끝난다
- **출처:** S5.25-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'SecReceive' and not Sec.CmdSupported` | `cqe.status`로 `InvalidField` 보고 | 조건부 증명 |

### NVME-SEC-002 예약된 보안 프로토콜의 Security Send

**If** Security Send 명령이 SPC-4가 예약한 보안 프로토콜 값을 지정하면, 컨트롤러는 명령을 `InvalidField` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 예약된 값은 나중에 다른 뜻으로 쓰일 수 있다
- **검증:** 시험: SPC-4에서 예약된 SECP 값으로 보낸 Security Send가 0h/02h로 끝난다
- **출처:** S5.25-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'SecSend' and cmd.SECP == 'Reserved'` | `cqe.status`로 `InvalidField` 보고 | 조건부 증명 |

### NVME-SEC-003 지원하는 보안 프로토콜의 조회

**When** 보안 프로토콜 00h와 SP Specific 0000h를 지정한 Security Receive 명령이 성공하면, 컨트롤러는 할당 길이가 목록 전체를 담으면 지원하는 보안 프로토콜을 빠짐없이 돌려주고 지원하지 않는 보안 프로토콜은 어느 경우에도 돌려주지 않아야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 호스트가 다른 보안 명령을 보내기 전에 사용할 프로토콜을 고르는 근거이다
- **검증:** 시험: 응답에 있는 프로토콜은 모두 Security Receive에서 0h/02h로 거부되지 않고 응답에 없는 프로토콜은 모두 0h/02h로 거부된다. Security Send를 먼저 보내지 않아도 응답한다
- **출처:** S5.25-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'SecReceive' and cmd.SECP == 'Discovery' and cmd.SPSP == 0 and Done and Sec.ObsSupported and cmd.AlFitsList` | `Sec.ObsListed` | 증명됨 |
| C2 | `cmd.op == 'SecReceive' and cmd.SECP == 'Discovery' and cmd.SPSP == 0 and Done and not Sec.ObsSupported` | `not Sec.ObsListed` | 증명됨 |

### NVME-SEC-004 Write Uncorrectable로 기록된 LBA의 보고

**When** 정의된 동작을 요청한 Get LBA Status 명령이 성공하면, 컨트롤러는 지정한 범위 가운데 응답이 다룬 부분에서 마지막으로 Write Uncorrectable로 기록된 모든 LBA를 LBA Status Descriptor에 포함해야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 이런 LBA를 읽으면 복구할 수 없는 읽기 오류가 나므로 호스트가 다시 채워야 한다
- **검증:** 시험: 블록 100과 200에 Write Uncorrectable을 한 뒤 전체 범위를 조회하면 ATYPE이 10h일 때와 11h일 때 모두 두 블록을 포함하는 서술자가 있다. MNDW가 서술자 하나 분량이면 블록 100의 서술자만 돌아온다
- **출처:** S5.27-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `GlsDone and GlsCovers and LbaInRange and Lba.LastWriteUnc` | `Gls.Listed` | 증명됨 |

### NVME-SEC-005 스캔 동작이 돌려주는 LBA

**When** `cmd.ATYPE`이 10h인 Get LBA Status 명령이 성공하면, 컨트롤러는 대상 네임스페이스의 지정한 범위 가운데 응답이 다룬 부분에서 추적 목록의 LBA와 스캔으로 찾은 LBA를 성공적으로 다시 기록된 뒤 새로 발견되지 않은 것만 빼고 모두 LBA Status Descriptor에 포함해야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 부품 고장처럼 아직 추적 목록에 없는 손상까지 한 번에 알아야 호스트가 데이터를 복구할 수 있다
- **검증:** 시험: 오류 주입으로 다이 하나를 고장 내고 조회하면 그 다이에 저장된 범위 안의 LBA와 이미 추적 목록에 있던 LBA가 모두 서술자에 들어 있다
- **출처:** S5.27-01, S5.27-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `GlsDone and cmd.ATYPE == 'Scan' and GlsCovers and LbaInRange and not LbaStale and Lba.PuKind in {'Tracked','Untracked'}` | `Gls.Listed` | 증명됨 |

### NVME-SEC-006 추적 목록만 조회하는 동작이 돌려주는 LBA

**When** `cmd.ATYPE`이 11h인 Get LBA Status 명령이 성공하면, 컨트롤러는 대상 네임스페이스의 지정한 범위 가운데 응답이 다룬 부분에서 추적 목록의 LBA를 성공적으로 다시 기록된 뒤 새로 발견되지 않은 것만 빼고 모두 LBA Status Descriptor에 포함해야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 호스트가 오래 기다리지 않고 이미 알려진 손상을 확인할 수 있다
- **검증:** 시험: 읽기 오류로 추적 목록에 오른 LBA 3개가 모두 서술자에 들어 있다
- **출처:** S5.27-07, S5.27-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `GlsDone and cmd.ATYPE == 'TrackedOnly' and GlsCovers and LbaInRange and not LbaStale and Lba.PuKind == 'Tracked'` | `Gls.Listed` | 증명됨 |

### NVME-SEC-007 추적 목록 조회의 스캔 금지

**When** `cmd.ATYPE`이 11h인 Get LBA Status 명령을 처리하면, 컨트롤러는 포그라운드 스캔을 하지 않고 스캔으로만 찾을 수 있는 LBA는 돌려주지 않아야 한다

- **분류:** 성능 · 필수 · EARS 이벤트
- **근거:** 이 동작은 큰 지연 없이 끝날 것을 기대하고 고르는 동작이다
- **검증:** 시험: 다이 하나를 고장 낸 직후 11h로 조회하면 아직 추적 목록에 없는 LBA가 서술자에 없고 스캔 동작이 추적 기록에 나타나지 않는다
- **출처:** S5.27-07

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'GetLbaStatus' and cmd.ATYPE == 'TrackedOnly'` | `not Gls.Scans` | 증명됨 |
| C2 | `GlsDone and cmd.ATYPE == 'TrackedOnly' and Lba.PuKind == 'Untracked' and not Lba.LastWriteUnc` | `not Gls.Listed` | 증명됨 |

### NVME-SEC-008 다시 기록된 LBA의 내부 목록 제거

**When** 정의된 동작을 요청한 Get LBA Status 명령이 성공하면, 컨트롤러는 지정한 범위에서 이 명령을 처리하기 전에 성공적으로 다시 기록된 LBA를 추적 목록을 비롯한 내부 자료 구조에서 제거해야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 이미 고친 블록이 목록에 쌓이면 새 손상을 알아보기 어렵다
- **검증:** 시험: 추적 목록에 있던 LBA에 Write를 성공한 뒤 10h와 11h로 각각 조회하고 다시 조회해도 그 LBA가 나오지 않는다
- **출처:** S5.27-05, S5.27-07

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `GlsDone and LbaInRange and LbaStale` | `not Gls.KeepsStale` | 증명됨 |

### NVME-SEC-009 다시 기록된 LBA의 보고 제외

**If** 이 명령을 처리하기 전에 성공적으로 다시 기록된 LBA가 내부 자료 구조에서 제거된 뒤 새로 발견되지 않았으면, 컨트롤러는 정의된 동작을 요청한 Get LBA Status 명령이 돌려주는 어떤 서술자에도 그 LBA를 포함하지 않아야 한다

- **분류:** 데이터 · 필수 · EARS 이상 상황
- **근거:** 이미 고친 블록을 다시 고치라고 알리면 호스트가 데이터를 덮어쓸 수 있다
- **검증:** 시험: 추적 목록에 있던 LBA에 Write를 성공한 뒤 조회한 서술자에 그 LBA가 없다. 다시 기록한 뒤 새 읽기 오류가 난 LBA는 서술자에 있어도 된다
- **출처:** S5.27-06, S5.27-07

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `GlsDone and LbaInRange and LbaStale` | `not Gls.Listed` | 증명됨 |

### NVME-SEC-010 Write Uncorrectable 범위의 표시 비트

**When** Get LBA Status가 돌려준 서술자의 범위가 Write Uncorrectable로 기록된 LBA를 나타내면, 컨트롤러는 그 서술자의 Status 비트 1을 1로 설정하는 것이 권고된다

- **분류:** 데이터 · 권고 · EARS 이벤트
- **근거:** 호스트가 스스로 표시한 블록과 매체 손상을 구분할 수 있다
- **검증:** 시험: Write Uncorrectable로 기록한 범위의 서술자는 Status 비트 1이 1이다
- **출처:** S5.27-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `GlsDone and DscOut and Dsc.CoversUnc` | `Dsc.Status_Unc` | 증명됨 |

### NVME-SEC-011 조회 범위의 적용

**When** 정의된 동작을 요청한 Get LBA Status 명령이 서술자를 돌려주면, 컨트롤러는 서술자의 범위를 `cmd.SLBA`에서 시작해 `cmd.RL`개까지로 한정하고 `cmd.RL`이 0이면 네임스페이스의 마지막 LBA까지로 한정해야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 요청하지 않은 범위의 결과가 섞이면 호스트가 나누어 조회한 결과를 합칠 수 없다
- **검증:** 시험: 블록 0과 10과 20이 대상일 때 SLBA 5와 RL 10으로 조회하면 블록 10만 나온다. SLBA 5와 RL 0으로 조회하면 블록 10과 20이 나온다
- **출처:** S5.27-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `GlsDone and DscOut and cmd.RL > 0` | `cmd.SLBA <= Dsc.DSLBA and Dsc.DSLBA + Dsc.NLB < cmd.SLBA + cmd.RL` | 증명됨 |
| C2 | `GlsDone and DscOut and cmd.RL == 0` | `cmd.SLBA <= Dsc.DSLBA and Dsc.DSLBA + Dsc.NLB < IDNS.NSZE` | 증명됨 |

### NVME-SEC-012 남은 항목이 없음을 알리는 완료 조건

**When** 정의된 동작을 요청한 Get LBA Status 명령이 성공하면, 컨트롤러는 지정한 범위에 돌려줄 LBA Status Descriptor가 남지 않았으면 완료 조건을 2h로 남았으면 2h가 아닌 값으로 돌려주어야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 호스트는 이 값으로 범위를 이어서 조회할지 정한다
- **검증:** 시험: 대상 LBA가 없는 범위와 모두 돌려준 범위에서 CMPC가 2h이다. 서술자 10개가 필요한 범위를 MNDW가 서술자 4개 분량인 명령으로 조회하면 CMPC가 2h가 아니다
- **출처:** S5.27-08, S5.27-07

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `GlsDone` | `(Gls.CMPC == 'RangeDone') == (Gls.Left == 0)` | 증명됨 |

### NVME-SEC-013 이어진 LBA의 묶음 보고

**When** 정의된 동작을 요청한 Get LBA Status 명령이 서술자를 돌려주면, 컨트롤러는 시작 LBA부터 같은 상태로 이어지는 보고 대상 LBA를 모두 묶은 수를 서술자의 논리 블록 수로 돌려주는 것이 권고된다

- **분류:** 데이터 · 권고 · EARS 이벤트
- **근거:** 작게 나누면 같은 정보를 받는 데 더 많은 명령이 필요하다
- **검증:** 시험: 블록 100부터 199까지 연속으로 대상이면 서술자 하나의 DSLBA가 100이고 NLB가 63h이다
- **출처:** S5.27-09

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `GlsDone and DscOut` | `Dsc.NLB + 1 == Dsc.MaxRun` | 증명됨 |

### NVME-SEC-014 첫 서술자의 시작 LBA

**When** 정의된 동작을 요청한 Get LBA Status 명령이 첫 서술자를 돌려주면, 컨트롤러는 시작 LBA를 `cmd.SLBA` 이상인 보고 대상 LBA 가운데 가장 작은 번호로 설정해야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 호스트는 첫 서술자보다 앞에는 대상이 없다고 믿고 범위를 이어 간다
- **검증:** 시험: 블록 10과 20이 대상일 때 SLBA 0으로 조회한 첫 서술자의 DSLBA가 10이고 SLBA 10이면 10이고 SLBA 11이면 20이다
- **출처:** S5.27-10

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `GlsDone and DscOut and Dsc.Index == 0` | `cmd.SLBA <= Dsc.DSLBA` | 증명됨 |
| C2 | `GlsDone and DscOut and Dsc.Index == 0 and LbaReportable` | `Dsc.DSLBA <= Lba.Addr` | 증명됨 |
| C3 | `GlsDone and DscOut and Dsc.Index == 0 and not LbaReportable` | `Dsc.DSLBA != Lba.Addr` | 증명됨 |

### NVME-SEC-015 다음 서술자의 시작 LBA

**When** 정의된 동작을 요청한 Get LBA Status 명령이 두 번째 이후의 서술자를 돌려주면, 컨트롤러는 시작 LBA를 바로 앞 서술자의 시작 LBA와 논리 블록 수 필드의 합보다 큰 보고 대상 LBA 가운데 가장 작은 번호로 설정해야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 서술자가 겹치거나 대상을 건너뛰면 호스트가 손상된 범위를 잘못 계산한다
- **검증:** 시험: 블록 10~12와 20이 대상이면 두 번째 서술자의 DSLBA가 20이다. 블록 10~12를 앞 서술자가 10과 1h로 나타냈으면 다음 DSLBA가 12이다
- **출처:** S5.27-11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `GlsDone and DscOut and Dsc.Index > 0` | `Dsc.DSLBA > Dsc.PrevDSLBA + Dsc.PrevNLB` | 증명됨 |
| C2 | `GlsDone and DscOut and Dsc.Index > 0 and LbaReportable and Lba.Addr > Dsc.PrevDSLBA + Dsc.PrevNLB` | `Dsc.DSLBA <= Lba.Addr` | 증명됨 |
| C3 | `GlsDone and DscOut and Dsc.Index > 0 and not LbaReportable` | `Dsc.DSLBA != Lba.Addr` | 증명됨 |

### NVME-SEC-016 MNDW를 넘지 않는 응답

**When** Get LBA Status 명령을 처리하면, 컨트롤러는 데이터 버퍼로 전송하는 양을 `cmd.MNDW`보다 하나 많은 dword 수 이하로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** 호스트가 마련한 버퍼를 넘어 쓰면 다른 메모리가 손상된다
- **검증:** 시험: 서술자 100개가 필요한 범위를 MNDW 9h로 조회하면 40바이트까지만 쓰이고 그 뒤의 메모리가 그대로이다
- **출처:** X5.27-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'GetLbaStatus'` | `Gls.SentDwords <= cmd.MNDW + 1` | 증명됨 |

### NVME-SEC-017 돌려준 서술자의 수

**When** 정의된 동작을 요청한 Get LBA Status 명령이 성공하면, 컨트롤러는 NLSD 필드를 실제로 돌려준 LBA Status Descriptor의 수와 같게 해야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 호스트는 이 필드만 보고 버퍼에서 유효한 서술자의 끝을 안다
- **검증:** 시험: 대상 블록이 0개와 1개와 10개인 범위에서 NLSD가 0과 1과 10이고 버퍼에 쓰인 서술자의 수와 같다
- **출처:** X5.27-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `GlsDone` | `Gls.NLSD == Gls.Returned` | 증명됨 |

### NVME-SEC-018 서술자를 남길 수 있는 조건

**If** 정의된 동작을 요청한 Get LBA Status 명령이 지정한 범위의 서술자를 다 돌려주지 않고 성공하면, 컨트롤러는 서술자를 하나 더 담으면 `cmd.MNDW`가 허용하는 양을 넘게 될 때까지 서술자를 돌려주어야 한다

- **분류:** 데이터 · 필수 · EARS 이상 상황
- **근거:** 이유 없이 빈 목록을 돌려주면 호스트가 손상된 블록을 끝내 알지 못한다
- **검증:** 시험: 서술자 10개가 필요한 범위를 MNDW가 11h(18 dword)인 명령으로 조회하면 서술자 4개가 돌아오고 10h(17 dword)이면 3개가 돌아온다
- **출처:** S5.27-01, S5.27-04, S5.27-07

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `GlsDone and Gls.Left > 0` | `GlsFull` | 증명됨 |

### NVME-SEC-019 전송량 한도로 끝났음을 알리는 완료 조건

**When** 정의된 동작을 요청한 Get LBA Status 명령이 성공하면, 컨트롤러는 완료 조건 1h를 `cmd.MNDW`가 허용하는 양에 서술자를 하나 더 담을 수 없어 끝난 경우에만 돌려주고 3h 이상의 예약된 값은 돌려주지 않아야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 호스트는 1h를 보면 버퍼를 늘리거나 범위를 이어서 다시 조회한다
- **검증:** 시험: 서술자 10개가 필요한 범위를 서술자 4개 분량으로 조회하면 CMPC가 0h나 1h이고 서술자 3개 분량의 자리가 남은 응답에서는 CMPC가 1h가 아니다
- **출처:** X5.27-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `GlsDone` | `Gls.CMPC != 'Reserved' and implies(Gls.CMPC == 'LimitHit', GlsFull)` | 증명됨 |

### NVME-SEC-020 읽기 오류 가능성의 표시 비트

**When** 정의된 동작을 요청한 Get LBA Status 명령이 서술자를 돌려주면, 컨트롤러는 그 범위의 LBA마다 읽기가 `UnrecoveredRead` 상태로 끝날 수 있음을 알아낸 경우에만 빠짐없이 Status 비트 0을 1로 설정해야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 호스트는 이 비트로 다른 복사본에서 되살릴 블록을 고른다
- **검증:** 시험: 읽기 오류를 주입한 블록의 서술자는 Status 비트 0이 1이고 이 비트가 0인 서술자의 LBA에는 컨트롤러가 기록해 둔 읽기 오류가 없다
- **출처:** X5.27-C

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `GlsDone and DscOut` | `Dsc.Status_Ure == Dsc.FoundUre` | 증명됨 |

### NVME-SEC-021 Write Uncorrectable 표시 비트의 거짓 표시 금지

**If** Get LBA Status가 돌려준 서술자의 범위가 Write Uncorrectable로 기록된 LBA를 나타내지 않으면, 컨트롤러는 그 서술자의 Status 비트 1을 0으로 두어야 한다

- **분류:** 데이터 · 필수 · EARS 이상 상황
- **근거:** 매체 손상을 호스트가 표시한 블록으로 오해하면 고장 난 부품을 놓친다
- **검증:** 시험: 읽기 오류만 주입하고 Write Uncorrectable을 보내지 않은 범위의 서술자는 Status 비트 1이 0이다
- **출처:** X5.27-C

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `GlsDone and DscOut and not Dsc.CoversUnc` | `not Dsc.Status_Unc` | 증명됨 |

### NVME-SEC-022 스캔으로 찾은 LBA의 처리

**When** `cmd.ATYPE`이 10h인 Get LBA Status 명령이 성공하면, 컨트롤러는 스캔으로 찾아 돌려준 LBA를 추적 목록에 넣거나 버릴 수 있다

- **분류:** 기능 · 허용 · EARS 이벤트
- **근거:** 추적 목록의 크기는 구현이 정하고 버린 LBA는 다시 스캔하여 찾을 수 있다
- **검증:** 검사: 10h로 조회한 직후 11h로 조회한 응답에 앞서 스캔으로 찾은 LBA가 있어도 없어도 규격 위반으로 판정하지 않는다
- **출처:** X5.27-D

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `GlsDone and cmd.ATYPE == 'Scan' and LbaInRange and Gls.Listed and Lba.PuKind == 'Untracked'` | `Gls.AddsTracked` 허용 | 증명됨 |
| C2 | `GlsDone and cmd.ATYPE == 'Scan' and LbaInRange and Gls.Listed and Lba.PuKind == 'Untracked'` | `not Gls.AddsTracked` 허용 | 증명됨 |

<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# NVME-ARB NVM Set과 결합 명령과 중재

NVM Set을 지원하는 구현의 의무, 두 명령을 묶어 하나처럼 실행하는 결합 명령의 규칙, 다음에 처리할 제출 큐를 고르는 중재 규칙을 정합니다 (4.9, 4.12, 4.13).

상태: active · 요구사항 18개 · 계약이 있는 요구사항 17개

## 요구사항

### NVME-ARB-001 네임스페이스와 NVM Set의 포함 관계

**Where** NVM Set을 지원하는 경우, NVM 서브시스템은 네임스페이스의 모든 논리 블록을 그 네임스페이스가 속한 NVM Set 하나에만 두어야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 한 네임스페이스가 여러 NVM Set에 걸치면 NVM Set 사이의 성능 격리가 깨진다
- **검증:** 분석: 설계의 할당 경로에서 네임스페이스에 배정되는 모든 매체 영역이 IDNS의 NVMSETID와 같은 NVM Set에서 나온다
- **출처:** S4.9-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.CTRATT_NvmSets` | `Blk.NvmSet == IDNS.NVMSETID` | 증명됨 |

### NVME-ARB-002 NVM Set 식별자 0h의 거부

**Where** NVM Set을 지원하는 경우, **If** NVM Set 식별자가 필요한 기능 명령이나 NVM Set별 예측 가능 지연 로그를 읽는 명령이 식별자를 0h로 지정하면, 컨트롤러는 명령을 `InvalidField` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 0h는 예약된 값이어서 어느 NVM Set을 뜻하는지 알 수 없다
- **검증:** 시험: NVMSETID가 0h인 Read Recovery Level 설정과 LSI가 0h인 로그 0Ah 읽기가 0h/02h로 끝난다
- **출처:** S4.9-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `NeedsNvmSet and cmd.NVMSETID == 0` | `cqe.status`로 `InvalidField` 보고 | 조건부 증명 |
| C2 | `IDC.CTRATT_NvmSets and cmd.op == 'GetLogPage' and cmd.LID == 'PredLatPerSet' and cmd.LSI == 0` | `cqe.status`로 `InvalidField` 보고 | 조건부 증명 |

### NVME-ARB-003 NVM Set 지원 기능의 묶음

**Where** NVM 서브시스템에 NVM Set이 있는 경우, NVM 서브시스템은 모든 컨트롤러가 NVM Set 지원을 `IDC.CTRATT_NvmSets`로 알리고 NVM Set 식별자를 쓰는 모든 명령에서 그 필드를 해석하며 Identify의 NVM Set List를 지원하게 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 선택 기능
- **근거:** 호스트가 어느 컨트롤러로 접속해도 같은 방법으로 NVM Set을 찾고 지정할 수 있어야 한다
- **검증:** 시험: 모든 컨트롤러에서 CTRATT 비트 2가 1이고 CNS 04h가 같은 목록을 돌려주며 Figure 136의 명령이 NVMSETID에 따라 다르게 동작한다
- **출처:** S4.9-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.NvmSetCount > 0` | `IDC.CTRATT_NvmSets and Impl.NvmSetIdInCmds and Impl.CnsNvmSetList` | 증명됨 |

### NVME-ARB-004 네임스페이스의 NVM Set 보고

**Where** NVM 서브시스템에 NVM Set이 있는 경우, NVM 서브시스템은 네임스페이스가 속한 NVM Set의 번호를 `IDNS.NVMSETID`에 0h가 아닌 값으로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 호스트가 네임스페이스마다 어느 NVM Set의 속성을 물려받았는지 알 수 있어야 한다
- **검증:** 시험: 모든 활성 네임스페이스의 NVMSETID가 NVM Set List에 있는 번호이다
- **출처:** S4.9-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.NvmSetCount > 0` | `IDNS.NVMSETID != 0` | 증명됨 |

### NVME-ARB-005 NVM Set의 Endurance Group 보고

**Where** NVM 서브시스템에 NVM Set이 있는 경우, NVM 서브시스템은 Endurance Group을 지원하고 NVM Set마다 연결된 Endurance Group의 번호를 0h가 아닌 값으로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 수명은 Endurance Group 단위로 관리되므로 NVM Set의 수명 정보를 찾을 연결이 필요하다
- **검증:** 시험: CTRATT 비트 4가 1이고 NVM Set List의 모든 항목에서 Endurance Group Identifier가 0h가 아니다
- **출처:** S4.9-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.NvmSetCount > 0` | `IDC.CTRATT_EndGroups and NVMSET.ENDGID != 0` | 증명됨 |

### NVME-ARB-006 결합 명령의 원자적 실행

**When** 결합 명령의 두 명령을 모두 실행하면, 컨트롤러는 다른 명령의 효과가 두 명령 사이에 끼어들지 않도록 첫 명령 바로 다음에 둘째 명령을 실행한 것과 같은 결과를 내야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** Compare가 확인한 값을 다른 호스트가 바꾸기 전에 Write가 반영되어야 잠금으로 쓸 수 있다
- **검증:** 시험: 호스트 두 대가 같은 블록에 Compare and Write로 값을 1씩 늘리는 시험을 10000회 하면 최종 값이 성공 횟수와 같다
- **출처:** S4.12-01, S4.12-02, S4.13-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Fuse.BothRun` | `Fuse.SeqSecond == Fuse.SeqFirst + 1` | 증명됨 |

### NVME-ARB-007 첫 명령이 실패한 결합 명령의 중단

**If** 바로 앞에서 처리한 결합 명령의 첫 명령이 오류 상태로 완료되었으면, 컨트롤러는 짝을 이루는 둘째 명령을 실행하지 않고 `FailedFused` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** Compare가 불일치로 끝났는데 Write가 실행되면 다른 호스트의 데이터를 덮어쓴다
- **검증:** 시험: 값이 다른 Compare and Write에서 Compare가 2h/85h로 끝나면 Write가 0h/09h로 끝나고 블록 내용이 바뀌지 않는다
- **출처:** S4.12-02, S4.12-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `FusedPair and pre(Failed)` | `cqe.status`로 `FailedFused` 보고 | 조건부 증명 |
| C2 | `FusedPair and pre(Failed)` | `not Fuse.SecondRuns` | 증명됨 |

### NVME-ARB-008 결합 명령의 같은 LBA 범위

**When** 논리 블록 범위를 쓰는 결합 명령을 제출하면, 호스트는 두 명령의 시작 논리 블록과 블록 수를 서로 같게 두어야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** 비교한 범위와 쓰는 범위가 다르면 원자적으로 보호할 대상이 정해지지 않는다
- **검증:** 시험: 호스트가 만든 모든 Compare and Write 쌍에서 SLBA와 NLB가 같다
- **출처:** S4.12-04, S7.2.5.2-03, S7.2.5.2-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IsFused and MediaAccess` | `cmd.SLBA == Fuse.PeerSLBA and cmd.NLB == Fuse.PeerNLB` | 조건부 증명 |

### NVME-ARB-009 LBA 범위가 다른 결합 명령의 거부

**If** 결합 명령의 시작 논리 블록이나 블록 수가 짝이 되는 명령과 다르면, 컨트롤러는 두 명령을 각각 `InvalidField` 상태로 중단하는 것이 권고된다

- **분류:** 기능 · 권고 · EARS 이상 상황
- **근거:** 하나만 실행하면 호스트가 기대한 비교 후 쓰기가 되지 않는다
- **검증:** 시험: Compare는 블록 0부터 8개이고 Write는 블록 0부터 16개인 쌍을 보내면 두 명령이 0h/02h로 끝나고 블록이 바뀌지 않는다
- **출처:** S4.12-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IsFused and MediaAccess and (cmd.SLBA != Fuse.PeerSLBA or cmd.NLB != Fuse.PeerNLB)` | `cqe.status`로 `InvalidField` 보고 | 조건부 증명 |

### NVME-ARB-010 결합 명령의 인접한 슬롯

**When** 결합 명령 한 쌍을 제출하면, 호스트는 같은 제출 큐에서 첫 명령 바로 다음 슬롯에 둘째 명령을 넣되 첫 명령이 마지막 슬롯에 있으면 둘째 명령을 0번 슬롯에 넣어야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** 컨트롤러는 바로 다음 슬롯의 명령만 짝으로 인정한다
- **검증:** 시험: 크기가 8인 큐의 7번 슬롯에 Compare를 넣은 쌍의 Write가 0번 슬롯에 있다
- **출처:** S4.12-05, S4.12-06

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Fuse.Submitted` | `Fuse.SecondSq == Fuse.FirstSq and Fuse.SecondSlot == (0 if Fuse.FirstSlot + 1 >= SQ.Slots else Fuse.FirstSlot + 1)` | 증명됨 |

### NVME-ARB-011 결합 명령의 한 번에 알리기

**When** 결합 명령 한 쌍을 제출하면, 호스트는 두 명령을 Tail Doorbell 쓰기 한 번으로 함께 알려야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** 첫 명령만 먼저 알리면 컨트롤러가 짝이 없는 결합 명령으로 보고 중단한다
- **검증:** 시험: 결합 명령이 있는 큐의 모든 Tail Doorbell 쓰기에서 새 Tail 바로 앞의 명령이 FUSE가 01b인 명령이 아니다
- **출처:** S4.12-07, S7.2.5.2-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Fuse.Submitted` | `Fuse.SecondDb == Fuse.FirstDb` | 증명됨 |

### NVME-ARB-012 결합 명령의 중단 요청

**If** 제출한 결합 명령을 중단하려 하면, 호스트는 두 명령 각각에 대해 Abort 명령을 따로 제출해야 한다

- **분류:** 인터페이스 · 필수 · EARS 이상 상황
- **근거:** Abort 명령 하나는 명령 식별자 하나만 지정한다
- **검증:** 시험: 결합 명령의 시간 초과를 일으키면 두 명령의 CID를 각각 지정한 Abort 명령 두 개가 관찰된다
- **출처:** S4.12-07

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Fuse.WantsAbort` | `Fuse.AbortsFirst >= 1 and Fuse.AbortsSecond >= 1` | 증명됨 |

### NVME-ARB-013 결합 명령의 완료 항목 수

**When** 결합 명령의 처리가 오류를 포함하여 모두 끝나면, 컨트롤러는 두 명령 각각에 대해 완료 큐 항목을 하나씩 게시한 상태여야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 호스트는 명령마다 식별자를 따로 회수하므로 하나라도 빠지면 식별자를 다시 쓰지 못한다
- **검증:** 시험: 성공한 Compare and Write와 Compare가 실패한 Compare and Write에서 모두 완료 항목이 명령마다 하나씩 두 개 게시된다
- **출처:** S4.12-07

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Fuse.Ended` | `Fuse.CqesFirst == 1 and Fuse.CqesSecond == 1` | 증명됨 |

### NVME-ARB-014 지원하지 않는 결합 명령의 거부

**If** `cmd.FUSE`가 `First`나 `Second`이고 요청한 결합 명령을 지원하지 않으면, 컨트롤러는 명령을 `InvalidField` 상태로 중단하는 것이 권고된다

- **분류:** 기능 · 권고 · EARS 이상 상황
- **근거:** 결합을 무시하고 하나씩 실행하면 호스트가 원자성을 잃은 사실을 모른다
- **검증:** 시험: FUSES 비트 0이 0인 장치의 Compare and Write와 1인 장치의 Read and Write 결합이 0h/02h로 끝난다
- **출처:** S4.12-08

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `FuseUnsupported` | `cqe.status`로 `InvalidField` 보고 | 조건부 증명 |

### NVME-ARB-015 한 번의 선택에서 시작하는 명령의 수

**While** 라운드 로빈이나 가중 라운드 로빈 중재를 사용하고 `FEAT.Arbitration_AB`가 7이 아닌 동안, 컨트롤러는 중재로 고른 제출 큐에서 2의 `FEAT.Arbitration_AB` 거듭제곱을 넘는 수의 명령을 시작하기 전에 중재를 다시 해야 한다

- **분류:** 성능 · 필수 · EARS 상태
- **근거:** 명령이 많이 쌓인 큐가 다른 큐의 처리를 오래 막지 않게 한다
- **검증:** 시험: AB가 2일 때 두 큐에 명령을 각각 64개 쌓으면 한 큐에서 연속으로 시작된 명령이 4개를 넘지 않는다
- **출처:** S4.13-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `FairArb and pre(FEAT.Arbitration_AB) != 7` | `Arb.Started <= pow2(pre(FEAT.Arbitration_AB))` | 증명됨 |

### NVME-ARB-016 Admin 큐를 포함한 라운드 로빈

**While** `Arb.Used`가 `RR`인 동안, 컨트롤러는 처리할 명령이 남아 있는 제출 큐가 다시 선택되기 전까지 Admin 제출 큐를 포함한 다른 제출 큐마다 한 번까지만 선택해야 한다

- **분류:** 성능 · 필수 · EARS 상태
- **근거:** 모든 큐가 같은 우선순위를 가져야 어느 큐도 굶지 않는다
- **검증:** 시험: AB가 0일 때 Admin 큐와 I/O 큐 3개에 명령을 쌓으면 처리 시작 순서에서 같은 큐가 네 번마다 한 번씩 나온다
- **출처:** S4.13.1-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Arb.Used == 'RR'` | `Arb.OtherPicks <= 1` | 증명됨 |

### NVME-ARB-017 엄격한 우선순위 등급의 순서

**While** `Arb.Used`가 `WRR`인 동안, **If** Admin 제출 큐나 Urgent 등급의 제출 큐에 처리를 시작할 수 있는 명령이 있으면, 컨트롤러는 Admin과 Urgent와 가중 라운드 로빈의 순서로 높은 등급의 명령을 모두 시작한 뒤에 낮은 등급의 명령을 시작해야 한다

- **분류:** 성능 · 필수 · EARS 복합
- **근거:** 관리 명령과 급한 I/O가 쌓인 일반 I/O 뒤에서 기다리지 않게 한다
- **검증:** 시험: 세 등급의 큐에 명령을 16개씩 쌓은 뒤 처리하면 Admin 명령과 Urgent 명령이 모두 시작된 다음에 나머지가 시작된다
- **출처:** S4.13.2-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Arb.Used == 'WRR' and Arb.AdminReady` | `Arb.Pick in {'None','Admin'}` | 증명됨 |
| C2 | `Arb.Used == 'WRR' and Arb.UrgentReady` | `Arb.Pick != 'Weighted'` | 증명됨 |

### NVME-ARB-018 Urgent 등급 지정의 주의

**When** 제출 큐를 Urgent 등급으로 생성하면, 호스트는 가중 라운드 로빈 등급의 제출 큐가 처리 기회를 얻지 못할 위험을 따져 그 등급을 쓸 큐를 정하는 것이 권고된다

- **분류:** 성능 · 권고 · EARS 이벤트
- **근거:** Urgent 등급과 그 아래 등급 사이에는 처리 기회를 나누는 규칙이 없다
- **검증:** 분석: 드라이버 설계 문서에 Urgent 큐의 최대 부하에서 나머지 큐의 처리율이 0이 되지 않는 근거가 있다
- **출처:** S4.13.2-02

**계약 없음 (증명 대상 아님):** 규격이 위험만 알리고 허용할 부하나 처리율의 기준을 정하지 않아 참과 거짓을 가를 조건이 없다

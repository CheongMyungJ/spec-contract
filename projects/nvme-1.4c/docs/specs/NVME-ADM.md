<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# NVME-ADM Admin 명령

Admin 명령의 공통 규칙과 Abort, Doorbell Buffer Config, Device Self-test, Directive Receive, Firmware Commit, Firmware Image Download, Get Features, Namespace Attachment, Namespace Management 명령의 처리를 정합니다 (5장 도입부, 5.1, 5.7~5.13, 5.16~5.20).

상태: active · 요구사항 74개 · 계약이 있는 요구사항 74개

## 요구사항

### NVME-ADM-001 I/O 큐 상태와 무관한 Admin 명령 처리

컨트롤러는 I/O 큐가 가득 찼거나 처리가 막혔다는 것과 같은 I/O 큐의 상태를 이유로 Admin 명령의 처리를 늦추지 않는 것이 권고된다

- **분류:** 성능 · 권고 · EARS 상시
- **근거:** 막힌 I/O 큐를 풀려면 Delete I/O Submission Queue 같은 Admin 명령이 먼저 처리되어야 한다
- **검증:** 시험: I/O 완료 큐를 가득 채운 상태에서 보낸 Delete I/O Submission Queue의 완료 시간이 큐가 비어 있을 때와 측정 오차 안에서 같다
- **출처:** S5-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `Ctrl.AdminHeldByIoq == 0` | 증명됨 |

### NVME-ADM-002 opcode가 정한 데이터 전송 방향

**When** Admin 명령을 처리하면, 컨트롤러는 어떤 옵션에서도 데이터를 `cmd.OPC`의 비트 1~0이 나타내는 방향으로 전송하거나 전혀 전송하지 않아야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** 호스트와 중간 계층은 opcode만 보고 버퍼의 방향을 정한다
- **검증:** 시험: opcode 비트가 01b인 명령의 모든 옵션에서 호스트 메모리에 대한 쓰기가 없고 10b인 명령에서 데이터 버퍼에 대한 읽기가 없다
- **출처:** S5-03, S5-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IsAdmin and cmd.OPC % 4 == 0` | `Xfer.Dir == 'None'` | 증명됨 |
| C2 | `IsAdmin and cmd.OPC % 4 == 1` | `Xfer.Dir in {'None','ToCtrl'}` | 증명됨 |
| C3 | `IsAdmin and cmd.OPC % 4 == 2` | `Xfer.Dir in {'None','FromCtrl'}` | 증명됨 |

### NVME-ADM-003 Admin 공급사 고유 명령의 opcode 규칙

컨트롤러는 Admin 공급사 고유 명령(C0h~FFh)의 opcode 비트 1~0을 데이터를 전송하지 않으면 00b로, 호스트에서 컨트롤러로 전송하면 01b로, 반대 방향이면 10b로, 양방향이면 11b로 정해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상시
- **근거:** 호스트가 뜻을 모르는 명령이라도 opcode만으로 버퍼를 준비할 수 있어야 한다
- **검증:** 검사: 공급사 고유 명령 목록에서 opcode 하위 2비트와 문서에 적힌 전송 방향이 모두 일치한다
- **출처:** S5-04, S5-06

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `(VCmd.OPC % 4 == 0) == (VCmd.Dir == 'None')` | 증명됨 |
| C2 | 항상 | `(VCmd.OPC % 4 == 1) == (VCmd.Dir == 'ToCtrl')` | 증명됨 |
| C3 | 항상 | `(VCmd.OPC % 4 == 2) == (VCmd.Dir == 'FromCtrl')` | 증명됨 |

### NVME-ADM-004 남아 있는 Abort 명령의 수

호스트는 완료를 받지 않은 Abort 명령의 수를 `IDC.ACL`이 나타내는 수(0부터 세는 값이므로 1을 더한 수) 이하로 유지하는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 상시
- **근거:** 한도를 넘은 Abort 명령은 `AbortLimit` 상태로 끝날 수 있다
- **검증:** 시험: ACL이 3인 장치에서 명령 100개를 한꺼번에 취소해도 남아 있는 Abort 명령이 4개를 넘지 않는다
- **출처:** S5.1-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `Host.AbortsOut <= IDC.ACL + 1` | 증명됨 |

### NVME-ADM-005 중단된 명령의 완료 항목

**When** 대상 명령을 중단한 Abort 명령의 완료 큐 항목을 게시하면, 컨트롤러는 그보다 앞선 단계에 대상 명령의 완료 큐 항목을 `AbortRequested` 상태로 게시해 두어야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 호스트는 Abort의 완료를 보는 시점에 대상 명령의 버퍼를 회수할 수 있어야 한다
- **검증:** 시험: 중단에 성공한 Abort 1000번에서 모두 대상 명령의 0h/07h 항목이 Abort의 완료 항목보다 먼저 관찰된다
- **출처:** S5.1.1-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'Abort' and cqe.status != 'None' and Abort.TargetAborted` | `pre(Abort.TargetCqe) == 'AbortRequested'` | 증명됨 |

### NVME-ADM-006 중단에 성공했음의 표시

**When** 대상 명령을 중단한 Abort 명령의 완료 큐 항목을 게시하면, 컨트롤러는 Dword 0의 비트 0인 `cqe.AbortFailed`를 0으로 지워야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** 호스트가 대상 명령이 실제로 중단되었는지 구분하는 유일한 표시이다
- **검증:** 시험: 대상 명령이 0h/07h로 끝난 모든 Abort의 완료 항목에서 Dword 0의 비트 0이 0이다
- **출처:** S5.1.1-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'Abort' and cqe.status != 'None' and Abort.TargetAborted` | `not cqe.AbortFailed` | 증명됨 |

### NVME-ADM-007 중단하지 못했음의 표시

**If** 어떤 이유로든 대상 명령을 중단하지 않고 Abort 명령의 완료 큐 항목을 게시하면, 컨트롤러는 Dword 0의 비트 0인 `cqe.AbortFailed`를 1로 설정해야 한다

- **분류:** 인터페이스 · 필수 · EARS 이상 상황
- **근거:** 호스트가 대상 명령의 완료를 계속 기다려야 하는지 알 수 있다
- **검증:** 시험: 이미 완료된 명령과 존재하지 않는 CID를 대상으로 한 Abort의 완료 항목에서 비트 0이 1이다
- **출처:** S5.1.1-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'Abort' and cqe.status != 'None' and not Abort.TargetAborted` | `cqe.AbortFailed` | 증명됨 |

### NVME-ADM-008 Doorbell 버퍼의 크기

**When** Doorbell Buffer Config 명령을 제출하면, 호스트는 Shadow Doorbell 버퍼와 EventIdx 버퍼를 각각 `CC.MPS`가 정한 물리 메모리 페이지 하나로 준비해야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** 명령에는 버퍼마다 주소가 하나뿐이어서 여러 페이지를 가리킬 수 없다
- **검증:** 시험: CC.MPS가 0이면 두 버퍼가 각각 4096바이트의 연속된 물리 메모리이다
- **출처:** S5.7-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'DbBufConfig'` | `Db.ShadowBytes == DbPageBytes and Db.EventIdxBytes == DbPageBytes` | 증명됨 |

### NVME-ADM-009 Doorbell 버퍼의 정렬

**When** Doorbell Buffer Config 명령을 제출하면, 호스트는 `cmd.PRP1`과 `cmd.PRP2`를 모두 메모리 페이지의 시작 주소로 설정해야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** 컨트롤러는 버퍼가 한 페이지 안에 있다고 보고 오프셋을 계산한다
- **검증:** 시험: CC.MPS가 0과 1일 때 두 주소의 하위 12비트와 13비트가 각각 모두 0이다
- **출처:** S5.7-03, S5.7-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'DbBufConfig'` | `cmd.PRP1 % pow2(12 + pre(CC.MPS)) == 0 and cmd.PRP2 % pow2(12 + pre(CC.MPS)) == 0` | 조건부 증명 |

### NVME-ADM-010 Doorbell 버퍼에 들어가는 큐의 수

**When** Doorbell Buffer Config 명령이 성공하거나 버퍼가 설정된 상태에서 I/O 큐의 수를 할당하면, 컨트롤러는 할당된 제출 큐 수와 완료 큐 수 가운데 큰 값(할당 전에는 1)에 항목 크기인 2^(2+DSTRD)바이트를 곱한 크기가 메모리 페이지 하나를 넘지 않게 해야 한다

- **분류:** 제약 · 필수 · EARS 이벤트
- **근거:** 버퍼는 한 페이지뿐이므로 큐가 많으면 뒤쪽 큐의 항목이 버퍼 밖에 놓인다
- **검증:** 시험: CC.MPS가 0이고 CAP.DSTRD가 4인 장치에서 큐를 65개 할당한 뒤의 Doorbell Buffer Config는 성공하지 않고 64개에서는 성공하며 버퍼를 먼저 설정하면 65개 이상 할당되지 않는다
- **출처:** S5.7-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'DbBufConfig' and (CAP.DSTRD > 10 + pre(CC.MPS) or pre(NQ.SqAllocated) > DbQueueLimit or pre(NQ.CqAllocated) > DbQueueLimit)` | `not Done` | 조건부 증명 |
| C2 | `pre(DbBuf.On) and cmd.op == 'SetFeatures' and cmd.FID == 'NumQueues' and Done and pre(NQ.SqAllocated) == 0 and pre(NQ.CqAllocated) == 0` | `NQ.SqAllocated <= DbQueueLimit and NQ.CqAllocated <= DbQueueLimit` | 조건부 증명 |

### NVME-ADM-011 잘못된 Doorbell 버퍼 주소의 처리

**If** 두 버퍼의 주소 가운데 메모리 페이지에 정렬되지 않았거나 접근할 수 없는 메모리를 가리키는 것이 있으면, 컨트롤러는 Doorbell Buffer Config 명령을 `InvalidField` 상태로 완료해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 잘못된 주소를 계속 읽고 쓰면 호스트의 다른 메모리가 손상된다
- **검증:** 시험: PRP1이나 PRP2에 800h를 더한 명령이 0h/02h로 끝난다
- **출처:** S5.7.1-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'DbBufConfig' and (cmd.PRP1 % pow2(12 + CC.MPS) != 0 or cmd.PRP2 % pow2(12 + CC.MPS) != 0 or Db.AddrUnusable)` | `cqe.status`로 `InvalidField` 보고 | 조건부 증명 |

### NVME-ADM-012 Doorbell 버퍼 설정의 유효 기간

**When** Doorbell Buffer Config 명령이 성공하거나 Controller Level Reset으로 컨트롤러가 꺼지면, 컨트롤러는 버퍼 설정 `DbBuf.On`을 명령의 성공에서 켜고 리셋에서 꺼 다시 설정할 때까지 꺼 두어야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 리셋 뒤에는 호스트가 버퍼 메모리를 다른 용도로 쓸 수 있다
- **검증:** 시험: 버퍼를 설정하고 리셋한 뒤 Shadow Doorbell만 바꾸어 제출하면 명령이 처리되지 않고 실제 Doorbell을 쓰면 처리된다
- **출처:** X5.7-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'DbBufConfig' and Done` | `DbBuf.On` | 증명됨 |
| C2 | `AnyReset` | `not DbBuf.On` | 증명됨 |
| C3 | `not CC.EN` | `not DbBuf.On` | 증명됨 |

### NVME-ADM-013 컨트롤러만 시험하는 자체 시험

**When** NSID가 0h인 Device Self-test 명령으로 시험을 시작하면, 컨트롤러는 네임스페이스를 포함하지 않고 컨트롤러만 시험해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 호스트가 매체 접근 없이 컨트롤러의 상태만 확인할 수 있다
- **검증:** 시험: NSID 0h로 시작한 짧은 시험의 결과 로그에서 NSID Valid 비트가 0이다
- **출처:** S5.8-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `StartsSt and cmd.NsidKind == 'Zero'` | `St.Scope == 'ControllerOnly'` | 증명됨 |

### NVME-ADM-014 네임스페이스 하나를 포함한 자체 시험

**When** 활성 네임스페이스의 NSID를 지정한 Device Self-test 명령으로 시험을 시작하면, 컨트롤러는 `cmd.NSID`가 지정한 네임스페이스를 시험에 포함해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 다른 네임스페이스를 시험하면 의심되는 영역의 결함을 찾지 못한다
- **검증:** 시험: NSID 2의 매체에 결함을 주입하고 NSID 2로 시작한 긴 시험이 실패로 끝나며 실패한 NSID로 2를 보고한다
- **출처:** S5.8-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `StartsSt and cmd.NsidKind == 'Active'` | `St.Scope == 'OneNamespace' and St.ScopeNsid == cmd.NSID` | 증명됨 |

### NVME-ADM-015 모든 활성 네임스페이스의 자체 시험

**When** NSID가 FFFFFFFFh인 Device Self-test 명령으로 시험을 시작하면, 컨트롤러는 시작하는 시점에 이 컨트롤러로 접근할 수 있는 모든 활성 네임스페이스를 시험에 포함해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 호스트가 네임스페이스마다 명령을 보내지 않고 전체 상태를 확인한다
- **검증:** 시험: 활성 네임스페이스 3개 가운데 어느 하나에 결함을 주입해도 NSID FFFFFFFFh로 시작한 긴 시험이 실패로 끝난다
- **출처:** S5.8-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `StartsSt and cmd.NsidKind == 'Broadcast'` | `St.Scope == 'AllActive'` | 증명됨 |

### NVME-ADM-016 자체 시험의 유효하지 않은 NSID

**If** Device Self-test 명령이 유효하지 않은 NSID를 지정하면, 컨트롤러는 명령을 `InvalidNsOrFormat` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 존재할 수 없는 번호와 연결되지 않은 네임스페이스를 호스트가 구분할 수 있다
- **검증:** 시험: NN이 4인 장치에서 NSID 5로 보낸 명령이 0h/0Bh로 끝난다
- **출처:** S5.8-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'SelfTest' and cmd.NsidKind == 'Invalid'` | `cqe.status`로 `InvalidNsOrFormat` 보고 | 조건부 증명 |

### NVME-ADM-017 자체 시험의 비활성 NSID

**If** Device Self-test 명령이 비활성 NSID를 지정하면, 컨트롤러는 명령을 `InvalidField` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 연결되지 않은 네임스페이스는 이 컨트롤러가 시험할 수 없다
- **검증:** 시험: 할당만 되고 연결되지 않은 NSID와 할당되지 않은 유효한 NSID로 보낸 명령이 모두 0h/02h로 끝난다
- **출처:** S5.8-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'SelfTest' and cmd.NsidKind in {'Inactive','Unallocated'}` | `cqe.status`로 `InvalidField` 보고 | 조건부 증명 |

### NVME-ADM-018 진행 중인 자체 시험과 새 시험

**If** 이 컨트롤러가 시작한 자체 시험이 진행 중이거나, DSTO 비트 0이 1이고 같은 NVM 서브시스템의 다른 컨트롤러가 시작한 시험이 진행 중일 때 짧은 시험이나 긴 시험을 시작하는 Device Self-test 명령을 받으면, 컨트롤러는 새 명령을 `SelfTestInProgress` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 한 번에 시험 하나만 실행된다. 진행 중의 범위가 컨트롤러인지 NVM 서브시스템인지는 DSTO의 비트 0이 정한다
- **검증:** 시험: 긴 시험이 진행 중일 때 STC 1h와 2h로 보낸 명령이 1h/1Dh로 끝나고 진행 중이던 시험은 계속된다. DSTO 비트 0이 1이면 같은 서브시스템의 다른 컨트롤러로 보내도 같다
- **출처:** X5.8-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'SelfTest' and cmd.STC in {1, 2} and (StActive or StOthersBusy)` | `cqe.status`로 `SelfTestInProgress` 보고 | 조건부 증명 |

### NVME-ADM-046 자체 시험 중단 요청의 성공

**If** 중단(STC Fh)을 요청한 Device Self-test 명령에 다른 오류가 없으면, 컨트롤러는 자체 시험이 진행 중인지와 관계없이 명령을 `Success` 상태로 완료해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 시험이 막 끝난 순간에 보낸 중단 요청을 호스트가 오류로 처리하지 않아도 된다
- **검증:** 시험: 긴 시험이 진행 중일 때와 시험이 없을 때 STC Fh로 보낸 명령이 모두 0h/00h로 끝난다
- **출처:** X5.8-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'SelfTest' and cmd.STC == 15 and cmd.OtherwiseOk` | `cqe.status`로 `Success` 보고 | 조건부 증명 |

### NVME-ADM-082 자체 시험 시작 요청의 성공

**While** 이 컨트롤러가 시작한 자체 시험이 진행 중이 아니고, DSTO 비트 0이 1이면 같은 NVM 서브시스템의 다른 컨트롤러가 시작한 시험도 진행 중이 아닌 동안, **If** 짧은 시험(STC 1h)이나 긴 시험(STC 2h)을 요청한 Device Self-test 명령에 다른 오류가 없으면, 컨트롤러는 명령을 `Success` 상태로 완료해야 한다

- **분류:** 인터페이스 · 필수 · EARS 복합
- **근거:** 호스트는 성공 완료를 시험이 시작되었다는 뜻으로 받아들인다
- **검증:** 시험: 시험이 없는 상태에서 보낸 STC 1h와 STC 2h의 명령이 각각 0h/00h로 끝난다
- **출처:** X5.8-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'SelfTest' and cmd.STC in {1, 2} and not StActive and not StOthersBusy and cmd.OtherwiseOk` | `cqe.status`로 `Success` 보고 | 조건부 증명 |

### NVME-ADM-047 중단한 자체 시험의 결과 기록

**While** 이 컨트롤러가 시작한 자체 시험이 진행 중이거나, DSTO 비트 0이 1이고 같은 NVM 서브시스템의 다른 컨트롤러가 시작한 시험이 진행 중인 동안, **When** 중단(STC Fh)을 요청한 Device Self-test 명령을 성공으로 완료하면, 컨트롤러는 완료하기 전에 중단한 시험의 결과를 Device Self-test 로그의 가장 최근 결과 구조에 만들어 두어야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 호스트가 명령의 완료를 본 뒤 바로 로그를 읽어 중단된 시험의 결과를 확인할 수 있다
- **검증:** 시험: 긴 시험 중에 보낸 STC Fh가 완료된 직후 읽은 로그 06h의 가장 최근 결과가 명령에 의한 중단(1h)이고 현재 동작이 0h이다
- **출처:** X5.8-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'SelfTest' and cmd.STC == 15 and (StActive or StOthersBusy) and Done` | `LOG.SelfTest_ResultMade` | 증명됨 |

### NVME-ADM-075 시험이 없는 동안의 현재 동작 표시

**While** 이 컨트롤러가 시작한 자체 시험이 없고, 공급사 고유 시험(STC Eh)도 요청받지 않았으며, 짧은 시험(STC 1h)이나 긴 시험(STC 2h)을 요청한 명령도 받지 않았거나 그 명령이 오류로 끝난 동안, 컨트롤러는 `St.State`를 시험 없음인 `Idle`로 두어야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 0h로 돌아오지 않으면 호스트가 끝난 시험을 계속 기다린다
- **검증:** 시험: 긴 시험 중에 보낸 STC Fh가 완료된 뒤와, 연결되지 않은 NSID로 보낸 STC 1h가 오류로 끝난 뒤 읽은 로그 06h의 현재 동작이 0h이다
- **출처:** X5.8-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(St.State) == 'Idle' and not (cmd.op == 'SelfTest' and (cmd.STC == 14 or (cmd.STC in {1, 2} and not Failed)))` | `St.State == 'Idle'` | 증명됨 |

### NVME-ADM-048 진행 중인 시험이 없는 중단 요청

**While** 이 컨트롤러가 시작한 자체 시험이 진행 중이 아니고, DSTO 비트 0이 1이면 같은 NVM 서브시스템의 다른 컨트롤러가 시작한 시험도 진행 중이 아닌 상태에서, **When** 중단(STC Fh)을 요청한 Device Self-test 명령을 처리하면, 컨트롤러는 Device Self-test 로그를 바꾸지 않아야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 실행하지 않은 시험의 결과가 기록되면 이전 시험의 결과가 밀려나고 이력을 잘못 해석하게 된다
- **검증:** 시험: 시험이 없을 때 STC Fh를 보내기 전과 뒤에 읽은 로그 06h의 564바이트가 모두 같다
- **출처:** X5.8-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'SelfTest' and cmd.STC == 15 and not StActive and not StOthersBusy` | `not St.LogChanged` | 증명됨 |

### NVME-ADM-049 Directive Receive의 전송 크기

**When** Directive Receive 명령이 성공하면, 컨트롤러는 `DirRcv.ReqBytes`가 나타내는 요청 길이와 돌려줄 자료 구조의 크기 가운데 작은 쪽만큼만 전송해야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** 요청한 길이를 넘게 쓰면 호스트의 다른 메모리가 손상되고 구조보다 긴 부분에는 보낼 데이터가 없다
- **검증:** 시험: 32바이트 구조를 돌려주는 동작에 NUMD 3으로 보내면 처음 16바이트만 쓰이고 NUMD 1023으로 보내면 32바이트만 쓰이며 버퍼의 나머지는 그대로이다
- **출처:** X5.9-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'DirReceive' and Done` | `DirRcv.XferBytes == min(DirRcv.ReqBytes, DirRcv.StructBytes)` | 증명됨 |

### NVME-ADM-020 동작이 예상과 달라지는 펌웨어의 즉시 활성화 거부

**While** Sanitize 작업이 진행 중이 아니고, 실패한 뒤 아직 복구되지 않은 상태도 아닌 동안, **If** 활성화하면 호스트가 예상하지 못하는 동작 변화가 생기는 이미지에 대해 `cmd.CA`가 3(011b)인 Firmware Commit을 받으면, 컨트롤러는 명령을 `FwNeedsConvReset` 상태로 중단해야 한다

- **분류:** 안전 · 필수 · EARS 복합
- **근거:** 호스트가 다시 초기화하지 않은 채로 UUID List 같은 정보가 바뀌면 이후의 명령이 다른 뜻으로 처리된다
- **검증:** 시험: UUID List의 순서가 바뀐 이미지를 CA 011b로 커밋하면 1h/0Bh로 끝나고 실행 중인 리비전이 그대로이다
- **출처:** S5.9.1-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'FwCommit' and cmd.CA == 3 and Fw.ChangesBehavior and pre(San.State) == 'Idle'` | `cqe.status`로 `FwNeedsConvReset` 보고 | 조건부 증명 |

### NVME-ADM-021 커밋이 다루는 부트 파티션

**When** 부트 파티션을 교체하거나 활성으로 표시하는 Firmware Commit(`cmd.CA`가 110b 또는 111b)이 성공하면, 컨트롤러는 `cmd.BPID`가 지정한 부트 파티션에 동작을 적용해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 다른 파티션을 바꾸면 부팅에 쓰던 이미지가 사라진다
- **검증:** 시험: BPID 1로 CA 110b를 커밋하면 부트 파티션 1의 내용만 바뀌고 CA 111b를 커밋하면 BPINFO.ABPID가 1이 된다
- **출처:** S5.11-01, X5.11-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'FwCommit' and cmd.CA in {6, 7} and Done` | `BP.CommitTarget == cmd.BPID` | 증명됨 |

### NVME-ADM-083 부트 파티션 내용의 교체

**When** `cmd.CA`가 110b인 Firmware Commit이 성공하면, 컨트롤러는 그 명령이 다루는 부트 파티션의 내용을 내려받은 이미지로 바꾸어야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 호스트는 성공 완료를 새 부트 이미지가 기록되었다는 뜻으로 해석한다
- **검증:** 시험: 잠금을 푼 부트 파티션 1에 CA 110b로 이미지를 커밋한 뒤 부트 파티션 1을 읽으면 내려받은 이미지와 같다
- **출처:** X5.11-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'FwCommit' and cmd.CA == 6 and Done` | `BP.Replaced` | 증명됨 |

### NVME-ADM-081 활성 부트 파티션 번호의 갱신

**When** 부트 파티션을 활성으로 표시하는 Firmware Commit(`cmd.CA`가 111b)이 성공하면, 컨트롤러는 `BPINFO.ABPID`를 `cmd.BPID`로 바꾸어야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 호스트는 이 번호로 다음에 부팅할 파티션을 고른다
- **검증:** 시험: BPID 1로 CA 111b를 커밋한 직후에 읽은 BPINFO의 비트 31이 1이고 BPID 0으로 다시 커밋하면 0이다
- **출처:** X5.11-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'FwCommit' and cmd.CA == 7 and Done` | `BPINFO.ABPID == cmd.BPID` | 증명됨 |

### NVME-ADM-022 커밋이 다루는 펌웨어 슬롯

**When** `cmd.CA`가 000b~011b이고 `cmd.FS`가 0이 아닌 Firmware Commit을 처리하면, 컨트롤러는 `cmd.FS`가 지정한 펌웨어 슬롯에 동작을 적용해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 다른 슬롯을 쓰면 호스트가 남겨 두려던 이미지가 바뀐다
- **검증:** 시험: FS를 2로 커밋하면 Firmware Slot Information 로그에서 슬롯 2의 리비전만 바뀐다
- **출처:** S5.11-02, S8.1-06

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'FwCommit' and cmd.CA <= 3 and cmd.FS != 0` | `Fw.CommitSlot == cmd.FS` | 증명됨 |

### NVME-ADM-023 컨트롤러가 고르는 펌웨어 슬롯

**When** `cmd.CA`가 000b~011b이고 `cmd.FS`가 0인 Firmware Commit이 성공하면, 컨트롤러는 슬롯 1~7 가운데 자신이 지원하는 슬롯 하나를 골라 사용해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 호스트가 슬롯 구성을 모르더라도 펌웨어를 갱신할 수 있다
- **검증:** 시험: 슬롯이 3개인 장치에서 FS 0으로 커밋하면 성공하고 로그에서 슬롯 1~3 가운데 하나의 리비전이 바뀐다
- **출처:** S5.11-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'FwCommit' and cmd.CA <= 3 and cmd.FS == 0 and Done` | `Fw.CommitSlot <= IDC.FRMW_Slots` | 증명됨 |

### NVME-ADM-050 잘못된 펌웨어 슬롯의 거부

**If** `cmd.CA`가 000b~011b인 Firmware Commit이 `IDC.FRMW_Slots`보다 큰 슬롯을 지정하거나 읽기 전용인 슬롯 1의 이미지를 바꾸도록 요청하면, 컨트롤러는 명령을 `InvalidFwSlot` 상태로 완료해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 없는 슬롯이나 바꿀 수 없는 슬롯에 커밋했다고 답하면 호스트가 다음 리셋에서 다른 펌웨어를 실행하게 된다
- **검증:** 시험: 슬롯이 3개이고 슬롯 1이 읽기 전용인 장치에서 FS 4로 보낸 CA 000b~011b와 FS 1로 보낸 CA 000b와 001b가 1h/06h로 끝나고 FS 1로 보낸 CA 010b는 1h/06h로 끝나지 않는다
- **출처:** X5.11.1-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'FwCommit' and cmd.CA <= 3 and cmd.FS > IDC.FRMW_Slots` | `cqe.status`로 `InvalidFwSlot` 보고 | 조건부 증명 |
| C2 | `cmd.op == 'FwCommit' and (cmd.CA in {0, 1} or (cmd.CA == 3 and Fw.Downloads > 0)) and cmd.FS == 1 and IDC.FRMW_Slot1RO` | `cqe.status`로 `InvalidFwSlot` 보고 | 조건부 증명 |

### NVME-ADM-051 내려받은 이미지로 슬롯 교체

**When** `cmd.CA`가 000b나 001b인 Firmware Commit의 커밋에 성공하거나, 새로 내려받은 이미지가 있는 상태에서 `cmd.CA`가 011b인 Firmware Commit을 리셋이 필요하다는 세 상태(`FwNeedsCtrlReset`, `FwNeedsSubsysReset`, `FwNeedsConvReset`) 가운데 하나로 완료하면, 컨트롤러는 사용한 슬롯에 있던 이미지를 내려받은 이미지로 바꾸어야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 호스트는 커밋한 슬롯을 나중에 활성화하면 내려받은 이미지가 실행된다고 가정한다
- **검증:** 시험: CA 000b와 001b로 슬롯 2에 커밋한 뒤 Firmware Slot Information 로그의 슬롯 2 리비전이 내려받은 이미지의 리비전이다. 리셋이 필요한 이미지를 CA 011b로 커밋하여 1h/11h로 끝난 뒤에도 같다
- **출처:** X5.11-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `FwCommitted and cmd.CA in {0, 1}` | `Fw.ReplacesSlot` | 증명됨 |
| C2 | `cmd.op == 'FwCommit' and cmd.CA == 3 and Fw.Downloads > 0 and cqe.status in {'FwNeedsCtrlReset','FwNeedsSubsysReset','FwNeedsConvReset'}` | `Fw.ReplacesSlot` | 증명됨 |

### NVME-ADM-074 기존 이미지 활성화에서 슬롯 유지

**When** `cmd.CA`가 010b인 Firmware Commit을 처리하면, 컨트롤러는 슬롯에 있는 이미지를 내려받은 이미지로 바꾸지 않아야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 이 동작은 이미 슬롯에 있는 이미지를 고르는 것이므로 바꾸면 호스트가 고른 이미지가 사라진다
- **검증:** 시험: 다른 이미지를 내려받은 상태에서 슬롯 2에 CA 010b를 보내도 로그의 슬롯 2 리비전이 그대로이다
- **출처:** X5.11-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'FwCommit' and cmd.CA == 2` | `not Fw.ReplacesSlot` | 증명됨 |

### NVME-ADM-052 활성화 없는 커밋

**When** 리셋과 겹치지 않고 같은 NVM 서브시스템의 다른 컨트롤러의 Firmware Commit이나 리셋이 펌웨어에 영향을 주지도 않은(`FwPeerActs`) 단계에서 `cmd.CA`가 000b인 Firmware Commit이 성공하면, 컨트롤러는 실행 중인 이미지와 활성화 대기 상태를 그대로 두어야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 호스트가 슬롯을 채워 두고 활성화할 시점을 따로 고를 수 있다
- **검증:** 시험: 활성화 대기가 없는 장치에서 CA 000b로 새 이미지를 커밋한 뒤 Controller Reset을 해도 FR 필드가 이전 리비전이다
- **출처:** X5.11-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'FwCommit' and cmd.CA == 0 and Done and not AnyReset and not FwPeerActs` | `FwRunsSame and stable(Fw.Pending) and stable(Fw.PendingSlot)` | 조건부 증명 |

### NVME-ADM-025 Conventional Reset 전의 펌웨어 유지

**While** Conventional Reset이 필요한 이미지가 활성화를 기다리는 동안, **When** Function Level Reset이나 Controller Reset이 일어나면, 컨트롤러는 실행 중인 펌웨어 이미지로 계속 동작하거나, 그 이미지가 온 슬롯이 덮어써졌으면 그 슬롯에 지금 들어 있는 이미지로 동작해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 필요한 범위보다 좁은 리셋에서 이미지를 바꾸면 초기화되지 않은 상태가 남는다
- **검증:** 시험: 1h/0Bh로 끝난 커밋 뒤 Controller Reset과 FLR을 해도 FR 필드가 그대로이고 Conventional Reset 뒤에 새 리비전이 된다
- **출처:** S5.11.1-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(Fw.Pending) == 'Conventional' and (CtrlReset or Rst.Ext == 'FLR')` | `stable(Fw.RunningSlot)` | 증명됨 |

### NVME-ADM-026 NVM Subsystem Reset 전의 펌웨어 유지

**While** NVM Subsystem Reset이 필요한 이미지가 활성화를 기다리는 동안, **When** NVM Subsystem Reset이 아닌 Controller Level Reset이 일어나면, 컨트롤러는 실행 중인 펌웨어 이미지로 계속 동작하거나, 그 이미지가 온 슬롯이 덮어써졌으면 그 슬롯에 지금 들어 있는 이미지로 동작해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 슬롯을 공유하는 다른 컨트롤러와 펌웨어가 어긋나지 않게 한다
- **검증:** 시험: 1h/10h로 끝난 커밋 뒤 Controller Reset과 FLR과 Conventional Reset을 해도 FR 필드가 그대로이다
- **출처:** S5.11.1-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(Fw.Pending) == 'Subsystem' and AnyReset and Rst.Ext != 'Subsystem'` | `stable(Fw.RunningSlot)` | 증명됨 |

### NVME-ADM-027 다음 리셋에서의 펌웨어 활성화

**While** 모든 Controller Level Reset에서 활성화할 수 있는 이미지가 활성화를 기다리는 동안, **When** Controller Level Reset이 일어나고 이미지를 읽어 들이는 데 성공하면, 컨트롤러는 대기 중인 슬롯의 이미지로 실행을 바꾸어야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 호스트는 리셋 한 번으로 새 펌웨어가 실행된다고 가정한다. 읽어 들이기에 실패한 경우는 8.1절이 정한다
- **검증:** 시험: 1h/11h로 끝난 커밋 뒤 CC.EN을 껐다 켜면 FR 필드가 새 리비전이다
- **출처:** S5.11.1-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(Fw.Pending) == 'CtrlReset' and AnyReset and not Fw.LoadFails` | `Fw.RunningSlot == pre(Fw.PendingSlot) and Fw.RunsSlotImage` | 증명됨 |

### NVME-ADM-028 리셋이 필요하다는 상태 코드의 사용 조건

**If** `cmd.CA`가 3(011b)이 아닌 Firmware Commit을 완료하면, 컨트롤러는 `FwNeedsCtrlReset` 상태를 사용하지 않는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 이상 상황
- **근거:** 다음 리셋에서 활성화하는 동작은 리셋이 필요한 것이 당연하므로 성공으로 충분하다
- **검증:** 시험: CA 000b와 001b와 010b로 보낸 모든 커밋에서 1h/11h가 나오지 않는다
- **출처:** S5.11.1-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'FwCommit' and cmd.CA != 3` | `cqe.status != 'FwNeedsCtrlReset'` | 조건부 증명 |

### NVME-ADM-029 활성화가 금지된 펌웨어 이미지

**If** 컨트롤러가 공급사 고유의 이유로 활성화를 금지한 이미지를 활성화하도록 요청하는 Firmware Commit을 받으면, 컨트롤러는 명령을 `FwProhibited` 상태로 완료해야 한다

- **분류:** 보안 · 필수 · EARS 이상 상황
- **근거:** 이미지가 손상된 경우와 정책 때문에 막힌 경우를 호스트가 구분할 수 있다
- **검증:** 시험: 하위 리비전을 지원하지 않는 장치에 낮은 리비전을 CA 001b와 010b와 011b로 커밋하면 1h/13h로 끝난다
- **출처:** S5.11.1-05, X5.11.1-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'FwCommit' and cmd.CA in {1, 2, 3} and Fw.Prohibited` | `cqe.status`로 `FwProhibited` 보고 | 조건부 증명 |

### NVME-ADM-030 겹치지 않는 펌웨어 조각

**When** 같은 이미지의 다른 조각을 이미 보낸 상태에서 `FwDownload` 명령을 제출하면, 호스트는 새 조각의 dword 범위를 이미 보낸 조각의 범위와 겹치지 않게 정하는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 이벤트
- **근거:** 겹친 부분의 내용이 어느 조각의 것인지 정할 수 없고 `OverlappingRange` 오류가 날 수 있다
- **검증:** 시험: 이미지 하나를 여러 조각으로 보낸 기록에서 어느 두 조각의 범위도 겹치지 않는다
- **출처:** S5.12-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'FwDownload' and Fw.EarlierSent` | `cmd.OFST > Fw.EarlierOFST + Fw.EarlierNUMD or cmd.OFST + cmd.NUMD < Fw.EarlierOFST` | 증명됨 |

### NVME-ADM-032 부트 파티션 조각의 순서

**While** 부트 파티션을 갱신하는 동안, **When** 같은 이미지의 다른 조각을 이미 보낸 상태에서 `FwDownload` 명령을 제출하면, 호스트는 새 조각이 이미 보낸 모든 조각보다 이미지의 뒤쪽에 있도록 순서대로 제출해야 한다

- **분류:** 인터페이스 · 필수 · EARS 복합
- **근거:** 부트 파티션은 크기가 커서 컨트롤러가 조각을 받는 순서대로 기록할 수 있다
- **검증:** 시험: 부트 파티션 갱신 기록에서 OFST가 항상 증가한다
- **출처:** S5.12-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Host.UpdatesBp and cmd.op == 'FwDownload' and Fw.EarlierSent` | `cmd.OFST > Fw.EarlierOFST + Fw.EarlierNUMD` | 증명됨 |

### NVME-ADM-033 부트 파티션과 펌웨어의 따로 갱신

호스트는 부트 파티션과 펌웨어 이미지를 동시에 갱신하지 않는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 상시
- **근거:** 두 갱신이 같은 다운로드 명령을 쓰므로 조각이 섞인다
- **검증:** 시험: 두 갱신을 함께 요청하면 한쪽의 Firmware Commit이 완료된 뒤에 다른 쪽의 첫 다운로드가 관찰된다
- **출처:** S5.12-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `not (Host.UpdatesBp and Host.UpdatesFw)` | 증명됨 |

### NVME-ADM-053 겹친 펌웨어 조각의 오류 보고

**If** 내려받는 조각의 dword 범위가 이미 받은 조각의 범위와 겹치거나 커밋하려는 이미지의 조각들이 서로 겹치면, 컨트롤러는 `FwDownload`나 Firmware Commit 명령을 `OverlappingRange` 상태로 끝낼 수 있다

- **분류:** 기능 · 허용 · EARS 이상 상황
- **근거:** 겹친 부분에 어느 조각의 내용이 남는지 알 수 없다는 것을 호스트에 알린다
- **검증:** 시험: 범위가 겹치는 두 조각을 보내고 커밋하면 모두 성공하거나 둘째 다운로드나 커밋이 1h/14h로 끝난다
- **출처:** X5.12-A, X5.11.1-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'FwDownload' and Fw.EarlierSent and cmd.OFST <= Fw.EarlierOFST + Fw.EarlierNUMD and Fw.EarlierOFST <= cmd.OFST + cmd.NUMD` | `cqe.status == 'OverlappingRange'` 허용 | 증명됨 |
| C2 | `cmd.op == 'FwCommit' and Fw.HasOverlap` | `cqe.status == 'OverlappingRange'` 허용 | 증명됨 |

### NVME-ADM-034 커밋이나 리셋 뒤 첫 다운로드에서 이전 조각 폐기

**When** 마지막 리셋이나 Firmware Commit 완료 뒤에 성공한 `FwDownload`가 아직 없을 때 `FwDownload` 명령을 처리하면, 컨트롤러는 마지막 리셋이나 Firmware Commit 완료보다 먼저 내려받은 이미지의 남은 조각을 모두 버려야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 이전 이미지의 조각이 새 이미지에 섞이면 손상된 펌웨어가 커밋된다
- **검증:** 시험: 조각 A와 B를 받아 커밋한 뒤 조각 C만 받아 커밋하면 A와 B의 내용이 새 이미지에 들어가지 않는다
- **출처:** S5.12-04, S8.1-12

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'FwDownload' and Fw.Downloads == 0` | `Fw.StalePieces == 0` | 증명됨 |

### NVME-ADM-036 이미지 첫 조각의 오프셋

**When** 펌웨어 이미지의 시작 부분에 해당하는 조각을 보내면, 호스트는 `cmd.OFST`를 0으로 설정해야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** 컨트롤러는 오프셋을 기준으로 전체 이미지를 조립한다
- **검증:** 시험: 모든 펌웨어 갱신 기록에서 이미지의 첫 바이트를 담은 명령의 CDW11이 0이다
- **출처:** S5.12-07

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'FwDownload' and Host.PieceIsStart` | `cmd.OFST == 0` | 증명됨 |

### NVME-ADM-037 저장 값이 없을 때 돌려주는 값

**Where** Select 필드를 지원하는 경우, **If** 저장할 수 없는 기능이거나 저장한 값이 없는 기능에 대해 저장 값을 요청하는 Get Features 명령이 성공하면, 컨트롤러는 기본값을 요청받은 것처럼 기능의 기본값을 돌려주어야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 저장한 값이 없으면 리셋 뒤에 적용될 값은 기본값이다
- **검증:** 시험: 저장한 적이 없는 기능과 저장할 수 없는 기능에 대해 SEL 010b와 001b로 읽은 값이 같다
- **출처:** S5.13-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.ONCS_Save and IsGetF and Done and cmd.SEL == 'Saved' and (not FV.Saveable or not FV.HasSaved)` | `FV.Shown == FV.Default` | 증명됨 |

### NVME-ADM-072 저장 값 요청의 응답

**Where** Select 필드를 지원하는 경우, **When** 저장한 값이 있는 기능에 대해 저장 값을 요청하는 Get Features 명령이 성공하면, 컨트롤러는 Save 비트를 1로 하여 마지막으로 성공한 Set Features가 저장한 값을 돌려주어야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 호스트가 다음 리셋 뒤에 적용될 값을 미리 확인할 수 있다
- **검증:** 시험: 값 A를 SV 1로 저장하고 값 B를 SV 0으로 설정한 뒤 SEL 010b로 읽으면 A이고 SEL 000b로 읽으면 B이다
- **출처:** X5.13.1-A, X5.13-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.ONCS_Save and IsGetF and Done and cmd.SEL == 'Saved' and FV.Saveable and FV.HasSaved` | `FV.Shown == pre(FV.Saved)` | 증명됨 |

### NVME-ADM-038 기본값 요청의 응답

**Where** Select 필드를 지원하는 경우, **When** 기본값을 요청하는 Get Features 명령이 성공하면, 컨트롤러는 기능의 기본값을 돌려주어야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 호스트가 현재 값을 바꾸지 않고 기본값을 확인할 수 있다
- **검증:** 시험: 현재 값을 바꾼 뒤에도 SEL 001b로 읽은 값이 바꾸기 전과 같다
- **출처:** X5.13-A, X5.13.1-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.ONCS_Save and IsGetF and Done and cmd.SEL == 'Default'` | `FV.Shown == FV.Default` | 증명됨 |

### NVME-ADM-073 지원하는 기능 정보 요청의 응답

**Where** Select 필드를 지원하는 경우, **When** 지원하는 기능 정보(SEL 011b)를 요청하는 Get Features 명령이 성공하면, 컨트롤러는 완료 큐 항목 Dword 0의 비트 0과 1과 2로 기능을 저장할 수 있는지, 네임스페이스마다 적용되는지, 바꿀 수 있는지를 각각 보고해야 한다

- **분류:** 인터페이스 · 필수 · EARS 복합
- **근거:** 호스트가 Set Features를 보내 보지 않고 저장과 변경이 되는지와 NSID를 지정해야 하는지를 알 수 있다
- **검증:** 시험: 비트 0이 0인 기능에 SV 1로 보낸 Set Features는 1h/0Dh로 끝나고 비트 2가 0인 기능의 값 변경은 1h/0Eh로 끝나며 비트 1이 1인 기능은 네임스페이스마다 다른 값을 돌려준다
- **출처:** X5.13.2-A, X5.13-A, X5.13.1-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.ONCS_Save and IsGetF and Done and cmd.SEL == 'Capabilities'` | `GF.CapSaveable == FV.Saveable and GF.CapNsSpecific == FV.NsScope and GF.CapChangeable == FV.Changeable` | 증명됨 |

### NVME-ADM-039 Namespace Attachment와 Management의 함께 지원

**Where** Namespace Attachment와 Namespace Management 가운데 하나를 지원하는 경우, 컨트롤러는 다른 하나도 지원해야 한다

- **분류:** 기능 · 필수 · EARS 선택 기능
- **근거:** 생성한 네임스페이스는 연결해야 쓸 수 있고 연결할 네임스페이스는 생성해야 생긴다
- **검증:** 시험: 두 명령에 대한 응답이 둘 다 0h/01h이거나 둘 다 0h/01h가 아니다
- **출처:** S5.19-01, S5.20-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.OpNsAttach` | `Impl.OpNsMgmt` | 증명됨 |
| C2 | `Impl.OpNsMgmt` | `Impl.OpNsAttach` | 증명됨 |

### NVME-ADM-040 네임스페이스 관리 명령의 데이터 포인터

**When** PRP를 사용하는 Namespace Attachment나 Namespace Management 명령을 제출하면, 호스트는 데이터 포인터를 PRP List를 가리키지 않게 설정해야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** 데이터 구조가 4096바이트이므로 페이지 경계를 두 번 이상 넘지 않는다
- **검증:** 시험: 버퍼를 페이지 중간에서 시작하게 해도 두 명령의 PRP2가 데이터 페이지의 주소이다
- **출처:** S5.19-02, S5.20-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op in {'NsAttach','NsMgmt'} and cmd.PSDT == 'PRP'` | `not Prp2IsList` | 조건부 증명 |

### NVME-ADM-054 컨트롤러 연결과 분리의 결과

**When** Namespace Attachment 명령이 목록의 컨트롤러 항목 하나를 오류 없이 처리하면, NVM 서브시스템은 연결 동작이면 네임스페이스를 해당 컨트롤러에 연결하고 분리 동작이면 분리해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 호스트는 명령의 완료를 본 뒤 해당 컨트롤러로 네임스페이스에 접근하거나 접근이 막혔다고 가정한다
- **검증:** 시험: 컨트롤러 1과 2를 넣은 연결 명령이 성공한 뒤 두 컨트롤러의 활성 네임스페이스 목록에 모두 NSID가 있고 분리 명령이 성공한 뒤에는 모두 없다
- **출처:** X5.19-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AttachTurn and cmd.AttachSel == 'Attach' and not AttachEntryFails and (Done or AttachEntryStatus or (CList.HasBad and cqe.status == 'CtrlListInvalid'))` | `WCt.Attached` | 증명됨 |
| C2 | `AttachTurn and cmd.AttachSel == 'Detach' and not AttachEntryFails and (Done or AttachEntryStatus or (CList.HasBad and cqe.status == 'CtrlListInvalid'))` | `not WCt.Attached` | 증명됨 |

### NVME-ADM-055 리셋 뒤의 연결 상태 유지

**When** 연결이나 분리나 삭제 명령과 겹치지 않은 단계에서 Controller Level Reset이 일어나면, NVM 서브시스템은 네임스페이스와 컨트롤러의 연결 상태를 그대로 유지해야 한다

- **분류:** 신뢰성 · 필수 · EARS 이벤트
- **근거:** 재부팅할 때마다 연결이 사라지면 운영체제가 부팅 볼륨을 찾지 못한다
- **검증:** 시험: 네임스페이스 하나를 연결하고 다른 하나를 분리한 뒤 Controller Reset과 FLR과 NVM Subsystem Reset과 전원 재인가를 차례로 해도 활성 네임스페이스 목록이 같다
- **출처:** X5.19-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AnyReset and cmd.op != 'NsAttach' and not (cmd.op == 'NsMgmt' and cmd.NsOp == 'Delete')` | `stable(WCt.Attached)` | 증명됨 |

### NVME-ADM-056 부 컨트롤러 Offline 뒤의 연결 상태 유지

**When** 부 컨트롤러를 Offline으로 바꾸는 Virtualization Management 명령을 처리하면, NVM 서브시스템은 네임스페이스와 컨트롤러의 연결 상태를 그대로 유지해야 한다

- **분류:** 신뢰성 · 필수 · EARS 이벤트
- **근거:** 부 컨트롤러를 다시 Online으로 바꿀 때 네임스페이스를 다시 연결하지 않아도 된다
- **검증:** 시험: 네임스페이스를 연결한 부 컨트롤러를 Offline으로 바꾸었다가 Online으로 바꾸면 활성 네임스페이스 목록이 이전과 같다
- **출처:** X5.19-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'VirtMgmt' and cmd.ACT == 'ScOffline'` | `stable(WCt.Attached)` | 증명됨 |

### NVME-ADM-057 이미 연결된 컨트롤러의 연결 요청

**If** Namespace Attachment 명령에서 앞선 목록 항목이 모두 처리되었고 이번 항목이 이미 네임스페이스에 연결된 컨트롤러의 연결을 요청하면, 컨트롤러는 명령을 `NsAlreadyAttached` 상태로 완료해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 호스트가 연결 상태를 잘못 알고 있음을 다른 오류와 구분할 수 있다
- **검증:** 시험: 같은 연결 명령을 두 번 보내면 둘째 명령이 1h/18h로 끝난다
- **출처:** X5.19.1-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AttachTurn and cmd.AttachSel == 'Attach' and pre(WCt.Attached)` | `cqe.status`로 `NsAlreadyAttached` 보고 | 조건부 증명 |

### NVME-ADM-058 private 네임스페이스의 두 번째 연결 거부

**If** Namespace Attachment 명령에서 앞선 목록 항목이 모두 처리되었고 이번 항목이 다른 컨트롤러 하나에 이미 연결된 private 네임스페이스의 연결을 요청하면, 컨트롤러는 명령을 `NsIsPrivate` 상태로 완료해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** private 네임스페이스에 두 컨트롤러가 접근하면 공유를 가정하지 않은 호스트의 데이터가 손상된다
- **검증:** 시험: NMIC 비트 0이 0인 네임스페이스를 컨트롤러 1에 연결한 뒤 컨트롤러 2에 연결하면 1h/19h로 끝나고 두 컨트롤러를 한 목록에 넣은 명령도 1h/19h로 끝난다
- **출처:** X5.19.1-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AttachTurn and cmd.AttachSel == 'Attach' and not pre(WCt.Attached) and AttachPrivate` | `cqe.status`로 `NsIsPrivate` 보고 | 조건부 증명 |

### NVME-ADM-059 연결되지 않은 컨트롤러의 분리 요청

**If** Namespace Attachment 명령에서 앞선 목록 항목이 모두 처리되었고 이번 항목이 네임스페이스에 연결되지 않은 컨트롤러의 분리를 요청하면, 컨트롤러는 명령을 `NsNotAttached` 상태로 완료해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 호스트가 다른 컨트롤러를 잘못 지정했음을 알 수 있다
- **검증:** 시험: 같은 분리 명령을 두 번 보내면 둘째 명령이 1h/1Ah로 끝난다
- **출처:** X5.19.1-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AttachTurn and cmd.AttachSel == 'Detach' and not pre(WCt.Attached)` | `cqe.status`로 `NsNotAttached` 보고 | 조건부 증명 |

### NVME-ADM-060 ANA 조건에 따른 연결 실패

**Where** ANA 보고를 지원하는 경우, **If** Namespace Attachment 명령에서 앞선 목록 항목이 모두 처리되었고 이번 항목이 ANA 조건 때문에 연결할 수 없고 아직 연결되지 않은 컨트롤러의 연결을 요청하면, 컨트롤러는 명령을 `AnaAttachFailed` 상태로 완료해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 연결해도 접근할 수 없는 경로를 호스트가 쓸 수 있는 경로로 오해하지 않는다
- **검증:** 시험: ANA Persistent Loss 상태인 그룹의 네임스페이스를 그 상태를 보고하는 컨트롤러에 연결하면 1h/25h로 끝나고 활성 네임스페이스 목록에 나타나지 않는다
- **출처:** X5.19.1-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.CMIC_ANA and AttachTurn and cmd.AttachSel == 'Attach' and not pre(WCt.Attached) and WCt.AnaBlocks` | `cqe.status`로 `AnaAttachFailed` 보고 | 조건부 증명 |

### NVME-ADM-061 처음 실패한 목록 항목의 보고

**If** 형식이 올바른 목록을 가진 Namespace Attachment 명령이 어느 항목을 처리할 수 없어 실패하면, 컨트롤러는 오류 정보 로그의 Command Specific Information 필드에 처음으로 실패한 항목의 바이트 위치를 기록해야 한다

- **분류:** 인터페이스 · 필수 · EARS 이상 상황
- **근거:** 호스트가 어느 컨트롤러까지 처리되었는지 알아 나머지만 다시 요청할 수 있다
- **검증:** 시험: 연결되지 않은 컨트롤러 1과 이미 연결된 컨트롤러 2를 차례로 넣은 연결 명령이 1h/18h로 끝나고 오류 로그의 값이 4이다
- **출처:** X5.19.1-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'NsAttach' and CList.HasBad and (AttachEntryStatus or cqe.status == 'CtrlListInvalid')` | `LOG.Error_CSI == bytes(2 * CList.BadAt + 2)` | 증명됨 |

### NVME-ADM-080 형식이 잘못된 컨트롤러 목록의 거부

**If** Namespace Attachment 명령의 컨트롤러 목록에 든 번호의 수가 2,047을 넘거나 번호가 커지는 차례로 놓여 있지 않으면, 컨트롤러는 명령을 `CtrlListInvalid` 상태로 완료해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 잘못된 목록을 일부만 처리하면 호스트가 연결된 컨트롤러를 알 수 없다
- **검증:** 시험: 번호의 수가 2048인 목록과 번호가 3 다음에 2인 목록이 각각 1h/1Ch로 끝난다
- **출처:** X5.19.1-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'NsAttach' and cmd.ListBad` | `cqe.status`로 `CtrlListInvalid` 보고 | 조건부 증명 |

### NVME-ADM-062 실패한 항목 뒤의 목록 항목

**If** Namespace Attachment 명령의 목록에서 앞선 항목의 처리가 실패하면, NVM 서브시스템은 그 뒤에 있는 항목의 컨트롤러를 연결하거나 분리하지 않아야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 보고된 바이트 위치만으로 처리된 항목과 처리되지 않은 항목을 나눌 수 있어야 한다
- **검증:** 시험: 이미 연결된 컨트롤러 1과 연결되지 않은 컨트롤러 2를 차례로 넣은 연결 명령이 1h/18h로 끝난 뒤 컨트롤러 2의 활성 네임스페이스 목록에 NSID가 없다
- **출처:** X5.19.1-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'NsAttach' and cmd.NSID == WNS.ID and WCt.Listed and CList.HasBad and CList.BadAt < WCt.At` | `stable(WCt.Attached)` | 증명됨 |

### NVME-ADM-041 새 네임스페이스의 번호

**When** 네임스페이스를 생성하는 Namespace Management 명령이 성공하면, 컨트롤러는 유효한 NSID 가운데 다른 네임스페이스에 할당되지 않은 번호를 골라 `cqe.NewNSID`로 돌려주어야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 이미 쓰는 번호를 주면 두 네임스페이스를 구분할 수 없다
- **검증:** 시험: NSID 1과 3이 할당된 장치에서 생성하면 두 번호가 아니고 NN 이하인 번호가 돌아온다
- **출처:** S5.20-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'NsMgmt' and cmd.NsOp == 'Create' and Done` | `1 <= cqe.NewNSID and cqe.NewNSID <= IDC.NN` | 증명됨 |
| C2 | `cmd.op == 'NsMgmt' and cmd.NsOp == 'Create' and Done and WNS.Allocated` | `cqe.NewNSID != WNS.ID` | 증명됨 |

### NVME-ADM-067 생성한 네임스페이스의 연결 상태

**When** 네임스페이스를 생성하는 Namespace Management 명령이 성공하면, NVM 서브시스템은 새 네임스페이스를 어느 컨트롤러에도 연결하지 않은 상태로 두어야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 어느 컨트롤러가 접근할지는 호스트가 Namespace Attachment 명령으로 정한다
- **검증:** 시험: 생성이 성공한 직후 모든 컨트롤러의 활성 네임스페이스 목록에 새 NSID가 없고 할당된 네임스페이스 목록에는 있다
- **출처:** X5.20-C

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CreatesNs and Done and cqe.NewNSID == WNS.ID` | `not WCt.Attached` | 증명됨 |

### NVME-ADM-068 지원하지 않는 형식의 생성 거부

**If** 생성 명령이 `IDNS.NLBAF`보다 큰 LBA 형식 번호나, 메타데이터가 8바이트보다 작은 형식에 보호 정보를 켜는 설정이나, 현재 구성이나 보안 상태에서 쓸 수 없는 형식을 지정하면, 컨트롤러는 명령을 `InvalidFormat` 상태로 완료해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 요청과 다른 형식으로 만들어진 네임스페이스에 쓰면 블록 크기와 보호 정보가 어긋난다
- **검증:** 시험: NLBAF가 1인 장치에 LBA 형식 2로 보낸 생성과 메타데이터가 없는 형식에 보호 정보 유형 1을 켠 생성이 1h/0Ah로 끝난다
- **출처:** X5.20.1-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CreatesNs and Create.LBAF > IDNS.NLBAF` | `cqe.status`로 `InvalidFormat` 보고 | 조건부 증명 |
| C2 | `CreatesNs and Create.PI in {'Type1','Type2','Type3'} and Create.SelMS < 8` | `cqe.status`로 `InvalidFormat` 보고 | 조건부 증명 |
| C3 | `CreatesNs and Create.FmtUnusable` | `cqe.status`로 `InvalidFormat` 보고 | 조건부 증명 |

### NVME-ADM-069 용량이 모자란 생성의 거부

**If** 생성에 필요한 용량이 NVM 서브시스템에 남은 할당되지 않은 용량보다 크면, 컨트롤러는 명령을 `NsInsufficientCap` 상태로 완료해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 실제로 저장할 수 없는 용량을 약속하면 호스트의 쓰기가 나중에 실패한다
- **검증:** 시험: UNVMCAP보다 큰 NCAP으로 보낸 생성이 1h/15h로 끝나고 UNVMCAP이 그대로이다
- **출처:** X5.20.1-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CreatesNs and Ns.NeededBytes > Subsys.FreeNvm` | `cqe.status`로 `NsInsufficientCap` 보고 | 조건부 증명 |

### NVME-ADM-070 씬 프로비저닝을 지원하지 않는 생성의 거부

**Where** 컨트롤러가 씬 프로비저닝을 지원하지 않는 경우, **If** 생성 명령이 `Create.NCAP`을 `Create.NSZE`보다 작게 지정하면, 컨트롤러는 명령을 `ThinProvUnsupported` 상태로 완료해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 요청한 크기를 모두 할당하면 호스트가 계획한 용량보다 많이 쓰게 된다
- **검증:** 시험: 씬 프로비저닝을 지원하지 않는 장치에 NCAP이 NSZE의 절반인 생성을 보내면 1h/1Bh로 끝난다
- **출처:** X5.20.1-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not Impl.ThinProv and CreatesNs and Create.NCAP < Create.NSZE` | `cqe.status`로 `ThinProvUnsupported` 보고 | 조건부 증명 |

### NVME-ADM-071 잘못된 ANA 그룹의 생성 거부

**Where** ANA 보고를 지원하는 경우, **If** 생성 명령이 0이 아닌 `Create.ANAGRPID`를 지정했는데 지정을 허용하지 않거나 값이 `IDC.ANAGRPMAX`보다 크거나 그런 그룹이 없으면, 컨트롤러는 명령을 `AnaGroupInvalid` 상태로 완료해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 호스트가 ANAGRPID를 0h로 바꾸어 다시 시도하면 된다는 것을 알 수 있다
- **검증:** 시험: ANAGRPMAX보다 1 큰 값으로 보낸 생성과 ANACAP 비트 7이 0인 장치에 1로 보낸 생성이 1h/24h로 끝난다
- **출처:** X5.20.1-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.CMIC_ANA and CreatesNs and Create.ANAGRPID != 0 and not IDC.ANACAP_GroupId` | `cqe.status`로 `AnaGroupInvalid` 보고 | 조건부 증명 |
| C2 | `IDC.CMIC_ANA and CreatesNs and Create.ANAGRPID > IDC.ANAGRPMAX` | `cqe.status`로 `AnaGroupInvalid` 보고 | 조건부 증명 |
| C3 | `IDC.CMIC_ANA and CreatesNs and Create.ANAGRPID != 0 and Create.AnaGrpMissing` | `cqe.status`로 `AnaGroupInvalid` 보고 | 조건부 증명 |

### NVME-ADM-045 더 만들 수 없는 네임스페이스의 생성

**If** 할당되지 않은 유효한 NSID가 없거나 만들어진 네임스페이스의 수가 지원하는 최대 수(`IDC.MNAN`, 0이면 `IDC.NN`)에 이른 상태에서 네임스페이스를 생성하는 Namespace Management 명령을 받으면, 컨트롤러는 명령을 `NsidUnavailable` 상태로 완료해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 지원하는 네임스페이스 수를 넘었음을 용량 부족과 구분해 알린다
- **검증:** 시험: 최대 수의 네임스페이스를 만든 뒤 한 번 더 생성하면 1h/16h로 끝난다
- **출처:** X5.20-A, X5.20.1-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'NsMgmt' and cmd.NsOp == 'Create' and (not Ns.AnyFree or Ns.Existing >= (IDC.MNAN if IDC.MNAN != 0 else IDC.NN))` | `cqe.status`로 `NsidUnavailable` 보고 | 조건부 증명 |

### NVME-ADM-042 생성 자료 구조의 예약 필드

**When** 네임스페이스를 생성하는 Namespace Management 명령을 제출하면, 호스트는 자료 구조의 예약된 필드를 0h로 설정해야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** 이후의 규격이 그 필드에 의미를 주었을 때 요청이 다르게 해석되지 않는다
- **검증:** 시험: 생성 명령의 데이터 버퍼에서 Figure 266이 예약으로 표시한 바이트가 모두 0이다
- **출처:** S5.20-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'NsMgmt' and cmd.NsOp == 'Create'` | `Host.NsDataRsvd == 0` | 증명됨 |

### NVME-ADM-043 용량 부족 오류의 필요 용량 보고

**If** 네임스페이스 생성이 `NsInsufficientCap` 상태로 끝나면, 컨트롤러는 오류 정보 로그의 Command Specific Information 필드에 생성에 필요한 할당되지 않은 용량의 합계를 바이트 단위로 기록해야 한다

- **분류:** 인터페이스 · 필수 · EARS 이상 상황
- **근거:** 호스트가 얼마나 비워야 다시 시도할 수 있는지 알 수 있다
- **검증:** 시험: 100GiB가 남은 장치에 200GiB 네임스페이스를 요청하면 오류 로그의 값이 200GiB 이상이고 그만큼 확보한 뒤에는 생성이 성공한다
- **출처:** S5.20.1-01, X5.20.1-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'NsMgmt' and cqe.status == 'NsInsufficientCap'` | `LOG.Error_CSI == Ns.NeededBytes` | 증명됨 |

### NVME-ADM-063 삭제 명령의 대상

**When** 삭제 동작의 Namespace Management 명령이 성공하면, NVM 서브시스템은 `cmd.NSID`가 지정한 네임스페이스만 삭제하고 FFFFFFFFh이면 NVM 서브시스템의 모든 네임스페이스를 삭제해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 지정하지 않은 네임스페이스가 사라지면 데이터를 잃는다
- **검증:** 시험: 네임스페이스 1~3 가운데 NSID 2를 삭제하면 할당된 네임스페이스 목록에 1과 3만 남고 이어서 NSID FFFFFFFFh로 삭제하면 목록이 빈다
- **출처:** X5.20-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `DeletesWatched` | `not WNS.Remains` | 증명됨 |
| C2 | `DeletesNs and not DeletesWatched and WNS.Allocated` | `WNS.Remains` | 증명됨 |

### NVME-ADM-064 삭제한 네임스페이스의 분리

**When** 삭제 동작의 Namespace Management 명령이 성공하면, NVM 서브시스템은 삭제한 네임스페이스를 연결되어 있던 모든 컨트롤러에서 분리해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 없어진 네임스페이스가 어느 컨트롤러에 연결된 채로 남으면 같은 NSID를 다시 만들었을 때 의도하지 않은 접근이 열린다
- **검증:** 시험: 컨트롤러 1과 2에 연결된 네임스페이스를 삭제하면 두 컨트롤러의 활성 네임스페이스 목록에서 모두 사라지고 같은 NSID로 다시 생성해도 나타나지 않는다
- **출처:** X5.20-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `DeletesWatched` | `not WCt.Attached` | 증명됨 |

### NVME-ADM-065 네임스페이스가 없을 때의 전체 삭제

**While** NVM 서브시스템에 네임스페이스가 하나도 없는 상태에서, **When** NSID가 FFFFFFFFh인 삭제 동작의 Namespace Management 명령을 받으면, 컨트롤러는 명령을 `Success` 상태로 완료해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 초기화 절차가 네임스페이스의 수를 먼저 확인하지 않아도 된다
- **검증:** 시험: NSID FFFFFFFFh 삭제를 연달아 두 번 보내면 둘 다 0h/00h로 끝난다
- **출처:** X5.20-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'NsMgmt' and cmd.NsOp == 'Delete' and cmd.NsidKind == 'Broadcast' and Subsys.NsCount == 0` | `cqe.status`로 `Success` 보고 | 조건부 증명 |

### NVME-ADM-066 다른 컨트롤러가 처리한 삭제의 알림

**While** 네임스페이스 속성 통지를 켜 둔 상태에서, **When** 이 컨트롤러에 연결되어 있던 네임스페이스를 다른 컨트롤러가 처리한 명령으로 삭제하면, 컨트롤러는 네임스페이스 변화를 Namespace Attribute Changed 이벤트로 알려야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 삭제를 요청하지 않은 호스트는 이 알림이 없으면 없어진 네임스페이스에 계속 명령을 보낸다
- **검증:** 시험: 두 컨트롤러에 연결된 네임스페이스를 컨트롤러 1에서 삭제하면 컨트롤러 2에서 알림 00h가 보고되고 로그 04h에 NSID가 있다
- **출처:** X5.20-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `NsChg.Cause == 'Delete' and NsChg.ByOther and pre(FEAT.AsyncEventCfg_NsAttrChanged)` | `NsChg.Notified` | 조건부 증명 |

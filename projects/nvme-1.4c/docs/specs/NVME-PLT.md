<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# NVME-PLT 오류 보고와 복구

명령과 큐의 오류 처리(10.1), 매체와 데이터 오류(10.2), 컨트롤러 내부 오류(10.4), 치명적 오류 상태의 복구(10.5)를 정합니다.

상태: active · 요구사항 15개 · 계약이 있는 요구사항 15개

## 요구사항

### NVME-PLT-001 손상된 큐의 삭제

**If** Completion Queue Invalid 같은 심각한 오류로 I/O 큐의 동작이 손상되면, 호스트는 관련된 완료 큐나 제출 큐를 삭제하는 것이 권고된다

- **분류:** 신뢰성 · 권고 · EARS 이상 상황
- **근거:** 삭제하면 남은 명령이 중단되고 큐에 묶인 자원이 풀린다
- **검증:** 시험: 완료 큐에 Completion Queue Invalid 오류를 주입하면 관련된 제출 큐와 완료 큐의 Delete 명령이 관찰되고 삭제가 성공하기 전에는 그 큐로 새 명령이 제출되지 않는다
- **출처:** S10.1-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Host.QRepair == 'Delete'` | `not Host.UsesBadQ and not Host.CreatesBadQ` | 증명됨 |

### NVME-PLT-002 손상된 큐의 다시 생성

**When** 손상된 큐의 삭제가 성공하면, 호스트는 그 큐를 다시 생성한 뒤에 그 큐를 사용하는 동작을 이어 가는 것이 권고된다

- **분류:** 신뢰성 · 권고 · EARS 이벤트
- **근거:** 큐를 새로 만들어야 이전 오류의 영향 없이 동작을 이어 갈 수 있다
- **검증:** 시험: 손상된 큐의 삭제가 성공한 뒤 같은 용도의 Create 명령이 성공하고 그 큐에서 I/O가 재개된다
- **출처:** S10.1-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Host.QRepair == 'Create'` | `not Host.UsesBadQ` | 증명됨 |

### NVME-PLT-003 심각한 Admin 명령 오류 뒤의 리셋

**While** 부트 파티션 읽기가 진행 중이 아닌 동안, **If** Admin 명령에서 심각한 오류가 생기면, 호스트는 Controller Level Reset으로 컨트롤러 전체를 리셋하는 것이 권고된다

- **분류:** 신뢰성 · 권고 · EARS 복합
- **근거:** Admin 큐는 따로 삭제하고 다시 만들 수 없다
- **검증:** 시험: Admin 완료 큐가 손상되는 오류를 주입하면 호스트가 Controller Level Reset을 일으키고 다시 초기화한다
- **출처:** S10.1-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `(pre(Host.AdminResetDue) or pre(Admin.Serious)) and pre(BPINFO.BRS) != 'InProgress' and Reg.Access == 'Write'` | `Host.ResetsCtrl or not CC.EN` | 증명됨 |

### NVME-PLT-004 큐 삭제가 완료되지 않을 때의 리셋

**While** 부트 파티션 읽기가 진행 중이 아닌 동안, **If** 제출 큐나 완료 큐를 삭제하는 명령의 완료가 `Host.QDeleteTimeout` 안에 오지 않으면, 호스트는 Controller Level Reset으로 컨트롤러 전체를 리셋하는 것이 권고된다

- **분류:** 신뢰성 · 권고 · EARS 복합
- **근거:** 삭제가 끝났는지 모르는 큐의 메모리는 안전하게 다시 쓸 수 없다
- **검증:** 시험: Delete I/O Submission Queue의 완료를 막으면 호스트가 정한 한도가 지난 뒤 Controller Level Reset이 관찰된다
- **출처:** S10.1-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `QDeleteOverdue and pre(BPINFO.BRS) != 'InProgress' and Reg.Access == 'Write'` | `Host.ResetsCtrl or not CC.EN` | 증명됨 |

### NVME-PLT-005 명령 오류 뒤 호스트의 계속 처리

**While** 큐 삭제 대기 초과와 치명적 오류가 없고 아직 리셋하지 않은 심각한 Admin 명령 오류도, 삭제하거나 다시 생성해야 할 손상된 큐도 남아 있지 않은 동안, **If** 큐나 컨트롤러의 문제도 아니고 펌웨어 활성화에 리셋이 필요하다는 것도 아닌 오류로 명령이 완료되면, 호스트는 큐를 삭제하거나 컨트롤러를 리셋하지 않고 명령 처리를 이어 가는 것이 권고된다

- **분류:** 신뢰성 · 권고 · EARS 복합
- **근거:** 대부분의 명령 오류는 큐 자체의 문제가 아니다
- **검증:** 시험: 범위를 벗어난 LBA의 읽기가 0h/80h로 끝난 뒤에도 큐 삭제나 리셋 없이 같은 큐에서 다음 명령이 성공한다
- **출처:** S10.1-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CmdErrorOnly and not pre(Host.AdminResetDue) and pre(cqe.status) not in {'FwNeedsCtrlReset','FwNeedsSubsysReset','FwNeedsConvReset'} and not QDeleteOverdue and not CfsRead and pre(Host.QRepair) == 'Normal'` | `not Host.ResetsCtrl and not HostClearsEn and not Host.DeletesBadQ` | 증명됨 |

### NVME-PLT-006 명령 오류 뒤 컨트롤러의 계속 처리

**While** 컨트롤러가 준비되어 있고 치명적 오류와 리셋과 셧다운이 없는 동안, **If** 큐나 컨트롤러의 문제가 아닌 오류로 명령이 완료된 뒤에 처리할 차례가 된 명령이 있으면, 컨트롤러는 그 명령을 가져와 처리하는 것이 권고된다

- **분류:** 신뢰성 · 권고 · EARS 복합
- **근거:** 한 명령의 실패가 뒤따르는 명령을 막지 않아야 한다
- **검증:** 시험: 오류로 끝나는 명령과 정상 명령을 번갈아 1000개씩 보내면 정상 명령이 모두 성공한다
- **출처:** S10.1-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CmdErrorOnly and CC.EN and pre(CSTS.RDY) and CC.SHN == 'None' and not AnyReset and not CSTS.CFS and Ctrl.WorkPending and Ctrl.FetchDue` | `Ctrl.Fetches` | 증명됨 |

### NVME-PLT-007 읽기 오류로 끝난 명령의 데이터 무시

**If** 명령이 End-to-end Guard Check Error나 Unrecovered Read Error 같은 읽기 오류로 완료되면, 호스트는 그 명령이 메모리에 전송한 데이터를 사용하지 않아야 한다

- **분류:** 신뢰성 · 필수 · EARS 이상 상황
- **근거:** 컨트롤러는 전송을 도중에 멈추거나 잘못된 데이터를 전송할 수 있다
- **검증:** 시험: 2h/81h와 2h/82h로 끝나는 읽기를 주입하면 상위 소프트웨어가 버퍼의 데이터 대신 오류를 받는다
- **출처:** S10.2-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `ReadError` | `not Host.UsesData` | 증명됨 |

### NVME-PLT-008 실패한 원자적 쓰기의 이전 데이터 보존

**If** 크기가 `IDC.AWUPF` 이하인 `Write` 명령이 오류로 완료되면, 컨트롤러는 명령이 지정한 논리 블록을 이후에 읽을 때 마지막으로 성공한 쓰기의 데이터를 돌려주어야 한다

- **분류:** 신뢰성 · 필수 · EARS 이상 상황
- **근거:** 호스트는 실패한 작은 쓰기가 데이터를 일부만 바꾸지 않았다고 믿고 복구한다
- **검증:** 시험: AWUPF가 7인 장치에서 8블록 쓰기에 보호 정보 오류를 주입하면 이어진 읽기가 여덟 블록 모두 이전 데이터를 돌려준다
- **출처:** S10.2-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'Write' and cmd.NLB <= IDC.AWUPF and cqe.status not in {'None','Success'} and cmd.SLBA <= BLK.LBA and BLK.LBA <= cmd.SLBA + cmd.NLB` | `stable(BLK.Data)` | 증명됨 |

### NVME-PLT-009 컨트롤러 내부 장애의 상태 코드

**If** 명령을 처리하는 동안 DRAM 고장이나 전원 손실 알림 같은 컨트롤러 수준의 장애가 일어나면, 컨트롤러는 완료 큐 항목의 상태를 `InternalError`로 하는 것이 권고된다

- **분류:** 신뢰성 · 권고 · EARS 이상 상황
- **근거:** 호스트가 매체 오류와 구별하여 데이터를 버리고 다시 시도할 수 있다
- **검증:** 시험: 명령 처리 중에 컨트롤러 DRAM 오류를 주입하면 그 명령이 0h/06h로 끝난다
- **출처:** S10.4-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op != 'None' and Ctrl.InternalFault` | `cqe.status`로 `InternalError` 보고 | 조건부 증명 |

### NVME-PLT-010 내부 오류로 끝난 명령의 데이터 무시

**If** 명령이 `InternalError` 상태로 완료되면, 호스트는 그 명령이 메모리에 전송한 데이터를 사용하지 않아야 한다

- **분류:** 신뢰성 · 필수 · EARS 이상 상황
- **근거:** 장애가 일어난 시점까지의 전송은 완전하다고 볼 수 없다
- **검증:** 시험: 읽기 명령을 0h/06h로 끝내면 상위 소프트웨어가 버퍼의 데이터 대신 오류를 받는다
- **출처:** S10.4-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(cqe.status) == 'InternalError'` | `not Host.UsesData` | 증명됨 |

### NVME-PLT-011 치명적 오류에 대한 Controller Reset

**While** 현재의 치명적 오류에 대해 아직 Controller Reset을 하지 않았고 부트 파티션 읽기가 진행 중이 아닌 동안, **If** NVM 서브시스템의 한 컨트롤러에서 CSTS.CFS가 1임을 확인하면, 호스트는 그 컨트롤러에 Controller Reset을 하는 것이 권고된다

- **분류:** 신뢰성 · 권고 · EARS 복합
- **근거:** 컨트롤러가 완료 큐로 오류를 알릴 수 없는 상태이므로 명령으로는 복구할 수 없다
- **검증:** 시험: CSTS.CFS를 1로 만들면 호스트가 그 값을 읽은 뒤 그 컨트롤러의 CC.EN을 0으로 쓴다
- **출처:** S10.5-01, S10.5-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CfsRead and not pre(Host.CfsResetTried) and pre(BPINFO.BRS) != 'InProgress' and Reg.Access == 'Write'` | `not CC.EN` | 증명됨 |

### NVME-PLT-012 치명적 오류 리셋 뒤의 다시 초기화

**When** 치명적 오류 때문에 Controller Level Reset을 하면, 호스트는 그 컨트롤러를 다시 초기화하는 것이 권고된다

- **분류:** 신뢰성 · 권고 · EARS 이벤트
- **근거:** 리셋으로 큐와 설정이 사라지므로 초기화해야 다시 쓸 수 있다
- **검증:** 시험: 치명적 오류로 인한 리셋 뒤 CSTS.CFS가 0이면 호스트가 3.5.1절의 초기화를 마치고 I/O를 재개한다
- **출처:** S10.5-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Host.ReinitLeft and not Host.CfsResetTried` | `not Host.CfsHandled` | 증명됨 |

### NVME-PLT-013 시간 초과나 되풀이되는 오류 뒤의 CFS 확인

**If** 명령이 제한 시간 안에 완료되지 않거나 오류가 `Host.ErrorRunLimit`번 이상 잇달아 생기면, 호스트는 CSTS.CFS를 읽어 더 심각한 오류가 있는지 확인하는 것이 권고된다

- **분류:** 신뢰성 · 권고 · EARS 이상 상황
- **근거:** 치명적 오류 상태는 인터럽트로 알려지지 않는다
- **검증:** 시험: 완료를 멈춘 컨트롤러에서 명령 제한 시간이 지나면 호스트의 CSTS 읽기가 관찰되고 그 뒤에 재시도나 리셋을 정한 기록이 나온다
- **출처:** S10.5-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CfsCheckNeeded and not Host.CfsConsulted` | `not Host.JudgesError` | 증명됨 |

### NVME-PLT-014 해소되지 않는 치명적 오류에 대한 NVM Subsystem Reset

**Where** `CAP.NSSRS`가 1이고 PCI Express 링크 단절이 호스트 소프트웨어에 바람직하지 않은 영향을 주지 않으며 호스트 운영체제가 Firmware First Error Handling을 사용하지 않는 경우, **While** 부트 파티션 읽기가 진행 중이 아닌 동안, **If** Controller Reset 뒤에도 CSTS.CFS가 1이면, 호스트는 NVM Subsystem Reset을 하는 것이 권고된다

- **분류:** 신뢰성 · 권고 · EARS 복합
- **근거:** 한 컨트롤러의 리셋으로 풀리지 않는 오류는 서브시스템 전체의 리셋이 필요하다
- **검증:** 시험: Controller Reset 뒤에도 CSTS.CFS가 1로 남게 하면 호스트가 NSSR 레지스터에 4E564D65h를 쓴다
- **출처:** S10.5-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Host.CfsSeen and Host.CfsResetTried and CAP.NSSRS and not NssrHarmful and pre(BPINFO.BRS) != 'InProgress' and Reg.Access == 'Write'` | `Host.ResetPlan == 'Subsystem'` | 증명됨 |

### NVME-PLT-015 링크 단절이 해로운 호스트의 NVM Subsystem Reset 금지

**Where** PCI Express 링크 단절이 호스트 소프트웨어에 바람직하지 않은 영향을 주거나 호스트 운영체제가 Firmware First Error Handling을 사용하는 경우, 호스트는 치명적 오류의 복구를 포함한 어떤 목적에도 NVM Subsystem Reset을 사용하지 않는 것이 권고된다

- **분류:** 안전 · 권고 · EARS 선택 기능
- **근거:** 이 리셋은 PCI Express 링크를 끊어 운영체제나 하이퍼바이저를 멈추게 할 수 있다
- **검증:** 시험: Firmware First를 사용하는 운영체제에서 CSTS.CFS가 1로 남게 해도 NSSR 레지스터 쓰기가 없다
- **출처:** S10.5-05, S10.5-06

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `NssrHarmful` | `Host.ResetPlan != 'Subsystem'` | 증명됨 |

<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# NVME-NSM 네임스페이스 관리

Namespace Management 기능을 지원하는 컨트롤러의 의무와 네임스페이스를 생성하거나 삭제할 때의 규칙을 정합니다 (8.12, 8.12.1).

상태: active · 요구사항 6개 · 계약이 있는 요구사항 6개

## 요구사항

### NVME-NSM-002 네임스페이스 관리 기능의 표시

**Where** 구현이 네임스페이스 관리 명령 두 가지를 모두 지원하는 경우, 컨트롤러는 `IDC.OACS_NsMgmt`를 1로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 호스트는 이 비트를 보고서야 두 명령을 사용한다
- **검증:** 시험: Namespace Management 명령을 0h/01h로 끝내지 않는 장치에서 OACS 비트 3이 1이다
- **출처:** S8.12-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.OpNsMgmt and Impl.OpNsAttach` | `IDC.OACS_NsMgmt` | 증명됨 |

### NVME-NSM-003 네임스페이스 속성 변경 이벤트의 지원

**Where** Namespace Management 기능을 지원하는 경우, 컨트롤러는 네임스페이스 속성 변경 이벤트를 지원하여 `IDC.OAES_NsAttr`를 1로 보고하는 것이 권고된다

- **분류:** 기능 · 권고 · EARS 선택 기능
- **근거:** 다른 호스트가 네임스페이스를 바꾸었을 때 알 수 있는 방법이다
- **검증:** 시험: OACS 비트 3이 1인 장치에서 OAES 비트 8이 1이다
- **출처:** S8.12-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.OACS_NsMgmt` | `IDC.OAES_NsAttr` | 증명됨 |

### NVME-NSM-004 NVM Set의 자동 선택

**Where** NVM Set을 지원하는 경우, **When** `Create.NVMSETID`가 0h인 생성 명령이 성공하면, 컨트롤러는 네임스페이스를 할당할 NVM Set을 골라 1 이상 `IDC.NSETIDMAX` 이하의 번호를 배정해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 호스트가 용량 배치를 컨트롤러에 맡길 수 있다
- **검증:** 시험: NVM Set이 둘인 장치에서 번호 0h로 생성하면 새 네임스페이스의 NVMSETID가 NVM Set List에 있는 번호이다
- **출처:** S8.12-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.CTRATT_NvmSets and CreatesNamespace and Done and Create.NVMSETID == 0` | `1 <= NewNs.NVMSETID and NewNs.NVMSETID <= IDC.NSETIDMAX` | 증명됨 |

### NVME-NSM-005 ANA 그룹의 자동 배정

**Where** ANA 보고를 지원하는 경우, **When** `Create.ANAGRPID`가 0h인 생성 명령이 성공하면, 컨트롤러는 새 네임스페이스의 ANA 그룹을 정하여 1 이상 `IDC.ANAGRPMAX` 이하의 번호를 배정해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** ANA를 지원하는 컨트롤러의 모든 네임스페이스는 유효한 그룹에 속해야 한다
- **검증:** 시험: 번호 0h로 생성한 네임스페이스를 연결하면 ANAGRPID가 1 이상이고 ANAGRPMAX 이하이다
- **출처:** S8.12-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.CMIC_ANA and CreatesNamespace and Done and Create.ANAGRPID == 0` | `1 <= NewNs.ANAGRPID and NewNs.ANAGRPID <= IDC.ANAGRPMAX` | 증명됨 |

### NVME-NSM-006 삭제 전의 네임스페이스 분리

**When** 네임스페이스를 삭제하는 `NsMgmt` 명령을 제출하면, 호스트는 그 전에 네임스페이스를 모든 컨트롤러에서 분리해 두는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 이벤트
- **근거:** 연결된 채로 삭제하면 다른 컨트롤러를 쓰던 호스트의 명령이 갑자기 실패한다
- **검증:** 시험: 관리 도구로 삭제를 요청하면 Delete 명령보다 먼저 연결된 모든 컨트롤러에 대한 Controller Detach가 완료된다
- **출처:** S8.12-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'NsMgmt' and cmd.NsOp == 'Delete'` | `not pre(NS.AttachedAny)` | 증명됨 |

### NVME-NSM-007 입도에 맞지 않는 생성의 허용

**Where** 네임스페이스 입도 보고를 지원하는 경우, **If** 생성 명령이 `FullyProvisioned` 조건을 만족하지 않으면, 컨트롤러는 입도에 맞지 않는다는 이유로 명령을 중단하지 않아야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 입도는 용량 낭비를 줄이도록 돕는 참고 값이다
- **검증:** 시험: 크기 입도보다 논리 블록 하나만큼 큰 NSZE로 보낸 생성 명령이 성공하고 새 네임스페이스의 NSZE가 요청한 값이다
- **출처:** S8.12.1-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.CTRATT_NsGranularity and CreatesNamespace and not FullyProvisioned` | `Create.BlockedBy != 'Granularity'` | 증명됨 |

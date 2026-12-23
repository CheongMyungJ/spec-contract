<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# NVME-RSVCMD 예약 명령의 상태 전이

등록, 획득, 해제, 선점, 제거 명령이 예약과 등록 상태를 바꾸는 규칙과 다른 호스트의 명령이 만드는 변화와 통지를 정합니다 (8.8.2~8.8.8절).

상태: active · 요구사항 44개 · 계약이 있는 요구사항 44개

## 요구사항

### NVME-RSV-030 예약 획득 전의 등록

**While** 대상 네임스페이스에 예약 키를 등록하지 않은 상태에서, 호스트는 예약을 얻으려는 Reservation Acquire를 보내지 않아야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 등록하지 않은 호스트는 예약을 풀거나 교체할 수 없다
- **검증:** 시험: 네임스페이스마다 RREGA 000b인 Reservation Register의 성공 완료 뒤에 첫 Reservation Acquire가 관찰된다
- **출처:** S8.8.2-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not pre(Resv.HostRegistered)` | `not (AcqCmd and cmd.RACQA == 'Acquire')` | 조건부 증명 |

### NVME-RSV-031 같은 호스트의 컨트롤러 사이에서 등록 공유

**Where** 같은 0이 아닌 Host Identifier를 가진 다른 컨트롤러가 네임스페이스에 연결되어 있는 경우, NVM 서브시스템은 그 컨트롤러에서도 이 호스트의 등록 여부를 똑같이 다루어야 한다

- **분류:** 기능 · 필수 · EARS 선택 기능
- **근거:** 호스트는 한 컨트롤러에서만 등록하고도 모든 경로에서 등록자의 권한을 쓴다
- **검증:** 시험: 컨트롤러 1에서만 등록한 뒤 같은 Host Identifier를 가진 컨트롤러 2로 종류 3h 예약이 걸린 네임스페이스에 쓰면 성공한다
- **출처:** S8.8.2-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SameHost.Exists` | `SameHost.Registered == Resv.HostRegistered` | 조건부 증명 |

### NVME-RSV-032 다른 키로 다시 등록하는 시도의 거부

**If** 이미 등록한 호스트가 등록된 키와 다른 `cmd.NRKEY`로 등록을 요청하면, 컨트롤러는 명령을 `ResvConflict` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 현재 키를 확인하지 않는 등록 동작으로 키가 바뀌면 안 된다
- **검증:** 시험: 키 1로 등록한 뒤 RREGA 000b로 키 2를 등록하면 0h/83h로 끝나고 키 1을 다시 등록하면 성공한다
- **출처:** S8.8.2-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RegCmd and cmd.RREGA == 'Register' and pre(Resv.HostRegistered) and cmd.NRKEY != pre(Resv.HostKey)` | `cqe.status`로 `ResvConflict` 보고 | 조건부 증명 |

### NVME-RSV-033 등록에서 IEKEY 비트 무시

**If** `cmd.IEKEY`가 1이고 RREGA가 등록인 Reservation Register를 받으면, 컨트롤러는 `cmd.IEKEY`를 무시하여 등록하지 않은 호스트의 등록과 같은 키의 재등록은 다른 오류가 없으면 성공으로 완료하고 다른 키의 재등록에서는 등록된 키를 그대로 두어야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 키를 확인하지 않고 바꾸는 방법은 교체 동작 하나로 제한된다
- **검증:** 시험: IEKEY 1로 보낸 비등록자의 등록과 키 1의 재등록이 0h/00h로 끝난다. 키 1로 등록한 뒤 IEKEY 1로 키 2를 보내면 IEKEY가 0일 때와 같은 0h/83h로 끝나고 RKEY가 1로 남는다
- **출처:** S8.8.2-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RegCmd and cmd.RREGA == 'Register' and cmd.IEKEY and pre(Resv.HostRegistered) and cmd.NRKEY != pre(Resv.HostKey)` | `Resv.HostKey == pre(Resv.HostKey)` | 조건부 증명 |
| C2 | `RegCmd and ResvSupported and cmd.OtherwiseOk and cmd.RREGA == 'Register' and cmd.IEKEY and (not pre(Resv.HostRegistered) or cmd.NRKEY == pre(Resv.HostKey))` | `cqe.status`로 `Success` 보고 | 조건부 증명 |

### NVME-RSV-034 등록의 반영

**When** RREGA가 등록인 Reservation Register가 성공하면, 컨트롤러는 명령을 보낸 호스트를 `cmd.NRKEY`를 키로 하는 등록자로 만들어야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 이후의 예약 명령은 이 키로 호스트를 확인한다
- **검증:** 시험: 등록 뒤 Reservation Report에 이 호스트의 HOSTID와 NRKEY 값을 담은 항목이 생긴다
- **출처:** S8.8.2-01, X8.8.2-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RegCmd and cmd.RREGA == 'Register' and Done` | `Resv.HostRegistered and Resv.HostKey == cmd.NRKEY` | 조건부 증명 |

### NVME-RSV-035 키 교체의 반영

**When** RREGA가 교체인 Reservation Register가 성공하면, 컨트롤러는 명령을 보낸 호스트를 `cmd.NRKEY`를 키로 하는 등록자로 두어야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** IEKEY가 1이면 등록하지 않은 호스트도 교체 동작으로 키를 정할 수 있다
- **검증:** 시험: 키 1을 키 2로 교체한 뒤 CRKEY 2로 보낸 Reservation Acquire가 성공하고 CRKEY 1은 0h/83h로 끝난다
- **출처:** S8.8.2-05, X8.8.2-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RegCmd and cmd.RREGA == 'Replace' and Done` | `Resv.HostRegistered and Resv.HostKey == cmd.NRKEY` | 조건부 증명 |

### NVME-RSV-036 같은 호스트의 모든 컨트롤러에서 키 교체

**Where** 같은 0이 아닌 Host Identifier를 가진 다른 컨트롤러가 네임스페이스에 연결되어 있는 경우, **When** RREGA가 교체인 Reservation Register가 성공하면, NVM 서브시스템은 그 컨트롤러에서도 이 호스트의 키를 `cmd.NRKEY`로 바꾸어야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 경로마다 키가 다르면 한 경로에서 얻은 예약을 다른 경로에서 풀 수 없다
- **검증:** 시험: 컨트롤러 1에서 키를 교체한 뒤 같은 Host Identifier를 가진 컨트롤러 2에서 새 키로 보낸 Reservation Release가 성공한다
- **출처:** S8.8.2-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SameHost.Exists and RegCmd and cmd.RREGA == 'Replace' and Done` | `SameHost.Key == cmd.NRKEY` | 증명됨 |

### NVME-RSV-037 교체에서 현재 키의 확인

**If** `cmd.IEKEY`가 0인 교체 요청을 보낸 호스트가 등록자가 아니거나 `cmd.CRKEY`가 그 호스트가 등록한 키와 다르면, 컨트롤러는 명령을 `ResvConflict` 상태로 중단해야 한다

- **분류:** 보안 · 필수 · EARS 이상 상황
- **근거:** 현재 키를 모르는 프로그램이 등록을 바꾸지 못하게 한다
- **검증:** 시험: 키 1로 등록한 뒤 CRKEY 3으로 교체를 요청하거나 비등록자가 IEKEY 0으로 교체를 요청하면 0h/83h로 끝나고 IEKEY를 1로 하면 둘 다 성공한다
- **출처:** S8.8.2-06

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RegCmd and cmd.RREGA == 'Replace' and not cmd.IEKEY and not KeyMatches` | `cqe.status`로 `ResvConflict` 보고 | 조건부 증명 |

### NVME-RSV-038 모든 등록자 예약에서 새 등록자의 지위

**While** 모든 등록자를 보유자로 하는 종류의 예약이 걸려 있는 동안, **When** Reservation Register로 호스트의 등록이나 키 교체가 성공하면, 컨트롤러는 그 호스트를 예약 보유자로 만들어야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 이 두 종류에서는 나중에 등록한 호스트도 보유자의 권한을 가진다
- **검증:** 시험: 종류 5h의 예약이 걸린 뒤 등록한 호스트의 RCSTS 비트 0이 1이다
- **출처:** X8.8.3-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RegCmd and cmd.RREGA in {'Register','Replace'} and ResvAllRegs and Done` | `Resv.HostHolds` | 조건부 증명 |

### NVME-RSV-039 등록 해제 요청의 확인

**If** 등록자가 아닌 호스트가 등록 해제를 요청하거나 `cmd.IEKEY`가 0인 등록 해제 요청의 `cmd.CRKEY`가 등록한 키와 다르면, 컨트롤러는 명령을 `ResvConflict` 상태로 중단해야 한다

- **분류:** 보안 · 필수 · EARS 이상 상황
- **근거:** 등록하지 않았거나 키를 모르는 호스트의 요청으로 상태가 바뀌면 안 된다
- **검증:** 시험: 비등록자의 RREGA 001b는 IEKEY와 관계없이 0h/83h로 끝나고 등록자는 IEKEY가 1이면 CRKEY가 달라도 성공한다
- **출처:** X8.8.4-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RegCmd and cmd.RREGA == 'Unregister' and (not pre(Resv.HostRegistered) or not cmd.IEKEY and not KeyMatches)` | `cqe.status`로 `ResvConflict` 보고 | 조건부 증명 |

### NVME-RSV-040 등록 해제의 반영

**When** RREGA가 등록 해제인 Reservation Register가 성공하면, 컨트롤러는 명령을 보낸 호스트를 등록자와 보유자에서 제외해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 등록을 해제한 호스트에 접근 권한이 남으면 안 된다
- **검증:** 시험: 등록 해제 뒤 Reservation Report에 이 호스트의 항목이 없다
- **출처:** X8.8.4-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RegCmd and cmd.RREGA == 'Unregister' and Done` | `not Resv.HostRegistered and not Resv.HostHolds` | 조건부 증명 |

### NVME-RSV-041 마지막 보유자의 등록 해제에 따른 예약 해제

**When** 유일한 보유자이거나 모든 등록자 예약의 마지막 등록자인 호스트가 등록 해제에 성공하면, 컨트롤러는 네임스페이스의 예약을 풀어야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 보유자가 없는 예약은 모든 호스트의 접근을 막는다
- **검증:** 시험: 종류 1h의 보유자가 등록을 해제하면 RTYPE이 0h가 되고 종류 5h에서는 등록자 둘 가운데 마지막 하나가 해제할 때 0h가 된다
- **출처:** X8.8.4-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RegCmd and cmd.RREGA == 'Unregister' and Done and pre(Resv.HostHolds) and (not ResvAllRegs or pre(Resv.OtherRegs) == 0)` | `Resv.Type == 'None'` | 조건부 증명 |

### NVME-RSV-042 예약 획득과 선점 요청자의 확인

**If** 등록자가 아닌 호스트가 Reservation Acquire를 보내거나 `cmd.CRKEY`가 등록한 키와 다르면, 컨트롤러는 명령을 `ResvConflict` 상태로 중단해야 한다

- **분류:** 보안 · 필수 · EARS 이상 상황
- **근거:** 획득과 선점과 선점 후 중단은 모두 자신의 키를 아는 등록자만 할 수 있다
- **검증:** 시험: RACQA의 세 동작 각각에서 비등록자의 명령과 CRKEY가 틀린 등록자의 명령이 0h/83h로 끝난다
- **출처:** S8.8.5-01, S8.8.5-02, S8.8.7-01, X8.8.3-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AcqCmd and not KeyMatches` | `cqe.status`로 `ResvConflict` 보고 | 조건부 증명 |

### NVME-RSV-043 이미 걸린 예약에 대한 획득 거부

**If** 예약이 걸려 있는 네임스페이스에 같은 종류를 이미 보유한 호스트가 아닌 요청자가 예약 획득을 요청하면, 컨트롤러는 명령을 `ResvConflict` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 네임스페이스에는 예약이 하나만 있을 수 있다
- **검증:** 시험: 호스트 A가 종류 1h를 보유할 때 등록자 B의 획득과 A의 종류 2h 획득은 0h/83h로 끝나고 A의 종류 1h 획득은 성공한다
- **출처:** X8.8.5-A, X8.8.3-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AcqCmd and cmd.RACQA == 'Acquire' and pre(Resv.Type) != 'None' and not (pre(Resv.HostHolds) and cmd.RTYPE == pre(Resv.Type))` | `cqe.status`로 `ResvConflict` 보고 | 조건부 증명 |

### NVME-RSV-044 정의되지 않은 예약 종류의 거부

**If** 새 예약을 만드는 Reservation Acquire의 `cmd.RTYPE`이 예약된 값이면, 컨트롤러는 명령을 `InvalidField` 상태로 중단해야 한다

- **분류:** 인터페이스 · 필수 · EARS 이상 상황
- **근거:** 종류를 모르는 예약의 접근 권한은 판단할 수 없다
- **검증:** 시험: RTYPE이 0h와 7h와 FFh인 획득이 모두 0h/02h로 끝나고 예약 상태가 바뀌지 않는다
- **출처:** X6.10-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `(AcqCmd and cmd.RACQA == 'Acquire' or PreemptTakes) and cmd.RTYPE == 'None'` | `cqe.status`로 `InvalidField` 보고 | 조건부 증명 |

### NVME-RSV-045 예약 획득의 반영

**When** RACQA가 획득인 Reservation Acquire가 성공하면, 컨트롤러는 명령을 보낸 호스트를 `cmd.RTYPE` 종류의 예약 보유자로 만들어야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 성공 완료 시점부터 다른 호스트의 접근이 제한되어야 한다
- **검증:** 시험: 여섯 종류 각각을 얻은 뒤 Reservation Report의 RTYPE이 요청한 값이고 RCSTS 비트 0이 1이다
- **출처:** X8.8.5-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AcqCmd and cmd.RACQA == 'Acquire' and Done` | `Resv.Type == cmd.RTYPE and Resv.HostHolds` | 조건부 증명 |

### NVME-RSV-046 예약 해제 요청의 키 확인

**If** RRELA가 해제인 Reservation Release를 보낸 호스트가 등록자가 아니거나 `cmd.CRKEY`가 등록한 키와 다르면, 컨트롤러는 명령을 `ResvConflict` 상태로 중단해야 한다

- **분류:** 보안 · 필수 · EARS 이상 상황
- **근거:** 키를 모르는 호스트가 예약을 풀지 못하게 한다
- **검증:** 시험: 비등록자의 RRELA 000b와 CRKEY가 틀린 보유자의 RRELA 000b가 0h/83h로 끝나고 예약이 그대로이다
- **출처:** S8.8.5-03, X8.8.3-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RelCmd and cmd.RRELA == 'Release' and not KeyMatches` | `cqe.status`로 `ResvConflict` 보고 | 조건부 증명 |

### NVME-RSV-047 종류가 다른 예약 해제 요청의 거부

**If** 보유자가 등록한 키와 같은 `cmd.CRKEY`로 보낸 예약 해제 요청의 `cmd.RTYPE`이 현재 예약의 종류와 다르면, 컨트롤러는 명령을 `InvalidField` 상태로 중단하는 것이 권고된다

- **분류:** 기능 · 권고 · EARS 이상 상황
- **근거:** 호스트가 생각하는 예약과 실제 예약이 다르다는 사실을 알릴 수 있다
- **검증:** 시험: 종류 1h의 보유자가 RTYPE 3h로 해제를 요청하면 0h/02h로 끝나고 예약이 그대로이다
- **출처:** X8.8.6-A, S6.12-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RelCmd and cmd.RRELA == 'Release' and KeyMatches and pre(Resv.HostHolds) and cmd.RTYPE != pre(Resv.Type)` | `cqe.status`로 `InvalidField` 보고 | 조건부 증명 |

### NVME-RSV-048 보유자의 예약 해제 반영

**When** 보유자가 보낸 예약 해제 요청이 성공하면, 컨트롤러는 예약을 풀고 보유자 지위를 지우되 이 호스트와 다른 호스트의 등록은 모두 그대로 두어야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 호스트는 같은 등록으로 예약을 다시 얻을 수 있다
- **검증:** 시험: 해제 뒤 RTYPE이 0h이고 이 호스트와 다른 모든 등록자의 항목이 키까지 그대로 남아 있다
- **출처:** X8.8.6-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RelCmd and cmd.RRELA == 'Release' and pre(Resv.HostHolds) and Done` | `Resv.Type == 'None' and not Resv.HostHolds and stable(Resv.HostRegistered) and stable(Resv.HostKey) and stable(Resv.OtherRegs)` | 조건부 증명 |

### NVME-RSV-049 보유하지 않은 예약 해제 요청의 성공

**If** 예약이 없거나 보유자가 아닌 상태에서 등록자가 등록한 키로 예약 해제를 요청하고 다른 오류가 없으면, 컨트롤러는 명령을 `Success` 상태로 완료해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 이미 풀린 예약을 다시 푸는 요청을 오류로 다루면 복구 절차가 멈춘다
- **검증:** 시험: 예약이 없을 때와 다른 호스트가 종류 1h를 보유할 때 등록자의 RRELA 000b가 모두 0h/00h로 끝난다
- **출처:** S8.8.6-01, X8.8.3-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RelCmd and ResvSupported and cmd.RRELA == 'Release' and KeyMatches and not pre(Resv.HostHolds)` | `cqe.status`로 `Success` 보고 | 조건부 증명 |

### NVME-RSV-050 보유하지 않은 예약 해제 요청의 무효과

**If** 예약이 없거나 보유자가 아닌 상태에서 등록자가 예약 해제를 요청하면, 컨트롤러는 네임스페이스의 예약과 모든 호스트의 등록과 PTPL 상태를 바꾸지 않고 예약 통지도 만들지 않아야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 보유자가 아닌 호스트의 요청으로 다른 호스트의 예약이 풀리면 안 된다
- **검증:** 시험: 호스트 A가 종류 3h를 보유할 때 등록자 B가 RRELA 000b를 보내도 RTYPE이 3h이고 두 호스트의 등록 항목이 그대로이며 어느 컨트롤러에도 새 Reservation Notification 로그가 생기지 않는다
- **출처:** S8.8.6-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RelCmd and cmd.RRELA == 'Release' and pre(Resv.HostRegistered) and not pre(Resv.HostHolds)` | `stable(Resv.Type) and stable(Resv.HostRegistered) and stable(Resv.HostHolds) and stable(Resv.HostKey) and stable(Resv.OtherRegs) and stable(FEAT.ResvPersist_PTPL) and Resv.Notice == 'None'` | 조건부 증명 |

### NVME-RSV-051 예약 제거 요청의 키 확인

**If** RRELA가 제거인 Reservation Release를 보낸 호스트가 등록자가 아니거나 `cmd.CRKEY`가 등록한 키와 다르면, 컨트롤러는 명령을 `ResvConflict` 상태로 중단해야 한다

- **분류:** 보안 · 필수 · EARS 이상 상황
- **근거:** 이 동작은 모든 호스트의 등록을 지우므로 요청자를 확인해야 한다
- **검증:** 시험: 비등록자와 CRKEY가 틀린 등록자의 RRELA 001b가 0h/83h로 끝나고 등록 목록이 그대로이다
- **출처:** S8.8.8-01, X8.8.3-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RelCmd and cmd.RRELA == 'Clear' and not KeyMatches` | `cqe.status`로 `ResvConflict` 보고 | 조건부 증명 |

### NVME-RSV-052 예약 제거의 반영

**When** RRELA가 제거인 Reservation Release가 성공하면, 컨트롤러는 예약을 풀고 요청한 호스트를 포함한 모든 호스트의 등록을 하나의 원자적 동작으로 지워야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 일부 등록만 남으면 이전 구성의 호스트가 계속 접근할 수 있다
- **검증:** 시험: 세 호스트가 등록한 상태에서 제거가 성공하면 Reservation Report의 RTYPE과 REGCTL이 모두 0이다
- **출처:** X8.8.8-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RelCmd and cmd.RRELA == 'Clear' and Done` | `Resv.Type == 'None' and not Resv.HostHolds and not Resv.HostRegistered and Resv.OtherRegs == 0` | 조건부 증명 |

### NVME-RSV-053 선점 대상이 없는 0 키의 거부

**If** 보유자가 하나인 종류의 예약이 걸려 있고 선점 요청의 `cmd.PRKEY`가 0이면서 보유자의 키와 다르면, 컨트롤러는 명령을 `InvalidField` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 0은 모든 등록자 예약에서만 모든 등록자를 뜻한다
- **검증:** 시험: 보유자의 키가 5인 종류 1h의 예약에서 PRKEY가 0인 선점이 0h/02h로 끝난다
- **출처:** X8.8.7-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `PreemptCmd and pre(Resv.Type) in {'WE','EA','WERO','EARO'} and cmd.PRKEY == 0 and not PrkeyIsHolder` | `cqe.status`로 `InvalidField` 보고 | 조건부 증명 |

### NVME-RSV-054 선점에 따른 새 예약

**When** 보유자의 키를 지정한 선점이나 모든 등록자 예약에서 0을 지정한 선점이 성공하면, 컨트롤러는 `cmd.PRKEY`가 가리키는 다른 호스트의 등록 제거와 기존 예약의 해제, 그리고 명령을 보낸 호스트가 보유하는 `cmd.RTYPE` 종류의 예약 생성을 하나의 원자적 동작으로 마쳐야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 예약이 비는 순간이 있으면 세 번째 호스트가 예약을 가로챌 수 있다. 보유자가 자신을 선점하면 등록을 유지한 채 종류만 바뀐다
- **검증:** 시험: B가 A의 키로 선점하는 동안 세 번째 호스트가 Reservation Report를 반복해도 이전 상태와 새 상태만 보인다. 새 상태에서는 RTYPE이 B가 요청한 값이고 RCSTS 비트 0이 B에서만 1이며 A의 항목이 없다. A가 자기 키로 선점하면 종류만 바뀌고 등록이 남는다
- **출처:** X8.8.7-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `PreemptTakes and Done` | `Resv.Type == cmd.RTYPE and Resv.HostHolds and stable(Resv.HostRegistered) and Resv.OtherRegs == (0 if ResvAllRegs else pre(Resv.OtherRegs) - Peer.PrkeyHits)` | 조건부 증명 |

### NVME-RSV-055 선점에 따른 다른 등록의 제거

**When** 선점이 성공하면, 컨트롤러는 `cmd.PRKEY`와 같은 키로 등록한 다른 호스트를 모두, 그리고 모든 등록자 예약에서 `cmd.PRKEY`가 0이면 다른 호스트를 전부 등록자에서 제외하되 예약도 바꾸는 선점이면 예약의 교체와 같은 원자적 동작 안에서 제외해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 실패했거나 협조하지 않는 호스트의 접근을 끊는 것이 선점의 목적이다
- **검증:** 시험: 키 5로 등록한 호스트 둘과 키 6으로 등록한 호스트 하나가 있을 때 PRKEY 5의 선점 뒤 키 6의 등록만 남는다
- **출처:** X8.8.7-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `PreemptCmd and Done and not (ResvAllRegs and cmd.PRKEY == 0)` | `Resv.OtherRegs == pre(Resv.OtherRegs) - Peer.PrkeyHits` | 조건부 증명 |
| C2 | `PreemptCmd and Done and ResvAllRegs and cmd.PRKEY == 0` | `Resv.OtherRegs == 0` | 조건부 증명 |

### NVME-RSV-056 자기 키를 지정한 등록 선점

**When** 예약을 새로 만들지 않는 선점이 `cmd.PRKEY`에 명령을 보낸 호스트 자신의 키를 지정하고 성공하면, 컨트롤러는 명령을 보낸 호스트도 등록자와 보유자에서 제외하고 남은 등록자가 없으면 예약도 풀어야 하며, 같은 Host Identifier를 쓰는 다른 컨트롤러가 그 선점을 받았어도 이 컨트롤러에서 똑같이 해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 지정한 키와 같은 키의 등록은 남기지 않는다는 규칙이 요청한 호스트에도 적용된다
- **검증:** 시험: 예약이 없는 네임스페이스에서 키 5로 등록한 호스트가 PRKEY 5로 선점하면 자신의 등록 항목이 없어진다
- **출처:** X8.8.7-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `PreemptCmd and not PreemptTakes and Done and cmd.PRKEY == pre(Resv.HostKey)` | `not Resv.HostRegistered and not Resv.HostHolds` | 조건부 증명 |
| C2 | `PreemptCmd and ResvAllRegs and cmd.PRKEY != 0 and Done and cmd.PRKEY == pre(Resv.HostKey) and pre(Resv.OtherRegs) == Peer.PrkeyHits` | `Resv.Type == 'None'` | 조건부 증명 |
| C3 | `PeerStep and SameHost.DropsReg` | `not Resv.HostRegistered and not Resv.HostHolds and implies(Resv.OtherRegs == 0, Resv.Type == 'None')` | 조건부 증명 |

### NVME-RSV-057 일치하는 등록자가 없는 선점

**If** 모든 등록자 예약이 걸려 있고 0이 아닌 `cmd.PRKEY`와 같은 키를 등록한 호스트가 하나도 없으면, 컨트롤러는 선점 명령을 `ResvConflict` 상태로 중단하는 것이 권고된다

- **분류:** 기능 · 권고 · EARS 이상 상황
- **근거:** 선점하려던 호스트가 이미 없다는 사실을 요청한 호스트가 알 수 있다
- **검증:** 시험: 종류 5h의 예약에서 아무도 쓰지 않는 키 99h로 선점하면 0h/83h로 끝난다
- **출처:** S8.8.7-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `PreemptCmd and ResvAllRegs and cmd.PRKEY != 0 and Peer.PrkeyHits == 0 and cmd.PRKEY != pre(Resv.HostKey)` | `cqe.status`로 `ResvConflict` 보고 | 조건부 증명 |

### NVME-RSV-058 중단 대상 명령의 완료를 기다리는 선점 완료

**While** RACQA가 선점과 중단인 Reservation Acquire가 선점을 수행하며 중단을 요청한 명령 가운데 완료되지 않은 것이 있는 동안, 컨트롤러는 그 Reservation Acquire를 성공이든 오류이든 어떤 상태로도 완료하지 않아야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 완료 뒤에 선점당한 호스트의 쓰기가 매체에 반영되면 새 보유자의 데이터가 손상된다. 중단을 요청받은 명령은 중단되지 않더라도 완료되기만 하면 된다
- **검증:** 시험: 선점당하는 호스트에 큰 Write 256개를 남겨 두고 선점하면 Write가 모두 완료된 뒤에만 Reservation Acquire의 완료 큐 항목이 관찰되고 그 뒤에는 해당 블록의 내용이 바뀌지 않는다
- **출처:** S8.8.7-03, S8.8.7-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AcqCmd and cmd.RACQA == 'PreemptAbort' and Peer.AbortsLeft > 0` | `not Done and (cqe.status == 'None' or stable(Resv.Type) and stable(Resv.HostHolds) and stable(Resv.HostRegistered) and stable(Resv.OtherRegs))` | 조건부 증명 |

### NVME-RSV-059 다른 호스트가 얻은 예약의 반영

**When** 다른 호스트가 예약을 얻으면, 컨트롤러는 `Resv.Type`을 새 예약의 종류로 바꾸고 모든 등록자 예약이면 등록된 이 호스트도 보유자로 다루어야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 다른 컨트롤러에서 만든 예약도 모든 경로에서 지켜야 한다
- **검증:** 시험: 컨트롤러 2에서 종류 2h를 얻은 직후 컨트롤러 1에서 보낸 다른 호스트의 Read가 0h/83h로 끝난다
- **출처:** X8.8.5-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `PeerStep and Peer.Resv == 'Acquires'` | `Resv.Type == Peer.RTYPE and Resv.HostHolds == (pre(Resv.HostRegistered) and Peer.RTYPE in {'WEAR','EAAR'})` | 조건부 증명 |

### NVME-RSV-060 다른 호스트가 푼 예약의 반영

**When** 다른 보유자의 해제나 등록 해제로 예약이 풀리면, 컨트롤러는 예약이 없는 상태로 바꾸어야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 이미 풀린 예약으로 접근을 막으면 안 된다
- **검증:** 시험: 컨트롤러 2에서 종류 1h를 해제한 직후 컨트롤러 1에서 보낸 등록자의 Write가 성공한다
- **출처:** X8.8.4-B, X8.8.6-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `PeerStep and Peer.Resv == 'Releases'` | `Resv.Type == 'None' and not Resv.HostHolds` | 조건부 증명 |

### NVME-RSV-061 다른 호스트의 예약 제거 반영

**When** 다른 호스트가 예약과 등록을 모두 제거하면, 컨트롤러는 예약을 푼 상태로 바꾸고 이 호스트의 등록을 지워야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 제거는 모든 호스트의 권한을 처음 상태로 되돌리는 동작이다
- **검증:** 시험: 컨트롤러 2에서 RRELA 001b가 성공한 뒤 컨트롤러 1의 호스트가 이전 키로 보낸 Reservation Acquire가 0h/83h로 끝난다
- **출처:** X8.8.8-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `PeerStep and Peer.Resv == 'Clears'` | `Resv.Type == 'None' and not Resv.HostHolds and not Resv.HostRegistered` | 조건부 증명 |

### NVME-RSV-062 다른 호스트의 선점으로 잃는 등록

**When** 다른 호스트의 선점이 이 호스트의 등록을 지우면, 컨트롤러는 이 호스트를 등록자와 보유자에서 제외해야 한다

- **분류:** 보안 · 필수 · EARS 이벤트
- **근거:** 선점당한 호스트의 뒤늦은 쓰기가 새 보유자의 데이터를 손상시키지 못하게 한다
- **검증:** 시험: 종류 3h에서 선점당한 호스트가 보낸 Write가 0h/83h로 끝난다
- **출처:** X8.8.7-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `PeerStep and Peer.Resv in {'PreemptsRegs','PreemptsResv'} and Peer.HitsUs` | `not Resv.HostRegistered and not Resv.HostHolds` | 조건부 증명 |

### NVME-RSV-063 다른 호스트의 선점이 만든 예약의 반영

**When** 다른 호스트의 선점이 예약을 새로 만들면, 컨트롤러는 `Resv.Type`을 새 예약의 종류로 바꾸고 모든 등록자 예약에서 등록이 남은 경우에만 이 호스트를 보유자로 다루어야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 선점은 이전 보유자의 권한을 새 예약의 규칙으로 바꾼다
- **검증:** 시험: A가 종류 3h를 보유하고 C가 다른 키로 등록한 상태에서 B가 종류 1h로 선점하면 C의 Write가 0h/83h로 끝난다
- **출처:** X8.8.7-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `PeerStep and Peer.Resv == 'PreemptsResv'` | `Resv.Type == Peer.RTYPE and Resv.HostHolds == (Resv.HostRegistered and Peer.RTYPE in {'WEAR','EAAR'})` | 조건부 증명 |

### NVME-RSV-064 예약 해제 통지

**When** 다른 호스트가 Write Exclusive도 Exclusive Access도 아닌 종류의 예약을 풀었고 이 호스트가 등록자이면, 컨트롤러는 예약 해제 통지인 `ResvReleased`를 발생시켜야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** 등록자는 통지를 받고 새 예약을 얻을 시점을 안다
- **검증:** 시험: 종류 3h가 해제되면 다른 등록자의 컨트롤러에 유형 2h의 Reservation Notification 로그가 생기고 종류 1h가 해제되면 생기지 않는다
- **출처:** X8.8.4-B, X8.8.6-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `PeerStep and Peer.Resv == 'Releases' and pre(Resv.HostRegistered) and pre(Resv.Type) not in {'WE','EA'}` | `Resv.Notice == 'ResvReleased'` | 증명됨 |

### NVME-RSV-065 등록 선점 통지

**When** 다른 호스트의 선점이 이 호스트의 등록을 지우면, 컨트롤러는 등록 선점 통지인 `RegPreempted`를 발생시켜야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** 권한을 잃은 호스트가 데이터 접근을 멈추고 복구를 시작할 수 있다
- **검증:** 시험: 선점당한 호스트의 컨트롤러에 유형 1h의 Reservation Notification 로그가 생기고 선점한 호스트의 컨트롤러에는 생기지 않는다
- **출처:** X8.8.7-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `PeerStep and Peer.Resv in {'PreemptsRegs','PreemptsResv'} and Peer.HitsUs and pre(Resv.HostRegistered)` | `Resv.Notice == 'RegPreempted'` | 증명됨 |

### NVME-RSV-066 선점으로 바뀐 예약 종류의 통지

**When** 다른 호스트의 선점으로 예약의 종류가 바뀌었고 이 호스트의 등록이 남아 있으면, 컨트롤러는 예약 해제 통지인 `ResvReleased`를 발생시켜야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** 남은 등록자의 접근 권한이 새 종류에 따라 달라진다
- **검증:** 시험: 종류 3h가 종류 1h로 선점되면 등록이 남은 호스트의 컨트롤러에 유형 2h의 로그가 생기고 종류가 그대로이면 생기지 않는다
- **출처:** X8.8.7-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `PeerStep and Peer.Resv == 'PreemptsResv' and pre(Resv.HostRegistered) and not Peer.HitsUs and Peer.RTYPE != pre(Resv.Type)` | `Resv.Notice == 'ResvReleased'` | 증명됨 |

### NVME-RSV-067 예약 선점 통지

**When** 다른 호스트가 예약과 등록을 모두 제거하여 이 호스트의 등록이 지워지면, 컨트롤러는 예약 선점 통지인 `ResvPreempted`를 발생시켜야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** 등록을 잃은 호스트가 다시 등록해야 함을 안다
- **검증:** 시험: 제거를 요청한 호스트가 아닌 모든 등록자의 컨트롤러에 유형 3h의 Reservation Notification 로그가 생긴다
- **출처:** X8.8.8-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `PeerStep and Peer.Resv == 'Clears' and pre(Resv.HostRegistered)` | `Resv.Notice == 'ResvPreempted'` | 증명됨 |

### NVME-RSV-068 조건을 갖춘 등록 명령의 성공

**If** 등록하지 않은 호스트의 등록이나 같은 키의 재등록, `cmd.IEKEY`가 1이거나 키가 맞는 교체, 그리고 등록자가 `cmd.IEKEY`를 1로 하거나 맞는 키로 보낸 등록 해제를 받았고 다른 오류가 없으면, 컨트롤러는 명령을 `Success` 상태로 완료해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 교체를 비등록자라는 이유로 거부하거나 등록을 자원 부족으로 거부하면 호스트가 접근 권한을 복구할 수 없다
- **검증:** 시험: 비등록자의 RREGA 000b와 같은 키의 재등록과 비등록자가 IEKEY 1로 보낸 RREGA 010b와 CRKEY가 틀린 등록자가 IEKEY 1로 보낸 RREGA 001b가 모두 0h/00h로 끝난다
- **출처:** S8.8.2-05, X8.8.2-A, X8.8.4-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RegCmd and ResvSupported and cmd.OtherwiseOk and cmd.RREGA == 'Register' and (not pre(Resv.HostRegistered) or cmd.NRKEY == pre(Resv.HostKey))` | `cqe.status`로 `Success` 보고 | 조건부 증명 |
| C2 | `RegCmd and ResvSupported and cmd.OtherwiseOk and cmd.RREGA == 'Replace' and (cmd.IEKEY or KeyMatches)` | `cqe.status`로 `Success` 보고 | 조건부 증명 |
| C3 | `RegCmd and ResvSupported and cmd.OtherwiseOk and cmd.RREGA == 'Unregister' and pre(Resv.HostRegistered) and (cmd.IEKEY or KeyMatches)` | `cqe.status`로 `Success` 보고 | 조건부 증명 |

### NVME-RSV-069 조건을 갖춘 예약 획득의 성공

**If** 등록자가 맞는 키로 예약이 없는 네임스페이스의 예약을 얻으려 하거나 보유자가 이미 보유한 것과 같은 종류를 다시 얻으려 하고 다른 오류가 없으면, 컨트롤러는 명령을 `Success` 상태로 완료해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 완료를 받지 못해 같은 획득을 다시 보낸 보유자가 오류를 받으면 예약을 잃은 것으로 잘못 판단한다
- **검증:** 시험: 예약이 없을 때 등록자의 종류 1h 획득이 0h/00h로 끝나고 같은 명령을 바로 다시 보내도 0h/00h로 끝나며 예약이 그대로이다
- **출처:** X8.8.5-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AcqCmd and ResvSupported and cmd.OtherwiseOk and cmd.RACQA == 'Acquire' and KeyMatches and cmd.RTYPE != 'None' and (pre(Resv.Type) == 'None' or pre(Resv.HostHolds) and cmd.RTYPE == pre(Resv.Type))` | `cqe.status`로 `Success` 보고 | 조건부 증명 |

### NVME-RSV-070 키 교체와 예약의 독립

**When** RREGA가 교체인 Reservation Register가 성공하면, 컨트롤러는 네임스페이스에 걸린 예약의 종류와 보유자를 바꾸지 않아야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 키를 주기적으로 바꾸는 호스트가 그때마다 예약을 잃으면 공유 데이터가 보호되지 않는다
- **검증:** 시험: 종류 1h의 보유자가 키 1을 키 2로 교체한 뒤에도 RTYPE이 1h이고 RCSTS 비트 0이 이 호스트에서 1이다
- **출처:** X8.8.2-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RegCmd and cmd.RREGA == 'Replace' and Done` | `stable(Resv.Type) and (ResvAllRegs or stable(Resv.HostHolds))` | 조건부 증명 |

### NVME-RSV-071 조건을 갖춘 선점과 해제와 제거의 성공

**If** 등록자가 맞는 키로 보낸 선점이나 제거, 그리고 보유자가 맞는 키와 현재 종류로 보낸 해제에 거부할 조건이 없으면, 컨트롤러는 명령을 `Success` 상태로 완료해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 조건을 갖춘 선점이 거부되면 고장 난 호스트가 가진 예약을 복구할 방법이 없다
- **검증:** 시험: 보유자의 해제와 등록자의 제거와 다른 보유자의 키를 지정한 선점이 0h/00h로 끝난다. 선점 후 중단은 남은 명령이 모두 완료된 뒤에 0h/00h로 끝난다
- **출처:** X8.8.6-A, X8.8.7-A, X8.8.8-A, X8.8.3-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RelCmd and ResvSupported and cmd.OtherwiseOk and cmd.RRELA == 'Release' and KeyMatches and pre(Resv.HostHolds) and cmd.RTYPE == pre(Resv.Type)` | `cqe.status`로 `Success` 보고 | 조건부 증명 |
| C2 | `RelCmd and ResvSupported and cmd.OtherwiseOk and cmd.RRELA == 'Clear' and KeyMatches` | `cqe.status`로 `Success` 보고 | 조건부 증명 |
| C3 | `PreemptCmd and ResvSupported and cmd.OtherwiseOk and KeyMatches and not (cmd.RACQA == 'PreemptAbort' and Peer.AbortsLeft > 0) and (PreemptTakes and cmd.RTYPE != 'None' or not PreemptTakes and cmd.PRKEY != 0 and (not ResvAllRegs or Peer.PrkeyHits > 0 or cmd.PRKEY == pre(Resv.HostKey)))` | `cqe.status`로 `Success` 보고 | 조건부 증명 |

### NVME-RSV-072 선점당한 호스트의 명령 중단 요청

**When** 다른 컨트롤러가 받은 RACQA 010b의 선점이, 다른 호스트가 요청했든 같은 호스트가 요청했든, 이 컨트롤러와 연관된 호스트의 예약이나 등록을 지우면, 컨트롤러는 대상 네임스페이스에 보낸 명령 가운데 처리하고 있던 명령 전부의 중단을 시도해야 한다

- **분류:** 안전 · 필수 · EARS 이벤트
- **근거:** 선점당한 호스트의 쓰기가 남아 있으면 새 보유자가 복구한 데이터를 덮어쓴다
- **검증:** 시험: 선점당하는 호스트가 대상 네임스페이스와 다른 네임스페이스에 Write를 128개씩 남겨 둔 상태에서 선점하면 대상 네임스페이스의 Write는 모두 0h/07h나 0h/00h로 선점 완료 전에 끝나고 다른 네임스페이스의 Write는 모두 0h/00h로 끝난다
- **출처:** X8.8.7-C

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `PeerStep and Peer.Resv in {'PreemptsRegs','PreemptsResv'} and Peer.WithAbort and Peer.HitsUs and pre(Resv.HostRegistered)` | `Resv.AbortsAsked == Peer.InFlightHere` | 증명됨 |
| C2 | `PeerStep and SameHost.DropsReg and Peer.WithAbort` | `Resv.AbortsAsked == Peer.InFlightHere` | 증명됨 |

### NVME-RSV-081 자기 등록을 지운 선점과 중단의 명령 중단

**When** RACQA 010b로 요청한, 예약을 새로 만들지 않는 선점이 `cmd.PRKEY`에 명령을 보낸 호스트 자신의 키를 지정하고 성공하면, 컨트롤러는 대상 네임스페이스에 보낸 다른 명령 가운데 처리하고 있던 명령 전부의 중단을 시도해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 등록이 없어진 호스트의 쓰기가 뒤늦게 매체에 반영되지 않게 한다
- **검증:** 시험: 보유자가 아닌 등록자가 큰 Write 32개를 남겨 두고 RACQA 010b로 자기 키를 선점하면 남은 Write가 모두 끝난 뒤에 명령이 완료되고 하나 이상이 0h/07h로 끝난다
- **출처:** X8.8.7-C

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `PreemptCmd and cmd.RACQA == 'PreemptAbort' and not PreemptTakes and Done and cmd.PRKEY == pre(Resv.HostKey)` | `Resv.OwnAborts == Resv.OwnInFlight` | 증명됨 |

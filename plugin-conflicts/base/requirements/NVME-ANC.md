# NVME-ANC ANA 상태마다의 명령 처리

ANA Change나 ANA Persistent Loss 상태에서 네임스페이스를 지정하지 않은 Admin 명령과 저장을 요청한 Set Features와 연결 요청의 처리, 그리고 완료 항목의 재시도 표시를 정합니다 (제품 규칙).

## 요구사항

### NVME-ANC-001 ANA Persistent Loss로 중단한 명령의 재시도 금지 표시

**When** ANA Persistent Loss 때문에 명령을 `AnaPersistentLoss` 상태(3h/01h)로 중단하면, **If** 시간이 제한된 오류 복구 때문에 중단하는 것이 아니면, 컨트롤러는 `cqe.DNR`을 1로 설정해야 한다

- **분류:** 데이터 · 필수 · EARS 복합
- **근거:** 이 상태는 풀리지 않으므로 같은 컨트롤러로 다시 보내도 성공하지 않는다
- **검증:** 시험: ANA Persistent Loss인 그룹의 네임스페이스에 보낸 Read와 Write와 Format NVM이 모두 3h/01h와 DNR 1로 끝난다

### NVME-ANC-002 모든 그룹이 ANA Persistent Loss일 때의 기능 설정

**If** 컨트롤러에 연결된 네임스페이스가 있는 ANA 그룹이 모두 ANA Persistent Loss 상태일 때 NSID가 0h인 `SetFeatures` 명령을 받으면, 컨트롤러는 Number of Queues(07h)나 Asynchronous Event Configuration(0Bh)을 포함해 기능의 종류와 관계없이 명령을 `AnaPersistentLoss` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** ANA Change나 ANA Persistent Loss인 그룹이 명령을 막는 그룹이며, 연결된 네임스페이스가 없는 그룹은 명령의 처리와 관계없으므로 세지 않는다. 이 컨트롤러로 쓸 수 있는 네임스페이스가 하나도 남지 않은 때이다
- **검증:** 시험: 연결된 네임스페이스가 있는 두 그룹이 모두 ANA Persistent Loss인 컨트롤러에서 기능 07h와 0Bh를 NSID 0h로 설정하면 3h/01h로 끝난다

### NVME-ANC-003 모든 그룹이 ANA Persistent Loss일 때의 기능 조회

**If** 컨트롤러에 연결된 네임스페이스가 있는 ANA 그룹이 모두 ANA Persistent Loss 상태일 때 NSID가 0h이고 기능 05h, 0Ah, 82h, 83h 가운데 하나를 지정한 `GetFeatures` 명령을 받으면, 컨트롤러는 명령을 `AnaPersistentLoss` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 이 기능들은 ANA Persistent Loss에서 쓸 수 없다. 연결된 네임스페이스가 없는 그룹은 명령의 처리와 관계없으므로 세지 않는다
- **검증:** 시험: 연결된 네임스페이스가 있는 그룹이 모두 ANA Persistent Loss인 컨트롤러에서 기능 0Ah를 NSID 0h로 조회하면 3h/01h로 끝나고 기능 0Bh를 조회하면 성공한다

### NVME-ANC-004 모든 그룹이 막히고 ANA Change가 있을 때의 기능 명령

**If** 컨트롤러에 연결된 네임스페이스가 있는 ANA 그룹이 모두 ANA Change나 ANA Persistent Loss 상태이고 그 가운데 ANA Change인 그룹이 하나라도 있을 때, NSID가 0h이고 기능 05h, 0Ah, 82h, 83h 가운데 하나를 지정한 `SetFeatures`나 `GetFeatures` 명령을 받으면, 컨트롤러는 명령을 `AnaTransition` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 이 기능들은 ANA Change에서 쓸 수 없고 ANA Change는 곧 끝나는 상태이므로 호스트가 다시 보내면 된다
- **검증:** 시험: 연결된 네임스페이스가 있는 두 그룹이 ANA Change와 ANA Persistent Loss인 컨트롤러에서 기능 0Ah를 NSID 0h로 설정하거나 조회하면 3h/03h로 끝난다

### NVME-ANC-005 막히지 않은 그룹이 있을 때의 기능 명령

**If** 컨트롤러에 연결된 네임스페이스가 있는 ANA 그룹 가운데 ANA Change도 ANA Persistent Loss도 아닌 그룹이 하나라도 있을 때 NSID가 0h인 `SetFeatures`나 `GetFeatures` 명령을 받으면, 컨트롤러는 ANA 상태를 이유로 명령을 중단하지 않아야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 한 그룹 때문에 다른 그룹을 쓰는 호스트의 설정까지 막지 않는다
- **검증:** 시험: 연결된 두 그룹 가운데 하나만 ANA Persistent Loss일 때 기능 0Bh를 NSID 0h로 설정하고 조회하면 모두 성공한다

### NVME-ANC-006 네임스페이스를 지정하지 않는 Admin 명령의 ANA 상태 무관

**When** NSID가 0h인 네임스페이스 생성(`NsMgmt`)이나 `SelfTest`나 `SecSend`나 `SecReceive` 명령 또는 `Sanitize` 명령을 처리하면, 컨트롤러는 ANA 상태를 이유로 명령을 중단하지 않아야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 이 명령들은 대상 네임스페이스를 지정하지 않으므로 어느 ANA 그룹의 상태에도 걸리지 않는다
- **검증:** 시험: 연결된 모든 그룹이 ANA Persistent Loss인 컨트롤러에서 다섯 명령을 각각 보내면 3h/01h와 3h/03h가 나오지 않는다

### NVME-ANC-007 전이하는 동안 온 Sanitize의 기다림

**While** NVM 서브시스템에서 ANA 상태 전이(처리 중이던 I/O를 기다리기 시작한 때부터 새 상태에 들어가거나 이전 상태로 돌아갈 때까지)가 진행 중이고 Controller Level Reset이 일어나지 않는 동안, **When** 어느 컨트롤러로든 `Sanitize` 명령이 오거나 앞서 온 `Sanitize` 명령이 미루어져 있으면, NVM 서브시스템은 그 명령을 처리하지 않고 미루어 두어야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 전이하면서 캐시를 매체에 기록하고 내부 경로를 바꾸는 일과 데이터를 지우는 일이 겹치지 않게 한다
- **검증:** 시험: 캐시 정리에 3초가 걸리는 전이를 시작하고 1초 뒤에 다른 컨트롤러로 Sanitize를 보내면 전이가 끝나기 전에는 완료되지 않고 로그 81h도 바뀌지 않는다

### NVME-ANC-008 전이가 끝난 뒤의 Sanitize 처리

**When** NVM 서브시스템에서 진행 중인 ANA 상태 전이가 없게 되면, NVM 서브시스템은 미루어 둔 `Sanitize` 명령을 더 미루지 않도록 미루는 상태(`San.Waiting`)를 끝내야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 기다림은 전이가 끝날 때까지이므로 끝난 뒤에도 미루면 호스트의 명령이 시간 초과로 끝난다
- **검증:** 시험: 전이하는 동안 보낸 Sanitize가 전이가 끝난 뒤 성공으로 완료되고 로그 81h의 SSTAT 비트 2:0이 010b이다

### NVME-ANC-009 ANA Persistent Loss인 컨트롤러로의 연결 거부

**If** 앞선 목록 항목이 모두 처리된 Namespace Attachment 명령이 이번 항목에서, 그 네임스페이스가 속한 ANA 그룹에 대해 ANA Persistent Loss 상태이고 아직 연결되지 않은 컨트롤러의 연결을 요청하면, 컨트롤러는 명령을 받은 컨트롤러가 어느 것이든 명령을 `AnaAttachFailed` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 연결해도 접근할 수 없는 경로를 호스트가 쓸 수 있는 경로로 오해하지 않는다
- **검증:** 시험: 컨트롤러 1이 ANA Persistent Loss일 때 컨트롤러 1을 연결하는 명령을 컨트롤러 2와 Administrative 컨트롤러로 각각 보내면 모두 1h/25h로 끝난다

### NVME-ANC-010 ANA Change에서 저장을 요청한 기능 설정

**If** 저장할 수 있는 기능에 `cmd.SV`가 1인 `SetFeatures` 명령을, 명령이 지정한 네임스페이스(NSID가 FFFFFFFFh이면 연결된 네임스페이스 가운데 하나라도)가 ANA Change 상태일 때 받거나, NSID가 0h이고 연결된 네임스페이스가 있는 ANA 그룹이 모두 ANA Change나 ANA Persistent Loss이며 그 가운데 ANA Change가 있을 때 받으면, 컨트롤러는 명령을 `AnaTransition` 상태로 중단하고 `FidNotSaveable` 상태를 쓰지 않아야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 잠깐의 상태이므로 기능을 영영 저장할 수 없다고 알리면 호스트가 다시 시도하지 않는다
- **검증:** 시험: 저장할 수 있는 기능 05h를 SV 1로 설정하면 그 네임스페이스가 ANA Change인 동안 3h/03h로 끝난다. 저장할 수 없는 기능 84h를 SV 1로 설정하면 1h/0Dh로 끝난다

### NVME-ANC-011 중단한 기능 설정의 값 유지

**When** ANA 상태 때문에 `SetFeatures` 명령을 `AnaTransition`이나 `AnaPersistentLoss` 상태로 중단하면, 컨트롤러는 모든 기능의 현재 값(`FV.Current`)과 저장 값(`FV.Saved`)을 바꾸지 않아야 한다

- **분류:** 신뢰성 · 필수 · EARS 이벤트
- **근거:** 실패로 끝난 명령이 설정을 일부라도 바꾸면 호스트가 아는 값과 실제 값이 달라진다
- **검증:** 시험: ANA Change인 동안 3h/03h로 끝난 Set Features의 앞과 뒤에 Get Features로 읽은 현재 값과 저장 값이 같다

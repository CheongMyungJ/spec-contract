<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# NVME-AER 비동기 이벤트 요청과 처리

Asynchronous Event Request 명령의 접수와 완료, 완료 항목의 내용, 이벤트를 간직하고 가리는 규칙, 이벤트를 보내지 않는 조건, 호스트의 처리 순서를 정합니다 (5.2, 7.7).

상태: active · 요구사항 32개 · 계약이 있는 요구사항 31개

## 요구사항

### NVME-AER-001 남아 있는 이벤트 요청의 수

**When** `AER` 명령을 받아들이거나 이벤트를 보고하면, 컨트롤러는 `AER.Outstanding`을 받아들인 요청마다 1 늘리고 보고한 이벤트마다 1 줄여야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 이벤트 하나는 요청 하나를 완료해서만 전달되므로 남은 요청 수가 곧 전달할 수 있는 이벤트 수이다
- **검증:** 시험: 요청 4개를 보낸 뒤 서로 다른 유형의 이벤트 2개를 일으키면 완료가 2개이고 남은 요청으로 이벤트를 2개 더 받을 수 있다
- **출처:** X5.2-D

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AerAccepted and AE.Reports == 'None'` | `AER.Outstanding == pre(AER.Outstanding) + 1` | 조건부 증명 |
| C2 | `AerAccepted and AE.Reports != 'None'` | `AER.Outstanding == pre(AER.Outstanding)` | 조건부 증명 |
| C3 | `not AerAccepted and AE.Reports != 'None' and not AnyReset` | `AER.Outstanding == pre(AER.Outstanding) - 1` | 조건부 증명 |

### NVME-AER-002 이벤트 요청 수의 한계

**If** 남아 있는 요청의 수가 이미 `IDC.AERL`에 1을 더한 값일 때 `AER` 명령을 더 받으면, 컨트롤러는 명령을 `AerLimit` 상태로 완료해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 요청을 간직할 자리는 정해져 있고 AERL은 0부터 세는 값이다
- **검증:** 시험: AERL이 3인 장치에서 다섯 번째 요청만 1h/05h로 바로 끝난다
- **출처:** X5.2-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'AER' and pre(AER.Outstanding) > IDC.AERL` | `cqe.status`로 `AerLimit` 보고 | 조건부 증명 |

### NVME-AER-003 완료되지 않은 이벤트 요청의 기다림

호스트는 `AER` 명령을 완료가 늦다는 이유로 실패 처리하지 않는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 상시
- **근거:** 이 명령은 보고할 이벤트가 생길 때까지 완료되지 않는 것이 정상이며 시간 제한이 없다
- **검증:** 시험: 이벤트 없이 24시간을 두어도 드라이버가 요청을 중단하거나 컨트롤러를 리셋하지 않는다
- **출처:** S5.2-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `Host.TimedOutOp != 'AER'` | 증명됨 |

### NVME-AER-004 이벤트가 있을 때만 하는 요청 완료

**When** `AER` 명령을 성공으로 완료하면, 컨트롤러는 그 완료로 이벤트 하나를 보고하는 것이 권고된다

- **분류:** 기능 · 권고 · EARS 이벤트
- **근거:** 내용 없는 완료는 호스트가 해석할 수 없고 요청만 소모한다
- **검증:** 시험: 성공으로 끝난 모든 요청의 Dword 0이 정의된 이벤트 유형과 로그 번호를 담고 있다
- **출처:** S5.2-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'AER' and Done` | `AE.Reports != 'None'` | 조건부 증명 |

### NVME-AER-005 발생한 이벤트의 보고

**While** Controller Level Reset이 일어나지 않고, 완료되지 않은 `AER` 명령이 있거나 유형이 가려지지 않은 이벤트를 간직해 두지 않은 채로 새 `AER` 명령을 지금 받아들이는 중이며, 그 이벤트 유형이 가려지지 않은 동안, **When** 보고가 켜진 이벤트(LBA Status Information Alert는 보낼 조건이 채워진 경우만)가 발생하면, 컨트롤러는 남아 있는 요청 하나를 완료하여 발생한 그 이벤트를 보고하는 것이 권고된다

- **분류:** 기능 · 권고 · EARS 복합
- **근거:** 호스트가 주기적으로 로그를 읽지 않아도 상태 변화를 알 수 있다
- **검증:** 시험: 요청을 하나 보낸 뒤 온도 임계값을 현재 온도 아래로 낮추면 온도 이벤트가 보고된다
- **출처:** S5.2-01, X5.2-D, S8.15-10

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AE.Raised == AE.Watch and AeOn and pre(AE.Blocking) == 'None' and (AerRoom or (AerAccepted and not pre(AE.WatchRetained) and AE.OtherRetained == 'None')) and (AE.Watch != 'LbaStatusAlert' or LsiReportable) and not AnyReset` | `AE.Reports == AE.Watch` | 조건부 증명 |

### NVME-AER-031 Sanitize 완료 이벤트의 보고

**While** 완료되지 않은 `AER` 명령이 있고 그 이벤트 유형이 가려지지 않았으며 Controller Level Reset이 일어나지 않는 동안, **When** 보고가 켜진, 이 컨트롤러가 받은 명령으로 시작한 Sanitize 작업의 완료 이벤트가 발생하면, 컨트롤러는 남아 있는 요청 하나를 완료하여 그 이벤트를 보고해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 호스트가 로그를 되풀이해 읽지 않고도 작업이 끝난 것을 안다
- **검증:** 시험: 요청 하나를 남겨 두고 시작한 Sanitize 작업이 끝나면 그 요청이 유형 110b와 로그 식별자 81h로 완료된다
- **출처:** S8.15-10

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(San.BegunHere) and AE.Raised == AE.Watch and AE.Watch in {'SanitizeCompleted','SanitizeUnexpectedDealloc'} and AeOn and pre(AE.Blocking) == 'None' and AerRoom and not AnyReset` | `AE.Reports == AE.Watch` | 조건부 증명 |

### NVME-AER-027 완료 항목의 이벤트 유형

**When** 이벤트를 보고하면, 컨트롤러는 완료 항목 Dword 0의 비트 2~0에 이벤트의 유형 번호를 넣어야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 호스트는 유형을 알아야 정보 필드를 어느 표로 해석할지 정한다
- **검증:** 시험: 오류와 SMART와 알림과 NVM Command Set 고유와 공급사 고유 이벤트를 일으키면 비트 2~0이 각각 0과 1과 2와 6과 7이다
- **출처:** X5.2-E, S8.15-10

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AE.Reports in {'InvalidRegister','InvalidDoorbell','DiagFailure','PersistentInternal','TransientInternal','FwLoadError'}` | `cqe.AeType == 0` | 조건부 증명 |
| C2 | `AE.Reports in {'Reliability','TempThreshold','SpareBelow'}` | `cqe.AeType == 1` | 조건부 증명 |
| C3 | `AE.Reports in {'NsAttrChanged','FwActivationStarting','TelemetryChanged','AnaChange','PredLatEvent','LbaStatusAlert','EnduranceEvent'}` | `cqe.AeType == 2` | 조건부 증명 |
| C4 | `AE.Reports in {'ResvLogAvail','SanitizeCompleted','SanitizeUnexpectedDealloc'}` | `cqe.AeType == 6` | 조건부 증명 |
| C5 | `AE.Reports == 'VendorEvent'` | `cqe.AeType == 7` | 조건부 증명 |

### NVME-AER-028 완료 항목의 이벤트 정보

**When** 규격이 정의한 이벤트를 보고하면, 컨트롤러는 완료 항목 Dword 0의 비트 15~8에 유형별 표가 그 이벤트에 정한 값을 넣어야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 같은 유형 안에서 어떤 일이 생겼는지를 이 값만이 구별한다
- **검증:** 시험: Figure 147~150에 있는 19개 이벤트를 하나씩 일으키면 비트 15~8이 표의 값과 모두 같다
- **출처:** X5.2-E, S8.15-10

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AE.Reports in {'InvalidRegister','Reliability','NsAttrChanged','ResvLogAvail'}` | `cqe.AeInfo == 0` | 조건부 증명 |
| C2 | `AE.Reports in {'InvalidDoorbell','TempThreshold','FwActivationStarting','SanitizeCompleted'}` | `cqe.AeInfo == 1` | 조건부 증명 |
| C3 | `AE.Reports in {'DiagFailure','SpareBelow','TelemetryChanged','SanitizeUnexpectedDealloc'}` | `cqe.AeInfo == 2` | 조건부 증명 |
| C4 | `AE.Reports in {'PersistentInternal','AnaChange'}` | `cqe.AeInfo == 3` | 조건부 증명 |
| C5 | `AE.Reports in {'TransientInternal','PredLatEvent'}` | `cqe.AeInfo == 4` | 조건부 증명 |
| C6 | `AE.Reports in {'FwLoadError','LbaStatusAlert'}` | `cqe.AeInfo == 5` | 조건부 증명 |
| C7 | `AE.Reports == 'EnduranceEvent'` | `cqe.AeInfo == 6` | 조건부 증명 |

### NVME-AER-029 완료 항목의 로그 식별자

**When** 규격이 정의한 이벤트를 보고하면, 컨트롤러는 완료 항목 Dword 0의 비트 23~16에 그 이벤트를 지우려면 읽어야 하는 로그의 식별자를 넣어야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 호스트가 엉뚱한 로그를 읽으면 이벤트가 지워지지 않아 같은 유형이 계속 가려진다
- **검증:** 시험: 보고된 식별자의 로그를 RAE 0으로 읽으면 이벤트마다 같은 유형의 다음 이벤트가 다시 보고된다
- **출처:** X5.2-E, S8.15-10

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AE.Reports in {'InvalidRegister','InvalidDoorbell','DiagFailure','PersistentInternal','TransientInternal','FwLoadError'}` | `cqe.AeLid == 'Error'` | 조건부 증명 |
| C2 | `AE.Reports in {'Reliability','TempThreshold','SpareBelow'}` | `cqe.AeLid == 'Smart'` | 조건부 증명 |
| C3 | `AE.Reports == 'NsAttrChanged'` | `cqe.AeLid == 'ChangedNs'` | 조건부 증명 |
| C4 | `AE.Reports == 'FwActivationStarting'` | `cqe.AeLid == 'FwSlot'` | 조건부 증명 |
| C5 | `AE.Reports == 'TelemetryChanged'` | `cqe.AeLid == 'TelemetryCtrl'` | 조건부 증명 |
| C6 | `AE.Reports == 'AnaChange'` | `cqe.AeLid == 'ANA'` | 조건부 증명 |
| C7 | `AE.Reports == 'PredLatEvent'` | `cqe.AeLid == 'PredLatEvent'` | 조건부 증명 |
| C8 | `AE.Reports == 'LbaStatusAlert'` | `cqe.AeLid == 'LbaStatus'` | 조건부 증명 |
| C9 | `AE.Reports == 'EnduranceEvent'` | `cqe.AeLid == 'EnduranceEvent'` | 조건부 증명 |
| C10 | `AE.Reports == 'ResvLogAvail'` | `cqe.AeLid == 'ResvNotification'` | 조건부 증명 |
| C11 | `AE.Reports in {'SanitizeCompleted','SanitizeUnexpectedDealloc'}` | `cqe.AeLid == 'SanitizeStatus'` | 조건부 증명 |

### NVME-AER-006 리셋에서 이벤트 요청의 중단

**When** Controller Level Reset이 일어나면, 컨트롤러는 완료되지 않은 `AER` 명령을 모두 중단하여 `AER.Outstanding`을 0으로 만들어야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 리셋은 처리 중인 모든 명령을 멈춘다
- **검증:** 시험: 요청 4개를 남긴 채 리셋한 뒤 AERL이 3인 장치에 요청 4개를 다시 보내도 1h/05h가 나오지 않는다
- **출처:** X7.3.2-A, S5.2-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AnyReset` | `AER.Outstanding == 0` | 조건부 증명 |

### NVME-AER-007 리셋으로 중단된 요청의 완료 항목

**When** Controller Level Reset이 일어나면, 컨트롤러는 남아 있던 `AER` 명령에 대한 완료 큐 항목을 상태 코드와 관계없이 하나도 게시하지 않는 것이 권고된다

- **분류:** 기능 · 권고 · EARS 이벤트
- **근거:** 호스트가 리셋 과정에서 큐 메모리를 회수했을 수 있다
- **검증:** 시험: 요청 4개를 남긴 채 CC.EN을 지우면 Admin 완료 큐 메모리에 새 항목이 쓰이지 않는다
- **출처:** S5.2-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AnyReset` | `AER.CqesPosted == 0 and AE.Reports == 'None'` | 조건부 증명 |

### NVME-AER-008 뜻하지 않은 할당 해제 이벤트의 지원

**Where** Sanitize Config 기능을 지원하는 경우, 컨트롤러는 뜻하지 않은 할당 해제를 동반한 Sanitize 완료 이벤트(`Impl.AE_SanUnexpDealloc`)를 지원해야 한다

- **분류:** 기능 · 필수 · EARS 선택 기능
- **근거:** 이 기능은 할당 해제 금지 요청을 어떻게 처리할지 정하므로 어겨졌을 때 알릴 수단이 필요하다
- **검증:** 시험: 기능 17h의 Get Features가 성공하는 장치에서 할당 해제가 생기는 조건으로 Sanitize를 실행하면 이벤트 정보 02h가 보고된다
- **출처:** S5.2-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `FCAP.SanitizeConfig_Supported` | `Impl.AE_SanUnexpDealloc` | 증명됨 |

### NVME-AER-009 지속되는 상태의 반복 보고 방지

**While** 보고된 이벤트를 일으킨 상태가 그대로 남아 있는 동안, **When** `AER` 명령을 다시 제출하면, 호스트는 그 전에 이벤트의 임계값을 옮기거나 그 이벤트의 보고를 꺼 두는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 복합
- **근거:** 그대로 두면 로그를 읽을 때마다 같은 이벤트가 다시 보고된다
- **검증:** 시험: 온도가 임계값을 넘은 채로 10분을 두어도 온도 이벤트가 한 번만 처리된다
- **출처:** S5.2-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'AER' and AE.WatchPersists` | `Host.ThresholdMoved or not Host.WatchEnabled` | 증명됨 |

### NVME-AER-010 보고할 요청이 없는 이벤트의 간직

**While** 완료되지 않은 `AER` 명령이 없고 그 이벤트 유형이 가려지지 않았으며 Controller Level Reset이 일어나지 않는 동안, **When** 보고가 켜진 이벤트가 발생하면, 컨트롤러는 그 이벤트의 정보를 간직하거나 이번에 받아들이는 `AER` 명령으로 바로 보고하는 것이 권고된다

- **분류:** 기능 · 권고 · EARS 복합
- **근거:** 호스트가 다음 요청을 보내기 전에 생긴 이벤트를 잃지 않는다
- **검증:** 시험: 요청이 없는 상태에서 온도 이벤트를 일으킨 뒤 요청을 보내면 바로 온도 이벤트로 완료된다
- **출처:** S5.2-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AE.Raised == AE.Watch and AeOn and not AerRoom and not AnyReset and pre(AE.Blocking) == 'None'` | `AE.WatchRetained or AE.Reports == AE.Watch` | 조건부 증명 |

### NVME-AER-011 간직한 이벤트의 사용

**While** 보고가 켜진 이벤트를 간직해 두었고 그 유형이 가려지지 않은 동안, **When** 다음 `AER` 명령을 받아들이면, 컨트롤러는 간직해 둔 이벤트(LBA Status Information Alert는 보낼 조건이 채워진 경우만) 가운데 하나로 응답하는 것이 권고된다

- **분류:** 기능 · 권고 · EARS 복합
- **근거:** 간직한 정보는 다음 요청의 응답으로 쓰기 위한 것이며 한 번만 보고한다
- **검증:** 시험: 간직된 온도 이벤트가 있을 때 요청 두 개를 보내면 첫 요청만 온도 이벤트로 완료된다
- **출처:** S5.2-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AerAccepted and pre(AE.WatchRetained) and pre(AE.Blocking) == 'None' and AeOn and (AE.Watch != 'LbaStatusAlert' or LsiReportable)` | `AE.Reports == AE.Watch or (AE.OtherRetained != 'None' and AE.Reports == AE.OtherRetained)` | 조건부 증명 |

### NVME-AER-032 남아 있는 요청에 의한 간직한 이벤트의 보고

**While** 완료되지 않은 `AER` 명령이 남아 있고, 보고가 켜진 이벤트(LBA Status Information Alert는 보낼 조건이 채워진 경우만)를 간직해 두었으며, 그 유형이 가려지지 않은 동안, **If** 그 이벤트가 로그 읽기나 Controller Level Reset으로 지워지지 않고, 새로 시작된 Sanitize 작업보다 앞선 Sanitize 완료 이벤트도 아니면, 컨트롤러는 남아 있는 요청 하나를 완료하여, 간직해 둔 이벤트나 새로 발생한 이벤트 가운데 하나를 보고하는 것이 권고된다

- **분류:** 기능 · 권고 · EARS 복합
- **근거:** 보고가 미루어지면 호스트는 요청을 남겨 두고도 상태 변화를 알지 못한다
- **검증:** 시험: 요청이 없을 때 같은 유형의 이벤트 두 가지를 일으키고 요청 두 개를 보내면 하나만 완료된다. 보고된 이벤트의 로그를 RAE 0으로 읽으면 새 이벤트가 없어도 남은 요청이 다른 이벤트로 완료된다
- **출처:** S5.2-01, X5.2-D

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AerRoom and pre(AE.WatchRetained) and pre(AE.Blocking) == 'None' and AeOn and (AE.Watch != 'LbaStatusAlert' or LsiReportable) and not AeClearsWatch and not AnyReset and not (SanBegins and AE.Watch in {'SanitizeCompleted','SanitizeUnexpectedDealloc'})` | `AE.Reports == AE.Watch or (AE.OtherRetained != 'None' and AE.Reports == AE.OtherRetained) or (AE.Raised != 'None' and AE.Reports == AE.Raised)` | 조건부 증명 |

### NVME-AER-030 보고한 이벤트의 간직 종료

**When** 새로 받아들인 `AER` 명령이나 이미 남아 있던 `AER` 명령으로 간직해 둔 이벤트를 보고하면, 컨트롤러는 그 이벤트의 간직을 끝내는 것이 권고된다

- **분류:** 기능 · 권고 · EARS 이벤트
- **근거:** 호스트가 이미 처리한 사건을 새 사건으로 오해하지 않는다
- **검증:** 시험: `AER` 명령이 없을 때 이벤트를 하나 만들고 `AER` 명령 두 개를 차례로 보내면 첫 명령만 완료되고 둘째 명령은 새 사건이 생길 때까지 남는다
- **출처:** S5.2-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AE.Reports == AE.Watch and pre(AE.WatchRetained)` | `not AE.WatchRetained` | 조건부 증명 |

### NVME-AER-012 서로 다른 이벤트의 함께 간직

**While** 어떤 이벤트를 간직하고 있는 동안, **If** 유형이 다르거나 응답이 다른 이벤트가 발생하거나 보고되고, 간직하던 이벤트가 이 단계에 보고되지도 않고 로그 읽기나 Controller Level Reset으로 지워지지도 않으며 새로 시작된 Sanitize 작업보다 앞선 Sanitize 완료 이벤트도 아니면, 컨트롤러는 간직하던 이벤트를 버리지 않고 이후의 `AER` 명령을 위해 그대로 두는 것이 권고된다

- **분류:** 기능 · 권고 · EARS 복합
- **근거:** 서로 다른 이벤트는 읽어야 할 로그나 원인이 다르므로 하나로 합칠 수 없다
- **검증:** 시험: 요청 없이 오류 이벤트와 온도 이벤트를 차례로 일으킨 뒤 요청 두 개를 보내면 두 이벤트가 하나씩 보고된다
- **출처:** S5.2-06

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(AE.WatchRetained) and ((AE.Raised != 'None' and AE.Raised != AE.Watch) or AE.Reports != 'None') and AE.Reports != AE.Watch and not AeClearsWatch and not AnyReset and not (SanBegins and AE.Watch in {'SanitizeCompleted','SanitizeUnexpectedDealloc'})` | `AE.WatchRetained` | 조건부 증명 |

### NVME-AER-013 보고 전에 지워진 이벤트

**When** 간직한 이벤트의 로그를 `cmd.RAE`가 0인 Get Log Page로 읽거나 Controller Level Reset이 일어나면, 컨트롤러는 그 이벤트의 간직을 끝내 이후에 보고하지 않아야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 호스트가 이미 로그로 확인한 상태를 뒤늦게 다시 알리지 않는다
- **검증:** 시험: 요청 없이 온도 이벤트를 일으키고 SMART 로그를 읽은 뒤 요청을 보내면 완료되지 않고 남는다
- **출처:** X5.2-C, X7.3.2-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AeClearsWatch or AnyReset` | `not AE.WatchRetained` | 조건부 증명 |

### NVME-AER-014 보고한 유형을 가리는 기간

**When** 이벤트를 보고하거나 그 이벤트의 로그를 `cmd.RAE`가 0인 Get Log Page로 읽거나 Controller Level Reset이 일어나면, 컨트롤러는 `AE.Blocking`을 보고한 이벤트로 설정했다가 로그 읽기나 리셋에서 비워야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 어떤 이벤트를 지워야 그 유형이 다시 보고되는지를 정한다
- **검증:** 시험: Figure 147~150의 이벤트마다 정해진 로그를 읽었을 때만 같은 유형의 다음 이벤트가 보고된다
- **출처:** X5.2-B, X7.3.2-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AeReportsHere and not AnyReset` | `AE.Blocking == AE.Reports` | 조건부 증명 |
| C2 | `AeClearsBlocking or AnyReset` | `AE.Blocking == 'None'` | 조건부 증명 |

### NVME-AER-015 가려진 유형의 보고 금지

**While** 보고한 이벤트를 호스트가 아직 지우지 않은 동안, 컨트롤러는 같은 유형의 이벤트를 다시 보고하지 않아야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 호스트가 처리하기 전에 같은 원인의 이벤트가 요청을 모두 소모하지 않게 한다
- **검증:** 시험: 온도 이벤트를 받은 뒤 SMART 로그를 읽기 전에 예비 공간 부족을 일으켜도 새 완료가 없고 로그를 읽은 뒤에 보고된다
- **출처:** X5.2-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(AE.Blocking) != 'None'` | `not AeReportsHere` | 조건부 증명 |

### NVME-AER-016 지속적 내부 오류를 받은 뒤의 리셋

**When** Persistent Internal Error 이벤트를 받으면, 호스트는 복구를 위해 규격 7.3절의 리셋 가운데 하나를 수행하는 것이 권고된다

- **분류:** 신뢰성 · 권고 · EARS 이벤트
- **근거:** 컨트롤러가 오류를 특정 명령으로 좁히지 못했으므로 명령을 다시 보내는 것으로는 회복되지 않는다. 이때 CSTS.CFS가 1로 설정될 수도 있다
- **검증:** 시험: 오류 이벤트 03h를 주입하면 CSTS.CFS 값과 관계없이 드라이버가 CC.EN을 지우는 것과 같은 7.3절의 리셋 가운데 하나를 시작한다
- **출처:** S5.2.1-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(AE.Reports) == 'PersistentInternal'` | `Host.Recovery == 'Reset'` | 증명됨 |

### NVME-AER-017 쓰기 보호로 인한 읽기 전용과 신뢰성 이벤트

**If** 매체가 읽기 전용이 된 원인이 네임스페이스의 쓰기 보호 상태 변화이면, 컨트롤러는 NVM 서브시스템 신뢰성 이벤트(`Reliability`)를 발생시키지 않아야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 호스트가 스스로 요청한 보호를 장치 고장으로 오해하게 된다
- **검증:** 시험: 네임스페이스를 쓰기 보호 상태로 바꾸어도 SMART 이벤트 00h가 보고되지 않는다
- **출처:** S5.2.1-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AE.RelCause == 'ReadOnlyByWp'` | `AE.Raised != 'Reliability'` | 조건부 증명 |

### NVME-AER-018 네임스페이스 변경 알림에서 빼는 변화

**If** 바뀐 내용이 사용량(NUSE)이나 `ANAGRPID`뿐이거나 ANA 상태 변화 때문에 바뀐 용량 정보뿐이면, 컨트롤러는 `NsAttrChanged` 이벤트를 발생시키지 않아야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 자주 바뀌거나 다른 이벤트로 알리는 정보이므로 호스트가 할 일이 없다
- **검증:** 시험: 10분 동안 쓰기로 NUSE를 계속 바꾸어도 알림 00h가 보고되지 않는다
- **출처:** S5.2.1-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `NsChg.Cause in {'NUSE','ANAGRPID','CapacityByAna'}` | `AE.Raised != 'NsAttrChanged' and not NsChg.Notified` | 조건부 증명 |

### NVME-AER-019 포맷 진행률 변화의 알림 조건

**If** `Fmt.FPI`만 바뀌었고 그 변화가 0에서 0이 아닌 값으로 가거나 0이 아닌 값에서 0으로 가는 것이 아니면, 컨트롤러는 `NsAttrChanged` 이벤트를 발생시키지 않아야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 포맷의 시작과 끝만 알리면 되고 중간 진행률은 너무 자주 바뀐다
- **검증:** 시험: 포맷 한 번에 진행률 변화로 생긴 알림 00h가 시작과 끝의 두 번 이하이다
- **출처:** S5.2.1-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `NsChg.Cause == 'FPI' and (pre(Fmt.FPI) == 0) == (Fmt.FPI == 0)` | `AE.Raised != 'NsAttrChanged' and not NsChg.Notified` | 조건부 증명 |

### NVME-AER-020 같은 변화에 대한 두 알림 금지

**If** 네임스페이스의 연결이나 분리나 삭제와 같은 변화를 `NsAttrChanged` 이벤트로 알리면, 컨트롤러는 같은 변화에 대해 `AnaChange` 이벤트를 발생시키지 않아야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 호스트는 첫 알림만으로 네임스페이스와 ANA 정보를 모두 다시 읽는다
- **검증:** 시험: ANA를 지원하는 장치에서 네임스페이스를 연결하면 알림 00h만 보고되고 알림 03h는 보고되지 않는다
- **출처:** S5.2.1-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `NsChg.Cause != 'None' and NsChg.Notified` | `AE.Raised != 'AnaChange'` | 조건부 증명 |

### NVME-AER-021 이벤트 보고를 끈 뒤의 로그 읽기

**While** 이벤트 보고를 끄려고 보낸 Set Features의 완료를 확인하지 못한 동안, 호스트는 다음 처리 단계로 넘어가지 않고 기다리는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 상태
- **근거:** 보고가 꺼지기 전에 로그를 읽으면 읽는 사이에 같은 이벤트가 다시 보고될 수 있다
- **검증:** 시험: Set Features의 완료를 1초 늦추면 이벤트 처리용 Get Log Page도 그 뒤에 제출된다
- **출처:** S7.7-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(Host.AeStep) == 'Disabling' and not AE.SetDone` | `Host.AeStep == 'Disabling'` | 증명됨 |

### NVME-AER-022 로그 읽기의 완료 대기

**While** 이벤트의 로그를 읽으려고 보낸 Get Log Page의 완료를 확인하지 못한 동안, 호스트는 로그 분석으로 넘어가지 않고 기다리는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 상태
- **근거:** 완료 전의 버퍼에는 로그가 다 들어 있지 않을 수 있다
- **검증:** 시험: Get Log Page의 완료를 1초 늦추면 드라이버가 로그 버퍼를 그 뒤에 처음 읽는다
- **출처:** S7.7-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(Host.AeStep) == 'Reading' and not AE.ReadDone` | `Host.AeStep == 'Reading'` | 증명됨 |

### NVME-AER-023 일시적 상태의 이벤트 보고 재개

**If** 보고된 상태가 더 이상 지속되지 않는 채로 이벤트 처리를 마치면, 호스트는 처리하는 동안 꺼 둔 이벤트를 포함해 그 로그를 쓰는 모든 이벤트의 보고를 Asynchronous Event Configuration 기능으로 켜 두는 것이 권고된다

- **분류:** 기능 · 권고 · EARS 이상 상황
- **근거:** 꺼 둔 채로 끝내면 다음에 생기는 이벤트를 알 수 없다
- **검증:** 시험: 온도 이벤트를 처리한 뒤 온도가 내려가 있으면 기능 0Bh의 SMART 관련 비트가 모두 처리 전과 같다
- **출처:** S7.7-03, S7.7-05, S7.7-06

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(Host.AeStep) == 'Parsed' and Host.AeStep == 'Idle' and not AE.CondPersists` | `Host.WatchEnabled` | 증명됨 |

### NVME-AER-024 지속되는 상태의 이벤트 보고 재개

**If** 보고된 상태가 지속되는 채로 이벤트 처리를 마치면, 호스트는 로그에 보고된 이벤트만 꺼 둔 채로 두고 같은 로그를 쓰는 나머지 이벤트의 보고를 켜 두는 것이 권고된다

- **분류:** 기능 · 권고 · EARS 이상 상황
- **근거:** 지속되는 이벤트를 켜면 바로 다시 보고되고 나머지를 끄면 새 이벤트를 놓친다
- **검증:** 시험: 예비 공간 부족이 지속될 때 처리 뒤의 기능 0Bh에서 예비 공간 비트만 0이고 온도와 신뢰성 비트는 1이다
- **출처:** S7.7-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(Host.AeStep) == 'Parsed' and Host.AeStep == 'Idle' and AE.CondPersists` | `Host.WatchEnabled == (not AE.WatchInLog)` | 증명됨 |

### NVME-AER-025 소모된 이벤트 요청의 보충

**When** 보고받은 이벤트의 처리를 마치면, 호스트는 `AER` 명령을 다시 제출해 `Host.AerOut`을 처음에 정한 수인 `Host.AerGoal`로 되돌리는 것이 권고된다

- **분류:** 기능 · 권고 · EARS 이벤트
- **근거:** 요청은 이벤트마다 하나씩 소모되므로 보충하지 않으면 결국 이벤트를 받을 수 없다
- **검증:** 시험: 이벤트 100개를 차례로 일으킨 뒤에도 남아 있는 요청 수가 초기화 때와 같다
- **출처:** S7.7-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(Host.AeStep) == 'Parsed' and Host.AeStep == 'Idle'` | `Host.AerOut == Host.AerGoal` | 증명됨 |

### NVME-AER-026 꺼 둔 이벤트의 계속된 감시

**While** 지속될 수 있는 상태 때문에 이벤트 보고를 꺼 둔 동안, 호스트는 그 상태를 계속 감시하여 보고를 다시 켤지 판단하는 것이 권고된다

- **분류:** 기능 · 권고 · EARS 상태
- **근거:** 보고를 꺼 두었으므로 상태가 풀렸는지를 컨트롤러가 알려 주지 않는다
- **검증:** 시험: 예비 공간 부족 이벤트를 꺼 둔 뒤 상태를 해소하면 드라이버가 SMART 로그를 다시 읽어 보고를 켠다
- **출처:** S7.7-07

**계약 없음 (증명 대상 아님):** 감시의 주기와 방법을 규격이 정하지 않아 한 단계의 값으로 쓸 수 있는 조건이 없다

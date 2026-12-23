<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# NVME-SOP Sanitize 작업

Sanitize 작업의 시작과 완료와 실패와 복구에 따른 상태 전이, 리셋을 넘는 지속, 상태 로그와 이벤트, 작업 중과 실패 뒤의 명령 제한을 정합니다 (8.15절).

상태: active · 요구사항 31개 · 계약이 있는 요구사항 28개

## 요구사항

### NVME-SOP-001 Sanitize 작업의 시작

**When** 이 컨트롤러가 작업 시작 명령을 성공으로 완료하거나 같은 NVM 서브시스템의 다른 컨트롤러가 작업을 시작하면, 컨트롤러는 `San.State`를 `InProgress`로 바꾸어야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 작업의 범위는 NVM 서브시스템 전체이므로 모든 컨트롤러가 같은 상태를 보아야 한다
- **검증:** 시험: 컨트롤러 1에서 Block Erase를 시작한 직후 컨트롤러 1과 2에서 읽은 로그 81h의 SSTAT 비트 2:0이 모두 010b이다
- **출처:** X8.15-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SanBegins` | `San.State == 'InProgress'` | 조건부 증명 |

### NVME-SOP-002 완료 모드와 시작 컨트롤러의 기록

**When** Sanitize 작업이 시작되면, 컨트롤러는 작업의 완료 모드를 `cmd.AUSE`의 값으로 정하고 작업을 시작한 명령을 자신이 받았는지 기억해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 실패했을 때의 복구 방법과 완료 이벤트를 보고할 컨트롤러가 이 두 값으로 정해진다
- **검증:** 시험: AUSE를 1로 하여 시작하면 로그 81h의 SCDW10 비트 3이 1이고 완료 이벤트가 명령을 보낸 컨트롤러에만 온다
- **출처:** X8.15-A, X5.24-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'Sanitize' and StartsKind and Done and pre(San.State) != 'InProgress'` | `San.Unrestricted == cmd.AUSE and San.BegunHere` | 증명됨 |
| C2 | `San.PeerBegins` | `San.Unrestricted == San.PeerAUSE and not San.BegunHere` | 증명됨 |

### NVME-SOP-004 시작한 작업의 지속

**While** 진행 중인 Sanitize 작업이나 그에 딸린 추가 매체 변경이 끝나지 않은 동안, 컨트롤러는 중단 명령이나 Controller Level Reset이나 전원 주기가 있어도 `San.State`를 `InProgress`로 유지해야 한다

- **분류:** 신뢰성 · 필수 · EARS 상태
- **근거:** 전원을 껐다 켜서 지우기를 피할 수 있으면 이전 데이터가 남은 장치가 유출될 수 있다
- **검증:** 시험: 작업 중에 Abort와 Controller Reset과 NVM Subsystem Reset과 전원 재투입을 각각 한 뒤 로그 81h의 SSTAT 비트 2:0이 010b이고 작업이 끝까지 수행된다
- **출처:** X8.15-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SanWorkLeft` | `San.State == 'InProgress'` | 조건부 증명 |

### NVME-SOP-005 리셋 뒤의 Sanitize 상태 유지

**When** Controller Level Reset이 일어나면, 컨트롤러는 `San.State`와 완료 모드를 바꾸지 않아야 한다

- **분류:** 신뢰성 · 필수 · EARS 이벤트
- **근거:** 실패한 작업의 제한이 리셋으로 풀리면 일부만 지워진 데이터가 노출된다
- **검증:** 시험: 실패 상태에서 네 종류의 리셋과 전원 재투입을 각각 한 뒤에도 Read가 0h/1Ch로 끝난다
- **출처:** X8.15-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AnyReset` | `stable(San.State) and stable(San.Unrestricted)` | 조건부 증명 |

### NVME-SOP-006 추가 매체 변경 중의 진행 중 보고

**While** 컨트롤러가 준비된 상태이고 Sanitize 작업이나 그에 딸린 추가 매체 변경이 끝나지 않은 동안, 컨트롤러는 Sanitize Status 로그의 상태를 `InProgress`로 보고해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 추가 변경이 끝나기 전에는 일부 블록을 읽을 수 없으므로 끝났다고 알리면 안 된다
- **검증:** 시험: NODMMAS가 10b인 장치에서 NDAS를 1로 하여 Crypto Erase를 하고 로그 81h를 계속 읽으면 SSTAT가 001b로 바뀐 뒤 읽은 모든 LBA가 오류 없이 읽힌다
- **출처:** S8.15-06

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CSTS.RDY and SanWorkLeft` | `LOG.San_SSTAT == 'InProgress'` | 조건부 증명 |

### NVME-SOP-007 완료 보고 전의 추가 매체 변경

**While** No-Deallocate After Sanitize를 요청했고 `IDC.SANICAP_NODMMAS`가 10b여서 Sanitize 작업에 딸린 추가 매체 변경이 끝나지 않은 동안, NVM 서브시스템은 완료 비동기 이벤트를 발생시키지 않고 Sanitize Status 로그로 작업의 성공을 보고하지 않아야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 호스트는 완료 보고를 받으면 모든 LBA를 읽을 수 있다고 본다
- **검증:** 시험: NODMMAS가 10b인 장치에서 완료 이벤트를 받은 직후 전체 LBA를 읽으면 매체 오류가 0건이다
- **출처:** S8.15-02, S8.15-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(San.State) == 'InProgress' and San.ReqNDAS and IDC.SANICAP_NODMMAS == 'Modified' and San.ExtraLeft > 0` | `AE.Raised not in {'SanitizeCompleted','SanitizeUnexpectedDealloc'} and LOG.San_SSTAT not in {'Completed','CompletedDealloc'}` | 조건부 증명 |

### NVME-SOP-008 작업의 성공 완료

**When** 사용자 데이터를 바꾸는 작업이 성공으로 끝났고 남은 추가 매체 변경이 없으면, 컨트롤러는 `San.State`를 `Idle`로 바꾸어야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 이때부터 I/O 명령과 펌웨어 활성화를 다시 허용한다
- **검증:** 시험: 로그 81h의 SSTAT가 001b나 100b가 된 직후 보낸 Write와 Read가 성공한다
- **출처:** X8.15-A, S8.15-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `PeerStep and pre(San.State) == 'InProgress' and San.Work == 'Succeeded' and San.ExtraLeft == 0` | `San.State == 'Idle'` | 조건부 증명 |

### NVME-SOP-009 작업의 실패와 완료 모드

**When** 진행 중인 Sanitize 작업이 실패하면, 컨트롤러는 `San.State`를 비제한 완료 모드의 작업이면 `FailedUnrestricted`로 바꾸고 제한 완료 모드의 작업이면 `FailedRestricted`로 바꾸어야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 완료 모드에 따라 데이터를 지우지 않고 실패 상태에서 벗어날 수 있는지가 달라진다
- **검증:** 시험: 실패를 주입한 뒤 AUSE가 1이던 작업에서는 SANACT 001b가 성공하고 0이던 작업에서는 0h/1Ch로 끝난다
- **출처:** X5.24-A, S8.15-12

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `PeerStep and pre(San.State) == 'InProgress' and San.Work == 'Failed' and pre(San.Unrestricted)` | `San.State == 'FailedUnrestricted'` | 조건부 증명 |
| C2 | `PeerStep and pre(San.State) == 'InProgress' and San.Work == 'Failed' and not pre(San.Unrestricted)` | `San.State == 'FailedRestricted'` | 조건부 증명 |

### NVME-SOP-010 Exit Failure Mode에 의한 복구

**While** 비제한 완료 모드의 작업이 실패한 상태에서, **When** Exit Failure Mode 동작의 Sanitize 명령이 성공하면, 컨트롤러는 `San.State`를 `Idle`로 바꾸어야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 호스트가 지우기를 포기하고 장치를 계속 쓰기로 정한 경우이다
- **검증:** 시험: AUSE가 1인 작업을 실패시킨 뒤 SANACT 001b가 성공하면 Read가 0h/1Ch로 끝나지 않는다
- **출처:** X8.15-C, X5.24-A, S8.15-13

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'Sanitize' and cmd.SANACT == 'ExitFailure' and pre(San.State) == 'FailedUnrestricted' and Done` | `San.State == 'Idle'` | 조건부 증명 |

### NVME-SOP-011 실패 상태의 지속

**While** 실패한 작업 뒤에 새 작업의 시작도 Exit Failure Mode의 성공도 없는 동안, 컨트롤러는 `San.State`를 실패 상태로 유지해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 이 두 가지 말고는 실패에서 복구하는 방법이 없다
- **검증:** 시험: 실패 뒤 24시간 동안 I/O와 리셋과 로그 읽기를 반복해도 Read가 0h/1Ch로 끝난다
- **출처:** S8.15-12, X8.15-C

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SanHasFailed and not SanBegins and not (cmd.op == 'Sanitize' and cmd.SANACT == 'ExitFailure' and Done)` | `stable(San.State)` | 조건부 증명 |

### NVME-SOP-012 남은 사용자 데이터의 영구 차단

**When** Sanitize 작업이 성공으로 끝나면, NVM 서브시스템은 캐시와 PMR과 할당되지 않았거나 할당 해제된 매체 영역을 포함한 모든 위치에 바뀌지 않고 남은 이전 사용자 데이터를 그때부터 영구히 어떤 경로로도 읽을 수 없게 해야 한다

- **분류:** 보안 · 필수 · EARS 이벤트
- **근거:** 결함 때문에 회수된 블록처럼 지울 수 없는 자리에 남은 데이터도 유출되면 안 된다
- **검증:** 시험: 작업 전에 매체와 할당 해제한 블록과 CMB와 PMR에 기록한 표시 데이터를 작업이 성공한 직후, 그리고 새 쓰기와 리셋과 전원 재투입을 한 뒤에 NVMe와 NVMe-MI와 공급사 고유 명령으로 찾았을 때 모두 0건이다
- **출처:** S8.15-01, X8.15-E

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SanSucceeds` | `San.OldReadable == 0` | 조건부 증명 |
| C2 | `not SanSucceeds and pre(San.OldReadable) == 0` | `San.OldReadable == 0` | 조건부 증명 |

### NVME-SOP-013 준비 전의 Sanitize Status 로그 초기화

**When** 컨트롤러가 준비 상태로 바뀌면, 컨트롤러는 Sanitize Status 로그의 상태를 작업이 진행 중이면 `InProgress`로, 진행 중이 아니면 `InProgress`가 아닌 값으로 채우고 실패한 작업이 복구되지 않았으면 `Failed`로 채워 놓아야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** 호스트가 준비 직후에 읽은 로그로 작업이 계속되고 있는지 판단한다
- **검증:** 시험: 작업 중에 전원을 재투입하고 CSTS.RDY가 1이 된 직후 읽은 로그 81h의 SSTAT 비트 2:0이 010b이고 작업이 실패한 뒤에 같은 시험을 하면 011b이다
- **출처:** S8.15-07

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `rise(CSTS.RDY)` | `(LOG.San_SSTAT == 'InProgress') == (San.State == 'InProgress') and implies(San.State in {'FailedRestricted','FailedUnrestricted'}, LOG.San_SSTAT == 'Failed')` | 조건부 증명 |

### NVME-SOP-014 시작과 완료 때의 Sanitize Status 로그 갱신

**When** Sanitize 작업이 시작되거나 끝나면, 컨트롤러는 Sanitize Status 로그의 상태를 시작이면 시작 명령의 완료 큐 항목을 게시하기 전에 `InProgress`로, 성공이면 `Completed`나 `CompletedDealloc`으로, 실패이면 `Failed`로 갱신해야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** 호스트는 명령 완료나 완료 이벤트를 받자마자 이 로그를 읽는다
- **검증:** 시험: Sanitize 명령의 완료 직후에는 SSTAT가 010b이고 완료 이벤트 직후에는 001b나 011b나 100b이다
- **출처:** S8.15-07, S8.15-10, X8.15-A, S5.24-01, S5.24.1-02, S5.14.1.16.2-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SanBegins` | `LOG.San_SSTAT == 'InProgress'` | 조건부 증명 |
| C2 | `cmd.op == 'Sanitize' and SanBegins` | `LOG.San_AtCqe == 'InProgress'` | 증명됨 |
| C3 | `SanSucceeds` | `LOG.San_SSTAT in {'Completed','CompletedDealloc'}` | 조건부 증명 |
| C4 | `SanFails` | `LOG.San_SSTAT == 'Failed'` | 조건부 증명 |

### NVME-SOP-015 진행 정보의 주기적 갱신

**While** Sanitize 작업이 진행 중인 동안, 컨트롤러는 Sanitize Status 로그의 진행률을 주기적으로 갱신하는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 상태
- **근거:** 호스트가 남은 시간을 짐작하고 작업이 멈추지 않았음을 확인할 수 있다
- **검증:** 시험: 예상 시간이 10분을 넘는 작업에서 1분마다 읽은 SPROG가 줄어들지 않고 서로 다른 값이 5개 넘게 나온다
- **출처:** S8.15-08

**계약 없음 (증명 대상 아님):** 규격이 갱신 주기의 길이를 정하지 않아 참과 거짓을 가를 한도가 없다

### NVME-SOP-016 호스트의 진행 확인 간격

**While** Sanitize 작업이 진행 중인 동안, 호스트는 Sanitize Status 로그를 읽는 간격을 작업에 방해가 되지 않게 제한하는 것이 권고된다

- **분류:** 성능 · 권고 · EARS 상태
- **근거:** 잦은 로그 읽기는 작업의 진행을 늦춘다. 원문은 몇 분에 한 번을 예로 든다
- **검증:** 검사: 호스트 소프트웨어의 확인 간격 설정이 1분보다 길다
- **출처:** S8.15-09

**계약 없음 (증명 대상 아님):** 원문의 몇 분은 예시이며 규격이 간격의 한도를 정하지 않았다

### NVME-SOP-017 성공한 작업의 전체 삭제 표시

**When** Sanitize 작업이 성공으로 끝나면, 컨트롤러는 Sanitize Status 로그의 Global Data Erased 비트인 `LOG.San_GDE`를 1로 두어야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 호스트는 이 비트로 장치에 사용자 데이터가 없음을 확인한다
- **검증:** 시험: 작업이 성공한 직후 읽은 로그 81h의 SSTAT 비트 8이 1이다
- **출처:** S8.15-10

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SanSucceeds` | `LOG.San_GDE` | 조건부 증명 |

### NVME-SOP-018 작업 완료의 비동기 이벤트

**While** 작업을 시작한 Sanitize 명령을 이 컨트롤러가 받은 상태에서, **When** Sanitize 작업이 성공이나 실패로 끝나면, 컨트롤러는 완료 이벤트인 `SanitizeCompleted`나 `SanitizeUnexpectedDealloc`을 발생시켜야 한다

- **분류:** 인터페이스 · 필수 · EARS 복합
- **근거:** 작업은 몇 시간이 걸릴 수 있으므로 로그를 계속 읽지 않고도 끝을 알 수 있어야 한다
- **검증:** 시험: 비동기 이벤트 요청을 남겨 둔 컨트롤러 1에서 작업을 시작하면 끝날 때 컨트롤러 1에 유형 110b와 로그 81h의 이벤트가 한 번 온다
- **출처:** S8.15-10

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(San.BegunHere) and (SanSucceeds or SanFails)` | `AE.Raised in {'SanitizeCompleted','SanitizeUnexpectedDealloc'}` | 조건부 증명 |

### NVME-SOP-019 완료 뒤의 로그 읽기

**When** Sanitize 작업이 끝났음을 알면, 호스트는 Sanitize Status 로그를 읽는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 이벤트
- **근거:** 이벤트만으로는 성공과 실패를 구분할 수 없고 로그를 읽어야 이벤트가 해제된다
- **검증:** 시험: 완료 이벤트를 받은 호스트가 새 I/O 명령을 보내기 전에 로그 81h를 읽는 Get Log Page를 보낸다
- **출처:** S8.15-11

**계약 없음 (증명 대상 아님):** 규격이 로그를 읽어야 하는 때의 한도를 정하지 않아 읽지 않은 상태를 위반으로 판정할 시점이 없다

### NVME-SOP-022 작업 중과 실패 뒤에 허용된 관리 명령의 처리

**While** Sanitize 작업이 진행 중이거나 실패한 뒤 복구되지 않은 상태에서, **If** Figure 486이 허용하는 관리 명령을 받으면, 컨트롤러는 명령을 `SanitizeInProgress`나 `SanitizeFailed` 상태로 중단하지 않고 처리해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 호스트가 진행 상황을 확인하고 복구를 준비하려면 이 명령들이 동작해야 한다
- **검증:** 시험: 작업 중과 실패 뒤에 Identify와 로그 81h 읽기와 큐 생성과 삭제와 Keep Alive가 성공한다
- **출처:** S8.15.1-01, S8.15.1-02, S8.15-05, S8.15-12

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SanitizeAllows and pre(San.State) != 'Idle'` | `cqe.status not in {'SanitizeInProgress','SanitizeFailed'}` | 조건부 증명 |

### NVME-SOP-023 작업 중과 실패 뒤의 쓰기 보호 설정 금지

**If** Sanitize 작업이 진행 중이거나 실패한 상태에서 Namespace Write Protection Config 기능의 Set Features를 받으면, 컨트롤러는 명령을 진행 중이면 `SanitizeInProgress` 상태로, 실패한 뒤이면 `SanitizeFailed` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 작업 도중에 쓰기 보호를 걸면 지워야 할 네임스페이스를 바꿀 수 없게 된다
- **검증:** 시험: 작업 중에 기능 84h를 설정하면 0h/1Dh로 끝나고 실패 뒤에는 0h/1Ch로 끝나며 다른 기능의 설정은 처리된다
- **출처:** S8.15.1-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'SetFeatures' and cmd.FID == 'NsWriteProtect' and pre(San.State) == 'InProgress'` | `cqe.status`로 `SanitizeInProgress` 보고 | 조건부 증명 |
| C2 | `cmd.op == 'SetFeatures' and cmd.FID == 'NsWriteProtect' and SanHasFailed` | `cqe.status`로 `SanitizeFailed` 보고 | 조건부 증명 |

### NVME-SOP-024 작업 중과 실패 뒤의 오류 로그 LBA 가리기

**While** Sanitize 작업이 진행 중이거나 실패한 뒤 복구되지 않은 상태에서, **When** Error Information 로그를 읽는 명령이 성공하면, 컨트롤러는 모든 항목의 LBA 필드를 0으로 돌려주어야 한다

- **분류:** 보안 · 필수 · EARS 복합
- **근거:** 접근한 LBA도 사용자 데이터의 사용 형태를 드러낸다
- **검증:** 시험: 매체 오류를 만든 뒤 작업을 시작하고 읽은 로그 01h의 모든 항목에서 LBA 필드가 0이다
- **출처:** S8.15.1-01, S8.15.1-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'GetLogPage' and cmd.LID == 'Error' and pre(San.State) != 'Idle' and Done` | `LOG.Error_LBA == 0` | 증명됨 |

### NVME-SOP-026 Sanitize에 딸린 로그와 이벤트의 지원

**Where** Sanitize 명령을 지원하는 구현인 경우, 컨트롤러는 Sanitize Status 로그와 Sanitize 완료 이벤트를 지원하고 Sanitize Config 기능도 지원하면 뜻하지 않은 할당 해제를 동반한 완료 이벤트까지 지원해야 한다

- **분류:** 인터페이스 · 필수 · EARS 선택 기능
- **근거:** 배경에서 수행하는 작업의 결과를 알릴 수단이 명령 완료 말고도 있어야 한다
- **검증:** 시험: 로그 81h를 읽는 명령이 성공하고 작업이 끝나면 비동기 이벤트가 온다
- **출처:** S8.15-13

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.Sanitize` | `Impl.LID_SanitizeStatus and Impl.AE_Sanitize and implies(FCAP.SanitizeConfig_Supported, Impl.AE_SanUnexpDealloc)` | 증명됨 |

### NVME-SOP-027 Sanitize 방식의 지원

**Where** Sanitize 명령을 지원하는 구현인 경우, 컨트롤러는 Block Erase와 Overwrite와 Crypto Erase 가운데 하나 이상을 수행할 수 있어야 한다

- **분류:** 기능 · 필수 · EARS 선택 기능
- **근거:** 방식이 하나도 없으면 명령을 지원한다는 표시가 의미를 잃는다
- **검증:** 시험: SANICAP의 비트 2:0이 0이 아니고 표시한 방식마다 작업이 성공한다
- **출처:** S8.15-13

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.Sanitize` | `Impl.SanBlockErase or Impl.SanOverwrite or Impl.SanCryptoErase` | 증명됨 |

### NVME-SOP-028 지원하는 Sanitize 방식의 표시

컨트롤러는 수행할 수 있는 Sanitize 방식을 SANICAP의 해당 비트에 그대로 표시해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상시
- **근거:** 호스트는 이 비트로 요청할 방식을 고른다
- **검증:** 시험: SANICAP의 비트 0과 1과 2가 1인 방식만 작업을 시작하고 0인 방식은 0h/02h로 끝난다
- **출처:** S8.15-13

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `IDC.SANICAP_Block == Impl.SanBlockErase and IDC.SANICAP_Overwrite == Impl.SanOverwrite and IDC.SANICAP_Crypto == Impl.SanCryptoErase` | 증명됨 |

### NVME-SOP-029 컨트롤러 사이의 Sanitize 방식 일치

NVM 서브시스템은 모든 컨트롤러가 같은 Sanitize 방식의 집합을 지원하게 해야 한다

- **분류:** 제약 · 필수 · EARS 상시
- **근거:** 작업의 범위가 서브시스템 전체이므로 어느 컨트롤러로 요청해도 같은 결과가 나와야 한다
- **검증:** 시험: 모든 컨트롤러의 SANICAP 비트 2:0이 같다
- **출처:** S8.15-13

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `IDC.SANICAP_Block == Peer.SANICAP_Block and IDC.SANICAP_Crypto == Peer.SANICAP_Crypto and IDC.SANICAP_Overwrite == Peer.SANICAP_Overwrite` | 증명됨 |

### NVME-SOP-030 Exit Failure Mode 동작의 허용

**While** 비제한 완료 모드의 작업이 실패한 상태에서, **If** Exit Failure Mode 동작의 Sanitize 명령을 받으면, 컨트롤러는 작업이 실패한 상태라는 이유의 `SanitizeFailed` 상태로 명령을 중단하지 않아야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 이 동작이 없으면 비제한 완료 모드를 골라도 실패 상태에서 벗어날 수 없다
- **검증:** 시험: AUSE가 1인 작업을 실패시킨 뒤 SANACT 001b가 0h/00h로 끝난다
- **출처:** S8.15-13, X8.15-C, S8.15.1-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'Sanitize' and cmd.SANACT == 'ExitFailure' and pre(San.State) == 'FailedUnrestricted'` | `cqe.status != 'SanitizeFailed'` | 조건부 증명 |

### NVME-SOP-031 덮어쓰기 첫 패스의 패턴

**When** 덮어쓰기 작업의 첫 패스를 수행하면, 컨트롤러는 패턴 반전을 요청했고 전체 패스 수가 짝수이면 지정한 패턴의 반전을 쓰고 그 밖에는 지정한 패턴을 그대로 써야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 패스마다 반전해도 마지막 패스가 호스트가 지정한 패턴으로 끝나게 한다
- **검증:** 시험: OIPBP가 1이고 패스 수가 2와 3일 때 모두 작업 뒤 읽은 데이터가 OVRPAT의 반복이다
- **출처:** X8.15-D

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `San.PassNo == 1` | `San.PassPattern == (0xFFFFFFFF - San.OVRPAT if FlipsPass else San.OVRPAT)` | 증명됨 |

### NVME-SOP-032 덮어쓰기에서 보호 정보의 값

**When** 덮어쓰기 작업의 패스를 수행하면, 컨트롤러는 보호 정보 자리에 패턴을 그대로 쓰는 패스에서는 FFFFFFFF_FFFFFFFFh를 쓰고 패턴을 반전하는 패스에서는 0h를 써야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 모든 비트가 1인 보호 정보는 검사를 끄는 값이므로 마지막 패스 뒤에 모든 블록을 오류 없이 읽을 수 있다
- **검증:** 시험: 보호 정보 유형 1로 포맷한 네임스페이스에서 작업 뒤 PRACT 0으로 읽은 8바이트 보호 정보가 모두 FFh이다
- **출처:** X8.15-D

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `San.PassNo >= 1` | `San.PassPi == (0 if FlipsPass else 0xFFFFFFFFFFFFFFFF)` | 증명됨 |

### NVME-SOP-035 실패 뒤에 새 작업을 시작하는 명령의 허용

**While** Sanitize 작업이 실패했고 복구되지 않은 상태에서, **If** 실패한 작업이 비제한 완료 모드였거나 `cmd.AUSE`가 0인 작업 시작 명령을 받으면, 컨트롤러는 작업이 실패한 상태라는 이유의 `SanitizeFailed` 상태로 명령을 중단하지 않아야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 제한 완료 모드로 시작한 작업의 실패는 제한 완료 모드의 새 작업으로만 복구할 수 있다
- **검증:** 시험: AUSE가 0인 작업을 실패시킨 뒤 AUSE가 0인 Block Erase는 0h/00h로 끝나고 AUSE가 1인 Block Erase는 0h/1Ch로 끝난다. AUSE가 1인 작업을 실패시킨 뒤에는 둘 다 0h/00h로 끝난다
- **출처:** S8.15.1-02, X5.24-A, X8.15-C

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'Sanitize' and StartsKind and SanHasFailed and (pre(San.State) == 'FailedUnrestricted' or not cmd.AUSE)` | `cqe.status != 'SanitizeFailed'` | 조건부 증명 |

### NVME-SOP-036 조건을 갖춘 Sanitize 명령의 성공

**If** 작업이 진행 중이 아닐 때 받은 작업 시작 명령이 지원하는 방식과 실패 뒤의 완료 모드 제한을 지키거나 비제한 완료 모드의 실패 뒤에 Exit Failure Mode 동작을 받았고 다른 오류가 없으면, 컨트롤러는 명령을 `Success` 상태로 완료해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 매개변수가 맞는 명령을 거부하는 장치는 폐기나 재사용 전에 데이터를 지울 수 없다
- **검증:** 시험: SANICAP이 표시한 방식마다 작업 시작 명령이 0h/00h로 끝나고 AUSE가 1인 작업을 실패시킨 뒤의 SANACT 001b도 0h/00h로 끝난다
- **출처:** X8.15-A, S8.15-13, S8.15.1-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'Sanitize' and cmd.OtherwiseOk and pre(San.State) != 'InProgress' and (cmd.SANACT == 'BlockErase' and IDC.SANICAP_Block or cmd.SANACT == 'Overwrite' and IDC.SANICAP_Overwrite or cmd.SANACT == 'CryptoErase' and IDC.SANICAP_Crypto) and not (pre(San.State) == 'FailedRestricted' and cmd.AUSE)` | `cqe.status`로 `Success` 보고 | 조건부 증명 |
| C2 | `cmd.op == 'Sanitize' and cmd.OtherwiseOk and cmd.SANACT == 'ExitFailure' and pre(San.State) == 'FailedUnrestricted'` | `cqe.status`로 `Success` 보고 | 조건부 증명 |

### NVME-SOP-037 작업 범위 밖의 영역 보존

**While** Sanitize 작업이 진행 중인 동안, NVM 서브시스템은 로그 페이지에 필요한 변경을 빼고는 작업 때문에 RPMB와 부트 파티션을 비롯해 사용자 데이터를 담지 않는 매체와 캐시의 내용을 바꾸지 않아야 한다

- **분류:** 데이터 · 필수 · EARS 상태
- **근거:** 인증 키나 부트 코드가 지워지면 데이터를 지운 장치를 다시 쓸 수 없다
- **검증:** 시험: 세 방식의 작업을 각각 한 뒤 모든 RPMB 대상의 데이터와 쓰기 카운터와 두 부트 파티션의 내용이 작업 전과 같고 이전 인증 키로 서명한 쓰기가 성공한다
- **출처:** X8.15-E

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(San.State) == 'InProgress'` | `San.OutOfScopeChanged == 0` | 증명됨 |

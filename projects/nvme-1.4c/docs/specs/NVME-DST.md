<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# NVME-DST 자체 시험의 진행과 중단

짧은 자체 시험과 긴 자체 시험의 시작, 완료 시간, 일시 정지와 재개, 리셋과 포맷과 Sanitize와 중단 명령이 시험 상태에 주는 영향을 정합니다 (8.11).

상태: active · 요구사항 18개 · 계약이 있는 요구사항 18개

## 요구사항

### NVME-DST-001 요청한 자체 시험의 시작

**While** 진행 중인 자체 시험이 없고 Sanitize 작업의 시작도 Controller Level Reset도 겹치지 않는 동안, **When** 짧은 시험이나 긴 시험을 요청한 `SelfTest` 명령이 성공하면, 컨트롤러는 `St.State`를 요청한 시험으로 바꾸고 명령의 NSID를 `St.NSID`에 기록해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 이후의 포맷과 리셋이 시험을 중단하는지는 시험의 종류와 대상으로 정해진다
- **검증:** 시험: STC 1h와 2h로 시작한 직후 로그 06h의 Current Device Self-Test Operation이 각각 1h와 2h이다
- **출처:** X8.11-A, X5.8-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'SelfTest' and cmd.STC == 1 and Done and not StActive and not SanBegins and not AnyReset` | `St.State == 'Short' and St.NSID == cmd.NSID` | 증명됨 |
| C2 | `cmd.op == 'SelfTest' and cmd.STC == 2 and Done and not StActive and not SanBegins and not AnyReset` | `St.State == 'Extended' and St.NSID == cmd.NSID` | 증명됨 |

### NVME-DST-002 공급사 고유 자체 시험 요청의 결과

**While** Controller Level Reset이 겹치지 않는 동안, **When** 공급사 고유 동작(STC Eh)을 요청한 `SelfTest` 명령이 성공하면, 컨트롤러는 `St.State`를 이전 값이나 시험 없음이나 공급사 고유 시험 가운데 하나로 두어야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 요청하지 않은 짧은 시험이나 긴 시험이 시작된 것으로 보이면 호스트가 결과를 잘못 해석한다
- **검증:** 시험: 시험이 없는 상태에서 STC Eh를 보낸 뒤 로그 06h의 현재 동작이 0h나 Eh이다
- **출처:** X8.11-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'SelfTest' and cmd.STC == 14 and Done and not AnyReset` | `St.State in {'Idle','Vendor'} or St.State == pre(St.State)` | 증명됨 |

### NVME-DST-003 끝난 자체 시험의 상태

**While** Controller Level Reset이 겹치지 않는 동안, **When** 진행 중인 자체 시험이 마지막 segment를 마치거나 실패로 끝나면, 컨트롤러는 `St.State`를 시험 없음으로 바꿔야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 호스트가 완료를 확인하고 새 시험을 시작할 수 있다
- **검증:** 시험: 진행률이 100%에 이른 뒤 로그 06h의 현재 동작이 0h이고 새 시험 요청이 성공한다
- **출처:** X8.11-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `StActive and St.Finishes and not AnyReset` | `St.State == 'Idle'` | 증명됨 |

### NVME-DST-004 명령 처리를 위한 시험의 일시 정지

**While** 자체 시험이 진행 중인 동안, **When** 처리하려면 시험을 멈춰야 하는 명령을 받으면, 컨트롤러는 자체 시험을 일시 정지하여 `St.Suspended`를 1로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 시험과 명령이 같은 자원을 동시에 쓰면 어느 쪽의 결과도 믿을 수 없다
- **검증:** 시험: 긴 시험 중에 공급사가 정지 대상이라고 밝힌 명령을 보내면 명령이 처리되는 동안 진행률이 늘지 않는다
- **출처:** S8.11-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `StActive and St.NeedsSuspend` | `St.Suspended` | 증명됨 |

### NVME-DST-005 시험 중에 받은 명령의 완료

**While** 자체 시험이 진행 중이고 Controller Level Reset이 겹치지 않는 동안, **When** `AER`가 아니면서 처리하려면 시험을 멈춰야 하는 명령을 받으면, 컨트롤러는 시험이 끝나기를 기다리지 않고 그 명령을 처리하여 완료해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 긴 시험은 몇 시간이 걸릴 수 있어 명령을 미루면 호스트의 제한 시간을 넘긴다
- **검증:** 시험: 긴 시험 중에 모든 지원 명령을 한 번씩 보내면 시험이 끝나기 전에 각 명령의 완료 큐 항목이 게시된다
- **출처:** S8.11-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `StActive and St.NeedsSuspend and cmd.op != 'None' and cmd.op != 'AER' and not AnyReset` | `cqe.status != 'None'` | 조건부 증명 |

### NVME-DST-006 일시 정지한 시험의 재개

**While** 자체 시험이 계속 진행 중인 동안, **If** 시험을 멈춰야 하는 명령이 더 없고 리셋도 일어나지 않으면, 컨트롤러는 호스트의 새 요청을 기다리지 않고 자체 시험을 재개하여 `St.Suspended`를 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 재개하지 않으면 시험이 끝나지 않고 다음 시험도 시작할 수 없다
- **검증:** 시험: 정지를 일으킨 명령이 끝난 뒤와 긴 시험 중의 리셋이 끝난 뒤에 새 Device Self-test 명령 없이 로그 06h의 진행률이 다시 늘어 시험이 완료된다
- **출처:** S8.11-01, S8.11.2-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `StActive and St.State != 'Idle' and not St.NeedsSuspend and not AnyReset` | `not St.Suspended` | 증명됨 |

### NVME-DST-007 짧은 자체 시험의 시간

**While** 짧은 자체 시험이 진행 중인 동안, **When** `St.Elapsed`가 2분에 이르면, 컨트롤러는 짧은 자체 시험을 끝낸 상태로 두는 것이 권고된다

- **분류:** 성능 · 권고 · EARS 복합
- **근거:** 짧은 시험은 부팅이나 점검 중에 기다릴 수 있는 시간 안에 끝나야 쓸모가 있다
- **검증:** 시험: 유휴 상태에서 짧은 시험을 20회 수행하면 시작부터 로그 06h의 현재 동작이 0h가 될 때까지 매번 120초 이하이다
- **출처:** S8.11.1-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(St.State) == 'Short' and St.Elapsed >= ms(120000)` | `St.State == 'Idle'` | 증명됨 |

### NVME-DST-008 긴 자체 시험의 시간

**Where** `IDC.EDSTT`가 0이 아닌 경우, **While** 긴 자체 시험이 진행 중이고 Controller Level Reset이 겹치지 않는 동안, **When** `St.Elapsed`가 EDSTT가 나타내는 분에 이르면, 컨트롤러는 긴 자체 시험을 끝낸 상태로 두는 것이 권고된다

- **분류:** 성능 · 권고 · EARS 복합
- **근거:** 호스트는 이 값으로 점검 시간을 잡고 진행이 멈춘 시험을 가려낸다
- **검증:** 시험: 전력 상태 0의 유휴 장치에서 긴 시험이 걸린 시간이 EDSTT에 60초를 곱한 값 이하이다
- **출처:** S8.11.2-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.EDSTT != 0 and pre(St.State) == 'Extended' and not AnyReset and St.Elapsed >= ms(60000 * IDC.EDSTT)` | `St.State == 'Idle'` | 증명됨 |

### NVME-DST-009 리셋에 따른 짧은 시험의 중단

**While** 짧은 자체 시험이 진행 중인 동안, **When** 시험을 수행하는 컨트롤러에 영향을 주는 Controller Level Reset이 일어나면, 컨트롤러는 시험을 중단하여 `St.State`를 시험 없음으로 바꿔야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 짧은 시험은 처음부터 다시 하는 편이 이어서 하는 것보다 간단하다
- **검증:** 시험: 짧은 시험 중에 네 종류의 리셋을 각각 일으키면 리셋 뒤 로그 06h의 현재 동작이 0h이고 최신 결과가 리셋에 의한 중단이다
- **출처:** S8.11.1-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(St.State) == 'Short' and AnyReset` | `St.State == 'Idle'` | 증명됨 |

### NVME-DST-010 포맷에 따른 시험의 중단

**While** 짧은 시험이나 긴 시험이 진행 중이고 Controller Level Reset이 겹치지 않는 동안, **When** 이 컨트롤러나 같은 NVM 서브시스템의 다른 컨트롤러가 받은, `StFormatAborts`에 해당하는 `FormatNVM` 명령이 성공하거나, 실패했더라도 NVM의 내용을 바꾸었으면, 컨트롤러는 시험을 중단하여 `St.State`를 시험 없음으로 바꿔야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 시험하던 매체의 데이터가 포맷으로 바뀌어 비교 결과가 의미를 잃는다
- **검증:** 시험: FNA 비트가 0인 장치에서 시험 대상과 같은 NSID를 포맷하면 시험이 중단되고 다른 NSID를 포맷하면 계속되며 비트가 1인 장치에서는 항상 중단된다
- **출처:** S8.11.1-03, S8.11.2-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `StStandard and StFormatAborts and not AnyReset` | `St.State == 'Idle'` | 증명됨 |

### NVME-DST-011 Sanitize에 따른 시험의 중단

**While** 자체 시험이 진행 중인 동안, **When** NVM 서브시스템의 Sanitize 작업이 시작되면, 컨트롤러는 시험을 중단하여 `St.State`를 시험 없음으로 바꿔야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 서브시스템의 모든 매체가 지워지는 동안에는 매체를 시험할 수 없다
- **검증:** 시험: 긴 시험 중에 다른 컨트롤러로 Sanitize를 시작해도 시험을 수행하던 컨트롤러의 로그 06h 현재 동작이 0h가 된다
- **출처:** S8.11.1-03, S8.11.2-05, S5.24-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `StActive and SanBegins` | `St.State == 'Idle'` | 증명됨 |

### NVME-DST-012 중단 명령에 따른 시험의 중단

**While** 자체 시험이 진행 중이고 Controller Level Reset이 겹치지 않는 동안, **When** 중단(STC Fh)을 요청한 `SelfTest` 명령이 성공하면, 컨트롤러는 시험을 중단하여 `St.State`를 시험 없음으로 바꿔야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 호스트가 시험보다 급한 작업을 위해 시험을 멈출 수 있다
- **검증:** 시험: 긴 시험 중에 STC Fh를 보내면 성공으로 끝나고 로그 06h의 현재 동작이 0h이며 최신 결과가 명령에 의한 중단이다
- **출처:** S8.11.1-04, S8.11.2-06, X8.11-A, X5.8-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `StActive and StAbortCommand and not AnyReset` | `St.State == 'Idle'` | 증명됨 |

### NVME-DST-017 다른 컨트롤러가 시작한 시험의 중단

**Where** NVM 서브시스템이 한 번에 자체 시험 하나만 지원하는(`IDC.DSTO_One`이 1인) 경우, **While** 같은 NVM 서브시스템의 다른 컨트롤러가 시작한 자체 시험이 진행 중인 동안, **When** 중단(STC Fh)을 요청한 `SelfTest` 명령이 성공하면, NVM 서브시스템은 그 다른 컨트롤러의 시험을 중단해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 시험이 서브시스템 전체에서 하나뿐이면 어느 컨트롤러로든 그 시험을 멈출 수 있어야 새 시험을 시작할 수 있다
- **검증:** 시험: DSTO 비트 0이 1인 장치에서 컨트롤러 하나로 긴 시험을 시작하고 다른 컨트롤러로 STC Fh를 보내면 두 컨트롤러에서 읽은 로그 06h의 현재 동작이 0h이고 가장 최근 결과가 1h이다
- **출처:** X5.8-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `StOthersBusy and StAbortCommand` | `St.StopsOther` | 증명됨 |

### NVME-DST-018 다른 컨트롤러가 받은 중단 명령

**While** 이 컨트롤러가 시작한 자체 시험이 진행 중이고 Controller Level Reset이 겹치지 않는 동안, **When** DSTO 비트 0이 1인 NVM 서브시스템의 다른 컨트롤러가 받은 중단(STC Fh) 명령이 그 시험을 대상으로 하면, 컨트롤러는 시험을 중단하여 `St.State`를 시험 없음으로 바꿔야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 중단을 요청받은 컨트롤러와 시험을 수행하는 컨트롤러가 다르면 시험이 계속될 수 있다
- **검증:** 시험: DSTO 비트 0이 1인 장치에서 긴 시험을 시작한 컨트롤러가 다른 컨트롤러의 STC Fh 뒤에 새 시험 요청을 0h/00h로 끝낸다
- **출처:** X5.8-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.DSTO_One and StActive and St.PeerAborts and not AnyReset` | `St.State == 'Idle'` | 증명됨 |

### NVME-DST-013 중단이 선택인 상황

**While** Controller Level Reset이 겹치지 않는 동안, **If** 모든 네임스페이스를 시험하는 중에, 이 컨트롤러나 같은 NVM 서브시스템의 다른 컨트롤러가 처리한 네임스페이스 하나만의 포맷이 성공하거나 실패했더라도 NVM의 내용을 바꾸었거나, 시험이 지정한 네임스페이스가 목록에서 없어지면, 컨트롤러는 진행 중인 짧은 시험이나 긴 시험을 중단할 수 있다

- **분류:** 기능 · 허용 · EARS 복합
- **근거:** 나머지 네임스페이스의 시험은 계속할 수 있으므로 구현이 고른다
- **검증:** 검사: 호스트 소프트웨어가 두 상황에서 시험이 계속되는 경우와 중단된 경우를 모두 오류 없이 처리한다
- **출처:** S8.11.1-05, X8.11-C, X8.11-D

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `StStandard and StFormatMayAbort and not AnyReset` | `St.OptAborts` 허용 | 증명됨 |
| C2 | `StStandard and St.NsRemoved and not AnyReset` | `St.OptAborts` 허용 | 증명됨 |

### NVME-DST-014 선택에 따른 중단의 결과

**If** 리셋이 겹치지 않은 NVME-DST-013의 상황이나 공급사 고유 시험이 리셋이나 Figure 479에서 중단이 필수이거나 선택인 포맷을 만난 상황에서 컨트롤러가 `St.OptAborts`로 중단을 고르면, 컨트롤러는 `St.State`를 시험 없음으로 바꿔야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 중단한 시험이 진행 중으로 보이면 호스트가 새 시험을 시작하지 못한다
- **검증:** 시험: 시험 대상 네임스페이스를 삭제한 뒤 로그 06h의 현재 동작이 0h이면 최신 결과가 네임스페이스 제거에 의한 중단이다
- **출처:** S8.11.1-05, X8.11-C, X8.11-D

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `StStandard and (StFormatMayAbort or St.NsRemoved) and St.OptAborts and not AnyReset` | `St.State == 'Idle'` | 증명됨 |
| C2 | `StVendorEvent and St.OptAborts` | `St.State == 'Idle'` | 증명됨 |

### NVME-DST-015 리셋을 넘는 긴 시험의 유지

**While** 긴 자체 시험이 진행 중이고 Sanitize 작업이 같은 단계에 시작되지 않는 동안, **When** Controller Level Reset이 일어나면, 컨트롤러는 긴 자체 시험의 `St.State`와 `St.NSID`를 그대로 유지해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 몇 시간이 걸리는 시험을 리셋마다 처음부터 다시 하면 끝나지 않을 수 있다
- **검증:** 시험: 긴 시험 중에 네 종류의 리셋과 전원 차단을 각각 일으킨 뒤에도 로그 06h의 현재 동작이 2h이고 대상 NSID가 그대로이다
- **출처:** S8.11.2-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(St.State) == 'Extended' and AnyReset and not SanBegins` | `St.State == 'Extended' and stable(St.NSID)` | 증명됨 |

### NVME-DST-016 재개하는 긴 시험의 위치

**While** 긴 자체 시험이 진행 중이고 Sanitize 작업의 시작이 겹치지 않는 동안, **When** Controller Level Reset이 일어나면, 컨트롤러는 리셋 직전에 수행하던 segment 이후에서 재개하도록 `St.Segment`를 이전 값 이상으로 두는 것이 권고된다

- **분류:** 성능 · 권고 · EARS 복합
- **근거:** 이미 끝낸 segment를 되풀이하면 시험 시간이 늘어난다
- **검증:** 시험: 진행률 50%에서 리셋한 뒤 처음 읽은 진행률이 그때의 segment가 시작된 진행률보다 작지 않다
- **출처:** S8.11.2-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(St.State) == 'Extended' and AnyReset and not SanBegins` | `St.Segment >= pre(St.Segment)` | 증명됨 |

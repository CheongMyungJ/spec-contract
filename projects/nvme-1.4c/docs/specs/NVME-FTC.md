<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# NVME-FTC LBA 상태와 제출 큐 연결과 공급사 고유 정보의 UUID와 I/O 크기 권고

Get LBA Status 기능(8.22), 제출 큐와 NVM Set의 연결(8.23), 공급사 고유 정보의 UUID 선택(8.24), I/O 크기와 정렬의 권고(8.25)를 정합니다.

상태: active · 요구사항 40개 · 계약이 있는 요구사항 40개

## 요구사항

### NVME-FTC-001 Get LBA Status 기능의 능력 비트

**Where** NVM 서브시스템이 Get LBA Status 기능을 지원하는 경우, NVM 서브시스템은 `IDC.OACS_LbaStatus`와 `IDC.OAES_LbaStatusAlert`와 `IDC.LPA_Extended`를 1로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 호스트는 세 비트로 명령과 알림과 긴 로그 읽기를 쓸 수 있는지 판단한다
- **검증:** 시험: Get LBA Status 기능을 지원하는 컨트롤러에서 OACS 비트 9와 OAES 비트 13과 LPA 비트 2가 모두 1이다
- **출처:** S8.22-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.GetLbaStatus` | `IDC.OACS_LbaStatus and IDC.OAES_LbaStatusAlert and IDC.LPA_Extended` | 증명됨 |

### NVME-FTC-002 Get LBA Status 기능의 로그와 설정 지원

**Where** NVM 서브시스템이 Get LBA Status 기능을 지원하는 경우, NVM 서브시스템은 로그 0Eh(LBA Status Information)와 기능 15h(LBA Status Information Attributes)를 지원해야 한다

- **분류:** 인터페이스 · 필수 · EARS 선택 기능
- **근거:** 조사할 범위와 보고 간격을 이 로그와 기능으로 다룬다
- **검증:** 시험: 로그 0Eh의 Get Log Page와 기능 15h의 Get Features가 모두 성공한다
- **출처:** S8.22-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.GetLbaStatus` | `Impl.LID_LbaStatus and FCAP.LbaStatusInfo_Supported` | 증명됨 |

### NVME-FTC-003 Get LBA Status 명령 지원

**Where** NVM 서브시스템이 Get LBA Status 기능을 지원하는 경우, **When** `CC.CSS`가 NVM Command Set을 고른 상태에서 `GetLbaStatus` 명령을 처리하면, 컨트롤러는 지원하지 않는 opcode라는 이유로 명령을 실패시키지 않아야 한다

- **분류:** 인터페이스 · 필수 · EARS 복합
- **근거:** 이 명령이 없으면 로그가 가리킨 범위의 세부 상태를 알 수 없다
- **검증:** 시험: 유효한 필드를 넣은 opcode 86h 명령이 0h/01h가 아닌 상태로 끝난다
- **출처:** S8.22-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.GetLbaStatus and CC.CSS == 'NVM' and cmd.op == 'GetLbaStatus'` | `cqe.status != 'InvalidOpcode'` | 조건부 증명 |

### NVME-FTC-004 사용 전 보고 간격 확인

**When** 로그 0Eh를 읽거나 `GetLbaStatus` 명령을 제출하면, 호스트는 그 전에 기능 15h를 읽어 현재 `FEAT.LbaStatusInfo_LSIRI` 값을 알고 있는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 이벤트
- **근거:** 보고 간격을 모르면 알림을 얼마나 기다릴지 정할 수 없다
- **검증:** 시험: 초기화 뒤 첫 로그 0Eh 읽기와 첫 Get LBA Status 명령보다 기능 15h의 Get Features가 먼저 관찰된다
- **출처:** S8.22-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not LsiriWasRead` | `cmd.op != 'GetLbaStatus'` | 증명됨 |
| C2 | `not LsiriWasRead and cmd.op == 'GetLogPage'` | `cmd.LID != 'LbaStatus'` | 조건부 증명 |
| C3 | `UsesLbaStatus` | `Host.KnownLsiri == pre(FEAT.LbaStatusInfo_LSIRI)` | 조건부 증명 |

### NVME-FTC-005 사용 전 LBA 상태 정보 알림 켜기

**Where** 호스트가 LBA Status Information Alert를 받으려는 경우, **While** `FEAT.AsyncEventCfg_LbaStatusAlert`가 0인 동안, 호스트는 로그 0Eh를 읽거나 `GetLbaStatus` 명령을 제출하지 않는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 복합
- **근거:** 알림은 기본값으로 꺼져 있다
- **검증:** 시험: 알림을 쓰는 드라이버에서 첫 로그 0Eh 읽기보다 비트 13이 1인 기능 0Bh 설정이 먼저 관찰된다
- **출처:** S8.22-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Host.WantsLsiAlert and not pre(FEAT.AsyncEventCfg_LbaStatusAlert)` | `not UsesLbaStatus` | 조건부 증명 |

### NVME-FTC-006 LBA Status Information Alert 전송

**While** `FEAT.AsyncEventCfg_LbaStatusAlert`가 1이고 지워지지 않은 이전 알림이 없는 동안, **If** Tracked LBA가 있으면서 보고 간격이 지났거나 합계 임계값을 넘은 경우 또는 읽기 오류를 일으킬 수 있는 부품 고장이 생긴 경우, 컨트롤러는 LBA Status Information Alert를 보내야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 호스트가 복구할 수 없는 블록을 읽기 전에 다른 사본에서 되살릴 수 있다
- **검증:** 시험: 보고 간격을 100ms로 두고 복구 불가 블록을 만들면 간격이 지난 뒤 이벤트가 유형 2h 정보 05h로 완료되고 다이 고장을 주입하면 간격과 관계없이 완료된다
- **출처:** S8.22-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(FEAT.AsyncEventCfg_LbaStatusAlert) and not LSI.AlertPending and LSI.Tracked > 0 and (LsiIntervalPast or LSI.OverThreshold)` | `AE.Raised == 'LbaStatusAlert'` | 조건부 증명 |
| C2 | `pre(FEAT.AsyncEventCfg_LbaStatusAlert) and not LSI.AlertPending and LsiNewFailure` | `AE.Raised == 'LbaStatusAlert'` | 조건부 증명 |

### NVME-FTC-007 알림 뒤의 로그 전체 읽기

**When** LBA Status Information Alert를 받으면, 호스트는 RAE가 1인 `GetLogPage` 명령을 하나 이상 보내 로그 0Eh 전체를 읽는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 이벤트
- **근거:** RAE가 1이면 여러 명령으로 나누어 읽는 동안 내용이 바뀌지 않는다
- **검증:** 시험: 8KiB 크기의 로그를 4KiB씩 읽는 호스트에서 알림 뒤에 RAE가 1인 읽기 두 번이 관찰되고 그 전에는 RAE가 0인 읽기가 없다
- **출처:** S8.22-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `ReadsLbaStatusLog and Host.LsiAlertOpen and Host.LsiCovered < pre(LOG.LbaStatus_Bytes)` | `cmd.RAE` | 조건부 증명 |
| C2 | `Host.LsiAlertOpen and Host.LsiCovered < pre(LOG.LbaStatus_Bytes)` | `not Host.LsiDone` | 조건부 증명 |

### NVME-FTC-008 읽는 동안의 로그 내용 고정

**While** 호스트가 RAE를 1로 두고 로그 0Eh를 읽기 시작한 뒤 RAE를 0으로 두고 다시 읽기 전까지의 상태에서, 컨트롤러는 `LOG.LbaStatus_Content`를 바꾸거나 새로 찾아낸 블록의 범위를 로그에 넣지 않아야 한다

- **분류:** 데이터 · 필수 · EARS 상태
- **근거:** 나누어 읽은 조각들이 같은 시점의 내용이어야 한다
- **검증:** 시험: RAE가 1인 첫 읽기 뒤에 새 복구 불가 블록을 만들어도 RAE가 0인 읽기 전까지는 로그의 모든 바이트가 첫 읽기와 같다
- **출처:** S8.22-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `ReadsLbaStatusLog and Done and cmd.RAE` | `LSI.ReadOpen` | 증명됨 |
| C2 | `ReadsLbaStatusLog and Done and not cmd.RAE` | `not LSI.ReadOpen` | 증명됨 |
| C3 | `pre(LSI.ReadOpen) and not (ReadsLbaStatusLog and Done and not cmd.RAE)` | `stable(LOG.LbaStatus_Content) and not LbaSt.NewRanges` | 증명됨 |

### NVME-FTC-009 로그가 가리킨 범위의 조사

**When** 읽어 둔 로그 0Eh의 처리를 마치면, 호스트는 그 로그의 모든 LBA Range Descriptor를 `GetLbaStatus` 명령으로 조사한 뒤에 마치는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 이벤트
- **근거:** 로그는 범위만 알려 주고 블록별 상태는 명령으로만 알 수 있다
- **검증:** 시험: 설명자가 3개인 로그를 받으면 세 범위 각각을 모두 덮는 Get LBA Status 명령이 관찰된다
- **출처:** S8.22-06

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Host.LsiDone` | `Host.DescsExamined >= LSI.DescCount` | 조건부 증명 |

### NVME-FTC-010 다시 읽은 Generation Counter의 비교

**When** RAE를 0으로 두고 로그 0Eh의 헤더를 다시 읽으면, 호스트는 처음 읽은 값과 `LOG.LbaStatus_LSGC`가 같으면 읽어 둔 내용을 최신으로 보고 다르면 최신으로 보지 않는 것이 권고된다

- **분류:** 데이터 · 권고 · EARS 이벤트
- **근거:** 값이 다르면 읽어 둔 내용보다 새로운 자료가 로그에 있다
- **검증:** 시험: 다시 읽은 카운터가 처음 값보다 1 크면 호스트가 로그 전체를 다시 읽는다
- **출처:** S8.22-07

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(ReadsLbaStatusLog and Done and not cmd.RAE)` | `Host.LsiFresh == (Host.LsiGen == pre(LOG.LbaStatus_LSGC))` | 조건부 증명 |

### NVME-FTC-011 새 자료가 있을 때의 이른 다시 읽기

**If** RAE를 0으로 두고 마지막으로 다시 읽은 LBA Status Generation Counter가 RAE를 1로 두고 처음 읽은 값과 다르면, 호스트는 `LSI.LSIPI`가 정한 간격이 지나기 전에 RAE를 0으로 두고 로그 0Eh를 다시 읽을 수 있다

- **분류:** 성능 · 허용 · EARS 이상 상황
- **근거:** 읽어 둔 내용이 이미 낡았으므로 기다릴 이유가 없다
- **검증:** 시험: LSIPI가 10(1초)이고 카운터가 다르면 1초 안에 다시 읽은 명령을 컨트롤러가 성공으로 끝낸다
- **출처:** S8.22-08

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Host.LsiNewer` | `ReadsLbaStatusLog and not cmd.RAE and T.SinceLsiRead < ms(100 * LSI.LSIPI)` 허용 | 증명됨 |

### NVME-FTC-012 DTWIN에서의 예측 가능한 지연

**While** Predictable Latency Mode가 켜진 `PLM.SetObserved`번 NVM Set이 DTWIN에 머무는 동안, **When** 그 NVM Set의 네임스페이스를 향한 I/O 명령을 성공이나 오류로 완료하면, 컨트롤러는 네임스페이스와 관계없이 `Impl.DtwinLatencyMax` 이하의 지연 시간으로 완료해야 한다

- **분류:** 성능 · 필수 · EARS 복합
- **근거:** 이 모드의 목적은 지연 시간을 미리 알 수 있게 하는 것이다
- **검증:** 시험: 한 NVM Set의 네임스페이스 둘에 DTWIN 한도 안의 부하를 1시간 주면 두 네임스페이스의 최대 지연 시간이 모두 문서에 적힌 상한 이하이다
- **출처:** S8.22.1.2-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `InDtwin and StaysDtwin and IsIO and IDNS.NVMSETID == PLM.SetObserved and cqe.status != 'None'` | `IO.Latency <= Impl.DtwinLatencyMax` | 증명됨 |

### NVME-FTC-013 제출 큐 연결 지원 표시

**Where** 컨트롤러가 제출 큐와 NVM Set의 연결을 지원하는 경우, 컨트롤러는 `IDC.CTRATT_SqAssoc`을 1로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 호스트는 이 비트를 보고 큐 생성 명령의 NVM Set 번호를 쓴다
- **검증:** 시험: 연결을 지원하는 컨트롤러에서 CTRATT 비트 8이 1이다
- **출처:** S8.22.1.2-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.SqAssoc` | `IDC.CTRATT_SqAssoc` | 증명됨 |

### NVME-FTC-014 제출 큐 연결의 전제 기능 표시

**Where** 컨트롤러가 제출 큐와 NVM Set의 연결을 지원하는 경우, 컨트롤러는 `IDC.CTRATT_NvmSets`와 `IDC.CTRATT_PLM`을 1로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 연결은 NVM Set마다 지연을 예측하게 하는 모드를 돕는 기능이다
- **검증:** 시험: CTRATT 비트 8이 1인 컨트롤러에서 비트 2와 비트 5도 1이다
- **출처:** S8.22.1.2-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.SqAssoc` | `IDC.CTRATT_NvmSets and IDC.CTRATT_PLM` | 증명됨 |

### NVME-FTC-015 제출 큐마다의 NVM Set 연결

**Where** `IDC.CTRATT_SqAssoc`이 1이고 호스트가 연결의 이점을 얻으려는 경우, **When** `CreateIOSQ` 명령을 제출하면, 호스트는 `cmd.NVMSETID`에 0이 아닌 NVM Set 번호를 넣어야 한다

- **분류:** 인터페이스 · 필수 · EARS 복합
- **근거:** 연결하지 않은 큐가 있으면 컨트롤러가 큐별로 자원을 나눌 수 없다
- **검증:** 시험: 연결을 쓰는 호스트가 만든 모든 I/O 제출 큐의 생성 명령에서 CDW12의 NVM Set 번호가 0이 아니다
- **출처:** S8.23-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.CTRATT_SqAssoc and Host.UsesSqAssoc and cmd.op == 'CreateIOSQ'` | `cmd.NVMSETID != 0` | 조건부 증명 |

### NVME-FTC-016 연결된 제출 큐로만 보내기

**Where** `IDC.CTRATT_SqAssoc`이 1이고 호스트가 연결의 이점을 얻으려는 경우, **When** 네임스페이스를 지정한 I/O 명령을 제출하면, 호스트는 그 네임스페이스가 속한 NVM Set과 연결된 제출 큐에만 넣어야 한다

- **분류:** 인터페이스 · 필수 · EARS 복합
- **근거:** 다른 NVM Set의 명령이 섞이면 예측 가능한 지연이 나빠질 수 있다
- **검증:** 시험: 부하 중에 모든 I/O 명령의 네임스페이스가 속한 NVM Set 번호가 그 제출 큐를 만들 때 넣은 번호와 같다
- **출처:** S8.23-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.CTRATT_SqAssoc and Host.UsesSqAssoc and IsIO and cmd.NsidKind == 'Active'` | `Host.SqAssocSet == IDNS.NVMSETID` | 조건부 증명 |

### NVME-FTC-017 UUID 선택 지원 비트의 설정

**Where** Commands Supported and Effects 로그를 지원하는 경우, **When** UUID 선택을 지원하는 명령의 항목을 보고하면, 컨트롤러는 `LOG.CmdEffects_UUID`를 1로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 복합
- **근거:** 호스트는 이 비트가 1인 명령에만 UUID Index를 넣는다
- **검증:** 시험: Get Log Page가 UUID 선택을 지원하는 컨트롤러에서 로그 05h의 opcode 02h 항목 비트 19가 1이다
- **출처:** S8.24.2-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.LPA_CmdEffects and Op.Supported and Op.SelectsUuid` | `LOG.CmdEffects_UUID` | 증명됨 |

### NVME-FTC-018 UUID 선택 지원 비트의 해제

**Where** Commands Supported and Effects 로그를 지원하는 경우, **When** UUID 선택을 지원하지 않는 명령의 항목을 보고하면, 컨트롤러는 `LOG.CmdEffects_UUID`를 0으로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 복합
- **근거:** 비트가 잘못 1이면 호스트가 무시되는 UUID Index를 믿고 다른 정의의 자료를 읽는다
- **검증:** 시험: UUID 선택을 지원하지 않는 모든 opcode의 로그 05h 항목에서 비트 19가 0이다
- **출처:** S8.24.2-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.LPA_CmdEffects and not Op.SelectsUuid` | `not LOG.CmdEffects_UUID` | 증명됨 |

### NVME-FTC-019 UUID List 보고 지원

**Where** UUID 선택을 지원하는 명령이 하나 이상 있는 경우, 컨트롤러는 `IDC.CTRATT_UuidList`를 1로 보고하고 CNS 17h(UUID List)의 `Identify`를 지원해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 목록이 없으면 호스트가 넣을 UUID Index를 알 수 없다
- **검증:** 시험: 로그 05h에서 비트 19가 1인 항목이 있는 컨트롤러는 CTRATT 비트 9가 1이고 CNS 17h의 Identify가 성공한다
- **출처:** S8.24.2-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.AnyUuidSel` | `IDC.CTRATT_UuidList and Impl.CnsUuidList` | 증명됨 |

### NVME-FTC-020 지정한 UUID의 정의 사용

**If** `cmd.UIDX`가 가리키는 항목이 유효한 UUID이고 컨트롤러가 요청된 정보에 대해 그 UUID의 정의를 지원하면, 컨트롤러는 명령을 그 UUID가 정한 공급사 고유 정보로 처리해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 같은 식별자라도 UUID에 따라 내용의 뜻이 다르다
- **검증:** 시험: 로그 D0h의 정의 둘을 지원하는 컨트롤러에서 UUID Index 1과 2로 읽은 내용이 각각 두 정의의 형식을 따른다
- **출처:** S8.24.2-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.AsksVs and cmd.UIDX != 0 and UUIDL.Entry == 'Valid' and UUIDL.HasDef and Done` | `VS.Processed and VS.DefIndex == cmd.UIDX` | 증명됨 |
| C2 | `cmd.AsksVs and cmd.UIDX != 0 and UUIDL.Entry == 'Valid' and UUIDL.HasDef` | `not VS.UuidRejected` | 증명됨 |

### NVME-FTC-021 UUID를 지정하지 않은 명령의 처리

**If** 공급사 고유 정보를 다루는 명령의 `cmd.UIDX`가 0이면, 컨트롤러는 UUID Index를 이유로 명령을 중단하지 않고 공급사 고유 정보로 처리해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** UUID를 모르는 이전 호스트의 명령도 동작해야 한다
- **검증:** 시험: UUID Index가 0인 공급사 고유 로그 읽기가 성공하고 컨트롤러가 고른 정의의 내용을 돌려준다
- **출처:** S8.24.2-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.AsksVs and cmd.UIDX == 0 and Done` | `VS.Processed` | 증명됨 |
| C2 | `cmd.AsksVs and cmd.UIDX == 0` | `not VS.UuidRejected` | 증명됨 |

### NVME-FTC-022 쓸 수 없는 UUID Index의 거부

**If** `cmd.UIDX`가 가리키는 항목이 0h이거나 NVMe Invalid UUID이거나 요청된 정보에 대해 지원하지 않는 UUID이면, 컨트롤러는 명령을 `InvalidField` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 호스트가 뜻하지 않은 정의의 정보를 받지 않게 한다
- **검증:** 시험: 목록 끝을 넘은 번호, NVMe Invalid UUID가 있는 번호, 그 로그의 정의가 없는 UUID의 번호로 보낸 명령이 모두 0h/02h로 끝난다
- **출처:** S8.24.2-06

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.AsksVs and cmd.UIDX != 0 and (UUIDL.Entry in {'Zero','Invalid'} or not UUIDL.HasDef)` | `cqe.status`로 `InvalidField` 보고 | 조건부 증명 |

### NVME-FTC-023 새 UUID의 추가 위치

**If** 이후 펌웨어 이미지가 이전 이미지에서 지원하지 않던 UUID를 지원하면, NVM 서브시스템은 그 UUID를 이전 UUID List의 마지막 항목보다 뒤에 두는 것이 권고된다

- **분류:** 데이터 · 권고 · EARS 이상 상황
- **근거:** 앞쪽 항목이 밀리면 이전 번호를 쓰는 호스트가 다른 UUID를 지정하게 된다
- **검증:** 검사: 두 펌웨어 이미지의 UUID List를 비교하면 새로 나타난 유효한 UUID의 번호가 모두 이전 목록의 항목 수보다 크다
- **출처:** S8.24.2-07

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `FwNew.SlotIsAdded` | `UUIDL.Slot > FwOld.UuidCount` | 증명됨 |

### NVME-FTC-024 지원을 끝낸 UUID의 제거 방법

**If** 이전 이미지의 UUID List 항목이 유효한 UUID인데 이후 이미지의 같은 항목이 그 UUID가 아니면, NVM 서브시스템은 그 항목을 NVMe Invalid UUID로 바꾸는 것이 권고된다

- **분류:** 데이터 · 권고 · EARS 이상 상황
- **근거:** 자리를 남겨 두어야 뒤 항목의 번호가 바뀌지 않는다
- **검증:** 검사: 두 이미지의 목록을 비교하면 사라진 UUID의 항목이 모두 FFFFFFFF_FFFFFFFF_7FFFFFFF_FFFFFFFFh이다
- **출처:** S8.24.2-07

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `FwOld.Uuid != 0 and FwOld.Uuid != NvmeInvalidUuid and FwNew.Uuid != FwOld.Uuid` | `FwNew.Uuid == NvmeInvalidUuid` | 증명됨 |

### NVME-FTC-025 NVMe Invalid UUID 항목의 재사용 금지

**If** 이전 이미지의 UUID List 항목이 NVMe Invalid UUID이면, NVM 서브시스템은 이후 이미지의 같은 항목에 유효한 UUID를 넣지 않는 것이 권고된다

- **분류:** 데이터 · 권고 · EARS 이상 상황
- **근거:** 항목마다 유효한 UUID가 하나뿐이어야 이전 번호가 다른 UUID를 가리키지 않는다
- **검증:** 검사: 이전 이미지에서 NVMe Invalid UUID였던 모든 항목이 이후 이미지에서도 유효한 UUID가 아니다
- **출처:** S8.24.2-07

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `FwOld.Uuid == NvmeInvalidUuid` | `not UuidIsValid` | 증명됨 |

### NVME-FTC-026 UUID List의 길이 유지

**When** 이후 펌웨어 이미지를 만들면, NVM 서브시스템은 UUID List의 항목 수를 이전 이미지보다 줄이지 않는 것이 권고된다

- **분류:** 데이터 · 권고 · EARS 이벤트
- **근거:** 목록이 짧아졌다가 다시 늘면 같은 번호에 다른 UUID가 놓일 수 있다
- **검증:** 검사: 연속한 두 펌웨어 이미지에서 0h가 아닌 UUID 항목의 수가 줄지 않는다
- **출처:** S8.24.2-07

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `FwOld.UuidCount > 0` | `FwNew.UuidCount >= FwOld.UuidCount` | 증명됨 |

### NVME-FTC-027 UUID가 바뀐 이미지의 즉시 활성화 금지

**If** 리셋 없는 활성화를 요청한 `FwCommit` 명령의 이미지에서 UUID List의 한 항목이라도 유효한 UUID가 기존 이미지의 NVMe Invalid UUID나 다른 유효한 UUID를 대신하면, 컨트롤러는 명령을 성공으로 끝내지 않고 리셋 없이 그 이미지의 실행을 시작하지 않아야 한다

- **분류:** 안전 · 필수 · EARS 이상 상황
- **근거:** 초기화를 다시 하지 않은 호스트가 이전 번호로 다른 UUID를 지정하게 된다
- **검증:** 시험: 3번 항목의 UUID를 바꾼 이미지를 CA 011b로 커밋하면 활성화에 리셋이 필요하다는 상태로 끝나고 리셋 전까지 이전 UUID List가 보고된다
- **출처:** S8.24.2-08

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'FwCommit' and cmd.CA == 3 and UuidSlotReused` | `cqe.status != 'Success' and not Fw.ActivatesNew` | 조건부 증명 |

### NVME-FTC-028 UUID List 변경의 영향을 받는 컨트롤러의 리셋

**While** 내려받은 이미지의 UUID List에서 한 항목이라도 유효한 UUID가 기존 이미지의 NVMe Invalid UUID나 다른 유효한 UUID를 대신한 상태에서, **If** 그 컨트롤러에 Controller Level Reset이 일어나지 않으면, NVM 서브시스템은 그 컨트롤러에서 새 이미지의 실행을 시작하지 않아야 한다

- **분류:** 안전 · 필수 · EARS 복합
- **근거:** 리셋되지 않은 컨트롤러를 쓰는 호스트는 목록이 바뀐 것을 알 수 없다
- **검증:** 시험: 컨트롤러 둘인 서브시스템에서 이미지를 활성화하면 목록이 바뀐 두 컨트롤러 모두에서 CSTS.RDY가 0이 되었다가 다시 초기화된다
- **출처:** S8.24.2-09

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `UuidSlotReused and not AnyReset` | `not Fw.ActivatesNew` | 조건부 증명 |

### NVME-FTC-029 권고를 어긴 명령의 처리 결과

**If** 명령이 쓰기나 할당 해제의 권장 크기와 정렬 또는 최적 I/O 경계를 어겼으면, 컨트롤러는 그 이유로 명령을 중단하지 않고 요청된 동작을 규격대로 수행해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 권고는 성능에만 영향을 주며 결과의 정확성은 달라지지 않는다
- **검증:** 시험: NPWG가 7이고 NPDG가 255인 장치에서 LBA 3부터 5블록을 쓰는 명령이 성공하고 읽은 값이 쓴 값과 같고 이웃 블록이 그대로이며 LBA 3부터 5블록을 할당 해제하는 Dataset Management도 성공한다
- **출처:** S8.25-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `BreaksIoAdvice or BreaksDeallocAdvice` | `not IO.AdviceRejected` | 증명됨 |
| C2 | `BreaksIoAdvice and Done` | `IO.BlocksDone == cmd.NLB + 1` | 증명됨 |

### NVME-FTC-030 쓰기 명령의 권장 크기

**Where** `IDNS.NSFEAT_OPTPERF`가 1이고 쓰기 단위 하나가 최적 I/O 경계 간격 안에 들어가는 경우, **When** `STR.SWS`와 NPWG가 배수 관계가 아닌 스트림 쓰기를 뺀 `Write`나 `WriteUncorrectable`이나 `WriteZeroes` 명령을 제출하면, 호스트는 논리 블록 수를 NPWG가 나타내는 블록 수의 배수로 하는 것이 권고된다

- **분류:** 성능 · 권고 · EARS 복합
- **근거:** 단위에 못 미치는 쓰기는 이전 데이터를 읽어 합치는 내부 동작을 일으킨다
- **검증:** 시험: NPWG가 7인 네임스페이스에 보내는 쓰기 명령의 블록 수(NLB+1)가 모두 8의 배수이고 SWS가 4여도 스트림을 지정한 쓰기의 블록 수가 8의 배수이다
- **출처:** S8.25-02, S8.25.1-07

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `WriteUnitFits and WritesLba and not StreamConflict` | `cmd.Len_RemNPWG == 0 and cmd.NLB >= blocks(IDNS.NPWG)` | 조건부 증명 |

### NVME-FTC-031 스트림 쓰기의 권장 크기

**While** 네임스페이스에서 Streams Directive가 켜져 있고 `STR.SWS`가 0이 아니면서 명령 하나와 최적 I/O 경계 간격 안에 들어가는 동안, **When** 스트림을 지정한 쓰기 명령을 제출하면, 호스트는 논리 블록 수를 `STR.SWS`의 배수로 하는 것이 권고된다

- **분류:** 성능 · 권고 · EARS 복합
- **근거:** 스트림은 이 크기로 매체에 기록될 때 성능이 가장 좋다
- **검증:** 시험: SWS가 32인 네임스페이스에 스트림을 지정하여 보내는 쓰기 명령의 블록 수가 모두 32의 배수이다
- **출처:** S8.25-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `StreamWrite and StreamUnitFits` | `cmd.Len_RemSWS == 0 and cmd.NLB + 1 >= STR.SWS` | 조건부 증명 |

### NVME-FTC-032 쓰기 명령의 시작 위치 정렬

**Where** `IDNS.NSFEAT_OPTPERF`가 1인 경우, **When** `Write`나 `WriteUncorrectable`이나 `WriteZeroes` 명령을 제출하면, 호스트는 `cmd.SLBA`를 NPWA가 나타내는 블록 수에 맞추어 정렬하는 것이 권고된다

- **분류:** 성능 · 권고 · EARS 복합
- **근거:** 크기만 맞고 정렬이 어긋나면 명령의 앞과 뒤에서 모두 내부 읽기가 생긴다
- **검증:** 시험: NPWA가 7인 네임스페이스에 보내는 쓰기 명령의 SLBA가 모두 8의 배수이다
- **출처:** S8.25-03, S8.25.1-07, S8.25-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDNS.NSFEAT_OPTPERF and WritesLba` | `cmd.SLBA_RemNPWA == 0 and (cmd.SLBA == 0 or cmd.SLBA > blocks(IDNS.NPWA))` | 조건부 증명 |

### NVME-FTC-033 할당 해제 범위의 권장 크기와 정렬

**Where** `IDNS.NSFEAT_OPTPERF`가 1인 경우, **When** AD 비트가 1인 `DSM` 명령에 스트림과 연결되지 않은 범위를 넣으면, 호스트는 범위의 길이를 NPDG가 나타내는 블록 수의 배수로 하고 시작 위치를 NPDA가 나타내는 블록 수에 맞추는 것이 권고된다

- **분류:** 성능 · 권고 · EARS 복합
- **근거:** 단위에 맞는 범위만 매체의 삭제 단위를 통째로 비울 수 있다
- **검증:** 시험: NPDG와 NPDA가 255인 네임스페이스에 보내는 할당 해제 범위의 길이와 시작 LBA가 모두 256의 배수이다
- **출처:** S8.25-04, S8.25.1-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDNS.NSFEAT_OPTPERF and Deallocates and not StreamRange` | `RNG.Len_RemNPDG == 0 and (RNG.Len == 0 or RNG.Len > blocks(IDNS.NPDG)) and RNG.SLBA_RemNPDA == 0 and (RNG.SLBA == 0 or RNG.SLBA > blocks(IDNS.NPDA))` | 증명됨 |

### NVME-FTC-034 스트림에 연결된 블록의 할당 해제

**While** 네임스페이스에서 Streams Directive가 켜져 있고 `STR.SgsBlocks`가 0이 아닌 동안, **When** AD 비트가 1인 `DSM` 명령에 스트림과 연결된 논리 블록의 범위를 넣으면, 호스트는 범위의 길이와 시작 위치를 네임스페이스의 권장값보다 `STR.SgsBlocks`에 먼저 맞추는 것이 권고된다

- **분류:** 성능 · 권고 · EARS 복합
- **근거:** 컨트롤러는 스트림의 매체를 이 단위로 묶어 할당하고 비운다
- **검증:** 시험: SWS가 32이고 SGS가 4이면 스트림 블록의 할당 해제 범위가 128블록의 배수이고 128블록 경계에서 시작한다
- **출처:** S8.25-04, S8.25.1-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Deallocates and StreamRange and STR.SgsBlocks != 0` | `RNG.Len_RemSGS == 0 and (RNG.Len == 0 or RNG.Len >= STR.SgsBlocks) and RNG.SLBA_RemSGS == 0 and (RNG.SLBA == 0 or RNG.SLBA >= STR.SgsBlocks)` | 증명됨 |

### NVME-FTC-035 최적 I/O 경계가 적용되는 명령

**Where** `IDNS.NOIOB`가 0이 아닌 경우, **When** `Read`, `Compare`, `Verify`, `Write`, `WriteUncorrectable`, `WriteZeroes` 중 한 명령을 제출하면, 호스트는 논리 블록 범위가 다음 최적 I/O 경계를 넘지 않게 하는 것이 권고된다

- **분류:** 성능 · 권고 · EARS 복합
- **근거:** 경계를 넘는 명령은 둘로 나눈 명령보다 느릴 수 있다
- **검증:** 시험: NOIOB가 256일 때 여섯 명령 모두 LBA 250에서 시작하는 16블록 요청이 6블록과 10블록의 두 명령으로 나뉜다
- **출처:** S8.25.1-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDNS.NOIOB != 0 and LbaRangeOp` | `cmd.NLB + 1 <= cmd.BlocksToNoiob` | 조건부 증명 |

### NVME-FTC-036 스트림 쓰기 크기와 쓰기 단위의 관계

**Where** `IDNS.NSFEAT_OPTPERF`가 1이고 스트림을 지원하여 `STR.SWS`가 0이 아닌 경우, 컨트롤러는 `STR.SWS`를 NPWG가 나타내는 블록 수의 배수로 보고하는 것이 권고된다

- **분류:** 데이터 · 권고 · EARS 선택 기능
- **근거:** 배수 관계이면 호스트가 큰 값 하나만 지켜도 두 권고를 함께 만족한다
- **검증:** 시험: SWS를 (NPWG+1)로 나눈 나머지가 0이다
- **출처:** S8.25.1-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDNS.NSFEAT_OPTPERF and STR.SWS != 0` | `STR.SWS_RemNPWG == 0 and STR.SWS > blocks(IDNS.NPWG)` | 증명됨 |

### NVME-FTC-037 네임스페이스 권장값의 성능 효과

**Where** `IDNS.NSFEAT_OPTPERF`가 1이고 쓰기나 할당 해제의 권장 크기나 권장 정렬이나 최적 쓰기 크기(NOWS)가 블록 하나보다 크거나, 최적 I/O 경계(NOIOB)나 원자 경계(NABSN)를 보고하는 경우, 컨트롤러는 스트림을 쓰지 않는 작업 부하에서 이 속성들을 지킨 쪽의 처리량이 어긴 쪽보다 높게 속성 값을 보고하는 것이 권고된다

- **분류:** 성능 · 권고 · EARS 선택 기능
- **근거:** 효과가 없는 권장값은 호스트의 I/O 크기만 제한한다
- **검증:** 시험: 같은 양을 보고된 속성을 모두 지켜 쓰거나 할당 해제한 부하와 시작 위치를 한 블록 어긋나게 해 속성을 어긴 부하를 각각 10분 실행하면 앞의 처리량이 뒤의 처리량보다 높다
- **출처:** S8.25.1-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `(IDNS.NSFEAT_OPTPERF and (IDNS.NPWG > 0 or IDNS.NPWA > 0 or IDNS.NPDG > 0 or IDNS.NPDA > 0 or IDNS.NOWS > 0)) or IDNS.NOIOB > 0 or IDNS.NABSN > 0` | `Impl.IopsAligned > Impl.IopsUnaligned` | 증명됨 |

### NVME-FTC-038 NVM Set 구성에서의 최적 쓰기 크기

**Where** `IDC.CTRATT_NvmSets`가 1이고 `IDNS.NSFEAT_OPTPERF`가 1인 경우, 호스트는 `Host.OptWriteSize`로 NOWS가 나타내는 크기를 쓰는 것이 권고된다

- **분류:** 성능 · 권고 · EARS 선택 기능
- **근거:** NOWS는 한 NVM Set에 네임스페이스가 여럿이거나 NVM Set이 값을 정하지 않은 경우에도 맞는 값이다
- **검증:** 시험: NVM Set의 최적 쓰기 크기가 0h이고 NOWS가 31이고 LBADS가 12이면 드라이버가 알리는 최적 쓰기 크기가 131072바이트이다
- **출처:** S8.25.1-08, S8.25.1-09

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.CTRATT_NvmSets and IDNS.NSFEAT_OPTPERF` | `Host.OptWriteSize == bytes((IDNS.NOWS + 1) * pow2(IDNS.LBADS))` | 증명됨 |

### NVME-FTC-039 최적 쓰기 크기의 배수 관계

**Where** `IDNS.NSFEAT_OPTPERF`가 1인 경우, 컨트롤러는 NOWS가 나타내는 크기를 NPWG가 나타내는 쓰기 단위 하나 이상의 정수배로 보고하는 것이 권고된다

- **분류:** 데이터 · 권고 · EARS 선택 기능
- **근거:** 최적 크기의 쓰기가 최소 쓰기 단위도 함께 만족해야 한다
- **검증:** 시험: (NOWS+1)이 (NPWG+1) 이상이고 (NPWG+1)로 나눈 나머지가 0이다
- **출처:** S8.25.1-06, S5.15.2.1-20

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDNS.NSFEAT_OPTPERF` | `IDNS.NOWS_RemNPWG == 0 and IDNS.NOWS >= IDNS.NPWG` | 증명됨 |

### NVME-FTC-040 NOWS가 정의되지 않은 네임스페이스의 최적 쓰기 크기

**Where** `IDC.CTRATT_NvmSets`가 1이고 네임스페이스의 NVM Set이 `NVMSET.OptWriteSize`를 지정한 경우, **If** `IDNS.NSFEAT_OPTPERF`가 0이어서 NOWS가 정의되지 않으면, 호스트는 `Host.OptWriteSize`로 `NVMSET.OptWriteSize`를 쓰는 것이 권고된다

- **분류:** 성능 · 권고 · EARS 복합
- **근거:** 네임스페이스에 값이 없어도 NVM Set의 값이 같은 매체의 최적 크기를 나타낸다
- **검증:** 시험: NSFEAT 비트 4가 0이고 NVM Set의 최적 쓰기 크기가 131072바이트이면 드라이버가 알리는 최적 쓰기 크기가 131072바이트이다
- **출처:** S8.25.1-10

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.CTRATT_NvmSets and NVMSET.OptWriteSize != 0 and not IDNS.NSFEAT_OPTPERF` | `Host.OptWriteSize == NVMSET.OptWriteSize` | 증명됨 |

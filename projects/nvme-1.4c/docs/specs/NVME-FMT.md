<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# NVME-FMT Format NVM 명령

Format NVM 명령의 적용 범위와 보안 삭제 그리고 완료 상태를 정합니다 (5.23절).

상태: active · 요구사항 25개 · 계약이 있는 요구사항 25개

## 요구사항

### NVME-FMT-001 포맷의 적용 범위

**When** Format NVM 명령이 성공하면, 컨트롤러는 `FmtScope`에 드는 네임스페이스만 빠짐없이 포맷해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 적용 범위가 다르면 호스트가 지우려 하지 않은 데이터를 잃거나 지웠다고 믿은 데이터가 남는다
- **검증:** 시험: 연결된 네임스페이스 2개와 연결되지 않은 네임스페이스 1개를 두고 NSID가 FFFFFFFFh인 명령을 보낸다. 해당 FNA 비트가 0이면 연결된 2개만, 1이면 3개 모두 포맷된다. 비트가 0이고 NSID가 하나를 가리키면 그 하나만 포맷된다
- **출처:** 파생: Figure 331. 다른 요구사항의 "포맷이 적용된 네임스페이스"를 정하는 표인데 의무 문장으로 추출되지 않았다

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'FormatNVM' and Done` | `Fmt.Affects == FmtScope` | 증명됨 |

### NVME-FMT-002 포맷 이전 데이터의 반환 금지

**When** 네임스페이스에 저장된 사용자 데이터를 돌려주면, 컨트롤러는 그 네임스페이스에 적용된 가장 최근의 성공한 포맷 이후에 기록된 데이터만 돌려주어야 한다

- **분류:** 보안 · 필수 · EARS 이벤트
- **근거:** 포맷한 네임스페이스를 넘겨받은 다른 사용자가 이전 데이터를 읽으면 안 된다
- **검증:** 시험: 모든 블록에 표식을 쓰고 포맷한 뒤 전체 범위를 읽어도 표식이 하나도 나오지 않는다
- **출처:** S5.23-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Obs.ReturnsData` | `Obs.DataFormats == Obs.Formats` | 증명됨 |

### NVME-FMT-003 처리 중인 I/O가 있을 때의 포맷 중단

**If** Format NVM 명령이 영향을 주는 네임스페이스에 처리 중인 I/O 명령이 있으면, 컨트롤러는 그 Format NVM 명령을 중단할 수 있다

- **분류:** 기능 · 허용 · EARS 이상 상황
- **근거:** 처리 중인 I/O를 기다리지 않는 구현도 규격에 맞게 한다
- **검증:** 시험: 대상 네임스페이스에 쓰기를 계속 보내면서 Format NVM을 보내면 성공하거나 0h/0Ch로 끝난다
- **출처:** S5.23-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'FormatNVM' and Fmt.IoBusy` | `Fmt.AbortsForIo` 허용 | 증명됨 |

### NVME-FMT-004 처리 중인 I/O 때문에 중단한 포맷의 상태

**When** 영향받는 네임스페이스에서 처리 중인 I/O 명령 때문에 Format NVM 명령을 중단하면, 컨트롤러는 상태로 `SequenceError`를 돌려주는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 이벤트
- **근거:** 호스트가 I/O를 멈춘 뒤 다시 시도하면 된다는 것을 알 수 있다
- **검증:** 시험: 대상 네임스페이스에 I/O를 처리하는 중에 보낸 Format NVM이 중단되면 상태가 0h/0Ch이다
- **출처:** S5.23-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'FormatNVM' and Fmt.IoBusy and Fmt.AbortsForIo` | `cqe.status == 'SequenceError'` | 증명됨 |

### NVME-FMT-005 포맷 중에 제출된 I/O의 중단

**If** 진행 중인 포맷이 영향을 주는 네임스페이스로 I/O 명령이 제출되면, 컨트롤러는 그 I/O 명령을 중단할 수 있다

- **분류:** 기능 · 허용 · EARS 이상 상황
- **근거:** 형식이 바뀌는 중인 네임스페이스에서는 블록을 해석할 수 없다
- **검증:** 시험: 포맷이 진행되는 동안 대상 네임스페이스에 보낸 읽기가 포맷 뒤에 처리되거나 0h/84h로 끝난다
- **출처:** S5.23-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IsIO and Fmt.InProgress` | `Fmt.RejectsIo` 허용 | 증명됨 |

### NVME-FMT-006 포맷 때문에 중단한 I/O의 상태

**When** 대상 네임스페이스에 진행 중인 포맷 때문에 I/O 명령을 중단하면, 컨트롤러는 상태로 `FormatInProgress`를 돌려주는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 이벤트
- **근거:** 호스트가 포맷이 끝난 뒤 다시 보내면 된다는 것을 알 수 있다
- **검증:** 시험: 포맷 중에 보낸 읽기와 쓰기가 중단되면 상태가 0h/84h이다
- **출처:** S5.23-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IsIO and Fmt.InProgress and Fmt.RejectsIo` | `cqe.status == 'FormatInProgress'` | 증명됨 |

### NVME-FMT-007 네임스페이스가 없는 서브시스템 전체의 포맷

**If** 모든 네임스페이스에 적용되는 포맷을 NSID가 FFFFFFFFh인 명령으로 요청받았으나 NVM 서브시스템에 네임스페이스가 하나도 없으면, 컨트롤러는 명령을 `Success` 상태로 완료해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 지울 대상이 없는 것은 오류가 아니므로 호스트 초기화 절차가 멈추지 않아야 한다
- **검증:** 시험: 모든 네임스페이스를 삭제하고 NSID가 FFFFFFFFh인 Format NVM을 보낸다. SES가 001b나 010b이고 FNA 비트 1이 1이면 0h/00h로 끝나고 SES가 000b이고 FNA 비트 0이 1이어도 0h/00h로 끝난다
- **출처:** S5.23-04, S5.23-06

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'FormatNVM' and cmd.NsidKind == 'Broadcast' and Erases and IDC.FNA_EraseAll and Subsys.NsCount == 0` | `cqe.status`로 `Success` 보고 | 조건부 증명 |
| C2 | `cmd.op == 'FormatNVM' and cmd.NsidKind == 'Broadcast' and cmd.SES == 'None' and IDC.FNA_FormatAll and Subsys.NsCount == 0` | `cqe.status`로 `Success` 보고 | 조건부 증명 |

### NVME-FMT-008 연결된 네임스페이스가 없는 컨트롤러의 포맷

**If** 네임스페이스별로 적용되는 포맷을 NSID가 FFFFFFFFh인 명령으로 요청받았으나 컨트롤러에 연결된 네임스페이스가 하나도 없으면, 컨트롤러는 명령을 `Success` 상태로 완료해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 지울 대상이 없는 것은 오류가 아니므로 호스트 초기화 절차가 멈추지 않아야 한다
- **검증:** 시험: 모든 네임스페이스를 분리하고 NSID가 FFFFFFFFh인 Format NVM을 보낸다. SES가 001b나 010b이고 FNA 비트 1이 0이면 0h/00h로 끝나고 SES가 000b이고 FNA 비트 0이 0이어도 0h/00h로 끝난다
- **출처:** S5.23-05, S5.23-07

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'FormatNVM' and cmd.NsidKind == 'Broadcast' and Erases and not IDC.FNA_EraseAll and Ctrl.AttachedNs == 0` | `cqe.status`로 `Success` 보고 | 조건부 증명 |
| C2 | `cmd.op == 'FormatNVM' and cmd.NsidKind == 'Broadcast' and cmd.SES == 'None' and not IDC.FNA_FormatAll and Ctrl.AttachedNs == 0` | `cqe.status`로 `Success` 보고 | 조건부 증명 |

### NVME-FMT-009 User Data Erase의 결과

**When** User Data Erase를 요청한 Format NVM 명령이 성공하면, 컨트롤러는 포맷 범위의 이전 사용자 데이터를 실제로 지워 읽어 낼 수 있는 것이 0바이트가 되게 해야 한다

- **분류:** 보안 · 필수 · EARS 이벤트
- **근거:** 캐시나 할당 해제된 블록에 남은 데이터도 유출될 수 있다
- **검증:** 시험: 표식을 쓴 블록과 할당 해제한 블록을 두고 SES가 001b인 포맷을 한 뒤 매체와 캐시를 덤프해도 표식이 0개이다
- **출처:** S5.23-09

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'FormatNVM' and cmd.SES == 'UserData' and Done` | `Fmt.ReadableOld == 0 and Fmt.EraseHow != 'None'` | 증명됨 |

### NVME-FMT-010 Cryptographic Erase의 방법과 결과

**When** Cryptographic Erase를 요청한 Format NVM 명령이 성공하면, 컨트롤러는 암호화 키를 지워 포맷 범위의 이전 사용자 데이터를 읽어 낼 수 있는 것이 0바이트가 되게 해야 한다

- **분류:** 보안 · 필수 · EARS 이벤트
- **근거:** 키를 지우면 매체 전체를 지우지 않고도 모든 데이터를 복호화할 수 없게 된다
- **검증:** 시험: SES가 010b인 포맷 전후로 매체 암호화 키가 바뀌고 이전에 쓴 표식을 읽을 수 없다
- **출처:** S5.23-10

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'FormatNVM' and cmd.SES == 'Crypto' and Done` | `Fmt.ReadableOld == 0 and Fmt.EraseHow == 'KeyDelete'` | 증명됨 |

### NVME-FMT-011 유형 1의 첫 블록 참조 태그

**Where** 네임스페이스를 유형 1 보호 정보로 포맷한 구성이면, **When** 참조 태그 검사를 요청하는 Read나 Verify나 Write나 Compare 명령이나 PRACT가 1인 Write 명령을 보내면, 호스트는 첫 블록의 참조 태그인 `cmd.InitRefTag`로 `cmd.SLBA`의 하위 32비트를 지정해야 한다

- **분류:** 데이터 · 필수 · EARS 복합
- **근거:** 컨트롤러는 태그가 포맷한 유형의 규칙과 맞는지 검사한다
- **검증:** 시험: 유형 1로 포맷한 네임스페이스에서 SLBA가 1_0000_0005h인 네 명령의 참조 태그가 5h이다
- **출처:** S5.23-11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op in {'Read','Verify','Write','Compare'} and IDNS.PI == 'Type1' and (cmd.PRCHK_Ref or cmd.op == 'Write' and cmd.PRACT)` | `cmd.InitRefTag == cmd.SLBA % 0x100000000` | 조건부 증명 |

### NVME-FMT-012 호스트가 만든 보호 정보의 Guard

**Where** 네임스페이스를 보호 정보를 쓰도록 포맷한 구성이면, **When** 보호 정보를 직접 전송하는 Write 명령이나 Guard 검사를 요청하는 Compare 명령을 보내면, 호스트는 태그 값으로 검사를 끄지 않은 모든 블록에서 보호 정보의 Guard에 그 블록의 데이터와 보호 정보 앞에 놓인 메타데이터의 CRC 값을 넣어야 한다

- **분류:** 데이터 · 필수 · EARS 복합
- **근거:** Guard가 데이터와 맞지 않으면 명령이 실패하거나 나중에 읽기가 실패한다
- **검증:** 시험: PRACT가 0이고 PRCHK 비트 2가 1인 Write와 Compare의 첫 블록부터 마지막 블록까지 Guard가 데이터로 다시 계산한 CRC-16과 같다
- **출처:** S5.23-11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SendsPi and (cmd.PRCHK_Guard or cmd.op == 'Write') and cmd.ObsIndex <= cmd.NLB and not SentEscapes` | `cmd.ObsGuard == cmd.ObsCrc` | 조건부 증명 |

### NVME-FMT-013 지원하는 LBA 형식의 선택

**When** Format NVM 명령을 보내면, 호스트는 `IDNS.NLBAF` 이하이고 LBADS가 0h가 아닌 LBA 형식의 번호만 골라야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** 표에 없거나 현재 쓸 수 없는 형식으로는 매체를 포맷할 수 없다
- **검증:** 시험: NLBAF가 2이고 형식 1의 LBADS가 0h인 장치에 보낸 Format NVM의 LBAF가 0이나 2이다
- **출처:** S5.23-12

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'FormatNVM'` | `cmd.LBAF <= IDNS.NLBAF and cmd.SelLBADS != 0` | 증명됨 |

### NVME-FMT-014 사용할 수 없는 형식의 거부

**If** 고른 LBA 형식 번호가 `IDNS.NLBAF`보다 크거나 그 형식을 현재 구성에서 쓸 수 없거나 메타데이터가 8바이트보다 작은 형식에 보호 정보를 켜도록 요청받으면, 컨트롤러는 명령을 `InvalidFormat` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 받아들이면 데이터를 잃은 채 쓸 수 없는 네임스페이스가 된다
- **검증:** 시험: NLBAF가 2일 때 LBAF가 3인 명령과 LBADS가 0h로 보고된 형식을 고른 명령이 1h/0Ah로 끝난다. 메타데이터가 0바이트인 형식에 PI를 001b로 한 명령도 1h/0Ah로 끝나고 8바이트인 형식이면 이 이유로 끝나지 않는다
- **출처:** X5.23.1-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'FormatNVM' and cmd.LBAF > IDNS.NLBAF` | `cqe.status`로 `InvalidFormat` 보고 | 조건부 증명 |
| C2 | `cmd.op == 'FormatNVM' and cmd.LBAF <= IDNS.NLBAF and cmd.SelLBADS == 0` | `cqe.status`로 `InvalidFormat` 보고 | 조건부 증명 |
| C3 | `cmd.op == 'FormatNVM' and cmd.FmtPI in {'Type1','Type2','Type3'} and Fmt.SelMS < 8` | `cqe.status`로 `InvalidFormat` 보고 | 조건부 증명 |

### NVME-FMT-015 쓰기 보호된 네임스페이스의 포맷 거부

**If** Format NVM이 가리키는 네임스페이스나 포맷 범위에 드는 다른 네임스페이스가 쓰기 보호되어 있으면, 컨트롤러는 명령을 `NsWriteProtected` 상태로 중단해야 한다

- **분류:** 안전 · 필수 · EARS 이상 상황
- **근거:** 포맷은 쓰기 보호로 지키려는 데이터를 모두 없앤다
- **검증:** 시험: 쓰기 보호된 네임스페이스를 가리키는 Format NVM이 0h/20h로 끝나고 데이터가 그대로이다. 보호되지 않은 네임스페이스를 가리켜도 FNA 비트에 따라 보호된 네임스페이스까지 포맷하게 되면 0h/20h로 끝난다
- **출처:** S5.23.1-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'FormatNVM' and cmd.NsidKind in {'Active','Inactive'} and pre(NS.WPS) != 'None'` | `cqe.status`로 `NsWriteProtected` 보고 | 조건부 증명 |
| C2 | `cmd.op == 'FormatNVM' and cmd.HitsOtherWp` | `cqe.status`로 `NsWriteProtected` 보고 | 조건부 증명 |

### NVME-FMT-016 암호화되지 않은 데이터의 User Data Erase

**If** 포맷 범위의 사용자 데이터 가운데 암호화되지 않은 것이 있는데 User Data Erase를 요청한 Format NVM 명령이 성공하면, 컨트롤러는 암호화 키만 지우는 방법으로 그 요청을 대신하지 않아야 한다

- **분류:** 보안 · 필수 · EARS 이상 상황
- **근거:** 암호화하지 않고 기록한 데이터는 키를 지워도 매체에서 그대로 읽을 수 있다
- **검증:** 시험: 암호화하지 않는 네임스페이스와 암호화하는 네임스페이스를 함께 포맷 범위에 넣고 SES가 001b인 포맷을 한 뒤 매체를 덤프해도 두 네임스페이스의 표식이 모두 0개이다
- **출처:** X5.23-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'FormatNVM' and cmd.SES == 'UserData' and Done and not Fmt.AllEncrypted` | `Fmt.EraseHow != 'KeyDelete'` | 증명됨 |

### NVME-FMT-017 모두 암호화된 데이터의 User Data Erase

**If** 포맷 범위의 사용자 데이터가 모두 암호화되어 있고 User Data Erase를 요청한 Format NVM 명령을 받으면, 컨트롤러는 암호화 키를 지우는 방법으로 요청한 지우기를 대신할 수 있다

- **분류:** 성능 · 허용 · EARS 이상 상황
- **근거:** 매체 전체를 지우지 않고도 같은 결과를 짧은 시간에 얻는다
- **검증:** 검사: 모든 데이터를 암호화하는 장치가 SES 001b인 포맷을 키 교체로 끝내도 규격 위반으로 판정하지 않는다
- **출처:** X5.23-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'FormatNVM' and cmd.SES == 'UserData' and Done and Fmt.AllEncrypted` | `Fmt.EraseHow == 'KeyDelete'` 허용 | 증명됨 |

### NVME-FMT-018 포맷 뒤에 보고하는 설정

**When** Format NVM 명령이 성공하면, 컨트롤러는 포맷 범위에 든 네임스페이스의 Identify Namespace 자료 구조에 명령이 지정한 LBAF와 PI를 보고하고 메타데이터가 있으면 MSET을 보호 정보를 켰으면 PIL을 그대로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 호스트는 다시 읽은 자료 구조만 보고 블록 크기와 버퍼 배치를 정한다
- **검증:** 시험: 지원하는 LBAF와 PI와 MSET과 PIL의 조합마다 포맷한 뒤 읽은 FLBAS 비트 3:0과 비트 4, DPS 비트 2:0과 비트 3이 명령의 값과 같다. 포맷 범위에 들지 않은 네임스페이스의 값은 그대로이다
- **출처:** X5.23-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'FormatNVM' and Done and FmtScope` | `Fmt.RptLBAF == cmd.LBAF and Fmt.RptPI == cmd.FmtPI` | 증명됨 |
| C2 | `cmd.op == 'FormatNVM' and Done and FmtScope and Fmt.SelMS > 0` | `Fmt.RptMSET == cmd.MSET` | 증명됨 |
| C3 | `cmd.op == 'FormatNVM' and Done and FmtScope and cmd.FmtPI in {'Type1','Type2','Type3'}` | `Fmt.RptPIL == cmd.PIL` | 증명됨 |

### NVME-FMT-019 매체 포맷이 끝난 뒤의 완료

**When** Format NVM 명령을 성공으로 완료하면, 컨트롤러는 포맷 범위의 매체를 모두 포맷하여 남은 블록이 없는 때에 완료 큐 항목을 Admin 완료 큐에 게시해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 완료를 받은 호스트는 새 형식으로 곧바로 쓰기를 시작한다
- **검증:** 시험: 완료를 받은 직후 새 형식의 크기로 보낸 첫 블록과 마지막 블록의 쓰기와 읽기가 0h/84h 없이 성공한다
- **출처:** X5.23.1-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'FormatNVM' and Done` | `Fmt.BlocksLeftAtCqe == 0` | 증명됨 |

### NVME-FMT-020 지원하는 보호 정보 유형과 위치의 선택

**When** 보호 정보를 켜는 Format NVM 명령을 보내면, 호스트는 DPC가 지원한다고 알린 보호 정보 유형과 위치만 지정해야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** 컨트롤러가 다루지 못하는 배치로는 보호 정보를 검사할 수 없다
- **검증:** 시험: DPC가 11h인 네임스페이스에 보낸 Format NVM의 PI가 000b나 001b이고 PI가 001b이면 PIL이 0이다
- **출처:** X5.23-C

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'FormatNVM' and not IDNS.DPC_Type1` | `cmd.FmtPI != 'Type1'` | 증명됨 |
| C2 | `cmd.op == 'FormatNVM' and not IDNS.DPC_Type2` | `cmd.FmtPI != 'Type2'` | 증명됨 |
| C3 | `cmd.op == 'FormatNVM' and not IDNS.DPC_Type3` | `cmd.FmtPI != 'Type3'` | 증명됨 |
| C4 | `cmd.op == 'FormatNVM' and cmd.FmtPI in {'Type1','Type2','Type3'} and not IDNS.DPC_First8` | `not cmd.PIL` | 증명됨 |
| C5 | `cmd.op == 'FormatNVM' and cmd.FmtPI in {'Type1','Type2','Type3'} and not IDNS.DPC_Last8` | `cmd.PIL` | 증명됨 |

### NVME-FMT-021 보안 상태에 따른 포맷 거부

**If** 보안 규격이 정한 상황 때문에 Format NVM 명령을 실행할 수 없는 상태이면, 컨트롤러는 명령을 `InvalidFormat` 상태로 중단할 수 있다

- **분류:** 보안 · 허용 · EARS 이상 상황
- **근거:** 잠긴 범위의 데이터를 포맷으로 지우는 우회를 막는다
- **검증:** 시험: TCG 규격에 따라 잠근 네임스페이스에 보낸 Format NVM이 1h/0Ah로 끝나는 것을 규격 위반으로 판정하지 않고 중단된 경우 데이터가 그대로이다
- **출처:** X5.23.1-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'FormatNVM' and Fmt.SecBlocked` | `cqe.status == 'InvalidFormat'` 허용 | 증명됨 |

### NVME-FMT-022 저장된 Application Tag의 기대 값

**Where** 네임스페이스를 보호 정보를 쓰도록 포맷한 구성이면, **When** Application Tag 검사를 요청하는 Read나 Verify나 Compare 명령을 보내면, 호스트는 범위의 모든 블록에서 저장된 Application Tag와 마스크의 비트가 1인 자리가 모두 같은 기대 값을 지정해야 한다

- **분류:** 데이터 · 필수 · EARS 복합
- **근거:** 기대 값이나 마스크가 틀리면 손상되지 않은 블록의 읽기가 검사 오류로 끝난다
- **검증:** 시험: Application Tag를 1234h로 쓴 블록을 읽는 명령에서 ELBATM이 FF00h이면 ELBAT의 상위 바이트가 12h이다
- **출처:** S5.23-11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op in {'Read','Verify','Compare'} and IDNS.PI != 'None' and cmd.PRCHK_App and cmd.ObsIndex <= cmd.NLB and not StoredEscapes` | `cmd.ObsStoredAppDiff == 0` | 조건부 증명 |

### NVME-FMT-023 호스트가 만든 보호 정보의 Reference Tag

**Where** 네임스페이스를 유형 1이나 유형 2 보호 정보로 포맷한 구성이면, **When** 보호 정보를 직접 전송하면서 참조 태그 검사를 요청하는 Write나 Compare 명령을 보내면, 호스트는 태그 값으로 검사를 끄지 않은 모든 블록에서 보호 정보의 Reference Tag에 `cmd.InitRefTag`와 블록 순번의 합을 2^32로 나눈 나머지를 넣어야 한다

- **분류:** 데이터 · 필수 · EARS 복합
- **근거:** 순번과 다른 태그가 든 블록은 컨트롤러가 잘못 배치된 데이터로 보고 거부한다
- **검증:** 시험: ILBRT가 FFFFFFFEh인 4블록 Write에서 보호 정보의 Reference Tag가 차례로 FFFFFFFEh와 FFFFFFFFh와 0h와 1h이다
- **출처:** S5.23-11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SendsPi and IDNS.PI in {'Type1','Type2'} and cmd.PRCHK_Ref and cmd.ObsIndex <= cmd.NLB and not SentEscapes` | `cmd.ObsSentRef == (cmd.InitRefTag + cmd.ObsIndex) % 0x100000000` | 조건부 증명 |

### NVME-FMT-024 호스트가 만든 보호 정보의 Application Tag

**Where** 네임스페이스를 보호 정보를 쓰도록 포맷한 구성이면, **When** 보호 정보를 직접 전송하면서 Application Tag 검사를 요청하는 Write나 Compare 명령을 보내면, 호스트는 태그 값으로 검사를 끄지 않은 모든 블록에서 보호 정보의 Application Tag를 마스크의 비트가 1인 자리마다 명령의 태그와 같게 넣어야 한다

- **분류:** 데이터 · 필수 · EARS 복합
- **근거:** 전송한 태그와 명령의 태그가 다르면 쓰기가 검사 오류로 끝난다
- **검증:** 시험: LBAT가 1234h이고 LBATM이 FF00h인 Write의 모든 블록에서 보호 정보의 Application Tag 상위 바이트가 12h이다
- **출처:** S5.23-11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SendsPi and cmd.PRCHK_App and cmd.ObsIndex <= cmd.NLB and not SentEscapes` | `cmd.ObsSentAppDiff == 0` | 조건부 증명 |

### NVME-FMT-025 유형 2의 기대 참조 태그

**Where** 네임스페이스를 유형 2 보호 정보로 포맷한 구성이면, **When** 참조 태그 검사를 요청하는 Read나 Verify나 Compare 명령을 보내면, 호스트는 `cmd.InitRefTag`와 블록 순번의 합을 2^32로 나눈 나머지가 범위의 모든 블록에서 저장된 참조 태그가 되도록 값을 지정해야 한다

- **분류:** 데이터 · 필수 · EARS 복합
- **근거:** 다른 값으로 시작하면 손상되지 않은 블록의 읽기가 검사 오류로 끝난다
- **검증:** 시험: ILBRT 100h로 쓴 8블록 가운데 세 번째 블록부터 읽는 명령의 EILBRT가 102h이다
- **출처:** S5.23-11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op in {'Read','Verify','Compare'} and IDNS.PI == 'Type2' and cmd.PRCHK_Ref and cmd.ObsIndex <= cmd.NLB and not StoredEscapes` | `(cmd.InitRefTag + cmd.ObsIndex) % 0x100000000 == Pi.StoredRef` | 조건부 증명 |

<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# NVME-CMD 명령과 완료 항목의 공통 형식

모든 명령에 공통인 필드(CID, PSDT, NSID, MPTR), 데이터 위치를 나타내는 PRP와 SGL, 메타데이터, 완료 큐 항목의 Phase Tag와 상태 필드를 정합니다 (4.2~4.6).

상태: active · 요구사항 62개 · 계약이 있는 요구사항 62개

## 요구사항

### NVME-CMD-001 명령 식별자 FFFFh 회피

**When** 명령을 제출하면, 호스트는 `cmd.CID`를 FFFFh가 아닌 값으로 두는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 이벤트
- **근거:** Error Information 로그가 FFFFh를 특정 명령과 관계없는 오류라는 표시로 쓴다
- **검증:** 시험: 명령을 70000개 연속으로 제출하는 동안 CID가 FFFFh인 명령이 없다
- **출처:** S4.2-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op != 'None'` | `cmd.CID != 0xFFFF` | 증명됨 |

### NVME-CMD-002 PCIe Admin 명령의 PRP 사용

**Where** NVMe over PCIe 구현인 경우, **When** Admin 명령을 제출하면, 호스트는 `cmd.PSDT`를 `PRP`로 두어 SGL이 아닌 PRP를 사용해야 한다

- **분류:** 인터페이스 · 필수 · EARS 복합
- **근거:** SGL을 지원하지 않는 컨트롤러도 초기화 단계의 Admin 명령을 처리할 수 있어야 한다
- **검증:** 시험: PCIe에서 수집한 모든 Admin 명령의 CDW0 비트 15~14가 00b이다
- **출처:** S4.2-02, S4.2-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.Transport == 'PCIe' and IsAdmin` | `cmd.PSDT == 'PRP'` | 조건부 증명 |

### NVME-CMD-003 Fabrics 명령의 SGL 사용

**Where** NVMe over Fabrics 구현인 경우, **When** Admin 명령이나 I/O 명령을 제출하면, 호스트는 `cmd.PSDT`를 01b인 `SGL`로 두어야 한다

- **분류:** 인터페이스 · 필수 · EARS 복합
- **근거:** Fabrics에서는 컨트롤러가 호스트의 물리 페이지를 직접 읽을 수 없어 PRP를 쓰지 못한다
- **검증:** 시험: Fabrics에서 수집한 모든 명령 캡슐의 CDW0 비트 15~14가 01b이다
- **출처:** S4.2-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.Transport == 'Fabrics' and cmd.op != 'None'` | `cmd.PSDT == 'SGL'` | 조건부 증명 |

### NVME-CMD-004 NSID를 쓰지 않는 명령의 NSID 값

**When** NSID를 사용하지 않는 명령을 제출하면, 호스트는 `cmd.NSID`를 0h로 지워야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** 컨트롤러가 네임스페이스를 가리키려는 명령으로 오해하지 않는다
- **검증:** 시험: 큐 생성과 삭제 및 Abort와 Firmware Commit 명령의 NSID가 모두 0h이다
- **출처:** S4.2-05, S4.2-18

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `NsidUnused` | `cmd.NSID == 0` | 조건부 증명 |
| C2 | `IsVendorCmd and not cmd.VsUsesNsid` | `cmd.NSID == 0` | 조건부 증명 |

### NVME-CMD-006 유효하지 않은 NSID를 지정한 명령의 거부

**If** NSID로 네임스페이스를 가리키는 명령이나 모든 Set Features와 Get Features나 NSID를 사용하는 공급사 고유 명령에서, `cmd.NSID`가 `IDC.NN`보다 크고 FFFFFFFFh가 아니거나 0h의 뜻이 따로 정해지지 않았는데 `cmd.NSID`가 0h이면, 컨트롤러는 명령을 `InvalidNsOrFormat` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 존재할 수 없는 번호라는 사실을 연결되지 않은 네임스페이스와 구분해 알린다
- **검증:** 시험: NN이 16인 장치에서 NSID 0h와 17로 보낸 Read가 0h/0Bh로 끝난다
- **출처:** S4.2-07, S4.2-19, S6.1.5-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `NsidPicksAny and cmd.NSID > IDC.NN and cmd.NSID != 0xFFFFFFFF` | `cqe.status`로 `InvalidNsOrFormat` 보고 | 조건부 증명 |
| C2 | `NsidPicksAny and not ZeroNsidOk and cmd.NSID == 0` | `cqe.status`로 `InvalidNsOrFormat` 보고 | 조건부 증명 |
| C3 | `IsVendorCmd and cmd.VsUsesNsid and (cmd.NSID == 0 and not cmd.VsZeroNsid or (cmd.NSID > IDC.NN and cmd.NSID != 0xFFFFFFFF))` | `cqe.status`로 `InvalidNsOrFormat` 보고 | 조건부 증명 |

### NVME-CMD-007 지원하지 않는 브로드캐스트 NSID의 거부

**If** NSID FFFFFFFFh를 지원하지 않는 명령의 `cmd.NsidKind`가 `Broadcast`이면, 컨트롤러는 명령을 `InvalidField` 상태로 중단하는 것이 권고된다

- **분류:** 기능 · 권고 · EARS 이상 상황
- **근거:** 호스트가 한 네임스페이스에만 의도한 동작이 여러 네임스페이스에 적용되지 않는다
- **검증:** 시험: NSID가 FFFFFFFFh인 Read와 Namespace Attachment가 0h/02h로 끝난다
- **출처:** S4.2-08

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `BroadcastUnsupported and cmd.NsidKind == 'Broadcast'` | `cqe.status`로 `InvalidField` 보고 | 조건부 증명 |

### NVME-CMD-008 NSID를 쓰지 않는 명령에 온 NSID의 거부

**If** 규격이 정의한 명령 가운데 NSID를 사용하지 않는 명령의 `cmd.NSID`가 1h 이상이면, 컨트롤러는 명령을 `InvalidField` 상태로 중단하는 것이 권고된다

- **분류:** 기능 · 권고 · EARS 이상 상황
- **근거:** 호스트가 한 네임스페이스에만 적용된다고 잘못 알고 전체에 영향을 주는 명령을 보냈을 수 있다
- **검증:** 시험: NSID가 1h인 Sanitize와 Firmware Commit이 0h/02h로 끝난다
- **출처:** S4.2-09

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `NsidUnused and cmd.NSID != 0` | `cqe.status`로 `InvalidField` 보고 | 조건부 증명 |

### NVME-CMD-009 별도 메타데이터 버퍼의 연속성

**When** 메타데이터를 별도 버퍼로 전송하는 명령의 `cmd.PSDT`를 `PRP`나 `SGL`로 두면, 호스트는 `cmd.MPTR`이 물리적으로 연속인 메타데이터 버퍼 하나를 가리키게 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** 이 두 방식의 MPTR은 시작 주소 하나만 나타내므로 떨어진 구간을 표현할 수 없다
- **검증:** 시험: 블록 256개의 메타데이터가 있는 명령에서 MPTR부터 전체 길이가 한 연속 물리 구간이다
- **출처:** S4.2-10, S4.2-13

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `HasSepMeta and cmd.PSDT in {'PRP','SGL'}` | `cmd.MetaExtents == 1` | 조건부 증명 |

### NVME-CMD-010 PRP 명령의 메타데이터 주소 정렬

**When** 메타데이터를 별도 버퍼로 전송하는 명령의 `cmd.PSDT`를 `PRP`로 두면, 호스트는 `cmd.MPTR`을 4바이트의 배수로 두어야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** 컨트롤러가 하위 두 비트를 무시할 수 있어 정렬되지 않은 주소는 다른 위치로 해석된다
- **검증:** 시험: 별도 메타데이터를 쓰는 모든 PRP 명령의 MPTR 비트 1~0이 00b이다
- **출처:** S4.2-10

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `HasSepMeta and cmd.PSDT == 'PRP'` | `cmd.MPTR % 4 == 0` | 조건부 증명 |

### NVME-CMD-011 메타데이터 SGL 세그먼트의 형식

**When** 메타데이터를 별도 버퍼로 전송하는 명령의 `cmd.PSDT`를 `SGLMeta`로 두면, 호스트는 `cmd.MPTR`이 서술자가 정확히 하나 들어 있고 8바이트 경계에 정렬된 SGL 세그먼트를 가리키게 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** 컨트롤러가 이 서술자 하나만 읽고 나머지 메타데이터 SGL의 위치를 알아낸다
- **검증:** 시험: PSDT가 10b인 모든 명령에서 MPTR 비트 2~0이 000b이고 그 주소의 서술자가 전체 메타데이터를 나타내거나 다음 세그먼트를 가리킨다
- **출처:** S4.2-14, S4.2-15

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `HasSepMeta and cmd.PSDT == 'SGLMeta'` | `cmd.MetaSegDescs == 1 and cmd.MPTR % 8 == 0` | 조건부 증명 |

### NVME-CMD-012 메타데이터 포인터 정렬의 검사 생략

**If** PRP 명령의 MPTR 비트 1~0이나 `SGLMeta` 명령의 MPTR 비트 2~0이 0이 아니면, 컨트롤러는 검사하지 않고 명령을 처리하거나 `InvalidField` 상태로 중단할 수 있다

- **분류:** 인터페이스 · 허용 · EARS 이상 상황
- **근거:** 정렬을 지킬 책임이 호스트에 있어 컨트롤러의 검사는 선택 사항이다
- **검증:** 시험: MPTR이 1002h인 PRP 명령이 성공이나 0h/02h 가운데 하나로 끝나면 적합으로 판정한다
- **출처:** S4.2-11, S4.2-16

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `MptrMisaligned` | `Done` 허용 | 증명됨 |
| C2 | `MptrMisaligned` | `cqe.status == 'InvalidField'` 허용 | 증명됨 |

### NVME-CMD-013 정렬되지 않은 메타데이터 포인터의 해석

**If** 메타데이터를 별도 버퍼로 전송하는 명령을 `InvalidField` 상태로 중단하지 않으면, 컨트롤러는 `PRP` 명령은 MPTR의 비트 1~0을, `SGLMeta` 명령은 MPTR의 비트 2~0을 0으로 본 주소를 사용해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 검사를 생략한 컨트롤러들도 같은 주소에 접근하여 결과가 같아진다
- **검증:** 시험: MPTR이 1003h인 PRP 읽기가 성공하면 메타데이터가 1000h부터 기록된다
- **출처:** S4.2-12, S4.2-17

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `HasSepMeta and cmd.PSDT == 'PRP' and cqe.status != 'InvalidField'` | `Ctrl.MetaAt == cmd.MPTR - cmd.MPTR % 4` | 증명됨 |
| C2 | `HasSepMeta and cmd.PSDT == 'SGLMeta' and cqe.status != 'InvalidField'` | `Ctrl.MetaAt == cmd.MPTR - cmd.MPTR % 8` | 증명됨 |

### NVME-CMD-014 첫 PRP 항목의 정렬

**When** PRP로 데이터를 전송하는 명령을 제출하면, 호스트는 `cmd.PRP1`을 4바이트의 배수로 두어야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** 첫 항목만 페이지 중간에서 시작할 수 있으며 그 단위가 dword이다
- **검증:** 시험: 페이지 중간에서 시작하는 버퍼로 만든 모든 명령에서 PRP1의 비트 1~0이 00b이다
- **출처:** S4.3-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `UsesPrp` | `cmd.PRP1 % 4 == 0` | 조건부 증명 |

### NVME-CMD-015 둘째 PRP 항목의 오프셋

**When** 데이터가 메모리 페이지 경계를 정확히 한 번 넘는 PRP 명령을 제출하면, 호스트는 `cmd.PRP2`에 메모리 페이지 크기의 배수인 둘째 데이터 페이지 주소를 넣어야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** 데이터의 중간 페이지는 항상 처음부터 이어지므로 오프셋이 있으면 전송 위치가 어긋난다
- **검증:** 시험: 페이지 크기가 4KiB일 때 오프셋 200h에서 시작하는 4KiB 전송의 PRP2 비트 11~0이 0이다
- **출처:** S4.3-01, S4.3-08

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Prp2IsData` | `cmd.PRP2 % pow2(12 + CC.MPS) == 0` | 조건부 증명 |

### NVME-CMD-016 PRP List 포인터의 정렬

**When** 데이터가 메모리 페이지 경계를 두 번 이상 넘는 PRP 명령을 제출하면, 호스트는 `cmd.PRP2`에 8바이트의 배수인 PRP List 주소를 넣어야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** PRP List의 항목은 8바이트이므로 항목이 두 페이지에 걸치지 않게 한다
- **검증:** 시험: 1MiB 전송 명령의 PRP2 비트 2~0이 000b이다
- **출처:** S4.3-06

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Prp2IsList` | `cmd.PRP2 % 8 == 0` | 조건부 증명 |

### NVME-CMD-017 페이지 중간에서 시작하는 PRP List

**When** 데이터가 메모리 페이지 경계를 두 번 이상 넘는 PRP 명령을 제출하면, 호스트는 첫 PRP List를 메모리 페이지의 중간에서 시작할 수 있다

- **분류:** 인터페이스 · 허용 · EARS 이벤트
- **근거:** 작은 목록 여러 개를 한 페이지에 모아 메모리를 아낄 수 있다
- **검증:** 시험: PRP2의 페이지 내 오프셋이 F00h인 명령이 데이터 오류 없이 완료된다
- **출처:** S4.3-06

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Prp2IsList` | `cmd.PRP2 % pow2(12 + CC.MPS) != 0` 허용 | 증명됨 |

### NVME-CMD-018 PRP List 안 항목의 오프셋

**When** PRP List에 데이터 페이지나 다음 PRP List 페이지를 가리키는 항목을 넣으면, 호스트는 그 항목의 `Prp.PBAO`를 메모리 페이지 크기의 배수로 두어야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** 목록의 항목은 페이지 전체를 뜻하며 다음 목록도 페이지의 첫 항목부터 읽힌다
- **검증:** 시험: 페이지 크기가 8KiB일 때 PRP List의 모든 유효 항목에서 비트 12~0이 0이다
- **출처:** S4.3-01, S4.3-07, S4.3-12

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Prp.Kind != 'None'` | `Prp.PBAO % pow2(12 + CC.MPS) == 0` | 조건부 증명 |

### NVME-CMD-019 여러 페이지에 걸친 PRP List의 연결

**If** PRP List 항목이 메모리 페이지의 마지막 8바이트에 있고 남은 데이터 페이지가 둘 이상이면, 호스트는 그 항목에 다음 PRP List 페이지의 주소를 넣어야 한다

- **분류:** 인터페이스 · 필수 · EARS 이상 상황
- **근거:** 목록 페이지들이 떨어져 있어도 컨트롤러가 다음 항목을 찾을 수 있다
- **검증:** 시험: 4KiB 페이지에서 처음부터 시작한 목록으로 페이지 513개를 가리키면 512번째 항목이 다음 목록 페이지의 주소이다
- **출처:** S4.3-05, S4.3-11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `PrpLastSlot and Prp.Left > 1` | `Prp.Kind == 'NextList'` | 조건부 증명 |

### NVME-CMD-020 PRP List의 최소 크기

**If** PRP List 항목이 다음 목록을 가리킬 자리가 아니면, 호스트는 남은 데이터 페이지가 있는 동안 항목마다 데이터 페이지를 하나씩 넣고 남은 페이지가 없으면 항목을 더 넣지 않아야 한다

- **분류:** 인터페이스 · 필수 · EARS 이상 상황
- **근거:** 컨트롤러는 전송 길이로 항목 수를 계산하므로 빈 항목이 중간에 있으면 잘못된 주소에 접근한다
- **검증:** 시험: PRP List로 페이지 5개를 가리키는 명령의 목록에 항목 0부터 4까지만 연속으로 채워져 있다
- **출처:** S4.3-10

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Prp.Left > 0 and not (PrpLastSlot and Prp.Left > 1)` | `Prp.Kind == 'Data'` | 조건부 증명 |
| C2 | `Prp.Left == 0` | `Prp.Kind == 'None'` | 조건부 증명 |

### NVME-CMD-021 PRP 오프셋 정렬의 검사 생략

**If** PRP 명령의 PRP1 비트 1~0이 00b가 아니면, 컨트롤러는 검사하지 않고 명령을 처리하거나 `PrpOffsetInvalid` 상태로 중단할 수 있다

- **분류:** 인터페이스 · 허용 · EARS 이상 상황
- **근거:** 정렬을 지킬 책임이 호스트에 있어 컨트롤러의 검사는 선택 사항이다
- **검증:** 시험: PRP1이 1002h인 읽기가 성공이나 0h/13h 가운데 하나로 끝나면 적합으로 판정한다
- **출처:** S4.3-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `UsesPrp and cmd.PRP1 % 4 != 0` | `Done` 허용 | 증명됨 |
| C2 | `UsesPrp and cmd.PRP1 % 4 != 0` | `cqe.status == 'PrpOffsetInvalid'` 허용 | 증명됨 |

### NVME-CMD-022 정렬되지 않은 PRP 오프셋의 해석

**If** PRP로 데이터를 전송하는 명령을 `PrpOffsetInvalid` 상태로 중단하지 않으면, 컨트롤러는 PRP1의 비트 1~0을 0으로 본 주소에서 데이터 전송을 시작해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 검사를 생략한 컨트롤러들도 같은 주소에 접근하여 결과가 같아진다
- **검증:** 시험: PRP1이 1003h인 읽기가 성공하면 데이터가 1000h부터 기록된다
- **출처:** S4.3-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `UsesPrp and cqe.status != 'PrpOffsetInvalid'` | `Ctrl.DataAt == cmd.PRP1 - cmd.PRP1 % 4` | 증명됨 |

### NVME-CMD-023 오프셋이 0이 아닌 PRP 항목의 거부

**If** 둘째 데이터 페이지를 가리키는 PRP2나 PRP List에서 데이터 페이지나 다음 PRP List 페이지를 가리키는 항목에 0이 아닌 페이지 내 오프셋이 있으면, 컨트롤러는 명령을 `PrpOffsetInvalid` 상태로 중단하는 것이 권고된다

- **분류:** 기능 · 권고 · EARS 이상 상황
- **근거:** 오프셋을 무시하면 데이터가 호스트가 의도하지 않은 위치에 기록된다
- **검증:** 시험: PRP2의 비트 11~0이 200h인 8KiB 읽기와 목록의 둘째 항목이 오프셋을 가진 읽기와 다음 목록을 가리키는 항목이 오프셋을 가진 읽기가 0h/13h로 끝난다
- **출처:** S4.3-09

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Prp2IsData and cmd.PRP2 % pow2(12 + CC.MPS) != 0` | `cqe.status`로 `PrpOffsetInvalid` 보고 | 조건부 증명 |
| C2 | `Prp2IsList and Prp.Kind != 'None' and Prp.PBAO % pow2(12 + CC.MPS) != 0` | `cqe.status`로 `PrpOffsetInvalid` 보고 | 조건부 증명 |

### NVME-CMD-024 SGL의 전체 길이

**When** SGL로 데이터를 전송하는 명령을 제출하면, 호스트는 데이터 SGL의 Data Block 길이의 합에 목적지 버퍼의 Bit Bucket 길이를 더한 값을 `cmd.XferLen` 이상으로 두어야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** SGL이 짧으면 컨트롤러가 남은 데이터를 둘 곳을 알 수 없다
- **검증:** 시험: 16KiB 읽기 명령에서 Data Block과 Bit Bucket 길이의 합이 16384바이트 이상이다
- **출처:** S4.4-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `UsesSgl` | `SglCounted >= cmd.XferLen` | 조건부 증명 |

### NVME-CMD-025 전송 길이에 포함되는 Bit Bucket

**Where** 컨트롤러가 Bit Bucket을 지원하고 전송량보다 긴 SGL을 허용하지 않는 경우, **When** SGL로 데이터를 전송하는 명령을 제출하면, 호스트는 `cmd.XferLen`을 Data Block 길이의 합에 목적지 버퍼의 Bit Bucket 길이만 더한 값으로 두어야 한다

- **분류:** 인터페이스 · 필수 · EARS 복합
- **근거:** 컨트롤러가 매체에서 읽는 양에는 버리는 데이터도 들어가지만 쓰기의 Bit Bucket은 아무 데이터도 뜻하지 않는다
- **검증:** 시험: 11KiB를 받고 2KiB를 버리는 읽기의 전송 길이가 13KiB이고 같은 서술자를 쓰는 쓰기의 전송 길이는 11KiB이다
- **출처:** S4.4-17

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `UsesSgl and IDC.SGLS_BitBucket and not IDC.SGLS_LargerLength` | `cmd.XferLen == SglCounted` | 조건부 증명 |

### NVME-CMD-026 Data Block 서술자의 dword 정렬

**Where** `IDC.SGLS_Support`가 `Dword`인 경우, **When** SGL에 `DataBlock`이나 `Keyed` 서술자를 넣으면, 호스트는 데이터용과 메타데이터용을 가리지 않고 주소와 길이를 모두 4바이트의 배수로 두어야 한다

- **분류:** 인터페이스 · 필수 · EARS 복합
- **근거:** 이 컨트롤러는 dword보다 작은 단위로 데이터를 옮기지 못한다
- **검증:** 시험: SGLS 비트 1~0이 10b인 장치로 보낸 모든 Data Block 서술자의 주소와 길이의 비트 1~0이 00b이다
- **출처:** S4.4-02, S4.4-08, S4.4-11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SglDword` | `Sgl.Addr % 4 == 0 and Sgl.Len % 4 == 0` | 조건부 증명 |

### NVME-CMD-027 Transport Data Block 서술자의 길이 단위

**Where** `IDC.SGLS_Support`가 `Dword`인 경우, **When** SGL에 `Transport` 서술자를 넣으면, 호스트는 길이를 4바이트의 배수로 두어야 한다

- **분류:** 인터페이스 · 필수 · EARS 복합
- **근거:** 주소가 없는 서술자도 전송 단위의 제한은 같다
- **검증:** 시험: SGLS 비트 1~0이 10b인 장치로 보낸 모든 Transport Data Block 서술자의 길이가 4의 배수이다
- **출처:** S4.4-02, S4.4-23

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `UsesSgl and IDC.SGLS_Support == 'Dword' and Sgl.Type == 'Transport'` | `Sgl.Len % 4 == 0` | 조건부 증명 |

### NVME-CMD-028 세그먼트의 끝이 아닌 연결 서술자의 거부

**If** `Segment`나 `LastSegment` 서술자가 그 세그먼트의 마지막 서술자가 아니면, 컨트롤러는 명령을 `InvalidSglCount` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 연결 서술자 뒤의 서술자가 어느 순서로 이어지는지 정할 수 없다
- **검증:** 시험: 서술자 3개짜리 세그먼트의 둘째에 Segment 서술자를 둔 읽기가 0h/0Eh로 끝난다
- **출처:** S4.3-13

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SglLinks and not Sgl.IsLast` | `cqe.status`로 `InvalidSglCount` 보고 | 조건부 증명 |

### NVME-CMD-029 마지막 세그먼트 안 연결 서술자의 거부

**If** 마지막 SGL 세그먼트에 `Segment`나 `LastSegment` 서술자가 있으면, 컨트롤러는 명령을 `InvalidSglSegment` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 마지막이라고 알린 세그먼트 뒤에 다른 세그먼트가 있으면 SGL의 끝을 정할 수 없다
- **검증:** 시험: Last Segment 서술자가 가리키는 세그먼트의 끝에 Segment 서술자를 둔 읽기가 0h/0Dh로 끝난다
- **출처:** S4.3-13

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SglLinks and Sgl.InLastSeg` | `cqe.status`로 `InvalidSglSegment` 보고 | 조건부 증명 |

### NVME-CMD-030 지원하지 않는 서술자 종류의 거부

**If** SGL 서술자의 종류가 예약된 값이거나 지원하지 않는 값이면, 컨트롤러는 명령을 `SglTypeInvalid` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 해석하지 못하는 서술자를 건너뛰면 데이터의 일부가 빠진다
- **검증:** 시험: 종류가 6h인 서술자를 쓴 읽기와 SGLS 비트 16이 0인 장치에 Bit Bucket을 쓴 읽기가 0h/11h로 끝난다
- **출처:** S4.3-13, S4.4-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `UsesSgl and SglTypeBad` | `cqe.status`로 `SglTypeInvalid` 보고 | 조건부 증명 |

### NVME-CMD-031 지원하지 않는 서술자 하위 종류의 거부

**If** SGL 서술자의 하위 종류가 그 종류에서 예약된 값이거나 지원하지 않는 값이면, 컨트롤러는 명령을 `SglTypeInvalid` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 하위 종류를 무시하면 오프셋을 메모리 주소로 잘못 해석한다
- **검증:** 시험: PCIe에서 하위 종류가 1h와 2h인 Data Block 서술자를 쓴 읽기가 모두 0h/11h로 끝난다
- **출처:** S4.3-13, S4.4-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `UsesSgl and SglSubBad` | `cqe.status`로 `SglTypeInvalid` 보고 | 조건부 증명 |

### NVME-CMD-032 Bit Bucket과 Keyed 서술자의 오프셋 하위 종류 거부

**If** `BitBucket`이나 `Keyed` 서술자의 하위 종류가 `Offset`이면, 컨트롤러는 명령을 `SglTypeInvalid` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 두 서술자에는 오프셋을 더할 기준 위치가 정의되어 있지 않다
- **검증:** 시험: Fabrics에서 식별자 바이트가 11h와 41h인 서술자를 쓴 명령이 모두 0h/11h로 끝난다
- **출처:** S4.4-06, S4.4-07

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `UsesSgl and Sgl.Type in {'BitBucket','Keyed'} and Sgl.SubType == 'Offset'` | `cqe.status`로 `SglTypeInvalid` 보고 | 조건부 증명 |

### NVME-CMD-033 Bit Bucket 서술자의 하위 종류

**When** SGL에 `BitBucket` 서술자를 넣으면, 호스트는 하위 종류 필드를 0h로 지워야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** 이 서술자에는 주소가 없어 주소의 해석 방법을 고를 필요가 없다
- **검증:** 시험: 호스트가 만든 모든 Bit Bucket 서술자의 식별자 바이트가 10h이다
- **출처:** S4.4-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `UsesSgl and Sgl.Type == 'BitBucket'` | `Sgl.SubType == 'Address'` | 조건부 증명 |

### NVME-CMD-034 dword 단위를 어긴 Data Block의 거부

**Where** `IDC.SGLS_Support`가 `Dword`인 경우, **If** `DataBlock`이나 `Keyed` 서술자의 주소나 길이 또는 `Transport` 서술자의 길이가 4바이트의 배수가 아니면, 컨트롤러는 명령을 `SglGranularity`나 `InvalidField` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 이 컨트롤러는 호스트가 지정한 바이트 위치에 정확히 접근할 수 없다
- **검증:** 시험: 주소가 1002h이거나 길이가 1022바이트인 Data Block을 쓴 읽기가 0h/1Eh 또는 0h/02h로 끝난다
- **출처:** S4.3-13

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SglMisaligned` | `cqe.status`로 `SglGranularity` 보고 | 조건부 증명 |
| C2 | `SglMisaligned` | `cqe.status`로 `InvalidField` 보고 | 조건부 증명 |

### NVME-CMD-035 dword 단위 위반의 상태 코드 선택

**Where** `IDC.SGLS_Support`가 `Dword`인 경우, **If** `DataBlock` 서술자의 주소나 길이가 4바이트의 배수가 아니면, 컨트롤러는 전용 상태인 `SglGranularity` 대신 `InvalidField`를 알릴 수 있다

- **분류:** 인터페이스 · 허용 · EARS 복합
- **근거:** 전용 상태 코드가 없던 이전 개정판의 구현과 맞춘다
- **검증:** 시험: 길이가 1022바이트인 Data Block을 쓴 읽기가 0h/02h로 끝나도 적합으로 판정한다
- **출처:** S4.4-09, S4.4-12

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SglMisaligned and Sgl.Type == 'DataBlock'` | `cqe.status == 'InvalidField'` 허용 | 증명됨 |

### NVME-CMD-036 정렬되지 않은 Data Block 값의 해석

**Where** `IDC.SGLS_Support`가 `Dword`인 경우, **If** `DataBlock` 서술자가 있는 명령을 `InvalidField` 상태로 중단하지 않으면, 컨트롤러는 그 서술자의 주소와 길이의 비트 1~0을 0으로 본 값을 사용해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 오류를 알리지 않은 컨트롤러가 임의의 위치에 접근하는 것을 막는다
- **검증:** 시험: 주소가 1003h인 Data Block을 쓴 읽기가 0h/02h로 끝나지 않으면 메모리 접근이 1000h 이상의 dword 경계에서만 일어난다
- **출처:** S4.4-10, S4.4-13

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SglDword and Sgl.Type == 'DataBlock' and cqe.status != 'InvalidField'` | `Ctrl.SglAt == Sgl.Addr - Sgl.Addr % 4 and Ctrl.SglBytes == Sgl.Len - Sgl.Len % 4` | 증명됨 |

### NVME-CMD-037 주소 공간의 끝을 넘는 서술자의 거부

**If** `DataBlock`, `Keyed`, `Segment`, `LastSegment` 서술자의 주소와 길이를 더한 값이 2의 64제곱보다 크면, 컨트롤러는 데이터 SGL이면 명령을 `DataSglLength` 상태로, 메타데이터 SGL이면 `MetaSglLength` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 주소 계산이 0으로 되돌아가 관계없는 메모리에 접근하는 것을 막는다
- **검증:** 시험: 주소가 FFFFFFFFFFFFF000h인 Data Block이 길이 1000h이면 이 오류가 없고 2000h이면 0h/0Fh로 끝난다
- **출처:** S4.4-14, S4.4-19, S4.4-21, S4.4-22

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `UsesSgl and Sgl.Type in {'DataBlock','Keyed','Segment','LastSegment'} and Sgl.Addr + Sgl.Len > 0x10000000000000000 and Sgl.For == 'Data'` | `cqe.status`로 `DataSglLength` 보고 | 조건부 증명 |
| C2 | `UsesSgl and Sgl.Type in {'DataBlock','Keyed','Segment','LastSegment'} and Sgl.Addr + Sgl.Len > 0x10000000000000000 and Sgl.For == 'Metadata'` | `cqe.status`로 `MetaSglLength` 보고 | 조건부 증명 |

### NVME-CMD-038 목적지 버퍼의 Bit Bucket 처리

**Where** 컨트롤러가 Bit Bucket 서술자를 지원하는 경우, **When** 컨트롤러에서 호스트로 데이터를 보내는 명령을 성공으로 완료하면, 컨트롤러는 `BitBucket` 서술자마다 `Sgl.Len`만큼의 원본 데이터를 호스트로 보내지 않고 버려야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 호스트가 필요 없는 블록 부분을 받을 버퍼를 따로 마련하지 않아도 된다
- **검증:** 시험: 가운데 2KiB를 Bit Bucket으로 지정한 13KiB 읽기에서 11KiB만 메모리에 기록되고 그 앞뒤 데이터의 순서가 맞다
- **출처:** S4.4-15

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `UsesSgl and IDC.SGLS_BitBucket and Sgl.Type == 'BitBucket' and cmd.Xfer == 'FromCtrl' and Done` | `Ctrl.SglSkip == Sgl.Len` | 증명됨 |

### NVME-CMD-039 원본 버퍼의 Bit Bucket 무시

**Where** 컨트롤러가 Bit Bucket 서술자를 지원하는 경우, **When** 호스트에서 컨트롤러로 데이터를 보내는 명령을 성공으로 완료하면, 컨트롤러는 `BitBucket` 서술자를 길이가 0인 것으로 다루어 어떤 데이터도 버리지 않아야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 쓰기에는 버릴 원본 데이터가 없으며 같은 SGL을 읽기와 쓰기에 다시 쓸 수 있다
- **검증:** 시험: 두 Data Block 사이에 2KiB Bit Bucket을 둔 쓰기를 다시 읽으면 두 블록의 데이터가 틈 없이 이어진다
- **출처:** S4.4-16

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `UsesSgl and IDC.SGLS_BitBucket and Sgl.Type == 'BitBucket' and cmd.Xfer == 'ToCtrl' and Done` | `Ctrl.SglSkip == 0` | 증명됨 |

### NVME-CMD-040 연결 서술자의 길이

**When** SGL에 `Segment`나 `LastSegment` 서술자를 넣으면, 호스트는 `Sgl.Len`을 0이 아닌 16의 배수로 두어야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** 다음 세그먼트에는 16바이트 서술자가 하나 이상 온전히 들어 있어야 한다
- **검증:** 시험: 호스트가 만든 모든 연결 서술자의 길이가 다음 세그먼트의 서술자 수에 16을 곱한 값과 같다
- **출처:** S4.4-18, S4.4-20

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SglLinks` | `Sgl.Len > 0 and Sgl.Len % 16 == 0` | 조건부 증명 |

### NVME-CMD-041 메타데이터 전송 위치의 일관성

컨트롤러는 한 명령의 메타데이터를 논리 블록 데이터에 이어 붙인 부분과 별도 버퍼에 나누어 전송하지 않아야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 호스트가 메타데이터를 한 위치에서만 찾으므로 나뉘면 일부를 잃는다
- **검증:** 시험: 두 형식 각각으로 포맷한 네임스페이스의 읽기에서 메타데이터 전체가 한 위치에만 기록된다
- **출처:** S4.5-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `Meta.ExtBytes == 0 or Meta.SepBytes == 0` | 증명됨 |

### NVME-CMD-042 논리 블록과 메타데이터의 원자적 쓰기

컨트롤러는 쓰기 대상인 논리 블록마다 데이터와 메타데이터가 언제나 함께 이전 값이거나 함께 새 값이 되게 해야 한다

- **분류:** 안전 · 필수 · EARS 상시
- **근거:** 둘이 어긋나면 보호 정보 검사가 멀쩡한 데이터를 손상된 것으로 판정한다
- **검증:** 시험: 쓰기 도중 전원을 끊는 시험을 1000회 반복해도 데이터와 메타데이터가 서로 다른 쓰기에서 온 블록이 없다
- **출처:** S4.5-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `Blk.DataNew == Blk.MetaNew` | 증명됨 |

### NVME-CMD-043 여러 번에 나눈 완료 항목 기록의 순서

**If** 완료 큐 항목 하나를 여러 번의 메모리 쓰기로 기록하면, 컨트롤러는 그 항목의 마지막 쓰기에서 Phase Tag를 바꾸어야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 호스트는 Phase Tag가 바뀌면 항목의 나머지가 모두 기록되었다고 본다
- **검증:** 시험: 버스 분석기로 본 모든 완료 항목에서 Phase Tag가 들어 있는 쓰기 뒤에 같은 항목을 향한 쓰기가 없다
- **출처:** S4.6-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cqe.Writes > 1` | `cqe.PhaseWrite == cqe.Writes` | 증명됨 |

### NVME-CMD-044 한 번에 기록하는 완료 항목

**If** 완료 큐 항목 하나를 한 번의 메모리 쓰기로 기록하면, 컨트롤러는 그 쓰기에 새 Phase Tag를 함께 넣어야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** Phase Tag가 바뀌지 않은 항목은 호스트가 새 항목으로 알아보지 못한다
- **검증:** 시험: 16바이트 쓰기 하나로 기록된 모든 완료 항목에 이전과 반대인 Phase Tag가 들어 있다
- **출처:** S4.6-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cqe.Writes == 1` | `cqe.PhaseWrite == 1` | 증명됨 |

### NVME-CMD-045 활성화 전 Phase Tag 초기화

**When** `CC.EN`을 0에서 1로 바꾸면, 호스트는 그 전에 Admin 완료 큐의 모든 항목에서 Phase Tag를 0으로 초기화해 두어야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** 메모리에 남은 1을 호스트가 새 완료 항목으로 잘못 읽는다
- **검증:** 시험: Admin 완료 큐 메모리를 FFh로 채운 뒤 초기화하면 CC.EN을 쓰는 시점에 모든 항목의 비트 112가 0이다
- **출처:** S4.6-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `rise(CC.EN)` | `AQ.PhaseReady` | 증명됨 |

### NVME-CMD-046 게시할 때의 Phase Tag 반전

**When** 완료 큐에 항목을 게시하면, 컨트롤러는 그 항목의 Phase Tag를 같은 슬롯에 있던 값의 반대로 두어야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 호스트가 큐를 읽는 것만으로 새 항목을 구분할 수 있다
- **검증:** 시험: 크기가 4인 완료 큐에 항목 8개를 게시하면 Phase Tag가 처음 4개는 1이고 다음 4개는 0이다
- **출처:** S4.6-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CQ.Posts` | `cqe.P != CQ.SlotP` | 증명됨 |

### NVME-CMD-047 시간 제한 복구로 중단한 명령의 재시도 표시

**If** 시간이 제한된 오류 복구 때문에 명령을 오류 상태로 완료하면, 컨트롤러는 `cqe.DNR`을 0으로 지우는 것이 권고된다

- **분류:** 데이터 · 권고 · EARS 이상 상황
- **근거:** 더 긴 복구 시간을 허용한 재시도는 성공할 수 있다
- **검증:** 시험: 오류 복구 시간을 100ms로 두고 복구가 오래 걸리는 블록을 읽으면 완료 항목의 DNR이 0이다
- **출처:** S4.6.1-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Err.TimeLimited and Failed` | `not cqe.DNR` | 증명됨 |

### NVME-CMD-048 성공한 명령의 재시도 필드

**When** 명령을 `Success` 상태로 완료하면, 컨트롤러는 `cqe.DNR`과 `cqe.CRD`를 모두 0으로 지우는 것이 권고된다

- **분류:** 데이터 · 권고 · EARS 이벤트
- **근거:** 성공한 명령에는 재시도가 없으므로 다른 값은 호스트를 혼란스럽게 한다
- **검증:** 시험: 성공으로 끝난 명령 10000개의 완료 항목에서 비트 31과 비트 29~28이 모두 0이다
- **출처:** S4.6.1-02, S4.6.1-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Done` | `not cqe.DNR and cqe.CRD == 0` | 증명됨 |

### NVME-CMD-049 재시도 지연 시간의 준수

**If** 실패한 명령의 DNR이 0이고 ACRE가 1이며 완료를 받은 뒤 지난 시간이 CRD가 고른 지연 시간보다 짧으면, 호스트는 그 명령을 다시 제출하지 않는 것이 권고된다

- **분류:** 성능 · 권고 · EARS 이상 상황
- **근거:** 컨트롤러가 처리할 준비가 되기 전의 재시도는 같은 오류로 끝난다
- **검증:** 시험: CRDT2가 20인 장치에서 CRD가 10b인 완료를 받은 명령의 재제출이 2초 이상 뒤에 관찰된다
- **출처:** S4.6.1-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Fail.Status not in {'None','Success'} and Fail.Elapsed < RetryDelay` | `Host.RetryVia not in {'Same','Other'}` | 증명됨 |

### NVME-CMD-050 매체와 데이터 무결성 오류의 상태 종류

**If** 매체 오류나 데이터 무결성 오류를 이유로 명령을 오류 상태로 완료하거나 Figure 132와 133의 상태 코드로 명령을 완료하면, 컨트롤러는 `cqe.SCT`를 매체와 데이터 무결성 오류를 뜻하는 2h로 두고 그 종류에 속하는 상태 코드를 사용해야 한다

- **분류:** 데이터 · 필수 · EARS 이상 상황
- **근거:** 호스트는 이 종류를 보고 데이터 손실을 다른 오류와 구분하여 처리한다
- **검증:** 시험: 복구할 수 없는 블록의 읽기와 Guard 값이 틀린 블록의 읽기가 각각 2h/81h와 2h/82h로 끝난다
- **출처:** S4.6.1.1-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Ctrl.MediaCause and Failed` | `cqe.SCT == 2 and (IsMediaStatus or cqe.status == 'OtherStatus')` | 증명됨 |
| C2 | `IsMediaStatus` | `cqe.SCT == 2` | 증명됨 |

### NVME-CMD-051 잘못된 필드 값의 기본 상태 코드

**If** opcode를 뺀 정의된 필드나 그 필드가 가리키는 자료 구조에 예약된 값이나 지원하지 않는 값이 있으면, 컨트롤러는 명령을 `InvalidField` 상태로 중단하는 것이 권고된다

- **분류:** 기능 · 권고 · EARS 이상 상황
- **근거:** 호스트가 어느 제품에서나 같은 코드로 잘못된 요청을 알아볼 수 있다
- **검증:** 시험: 규격이 상태 코드를 따로 정하지 않은 필드마다 예약된 값을 넣은 명령이 0h/02h로 끝난다
- **출처:** S4.6.1.2.1-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op != 'None' and (HasReservedCode or cmd.BadValue)` | `cqe.status`로 `InvalidField` 보고 | 조건부 증명 |

### NVME-CMD-052 내부 오류의 비동기 이벤트 보고

**When** 명령을 `InternalError` 상태로 완료하면, 컨트롤러는 내부 오류의 내용을 `DiagFailure`, `PersistentInternal`, `TransientInternal`, `FwLoadError` 가운데 하나의 비동기 이벤트로 발생시키는 것이 권고된다

- **분류:** 신뢰성 · 권고 · EARS 이벤트
- **근거:** 완료 상태만으로는 오류가 계속될지 일시적인지 알 수 없다
- **검증:** 시험: 내부 오류를 넣어 명령이 0h/06h로 끝나면 대기 중인 Asynchronous Event Request가 오류 정보 02h~05h 가운데 하나로 완료된다
- **출처:** S4.6.1.2.1-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op != 'None' and cqe.status == 'InternalError'` | `AE.Raised in {'DiagFailure','PersistentInternal','TransientInternal','FwLoadError'}` | 조건부 증명 |

### NVME-CMD-053 매체 접근 명령의 권한 부족 상태

**If** 논리 블록 범위에 접근하는 명령에 접근 권한이 없으면, 컨트롤러는 명령을 `OperationDenied`가 아닌 `AccessDenied` 상태로 중단하는 것이 권고된다

- **분류:** 보안 · 권고 · EARS 이상 상황
- **근거:** 호스트가 잠긴 영역의 접근 실패를 명령 자체의 거부와 구분한다
- **검증:** 시험: TCG로 잠근 범위의 읽기가 2h/86h로 끝나고 0h/15h로 끝나지 않는다
- **출처:** S4.6.1.2.1-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `MediaAccess and Err.NoAccess` | `cqe.status`로 `AccessDenied` 보고 | 조건부 증명 |
| C2 | `MediaAccess and Err.NoAccess` | `cqe.status != 'OperationDenied'` | 조건부 증명 |

### NVME-CMD-054 중단된 명령의 재시도

**If** DNR이 0이고 재시도 지연이 지난 실패한 명령의 상태가 `CommandInterrupted`이면, 호스트는 그 명령을 다시 제출하는 것이 권고된다

- **분류:** 신뢰성 · 권고 · EARS 이상 상황
- **근거:** 컨트롤러의 처리가 잠시 끊겼을 뿐이므로 재시도하면 성공할 수 있다
- **검증:** 시험: 0h/21h로 끝난 쓰기가 지연 시간이 지난 뒤 같은 내용으로 다시 제출된다
- **출처:** S4.6.1.2.1-06

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Retryable and Fail.Status == 'CommandInterrupted'` | `Host.RetryVia in {'Same','Other'}` | 증명됨 |

### NVME-CMD-055 중단된 명령과 Format 진행 중 명령의 재시도 표시

**When** 명령을 `CommandInterrupted`나 `FormatInProgress` 상태로 완료하면, 컨트롤러는 `cqe.DNR`을 0으로 지워야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 두 상태의 원인은 시간이 지나면 없어지므로 호스트가 포기하지 않아야 한다
- **검증:** 시험: Format이 진행 중인 네임스페이스의 읽기가 0h/84h로 끝나고 완료 항목의 비트 31이 0이다
- **출처:** S4.6.1.2.1-07, S4.6.1.2.1-10

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cqe.status in {'CommandInterrupted','FormatInProgress'}` | `not cqe.DNR` | 증명됨 |

### NVME-CMD-056 Command Interrupted 상태의 사용 조건

**While** 호스트가 Host Behavior Support 기능의 ACRE를 1로 설정하지 않은 동안, 컨트롤러는 명령을 `CommandInterrupted` 상태로 완료하지 않아야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 이 상태를 모르는 호스트는 재시도할 수 있는 오류를 영구 오류로 처리한다
- **검증:** 시험: ACRE가 0인 상태에서 처리 중단을 일으켜도 0h/21h로 끝나는 명령이 없다
- **출처:** S4.6.1.2.1-08, S5.21.1.22-01, S5.21.1.22-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not pre(FEAT.HostBehavior_ACRE)` | `cqe.status != 'CommandInterrupted'` | 조건부 증명 |

### NVME-CMD-057 반복되는 일시적 전송 오류의 처리

**If** 명령이 `TransientTransport` 상태로 네 번 이상 실패했으면, 호스트는 지속되는 전송 오류로 보고 같은 컨트롤러로 다시 제출하지 않는 것이 권고된다

- **분류:** 신뢰성 · 권고 · EARS 이상 상황
- **근거:** 네 번이나 되풀이된 오류는 같은 경로에서 성공할 가능성이 낮다
- **검증:** 시험: 한 컨트롤러가 같은 명령에 0h/22h를 계속 돌려주면 그 컨트롤러로 간 제출이 4회를 넘지 않는다
- **출처:** S4.6.1.2.1-09

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Fail.Status == 'TransientTransport' and Fail.Transients >= 4` | `Host.RetryVia != 'Same'` | 증명됨 |

### NVME-CMD-058 경로 오류의 다른 경로 재시도

**Where** 명령을 다른 컨트롤러를 거쳐 보낼 수 있는 경로가 있는 경우, **If** DNR이 0이고 재시도 지연이 지난 실패한 명령의 상태가 `AnaTransition`이 아닌 경로에 관한 상태이면, 호스트는 그 명령을 다른 경로로 다시 제출하는 것이 권고된다

- **분류:** 신뢰성 · 권고 · EARS 복합
- **근거:** 오류의 원인이 경로에 있으므로 다른 컨트롤러에서는 성공할 수 있다
- **검증:** 시험: 두 컨트롤러에 연결된 네임스페이스에서 한쪽이 3h/00h를 돌려주면 같은 명령이 다른 컨트롤러로 다시 제출된다
- **출처:** S4.6.1.2.4-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Fail.OtherPath and Retryable and FailIsPath and Fail.Status != 'AnaTransition'` | `Host.RetryVia == 'Other'` | 증명됨 |

### NVME-CMD-059 내부 경로 오류의 재시도 판단

**If** 실패한 명령의 상태가 `InternalPathError`이면, 호스트는 DNR이 1이면 다시 제출하지 않고 DNR이 0이면 재시도 지연이 지난 뒤 다시 제출하는 것이 권고된다

- **분류:** 신뢰성 · 권고 · EARS 이상 상황
- **근거:** 컨트롤러가 재시도의 성공 가능성을 DNR로 알려 준다
- **검증:** 시험: DNR이 1인 3h/00h 뒤에는 재제출이 없고 DNR이 0인 3h/00h 뒤에는 재제출이 있다
- **출처:** S4.6.1.2.4-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Fail.Status == 'InternalPathError' and Fail.DNR` | `Host.RetryVia not in {'Same','Other'}` | 증명됨 |
| C2 | `Retryable and Fail.Status == 'InternalPathError'` | `Host.RetryVia in {'Same','Other'}` | 증명됨 |

### NVME-CMD-060 접근할 수 없는 ANA 상태의 재제출 회피

**If** 실패한 명령의 상태가 `AnaPersistentLoss`이거나, 상태가 `AnaInaccessible`이고 접근할 수 있는 다른 컨트롤러가 있거나 처음 실패한 뒤 `IDC.ANATT`초가 지났으면, 호스트는 그 명령을 같은 컨트롤러로 다시 제출하지 않는 것이 권고된다

- **분류:** 신뢰성 · 권고 · EARS 이상 상황
- **근거:** 그 컨트롤러와 네임스페이스의 관계가 바뀌기 전에는 같은 오류로 끝난다
- **검증:** 시험: 3h/01h나 3h/02h로 끝난 명령이 같은 컨트롤러의 제출 큐에 곧바로 다시 나타나지 않는다
- **출처:** S4.6.1.2.4-03, S4.6.1.2.4-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Fail.Status == 'AnaPersistentLoss'` | `Host.RetryVia != 'Same'` | 증명됨 |
| C2 | `Fail.Status == 'AnaInaccessible' and (Fail.OtherPath or not AnaWindow)` | `Host.RetryVia != 'Same'` | 증명됨 |

### NVME-CMD-061 ANA 전이가 끝난 뒤의 재시도

**If** 실패한 명령의 상태가 `AnaTransition`이고 DNR이 0이면, 호스트는 `ANA.State`가 `Change`인 동안은 포기하지 않고, 전이가 끝나고 재시도 지연도 지난 뒤에는 처음 실패한 뒤 `IDC.ANATT`초가 지났는데 `Host.AnaSeen`이 ANA Inaccessible이거나 ANA Change인 경우가 아니면 그 명령을 다시 제출하는 것이 권고된다

- **분류:** 신뢰성 · 권고 · EARS 이상 상황
- **근거:** 전이가 끝나면 새 상태에 따라 명령이 처리될 수 있다
- **검증:** 시험: 전이를 5초 동안 유지하면 3h/03h로 끝난 명령이 상위에 오류로 보고되지 않고 전이가 끝난 뒤 다시 제출된다
- **출처:** S4.6.1.2.4-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Fail.Status == 'AnaTransition' and not Fail.DNR and ANA.State == 'Change'` | `Host.RetryVia != 'GiveUp'` | 증명됨 |
| C2 | `Retryable and Fail.Status == 'AnaTransition' and ANA.State != 'Change' and (AnaWindow or pre(Host.AnaSeen) not in {'Inaccessible','Change'})` | `Host.RetryVia in {'Same','Other'}` | 증명됨 |

### NVME-CMD-062 생성할 I/O 완료 큐의 Phase Tag 초기화

**When** I/O 완료 큐를 생성하는 명령을 제출하면, 호스트는 그 큐로 쓸 메모리의 모든 항목에서 Phase Tag를 0으로 초기화해 두어야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** 컨트롤러가 첫 바퀴에 게시하는 항목의 Phase Tag는 1이므로 남아 있던 1과 구분할 수 없다
- **검증:** 시험: I/O 완료 큐 메모리를 FFh로 채운 뒤 큐를 생성하면 생성 명령의 Doorbell 쓰기 시점에 모든 항목의 비트 112가 0이다
- **출처:** S4.6-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'CreateIOCQ'` | `Q.PhaseReady` | 조건부 증명 |

### NVME-CMD-063 메타데이터 SGL의 전체 길이

**When** 별도 메타데이터를 SGL로 전송하는 `SGLMeta` 명령을 제출하면, 호스트는 메타데이터 SGL의 Data Block 길이의 합에 목적지 버퍼의 Bit Bucket 길이를 더한 값을 `cmd.MetaXferLen` 이상으로 두어야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** SGL이 짧으면 컨트롤러가 남은 메타데이터를 둘 곳을 알 수 없다
- **검증:** 시험: 블록 32개와 블록마다 8바이트의 메타데이터를 읽는 명령에서 메타데이터 SGL 길이의 합이 256바이트 이상이다
- **출처:** S4.4-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `HasSepMeta and cmd.PSDT == 'SGLMeta'` | `MetaSglCounted >= cmd.MetaXferLen` | 조건부 증명 |

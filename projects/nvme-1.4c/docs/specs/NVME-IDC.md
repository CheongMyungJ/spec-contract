<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# NVME-IDC Identify Controller 자료 구조

Identify Controller 자료 구조가 보고하는 능력 필드의 값, 필드 사이의 관계, 그 능력에 따르는 컨트롤러와 호스트의 의무를 정합니다 (5.15.2.2).

상태: active · 요구사항 78개 · 계약이 있는 요구사항 77개

## 요구사항

### NVME-IDC-001 제조사 OUI의 유효성

컨트롤러는 Identify Controller 자료 구조의 OUI로 IEEE Registration Authority가 컨트롤러 업체에 할당한 식별자를 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 상시
- **근거:** 할당받지 않은 값은 다른 제조사의 식별자와 겹칠 수 있다
- **검증:** 검사: 바이트 75:73의 값이 IEEE 공개 OUI 목록에 컨트롤러 업체의 이름으로 등록되어 있다
- **출처:** S5.15.2.2-01, X5.15.2.2-I

**계약 없음 (증명 대상 아님):** 유효성을 정하는 기준이 장치 밖에 있는 IEEE 등록 목록이다

### NVME-IDC-002 최대 데이터 전송 크기의 준수

**Where** `IDC.MDTS`가 0이 아닌 경우, **When** 데이터를 전송하는 명령을 제출하면, 호스트는 전송 크기인 `RequestedBytes`를 `MdtsBytes` 이하로 하는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 복합
- **근거:** 더 큰 명령은 처리되지 않고 오류로 중단된다
- **검증:** 시험: MDTS가 5이고 MPSMIN이 0인 장치에서 1MiB 읽기 요청이 131072바이트 이하의 명령 8개로 나뉜다
- **출처:** S5.15.2.2-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.MDTS != 0 and cmd.op != 'None' and cmd.Xfer != 'None'` | `RequestedBytes <= MdtsBytes` | 조건부 증명 |

### NVME-IDC-003 최대 데이터 전송 크기를 넘는 명령의 중단

**Where** `IDC.MDTS`가 0이 아닌 경우, **If** 데이터를 전송하는 명령의 `cmd.XferBytes`가 `MdtsBytes`보다 크면, 컨트롤러는 명령을 `InvalidField` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 내부 버퍼가 받을 수 없는 전송을 시작하지 않는다
- **검증:** 시험: 한계보다 논리 블록 하나만큼 큰 Read와 Write가 0h/02h로 끝나고 한계와 같은 크기의 명령은 성공한다
- **출처:** X5.15.2.2-A, X5.15.2.2-I

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.MDTS != 0 and cmd.op != 'None' and cmd.Xfer != 'None' and cmd.XferBytes > MdtsBytes` | `cqe.status`로 `InvalidField` 보고 | 조건부 증명 |

### NVME-IDC-004 전송 크기 계산의 Bit Bucket 포함

**Where** SGL Bit Bucket 서술자를 지원하고 `IDC.MDTS`가 0이 아닌 경우, **If** 명령의 전송 크기에 호스트가 데이터를 받는 버퍼의 Bit Bucket 길이를 더한 값인 `RequestedBytes`가 `MdtsBytes`보다 크면, 컨트롤러는 명령을 `InvalidField` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 읽기에서는 버려질 데이터도 매체에서 읽어야 하므로 내부 자원을 차지한다
- **검증:** 시험: 한계 크기의 Read에 Bit Bucket 512바이트를 더하면 0h/02h로 끝나고 같은 서술자를 더한 Write는 성공한다
- **출처:** S5.15.2.2-03, X5.15.2.2-I

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.SGLS_BitBucket and IDC.MDTS != 0 and cmd.op != 'None' and cmd.Xfer != 'None' and RequestedBytes > MdtsBytes` | `cqe.status`로 `InvalidField` 보고 | 조건부 증명 |

### NVME-IDC-005 규격 개정판의 보고

**Where** 규격 1.2 이상을 따르는 경우, 컨트롤러는 `IDC.VER`을 `VS.Value`와 같은 0이 아닌 값으로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 호스트는 개정판에 따라 필드의 의미를 다르게 해석한다
- **검증:** 시험: 바이트 83:80의 값이 오프셋 08h에서 읽은 값과 같다
- **출처:** S5.15.2.2-04, X5.15.2.2-I

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `VS.Value >= 0x10200` | `IDC.VER == VS.Value` | 증명됨 |

### NVME-IDC-007 네임스페이스 입도 보고의 전제

**Where** Namespace Management 기능을 지원하지 않는 경우, 컨트롤러는 `IDC.CTRATT_NsGranularity`를 0으로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 입도는 네임스페이스를 생성할 때만 쓰는 정보이다
- **검증:** 시험: OACS 비트 3이 0인 장치에서 CTRATT 비트 7이 0이다
- **출처:** S5.15.2.2-06

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not IDC.OACS_NsMgmt` | `not IDC.CTRATT_NsGranularity` | 증명됨 |

### NVME-IDC-010 컨트롤러 유형의 보고

**Where** 규격 1.4 이상을 따르는 경우, 컨트롤러는 `IDC.CNTRLTYPE`으로 0h가 아닌 값을 써서 컨트롤러의 실제 유형인 `Impl.CtrlType`을 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 호스트는 유형에 따라 I/O 큐를 만들지를 정한다
- **검증:** 시험: VS가 00010400h 이상인 장치에서 바이트 111이 01h나 02h나 03h이다
- **출처:** S5.15.2.2-09, X5.15.2.2-I

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `VS.Value >= 0x10400` | `IDC.CNTRLTYPE != 'NotReported' and IDC.CNTRLTYPE == Impl.CtrlType` | 증명됨 |

### NVME-IDC-011 FRU 식별자의 일치

컨트롤러는 `IDC.FGUID`로 같은 FRU의 모든 컨트롤러에 공통인 `FRU.Guid`를 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 상시
- **근거:** 호스트는 이 값으로 어떤 컨트롤러들이 함께 교체되는지 안다
- **검증:** 시험: 한 장치의 모든 컨트롤러에서 읽은 바이트 127:112가 서로 같다
- **출처:** S5.15.2.2-10

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `IDC.FGUID == FRU.Guid` | 증명됨 |

### NVME-IDC-013 펌웨어 슬롯 수의 보고

컨트롤러는 `IDC.FRMW_Slots`를 1 이상 7 이하인 펌웨어 슬롯 수로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 상시
- **근거:** 실행 중인 이미지를 담는 슬롯이 적어도 하나 있어야 한다
- **검증:** 시험: 모든 장치에서 바이트 260의 비트 3:1이 000b가 아니다
- **출처:** S5.15.2.2-12

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `IDC.FRMW_Slots >= 1` | 증명됨 |

### NVME-IDC-014 전력 상태 수의 범위

컨트롤러는 전력 상태를 하나 이상 32개 이하로 지원하여 `IDC.NPSS`를 31 이하로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 상시
- **근거:** 전력 상태 디스크립터의 자리가 32개뿐이다
- **검증:** 시험: 바이트 263이 31 이하이고 그 번호까지의 모든 전력 상태에 0이 아닌 최대 전력이 있다
- **출처:** S5.15.2.2-13

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `IDC.NPSS <= 31` | 증명됨 |

### NVME-IDC-015 경고 온도에서의 냉각

**While** `Temp.Composite`가 0이 아닌 `IDC.WCTEMP` 이상인 동안, 호스트는 추가 냉각이나 작업 부하 감소로 온도를 낮추는 것이 권고된다

- **분류:** 신뢰성 · 권고 · EARS 상태
- **근거:** 임계값을 넘은 상태가 이어지면 위험 온도에 이르러 성능과 데이터 보존을 보장하기 어렵다
- **검증:** 시험: 온도를 WCTEMP까지 올리면 플랫폼이 팬 속도를 높이거나 명령 수를 줄인 기록이 남는다
- **출처:** S5.15.2.2-14

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.WCTEMP != 0 and Temp.Composite >= IDC.WCTEMP` | `Host.CoolsDevice` | 증명됨 |

### NVME-IDC-016 경고 온도와 위험 온도 임계값의 보고

**Where** 규격 1.2 이상을 따르는 경우, 컨트롤러는 `IDC.WCTEMP`와 `IDC.CCTEMP`를 0이 아닌 값으로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 임계값이 없으면 호스트가 과열에 대응할 시점을 정할 수 없다
- **검증:** 시험: VS가 00010200h 이상인 장치에서 바이트 267:266과 269:268이 모두 0이 아니다
- **출처:** S5.15.2.2-15, S5.15.2.2-16, X5.15.2.2-I

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `VS.Value >= 0x10200` | `IDC.WCTEMP != 0 and IDC.CCTEMP != 0` | 증명됨 |

### NVME-IDC-017 펌웨어 활성화 중단 시간의 유효성

**Where** 리셋 없는 펌웨어 활성화를 지원하고 `IDC.MTFA`가 0이 아닌 경우, 컨트롤러는 펌웨어를 활성화하느라 명령 처리를 멈추는 가장 긴 시간인 `Impl.FwPauseMax`를 MTFA가 나타내는 시간 이하로 유지해야 한다

- **분류:** 성능 · 필수 · EARS 선택 기능
- **근거:** 호스트는 이 값으로 활성화 중의 명령 제한 시간을 정한다. 0h는 최대 시간이 정의되지 않음을 뜻한다
- **검증:** 시험: 쓰기 부하 중에 즉시 활성화를 100회 반복하여 잰 가장 긴 명령 중단이 MTFA에 100ms를 곱한 값 이하이다
- **출처:** S5.15.2.2-17

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.FRMW_NoReset and IDC.MTFA != 0` | `Impl.FwPauseMax <= ms(100 * IDC.MTFA)` | 증명됨 |

### NVME-IDC-018 Host Memory Buffer 크기의 관계

컨트롤러는 `IDC.HMPRE`를 `IDC.HMMIN` 이상으로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 상시
- **근거:** 권장 크기를 할당한 호스트가 최소 크기를 만족하지 못하는 일이 없어야 한다
- **검증:** 시험: 바이트 275:272의 값이 바이트 279:276의 값보다 작지 않다
- **출처:** S5.15.2.2-18

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `IDC.HMPRE >= IDC.HMMIN` | 증명됨 |

### NVME-IDC-019 전체 용량과 미할당 용량의 보고

**Where** Namespace Management 기능을 지원하는 경우, 컨트롤러는 `IDC.TNVMCAP`과 `IDC.UNVMCAP`으로 NVM 서브시스템의 실제 전체 용량과 미할당 용량을 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 호스트가 만들 수 있는 네임스페이스의 크기를 계산하는 근거이다
- **검증:** 시험: 네임스페이스를 모두 삭제하면 UNVMCAP이 TNVMCAP에 가까워지고 하나를 생성하면 그 NVMCAP만큼 UNVMCAP이 줄어든다
- **출처:** S5.15.2.2-19, S5.15.2.2-20

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.OACS_NsMgmt` | `IDC.TNVMCAP == Subsys.TotalNvm and IDC.UNVMCAP == Subsys.FreeNvm` | 증명됨 |

### NVME-IDC-020 의미 없는 RPMB 크기의 무시

**Where** `IDC.RPMBS_Units`가 0인 경우, 호스트는 `IDC.RPMBS_AccessSize`와 `IDC.RPMBS_TotalSize`를 RPMB의 크기로 사용하지 않아야 한다

- **분류:** 인터페이스 · 필수 · EARS 선택 기능
- **근거:** 0부터 세는 값이라 필드가 0h여도 한 단위로 잘못 해석하게 된다
- **검증:** 시험: 바이트 312의 비트 2:0이 0인 장치에서 호스트가 두 크기 필드의 값과 관계없이 RPMB가 없다고 표시한다
- **출처:** S5.15.2.2-21, S5.15.2.2-22

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.RPMBS_Units == 0` | `Host.RpmbAccessBytes == 0 and Host.RpmbTotalBytes == 0` | 증명됨 |

### NVME-IDC-021 모든 RPMB 대상의 능력 일치

**Where** `IDC.RPMBS_Units`가 0이 아닌 경우, 컨트롤러는 모든 RPMB 대상을 RPMBS 필드가 나타내는 크기와 접근 크기와 인증 방식으로 제공해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 필드가 하나뿐이어서 대상마다 다른 능력을 호스트에게 알릴 방법이 없다
- **검증:** 시험: 각 대상에서 마지막 512바이트의 읽기가 성공하고 그 다음 주소의 읽기가 실패하며 최대 접근 크기도 대상마다 같다. 대상마다 HMAC SHA-256으로 계산한 MAC을 받아들인다
- **출처:** S5.15.2.2-23

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.RPMBS_Units != 0` | `RPMB.TargetBytes == bytes(131072 * (IDC.RPMBS_TotalSize + 1)) and RPMB.TargetAccessBytes == bytes(512 * (IDC.RPMBS_AccessSize + 1))` | 증명됨 |
| C2 | `IDC.RPMBS_Units != 0` | `RPMB.TargetAuth == IDC.RPMBS_Auth` | 증명됨 |

### NVME-IDC-022 RPMB에 필요한 보안 명령

**Where** `IDC.RPMBS_Units`가 0이 아닌 경우, 컨트롤러는 `SecSend`와 `SecReceive` 명령을 지원하여 `IDC.OACS_Security`를 1로 보고해야 한다

- **분류:** 보안 · 필수 · EARS 선택 기능
- **근거:** RPMB에는 두 명령으로만 접근할 수 있다
- **검증:** 시험: RPMB 대상이 있는 장치에서 OACS 비트 0이 1이고 보안 프로토콜 EAh의 쓰기 카운터 읽기가 성공한다
- **출처:** S5.15.2.2-24

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.RPMBS_Units != 0` | `IDC.OACS_Security` | 증명됨 |

### NVME-IDC-023 Fabrics 구현의 Keep Alive

**Where** NVMe over Fabrics 구현인 경우, 컨트롤러는 Keep Alive 기능을 지원하여 `IDC.KAS`를 0이 아닌 값으로 보고해야 한다

- **분류:** 기능 · 필수 · EARS 선택 기능
- **근거:** 네트워크로 연결된 호스트가 사라졌음을 알 다른 방법이 없다
- **검증:** 시험: Fabrics 컨트롤러에서 바이트 321:320이 0이 아니다
- **출처:** S5.15.2.2-25

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.Transport == 'Fabrics'` | `IDC.KAS != 0` | 증명됨 |

### NVME-IDC-024 호스트 제어 열 관리 기능의 지원

**Where** `IDC.HCTMA`가 1인 경우, 컨트롤러는 `SetFeatures`와 `GetFeatures` 명령에서 기능 10h를 지원해야 한다

- **분류:** 기능 · 필수 · EARS 선택 기능
- **근거:** 호스트가 열 관리 온도를 설정하는 유일한 방법이다
- **검증:** 시험: HCTMA 비트 0이 1인 장치에서 기능 10h의 Get Features와 유효한 온도의 Set Features가 성공한다
- **출처:** S5.15.2.2-26

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.HCTMA` | `FCAP.HCTM_Supported` | 증명됨 |

### NVME-IDC-025 삭제 능력 필드와 Sanitize 지원

컨트롤러는 `Sanitize` 명령을 지원할 때에만 SANICAP을 0이 아닌 값으로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 상시
- **근거:** 호스트는 이 필드로 명령의 지원 여부와 고를 수 있는 삭제 종류를 함께 판단한다
- **검증:** 시험: 바이트 331:328이 0인 장치는 Sanitize를 0h/01h로 끝내고 0이 아닌 장치는 표시된 종류의 Sanitize를 받아들인다
- **출처:** S5.15.2.2-27, S5.15.2.2-28

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `AnySanitizeType == Impl.Sanitize` | 증명됨 |

### NVME-IDC-026 추가 매체 변경 여부의 명시

**Where** 규격 1.4 이상을 따르고 지원하는 Sanitize 종류가 있는 경우, 컨트롤러는 `IDC.SANICAP_NODMMAS`를 01b 또는 10b로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 삭제 결과를 검사하려는 호스트는 매체가 다시 바뀌는지를 알아야 한다
- **검증:** 시험: VS가 00010400h 이상이고 SANICAP 비트 2:0이 0이 아닌 장치에서 비트 31:30이 01b나 10b이다
- **출처:** S5.15.2.2-29

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `VS.Value >= 0x10400 and AnySanitizeType` | `IDC.SANICAP_NODMMAS in {'NotModified','Modified'}` | 증명됨 |

### NVME-IDC-027 삭제 종류가 없을 때의 나머지 비트

**Where** SANICAP의 비트 2:0이 모두 0인 경우, 컨트롤러는 `IDC.SANICAP_NODMMAS`를 00b로 보고하고 `IDC.SANICAP_NDI`를 0으로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 지원하지 않는 명령의 부가 정보가 남으면 필드 전체가 0이라는 조건이 깨진다
- **검증:** 시험: Sanitize를 지원하지 않는 장치에서 바이트 331:328 전체가 0이다
- **출처:** S5.15.2.2-30, S5.15.2.2-31

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not AnySanitizeType` | `IDC.SANICAP_NODMMAS == 'NotDefined' and not IDC.SANICAP_NDI` | 증명됨 |

### NVME-IDC-028 ANA 지원 때의 0이 아닌 필드

**Where** ANA 보고를 지원하는 경우, 컨트롤러는 `IDC.ANATT`와 `IDC.ANAGRPMAX`와 `IDC.NANAGRPID`를 0이 아닌 값으로 보고하고 `IDC.NANAGRPID`를 `IDC.ANAGRPMAX` 이하로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 호스트가 상태 전이를 기다릴 시간과 로그 크기를 이 값들로 계산한다
- **검증:** 시험: CMIC 비트 3이 1인 장치에서 세 필드가 모두 0이 아니고 NANAGRPID가 ANAGRPMAX를 넘지 않는다
- **출처:** S5.15.2.2-32, S5.15.2.2-35, S5.15.2.2-37

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.CMIC_ANA` | `IDC.ANATT != 0 and IDC.ANAGRPMAX != 0` | 증명됨 |
| C2 | `IDC.CMIC_ANA` | `IDC.NANAGRPID != 0 and IDC.NANAGRPID <= IDC.ANAGRPMAX` | 증명됨 |

### NVME-IDC-029 ANA 미지원 때의 0인 필드

**Where** ANA 보고를 지원하지 않는 경우, 컨트롤러는 `IDC.ANATT`와 `IDC.ANAGRPMAX`와 `IDC.NANAGRPID`를 모두 0h로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 호스트가 없는 ANA 그룹의 로그를 읽으려 하지 않게 한다
- **검증:** 시험: CMIC 비트 3이 0인 장치에서 세 필드가 모두 0h이다
- **출처:** S5.15.2.2-33, S5.15.2.2-36, S5.15.2.2-38

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not IDC.CMIC_ANA` | `IDC.ANATT == 0 and IDC.ANAGRPMAX == 0 and IDC.NANAGRPID == 0` | 증명됨 |

### NVME-IDC-030 ANA 그룹 지정 생성의 전제

**Where** `NsMgmt` 명령을 지원하지 않는 경우, 컨트롤러는 `IDC.ANACAP_GroupId`를 0으로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 이 비트는 네임스페이스 생성 명령의 필드에 관한 능력이다
- **검증:** 시험: OACS 비트 3이 0인 장치에서 ANACAP 비트 7이 0이다
- **출처:** S5.15.2.2-34

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not IDC.OACS_NsMgmt` | `not IDC.ANACAP_GroupId` | 증명됨 |

### NVME-IDC-031 필수 큐 항목 크기

컨트롤러는 `IDC.SQES_Min`을 6으로 보고하고 `IDC.CQES_Min`을 4로 보고해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상시
- **근거:** NVM 명령 집합의 제출 항목은 64바이트이고 완료 항목은 16바이트이다
- **검증:** 시험: 바이트 512의 비트 3:0이 6이고 바이트 513의 비트 3:0이 4이다
- **출처:** S5.15.2.2-39, S5.15.2.2-40, X5.15.2.2-I

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `IDC.SQES_Min == 6 and IDC.CQES_Min == 4` | 증명됨 |

### NVME-IDC-032 최대 큐 항목 크기의 하한

컨트롤러는 `IDC.SQES_Max`를 `IDC.SQES_Min` 이상으로 보고하고 `IDC.CQES_Max`를 `IDC.CQES_Min` 이상으로 보고해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상시
- **근거:** 최댓값이 필수 크기보다 작으면 호스트가 고를 수 있는 항목 크기가 없다
- **검증:** 시험: 바이트 512와 513에서 비트 7:4의 값이 비트 3:0의 값보다 작지 않다
- **출처:** X5.15.2.2-B, X5.15.2.2-I

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `IDC.SQES_Max >= IDC.SQES_Min and IDC.CQES_Max >= IDC.CQES_Min` | 증명됨 |

### NVME-IDC-033 Fabrics 구현의 동시 처리 명령 수

**Where** NVMe over Fabrics 구현인 경우, 컨트롤러는 `IDC.MAXCMD`를 0이 아닌 값으로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** Fabrics 호스트는 이 값으로 큐의 크기를 정한다
- **검증:** 시험: Fabrics 컨트롤러에서 바이트 515:514가 0이 아니다
- **출처:** S5.15.2.2-41

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.Transport == 'Fabrics'` | `IDC.MAXCMD != 0` | 증명됨 |

### NVME-IDC-034 쓰지 않는 동시 처리 명령 수

**Where** 컨트롤러가 동시 처리 명령 수를 보고하지 않는 경우, 컨트롤러는 `IDC.MAXCMD`를 0h로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 호스트가 의미 없는 값으로 명령 수를 제한하지 않게 한다
- **검증:** 시험: 이 한계를 구현하지 않은 PCIe 장치에서 바이트 515:514가 0h이다
- **출처:** S5.15.2.2-42

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not Impl.UsesMaxcmd` | `IDC.MAXCMD == 0` | 증명됨 |

### NVME-IDC-036 결합 명령의 첫 명령

**Where** Compare and Write 결합 명령을 지원하는 경우, **When** 결합 명령의 첫 번째 명령을 제출하면, 호스트는 `Compare` 명령을 첫 번째에 두어야 한다

- **분류:** 인터페이스 · 필수 · EARS 복합
- **근거:** 비교가 끝난 다음에만 쓰기를 할지 정할 수 있다
- **검증:** 시험: 호스트가 제출한 결합 명령 쌍에서 FUSE가 01b인 명령의 명령 코드가 항상 05h이다
- **출처:** S5.15.2.2-44

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.FUSES_CompareWrite and cmd.FUSE == 'First'` | `cmd.op == 'Compare'` | 조건부 증명 |

### NVME-IDC-037 전체 포맷 장치의 공통 형식

**Where** `IDC.FNA_FormatAll`이 1인 경우, 컨트롤러는 NVM 서브시스템의 모든 네임스페이스를 같은 포맷 속성으로 유지해야 한다

- **분류:** 기능 · 필수 · EARS 선택 기능
- **근거:** 포맷이 언제나 전체에 적용되므로 네임스페이스마다 다른 형식을 가질 수 없다
- **검증:** 시험: FNA 비트 0이 1인 장치에서 모든 네임스페이스의 FLBAS와 DPS가 같고 한 네임스페이스를 다른 형식으로 포맷한 뒤에도 같다
- **출처:** S5.15.2.2-45

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.FNA_FormatAll` | `NS.OtherFormatAttr == NS.FormatAttr` | 증명됨 |

### NVME-IDC-038 전체 포맷 장치의 포맷 범위

**Where** `IDC.FNA_FormatAll`이 1인 경우, **When** 보안 삭제를 요청하지 않은 `FormatNVM` 명령이 성공하면, 컨트롤러는 지정한 네임스페이스와 관계없이 NVM 서브시스템의 모든 네임스페이스를 포맷해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 호스트는 비트 0을 보고 다른 네임스페이스의 데이터도 사라짐을 예상한다
- **검증:** 시험: 네임스페이스가 둘인 장치에서 하나만 지정해 포맷하면 다른 하나의 데이터도 사라진다
- **출처:** S5.15.2.2-45

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.FNA_FormatAll and cmd.op == 'FormatNVM' and cmd.SES == 'None' and Done and Obs.Allocated` | `Fmt.Affects` | 증명됨 |

### NVME-IDC-039 전체 Flush 지원 여부의 명시

**Where** 규격 1.4 이상을 따르는 경우, 컨트롤러는 `IDC.VWC_FlushAll`을 10b 또는 11b로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 호스트가 명령 하나로 모든 네임스페이스의 캐시를 비울 수 있는지 미리 알아야 한다
- **검증:** 시험: VS가 00010400h 이상인 장치에서 바이트 525의 비트 2:1이 10b나 11b이다
- **출처:** S5.15.2.2-46

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `VS.Value >= 0x10400` | `IDC.VWC_FlushAll in {'Unsupported','Supported'}` | 증명됨 |

### NVME-IDC-040 지원하지 않는 전체 Flush의 실패

**Where** `IDC.VWC_FlushAll`이 10b인 경우, **If** NSID가 FFFFFFFFh인 `Flush` 명령을 받으면, 컨트롤러는 명령을 `InvalidNsOrFormat` 상태로 실패시켜야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 일부만 기록된 상태를 호스트가 모든 데이터의 보존으로 오해하지 않게 한다
- **검증:** 시험: VWC 비트 2:1이 10b인 장치에서 이 명령이 0h/0Bh로 끝난다
- **출처:** S5.15.2.2-47

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.VWC_FlushAll == 'Unsupported' and cmd.op == 'Flush' and cmd.NsidKind == 'Broadcast'` | `cqe.status`로 `InvalidNsOrFormat` 보고 | 조건부 증명 |

### NVME-IDC-042 실패한 원자 쓰기 뒤의 데이터

**If** `IDC.AWUPF` 이하의 크기인 쓰기 명령이 실패한 뒤 그 명령이 마지막 쓰기인 논리 블록을 읽는 `Read` 명령이 성공하면, 컨트롤러는 그 블록들에 대해 실패한 쓰기보다 앞서 성공한 쓰기의 데이터를 돌려주어야 한다

- **분류:** 신뢰성 · 필수 · EARS 이상 상황
- **근거:** 호스트가 전원 차단 뒤에도 찢어진 데이터를 만나지 않게 한다
- **검증:** 시험: AWUPF 크기의 쓰기 도중 전원을 끊는 시험을 1000회 반복하면 완료되지 않은 쓰기의 범위를 다시 읽을 때마다 이전 데이터 전체가 돌아온다
- **출처:** S5.15.2.2-49

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'Read' and Done and Read.AfterFailedWrite and Read.FailedNlb <= IDC.AWUPF` | `Read.Origin == 'Previous'` | 증명됨 |

### NVME-IDC-043 강한 쓰기 보호에 필요한 인증 필드

**Where** `IDC.NWPC_UntilPC`나 `IDC.NWPC_Permanent`가 1인 경우, 컨트롤러는 RPMB 장치 구성 블록의 Namespace Write Protection Authentication Control 필드를 지원해야 한다

- **분류:** 보안 · 필수 · EARS 선택 기능
- **근거:** 되돌리기 어려운 두 보호 상태로의 전환을 인증된 호스트만 허용할 수 있어야 한다
- **검증:** 시험: NWPC 비트 2:1 중 하나가 1인 장치에서 인증된 구성 블록 쓰기로 이 필드를 바꾸고 다시 읽을 수 있다
- **출처:** S5.15.2.2-50, S5.15.2.2-51, S8.19.1-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.NWPC_UntilPC or IDC.NWPC_Permanent` | `Impl.RPMB_WpAuth` | 증명됨 |

### NVME-IDC-044 네임스페이스 쓰기 보호의 필수 상태

**Where** `IDC.NWPC_WP`가 1인 경우, 컨트롤러는 보호 안 함 상태와 쓰기 보호 상태를 지원해야 한다

- **분류:** 기능 · 필수 · EARS 선택 기능
- **근거:** 두 상태 사이의 전환이 쓰기 보호 기능의 최소 동작이다
- **검증:** 시험: NWPC 비트 0이 1인 장치에서 기능 84h로 상태 0h와 1h를 번갈아 설정하면 쓰기가 성공과 실패를 번갈아 낸다
- **출처:** S5.15.2.2-52

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.NWPC_WP` | `Impl.WP` | 증명됨 |

### NVME-IDC-045 네임스페이스 쓰기 보호의 선택 상태

**Where** `IDC.NWPC_WP`가 1인 경우, 컨트롤러는 전원 주기까지의 쓰기 보호 상태와 영구 쓰기 보호 상태를 지원할 수 있다

- **분류:** 기능 · 허용 · EARS 선택 기능
- **근거:** 두 상태는 되돌리기 어려워 구현이 제공 여부를 고른다
- **검증:** 검사: 호스트 소프트웨어가 NWPC 비트 2:1이 00b인 장치에서도 비트 0의 쓰기 보호를 사용한다
- **출처:** S5.15.2.2-52

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.NWPC_WP` | `Impl.WpUntilPC and Impl.WpPermanent` 허용 | 증명됨 |

### NVME-IDC-046 쓰기 보호 미지원 때의 선택 비트

**Where** `IDC.NWPC_WP`가 0인 경우, 컨트롤러는 `IDC.NWPC_UntilPC`와 `IDC.NWPC_Permanent`를 모두 0으로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 기본 상태를 지원하지 않는 장치가 선택 상태를 지원한다고 표시하면 호스트가 잘못 설정한다
- **검증:** 시험: NWPC 비트 0이 0인 장치에서 비트 2:1이 00b이다
- **출처:** S5.15.2.2-53

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not IDC.NWPC_WP` | `not IDC.NWPC_UntilPC and not IDC.NWPC_Permanent` | 증명됨 |

### NVME-IDC-047 Compare and Write 원자 크기의 보고

컨트롤러는 `IDC.ACWU`로 Compare and Write를 지원하면 실제로 보장하는 원자 크기를 보고하고 지원하지 않으면 0h를 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 상시
- **근거:** 호스트는 이 크기까지만 비교와 쓰기가 한 번에 이루어진다고 믿는다
- **검증:** 시험: FUSES 비트 0이 1인 장치에서 ACWU 크기의 결합 명령이 두 호스트의 경쟁 속에서도 원자적이고 0인 장치에서는 바이트 533:532가 0h이다
- **출처:** S5.15.2.2-54, S5.15.2.2-55

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `IDC.ACWU == (Impl.AcwuBlocks if IDC.FUSES_CompareWrite else 0)` | 증명됨 |

### NVME-IDC-048 SGL 길이와 전송량의 일치

**Where** `IDC.SGLS_LargerLength`가 0인 경우, **When** 데이터나 별도 메타데이터를 SGL로 전송하는 명령을 제출하면, 호스트는 데이터 SGL의 길이를 전송할 데이터의 크기와, 메타데이터 SGL의 길이를 전송할 메타데이터의 크기와 같게 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 복합
- **근거:** 이 컨트롤러는 남는 길이를 처리하지 못한다
- **검증:** 시험: SGLS 비트 18이 0인 장치로 보낸 모든 명령에서 데이터 SGL 길이의 합은 블록 수로 계산한 데이터 전송량과 같고 메타데이터 SGL 길이의 합은 블록 수에 MS를 곱한 값과 같다
- **출처:** S5.15.2.2-56

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not IDC.SGLS_LargerLength and cmd.op != 'None' and cmd.Xfer != 'None' and cmd.PSDT in {'SGL','SGLMeta'}` | `SglCounted == RequestedBytes` | 조건부 증명 |
| C2 | `not IDC.SGLS_LargerLength and HasSepMeta and cmd.PSDT == 'SGLMeta'` | `MetaSglCounted == cmd.MetaXferLen` | 조건부 증명 |

### NVME-IDC-049 ANA 지원 때의 최대 네임스페이스 수

**Where** ANA 보고를 지원하는 경우, 컨트롤러는 `IDC.MNAN`을 1 이상 `IDC.NN` 이하로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 호스트는 이 값으로 ANA 로그를 담을 버퍼의 크기를 정한다
- **검증:** 시험: CMIC 비트 3이 1인 장치에서 바이트 543:540이 0이 아니고 바이트 519:516의 값을 넘지 않는다
- **출처:** S5.15.2.2-57

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.CMIC_ANA` | `1 <= IDC.MNAN and IDC.MNAN <= IDC.NN` | 증명됨 |

### NVME-IDC-050 서브시스템 이름의 제공

**Where** 규격 1.2.1 이상을 지원하는 경우, 컨트롤러는 길이가 1 이상인 NVM Subsystem NVMe Qualified Name을 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 호스트는 이 이름으로 여러 경로의 컨트롤러가 같은 서브시스템에 속하는지 안다
- **검증:** 시험: VS가 00010201h 이상인 장치에서 바이트 1023:768이 nqn으로 시작하고 널 문자로 끝나는 UTF-8 문자열이다
- **출처:** S5.15.2.2-58, X5.15.2.2-I

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `VS.Value >= 0x10201` | `IDC.SUBNQN_Length != 0` | 증명됨 |

### NVME-IDC-051 활성 전력 단위의 동반 보고

**Where** 전력 상태의 `PSD.APW`가 No Workload가 아닌 경우, 컨트롤러는 같은 전력 상태의 `PSD.APS`를 00b가 아닌 값으로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 단위가 없으면 호스트가 활성 전력을 와트로 바꿀 수 없다
- **검증:** 시험: 지원하는 모든 전력 상태에서 비트 178:176이 0이 아니면 비트 183:182도 0이 아니다
- **출처:** S5.15.2.2-59

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `PSD.APW != 'NoWorkload'` | `PSD.APS != 'NotReported'` | 증명됨 |

### NVME-IDC-053 상대 성능 순위의 범위

컨트롤러는 `PSD.RWL`과 `PSD.RWT`와 `PSD.RRL`과 `PSD.RRT`를 지원하는 전력 상태의 수보다 작은 값으로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 상시
- **근거:** 순위는 전력 상태끼리 비교한 값이어서 상태의 수보다 많은 단계가 있을 수 없다
- **검증:** 시험: 전력 상태가 5개인 장치에서 모든 디스크립터의 네 순위가 4 이하이다
- **출처:** S5.15.2.2-61, S5.15.2.2-62, S5.15.2.2-63, S5.15.2.2-64

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `PSD.RWL <= IDC.NPSS and PSD.RWT <= IDC.NPSS and PSD.RRL <= IDC.NPSS and PSD.RRT <= IDC.NPSS` | 증명됨 |

### NVME-IDC-054 NVM Set 번호와 개수의 상한

**Where** NVM Set을 지원하는 경우, 컨트롤러는 `IDC.NSETIDMAX`를 1 이상이며 NVM 서브시스템에 있는 어느 NVM Set의 번호보다도, NVM Set의 수보다도 작지 않은 값으로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 상한보다 큰 번호의 NVM Set은 호스트가 유효하지 않다고 보고 쓰지 않는다
- **검증:** 시험: CTRATT 비트 2가 1인 장치에서 바이트 339:338이 0이 아니고 NVM Set List의 모든 번호가 이 값 이하이다
- **출처:** X5.15.2.2-C

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.CTRATT_NvmSets` | `IDC.NSETIDMAX >= 1 and NVMSET.AnyId <= IDC.NSETIDMAX and Impl.NvmSetCount <= IDC.NSETIDMAX` | 증명됨 |

### NVME-IDC-055 동시에 처리하는 관리 명령의 권장 수

컨트롤러는 Abort 명령과 Asynchronous Event Request 명령을 각각 4개 이상 동시에 받도록 `IDC.ACL`과 `IDC.AERL`을 3 이상으로 보고하는 것이 권고된다

- **분류:** 성능 · 권고 · EARS 상시
- **근거:** 이벤트 유형마다 요청을 하나씩 걸어 두고 시간을 넘긴 여러 명령을 함께 중단할 수 있다. 두 필드는 0부터 세는 값이다
- **검증:** 시험: 바이트 258과 바이트 259의 값이 모두 3 이상이다
- **출처:** X5.15.2.2-D

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `IDC.ACL >= 3 and IDC.AERL >= 3` | 증명됨 |

### NVME-IDC-056 경고 온도 임계값의 권장값

컨트롤러는 `IDC.WCTEMP`를 0157h(343K)로 보고하는 것이 권고된다

- **분류:** 데이터 · 권고 · EARS 상시
- **근거:** 장치마다 같은 기준이면 플랫폼이 냉각 정책을 한 가지로 정할 수 있다
- **검증:** 시험: 바이트 267:266의 값이 0157h이거나 다른 값을 고른 근거가 제품 문서에 있다
- **출처:** X5.15.2.2-E

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `IDC.WCTEMP == 0x157` | 증명됨 |

### NVME-IDC-057 최대 큐 항목 크기의 권장값

컨트롤러는 `IDC.SQES_Max`를 6으로 보고하고 `IDC.CQES_Max`를 4로 보고하는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 상시
- **근거:** 표준 항목 크기인 64바이트와 16바이트이다. 고유한 확장을 구현한 컨트롤러만 더 큰 값을 사용한다
- **검증:** 시험: 바이트 512의 비트 7:4가 6이고 바이트 513의 비트 7:4가 4이다
- **출처:** X5.15.2.2-F

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `IDC.SQES_Max == 6 and IDC.CQES_Max == 4` | 증명됨 |

### NVME-IDC-058 정상 원자 쓰기 크기의 권장 하한

컨트롤러는 `IDC.AWUN`이 나타내는 크기를 128KiB 이상으로 보고하는 것이 권고된다

- **분류:** 성능 · 권고 · EARS 상시
- **근거:** 호스트가 큰 단위의 갱신을 별도의 기록 없이 한 번에 쓸 수 있다
- **검증:** 시험: 블록 크기가 4096바이트인 네임스페이스만 있는 장치에서 AWUN이 31 이상이다
- **출처:** X5.15.2.2-G

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `IDC.AWUN + 1 >= blocks(pow2(max(17 - IDNS.LBADS, 0)))` | 증명됨 |

### NVME-IDC-059 펌웨어 갱신 단위의 최소화

**Where** `IDC.FWUG`가 0(정보 없음)도 FFh(제한 없음)도 아닌 경우, 컨트롤러는 `IDC.FWUG`를 구현이 받을 수 있는 가장 작은 단위로 보고하는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 선택 기능
- **근거:** 단위가 작을수록 더 많은 호스트 소프트웨어의 이미지 조각을 받을 수 있다
- **검증:** 시험: 보고한 단위보다 작은 조각으로 보낸 이미지 다운로드가 실패한다
- **출처:** X5.15.2.2-H

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.FWUG != 0 and IDC.FWUG != 255` | `IDC.FWUG == Impl.FwUnitMin` | 증명됨 |

### NVME-IDC-060 경고 온도 아래로의 온도 유지

**Where** `IDC.WCTEMP`가 0이 아닌 경우, 호스트는 플랫폼이 유지하려는 온도인 `Host.TempTarget`을 `IDC.WCTEMP`보다 낮게 두는 것이 권고된다

- **분류:** 신뢰성 · 권고 · EARS 선택 기능
- **근거:** 임계값에 닿은 뒤에야 움직이면 과열이 되풀이되므로 평소의 냉각 목표를 임계값보다 낮게 잡는다
- **검증:** 검사: 플랫폼의 냉각 설정에서 장치의 목표 온도가 장치가 보고한 WCTEMP보다 낮다
- **출처:** S5.15.2.2-14

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.WCTEMP != 0` | `Host.TempTarget < IDC.WCTEMP` | 증명됨 |

### NVME-IDC-061 업체와 제품을 식별하는 필수 필드

컨트롤러는 `IDC.VID`와 `IDC.SSVID`로 PCI SIG가 컨트롤러 업체와 서브시스템 업체에 부여한 번호를, `IDC.SN`과 `IDC.MN`으로 업체가 NVM 서브시스템에 정한 일련번호와 모델 번호를 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 상시
- **근거:** 호스트와 관리 도구는 네 값으로 장치를 가려내고 업체별 처리를 고른다
- **검증:** 시험: 바이트 3:0의 두 번호가 업체에 부여된 번호와 같고 바이트 63:4의 두 문자열이 제품 라벨의 일련번호와 모델 번호와 같다
- **출처:** X5.15.2.2-I

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `IDC.VID == Mfr.VendorId and IDC.SSVID == Mfr.SubsysVendorId and IDC.SN == Subsys.SerialNumber and IDC.MN == Subsys.ModelNumber` | 증명됨 |

### NVME-IDC-062 PCI 레지스터와 같은 업체 번호

**Where** NVMe over PCIe 구현인 경우, 컨트롤러는 `IDC.VID`를 `PCI.VID`와, `IDC.SSVID`를 `PCI.SSVID`와 같은 값으로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 두 곳의 번호가 다르면 드라이버와 관리 도구가 같은 장치를 다른 업체의 것으로 본다
- **검증:** 시험: 바이트 1:0과 3:2가 PCI 구성 공간 00h와 2Ch의 16비트 값과 각각 같다
- **출처:** X5.15.2.2-I

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.Transport == 'PCIe'` | `IDC.VID == PCI.VID and IDC.SSVID == PCI.SSVID` | 증명됨 |

### NVME-IDC-063 컨트롤러 번호의 고유성

**Where** NVM 서브시스템에 컨트롤러가 둘 이상 있는 경우, 컨트롤러는 `IDC.CNTLID`로 NVM 서브시스템의 다른 어느 컨트롤러와도 다른 번호를 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 네임스페이스 연결과 예약 보고는 이 번호 하나로 컨트롤러를 가리킨다
- **검증:** 시험: NVM 서브시스템의 모든 컨트롤러에서 읽은 바이트 79:78이 서로 다르다
- **출처:** X5.15.2.2-I

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Subsys.OtherCtrls >= 1` | `IDC.CNTLID != Peer.CNTLID` | 증명됨 |

### NVME-IDC-064 실행 중인 펌웨어 리비전의 보고

컨트롤러는 `Idfy.FR`로 실행 중인 펌웨어의 리비전 문자열인 `Fw.ActiveRev`를 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 상시
- **근거:** 호스트는 펌웨어를 활성화한 뒤 이 값으로 갱신이 끝났는지 확인한다
- **검증:** 시험: 새 이미지를 활성화한 앞뒤로 읽은 바이트 71:64가 로그 03h에서 활성 슬롯의 리비전과 매번 같다
- **출처:** X5.15.2.2-I

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `Idfy.FR == Fw.ActiveRev` | 증명됨 |

### NVME-IDC-065 지원한다고 표시한 선택 명령의 처리

**While** `CssHides`에 해당하지 않는 동안, **When** Administrative 컨트롤러가 받은 `GetLbaStatus`를 제외하고 OACS나 ONCS의 지원 비트가 1인 `OptCmd` 명령을 처리하면, 컨트롤러는 명령을 `InvalidOpcode` 상태로 끝내지 않아야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 호스트는 두 필드의 비트만 보고 어떤 선택 명령을 쓸지 정한다
- **검증:** 시험: OACS 비트 9:0과 ONCS 비트 3:0과 7 가운데 1인 비트마다 대응하는 명령을 보내면 0h/01h로 끝나는 명령이 없다
- **출처:** X5.15.2.2-I, S5.15.2.2-11, S8.12-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `OptCmd and OptCmdBit and not CssHides and not (cmd.op == 'GetLbaStatus' and IDC.CNTRLTYPE == 'Admin')` | `cqe.status != 'InvalidOpcode'` | 조건부 증명 |

### NVME-IDC-066 지원하지 않는다고 표시한 선택 명령의 거부

**If** OACS나 ONCS의 지원 비트가 0인 `OptCmd` 명령을 받으면, 컨트롤러는 명령을 `InvalidOpcode` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 비트가 0인데 명령이 처리되면 두 필드가 구현의 실제 능력을 나타내지 못한다
- **검증:** 시험: OACS 비트 9:0과 ONCS 비트 3:0과 7 가운데 0인 비트마다 대응하는 명령을 보내면 모두 0h/01h로 끝난다
- **출처:** X5.15.2.2-I

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `OptCmd and not OptCmdBit` | `cqe.status`로 `InvalidOpcode` 보고 | 조건부 증명 |

### NVME-IDC-067 선택 비동기 이벤트의 지원 표시

컨트롤러는 OAES의 비트 8과 9와 11과 12와 13과 14를 차례로 네임스페이스 속성(Changed Namespace List 로그도 함께), 펌웨어 활성화, 비대칭 접근 변경, Predictable Latency 이벤트 로그, LBA 상태 정보, Endurance Group 이벤트 로그의 알림을 실제로 지원하면 1로 지원하지 않으면 0으로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 상시
- **근거:** 호스트는 1인 비트의 이벤트만 켜고 0인 비트의 변화는 스스로 조회한다
- **검증:** 시험: 여섯 비트마다 1이면 켠 이벤트가 해당 변화에서 도착하고 0이면 그 이벤트가 오지 않는다
- **출처:** X5.15.2.2-I

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `IDC.OAES_NsAttr == Impl.AE_NsAttr and IDC.OAES_FwActivation == Impl.AE_FwActivation and IDC.OAES_AnaChange == Impl.AE_AnaChange` | 증명됨 |
| C2 | 항상 | `IDC.OAES_PredLatEvent == Impl.AE_PredLatEvent and IDC.OAES_LbaStatusAlert == Impl.AE_LbaStatus and IDC.OAES_EndGroupEvent == Impl.AE_EndGroupEvent` | 증명됨 |

### NVME-IDC-068 컨트롤러 속성의 지원 표시

컨트롤러는 CTRATT의 비트 0부터 9까지를 차례로 128비트 Host Identifier, 비동작 전력 상태의 허용 모드, NVM Set, Read Recovery Level, NVM 서브시스템의 Endurance Group, Predictable Latency Mode, 트래픽 기반 Keep Alive, 네임스페이스 입도 보고, SQ Associations, UUID List를 실제로 지원하면 1로 지원하지 않으면 0으로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 상시
- **근거:** 호스트는 이 비트를 보고 기능에 딸린 명령과 필드를 쓸지 정한다
- **검증:** 시험: 1인 비트의 기능은 해당 절의 시험을 통과하고 0인 비트의 기능에 딸린 CNS와 기능 번호의 요청은 오류로 끝난다
- **출처:** X5.15.2.2-I

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `IDC.CTRATT_HostId128 == Impl.HostId128 and IDC.CTRATT_NOPPM == Impl.NopsPermissive and IDC.CTRATT_NvmSets == Impl.NvmSets and IDC.CTRATT_RRL == Impl.RRL and IDC.CTRATT_EndGroups == Impl.EgSupport` | 증명됨 |
| C2 | 항상 | `IDC.CTRATT_PLM == Impl.PLM and IDC.CTRATT_TBKAS == Impl.KaTraffic and IDC.CTRATT_NsGranularity == Impl.CnsGranularity and IDC.CTRATT_SqAssoc == Impl.SqAssoc and IDC.CTRATT_UuidList == Impl.CnsUuidList` | 증명됨 |

### NVME-IDC-069 로그 페이지 속성의 지원 표시

컨트롤러는 LPA의 비트 0부터 4까지를 차례로 네임스페이스별 SMART 로그, Commands Supported and Effects 로그, Get Log Page의 확장 길이와 오프셋, 두 Telemetry 로그와 그 알림, Persistent Event Log를 실제로 지원하면 1로 지원하지 않으면 0으로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 상시
- **근거:** 호스트는 이 비트를 보고 로그를 요청하고 오프셋으로 나누어 읽을지 정한다
- **검증:** 시험: 1인 비트의 로그와 확장 필드를 쓴 Get Log Page가 성공하고 0인 비트의 로그를 요청하면 1h/09h로 끝난다
- **출처:** X5.15.2.2-I

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `IDC.LPA_SmartPerNs == Impl.SmartPerNs and IDC.LPA_CmdEffects == Impl.LID_CmdEffects and IDC.LPA_Extended == Impl.LogExtended` | 증명됨 |
| C2 | 항상 | `IDC.LPA_Telemetry == Impl.LID_Telemetry and IDC.LPA_PersistentEvent == Impl.LID_PersistentEvent` | 증명됨 |

### NVME-IDC-070 선택 I/O 기능의 지원 표시

컨트롤러는 ONCS의 비트 4와 6을 Save와 Select 필드와 Timestamp 기능을, FUSES의 비트 0을 Compare and Write 결합 명령을, VWC의 비트 0을 휘발성 쓰기 캐시를 실제로 지원하면 1로 지원하지 않으면 0으로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 상시
- **근거:** 호스트는 이 비트를 보고 설정의 저장과 시각 설정과 결합 명령과 Flush를 쓸지 정한다
- **검증:** 시험: 네 비트 가운데 1인 비트의 기능은 요청이 처리되고 ONCS와 FUSES에서 0인 비트의 기능은 요청이 오류로 끝난다
- **출처:** X5.15.2.2-I

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `IDC.ONCS_Save == Impl.FeatSave and IDC.ONCS_Timestamp == FCAP.Timestamp_Supported and IDC.FUSES_CompareWrite == Impl.CompareWrite and IDC.VWC_Present == Impl.WriteCache` | 증명됨 |

### NVME-IDC-071 포맷과 보안 삭제의 적용 범위 표시

컨트롤러는 FNA의 비트 0과 1을 포맷과 보안 삭제가 실제로 NVM 서브시스템의 모든 네임스페이스에 적용되면 1로 아니면 0으로, 비트 2를 Cryptographic Erase를 실제로 지원하면 1로 아니면 0으로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 상시
- **근거:** 적용 범위를 잘못 알면 호스트가 다른 네임스페이스의 데이터를 모르고 지운다
- **검증:** 시험: 네임스페이스 두 개 가운데 하나만 지정한 포맷과 보안 삭제에서 다른 하나의 데이터가 지워지는지가 FNA 비트 0과 1과 각각 같다. 비트 2가 1이면 SES 010b인 포맷이 성공한다
- **출처:** X5.15.2.2-I

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `IDC.FNA_FormatAll == Impl.FmtAllNs and IDC.FNA_EraseAll == Impl.EraseAllNs and IDC.FNA_Crypto == Impl.FmtCrypto` | 증명됨 |

### NVME-IDC-072 전체 Flush 지원 표시의 정확성

**Where** `IDC.VWC_FlushAll`을 10b나 11b로 보고하는 경우, 컨트롤러는 NSID가 FFFFFFFFh인 Flush를 실제로 지원하면 11b로, 지원하지 않으면 10b로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 11b를 믿은 호스트가 명령 하나로 모든 네임스페이스의 캐시를 기록했다고 여긴다
- **검증:** 시험: NSID가 FFFFFFFFh인 Flush가 VWC 비트 2:1이 11b이면 0h/00h로 10b이면 0h/0Bh로 끝난다
- **출처:** X5.15.2.2-I

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.VWC_FlushAll == 'Supported'` | `Impl.FlushAll` | 증명됨 |
| C2 | `IDC.VWC_FlushAll == 'Unsupported'` | `not Impl.FlushAll` | 증명됨 |

### NVME-IDC-073 공급사 고유 명령 형식의 표시

컨트롤러는 `IDC.AVSCC_Standard`와 `IDC.NVSCC_Standard`를 공급사 고유 Admin 명령 전부와 공급사 고유 I/O 명령 전부가 Figure 107의 형식을 쓰면 각각 1로 아니면 0으로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 상시
- **근거:** 호스트의 일반 전달 경로는 이 비트가 1일 때만 전송 길이를 명령에서 읽어 낼 수 있다
- **검증:** 시험: AVSCC와 NVSCC의 비트 0이 1인 장치에서 모든 공급사 고유 명령의 실제 전송 길이가 CDW10의 NDT가 나타내는 크기와 같다
- **출처:** X5.15.2.2-I

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `IDC.AVSCC_Standard == Impl.VsAdminStandard and IDC.NVSCC_Standard == Impl.VsIoStandard` | 증명됨 |

### NVME-IDC-074 0부터 세는 지원 개수의 보고

컨트롤러는 `IDC.ACL`과 `IDC.AERL`과 `IDC.ELPE`와 `IDC.NPSS`로 동시에 처리하는 Abort 명령과 동시에 받아 두는 Asynchronous Event Request 명령과 저장하는 오류 로그 항목과 전력 상태의 실제 최대 개수에서 1을 뺀 값을 각각 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 상시
- **근거:** 실제보다 크게 보고하면 호스트가 보낸 명령이 거부되고 작게 보고하면 자원이 놀게 된다
- **검증:** 시험: AERL에 1을 더한 수까지의 Asynchronous Event Request가 받아들여지고 하나를 더 보내면 1h/05h로 끝난다. 오류 항목은 ELPE에 1을 더한 수까지 쌓이고 NPSS까지의 전력 상태는 설정된다
- **출처:** X5.15.2.2-I

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `IDC.ACL + 1 == Impl.AbortSlots and IDC.AERL + 1 == Impl.AerSlots and IDC.ELPE + 1 == Impl.ErrEntries and IDC.NPSS + 1 == Impl.PowerStates` | 증명됨 |

### NVME-IDC-075 펌웨어 갱신 능력의 보고

컨트롤러는 FRMW의 비트 3:1과 0과 4로 실제 펌웨어 슬롯의 수와 슬롯 1의 읽기 전용 여부와 리셋 없는 활성화의 지원 여부를 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 상시
- **근거:** 호스트는 이 값으로 이미지를 넣을 슬롯을 고르고 리셋이 필요한지 정한다
- **검증:** 시험: FRMW 비트 3:1의 수만큼 슬롯에 이미지를 커밋할 수 있고 비트 0이 1이면 슬롯 1의 커밋이 실패하며 비트 4가 1이면 CA 3h의 활성화가 리셋 없이 끝난다
- **출처:** X5.15.2.2-I

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `IDC.FRMW_Slots == Impl.FwSlots and IDC.FRMW_Slot1RO == Impl.FwSlot1RO and IDC.FRMW_NoReset == Impl.FwNoReset` | 증명됨 |

### NVME-IDC-076 펌웨어 갱신 단위의 정확성

**Where** `IDC.FWUG`를 0h가 아닌 값으로 보고하는 경우, 컨트롤러는 이미지 조각의 크기와 정렬에 제한이 없는 경우에만 FFh를 보고하고 FFh가 아닌 값은 실제로 요구하는 크기와 정렬 단위의 배수로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 호스트가 보고된 단위에 맞춰 보낸 조각이 거부되면 갱신을 마칠 수 없다
- **검증:** 시험: FWUG가 나타내는 크기와 정렬로 보낸 모든 조각이 성공하고 FFh이면 4바이트 조각도 성공한다
- **출처:** X5.15.2.2-I

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.FWUG == 255` | `Impl.FwAnyUnit` | 증명됨 |
| C2 | `IDC.FWUG != 0 and IDC.FWUG != 255` | `Impl.FwugFits and IDC.FWUG >= Impl.FwUnitMin` | 증명됨 |

### NVME-IDC-077 없음을 0h로 나타내는 한도의 보고

컨트롤러는 `IDC.MDTS`로 최대 데이터 전송 크기를 최소 메모리 페이지 크기(`CAP.MPSMIN`) 단위의 2의 거듭제곱으로 나타낸 지수를, `IDC.KAS`로 Keep Alive 타이머의 단위를 보고하되 전송 크기의 한계가 없으면 `IDC.MDTS`를, Keep Alive 기능이 없으면 `IDC.KAS`를 0h로 해야 한다

- **분류:** 데이터 · 필수 · EARS 상시
- **근거:** 0h를 잘못 쓰면 호스트가 너무 큰 전송을 보내거나 없는 타이머를 켠다
- **검증:** 시험: MDTS가 0이 아니면 그 크기의 Read가 성공하고 두 배 크기의 Read가 0h/02h로 끝난다. KAS가 0이면 Keep Alive Timer 기능의 설정이 오류로 끝난다
- **출처:** X5.15.2.2-I

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `IDC.MDTS == (Impl.XferExp if Impl.XferLimited else 0) and IDC.KAS == (Impl.KaUnit if Impl.KaSupport else 0)` | 증명됨 |

### NVME-IDC-078 네임스페이스와 큐의 한도 보고

컨트롤러는 `IDC.NN`으로 유효한 NSID의 실제 최댓값을, `IDC.SQES_Max`와 `IDC.CQES_Max`로 실제 최대 큐 항목 크기의 지수를, `IDC.RAB`로 권장하는 Arbitration Burst의 지수를 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 상시
- **근거:** 호스트는 이 한도로 네임스페이스를 찾고 큐와 중재를 설정한다
- **검증:** 시험: NN과 같은 NSID는 받아들여지고 NN보다 1 큰 NSID는 0h/0Bh로 끝난다. SQES 비트 7:4의 크기로 만든 제출 큐의 명령이 처리된다
- **출처:** X5.15.2.2-I

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `IDC.NN == Subsys.MaxNsid and IDC.SQES_Max == Impl.SqesMax and IDC.CQES_Max == Impl.CqesMax and IDC.RAB == Impl.RabExp` | 증명됨 |

### NVME-IDC-084 네임스페이스 최대 수의 보고

컨트롤러는 `IDC.MNAN`을 0h로 보고하면 NVM 서브시스템이 지원하는 네임스페이스의 최대 수를 `IDC.NN` 이하로 해야 하고, 0h가 아닌 값으로 보고하면 그 값이 최대 수와 같아야 한다

- **분류:** 데이터 · 필수 · EARS 상시
- **근거:** 호스트는 이 값으로 더 만들 수 있는 네임스페이스의 수를 계산한다
- **검증:** 시험: 네임스페이스를 더 만들 수 없을 때까지 만든 수가 MNAN과 같거나 MNAN이 0h이면 NN을 넘지 않는다
- **출처:** X5.15.2.2-I

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `implies(IDC.MNAN == 0, Subsys.MaxNsCount <= IDC.NN) and implies(IDC.MNAN != 0, IDC.MNAN == Subsys.MaxNsCount)` | 증명됨 |

### NVME-IDC-085 이전 개정판이 보고하는 개정판과 유형

**Where** `IDC.VER`이나 `IDC.CNTRLTYPE`을 0h가 아닌 값으로 보고하는 경우, 컨트롤러는 따르는 규격의 버전과 관계없이 0h가 아닌 필드마다 각각 `VS.Value`와 실제 유형인 `Impl.CtrlType`을 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 호스트가 틀린 개정판이나 유형을 믿으면 지원하지 않는 기능을 쓰려고 한다
- **검증:** 시험: VS가 00010100h인 장치에서 바이트 83:80이 0이 아니면 VS와 같다. VS가 00010300h인 장치에서 바이트 111이 0h가 아니면 장치 설명서의 유형과 같다
- **출처:** X5.15.2.2-I

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.VER != 0` | `IDC.VER == VS.Value` | 증명됨 |
| C2 | `IDC.CNTRLTYPE != 'NotReported'` | `IDC.CNTRLTYPE == Impl.CtrlType` | 증명됨 |

### NVME-IDC-079 동시 처리 명령 수의 보고

**Where** 컨트롤러가 MAXCMD 필드를 쓰는 경우, 컨트롤러는 `IDC.MAXCMD`로 큐 하나에서 한꺼번에 처리하는 명령의 실제 최대 수를 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 호스트는 이 수로 완료 큐의 크기와 한 번에 보내는 명령의 수를 정한다
- **검증:** 시험: 큐 하나에 MAXCMD만큼 보낸 명령이 모두 처리 중인 상태가 관찰된다
- **출처:** X5.15.2.2-I

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.UsesMaxcmd` | `IDC.MAXCMD == Impl.QueueCmds` | 증명됨 |

### NVME-IDC-080 컨트롤러 공통 원자 쓰기 크기의 보고

컨트롤러는 `IDC.AWUN`으로 정상 동작 중에, `IDC.AWUPF`로 전원 차단이나 오류 중에 모든 네임스페이스와 지원하는 모든 형식에서 실제로 보장하는 원자 쓰기 크기를 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 상시
- **근거:** 호스트는 이 크기까지의 쓰기가 나뉘지 않는다고 믿고 갱신 기록을 생략한다
- **검증:** 시험: 지원하는 형식마다 AWUN 크기의 쓰기를 동시에 보내고 AWUPF 크기의 쓰기 중에 전원을 끊어도 두 쓰기가 섞인 데이터가 읽히지 않는다
- **출처:** X5.15.2.2-I

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `IDC.AWUN == Impl.AwunBlocks and IDC.AWUPF == Impl.AwupfBlocks` | 증명됨 |

### NVME-IDC-081 지연 시간과 온도 임계값의 보고

**Where** `IDC.RTD3R`이나 `IDC.RTD3E`나 `IDC.WCTEMP`나 `IDC.CCTEMP`를 0h가 아닌 값으로 보고하는 경우, 컨트롤러는 0h가 아닌 필드마다 각각 RTD3 재개 시간과 RTD3 진입 시간과 경고 온도와 위험 온도의 실제 값을 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 호스트가 셧다운을 기다리는 시간과 냉각 시점을 이 값으로 정하므로 사실과 다른 값은 보고하지 않은 것보다 나쁘다
- **검증:** 시험: RTD3R과 RTD3E가 0이 아니면 재개와 진입에 걸린 시간 20회의 평균이 각각 그 값 이하이다. 온도가 WCTEMP에 이르면 SMART 로그의 경고 온도 시간이 늘기 시작한다
- **출처:** X5.15.2.2-I

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.RTD3R != 0` | `IDC.RTD3R == Impl.Rtd3Resume` | 증명됨 |
| C2 | `IDC.RTD3E != 0` | `IDC.RTD3E == Impl.Rtd3Enter` | 증명됨 |
| C3 | `IDC.WCTEMP != 0` | `IDC.WCTEMP == Impl.WarnTemp` | 증명됨 |
| C4 | `IDC.CCTEMP != 0` | `IDC.CCTEMP == Impl.CritTemp` | 증명됨 |

### NVME-IDC-082 전력 상태 0의 디스크립터

**Where** 대상 전력 상태의 번호인 `PSD.Index`가 0인 경우, 컨트롤러는 디스크립터(PSD0)에 I/O 명령을 처리하지 않는 상태인지를 실제와 같게 보고하고, 최대 전력과 유휴 전력과 활성 전력과 최대 진입 지연과 최대 이탈 지연은 0h로 두거나 실제 값으로 보고하며, 유휴 전력이나 활성 전력을 보고하면 그 단위를 01b나 10b로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 전력 상태 0은 모든 컨트롤러에 있고 호스트가 다른 상태를 고를 때 비교하는 기준이 된다
- **검증:** 시험: 바이트 2079:2048의 MP가 0이 아니면 전력 상태 0에서 잰 평균 전력이 그 값 이하이고 NOPS가 0이면 I/O 명령이 처리된다
- **출처:** X5.15.2.2-I

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `PSD.Index == 0` | `PSD.NOPS == Impl.Ps0Nops` | 증명됨 |
| C2 | `PSD.Index == 0 and PSD.MaxPower != 0` | `PSD.MaxPower == Impl.Ps0MaxPower` | 증명됨 |
| C3 | `PSD.Index == 0 and PSD.IDLP != 0` | `PSD.IDLP == Impl.Ps0Idle and PSD.IPS in {'W0001','W01'}` | 증명됨 |
| C4 | `PSD.Index == 0 and PSD.ACTP != 0` | `PSD.ACTP == Impl.Ps0Active and PSD.APS in {'W0001','W01'}` | 증명됨 |
| C5 | `PSD.Index == 0 and PSD.ENLAT != 0` | `PSD.ENLAT == Impl.Ps0EnterMax` | 증명됨 |
| C6 | `PSD.Index == 0 and PSD.EXLAT != 0` | `PSD.EXLAT == Impl.Ps0ExitMax` | 증명됨 |

### NVME-IDC-083 자체 시험의 동시 수행 범위

컨트롤러는 DSTO 비트 0인 `IDC.DSTO_One`을 NVM 서브시스템이 한 번에 자체 시험 하나만 수행할 수 있으면 1로, 컨트롤러마다 하나씩 수행할 수 있으면 0으로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 상시
- **근거:** 호스트는 이 값으로 다른 컨트롤러의 시험을 기다려야 하는지 정한다
- **검증:** 시험: 한 컨트롤러에서 긴 시험이 진행 중일 때 다른 컨트롤러로 보낸 STC 1h가 비트 0이 1이면 1h/1Dh로 0이면 0h/00h로 끝난다
- **출처:** X5.8-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `IDC.DSTO_One == Impl.StOnePerSubsys` | 증명됨 |

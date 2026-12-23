<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# NVME-WPR 네임스페이스 쓰기 보호

네임스페이스 쓰기 보호 상태의 전이와 유지, 그리고 보호된 네임스페이스를 향한 명령의 처리를 정합니다 (8.19). 상태 변경 명령의 접수 조건은 5.21.1.29절의 요구사항이 다룹니다.

상태: active · 요구사항 18개 · 계약이 있는 요구사항 18개

## 요구사항

### NVME-WPR-001 쓰기 보호 지원 수준 보고

컨트롤러는 `IDC.NWPC_WP`, `IDC.NWPC_UntilPC`, `IDC.NWPC_Permanent`를 구현이 지원하는 쓰기 보호 상태와 같은 값으로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 상시
- **근거:** 호스트가 요청할 수 있는 보호 상태를 이 필드로 판단한다
- **검증:** 시험: NWPC의 비트 0, 1, 2가 1인 상태는 설정에 성공하고 0인 상태는 설정이 실패한다
- **출처:** S8.19.1-01, X5.15.2.2-I

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `IDC.NWPC_WP == Impl.WP and IDC.NWPC_UntilPC == Impl.WpUntilPC and IDC.NWPC_Permanent == Impl.WpPermanent` | 증명됨 |

### NVME-WPR-002 쓰기 보호 설정 기능 지원

**Where** 컨트롤러가 네임스페이스 쓰기 보호를 지원하는 경우, 컨트롤러는 기능 84h(Namespace Write Protection Config)를 지원해야 한다

- **분류:** 인터페이스 · 필수 · EARS 선택 기능
- **근거:** 이 기능이 보호 상태를 바꾸고 읽는 유일한 수단이다
- **검증:** 시험: NWPC 비트 0이 1인 장치에서 연결된 네임스페이스를 지정한 Get Features(84h)가 성공하고 현재 상태를 돌려준다
- **출처:** S8.19.1-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.WP` | `FCAP.NsWriteProtect_Supported` | 증명됨 |

### NVME-WPR-004 새 네임스페이스의 보호 상태

**When** 네임스페이스 생성이 성공하면, 컨트롤러는 새 네임스페이스의 `NS.WPS`를 보호 안 함 상태로 두어야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 같은 번호를 쓰던 이전 네임스페이스의 상태가 이어지면 새 네임스페이스에 쓸 수 없다
- **검증:** 시험: 생성 직후 연결한 네임스페이스에 대해 Get Features(84h)가 000b를 돌려주고 Write가 성공한다
- **출처:** X8.19-D

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `NsCreated` | `NS.WPS == 'None'` | 조건부 증명 |

### NVME-WPR-005 명령에 의한 보호 상태 전이

**While** `NS.WPS`가 보호 안 함이거나 쓰기 보호인 상태에서, **When** 쓰기 보호 상태를 지정한 `SetFeatures` 명령이 대상 네임스페이스에 적용되어(`SetReachesNs`) 성공하면, 컨트롤러는 `NS.WPS`를 명령이 지정한 `cmd.WPS`로 바꾸어야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 두 상태에서는 상태 기계 그림의 모든 전이가 이 명령으로 일어난다
- **검증:** 시험: 000b와 001b 각각에서 네 가지 값을 설정하고 Get Features(84h)로 읽으면 설정한 값과 같다
- **출처:** X8.19-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SetsWps and Done and SetReachesNs and pre(NS.WPS) in {'None','Protected'}` | `NS.WPS == cmd.WPS` | 조건부 증명 |

### NVME-WPR-019 쓰기 보호 상태가 바뀌는 때

**When** 쓰기 보호 상태를 지정한 `SetFeatures`도 아니고 네임스페이스 생성도 아니며 전원 주기도 일어나지 않은 단계이면, 컨트롤러는 `NS.WPS`를 그대로 유지해야 한다

- **분류:** 안전 · 필수 · EARS 이벤트
- **근거:** 호스트가 요청하지 않은 상태 변화는 보호를 풀거나 쓰기를 막는다
- **검증:** 시험: 쓰기 보호한 네임스페이스에 Set Features를 뺀 모든 Admin 명령과 Controller Reset을 준 뒤 읽은 WPS가 처음과 같다
- **출처:** X8.19-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not SetsWps and not NsCreated and not Power.Cycle` | `stable(NS.WPS)` | 조건부 증명 |

### NVME-WPR-006 명령으로 벗어날 수 없는 보호 상태

**While** `NS.WPS`가 전원 주기까지의 보호이거나 영구 보호인 상태에서, **When** 쓰기 보호 상태를 지정한 `SetFeatures` 명령을 처리하면, 컨트롤러는 `NS.WPS`를 그대로 유지해야 한다

- **분류:** 보안 · 필수 · EARS 복합
- **근거:** 상태 기계 그림에는 두 상태에서 명령으로 나가는 전이가 없다
- **검증:** 시험: 010b와 011b 각각에서 000b와 001b를 설정하는 명령을 보낸 뒤에도 Get Features(84h)가 원래 값을 돌려준다
- **출처:** X8.19-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SetsWps and pre(NS.WPS) in {'UntilPowerCycle','Permanent'}` | `stable(NS.WPS)` | 조건부 증명 |

### NVME-WPR-007 전원 주기에 의한 보호 해제

**While** `NS.WPS`가 전원 주기까지의 보호인 상태에서, **When** 전원 주기가 일어나면, 컨트롤러는 `NS.WPS`를 보호 안 함 상태로 바꾸어야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 이 상태의 정의가 다음 전원 주기까지만 보호하는 것이다
- **검증:** 시험: 010b를 설정하고 전원을 껐다 켜면 Get Features(84h)가 000b를 돌려주고 Write가 성공한다
- **출처:** X8.19-C, X8.19-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Power.Cycle and pre(NS.WPS) == 'UntilPowerCycle'` | `NS.WPS == 'None'` | 조건부 증명 |

### NVME-WPR-008 리셋과 전원 주기를 거친 보호 상태 유지

**When** Controller Level Reset이나 전원 주기가 일어나면, 컨트롤러는 전원 주기까지의 보호가 전원 주기로 풀리는 경우가 아닌 한 `NS.WPS`를 그대로 유지해야 한다

- **분류:** 신뢰성 · 필수 · EARS 이벤트
- **근거:** 리셋으로 보호가 풀리면 쓰기 보호를 쉽게 우회할 수 있다
- **검증:** 시험: 001b와 011b는 네 가지 리셋과 전원 주기 뒤에도 값이 같고, 010b는 전원 주기가 아닌 네 가지 리셋 뒤에 값이 같다
- **출처:** X8.19-C

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `(AnyReset or Power.Cycle) and not (Power.Cycle and pre(NS.WPS) == 'UntilPowerCycle')` | `stable(NS.WPS)` | 조건부 증명 |

### NVME-WPR-009 쓰기 보호에 따른 SMART 읽기 전용 경고 금지

**If** 매체가 읽기 전용이 된 원인이 네임스페이스 쓰기 보호 상태의 변화뿐이면, 컨트롤러는 SMART 로그의 Critical Warning 비트 3을 0으로 두어야 한다

- **분류:** 데이터 · 필수 · EARS 이상 상황
- **근거:** 이 비트는 매체 고장을 알리는 것이어서 호스트가 정상 장치를 교체하게 된다
- **검증:** 시험: 모든 네임스페이스를 001b로 바꾸고, 010b인 네임스페이스를 전원 주기로 푸는 동안 로그 02h 바이트 0의 비트 3이 계속 0이다
- **출처:** S8.19.1-03, S5.14.1.2-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Media.RoCause == 'WriteProtection'` | `not LOG.Smart_ReadOnly` | 증명됨 |

### NVME-WPR-010 모든 컨트롤러에서의 쓰기 보호 적용

**While** 네임스페이스가 쓰기 보호된 동안, **When** 그 네임스페이스를 지정했는지와 관계없이 어떤 명령이든 처리하면, 컨트롤러는 자신의 `IDC.NWPC_WP` 값과 관계없이 그 네임스페이스의 매체에 저장된 데이터를 바꾸지 않아야 한다

- **분류:** 보안 · 필수 · EARS 복합
- **근거:** 보호 상태는 NVM 서브시스템이 공유하므로 한 컨트롤러라도 적용하지 않으면 보호가 깨진다
- **검증:** 시험: 한 컨트롤러에서 보호를 설정한 공유 네임스페이스에 연결된 다른 모든 컨트롤러로 Write를 보내면 모두 0h/20h로 끝나고 데이터가 바뀌지 않는다
- **출처:** S8.19.1-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op != 'None' and WpProtected` | `not NS.DataChanged` | 증명됨 |

### NVME-WPR-011 보호된 네임스페이스에 허용되지 않은 명령 중단

**If** 쓰기 보호된 네임스페이스를 NSID로 지정한 명령이 Figure 494의 허용 목록에 없으면, 컨트롤러는 명령을 `NsWriteProtected` 상태로 중단해야 한다

- **분류:** 보안 · 필수 · EARS 이상 상황
- **근거:** 목록에 없는 명령은 데이터를 바꾸거나 네임스페이스 자체를 바꾼다
- **검증:** 시험: 001b인 네임스페이스에 Write, Write Zeroes, Write Uncorrectable, Format NVM, Namespace Management 삭제, Get LBA Status를 보내면 모두 0h/20h로 끝난다
- **출처:** S8.19.1.1-04, S5.20.1-02, X5.20.1-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `NamesNs and WpProtected and not WpListed` | `cqe.status`로 `NsWriteProtected` 보고 | 조건부 증명 |

### NVME-WPR-012 다른 보호된 네임스페이스를 바꾸는 명령 중단

**If** NSID를 지정한 명령이 Figure 494의 허용 목록에 없고 실행하면 지정하지 않은 쓰기 보호된 네임스페이스가 바뀌게 되면, 컨트롤러는 명령을 `NsWriteProtected` 상태로 중단해야 한다

- **분류:** 보안 · 필수 · EARS 이상 상황
- **근거:** Format NVM처럼 한 네임스페이스를 지정해도 모든 네임스페이스에 적용되는 명령이 있다
- **검증:** 시험: FNA가 모든 네임스페이스에 적용됨을 나타내는 장치에서 네임스페이스 2만 보호하고 네임스페이스 1을 지정해 Format NVM을 보내면 0h/20h로 끝난다
- **출처:** S8.19.1.1-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op != 'None' and cmd.NsidKind != 'Zero' and cmd.HitsOtherWp and not WpListed` | `cqe.status`로 `NsWriteProtected` 보고 | 조건부 증명 |

### NVME-WPR-013 NSID 없이 보호된 네임스페이스를 바꾸는 명령 중단

**If** NSID를 지정하지 않은 명령이 Figure 494의 허용 목록에 없고 실행하면 쓰기 보호된 네임스페이스가 바뀌게 되면, 컨트롤러는 명령을 `NsWriteProtected` 상태로 중단해야 한다

- **분류:** 보안 · 필수 · EARS 이상 상황
- **근거:** `Sanitize`처럼 NVM 서브시스템 전체에 적용되는 명령이 보호를 우회하지 못하게 한다
- **검증:** 시험: 네임스페이스 하나가 001b인 상태에서 보낸 Sanitize 명령이 0h/20h로 끝나고 Sanitize 작업이 시작되지 않는다
- **출처:** S8.19.1.1-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op != 'None' and cmd.NsidKind == 'Zero' and cmd.HitsOtherWp and not WpListed` | `cqe.status`로 `NsWriteProtected` 보고 | 조건부 증명 |

### NVME-WPR-014 허용된 명령의 매체 변경 시도 거부

**If** 쓰기 보호된 네임스페이스를 지정한 `DirSend`, `SecReceive`, `SecSend`, `SetFeatures`, `DSM` 또는 공급사 고유 명령이 그 네임스페이스의 매체를 바꾸려고 하면, 컨트롤러는 명령을 `NsWriteProtected` 상태로 중단해야 한다

- **분류:** 보안 · 필수 · EARS 이상 상황
- **근거:** 이 명령들은 매체를 바꾸지 않는 동작에 한해서만 허용된다
- **검증:** 시험: 001b인 네임스페이스에 Deallocate 비트가 1인 Dataset Management를 보내면 0h/20h로 끝나고 비트가 0인 명령은 성공한다
- **출처:** S8.19.1.1-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `NamesNs and WpProtected and WpConditional and cmd.WritesMedia` | `cqe.status`로 `NsWriteProtected` 보고 | 조건부 증명 |

### NVME-WPR-015 보호된 네임스페이스의 Flush

**When** 쓰기 보호된 네임스페이스를 지정한 `Flush` 명령을 처리하면, 컨트롤러는 매체에 아무것도 기록하지 않고 쓰기 보호를 이유로 실패시키지 않으며 성공으로 완료해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 캐시 데이터는 보호 상태로 바뀔 때 이미 기록되었으므로 할 일이 없다
- **검증:** 시험: 캐시에 데이터가 있는 상태에서 001b로 바꾼 뒤 보낸 Flush가 0h/00h로 끝나고 매체 쓰기가 일어나지 않는다
- **출처:** S8.19.1.1-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'Flush' and NamesNs and WpProtected` | `cqe.status != 'NsWriteProtected' and Flush.Written == 0` | 조건부 증명 |

### NVME-WPR-016 보호된 네임스페이스의 스트림 자원 할당 거부

**If** 쓰기 보호된 네임스페이스를 지정한 `DirReceive` 명령이 스트림 자원을 할당하려고 하면, 컨트롤러는 명령을 `NsWriteProtected` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 쓰기를 할 수 없는 네임스페이스에 스트림 자원을 묶어 두면 다른 네임스페이스가 쓰지 못한다
- **검증:** 시험: 001b인 네임스페이스에 지시어 종류 01h와 동작 03h인 Directive Receive를 보내면 0h/20h로 끝난다
- **출처:** S8.19.1.1-03, S5.9.1-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `NamesNs and WpProtected and AllocatesStreams` | `cqe.status`로 `NsWriteProtected` 보고 | 조건부 증명 |

### NVME-WPR-017 허용된 명령의 처리

**When** 쓰기 보호된 네임스페이스를 지정한 Figure 494의 명령 중 `Flush`를 뺀 명령이 매체를 바꾸거나 스트림 자원을 할당하려는 것이 아니면, 컨트롤러는 쓰기 보호를 이유로 명령을 중단하지 않아야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 보호된 네임스페이스도 읽기와 예약과 관리는 계속할 수 있어야 한다
- **검증:** 시험: 001b인 네임스페이스에 Read, Compare, Verify, 예약 명령 네 가지, Identify, Device Self-test, Namespace Attachment를 보내면 0h/20h로 끝나는 명령이 없다
- **출처:** X8.19.1.1-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `NamesNs and WpProtected and WpListed and cmd.op != 'Flush' and not (WpConditional and cmd.WritesMedia) and not AllocatesStreams` | `cqe.status != 'NsWriteProtected'` | 조건부 증명 |

### NVME-WPR-018 보호된 네임스페이스의 캐시

**While** 네임스페이스가 쓰기 보호된 동안, 컨트롤러는 휘발성 쓰기 캐시에만 있는 그 네임스페이스의 블록이 없게 하고, 어떤 명령을 처리하든 그 네임스페이스의 블록에서 읽히는 데이터와 메타데이터를 바꾸지 않아야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 캐시에 남은 데이터가 있으면 NVME-IOC-050은 Flush가 그 데이터를 기록하라고 하고 NVME-WPR-015는 기록하지 말라고 하여 함께 지킬 수 없다
- **검증:** 시험: 캐시에 데이터가 있는 네임스페이스를 001b로 바꾼 뒤 Flush 없이 전원을 끊고 다시 켜서 읽은 모든 블록이 보호 전에 완료된 쓰기의 데이터와 같다
- **출처:** S8.19.1.1-02, S5.21.1.29-03, S8.19.1-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `NS.WPS != 'None'` | `VWC.NsDirty == 0` | 조건부 증명 |
| C2 | `cmd.op != 'None' and WpProtected` | `not Lba.Altered` | 조건부 증명 |

## 증명된 성질

| ID | 성질 | 식 | 판정 |
|---|---|---|---|
| NVME-WPR-P1 | 영구 쓰기 보호된 네임스페이스는 어떤 명령이나 리셋으로도 보호가 풀리지 않는다 | `implies(pre(NS.WPS) == 'Permanent' and not NsCreated, NS.WPS == 'Permanent')` | 증명됨 (1단계 귀납) |

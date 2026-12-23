<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# NVME-PWR 전력 관리

전력 상태의 보고와 선택, 비동작 전력 상태에서의 동작, 자율 전력 상태 전환, 호스트 제어 열 관리를 정합니다 (8.4).

상태: active · 요구사항 33개 · 계약이 있는 요구사항 33개

## 요구사항

### NVME-PWR-001 지원하는 전력 상태의 최대 개수

컨트롤러는 전력 상태를 최대 32개(`IDC.NPSS`가 31)까지 지원할 수 있다

- **분류:** 기능 · 허용 · EARS 상시
- **근거:** 전력 상태를 하나만 둘지 여러 단계로 나눌지는 구현이 정한다
- **검증:** 시험: NPSS가 31인 장치에서 전력 상태 0~31로의 전환이 모두 성공한다
- **출처:** S8.4-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `IDC.NPSS == 31` 허용 | 증명됨 |

### NVME-PWR-027 전력 상태의 최대 전력 순서

**Where** 번호가 하나 더 큰 전력 상태를 지원하는 경우, 컨트롤러는 다음 번호 전력 상태의 최대 전력을 이 전력 상태의 최대 전력 이하로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 번호 순서가 최대 전력의 순서와 같아야 호스트가 슬롯 한도에 맞는 가장 작은 번호를 고를 수 있고 전력 상태 0이 장치의 최대 전력을 나타낸다
- **검증:** 시험: 디스크립터 0부터 NPSS까지의 MP를 와트로 바꾼 값이 줄어들거나 같은 순서로 이어진다
- **출처:** X8.4-C

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `PSD.Index < IDC.NPSS` | `PSD.NextMaxPower <= PSD.MaxPower` | 증명됨 |

### NVME-PWR-002 짧은 작업 부하의 활성 전력 측정 구간

**If** 활성 전력을 재는 작업 부하가 10초보다 빨리 끝나면, 컨트롤러는 작업 부하가 실행된 시간 전체의 평균으로 활성 전력을 정하는 것이 권고된다

- **분류:** 데이터 · 권고 · EARS 이상 상황
- **근거:** 끝난 뒤의 유휴 시간까지 평균에 넣으면 활성 전력이 실제보다 작게 보고된다
- **검증:** 검사: 작업 부하가 6초에 끝난 측정 기록에서 평균을 낸 구간이 첫 명령 제출부터 마지막 명령 완료까지의 6초이다
- **출처:** S8.4-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `PSD.ACTP != 0 and PSD.ActpWorkloadTime < ms(10000)` | `PSD.ActpWindow == PSD.ActpWorkloadTime` | 증명됨 |

### NVME-PWR-003 활성 전력의 평균 구간

**If** 전력 상태의 활성 전력을 보고하고 그 전력을 재는 작업 부하가 10초 이상 걸리면, 컨트롤러는 10초 구간의 평균 전력 가운데 가장 큰 값으로 활성 전력을 정해야 한다

- **분류:** 데이터 · 필수 · EARS 이상 상황
- **근거:** 구간의 길이가 같아야 호스트가 장치와 상태 사이의 활성 전력을 비교할 수 있다
- **검증:** 검사: 측정 기록에서 10초 이동 평균의 최댓값을 ACTP의 단위로 바꾼 값이 보고한 ACTP와 같다
- **출처:** X8.4-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `PSD.ACTP != 0 and PSD.ActpWorkloadTime >= ms(10000)` | `PSD.ActpWindow == ms(10000) and PSD.ACTP >= PSD.WindowActp` | 증명됨 |

### NVME-PWR-004 비동작 전력 상태의 활성 전력 필드

**Where** 전력 상태의 `PSD.NOPS`가 1인 경우, 컨트롤러는 같은 전력 상태의 Active Power Scale과 Active Power Workload와 Active Power 필드를 모두 0h로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 비동작 상태에서는 I/O 명령을 처리하지 않으므로 활성 전력이 없다
- **검증:** 시험: NOPS가 1인 모든 전력 상태 디스크립터에서 세 필드가 모두 0h이다
- **출처:** S8.4-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `PSD.NOPS` | `PSD.APS == 'NotReported' and PSD.APW == 'NoWorkload' and PSD.ACTP == 0` | 증명됨 |

### NVME-PWR-005 진행 중인 전환을 기다리지 않는 새 전환

**While** 앞서 요청한 전력 상태 전환이 끝나지 않은 동안, 호스트는 새로운 전력 상태 전환을 요청하는 Set Features를 제출할 수 있다

- **분류:** 인터페이스 · 허용 · EARS 상태
- **근거:** 여러 전환을 이어서 요청하면 걸리는 시간은 각 전환 시간의 합을 넘지 않는다
- **검증:** 시험: 전력 상태 1과 3으로의 전환을 연달아 제출하면 두 명령이 모두 성공하고 마지막 상태가 3이다
- **출처:** S8.4-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `PWR.TransitionPending` | `SetsPower` 허용 | 증명됨 |

### NVME-PWR-031 전력 상태 전환 시간의 상한

**Where** 이전 전력 상태의 EXLAT와 새 전력 상태의 ENLAT가 모두 0h가 아닌 경우, **If** 전력 상태 전환이 시작된 뒤(앞선 전환이 끝나지 않았으면 그 전환이 끝난 뒤) 이전 상태의 EXLAT와 새 상태의 ENLAT를 더한 시간이 지나면, 컨트롤러는 그 전환을 마친 상태여야 한다

- **분류:** 성능 · 필수 · EARS 복합
- **근거:** 호스트는 두 지연의 합으로 전환에 드는 시간을 계산하여 절전에 들어갈지 정한다
- **검증:** 시험: 지연을 보고하는 모든 두 전력 상태의 조합에서 잰 전환 시간이 이전 상태의 EXLAT와 새 상태의 ENLAT의 합 이하이고 기다리지 않고 이어서 요청한 전환 세 번의 전체 시간이 세 합을 더한 값 이하이다
- **출처:** X8.4-E

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `PWR.OldEXLAT != 0 and PWR.NewENLAT != 0 and T.PowerMove >= PWR.OldEXLAT + PWR.NewENLAT` | `PWR.MoveDone` | 증명됨 |

### NVME-PWR-006 상대 성능 값의 배정

**When** 이웃한 전력 상태에 상대 성능 값(읽기와 쓰기의 처리량과 지연)을 배정하면, 컨트롤러는 네 값 모두에서 같은 값을 반복하거나 중간 값을 건너뛰거나 번호가 큰 상태에 더 작은 값을 줄 수 있다

- **분류:** 데이터 · 허용 · EARS 이벤트
- **근거:** 이 값은 전력 상태끼리의 성능 순서만 나타내며 전력 상태의 번호 순서와 관계가 없다
- **검증:** 검사: 시험 계획이 상대 성능 값이 반복되거나 건너뛰거나 줄어드는 디스크립터를 불합격으로 처리하지 않음을 확인한다
- **출처:** S8.4-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `PSD.Index < IDC.NPSS` | `PSD.NextRRT == PSD.RRT and PSD.NextRRL == PSD.RRL and PSD.NextRWT == PSD.RWT and PSD.NextRWL == PSD.RWL` 허용 | 증명됨 |
| C2 | `PSD.Index < IDC.NPSS` | `PSD.NextRRT > PSD.RRT + 1 and PSD.NextRRL > PSD.RRL + 1 and PSD.NextRWT > PSD.RWT + 1 and PSD.NextRWL > PSD.RWL + 1` 허용 | 증명됨 |
| C3 | `PSD.Index < IDC.NPSS` | `PSD.NextRRT < PSD.RRT and PSD.NextRRL < PSD.RRL and PSD.NextRWT < PSD.RWT and PSD.NextRWL < PSD.RWL` 허용 | 증명됨 |

### NVME-PWR-033 상대 성능 값이 나타내는 순서

**When** 지원하는 두 전력 상태(번호가 `IDC.NPSS` 이하인 `PSD.Index`와 임의로 고른 다른 상태)의 같은 특성에 상대 성능 값(`PSD.RRT`와 `PSD.OtherRRT` 등)을 보고하면, 컨트롤러는 네 가지 특성(읽기 처리량, 읽기 지연, 쓰기 처리량, 쓰기 지연)마다 두 값의 순서를 실제 성능의 순서와 같게(낮은 값은 더 좋은 성능, 같은 값은 같은 성능) 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 호스트는 이 값만 보고 필요한 성능에 맞는 전력 상태를 고른다
- **검증:** 시험: 지원하는 모든 두 전력 상태의 조합에서 RRT가 낮은 쪽의 읽기 처리량이 더 높고 RRL이 낮은 쪽의 읽기 지연이 더 짧으며 값이 같으면 잰 결과의 차이가 구현 문서가 밝힌 순위 구분 폭 이하이다. RWT와 RWL도 쓰기에서 같다
- **출처:** X8.4-F

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `PSD.Index <= IDC.NPSS and PSD.OtherRRT < PSD.RRT` | `Impl.OtherReadTput == 'Better'` | 증명됨 |
| C2 | `PSD.Index <= IDC.NPSS and PSD.OtherRRT > PSD.RRT` | `Impl.OtherReadTput == 'Worse'` | 증명됨 |
| C3 | `PSD.Index <= IDC.NPSS and PSD.OtherRRT == PSD.RRT` | `Impl.OtherReadTput == 'Same'` | 증명됨 |
| C4 | `PSD.Index <= IDC.NPSS and PSD.OtherRRL < PSD.RRL` | `Impl.OtherReadLatency == 'Better'` | 증명됨 |
| C5 | `PSD.Index <= IDC.NPSS and PSD.OtherRRL > PSD.RRL` | `Impl.OtherReadLatency == 'Worse'` | 증명됨 |
| C6 | `PSD.Index <= IDC.NPSS and PSD.OtherRRL == PSD.RRL` | `Impl.OtherReadLatency == 'Same'` | 증명됨 |
| C7 | `PSD.Index <= IDC.NPSS and PSD.OtherRWT < PSD.RWT` | `Impl.OtherWriteTput == 'Better'` | 증명됨 |
| C8 | `PSD.Index <= IDC.NPSS and PSD.OtherRWT > PSD.RWT` | `Impl.OtherWriteTput == 'Worse'` | 증명됨 |
| C9 | `PSD.Index <= IDC.NPSS and PSD.OtherRWT == PSD.RWT` | `Impl.OtherWriteTput == 'Same'` | 증명됨 |
| C10 | `PSD.Index <= IDC.NPSS and PSD.OtherRWL < PSD.RWL` | `Impl.OtherWriteLatency == 'Better'` | 증명됨 |
| C11 | `PSD.Index <= IDC.NPSS and PSD.OtherRWL > PSD.RWL` | `Impl.OtherWriteLatency == 'Worse'` | 증명됨 |
| C12 | `PSD.Index <= IDC.NPSS and PSD.OtherRWL == PSD.RWL` | `Impl.OtherWriteLatency == 'Same'` | 증명됨 |

### NVME-PWR-007 기본 전력 상태의 전력

컨트롤러는 기본 전력 상태로 최대 전력이 폼 팩터 규격의 가장 낮은 전력 값 이하인 상태를 골라야 한다

- **분류:** 성능 · 필수 · EARS 상시
- **근거:** 호스트가 전력 상태를 정하기 전에도 모든 슬롯에서 안전하게 동작해야 한다
- **검증:** 시험: 리셋 직후 Get Features로 읽은 전력 상태의 MP가 장치의 폼 팩터 규격이 정한 최저 전력 이하이다
- **출처:** S8.4-06

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `PSD.DefaultMaxPower <= Impl.FormFactorMinPower` | 증명됨 |

### NVME-PWR-008 리셋 뒤의 전력 상태

**Where** Power Management 기능의 값을 저장할 수 없는 경우, **When** Controller Level Reset이 일어나면, 컨트롤러는 현재 전력 상태를 기본 전력 상태로 되돌려야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** Figure 275가 이 기능의 현재 설정이 리셋을 넘어 유지되지 않는다고 표시한다
- **검증:** 시험: 기본 상태가 아닌 상태로 바꾸고 리셋하면 Select 000b와 001b로 읽은 PS가 같다
- **출처:** S5.21.1-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AnyReset` | `FCAP.PowerMgmt_Saveable or (FEAT.PowerMgmt_PS == PSD.DefaultIndex and PWR.NonOp == PSD.DefaultNOPS)` | 조건부 증명 |

### NVME-PWR-009 슬롯 전력 한도 안의 전력 상태 선택

**When** 전력 상태를 바꾸는 Set Features를 제출하면, 호스트는 최대 전력이 `PCI.SlotPowerLimit` 이하인 전력 상태를 골라야 한다

- **분류:** 안전 · 필수 · EARS 이벤트
- **근거:** 슬롯이 공급할 수 있는 전력을 넘으면 장치나 플랫폼이 손상되거나 전원이 끊긴다
- **검증:** 시험: CSPLV와 CSPLS가 10W를 나타내는 슬롯에서 드라이버가 고른 모든 전력 상태의 MP가 10W 이하이다
- **출처:** S8.4-07

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SetsPower` | `SF.PS_MaxPower <= PCI.SlotPowerLimit` | 조건부 증명 |

### NVME-PWR-010 정적 전력 관리의 전력 상태 선택

**Where** 호스트가 전력을 동적으로 관리하지 않는 경우, **When** 전력 상태를 바꾸는 Set Features를 제출하면, 호스트는 슬롯 전력 한도를 만족하는 전력 상태 가운데 번호가 가장 작은 상태를 고르는 것이 권고된다

- **분류:** 성능 · 권고 · EARS 복합
- **근거:** 번호가 작을수록 최대 전력이 크므로 한도 안에서 가장 높은 성능을 쓴다
- **검증:** 시험: 전력 상태의 MP가 25W와 18W와 10W이고 슬롯 한도가 20W이면 드라이버가 전력 상태 1을 설정한다
- **출처:** S8.4-08

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Host.StaticPower and SetsPower and PSD.Index <= IDC.NPSS and PSD.MaxPower <= PCI.SlotPowerLimit` | `SF.PS_MaxPower <= PCI.SlotPowerLimit and SF.PS <= PSD.Index` | 조건부 증명 |

### NVME-PWR-011 전력 상태의 최대 전력 준수

**While** 전력 상태가 바뀌지 않고, 동작 전력 상태에 있거나 비동작 상태에서 전력을 더 쓰는 처리가 없는 동안, 컨트롤러는 지속해서 쓰는 전력을 현재 전력 상태의 최대 전력 이하로 유지해야 한다

- **분류:** 성능 · 필수 · EARS 상태
- **근거:** 호스트는 이 값으로 플랫폼의 전력과 냉각 용량을 나눈다
- **검증:** 시험: 전력 상태마다 순차 쓰기 부하를 10분 주고 잰 지속 전력이 그 상태의 MP를 넘지 않는다
- **출처:** X8.4-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `stable(FEAT.PowerMgmt_PS) and stable(PWR.NonOp) and (not pre(PWR.NonOp) or PWR.Serving == 'None')` | `PWR.Consumed <= PWR.CurMaxPower` | 조건부 증명 |

### NVME-PWR-029 동적 전력 할당의 전력 한도

**Where** PCI Express의 Dynamic Power Allocation 기능을 구현한 경우, **While** Substate Control Enable 비트가 1인 동안, 컨트롤러는 NVM 서브시스템이 쓰는 전력을 현재 DPA 하위 상태가 정한 최대 전력 이하로 유지해야 한다

- **분류:** 성능 · 필수 · EARS 복합
- **근거:** 플랫폼이 PCI Express 쪽에서 정한 전력 예산을 NVMe 전력 상태의 설정이 늘릴 수 없다
- **검증:** 시험: 최대 전력이 25W인 전력 상태에서 15W의 DPA 하위 상태를 켜고 잰 지속 전력이 15W를 넘지 않고 10W의 전력 상태로 바꾸면 10W를 넘지 않는다
- **출처:** X8.4-D

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `PCI.DpaEnabled` | `PWR.Consumed <= PCI.DpaMaxPower` | 조건부 증명 |

### NVME-PWR-012 비동작 상태 전환 전의 I/O 완료 대기

**While** 완료되지 않은 I/O 명령이 있는 동안, 호스트는 비동작 전력 상태로 바꾸는 Set Features를 제출하지 않는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 상태
- **근거:** 비동작 상태에서는 I/O 명령을 처리하지 않으므로 컨트롤러가 예상과 다른 전력 상태에 있게 될 수 있다
- **검증:** 시험: 드라이버가 절전에 들어갈 때 마지막 I/O 완료가 비동작 상태 전환 명령의 제출보다 앞선다
- **출처:** S8.4.1-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Host.IoOutstanding > 0` | `not (SetsPower and SF.PS_NonOp)` | 조건부 증명 |

### NVME-PWR-013 비동작 상태 전환 중의 I/O 제출 중지

**While** 비동작 전력 상태로 바꾸는 Set Features가 완료되지 않은 동안, 호스트는 새 I/O 명령을 제출하지 않는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 상태
- **근거:** 전환과 I/O가 겹치면 컨트롤러가 어느 전력 상태에 있는지 호스트가 알 수 없다
- **검증:** 시험: 드라이버가 보낸 비동작 상태 전환 명령의 제출과 완료 사이에 I/O 제출 큐의 Doorbell 쓰기가 없다
- **출처:** S8.4.1-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Host.NonOpRequested` | `not IoDoorbell` | 증명됨 |

### NVME-PWR-014 I/O 제출에 따른 동작 상태 복귀

**Where** 기억한 번호 `PWR.LastOperational`의 상태가 동작 전력 상태인(설명자의 `PSD.NOPS`가 0인) 경우, **While** 비동작 전력 상태에 있는 동안, **When** 호스트가 I/O 제출 큐의 Tail Doorbell을 쓰면, 컨트롤러는 가장 최근의 동작 전력 상태 `PWR.LastOperational`로 스스로 돌아가야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 호스트가 절전에서 깨우는 명령을 따로 보내지 않아도 I/O가 처리된다. 자율 전력 상태 전환이 꺼져 있어도 같다
- **검증:** 시험: 전력 상태 1에서 비동작 상태로 바꾼 뒤 Read를 제출하면 완료되고 Get Features로 읽은 상태가 1이다. APSTE가 0일 때와 1일 때의 결과가 같다
- **출처:** S8.4.1-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(PWR.NonOp) and IoDoorbell and pre(PWR.LastOperational) == PSD.Index and not PSD.NOPS` | `not PWR.NonOp and FEAT.PowerMgmt_PS == pre(PWR.LastOperational)` | 조건부 증명 |

### NVME-PWR-015 가장 최근 동작 상태의 기억

컨트롤러는 동작 전력 상태에 있으면 그 번호를 `PWR.LastOperational`로 기억하고 비동작 전력 상태에 있으면 기억한 번호를 그대로 두어야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 비동작 상태를 여러 번 옮겨 다닌 뒤에도 돌아갈 상태가 한 가지로 정해진다
- **검증:** 시험: 전력 상태 2에서 비동작 상태 3과 4를 차례로 거친 뒤 I/O를 제출하면 읽은 상태가 2이다
- **출처:** S8.4.1-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `PWR.LastOperational == (pre(PWR.LastOperational) if PWR.NonOp else FEAT.PowerMgmt_PS)` | 조건부 증명 |

### NVME-PWR-016 비동작 상태에서의 처리와 상태 유지

**Where** I/O 명령을 받지 않고 전력 상태 전환 요청과 리셋도 없는 경우, **While** 비동작 전력 상태에서 레지스터 접근이나 Admin 명령이나 그 명령이 시작한 백그라운드 동작이나 `FEAT.NOPSC_NOPPME`가 1이어서 허용된 컨트롤러의 백그라운드 동작을 처리하는 동안, 컨트롤러는 현재 비동작 전력 상태에 그대로 머물러야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 관리 명령을 처리할 때마다 동작 상태로 돌아가면 절전 효과가 사라진다
- **검증:** 시험: 비동작 상태에서 Identify와 Get Log Page를 1000번 처리한 뒤 읽은 전력 상태가 처음과 같다
- **출처:** S8.4.1-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(PWR.NonOp) and (PWR.Serving in {'Mmio','Admin'} or (PWR.Serving == 'Background' and pre(FEAT.NOPSC_NOPPME))) and not IoDoorbell and not SetsPower and not AnyReset` | `PWR.NonOp and stable(FEAT.PowerMgmt_PS)` | 조건부 증명 |

### NVME-PWR-017 비동작 상태에서의 처리와 전력 상한

**While** 비동작 전력 상태에서 레지스터 접근이나 Admin 명령이나 허용된 백그라운드 동작을 처리하는 동안, 컨트롤러는 소비 전력을 가장 최근의 동작 전력 상태가 알린 최대 전력 이하로 유지해야 한다

- **분류:** 성능 · 필수 · EARS 상태
- **근거:** 비동작 상태의 한도는 넘을 수 있지만 호스트가 이미 허락한 동작 상태의 한도는 넘지 말아야 한다
- **검증:** 시험: 비동작 상태에서 긴 자체 시험을 실행하며 잰 전력이 직전 동작 상태의 MP를 넘지 않는다
- **출처:** S8.4.1-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(PWR.NonOp) and PWR.Serving != 'None'` | `PWR.Consumed <= PWR.LastOpMaxPower` | 조건부 증명 |

### NVME-PWR-030 비동작 상태에서의 처리와 전력 초과

**While** 최대 전력이 가장 최근의 동작 전력 상태보다 작은 비동작 전력 상태에 있는 동안, **When** 레지스터 접근을 처리하거나 Admin 명령과 그 명령이 시작한 백그라운드 동작을 처리하면, 컨트롤러는 현재 비동작 전력 상태의 최대 전력을 넘을 수 있다

- **분류:** 성능 · 허용 · EARS 복합
- **근거:** 관리 명령과 레지스터 접근은 비동작 상태에서도 처리해야 하며 그 처리에 드는 전력은 상태가 알린 값에 들어 있지 않다
- **검증:** 검사: 시험 계획이 비동작 상태에서 자체 시험이나 Sanitize를 실행하는 동안 최근 동작 상태의 MP 이하인 전력을 불합격으로 처리하지 않음을 확인한다
- **출처:** X8.4.1-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(PWR.NonOp) and PWR.Serving in {'Mmio','Admin'} and PWR.CurMaxPower < PWR.LastOpMaxPower` | `PWR.Consumed > PWR.CurMaxPower` 허용 | 증명됨 |

### NVME-PWR-018 유휴 시간에 따른 자율 전환

**Where** 전환할 상태의 전력 한도를 넘게 만드는 동작이 진행 중이지 않은 경우, **When** `IdleDue`가 참이면, 컨트롤러는 현재 전력 상태의 항목이 지정한 비동작 전력 상태 `APST.CurITPS`로 스스로 옮겨야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 호스트가 개입하지 않아도 유휴 전력이 줄어든다
- **검증:** 시험: 전력 상태 0의 항목에 ITPT 500과 ITPS 3을 설정하고 I/O를 멈추면 500ms가 지난 뒤 전력 측정값이 상태 3의 유휴 전력 수준으로 내려간다
- **출처:** X8.4.2-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IdleDue and not APST.OpExceeds` | `PWR.NonOp and FEAT.PowerMgmt_PS == APST.CurITPS` | 조건부 증명 |

### NVME-PWR-019 꺼진 자율 전환의 금지

**While** `FEAT.APST_APSTE`가 0이고 동작 전력 상태에 있는 동안, **If** 전력 상태 전환 요청과 리셋이 없으면, 컨트롤러는 비동작 전력 상태로 스스로 옮기지 않아야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 돌아오는 지연을 감당할 수 없는 호스트가 자율 전환을 끌 수 있어야 한다
- **검증:** 시험: APSTE를 0으로 두고 10분 동안 유휴 상태를 유지한 뒤 읽은 전력 상태가 처음과 같은 동작 상태이다
- **출처:** X5.21.1.12-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not pre(FEAT.APST_APSTE) and not pre(PWR.NonOp) and not SetsPower and not AnyReset` | `not PWR.NonOp` | 조건부 증명 |

### NVME-PWR-028 꺼진 자율 전환과 비동작 상태의 유지

**While** `FEAT.APST_APSTE`가 0이고 비동작 전력 상태에 있는 동안, **If** 전력 상태 전환 요청과 I/O 제출과 리셋이 없으면, 컨트롤러는 다른 전력 상태로 스스로 옮기지 않아야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 비동작 상태에서 더 깊은 비동작 상태로 옮기는 것도 자율 전환이므로 함께 꺼진다. I/O 제출에 따른 동작 상태 복귀는 이 비트와 관계없이 일어난다
- **검증:** 시험: APSTE를 0으로 두고 비동작 상태 3을 설정한 뒤 10분 동안 유휴 상태를 유지하고 읽은 전력 상태가 3이다
- **출처:** X5.21.1.12-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not pre(FEAT.APST_APSTE) and pre(PWR.NonOp) and not SetsPower and not IoDoorbell and not AnyReset` | `PWR.NonOp and stable(FEAT.PowerMgmt_PS)` | 조건부 증명 |

### NVME-PWR-020 전력을 넘길 동작이 있을 때의 자율 전환 보류

**While** 전환할 비동작 상태의 전력 한도를 넘게 만드는 동작이 진행 중인 동안, **If** 전력 상태 전환 요청과 I/O 제출과 리셋이 없으면, 컨트롤러는 그 비동작 전력 상태로 스스로 옮기지 않는 것이 권고된다

- **분류:** 성능 · 권고 · EARS 복합
- **근거:** 자체 시험처럼 전력이 필요한 동작을 하면서 옮기면 그 상태가 알린 전력을 지킬 수 없다
- **검증:** 시험: 긴 자체 시험 중에 ITPT보다 오래 유휴 상태를 유지해도 전력 상태가 바뀌지 않고 시험이 끝난 뒤에 바뀐다
- **출처:** S8.4.2-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `APST.OpExceeds and not SetsPower and not IoDoorbell and not AnyReset` | `FEAT.PowerMgmt_PS != APST.CurITPS or pre(FEAT.PowerMgmt_PS) == APST.CurITPS` | 조건부 증명 |

### NVME-PWR-021 동작 상태를 자율 전환 대상으로 지정한 명령의 거부

**If** ITPT가 0이 아닌 항목의 ITPS가 동작 전력 상태인 자율 전력 상태 전환 설정 명령을 받으면, 컨트롤러는 명령을 `InvalidField` 상태로 중단하는 것이 권고된다

- **분류:** 기능 · 권고 · EARS 이상 상황
- **근거:** 동작 상태로의 자율 전환은 허용되지 않으므로 호스트가 설정 오류를 알아야 한다
- **검증:** 시험: ITPT 100과 동작 상태를 가리키는 ITPS를 담은 항목 하나만으로 설정 명령이 0h/02h로 끝난다
- **출처:** S8.4.2-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SetF and cmd.FID == 'APST' and SF.APST_ITPT != 0 and not SF.ITPS_NonOp` | `cqe.status`로 `InvalidField` 보고 | 조건부 증명 |

### NVME-PWR-022 활성 전력을 잰 작업 부하의 표시

**Where** 전력 상태의 `PSD.ACTP`가 0이 아닌 경우, 컨트롤러는 같은 전력 상태의 `PSD.APW`를 정의된 작업 부하(`Workload1` 또는 `Workload2`)로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 활성 전력은 작업 부하에 따라 달라지므로 어떤 조건에서 잰 값인지 알아야 한다
- **검증:** 시험: ACTP가 0이 아닌 모든 전력 상태 디스크립터에서 APW가 001b이거나 010b이다
- **출처:** S8.4.3-01, S5.15.2.2-60

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `PSD.ACTP != 0` | `PSD.APW in {'Workload1','Workload2'}` | 증명됨 |

### NVME-PWR-023 순차 쓰기 작업 부하의 대기 명령

**While** 작업 부하 2로 활성 전력을 재는 동안, 호스트는 기다리는 쓰기 명령이 항상 둘 이상이고 그 명령을 모두 담을 만큼 큰 I/O 제출 큐를 쓰는 것이 권고된다

- **분류:** 성능 · 권고 · EARS 상태
- **근거:** 큐가 비는 순간이 있으면 장치가 쉬게 되어 활성 전력이 작게 측정된다
- **검증:** 시험: 측정 도구의 기록에서 첫 명령 제출부터 마지막 명령 제출까지 완료되지 않은 명령의 수가 2 아래로 내려가지 않는다
- **출처:** S8.4.3-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Host.RunsWorkload2` | `Host.WorkloadPending >= 2 and Host.WorkloadSqRoom >= Host.WorkloadPending` | 증명됨 |

### NVME-PWR-024 첫째 열 관리 온도에서의 온도 낮추기

**If** 종합 온도가 0이 아닌 `FEAT.HCTM_TMT1` 이상이고 `FEAT.HCTM_TMT2`가 0이거나 종합 온도보다 크면, 컨트롤러는 성능 영향을 줄이면서 더 낮은 활성 전력 상태로 옮기거나 공급사 고유 열 관리 동작을 하는 것이 권고된다

- **분류:** 기능 · 권고 · EARS 이상 상황
- **근거:** 가벼운 조절을 먼저 시작하면 성능을 크게 떨어뜨리는 온도에 이르지 않을 수 있다. 온도가 TMT2 아래로 내려온 경우에도 같은 조건이 적용된다
- **검증:** 시험: TMT1 330과 TMT2 350을 설정하고 종합 온도를 335K로 유지하면 SMART 로그의 TMT1 전환 횟수가 1 늘어난다
- **출처:** S8.4.5-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(FEAT.HCTM_TMT1) != 0 and Temp.Composite >= pre(FEAT.HCTM_TMT1) and (pre(FEAT.HCTM_TMT2) == 0 or Temp.Composite < pre(FEAT.HCTM_TMT2))` | `HCTM.Action == 'Light'` | 증명됨 |

### NVME-PWR-025 둘째 열 관리 온도에서의 온도 낮추기

**If** 종합 온도가 0이 아닌 `FEAT.HCTM_TMT2` 이상이면, 컨트롤러는 성능 영향과 관계없이 더 낮은 활성 전력 상태로 옮기거나 공급사 고유 열 관리 동작을 시작해야 한다

- **분류:** 안전 · 필수 · EARS 이상 상황
- **근거:** 호스트가 정한 열 한도를 넘지 않게 하는 마지막 수단이다
- **검증:** 시험: TMT2 350을 설정하고 종합 온도를 350K까지 올리면 SMART 로그의 TMT2 전환 횟수가 1 늘고 처리량이 TMT1 단계보다 낮아진다
- **출처:** S8.4.5-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(FEAT.HCTM_TMT2) != 0 and Temp.Composite >= pre(FEAT.HCTM_TMT2)` | `HCTM.Action == 'Heavy'` | 증명됨 |

### NVME-PWR-026 온도가 내려간 뒤의 열 관리 종료

**While** 호스트 제어 열 관리 때문에 온도를 낮추는 동작을 하고 있는 동안, **When** 종합 온도가 `FEAT.HCTM_TMT1`보다 낮아지면, 컨트롤러는 이 기능 때문에 옮기기 전의 활성 전력 상태로 돌아가거나 공급사 고유 열 관리 동작을 멈추는 것이 권고된다

- **분류:** 기능 · 권고 · EARS 복합
- **근거:** 온도가 내려가면 성능을 되돌려야 한다. 가벼운 단계와 강한 단계에서 시작한 경우를 원문이 따로 설명한다
- **검증:** 시험: 두 단계에 각각 들어간 뒤 종합 온도를 TMT1보다 5K 낮게 유지하면 처리량이 처음 수준의 95% 이상으로 돌아온다
- **출처:** S8.4.5-03, S8.4.5-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(HCTM.Action) == 'Light' and Temp.Composite < pre(FEAT.HCTM_TMT1) and (pre(FEAT.HCTM_TMT2) == 0 or Temp.Composite < pre(FEAT.HCTM_TMT2))` | `HCTM.Action == 'None'` | 증명됨 |
| C2 | `pre(HCTM.Action) == 'Heavy' and Temp.Composite < pre(FEAT.HCTM_TMT1) and (pre(FEAT.HCTM_TMT2) == 0 or Temp.Composite < pre(FEAT.HCTM_TMT2))` | `HCTM.Action == 'None'` | 증명됨 |

### NVME-PWR-032 현재 전력 상태의 비동작 여부

**While** `FEAT.PowerMgmt_PS`가 살펴보는 전력 상태의 번호와 같은 동안, 컨트롤러는 비동작 전력 상태인지를 그 전력 상태의 설명자에 있는 NOPS 비트와 같게 해야 한다

- **분류:** 데이터 · 필수 · EARS 상태
- **근거:** 호스트는 상태의 설명자만 보고 I/O 명령을 보내도 되는 상태인지 판단한다
- **검증:** 시험: NOPS가 1인 상태로 옮긴 뒤 I/O 명령을 보내면 Get Features(02h)가 알리는 상태가 가장 최근의 동작 상태로 바뀐다
- **출처:** X8.4.1-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `FEAT.PowerMgmt_PS == PSD.Index` | `PWR.NonOp == PSD.NOPS` | 조건부 증명 |

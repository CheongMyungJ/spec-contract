# PCI 헤더와 전원 관리 레지스터

구성 공간의 PCI 헤더(00h~3Fh)와 PCI Power Management Capability(PMCAP)의 값과 동작을 다룬다. 다음은 따로 있다.

- Bus Master가 꺼졌을 때의 명령 처리: [bus-master-disable.md](bus-master-disable.md)
- MSI, MSI-X: [pci-interrupt-capabilities.md](pci-interrupt-capabilities.md)
- PCI Express Capability: [pci-express-capability.md](pci-express-capability.md)

## 공통 규칙

- 레지스터의 기준 규격은 PCI와 PCI Express 규격이고, NVMe 규격 2장은 여기에 더한 요구이다. [2] NVMe 규격에 없는 동작은 PCI Express Base 규격을 따른다.
- 예약된 비트는 읽기 전용 0이다. [1.5] 쓰기는 [reserved-fields.md](reserved-fields.md#레지스터)를 따른다.
- Controller Reset(CC.EN을 0으로 씀)은 이 레지스터들을 바꾸지 않는다. 나머지 Controller Level Reset에서는 PCI Express Base 규격대로 되돌린다. [7.3.2]
- "하드웨어 값"이라고 적은 필드는 하드웨어의 실제 능력을 그대로 보고한다. 지원하지 않는 기능을 지원한다고 보고하지 않는다.

## 헤더의 값

| 오프셋 | 필드 | 종류 | 값 |
|---|---|---|---|
| 00h | VID, DID | RO | [아래](#식별자) [2.1.1] |
| 04h | CMD | | [아래](#cmd-04h) |
| 06h | STS | | [아래](#sts-06h) |
| 08h | RID | RO | 컨트롤러 하드웨어의 stepping [2.1.4] |
| 09h | CC (Class Code) | RO | BCC=01h, SCC=08h, PI=02h. I/O 컨트롤러는 반드시 02h, Administrative 컨트롤러는 반드시 03h로 보고한다. 종류는 [controller-types.md](controller-types.md) 참고 [2.1.5] |
| 0Ch | CLS | RW | 초깃값 00h. 쓴 값을 저장할 뿐 동작에는 쓰지 않는다 [2.1.6] |
| 0Dh | MLT | RO | 00h 고정. PCI Express에는 해당하지 않는다 [2.1.7] |
| 0Eh | HTYPE | RO | HL=00h. MFD는 장치에 Function이 둘 이상이면 1 [2.1.8] |
| 0Fh | BIST | RO | `[결정]` 구현하지 않는다. 전체가 읽기 전용 0h [2.1.9] |
| 10h, 14h | BAR0/BAR1 (MLBAR/MUBAR) | | 컨트롤러 레지스터와 MSI-X 표. TP=10b(64비트 주소), PF=0, RTE=0 `[결정]` [2.1.10, 2.1.11] |
| 18h, 1Ch | BAR2/BAR3 | | [CMB](cmb-registers.md). 메모리 공간이며 Index/Data Pair로 쓰지 않는다 [2.1.12] |
| 20h, 24h | BAR4/BAR5 | | [PMR](pmr-registers.md). 전체를 PMR이 차지한다 |
| 28h | CCPTR | RO | 0h [2.1.16] |
| 2Ch | SSID, SSVID | RO | [아래](#식별자) [2.1.17] |
| 30h | EROM | RO | `[결정]` 구현하지 않는다. 읽기 전용 0h [2.1.18] |
| 34h | CAP | RO | 첫 capability의 위치 [2.1.19] |
| 3Ch | ILINE | RW | 초깃값 00h. 저장만 한다 [2.1.20] |
| 3Dh | IPIN | RO | `[결정]` 01h(INTA). Function이 여러 개이면 01h~04h로 나누어도 된다 |
| 3Eh, 3Fh | MGNT, MLAT | RO | 00h [2.1.21, 2.1.22] |

BIST를 구현하는 모델이 생기면 규격 그림 19의 형식(BC 비트 7, SB 비트 6, 예약 비트 5:4, CC 비트 3:0)을 그대로 따라야 한다. [2.1.9]

### 식별자

- VID는 PCI SIG가 회사에 배정한 값이고, DID는 회사가 제품마다 정한 값이다. [2.1.1]
- `[결정]` VID, DID, SSVID, SSID를 펌웨어에 상수로 넣지 않는다. 제조할 때 비휘발성 영역에 기록하고, 구성 공간에 처음 접근할 수 있게 되기 전에 읽어 레지스터에 넣는다. 펌웨어를 갱신해도 바뀌지 않는다.
- Identify Controller의 VID(바이트 01:00)와 SSVID(바이트 03:02)는 이 레지스터와 같은 값이어야 한다. [5.15.2.2]
- `[결정]` 고객별 제품은 SSVID와 SSID로 구별한다. 따로 정하지 않은 제품은 SSVID=VID, SSID=DID로 기록한다.
- `[결정]` 값이 기록되지 않은 장치는 제조 검사에서 불합격으로 한다. 임의의 값이나 다른 회사의 VID를 대신 쓰지 않는다.

## CMD (04h)

[2.1.2]

| 비트 | 필드 | 종류 | 초깃값 | 동작 |
|---|---|---|---|---|
| 15:11 | 예약 | RO | 0h | |
| 10 | ID | RW | 0 | 1이면 INTx 인터럽트를 만들지 않는다. MSI와 MSI-X에는 영향이 없다 |
| 09, 07, 05, 04, 03 | FBE, 고정 0, VGA, MWIE, SCE | RO | 0 | |
| 08 | SEE | RW | 0 | 오류 보고를 켠다. PCI Express Base 규격대로 동작한다 |
| 06 | PEE | RW | 0 | [아래](#parity-오류) |
| 02 | BME | RW | 0 | 0이면 Memory Request와 I/O Request를 하나도 보내지 않는다. [bus-master-disable.md](bus-master-disable.md) |
| 01 | MSE | RW | 0 | BAR의 메모리 공간 접근을 켠다. 0이면 레지스터, CMB, PMR에 접근할 수 없다 |
| 00 | IOSE | RW | 0 | I/O 공간 BAR가 없으므로 효과가 없다 `[결정]` |

- `[결정]` MSE를 0으로 해도 컨트롤러의 레지스터 값과 진행 중인 명령은 그대로이다.

### Parity 오류

- PEE=1이면 컨트롤러는 데이터 parity 오류를 찾았을 때 PERR#를 만들어야 한다. [2.1.2]
- `[결정]` PCI Express에는 PERR# 신호선이 없다. 데이터 parity 오류는 poisoned TLP로 나타나며, 다음을 이 요구의 구현으로 본다.
  - poisoned TLP를 받으면 PEE와 관계없이 STS.DPE를 1로 한다.
  - PEE=1이고, 컨트롤러가 보낸 읽기의 Completion이 poisoned이거나 컨트롤러가 poisoned Write Request를 보냈으면 STS.DPD를 1로 한다. PEE=0이면 DPD를 바꾸지 않는다.
  - 오류 메시지는 PCI Express Base 규격과 PXDC, AER 설정에 따라 보낸다.
- 명령을 처리하다가 받은 poisoned Completion의 데이터는 쓰지 않는다. 명령의 처리는 [host-memory-read.md](host-memory-read.md#타임아웃이-아닌-실패)에 있다.

## STS (06h)

[2.1.3]

| 비트 | 필드 | 종류 | 값과 동작 |
|---|---|---|---|
| 15 | DPE | RWC | poisoned TLP를 받으면 1 |
| 14 | SSE | RWC | PCI Express Base 규격을 따른다 |
| 13 | RMA | RWC | 보낸 요청이 Unsupported Request로 끝나면 1 |
| 12 | RTA | RWC | 보낸 요청이 Completer Abort로 끝나면 1 |
| 11 | STA | RO | 0 |
| 10:09 | DEVT | RO | 00b. PCI Express에는 해당하지 않는다 |
| 08 | DPD | RWC | [Parity 오류](#parity-오류) |
| 07, 05 | FBC, C66 | RO | 0. PCI Express에는 해당하지 않는다 |
| 04 | CL | RO | 1. capability 목록에 적어도 PCI Power Management capability가 있어야 한다 |
| 03 | IS | RO | INTx 인터럽트가 대기 중이면 1. CMD.ID가 1이어도 보인다 `[결정]` |
| 06, 02:00 | 예약 | RO | 0 |

## Capability 목록

`[결정]` 다음을 모두 구현하고 목록으로 잇는다.

| Capability | ID | 근거 |
|---|---|---|
| PCI Power Management (PMCAP) | 01h | 필수 [2.1.3] |
| MSI (MSICAP) | 05h | 선택. MSI-X를 지원하지 않는 시스템을 위해 함께 둔다 [2] |
| MSI-X (MSIXCAP) | 11h | 선택. 권장되는 인터럽트 방식이다 [2] |
| PCI Express (PXCAP) | 10h | |
| Advanced Error Reporting (AERCAP, 확장 capability) | 0001h | 선택. 규격의 권장을 따른다 [2]. 레지스터의 배치와 초깃값은 규격 2.6절대로 한다. sticky 비트는 hot reset과 Function Level Reset에서 바꾸지 않는다 [2.6] |
| SR-IOV(확장 capability) | 0010h | 관리 전용을 뺀 Physical Function에만 둔다. [virtualization.md](virtualization.md#구성) |
| ARI(확장 capability) | 000Eh | VF가 8번 이후의 Function 번호를 쓰기 때문이다 |

Virtual Function의 BAR와 인터럽트 capability는 [virtualization.md](virtualization.md#vf의-레지스터)에 있다.

## PCI Power Management

### PC (PMCAP + 2h)

모두 읽기 전용이다. [2.2.2]

| 비트 | 필드 | 값 |
|---|---|---|
| 15:11 | PSUP | 0h. PME를 지원하지 않는다 |
| 10, 09 | D2S, D1S | 0. D1과 D2를 지원하지 않는다. 규격이 구현을 권장하지 않는다 |
| 08:06 | AUXC | 000b |
| 05 | DSI | `[결정]` 0. 장치 고유 초기화가 필요하지 않다. 표준 드라이버만으로 쓸 수 있어야 한다 |
| 04 | 예약 | 0 |
| 03 | PMEC | 0. PME#를 만드는 데 PCI clock이 필요하지 않다 |
| 02:00 | VS | `[결정]` 011b(PCI Power Management 규격 1.2) |

### PMCS (PMCAP + 4h)

[2.2.3]

- PME를 지원하지 않으므로 PMES, DSC, DSE, PMEE는 읽으면 0이고 쓰기를 무시한다. `[결정]`
- NSFRST(비트 03)는 1이다. D3hot에서 D0으로 돌아올 때 내부 리셋을 하지 않으며, 구성 공간과 컨트롤러 레지스터, 큐, 명령이 그대로 남는다.
- PS(비트 01:00)는 RW이며 초깃값은 00b이다. `[결정]` 지원하지 않는 01b(D1)와 10b(D2)를 쓰면 무시하고 이전 상태를 유지한다.

| PS | 상태 | 동작 |
|---|---|---|
| 00b | D0 | 정상 |
| 11b | D3hot | 구성 공간에는 접근할 수 있다. 레지스터의 메모리와 I/O 공간에는 접근할 수 없고 인터럽트도 막힌다 |

- D3hot에서 명령이 남아 있을 때의 처리는 [bus-master-disable.md](bus-master-disable.md#d3hot)에 있다.

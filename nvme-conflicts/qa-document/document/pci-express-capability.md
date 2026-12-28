# PCI Express Capability

PXCAP 구조의 값과, 그 값에 따라 컨트롤러가 지켜야 하는 동작을 다룬다. 기준 규격은 PCI Express Base 규격이다. [2.5]

"하드웨어 값"과 리셋의 공통 규칙은 [pci-header.md](pci-header.md#공통-규칙)를 따른다.

## 데이터 전송 오류와 TLP poisoning

- 호스트로 데이터를 전송하다가 난 오류(예: Read의 매체 오류)는 TLP poisoning이 아니라 명령의 상태로 알린다. 규격의 권장이며 그대로 따른다. `[결정]` [2.5]
- 호스트가 PCI Express로 [CMB](cmb-use.md#그-밖의-경우)나 [PMR](pmr-operation.md)을 직접 읽을 때는 오류를 담을 명령이 없다. 이때는 각 문서대로 poisoned TLP로 응답한다.

## PXCAP (+2h)

모두 읽기 전용이다. [2.5.2]

| 비트 | 필드 | 값 |
|---|---|---|
| 13:9 | IMN | `[결정]` 0h. 쓰이지 않는다 |
| 8 | SI | 0 |
| 7:4 | DPT | 0h. PCI Express Endpoint로 보고해야 한다 |
| 3:0 | VER | 2h |

## PXDCAP (+4h)

모두 읽기 전용이다. [2.5.3]

| 비트 | 필드 | 값 |
|---|---|---|
| 28 | FLRC | 1. Function Level Reset을 반드시 지원한다. [function-level-reset.md](function-level-reset.md) |
| 27:18 | CSPLS, CSPLV | 초깃값 0. PCI Express Base 규격대로 슬롯 전력 한도를 받아 보인다. 이 한도에 맞춰 [실제 전력을 낮춘다](power-limits.md#슬롯-전력-한도) `[제품]` |
| 15 | RER | 1. role-based error reporting을 반드시 구현한다 |
| 11:06 | L1L, L0SL | `[결정]` 000b, 000b. ASPM을 지원하지 않는다 |
| 05 | ETFS | `[결정]` 1. 8비트 Tag |
| 04:03 | PFS | `[결정]` 00b. Phantom Function을 쓰지 않는다 |
| 02:00 | MPS | `[결정]` 010b(512바이트) |

## PXDC (+8h)

[2.5.4]

| 비트 | 필드 | 종류 | 초깃값 | 동작 |
|---|---|---|---|---|
| 15 | IFLR | RW | 0 | 1을 쓰면 Function Level Reset을 시작한다. 읽으면 항상 0이다 |
| 14:12 | MRRS | RW | 010b(512바이트) | Read Request의 최대 크기. 이보다 큰 Read Request를 보내면 안 된다 |
| 11 | ENS | RO | `[결정]` 0 | No Snoop을 쓰지 않는다 |
| 10 | APPME | RO | 0 | 구현하지 않는다 `[결정]` |
| 09 | PFE | RO | 0 | Phantom Function을 쓰면 안 된다 |
| 08 | ETE | RW | 0 | 0이면 5비트 Tag만, 1이면 8비트 Tag를 쓴다 |
| 07:05 | MPS | RW | 000b(128바이트) | [아래](#max_payload_size) |
| 04 | ERO | RW | 1 | 1이면 데이터 전송에 Relaxed Ordering을 쓸 수 있다 |
| 03:00 | URRE, FERE, NFERE, CERE | RW | 0 | 오류 메시지를 켠다 |

- MRRS는 컨트롤러가 호스트 메모리에서 읽는 모든 것(명령 데이터, 메타데이터, Submission Queue 항목, PRP List, SGL)에 적용한다. Submission Queue 항목에는 [더 작은 한도](host-memory-read.md#제출-큐-항목을-가져오는-요청의-크기)가 있다.
- `[결정]` MRRS나 MPS가 바뀌면 그 뒤에 만드는 TLP부터 새 값을 쓴다. 예약 값(110b, 111b)을 쓰면 128바이트로 처리한다.
- `[결정]` CQE와 MSI, MSI-X 메시지를 쓰는 요청에는 Relaxed Ordering을 쓰지 않는다. CQE를 본 호스트가 아직 도착하지 않은 데이터를 읽거나, 인터럽트를 받은 호스트가 CQE를 못 보면 안 된다.

### Max_Payload_Size

- 받을 때: 설정된 크기까지의 TLP를 모두 처리해야 한다. CMB와 PMR에 대한 쓰기도 같다.
- 보낼 때: 설정된 크기보다 큰 payload를 담은 TLP를 보내면 안 된다. Memory Write Request와 Completion에 모두 적용한다.

## PXDS (+Ah)

[2.5.5]

| 비트 | 필드 | 종류 | 동작 |
|---|---|---|---|
| 05 | TP | RO | 보낸 non-posted 요청 중 끝나지 않은 것이 있으면 1. 모두 Completion을 받거나 Completion Timeout으로 끝났을 때만 0. Function Level Reset이 끝나면 반드시 0 |
| 04 | APD | RO | `[결정]` 0. AUX 전원을 쓰지 않는다 |
| 03:00 | URD, FED, NFED, CED | RWC | 오류를 찾으면 1. PXDC에서 보고를 껐어도 기록한다 |

- `[결정]` TP는 실제로 보낸 요청만 센다. [재시도를 기다리거나](host-memory-read.md#명령-데이터-읽기의-타임아웃) [Bus Master가 켜지기를 기다리는](bus-master-disable.md) 전송 때문에 1로 두지 않는다. 호스트는 리셋 전에 BME를 끄고 TP가 0이 되기를 기다린다.

## PXLCAP (+Ch)

모두 읽기 전용이다. [2.5.6]

| 비트 | 필드 | 값 |
|---|---|---|
| 31:24 | PN | 포트 번호 |
| 22 | AOC | `[결정]` 1 |
| 21, 20, 19 | LBNC, DLLLA, SDERC | 0 |
| 18 | CPM | `[결정]` 0. L1과 L2/L3 Ready에서 기준 클록이 없어지는 것을 견디지 못한다. 0으로 보고하면 이 링크 상태에서 기준 클록을 끄면 안 된다 |
| 17:12 | L1EL, L0SEL | 하드웨어 값 |
| 11:10 | ASPMS | `[결정]` 00b. ASPM을 지원하지 않는다 |
| 09:04 | MLW | 하드웨어 값. `[결정]` 펌웨어에 상수로 박아 두지 않는다 |
| 03:00 | SLS | 하드웨어 값. MLW와 같다. [링크 속도를 낮춰도](link-speed-reduction.md) 바꾸지 않는다 |

## PXLC (+10h)

[2.5.7]

| 비트 | 필드 | 종류 | 초깃값 | 동작 |
|---|---|---|---|---|
| 09 | HAWD | RO | 0 | `[결정]` 스스로 링크 폭을 바꾸지 않으므로 0으로 고정한다 |
| 08 | ECPM | RO | 0 | 0이면 clock power management가 꺼진 것이며 CLKREQ# 신호를 low로 유지해야 한다. `[결정]` CPM=0이므로 0으로 고정하고 CLKREQ#를 항상 low로 유지한다 |
| 07 | ES | RW | 0 | PCI Express Base 규격을 따른다 |
| 06 | CCC | RW | 0 | 위와 같음 |
| 03 | RCB | RW | 0 | root port의 RCB 값 |
| 01:00 | ASPMC | RW | 00b | ASPM을 지원하지 않으므로 효과가 없다 `[결정]` |

규격의 표는 ECPM을 RW로 적었다. PCI Express Base 규격은 CPM=0인 구성 요소가 이 비트를 0으로 고정하게 하며, NVMe 규격은 이 레지스터의 기준을 PCI Express Base 규격으로 둔다. [2.5]

## PXLS (+12h)

모두 읽기 전용이다. [2.5.8]

| 비트 | 필드 | 값 |
|---|---|---|
| 12 | Slot Clock Configuration | 커넥터로 들어온 기준 클록을 쓰면 1. 커넥터의 클록과 관계없이 독립된 클록을 쓰면 반드시 0. `[결정]` 우리 제품은 커넥터의 클록을 쓰므로 1 |
| 09:04 | NLW | 현재 링크 폭 |
| 03:00 | CLS | 현재 링크 속도. [속도를 낮추면](link-speed-reduction.md) 낮춘 값이 보인다 |

## PXDCAP2 (+24h)

모두 읽기 전용이다. [2.5.9]

| 비트 | 필드 | 값 |
|---|---|---|
| 23:22 | MEETP | `[결정]` 00b |
| 21 | EETPS | `[결정]` 0. End-End TLP Prefix를 지원하지 않는다 |
| 20 | EFFS | `[결정]` 1. 3비트 Fmt 필드 |
| 19:18 | OBFFS | `[결정]` 00b |
| 13:12 | TPHCS | `[결정]` 00b |
| 11 | LTRS | `[결정]` 0 |
| 10 | NPRPR | 0 |
| 09 | 128CCS | `[결정]` 0 |
| 08 | 64AOCS | `[결정]` 0 |
| 07 | 32AOCS | `[결정]` 0 |
| 06, 05 | AORS, ARIFS | 0 |
| 04 | CTDS | 1. 스스로 요청을 보내는 Endpoint이므로 Completion Timeout Disable을 반드시 지원한다 |
| 03:00 | CTRS | `[결정]` 0111b. Range A, B, C(50 µs~3.5 s) |

- 받은 TLP에 지원하는 수보다 많은 End-End TLP Prefix가 있으면 Malformed TLP로 처리해야 한다. 우리 제품은 지원하는 수가 0이므로 하나라도 있으면 해당한다.
- 128CCS, 64AOCS, 32AOCS는 각각 128비트 CAS, 64비트 AtomicOp, 32비트 AtomicOp(뒤의 둘은 FetchAdd, Swap, CAS)의 completer를 지원하면 반드시 1이어야 한다. 우리 제품은 셋 다 지원하지 않는다. AtomicOp Request를 받으면 PCI Express Base 규격대로 Unsupported Request로 처리한다.

## PXDC2 (+28h)

[2.5.10]

| 비트 | 필드 | 종류 | 초깃값 | 동작 |
|---|---|---|---|---|
| 14:13 | OBFFE | RW | 00b | OBFF를 지원하지 않으므로 효과가 없다 `[결정]` |
| 10 | LTRME | RW | 0 | LTR을 지원하지 않으므로 효과가 없다 `[결정]` |
| 04 | CTD | RW | 0 | 1이면 Completion Timeout을 끈다 |
| 03:00 | Completion Timeout Value | RW | 0000b(50 µs~50 ms) | CTRS로 알린 범위의 값을 적용한다. 그 밖의 값은 0000b로 처리한다 `[결정]` |

- `[결정]` 초깃값에서는 정상적인 지연을 타임아웃으로 잘못 보지 않도록 40 ms 이상 50 ms 이하로 구현한다.
- CTD=1이면 타임아웃이 일어나지 않으므로 [재시도](host-memory-read.md#명령-데이터-읽기의-타임아웃)도 하지 않고 Completion을 계속 기다린다. `[결정]` 별도의 타이머로 대신하지 않는다.

# 컨트롤러 레지스터: 접근 방법과 레지스터별 값

레지스터의 배치, 접근 방법, 각 필드의 값과 쓰기 규칙을 다룬다. 다음은 따로 있다.

- CC.EN, CSTS.RDY, 리셋: [controller-enable-reset.md](controller-enable-reset.md)
- CC.SHN, CSTS.SHST: [shutdown.md](shutdown.md)
- CC.IOSQES, CC.IOCQES, Admin Queue 레지스터, Doorbell: [queues-and-doorbells.md](queues-and-doorbells.md)
- INTMS, INTMC: [interrupt-mask.md](interrupt-mask.md)
- PCI 구성 공간의 레지스터: [pci-header.md](pci-header.md), [pci-interrupt-capabilities.md](pci-interrupt-capabilities.md), [pci-express-capability.md](pci-express-capability.md)
- Boot Partition, CMB, PMR 레지스터: [boot-partition.md](boot-partition.md), [cmb-registers.md](cmb-registers.md), [pmr-registers.md](pmr-registers.md)

## 배치와 접근

- 레지스터는 MLBAR/MUBAR(PCI BAR0, BAR1)에 둔다. 이 영역은 순서대로 접근되고(in-order) 여러 접근 폭을 지원하는 메모리 공간에 매핑되어야 한다. BAR의 Prefetchable 비트는 0이다. [2.1.10, 3]
- 레지스터마다 정해진 폭의 접근과, 정렬된 32비트 접근을 모두 지원한다. CAP, ASQ, ACQ 같은 64비트 레지스터는 32비트씩 두 번에 나누어 읽거나 쓸 수 있어야 한다. [3]
- 예약된 레지스터와 예약된 비트는 읽기 전용이며 0h를 반환한다. [1.5, 3] 쓰기는 [reserved-fields.md](reserved-fields.md#레지스터)를 따른다.
- 두 개 이상의 레지스터에 걸친 접근은 지원하지 않는다. [3]
- `[결정]` 지원하지 않는 폭이나 정렬로 쓰면 그 쓰기를 무시한다. 규격은 결과를 정하지 않지만, 다른 레지스터가 바뀌거나 컨트롤러가 멈추면 안 된다.

## 레지스터 목록

[Figure 68]

| 오프셋 | 레지스터 | 설명 |
|---|---|---|
| 0h~7h | CAP | [아래](#cap) |
| 8h~Bh | VS | 00010400h (NVMe 1.4) [3.1.2.6] |
| Ch~Fh | INTMS | [interrupt-mask.md](interrupt-mask.md) |
| 10h~13h | INTMC | [interrupt-mask.md](interrupt-mask.md) |
| 14h~17h | CC | [아래](#cc) |
| 18h~1Bh | 예약 | |
| 1Ch~1Fh | CSTS | [아래](#csts) |
| 20h~23h | NSSR | [아래](#nssr) |
| 24h~27h | AQA | [queues-and-doorbells.md](queues-and-doorbells.md#admin-queue) |
| 28h~2Fh | ASQ | 위와 같음 |
| 30h~37h | ACQ | 위와 같음 |
| 38h~3Bh | CMBLOC | [cmb-registers.md](cmb-registers.md#cmbloc-38h과-cmbsz-3ch) |
| 3Ch~3Fh | CMBSZ | 위와 같음 |
| 40h~43h | BPINFO | [boot-partition.md](boot-partition.md#레지스터) |
| 44h~47h | BPRSEL | 위와 같음 |
| 48h~4Fh | BPMBL | 위와 같음 |
| 50h~57h | CMBMSC | [cmb-registers.md](cmb-registers.md#cmbmsc-50h-64비트) |
| 58h~5Bh | CMBSTS | [cmb-registers.md](cmb-registers.md#cmbsts-58h) |
| 5Ch~DFFh | 예약 | |
| E00h~E03h | PMRCAP | [pmr-registers.md](pmr-registers.md) |
| E04h~E07h | PMRCTL | 위와 같음 |
| E08h~E0Bh | PMRSTS | 위와 같음 |
| E0Ch~E0Fh | PMREBS | 위와 같음 |
| E10h~E13h | PMRSWTP | 위와 같음 |
| E14h~E17h | PMRMSCL | 위와 같음 |
| E18h~E1Bh | PMRMSCU | 위와 같음 |
| E1Ch~FFFh | 예약 | |
| 1000h부터 | SQyTDBL, CQyHDBL | [queues-and-doorbells.md](queues-and-doorbells.md#doorbell) |
| Doorbell 뒤 | MSI-X 표, PBA | [pci-interrupt-capabilities.md](pci-interrupt-capabilities.md#표와-pba의-위치) |

## CAP

모두 읽기 전용이다. [3.1.1] 관리 전용 컨트롤러는 CMBS와 PMRS가 [0이다](controller-types.md#관리-전용-컨트롤러가-다르게-하는-것). [부 컨트롤러](secondary-controllers.md#다르게-보고하는-값)는 CMBS, PMRS, NSSRS가 0이다.

| 비트 | 필드 | 값 | 설명 |
|---|---|---|---|
| 63:58 | 예약 | 0h | |
| 57 | CMBS | `[제품]` 1 | CMB 지원. 지원하면 반드시 1이다 |
| 56 | PMRS | `[제품]` 1 | PMR 지원 |
| 55:52 | MPSMAX | `[결정]` 4h (64 KiB) | 최대 페이지 크기 2^(12 + MPSMAX) |
| 51:48 | MPSMIN | `[결정]` 0h (4 KiB) | 최소 페이지 크기 2^(12 + MPSMIN) |
| 47:46 | 예약 | 0h | |
| 45 | BPS | `[제품]` 1 | Boot Partition 지원 |
| 44:37 | CSS | `[결정]` 01h | NVM Command Set(비트 37)만 1. I/O 명령을 지원하므로 비트 44는 0 |
| 36 | NSSRS | `[결정]` 1 | NSSR 지원. [부 컨트롤러](secondary-controllers.md#막는-다른-기능)는 0 |
| 35:32 | DSTRD | `[결정]` 0h | Doorbell 간격 4바이트. 8.6절이 하드웨어 컨트롤러에 기대하는 값 |
| 31:24 | TO | `[결정]` 3Ch (30초) | [CAP.TO에 넣어야 하는 시간](controller-enable-reset.md#capto에-넣어야-하는-시간) 참고. 단위 500 ms |
| 23:19 | 예약 | 0h | |
| 18:17 | AMS | `[제품]` 01b | 비트 17: Weighted Round Robin with Urgent Priority Class 지원. 비트 18: 제조사 고유 방식은 지원하지 않음 |
| 16 | CQR | `[결정]` 1 | I/O 큐가 물리적으로 연속된 메모리에 있어야 함 |
| 15:00 | MQES | `[결정]` 03FFh (1,024개) | I/O 큐의 최대 항목 수. 0's based |

- Round Robin 중재는 반드시 지원한다. AMS 비트로는 알리지 않는다. [3.1.1, 4.13] 중재 동작은 [arbitration.md](arbitration.md)에 있다.
- CQR=1이므로 호스트는 Create I/O Submission Queue와 Create I/O Completion Queue의 PC(CDW11 비트 0)를 1로 해야 한다. PC=0인 명령은 Invalid Field in Command로 중단한다. 상태 코드는 규격의 권장이며 우리 제품은 그대로 따른다. `[결정]` [3.1.1, 5.3, 5.4] 다만 큐가 CMB에 있으면 [Invalid Use of Controller Memory Buffer](cmb-use.md#조건을-어겼을-때)로 중단한다. 이쪽은 규격의 필수 사항이다.

## CC

[3.1.5]

| 비트 | 필드 | 리셋 값 | 규칙 |
|---|---|---|---|
| 31:24 | 예약 | 0h | |
| 23:20 | IOCQES | 0h | [queues-and-doorbells.md](queues-and-doorbells.md#io-큐의-항목-크기) |
| 19:16 | IOSQES | 0h | 위와 같음 |
| 15:14 | SHN | 00b | [shutdown.md](shutdown.md) |
| 13:11 | AMS | 000b | 000b Round Robin, 001b Weighted Round Robin with Urgent Priority Class, 111b 제조사 고유. CAP.AMS=01b이므로 000b와 001b만 유효하다 |
| 10:07 | MPS | 0h | 페이지 크기 2^(12 + MPS). CAP.MPSMIN 이상 CAP.MPSMAX 이하만 유효하다. PRP 항목 크기로도 쓴다 |
| 06:04 | CSS | 000b | 000b NVM Command Set. 고른 Command Set을 모든 I/O Submission Queue에 적용한다. CAP.CSS 비트 44가 0이므로 111b는 예약 값이다 |
| 03:01 | 예약 | 000b | |
| 00 | EN | 0 | [controller-enable-reset.md](controller-enable-reset.md) |

- IOCQES와 IOSQES는 I/O 큐를 지원하지 않는 컨트롤러에서만 읽기 전용 0h이다. I/O 컨트롤러에서는 읽고 쓸 수 있고, [관리 전용 컨트롤러](controller-types.md#관리-전용-컨트롤러가-다르게-하는-것)에서는 읽기 전용 0h이다. [3.1.5]
- 한 번의 쓰기로 EN과 다른 필드를 함께 바꿀 수 있다. EN을 0에서 1로 바꾸는 쓰기에 담긴 AMS, MPS, CSS는 그 활성화에 적용한다.
- AMS, MPS, CSS는 EN=0일 때만 바꿀 수 있다. [3.1.5] `[결정]` EN=1인 상태에서 EN을 1로 유지한 채 이 필드를 바꾸는 쓰기가 오면, 세 필드는 바꾸지 않고(읽어도 이전 값) 나머지 필드만 반영한다.
- 활성화할 때 값이 잘못되었으면 [잘못된 설정으로 활성화할 때](controller-enable-reset.md#잘못된-설정으로-활성화할-때)를 따른다.

## CSTS

[3.1.6]

| 비트 | 필드 | 설명 |
|---|---|---|
| 31:06 | 예약 | 0h |
| 05 | PP | 펌웨어 활성화 등으로 명령 처리를 잠시 멈추면 1. CC.EN=1일 때만 유효 |
| 04 | NSSRO | 전원이 켜진 상태에서 NVM Subsystem Reset이 일어났으면 초깃값 1. 전원 인가로 일어난 것이면 0. 새 펌웨어를 활성화한 NVM Subsystem Reset이면 0. 호스트가 1을 써서 지운다. CAP.NSSRS=1일 때만 유효 |
| 03:02 | SHST | [shutdown.md](shutdown.md) |
| 01 | CFS | completion queue로 알릴 수 없는 치명적 오류가 있으면 1. 초기화 중에 발견한 오류도 포함 [10.5]. [Bus Master가 오래 꺼져 있을 때](bus-master-disable.md#너무-오래-켜지지-않을-때)도 1 `[제품]`. [Admin Submission Queue에 잘못된 Doorbell 값](invalid-doorbell.md#admin-submission-queue)이 왔을 때도 1 `[결정]`. [Keep Alive가 만료되면](keep-alive.md#만료했을-때) 캐시를 기록한 뒤 1. [Internal Error가 짧은 시간에 16개 쌓이면](internal-error-limit.md) 내부 상태를 캡처한 뒤 1 `[제품]`. [Offline인 부 컨트롤러](virtualization.md#online과-offline)는 늘 1 [8.5.3] |
| 00 | RDY | [controller-enable-reset.md](controller-enable-reset.md) |

## NSSR

- 4E564D65h("NVMe")를 쓰면 NVM Subsystem Reset을 시작한다. 다른 값은 아무 효과가 없다. [3.1.7]
- 읽으면 항상 0h를 반환한다. [3.1.7]
- 부 컨트롤러에서는 어떤 값을 써도 효과가 없다. `[결정]`

## Index/Data Pair

- `[결정]` 지원하지 않는다. 8086 real-mode 소프트웨어를 위한 선택 기능이며, BAR2를 이 용도의 I/O 공간으로 구성하지 않는다. [2.1.12, 3.2] BAR2/BAR3는 [CMB](cmb-registers.md#cmbloc-38h과-cmbsz-3ch)에 쓴다.
- 나중에 지원하면 호스트에 다음 전제가 생긴다. 직접 접근과 섞어 쓰지 않고, 직접 접근을 한 번이라도 한 뒤에는 쓰지 않으며, IDX를 구현된 최대 레지스터 오프셋보다 크게 설정하지 않는다. [3.2.1, 3.2.3]

## 호스트가 지키는 전제

컨트롤러가 구현할 기능이 아니라 규격이 호스트에 맡긴 책임이다. 어겼을 때 우리 제품이 하는 일은 위와 각 문서에 정한 것만 보장한다.

- 잠금 접근(locked access)을 하지 않는다. 레지스터에 정해진 폭이나 정렬된 32비트로 접근한다. [3]
- 예약된 비트와 레지스터에는 0h를 쓴다. [1.5]
- 예약 비트가 0h로 읽힐 것이라고 기대하지 않는다. [3]
- CC.EN을 1로 쓰기 전에 AMS, MPS, CSS를 지원 범위 안의 올바른 값으로 설정한다. [3.1.1, 3.1.5]
- AMS, MPS, CSS와 AQA, ASQ, ACQ는 EN=0일 때만 바꾼다. [3.1.5]

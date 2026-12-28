# MSI와 MSI-X Capability

MSI와 MSI-X의 레지스터 값, MSI-X 표의 위치, 인터럽트 방식의 선택을 다룬다. INTMS와 INTMC는 [interrupt-mask.md](interrupt-mask.md), 인터럽트를 보내는 때와 순서는 [interrupts.md](interrupts.md)에 있다.

## 방식의 선택

| MSIXCAP.MXC.MXE | MSICAP.MC.MSIE | 쓰는 방식 |
|---|---|---|
| 0 | 0 | INTx (CMD.ID=1이면 만들지 않음) |
| 0 | 1 | MSI |
| 1 | 0 | MSI-X |
| 1 | 1 | `[결정]` MSI. 규격은 MSIE=0일 때만 MSI-X를 허용한다 |

- MXE=0이면 MSI-X로 인터럽트를 보내지 않는다. [2.4.2]
- MXE=1이고 MSIE=0이면 MSI-X를 쓸 수 있고, INTx를 쓰면 안 된다. [2.4.2] MSI를 쓸 때도 INTx를 쓰지 않는다.
- MSI와 MSI-X 메시지는 Memory Write Request이므로 CMD.BME=0인 동안 보내지 않는다. [2.1.2] 밀린 인터럽트는 [bus-master-disable.md](bus-master-disable.md#멈추는-것과-계속하는-것)를 따른다.

## MSI (MSICAP)

[2.3]

| 오프셋 | 필드 | 종류 | 값과 동작 |
|---|---|---|---|
| +2h 비트 15:09 | 예약 | RO | 0h |
| +2h 비트 08 | PVM | RO | `[결정]` 1. vector별 마스크(MMASK, MPEND)를 구현한다 |
| +2h 비트 07 | C64 | RO | 1. 64비트 주소로 메시지를 보낼 수 있어야 한다 [2.3.2] |
| +2h 비트 06:04 | MME | RW | 초깃값 000b. 호스트가 허용한 메시지 수. 2^MME개까지만 쓴다 |
| +2h 비트 03:01 | MMC | RO | `[결정]` 101b(32개). 필요한 vector 수를 2의 거듭제곱으로 올린 값이어야 한다 [7.5.1.2]. 관리 전용 컨트롤러는 000b |
| +2h 비트 00 | MSIE | RW | 초깃값 0. 1이면 MSI를 켠다 |
| +4h | MA | RW | 메시지 주소 비트 31:02. 비트 01:00은 0 |
| +8h | MUA | RW | 메시지 주소 비트 63:32. MSI를 지원하므로 반드시 구현한다 [2.3.4] |
| +Ch | MD | RW | 메시지 데이터 16비트 |
| +10h | MMASK | RW | 초깃값 0h. 비트가 1인 vector의 메시지를 보내면 안 된다 [2.3.6] |
| +14h | MPEND | RO | 초깃값 0h. 마스크 때문에 보내지 못한 메시지가 있는 vector는 1 |

- `[결정]` MMASK의 비트가 풀릴 때 MPEND가 1이면 메시지를 보내고 MPEND를 0으로 한다.
- INTMS로 막은 vector는 MPEND에 나타나지 않는다. [7.5.1] INTMS와 MMASK가 모두 풀려 있어야 메시지를 보낸다. `[결정]`
- `[결정]` MME가 예약 값(110b, 111b)이거나 MMC보다 크면 MMC와 같은 값으로 처리한다.

## MSI-X (MSIXCAP)

[2.4]

| 오프셋 | 필드 | 종류 | 값과 동작 |
|---|---|---|---|
| +2h 비트 15 | MXE | RW | 초깃값 0. [방식의 선택](#방식의-선택) |
| +2h 비트 14 | FM | RW | 초깃값 0. 1이면 vector별 Mask 비트와 관계없이 모든 vector를 막는다. FM을 바꿔도 vector별 Mask 비트의 값은 바뀌지 않는다 |
| +2h 비트 13:11 | 예약 | RO | 000b |
| +2h 비트 10:00 | TS | RO | 표의 항목 수 − 1. `[결정]` 지원하는 I/O Completion Queue의 최대 수 + 1(Admin 몫)개를 둔다. 최대 2,048개. 주 컨트롤러와 부 컨트롤러는 [배정받은 vector 수](virtualization.md#자원)에 따른다 |
| +4h | TBIR, TO | RO | 표의 BAR와 오프셋 |
| +8h | PBIR, PBAO | RO | PBA의 BAR와 오프셋 |

- FM이나 vector의 Mask 비트 때문에 막힌 인터럽트는 PBA의 Pending 비트를 1로 하고, 둘 다 풀리면 보낸다. [7.5.2] FM이 풀릴 때 여러 개가 밀려 있으면 [정해진 순서와 간격](interrupts.md#function-mask가-풀릴-때)으로 보낸다. `[제품]`

### 표와 PBA의 위치

- 표와 PBA가 들어 있는 메모리 페이지에는 다른 레지스터나 구조를 두면 안 된다. [2.4]
- 표와 PBA는 4 KiB로 정렬하고, BAR0/BAR1에서 Doorbell 뒤에 둔다. 규격의 권장이며 그대로 따른다. `[결정]` [2.4]
- 규격은 BAR0/BAR1과 BAR4/BAR5를 허용하지만, BAR4/BAR5는 [PMR](pmr-registers.md)이 전체를 차지하므로 쓸 수 없다. 따라서 TBIR과 PBIR은 0h이다. `[결정]`

`[결정]` BAR0/BAR1의 배치

| 순서 | 내용 | 위치 |
|---|---|---|
| 1 | 컨트롤러 레지스터 | 0h~FFFh |
| 2 | Doorbell | 1000h부터 |
| 3 | MSI-X 표 | 마지막 Doorbell 다음의 4 KiB 경계부터. 표가 끝나는 페이지의 나머지는 비워 둔다 |
| 4 | PBA | 표 다음의 4 KiB 경계부터. 끝나는 페이지의 나머지는 비워 둔다 |

예: I/O 큐가 최대 64쌍이면 Doorbell은 1000h~1207h, 표(65개 × 16바이트)는 2000h, PBA는 3000h에서 시작한다. TS=40h이다.

# Commands Supported and Effects 로그 (LID 05h)

지원하는 명령과, 그 명령이 NVM subsystem의 상태에 줄 수 있는 영향을 알린다. [5.14.1.5] 4,096바이트이며 컨트롤러마다 다를 수 있다.

## 형식

| 바이트 | 내용 |
|---|---|
| 1023:0 | Admin 명령. opcode가 n이면 바이트 (4n+3):4n |
| 2047:1024 | I/O 명령. opcode가 n이면 바이트 (1024+4n+3):(1024+4n) |
| 4095:2048 | 예약. 0h |

명령마다 4바이트이다. [Figure 202]

| 비트 | 필드 | 뜻 |
|---|---|---|
| 31:20 | 예약 | 0h |
| 19 | UUID Selection Supported | [Get Log Page와 Identify](uuid-selection.md#지원)는 1, 나머지는 0 `[결정]` |
| 18:16 | CSE | 000b 제한 없음. 001b 같은 네임스페이스에 다른 명령이 없을 때 보내고 끝날 때까지 더 보내지 않는 것이 권장됨. 010b 모든 네임스페이스에 대해 같음. 나머지 예약 |
| 15:05 | 예약 | 0h |
| 04 | CCC | 컨트롤러의 capability가 바뀔 수 있음 |
| 03 | NIC | 네임스페이스의 수나 여러 네임스페이스의 capability가 바뀔 수 있음 |
| 02 | NCC | 네임스페이스 하나의 capability가 바뀔 수 있음 |
| 01 | LBCC | 논리 블록의 내용이 바뀔 수 있음 |
| 00 | CSUPP | 지원하면 1 |

- **CSUPP가 0이면 나머지 비트도 모두 0이다.** [5.14.1.5] 예약된 opcode도 같다.
- CSUPP는 [컨트롤러 종류마다 지원하는 명령](controller-types.md#지원하는-명령)과 맞춘다. CSUPP가 1인 명령을 Invalid Command Opcode로 중단하거나, 0인 명령을 처리하면 안 된다. `[결정]`
- 관리 전용 컨트롤러의 바이트 2047:1024는 모두 0h이다. [7.1.2]
- CSE는 호스트에 대한 권고이다. 컨트롤러는 호스트가 지키지 않아도 명령을 거절하지 않는다. `[결정]`

## 명령별 값

`[결정]` 선택 기능까지 넣어 그 명령이 줄 수 있는 영향을 모두 표시한다. [5.14.1.5] 지원하는 명령에만 적용하고, 빈칸은 0이다. 표에 없는 지원 명령은 CSUPP만 1이다.

| Admin 명령 | CSE | CCC | NIC | NCC | LBCC |
|---|---|---|---|---|---|
| Firmware Commit (10h) | 000b | 1 | | | |
| Namespace Management (0Dh) | 001b | | 1 | | 1 |
| Namespace Attachment (15h) | 001b | | 1 | | |
| Set Features (09h), I/O 컨트롤러 | 000b | | 1 | 1 | |
| Format NVM (80h) | 010b | | 1 | 1 | 1 |
| Virtualization Management (1Ch) | 000b | 1 | | | |
| Sanitize (84h) | 010b | | | | 1 |

- Set Features의 NCC와 NIC는 [쓰기 보호](write-protection-state.md)를 네임스페이스 하나나 여럿에 적용할 수 있기 때문이다. 이 Feature를 지원하지 않는 관리 전용 컨트롤러에서는 0이다.

| I/O 명령 | CSE | LBCC |
|---|---|---|
| Write (01h), Write Uncorrectable (04h), Write Zeroes (08h), Dataset Management (09h) | 000b | 1 |
| Flush (00h), Read (02h), Compare (05h), Verify (0Ch), Reservation 명령 | 000b | |

- 제조사 고유 명령도 지원하면 넣고, 실제 영향대로 표시한다. [공장 진단 명령](factory-diagnostics.md)은 구현된 opcode이면 실행 조건 때문에 지금 막혀 있어도 CSUPP를 1로 한다. 다른 명령의 결과와 달리 Operation Denied는 지원하지 않는다는 뜻이 아니다.

## 리셋 없이 펌웨어를 활성화했을 때

`[제품]` 초기화할 때 로그를 읽어 둔 드라이버와 나중에 읽은 도구가 서로 다르게 판단하지 않게 한다. [CA=011b](firmware-update.md#바로-활성화하기-ca011b)로 활성화한 펌웨어에 새로 생긴 명령이 있을 때이다.

- `[제품]` 다음 리셋 전까지 이 로그의 내용을 활성화하기 전 그대로 둔다. 새 명령의 CSUPP는 0이고, 이미 있던 명령의 영향 비트도 바꾸지 않는다. `[결정]`
- `[제품]` 다음 리셋 전까지 새 명령은 없는 명령으로 처리한다. Invalid Command Opcode로 중단한다. I/O 명령, Admin 명령, 제조사 고유 명령에 모두 적용한다. `[결정]`
- `[제품]` Identify Controller의 능력 값(OACS, ONCS, MDTS 등)도 다음 리셋 전까지 예전 값을 반환하고 지킨다. FR처럼 현재 값을 보고하는 필드는 [identify-controller.md](identify-controller.md#리셋-없이-펌웨어를-활성화했을-때)에 있다.
- `[결정]` "다음 리셋"은 컨트롤러마다 자기에게 일어난 Controller Level Reset이다. 종류는 가리지 않는다. 한 컨트롤러가 리셋되면 그 컨트롤러만 새 로그와 새 명령을 쓴다. 리셋되지 않은 컨트롤러는 예전 그대로이다.
- `[결정]` 리셋 전에 또 활성화하면 처음 활성화하기 전의 내용을 계속 쓴다. 마지막 리셋 때의 내용이 기준이다.
- `[결정]` 새 명령이 아니라 기존 명령에 더해진 옵션이나 새 로그, 새 Feature에는 적용하지 않는다.
- `[결정]` 새 펌웨어에서 **없어진 명령이 있으면 리셋 없이 활성화하지 않는다.** 로그를 예전대로 두면 처리할 수 없는 명령을 지원한다고 알리게 된다. [호스트가 예상하지 못한 동작 변화](firmware-update.md#바로-활성화하기-ca011b)로 보고 Firmware Activation Requires Conventional Reset으로 완료한다.

예: 새 펌웨어에 Verify가 생겼고 컨트롤러 A와 B가 있다.

| 시점 | A의 로그와 Verify | B의 로그와 Verify |
|---|---|---|
| 리셋 없이 활성화한 뒤 | CSUPP=0, Invalid Command Opcode | A와 같음 |
| A에 Controller Reset을 한 뒤 | CSUPP=1, 처리함 | CSUPP=0, Invalid Command Opcode |
| 다음 전원 주기 뒤 | CSUPP=1, 처리함 | CSUPP=1, 처리함 |

## 호스트가 지키는 전제

- 네임스페이스가 여러 컨트롤러에 연결되어 있으면 각 컨트롤러의 호스트가 서로 조율해 CSE의 조건을 맞춘다. (권장) [5.14.1.5] 조율하는 방법은 규격의 범위 밖이다.
- 명령이 capability를 바꿀 수 있으면 끝난 뒤 다시 조회한다. (권장) [5.14.1.5]

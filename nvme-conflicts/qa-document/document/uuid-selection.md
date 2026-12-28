# 공급사 고유 정보의 UUID 선택과 UUID List (CNS 17h)

같은 번호의 공급사 고유 정보(로그, Identify의 공급사 고유 영역 등)에 정의가 여러 개 있을 때, 명령이 UUID로 정의를 고르는 기능이다. [5.15.2.13, 8.24]

이 문서에서 "번호"는 UUID List 안의 자리 번호(UUID Index)이고, "유효한 UUID"는 0h도 NVMe Invalid UUID(FFFFFFFF_FFFFFFFF_7FFFFFFF_FFFFFFFFh)도 아닌 값이다.

## 지원

`[결정]` 모든 컨트롤러(관리 전용과 부 컨트롤러 포함)가 지원한다. 예전에는 지원하지 않는다고 정했으나 [UUID를 지정하지 않은 명령](#uuid를-지정하지-않은-명령)의 제품 규칙이 생겨 바꿨다.

| 대상 | 값 |
|---|---|
| [CTRATT](identify-controller.md#ctratt-바이트-9996) 비트 9 (UUID List) | 1. UUID 선택을 지원하는 명령이 하나라도 있으면 필수이다 [8.24.2] |
| Identify CNS 17h | 지원 [8.24.2] |
| [지원 명령 로그](commands-supported-log.md#형식)의 UUID Selection Supported | 아래 표에서 선택을 지원하는 명령은 1, 나머지는 모두 0 [8.24.2] |

| 명령 | UUID 선택 `[결정]` | UUID Index (CDW14 비트 06:00) |
|---|---|---|
| Get Log Page, Identify | 지원 | [아래](#uuid를-지정한-명령)대로 처리 |
| Get Features, Set Features | 지원하지 않음. 공급사 고유 Feature가 없다 | 무시한다. [5.13, 5.21] |
| 나머지 | 지원하지 않음 | 필드가 없다 |

공급사 고유 Feature를 더하면 두 명령도 지원으로 바꾸고 이 문서의 규칙을 그대로 적용한다. `[결정]`

## UUID List의 형식

[Figure 261, 262]

| 바이트 | 내용 |
|---|---|
| 31:00 | 예약. 0h |
| 63:32부터 32바이트씩 | UUID 1~126 |
| 4095:4064 | UUID 127. **반드시 0h이다** |

| 항목 안의 바이트 | 내용 |
|---|---|
| 00 | 비트 1:0은 Identifier Association. 00b 알리지 않음, 01b PCI Vendor ID의 공급사, 10b PCI Subsystem Vendor ID의 공급사. 비트 7:2는 0h |
| 15:01 | 예약. 0h |
| 31:16 | UUID |

- 유효한 UUID가 하나 이상 있어야 하고, UUID 1은 0h가 아니어야 한다.
- 0h인 UUID는 목록의 끝이다. 중간을 0h로 비우지 않는다.
- `[결정]` 모든 컨트롤러가 같은 목록을 보고한다. 예외는 [리셋 없이 펌웨어를 활성화했을 때](#펌웨어를-활성화할-때)이다.

### 우리 제품의 목록

| 번호 | UUID | Identifier Association | 정의한 곳 |
|---|---|---|---|
| 1 | `631ee9d9-3e15-46e1-90e9-00a7e43e3393` `[결정]` | 01b `[결정]` | 우리 회사(NVM subsystem 제조사) |

- `[결정]` 이 값은 이 요구사항을 쓰면서 무작위로 만든 RFC 4122 버전 4 UUID이다. 드라이브마다 다른 값이 아니라 정의를 가리키는 값이므로 모든 제품과 펌웨어에서 같은 값을 쓰고 바꾸지 않는다. 제조 도구 등 이 정의를 쓰는 쪽에도 알린다.
- UUID는 적힌 순서대로 바이트 16부터 넣는다(RFC 4122의 바이트 순서). [7.10.6] 바이트 31:16을 낮은 바이트부터 적으면 63 1E E9 D9 3E 15 46 E1 90 E9 00 A7 E4 3E 33 93이다. `[결정]` NVMe Invalid UUID도 같은 방법으로 FFh 8개, 7Fh, FFh 7개이다.

UUID 1의 정의가 있는 정보는 다음과 같다. `[결정]` 이 요구사항이 형식을 정한 공급사 고유 정보 전부이다. 공급사 고유 정보를 더하면 이 표에도 더한다.

| 명령 | 정보 |
|---|---|
| Get Log Page | C7h, D3h, D4h, D5h, D6h, DBh. 규격 로그 가운데 공급사 고유 부분이 있는 06h, 07h, 08h, 0Dh |
| Identify | [CNS 01h](identify-vendor-fields.md), [CNS 00h와 11h](identify-namespace.md) |

- `[결정]` 지금은 모든 정보의 정의가 하나이고, 정의가 둘 이상인 정보는 없다. 그래도 아래 규칙은 여러 개일 때도 맞게 구현하고, 시험용 목록으로 시험한다. 정의를 더하면 목록과 이 표에 더한다.
- 같은 정보의 새 정의를 만들면 새 UUID를 준다. 이미 있는 UUID의 정의는 바꾸지 않는다. `[결정]`

## UUID를 지정한 명령

UUID Index가 0h가 아닌 Get Log Page와 Identify에 적용한다. [8.24.2]

| UUID Index가 가리키는 값 | 처리 |
|---|---|
| 유효한 UUID이고, 요청한 정보에 그 UUID의 정의가 있음 | 그 정의로 처리한다 |
| 유효한 UUID이지만, 요청한 정보에 그 UUID의 정의가 없음 | Invalid Field in Command로 중단 |
| 0h (목록의 끝을 넘은 번호와 127 포함) | Invalid Field in Command로 중단 |
| NVMe Invalid UUID | Invalid Field in Command로 중단 |

- `[결정]` 공급사 고유 부분이 없는 정보(예: 로그 02h, CNS 02h)도 "정의가 없음"이다. 0h가 아닌 UUID Index가 오면 중단한다.
- 규격이 정한 부분은 어느 UUID를 골라도 같다. UUID는 공급사 고유 부분의 정의만 고른다. `[결정]`
- Persistent Event 로그(0Dh)는 예외이다. 유효한 UUID이면 언제나 처리하고, 그 UUID의 공급사가 정의한 이벤트와 우리 회사가 정의한 이벤트를 [모두 반환한다](persistent-event-vendor.md#uuid-index). [5.14.1.13.1.14]
- 검사하는 순서는 [Get Log Page](get-log-page.md#검사-순서)와 [Identify](identify.md#공통-규칙)에 있다.

## UUID를 지정하지 않은 명령

UUID Index가 0h이면 UUID를 지정하지 않은 것이다. 컨트롤러는 중단하지 않고 공급사 고유 정보를 반환해야 한다. 어느 정의를 쓸지는 규격이 제조사에 맡긴다. [8.24.2, 8.24.3.1]

- `[제품]` 요청한 정보에 대해 우리 제품이 지원하는 정의 가운데 **UUID List에서 번호가 가장 큰 유효한 항목의 정의**로 처리한다. 제조 도구는 번호를 지정하지 않는다. 펌웨어를 갱신한 뒤에도 목록 끝에 추가된 최신 정의를 읽게 하기 위해서다.
- `[제품]` NVMe Invalid UUID로 바뀐 항목과, 다른 정보의 정의만 있는 항목은 건너뛴다.
- `[제품]` **누가 정의했는지는 따지지 않는다.** 우리 회사의 UUID로 좁히지 않는다. 같은 정보의 고객사 정의가 더 큰 번호에 있으면 고객사의 정의로 처리한다.

예: 1번 A, 2번 NVMe Invalid UUID, 3번 B, 4번 C이고, 어떤 로그 X의 정의는 A와 B에만 있다.

| 로그 X를 읽는 UUID Index | 결과 |
|---|---|
| 0h | B의 정의 |
| 1 | A의 정의 |
| 2 | Invalid Field in Command. NVMe Invalid UUID이다 |
| 3 | B의 정의 |
| 4 | Invalid Field in Command. X에 C의 정의가 없다 |
| 5 | Invalid Field in Command. 목록의 끝을 넘었다 |

## 펌웨어 이미지를 만들 때의 목록

번호만 기억하는 호스트가 엉뚱한 정의를 받지 않게 한다. 규격의 권장(should)이며 그대로 따른다. `[결정]` [8.24.2]

- 새 UUID는 목록의 **끝에** 더한다.
- 없애는 UUID는 같은 자리에서 NVMe Invalid UUID로 바꾼다. 빼고 앞으로 당기지 않는다.
- NVMe Invalid UUID로 바꾼 자리에 유효한 UUID를 다시 넣지 않는다.
- 목록을 줄이거나 없애지 않는다.
- `[결정]` 출하 이미지를 만드는 과정에서 이전 출하 이미지의 목록과 비교해 이 규칙을 검사한다.

## 펌웨어를 활성화할 때

활성화할 이미지의 목록을 실행 중인 이미지의 목록과 자리마다 비교한다. 버전 번호의 규칙으로 판단해도 된다. [8.24.2]

| 활성화할 이미지의 목록 | 리셋 없이 활성화 (CA=011b) |
|---|---|
| 같거나 끝에 더하기만 함 | 할 수 있다 |
| 유효한 UUID나 NVMe Invalid UUID가 있던 자리에 **다른 유효한 UUID**가 있음 | **할 수 없다. 리셋이 필요하다** [8.24.2] |
| 유효한 UUID를 NVMe Invalid UUID로 바꿈, 목록이 짧아짐 | 할 수 없다 `[결정]`. 아래처럼 예전 목록을 지킬 수 없다 |

- 할 수 없으면 [예전 값대로 동작할 수 없는 펌웨어](identify-controller.md#리셋-없이-펌웨어를-활성화했을-때)와 똑같이 처리한다. CA=011b는 Firmware Activation Requires Conventional Reset으로 완료하고, 포트가 둘 이상인 제품은 Firmware Activation Requires NVM Subsystem Reset으로 한다. CA=001b와 010b는 Firmware Activation Requires NVM Subsystem Reset이다.
- **목록이 바뀌어 영향을 받는 모든 컨트롤러가 활성화와 함께 리셋되어야 한다.** [8.24.2] 이미지는 모든 컨트롤러에 함께 적용되므로 위 상태를 쓴다. 일부 컨트롤러만 리셋된 채 이런 이미지로 바뀌면 안 된다.
- `[결정]` 리셋 없이 활성화했으면 컨트롤러마다 [다음 리셋](commands-supported-log.md#리셋-없이-펌웨어를-활성화했을-때) 전까지 CTRATT 비트 9, UUID List, UUID Selection Supported, UUID를 지정하지 않은 명령에 쓰는 정의를 모두 예전대로 둔다. 도구가 로그를 나누어 읽는 도중에 형식이 바뀌면 안 된다. 최신 정의는 리셋된 뒤부터 읽힌다.

## 호스트가 지키는 전제

- 특정 정의가 필요하면 UUID List에서 UUID의 번호를 찾아 UUID Index에 넣는다. 0h로 보내면 펌웨어를 갱신한 뒤 형식이 달라지거나 고객사의 정의가 올 수 있다.

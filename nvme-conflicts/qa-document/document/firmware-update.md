# 펌웨어 갱신

Firmware Image Download(11h)로 이미지를 받고 Firmware Commit(10h)으로 슬롯에 저장하거나 활성화한다. [5.11, 5.12, 8.1] 이미지를 올리지 못했을 때와 거듭 실패한 이미지를 막는 규칙은 [firmware-load-failure.md](firmware-load-failure.md)에, Boot Partition의 읽기와 잠금은 [boot-partition.md](boot-partition.md)에 있다.

## 슬롯과 지원 보고

- 펌웨어 슬롯은 NVM subsystem의 모든 컨트롤러가 공유하고, 같은 이미지를 모든 컨트롤러에 적용한다. [5.11]

| Identify Controller 필드 | 값 | 뜻 |
|---|---|---|
| FRMW (바이트 260) | 19h `[결정]` | 슬롯 4개(비트 3:1), 슬롯 1은 읽기 전용(비트 0), 리셋 없는 활성화 지원(비트 4) |
| FWUG (바이트 319) | 01h `[결정]` | 받는 단위와 정렬은 4 KiB |
| MTFA (바이트 271:270) | 리셋 없이 활성화할 때 명령 처리를 멈추는 최대 시간의 실측값. 100 ms 단위. 0h로 두지 않는다 `[결정]` | [아래](#mtfa에-넣는-시간) |

### MTFA에 넣는 시간

- `[결정]` 실측값에는 [새 이미지가 실패해 이전 이미지로 돌아가는](firmware-load-failure.md) 시간도 넣는다. 이때도 명령 처리가 멈춰 있다.
- [멈추기 전의 유예 시간](#멈추기-전에-알리고-기다리기)은 넣지 않는다. MTFA는 명령 처리를 멈추는 최대 시간이고, 유예 시간에는 명령을 처리한다. `[제품]` [Figure 251]

### 슬롯

- `[결정]` 슬롯을 4개로 한 것은, 읽기 전용, 실행 중, 활성화 대기 슬롯을 [모두 빼도](#컨트롤러가-슬롯-고르기-fs0h) 새 이미지를 넣을 슬롯이 늘 하나 남게 하기 위해서다. 슬롯 1에는 공장에서 넣은 기본 이미지를 둔다.
- [Firmware Slot Information 로그](firmware-slot-log.md)(LID 03h)의 AFI 비트 2:0은 실행 중인 이미지를 읽어 온 슬롯, 비트 6:4는 다음 Controller Level Reset에서 활성화할 슬롯이다. [5.14.1.3] 이 문서의 "실행 중인 슬롯"과 "활성화 대기 슬롯"은 이 둘이다.
- 활성화 대기 슬롯에 있는 이미지의 버전은 [Identify Controller 바이트 3087:3080](identify-vendor-fields.md#활성화를-기다리는-펌웨어-바이트-30873080)에도 보고한다. `[제품]` 필요한 리셋의 종류도 바이트 3088에 함께 보고하므로 비휘발성으로 저장한다. `[결정]`
- `[결정]` 활성화 대기 슬롯은 비휘발성으로 저장한다. AFI와 FRS1~FRS7은 Firmware Commit의 CQE를 올리기 전에 갱신한다.

## 이미지 받기 (Firmware Image Download)

- NUMD(CDW10)는 dword 수(0's based), OFST(CDW11)는 이미지 시작부터의 dword 오프셋이다. 이미지의 시작 조각은 OFST가 0h이다. [5.12]
- 여러 조각으로 나누어 받는다. 펌웨어 조각은 순서가 바뀌어 와도 받는다. [5.12]
- NUMD나 OFST가 FWUG에 맞지 않으면 Invalid Field in Command로 중단한다. `[결정]` 규격은 맞지 않는 갱신이 실패할 수 있다고만 한다(may). [5.12, 8.1] `[결정]` 이미지의 마지막 조각도 4 KiB에 맞춘다.
- 이미 받은 조각과 범위가 겹치면 Overlapping Range로 중단하고 그 조각은 받지 않는다. `[결정]` 규격에서는 선택(may)이다. [5.12]
- `[결정]` 이미지가 들어갈 수 있는 크기(Boot Partition 크기인 16 MiB)를 넘는 범위이면 Invalid Field in Command로 중단한다.
- 받기만 해서는 활성화하지 않는다. 받는 동안에도 다른 Admin 명령과 I/O 명령을 처리한다. [5.12]

### 받은 이미지 버리기

- **Firmware Commit이 완료된 뒤 처음 처리하는 Firmware Image Download는 받아 둔 조각이 남아 있으면 모두 버리고 새로 받기 시작한다.** [5.12, 8.1]
- **받은 뒤 Firmware Commit이 완료되기 전에 리셋이 일어나면 받은 조각을 모두 버린다.** [5.12, 8.1] 그 컨트롤러에 일어난 모든 종류의 Controller Level Reset이 해당한다. `[결정]` Firmware Commit을 처리하는 중이었어도 같다. 이미 슬롯에 저장을 마친 이미지는 조각이 아니므로 남는다.
- `[결정]` Firmware Commit이 어떤 상태로든 완료되면 받아 둔 조각을 더 쓰지 않는다. 다시 저장하려면 처음부터 받아야 한다. 규격이 "마지막 Firmware Commit 뒤에 받은 이미지"가 있는지로 동작을 나누기 때문이다. [8.1]
- `[결정]` 받은 조각은 컨트롤러마다 따로 둔다. Firmware Commit은 같은 컨트롤러로 받은 이미지만 쓰고, 다른 컨트롤러의 리셋으로 버리지 않는다. 다른 컨트롤러의 Firmware Commit이 성공하면 [버린다](#다른-컨트롤러의-조각-버리기).

### 다른 컨트롤러의 조각 버리기

`[제품]` 관리 도구 둘이 서로 모르고 동시에 갱신해도 조각이 섞이지 않고 먼저 끝난 쪽이 남아야 한다. **한 컨트롤러의 Firmware Commit이 성공하면 그 컨트롤러가 받은 조각만 쓰고, 같은 NVM subsystem의 나머지 컨트롤러가 받아 둔 조각은 모두 버린다.**

- `[제품]` "성공"은 **새 이미지를 펌웨어 슬롯에 저장하는 Firmware Commit이 성공한 것**이다. 리셋이 필요하다는 상태도 저장은 된 것이므로 성공으로 본다.

| Firmware Commit | 다른 컨트롤러의 조각 |
|---|---|
| CA=000b, 001b, 받은 이미지가 있는 011b가 Successful Completion으로 끝남 | 버린다 `[제품]` |
| 저장하고 Firmware Activation Requires Conventional Reset, NVM Subsystem Reset, Controller Level Reset 상태로 끝남 | 버린다 `[제품]` |
| 저장하고 Firmware Activation Requires Maximum Time Violation 상태로 끝남 | 버린다. 역시 저장되었고 리셋으로 활성화해야 한다 `[결정]` |
| CA=011b가 저장한 뒤 [실행에 실패해](firmware-load-failure.md) Invalid Firmware Image로 끝남 | 그대로 둔다 `[제품]` |
| CA=110b로 Boot Partition에 저장함 | 그대로 둔다 `[제품]` |
| 저장하지 않고 중단됨(예: 검증 실패) | 그대로 둔다 |
| 받은 이미지를 쓰지 않음(CA=010b, 111b, 받은 이미지가 없는 011b) | 그대로 둔다 `[제품]` |

- `[결정]` 버리는 때는 성공이 정해진 때이다. 어느 경우든 CQE를 올리기 전에, 그리고 다음 Firmware Commit을 처리하기 전에 버린다.
  - 바로 활성화하지 않으면 슬롯에 저장을 확정한 때
  - CA=011b로 바로 활성화하면 **새 이미지가 실행에 성공한 때**. 그 전까지(유예 시간과 명령 처리를 멈춘 동안 포함) 다른 컨트롤러의 조각을 보존하고, 실패해서 이전 이미지로 돌아온 뒤에도 그대로 쓸 수 있게 한다.
- `[결정]` 성공이 정해지기 전에 명령을 받은 컨트롤러가 리셋되어 저장을 그만두면 다른 컨트롤러의 조각을 버리지 않는다. 이미 활성화를 알려서 [리셋되어도 활성화를 계속하면](#멈추기-전에-알리고-기다리기) CQE는 없어도 실행에 성공한 때 버린다.
- `[결정]` 버리는 때에 처리 중이던 Firmware Image Download의 데이터도 함께 버린다. 그 명령은 평소대로 성공으로 완료한다.
- `[결정]` 받는 동안에는 펌웨어용인지 Boot Partition용인지 알 수 없으므로 가리지 않고 버린다.
- `[결정]` 버렸다고 호스트에 따로 알리지 않는다. 그 뒤에 온 Firmware Image Download는 빈 상태에서 받는다. 이어서 보내던 호스트의 Firmware Commit은 이미지에 빈 곳이 있어 Invalid Firmware Image로 끝난다.
- `[결정]` 처음부터 다시 받은 이미지는 새 갱신으로 보고 평소대로 저장한다.
- `[결정]` 조각을 버린 컨트롤러에 새 조각 없이 CA=011b가 오면 **슬롯에 있던 이미지를 활성화하지 않고 Invalid Firmware Image로 중단한다.** 호스트는 자기가 받은 이미지를 활성화하려던 것이다. 이를 위해 받은 조각을 이 규칙으로 버렸다는 사실을 컨트롤러마다 기억하고, 그 컨트롤러에서 다음 Firmware Commit이 완료되거나 Controller Level Reset이 일어나면 지운다. 두 번째로 보낸 CA=011b는 평소대로 슬롯의 이미지를 활성화한다. 8.1절은 마지막 Firmware Commit 뒤에 받은 이미지가 없을 때 슬롯의 이미지를 활성화하게 하는데, 이 컨트롤러는 받은 이미지가 있었으므로 그 조건에 해당하지 않는다고 본다.

| 상황 | 결과 |
|---|---|
| A와 B가 이미지를 다 받았고 A의 CA=001b가 성공. 이어서 B가 CA=001b | A의 이미지가 남는다. B는 Invalid Firmware Image |
| 위와 같고 B가 CA=011b | B는 Invalid Firmware Image. 아무것도 활성화하지 않는다 |
| B가 절반을 받은 때 A가 성공. B가 나머지 절반을 보내고 CA=001b | B는 Invalid Firmware Image. 앞 절반이 비어 있다 |
| A의 Firmware Commit이 검증에 실패. 이어서 B가 CA=001b | B의 이미지를 저장한다 |
| A의 CA=011b가 저장한 뒤 실행에 실패. 이어서 B가 CA=001b | B의 이미지를 저장한다 |
| A가 CA=110b로 Boot Partition을 갱신. 이어서 B가 CA=001b | B의 이미지를 저장한다 |
| A와 B의 Firmware Commit이 함께 옴 | 하나씩 처리한다. 먼저 성공한 쪽이 남고 나머지는 Invalid Firmware Image |

## Firmware Commit

CDW10 [5.11]

| 비트 | 필드 | 뜻 |
|---|---|---|
| 31 | BPID | CA=110b, 111b에서 쓸 Boot Partition. 나머지에서는 무시 |
| 05:03 | CA | 아래 표 |
| 02:00 | FS | 쓸 슬롯. 0h이면 [컨트롤러가 고른다](#컨트롤러가-슬롯-고르기-fs0h). CA=110b, 111b에서는 무시 |

| CA | 동작 |
|---|---|
| 000b | 받은 이미지를 슬롯에 저장한다. 활성화하지 않는다 |
| 001b | 받은 이미지를 슬롯에 저장하고 다음 Controller Level Reset에서 활성화한다 |
| 010b | 슬롯에 있던 이미지를 다음 Controller Level Reset에서 활성화한다 |
| 011b | 받은 이미지를 슬롯에 있던 이미지와 바꾸고 리셋 없이 바로 활성화한다. 마지막 리셋이나 Firmware Commit 뒤에 받은 이미지가 없으면 **슬롯에 있던 이미지를 검증하고 바로 활성화한다** [5.11, 8.1] 예외는 [다른 컨트롤러 때문에 조각을 버린 경우](#다른-컨트롤러의-조각-버리기)이다 |
| 110b | 받은 이미지로 BPID의 Boot Partition을 바꾼다 |
| 111b | BPID의 Boot Partition을 활성으로 표시하고 BPINFO.ABPID를 갱신한다 |
| 100b, 101b | 예약. Invalid Field in Command로 중단 |

### 검사와 상태

[Admin 명령의 공통 검사](reserved-fields.md#admin-명령의-예약된-비트) 뒤에 위에서부터 검사한다. `[결정]` 순서는 규격이 정하지 않는다.

| 조건 | 상태 [5.11.1] |
|---|---|
| FS가 지원하는 슬롯 수보다 큼. 이미지를 저장하는 동작인데 FS가 읽기 전용 슬롯임. 고를 슬롯이 없음 | Invalid Firmware Slot |
| 잠긴 Boot Partition을 바꾸려 함(CA=110b) | Boot Partition Write Prohibited |
| CA=000b, 001b, 110b인데 받은 이미지가 없음 `[결정]` | Invalid Firmware Image |
| CA=011b인데 [다른 컨트롤러 때문에 조각을 버렸고](#다른-컨트롤러의-조각-버리기) 새로 받은 조각이 없음 | Invalid Firmware Image |
| 받은 이미지가 오프셋 0에서 시작하지 않거나, 빈 곳이 있거나, 검증에 실패함 [8.1] | Invalid Firmware Image |
| 슬롯에 있던 이미지를 쓰는데 이미지가 없거나 검증에 실패함 | Invalid Firmware Image |
| CA=010b나 받은 이미지가 없는 011b로 활성화할 이미지가 그 슬롯에서 [두 번 연달아 실행에 실패해 막힘](firmware-load-failure.md#두-번-연달아-실패한-이미지-막기) `[제품]` | Invalid Firmware Image |
| 제조사가 활성화를 금지한 이미지임(예: 지원하지 않는 이전 버전) | Firmware Activation Prohibited |

- 위 조건으로 중단하면 슬롯, Boot Partition, 활성화 대기 상태를 바꾸지 않는다. `[결정]` 검사를 통과한 CA=011b가 [실행에 실패해](firmware-load-failure.md#이전-이미지로-돌아가기) Invalid Firmware Image로 끝난 경우는 다르다. 이미지는 저장되어 있다.
- `[결정]` 검증은 전자 서명으로 한다. 저장할 때와 활성화할 때 모두 검증한다. 금지할 이전 버전의 기준은 이미지에 담긴 최소 허용 버전으로 정한다.
- 호스트가 실행 중인 슬롯을 직접 지정하면 저장한다. 규격이 허용한다. [8.1]
- `[결정]` 저장 도중 전원이 끊기거나 리셋되어도 슬롯에는 예전 이미지 전체나 새 이미지 전체가 있어야 한다.
- 여러 컨트롤러로 Firmware Commit이 함께 오면 하나씩 처리한다. `[결정]`
- sanitize와 겹칠 때는 [sanitize-command.md](sanitize-command.md#기다리는-동안-상황이-바뀌면)를 따른다.

## 컨트롤러가 슬롯 고르기 (FS=0h)

FS가 0h이면 컨트롤러가 슬롯 1~7 가운데 쓸 슬롯을 고른다. [5.11] 고른 슬롯은 CQE로 알릴 방법이 없다. 호스트는 Firmware Slot Information 로그로 확인한다.

### 새 이미지를 저장할 때

받은 이미지를 슬롯에 저장하는 Firmware Commit(CA=000b, 001b, 받은 이미지가 있는 011b)에만 적용한다. `[제품]` 호스트도 모르는 사이에 되돌아갈 이미지를 덮어쓰지 않게 한다.

1. 다음 슬롯을 뺀다. `[제품]`
   - 실행 중인 슬롯
   - 읽기 전용 슬롯
   - 활성화 대기 슬롯
2. 남은 슬롯 중 **번호가 가장 큰 것**을 고른다. `[제품]` 비어 있는지는 따지지 않는다. `[결정]`
3. 남은 슬롯이 없으면 Invalid Firmware Slot으로 중단한다. 아무 슬롯도 바꾸지 않는다. `[제품]`

| 슬롯 구성 | 실행 중 | 활성화 대기 | 고르는 슬롯 |
|---|---|---|---|
| 1(읽기 전용), 2, 3, 4 | 2 | 없음 | 4 |
| 1(읽기 전용), 2, 3, 4 | 2 | 4 | 3 |
| 1(읽기 전용), 2, 3, 4 | 4 | 없음 | 3 |
| 1(읽기 전용), 2, 3 (슬롯이 3개인 모델) | 2 | 3 | 없음. Invalid Firmware Slot |

### 저장된 이미지를 활성화할 때

CA=010b와 받은 이미지가 없는 011b이다. 위의 규칙을 적용하지 않고 규격대로 컨트롤러가 고른다. `[제품]` [5.11] 덮어쓰는 슬롯이 없으므로 실행 중이거나 활성화 대기 중이거나 읽기 전용인 슬롯도 고를 수 있다.

- `[결정]` 이미지가 가장 최근에 저장된 슬롯을 고른다. 호스트가 FS=0h로 저장한 뒤 FS=0h로 활성화하면 방금 저장한 이미지가 활성화된다.
- `[결정]` 그 슬롯의 이미지가 유효하지 않거나 저장한 적이 없으면 실행 중인 슬롯을 고른다. 호스트가 모르는 옛 버전을 대신 고르지 않는다.
- `[결정]` 그 슬롯의 이미지가 [막혔으면](firmware-load-failure.md#막힌-이미지를-다룰-때) 다른 슬롯을 고르지 않고 Invalid Firmware Image로 중단한다.
- `[결정]` 가장 최근에 저장한 슬롯의 번호는 비휘발성으로 기록한다.

### 호스트가 슬롯을 지정할 때

- FS가 0h가 아니면 위의 규칙을 적용하지 않는다. 활성화 대기 슬롯을 지정해도 저장한다. `[결정]`
- `[결정]` 활성화 대기 슬롯에 CA=000b로 새 이미지를 저장하면 활성화 예약을 지운다. CA=000b로 저장한 이미지는 활성화하지 않아야 하기 때문이다. [5.11]
- `[결정]` 활성화 대기 슬롯은 하나뿐이다. 새로 예약하면 앞의 예약을 대신한다.

## 리셋으로 활성화하기 (CA=001b, 010b)

| 상태 | 활성화하는 때 |
|---|---|
| Successful Completion | 다음 Controller Level Reset. 종류를 가리지 않는다 [5.11.1] |
| Firmware Activation Requires Conventional Reset | 다음 Conventional Reset. 그 전에 Function Level Reset이나 Controller Reset이 일어나면 실행 중이던 이미지로 계속 동작한다 [5.11.1] |
| Firmware Activation Requires NVM Subsystem Reset | 다음 NVM Subsystem Reset. 그 전에 다른 Controller Level Reset이 일어나면 실행 중이던 이미지로 계속 동작한다 [5.11.1] |

- 예전 능력 값대로 동작할 수 없는 이미지(UUID List의 자리에 [다른 유효한 UUID를 넣은 이미지](uuid-selection.md#펌웨어를-활성화할-때) 포함)는 [NVM Subsystem Reset을 요구한다](identify-controller.md#리셋-없이-펌웨어를-활성화했을-때). `[결정]`
- 뒤의 두 상태도 저장과 활성화 예약은 성공한 것이다. 활성화는 해당 리셋까지 계속 대기한다. [5.11.1, 8.1]
- 어느 컨트롤러에 일어난 리셋이든 위 표에 맞으면 활성화한다. Successful Completion으로 끝난 뒤에는 한 컨트롤러의 Function Level Reset이나 Controller Reset으로도 모든 컨트롤러의 펌웨어가 바뀐다. `[제품]` [5.11, 5.11.1]
- 리셋되지 않은 컨트롤러에는 [멈추기 전에 알리고 기다린다](#멈추기-전에-알리고-기다리기). `[제품]`
- 이때 다른 컨트롤러의 명령 처리가 20 ms 넘게 멈출 수 있다. [20 ms 규칙은 활성화를 기다리는 펌웨어가 없을 때만 적용한다](function-level-reset.md#활성화를-기다리는-펌웨어가-있을-때). `[제품]`
- 활성화에 걸리는 시간은 [활성화의 14초 한도](controller-enable-reset.md#capto에-넣어야-하는-시간)에 들어간다.

## 바로 활성화하기 (CA=011b)

- 바로 활성화할 수 없으면 이유에 맞는 상태로 완료한다. [5.11, 5.11.1, 8.1]

| 이유 | 상태 | 이미지 |
|---|---|---|
| Controller Level Reset이 필요함 | Firmware Activation Requires Controller Level Reset | 다음 Controller Level Reset에서 활성화한다 |
| NVM Subsystem Reset이 필요함 | Firmware Activation Requires NVM Subsystem Reset | 다음 NVM Subsystem Reset에서 활성화한다 |
| Conventional Reset이 필요하거나, 활성화하면 호스트가 예상하지 못한 동작 변화가 생김(예: [호환되지 않는 UUID List](uuid-selection.md#펌웨어를-활성화할-때)) | Firmware Activation Requires Conventional Reset | 다음 Conventional Reset에서 활성화한다 |
| 명령 처리를 멈추는 시간이 [MTFA](#mtfa에-넣는-시간)를 넘음 | Firmware Activation Requires Maximum Time Violation | 활성화를 예약하지 않는다. 호스트가 CA=010b 등으로 다시 요청해야 한다 |

- Firmware Activation Requires Controller Level Reset은 CA=011b일 때만 반환한다. 규격의 권장이며 그대로 따른다. `[결정]` [5.11.1]
- `[결정]` 위 상태로 끝나도 받은 이미지는 슬롯에 저장된 것이다.
- 새 펌웨어에 새로 생긴 명령이 있으면 다음 리셋 전까지 [지원 명령 로그를 예전대로 두고 그 명령을 없는 명령으로 처리한다](commands-supported-log.md#리셋-없이-펌웨어를-활성화했을-때). `[제품]` 없어진 명령이 있으면 위 표의 Firmware Activation Requires Conventional Reset으로 완료한다. `[결정]`
- 새 펌웨어의 OACS, MDTS 같은 능력 값이 이전과 다르면 다음 리셋 전까지 [예전 값을 보고하고 지킨다](identify-controller.md#리셋-없이-펌웨어를-활성화했을-때). `[제품]` 예전 값대로 동작할 수 없는 펌웨어이면 [리셋이 필요하다는 상태로 완료한다](identify-controller.md#리셋-없이-펌웨어를-활성화했을-때). `[결정]`
- 명령 처리를 멈추기 전에 [호스트에 알리고 잠깐 기다린다](#멈추기-전에-알리고-기다리기). `[제품]`
- 명령 처리를 멈추는 동안 모든 컨트롤러의 CSTS.PP를 1로 한다. [3.1.6]
- 명령 처리를 멈춘 동안 [Keep Alive 타이머도 멈추고](keep-alive.md#리셋-없이-펌웨어를-활성화할-때), 재개한 뒤 여유를 두고 다시 돌린다. `[제품]`
- `[결정]` 멈춘 동안에도 이미 가져온 명령을 실패시키지 않는다. 큐, Feature 값, 네임스페이스를 유지하고, 끝나면 이어서 처리한다. 새 펌웨어가 이어받지 못한 명령만 예외로 [Command Interrupted로 끝낸다](command-interrupted.md#명령을-끝내는-때).

### 멈추기 전에 알리고 기다리기

`[제품]` 다중 경로를 쓰는 호스트가 다른 컨트롤러로 I/O를 옮길 시간과, 드라이버가 이미 보낸 명령의 시간 제한을 늘릴 시간을 준다. 알리면서 바로 멈추면 이미 보낸 명령이 시간 초과로 처리된다.

1. 활성화할 수 있는지 검사를 모두 마치고 이미지를 슬롯에 저장한다. 실패하면 알리지 않고 끝낸다. `[결정]`
2. 영향을 받는 모든 컨트롤러가 Firmware Activation Starting 비동기 이벤트(Notice, 01h, 로그 03h)를 보낸다. Asynchronous Event Configuration의 비트 9가 1인 컨트롤러만 보낸다. [5.2.1, 5.21.1.11, 8.1]
3. **T_grace** 동안 모든 컨트롤러가 I/O 명령과 Admin 명령을 새로 온 것까지 평소대로 가져와 처리한다. 예외는 아래 표의 Sanitize와 Firmware Commit이다. `[결정]` 명령을 처리하고 있으므로 CSTS.PP는 0이다. `[제품]` [3.1.6] T_grace는 이벤트를 알리는 AER의 CQE를 올린 때부터 100 ms이다. `[제품]` 드라이버가 시간 제한을 늘리는 데는 모든 명령을 20 ms 더 처리하면 충분하고, I/O는 100 ms 동안 처리해야 한다. `[제품]` `[결정]` 둘을 나누지 않고 I/O와 Admin 명령 모두 100 ms 동안 처리한다. 드라이버 종류에 따라 다르게 동작하지 않는다.
4. CSTS.PP를 1로 하고 명령 처리를 멈춘 뒤 활성화한다. MTFA는 이때부터 잰다.
5. 새 이미지로 명령 처리를 다시 시작하고 CSTS.PP를 0으로 한다. AFI를 갱신한 뒤 Firmware Commit의 CQE를 올린다. `[결정]` 새 이미지가 실행에 실패하면 [이전 이미지로 돌아간다](firmware-load-failure.md#이전-이미지로-돌아가기).

T_grace를 재는 방법

- `[결정]` 여러 컨트롤러가 알리면 컨트롤러마다 자기 CQE를 올린 때부터 재고, **모두 100 ms가 지난 뒤** 함께 멈춘다. 늦게 알린 컨트롤러의 호스트도 100 ms를 온전히 받아야 한다.
- `[결정]` 유예 시간이 끝나기 전에 보관했던 이벤트를 알리면(예: AER이 새로 옴) 그 컨트롤러도 그때부터 100 ms를 잰다. 한 번의 활성화에서 컨트롤러마다 한 번만 알리므로 한없이 늘어나지 않는다.
- `[결정]` 이벤트를 알린 컨트롤러가 하나도 없으면 기다리지 않고 4로 간다. 비트 9가 꺼져 있거나, 대기 중인 AER이 없거나, Notice 유형이 [가려졌거나](async-event-reporting.md#용어), CQE를 올릴 수 없는 경우이다. 알릴 수 있게 될 때까지 기다리면 활성화가 한없이 미뤄질 수 있고, 알리지 않은 호스트는 기다려 주어도 I/O를 옮기지 않는다. 보관한 이벤트는 나중에 알린다.
- `[결정]` I/O가 없어도 T_grace를 줄이지 않는다.

T_grace 동안 생기는 일 `[결정]`

| 일 | 처리 |
|---|---|
| T_grace가 끝났는데 처리 중인 명령이 남음 | 더 기다리지 않는다. 명령을 유지했다가 활성화가 끝나면 이어서 처리한다 |
| Firmware Commit에 Abort | 중단하지 않는다. 이미 활성화를 알렸다 |
| 어느 컨트롤러의 Controller Level Reset이나 셧다운 | 활성화를 취소하지 않는다. T_grace도 그대로 잰다. Firmware Commit을 받은 컨트롤러가 리셋되면 CQE만 올리지 않는다. 이미지는 1에서 슬롯에 저장했으므로 [리셋으로 버리는 조각](#받은-이미지-버리기)이 아니다 |
| Sanitize 명령, 다른 Firmware Commit | 활성화가 끝난 뒤 검사한다 |
| 전원 차단 | 활성화하지 않는다. 다시 켜면 실행 중이던 이미지로 동작하고, 저장한 이미지는 슬롯에 남는다 |

리셋으로 활성화할 때(CA=001b, 010b)

- 리셋되지 않은 컨트롤러에만 적용한다. 리셋된 컨트롤러는 알릴 AER이 없다.
- `[결정]` 다른 컨트롤러가 T_grace 동안 I/O를 처리하는 사이 리셋된 컨트롤러는 활성화를 기다리며 RDY를 0으로 둔다. T_grace도 [초기화의 14초 한도](controller-enable-reset.md#capto에-넣어야-하는-시간)에 넣는다.
- `[결정]` NVM Subsystem Reset처럼 모든 컨트롤러가 리셋되면 알리지도 기다리지도 않는다.

| 상황 | 결과 |
|---|---|
| 컨트롤러 A, B에 AER이 대기 중이고 비트 9가 켜짐 | 0 ms에 A와 B에 알리고 I/O를 계속 처리한 뒤 100 ms에 멈춘다 |
| A에는 0 ms에, B에는 AER이 늦게 와서 60 ms에 알림 | 160 ms에 A와 B를 함께 멈춘다 |
| A에는 알렸고 B는 비트 9가 꺼짐 | A에 알린 때부터 100 ms 뒤 A와 B를 함께 멈춘다 |
| A와 B 모두 비트 9가 꺼짐 | 바로 멈춘다 |

## 이력 남기기

Firmware Commit을 완료할 때마다 Persistent Event Log에 [Firmware Commit 이벤트](persistent-event-types.md#firmware-commit-02h)를, 리셋으로 활성화한 결과는 [Power-on or Reset 이벤트](persistent-event-types.md#power-on-or-reset-04h)에 남긴다. [5.14.1.13.1.2, 5.14.1.13.1.4]

## 이미지를 올리지 못했을 때

이전 이미지나 읽기 전용 기본 이미지로 돌아가고 Firmware Image Load Error로 알린다. [8.1] 같은 슬롯의 같은 이미지가 두 번 연달아 실패하면 더 활성화하지 않는다. `[제품]` [firmware-load-failure.md](firmware-load-failure.md)를 따른다.

## Boot Partition 갱신 (CA=110b)

- 이미지를 받는 방법은 같다. 호스트는 시작부터 순서대로 보내야 한다. [5.12, 8.13.2] `[결정]` 컨트롤러는 순서를 따로 검사하지 않고 Firmware Commit에서 전체를 검사한다.
- `[결정]` 이미지가 Boot Partition보다 작으면 나머지를 0h로 채운다. 펌웨어 이미지용 서명 검증은 적용하지 않는다.
- 저장 중에 오류, 리셋, 전원 차단이 일어나면 옛 내용과 새 내용이 섞일 수 있다. [8.13.2]
- 쓰는 중에 이 Boot Partition을 잠그는 요청이 와도 쓰기를 멈추지 않는다. 끝까지 쓰고 CQE를 올린 다음에 잠근다. 잠금이 기다리는 동안 새로 온 CA=110b는 미룬다. `[제품]` [rpmb.md](rpmb.md#쓰는-중인-boot-partition을-잠글-때)

## 호스트가 지키는 전제

- 조각끼리 범위가 겹치지 않고 FWUG에 맞게 보낸다. (권장) [5.12, 8.1]
- Boot Partition을 갱신할 때는 이미지를 시작부터 순서대로 보낸다. (필수) [5.12, 8.13.2]
- Boot Partition은 활성으로 표시하기(CA=111b) 전에 [내용을 읽어](boot-partition.md) 검증한다. (권장) [8.13.2]
- Boot Partition과 펌웨어를 동시에 갱신하지 않는다. (권장) [5.12] 컨트롤러마다 받는 공간이 하나이므로, 섞어 보내면 겹친 조각이 Overlapping Range로 중단되거나 Firmware Commit이 실패한다.
- 펌웨어 이미지 여러 개를 동시에 갱신하지 않는다. (권장) [8.1] 여러 컨트롤러로 동시에 갱신하면 [먼저 성공한 쪽만 남는다](#다른-컨트롤러의-조각-버리기).
- 이미지를 받은 뒤 다른 이미지를 받기 전에 Firmware Commit을 보낸다. [5.12, 8.1]

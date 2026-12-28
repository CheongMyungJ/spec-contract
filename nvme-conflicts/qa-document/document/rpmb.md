# RPMB

인증된 명령으로만 쓸 수 있는 저장 공간(RPMB)과, 쓰기 보호와 Boot Partition 보호를 제어하는 Device Configuration Block을 다룬다. Permanent Write Protect와 Write Protect Until Power Cycle을 지원하려면 Namespace Write Protection Authentication Control이 있어야 한다. [8.19.1]

이 문서에서 "인증 쓰기"는 데이터 쓰기(0003h)와 DCB 쓰기(0006h)이다.

## 지원 범위

RPMB target을 **N_rpmb**개(target 0부터) 지원한다. `[결정]` NVM subsystem의 모든 컨트롤러가 공유한다.

- `[결정]` N_rpmb는 **2**(target 0과 1)이다. target 0이 아닌 target이 있어야 하는 제품 규칙을 만족하는 가장 작은 수이다. 예전에는 1개로 정했으나 [target 0이 아닌 target의 제품 규칙](#authentication-key-기록)이 생겨 바꿨다. 1~7에서 바꿀 수 있게 구현한다.
- 각 target은 키, Write Counter, Data Area를 따로 가지며 서로 독립으로 동작한다. 한 target의 요청이 늦어져도 다른 target의 요청은 처리한다. [8.10] Device Configuration Block은 target 0에만 있다.

Identify Controller의 RPMBS(바이트 315:312)는 다음과 같다. [5.15.2.2]

| 비트 | 필드 | 값 | 의미 |
|---|---|---|---|
| 31:24 | Access Size | 00h | 한 번에 512바이트 한 단위 |
| 23:16 | Total Size | 00h | RPMB Data Area 128 KiB |
| 15:06 | 예약 | 0h | |
| 05:03 | Authentication Method | 000b | HMAC SHA-256 |
| 02:00 | Number of RPMB Units | 010b | target 2개. N_rpmb와 같은 값 |

- RPMBS가 0이 아니므로 모든 컨트롤러가 Security Send와 Security Receive를 지원한다. [5.15.2.2]
- RPMB는 네임스페이스에 속하지 않는다. RPMB용 명령의 NSID는 0h이고 사용하지 않으므로, 네임스페이스가 쓰기 보호되어 있어도 RPMB 명령은 정상 처리한다. [8.10]
- sanitize가 진행 중이거나 실패 상태이면 Security Send와 Security Receive는 [sanitize-operation.md](sanitize-operation.md#진행-중과-실패-상태의-명령-제한)에 따라 중단한다.

## 비휘발성으로 저장하는 내용

[8.10, Figure 467, Figure 470] 표의 처음 세 가지는 target마다 따로 있고, DCB와 DCB용 Write Counter는 target 0에만 있다.

| 내용 | 크기 | 규칙 |
|---|---|---|
| Authentication Key | 32바이트 | 한 번만 쓸 수 있다. 지우거나 읽을 수 없다 |
| Write Counter | 4바이트 | 제조 후 0. 인증된 데이터 쓰기가 성공할 때마다 1 늘린다. 초기화할 수 없고 FFFFFFFFh에서 더 늘리지 않는다 |
| RPMB Data Area | 128 KiB | 인증된 명령으로만 쓴다 |
| Device Configuration Block(DCB) | 512바이트 | 아래 표 |
| DCB용 Write Counter | 4바이트 | 위의 Write Counter와 별개이다. DCB 쓰기가 성공할 때마다 1 늘린다. 초기화와 만료 규칙은 같고, 값은 DCB 읽기(0007h)로 읽는다 |

- `[결정]` 인증 쓰기가 바꾸는 내용(Data 또는 DCB, Write Counter)은 한꺼번에 저장한다. 도중에 전원이 끊기거나 리셋되면 모두 새 값이거나 모두 이전 값이다. 비휘발성으로 저장한 뒤에 Security Send를 완료한다.

| DCB 바이트 | 필드 |
|---|---|
| 00 | Boot Partition Protection Enable |
| 01 | Boot Partition Lock |
| 02 | Namespace Write Protection Authentication Control |
| 511:03 | 예약 |

### Namespace Write Protection Authentication Control (바이트 02)

| 비트 | 0일 때 | 1일 때 |
|---|---|---|
| 7:2 | 예약 | 예약 |
| 1 | Permanent Write Protect로 바꾸는 Set Features를 실패시킨다 | 처리한다 |
| 0 | Write Protect Until Power Cycle로 바꾸는 Set Features를 실패시킨다 | 처리한다 |

- 전원을 껐다 켜거나 Controller Level Reset이 일어나면 비트 1:0을 00b로 지운다. [8.10] `[결정]` DCB를 공유하므로 어느 컨트롤러가 리셋되어도 지운다.
- 이 비트는 전환을 허용할 뿐이다. 이미 적용된 보호 상태에는 영향을 주지 않는다.
- 실패시킬 때의 상태는 Feature Not Changeable이다. [5.21.1.29] 다른 검사와의 순서는 [write-protection-state.md](write-protection-state.md#set-features와-get-features-fid-84h)에 있다.
- Namespace Write Protection을 지원하지 않는 모델이면 이 바이트는 항상 0h이다. [8.10] `[결정]` 0이 아닌 값을 쓰려는 요청은 Result 08h로 실패시킨다.

### Boot Partition 관련 바이트

- Boot Partition과 RPMB를 모두 지원하는 컨트롤러는 Boot Partition Protection도 지원해야 한다. [8.13.3] 우리 제품은 [Boot Partition을 지원](boot-partition.md#지원-범위)하므로 바이트 00과 01을 구현한다.
- 바이트 00의 비트 0이 1이면 Boot Partition Protection이 켜진 것이다. 비트 7:1은 예약이다. [8.10]
- 바이트 01의 비트 0은 Boot Partition 0, 비트 1은 Boot Partition 1의 잠금이다. 1이면 잠김, 0이면 풀림이고 따로 바꿀 수 있다. 비트 7:2는 예약이다. [8.10, 8.13.3]
- 보호를 켜기 전에는 바이트 01이 0h이고 두 Boot Partition 모두 풀려 있다. 켜면 둘 다 잠긴 상태가 기본이다. [8.10, 8.13.3] `[결정]` 보호를 켜는 DCB 쓰기에서는 요청에 담긴 바이트 01과 관계없이 03h로 저장한다. 보호를 켜지 않은 채 바이트 01에 0이 아닌 값을 쓰려는 요청은 Result 08h로 실패시킨다.
- 잠긴 Boot Partition은 읽을 수는 있고 바꿀 수는 없다. [boot-partition.md](boot-partition.md#내용이-바뀌는-경우) 참고.
- 이미지를 쓰는 중인 Boot Partition을 잠그는 요청은 [쓰기가 끝난 뒤에 적용한다](#쓰는-중인-boot-partition을-잠글-때). `[제품]`
- 한 번 켠 Boot Partition Protection을 끄려는 DCB 쓰기는 Result 08h로 실패시키고 DCB를 바꾸지 않는다. [8.10.3]
- `[결정]` Boot Partition을 지원하지 않는 모델이면 바이트 00과 01은 항상 0으로 두고, 0이 아닌 값을 쓰려는 요청은 Result 08h로 실패시킨다.

### DCB의 예약된 비트

`[결정]` DCB 쓰기에 담긴 예약된 비트(바이트 00의 비트 7:1, 바이트 01과 02의 비트 7:2, 바이트 511:03)는 0이 아니어도 실패시키지 않고 무시한다. 저장하는 값과 DCB 읽기로 돌려주는 값은 0이다. [데이터 구조 안의 예약된 비트](reserved-fields.md#검사하지-않는-것)의 공통 규칙과 같다. MAC은 받은 512바이트 그대로 계산한다.

## 명령 형식

Security Send로 요청을, Security Receive로 결과를 주고받는다. [5.25, 5.26] 두 명령의 필드 검사, SECP=00h, 처리 중인 Send를 기다리는 규칙은 [security-commands.md](security-commands.md)에 있다.

| 필드 (Command Dword 10) | 값 |
|---|---|
| SECP (31:24) | EAh |
| SPSP1, SPSP0 (23:08) | 0001h |
| NSSF (07:00) | RPMB target. 0 ~ N_rpmb − 1 |

- NSID는 0h이다. [8.10] 0h가 아니면 [Invalid Field in Command로 중단한다](command-format.md#nsid를-쓰지-않는-명령). `[결정]`
- Command Dword 11은 Security Send에서 Transfer Length, Security Receive에서 Allocation Length이다.
- 프레임의 RPMB Target이 NSSF와 다르면 Invalid Field in Command로 중단한다. [8.10] Security Receive에서는 돌려줄 결과의 RPMB Target과 비교한다. `[결정]` 지원하지 않는 target을 가리키는 NSSF는 프레임과 같아도 [중단한다](security-commands.md#필드와-검사).
- `[결정]` TL이 프레임에 필요한 길이(256바이트, 데이터와 DCB 쓰기는 256 + 512 × Sector Count)보다 짧거나 Request Message가 [아래 표](#요청과-응답)와 0005h에 없는 값이면 Invalid Field in Command로 중단한다. 필요한 길이를 넘는 부분은 무시한다.

RPMB Data Frame [8.10, Figure 471]

| 바이트 | 필드 |
|---|---|
| 190:00 | Stuff Bytes. MAC 계산에 넣지 않는다 |
| 222:191 | Authentication Key 또는 MAC (32바이트) |
| 223 | RPMB Target |
| 239:224 | Nonce |
| 243:240 | Write Counter |
| 247:244 | Address |
| 251:248 | Sector Count (512바이트 단위) |
| 253:252 | Result |
| 255:254 | Request/Response Message |
| 256부터 | Data (512 × Sector Count 바이트. 없을 수 있음) |

- MAC은 프레임의 바이트 223~255와 Data를 순서대로 이어 HMAC SHA-256으로 계산한다. 키는 저장된 Authentication Key이다. [8.10.1]
  - `[결정]` DCB 쓰기와 읽기에도 똑같이 계산한다. 8.10.3절과 8.10.4절은 일부 필드만 나열하지만 8.10.1절의 일반 규칙을 따른다.
- `[결정]` 그 요청에서 쓰지 않는 필드(예: 쓰기의 Nonce, 모든 요청의 Result)는 0이 아니어도 실패시키지 않는다. MAC을 검사하는 요청에서는 받은 값 그대로 MAC 계산에 넣는다.

### Address와 Sector Count

- `[결정]` Address의 단위는 Sector Count와 같은 **512바이트 sector**이다. 규격은 "Starting address"라고만 하고 단위를 정하지 않았다. [Figure 471] Data Area가 128 KiB이므로 유효한 값은 0~255이다. 예: Address=1은 Data Area의 바이트 512~1023이다. 호스트가 바이트 단위로 잘못 보내지 않도록 이 단위를 제품 문서에 적는다.
- Address부터 Sector Count만큼이 Data Area의 끝을 넘으면 Address 오류(Result 04h)이다. [8.10.2.3, 8.10.2.4] `[결정]` 더한 값이 32비트를 넘어도 처음으로 돌아가 유효해지지 않게 계산한다. [필요한 길이](#명령-형식)도 같다.
- Access Size가 00h이므로 한 요청의 Sector Count는 1이다. [5.15.2.2] `[결정]` 0이거나 1보다 크면 Result 01h로 실패시킨다. DCB 쓰기와 읽기도 같다. [8.10.3, 8.10.4]
- 512바이트보다 많은 데이터는 호스트가 여러 요청으로 나눈다. [8.10.2] `[결정]` 요청마다 완전한 프레임이고 따로 인증한다. 쓰기는 요청마다 Write Counter가 1 늘고, 요청 사이의 원자성은 없다.

## 요청과 응답

| 동작 | 요청 | 응답 | 결과를 받는 순서 |
|---|---|---|---|
| Authentication Key 기록 | 0001h | 0100h | Send(요청), Send(0005h), Receive |
| Write Counter 읽기 | 0002h | 0200h | Send(요청), Receive |
| 데이터 쓰기 | 0003h | 0300h | Send(요청), Send(0005h), Receive |
| 데이터 읽기 | 0004h | 0400h | Send(요청), Receive |
| DCB 쓰기 (target 0만) | 0006h | 0600h | Send(요청), Send(0005h), Receive |
| DCB 읽기 (target 0만) | 0007h | 0700h | Send(요청), Receive |

- 요청한 동작이 끝난 뒤에 Security Send를 성공으로 완료한다. 쓰기가 실패해도 Security Send는 성공으로 완료하고, 실패는 Result로 알린다. [8.10, 8.10.2.3, 8.10.3] 0005h인 Send는 결과를 돌려줄 준비가 된 뒤에 완료한다. [8.10.2.3]
- Security Receive도 요청받은 응답을 모두 전송하기 전에는 성공으로 완료하지 않는다. [8.10]
- 응답에는 요청의 RPMB Target을 넣는다. 읽기 응답에는 요청의 Nonce를 그대로 넣고, 쓰기 응답에는 늘어난 Write Counter를 넣는다. Authentication Key 기록의 응답을 뺀 모든 응답에는 컨트롤러가 계산한 MAC을 넣는다. 해당 없는 필드는 0으로 둔다. [8.10.2, 8.10.3, 8.10.4]
- 데이터 읽기 응답에는 Address, Sector Count, Data를, 데이터 쓰기 응답에는 Address를 넣는다. DCB 읽기 응답에는 Sector Count=01h, DCB용 Write Counter, DCB 512바이트를 넣는다.
- 8.10.3절의 본문은 DCB 쓰기 뒤에 바로 Security Receive를 보내는 것처럼 적었지만, Figure 468과 Figure 476에 따라 0005h를 먼저 보내야 한다. `[결정]` 0005h 없이 보낸 Receive는 [받을 결과가 없는 것](#결과의-보관)으로 처리한다.

실패한 요청의 응답 `[결정]`

| 필드 | 값 |
|---|---|
| Write Counter (쓰기 응답) | 늘지 않은 현재 값. DCB 쓰기이면 DCB용 Write Counter |
| Sector Count, Data (데이터 읽기, DCB 읽기) | 요청의 Sector Count가 1이면 1과 512바이트의 0. 1이 아니면 0h이고 Data가 없다. 읽다 만 데이터를 넣지 않는다 |
| MAC | 성공할 때와 같이 계산한다. 그 target에 키가 없으면(Result 07h) 0h |
| Address, Nonce, RPMB Target | 성공할 때와 같다 |

### 결과의 보관

`[결정]` 결과는 **Security Send를 받은 컨트롤러와 target마다** 따로 보관하고, 그 컨트롤러의 같은 NSSF인 Security Receive로만 돌려준다. RPMB target을 공유하는 다른 컨트롤러의 결과나 다른 target의 결과와 섞이지 않는다. 규격은 여러 target의 요청이 섞여 오는 것을 허용한다. [8.10] 아래 규칙에서 "결과"와 "요청"은 같은 컨트롤러와 같은 target의 것이다.

- SECP=EAh인 새 요청(0005h 제외)을 처리하기 시작하면 이전 결과를 버린다. SECP=EAh인 Send가 중단되면 0005h이든 아니든, 어느 검사에서 걸렸든 이전 결과를 버린다. 호스트가 이전 결과를 새 결과로 믿지 않게 한다.
- 읽기 요청(0002h, 0004h, 0007h)의 결과는 그 Send가 끝나면 받을 수 있다. 쓰기 요청(0001h, 0003h, 0006h)의 결과는 0005h인 Send가 끝나야 받을 수 있다.
- 앞선 요청의 결과가 없는데 0005h가 오면 그 Send를 Command Sequence Error로 중단하고 DNR을 1로 한다.
- 읽기 요청 뒤에 온 0005h는 성공으로 완료하고 결과를 그대로 둔다. 0005h는 다른 모든 요청의 결과를 묻는 데 쓸 수 있다. [Figure 468] 읽기의 흐름도(Figure 473, 475, 477)에는 0005h가 없으므로 보내지 않아도 결과를 받을 수 있다. 예전에는 중단했으나 Figure 468에 맞춰 바꿨다.
- 받을 결과가 없는 Receive는 [Command Sequence Error로 중단한다](security-commands.md#받을-결과가-없을-때).
- 결과를 돌려준 뒤에도 다음 요청이 올 때까지 보관한다. 같은 Receive를 다시 보내면 같은 결과를 준다. Controller Level Reset에서 버린다. [5.25]
- 여러 컨트롤러의 요청은 target에서 하나씩 처리한다. 한 요청의 검사와 기록 사이에 같은 target의 다른 요청이 끼어들지 않는다.

### Authentication Key 기록

0001h 요청은 위에서부터 검사하고, 실패하면 아무것도 기록하지 않는다.

| 순서 | 조건 | Result |
|---|---|---|
| 1 | 그 target에 키가 이미 있음 | 01h `[결정]`. 키를 바꾸지 않는다 |
| 2 | target 0이 아닌데 **target 0에 키가 없음** | **07h** `[제품]`. 받아들이지 않는다 |
| 3 | 저장에 실패함 | 07h |

- `[제품]` 2는 DCB를 지키는 target 0의 키가 빠진 채 출하되는 것을 막기 위한 규칙이다. target 0에 키를 기록한 뒤 같은 요청을 다시 보내면 성공한다.
- 2와 3의 Result가 01h나 05h가 아닌 이유: 규격은 키가 기록되기 전의 target에서 07h만 유효한 값으로 정했다. [Figure 469]
- `[결정]` target 0의 키는 비휘발성으로 저장하기를 마친 때부터 있는 것으로 본다. 그 전에 다른 target의 요청을 검사하면 2로 실패한다.
- 호스트는 target 0의 키를 가장 먼저 기록한다.

| target 0 | target 1 | 요청 | 결과 |
|---|---|---|---|
| 키 없음 | 키 없음 | target 1에 키 기록 | 07h. 기록하지 않음 |
| 키 없음 | 키 없음 | target 0에 키 기록 | 성공 |
| 키 있음 | 키 없음 | target 1에 키 기록 | 성공 |
| 키 있음 | 키 있음 | target 1에 키 기록 | 01h |

### 쓰기 검사 순서

인증 실패가 거듭된 target이면 이 검사를 [3초 늦게 시작한다](#인증-실패가-거듭될-때). `[제품]`

앞에서 실패하면 그 Result로 끝내고 아무것도 기록하지 않으며 카운터도 늘리지 않는다. [8.10.2.3, 8.10.3]

| 순서 | 검사 | 데이터 쓰기 | DCB 쓰기 | 실패할 때 Result |
|---|---|---|---|---|
| 1 | Authentication Key가 기록되어 있음 | 적용 | 적용 | 07h |
| 2 | Write Counter가 만료되지 않음 | 적용 | 적용 | 05h (비트 7도 1) |
| 3 | Address가 범위 안에 있음 | 적용 | - | 04h |
| 4 | [Sector Count](#address와-sector-count)가 1임 | 적용 `[결정]` | 적용 `[결정]` | 01h |
| 5 | MAC이 일치함 | 적용 | 적용 | 02h |
| 6 | Write Counter가 일치함 | 적용 | 적용 `[결정]` | 03h |
| 7 | DCB 내용이 허용됨 | - | 적용 | 08h |

- 모두 통과한 뒤 기록하지 못하면 05h, 그 밖의 오류가 나면 01h이다. [8.10.2.3] `[결정]` DCB 쓰기도 같다. 이때도 Data, DCB, Write Counter는 모두 이전 값으로 남는다.
- DCB 쓰기의 2와 6은 DCB용 Write Counter로 검사한다. [8.10.3]
- `[결정]` DCB 읽기와 쓰기(0006h, 0007h)는 target 0에만 유효하다. 다른 target에 오면 1을 검사한 다음 Result 08h로 실패시킨다. [Figure 468, 469]
- 6을 DCB 쓰기에 적용하는 것은 결정 사항이다. 8.10.3절은 현재 Write Counter를 보내라고만 하고 비교는 적지 않았지만, 비교하지 않으면 예전 요청을 재전송해 영구 보호를 허용할 수 있다.

### 읽기 검사 순서

규격이 정한 것은 Result 값이고 순서는 `[결정]`이다. 앞에서 실패하면 그 Result로 끝낸다. [8.10.2.4, 8.10.4]

| 순서 | 검사 | Write Counter 읽기 (0002h) | 데이터 읽기 (0004h) | DCB 읽기 (0007h) | 실패할 때 Result |
|---|---|---|---|---|---|
| 1 | Authentication Key가 기록되어 있음 | 적용 | 적용 | 적용 | 07h |
| 2 | target 0임 | - | - | 적용 | 08h |
| 3 | Address가 범위 안에 있음 | - | 적용 | - | 04h |
| 4 | Sector Count가 1임 | - | 적용 | 적용 | 01h |
| 5 | 매체에서 읽음 | 적용 | 적용 | 적용 | 06h |
| 6 | 응답의 MAC을 계산함 | 적용 | 적용 | 적용 | 02h |

- 그 밖의 오류는 01h이다.
- 읽기 요청의 MAC은 검사하지 않는다. 호스트는 MAC을 0으로 보낸다. [Figure 473, 475, 477] 키가 없는 호스트도 읽을 수 있으며, 응답의 MAC은 호스트가 검증한다. [8.10.2.4]
- Write Counter가 만료되어도 읽을 수 있다. `[결정]`

### Result

[8.10, Figure 469]

| 비트 | 내용 |
|---|---|
| 15:08 | 예약 |
| 07 | Write Counter가 만료되었으면 1 |
| 06:00 | 00h 성공, 01h 일반 실패, 02h 인증 실패, 03h 카운터 불일치, 04h 주소 오류, 05h 쓰기 실패, 06h 읽기 실패, 07h 키가 기록되지 않음, 08h 잘못된 DCB |

- 키가 기록되기 전에는 그 target에서 07h만 유효하고, 기록된 뒤에는 07h를 쓰지 않는다. [Figure 469]
- `[결정]` 비트 7은 Write Counter가 FFFFFFFFh이면 성공과 실패, 읽기와 쓰기를 가리지 않고 그 target의 모든 응답에서 1이다. DCB 쓰기와 읽기의 응답에서는 DCB용 Write Counter로, 나머지에서는 그 target의 Write Counter로 정한다.

| 상황 | Result |
|---|---|
| Write Counter가 FFFFFFFEh일 때 데이터 쓰기가 성공해 FFFFFFFFh가 됨 | 0080h |
| 그다음 데이터 쓰기 | 0085h. 기록하지 않고 카운터도 그대로 |
| 그다음 데이터 읽기가 성공 | 0080h |
| 그다음 target 0의 DCB 읽기가 성공(DCB용 Write Counter는 만료되지 않음) | 0000h |
- 매체가 읽기 전용이라는 이유로 05h를 반환하지 않는다. [아래](#매체가-읽기-전용일-때) 참고. `[제품]`

## 인증 실패가 거듭될 때

`[제품]` 키를 추측하는 공격의 시도 속도를 늦춘다. 정상 호스트까지 막히므로 target을 잠그지는 않는다. 한 target에서 인증 실패가 **연달아 N_auth번** 나면, 그 뒤로 그 target에 오는 인증 쓰기를 **3초** 늦게 완료한다.

- `[제품]` N_auth는 **5**이다. 5번째 실패까지는 늦추지 않고, 그다음 인증 쓰기부터 늦춘다.
- `[결정]` 세는 것은 MAC이 맞지 않은 인증 쓰기(Result 02h)이다. target마다 모든 컨트롤러의 것을 합쳐 센다. target 0의 데이터 쓰기와 DCB 쓰기는 같은 키를 쓰므로 함께 센다.
- `[결정]` **MAC과 Write Counter가 모두 맞은 인증 쓰기**가 있으면 횟수를 0으로 되돌리고, 그다음 요청부터 늦추지 않는다. 다음으로는 되돌리지도 늘리지도 않는다.
  - Write Counter만 틀린 쓰기(03h). MAC은 맞지만, 예전에 엿들은 요청을 다시 보내기만 해도 만들 수 있다. 되돌리면 공격자가 지연을 없앨 수 있다.
  - MAC을 검사하기 전에 끝난 쓰기(01h, 04h, 05h, 07h, 다른 target의 DCB 쓰기 08h), 읽기 요청, 중단된 Send
- `[결정]` 리셋하거나 전원을 껐다 켜도 횟수를 유지한다. 그러지 않으면 전원만 껐다 켜서 지연을 피할 수 있다. 횟수를 저장한 뒤 Send를 완료한다. N_auth에 이르면 더 세지 않으므로 공격이 이어져도 저장이 늘지 않는다.

늦추는 방법 `[결정]`

- target에서 그 요청의 차례가 된 때부터 3초를 기다린 **다음에** [쓰기 검사](#쓰기-검사-순서)와 기록을 하고 완료한다. 먼저 처리하고 CQE만 늦추면, 다른 컨트롤러로 Write Counter를 읽어 성공했는지 곧바로 알 수 있다.
- 맞는 요청과 틀린 요청을 똑같이 늦춘다. 정상 호스트도 첫 쓰기는 3초 늦지만 성공하고, 그 뒤로는 늦지 않는다.
- 같은 target의 요청은 하나씩 기다린다. 여러 컨트롤러로 동시에 보내도 3초에 한 번만 시도할 수 있다. 여러 컨트롤러가 기다리면 컨트롤러를 돌아가며 하나씩 고른다. 한 컨트롤러가 요청을 쌓아 다른 호스트를 막지 못하게 한다.
- 늦추는 것은 0003h와 0006h뿐이다. 키 기록, 읽기, 결과 요청(0005h)은 따로 늦추지 않지만, 같은 target에서 앞선 인증 쓰기가 끝나기는 기다린다.
- 기다리는 동안 다른 target의 요청, 다른 Admin 명령, I/O를 막지 않는다.
- 기다리는 동안 [Abort](abort.md#이미-처리-중인-명령), 리셋, 셧다운, sanitize로 없어지면 검사도 기록도 하지 않고 횟수도 바꾸지 않는다.

| target 1에 온 인증 쓰기 | 완료 | 연속 실패 |
|---|---|---|
| MAC 틀림 5번 | 바로, 02h | 5 |
| MAC 틀림 | 3초 뒤, 02h | 5(그대로) |
| 전원을 껐다 켠 뒤 MAC 틀림 | 3초 뒤, 02h | 5 |
| MAC은 맞고 Write Counter가 틀림 | 3초 뒤, 03h | 5 |
| 모두 맞음 | 3초 뒤, 성공 | 0 |
| 모두 맞음 | 바로, 성공 | 0 |
| 이 동안 target 0의 인증 쓰기 | 바로 | target 0은 따로 센다 |

## 매체가 읽기 전용일 때

`[제품]` 수명이 끝난 장치에서 데이터를 옮기는 동안에도 호스트가 보안 상태를 갱신할 수 있어야 한다. [매체 문제로 쓰기가 막힌](media-write-block.md) 뒤에도 인증 쓰기를 평소와 똑같이 검사하고 기록한다. **읽기 전용이라는 이유로 Result 05h를 주지 않는다.**

- `[제품]` 막힌 뒤에도 target마다 인증 쓰기를 적어도 **10,000번**(N_ro) 기록할 수 있어야 한다. `[결정]` target 0에서는 데이터 쓰기와 DCB 쓰기를 합친 수이다.
- `[결정]` 이를 위한 자리를 네임스페이스의 용량과 별도로 미리 잡아 두고 다른 용도로 쓰지 않는다. 쓰기를 막는 때에 이 자리는 온전히 남아 있어야 한다. 데이터뿐 아니라 Write Counter, 연속 인증 실패 횟수, 아래의 [이력 이벤트](#이력-남기기)도 이 자리에 기록할 수 있어야 한다.
- `[결정]` N_ro번을 넘겼다고 거절하지 않는다. 기록할 수 있는 한 계속 받고, 실제로 기록을 시도해서 실패했을 때만 05h를 준다.
- `[결정]` 아직 키가 없는 target의 키 기록도 똑같이 받는다.
- 네임스페이스에 대한 쓰기는 그대로 막는다.

## 쓰는 중인 Boot Partition을 잠글 때

`[제품]` Firmware Commit(CA=110b)이 이미지를 쓰는 도중에 잠기면 옛 이미지와 새 이미지가 섞인 채로 잠긴다. 그래서 **쓰던 Firmware Commit을 끝까지 마치고 완료한 다음에 잠근다.**

1. DCB 쓰기를 [검사한다](#쓰기-검사-순서). 실패하면 기다리지 않고 그 Result로 끝낸다. `[결정]`
2. 쓰는 중인 Boot Partition의 잠금이 0에서 1로 바뀌는 요청이면 그 Firmware Commit이 완료되기를 기다린다. 보호를 켜는 요청은 두 Boot Partition을 모두 잠그므로 여기에 든다. `[결정]`
3. DCB 전체를 한꺼번에 저장하고 Security Send를 완료한다. 바이트 02처럼 잠금과 관계없는 부분도 먼저 적용하지 않는다. `[결정]`

나머지 규칙 `[결정]`

- "쓰는 중"은 Firmware Commit이 잠금 검사를 통과한 때부터 CQE를 올릴 때까지이다. Completion Queue가 꽉 찼거나 Bus Master가 꺼져 CQE를 올릴 수 없으면 이미지 기록이 끝난 때까지로 본다. 어느 컨트롤러로 온 명령이든 같다.
- 다른 Boot Partition만 잠그거나 잠금을 푸는 요청은 기다리지 않는다.
- 기다리는 동안 새로 온, 그 Boot Partition의 Firmware Commit(CA=110b)은 시작하지 않고 잠금이 정해질 때까지 미룬다. 잠기면 Boot Partition Write Prohibited로 중단하고, 잠기지 않으면 정상 처리한다. 새 이미지가 이어서 들어와 잠금이 한없이 밀리지 않게 한다.
- 쓰던 Firmware Commit이 실패하거나 리셋으로 없어지면 Boot Partition의 내용이 섞여 있을 수 있다. [8.13.2] 이때도 요청대로 **잠근다.** 잠그지 않으면 키가 없는 쪽도 바꿀 수 있는 채로 남는다. 섞인 내용은 키를 가진 호스트가 잠금을 풀고 다시 써서 고친다. 호스트는 Firmware Commit의 실패나 리셋으로 이 상황을 안다.
- 기다리던 DCB 쓰기가 [Abort](abort.md#이미-처리-중인-명령), 리셋, 셧다운, sanitize로 없어지면 DCB를 전혀 바꾸지 않는다.
- 기다리는 동안 target 0의 다음 요청은 차례를 기다린다. 기다림이 5초를 넘으면 먼저 와 있던 Security Receive는 [Command Sequence Error(DNR=0)](security-commands.md#처리-중인-security-send-기다리기)로 끝난다. 호스트는 나중에 결과를 다시 받을 수 있다.

| 상황 | 결과 |
|---|---|
| Boot Partition 0에 쓰는 중에 0을 잠그는 요청 | Firmware Commit을 성공으로 완료한 다음 잠그고 Send를 완료 |
| Boot Partition 0에 쓰는 중에 1을 잠그는 요청 | 바로 잠금 |
| 위 첫 줄에서 MAC이 틀림 | 바로 02h. 기다리지 않음 |
| 잠금을 기다리는 중에 Boot Partition 0의 새 Firmware Commit | 잠긴 뒤 Boot Partition Write Prohibited |

## 이력 남기기

- `[제품]` Write Counter가 만료에 가까워지면 Persistent Event Log에 [0314h](persistent-event-vendor.md#rpmb-쓰기-카운터-만료-임박-0314h)를 남긴다. 만료된 target에는 다시는 쓸 수 없으므로 장치를 바꿀 시간을 준다.
- `[제품]` DCB 쓰기가 성공해서 바이트 02:00 중 하나라도 바뀌면 [0315h](persistent-event-vendor.md#장치-구성-변경-0315h)를 남긴다.
- `[결정]` 이벤트는 그 쓰기의 Security Send를 완료하기 전에 기록한다. 쓰기와 이벤트 중 하나만 남지 않게 원자적으로 저장한다. 이벤트를 저장하지 못하면 쓰기 전체를 05h로 실패시킨다.

## 호스트가 지키는 전제

컨트롤러는 아래를 지켰는지 검사하지 않는다. 지키지 않았을 때의 처리가 있으면 함께 적었다.

- 키 기록(0001h)은 인증되지 않는다. 그래서 제조 단계 등 안전한 환경에서 모든 target의 키를 기록한다. (권장) [8.10] 순서는 [target 0이 먼저](#authentication-key-기록)이다. `[제품]`
- 순서를 보장하려면 Security Send나 Security Receive를 한 번에 하나만 보내고, 완료를 기다린 뒤 다음 것을 보낸다. (권장) [8.10] 여러 개를 한꺼번에 보내면 target마다 [가져온 순서대로](security-commands.md#처리-중인-security-send-기다리기) 처리한다.
- 쓰기는 Security Send가 성공했다고 끝난 것이 아니다. [0005h와 Security Receive](#요청과-응답)로 Result를 읽어 확인한다. (권장) [8.10.2.3]
- 읽기는 Security Send가 성공으로 완료되면 Security Receive로 데이터를 받는다. (권장) [8.10.2.4, 8.10.4]
- 읽은 데이터의 MAC은 호스트가 검증한다. (필수) [8.10.2.4]
- 쓰기 도중에 리셋이나 전원 차단이 일어나 결과를 받지 못했으면, Write Counter를 다시 읽어 기록되었는지 확인한다. (권장) `[결정]`

## 영구 보호를 거는 전체 순서

1. 제조 단계 등 안전한 환경에서 target 0의 Authentication Key를 기록한다(처음 한 번).
2. 호스트가 DCB를 읽어 DCB용 Write Counter를 얻는다.
3. 호스트가 바이트 02의 비트 1을 1로 한 DCB를 인증해서 쓴다.
4. 호스트가 [Set Features](write-protection-state.md#set-features와-get-features-fid-84h)로 Permanent Write Protect를 지정한다.

3과 4 사이에 리셋이 일어나면 비트가 지워지므로 2부터 다시 해야 한다.

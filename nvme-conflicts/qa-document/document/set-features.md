# Set Features 공통 규칙

모든 Feature의 Set Features(09h)에 공통인 규칙을 다룬다. [5.21, 7.8] Feature마다의 값은 각 문서에, 반환할 값을 고르는 방법은 [get-features.md](get-features.md)에, 지원하는 Feature의 목록은 [controller-types.md](controller-types.md#지원하는-feature)에 있다.

## 검사 순서

`[결정]` [Admin 명령의 공통 검사](reserved-fields.md#admin-명령의-예약된-비트)와 합쳐 위에서부터 검사하고, 처음 해당하는 상태로 중단한다. 중단하면 현재 값도 저장된 값도 바꾸지 않는다.

| 순서 | 조건 | 상태 |
|---|---|---|
| 1 | opcode, CID 겹침, sanitize 제한 | 각 문서 |
| 2 | 지원하지 않는 FID | Invalid Field in Command [7.8] |
| 3 | NSID | [아래](#nsid) |
| 3 | 연결된 네임스페이스가 ANA Persistent Loss이거나, ANA Change인데 쓸 수 없는 FID이거나 NSID=FFFFFFFFh. NSID보다 나중에 검사한다 `[결정]` | [ana-commands.md](ana-commands.md#set-features) [8.20.4] |
| 4 | SV=1인데 저장할 수 없는 Feature | Feature Identifier Not Saveable [5.21] |
| 4 | SV=1인데 ANA Change. 위보다 나중에 검사한다 `[결정]` | [ana-commands.md](ana-commands.md#set-features) [8.20.4] |
| 5 | 예약된 비트 | [아래](#예약된-비트) |
| 6 | 값이 잘못되었거나 바꿀 수 없음 | Feature별 문서. NSID=FFFFFFFFh이면 [모든 네임스페이스를 검사](#모든-네임스페이스에-적용할-때)한다 |
| 7 | 데이터 포인터(데이터를 받는 Feature) | [data-pointer-check.md](data-pointer-check.md) |

데이터 구조 안의 값은 7을 통과해 데이터를 받은 뒤 5, 6과 같은 기준으로 검사한다.

## NSID

[7.8]

| NSID | 컨트롤러에 적용되는 Feature | 네임스페이스마다 있는 Feature |
|---|---|---|
| 0h | 컨트롤러의 값을 바꾼다 | Invalid Namespace or Format |
| FFFFFFFFh | 컨트롤러의 값을 바꾼다 | 이 컨트롤러에 연결된 모든 네임스페이스의 값을 바꾼다 |
| 1h~NN, active | Feature Not Namespace Specific | 그 네임스페이스의 값을 바꾼다 |
| 1h~NN, inactive | Feature Not Namespace Specific | Invalid Field in Command |
| NN보다 큰 값(FFFFFFFFh 제외) | Invalid Namespace or Format `[결정]` | Invalid Namespace or Format |

Get Features는 [get-features.md](get-features.md#nsid)를 따른다. FID 82h의 잘못된 NSID는 [예외이다](reservation-notification.md#마스크). [5.21.1.27]

## 모든 네임스페이스에 적용할 때

네임스페이스마다 있는 Feature에 NSID=FFFFFFFFh로 온 Set Features이다.

`[제품]` 일부만 바뀐 채 실패하면 호스트가 전부 다시 읽어서 되돌려야 한다.

- `[제품]` 연결된 네임스페이스 가운데 하나라도 적용할 수 없으면 명령 전체를 실패시키고, 어느 네임스페이스의 값도 바꾸지 않는다. SV=1이면 저장된 값도 바꾸지 않는다.
- `[결정]` 먼저 모든 네임스페이스를 검사하고, 모두 통과한 뒤에 적용한다. 적용하다가 하나라도 실패하면 이미 적용한 것을 되돌린다. 되돌리기 전의 값이 Get Features나 다른 명령의 동작에 보이면 안 된다.
- `[결정]` 비휘발성으로 남는 값은 도중에 전원이 끊겨도 전부 바뀌었거나 전부 그대로여야 한다.
- `[결정]` 대상은 명령을 처리하기 시작한 때 연결되어 있던 네임스페이스이다. 처리하는 동안 온 연결, 분리, 삭제는 이 명령이 끝난 뒤에 적용한다. 연결된 네임스페이스가 없으면 아무것도 바꾸지 않고 성공으로 완료한다.
- `[결정]` 여러 네임스페이스가 걸리면 명령의 상태는 NSID가 가장 작은 것의 상태로 한다.

걸린 네임스페이스는 Error Information 로그에 남긴다. `[제품]`

- `[결정]` 걸린 네임스페이스마다 항목을 하나씩 만든다. 하나씩 고쳐 가며 다시 보내지 않아도 되게 하기 위해서다. 다른 오류 기록이 밀려나지 않도록 NSID가 작은 것부터 최대 8개까지만 남긴다.
- 항목의 Namespace(바이트 27:24)에 걸린 NSID를 넣는다. FFFFFFFFh를 넣지 않는다. Submission Queue ID와 Command ID는 이 명령의 것, Status Field는 그 네임스페이스가 걸린 상태이다. [5.14.1.1]
- 항목을 남긴 뒤 CQE를 올리고 More를 1로 한다. `[결정]`

예: 네임스페이스 1, 2, 3에 DULBE=1을 한꺼번에 설정하는데 2만 NSFEAT.DAE=0이다 → 셋 다 바꾸지 않고 Invalid Field in Command로 중단한다. 오류 로그 항목의 Namespace는 2h이다.

## 데이터 버퍼

- Set Features와 Get Features의 데이터는 많아야 메모리 페이지 경계를 하나만 넘는다. PRP2는 PRP List의 주소가 아니라 언제나 두 번째 페이지의 주소로 해석한다. [5.21]

## 적용하는 때

- 설정을 모두 마친 뒤에 성공 CQE를 올린다. [5.21.2]
- **성공으로 완료된 뒤에 제출된 명령에는 반드시 새 값을 쓴다.** [5.21.1] 그 전에 제출된 명령에는 예전 값과 새 값 중 어느 쪽을 써도 된다. 문서에 따로 정한 Feature는 그것을 따른다.
- 모든 명령에 새 값이 적용되게 하려면, 호스트는 처리 중인 명령이 끝난 뒤에 Set Features를 보낸다. (권장) [5.21.1]

## 바꿀 수 없는 Feature

값을 바꿀 수 없는 Feature에 지금과 다른 값을 지정하면 Feature Not Changeable로 중단한다. [5.21.1] `[결정]` 지금과 같은 값이면 성공으로 완료한다(규격은 둘 다 허용한다). 지금 지원하는 Feature는 모두 바꿀 수 있고, 상태에 따라 바꿀 수 없게 되는 것은 [84h](write-protection-state.md#set-features와-get-features-fid-84h)뿐이다.

## 리셋 뒤의 값

저장할 수 없고 유지되지도 않는 Feature의 현재 값은 Controller Level Reset에서 기본값으로 되돌린다. [5.21.1] 저장할 수 없지만 전원과 리셋을 거쳐 현재 값을 유지하는 것은 10h, 12h, 80h, 83h이고 [Figure 275, 276], 84h는 [상태마다 다르다](write-protection-state.md#상태).

## 예약된 비트

`[제품]` 잘못된 값이 저장되면 리셋할 때마다 되살아난다. 저장하지 않은 값은 리셋하면 없어진다.

| | SV=1 (저장) | SV=0 |
|---|---|---|
| CDW11~CDW15 중 그 Feature에서 예약인 비트 | Invalid Field in Command로 중단 `[제품]` | 무시하고 처리 `[제품]` |
| 그 Feature가 받는 데이터 안의 예약된 비트 | Invalid Field in Command로 중단 `[결정]` | 무시하고 처리 `[제품]` |
| [어떤 용법에서도 예약인 비트](reserved-fields.md#검사하는-비트): CDW0 비트 13:10, CDW2, CDW3, CDW10 비트 30:08 | Invalid Field in Command로 중단 `[제품]` | Invalid Field in Command로 중단 `[제품]` |

- SV에 따라 나누는 것은 거절 조건이 따로 정해지지 않은 예약된 비트뿐이다. `[제품]` Feature 문서에 거절한다고 적힌 비트는 SV=0이어도 거절한다. 예: [FID 18h의 비트 17과 23:20](endurance-group-log.md#경고-통지-켜기-fid-18h)
- 저장하지 않아도 리셋 뒤에 값이 남는 84h와 80h에도 예외를 두지 않는다. SV=0이면 예약된 비트를 무시하고 처리한다. `[제품]`
- 무시한 비트는 저장하지 않는다. Get Features는 0으로 반환한다. `[결정]`
- 뜻이 있는 필드의 [예약 값](reserved-fields.md#예약-값)은 SV와 관계없이 중단한다.
- `[결정]` 중단할 때 DNR은 1로 둔다.

## 이력 남기기

설정을 바꾼 Set Features는 Persistent Event Log에 [Set Feature 이벤트](persistent-event-set-feature.md)로 남긴다. 짧은 시간에 여러 번 바꾸면 [모은다](persistent-event-set-feature.md#잦은-변경-모으기). `[제품]` [5.14.1.13.1.11]

## 저장 (SV=1)

- 저장할 수 있는 Feature이면 현재 값과 저장된 값을 함께 바꾼다. SV=0이면 현재 값만 바꾼다. 저장된 값은 모든 전원 상태와 리셋을 거쳐도 남으며, Controller Level Reset 뒤의 현재 값이 된다. [5.21, 7.8]
- 저장할 수 없는 Feature이면 Feature Identifier Not Saveable로 중단하고 현재 값도 바꾸지 않는다. [5.21]
- 네임스페이스마다 있는 Feature는 네임스페이스마다 따로 저장한다. [7.8] 네임스페이스를 지우면 저장된 값도 지운다. `[결정]`
- `[결정]` 비휘발성으로 저장한 뒤 CQE를 올린다. 도중에 전원이 끊기면 예전 값이나 새 값 중 하나가 온전히 남는다.
- `[결정]` 저장할 수 있는 Feature는 다음 넷이다. 나머지는 저장할 수 없다.

| Feature | 저장하는 단위 |
|---|---|
| 01h Arbitration | 컨트롤러마다 |
| 04h Temperature Threshold | 컨트롤러마다, TMPSEL과 THSEL의 조합마다 |
| 05h Error Recovery | [컨트롤러와 네임스페이스의 짝마다](error-recovery.md) |
| 08h Interrupt Coalescing | 컨트롤러마다 |

- `[결정]` 저장된 값이 없으면 Controller Level Reset 뒤에 기본값을 쓴다. 저장된 값은 전원 차단, 펌웨어 갱신, Format NVM, Sanitize로 지우지 않는다. 예외는 [깨졌을 때](#저장된-값이-깨졌을-때)와 [부 컨트롤러를 Virtualization Management로 Offline으로 내렸을 때](secondary-offline.md#저장된-feature-값-지우기)이다. `[제품]` 다른 이유로 Offline이 되면 지우지 않는다. `[제품]`
- `[결정]` 05h에서 DULBE=1을 저장한 네임스페이스가 더는 이 오류를 지원하지 않게 되면(NSFEAT.DAE=0) 저장된 DULBE도 0으로 바꾼다.

### 저장된 값이 깨졌을 때

`[제품]` 일부만 기본값으로 돌아가면 호스트가 서로 맞춰서 저장해 둔 설정 조합이 어긋난다. 전원을 켤 때 저장된 값(SV=1로 저장한 것)을 컨트롤러마다 모두 확인해 **하나라도 깨졌으면, 그 컨트롤러에 적용되는 저장 값을 멀쩡한 것까지 전부 버리고** 저장된 값이 없는 상태로 시작한다. 저장할 수 있는 Feature(01h, 04h, 05h, 08h)가 모두 기본값이 되고, Get Features의 Select=010b도 기본값을 반환한다.

- `[제품]` 다른 컨트롤러의 저장 값은 그대로 둔다. 05h는 이 컨트롤러와 짝을 이룬 값을 네임스페이스와 관계없이 모두 버리고, 같은 네임스페이스의 다른 컨트롤러 값은 남긴다.
- `[결정]` 한 컨트롤러의 값이 깨져도 다른 컨트롤러의 값을 온전히 읽고 확인할 수 있도록 컨트롤러마다 따로 저장하고 따로 무결성을 검사한다.
- `[결정]` 버린 것을 비동기 이벤트나 로그로 알리지 않는다. 호스트는 Get Features의 현재 값(Select=000b)과 저장된 값(010b)이 기본값인 것으로 알 수 있다. 저장한 설정에 기대는 호스트는 초기화할 때 이 값을 확인하라고 제품 문서에 적는다.
- `[제품]` SV와 관계없이 유지되는 10h, 12h, 80h, 83h, 84h의 값은 여기에 넣지 않는다. 이 값이 깨져도 저장된 값을 버리지 않고, 저장된 값이 깨져도 이 값을 버리지 않는다. 특히 쓰기 보호(84h)가 이 때문에 풀리면 안 된다.
- `[결정]` "깨졌다"는 매체에서 읽지 못하거나 무결성 검사(예: CRC)에 걸린 것이다. 사본을 여러 개 두었다면 온전한 사본이 하나도 없을 때이다. 저장된 적이 없는 것과, 저장하다가 전원이 끊겨 예전 값이 온전히 남은 것은 깨진 것이 아니다.
- `[결정]` 확인과 버리기는 그 컨트롤러의 RDY를 1로 올리기 전에 마친다. 버린 것은 비휘발성으로 기록하여, 다음에 켤 때 일부가 되살아나지 않게 한다. 도중에 전원이 끊기면 다음에 켤 때 다시 확인한다.
- `[결정]` 전원이 유지된 Controller Level Reset에서는 전원을 켤 때 확인한 값을 쓰고 이 검사를 되풀이하지 않는다.

예: 컨트롤러 A와 B가 각각 01h, 04h, 08h를 저장해 두었는데 전원을 켤 때 A의 08h만 깨져 있음 → A는 셋 다 기본값으로, B는 셋 다 저장된 값으로 시작한다.

### 저장이 잦을 때

`[제품]` 저장된 값이 들어가는 전용 영역은 수명이 짧다. 호스트가 같은 Feature를 너무 자주 저장하면 그 뒤로 온 저장 요청의 완료를 늦춘다.

- `[제품]` 지난 60초 동안 같은 Feature의 저장이 **12번 이상 성공**했으면, 그다음 저장 요청부터 CQE를 **T_save**(200 ms) 늦춰서 올린다.
- `[결정]` 저장 요청(SV=1)을 처리하기 시작할 때마다 새로 판단한다. 지난 60초의 횟수가 12번보다 적어지면 늦추지 않는다. 60초는 그 시점에서 거슬러 잰다.
- `[결정]` 성공한 저장은 모두 센다. 늦춘 요청도, 이미 저장된 값과 같은 값을 지정한 요청도 센다. 같은 값이면 매체에 다시 쓰지 않아도 된다. 실패한 요청은 세지 않는다.
- `[결정]` 횟수는 컨트롤러와 FID마다 따로 센다. 05h는 네임스페이스를 가리지 않고 합치며, NSID=FFFFFFFFh인 명령 하나는 한 번으로 센다.
- `[제품]` 늦추는 것은 그 명령의 CQE뿐이다. 저장 요청을 하나씩 줄 세우지 않는다. 여러 개가 함께 오면 각각 바로 저장하고, 각각 저장을 마친 때부터 200 ms 뒤에 CQE를 올린다.
- `[제품]` 다른 Admin 명령은 늦추지 않는다. `[결정]` 다른 FID의 저장, 같은 FID의 SV=0인 Set Features, [조회 명령](admin-commands.md#조회-명령을-바로-처리하기), Keep Alive가 모두 해당한다. 기다리는 저장 요청이 쌓여도 이 명령들을 처리할 자원을 남긴다.
- `[결정]` 새 값은 저장할 때 현재 값에도 적용한다. CQE를 기다리는 동안의 Get Features는 새 값을 반환한다.
- `[결정]` 오류로 끝나는 저장 요청은 늦추지 않는다.
- `[결정]` CQE를 기다리는 요청에 Abort가 오면 중단하지 않는다. 이미 저장했기 때문이다. Abort는 바로 비트 0을 1로 하여 완료하고, 저장 요청의 CQE는 정한 시간에 올린다.
- `[결정]` 기다리는 중에 Controller Level Reset이나 셧다운이 오면 더 기다리지 않는다. 이미 저장한 값은 남는다. 횟수는 Controller Level Reset으로 지우지 않고, 전원이 끊기면 지운다.
- `[결정]` SV 없이도 비휘발성으로 남는 10h, 12h, 80h, 83h, 84h의 Set Features는 저장 요청이 아니므로 세거나 늦추지 않는다.

| 상황 (같은 컨트롤러, FID 04h) | 결과 |
|---|---|
| 0~11초에 1초마다 12번 저장에 성공, 12초에 13번째 | 13번째부터 저장을 마치고 200 ms 뒤에 완료한다 |
| 그동안 온 FID 08h의 저장, Identify | 바로 완료한다 |
| 13번째와 14번째가 함께 옴 | 둘 다 바로 저장하고, 각각 200 ms 뒤에 완료한다 |
| 13번째 뒤로 저장이 없다가 80초에 저장 | 지난 60초에 성공한 저장이 없으므로 늦추지 않는다 |

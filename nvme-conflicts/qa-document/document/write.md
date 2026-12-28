# Write (01h)

호스트의 데이터와 메타데이터(있으면)를 지정된 논리 블록에 쓴다. [6.15] 데이터 포인터와 메타데이터의 위치는 [command-format.md](command-format.md#메타데이터), 원자성은 [atomicity.md](atomicity.md)에 있다.

## 필드

| 위치 | 필드 | 뜻 |
|---|---|---|
| CDW10, CDW11 | SLBA | 시작 LBA의 하위, 상위 32비트 |
| CDW12 비트 31 | LR | 1이면 제한된 재시도만, 0이면 데이터를 기록하기 위해 쓸 수 있는 복구 수단을 모두 쓴다(권장) |
| CDW12 비트 30 | FUA | [아래](#완료하는-때) |
| CDW12 비트 29:26 | PRINFO | 비트 29는 PRACT, 비트 28:26은 PRCHK. [아래](#보호-정보) |
| CDW12 비트 23:20 | DTYPE | [아래](#directive) |
| CDW12 비트 15:00 | NLB | 블록 수. 0's based |
| CDW13 비트 31:16 | DSPEC | [아래](#directive) |
| CDW13 비트 07:00 | DSM | 비트 7 Incompressible, 6 Sequential Request, 5:4 Access Latency, 3:0 Access Frequency. 힌트이다. Access Frequency가 7h~Fh이면 [예약 값](reserved-fields.md#예약-값)이므로 Invalid Field in Command로 중단한다 |
| CDW14 | ILBRT | 보호 정보로 포맷되지 않았으면 무시한다 |
| CDW15 | LBATM(비트 31:16), LBAT(비트 15:00) | 위와 같음 |

- `[결정]` DSM의 힌트는 예약 값이 아니면 모든 조합을 받아들인다. Conflicting Attributes를 반환하지 않는다. 힌트가 틀려도 데이터의 무결성은 지킨다.

## 완료하는 때

- **FUA=1이면 지정된 블록의 데이터와 메타데이터(있으면)를 비휘발성 매체에 기록한 뒤에 완료한다.** [6.15] "기록했다"의 뜻은 [write-cache.md](write-cache.md#쓰기-완료-규칙)와 같다. `[결정]` 다른 명령과의 순서는 생기지 않는다.
- FUA=0이면 이 비트는 효과가 없다. 그래도 다음에 하나라도 해당하면 매체에 기록한 뒤 완료한다.
  - [캐시를 끈 컨트롤러가 있거나](write-cache.md#쓰기-완료-규칙) [온도가 CCTEMP 이상](write-cache.md#온도가-cctemp-이상일-때)
  - [용량이 부족할 때](namespace-capacity.md#용량이-부족할-때의-write)
  - [보호 회로가 고장 난 동안](power-loss-protection.md#보호-회로가-고장-난-동안의-동작)
  - [부 컨트롤러를 Offline으로 내리는 동안](secondary-offline.md#이미-가져온-쓰기) 그 컨트롤러의 쓰기
- 매체에 기록하지 못하면 Write Fault로 완료한다.

## 보호 정보

보호 정보로 포맷된 네임스페이스에만 적용한다. [8.3.1.1]

| PRACT | 동작 |
|---|---|
| 0 | 호스트가 보낸 보호 정보를 PRCHK에 따라 [검사하고](protection-information.md) 그대로 기록한다 |
| 1 | 컨트롤러가 보호 정보를 만들어 넣는다. 우리 제품의 메타데이터는 8바이트이므로 호스트는 메타데이터를 보내지 않는다 |

컨트롤러가 만드는 값 [8.3.2]

| 필드 | 값 |
|---|---|
| Guard | 블록 데이터의 CRC-16 |
| Application Tag | LBAT |
| Reference Tag | Type 1, 2이면 첫 블록이 ILBRT이고 블록마다 1씩 늘어난다. `[결정]` Type 3이면 모든 블록에 ILBRT를 그대로 넣는다 |

- `[결정]` 검사에 실패한 블록의 데이터는 기록하지 않는다. 명령은 검사 오류로 끝난다.

## Directive

[9.1]

DTYPE과 DSPEC의 조합마다의 처리는 [directives.md](directives.md#io-명령에서-쓰기)에, 스트림을 여는 규칙은 [stream-lifecycle.md](stream-lifecycle.md#열기)에 있다.

- 켜진 I/O Command Directive가 없거나 DTYPE=00h이면 DTYPE과 DSPEC을 무시한다.
- 하나라도 켜져 있을 때 DTYPE이 지원하지 않거나 켜지 않은 값이면 Invalid Field in Command로 중단한다.
- Streams(DTYPE=01h)에서 DSPEC=0h이면 보통 쓰기로 처리한다.

## 명령에 고유한 상태

| 상태 | 조건 |
|---|---|
| Namespace is Write Protected | [쓰기 보호](write-protection-commands.md#중단하는-명령)된 네임스페이스 |
| Attempted Write to Read Only Range | [매체 문제로 막은 쓰기](media-write-block.md#막힌-동안의-명령). **원인이 네임스페이스의 쓰기 보호이면 이 상태를 반환하지 않는다** [6.15.1] |
| Invalid Protection Information | 보호 정보 설정이 포맷과 맞지 않거나 ILBRT가 [잘못됨](protection-information.md#type-1의-ilbrt와-eilbrt) |

# Write Zeroes (08h)

논리 블록을 0으로 만든다. 호스트에서 데이터를 받지 않는다. [6.17]

## 필드

| 위치 | 필드 | 뜻 |
|---|---|---|
| CDW10, CDW11 | SLBA | 시작 LBA의 하위, 상위 32비트 |
| CDW12 비트 31 | LR | 1이면 제한된 재시도만, 0이면 쓸 수 있는 복구 수단을 모두 쓴다(권장) |
| CDW12 비트 30 | FUA | 1이면 데이터와 메타데이터(있으면)를 비휘발성 매체에 기록한 뒤 완료한다. 0이면 효과가 없다 |
| CDW12 비트 29 | PRACT | [아래](#보호-정보) |
| CDW12 비트 28:26 | PRCHK | 000b여야 한다. `[결정]` 보호 정보로 포맷된 네임스페이스에서 000b가 아니면 Invalid Field in Command로 중단하고, 그 밖의 네임스페이스에서는 [무시한다](protection-information.md) |
| CDW12 비트 25 | DEAC | 1이면 호스트가 할당 해제를 요청함 |
| CDW12 비트 15:00 | NLB | 블록 수. 0's based |
| CDW14 | ILBRT | 보호 정보로 포맷되지 않았으면 무시한다 |
| CDW15 | LBATM(비트 31:16), LBAT(비트 15:00) | 위와 같음 |

`[결정]` 모든 네임스페이스에서 DEAC를 지원한다. [DLFEAT](identify-namespace.md#필드) 비트 3을 1로 보고한다.

## 결과

성공한 뒤 그 블록에 다시 쓸 때까지 데이터와 메타데이터(보호 정보 제외)는 모든 바이트 0h로 읽힌다. [6.17]

| | DEAC=0 | DEAC=1 |
|---|---|---|
| 할당 상태 | **해제하지 않는다. 할당된 상태로 둔다** `[제품]` | 지정한 블록을 모두 해제한다. 규격의 권장(should)이며 그대로 따른다 `[결정]` |
| 데이터와 메타데이터(보호 정보 제외) | 0h | 0h |
| 보호 정보 | [PRACT에 따라](#보호-정보) | [해제된 블록의 값](dataset-management.md#해제되었거나-기록된-적-없는-블록-읽기). PRACT와 관계없다 |
| DULBE=1일 때 읽기 | 정상 | Deallocated or Unwritten Logical Block [6.7.1.1] |
| NUSE(THINP=1) | 할당되지 않았던 블록만큼 늘어난다 | 할당되었던 블록만큼 줄어든다 |

### DEAC=0

`[제품]` 해제하면 방금 0으로 채운 블록을 읽다가 오류를 받을 수 있다. 규격은 해제를 허용하지만(may) 우리 제품은 하지 않는다.

- `[결정]` 명령 전에 할당되지 않았던 블록도 할당된 상태로 바꾼다. [6.1.7]
- `[결정]` 0을 실제로 매체에 쓰지 않고 "0으로 채움"이라는 내부 표시만 남겨도 된다. 그래도 할당된 블록으로 다룬다. DULBE=1인 읽기를 오류로 끝내지 않고, NUSE에 넣고, 보호 정보는 아래의 값으로 반환한다.
- 새로 할당하느라 NUSE가 NCAP을 넘게 되면 [Capacity Exceeded](namespace-capacity.md#크기-용량-사용량)로 끝낸다.
- 진행 중인 할당 해제와의 관계는 [dataset-management.md](dataset-management.md#진행-중인-할당-해제와-겹친-write)에 있다.

### DEAC=1

- [NPDG 단위로만 해제하는 규칙](dataset-management.md#npdg-단위로만-해제하기)은 Dataset Management의 것이며 여기에는 적용하지 않는다. `[결정]`
- `[결정]` 어떤 이유로 일부를 해제하지 못해도 위 표의 데이터와 보호 정보 값은 같아야 한다. [6.17]
- 해제된 블록이 0h로 읽히지 않는 네임스페이스에서는 DEAC와 관계없이 해제하면 안 된다. [6.17] 우리 제품은 모든 네임스페이스의 DLFEAT 비트 2:0이 001b이므로 해당하지 않는다.
- FUA=1이면 해제되었다는 정보도 매체에 기록한 뒤 완료한다. `[결정]`

## 보호 정보

DEAC=0이고 보호 정보로 포맷된 네임스페이스일 때 저장하는 값이다. [6.17]

| PRACT | 값 |
|---|---|
| 0 | 8바이트 모두 0h |
| 1 | [Write에서 PRACT=1일 때](write.md#보호-정보)와 같은 방법으로 DPS의 Type, ILBRT, LBAT로 만든다. Guard는 0으로 채운 블록의 CRC이다 |

- `[결정]` PRACT=1이고 Type 1인데 ILBRT가 SLBA의 하위 4바이트와 다르면 Invalid Protection Information으로 중단한다. PRACT=0이면 ILBRT를 보지 않는다.

## 완료하는 때

FUA=0이어도 [캐시를 끈 컨트롤러가 있거나 온도가 CCTEMP 이상이면](write-cache.md#쓰기-완료-규칙), 또는 [보호 회로가 고장 난 동안이면](power-loss-protection.md#보호-회로가-고장-난-동안의-동작) 매체에 기록한 뒤 완료한다. 기록하지 못하면 Write Fault로 완료한다.

## 명령에 고유한 상태

| 상태 | 조건 |
|---|---|
| Namespace is Write Protected | [쓰기 보호](write-protection-commands.md#중단하는-명령)된 네임스페이스 |
| Attempted Write to Read Only Range | [매체 문제로 막은 쓰기](media-write-block.md#막힌-동안의-명령). **원인이 네임스페이스의 쓰기 보호이면 이 상태를 반환하지 않는다** [6.17.1] |
| Invalid Protection Information | 보호 정보 설정이 포맷과 맞지 않거나 ILBRT가 잘못됨 |

## 호스트가 지키는 전제

- PRACT=0으로 만든 블록은 태그가 모두 0h이다. Type 1이나 2에서 Reference Tag를 검사하며 읽으면 대부분 실패한다. 검사할 블록이면 PRACT=1로 보낸다.

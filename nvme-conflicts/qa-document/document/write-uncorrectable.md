# Write Uncorrectable (04h)

논리 블록을 무효로 표시한다. 표시된 블록을 읽으면 Unrecovered Read Error를 반환한다. [6.16] 이 문서의 "표시"는 이 명령이 남긴 표시이다.

## 필드

| 위치 | 필드 | 뜻 |
|---|---|---|
| CDW10, CDW11 | SLBA | 시작 LBA의 하위, 상위 32비트 |
| CDW12 비트 15:00 | NLB | 블록 수. 0's based |

- 데이터 전송이 없고 [MDTS도 적용하지 않는다](data-pointer-check.md#전송과의-순서). FUA와 LR 비트는 없다.
- 표시된 블록은 [할당됨](namespace-capacity.md#크기-용량-사용량)으로 한다. [6.1.7]

## 완료하는 때

`[제품]` 표시가 캐시에만 있다가 사라지면, 호스트가 버린 옛 데이터가 정상 데이터처럼 다시 읽힌다.

- `[제품]` **지정한 모든 블록의 표시를 비휘발성 매체에 기록한 다음에 완료한다.** 쓰기 캐시가 켜져 있어도 같다.
- `[결정]` "기록했다"의 뜻은 [write-cache.md](write-cache.md#쓰기-완료-규칙)와 같다. 표시를 찾는 데 필요한 내부 정보도 매체에 있어야 하고, 전원 차단 보호 회로로 보호되는 메모리에 있는 것은 기록한 것으로 보지 않는다.
- `[결정]` 이 명령보다 먼저 완료한 Write의 데이터가 아직 캐시에 있으면 버리거나 표시보다 먼저 기록한다. 나중에 내려 쓴 옛 데이터나 전원 차단 뒤의 복구가 표시를 덮으면 안 된다.
- `[결정]` 하나라도 기록하지 못하면 Write Fault로 완료한다. 크기가 AWUPF 이하이면 [이전 데이터가 그대로 읽혀야 한다](atomicity.md#nawupf-크기-이하이고-nabspf-경계를-넘지-않는-쓰기).
- `[결정]` 추적 목록에도 CQE를 올리기 전에 넣는다. 자리가 없으면 [목록의 규칙](lba-status-log.md#추적-목록이-찼을-때)을 따르고 명령은 성공으로 완료한다.

## 표시의 유지와 해제

- 전원을 껐다 켜거나, 리셋하거나, 펌웨어를 갱신하거나, 컨트롤러가 데이터를 다른 물리 위치로 옮겨도 유지한다. `[결정]`
- 그 블록에 다시 쓰면 지운다. [6.16] `[결정]` Write와 Write Zeroes, 할당 해제, Format NVM, sanitize가 해당한다. Dataset Management로 요청했지만 [해제하지 않고 남긴 블록](dataset-management.md#npdg-단위로만-해제하기)의 표시는 그대로 둔다.
- `[결정]` 다시 쓴 데이터가 캐시에만 있다가 [규격이 허용하는 경우](atomicity.md#쓰기-후-읽기)로 사라지면 표시가 있는 상태로 돌아간다. 표시하기 전의 데이터를 반환하지 않는다.

## 표시된 블록 읽기

표시된 블록을 포함한 Read, Verify, Compare는 Unrecovered Read Error로 끝낸다. DNR은 [1이다](read-verify.md#매체-오류와-dnr). Read이면 표시된 블록의 자리를 [BDh로 채운다](read-verify.md#매체-오류와-전송).

| 대상 | 처리 |
|---|---|
| SMART의 [Media and Data Integrity Errors](smart-log.md#media-and-data-integrity-errors) | **올리지 않는다** `[제품]` |
| [Error Information 로그](error-information-log.md#항목을-만드는-때) | **항목을 하나 남긴다** `[제품]` |
| Get LBA Status | [Status 비트 0과 1을 1로](get-lba-status.md#반환-데이터) 하여 반환한다 |
| 백그라운드 복구, 주기 점검, Device Self-test | 건너뛴다 `[결정]` |

## 명령에 고유한 상태

| 상태 | 조건 |
|---|---|
| Namespace is Write Protected | [쓰기 보호](write-protection-commands.md#중단하는-명령)된 네임스페이스 |
| Attempted Write to Read Only Range | [매체 문제로 막은 쓰기](media-write-block.md#막힌-동안의-명령). **원인이 네임스페이스의 쓰기 보호이면 이 상태를 반환하지 않는다** [6.16.1] |

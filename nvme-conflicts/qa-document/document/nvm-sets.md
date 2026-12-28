# NVM Set과 Endurance Group

NVM Set은 다른 NVM Set과 분리된 NVM의 묶음이고, 네임스페이스는 그 안에 만들어진다. [4.9] Endurance Group은 수명을 함께 관리하는 NVM Set의 묶음이다. [8.17]

## 지원 범위와 구성

`[결정]` NVM Set을 지원하고 다음과 같이 구성한다. 규격의 지원 조건을 모두 지키면서, 용량이 여러 NVM Set으로 나뉘어 큰 네임스페이스를 만들지 못하는 일이 없는 가장 단순한 구성이다.

| 항목 | 값 |
|---|---|
| NVM Set | 1개, 식별자 1h. 네임스페이스에 쓸 수 있는 용량 전체 |
| Endurance Group | 1개, 식별자 1h. NVM Set 1h가 속한다 |

- `[결정]` 이 구성에서는 [NVM Set 고르기](#nvm-set-고르기)의 결과가 늘 1h이다. 그래도 고르는 규칙은 여러 개일 때도 맞게 구현하고 시험한다. 구성을 여러 개로 바꾸려면 이 문서의 1h라는 값과, NVM Set이 하나라는 전제로 정한 [ANA Group의 구성](ana.md#지원-범위와-구성)을 먼저 고친다.
- `[결정]` 네임스페이스에 쓰지 않는 영역(예: Boot Partition, PMR 저장 공간)은 NVM Set의 용량에 넣지 않는다.
- `[결정]` 구성은 제조할 때 정하고, 호스트가 바꿀 수 없다. NVM subsystem의 모든 컨트롤러가 같은 구성을 보고한다.
- 식별자는 둘 다 16비트이며 0h는 유효한 식별자가 아니다. [4.9, 8.17] Endurance Group Identifier가 필요한 명령에 0h가 오면 따로 정한 경우가 아니면 Invalid Field in Command로 중단한다. [8.17] [로그 09h](endurance-group-log.md)가 해당한다. [FID 18h](endurance-group-log.md#경고-통지-켜기-fid-18h)는 0h를 따로 정한 예외이며 중단하지 않는다. `[제품]`
- `[결정]` 여러 NVM Set이나 Endurance Group에 관한 규칙([수명 사용률](endurance-group-log.md#percentage-used), [장애 표시등](fault-indicator.md) 등)은 지금 구성에서는 하나에만 적용된다. 구성을 바꿔도 그대로 맞도록 수를 고정하지 않고 구현한다.
- NVM Set마다 정확히 하나의 Endurance Group에 속한다. [4.9]
- `[결정]` [SQ Associations](sq-associations.md)는 지원하지 않는다고 보고한다. Read Recovery Level과 Predictable Latency Mode는 [지원한다](predictable-latency.md).

## 네임스페이스와 NVM Set

- 네임스페이스는 NVM Set 하나에 온전히 들어간다. 둘 이상에 걸치면 안 된다. [4.9]
- `[결정]` 네임스페이스의 데이터를 매체에 기록하는 모든 경우에 지킨다. 호스트 쓰기와 할당뿐 아니라 내부 정리, 마모 평준화, [백그라운드 복구](read-verify.md#백그라운드-복구), [주기 점검의 옮겨 적기](permanent-protection-scan.md#옮겨-적기)도 그 네임스페이스의 NVM Set 안의 위치만 쓴다. NVM Set에 속하지 않는 영역으로 옮기지 않는다.
- `[결정]` 휘발성 캐시와 데이터 위치 정보는 이 제한을 받지 않는다.
- 네임스페이스는 NVM Set의 속성(예: Optimal Write Size)을 물려받는다. [4.9]
- NVM Set을 지원하므로 NSID는 NVM subsystem 안에서 고유해야 한다. [namespace-capacity.md](namespace-capacity.md#nsid-고유성) 참고. [6.1.6]

### Namespace Management로 만들 때

생성의 전체 검사와 NSID는 [namespace-management.md](namespace-management.md#생성)에 있다. 호스트는 만들 네임스페이스의 NVMSETID를 데이터 구조의 바이트 101:100으로 지정한다. [5.20]

| NVMSETID | 처리 |
|---|---|
| 있는 NVM Set의 식별자(지금은 1h) | 그 NVM Set에 만든다. 용량이 모자라도 다른 NVM Set으로 바꾸지 않는다 `[결정]` |
| 0h | 컨트롤러가 [NVM Set을 고른다](#nvm-set-고르기). [5.20, 8.12] 지금은 하나뿐이므로 1h이다 |
| 그 밖의 값 | Invalid Field in Command로 중단 `[결정]` |

- 지정한 NVM Set의 할당되지 않은 용량이 모자라거나, 0h인데 용량이 들어가는 NVM Set이 하나도 없으면 Namespace Insufficient Capacity로 중단하고, 필요한 용량을 [Error Information 로그로 알린다](namespace-management.md#생성). [5.20.1]
- 만든 네임스페이스의 Identify Namespace에는 0h로 요청했더라도 실제 NVM Set의 식별자와 그 Endurance Group을 보고한다. 지금은 둘 다 1h이다. [4.9]

### NVM Set 고르기

NVMSETID가 0h이면 컨트롤러가 NVM Set을 골라야 한다. [8.12] `[제품]` Endurance Group의 마모를 고르게 하면서, 나중에 큰 네임스페이스를 만들 넓은 NVM Set도 되도록 남겨 둔다.

모든 NVM Set에서 시작해 차례로 좁힌다.

1. 할당되지 않은 용량이 [이 네임스페이스에 필요한 용량](namespace-management.md#생성) 이상인 것만 남긴다. `[제품]` 하나도 없으면 Namespace Insufficient Capacity이다.
2. 쓰기가 막히지 않은 Endurance Group의 것이 있으면 그것만 남긴다. 모두 막혔으면 그대로 둔다. `[결정]` [매체 문제로 막힌](media-write-block.md) 그룹에 만들면 처음부터 쓸 수 없는 네임스페이스가 된다.
3. 속한 Endurance Group의 마모가 가장 적은 것만 남긴다. `[제품]` 마모는 [로그 09h로 보고하는 Percentage Used](endurance-group-log.md#percentage-used)를 정수 그대로 비교한다. `[제품]` 차이가 1이어도 작은 쪽을 고른다. 비슷한 마모를 같게 보는 기준값은 두지 않는다. 그 그룹에 넓은 NVM Set만 남아 있어도 그것을 쓴다.
4. 마모가 같은 것이 여럿이면 할당되지 않은 용량이 가장 작은 것을 고른다. 넓은 것을 남기기 위해서다. `[제품]`
5. 그래도 같으면 식별자가 가장 작은 것을 고른다. `[결정]`

- `[결정]` 같은 그룹 안에서는 NVM Set마다의 마모를 비교하지 않는다. 그룹 안의 수명은 NVM subsystem이 함께 관리한다. [8.17]
- `[결정]` 고르기와 용량 잡기는 한 번에 원자적으로 한다. [함께 처리하는 명령](controller-types.md#6초가-지나-함께-처리할-때)이 있어도 같다. 삭제 중이라 아직 돌아오지 않은 용량은 넣지 않는다.
- `[결정]` 만들 때 한 번만 고른다. 나중에 마모가 달라져도 네임스페이스를 다른 NVM Set으로 옮기지 않는다.

예: 막힌 그룹은 없고, 필요한 용량은 500 GB이다.

| NVM Set | Endurance Group (Percentage Used) | 할당되지 않은 용량 |
|---|---|---|
| 1h | 1h (12) | 600 GB |
| 2h | 2h (7) | 4,000 GB |
| 3h | 2h (7) | 800 GB |
| 4h | 3h (3) | 300 GB |

| 바뀐 조건 | 고르는 NVM Set |
|---|---|
| 없음 | 3h. 4h는 용량이 모자라고, 그룹 2h에서 더 좁은 것이다 |
| 필요한 용량이 1,000 GB | 2h |
| 필요한 용량이 200 GB | 4h |
| 그룹 2h의 쓰기가 막힘 | 1h |
| 그룹 1h의 Percentage Used가 6 | 1h. 그룹 2h와 1 차이지만 더 적다 |
| 그룹 1h의 Percentage Used가 7 | 1h. 그룹 2h와 같으므로 용량이 가장 작은 것을 고른다 |
| 필요한 용량이 5,000 GB | 없음. 합계는 5,700 GB이지만 걸쳐서 만들 수 없으므로 Namespace Insufficient Capacity |

## NVM Set Identifier를 받는 명령

NVM Set Identifier가 필요한 명령에 0h가 지정되면 Invalid Field in Command로 중단한다. 따로 정한 경우는 제외한다. [4.9]

| 명령 | 0h | 없는 NVM Set의 식별자 |
|---|---|---|
| Identify, CNS 04h (CDW11 비트 15:0) | 정상. NVM Set 1h의 항목을 반환 [5.15.2.5] | 정상. 2h 이상이면 항목 수가 0인 빈 목록 [5.15.2.5] |
| Namespace Management 생성 | 정상. [컨트롤러가 고름](#nvm-set-고르기) [8.12] | Invalid Field in Command `[결정]` |
| Create I/O Submission Queue (CDW12 비트 15:0) | 정상. 특정 NVM Set과 연결하지 않음 [5.4] | 무시. SQ Associations를 지원하지 않기 때문이다 [5.4] |

- 위의 세 명령은 모두 0h를 따로 정했다. 0h를 중단하는 기본 규칙은 NVM Set을 지정해야 하는 그 밖의 명령에 적용한다. 규격에서는 Read Recovery Level Config(FID 12h), Predictable Latency Mode Config(FID 13h)와 Window(FID 14h), Predictable Latency Per NVM Set 로그(LID 0Ah)가 해당한다.
- 이 기능들은 0h를 [Invalid Field in Command로 중단한다](predictable-latency.md#지원-보고). [4.9]
- `[결정]` 어느 I/O Submission Queue에서든 모든 NVM Set의 네임스페이스에 접근할 수 있다. [6.1.6]

## 보고

### Identify Controller

| 바이트 | 필드 | 값 [5.15.2.2] |
|---|---|---|
| 99:96 | CTRATT 비트 2 (NVM Sets) | 1 |
| 99:96 | CTRATT 비트 4 (Endurance Groups) | 1 |
| 99:96 | CTRATT 비트 3 (Read Recovery Levels), 비트 5 (Predictable Latency Mode) | 1 `[결정]` |
| 99:96 | CTRATT 비트 8 ([SQ Associations](sq-associations.md)) | 0 `[결정]` |
| 339:338 | NSETIDMAX | 1h. 가장 큰 NVM Set Identifier |
| 341:340 | ENDGIDMAX | 1h. 가장 큰 Endurance Group Identifier |

NVM subsystem의 모든 컨트롤러가 이렇게 보고한다. [4.9]

### Identify Namespace

| 바이트 | 필드 | 값 [5.15.2.1] |
|---|---|---|
| 73:72 | NOWS | NVM Set의 Optimal Write Size와 같은 크기여야 한다. NOWS는 논리 블록 단위의 0's based, Optimal Write Size는 바이트 단위이다. [namespace-io-hints.md](namespace-io-hints.md#nows) |
| 101:100 | NVMSETID | 1h. 네임스페이스가 있는 NVM Set |
| 103:102 | ENDGID | 1h. 그 NVM Set이 속한 Endurance Group |

### NVM Set List (Identify CNS 04h)

[5.15.2.5]

- CDW11.NVMSETID보다 크거나 같은 식별자를 가진 NVM Set을 식별자 순으로 최대 31개 반환한다. 우리 제품은 항목이 하나이다.
- 바이트 0은 항목 수이다. 항목은 바이트 128부터 128바이트씩 둔다. 나머지는 0으로 채운다.

| 항목 안의 바이트 | 필드 | 값 |
|---|---|---|
| 01:00 | NVM Set Identifier | 1h |
| 03:02 | Endurance Group Identifier | 1h. NVM Set이 속한 Endurance Group. 반드시 보고한다 [4.9] |
| 11:08 | Random 4 KiB Read Typical | 100 ns 단위. 출하 때 값이며, 속한 Endurance Group의 Percentage Used가 80 이상이면 최근 하루의 중앙값이다. [nvm-set-read-latency.md](nvm-set-read-latency.md) `[제품]` |
| 15:12 | Optimal Write Size | 131,072(128 KiB) `[결정]`. 바이트 단위이고 0h는 지정하지 않음을 뜻한다. NVM Set 안의 LBA 형식이 서로 달라 하나로 정할 수 없으면 0h가 권장되지만, 128 KiB는 [모든 형식에 맞으므로](namespace-io-hints.md#nows) 형식이 섞여도 유지한다 |
| 31:16 | Total NVM Set Capacity | 바이트 단위 |
| 47:32 | Unallocated NVM Set Capacity | 바이트 단위. 네임스페이스를 만들거나 지우면 갱신한다 |
| 나머지 | 예약 | 0h |

### Endurance Group Information 로그 (LID 09h)

[endurance-group-log.md](endurance-group-log.md)를 따른다. NVM Set이 여러 개인 그룹의 수명 사용률은 [가장 많이 닳은 Set의 값](endurance-group-log.md#percentage-used)으로 보고한다. `[제품]`

# 예측 지연 (Predictable Latency Mode)

NVM Set을 지연이 일정한 구간(Deterministic Window, 이하 DTWIN)과 유지 관리를 하는 구간(Non-Deterministic Window, 이하 NDWIN)으로 나누어 쓰는 기능이다. [8.18]

## 지원 보고

`[결정]` 지원한다. 예전에는 지원하지 않는다고 정했으나, 구간을 바꿀 때의 [제품 규칙](#dtwin에-들어갈-때의-추정값)이 생겨 바꿨다.

이 기능을 지원하면 **NVM subsystem의 모든 컨트롤러**가 다음을 지원해야 한다. [8.18] 관리 전용 컨트롤러와 부 컨트롤러도 같다. Read Recovery Level도 마찬가지이다. [8.16]

| 대상 | 값 |
|---|---|
| CTRATT 비트 5(Predictable Latency Mode), 비트 3(Read Recovery Levels) | 1 |
| RRLS (바이트 101:100) | 8010h `[결정]`. 필수인 Level 4와 15 |
| OAES 비트 12 | 1 |
| FID 12h, 13h, 14h, 로그 0Ah, 0Bh, Predictable Latency Event Aggregate Log Change 이벤트 | 지원 |

- 우리 제품은 NVM Set이 [하나](nvm-sets.md#지원-범위와-구성)이므로 구간은 드라이브 전체에 걸린다. 부 컨트롤러로 바꿔도 다른 가상 머신에 영향을 준다. `[결정]` 규격이 모든 컨트롤러의 지원을 요구하므로 막지 않고 제품 문서에 적는다. [Sanitize](secondary-controllers.md#sanitize)와 같은 처리이다.
- `[결정]` 상태는 NVM Set마다 하나이다. 어느 컨트롤러로 바꾸거나 조회해도 같다. NVM Set이 여러 개여도 맞게 구현한다.

공통 검사: CDW11 비트 15:00의 NVM Set Identifier가 0h이거나 없는 NVM Set이면 Invalid Field in Command로 중단한다. [4.9] 없는 NVM Set은 `[결정]`이다. Get Features에도 적용한다.

## 켜고 끄기 (FID 13h)

CDW12 비트 0이 Predictable Latency Enable이다. 데이터 512바이트로 이벤트를 설정한다. [5.21.1.19]

| 바이트 | 필드 | 뜻 |
|---|---|---|
| 01:00 | Enable Event | [이벤트 표](#이벤트)의 비트. 1이면 이벤트가 생길 때 로그 0Bh에 **항목을 넣고**, 0이면 **넣지 않는다** |
| 39:32 | DTWIN Reads Threshold | DTWIN Reads Estimate가 이 값보다 작아지면 경고 |
| 47:40 | DTWIN Writes Threshold | DTWIN Writes Estimate가 이 값보다 작아지면 경고 |
| 55:48 | DTWIN Time Threshold | DTWIN Time Estimate가 이 값보다 작아지면 경고 |
| 나머지 | 예약 | [무시한다](set-features.md#예약된-비트) |

- **성공으로 완료하면 NVM Set은 NDWIN에 있다.** [5.21.1.19] `[결정]` 이미 켜져 있고 DTWIN에 있을 때 다시 켜도 NDWIN으로 옮긴다. 이벤트 설정만 바꾸려고 보낸 명령도 같다. 이미 NDWIN이면 머문 시간을 이어서 잰다.
- 준비 작업이 필요하면 완료를 늦출 수 있다. [5.21.1.19]
- Get Features는 CDW12와 같은 형식을 CQE Dword 0에, 이벤트 설정을 데이터 버퍼에 반환한다.
- 기본값은 꺼짐이고 이벤트도 모두 꺼짐이다. [5.21.1.19] `[결정]` 데이터도 모두 0h이다. 저장할 수 없다.
- `[결정]` 끄면 구간이 없어지고 대기 중인 이벤트를 지운다. 전원 차단이나 NVM Subsystem Reset, 그리고 마지막으로 13h를 성공시킨 컨트롤러의 Controller Level Reset에서 기본값(꺼짐)으로 돌아간다. 다른 컨트롤러의 리셋으로는 바뀌지 않는다.

## 구간 바꾸기 (FID 14h)

[5.21.1.20] CDW12 비트 02:00이 Window Select이다. 001b는 DTWIN, 010b는 NDWIN, 나머지는 예약이며 Invalid Field in Command로 중단한다.

- **Predictable Latency Mode가 꺼져 있으면 Set Features와 Get Features를 모두 Invalid Field in Command로 중단한다.**
- 성공으로 완료할 때 전환이 끝나 있어야 한다. Get Features는 지금 구간을 CQE Dword 0에 반환한다. 스스로 바뀐 것도 반영한다.
- DTWIN으로 바꾸는 명령이 NDWIN에 들어간 지 **NDWIN Time Minimum Low**가 되기 전에 오면 그때까지 완료를 늦춘다. 규격이 허용한다. 재는 방법은 [머문 시간](#dtwin에-들어갈-때의-추정값)과 같다. `[결정]` 다른 명령은 막지 않으며, 전환하기 전에 온 Abort로 중단할 수 있다.
- `[결정]` 이미 그 구간이면 바로 성공으로 완료한다. 머문 시간과 추정값을 되돌리지 않는다.
- 저장할 수 없다. `[결정]`

## 구간별 동작

- `[결정]` DTWIN에서는 garbage collection, 마모 평준화 같은 미룰 수 있는 내부 작업을 하지 않고 NDWIN에서 한다. 다음은 예외이다.
  - 5초 기한이 있는 [백그라운드 복구](read-verify.md#백그라운드-복구)는 DTWIN에서도 한다.
  - [영구 보호 데이터의 점검](permanent-protection-scan.md)은 기한을 넘길 것 같으면 NDWIN으로 바꾸고 한다.
- 예비 공간이 부족한 Endurance Group에서는 NDWIN에서도 [유지 관리 쓰기의 양을 묶는다](low-spare-maintenance.md). `[제품]`
- 한 NVM Set의 I/O가 다른 NVM Set의 서비스 품질에 영향을 주지 않게 한다. [8.18]

다음이면 컨트롤러가 스스로 NDWIN으로 바꾼다. [8.18.1]

| DTWIN에 들어간 뒤 | 로그의 이벤트 비트 |
|---|---|
| 읽은 양이 DTWIN Reads Typical을 넘음, 쓴 양이 DTWIN Writes Typical을 넘음, DTWIN Time Maximum이 지남 | 14 |
| Deterministic Excursion. 바로 조치해야 하는 드문 일이 생김. `[결정]` 유지 관리를 더 미룰 수 없게 된 때와, [주기 점검](permanent-protection-scan.md#주기)이 기한을 넘길 것 같아 바꾸는 때도 넣는다 | 15 |

`[결정]` 규격은 선택(may)으로 두지만 첫째 줄에 해당하면 바로 바꾼다. 줄어든 [추정값](#dtwin에-들어갈-때의-추정값)이 0h가 된 것만으로는 바꾸지 않는다. 규격이 정한 조건이 아니기 때문이다.

### 스스로 NDWIN으로 바꿀 때 먼저 받은 읽기

`[제품]` 한도를 넘겨 컨트롤러가 스스로 NDWIN으로 바꿀 때는, **그 전에 받은 읽기를 DTWIN의 지연 시간 보장 안에서 모두 끝낸 다음에 유지 관리 작업을 시작한다.** 호스트는 지연 시간이 보장된다고 믿고 그 읽기를 보냈다.

순서 `[결정]`

1. 위 표의 조건에 해당한다고 판정한다. 그 순간 구간을 NDWIN으로 바꾸고, 켜져 있으면 이벤트를 만든다. 이때부터 로그 0Ah의 Status와 FID 14h의 Get Features는 NDWIN이다. 그 뒤에 읽기를 보내는 호스트가 아직 보장된다고 믿지 않게 하기 위해서다.
2. 판정하기 전에 받은 읽기를 DTWIN에서와 같은 방법과 우선순위로 처리한다. 나중에 온 명령 때문에 늦추지 않는다.
3. 그 읽기를 모두 완료한 뒤(CQE를 올린 뒤. [호스트의 조치만 기다리는 것](completion-queue-full.md#다른-규칙과의-관계)은 예외) 유지 관리 작업을 시작한다. NDWIN에 머문 시간도 이때부터 잰다.

- `[제품]` "받은 읽기"는 1에서 구간을 바꾸기 전에 컨트롤러가 I/O Submission Queue에서 **이미 가져온** 그 NVM Set의 Read이다. Doorbell만 울리고 아직 가져오지 않은 것은 넣지 않는다. `[결정]` 모든 컨트롤러의 Read가 대상이며, 한도를 넘게 만든 Read도 넣는다.
- `[제품]` 받은 읽기를 **모두** [T_dt](#dtwin의-최대-지연-시간-t_dt) 안에 완료한다. **시간을 넘긴 읽기를 남겨 둔 채 유지 관리를 시작하지 않는다.** 따라서 유지 관리는 판정한 때부터 늦어도 T_dt 뒤에 시작한다.
- `[결정]` 리셋, 큐 삭제, Abort로 없어진 Read는 더 기다리지 않는다.
- `[결정]` 컨트롤러가 매체 읽기와 복구를 마쳤고 호스트의 조치만 기다리는 Read([CQ가 꽉 차서](completion-queue-full.md) CQE를 못 올리거나 [Bus Master가 꺼져](bus-master-disable.md) 전송을 못 함)는 여기서만 완료한 것으로 친다. 그 데이터는 컨트롤러 안에 들고 있으므로 유지 관리가 이 Read를 늦추지 않는다. 기다리면 CQE를 꺼내지 않는 호스트 하나가 유지 관리를 끝없이 막아 다른 호스트의 쓰기까지 멈춘다.
- `[결정]` Deterministic Excursion으로 바꿀 때도 같은 순서를 지킨다. 다만 기다리면 데이터를 잃거나 드라이브가 동작할 수 없는 일이면 바로 조치한다. 규격은 Deterministic Excursion을 컨트롤러가 바로 조치해야 하는 일로 정한다. [8.18] 유지 관리를 더 미룰 수 없게 되는 것과 점검 기한은 미리 알 수 있으므로, 늦어도 T_dt 전에 판정해 언제나 이 순서를 지킨다.
- `[결정]` 판정한 뒤에 가져온 읽기는 기다리지 않는다. 읽기가 계속 들어와도 유지 관리가 끝없이 밀리지 않는다.
- `[결정]` 쓰기는 기다리지 않는다. 앞서 받은 쓰기라도 빈 공간을 만들어야 처리할 수 있으면 3 뒤에 처리한다. Compare와 Verify도 기다리지 않는다.
- `[결정]` DTWIN에서도 하는 [백그라운드 복구](read-verify.md#백그라운드-복구)는 멈추지 않지만, 2의 읽기가 T_dt를 넘게 만들면 안 된다.
- `[결정]` 호스트가 FID 13h나 14h로 NDWIN으로 바꾼 때는 이 순서를 적용하지 않고 바로 유지 관리를 시작할 수 있다. 전환을 호스트가 정했기 때문이다.

예: 0 ms에 읽은 양이 DTWIN Reads Typical을 넘었다고 판정함

| 상황 | 결과 |
|---|---|
| 0 ms까지 가져온 Read 40개가 3 ms에 모두 끝남 | 0 ms부터 NDWIN으로 보고. 3 ms에 유지 관리를 시작하고 머문 시간을 재기 시작 |
| 위와 같고, 1 ms에 Read 10개를 더 가져옴 | 3 ms에 유지 관리를 시작한다. 10개는 기다리지 않는다 |
| -2 ms에 가져온 Read 하나가 매체 오류 복구로 가져온 때부터 80 ms 걸림 | 그 Read를 78 ms에 완료한 뒤 유지 관리를 시작한다 |
| -2 ms에 가져온 Read 하나가 복구를 마치지 못함 | 98 ms에 Unrecovered Read Error로 완료한 뒤 유지 관리를 시작한다 |
| 30 ms에 호스트가 FID 14h로 DTWIN을 요청함. 읽기는 3 ms에 끝났음 | 머문 시간은 3 ms부터 잰다. NDWIN Time Minimum Low가 될 때까지 완료를 늦춘다 |

### DTWIN의 최대 지연 시간 (T_dt)

DTWIN에서 처리하는 Read 하나가 걸릴 수 있는 가장 긴 시간이다. 제품 담당자가 값을 구현에 맡겨 다음과 같이 정한다. `[결정]`

- **T_dt = 100 ms**이다. Read를 가져온 때부터 CQE를 올릴 때까지이다. DTWIN에 들어가기 전에 가져온 Read는 들어간 때부터 잰다. 호스트의 조치만 기다린 시간은 넣지 않는다.
- 수명이 끝난 매체에서, 앞서 가져온 명령을 기다린 시간과 [쓸 수 있는 복구 수단을 모두 쓴 시간](command-common.md#limited-retry-lr)을 더해도 T_dt를 넘지 않게 설계한다. 모델이 100 ms 안에 할 수 없으면 복구를 줄이지 말고 T_dt를 그 모델에 맞게 늘린다. 상수 하나로 둔다.
- DTWIN에서는 T_dt 안에 끝낼 수 있는 만큼만 I/O 명령을 가져온다. 나머지는 Submission Queue에 둔다.
- 그래도 고장 등으로 T_dt까지 읽지 못하면 그때 Unrecovered Read Error, DNR=0으로 완료한다. 읽지 못한 블록과 아직 읽지 않은 블록은 [BDh로 채우며](read-verify.md#시간-한도로-끝낼-때), 채우는 시간까지 T_dt에 들어가게 한다. [실패 횟수](read-verify.md#매체-오류와-dnr)에 넣지 않고 [백그라운드 복구](read-verify.md#백그라운드-복구)를 한다. 정상 드라이브에서는 생기지 않아야 하는 마지막 수단이다.
- 호스트에 보고하는 필드는 없다. 모델마다의 값을 제품 문서에 적는다.

### DTWIN에 들어갈 때의 추정값

`[제품]` 유지 관리를 덜 끝내 놓고 온전한 구간을 약속하면 호스트가 믿고 쓰던 도중에 NDWIN으로 되돌아간다. NDWIN에 충분히 머물지 못한 채 DTWIN으로 넘어가면 **읽기, 쓰기, 시간 추정값 셋을 모두 머문 시간에 비례해 줄인 값**에서 시작한다.

- 비율 = min(1, NDWIN에 머문 시간 ÷ NDWIN Time Minimum High)
- 시작값 = DTWIN Reads Typical, DTWIN Writes Typical, DTWIN Time Maximum에 각각 비율을 곱한 값. 소수점 아래는 버린다 `[결정]`
- `[제품]` "충분히"의 기준은 언제나 NDWIN Time Minimum High이다. 직전 DTWIN을 짧게 써서 유지 관리할 것이 적었어도 온전한 값을 주지 않는다.
- `[결정]` 머문 시간은 NDWIN에 들어간 때부터 DTWIN으로 바꾸는 때까지이며, 완료를 늦춘 시간도 넣는다. 컨트롤러가 스스로 바꿨으면 [먼저 받은 읽기](#스스로-ndwin으로-바꿀-때-먼저-받은-읽기)를 끝내고 유지 관리를 시작한 때부터 잰다. 처음 켰을 때는 13h를 완료한 때부터 잰다. NDWIN에서 처리한 I/O의 양은 따지지 않는다.
- `[결정]` 시작값이 이미 경고 문턱값보다 작으면 들어간 때 바로 경고 이벤트가 생긴다.

DTWIN에 있는 동안 추정값은 0h까지 **줄기만 하고 늘지 않는다.** 조건이 갑자기 바뀐 것이 아니면 값도 갑자기 바뀌지 않는다. [8.18.1] `[결정]` 읽기는 4 KiB, 쓰기는 [Optimal Write Size](nvm-sets.md#nvm-set-list-identify-cns-04h)(128 KiB) 단위로 누적한 양만큼, 시간은 지난 ms만큼 줄인다. 로그를 읽을 때마다 그때의 값을 계산한다. 몰아서 갱신해 값이 한꺼번에 떨어지게 하지 않는다. 실제로 쓴 양을 세므로 평균을 내지 않아도 갑자기 바뀌지 않는다. 평균을 내는 것은 권장이다. [8.18.1] NDWIN에서는 지금 DTWIN으로 바꾸면 시작할 값을 보고한다. 꺼져 있으면 0h이다.

예: NDWIN Time Minimum High 10,000 ms, Low 1,000 ms, Reads Typical 1,000,000, Writes Typical 8,000, Time Maximum 60,000 ms

| NDWIN에 머문 시간 | 결과 | 읽기 / 쓰기 / 시간의 시작값 |
|---|---|---|
| 12,000 ms | 바로 전환 | 1,000,000 / 8,000 / 60,000 |
| 4,000 ms | 바로 전환 | 400,000 / 3,200 / 24,000 |
| 300 ms에 명령이 옴 | 1,000 ms까지 완료를 늦춤 | 100,000 / 800 / 6,000 |

### 예비 공간이 부족할 때

[유지 관리 쓰기를 묶는](low-spare-maintenance.md) 그룹에서는 NDWIN에 오래 머물러도 DTWIN에서 쓸 빈 공간이 다 준비되지 않는다. 시간에만 비례한 값은 온전한 구간을 약속하는 셈이 된다.

- `[결정]` 쓰기의 시작값은 시간에 비례해 줄인 값과, **이미 준비된 빈 공간으로 garbage collection 없이 받을 수 있는 양** 가운데 작은 쪽으로 한다. 읽기와 시간의 시작값은 시간에만 비례한다.
- `[결정]` Typical, Maximum, Minimum 값은 바꾸지 않는다. 규격이 수명 내내 같은 값으로 정한다. [5.14.1.10]

예: 위의 드라이브에서 NDWIN에 12,000 ms 머물렀고 준비된 빈 공간이 1,500개(128 KiB 단위)만큼 → 1,000,000 / 1,500 / 60,000

## Predictable Latency Per NVM Set 로그 (LID 0Ah)

512바이트이다. 대상 NVM Set은 CDW11의 Log Specific Identifier로 지정한다. 0h이면 [Invalid Field in Command로 중단한다](nvm-sets.md#nvm-set-identifier를-받는-명령). [4.9, 5.14.1.10] 없는 NVM Set도 같다. `[결정]`

| 바이트 | 필드 | 값 [Figure 209] |
|---|---|---|
| 00 | Status | 비트 2:0. 000b 꺼짐, 001b DTWIN, 010b NDWIN |
| 03:02 | Event Type | [이벤트](#이벤트) |
| 39:32 | DTWIN Reads Typical | 4 KiB 임의 읽기의 수 |
| 47:40 | DTWIN Writes Typical | Optimal Write Size 단위의 쓰기 수 |
| 55:48 | DTWIN Time Maximum | ms |
| 63:56 | NDWIN Time Minimum High | DTWIN Time Maximum을 다 쓰기 위해 준비하는 시간(ms) |
| 71:64 | NDWIN Time Minimum Low | 직전 DTWIN과 관계없이 머물러야 하는 최소 시간(ms) |
| 135:128, 143:136, 151:144 | DTWIN Reads, Writes, Time Estimate | [추정값](#dtwin에-들어갈-때의-추정값) |
| 나머지 | 예약 | 0h |

- 바이트 71:32의 다섯 값은 수명 전체의 최악값이며 동작 중에 바꾸지 않는다. [5.14.1.10] `[결정]` 모델마다 수명이 끝난 매체에서 재서 정한다. 0h로 두지 않고, Low ≤ High이다.
- RAE=0으로 읽어 성공으로 완료되면 그 NVM Set의 Event Type을 0h로 지우고 로그 0Bh에서 항목을 뺀다. [5.14.1.10]

### 이벤트

| Event Type 비트 | 생기는 때 |
|---|---|
| 0, 1, 2 | DTWIN Reads, Writes, Time Estimate가 문턱값보다 작아짐 |
| 14 | 전형값이나 최댓값을 넘어 스스로 NDWIN으로 바뀜 |
| 15 | Deterministic Excursion으로 스스로 NDWIN으로 바뀜 |

- 비트 0~2는 13h에서 그 경고를 켰을 때만 1로 한다. [Figure 313] `[결정]` 비트 14와 15도 켰을 때만 1로 한다.
- `[결정]` 경고는 DTWIN 한 번에 종류마다 한 번 생긴다.

## Predictable Latency Event Aggregate 로그 (LID 0Bh)

[5.14.1.11, Figure 210]

| 바이트 | 내용 |
|---|---|
| 07:00 | Number of Entries. 없으면 0h. 최대 NSETIDMAX |
| 09:08부터 2바이트씩 | 켜 둔 Predictable Latency Event가 대기 중인 NVM Set의 식별자 |

- **항목은 NVM Set Identifier의 오름차순으로 둔다.** 예: NVM Set 27, 13, 17에 이벤트가 대기 중이면 13, 17, 27 순이다.
- NVM Set 하나에 이벤트가 여러 개여도 항목은 하나이다. `[결정]`
- 항목은 그 NVM Set의 로그 0Ah를 RAE=0으로 읽어 성공으로 완료되면 뺀다. 로그 0Bh를 읽어서는 빼지 않는다.
- 새 항목이 들어갈 때 Predictable Latency Event Aggregate Log Change 이벤트(Notice, 04h)가 생긴다. FID 0Bh의 비트 12가 1인 컨트롤러에만이다. [5.21.1.11]
- `[결정]` 로그의 크기는 8 + 2 × NSETIDMAX바이트로 고정한다. 쓰지 않는 항목은 0h이다.
- **로그 끝을 넘어 읽으면 넘는 부분을 0h로 반환한다.** `[제품]` 버퍼를 건드리지 않는 [로그 01h~06h의 규칙](get-log-page.md#로그-끝을-넘는-요청)을 적용하지 않는다. LPO가 크기와 같으면 요청 길이 전체가 0h이다. LPO 자체가 크기보다 크면 Invalid Field in Command로 중단한다. [5.14]

## Read Recovery Level (FID 12h)

NVM Set의 읽기 복구를 얼마나 할지 정한다. [5.21.1.18, 8.16] CDW12 비트 03:00이 RRL이다. Get Features는 같은 형식으로 CQE Dword 0에 반환한다.

| Level | 동작 |
|---|---|
| 4 (기본값) | 지금의 읽기 복구 그대로이다 `[결정]` |
| 15 (Fast Fail) | 복구를 가장 적게 한다. `[결정]` ECC 정정과 첫 재시도 한 번까지만 하고 [매체 오류](read-verify.md#매체-오류와-dnr)로 완료한다 |

- 다른 Level은 Invalid Field in Command로 중단한다. `[결정]`
- 저장할 수 없지만 현재 값은 전원과 리셋을 거쳐 유지한다. [Figure 275] 비휘발성으로 저장한 뒤 CQE를 올린다. `[결정]`
- `[결정]` LR=1의 [TLER 한도](error-recovery.md#tler-재기)가 함께 있으면 먼저 걸리는 쪽을 따른다. Level 15의 제한 때문에 실패한 Read는 DNR을 0으로 둔다.
- `[제품]` **Level 15에서 Unrecovered Read Error로 실패한 블록은 명령을 완료한 뒤 곧바로 더 강한 복구로 다시 읽고, 읽히면 다른 위치로 옮겨 적는다.** 호스트는 다른 사본을 읽고 넘어가는 일이 많아, 고치지 않으면 같은 블록이 계속 실패한다. 자세한 것은 [백그라운드 복구](read-verify.md#백그라운드-복구)에 있다.
- `[결정]` 영구 보호 데이터의 점검, 백그라운드 복구, self-test 같은 내부 읽기에는 적용하지 않는다.

## 호스트가 지키는 전제 (권장)

- DTWIN에 머물려면 읽기, 쓰기, 시간이 로그 0Ah의 Typical과 Maximum 값을 넘지 않게 한다. 이 조건은 권장이 아니라 결정적 동작의 전제이다. [8.18, 8.18.1] 넘으면 [스스로 NDWIN으로 바꾼다](#구간별-동작).
- 추정값이 0h가 되기 전에 NDWIN으로 바꾸고, NDWIN에 NDWIN Time Minimum High만큼 머문다. 주기적인 유지 관리를 해야 DTWIN의 시간을 믿고 쓸 수 있다. NDWIN에서 호스트 I/O를 많이 하면 더 오래 머문다. [8.18.1, 8.18.2]
- 이벤트를 받으려면 NVM Set마다 [FID 13h](#켜고-끄기-fid-13h)로 이벤트와 문턱값을 정하고, FID 0Bh의 비트 12를 1로 한다. [8.18.3]
- NVM Set마다 다른 I/O Submission Queue를 쓴다. [8.18]

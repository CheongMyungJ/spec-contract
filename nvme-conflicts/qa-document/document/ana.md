# Asymmetric Namespace Access (ANA) 보고와 로그 (LID 0Ch)

컨트롤러마다 네임스페이스에 접근하는 특성(ANA 상태)이 다를 수 있음을 호스트에 알린다. [8.20]

| 문서 | 내용 |
|---|---|
| 이 문서 | 상태와 그룹, 지원 보고, 로그, 이벤트 |
| [ana-transition.md](ana-transition.md) | 상태를 바꾸는 때와 절차, 실패와 다시 시도, 여러 그룹의 순서, Persistent Loss로 바꾸는 조건 |
| [ana-commands.md](ana-commands.md) | 상태마다의 명령 처리와 상태 코드 |
| [ana-host.md](ana-host.md) | 호스트가 지키는 전제 |

## 지원 범위와 구성

`[결정]` ANA Reporting을 다음과 같이 지원한다. NVM Set은 [하나](nvm-sets.md#지원-범위와-구성)라서 평소의 경로 성능은 그룹마다 다르지 않다. 그래도 그룹을 나누는 것은 [전이](ana-transition.md)로 멈추는 I/O와 ANA Persistent Loss로 잃는 네임스페이스를 한 그룹으로 좁히기 위해서다.

| 항목 | 값 |
|---|---|
| ANA Group | 4개, 식별자 1h~4h. 모든 네임스페이스가 그 가운데 [하나에 속한다](#네임스페이스의-그룹-정하기) |
| 쓰는 상태 | ANA Optimized(01h), ANA Non-Optimized(02h), ANA Persistent Loss(04h) `[제품]`, ANA Change(0Fh) `[제품]` |
| 쓰지 않는 상태 | ANA Inaccessible(03h). [쓰게 되면 지킬 조건](ana-commands.md#ana-inaccessible을-지원하게-되면) |

- 상태는 컨트롤러와 ANA Group 사이의 관계이다. 같은 그룹이라도 컨트롤러마다 다를 수 있다. [8.20.3]
- 같은 그룹의 네임스페이스는 언제나 상태가 같고 함께 바뀐다. 그룹의 식별자는 NVM subsystem 안에서 고유하다. [8.20.2]
- Optimized와 Non-Optimized에서는 모든 명령을 정상 처리한다. [8.20.3.1, 8.20.3.2] 이 상태를 이유로 명령을 중단하지 않는다. 다른 것은 성능과 [쓰기를 완료하는 때](write-cache.md#non-optimized-경로로-들어온-쓰기)이다. 나머지 상태는 [ana-commands.md](ana-commands.md)를 따른다.

### 네임스페이스의 그룹 정하기

`[결정]` 네임스페이스를 만들 때 컨트롤러가 한 번 정하고, 지울 때까지 바꾸지 않는다. 비휘발성으로 저장한다.

1. ANA Persistent Loss인 컨트롤러가 가장 적은 그룹만 남긴다. 처음부터 어떤 컨트롤러에 [연결할 수 없는](namespace-attachment.md#검사와-상태) 네임스페이스를 되도록 만들지 않는다.
2. 그 가운데 속한 네임스페이스의 수가 가장 적은 그룹을 고른다. 연결되지 않은 네임스페이스도 센다.
3. 같으면 식별자가 가장 작은 그룹을 고른다.

- 그룹이 하나이던 펌웨어에서 만든 네임스페이스는 갱신한 뒤에도 1h에 그대로 둔다. 연결된 동안 ANAGRPID를 바꾸면 안 되기 때문이다. [8.20.2]
- 포맷, sanitize, 연결과 분리로 바꾸지 않는다.

예: 그룹 1h~4h에 네임스페이스가 5, 0, 0, 1개 있고 ANA Persistent Loss인 컨트롤러가 없다 → 2h. 컨트롤러 하나가 2h에 대해 ANA Persistent Loss이면 → 3h.

### 상태 정하기

`[결정]` 평소의 상태를 정하는 기준이다. 치명적 오류로 [Optimized 자리를 넘기거나 이어받은 동안](ana-transition.md#optimized-자리-이어받기)과 [ANA Persistent Loss](ana-transition.md#persistent-loss로-바꾸기)에서는 그 규칙이 앞선다.

- 컨트롤러의 매체 경로로 잰 4 KiB 임의 읽기의 평균 지연이 가장 빠른 I/O 컨트롤러보다 10% 넘게 길면 Non-Optimized, 아니면 Optimized이다. 하드웨어 구성마다 설계할 때 재서 정한다. 경로가 모두 같으면 모든 컨트롤러가 Optimized이다. 한 그룹에 Optimized인 컨트롤러가 여럿이어도 된다. 하나로 제한하면 대부분의 부 컨트롤러가 Non-Optimized가 되어 쓰기를 모두 [매체에 기록한 뒤 완료해야](write-cache.md#non-optimized-경로로-들어온-쓰기) 하기 때문이다.
- **확인 필요:** 10%는 임시값이다. 하드웨어 담당자가 실제 경로의 지연을 확인해 확정한다. 그 전에도 이 값으로 구현하되, 기준값과 하드웨어 구성별 상태를 한곳에 모아 두어 로그나 이벤트의 코드를 고치지 않고 바꿀 수 있게 한다. 확정하면 이 항목을 지우고 위의 값을 고친다.
- 부하나 온도 때문에 잠깐 느려진 것으로는 바꾸지 않는다.
- 내부 경로가 바뀌어(예: 경로 고장으로 우회) 위의 기준이 달라지면 바꾼다. 바꿀 때는 언제나 ANA Change를 거쳐 [전이 절차](ana-transition.md#전이-절차)를 따른다. `[제품]` 예전에는 ANA Change 없이 1초 안에 바꿨다.

### 지원 보고

I/O 컨트롤러의 Identify Controller [5.15.2.2]

| 바이트 | 필드 | 값 |
|---|---|---|
| 76 | CMIC 비트 3 | 1. ANA Reporting 지원 [8.20.1] |
| 95:92 | OAES 비트 11 | 1. [async-event-request.md](async-event-request.md#지원-보고-oaes) |
| 342 | ANATT | 14h(20초) `[결정]`. [전이의 한도](ana-transition.md#용어와-값)보다 커야 하고 0h이면 안 된다 |
| 343 | ANACAP | 5Bh. 비트 0(Optimized), 비트 1(Non-Optimized), 비트 3(Persistent Loss), 비트 4(Change), 비트 6(연결된 동안 ANAGRPID가 바뀌지 않음) `[결정]`이 1. 보고할 수 있는 상태의 비트는 반드시 1이다 [8.20.1] |
| 347:344 | ANAGRPMAX | 4h `[결정]` |
| 351:348 | NANAGRPID | 4h `[결정]` |

- ANA Reporting을 지원하면 MNAN은 0h가 아니면서 NN 이하여야 한다. [5.15.2.2] [보고하는 값](namespace-management.md)은 이를 만족한다.
- I/O 컨트롤러는 모든 네임스페이스의 Identify Namespace에서 ANAGRPID(바이트 95:92)에 그 네임스페이스의 [그룹](#네임스페이스의-그룹-정하기)(1h~4h)을 보고한다. 어느 I/O 컨트롤러로 읽어도 같다. `[결정]` 연결된 네임스페이스는 유효한 값(0h가 아니고 ANAGRPMAX 이하)이어야 한다. [5.15.2.1, 8.20.2]
- 호스트는 네임스페이스를 만들 때 그룹을 고를 수 없다. ANACAP 비트 7이 0이기 때문이다. [namespace-management.md](namespace-management.md#생성)를 따른다.
- ANACAP 비트 6이 1이므로 네임스페이스가 어느 컨트롤러에든 연결되어 있는 동안 ANAGRPID를 바꾸지 않는다. [8.20.2]
- `[제품]` 관리 전용 컨트롤러는 ANA Reporting을 지원하지 않는다고 보고한다. CMIC 비트 3, OAES 비트 11과 위의 나머지 필드가 모두 0이다. 규격 8.20.1은 모든 컨트롤러의 지원을 요구하지만, Figure 432는 관리 전용 컨트롤러에서 이 로그를 금지하고 연결할 네임스페이스도 없다. 제품 담당자가 Figure 432를 따르기로 했다(2026-12-27). 관리 전용 컨트롤러가 Identify CNS 11h로 반환하는 ANAGRPID도 [0h여야 한다](identify-namespace.md#anagrpid-바이트-9592). [5.15.2.1]

## Asymmetric Namespace Access 로그 (LID 0Ch)

I/O 컨트롤러만 지원한다. 컨트롤러 범위이다. [Figure 195, 432]

### 명령

LSP(CDW10 비트 11:08)의 비트 08이 Return Groups Only(RGO)이다. 비트 11:09는 예약이며 [무시한다](reserved-fields.md#검사하지-않는-것). [Figure 211]

| RGO | 반환하는 ANA Group Descriptor [5.14.1.12] |
|---|---|
| 1 | Number of NSID Values를 0h로 하고 Namespace Identifier를 넣지 않는다 |
| 0 | 이 컨트롤러에 연결된 네임스페이스 가운데 그룹에 속한 것의 NSID를 모두 넣고, Number of NSID Values에 그 수를 넣는다 |

- 로그의 크기는 담긴 내용에 따라 바뀐다. 16 + 32 × descriptor 수 + 4 × 넣은 NSID 수(바이트)이다. RGO=1이면 마지막 항이 없다. LPO와 [로그 끝](get-log-page.md#로그-끝을-넘는-요청)은 그 명령의 RGO와 그때의 내용으로 구한 크기로 판단한다. `[결정]`
- `[결정]` RGO=0인데 LPO가 0h가 아니어도 중단하지 않는다. 0h로 두는 것은 [호스트에 대한 권장](#호스트가-지키는-전제-권장)이다.
- sanitize 중에도 [읽을 수 있다](sanitize-operation.md#진행-중과-실패-상태의-명령-제한). [8.15.1]

### 형식

[Figure 212]

| 바이트 | 필드 | 값 |
|---|---|---|
| 07:00 | Change Count | [아래](#로그의-change-count) |
| 09:08 | Number of ANA Group Descriptors | descriptor의 수 |
| 15:10 | 예약 | 0h |
| 16부터 | ANA Group Descriptor | 하나씩 빈틈없이 이어 둔다 |

- 이 컨트롤러에 연결된 네임스페이스가 있는 ANA Group마다 descriptor를 **하나씩** 넣는다. 연결된 네임스페이스가 없는 그룹은 넣지 않는다.
- **ANA Group Identifier의 오름차순**으로 넣는다.

ANA Group Descriptor [Figure 213]

| 바이트 | 필드 | 값 |
|---|---|---|
| 03:00 | ANA Group ID | 그룹의 식별자. 1h~4h |
| 07:04 | Number of NSID Values | 넣은 NSID의 수. RGO=1이면 0h |
| 15:08 | Change Count | [아래](#descriptor의-change-count) |
| 16 비트 07:04 | 예약 | 0h |
| 16 비트 03:00 | Asymmetric Namespace Access State | 이 컨트롤러에서의 상태. 01h, 02h, 04h, 0Fh |
| 31:17 | 예약 | 0h |
| 32부터 | Namespace Identifier | 4바이트씩. **NSID의 오름차순** |

### 로그의 Change Count

- Controller Level Reset 뒤 0h에서 시작하고 로그의 내용이 바뀔 때마다 1 늘린다. 이벤트를 보내지 않는 변화도 센다. [Figure 212]
- **FFFFFFFF_FFFFFFFFh에서 늘리면 0h가 된다.** [Figure 212]
- `[결정]` RGO=0일 때의 내용을 기준으로 센다. RGO=1로 읽어도 같은 값을 반환한다. 연결이나 분리 하나, 상태 변경 하나가 적용될 때마다 1이다. ANA Change에 들어가는 것도 상태 변경 하나이다. 따라서 전이 한 번에 2가 늘고, 실패해 돌아와도 2가 는다.
- 연결, 분리, 삭제, 상태 변경과 Change Count는 원자적으로 함께 바꾼다. `[결정]`

### Descriptor의 Change Count

- `[결정]` 모든 descriptor에서 보고한다. 0h는 보고하지 않는다는 뜻이므로 쓰지 않는다.
- Controller Level Reset 뒤 1h에서 시작하고, descriptor의 데이터(상태, 속한 NSID)가 바뀔 때마다 1 늘린다. [Figure 213] RGO=0일 때의 데이터를 기준으로 한다. `[결정]`
- **FFFFFFFF_FFFFFFFFh에서 늘리면 1h가 된다.** 0h가 되면 안 된다. [Figure 213]

#### 로그에서 빠졌다가 다시 나타난 그룹

`[제품]` 1로 돌아가면 호스트가 예전에 읽어 둔 번호와 우연히 같아져서 바뀐 것을 놓칠 수 있다.

- `[제품]` 연결된 네임스페이스가 없어 로그에서 빠졌던 그룹이 **리셋 없이** 다시 나타나면, 1h부터 다시 세지 않고 **빠지기 직전에 보고하던 값에 1을 더한 값**으로 시작한다. 직전 값이 FFFFFFFF_FFFFFFFFh이면 1h이다. `[결정]`
- `[결정]` 빠져 있는 동안 상태가 여러 번 바뀌었어도 1만 더한다. 여러 번 빠졌다 나타나면 그때마다 1을 더한다.
- `[제품]` Controller Level Reset 뒤에는 모든 그룹을 1h부터 센다. 리셋 전에 빠졌다가 리셋 뒤에 나타난 그룹도 1h이다. 리셋 전의 값을 이어 가지 않는다.
- `[결정]` 컨트롤러마다 따로 기억한다. 리셋 없이 펌웨어를 활성화해도 두 Change Count와 기억한 값을 유지한다.
- 리셋 뒤 처음 나타난 그룹은 1h이다.

예: 네임스페이스 1과 2가 그룹 1h에 속하고 다른 그룹에는 네임스페이스가 없다.

| 순서 | 로그의 Change Count | 그룹 1h의 Change Count |
|---|---|---|
| Controller Reset 뒤. NSID 1만 연결됨 | 0 | 1 |
| NSID 2를 연결 | 1 | 2 |
| 상태가 Optimized에서 ANA Change로 바뀜 | 2 | 3 |
| 이어서 Non-Optimized로 바뀜 | 3 | 4 |
| NSID 1을 분리 | 4 | 5 |
| NSID 2를 분리 | 5 | 없음(로그에서 빠짐) |
| 상태가 Optimized로 바뀜 | 5 | 없음 |
| NSID 1을 연결 | 6 | 6 |
| Controller Reset | 0 | 1 |

## Asymmetric Namespace Access Change 이벤트

Notice(010b), Information 03h, Log Page Identifier 0Ch이다. [Figure 149]

- FID 0Bh의 비트 11이 1인 컨트롤러에서, 연결된 네임스페이스가 있는 그룹의 상태가 다음과 같이 되면 생긴다. [8.20.3.6]
  - 그 컨트롤러에서의 상태가 Optimized, Non-Optimized, ANA Persistent Loss로 바뀜
  - 상태를 바꾸기 시작했으나 [실패해](ana-transition.md#전이-실패) 이전 상태로 돌아감. `[결정]` 이전 상태에 다시 들어간 것과 합쳐 이벤트는 하나이다
- ANA Change에 들어갈 때는 보내지 않는다. [8.20.3.6]
- 상태가 바뀐 컨트롤러가 보낸다. 네임스페이스를 연결해 상태가 새로 보이는 것은 해당하지 않는다. [8.20.3.6]
- **네임스페이스의 연결, 분리, 삭제로 로그가 바뀐 때에는 보내지 않는다.** 이때는 [Namespace Attribute Changed](namespace-change-notice.md)를 보낸다. [5.2.1]
- 연결된 네임스페이스가 없으면 상태가 바뀌어도 생기지 않는다.
- 네임스페이스의 ANAGRPID가 바뀌면 보내야 한다. [5.15.2.1, 8.20.2, 8.20.3.6] 우리 제품은 [바꾸지 않는다](#네임스페이스의-그룹-정하기).
- `[결정]` 비트 11을 켜는 것만으로는 생기지 않는다.
- 로그 0Ch를 RAE=0으로 읽어 성공하면 [해소한다](async-event-reporting.md#해소). RGO 값은 가리지 않는다. `[결정]`

## 호스트가 지키는 전제 (권장)

로그를 읽을 때의 권장이다. [5.14.1.12] 컨트롤러를 고르고 다시 보내는 방법은 [ana-host.md](ana-host.md)에 있다.

- RGO가 0이면 LPOL과 LPOU를 0h로 둔다.
- 여러 명령으로 나누어 읽었으면(예: LPOL이나 LPOU를 씀) header를 다시 읽어 로그의 Change Count가 처음 읽은 값과 같은지 확인한다. 다르면 읽은 데이터가 일관되지 않으므로 로그를 다시 읽는다.
- descriptor의 Change Count가 0h이면 이 값으로 변화를 판단하지 않고 내용을 직접 비교한다. 우리 제품은 0h를 보고하지 않는다.

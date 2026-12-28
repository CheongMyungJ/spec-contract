# ANA 상태마다의 명령 처리

컨트롤러와 네임스페이스가 속한 ANA Group의 상태에 따라 명령을 어떻게 처리하는지 다룬다. [8.20.3, 8.20.4] 상태를 바꾸는 절차는 [ana-transition.md](ana-transition.md)에 있다.

## 상태와 상태 코드

| 상태 | 명령 | 중단할 때의 상태 코드 | DNR `[결정]` |
|---|---|---|---|
| Optimized, Non-Optimized | 모두 정상 처리한다. [8.20.3.1, 8.20.3.2] Non-Optimized의 쓰기는 [매체에 기록한 뒤 완료한다](write-cache.md#non-optimized-경로로-들어온-쓰기) `[제품]` | - | - |
| ANA Change | [아래](#admin-명령)에 적은 것을 빼고 중단한다 [8.20.3.5] | Asymmetric Access Transition (3h, 03h) | 0 |
| ANA Persistent Loss | 위와 같음 [8.20.3.4] | Asymmetric Access Persistent Loss (3h, 01h) | 1 |
| ANA Inaccessible | [쓰지 않는다](#ana-inaccessible을-지원하게-되면) | - | - |

아래에서 "그 상태 코드"는 이 표에서 상태에 맞는 코드이다.

## 명령이 상태에 걸리는 조건

ANA Change나 ANA Persistent Loss인 그룹을 "막힌 그룹"이라 한다. 컨트롤러에 연결된 네임스페이스가 있는 그룹만 본다. `[결정]`

| 명령의 NSID | 걸리는 조건 |
|---|---|
| 네임스페이스 하나 | 그 네임스페이스의 그룹이 막힘 [8.20.3.4, 8.20.3.5] |
| FFFFFFFFh | 막힌 그룹이 하나라도 있음. Set Features는 [8.20.4], 나머지는 `[결정]`. Flush는 [아래](#io-명령) |
| 0h(Set Features, Get Features) | 연결된 그룹이 **모두** 막힘 `[결정]`. 한 그룹 때문에 다른 그룹을 쓰는 호스트의 설정까지 막지 않는다 |

- `[결정]` 막힌 그룹이 여럿이면 ANA Change인 것이 있으면 Asymmetric Access Transition, 아니면 Asymmetric Access Persistent Loss이다.
- NSID 검사를 통과한 뒤에 본다. 연결되지 않은 네임스페이스에는 ANA 상태를 적용하지 않는다. `[결정]`

## I/O 명령

- 막힌 그룹의 네임스페이스에 대한 I/O 명령은 읽기, 쓰기, Reservation 명령을 가리지 않고 그 상태 코드로 중단한다. 검사하는 자리는 [command-common.md](command-common.md#검사-순서)에 있다.
- 결합 명령은 둘 다 중단한다. `[결정]`
- `[결정]` NSID=FFFFFFFFh인 Flush는 ANA Change인 그룹이 있으면 Asymmetric Access Transition으로 중단한다. ANA Persistent Loss인 그룹은 빼고 나머지를 처리한다. 이 상태에 들어가기 전에 [캐시를 매체에 기록하기](ana-transition.md#캐시-정리) 때문이다.

## Admin 명령

[Figure 498]

| 명령 | ANA Change | ANA Persistent Loss |
|---|---|---|
| NSID를 쓰지 않는 명령(큐 만들기와 지우기, Abort, Asynchronous Event Request, Keep Alive, 펌웨어 명령 등) | 영향 없음 | 영향 없음 |
| Get Log Page | 영향 없음 | 영향 없음 |
| Identify | 영향 없음 | NUSE와 NVMCAP이 0h이다 |
| Get Features | [쓸 수 없는 FID](#쓸-수-없는-fid)는 중단 | 왼쪽과 같음 |
| Set Features | 쓸 수 없는 FID, NSID=FFFFFFFFh, SV=1은 중단 | **FID와 관계없이 중단** |
| NSID를 쓰는 나머지(Format NVM, Namespace Attachment, 네임스페이스 삭제, Device Self-test, Directive, Get LBA Status 등) | 중단 [8.20.3.5] | 중단 [8.20.3.4] |

- 모두 [걸리는 조건](#명령이-상태에-걸리는-조건)에 맞을 때이고, 그 상태 코드로 중단한다.
- `[결정]` 네임스페이스 생성(NSID=0h), NSID=0h인 Device Self-test, Sanitize, Security Send, Security Receive는 대상 네임스페이스를 지정하지 않으므로 영향이 없다. 단, 전이하는 동안 온 Sanitize는 [기다린다](ana-transition.md#다른-작업과-겹칠-때).
- Namespace Attachment와 삭제는 그 그룹이 막히지 않은 다른 컨트롤러나 관리 전용 컨트롤러로 보내면 된다. ANA Persistent Loss인 컨트롤러에서 네임스페이스를 분리하는 것도 그렇게 할 수 있어야 한다. `[결정]`
- `[결정]` ANA Persistent Loss인 컨트롤러에 네임스페이스를 연결하는 요청은 어느 컨트롤러로 왔든 [ANA Attach Failed](namespace-attachment.md#검사와-상태)로 중단한다.

### 쓸 수 없는 FID

| FID | Feature |
|---|---|
| 03h | LBA Range Type. 우리 제품은 [지원하지 않으므로](lba-range-type.md) 상태와 관계없이 Invalid Field in Command이다 |
| 05h | Error Recovery |
| 0Ah | Write Atomicity Normal |
| 82h | Reservation Notification Mask |
| 83h | Reservation Persistence |

### Set Features

- ANA Change에서는 값을 저장할 수 없다. [8.20.4] `[결정]` SV=1이면 Asymmetric Access Transition으로 중단한다. 잠깐의 상태이므로 Feature Identifier Not Saveable을 쓰지 않는다. 저장할 수 없는 Feature이면 평소대로 Feature Identifier Not Saveable이다.
- ANA Persistent Loss에서는 규격이 FID를 가리지 않고 중단하게 한다. [8.20.4] 연결된 그룹이 모두 이 상태인 컨트롤러에서는 Number of Queues(07h)나 Asynchronous Event Configuration(0Bh)도 중단된다.
- 중단하면 어느 값도 바꾸지 않는다. 검사하는 자리는 [set-features.md](set-features.md#검사-순서)에 있다.

| 명령 | ANA Change | ANA Persistent Loss |
|---|---|---|
| Get Features 05h, 막힌 네임스페이스 | Transition | Persistent Loss |
| Get Features 84h, 막힌 네임스페이스 | 정상 | 정상 |
| Set Features 84h, 막힌 네임스페이스 | 정상 | Persistent Loss |
| Set Features 0Bh, NSID=0h, 다른 그룹이 Optimized | 정상 | 정상 |
| Set Features 0Bh, NSID=0h, 연결된 그룹이 모두 막힘 | 정상 | Persistent Loss |
| Set Features 06h, NSID=FFFFFFFFh | Transition | Persistent Loss |

### Identify

- ANA Persistent Loss인 컨트롤러는 그 네임스페이스의 NUSE와 NVMCAP을 0h로 보고한다. 다른 컨트롤러와 [관리 전용 컨트롤러](controller-types.md)는 원래 값을 보고한다. [5.15.2.1, 6.1.7, 8.20.3.4]
- 이 때문에 값이 바뀐 것으로 [Namespace Attribute Changed를 보내지 않는다](namespace-change-notice.md#알리는-변화). [5.2.1]
- 관리 전용 컨트롤러에는 ANA 상태가 없으므로 이 문서의 중단을 적용하지 않는다. `[결정]`

### Error Information 로그

규격은 막힌 그룹의 네임스페이스에 대한 항목이 없어도 된다고 한다. [8.20.4]

- `[결정]` Asymmetric Access Transition과 Asymmetric Access Persistent Loss로 중단한 명령은 항목을 만들지 않고 More를 0으로 한다. 짧은 시간에 많이 생겨 다른 오류를 밀어내기 때문이다.
- `[결정]` 이미 있던 항목은 상태가 바뀌어도 지우지 않는다.

## ANA Inaccessible을 지원하게 되면

`[결정]` 우리 제품은 이 상태를 쓰지 않고 [ANACAP 비트 2](ana.md#지원-보고)를 0으로 보고한다. 규격에서 선택이고 [8.20.3.3], 이 상태가 필요한 규칙이 없다. 쓰게 되면 다음을 지킨다.

- ANACAP 비트 2를 1로 한다. [8.20.1]
- 상태 코드는 Asymmetric Access Inaccessible(3h, 02h)이다. 8.20.4에 적힌 것을 뺀 명령을 이 코드로 중단한다. [8.20.3.3]
- Get Features와 Set Features는 ANA Change와 같은 조건으로 이 코드로 중단한다. 저장할 수 없고, NSID=FFFFFFFFh인 Set Features도 중단한다. [8.20.4]
- NUSE와 NVMCAP을 0h로 보고한다. [8.20.3.3]
- 이 상태에 들어갈 때 이벤트를 보낸다. [8.20.3.6]

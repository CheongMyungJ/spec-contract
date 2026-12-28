# 컨트롤러와 네임스페이스 공유

공유 네임스페이스는 NVM subsystem의 컨트롤러 둘 이상이 함께 접근할 수 있는 네임스페이스이다. [1.4.1, 1.6.37]

## 컨트롤러와 PCI Function

- PCI Express 포트에 Function이 하나뿐이면 컨트롤러를 PCI Function 0에 둔다. [1.4.1]
- 포트가 여러 개이고 각 포트에 Function이 하나씩이면, 컨트롤러는 저마다 자기 포트의 Function 0이다. [1.4.1, Figure 5]
- 한 포트에 Function이 여러 개이면 컨트롤러마다 다른 Function에 둔다. [1.4.1, Figure 4]
- 한 포트의 리셋은 그 포트의 컨트롤러에만 영향을 준다. 다른 컨트롤러와 공유 네임스페이스, 다른 컨트롤러가 공유 네임스페이스에서 하던 동작에는 영향을 주지 않는다. [1.4.1]
- `[제품]` 포트가 같든 다르든, 한 컨트롤러의 Function Level Reset 때문에 다른 컨트롤러의 I/O가 실패하거나 눈에 띄게 멈추지 않게 한다. [function-level-reset.md](function-level-reset.md#다른-컨트롤러에-미치는-영향)를 따른다.

## 식별과 보고

- 포트가 둘 이상인 제품은 컨트롤러 번호로 포트를 알 수 있다. [controller-id.md](controller-id.md)를 따른다. `[제품]`
- 공유 네임스페이스의 NSID는 접근할 수 있는 모든 컨트롤러에서 같다. [1.4.1] 전체 고유성 규칙은 [namespace-capacity.md](namespace-capacity.md#nsid-고유성)에 있다.
- 공유 네임스페이스의 Identify Namespace 데이터는 어느 컨트롤러로 읽어도 내용이 같다. [1.4.1] 예외는 [ANA Persistent Loss인 컨트롤러의 NUSE와 NVMCAP](ana-commands.md#identify)이다.
- 여러 컨트롤러에 동시에 연결될 수 있는 네임스페이스는 NMIC(Identify Namespace 바이트 30)의 비트 0을 1로 보고한다. 비트 7:1은 예약이다. [5.15.2.1] 연결과 분리는 [namespace-attachment.md](namespace-attachment.md)에 있다.

## 쓰기 원자성

- 공유 네임스페이스에 대한 동작은 명령을 받은 컨트롤러의 원자성 수준으로 원자적이다. [1.4.1, 6.4]
- 네임스페이스를 공유하는 컨트롤러끼리 원자성 수준이 같을 필요는 없다. [1.4.1] 다르면 각 컨트롤러가 자기 Identify Controller에 자기 값(AWUN, AWUPF, ACWU)을 보고하고 지킨다.
- Identify Namespace의 값은 컨트롤러마다 다를 수 없다. 따라서 NAWUN, NAWUPF, NACWU는 이 네임스페이스에 접근하는 모든 컨트롤러가 지킬 수 있는 값이면서, 각 컨트롤러의 기준값보다 크거나 같아야 한다. [1.4.1, 6.4] 값의 조건은 [atomicity.md](atomicity.md#보고하는-필드의-값-조건)에 있다.
- DN(Write Atomicity Normal)은 컨트롤러마다 따로 적용한다. [5.21.1.10]

## 쓰기 캐시

`[제품]` 공유하는 컨트롤러 중 하나라도 캐시를 껐으면, 캐시를 켠 컨트롤러로 들어온 쓰기도 매체에 기록한 다음 완료한다. [write-cache.md](write-cache.md#쓰기-완료-규칙)를 따른다.

`[제품]` ANA Non-Optimized인 컨트롤러로 들어온 쓰기도 [매체에 기록한 다음 완료한다](write-cache.md#non-optimized-경로로-들어온-쓰기).

## 컨트롤러 사이의 순서

- 서로 다른 컨트롤러로 보낸 명령 사이에 순서가 필요하면 호스트 소프트웨어나 응용 프로그램이 지킨다. [1.4.1] 컨트롤러가 순서를 맞출 의무는 없다.
- 다음은 이와 별개로 컨트롤러가 지킨다.
  - 원자성과 쓰기 후 읽기: [atomicity.md](atomicity.md)
  - 같은 블록을 기다리는 Compare and Write 결합 명령의 순서 `[제품]`: [compare-and-write.md](compare-and-write.md#컨트롤러-간-실행-순서)
  - 쓰기 보호로 전환할 때 먼저 가져온 쓰기 마치기 `[제품]`: [write-protection-state.md](write-protection-state.md#보호로-전환하는-절차)

## 호스트가 지키는 전제

- 여러 호스트가 공유 네임스페이스에 동시에 접근하려면 호스트끼리 조율해야 한다. 그 방법은 규격의 범위 밖이다. [1.4.1]

# 초기화 순서

전원 인가나 리셋 뒤에 호스트가 밟는 순서와, 그때 컨트롤러가 맞춰 주어야 하는 동작을 다룬다. RDY를 올리고 내리는 규칙은 [controller-enable-reset.md](controller-enable-reset.md)에 있다.

## 호스트의 초기화 순서

규격이 호스트에 권장하는 순서이다. [7.6.1] D3에서 나올 때도 같은 순서를 따르는 것이 권장된다. [7.6.1]

| 단계 | 호스트 | 컨트롤러가 할 일 |
|---|---|---|
| 1 | PCI와 PCI Express 레지스터를 설정한다. I/O 큐 수가 정해질 때까지 인터럽트를 하나만 쓴다(핀, 단일 MSI, MSI-X 하나) | vector가 하나뿐이어도 Admin 명령의 완료를 알린다. Admin Completion Queue는 항상 vector 0을 쓴다 |
| 2 | RDY가 0이 되기를 기다린다 | 앞선 리셋이 끝나면 RDY를 0으로 내린다 |
| 3 | AQA, ASQ, ACQ로 Admin Queue를 설정한다 | [Admin Queue](queues-and-doorbells.md#admin-queue) |
| 4 | CC의 AMS, MPS, CSS를 설정한다 | [CC](controller-registers.md#cc) |
| 5 | CC.EN을 1로 쓴다 | 활성화를 시작한다 |
| 6 | RDY가 1이 되기를 기다린다 | 명령을 처리할 준비가 되면 RDY를 1로 올린다 |
| 7 | Identify Controller로 컨트롤러의 구성을, 이어서 네임스페이스마다 Identify Namespace로 구성을 확인한다 | RDY=1이면 항상 응답한다. [복구 중](power-loss-recovery.md)에도 같다 |
| 8 | Set Features(Number of Queues)로 I/O 큐 수를 정한 뒤 MSI나 MSI-X를 설정한다 | [아래](#io-큐-수-정하기-fid-07h) |
| 9 | 필요한 수와 지원하는 수에 맞춰 I/O Completion Queue를 만든다 | Create I/O Completion Queue를 처리한다 |
| 10 | 같은 방법으로 I/O Submission Queue를 만든다 | Create I/O Submission Queue를 처리한다 |
| 11 | Set Features(Asynchronous Event Configuration)로 선택 이벤트를 켜고, 알맞은 수의 Asynchronous Event Request를 제출한다. RDY=1 뒤 언제든 할 수 있다 | 이벤트가 생기면 대기 중인 Asynchronous Event Request로 [알린다](async-event-reporting.md) |

- 이 순서가 끝나면 컨트롤러는 Admin 명령과 I/O 명령을 처리할 준비가 되어 있어야 한다. [7.6.1] 전원 차단 뒤의 복구가 남아 있으면 I/O 명령을 받아 Namespace Not Ready로 완료한다. 규격은 네임스페이스가 준비되기 전에도 RDY를 1로 올릴 수 있게 한다. [3.1.5]
- `[결정]` RDY=1 뒤에 온 명령이 이 순서와 다르다는 이유만으로 거절하지 않는다. 명령마다 정해진 조건만 검사한다.

## Controller Level Reset 뒤에 다시 시작하기

호스트는 다음을 해야 한다(shall). [7.3.2]

1. 필요한 레지스터를 다시 설정한다.
2. CC.EN을 1로 쓴다.
3. RDY가 1이 되기를 기다린다.
4. 필요한 Admin 명령으로 컨트롤러를 설정한다.
5. 필요한 I/O Completion Queue와 I/O Submission Queue를 만든다.
6. 정상 I/O를 진행한다.

- 리셋하면 I/O 큐와, 저장되지도 [유지되지도](set-features.md#리셋-뒤의-값) 않는 Feature 값이 없어진다. 컨트롤러는 이전 큐나 값을 되살리지 않는다. `[결정]` 되돌리는 범위는 [controller-enable-reset.md](controller-enable-reset.md#controller-reset에서-할-일)에 있다.
- 셧다운이 끝난 뒤(SHST=10b) 명령을 다시 실행하려면 Controller Reset(EN을 1에서 0으로)을 한 다음 초기화 순서를 밟아야 한다. [3.1.6, 7.6.2]

## I/O 큐 수 정하기 (FID 07h)

[5.21.1.7]

| 위치 | 비트 31:16 | 비트 15:0 |
|---|---|---|
| Set Features의 CDW11 | 요청한 I/O Completion Queue 수(NCQR) | 요청한 I/O Submission Queue 수(NSQR) |
| Set/Get Features의 CQE Dword 0 | 할당한 I/O Completion Queue 수(NCQA) | 할당한 I/O Submission Queue 수(NSQA) |

- 네 값 모두 0's based이며 Admin Queue는 넣지 않는다. 각각 적어도 1개를 할당한다. 할당한 수는 요청한 수보다 적거나 많을 수 있다.
- NCQR이나 NSQR이 65,535이면 Invalid Field in Command로 중단한다. 규격의 권장이며 그대로 따른다. `[결정]`
- I/O 큐를 하나라도 만든 뒤에 온 Set Features는 Command Sequence Error로 중단한다.
- 할당한 값은 다음 리셋까지 바꾸지 않는다. `[결정]` I/O 큐를 만들기 전에 Set Features가 다시 와도 처음 할당한 값을 반환한다.
- 최대 큐 수는 하드웨어 자원에 맞춰 구현에서 정한다. `[결정]` 부 컨트롤러는 [배정받은 VQ Resource](virtualization.md#자원) 수에서 Admin 큐 하나를 뺀 수이다.
- `[결정]` 이 Set Features가 오지 않은 채 큐를 만들면 최대 큐 수를 할당한 것으로 본다. Get Features도 그 값을 반환한다.
- Create 명령의 식별자, 크기, interrupt vector 검사는 [queue-creation.md](queue-creation.md#검사-순서)에 있다.

## Software Progress Marker (FID 80h)

OS가 뜨지 못한 채 부트 소프트웨어만 몇 번 실행되었는지 호스트가 기록하는 값이다. [5.21.1.25, 7.6.1.1]

- `[결정]` 지원한다. 규격에서는 선택 기능이지만, 부트 소프트웨어와 OS 드라이버가 초기화를 마치면서 갱신하도록 규격이 권장한다.
- CDW11 비트 7:0이 Pre-boot Software Load Count(PBSLC)이고 비트 31:8은 예약이며 [검사하지 않고 무시한다](reserved-fields.md#검사하지-않는-것). Get Features는 같은 형식으로 CQE Dword 0에 반환한다.
- 전원을 껐다 켜거나 리셋해도 값을 유지한다. [5.21, 5.21.1.25] 부 컨트롤러는 [ACT=7h로 Offline이 될 때](secondary-offline.md#저장된-feature-값-지우기) 0h로 되돌린다. `[결정]` `[결정]` 비휘발성으로 저장한 뒤 Set Features를 완료한다.
- `[결정]` 제조 때의 값은 0h이다. saveable이 아닌 기능으로 보고하고, SV=1이면 Feature Identifier Not Saveable로 중단한다. SV 없이도 값은 유지된다.
- `[결정]` 컨트롤러는 받은 값을 저장할 뿐 스스로 늘리거나 지우지 않는다. 이 값에 따른 동작은 [아래의 캡처](#부팅-실패가-되풀이될-때)뿐이다.

### 부팅 실패가 되풀이될 때

`[제품]` 운영체제까지 못 가는 부팅이 되풀이되면 호스트가 캡처를 요청할 기회조차 없다. **PBSLC가 5 이상으로 올라가면** 컨트롤러가 스스로 내부 상태를 캡처해 [Telemetry Controller-Initiated 로그](telemetry.md#스스로-캡처하는-원인)(원인 코드 0007h)에 담는다.

- `[제품]` **이전 값이 4 이하이고 새 값이 5 이상일 때만** 캡처한다. 6, 7, …로 더 늘 때는 다시 캡처하지 않는다. `[결정]` 0에서 7로 뛰어도 해당한다. 4 이하로 내려갔다가 다시 5 이상이 되면 새로 캡처한다.
- `[제품]` **그 컨트롤러에 아직 읽어 가지 않은 자체 로그의 캡처가 있으면 이 캡처를 하지 않는다.** CFS를 1로 만드는 치명적 원인을 뺀 나머지 원인에 똑같이 적용하는 [규칙](telemetry.md#읽어-가지-않은-캡처를-덮어쓰지-않기)이며, [건너뛴 횟수](telemetry.md#건너뛴-횟수)에 넣는다. 호스트가 나중에 이전 캡처를 읽어도 대신 캡처하지 않는다.
- `[결정]` Set Features를 먼저 완료하고 캡처한다. 캡처가 실패하거나 건너뛰어도 명령의 결과는 바뀌지 않는다. PBSLC를 저장한 뒤 캡처를 마치기 전에 리셋되거나 전원이 끊기면 다시 활성화된 뒤 같은 조건을 확인하고 캡처한다.
- `[결정]` 세부 코드(바이트 419:416)에 새 PBSLC를 넣는다. 전원이 끊긴 부팅의 내부 메모리는 남아 있지 않으므로, 영역 1에 비휘발성으로 남은 지난 부팅의 리셋 원인, 내부 이벤트, 오류 기록을 반드시 넣는다.

| 이전 값 → 새 값 | 캡처 |
|---|---|
| 4 → 5, 0 → 7. Data Available이 0h | 한다 |
| 4 → 5, Data Available이 1h | 하지 않는다. 그 뒤 6이 되어도 하지 않는다 |
| 5 → 6, 5 → 5, 7 → 6 | 하지 않는다 |
| 6 → 0 → 1 … → 5 | 5가 될 때 다시 한다 |

호스트가 지키는 전제(권장): 부트 소프트웨어는 초기화에 성공한 뒤 이전 값에 1을 더해 쓰고, 이미 255이면 그대로 둔다. OS 드라이버는 OS 초기화에 성공한 뒤 0h를 쓴다. [5.21.1.25]

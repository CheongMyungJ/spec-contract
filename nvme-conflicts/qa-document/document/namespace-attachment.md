# 네임스페이스 연결과 분리

Namespace Attachment 명령(15h)을 다룬다. [5.19, 8.12] 네임스페이스를 만들고 지우는 것은 [namespace-management.md](namespace-management.md)에 있다. 두 명령은 [반드시 함께 지원한다](namespace-management.md#지원). [5.19, 5.20]

## 명령

- CDW10 비트 3:0(SEL)이 0h이면 연결, 1h이면 분리, 나머지는 예약이며 Invalid Field in Command로 중단한다. [5.19]
- 대상 컨트롤러는 호스트에서 받는 4,096바이트의 Controller List로 지정한다. 바이트 01:00이 개수, 그 뒤가 2바이트씩의 컨트롤러 식별자(오름차순)이다. [4.11, 5.19]
- PRP2는 PRP List의 주소가 아니다. 데이터가 넘는 페이지 경계가 많아야 하나이기 때문이다. [5.19] PRP2는 항상 두 번째 페이지의 주소로 해석한다.
- 연결 상태는 비휘발성으로 저장한 뒤 완료한다. 모든 리셋과 전원 차단 뒤에도 유지한다. [5.19]
- 관리 전용 컨트롤러가 이 명령이나 Namespace Management를 처리하는 중에 I/O 컨트롤러로 온 명령은 [기다린다](controller-types.md#관리-명령이-겹칠-때). `[제품]` 아래의 2초는 이 기다림이 끝나고 분리를 처리하기 시작한 때부터 잰다. `[결정]`
- 연결과 분리는 I/O 컨트롤러의 [ANA 로그](ana.md#로그의-change-count)도 바꾼다. 로그에서 빠졌다가 다시 나타난 그룹의 Change Count는 [이어서 센다](ana.md#로그에서-빠졌다가-다시-나타난-그룹). `[제품]`
- 쓰기 보호된 네임스페이스에도 [허용한다](write-protection-commands.md#허용하는-명령). [8.19.1.1]

## 검사와 상태

| 조건 | 상태 |
|---|---|
| NSID가 0h이거나 NN보다 큼 | Invalid Namespace or Format [6.1.5] |
| NSID가 FFFFFFFFh. 이 명령은 지원하지 않는다 | Invalid Field in Command [Figure 141, 4.2] |
| 할당되지 않은 NSID | Invalid Field in Command [6.1.5] |
| 다른 호스트의 [예약](reservation.md#예약의-종류와-접근-제한)이 있어 권한이 없음. 연결과 분리 모두 | Reservation Conflict [8.8.3] |
| 개수가 0h이거나 2,047보다 큼, 식별자가 오름차순이 아니거나 겹침, 없는 컨트롤러임, [관리 전용 컨트롤러](controller-types.md)임 | Controller List Invalid [5.19.1] `[결정]` |
| 연결: 이미 연결된 컨트롤러 | Namespace Already Attached [5.19.1] |
| 연결: 공유할 수 없는(NMIC 비트 0=0) 네임스페이스가 이미 다른 컨트롤러에 연결됨 | Namespace Is Private [5.19.1] |
| 연결: 네임스페이스가 속한 그룹이 [ANA Persistent Loss](ana-transition.md#바꾼-뒤)인 컨트롤러. 위의 둘보다 나중에 검사한다 `[결정]` | ANA Attach Failed [5.19.1] |
| 분리: 연결되지 않은 컨트롤러 | Namespace Not Attached [5.19.1] |

- 명령을 받은 컨트롤러에서 그 네임스페이스가 ANA Change나 ANA Persistent Loss이면 [중단한다](ana-commands.md#admin-명령). `[결정]` NSID 검사 다음에 본다. 다른 컨트롤러로 보내면 전이가 끝나기를 [기다렸다가](ana-transition.md#다른-작업과-겹칠-때) 처리한다.
- 할당된 NSID이면 명령을 받은 컨트롤러에 연결되어 있지 않아도 inactive라는 이유로 중단하지 않는다. `[결정]` 연결하려는 네임스페이스는 원래 inactive이다.
- `[결정]` Controller List Invalid는 목록 전체를 먼저 검사해서, 해당하면 아무것도 바꾸지 않고 중단한다.
- 나머지 조건은 목록 순서대로 처리한다. 오류가 난 항목부터는 처리하지 않는다. 앞에서 처리한 항목은 그대로 둔다. [5.19.1]
- 실패하면 첫 번째로 실패한 항목의 바이트 오프셋을 Error Information 로그의 Command Specific Information에 넣는다. [5.19.1] `[결정]` 개수가 잘못되었으면 0h를 넣는다.

## 연결할 때

- 연결할 컨트롤러가 쓰기 캐시를 껐으면 [write-cache.md](write-cache.md#캐시를-끌-때)의 1, 2단계를 마친 뒤 연결한다.
- 연결되면 그 컨트롤러에서 NSID가 active가 된다. [6.1.4]
- 같은 호스트의 다른 컨트롤러에서 Streams를 켜 두었으면 [그 상태를 함께 쓴다](directives.md#켜짐-상태). [9.2.2.1] 분리로 그 호스트의 마지막 컨트롤러가 빠지면 [꺼진다](directives.md#상태가-없어지는-때). `[결정]`

## 분리할 때 I/O 마치기

`[제품]` 그 순간 겹친 쓰기를 그냥 버리면 파일 시스템 입장에서는 이미 보낸 기록이 사라진다.

1. 분리할 컨트롤러가 이미 가져온 그 네임스페이스의 I/O 명령을 평소대로 처리해 완료한다.
2. 모두 끝나거나 **2초**가 지나면 다음으로 간다. `[제품]` 모두 끝나면 2초를 채우지 않는다. `[결정]`
3. 끝나지 않은 명령을 중단한다. `[제품]`
4. 분리를 비휘발성으로 저장하고 적용한 뒤 명령을 완료한다.

### 기다리는 명령

`[결정]`

- 분리를 처리하기 시작한 시점에 분리할 컨트롤러가 가져왔고 아직 끝나지 않은 I/O 명령이다. 읽기와 쓰기를 가리지 않는다. 다른 컨트롤러의 명령은 기다리지 않으며 계속 정상으로 처리한다.
- 결합 명령의 첫째만 가져왔고 둘째가 제출되어 있으면 둘째를 가져와 함께 마친다. [잘못된 Doorbell 값으로 멈춘 큐](invalid-doorbell.md#이미-가져온-명령)에서는 가져오지 않는다.
- 처리를 마쳤지만 Completion Queue에 자리가 없어 CQE만 못 올린 명령은 기다리지 않는다. 중단하지도 않으며, 자리가 나면 원래 상태로 올린다.
- NSID=FFFFFFFFh인 Flush도 기다린다. 시간이 지나면 중단하지 않고 분리하는 네임스페이스만 빼고 계속한다.
- 여러 컨트롤러를 분리하면 한꺼번에 기다린다. 2초는 명령 전체에 한 번 적용한다.

### 기다리는 동안 새로 온 명령

`[결정]` 분리를 처리하기 시작한 뒤 그 네임스페이스에 새로 온 명령은 실행하지 않고 붙들어 둔다. 분리되면 Invalid Field in Command로 중단하고, 분리하지 않게 되면 정상 처리한다. 계속 들어오는 I/O 때문에 분리가 끝나지 않는 것을 막는다.

### 끝나지 않은 명령의 중단

- 상태는 Invalid Field in Command이다. 규격은 분리된 뒤 남은 명령을 inactive NSID로 온 것처럼 처리하게 한다. [8.12]
- `[결정]` 데이터 전송을 모두 멈춘 뒤 분리를 적용한다. 그 뒤에는 중단한 명령이 호스트 메모리나 매체를 바꾸지 않는다.
- `[결정]` 중단한 Write의 결과는 다음을 지킨다. 같은 네임스페이스를 쓰는 다른 컨트롤러가 계속 읽을 수 있기 때문이다.
  - AWUPF 크기 이하이면 이후 읽기는 [예전 데이터를 반환한다](atomicity.md#nawupf-크기-이하이고-nabspf-경계를-넘지-않는-쓰기). [5.15.2.2]
  - 그보다 크면 새 데이터가 [시작 LBA부터 빈틈없이 이어지고](atomicity.md#nawupf-크기보다-큰-write) 그 뒤는 예전 데이터이다.
- `[결정]` 데이터를 받기 시작한 Write도 중단할 수 있다. Abort의 [예외](abort.md#데이터를-받기-시작한-write)는 적용하지 않는다.
- `[결정]` 중단한 명령의 CQE는 분리 명령의 CQE보다 먼저 올린다. Completion Queue에 자리가 없는 명령은 기다리지 않는다.

이미 완료된 쓰기는 분리와 관계없이 유지한다. 캐시에 있는 데이터도 버리지 않는다. `[결정]`

| 상황 | 결과 |
|---|---|
| 남은 I/O 20개가 40 ms에 모두 끝남 | 40 ms에 분리하고 성공으로 완료 |
| 2초에 Write 하나가 남음 | 그 Write를 Invalid Field in Command로 중단하고 분리 |
| 기다리는 동안 새 Write가 옴 | 실행하지 않고, 분리 뒤 Invalid Field in Command |
| 컨트롤러 A에서 분리, 네임스페이스는 B에도 연결됨 | B의 I/O는 영향을 받지 않음 |

### 기다리는 동안 다른 일이 생기면

`[결정]`

| 일 | 처리 |
|---|---|
| 분리 명령에 Abort | 분리하지 않고 Command Abort Requested로 완료 |
| 분리 명령을 받은 컨트롤러의 Controller Level Reset, 셧다운에서 명령 버리기 | 분리하지 않는다 |
| 분리할 다른 컨트롤러의 리셋 | 그 컨트롤러의 명령은 더 기다리지 않고 분리한다 |
| 분리를 적용한 뒤 전원 차단 | 분리된 상태를 유지한다 |
| 네임스페이스 삭제나 같은 네임스페이스의 다른 Namespace Attachment | 앞의 분리가 끝난 뒤 처리한다. [6초가 지난 경우](controller-types.md#6초가-지나-함께-처리할-때)는 예외이다 |
| Sanitize 시작 | 분리하지 않고 [Sanitize In Progress로 중단](sanitize-command.md#기다리는-동안-상황이-바뀌면) |

## 알림

연결되거나 분리된 컨트롤러는 Changed Namespace List 로그에 NSID를 넣고 Namespace Attribute Changed를 보낸다. 보내는 조건과 [짧은 시간의 변화를 모아 한 번만 보내는 방법](namespace-change-notice.md#모아서-보내기)은 [namespace-change-notice.md](namespace-change-notice.md)에 있다. [5.2.1, 8.12] `[제품]`

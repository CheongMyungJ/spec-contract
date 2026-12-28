# Reservation Notification 로그 (LID 80h)

예약(reservation)이 다른 호스트 때문에 바뀐 것을 알리는 로그이다. [5.14.1.16.1, 8.8.1]

예약의 지원 보고와 동작은 [reservation.md](reservation.md)에, 명령은 [reservation-commands.md](reservation-commands.md)에 있다. 관리 전용 컨트롤러는 이 로그가 [금지](controller-types.md#지원하는-로그)이다.

## 알림이 생기는 때

- 컨트롤러에 연결된 네임스페이스에서 [마스크](#마스크)하지 않은 예약 알림이 생기면 로그 페이지를 하나 만들어 대기열의 끝에 넣는다. [5.14.1.16.1] 어떤 일에 어느 호스트의 컨트롤러가 어떤 알림을 받는지는 [reservation.md](reservation.md#예약이-풀리는-때)에 있다.
- 대기열은 컨트롤러마다 따로이다. `[결정]` 64개를 담는다.
- Controller Level Reset, 전원 차단, [Host Identifier 변경](#host-identifier가-바뀔-때)에서 대기열을 비운다. `[결정]` 네임스페이스를 분리하거나 지워도 이미 넣은 알림은 남긴다.

### 만드는 순서

`[제품]` 권한을 잃은 호스트는 새 보유자가 움직이기 전에 알아야 하고, 남은 등록자는 새 예약이 확정된 다음에 알아야 헛된 획득 요청을 보내지 않는다.

| 알림 | 일으키는 명령 | 만드는 때 `[제품]` |
|---|---|---|
| Registration Preempted | Preempt, Preempt and Abort | 명령의 CQE를 올리기 **전에** 모두 만든다 |
| Reservation Preempted | Clear | 위와 같음 |
| Reservation Released | 종류가 바뀐 Preempt와 Preempt and Abort, Release, 등록 해제 | 명령의 CQE를 올린 **뒤에** 만든다 |

- `[결정]` CQE 전의 알림은 상태를 바꾼 뒤 바로 만든다. Preempt and Abort가 [대상 명령을 기다리기](reservation-commands.md#preempt-and-abort) 전이다. 다른 컨트롤러의 대기열까지 모두 넣은 것을 확인하고 CQE를 올린다.
- `[결정]` 마스크했거나 대기열이 꽉 차 [버린](#대기열이-꽉-찼을-때) 알림은 만든 것으로 친다. 이벤트를 알리는 AER의 CQE는 기다리지 않는다. AER이 없는 호스트 때문에 명령이 끝나지 않으면 안 된다.
- `[결정]` Reservation Released는 CQE를 올린 뒤 미루지 않고 바로 만든다. 받을 컨트롤러의 Host Identifier가 그사이 바뀌었으면 만들지 않는다.
- `[결정]` 상태를 바꾼 명령이 CQE 없이 없어지면(리셋, 큐 삭제 등) 없어진 때에 Reservation Released를 만든다. 규격은 CQE와 관계없이 알림이 생기게 한다. [8.8.4, 8.8.6, 8.8.7]
- `[제품]` Completion Queue에 자리가 없어 CQE를 못 올리면 자리가 나서 **올린 뒤에** 만든다. 시간이 지났다고 먼저 만들지 않는다.
- `[결정]` 그동안 다음 예약 명령을 막지 않으며, 그 명령의 알림이 먼저 대기열에 들어갈 수 있다. 대기열의 순서와 Log Page Count는 알림을 만든 순서이다. 호스트는 알림을 읽은 뒤 Reservation Report로 지금 상태를 확인한다.

예: WE-RO의 보유자 A, 등록자 B와 C(key가 모두 다름). B가 A의 key로 RTYPE=EA인 Preempt를 보냄 → 상태 변화 → A에 Registration Preempted → B의 CQE → C에 Reservation Released

### 마스크

FID 82h(Reservation Notification Mask)의 CDW11 비트가 1이면 그 종류의 알림을 만들지 않는다. 컨트롤러마다, 네임스페이스마다 따로이다. 예약을 지원하면 필수인 Feature이다. [5.21.1.27]

| 비트 | 알림 |
|---|---|
| 1 | Registration Preempted |
| 2 | Reservation Released |
| 3 | Reservation Preempted |

- 비트 0과 31:04는 예약이다. Get Features는 같은 형식으로 CQE Dword 0에 반환한다.
- NSID=FFFFFFFFh인 Set Features는 연결된 모든 네임스페이스에 적용한다. Get Features에서는 Invalid Field in Command로 중단한다.
- 잘못된 NSID이면 [공통 규칙](set-features.md#nsid)과 달리 0h나 NN보다 큰 값도 Invalid Field in Command로 중단한다.
- `[결정]` 저장할 수 없다. 기본값은 0h(모두 알림)이며 Controller Level Reset과 새로 연결할 때 기본값이 된다.
- `[결정]` 마스크한 알림에는 Log Page Count도 늘리지 않는다.

## 형식

64바이트이다. [Figure 241]

| 바이트 | 필드 | 값 |
|---|---|---|
| 07:00 | Log Page Count | 알림의 번호. [아래](#log-page-count) |
| 08 | Reservation Notification Log Page Type | 0h 빈 로그, 1h Registration Preempted, 2h Reservation Released, 3h Reservation Preempted |
| 09 | Number of Available Log Pages | **이것을 빼고** 아직 읽지 않은 로그 페이지의 수. 255보다 많으면 255 |
| 11:10 | 예약 | 0h |
| 15:12 | Namespace ID | 알림이 생긴 네임스페이스 |
| 63:16 | 예약 | 0h |

## 읽기

- 대기열에서 **가장 오래된 것 하나**를 반환하고 대기열에서 뺀다. [5.14.1.16.1]
- **대기열이 비어 있으면 모든 필드가 0h인 빈 로그를 반환한다.** 오류로 하지 않는다. Log Page Count도 0h이다. [5.14.1.16.1]
- `[결정]` RAE 값과 관계없이 뺀다. RAE는 이벤트의 해소만 정한다.
- `[결정]` 명령이 성공으로 완료될 때 뺀다. 중단하거나 실패한 명령으로는 빼지 않는다. 일부 바이트만 읽었어도 빼고, LPO가 64여서 전송한 데이터가 없으면 빼지 않는다.
- sanitize가 진행 중이거나 실패 상태여도 [읽을 수 있다](sanitize-operation.md#진행-중과-실패-상태의-명령-제한). [8.15.1]

## Log Page Count

- Controller Level Reset 뒤 0h에서 시작하고, 알림을 일으킨 이벤트마다 1 늘린다. **대기열에 넣었는지와 관계없다.** 첫 알림의 번호는 1h이다. [Figure 241]
- FFFFFFFF_FFFFFFFFh에서 늘리면 1h가 된다. 0h는 빈 로그만 뜻한다. [Figure 241]
- 대기열이 빈 뒤에 생긴 알림도 마지막 번호에서 이어서 늘린다. [Figure 241]

### 대기열이 꽉 찼을 때

- 새 알림은 버린다. 대신 **대기열의 마지막 알림의 Log Page Count를, 버린 알림의 번호로 올린다.** [5.14.1.16.1] 나머지 필드는 바꾸지 않는다. 호스트는 번호가 건너뛴 것을 보고 놓친 것을 안다.
- `[제품]` 놓친 수를 Persistent Event Log에 [0312h](persistent-event-vendor.md#놓친-예약-알림-0312h)로 남긴다.

예: 대기열에 번호 1~64가 있을 때 알림 3개가 더 생김 → 마지막 알림의 번호가 67이 된다. 호스트가 하나를 읽으면 번호 1을 받고, 0312h에 3을 남긴다. 다음 알림의 번호는 68이다.

### Host Identifier가 바뀔 때

`[제품]` 이전 호스트의 예약 알림을 새 호스트가 자기 일로 알고, 갖고 있지도 않은 권한을 복구하려 들 수 있다. [FID 81h](reservation.md#host-identifier-fid-81h)의 Set Features로 **Host Identifier가 다른 값이 되면** 그 컨트롤러의 대기열에 있는 알림을 모두 버린다.

- `[결정]` 새 값을 적용하는 것과 버리는 것을 원자적으로 하고, 그 뒤에 CQE를 올린다. 새 값이 적용된 뒤의 로그 읽기에 이전 알림이 나오면 안 된다.
- `[결정]` 값과 크기가 모두 같으면 버리지 않는다. 명령이 실패해도 버리지 않는다. 다른 컨트롤러의 대기열은 그대로 둔다.
- `[결정]` 아직 알리지 않은 Reservation Log Page Available 이벤트도 버린다. 이미 알린 이벤트는 그대로 두며, 호스트가 로그를 읽으면 빈 로그를 받고 해소된다.
- `[결정]` Log Page Count는 되돌리지 않고 이어서 센다. 버린 알림은 [놓친 알림](persistent-event-vendor.md#놓친-예약-알림-0312h)으로 세지 않는다. 그때까지 대기열이 꽉 차서 놓친 것이 있으면 0312h를 남긴다.

## Reservation Log Page Available 이벤트

[비동기 이벤트](async-event-request.md#우리-제품이-보내는-이벤트) 110b, Information 00h, Log Page Identifier 80h이다. [Figure 150]

- 로그 페이지를 대기열에 넣을 때 생긴다. 마스크로 막았거나 버린 알림으로는 생기지 않는다. `[결정]`
- 호스트가 이 로그를 RAE=0으로 읽어 성공하면 [해소한다](async-event-reporting.md#해소). [5.2] `[결정]` 남은 로그 페이지가 있어도 해소한다. 호스트는 Number of Available Log Pages가 0h가 될 때까지 읽어야 한다.
- FID 0Bh로 끌 수 없다. `[결정]` 유형이 같은 Sanitize Operation Completed와는 [가려짐과 순서](async-event-reporting.md#고르는-순서)를 함께 적용한다.

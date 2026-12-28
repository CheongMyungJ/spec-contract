# Persistent Event Log: Set Feature 이벤트 (0Bh)

성공한 Set Features의 내용을 남긴다. [5.14.1.13.1.11] 로그 전체의 규칙은 [persistent-event-log.md](persistent-event-log.md)에 있다. header의 Event Type은 0Bh, Event Type Revision은 01h이다.

## 기록하는 조건

다음을 모두 만족하면 기록한다. [5.14.1.13.1.11]

1. Set Features 명령이 성공으로 완료된다.
2. 아래 [대상 Feature](#대상-feature)이다.
3. 설정이 실제로 바뀐다.

- `[결정]` 같은 값을 다시 설정한 명령은 기록하지 않는다(규격은 선택으로 둔다). SV=1이면 현재 값이 같아도 저장된 값이 바뀌면 바뀐 것으로 본다.
- `[결정]` 리셋 때문에 기본값으로 돌아가는 것은 Set Features가 아니므로 기록하지 않는다.

## 대상 Feature

규격이 기록을 허용(O)하고 우리 제품이 지원하는 Feature이다. `[결정]` [Figure 426, 427, 434, 435]

| Feature | Dword Count | Memory Buffer | Completion Dword 0 | NSID |
|---|---|---|---|---|
| 01h, 04h, 06h, 08h, 09h, 0Ah, 0Fh, 10h | 2 | 없음 | 넣지 않음 | |
| 0Dh Host Memory Buffer | 6 | 없음 | 넣지 않음 | |
| 11h Non-Operational Power State Config, 18h Endurance Group Event Configuration | 2 | 없음 | 넣지 않음 | |
| 12h Read Recovery Level Config | 3 | 없음 | 넣지 않음 | |
| 13h Predictable Latency Mode Config. I/O 컨트롤러만. 관리 전용 컨트롤러에서는 규격이 금지한다 | 3 | 512바이트 | 넣지 않음 | |
| 15h LBA Status Information Attributes | 2 | 없음 | 넣음. 실제로 적용한 값이다 | |
| 05h Error Recovery, 82h Reservation Notification Mask, 83h Reservation Persistence, 84h Namespace Write Protection Config | 2 | 없음 | 넣지 않음 | 넣음 |
| 07h Number of Queues | 2 | 없음 | 넣음 | |
| 0Ch Autonomous Power State Transition | 2 | 256바이트 | 넣지 않음 | |
| 16h Host Behavior Support | 1 | 512바이트 | 넣지 않음 | |
| 81h Host Identifier | 2 | 8 또는 16바이트(명령의 EXHID에 따름) | 넣지 않음 | |

- **기록하지 않는 것**: 0Eh Timestamp(규격이 금지), 14h Predictable Latency Mode Window(I/O 컨트롤러에서 규격이 금지. 관리 전용 컨트롤러도 같게 한다 `[결정]`), 02h Power Management, 0Bh Asynchronous Event Configuration, 80h Software Progress Marker(규격이 권장하지 않음). Timestamp의 변경은 [Timestamp Change](persistent-event-types.md#timestamp-change-03h)로 남긴다.
- 그 밖에 "실제 지원 여부대로" 지원하는 Feature는 Figure 426, 427, 434, 435의 Logged in Persistent Event Log 열이 O이면 대상에 넣고 이 표에 더한다. `[결정]` 이 표에 없는 Feature도 **그 Feature가 쓰는, 예약되지 않은 Command Dword를 모두 담는다.** [Figure 231]

## 형식

[Figure 231] Dword Count를 D, Memory Buffer Count를 M이라 한다.

| 바이트 | 필드 | 값 |
|---|---|---|
| 03:00 | Set Feature Event Layout | 비트 31:16은 M(없으면 0h), 비트 15:04는 0, 비트 03은 Completion Dword 0을 넣으면 1, 비트 02:00은 D. 0h와 7h는 쓰지 않는다 |
| (4D+3):4 | Command Dwords | CDW10부터 D개를 차례로, 명령에 온 그대로 |
| 이어서 M바이트 | Memory Buffer | 명령이 가져온 데이터. M이 0h이면 이 필드가 없다 |
| 이어서 4바이트 | Command Completion Dword 0 | 비트 03이 1일 때만 있다 |

- `[결정]` Set Feature Event 형식에는 네임스페이스를 적을 자리가 없다. 표에서 NSID를 넣는 Feature는 [공급사 고유 정보](persistent-event-log.md#이벤트-header)에 명령의 NSID(4바이트)를 넣는다. VSIL은 4h이다.
- sanitize가 끝나면 Memory Buffer를 [0으로 지운다](persistent-event-retention.md#sanitize와의-관계). `[제품]`

## 잦은 변경 모으기

`[제품]` 설정을 수시로 건드리는 관리 도구 때문에 로그가 꽉 차는 것을 막으면서, 마지막 설정은 이력에 남긴다.

- `[제품]` **첫 변경은 바로 기록한다.** 그 뒤 **60초** 안에 온 변경은 기록하지 않고 모았다가, 60초가 지나면 **마지막으로 성공한 것 하나만** 기록한다. 모은 것이 없으면 기록하지 않는다.
- `[제품]` **같은 컨트롤러의 같은 FID이면 하나로 합친다.** 네임스페이스, 온도 센서와 문턱값의 종류, interrupt vector처럼 대상이 달라도 나누지 않는다. 그래서 60초 안에 여러 대상을 바꾸면 첫 변경과 마지막 변경의 대상만 이력에 남는다. 제품 담당자가 알고 정했다(2026-12-27).
- `[결정]` 60초는 첫 변경을 기록한 때부터 잰다. 도중의 변경으로 늘리지 않는다. 60초가 지난 뒤의 다음 변경이 새 첫 변경이다.
- `[결정]` "마지막으로 성공한 것"은 [기록 조건](#기록하는-조건)을 만족한 변경 가운데 마지막이다. 도중에 처음 값으로 돌아왔어도 기록한다.
- `[결정]` 이벤트의 내용과 Event Timestamp는 그 마지막 명령의 것이다.
- `[결정]` 60초가 지나기 전에 그 컨트롤러가 리셋되거나 전원이 끊기면 더 기다리지 않는다. 모은 것을 [Power-on or Reset보다 먼저](persistent-event-retention.md#전원-차단과-리셋을-넘긴-이벤트) 기록하고 60초를 끝낸다.

예: 같은 컨트롤러에서 FID 04h

| 시각 | 변경 | 기록 |
|---|---|---|
| 0초 | 센서 1의 문턱값 340 K | 바로 기록 |
| 10초 | 센서 1의 문턱값 345 K | |
| 30초 | 센서 2의 문턱값 350 K | |
| 40초 | 센서 2의 문턱값 350 K(같은 값) | |
| 50초 | FID 08h 변경 | 바로 기록. FID가 다르다 |
| 60초 | | 30초의 것(센서 2, 350 K)을 기록. 센서 1의 345 K는 남지 않는다 |
| 70초 | 센서 1의 문턱값 342 K | 바로 기록 |

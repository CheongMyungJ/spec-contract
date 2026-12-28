# Persistent Event Log: 지원 범위, 형식, 읽기 (LID 0Dh)

특정 명령에 한정되지 않는 중요한 이벤트를 전원과 리셋을 넘어 보관하는 로그이다. NVM subsystem 전체에 하나이다. [5.14.1.13]

| 문서 | 내용 |
|---|---|
| 이 문서 | 지원, 기록하는 컨트롤러, header 형식, 읽기와 reporting context |
| [persistent-event-retention.md](persistent-event-retention.md) | 저장, 순서, 공간이 모자랄 때, 전원 차단과 리셋, sanitize 뒤의 내용 |
| [persistent-event-types.md](persistent-event-types.md) | 스냅샷, 펌웨어, 시각, 리셋, 네임스페이스, 포맷, sanitize, 텔레메트리, 온도 이벤트 |
| [persistent-event-hardware-error.md](persistent-event-hardware-error.md) | 하드웨어 오류 이벤트와 잦은 오류의 생략 |
| [persistent-event-set-feature.md](persistent-event-set-feature.md) | Set Feature 이벤트와 잦은 변경 모으기 |
| [persistent-event-vendor.md](persistent-event-vendor.md) | 공급사 고유 이벤트 0310h~0315h |

## 지원

- `[결정]` 모든 컨트롤러(관리 전용 포함)가 지원한다. LPA 비트 4는 1이다.
- `[결정]` Identify Controller의 PELS(바이트 355:352, 64 KiB 단위)는 100h이다. 최대 16 MiB이다. 스냅샷은 5년에 컨트롤러당 약 1 MB가 쌓인다. 규격은 수명 동안 최대 크기에 이르지 않는 크기를 권장한다. [5.14.1.13]
- 지원하는 이벤트는 아래 Supported Events Bitmap과 같다. PCIe에서는 01h도 필수이고, 06h~0Ah는 그 일을 일으키는 명령을 지원하므로 필수이다. [Figure 217]
- 02h~05h도 필수이며, 03h를 위해 [Timestamp 기능](timestamp.md)을 지원한다.
- `[결정]` TCG Defined 이벤트(DFh)는 지원하지 않는다. 지원하게 되면 Event Type을 DFh로 한다. Event Type Revision과 데이터는 TCG 규격을 따른다. [5.14.1.13.1.15]

## 기록하는 컨트롤러

### 대표 컨트롤러

`[제품]` 여러 컨트롤러에 한꺼번에 걸리는 이벤트는 컨트롤러마다 남기지 않고 **대표 컨트롤러 이름으로 한 번만** 남긴다. 기록하는 쪽이 바뀌면 시각의 기준이 달라져 이벤트끼리 비교할 수 없다. 규격의 권장과 같다. [5.14.1.13]

- `[제품]` 주 전원이 들어온 뒤 **가장 먼저 준비된**(CSTS.RDY가 1이 되는) 컨트롤러가 대표이다. `[결정]` 동시이면 CNTLID가 작은 쪽이다. 관리 전용 컨트롤러도 대표가 될 수 있다.
- `[제품]` 전원이 꺼질 때까지 바꾸지 않는다. 대표가 리셋되거나, 꺼지거나, 셧다운해도 같다. NVM Subsystem Reset과 펌웨어 활성화에서도 유지한다. `[결정]`
- `[결정]` 대표가 꺼져 있어도 펌웨어는 대표의 Controller Identifier와 [Timestamp](timestamp.md)로 이벤트를 기록한다. 대표가 다시 켜지기를 기다리지 않는다.
- `[결정]` 전원이 들어온 뒤 대표가 정해지기 전에 생긴 이벤트는 순서대로 모아 두었다가, 대표의 RDY를 1로 올리기 직전에 기록한다. 대표가 정해지기 전에 전원이 다시 꺼지면 모아 둔 것을 비휘발성으로 저장하고, 다음에 대표가 정해질 때 먼저 기록한다. 끝나지 않은 그 전원 인가의 Power-on or Reset 이벤트는 만들지 않는다.

### 이벤트마다의 기록 주체

`[결정]`

| 이벤트 | Controller Identifier |
|---|---|
| SMART / Health Log Snapshot(정기) | 스냅샷의 대상 컨트롤러. 규격이 [컨트롤러마다](persistent-event-types.md#smart--health-log-snapshot-01h) 요구하므로 대표 규칙의 예외이다 |
| Firmware Commit, Timestamp Change, Change Namespace, Format NVM Start와 Completion, Set Feature | 명령을 받은 컨트롤러 |
| Power-on or Reset | 전원 인가, NVM Subsystem Reset, 여러 컨트롤러가 함께 리셋된 Conventional Reset이면 대표. 하나만 리셋되었으면 그 컨트롤러 |
| Sanitize Start와 Completion, Thermal Excursion, 0310h, 0311h | 대표 |
| NVM Subsystem Hardware Error | 여러 컨트롤러에 함께 걸리면 대표, 하나에만 걸리면 그 컨트롤러 |
| Telemetry Log Create | 캡처한 컨트롤러. 원인 하나로 여러 컨트롤러가 함께 캡처했으면 대표 하나만 |
| 0312h | 알림을 놓친 컨트롤러 |
| 0313h, 0314h, 0315h | 이벤트를 일으킨 명령을 받은 컨트롤러 |

포맷이나 sanitize 시작 직전의 스냅샷은 뒤따르는 시작 이벤트와 같은 컨트롤러의 것이다.

## 로그의 형식

[Figure 215] 크기는 512 + 모든 이벤트의 길이이다. 여러 바이트로 된 값은 little endian이고, 예약된 바이트는 0h이다.

| 바이트 | 필드 | 값 |
|---|---|---|
| 00 | Log Identifier | 0Dh |
| 07:04 | Total Number of Events (TNEV) | 담긴 이벤트 수 |
| 15:08 | Total Log Length (TLL) | header를 포함한 전체 바이트 수 |
| 16 | Log Revision | 01h |
| 19:18 | Log Header Length | 01ECh (492 = 512 − 20) |
| 27:20 | Timestamp | reporting context를 만든 때의 [Timestamp](timestamp.md#형식). `[결정]` 명령을 처리하는 컨트롤러의 값 |
| 43:28 | Power on Hours | `[결정]` context를 만든 때의 [Power On Hours](smart-log.md) |
| 51:44 | Power Cycle Count | `[결정]` SMART 로그의 Power Cycles |
| 53:52, 55:54, 75:56, 115:76 | VID, SSVID, SN, MN | Identify Controller의 같은 필드와 같은 값 |
| 371:116 | SUBNQN | Identify Controller의 [SUBNQN](identifiers.md)과 같은 값. 그 필드를 지원하지 않으면 모두 0h로 하지만, 우리 제품은 지원한다 |
| 511:480 | Supported Events Bitmap | 아래 |
| 512부터 | Persistent Event 0, 1, … | [순서](persistent-event-retention.md#순서)대로 |

Supported Events Bitmap `[결정]`: 비트 13:1과 비트 222(Vendor Specific Event)가 1이고 나머지는 0이다. 바이트 480은 FEh, 481은 3Fh, 507은 40h, 나머지는 00h이다.

### 이벤트 header

[Figure 216] 이벤트마다 앞에 붙는다.

| 바이트 | 필드 | 값 |
|---|---|---|
| 00 | Event Type | [종류마다의 값](persistent-event-types.md) |
| 01 | Event Type Revision | 01h. 모든 지원 이벤트가 같다 |
| 02 | Event Header Length (EHL) | 15h (21 = 24 − 3) |
| 05:04 | Controller Identifier | [기록 주체](#기록하는-컨트롤러)의 CNTLID |
| 13:06 | Event Timestamp | 이벤트가 일어난 때의, Controller Identifier에 적은 컨트롤러의 [Timestamp](timestamp.md#형식) |
| 21:20 | Vendor Specific Information Length (VSIL) | 공급사 고유 정보의 바이트 수. **없으면 0h** |
| 23:22 | Event Length (EL) | VSIL + 이벤트 데이터의 바이트 수 |

- 공급사 고유 정보는 바이트 24부터 VSIL바이트이고, 이벤트 데이터가 그 뒤에 이어진다. VSIL이 0h이면 데이터가 바로 바이트 24에서 시작한다.
- 이벤트의 전체 길이는 EL + EHL + 3바이트이다. 다음 이벤트는 바로 뒤에 온다.
- 호스트는 EHL로 공급사 고유 정보의 위치를 계산한다. (권장) [Figure 216]
- 공급사 고유 정보를 넣는 이벤트는 [Power-on or Reset](persistent-event-types.md#보조-전원-값)과 [네임스페이스마다 있는 Feature의 Set Feature](persistent-event-set-feature.md#형식)뿐이다. `[결정]`

## 읽기

Get Log Page의 [공통 규칙](get-log-page.md)을 따른다. RAE는 무시한다. LSP의 비트 09:08이 Action이고, 비트 11:10은 예약이며 [무시한다](reserved-fields.md#검사하지-않는-것). [Figure 214]

| Action (CDW10 비트 09:08) | context가 없을 때 | context가 있을 때 |
|---|---|---|
| 00b Read Log Data | **Command Sequence Error로 중단** | LPO부터 로그 데이터를 반환한다 |
| 01b Establish Context and Read Log Data | context를 만들고 LPO부터 반환한다 | **Command Sequence Error로 중단.** 있던 context는 그대로 둔다 |
| 10b Release Context | 성공으로 완료한다. 오류가 아니다 | context를 없애고 성공으로 완료한다 |
| 11b 예약 | Invalid Field in Command | Invalid Field in Command |

`[결정]` [공통 검사 순서](get-log-page.md#검사-순서)의 6 다음에 Action과 context를 검사하고, 그다음 LPO, 요청 길이, 데이터 포인터를 검사한다.

- 01b에서 LPO는 새로 정한 로그의 크기로 검사한다. 검사에 걸리거나 전송에 실패해 명령이 성공으로 끝나지 않으면 만든 context를 없앤다.
- 10b는 LPO, 요청 길이, 데이터 포인터를 검사하지 않고 데이터도 전송하지 않는다.
- 로그 끝을 넘는 부분의 호스트 버퍼는 [건드리지 않는다](get-log-page.md#로그-끝을-넘는-요청).
- 20 ms [조회 한도](admin-commands.md#조회-명령을-바로-처리하기)를 01b에도 적용한다. 이벤트 수와 전체 길이는 기록할 때마다 갱신해 둔다.

### Reporting context

context는 어떤 이벤트를 보고할지 정해 둔 것이다. 만들 때 로그의 길이와 보고할 이벤트를 정한다. [5.14.1.13]

- `[결정]` 컨트롤러마다 하나씩 따로 둔다. 다른 컨트롤러의 context는 "있음"으로 보지 않는다.
- **context가 있는 동안 생긴 이벤트는 그 context에 나타나지 않지만, 로그에는 기록한다.** [5.14.1.13] header를 포함해 context의 내용은 없앨 때까지 바뀌지 않는다. 여러 번 나누어 읽어도 어긋나지 않는다.
- 다음 때까지 유지한다. [5.14.1.13]
  1. Action=10b인 명령을 처리함
  2. NVM Subsystem Reset
  3. 그 컨트롤러의 Controller Level Reset
  4. `[결정]` 이 로그를 마지막으로 읽은 때부터 **10분**이 지남
  5. `[결정]` sanitize 시작. 모든 컨트롤러의 context를 없앤다
- `[결정]` 공간을 비우느라 지울 이벤트가 어떤 context에 들어 있으면, 로그에서는 지운 것으로 하되 내용은 context가 없어질 때까지 남긴다. 이를 위해 16 MiB와 별도로 1 MiB의 여유를 둔다. 여유까지 다 쓰면 기록이 우선이다. 그 이벤트가 든 context를 가장 오래된 것부터 없앤다.
- 호스트는 다 읽은 뒤 Action=10b로 context를 없앨 것으로 기대된다. [5.14.1.13]

| 상황 | 결과 |
|---|---|
| context 없이 Action=00b | Command Sequence Error |
| 01b로 만든 뒤 다시 01b | Command Sequence Error. 00b로 이어 읽을 수 있다 |
| context가 있는 동안 포맷을 시작 | 이벤트를 기록한다. 지금 context에는 보이지 않고 없앤 뒤 새로 만들면 보인다 |
| context가 있는 컨트롤러가 리셋됨 | context가 없어진다. 다른 컨트롤러의 context는 남는다 |
| 컨트롤러 A에 context가 있을 때 B에서 01b | 성공 |

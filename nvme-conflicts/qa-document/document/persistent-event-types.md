# Persistent Event Log: 이벤트의 종류

[Persistent Event Log](persistent-event-log.md)에 남기는 이벤트의 기록 조건과 데이터를 다룬다. 공통 header는 [여기](persistent-event-log.md#이벤트-header)에 있다. 아래 "바이트"는 이벤트 데이터 안의 위치이다. **Event Type Revision은 모두 01h이다.**

| Event Type | 이벤트 | 기록하는 때 | 데이터 크기 |
|---|---|---|---|
| 01h | SMART / Health Log Snapshot | [24시간마다, 포맷과 sanitize 직전](#smart--health-log-snapshot-01h) | 512 |
| 02h | Firmware Commit | Firmware Commit 명령을 완료할 때 | 22 |
| 03h | Timestamp Change | 호스트가 Timestamp를 바꿀 때 | 16 |
| 04h | Power-on or Reset | 전원 인가나 리셋이 끝날 때 | 8 + 36 × 컨트롤러 수 |
| 05h | NVM Subsystem Hardware Error | [persistent-event-hardware-error.md](persistent-event-hardware-error.md) | 바뀜 |
| 06h | Change Namespace | 네임스페이스 생성이나 삭제가 성공할 때 | 48 |
| 07h | Format NVM Start | 포맷이 매체를 바꾸기 전 | 12 |
| 08h | Format NVM Completion | 포맷이 끝날 때 | 12 |
| 09h | Sanitize Start | sanitize를 시작할 때 | 12 |
| 0Ah | Sanitize Completion | sanitize가 끝날 때 | 8 |
| 0Bh | Set Feature | [persistent-event-set-feature.md](persistent-event-set-feature.md) | 바뀜 |
| 0Ch | Telemetry Log Create | 컨트롤러가 스스로 캡처했을 때 | 512 |
| 0Dh | Thermal Excursion | 종합 온도가 WCTEMP나 CCTEMP에 이를 때 | 2 |
| DEh | Vendor Specific Event | [persistent-event-vendor.md](persistent-event-vendor.md) | 바뀜 |

- `[결정]` 명령을 완료할 때 남기는 이벤트는 CQE를 올리기 전에 기록한다. CQE를 본 호스트가 로그를 읽으면 보여야 한다.

## SMART / Health Log Snapshot (01h)

[5.14.1.13.1.1] 데이터는 그 컨트롤러의 [SMART / Health Information 로그](smart-log.md) 512바이트를 그대로 담은 것이다.

- **모든 주 컨트롤러마다**, 전원 인가 시간 **24시간에 적어도 한 번** 만든다. [Virtualization Management를 지원하므로](virtualization.md) 부 컨트롤러는 찍지 않는다. [5.14.1.13.1.1] 관리 전용 컨트롤러도 찍는다. `[결정]`
- `[결정]` Power On Hours가 24의 배수가 될 때 찍는다. 꺼져 있는 컨트롤러와 관리 전용 컨트롤러도 찍는다.
- `[제품]` **Format NVM Start와 Sanitize Start의 바로 앞에도 하나 찍는다.** 지우고 나면 매체 상태가 달라지므로 지우기 전 건강 상태를 남긴다.
  - `[결정]` 시작 이벤트를 기록하는 컨트롤러의 것 하나만 찍는다. 둘 사이에 다른 이벤트가 끼지 않게 한다.
  - `[결정]` 정기 스냅샷의 때는 이 때문에 바뀌지 않는다.
- 공간이 모자랄 때는 [가장 먼저 지운다](persistent-event-retention.md#공간이-모자랄-때). `[제품]`

## Firmware Commit (02h)

[Figure 219] 성공과 실패 모두 기록한다. `[결정]` 셧다운이나 리셋으로 CQE 없이 버린 명령은 기록하지 않는다.

| 바이트 | 필드 | 값 |
|---|---|---|
| 07:00 | Old Firmware Revision | 명령 전에 실행 중이던 이미지의 버전(ASCII) |
| 15:08 | New Firmware Revision | 활성화를 요청한 이미지의 버전. `[결정]` 활성화를 요청하지 않았거나(CA=000b, 110b, 111b) 버전을 알 수 없으면 0h |
| 16 | Firmware Commit Action | 명령의 Commit Action |
| 17 | Firmware Slot | 명령의 Firmware Slot |
| 18 | Status Code Type | CQE의 SCT |
| 19 | Status Returned | CQE의 SC |
| 21:20 | Vendor Assigned Firmware Commit Result Code | 0h `[결정]` |

`[결정]` 리셋으로 활성화한 결과는 이 이벤트가 아니라 Power-on or Reset의 Firmware Activation에 남는다.

## Timestamp Change (03h)

[Figure 220] [Timestamp 기능](timestamp.md)의 Set Features가 성공할 때마다 기록한다. `[결정]` 같은 값을 설정해도 기록한다. Event Timestamp는 바뀐 뒤의 값이다. [5.14.1.13.1.3]

| 바이트 | 필드 | 값 |
|---|---|---|
| 07:00 | Previous Timestamp | 바꾸기 직전의 값. [Get Features 형식](timestamp.md#형식) |
| 15:08 | Milliseconds Since Reset | 그 컨트롤러의 마지막 Controller Level Reset 뒤로 지난 시간(ms) |

## Power-on or Reset (04h)

[5.14.1.13.1.4] NVM Subsystem Reset(전원 인가 포함)이나 Controller Level Reset이 끝날 때 기록한다.

- `[결정]` 한 원인으로 여러 컨트롤러가 함께 리셋되면 [대표](persistent-event-log.md#대표-컨트롤러)가 하나만 남긴다. `[제품]`
- `[결정]` 리셋과 그 리셋으로 하는 펌웨어 활성화가 모두 끝난 때, 리셋된 컨트롤러의 RDY를 1로 올리기 전에 기록한다. 전원 인가이면 가장 먼저 준비된 컨트롤러의 RDY를 올리기 직전이다.
- `[결정]` 호스트가 CC.EN을 처음 1로 쓴 것은 리셋이 아니므로 따로 남기지 않는다.

| 바이트 | 필드 | 값 |
|---|---|---|
| 07:00 | Firmware Revision | CC.EN이 0에서 1로 바뀔 때 쓰이게 되는 펌웨어의 버전 |
| 08부터 | Reset Information List | 컨트롤러마다 아래 36바이트. **모든 주 컨트롤러**와 관리 전용 컨트롤러를 CNTLID 순으로 `[결정]` 넣는다. [Virtualization Management를 지원하므로](virtualization.md) 부 컨트롤러는 넣지 않는다. [Figure 221] |

Controller Reset Information descriptor [Figure 222]. 리셋되지 않은 컨트롤러의 것도 넣는다.

| 바이트 | 필드 | 값 |
|---|---|---|
| 01:00 | Controller ID | CNTLID |
| 02 | Firmware Activation | 00h 활성화하지 않음, 01h 이 리셋으로 새 펌웨어를 활성화함, 02h 활성화하려다 실패함 |
| 03 | Operation in Progress | 비트 0은 이 일이 일어났을 때 그 컨트롤러에 연결된 네임스페이스에 Format NVM이 진행 중이었으면 1. 비트 7:1은 0 |
| 15:04 | 예약 | 0h |
| 19:16 | Controller Power Cycle | SMART 로그의 Power Cycles `[결정]` |
| 27:20 | Power on milliseconds | 제조된 뒤로 전원이 들어와 있던 시간(ms). `[결정]` non-operational power state도 넣고 1 ms 단위로 센다 |
| 35:28 | Controller Timestamp | 이 일이 일어난 때의 그 컨트롤러의 Timestamp |

- `[결정]` 전원이 유지된 리셋이면 Event Timestamp와 Controller Timestamp에 **리셋이 일어난 순간, 초기화하기 전의 값**을 넣는다. 전원 인가이면 기록할 때의 값이다. 여러 컨트롤러의 시각을 맞춰 볼 때 이 값과 Power on milliseconds를 쓴다.

### 보조 전원 값

`[제품]` **전원 인가**로 남기는 Power-on or Reset 이벤트의 공급사 고유 정보에 직전 전원 차단 때 보조 전원([전원 차단 보호 회로](power-loss-protection.md#보조-전원-사용량-재기))으로 한 일의 양을 넣는다. 값이 변하는 것을 보고 현장에서 보조 전원의 노화를 알 수 있다. VSIL은 8h이다.

| 공급사 고유 정보의 바이트 | 값 `[제품]` |
|---|---|
| 03:00 | 보조 전원으로 쓴 양. 4 KiB 단위의 개수 |
| 07:04 | 걸린 시간. 마이크로초 |

| 경우 | 두 값 |
|---|---|
| 셧다운 알림 없이 전원이 끊김 | 측정한 값 |
| 직전이 정상 셧다운 | **8바이트 모두 FFh** `[제품]` |
| 보조 전원이 모자라거나 고장 나 값을 남기지 못함, 직전 전원 차단이 없음(첫 전원 인가) | 각각 FFFFFFFEh `[결정]`. 정상 셧다운과 구별한다 |
| **전원이 유지된 리셋** | 넣지 않는다. VSIL은 0h `[제품]` |

- `[결정]` "정상 셧다운"은 전원이 끊기기 전에 켜져 있던 모든 컨트롤러의 CSTS.SHST가 10b가 된 것이다. 급종료 알림이어도 10b까지 마쳤으면 같다. 하나라도 마치지 못했으면 측정한 값을 넣는다.
- `[결정]` 바이트 순서는 little endian이다. 4 KiB보다 작은 나머지는 올림한다. 측정값의 최댓값은 FFFFFFFDh이다.

## Change Namespace (06h)

[Figure 226] Namespace Management 명령의 생성이나 삭제가 성공할 때 기록한다. 실패한 명령과 연결, 분리는 기록하지 않는다. `[결정]` CQE 없이 끝까지 마친 [확정한 삭제](namespace-management.md#확정과-완료)도 완료할 때 기록한다.

| 바이트 | 필드 | 생성 | NSID 하나의 삭제 | 전체 삭제 (NSID=FFFFFFFFh) |
|---|---|---|---|---|
| 03:00 | Namespace Management CDW10 | 명령의 값 | 명령의 값 | 명령의 값 |
| 07:04 | 예약 | 0h | 0h | 0h |
| 15:08 | NSZE | 명령 데이터의 값 | 지운 네임스페이스의 Identify Namespace 값 | 0h |
| 23:16 | 예약 | 0h | 0h | 0h |
| 31:24 | NCAP | 위와 같음 | 위와 같음 | 0h |
| 32 | FLBAS | 위와 같음 | 위와 같음 | 0h |
| 33 | DPS | 위와 같음 | 위와 같음 | 0h |
| 34 | NMIC | 위와 같음 | 위와 같음 | 0h |
| 35 | 예약 | 0h | 0h | 0h |
| 39:36 | ANAGRPID | 호스트가 지정했으면 그 값, 아니면 만든 뒤의 Identify Namespace 값. 우리 제품은 호스트가 지정할 수 없으므로 언제나 [컨트롤러가 정한 값](ana.md#네임스페이스의-그룹-정하기)(1h~4h) | 지운 네임스페이스의 값 | 0h |
| 41:40 | NVMSETID | 명령 데이터의 값 | 지운 네임스페이스의 값 | 0h |
| 43:42 | 예약 | 0h | 0h | 0h |
| 47:44 | NSID | 만든 NSID | 지운 NSID | FFFFFFFFh |

- ANA Group을 지원하지 않으면 ANAGRPID는 0h로 한다. [5.14.1.13.1.6] 우리 제품은 [지원한다](ana.md).
- `[결정]` 전체 삭제는 지운 수와 관계없이 이벤트 하나이다.

## Format NVM Start (07h)

[Figure 227] Format NVM 명령의 파라미터 검사를 모두 통과한 뒤, **NVM의 내용을 바꾸기 전에** 기록한다. [5.14.1.13.1.7] 거절한 명령과 [남은 I/O를 기다리다가](format-nvm.md#시작-전에-io-기다리기) 시작하지 못한 명령은 기록하지 않는다. 바로 앞에 [스냅샷](#smart--health-log-snapshot-01h)을 찍는다. `[제품]`

| 바이트 | 필드 | 값 |
|---|---|---|
| 03:00 | Namespace Identifier | 명령의 NSID |
| 04 | FNA | Identify Controller의 FNA |
| 07:05 | 예약 | 0h |
| 11:08 | Format NVM CDW10 | 명령의 CDW10 |

`[결정]` 전원이 끊겨도 스냅샷과 시작 이벤트가 남도록, 둘을 안전하게 저장한 뒤 매체를 바꾸기 시작한다.

## Format NVM Completion (08h)

[Figure 228] NVM의 내용을 바꾼 Format NVM이 끝날 때 기록한다. [5.14.1.13.1.8] `[결정]` 시작 이벤트를 남겼으면 내용을 바꾸기 전에 실패했어도 기록해 짝을 맞춘다.

| 바이트 | 필드 | 값 |
|---|---|---|
| 03:00 | Namespace Identifier | 명령의 NSID |
| 04 | Smallest Format Progress Indicator | 네임스페이스 하나의 포맷이면 [FPI](format-progress.md#진행률-fpi-바이트-32)로 보고할 수 있던 가장 작은 값. 실패하거나 끊겼으면 그때의 FPI 비트 6:0(5% 단위), 성공했으면 0h `[결정]`. **모든 네임스페이스의 포맷이면 0h** |
| 05 | Format NVM Status | 비트 0 Format NVM Error: 성공하지 못했으면 1. 비트 1 Incomplete Format: LBA를 하나 이상 바꿨지만 성공하지 못했으면 1. **비트 1이 1이면 비트 0도 1이다.** 비트 7:2는 0 |
| 07:06 | Completion Information | 아래 표 `[결정]` |
| 11:08 | Status Field | CQE의 상태 코드 값. **CQE를 올리지 않았으면 0h** |

| Completion Information | 뜻 `[결정]` |
|---|---|
| 0000h | 성공, 또는 Status Field로 알 수 있는 실패 |
| 0001h | 전원 차단으로 끊김 |
| 0002h | 리셋으로 끊김 |
| 0003h | [sanitize가 시작되어 그만둠](keep-alive.md#상한에-이른-포맷) |
| 0004h | 리셋이나 전원 차단을 넘겨 이어서 마침 |
| 0005h | [Keep Alive 만료의 상한에 이르러](keep-alive.md#상한에-이른-포맷) 진행 중이던 네임스페이스까지만 마치고 나머지는 시작하지 않음. 비트 0은 1, 비트 1은 0. 리셋을 넘겼어도 0004h 대신 쓴다 |

`[결정]` 여러 네임스페이스를 포맷하는 명령도 이벤트는 시작과 완료를 하나씩만 남긴다. 비트 1은 도중에 실패한 네임스페이스의 LBA를 바꿨거나 앞의 네임스페이스를 이미 포맷했으면 1이다. 0005h는 예외이다. 네임스페이스마다의 결과는 [FPI와 포맷된 횟수](format-nvm.md#실패했을-때)로 안다.

### 끊긴 포맷

`[제품]` 전원이 나가거나 리셋이 걸려 포맷이 끝까지 가지 못했으면, 다시 올라올 때 **Format NVM Completion을 먼저, Power-on or Reset을 그다음에** 남긴다. 그 리셋 때문에 포맷이 끊긴 것을 알 수 있게 한다.

- `[결정]` 로그 데이터는 최근 것이 앞이므로 Power-on or Reset이 앞에, 포맷 완료가 바로 뒤에 보인다.
- `[결정]` LBA를 하나도 바꾸기 전에 끊겼어도 남긴다. 비트 0은 1, 비트 1은 0이다. Status Field는 0h이다.
- 다른 컨트롤러가 리셋되어 포맷이 끊기지 않았으면 적용하지 않는다. Operation in Progress 비트만 표시한다.
- `[결정]` 예외: Keep Alive 만료 뒤 [리셋이나 전원 차단을 넘겨 이어서 마치는 포맷](keep-alive.md#상한에-이른-포맷)은 아직 끊긴 것이 아니다. Power-on or Reset을 먼저 남기고(비트 0=1), 포맷이 실제로 끝났을 때 완료 이벤트를 하나만 남긴다. 이런 포맷이 sanitize로 끝나면 완료 이벤트, 스냅샷, Sanitize Start 순으로 남긴다.

| 포맷 중에 생긴 일 | 기록하는 순서 |
|---|---|
| 전원 차단 | 스냅샷, 07h, (전원 차단), 08h(Error=1), 04h |
| 정상 완료 뒤 리셋 | 스냅샷, 07h, 08h(성공), 04h |
| Keep Alive 만료, 포맷 계속, 리셋, 포맷 완료 | 스냅샷, 07h, 04h(포맷 진행 중), 08h(성공) |

## Sanitize Start (09h)

[Figure 229] [거절 검사와 I/O 기다리기](sanitize-command.md#시작-순서)를 마치고 sanitize를 실제로 시작할 때 기록한다. 바로 앞에 [스냅샷](#smart--health-log-snapshot-01h)을 찍는다. `[제품]` 거절했거나 시작하지 않고 없어진 명령은 기록하지 않는다. `[결정]` 전원이 끊긴 뒤 이어서 할 때 다시 기록하지 않는다.

| 바이트 | 필드 | 값 |
|---|---|---|
| 03:00 | SANICAP | Identify Controller의 [SANICAP](sanitize-command.md#지원-기능) |
| 07:04 | Sanitize CDW10 | 명령의 CDW10 |
| 11:08 | Sanitize CDW11 | 명령의 CDW11 |

## Sanitize Completion (0Ah)

[Figure 230] sanitize가 성공이나 실패로 끝날 때 기록한다. `[결정]` Sanitize Status 로그를 갱신한 뒤, 비동기 이벤트보다 먼저 기록한다. 추가 매체 작업이 있으면 그것까지 끝난 때이다. 공간이 모자라도 [지우지 않는다](persistent-event-retention.md#공간이-모자랄-때). `[제품]`

| 바이트 | 필드 | 값 |
|---|---|---|
| 01:00 | Sanitize Progress | 기록할 때의 [SPROG](sanitize-operation.md#진행-상황과-sanitize-status-로그) |
| 03:02 | Sanitize Status | 기록할 때의 SSTAT |
| 05:04 | Completion Information | `[결정]` 성공이면 이번에 지워지지 않아 [센 블록의 수](sanitize-bad-blocks.md#64개를-세는-범위)(0~64, Overwrite이면 0h). 실패이면 비트 15를 1로 한 원인 코드. 8001h는 지워지지 않는 블록이 64개를 넘음, 나머지는 펌웨어가 정한다 |
| 07:06 | 예약 | 0h |

## Telemetry Log Create (0Ch)

[Figure 232] 선택(may)이다. `[결정]` [컨트롤러가 스스로 캡처](telemetry.md#컨트롤러가-스스로-하는-캡처)해 저장했을 때만 기록한다. 호스트가 요청한 캡처는 자주 되풀이될 수 있어 기록하지 않는다. 데이터는 자체 로그의 첫 512바이트이다. 데이터 블록이 덮여도 원인과 횟수는 남는다.

## Thermal Excursion (0Dh)

[Figure 233] 종합 온도가 WCTEMP보다 낮다가 **WCTEMP 이상**이 되거나, CCTEMP보다 낮다가 **CCTEMP 이상**이 될 때 기록한다. [5.14.1.13.1.13] `[결정]` 한 번에 둘 다 넘으면 둘 다 기록한다.

| 바이트 | 필드 | 값 |
|---|---|---|
| 00 | Over Temperature | 잰 온도 − 문턱값(K). `[결정]` 255를 넘으면 255 |
| 01 | Threshold | 1h WCTEMP, 2h CCTEMP. `[결정]` 선택인 나머지 변화는 기록하지 않는다 |

- 온도는 [종합 온도](temperature-reporting.md)이다. `[결정]` 전원이 들어온 뒤 처음 잰 값이 이미 문턱값 이상이면 넘은 것으로 본다. 아직 한 번도 재지 못한 동안의 값으로는 판단하지 않는다.
- `[결정]` 규격이 허용하는 잦은 기록의 한도로, 같은 문턱값의 이벤트가 첫 기록부터 전원 인가 시간 1시간 안에 16번 기록되면 그 1시간이 끝날 때까지 더 기록하지 않는다. WCTEMP를 넘은 횟수는 [0311h](persistent-event-vendor.md#온도-초과-정리-0311h)에 모두 남는다.

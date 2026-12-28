# Persistent Event Log: 공급사 고유 이벤트 (DEh)

[5.14.1.13.1.14] 로그 전체의 규칙은 [persistent-event-log.md](persistent-event-log.md)에 있다. header의 Event Type은 DEh, Event Type Revision은 01h이다. 비동기 이벤트의 [공급사 고유 이벤트](async-event-request.md#공급사-고유-이벤트)와는 다른 것이다.

| Vendor Specific Event Code `[제품]` | 이벤트 | Event Name `[결정]` |
|---|---|---|
| 0310h | 생략한 하드웨어 오류 | `HW_ERROR_SUPPRESSED` |
| 0311h | 온도 초과 정리 | `THERMAL_EXCURSION_SUMMARY` |
| 0312h | 놓친 예약 알림 | `RESERVATION_NOTIFICATION_LOST` |
| 0313h `[결정]` | 스스로 닫은 스트림 | `STREAM_FORCED_CLOSE` |
| 0314h `[결정]` | RPMB 쓰기 카운터 만료 임박 | `RPMB_COUNTER_NEAR_EXPIRY` |
| 0315h `[결정]` | 장치 구성 변경 | `DEVICE_CONFIG_CHANGED` |

## 형식

`[결정]` 이벤트마다 Vendor Specific Event Descriptor를 두 개 넣는다. 첫째는 이름, 둘째는 값이다. [Figure 234, 235, 236]

| 바이트 | 필드 | 첫째 descriptor | 둘째 descriptor |
|---|---|---|---|
| 01:00 | Vendor Specific Event Code | 위 표의 코드 | 같은 코드 |
| 02 | Vendor Specific Event Data Type | 01h (Event Name) | 03h (Binary) |
| 03 | [UUID Index](#uuid-index) | 1h | 1h |
| 05:04 | VSEDL | 00h를 포함한 이름의 길이 | 값의 길이 |
| 06부터 | Vendor Specific Event Data | 이름. 끝에 00h를 둔다 | 아래 값. little endian |

- 같은 종류의 이벤트에는 같은 코드를 쓴다. 규격의 권장이다. [Figure 235]
- **같은 코드의 Event Name은 언제나 같은 문자열이어야 한다.** 펌웨어 버전이 바뀌어도 바꾸지 않는다. [Figure 236]
- **Event Name descriptor를 넣을 때는 그 이벤트의 첫째 descriptor여야 한다.** [Figure 236]
- 코드의 뜻은 바꾸거나 다시 쓰지 않는다. `[결정]`

### UUID Index

descriptor의 UUID Index에는 이벤트를 남길 때 그 이벤트를 정의한 공급사의 [UUID List 번호](uuid-selection.md#우리-제품의-목록)를 넣는다. [Figure 235] 위의 이벤트는 모두 NVM subsystem 제조사인 우리 회사가 정의했으므로 1h이다. `[결정]` UUID List를 지원하기 전에 남긴 이벤트의 0h는 고치지 않는다.

Get Log Page의 UUID Index에 따라 다음 이벤트를 반환한다.

| Get Log Page의 UUID Index | 반환할 공급사 고유 이벤트 |
|---|---|
| 유효한 UUID | 그 UUID의 공급사가 정의한 이벤트와, NVM subsystem 제조사가 정의한 이벤트를 **모두** 반환한다 [5.14.1.13.1.14] |
| 0h | 모든 공급사 고유 이벤트 `[결정]`. 이벤트마다 정의한 곳이 하나뿐이라 [정의를 고를](uuid-selection.md#uuid를-지정하지-않은-명령) 것이 없다 |

`[결정]` 반환할 이벤트는 [reporting context](persistent-event-log.md#reporting-context)를 만드는 명령의 UUID Index로 정한다. 같은 context를 읽는 동안 바꾸지 않는다. 지금은 모든 이벤트가 우리 회사의 것이라 어느 경우든 결과가 같다.

## 생략한 하드웨어 오류 (0310h)

`[제품]` [잦은 오류를 생략한](persistent-event-hardware-error.md#잦은-오류-생략) 1시간이 끝날 때 코드마다 하나 남긴다.

| 값의 바이트 | 내용 |
|---|---|
| 01:00 | NVM Subsystem Hardware Error Event Code |
| 03:02 | 예약. 0h |
| 07:04 | 건너뛴 횟수. 기록한 16번은 넣지 않는다. `[결정]` FFFFFFFFh에 이르면 더 늘리지 않는다 |

## 온도 초과 정리 (0311h)

`[제품]` 넘은 순간만으로는 냉각 문제가 얼마나 심했고 오래갔는지 알 수 없다. 종합 온도가 WCTEMP 이상이 되었다가 충분히 내려오면 한 번의 초과를 하나로 정리해 남긴다.

| 값의 바이트 | 내용 |
|---|---|
| 03:00 | **WCTEMP 이상이던 시간(초)의 합** `[제품]` |
| 05:04 | 그동안의 최고 종합 온도(K) `[제품]` |
| 07:06 | WCTEMP보다 낮다가 WCTEMP 이상이 된 횟수 `[결정]`. FFFFh이면 더 늘리지 않는다 |
| 08 | 끝난 이유 `[결정]`. 0h 온도가 내려옴, 1h 내려오기 전에 전원이 꺼짐 |
| 11:09 | 예약. 0h |

- 시작: 종합 온도가 WCTEMP 이상이 됨. `[결정]` 전원이 들어온 뒤 처음 잰 값이 이미 그렇더라도 시작한다.
- 끝: 종합 온도가 **WCTEMP − 5 K 이하**가 됨. `[제품]` 이때 이벤트를 남긴다.
- `[제품]` 시간에는 **WCTEMP 이상이던 초만** 더한다. 아래로 내려와 끝나기를 기다리는 시간은 넣지 않는다. 5 K보다 덜 내려왔다가 다시 넘으면 같은 초과로 보고 이어서 더한다.
- `[결정]` 1초마다 정하는 [종합 온도](temperature-reporting.md)를 쓴다. 센서 실패로 여유를 더한 값이면 그 값이다. 아직 한 번도 재지 못한 동안의 값은 쓰지 않는다.
- `[결정]` 내려오기 전에 전원이 꺼지면 그때까지의 값을 다음에 켤 때 [남긴다](persistent-event-retention.md#전원-차단과-리셋을-넘긴-이벤트). 켠 뒤에도 뜨거우면 새 초과로 시작한다. 전원이 유지된 리셋으로는 끝내지 않는다.
- 넘은 순간의 [Thermal Excursion](persistent-event-types.md#thermal-excursion-0dh)은 이와 별도로 남긴다.

예: WCTEMP=343 K

| 종합 온도 | 결과 |
|---|---|
| 342 → 343 K, 200초 동안 343~350 K | 초과 시작 |
| 340 K로 60초 | 끝나지 않는다. 338 K보다 높다. 시간에 넣지 않는다 |
| 345 K로 100초 | 이어서 더한다 |
| 338 K | 끝. 300초, 350 K, 넘은 횟수 2를 남긴다 |

## 놓친 예약 알림 (0312h)

`[제품]` [Reservation Notification 로그](reservation-notification.md)가 꽉 차서 알림을 버린 경우이다. 리셋하면 Log Page Count가 처음부터 다시 시작하므로, 로그 페이지 번호만으로는 리셋 뒤에 잃어버린 알림이 있었는지 알 수 없다.

| 값의 바이트 | 내용 |
|---|---|
| 07:00 | 놓친 알림의 수 `[제품]` |
| 15:08 | 마지막으로 놓친 알림의 Log Page Count `[결정]` |

- `[제품]` 처음 놓친 때부터 다음 중 하나가 될 때까지 놓친 것을 묶어서 **하나** 남긴다.
  1. 호스트가 로그를 읽어 자리가 남
  2. 리셋, 전원 차단, [Host Identifier 변경](reservation-notification.md#host-identifier가-바뀔-때)으로 로그가 비워짐
- `[결정]` 컨트롤러마다 따로 세고, 자리가 난 뒤 다시 차서 놓치면 새로 센다. 2이면 [Power-on or Reset보다 먼저](persistent-event-retention.md#전원-차단과-리셋을-넘긴-이벤트) 남긴다.
- 마스크로 막은 알림은 놓친 것이 아니다. `[결정]`

예: 로그가 꽉 찬 뒤 알림 5개가 더 생기고 호스트가 하나를 읽음 → 0312h 하나(5). 그 뒤 1개가 들어와 다시 차고, 2개를 놓친 뒤 전원 차단 → 다시 켤 때 0312h 하나(2).

## 스스로 닫은 스트림 (0313h)

`[제품]` 할당받은 것보다 많은 stream identifier를 돌려 쓰는 호스트 설정 오류를 이력으로 찾기 위한 것이다. 자원이 모자라 컨트롤러가 스스로 닫은 스트림이 (닫힌 스트림의) 네임스페이스마다 **100개 쌓일 때마다 하나** 남긴다. 세는 방법은 [stream-lifecycle.md](stream-lifecycle.md#스스로-닫은-횟수)에 있다.

| 값의 바이트 | 내용 |
|---|---|
| 03:00 | 닫힌 스트림이 있던 네임스페이스의 NSID `[제품]` |
| 07:04 | 예약. 0h |
| 15:08 | 누적 수 `[제품]`. 이 네임스페이스에서 지금까지 닫은 전체 수이며 100의 배수이다 `[결정]` |

- `[결정]` 이벤트를 남겨도 누적 수를 0으로 되돌리지 않는다.
- `[결정]` header의 Controller Identifier에는 100번째 닫기를 일으킨 Write를 받은 컨트롤러를 넣는다.

예: 네임스페이스 3에서 250개를 닫음 → 0313h 두 개(NSID 3, 누적 100과 200). 전원을 껐다 켠 뒤 50개를 더 닫음 → 하나 더(누적 300).

## RPMB 쓰기 카운터 만료 임박 (0314h)

`[제품]` [RPMB](rpmb.md)의 Write Counter가 만료되면(FFFFFFFFh) 그 target에는 다시는 쓸 수 없다. 장치를 바꿀 시간을 주기 위해 **만료에 가까워졌을 때 하나**, 그 뒤로 **일정하게 늘 때마다 하나씩** 남긴다.

| 값의 바이트 | 내용 |
|---|---|
| 00 | RPMB target 번호 `[제품]` |
| 01 | 카운터의 종류 `[결정]`. 0h 데이터 쓰기의 Write Counter, 1h DCB용 Write Counter(target 0만) |
| 03:02 | 예약. 0h |
| 07:04 | 늘어난 뒤의 Write Counter 값 `[제품]` |

- `[제품]` 카운터가 **FFF00000h**에 이르렀을 때 처음 남기고, 그 뒤로 **65,536번**(00010000h) 늘 때마다 하나씩 남긴다. 값은 FFF00000h, FFF10000h, …, FFFF0000h이고 카운터마다 모두 16개이다. 처음 남길 때 남은 쓰기는 1,048,575번이다.
- `[결정]` 카운터마다 따로 판단한다. DCB용 Write Counter도 만료되면 Boot Partition의 잠금을 영영 바꿀 수 없으므로 대상에 넣는다.
- `[결정]` 카운터 값은 쓰기가 성공할 때만 바뀌므로 같은 값의 이벤트는 한 번만 생긴다. header의 Controller Identifier에는 그 쓰기를 받은 컨트롤러를 넣는다.
- 저장하는 때는 [rpmb.md](rpmb.md#이력-남기기)를 따른다.

## 장치 구성 변경 (0315h)

`[제품]` Boot Partition의 잠금이 언제 풀렸는지 기록이 없으면 나중에 부트 코드가 왜 바뀌었는지 조사할 수 없다. [DCB](rpmb.md#비휘발성으로-저장하는-내용) 쓰기가 성공해서 **설정 바이트(02:00)가 바뀌면** 그 쓰기마다 하나 남긴다.

| 값의 바이트 | 내용 |
|---|---|
| 02:00 | 바뀌기 전의 DCB 바이트 02:00 `[제품]` |
| 03 | 예약. 0h |
| 06:04 | 바뀐 뒤의 DCB 바이트 02:00 `[제품]` |
| 07 | 예약. 0h |
| 11:08 | 이 쓰기로 늘어난 DCB용 Write Counter `[결정]` |

- `[결정]` 바뀐 뒤 값은 요청에 담긴 값이 아니라 실제로 저장한 값이다. 예: 보호를 켜는 요청은 바이트 01을 [03h로 저장한다](rpmb.md#boot-partition-관련-바이트).
- `[결정]` 세 바이트가 모두 그대로이면 남기지 않는다. 실패한 쓰기도 남기지 않는다.
- `[결정]` 리셋으로 바이트 02의 비트 1:0이 [지워지는 것](rpmb.md#namespace-write-protection-authentication-control-바이트-02)은 DCB 쓰기가 아니므로 남기지 않는다. 그래서 다음 이벤트의 바뀌기 전 값이 앞 이벤트의 바뀐 뒤 값과 다를 수 있다. 리셋은 Power-on or Reset 이벤트로 알 수 있다.
- `[결정]` header의 Controller Identifier에는 DCB 쓰기를 받은 컨트롤러를 넣는다.

| DCB 쓰기 | 바뀌기 전 → 바뀐 뒤 (바이트 00, 01, 02) |
|---|---|
| 보호를 켬 | 00h, 00h, 00h → 01h, 03h, 00h |
| Boot Partition 0의 잠금을 풂 | 01h, 03h, 00h → 01h, 02h, 00h |
| 같은 내용을 다시 씀 | 남기지 않는다 |

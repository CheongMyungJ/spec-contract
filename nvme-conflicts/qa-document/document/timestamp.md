# Timestamp 기능 (FID 0Eh)

호스트가 컨트롤러에 시각을 알려 주는 기능이다. [5.21.1.14] [Persistent Event Log](persistent-event-log.md)의 시각에 쓴다.

- `[결정]` 모든 컨트롤러(관리 전용 포함)가 지원한다. Identify Controller의 ONCS 비트 6은 1이다.
- 컨트롤러마다 따로 있다. 호스트가 설정하면 그 컨트롤러의 값만 바뀐다. `[결정]`
- `[결정]` 저장할 수 없다. SV=1이면 Feature Identifier Not Saveable로 [중단한다](set-features.md#검사-순서). 저장된 값이 되살아나면 시각이 거꾸로 간다. [5.21.1.14]

## 형식

Set Features는 8바이트를 받는다. 바이트 05:00이 1970-01-01 00:00 UTC부터 지난 시간(ms)이고 07:06은 예약이다. [Figure 304] 예약된 바이트는 [무시한다](set-features.md#예약된-비트).

Get Features와 Persistent Event Log의 모든 시각은 다음 8바이트이다. [Figure 305]

| 바이트 | 내용 |
|---|---|
| 05:00 | Timestamp(ms). 2^48을 넘으면 2^48로 나눈 나머지 |
| 06 | 비트 0 Synch: 0. 비트 3:1 Timestamp Origin: 아래 표. 비트 7:4: 0 |
| 07 | 0h |

| Origin | Timestamp의 뜻 |
|---|---|
| 000b | 마지막 Controller Level Reset 뒤로 지난 시간 |
| 001b | 호스트가 설정한 값 + 설정한 뒤로 지난 시간 |

- `[결정]` 절전 상태나 펌웨어 활성화로 멈춘 동안에도 계속 센다. 그래서 Synch는 늘 0이다. 세지 못한 구간이 생기는 구현이면 Synch를 1로 해야 한다. [5.21.1.14]
- 기본값(Select=001b)은 0h이다. `[결정]`
- 규격 5.14.1.13절은 이 형식을 Figure 304라고 적은 곳이 있으나 "Data Structure for Get Features"는 Figure 305이다. 위 형식을 쓴다. `[결정]`

## 리셋과 전원

`[제품]` 짧은 리셋에서는 로그의 시각이 끊기지 않게 하고, 오래 멈췄으면 그 뒤에 뜬 호스트 소프트웨어가 시각을 새로 넣게 한다.

| 일 | Origin=001b(호스트가 설정함) | Origin=000b |
|---|---|---|
| 전원이 유지된 Controller Level Reset, **30초 이하** | 값과 Origin을 **유지**하고 계속 센다 `[제품]` | 0부터 다시 센다 |
| 전원이 유지된 Controller Level Reset, 30초 넘게 걸림 | **유지하지 못한 것으로 처리한다** `[제품]`. 0h와 000b로 하고, 리셋부터 지난 시간을 센다 | 같음 |
| 전원 차단 | 0h, Origin=000b에서 다시 시작한다 | 같음 |
| 부 컨트롤러를 [ACT=7h로 Offline으로 내림](secondary-offline.md#저장된-feature-값-지우기) | 위와 같음 `[결정]` | 같음 |

- `[제품]` 시간은 리셋이 시작된 때부터 그 컨트롤러의 RDY가 1이 될 때까지이다. 호스트가 CC.EN을 늦게 켠 시간도 넣는다. `[결정]` 정확히 30초이면 유지한다.
- `[결정]` RDY를 1로 올리기 직전에 한 번 판단한다. 컨트롤러마다 자기 리셋으로 판단하고, 리셋되지 않은 컨트롤러의 시각은 바꾸지 않는다. 유지할 때는 리셋하는 동안 지난 시간도 더한다.
- `[결정]` 대표 컨트롤러의 시각도 오래 걸린 리셋에서는 끊긴다. 이벤트의 순서는 [내부 일련번호](persistent-event-retention.md#저장)로 정하므로 바뀌지 않는다.
- 000b일 때는 규격이 값을 "마지막 Controller Level Reset 뒤의 시간"으로 정하므로 유지할 수 없다. 이때는 [Power-on or Reset 이벤트](persistent-event-types.md#power-on-or-reset-04h)에 남긴 리셋 직전의 Timestamp와 Power on milliseconds로 앞뒤를 잇는다.
- 값을 유지하면 Origin도 함께 유지해야 한다. [5.21.1.14] 내부 고장으로 유지하지 못했으면 0h와 000b로 한다.
- Set Features가 성공할 때마다 [Timestamp Change 이벤트](persistent-event-types.md#timestamp-change-03h)를 남긴다.

예: 호스트가 설정한 시각에서 리셋이 시작되어 20초 뒤 RDY=1 → 20초를 더해 이어서 센다(001b). 40초 뒤 RDY=1 → Get Features는 000b와 약 40,000을 반환한다.

## 우리 고유 로그에 남기는 시각

`[제품]` 호스트가 시각을 주지 않았으면(Origin=000b) 리셋마다 0으로 돌아가는 값을 적지 않는다. 어느 부팅의 기록이 먼저인지 알 수 없기 때문이다. 공급사 고유 로그(LID C0h~FFh)의 48비트 시각 필드(아래 바이트 05:00)에 적용한다. `[결정]` 필드는 다음 8바이트로 둔다.

| 바이트 | Origin=001b | Origin=000b |
|---|---|---|
| 05:00 | 호스트가 준 시각으로 센 Timestamp(ms) | **비트 47은 1, 비트 46:0은 전원이 들어와 있던 누적 시간(ms)** `[제품]` |
| 06 | [Get Features 형식](#형식)의 바이트 06 `[결정]` | 왼쪽과 같음 |
| 07 | 0h | 0h |

- `[결정]` 리셋이 오래 걸려 시각을 잃은 뒤와 전원을 켠 뒤 아직 설정하지 않은 동안도 Origin=000b이다.
- `[결정]` 누적 시간은 제조된 뒤로 센 것이며 Power-on or Reset 이벤트의 [Power on milliseconds](persistent-event-types.md#power-on-or-reset-04h)와 같은 값이다. 갑작스러운 전원 차단 뒤에도 이미 기록한 값보다 작아지지 않는다.
- `[결정]` 호스트가 2^47 이상인 시각을 설정하면 001b인데도 비트 47이 1일 수 있다. 읽는 도구는 바이트 06의 Origin으로 구별한다.
- 공급사 고유 로그가 아닌 것에는 적용하지 않는다. [Telemetry](telemetry.md)도 대상이 아니다. `[제품]` Get Features와 Persistent Event Log의 시각은 규격이 형식과 뜻을 정했다. `[결정]`
- `[결정]` 시각 필드는 [Keep Alive 간격 로그](keep-alive.md#keep-alive-간격-로그)(D4h의 바이트 583:576), [키 확인 없이 등록을 바꾼 기록](reservation-ignore-key-log.md)(C7h), [리셋 전의 자원 배정 기록](secondary-allocation-log.md)(D3h)에 둔다. [지난 오류 기록](error-history-log.md)(D5h)에는 두지 않는다. 마지막으로 옮긴 것 한 벌만 담고, 항목의 순서는 Error Count로, 리셋한 때는 [Power-on or Reset 이벤트](persistent-event-types.md#power-on-or-reset-04h)로 알 수 있다. 앞으로 공급사 고유 로그에 시각을 더하면 모두 이 형식을 쓴다.

## 호스트가 지키는 전제

- 이벤트의 시각을 실제 시각으로 보려면 전원을 켤 때마다, 그리고 리셋 뒤 Origin이 000b이면 모든 컨트롤러에 Timestamp를 설정한다. (권장) `[결정]`
- Timestamp를 보안 목적으로 쓰지 않는다. (권장) [5.21.1.14]

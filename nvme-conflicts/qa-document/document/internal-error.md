# Internal Error와 비동기 이벤트

명령이 Internal Error(SCT 0h, SC 06h)로 끝날 때의 비동기 이벤트를 다룬다. 짧은 시간에 16개가 쌓이면 [CFS를 올린다](internal-error-limit.md). 자세한 내용을 비동기 이벤트로 알리는 것은 규격의 권장이다. [4.6.1.2.1]

## 이벤트 고르기

`[제품]` 저절로 풀리는 오류와 리셋해야 풀리는 오류를 횟수로 갈라, 필요할 때 호스트가 리셋하도록 이끈다.

명령이 Internal Error로 끝날 때마다, 그 명령까지 포함해 최근 10분 동안 Internal Error로 끝난 명령의 수를 센다.

| 최근 10분의 수 | 이벤트 | Asynchronous Event Information |
|---|---|---|
| 3 이하 | Transient Internal Error | 04h |
| 4 이상 | Persistent Internal Error | 03h |

- "최근 10분"은 명령이 끝난 시점에서 거슬러 잰다. 정확히 10분 전의 것도 넣는다. 10분마다 나눈 구간이 아니다. `[결정]`
- `[결정]` 수가 3 이하에서 4 이상으로 바뀔 때 [내부 상태를 캡처한다](telemetry.md#스스로-캡처하는-원인). 이벤트와 CQE는 캡처를 기다리지 않는다.
- `[결정]` 컨트롤러마다 따로 센다. 시간은 전원 인가 시간으로 잰다.
- `[결정]` Controller Level Reset이 일어나면 0부터 다시 센다. 리셋으로 풀렸는데도 이전 횟수 때문에 다시 리셋을 요구하지 않기 위해서다.
- `[결정]` Persistent Internal Error를 알리는 것만으로는 CSTS.CFS를 1로 하지 않는다. 규격에서는 선택이다. [5.2.1] 컨트롤러는 명령을 계속 처리하고, 리셋할 시점은 호스트가 정한다. 단, 짧은 시간에 16개가 쌓이면 [명령 처리를 멈추고 CFS를 1로 한다](internal-error-limit.md). `[제품]`

## 세는 범위

`[제품]` Internal Error로 끝난 명령은 원인을 가리지 않고 모두 센다. 원인이 특정 메모리나 명령으로 좁혀졌어도 똑같이 세고, 네 번째부터 Persistent Internal Error로 알린다. 다음도 포함한다.

- [CMB 메모리 오류](cmb-use.md#메모리-오류)
- [PMR의 정정할 수 없는 오류나 HSTS=011b](pmr-registers.md#명령에서-pmr-쓰기)
- [쓰기 보호 변경 명령](write-protection-state.md#보호로-전환하는-절차)의 중단. [10초를 넘겨 중단한 것](write-protection-state.md#전환이-너무-오래-걸릴-때)도 넣는다
- [Streams 끄기](stream-lifecycle.md#streams를-끌-때)가 한도를 넘겨 중단된 것 `[결정]`

완료된 명령만 센다. Internal Error로 끝난 명령 없이 발견한 오류(예: 호스트가 PCI Express로 CMB를 읽다가 난 오류)는 세지 않는다. `[제품]`

명령이 Internal Error로 끝났는데도 이 횟수에 세지 않는 것은 (CFS를 올리는 [16개의 횟수](internal-error-limit.md#조건)에는 이것도 센다) 다음 둘뿐이다. `[결정]` 명령이 Internal Error로 끝났더라도 Transient나 Persistent가 아니라 각각의 이벤트로 알린다. [5.2.1]

| 원인 | Asynchronous Event Information |
|---|---|
| 진단 실패 | 02h (Diagnostic Failure) |
| 펌웨어 적재 실패 | 05h (Firmware Image Load Error) |

## 이벤트 보내기

- 대기 중인 Asynchronous Event Request를 완료해 알린다. CQE Dword 0은 다음과 같다. [5.2.1]

| 비트 | 필드 | 값 |
|---|---|---|
| 23:16 | Log Page Identifier | 01h (Error Information) |
| 15:08 | Asynchronous Event Information | 03h 또는 04h |
| 02:00 | Asynchronous Event Type | 000b (Error status) |

- 이벤트를 보내기 전에 Error Information 로그에 그 명령의 항목을 남기고, 명령의 CQE에서 More를 1로 한다. `[결정]`
- 이벤트를 하나 보내면, 호스트가 Retain Asynchronous Event=0으로 Error Information 로그를 읽을 때까지 같은 유형(Error status)의 이벤트는 [보내지 않는다](async-event-reporting.md#해소). [5.2]
- 보관, 합치기, 알리는 순서, 해소는 [async-event-reporting.md](async-event-reporting.md)를 따른다. Error status 유형은 SMART / Health 다음이고, 같은 유형 안에서는 나중에 생긴 것을 먼저 알린다. `[제품]`
- `[결정]` Persistent Internal Error를 보내지 못한 채 호스트가 로그를 읽어 Error status 유형을 해소했으면, 그 시점에 최근 10분의 수를 다시 센다. 여전히 4 이상이면 Persistent Internal Error를 새 이벤트로 만든다. 앞서 알린 이벤트가 무엇이었든 같다. 리셋을 이끌 이벤트가 다른 이벤트에 가려진 채 없어지면 안 된다. 보관한 이벤트는 로그를 읽으면 버린다는 [규칙](async-event-reporting.md#해소)의 예외이다.
- `[결정]` Transient Internal Error를 보관하고 있을 때 Persistent Internal Error가 생기면 보관한 Transient는 버린다. 합친 횟수로 세지 않는다. 반대로 Persistent를 보관하고 있을 때 Transient가 생기면 둘 다 보관한다.

예: 0분, 3분, 6분, 9분에 Internal Error → 앞의 셋은 Transient, 9분은 Persistent이다. 0분, 4분, 8분, 12분이면 12분에는 최근 10분에 세 번(4, 8, 12분)뿐이므로 모두 Transient이다.

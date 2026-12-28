# 정정된 링크 오류와 링크 속도 낮추기

`[제품]` 재전송을 되풀이하는 빠른 링크보다 오류 없는 느린 링크가 지연 시간이 일정하다. 정정된 링크 오류가 짧은 시간에 많이 쌓이면 링크 속도를 한 단계 낮춘다.

## 세는 오류

`[제품]` **Bad TLP와 Bad DLLP만** 합해서 센다. 이름은 AERCES의 비트이다. [2.6.5]

- Receiver Error, Replay Timer Timeout, REPLAY_NUM Rollover는 세지 않는다. `[제품]`
- 나머지 정정된 오류(Advisory Non-Fatal Error, Corrected Internal Error, Header Log Overflow)도 세지 않는다. `[결정]`

세는 방법

- `[결정]` 오류가 일어날 때마다 내부에서 센다. AERCES 비트는 한 번 1이 되면 다시 일어난 오류를 구별하지 못하므로 이 비트로 세지 않는다. AERCEM으로 보고를 막았거나 호스트가 AERCES를 지웠어도 똑같이 센다.
- `[결정]` 링크가 L0에 있을 때의 오류만 센다. 링크 훈련이나 속도 변경 중의 오류는 넣지 않는다.
- `[결정]` 횟수는 링크(포트)마다 하나이다. Function마다 따로 세지 않는다.

## 낮추기

- `[제품]` 최근 **60초** 동안 **512번을 넘으면**(513번째에) 링크 속도를 한 단계 낮춘다. 60초는 가장 최근 오류에서 거슬러 잰다. `[결정]`
- 한 단계는 지금 속도 바로 아래의 지원 속도이다. 예: 16.0 GT/s → 8.0 GT/s
- `[제품]` 새 속도에서도 기준을 넘으면 또 한 단계 낮춘다. 가장 낮은 속도(2.5 GT/s)까지 되풀이한다.
- `[결정]` 낮출 때마다 횟수를 0으로 하고 다시 센다.
- `[결정]` PCI Express Base 규격의 속도 변경 절차를 따르며 링크를 끊지 않는다. 진행 중인 명령은 실패하지 않고 이어진다. 불안정한 링크를 바로잡기 위한 변경이므로 Link Control 2의 Hardware Autonomous Speed Disable이 1이어도 낮춘다.
- `[결정]` 속도를 바꾸지 못하면 원래 속도로 계속 동작하고, 횟수를 0으로 한 뒤 다시 기준을 넘으면 또 시도한다.
- 링크 폭은 이 규칙으로 바꾸지 않는다. `[결정]`

## 낮춘 속도 유지하기

- `[제품]` Conventional Reset이 있기 전에는 컨트롤러가 스스로 속도를 올리지 않는다. 오류가 오랫동안 없어도 같다. 링크가 Recovery를 거칠 때도 낮춘 속도를 유지한다.
- Function Level Reset, Controller Reset으로는 풀지 않는다. NVM Subsystem Reset은 링크가 끊겨 Conventional Reset이 함께 일어난 경우에만 푼다. `[결정]`
- Conventional Reset 뒤에는 최고 속도부터 다시 협상하고 횟수를 0에서 시작한다. `[결정]`
- `[제품]` 호스트가 링크 속도를 올리라고 요청하면(root port의 Target Link Speed와 Retrain Link) 받아들인다. 컨트롤러가 알아서 올리는 것이 아니기 때문이다. `[결정]` 횟수는 0에서 다시 세고, 기준을 넘으면 다시 낮춘다.

## 알리기

- PXLS.CLS는 낮춘 속도를 보인다. PXLCAP.SLS는 바꾸지 않는다. [2.5.6, 2.5.8]
- `[결정]` 속도를 낮출 때마다 Persistent Event Log에 NVM Subsystem Hardware Error 이벤트의 [PCIe Link Status Change(04h)](persistent-event-hardware-error.md#형식)를 남긴다. 추가 정보에는 그때의 PXLS 값을 넣는다. [5.14.1.13.1.5] 같은 코드가 너무 잦으면 [생략한다](persistent-event-hardware-error.md#잦은-오류-생략). `[제품]`

| 상황 | 결과 |
|---|---|
| 16.0 GT/s에서 40초 동안 Bad TLP 400번, Bad DLLP 113번(합 513번) | 8.0 GT/s로 낮춘다 |
| 60초 동안 합해서 512번 | 낮추지 않는다 |
| 60초 동안 Bad TLP 100번, Receiver Error 1,000번 | 100번으로 세므로 낮추지 않는다 |
| 8.0 GT/s로 낮춘 뒤 하루 동안 오류 없음 | 8.0 GT/s 유지 |
| 낮춘 뒤 한 Function에 FLR | 8.0 GT/s 유지 |
| 낮춘 뒤 hot reset | 최고 속도부터 다시 협상 |

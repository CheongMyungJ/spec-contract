# Firmware Slot Information 로그 (LID 03h)

슬롯마다 저장된 펌웨어의 버전과, 실행 중이거나 활성화를 기다리는 슬롯을 알린다. [5.14.1.3] 512바이트이며 모든 컨트롤러가 같은 값을 반환한다. 슬롯의 구성과 갱신 절차는 [firmware-update.md](firmware-update.md)에 있다.

| 바이트 | 필드 | 값 |
|---|---|---|
| 00 | AFI | 비트 6:4는 다음 Controller Level Reset에서 활성화할 슬롯, 없으면 0h. 비트 2:0은 실행 중인 펌웨어를 읽어 온 슬롯. 비트 7과 3은 0 |
| 07:01 | 예약 | 0h |
| 15:08 | FRS1 | 슬롯 1의 버전 |
| 23:16 | FRS2 | 슬롯 2의 버전 |
| 31:24 | FRS3 | 슬롯 3의 버전 |
| 39:32 | FRS4 | 슬롯 4의 버전 |
| 47:40 | FRS5 | 0h. 지원하지 않는 슬롯 |
| 55:48 | FRS6 | 0h. 지원하지 않는 슬롯 |
| 63:56 | FRS7 | 0h. 지원하지 않는 슬롯 |
| 511:64 | 예약 | 0h |

- 버전은 [ASCII 문자열](spec-conventions.md#ascii-문자열)이다. 실행 중인 슬롯의 FRS는 Identify Controller의 FR과 같다. 단, 실행 중인 슬롯에 새 이미지를 저장했으면 FRS는 새 이미지의, FR은 실행 중인 펌웨어의 버전이다. `[결정]`
- **유효한 펌웨어가 없거나 지원하지 않는 슬롯은 8바이트를 모두 0h로 한다.** 공백으로 채우지 않는다. [5.14.1.3] 슬롯이 4개이므로 FRS5~FRS7은 언제나 0h이다.
- `[결정]` 저장된 이미지의 검증에 실패했음을 알게 된 슬롯은 유효한 펌웨어가 없는 것으로 본다. 검증은 통과했지만 [거듭 실행에 실패해 막힌](firmware-load-failure.md#막힌-이미지를-다룰-때) 이미지의 버전은 그대로 보고한다.
- `[결정]` 특정한 종류의 리셋이 있어야 활성화되는 이미지(예: Firmware Activation Requires NVM Subsystem Reset)도 AFI 비트 6:4에 넣는다. 이 리셋 전에 다른 리셋이 일어나도 활성화될 때까지 그대로 둔다.
- 값을 바꾸는 때는 [firmware-update.md](firmware-update.md#슬롯과-지원-보고)를 따른다.
- Retain Asynchronous Event=0으로 읽으면 Firmware Activation Starting 이벤트가 [해소된다](async-event-reporting.md#해소).

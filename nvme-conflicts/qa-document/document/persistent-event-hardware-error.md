# Persistent Event Log: 하드웨어 오류 (05h)

NVM Subsystem Hardware Error 이벤트이다. [5.14.1.13.1.5] 로그 전체의 규칙은 [persistent-event-log.md](persistent-event-log.md)에 있다.

- 지원하는 오류를 찾으면 기록한다. 찾은 오류는 [잦을 때의 생략](#잦은-오류-생략)을 빼고 **모두 기록한다.** [5.14.1.13.1.5]
- header의 Event Type은 05h, Event Type Revision은 01h이다.

## 형식

| 바이트 | 필드 | 값 [Figure 223] |
|---|---|---|
| 01:00 | NVM Subsystem Hardware Error Event Code | 아래 코드 |
| 03:02 | 예약 | 0h |
| 04부터 | Additional Hardware Error Information | 코드마다 다르다. 없는 코드이면 이 필드 자체를 넣지 않는다 |

**구할 수 없는 값(예: 구현하지 않은 PCIe 선택 기능)은 0h로 채운다.** [5.14.1.13.1.5]

`[결정]` 아래 코드를 모두 지원한다. [Figure 224]

| 코드 | 오류 | 추가 정보 | 크기 |
|---|---|---|---|
| 01h | PCIe Correctable Error | [PCIe 오류 정보](#pcie-오류-정보) | 80 |
| 02h | PCIe Uncorrectable Non fatal Error | 위와 같음 | 80 |
| 03h | PCIe Uncorrectable Fatal Error | 위와 같음 | 80 |
| 04h | PCIe Link Status Change. 불안정한 링크를 바로잡으려다 Link Status가 바뀜. [속도 낮추기](link-speed-reduction.md) 포함 | 그때의 [PXLS](pci-express-capability.md) 값 | 2 |
| 05h | PCIe Link Not Active. 호스트의 지시 같은 이유 없이 DL_Active를 벗어남 | 없음 | 0 |
| 06h | Critical Warning Condition. SMART의 [Critical Warning](smart-log.md#critical-warning) 비트가 1이 됨 | 그때의 Critical Warning 값 전체 | 1 |
| 07h | Endurance Group Critical Warning Condition. [Endurance Group의 Critical Warning](endurance-group-log.md#critical-warning) 비트가 1이 됨 | 바이트 0: 그때의 그룹 Critical Warning. 바이트 1: 예약(0h). 바이트 3:2: Endurance Group Identifier | **4** |
| 08h | Unsafe Shutdown. 컨트롤러가 [Unsafe Shutdowns](smart-log.md)를 늘림 | 그때의 Unsafe Shutdowns 필드 값 | 16 |
| 09h | Controller Fatal Status. CSTS.CFS를 1로 함 | 없음 | 0 |
| 0Ah | Media and Data Integrity Status. CQE의 상태가 SCT 2h임. SC가 86h(Access Denied)와 87h(Deallocated or Unwritten Logical Block)인 것은 뺀다 | 그 CQE의 내용 | 16 |

나머지 규칙 `[결정]`

- 06h와 07h는 비트가 0에서 1로 바뀔 때 기록한다. 한꺼번에 여러 비트가 바뀌면 이벤트는 하나이다. 모든 Endurance Group의 비트가 1이면 두 로그의 비트가 함께 바뀌므로 06h와 07h를 하나씩 남긴다.
- 06h, 08h, 09h가 여러 컨트롤러에 한꺼번에 걸리면 [대표](persistent-event-log.md#대표-컨트롤러)가 하나만 남긴다. `[제품]` 추가 정보는 대표의 값이다. 다른 컨트롤러의 값은 스냅샷에서 본다.
- 0Ah에는 Compare Failure(85h)도 들어간다. 규격이 86h와 87h만 뺀다. **생략할 때도 다른 매체 오류와 합쳐서 센다.** `[제품]` 비교 실패가 잦으면 그 시간의 매체 오류도 생략될 수 있다. 제품 담당자가 알고 정했다(2026-12-27). [Compare and Write의 비교 실패를 남기지 않는 규칙](compare-and-write.md)은 Error Information 로그에만 적용한다.
- 0Ah에는 Write Uncorrectable로 표시된 블록을 읽어 난 Unrecovered Read Error도 들어간다. 규격이 86h와 87h만 뺀다. [Media and Data Integrity Errors에서 빼는 규칙](smart-log.md#media-and-data-integrity-errors)은 이 이벤트에 적용하지 않는다.
- 오류를 AERCEM, AERUCEM 같은 마스크로 보고하지 않게 했어도 이 이벤트는 남긴다.
- 매체가 읽기 전용이 된 원인이 [네임스페이스의 쓰기 보호](write-protection-state.md#상태가-바뀌었을-때의-보고)이면 Critical Warning이 바뀌지 않으므로 남기지 않는다.

### PCIe 오류 정보

[Figure 225] 코드 01h, 02h, 03h의 추가 정보이다. 값은 오류가 일어난 때의 것이다.

| 바이트 | 값 |
|---|---|
| 01:00 | PCIe Device Status 레지스터 |
| 02 | 비트 0(PCIe AER Supported)은 1. 비트 7:1은 0 |
| 15:03 | 예약. 0h |
| 31:16 | 01h이면 AER Correctable Error Status, 02h와 03h이면 AER Uncorrectable Error Status 레지스터. 남는 바이트는 0h `[결정]` |
| 47:32 | 01h이면 Correctable Error Mask, 02h와 03h이면 Uncorrectable Error Mask 레지스터. 남는 바이트는 0h `[결정]` |
| 63:48 | AER Header Log 레지스터 |
| 79:64 | AER TLP Prefix Log 레지스터. End-End TLP Prefix를 [지원하지 않으므로](pci-express-capability.md) 0h |

여기의 AER은 PCI Express의 Advanced Error Reporting이다. AER capability를 구현하지 않으면 바이트 02의 비트 0을 0으로 하고 바이트 79:16을 넣지 않는다.

## 잦은 오류 생략

`[제품]` 오류가 몰려도 로그가 넘치지 않으면서, 실제로 몇 번 났는지는 되짚어 볼 수 있어야 한다. 규격도 잦은 이벤트의 생략을 허용한다. [5.14.1.13]

- `[제품]` **첫 기록부터 전원 인가 시간 1시간 안에 같은 코드가 16번 기록되면, 그 1시간이 끝날 때까지 그 코드를 더 기록하지 않는다.** 16번째까지는 기록하고 17번째부터 생략한다.
- `[제품]` 1시간이 끝날 때 코드와 건너뛴 횟수를 공급사 고유 이벤트 [0310h](persistent-event-vendor.md#생략한-하드웨어-오류-0310h) 하나로 남긴다. 건너뛴 것이 없으면 남기지 않는다. `[결정]`
- `[제품]` **경고의 종류가 달라도 코드가 같으면 생략한다.** 예: 06h를 생략하는 동안 새로 난 읽기 전용 경고도 남기지 않는다. 제품 담당자가 알고 정했다(2026-12-27). 비동기 이벤트, Critical Warning, 장애 표시등, 텔레메트리 캡처는 평소대로 한다.
- `[결정]` 다음 1시간은 앞의 1시간이 끝난 뒤 처음 기록하는 때부터 새로 잰다. 고정된 시각으로 나누지 않는다.
- `[결정]` 횟수는 NVM subsystem 전체에서 코드마다 하나로 센다. 어느 컨트롤러의 오류든 합친다.
- `[결정]` 시작한 때, 기록한 횟수, 건너뛴 횟수는 리셋과 전원 차단을 넘어 유지한다. 꺼져 있는 동안은 전원 인가 시간이 늘지 않으므로 1시간의 나머지는 다시 켠 뒤에 이어서 잰다.
- 이 규칙은 05h에만 적용한다. `[제품]`

예: 코드 01h만 생긴다. 시각은 전원 인가 시간이다.

| 시각 | 일 | 결과 |
|---|---|---|
| 10:00 | 첫 오류 | 기록(1번째). 11:00까지가 한 구간이다 |
| 10:00~10:20 | 15번 더 | 모두 기록(16번째까지) |
| 10:20~11:00 | 340번 더 | 생략 |
| 10:30 | 코드 02h의 오류 | 기록. 코드가 다르다 |
| 11:00 | 구간이 끝남 | 0310h 기록(코드 01h, 340) |
| 11:05 | 오류 | 기록. 12:05까지 새 구간이다 |

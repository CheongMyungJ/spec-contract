# 이벤트를 합친 횟수 (로그 D4h의 앞부분)

`[제품]` 호스트에는 한 번만 알리면 충분하지만, 고장을 분석하려면 같은 이벤트가 몇 번이나 되풀이됐는지 알아야 한다.

- [같은 이벤트를 합칠](async-event-reporting.md#같은-이벤트-합치기) 때마다 그 이벤트의 값을 1 늘린다. 처음 보관한 것은 세지 않는다. 한 번 보관한 뒤 같은 이벤트가 5번 더 생기면 5가 늘어난다.
- `[결정]` [짧은 시간 안의 네임스페이스 변화를 모은 것](namespace-change-notice.md#모아서-보내기)은 합친 것으로 세지 않는다. 고장이 아니라 정상 작업이다. 모아서 만든 이벤트를 보관하는 동안 또 하나가 만들어지면 센다.
- 이 로그는 [Keep Alive 간격 로그](keep-alive.md#keep-alive-간격-로그)와 번호를 함께 쓴다. `[제품]` 바이트 511:0이 합친 횟수, 바이트 583:512가 Keep Alive 간격이다. `[결정]` 앞부분만 읽던 도구는 그대로 쓸 수 있다.
- 로그 페이지 번호는 D4h이다. `[제품]` opcode가 D4h인 [공장 진단 명령](factory-diagnostics.md)과는 관계없다. 그 명령을 막는 조건을 이 로그에 적용하지 않는다.
- `[결정]` 제조된 뒤로 누적한다. 이벤트를 알리거나, 로그를 읽거나, 이벤트를 버리거나, 리셋하거나, 전원을 껐다 켜도 지우지 않는다. sanitize와 펌웨어 갱신으로도 지우지 않는다.
- `[결정]` 컨트롤러마다 따로 센다. 읽는 컨트롤러의 값을 반환한다.
- `[결정]` 최댓값에 이르면 더 늘리지 않는다.
- `[결정]` Get Log Page의 NSID는 0h나 FFFFFFFFh이어야 한다. 다른 값이면 Invalid Field in Command로 중단한다.
- sanitize가 진행 중이거나 실패 상태이면 [읽을 수 없다](sanitize-operation.md#진행-중과-실패-상태의-명령-제한). [8.15.1] 그동안에도 세기는 계속한다. `[결정]`

## 형식

`[결정]` 전체는 584바이트이다. 바이트 511:0의 값은 모두 8바이트 little endian이다.

| 바이트 | 내용 |
|---|---|
| 07:00 | Write to Invalid Doorbell Register |
| 15:08 | Invalid Doorbell Write Value |
| 23:16 | Diagnostic Failure |
| 31:24 | Persistent Internal Error |
| 39:32 | Transient Internal Error |
| 47:40 | Firmware Image Load Error |
| 63:48 | 예약. 0h |
| 71:64 | NVM subsystem Reliability |
| 79:72 | Temperature Threshold |
| 87:80 | Spare Below Threshold |
| 127:88 | 예약. 0h |
| 135:128 | Namespace Attribute Changed |
| 143:136 | Firmware Activation Starting |
| 151:144 | Telemetry Log Changed |
| 159:152 | Asymmetric Namespace Access Change |
| 167:160 | Predictable Latency Event Aggregate Log Change |
| 175:168 | LBA Status Information Alert |
| 183:176 | Endurance Group Event Aggregate Log Page Change |
| 191:184 | 예약. 0h |
| 199:192 | Sanitize Operation Completed |
| 207:200 | Reservation Log Page Available |
| 255:208 | 예약. 0h |
| 511:256 | 공급사 고유 이벤트. [이벤트](async-event-request.md#공급사-고유-이벤트)마다 하나씩, Information 값이 작은 것부터 배정한다. 나중에 더하는 이벤트는 이미 배정한 자리를 옮기지 않고 그 뒤에 배정한다. 배정하지 않은 곳은 0h |
| 583:512 | [Keep Alive 간격](keep-alive.md#keep-alive-간격-로그) |

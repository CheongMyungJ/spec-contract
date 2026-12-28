# 오류가 났을 때 호스트가 할 일

컨트롤러가 구현할 기능이 아니라 규격이 호스트에 맡긴 동작이다. [10.1~10.5] 컨트롤러는 호스트가 이렇게 움직인다고 보고 만들되, 지키지 않은 호스트의 명령도 규칙대로 처리한다. 표의 "컨트롤러" 칸은 이 동작이 통하도록 우리 제품이 지킬 것이며, 자세한 규칙은 연결된 문서에 있다.

## 명령과 큐의 오류

| 상황 | 호스트가 할 일 | 컨트롤러 |
|---|---|---|
| 대부분의 명령 오류 | 큐를 그대로 두고 명령을 계속 보낸다. 실패한 명령을 다시 보낼지는 호스트가 정하고, DNR이 성공할 가능성을 알려 준다. (권장) [10.1] | **명령 하나가 실패했다고 큐나 컨트롤러를 멈추지 않는다.** 권장이며 그대로 따른다 `[결정]`. 예외는 [아래](#명령을-계속-처리하지-않는-경우) |
| 큐가 온전한지 믿을 수 없는 심각한 오류(예: Completion Queue Invalid) | 관련된 Submission Queue와 Completion Queue를 지우고, 다시 만든 뒤 이어서 쓴다. (권장) [10.1] | 삭제하면 남은 명령을 끝내고 자원을 돌려준다. [queue-reset.md](queue-reset.md) |
| Admin 명령의 심각한 오류 | Controller Level Reset으로 컨트롤러 전체를 리셋한다. (권장) [10.1] | Admin Queue는 지울 수 없다. [controller-enable-reset.md](controller-enable-reset.md) |
| 큐 삭제 명령의 완료가 오지 않음 | 위와 같다. (권장) [10.1] | 삭제가 [꽉 찬 Completion Queue 때문에 막히지 않게 한다](queue-reset.md#남은-명령의-처리) |

### 명령을 계속 처리하지 않는 경우

- [잘못된 Doorbell 값](invalid-doorbell.md)을 받은 Submission Queue. 그 큐만 멈춘다.
- Submission Queue 항목을 [끝내 읽지 못했을 때](host-memory-read.md#제출-큐-항목-읽기의-타임아웃)와 [CMB의 큐에서 오류가 났을 때](cmb-use.md#그-밖의-경우)
- [Internal Error가 짧은 시간에 16개 쌓였을 때](internal-error-limit.md). 컨트롤러가 멈추고 CFS를 올린다.

## 실패한 명령의 데이터

- 읽기 오류(예: End-to-end Guard Check Error, Unrecovered Read Error)로 끝난 명령의 메모리에 있는 데이터는 무시한다. **(필수)** [10.2]
- Internal Error로 끝난 명령의 데이터 전송은 무시한다. **(필수)** [10.4] 명령을 다시 보내거나 상위 소프트웨어에 오류를 알릴 수 있다.
- 우리 제품은 Unrecovered Read Error로 끝난 Read에서 읽은 블록을 모두 보내고 잃은 블록을 [BDh로 채운다](read-verify.md#매체-오류와-전송). 이것은 **사람이 덤프를 분석할 때 쓰는 자료**이다. 호스트 소프트웨어는 이 동작을 근거로 실패한 명령의 데이터를 가져다 쓰면 안 된다.
- BDh로만 된 정상 데이터도 있을 수 있다. 읽지 못하는 블록을 확실히 알려면 [Get LBA Status](get-lba-status.md)를 쓴다. Error Information 로그의 LBA는 첫 블록만 알려 준다.

## CFS가 1일 때

컨트롤러는 CFS를 1로 할 때 인터럽트로 알리지 않는다. [10.5] 호스트는 다음을 따른다. 모두 권장이다.

1. 명령이 시간을 넘기거나 오류가 되풀이되면 CSTS.CFS를 읽어 더 심각한 오류인지 확인한다. [10.5]
2. NVM subsystem의 어느 컨트롤러든 CFS가 1이면 **그 컨트롤러에** Controller Reset을 한다. [10.5] 그런 다음 [다시 초기화한다](initialization.md#controller-level-reset-뒤에-다시-시작하기).
3. Controller Reset으로 CFS가 0이 되지 않으면, 지원하는 경우 NVM Subsystem Reset을 한다. [7.3.1, 10.5]
4. PCI Express 링크가 끊기면 문제가 생기는 호스트는 NVM Subsystem Reset을 쓰지 않는다. ACPI의 Firmware First Error Handling을 쓰는 운영체제가 그 예이며, 이런 운영체제는 CFS에서 회복할 때도 NSSR을 쓰지 않는다. [10.5]

우리 제품에서는 다음과 같다.

- NVM Subsystem Reset은 모든 컨트롤러를 리셋하고 링크를 끊는다. [7.3.1] 우리 제품은 [지원한다](controller-registers.md#nssr)(CAP.NSSRS=1). 부 컨트롤러는 [지원하지 않는다](secondary-controllers.md#막는-다른-기능).
- Controller Reset으로 지워지지 않는 CFS는 [셧다운에서 캐시를 기록하지 못했을 때](shutdown.md#캐시를-매체에-기록하지-못할-때)이다. 이때는 Controller Reset이 끝나지 않는다. NVM Subsystem Reset을 쓸 수 없는 호스트는 Function Level Reset이나 Conventional Reset으로 벗어난다. Conventional Reset도 링크에 영향을 줄 수 있으므로 Function Level Reset이 먼저이다. `[결정]`
- Offline인 부 컨트롤러의 CFS는 늘 1이며 고장이 아니다. 리셋으로 지워지지 않는다. [virtualization.md](virtualization.md#online과-offline)
- CFS를 1로 하는 원인은 [controller-registers.md](controller-registers.md#csts)에 있다. 내부 고장이었으면 다시 활성화한 뒤 [자체 로그](telemetry.md)에서 캡처를 읽는다.

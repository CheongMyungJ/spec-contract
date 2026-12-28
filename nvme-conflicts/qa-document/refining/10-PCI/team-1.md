이번 요청을 `requirements/`에 정리했습니다. 답이 필요한 질문은 9개입니다. 문서에는 임시 값을 넣고 `[확인 중 Q번호]`로 표시했으니, **답을 받기 전에는 표시된 부분을 확정된 것으로 구현하면 안 됩니다.**

## 질문

**Q1. Bus Master가 얼마나 오래 꺼져 있으면 CFS를 올릴까요?**
- 임시 값은 5초입니다.
- 제출만 되고 아직 가져오지 못한 명령도 "처리 중"으로 셉니다. 늘 대기 상태인 Asynchronous Event Request는 세지 않습니다.
- CFS를 올린 뒤에는 Bus Master가 다시 켜져도 이어서 하지 않고 리셋을 요구합니다.

**Q2. SR-IOV를 지원하나요?** 임시로 지원하지 않는 것으로 썼습니다. 지원한다면 두 가지가 부딪칩니다.
- 규격상 primary 컨트롤러가 리셋되면 딸린 secondary 컨트롤러는 Offline이 됩니다. 그래서 Physical Function의 FLR은 제품 규칙 2의 예외가 됩니다.
- Virtual Function의 BAR2/BAR3은 MSI-X 표와 PBA에만 쓸 수 있어, 기존에 정한 CMB 위치(BAR2/BAR3)를 바꿔야 합니다.

**Q3. "눈에 띄게 멈춘다"의 기준은 얼마인가요?**
- 임시 값은 명령 하나의 완료가 10 ms 넘게 늦어지지 않는 것입니다.
- 가상 머신을 정상 종료하면 FLR 전에 셧다운 알림이 와서 드라이브 전체의 캐시를 기록합니다. 이때도 같은 기준을 지켜야 하나요? 지금은 명령을 실패시키지 않는 것만 정했습니다.

**Q4. 링크 속도를 낮추는 기준은 무엇인가요?**
- 임시 값은 최근 10초에 100번입니다.
- Bad TLP와 Bad DLLP에 Receiver Error, Replay Timer Timeout, REPLAY_NUM Rollover를 합해 셉니다.
- 낮춘 뒤에도 기준을 넘으면 2.5 GT/s까지 계속 낮춥니다.

**Q5. 속도를 낮춘 뒤 호스트가 직접 올리라고 요청하면 따를까요?** 임시로 따릅니다. "알아서 올리지 말라"는 컨트롤러 스스로 하는 경우로 읽었습니다.

**Q6. 데이터를 읽는 요청도 작게 나눌까요?** 문장대로 제출 큐 항목의 요청만 256바이트 이하로 했습니다. 하지만 버스를 채우는 것은 데이터 요청이라 이것만으로는 효과가 작을 수 있습니다. 우선 제출 큐 요청을 데이터 요청보다 먼저 보내게 했습니다.

**Q7. 명령 데이터 읽기는 몇 번, 어떤 간격으로 다시 보낼까요?** 임시 값은 100 ms 간격으로 3번이고, 첫 타임아웃부터 1초가 지나면 더 보내지 않습니다.

**Q8. 제출 큐 항목 자체를 끝내 읽지 못하면 어떻게 할까요?** 어느 명령인지 몰라 오류를 돌려줄 수 없습니다. 임시로 CMB 메모리 오류 때와 같게, I/O 큐는 그 큐만 멈추고 Admin 큐는 CFS를 올립니다.

**Q9. VID, DID, SSVID, SSID와 최대 링크 폭, 속도를 알려 주세요.**

## 새 문서

| 파일 | 내용 |
|---|---|
| `pci-header.md` | PCI 헤더, 전원 관리 |
| `pci-interrupt-capabilities.md` | MSI, MSI-X |
| `pci-express-capability.md` | PCI Express Capability |
| `bus-master-disable.md` | 제품 규칙 1 |
| `function-level-reset.md` | 제품 규칙 2 |
| `link-speed-reduction.md` | 제품 규칙 3 |
| `host-memory-read.md` | 제품 규칙 4, 5 |

`README.md`의 목차를 갱신하고 질문 표를 넣었으며, 관련된 기존 문서 9개도 맞춰 고쳤습니다.

## 확인해 주세요

- **바뀐 기존 규칙:** 전에는 데이터 읽기 타임아웃을 재시도하지 않는다고 제가 정해 두었는데, 규칙 5에 맞춰 바꿨습니다. PRP List와 SGL은 전에 요청하신 대로 한 번만 재시도합니다.
- **규격 문장 22:** "This functionality is required"는 바로 앞의 FLR이 아니라 role-based error reporting을 가리켜 그렇게 반영했습니다.
- **규격 문장 1(PERR#):** PCI Express에는 PERR# 신호선이 없습니다. 그래서 poisoned TLP를 받았을 때의 상태 비트와 오류 메시지로 구현하게 했습니다.
- **지원하지 않기로 정한 선택 기능:** BIST, Expansion ROM, ASPM, 클록 전원 관리(CLKREQ#), AtomicOp, TLP Prefix입니다. 노트북에도 쓸 제품이라면 ASPM과 클록 전원 관리는 다시 정해야 합니다.

PCI Express Base 규격 원문은 폴더에 없습니다. FLR 100 ms 한도, ECPM을 0으로 고정하는 것, 재시도할 타임아웃의 오류 보고처럼 그 규격을 근거로 든 부분은 제가 아는 내용으로 썼으니, 개발자가 원문과 대조해야 합니다.

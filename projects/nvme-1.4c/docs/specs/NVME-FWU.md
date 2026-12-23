<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# NVME-FWU 펌웨어 갱신

펌웨어 이미지의 다운로드, 커밋, 리셋을 통한 활성화와 즉시 활성화, 활성화 실패 때의 복귀를 정합니다 (8.1절).

상태: active · 요구사항 27개 · 계약이 있는 요구사항 27개

## 요구사항

### NVME-FWU-001 펌웨어 조각의 크기와 정렬

**Where** `IDC.FWUG`가 0(정보 없음)도 FFh(제한 없음)도 아닌 경우, **When** Firmware Image Download를 제출하면, 호스트는 이미지 조각의 시작 오프셋과 길이를 `IDC.FWUG` × 4KiB의 배수로 맞추는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 복합
- **근거:** 단위를 지키지 않은 조각은 펌웨어 갱신 실패의 원인이 된다
- **검증:** 시험: FWUG가 2인 장치에 보낸 모든 조각의 OFST와 길이가 8KiB의 배수이다
- **출처:** S8.1-01, S8.1-03, S5.12-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'FwDownload' and 0 < IDC.FWUG < 255` | `cmd.FwOfstRem == 0 and cmd.FwLenRem == 0` | 증명됨 |

### NVME-FWU-002 펌웨어 이미지의 순차 갱신

호스트는 한 번에 하나의 펌웨어 이미지만 갱신하는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 상시
- **근거:** 컨트롤러는 마지막 커밋 이후의 조각을 한 이미지로 다루므로 여러 이미지의 조각이 섞이면 잘못된 이미지가 된다
- **검증:** 시험: 이미지 두 개를 갱신할 때 첫 이미지의 Firmware Commit이 완료된 뒤에 둘째 이미지의 첫 다운로드가 관찰된다
- **출처:** S8.1-11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `Host.FwImages <= 1` | 증명됨 |

### NVME-FWU-004 커밋 전 리셋에서 조각 폐기

**When** 다운로드한 이미지의 Firmware Commit이 완료되기 전에 Controller Level Reset이 일어나면, 컨트롤러는 내려받은 이미지 조각을 모두 버려야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 리셋 전후의 조각이 섞인 이미지가 커밋되는 것을 막는다
- **검증:** 시험: 이미지 전체를 내려받고 리셋한 뒤 CA 000b로 커밋하면 1h/07h로 끝난다
- **출처:** S8.1-13, S5.12-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AnyReset` | `Fw.Pieces == 0` | 증명됨 |

### NVME-FWU-006 즉시 활성화에서 슬롯 이미지 교체

**If** 새로 내려받은 이미지가 있는 상태에서 `cmd.CA`가 3(011b)인 Firmware Commit이 성공하면, 컨트롤러는 `Fw.CommitSlot`의 이미지를 새로 내려받은 이미지로 바꾸는 것이 권고된다

- **분류:** 기능 · 권고 · EARS 이상 상황
- **근거:** 슬롯에 남지 않은 이미지는 다음 리셋이나 전원 재투입 뒤에 사라진다
- **검증:** 시험: 새 이미지를 슬롯 2에 즉시 활성화한 뒤 Firmware Slot Information 로그의 슬롯 2 리비전이 새 이미지의 값이다
- **출처:** S8.1-05, X5.11-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `FwActivatesNow and Fw.Downloads > 0 and Done` | `Fw.ReplacesSlot` | 증명됨 |

### NVME-FWU-007 새 이미지의 즉시 활성화

**If** 새로 내려받은 이미지가 있는 상태에서 `cmd.CA`가 3(011b)인 Firmware Commit이 성공하면, 컨트롤러는 리셋을 기다리지 않고 `Fw.CommitSlot`의 이미지로 실행을 바꾸는 것이 권고된다

- **분류:** 기능 · 권고 · EARS 이상 상황
- **근거:** 호스트는 성공 완료를 새 펌웨어가 실행 중이라는 뜻으로 해석한다
- **검증:** 시험: 즉시 활성화가 성공으로 완료된 직후 Identify Controller의 FR 필드가 새 리비전이다
- **출처:** S8.1-04, X5.11-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `FwActivatesNow and Fw.Downloads > 0 and Done` | `Fw.RunningSlot == Fw.CommitSlot and Fw.RunsSlotImage` | 증명됨 |

### NVME-FWU-008 저장된 이미지의 즉시 활성화

**If** 새로 내려받은 이미지가 없는 상태에서 `cmd.CA`가 3(011b)인 Firmware Commit이 성공하면, 컨트롤러는 `Fw.CommitSlot`에 이미 저장된 이미지로 실행을 바꾸어야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 호스트가 이전에 커밋해 둔 펌웨어로 다시 내려받지 않고 되돌아갈 수 있어야 한다
- **검증:** 시험: 다운로드 없이 슬롯 1을 CA 011b로 커밋하면 성공 완료 직후 FR 필드가 슬롯 1의 리비전이다
- **출처:** S8.1-06, X5.11-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `FwActivatesNow and Fw.Downloads == 0 and Done` | `Fw.RunningSlot == Fw.CommitSlot and Fw.RunsSlotImage` | 증명됨 |

### NVME-FWU-009 저장된 이미지의 유효성 확인

**If** 슬롯에 이미 있는 이미지를 활성화하도록 요청하는 Firmware Commit(`cmd.CA`가 2이거나, 새로 내려받은 이미지 없이 `cmd.CA`가 3)을 받았고 지정한 슬롯의 이미지가 유효하지 않으면, 컨트롤러는 명령을 `InvalidFwImage` 상태로 중단하고, 같은 단계에 다른 컨트롤러의 Firmware Commit이나 리셋이 펌웨어에 영향을 주지 않았으면(`FwPeerActs`) 실행 중인 이미지와 이미 걸려 있던 활성화 대기를 그대로 두어야 한다

- **분류:** 안전 · 필수 · EARS 이상 상황
- **근거:** 검증하지 않은 이미지를 실행하면 컨트롤러가 동작하지 않을 수 있다
- **검증:** 시험: 비어 있는 슬롯을 CA 011b로 커밋하면 1h/07h로 끝나고 FR 필드가 바뀌지 않는다
- **출처:** S8.1-06, X5.11.1-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'FwCommit' and (cmd.CA == 2 or (cmd.CA == 3 and Fw.Downloads == 0)) and not Fw.SlotImageValid` | `cqe.status`로 `InvalidFwImage` 보고 | 조건부 증명 |
| C2 | `cmd.op == 'FwCommit' and (cmd.CA == 2 or (cmd.CA == 3 and Fw.Downloads == 0)) and not Fw.SlotImageValid and not FwPeerActs` | `FwRunsSame and stable(Fw.Pending) and stable(Fw.PendingSlot)` | 조건부 증명 |

### NVME-FWU-010 Controller Level Reset이 필요한 이미지의 상태 코드

**While** Sanitize 작업이 진행 중이 아니고, 실패한 뒤 아직 복구되지 않은 상태도 아닌 동안, **If** 리셋 없이 활성화하도록 요청받은 이미지가 Controller Level Reset으로만 활성화되면, 컨트롤러는 Firmware Commit을 `FwNeedsCtrlReset` 상태로 완료해야 한다

- **분류:** 인터페이스 · 필수 · EARS 복합
- **근거:** 호스트가 어떤 리셋을 해야 하는지 알 수 있다
- **검증:** 시험: 리셋이 필요한 이미지를 CA 011b로 커밋하면 1h/11h로 끝난다
- **출처:** S8.1-07, X5.11.1-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `FwActivatesNow and Fw.Needs == 'CtrlReset' and pre(San.State) == 'Idle'` | `cqe.status`로 `FwNeedsCtrlReset` 보고 | 조건부 증명 |

### NVME-FWU-011 NVM Subsystem Reset이 필요한 이미지의 상태 코드

**While** Sanitize 작업이 진행 중이 아니고, 실패한 뒤 아직 복구되지 않은 상태도 아닌 동안, **If** 활성화하도록 요청받은 이미지(`cmd.CA`가 1이나 2나 3)가 NVM Subsystem Reset으로만 활성화되면, 컨트롤러는 Firmware Commit을 `FwNeedsSubsysReset` 상태로 완료해야 한다

- **분류:** 인터페이스 · 필수 · EARS 복합
- **근거:** 더 좁은 범위의 리셋으로는 활성화되지 않음을 호스트가 알 수 있다
- **검증:** 시험: NVM Subsystem Reset이 필요한 이미지를 CA 011b로 커밋하면 1h/10h로 끝난다
- **출처:** S8.1-08, X5.11.1-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'FwCommit' and cmd.CA in {1, 2, 3} and Fw.Needs == 'Subsystem' and pre(San.State) == 'Idle'` | `cqe.status`로 `FwNeedsSubsysReset` 보고 | 조건부 증명 |

### NVME-FWU-012 Conventional Reset이 필요한 이미지의 상태 코드

**While** Sanitize 작업이 진행 중이 아니고, 실패한 뒤 아직 복구되지 않은 상태도 아닌 동안, **If** 활성화하도록 요청받은 이미지(`cmd.CA`가 1이나 2나 3)가 Conventional Reset으로만 활성화되면, 컨트롤러는 Firmware Commit을 `FwNeedsConvReset` 상태로 완료해야 한다

- **분류:** 인터페이스 · 필수 · EARS 복합
- **근거:** Controller Reset이나 Function Level Reset으로는 활성화되지 않음을 호스트가 알 수 있다
- **검증:** 시험: Conventional Reset이 필요한 이미지를 CA 011b로 커밋하면 1h/0Bh로 끝난다
- **출처:** S8.1-09, X5.11.1-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'FwCommit' and cmd.CA in {1, 2, 3} and Fw.Needs == 'Conventional' and pre(San.State) == 'Idle'` | `cqe.status`로 `FwNeedsConvReset` 보고 | 조건부 증명 |

### NVME-FWU-013 활성화 대기 상태의 기록

**When** Firmware Commit이 리셋 뒤의 활성화를 약속하는 상태로 완료되면, 컨트롤러는 필요한 리셋의 종류를 `Fw.Pending`에, 커밋한 슬롯을 `Fw.PendingSlot`에 남겨야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 어떤 리셋에서 어느 이미지를 적용할지가 정해져 있어야 호스트가 결과를 예측할 수 있다
- **검증:** 시험: 네 가지 완료 상태 각각에서 커밋한 뒤 맞는 리셋을 하면 커밋한 슬롯의 이미지가 실행된다
- **출처:** S8.1-07, S8.1-08, S8.1-09, X8.1-A, S5.11.1-01, S5.11.1-02, S5.11.1-03, X5.11-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'FwCommit' and (cqe.status == 'FwNeedsCtrlReset' or cmd.CA in {1, 2} and Done)` | `Fw.Pending == 'CtrlReset' and Fw.PendingSlot == Fw.CommitSlot` | 조건부 증명 |
| C2 | `cmd.op == 'FwCommit' and cqe.status == 'FwNeedsSubsysReset'` | `Fw.Pending == 'Subsystem' and Fw.PendingSlot == Fw.CommitSlot` | 조건부 증명 |
| C3 | `cmd.op == 'FwCommit' and cqe.status == 'FwNeedsConvReset'` | `Fw.Pending == 'Conventional' and Fw.PendingSlot == Fw.CommitSlot` | 조건부 증명 |

### NVME-FWU-024 실패할 커밋의 상태 코드

**If** `cmd.CA`가 0~3인 Firmware Commit이 지정한 슬롯이 없거나, 새 이미지를 둘 슬롯이 읽기 전용이거나, 저장하거나 활성화할 이미지가 유효하지 않거나, 활성화가 금지된 이미지를 활성화하도록(`cmd.CA`가 1이나 2나 3) 요청했으면, 컨트롤러는 명령을 `FwNeedsCtrlReset`이나 `FwNeedsSubsysReset`이나 `FwNeedsConvReset` 상태로 완료하지 않아야 한다

- **분류:** 안전 · 필수 · EARS 이상 상황
- **근거:** 호스트는 이 상태를 받으면 커밋이 끝난 것으로 보고 리셋만 하면 된다고 판단한다
- **검증:** 시험: NVM Subsystem Reset이 필요하면서 손상된 이미지를 CA 001b와 011b로 커밋하면 1h/07h로 끝나고 뒤이은 NVM Subsystem Reset 뒤에도 원래 이미지가 실행된다
- **출처:** X5.11.1-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `FwUnfit` | `cqe.status not in {'FwNeedsCtrlReset','FwNeedsSubsysReset','FwNeedsConvReset'}` | 조건부 증명 |

### NVME-FWU-014 필요한 리셋에서 이미지 적용

**When** 활성화를 기다리던 이미지에 필요한 종류의 리셋이 일어나고 이미지를 읽어 들이는 데 성공하면, 컨트롤러는 리셋 뒤에 `Fw.PendingSlot`의 이미지로 실행해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 호스트는 요구받은 리셋을 한 번 하면 새 펌웨어가 실행된다고 가정한다
- **검증:** 시험: 1h/10h로 끝난 커밋 뒤 Controller Reset에서는 FR 필드가 그대로이고 NVM Subsystem Reset 뒤에는 새 리비전이다
- **출처:** S8.1-02, S8.1-07, S8.1-08, S8.1-09, X8.1-A, X5.11-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `FwApplies and not Fw.LoadFails` | `Fw.RunningSlot == pre(Fw.PendingSlot) and Fw.RunsSlotImage` | 증명됨 |

### NVME-FWU-015 적용을 마친 활성화 대기 해제

**When** 활성화를 기다리던 이미지에 필요한 종류의 리셋이 일어나면, 컨트롤러는 `Fw.Pending`을 `None`으로 되돌려야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 이미 적용했거나 실패한 활성화를 다음 리셋에서 되풀이하지 않는다
- **검증:** 시험: 이미지 적용 뒤 다른 슬롯을 즉시 활성화하고 다시 리셋해도 마지막에 활성화한 슬롯의 리비전이 유지된다
- **출처:** X8.1-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `FwApplies` | `Fw.Pending == 'None'` | 조건부 증명 |

### NVME-FWU-016 이미지 적재 실패 때의 복귀

**If** 이 컨트롤러가 새 펌웨어 이미지를 읽어 들여 실행하는 데 실패하거나, 이 컨트롤러의 명령 처리와 레지스터 접근과 리셋이 겹치지 않는 단계에서 같은 NVM 서브시스템의 다른 컨트롤러가 활성화할 이미지를 읽어 들이는 데 실패하면, 컨트롤러는 가장 최근에 활성화한 슬롯의 이미지(그 슬롯이 덮어써졌으면 그 전에 실행하던 이미지도 됨) 또는 슬롯 1의 읽기 전용 기본 이미지로 실행을 되돌려야 한다

- **분류:** 안전 · 필수 · EARS 이상 상황
- **근거:** 손상된 이미지 때문에 컨트롤러가 응답하지 않게 되는 것을 막는다
- **검증:** 시험: 적재에 실패하도록 만든 이미지로 리셋한 뒤 FR 필드가 이전 리비전이거나 읽기 전용 슬롯 1의 리비전이다. 컨트롤러가 둘이면 리셋하지 않은 쪽의 FR 필드도 이 가운데 하나이다
- **출처:** S8.1-10, X5.11-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `FwLoadFailed or (PeerStep and Fw.PeerLoadFails)` | `stable(Fw.RunningSlot) or (IDC.FRMW_Slot1RO and Fw.RunningSlot == 1 and Fw.RunsSlotImage)` | 증명됨 |

### NVME-FWU-017 이미지 적재 실패의 통지

**If** 새 펌웨어 이미지를 읽어 들여 실행하는 데 실패하면, 컨트롤러는 Firmware Image Load Error 비동기 이벤트를 발생시켜야 한다

- **분류:** 신뢰성 · 필수 · EARS 이상 상황
- **근거:** 이전 펌웨어로 되돌아간 사실을 호스트가 모르면 갱신이 끝났다고 잘못 판단한다
- **검증:** 시험: 적재 실패 뒤 초기화를 마치고 보낸 Asynchronous Event Request가 오류 종류와 정보 05h로 완료된다
- **출처:** S8.1-10

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `FwLoadFailed` | `AE.Raised == 'FwLoadError'` | 조건부 증명 |

### NVME-FWU-018 실패한 즉시 활성화의 오류 완료

**If** 리셋 없이 활성화하도록 요청받은 이미지를 읽어 들여 실행하는 데 실패하면, 컨트롤러는 Firmware Commit을 `Success` 상태로 완료하지 않아야 한다

- **분류:** 인터페이스 · 필수 · EARS 이상 상황
- **근거:** 성공으로 끝나면 호스트가 이전 펌웨어를 새 펌웨어로 잘못 안다
- **검증:** 시험: 적재에 실패하도록 만든 이미지를 CA 011b로 커밋하면 0h/00h가 아닌 상태로 끝나고 FR 필드가 새 리비전이 아니다
- **출처:** X8.1-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `FwActivatesNow and Fw.LoadFails` | `not Done` | 조건부 증명 |

### NVME-FWU-019 유효하지 않은 새 이미지의 거부

**If** 새로 내려받은 이미지를 슬롯에 두거나 바로 활성화하도록 요청하는 Firmware Commit을 받았고 내려받은 조각들이 유효한 이미지를 이루지 않으면, 컨트롤러는 명령을 `InvalidFwImage` 상태로 중단해야 한다

- **분류:** 안전 · 필수 · EARS 이상 상황
- **근거:** 손상된 이미지가 슬롯에 들어가면 다음 리셋 뒤에 컨트롤러가 동작하지 않을 수 있다
- **검증:** 시험: 오프셋 0의 조각이 빠진 이미지와 가운데가 빈 이미지와 조각이 겹친 이미지와 한 비트를 바꾼 이미지를 CA 000b와 001b와 011b로 커밋하면 모두 1h/07h로 끝나고 슬롯의 리비전이 그대로이다
- **출처:** X8.1-B, X5.11.1-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'FwCommit' and cmd.CA in {0, 1} and not Fw.ImageValid` | `cqe.status`로 `InvalidFwImage` 보고 | 조건부 증명 |
| C2 | `FwActivatesNow and Fw.Downloads > 0 and not Fw.ImageValid` | `cqe.status`로 `InvalidFwImage` 보고 | 조건부 증명 |

### NVME-FWU-020 최대 활성화 시간을 넘는 즉시 활성화의 거부

**Where** `IDC.MTFA`가 0이 아닌 경우, **If** 리셋 없이 활성화하도록 요청받은 이미지의 활성화 시간이 `IDC.MTFA`가 나타내는 시간을 넘으면, 컨트롤러는 명령을 `FwNeedsMaxTime` 상태로 중단해야 한다

- **분류:** 성능 · 필수 · EARS 복합
- **근거:** 호스트는 이 시간까지만 명령 처리가 멈춘다고 보고 시간 제한을 정하므로 더 길게 멈추면 컨트롤러가 고장 난 것으로 처리한다
- **검증:** 시험: 활성화 시간이 MTFA에 100ms를 곱한 값보다 길게 만든 이미지를 CA 011b로 커밋하면 1h/12h로 끝나고 같은 값인 이미지는 1h/12h로 끝나지 않는다
- **출처:** X8.1-C, X5.11.1-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `FwActivatesNow and IDC.MTFA != 0 and Fw.ActivateTime > ms(100 * IDC.MTFA)` | `cqe.status`로 `FwNeedsMaxTime` 보고 | 조건부 증명 |

### NVME-FWU-025 시간 초과 상태의 사용 제한

**If** Firmware Commit이 리셋 없는 활성화(`cmd.CA`가 3)를 요청하지 않았거나, `IDC.MTFA`가 0이거나, 이미지의 활성화 시간이 `IDC.MTFA`가 나타내는 시간을 넘지 않으면, 컨트롤러는 명령을 `FwNeedsMaxTime` 상태로 완료하지 않아야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 호스트는 이 상태를 받으면 이미지가 온전하다고 보고 리셋으로 활성화하는 명령을 다시 보낸다
- **검증:** 시험: MTFA가 0h인 장치와 활성화가 MTFA 안에 끝나는 이미지에서 CA 011b의 커밋이 1h/12h로 끝나지 않는다
- **출처:** X5.11.1-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'FwCommit' and not (FwActivatesNow and IDC.MTFA != 0 and Fw.ActivateTime > ms(100 * IDC.MTFA))` | `cqe.status != 'FwNeedsMaxTime'` | 조건부 증명 |

### NVME-FWU-026 다른 컨트롤러가 활성화한 이미지의 적용

**While** 이 컨트롤러의 명령 처리와 레지스터 접근과 리셋이 겹치지 않는 동안, **When** 같은 NVM 서브시스템의 다른 컨트롤러가 Firmware Commit을 처리하여 이미지를 리셋 없이 활성화하는 데 성공하면, 컨트롤러는 그 커밋이 사용한 슬롯(`Fw.PeerSlot`)의 이미지로 실행을 바꾸어야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 컨트롤러마다 다른 펌웨어를 실행하면 함께 쓰는 매체와 로그를 서로 다르게 다룰 수 있다
- **검증:** 시험: 컨트롤러가 둘인 NVM 서브시스템에서 한쪽에 CA 011b를 보내 성공하면 리셋 없이도 두 컨트롤러의 FR 필드가 같은 새 리비전이다
- **출처:** X5.11-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `PeerStep and Fw.PeerActivates` | `Fw.RunningSlot == Fw.PeerSlot and Fw.RunsSlotImage` | 증명됨 |

### NVME-FWU-027 다른 컨트롤러가 걸어 둔 활성화 대기의 적용

**While** 이 컨트롤러의 명령 처리와 레지스터 접근과 리셋이 겹치지 않는 동안, **When** 같은 NVM 서브시스템의 다른 컨트롤러가 처리한 Firmware Commit이 리셋을 기다리는 활성화를 남기면, 컨트롤러는 필요한 리셋의 종류(`Fw.PeerPending`)를 `Fw.Pending`에, 그 커밋이 사용한 슬롯(`Fw.PeerSlot`)을 `Fw.PendingSlot`에 남겨야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 커밋을 처리한 컨트롤러만 새 이미지를 기다리면 리셋 뒤에 컨트롤러마다 다른 펌웨어를 실행한다
- **검증:** 시험: 컨트롤러가 둘인 NVM 서브시스템에서 한쪽에 CA 001b로 커밋한 뒤 다른 쪽의 Controller Reset을 하면 다른 쪽의 FR 필드가 새 리비전이다
- **출처:** X5.11-B, X8.1-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `PeerStep and Fw.PeerPending != 'None'` | `Fw.Pending == Fw.PeerPending and Fw.PendingSlot == Fw.PeerSlot` | 조건부 증명 |

### NVME-FWU-028 리셋 없는 활성화의 통지

**Where** 펌웨어 활성화 통지(`FEAT.AsyncEventCfg_FwActivationStarting`)가 이 단계 전에 켜져 있는 경우, **While** 다른 비동기 이벤트의 원인(`AeOtherCause`)이 겹치지 않는 동안, **When** 이 컨트롤러가 처리한 `cmd.CA`가 011b인 Firmware Commit이 성공하거나, 이 컨트롤러의 명령 처리와 레지스터 접근과 리셋이 겹치지 않는 단계에서 같은 NVM 서브시스템의 다른 컨트롤러가 리셋 없는 활성화에 성공하면, 컨트롤러는 Firmware Activation Starting 비동기 이벤트를 발생시켜야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 활성화하는 동안 명령 처리가 멈추므로 호스트가 이 이벤트를 보고 시간 초과로 오해하지 않고 기다린다
- **검증:** 시험: 통지를 켠 두 컨트롤러 가운데 한쪽에 CA 011b를 보내 성공하면 두 컨트롤러에 남아 있던 Asynchronous Event Request가 모두 알림 01h로 완료된다
- **출처:** X8.1-D

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(FEAT.AsyncEventCfg_FwActivationStarting) and not AeOtherCause and ((FwActivatesNow and Done) or (PeerStep and Fw.PeerActivates))` | `AE.Raised == 'FwActivationStarting'` | 조건부 증명 |

### NVME-FWU-029 다른 컨트롤러의 리셋으로 활성화된 이미지의 적용

**While** 이 컨트롤러의 명령 처리와 레지스터 접근과 리셋이 겹치지 않는 동안, **When** 활성화를 기다리던 이미지에 필요한 리셋이 같은 NVM 서브시스템의 다른 컨트롤러에만 일어나면, 컨트롤러는 `Fw.Pending`을 `None`으로 되돌리고, 다른 컨트롤러가 이미지를 읽어 들이는 데 실패하지 않았으면 `Fw.PendingSlot`의 이미지로 실행을 바꾸어야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 한쪽만 새 펌웨어를 실행하면 함께 쓰는 매체와 로그를 두 컨트롤러가 서로 다르게 다룰 수 있다
- **검증:** 시험: 컨트롤러가 둘인 NVM 서브시스템에서 CA 001b로 커밋하고 한쪽에만 Controller Reset을 하면 두 컨트롤러의 FR 필드가 모두 새 리비전이다
- **출처:** X5.11-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `PeerStep and Fw.PeerApplies` | `Fw.Pending == 'None'` | 조건부 증명 |
| C2 | `PeerStep and Fw.PeerApplies and not Fw.PeerLoadFails` | `Fw.RunningSlot == pre(Fw.PendingSlot) and Fw.RunsSlotImage` | 증명됨 |

### NVME-FWU-021 시간 초과로 거부한 이미지의 미적용

**When** 같은 NVM 서브시스템의 다른 컨트롤러의 Firmware Commit이나 리셋이 펌웨어에 영향을 주지 않은(`FwPeerActs`) 단계에서 Firmware Commit을 `FwNeedsMaxTime` 상태로 완료하면, 컨트롤러는 실행 중인 이미지와 이미 걸려 있던 활성화 대기를 그대로 두어야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 리셋을 요구하는 다른 세 상태와 달리 호스트가 리셋으로 활성화하는 Firmware Commit을 다시 보내야 이미지가 적용된다
- **검증:** 시험: 1h/12h로 끝난 뒤 NVM Subsystem Reset을 해도 FR 필드가 이전 리비전이고 CA 001b나 010b로 다시 커밋한 뒤 리셋하면 새 리비전이다
- **출처:** X8.1-C

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'FwCommit' and cqe.status == 'FwNeedsMaxTime' and not FwPeerActs` | `FwRunsSame and stable(Fw.Pending) and stable(Fw.PendingSlot)` | 조건부 증명 |

### NVME-FWU-022 조건을 갖춘 저장된 이미지 활성화의 성공

**If** 새로 내려받은 이미지 없이 유효한 이미지가 있는 슬롯을 지정하여 리셋 없는 활성화를 요청받았고 그 이미지가 리셋을 요구하지 않고 UUID List의 항목을 다른 유효한 UUID로 바꾸지 않으며 적재에 성공하고 활성화 시간이 `IDC.MTFA`가 나타내는 시간을 넘지 않으며 다른 오류가 없으면, 컨트롤러는 명령을 `Success` 상태로 완료해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 이미지를 활성화할 수 있는데 오류로 끝내면 호스트가 이전 펌웨어로 되돌아갈 수 없다
- **검증:** 시험: 유효한 이미지를 저장한 슬롯 1을 다운로드 없이 CA 011b로 커밋하면 0h/00h로 끝나고 FR 필드가 슬롯 1의 리비전이다
- **출처:** S8.1-06, X8.1-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `FwActivatesNow and Fw.Downloads == 0 and cmd.FS != 0 and Fw.SlotImageValid and Fw.Needs == 'None' and not UuidSlotReused and not Fw.LoadFails and (IDC.MTFA == 0 or Fw.ActivateTime <= ms(100 * IDC.MTFA)) and cmd.OtherwiseOk` | `cqe.status`로 `Success` 보고 | 조건부 증명 |

### NVME-FWU-023 활성화 없는 리비전 변경 금지

**While** 이 컨트롤러에 리셋이 없고, 활성화를 기다리던 이미지에 필요한 리셋이 같은 NVM 서브시스템의 다른 컨트롤러에 일어나지도 않았으며, 이 컨트롤러와 다른 컨트롤러 가운데 어느 쪽도 이미지를 리셋 없이 활성화하는 데 성공하거나 활성화할 이미지를 읽어 들이는 데 실패하지 않은 동안, 컨트롤러는 실행 중인 이미지와 `Fw.ActiveRev`를 그대로 유지해야 한다

- **분류:** 데이터 · 필수 · EARS 상태
- **근거:** 호스트는 리비전이 바뀐 것을 보고 새 펌웨어가 실행되었다고 판단한다
- **검증:** 시험: 새 이미지를 내려받고 CA 000b로 커밋한 앞뒤로 읽은 FR 필드가 같다
- **출처:** X5.15.2.2-I

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not AnyReset and not Fw.ActivatesNew and not Fw.PeerActivates and not Fw.PeerApplies and not Fw.PeerLoadFails and not FwLoadFailed` | `FwRunsSame and stable(Fw.ActiveRev)` | 증명됨 |

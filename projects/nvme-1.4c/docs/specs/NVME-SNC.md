<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# NVME-SNC Sanitize 명령

Sanitize 명령을 받아들이거나 거부하는 조건과 작업을 시작할 때의 동작을 정합니다 (5.24절). 작업의 진행과 완료는 8.15절의 요구사항이 정합니다.

상태: active · 요구사항 25개 · 계약이 있는 요구사항 25개

## 요구사항

### NVME-SNC-001 새 작업 시작 때의 이전 완료 이벤트 해제

**When** NVM 서브시스템에서 Sanitize 작업이 시작되면, 컨트롤러는 해제되지 않은 Sanitize 완료 비동기 이벤트를 해제해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 이전 작업의 완료 이벤트가 남아 있으면 호스트가 새 작업이 끝난 것으로 오해한다
- **검증:** 시험: 첫 작업의 완료 이벤트를 로그로 해제하지 않은 채 두 번째 작업을 시작하고 AER을 보내면 작업이 끝날 때까지 81h 로그를 가리키는 이벤트가 오지 않는다. 명령을 받지 않은 다른 컨트롤러에서도 같다
- **출처:** S5.24-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SanBegins` | `not San.EventOutstanding` | 조건부 증명 |

### NVME-SNC-003 작업 중 허용되지 않은 명령의 중단

**While** NVM 서브시스템에 Sanitize 작업이 진행 중인 동안, **If** 처리 중이거나 새로 제출된 명령이 Figure 486이 허용하는 명령도 Flush도 아니면, 컨트롤러는 그 명령을 `SanitizeInProgress` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 지우는 중에 데이터를 쓰거나 읽으면 작업의 결과를 보장할 수 없다
- **검증:** 시험: 작업 중에 서브시스템의 모든 컨트롤러에서 Read와 Write와 Format NVM과 로그 07h 읽기가 0h/1Dh로 끝난다. 시작 전에 제출해 아직 처리 중이던 Read도 성공하지 못했으면 0h/1Dh로 끝난다. Identify와 로그 81h 읽기는 0h/1Dh로 끝나지 않는다
- **출처:** S5.24-01, S5.24-03, S8.15.1-01, S8.15-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op != 'None' and cmd.op != 'Flush' and not SanitizeAllows and pre(San.State) == 'InProgress'` | `cqe.status`로 `SanitizeInProgress` 보고 | 조건부 증명 |

### NVME-SNC-005 작업 시작 때의 스트림 식별자 해제

**When** NVM 서브시스템에서 Sanitize 작업이 시작되면, 컨트롤러는 열려 있는 모든 스트림의 식별자를 해제해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 스트림이 묶어 둔 데이터가 모두 없어진다
- **검증:** 시험: 스트림 3개를 연 네임스페이스에서 Sanitize를 시작한 뒤 Streams Get Status가 보고하는 열린 스트림의 수가 0이다
- **출처:** S5.24-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SanBegins` | `San.OpenStreams == 0` | 조건부 증명 |

### NVME-SNC-006 작업 중 자율 전력 상태 전환 중지

**While** NVM 서브시스템에 Sanitize 작업이 진행 중인 동안, 컨트롤러는 자율 전력 상태 전환을 멈추는 것이 권고된다

- **분류:** 기능 · 권고 · EARS 상태
- **근거:** 백그라운드에서 지우는 동안 쓰는 전력은 비동작 전력 상태의 한도를 넘을 수 있다
- **검증:** 시험: 유휴 시간 기준을 100ms로 두고 Sanitize를 하는 동안 I/O 없이 10초를 기다려도 Power Management 기능의 현재 전력 상태가 바뀌지 않는다
- **출처:** S5.24-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(San.State) == 'InProgress' and San.State == 'InProgress'` | `not APST.AutoSwitch` | 조건부 증명 |

### NVME-SNC-007 실패하지 않은 상태의 Exit Failure Mode

**While** 진행 중인 Sanitize 작업이 없고 가장 최근의 Sanitize 작업이 실패하지 않은(작업을 한 적이 없는 경우도 듦) 상태에서, **When** Exit Failure Mode 동작의 Sanitize 명령을 받으면, 컨트롤러는 다른 동작을 하지 않고 명령을 `Success` 상태로 완료해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 호스트가 실패 여부를 먼저 확인하지 않고도 복구 명령을 보낼 수 있다
- **검증:** 시험: 작업을 한 적이 없는 장치와 작업이 성공한 장치에서 SANACT가 001b인 명령이 0h/00h로 끝나고 로그 81h의 SSTAT와 저장된 데이터가 그대로이다
- **출처:** S5.24-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'Sanitize' and cmd.SANACT == 'ExitFailure' and pre(San.State) != 'InProgress' and not San.LastFailed` | `cqe.status`로 `Success` 보고 | 조건부 증명 |
| C2 | `cmd.op == 'Sanitize' and cmd.SANACT == 'ExitFailure' and pre(San.State) != 'InProgress' and not San.LastFailed` | `San.State == 'Idle' and not LOG.San_ByCmd and not San.DataByCmd` | 조건부 증명 |

### NVME-SNC-008 실패 뒤 허용되지 않은 명령의 중단

**While** 가장 최근의 Sanitize 작업이 실패했고 새 작업의 시작이나 복구가 없는 동안, **If** 제출된 명령이 Sanitize도 아니고 Figure 486이 허용하는 명령도 아니면, 컨트롤러는 그 명령을 `SanitizeFailed` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 일부만 지워진 매체의 데이터가 호스트에 노출되면 안 된다
- **검증:** 시험: 작업이 실패한 뒤 모든 컨트롤러에서 Read와 Write와 Flush와 Format NVM이 0h/1Ch로 끝나고 Identify는 0h/1Ch로 끝나지 않는다. 새 작업이 성공하거나 허용된 Exit Failure Mode가 성공하면 Read가 다시 처리된다
- **출처:** S5.24-04, S8.15.1-02, S8.15-12

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op != 'None' and cmd.op != 'Sanitize' and not SanitizeAllows and SanHasFailed` | `cqe.status`로 `SanitizeFailed` 보고 | 조건부 증명 |

### NVME-SNC-009 작업 중과 실패 뒤의 PMR 활성화 차단

**While** Sanitize 작업이 진행 중이거나 실패한 뒤 복구되지 않은 상태에서, 컨트롤러는 준비되지 않은 PMR의 `PMRSTS.NRDY`를 `PMRCTL.EN`의 값과 관계없이 1로 유지해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** PMR도 지울 대상이므로 작업 도중에 새 데이터가 들어오면 안 된다
- **검증:** 시험: 작업 중에 PMRCTL.EN을 1로 쓰고 PMRTO의 두 배를 기다려도 NRDY가 1이다. 작업이 성공하면 NRDY가 0이 된다
- **출처:** S5.24-03, S5.24-04, S8.15.1-01, S8.15.1-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.PMR and pre(PMRSTS.NRDY) and pre(San.State) != 'Idle'` | `PMRSTS.NRDY` | 조건부 증명 |

### NVME-SNC-010 제한 모드 실패 뒤의 복구 명령 제한

**While** 제한 완료 모드로 시작한 Sanitize 작업이 실패한 뒤 새 작업이 시작되지 않은 상태에서, **If** Exit Failure Mode 동작이나 비제한 완료 모드 작업을 요청하는 Sanitize 명령을 받으면, 컨트롤러는 명령을 `SanitizeFailed` 상태로 중단해야 한다

- **분류:** 안전 · 필수 · EARS 복합
- **근거:** 제한 모드는 지우기가 성공하기 전에는 매체를 다시 쓸 수 없게 하려고 고른 방식이다
- **검증:** 시험: AUSE가 0인 작업이 실패한 뒤 SANACT가 001b인 명령과 AUSE가 1이고 SANACT가 010b인 명령이 0h/1Ch로 끝난다. AUSE가 0이고 지원하는 동작인 명령은 새 작업을 시작한다
- **출처:** S5.24-05, S8.15.1-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'Sanitize' and cmd.SANACT == 'ExitFailure' and pre(San.State) == 'FailedRestricted'` | `cqe.status`로 `SanitizeFailed` 보고 | 조건부 증명 |
| C2 | `cmd.op == 'Sanitize' and StartsKind and cmd.AUSE and pre(San.State) == 'FailedRestricted'` | `cqe.status`로 `SanitizeFailed` 보고 | 조건부 증명 |

### NVME-SNC-011 지원하지 않는 Sanitize 방식의 거부

**If** Sanitize 명령이 `IDC.SANICAP_Block`이나 `IDC.SANICAP_Overwrite`나 `IDC.SANICAP_Crypto`가 지원하지 않는다고 알린 방식을 요청하면, 컨트롤러는 명령을 `InvalidField` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 다른 방식으로 대신 지우면 호스트가 요구한 보안 수준을 만족하지 못할 수 있다
- **검증:** 시험: SANICAP 비트가 0인 방식마다 해당하는 SANACT 값(010b와 011b와 100b)의 명령이 0h/02h로 끝나고 작업이 시작되지 않는다
- **출처:** S5.24-06

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'Sanitize' and cmd.SANACT == 'BlockErase' and not IDC.SANICAP_Block` | `cqe.status`로 `InvalidField` 보고 | 조건부 증명 |
| C2 | `cmd.op == 'Sanitize' and cmd.SANACT == 'Overwrite' and not IDC.SANICAP_Overwrite` | `cqe.status`로 `InvalidField` 보고 | 조건부 증명 |
| C3 | `cmd.op == 'Sanitize' and cmd.SANACT == 'CryptoErase' and not IDC.SANICAP_Crypto` | `cqe.status`로 `InvalidField` 보고 | 조건부 증명 |

### NVME-SNC-012 PMR이 활성화된 동안의 Sanitize 거부

**While** NVM 서브시스템의 컨트롤러 하나 이상에서 PMR이 활성화된 동안, **If** Sanitize 명령을 받으면, 컨트롤러는 작업을 시작하지 않고 명령을 `SanitizePmrEnabled` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** PMR에는 메모리 쓰기로 데이터가 들어오므로 활성화된 채로는 모두 지웠음을 보장할 수 없다
- **검증:** 시험: 한 컨트롤러의 PMRCTL.EN을 1로 하면 다른 컨트롤러에 보낸 Sanitize도 1h/23h로 끝나고 로그 81h가 바뀌지 않는다
- **출처:** S5.24-07, S5.24-08, S5.24.1-07

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'Sanitize' and PmrOnAny` | `cqe.status`로 `SanitizePmrEnabled` 보고 | 조건부 증명 |
| C2 | `cmd.op == 'Sanitize' and PmrOnAny` | `not SanStarts` | 조건부 증명 |

### NVME-SNC-013 펌웨어 활성화 대기 중의 Sanitize 거부

**While** 커밋된 펌웨어 이미지의 활성화가 리셋을 기다리는 동안, **If** Sanitize 명령을 받으면, 컨트롤러는 작업을 시작하지 않고 명령을 오류 상태로 완료해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 작업 도중의 리셋으로 펌웨어가 바뀌면 새 펌웨어가 작업을 이어 갈 수 없을 수 있다
- **검증:** 시험: 리셋이 필요한 Firmware Commit 뒤에 보낸 Sanitize가 0h/00h가 아닌 상태로 완료되고 작업이 시작되지 않으며 리셋한 뒤에는 시작된다
- **출처:** S5.24-09, S5.24.1-03, S5.24.1-04, S5.24.1-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'Sanitize' and pre(Fw.Pending) != 'None'` | `cqe.status not in {'None','Success'} and not SanStarts` | 조건부 증명 |

### NVME-SNC-014 기다리는 리셋을 알리는 Sanitize 거부 상태

**While** 커밋된 펌웨어 이미지의 활성화가 리셋을 기다리는 동안, **If** Sanitize 명령을 받으면, 컨트롤러는 기다리는 리셋이 Conventional Reset이면 `FwNeedsConvReset`으로 NVM Subsystem Reset이면 `FwNeedsSubsysReset`으로 그 밖의 Controller Level Reset이면 `FwNeedsCtrlReset`으로 명령을 중단하는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 복합
- **근거:** 호스트가 어떤 리셋을 해야 작업을 시작할 수 있는지 알 수 있다
- **검증:** 시험: Firmware Commit이 1h/0Bh와 1h/10h와 1h/11h로 끝난 뒤에 보낸 Sanitize가 각각 같은 상태로 끝난다. 다음 리셋에 활성화하도록 한 Firmware Commit이 0h/00h로 끝난 뒤에는 1h/11h로 끝난다
- **출처:** S5.24-10, S5.24-11, S5.24.1-03, S5.24.1-04, S5.24.1-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'Sanitize' and pre(Fw.Pending) == 'Conventional'` | `cqe.status`로 `FwNeedsConvReset` 보고 | 조건부 증명 |
| C2 | `cmd.op == 'Sanitize' and pre(Fw.Pending) == 'Subsystem'` | `cqe.status`로 `FwNeedsSubsysReset` 보고 | 조건부 증명 |
| C3 | `cmd.op == 'Sanitize' and pre(Fw.Pending) == 'CtrlReset'` | `cqe.status`로 `FwNeedsCtrlReset` 보고 | 조건부 증명 |

### NVME-SNC-016 작업 중의 새 펌웨어 활성화 금지

**While** Sanitize 작업이 진행 중인 동안, 컨트롤러는 새 펌웨어 이미지의 실행을 시작하지 않아야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 작업의 진행 상태를 새 펌웨어가 해석하지 못하면 지우기가 끝나지 않는다
- **검증:** 시험: 작업 중에 보낸 Firmware Commit이 0h/1Dh로 끝나고 작업 중에 Controller Level Reset을 해도 로그 03h의 활성 슬롯이 바뀌지 않는다
- **출처:** S5.24-12

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(San.State) == 'InProgress'` | `not Fw.ActivatesNew` | 조건부 증명 |

### NVME-SNC-017 CMB에 있는 Admin 큐의 Sanitize 거부

**Where** CMB에 있는 Admin 큐에서 Sanitize를 지원하지 않는 구성이면, **If** Admin 제출 큐나 Admin 완료 큐가 CMB에 있을 때 Sanitize 명령을 받으면, 컨트롤러는 명령을 `NotSupportedInCmb` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 작업이 CMB의 내용을 바꾸므로 그 안의 큐가 손상될 수 있다
- **검증:** 시험: 이런 장치에서 ASQ만 CMB에 둔 경우와 ACQ만 CMB에 둔 경우 모두 Sanitize가 0h/1Fh로 끝나고 두 큐를 호스트 메모리에 두면 이 이유로 끝나지 않는다
- **출처:** S5.24-13

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'Sanitize' and AdminQ.InCmb and not Impl.SanitizeInCmb` | `cqe.status`로 `NotSupportedInCmb` 보고 | 조건부 증명 |

### NVME-SNC-018 작업을 시작한 명령의 완료 상태

**When** Sanitize 명령이 작업을 시작하면, 컨트롤러는 그 명령을 `Success` 상태로 완료해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 시작된 작업은 멈출 수 없으므로 호스트가 시작 여부를 완료 상태만으로 알아야 한다
- **검증:** 시험: Sanitize 명령을 100번 보내 로그 81h가 진행 중으로 바뀐 명령은 모두 0h/00h로 끝난다
- **출처:** S5.24-14

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'Sanitize' and not Done` | `not SanStarts` | 조건부 증명 |

### NVME-SNC-019 실패한 Sanitize 명령의 무영향

**If** Sanitize 명령을 `Success`가 아닌 상태로 완료하면, 컨트롤러는 그 명령 때문에 작업을 시작하거나 Sanitize Status 로그를 바꾸거나 사용자 데이터를 바꾸는 일이 없어야 한다

- **분류:** 안전 · 필수 · EARS 이상 상황
- **근거:** 거부된 명령이 데이터를 지우면 호스트가 데이터를 되살릴 방법이 없다
- **검증:** 시험: 지원하지 않는 방식과 활성화된 PMR 때문에 거부된 Sanitize의 전후로 로그 81h와 전체 블록의 내용이 같다
- **출처:** S5.24-15, S8.15-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'Sanitize' and cqe.status not in {'None','Success'}` | `not SanStarts and not LOG.San_ByCmd and not San.DataByCmd` | 조건부 증명 |

### NVME-SNC-020 No-Deallocate 요청의 이행

**Where** `IDC.SANICAP_NDI`가 0인 경우, **When** No-Deallocate After Sanitize 비트를 1로 하여 시작한 작업이 성공하면, 컨트롤러는 그 결과로 할당 해제하는 논리 블록이 없게 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 호스트는 지운 결과를 매체에서 직접 읽어 확인하려고 이 비트를 쓴다
- **검증:** 시험: NDI가 0인 장치에서 비트 9를 1로 한 덮어쓰기가 끝난 뒤 Get Log Page와 읽기로 확인한 할당 해제 블록이 0개이다
- **출처:** S5.24-16

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SanSucceeds and San.ReqNDAS and not IDC.SANICAP_NDI` | `San.DeallocBlocks == 0` | 조건부 증명 |

### NVME-SNC-021 작업 성공 뒤의 할당 해제

**When** No-Deallocate After Sanitize 비트를 0으로 하여 시작했거나 `IDC.SANICAP_NDI`가 1인 컨트롤러에서 시작한 작업이 성공하면, 컨트롤러는 할당되어 있던 모든 논리 블록을 할당 해제하는 것이 권고된다

- **분류:** 기능 · 권고 · EARS 이벤트
- **근거:** 지운 블록을 할당 해제해야 이후의 쓰기 성능과 수명에 유리하다
- **검증:** 시험: 비트 9를 0으로 한 작업과 NDI가 1인 장치에서 비트 9를 1로 한 작업이 끝난 뒤 DULBE를 켜고 읽은 모든 블록이 2h/87h로 끝난다
- **출처:** S5.24-17

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SanSucceeds and (not San.ReqNDAS or IDC.SANICAP_NDI)` | `San.DeallocBlocks == San.MappedBlocks` | 조건부 증명 |

### NVME-SNC-022 Exit Failure Mode에서 무시하는 비트

**When** Exit Failure Mode 동작의 Sanitize 명령을 받으면, 컨트롤러는 No-Deallocate After Sanitize 비트와 Allow Unrestricted Sanitize Exit 비트를 무시해야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** 두 비트는 새 작업의 속성이므로 복구 동작에는 뜻이 없다
- **검증:** 시험: 같은 상태에서 비트 9와 비트 3의 네 조합으로 보낸 SANACT 001b 명령의 완료 상태와 결과가 모두 같다
- **출처:** S5.24-18, S5.24-23

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'Sanitize' and cmd.SANACT == 'ExitFailure'` | `not San.UsesNDAS and not San.UsesAUSE` | 증명됨 |

### NVME-SNC-023 덮어쓰기가 아닐 때 무시하는 필드

**When** 덮어쓰기가 아닌 동작의 Sanitize 명령을 받으면, 컨트롤러는 Overwrite Invert Pattern Between Passes 비트와 Overwrite Pass Count 필드와 Overwrite Pattern 필드를 무시해야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** 패턴을 쓰지 않는 방식에는 패스와 반전과 패턴이 없다
- **검증:** 시험: SANACT가 010b와 100b와 001b인 명령에서 CDW10의 비트 8과 비트 7:4와 CDW11을 바꾸어도 완료 상태와 결과가 같다
- **출처:** S5.24-21, S5.24-22, X5.24-F

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'Sanitize' and cmd.SANACT != 'Overwrite'` | `not San.UsesOIPBP and not San.UsesOWPASS and not San.UsesOVRPAT` | 증명됨 |

### NVME-SNC-024 덮어쓰기 패스 사이의 패턴 반전

**When** Overwrite Invert Pattern Between Passes 비트를 1로 하여 시작한 작업에서 두 번째 이후의 패스를 수행하면, 컨트롤러는 바로 앞 패스에서 쓴 패턴의 모든 비트를 뒤집은 패턴을 써야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 비트마다 0과 1을 번갈아 써야 이전 값의 흔적이 더 지워진다
- **검증:** 분석: 비트 8이 1이고 패스가 4회인 작업에서 매체에 쓰는 패턴을 추적하면 이웃한 두 패스의 XOR이 항상 FFFFFFFFh이다
- **출처:** S5.24-19

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `San.PassNo >= 2 and San.ReqOIPBP` | `San.PassPattern == 0xFFFFFFFF - San.PrevPattern` | 증명됨 |

### NVME-SNC-025 패턴을 반전하지 않는 덮어쓰기

**When** Overwrite Invert Pattern Between Passes 비트를 0으로 하여 시작한 작업에서 두 번째 이후의 패스를 수행하면, 컨트롤러는 바로 앞 패스에서 쓴 것과 같은 패턴을 써야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 호스트는 작업이 끝난 매체에서 지정한 패턴을 읽어 결과를 확인한다
- **검증:** 분석: 비트 8이 0이고 패스가 4회인 작업에서 매체에 쓰는 패턴이 네 번 모두 명령의 Overwrite Pattern과 같다
- **출처:** S5.24-20

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `San.PassNo >= 2 and not San.ReqOIPBP` | `San.PassPattern == San.PrevPattern` | 증명됨 |

### NVME-SNC-026 쓰기 보호된 네임스페이스가 있을 때의 Sanitize 거부

**If** NVM 서브시스템에 쓰기 보호된 네임스페이스가 있어 Sanitize 명령을 실행하면 그 매체가 바뀌게 되는 경우, 컨트롤러는 명령을 `NsWriteProtected` 상태로 중단해야 한다

- **분류:** 안전 · 필수 · EARS 이상 상황
- **근거:** 쓰기 보호는 모든 명령의 변경으로부터 데이터를 지켜야 한다
- **검증:** 시험: 네임스페이스 2개 중 하나를 쓰기 보호하고 보낸 Sanitize가 0h/20h로 끝나고 두 네임스페이스의 데이터가 그대로이다
- **출처:** S5.24.1-06

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'Sanitize' and StartsKind and cmd.HitsOtherWp` | `cqe.status`로 `NsWriteProtected` 보고 | 조건부 증명 |

### NVME-SNC-027 덮어쓰기 패스의 수

**When** 덮어쓰기 방식의 Sanitize 작업이 성공으로 끝나면, 컨트롤러는 매체 전체를 덮어쓴 횟수를 명령의 Overwrite Pass Count가 0h이면 16회로 하고 그렇지 않으면 그 값과 같게 해야 한다

- **분류:** 보안 · 필수 · EARS 이벤트
- **근거:** 호스트는 보안 정책이 정한 횟수를 이 필드로 요구한다
- **검증:** 시험: OWPASS가 1h와 3h와 0h인 덮어쓰기 작업에서 로그 81h의 SSTAT 비트 7:3이 보고하는 완료 패스 수가 끝났을 때 각각 1과 3과 16이다
- **출처:** X5.24-G

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SanSucceeds and San.IsOverwrite and San.ReqOWPASS > 0` | `San.PassesDone == San.ReqOWPASS` | 조건부 증명 |
| C2 | `SanSucceeds and San.IsOverwrite and San.ReqOWPASS == 0` | `San.PassesDone == 16` | 조건부 증명 |

### NVME-SNC-028 작업 중의 활성화 대기 이미지 금지

**While** Sanitize 작업이 진행 중인 동안, 컨트롤러는 리셋 때 활성화하기로 한 펌웨어 이미지를 두지 않아야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 작업 중의 리셋이 새 펌웨어를 실행하면 작업의 진행 상태를 잃을 수 있다
- **검증:** 시험: Sanitize를 시작한 뒤 CA 001b인 Firmware Commit을 보내면 0h/1Dh로 끝나고 이어서 Controller Reset을 해도 로그 03h의 다음 리셋 활성 슬롯이 0이다
- **출처:** S5.24-12

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `San.State == 'InProgress'` | `Fw.Pending == 'None'` | 조건부 증명 |

<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# NVME-FEA Set Features 공통 규칙과 기능 01h~0Ch

Set Features 명령의 공통 규칙(현재 값, 저장 값, 기본값)과 중재에서 자율 전력 상태 전환까지의 기능을 정합니다 (5.21, 5.21.1.1~5.21.1.12, 5.21.2).

상태: active · 요구사항 77개 · 계약이 있는 요구사항 76개

## 요구사항

### NVME-FEA-001 Set Features 데이터 버퍼의 PRP List 금지

**When** PRP를 사용하는 Set Features를 제출하면, 호스트는 데이터 포인터가 PRP List를 가리키지 않게 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** 데이터 버퍼는 페이지 경계를 한 번까지만 넘을 수 있어 PRP 항목 두 개로 표현된다
- **검증:** 시험: 페이지 중간에서 시작하는 4096바이트 버퍼로 LBA Range Type을 설정할 때 PRP Entry 2가 목록이 아니라 둘째 페이지를 직접 가리킨다
- **출처:** S5.21-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SetF and cmd.PSDT == 'PRP'` | `not Prp2IsList` | 조건부 증명 |

### NVME-FEA-002 Save 비트에 따른 값 저장

**Where** `IDC.ONCS_Save`가 1인 경우, **When** `cmd.SV`가 1인 Set Features가 성공하면, 컨트롤러는 명령의 대상(`FvTargeted`)인 기능의 저장 값 `FV.Saved`를 명령이 지정한 값으로 기록하고, 컨트롤러가 요청 값을 조정하는 기능(`FvAdjusted`)이면 조정한 현재 값으로 기록해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 저장 값은 전원 상태가 바뀌거나 리셋이 일어난 뒤에 다시 적용할 값이다
- **검증:** 시험: 저장 가능한 기능마다 SV를 1로 두고 기본값과 다른 값을 설정한 뒤 Select가 010b인 Get Features로 읽으면 그 값이다
- **출처:** S5.21-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.ONCS_Save and SetFDone and cmd.FID == FV.FID and cmd.SV and FvTargeted and not FvAdjusted` | `FV.Saved == SF.Value` | 조건부 증명 |
| C2 | `IDC.ONCS_Save and SetFDone and cmd.FID == FV.FID and cmd.SV and FvTargeted and FvAdjusted` | `FV.Saved == FV.Current` | 조건부 증명 |

### NVME-FEA-003 저장 값의 리셋 이후 적용

**Where** 저장할 수 있고 Fabrics의 Connect 명령이 값을 정하는 기능(`FvByConnect`)이 아닌 경우, **When** Controller Level Reset이 일어나면, 컨트롤러는 기능의 현재 값 `FV.Current`를 저장 값 `FV.Saved`로 바꾸어야 한다

- **분류:** 신뢰성 · 필수 · EARS 복합
- **근거:** 저장한 설정은 모든 전원 상태와 리셋을 넘어 유지된다. 저장한 적이 없으면 저장 값은 기본값과 같다
- **검증:** 시험: 값 A를 저장하고 값 B를 저장 없이 설정한 뒤 Controller Reset과 전원 주기를 각각 거치면 현재 값이 A이다
- **출처:** S5.21-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AnyReset and FV.Saveable and not FvByConnect` | `FV.Current == pre(FV.Saved)` | 조건부 증명 |

### NVME-FEA-004 저장할 수 없는 기능의 저장 요청 거부

**If** 저장할 수 없는 기능에 `cmd.SV`가 1인 Set Features를 받으면, 컨트롤러는 명령을 `FidNotSaveable` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 성공으로 끝내면 호스트는 리셋 뒤에도 값이 유지된다고 잘못 믿는다
- **검증:** 시험: Get Features의 지원 능력에서 비트 0이 0인 모든 기능에 SV를 1로 두고 설정하면 1h/0Dh로 끝나고 현재 값은 그대로이다
- **출처:** S5.21-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SetF and cmd.FID == FV.FID and cmd.SV and not FV.Saveable` | `cqe.status`로 `FidNotSaveable` 보고 | 조건부 증명 |

### NVME-FEA-005 유지되지 않는 기능의 리셋 값

**Where** 저장할 수 없고 리셋을 넘어 유지되지도 않으며 리셋 뒤의 값을 따로 정한 기능(`FvResetByRule`)도 Fabrics의 Connect 명령이 값을 정하는 기능(`FvByConnect`)도 아닌 경우, **When** Controller Level Reset이 일어나면, 컨트롤러는 기능의 현재 값 `FV.Current`를 기본값 `FV.Default`로 되돌려야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 호스트가 리셋 뒤의 설정을 예측할 수 있어야 한다
- **검증:** 시험: Figure 275와 Figure 276에서 유지 여부가 No인 기능에 기본값과 다른 값을 설정하고 리셋하면 Select가 000b와 001b인 Get Features의 결과가 같다
- **출처:** S5.21.1-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AnyReset and not FV.Saveable and not FvPersists and not FvResetByRule and not FvByConnect` | `FV.Current == FV.Default` | 조건부 증명 |

### NVME-FEA-006 저장 없이 유지되는 기능의 값

**Where** 저장할 수 없지만 유지되는 기능(`LbaRange`, `HCTM`, `RRL`, `SanitizeConfig`, `SwProgress`, `ResvPersist`)의 경우, **When** Controller Level Reset이 일어나면, 컨트롤러는 기능의 현재 값 `FV.Current`를 리셋 직전과 같게 유지해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** Figure 275와 Figure 276은 이 기능들의 현재 설정이 전원 주기와 리셋을 넘어 유지된다고 표시한다
- **검증:** 시험: 여섯 기능마다 값을 설정하고 Controller Reset과 전원 주기를 각각 거친 뒤 읽은 현재 값이 설정한 값과 같다
- **출처:** X5.21.1-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AnyReset and not FV.Saveable and FvPersists` | `stable(FV.Current)` | 조건부 증명 |

### NVME-FEA-007 완료 게시 전의 설정 적용

**When** 컨트롤러가 요청 값을 조정하는 기능(`FvAdjusted`)이 아닌 기능의 Set Features를 성공으로 완료하면, 컨트롤러는 완료 큐 항목을 게시하는 시점까지 명령이 지정한 대상(컨트롤러의 기능이면 컨트롤러, 네임스페이스의 기능이면 `cmd.NSID`의 네임스페이스)의 현재 값 `FV.Current`를 명령이 지정한 값으로 바꾸어 두어야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 호스트는 완료를 확인하자마자 새 설정에 의존하는 명령을 제출한다.
- **검증:** 시험: 바꿀 수 있는 기능마다 설정 완료 직후에 읽은 현재 값이 설정한 값과 같다
- **출처:** S5.21.2-01, S7.8-01, S7.8-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SetFDone and cmd.FID == FV.FID and not FvAdjusted and (not FV.NsScope or cmd.NSID == FV.NSID)` | `FV.Current == SF.Value` | 조건부 증명 |

### NVME-FEA-008 완료 이후 제출된 명령의 새 설정 사용

**When** Set Features가 성공한 뒤에 제출된 명령을 처리하면, 컨트롤러는 그 기능의 현재 값 `FV.Current`를 적용해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 이미 제출되어 있던 명령에는 새 설정이 적용되지 않을 수도 있지만 완료 뒤에 제출한 명령은 새 설정으로 처리된다
- **검증:** 시험: 완료를 확인하고 제출한 첫 명령부터 새 설정이 적용된다. 예를 들어 DULBE를 켠 직후의 할당 해제 블록 읽기가 2h/87h로 끝난다
- **출처:** S5.21.1-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op != 'None' and cmd.AfterSet` | `FV.Used == pre(FV.Current)` | 증명됨 |

### NVME-FEA-009 설정 변경 전의 명령 완료 대기

**While** 새 기능 값을 이후의 모든 명령에 빠짐없이 적용하려는 상태에서, **If** 완료되지 않은 다른 명령이 있으면, 호스트는 Set Features를 제출하지 않고 완료를 기다리는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 복합
- **근거:** 값이 바뀔 때 처리 중인 명령에는 이전 값과 새 값 중 어느 것이 적용될지 정해져 있지 않다
- **검증:** 시험: 드라이버가 설정을 바꿀 때 먼저 제출한 모든 명령의 완료가 Set Features 제출보다 앞선다
- **출처:** S5.21.1-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Host.WantsNewForAll and Host.OthersOutstanding > 0` | `not SetF` | 증명됨 |

### NVME-FEA-010 바꿀 수 없는 기능의 변경 거부

**If** 바꿀 수 없는 기능에 현재 값과 다른 값을 지정한 Set Features를 받으면, 컨트롤러는 명령을 `FeatNotChangeable` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 호스트가 설정이 적용되지 않았음을 알아야 한다
- **검증:** 시험: 지원 능력의 비트 2가 0인 기능에 다른 값을 설정하면 1h/0Eh로 끝나고 현재 값이 그대로이다
- **출처:** S5.21.1-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SetF and cmd.FID == FV.FID and not FV.Changeable and SF.Value != pre(FV.Current)` | `cqe.status`로 `FeatNotChangeable` 보고 | 조건부 증명 |

### NVME-FEA-011 바꿀 수 없는 기능에 같은 값을 쓰는 명령의 처리

**If** 바꿀 수 없는 기능에 현재 값과 같은 값을 지정한 Set Features를 받으면, 컨트롤러는 명령을 성공으로 완료하거나 `FeatNotChangeable` 상태로 중단할 수 있다

- **분류:** 기능 · 허용 · EARS 이상 상황
- **근거:** 값이 바뀌지 않으므로 두 응답 모두 컨트롤러의 상태를 바르게 나타낸다
- **검증:** 시험: 현재 값을 그대로 설정한 명령의 상태가 0h/00h와 1h/0Eh 가운데 하나이다
- **출처:** S5.21.1-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SetF and cmd.FID == FV.FID and not FV.Changeable and SF.Value == pre(FV.Current)` | `Done` 허용 | 증명됨 |
| C2 | `SetF and cmd.FID == FV.FID and not FV.Changeable and SF.Value == pre(FV.Current)` | `cqe.status == 'FeatNotChangeable'` 허용 | 증명됨 |

### NVME-FEA-012 기능 01h~0Ch의 속성별 설정 적용

**When** 중재(AB, LPW, MPW, HPW), LBA 범위 종류(NUM), 오류 복구(DULBE, TLER), 휘발성 쓰기 캐시(WCE), 인터럽트 병합(TIME, THR), 인터럽트 벡터 구성(IV가 고른 벡터의 CD), 쓰기 원자성(DN), 비동기 이벤트 구성(비트 8~14), 자율 전력 상태 전환(APSTE) 기능의 Set Features를 성공으로 완료하면, 컨트롤러는 괄호에 적은 각 속성의 현재 값(FEAT 신호)을 명령의 같은 속성 필드(SF 신호) 값으로 바꾸어야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 이 문서의 다른 요구사항이 속성별 현재 값에 따라 동작을 정한다
- **검증:** 시험: 각 기능의 모든 필드에 최솟값과 최댓값을 설정하고 완료 직후 Get Features로 읽은 DW0의 필드가 설정한 값과 같다
- **출처:** S5.21.1-03, S5.21.2-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SetFDone and cmd.FID == 'Arbitration'` | `FEAT.Arbitration_AB == SF.AB and FEAT.Arbitration_LPW == SF.LPW and FEAT.Arbitration_MPW == SF.MPW and FEAT.Arbitration_HPW == SF.HPW` | 증명됨 |
| C2 | `SetFDone and cmd.FID == 'LbaRange'` | `FEAT.LbaRange_NUM == SF.NUM` | 증명됨 |
| C3 | `SetFDone and cmd.FID == 'ErrorRecovery'` | `FEAT.ErrorRecovery_DULBE == SF.DULBE and FEAT.ErrorRecovery_TLER == SF.TLER` | 증명됨 |
| C4 | `SetFDone and cmd.FID == 'VWC'` | `FEAT.VWC_WCE == SF.WCE` | 조건부 증명 |
| C5 | `SetFDone and cmd.FID == 'IntCoalescing'` | `FEAT.IntCoalescing_TIME == SF.TIME and FEAT.IntCoalescing_THR == SF.THR` | 증명됨 |
| C6 | `SetFDone and cmd.FID == 'IntVectorCfg' and SF.IV == Int.Vector` | `FEAT.IntVectorCfg_CD == SF.CD` | 증명됨 |
| C7 | `SetFDone and cmd.FID == 'WriteAtomicity'` | `FEAT.WriteAtomicity_DN == SF.DN` | 증명됨 |
| C8 | `SetFDone and cmd.FID == 'AsyncEventCfg'` | `FEAT.AsyncEventCfg_EnduranceEvent == SF.AE_EnduranceEvent and FEAT.AsyncEventCfg_LbaStatusAlert == SF.AE_LbaStatusAlert and FEAT.AsyncEventCfg_PredLatEvent == SF.AE_PredLatEvent and FEAT.AsyncEventCfg_AnaChange == SF.AE_AnaChange` | 증명됨 |
| C9 | `SetFDone and cmd.FID == 'AsyncEventCfg'` | `FEAT.AsyncEventCfg_TelemetryChanged == SF.AE_TelemetryChanged and FEAT.AsyncEventCfg_FwActivationStarting == SF.AE_FwActivationStarting and FEAT.AsyncEventCfg_NsAttrChanged == SF.AE_NsAttrChanged` | 증명됨 |
| C10 | `SetFDone and cmd.FID == 'APST'` | `FEAT.APST_APSTE == SF.APSTE` | 증명됨 |

### NVME-FEA-013 온도 임계값의 설정 적용

**When** Temperature Threshold 기능의 Set Features를 성공으로 완료하면, 컨트롤러는 `SF.TMPSEL`과 `SF.THSEL`이 고른 온도와 종류의 임계값을 `SF.TMPTH`로 바꾸어야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 온도마다 과열과 저온 임계값이 따로 있으므로 고르지 않은 임계값은 그대로 남아야 한다
- **검증:** 시험: TMPSEL 0h와 1h~8h와 Fh 그리고 두 THSEL 값의 조합마다 고른 임계값만 바뀌고 Fh는 구현된 모든 센서를 바꾸되 Composite Temperature는 바꾸지 않는다
- **출처:** S5.21.1-03, S5.21.2-01, X5.21.1.4-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SetFDone and cmd.FID == 'TempThreshold' and SF.THSEL == 'Over' and SF.TMPSEL == 0` | `FEAT.TempThreshold_OverComposite == SF.TMPTH` | 증명됨 |
| C2 | `SetFDone and cmd.FID == 'TempThreshold' and SF.THSEL == 'Under' and SF.TMPSEL == 0` | `FEAT.TempThreshold_UnderComposite == SF.TMPTH` | 증명됨 |
| C3 | `SetFDone and cmd.FID == 'TempThreshold' and SF.THSEL == 'Over' and SelectsSensor and Temp.SensorPresent` | `FEAT.TempThreshold_OverSensor == SF.TMPTH` | 증명됨 |
| C4 | `SetFDone and cmd.FID == 'TempThreshold' and SF.THSEL == 'Under' and SelectsSensor and Temp.SensorPresent` | `FEAT.TempThreshold_UnderSensor == SF.TMPTH` | 증명됨 |

### NVME-FEA-014 중재와 온도와 오류 복구와 쓰기 기능의 속성별 리셋 값

**Where** 중재(AB, LPW, MPW, HPW), 온도 임계값(종합 온도의 과열과 저온), 오류 복구(DULBE, TLER), 휘발성 쓰기 캐시(WCE), 쓰기 원자성(DN) 기능의 값을 저장할 수 없는 경우, **When** Controller Level Reset이 일어나면, 컨트롤러는 괄호에 적은 각 속성의 현재 값(FEAT 신호)을 그 속성의 기본값으로 되돌려야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** Figure 275가 이 기능들의 현재 설정이 리셋을 넘어 유지되지 않는다고 표시한다. 저장할 수 있는 기능은 저장 값으로 돌아가며 NVME-FEA-003이 다룬다. 기본값을 규격이 정한 센서 임계값과 인터럽트와 비동기 이벤트와 자율 전환의 속성은 NVME-FEA-015~018이 다룬다
- **검증:** 시험: 각 속성에 기본값과 다른 값을 설정하고 네 종류의 Controller Level Reset을 각각 일으킨 뒤 읽으면 모두 기본값이다
- **출처:** S5.21.1-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AnyReset` | `FCAP.Arbitration_Saveable or (FEAT.Arbitration_AB == FDEF.Arbitration_AB and FEAT.Arbitration_LPW == FDEF.Arbitration_LPW and FEAT.Arbitration_MPW == FDEF.Arbitration_MPW and FEAT.Arbitration_HPW == FDEF.Arbitration_HPW)` | 증명됨 |
| C2 | `AnyReset` | `FCAP.TempThreshold_Saveable or (FEAT.TempThreshold_OverComposite == FDEF.TempThreshold_OverComposite and FEAT.TempThreshold_UnderComposite == FDEF.TempThreshold_UnderComposite)` | 증명됨 |
| C3 | `AnyReset` | `FCAP.ErrorRecovery_Saveable or (FEAT.ErrorRecovery_DULBE == FDEF.ErrorRecovery_DULBE and FEAT.ErrorRecovery_TLER == FDEF.ErrorRecovery_TLER)` | 증명됨 |
| C4 | `AnyReset` | `FCAP.VWC_Saveable or FEAT.VWC_WCE == FDEF.VWC_WCE` | 조건부 증명 |
| C5 | `AnyReset` | `FCAP.WriteAtomicity_Saveable or FEAT.WriteAtomicity_DN == FDEF.WriteAtomicity_DN` | 증명됨 |

### NVME-FEA-015 센서 온도 임계값의 리셋 값

**Where** 온도 임계값 기능의 값을 저장할 수 없는 경우, **When** Controller Level Reset이 일어나면, 컨트롤러는 구현된 각 온도 센서(`Temp.SensorPresent`가 1)의 과열 임계값을 FFFFh로 되돌리고 저온 임계값을 0h로 되돌려야 한다

- **분류:** 데이터 · 필수 · EARS 복합
- **근거:** 기본값에서는 센서 온도가 임계값 경고를 일으키지 않는다
- **검증:** 시험: 센서 1의 두 임계값을 300과 280으로 설정하고 리셋한 뒤 읽으면 FFFFh와 0h이다
- **출처:** X5.21.1.4-B, S5.21.1-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AnyReset and Temp.SensorPresent` | `FCAP.TempThreshold_Saveable or (FEAT.TempThreshold_OverSensor == 65535 and FEAT.TempThreshold_UnderSensor == 0)` | 증명됨 |

### NVME-FEA-016 인터럽트 병합 설정의 리셋 값

**Where** 인터럽트 병합 기능과 인터럽트 벡터 구성 기능의 값을 저장할 수 없는 경우, **When** Controller Level Reset이 일어나면, 컨트롤러는 병합 시간과 병합 항목 수를 0으로 되돌리고 벡터별 병합 끄기 비트를 0으로 되돌려야 한다

- **분류:** 데이터 · 필수 · EARS 복합
- **근거:** 병합 시간과 항목 수의 리셋 값은 0h이고 벡터별 병합은 켜져 있는 상태가 기본이다
- **검증:** 시험: TIME 10과 THR 20과 CD 1을 설정하고 리셋한 뒤 읽으면 세 값이 모두 0이다
- **출처:** X5.21.1.8-A, X5.21.1.9-A, S5.21.1-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AnyReset` | `FCAP.IntCoalescing_Saveable or (FEAT.IntCoalescing_TIME == 0 and FEAT.IntCoalescing_THR == 0)` | 증명됨 |
| C2 | `AnyReset` | `FCAP.IntVectorCfg_Saveable or not FEAT.IntVectorCfg_CD` | 증명됨 |

### NVME-FEA-017 비동기 이벤트 통지 비트의 리셋 값

**Where** 비동기 이벤트 구성 기능의 값을 저장할 수 없는 경우, **When** Controller Level Reset이 일어나면, 컨트롤러는 비동기 이벤트 구성 기능의 비트 8~14를 모두 0으로 되돌려야 한다

- **분류:** 데이터 · 필수 · EARS 복합
- **근거:** 새로 초기화한 호스트가 켜지 않은 이벤트를 받지 않게 한다
- **검증:** 시험: 비트 8~14를 모두 1로 설정하고 리셋한 뒤 읽으면 모두 0이다
- **출처:** S5.21.1-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AnyReset` | `FCAP.AsyncEventCfg_Saveable or not (FEAT.AsyncEventCfg_EnduranceEvent or FEAT.AsyncEventCfg_LbaStatusAlert or FEAT.AsyncEventCfg_PredLatEvent or FEAT.AsyncEventCfg_AnaChange or FEAT.AsyncEventCfg_TelemetryChanged or FEAT.AsyncEventCfg_FwActivationStarting or FEAT.AsyncEventCfg_NsAttrChanged)` | 증명됨 |

### NVME-FEA-018 자율 전력 상태 전환 사용 비트의 리셋 값

**Where** 자율 전력 상태 전환 기능의 값을 저장할 수 없는 경우, **When** Controller Level Reset이 일어나면, 컨트롤러는 `FEAT.APST_APSTE`를 기본값 `FDEF.APST_APSTE`로 되돌려야 한다

- **분류:** 데이터 · 필수 · EARS 복합
- **근거:** 자율 전환은 호스트가 켜기 전에는 꺼져 있는 것이 기본이다
- **검증:** 시험: APSTE를 1로 설정하고 리셋한 뒤 읽으면 0이고 유휴 상태를 오래 유지해도 전력 상태가 바뀌지 않는다
- **출처:** X5.21.1.12-A, S5.21.1-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AnyReset` | `FCAP.APST_Saveable or FEAT.APST_APSTE == FDEF.APST_APSTE` | 증명됨 |

### NVME-FEA-091 자율 전력 상태 전환의 기본값

컨트롤러는 자율 전력 상태 전환 기능의 APSTE 비트의 기본값을 0으로 두어야 한다

- **분류:** 데이터 · 필수 · EARS 상시
- **근거:** 호스트가 전환 표를 정하기 전에는 컨트롤러가 스스로 전력 상태를 바꾸지 않아야 한다
- **검증:** 시험: SEL 001b로 읽은 기능 0Ch의 기본값에서 Dword 0의 비트 0이 0이다
- **출처:** X5.21.1.12-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `not FDEF.APST_APSTE` | 증명됨 |

### NVME-FEA-019 요청한 전력 상태로의 전환

**When** Power Management 기능의 Set Features를 성공으로 완료하면, 컨트롤러는 명령이 요청한 전력 상태 `SF.PS`에 들어가 있어야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 호스트는 완료를 전환이 끝났다는 신호로 사용한다
- **검증:** 시험: 지원하는 모든 전력 상태로 차례로 전환하고 완료 직후 Get Features로 읽은 PS가 요청한 번호와 같다
- **출처:** S5.21.1.2-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SetsPower and Done` | `FEAT.PowerMgmt_PS == SF.PS and PWR.NonOp == SF.PS_NonOp` | 조건부 증명 |

### NVME-FEA-020 요청하는 전력 상태의 범위

**When** Power Management 기능의 Set Features를 제출하면, 호스트는 `SF.PS`를 `IDC.NPSS` 이하의 번호로 지정해야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** NPSS는 0부터 세는 값이므로 지원하는 가장 큰 번호와 같다
- **검증:** 시험: NPSS가 4인 장치에서 드라이버가 요청하는 PS가 항상 0~4이다
- **출처:** S5.21.1.2-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SetsPower` | `SF.PS <= IDC.NPSS` | 조건부 증명 |

### NVME-FEA-021 지원하지 않는 전력 상태 요청의 중단

**If** 지원하지 않는 전력 상태를 요청하는 Set Features를 받으면, 컨트롤러는 명령을 성공이 아닌 상태로 끝내야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 존재하지 않는 상태로의 전환은 성공할 수 없다
- **검증:** 시험: PS를 NPSS에 1을 더한 값과 31로 지정하면 두 명령 모두 0h/00h가 아닌 상태로 끝나고 현재 전력 상태가 그대로이다
- **출처:** S5.21.1.2-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SetsPower and SF.PS > IDC.NPSS` | `cqe.status not in {'Success','None'}` | 조건부 증명 |

### NVME-FEA-022 지원하지 않는 전력 상태의 오류 코드

**If** 지원하지 않는 전력 상태를 요청하는 Set Features를 받으면, 컨트롤러는 명령을 `InvalidField` 상태로 중단하는 것이 권고된다

- **분류:** 기능 · 권고 · EARS 이상 상황
- **근거:** 호스트가 잘못된 필드 때문임을 구분할 수 있다
- **검증:** 시험: PS를 NPSS에 1을 더한 값으로 지정하면 0h/02h로 끝난다
- **출처:** S5.21.1.2-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SetsPower and SF.PS > IDC.NPSS` | `cqe.status`로 `InvalidField` 보고 | 조건부 증명 |

### NVME-FEA-023 전체 네임스페이스를 향한 LBA 범위 설정 거부

**If** NSID가 FFFFFFFFh인 LBA Range Type 설정 명령을 받으면, 컨트롤러는 명령을 `InvalidField` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** LBA 범위는 네임스페이스마다 다르므로 한꺼번에 지정할 수 없다
- **검증:** 시험: FID 03h와 NSID FFFFFFFFh로 설정하면 0h/02h로 끝나고 어느 네임스페이스의 범위도 바뀌지 않는다
- **출처:** S5.21.1.3-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SetF and cmd.FID == 'LbaRange' and cmd.NsidKind == 'Broadcast'` | `cqe.status`로 `InvalidField` 보고 | 조건부 증명 |

### NVME-FEA-024 LBA Range Type 데이터 버퍼

**When** LBA Range Type을 설정하거나 읽는 명령을 제출하면, 호스트는 물리적으로 연속인 4096바이트 버퍼를 지정해야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** 자료 구조는 64바이트 항목 64개로 된 4096바이트 크기이다
- **검증:** 시험: 드라이버가 만든 두 명령의 버퍼 크기가 4096바이트이고 모든 바이트의 물리 주소가 연속이다
- **출처:** S5.21.1.3-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `(SetF or GetF) and cmd.FID == 'LbaRange'` | `cmd.BufContig and cmd.BufBytes == bytes(4096)` | 조건부 증명 |

### NVME-FEA-025 LBA 범위 자료 구조의 검사 생략

**Where** LBA Range Type 자료 구조의 필드 값과 범위 겹침을 모두 검사하지 않는 구현인 경우, **When** 필드 값이 잘못되었거나 범위가 겹치는 LBA Range Type 설정 명령을 받으면, 컨트롤러는 명령을 성공으로 완료할 수 있다

- **분류:** 기능 · 허용 · EARS 복합
- **근거:** 규격은 컨트롤러에 이 자료 구조의 필드를 검사할 의무를 지우지 않는다
- **검증:** 검사: 검사하지 않는 구현의 시험 계획이 예약된 Type 값과 네임스페이스를 벗어난 범위와 겹친 범위의 성공 완료를 불합격으로 처리하지 않음을 확인한다
- **출처:** S5.21.1.3-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SetF and cmd.FID == 'LbaRange' and SF.LBAR_BadField and not Impl.ChecksLbaFields and not Impl.ChecksLbaRange` | `Done` 허용 | 증명됨 |
| C2 | `SetF and cmd.FID == 'LbaRange' and LbaRangesOverlap and not Impl.ChecksLbaFields and not Impl.ChecksLbaRange` | `Done` 허용 | 증명됨 |

### NVME-FEA-026 LBA 범위의 겹침 방지

**When** LBA Range Type을 설정하면, 호스트는 유효한 서로 다른 두 항목의 LBA 범위가 겹치지 않게 지정하는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 이벤트
- **근거:** 겹치는 블록에는 어느 항목의 종류와 속성을 적용할지 정해져 있지 않다
- **검증:** 시험: 드라이버가 만드는 자료 구조의 모든 항목 쌍에서 한 항목의 끝 LBA가 다른 항목의 시작 LBA보다 작다
- **출처:** S5.21.1.3-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SetF and cmd.FID == 'LbaRange'` | `not LbaRangesOverlap` | 조건부 증명 |

### NVME-FEA-027 LBA 범위의 나열 순서

**When** LBA Range Type을 설정하면, 호스트는 항목을 시작 LBA의 순서와 다르게 나열할 수 있다

- **분류:** 인터페이스 · 허용 · EARS 이벤트
- **근거:** 항목의 순서에는 의미가 없다
- **검증:** 시험: 시작 LBA가 큰 항목을 앞에 둔 겹치지 않는 두 범위의 설정이 성공하고 읽은 자료 구조가 같다
- **출처:** S5.21.1.3-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SetF and cmd.FID == 'LbaRange' and SF.RangeA_Index < SF.RangeB_Index and SF.RangeB_Index <= SF.NUM` | `SF.RangeA_SLBA > SF.RangeB_SLBA` 허용 | 증명됨 |

### NVME-FEA-028 LBA 범위 겹침의 오류 코드

**Where** LBA 범위의 겹침을 검사하는 구현인 경우, **If** 유효한 두 항목의 범위가 겹치는 LBA Range Type 설정 명령을 받으면, 컨트롤러는 명령을 `OverlappingRange` 상태로 중단하는 것이 권고된다

- **분류:** 기능 · 권고 · EARS 복합
- **근거:** 호스트가 겹친 범위를 고칠 수 있게 원인을 알린다
- **검증:** 시험: 블록 하나가 겹치는 두 범위는 1h/14h로 끝나고 맞닿기만 한 두 범위는 성공한다
- **출처:** S5.21.1.3-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SetF and cmd.FID == 'LbaRange' and LbaRangesOverlap and Impl.ChecksLbaRange` | `cqe.status`로 `OverlappingRange` 보고 | 조건부 증명 |

### NVME-FEA-029 사용하지 않는 LBA 범위 항목의 무시

**When** LBA Range Type 설정 명령을 처리하면, 컨트롤러는 번호가 `SF.NUM`보다 큰 항목을 LBA 범위로 받아들이지 않아야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** NUM은 0부터 세는 값이므로 그 뒤의 항목에는 의미 없는 값이 들어 있을 수 있다
- **검증:** 시험: NUM이 0이고 둘째 항목부터 FFh로 채운 자료 구조의 설정이 성공하고 읽은 범위의 수가 하나이다
- **출처:** S5.21.1.3-06

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SetF and cmd.FID == 'LbaRange' and SF.RangeA_Index > SF.NUM` | `not LBAR.TakesA` | 증명됨 |

### NVME-FEA-030 네임스페이스 변경 뒤의 LBA 범위 확인

**When** 네임스페이스의 크기나 LBA 형식이 바뀌면, 호스트는 LBA Range Type의 각 범위가 의도한 LBA를 가리키는지 확인하는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 이벤트
- **근거:** 저장된 범위는 LBA 번호로 되어 있어 블록 크기가 바뀌면 다른 위치를 가리킨다
- **검증:** 시험: 512바이트 형식을 4096바이트 형식으로 포맷한 뒤 드라이버가 LBA Range Type을 다시 읽거나 설정하는 명령이 관찰된다
- **출처:** S5.21.1.3-07

**계약 없음 (증명 대상 아님):** 의도한 LBA가 무엇인지는 호스트 소프트웨어의 정책이며 컨트롤러와 주고받는 값으로 정의되지 않는다

### NVME-FEA-031 LBA Range Type의 기본값

컨트롤러는 네임스페이스 전체를 덮는 범위 하나(NUM 0h, Type 0h, Attributes 1h, 시작 LBA 0, 블록 수 `IDNS.NSZE`, GUID 0h 또는 전역 고유 식별자)를 기본값으로 두는 것이 권고된다

- **분류:** 데이터 · 권고 · EARS 상시
- **근거:** 설정하지 않은 네임스페이스를 덮어쓸 수 있고 보이는 일반 용도 영역으로 나타낸다
- **검증:** 시험: Select가 001b인 Get Features로 읽은 범위가 하나이고 NLB 필드에 1을 더한 값이 NSZE와 같다
- **출처:** S5.21.1.3-08

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `FDEF.LbaRange_NUM == 0 and FDEF.LbaRange_Type == 0 and FDEF.LbaRange_Attributes == 1 and FDEF.LbaRange_SLBA == 0 and FDEF.LbaRange_NLB + 1 == IDNS.NSZE and FDEF.LbaRange_GUID != 'Other'` | 증명됨 |

### NVME-FEA-032 덮어쓰기 금지 범위의 보호

**If** 대상 LBA가 속한 범위의 Attributes 비트 0이 0이면, 호스트는 그 LBA에 Write와 Write Uncorrectable과 Write Zeroes 명령을 보내지 않는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 이상 상황
- **근거:** 비트 0이 0인 범위는 덮어쓰지 말아야 할 데이터를 담고 있음을 나타낸다
- **검증:** 시험: 비트 0이 0인 범위를 설정한 네임스페이스에서 그 범위를 향한 세 명령이 관찰되지 않는다
- **출처:** S5.21.1.3-09

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not LBAR.TargetOverwritable` | `cmd.op not in {'Write','WriteUncorrectable','WriteZeroes'}` | 증명됨 |

### NVME-FEA-033 숨김 속성에 따른 LBA 범위 표시

**When** LBA 범위를 운영체제, EFI, BIOS에 알릴지 정하면, 호스트는 Attributes 비트 1이 1인 범위는 숨기고 0인 범위는 보이게 하는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 이벤트
- **근거:** 복구 영역처럼 일반 소프트웨어가 건드리지 말아야 할 영역을 가린다
- **검증:** 시험: 비트 1이 1인 범위와 0인 범위를 하나씩 설정하면 운영체제의 디스크 목록에 0인 범위만 나타난다
- **출처:** S5.21.1.3-10, S5.21.1.3-11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `LBAR.TargetHidden` | `not Host.ShowsRange` | 증명됨 |
| C2 | `not LBAR.TargetHidden` | `Host.ShowsRange` | 증명됨 |

### NVME-FEA-034 종합 온도의 과열 임계값 구현

컨트롤러는 `Composite Temperature`의 과열 임계값을 구현해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 과열은 모든 장치가 알려야 하는 기본 경고이다
- **검증:** 시험: TMPSEL 0h와 THSEL 00b로 임계값을 설정하면 성공하고 종합 온도가 임계값 이상이 되면 SMART 로그의 Critical Warning 비트 1이 1이 된다
- **출처:** S5.21.1.4-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `FCAP.TempOver_Composite` | 증명됨 |

### NVME-FEA-035 종합 온도의 저온 임계값 구현 조건

**If** `IDC.WCTEMP`가 0이 아니면, 컨트롤러는 `Composite Temperature`의 저온 임계값을 구현해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 경고 온도를 보고하는 컨트롤러는 낮은 쪽 온도 이상도 알릴 수 있어야 한다
- **검증:** 시험: WCTEMP가 0이 아닌 장치에서 TMPSEL 0h와 THSEL 01b로 임계값을 설정하면 성공하고 읽은 값이 같다
- **출처:** S5.21.1.4-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.WCTEMP != 0` | `FCAP.TempUnder_Composite` | 증명됨 |

### NVME-FEA-036 온도 센서별 임계값 구현

**Where** SMART 로그의 온도 센서 필드가 0이 아닌 센서의 경우, 컨트롤러는 그 센서의 과열 임계값과 저온 임계값을 모두 구현해야 한다

- **분류:** 기능 · 필수 · EARS 선택 기능
- **근거:** 호스트가 부품별 온도 이상을 알 수 있어야 한다
- **검증:** 시험: 0이 아닌 온도를 보고하는 센서마다 두 임계값의 설정과 읽기가 성공하고 값이 일치한다
- **출처:** S5.21.1.4-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Temp.SensorPresent` | `FCAP.TempOver_Sensor and FCAP.TempUnder_Sensor` | 증명됨 |

### NVME-FEA-037 종합 온도 과열 임계값의 기본값

**If** `IDC.WCTEMP`가 0이 아니면, 컨트롤러는 `Composite Temperature` 과열 임계값의 기본값을 `IDC.WCTEMP`와 같게 두어야 한다

- **분류:** 데이터 · 필수 · EARS 이상 상황
- **근거:** 호스트가 설정하지 않아도 제조사가 정한 경고 온도에서 경고가 나온다
- **검증:** 시험: Select가 001b이고 TMPSEL 0h와 THSEL 00b인 Get Features의 TMPTH가 WCTEMP와 같다
- **출처:** X5.21.1.4-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.WCTEMP != 0` | `FDEF.TempThreshold_OverComposite == IDC.WCTEMP` | 증명됨 |

### NVME-FEA-090 센서 온도 임계값의 기본값

**Where** 온도 센서를 구현한 경우, 컨트롤러는 그 센서의 과열 임계값 기본값을 FFFFh로 저온 임계값 기본값을 0h로 두어야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 호스트가 임계값을 정하기 전에는 센서 온도 때문에 경고가 생기지 않아야 한다
- **검증:** 시험: 온도 센서 필드가 0이 아닌 센서마다 Select 001b로 읽은 과열 임계값이 FFFFh이고 저온 임계값이 0h이다
- **출처:** X5.21.1.4-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Temp.SensorPresent` | `FDEF.TempThreshold_OverSensor == 65535 and FDEF.TempThreshold_UnderSensor == 0` | 증명됨 |

### NVME-FEA-038 할당 해제 블록 오류를 켜는 조건

**If** `IDNS.NSFEAT_DAE`가 0이면, 호스트는 Error Recovery 기능의 DULBE 비트를 1로 설정하지 않아야 한다

- **분류:** 인터페이스 · 필수 · EARS 이상 상황
- **근거:** 네임스페이스가 할당 해제된 블록의 오류 보고를 지원하지 않는다
- **검증:** 시험: NSFEAT 비트 2가 0인 네임스페이스를 향한 모든 Error Recovery 설정에서 CDW11 비트 16이 0이다
- **출처:** S5.21.1.5-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SetF and cmd.FID == 'ErrorRecovery' and not IDNS.NSFEAT_DAE` | `not SF.DULBE` | 조건부 증명 |

### NVME-FEA-039 할당 해제 블록 오류 비트의 기본값

컨트롤러는 DULBE 비트의 기본값을 0으로 두어야 한다

- **분류:** 데이터 · 필수 · EARS 상시
- **근거:** 이 오류를 모르는 호스트가 할당 해제된 블록을 읽을 때 실패하지 않게 한다
- **검증:** 시험: Select가 001b인 Get Features로 읽은 비트 16이 0이고 리셋 직후 할당 해제된 블록의 읽기가 성공한다
- **출처:** S5.21.1.5-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `not FDEF.ErrorRecovery_DULBE` | 증명됨 |

### NVME-FEA-040 휘발성 쓰기 캐시 기능의 지원

**Where** `IDC.VWC_Present`가 1인 경우, 컨트롤러는 Volatile Write Cache 기능(06h)을 지원해야 한다

- **분류:** 기능 · 필수 · EARS 선택 기능
- **근거:** 호스트가 전원 차단 때의 데이터 손실 위험을 줄이려면 캐시를 끌 수 있어야 한다
- **검증:** 시험: VWC 비트 0이 1인 장치에서 WCE를 0과 1로 설정하는 명령이 모두 성공하고 읽은 값이 같다
- **출처:** S5.21.1.6-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.VWC_Present` | `FCAP.VWC_Supported` | 증명됨 |

### NVME-FEA-041 휘발성 쓰기 캐시가 없을 때의 설정 거부

**Where** `IDC.VWC_Present`가 0인 경우, **If** Volatile Write Cache 기능의 Set Features를 받으면, 컨트롤러는 명령을 `InvalidField` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 없는 캐시를 켜거나 끌 수 없다
- **검증:** 시험: VWC 비트 0이 0인 장치에서 FID 06h의 설정이 0h/02h로 끝난다
- **출처:** S5.21.1.6-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not IDC.VWC_Present and SetF and cmd.FID == 'VWC'` | `cqe.status`로 `InvalidField` 보고 | 조건부 증명 |

### NVME-FEA-042 휘발성 쓰기 캐시가 없을 때의 읽기 거부

**Where** `IDC.VWC_Present`가 0인 경우, **If** Volatile Write Cache 기능의 Get Features를 받으면, 컨트롤러는 명령을 `InvalidField` 상태로 중단하는 것이 권고된다

- **분류:** 기능 · 권고 · EARS 복합
- **근거:** 캐시가 꺼져 있는 것과 캐시가 없는 것을 호스트가 구분할 수 있다
- **검증:** 시험: VWC 비트 0이 0인 장치에서 FID 06h의 읽기가 0h/02h로 끝난다
- **출처:** S5.21.1.6-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not IDC.VWC_Present and GetF and cmd.FID == 'VWC'` | `cqe.status`로 `InvalidField` 보고 | 조건부 증명 |

### NVME-FEA-043 큐 생성 이후의 큐 수 요청 금지

**While** 마지막 Controller Level Reset 뒤에 I/O 제출 큐나 I/O 완료 큐를 하나라도 만든 적이 있는 동안, 호스트는 Number of Queues 기능의 Set Features를 제출하지 않아야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 큐 수의 할당은 첫 I/O 큐를 만들기 전의 초기화 과정에서만 이루어진다
- **검증:** 시험: 드라이버의 초기화 과정에서 Number of Queues 설정이 첫 I/O 큐 생성 명령보다 앞서고 그 뒤에는 다시 관찰되지 않는다
- **출처:** S5.21.1.7-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `NQ.EverCreated` | `not (SetF and cmd.FID == 'NumQueues')` | 조건부 증명 |

### NVME-FEA-044 큐 생성 이후의 큐 수 요청 거부

**If** 마지막 Controller Level Reset 뒤에 I/O 제출 큐나 I/O 완료 큐를 하나라도 만든 적이 있는데 Number of Queues 기능의 Set Features를 받으면, 컨트롤러는 명령을 `SequenceError` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 이미 사용 중인 큐 자원의 할당을 바꿀 수 없다
- **검증:** 시험: I/O 완료 큐 하나만 만든 상태와 제출 큐까지 만든 상태와 만든 큐를 모두 지운 상태에서 각각 설정 명령이 0h/0Ch로 끝난다
- **출처:** S5.21.1.7-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SetF and cmd.FID == 'NumQueues' and NQ.EverCreated` | `cqe.status`로 `SequenceError` 보고 | 조건부 증명 |

### NVME-FEA-045 리셋 사이의 큐 할당 수 유지

**While** 큐 할당 수가 정해진 뒤 Controller Level Reset이 일어나지 않은 동안, 컨트롤러는 `NQ.SqAllocated`와 `NQ.CqAllocated`를 바꾸지 않아야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 호스트는 처음 받은 할당 수를 기준으로 큐와 인터럽트 벡터를 배치한다
- **검증:** 시험: 8개를 요청해 할당받은 뒤 큐를 만들기 전에 4개를 다시 요청하고 읽어도 할당 수가 처음과 같다
- **출처:** S5.21.1.7-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not AnyReset and pre(NQ.SqAllocated) > 0` | `stable(NQ.SqAllocated) and stable(NQ.CqAllocated)` | 조건부 증명 |

### NVME-FEA-046 요청하는 큐 수의 최솟값과 표기

**When** Number of Queues 기능의 Set Features를 제출하면, 호스트는 I/O 완료 큐와 I/O 제출 큐를 각각 하나 이상 요청하고 그 수에서 1을 뺀 값을 `SF.NCQR`와 `SF.NSQR`에 지정해야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** 두 필드는 0부터 세는 값이며 I/O를 처리하려면 두 종류의 큐가 하나씩은 있어야 한다
- **검증:** 시험: 큐 한 쌍만 쓰는 드라이버는 CDW11에 00000000h를 지정하고 여덟 쌍을 쓰는 드라이버는 00070007h를 지정한다
- **출처:** S5.21.1.7-04, S5.21.1.7-06

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SetF and cmd.FID == 'NumQueues'` | `Host.WantsCqs >= 1 and SF.NCQR == Host.WantsCqs - 1 and Host.WantsSqs >= 1 and SF.NSQR == Host.WantsSqs - 1` | 조건부 증명 |

### NVME-FEA-047 큐 수 필드의 최댓값 초과 거부

**If** `SF.NCQR`나 `SF.NSQR`가 65535인 Number of Queues 설정 명령을 받으면, 컨트롤러는 명령을 `InvalidField` 상태로 중단하는 것이 권고된다

- **분류:** 기능 · 권고 · EARS 이상 상황
- **근거:** 큐 번호 0은 Admin 큐가 쓰므로 I/O 큐는 65535개(필드 값 65534)까지만 존재할 수 있다
- **검증:** 시험: 두 필드 가운데 하나만 FFFFh인 명령이 각각 0h/02h로 끝나고 FFFEh인 명령은 이 오류로 끝나지 않는다
- **출처:** S5.21.1.7-05, S5.21.1.7-07

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SetF and cmd.FID == 'NumQueues' and (SF.NCQR == 65535 or SF.NSQR == 65535)` | `cqe.status`로 `InvalidField` 보고 | 조건부 증명 |

### NVME-FEA-048 할당하는 큐 수의 최솟값

**While** 큐 할당 수가 아직 정해지지 않은 상태에서, **When** Number of Queues 기능의 Set Features를 성공으로 완료하면, 컨트롤러는 I/O 완료 큐와 I/O 제출 큐를 각각 하나 이상 할당해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 할당 수는 요청보다 작거나 클 수 있지만 0이면 I/O를 처리할 수 없다
- **검증:** 시험: 1쌍과 65535쌍을 각각 요청했을 때 할당받은 두 종류의 큐를 실제로 하나 이상 생성할 수 있다
- **출처:** S5.21.1.7-08, S5.21.1.7-09

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SetFDone and cmd.FID == 'NumQueues' and pre(NQ.SqAllocated) == 0` | `NQ.CqAllocated >= 1 and NQ.SqAllocated >= 1` | 조건부 증명 |

### NVME-FEA-049 할당한 큐 수의 보고

**While** 큐 할당 수가 정해진 상태에서, **When** Number of Queues 기능의 Set Features나 현재 값을 요청한 Get Features를 성공으로 완료하면, 컨트롤러는 완료 큐 항목의 DW0에 할당한 I/O 완료 큐 수와 I/O 제출 큐 수에서 각각 1을 뺀 값을 담아야 한다

- **분류:** 데이터 · 필수 · EARS 복합
- **근거:** 호스트가 만들 수 있는 큐의 수를 알 수 있는 유일한 곳이다
- **검증:** 시험: DW0의 두 필드에 1을 더한 수만큼 큐를 생성하면 모두 성공하고 하나 더 생성하면 실패한다
- **출처:** X5.21.1.7-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `(SetFDone or (GetFDone and cmd.SEL == 'Current')) and cmd.FID == 'NumQueues' and NQ.CqAllocated >= 1 and NQ.SqAllocated >= 1` | `GF.NCQA == NQ.CqAllocated - 1 and GF.NSQA == NQ.SqAllocated - 1` | 조건부 증명 |

### NVME-FEA-050 병합 조건을 채운 인터럽트의 발생

**While** 벡터가 가려져 있지 않고 인터럽트를 켠 I/O 완료 큐에 인터럽트로 알리지 않은 항목이 있는 동안, **When** 그 항목 수가 병합 항목 수에 이르거나 가장 오래된 항목이 병합 시간만큼 기다리면, 컨트롤러는 해당 벡터의 인터럽트를 보내는 것이 권고된다

- **분류:** 기능 · 권고 · EARS 복합
- **근거:** 병합은 인터럽트 수를 줄이되 완료를 알리는 시간이 설정한 값보다 늦어지지 않게 하는 기능이다
- **검증:** 시험: TIME 10과 THR 7이면 완료 항목이 8개 쌓이거나 첫 항목 뒤 1ms가 지나는 시점에 인터럽트가 관찰된다
- **출처:** S5.21.1.8-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not IntVecMasked and (Int.PendingCqes > pre(FEAT.IntCoalescing_THR) or (Int.PendingCqes > 0 and T.SinceCqe >= us(100 * pre(FEAT.IntCoalescing_TIME))))` | `Int.Signals` | 증명됨 |

### NVME-FEA-051 벡터 설정 전의 완료 큐 연결

**If** 인터럽트 벡터에 연결된 I/O 완료 큐가 없으면, 호스트는 그 벡터를 지정한 Interrupt Vector Configuration 기능의 Set Features를 제출하지 않아야 한다

- **분류:** 인터페이스 · 필수 · EARS 이상 상황
- **근거:** 벡터는 완료 큐를 생성할 때 비로소 사용할 대상이 정해진다
- **검증:** 시험: 드라이버의 모든 벡터 설정 명령에서 같은 벡터를 쓰는 I/O 완료 큐 생성이 먼저 완료된다
- **출처:** S5.21.1.9-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not IV.TargetHasCq` | `not (SetF and cmd.FID == 'IntVectorCfg')` | 조건부 증명 |

### NVME-FEA-052 잘못된 인터럽트 벡터 지정의 거부

**If** 유효하지 않거나 I/O 완료 큐에 연결되지 않은 벡터를 지정한 Interrupt Vector Configuration 명령을 받으면, 컨트롤러는 명령을 `InvalidField` 상태로 중단하는 것이 권고된다

- **분류:** 기능 · 권고 · EARS 이상 상황
- **근거:** 쓰이지 않는 벡터의 설정은 아무 효과가 없으므로 호스트의 실수일 가능성이 크다
- **검증:** 시험: 지원 범위 밖의 벡터와 완료 큐가 없는 벡터를 지정한 설정이 모두 0h/02h로 끝난다
- **출처:** S5.21.1.9-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op in {'SetFeatures','GetFeatures'} and cmd.FID == 'IntVectorCfg' and (not IV.TargetValid or not IV.TargetHasCq)` | `cqe.status`로 `InvalidField` 보고 | 조건부 증명 |

### NVME-FEA-053 병합을 끈 벡터의 인터럽트

**While** 벡터의 `FEAT.IntVectorCfg_CD`가 1인 동안, 컨트롤러는 병합 시간과 병합 항목 수를 이유로 그 벡터의 인터럽트를 늦추지 않아야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 지연에 민감한 큐를 병합에서 제외하는 수단이다
- **검증:** 시험: TIME 255와 THR 255를 설정한 뒤 CD가 1인 벡터에서는 명령 하나의 완료마다 인터럽트가 하나씩 관찰된다
- **출처:** S5.21.1.9-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(FEAT.IntVectorCfg_CD)` | `not Int.Coalesced` | 증명됨 |

### NVME-FEA-054 전원 차단 원자 쓰기 크기의 준수

**If** 크기가 `PowerFailUnit` 이하이고 NABSPF가 정한 원자 경계를 넘지 않는 `Write`가 전원 차단이나 오류로 중단되면, 컨트롤러는 일부 블록만 새 데이터가 된 상태를 남기지 않아야 한다

- **분류:** 신뢰성 · 필수 · EARS 이상 상황
- **근거:** AWUPF와 NAWUPF의 보장은 Disable Normal 비트의 값과 관계없이 유지된다
- **검증:** 시험: Disable Normal 비트가 0일 때와 1일 때 각각 AWUPF 크기의 쓰기를 반복하며 전원을 끊은 뒤 읽으면 쓰기마다 모두 이전 데이터이거나 모두 새 데이터이다
- **출처:** S5.21.1.9-04, S5.21.1.10-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'Write' and cmd.NLB <= PowerFailUnit and not CrossesNabspf` | `not Write.Torn` | 증명됨 |

### NVME-FEA-055 정상 동작 원자 쓰기 크기의 준수

**While** `FEAT.WriteAtomicity_DN`이 0인 동안, **When** 크기가 `NormalUnit` 이하이고 NABSN이 정한 원자 경계를 넘지 않는 `Write`를 처리하면, 컨트롤러는 그 쓰기의 블록에 다른 명령의 데이터가 섞이지 않게 해야 한다

- **분류:** 신뢰성 · 필수 · EARS 복합
- **근거:** 비트가 0이면 호스트가 AWUN과 NAWUN의 보장에 의존한다
- **검증:** 시험: 겹치는 LBA에 AWUN 크기의 서로 다른 데이터를 쓰는 두 명령을 동시에 반복 제출한 뒤 읽은 겹친 영역이 항상 한 명령의 데이터로만 되어 있다
- **출처:** S5.21.1.10-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'Write' and not pre(FEAT.WriteAtomicity_DN) and cmd.NLB <= NormalUnit and not CrossesNabsn` | `not Write.Mixed` | 증명됨 |

### NVME-FEA-056 정상 동작 원자성을 끈 뒤에도 남는 보장

**While** `FEAT.WriteAtomicity_DN`이 1인 동안, **When** 크기가 `PowerFailUnit` 이하이고 NABSN과 NABSPF가 정한 원자 경계를 모두 넘지 않는 `Write`를 처리하면, 컨트롤러는 그 쓰기의 블록에 다른 명령의 데이터가 섞이지 않게 해야 한다

- **분류:** 신뢰성 · 필수 · EARS 복합
- **근거:** 호스트가 AWUN을 포기해도 AWUPF 이하 쓰기는 다른 명령에 대해 원자적이라고 Identify의 AWUPF 설명이 보장한다
- **검증:** 시험: 비트를 1로 두고 겹치는 LBA에 AWUPF 크기의 두 쓰기를 동시에 반복 제출한 뒤 읽은 겹친 영역이 항상 한 명령의 데이터로만 되어 있다
- **출처:** S5.21.1.9-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'Write' and pre(FEAT.WriteAtomicity_DN) and cmd.NLB <= PowerFailUnit and not CrossesAny` | `not Write.Mixed` | 증명됨 |

### NVME-FEA-057 정상 동작 원자성을 끈 뒤의 큰 쓰기

**While** `FEAT.WriteAtomicity_DN`이 1인 동안, **When** 크기가 `PowerFailUnit`보다 크고 `NormalUnit` 이하인 `Write`를 처리하면, 컨트롤러는 다른 명령의 데이터가 섞이는 결과를 낼 수 있다

- **분류:** 기능 · 허용 · EARS 복합
- **근거:** 호스트가 이 크기의 원자성을 필요로 하지 않는다고 알렸으므로 컨트롤러가 성능을 높일 수 있다
- **검증:** 검사: 시험 계획이 비트가 1일 때 AWUPF보다 큰 쓰기의 섞인 결과를 불합격으로 처리하지 않음을 확인한다
- **출처:** S5.21.1.9-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'Write' and pre(FEAT.WriteAtomicity_DN) and cmd.NLB > PowerFailUnit and cmd.NLB <= NormalUnit` | `Write.Mixed` 허용 | 증명됨 |

### NVME-FEA-058 꺼진 Endurance Group 이벤트의 통지 금지

**While** `FEAT.AsyncEventCfg_EnduranceEvent`가 0인 동안, 컨트롤러는 Endurance Group Event Aggregate Log Change 이벤트를 호스트에 보내지 않아야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 호스트는 켜지 않은 이벤트를 처리할 준비가 되어 있지 않다
- **검증:** 시험: 비트 14가 0일 때 로그 0Fh에 항목을 추가하는 상황을 만들어도 남아 있는 요청이 알림 06h로 완료되지 않는다
- **출처:** S5.21.1.11-01, S5.15.2.2-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not pre(FEAT.AsyncEventCfg_EnduranceEvent)` | `AE.Reports != 'EnduranceEvent'` | 조건부 증명 |

### NVME-FEA-059 Endurance Group 미지원 때의 통지 요청 거부

**Where** `IDC.CTRATT_EndGroups`가 0인 경우, **If** 비트 14가 1인 Asynchronous Event Configuration 설정 명령을 받으면, 컨트롤러는 명령을 `InvalidField` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 일어날 수 없는 이벤트의 통지를 켜는 요청은 잘못된 요청이다
- **검증:** 시험: CTRATT 비트 4가 0인 장치에서 CDW11의 비트 14를 1로 두면 0h/02h로 끝나고 다른 통지 비트도 바뀌지 않는다
- **출처:** S5.21.1.11-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not IDC.CTRATT_EndGroups and SetF and cmd.FID == 'AsyncEventCfg' and SF.AE_EnduranceEvent` | `cqe.status`로 `InvalidField` 보고 | 조건부 증명 |

### NVME-FEA-060 꺼진 LBA 상태 정보 이벤트의 통지 금지

**While** `FEAT.AsyncEventCfg_LbaStatusAlert`가 0인 동안, 컨트롤러는 LBA Status Information Alert 이벤트를 호스트에 보내지 않아야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 호스트는 켜지 않은 이벤트를 처리할 준비가 되어 있지 않다
- **검증:** 시험: 비트 13이 0일 때 Tracked LBA를 만들어도 남아 있는 요청이 알림 05h로 완료되지 않는다
- **출처:** S5.21.1.11-03, S5.15.2.2-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not pre(FEAT.AsyncEventCfg_LbaStatusAlert)` | `AE.Reports != 'LbaStatusAlert'` | 조건부 증명 |

### NVME-FEA-061 꺼진 예측 가능 지연 이벤트의 통지 금지

**While** `FEAT.AsyncEventCfg_PredLatEvent`가 0인 동안, 컨트롤러는 Predictable Latency Event Aggregate Log Change 이벤트를 호스트에 보내지 않아야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 호스트는 켜지 않은 이벤트를 처리할 준비가 되어 있지 않다
- **검증:** 시험: 비트 12가 0일 때 로그 0Bh에 항목을 추가하는 상황을 만들어도 남아 있는 요청이 알림 04h로 완료되지 않는다
- **출처:** S5.21.1.11-04, S5.15.2.2-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not pre(FEAT.AsyncEventCfg_PredLatEvent)` | `AE.Reports != 'PredLatEvent'` | 조건부 증명 |

### NVME-FEA-062 꺼진 비대칭 접근 변경 이벤트의 통지 금지

**While** `FEAT.AsyncEventCfg_AnaChange`가 0인 동안, 컨트롤러는 Asymmetric Namespace Access Change Notices 이벤트를 호스트에 보내지 않아야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 호스트는 켜지 않은 이벤트를 처리할 준비가 되어 있지 않다
- **검증:** 시험: 비트 11이 0일 때 ANA 상태를 바꾸어도 남아 있는 요청이 알림 03h로 완료되지 않는다
- **출처:** S5.21.1.11-05, S5.15.2.2-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not pre(FEAT.AsyncEventCfg_AnaChange)` | `AE.Reports != 'AnaChange'` | 조건부 증명 |

### NVME-FEA-063 꺼진 Telemetry 로그 이벤트의 통지 금지

**While** `FEAT.AsyncEventCfg_TelemetryChanged`가 0인 동안, 컨트롤러는 Telemetry Log Changed 이벤트를 호스트에 보내지 않아야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 호스트는 켜지 않은 이벤트를 처리할 준비가 되어 있지 않다
- **검증:** 시험: 비트 10이 0일 때 컨트롤러가 시작한 Telemetry 데이터가 새로 생겨도 남아 있는 요청이 알림 02h로 완료되지 않는다
- **출처:** S5.21.1.11-06, S5.15.2.2-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not pre(FEAT.AsyncEventCfg_TelemetryChanged)` | `AE.Reports != 'TelemetryChanged'` | 조건부 증명 |

### NVME-FEA-064 꺼진 펌웨어 활성화 이벤트의 통지 금지

**While** `FEAT.AsyncEventCfg_FwActivationStarting`이 0인 동안, 컨트롤러는 Firmware Activation Starting 이벤트를 호스트에 보내지 않아야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 호스트는 켜지 않은 이벤트를 처리할 준비가 되어 있지 않다
- **검증:** 시험: 비트 9가 0일 때 리셋 없는 펌웨어 활성화를 시작해도 남아 있는 요청이 알림 01h로 완료되지 않는다
- **출처:** S5.21.1.11-07, S5.15.2.2-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not pre(FEAT.AsyncEventCfg_FwActivationStarting)` | `AE.Reports != 'FwActivationStarting'` | 조건부 증명 |

### NVME-FEA-065 꺼진 네임스페이스 속성 이벤트의 통지 금지

**While** `FEAT.AsyncEventCfg_NsAttrChanged`가 0인 동안, 컨트롤러는 Namespace Attribute Changed 이벤트를 호스트에 보내지 않아야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 호스트는 켜지 않은 이벤트를 처리할 준비가 되어 있지 않다
- **검증:** 시험: 비트 8이 0일 때 다른 컨트롤러로 네임스페이스를 포맷하거나 연결해도 남아 있는 요청이 알림 00h로 완료되지 않는다
- **출처:** S5.21.1.11-08, S5.15.2.2-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not pre(FEAT.AsyncEventCfg_NsAttrChanged)` | `AE.Reports != 'NsAttrChanged'` | 조건부 증명 |

### NVME-FEA-066 지원하지 않는 전력 상태의 자율 전환 항목

**When** 번호가 `IDC.NPSS`보다 큰 항목이 들어 있는 자율 전력 상태 전환 자료 구조를 보내면, 호스트는 그 항목의 모든 바이트를 0으로 채워야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** 자료 구조에는 전력 상태 32개의 자리가 항상 있으므로 쓰지 않는 자리의 값을 정해 둔다
- **검증:** 시험: NPSS가 4인 장치에 드라이버가 보낸 자료 구조의 바이트 40~255가 모두 00h이다
- **출처:** S5.21.1.12-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SetF and cmd.FID == 'APST' and SF.APST_Entry > IDC.NPSS` | `SF.APST_ITPT == 0 and SF.APST_ITPS == 0 and SF.APST_Reserved == 0` | 조건부 증명 |

### NVME-FEA-071 읽은 자율 전환 자료 구조의 쓰지 않는 항목

**When** 자율 전력 상태 전환 기능의 현재 값이나 기본값이나 저장 값을 요청한 Get Features를 성공으로 완료하면, 컨트롤러는 돌려주는 자료 구조에서 번호가 `IDC.NPSS`보다 큰 항목의 모든 바이트를 0으로 채워야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** Get Features도 같은 형식의 자료 구조를 돌려주므로 호스트가 지원하지 않는 상태의 항목을 유효한 설정으로 읽지 않게 한다
- **검증:** 시험: NPSS가 4인 장치에서 Select 000b와 001b로 읽은 자료 구조의 바이트 40~255가 모두 00h이다
- **출처:** S5.21.1.12-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `GetFDone and cmd.FID == 'APST' and cmd.SEL in {'Current','Default','Saved'} and GF.APST_Entry > IDC.NPSS` | `GF.APST_ITPT == 0 and GF.APST_ITPS == 0 and GF.APST_Reserved == 0` | 증명됨 |

### NVME-FEA-075 돌려주는 자율 전환 항목과 적용 항목의 일치

**When** 자율 전력 상태 전환 기능의 현재 값을 요청한 Get Features를 성공으로 완료하면, 컨트롤러는 돌려주는 자료 구조에서 지원하는 전력 상태의 항목마다 컨트롤러가 자율 전환에 쓰는 전환할 상태와 전환 전 유휴 시간을 담아야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 돌려준 표와 실제 동작이 다르면 호스트가 지연 시간을 잘못 계산한다
- **검증:** 시험: 유휴 시간이 상태마다 다른 표를 설정한 뒤 Get Features로 읽은 항목의 시간과 실제로 전환이 일어난 유휴 시간이 맞는다
- **출처:** X5.21.1.12-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `GetFDone and cmd.FID == 'APST' and cmd.SEL == 'Current' and GF.APST_Entry <= IDC.NPSS` | `GF.APST_ITPS == APST.EntITPS and GF.APST_ITPT == APST.EntITPT` | 증명됨 |

### NVME-FEA-067 자율 전력 상태 전환 데이터 버퍼

**When** 자율 전력 상태 전환 기능을 설정하거나 읽는 명령을 제출하면, 호스트는 물리적으로 연속인 256바이트 버퍼를 지정해야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** 자료 구조는 8바이트 항목 32개로 된 256바이트 크기이다
- **검증:** 시험: 드라이버가 만든 두 명령의 버퍼 크기가 256바이트이고 모든 바이트의 물리 주소가 연속이다
- **출처:** S5.21.1.12-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `(SetF or GetF) and cmd.FID == 'APST'` | `cmd.BufContig and cmd.BufBytes == bytes(256)` | 조건부 증명 |

### NVME-FEA-068 자율 전환 대상의 전력 상태 종류

**If** 자율 전력 상태 전환 항목의 ITPT가 0이 아니면, 호스트는 그 항목의 ITPS에 비동작 전력 상태를 지정해야 한다

- **분류:** 인터페이스 · 필수 · EARS 이상 상황
- **근거:** 자율 전환은 유휴 전력을 줄이기 위한 기능이며 비동작 상태에서 다른 비동작 상태로 옮기는 것도 허용된다
- **검증:** 시험: 드라이버가 보낸 자료 구조에서 ITPT가 0이 아닌 모든 항목의 ITPS가 NOPS 비트가 1인 전력 상태를 가리킨다
- **출처:** S5.21.1.12-03, S8.4.2-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SetF and cmd.FID == 'APST' and SF.APST_ITPT != 0` | `SF.ITPS_NonOp` | 조건부 증명 |

### NVME-FEA-069 자율 전환 대상의 유휴 전력

**Where** 두 전력 상태의 유휴 전력이 모두 보고된 경우, **When** ITPT가 0이 아닌 자율 전력 상태 전환 항목을 설정하면, 호스트는 항목이 설명하는 전력 상태보다 유휴 전력이 크지 않은 상태를 ITPS에 지정하는 것이 권고된다

- **분류:** 성능 · 권고 · EARS 복합
- **근거:** 유휴 전력이 더 큰 상태로 옮기면 전력을 줄이려는 목적과 반대가 된다
- **검증:** 시험: 드라이버가 보낸 모든 유효한 항목에서 ITPS가 가리키는 상태의 유휴 전력이 항목 번호에 해당하는 상태의 유휴 전력 이하이다
- **출처:** S5.21.1.12-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SetF and cmd.FID == 'APST' and SF.APST_ITPT != 0 and SF.ITPS_IdlePower > 0 and SF.Entry_IdlePower > 0` | `SF.ITPS_IdlePower <= SF.Entry_IdlePower` | 조건부 증명 |

### NVME-FEA-070 자율 전환을 끈 항목의 ITPS

**If** 자율 전력 상태 전환 항목의 ITPT가 0이면, 호스트는 그 항목의 ITPS를 0h로 지정하는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 이상 상황
- **근거:** ITPT가 0이면 그 상태에서 전환하지 않으므로 대상 상태에는 의미가 없다
- **검증:** 시험: 드라이버가 보낸 자료 구조에서 ITPT가 0인 모든 항목의 ITPS가 0h이다
- **출처:** S5.21.1.12-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SetF and cmd.FID == 'APST' and SF.APST_ITPT == 0` | `SF.APST_ITPS == 0` | 조건부 증명 |

### NVME-FEA-072 컨트롤러 기능의 현재 값과 속성의 일치

**Where** 살펴보는 기능이 Volatile Write Cache이거나 Host Controlled Thermal Management이거나 Non-Operational Power State Config이거나 Sanitize Config이거나 Software Progress Marker인 경우, 컨트롤러는 리셋이 일어난 단계를 포함해 언제나 `FV.Current`의 해당 비트를 각 속성(WCE, TMT1과 TMT2, NOPPME, NODRM, PBSLC)의 현재 값과 같게 유지해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** Get Features가 알리는 값과 컨트롤러가 적용하는 값이 다르면 호스트가 설정을 확인할 수 없다
- **검증:** 시험: 기능마다 속성을 바꾸고 리셋한 앞뒤로 Get Features가 돌려준 비트 자리의 값이 실제 동작(캐시 사용, 열 관리 시작 온도, NODRM 응답)과 맞는다
- **출처:** X5.21.1.6-A, X5.21.1.16-A, X5.21.1.17-B, X5.21.1.23-A, X5.21.1.25-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `FV.FID == 'VWC'` | `FV.Current % 2 == (1 if FEAT.VWC_WCE else 0)` | 조건부 증명 |
| C2 | `FV.FID == 'VWC' and AnyReset` | `FV.Current % 2 == (1 if FEAT.VWC_WCE else 0)` | 조건부 증명 |
| C3 | `FV.FID == 'HCTM'` | `kelvin(FV.Current // 65536) == FEAT.HCTM_TMT1 and kelvin(FV.Current % 65536) == FEAT.HCTM_TMT2` | 조건부 증명 |
| C4 | `FV.FID == 'HCTM' and AnyReset` | `kelvin(FV.Current // 65536) == FEAT.HCTM_TMT1 and kelvin(FV.Current % 65536) == FEAT.HCTM_TMT2` | 조건부 증명 |
| C5 | `FV.FID == 'NOPSC'` | `FV.Current % 2 == (1 if FEAT.NOPSC_NOPPME else 0)` | 조건부 증명 |
| C6 | `FV.FID == 'NOPSC' and AnyReset` | `FV.Current % 2 == (1 if FEAT.NOPSC_NOPPME else 0)` | 조건부 증명 |
| C7 | `FV.FID == 'SanitizeConfig'` | `FV.Current % 2 == (1 if FEAT.SanitizeConfig_NODRM else 0)` | 조건부 증명 |
| C8 | `FV.FID == 'SanitizeConfig' and AnyReset` | `FV.Current % 2 == (1 if FEAT.SanitizeConfig_NODRM else 0)` | 조건부 증명 |
| C9 | `FV.FID == 'SwProgress'` | `FV.Current % 256 == FEAT.SwProgress_PBSLC` | 조건부 증명 |
| C10 | `FV.FID == 'SwProgress' and AnyReset` | `FV.Current % 256 == FEAT.SwProgress_PBSLC` | 조건부 증명 |

### NVME-FEA-073 조정한 기능 값과 적용 값의 일치

**Where** 살펴보는 기능이 Keep Alive Timer이거나 LBA Status Information이거나 Number of Queues인 경우, 컨트롤러는 설정이나 리셋이 일어난 단계를 포함해 언제나 `FV.Current`를 컨트롤러가 적용한 Keep Alive Timeout과 같게, LSIPI를 비트 31:16에 두고 LSIRI를 비트 15:0에 둔 값과 같게, 큐를 할당한 뒤이면 할당한 완료 큐 수에서 1을 뺀 값을 비트 31:16에 두고 제출 큐 수에서 1을 뺀 값을 비트 15:0에 둔 값과 같게 유지하고, LBA Status Information의 저장 값에도 같은 LSIPI를 두어야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 요청한 값을 그대로 돌려주면 호스트가 실제보다 긴 시간 제한이나 많은 큐를 가정한다
- **검증:** 시험: 지원하는 단위의 배수가 아닌 KATO와 지원하지 않는 LSIRI와 최대보다 큰 큐 수를 설정한 뒤 Get Features가 돌려준 값이 조정된 값이다
- **출처:** X5.21.1.15-A, X5.21.1.7-A, X5.21.1.21-C, X5.21.1.21-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `FV.FID == 'KATO'` | `ms(FV.Current) == KA.KATO` | 조건부 증명 |
| C2 | `FV.FID == 'KATO' and (AnyReset or SetsWatched)` | `ms(FV.Current) == KA.KATO` | 조건부 증명 |
| C3 | `FV.FID == 'LbaStatusInfo'` | `FV.Current == LSI.LSIPI * 65536 + FEAT.LbaStatusInfo_LSIRI and FV.Saved // 65536 == LSI.LSIPI` | 조건부 증명 |
| C4 | `FV.FID == 'LbaStatusInfo' and (AnyReset or SetsWatched)` | `FV.Current == LSI.LSIPI * 65536 + FEAT.LbaStatusInfo_LSIRI` | 조건부 증명 |
| C5 | `FV.FID == 'NumQueues' and NQ.SqAllocated > 0 and NQ.CqAllocated > 0` | `FV.Current == (NQ.CqAllocated - 1) * 65536 + NQ.SqAllocated - 1` | 조건부 증명 |
| C6 | `FV.FID == 'NumQueues' and SetsWatched and NQ.SqAllocated > 0 and NQ.CqAllocated > 0` | `FV.Current == (NQ.CqAllocated - 1) * 65536 + NQ.SqAllocated - 1` | 조건부 증명 |

### NVME-FEA-074 네임스페이스 기능의 현재 값과 상태의 일치

**Where** 살펴보는 기능이 Reservation Persistence이거나 Namespace Write Protection Config이고 살펴보는 네임스페이스가 대상 네임스페이스인 경우, 컨트롤러는 예약 등록이나 네임스페이스 생성이나 리셋이 일어난 단계를 포함해 언제나 `FV.Current`의 비트 0을 PTPL 상태와, 비트 2:0을 `NS.WPS`가 나타내는 상태의 값과 같게 유지해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 다른 명령이나 전원 주기가 바꾼 상태를 Get Features가 옛 값으로 알리면 호스트가 예약이나 보호가 남아 있다고 잘못 안다
- **검증:** 시험: CPTPL 11b로 등록한 뒤 읽은 기능 83h의 비트 0이 1이고 전원 주기까지 보호를 설정하고 전원을 껐다 켠 뒤 읽은 기능 84h가 0h이다
- **출처:** X5.21.1.28-A, X5.21.1.29-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `FV.FID == 'ResvPersist' and FvIsTarget` | `FV.Current % 2 == (1 if FEAT.ResvPersist_PTPL else 0)` | 조건부 증명 |
| C2 | `FV.FID == 'ResvPersist' and FvIsTarget and (AnyReset or cmd.op == 'ResvRegister')` | `FV.Current % 2 == (1 if FEAT.ResvPersist_PTPL else 0)` | 조건부 증명 |
| C3 | `FV.FID == 'NsWriteProtect' and FvIsTarget` | `FV.Current % 8 == (0 if NS.WPS == 'None' else (1 if NS.WPS == 'Protected' else (2 if NS.WPS == 'UntilPowerCycle' else 3)))` | 조건부 증명 |
| C4 | `FV.FID == 'NsWriteProtect' and FvIsTarget and (AnyReset or NsCreated)` | `FV.Current % 8 == (0 if NS.WPS == 'None' else (1 if NS.WPS == 'Protected' else (2 if NS.WPS == 'UntilPowerCycle' else 3)))` | 조건부 증명 |

<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# NVME-FTB Host Memory Buffer, 부트 파티션, Telemetry, 읽기 복구 수준

호스트가 빌려준 메모리의 반환과 재제공, 부트 파티션의 읽기와 쓰기와 보호, Telemetry 수집, 읽기 복구 수준의 지원을 정합니다 (8.9절, 8.13절, 8.14절, 8.16절).

상태: active · 요구사항 22개 · 계약이 있는 요구사항 18개

## 요구사항

### NVME-FTB-001 호스트 메모리 없이 동작

**Where** 호스트가 Host Memory Buffer를 제공하지 않는 구성이면, 컨트롤러는 모든 명령을 규격대로 처리해야 한다

- **분류:** 신뢰성 · 필수 · EARS 선택 기능
- **근거:** 호스트는 요청받은 메모리를 하나도 주지 못할 수 있다
- **검증:** 시험: HMPRE가 0이 아닌 장치에서 기능 0Dh를 설정하지 않고 적합성 시험 전체를 수행하면 버퍼를 제공했을 때와 같은 항목이 통과한다
- **출처:** S8.9-01

**계약 없음 (증명 대상 아님):** 버퍼가 있는 구성과 없는 구성의 동작을 견주는 조건이라 한 단계의 식으로 쓸 수 없다. 개별 명령의 의무는 버퍼를 조건으로 두지 않은 다른 요구사항이 정한다

### NVME-FTB-002 전원 차단과 셧다운 전의 호스트 메모리 회수

**While** 컨트롤러가 호스트가 제공한 Host Memory Buffer를 쓰고 있는 동안, 호스트는 컨트롤러에 반환을 요청하기 전에는 전원 차단과 메모리 회수를 하지 않고 전원 차단이나 PCI 전원 관리 상태 변경이 임박하지 않았으면 셧다운 알림도 보내지 않는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 상태
- **근거:** 컨트롤러가 버퍼에만 있는 데이터를 옮길 시간을 가진다
- **검증:** 시험: 계획된 셧다운과 Runtime D3 진입마다 CC.SHN 쓰기와 전원 차단보다 앞서 EHM이 0인 Set Features의 성공 완료가 관찰된다
- **출처:** S8.9-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(FEAT.HMB_EHM)` | `not Host.CutsPower and not Host.ReclaimsHmb` | 증명됨 |
| C2 | `pre(FEAT.HMB_EHM) and not Host.PowerDownNext` | `not ShnRequested` | 증명됨 |

### NVME-FTB-003 호스트 메모리 반환의 확인

**While** 컨트롤러가 호스트가 제공한 Host Memory Buffer를 쓰고 있는 동안, **When** `SF.EHM`이 0인 Host Memory Buffer 설정 명령을 성공으로 완료하면, 컨트롤러는 버퍼의 사용을 끝내고 버퍼에만 남은 데이터가 없게 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 호스트는 이 완료를 반환의 확인으로 보고 메모리를 다른 용도로 쓴다
- **검증:** 시험: 반환 명령이 완료된 뒤 버퍼 영역을 무작위 값으로 덮어써도 데이터 비교 오류가 0건이고 그 영역으로 향하는 DMA가 0건이다
- **출처:** X8.9-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SetHmb and not SF.EHM and pre(FEAT.HMB_EHM) and Done` | `not FEAT.HMB_EHM and HMB.OnlyCopy == 0` | 증명됨 |

### NVME-FTB-004 내용이 바뀌지 않은 메모리의 재제공 표시

**If** 호스트가 Runtime D3나 리셋 전에 컨트롤러가 쓰던 영역을 내용 변경 없이 다시 제공하면, 호스트는 `SF.MR`을 1로 하여 이전에 쓰던 메모리임을 알리는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 이상 상황
- **근거:** 컨트롤러가 버퍼의 내용을 다시 만들지 않고 이어서 쓸 수 있다
- **검증:** 시험: Runtime D3에서 돌아온 뒤 같은 영역을 제공하는 Set Features의 Command Dword 11 비트 1이 1이다
- **출처:** S8.8.8-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SetHmb and SF.EHM and Host.HmbUnchanged` | `SF.MR` | 조건부 증명 |

### NVME-FTB-005 리셋 뒤의 호스트 메모리 재제공

**When** 리셋이나 Runtime D3에서의 복귀가 끝나면, 호스트는 이전에 할당했던 호스트 메모리를 컨트롤러에 다시 제공하는 것이 권고된다

- **분류:** 성능 · 권고 · EARS 이벤트
- **근거:** 컨트롤러는 리셋을 넘어 버퍼를 기억하지 않으므로 다시 받지 못하면 성능이 떨어진다
- **검증:** 시험: 버퍼를 쓰던 컨트롤러를 리셋하면 초기화 절차에서 EHM이 1인 Set Features가 다시 관찰된다
- **출처:** S8.9-04, S8.8.8-02

**계약 없음 (증명 대상 아님):** 규격이 다시 제공해야 하는 때의 한도를 정하지 않아 제공하지 않은 상태를 위반으로 판정할 시점이 없다

### NVME-FTB-006 버퍼 사용 중 갑작스러운 제거에서의 데이터 보존

**While** 컨트롤러가 호스트가 제공한 Host Memory Buffer를 쓰고 있는 동안, 컨트롤러는 장치가 예고 없이 제거되어도 버퍼의 내용이 없어진 탓에 잃거나 손상되는 사용자 데이터가 없게 해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 호스트 메모리는 장치가 분리되는 순간 접근할 수 없게 된다
- **검증:** 시험: 버퍼를 켠 채 쓰기 부하 중에 장치를 1000번 제거한 뒤 FUA나 Flush로 완료된 데이터의 비교 오류가 0건이다
- **출처:** S8.9-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `FEAT.HMB_EHM or pre(FEAT.HMB_EHM)` | `HMB.LostIfRemoved == 0` | 증명됨 |

### NVME-FTB-010 부트 파티션 읽기 중의 리셋과 셧다운 금지

**While** 부트 파티션 읽기가 진행 중인 동안, 호스트는 PCI Express 레지스터를 바꾸거나 컨트롤러를 리셋하거나 셧다운을 요청하지 않아야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 읽기는 큐 없이 컨트롤러가 직접 수행하는 전송이므로 도중에 끊기면 부트 이미지가 불완전해진다
- **검증:** 시험: BPINFO.BRS가 01b인 동안 호스트의 PCI 설정 쓰기와 CC.EN 변경과 NSSR 쓰기와 CC.SHN 쓰기가 0건이다
- **출처:** S8.13.1-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(BPINFO.BRS) == 'InProgress'` | `not Host.WritesPciReg and not Host.ResetsCtrl and not HostClearsEn and not ShnRequested` | 증명됨 |

### NVME-FTB-011 부트 파티션 읽기 전의 버퍼 주소 설정

**While** 이번 읽기에 쓸 버퍼 주소를 BPMBL에 쓰지 않은 상태에서, 호스트는 BPRSEL을 써서 부트 파티션 읽기를 시작하지 않는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 상태
- **근거:** BPRSEL을 쓰는 순간 컨트롤러가 BPMBL의 주소로 전송을 시작한다
- **검증:** 시험: 전원 인가 뒤 첫 BPRSEL 쓰기보다 앞서 BPMBL 쓰기가 관찰된다
- **출처:** S8.13.1-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not Host.BpBufferSet` | `not WritesBpRead` | 증명됨 |

### NVME-FTB-012 부트 파티션 이미지의 전송 순서

**When** 부트 파티션에 기록할 이미지의 조각을 Firmware Image Download로 보내면, 호스트는 이미지의 처음부터 빈 곳 없이 이어지는 순서로 보내야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** 컨트롤러는 크기가 큰 이미지를 다시 정렬하지 않고 받은 순서대로 저장할 수 있다
- **검증:** 시험: 첫 조각의 OFST가 0이고 다음 조각의 OFST가 앞 조각의 OFST와 길이를 더한 값과 같다
- **출처:** S8.13.2-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'FwDownload' and Host.SendsBpImage` | `cmd.OFST == Host.BpSent` | 증명됨 |

### NVME-FTB-013 활성 표시 전의 부트 파티션 확인

**While** 마지막으로 기록한 부트 파티션의 내용을 읽어 확인하지 않은 상태에서, 호스트는 그 부트 파티션을 활성으로 표시하는 Firmware Commit을 보내지 않는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 상태
- **근거:** 기록 중에 전원이 끊기면 이전 내용과 새 내용이 섞일 수 있고 그 상태로 활성화하면 부팅할 수 없다
- **검증:** 시험: Commit Action 111b인 Firmware Commit보다 앞서 그 부트 파티션 전체를 읽는 BPRSEL 쓰기가 관찰된다
- **출처:** S8.13.2-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not Host.BpVerified` | `not (cmd.op == 'FwCommit' and cmd.CA == 7)` | 증명됨 |

### NVME-FTB-014 부트 파티션 읽기와 기록의 겹침 회피

**While** 부트 파티션을 바꾸는 Firmware Commit이 완료되지 않았거나 부트 파티션 읽기가 진행 중인 동안, 호스트는 부트 파티션 읽기와 기록이 겹치지 않게 하는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 상태
- **근거:** 컨트롤러가 이전 데이터와 새 데이터를 섞어 돌려줄 수 있다
- **검증:** 시험: Commit Action 110b인 Firmware Commit의 제출과 완료 사이에 BPRSEL 쓰기가 0건이고 BPINFO.BRS가 01b인 동안 제출한 Commit Action 110b인 Firmware Commit도 0건이다
- **출처:** S8.13.2-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Host.BpWriting` | `not WritesBpRead` | 증명됨 |
| C2 | `pre(BPINFO.BRS) == 'InProgress'` | `not (cmd.op == 'FwCommit' and cmd.CA == 6)` | 증명됨 |

### NVME-FTB-015 부트 파티션 보호의 지원

**Where** 부트 파티션과 RPMB를 모두 지원하는 구현인 경우, 컨트롤러는 부트 파티션 보호를 지원해야 한다

- **분류:** 보안 · 필수 · EARS 선택 기능
- **근거:** 보호가 없으면 누구나 Firmware Commit으로 부트 코드를 바꿀 수 있다
- **검증:** 시험: CAP.BPS가 1이고 RPMBS 비트 2:0이 0이 아닌 장치에서 보호를 켜는 장치 구성 블록 쓰기의 결과가 0000h이다
- **출처:** S8.13.3-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.BootPart and IDC.RPMBS_Units > 0` | `Impl.BpProtect` | 증명됨 |

### NVME-FTB-016 잠긴 부트 파티션의 쓰기 거부

**If** 잠겨 있는 부트 파티션의 내용을 바꾸는 Firmware Commit을 받으면, 컨트롤러는 명령을 `BootPartWriteProhibited` 상태로 중단해야 한다

- **분류:** 보안 · 필수 · EARS 이상 상황
- **근거:** 보호를 켠 뒤에는 RPMB로 인증하여 잠금을 푼 호스트만 부트 코드를 바꿀 수 있다
- **검증:** 시험: 부트 파티션 1만 잠근 뒤 Commit Action 110b를 보내면 BPID 1은 1h/1Eh로 끝나고 BPID 0은 성공한다
- **출처:** X8.13.3-A, X5.11.1-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'FwCommit' and cmd.CA == 6 and ((cmd.BPID == 0 and pre(DCB.Bp0Lock)) or (cmd.BPID == 1 and pre(DCB.Bp1Lock)))` | `cqe.status`로 `BootPartWriteProhibited` 보고 | 조건부 증명 |

### NVME-FTB-020 캡처 시점의 상태를 나타내는 Telemetry 영역

**When** 호스트의 요청이나 컨트롤러 스스로의 판단으로 Telemetry 데이터를 캡처하면, 컨트롤러는 해당 로그의 모든 Telemetry Data Area에 캡처한 순간의 컨트롤러 내부 상태를 담아야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 영역마다 다른 시점의 상태가 섞이면 문제의 원인을 가려낼 수 없다
- **검증:** 시험: 표시 값을 바꾸는 시험용 상태를 둔 장치에서 캡처한 세 영역의 표시 값이 모두 캡처 순간의 값과 같다
- **출처:** S8.14-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'GetLogPage' and cmd.LID == 'TelemetryHost' and cmd.CreateTelemetry and Done` | `LOG.TelHost_Data == Ctrl.StateId` | 증명됨 |
| C2 | `LOG.TelCtrl_Captures` | `LOG.TelCtrl_Data == Ctrl.StateId` | 증명됨 |

### NVME-FTB-021 세 Telemetry 영역의 수집

**While** Telemetry Data Area 3의 마지막 블록까지 읽지 않은 상태에서, 호스트는 Telemetry 수집을 마친 것으로 처리하지 않는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 상태
- **근거:** 세 영역은 모두 블록 1에서 시작하여 겹치므로 영역 3의 끝까지 읽어야 세 영역을 모두 얻는다
- **검증:** 시험: 수집마다 읽은 마지막 블록 번호가 Data Area 3 Last Block 이상이다
- **출처:** S8.14-02, S8.14-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Host.TelRead < (pre(LOG.TelCtrl_Area3Last) if Host.TelFromCtrl else pre(LOG.TelHost_Area3Last))` | `not Host.EndsTelemetry` | 증명됨 |

### NVME-FTB-022 수집한 Telemetry의 제조사 전달

**When** Telemetry 데이터를 모두 저장하면, 호스트는 데이터를 컨트롤러의 제조사에 전달하는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 이벤트
- **근거:** 데이터의 형식은 공급사 고유이므로 제조사만 해석할 수 있다
- **검증:** 검사: 호스트 운영 절차에 저장한 Telemetry 파일을 제조사에 보내는 단계가 있다
- **출처:** S8.14-04

**계약 없음 (증명 대상 아님):** 전달은 컨트롤러와 호스트의 인터페이스 밖에서 사람이 하는 일이라 신호로 관찰할 수 없다

### NVME-FTB-023 호스트 요청 캡처의 빠른 완료

**When** 새 캡처를 요청한 Telemetry Host-Initiated 로그의 Get Log Page를 받으면, 컨트롤러는 사용자가 시스템을 다시 시작하기 전에 수집이 끝나도록 명령을 1초 미만 정도로 빨리 완료하는 것이 권고된다

- **분류:** 성능 · 권고 · EARS 이벤트
- **근거:** 이 캡처는 대개 시스템이 멈춘 뒤에 일어나므로 사용자가 곧 전원을 끌 수 있다. 1초 미만은 원문이 든 예이다
- **검증:** 시험: Create Telemetry Host-Initiated Data가 1인 명령 100번의 완료 시간이 모두 1초 미만이다
- **출처:** S8.14-05

**계약 없음 (증명 대상 아님):** 원문의 1초는 예시이며 규격이 완료 시간의 한도를 정하지 않았다

### NVME-FTB-024 읽는 중인 컨트롤러 캡처의 유지

**While** 호스트가 Telemetry Controller-Initiated 로그를 읽기 시작했고 다 읽지 않은 동안, 컨트롤러는 컨트롤러가 캡처한 Telemetry 데이터를 바꾸지 않는 것이 권고된다

- **분류:** 데이터 · 권고 · EARS 상태
- **근거:** 읽는 도중에 바뀌면 호스트가 처음부터 다시 읽어야 한다
- **검증:** 시험: 로그를 한 블록씩 읽는 동안 시작과 끝에 읽은 헤더의 Generation Number가 같다
- **출처:** S8.14-06

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Host.ReadsTelCtrl` | `stable(LOG.TelCtrl_Data) and not LOG.TelCtrl_Captures` | 증명됨 |

### NVME-FTB-030 기본 읽기 복구 수준

**Where** Read Recovery Level을 지원하는 구현인 경우, 컨트롤러는 수준 4를 지원하고 기본값으로 두어야 한다

- **분류:** 기능 · 필수 · EARS 선택 기능
- **근거:** 호스트가 설정하지 않아도 모든 장치가 같은 수준의 보통 복구로 시작한다
- **검증:** 시험: RRLS 비트 4가 1이고 Select 001b인 Get Features가 돌려준 수준이 4이다
- **출처:** S8.16-01, S8.16-03, S5.15.2.2-08

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.RRL` | `(IDC.RRLS // 16) % 2 == 1 and FDEF.RRL_Level == 4` | 증명됨 |

### NVME-FTB-031 가장 적게 복구하는 수준

**Where** Read Recovery Level을 지원하는 구현인 경우, 컨트롤러는 수준 15를 지원하고 이 수준의 오류 복구량을 지원하는 모든 수준 가운데 가장 적게 두어야 한다

- **분류:** 기능 · 필수 · EARS 선택 기능
- **근거:** 다른 사본에서 읽을 수 있는 호스트는 오래 기다리는 것보다 바로 실패하는 것을 원한다
- **검증:** 시험: 복구할 수 없는 오류를 주입한 블록의 읽기 완료 시간이 지원하는 모든 수준 가운데 수준 15에서 가장 짧다
- **출처:** S8.16-02, S8.16-03, S5.15.2.2-08

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.RRL` | `(IDC.RRLS // 32768) % 2 == 1 and implies((IDC.RRLS // pow2(RRL.Obs)) % 2 == 1, RRL.FastFailEffort <= RRL.ObsEffort)` | 증명됨 |

### NVME-FTB-032 읽기 복구 수준의 지원 표시와 설정 기능

**Where** Read Recovery Level을 지원하는 구현인 경우, 컨트롤러는 `IDC.CTRATT_RRL`을 1로 표시하고 Read Recovery Level Config 기능을 지원해야 한다

- **분류:** 인터페이스 · 필수 · EARS 선택 기능
- **근거:** 호스트는 표시를 보고 지원을 확인하고 기능으로 NVM Set마다 수준을 고른다
- **검증:** 시험: CTRATT 비트 3이 1이고 기능 12h의 Get Features와 Set Features가 성공한다
- **출처:** S8.16-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.RRL` | `IDC.CTRATT_RRL and FCAP.RRL_Supported` | 증명됨 |

### NVME-FTB-033 지원하는 읽기 복구 수준의 표시

**Where** Read Recovery Level을 지원하는 구현인 경우, 컨트롤러는 지원하는 수준의 비트만 1인 값을 Read Recovery Levels Supported 필드인 `IDC.RRLS`로 보고해야 한다

- **분류:** 인터페이스 · 필수 · EARS 선택 기능
- **근거:** 호스트는 이 필드에 있는 수준만 고를 수 있고 없는 수준을 고르면 설정이 거부된다
- **검증:** 시험: 수준 0부터 15까지 차례로 설정했을 때 RRLS의 비트가 1인 수준만 성공하고 0인 수준은 0h/02h로 끝난다
- **출처:** S8.16-03, S5.15.2.2-07

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.RRL` | `IDC.RRLS == Impl.RrlMask` | 증명됨 |

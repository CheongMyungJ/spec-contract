<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# NVME-IOD 예약 명령과 Verify·Write·Write Uncorrectable·Write Zeroes

예약 명령의 필드 검사와 보고 자료, Verify의 검사 범위, 쓰기 계열 명령의 기록 결과를 정합니다 (6.10~6.17절).

상태: active · 요구사항 35개 · 계약이 있는 요구사항 35개

## 요구사항

### NVME-IOD-001 Reservation Acquire의 IEKEY 거부

**If** `cmd.IEKEY`가 1인 Reservation Acquire 명령을 받으면, 컨트롤러는 명령을 `InvalidField` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 키 확인을 건너뛰면 등록하지 않은 호스트가 예약을 얻을 수 있다
- **검증:** 시험: 등록된 키를 CRKEY에 담더라도 IEKEY가 1이면 RACQA 000b와 001b와 010b에서 모두 0h/02h로 끝나고 예약이 그대로이다
- **출처:** S6.10-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'ResvAcquire' and cmd.IEKEY` | `cqe.status`로 `InvalidField` 보고 | 조건부 증명 |

### NVME-IOD-002 저장할 수 있는 유지 상태의 현재 값과 저장 값

**Where** 컨트롤러가 Reservation Persistence 기능의 값을 저장할 수 있게 구현한 경우, **When** `cmd.CPTPL`로 유지 상태의 변경을 요청한 Reservation Register 명령이 성공하면, 컨트롤러는 요청한 값을 Reservation Persistence 기능의 현재 값과 저장 값에 모두 적용해야 한다

- **분류:** 데이터 · 필수 · EARS 복합
- **근거:** 저장 값만 남는 리셋 뒤에 유지 상태가 되돌아가면 호스트가 약속받은 예약을 잃는다
- **검증:** 시험: CPTPL 11b로 등록하면 Get Features의 현재 값과 저장 값에서 PTPL이 모두 1이고 10b로 등록하면 모두 0이다
- **출처:** S6.11-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'ResvRegister' and Done and FCAP.ResvPersist_Saveable and cmd.CPTPL == 'Set'` | `FEAT.ResvPersist_PTPL` | 조건부 증명 |
| C2 | `cmd.op == 'ResvRegister' and Done and FCAP.ResvPersist_Saveable and cmd.CPTPL == 'Set' and FV.FID == 'ResvPersist' and FvIsTarget` | `FV.Saved % 2 == 1` | 조건부 증명 |
| C3 | `cmd.op == 'ResvRegister' and Done and FCAP.ResvPersist_Saveable and cmd.CPTPL == 'Clear'` | `not FEAT.ResvPersist_PTPL` | 조건부 증명 |
| C4 | `cmd.op == 'ResvRegister' and Done and FCAP.ResvPersist_Saveable and cmd.CPTPL == 'Clear' and FV.FID == 'ResvPersist' and FvIsTarget` | `FV.Saved % 2 == 0` | 조건부 증명 |

### NVME-IOD-003 현재 키를 무시하는 등록 해제와 교체의 성공

**If** `cmd.IEKEY`가 1인 Reservation Register 명령이 키 교체나 등록된 호스트의 등록 해제를 요청하면, 컨트롤러는 CRKEY를 검사하지 않아 `ResvConflict` 상태로 끝내지 않고 다른 오류가 없으면 명령을 `Success` 상태로 완료해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 키를 잃어버린 호스트도 자신의 등록을 정리할 수 있어야 한다
- **검증:** 시험: 등록된 키와 다른 CRKEY를 담고 IEKEY를 1로 지정한 교체와 등록 해제가 0h/00h로 끝난다. IEKEY가 0이면 같은 명령이 0h/83h로 끝난다
- **출처:** S6.11-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IgnoresCrkey` | `cqe.status`로 `Success` 보고 | 조건부 증명 |
| C2 | `IgnoresCrkey` | `cqe.status != 'ResvConflict'` | 조건부 증명 |

### NVME-IOD-004 예약 해제 요청의 예약 종류

**While** 대상 네임스페이스에 예약이 걸려 있는 상태에서, **When** Reservation Release 명령으로 예약 해제를 요청하면, 호스트는 `cmd.RTYPE`을 현재 예약의 종류와 같은 값으로 지정해야 한다

- **분류:** 인터페이스 · 필수 · EARS 복합
- **근거:** 종류를 함께 확인하면 그사이 다른 예약으로 바뀐 것을 모르고 해제하는 일을 막는다
- **검증:** 시험: 호스트가 보낸 RRELA 000b인 명령의 RTYPE이 직전 Reservation Report의 RTYPE과 같다
- **출처:** S6.12-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(Resv.Type) != 'None' and cmd.op == 'ResvRelease' and cmd.RRELA == 'Release'` | `cmd.RTYPE == pre(Resv.Type)` | 증명됨 |

### NVME-IOD-006 Reservation Release의 IEKEY 거부

**If** `cmd.IEKEY`가 1인 Reservation Release 명령을 받으면, 컨트롤러는 명령을 `InvalidField` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 키 확인을 건너뛰면 등록하지 않은 호스트가 예약을 풀 수 있다
- **검증:** 시험: 등록된 키를 CRKEY에 담더라도 IEKEY가 1이면 RRELA 000b와 001b에서 모두 0h/02h로 끝나고 예약과 등록이 그대로이다
- **출처:** S6.12-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'ResvRelease' and cmd.IEKEY` | `cqe.status`로 `InvalidField` 보고 | 조건부 증명 |

### NVME-IOD-007 식별자 크기와 맞지 않는 예약 보고 형식의 거부

**If** 64비트 Host Identifier를 지정한 컨트롤러가 `cmd.EDS`가 1인 Reservation Report를 받거나 128비트 식별자를 지정한 컨트롤러가 0인 Reservation Report를 받으면, 컨트롤러는 명령을 `HostIdInconsistent` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 형식이 다르면 자료 구조에 식별자를 담을 수 없거나 잘못된 위치에서 읽게 된다
- **검증:** 시험: 64비트 식별자를 설정한 뒤 EDS 1은 0h/18h로 끝나고 EDS 0은 성공한다. 128비트 식별자를 설정한 뒤에는 반대이다
- **출처:** S6.13-01, S6.13-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'ResvReport' and HID.Form == 'Bits64' and cmd.EDS` | `cqe.status`로 `HostIdInconsistent` 보고 | 조건부 증명 |
| C2 | `cmd.op == 'ResvReport' and HID.Form == 'Bits128' and not cmd.EDS` | `cqe.status`로 `HostIdInconsistent` 보고 | 조건부 증명 |

### NVME-IOD-008 예약 세대 번호의 증가와 순환

**When** 등록 명령이나 예약 제거나 선점이 네임스페이스에 연결된 어느 컨트롤러에서든 성공하면, 컨트롤러는 성공한 명령마다 `Resv.GEN`을 1만큼 늘리되 FFFFFFFFh 다음은 0h가 되게 해야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 호스트는 두 번 읽은 GEN을 비교해 그사이 예약 상태가 바뀌었는지 안다
- **검증:** 시험: 다른 컨트롤러에서 등록하면 Reservation Report의 GEN이 1 는다. GEN이 FFFFFFFFh인 상태를 주입하고 등록하면 0h가 된다
- **출처:** S6.13-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `GenSteps > 0` | `Resv.GEN == (pre(Resv.GEN) + GenSteps) % 0x100000000` | 증명됨 |

### NVME-IOD-009 등록 컨트롤러 항목의 컨트롤러 번호

**When** Reservation Report가 등록 컨트롤러 항목을 돌려주면, 컨트롤러는 `Rpt.CNTLID`를 호스트와 연관되지 않은 동적 컨트롤러이면 FFFFh로 하고 그렇지 않으면 그 컨트롤러의 CNTLID로 해야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 동적 컨트롤러는 연결될 때 번호를 받으므로 연관되지 않은 동안에는 번호가 없다
- **검증:** 시험: 동적 컨트롤러로 등록한 호스트의 연결을 끊은 뒤 다른 컨트롤러에서 읽은 보고의 CNTLID가 FFFFh이다. 연결된 컨트롤러의 항목은 Identify Controller의 CNTLID와 같다
- **출처:** S6.13-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RptEntryOut and Rpt.EntryDynamic and not Rpt.EntryAssoc` | `Rpt.CNTLID == 0xFFFF` | 증명됨 |
| C2 | `RptEntryOut and (not Rpt.EntryDynamic or Rpt.EntryAssoc)` | `Rpt.CNTLID == Rpt.EntryCtrl` | 증명됨 |

### NVME-IOD-031 예약 상태 자료 구조의 형식과 크기

**When** Reservation Report 명령이 성공하면, 컨트롤러는 돌려줄 자료 구조를 `cmd.EDS`가 0이면 24바이트 뒤에 컨트롤러마다 24바이트인 항목을 1이면 64바이트 뒤에 컨트롤러마다 64바이트인 항목을 담아 `Rpt.REGCTL`개로 만들어야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 호스트는 REGCTL과 형식만으로 필요한 버퍼 크기와 항목의 위치를 계산한다
- **검증:** 시험: 컨트롤러 세 개가 등록되었을 때 EDS 0의 자료 구조는 96바이트이고 EDS 1은 256바이트이다
- **출처:** X6.13-A, X6.13-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RptOut and not cmd.EDS` | `Rpt.StructDwords == dwords(6 + 6 * Rpt.REGCTL)` | 증명됨 |
| C2 | `RptOut and cmd.EDS` | `Rpt.StructDwords == dwords(16 + 16 * Rpt.REGCTL)` | 증명됨 |

### NVME-IOD-032 예약 보고의 전송량

**When** Reservation Report 명령이 성공하면, 컨트롤러는 자료 구조의 앞부분부터 `cmd.NUMD`가 요청한 양을 전송하되 자료 구조가 더 작으면 자료 구조 전체만 전송해야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** 호스트가 자료 구조의 크기를 모르고 고른 버퍼에 자료 구조 밖의 값이 섞이지 않는다
- **검증:** 시험: 자료 구조가 96바이트일 때 NUMD 5는 처음 24바이트만 전송하고 NUMD 23은 96바이트를 전송하며 NUMD 1023은 96바이트 뒤의 버퍼를 바꾸지 않는다
- **출처:** X6.13-C

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RptOut` | `Rpt.SentDwords == min(cmd.NUMD + 1, Rpt.StructDwords)` | 증명됨 |

### NVME-IOD-033 등록 컨트롤러의 수

**When** Reservation Report 명령이 성공하면, 컨트롤러는 `Rpt.REGCTL`을 네임스페이스의 등록자인 호스트와 연관된 컨트롤러의 수로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 한 호스트가 여러 컨트롤러로 접근하므로 등록한 호스트의 수와 다를 수 있다
- **검증:** 시험: 컨트롤러 두 개를 쓰는 호스트와 하나를 쓰는 호스트가 등록하면 REGCTL이 3이고 항목도 세 개이다
- **출처:** X6.13-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RptOut` | `Rpt.REGCTL == Rpt.RegisteredCtrls` | 증명됨 |

### NVME-IOD-034 보고하는 예약의 종류

**When** Reservation Report 명령이 성공하면, 컨트롤러는 `Rpt.RTYPE`을 예약이 없으면 0h로 예약이 있으면 그 예약의 종류로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 클러스터 소프트웨어는 이 값으로 다른 호스트의 접근 권한을 판단한다
- **검증:** 시험: 예약이 없는 네임스페이스에서 RTYPE이 0h이고 종류 1h부터 6h까지를 각각 얻은 뒤의 RTYPE이 얻은 종류와 같다
- **출처:** X6.13-D

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RptOut` | `Rpt.RTYPE == pre(Resv.Type)` | 증명됨 |

### NVME-IOD-035 보고하는 전원 차단 후 유지 상태

**When** Reservation Report 명령이 성공하면, 컨트롤러는 `Rpt.PTPLS`를 네임스페이스의 예약과 등록이 전원 차단 뒤에도 유지되면 1로 유지되지 않으면 0으로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 호스트는 전원이 돌아온 뒤 다시 등록해야 하는지 이 값으로 안다
- **검증:** 시험: PTPL을 1로 설정한 뒤와 0으로 설정한 뒤의 PTPLS가 각각 1과 0이다
- **출처:** X6.13-E

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RptOut` | `Rpt.PTPLS == pre(FEAT.ResvPersist_PTPL)` | 증명됨 |

### NVME-IOD-036 등록 컨트롤러 항목의 예약 보유 표시

**When** Reservation Report가 등록 컨트롤러 항목을 돌려주면, 컨트롤러는 RCSTS 비트 0을 그 컨트롤러와 연관된 호스트가 예약을 보유하면 1로 보유하지 않으면 0으로 해야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 다른 호스트가 예약의 보유자를 찾아 선점할지 정한다
- **검증:** 시험: 두 호스트가 등록하고 한 호스트가 종류 1h의 예약을 얻으면 그 호스트의 컨트롤러 항목만 RCSTS 비트 0이 1이다. 종류 5h이면 모든 항목이 1이다
- **출처:** X6.13-F

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RptEntryOut` | `Rpt.RCSTS_Holds == Rpt.EntryHolds` | 증명됨 |

### NVME-IOD-037 등록 컨트롤러 항목의 식별자와 예약 키

**When** Reservation Report가 등록 컨트롤러 항목을 돌려주면, 컨트롤러는 HOSTID를 그 컨트롤러의 Host Identifier로 RKEY를 그 컨트롤러와 연관된 호스트의 예약 키로 해야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 선점하려는 호스트는 이 키를 PRKEY로 쓴다
- **검증:** 시험: 서로 다른 식별자와 키로 등록한 두 호스트의 항목이 각각 설정한 Host Identifier와 등록한 키를 담는다. 64비트와 128비트 식별자에서 모두 확인한다
- **출처:** X6.13-F

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RptEntryOut` | `Rpt.HOSTID == Rpt.EntryHostId and Rpt.RKEY == Rpt.EntryKey` | 증명됨 |

### NVME-IOD-010 Verify의 보호 정보 검사

**Where** 대상 네임스페이스가 보호 정보를 쓰도록 포맷된 경우, **When** PRCHK 비트가 하나라도 1인 Verify 명령이 태그 값이 검사를 끄지 않는 블록을 지정하면, 컨트롤러는 명령을 성공으로 완료하기 전에 하는 메타데이터 무결성 검사에 PRCHK가 고른 Guard와 Application Tag와 유형 1과 2의 Reference Tag를 포함해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 매체의 오류 정정 코드가 맞더라도 보호 정보가 틀린 블록은 Read에서 실패한다
- **검증:** 시험: 유형 1에서 Reference Tag를 틀리게 기록한 블록을 PRCHK 001b로 검증하면 성공하지 않고 000b로 검증하면 보호 정보 오류로 끝나지 않는다
- **출처:** S6.14-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'Verify' and IDNS.PI != 'None' and cmd.PRCHK_Guard and not Pi.Escaped and Done` | `Pi.ChecksGuard` | 증명됨 |
| C2 | `cmd.op == 'Verify' and IDNS.PI != 'None' and cmd.PRCHK_App and not Pi.Escaped and Done` | `Pi.ChecksApp` | 증명됨 |
| C3 | `cmd.op == 'Verify' and IDNS.PI in {'Type1','Type2'} and cmd.PRCHK_Ref and not Pi.Escaped and Done` | `Pi.ChecksRef` | 증명됨 |

### NVME-IOD-011 읽을 수 없는 블록에 대한 Verify의 실패

**If** Verify가 지정한 블록을 Read로 읽었다면 매체나 데이터 무결성 오류가 반환될 상태이면, 컨트롤러는 명령을 `UnrecoveredRead` 또는 `GuardCheck` 또는 `AppTagCheck` 또는 `RefTagCheck` 또는 `AccessDenied` 상태로 완료해야 한다

- **분류:** 신뢰성 · 필수 · EARS 이상 상황
- **근거:** Verify가 성공한 블록을 읽을 수 없으면 검증의 의미가 없다
- **검증:** 시험: Write Uncorrectable을 한 블록과 보호 정보를 틀리게 기록한 블록을 각각 포함한 Verify가 상태 종류 2h의 오류로 끝난다. Read와 같은 코드일 필요는 없다
- **출처:** S6.14-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'Verify' and Vfy.ReadFails` | `cqe.status`로 `UnrecoveredRead` 보고 | 조건부 증명 |
| C2 | `cmd.op == 'Verify' and Vfy.ReadFails` | `cqe.status`로 `GuardCheck` 보고 | 조건부 증명 |
| C3 | `cmd.op == 'Verify' and Vfy.ReadFails` | `cqe.status`로 `AppTagCheck` 보고 | 조건부 증명 |
| C4 | `cmd.op == 'Verify' and Vfy.ReadFails` | `cqe.status`로 `RefTagCheck` 보고 | 조건부 증명 |
| C5 | `cmd.op == 'Verify' and Vfy.ReadFails` | `cqe.status`로 `AccessDenied` 보고 | 조건부 증명 |

### NVME-IOD-012 Read와 Verify에서 같은 LR의 효과

컨트롤러는 LR이 1인 Verify의 오류 복구에 LR이 1인 Read와 같은 한도를 적용해야 한다

- **분류:** 성능 · 필수 · EARS 상시
- **근거:** 호스트는 Verify로 확인한 블록을 같은 시간 제한으로 읽을 수 있다고 기대한다
- **검증:** 시험: 오류를 주입한 같은 블록에 LR 1로 보낸 Read와 Verify가 오류 복구 기록에서 같은 복구 단계를 거치고 끝난다
- **출처:** S6.14-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `Impl.LrLimitVerify == Impl.LrLimitRead` | 증명됨 |

### NVME-IOD-030 성공한 Verify가 검사한 범위

**When** Verify 명령이 성공하면, 컨트롤러는 명령이 지정한 모든 논리 블록의 저장된 정보를 검사했어야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 일부만 검사하고 성공을 알리면 호스트가 검사하지 않은 블록도 온전하다고 믿는다
- **검증:** 시험: 256블록 가운데 마지막 블록만 읽을 수 없게 만든 뒤 전체를 지정한 Verify가 성공하지 않는다
- **출처:** X6.14-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'Verify' and Done` | `Vfy.CheckedBlocks == cmd.NLB + 1` | 증명됨 |

### NVME-IOD-014 FUA를 지정한 Verify

**If** `cmd.FUA`가 1인 Verify 명령을 처리하면, 컨트롤러는 지정한 데이터와 메타데이터를 휘발성 캐시에서 비휘발성 매체로 먼저 기록하고 매체에 기록된 값을 검증해야 한다

- **분류:** 신뢰성 · 필수 · EARS 이상 상황
- **근거:** 캐시의 복사본을 검증해도 매체에 남을 데이터가 온전한지 알 수 없다
- **검증:** 시험: 캐시를 켜고 FUA 0으로 쓴 블록에 FUA 1인 Verify를 보내 성공한 직후 전원을 끊어도 다시 켠 뒤 새 데이터가 읽힌다
- **출처:** S6.14-07

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `VerifyRan and cmd.FUA` | `Fua.Unsaved == 0 and Fua.ReadFrom == 'Media'` | 증명됨 |

### NVME-IOD-015 Verify의 PRACT 거부

**If** 네임스페이스가 보호 정보를 쓰는지와 관계없이 `cmd.PRACT`가 1인 Verify 명령을 받으면, 컨트롤러는 명령을 `InvalidField` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 호스트에 데이터를 보내지 않는 명령에는 보호 정보를 떼어 낼 대상이 없다
- **검증:** 시험: 보호 정보가 있는 네임스페이스와 없는 네임스페이스에서 PRACT가 1인 Verify가 모두 0h/02h로 끝난다
- **출처:** S6.14-08

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'Verify' and cmd.PRACT` | `cqe.status`로 `InvalidField` 보고 | 조건부 증명 |

### NVME-IOD-016 FUA를 지정한 쓰기의 완료 시점

**If** `cmd.FUA`가 1인 Write나 Write Zeroes 명령을 성공으로 완료하면, 컨트롤러는 완료 큐 항목을 게시하기 전에 명령의 데이터와 메타데이터를 모두 비휘발성 매체에 기록해야 한다

- **분류:** 신뢰성 · 필수 · EARS 이상 상황
- **근거:** 호스트는 완료를 받은 순간부터 전원이 끊겨도 데이터가 남는다고 믿는다
- **검증:** 시험: 캐시를 켜고 FUA 1로 보낸 256블록 Write와 Write Zeroes의 완료를 받은 직후 전원을 끊어도 다시 켠 뒤 모든 블록이 새 값으로 읽힌다
- **출처:** S6.15-03, S6.17-12

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op in {'Write','WriteZeroes'} and cmd.FUA and Done` | `Fua.PendingAtCqe == 0` | 증명됨 |

### NVME-IOD-017 쓰기 보호된 네임스페이스의 쓰기 거부

**While** 대상 네임스페이스가 쓰기 보호된 동안, **If** Write나 Write Uncorrectable이나 Write Zeroes 명령을 받으면, 컨트롤러는 명령을 `NsWriteProtected` 상태로 중단해야 한다

- **분류:** 보안 · 필수 · EARS 복합
- **근거:** 쓰기 보호는 부팅 이미지처럼 바뀌면 안 되는 데이터를 지킨다
- **검증:** 시험: 쓰기 보호 상태 세 가지마다 세 명령이 모두 0h/20h로 끝나고 지정한 블록의 데이터가 그대로이다
- **출처:** S6.15.1-02, S6.16.1-03, S6.17.1-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `WritesBlocks and cmd.NsidKind == 'Active' and pre(NS.WPS) != 'None'` | `cqe.status`로 `NsWriteProtected` 보고 | 조건부 증명 |

### NVME-IOD-018 쓰기 명령에 쓰지 않는 읽기 전용 상태

**If** 매체가 읽기 전용인 원인이 네임스페이스의 쓰기 보호뿐이면, 컨트롤러는 Write와 Write Uncorrectable과 Write Zeroes 명령을 `WriteToReadOnly` 상태로 완료하지 않아야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 이 상태는 매체 자체가 읽기 전용이 된 경우에 쓰므로 호스트가 장치를 교체하게 만든다
- **검증:** 시험: 쓰기 보호만 설정한 네임스페이스에 보낸 세 명령이 1h/82h로 끝나지 않는다
- **출처:** S6.15.1-03, S6.16.1-01, S6.17-14

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `WritesBlocks and Media.RoCause == 'WriteProtection'` | `cqe.status != 'WriteToReadOnly'` | 조건부 증명 |

### NVME-IOD-019 Write Uncorrectable로 표시한 블록의 읽기

**If** 마지막으로 기록한 명령이 Write Uncorrectable인 블록이 Read 명령의 범위에 있으면, 컨트롤러는 명령을 `UnrecoveredRead` 상태로 완료해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 호스트가 믿을 수 없다고 표시한 데이터를 정상 데이터로 돌려주지 않는다
- **검증:** 시험: 8블록 가운데 하나에 Write Uncorrectable을 하면 그 8블록 Read가 2h/81h로 끝난다. 그 블록에 Write를 한 뒤에는 Read가 성공한다
- **출처:** 파생: 6.16절은 이 명령으로 표시한 블록을 읽으면 Unrecovered Read Error로 실패하고 그 블록에 다시 쓰면 표시가 지워진다고 적었다

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'Read' and IoHasLba and Lba.LastWriteUnc` | `cqe.status`로 `UnrecoveredRead` 보고 | 조건부 증명 |

### NVME-IOD-020 Write Zeroes가 기록하는 값

**When** Write Zeroes 명령이 성공하면, 컨트롤러는 지정한 모든 블록의 데이터와 보호 정보가 아닌 메타데이터를 모든 바이트가 0h인 값으로 만들어야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 호스트가 0으로 채운 버퍼를 전송하지 않고도 블록을 초기화할 수 있다
- **검증:** 시험: 무작위 데이터와 메타데이터를 쓴 8블록에 Write Zeroes를 한 뒤 읽으면 데이터와 보호 정보를 뺀 메타데이터의 모든 바이트가 0h이다
- **출처:** S6.17-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `WzOnLba` | `Wz.Data == 'Zeroes'` | 증명됨 |

### NVME-IOD-021 PRACT가 0인 Write Zeroes의 보호 정보

**Where** 대상 네임스페이스가 보호 정보를 쓰도록 포맷된 경우, **When** `cmd.PRACT`가 0인 Write Zeroes 명령이 성공하면, 컨트롤러는 지정한 모든 블록의 Guard와 Application Tag와 Reference Tag를 0으로 기록해야 한다

- **분류:** 데이터 · 필수 · EARS 복합
- **근거:** 호스트가 0으로 채운 보호 정보를 직접 보낸 것과 결과가 같아야 한다
- **검증:** 시험: PRACT 0과 DEAC 0으로 Write Zeroes를 한 블록을 PRACT 0과 PRCHK 000b로 읽으면 보호 정보 8바이트가 모두 0h이다
- **출처:** S6.17-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `WzOnLba and IDNS.PI != 'None' and not cmd.PRACT and not WzDeallocForm` | `Wz.Guard == 'Zero' and Wz.App == 0 and Wz.Ref == 0` | 증명됨 |

### NVME-IOD-022 PRACT가 1인 Write Zeroes의 보호 정보

**Where** 대상 네임스페이스가 보호 정보를 쓰도록 포맷된 경우, **When** `cmd.PRACT`가 1인 Write Zeroes 명령이 성공하면, 컨트롤러는 DPS가 정한 유형과 ILBRT와 LBAT로 만든 보호 정보를 지정한 모든 블록에 기록해야 한다

- **분류:** 데이터 · 필수 · EARS 복합
- **근거:** 나중에 보호 정보를 검사하며 읽어도 통과해야 한다
- **검증:** 시험: 유형 1과 2에서 PRACT 1과 DEAC 0으로 Write Zeroes를 한 8블록을 PRCHK 111b와 같은 ILBRT와 LBAT로 읽으면 성공하고 블록마다 Reference Tag가 1씩 는다
- **출처:** S6.17-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `WzOnLba and IDNS.PI != 'None' and cmd.PRACT and not WzDeallocForm` | `Wz.Guard == 'Crc' and Wz.App == cmd.LBAT` | 증명됨 |
| C2 | `WzOnLba and IDNS.PI in {'Type1','Type2'} and cmd.PRACT and not WzDeallocForm` | `blocks(Wz.Ref) == (cmd.InitRefTag + Lba.Addr - cmd.SLBA) % 0x100000000` | 증명됨 |

### NVME-IOD-023 Write Zeroes 뒤에 읽는 값

**If** 성공한 Write Zeroes가 기록한 뒤로 쓰기 명령(실패한 것도 듦)과 다른 명령의 할당 해제와 포맷과 Sanitize와 캐시 손실이 없었던 블록을 읽는 Read가 성공하면, 컨트롤러는 그 Write Zeroes가 블록을 할당 해제했는지와 관계없이 그 블록의 데이터와 보호 정보를 뺀 메타데이터를 모든 바이트가 0h인 값으로 돌려주어야 한다

- **분류:** 신뢰성 · 필수 · EARS 이상 상황
- **근거:** 할당 해제는 구현의 선택이므로 호스트가 읽는 값이 그 선택에 따라 달라지면 안 된다
- **검증:** 시험: DEAC 0과 DEAC 1로 Write Zeroes를 한 블록을 바로 읽을 때와 리셋 뒤에 읽을 때 모두 0h만 나온다. 그 블록에 Write를 한 뒤에는 쓴 데이터가 나온다
- **출처:** S6.17-04, S6.17-05, S6.17-07

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `ReadsWz` | `Lba.ReadValue == 'Zeroes'` | 증명됨 |

### NVME-IOD-024 할당 해제를 요청한 Write Zeroes

**Where** 네임스페이스가 할당 해제된 블록을 0h로 읽게 할 수 있고 `IDNS.DLFEAT_WzDealloc`이 1인 경우, **If** `cmd.DEAC`가 1인 Write Zeroes 명령이 성공하면, 컨트롤러는 지정한 모든 블록을 할당 해제하는 것이 권고된다

- **분류:** 성능 · 권고 · EARS 복합
- **근거:** 0만 담은 블록의 매체 공간을 다른 데이터에 쓸 수 있다
- **검증:** 시험: DLFEAT가 09h이고 THINP가 1인 네임스페이스에 쓴 1,000블록에 DEAC 1로 Write Zeroes를 하면 NUSE가 1,000 준다
- **출처:** S6.17-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `WzOnLba and WzDeallocForm and IDNS.DLFEAT_WzDealloc` | `Lba.Deallocs` | 조건부 증명 |

### NVME-IOD-025 요청하지 않은 할당 해제의 허용

**Where** 네임스페이스가 할당 해제된 블록을 0h로 읽게 할 수 있는 경우, **If** `cmd.DEAC`가 0인 Write Zeroes 명령이 성공하면, 컨트롤러는 지정한 블록을 할당 해제할 수 있다

- **분류:** 성능 · 허용 · EARS 복합
- **근거:** 읽히는 값이 같으면 매체에 0을 기록할지는 구현이 정해도 된다
- **검증:** 검사: DLFEAT 비트 2:0이 001b인 네임스페이스에서 DEAC 0인 명령 뒤에 NUSE가 줄어도 규격 위반으로 판정하지 않는다
- **출처:** S6.17-07

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `WzOnLba and Impl.DeallocZeroes and not cmd.DEAC` | `Lba.Deallocs` 허용 | 증명됨 |

### NVME-IOD-026 할당 해제를 요청한 Write Zeroes 뒤의 보호 정보

**Where** 네임스페이스가 할당 해제된 블록을 0h로 읽게 할 수 있고 보호 정보를 쓰도록 포맷된 경우, **If** 성공한 DEAC가 1인 Write Zeroes가 기록한 뒤로 쓰기 명령(실패한 것도 듦)과 다른 명령의 할당 해제와 포맷과 Sanitize와 캐시 손실이 없었던 블록의 보호 정보를 Read가 돌려주면, 컨트롤러는 Guard를 DLFEAT 비트 4에 따라 FFFFh나 CRC로 하고 Application Tag를 FFFFh로 Reference Tag를 FFFFFFFFh로 돌려주어야 한다

- **분류:** 데이터 · 필수 · EARS 복합
- **근거:** 호스트가 실제 할당 해제 여부를 모르고도 보호 정보를 예측할 수 있다
- **검증:** 시험: DEAC 1로 Write Zeroes를 한 블록을 PRACT 0으로 읽으면 Application Tag가 FFFFh이고 Reference Tag가 FFFFFFFFh이며 Guard는 DLFEAT 비트 4가 0이면 FFFFh이고 1이면 0h로 채운 블록의 CRC이다
- **출처:** S6.17-06

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `ReadsWz and Impl.DeallocZeroes and Lba.WzDeac and PiReturned` | `Lba.ReadApp == 0xFFFF and Lba.ReadRef == 0xFFFFFFFF` | 증명됨 |
| C2 | `ReadsWz and Impl.DeallocZeroes and Lba.WzDeac and PiReturned and IDNS.DLFEAT_GuardCrc` | `Lba.ReadGuard == 'Crc'` | 증명됨 |
| C3 | `ReadsWz and Impl.DeallocZeroes and Lba.WzDeac and PiReturned and not IDNS.DLFEAT_GuardCrc` | `Lba.ReadGuard == 'AllOnes'` | 증명됨 |

### NVME-IOD-027 할당 해제를 요청하지 않은 Write Zeroes 뒤의 보호 정보

**Where** 네임스페이스가 할당 해제된 블록을 0h로 읽게 할 수 있고 보호 정보를 쓰도록 포맷된 경우, **If** 성공한 DEAC가 0인 Write Zeroes가 기록한 뒤로 쓰기 명령(실패한 것도 듦)과 다른 명령의 할당 해제와 포맷과 Sanitize와 캐시 손실이 없었던 블록의 보호 정보를 Read가 돌려주면, 컨트롤러는 그 Write Zeroes가 블록을 할당 해제했더라도 그 명령의 PRACT가 0이면 모두 0h인 보호 정보를 1이면 ILBRT와 LBAT로 만든 보호 정보를 돌려주어야 한다

- **분류:** 데이터 · 필수 · EARS 복합
- **근거:** 호스트가 요청하지 않은 할당 해제 때문에 자신이 정한 태그를 잃으면 안 된다
- **검증:** 시험: DEAC 0으로 Write Zeroes를 한 블록을 PRACT 0으로 읽으면 PRACT 0이었던 블록은 보호 정보 8바이트가 0h이고 PRACT 1이었던 블록은 CRC와 LBAT와 계산한 참조 태그이다
- **출처:** S6.17-08

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `ReadsWz and Impl.DeallocZeroes and not Lba.WzDeac and not Lba.WzPract and PiReturned` | `Lba.ReadGuard == 'Zero' and Lba.ReadApp == 0 and Lba.ReadRef == 0` | 증명됨 |
| C2 | `ReadsWz and Impl.DeallocZeroes and not Lba.WzDeac and Lba.WzPract and PiReturned` | `Lba.ReadGuard == 'Crc' and Lba.ReadApp == Lba.WzLbat` | 증명됨 |
| C3 | `ReadsWz and Impl.DeallocZeroes and not Lba.WzDeac and Lba.WzPract and PiReturned and IDNS.PI in {'Type1','Type2'}` | `Lba.ReadRef == Lba.WzRefTag` | 증명됨 |

### NVME-IOD-028 Write Zeroes의 PRCHK 필드

**When** Write Zeroes 명령을 보내면, 호스트는 PRCHK의 세 비트를 모두 0으로 지정해야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** 호스트가 보낸 보호 정보가 없으므로 검사할 값이 없다
- **검증:** 시험: 호스트가 보낸 모든 Write Zeroes 명령의 CDW12 비트 28:26이 000b이다
- **출처:** S6.17-13

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'WriteZeroes'` | `not cmd.PRCHK_Guard and not cmd.PRCHK_App and not cmd.PRCHK_Ref` | 조건부 증명 |

### NVME-IOD-029 0h로 읽게 할 수 없는 블록의 할당 해제 금지

**Where** 네임스페이스가 할당 해제된 블록을 0h로 읽게 할 수 없는 경우, **When** Write Zeroes 명령을 처리하면, 컨트롤러는 `cmd.DEAC`의 값과 관계없이 지정한 블록을 할당 해제하지 않아야 한다

- **분류:** 신뢰성 · 필수 · EARS 복합
- **근거:** 할당 해제하면 0h가 아닌 값이 읽혀 이 명령의 약속을 어긴다
- **검증:** 시험: DLFEAT 비트 2:0이 010b인 네임스페이스에 DEAC 1로 Write Zeroes를 해도 NUSE가 줄지 않고 읽은 값이 0h이다. DULBE를 켠 Read가 2h/87h로 끝나지 않는다
- **출처:** S6.17-09

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'WriteZeroes' and IoHasLba and not Impl.DeallocZeroes` | `not Lba.Deallocs` | 조건부 증명 |

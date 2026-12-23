<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# NVME-RPMB 재전송 방지 메모리 블록

RPMB의 인증 키와 쓰기 카운터와 인증된 쓰기의 검사 순서, 장치 구성 블록이 정하는 부트 파티션 보호와 쓰기 보호 인증을 정합니다 (8.10절, 8.13.3절).

상태: active · 요구사항 48개 · 계약이 있는 요구사항 47개

## 요구사항

### NVME-FTB-040 인증 키 프로그래밍의 환경

**When** 인증 키를 프로그램하면, 호스트는 제조 공정처럼 안전한 환경에서 수행하는 것이 권고된다

- **분류:** 보안 · 권고 · EARS 이벤트
- **근거:** 키가 없는 동안에는 상대를 인증할 수 없어 키가 평문으로 전달된다
- **검증:** 검사: 키 프로그래밍 단계가 접근을 통제하는 제조 공정이나 이에 준하는 장소의 절차서에 있다
- **출처:** S8.10-01

**계약 없음 (증명 대상 아님):** 물리적 환경의 안전성은 명령이나 레지스터로 관찰할 수 없다

### NVME-FTB-041 RPMB 명령의 NSID

**When** RPMB에 접근하는 Security Send나 Security Receive를 보내면, 호스트는 `cmd.NSID`를 0h로 채워야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** RPMB는 어떤 네임스페이스에도 속하지 않는다
- **검증:** 시험: SECP가 EAh인 모든 Security Send와 Receive의 NSID가 0h이다
- **출처:** S8.10-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RpmbCmd` | `cmd.NSID == 0` | 조건부 증명 |

### NVME-FTB-042 한 번에 하나의 RPMB 명령

**While** 어떤 RPMB 대상에 보낸 명령이 완료되지 않은 동안, 호스트는 같은 대상에 다른 Security Send나 Security Receive를 보내지 않는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 상태
- **근거:** 컨트롤러는 명령을 순서대로 처리한다고 보장하지 않으므로 요청과 응답의 짝이 어긋날 수 있다
- **검증:** 시험: 대상마다 앞 명령의 완료 뒤에만 다음 RPMB 명령의 제출이 관찰된다
- **출처:** S8.10-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Host.RpmbOutstanding > 0` | `not RpmbObsCmd` | 조건부 증명 |

### NVME-FTB-043 RPMB 대상 번호의 일치 확인

**If** RPMB 데이터 프레임의 대상 번호가 명령의 `cmd.NSSF`와 다르면, 컨트롤러는 명령을 `InvalidField` 상태로 중단해야 한다

- **분류:** 인터페이스 · 필수 · EARS 이상 상황
- **근거:** 두 값이 다르면 어느 대상의 키로 인증할지 알 수 없다
- **검증:** 시험: NSSF가 0이고 프레임의 바이트 223이 1인 Security Send가 0h/02h로 끝난다
- **출처:** S8.10-14

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RpmbCmd and Frame.Target != cmd.NSSF` | `cqe.status`로 `InvalidField` 보고 | 조건부 증명 |

### NVME-FTB-044 처리가 끝나기 전의 성공 완료 금지

**While** 명령이 요청한 RPMB 요청이나 응답의 처리가 끝나지 않은 동안, 컨트롤러는 RPMB에 접근하는 Security Send나 Security Receive를 성공으로 완료하지 않아야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 호스트는 성공 완료를 보고 다음 단계의 명령을 보낸다
- **검증:** 시험: 쓰기 요청의 완료 직후 전원을 차단해도 카운터와 데이터가 요청 처리 뒤의 값이다
- **출처:** S8.10-15

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RpmbCmd and not RPMB.OpFinished` | `not Done` | 조건부 증명 |

### NVME-FTB-045 결과와 관계없는 쓰기 요청의 성공 완료

**When** 인증된 데이터 쓰기나 장치 구성 블록 쓰기의 처리가 끝나고 Security Send 자체에 다른 오류가 없으면, 컨트롤러는 쓰기의 결과와 관계없이 Security Send를 `Success` 상태로 완료해야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** 쓰기의 성공 여부는 인증된 결과 프레임으로만 알린다
- **검증:** 시험: MAC이 틀린 쓰기 요청의 Security Send가 0h/00h로 끝나고 이어서 읽은 결과가 0002h이다
- **출처:** X8.10.2.3-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `(DataWriteReq or DcbWriteReq) and RPMB.OpFinished` | `cqe.status`로 `Success` 보고 | 조건부 증명 |

### NVME-FTB-046 인증 키의 프로그래밍

**When** 인증 키가 없는 대상에 보낸 키 프로그래밍 요청의 처리가 끝나고 키가 매체에 기록되면, 컨트롤러는 그 대상에 요청의 인증 키를 저장하고 결과를 `Successful`로 정해야 한다

- **분류:** 보안 · 필수 · EARS 이벤트
- **근거:** 이 키가 이후의 모든 읽기와 쓰기를 서명하는 공유 비밀이 된다
- **검증:** 시험: 키를 프로그램한 뒤 같은 키로 서명한 쓰기의 결과가 0000h이다
- **출처:** X8.10-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `KeyWrite and Done and not pre(RPMB.KeySet) and RPMB.Media == 'Ok'` | `RPMB.KeySet and RPMB.Key == Frame.Key and RPMB.Result == 'Successful'` | 증명됨 |

### NVME-FTB-047 인증 키의 한 번 쓰기

**While** 대상에 인증 키가 프로그램되어 있는 동안, 컨트롤러는 인증 키를 지우거나 다른 키로 바꾸지 않아야 한다

- **분류:** 보안 · 필수 · EARS 상태
- **근거:** 키를 지우거나 바꿀 수 있으면 공격자가 자신의 키로 인증할 수 있다
- **검증:** 시험: 키를 프로그램한 뒤 다른 키의 프로그래밍과 네 종류의 리셋과 Sanitize를 해도 처음 키로 서명한 쓰기만 성공한다
- **출처:** X8.10-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(RPMB.KeySet)` | `RPMB.KeySet and stable(RPMB.Key)` | 증명됨 |

### NVME-FTB-048 인증 키가 없을 때의 결과

**While** 대상에 인증 키가 프로그램되지 않은 상태에서, **When** 그 대상에 보낸 요청의 처리가 인증 키를 프로그램하지 않은 채 끝나면, 컨트롤러는 결과를 `KeyNotSet`으로 정해야 한다

- **분류:** 인터페이스 · 필수 · EARS 복합
- **근거:** 키가 프로그램될 때까지 유효한 결과는 이 값뿐이다
- **검증:** 시험: 키가 없는 대상에서 카운터 읽기와 데이터 쓰기의 결과 필드 비트 6:0이 07h이다
- **출처:** X8.10-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RpmbSend and Done and not pre(RPMB.KeySet) and not RPMB.KeySet` | `RPMB.Result == 'KeyNotSet'` | 증명됨 |

### NVME-FTB-049 키 프로그래밍 뒤의 키 없음 결과 금지

**While** 대상에 인증 키가 프로그램되어 있는 동안, 컨트롤러는 결과로 `KeyNotSet`을 쓰지 않아야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 호스트가 키가 지워졌다고 잘못 판단하지 않게 한다
- **검증:** 시험: 키를 프로그램한 뒤 모든 요청 종류와 오류 주입에서 결과 필드 비트 6:0이 07h인 응답이 0건이다
- **출처:** S8.10-12

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RPMB.KeySet` | `RPMB.Result != 'KeyNotSet'` | 증명됨 |

### NVME-FTB-050 만료된 쓰기 카운터의 쓰기 거부

**If** 인증 키가 있고 `RPMB.Counter`가 FFFFFFFFh인 대상에 보낸 인증된 데이터 쓰기를 처리하면, 컨트롤러는 다른 검사보다 먼저 결과를 `WriteFailure`로 정해야 한다

- **분류:** 보안 · 필수 · EARS 이상 상황
- **근거:** 카운터를 더 늘릴 수 없으면 재전송된 요청을 가려낼 수 없다
- **검증:** 시험: 카운터를 최댓값으로 만든 시험 장치에서 주소와 MAC이 틀린 쓰기의 결과도 비트 6:0이 05h이다
- **출처:** X8.10.2.3-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `DataWriteDone and pre(RPMB.Counter) == 0xFFFFFFFF` | `RPMB.Result == 'WriteFailure'` | 증명됨 |

### NVME-FTB-051 인증된 쓰기의 주소 검사

**If** 인증 키가 있고 카운터가 만료되지 않은 대상에 보낸 인증된 데이터 쓰기의 주소가 잘못되면, 컨트롤러는 결과를 `AddrFailure`로 정해야 한다

- **분류:** 인터페이스 · 필수 · EARS 이상 상황
- **근거:** 주소 오류는 인증보다 먼저 검사하므로 호스트가 MAC을 고칠 필요가 없음을 안다
- **검증:** 시험: 범위를 벗어난 주소와 틀린 MAC을 함께 보낸 쓰기의 결과가 0004h이다
- **출처:** X8.10.2.3-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `DataWriteDone and pre(RPMB.Counter) < 0xFFFFFFFF and not RPMB.AddrOk` | `RPMB.Result == 'AddrFailure'` | 증명됨 |

### NVME-FTB-052 인증된 쓰기의 MAC 검사

**If** 인증 키가 있고 카운터가 만료되지 않은 대상에 보냈고 주소가 맞는 인증된 데이터 쓰기의 MAC이 컨트롤러가 계산한 값과 다르면, 컨트롤러는 결과를 `AuthFailure`로 정해야 한다

- **분류:** 보안 · 필수 · EARS 이상 상황
- **근거:** 키를 모르는 상대의 쓰기를 막는다
- **검증:** 시험: 데이터 한 비트를 바꾼 쓰기의 결과가 0002h이고 카운터가 그대로이다
- **출처:** X8.10.2.3-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `DataWriteDone and pre(RPMB.Counter) < 0xFFFFFFFF and RPMB.AddrOk and not RPMB.MacOk` | `RPMB.Result == 'AuthFailure'` | 증명됨 |

### NVME-FTB-053 인증된 쓰기의 카운터 검사

**If** 인증 키가 있고 카운터가 만료되지 않은 대상에 보냈고 주소와 MAC이 모두 맞는 인증된 데이터 쓰기의 `Frame.Counter`가 대상의 쓰기 카운터와 다르면, 컨트롤러는 결과를 `CounterFailure`로 정해야 한다

- **분류:** 보안 · 필수 · EARS 이상 상황
- **근거:** 가로챈 요청을 다시 보내는 공격은 이 검사에서만 드러난다
- **검증:** 시험: 성공한 쓰기 프레임을 그대로 다시 보내면 결과가 0003h이고 데이터가 바뀌지 않는다
- **출처:** X8.10.2.3-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `DataWriteDone and pre(RPMB.Counter) < 0xFFFFFFFF and RPMB.AddrOk and RPMB.MacOk and Frame.Counter != pre(RPMB.Counter)` | `RPMB.Result == 'CounterFailure'` | 증명됨 |

### NVME-FTB-054 인증된 쓰기의 반영

**When** 인증 키가 있는 대상에서 카운터 만료와 주소와 MAC과 카운터 일치의 네 가지 검사를 모두 통과한 인증된 데이터 쓰기가 매체에 기록되면, 컨트롤러는 요청한 주소에 데이터를 저장하고 쓰기 카운터를 1만큼 늘리고 결과를 `Successful`로 정해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 카운터가 늘어야 같은 프레임을 다시 쓸 수 없다
- **검증:** 시험: 쓰기를 10번 하면 카운터가 정확히 10만큼 늘고 읽은 데이터가 마지막 쓰기와 같다
- **출처:** X8.10.2.3-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `DataWriteDone and DataWriteValid and RPMB.Media == 'Ok'` | `RPMB.DataStored and RPMB.Counter == pre(RPMB.Counter) + 1 and RPMB.Result == 'Successful'` | 증명됨 |

### NVME-FTB-055 매체 기록에 실패한 쓰기의 결과

**If** 인증 키가 있는 대상에서 네 가지 검사를 모두 통과한 인증된 데이터 쓰기를 매체에 기록하지 못하면, 컨트롤러는 결과를 기록 실패이면 `WriteFailure`로, 그 밖의 오류이면 `GeneralFailure`로 정해야 한다

- **분류:** 인터페이스 · 필수 · EARS 이상 상황
- **근거:** 호스트가 다시 시도할지 판단할 수 있다
- **검증:** 시험: 기록 실패를 주입한 쓰기의 결과가 0005h이고 그 밖의 오류를 주입한 쓰기의 결과가 0001h이다
- **출처:** X8.10.2.3-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `DataWriteDone and DataWriteValid and RPMB.Media == 'WriteFails'` | `RPMB.Result == 'WriteFailure'` | 증명됨 |
| C2 | `DataWriteDone and DataWriteValid and RPMB.Media == 'OtherError'` | `RPMB.Result == 'GeneralFailure'` | 증명됨 |

### NVME-FTB-056 인증되지 않은 쓰기의 무효과

**If** 인증된 데이터 쓰기를 받은 대상에 인증 키가 없거나 쓰기가 카운터 만료와 주소와 MAC과 카운터 일치의 네 가지 검사 가운데 하나라도 통과하지 못하면, 컨트롤러는 RPMB의 데이터와 쓰기 카운터를 바꾸지 않아야 한다

- **분류:** 보안 · 필수 · EARS 이상 상황
- **근거:** 실패한 요청이 카운터를 늘리면 공격자가 카운터를 만료시킬 수 있다
- **검증:** 시험: 키가 없는 대상에 보낸 쓰기와 각 검사에서 실패하는 쓰기 뒤에 읽은 데이터와 카운터가 이전과 같다
- **출처:** X8.10.2.3-B, X8.10-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `DataWriteReq and (not pre(RPMB.KeySet) or not DataWriteValid)` | `not RPMB.DataChanged and not RPMB.DataStored and stable(RPMB.Counter)` | 증명됨 |

### NVME-FTB-057 최댓값에 이른 쓰기 카운터

**While** `RPMB.Counter`가 FFFFFFFFh인 동안, 컨트롤러는 쓰기 카운터를 바꾸지 않아야 한다

- **분류:** 보안 · 필수 · EARS 상태
- **근거:** 카운터가 0으로 되돌아가면 예전에 가로챈 요청이 다시 유효해진다
- **검증:** 시험: 카운터를 최댓값으로 만든 시험 장치에서 쓰기를 100번 보내고 리셋한 뒤 읽은 카운터가 FFFFFFFFh이다
- **출처:** S8.10-13

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(RPMB.Counter) == 0xFFFFFFFF` | `RPMB.Counter == 0xFFFFFFFF` | 증명됨 |

### NVME-FTB-058 쓰기 결과의 확인 요청

**When** 인증된 데이터 쓰기나 장치 구성 블록 쓰기를 담은 Security Send가 성공으로 완료된 뒤 같은 대상에 다음 RPMB 명령을 보내면, 호스트는 결과 읽기 요청(0005h)을 담은 Security Send를 보내는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 이벤트
- **근거:** 쓰기 명령의 성공 완료는 쓰기가 성공했다는 뜻이 아니다
- **검증:** 시험: 요청 종류 0003h와 0006h의 Security Send마다 다음 RPMB 명령이 요청 종류 0005h의 Security Send이다
- **출처:** S8.10.2.3-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RpmbObsCmd and Host.RpmbLast in {'DataWrite','DcbWrite'}` | `cmd.op == 'SecSend' and Frame.Req == 'ResultRead'` | 조건부 증명 |

### NVME-FTB-059 응답 프레임의 수신

**When** 결과나 데이터나 장치 구성 블록의 읽기 요청이 성공으로 완료된 뒤 같은 대상에 다음 RPMB 명령을 보내면, 호스트는 응답을 받는 Security Receive를 보내는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 이벤트
- **근거:** 응답을 받기 전에 다른 요청을 보내면 앞선 요청의 결과를 잃는다
- **검증:** 시험: 요청 종류 0004h와 0005h와 0007h의 Security Send마다 다음 RPMB 명령이 Security Receive이다
- **출처:** S8.10.2.3-02, S8.10.2.4-01, S8.10.3-01, S8.10.4-01, S8.10.2.3-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RpmbObsCmd and Host.RpmbLast in {'DataRead','ResultRead','DcbRead'}` | `cmd.op == 'SecReceive'` | 조건부 증명 |

### NVME-FTB-060 장치 구성 블록 쓰기의 검사

**If** 인증 키가 있는 RPMB 대상 0에 보낸 장치 구성 블록 쓰기의 카운터가 만료되었거나 만료되지 않았지만 MAC이 틀리면, 컨트롤러는 결과를 카운터 만료이면 `WriteFailure`로, MAC 불일치이면 `AuthFailure`로 정해야 한다

- **분류:** 보안 · 필수 · EARS 이상 상황
- **근거:** 부트 파티션의 잠금을 푸는 쓰기는 인증된 호스트만 할 수 있어야 한다
- **검증:** 시험: MAC이 틀린 장치 구성 블록 쓰기의 결과가 0002h이고 이어서 읽은 512바이트가 이전과 같다
- **출처:** X8.10.3-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `DcbWriteDone and pre(DCB.Counter) == 0xFFFFFFFF` | `RPMB.Result == 'WriteFailure'` | 증명됨 |
| C2 | `DcbWriteDone and pre(DCB.Counter) < 0xFFFFFFFF and not RPMB.MacOk` | `RPMB.Result == 'AuthFailure'` | 증명됨 |

### NVME-FTB-061 부트 파티션 보호를 끄는 쓰기의 거부

**If** 인증 키가 있는 RPMB 대상 0에 보냈고 카운터가 만료되지 않았고 MAC이 맞는 장치 구성 블록 쓰기가 켜져 있는 부트 파티션 보호를 끄려고 하면, 컨트롤러는 결과를 `InvalidDcb`로 정해야 한다

- **분류:** 보안 · 필수 · EARS 이상 상황
- **근거:** 보호를 켜는 것은 되돌릴 수 없는 결정이다
- **검증:** 시험: 보호를 켠 뒤 바이트 0이 00h인 장치 구성 블록을 바른 MAC으로 쓰면 결과가 0008h이다
- **출처:** S8.13.3-02, S8.10-04, X8.10.3-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `DcbWriteDone and pre(DCB.Counter) < 0xFFFFFFFF and RPMB.MacOk and DropsBpProtect` | `RPMB.Result == 'InvalidDcb'` | 증명됨 |

### NVME-FTB-062 부트 파티션 보호의 영구 유지

**While** `DCB.BpProtect`가 1인 동안, 컨트롤러는 부트 파티션 보호를 끄지 않아야 한다

- **분류:** 보안 · 필수 · EARS 상태
- **근거:** 공격자가 보호를 끌 수 있으면 부트 코드를 바꿀 수 있다
- **검증:** 시험: 보호를 켠 뒤 네 종류의 리셋과 전원 재투입과 펌웨어 갱신을 해도 장치 구성 블록의 바이트 0이 01h이다
- **출처:** S8.10-04, S8.13.3-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(DCB.BpProtect)` | `DCB.BpProtect` | 조건부 증명 |

### NVME-FTB-063 장치 구성 블록 쓰기의 반영

**When** 카운터 만료와 MAC과 보호 해제의 세 검사를 통과하고 `Frame.Counter`가 현재 카운터와 같은 장치 구성 블록 쓰기가 매체에 기록되면, 컨트롤러는 요청의 보호 비트를 저장하고 장치 구성 블록의 쓰기 카운터를 1만큼 늘리고 결과를 `Successful`로 정해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 이 쓰기가 부트 파티션 보호를 켜는 유일한 방법이다
- **검증:** 시험: 바이트 0이 01h인 블록을 쓰면 결과가 0000h이고 이어서 읽은 블록의 바이트 0이 01h이며 카운터가 1만큼 늘어난다
- **출처:** X8.10.3-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `DcbWriteOk` | `DCB.BpProtect == Frame.BpProtect and DCB.Counter == pre(DCB.Counter) + 1 and RPMB.Result == 'Successful'` | 조건부 증명 |

### NVME-FTB-064 부트 파티션 잠금 비트의 저장

**While** 부트 파티션 보호가 이미 켜져 있는 상태에서, **When** 카운터 만료와 MAC과 보호 해제의 세 검사를 통과하고 `Frame.Counter`가 현재 카운터와 같은 장치 구성 블록 쓰기가 매체에 기록되면, 컨트롤러는 두 부트 파티션의 잠금 비트를 저마다 요청의 값으로 바꾸어야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 두 부트 파티션을 따로 잠그고 풀 수 있어야 하나를 갱신하는 동안 다른 하나를 지킬 수 있다
- **검증:** 시험: 보호를 켠 뒤 바이트 1에 02h를 쓰면 부트 파티션 1만 잠기고 01h를 쓰면 부트 파티션 0만 잠기며 00h를 쓰면 둘 다 풀린다
- **출처:** X8.10.3-A, X8.13.3-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `DcbWriteOk and pre(DCB.BpProtect)` | `DCB.Bp0Lock == Frame.Bp0Lock and DCB.Bp1Lock == Frame.Bp1Lock` | 조건부 증명 |

### NVME-FTB-065 보호를 켜지 않은 부트 파티션의 잠금 비트

**While** `DCB.BpProtect`가 0인 동안, 컨트롤러는 부트 파티션 잠금 필드를 0h로 두어야 한다

- **분류:** 데이터 · 필수 · EARS 상태
- **근거:** 보호를 켜기 전의 부트 파티션은 모두 잠기지 않은 상태이다
- **검증:** 시험: 보호를 켜지 않은 장치에서 읽은 장치 구성 블록의 바이트 1이 00h이다
- **출처:** S8.10-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not DCB.BpProtect` | `not DCB.Bp0Lock and not DCB.Bp1Lock` | 조건부 증명 |

### NVME-FTB-066 쓰기 보호 인증 비트의 저장

**When** 카운터 만료와 MAC과 보호 해제의 세 검사를 통과하고 `Frame.Counter`가 현재 카운터와 같은 장치 구성 블록 쓰기가 매체에 기록되면, 컨트롤러는 Namespace Write Protection Authentication Control의 비트 1:0을 쓰기 보호를 지원하면 요청의 값으로 바꾸고 지원하지 않으면 0으로 두어야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 인증된 호스트만 되돌리기 어려운 쓰기 보호를 허용할 수 있다
- **검증:** 시험: 바이트 2에 03h를 쓴 뒤 읽은 값이 쓰기 보호를 지원하는 장치에서는 03h이고 지원하지 않는 장치에서는 00h이다
- **출처:** X8.10.3-A, S8.10-06

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `DcbWriteOk` | `DCB.WpacUntilPc == (Impl.WP and Frame.WpacUntilPc) and DCB.WpacPermanent == (Impl.WP and Frame.WpacPermanent)` | 조건부 증명 |

### NVME-FTB-067 쓰기 보호를 지원하지 않는 장치의 인증 필드

**Where** 네임스페이스 쓰기 보호를 지원하지 않는 구현인 경우, 컨트롤러는 Namespace Write Protection Authentication Control 필드를 0h로 두어야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 제어할 쓰기 보호 상태가 없다
- **검증:** 시험: NWPC가 0인 장치에서 읽은 장치 구성 블록의 바이트 2가 00h이다
- **출처:** S8.10-06

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not Impl.WP` | `not DCB.WpacUntilPc and not DCB.WpacPermanent` | 조건부 증명 |

### NVME-FTB-068 리셋에 따른 쓰기 보호 인증의 취소

**Where** 네임스페이스 쓰기 보호를 지원하는 구현인 경우, **When** 전원 주기나 Controller Level Reset이 일어나면, 컨트롤러는 Namespace Write Protection Authentication Control의 비트 1:0을 00b로 바꾸어야 한다

- **분류:** 보안 · 필수 · EARS 복합
- **근거:** 허용을 한 번의 동작 기간으로 제한하여 다른 호스트가 남은 허용을 쓰지 못하게 한다
- **검증:** 시험: 바이트 2를 03h로 만든 뒤 Controller Reset을 하고 읽으면 00h이다
- **출처:** S8.10-07

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.WP and AnyReset` | `not DCB.WpacUntilPc and not DCB.WpacPermanent` | 조건부 증명 |

### NVME-FTB-069 허용되지 않은 전원 주기 보호의 거부

**While** `DCB.WpacUntilPc`가 0인 동안, **If** 네임스페이스를 다음 전원 주기까지 보호하는 상태로 바꾸려는 Set Features를 받으면, 컨트롤러는 명령을 `FeatNotChangeable` 상태로 중단해야 한다

- **분류:** 보안 · 필수 · EARS 복합
- **근거:** 전원을 끄기 전에는 풀 수 없는 보호를 인증 없이 걸면 장치를 쓸 수 없게 만드는 공격이 된다
- **검증:** 시험: 장치 구성 블록의 바이트 2가 00h와 02h일 때 WPS 010b가 1h/0Eh로 끝나고 네임스페이스의 보호 상태가 그대로이다
- **출처:** S8.10-10, X5.21.1.29-A, S5.21.1.29-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'SetFeatures' and cmd.FID == 'NsWriteProtect' and cmd.WPS == 'UntilPowerCycle' and pre(NS.WPS) != 'UntilPowerCycle' and not pre(DCB.WpacUntilPc)` | `cqe.status`로 `FeatNotChangeable` 보고 | 조건부 증명 |

### NVME-FTB-071 허용되지 않은 영구 보호의 거부

**While** `DCB.WpacPermanent`가 0인 동안, **If** 네임스페이스를 영구 보호 상태로 바꾸려는 Set Features를 받으면, 컨트롤러는 명령을 `Success` 상태로 완료하지 않아야 한다

- **분류:** 보안 · 필수 · EARS 복합
- **근거:** 영구 보호는 되돌릴 수 없으므로 인증된 호스트만 걸 수 있어야 한다. 원문은 이 경우의 상태 코드를 정하지 않았다 (D-G07)
- **검증:** 시험: 장치 구성 블록의 바이트 2가 00h와 01h일 때 WPS 011b가 0h/00h가 아닌 상태로 끝나고 네임스페이스의 보호 상태가 그대로이다
- **출처:** S8.10-08

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'SetFeatures' and cmd.FID == 'NsWriteProtect' and cmd.WPS == 'Permanent' and pre(NS.WPS) != 'Permanent' and not pre(DCB.WpacPermanent)` | `not Done` | 조건부 증명 |

### NVME-FTB-070 허용된 쓰기 보호 상태의 처리

**Where** Namespace Write Protection Config 기능의 값을 바꿀 수 있는 경우, **While** 네임스페이스가 전원 주기까지의 보호도 영구 보호도 아닌 상태에서, **If** 인증 비트가 1인 쓰기 보호 상태로 바꾸려는 Set Features를 받으면, 컨트롤러는 명령을 인증을 이유로 `FeatNotChangeable` 상태로 중단하지 않고 처리해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 인증된 호스트의 허용이 효력을 가져야 한다
- **검증:** 시험: 바이트 2를 02h로 만든 뒤 WPS 011b가 성공하고 01h로 만든 뒤 WPS 010b가 성공한다
- **출처:** S8.10-09, S8.10-11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'SetFeatures' and cmd.FID == 'NsWriteProtect' and FV.FID == 'NsWriteProtect' and FV.Changeable and pre(NS.WPS) in {'None','Protected'} and ((cmd.WPS == 'Permanent' and pre(DCB.WpacPermanent)) or (cmd.WPS == 'UntilPowerCycle' and pre(DCB.WpacUntilPc)))` | `cqe.status != 'FeatNotChangeable'` | 조건부 증명 |

### NVME-FTB-072 보호를 켠 직후의 부트 파티션 잠금

**When** 장치 구성 블록 쓰기가 꺼져 있던 부트 파티션 보호를 켜고 매체에 기록되면, 컨트롤러는 두 부트 파티션을 모두 잠근 상태로 두어야 한다

- **분류:** 보안 · 필수 · EARS 이벤트
- **근거:** 보호를 켠 뒤에도 잠기지 않은 파티션이 있으면 인증하지 않은 호스트가 부트 코드를 바꿀 수 있다
- **검증:** 시험: 바이트 0이 01h이고 바이트 1이 00h인 블록으로 보호를 켜면 이어서 읽은 바이트 1이 03h이고 두 부트 파티션에 보낸 Commit Action 110b가 모두 1h/1Eh로 끝난다
- **출처:** X8.13.3-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `DcbWriteOk and not pre(DCB.BpProtect) and Frame.BpProtect` | `DCB.Bp0Lock and DCB.Bp1Lock` | 조건부 증명 |

### NVME-FTB-073 인증 키의 읽기 차단

컨트롤러는 프로그램된 인증 키를 어떤 인터페이스로도 내보내지 않아야 한다

- **분류:** 보안 · 필수 · EARS 상시
- **근거:** 키를 읽은 상대는 호스트의 쓰기를 위조하고 부트 파티션의 잠금을 풀 수 있다
- **검증:** 시험: 알고 있는 키를 프로그램한 뒤 모든 RPMB 응답 종류와 지원하는 모든 로그와 공급사 고유 명령과 NVMe-MI로 읽은 데이터에서 키의 바이트열이 0건 발견된다
- **출처:** X8.10-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `RPMB.KeyBytesOut == 0` | 증명됨 |

### NVME-FTB-074 거부된 장치 구성 블록 쓰기의 무효과

**If** 장치 구성 블록 쓰기를 받은 대상에 인증 키가 없거나 쓰기가 카운터 만료와 MAC과 보호 해제의 세 검사 가운데 하나라도 통과하지 못하면, 컨트롤러는 장치 구성 블록의 어떤 필드도, 그 블록의 쓰기 카운터도 바꾸지 않아야 한다

- **분류:** 보안 · 필수 · EARS 이상 상황
- **근거:** 인증되지 않은 쓰기가 잠금 비트나 쓰기 보호 인증 비트를 바꾸면 보호가 의미를 잃는다
- **검증:** 시험: 키가 없는 장치에 보낸 쓰기와 MAC이 틀린 쓰기와 보호를 끄려는 쓰기 뒤에 읽은 512바이트와 카운터가 이전과 같다
- **출처:** X8.10.3-A, X8.10-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `DcbWriteReq and DcbWriteBad` | `stable(DCB.BpProtect) and stable(DCB.Bp0Lock) and stable(DCB.Bp1Lock) and stable(DCB.WpacUntilPc) and stable(DCB.WpacPermanent) and stable(DCB.Counter)` | 조건부 증명 |

### NVME-FTB-090 서로 별개인 두 쓰기 카운터

**When** 장치 구성 블록 쓰기나 RPMB 대상 0의 데이터 쓰기를 처리하면, 컨트롤러는 장치 구성 블록 쓰기에서는 RPMB 대상 0의 쓰기 카운터 `RPMB.Counter`를, 데이터 쓰기에서는 장치 구성 블록의 쓰기 카운터 `DCB.Counter`를 바꾸지 않아야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 두 카운터가 함께 바뀌면 호스트가 따로 세는 데이터 쓰기의 카운터가 어긋나 다음 쓰기가 거부된다
- **검증:** 시험: 대상 0의 카운터를 읽고 장치 구성 블록 쓰기를 성공과 실패로 한 번씩 끝낸 뒤 다시 읽은 카운터가 처음과 같다
- **출처:** X8.10.3-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `DcbWriteReq` | `stable(RPMB.Counter)` | 증명됨 |
| C2 | `DataWriteReq and RPMB.Obs == 0` | `stable(DCB.Counter)` | 증명됨 |

### NVME-FTB-075 장치 구성 블록 쓰기의 그 밖의 오류

**If** 세 검사를 통과하고 `Frame.Counter`가 현재 카운터와 같은 장치 구성 블록 쓰기를 매체에 기록하지 못하면, 컨트롤러는 결과를 `GeneralFailure`로 정해야 한다

- **분류:** 인터페이스 · 필수 · EARS 이상 상황
- **근거:** 보호가 켜지지 않았다는 사실을 호스트가 알아야 다시 시도할 수 있다
- **검증:** 시험: 기록 실패를 주입한 장치 구성 블록 쓰기의 결과가 0001h이다
- **출처:** X8.10.3-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `DcbWriteDone and not DcbWriteBad and Frame.Counter == pre(DCB.Counter) and RPMB.Media != 'Ok'` | `RPMB.Result == 'GeneralFailure'` | 증명됨 |

### NVME-FTB-076 준비된 RPMB 결과와 응답의 성공 완료

**When** 결과 읽기 요청이 가리키는 결과나 Security Receive가 가져갈 응답이 준비되고 그 명령에 다른 오류가 없으면, 컨트롤러는 앞선 동작의 성공 여부와 관계없이 그 명령을 `Success` 상태로 완료해야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** 동작의 실패는 응답 프레임의 결과로 알리며 명령이 오류로 끝나면 호스트가 그 결과를 받을 수 없다
- **검증:** 시험: MAC이 틀린 쓰기 뒤에 보낸 요청 종류 0005h의 Security Send와 이어서 보낸 Security Receive가 모두 0h/00h로 끝나고 응답의 결과가 0002h이다
- **출처:** S8.10.2.3-01, X8.10.2.3-C

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RpmbSend and Frame.Req == 'ResultRead' and RPMB.OpFinished` | `cqe.status`로 `Success` 보고 | 조건부 증명 |
| C2 | `RpmbObsCmd and cmd.op == 'SecReceive' and Frame.Target == cmd.NSSF and RPMB.OpFinished` | `cqe.status`로 `Success` 보고 | 조건부 증명 |

### NVME-FTB-077 응답 프레임의 종류와 대상과 결과

**When** 요청에 대한 응답을 받으려는 Security Receive를 성공으로 완료하면, 컨트롤러는 요청 종류 0001h, 0002h, 0003h, 0004h, 0006h, 0007h에 차례로 0100h, 0200h, 0300h, 0400h, 0600h, 0700h를 응답 종류로 넣고 대상 번호와 그 동작의 결과를 담아 돌려주어야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** 호스트는 종류와 대상으로 응답이 자신의 요청에 대한 것인지 확인하고 결과로 성공 여부를 안다
- **검증:** 시험: 여섯 요청 각각에 대한 응답 프레임의 바이트 255:254가 정한 값이고 바이트 223이 NSSF와 같으며 바이트 253:252가 성공한 동작에서 0000h이다
- **출처:** X8.10-C, X8.10.2.1-A, X8.10.2.2-A, X8.10.2.3-C, X8.10.2.4-A, X8.10.3-B, X8.10.4-A, S8.10.2.3-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RpmbAnyReply` | `RpmbRsp.Target == cmd.NSSF and RpmbRsp.Result == pre(RPMB.Result)` | 증명됨 |
| C2 | `RpmbAnyReply and RPMB.ReplyTo == 'KeyProgram'` | `RpmbRsp.Kind == 'KeyProgrammed'` | 증명됨 |
| C3 | `RpmbAnyReply and RPMB.ReplyTo == 'ReadCounter'` | `RpmbRsp.Kind == 'Counter'` | 증명됨 |
| C4 | `RpmbAnyReply and RPMB.ReplyTo == 'DataWrite'` | `RpmbRsp.Kind == 'DataWritten'` | 증명됨 |
| C5 | `RpmbAnyReply and RPMB.ReplyTo == 'DataRead'` | `RpmbRsp.Kind == 'DataRead'` | 증명됨 |
| C6 | `RpmbAnyReply and RPMB.ReplyTo == 'DcbWrite'` | `RpmbRsp.Kind == 'DcbWritten'` | 증명됨 |
| C7 | `RpmbAnyReply and RPMB.ReplyTo == 'DcbRead'` | `RpmbRsp.Kind == 'DcbRead'` | 증명됨 |

### NVME-FTB-092 응답 프레임의 채움 바이트

**When** RPMB의 응답 프레임을 돌려주면, 컨트롤러는 Stuff Bytes의 모든 바이트를 0으로 채워야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 쓰이지 않는 바이트로 컨트롤러 메모리의 내용이 새어 나가지 않게 한다
- **검증:** 시험: 요청 종류 0001h~0004h와 0006h와 0007h의 응답 프레임에서 바이트 0부터 MAC 바로 앞까지가 모두 0이다
- **출처:** X8.10.2.1-A, X8.10.2.2-A, X8.10.2.3-C, X8.10.2.4-A, X8.10.3-B, X8.10.4-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RpmbAnyReply` | `RpmbRsp.StuffByte == 0` | 증명됨 |

### NVME-FTB-078 키 프로그래밍 응답의 나머지 필드

**When** 인증 키 프로그래밍의 응답 프레임을 돌려주면, 컨트롤러는 MAC과 Nonce와 쓰기 카운터와 주소와 섹터 수를 모두 0으로 채워야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 키를 프로그램하는 단계는 인증하지 않으므로 이 자리에 다른 값을 두면 호스트가 인증된 응답으로 오해할 수 있다
- **검증:** 시험: 응답 종류 0100h의 프레임에서 대상과 결과와 종류를 뺀 모든 바이트가 0이다
- **출처:** X8.10.2.1-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RpmbKeyReply` | `RpmbRsp.Mac == 'Zero' and RpmbRsp.Nonce == 0 and RpmbRsp.Counter == 0 and RpmbRsp.Addr == 0 and RpmbRsp.Sectors == 0` | 증명됨 |

### NVME-FTB-079 쓰기 카운터 응답의 내용

**While** 대상에 인증 키가 프로그램되어 있는 동안, **When** 쓰기 카운터 읽기의 응답 프레임을 돌려주면, 컨트롤러는 대상의 현재 쓰기 카운터와 요청에서 복사한 Nonce와 프레임으로 계산한 MAC을 담고 주소와 섹터 수를 0으로 채워야 한다

- **분류:** 보안 · 필수 · EARS 복합
- **근거:** Nonce를 복사한 응답만 이번 요청에 대한 새 응답임을 확인할 수 있어 예전 카운터 값을 재전송하는 공격을 막는다
- **검증:** 시험: 무작위 Nonce 100개로 읽은 응답의 Nonce가 요청과 같고 호스트가 계산한 MAC과 일치하며 카운터가 성공한 쓰기의 수와 같다
- **출처:** X8.10.2.2-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RpmbReply and RPMB.ReplyTo == 'ReadCounter'` | `RpmbRsp.Mac == 'Computed' and RpmbRsp.Nonce == RPMB.ReqNonce and RpmbRsp.Counter == pre(RPMB.Counter) and RpmbRsp.Addr == 0 and RpmbRsp.Sectors == 0` | 증명됨 |

### NVME-FTB-080 데이터 쓰기 응답의 내용

**While** 대상에 인증 키가 프로그램되어 있는 동안, **When** 인증된 데이터 쓰기의 응답 프레임을 돌려주면, 컨트롤러는 쓰기가 끝난 뒤의 쓰기 카운터와 쓰기를 요청한 주소와 프레임으로 계산한 MAC을 담고 Nonce와 섹터 수를 0으로 채워야 한다

- **분류:** 보안 · 필수 · EARS 복합
- **근거:** 호스트는 카운터와 주소를 보고 결과가 자신이 보낸 쓰기의 것인지 확인한다
- **검증:** 시험: 카운터 N으로 쓰기에 성공한 뒤 받은 응답의 카운터가 N+1이고 주소가 요청과 같으며 호스트가 계산한 MAC과 일치한다
- **출처:** S8.10.2.3-01, X8.10.2.3-C

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RpmbReply and RPMB.ReplyTo == 'DataWrite'` | `RpmbRsp.Mac == 'Computed' and RpmbRsp.Counter == pre(RPMB.Counter) and RpmbRsp.Addr == RPMB.ReqAddr and RpmbRsp.Nonce == 0 and RpmbRsp.Sectors == 0` | 증명됨 |

### NVME-FTB-081 데이터 읽기 응답의 내용

**While** 대상에 인증 키가 프로그램되어 있는 동안, **When** 인증된 데이터 읽기의 응답 프레임을 돌려주면, 컨트롤러는 요청의 Nonce와 주소와 섹터 수, 프레임으로 계산한 MAC, 그리고 읽기가 성공했으면 요청한 주소에 저장된 데이터를 담고 쓰기 카운터를 0으로 채워야 한다

- **분류:** 보안 · 필수 · EARS 복합
- **근거:** 데이터와 Nonce가 함께 서명되어야 호스트가 바뀌었거나 재전송된 데이터를 가려낼 수 있다
- **검증:** 시험: 인증된 쓰기로 저장한 데이터를 읽은 응답의 데이터가 저장한 값과 같고 Nonce와 주소와 섹터 수가 요청과 같으며 바이트 243:240이 0이고 호스트가 계산한 MAC과 일치한다
- **출처:** X8.10.2.4-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RpmbReply and RPMB.ReplyTo == 'DataRead'` | `RpmbRsp.Mac == 'Computed' and RpmbRsp.Nonce == RPMB.ReqNonce and RpmbRsp.Addr == RPMB.ReqAddr and RpmbRsp.Sectors == RPMB.ReqSectors and RpmbRsp.Counter == 0` | 증명됨 |
| C2 | `RpmbReply and RPMB.ReplyTo == 'DataRead' and RpmbRsp.Result == 'Successful'` | `RpmbRsp.BadSectors == 0` | 증명됨 |

### NVME-FTB-082 장치 구성 블록 쓰기 응답의 내용

**While** 대상에 인증 키가 프로그램되어 있는 동안, **When** 장치 구성 블록 쓰기의 응답 프레임을 돌려주면, 컨트롤러는 장치 구성 블록의 쓰기 카운터와 프레임으로 계산한 MAC을 담고 Nonce와 주소와 섹터 수를 0으로 채워야 한다

- **분류:** 보안 · 필수 · EARS 복합
- **근거:** 이 블록의 카운터는 대상 0의 카운터와 따로 세므로 다른 값을 담으면 다음 쓰기가 거부된다
- **검증:** 시험: 블록 쓰기에 성공한 뒤 받은 응답의 카운터가 그 블록의 이전 카운터보다 1만큼 크고 대상 0의 카운터는 그대로이며 바이트 251:244와 239:224가 모두 0이다
- **출처:** X8.10.3-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RpmbReply and RPMB.ReplyTo == 'DcbWrite'` | `RpmbRsp.Mac == 'Computed' and RpmbRsp.Counter == pre(DCB.Counter) and RpmbRsp.Nonce == 0 and RpmbRsp.Addr == 0 and RpmbRsp.Sectors == 0` | 증명됨 |

### NVME-FTB-083 장치 구성 블록 읽기 응답의 내용

**While** 대상에 인증 키가 프로그램되어 있는 동안, **When** 장치 구성 블록 읽기의 응답 프레임을 돌려주면, 컨트롤러는 요청의 Nonce와 장치 구성 블록의 현재 쓰기 카운터와 섹터 수 1, 결과가 `AuthFailure`가 아니면 프레임으로 계산한 MAC, 그리고 읽기가 성공했으면 저장된 장치 구성 블록을 담고 주소를 0으로 채워야 한다

- **분류:** 보안 · 필수 · EARS 복합
- **근거:** 호스트는 이 응답의 카운터로 다음 블록 쓰기를 서명하고 잠금 상태를 확인한다
- **검증:** 시험: 응답 종류 0700h의 프레임에서 카운터가 성공한 블록 쓰기의 수와 같고 바이트 251:248이 1이며 데이터 512바이트가 마지막으로 저장한 블록과 같고 호스트가 계산한 MAC과 일치한다
- **출처:** X8.10.4-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RpmbReply and RPMB.ReplyTo == 'DcbRead' and RpmbRsp.Result != 'AuthFailure'` | `RpmbRsp.Mac == 'Computed'` | 증명됨 |
| C2 | `RpmbReply and RPMB.ReplyTo == 'DcbRead'` | `RpmbRsp.Nonce == RPMB.ReqNonce and RpmbRsp.Counter == pre(DCB.Counter) and RpmbRsp.Sectors == 1 and RpmbRsp.Addr == 0` | 증명됨 |
| C3 | `RpmbReply and RPMB.ReplyTo == 'DcbRead' and RpmbRsp.Result == 'Successful'` | `RpmbRsp.BadSectors == 0` | 증명됨 |

### NVME-FTB-084 데이터 읽기의 결과 값

**When** 인증 키가 있는 대상에 보낸 인증된 데이터 읽기 요청의 처리가 끝나면, 컨트롤러는 결과를 주소가 잘못되었으면 `AddrFailure`로, 주소가 맞고 데이터를 옮기지 못했으면 `ReadFailure`로, 그 밖의 오류이면 `GeneralFailure`로, 오류가 없으면 `Successful`로 정해야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** 주소 오류는 요청을 고쳐서, 읽기 실패는 다시 시도해서 해결하므로 호스트가 둘을 구별해야 한다
- **검증:** 시험: 범위를 벗어난 주소의 읽기 결과가 0004h이고 매체 오류를 주입한 읽기 결과가 0006h이며 그 밖의 오류를 주입하면 0001h이고 오류가 없으면 0000h이다
- **출처:** X8.10.2.4-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RpmbSend and Frame.Req == 'DataRead' and Done and pre(RPMB.KeySet) and not RPMB.AddrOk` | `RPMB.Result == 'AddrFailure'` | 증명됨 |
| C2 | `RpmbSend and Frame.Req == 'DataRead' and Done and pre(RPMB.KeySet) and RPMB.AddrOk and RPMB.ReadMedia == 'TransferFails'` | `RPMB.Result == 'ReadFailure'` | 증명됨 |
| C3 | `RpmbSend and Frame.Req == 'DataRead' and Done and pre(RPMB.KeySet) and RPMB.AddrOk and (RPMB.ReadMedia == 'OtherError' or RPMB.ReadMedia == 'Ok' and not RPMB.MacCalcOk)` | `RPMB.Result == 'GeneralFailure'` | 증명됨 |
| C4 | `RpmbSend and Frame.Req == 'DataRead' and Done and pre(RPMB.KeySet) and RPMB.AddrOk and RPMB.ReadMedia == 'Ok' and RPMB.MacCalcOk` | `RPMB.Result == 'Successful'` | 증명됨 |

### NVME-FTB-085 장치 구성 블록 읽기의 결과 값

**When** 인증 키가 있는 RPMB 대상 0에 보낸 장치 구성 블록 읽기 요청의 처리가 끝나면, 컨트롤러는 결과를 MAC을 계산하지 못했으면 `AuthFailure`로, 그 밖의 오류이면 `GeneralFailure`로, 오류가 없으면 `Successful`로 정해야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** MAC이 없는 응답을 성공으로 알리면 호스트가 인증되지 않은 잠금 상태를 믿게 된다
- **검증:** 시험: MAC 계산 실패를 주입한 읽기의 결과가 0002h이고 매체 오류를 주입한 읽기의 결과가 0001h이며 오류가 없으면 0000h이다
- **출처:** X8.10.4-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RpmbSend and RPMB.Obs == 0 and Frame.Req == 'DcbRead' and Done and pre(RPMB.KeySet) and not RPMB.MacCalcOk` | `RPMB.Result == 'AuthFailure'` | 증명됨 |
| C2 | `RpmbSend and RPMB.Obs == 0 and Frame.Req == 'DcbRead' and Done and pre(RPMB.KeySet) and RPMB.MacCalcOk and RPMB.ReadMedia != 'Ok'` | `RPMB.Result == 'GeneralFailure'` | 증명됨 |
| C3 | `RpmbSend and RPMB.Obs == 0 and Frame.Req == 'DcbRead' and Done and pre(RPMB.KeySet) and RPMB.MacCalcOk and RPMB.ReadMedia == 'Ok'` | `RPMB.Result == 'Successful'` | 증명됨 |

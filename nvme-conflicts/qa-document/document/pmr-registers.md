# Persistent Memory Region: 레지스터와 주소

PMR의 능력, 상태, 주소를 나타내는 레지스터와 명령에서 PMR을 쓰는 조건을 다룬다. 켜고 끄기, 저장과 복원, 영속 보장은 [pmr-operation.md](pmr-operation.md)에 있다.

## 지원 범위

- PMR을 지원하고 CAP.PMRS를 1로 보고한다. `[제품]`
- `[결정]` PMR은 컨트롤러마다 따로 있다. sanitize처럼 NVM subsystem 전체를 보는 규칙은 모든 컨트롤러의 PMR을 함께 본다.
- PMR은 PMRCAP.BIR이 가리키는 BAR의 전체 영역을 차지한다. 크기는 그 BAR의 크기이다. [4.8] `[결정]` 64 MiB로 한다.
- 지원하지 않는 모델이 생기면 CAP.PMRS=0이고 PMRCAP, PMRCTL, PMRSTS는 0h이다. [3.1.18~3.1.20]
- 호스트가 적은 주소로 PMR을 가리키는 기능(CMSS)을 지원하므로 PMRMSCL과 PMRMSCU는 반드시 구현한다. 지원하지 않는 모델이면 두 레지스터는 예약이다. [3.1.23, 3.1.24]

## PMRCAP (E00h)

읽기 전용이다. [3.1.18]

| 비트 | 필드 | 값 | 의미 |
|---|---|---|---|
| 31:25 | 예약 | 0h | |
| 24 | CMSS | `[결정]` 1 | 호스트가 적은 주소로 PMR을 가리킬 수 있으면 1, 아니면 0 |
| 23:16 | PMRTO | `[결정]` 3Ch (30초) | PMRCTL.EN을 바꾼 뒤 준비되거나 준비가 풀릴 때까지 호스트가 기다려야 하는 최소 시간. PMRTU 단위 |
| 15:14 | 예약 | 00b | |
| 13:10 | PMRWBM | `[제품]` 0010b | 지원하는 write barrier. 적어도 한 비트는 1이다. [pmr-operation.md](pmr-operation.md#write-barrier) |
| 09:08 | PMRTU | `[결정]` 00b | 500 ms 단위. 01b는 분 |
| 07:05 | BIR | `[결정]` 100b | BAR4/BAR5. 유효한 값은 010b~101b |
| 04 | WDS | `[결정]` 1 | 호스트 → 컨트롤러 명령의 데이터와 메타데이터를 PMR에 둘 수 있음 |
| 03 | RDS | `[결정]` 1 | 컨트롤러 → 호스트 명령의 데이터와 메타데이터를 PMR에 둘 수 있음 |
| 02:00 | 예약 | 000b | |

- 따라서 PMRCAP은 013C0898h로 읽힌다.
- CMSS=0이면 WDS와 RDS는 반드시 0이다.
- PMRWBM의 비트 0은 PMR의 아무 주소나 읽는 것, 비트 1은 PMRSTS를 읽는 것을 뜻한다. 비트 3:2는 예약이다.
- PMRTO는 [켜고 끄는 데 걸리는 시간의 한도](pmr-operation.md#시간-한도)보다 짧으면 안 된다.
- 규격 본문은 WDS=0일 때 "PMR로", RDS=0일 때 "PMR에서" 전송하지 말라고 적어 방향이 뒤집혀 있다. 필드의 정의와 전송 방향에 맞춰, WDS=0이면 PMR에서 가져오지 않고 RDS=0이면 PMR로 전송하지 않는다. 어느 경우든 해당 방향 명령의 데이터에 PMR을 쓰지 않는다는 뜻은 같다.

## PMRCTL (E04h)

| 비트 | 필드 | 종류 | 리셋 값 | 설명 [3.1.19] |
|---|---|---|---|---|
| 31:01 | 예약 | RO | 0h | |
| 00 | EN | RW | 0 | 1이면 PMR을 켜고, 0이면 끈다. [켜고 끄기](pmr-operation.md#켜고-끄기) |

- CC.EN과 관계없이 쓸 수 있다. 컨트롤러를 활성화하지 않아도 PMR을 켤 수 있다. [4.8]
- Controller Reset을 포함한 모든 Controller Level Reset으로 0이 된다. 규격의 예외 목록에 없기 때문이다. [7.3.2]

## PMRSTS (E08h)

읽기 전용이다. [3.1.20]

| 비트 | 필드 | 설명 |
|---|---|---|
| 31:13 | 예약 | 0h |
| 12 | CBAI | PMRCAP.CMSS=1, PMRMSCL.CMSE=1인데 PMRMSCU.CBA와 PMRMSCL.CBA로 정한 64비트 시작 주소가 유효하지 않으면 1. 그 밖에는 0 |
| 11:09 | HSTS | 상태. 준비되지 않았으면 항상 000b |
| 08 | NRDY | PMRCTL.EN=1이고 NRDY=0일 때만 PMR을 읽고 쓸 수 있다. 리셋 값 0 |
| 07:00 | ERR | 0h이면 앞선 PMR 쓰기가 모두 오류 없이 끝났고 영속되었다. 0이 아니면 하나 이상 실패했을 수 있다 |

| HSTS | 상태 | 우리 제품에서 쓰는 때 |
|---|---|---|
| 000b | Normal Operation | 정상 |
| 001b | Restore Error | [복원할 때 깨진 블록](pmr-operation.md#복원할-때-깨진-블록)이 있었음 |
| 010b | Read Only | [영속을 보장할 수 없음](pmr-operation.md#영속을-보장할-수-없을-때). 읽기는 정상이고 쓰기는 PMR을 바꾸지 않는다 |
| 011b | Unreliable | PMR 메모리 자체의 고장 등으로 읽은 값을 믿을 수 없음 `[결정]` |

- `[결정]` 여러 상태가 겹치면 011b, 010b, 001b 순으로 앞선 것을 보인다.
- ERR은 0이 아닌 값이 되면 PCI Function이 리셋될 때까지 0으로 돌아가지 않는다. [3.1.20] `[결정]` Controller Reset은 PCI Function 리셋이 아니므로 ERR을 지우지 않는다. 우리 제품이 쓰는 값은 01h 하나이다.
- ERR을 0이 아닌 값으로 하는 경우는 poisoned TLP로 온 쓰기, 내부 오류, PMR 상태 문제로 쓰기가 반영되거나 영속되지 못했을 때이다. [4.8]
- HSTS가 010b나 011b이면 SMART / Health Information 로그의 Critical Warning 비트 5를 1로 하고, 아니면 0으로 한다. 0에서 1로 바뀔 때 Asynchronous Event Configuration 기능(FID 0Bh)의 비트 5가 1이면 SMART / Health Status 유형의 NVM subsystem Reliability(00h) 비동기 이벤트를 보낸다. 이미 1일 때 설정을 켜도 [보낸다](async-event-request.md#이벤트가-생기는-때). [4.8, 5.2, 5.14.1.2, 5.21.1.11]

## PMREBS (E0Ch)와 PMRSWTP (E10h)

읽기 전용이다. [3.1.21, 3.1.22]

| 레지스터 | 비트 | 필드 | 값 |
|---|---|---|---|
| PMREBS | 31:08 | PMRWBZ | 탄력 버퍼(elasticity buffer)의 크기. PMRSZU 단위 |
| | 07:05 | 예약 | 000b |
| | 04 | Read Bypass Behavior | `[제품]` 1. 버퍼의 쓰기와 겹치지 않는 읽기는 그 쓰기를 앞질러 끝낸다 |
| | 03:00 | PMRSZU | 0h 바이트, 1h 1 KiB, 2h 1 MiB, 3h 1 GiB |
| PMRSWTP | 31:08 | PMRSWTV | 지속 쓰기 속도. PMRSWTU 단위. 최대 TLP payload 크기 기준 |
| | 07:04 | 예약 | 0h |
| | 03:00 | PMRSWTU | 0h 바이트/초, 1h 1 KiB/s, 2h 1 MiB/s, 3h 1 GiB/s |

- `[결정]` 두 레지스터 모두 실제 하드웨어의 값을 보고한다. 0h(정보 없음)로 두지 않는다. 호스트는 이 값으로 write barrier 읽기가 얼마나 걸릴지 계산한다. [4.8]

## PMRMSCL (E14h)과 PMRMSCU (E18h)

| 레지스터 | 비트 | 필드 | 종류 | 초깃값 | 설명 [3.1.23, 3.1.24] |
|---|---|---|---|---|---|
| PMRMSCL | 31:12 | CBA | RW | 0h | 시작 주소 비트 31:12 |
| | 11:02 | 예약 | RO | 0h | |
| | 01 | CMSE | RW | 0 | 1이면 호스트가 적은 주소로 PMR을 가리킬 수 있다 |
| | 00 | 예약 | RO | 0 | |
| PMRMSCU | 31:00 | CBA | RW | 0h | 시작 주소 비트 63:32 |

- Controller Reset으로는 되돌리지 않는다. 그 밖의 Controller Level Reset으로는 되돌린다. CMBMSC와 달리 Function Level Reset에서도 되돌린다. [7.3.2]
- `[결정]` 각 쓰기는 바로 적용한다.

### PMR 범위가 켜지는 조건

"PMR 범위"는 PMR의 컨트롤러 주소 범위이다. CMSE=1이고 시작 주소가 유효하면 켜진다. [3.1.23]

| PMR 범위 | 호스트가 적은 주소의 해석 |
|---|---|
| 켜짐 | 범위 안의 주소는 PMR을 가리킨다 |
| 꺼짐 | 어떤 주소도 PMR을 가리키지 않는다. PMR이 아닌 메모리를 가리킨다 |

시작 주소는 다음을 모두 만족할 때만 유효하다. [3.1.23]

- PMR 범위의 어느 부분도 2^64 − 1보다 크지 않다.
- CMB 범위가 켜져 있으면 그 범위와 겹치지 않는다. 겹쳤을 때 어느 쪽을 무효로 할지는 [cmb-registers.md](cmb-registers.md#cmb-범위가-켜지는-조건)를 따른다.

## 명령에서 PMR 쓰기

- 한 명령의 데이터와 메타데이터는 모두 PMR 안에 있거나 모두 밖에 있어야 한다. [4.8]
- 큐, PRP List, SGL은 PMR에 둘 수 없다. 규격의 범위 밖이다. [4.8]
- `[결정]` 다음 명령은 Invalid Field in Command로 중단하고, 매체를 바꾸지 않는다. 규격은 큐와 PRP List/SGL에 대해서만 이 상태를 허용하고 나머지는 정하지 않는다.
  - 데이터가 PMR 안팎에 걸친 명령
  - WDS나 RDS가 0인 방향으로 PMR을 쓰는 명령
  - 큐, PRP List, SGL을 PMR에 둔 명령
  - PMR이 준비되지 않았는데(PMRCTL.EN=0이거나 NRDY=1) 데이터를 PMR에 둔 명령. 그대로 처리하면 정해지지 않은 값이 매체에 기록된다
  - HSTS=010b인데 PMR로 데이터를 보내야 하는 명령
- `[결정]` HSTS=011b이거나 PMR에서 정정할 수 없는 오류가 났는데 그 데이터를 가져와야 하는 명령은 Internal Error로 끝내고 매체에 기록하지 않는다. 비동기 이벤트는 [internal-error.md](internal-error.md)를 따른다.
- `[결정]` ASQ나 ACQ가 PMR 범위를 가리키면 [잘못된 설정으로 활성화할 때](controller-enable-reset.md#잘못된-설정으로-활성화할-때)를 따른다.
- 컨트롤러가 명령 데이터를 PMR에서 가져올 때는 탄력 버퍼에 남아 있는 쓰기까지 반영된 최신 값을 쓴다. `[결정]`

### 처리 중에 PMR 범위가 바뀌거나 PMR이 꺼질 때

`[결정]` CMB와 [같은 위험](cmb-use.md#처리-중에-cmb-범위가-바뀔-때)이 있으므로 똑같이 처리한다. PMRMSCL/PMRMSCU를 써서 범위가 바뀌거나 PMRCTL.EN을 0으로 쓰면, PMR을 쓰던 명령은 전송을 더 하지 않고 Invalid Field in Command로 끝낸다. CMB용 상태인 InvalidCmbUse는 쓰지 않는다. 이전 범위를 쓰고 CQE만 남은 명령, 새 범위와 겹치게 된 명령, AWUPF 크기 이하의 Write가 예전 데이터를 유지하는 규칙도 CMB와 같다. PMR을 [저장하는 중에 다시 켜도](pmr-operation.md#저장하는-중에-다시-켤-때) 이미 실패시킨 명령을 되살리지 않는다.

## 호스트가 지키는 전제

- PMRMSCL과 PMRMSCU는 정렬된 32비트로 접근한다. [3.1.23, 3.1.24] `[결정]` CMSE를 0으로 하고 PMRMSCU를 쓴 다음, CMSE=1을 담아 PMRMSCL을 쓰는 순서를 권한다.
- PMR 상태가 바뀐 뒤 비동기 이벤트가 올 때까지 시간이 걸릴 수 있다. 호스트는 PMRSTS.HSTS로 정상임을 마지막으로 확인한 뒤의 모든 PMR 동작이 영향을 받았다고 보는 것이 권장된다. [4.8]

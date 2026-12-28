# Identify Namespace 자료 구조 (CNS 00h, 11h)

네임스페이스 하나의 크기, 형식, 기능, 식별자를 알리는 4,096바이트 데이터이다. [5.15.2.1, Figure 249] CNS와 NSID의 검사는 [identify.md](identify.md#nsid-검사)에 있다. 기능의 동작은 "문서" 열을 따른다.

## 공통 규칙

- 바이트 순서는 little endian이다. NGUID와 EUI64만 big endian이다.
- 표에 없는 바이트와 비트는 예약이며 [0h로 채운다](reserved-fields.md#컨트롤러가-반환하는-데이터).
- `[결정]` 네임스페이스의 상태이므로 어느 컨트롤러로 읽어도 같다. 예외는 [ANAGRPID](#anagrpid-바이트-9592)와, [ANA Persistent Loss인 컨트롤러](ana-commands.md#identify)의 NUSE와 NVMCAP뿐이다.
- 포맷 중에는 [이전 포맷의 데이터](admin-commands.md#조회-명령을-바로-처리하기)를 반환하고 FPI만 갱신한다. FLBAS, DPS, NSZE, NCAP처럼 포맷으로 바뀌는 필드는 [포맷이 완료될 때](format-progress.md#0h로-바꾸는-때) FPI와 함께 한꺼번에 바꾼다. `[결정]`
- 데이터가 바뀌었을 때의 알림은 [namespace-change-notice.md](namespace-change-notice.md)를 따른다.

## 필드

| 바이트 | 필드 | 값과 조건 | 문서 |
|---|---|---|---|
| 07:00, 15:08, 23:16 | NSZE, NCAP, NUSE | 논리 블록 단위. NSZE ≥ NCAP ≥ NUSE | [namespace-capacity.md](namespace-capacity.md#크기-용량-사용량) |
| 24 | NSFEAT | [아래](#nsfeat-바이트-24) | |
| 25 | NLBAF | 지원하는 LBA 형식의 수 − 1 (0's based) | [아래](#lba-형식-바이트-191128) |
| 26 | FLBAS | 비트 3:0은 포맷된 LBA 형식의 번호. 비트 4는 메타데이터를 블록에 이어 붙이면 1, 따로 된 버퍼로 보내면 0. 메타데이터가 없는 형식이면 비트 4는 뜻이 없으며 0으로 보고한다 `[결정]` | [command-format.md](command-format.md#메타데이터) |
| 27 | MC | 03h `[결정]`. 따로 된 버퍼(비트 1)와 이어 붙이기(비트 0)를 모두 지원 | 위와 같음 |
| 28 | DPC | 1Fh `[결정]`. 보호 정보 Type 1~3, 메타데이터의 처음 8바이트와 마지막 8바이트를 모두 지원 | [protection-information.md](protection-information.md) |
| 29 | DPS | 비트 2:0은 보호 정보의 Type(000b는 끔), 비트 3은 처음 8바이트에 두면 1 | 위와 같음 |
| 30 | NMIC | 만들 때 호스트가 지정한 값 | [shared-namespace.md](shared-namespace.md) |
| 31 | RESCAP | FFh. **1.3 이후 버전을 보고하므로 비트 7은 반드시 1이다** | [reservation.md](reservation.md#지원-보고) |
| 32 | FPI | 비트 7은 1. 비트 6:0은 포맷의 남은 비율이며 5% 단위 `[제품]` | [format-progress.md](format-progress.md) |
| 33 | DLFEAT | 비트 2:0은 001b, 비트 4는 1. 비트 3은 1 `[결정]`. [Write Zeroes의 DEAC](write-zeroes.md)를 지원한다는 뜻이며 **모든 네임스페이스에서 같은 값이어야 한다** | [dataset-management.md](dataset-management.md#해제되었거나-기록된-적-없는-블록-읽기) |
| 35:34, 37:36, 39:38 | NAWUN, NAWUPF, NACWU | 0h. NSABP=0이므로 예약이다 `[결정]` | [atomicity.md](atomicity.md#보고하는-필드의-값-조건) |
| 41:40, 43:42, 45:44 | NABSN, NABO, NABSPF | 0h. Atomic Boundary가 없다 `[결정]` | 위와 같음 |
| 47:46 | NOIOB | 256 KiB에 해당하는 블록 수. 메타데이터를 이어 붙인 형식이면 0h `[제품]` | [namespace-io-hints.md](namespace-io-hints.md#noiob) |
| 63:48 | NVMCAP | 이 네임스페이스에 할당된 NVM의 크기(바이트). Namespace Management를 지원하므로 필수이다. `[결정]` 만들 때 UNVMCAP에서 줄어든 양과 같다. 모든 컨트롤러가 보고한다 | [namespace-capacity.md](namespace-capacity.md#크기-용량-사용량) |
| 65:64, 67:66 | NPWG, NPWA | 32 KiB에 해당하는 블록 수 − 1. NPWG `[제품]`, NPWA `[결정]` | [namespace-io-hints.md](namespace-io-hints.md#쓰기와-할당-해제의-단위) |
| 69:68, 71:70 | NPDG, NPDA | 1 MiB에 해당하는 블록 수 − 1. NPDG `[제품]`, NPDA `[결정]` | 위와 같음 |
| 73:72 | NOWS | 128 KiB에 해당하는 블록 수 − 1 `[결정]` | [namespace-io-hints.md](namespace-io-hints.md#nows) |
| 95:92 | ANAGRPID | [아래](#anagrpid-바이트-9592) | [ana.md](ana.md) |
| 99 | NSATTR | 비트 0은 **어떤 이유로든** 쓰기가 막혀 있으면 1. 1이면 모든 쓰기가 실패해야 한다 | [write-protection-state.md](write-protection-state.md#상태가-바뀌었을-때의-보고), [media-write-block.md](media-write-block.md) |
| 101:100 | NVMSETID | 1h. NVM Set을 지원하지 않으면 0h여야 한다 | [nvm-sets.md](nvm-sets.md#identify-namespace) |
| 103:102 | ENDGID | 1h. Endurance Group을 지원하지 않으면 0h여야 한다 | 위와 같음 |
| 119:104 | NGUID | 세계에서 유일한 값. 맨 앞 4바이트는 만든 횟수 `[제품]` | [identifiers.md](identifiers.md#nguid의-구성) |
| 127:120 | EUI64 | 0h. 이전 펌웨어에서 만들어 EUI64가 있는 네임스페이스는 그 값을 유지한다 | [identifiers.md](identifiers.md#네임스페이스-식별자) |
| 191:128 | LBAF0~LBAF15 | [아래](#lba-형식-바이트-191128) | |
| 387:384 | 포맷된 횟수 `[제품]` | 만든 뒤 포맷이 성공한 횟수 | [format-progress.md](format-progress.md#포맷된-횟수-바이트-387384) |
| 388 | 이전 포맷 횟수의 표시 `[결정]` | 비트 0은 세기 전의 포맷 횟수를 모르면 1. 비트 7:1은 0 | [format-progress.md](format-progress.md#이전-횟수를-모르는-네임스페이스-바이트-388) |
| 4095:389 | 공급사 고유 | 0h `[결정]` | |

- 만들 때 NGUID, EUI64, UUID 서술자 가운데 하나 이상으로 세계에서 유일한 식별자를 알려야 한다. NGUID나 EUI64로 유일한 값을 줄 수 없으면 그 필드는 0h여야 한다. 추측한 값이나 시험용 값을 넣지 않는다.
- 규격은 NPWG 등의 설명에서 OPTPERF 비트를 "OPTPEFT"라고도 적었다. 같은 비트이다.

### NSFEAT (바이트 24)

| 비트 | 필드 | 값 |
|---|---|---|
| 7:5 | 예약 | 0 |
| 4 | OPTPERF | 1. NPWG, NPWA, NPDG, NPDA, NOWS를 모두 유효한 값으로 보고한다 |
| 3 | UIDREUSE | [1](identifiers.md#다시-쓰지-않기) `[결정]`. **NGUID와 EUI64가 모두 0h이면 반드시 0이다** |
| 2 | DAE | 1 `[결정]`. [Deallocated or Unwritten Logical Block 오류](dataset-management.md#오류를-켠-경우-dulbe1)를 지원 |
| 1 | NSABP | 0 `[결정]`. 네임스페이스마다 원자성을 다르게 보고하지 않는다. 호스트는 Identify Controller의 AWUN, AWUPF, ACWU를 쓴다 |
| 0 | THINP | NCAP < NSZE로 만든 네임스페이스이면 1, 아니면 0 `[결정]` |

- `[결정]` NSABP=0이므로 AWUN, AWUPF, ACWU는 지원하는 어느 LBA 형식에서도 지켜지는 블록 수여야 한다. NSABP를 1로 하면 NAWUN, NAWUPF, NACWU가 유효해지며 [값의 조건](atomicity.md#보고하는-필드의-값-조건)을 지켜야 한다.

### LBA 형식 (바이트 191:128)

형식마다 4바이트이다. 비트 31:26은 예약, 25:24는 Relative Performance(RP), 23:16은 LBA Data Size(LBADS, 2의 거듭제곱), 15:00은 Metadata Size(MS)이다. [Figure 250]

- **0번부터 차례로 빈틈없이 배치한다.** 형식의 수는 최대 16개이다. NLBAF보다 번호가 큰 자리는 0h로 채운다.
- 메타데이터가 없는 형식의 MS는 0h여야 한다.
- LBADS는 9(512바이트) 이상이어야 한다. 0h는 지원하지 않거나 지금 쓸 수 없는 형식이라는 뜻이다. `[결정]` 우리 제품은 NLBAF 이하의 번호에 0h를 쓰지 않는다.
- `[결정]` 펌웨어를 갱신해도 이미 쓰던 번호의 뜻을 바꾸지 않는다. FLBAS가 번호를 가리키기 때문이다. 새 형식은 뒤에 더한다.

| 번호 | 블록 데이터 | 메타데이터 | LBADS | MS |
|---|---|---|---|---|
| 0 | 512바이트 | 없음 | 9 | 0 |
| 1 | 512바이트 | 8바이트 | 9 | 8 |
| 2 | 4,096바이트 | 없음 | 12 | 0 |
| 3 | 4,096바이트 | 8바이트 | 12 | 8 |

- `[결정]` 위의 네 가지를 지원하고 NLBAF는 3이다. 널리 쓰는 두 블록 크기에, 보호 정보를 담을 수 있는 가장 작은 메타데이터(8바이트)가 있는 것과 없는 것을 두었다.
- `[결정]` RP는 4 KiB 읽기, queue depth 32의 성능을 형식끼리 비교해 정한다. 가장 빠른 형식이 00b이다. 모델마다 재서 보고한다.

### ANAGRPID (바이트 95:92)

| 명령을 받은 컨트롤러 | 값 |
|---|---|
| I/O 컨트롤러, 부 컨트롤러(ANA Reporting 지원) | 네임스페이스의 [그룹](ana.md#네임스페이스의-그룹-정하기). 1h~4h |
| 관리 전용 컨트롤러(ANA Reporting을 지원하지 않음). CNS 11h로 읽을 때 | **0h여야 한다** |

- 값이 바뀌고 Asymmetric Namespace Access Change Notices를 지원하며 켜 두었으면 [그 알림](ana.md#asymmetric-namespace-access-change-이벤트)을 보내야 한다. 우리 제품은 만들 때 정한 값을 바꾸지 않는다.
- ANA Persistent Loss인 컨트롤러는 [NUSE와 NVMCAP을 0h로 보고해야 한다](ana-commands.md#identify). ANA Inaccessible도 같으나 우리 제품은 [쓰지 않는다](ana.md#지원-범위와-구성).

## 공통 능력 (CNS 00h, NSID=FFFFFFFFh)

Namespace Management를 지원하는 컨트롤러가 모든 네임스페이스에 공통인 능력을 반환한다. 지원하지 않는 컨트롤러는 Invalid Namespace or Format으로 [중단한다](identify.md#nsid-검사).

`[결정]` 다음만 채우고 나머지는 0h로 한다. 호스트는 네임스페이스를 만들기 전에 이 값으로 형식을 고른다.

| 필드 | 값 |
|---|---|
| NSFEAT | 0Dh(UIDREUSE, DAE, THINP). THINP는 만들 수 있다는 뜻이다. OPTPERF는 0이다. 블록 크기가 정해지지 않아 NPWG 등을 줄 수 없다 |
| NLBAF, MC, DPC, RESCAP, DLFEAT, LBAF0~LBAF15 | 위의 표와 같은 값 |
| NMIC | 01h. 공유 네임스페이스를 만들 수 있다 |
| FPI | 80h |

## 호스트가 지키는 전제 (권장)

- OPTPERF가 1이면 NPWG, NPWA, NPDG, NPDA, NOWS로 I/O를 최적화한다.
- NSABP가 1이면 NAWUN, NAWUPF, NACWU를, 0이면 Identify Controller의 AWUN, AWUPF, ACWU를 쓴다.
- Read와 Write가 [NOIOB](namespace-io-hints.md#noiob) 경계를 넘지 않게 한다.

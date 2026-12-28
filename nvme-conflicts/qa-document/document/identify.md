# Identify 명령과 자료 구조 (06h)

NVM subsystem, 컨트롤러, 네임스페이스의 정보를 4,096바이트로 반환한다. [5.15] CDW10 비트 07:00(CNS)이 종류를 고른다. 이 문서는 CNS마다의 지원 여부, NSID 검사, 목록의 형식을 다룬다. 네임스페이스의 필드는 [identify-namespace.md](identify-namespace.md)에 있다.

## 공통 규칙

- 언제나 4,096바이트를 전송한다. 쓰지 않는 부분과 예약된 부분은 [0h로 채운다](reserved-fields.md#컨트롤러가-반환하는-데이터). [5.15.1]
- PRP2는 PRP List의 주소가 아니다. 데이터가 넘는 페이지 경계가 많아야 하나이기 때문이다. [5.15.1] 두 번째 페이지의 주소로 해석하고 [prp.md](prp.md#정렬-검사)대로 검사한다.
- 포맷이나 sanitize처럼 오래 걸리는 작업 중에도 [20 ms 안에](admin-commands.md#조회-명령을-바로-처리하기) 완료한다. `[제품]` 몇 시간씩 대답이 없으면 관리 소프트웨어가 장치가 죽은 것으로 판단한다.
- CNTID(CDW10 비트 31:16)는 CNS 12h~15h에서만, NVMSETID(CDW11 비트 15:00)는 CNS 04h에서만 쓴다. 다른 CNS에서는 [무시한다](reserved-fields.md#검사하지-않는-것). Namespace Management를 지원하는 컨트롤러는 CNTID를 반드시 지원한다. [5.15.1] UUID Index(CDW14 비트 06:00)는 [UUID 선택](uuid-selection.md)에 쓴다.

검사 순서 `[결정]`: [Admin 명령의 순서](reserved-fields.md#admin-명령의-예약된-비트)에서 NSID 바로 앞에 CNS를 넣는다. CNS를 알아야 NSID를 쓰는지 알 수 있다.

1. 지원하지 않거나 예약된 CNS → Invalid Field in Command [5.15.1]
2. NSID → [아래 표](#nsid-검사)
3. 예약된 비트
4. UUID Index가 0h가 아닌데 [쓸 수 없는 값](uuid-selection.md#uuid를-지정한-명령) → Invalid Field in Command [8.24.2]
5. 데이터 포인터

## CNS마다의 지원

| CNS | 내용 | I/O 컨트롤러 | 관리 전용 컨트롤러 | 문서 |
|---|---|---|---|---|
| 00h | Identify Namespace | 지원 | 지원 | [identify-namespace.md](identify-namespace.md) |
| 01h | Identify Controller | 지원 | 지원 | [identify-controller.md](identify-controller.md) |
| 02h | Active Namespace ID list | 지원 | 지원. 늘 비어 있다 | [아래](#네임스페이스-목록-cns-02h-10h) |
| 03h | Namespace Identification Descriptor list | 지원 | 지원. active NSID가 없어 늘 중단한다 | [namespace-id-descriptors.md](namespace-id-descriptors.md) |
| 04h | NVM Set List | 지원 | 지원 | [nvm-sets.md](nvm-sets.md#nvm-set-list-identify-cns-04h) |
| 10h | Allocated Namespace ID list | 지원 | 지원 | [아래](#네임스페이스-목록-cns-02h-10h) |
| 11h | 할당된 NSID의 Identify Namespace | 지원 | 지원 | [아래](#할당된-nsid의-identify-namespace-cns-11h) |
| 12h, 13h | Controller List | 지원 | 지원 | [아래](#controller-list-cns-12h-13h) |
| 14h, 15h | Primary Controller Capabilities, Secondary Controller List | 주 컨트롤러만 지원 | 지원하지 않음 | [virtualization.md](virtualization.md#조회) |
| 16h | Namespace Granularity List | 지원하지 않음 `[결정]` | 지원하지 않음 | [namespace-granularity-list.md](namespace-granularity-list.md) |
| 17h | UUID List | 지원 `[결정]` | 지원 `[결정]` | [uuid-selection.md](uuid-selection.md#uuid-list의-형식) |

- CNS 10h~13h는 Namespace Management를 지원하는 컨트롤러에서 필수이다. [Figure 248] `[결정]` Namespace Management를 지원하지 않는 [부 컨트롤러](secondary-controllers.md)도 지원한다.

## NSID 검사

[5.15.2, 6.1.5] NN은 [1,024](namespace-management.md#지원)이다.

| CNS | 0h | active | 할당되었지만 연결되지 않음 | 할당되지 않음 | NN보다 크고 FFFFFFFEh보다 작음 | FFFFFFFEh | FFFFFFFFh |
|---|---|---|---|---|---|---|---|
| 00h | 가 | 정상 | 0으로 채운 데이터 | 0으로 채운 데이터 | 가 | 가 | 공통 능력. 부 컨트롤러는 **가** |
| 02h, 10h | 처음부터 | 정상 | 정상 | 정상 | 빈 목록 `[결정]` | **가** | **가** |
| 03h | 가 | 정상 | 나 | 나 | 가 | 가 | 나 |
| 11h | **가** | 정상 | 정상 | 0으로 채운 데이터 | **가** | **가** | **가** |
| 12h | 가 | 정상 | 정상. 연결된 컨트롤러만 | 나 | 가 | 가 | **나** |

- 가: **Invalid Namespace or Format**으로 중단. 나: **Invalid Field in Command**로 중단.
- CNS 11h와 12h는 FFFFFFFFh의 상태가 서로 다르다. 11h는 Invalid Namespace or Format [5.15.2.7], 12h는 Invalid Field in Command이다. [5.15.2.8]
- CNS 02h와 10h의 FFFFFFFEh와 FFFFFFFFh, 11h와 12h의 FFFFFFFFh를 중단하는 것은 규격의 권장(should)이며 그대로 따른다. `[결정]`
- CNS 02h와 10h의 NSID는 대상 네임스페이스가 아니라 목록의 시작점이다. 그래서 0h와, 가리키는 네임스페이스가 없는 번호도 받는다.
- CNS 00h의 FFFFFFFFh는 Namespace Management를 지원하는 컨트롤러에서만 모든 네임스페이스에 공통인 능력을 반환한다. 지원하지 않는 부 컨트롤러는 반드시 중단한다. [5.15.2.1]
- 나머지 CNS(01h, 04h, 13h~15h, 17h)는 NSID를 쓰지 않는다. 0h가 아니면 [Invalid Field in Command로 중단한다](command-format.md#nsid를-쓰지-않는-명령).

## 네임스페이스 목록 (CNS 02h, 10h)

- NSID 필드보다 **큰** NSID를 오름차순으로 최대 1,024개 반환한다. 4바이트씩이고 남는 자리는 0h이다. [4.10, 5.15.2.3, 5.15.2.6]
- 02h에는 명령을 받은 컨트롤러의 active NSID를, 10h에는 NVM subsystem의 할당된 NSID를 모두 넣는다.

예: 1, 3, 7이 할당되었고 이 컨트롤러에는 1과 7만 연결됨

| CNS | NSID | 목록 |
|---|---|---|
| 02h | 0h | 1, 7 |
| 02h | 1h | 7 |
| 10h | 0h | 1, 3, 7 |
| 10h | 7h | 빈 목록 |
| 10h | FFFFFFFEh | Invalid Namespace or Format |

## 할당된 NSID의 Identify Namespace (CNS 11h)

- 명령을 받은 컨트롤러에 연결되지 않은 네임스페이스도 CNS 00h와 같은 형식으로 반환한다. [5.15.2.7] 내용은 그 네임스페이스를 연결한 컨트롤러가 CNS 00h로 반환하는 것과 같다. `[결정]` 단, 관리 전용 컨트롤러는 ANA Reporting을 지원하지 않으므로 [ANAGRPID를 0h로](identify-namespace.md#anagrpid-바이트-9592) 보고해야 한다. [5.15.2.1]
- 복구 중의 NUSE는 [power-loss-recovery.md](power-loss-recovery.md#복구-중의-admin-명령)를 CNS 00h와 똑같이 적용한다. `[결정]`

## Controller List (CNS 12h, 13h)

- CNTID보다 **크거나 같은** 컨트롤러 번호를 오름차순으로 최대 2,047개 반환한다. 바이트 01:00은 항목 수이고, 바이트 02부터 2바이트씩 번호를 둔다. [4.11, 5.15.2.8, 5.15.2.9]
- 12h에는 NSID의 네임스페이스에 연결된 컨트롤러만, 13h에는 NVM subsystem의 모든 컨트롤러를 넣는다. 13h에는 관리 전용 컨트롤러와 Offline인 부 컨트롤러도 넣는다. `[결정]`
- Offline인 부 컨트롤러의 [연결은 유지되므로](virtualization.md#online과-offline) 12h에도 넣는다. `[결정]`
- 아무 컨트롤러에도 연결되지 않은 네임스페이스이면 12h는 항목 수가 0인 목록이다. `[결정]`

## 호스트가 지키는 전제

[5.15.1]

- CNTID를 쓰지 않는 CNS에서는 CNTID를 0h로 둔다. (필수) 0h도 유효한 컨트롤러 번호이므로 컨트롤러는 이 값으로 판단하지 않는다.
- CNS 04h가 아니면 NVMSETID를 0h로 둔다. (권장)
- 규격 1.0을 따르는 컨트롤러에는 1.0이 정한 CNS 값만, 1.1을 따르는 컨트롤러에는 1.1이 정한 CNS 값만 보낸다. (권장) 우리 제품은 1.4를 보고하므로 해당하지 않는다.

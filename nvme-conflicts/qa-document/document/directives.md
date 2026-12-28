# Directive: 명령, 지원 보고, 켜고 끄기

호스트와 컨트롤러가 추가 정보를 주고받는 기능이다. [9] Streams의 자원과 조회는 [streams.md](streams.md), 스트림을 열고 닫는 것과 Streams를 끄는 절차는 [stream-lifecycle.md](stream-lifecycle.md)에 있다.

## 지원

| Directive Type | 값 | I/O 명령에 사용 | 지원 |
|---|---|---|---|
| Identify | 00h | 아니요 | 지원. Directive를 지원하면 필수이다 [9.2] |
| Streams | 01h | 예 | 지원 `[제품]` |
| 나머지 | 02h~FFh | | 지원하지 않음 |

Directive를 지원하는 컨트롤러는 다음을 모두 지켜야 한다. [9]

- OACS 비트 5를 1로 보고한다.
- Directive Send(19h)와 Directive Receive(1Ah)를 지원한다.
- Identify Directive를 지원한다.

I/O 명령에 쓰는 Directive Type은 0Fh 이하여야 한다. I/O 명령의 DTYPE이 4비트이기 때문이다. [9.1] 새 Directive를 더할 때도 지킨다.

| 컨트롤러 | 지원 |
|---|---|
| I/O 컨트롤러(부 컨트롤러 제외) | 지원 `[제품]` |
| [부 컨트롤러](secondary-controllers.md) | 지원하지 않는다 `[결정]`. 규격상 NSID=FFFFFFFFh인 Enable Directive는 NVM subsystem 전체에 적용되므로, 지원하면 가상 머신 하나가 다른 가상 머신의 Streams까지 끌 수 있다 |
| 관리 전용 컨트롤러 | 지원하지 않는다 `[결정]`. 연결된 네임스페이스도 I/O 명령도 없다 |

지원하지 않는 컨트롤러는 OACS 비트 5와 두 명령의 [CSUPP](commands-supported-log.md)를 0으로 하고, 두 명령을 Invalid Command Opcode로 중단한다.

## 명령 필드

Directive Send와 Directive Receive의 형식은 같다. [5.9, 5.10]

| 위치 | 필드 | 뜻 |
|---|---|---|
| CDW10 | NUMD | 전송할 dword 수. 0's based |
| CDW11 비트 31:16 | DSPEC | Streams에서는 stream identifier. Release Identifier만 쓴다 |
| CDW11 비트 15:08 | DTYPE | Directive Type |
| CDW11 비트 07:00 | DOPER | 할 동작 |
| CDW12 | | Enable Directive와 Allocate Resources만 쓴다 |

지원해야 하는 동작은 다음이 전부이다. [Figure 512, 516]

| DTYPE | 명령 | DOPER | 동작 | 데이터 | NSID=FFFFFFFFh |
|---|---|---|---|---|---|
| 00h | Receive | 01h | [Return Parameters](#return-parameters-identify) | 4,096바이트 | Invalid Field in Command [9.2.1.1] |
| 00h | Send | 01h | [Enable Directive](#enable-directive) | 없음 | NVM subsystem 전체에 적용 [9.2.2.1] |
| 01h | Receive | 01h | [Return Parameters](streams.md#return-parameters) | 32바이트 | 지원 [9.3.1.1] |
| 01h | Receive | 02h | [Get Status](streams.md#get-status) | 131,072바이트 | 지원 [9.3.1.2] |
| 01h | Receive | 03h | [Allocate Resources](streams.md#allocate-resources) | 없음 | Invalid Field in Command `[결정]` |
| 01h | Send | 01h | [Release Identifier](stream-lifecycle.md#release-identifier) | 없음 | Invalid Field in Command [9.3.2.1] |
| 01h | Send | 02h | [Release Resources](stream-lifecycle.md#release-resources) | 없음 | Invalid Field in Command `[결정]` |

- Directive Receive는 NUMD와 데이터 구조의 크기 가운데 **작은 쪽만큼만** 전송한다. [5.9]
- `[결정]` 데이터를 전송하지 않는 동작에서는 NUMD와 DPTR를 무시한다.
- `[결정]` 동작이 쓰지 않는 DSPEC은 무시한다.

### 검사 순서

`[결정]` 위에서부터 검사하고 처음 해당하는 상태로 중단한다. 중단하면 아무것도 바꾸지 않는다.

| 순서 | 조건 | 상태 |
|---|---|---|
| 1 | opcode, CID, sanitize 제한. 두 명령은 sanitize 중에 [허용하지 않는다](sanitize-operation.md#진행-중과-실패-상태의-명령-제한) | [공통 검사](reserved-fields.md#admin-명령의-예약된-비트) |
| 2 | NSID가 0h이거나, FFFFFFFFh가 아니면서 NN보다 큼 | Invalid Namespace or Format |
| 2 | inactive NSID | Invalid Field in Command |
| 3 | [예약된 비트](reserved-fields.md#검사하는-비트)가 0이 아님 | Invalid Field in Command `[제품]` |
| 4 | DTYPE이 지원하지 않는 Directive | Invalid Field in Command [9] |
| 5 | DTYPE=01h인데 이 호스트에 Streams가 [꺼져 있음](#켜짐-상태) | Invalid Field in Command [9] |
| 6 | DOPER이 위의 표에 없음 | Invalid Field in Command |
| 7 | NSID=FFFFFFFFh를 지원하지 않는 동작 | Invalid Field in Command |
| 8 | 데이터를 전송하는 동작의 요청 길이가 MDTS를 넘거나 [데이터 포인터](data-pointer-check.md)가 잘못됨 | 각 문서 |
| 9 | 동작마다의 조건 | 각 동작 |

- 5는 Return Parameters, Release Resources를 포함한 Streams의 **모든** 동작에 적용한다. [9]
- `[결정]` NSID=FFFFFFFFh이면, 명령을 받은 컨트롤러에 연결된 네임스페이스 가운데 하나라도 이 호스트에 켜져 있으면 켜진 것으로 본다.

## 켜짐 상태

`[결정]` Streams가 켜졌는지는 **(호스트, 네임스페이스)마다 하나**로 관리한다. 아래의 규격 문장이 모두 이 한 규칙으로 지켜진다.

- 호스트는 [Host Identifier](reservation.md#host-identifier-fid-81h)로 구별한다. **0h가 아닌 같은 값을 쓰는 컨트롤러는 같은 호스트**이다. 0h인 컨트롤러는 저마다 다른 호스트이다.
- Identify Directive는 언제나 켜져 있고 끌 수 없다. [9.2.2.1]
- Streams는 처음에 꺼져 있다. `[결정]` 새 네임스페이스와 처음 나타난 호스트도 같다.

규격이 요구하는 결과 [9.2.2.1]

| 일 | 공유 네임스페이스의 켜짐 상태 |
|---|---|
| 컨트롤러의 Host Identifier를 다른 컨트롤러와 같은(0h가 아닌) 값으로 설정 | 그 호스트의 다른 컨트롤러와 같아져야 한다 |
| 다른 컨트롤러와 같은(0h가 아닌) Host Identifier를 가진 컨트롤러를 활성화 | 위와 같음 |
| 리셋이 아닌 방법으로 한 컨트롤러에서 켜거나 끔 | 같은 호스트의 다른 모든 컨트롤러에도 바뀌어야 한다 |

### 상태가 없어지는 때

| 일 | 결과 |
|---|---|
| NVM Subsystem Reset, 전원 인가 | 모든 호스트와 네임스페이스에서 꺼진다 [9.2.2.1] |
| Controller Level Reset | 같은 호스트의 활성화된 컨트롤러가 **연결되어 있는** 네임스페이스는 그대로 둔다. 나머지는 꺼진다 [9.2.2.1] |
| Host Identifier 변경, 네임스페이스 분리 | `[결정]` 그 뒤 옛 호스트의 활성화된 컨트롤러가 하나도 연결되어 있지 않은 네임스페이스에서는 옛 호스트의 상태가 꺼진다 |
| 네임스페이스 삭제 | 없어진다 |

- 꺼지면 그 호스트의 스트림과 자원을 [모두 해제한다](stream-lifecycle.md#한꺼번에-해제하는-때). [9.3]
- `[결정]` 리셋으로 꺼질 때는 [남은 쓰기를 기다리는 절차](stream-lifecycle.md#streams를-끌-때)를 적용하지 않는다. 명령이 이미 없어졌다. 완료한 쓰기의 데이터는 [평소처럼 보존한다](controller-enable-reset.md#데이터-보존).
- `[결정]` Format NVM, sanitize, 쓰기 보호 전환, 리셋 없는 펌웨어 활성화는 켜짐 상태를 바꾸지 않는다.
- Host Identifier는 리셋하면 0h로 돌아간다. 다시 같은 값으로 설정하면 그때 위의 표대로 상태를 이어받는다.

예: 네임스페이스 1을 컨트롤러 A, B, C가 공유한다. A와 B는 Host Identifier가 5h이다.

| 순서 | 결과 |
|---|---|
| A에서 Streams를 켬 | A와 B에서 켜짐. C에서는 꺼짐 |
| C의 Host Identifier를 5h로 설정 | C에서도 켜짐 |
| A에 Controller Reset | B와 C에서는 켜진 그대로. A는 Host Identifier가 0h인 새 호스트이므로 꺼짐 |
| A의 Host Identifier를 다시 5h로 설정 | A에서도 켜짐 |
| B에서 Streams를 끔 | A, B, C 모두 꺼짐 |

## Return Parameters (Identify)

Directive Receive, DTYPE=00h, DOPER=01h. 4,096바이트를 반환한다. [Figure 513]

| 바이트 | 비트 | 내용 | 값 |
|---|---|---|---|
| 31:00 (Directives Supported) | 00 | Identify Directive 지원 | **항상 1** |
| | 01 | Streams Directive 지원 | 1 |
| | 255:02 | 예약 | 0 |
| 63:32 (Directives Enabled) | 00 | Identify Directive 켜짐 | **항상 1** |
| | 01 | Streams Directive 켜짐 | 이 호스트와 네임스페이스의 현재 상태 |
| | 255:02 | 예약 | 0 |
| 4095:64 | | 예약 | 0h |

## Enable Directive

Directive Send, DTYPE=00h, DOPER=01h. 데이터를 전송하지 않는다. CDW11의 DTYPE(00h)과 CDW12의 DTYPE(켜거나 끌 대상)을 혼동하지 않는다. [Figure 514]

| CDW12 비트 | 필드 | 뜻 |
|---|---|---|
| 31:16, 07:01 | 예약 | |
| 15:08 | DTYPE | 켜거나 끌 Directive |
| 00 | ENDIR | 1이면 켜고 0이면 끈다 |

| CDW12의 DTYPE | ENDIR | 처리 |
|---|---|---|
| 00h | 0, 1 | Invalid Field in Command [9.2.2.1] |
| 01h | 1 | Streams를 켠다. 이미 켜져 있으면 아무것도 바꾸지 않고 성공 `[결정]` |
| 01h | 0 | [Streams를 끄는 절차](stream-lifecycle.md#streams를-끌-때)를 따른다. 이미 꺼져 있으면 바로 성공 `[결정]` |
| 지원하지 않는 값 | 1 | Invalid Field in Command [9.2.2.1] |
| 지원하지 않는 값 | 0 | Invalid Field in Command `[결정]` |

- NSID=FFFFFFFFh이면 **NVM subsystem의 모든 네임스페이스와 모든 컨트롤러**에 적용한다. 다른 호스트의 상태도 바뀐다. [9.2.2.1] `[결정]` 명령을 처리할 때 연결되어 있는 네임스페이스와 활성화된 컨트롤러가 대상이다. 나중에 만들거나 연결한 네임스페이스에는 적용하지 않는다.
- 쓰기 보호된 네임스페이스에서도 [허용한다](write-protection-commands.md#허용하는-명령).

## I/O 명령에서 쓰기

Directive를 쓰는 I/O 명령은 [Write](write.md#directive)뿐이다. 결합 명령의 Write도 된다. [9.1] 켜짐은 명령을 보낸 호스트와 그 네임스페이스의 상태로 판단한다.

| Streams | DTYPE | DSPEC | 처리 [9.1] |
|---|---|---|---|
| 꺼짐 | 모든 값 | 모든 값 | 두 필드를 **무시**하고 보통 쓰기로 처리. DTYPE이 02h~0Fh여도 오류가 아니다 |
| 켜짐 | 0h | 모든 값 | 두 필드를 무시하고 보통 쓰기로 처리 |
| 켜짐 | 1h | 0h | 보통 쓰기로 처리 |
| 켜짐 | 1h | 0001h~FFFFh | [그 스트림에 쓴다](stream-lifecycle.md#열기) |
| 켜짐 | 2h~Fh | 모든 값 | Invalid Field in Command로 중단 |

- `[결정]` 이 검사는 [I/O 검사 순서](command-common.md#검사-순서)의 11이다. 앞의 검사에 걸린 Write는 스트림을 열지 않는다.
- 스트림은 데이터를 어디에 모아 둘지에만 영향을 준다. 원자성, FUA, [쓰기 완료 규칙](write-cache.md#쓰기-완료-규칙), 보호 정보, 읽기 결과는 보통 쓰기와 같다. `[결정]`

## 호스트가 지키는 전제 (권장)

- Directive를 쓰기 전에 Return Parameters로 지원 여부를 확인하고 Enable Directive로 켠다. [9]

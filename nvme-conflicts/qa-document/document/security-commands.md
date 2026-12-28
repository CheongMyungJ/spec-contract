# Security Send와 Security Receive

Admin 명령이다(Security Send 81h, Security Receive 82h). [5.25, 5.26] Security Send로 보안 프로토콜의 요청을 보내고, Security Receive로 그 결과를 받는다. 이 문서는 두 명령의 공통 규칙이다. RPMB의 데이터 형식과 요청별 처리는 [rpmb.md](rpmb.md)에 있다.

## 지원하는 프로토콜

| SECP | Security Send | Security Receive |
|---|---|---|
| 00h | Invalid Field in Command | [지원하는 프로토콜의 정보](#secp00h)를 반환한다 |
| EAh | [RPMB 요청](rpmb.md#요청과-응답) | [RPMB 응답](rpmb.md#요청과-응답) |
| 나머지(예약 값 포함) | Invalid Field in Command | Invalid Field in Command |

- 지원하지 않는 SECP와 예약된 SECP는 **두 명령 모두 Invalid Field in Command**로 중단한다. 규격은 Security Receive에 "지원하지 않는 값", Security Send에 "예약 값"이라고 적었지만 똑같이 처리한다. [Figure 338, 342]
- `[결정]` TCG(SECP 01h, 02h 등)는 지원하지 않는다. 지원하게 되면 이 문서의 [기다리기](#처리-중인-security-send-기다리기)가 TCG의 명령 순서 규칙과 맞는지 먼저 확인한다.

## 필드와 검사

| 위치 | 필드 | 뜻 |
|---|---|---|
| CDW10 비트 31:24 | SECP | 보안 프로토콜 |
| CDW10 비트 23:16, 15:08 | SPSP1, SPSP0 | 프로토콜마다 다른 값의 상위, 하위 8비트(이하 SPSP) |
| CDW10 비트 07:00 | NSSF | SECP=EAh에서 RPMB target. 그 밖에는 예약이며 [무시한다](reserved-fields.md#검사하지-않는-것) |
| CDW11 | TL (Send), AL (Receive) | 보낼 길이, 받을 수 있는 최대 길이. 바이트 단위(INC_512=0) |

`[결정]` 위에서부터 검사하고 처음 해당하는 상태로 중단한다. 중단한 명령은 데이터를 전송하지 않는다. 8만 예외로, 프레임을 가져온 뒤 검사한다.

| 순서 | 검사 | 상태 |
|---|---|---|
| 1 | opcode, CID 겹침, [sanitize 제한](sanitize-operation.md#진행-중과-실패-상태의-명령-제한) | 각 문서 |
| 2 | NSID가 [0h가 아님](command-format.md#nsid를-쓰지-않는-명령) | Invalid Field in Command |
| 3 | [예약된 비트](reserved-fields.md#검사하는-비트)가 0이 아님 | Invalid Field in Command `[제품]` |
| 4 | 지원하지 않거나 예약된 SECP | Invalid Field in Command [5.25, 5.26] |
| 5 | SPSP가 SECP=EAh에서 0001h가 아님, SECP=00h에서 [아래 표](#secp00h)에 없음 | Invalid Field in Command |
| 6 | SECP=EAh에서 NSSF가 [지원하는 target 수](rpmb.md#지원-범위) 이상임(없는 target) | Invalid Field in Command |
| 7 | TL이나 AL이 [MDTS](data-pointer-check.md#전송과의-순서)를 넘음, 그다음 데이터 포인터 | Invalid Field in Command, [데이터 포인터의 상태](data-pointer-check.md) |
| 8 | Send의 [프레임](rpmb.md#명령-형식)이 잘못됨 | rpmb.md |
| 9 | Receive에서 [기다리기](#처리-중인-security-send-기다리기)와 [결과가 있는지](#받을-결과가-없을-때) | Command Sequence Error |

- 반환할 데이터가 AL보다 길면 앞에서부터 AL만큼만 보내고 성공으로 완료한다. AL이 0h이면 데이터 없이 성공으로 완료한다. AL보다 짧으면 있는 만큼만 보낸다. `[결정]`
- 두 명령 모두 끝나면 상태를 담은 CQE를 Admin Completion Queue에 올린다. [5.25.1, 5.26.1]

## SECP=00h

Security Receive에 SECP=00h가 오면 컨트롤러가 지원하는 보안 프로토콜의 정보를 반환한다. [5.25.2] 앞선 Security Send와 관계가 없으므로 [기다리지 않고](#처리-중인-security-send-기다리기) 바로 응답한다.

`[결정]` 형식은 아래 표와 같다. 숫자는 모두 big-endian이다. 형식의 근거는 SPC-4인데 `standard/`에 원문이 없어 **대조하지 못했다.** 이대로 구현하되, SPC-4를 구하면 대조하고 다르면 SPC-4를 따르도록 이 문서를 먼저 고친다.

| SPSP | 반환할 데이터 |
|---|---|
| 0000h | 지원하는 프로토콜 목록. 바이트 05:00은 0h, 바이트 06~07은 목록의 길이 0002h, 바이트 08은 00h, 바이트 09는 EAh. 모두 10바이트이고 목록은 오름차순이다 |
| 0001h | 인증서 정보. 인증서가 없으므로 바이트 00~03이 모두 0h(길이 0)인 4바이트 |
| 나머지 | Invalid Field in Command |

## 처리 중인 Security Send 기다리기

`[제품]` 처리 도중의 상태로 답하면 호스트가 잠금이 풀리기 전의 결과를 새 결과로 믿는다.

- `[제품]` Security Receive를 처리하려 할 때 먼저 온 Security Send가 끝나지 않았으면, **그 Send가 끝난 뒤의 상태로 응답한다.** 이전 결과나 도중의 결과를 반환하지 않는다.
- `[제품]` **T_sec_wait**(5초)가 지나도 Send가 끝나지 않으면 Receive를 **Command Sequence Error**(SCT 0h, SC 0Ch)로 중단한다. 데이터를 전송하지 않는다. `[결정]` DNR은 0이다. Send가 끝난 뒤 다시 보내면 성공할 수 있다.

나머지 규칙 `[결정]`

- 기다릴 대상은 **같은 컨트롤러가** Receive보다 먼저 가져왔고 SECP, SPSP, NSSF가 같은 Send이다. 여러 개이면 모두 기다린다. 가져왔지만 시작하지 않은 것도 넣는다. 다른 컨트롤러의 Send는 [이 컨트롤러가 돌려줄 결과](rpmb.md#결과의-보관)를 바꾸지 않으므로 기다리지 않는다.
- "끝났다"는 Send의 상태가 정해지고 결과가 반영된 때이다. 성공, 실패, Abort로 인한 중단을 가리지 않는다. Send의 CQE도 Receive의 CQE보다 먼저 올린다.
- SECP, SPSP, NSSF가 같은 Send는 가져온 순서대로 하나씩 처리한다. **Receive보다 나중에 가져온, 이 셋이 같은 Send는 그 Receive가 끝난 뒤에 시작한다.** NSSF가 다르면 서로 기다리지 않는다. RPMB target은 서로 독립이다. [8.10] 뒤의 Send가 앞의 Receive가 받을 결과를 바꾸지 않는다.
- 시간은 [검사](#필드와-검사) 1~7을 통과해 기다리기 시작한 때부터 잰다. 기다릴 Send가 여럿이어도 한 번만 잰다. Bus Master가 꺼져 있는 시간은 뺀다. 다 끝나면 한도를 채우지 않는다.
- RPMB의 인증 쓰기는 일부러 [3초 늦추거나](rpmb.md#인증-실패가-거듭될-때) [Boot Partition 쓰기가 끝나기를 기다릴](rpmb.md#쓰는-중인-boot-partition을-잠글-때) 수 있다. 이 시간도 5초에 넣는다. 3초 지연 하나만으로는 한도에 걸리지 않지만, 요청이 겹쳐 쌓이거나 Boot Partition 쓰기가 길면 걸릴 수 있다.
- 한도가 지나도 Send는 중단하지 않고 끝까지 처리한다. 결과는 버리지 않으며 나중의 Receive로 받을 수 있다.
- 기다리는 동안 다른 Admin 명령과 I/O를 막지 않는다. [조회 명령의 20 ms 한도](admin-commands.md#조회-명령을-바로-처리하기)는 그대로 지킨다. 두 명령에는 이 한도를 적용하지 않는다.

기다리는 동안 생기는 일 `[결정]`

| 일 | 기다리던 Receive |
|---|---|
| Receive에 [Abort](abort.md#이미-처리-중인-명령) | Command Abort Requested로 중단. Send는 계속한다 |
| sanitize 시작 | Sanitize In Progress로 중단 |
| Controller Level Reset, [셧다운에서 명령 버리기](shutdown.md#남은-명령-버리기) | 명령이 없어진다 |

| 상황 | 결과 |
|---|---|
| Send 처리 중에 Receive가 오고 40 ms 뒤 Send가 끝남 | Send를 완료한 다음 새 결과로 Receive를 완료 |
| 5초가 지나도 Send가 끝나지 않음 | Receive는 Command Sequence Error, DNR=0. Send는 계속 |
| Send 처리 중에 SECP=00h인 Receive | 바로 응답 |
| Send 처리 중에 SECP=01h인 Receive | 바로 Invalid Field in Command |
| 기다리던 Send가 Invalid Field in Command로 끝남 | [받을 결과가 없으므로](#받을-결과가-없을-때) Command Sequence Error, DNR=1 |

## 받을 결과가 없을 때

`[결정]` 기다릴 Send가 없고 [보관한 결과](rpmb.md#결과의-보관)도 없으면 Receive를 Command Sequence Error로 중단하고 DNR을 1로 한다. 이 상태는 Security Send와 Security Receive의 순서를 어긴 것을 알리는 데 쓰인다. [4.6.1.2.1] 호스트는 DNR로 [시간이 지나 중단한 것](#처리-중인-security-send-기다리기)(DNR=0)과 구별한다.

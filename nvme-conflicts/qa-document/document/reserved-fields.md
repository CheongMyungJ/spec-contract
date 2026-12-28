# 예약된 비트와 예약 값

레지스터, 명령, 컨트롤러가 반환하는 데이터에 공통인 규칙이다.

## 용어

| 용어 | 뜻 | 예 |
|---|---|---|
| 예약된 비트 | 비트, 바이트, 필드 전체가 예약되어 뜻이 없음 | CDW0 비트 13:10, 명령의 바이트 15:08, Abort의 CDW11 |
| 예약 값 | 뜻이 있는 필드에 규격이 뜻을 정하지 않은 값이 들어 있음 | PSDT=11b, FUSE=11b, Sanitize의 SANACT=000b |

둘은 처리가 다르다. I/O 명령에서 예약된 비트는 무시하지만, **예약 값은 I/O 명령에서도 반드시 오류로 보고한다.** [1.7.5]

## 명령 처리

| | Admin 명령 | I/O 명령 |
|---|---|---|
| 예약된 비트가 0이 아님 | [검사하는 비트](#검사하는-비트)이면 Invalid Field in Command로 중단 `[제품]` | 검사하지 않고 0일 때와 똑같이 처리 `[제품]` |
| 예약 값이나 지원하지 않는 값 | 중단 | 중단 |

규격은 예약된 비트를 검사할 의무를 두지 않으므로 [1.7.5] 둘 다 규격에 맞는다. 관리 명령에서는 모르는 요청을 성공했다고 답하지 않고, I/O 명령에서는 검사 비용을 아끼기 위해 나눈 것이다.

### Admin 명령의 예약된 비트

- `[제품]` 검사 대상은 Submission Queue Entry 64바이트 안에서 **그 opcode의 어떤 용법에서도 예약인 비트**뿐이다. 하나라도 0이 아니면 Invalid Field in Command로 중단한다.
- 용법은 NVMe 1.4c의 정의로 판단한다. 우리 제품이 지원하지 않는 FID, LID, CNS의 용법도 넣는다. `[결정]`
- 중단한 명령은 아무것도 바꾸지 않는다. Feature 값, 큐, 네임스페이스, 펌웨어 슬롯이 그대로여야 한다.
- `[결정]` DNR은 1로 둔다. 명령을 고쳐야 풀린다.
- `[결정]` 검사 순서: opcode, CID 겹침, sanitize 제한, NSID 다음에 예약된 비트를 검사하고, 그다음 데이터 포인터를 검사한다. 명령별 문서에 순서가 있으면 그것을 따른다.
- `[결정]` 제조사 고유 Admin 명령에도 적용한다. 우리가 정의한 어떤 용법에서도 쓰지 않는 비트를 예약으로 본다. NVMe-MI Send와 NVMe-MI Receive는 NVMe Management Interface 규격의 정의를 따른다.

#### 검사하는 비트

모든 Admin 명령에서 CDW0 비트 13:10과 바이트 15:08(CDW2, CDW3)을 검사한다. [4.2] 명령별로 더 검사하는 비트는 다음과 같다. 지원하는 명령에만 적용한다.

| 명령 | CDW10~CDW15에서 검사하는 비트 | DPTR에서 검사하는 부분 |
|---|---|---|
| Abort [5.1] | CDW11~15 | 전체 |
| Asynchronous Event Request [5.2], Keep Alive [5.16] | CDW10~15 | 전체 |
| Create I/O Completion Queue [5.3] | CDW11 비트 15:02, CDW12~15 | PRP2 |
| Create I/O Submission Queue [5.4] | CDW11 비트 15:03, CDW12 비트 31:16, CDW13~15 | PRP2 |
| Delete I/O Completion Queue, Delete I/O Submission Queue [5.5, 5.6] | CDW10 비트 31:16, CDW11~15 | 전체 |
| Doorbell Buffer Config [5.7] | CDW10~15 | 없음 |
| Device Self-test [5.8] | CDW10 비트 31:04, CDW11~15 | 전체 |
| Directive Receive [5.9, 9.3.1.3] | CDW12 비트 31:16, CDW14~15 | 없음 |
| Directive Send [5.10, 9.2.2.1] | CDW12 비트 31:16과 07:01, CDW14~15 | 없음 |
| Firmware Commit [5.11] | CDW10 비트 30:06, CDW11~15 | 전체 |
| Firmware Image Download [5.12] | CDW12~15 | 없음 |
| Get Features [5.13] | CDW10 비트 31:11, CDW12~13, CDW14 비트 31:07, CDW15 | 없음 |
| Get Log Page [5.14] | CDW10 비트 14:12, CDW14 비트 31:07, CDW15 | 없음 |
| Identify [5.15] | CDW10 비트 15:08, CDW11 비트 31:16, CDW12~13, CDW14 비트 31:07, CDW15 | 없음 |
| Namespace Attachment, Namespace Management [5.19, 5.20] | CDW10 비트 31:04, CDW11~15 | 없음 |
| Virtualization Management [5.22] | CDW10 비트 15:11과 07:04, CDW11 비트 31:16, CDW12~15 | 전체 |
| Set Features [5.21] | CDW10 비트 30:08. SV와 관계없다 | 없음 |
| Format NVM [5.23] | CDW10 비트 31:12, CDW11~15 | 전체 |
| Sanitize [5.24] | CDW10 비트 31:10, CDW12~15 | 전체 |
| Security Receive, Security Send [5.25, 5.26] | CDW12~15 | 없음 |
| Get LBA Status [5.27] | CDW13 비트 23:16, CDW14~15 | 없음 |

- 여기에 없는 명령을 지원하게 되면 같은 기준으로 표에 더한다. `[결정]`
- `[제품]` 데이터를 전송하지 않는 명령의 DPTR과, 큐를 만드는 명령의 PRP2는 그 opcode에서 전혀 쓰이지 않으므로 검사해서 중단한다. [5.1~5.6]

#### 검사하지 않는 것

`[제품]` 다음은 예약된 비트 규칙으로 중단하지 않는다. 그 용법에서 쓰이지 않으면 값을 무시하고 0일 때와 똑같이 처리한다.

- **경우에 따라 쓰이는 필드.** 이번 명령에서는 예약이거나 쓰이지 않더라도 마찬가지이다.
  - 데이터를 전송하는 명령에서 전송이 메모리 페이지 경계를 넘지 않을 때의 PRP2
  - Set Features의 CDW11~CDW15와 Get Features의 CDW11. FID마다 뜻이 다르고, 예컨대 Host Memory Buffer는 Set Features의 CDW11~CDW15를 모두 쓴다. [5.21.1.13] 따라서 WCE의 CDW11 비트 31:1처럼 한 Feature에서만 예약인 비트는 검사하지 않는다. 다만 **저장하는 Set Features(SV=1)에서는 이 비트도 검사해 중단한다.** `[제품]` [set-features.md](set-features.md#예약된-비트)
  - Get Log Page의 LSP와 Log Specific Identifier, Identify의 CNTID와 NVMSETID, [UUID 선택](uuid-selection.md#지원)을 지원하지 않는 명령의 UUID Index, Security Send와 Security Receive의 NSSF
- **명령이 호스트에서 가져오는 데이터 구조 안의 예약된 비트.** 예: Host Behavior Support의 바이트 511:1, Namespace Management 생성의 데이터. 저장하는 Set Features의 데이터는 [예외이다](set-features.md#예약된-비트). RPMB처럼 데이터 내용의 검사를 따로 정한 문서가 있으면 그 문서의 규칙은 그대로 적용한다([rpmb.md](rpmb.md)).
- **MPTR.** 메타데이터를 전송하는 명령에서만 유효한 필드이다. [4.2] `[결정]`

뜻이 있는 필드에 담긴 [예약 값](#예약-값)은 이 예외와 관계없이 중단한다. 이번 명령에서 쓰이지 않아 무시하는 필드의 값은 따지지 않는다. `[결정]`

#### 예

| Admin 명령 | 결과 |
|---|---|
| Abort, CDW11=1h | Invalid Field in Command. Abort는 CDW10만 쓴다 |
| Identify, CDW10 비트 8=1 | Invalid Field in Command |
| Identify(CNS=01h), CNTID=5h | 정상 처리. CNTID는 무시한다 |
| Identify, 버퍼가 한 페이지 안에 있고 PRP2가 0h가 아님 | 정상 처리. PRP2는 무시한다 |
| WCE를 설정하는 Set Features(SV=0), CDW11=3h | 정상 처리. WCE=1로 설정하고 비트 1은 무시한다 |
| Host Behavior Support를 설정하는 Set Features, 데이터의 바이트 1이 0이 아님 | 정상 처리. 그 바이트는 무시하고 저장하지 않는다 |
| Host Behavior Support를 설정하는 Set Features, ACRE=2h | Invalid Field in Command. 예약 값이다 |

### I/O 명령의 예약된 비트

- 예약된 비트 때문에 상태, 결과, 완료 시점이 달라지면 안 된다. 오류 로그나 이벤트로도 알리지 않는다. `[결정]`
- `[결정]` Dataset Management의 범위 목록처럼 명령이 가져온 데이터 안의 예약된 비트도 무시한다. SGL 서술자의 검사는 [sgl.md](sgl.md)를 따른다.

### 예약 값

- 상태는 opcode이면 Invalid Command Opcode, 나머지는 따로 정하지 않은 한 Invalid Field in Command이다. [4.6.1.2.1] 명령이 가리키는 데이터 구조 안의 필드도 같다.
- I/O 명령에서 놓치기 쉬운 것은 다음과 같다. 성능 힌트일 뿐인 필드라도 예약 값이면 중단한다. [1.7.5]

| 필드 | 예약 값 |
|---|---|
| PSDT (데이터 전송이 없는 명령 포함) | 11b [4.2] |
| FUSE | 11b [4.2] |
| Read의 CDW13 Access Frequency (비트 3:0) | 9h~Fh [6.9] |
| Write의 CDW13 Access Frequency (비트 3:0) | 7h~Fh [6.15] |
| Reservation Register의 CPTPL, RREGA | 01b, 011b~111b [6.11] |
| Dataset Management의 Context Attributes AF (비트 3:0) | 6h~Fh [6.7.1] |

- `[결정]` I/O 명령에서 이 검사는 [검사 순서](command-common.md#검사-순서)의 11이다. FUSE는 3, PSDT는 9에서 검사한다.

## 레지스터

- 예약된 레지스터와 비트를 읽으면 0을 반환한다. PCI 구성 공간과 컨트롤러 레지스터에 모두 적용한다. [1.5, 3]
- 예약된 레지스터와 비트에 대한 쓰기는 검사하지 않고 무시한다. [1.7.5, 3] 같은 쓰기에 담긴 다른 필드는 정상적으로 반영한다. `[결정]`
- 레지스터 필드에 예약 값을 쓴 결과는 규격이 정하지 않는다. [1.7.5] CC와 CC.SHN처럼 우리가 정한 경우는 [controller-registers.md](controller-registers.md)와 [shutdown.md](shutdown.md)를 따른다.

## 컨트롤러가 반환하는 데이터

- CQE, Identify 데이터, 로그, Get Features 데이터의 예약된 비트, 바이트, 필드는 모두 0h로 채운다. [1.7.5] 버퍼에 남아 있던 내부 값이 나가면 안 된다.
- 규격의 이후 확장이 뜻을 정한 필드는 그 확장대로 쓸 수 있다. [1.7.5] `[결정]` 지금은 NVMe 1.4c에 없는 확장을 쓰지 않으므로 0h로 둔다.

## 호스트가 지키는 전제

- 호스트는 예약된 비트와 레지스터에 0h를 쓴다. [1.5]

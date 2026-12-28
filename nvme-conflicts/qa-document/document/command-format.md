# 명령 항목(Submission Queue Entry)의 공통 형식

모든 Admin 명령과 I/O 명령에 공통인 필드를 다룬다. 명령은 64바이트이다. [4.2] 데이터 포인터의 내용은 [prp.md](prp.md)와 [sgl.md](sgl.md), 검사 순서는 [data-pointer-check.md](data-pointer-check.md)에 있다.

우리 제품은 NVMe over PCIe이다. SGL만 쓰게 한 NVMe over Fabrics의 규칙은 해당하지 않는다. [4.2]

## 필드 배치

| 바이트 | 필드 [4.2] |
|---|---|
| 03:00 | Command Dword 0 (CDW0) |
| 07:04 | NSID |
| 15:08 | 예약. [reserved-fields.md](reserved-fields.md)를 따른다 |
| 23:16 | Metadata Pointer (MPTR) |
| 39:24 | Data Pointer (DPTR). PRP이면 31:24가 PRP1, 39:32가 PRP2. SGL이면 39:24가 SGL1 |
| 63:40 | CDW10~CDW15. 명령마다 다름 |

CDW0 [4.2]

| 비트 | 필드 | 규칙 |
|---|---|---|
| 31:16 | CID | Submission Queue 식별자와 합쳐 명령을 구별한다. 겹치면 [command-id-conflict.md](command-id-conflict.md)를 따른다 |
| 15:14 | PSDT | [아래](#psdt) |
| 13:10 | 예약 | [reserved-fields.md](reserved-fields.md)를 따른다 |
| 09:08 | FUSE | [compare-and-write.md](compare-and-write.md#형식-검사) |
| 07:00 | OPC | 예약 값이나 지원하지 않는 값이면 Invalid Command Opcode로 중단 [4.6.1.2.1] |

- 호스트는 CID로 FFFFh를 쓰지 않는 것이 권장된다. Error Information 로그가 이 값을 "특정 명령과 관계없음"으로 쓰기 때문이다. [4.2] `[결정]` 컨트롤러는 CID가 FFFFh라는 이유로 거절하지 않는다.

## PSDT

| 값 | 데이터(DPTR) | 메타데이터(MPTR) [4.2] |
|---|---|---|
| 00b | PRP | 연속된 물리 버퍼의 주소. dword 정렬 |
| 01b | SGL | 연속된 물리 버퍼의 주소 |
| 10b | SGL | SGL 서술자 하나만 담은 SGL 세그먼트의 주소. qword 정렬 |
| 11b | 예약 | |

- 모든 Admin 명령은 PRP를 쓴다. SGL을 쓰면 안 된다. [4.2] `[결정]` PSDT가 00b가 아닌 Admin 명령은 Invalid Field in Command로 중단한다.
- I/O 명령은 00b, 01b, 10b를 모두 지원한다. `[결정]` 11b이면 Invalid Field in Command로 중단한다.
- `[결정]` 데이터 전송이 없는 I/O 명령(Flush, Verify 등)에서는 DPTR와 MPTR를 검사하지 않는다. PSDT는 예약 값인 11b인지만 검사한다. 예약 값은 오류로 보고해야 하기 때문이다. [1.7.5]

## NSID를 쓰지 않는 명령

NSID를 쓰는 명령의 검사는 [command-common.md](command-common.md#nsid-검사)에 있다.

- NSID를 쓰지 않는 명령에서 호스트는 이 필드를 0h로 두어야 한다. [4.2] 1h~FFFFFFFFh이면 Invalid Field in Command로 중단한다. 규격의 권장이며 그대로 따른다. `[결정]`
- 해당하는 Admin 명령(지원하는 것만): Create/Delete I/O Submission Queue, Create/Delete I/O Completion Queue, Abort, Asynchronous Event Request, Firmware Commit, Firmware Image Download, Keep Alive, Virtualization Management, NVMe-MI Send, NVMe-MI Receive, Doorbell Buffer Config, Sanitize. [Figure 141, 142]
- Identify는 [CNS에 따라](identify.md#nsid-검사), Security Send와 Security Receive는 보안 프로토콜에 따라 NSID를 쓰는지가 달라진다. [Figure 141, 142] `[결정]` RPMB(SECP=EAh)와 SECP=00h는 NSID를 쓰지 않는 것으로 본다.

## 제조사 고유 명령

공장 진단 명령(D4h~D7h)을 실행할 수 있는 조건은 [factory-diagnostics.md](factory-diagnostics.md)에 있다.

- NDT(바이트 43:40)와 NDM(바이트 47:44)을 지원하면 각각 데이터와 메타데이터의 dword 수이다. 나머지 공통 필드는 위와 같다. [4.2]
- NSID를 쓰지 않으면 호스트는 0h로 둔다. 쓰는 명령에 invalid NSID가 오면 Invalid Namespace or Format으로 중단한다. FFFFFFFFh는 명령을 처리하는 컨트롤러에 연결된 모든 네임스페이스에 적용한다. 따로 정한 경우는 제외한다. [4.2]
- inactive NSID의 처리는 제조사가 정한다. [4.2] `[결정]` 다른 명령처럼 Invalid Field in Command로 중단한다.

## 메타데이터

- 메타데이터를 전송하는 방법은 두 가지이다. 이어 붙이면 각 블록의 데이터 바로 뒤에 그 블록의 메타데이터가 온다. [4.5, 8.2]

| 방법 | 위치 | FLBAS 비트 4 |
|---|---|---|
| 논리 블록 데이터에 이어 붙임 | DPTR이 가리키는 데이터 버퍼 | 1 |
| 따로 된 버퍼 | MPTR | 0 |

- 네임스페이스를 포맷할 때([Format NVM의 MSET](format-nvm.md#명령-필드), 또는 [만들 때의 FLBAS](namespace-management.md#생성)) 둘 중 **하나를 고르고**, 그 네임스페이스의 모든 명령에 그 방법만 쓴다. 명령마다 바꿀 수 없다. [8.2]
- **메타데이터를 두 곳에 나누어 전송하지 않는다.** 일부는 이어 붙이고 일부는 따로 보내는 것은 지원하지 않는다. [4.5, 5.15.2.1, 8.2]
- 따로 된 버퍼가 물리적으로 연속이어야 하는지는 PSDT에 따라 다르다. [4.2, 8.2]
  - 00b, 01b(MPTR이 버퍼의 주소): 연속이어야 한다. 컨트롤러는 MPTR부터 블록 수 × MS바이트를 한 덩어리로 전송한다. 메모리 페이지 경계를 넘어도 PRP List를 찾지 않는다. 연속인지는 컨트롤러가 알 수 없으므로 검사하지 않는다.
  - 10b(MPTR이 SGL 세그먼트의 주소): 연속이 아니어도 된다. 서술자 여러 개로 나뉜 버퍼를 [sgl.md](sgl.md)의 한도까지 받아들인다. 나뉘었다는 이유로 중단하지 않는다.
- 보호 정보로 포맷된 네임스페이스에서 PRACT=1인 Read와 Write는 메타데이터를 전송하지 않는다. 우리 제품의 메타데이터는 8바이트로 보호 정보뿐이기 때문이다. [8.3.1.1, 8.3.1.2] MPTR도 무시한다.
- 따로 된 버퍼로 받는 Read에서는 [데이터를 보낸 뒤에 메타데이터를 쓴다](read-verify.md#메타데이터를-따로-받는-read). `[제품]`
- 쓰기에서 메타데이터는 그 논리 블록과 함께 원자적으로 기록한다. [4.5] [atomicity.md](atomicity.md#정상-동작-중의-원자성) 참고.

### MPTR 검사

MPTR는 따로 된 버퍼로 메타데이터를 전송하는 명령에서만 유효하다. [4.2] 그 밖의 명령에서는 무시한다. `[결정]`

| PSDT | 정렬 | 어긋났을 때 |
|---|---|---|
| 00b | dword (비트 1:0 = 00b) | 호스트에서 메타데이터를 가져오는 명령은 Invalid Field in Command로 중단한다. 호스트로 보내는 명령은 비트 1:0을 00b로 보고 처리한다 `[결정]` |
| 01b | dword. SGLS 비트 17을 0으로 보고하기 때문이다 [5.15.2.2] | Invalid Field in Command로 중단 `[결정]` |
| 10b | qword (비트 2:0 = 000b) | Invalid Field in Command로 중단 `[결정]`. 엉뚱한 위치의 서술자를 읽지 않기 위해서다 |

- 규격은 00b와 10b에서 이 검사를 의무로 두지 않는다. 다만 오류를 보고하지 않는다면 해당 비트를 0으로 보고 동작해야 한다. [4.2]
- 00b를 방향에 따라 나눈 것은 [PRP1 규칙](prp.md#prp1의-맨-아래-비트가-0이-아닐-때)과 맞춘 것이다.
- PSDT=10b일 때 세그먼트의 서술자가 Data Block이면 그 하나가 메타데이터 전체를 나타낸다. [4.2] 나머지는 [sgl.md](sgl.md)를 따른다.

## 호스트가 지키는 전제

- PSDT가 00b나 01b이면 메타데이터 버퍼를 물리적으로 연속된 메모리에 둔다. (필수) [8.2]
- 데이터 전송이 있고 네임스페이스의 포맷이 메타데이터를 따로 된 버퍼에 두면, 메타데이터 영역의 시작 위치를 MPTR에 넣는다. (필수) [7.2.2]

# 부 컨트롤러

부 컨트롤러(secondary controller)는 주 컨트롤러(primary controller)에 딸려 가상 머신에 넘겨지는 컨트롤러이다. [8.5] 우리 제품에서는 SR-IOV의 Virtual Function이다. 보통 I/O 컨트롤러와 다르게 보고하고 동작하는 것만 적는다. 나머지는 I/O 컨트롤러와 같다. 자원 배정과 켜고 끄기는 [virtualization.md](virtualization.md)에, 가상 머신 사이의 쓰기 처리량은 [secondary-write-share.md](secondary-write-share.md)에 있다.

## 다르게 보고하는 값

| 필드 | 부 컨트롤러의 값 | 이유 |
|---|---|---|
| CAP.CMBS, CAP.PMRS | 0 `[결정]` | [CMB와 PMR을 두지 않는다](virtualization.md#vf의-레지스터) |
| CAP.NSSRS | 0 `[결정]` | [아래](#막는-다른-기능) |
| CMIC 비트 2 | 1 | Virtual Function이다 [5.15.2.2] |
| MDTS | 6h | [아래](#최대-전송-크기) `[제품]` |
| CTRATT 비트 7, ANACAP 비트 7 | 0 | Namespace Management를 지원하지 않으면 반드시 0이다 [5.15.2.2] |
| OACS 비트 1, 2, 3 | 0 | [아래](#지원하지-않는-명령) `[제품]` |
| OACS 비트 4, 7 | 0 | 비트 4는 [아래](#막는-다른-기능) `[결정]`. 비트 7은 주 컨트롤러만 지원한다 [5.22] |
| OACS 비트 5 | 0 `[결정]` | [Directive](directives.md#지원)를 지원하면 가상 머신 하나가 다른 가상 머신의 Streams까지 끌 수 있다 |
| EDSTT, DSTO | 0h | Device Self-test를 지원하지 않으면 예약이다 [5.15.2.2] |
| TNVMCAP, UNVMCAP | 0h `[결정]` | Namespace Management를 지원할 때만 필요하다. 다른 가상 머신이 쓰는 용량을 드러내지 않는다 |
| NPSS, APSTA | 0h `[결정]` | [아래](#막는-다른-기능) |
| HMPRE, HMMIN, HMMAXD | 0h `[결정]` | [HMB](host-memory-buffer.md)를 지원하지 않는다. FID 0Dh도 같다 |
| CTRATT 비트 1 | 0 `[결정]` | power state가 하나뿐이다. FID 11h도 지원하지 않는다 |
| HCTMA, MNTMT, MXTMT | 0h `[결정]` | 온도 관리는 드라이브 전체를 늦춘다. FID 10h도 지원하지 않는다 |

- `[결정]` FRMW, MTFA, FWUG, FNA는 주 컨트롤러와 같은 값이다. 다른 컨트롤러가 시킨 활성화와 포맷의 영향을 받기 때문이다. OACS 비트가 0이면 명령을 지원하지 않는다는 뜻이 이 필드보다 앞선다.
- [공급사 고유 필드](identify-vendor-fields.md)도 같은 값이다. `[결정]`

## 최대 전송 크기

`[제품]` 가상 머신 하나가 큰 전송으로 함께 쓰는 내부 버퍼를 오래 붙잡지 못하게 한다.

- 256 KiB이다. MDTS=6h(4 KiB × 2^6). 정확히 256 KiB는 허용하고, 넘으면 Invalid Field in Command로 중단한다. 세는 방법은 [data-pointer-check.md](data-pointer-check.md#전송과의-순서)와 같다.
- Get Log Page 같은 Admin 명령에도 적용한다. `[결정]`

## 지원하지 않는 명령

`[제품]` 가상 머신 하나가 펌웨어나 네임스페이스를 바꿔 옆 가상 머신에 영향을 주지 못하게 한다. 규격도 드라이브 전체에 영향을 주는 동작은 주 컨트롤러만 지원하기를 권장한다. [7.14, 8.5]

| 명령 | OACS |
|---|---|
| Format NVM `[제품]` | 비트 1 = 0 |
| Firmware Image Download, Firmware Commit `[제품]` | 비트 2 = 0 |
| Namespace Management, Namespace Attachment `[제품]` | 비트 3 = 0 |
| Device Self-test `[결정]` | 비트 4 = 0 |
| Directive Send, Directive Receive `[결정]` | 비트 5 = 0 |
| Virtualization Management [5.22] | 비트 7 = 0 |
| 공장 진단 명령(D4h~D7h) `[결정]` | |

- Invalid Command Opcode로 중단하고, [지원 명령 로그](commands-supported-log.md)의 CSUPP도 0으로 한다. `[결정]` 공장 진단 명령도 [막는 조건](factory-diagnostics.md#막는-조건)보다 이 검사가 먼저이다.
- `[제품]` Namespace Attachment도 뺀다. OACS 비트 3이 두 명령을 함께 뜻하고, 한쪽만 지원할 수 없다. [8.12] 부 컨트롤러에 네임스페이스를 연결하는 일은 다른 컨트롤러로 한다. 부 컨트롤러는 Controller List의 대상이 될 수 있다.
- Boot Partition을 바꾸는 Firmware Commit도 함께 막힌다.
- Namespace Management를 지원하지 않으므로 Identify CNS 00h에 NSID=FFFFFFFFh가 오면 [Invalid Namespace or Format으로 중단한다](identify.md#nsid-검사). [5.15.2.1]
- 다른 컨트롤러가 이 명령들을 실행해서 생기는 이벤트([네임스페이스 변경](namespace-change-notice.md), Firmware Activation Starting 등)는 부 컨트롤러도 보낸다. `[결정]`

## 막는 다른 기능

`[결정]` 같은 이유로 다음도 막는다.

| 대상 | 부 컨트롤러 |
|---|---|
| NVM Subsystem Reset | 지원하지 않는다. CAP.NSSRS=0이고 NSSR에 무엇을 써도 효과가 없다. CSTS.NSSRO는 0이다. 다른 곳에서 일어난 NVM Subsystem Reset에는 똑같이 리셋된다 |
| Device Self-test 로그(LID 06h) | 지원하지 않는다. 다른 컨트롤러가 하는 점검의 [영향](device-self-test-progress.md#명령-때문에-멈추기)은 그대로이다 |
| 전력 상태 변경 | power state 0 하나만 있는 것으로 보고한다. Power Management(FID 02h)는 I/O 컨트롤러의 필수 기능이므로 지원하되, PS=0h는 성공으로 완료하고 다른 값은 Invalid Field in Command로 중단한다. 어느 쪽도 드라이브의 실제 전력 상태를 바꾸지 않는다. descriptor는 주 컨트롤러의 0번과 같고 상대 성능 값은 모두 0이다. [자율 전원 상태 전환](autonomous-power-state.md)(FID 0Ch)은 지원하지 않는다 |

## Sanitize

`[제품]` 규격대로 부 컨트롤러도 [Sanitize](sanitize-command.md)를 지원하고 같은 SANICAP(80000006h)을 보고한다. Sanitize를 지원하면 모든 컨트롤러가 같은 종류를 지원해야 한다. [8.15]

- 따라서 부 컨트롤러로 온 Sanitize도 거절 조건에 걸리지 않으면 **드라이브 전체의 데이터를 지운다.** 부 컨트롤러라는 이유로 거절하지 않는다. 제품 담당자가 규격을 따르기로 정했다(2026-12-27).
- 부 컨트롤러를 넘기는 관리자는 이 점을 알아야 한다. 제품 문서에 적는다. `[결정]`

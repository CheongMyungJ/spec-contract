# Admin 명령 공통 규칙

명령 항목의 형식은 [command-format.md](command-format.md), 예약된 비트의 검사와 Admin 명령의 검사 순서는 [reserved-fields.md](reserved-fields.md#admin-명령의-예약된-비트), CQE의 형식은 [completion-entry.md](completion-entry.md)에 있다. sanitize 중에 허용하는 Admin 명령은 [sanitize-operation.md](sanitize-operation.md#진행-중과-실패-상태의-명령-제한)에 있다.

## 지원 보고

Identify Controller의 OACS(바이트 257:256) 가운데 이 문서들과 관련된 비트이다. [5.15.2.2] 나머지 비트는 실제 지원 여부대로 보고한다. 컨트롤러 종류마다 지원하는 명령, 로그, Feature는 [controller-types.md](controller-types.md)에 있다.

| 비트 | 기능 | 값 | 문서 |
|---|---|---|---|
| 0 | Security Send, Security Receive | 1. RPMB를 지원하므로 필수이다 | [security-commands.md](security-commands.md), [rpmb.md](rpmb.md) |
| 1 | Format NVM | 1 `[결정]` | [format-nvm.md](format-nvm.md). 진행률과 완료: [format-progress.md](format-progress.md) |
| 2 | Firmware Commit, Firmware Image Download | 1 `[결정]` | [firmware-update.md](firmware-update.md) |
| 3 | Namespace Management와 Namespace Attachment | 1 `[결정]` | [namespace-management.md](namespace-management.md), [namespace-attachment.md](namespace-attachment.md) |
| 4 | Device Self-test | 1 `[결정]` | [device-self-test.md](device-self-test.md) |
| 5 | Directive Send, Directive Receive | I/O 컨트롤러 1 `[제품]`, 관리 전용 컨트롤러 0 `[결정]` | [directives.md](directives.md#지원) |
| 7 | Virtualization Management | 주 컨트롤러 1 `[결정]`, 나머지 0 | [virtualization.md](virtualization.md) |
| 8 | Doorbell Buffer Config | I/O 컨트롤러 1 `[제품]`, 관리 전용 컨트롤러 0 | [doorbell-buffer-config.md](doorbell-buffer-config.md) |
| 9 | Get LBA Status | I/O 컨트롤러 1 `[결정]`, 관리 전용 컨트롤러 0 | [get-lba-status.md](get-lba-status.md) |

- [부 컨트롤러](secondary-controllers.md#지원하지-않는-명령)는 비트 1, 2, 3 `[제품]`과 비트 4, 7 `[결정]`을 0으로 보고하고 그 명령들을 지원하지 않는다. 비트 5도 [0이다](directives.md#지원). `[결정]`
- 나머지 Identify Controller 필드는 [identify-controller.md](identify-controller.md)에 있다.

## I/O 큐의 상태와 무관하게 처리하기

- Admin 명령의 처리는 I/O 큐의 상태에 영향을 받지 않는다. 예컨대 I/O Completion Queue가 꽉 찼어도 Delete I/O Submission Queue를 늦추거나 멈추지 않는다. 규격의 권장(should)이며 그대로 따른다. `[결정]` [5]
- 관련 규칙: [completion-queue-full.md](completion-queue-full.md#admin-completion-queue), [queue-reset.md](queue-reset.md#delete-io-submission-queue)
- 다음은 제품 규칙이나 규격의 다른 문장 때문에 I/O 명령을 기다리는 예외이다. 모두 이 명령만 늦어지고 다른 Admin 명령은 막지 않는다.

| 명령 | 기다리는 것 |
|---|---|
| Abort | [아직 가져오지 않은 대상](abort.md#대상을-아직-가져오지-않았을-때) `[제품]` |
| Namespace Attachment의 분리 | [이미 가져온 I/O](namespace-attachment.md#분리할-때-io-마치기) `[제품]` |
| Sanitize, 쓰기 보호로 바꾸는 Set Features | [sanitize-command.md](sanitize-command.md#시작-전에-io-기다리기), [write-protection-state.md](write-protection-state.md#먼저-가져온-쓰기) `[제품]` |
| Format NVM | [대상 네임스페이스의 남은 I/O](format-nvm.md#시작-전에-io-기다리기). 한도가 지나면 중단한다 `[제품]` |
| 원자성을 다시 켜는 Set Features(FID 0Ah) | [받아 둔 큰 쓰기](atomicity.md#원자성을-다시-켤-때-dn-1--0) `[제품]` |
| HMB를 끄는 Set Features(FID 0Dh) | 기다리지는 않지만, 회수가 길어지면 [새 쓰기를 붙들어 둔다](host-memory-buffer.md#회수가-길어질-때) `[제품]` |
| Streams를 끄는 Directive Send | [이미 받아 둔 스트림 쓰기](stream-lifecycle.md#streams를-끌-때) `[제품]` |
| Release Identifier인 Directive Send | [그 스트림의 쓰기와 캐시 기록](stream-lifecycle.md#release-identifier) `[제품]` |
| 부 컨트롤러를 Offline으로 내리는 Virtualization Management | [그 부 컨트롤러가 이미 가져온 쓰기](secondary-offline.md#이미-가져온-쓰기) `[제품]` |
| non-operational 상태로 바꾸는 Set Features(FID 02h) | [끝나지 않은 모든 I/O](power-states.md#non-operational-상태로-바꿀-때). 한도가 지나면 중단한다 `[제품]` |

I/O가 아닌 이유로 일부러 늦추는 Admin 명령은 다음과 같다. 역시 이 명령만 늦어진다.

| 명령 | 늦추는 이유 |
|---|---|
| I/O 컨트롤러의 Namespace Management, Namespace Attachment | [관리 전용 컨트롤러의 명령을 기다린다](controller-types.md#관리-명령이-겹칠-때) `[제품]` |
| Sanitize, 펌웨어 활성화, 그 그룹 네임스페이스의 Format NVM, 삭제, 연결, 분리 | [진행 중인 ANA 전이가 끝나기를 기다린다](ana-transition.md#다른-작업과-겹칠-때) `[결정]` |
| 저장하는 Set Features | [저장이 너무 잦다](set-features.md#저장이-잦을-때) `[제품]` |
| DTWIN으로 바꾸는 Set Features(FID 14h) | [NDWIN Time Minimum Low를 기다린다](predictable-latency.md#구간-바꾸기-fid-14h) `[결정]` |
| Security Receive | [먼저 온 Security Send를 기다린다](security-commands.md#처리-중인-security-send-기다리기). 한도가 지나면 중단한다 `[제품]` |
| Security Send | [먼저 온 Security Receive가 끝나기를 기다린다](security-commands.md#처리-중인-security-send-기다리기) `[결정]` |
| RPMB 인증 쓰기인 Security Send | [인증 실패가 거듭되면 3초 늦춘다](rpmb.md#인증-실패가-거듭될-때). [쓰는 중인 Boot Partition을 잠그는 요청](rpmb.md#쓰는-중인-boot-partition을-잠글-때)은 그 쓰기가 끝나기를 기다린다 `[제품]` |
| Boot Partition을 바꾸는 Firmware Commit(CA=110b) | [그 Boot Partition의 잠금 요청이 먼저 기다리고 있으면](rpmb.md#쓰는-중인-boot-partition을-잠글-때) 잠금이 정해지기를 기다린다 `[결정]` |

## 데이터 전송 방향

- 명령에 어떤 옵션이 지정되어도 데이터를 명시된 대로 전송하거나 전혀 전송하지 않는다. [5]
- 제조사 고유 명령을 포함한 모든 명령은 opcode 비트 1:0의 방향을 지킨다. [5] 값의 뜻은 [command-common.md](command-common.md#데이터-전송)의 표와 같다.
- opcode가 나타내는 방향과 반대로 전송하는 명령을 만들지 않는다. 예: Namespace Management(0Dh, 01b)는 생성이면 호스트에서 데이터를 받고, 삭제이면 전송하지 않는다.

## 조회 명령을 바로 처리하기

`[제품]` 포맷이나 sanitize를 하는 몇 분에서 몇 시간 동안 조회가 막히면 감시 도구가 장치가 고장 난 줄 알고 서버에서 떼어 낸다.

- 대상은 Identify, Get Features, Get Log Page이다.
- 오래 걸리는 작업이 진행 중이어도 이 명령들을 기다리게 하지 않는다. 가져온 때부터 CQE를 올릴 때까지 **20 ms** 안에 마친다. `[제품]`
- `[제품]` [새 텔레메트리 캡처를 요청한 Get Log Page](telemetry.md#호스트가-요청한-캡처)(LID 07h, LSP 비트 08=1)는 20 ms 한도에서 뺀다. 이 명령만 늦어지고, 캡처하는 동안 온 다른 조회 명령에는 20 ms를 그대로 적용한다. `[결정]`
- `[결정]` 오래 걸리는 작업은 Format NVM, Namespace Management의 생성과 삭제, Namespace Attachment, Firmware Commit의 저장, sanitize, device self-test, 텔레메트리 캡처, ATYPE=10h인 Get LBA Status, HMB 끄기, 쓰기 보호 전환이나 캐시 끄기처럼 기다림이나 매체 기록이 있는 Set Features, Streams를 끄거나 식별자를 해제하는 Directive Send, ACT=7h인 Virtualization Management, 제조사 고유 명령이다. 어느 컨트롤러가 시작했든 같다.
- `[결정]` 그 밖의 Admin 명령(Abort, Asynchronous Event Request, Keep Alive, I/O 큐 만들기와 지우기, 다른 Set Features 등)도 관계없는 작업이 끝나기를 기다리게 하지 않는다. 20 ms 한도는 적용하지 않는다.

이를 위한 조건 `[결정]`

- 오래 걸리는 명령은 CQE를 올리지 않은 채 뒤로 넘기고, Admin Submission Queue에서 다음 명령을 계속 가져온다.
- 오래 걸리는 명령이 여러 개 쌓여도 조회 명령을 가져와 처리할 자원을 항상 남긴다. 쌓인 명령은 차례를 기다린다.
- Admin 명령끼리 제출한 순서대로 완료할 의무는 없다. 끝나지 않은 명령의 결과를 앞서 보여 주지 않는다.

진행 중에 조회한 값 `[결정]`

| 진행 중인 작업 | 반환할 값 |
|---|---|
| Format NVM | [완료할 때까지](format-progress.md#0h로-바꾸는-때) 이전 포맷의 Identify Namespace 데이터. FPI의 [진행률](format-progress.md#진행률-fpi-바이트-32)은 갱신한다 |
| 네임스페이스 삭제 | [삭제를 확정](namespace-management.md#확정과-완료)하기 전에는 모두 있는 것으로, 확정한 뒤에는 모두 없는 것으로 |
| 네임스페이스 분리 | 분리를 적용하기 전에는 연결된 것으로 |
| Set Features | 적용하기 전에는 이전 값 |

20 ms에 넣지 않는 시간 `[결정]`

- Admin Completion Queue에 빈 자리가 없거나 Bus Master가 꺼져 있는 시간
- 호스트 메모리 접근의 타임아웃과 재시도
- [펌웨어를 활성화](firmware-update.md)하느라 CSTS.PP가 1인 시간

sanitize가 진행 중이거나 실패 상태이면 허용된 조회 명령에 적용한다. 허용되지 않는 로그의 중단도 같은 시간 안에 한다. `[결정]`

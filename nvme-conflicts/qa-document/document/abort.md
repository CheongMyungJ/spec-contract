# Abort 명령

[5.1] Abort는 best effort 명령이다. 결합 명령에 대한 Abort는 [compare-and-write.md](compare-and-write.md#abort-명령으로-중단하기)에, CID가 겹친 명령에 대한 Abort는 [command-id-conflict.md](command-id-conflict.md#다른-규칙과의-관계)에 더 있다.

이 문서에서 "대상"은 CDW10이 가리키는 명령이다. 비트 31:16이 CID, 비트 15:00이 SQID이다. "가져온"은 Submission Queue에서 컨트롤러로 읽어 온 것이다.

## 결과 알리기

| 결과 | 대상의 CQE | Abort의 CQE Dword 0 비트 0 [5.1.1] |
|---|---|---|
| 중단함 | Command Abort Requested. **Abort의 CQE보다 먼저** 올린다 | 0 |
| 어떤 이유로든 중단하지 못함 | 원래대로 처리하고 원래 상태로 완료 | 1 |

- 중단하지 못했더라도 Abort 자체의 상태는 Successful Completion이다. `[결정]` 존재하지 않는 큐나 이미 끝난 명령을 지정했을 때도 같다. 한도를 넘은 Abort만 예외이다([아래](#동시에-처리하는-abort의-수)).
- `[결정]` Dword 0의 비트 31:01은 0h로 둔다.
- `[결정]` 대상이 쓰는 Completion Queue에 빈 자리가 없으면 중단하지 않고 비트 0을 1로 하여 완료한다. 대상의 CQE를 먼저 올려야 하는데 자리가 나기를 기다리면 Admin 명령이 [I/O 큐의 상태에 묶이기](admin-commands.md#io-큐의-상태와-무관하게-처리하기) 때문이다. 자리를 확보한 뒤 중단한다.
- `[결정]` 중단한 명령은 CQE를 올리기 전에 호스트 메모리 접근을 모두 멈춘다. 그 뒤에는 호스트 메모리, 매체, 캐시, 설정을 바꾸지 않는다. 호스트가 CQE를 보고 버퍼를 거둬 갈 수 있다.

## 대상의 상태에 따른 처리

| 대상의 상태 | 처리 |
|---|---|
| 가져왔고 아직 시작하지 않음 | 중단한다 `[결정]` |
| 처리 중 | [아래 표](#이미-처리-중인-명령) |
| 이미 끝났거나 그런 명령이 없음 | 바로 비트 0을 1로 하여 완료 [5.1.1] |
| 가져온 명령 중에는 없고, 그 Submission Queue에 아직 가져오지 않은 명령이 있음 | [기다린다](#대상을-아직-가져오지-않았을-때) `[제품]` |

### 이미 처리 중인 명령

중단하지 않을 때는 대상이 끝나기를 기다리지 않고 Abort를 바로 완료한다. `[결정]`

| 명령 | 처리 |
|---|---|
| Write, 호스트 데이터를 받기 시작함 | **중단하지 않고 끝까지 처리한다.** Abort는 비트 0을 1로 하여 완료한다 `[제품]` |
| Write, 아직 받기 시작하지 않음 | 중단한다 `[결정]` |
| Read, Verify, 결합하지 않은 Compare | 중단한다 `[결정]` |
| Write Zeroes, Write Uncorrectable, Dataset Management(AD=1) | 매체, 캐시, 할당 상태를 바꾸기 시작했으면 중단하지 않고, 아니면 중단한다 `[결정]` |
| Flush | 모아 둔 것은 중단하고, 캐시 기록을 시작한 것은 중단하지 않는다 `[결정]` |
| Asynchronous Event Request | 중단한다 `[결정]` |
| 대상을 기다리는 Abort | 기다림을 그만두고 중단한다 `[결정]` |
| 시작을 기다리는 Sanitize, Format NVM, 쓰기 보호 변경 | [sanitize-command.md](sanitize-command.md#기다리는-동안-상황이-바뀌면), [format-nvm.md](format-nvm.md#기다리거나-포맷하는-동안-생기는-일), [write-protection-state.md](write-protection-state.md#전환-중에-생기는-일)를 따른다 |
| Security Send를 [기다리는 Security Receive](security-commands.md#처리-중인-security-send-기다리기), [스캔 중인 Get LBA Status](get-lba-status.md#스캔-중에-생기는-일) | 중단한다 `[결정]` |
| RPMB 인증 쓰기로 [3초 지연](rpmb.md#인증-실패가-거듭될-때)이나 [Boot Partition 쓰기의 완료](rpmb.md#쓰는-중인-boot-partition을-잠글-때)를 기다리는 Security Send | 중단하고 아무것도 바꾸지 않는다 `[결정]` |
| 차례나 [먼저 보낸 쓰기](reservation-write-wait.md#기다리는-동안-생기는-일)를 기다리는 예약 명령 | 등록과 예약을 바꾸기 전이면 중단하고 아무것도 바꾸지 않는다 `[결정]`. [상태를 바꾼 Preempt](reservation-commands.md#기다리는-동안-생기는-일)는 중단하지 않는다 |
| [Streams 끄기와 Release Identifier](stream-lifecycle.md) | 끄거나 닫기 전이면 중단한다 `[결정]` |
| 부 컨트롤러를 [Offline으로 내리는 Virtualization Management](secondary-offline.md#기다리는-동안-생기는-일) | 가져오기를 멈췄으면 중단하지 않는다 `[결정]` |
| 그 밖의 Admin 명령 | 비휘발성 상태를 바꾸기 시작했으면 중단하지 않고, 아니면 중단하고 아무것도 바꾸지 않는다 `[결정]` |

### 데이터를 받기 시작한 Write

`[제품]` 쓰다 말면 호스트가 어느 블록까지 바뀌었는지 알 방법이 없다.

- `[결정]` "받기 시작했다"는 데이터나 메타데이터를 가져오는 첫 읽기 요청을 보냈다는 뜻이다. 데이터가 CMB나 PMR에 있으면 첫 바이트를 읽은 때이다. PRP List나 SGL만 읽은 상태는 받기 시작한 것이 아니다.
- 처리하는 동안 난 오류는 평소대로 알린다. 데이터를 읽는 요청이 타임아웃되면 Abort가 왔더라도 [정해진 재시도](host-memory-read.md#명령-데이터-읽기의-타임아웃)를 모두 한다. `[결정]`
- 이 규칙은 Abort 명령과 [Preempt and Abort](reservation-commands.md#중단과-완료)에만 적용한다. 큐 삭제, 리셋, 셧다운, sanitize, 네임스페이스 분리로 중단할 때는 각 문서를 따른다. `[결정]`

## 대상을 아직 가져오지 않았을 때

`[제품]` 바로 끝내 버리면 호스트가 버퍼를 거둬 간 뒤에 그 명령이 실행되는 사고가 난다.

- 대상을 찾지 못했고 지정한 Submission Queue에 제출되었지만 가져오지 않은 명령이 있으면, Abort를 완료하지 않고 기다린다.
- `[결정]` 가져오기 전에는 CID를 알 수 없으므로, Abort를 처리하기 시작한 시점의 Tail까지 가져온 명령을 차례로 확인한다. 그 뒤에 제출된 명령은 대상으로 보지 않는다. Abort 뒤에 같은 CID로 새로 낸 명령을 잘못 중단하지 않기 위해서다.

| 먼저 일어난 일 | 처리 |
|---|---|
| 대상을 가져옴 | 실행하지 않고 중단한다. 비트 0은 0 |
| 그 시점의 Tail까지 모두 가져왔는데 대상이 없음 | 바로 비트 0을 1로 하여 완료 `[결정]` |
| **50 ms**가 지남 `[제품]` | 비트 0을 1로 하여 완료. 나중에 대상을 가져오면 정상으로 실행한다 |
| 그 Submission Queue가 삭제됨 | 비트 0을 1로 하여 완료. 가져오지 않은 명령은 실행되지 않는다 `[결정]` |
| Controller Level Reset, 셧다운에서 명령 버리기 | Abort도 없어진다 `[결정]` |

시간이 지나 비트 0이 1로 완료되면 호스트는 대상이 아직 실행될 수 있는 것으로 보아야 한다. 버퍼를 거둬 가려면 대상의 CQE를 기다리거나 큐를 지운다.

나머지 규칙 `[결정]`

- 시간은 Abort를 처리하기 시작한 때부터 잰다. Bus Master가 꺼져 있는 시간은 빼고 잰다.
- 기다리는 동안 다른 Admin 명령과 I/O 명령의 처리를 막지 않는다. 대상을 빨리 찾으려고 중재 순서나 가져오는 순서를 바꾸지 않는다.
- 새로 가져온 명령이 대상이면 sanitize 제한만 먼저 검사하고, 다른 검사 없이 중단한다. sanitize 제한에 걸리면 그 상태로 완료하고 Abort의 비트 0은 1로 한다.
- 대상의 Completion Queue에 빈 자리가 없으면 [결과 알리기](#결과-알리기)의 규칙대로 중단하지 않는다.
- [잘못된 Doorbell 값으로 멈춘 큐](invalid-doorbell.md#submission-queue-멈추기)는 더 가져오지 않으므로 기다리지 않는다. 바로 비트 0을 1로 하여 완료한다.
- [Completion Queue가 꽉 차서](completion-queue-full.md#명령-가져오기-멈추기) 멈춘 큐나 sanitize 시작을 기다리느라 가져오기를 멈춘 큐는 다시 가져올 수 있으므로 기다린다.
- SQID가 0h(Admin Submission Queue)이면 기다리지 않는다. 먼저 제출된 Admin 명령은 이미 가져왔다.

| 상황 (SQ 1의 Tail=20, 0~11번을 가져옴) | 결과 |
|---|---|
| Abort 대상이 15번. 30 ms 뒤 15번을 가져옴 | 15번을 Command Abort Requested로 완료한 다음 Abort를 비트 0=0으로 완료 |
| 대상 CID가 이미 끝난 명령의 것 | 19번까지 가져온 뒤 비트 0=1로 완료 |
| CQ가 꽉 차서 50 ms 동안 가져오지 못함 | 50 ms에 비트 0=1로 완료 |
| SQ 1의 Tail=12 (모두 가져옴), 대상 없음 | 바로 비트 0=1로 완료 |

## 동시에 처리하는 Abort의 수

- `[결정]` Identify Controller의 ACL(바이트 258, 0's based)을 03h로 보고한다. 컨트롤러마다 네 개이며 규격의 권장 최솟값이다. [5.15.2.2] 대상을 기다리는 Abort도 센다.
- `[결정]` 한도를 넘은 Abort는 Abort Command Limit Exceeded(SCT 1h, SC 03h)로 바로 완료한다. 대상은 중단하지 않고 Dword 0의 비트 0은 1로 한다. DNR은 0으로 둔다. [5.1]

## 호스트가 지키는 전제 (권장)

- 끝나지 않은 Abort의 수가 ACL이 나타내는 수를 넘지 않게 한다. [5.1]
- 많은 명령을 중단하려면 [I/O Submission Queue를 지우고 다시 만든다](queue-reset.md). [5.1]

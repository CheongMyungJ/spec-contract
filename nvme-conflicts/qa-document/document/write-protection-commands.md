# 네임스페이스 쓰기 보호: 명령 처리와 오류 로그

쓰기 보호된 네임스페이스에 대한 명령을 어떻게 처리하는지 다룬다. 상태의 종류와 전환은 [write-protection-state.md](write-protection-state.md)에 있다. 세 보호 상태 모두 똑같이 처리한다.

## 허용하는 명령

보호된 네임스페이스의 NSID를 지정해도 정상 처리한다. 단, "제한 있음"인 명령은 지정한 동작이 그 네임스페이스의 매체를 바꾸려 하면 실패시킨다. [8.19.1.1, Figure 494]

| 구분 | 제한 없음 | 제한 있음 |
|---|---|---|
| Admin | Device Self-test, Get Features, Get Log Page, Identify, Namespace Attachment | Directive Send, Directive Receive(아래 참고), Security Receive, Security Send, Set Features, 제조사 고유 명령 |
| I/O | Compare, Read, Verify, Reservation Register, Reservation Report, Reservation Acquire, Reservation Release | Dataset Management, 제조사 고유 명령, Flush(아래 참고) |

- Flush는 아무 일도 하지 않고 성공으로 완료한다. 캐시는 보호로 전환할 때 이미 매체에 기록했다. NSID=FFFFFFFFh인 Flush는 [flush.md](flush.md#nsid--ffffffffh)를 따른다. [8.19.1.1]
- stream resource를 할당하려는 Directive Receive(Streams의 [Allocate Resources](streams.md#allocate-resources))는 Namespace is Write Protected로 중단한다. 나머지 Directive Receive는 정상 처리한다. [5.9.1, 8.19.1.1] Directive Send의 동작은 매체의 내용을 바꾸지 않으므로 모두 정상 처리한다. 보호될 때 스트림을 모두 해제했으므로 기록할 캐시도 없다. `[결정]`
- Dataset Management는 AD=1이면 중단하고 AD=0이면 정상 처리한다. [6.7.2]
- `[결정]` "제한 있음"인 명령을 실패시킬 때의 상태는 모두 Namespace is Write Protected이다. 규격은 실패시키라고만 하고 상태를 정하지 않는다.

## 중단하는 명령

위 표에 없는 명령이 다음 중 하나에 해당하면 Namespace is Write Protected로 중단한다. [8.19.1.1]

| 조건 | 예 |
|---|---|
| a) 보호된 네임스페이스의 NSID를 지정함 | Write, Write Zeroes, Write Uncorrectable, Format NVM, Namespace Management의 삭제 |
| b) 지정한 네임스페이스는 보호되지 않았지만, 실행하면 보호된 다른 네임스페이스가 바뀜 | FNA에 따라 모든 네임스페이스에 적용되는 Format NVM |
| c) NSID를 지정하지 않지만, 실행하면 보호된 네임스페이스가 바뀜 | Sanitize |

- 중단한 명령은 아무 네임스페이스도 바꾸지 않는다. NSID=FFFFFFFFh인 Format NVM이나 삭제도, 대상 가운데 보호된 네임스페이스가 하나라도 있으면 전체를 중단한다.
- a)는 매체를 바꾸는지 따지지 않는다. 따라서 [Get LBA Status](get-lba-status.md#검사-순서)도 중단한다.
- Namespace Management의 생성은 보호된 네임스페이스를 바꾸지 않으므로 정상 처리한다.
- Sanitize의 다른 거절 이유와의 순서는 [sanitize-command.md](sanitize-command.md#거절-조건과-순서)를 따른다.
- `[결정]` 다른 호스트의 [예약](reservation.md#예약의-종류와-접근-제한) 때문에도 막히는 명령이면 Reservation Conflict로 중단한다. 예약을 먼저 검사한다.
- 쓰기 보호 때문에 중단할 때 Attempted Write to Read Only Range를 반환하지 않는다. [6.7.2] 그 상태는 [매체 문제로 막은 쓰기](media-write-block.md#막힌-동안의-명령)에만 쓴다.
- `[결정]` I/O 명령에서는 sanitize 제한과 NSID를 먼저, 그다음 [복구 중인지](power-loss-recovery.md#복구-중의-io-명령)를 검사하고, 그다음 쓰기 보호를 검사한다. 데이터 포인터, LBA 범위, 용량, 보호 정보 검사보다 앞선다. 전체 순서는 [command-common.md](command-common.md#검사-순서)에 있다.

### Compare and Write 결합 명령

Compare는 정상 처리하고 Write는 중단하므로 결과는 다음과 같다. [4.12, 8.19.1.1]

| 비교 결과 | Compare 상태 | Write 상태 |
|---|---|---|
| 일치 | 성공 | Namespace is Write Protected |
| 불일치 | Compare Failure | Command Aborted due to Failed Fused Command |
| 다른 오류 | 해당 오류 | Command Aborted due to Failed Fused Command |

크기나 경계를 넘은 결합 명령은 [compare-and-write.md](compare-and-write.md#compare-and-write-결합-명령)에 따라 먼저 중단한다.

## Error Information 로그 제한

`[제품]` 보호된 줄 모르고 쓰기를 되풀이하는 호스트 때문에 매체 오류 기록이 Error Information 로그(LID 01h)에서 밀려나지 않게 한다.

- 네임스페이스가 보호된 뒤 첫 번째 중단과, 그 뒤로 256번째마다의 중단만 항목을 남긴다. 즉 1, 257, 513, …번째이다. 나머지는 남기지 않는다. 시간은 따지지 않는다.
- 보호를 풀었다가 다시 걸면 다시 첫 번째부터 센다. Write Protect Until Power Cycle이 전원을 껐다 켜서 풀린 경우도 같다. `[결정]` 보호를 풀지 않고 다른 보호 상태로 바꾸면(예: Write Protect에서 Permanent Write Protect로) 이어서 센다.
- 리셋이 일어나도 첫 번째로 되돌리지 않고 이어서 센다. 리셋으로 로그가 비워졌더라도 마찬가지다.
- `[결정]` 보호가 유지된 채 전원을 껐다 켠 경우에도 이어서 센다. 이를 위해 횟수를 비휘발성으로 저장한다. 갑자기 전원이 끊긴 경우에 한해, 마지막으로 항목을 남긴 때의 횟수부터 이어서 세어도 된다. 어느 경우든 첫 번째로 되돌리지는 않는다.
- `[결정]` 네임스페이스마다 하나의 횟수를 쓰고 모든 컨트롤러의 중단을 합쳐서 센다. 항목은 해당 번째 명령을 중단한 컨트롤러의 로그에 남긴다.
- `[결정]` 세는 대상은 이 상태로 중단된 모든 I/O 명령이다. Write, Write Zeroes, Write Uncorrectable, Dataset Management(AD=1), 결합 명령의 Write를 종류 구분 없이 합쳐서 센다. Format NVM, Sanitize 같은 Admin 명령은 드물기 때문에 세지 않고 매번 남긴다.
- 항목을 남기지 않는 명령은 CQE의 More(M) 비트를 0으로 둔다. Error Count와 SMART / Health Information 로그의 Number of Error Information Log Entries도 늘리지 않는다.
- 로그를 생략해도 명령의 상태는 언제나 Namespace is Write Protected이다.
- 다른 상태로 끝난 명령에는 이 제한을 적용하지 않는다.

예:

| 상황 | 로그 |
|---|---|
| 보호된 뒤 1번째 중단 | 남김 |
| 2~256번째 중단 | 남기지 않음 |
| 257번째 중단 | 남김 |
| 300번째 중단 뒤 리셋, 그다음 중단(301번째) | 남기지 않음 |
| 보호를 풀었다가 다시 건 뒤 첫 중단 | 남김 |

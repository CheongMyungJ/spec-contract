# Endurance Group Information 로그 (LID 09h)

Endurance Group 하나의 수명과 상태를 담는다. [5.14.1.9] 512바이트이다. Endurance Group을 지원하므로 이 로그를 지원해야 한다. [8.17] 그룹의 구성은 [nvm-sets.md](nvm-sets.md)에 있다.

- 대상 그룹은 Get Log Page의 CDW11 비트 31:16(Log Specific Identifier)으로 지정한다. 0h이면 Invalid Field in Command로 중단한다. [8.17] `[결정]` 없는 식별자도 똑같이 중단한다.
- 우리 제품은 Endurance Group이 [하나](nvm-sets.md#지원-범위와-구성)이다. 아래 규칙은 그룹이나 NVM Set이 여러 개인 구성에도 그대로 적용한다.

## 형식

[Figure 208] 모든 값은 그룹 전체의 것이며 어느 컨트롤러로 읽어도 같다. `[결정]`

| 바이트 | 필드 | 값 |
|---|---|---|
| 00 | Critical Warning | [아래](#critical-warning) |
| 02:01 | 예약 | 0h |
| 03 | Available Spare | 그룹의 남은 여유 용량의 백분율(0~100) |
| 04 | Available Spare Threshold | 0Ah(10%) `[결정]`. [SMART 로그](smart-log.md)와 같다 |
| 05 | Percentage Used | [아래](#percentage-used) |
| 31:06 | 예약 | 0h |
| 47:32 | Endurance Estimate | write amplification이 1일 때 그룹의 수명 동안 쓸 수 있는 총 바이트. 설계값 `[결정]` |
| 63:48 | Data Units Read | 그룹에서 읽은 바이트. 내부 작업의 읽기는 넣지 않는다 |
| 79:64 | Data Units Written | 그룹에 쓴 바이트. 내부 작업의 쓰기는 넣지 않는다 |
| 95:80 | Media Units Written | 그룹에 쓴 바이트. 호스트 쓰기와 garbage collection 같은 내부 쓰기를 **모두** 넣는다 |
| 111:96 | Host Read Commands | NVM subsystem의 모든 컨트롤러가 완료한 Compare, Read, **Verify** 명령의 수 |
| 127:112 | Host Write Commands | NVM subsystem의 모든 컨트롤러가 완료한 Write 명령의 수 |
| 143:128 | Media and Data Integrity Errors | 그룹에서 되살리지 못한 데이터 무결성 오류의 수. `[결정]` 세는 방법은 [SMART 로그](smart-log.md#media-and-data-integrity-errors)와 같다. Write Uncorrectable로 표시된 블록은 세지 않는다 |
| 159:144 | Number of Error Information Log Entries | 그룹에 관한 Error Information 항목의 누적 수 |
| 511:160 | 예약 | 0h |

- 바이트 95:32의 네 필드는 **10억 바이트 단위로 올림**한 값이다. 1~1,000,000,000바이트는 1이다. 512바이트 × 1,000 단위인 SMART 로그의 값과 다르다. 0h는 "보고하지 않는다"는 뜻이다. `[결정]` 네 필드를 모두 보고한다. 아직 읽거나 쓴 것이 없을 때만 0h이다.
- `[결정]` 어떤 명령의 데이터를 세는지는 [SMART 로그의 표](smart-log.md#data-units-read와-data-units-written)와 같다. 내부에는 올림하지 않은 값을 누적한다.
- Host Read Commands에는 SMART 로그와 달리 Verify를 넣는다. [Figure 208]
- `[결정]` 누적값은 SMART 로그의 누적값처럼 전원 차단, 리셋, 펌웨어 갱신, Format NVM, Sanitize로 지우지 않는다.

## Critical Warning

현재 상태를 나타내며 저장하지 않는다. 원인이 없어지면 0으로 돌린다. [5.14.1.9] 비트 3은 [매체 문제로 막은 쓰기](media-write-block.md#푸는-조건)가 풀릴 때까지 1이다. `[제품]`

| 비트 | 1로 하는 조건 |
|---|---|
| 0 | 그룹의 Available Spare가 Available Spare Threshold보다 작음 |
| 2 | 심각한 매체 오류나 내부 오류로 그룹의 신뢰성이 떨어짐 |
| 3 | 그룹의 모든 네임스페이스가 쓰기 보호 상태의 변경이 아닌 이유로 읽기 전용이 됨. [media-write-block.md](media-write-block.md) |
| 1, 7:4 | 예약. 0 |

- 그룹의 모든 네임스페이스에 [쓰기 보호](write-protection-state.md#상태가-바뀌었을-때의-보고)를 걸어서 읽기 전용이 된 것이면 **비트 3을 1로 하지 않는다.** [5.14.1.9]
- 매체가 읽기 전용이 되었으면 네임스페이스가 하나도 없어도 비트 3을 1로 한다. `[결정]`
- **NVM subsystem의 모든 Endurance Group에서 어떤 비트가 1이면** SMART / Health Information 로그의 [Critical Warning](smart-log.md#critical-warning)에서 같은 번호의 비트를 1로 한다. [5.14.1.9] 그룹이 하나이면 그 그룹의 비트가 1일 때이다.
- 하나라도 1이면 SMART / Health Information 로그의 [Endurance Group Critical Warning Summary](smart-log.md#endurance-group-critical-warning-summary)에서 같은 번호의 비트를 1로 한다. [5.14.1.2]
- `[결정]` 세 곳의 값은 함께 바꾼다. 한 곳에만 먼저 보이면 안 된다.
- 비트 0과 3은 [장애 표시등](fault-indicator.md)도 바꾼다. `[제품]`
- 비트 0이 1인 동안 그룹의 [유지 관리 쓰기를 아주 조금으로 묶는다](low-spare-maintenance.md). `[제품]`

## Percentage Used

그룹이 이미 쓴 수명의 백분율이다. 100을 넘을 수 있다. [5.14.1.9]

- `[제품]` 그룹에 NVM Set이 둘 이상이면 **Set마다 구한 값 가운데 가장 큰 값**을 보고한다. 평균을 내지 않는다. 평균을 내면 쓰기가 몰린 Set이 먼저 수명을 다해 가는 것을 호스트가 알 수 없다.
- `[결정]` Set의 값은 실제 사용량과 제조사가 예상한 NVM 수명으로 추정한다. 소수점 아래는 올림한다.
- **254보다 큰 값은 255로 보고한다.** [5.14.1.9] 가장 큰 값을 고른 뒤 적용한다. `[결정]`
- 컨트롤러가 sleep 상태가 아닐 때 전원 인가 시간 1시간마다 한 번 갱신한다. [5.14.1.9] `[결정]` 때는 [SMART 로그의 Percentage Used](smart-log.md#percentage-used)와 같고, 두 값을 함께 갱신한다.

| Set마다의 값 | 보고할 값 |
|---|---|
| 하나뿐이고 37 | 37 |
| 12, 85, 40 | 85 |
| 90, 260 | 255 |

## 이벤트

- 비트 0, 2, 3은 SMART / Health 이벤트로 알리고, 호스트가 [통지를 켰으면](#경고-통지-켜기-fid-18h) [Endurance Group Event Aggregate 로그](#endurance-group-event-aggregate-로그-lid-0fh)에도 그룹을 넣는다. 둘은 따로 움직인다. `[결정]`
- Critical Warning 비트가 1이 되면 Persistent Event Log에 [Endurance Group Critical Warning Condition(07h)](persistent-event-hardware-error.md#형식)을 남긴다. [5.14.1.13.1.5]

## 경고 통지 켜기 (FID 18h)

Endurance Group Event Configuration이다. [5.21.1.24, 8.17.1] `[결정]` 모든 컨트롤러가 이 Feature, 로그 0Fh, 이벤트를 지원하고 OAES 비트 14를 1로 보고한다. 예전에는 지원하지 않는다고 정했으나 [제품 규칙](#켤-때-이미-떠-있는-경고)이 생겨 바꿨다.

| CDW11 비트 | 필드 | 뜻 |
|---|---|---|
| 31:24 | 예약 | [무시한다](set-features.md#예약된-비트) |
| 23:16 | Endurance Group Critical Warnings | [Critical Warning](#critical-warning)과 같은 번호의 비트. 1이면 그 경고가 1이 될 때 로그 0Fh에 항목을 넣고, 0이면 넣지 않는다 |
| 15:00 | ENDGID | 대상 그룹 |

- **그룹 로그의 Critical Warning에서 예약인 비트(1, 7:4, 즉 CDW11 비트 17과 23:20)가 1이면 Invalid Field in Command로 중단한다.** `[제품]` ENDGID와 관계없다. 0h여도 중단한다. SV와도 관계없다.
- **0h가 아닌 없는 그룹이면 Set Features와 Get Features를 모두 Invalid Field in Command로 중단한다.**
- `[제품]` **ENDGID=0h를 없는 그룹으로 보고 중단하지 않는다.** 0h는 특정 그룹을 가리키는 값이 아니다. 규격이 이 값에서 경고 비트를 쓰지 않는다고 따로 정했으므로 [Figure 319], 0h를 중단하는 기본 규칙 [8.17]의 예외이다. `[결정]` 예약된 비트가 모두 0이면 Set Features는 아무것도 바꾸지 않고 성공으로 완료하고, Get Features는 0h를 반환한다.

| Set Features의 CDW11 | 결과 |
|---|---|
| 00010000h (ENDGID=0h, 비트 16) | 성공. 바뀌는 것 없음 |
| 00020000h (ENDGID=0h, 예약인 비트 17) | Invalid Field in Command |
| 00010002h (없는 그룹 2h) | Invalid Field in Command |

- Get Features는 CDW11의 ENDGID로 그룹을 고르고, 같은 형식으로 CQE Dword 0에 반환한다. 비트 23:16은 무시한다.
- `[결정]` 설정은 컨트롤러와 그룹의 짝마다 따로 있다. 기본값은 모두 0이고, 저장할 수 없으며 Controller Level Reset 뒤 기본값으로 돌아간다.

### 켤 때 이미 떠 있는 경고

`[제품]` 리셋 뒤에 설정을 다시 켠 호스트가 그 전에 생긴 경고를 놓치면 안 된다. 켠 경고가 이미 떠 있으면 **Set Features의 CQE를 올린 뒤 곧바로 로그 0Fh에 그 그룹이 보이게 한다.**

- `[결정]` 호스트가 그 CQE를 본 뒤 보낸 로그 0Fh 읽기에는 반드시 보여야 한다. CQE보다 먼저 보이게 하지 않는다.
- `[결정]` 비트가 0에서 1로 바뀔 때만 해당한다. 이미 켜 둔 비트를 다시 켜는 것으로는 항목이 생기지 않는다.
- 아래의 이벤트 조건이 맞으면 비동기 이벤트도 생긴다. [5.21.1.24]

## Endurance Group Event Aggregate 로그 (LID 0Fh)

켜 둔 경고가 생긴 그룹의 목록이다. [5.14.1.15, Figure 240]

| 바이트 | 내용 |
|---|---|
| 07:00 | 항목의 수. 없으면 0h |
| 08부터 2바이트씩 | 켜 둔 이벤트가 대기 중인 Endurance Group의 식별자 |

- **항목은 Endurance Group Identifier의 오름차순으로 둔다.** 이벤트가 생긴 순서가 아니다. 예: 2, 1, 7에 대기 중이면 1, 2, 7 순이다. 그룹 하나에 경고가 여럿이어도 항목은 하나이다. `[결정]`
- `[결정]` 크기는 8 + 2 × ENDGIDMAX바이트(지금은 10바이트)이며 쓰지 않는 항목은 0h이다. **로그 끝을 넘어 읽으면 0h를 반환한다.** [5.14.1.15] LPO 자체가 크기보다 크면 Invalid Field in Command로 중단한다. [5.14]
- 항목은 그 그룹의 로그 09h를 RAE=0으로 읽어 성공으로 완료되면 뺀다. 로그 0Fh를 읽어서는 빼지 않는다. 그룹의 Critical Warning이 모두 0이 되어도 뺀다. [8.17.1]
- `[결정]` 뺀 뒤 경고가 그대로 이어지는 것만으로는 다시 넣지 않는다. 경고 비트가 다시 0에서 1이 되거나 통지를 다시 켤 때 넣는다. 통지를 끄면 켜 둔 경고가 하나도 남지 않은 항목을 뺀다.
- `[결정]` 대기 중인 항목은 컨트롤러마다 따로 관리한다. 한 호스트가 로그 09h를 읽었다고 다른 호스트가 경고를 놓치면 안 된다. 로그의 범위는 NVM subsystem이지만 켜 둔 이벤트가 컨트롤러마다 다르기 때문이다.

### Endurance Group Event Aggregate Log Page Change 이벤트

Notice(010b), Information 06h, Log Page Identifier 0Fh이다. [Figure 149]

- FID 0Bh의 비트 14가 1일 때 새 항목이 들어가면 생긴다. [8.17.1] `[결정]` 비트 14를 켤 때 이미 항목이 있어도 생긴다.
- 로그 0Fh를 RAE=0으로 읽으면 해소한다.

예: 비트 0(spare)이 이미 1이고 컨트롤러가 리셋되었다. 호스트가 FID 0Bh의 비트 14를 켠 뒤 CDW11=00010001h로 FID 18h를 보냄 → 성공으로 완료하고, 바로 로그 0Fh에 그룹 1h를 넣고 이벤트를 만든다. 호스트가 로그 09h를 RAE=0으로 읽으면 항목이 빠진다.

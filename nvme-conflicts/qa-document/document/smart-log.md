# SMART / Health Information 로그 (LID 02h)

장치의 상태와 누적 사용량을 담는다. [5.14.1.2] 512바이트이다. NSID는 0h나 FFFFFFFFh만 받고, 둘의 결과는 같다. 다른 값이면 Invalid Field in Command로 [중단한다](get-log-page.md#검사-순서).

온도를 재고 고르는 방법은 [temperature-reporting.md](temperature-reporting.md)에 있다.

## 형식

[Figure 198] "범위"가 "전체"인 값은 어느 컨트롤러로 읽어도 같고, "컨트롤러"인 값은 컨트롤러마다 따로 센다. `[결정]`

| 바이트 | 필드 | 범위 | 값 |
|---|---|---|---|
| 00 | Critical Warning | [아래](#critical-warning) | |
| 02:01 | Composite Temperature | 전체 | Kelvin. [종합 온도](temperature-reporting.md) |
| 03 | Available Spare | 전체 | 남은 여유 용량의 백분율(0~100) |
| 04 | Available Spare Threshold | 전체 | 0Ah(10%) `[결정]` |
| 05 | Percentage Used | 전체 | [아래](#percentage-used) |
| 06 | Endurance Group Critical Warning Summary | 전체 | [아래](#endurance-group-critical-warning-summary) |
| 31:07 | 예약 | | 0h |
| 47:32 | Data Units Read | 컨트롤러 | [아래](#data-units-read와-data-units-written) |
| 63:48 | Data Units Written | 컨트롤러 | 위와 같음 |
| 79:64 | Host Read Commands | 컨트롤러 | 완료한 Read와 Compare 명령의 수. Verify는 넣지 않는다 |
| 95:80 | Host Write Commands | 컨트롤러 | 완료한 Write 명령의 수. Write Zeroes와 Write Uncorrectable은 넣지 않는다 |
| 111:96 | Controller Busy Time | 컨트롤러 | I/O 명령을 하나라도 처리하던 시간(분). Tail Doorbell로 제출된 때부터 CQE를 올린 때까지이며, 겹친 시간은 한 번만 센다 |
| 127:112 | Power Cycles | 전체 | 전원 주기의 수 |
| 143:128 | Power On Hours | 전체 | 전원이 들어온 시간. `[결정]` non-operational power state에 있던 시간도 넣는다 |
| 159:144 | Unsafe Shutdowns | 컨트롤러 | [셧다운 알림을 받지 못하고](shutdown.md) 전원이 끊긴 수 |
| 175:160 | Media and Data Integrity Errors | 전체 | 되살리지 못한 데이터 무결성 오류(정정할 수 없는 ECC, CRC, LBA 태그 불일치)의 수. [아래](#media-and-data-integrity-errors) |
| 191:176 | Number of Error Information Log Entries | 컨트롤러 | 지금까지 만든 [Error Information 항목](error-information-log.md)의 수. 로그를 지워도 줄지 않는다 |
| 195:192 | Warning Composite Temperature Time | 전체 | 종합 온도가 WCTEMP 이상 CCTEMP 미만인 채 동작한 시간(분). WCTEMP나 CCTEMP가 0h이면 0h |
| 199:196 | Critical Composite Temperature Time | 전체 | 종합 온도가 CCTEMP 이상인 채 동작한 시간(분). CCTEMP가 0h이면 0h |
| 215:200 | Temperature Sensor 1~8 | 전체 | 2바이트씩, Kelvin. 없는 센서는 0h |
| 219:216 | Thermal Management Temperature 1 Transition Count | 컨트롤러 | [아래](#호스트-제어-온도-관리의-횟수와-시간) |
| 223:220 | Thermal Management Temperature 2 Transition Count | 컨트롤러 | 위와 같음 |
| 227:224 | Total Time For Thermal Management Temperature 1 | 컨트롤러 | 위와 같음. 초 단위 |
| 231:228 | Total Time For Thermal Management Temperature 2 | 컨트롤러 | 위와 같음. 초 단위 |
| 511:232 | 예약 | | 0h |

- Critical Warning, 온도, Available Spare처럼 지금 상태를 나타내는 필드가 아닌 누적값은 전원을 껐다 켜도 유지한다. [5.14.1.2] 리셋, 펌웨어 갱신, Format NVM, Sanitize로도 지우지 않는다. `[결정]`
- `[결정]` 갑자기 전원이 끊겨도 호스트가 이미 읽은 값보다 작은 값으로 돌아가지 않는다.
- WCTEMP와 CCTEMP는 0h가 아닌 [값](identify-controller.md#admin-명령과-관리-기능-바이트-511256)을 보고한다. [5.15.2.2]

## Critical Warning

현재 상태를 나타내며 저장하지 않는다. [5.14.1.2] 원인이 없어지면 0으로 돌린다. 비트 3의 원인인 [쓰기 막기](media-write-block.md#푸는-조건)는 저장되며, 여유 용량이 회복되어도 풀리기 전에는 1이다. 비트가 바뀔 때의 이벤트는 [async-event-request.md](async-event-request.md#이벤트가-생기는-때)를 따른다.

| 비트 | 1로 하는 조건 |
|---|---|
| 0 | Available Spare가 Available Spare Threshold보다 작음 |
| 1 | 종합 온도나 센서 온도 하나가 이 컨트롤러에 설정된 위쪽 [문턱값](temperature-threshold.md) 이상이거나 아래쪽 문턱값 이하 [5.21.1.4] |
| 2 | 심각한 매체 오류나 내부 오류로 신뢰성이 떨어짐. [복구에 실패한 경우](power-loss-recovery.md#복구하지-못한-부분이-있을-때)와 [DRAM 고장](device-self-test-vendor.md#고장을-찾았을-때)을 포함한다 |
| 3 | 모든 매체가 읽기 전용이 됨. [쓰기 보호 때문인 것은 넣지 않는다](write-protection-state.md#상태가-바뀌었을-때의-보고) |
| 4 | [전원 차단 보호 회로](power-loss-protection.md#경고-표시)를 쓸 수 없음 |
| 5 | [PMR](pmr-registers.md)이 읽기 전용이거나 믿을 수 없음 |
| 7:6 | 예약. 0 |

- 모든 Endurance Group의 [Critical Warning](endurance-group-log.md#critical-warning)에서 어떤 비트가 1이면 여기서도 같은 번호의 비트를 1로 한다. [5.14.1.9] `[결정]` Endurance Group이 하나이므로 비트 0, 2, 3은 그 그룹의 비트가 1이면 항상 1이다. 비트 2는 그룹에 속하지 않는 원인으로도 1이 될 수 있다.
- 비트 0, 2, 3, 4에 관한 상태는 [장애 표시등](fault-indicator.md)으로도 알린다. `[제품]`

비트 1은 컨트롤러마다, 나머지는 모든 컨트롤러에 똑같이 적용한다. `[결정]` 비트 5는 PMR이 있는 컨트롤러에서만 쓴다.

## Percentage Used

- 실제 사용량과 제조사가 예상한 NVM 수명으로 추정한, 이미 쓴 수명의 백분율이다. 100을 넘을 수 있다. **254보다 크면 255로 보고한다.** [5.14.1.2]
- `[결정]` NVM Set이 여러 개이면 드라이브 전체에서 가장 많이 닳은 Set의 값으로 한다. [Endurance Group의 Percentage Used](endurance-group-log.md#percentage-used) 가운데 가장 큰 값과 같다. 이 로그만 보는 호스트도 먼저 닳는 Set을 알 수 있어야 한다.
- 전원 인가 시간 1시간마다 한 번 갱신한다. [5.14.1.2] `[결정]` Power On Hours가 늘 때 갱신한다. 컨트롤러가 sleep 상태(non-operational power state)이면 갱신하지 않고, 벗어난 직후에 한 번 갱신한다.

## Endurance Group Critical Warning Summary

- Endurance Group 중 하나라도 Critical Warning의 어떤 비트가 1이면 같은 번호의 비트를 1로 한다. [5.14.1.2] 우리 제품은 Endurance Group이 [하나](nvm-sets.md)이므로 [LID 09h](endurance-group-log.md#critical-warning)의 Critical Warning 비트 0, 2, 3과 같다. 비트 1과 7:4는 예약이며 0이다.
- 두 로그의 값은 함께 바꾼다. 하나에만 먼저 보이면 안 된다. `[결정]`

## Data Units Read와 Data Units Written

- 512바이트 단위로 센 양을 1,000으로 나누어 **올림**한 값이다. 1~1,000단위는 1, 2,001~3,000단위는 3이다. [5.14.1.2]
- LBA 크기가 512바이트가 아니면 512바이트 단위로 바꾸어 센다. [5.14.1.2] 예: 4,096바이트 블록 하나는 8단위이다.
- 메타데이터는 넣지 않는다. [5.14.1.2]
- `[결정]` 내부에는 올림하지 않은 512바이트 단위의 수를 누적하고 보고할 때만 올림한다. 명령마다 올림하면 값이 부풀려진다.

| 명령 | Data Units Read | Data Units Written |
|---|---|---|
| Read, Compare | 넣음 | - |
| Verify | 넣음. 읽거나 무결성을 확인한 데이터 전부 [6.14] | - |
| Write | - | 넣음 |
| Write Uncorrectable, Write Zeroes | - | **넣지 않음** |
| 컨트롤러가 스스로 한 읽기와 쓰기([주기 점검](permanent-protection-scan.md), 백그라운드 복구, 미리 읽기 등) `[결정]` | 넣지 않음 | 넣지 않음 |

- `[결정]` 오류로 끝난 명령도 실제로 읽거나 확인하거나 쓴 블록은 센다. 처리하기 전에 중단된 명령은 세지 않는다.
- `[결정]` 할당 해제된 블록을 읽은 것과 SGL의 Bit Bucket으로 버린 것도 Read로 읽은 것으로 센다.
- `[결정]` Host Read Commands와 Host Write Commands는 오류로 끝난 명령도 센다. CQE를 올리지 않은 명령은 세지 않는다.

## Media and Data Integrity Errors

- `[제품]` **[Write Uncorrectable](write-uncorrectable.md)로 표시된 블록 때문에 읽기가 실패한 것은 세지 않는다.** 호스트가 일부러 표시한 것이므로, 멀쩡한 장치가 교체 대상으로 분류되면 안 된다. 규격은 넣어도 되고 안 넣어도 된다고 한다. [5.14.1.2] 대신 [Error Information 항목](error-information-log.md#항목을-만드는-때)을 남긴다.
- `[결정]` Read, Verify, Compare에 똑같이 적용한다.
- `[결정]` 명령 수가 아니라 오류를 찾은 블록마다 1씩 센다. 한 명령에 표시된 블록과 실제로 읽지 못한 블록이 함께 있으면 실제로 읽지 못한 블록만 센다.
- `[결정]` 전원 차단이나 셧다운에서 [잃은 것으로 표시된 블록](read-verify.md#매체-오류와-dnr)은 장치가 데이터를 잃은 것이므로 이 예외에 넣지 않는다.

## 호스트 제어 온도 관리의 횟수와 시간

바이트 231:216의 네 필드이다. [5.14.1.2, 8.4.5]

- 종합 온도가 Thermal Management Temperature 1이나 2를 넘어, 온도를 낮추려고 전력을 줄이거나 제조사 고유 동작을 시작한 횟수와 그 상태에 있던 시간이다.
- **FFFFFFFFh에 이르면 0으로 돌아가지 않고 그 값에 머문다.** 네 필드 모두 같다. [5.14.1.2]
- 이 기능을 지원하지 않으면(Identify Controller의 HCTMA 비트 0이 0) 네 필드 모두 0h이다. `[결정]` 관리 전용 컨트롤러와 부 컨트롤러가 해당한다. 나머지는 [지원한다](thermal-management.md). `[제품]`
- 호스트가 켠 이 기능과 관계없는 보호 동작은 세지 않는다. `[결정]`

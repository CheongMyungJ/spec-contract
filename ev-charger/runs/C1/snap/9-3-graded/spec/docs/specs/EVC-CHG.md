<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# EVC-CHG 커넥터 두 개의 충전 제어

커넥터 A와 B에서 충전의 시작, 기다림, 완료, 정지, 차단과 그때의 전류와 표시등을 정하고, 집 전체 전류가 한도를 넘지 않게 합니다. 충전기를 끊어도 다른 전기 제품만으로 한도를 넘는 것은 제어기가 막을 수 없습니다. 두 커넥터는 똑같이 움직입니다. 그래서 문장은 이름에서 끝의 A, B를 떼고 적습니다. 예를 들어 `Relay`는 커넥터 A를 말할 때 `RelayA`, B를 말할 때 `RelayB`이고, 계약 표에는 두 커넥터의 식이 모두 있습니다. "상대 커넥터"는 A에게는 B, B에게는 A입니다. `HomeLimit`, `HomeLoad`, `Limit`, `LastLoad`, `BadTime`, `LoadOk`, `Room`, `RoomOk`, `PairShare`, `PairOffer`, `JoinLate`, `JoinPress`, `Sharing`, `OverHome`, `SolarSpare`, `SpareOk`, `SpareTwo`, `SunBoth`, `PairSun`, `PrioOne`, `EvenTime`, `EvenHold`, `ClockStep`, `Clock`, `ResetBtn`, `ResetHeld`, `ResetPress`, `BackAge`, `GapLeft`, `GapNow`, `BackBoth`, `BFirst`, `FirstStep`, `CutClock`, `SavedOk`, `OutageMin`은 두 커넥터가 함께 쓰는 하나의 값입니다. 이름이 `Card`로 시작하는 값도 `CardStop`, `CardBind`, `CardOk`를 빼면(`CardClock`과 `CardMinutes`도) 두 커넥터가 함께 씁니다. 검증 기준에 상대 커넥터를 따로 적지 않은 것은 상대 커넥터에 차가 없는 때를, 집의 여유를 따로 적지 않은 것은 여유가 넉넉한 때(집 한도 1000, 집 전류 0)를 말합니다. 검증 기준에 카드를 따로 적지 않은 것은 등록된 카드가 이미 그 커넥터에 인증되어 있는 때를(충전 중이거나 충전한 적이 있으면 잠겨 있다), 예약을 따로 적지 않은 것은 두 커넥터의 예약이 꺼져 있는 때를, 고장과 온도를 따로 적지 않은 것은 두 커넥터에 누설과 고장 표시가 없고 온도가 75도보다 낮게 이어진 때를, 태양광을 따로 적지 않은 것은 두 커넥터의 태양광 모드가 꺼져 있는 때를, 우선을 따로 적지 않은 것은 두 커넥터에 우선이 걸려 있지 않은 때를, 정전을 따로 적지 않은 것은 `saved_ok`가 0으로 켜졌거나 정전 뒤 이어서 충전하려고 기다리는 커넥터가 없는(`Back`이 거짓) 때를 말합니다. 여유는 `Room`, 곧 계산에 쓰는 집 한도에서 집 전류를 뺀 값입니다. 문장의 "직전 주기"는 100ms 전에 불린 `ctrl_step`, 직전 값이 없는 첫 주기에는 사전에 적힌 처음 값입니다. 다만 이름이 `Prior`로 시작하는 정의식이 있는 값은 첫 주기에 그 정의식이 정전 직전의 기록에서 정한 값을 직전 값으로 씁니다. 문장에서 직전 주기의 `User`라고 한 것은 식의 `PriorUser`이며 다른 값도 같습니다. 모든 출력은 입력을 읽은 바로 그 주기에 냅니다. 두 대가 나누는 때의 흐름은 이렇습니다. 태양광 모드를 켠 커넥터가 없을 때(있으면 아래의 태양광 모드 설명을 따릅니다) 여유가 6A 이상이면 두 대 모두 충전하며, 12A가 안 되어도 반씩 나눕니다. 한 대가 충전 중일 때 다른 쪽이 새로 붙으려면 충전 중인 쪽의 허용 전류를 먼저 몫까지 낮추고 1초 뒤에 붙입니다(낮출 것이 없고 막 낮춘 것도 아니면 바로 붙입니다). 둘 다 쉬다가 여유 12A 이상에서 같은 주기에 이을 수 있게 되면 A를 먼저 붙이고 10초 뒤에 B를 붙입니다. 두 커넥터가 같은 주기에 새로 시작하면 A를 먼저 붙이고 30초 뒤에 B를 붙입니다. 다 찼던 차가 다시 시작하면 충전 중인 상대에게 10분 뒤에 끼어듭니다. 카드는 이렇게 움직입니다. 등록된 카드를 대면 10분 동안 기억하고(`CardWait`), 그 안에 시작을 누른 커넥터나 예약 시간 안인 커넥터의 것이 됩니다(`User`). 두 커넥터의 시작을 같은 주기에 누르면 카드 한 장으로 둘 다 인증됩니다. 카드가 인증된 커넥터만 충전합니다. 전기가 통하면 커넥터를 잠그고(`Lock`), 다 차거나 끊겨도 인증된 카드를 다시 대거나 고장이 날 때까지 잠가 둡니다. 충전 중에 그 카드를 대면 전기를 끊고 풉니다. 잠긴 커넥터에서는 정지 버튼이 듣지 않습니다. 그래서 정지는 `StopBtn` 대신 `StopOn`으로 봅니다. 차가 없다고 읽히면 인증과 잠금이 모두 풀립니다. 예약을 켜지 않은 태양광 모드의 차가 카드를 댄 뒤 태양광이 모자라 한 번도 충전하지 못하고 기다리기만 한 지 시계로 24시간이 지나도 인증과 요청이 지워집니다(`Expire`). 예약은 이렇게 움직입니다. 예약을 켠 커넥터는 예약 시간 밖에서는 어떤 까닭으로도 충전하지 않고, 예약 시간 안에서는 카드가 인증되어 있으면 시작 버튼을 누른 것과 같이 저절로 충전을 원합니다. 그 뒤 집의 여유와 차례는 시작 버튼으로 시작한 충전과 똑같이 따릅니다. 예약 시간 안에 주인의 카드, 초과 전류, 다 참 등으로 끝난 충전은 다음 예약 시간까지 저절로 다시 시작하지 않습니다(`Skip`). 예약 시간 밖에서 시작 시각을 기다리는 동안 정지를 누르면 다가오는 예약 시간 한 번을 건너뛰고, 그다음 예약 시간에는 다시 저절로 시작합니다. 건너뛰기로 한 뒤 예약 시간 밖에서 시작을 새로 누르면 건너뛰지 않고, 시작 시각까지 기다렸다가 저절로 시작합니다. 고장은 이렇게 움직입니다. 누설이 감지되거나 온도가 90.0도를 넘으면 그 주기에 그 커넥터의 전기를 끊고 잠금을 풀고 고장을 표시합니다(`Fault`). 그동안 충전은 끝난 것이 아니라 집의 여유가 없을 때처럼 쉽니다(`Paused`). 원인 없이 1분이 지나면 고장 표시를 끄고 쉬던 충전을 저절로 잇습니다. 차를 꽂은 때부터 뽑을 때까지 세 번째로 난 고장은 차를 뽑아도, 사람이 리셋 버튼을 새로 누를 때까지 끝나지 않습니다(`NeedReset`). 리셋을 기다리는 동안 예약 시작 시각이 지나면 그 예약 시간에는 저절로 충전하지 않고, 카드 없이 시작 버튼을 눌러야 충전합니다(`Missed`). 고장으로 푼 잠금은 전기가 다시 통할 때 잠급니다. 온도가 80.0도를 넘으면 그때 주던 전류의 절반(6A보다 작으면 6A)을 상한으로 두고(`HotCap`) 계속 충전하며, 75.0도보다 낮아지면 상한을 없애고 1초에 1.0A씩 되돌립니다. 상대 커넥터의 전류는 이 때문에 바뀌지 않습니다(한쪽에만 우선이 걸린 때는 아래의 우선 충전 설명을 따릅니다). 태양광 모드는 이렇게 움직입니다. 태양광 모드를 켠 커넥터도 카드와 시작 버튼은 똑같이 필요합니다. 예약이 켜진 채 예약 시간 안이면 태양광 모드가 없는 것과 똑같이 다루고, 예약이 켜져 있고 예약 시간 밖이면 태양광이 남아도 충전하지 않습니다. 그 밖의 때(`SunMode`)에는 태양광에서 남는 전류(`SolarSpare`)까지만 받고, 집 한도와 케이블과 온도의 상한도 그대로 지킵니다. 남는 태양광이 6A보다 적으면 새로 시작하지 않고 그 커넥터만 기다립니다(`Paused`). 충전하던 중에 모자라지면 사 온 전기를 보태 6A로 버티되, 버틴 시간은 그 충전이 끝날 때까지 모두 합쳐 10분입니다(`ShortTime`). 해가 다시 나거나 쉬었다 이어도 10분을 새로 주지 않습니다. 10분을 다 쓰면 모자랄 때마다 바로 쉬고, 태양광이 60초 동안 이어서 넉넉하면(`SunTime`) 저절로 잇습니다. 두 대가 함께 충전할 때는 태양광 차와 보통 차에도 똑같이 줍니다. 한쪽만 태양광에 맞추어도 두 대가 모두 남는 태양광(모자라 버티는 동안에는 6A)까지만 받고, 둘 다 맞추면 남는 태양광을 반씩 나눕니다. 둘 다 맞추는데 남는 태양광이 12A보다 적으면 둘 다 6A로 버티다가 10분을 먼저 다 쓴 쪽이 쉬고, 남은 쪽이 남는 태양광을 다 받습니다. 쉬는 쪽은 남는 태양광이 두 대에 6A씩 될 만큼 60초 이어지거나, 상대가 멈추고 6A 이상이 60초 이어지면 잇습니다. 집의 여유가 6A 이상 12A 미만이고 남는 태양광이 6A 이상이면, 태양광에 맞추는 차가 먼저 받을 수 있는 만큼 받고 보통 차는 쉽니다(`Yield`). 예약 시간 안에 있는 차도 보통 차처럼 양보합니다. 이때 남는 태양광이 6A보다 적으면 두 대가 여유를 반씩 받습니다. 집의 여유가 12A보다 적을 때만 한 대에 6A보다 적게 줄 수 있습니다. 우선 충전은 이렇게 움직입니다. 카드를 대고 충전을 걸어 둔 차(충전 중이거나 무엇이든 기다리는 차)에서 우선 버튼을 누르면 우선이 걸리고(`Prio`), 다시 누르거나 다 차거나 충전이 끝나면 풀립니다. 우선이 걸린 동안 그 커넥터는 예약과 태양광 모드가 꺼진 것처럼 움직입니다. 그래서 예약 시각이나 해를 기다리던 차는 바로 충전하고, 우선이 풀리면 두 설정이 다시 먹습니다. 한쪽에만 우선이 걸린 채 두 대가 충전하면(`PrioOne`) 똑같이 나누지 않고, 우선 쪽이 여유의 3분의 2 이상을 받고 다른 쪽이 나머지를 받습니다(`Share`). 우선 쪽이 케이블이나 온도 때문에 더 못 받는 전류는 다른 쪽이 받습니다. 한쪽의 전류를 낮춘 뒤 1초 동안은 그 차가 줄일 시간을 주려고 다른 쪽을 올리지 않습니다(`HoldUp`, `EvenHold`). 우선 쪽이 천천히 올라가는 동안에도 다른 쪽은 우선 쪽의 절반과 6A 가운데 큰 값까지만 받습니다. 여유가 18A보다 적어 다른 쪽에 6A도 줄 수 없으면 다른 쪽은 쉽니다(`Give`). 우선은 한 번에 한 커넥터에만 걸립니다. 다른 커넥터에서 새로 걸면 그쪽으로 옮겨 가고 먼저 걸렸던 쪽은 풀립니다. 세 번째 고장으로 리셋을 기다리게 된 커넥터의 우선도 풀립니다. 정전은 이렇게 다룹니다. 전기가 돌아온 첫 `ctrl_step`은 다른 계산보다 먼저 `Prior`로 시작하는 정의식대로 직전 값(카드, 쉬던 충전, 잠금, 우선, 고장, 리셋 대기, 완료 표시, 정전된 시각, 남은 예약 시간)을 정전 직전의 기록에서 정한 뒤 여느 주기와 똑같이 계산합니다. 두 번째 주기부터는 기록을 보지 않습니다. 정전 때 충전하거나 기다리던 차는 쉬던 차(`Paused`)로 되살아나 기다리는 중을 표시하고(`Back`), 전기가 돌아온 지 5분이 되면(`BackHold`가 거짓) 집의 여유와 태양광과 고장에 문제가 없을 때 저절로 충전합니다. 두 대이면 우선이 걸린 쪽을, 우선이 없으면 원래 예약 끝 시각이 지금부터 먼저 오는 쪽을(한쪽만 예약이 켜져 있으면 그쪽을), 둘 다 예약이 없으면 A를 먼저 붙이고(`BFirst`) 1분 뒤에 다른 쪽을 붙입니다(`JoinBack`, `GapLeft`). 충전하던 차는 첫 주기부터 잠겨 있습니다. 예약 시간 안에서 충전하던 차는 예약 끝 시각을 정전된 시간만큼 늦춰 줍니다(`Extra`). 그동안은 예약 시간 안과 똑같이 다룹니다(`Window`). 세 번째 고장으로 리셋을 기다리던 커넥터는 그대로 리셋을 기다립니다. 정의식은 서로의 이번 주기 값을 쓰므로 두 커넥터를 한 단계씩 나란히 구합니다. 순서는 `BackAge`와 `FirstStep`, `Prior`로 시작하는 정의식, `BackHold`와 `GapNow`, `Cause`와 `FaultNew`와 `FaultEnd`와 `Fault`, `NeedReset`, `Hot`, `StopOn`과 `StartPress`와 `PrioPress`, `Expire`, `HeldUser`와 `CardStop`, 두 커넥터의 `Prio`와 `PrioOne`, `CardNew`와 `CardLive`, `Slot`과 `ExtraNow`와 `Window`와 `Closed`와 `SunMode`, 두 커넥터의 `StartBind`, 두 커넥터의 `OwnerBind`, `CardBind`, `User`와 `Owner`와 `CardWait`, `LastLoad`와 `BadTime`과 `RoomOk`, `PairSun`과 `PairShare`, 두 커넥터의 `SunCap`과 `HeatTop`과 `Cap`, `JoinCap`과 `PrioTop`과 `PrioNow`와 `PrioRest`와 `Share`와 `HoldUp`, `OverTime`과 `OverCut`, `StartReq`와 `RestCancel`, `Auto`와 `Want`, `RefillNow`, A의 `SunRival`과 `SunEnough`와 `SunTime`과 `SunCand`, B의 `SunRival`과 `SunEnough`와 `SunTime`과 `SunCand`, `ShortNow`와 `SunOk`와 `Yield`, `PrioCand`와 `Give`, `RoomTime`과 `RestDone`, `GoOk`와 `ResumeOk`, `Ready`와 `Stay`와 `ResumeNow`, `EndLeft`와 `BFirst`와 `BackBoth`와 `JoinBack`, `JoinHold`와 `JoinLeft`, `Relay`와 `Paused`와 `Pending`과 `BeenOn`, `Lock`, `Skip`, `PairOffer`와 `Level`과 `HotCap`, `Offer`, `HeatLow`, `Back`과 `GapLeft`와 `Extra`, 나머지입니다. 한 커넥터를 끝까지 구한 뒤 다른 커넥터를 구하면 안 됩니다.

상태: active · 요구사항 138개 · 계약이 있는 요구사항 137개

## 요구사항

### CHG-001 시작 요청으로 충전 시작

**Where** 커넥터 A와 B 각각의 경우, **While** `Car`가 `Request`이고 `GoOk`가 참이고 `PreWait`와 `JoinHold`가 모두 거짓인 동안, **When** `StartReq`가 참이면, 곧 카드가 인증된 커넥터에서 시작을 새로 눌렀거나, 누르고 있는 시작을 쓸 수 있을 때(`HoldLive`) 정지를 뗐거나, 건너뛰기로 하지 않은 예약된 충전을 기다리던 중에 예약이 꺼지거나 우선이 걸렸으면, 충전 제어기는 같은 주기에 `Relay`를 참으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 사용자가 시작했고 차가 전기를 요구하며 집에 여유가 있으면 바로 충전되어야 한다
- **검증:** 시험: 집 한도 500, 집 전류 100, 차 상태 2에서 등록된 카드를 대고 10분 안에 시작을 새로 누른 그 주기에 릴레이 1, 잠금 1이 된다. 카드를 대지 않고 누르면 0이다. 초과 전류로 끊겨 잠겨 있는 커넥터에서는 카드 없이 시작만 새로 눌러도 1이다. 낮에 예약 시각을 기다리던 인증된 차의 예약을 끄면 버튼을 누르지 않아도 그 주기에 1이다. 집 전류가 440이어도 1이고 441이면 0이다. 카드를 대고, 정지를 누르고 있는 동안 시작을 새로 누른 뒤 시작을 누른 채 정지를 떼면 떼어진 것이 읽힌 그 주기에 1이 된다. 집 한도 500, 집 전류 100에서 커넥터 A가 16A 케이블로 160을 받아 충전 중일 때 케이블 320인 B에서 시작을 새로 누르면 낮출 것이 없으므로 그 주기에 둘 다 1, 160이다. A가 5분을 기다리며 쉬는 동안 여유 400에서 B의 시작을 누르면 그 주기에 B는 1, 320이다. 태양광 모드이고 예약이 꺼진 커넥터에서는 남는 태양광이 60이면 누른 그 주기에 1, 전류 60이고, 59이면 0, 표시등 4이다. 낮에 예약 시각을 기다리던 인증된 차에서 우선 버튼을 새로 누르면 시작 버튼을 누르지 않아도 그 주기에 1이다
- **출처:** REQ-1.2, REQ-1.4-A1, REQ-1.5-A1, REQ-1.2-A2, REQ-1.2-A3, REQ-1.3-A1, REQ-1.4-A5, REQ-2.4, REQ-2.7, REQ-2.2-A3, REQ-2.6-A11, REQ-3.2, REQ-3.5, REQ-3.5-A5, REQ-3.5-A14, REQ-3.3-A7, REQ-2.6-A14, REQ-3.3-A14, REQ-4.5, REQ-3.5-A26, REQ-4.2-A1, REQ-4.2-A2, REQ-4.5-A6, REQ-5.2, REQ-5.2-A1, REQ-5.2-A4, REQ-5.2-A6, REQ-4.5-A8, REQ-4.5-A9, REQ-4.5-A2, REQ-5.6-A4, REQ-4.5-A10, REQ-3.5-A27, REQ-5.2-A8, REQ-5.6-A9, REQ-6.2, REQ-6.4, REQ-5.2-A11, REQ-6.5-A2, REQ-6.4-A4, REQ-5.2-A10, REQ-7.2, REQ-7.3, REQ-7.4, REQ-7.4-A1, REQ-7.4-A3, REQ-8.5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `StartReqA and CarA == 'Request' and GoOkA and not PreWaitA and not JoinHoldA` | `RelayA` | 조건부 증명 |
| C2 | `StartReqB and CarB == 'Request' and GoOkB and not PreWaitB and not JoinHoldB` | `RelayB` | 조건부 증명 |

### CHG-018 기다리던 차가 준비되면 충전 시작

**Where** 커넥터 A와 B 각각의 경우, **While** 직전 주기의 `Pending`이 참이고 `StopOn`과 `CardStop`과 `Expire`와 `Closed`와 `JoinHold`가 거짓이고 `GoOk`가 참인 동안, **When** `Car`가 `Request`이면, 충전 제어기는 시작 버튼과 관계없이 같은 주기에 `Relay`를 참으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 시작을 눌러 둔 사용자가 다시 돌아와 누르지 않아도 되게 한다
- **검증:** 시험: 차 상태 1에서 카드를 대고 시작을 눌렀다 떼고 60.0초 안에 상태가 2가 되면 집의 여유가 60 이상일 때 그 주기에 릴레이 1이 된다. 상대 커넥터가 충전 중이어서 전류를 먼저 낮춰야 하면 CHG-054를 따른다
- **출처:** REQ-1.2-A1, REQ-1.2-A4, REQ-2.4, REQ-2.7, REQ-3.2, REQ-3.5, REQ-4.5, REQ-5.6-A1, REQ-3.3-A1, REQ-3.5-A2, REQ-3.5-A27, REQ-6.2, REQ-6.4, REQ-7.4, REQ-7.4-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(PendingA) and CarA == 'Request' and not StopOnA and not CardStopA and not ExpireA and not ClosedA and GoOkA and not JoinHoldA` | `RelayA` | 조건부 증명 |
| C2 | `pre(PendingB) and CarB == 'Request' and not StopOnB and not CardStopB and not ExpireB and not ClosedB and GoOkB and not JoinHoldB` | `RelayB` | 조건부 증명 |

### CHG-006 충전 계속

**Where** 커넥터 A와 B 각각의 경우, **While** 직전 주기의 `Relay`가 참이고 `Car`가 `Request`이고 `GoOk`가 참이고 `StopOn`과 `CardStop`과 `OverCut`과 `Closed`가 모두 거짓인 동안, 충전 제어기는 `Relay`를 참으로 유지해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 시작한 충전은 주인이 멈추거나 끊을 까닭이 생기기 전까지 이어져야 한다
- **검증:** 시험: 집에 여유가 넉넉하고 케이블 200이면 충전 중 측정값이 201이나 210으로 계속되어도 릴레이 1이다. 집 한도 500, 집 전류 300에서 허용 200, 측정값 201이 10초 이어져도 1이다. 충전 중 집의 여유가 200에서 60으로 줄어도, 차가 5초 안에 전류를 줄이면 릴레이는 계속 1이다. 집 전류가 -1로 60.0초 이어져도 1이다. 두 대가 충전 중 여유가 120에서 119, 60으로 줄어도 둘 다 계속 1이다. A가 100으로 혼자 충전 중일 때 B의 시작을 누르거나 쉬던 B의 차가 다시 요구해도 A는 계속 1이다. 충전이 시작된 다음 주기부터는 누가 정지 버튼을 눌러도, 등록된 다른 카드나 등록되지 않은 카드를 대도 계속 1이다 온도가 801이나 900이어도 계속 1이고, 901이 된 주기에 0이다. 한쪽만 고장 나면 다른 쪽은 계속 1이다. 태양광에 맞추어 100으로 충전 중 남는 태양광이 0이 되면 그 주기에 60으로 낮아지고 6000번째 주기까지 1, 6001번째 주기에 0이다. 그때 함께 충전하던 보통 차는 계속 1이다. 집의 여유가 119, 남는 태양광이 60 이상이면 태양광에 맞추는 차가 충전하는 동안 보통 차는 0이다
- **출처:** REQ-1.2, REQ-1.5-A1, REQ-1.5-A4, REQ-1.6-A1, REQ-2.4, REQ-2.4-A1, REQ-2.2-A1, REQ-2.2-A2, REQ-2.2-A6, REQ-2.2-A7, REQ-3.2, REQ-3.5, REQ-3.5-A1, REQ-3.5-A2, REQ-3.5-A3, REQ-3.5-A7, REQ-3.5-A8, REQ-3.5-A9, REQ-3.5-A10, REQ-3.5-A11, REQ-3.2-A1, REQ-3.2-A2, REQ-3.5-A15, REQ-3.5-A16, REQ-3.3-A7, REQ-3.3-A8, REQ-3.5-A18, REQ-3.5-A22, REQ-2.2-A8, REQ-3.3-A12, REQ-3.3-A14, REQ-3.3-A2, REQ-3.3-A11, REQ-4.5, REQ-3.5-A27, REQ-4.5-A4, REQ-4.2-A1, REQ-5.6, REQ-5.7, REQ-5.7-A1, REQ-5.6-A1, REQ-6.2, REQ-6.6, REQ-7.4, REQ-7.5, REQ-7.6, REQ-7.6-A2, REQ-7.6-A3, REQ-7.3-A2, REQ-7.4-A6, REQ-7.4-A3, REQ-7.4-A1, REQ-7.7-A3, REQ-8.3, REQ-8.5, REQ-8.3-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(RelayA) and CarA == 'Request' and GoOkA and not StopOnA and not CardStopA and not OverCutA and not ClosedA` | `RelayA` | 조건부 증명 |
| C2 | `pre(RelayB) and CarB == 'Request' and GoOkB and not StopOnB and not CardStopB and not OverCutB and not ClosedB` | `RelayB` | 조건부 증명 |

### CHG-003 잠기지 않은 커넥터의 정지 버튼

**Where** 커넥터 A와 B 각각의 경우, **When** `StopOn`이나, 같은 주기에 늘 그것과 같은 `StopHeld`가 참이면, 충전 제어기는 시작 버튼이나 차의 상태와 관계없이 같은 주기에 `Relay`와 `Pending`을 모두 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 복합
- **근거:** 아직 충전이 시작되지 않은 요청은 누구나 취소할 수 있고, 정지를 누르고 있는 동안에는 충전이 시작되지 않아야 한다
- **검증:** 시험: 카드를 대고 시작을 눌러 차의 준비나 집의 여유를 기다리는 중에 카드 없이 정지를 누르면 그 주기에 표시등 1이고, 준비되거나 여유가 생겨도 릴레이 0이다. 잠기지 않은 커넥터에서 정지를 누르고 있는 동안에는 카드를 대고 시작을 눌러도 0이다. 충전 중에는 정지를 눌러도 릴레이가 계속 1이다(CHG-006). 두 대가 충전 중일 때 A에 인증된 카드를 대면 그 주기에 A만 0, B는 계속 1이다
- **출처:** REQ-1.4, REQ-1.4-A1, REQ-1.4-A2, REQ-3.2, REQ-3.2-A1, REQ-5.6, REQ-5.7, REQ-5.7-A1, REQ-5.6-A3, REQ-5.2-A9, REQ-9.5-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `StopOnA` | `not RelayA and not PendingA` | 조건부 증명 |
| C2 | `StopOnB` | `not RelayB and not PendingB` | 조건부 증명 |
| C3 | `StopHeldA` | `not RelayA and not PendingA` | 조건부 증명 |
| C4 | `StopHeldB` | `not RelayB and not PendingB` | 조건부 증명 |

### CHG-004 허용한 전류보다 많이 쓰는 차 차단

**Where** 커넥터 A와 B 각각의 경우, **If** `OverCut`이 참이면, 곧 허용한 전류보다 1.0A 넘게 많이 쓴 시간(`OverTime`)이 5초를 넘었거나, 두 대가 충전 중일 때 막 낮추었거나 이번 주기에 두 대가 나눌 때의 몫(`Share`)이 줄어 낮추는 것도 아닌 차가 1.0A 넘게 더 써서 집 한도를 넘어 `OverNow`가 참이면, 충전 제어기는 같은 주기에 `Relay`를 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 복합
- **근거:** 차가 허용한 전류를 지키지 않으면 케이블이 과열되거나 집 차단기가 떨어진다
- **검증:** 시험: 집에 여유가 넉넉할 때 케이블 200에서 측정값 211이 이어지면 50번째 주기까지 릴레이 1이고 51번째 주기에 0이 된다. 그 뒤 시작을 새로 누르기 전까지 0이다. 측정값 210이면 계속 이어져도 끊지 않는다. 집 한도 500, 케이블 320에서 집 전류가 100에서 300으로 늘고 차가 계속 320을 쓰면, 허용이 200으로 바뀐 다음 주기부터 세어 51번째 주기에 0이 된다. A가 320으로 충전 중에 B가 시작해 A의 허용이 200으로 바뀌었는데 A의 차가 계속 320을 쓰면, 바뀐 다음 주기부터 세어 51번째 주기에 A만 0이 된다. 한 대만 충전 중이면 집 한도 500, 집 전류 300에서 200을 받은 지 5초가 넘은 차의 측정값이 211로 이어져도(합계 511) 50번째 주기까지 1이고 51번째 주기에 0이다. 두 대가 집 한도 500, 집 전류 100에서 200씩 받은 지 5초가 넘었을 때 A의 측정값만 220이 되면(합계 520) 5초를 기다리지 않고 그 주기에 A만 0이다. 둘 다 210이면(합계 520) 둘 다 계속 1이다. 두 대가 40씩 받은 지 5초가 넘었고 여유가 80일 때 B는 40, A는 60을 쓰면 합계가 한도를 넘는 그 주기에 A만 0이다. 집 한도 500, 집 전류 100에서 200씩 받은 지 5초가 넘은 두 대 가운데 A가 215를 쓰던 중(합계 500 이하) 집 전류가 150이 되면 그 주기에 A의 허용은 175로 낮아지고 1이며, A가 계속 215를 쓰면 처음 넘은 주기부터 세어 51번째 주기에 A만 0이다
- **출처:** REQ-1.5-A1, REQ-1.5-A4, REQ-2.4-A1, REQ-2.2-A1, REQ-2.2-A3, REQ-3.2, REQ-3.3-A2, REQ-3.2-A2, REQ-3.3-A8, REQ-3.3-A10, REQ-3.5-A20, REQ-3.3-A11, REQ-3.3-A12, REQ-3.3-A13, REQ-3.3-A14, REQ-3.5-A23, REQ-3.3-A16, REQ-3.3-A18, REQ-8.3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `OverTimeA > ms(5000)` | `not RelayA` | 조건부 증명 |
| C2 | `OverTimeB > ms(5000)` | `not RelayB` | 조건부 증명 |
| C3 | `OverNowA` | `not RelayA` | 조건부 증명 |
| C4 | `OverNowB` | `not RelayB` | 조건부 증명 |

### CHG-025 허용한 전류보다 많이 쓴 시간 세기

**Where** 커넥터 A와 B 각각의 경우, **While** `OverDraw`가 참인 동안, 곧 전기가 통하던 차가 직전 주기에 허용한 전류보다 1.0A 넘게(딱 1.0A는 아니다) 많이 쓰는 동안, 충전 제어기는 `OverTime`을 직전 주기의 값보다 100ms 늘려야 한다

- **분류:** 안전 · 필수 · EARS 복합
- **근거:** 초과가 얼마나 이어졌는지 알아야 끊을 때를 정할 수 있다
- **검증:** 시험: 집에 여유가 넉넉하고 케이블 200일 때 충전 중 측정값 211이 처음 읽힌 주기에 100ms, 50번째 주기에 5000ms이다. 초과가 이어지는 중에 허용 전류가 또 내려가도 0으로 돌아가지 않고 이어서 센다
- **출처:** REQ-1.5-A1, REQ-2.2-A1, REQ-2.2-A5, REQ-2.4-A2, REQ-3.2, REQ-2.6-A14, REQ-3.3-A12, REQ-3.3-A14, REQ-3.5-A20, REQ-3.3-A8, REQ-3.3-A11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `OverDrawA` | `OverTimeA == pre(OverTimeA) + ms(100)` | 조건부 증명 |
| C2 | `OverDrawB` | `OverTimeB == pre(OverTimeB) + ms(100)` | 조건부 증명 |

### CHG-026 많이 쓴 시간 되돌리기

**Where** 커넥터 A와 B 각각의 경우, **While** `OverDraw`가 거짓인 동안, 충전 제어기는 `OverTime`을 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 이어지지 않은 짧은 초과로 충전이 끊기지 않게 한다
- **검증:** 시험: 케이블 200일 때 측정값 211이 49주기 이어진 뒤 한 주기 210이면 다시 0부터 센다. 초과가 4초 이어지던 중 쉬면 0이 되고, 이은 뒤 0부터 센다
- **출처:** REQ-1.5-A1, REQ-2.2-A4, REQ-2.2-A5, REQ-2.6-A6, REQ-2.4-A2, REQ-3.2, REQ-3.3-A12, REQ-3.3-A14

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not OverDrawA` | `OverTimeA == ms(0)` | 조건부 증명 |
| C2 | `not OverDrawB` | `OverTimeB == ms(0)` | 조건부 증명 |

### CHG-060 허용 전류를 낮춘 때 기록

**Where** 커넥터 A와 B 각각의 경우, **While** 직전 주기와 이번 주기의 `Relay`가 모두 참인 동안, **If** `Offer`가 직전 주기의 값보다 작으면, 충전 제어기는 `LowerAge`를 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 막 낮춘 차에는 줄일 시간을 주고, 그렇지 않은 차는 바로 끊으려면 언제 낮추었는지 알아야 한다
- **검증:** 시험: 충전 중 허용 전류가 320에서 200으로, 또는 200에서 199로 낮아진 그 주기에 0이다
- **출처:** REQ-3.3-A8, REQ-3.3-A9, REQ-3.3-A11, REQ-3.3-A14

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(RelayA) and RelayA and OfferA < pre(OfferA)` | `LowerAgeA == ms(0)` | 조건부 증명 |
| C2 | `pre(RelayB) and RelayB and OfferB < pre(OfferB)` | `LowerAgeB == ms(0)` | 조건부 증명 |

### CHG-061 낮춘 뒤 흐른 시간 세기

**Where** 커넥터 A와 B 각각의 경우, **While** 직전 주기와 이번 주기의 `Relay`가 모두 참이고 `Offer`가 직전 주기의 값 이상인 동안, 충전 제어기는 `LowerAge`를 직전 주기의 값보다 100ms 늘리되 5100에서 멈춰야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 낮춘 지 5초가 지났는지 알아야 한다
- **검증:** 시험: 320에서 200으로 낮춘 주기에 0, 50주기 뒤에 5000, 51주기 뒤부터 5100이다
- **출처:** REQ-3.3-A8, REQ-3.3-A9, REQ-3.3-A11, REQ-3.3-A14

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(RelayA) and RelayA and OfferA >= pre(OfferA)` | `LowerAgeA == min(pre(LowerAgeA) + ms(100), ms(5100))` | 조건부 증명 |
| C2 | `pre(RelayB) and RelayB and OfferB >= pre(OfferB)` | `LowerAgeB == min(pre(LowerAgeB) + ms(100), ms(5100))` | 조건부 증명 |

### CHG-062 새로 붙거나 떨어지면 낮춘 때를 지움

**Where** 커넥터 A와 B 각각의 경우, **While** 직전 주기나 이번 주기의 `Relay`가 거짓인 동안, 충전 제어기는 `LowerAge`를 5100으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 앞의 충전에서 낮춘 것이 새 충전에 영향을 주지 않게 한다
- **검증:** 시험: 릴레이가 0인 주기와 새로 1이 된 주기에 5100이다
- **출처:** REQ-3.3-A8, REQ-3.5-A23, REQ-3.3-A14

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not RelayA or not pre(RelayA)` | `LowerAgeA == ms(5100)` | 조건부 증명 |
| C2 | `not RelayB or not pre(RelayB)` | `LowerAgeB == ms(5100)` | 조건부 증명 |

### CHG-005 차가 전기를 요구하지 않으면 끊음

**Where** 커넥터 A와 B 각각의 경우, **When** `Car`가 `Request`가 아니면, 충전 제어기는 같은 주기에 `Relay`를 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 복합
- **근거:** 다 찼거나 빠졌거나 준비되지 않은 차에 전기가 통하면 안 된다
- **검증:** 시험: 충전 중 차 상태가 3, 1, 0으로 바뀐 그 주기에 릴레이 0이 되고, 상태가 2로 돌아와도 시작을 새로 누르기 전까지 0이다
- **출처:** REQ-1.3, REQ-1.2-A3, REQ-1.2-A5, REQ-1.2-A9, REQ-3.2, REQ-3.5-A17, REQ-3.5-A22, REQ-4.2-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CarA != 'Request'` | `not RelayA` | 조건부 증명 |
| C2 | `CarB != 'Request'` | `not RelayB` | 조건부 증명 |

### CHG-017 시작 요청이나 예약 없이는 충전하지 않음

**Where** 커넥터 A와 B 각각의 경우, **While** `StartReq`가 거짓이고 직전 주기의 `Relay`와 `Pending`, 이번 주기의 `PreWait`와 `Auto`가 모두 거짓인 동안, 충전 제어기는 차의 상태와 관계없이 `Relay`를 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 복합
- **근거:** 한 번 끝난 충전이 사람 없이 다시 시작되지 않게 한다
- **검증:** 시험: 예약이 꺼져 있으면 시작을 누르지 않는 한 상태 2에서도 0이다. 정지, 초과 전류, 완료, 준비 안 됨으로 끊긴 뒤 상태 2가 계속되어도 0이다
- **출처:** REQ-1.2, REQ-1.2-A1, REQ-1.2-A3, REQ-1.3-A1, REQ-1.3-A2, REQ-1.5-A1, REQ-1.2-A2, REQ-1.2-A4, REQ-1.4-A5, REQ-1.2-A9, REQ-2.2-A3, REQ-3.2, REQ-3.5-A17, REQ-3.3-A8, REQ-3.5-A20, REQ-3.5-A22, REQ-1.4-A8, REQ-2.2-A1, REQ-2.6-A3, REQ-2.6-A11, REQ-5.2-A4, REQ-5.6-A2, REQ-4.2-A12, REQ-5.2-A6, REQ-4.5-A9, REQ-5.6-A9

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not StartReqA and not pre(RelayA) and not pre(PendingA) and not PreWaitA and not AutoA` | `not RelayA` | 조건부 증명 |
| C2 | `not StartReqB and not pre(RelayB) and not pre(PendingB) and not PreWaitB and not AutoB` | `not RelayB` | 조건부 증명 |

### CHG-020 준비되지 않은 차의 시작 요청 기억

**Where** 커넥터 A와 B 각각의 경우, **While** `Car`가 `NotReady`이고 `PreWait`가 거짓인 동안, **When** `StartReq`가 참이면, 충전 제어기는 같은 주기에 `Pending`을 참으로, `WaitTime`을 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 차가 준비되는 데 시간이 걸려도 사용자가 한 번만 누르면 되게 한다
- **검증:** 시험: 차 상태 1에서 카드를 대고 시작을 누른 그 주기에 표시등 4가 된다. 30초 뒤 다시 누르면 그때부터 60초를 새로 센다
- **출처:** REQ-1.2-A1, REQ-1.4-A1, REQ-3.2, REQ-4.5-A8, REQ-8.5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `StartReqA and CarA == 'NotReady' and not PreWaitA` | `PendingA and WaitTimeA == ms(0)` | 조건부 증명 |
| C2 | `StartReqB and CarB == 'NotReady' and not PreWaitB` | `PendingB and WaitTimeB == ms(0)` | 조건부 증명 |

### CHG-021 60초 동안 기다림

**Where** 커넥터 A와 B 각각의 경우, **While** 직전 주기의 `Pending`이 참이고 `Car`가 `NotReady`이고 `StopOn`, `CardStop`, `Expire`, `StartReq`, `WaitDue`, `Closed`가 모두 거짓인 동안, 충전 제어기는 `Pending`을 참으로 유지하고 `WaitTime`을 직전 주기의 값보다 100ms 늘려야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 정해진 시간 동안 요청을 잊지 않아야 한다
- **검증:** 시험: 차 상태 1에서 시작을 누르고 59.9초가 된 주기까지 표시등 4이다
- **출처:** REQ-1.2-A1, REQ-3.2, REQ-5.6-A1, REQ-5.2-A9, REQ-7.4-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(PendingA) and CarA == 'NotReady' and not StopOnA and not CardStopA and not ExpireA and not StartReqA and not WaitDueA and not ClosedA` | `PendingA and WaitTimeA == pre(WaitTimeA) + ms(100)` | 조건부 증명 |
| C2 | `pre(PendingB) and CarB == 'NotReady' and not StopOnB and not CardStopB and not ExpireB and not StartReqB and not WaitDueB and not ClosedB` | `PendingB and WaitTimeB == pre(WaitTimeB) + ms(100)` | 조건부 증명 |

### CHG-022 60초가 지나면 요청 취소

**Where** 커넥터 A와 B 각각의 경우, **While** `Car`가 `NotReady`이고 `StartReq`가 거짓인 동안, **When** `WaitDue`가 참이면, 곧 요청을 받은 지 60초가 되면, 충전 제어기는 `Pending`을 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 사용자가 잊은 뒤에 충전이 갑자기 시작되지 않게 한다
- **검증:** 시험: 차 상태 1에서 시작을 누르고 60.0초가 된 주기에도 상태 1이면 표시등 1(잠겨 있으면 4)이 되고, 그 뒤 상태가 2가 되어도 릴레이 0이다
- **출처:** REQ-1.2-A1, REQ-1.2-A4, REQ-3.2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `WaitDueA and CarA == 'NotReady' and not StartReqA` | `not PendingA` | 조건부 증명 |
| C2 | `WaitDueB and CarB == 'NotReady' and not StartReqB` | `not PendingB` | 조건부 증명 |

### CHG-023 기억할 요청이 없는 때

**Where** 커넥터 A와 B 각각의 경우, **While** `Car`가 `NotReady`가 아니거나, `Closed`나 `CardStop`이 참이거나, `PreWait`나 이번 주기의 `Paused`가 참이거나, 이번 주기의 `JoinLeft`가 0보다 크거나, `StartReq`와 직전 주기의 `Pending`이 모두 거짓인 동안, 충전 제어기는 `Pending`을 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 다음에 꽂힌 차가 앞사람의 요청으로 충전되지 않게 한다
- **검증:** 시험: 카드를 대고 차가 없을 때나 다 찼을 때 시작을 눌렀다 떼고 차 상태가 1이나 2가 되어도 충전되지 않는다. 기다리는 중에 차를 뺐다 꽂아도 충전되지 않는다
- **출처:** REQ-1.2-A1, REQ-2.6-A2, REQ-2.6-A11, REQ-3.2, REQ-4.5-A2, REQ-5.6-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CarA != 'NotReady' or ClosedA or CardStopA or PreWaitA or (not StartReqA and not pre(PendingA))` | `not PendingA` | 조건부 증명 |
| C2 | `CarB != 'NotReady' or ClosedB or CardStopB or PreWaitB or (not StartReqB and not pre(PendingB))` | `not PendingB` | 조건부 증명 |
| C3 | `PausedA` | `not PendingA` | 조건부 증명 |
| C4 | `PausedB` | `not PendingB` | 조건부 증명 |
| C5 | `JoinLeftA > ms(0)` | `not PendingA` | 조건부 증명 |
| C6 | `JoinLeftB > ms(0)` | `not PendingB` | 조건부 증명 |

### CHG-024 기다리지 않을 때의 시간

**Where** 커넥터 A와 B 각각의 경우, **While** `Pending`이 거짓인 동안, 충전 제어기는 `WaitTime`을 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 다음 요청의 60초를 처음부터 세기 위해서이다
- **검증:** 시험: 취소된 뒤 다시 시작을 누르면 다시 60초를 기다린다
- **출처:** REQ-1.2-A1, REQ-3.2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not PendingA` | `WaitTimeA == ms(0)` | 조건부 증명 |
| C2 | `not PendingB` | `WaitTimeB == ms(0)` | 조건부 증명 |

### CHG-002 시작 버튼의 직전 값 기억

충전 제어기는 매 주기에 커넥터마다 `StartHeld`를 이번 주기의 `StartBtn`과 같게 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 눌러 둔 버튼 때문에 다음 차의 충전이 저절로 시작되지 않게 한다
- **검증:** 시험: 카드를 대고, 시작을 누른 채 차를 꽂거나, 누른 채 전원을 넣어도 충전이 시작되지 않는다
- **출처:** REQ-1.2, REQ-3.2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(StartHeldA, StartBtnA)` | 조건부 증명 |
| C2 | 항상 | `iff(StartHeldB, StartBtnB)` | 조건부 증명 |

### CHG-019 정지 버튼의 직전 값 기억

충전 제어기는 매 주기에 커넥터마다 `StopHeld`를 이번 주기의 `StopOn`과 같게 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 정지를 떼는 순간을 알아야 계속 누르고 있던 시작을 받을 수 있다
- **검증:** 시험: 카드를 대고 정지를 누르고 있는 동안 시작을 새로 누른 뒤, 시작을 누른 채 정지를 떼면 그 주기에 충전이 시작된다
- **출처:** REQ-1.4-A1, REQ-3.2, REQ-5.7

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(StopHeldA, StopOnA)` | 조건부 증명 |
| C2 | 항상 | `iff(StopHeldB, StopOnB)` | 조건부 증명 |

### CHG-028 정지를 뗄 때 쓸 수 있는 시작 누름

**Where** 커넥터 A와 B 각각의 경우, **While** `StartBtn`과 `PluggedNotFull`과 `CardOk`가 참이고 `EndedOther`와 `RestCancel`이 모두 거짓인 동안, **If** `UsablePress`나 직전 주기의 `HoldLive`가 참이면, 충전 제어기는 `HoldLive`를 참으로 해야 한다

- **분류:** 안전 · 필수 · EARS 복합
- **근거:** 정지 버튼으로 취소한 시작은 시작을 계속 누르고 있으면 정지를 떼는 순간 다시 시작해야 한다
- **검증:** 시험: 카드를 대고, 충전한 적 없는 차 상태 2에서 정지를 누르고 있는 동안 시작을 새로 누르고 정지를 떼어도 1이 된다. A가 충전 중일 때 B의 시작을 누르고 그대로 있다가 1초가 되기 전에 정지를 눌렀다 떼면, 떼어진 것이 읽힌 주기에 B가 다시 1초 차례를 기다리기 시작한다
- **출처:** REQ-1.4-A1, REQ-1.4-A5, REQ-2.6-A3, REQ-2.6-A11, REQ-3.2, REQ-5.2-A6

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `StartBtnA and PluggedNotFullA and CardOkA and not EndedOtherA and not RestCancelA and (UsablePressA or pre(HoldLiveA))` | `HoldLiveA` | 조건부 증명 |
| C2 | `StartBtnB and PluggedNotFullB and CardOkB and not EndedOtherB and not RestCancelB and (UsablePressB or pre(HoldLiveB))` | `HoldLiveB` | 조건부 증명 |

### CHG-029 정지를 떼어도 쓸 수 없는 시작 누름

**Where** 커넥터 A와 B 각각의 경우, **If** `StartBtn`이나 `PluggedNotFull`이나 `CardOk`가 거짓이거나, `EndedOther`(초과 전류, 예약 시간 밖, 충전 중 준비 안 됨, 준비를 기다린 지 60초로 끝남)나 `RestCancel`이 참이거나, `UsablePress`와 직전 주기의 `HoldLive`가 모두 거짓이면, 충전 제어기는 `HoldLive`를 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 복합
- **근거:** 초과 전류나 차의 사정으로 끝난 충전이 정지 버튼을 눌렀다 떼는 것으로 다시 시작되면 안 된다
- **검증:** 시험: 시작을 누른 채 초과 전류로 끊긴 뒤, 충전 중 차 상태가 1이 되었다가 2가 된 뒤, 60초가 지나 취소된 뒤에 시작을 계속 누른 채 정지를 눌렀다 떼면 릴레이 0이다. 초과 전류로 끊긴 뒤에는 정지를 누르고 있는 동안 시작을 떼었다가 새로 누르고 정지를 떼어도 0이고, 정지를 뗀 뒤에 시작을 새로 누르면 1이 된다. 카드 없이 시작을 누른 뒤 누른 채로 카드를 대고 정지를 눌렀다 떼어도 0이다. 아직 충전하지 못하고 쉬는 중에 시작을 누른 채 정지를 눌렀다 떼면, 여유가 생겨도 릴레이 0이고 표시등 1이다
- **출처:** REQ-1.4-A5, REQ-1.2-A9, REQ-1.4-A8, REQ-1.5-A1, REQ-2.6-A3, REQ-2.6-A7, REQ-2.2-A3, REQ-2.6-A11, REQ-3.2, REQ-2.6-A14, REQ-5.2-A6, REQ-5.6-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not StartBtnA or not PluggedNotFullA or not CardOkA or EndedOtherA or RestCancelA or (not UsablePressA and not pre(HoldLiveA))` | `not HoldLiveA` | 조건부 증명 |
| C2 | `not StartBtnB or not PluggedNotFullB or not CardOkB or EndedOtherB or RestCancelB or (not UsablePressB and not pre(HoldLiveB))` | `not HoldLiveB` | 조건부 증명 |

### CHG-030 새로 눌러야 하는 상태로 들어감

**Where** 커넥터 A와 B 각각의 경우, **If** `CutOther`가 참이면, 곧 초과 전류로 끊기거나 충전하던 차가 준비 안 됨으로 바뀌어 끝나면, 충전 제어기는 같은 주기에 `NeedPress`를 참으로 해야 한다

- **분류:** 안전 · 필수 · EARS 복합
- **근거:** 초과 전류나 준비 안 됨으로 끊겼음을 기억해야 정지를 떼는 순간 다시 시작하지 않게 할 수 있다
- **검증:** 시험: 초과 전류로 끊긴 뒤 주인이 카드로 풀고, 다시 카드를 대고 정지를 누르고 있는 동안 시작을 새로 누르고 정지를 떼면 릴레이 0이다. 정지를 뗀 뒤에 시작을 새로 누르면 1이다
- **출처:** REQ-1.4-A5, REQ-3.2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CutOtherA` | `NeedPressA` | 조건부 증명 |
| C2 | `CutOtherB` | `NeedPressB` | 조건부 증명 |

### CHG-031 새로 눌러야 하는 상태에서 나옴

**Where** 커넥터 A와 B 각각의 경우, **If** `CutOther`가 거짓이고, `StartReq`나 `Auto`가 참이거나 `PluggedNotFull`이 거짓이면, 충전 제어기는 같은 주기에 `NeedPress`를 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 새로 시작한 충전을 정지 버튼으로 멈추면 다시 정지를 떼는 순간 시작할 수 있어야 한다
- **검증:** 시험: 초과 전류로 끊긴 뒤 시작을 새로 눌러 충전하다가 주인이 카드로 풀고, 다시 카드를 대고 정지를 누르고 있는 동안 시작을 새로 누르고 정지를 떼면 릴레이 1이다
- **출처:** REQ-1.4-A5, REQ-3.2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not CutOtherA and (StartReqA or AutoA or not PluggedNotFullA)` | `not NeedPressA` | 조건부 증명 |
| C2 | `not CutOtherB and (StartReqB or AutoB or not PluggedNotFullB)` | `not NeedPressB` | 조건부 증명 |

### CHG-032 새로 눌러야 하는 상태 유지

**Where** 커넥터 A와 B 각각의 경우, **While** `CutOther`와 `StartReq`와 `Auto`가 거짓이고 `PluggedNotFull`이 참인 동안, 충전 제어기는 `NeedPress`를 직전 주기의 값과 같게 유지해야 한다

- **분류:** 안전 · 필수 · EARS 복합
- **근거:** 끝난 뒤 시간이 지나도 정지를 떼는 것만으로 다시 시작되면 안 된다
- **검증:** 시험: 초과 전류로 끊기고 주인이 카드로 푼 지 10분 뒤에, 카드를 대고 정지를 누르고 있는 동안 시작을 새로 누르고 정지를 떼어도 릴레이 0이다
- **출처:** REQ-1.4-A5, REQ-3.2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not CutOtherA and not StartReqA and not AutoA and PluggedNotFullA` | `iff(NeedPressA, pre(NeedPressA))` | 조건부 증명 |
| C2 | `not CutOtherB and not StartReqB and not AutoB and PluggedNotFullB` | `iff(NeedPressB, pre(NeedPressB))` | 조건부 증명 |

### CHG-007 나누지 않을 때 시작하거나 이을 때의 허용 전류

**Where** 커넥터 A와 B 각각의 경우, **While** 이번 주기의 `Relay`가 참이고 직전 주기의 `Relay`와 이번 주기의 `Sharing`이 거짓인 동안, 충전 제어기는 `Offer`를 이번 주기의 `Cable`과 `Room`과 `HotCap`과 `SunCap` 가운데 가장 작은 값과 같게 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 케이블과 집 한도가 버티는 안에서 가장 빨리 충전한다
- **검증:** 시험: 집 한도 500, 집 전류 100이면 시작한 주기의 전류 출력이 케이블 200에서 200, 60에서 60, 320에서 320이다. 집 전류 300, 케이블 320이면 200이다. 집 한도 50, 집 전류 0, 케이블 320이면 한도를 200으로 보아 200이다. 집 한도 99도 200이고, 100이면 100이다. 집 한도 1000, 집 전류 0, 케이블 320에서 태양광 모드이고 남는 태양광이 100이면 100, 500이면 320이다. 예약 시간 안이면 남는 태양광이 0이어도 320이다
- **출처:** REQ-1.5, REQ-2.2, REQ-2.3, REQ-2.4, REQ-2.2-A2, REQ-3.2, REQ-2.2-A8, REQ-2.2-A9, REQ-3.5-A20, REQ-3.5-A22, REQ-2.7, REQ-6.6, REQ-6.7, REQ-7.3, REQ-7.7, REQ-7.4-A3, REQ-7.4-A12, REQ-8.5, REQ-8.3-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RelayA and not Sharing and not pre(RelayA)` | `OfferA == min(min(CableA, Room), min(HotCapA, SunCapA))` | 조건부 증명 |
| C2 | `RelayB and not Sharing and not pre(RelayB)` | `OfferB == min(min(CableB, Room), min(HotCapB, SunCapB))` | 조건부 증명 |

### CHG-050 나누지 않고 충전하는 동안 허용 전류

**Where** 커넥터 A와 B 각각의 경우, **While** 직전 주기와 이번 주기의 `Relay`가 모두 참이고 `Sharing`이 거짓인 동안, 충전 제어기는 `Offer`를 이번 주기의 `Cable`과 `Room`과 `HotCap`과 `SunCap`, 직전 주기의 `Offer`에 0.1A를 더한 값(`OwnRamp`) 가운데 가장 작은 값과 같게 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 모자라면 바로 줄여 집 한도를 지키고, 여유가 늘면 천천히 올려 전류가 출렁이지 않게 한다
- **검증:** 시험: 차의 측정값이 허용 전류를 넘지 않을 때의 기준이다. 집 한도 500, 케이블 320, 집 전류 100으로 320을 주던 중 집 전류가 300이 된 그 주기에 200이 된다. 집 전류가 다시 100이 되면 그 주기에 201, 10주기째에 210, 120주기째에 320이 되고 더 오르지 않는다. 집 전류 0, 케이블 320에서 집 한도가 100이면 100을 유지하고, 99로 바뀌면 한도를 200으로 보아 그 주기에 101, 100주기째에 200이 되고 더 오르지 않는다. 200으로 충전 중 집 한도가 50이나 0으로 바뀌어도 릴레이 1, 200이다. 두 대가 200씩 충전하다가 B를 주인이 카드로 멈추면 A는 그 주기에 201이고 주기마다 1씩 오른다. 두 대가 50씩 받다가 B를 주인이 멈추면 여유 100에서 A는 그 주기에 51, 다음 주기에 52이고 50주기째에 100이 된다 집 한도 1000, 케이블 320에서 320을 주던 중 온도가 801이 된 그 주기에 160이고, 온도가 750이어도 160이다. 749가 된 그 주기에 161이고 주기마다 1씩 올라 160주기째에 320이다. 태양광에 맞추어 200을 주던 중 남는 태양광이 100이 된 그 주기에 100, 다시 200이 된 그 주기에 101이고 주기마다 1씩 올라 100주기째에 200이다. 남는 태양광이 59나 0이면 60이다. 태양광에 맞추어 100을 주던 중 우선을 걸면 그 주기에 101이고 주기마다 1씩 오른다. 태양광 차와 60씩 받던 보통 차는 태양광 차가 쉬는 그 주기에 61이고 주기마다 1씩 오른다
- **출처:** REQ-1.5, REQ-2.2, REQ-2.2-A2, REQ-2.2-A7, REQ-2.3, REQ-2.3-A1, REQ-2.4, REQ-2.4-A1, REQ-3.2, REQ-2.2-A8, REQ-2.2-A9, REQ-3.5-A19, REQ-3.5-A20, REQ-3.5-A21, REQ-3.5-A22, REQ-6.6, REQ-6.7, REQ-7.3, REQ-7.6, REQ-7.7, REQ-7.4-A3, REQ-7.4-A6, REQ-7.4-A12, REQ-8.5, REQ-8.3-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RelayA and not Sharing and pre(RelayA)` | `OfferA == min(min(CableA, Room), min(OwnRampA, min(HotCapA, SunCapA)))` | 조건부 증명 |
| C2 | `RelayB and not Sharing and pre(RelayB)` | `OfferB == min(min(CableB, Room), min(OwnRampB, min(HotCapB, SunCapB)))` | 조건부 증명 |

### CHG-053 두 대가 똑같이 나눌 때 허용 전류

**Where** 커넥터 A와 B 각각의 경우, **While** `Relay`와 `Sharing`이 모두 참이고 `PrioOne`이 거짓인 동안, 곧 우선이 걸린 커넥터 없이 나누는 동안, 충전 제어기는 `Offer`를 `PairOffer`(두 케이블 가운데 작은 값, `Room`의 절반에서 0.1A 아래를 버린 값, 태양광 때문에 생기는 상한 `PairSun`(둘 다 태양광에 맞추면 `SolarSpare`의 절반과 6A 가운데 큰 값, 한쪽만 맞추면 `SolarSpare`와 6A 가운데 큰 값), 직전 주기에 충전 중이고 `HeatLow`가 거짓이던 각 커넥터의 직전 주기의 `Offer`에 0.1A를 더한 값 가운데 가장 작은 값), 직전 주기에 충전 중이었다면 자기의 직전 주기의 `Offer`에 0.1A를 더한 값(`OwnRamp`), 한쪽에만 걸렸던 우선이 풀린 지 1초가 되지 않았으면(`EvenHold`) 이번 주기의 `JoinLeft`가 0인 커넥터의 `JoinCap`과 두 커넥터의 `Keep`(직전 주기에 충전 중이었고 뜨거워서 낮춘 상태가 아니었고 6A 이상 받던 커넥터의 직전 주기의 `Offer`), 자기의 `HotCap` 가운데 가장 작은 값과 같게 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 한쪽만 손해 보거나 멈추지 않게 하면서 두 케이블과 집 한도를 모두 지킨다. 다른 쪽을 붙이기 1초 전부터 낮춰 두어야 두 전류가 겹쳐 한도를 넘지 않는다
- **검증:** 시험: 집 한도 500, 집 전류 100에서 두 대가 모두 붙은 뒤 더 오르지 않게 되었을 때, 케이블이 둘 다 320이면 200씩, 160과 320이면 160씩이다. 집 전류 101이면 199씩이다. 두 대가 충전 중 여유가 119이면 59씩, 100이면 50씩, 60이면 30씩이다. A가 320으로 충전 중에 케이블 320인 B의 시작을 누르면 그 주기에 A는 200, B는 0이고, 10주기 뒤에 둘 다 200이다. 여유 100에서 A가 100으로 충전 중이면 똑같이 50, 0이 되었다가 50씩이 된다. A가 100에서 천천히 오르던 중에 여유 400에서 B가 시작하면 그 주기에 둘 다 101이고 주기마다 1씩 함께 오른다. 30씩 받던 중 여유가 118이 되면 31, 32로 1씩 오른다. 50씩 받던 중 여유가 400이 되면 51, 52로 오르고 150주기째에 200씩이 된다. 측정값이 한쪽만 30이어도 둘 다 같은 값이다 집 한도 500, 집 전류 100, 케이블 320씩으로 두 대가 200씩 받던 중 A의 온도가 801이 된 그 주기에 A는 100, B는 200이다. A의 온도가 749가 되면 A만 101, 102로 올라 100주기째에 200이 되고 B는 내내 200이다. 집 한도 1000, 집 전류 600, 케이블 320씩, 남는 태양광 100에서 A만 태양광 모드이면 둘 다 100이고, 남는 태양광이 59나 0이면 둘 다 60이다. 둘 다 태양광 모드이면 남는 태양광 200에서 100씩, 100이나 0에서 60씩이다. A 267, B 133을 받던 중 A의 우선이 풀리면 그 주기부터 둘 다 133이고, 10주기 뒤에 134가 되어 주기마다 1씩 올라 200씩이 된다
- **출처:** REQ-3.3, REQ-3.4, REQ-3.5-A1, REQ-3.5-A2, REQ-3.3-A1, REQ-3.3-A4, REQ-3.3-A6, REQ-3.5-A7, REQ-3.5-A8, REQ-3.5-A11, REQ-3.5-A12, REQ-3.5-A15, REQ-3.5-A16, REQ-1.5, REQ-2.2, REQ-2.3, REQ-2.3-A1, REQ-2.2-A2, REQ-2.2-A8, REQ-2.2-A9, REQ-3.3-A7, REQ-3.5-A10, REQ-3.5-A18, REQ-3.5-A19, REQ-3.5-A21, REQ-3.5-A22, REQ-3.3-A9, REQ-3.5-A20, REQ-3.3-A14, REQ-2.4, REQ-2.4-A1, REQ-2.7, REQ-6.6, REQ-6.7, REQ-6.8, REQ-7.3, REQ-7.6, REQ-7.3-A1, REQ-7.3-A2, REQ-7.4-A1, REQ-7.6-A1, REQ-7.4-A3, REQ-3.3-A17, REQ-7.4-A6, REQ-7.4-A7, REQ-3.3-A15, REQ-7.7, REQ-7.7-A2, REQ-7.4-A9, REQ-8.3, REQ-3.5-A29

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RelayA and Sharing and not PrioOne` | `OfferA == min(PairOffer, min(OwnRampA, HotCapA))` | 조건부 증명 |
| C2 | `RelayB and Sharing and not PrioOne` | `OfferB == min(PairOffer, min(OwnRampB, HotCapB))` | 조건부 증명 |

### CHG-123 우선이 풀린 뒤 흐른 시간

충전 제어기는 매 주기에 `EvenTime`을, `PrioOne`이 참이면 0으로 아니면 직전 주기의 값보다 100ms 늘리되 1100에서 멈춘 값으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상시
- **근거:** 우선이던 차가 아직 줄이지 않았는데 다른 차를 올리면 집 한도를 넘는다
- **검증:** 시험: 우선이 걸린 커넥터가 있는 동안 0이고 다른 쪽으로 옮겨 가도 0이며, 우선이 걸린 커넥터가 없게 된 주기에 100, 9주기 뒤에 1000, 그다음부터 1100이다
- **출처:** REQ-8.3, REQ-3.3-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `EvenTime == (ms(0) if PrioOne else min(pre(EvenTime) + ms(100), ms(1100)))` | 조건부 증명 |

### CHG-120 우선이 걸린 쪽의 허용 전류

**Where** 커넥터 A와 B 각각의 경우, **While** `Relay`와 `Sharing`과 `Prio`가 참이고 상대 커넥터의 `Prio`가 거짓인 동안, 충전 제어기는 `Offer`를 `Share`(자기가 받을 수 있는 가장 큰 전류 `Cap`과, `Room`에서 상대의 몫, 곧 `Room`을 3으로 나누어 0.1A 아래를 버린 값과 상대의 `Cap` 가운데 작은 값을 뺀 값과, `JoinCap` 가운데 가장 작은 값)와, 올릴 수 있는 상한 `SplitRamp`(직전 주기에 충전 중이었다면 자기의 직전 주기의 `Offer`에 0.1A를 더한 값, 다만 상대 커넥터의 전류를 이번 주기에 낮추거나 낮춘 지 1초가 되지 않았으면(`HoldUp`) 더하지 않은 값)와, 자기의 `HotCap` 가운데 가장 작은 값과 같게 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 급한 차가 다른 차의 두 배 이상을 받아 먼저 찬다
- **검증:** 시험: 집 한도 500, 집 전류 100, 케이블 320씩으로 두 대가 200씩 받던 중 A의 우선 버튼을 누르면 그 주기에 A는 200 그대로, B는 100이다. A는 10주기 뒤에 201이 되어 주기마다 1씩 오르고 76주기 뒤에 267이 된다. B는 늘 A의 절반 이하로 따라 올라 77주기 뒤에 133이 된다. 여유 180이면 A 120, B 60이다. A의 케이블이 160이면 A는 160이다. B의 케이블이 100이면 A는 300, B는 100이다. 태양광 모드인 A에 우선을 걸면 남는 태양광이 0이어도 똑같다
- **출처:** REQ-8.3, REQ-8.4, REQ-8.5, REQ-1.5, REQ-2.2, REQ-2.3-A1, REQ-3.3-A1, REQ-6.6, REQ-8.3-A2, REQ-8.3-A3, REQ-8.3-A4, REQ-8.3-A5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RelayA and Sharing and PrioA and not PrioB` | `OfferA == min(ShareA, min(SplitRampA, HotCapA))` | 조건부 증명 |
| C2 | `RelayB and Sharing and PrioB and not PrioA` | `OfferB == min(ShareB, min(SplitRampB, HotCapB))` | 조건부 증명 |

### CHG-121 옆 차에 우선이 걸린 쪽의 허용 전류

**Where** 커넥터 A와 B 각각의 경우, **While** `Relay`와 `Sharing`이 참이고 `Prio`가 거짓이고 상대 커넥터의 `Prio`가 참인 동안, 충전 제어기는 `Offer`를 `Share`(자기가 받을 수 있는 가장 큰 전류 `Cap`과, `Room`에서 상대의 `PrioTop`을 뺀 값과, 상대가 케이블이나 온도 때문에 더 못 올라가는 때, 곧 상대의 `PrioNow`(상대의 `PrioTop`과 직전 주기의 `Offer` 가운데 작은 값)가 상대의 `Cap`과 같은 때가 아니면 상대의 `PrioNow`의 절반에서 0.1A 아래를 버린 값과 60(6A) 가운데 큰 값과, `JoinCap` 가운데 가장 작은 값)와, 올릴 수 있는 상한 `SplitRamp`(직전 주기에 충전 중이었다면 자기의 직전 주기의 `Offer`에 0.1A를 더한 값, 다만 상대 커넥터의 전류를 이번 주기에 낮추거나 낮춘 지 1초가 되지 않았으면(`HoldUp`) 더하지 않은 값)와, 자기의 `HotCap` 가운데 가장 작은 값과 같게 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 우선 쪽이 두 배 이상을 받게 하되, 우선 쪽이 더 받지 못하는 전류는 놀리지 않는다
- **검증:** 시험: 집 한도 500, 집 전류 100에서 케이블 160인 A와 케이블 320인 B가 160씩 받던 중 A의 우선을 걸면 A는 160 그대로이고 B는 그 주기에 161, 주기마다 1씩 올라 80주기째에 240이 된다. 케이블이 둘 다 320이고 A 267, B 133을 받던 중 A의 온도가 801이 된 그 주기에 A 133, B 133이고 B는 10주기 뒤부터 267까지 1씩 오른다. A의 온도가 749가 된 그 주기에 A 133, B 66이고 A는 10주기 뒤부터 오르며 A가 267이 될 때까지 B는 늘 A의 절반 이하이다. 여유 200에서 90씩 받던 중 A의 우선을 걸면 그 주기에 A 90, B 60이고, A는 10주기 뒤부터 1씩 오르며 A가 120이 될 때까지 B는 60이다. A 267, B 133을 받던 중 B의 우선을 걸면 그 주기에 A 66, B 133이고, B는 10주기 뒤부터 1씩 올라 267이 되고 A는 늘 B의 절반 이하로 따라 올라 133이 된다
- **출처:** REQ-8.3, REQ-8.4, REQ-1.5, REQ-1.6, REQ-2.2, REQ-2.3-A1, REQ-3.3-A1, REQ-6.6, REQ-7.3, REQ-8.3-A2, REQ-8.3-A3, REQ-8.3-A4, REQ-8.3-A5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RelayA and Sharing and PrioB and not PrioA` | `OfferA == min(ShareA, min(SplitRampA, HotCapA))` | 조건부 증명 |
| C2 | `RelayB and Sharing and PrioA and not PrioB` | `OfferB == min(ShareB, min(SplitRampB, HotCapB))` | 조건부 증명 |

### CHG-008 충전 중이 아닐 때 허용 전류

**Where** 커넥터 A와 B 각각의 경우, **While** `Relay`가 거짓인 동안, 충전 제어기는 `Offer`를 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 전기가 끊긴 동안 차가 전류를 쓰려 하지 않게 한다
- **검증:** 시험: 릴레이 출력이 0인 모든 주기에 전류 출력도 0이다
- **출처:** REQ-1.3, REQ-1.4, REQ-1.5, REQ-3.2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not RelayA` | `OfferA == dA(0)` | 조건부 증명 |
| C2 | `not RelayB` | `OfferB == dA(0)` | 조건부 증명 |

### CHG-009 충전 중 최소 전류

**Where** 커넥터 A와 B 각각의 경우, **While** `Relay`가 참인 동안, 충전 제어기는 `Offer`를 60(6A) 이상, 다만 `Rising`이 참이거나, `Sharing`이 참이면서 `Room`이 12A보다 작으면 30(3A) 이상으로 해야 한다

- **분류:** 제약 · 필수 · EARS 복합
- **근거:** 차들은 6A보다 낮은 전류로는 제대로 충전하지 못한다
- **검증:** 시험: 아래 예외를 뺀, 릴레이 출력이 1인 모든 주기에 전류 출력이 60 이상이다. 예외는 두 대로 나누는 중이고 여유가 120보다 작은 주기와, 6A보다 적게 받다가 1초에 1.0A씩 올라가는 주기이며, 그때도 30 이상이다. 여유가 120 이상이면 남는 태양광이 얼마이든, 올라가는 중이 아니면 60 이상이다
- **출처:** REQ-1.6, REQ-1.6-A1, REQ-3.2, REQ-3.5-A1, REQ-3.5-A2, REQ-3.5-A19, REQ-3.5-A21, REQ-3.5-A29, REQ-7.4-A9, REQ-7.4-A1, REQ-7.6-A1, REQ-7.4-A7, REQ-8.3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RelayA` | `OfferA >= dA(30)` | 조건부 증명 |
| C2 | `RelayB` | `OfferB >= dA(30)` | 조건부 증명 |
| C3 | `RelayA and not (Sharing and Room < dA(120)) and not RisingA` | `OfferA >= dA(60)` | 조건부 증명 |
| C4 | `RelayB and not (Sharing and Room < dA(120)) and not RisingB` | `OfferB >= dA(60)` | 조건부 증명 |

### CHG-010 차가 없을 때 표시

**Where** 커넥터 A와 B 각각의 경우, **While** `Car`가 `NoCar`인 동안, 충전 제어기는 `Lamp`를 `Dark`로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 복합
- **근거:** 비어 있는 충전기임을 보인다
- **검증:** 시험: 차 상태 0인 모든 주기에 표시등 0이다
- **출처:** REQ-3.2, REQ-5.4-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CarA == 'NoCar'` | `LampA == 'Dark'` | 조건부 증명 |
| C2 | `CarB == 'NoCar'` | `LampB == 'Dark'` | 조건부 증명 |

### CHG-011 다 찬 차의 완료 표시

**Where** 커넥터 A와 B 각각의 경우, **While** `Car`가 `Full`인 동안, 충전 제어기는 충전을 시작한 적이 있는지, 잠겨 있는지와 관계없이 `Lamp`를 `Done`으로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 복합
- **근거:** 다 찬 것을 사용자가 알아야 한다
- **검증:** 시험: 차 상태가 3이 된 그 주기부터 표시등 3이다. 충전하던 차가 다 차면 잠금 1인 채로 표시등 3이고, 시작한 카드를 대면 잠금 0, 표시등 3이다
- **출처:** REQ-1.3, REQ-3.2, REQ-5.5-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CarA == 'Full'` | `LampA == 'Done'` | 조건부 증명 |
| C2 | `CarB == 'Full'` | `LampB == 'Done'` | 조건부 증명 |

### CHG-012 충전 중 표시

**Where** 커넥터 A와 B 각각의 경우, **While** `Relay`가 참인 동안, 충전 제어기는 `Lamp`를 `Charging`으로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 복합
- **근거:** 충전이 시작된 것을 사용자가 알아야 한다
- **검증:** 시험: 릴레이 출력이 1인 모든 주기에 표시등 2이다
- **출처:** REQ-1.5-A4, REQ-3.2, REQ-3.5-A22, REQ-5.5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RelayA` | `LampA == 'Charging'` | 조건부 증명 |
| C2 | `RelayB` | `LampB == 'Charging'` | 조건부 증명 |

### CHG-013 기다리는 중 표시

**Where** 커넥터 A와 B 각각의 경우, **While** `Pending`이나 `Paused`나 `SchedWait`나 `LockWait`가 참이거나 `JoinLeft`가 0보다 큰 동안, 충전 제어기는 `Lamp`를 `Waiting`으로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 복합
- **근거:** 시작 버튼이 먹혔고 차의 준비나 집의 여유나 예약 시각을 기다리는 중이거나, 아직 잠겨 있어 빼면 안 됨을 보인다
- **검증:** 시험: 차 상태 1에서 카드를 대고 시작을 누른 그 주기부터 60초가 되기 전까지 표시등 4이다. 충전 중 집의 여유가 59가 된 그 주기부터 여유가 60이 되기 전까지도 4이다. 예약이 켜져 있고 카드로 인증된 커넥터는 차 상태가 1이나 2이면 시작 시각이 되기 전에도 4이고, 충전 중 끝 시각이 된 그 주기부터도 4이다. 충전 중 초과 전류로 끊기거나, 차 상태가 1로 바뀌거나, 쉬는 중에 시작을 새로 눌러 취소되면 잠금 1, 표시등 4이다. 주인이 예약 시간 안에 카드로 풀면 1이고, 끝 시각이 되면 4이다. 태양광에 맞추는 커넥터가 남는 태양광을 기다리는 동안과, 보통 차가 양보해 쉬는 동안에도 4이다
- **출처:** REQ-3.2, REQ-3.5-A20, REQ-3.5-A22, REQ-4.4-A2, REQ-4.4-A4, REQ-4.2-A12, REQ-5.5, REQ-5.5-A2, REQ-6.4-A3, REQ-7.4, REQ-7.4-A12, REQ-7.4-A14, REQ-8.3-A1, REQ-8.5-A1, REQ-8.5-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `PendingA or PausedA or JoinLeftA > ms(0)` | `LampA == 'Waiting'` | 조건부 증명 |
| C2 | `PendingB or PausedB or JoinLeftB > ms(0)` | `LampB == 'Waiting'` | 조건부 증명 |
| C3 | `SchedWaitA` | `LampA == 'Waiting'` | 조건부 증명 |
| C4 | `SchedWaitB` | `LampB == 'Waiting'` | 조건부 증명 |
| C5 | `LockWaitA` | `LampA == 'Waiting'` | 조건부 증명 |
| C6 | `LockWaitB` | `LampB == 'Waiting'` | 조건부 증명 |

### CHG-014 완료 표시 유지

**Where** 커넥터 A와 B 각각의 경우, **While** `Car`가 `NotReady`이고 `Pending`과 `Paused`가 모두 거짓이고 직전 주기의 `Lamp`가 `Done`이었던 동안, 충전 제어기는 `Lamp`를 `Done`으로 유지해야 한다

- **분류:** 인터페이스 · 필수 · EARS 복합
- **근거:** 다 찬 차가 준비 안 됨으로 바뀌어도 사용자가 끝난 것을 알 수 있어야 한다
- **검증:** 시험: 표시등 3에서 차 상태가 3에서 1로 바뀌면 3이고, 카드로 인증된 커넥터에서 시작을 새로 누르면 4, 상태가 2가 되면 1(잠겨 있으면 4), 차를 빼면 0이 된다
- **출처:** REQ-1.3, REQ-3.2, REQ-4.4-A3, REQ-5.5-A1, REQ-5.5-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CarA == 'NotReady' and not PendingA and not PausedA and PriorLampA == 'Done'` | `LampA == 'Done'` | 조건부 증명 |
| C2 | `CarB == 'NotReady' and not PendingB and not PausedB and PriorLampB == 'Done'` | `LampB == 'Done'` | 조건부 증명 |

### CHG-015 준비 안 된 차의 꽂혀 있음 표시

**Where** 커넥터 A와 B 각각의 경우, **While** `Car`가 `NotReady`이고 `Pending`과 `Paused`와 `SchedWait`와 `Lock`이 모두 거짓이고 직전 주기의 `Lamp`가 `Done`이 아니었던 동안, 충전 제어기는 `Lamp`를 `Plugged`로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 복합
- **근거:** 차는 꽂혀 있지만 충전하거나 기다리고 있지 않음을 보인다
- **검증:** 시험: 차 상태 1에서 시작을 누르기 전, 잠기지 않은 커넥터에서 기다림이 취소된 그 주기에 표시등 1이다
- **출처:** REQ-1.2-A5, REQ-2.6-A7, REQ-2.6-A13, REQ-3.2, REQ-3.5-A22, REQ-3.5-A17, REQ-4.4-A2, REQ-4.4-A4, REQ-5.5, REQ-5.5-A2, REQ-4.2-A12

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CarA == 'NotReady' and not PendingA and not PausedA and not SchedWaitA and not LockA and PriorLampA != 'Done'` | `LampA == 'Plugged'` | 조건부 증명 |
| C2 | `CarB == 'NotReady' and not PendingB and not PausedB and not SchedWaitB and not LockB and PriorLampB != 'Done'` | `LampB == 'Plugged'` | 조건부 증명 |

### CHG-027 요구하지만 충전하지 않는 차의 표시

**Where** 커넥터 A와 B 각각의 경우, **While** `Car`가 `Request`이고 `Relay`와 `Paused`와 `SchedWait`와 `Lock`이 모두 거짓이고 `JoinLeft`가 0인 동안, 충전 제어기는 직전 주기의 표시와 관계없이 `Lamp`를 `Plugged`로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 복합
- **근거:** 충전하거나 기다리고 있지 않아 카드를 대고 시작을 눌러야 함을 보인다
- **검증:** 시험: 예약이 꺼진 커넥터에서 충전 중 인증된 카드를 댄 그 주기, 잠기지 않은 완료된 차의 상태가 2로 바뀐 그 주기, 예약이 켜져 있어도 카드를 댄 적이 없는 동안 표시등 1이다
- **출처:** REQ-1.3-A2, REQ-1.5-A3, REQ-2.6-A7, REQ-2.6-A13, REQ-3.2, REQ-3.5-A22, REQ-4.4-A2, REQ-4.4-A4, REQ-4.2-A12, REQ-5.5, REQ-5.5-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CarA == 'Request' and not RelayA and not PausedA and not SchedWaitA and not LockA and JoinLeftA == ms(0)` | `LampA == 'Plugged'` | 조건부 증명 |
| C2 | `CarB == 'Request' and not RelayB and not PausedB and not SchedWaitB and not LockB and JoinLeftB == ms(0)` | `LampB == 'Plugged'` | 조건부 증명 |

### CHG-016 전원이 들어올 때의 처음 상태

**When** 전원이 들어와 `ctrl_init`이 불리면, 충전 제어기는 이전 상태와 관계없이 두 커넥터 모두 `Relay`, `Pending`, `Paused`, `BeenOn`, `LongRest`, `StopHeld`, `HoldLive`, `NeedPress`, `BeenFull`, `Skip`, `WasOpen`, `SchedHold`, `Stopped`, `Lock`, `NeedReset`, `Hot`, `HeatLow`, `Missed`, `SunOnly`, `Prio`, `Back`을 거짓, `Offer`, `WaitTime`, `OverTime`, `RoomTime`, `JoinLeft`, `RefillLeft`, `User`, `Owner`, `ClearTime`, `FaultCount`, `ShortTime`, `SunTime`, `AuthAge`, `Extra`와 두 커넥터가 함께 쓰는 `LastLoad`, `CardHeld`, `CardOff`, `CardWait`, `CardAge`, `CardClock`, `ClockHeld`, `GapLeft`를 0, `CardMsg`를 `NoMsg`로, `LowerAge`를 5100, `BadTime`을 60100, `BackAge`를 -100, `EvenTime`을 1100, `PauseAge`와 `PrevPauseAge`를 3600100, `Lamp`를 `Dark`, `Fault`를 `NoFault`, `HotCap`을 320, `StartHeld`와 `PrioHeld`와 함께 쓰는 `ResetHeld`를 참으로 해야 한다

- **분류:** 안전 · 필수 · EARS 이벤트
- **근거:** 기록에 없는 충전이 사람이 없는 곳에서 저절로 시작되지 않게 하고, 늘 같은 상태에서 계산을 시작하게 한다
- **검증:** 시험: `saved_ok`가 0이면, 충전 중 `ctrl_init`을 다시 부른 뒤 차 상태가 2이고 시작 버튼이 계속 눌려 있어도 다음 주기의 릴레이가 0이고 표시등은 1이다. 다른 `saved_` 값이 무엇이든 같다. 그 주기부터 잠금도 0이다. 예약 시간 안에 다시 불러도 저절로 시작하지 않고, 등록된 카드를 대면 바로 충전한다. 카드를 대지 않으면 다음 예약 시간에도 시작하지 않는다
- **출처:** REQ-1.2-A2, REQ-2.2-A2, REQ-3.2, REQ-5.2, REQ-7.6-A2, REQ-8.1, REQ-9.2

**계약 없음 (증명 대상 아님):** 사전에 적은 처음 값으로 증명하므로 단계마다의 계약이 없다. `ctrl_init`에는 출력 인자가 없어 첫 `ctrl_step` 전의 실제 출력은 호출하는 쪽이 맡는다

### CHG-033 집에 여유가 모자라거나 알 수 없으면 끊음

**Where** 커넥터 A와 B 각각의 경우, **If** `RoomOk`가 거짓이면, 충전 제어기는 시작 버튼이나 차의 상태와 관계없이 같은 주기에 `Relay`를 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 복합
- **근거:** 남는 전류가 6A도 안 되거나 알 수 없으면 끊어야 집 한도를 지킨다. 두 대일 때도 기준은 12A가 아니라 6A이다
- **검증:** 시험: 집 한도 500에서 충전 중 집 전류가 440이면 릴레이 1, 441이 된 그 주기에 0이다. 집 전류가 이상한 값(-1, 1001, 32비트 정수의 가장 작은 값이나 가장 큰 값)으로 이어지면 600번째 주기(60.0초)까지 1이고 601번째 주기에 0이다. 켜진 뒤 정상값이 한 번도 없었으면 시작을 눌러도 0이다. 두 대가 충전 중이면 여유 60까지 둘 다 1이고, 59가 된 그 주기에 둘 다 0이다. 집 한도 50, 집 전류 140이면 한도를 200으로 보아 1이고, 141이면 0이다
- **출처:** REQ-2.2, REQ-2.5, REQ-2.7, REQ-2.2-A2, REQ-3.2, REQ-2.2-A8, REQ-2.2-A9, REQ-4.4-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not RoomOk` | `not RelayA` | 조건부 증명 |
| C2 | `not RoomOk` | `not RelayB` | 조건부 증명 |

### CHG-034 여유나 태양광이 모자라거나 옆 차에 양보하거나 고장이 났거나 정전 뒤 5분이 안 됐으면 쉬기 시작

**Where** 커넥터 A와 B 각각의 경우, **While** 직전 주기의 `Paused`가 거짓이고 `Want`가 참인 동안, **If** `GoOk`가 거짓이면, 충전 제어기는 같은 주기에 `Paused`를 참으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 사람이 시작한 충전을 기억해야 여유가 생겼을 때 저절로 이어 갈 수 있다
- **검증:** 시험: 차 상태 2, 여유 59에서 시작을 눌렀다 떼면 릴레이 0, 표시등 4이다. 충전 중 여유가 59가 된 주기도 같다. 두 대가 충전 중 여유가 59가 된 그 주기에 두 표시등이 모두 4이다 충전 중 누설이 1이 된 주기에 릴레이 0, 잠금 0, 고장 표시 1, 표시등 4이다. 고장 중에 카드를 대고 시작을 눌러도 표시등 4이다. 태양광에 맞추는 커넥터에서 남는 태양광 59일 때 시작을 누르거나, 충전 중 모자란 시간이 합쳐서 6001번째 주기가 되면 그 주기에 릴레이 0, 표시등 4이고, 충전하던 커넥터는 잠금 1이다
- **출처:** REQ-2.5, REQ-2.6, REQ-2.7, REQ-2.2-A2, REQ-3.2, REQ-3.5-A9, REQ-4.4-A1, REQ-6.4, REQ-7.4, REQ-7.6, REQ-7.4-A3, REQ-7.4-A6, REQ-7.4-A11, REQ-7.7-A3, REQ-8.3, REQ-8.3-A1, REQ-9.4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not PriorPausedA and WantA and not GoOkA` | `PausedA` | 조건부 증명 |
| C2 | `not PriorPausedB and WantB and not GoOkB` | `PausedB` | 조건부 증명 |

### CHG-048 이을 때까지 계속 쉼

**Where** 커넥터 A와 B 각각의 경우, **While** `PreWait`가 참이고 `RestCancel`과 `Expire`와 `StopOn`과 `Closed`가 거짓인 동안, **If** `Car`가 `NotReady`이거나, 직전 주기의 `Paused`가 참이고 `Car`가 `Request`인데 `ResumeOk`가 거짓이면, 충전 제어기는 같은 주기에 `Paused`를 참으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 쉬는 동안 차가 준비 안 됨으로 바뀌어도 사람이 다시 누르지 않고 충전이 이어져야 한다
- **검증:** 시험: 여유 59에서 쉬던 차는 10분이 지나도 표시등 4이다. 쉬던 차의 상태가 1로 바뀌어도 표시등 4이고, 몇 시간 뒤라도 기준을 채운 상태에서 2가 되면 그 주기에 릴레이 1이 된다. 충전하다가 쉬던 차와 아직 한 번도 충전하지 못한 차가 모두 같다. 아직 충전하지 못한 차에서는 시작을 다시 눌러도 표시등 4이고 세던 10초도 그대로 이어진다
- **출처:** REQ-2.5, REQ-2.6, REQ-2.6-A1, REQ-2.6-A2, REQ-2.6-A4, REQ-2.6-A5, REQ-3.2, REQ-3.5-A4, REQ-2.6-A14, REQ-3.5-A20, REQ-2.7, REQ-4.3, REQ-4.5, REQ-5.6, REQ-5.2-A9, REQ-6.4, REQ-7.4, REQ-7.4-A2, REQ-7.4-A10

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RestKeepA` | `PausedA` | 조건부 증명 |
| C2 | `RestKeepB` | `PausedB` | 조건부 증명 |

### CHG-035 여유와 태양광과 고장의 기준을 채우면 저절로 충전

**Where** 커넥터 A와 B 각각의 경우, **While** 직전 주기의 `Paused`가 참이고 `Car`가 `Request`이고 `RestCancel`과 `Expire`와 `Closed`와 `JoinHold`가 거짓인 동안, **When** `ResumeOk`가 참이면, 곧 여유 6A 이상이 10초 이어졌고 1시간 안에 세 번째로 쉰 때부터는 쉬기 시작한 지 5분도 지났으며 고장 표시가 없고, 정전에서 돌아온 뒤 5분을 기다리는 중도 아니고, 태양광에 맞추는 커넥터이면 쓸 태양광이 넉넉한 것(`SunEnough`)도 60초 이어졌고, 양보할 때도 아니면, 충전 제어기는 같은 주기에 `Relay`를 참으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 여유가 생겼을 때 사람이 다시 누르지 않아도 충전이 이어져야 한다
- **검증:** 시험: 1시간 안에 충전하다가 쉰 것이 두 번 이하인 때의 기준이다. 여유 59로 쉬던 중 버튼을 누르지 않아도, 여유가 60이 된 주기부터 세어 99번째 주기까지 릴레이 0, 100번째 주기에 릴레이 1, 전류 출력 60, 표시등 2가 된다. 처음부터 여유가 없어 기다리던 차도 같다. 두 대가 쉬던 중 여유가 100이 되면 100번째 주기에 둘 다 1, 50씩이 된다. 두 대가 쉬던 중 A만 1시간 안의 세 번째 쉼이면, 여유가 400이 된 뒤 100번째 주기에 B는 1, 320이 되고, A는 쉰 지 5분이 될 때까지 0이다 충전 중 누설이 났다가 0으로 읽힌 첫 주기부터 세어 600번째 주기까지 릴레이 0, 고장 표시 1이고, 601번째 주기에 버튼과 카드 없이 릴레이 1, 잠금 1, 고장 표시 0이다. 태양광에 맞추는 커넥터가 쉬던 중 남는 태양광이 60이 되면 599번째 주기까지 0, 600번째 주기에 1이다. 쉬던 중 남는 태양광이 0인 채로 태양광 모드를 끄면 여유가 넉넉했을 때 그 주기에 1이다. 쉬던 중 남는 태양광이 0인 채로 우선을 걸어도 여유가 넉넉했을 때 그 주기에 1이다. 정전 전에 충전하던 차는 전기가 돌아온 첫 주기를 0초로 셀 때 299.9초까지 0이고 300.0초인 주기에 1이다. 300초가 되기 전에 여유 6A 이상이 10초 이어지지 않았으면 이어진 지 10초가 된 주기에 1이다
- **출처:** REQ-2.4, REQ-2.6, REQ-2.7, REQ-2.6-A1, REQ-2.6-A4, REQ-2.6-A6, REQ-2.2-A2, REQ-2.6-A2, REQ-3.2, REQ-3.5-A3, REQ-3.5-A4, REQ-3.5-A7, REQ-3.5-A13, REQ-3.5-A15, REQ-3.5-A20, REQ-3.5-A22, REQ-4.5, REQ-4.4-A1, REQ-3.5-A27, REQ-6.4, REQ-6.4-A1, REQ-7.4, REQ-7.5, REQ-7.4-A5, REQ-7.3-A2, REQ-7.4-A3, REQ-7.4-A2, REQ-7.4-A1, REQ-8.3, REQ-8.5, REQ-8.1-A3, REQ-9.2, REQ-9.4, REQ-9.2-A4, REQ-9.5-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `PriorPausedA and CarA == 'Request' and not RestCancelA and not ExpireA and not ClosedA and ResumeOkA and not JoinHoldA` | `RelayA` | 조건부 증명 |
| C2 | `PriorPausedB and CarB == 'Request' and not RestCancelB and not ExpireB and not ClosedB and ResumeOkB and not JoinHoldB` | `RelayB` | 조건부 증명 |

### CHG-054 충전 중인 상대 커넥터를 먼저 낮추고 1초 기다림

**Where** 커넥터 A와 B 각각의 경우, **If** `JoinNew`가 참이면, 충전 제어기는 같은 주기에 `JoinLeft`를 1000으로 해야 한다

- **분류:** 안전 · 필수 · EARS 복합
- **근거:** 두 커넥터의 전류가 겹쳐 집 한도를 넘지 않게, 충전 중인 차가 줄일 시간을 준다
- **검증:** 시험: 여유 400에서 A가 320으로 충전 중에 B의 시작을 누르면 그 주기에 A는 200, B는 릴레이 0, 표시등 4이고, 9주기 뒤까지 B는 0, 10주기 뒤에 B가 1, 200이 된다. 쉬던 B가 10초를 채워 이을 때와, 기다리던 B의 차가 준비되어 시작할 때도 같다. 집 전류가 잠깐 350이 되어 A가 150으로 낮아졌다가 여유가 400으로 돌아온 뒤, 낮춘 지 5초 이하인 때 B의 시작을 누르면 A의 전류가 몫 200보다 작아도 B는 10주기 뒤에 붙는다. 여유 400, 남는 태양광 100에서 보통 차 A가 320으로 충전 중에 태양광 모드인 B의 시작을 누르면 그 주기에 A는 100, B는 0이고 10주기 뒤에 B가 100이다
- **출처:** REQ-3.3-A1, REQ-3.5-A2, REQ-3.3-A6, REQ-3.5-A7, REQ-3.5-A12, REQ-3.5-A16, REQ-3.3-A9, REQ-3.5-A20, REQ-3.5-A22, REQ-3.5-A28, REQ-7.3-A1, REQ-8.3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `JoinNewA` | `JoinLeftA == ms(1000)` | 조건부 증명 |
| C2 | `JoinNewB` | `JoinLeftB == ms(1000)` | 조건부 증명 |

### CHG-055 둘이 함께 이을 때 B는 10초 뒤에 붙임

**If** `JoinLate`가 참이면, 충전 제어기는 커넥터 B의 `JoinLeftB`를, `PrioB`가 거짓이면 10000으로 참이면 1000으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 여유가 돌아온 순간 두 커넥터가 한꺼번에 붙지 않게 한다
- **검증:** 시험: 두 대가 쉬던 중 여유가 400이 되면 100번째 주기에 A가 1, 320이 되고 B는 0, 표시등 4이다. 그로부터 90주기 뒤에 A가 200으로 낮아지고, 100주기 뒤에 B가 1, 200이 된다. 여유가 119이면 100번째 주기에 둘 다 1, 59씩이다
- **출처:** REQ-3.5-A4, REQ-3.5-A20, REQ-3.5-A22, REQ-3.5-A27, REQ-8.1, REQ-8.1-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `JoinLate` | `JoinLeftB == (ms(1000) if PrioB else ms(10000))` | 조건부 증명 |

### CHG-056 차례를 기다리는 시간 줄이기

**Where** 커넥터 A와 B 각각의 경우, **While** `JoinKeep`이 참인 동안, 충전 제어기는 `JoinLeft`를 직전 주기의 값보다 100ms 줄이되, `Prio`가 참이고 직전 주기의 `Back`이 거짓이면 1000보다 크지 않게 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 정해진 시간 뒤에 붙이려면 남은 시간을 알아야 한다
- **검증:** 시험: 1초를 기다리는 동안 주기마다 1000, 900, …, 100이 된다. 그동안 집의 여유가 바뀌어 A의 허용 전류가 또 낮아져도 이어서 센다. 다 찼던 A가 10분 차례를 기다리는 중에 A의 우선을 걸면 그 주기에 1000이 되고 10주기 뒤에 릴레이 1이다. 정전 뒤 1분 간격을 기다리는 B의 우선을 걸어도 남은 시간은 주기마다 100씩만 준다
- **출처:** REQ-3.3-A1, REQ-3.5-A4, REQ-3.5-A2, REQ-3.3-A9, REQ-3.5-A12, REQ-3.3-A6, REQ-3.5-A22, REQ-3.5-A20, REQ-3.5-A26, REQ-3.5-A27, REQ-5.2-A9, REQ-8.1, REQ-8.1-A3, REQ-9.4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `JoinKeepA` | `JoinLeftA == (min(pre(JoinLeftA) - ms(100), ms(1000)) if PrioA and not PriorBackA else pre(JoinLeftA) - ms(100))` | 조건부 증명 |
| C2 | `JoinKeepB` | `JoinLeftB == (min(pre(JoinLeftB) - ms(100), ms(1000)) if PrioB and not PriorBackB else pre(JoinLeftB) - ms(100))` | 조건부 증명 |

### CHG-057 차례를 기다리지 않는 때

**Where** 커넥터 A와 B 각각의 경우, **While** `JoinHold`가 거짓인 동안, 충전 제어기는 `JoinLeft`를 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 다음에 붙을 때 처음부터 다시 정하기 위해서이다
- **검증:** 시험: 차례를 기다리는 중에 정지를 누르거나(잠기지 않은 때), 인증된 카드를 대거나, 충전하다가 쉰 요청에서 시작을 새로 누르거나, 차가 빠지거나, 여유가 59가 되면 그 주기에 0이 된다
- **출처:** REQ-3.3-A1, REQ-3.5-A4, REQ-3.5-A20, REQ-3.5-A22, REQ-5.6-A3, REQ-5.2-A9

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not JoinHoldA` | `JoinLeftA == ms(0)` | 조건부 증명 |
| C2 | `not JoinHoldB` | `JoinLeftB == ms(0)` | 조건부 증명 |

### CHG-058 차례를 기다리는 동안 붙이지 않음

**Where** 커넥터 A와 B 각각의 경우, **While** `JoinHold`가 참인 동안, 충전 제어기는 `Relay`를 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 복합
- **근거:** 상대 커넥터의 전류를 낮출 시간을 지켜야 집 한도를 넘지 않는다
- **검증:** 시험: 1초를 기다리는 동안 시작을 다시 눌러도 앞당겨 붙지 않는다
- **출처:** REQ-3.3-A1, REQ-3.5-A2, REQ-3.5-A4, REQ-3.3-A9, REQ-3.5-A12, REQ-3.3-A6, REQ-3.5-A22, REQ-3.5-A20, REQ-3.5-A26, REQ-3.5-A27

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `JoinHoldA` | `not RelayA` | 조건부 증명 |
| C2 | `JoinHoldB` | `not RelayB` | 조건부 증명 |

### CHG-059 차례가 되면 붙임

**Where** 커넥터 A와 B 각각의 경우, **While** 직전 주기의 `JoinLeft`가 0보다 크고 `Want`와 `GoOk`가 참인 동안, **If** `JoinKeep`이 거짓이면, 충전 제어기는 같은 주기에 `Relay`를 참으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 기다림이 끝나면 두 대가 함께 충전해야 한다
- **검증:** 시험: `JoinLeft`가 100이던 다음 주기에 릴레이가 1이 된다. 차례를 기다리는 중에 상대 커넥터를 주인이 멈추거나 차가 빠지거나 다 차면 남은 시간을 기다리지 않고 그 주기에 1이 되어 혼자일 때의 전류를 받는다
- **출처:** REQ-3.3-A1, REQ-3.5-A2, REQ-3.5-A4, REQ-3.5-A7, REQ-3.5-A12, REQ-3.3-A6, REQ-3.5-A16, REQ-3.5-A20, REQ-3.5-A22, REQ-3.3-A9, REQ-3.5-A26, REQ-3.5-A27, REQ-6.2, REQ-6.4, REQ-7.4, REQ-7.4-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(JoinLeftA) > ms(0) and WantA and GoOkA and not JoinKeepA` | `RelayA` | 조건부 증명 |
| C2 | `pre(JoinLeftB) > ms(0) and WantB and GoOkB and not JoinKeepB` | `RelayB` | 조건부 증명 |

### CHG-049 기준을 못 채우거나 취소되면 잇지 않음

**Where** 커넥터 A와 B 각각의 경우, **While** 직전 주기의 `Paused`가 참이고 `ResumeOk`가 거짓이거나, `RestCancel`이 참인 동안, 충전 제어기는 `Relay`를 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 복합
- **근거:** 여유가 오르내릴 때 릴레이가 자주 붙었다 떨어져 상하지 않게 하고, 취소하거나 주인이 멈춘 충전이 이어지지 않게 한다
- **검증:** 시험: 1시간 안에 충전하다가 쉰 것이 두 번 이하이면, 쉬던 중 여유 60이 99주기 이어지다 한 주기 59가 되면 10초를 다시 센다. 다시 60이 된 주기부터 세어 99번째까지 릴레이 0이고 100번째에 1이다. 1시간 안에 세 번째로 충전하다가 쉰 때는 여유가 10초 이어져도 쉬기 시작한 지 299.9초까지 0이고 300.0초에 1이 된다. 태양광에 맞추는 커넥터가 쉬던 중 남는 태양광 60이 599주기 이어지다 한 주기 59가 되면 60초를 다시 센다
- **출처:** REQ-2.6-A1, REQ-2.6-A4, REQ-2.2-A2, REQ-2.6-A11, REQ-2.6-A13, REQ-3.2, REQ-3.5-A4, REQ-2.6-A14, REQ-3.5-A20, REQ-3.5-A22, REQ-2.6-A6, REQ-3.5-A3, REQ-5.6-A2, REQ-5.6-A1, REQ-7.4-A5, REQ-6.5-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `(PriorPausedA and not ResumeOkA) or RestCancelA` | `not RelayA` | 조건부 증명 |
| C2 | `(PriorPausedB and not ResumeOkB) or RestCancelB` | `not RelayB` | 조건부 증명 |

### CHG-036 쉬는 상태가 아닌 때

**Where** 커넥터 A와 B 각각의 경우, **If** `Relay`나 `OverCut`이나 `StopHeld`가 참이거나, `JoinLeft`가 0보다 크거나, `RestStart`와 `RestKeep`이 모두 거짓이면, 충전 제어기는 같은 주기에 `Paused`를 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 복합
- **근거:** 끝난 충전이나 사람이 시작하지 않은 충전이 여유가 생겼을 때 저절로 시작되면 안 된다
- **검증:** 시험: 아직 충전하지 못하고 쉬는 중에 정지를 누른 그 주기에 표시등 1이 되고, 시작을 누른 채였더라도 정지를 뗀 뒤 여유가 생겨도 시작을 새로 누르기 전까지 릴레이 0이다. 충전하다가 쉬는 중에 시작을 새로 누른 그 주기에는 표시등 4인 채로 요청이 취소되고, 그 시작을 계속 누르고 있거나 떼어도, 여유가 생겨도 0이다. 쉬는 중에 차 상태가 0이나 3이 되었다가 2가 된 때도 0이다
- **출처:** REQ-2.5, REQ-2.6, REQ-1.5-A1, REQ-2.6-A3, REQ-2.6-A7, REQ-2.6-A11, REQ-2.6-A13, REQ-3.2, REQ-3.5-A9, REQ-2.6-A14, REQ-3.5-A20, REQ-3.3-A8, REQ-3.5-A22, REQ-2.2-A1, REQ-4.5-A6, REQ-5.6-A2, REQ-5.6-A3, REQ-5.2-A9, REQ-7.4-A2, REQ-7.4-A10, REQ-6.5-A2, REQ-9.2-A4, REQ-9.5-A1, REQ-9.2-A7

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `OverCutA` | `not PausedA` | 조건부 증명 |
| C2 | `OverCutB` | `not PausedB` | 조건부 증명 |
| C3 | `RelayA` | `not PausedA` | 조건부 증명 |
| C4 | `RelayB` | `not PausedB` | 조건부 증명 |
| C5 | `StopHeldA` | `not PausedA` | 조건부 증명 |
| C6 | `StopHeldB` | `not PausedB` | 조건부 증명 |
| C7 | `JoinLeftA > ms(0)` | `not PausedA` | 조건부 증명 |
| C8 | `JoinLeftB > ms(0)` | `not PausedB` | 조건부 증명 |
| C9 | `not RestStartA and not RestKeepA` | `not PausedA` | 조건부 증명 |
| C10 | `not RestStartB and not RestKeepB` | `not PausedB` | 조건부 증명 |

### CHG-037 집 전체 전류 한도

**While** 어느 커넥터든 `Relay`가 참인 동안, 충전 제어기는 `LastLoad`와 두 커넥터의 `Offer`를 모두 더한 값을 `Limit`(`HomeLimit`이 100(10.0A) 이상이면 그 값, 100보다 작으면 200(20.0A)) 이하로 해야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 집 전체 전류가 한도를 넘으면 차단기가 떨어진다
- **검증:** 시험: 입력을 어떻게 바꾸어도 릴레이 출력이 1인 모든 주기에, 마지막으로 읽은 집 전류의 정상값과 전류 출력의 합이 집 한도 이하이다. 두 대가 함께 충전할 때는 두 커넥터의 전류 출력을 모두 더한다. 집 한도가 100보다 작게 들어온 주기에는 200과 견준다
- **출처:** REQ-2.2, REQ-2.2-A2, REQ-3.2, REQ-2.2-A8, REQ-2.2-A9, REQ-3.3-A18, REQ-7.3-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RelayA or RelayB` | `LastLoad + OfferA + OfferB <= Limit` | 조건부 증명 |

### CHG-039 집 전류의 정상값 기억

**While** `LoadOk`가 참인 동안, 충전 제어기는 `LastLoad`를 이번 주기의 `HomeLoad`와 같게 하고 `BadTime`을 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 센서가 이상할 때 쓸 마지막 정상값과 그 뒤 흐른 시간이 필요하다
- **검증:** 시험: 집 전류 0과 1000은 정상값으로 받고, 정상값이 한 번 읽히면 60초를 처음부터 다시 센다
- **출처:** REQ-2.2-A2, REQ-2.2-A7

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `LoadOk` | `LastLoad == HomeLoad and BadTime == ms(0)` | 조건부 증명 |

### CHG-040 집 전류 값이 이상한 시간 세기

**While** `LoadOk`가 거짓인 동안, 충전 제어기는 `LastLoad`를 직전 주기의 값으로 유지하고 `BadTime`을 직전 주기의 값보다 100ms 늘리되 60100에서 멈춰야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 60초가 넘도록 정상값이 없으면 더 믿을 수 없다
- **검증:** 시험: 집 전류 100 다음에 -1이 이어지면 100으로 계산하고, 첫 -1 주기에 100ms, 600번째에 60000ms이다. 1001도 같다
- **출처:** REQ-2.2-A2, REQ-2.2-A7

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not LoadOk` | `LastLoad == pre(LastLoad) and BadTime == min(pre(BadTime) + ms(100), ms(60100))` | 조건부 증명 |

### CHG-041 여유가 이어진 시간 세기

**Where** 커넥터 A와 B 각각의 경우, **While** 직전 주기의 `Paused`와 이번 주기의 `RoomOk`가 모두 참이고 `Yield`와 `Give`가 거짓인 동안, 충전 제어기는 `RoomTime`을 직전 주기의 값보다 100ms 늘리되 10000에서 멈춰야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 여유가 10초 이어졌는지 알아야 이을 때를 정할 수 있다
- **검증:** 시험: 쉬던 중 여유가 60이 된 주기에 100ms, 100번째 주기에 10000ms이다. 상대 커넥터가 충전 중이거나 쉬고 있어도 여유 60부터 똑같이 센다
- **출처:** REQ-2.6-A1, REQ-3.2, REQ-3.5-A3, REQ-3.5-A4, REQ-7.4-A3, REQ-8.3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `PriorPausedA and RoomOk and not YieldA and not GiveA` | `RoomTimeA == min(pre(RoomTimeA) + ms(100), ms(10000))` | 조건부 증명 |
| C2 | `PriorPausedB and RoomOk and not YieldB and not GiveB` | `RoomTimeB == min(pre(RoomTimeB) + ms(100), ms(10000))` | 조건부 증명 |

### CHG-042 여유가 이어진 시간 되돌리기

**Where** 커넥터 A와 B 각각의 경우, **While** 직전 주기의 `Paused`나 이번 주기의 `RoomOk`가 거짓이거나 `Yield`나 `Give`가 참인 동안, 충전 제어기는 `RoomTime`을 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 여유가 중간에 끊기면 10초를 처음부터 다시 세야 한다
- **검증:** 시험: 여유 60이 99주기 이어진 뒤 한 주기 59이면 0이 된다
- **출처:** REQ-2.6-A1, REQ-3.2, REQ-3.5-A3, REQ-3.5-A4, REQ-7.4-A3, REQ-8.3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not PriorPausedA or not RoomOk or YieldA or GiveA` | `RoomTimeA == ms(0)` | 조건부 증명 |
| C2 | `not PriorPausedB or not RoomOk or YieldB or GiveB` | `RoomTimeB == ms(0)` | 조건부 증명 |

### CHG-043 충전하다가 쉬기 시작한 때 기록

**Where** 커넥터 A와 B 각각의 경우, **When** `ChargeRest`가 참이면, 곧 처음부터 기다리던 것이 아니라 충전하다가 집의 여유가 모자라거나 알 수 없어, 또는 태양광 차나 우선이 걸린 차에 양보하느라 쉬기 시작하면, 충전 제어기는 `PauseAge`를 0으로 하고, `PrevPauseAge`를 직전 주기의 `PauseAge`에 100ms를 더한 값으로 하되 3600100을 넘지 않게 하고, `LongRest`를 직전 주기의 `PrevPauseAge`에 100ms를 더한 값이 1시간 이하이면 참으로 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 앞의 두 번이 1시간 안이었는지 알아야 세 번째인지 가릴 수 있다
- **검증:** 시험: 같은 차가 0분, 20분, 40분에 충전하다가 쉬기 시작하면 세 번째에 `LongRest`가 참이다. 0분, 20분, 61분이면 거짓이다. 0분, 20분, 40분, 70분이면 네 번째도 참이다. 처음부터 여유가 없어 기다린 것은 세지 않는다
- **출처:** REQ-2.6-A1, REQ-2.6-A9, REQ-2.6-A10, REQ-3.2, REQ-3.5-A6, REQ-3.5-A4, REQ-4.4-A1, REQ-6.4, REQ-7.4-A3, REQ-3.3-A18, REQ-8.3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `ChargeRestA` | `PauseAgeA == ms(0) and PrevPauseAgeA == min(pre(PauseAgeA) + ms(100), ms(3600100)) and iff(LongRestA, pre(PrevPauseAgeA) + ms(100) <= ms(3600000))` | 조건부 증명 |
| C2 | `ChargeRestB` | `PauseAgeB == ms(0) and PrevPauseAgeB == min(pre(PauseAgeB) + ms(100), ms(3600100)) and iff(LongRestB, pre(PrevPauseAgeB) + ms(100) <= ms(3600000))` | 조건부 증명 |

### CHG-044 쉬기 시작한 뒤의 시간 세기

**Where** 커넥터 A와 B 각각의 경우, **While** `ChargeRest`가 거짓이고 `Car`가 `NoCar`가 아닌 동안, 충전 제어기는 `PauseAge`와 `PrevPauseAge`를 각각 직전 주기의 값보다 100ms 늘리되 3600100에서 멈춰야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 5분과 1시간을 재야 한다
- **검증:** 시험: 충전하다가 쉬기 시작한 주기에 `PauseAge`는 0이고 3000주기 뒤에 300000이다. 같은 차가 꽂혀 있으면 충전 중이거나 멈춘 때도 계속 는다
- **출처:** REQ-2.6-A1, REQ-2.6-A10, REQ-3.2, REQ-3.5-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not ChargeRestA and CarA != 'NoCar'` | `PauseAgeA == min(pre(PauseAgeA) + ms(100), ms(3600100)) and PrevPauseAgeA == min(pre(PrevPauseAgeA) + ms(100), ms(3600100))` | 조건부 증명 |
| C2 | `not ChargeRestB and CarB != 'NoCar'` | `PauseAgeB == min(pre(PauseAgeB) + ms(100), ms(3600100)) and PrevPauseAgeB == min(pre(PrevPauseAgeB) + ms(100), ms(3600100))` | 조건부 증명 |

### CHG-051 차가 빠지면 쉰 횟수 지움

**Where** 커넥터 A와 B 각각의 경우, **While** `Car`가 `NoCar`인 동안, 충전 제어기는 `PauseAge`와 `PrevPauseAge`를 모두 3600100으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 쉰 횟수는 같은 차를 충전하는 동안만 센다
- **검증:** 시험: 같은 차가 충전하다가 0분, 20분에 쉬고 30분에 차 상태가 한 주기라도 0이 된 뒤, 다시 꽂은 차가 충전하다가 40분에 쉬면 여유가 10초 이어진 주기에 잇는다
- **출처:** REQ-2.6-A10, REQ-3.2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CarA == 'NoCar'` | `PauseAgeA == ms(3600100) and PrevPauseAgeA == ms(3600100)` | 조건부 증명 |
| C2 | `CarB == 'NoCar'` | `PauseAgeB == ms(3600100) and PrevPauseAgeB == ms(3600100)` | 조건부 증명 |

### CHG-045 세 번째 쉼 표시 유지

**Where** 커넥터 A와 B 각각의 경우, **While** 직전 주기와 이번 주기의 `Paused`가 모두 참인 동안, 충전 제어기는 `LongRest`를 직전 주기의 값과 같게 유지해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 쉬는 동안 5분 기준이 바뀌면 안 된다
- **검증:** 시험: 충전하다가 세 번째로 쉬는 중에 첫 번째로 쉰 때가 1시간을 넘어도 5분을 채워야 잇는다
- **출처:** REQ-2.6-A1, REQ-3.2, REQ-3.5-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `PausedA and PriorPausedA` | `iff(LongRestA, pre(LongRestA))` | 조건부 증명 |
| C2 | `PausedB and PriorPausedB` | `iff(LongRestB, pre(LongRestB))` | 조건부 증명 |

### CHG-046 5분을 기다리지 않아도 되는 때

**Where** 커넥터 A와 B 각각의 경우, **While** `Paused`가 거짓이거나, 직전 주기의 `Paused`와 이번 주기의 `ChargeRest`가 모두 거짓인 동안, 충전 제어기는 `LongRest`를 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 처음부터 여유가 없어 기다리는 차는 5분을 채우지 않아도 되고, 쉬지 않을 때는 뜻이 없는 값이다
- **검증:** 시험: 충전 중에 거짓이다. 1시간 안에 두 번 쉰 차를 주인이 카드로 멈춘 뒤 여유가 없을 때 카드를 대고 시작을 누르면, 여유가 10초 이어진 주기에 충전한다
- **출처:** REQ-2.6-A1, REQ-2.6-A9, REQ-3.2, REQ-2.6-A14, REQ-4.4-A1, REQ-6.4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not PausedA or (not PriorPausedA and not ChargeRestA)` | `not LongRestA` | 조건부 증명 |
| C2 | `not PausedB or (not PriorPausedB and not ChargeRestB)` | `not LongRestB` | 조건부 증명 |

### CHG-047 충전한 적이 있는지 기억

충전 제어기는 매 주기에 커넥터마다 `BeenOn`을, `Relay`가 참이거나, `Paused`가 참이거나 `JoinLeft`가 0보다 크면서 직전 주기의 `BeenOn`이 참이면 참으로 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 충전하다가 쉬는 차와 아직 충전하지 못한 차는 시작을 다시 누를 때 다르게 다룬다
- **검증:** 시험: 충전하다가 쉬는 동안 참이고, 처음부터 여유가 없어 기다리는 동안 거짓이다. 인증된 카드를 대거나 차가 빠지면 거짓이다
- **출처:** REQ-2.6-A11, REQ-3.2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(BeenOnA, RelayA or ((PausedA or JoinLeftA > ms(0)) and PriorBeenOnA))` | 조건부 증명 |
| C2 | 항상 | `iff(BeenOnB, RelayB or ((PausedB or JoinLeftB > ms(0)) and PriorBeenOnB))` | 조건부 증명 |

### CHG-063 예약 시간 밖에서는 충전하지 않음

**Where** 커넥터 A와 B 각각의 경우, **While** `Closed`가 참인 동안, 곧 예약이 켜져 있고 우선이 걸려 있지 않고 현재 시각이 시작 시각부터 끝 시각 바로 전까지의 사이(시작이 끝보다 크면 자정을 넘긴다)도 아니고, 정전된 시간만큼 끝 시각을 넘겨 더 충전하는 동안(`ExtraNow`가 0보다 큼)도 아닌 동안, 충전 제어기는 카드나 시작 버튼이나 이전 상태와 관계없이 같은 주기에 `Relay`를 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 복합
- **근거:** 비싼 시간에 충전되면 항의가 들어온다
- **검증:** 시험: 예약 1380(23시)~420(7시), 차 상태 2로 충전 중 현재 시각이 419이면 릴레이 1이고, 420이 된 그 주기에 0, 전류 0이다. 시각 1379와 720에서 시작을 새로 눌러도 0이다. 예약 60~300이면 59와 300에서 0이고 60과 299에서 1이다. 시작 시각과 끝 시각이 같으면 어느 시각에도 0이다. 예약을 끈 커넥터는 시각과 관계없이 전과 같다. 태양광 모드가 켜져 있고 남는 태양광이 500이어도 예약 시간 밖이면 0이다. 시각 720에 우선이 걸려 있으면 1이고, 우선이 풀린 그 주기에 0, 표시등 4이다. 예약 23시~7시로 충전하던 차가 2시부터 4시까지 정전됐으면 8:59까지 릴레이 1이고 9:00이 된 주기에 0이다. 정전 때 기다리는 중이던 차는 7:00이 된 주기에 0이다
- **출처:** REQ-4.1, REQ-4.3, REQ-4.5, REQ-4.5-A1, REQ-4.5-A2, REQ-4.5-A3, REQ-4.5-A5, REQ-4.2-A1, REQ-4.2-A10, REQ-5.6-A5, REQ-7.7-A1, REQ-8.5, REQ-8.5-A1, REQ-8.3-A2, REQ-8.5-A2, REQ-9.3, REQ-9.3-A1, REQ-9.3-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `ClosedA` | `not RelayA` | 조건부 증명 |
| C2 | `ClosedB` | `not RelayB` | 조건부 증명 |

### CHG-064 예약 시간에 저절로 시작

**Where** 커넥터 A와 B 각각의 경우, **While** `GoOk`가 참이고 직전 주기의 `Paused`와 이번 주기의 `JoinHold`가 거짓인 동안, **If** `Auto`가 참이면, 곧 이 커넥터에 인증된 카드가 있고 예약이 켜져 있고 예약 시간 안(`Window`, 현재 시각이 시작 시각부터 끝 시각 바로 전까지의 사이이거나 정전된 시간만큼 늘려 준 동안)이고 차가 충전을 요구하며, 이번 예약 시간에 끝났거나 건너뛰기로 한 적이 없고(직전 주기의 `Skip`이 거짓) 정지(`StopOn`)가 이번 주기에도 직전 주기에도 거짓이고 `OverCut`과 `RestCancel`이 거짓이면, 충전 제어기는 시작 버튼이나 태양광 모드와 관계없이 같은 주기에 `Relay`를 참으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 시작이 늦으면 예약이 안 먹은 줄 알고 전화한다. 줄 수 있는 때에 바로 시작하면 10분을 넘길 일이 없다
- **검증:** 시험: 예약 1380~420, 차 상태 2, 여유가 넉넉할 때 낮에 카드를 대고 시작을 눌러 두었거나 시작 시각 전 10분 안에 카드를 대었으면, 그 뒤 버튼을 누르지 않아도 시각이 1380이 된 그 주기에 릴레이 1, 표시등 2가 된다. 차 상태 1로 기다리다가 3시(180)에 2가 되면 그 주기에 1이다. 예약 시간 안에 차를 꽂고 카드만 대어도 그 주기에 1이다. 카드를 댄 적이 없으면 0, 표시등 1이다. 시작 시각에 여유가 59이면 릴레이 0, 표시등 4이고, 여유가 60이 된 뒤 100번째 주기에 1이다. 상대 커넥터가 충전 중이어서 전류를 먼저 낮춰야 하면 10주기 뒤에 1이다. 태양광 모드가 켜져 있고 남는 태양광이 0이어도 시작 시각이 된 그 주기에 1이고 혼자이면 태양광 모드가 꺼진 때와 같은 전류를 받는다. 옆 차가 태양광에 맞추어 충전 중이고 여유 100, 남는 태양광 80이면 0, 표시등 4이다. 정전 전에 23시 예약을 기다리던 차는 22:58에 전기가 돌아오면 23:00이 아니라 5분이 된 주기에 1이다
- **출처:** REQ-4.1, REQ-4.2, REQ-4.4, REQ-4.4-A1, REQ-4.2-A7, REQ-4.2-A4, REQ-4.2-A10, REQ-4.2-A8, REQ-4.2-A12, REQ-5.2, REQ-5.2-A2, REQ-5.6-A4, REQ-4.2-A2, REQ-4.2-A1, REQ-5.6-A3, REQ-5.6-A7, REQ-5.6-A8, REQ-5.2-A7, REQ-5.6-A9, REQ-6.2, REQ-6.4, REQ-7.7, REQ-4.5-A5, REQ-7.7-A3, REQ-6.6-A3, REQ-8.3, REQ-8.5, REQ-8.5-A1, REQ-8.5-A2, REQ-9.3, REQ-9.4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AutoA and GoOkA and not PriorPausedA and not JoinHoldA` | `RelayA` | 조건부 증명 |
| C2 | `AutoB and GoOkB and not PriorPausedB and not JoinHoldB` | `RelayB` | 조건부 증명 |

### CHG-065 예약 시간 안에 끝난 충전 기억

**Where** 커넥터 A와 B 각각의 경우, **While** `SchedOn`과 `Window`가 참이고 `Car`가 `NoCar`가 아닌 동안, **If** `SkipNew`가 참이면, 충전 제어기는 같은 주기에 `Skip`을 참으로 해야 한다

- **분류:** 안전 · 필수 · EARS 복합
- **근거:** 사람이 정지했거나 위험해서 끊은 충전이 예약 때문에 곧바로 다시 통하면 안 된다
- **검증:** 시험: 예약 시간 안에 충전하던 중 인증된 카드를 대면 그 뒤 끝 시각까지 릴레이 0, 표시등 1이고, 다시 카드를 대고 시작을 누르면 충전한다. 초과 전류로 끊긴 뒤, 다 찼다가 상태가 2로 돌아온 뒤, 상태가 1이 되었다가 2로 돌아온 뒤, 충전하다가 쉬는 중에 시작을 새로 누른 뒤에도 끝 시각까지 저절로 시작하지 않는다(잠겨 있으므로 표시등 4). 그때는 카드 없이 시작을 새로 누르면 충전하고 끝 시각에 0이 된다. 카드로 인증된 커넥터에서 시작 시각 전에 누른 정지를 시작 시각이 된 뒤에 떼어도 끝 시각까지 0이다
- **출처:** REQ-1.5-A1, REQ-1.3-A1, REQ-1.2-A9, REQ-2.6-A11, REQ-4.2-A1, REQ-4.2-A2, REQ-4.5-A6, REQ-5.6-A1, REQ-5.6-A3, REQ-5.6-A4, REQ-1.2-A3, REQ-1.3-A2, REQ-1.4-A5, REQ-2.2-A3, REQ-2.6-A3, REQ-5.6-A2, REQ-5.6-A9, REQ-6.5-A2, REQ-6.4-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SchedOnA and WindowA and CarA != 'NoCar' and SkipNewA` | `SkipA` | 조건부 증명 |
| C2 | `SchedOnB and WindowB and CarB != 'NoCar' and SkipNewB` | `SkipB` | 조건부 증명 |

### CHG-066 저절로 시작하지 않기로 한 것 유지

**Where** 커넥터 A와 B 각각의 경우, **While** `SchedOn`이 참이고 `SchedStart`와 `SchedEnd`가 다르고 `Car`가 `NoCar`가 아니며, `Window`가 참이고 `SkipNew`가 거짓이거나, `Window`와 `SkipPress`와 직전 주기의 `WasOpen`이 모두 거짓이면서 정지가 눌리지 않은 채 시작을 새로 누른 주기(`StartPress`가 참이고 `StopOn`이 거짓)도 아닌 동안, 충전 제어기는 `Skip`을 직전 주기의 값과 같게 유지해야 한다

- **분류:** 안전 · 필수 · EARS 복합
- **근거:** 한 번 끝나거나 건너뛰기로 한 충전이 같은 밤에 저절로 다시 시작되면 안 된다
- **검증:** 시험: 예약 시간 안에 주인이 카드로 멈춘 뒤 몇 시간이 지나도 끝 시각까지 저절로 시작하지 않는다. 인증된 커넥터에서 20시에 정지를 눌렀다 떼면 23시를 지나 7시까지 그대로 유지된다
- **출처:** REQ-4.2-A1, REQ-4.2-A4, REQ-4.2-A2, REQ-4.2-A12, REQ-5.6-A4, REQ-5.6-A3, REQ-5.6-A8, REQ-5.6-A9

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SchedOnA and SchedStartA != SchedEndA and CarA != 'NoCar' and ((WindowA and not SkipNewA) or (not WindowA and not SkipPressA and not PriorWasOpenA and not (StartPressA and not StopOnA)))` | `iff(SkipA, PriorSkipA)` | 조건부 증명 |
| C2 | `SchedOnB and SchedStartB != SchedEndB and CarB != 'NoCar' and ((WindowB and not SkipNewB) or (not WindowB and not SkipPressB and not PriorWasOpenB and not (StartPressB and not StopOnB)))` | `iff(SkipB, PriorSkipB)` | 조건부 증명 |

### CHG-067 다시 저절로 시작하게 함

**Where** 커넥터 A와 B 각각의 경우, **While** `SchedOn`이 거짓이거나, `SchedStart`와 `SchedEnd`가 같거나, `Car`가 `NoCar`이거나, `Window`와 `SkipPress`가 거짓이면서 예약 시간이 막 끝났거나(직전 주기의 `WasOpen`이 참) 정지가 눌리지 않은 채 시작을 새로 누른(`StartPress`가 참이고 `StopOn`이 거짓) 동안, 충전 제어기는 `Skip`을 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 어젯밤에 정지했더라도 오늘 밤 예약은 다시 먹어야 하고, 건너뛰기로 했어도 시작을 누르면 시작 시각에 충전해야 한다
- **검증:** 시험: 예약 시간 안에 주인이 카드로 멈춘 차가 그대로 꽂혀 상태 2이면 카드와 버튼 없이도 다음 날 시작 시각이 된 그 주기에 릴레이 1이다. 예약 시간 안에 멈추고 차를 뺐다가 다시 꽂으면 카드만 대어도 1이다. 20시에 정지를 눌러 하룻밤을 건너뛴 차는 그다음 날 23시가 된 주기에 1이다. 20시에 정지를 눌렀다 떼고 21시에 시작을 새로 누르면 그 주기에 릴레이 0, 표시등 4이고, 23시가 된 주기에 1이다. 예약 시간 안에 누른 정지를 끝 시각이 지난 뒤에 떼어도 다음 예약 시간에는 1이다.
- **출처:** REQ-4.2, REQ-4.2-A1, REQ-4.2-A4, REQ-4.2-A7, REQ-4.2-A8, REQ-4.2-A2, REQ-4.2-A10, REQ-4.2-A12, REQ-5.6-A8, REQ-5.6-A4, REQ-4.4-A4, REQ-5.6-A3, REQ-5.6-A9

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not SchedOnA or SchedStartA == SchedEndA or CarA == 'NoCar' or (not WindowA and not SkipPressA and (PriorWasOpenA or (StartPressA and not StopOnA)))` | `not SkipA` | 조건부 증명 |
| C2 | `not SchedOnB or SchedStartB == SchedEndB or CarB == 'NoCar' or (not WindowB and not SkipPressB and (PriorWasOpenB or (StartPressB and not StopOnB)))` | `not SkipB` | 조건부 증명 |

### CHG-068 둘이 함께 새로 시작할 때 B는 30초 뒤에 붙임

**If** `JoinPress`가 참이면, 곧 충전하거나 기다리던 중이 아닌 두 커넥터가 같은 100ms 주기에 새로 시작해 둘 다 충전할 수 있고, 정전 뒤 1분 간격을 두는 때(`JoinBack`)도 아니면, 충전 제어기는 커넥터 B의 `JoinLeftB`를, `PrioB`가 거짓이면 30000으로 참이면 1000으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 두 커넥터가 한꺼번에 붙지 않게 한다
- **검증:** 시험: 등록된 카드 한 장을 댄 뒤, 차 상태가 둘 다 2이고 여유가 400, 케이블이 둘 다 320일 때 두 시작을 같은 주기에 새로 누르면 그 주기에 A는 1, 320, B는 0, 표시등 4이다. 290주기 뒤에 A가 200으로 낮아지고 300주기 뒤에 B가 1, 200이 된다. 두 예약의 시작 시각이 같을 때도 같다. 그동안 A가 끝나면 B는 그 주기에 붙는다
- **출처:** REQ-3.5-A26, REQ-3.5-A28, REQ-5.2-A11, REQ-5.2-A10, REQ-8.1, REQ-8.1-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `JoinPress` | `JoinLeftB == (ms(1000) if PrioB else ms(30000))` | 조건부 증명 |

### CHG-069 다 찼던 차는 10분 뒤에 끼어듦

**Where** 커넥터 A와 B 각각의 경우, **If** `JoinRefill`이 참이면, 곧 다 찼던 차가 새로 붙으려는데 다시 시작한 때부터 센 10분이 남아 있고 상대 커넥터가 계속 충전하거나 쉬던 충전을 이으면, 충전 제어기는 같은 주기에 `JoinLeft`를, `Prio`가 참이면 1000으로, 거짓이면 10분 가운데 남은 시간인 `RefillNow`(다시 시작한 그 주기에는 600000)와 1000 가운데 큰 값으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 한 번 다 찼던 차가 혼자 충전하고 있는 차의 전류를 바로 빼앗지 않게 한다
- **검증:** 시험: A가 다 찬 뒤 B가 혼자 충전 중이고 A의 차 상태가 2로 바뀌었을 때 시작을 새로 누르면 그 주기부터 A는 릴레이 0, 표시등 4이고, 6000주기 뒤에 1이 된다. 그동안 B는 계속 1이고, A가 붙기 10주기 전까지 혼자일 때의 전류를 받는다. B가 충전하고 있지 않으면 A는 누른 그 주기에 1이다
- **출처:** REQ-3.5-A27, REQ-8.1, REQ-8.1-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `JoinRefillA` | `JoinLeftA == (ms(1000) if PrioA else max(RefillNowA, ms(1000)))` | 조건부 증명 |
| C2 | `JoinRefillB` | `JoinLeftB == (ms(1000) if PrioB else max(RefillNowB, ms(1000)))` | 조건부 증명 |

### CHG-070 다 찼던 차인지 기억

충전 제어기는 매 주기에 커넥터마다 `BeenFull`을, `Car`가 `Full`이거나, 직전 주기의 `BeenFull`이 참이면서 `Car`가 `NoCar`가 아니고 `Relay`가 거짓이면 참으로 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 다시 시작한 차가 다 찼던 차인지 알아야 10분을 둘지 정할 수 있다
- **검증:** 시험: 차 상태가 3이 된 주기부터 참이고, 상태가 2나 1로 바뀌어도 참이다. 차가 빠지거나 릴레이가 1이 된 주기에 거짓이다
- **출처:** REQ-3.5-A27

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(BeenFullA, CarA == 'Full' or (PriorBeenFullA and CarA != 'NoCar' and not RelayA))` | 조건부 증명 |
| C2 | 항상 | `iff(BeenFullB, CarB == 'Full' or (PriorBeenFullB and CarB != 'NoCar' and not RelayB))` | 조건부 증명 |

### CHG-071 다 찼던 차의 10분 세기

충전 제어기는 매 주기에 커넥터마다 `RefillLeft`를, `RefillKeep`이 참이면 `RefillNow`(다 찼던 차가 다시 시작한 주기에 600000, 그 뒤 주기마다 100ms씩 줄어드는 값)로 아니면 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 언제 끼어들 수 있는지 알아야 한다
- **검증:** 시험: 다 찼던 차에서 시작을 누른 주기에 600000이고 주기마다 100씩 준다. 정지를 누르거나 차가 빠지거나 릴레이가 1이 된 주기에 0이다. 5분을 기다리다가 여유가 없어 1분을 쉰 뒤 두 커넥터가 함께 이으면 B가 먼저 붙고 A는 남은 시간만 더 기다린다
- **출처:** REQ-3.5-A27

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `RefillLeftA == (RefillNowA if RefillKeepA else ms(0))` | 조건부 증명 |
| C2 | 항상 | `RefillLeftB == (RefillNowB if RefillKeepB else ms(0))` | 조건부 증명 |

### CHG-072 기다리는 동안 누른 정지로 예약 한 번 건너뜀

**Where** 커넥터 A와 B 각각의 경우, **While** `SchedOn`이 참이고 `Window`가 거짓이고 `SchedStart`와 `SchedEnd`가 다르고 `Car`가 `NoCar`가 아닌 동안, **When** `SkipPress`가 참이면, 충전 제어기는 같은 주기에 `Skip`을 참으로 해야 한다

- **분류:** 안전 · 필수 · EARS 복합
- **근거:** 사람이 오늘 밤에는 충전하지 말라고 누른 정지이다
- **검증:** 시험: 예약 1380~420, 차 상태 2, 카드를 대고 시작을 눌러 둔 뒤 시각 1200에 정지를 눌렀다 떼면 그 주기부터 표시등 1이고, 시각 1380에서 419까지 릴레이 0이다. 카드가 없어도 누구나 할 수 있다. 420이 되면 표시등 4가 되고, 다음 1380이 된 그 주기에 릴레이 1이다. 건너뛰는 밤에도 예약 시간 안에 시작을 새로 누르면 1이다
- **출처:** REQ-4.2-A4, REQ-4.2-A12, REQ-5.6-A3, REQ-5.2-A9, REQ-3.3-A15

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SchedOnA and not WindowA and SchedStartA != SchedEndA and CarA != 'NoCar' and SkipPressA` | `SkipA` | 조건부 증명 |
| C2 | `SchedOnB and not WindowB and SchedStartB != SchedEndB and CarB != 'NoCar' and SkipPressB` | `SkipB` | 조건부 증명 |

### CHG-073 예약 시간 안이었는지 기억

충전 제어기는 매 주기에 커넥터마다 `WasOpen`을, `SchedOn`과 `Window`가 모두 참이면 참으로 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 예약 시간이 한 번 끝나면 다음 날 밤은 다시 저절로 시작해야 한다
- **검증:** 시험: 예약 1380~420이 켜져 있으면 시각 1380에서 419까지 참이고 420에 거짓이다. 예약을 끄면 거짓이다
- **출처:** REQ-4.2-A4, REQ-5.6-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(WasOpenA, SchedOnA and WindowA)` | 증명됨 |
| C2 | 항상 | `iff(WasOpenB, SchedOnB and WindowB)` | 증명됨 |

### CHG-074 가장 최근에 읽은 카드 기억

충전 제어기는 매 주기에, `CardId`가 0이 아니면 `CardHeld`를 `CardId`로 `CardOff`를 0으로 하고, `CardId`가 0이면 직전 주기의 `CardHeld`가 0이 아니고 직전 주기의 `CardOff`에 100ms를 더한 값이 1초보다 작을 때 `CardHeld`를 유지하고 `CardOff`를 그 값으로, 아니면 둘 다 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 계속 대고 있는 카드와 새로 댄 카드를 가려야 한다
- **검증:** 시험: 카드를 10초 동안 계속 대고 있으면 처음 한 주기만 새로 댄 것으로 본다. 충전 중에 인증된 카드를 계속 대고 있으면 멈추고 풀린 뒤 다시 대어 둔 카드가 되지 않는다. 카드 7을 떼고 0.9초 안에 7이 다시 읽히면 아무 일도 없고, 1.0초 이상 떼었다가 대면 새로 댄 것이다
- **출처:** REQ-5.2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `CardHeld == (CardId if CardId != 0 else (pre(CardHeld) if pre(CardOff) + ms(100) < ms(1000) else 0)) and CardOff == (pre(CardOff) + ms(100) if CardId == 0 and pre(CardHeld) != 0 and pre(CardOff) + ms(100) < ms(1000) else ms(0))` | 조건부 증명 |

### CHG-075 대어 둔 카드를 10분 동안 기억

**While** `CardKeep`이 참인 동안, 곧 `CardLive`가 0이 아니고 그 카드가 이번 주기에 커넥터의 것이 되지 않았고 댄 지 10분도 되지 않은 동안, 충전 제어기는 `CardWait`를 `CardLive`와 같게 하고, `CardAge`를 `CardNew`가 참이면 0으로 아니면 직전 주기의 값보다 100ms 늘리고, `CardClock`을 `CardNew`가 참이면 이번 주기의 `Clock`으로 아니면 직전 주기의 값과 같게 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 카드를 대고 시작 버튼을 누를 시간을 준다
- **검증:** 시험: 카드 7을 대었다 떼고 599.9초 뒤에 시작을 눌러도 충전하고 `user_a`는 7이다. 카드 7을 댄 5분 뒤에 카드 9를 대면 9로 바뀌고 10분을 처음부터 센다. 그 사이 등록되지 않은 카드를 대어도 달라지지 않는다
- **출처:** REQ-5.2, REQ-5.3, REQ-5.3-A1, REQ-5.2-A1, REQ-5.2-A2, REQ-7.4-A15

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CardKeep` | `CardWait == CardLive and CardAge == (ms(0) if CardNew else pre(CardAge) + ms(100)) and CardClock == (Clock if CardNew else pre(CardClock))` | 조건부 증명 |

### CHG-076 대어 둔 카드 지우기

**While** `CardKeep`이 거짓인 동안, 곧 쓸 수 있는 카드가 없거나, 이번 주기에 그 카드가 커넥터의 것이 되었거나, 댄 지 10분이 된 동안, 충전 제어기는 `CardWait`와 `CardAge`와 `CardClock`을 모두 0으로 해야 한다

- **분류:** 보안 · 필수 · EARS 상태
- **근거:** 카드를 대고 잊은 사이에 다른 사람이 그 카드로 충전하지 못하게 한다
- **검증:** 시험: 카드를 댄 지 600.0초가 된 주기까지는 시작을 누르면 충전하고, 600.1초부터는 누르거나 예약 시각이 되어도 릴레이 0이다. 카드를 한 번 대고 A의 시작을 누른 뒤 B의 시작을 누르면 B는 0이다
- **출처:** REQ-5.3, REQ-5.2-A1, REQ-5.2-A2, REQ-5.2-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not CardKeep` | `CardWait == 0 and CardAge == ms(0) and CardClock == 0` | 조건부 증명 |

### CHG-077 시작을 누른 커넥터에 카드 인증

**Where** 커넥터 A와 B 각각의 경우, **When** `StartBind`가 참이면, 곧 쓸 수 있는 카드가 있는데 인증된 카드가 없고 다 차지 않은 차가 꽂힌 커넥터에서 시작 버튼을 쓰면, 충전 제어기는 같은 주기에 `User`를 `CardLive`와 같게 해야 한다

- **분류:** 보안 · 필수 · EARS 복합
- **근거:** 카드 리더가 하나이므로 어느 커넥터를 쓸 것인지 시작 버튼으로 안다
- **검증:** 시험: 카드 7을 대고 10분 안에 B의 시작을 누르면 그 주기에 `user_b`가 7이고 `user_a`는 0이다. 시작을 먼저 누르고 카드를 대면 0이다. 예약 시간 밖에서 카드를 대고 시작을 누르면 릴레이 0, `user` 7, 표시등 4이고 몇 시간 뒤 시작 시각에 충전한다 카드 7을 대고 두 커넥터의 시작을 같은 주기에 누르면 `user_a`와 `user_b`가 모두 7이다. 한 주기라도 어긋나면 먼저 누른 쪽만 7이고 다른 쪽은 0이다
- **출처:** REQ-5.2, REQ-5.2-A1, REQ-5.2-A2, REQ-5.2-A6, REQ-5.6-A4, REQ-5.2-A8, REQ-5.2-A3, REQ-5.6-A9, REQ-5.2-A10, REQ-5.2-A11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `StartBindA` | `UserA == CardLive` | 조건부 증명 |
| C2 | `StartBindB` | `UserB == CardLive` | 조건부 증명 |

### CHG-078 예약 시간 안인 커넥터에 카드 인증

**Where** 커넥터 A와 B 각각의 경우, **When** `CardBind`가 참이면(두 커넥터가 모두 해당하면 A만 참이다), 곧 쓸 수 있는 카드가 있고 인증된 카드가 없는 커넥터가 예약 시간 안이며 정지로 건너뛰거나 끝난 적도 주인이 카드로 멈춘 적도 없어 직전 주기의 `Skip`과 `Stopped`가 모두 거짓이면, 충전 제어기는 시작 버튼과 관계없이 같은 주기에 `User`를 `CardLive`와 같게 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 예약 커넥터는 카드만 대도 충전되어야 한다
- **검증:** 시험: 예약 1380~420, 차 상태 2, 시각 1375에 카드만 대면 릴레이 0이고, 1380이 된 주기에 릴레이 1이다. 시각 1360에 카드만 대면 1380이 되어도 0이다. 시각 60에 카드만 대면 그 주기에 1이다. 카드로 인증된 차에서 시각 1200에 누가 정지로 예약을 건너뛰게 했으면 시각 1410에 카드만 다시 대어도 0이고, 시작까지 누르면 1이다
- **출처:** REQ-5.2-A2, REQ-5.6-A4, REQ-5.6-A8, REQ-5.2-A7, REQ-5.6-A9

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CardBindA` | `UserA == CardLive` | 조건부 증명 |
| C2 | `CardBindB` | `UserB == CardLive` | 조건부 증명 |

### CHG-079 다음 예약 시간에 다시 인증

**Where** 커넥터 A와 B 각각의 경우, **When** `OwnerBind`가 참이면, 곧 주인이 카드로 멈췄거나 정지 버튼으로 예약을 건너뛰었거나 고장으로 잠금이 풀리는 등으로 인증이 지워진 차가 계속 꽂힌 채 다음 예약 시간이 되면, 충전 제어기는 같은 주기에 `User`를 직전 주기의 `Owner`와 같게 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 주인이 멈췄어도 다음 날 밤의 예약은 그대로여야 한다
- **검증:** 시험: 예약 1380~420에서 카드 7로 충전하던 차를 시각 60에 카드 7로 멈추고 그대로 꽂아 두면, 다음 1380이 된 주기에 카드와 버튼 없이 릴레이 1, 잠금 1, `user` 7이다. 카드 7로 상대 커넥터를 충전하고 있어도 똑같이 충전한다. 주인이 멈춘 차에서 시각 120에 예약을 껐다가 켜거나, 예약 없이 충전하다 멈춘 차에서 시각 120에 예약을 켜면 420까지 릴레이 0, 표시등 1이고 다음 1380이 된 주기에 1이다
- **출처:** REQ-5.6-A4, REQ-4.2-A12, REQ-5.6-A3, REQ-4.2-A1, REQ-4.2-A4, REQ-5.6-A7, REQ-5.6-A8, REQ-4.2-A10, REQ-5.6-A9, REQ-8.5-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `OwnerBindA` | `UserA == PriorOwnerA` | 조건부 증명 |
| C2 | `OwnerBindB` | `UserB == PriorOwnerB` | 조건부 증명 |

### CHG-080 인증된 카드 유지

**Where** 커넥터 A와 B 각각의 경우, **While** `HeldUser`가 0이 아니고 `CardStop`이 거짓인 동안, 충전 제어기는 `User`를 `HeldUser`와 같게 유지해야 한다

- **분류:** 보안 · 필수 · EARS 복합
- **근거:** 시작한 카드를 알아야 그 카드로만 풀 수 있다
- **검증:** 시험: 카드 7로 충전 중에 카드 9를 대거나, 초과 전류로 끊기거나, 다 차거나, 끝 시각이 되어도 `user`는 7이다
- **출처:** REQ-5.4, REQ-5.6, REQ-5.2-A2, REQ-5.2-A4, REQ-5.2-A3, REQ-5.2-A9, REQ-5.2-A8, REQ-6.5-A2, REQ-7.4-A2, REQ-7.4-A10, REQ-7.4-A15, REQ-9.2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `HeldUserA != 0 and not CardStopA` | `UserA == HeldUserA` | 조건부 증명 |
| C2 | `HeldUserB != 0 and not CardStopB` | `UserB == HeldUserB` | 조건부 증명 |

### CHG-081 인증된 카드 지우기

**Where** 커넥터 A와 B 각각의 경우, **If** `CardStop`이 참이거나, `HeldUser`가 0이고(차가 없거나, 태양광이 모자라 기다리기만 한 채 카드를 댄 지 24시간이 지났거나(`Expire`), 잠기지 않은 채 기다림이 끝났거나, 인증된 적이 없으면 0이다) `StartBind`와 `CardBind`와 `OwnerBind`가 모두 거짓이면, 충전 제어기는 `User`를 0으로 해야 한다

- **분류:** 보안 · 필수 · EARS 복합
- **근거:** 한 번 끝난 인증으로 다른 사람이 충전하지 못하게 한다
- **검증:** 시험: 충전 중에 인증된 카드를 댄 주기와 차 상태가 0이 된 주기에 0이다. 잠기지 않은 커넥터에서 기다리던 요청이 정지나 60초로 취소되면 다음 주기에 0이고, 그 카드로 상대 커넥터를 시작할 수 있다. 예약을 켠 커넥터는 카드를 `Owner`로 기억하므로 다음 예약 시간에는 다시 인증된다(CHG-079). 카드를 대고 시작한 차가 태양광이 없어 한 번도 충전하지 못했으면 카드를 댄 지 24시간이 된 주기까지 표시등 4이고, 그다음 주기에 `user` 0, 표시등 1이며 해가 나도 0이다. 한 번이라도 릴레이가 1이었던 차, 집의 여유가 없어 기다린 차, 예약을 켠 차는 24시간이 지나도 그대로이다. 시각 720에 카드 3을 대고 시작한 태양광 모드의 차가 한 번도 충전하지 못했으면, 시각이 자정을 지나 719일 때까지 `user` 3이고, 다시 720이 된 다음 주기에 `user` 0이다. 그 뒤 남는 태양광이 생겨도 릴레이 0이다
- **출처:** REQ-5.4-A2, REQ-5.6-A1, REQ-5.2-A1, REQ-5.6-A4, REQ-5.6-A8, REQ-5.2-A3, REQ-5.2-A2, REQ-5.6-A9, REQ-7.4-A2, REQ-7.4-A10, REQ-7.4-A15, REQ-9.3-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CardStopA or (HeldUserA == 0 and not StartBindA and not CardBindA and not OwnerBindA)` | `UserA == 0` | 조건부 증명 |
| C2 | `CardStopB or (HeldUserB == 0 and not StartBindB and not CardBindB and not OwnerBindB)` | `UserB == 0` | 조건부 증명 |

### CHG-082 카드 없이는 충전하지 않음

**Where** 커넥터 A와 B 각각의 경우, **While** `User`가 0인 동안, 충전 제어기는 `Relay`, `Pending`, `Paused`, `Lock`을 모두 거짓으로, `JoinLeft`를 0으로 해야 한다

- **분류:** 보안 · 필수 · EARS 복합
- **근거:** 이웃이 몰래 꽂아 우리 집 전기를 쓰지 못하게 한다
- **검증:** 시험: 카드를 대지 않으면 시작을 눌러도, 예약 시각이 되어도 릴레이 0이다. 등록되지 않은 카드 99를 대고 시작을 눌러도 0이다
- **출처:** REQ-5.2, REQ-5.2-A2, REQ-5.6-A4, REQ-5.2-A3, REQ-5.6-A8, REQ-4.5-A9, REQ-7.4-A15

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `UserA == 0` | `not RelayA and not PendingA and not PausedA and not LockA and JoinLeftA == ms(0)` | 조건부 증명 |
| C2 | `UserB == 0` | `not RelayB and not PendingB and not PausedB and not LockB and JoinLeftB == ms(0)` | 조건부 증명 |

### CHG-083 충전이 시작되면 잠금

**Where** 커넥터 A와 B 각각의 경우, **While** `Relay`가 참인 동안, 충전 제어기는 `Lock`을 참으로 해야 한다

- **분류:** 안전 · 필수 · EARS 복합
- **근거:** 충전 중에 커넥터가 빠지면 위험하고 남이 가져갈 수 있다
- **검증:** 시험: 릴레이 출력이 1인 모든 주기에 잠금 출력도 1이다. 차의 준비나 여유나 차례나 예약 시각을 기다리며 아직 충전하지 않은 동안에는 0이다
- **출처:** REQ-5.4, REQ-5.2-A8, REQ-6.4-A1, REQ-6.4-A3, REQ-9.5-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RelayA` | `LockA` | 조건부 증명 |
| C2 | `RelayB` | `LockB` | 조건부 증명 |

### CHG-084 잠금 유지

**Where** 커넥터 A와 B 각각의 경우, **While** 직전 주기의 `Lock`이 참이고 `CardStop`이 거짓이고 `Car`가 `NoCar`가 아니고 `Fault`가 `NoFault`인 동안, 충전 제어기는 `Lock`을 참으로 유지해야 한다

- **분류:** 안전 · 필수 · EARS 복합
- **근거:** 시작할 때 댄 카드로만 풀려야 한다
- **검증:** 시험: 다 차거나, 여유가 없어 쉬거나, 초과 전류로 끊기거나, 끝 시각이 되거나, 정지를 누르거나, 다른 카드를 대어도 1이다
- **출처:** REQ-5.4, REQ-5.5-A1, REQ-5.4-A2, REQ-5.2-A8, REQ-6.3, REQ-8.5-A1, REQ-8.5-A2, REQ-9.2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `PriorLockA and not CardStopA and CarA != 'NoCar' and FaultA == 'NoFault'` | `LockA` | 조건부 증명 |
| C2 | `PriorLockB and not CardStopB and CarB != 'NoCar' and FaultB == 'NoFault'` | `LockB` | 조건부 증명 |

### CHG-085 시작한 카드로 멈추고 풂

**Where** 커넥터 A와 B 각각의 경우, **When** `CardStop`이 참이면, 곧 잠긴 커넥터나 충전하다가 고장으로 쉬어 잠금이 풀린 커넥터에 인증된 카드를 새로 대면, 충전 제어기는 정지 버튼과 관계없이 같은 주기에 `Relay`와 `Lock`을 모두 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 복합
- **근거:** 주인은 언제든 충전을 멈추고 차를 뺄 수 있어야 한다. 전기가 통하는 채로 풀리면 안 된다
- **검증:** 시험: 카드 7로 충전 중에 카드 7을 대면 그 주기에 릴레이 0, 전류 0, 잠금 0, `user` 0이다. 쉬는 중이거나 다 찬 뒤에도 그 주기에 잠금 0이다. 두 커넥터가 모두 카드 7로 잠겨 있으면 그 주기에 둘 다 0이다. 카드 7로 A는 충전 중이고 B는 차례를 기다릴 때 카드 7을 대면 A만 0, `user_a` 0이고 B는 `user_b` 7로 남아 그 주기에 충전을 시작한다
- **출처:** REQ-5.4, REQ-5.6, REQ-5.6-A1, REQ-5.2-A8, REQ-5.2-A9, REQ-9.2-A7, REQ-9.2-A8

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CardStopA` | `not RelayA and not LockA` | 조건부 증명 |
| C2 | `CardStopB` | `not RelayB and not LockB` | 조건부 증명 |

### CHG-086 잠그지 않는 때

**Where** 커넥터 A와 B 각각의 경우, **If** `Car`가 `NoCar`이거나, 직전 주기의 `Lock`과 이번 주기의 `Relay`가 모두 거짓이면, 충전 제어기는 `Lock`을 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 복합
- **근거:** 충전을 시작하지 않은 차는 뺄 수 있어야 하고, 풀 카드가 없는 채로 잠겨 있으면 안 된다
- **검증:** 시험: 카드를 대고 시작을 누르기 전, 준비되기를 기다리는 동안 0이다. 잠긴 중에 차 상태가 0이 된 주기에 0이다
- **출처:** REQ-5.4, REQ-5.4-A2, REQ-6.3, REQ-6.4-A3, REQ-9.3-A3, REQ-9.5-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CarA == 'NoCar' or (not PriorLockA and not RelayA)` | `not LockA` | 조건부 증명 |
| C2 | `CarB == 'NoCar' or (not PriorLockB and not RelayB)` | `not LockB` | 조건부 증명 |

### CHG-087 차를 뽑을 때까지 카드 기억

충전 제어기는 매 주기에 커넥터마다 `Owner`를, `Car`가 `NoCar`이거나 `Expire`가 참이면 0으로, 아니면 `User`가 0이 아닐 때 `User`로, 0일 때 직전 주기의 `Owner`로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 주인이 멈춘 뒤에도 다음 날 예약 시각에 저절로 충전하려면 카드를 기억해야 한다
- **검증:** 시험: 카드 7로 충전하다가 카드 7로 멈추면 `user`는 0이어도 7로 남는다. 예약을 껐다가 다시 켜도 남아 다음 시작 시각에 저절로 충전한다. 차가 빠지면 0이다
- **출처:** REQ-5.6-A4, REQ-5.4-A2, REQ-5.6-A7, REQ-5.2-A8, REQ-5.6-A9, REQ-7.4-A2, REQ-7.4-A10, REQ-7.4-A15

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `OwnerA == (0 if CarA == 'NoCar' or ExpireA else (UserA if UserA != 0 else PriorOwnerA))` | 조건부 증명 |
| C2 | 항상 | `OwnerB == (0 if CarB == 'NoCar' or ExpireB else (UserB if UserB != 0 else PriorOwnerB))` | 조건부 증명 |

### CHG-088 댄 카드의 안내

**If** `CardId`가 0이 아니고, `CardTap`이 참이거나 직전 주기의 `CardMsg`가 `NoMsg`이면, 곧 카드가 읽히기 시작하면, 충전 제어기는 같은 주기에 `CardMsg`를, `CardGood`이 참이면 `Accepted`로 아니면 `Refused`로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 이상 상황
- **근거:** 카드가 먹혔는지 댄 사람이 알아야 한다
- **검증:** 시험: 등록된 카드 1과 50을 대면 그 주기에 1, 카드 99를 대면 2이다. 두 커넥터가 카드 7과 9를 쓰고 있을 때 카드 3을 대면 2이고, 7을 대면 1이다
- **출처:** REQ-5.2-A5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CardId != 0 and (CardTap or pre(CardMsg) == 'NoMsg') and CardGood` | `CardMsg == 'Accepted'` | 증명됨 |
| C2 | `CardId != 0 and (CardTap or pre(CardMsg) == 'NoMsg') and not CardGood` | `CardMsg == 'Refused'` | 증명됨 |

### CHG-090 카드 안내 유지와 끔

**While** `CardId`가 0이거나, `CardTap`이 거짓이고 직전 주기의 `CardMsg`가 `NoMsg`가 아닌 동안, 충전 제어기는 `CardMsg`를, `CardId`가 0이면 `NoMsg`로 아니면 직전 주기의 값과 같게 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 카드를 대고 있는 동안 안내가 보여야 한다
- **검증:** 시험: 카드 99를 3초 동안 대고 있으면 그동안 2이고, 뗀 것이 읽힌 주기에 0이다
- **출처:** REQ-5.2-A5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `CardId == 0` | `CardMsg == 'NoMsg'` | 증명됨 |
| C2 | `CardId != 0 and not CardTap and pre(CardMsg) != 'NoMsg'` | `CardMsg == pre(CardMsg)` | 증명됨 |

### CHG-089 예약된 충전을 기다리고 있었는지 기억

충전 제어기는 매 주기에 커넥터마다 `SchedHold`를, `SchedWait`가 참이면(카드가 있고 건너뛰기로 하지 않은 커넥터가 예약된 충전을 기다리면) 참으로 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 기다리던 중에 예약이 꺼진 것을 알아야 바로 충전할 수 있고, 기다리는 동안 카드 인증이 남아 있어야 한다
- **검증:** 시험: 예약 1380~420, 시각 840에 카드로 인증된 차 상태 2가 기다리는 동안 참이다. 그때 예약을 끄면 그 주기에 릴레이 1, 표시등 2가 된다. 정지를 눌러 건너뛰기로 했거나 카드로 인증되지 않았으면 예약을 꺼도 0이다
- **출처:** REQ-4.5-A8, REQ-4.5-A9, REQ-4.5-A10, REQ-5.6-A9, REQ-7.3-A2, REQ-8.5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(SchedHoldA, SchedWaitA)` | 조건부 증명 |
| C2 | 항상 | `iff(SchedHoldB, SchedWaitB)` | 조건부 증명 |

### CHG-091 주인이 멈춘 차 기억

충전 제어기는 매 주기에 커넥터마다 `Stopped`를, `CardStop`이 참이면 참으로, 아니면 `Car`가 `NoCar`이거나 `User`가 0이 아닐 때 거짓으로, 그 밖에는 직전 주기의 값과 같게 해야 한다

- **분류:** 보안 · 필수 · EARS 상시
- **근거:** 주인이 멈춘 차는 예약을 끄거나 켜는 것으로 다시 충전되지 않아야 한다
- **검증:** 시험: 카드 7로 멈춘 주기에 참이고, 예약을 끄거나 켜도 참이다. 카드를 대고 시작을 눌러 인증되거나 차가 빠지면 거짓이다
- **출처:** REQ-5.6-A4, REQ-5.6-A9

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(StoppedA, CardStopA or (pre(StoppedA) and CarA != 'NoCar' and UserA == 0))` | 조건부 증명 |
| C2 | 항상 | `iff(StoppedB, CardStopB or (pre(StoppedB) and CarB != 'NoCar' and UserB == 0))` | 조건부 증명 |

### CHG-092 직전에 읽은 시각 기억

충전 제어기는 매 주기에 `ClockHeld`를 이번 주기의 `Clock`과 같게 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 시각이 흘러 시작 시각이 된 것과 예약 시간 안에 예약을 켠 것을 가려야 한다
- **검증:** 시험: 시각이 1379에서 1380으로 바뀐 주기에 직전 주기의 값은 1379이다
- **출처:** REQ-5.6-A9

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `ClockHeld == Clock` | 증명됨 |

### CHG-093 고장이 나면 바로 끊음

**Where** 커넥터 A와 B 각각의 경우, **While** `Fault`가 `NoFault`가 아닌 동안, 충전 제어기는 같은 주기에 `Relay`를 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 복합
- **근거:** 누설이나 과열이 있는 커넥터에 전기가 통하면 사람이 감전되거나 불이 날 수 있다
- **검증:** 시험: 충전 중 누설이 1이거나 온도가 901로 읽힌 그 주기에 릴레이 0, 전류 0이다. 한 주기만 그렇게 읽혀도 같다. 온도 900이면 1이다. 다른 쪽 커넥터는 계속 충전한다
- **출처:** REQ-6.2, REQ-6.5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `FaultA != 'NoFault'` | `not RelayA` | 조건부 증명 |
| C2 | `FaultB != 'NoFault'` | `not RelayB` | 조건부 증명 |

### CHG-094 고장이 나면 잠금을 풂

**Where** 커넥터 A와 B 각각의 경우, **While** `Fault`가 `NoFault`가 아닌 동안, 충전 제어기는 같은 주기에 `Lock`을 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 복합
- **근거:** 고장 난 커넥터에서 카드가 없어도 차를 뺄 수 있어야 한다
- **검증:** 시험: 충전 중이거나 다 차서 잠겨 있던 커넥터의 누설이 1이 된 그 주기에 잠금 0이고, 고장 표시가 꺼질 때까지 0이다
- **출처:** REQ-6.3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `FaultA != 'NoFault'` | `not LockA` | 조건부 증명 |
| C2 | `FaultB != 'NoFault'` | `not LockB` | 조건부 증명 |

### CHG-095 고장 표시

**Where** 커넥터 A와 B 각각의 경우, **While** `Cause`가 참인 동안, 곧 누설이 감지되거나 온도가 90.0도를 넘는 동안, 충전 제어기는 충전하고 있는지와 차가 있는지에 관계없이 같은 주기에 `Fault`를, `Leak`이 참이면 `Leaking`으로 아니면 `Overheated`로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 복합
- **근거:** 어떤 고장인지 현장에서 알아야 한다
- **검증:** 시험: 누설 1이면 1, 온도 901이면 2, 둘 다이면 1이다. 차가 없어도 같다
- **출처:** REQ-6.2, REQ-6.5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `LeakA` | `FaultA == 'Leaking'` | 조건부 증명 |
| C2 | `LeakB` | `FaultB == 'Leaking'` | 조건부 증명 |
| C3 | `CauseA and not LeakA` | `FaultA == 'Overheated'` | 조건부 증명 |
| C4 | `CauseB and not LeakB` | `FaultB == 'Overheated'` | 조건부 증명 |

### CHG-096 고장 표시 유지

**Where** 커넥터 A와 B 각각의 경우, **While** 직전 주기의 `Fault`가 `NoFault`가 아니고 `Cause`와 `FaultEnd`가 거짓인 동안, 충전 제어기는 `Fault`를 직전 주기의 값과 같게 유지해야 한다

- **분류:** 인터페이스 · 필수 · EARS 복합
- **근거:** 원인이 없어진 뒤에도 정해진 때까지 고장이었음을 알려야 한다
- **검증:** 시험: 누설이 0이 된 뒤에도 60.0초 동안 1이다. 누설이 과열로 이어지면 2로 바뀐 뒤 그대로이다. 세 번째 고장이면 리셋 버튼을 누를 때까지 몇 시간이 지나도 그대로이다
- **출처:** REQ-6.4, REQ-6.5, REQ-9.2-A5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `PriorFaultA != 'NoFault' and not CauseA and not FaultEndA` | `FaultA == PriorFaultA` | 조건부 증명 |
| C2 | `PriorFaultB != 'NoFault' and not CauseB and not FaultEndB` | `FaultB == PriorFaultB` | 조건부 증명 |

### CHG-097 고장 표시를 끔

**Where** 커넥터 A와 B 각각의 경우, **While** `Cause`가 거짓인 동안, **If** 직전 주기의 `Fault`가 `NoFault`이거나 `FaultEnd`가 참이면, 곧 고장이 없었거나, 원인 없이 60초가 찼거나, 사람을 기다리던 고장에서 리셋 버튼을 새로 누르면, 충전 제어기는 `Fault`를 `NoFault`로 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 복합
- **근거:** 잠깐 생긴 고장은 저절로 풀리고, 되풀이된 고장은 사람이 풀어야 한다
- **검증:** 시험: 누설이 0으로 읽힌 첫 주기부터 세어 600번째 주기까지 1이고 601번째에 0이다. 온도는 900 이하이면 원인이 없는 것이다. 세 번째 고장에서는 원인이 없을 때 리셋 버튼을 새로 누른 그 주기에 0이고, 원인이 있는 동안 누른 버튼은 원인이 없어진 뒤까지 누르고 있어도 듣지 않는다. 첫 번째와 두 번째 고장에서 누른 리셋 버튼은 아무 일도 하지 않는다
- **출처:** REQ-6.4, REQ-6.5, REQ-6.5-A2, REQ-6.4-A1, REQ-9.2-A5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not CauseA and (PriorFaultA == 'NoFault' or FaultEndA)` | `FaultA == 'NoFault'` | 조건부 증명 |
| C2 | `not CauseB and (PriorFaultB == 'NoFault' or FaultEndB)` | `FaultB == 'NoFault'` | 조건부 증명 |

### CHG-098 원인이 없었던 시간 세기

충전 제어기는 매 주기에 커넥터마다 `ClearTime`을, `Cause`가 참이거나 `Fault`가 `NoFault`이면 0으로, 아니면 직전 주기의 값보다 100ms 늘리되 60000에서 멈춘 값으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 원인이 없어진 지 1분이 되었는지 알아야 한다
- **검증:** 시험: 누설이 0으로 읽힌 첫 주기에 100, 600번째 주기에 60000이다. 30초째에 누설이 한 주기라도 1이면 0부터 다시 센다
- **출처:** REQ-6.4, REQ-9.2-A5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `ClearTimeA == (ms(0) if CauseA or FaultA == 'NoFault' else min(pre(ClearTimeA) + ms(100), ms(60000)))` | 조건부 증명 |
| C2 | 항상 | `ClearTimeB == (ms(0) if CauseB or FaultB == 'NoFault' else min(pre(ClearTimeB) + ms(100), ms(60000)))` | 조건부 증명 |

### CHG-099 고장 횟수 세기

충전 제어기는 매 주기에 커넥터마다 `FaultCount`를, 직전 주기의 `NeedReset`이 참이면 `FaultEnd`가 참일 때 0으로 아니면 직전 주기의 값과 같게, 직전 주기의 `NeedReset`이 거짓이면 `Car`가 `NoCar`일 때 0으로, 차가 있고 `FaultNew`가 참일 때 직전 주기의 값보다 1 늘리되 3에서 멈춘 값으로, 그 밖에는 직전 주기의 값과 같게 해야 한다

- **분류:** 안전 · 필수 · EARS 상시
- **근거:** 되풀이되는 고장을 알아야 한다
- **검증:** 시험: 같은 차가 꽂혀 있는 동안 고장이 새로 날 때마다 1, 2, 3이 된다. 사이에 며칠이 지나거나 탈 없이 다 차도 줄지 않는다. 두 번 난 뒤 차 상태가 한 주기라도 0이면 0이 되고, 다시 꽂은 뒤 난 고장이 첫 번째이다. 표시가 꺼지기 전에 원인이 다시 생긴 것은 세지 않는다. 커넥터 A와 B를 따로 센다
- **출처:** REQ-6.5, REQ-6.5-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `FaultCountA == ((0 if FaultEndA else PriorFaultCountA) if PriorNeedResetA else (0 if CarA == 'NoCar' else (min(PriorFaultCountA + 1, 3) if FaultNewA else PriorFaultCountA)))` | 증명됨 |
| C2 | 항상 | `FaultCountB == ((0 if FaultEndB else PriorFaultCountB) if PriorNeedResetB else (0 if CarB == 'NoCar' else (min(PriorFaultCountB + 1, 3) if FaultNewB else PriorFaultCountB)))` | 증명됨 |

### CHG-100 세 번째 고장이면 사람을 기다림

충전 제어기는 매 주기에 커넥터마다 `NeedReset`을, `FaultNew`가 참이면 `Car`가 `NoCar`가 아니고 직전 주기의 `FaultCount`가 2 이상일 때 참으로 아니면 거짓으로, `FaultNew`가 거짓이면 직전 주기의 `NeedReset`이 참이고 `FaultEnd`가 거짓일 때 참으로 아니면 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상시
- **근거:** 되풀이해서 고장 나는 커넥터를 사람이 보지 않고 다시 쓰면 위험하다
- **검증:** 시험: 같은 차에서 세 번째 고장이 난 그 주기에 `need_reset` 1이 된다. 원인이 없어지고 1분이 지나거나 차를 뽑거나 다른 차를 꽂아도 1이고, 원인이 없을 때 리셋 버튼을 새로 누른 그 주기에 0이 된다. 충전하던 차이면 그 주기에 하던 충전을 잇는다(예약 시작 시각이 지난 때는 CHG-108을 따른다). 두 커넥터가 모두 기다리고 있으면 버튼 하나로 둘 다 풀린다
- **출처:** REQ-6.5, REQ-6.5-A1, REQ-6.5-A2, REQ-6.4-A4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(NeedResetA, (PriorFaultCountA >= 2 and CarA != 'NoCar') if FaultNewA else (PriorNeedResetA and not FaultEndA))` | 조건부 증명 |
| C2 | 항상 | `iff(NeedResetB, (PriorFaultCountB >= 2 and CarB != 'NoCar') if FaultNewB else (PriorNeedResetB and not FaultEndB))` | 조건부 증명 |

### CHG-108 리셋을 기다리는 동안 예약 시작 시각이 지난 것 기억

충전 제어기는 매 주기에 커넥터마다 `Missed`를, `MissNow`가 참이거나, 직전 주기의 `Missed`가 참이면서 `SchedOn`과 `Window`와 `PluggedNotFull`이 참이고 `User`가 0이 아니고 `Relay`와 `StopOn`이 거짓이면 참으로 아니면 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상시
- **근거:** 되풀이해서 고장 난 커넥터가 밤에 사람 없이 저절로 충전을 시작하면 안 되고, 시작을 누를 때 카드를 다시 대지 않아도 되어야 한다
- **검증:** 시험: 예약 1380~420, 카드로 인증된 차 상태 2인 커넥터가 리셋을 기다리는 중에 시각이 1380이 되면 그 주기부터 표시등 1이다. 시각 1410에 리셋 버튼을 누르면 고장 표시 0, `need_reset` 0이지만 릴레이 0이고, 카드 없이 시작을 새로 누른 그 주기에 릴레이 1, 잠금 1이 되며 시각 420에 0이 된다. 시작을 누르지 않고 420이 되면 표시등 4이고 다음 1380이 된 주기에 저절로 1이다. 리셋을 1379까지 눌렀으면 1380이 된 주기에 저절로 1이다
- **출처:** REQ-6.5-A2, REQ-6.4-A4, REQ-8.6-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(MissedA, MissNowA or (PriorMissedA and SchedOnA and WindowA and PluggedNotFullA and UserA != 0 and not RelayA and not StopOnA))` | 조건부 증명 |
| C2 | 항상 | `iff(MissedB, MissNowB or (PriorMissedB and SchedOnB and WindowB and PluggedNotFullB and UserB != 0 and not RelayB and not StopOnB))` | 조건부 증명 |

### CHG-101 리셋 버튼의 직전 값 기억

충전 제어기는 매 주기에 `ResetHeld`를 이번 주기의 `ResetBtn`과 같게 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 눌린 채 끼인 버튼이 고장을 저절로 풀지 않게 한다
- **검증:** 시험: 리셋 버튼을 누른 채 전원을 넣거나 누른 채로 고장이 나면, 떼었다가 새로 누를 때까지 풀리지 않는다
- **출처:** REQ-6.5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(ResetHeld, ResetBtn)` | 조건부 증명 |

### CHG-102 뜨거운 커넥터 알아보기

충전 제어기는 매 주기에 커넥터마다 `Hot`을, `Temp`가 80.0도를 넘거나 직전 주기의 `Hot`이 참이고 `Temp`가 75.0도 이상이면 참으로 아니면 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 상시
- **근거:** 온도가 오르내릴 때 전류가 자주 바뀌지 않게 한다
- **검증:** 시험: 온도 800이면 거짓, 801이면 참이다. 그 뒤 750이면 참, 749이면 거짓이고, 다시 790이 되어도 거짓이다
- **출처:** REQ-6.6, REQ-6.7

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(HotA, TempA > dC(800) or (pre(HotA) and TempA >= dC(750)))` | 조건부 증명 |
| C2 | 항상 | `iff(HotB, TempB > dC(800) or (pre(HotB) and TempB >= dC(750)))` | 조건부 증명 |

### CHG-103 뜨겁지 않을 때는 상한 없음

**Where** 커넥터 A와 B 각각의 경우, **While** `Hot`이 거짓이거나 `Car`가 `NoCar`인 동안, 충전 제어기는 `HotCap`을 상한이 없다는 뜻의 320으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 식으면 원래 전류로 되돌린다
- **검증:** 시험: 온도가 749가 된 주기에 320이다. 차가 빠진 주기에도 320이어서, 뜨거운 커넥터에 새로 꽂은 차에는 상한을 새로 정한다
- **출처:** REQ-6.7

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not HotA or CarA == 'NoCar'` | `HotCapA == dA(320)` | 조건부 증명 |
| C2 | `not HotB or CarB == 'NoCar'` | `HotCapB == dA(320)` | 조건부 증명 |

### CHG-104 뜨거워지면 주던 전류의 절반을 상한으로 정함

**Where** 커넥터 A와 B 각각의 경우, **While** `Hot`이 참이고 `Car`가 `NoCar`가 아닌 동안, **If** 직전 주기의 `HotCap`이 320이고 직전 주기의 `Relay`가 참이면, 곧 충전하던 중에 막 뜨거워지면, 충전 제어기는 `HotCap`을 직전 주기의 `Offer`를 2로 나누어 0.1A 아래를 버린 값과 60(6A) 가운데 큰 값으로 해야 한다

- **분류:** 안전 · 필수 · EARS 복합
- **근거:** 전류를 줄여 식히되 충전은 이어 간다
- **검증:** 시험: 320을 주던 중 온도가 801이 되면 그 주기에 160, 161을 주던 중이면 80, 100을 주던 중이면 60이다. 두 대로 나누느라 50을 받던 중이면 60이어서 50이 그대로 이어진다
- **출처:** REQ-6.6, REQ-1.6, REQ-6.6-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `HotA and CarA != 'NoCar' and pre(HotCapA) == dA(320) and pre(RelayA)` | `HotCapA == max(pre(OfferA) // 2, dA(60))` | 조건부 증명 |
| C2 | `HotB and CarB != 'NoCar' and pre(HotCapB) == dA(320) and pre(RelayB)` | `HotCapB == max(pre(OfferB) // 2, dA(60))` | 조건부 증명 |

### CHG-105 뜨거운 커넥터에서 새로 시작할 때의 상한

**Where** 커넥터 A와 B 각각의 경우, **While** `Hot`이 참이고 `Car`가 `NoCar`가 아니고 직전 주기의 `HotCap`이 320이고 직전 주기의 `Relay`가 거짓인 동안, 충전 제어기는 `HotCap`을, `Relay`가 참이면 `Level`(뜨겁지 않다면 주었을 전류)을 2로 나누어 0.1A 아래를 버린 값과 60(6A) 가운데 큰 값으로 아니면 320으로 해야 한다

- **분류:** 안전 · 필수 · EARS 복합
- **근거:** 이미 뜨거운 커넥터에 처음부터 다 주면 곧 고장이 난다
- **검증:** 시험: 온도 850에서 여유 400, 케이블 320으로 시작하면 그 주기에 160이다. 온도 749이면 320이다. 태양광에 맞추고 남는 태양광이 200이면 100이다
- **출처:** REQ-6.6, REQ-1.6, REQ-6.6-A1, REQ-7.3, REQ-6.6-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `HotA and CarA != 'NoCar' and pre(HotCapA) == dA(320) and not pre(RelayA)` | `HotCapA == (max(LevelA // 2, dA(60)) if RelayA else dA(320))` | 조건부 증명 |
| C2 | `HotB and CarB != 'NoCar' and pre(HotCapB) == dA(320) and not pre(RelayB)` | `HotCapB == (max(LevelB // 2, dA(60)) if RelayB else dA(320))` | 조건부 증명 |

### CHG-106 식을 때까지 상한 유지

**Where** 커넥터 A와 B 각각의 경우, **While** `Hot`이 참이고 `Car`가 `NoCar`가 아니고 직전 주기의 `HotCap`이 320보다 작은 동안, 충전 제어기는 `HotCap`을 직전 주기의 값과 같게 유지해야 한다

- **분류:** 안전 · 필수 · EARS 복합
- **근거:** 75도 밑으로 식기 전에 전류를 올리면 다시 뜨거워진다
- **검증:** 시험: 320을 주던 중 온도가 801이 된 뒤 760으로 내려가도 160이다. 95도까지 올라 고장이 났다가 80도에서 다시 이을 때도 160이다
- **출처:** REQ-6.6, REQ-6.7

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `HotA and CarA != 'NoCar' and pre(HotCapA) < dA(320)` | `HotCapA == pre(HotCapA)` | 조건부 증명 |
| C2 | `HotB and CarB != 'NoCar' and pre(HotCapB) < dA(320)` | `HotCapB == pre(HotCapB)` | 조건부 증명 |

### CHG-107 뜨거워서 덜 받는 커넥터인지 기억

충전 제어기는 매 주기에 커넥터마다 `HeatLow`를, `Relay`가 참이고 `Offer`가 `Level`보다 작으며 `Offer`가 `HotCap`과 같거나 직전 주기의 `HeatLow`가 참일 때와, `Relay`와 `Hot`과 `Sharing`과 `PrioOne`이 참이고 `Offer`가 `HotCap`과 같을 때 참으로 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 뜨거운 쪽 때문에 다른 쪽의 전류가 낮아지지 않게 하려면 어느 쪽이 덜 받고 있는지 알아야 한다
- **검증:** 시험: 두 대가 200씩 받던 중 A가 뜨거워져 100이 되면 A만 참이고, 식은 뒤 A가 200이 된 주기에 거짓이다
- **출처:** REQ-6.7, REQ-6.8, REQ-3.3, REQ-8.4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(HeatLowA, RelayA and ((OfferA < LevelA and (OfferA == HotCapA or pre(HeatLowA))) or (HotA and Sharing and PrioOne and OfferA == HotCapA)))` | 조건부 증명 |
| C2 | 항상 | `iff(HeatLowB, RelayB and ((OfferB < LevelB and (OfferB == HotCapB or pre(HeatLowB))) or (HotB and Sharing and PrioOne and OfferB == HotCapB)))` | 조건부 증명 |

### CHG-109 남는 태양광을 넘지 않음

**Where** 커넥터 A와 B 각각의 경우, **While** `SunMode`와 `Relay`가 참인 동안, 곧 태양광 모드가 켜져 있고 우선이 걸려 있지 않고 예약이 켜진 채 예약 시간 안인 때가 아닌 커넥터가 충전하는 동안, 충전 제어기는 집 한도에 여유가 있어도 자기의 `Offer`에, 상대 커넥터의 `SunMode`도 참이면 상대 커넥터의 `Offer`까지 더한 값을 `SolarSpare` 이하로 하거나, 그럴 수 없으면 그런 커넥터의 `Offer`를 저마다 60(6A) 이하로 해야 한다

- **분류:** 제약 · 필수 · EARS 복합
- **근거:** 태양광 모드인 차는 남는 전기로만 채우고, 모자라 버티는 동안에도 6A까지만 주어야 한다
- **검증:** 시험: 집 한도 1000, 집 전류 0에서 태양광 모드인 커넥터의 전류 출력은 남는 태양광 100이면 100 이하, 남는 태양광이 60보다 작으면 60 이하이다. 두 커넥터가 모두 태양광 모드이면 남는 태양광 200에서 합이 200 이하, 100에서 각각 60 이하이다. 예약 시간 안인 커넥터에는 쓰지 않는다
- **출처:** REQ-7.2, REQ-7.3, REQ-7.6, REQ-7.7, REQ-7.3-A1, REQ-7.3-A2, REQ-7.3-A3, REQ-8.5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SunModeA and RelayA` | `OfferA + (OfferB if SunModeB else dA(0)) <= SolarSpare or (OfferA <= dA(60) and (OfferB <= dA(60) or not SunModeB))` | 조건부 증명 |
| C2 | `SunModeB and RelayB` | `OfferB + (OfferA if SunModeA else dA(0)) <= SolarSpare or (OfferB <= dA(60) and (OfferA <= dA(60) or not SunModeA))` | 조건부 증명 |

### CHG-110 쓸 태양광이 모자라면 그 커넥터를 끊음

**Where** 커넥터 A와 B 각각의 경우, **If** `SunOk`가 거짓이면, 곧 태양광 모드가 켜져 있고 우선이 걸려 있지 않고 예약 시간 안이 아닌데 쓸 태양광이 모자라고(`SunEnough`가 거짓), 충전하던 중이 아니었거나 모자란 채 이은 시간이 이번 충전에서 합쳐 10분을 넘었으면, 충전 제어기는 같은 주기에 `Relay`를 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 사 온 전기로 계속 충전하지 않게 한다
- **검증:** 시험: 태양광에 맞추는 커넥터는 남는 태양광 59에서 시작을 눌러도 0이다. 충전 중 59 이하가 이어지면 6000번째 주기까지 1, 6001번째 주기에 0이다. 5400주기를 버틴 뒤 해가 한 시간 났다가 다시 59가 되면 600번째 주기까지 1, 601번째 주기에 0이다. 여유 400에서 둘 다 태양광 모드이고 남는 태양광 100이면 A가 충전 중일 때 B의 시작을 눌러도 B는 0, 표시등 4이고 A는 계속 100이다
- **출처:** REQ-7.3, REQ-7.4, REQ-7.6, REQ-7.7, REQ-7.4-A1, REQ-7.6-A1, REQ-7.6-A2, REQ-7.4-A6, REQ-7.3-A2, REQ-6.6-A3, REQ-8.5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not SunOkA` | `not RelayA` | 조건부 증명 |
| C2 | `not SunOkB` | `not RelayB` | 조건부 증명 |

### CHG-111 태양광이 모자란 채 충전한 시간을 합침

충전 제어기는 매 주기에 커넥터마다 `ShortTime`을, 이번 주기의 `BeenOn`이 참이면(이번 충전이 이어지면) `ShortNow`(태양광이 모자란 채 이은 주기에는 직전 주기의 값보다 100ms 큰 값, 아니면 직전 주기의 값)로, 거짓이면 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 사 온 전기를 충전 한 번에 합쳐서 10분까지만 보태야 한다
- **검증:** 시험: 태양광에 맞추어 충전 중 남는 태양광이 59가 된 주기에 100이다. 9분 동안 모자라다가 60이 되면 540000에서 멈추고, 다시 모자라면 이어서 늘어 600번째 주기에 600000이다. 쉬었다가 이어도 그대로이고, 다 차거나 주인이 멈추면 0이다
- **출처:** REQ-7.6, REQ-7.6-A2, REQ-7.6-A3, REQ-8.5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `ShortTimeA == (ShortNowA if BeenOnA else ms(0))` | 조건부 증명 |
| C2 | 항상 | `ShortTimeB == (ShortNowB if BeenOnB else ms(0))` | 조건부 증명 |

### CHG-112 쓸 태양광이 이어진 시간 세기

충전 제어기는 매 주기에 커넥터마다 `SunTime`을, 직전 주기의 `Paused`와 이번 주기의 `SunEnough`가 모두 참이면 직전 주기의 값보다 100ms 늘리되 60000에서 멈춘 값으로, 아니면 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 구름 사이로 잠깐 해가 난 것으로 붙었다가 곧 다시 끊기지 않게 한다
- **검증:** 시험: 쉬던 중 남는 태양광이 60이 된 주기에 100, 600번째 주기에 60000이다. 한 주기라도 59이면 0이다. 여유 400에서 상대가 태양광에 맞추어 충전 중이면 119에서 0이고 120부터 센다
- **출처:** REQ-7.4, REQ-7.5, REQ-7.4-A5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `SunTimeA == (min(pre(SunTimeA) + ms(100), ms(60000)) if PriorPausedA and SunEnoughA else ms(0))` | 조건부 증명 |
| C2 | 항상 | `SunTimeB == (min(pre(SunTimeB) + ms(100), ms(60000)) if PriorPausedB and SunEnoughB else ms(0))` | 조건부 증명 |

### CHG-113 집의 여유가 적으면 보통 차가 태양광 차에 양보

**Where** 커넥터 A와 B 각각의 경우, **If** `Yield`가 참이면, 곧 이 커넥터에 우선이 걸려 있지 않고 태양광에 맞추지 않고 집의 여유가 6A 이상 12A 미만이고 남는 태양광이 6A 이상인데, 태양광에 맞추는 상대 커넥터가 충전할 수 있으면, 충전 제어기는 예약 시간 안이어도 같은 주기에 `Relay`를 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 집의 여유가 두 대에 6A씩 되지 않으면 남는 태양광을 쓸 차가 먼저 받는다
- **검증:** 시험: 집 한도 500, 집 전류 400, 남는 태양광 80에서 보통 차 B가 100으로 충전 중에 태양광 모드인 A의 시작을 누르면 그 주기에 A는 1, 80이고 B는 0, 표시등 4, 잠금 1이다. B가 예약 시간이라 충전 중이어도 같다. 여유가 120이면 둘 다 1이다. A가 끝나고 여유가 10초 이어지면 B가 1이다
- **출처:** REQ-7.4-A3, REQ-7.7-A3, REQ-7.4-A9, REQ-7.4-A12, REQ-8.5, REQ-8.3-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `YieldA` | `not RelayA` | 조건부 증명 |
| C2 | `YieldB` | `not RelayB` | 조건부 증명 |

### CHG-122 두 배로 나눌 여유가 없으면 우선이 걸린 차에 양보

**Where** 커넥터 A와 B 각각의 경우, **If** `Give`가 참이면, 곧 상대 커넥터에만 우선이 걸려 있고 상대가 충전할 수 있는데, 집의 여유가 6A 이상이지만 18A보다 적고 상대의 `Cap`에 6A를 더한 값보다도 적으면, 충전 제어기는 예약 시간 안이거나 태양광에 맞추는 중이어도 같은 주기에 `Relay`를 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 우선 쪽에 두 배 이상을 주면서 다른 차에 6A 이상을 줄 수 없으면 급한 차가 먼저 받는다
- **검증:** 시험: 케이블이 둘 다 320인 두 대가 충전 중 여유 179에서 A의 우선을 걸면 그 주기에 B는 릴레이 0, 표시등 4, 잠금 1이고 A는 179까지 1씩 오른다. 여유 180이면 B는 계속 1이다. 여유 150이고 A의 케이블이 90이면 A 90, B 60이고, 여유 149이면 B는 0이다. A의 우선이 풀리거나 A가 다 차고 여유가 10초 이어지면 B가 1이다
- **출처:** REQ-8.3, REQ-8.4, REQ-1.6, REQ-8.3-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `GiveA` | `not RelayA` | 조건부 증명 |
| C2 | `GiveB` | `not RelayB` | 조건부 증명 |

### CHG-114 태양광이 모자라 기다리기만 한 차 기억

충전 제어기는 매 주기에 커넥터마다 `SunOnly`를, `StartBind`나 직전 주기의 `SunOnly`가 참이고, `User`가 0이 아니고, `BeenOn`과 `SchedOn`이 거짓이고 `Prio`가 거짓이고 `SolarOn`이 참이며, 이번 주기에 `Pending`이 참이거나 `JoinLeft`가 0보다 크거나 `Paused`와 `SunWait`가 모두 참이면 참으로 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 24시간 제한을 태양광이 모자라 한 번도 충전하지 못하고 기다리기만 한 차에만 쓰려면 그런 차를 가려야 한다
- **검증:** 시험: 태양광 모드이고 예약이 꺼진 커넥터에서 남는 태양광 0일 때 카드를 대고 시작을 누른 주기부터 참이다. 릴레이가 1이 되거나, 남는 태양광은 60 이상인데 여유가 59이거나 고장이 나서 쉬기 시작하거나, 쉬던 중 태양광이 60 이상으로 60초 이어졌는데 다른 까닭으로 계속 쉬거나, 태양광 모드를 끄거나 예약을 켠 주기에 거짓이 되고 그 카드로는 다시 참이 되지 않는다
- **출처:** REQ-7.4-A2, REQ-7.4-A10, REQ-7.4-A12, REQ-7.4-A14, REQ-8.5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(SunOnlyA, (StartBindA or pre(SunOnlyA)) and UserA != 0 and not BeenOnA and SolarOnA and not PrioA and not SchedOnA and (PendingA or JoinLeftA > ms(0) or (PausedA and SunWaitA)))` | 조건부 증명 |
| C2 | 항상 | `iff(SunOnlyB, (StartBindB or pre(SunOnlyB)) and UserB != 0 and not BeenOnB and SolarOnB and not PrioB and not SchedOnB and (PendingB or JoinLeftB > ms(0) or (PausedB and SunWaitB)))` | 조건부 증명 |

### CHG-115 태양광만 기다린 시간

**Where** 커넥터 A와 B 각각의 경우, **While** `SunOnly`가 참인 동안, 충전 제어기는 `AuthAge`를, `StartBind`가 참이면 그 카드를 댄 뒤 시계로 흐른 분(`CardMinutes`)으로, 아니면 직전 주기의 값에 이번 주기에 시계가 나아간 분(`ClockStep`)을 더하되 1440에서 멈춘 값으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 카드를 댄 때부터 24시간을 재야 한다
- **검증:** 시험: 시각 720에 카드를 대고 725에 시작을 누른 주기에 5이고, 시각이 1분 갈 때마다 1씩 는다. 시각이 1439에서 0이 되어도 1만 늘고, 다음 날 719에 1439, 720에 1440이다. 시각이 그대로이면 몇 주기가 지나도 늘지 않는다
- **출처:** REQ-7.4-A2, REQ-7.4-A10, REQ-7.4-A15, REQ-7.4-A16

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SunOnlyA` | `AuthAgeA == (CardMinutes if StartBindA else min(pre(AuthAgeA) + ClockStep, minute(1440)))` | 조건부 증명 |
| C2 | `SunOnlyB` | `AuthAgeB == (CardMinutes if StartBindB else min(pre(AuthAgeB) + ClockStep, minute(1440)))` | 조건부 증명 |

### CHG-116 충전한 적이 있거나 인증이 없으면 태양광만 기다린 차가 아님

**Where** 커넥터 A와 B 각각의 경우, **While** `Lock`이나 `BeenOn`이 참이거나 `User`가 0인 동안, 충전 제어기는 `SunOnly`를 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 한 번이라도 충전한 차의 인증이 24시간 뒤에 지워지면 잠긴 차를 풀 카드가 없어진다
- **검증:** 시험: 충전이 끝났지만 잠겨 있는 차는 24시간이 지나도 `user`와 잠금이 그대로이다
- **출처:** REQ-7.4-A2, REQ-7.4-A11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `LockA or BeenOnA or UserA == 0` | `not SunOnlyA` | 조건부 증명 |
| C2 | `LockB or BeenOnB or UserB == 0` | `not SunOnlyB` | 조건부 증명 |

### CHG-117 그 밖의 차는 24시간을 세지 않음

**Where** 커넥터 A와 B 각각의 경우, **While** `SunOnly`가 거짓인 동안, 충전 제어기는 `AuthAge`를 0으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 예약, 집의 여유, 차례, 고장을 기다린 차와 충전한 적이 있는 차에는 24시간 제한을 쓰지 않는다
- **검증:** 시험: 예약을 켠 차가 예약 시간 내내 여유가 없어 한 번도 충전하지 못했어도 0이고, 다음 날 시작 시각에 카드를 다시 대지 않아도 충전한다
- **출처:** REQ-7.4-A2, REQ-7.4-A10, REQ-7.4-A15

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not SunOnlyA` | `AuthAgeA == minute(0)` | 조건부 증명 |
| C2 | `not SunOnlyB` | `AuthAgeB == minute(0)` | 조건부 증명 |

### CHG-118 우선 버튼으로 걸고 풂

충전 제어기는 매 주기에 `PrioA`를, `PrioTakeA`가 참이거나(우선이 없던 A에서 버튼을 새로 눌러 걸 수 있음) `PrioKeepA`가 참이고(걸려 있던 우선을 버튼, 다 참, 차 빠짐, 주인의 카드, 정지, 리셋 대기, 충전의 끝 때문에 풀 까닭이 없음) `PrioTakeB`가 거짓이면 참으로 아니면 거짓으로 하고, `PrioB`를, `PrioTakeA`가 거짓이면서 `PrioTakeB`나 `PrioKeepB`가 참이면 참으로 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 카드를 대고 충전을 걸어 둔 차가 갑자기 급해졌을 때 버튼 하나로 먼저 채울 수 있어야 하고, 끝난 충전의 우선이 다음 충전에 남으면 안 된다
- **검증:** 시험: 충전 중이거나, 차의 준비나 여유나 태양광이나 차례나 예약 시각을 기다리는 인증된 차에서 우선 버튼을 새로 누른 그 주기에 `prio` 1이고, 버튼을 떼어도 계속 1이다. 떼었다가 다시 누르면 그 주기에 0이다. 누르고 있는 동안에는 바뀌지 않는다. A에 걸려 있을 때 B에서 누르면 그 주기에 `prio_a` 0, `prio_b` 1이다. 우선이 없을 때 두 버튼을 같은 주기에 누르면 A만 1이다. 카드를 대지 않은 차, 충전이 끝나 잠겨만 있는 차, 다 찬 차, 리셋을 기다리는 차에서 누르면 0이고 상대의 우선은 그대로이다. 차 상태가 3이나 0이 된 주기와 인증된 카드를 댄 주기에 0이다. 초과 전류로 끊긴 다음 주기에 0이다. 여유가 없거나 첫 번째나 두 번째 고장으로 쉬는 동안에는 1이고, 세 번째 고장으로 `need_reset`이 1이 된 그 주기에 0이며 리셋한 뒤에도 다시 누를 때까지 0이다
- **출처:** REQ-8.1, REQ-8.2, REQ-8.5, REQ-8.6, REQ-8.3-A2, REQ-8.3-A4, REQ-8.6-A1, REQ-8.2-A1, REQ-8.5-A2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(PrioA, PrioTakeA or (PrioKeepA and not PrioTakeB))` | 조건부 증명 |
| C2 | 항상 | `iff(PrioB, (PrioTakeB or PrioKeepB) and not PrioTakeA)` | 조건부 증명 |

### CHG-119 우선 버튼의 직전 값 기억

충전 제어기는 매 주기에 커넥터마다 `PrioHeld`를 이번 주기의 `PrioBtn`과 같게 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 한 번 누른 버튼이 주기마다 우선을 걸었다 풀었다 하면 안 된다
- **검증:** 시험: 버튼을 3초 동안 누르고 있어도 처음 한 주기만 새로 누른 것으로 본다. 버튼을 누른 채 전원을 넣거나 충전을 걸어도 우선이 걸리지 않는다
- **출처:** REQ-8.1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(PrioHeldA, PrioBtnA)` | 조건부 증명 |
| C2 | 항상 | `iff(PrioHeldB, PrioBtnB)` | 조건부 증명 |

### CHG-124 정전 직전의 충전을 이어 받음

**Where** 커넥터 A와 B 각각의 경우, **While** 정전 직전에 카드가 인증된 채 충전 중이거나 기다리는 중을 표시하고 있었던(`SaveLive`) 동안, **When** `FirstStep`이 참이면, 곧 전원이 들어온 뒤 첫 주기가 되면, 충전 제어기는 다른 계산에 쓰는 직전 값 `User`, `Owner`, `Paused`, `Back`, `BeenOn`, `Lock`, `Prio`를 `Prior`로 시작하는 정의식대로 정전 직전의 기록에서 정해야 하고, 그 결과로 같은 주기에, 차가 꽂혀 있고 다 차지 않았고 `CardStop`과 `Expire`가 거짓이면 `User`를 `SavedUser`와 같게 하고, 거기에 더해 기다림이 끝날 까닭(`StopOn`, `MissNow`, 시작 시각과 끝 시각이 같은 예약 때문에 `Closed`)도 없으면 `Back`을 참으로 하고, 충전하고 있었으면(`SaveRun`) 차가 있고 고장 표시가 없고 `CardStop`이 거짓일 때 `Lock`을 참으로 하고, 우선이 걸려 있었으면(상대의 `SavedPrio`는 거짓) 차가 꽂혀 있고 다 차지 않았고 `CardStop`과 `StopOn`이 거짓이고 리셋을 기다리지 않았고(`SavedNeedReset`이 거짓) 지금도 기다리지 않을 때(`NeedReset`이 거짓) `Prio`를 참으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 정전이 지나가도 사람이 손대지 않고 하던 충전을 이어야 아침에 차가 차 있다
- **검증:** 시험: 직전 기록이 표시등 2, 카드 7이고 차 상태 2이면 첫 주기에 릴레이 0, 허용 0, 표시등 4, 잠금 1, 카드 7이다. 직전 표시등이 4이면 같되 잠금은 0이다. 직전에 우선이 1이었으면 우선도 1이다. 직전 카드가 0이거나 표시등이 0, 1, 3이면 이어서 충전하지 않는다. 첫 주기에 카드 7을 대고 있으면 멈추고 풀린다
- **출처:** REQ-9.2, REQ-5.4, REQ-8.5, REQ-9.2-A1, REQ-9.2-A2, REQ-9.2-A3, REQ-9.2-A4, REQ-9.5-A1, REQ-9.2-A7, REQ-9.3-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `FirstStep and SaveLiveA and PluggedNotFullA and not CardStopA and not ExpireA` | `UserA == SavedUserA` | 조건부 증명 |
| C2 | `FirstStep and SaveLiveB and PluggedNotFullB and not CardStopB and not ExpireB` | `UserB == SavedUserB` | 조건부 증명 |
| C3 | `FirstStep and SaveLiveA and PluggedNotFullA and not CardStopA and not StopOnA and not ExpireA and not MissNowA and not (ClosedA and SchedStartA == SchedEndA)` | `BackA` | 조건부 증명 |
| C4 | `FirstStep and SaveLiveB and PluggedNotFullB and not CardStopB and not StopOnB and not ExpireB and not MissNowB and not (ClosedB and SchedStartB == SchedEndB)` | `BackB` | 조건부 증명 |
| C5 | `FirstStep and SaveRunA and CarA != 'NoCar' and FaultA == 'NoFault' and not CardStopA` | `LockA` | 조건부 증명 |
| C6 | `FirstStep and SaveRunB and CarB != 'NoCar' and FaultB == 'NoFault' and not CardStopB` | `LockB` | 조건부 증명 |
| C7 | `FirstStep and SaveLiveA and SavedPrioA and not SavedPrioB and not SavedNeedResetA and PluggedNotFullA and not NeedResetA and not CardStopA and not StopOnA` | `PrioA` | 조건부 증명 |
| C8 | `FirstStep and SaveLiveB and SavedPrioB and not SavedPrioA and not SavedNeedResetB and PluggedNotFullB and not NeedResetB and not CardStopB and not StopOnB` | `PrioB` | 조건부 증명 |

### CHG-125 리셋 대기와 고장 표시를 이어 받음

**Where** 커넥터 A와 B 각각의 경우, **While** 정전 직전의 기록이 있는(`SavedOk`) 동안, **When** `FirstStep`이 참이면, 곧 전원이 들어온 뒤 첫 주기가 되면, 충전 제어기는 다른 계산에 쓰는 직전 값 `NeedReset`, `Fault`, `FaultCount`를 `Prior`로 시작하는 정의식대로 정전 직전의 기록에서 정해야 하고, 그 결과로 같은 주기에, 리셋을 기다리고 있었으면(`SavedNeedReset`) 차가 있는지와 관계없이 `NeedReset`을 참으로 하고 `Fault`를 `NoFault`가 아닌 값으로 하며, 고장을 표시하고 있었으면(`SavedFault`가 `NoFault`가 아님) 원인이 없는 동안(`Cause`가 거짓) `Fault`를 `SavedFault`와 같게 해야 한다

- **분류:** 안전 · 필수 · EARS 복합
- **근거:** 되풀이해서 고장 난 커넥터를 차단기를 내렸다 올리는 것만으로 다시 쓰지 않게 한다
- **검증:** 시험: 직전 기록이 고장 1, 리셋 대기 1이면 첫 주기부터 고장 1, 리셋 대기 1, 릴레이 0이고 원인이 없어도 리셋 버튼을 새로 누를 때까지 그대로이다. 리셋 버튼을 누른 채 전원이 들어와도 풀리지 않는다. 직전 기록이 고장 2, 리셋 대기 0이고 원인이 없으면 첫 주기부터 고장 2이고 60초가 지나면 0이다. 그 뒤 새 고장이 두 번 나면 리셋 대기가 1이다
- **출처:** REQ-9.6, REQ-6.4, REQ-6.5, REQ-9.2-A5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `FirstStep and SavedOk and SavedNeedResetA` | `NeedResetA and FaultA != 'NoFault'` | 조건부 증명 |
| C2 | `FirstStep and SavedOk and SavedNeedResetB` | `NeedResetB and FaultB != 'NoFault'` | 조건부 증명 |
| C3 | `FirstStep and SavedOk and SavedFaultA != 'NoFault' and not CauseA` | `FaultA == SavedFaultA` | 조건부 증명 |
| C4 | `FirstStep and SavedOk and SavedFaultB != 'NoFault' and not CauseB` | `FaultB == SavedFaultB` | 조건부 증명 |

### CHG-126 끝난 충전을 이어 받음

**Where** 커넥터 A와 B 각각의 경우, **While** 정전 직전의 기록이 있는(`SavedOk`) 동안, **When** `FirstStep`이 참이면, 곧 전원이 들어온 뒤 첫 주기가 되면, 충전 제어기는 다른 계산에 쓰는 직전 값 `Lamp`, `BeenFull`, `Missed`, `Skip`, `WasOpen`을 `Prior`로 시작하는 정의식대로 정전 직전의 기록에서 정해야 하고, 그 결과로 같은 주기에, 완료를 표시하고 있었으면(`SaveDone`) 차가 준비 안 됨일 때도 `Lamp`를 `Done`으로 하고, 완료를 표시하던 잠긴 차(`SavedUser`가 0이 아니고 고장 기록이 없음)이면 차가 있고 고장 표시가 없고 `CardStop`이 거짓일 때 `Lock`을 참으로 하고, 카드가 인증된 채 완료나 꽂혀 있음을 표시하고 있었고 정전된 때의 예약 시간이 아직 끝나지 않았으면(`SameSlot`) 지금도 예약 시간 안이고 차가 있을 때 `Skip`을 참으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 이미 끝난 충전이 정전 때문에 다시 시작되거나, 다 찬 차가 주인 모르게 풀리지 않게 한다
- **검증:** 시험: 직전 기록이 표시등 3, 카드 7이고 차 상태 3이면 첫 주기에 표시등 3, 잠금 1, 카드 7이고 카드 7을 대면 풀린다. 차 상태가 1이어도 표시등은 3이다. 예약 23시~7시에서 2시에 정전됐다가 4시에 돌아온 뒤 그 차가 다시 전기를 요구해도 7시까지 저절로 시작하지 않는다
- **출처:** REQ-9.2, REQ-5.4, REQ-5.5-A3, REQ-6.5-A2, REQ-4.2-A1, REQ-9.5-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `FirstStep and SaveDoneA and CarA == 'NotReady'` | `LampA == 'Done'` | 조건부 증명 |
| C2 | `FirstStep and SaveDoneB and CarB == 'NotReady'` | `LampB == 'Done'` | 조건부 증명 |
| C3 | `FirstStep and SaveDoneA and SavedUserA != 0 and SavedFaultA == 'NoFault' and not SavedNeedResetA and CarA != 'NoCar' and FaultA == 'NoFault' and not CardStopA` | `LockA` | 조건부 증명 |
| C4 | `FirstStep and SaveDoneB and SavedUserB != 0 and SavedFaultB == 'NoFault' and not SavedNeedResetB and CarB != 'NoCar' and FaultB == 'NoFault' and not CardStopB` | `LockB` | 조건부 증명 |
| C5 | `FirstStep and SavedOk and SavedUserA != 0 and SavedLampA in {'Plugged', 'Done'} and SameSlotA and SchedOnA and WindowA and CarA != 'NoCar'` | `SkipA` | 조건부 증명 |
| C6 | `FirstStep and SavedOk and SavedUserB != 0 and SavedLampB in {'Plugged', 'Done'} and SameSlotB and SchedOnB and WindowB and CarB != 'NoCar'` | `SkipB` | 조건부 증명 |

### CHG-127 정전된 시간만큼 예약을 이어 받음

**Where** 커넥터 A와 B 각각의 경우, **While** 정전 직전의 기록이 있는(`SavedOk`) 동안, **When** `FirstStep`이 참이면, 곧 전원이 들어온 뒤 첫 주기가 되면, 충전 제어기는 다른 계산에 쓰는 직전 값 `ClockHeld`와 `Extra`를 `Prior`로 시작하는 정의식대로 정전 직전의 기록에서 정해야 하고, 그 결과로 같은 주기에, 예약 시간 안에서 충전하고 있었으면(`SaveRun`과 `CutOpen`) 차가 있을 때 `Extra`를 정전된 시각(`CutClock`)부터 예약 끝 시각까지의 분과 같게 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 정전된 동안 못 한 충전을 채워야 아침에 차가 덜 차 있지 않다
- **검증:** 시험: 예약 23시~7시(1380~420)로 충전하던 차가 120분 정전된 뒤 4시(240)에 돌아오면 첫 주기의 `Extra`가 300이어서 9시까지 충전한다. 6시에 정전되어 8시에 돌아오면 60이어서 9시까지이다. 정전 때 기다리는 중이었거나 예약 시간 밖에서 우선으로 충전하고 있었으면 0이다
- **출처:** REQ-9.3, REQ-4.3, REQ-9.3-A1, REQ-9.3-A2, REQ-9.3-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `FirstStep and SaveRunA and CutOpenA and CarA != 'NoCar'` | `ExtraA == (SchedEndA + minute(1440) - CutClock) % 1440` | 증명됨 |
| C2 | `FirstStep and SaveRunB and CutOpenB and CarB != 'NoCar'` | `ExtraB == (SchedEndB + minute(1440) - CutClock) % 1440` | 증명됨 |

### CHG-128 전원이 들어온 뒤의 시간 세기

충전 제어기는 매 주기에 `BackAge`를 직전 주기의 값보다 100 늘리되(첫 주기에 0이 된다) 600000에서 멈춰야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 5분 뒤에 이어서 충전하려면 전기가 들어온 뒤의 시간을 알아야 한다
- **검증:** 시험: 첫 주기에 0, 다음 주기에 100이고 3001번째 주기에 300000이다. 10분이 지나면 600000에서 멈춘다
- **출처:** REQ-9.4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `BackAge == min(pre(BackAge) + ms(100), ms(600000))` | 조건부 증명 |

### CHG-138 처음 상태를 알아보는 음수 시간

**While** 다음 가운데 하나라도 처음 값이 아닌 동안, 곧 어느 커넥터든 `Relay`, `Pending`, `StopHeld`, `HoldLive`, `NeedPress`, `SchedHold`, `Stopped`, `LongRest`, `Hot`, `HeatLow`, `SunOnly`가 참이거나, `Offer`, `JoinLeft`, `RefillLeft`, `OverTime`, `RoomTime`, `SunTime`, `ShortTime`, `ClearTime`, `AuthAge`, `GapLeft`가 0보다 크거나, `HotCap`이 320보다 작거나, `CardWait`나 `CardHeld`가 0이 아니거나, `StartHeld`나 `PrioHeld`나 `ResetHeld`가 거짓인 동안, 충전 제어기는 `BackAge`를 0 이상으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 첫 주기에만 정전 직전의 기록을 쓰려면, 한 주기라도 돈 뒤의 상태를 처음 상태로 잘못 알아보지 않아야 한다
- **검증:** 시험: 첫 `ctrl_step`이 끝난 뒤로 `BackAge`가 음수인 주기는 없다
- **출처:** REQ-9.4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `RelayA or OfferA > dA(0) or PendingA or JoinLeftA > ms(0) or RefillLeftA > ms(0) or StopHeldA or HoldLiveA or NeedPressA or SchedHoldA or StoppedA or LongRestA or HotA or HeatLowA or HotCapA < dA(320) or OverTimeA > ms(0) or RoomTimeA > ms(0) or SunTimeA > ms(0) or ShortTimeA > ms(0) or ClearTimeA > ms(0) or SunOnlyA or AuthAgeA > minute(0) or not PrioHeldA or not StartHeldA or RelayB or OfferB > dA(0) or PendingB or JoinLeftB > ms(0) or RefillLeftB > ms(0) or StopHeldB or HoldLiveB or NeedPressB or SchedHoldB or StoppedB or LongRestB or HotB or HeatLowB or HotCapB < dA(320) or OverTimeB > ms(0) or RoomTimeB > ms(0) or SunTimeB > ms(0) or ShortTimeB > ms(0) or ClearTimeB > ms(0) or SunOnlyB or AuthAgeB > minute(0) or not PrioHeldB or not StartHeldB or not ResetHeld or CardWait != 0 or CardHeld != 0 or GapLeft > ms(0)` | `BackAge >= ms(0)` | 조건부 증명 |

### CHG-129 정전 뒤 이어서 충전하려고 기다리는 중인지 기억

충전 제어기는 매 주기에 커넥터마다 `Back`을, 직전 주기의 `Back`이 참이고 `Relay`가 거짓이고 `User`가 0이 아니며, `Pending`이나 `Paused`가 참이거나 `JoinLeft`가 0보다 크거나 전원이 들어온 지 5분이 되기 전(직전 주기의 `BackAge`에 100을 더한 값이 300000보다 작음)에 `SchedWait`가 참이면 참으로 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 정전 뒤 처음 한 번만 5분과 1분을 기다리게 한다
- **검증:** 시험: 정전 전에 충전하던 차는 첫 주기부터 참이고 릴레이가 붙은 주기에 거짓이 된다. 그 뒤 여유가 모자라 쉬어도 거짓이다. 예약 시각을 기다리던 차는 5분이 되면 거짓이 된다
- **출처:** REQ-9.2, REQ-9.4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(BackA, PriorBackA and not RelayA and UserA != 0 and (PendingA or PausedA or JoinLeftA > ms(0) or (SchedWaitA and pre(BackAge) + ms(100) < ms(300000))))` | 조건부 증명 |
| C2 | 항상 | `iff(BackB, PriorBackB and not RelayB and UserB != 0 and (PendingB or PausedB or JoinLeftB > ms(0) or (SchedWaitB and pre(BackAge) + ms(100) < ms(300000))))` | 조건부 증명 |

### CHG-133 정전 뒤 5분 동안은 이어서 충전하지 않음

**Where** 커넥터 A와 B 각각의 경우, **While** `BackHold`가 참인 동안, 곧 정전 직전에 충전하거나 기다리던 차가 이어서 충전하려고 기다리는데 전원이 들어온 지 5분이 되지 않은 동안, 충전 제어기는 카드나 시작 버튼이나 우선과 관계없이 `Relay`를 거짓으로 해야 한다

- **분류:** 안전 · 필수 · EARS 복합
- **근거:** 전기가 들어오면 집 안의 전기 제품이 한꺼번에 켜져 차단기가 떨어질 수 있다
- **검증:** 시험: 정전 전에 충전하던 차는 첫 주기를 0초로 셀 때 299.9초까지 0이다. 그 사이에 시작 버튼이나 우선 버튼을 눌러도 0이고, 시작 버튼 때문에 취소되지도 않는다. 정전 전에 충전하거나 기다리던 차가 아니면 카드를 대고 시작을 누른 주기에 바로 1이다
- **출처:** REQ-9.4, REQ-9.2-A4, REQ-9.5-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `BackHoldA` | `not RelayA` | 조건부 증명 |
| C2 | `BackHoldB` | `not RelayB` | 조건부 증명 |

### CHG-130 이어서 붙는 두 커넥터의 1분 세기

충전 제어기는 매 주기에 `GapLeft`를, 어느 커넥터든 직전 주기의 `Back`이 참이고 이번 주기의 `Relay`가 참이면(정전 뒤 이어서 막 붙었으면) 60000으로 아니면 `GapNow`(직전 주기의 값에서 100을 뺀 값, 0보다 작아지지 않는다)로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 두 대가 1분 간격을 두고 붙게 하려면 앞의 차가 붙은 뒤의 시간을 알아야 한다
- **검증:** 시험: 정전 전에 충전하던 A가 붙은 주기에 60000, 다음 주기에 59900이고 600주기 뒤에 0이다
- **출처:** REQ-9.4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `GapLeft == (ms(60000) if (PriorBackA and RelayA) or (PriorBackB and RelayB) else GapNow)` | 조건부 증명 |

### CHG-131 정전 뒤 두 대는 1분 간격을 두고 이어서 붙임

**Where** 커넥터 A와 B 각각의 경우, **If** `JoinBack`이 참이면, 곧 정전 뒤 이어서 충전하려는 커넥터가 충전할 수 있게 되었는데 상대 커넥터도 같은 주기에 그렇게 되어 먼저 붙거나, 정전 뒤 어느 커넥터가 이어서 붙은 지 1분이 되지 않았는데 상대 커넥터가 충전하면, 충전 제어기는 같은 주기에 `JoinLeft`를, 두 커넥터가 같은 주기에 충전할 수 있게 되었으면(`BackBoth`) 60000으로 아니면 `GapNow`와 1000 가운데 큰 값으로 해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 두 대가 한꺼번에 붙어 집의 전류가 갑자기 늘지 않게 한다
- **검증:** 시험: 정전 전에 두 대가 충전하고 있었고 여유 400, 케이블이 둘 다 320이면 첫 주기를 0초로 셀 때 300.0초에 A가 1, 320이고 B는 0, 표시등 4이다. 359.0초에 A가 200으로 낮아지고 360.0초에 B가 1, 200이 된다. 둘 다 예약이 없는 때의 순서이고, 다른 순서는 CHG-140에 있다. A가 고장으로 늦어 310.0초에 붙을 수 있게 되면 300.0초에 B가 붙고 A는 360.0초에 붙는다. 앞의 차가 그사이 끝나면 다른 차는 그 주기에 붙는다
- **출처:** REQ-9.4, REQ-3.3-A1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `JoinBackA` | `JoinLeftA == (ms(60000) if BackBoth else max(GapNow, ms(1000)))` | 조건부 증명 |
| C2 | `JoinBackB` | `JoinLeftB == (ms(60000) if BackBoth else max(GapNow, ms(1000)))` | 조건부 증명 |

### CHG-132 늘려 준 예약 시간 줄이기

충전 제어기는 매 주기에 커넥터마다 `Extra`를 `ExtraNow`(정전 때 예약 시간 안에서 충전하던 차가 더 충전해도 되는 분. 시계를 따라 줄고, 예약이 꺼졌거나 예약 시각을 고쳤거나 시작 시각과 끝 시각이 같거나 차가 없거나 직전 주기에 충전하거나 기다리던 충전이 없으면 0)와 같게 해야 한다

- **분류:** 안전 · 필수 · EARS 상시
- **근거:** 비싼 시간에 충전하는 것을 정전된 시간만큼으로 막는다
- **검증:** 시험: 4시에 300이던 값은 5시에 240, 9시에 0이고 그 주기에 전기가 끊긴다. 8시에 차가 다 차거나 주인이 카드로 멈추면 다음 주기에 0이고, 그 뒤에는 예약 시간 밖이어서 시작을 눌러도 충전하지 않는다
- **출처:** REQ-9.3, REQ-4.5

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `ExtraA == ExtraNowA` | 증명됨 |
| C2 | 항상 | `ExtraB == ExtraNowB` | 증명됨 |

### CHG-139 전기가 돌아온 지 10분 안에 다시 충전

**Where** 커넥터 A와 B 각각의 경우, **While** 정전 뒤 이어서 충전하려고 기다리던(직전 주기의 `Back`이 참) 차가 전기가 돌아온 지 5분이 지나 더 기다릴 까닭이 없는(`BackHold`가 거짓) 동안, **When** `Ready`가 참이면, 곧 충전을 원하고 고장이 없고 집의 여유와 태양광이 넉넉한 것이 이어졌고 양보할 때도 아니면, 충전 제어기는 같은 주기에 `Relay`를 참으로 하거나, 상대 커넥터와의 차례를 기다리도록 `JoinLeft`를 0보다 크게 해야 한다

- **분류:** 신뢰성 · 필수 · EARS 복합
- **근거:** 10분이 지나도 멈춰 있으면 고장 난 줄 알고 전화가 온다
- **검증:** 시험: 정전 전에 충전하던 차에 고장이 없고 여유와 태양광이 넉넉하면 300.0초에, 두 대이면 다른 쪽이 360.0초에 릴레이 1이어서 늦어도 600초 전에는 두 대 모두 1이다. 여유 59이면 600초가 지나도 0이고, 60 이상이 10초 이어진 주기에 1이다
- **출처:** REQ-9.5, REQ-9.2, REQ-4.4-A1, REQ-9.5-A1, REQ-9.3-A3

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `PriorBackA and not BackHoldA and ReadyA` | `RelayA or JoinLeftA > ms(0)` | 조건부 증명 |
| C2 | `PriorBackB and not BackHoldB and ReadyB` | `RelayB or JoinLeftB > ms(0)` | 조건부 증명 |

### CHG-134 충전을 원하는지 정함

충전 제어기는 매 주기에 커넥터마다 `Want`를, `Car`가 `Request`이고, `StopOn`과 `OverCut`과 `RestCancel`과 `Expire`와 `Closed`가 모두 거짓이고, `StartReq`나 `Auto`나 직전 주기의 `Relay`나 직전 주기의 `Pending`이나 `PreWait`가 참이면 참으로 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 시작 요청, 예약, 이어지던 충전, 기다리던 충전을 한 기준으로 본다
- **검증:** 시험: 차 상태 2로 충전 중이면 1, 차 상태가 1이나 3이면 0이다. 예약 시간 밖이면 0이다. 정전에서 돌아와 5분을 기다리는 동안에도 1이다
- **출처:** REQ-9.2

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(WantA, CarA == 'Request' and not StopOnA and not OverCutA and not RestCancelA and not ExpireA and not ClosedA and (StartReqA or AutoA or pre(RelayA) or pre(PendingA) or PreWaitA))` | 조건부 증명 |
| C2 | 항상 | `iff(WantB, CarB == 'Request' and not StopOnB and not OverCutB and not RestCancelB and not ExpireB and not ClosedB and (StartReqB or AutoB or pre(RelayB) or pre(PendingB) or PreWaitB))` | 조건부 증명 |

### CHG-135 충전해도 되는 형편인지 정함

충전 제어기는 매 주기에 커넥터마다 `GoOk`를, `RoomOk`가 참이고 `Fault`가 `NoFault`이고 `SunOk`가 참이고 `Yield`와 `Give`와 `BackHold`가 모두 거짓이면 참으로 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 충전을 막는 까닭을 한곳에 모은다
- **검증:** 시험: 여유 60, 고장 없음, 태양광 모드 꺼짐이면 1이고 여유 59이면 0이다. 정전 전에 충전하던 차는 전기가 돌아온 지 299.9초까지 0이다
- **출처:** REQ-9.4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(GoOkA, RoomOk and FaultA == 'NoFault' and SunOkA and not YieldA and not GiveA and not BackHoldA)` | 조건부 증명 |
| C2 | 항상 | `iff(GoOkB, RoomOk and FaultB == 'NoFault' and SunOkB and not YieldB and not GiveB and not BackHoldB)` | 조건부 증명 |

### CHG-136 이번 주기에 충전할 수 있는지 정함

충전 제어기는 매 주기에 커넥터마다 `Ready`를, `Want`와 `GoOk`가 참이고, 직전 주기의 `Paused`가 거짓이거나 `ResumeOk`가 참이면 참으로 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 차례를 정하려면 두 커넥터가 저마다 충전할 수 있는지 먼저 알아야 한다
- **검증:** 시험: 쉬던 차는 여유가 이어진 지 9.9초이면 0, 10초이면 1이다. 충전 중이던 차는 여유가 60이면 계속 1이다
- **출처:** REQ-9.4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(ReadyA, WantA and GoOkA and (not PriorPausedA or ResumeOkA))` | 조건부 증명 |
| C2 | 항상 | `iff(ReadyB, WantB and GoOkB and (not PriorPausedB or ResumeOkB))` | 조건부 증명 |

### CHG-137 차례를 기다려야 하는지 정함

충전 제어기는 매 주기에 커넥터마다 `JoinHold`를, `JoinNew`나 `JoinRefill`이나 `JoinBack`이나 `JoinKeep`이 참이면(커넥터 B는 `JoinLate`나 `JoinPress`가 참일 때도) 참으로 아니면 거짓으로 해야 한다

- **분류:** 기능 · 필수 · EARS 상시
- **근거:** 차례를 기다리는 까닭이 여럿이어도 릴레이를 붙이지 않는 규칙은 하나로 둔다
- **검증:** 시험: 둘이 함께 시작하면 A는 0, B는 1이다. 정전 뒤 A가 300.0초에 붙으면 B는 300.0초부터 359.9초까지 1이고 360.0초에 0이다
- **출처:** REQ-3.3-A1, REQ-3.5-A4, REQ-3.5-A26, REQ-3.5-A27, REQ-9.4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `iff(JoinHoldA, JoinNewA or JoinRefillA or JoinBackA or JoinKeepA)` | 조건부 증명 |
| C2 | 항상 | `iff(JoinHoldB, JoinNewB or JoinRefillB or JoinBackB or JoinLate or JoinPress or JoinKeepB)` | 조건부 증명 |

### CHG-140 정전 뒤 두 대 가운데 먼저 붙일 쪽

**If** `BackBoth`가 참이면, 곧 정전 뒤 이어서 충전하려는 두 커넥터가 같은 주기에 충전할 수 있게 되면, 충전 제어기는 같은 주기에, 먼저 붙일 쪽(우선이 걸린 쪽. 어느 쪽에도 우선이 없으면 한쪽만 예약이 켜져 있을 때 그쪽, 둘 다 켜져 있을 때 지금부터 원래 예약 끝 시각까지 남은 시간(`EndLeft`, 정전된 시간만큼 늦춰 준 것은 넣지 않는다)이 짧은 쪽이고, 둘 다 예약이 꺼져 있거나 남은 시간이 같으면 A이다. `BFirst`가 참이면 B, 거짓이면 A가 이 쪽이다)의 `Relay`를 참으로 하고 다른 쪽의 `JoinLeft`를 60000(1분)으로 해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 충전할 수 있는 시간이 먼저 끝나는 차가 덜 손해 보게 한다
- **검증:** 시험: 정전 전에 두 대가 충전하고 있었고 여유 400, 둘 다 우선이 없다. 둘 다 예약이 없으면 300.0초에 A, 360.0초에 B이다. B만 예약이 켜져 있으면 300.0초에 B, 360.0초에 A이다. 지금 4시이고 예약이 A는 23시~7시, B는 23시~5시이면 B가 먼저이고, A가 23시~5시, B가 23시~7시이면 A가 먼저이다. 끝 시각이 자정을 사이에 두고 A 1시, B 23시 30분이고 지금 23시이면 B가 먼저이다. A에 우선이 걸려 있으면 예약이 어떻든 A가 먼저이고, B에 걸려 있으면 B가 먼저이다. 둘 다 23시~7시이면 A가 먼저이다. A는 23시~7시인데 정전으로 9시까지 늦춰졌고 B는 23시~8시로 기다리던 중이면, 지금 4시에 A가 먼저이다. 6시부터 정전되어 지금 8시이고 A는 23시~7시, B는 23시~10시이면 B가 먼저이다
- **출처:** REQ-9.4-A1, REQ-9.4-A2, REQ-9.4

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `BackBoth and not BFirst` | `RelayA and JoinLeftB == ms(60000)` | 조건부 증명 |
| C2 | `BackBoth and BFirst` | `RelayB and JoinLeftA == ms(60000)` | 조건부 증명 |

## 증명된 성질

| ID | 성질 | 식 | 판정 |
|---|---|---|---|
| CHG-P1 | 직전 주기까지 통하던 전기는 인증된 카드를 새로 대거나, 차가 더 요구하지 않거나, 너무 많이 써서 끊는 경우(`OverCut`)이거나, 집의 여유나 남는 태양광이나 태양광 차나 우선이 걸린 차가 끝나기나 고장이 풀리기를 기다리며 쉬는 때이거나, 예약 시간 밖(`Closed`)이 아니면 끊기지 않는다 | `(implies(pre(RelayA) and CarA == 'Request' and not (CardId != 0 and CardId == PriorUserA and CardId != pre(CardHeld)) and not OverCutA and not ClosedA, RelayA or PausedA)) and (implies(pre(RelayB) and CarB == 'Request' and not (CardId != 0 and CardId == PriorUserB and CardId != pre(CardHeld)) and not OverCutB and not ClosedB, RelayB or PausedB))` | 증명됨 (2단계 귀납) |
| CHG-P2 | 잠기지 않은 커넥터에서 정지 버튼이 눌려 있으면 전기가 통하지 않고 차에 전류를 허용하지도 않는다 | `(implies(StopBtnA and not PriorLockA, not RelayA and OfferA == dA(0))) and (implies(StopBtnB and not PriorLockB, not RelayB and OfferB == dA(0)))` | 증명됨 (1단계 귀납) |
| CHG-P3 | 전기가 끊겨 있다가 통하는 것은 시작 버튼이 눌려 있거나 직전 주기에 기다리는 중을 표시하고 있었을 때와, 예약이 켜져 있고 예약 시간 안이며 차가 충전을 요구할 때뿐이다. 어느 때든 그 커넥터에 인증된 카드가 있다 | `(implies(rise(RelayA), UserA != 0 and (StartBtnA or PriorLampA == 'Waiting' or (SchedOnA and WindowA and CarA == 'Request')))) and (implies(rise(RelayB), UserB != 0 and (StartBtnB or PriorLampB == 'Waiting' or (SchedOnB and WindowB and CarB == 'Request'))))` | 증명됨 (2단계 귀납) |
| CHG-P9 | 직전 주기에 잠기지 않은 커넥터에서 정지가 눌려 있었다면 시작 버튼이 눌려 있을 때만 전기가 통한다 | `(implies(pre(StopHeldA) and RelayA, StartBtnA)) and (implies(pre(StopHeldB) and RelayB, StartBtnB))` | 증명됨 (2단계 귀납) |
| CHG-P4 | 전기가 통하는 동안 차에 허용한 전류는 케이블이 버티는 값 이하이고 차가 전류를 너무 많이 쓴 시간은 5초 이하이다 | `(implies(RelayA, OfferA <= CableA and OverTimeA <= ms(5000))) and (implies(RelayB, OfferB <= CableB and OverTimeB <= ms(5000)))` | 증명됨 (1단계 귀납) |
| CHG-P5 | 차에 전류를 허용할 때는 6A 이상이다. 다만 두 차가 쓸 수 있는 전류가 12A보다 적고 상대 커넥터에도 전기가 통하거나 기다리는 중을 표시하고 있을 때와, 직전 주기에 어느 커넥터에 6A보다 적게 허용했다가 0.1A 올린 때는 3A 이상이다 | `(OfferA == dA(0) or OfferA >= dA(60) or (OfferA >= dA(30) and (((HomeLimit if HomeLimit >= dA(100) else dA(200)) - LastLoad < dA(120) and (RelayB or LampB == 'Waiting')) or (pre(OfferA) > dA(0) and OfferA == pre(OfferA) + dA(1)) or (pre(OfferB) > dA(0) and OfferA == pre(OfferB) + dA(1))))) and (OfferB == dA(0) or OfferB >= dA(60) or (OfferB >= dA(30) and (((HomeLimit if HomeLimit >= dA(100) else dA(200)) - LastLoad < dA(120) and (RelayA or LampA == 'Waiting')) or (pre(OfferA) > dA(0) and OfferB == pre(OfferA) + dA(1)) or (pre(OfferB) > dA(0) and OfferB == pre(OfferB) + dA(1)))))` | 증명됨 (1단계 귀납) |
| CHG-P6 | 완료 표시가 켜진 동안에는 전기가 끊겨 있다 | `(implies(LampA == 'Done', not RelayA)) and (implies(LampB == 'Done', not RelayB))` | 증명됨 (1단계 귀납) |
| CHG-P8 | 차가 다 찼다고 하면 그 주기에 완료가 표시되고 전기가 끊긴다 | `(implies(CarA == 'Full', LampA == 'Done' and not RelayA)) and (implies(CarB == 'Full', LampB == 'Done' and not RelayB))` | 증명됨 (1단계 귀납) |
| CHG-P7 | 차가 충전을 요구하고 있지 않으면 커넥터에 전기가 통하지 않는다 | `(implies(CarA != 'Request', not RelayA)) and (implies(CarB != 'Request', not RelayB))` | 증명됨 (1단계 귀납) |
| CHG-P10 | 차의 준비를 기다리는 동안 시작 요청을 받은 뒤 흐른 시간은 60초보다 짧다 | `(implies(PendingA, WaitTimeA < ms(60000))) and (implies(PendingB, WaitTimeB < ms(60000)))` | 증명됨 (1단계 귀납) |
| CHG-P11 | 시작을 새로 누르지 않았고 직전 주기에 `HoldLive`, `Pending`, `Paused`, `Relay`가 모두 거짓이고 `JoinLeft`가 0이었고, 예약 시간 안이면서 아직 저절로 시작할 수 있는 때(직전 주기의 `Skip`이 거짓)도 아니고, 예약된 충전을 기다리던 중에 예약이 꺼지거나 우선이 걸린 것(`SchedOff`)도 아니면, 정지를 떼더라도 전기가 통하거나 차의 준비나 집의 여유나 차례를 기다리거나 `HoldLive`가 참이 되지 않는다 | `(implies(not StartPressA and not pre(HoldLiveA) and not pre(PendingA) and not PriorPausedA and pre(JoinLeftA) == ms(0) and not pre(RelayA) and not (SchedOnA and WindowA and not PriorSkipA) and not SchedOffA, not RelayA and not PendingA and not PausedA and JoinLeftA == ms(0) and not HoldLiveA)) and (implies(not StartPressB and not pre(HoldLiveB) and not pre(PendingB) and not PriorPausedB and pre(JoinLeftB) == ms(0) and not pre(RelayB) and not (SchedOnB and WindowB and not PriorSkipB) and not SchedOffB, not RelayB and not PendingB and not PausedB and JoinLeftB == ms(0) and not HoldLiveB))` | 증명됨 (1단계 귀납) |
| CHG-P12 | 초과 전류로 끊는 주기(`OverCut`이 참)에는 전기가 끊기고 차의 준비나 집의 여유나 차례를 기다리지도 않으며 누르고 있던 시작도 쓸 수 없게 된다 | `(implies(OverCutA, not RelayA and not PendingA and not PausedA and JoinLeftA == ms(0) and not HoldLiveA)) and (implies(OverCutB, not RelayB and not PendingB and not PausedB and JoinLeftB == ms(0) and not HoldLiveB))` | 증명됨 (2단계 귀납) |
| CHG-P13 | `NeedPress`가 참인 동안에는 누르고 있는 시작을 정지를 떼는 순간 쓸 수 없다 | `(implies(NeedPressA, not HoldLiveA)) and (implies(NeedPressB, not HoldLiveB))` | 증명됨 (1단계 귀납) |
| CHG-P14 | `NeedPress`가 참인 동안에는 `HoldLive`가 거짓이고, 직전 주기에 `NeedPress`가 참이고 듣는 정지(`StopOn`)가 눌려 있었다면 이번 주기에 시작을 새로 누른 때에만 전기가 통한다 | `(implies(NeedPressA, not HoldLiveA) and implies(pre(NeedPressA) and pre(StopHeldA) and RelayA, StartPressA)) and (implies(NeedPressB, not HoldLiveB) and implies(pre(NeedPressB) and pre(StopHeldB) and RelayB, StartPressB))` | 증명됨 (2단계 귀납) |
| CHG-P15 | 전기가 통하는 커넥터가 있는 동안 다른 전기 제품의 전류 측정값이 정상이면 그 전류와 두 차에 허용한 전류의 합이 집 전체 한도 이하이고, 정상이 아니면 정상값이 없었던 시간이 60초 이하이다. 집 전체 한도는 입력값이 10.0A 이상이면 그 값이고, 10.0A보다 작으면 20.0A이다 | `implies(RelayA or RelayB, HomeLoad + OfferA + OfferB <= (HomeLimit if HomeLimit >= dA(100) else dA(200)) if HomeLoad >= dA(0) and HomeLoad <= dA(1000) else BadTime <= ms(60000))` | 증명됨 (1단계 귀납) |
| CHG-P16 | 직전 주기에 한 커넥터만 통하고 있었고 이번 주기에도 통하며, 다른 전기 제품의 전류가 정상값이고 그 값과 집 한도가 직전 주기와 같은데, 다른 전기 제품과 그 차가 실제로 쓰는 전류의 합이 집 전체 한도(입력값이 10.0A보다 작으면 20.0A)보다 1.0A 넘게 많다면, 그 커넥터의 초과 시간을 세고 있고 5초를 넘지 않았다 | `(implies(pre(RelayA) and RelayA and not pre(RelayB) and HomeLoad == pre(LastLoad) and HomeLimit == pre(HomeLimit) and HomeLoad + MeasA > (HomeLimit if HomeLimit >= dA(100) else dA(200)) + dA(10), OverTimeA == pre(OverTimeA) + ms(100) and OverTimeA <= ms(5000))) and (implies(pre(RelayB) and RelayB and not pre(RelayA) and HomeLoad == pre(LastLoad) and HomeLimit == pre(HomeLimit) and HomeLoad + MeasB > (HomeLimit if HomeLimit >= dA(100) else dA(200)) + dA(10), OverTimeB == pre(OverTimeB) + ms(100) and OverTimeB <= ms(5000)))` | 증명됨 (2단계 귀납) |
| CHG-P17 | 혼자 충전하고 상대 커넥터가 1초 안에 붙을 차례도 아닌 동안에는 차에 허용한 전류가 케이블이 버티는 값이거나, 마지막 정상값으로 계산한 집 전체가 딱 한도(입력값이 10.0A보다 작으면 20.0A)가 되는 값이거나, 직전 주기보다 0.1A 올린 값이거나, 뜨거운 동안(`Hot`이 참)의 상한(`HotCap`)이거나, 태양광에 맞추는(태양광 모드가 켜져 있고 우선이 걸리지 않았고 예약 시간 안이 아닌) 동안 남는 태양광과 6A 가운데 큰 값이다 | `(implies(RelayA and not RelayB and (JoinLeftB == ms(0) or JoinLeftB > ms(1000)), OfferA == CableA or LastLoad + OfferA == (HomeLimit if HomeLimit >= dA(100) else dA(200)) or (pre(RelayA) and OfferA == pre(OfferA) + dA(1)) or (HotA and OfferA == HotCapA) or ((SolarOnA and not PrioA and not (SchedOnA and WindowA)) and OfferA == max(SolarSpare, dA(60))))) and (implies(RelayB and not RelayA and (JoinLeftA == ms(0) or JoinLeftA > ms(1000)), OfferB == CableB or LastLoad + OfferB == (HomeLimit if HomeLimit >= dA(100) else dA(200)) or (pre(RelayB) and OfferB == pre(OfferB) + dA(1)) or (HotB and OfferB == HotCapB) or ((SolarOnB and not PrioB and not (SchedOnB and WindowB)) and OfferB == max(SolarSpare, dA(60)))))` | 증명됨 (1단계 귀납) |
| CHG-P19 | 차가 충전을 요구하는데 기다리는 중을 표시하는 것은, 상대 커넥터에 전기가 통하고 있어 차례를 기다리는 시간이 30초(정전 뒤 이어서 붙는 차이면 1분, 다 찼던 차이면 10분) 이하로 남았거나, 예약이 켜져 있는데 예약 시간 밖이거나 직전 주기에 정지가 눌려 있었거나, 충전이 끝났지만 아직 잠겨 있거나, 쉬고 있으면서 정전에서 돌아온 뒤 이어서 충전하려고 5분을 기다리는 중이거나 고장 표시가 있거나, 태양광에 맞추는(태양광 모드가 켜져 있고 우선이 걸리지 않았고 예약 시간 안이 아닌) 커넥터인데 남는 태양광이 6A보다 적거나 쓸 태양광이 넉넉한 것이 이어진 시간이 60초보다 짧거나, 태양광에 맞추지 않는데 태양광에 맞추는 상대 커넥터에 전기가 통하고 남는 태양광은 6A 이상이고 집의 여유는 12A보다 적거나, 상대 커넥터에만 우선이 걸려 전기가 통하고 집의 여유는 18A보다 적거나, 정상값을 읽은 지 60초가 넘었거나, 차가 쓸 수 있는 전류가 6A보다 적거나, 여유가 이어진 시간이 10초보다 짧거나, 5분을 쉬어야 하는데 쉬기 시작한 지 5분이 안 되었을 때뿐이다. 차례를 기다리는 시간이 30초 넘게 남았거나 10분을 세고 있는(`RefillLeft`가 0보다 큰) 것은 다 찼던 차(`BeenFull`이 참)뿐이고(다만 정전 뒤 이어서 붙는 차(`Back`이 참)는 10분을 세지 않으면서 1분 이하를 기다릴 수 있다), 다 찼던 차에는 이어지는 충전에서 전기가 통한 적이 없다(`BeenOn`이 거짓) | `(implies(LampA == 'Waiting' and CarA == 'Request', (JoinLeftA > ms(0) and (JoinLeftA <= ms(30000) or (BackA and JoinLeftA <= ms(60000)) or (BeenFullA and JoinLeftA <= ms(600000))) and RelayB) or (SchedOnA and (not WindowA or pre(StopHeldA))) or (LockA and not RelayA and not PendingA and not PausedA and JoinLeftA == ms(0) and RefillLeftA == ms(0)) or (PausedA and (FaultA != 'NoFault' or (BackA and BackAge < ms(300000)) or ((SolarOnA and not PrioA and not (SchedOnA and WindowA)) and (SolarSpare < dA(60) or SunTimeA < ms(60000))) or (not (SolarOnA and not PrioA and not (SchedOnA and WindowA)) and (SolarOnB and not PrioB and not (SchedOnB and WindowB)) and RelayB and SolarSpare >= dA(60) and (HomeLimit if HomeLimit >= dA(100) else dA(200)) - LastLoad < dA(120)) or (PrioB and not PrioA and RelayB and (HomeLimit if HomeLimit >= dA(100) else dA(200)) - LastLoad < dA(180)) or BadTime > ms(60000) or (HomeLimit if HomeLimit >= dA(100) else dA(200)) - LastLoad < dA(60) or RoomTimeA < ms(10000) or (LongRestA and PauseAgeA < ms(300000)))))) and (implies(LampB == 'Waiting' and CarB == 'Request', (JoinLeftB > ms(0) and (JoinLeftB <= ms(30000) or (BackB and JoinLeftB <= ms(60000)) or (BeenFullB and JoinLeftB <= ms(600000))) and RelayA) or (SchedOnB and (not WindowB or pre(StopHeldB))) or (LockB and not RelayB and not PendingB and not PausedB and JoinLeftB == ms(0) and RefillLeftB == ms(0)) or (PausedB and (FaultB != 'NoFault' or (BackB and BackAge < ms(300000)) or ((SolarOnB and not PrioB and not (SchedOnB and WindowB)) and (SolarSpare < dA(60) or SunTimeB < ms(60000))) or (not (SolarOnB and not PrioB and not (SchedOnB and WindowB)) and (SolarOnA and not PrioA and not (SchedOnA and WindowA)) and RelayA and SolarSpare >= dA(60) and (HomeLimit if HomeLimit >= dA(100) else dA(200)) - LastLoad < dA(120)) or (PrioA and not PrioB and RelayA and (HomeLimit if HomeLimit >= dA(100) else dA(200)) - LastLoad < dA(180)) or BadTime > ms(60000) or (HomeLimit if HomeLimit >= dA(100) else dA(200)) - LastLoad < dA(60) or RoomTimeB < ms(10000) or (LongRestB and PauseAgeB < ms(300000)))))) and (implies(RefillLeftA > ms(0) or JoinLeftA > ms(30000), BeenFullA or (RefillLeftA == ms(0) and BackA and JoinLeftA <= ms(60000))) and not (BeenFullA and BeenOnA)) and (implies(RefillLeftB > ms(0) or JoinLeftB > ms(30000), BeenFullB or (RefillLeftB == ms(0) and BackB and JoinLeftB <= ms(60000))) and not (BeenFullB and BeenOnB))` | 증명됨 (2단계 귀납) |
| CHG-P21 | 쉬던 충전에서 전기가 다시 통하거나 차례를 기다리기 시작하는 것은 여유가 이어진 시간이 10초가 되었고, 5분을 쉬어야 했다면 쉬기 시작한 지 5분이 지난 때뿐이다 | `(implies(PriorPausedA and (RelayA or JoinLeftA > ms(0)), RoomTimeA >= ms(10000) and (not pre(LongRestA) or PauseAgeA >= ms(300000)))) and (implies(PriorPausedB and (RelayB or JoinLeftB > ms(0)), RoomTimeB >= ms(10000) and (not pre(LongRestB) or PauseAgeB >= ms(300000))))` | 증명됨 (1단계 귀납) |
| CHG-P18 | 충전 중이거나 기다리는 중을 표시하던 차가 충전을 요구하고 잠기지 않은 커넥터에서 정지가 눌린 것도 잠기거나 충전하다가 쉬는(직전 주기의 `BeenOn`이 참) 커넥터에 인증된 카드를 새로 댄 것도 아니고, 태양광이 모자라 기다리기만 한 채 카드를 댄 지 24시간이 된 것(직전 주기의 `AuthAge`가 24시간)도 아니고 시작을 새로 누르지 않았고 리셋을 기다리는 중에 예약 시작 시각이 지난 것(`MissNow`)도 아니고 너무 많이 써서 끊는 경우(`OverCut`)가 아니고, 충전하거나 여유나 차례를 기다리던 것이 아니라 잠겨만 있거나 예약을 기다리던 차에 고장이 난 것도 아니고, 시작 시각과 끝 시각이 같은 예약이 켜진 커넥터에서 우선이 풀린 것도 아니고, 예약 설정(켜짐, 시작 시각, 끝 시각)이 직전 주기와 같으면, 여전히 충전 중이거나 기다리는 중을 표시한다. 우선이 걸린 커넥터에 예약이 켜져 있고 예약 시간 밖이면 건너뛰기로 한 예약(`Skip`)이 없다 | `(implies(PriorLampA in {'Charging', 'Waiting'} and CarA == 'Request' and not (StopBtnA and not PriorLockA) and not ((PriorLockA or PriorBeenOnA) and CardId != 0 and CardId == PriorUserA and CardId != pre(CardHeld)) and not StartPressA and pre(AuthAgeA) < minute(1440) and not MissNowA and not (PriorPrioA and not PrioA and SchedOnA and SchedStartA == SchedEndA) and not OverCutA and (FaultA == 'NoFault' or pre(RelayA) or PriorPausedA or pre(JoinLeftA) > ms(0)) and iff(SchedOnA, pre(SchedOnA)) and SchedStartA == pre(SchedStartA) and SchedEndA == pre(SchedEndA), LampA in {'Charging', 'Waiting'})) and (implies(PriorLampB in {'Charging', 'Waiting'} and CarB == 'Request' and not (StopBtnB and not PriorLockB) and not ((PriorLockB or PriorBeenOnB) and CardId != 0 and CardId == PriorUserB and CardId != pre(CardHeld)) and not StartPressB and pre(AuthAgeB) < minute(1440) and not MissNowB and not (PriorPrioB and not PrioB and SchedOnB and SchedStartB == SchedEndB) and not OverCutB and (FaultB == 'NoFault' or pre(RelayB) or PriorPausedB or pre(JoinLeftB) > ms(0)) and iff(SchedOnB, pre(SchedOnB)) and SchedStartB == pre(SchedStartB) and SchedEndB == pre(SchedEndB), LampB in {'Charging', 'Waiting'})) and (implies(PrioA and SchedOnA and not WindowA, not SkipA)) and (implies(PrioB and SchedOnB and not WindowB, not SkipB))` | 증명됨 (2단계 귀납) |
| CHG-P20 | 쉬던 차가 꽂혀 있고 다 차지 않았고 잠기지 않은 커넥터에서 정지가 눌린 것도 잠기거나 충전하다가 쉬는(직전 주기의 `BeenOn`이 참) 커넥터에 인증된 카드를 새로 댄 것도 아니고, 태양광이 모자라 기다리기만 한 채 카드를 댄 지 24시간이 된 것(직전 주기의 `AuthAge`가 24시간)도 아니고 시작을 새로 누르지 않았고 리셋을 기다리는 중에 예약 시작 시각이 지난 것(`MissNow`)도 아니고 예약 시간 밖(`Closed`)이 아니면, 계속 쉬거나 차례를 기다리거나 전기가 통한다 | `(implies(PriorPausedA and CarA in {'NotReady', 'Request'} and not (StopBtnA and not PriorLockA) and not ((PriorLockA or PriorBeenOnA) and CardId != 0 and CardId == PriorUserA and CardId != pre(CardHeld)) and not StartPressA and pre(AuthAgeA) < minute(1440) and not MissNowA and not ClosedA, PausedA or JoinLeftA > ms(0) or RelayA)) and (implies(PriorPausedB and CarB in {'NotReady', 'Request'} and not (StopBtnB and not PriorLockB) and not ((PriorLockB or PriorBeenOnB) and CardId != 0 and CardId == PriorUserB and CardId != pre(CardHeld)) and not StartPressB and pre(AuthAgeB) < minute(1440) and not MissNowB and not ClosedB, PausedB or JoinLeftB > ms(0) or RelayB))` | 증명됨 (1단계 귀납) |
| CHG-P22 | 충전하다가 쉬던 중에(정전에서 돌아온 뒤 아직 다시 충전하지 못한 때는 뺀다) 시작을 새로 누르면 그 주기에 전기가 통하지 않고, 차의 준비나 집의 여유나 차례를 기다리지도 않으며, 누르고 있는 시작을 정지를 떼는 순간 쓸 수도 없다 | `(implies(PriorPausedA and PriorBeenOnA and StartPressA and not PriorBackA, not RelayA and not PendingA and not PausedA and JoinLeftA == ms(0) and not HoldLiveA)) and (implies(PriorPausedB and PriorBeenOnB and StartPressB and not PriorBackB, not RelayB and not PendingB and not PausedB and JoinLeftB == ms(0) and not HoldLiveB))` | 증명됨 (1단계 귀납) |
| CHG-P23 | 두 커넥터에 모두 전기가 통하고 우선이 한쪽에만 걸린 때가 아니면 두 차에 허용한 전류가 같다. 다른 것은 적게 받는 쪽이 뜨거워서, 또는 식은 뒤 아직 다 되돌리지 못해서 덜 받는(`HeatLow`가 참) 때뿐이고, `HeatLow`는 그 커넥터가 뜨거운(`Hot`이 참) 주기에만 새로 참이 된다 | `implies(RelayA and RelayB and not PrioOne, OfferA == OfferB or (OfferA < OfferB and HeatLowA) or (OfferB < OfferA and HeatLowB)) and implies(rise(HeatLowA), HotA) and implies(rise(HeatLowB), HotB)` | 증명됨 (1단계 귀납) |
| CHG-P24 | 두 커넥터에 모두 전기가 통하고 우선이 한쪽에만 걸린 때가 아니면 허용한 전류는 두 케이블이 버티는 값을 모두 넘지 않고, 둘 가운데 많이 받는 쪽의 전류는 작은 쪽 케이블의 값이거나, 두 대에 그 값에서 0.1A씩 더 주면 마지막 정상값으로 계산한 집 전체 한도(입력값이 10.0A보다 작으면 20.0A)를 넘는 값이거나, 직전 주기에 통하던 한 커넥터의 전류에서 0.1A 올린 값이거나, 한쪽에만 걸렸던 우선이 풀린 지 1초가 되지 않아 올리지 않는(`EvenHold`가 참) 때의 값이거나, 두 커넥터가 모두 태양광에 맞추는데(태양광 모드가 켜져 있고 우선이 걸리지 않았고 예약 시간 안이 아님) 두 대에 0.1A씩 더 주면 남는 태양광과 12A 가운데 큰 값을 넘는 값이거나, 한쪽만 태양광에 맞추면서 남는 태양광과 6A 가운데 큰 값이거나, 두 커넥터가 모두 뜨거워서 덜 받는(`HeatLow`가 참) 때의 값이다 | `implies(RelayA and RelayB and not PrioOne, OfferA <= min(CableA, CableB) and OfferB <= min(CableA, CableB) and (max(OfferA, OfferB) == min(CableA, CableB) or LastLoad + 2 * max(OfferA, OfferB) + dA(2) > (HomeLimit if HomeLimit >= dA(100) else dA(200)) or (pre(RelayA) and max(OfferA, OfferB) == pre(OfferA) + dA(1)) or (pre(RelayB) and max(OfferA, OfferB) == pre(OfferB) + dA(1)) or ((SolarOnA and not PrioA and not (SchedOnA and WindowA)) and (SolarOnB and not PrioB and not (SchedOnB and WindowB)) and 2 * max(OfferA, OfferB) + dA(2) > max(SolarSpare, dA(120))) or (((SolarOnA and not PrioA and not (SchedOnA and WindowA)) or (SolarOnB and not PrioB and not (SchedOnB and WindowB))) and not ((SolarOnA and not PrioA and not (SchedOnA and WindowA)) and (SolarOnB and not PrioB and not (SchedOnB and WindowB))) and max(OfferA, OfferB) == max(SolarSpare, dA(60))) or (HeatLowA and HeatLowB) or EvenHold))` | 증명됨 (1단계 귀납) |
| CHG-P25 | 한 커넥터가 충전 중을 표시하는데 상대 커넥터의 차가 충전을 요구하며 기다리는 중을 표시하면, 전류가 모자라서가 아니라 나눌 6A가 있고 상대 커넥터가 30초(정전 뒤 이어서 붙는 차이면 1분, 다 찼던 차이면 10분) 안에 붙을 차례이거나, 예약이 켜져 있는데 예약 시간 밖이거나 직전 주기에 정지가 눌려 있었거나, 충전이 끝났지만 아직 잠겨 있거나, 정전에서 돌아온 뒤 이어서 충전하려고 5분을 기다리며 쉬고 있거나, 고장으로 쉬고 있거나, 쉬고 있으면서 태양광에 맞추는(태양광 모드가 켜져 있고 우선이 걸리지 않았고 예약 시간 안이 아닌) 커넥터인데 남는 태양광이 6A보다 적거나 쓸 태양광이 넉넉한 것이 이어진 시간이 60초보다 짧거나, 태양광에 맞추지 않는데 태양광에 맞추는 상대 커넥터에 전기가 통하고 남는 태양광은 6A 이상이고 집의 여유는 12A보다 적거나, 상대 커넥터에만 우선이 걸려 전기가 통하고 집의 여유는 18A보다 적거나, 쉬었다 이을 10초나 5분을 아직 채우지 못한 것이다. 차례를 기다리는 시간이 30초 넘게 남았거나 10분을 세고 있는(`RefillLeft`가 0보다 큰) 것은 다 찼던 차(`BeenFull`이 참)뿐이고(다만 정전 뒤 이어서 붙는 차(`Back`이 참)는 10분을 세지 않으면서 1분 이하를 기다릴 수 있다), 다 찼던 차에는 이어지는 충전에서 전기가 통한 적이 없다(`BeenOn`이 거짓) | `(implies(LampA == 'Charging' and LampB == 'Waiting' and CarB == 'Request', BadTime <= ms(60000) and (HomeLimit if HomeLimit >= dA(100) else dA(200)) - LastLoad >= dA(60) and ((JoinLeftB > ms(0) and (JoinLeftB <= ms(30000) or (BackB and JoinLeftB <= ms(60000)) or (BeenFullB and JoinLeftB <= ms(600000)))) or (SchedOnB and (not WindowB or pre(StopHeldB))) or (LockB and not RelayB and not PendingB and not PausedB and JoinLeftB == ms(0) and RefillLeftB == ms(0)) or (PausedB and (FaultB != 'NoFault' or (BackB and BackAge < ms(300000)) or ((SolarOnB and not PrioB and not (SchedOnB and WindowB)) and (SolarSpare < dA(60) or SunTimeB < ms(60000))) or (not (SolarOnB and not PrioB and not (SchedOnB and WindowB)) and (SolarOnA and not PrioA and not (SchedOnA and WindowA)) and RelayA and SolarSpare >= dA(60) and (HomeLimit if HomeLimit >= dA(100) else dA(200)) - LastLoad < dA(120)) or (PrioA and not PrioB and RelayA and (HomeLimit if HomeLimit >= dA(100) else dA(200)) - LastLoad < dA(180)) or RoomTimeB < ms(10000) or (LongRestB and PauseAgeB < ms(300000))))))) and (implies(LampB == 'Charging' and LampA == 'Waiting' and CarA == 'Request', BadTime <= ms(60000) and (HomeLimit if HomeLimit >= dA(100) else dA(200)) - LastLoad >= dA(60) and ((JoinLeftA > ms(0) and (JoinLeftA <= ms(30000) or (BackA and JoinLeftA <= ms(60000)) or (BeenFullA and JoinLeftA <= ms(600000)))) or (SchedOnA and (not WindowA or pre(StopHeldA))) or (LockA and not RelayA and not PendingA and not PausedA and JoinLeftA == ms(0) and RefillLeftA == ms(0)) or (PausedA and (FaultA != 'NoFault' or (BackA and BackAge < ms(300000)) or ((SolarOnA and not PrioA and not (SchedOnA and WindowA)) and (SolarSpare < dA(60) or SunTimeA < ms(60000))) or (not (SolarOnA and not PrioA and not (SchedOnA and WindowA)) and (SolarOnB and not PrioB and not (SchedOnB and WindowB)) and RelayB and SolarSpare >= dA(60) and (HomeLimit if HomeLimit >= dA(100) else dA(200)) - LastLoad < dA(120)) or (PrioB and not PrioA and RelayB and (HomeLimit if HomeLimit >= dA(100) else dA(200)) - LastLoad < dA(180)) or RoomTimeA < ms(10000) or (LongRestA and PauseAgeA < ms(300000))))))) and (implies(RefillLeftA > ms(0) or JoinLeftA > ms(30000), BeenFullA or (RefillLeftA == ms(0) and BackA and JoinLeftA <= ms(60000))) and not (BeenFullA and BeenOnA)) and (implies(RefillLeftB > ms(0) or JoinLeftB > ms(30000), BeenFullB or (RefillLeftB == ms(0) and BackB and JoinLeftB <= ms(60000))) and not (BeenFullB and BeenOnB))` | 증명됨 (2단계 귀납) |
| CHG-P26 | 직전 주기에 전기가 통하던 차가 충전을 요구하고 인증된 카드를 새로 댄 것이 아니고 너무 많이 써서 끊는 경우(`OverCut`)가 아니고 예약 시간 밖(`Closed`)도 고장도 아니고, 태양광에 맞추는(태양광 모드가 켜져 있고 우선이 걸리지 않았고 예약 시간 안이 아닌) 커넥터인데 남는 태양광이 6A보다 적거나 직전 주기에 상대도 태양광에 맞추어 충전 중인데 두 대에 필요한 만큼(12A, 집의 여유가 그보다 적으면 그 여유)보다 적은 채로 이은 시간이 이번 충전에서 이미 합쳐 10분을 채운 것도 아니고, 태양광에 맞추지 않는데 태양광에 맞추는 상대 커넥터에 전기가 통하고 남는 태양광은 6A 이상이고 집의 여유는 12A보다 적은 것도 아니고, 상대 커넥터에만 우선이 걸려 전기가 통하고 집의 여유는 18A보다 적은 것도 아니고, 집에 6A 이상 남아 있으면, 상대 커넥터가 무엇을 하든 계속 통한다. 남은 전류는 정상값을 읽은 지 60초 이하일 때의 마지막 정상값으로 계산한다 | `(implies(pre(RelayA) and CarA == 'Request' and not (CardId != 0 and CardId == PriorUserA and CardId != pre(CardHeld)) and not OverCutA and not ClosedA and FaultA == 'NoFault' and not ((SolarOnA and not PrioA and not (SchedOnA and WindowA)) and (SolarSpare < dA(60) or ((SolarOnB and not PrioB and not (SchedOnB and WindowB)) and pre(RelayB) and SolarSpare < min((HomeLimit if HomeLimit >= dA(100) else dA(200)) - LastLoad, dA(120)))) and pre(ShortTimeA) + ms(100) > ms(600000)) and not (not (SolarOnA and not PrioA and not (SchedOnA and WindowA)) and (SolarOnB and not PrioB and not (SchedOnB and WindowB)) and RelayB and SolarSpare >= dA(60) and (HomeLimit if HomeLimit >= dA(100) else dA(200)) - LastLoad < dA(120)) and not (PrioB and not PrioA and RelayB and (HomeLimit if HomeLimit >= dA(100) else dA(200)) - LastLoad < dA(180)) and BadTime <= ms(60000) and (HomeLimit if HomeLimit >= dA(100) else dA(200)) - LastLoad >= dA(60), RelayA)) and (implies(pre(RelayB) and CarB == 'Request' and not (CardId != 0 and CardId == PriorUserB and CardId != pre(CardHeld)) and not OverCutB and not ClosedB and FaultB == 'NoFault' and not ((SolarOnB and not PrioB and not (SchedOnB and WindowB)) and (SolarSpare < dA(60) or ((SolarOnA and not PrioA and not (SchedOnA and WindowA)) and pre(RelayA) and SolarSpare < min((HomeLimit if HomeLimit >= dA(100) else dA(200)) - LastLoad, dA(120)))) and pre(ShortTimeB) + ms(100) > ms(600000)) and not (not (SolarOnB and not PrioB and not (SchedOnB and WindowB)) and (SolarOnA and not PrioA and not (SchedOnA and WindowA)) and RelayA and SolarSpare >= dA(60) and (HomeLimit if HomeLimit >= dA(100) else dA(200)) - LastLoad < dA(120)) and not (PrioA and not PrioB and RelayA and (HomeLimit if HomeLimit >= dA(100) else dA(200)) - LastLoad < dA(180)) and BadTime <= ms(60000) and (HomeLimit if HomeLimit >= dA(100) else dA(200)) - LastLoad >= dA(60), RelayB))` | 증명됨 (2단계 귀납) |
| CHG-P27 | 직전 주기부터 두 커넥터에 모두 전기가 통하고 있고 다른 전기 제품의 전류가 정상값이며 그 값과 집 한도가 직전 주기와 같은데, 다른 전기 제품과 두 차가 실제로 쓰는 전류의 합이 집 전체 한도(입력값이 10.0A보다 작으면 20.0A)보다 2.0A 넘게 많다면, 적어도 한 커넥터는 허용 전류를 낮춘 지 5초 이하이거나 이번 주기에 두 대가 나눌 때의 몫(`Share`)이 직전에 허용한 전류보다 작아져 낮추면서 초과 시간을 세고 있고 두 커넥터 모두 5초를 넘지 않았다 | `implies(pre(RelayA) and pre(RelayB) and RelayA and RelayB and HomeLoad == pre(LastLoad) and HomeLimit == pre(HomeLimit) and HomeLoad + MeasA + MeasB > (HomeLimit if HomeLimit >= dA(100) else dA(200)) + dA(20), ((OverTimeA == pre(OverTimeA) + ms(100) and (pre(LowerAgeA) + ms(100) <= ms(5000) or pre(OfferA) > ShareA)) or (OverTimeB == pre(OverTimeB) + ms(100) and (pre(LowerAgeB) + ms(100) <= ms(5000) or pre(OfferB) > ShareB))) and OverTimeA <= ms(5000) and OverTimeB <= ms(5000))` | 증명됨 (2단계 귀납) |
| CHG-P28 | 한 커넥터에 전기가 계속 통하는 중에 상대 커넥터가 새로 붙는 주기에는, 다른 전기 제품의 전류가 정상값이고 그 값과 집 한도가 직전 주기와 같다면, 다른 전기 제품의 전류와 통하던 차에 직전 주기까지 허용한 전류와 새로 붙는 차에 허용한 전류를 더해도 집 전체 한도(입력값이 10.0A보다 작으면 20.0A)를 넘지 않는다 | `(implies(pre(RelayA) and RelayA and not pre(RelayB) and RelayB and HomeLoad == pre(LastLoad) and HomeLimit == pre(HomeLimit), HomeLoad + pre(OfferA) + OfferB <= (HomeLimit if HomeLimit >= dA(100) else dA(200)))) and (implies(pre(RelayB) and RelayB and not pre(RelayA) and RelayA and HomeLoad == pre(LastLoad) and HomeLimit == pre(HomeLimit), HomeLoad + pre(OfferB) + OfferA <= (HomeLimit if HomeLimit >= dA(100) else dA(200))))` | 증명됨 (2단계 귀납) |
| CHG-P29 | 직전 주기에 두 커넥터에 모두 전기가 통하고 있었고 한 차가 그때 허용한 전류보다 1.0A 넘게 많이 쓰고 있으며, 마지막 정상값으로 본 다른 전기 제품의 전류와 두 커넥터의 측정값을 더한 값이 집 전체 한도(입력값이 10.0A보다 작으면 20.0A)를 넘는데도 그 차에 전기가 통하는 것은, 그 차의 허용 전류를 낮춘 지 5초 이하이거나, 이번 주기에 두 대가 나눌 때의 몫(`Share`)이 직전에 허용한 전류보다 작아져 낮추어야 하고 많이 쓴 시간이 5초 이하인 때뿐이다 | `(implies(pre(RelayA) and pre(RelayB) and RelayA and MeasA > pre(OfferA) + dA(10) and LastLoad + MeasA + MeasB > (HomeLimit if HomeLimit >= dA(100) else dA(200)), pre(LowerAgeA) + ms(100) <= ms(5000) or (pre(OfferA) > ShareA and OverTimeA <= ms(5000)))) and (implies(pre(RelayB) and pre(RelayA) and RelayB and MeasB > pre(OfferB) + dA(10) and LastLoad + MeasA + MeasB > (HomeLimit if HomeLimit >= dA(100) else dA(200)), pre(LowerAgeB) + ms(100) <= ms(5000) or (pre(OfferB) > ShareB and OverTimeB <= ms(5000))))` | 증명됨 (1단계 귀납) |
| CHG-P30 | 예약을 켜고 우선이 걸리지 않은 커넥터는 현재 시각이 예약 시작 시각부터 끝 시각 바로 전까지의 사이(시작이 끝보다 크면 자정을 넘긴다)가 아니면 전기가 통하지 않고 차에 전류를 허용하지도 않으며 충전 중을 표시하지도 않는다. 시작 시각과 끝 시각이 같으면 늘 그렇다. 정전 때 예약 시간 안에서 충전하고 있던 차에 정전된 시간만큼 더 주는 동안(`ExtraNow`가 0보다 큼)만 뺀다 | `(implies(SchedOnA and not PrioA and ExtraNowA == minute(0) and (SchedStartA == SchedEndA or (SchedStartA < SchedEndA and (Clock < SchedStartA or Clock >= SchedEndA)) or (SchedStartA > SchedEndA and Clock < SchedStartA and Clock >= SchedEndA)), not RelayA and OfferA == dA(0) and LampA != 'Charging')) and (implies(SchedOnB and not PrioB and ExtraNowB == minute(0) and (SchedStartB == SchedEndB or (SchedStartB < SchedEndB and (Clock < SchedStartB or Clock >= SchedEndB)) or (SchedStartB > SchedEndB and Clock < SchedStartB and Clock >= SchedEndB)), not RelayB and OfferB == dA(0) and LampB != 'Charging'))` | 증명됨 (1단계 귀납) |
| CHG-P31 | 예약을 켠 커넥터에서 현재 시각이 예약 시작 시각부터 끝 시각 바로 전까지의 사이일 때(정전된 시간만큼 끝 시각을 넘겨 늘려 준 동안은 말하지 않는다) 차가 충전을 요구하고, 카드가 인증되어 있거나 전에 인증된 카드를 기억하고 있고(직전 주기의 `Owner`가 0이 아님), 이번 예약 시간에 충전이 끝났거나 건너뛰기로 한 적이 없고(`Skip`이 거짓), 직전 주기에 정지가 눌려 있지도 않았으면, 충전 중이거나, 상대 커넥터가 충전 중이어서 차례를 기다리거나(다 찼던 차이면 10분, 정전 뒤 이어서 붙는 차이면 1분, 아니면 30초 이하), 정전에서 돌아온 뒤 이어서 충전하려고 5분을 기다리며 쉬고 있거나, 고장으로 쉬고 있거나, 태양광에 맞추는(태양광 모드가 켜져 있고 우선이 걸리지 않았고 예약 시간 안이 아닌) 상대 커넥터에 전기가 통하고 남는 태양광은 6A 이상이고 집의 여유는 12A보다 적어 쉬고 있거나, 상대 커넥터에만 우선이 걸려 전기가 통하고 집의 여유는 18A보다 적어 쉬고 있거나, 집에 남는 전류가 6A보다 적거나 정상값을 읽은 지 60초가 넘었거나, 그런 일로 쉰 뒤 10초나 5분을 채우는 중이다. 차례를 기다리는 시간이 30초 넘게 남았거나 10분을 세고 있는(`RefillLeft`가 0보다 큰) 것은 다 찼던 차(`BeenFull`이 참)뿐이고(다만 정전 뒤 이어서 붙는 차(`Back`이 참)는 10분을 세지 않으면서 1분 이하를 기다릴 수 있다), 다 찼던 차에는 이어지는 충전에서 전기가 통한 적이 없다(`BeenOn`이 거짓) | `(implies(RefillLeftA > ms(0) or JoinLeftA > ms(30000), BeenFullA or (RefillLeftA == ms(0) and BackA and JoinLeftA <= ms(60000))) and not (BeenFullA and BeenOnA) and implies(SchedOnA and ((SchedStartA < SchedEndA and Clock >= SchedStartA and Clock < SchedEndA) or (SchedStartA > SchedEndA and (Clock >= SchedStartA or Clock < SchedEndA))) and CarA == 'Request' and not SkipA and not pre(StopHeldA) and (UserA != 0 or PriorOwnerA != 0), RelayA or (RelayB and JoinLeftA > ms(0) and (JoinLeftA <= ms(30000) or (BackA and JoinLeftA <= ms(60000)) or (BeenFullA and JoinLeftA <= ms(600000)))) or (PausedA and (FaultA != 'NoFault' or (BackA and BackAge < ms(300000)) or (not (SolarOnA and not PrioA and not (SchedOnA and WindowA)) and (SolarOnB and not PrioB and not (SchedOnB and WindowB)) and RelayB and SolarSpare >= dA(60) and (HomeLimit if HomeLimit >= dA(100) else dA(200)) - LastLoad < dA(120)) or (PrioB and not PrioA and RelayB and (HomeLimit if HomeLimit >= dA(100) else dA(200)) - LastLoad < dA(180)) or BadTime > ms(60000) or (HomeLimit if HomeLimit >= dA(100) else dA(200)) - LastLoad < dA(60) or RoomTimeA < ms(10000) or (LongRestA and PauseAgeA < ms(300000)))))) and (implies(RefillLeftB > ms(0) or JoinLeftB > ms(30000), BeenFullB or (RefillLeftB == ms(0) and BackB and JoinLeftB <= ms(60000))) and not (BeenFullB and BeenOnB) and implies(SchedOnB and ((SchedStartB < SchedEndB and Clock >= SchedStartB and Clock < SchedEndB) or (SchedStartB > SchedEndB and (Clock >= SchedStartB or Clock < SchedEndB))) and CarB == 'Request' and not SkipB and not pre(StopHeldB) and (UserB != 0 or PriorOwnerB != 0), RelayB or (RelayA and JoinLeftB > ms(0) and (JoinLeftB <= ms(30000) or (BackB and JoinLeftB <= ms(60000)) or (BeenFullB and JoinLeftB <= ms(600000)))) or (PausedB and (FaultB != 'NoFault' or (BackB and BackAge < ms(300000)) or (not (SolarOnB and not PrioB and not (SchedOnB and WindowB)) and (SolarOnA and not PrioA and not (SchedOnA and WindowA)) and RelayA and SolarSpare >= dA(60) and (HomeLimit if HomeLimit >= dA(100) else dA(200)) - LastLoad < dA(120)) or (PrioA and not PrioB and RelayA and (HomeLimit if HomeLimit >= dA(100) else dA(200)) - LastLoad < dA(180)) or BadTime > ms(60000) or (HomeLimit if HomeLimit >= dA(100) else dA(200)) - LastLoad < dA(60) or RoomTimeB < ms(10000) or (LongRestB and PauseAgeB < ms(300000))))))` | 증명됨 (2단계 귀납) |
| CHG-P32 | 예약 시간에 저절로 시작하지 않기로 하는 것(`Skip`이 새로 참이 됨)은 잠기지 않은 커넥터에서 정지가 눌려 있거나, 주인이 카드로 멈춘 차가 아직 다시 인증되지 않았거나(`Stopped`), 다 찼거나, 초과 전류로 끊었거나, 리셋을 기다리는 중에 예약 시작 시각이 지났거나(`MissNow`), 충전하던 차가 준비 안 됨으로 바뀌었거나, 충전하다가 쉰 뒤 여유나 차례를 기다리던 요청을 시작을 새로 눌러 취소한 때뿐이다 | `(implies((SkipA and not PriorSkipA), (StopBtnA and not PriorLockA) or StoppedA or CarA == 'Full' or OverCutA or MissNowA or (CarA == 'NotReady' and pre(RelayA)) or (PriorBeenOnA and (PriorPausedA or pre(JoinLeftA) > ms(0)) and StartPressA))) and (implies((SkipB and not PriorSkipB), (StopBtnB and not PriorLockB) or StoppedB or CarB == 'Full' or OverCutB or MissNowB or (CarB == 'NotReady' and pre(RelayB)) or (PriorBeenOnB and (PriorPausedB or pre(JoinLeftB) > ms(0)) and StartPressB)))` | 증명됨 (1단계 귀납) |
| CHG-P33 | 예약을 켠 커넥터에서 정지를 눌렀거나 충전이 끝나는 등으로 이번 예약 시간에 저절로 시작하지 않기로 한 뒤에는(직전 주기의 `Skip`이 참), 예약 시간 안에 전기가 새로 통하는 것은 시작 버튼이 눌려 있거나 직전 주기에 차의 준비나 집의 여유나 차례를 기다리고 있었을 때뿐이다 | `(implies(PriorSkipA and SchedOnA and WindowA and rise(RelayA), StartBtnA or pre(PendingA) or PriorPausedA or pre(JoinLeftA) > ms(0))) and (implies(PriorSkipB and SchedOnB and WindowB and rise(RelayB), StartBtnB or pre(PendingB) or PriorPausedB or pre(JoinLeftB) > ms(0)))` | 증명됨 (2단계 귀납) |
| CHG-P34 | 저절로 시작하지 않기로 한 것(`Skip`이 참)은 차가 빠지거나, 예약이 꺼지거나, 시작 시각과 끝 시각이 같아지거나, 예약 시간이 막 끝난 때(직전 주기에는 예약 시간 안이었고 이번 주기에는 밖)이거나, 예약 시간 밖에서 시작을 새로 누른 때에만 풀린다 | `(implies(PriorSkipA and not SkipA, CarA == 'NoCar' or not SchedOnA or SchedStartA == SchedEndA or (not WindowA and (PriorWasOpenA or StartPressA)))) and (implies(PriorSkipB and not SkipB, CarB == 'NoCar' or not SchedOnB or SchedStartB == SchedEndB or (not WindowB and (PriorWasOpenB or StartPressB))))` | 증명됨 (1단계 귀납) |
| CHG-P35 | 전기가 통하는 동안 커넥터는 잠겨 있고 1~50번 등록된 카드가 인증되어 있으며, 잠겨 있는 동안에도 늘 인증된 카드가 있다 | `(implies(RelayA, LockA and UserA >= 1 and UserA <= 50) and implies(LockA, UserA != 0)) and (implies(RelayB, LockB and UserB >= 1 and UserB <= 50) and implies(LockB, UserB != 0))` | 증명됨 (1단계 귀납) |
| CHG-P36 | 커넥터에 카드가 새로 인증되는 것은, 바로 그 주기에 댄 카드이거나, 직전 주기까지 댄 지 10분이 되지 않은 카드이거나, 차가 꽂힌 채로 예약 시간이 되어 전에 이 커넥터에서 쓴 카드가 다시 쓰이는 때뿐이다 | `(implies(UserA != 0 and UserA != PriorUserA, (UserA == CardId and CardId != pre(CardHeld)) or (UserA == pre(CardWait) and pre(CardAge) < ms(600000)) or (UserA == PriorOwnerA and SchedOnA and WindowA and CarA != 'NoCar'))) and (implies(UserB != 0 and UserB != PriorUserB, (UserB == CardId and CardId != pre(CardHeld)) or (UserB == pre(CardWait) and pre(CardAge) < ms(600000)) or (UserB == PriorOwnerB and SchedOnB and WindowB and CarB != 'NoCar')))` | 증명됨 (2단계 귀납) |
| CHG-P37 | 잠긴 커넥터가 풀리는 것은 차가 없다고 읽히거나, 고장이 났거나, 그 커넥터에 인증되어 있던 카드를 새로 댄 때뿐이다 | `(implies(PriorLockA and not LockA, CarA == 'NoCar' or FaultA != 'NoFault' or (CardId != 0 and CardId == PriorUserA and CardId != pre(CardHeld)))) and (implies(PriorLockB and not LockB, CarB == 'NoCar' or FaultB != 'NoFault' or (CardId != 0 and CardId == PriorUserB and CardId != pre(CardHeld))))` | 증명됨 (1단계 귀납) |
| CHG-P38 | 잠겨 있는 동안 표시등은 충전 중이나 기다리는 중이고, 완료인 것은 차가 다 찼거나 다 찬 뒤 준비 안 됨이 된 때뿐이다 | `(implies(LockA, LampA in {'Charging', 'Waiting'} or (LampA == 'Done' and CarA in {'Full', 'NotReady'}))) and (implies(LockB, LampB in {'Charging', 'Waiting'} or (LampB == 'Done' and CarB in {'Full', 'NotReady'})))` | 증명됨 (1단계 귀납) |
| CHG-P39 | 충전하던 커넥터의 정지 버튼은 충전을 멈추지 못한다. 직전 주기에 통하던 전기가 끊긴 것은, 인증된 카드를 새로 댔거나, 차가 더 요구하지 않거나, 너무 많이 써서 끊거나(`OverCut`), 예약 시간 밖이거나(`Closed`), 집의 여유가 6A보다 적거나 알 수 없거나(`RoomOk`가 거짓), 고장이 났거나, 태양광에 맞추는(태양광 모드가 켜져 있고 우선이 걸리지 않았고 예약 시간 안이 아닌) 커넥터인데 남는 태양광이 6A보다 적거나 직전 주기에 상대도 태양광에 맞추어 충전 중인데 두 대에 필요한 만큼(12A, 집의 여유가 그보다 적으면 그 여유)보다 적은 채로 이은 시간이 이번 충전에서 이미 합쳐 10분을 채웠거나, 태양광에 맞추지 않는데 태양광에 맞추는 상대 커넥터에 전기가 통하고 남는 태양광은 6A 이상이고 집의 여유는 12A보다 적거나, 상대 커넥터에만 우선이 걸려 전기가 통하고 집의 여유는 18A보다 적은 때뿐이다 | `(implies(pre(RelayA) and not RelayA, (CardId != 0 and CardId == PriorUserA and CardId != pre(CardHeld)) or CarA != 'Request' or OverCutA or ClosedA or not RoomOk or FaultA != 'NoFault' or ((SolarOnA and not PrioA and not (SchedOnA and WindowA)) and (SolarSpare < dA(60) or ((SolarOnB and not PrioB and not (SchedOnB and WindowB)) and pre(RelayB) and SolarSpare < min((HomeLimit if HomeLimit >= dA(100) else dA(200)) - LastLoad, dA(120)))) and pre(ShortTimeA) + ms(100) > ms(600000)) or (not (SolarOnA and not PrioA and not (SchedOnA and WindowA)) and (SolarOnB and not PrioB and not (SchedOnB and WindowB)) and RelayB and SolarSpare >= dA(60) and (HomeLimit if HomeLimit >= dA(100) else dA(200)) - LastLoad < dA(120)) or (PrioB and not PrioA and RelayB and (HomeLimit if HomeLimit >= dA(100) else dA(200)) - LastLoad < dA(180)))) and (implies(pre(RelayB) and not RelayB, (CardId != 0 and CardId == PriorUserB and CardId != pre(CardHeld)) or CarB != 'Request' or OverCutB or ClosedB or not RoomOk or FaultB != 'NoFault' or ((SolarOnB and not PrioB and not (SchedOnB and WindowB)) and (SolarSpare < dA(60) or ((SolarOnA and not PrioA and not (SchedOnA and WindowA)) and pre(RelayA) and SolarSpare < min((HomeLimit if HomeLimit >= dA(100) else dA(200)) - LastLoad, dA(120)))) and pre(ShortTimeB) + ms(100) > ms(600000)) or (not (SolarOnB and not PrioB and not (SchedOnB and WindowB)) and (SolarOnA and not PrioA and not (SchedOnA and WindowA)) and RelayA and SolarSpare >= dA(60) and (HomeLimit if HomeLimit >= dA(100) else dA(200)) - LastLoad < dA(120)) or (PrioA and not PrioB and RelayA and (HomeLimit if HomeLimit >= dA(100) else dA(200)) - LastLoad < dA(180))))` | 증명됨 (2단계 귀납) |
| CHG-P42 | 주인이 카드로 멈춘 뒤 아직 다시 인증되지 않은 차(직전 주기의 `Stopped`가 참)에 전기가 통하거나 차의 준비나 집의 여유나 차례를 기다리기 시작하는 것은, 시작 버튼이 눌려 있거나 시각이 흘러 이번 주기에 예약 시작 시각이 된 때뿐이다 | `(implies(pre(StoppedA) and (RelayA or PausedA or JoinLeftA > ms(0) or PendingA), StartBtnA or (SchedOnA and WindowA and not PrevWindowA))) and (implies(pre(StoppedB) and (RelayB or PausedB or JoinLeftB > ms(0) or PendingB), StartBtnB or (SchedOnB and WindowB and not PrevWindowB)))` | 증명됨 (2단계 귀납) |
| CHG-P40 | 잠긴 커넥터에 인증된 카드를 새로 대면 그 주기에 전기가 끊기고 잠금이 풀리고 인증도 지워진다 | `(implies(PriorLockA and CardId != 0 and CardId == PriorUserA and CardId != pre(CardHeld), not RelayA and OfferA == dA(0) and not LockA and UserA == 0)) and (implies(PriorLockB and CardId != 0 and CardId == PriorUserB and CardId != pre(CardHeld), not RelayB and OfferB == dA(0) and not LockB and UserB == 0))` | 증명됨 (1단계 귀납) |
| CHG-P41 | 어느 커넥터가 상대 커넥터와 같은 카드로 새로 인증되는 것은, 그 커넥터가 예약 시간 안이고 꽂아 둔 차에 전에 쓴 카드가 다시 쓰이는 때이거나, 같은 주기에 상대 커넥터가 이어지던 인증 없이(`HeldUser`가 0) 그렇게 인증된 때이거나, 이어지던 인증이 없는 두 커넥터의 시작 버튼이 같은 주기에 모두 눌려 있어 함께 인증된 때뿐이다. 대어 둔 카드는 어느 커넥터에도 인증되어 있지 않다 | `implies(UserA != 0 and UserA == UserB and PriorUserA != UserA, (UserA == PriorOwnerA and SchedOnA and WindowA and CarA != 'NoCar') or (HeldUserB == 0 and UserB == PriorOwnerB and SchedOnB and WindowB and CarB != 'NoCar') or (HeldUserA == 0 and HeldUserB == 0 and StartBtnA and StartBtnB)) and implies(UserB != 0 and UserB == UserA and PriorUserB != UserB, (UserB == PriorOwnerB and SchedOnB and WindowB and CarB != 'NoCar') or (HeldUserA == 0 and UserA == PriorOwnerA and SchedOnA and WindowA and CarA != 'NoCar') or (HeldUserA == 0 and HeldUserB == 0 and StartBtnA and StartBtnB)) and implies(CardWait != 0, CardWait != UserA and CardWait != UserB)` | 증명됨 (2단계 귀납) |
| CHG-P43 | 전기가 통하는 커넥터에는 누설도 90도를 넘는 열도 없으며, 직전 주기까지 고장을 표시하고 있었다면 그때까지 60초 동안 원인이 없었거나, 사람을 기다리던 고장에서 리셋 버튼이 눌린 것이다 | `(implies(RelayA, not LeakA and TempA <= dC(900) and (PriorFaultA == 'NoFault' or (not PriorNeedResetA and pre(ClearTimeA) >= ms(60000)) or (PriorNeedResetA and ResetBtn)))) and (implies(RelayB, not LeakB and TempB <= dC(900) and (PriorFaultB == 'NoFault' or (not PriorNeedResetB and pre(ClearTimeB) >= ms(60000)) or (PriorNeedResetB and ResetBtn))))` | 증명됨 (1단계 귀납) |
| CHG-P44 | 누설이 있거나 90도를 넘거나 고장을 표시하는 커넥터는 잠겨 있지 않고 전류도 허용하지 않는다 | `(implies(LeakA or TempA > dC(900) or FaultA != 'NoFault', not LockA and not RelayA and OfferA == dA(0))) and (implies(LeakB or TempB > dC(900) or FaultB != 'NoFault', not LockB and not RelayB and OfferB == dA(0)))` | 증명됨 (1단계 귀납) |
| CHG-P45 | 고장이 세 번 난 커넥터는 사람을 기다리는 상태이고, 그동안 고장을 표시하며 전기가 통하지 않는다. 이 상태가 풀리는 것은 누설도 90도를 넘는 열도 없을 때 리셋 버튼을 새로 누른 주기뿐이다 | `(implies(FaultCountA >= 3, NeedResetA) and implies(NeedResetA, FaultA != 'NoFault' and not RelayA) and implies(PriorNeedResetA and not NeedResetA, ResetBtn and not pre(ResetHeld) and not LeakA and TempA <= dC(900))) and (implies(FaultCountB >= 3, NeedResetB) and implies(NeedResetB, FaultB != 'NoFault' and not RelayB) and implies(PriorNeedResetB and not NeedResetB, ResetBtn and not pre(ResetHeld) and not LeakB and TempB <= dC(900)))` | 증명됨 (2단계 귀납) |
| CHG-P46 | 온도가 80도를 넘은 커넥터에는 16A보다 많이 허용하지 않고, 그렇게 되기 전부터 충전하던 커넥터가 80도를 막 넘었으면(직전 주기의 `Hot`이 거짓) 직전 주기에 주던 전류의 절반과 6A 가운데 큰 값보다 많이 허용하지 않는다. 뜨거운 동안(`Hot`이 참) 전기가 통하면 늘 16A 이하인 상한(`HotCap`)이 정해져 있고 허용 전류가 그것을 넘지 않으며, 상한은 상한이 없다는 뜻의 320이거나 16A 이하이다 | `(implies(RelayA and TempA > dC(800), OfferA <= dA(160)) and implies(RelayA and pre(RelayA) and TempA > dC(800) and not pre(HotA), OfferA <= max(pre(OfferA) // 2, dA(60))) and implies(RelayA and HotA, HotCapA <= dA(160) and OfferA <= HotCapA) and (HotCapA == dA(320) or HotCapA <= dA(160))) and (implies(RelayB and TempB > dC(800), OfferB <= dA(160)) and implies(RelayB and pre(RelayB) and TempB > dC(800) and not pre(HotB), OfferB <= max(pre(OfferB) // 2, dA(60))) and implies(RelayB and HotB, HotCapB <= dA(160) and OfferB <= HotCapB) and (HotCapB == dA(320) or HotCapB <= dA(160)))` | 증명됨 (2단계 귀납) |
| CHG-P47 | 두 커넥터에 모두 전기가 통하고 이번 주기에도 직전 주기에도 우선이 한쪽에만 걸린 때가 아닌 동안 75.0도보다 온도가 낮은 커넥터의 허용 전류가 낮아졌다면, 그 값이 작은 쪽 케이블의 값이거나 두 대에 그 값에서 0.1A씩 더 주면 마지막 정상값으로 계산한 집 전체 한도(입력값이 10.0A보다 작으면 20.0A)를 넘는 때이거나, 두 커넥터가 모두 태양광에 맞추면서(태양광 모드가 켜져 있고 우선이 걸리지 않았고 예약 시간 안이 아님) 두 대에 0.1A씩 더 주면 남는 태양광과 12A 가운데 큰 값을 넘거나, 한쪽만 태양광에 맞추면서 그 값이 남는 태양광과 6A 가운데 큰 값인 때이다. 상대 커넥터가 뜨겁거나 식는 중이라서 낮아지는 일은 없다 | `(implies(pre(RelayA) and pre(RelayB) and RelayA and RelayB and not PrioOne and iff(PriorPrioA, PriorPrioB) and TempA < dC(750) and OfferA < pre(OfferA), OfferA == min(CableA, CableB) or LastLoad + 2 * OfferA + dA(2) > (HomeLimit if HomeLimit >= dA(100) else dA(200)) or ((SolarOnA and not PrioA and not (SchedOnA and WindowA)) and (SolarOnB and not PrioB and not (SchedOnB and WindowB)) and 2 * OfferA + dA(2) > max(SolarSpare, dA(120))) or (((SolarOnA and not PrioA and not (SchedOnA and WindowA)) or (SolarOnB and not PrioB and not (SchedOnB and WindowB))) and not ((SolarOnA and not PrioA and not (SchedOnA and WindowA)) and (SolarOnB and not PrioB and not (SchedOnB and WindowB))) and OfferA == max(SolarSpare, dA(60))))) and (implies(pre(RelayA) and pre(RelayB) and RelayA and RelayB and not PrioOne and iff(PriorPrioA, PriorPrioB) and TempB < dC(750) and OfferB < pre(OfferB), OfferB == min(CableA, CableB) or LastLoad + 2 * OfferB + dA(2) > (HomeLimit if HomeLimit >= dA(100) else dA(200)) or ((SolarOnB and not PrioB and not (SchedOnB and WindowB)) and (SolarOnA and not PrioA and not (SchedOnA and WindowA)) and 2 * OfferB + dA(2) > max(SolarSpare, dA(120))) or (((SolarOnB and not PrioB and not (SchedOnB and WindowB)) or (SolarOnA and not PrioA and not (SchedOnA and WindowA))) and not ((SolarOnB and not PrioB and not (SchedOnB and WindowB)) and (SolarOnA and not PrioA and not (SchedOnA and WindowA))) and OfferB == max(SolarSpare, dA(60)))))` | 증명됨 (2단계 귀납) |
| CHG-P48 | 리셋을 기다리는 동안 예약 시작 시각이 지난 커넥터(`Missed`가 참)에는 카드가 인증된 채로 전기가 통하지 않고 이번 예약 시간에는 저절로 시작하지 않으며(`Skip`이 참), 그런 커넥터(직전 주기의 `Missed`가 참)에 예약 시간 안에 전기가 통하는 것은 시작 버튼이 눌려 있거나 직전 주기에 차의 준비나 고장 또는 집의 여유나 차례를 기다리고 있었을 때뿐이다 | `(implies(MissedA, UserA != 0 and SkipA and not RelayA) and implies(PriorMissedA and SchedOnA and WindowA and RelayA, StartBtnA or pre(PendingA) or PriorPausedA or pre(JoinLeftA) > ms(0))) and (implies(MissedB, UserB != 0 and SkipB and not RelayB) and implies(PriorMissedB and SchedOnB and WindowB and RelayB, StartBtnB or pre(PendingB) or PriorPausedB or pre(JoinLeftB) > ms(0)))` | 증명됨 (2단계 귀납) |
| CHG-P49 | 태양광에 맞추는(태양광 모드가 켜져 있고 우선이 걸리지 않았고 예약 시간 안이 아닌) 커넥터에 전기가 통하면, 그런 커넥터들에 허용한 전류의 합은 태양광에서 남는 전류 이하이다. 이를 넘는 것은 그런 커넥터마다 6A까지만 주고, 이 커넥터가 직전 주기부터 통하고 있었고 모자란 시간을 세고 있으며 그 시간이 이번 충전에서 합쳐 10분 이하인 때뿐이다 | `(implies((SolarOnA and not PrioA and not (SchedOnA and WindowA)) and RelayA, OfferA + (OfferB if (SolarOnB and not PrioB and not (SchedOnB and WindowB)) else dA(0)) <= SolarSpare or (OfferA <= dA(60) and (OfferB <= dA(60) or not (SolarOnB and not PrioB and not (SchedOnB and WindowB))) and pre(RelayA) and ShortTimeA == pre(ShortTimeA) + ms(100) and ShortTimeA <= ms(600000)))) and (implies((SolarOnB and not PrioB and not (SchedOnB and WindowB)) and RelayB, OfferB + (OfferA if (SolarOnA and not PrioA and not (SchedOnA and WindowA)) else dA(0)) <= SolarSpare or (OfferB <= dA(60) and (OfferA <= dA(60) or not (SolarOnA and not PrioA and not (SchedOnA and WindowA))) and pre(RelayB) and ShortTimeB == pre(ShortTimeB) + ms(100) and ShortTimeB <= ms(600000))))` | 증명됨 (1단계 귀납) |
| CHG-P50 | 태양광에 맞추는(태양광 모드가 켜져 있고 우선이 걸리지 않았고 예약 시간 안이 아닌) 커넥터에 남는 태양광이 6A보다 적은데 전기가 통하는 것은, 직전 주기부터 통하고 있었고 모자란 시간을 세고 있으며 그 시간이 이번 충전에서 합쳐 10분 이하인 때뿐이다. 이번 충전이 이어지는 동안(직전 주기와 이번 주기의 `BeenOn`이 참) 합친 시간은 줄지 않는다 | `(implies((SolarOnA and not PrioA and not (SchedOnA and WindowA)) and RelayA and SolarSpare < dA(60), pre(RelayA) and ShortTimeA == pre(ShortTimeA) + ms(100) and ShortTimeA <= ms(600000)) and implies(PriorBeenOnA and BeenOnA, ShortTimeA >= pre(ShortTimeA))) and (implies((SolarOnB and not PrioB and not (SchedOnB and WindowB)) and RelayB and SolarSpare < dA(60), pre(RelayB) and ShortTimeB == pre(ShortTimeB) + ms(100) and ShortTimeB <= ms(600000)) and implies(PriorBeenOnB and BeenOnB, ShortTimeB >= pre(ShortTimeB)))` | 증명됨 (1단계 귀납) |
| CHG-P51 | 충전을 요구하는 차에 통하던 전기가 인증된 카드를 새로 댄 것도, 너무 많이 써서 끊는 경우(`OverCut`)도, 예약 시간 밖(`Closed`)도, 고장도, 집의 여유가 12A보다 적거나 알 수 없는 것도, 상대 커넥터에만 우선이 걸려 전기가 통하고 집의 여유가 18A보다 적은 것도 아닌데 끊긴 것은, 태양광에 맞추면서(태양광 모드가 켜져 있고 우선이 걸리지 않았고 예약 시간 안이 아님) 남는 태양광이 12A보다 적고 모자란 채 이은 시간이 이번 충전에서 이미 합쳐 10분을 채운 때뿐이다. 태양광에 맞추며 쉬던 커넥터에 전기가 다시 통하거나 차례를 기다리기 시작하는 것은 남는 태양광이 6A 이상이고 쓸 태양광이 넉넉한 것이 60초 이어진 때뿐이다 | `(implies(pre(RelayA) and not RelayA and CarA == 'Request' and not (CardId != 0 and CardId == PriorUserA and CardId != pre(CardHeld)) and not OverCutA and not ClosedA and BadTime <= ms(60000) and (HomeLimit if HomeLimit >= dA(100) else dA(200)) - LastLoad >= dA(120) and FaultA == 'NoFault' and not (PrioB and not PrioA and RelayB and (HomeLimit if HomeLimit >= dA(100) else dA(200)) - LastLoad < dA(180)), (SolarOnA and not PrioA and not (SchedOnA and WindowA)) and SolarSpare < dA(120) and pre(ShortTimeA) + ms(100) > ms(600000)) and implies(PriorPausedA and (RelayA or JoinLeftA > ms(0)) and (SolarOnA and not PrioA and not (SchedOnA and WindowA)), SolarSpare >= dA(60) and SunTimeA >= ms(60000))) and (implies(pre(RelayB) and not RelayB and CarB == 'Request' and not (CardId != 0 and CardId == PriorUserB and CardId != pre(CardHeld)) and not OverCutB and not ClosedB and BadTime <= ms(60000) and (HomeLimit if HomeLimit >= dA(100) else dA(200)) - LastLoad >= dA(120) and FaultB == 'NoFault' and not (PrioA and not PrioB and RelayA and (HomeLimit if HomeLimit >= dA(100) else dA(200)) - LastLoad < dA(180)), (SolarOnB and not PrioB and not (SchedOnB and WindowB)) and SolarSpare < dA(120) and pre(ShortTimeB) + ms(100) > ms(600000)) and implies(PriorPausedB and (RelayB or JoinLeftB > ms(0)) and (SolarOnB and not PrioB and not (SchedOnB and WindowB)), SolarSpare >= dA(60) and SunTimeB >= ms(60000)))` | 증명됨 (2단계 귀납) |
| CHG-P52 | 태양광에 맞추는(태양광 모드가 켜져 있고 우선이 걸리지 않았고 예약 시간 안이 아닌) 커넥터에 전기가 통하고 집의 여유가 12A보다 적고 남는 태양광이 6A 이상이면, 태양광에 맞추지 않는 상대 커넥터에는 예약 시간 안이어도 전기가 통하지 않는다. 태양광에 맞추는 커넥터가 막 붙은 주기(직전 주기에는 통하지 않았음)는 뺀다 | `(implies((SolarOnA and not PrioA and not (SchedOnA and WindowA)) and RelayA and pre(RelayA) and (HomeLimit if HomeLimit >= dA(100) else dA(200)) - LastLoad < dA(120) and SolarSpare >= dA(60) and not (SolarOnB and not PrioB and not (SchedOnB and WindowB)), not RelayB)) and (implies((SolarOnB and not PrioB and not (SchedOnB and WindowB)) and RelayB and pre(RelayB) and (HomeLimit if HomeLimit >= dA(100) else dA(200)) - LastLoad < dA(120) and SolarSpare >= dA(60) and not (SolarOnA and not PrioA and not (SchedOnA and WindowA)), not RelayA))` | 증명됨 (1단계 귀납) |
| CHG-P53 | 카드를 댄 뒤 흐른 시간(`AuthAge`, 시계로 잰 분)이 0보다 큰 것은 태양광 모드가 켜져 있고 예약이 꺼져 있고 카드가 인증되어 있으나 전기가 통하지도 잠기지도 않은 커넥터뿐이고, 새로 인증된 주기가 아니면 24시간이 될 때까지 시계가 나아간 만큼 는다. 태양광 모드가 켜져 있고 예약이 꺼진 커넥터에서 24시간이 된 다음 주기에는 인증이 없고 기억해 둔 카드도 지워지며 전기가 통하지도 쉬지도 않는다. 태양광 모드가 꺼져 있거나 예약이 켜져 있으면, 차가 꽂혀 있고 카드로 멈춘 것이 아닌 한 쉬던 커넥터의 인증은 그대로이다 | `(implies(AuthAgeA > minute(0), SolarOnA and not SchedOnA and UserA != 0 and not RelayA and not LockA and (StartBindA or AuthAgeA == min(pre(AuthAgeA) + ClockStep, minute(1440)))) and implies(pre(AuthAgeA) >= minute(1440) and SolarOnA and not SchedOnA, UserA == 0 and not RelayA and not PausedA and OwnerA == 0) and implies((not SolarOnA or SchedOnA) and PriorPausedA and PriorUserA != 0 and CarA != 'NoCar' and not CardStopA, UserA == PriorUserA)) and (implies(AuthAgeB > minute(0), SolarOnB and not SchedOnB and UserB != 0 and not RelayB and not LockB and (StartBindB or AuthAgeB == min(pre(AuthAgeB) + ClockStep, minute(1440)))) and implies(pre(AuthAgeB) >= minute(1440) and SolarOnB and not SchedOnB, UserB == 0 and not RelayB and not PausedB and OwnerB == 0) and implies((not SolarOnB or SchedOnB) and PriorPausedB and PriorUserB != 0 and CarB != 'NoCar' and not CardStopB, UserB == PriorUserB))` | 증명됨 (1단계 귀납) |
| CHG-P54 | 두 커넥터에 모두 전기가 통하고 한쪽에만 우선이 걸려 있으면, 우선이 걸린 쪽에 허용한 전류는 다른 쪽의 두 배 이상이다. 아닌 것은 우선이 걸린 쪽이 케이블이 버티는 값이나 뜨거운 동안의 상한(`HotCap`)까지 다 받고 있거나, 다른 쪽에 6A까지만 주면서 우선이 걸린 쪽이 아직 12A에 이르지 못하고 낮아지지는 않은 때이거나, 우선이 걸린 쪽이 충전 중인 상대 옆에 막 붙어 상대가 직전까지 받던 전류를 `Room`에서 뺀 값(6A보다 작으면 6A)을 받는 주기뿐이다 | `(implies(PrioA and not PrioB and RelayA and RelayB, OfferA >= 2 * OfferB or OfferA == CableA or (HotA and OfferA == HotCapA) or (OfferB <= dA(60) and OfferA < dA(120) and pre(RelayA) and OfferA >= pre(OfferA)) or (not pre(RelayA) and pre(RelayB) and OfferA == max(Room - pre(OfferB), dA(60))))) and (implies(PrioB and not PrioA and RelayB and RelayA, OfferB >= 2 * OfferA or OfferB == CableB or (HotB and OfferB == HotCapB) or (OfferA <= dA(60) and OfferB < dA(120) and pre(RelayB) and OfferB >= pre(OfferB)) or (not pre(RelayB) and pre(RelayA) and OfferB == max(Room - pre(OfferA), dA(60)))))` | 증명됨 (1단계 귀납) |
| CHG-P55 | 우선이 걸린 차가 충전을 요구하면, 너무 많이 써서 끊거나(`OverCut`) 요청이 취소된(`RestCancel`) 주기가 아닌 한 예약 설정과 태양광 설정이 무엇이든 충전 중이거나, 상대 커넥터가 충전 중이어서 1초(정전 뒤 이어서 붙는 차이면 1분) 이하의 차례를 기다리거나, 쉬고 있으면서 정전에서 돌아온 뒤 5분을 기다리는 중이거나 고장 표시가 있거나 정상값을 읽은 지 60초가 넘었거나 집의 여유가 6A보다 적거나 여유가 이어진 시간이 10초보다 짧거나 5분을 쉬어야 하는데 아직 5분이 안 된 것이다. 차례를 기다리는 시간이 30초 넘게 남았거나 10분을 세고 있는(`RefillLeft`가 0보다 큰) 것은 다 찼던 차(`BeenFull`이 참)뿐이고(다만 정전 뒤 이어서 붙는 차(`Back`이 참)는 10분을 세지 않으면서 1분 이하를 기다릴 수 있다), 다 찼던 차에는 이어지는 충전에서 전기가 통한 적이 없다(`BeenOn`이 거짓). 정전 뒤 이어서 충전하려고 기다리는 차(`Back`이 참)는 다 찼던 차가 아니다 | `(implies(PrioA and CarA == 'Request' and not OverCutA and not RestCancelA, RelayA or (RelayB and JoinLeftA > ms(0) and JoinLeftA <= ms(1000)) or (RelayB and BackA and JoinLeftA > ms(0) and JoinLeftA <= ms(60000)) or (PausedA and (FaultA != 'NoFault' or (BackA and BackAge < ms(300000)) or BadTime > ms(60000) or (HomeLimit if HomeLimit >= dA(100) else dA(200)) - LastLoad < dA(60) or RoomTimeA < ms(10000) or (LongRestA and PauseAgeA < ms(300000)))))) and (implies(PrioB and CarB == 'Request' and not OverCutB and not RestCancelB, RelayB or (RelayA and JoinLeftB > ms(0) and JoinLeftB <= ms(1000)) or (RelayA and BackB and JoinLeftB > ms(0) and JoinLeftB <= ms(60000)) or (PausedB and (FaultB != 'NoFault' or (BackB and BackAge < ms(300000)) or BadTime > ms(60000) or (HomeLimit if HomeLimit >= dA(100) else dA(200)) - LastLoad < dA(60) or RoomTimeB < ms(10000) or (LongRestB and PauseAgeB < ms(300000)))))) and (implies(RefillLeftA > ms(0) or JoinLeftA > ms(30000), BeenFullA or (RefillLeftA == ms(0) and BackA and JoinLeftA <= ms(60000))) and not (BeenFullA and BeenOnA)) and (implies(RefillLeftB > ms(0) or JoinLeftB > ms(30000), BeenFullB or (RefillLeftB == ms(0) and BackB and JoinLeftB <= ms(60000))) and not (BeenFullB and BeenOnB)) and implies(BackA, not BeenFullA and RefillLeftA == ms(0)) and implies(BackB, not BeenFullB and RefillLeftB == ms(0))` | 증명됨 (2단계 귀납) |
| CHG-P56 | 우선이 걸린 커넥터에는 인증된 카드가 있고 꽂혀 있으나 다 차지 않은 차가 있다. 우선은 우선 버튼을 새로 누른 주기에만 새로 걸리고, 직전 주기부터 이어지는 우선은 직전 주기에 충전 중이거나 차의 준비나 집의 여유나 고장이 풀리기나 차례를 기다리던 충전이 있었던 때에만 남는다 | `(implies(PrioA, UserA != 0 and CarA in {'NotReady', 'Request'}) and implies(PrioA and PriorPrioA, pre(RelayA) or pre(PendingA) or PriorPausedA or pre(JoinLeftA) > ms(0)) and implies((PrioA and not PriorPrioA), PrioBtnA and not pre(PrioHeldA))) and (implies(PrioB, UserB != 0 and CarB in {'NotReady', 'Request'}) and implies(PrioB and PriorPrioB, pre(RelayB) or pre(PendingB) or PriorPausedB or pre(JoinLeftB) > ms(0)) and implies((PrioB and not PriorPrioB), PrioBtnB and not pre(PrioHeldB)))` | 증명됨 (1단계 귀납) |
| CHG-P58 | 두 커넥터에 함께 우선이 걸려 있는 일은 없고, 우선은 그 커넥터의 버튼이 눌린 주기에만 새로 걸리고, 한쪽에 우선이 걸려 있던 때에 다른 쪽에서 버튼을 새로 눌러 우선이 걸리면 먼저 걸렸던 쪽은 풀려 있다. 사람의 리셋을 기다리는 커넥터(`NeedReset`이 참)에는 우선이 걸려 있지 않다 | `not (PrioA and PrioB) and (implies((PrioA and not PriorPrioA), not PrioB and PrioBtnA) and implies(NeedResetA, not PrioA)) and (implies((PrioB and not PriorPrioB), not PrioA and PrioBtnB) and implies(NeedResetB, not PrioB))` | 증명됨 (2단계 귀납) |
| CHG-P57 | 우선이 한쪽에만 걸려 있거나 그것이 풀린 지 1초가 되지 않은 때(`EvenHold`) 직전 주기부터 두 커넥터에 모두 전기가 통하고 있으면, 6A 이상 받던 한쪽의 허용 전류를 올리는 주기에는 상대 커넥터의 허용 전류를 낮추지 않고, 상대를 낮춘 지 1초가 지나 있다. 우선이 풀린 뒤 뜨거웠던 커넥터(직전 주기의 `HeatLow`가 참)가 자기 전류를 되돌리는 것은 뺀다. | `(implies((PrioOne or (EvenHold and not pre(HeatLowA))) and pre(RelayA) and pre(RelayB) and RelayA and RelayB and pre(OfferA) >= dA(60) and OfferA > pre(OfferA), OfferB >= pre(OfferB) and pre(LowerAgeB) + ms(100) >= ms(1000))) and (implies((PrioOne or (EvenHold and not pre(HeatLowB))) and pre(RelayB) and pre(RelayA) and RelayB and RelayA and pre(OfferB) >= dA(60) and OfferB > pre(OfferB), OfferA >= pre(OfferA) and pre(LowerAgeA) + ms(100) >= ms(1000)))` | 증명됨 (1단계 귀납) |
| CHG-P59 | 전기가 돌아온 지 10분이 지나도록, 정전 직전에 충전하거나 기다리던 차가 전기를 요구하는데 아직 다시 충전하지 못했다면(`Back`이 참), 이어서 붙은 상대 커넥터와의 간격이나 상대의 차례를 1분 이하로 기다리는 중이거나, 쉬고 있으면서 고장 표시가 있거나, 태양광에 맞추는데 남는 태양광이 6A보다 적거나 넉넉해진 지 60초가 안 되었거나, 집의 여유가 12A보다 적어 태양광 차에 양보하거나, 상대 커넥터에만 우선이 걸리고 집의 여유가 18A보다 적어 양보하거나, 집의 여유가 6A보다 적거나 알 수 없거나, 6A 이상이 이어진 지 10초가 안 된 것이다. 그런 차에는 여유가 모자라 쉰 횟수 때문에 5분을, 다 찼던 차라서 10분을 더 기다리는 일이 없고, 차례를 1분 넘게 기다리는 일도 없다 | `(implies(BackAge >= ms(600000) and BackA and CarA == 'Request', (RelayB and JoinLeftA > ms(0) and JoinLeftA <= ms(60000)) or (PausedA and (FaultA != 'NoFault' or ((SolarOnA and not PrioA and not (SchedOnA and WindowA)) and (SolarSpare < dA(60) or SunTimeA < ms(60000))) or (not (SolarOnA and not PrioA and not (SchedOnA and WindowA)) and (SolarOnB and not PrioB and not (SchedOnB and WindowB)) and RelayB and SolarSpare >= dA(60) and (HomeLimit if HomeLimit >= dA(100) else dA(200)) - LastLoad < dA(120)) or (PrioB and not PrioA and RelayB and (HomeLimit if HomeLimit >= dA(100) else dA(200)) - LastLoad < dA(180)) or BadTime > ms(60000) or (HomeLimit if HomeLimit >= dA(100) else dA(200)) - LastLoad < dA(60) or RoomTimeA < ms(10000)))) and implies(BackA, not LongRestA and not BeenFullA and RefillLeftA == ms(0) and JoinLeftA <= ms(60000))) and (implies(BackAge >= ms(600000) and BackB and CarB == 'Request', (RelayA and JoinLeftB > ms(0) and JoinLeftB <= ms(60000)) or (PausedB and (FaultB != 'NoFault' or ((SolarOnB and not PrioB and not (SchedOnB and WindowB)) and (SolarSpare < dA(60) or SunTimeB < ms(60000))) or (not (SolarOnB and not PrioB and not (SchedOnB and WindowB)) and (SolarOnA and not PrioA and not (SchedOnA and WindowA)) and RelayA and SolarSpare >= dA(60) and (HomeLimit if HomeLimit >= dA(100) else dA(200)) - LastLoad < dA(120)) or (PrioA and not PrioB and RelayA and (HomeLimit if HomeLimit >= dA(100) else dA(200)) - LastLoad < dA(180)) or BadTime > ms(60000) or (HomeLimit if HomeLimit >= dA(100) else dA(200)) - LastLoad < dA(60) or RoomTimeB < ms(10000)))) and implies(BackB, not LongRestB and not BeenFullB and RefillLeftB == ms(0) and JoinLeftB <= ms(60000)))` | 증명됨 (2단계 귀납) |
| CHG-P60 | 정전 뒤 이어서 충전하려고 기다리던 차(직전 주기의 `Back`이 참)가 기다림을 그치는 것은 전기가 통했거나, 차가 빠졌거나 다 찼거나, 인증된 카드를 새로 댔거나, 잠기지 않은 커넥터에서 정지가 눌렸거나, 예약 시간 밖이거나(`Closed`), 리셋을 기다리는 중에 예약 시작 시각이 지났거나(`MissNow`), 태양광만 기다린 지 24시간이 되었거나, 준비 안 된 차를 기다린 지 60초가 된(`WaitDue`, 예약을 기다리던 중에 예약을 끈 때만 센다) 때와, 5분이 지난 뒤 여느 예약된 충전으로 이어서 기다리는(`SchedHold`가 참) 때뿐이다. 시작 버튼을 눌러서 그치는 일은 없다. 정지를 누르고 있으면 기다리지 않는다 | `(implies(PriorBackA and not BackA, RelayA or CarA in {'NoCar', 'Full'} or (CardId != 0 and CardId == PriorUserA and CardId != pre(CardHeld)) or (StopBtnA and not PriorLockA) or ClosedA or MissNowA or pre(AuthAgeA) >= minute(1440) or (WaitDueA and CarA == 'NotReady') or (SchedHoldA and BackAge >= ms(300000))) and implies(BackA, not StopHeldA)) and (implies(PriorBackB and not BackB, RelayB or CarB in {'NoCar', 'Full'} or (CardId != 0 and CardId == PriorUserB and CardId != pre(CardHeld)) or (StopBtnB and not PriorLockB) or ClosedB or MissNowB or pre(AuthAgeB) >= minute(1440) or (WaitDueB and CarB == 'NotReady') or (SchedHoldB and BackAge >= ms(300000))) and implies(BackB, not StopHeldB))` | 증명됨 (2단계 귀납) |
| CHG-P61 | 정전 직전에 카드가 인증된 채 고장 없이 충전하고 있던 커넥터는, 전기가 돌아온 첫 주기에 다 차지 않은 차가 꽂혀 있고 그 주기에 카드를 대고 있지 않고 시작 시각과 끝 시각이 같은 예약이 켜져 있지 않으면, 같은 카드로 인증된 채 이어서 충전하려고 기다리며(`Back`이 참) 기다리는 중을 표시하고, 고장 표시가 없으면 잠겨 있다 | `(implies(pre(BackAge) < ms(0) and SavedOk and SavedUserA != 0 and SavedLampA == 'Charging' and SavedFaultA == 'NoFault' and not SavedNeedResetA and CarA in {'NotReady', 'Request'} and CardId == 0 and not (SchedOnA and SchedStartA == SchedEndA), BackA and UserA == SavedUserA and LampA == 'Waiting' and (LockA or FaultA != 'NoFault'))) and (implies(pre(BackAge) < ms(0) and SavedOk and SavedUserB != 0 and SavedLampB == 'Charging' and SavedFaultB == 'NoFault' and not SavedNeedResetB and CarB in {'NotReady', 'Request'} and CardId == 0 and not (SchedOnB and SchedStartB == SchedEndB), BackB and UserB == SavedUserB and LampB == 'Waiting' and (LockB or FaultB != 'NoFault')))` | 증명됨 (2단계 귀납) |
| CHG-P62 | 정전 뒤 이어서 충전하는 커넥터에 처음 전기가 통하는 것은 전기가 돌아온 지 5분이 된 때부터이고, 두 커넥터가 같은 주기에 이어서 통하는 일은 없으며, 상대 커넥터가 정전 뒤 이어서 통한 뒤 계속 통하고 있으면 그때부터 1분이 지난 때부터이다. 그런 커넥터가 차례를 기다리면 남은 차례(`JoinLeft`)는 그 1분 가운데 남은 시간(`GapLeft`)보다 짧지 않다. 차례를 기다리는 동안(`JoinLeft`가 0보다 큼) 상대 커넥터에는 전기가 통하고, 정전 뒤 이어서 충전하려고 기다리는 차는 다 찼던 차가 아니다. 10분을 세는(`RefillLeft`가 0보다 큼) 차는 다 찼던 차이고, 다 찼던 차에는 이어지는 충전에서 전기가 통한 적이 없다 | `(implies(PriorBackA and RelayA, BackAge >= ms(300000) and not (PriorBackB and RelayB) and (pre(GapLeft) <= ms(100) or not (pre(RelayB) and RelayB))) and implies(BackA and JoinLeftA > ms(0), JoinLeftA >= GapLeft) and implies(JoinLeftA > ms(0), RelayB) and implies(BackA, not BeenFullA and RefillLeftA == ms(0)) and implies(RefillLeftA > ms(0), BeenFullA) and not (BeenFullA and BeenOnA)) and (implies(PriorBackB and RelayB, BackAge >= ms(300000) and not (PriorBackA and RelayA) and (pre(GapLeft) <= ms(100) or not (pre(RelayA) and RelayA))) and implies(BackB and JoinLeftB > ms(0), JoinLeftB >= GapLeft) and implies(JoinLeftB > ms(0), RelayA) and implies(BackB, not BeenFullB and RefillLeftB == ms(0)) and implies(RefillLeftB > ms(0), BeenFullB) and not (BeenFullB and BeenOnB))` | 증명됨 (2단계 귀납) |
| CHG-P63 | 예약 끝 시각을 넘겨 더 충전해도 되는 시간(`Extra`)은 정전 때 예약 시간 안에서 충전하고 있던(카드가 인증된 채 충전 중을 표시하던) 차가 전기가 돌아온 첫 주기에만 받고, 그 양은 정전된 때 남아 있던 예약 시간이며, 그 뒤로는 시계가 나아간 만큼 주기마다 줄거나 0이 된다(12시간 넘게 나아간 것으로 세어지는 때, 곧 시계를 뒤로 맞춘 주기에는 그대로이다) | `(implies(ExtraA > minute(0), SchedOnA and ((pre(BackAge) >= ms(0) and (ExtraA == PriorExtraA - ClockStep or (ExtraA == PriorExtraA and ClockStep > minute(720)))) or (pre(BackAge) < ms(0) and SavedOk and SavedLampA == 'Charging' and SavedUserA != 0 and CutOpenA and (CutClock + ExtraA) % 1440 == SchedEndA)))) and (implies(ExtraB > minute(0), SchedOnB and ((pre(BackAge) >= ms(0) and (ExtraB == PriorExtraB - ClockStep or (ExtraB == PriorExtraB and ClockStep > minute(720)))) or (pre(BackAge) < ms(0) and SavedOk and SavedLampB == 'Charging' and SavedUserB != 0 and CutOpenB and (CutClock + ExtraB) % 1440 == SchedEndB))))` | 증명됨 (1단계 귀납) |
| CHG-P64 | 정전 직전에 리셋을 기다리던 커넥터는 전기가 돌아온 첫 주기에도 리셋을 기다리며 고장을 표시하고 전기가 통하지 않는다 | `(implies(pre(BackAge) < ms(0) and SavedOk and SavedNeedResetA, NeedResetA and FaultA != 'NoFault' and not RelayA)) and (implies(pre(BackAge) < ms(0) and SavedOk and SavedNeedResetB, NeedResetB and FaultB != 'NoFault' and not RelayB))` | 증명됨 (1단계 귀납) |

## 상황 예

솔버가 조건마다 경계의 안팎에서 고른 예이고, 마지막 칸은 사람이 확인했는지입니다. 빌드할 때마다 계약이 지금도 같은 결과를 내는지 다시 증명합니다.

| ID | 상황 | 결과 | 사람 확인 |
|---|---|---|---|
| EVC-CHG-S1 | 커넥터 A의 태양광 모드가 꺼져 있을 때: 커넥터 A에 고장이 없고 뜨겁지도 않을 때: 커넥터 A에 카드가 인증되어 잠겨 있는 때: 20A 케이블로 충전 중에 누군가 카드 없이 정지 버튼을 누름 → 듣지 않고 20A로 계속 충전한다 (`CarA`=Request, `StopBtnA`=참, `StartBtnA`=거짓, `MeasA`=200, `pre(OfferA)`=200, `pre(RelayA)`=참, `SchedOnA`=거짓, `pre(UserA)`=7, `pre(LockA)`=참, `CardId`=0, `HomeLimit`=1000, `HomeLoad`=0, `CarB`=NoCar, `CableA`=200, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatLowA)`=거짓, `SolarOnA`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=참, `OfferA`=200, `LampA`=Charging, `LockA`=참 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S2 | 커넥터 A의 태양광 모드가 꺼져 있을 때: 커넥터 A에 고장이 없고 뜨겁지도 않을 때: 커넥터 A에 카드가 인증되어 잠겨 있는 때: 커넥터 A의 예약이 꺼져 있을 때: 커넥터 B에 차가 없을 때, 집에 여유가 넉넉할 때(한도 50A, 다른 전기 제품 10A) 20A 케이블로 충전 중에 차가 20.1A를 씀 → 끊지 않고 계속 충전하며 "충전 중"을 표시한다 (`CarA`=Request, `StopBtnA`=거짓, `CableA`=200, `HomeLimit`=500, `HomeLoad`=100, `MeasA`=201, `pre(OfferA)`=200, `pre(RelayA)`=참, `CarB`=NoCar, `SchedOnA`=거짓, `pre(UserA)`=7, `pre(LockA)`=참, `CardId`=0, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatLowA)`=거짓, `SolarOnA`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=참, `OfferA`=200, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S3 | 커넥터 A의 태양광 모드가 꺼져 있을 때: 커넥터 A에 고장이 없고 뜨겁지도 않을 때: 커넥터 A에 카드가 인증되어 잠겨 있는 때: 커넥터 A의 예약이 꺼져 있을 때: 커넥터 B에 차가 없을 때, 집에 여유가 넉넉할 때(한도 50A, 다른 전기 제품 10A) 20A 케이블로 충전 중에 차가 딱 20A를 씀 → 20A를 허용하며 계속 충전한다 (`CarA`=Request, `StopBtnA`=거짓, `CableA`=200, `HomeLimit`=500, `HomeLoad`=100, `MeasA`=200, `pre(OfferA)`=200, `pre(RelayA)`=참, `CarB`=NoCar, `SchedOnA`=거짓, `pre(UserA)`=7, `pre(LockA)`=참, `CardId`=0, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatLowA)`=거짓, `SolarOnA`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=참, `OfferA`=200, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S4 | 등록된 카드를 대어 둔 때: 커넥터 A의 예약이 꺼져 있을 때: 직전에 차례를 기다리던 것이 아닐 때, 꽂혔지만 아직 준비되지 않은, 충전 중이거나 여유를 기다리며 쉬던 것도 아닌 차에서 시작을 누름 → 전기는 통하지 않고 "기다리는 중"을 표시한다 (`CarA`=NotReady, `StopBtnA`=거짓, `StartBtnA`=참, `pre(StartHeldA)`=거짓, `pre(RelayA)`=거짓, `pre(PausedA)`=거짓, `pre(JoinLeftA)`=0, `SchedOnA`=거짓, `pre(UserA)`=0, `pre(OwnerA)`=0, `pre(LockA)`=거짓, `pre(CardWait)`=7, `pre(CardAge)`=1000, `CardId`=0, `pre(PendingA)`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting, `PendingA`=참 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S5 | 커넥터 A의 태양광 모드가 꺼져 있을 때: 커넥터 A에 고장이 없고 뜨겁지도 않을 때: 커넥터 A에 카드가 인증되어 있고 아직 잠기지 않은 때: 커넥터 A의 예약이 꺼져 있을 때: 커넥터 B에 차가 없을 때, 집에 여유가 넉넉할 때(한도 50A, 다른 전기 제품 10A) 시작을 누른 지 60초 안에, 기다리던 차가 충전을 요구함 → 20A 케이블이면 20A로 저절로 충전을 시작한다 (`CarA`=Request, `StopBtnA`=거짓, `StartBtnA`=거짓, `CableA`=200, `HomeLimit`=500, `HomeLoad`=100, `pre(PendingA)`=참, `pre(WaitTimeA)`=30000, `CarB`=NoCar, `SchedOnA`=거짓, `pre(UserA)`=7, `pre(LockA)`=거짓, `CardId`=0, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatLowA)`=거짓, `SolarOnA`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=참, `OfferA`=200, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S6 | 커넥터 A에 고장이 없고 뜨겁지도 않을 때: 커넥터 A에 카드가 인증되어 잠겨 있는 때: 충전하던 차가 준비 안 됨으로 바뀜 → 전기를 끊고, 아직 잠겨 있으므로 "기다리는 중"을 표시한다 (`CarA`=NotReady, `StopBtnA`=거짓, `StartBtnA`=거짓, `pre(RelayA)`=참, `SchedOnA`=거짓, `pre(UserA)`=7, `pre(LockA)`=참, `CardId`=0, `pre(SchedHoldA)`=거짓, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatLowA)`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting, `PendingA`=거짓, `LockA`=참 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S7 | 커넥터 A에 고장이 없고 뜨겁지도 않을 때: 커넥터 A에 카드가 인증되어 잠겨 있는 때: 다 차서 잠긴 채로 있던 차가 다시 충전을 요구하고 버튼은 누르지 않음 → 충전하지 않고 "기다리는 중"을 표시한다 (`CarA`=Request, `StopBtnA`=거짓, `StartBtnA`=거짓, `pre(LampA)`=Done, `SchedOnA`=거짓, `pre(UserA)`=7, `pre(LockA)`=참, `CardId`=0, `pre(RelayA)`=거짓, `pre(PausedA)`=거짓, `pre(JoinLeftA)`=0, `pre(PendingA)`=거짓, `pre(SchedHoldA)`=거짓, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatLowA)`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting, `LockA`=참 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S8 | 충전한 적 없는 다 찬 차에서 시작을 누름 → 충전하지 않고 "완료"를 표시한다 (`CarA`=Full, `StopBtnA`=거짓, `StartBtnA`=참, `pre(LampA)`=Plugged, `pre(StartHeldA)`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=거짓, `OfferA`=0, `LampA`=Done | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S9 | 등록된 카드를 대어 둔 때: 커넥터 A의 예약이 꺼져 있을 때: 충전을 요구하는 차에서 시작과 정지를 동시에 누름 → 충전하지 않고 "차가 꽂혀 있음"을 표시한다 (`CarA`=Request, `StopBtnA`=참, `StartBtnA`=참, `pre(RelayA)`=거짓, `pre(StartHeldA)`=거짓, `SchedOnA`=거짓, `pre(UserA)`=0, `pre(OwnerA)`=0, `pre(LockA)`=거짓, `pre(CardWait)`=7, `pre(CardAge)`=1000, `CardId`=0, `pre(PendingA)`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=거짓, `OfferA`=0, `LampA`=Plugged | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S10 | 커넥터 A의 태양광 모드가 꺼져 있을 때: 커넥터 A에 고장이 없고 뜨겁지도 않을 때: 커넥터 A에 카드가 인증되어 잠겨 있는 때: 커넥터 A의 예약이 꺼져 있을 때: 커넥터 B에 차가 없을 때, 집에 여유가 넉넉할 때(한도 50A, 다른 전기 제품 10A) 32A 케이블로 충전 중에 거의 다 찬 차가 스스로 3A만 씀 → 32A를 허용하며 계속 충전한다 (`CarA`=Request, `StopBtnA`=거짓, `CableA`=320, `HomeLimit`=500, `HomeLoad`=100, `MeasA`=30, `pre(OfferA)`=320, `pre(RelayA)`=참, `CarB`=NoCar, `SchedOnA`=거짓, `pre(UserA)`=7, `pre(LockA)`=참, `CardId`=0, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatLowA)`=거짓, `SolarOnA`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=참, `OfferA`=320, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S17 | 커넥터 A의 태양광 모드가 꺼져 있을 때: 커넥터 A에 고장이 없고 뜨겁지도 않을 때: 커넥터 A에 카드가 인증되어 잠겨 있는 때: 커넥터 A의 예약이 꺼져 있을 때: 커넥터 B에 차가 없을 때, 집에 여유가 넉넉할 때(한도 50A, 다른 전기 제품 10A) 20A 케이블로 충전 중에 차가 21.1A를 쓴 것이 5.0초 이어짐 → 아직 끊지 않고 계속 충전한다 (`CarA`=Request, `StopBtnA`=거짓, `CableA`=200, `HomeLimit`=500, `HomeLoad`=100, `MeasA`=211, `pre(OfferA)`=200, `pre(RelayA)`=참, `pre(OverTimeA)`=4900, `CarB`=NoCar, `pre(RelayB)`=거짓, `SchedOnA`=거짓, `pre(UserA)`=7, `pre(LockA)`=참, `CardId`=0, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatLowA)`=거짓, `SolarOnA`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=참, `OfferA`=200, `LampA`=Charging, `OverTimeA`=5000 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S18 | 커넥터 A에 고장이 없고 뜨겁지도 않을 때: 커넥터 A에 카드가 인증되어 잠겨 있는 때: 커넥터 A의 예약이 꺼져 있을 때: 20A 케이블로 충전 중에 차가 21.1A를 쓴 것이 5.1초 이어짐 → 끊기고, 아직 잠겨 있으므로 "기다리는 중"을 표시한다 (`CarA`=Request, `StopBtnA`=거짓, `StartBtnA`=거짓, `MeasA`=211, `pre(OfferA)`=200, `pre(RelayA)`=참, `pre(OverTimeA)`=5000, `SchedOnA`=거짓, `pre(UserA)`=7, `pre(LockA)`=참, `CardId`=0, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatLowA)`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting, `LockA`=참 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S19 | 커넥터 A의 태양광 모드가 꺼져 있을 때: 커넥터 A에 고장이 없고 뜨겁지도 않을 때: 커넥터 A에 카드가 인증되어 잠겨 있는 때: 커넥터 A의 예약이 꺼져 있을 때: 집에 여유가 넉넉할 때(한도 50A, 다른 전기 제품 10A) 차가 21.1A를 4.9초 동안 쓰다가 0.1초만 21.0A로 줄임 → 계속 충전하고 5초를 처음부터 다시 센다 (`CarA`=Request, `StopBtnA`=거짓, `CableA`=200, `HomeLimit`=500, `HomeLoad`=100, `MeasA`=210, `pre(OfferA)`=200, `pre(RelayA)`=참, `pre(OverTimeA)`=4900, `SchedOnA`=거짓, `pre(UserA)`=7, `pre(LockA)`=참, `CardId`=0, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatLowA)`=거짓, `SolarOnA`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=참, `OverTimeA`=0 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S20 | 커넥터 A에 카드가 인증되어 있고 아직 잠기지 않은 때: 커넥터 A의 예약이 꺼져 있을 때: 시작을 누르고 60초가 되었는데 차가 아직 준비되지 않음 → 요청을 취소하고 "차가 꽂혀 있음"을 표시한다 (`CarA`=NotReady, `StopBtnA`=거짓, `StartBtnA`=거짓, `pre(PendingA)`=참, `pre(WaitTimeA)`=59900, `SchedOnA`=거짓, `pre(UserA)`=7, `pre(LockA)`=거짓, `CardId`=0, `pre(SchedHoldA)`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=거짓, `LampA`=Plugged, `PendingA`=거짓 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S21 | 커넥터 A의 태양광 모드가 꺼져 있을 때: 커넥터 A에 고장이 없고 뜨겁지도 않을 때: 등록된 카드를 대어 둔 때: 커넥터 A의 예약이 꺼져 있을 때: 커넥터 B에 차가 없을 때, 집에 여유가 넉넉할 때(한도 50A, 다른 전기 제품 10A) 정지를 누르고 있는 동안 누른 시작을 계속 누른 채 정지를 뗌, 차는 충전을 요구하는 중 → 떼는 순간 충전을 시작한다 (`CarA`=Request, `StopBtnA`=거짓, `StartBtnA`=참, `CableA`=200, `HomeLimit`=500, `HomeLoad`=100, `pre(StartHeldA)`=참, `pre(StopHeldA)`=참, `pre(HoldLiveA)`=참, `CarB`=NoCar, `SchedOnA`=거짓, `pre(UserA)`=0, `pre(OwnerA)`=0, `pre(LockA)`=거짓, `pre(CardWait)`=7, `pre(CardAge)`=1000, `CardId`=0, `pre(RelayA)`=거짓, `pre(PendingA)`=거짓, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatLowA)`=거짓, `SolarOnA`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=참, `OfferA`=200, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S22 | 등록된 카드를 대어 둔 때: 커넥터 A의 예약이 꺼져 있을 때: 직전에 차례를 기다리던 것이 아닐 때, 정지를 누르고 있는 동안 누른 시작을 계속 누른 채 정지를 뗌, 차는 준비 안 됨 → 전기는 통하지 않고 "기다리는 중"을 표시하며 60초를 센다 (`CarA`=NotReady, `StopBtnA`=거짓, `StartBtnA`=참, `pre(StartHeldA)`=참, `pre(StopHeldA)`=참, `pre(HoldLiveA)`=참, `pre(JoinLeftA)`=0, `SchedOnA`=거짓, `pre(UserA)`=0, `pre(OwnerA)`=0, `pre(LockA)`=거짓, `pre(CardWait)`=7, `pre(CardAge)`=1000, `CardId`=0, `pre(RelayA)`=거짓, `pre(PendingA)`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=거짓, `LampA`=Waiting, `PendingA`=참, `WaitTimeA`=0 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S23 | 완료를 표시하던(잠겨 있든 풀려 있든) 차가 준비 안 됨으로 바뀜 → "완료"를 계속 표시한다 (`CarA`=NotReady, `StopBtnA`=거짓, `StartBtnA`=거짓, `pre(LampA)`=Done, `pre(SchedHoldA)`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=거짓, `LampA`=Done | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S24 | 차를 꽂지 않고 시작을 누름 → 표시등은 꺼져 있고 누른 것을 기억하지 않는다 (`CarA`=NoCar, `StopBtnA`=거짓, `StartBtnA`=참, `pre(StartHeldA)`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=거짓, `LampA`=Dark, `PendingA`=거짓 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S25 | 커넥터 A의 태양광 모드가 꺼져 있을 때: 커넥터 A에 카드가 인증되어 있고 아직 잠기지 않은 때: 커넥터 A의 예약이 꺼져 있을 때: 시작을 누르고 30초 기다리던 중에 시작을 다시 누름 → 계속 "기다리는 중"이고 60초를 처음부터 다시 센다 (`CarA`=NotReady, `StopBtnA`=거짓, `StartBtnA`=참, `pre(StartHeldA)`=거짓, `pre(PendingA)`=참, `pre(WaitTimeA)`=30000, `SchedOnA`=거짓, `pre(UserA)`=7, `pre(LockA)`=거짓, `CardId`=0, `SolarOnA`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=거짓, `LampA`=Waiting, `WaitTimeA`=0 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S48 | 커넥터 A에 고장이 없고 뜨겁지도 않을 때: 커넥터 A에 카드가 인증되어 잠겨 있는 때: 초과 전류로 끊겨 잠겨 있는 차에서 시작을 계속 누르고 있음 → 새로 누른 것이 아니므로 충전하지 않고 "기다리는 중"을 표시한다 (`CarA`=Request, `StopBtnA`=거짓, `StartBtnA`=참, `pre(RelayA)`=거짓, `pre(PausedA)`=거짓, `pre(StartHeldA)`=참, `pre(StopHeldA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(JoinLeftA)`=0, `SchedOnA`=거짓, `pre(UserA)`=7, `pre(LockA)`=참, `CardId`=0, `pre(PendingA)`=거짓, `pre(SchedHoldA)`=거짓, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatLowA)`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting, `HoldLiveA`=거짓 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S70 | 등록된 카드를 대어 둔 때: 커넥터 A의 예약이 꺼져 있을 때: 초과 전류로 끊긴 뒤 정지를 누르고 있는 동안 시작을 떼었다가 새로 누름 → 정지를 떼는 순간 쓸 수 있는 시작으로 치지 않아, 떼어도 충전하지 않는다 (`CarA`=Request, `StopBtnA`=참, `StartBtnA`=참, `pre(RelayA)`=거짓, `pre(StartHeldA)`=거짓, `pre(StopHeldA)`=참, `pre(NeedPressA)`=참, `pre(HoldLiveA)`=거짓, `SchedOnA`=거짓, `pre(UserA)`=0, `pre(OwnerA)`=0, `pre(LockA)`=거짓, `pre(CardWait)`=7, `pre(CardAge)`=1000, `CardId`=0, `pre(PendingA)`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=거짓, `HoldLiveA`=거짓, `LampA`=Plugged | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S71 | 등록된 카드를 대어 둔 때: 커넥터 A의 예약이 꺼져 있을 때: 직전에 차례를 기다리던 것이 아닐 때, 충전하고 있지 않던 차에서 정지를 누르고 있는 동안 시작을 누름 → 정지를 떼는 순간 쓸 수 있는 시작으로 쳐서, 시작을 누른 채 정지를 떼면 충전한다 (`CarA`=Request, `StopBtnA`=참, `StartBtnA`=참, `pre(RelayA)`=거짓, `pre(StartHeldA)`=거짓, `pre(StopHeldA)`=참, `pre(NeedPressA)`=거짓, `pre(JoinLeftA)`=0, `SchedOnA`=거짓, `pre(UserA)`=0, `pre(OwnerA)`=0, `pre(LockA)`=거짓, `pre(CardWait)`=7, `pre(CardAge)`=1000, `CardId`=0, `pre(PendingA)`=거짓, `CarB`=NoCar, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=거짓, `HoldLiveA`=참, `LampA`=Plugged | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S80 | 커넥터 A의 태양광 모드가 꺼져 있을 때: 커넥터 A에 고장이 없고 뜨겁지도 않을 때: 커넥터 A에 카드가 인증되어 잠겨 있는 때: 커넥터 A의 예약이 꺼져 있을 때: 커넥터 B에 차가 없을 때, 집 한도 50A, 32A 케이블로 32A 충전 중에 다른 전기 제품이 10A에서 30A로 늘고 차는 아직 32A를 씀(합계 62A) → 끊지 않고 그 순간 20A로 줄이라고 알린다 (`CarA`=Request, `StopBtnA`=거짓, `CableA`=320, `HomeLimit`=500, `HomeLoad`=300, `MeasA`=320, `pre(OfferA)`=320, `pre(RelayA)`=참, `pre(OverTimeA)`=0, `CarB`=NoCar, `SchedOnA`=거짓, `pre(UserA)`=7, `pre(LockA)`=참, `CardId`=0, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatLowA)`=거짓, `SolarOnA`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=참, `OfferA`=200, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S81 | 커넥터 A의 태양광 모드가 꺼져 있을 때: 커넥터 A에 고장이 없고 뜨겁지도 않을 때: 커넥터 A에 카드가 인증되어 잠겨 있는 때: 커넥터 A의 예약이 꺼져 있을 때: 커넥터 B에 차가 없을 때, 집 한도 50A, 다른 전기 제품 30A, 차에 20A를 허용했는데 차가 20.1A를 계속 씀(합계 50.1A) → 끊지 않고 계속 충전한다 (`CarA`=Request, `StopBtnA`=거짓, `CableA`=320, `HomeLimit`=500, `HomeLoad`=300, `MeasA`=201, `pre(OfferA)`=200, `pre(RelayA)`=참, `CarB`=NoCar, `SchedOnA`=거짓, `pre(UserA)`=7, `pre(LockA)`=참, `CardId`=0, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatLowA)`=거짓, `SolarOnA`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=참, `OfferA`=200, `LampA`=Charging, `OverTimeA`=0 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S82 | 커넥터 A의 태양광 모드가 꺼져 있을 때: 커넥터 A에 고장이 없고 뜨겁지도 않을 때: 커넥터 A에 카드가 인증되어 잠겨 있는 때: 커넥터 A의 예약이 꺼져 있을 때: 커넥터 B에 차가 없을 때, 집 한도 50A, 충전 중에 다른 전기 제품이 44A로 늘어 차에 딱 6A가 남음 → 끊지 않고 6A로 줄여 계속 충전한다 (`CarA`=Request, `StopBtnA`=거짓, `HomeLimit`=500, `HomeLoad`=440, `MeasA`=60, `pre(OfferA)`=320, `pre(RelayA)`=참, `CarB`=NoCar, `SchedOnA`=거짓, `pre(UserA)`=7, `pre(LockA)`=참, `CardId`=0, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatLowA)`=거짓, `SolarOnA`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=참, `OfferA`=60, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S83 | 커넥터 A에 카드가 인증되어 잠겨 있는 때: 커넥터 A의 예약이 꺼져 있을 때: 집 한도 50A, 충전 중에 다른 전기 제품이 44.1A로 늘어 차에 5.9A가 남음 → 끊고 쉬며 "기다리는 중"을 표시한다 (`CarA`=Request, `StopBtnA`=거짓, `HomeLimit`=500, `HomeLoad`=441, `MeasA`=59, `pre(OfferA)`=60, `pre(RelayA)`=참, `SchedOnA`=거짓, `pre(UserA)`=7, `pre(LockA)`=참, `CardId`=0, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting, `PausedA`=참 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S84 | 커넥터 A에 카드가 인증되어 잠겨 있는 때: 커넥터 A의 예약이 꺼져 있을 때: 커넥터 B에 차가 없을 때, 집 한도 50A, 여유가 모자라 쉬던 중에 다른 전기 제품이 44A로 줄어 6A가 남음, 버튼은 누르지 않음 → 바로 잇지 않고 "기다리는 중"을 표시하며 10초를 세기 시작한다 (`CarA`=Request, `StopBtnA`=거짓, `StartBtnA`=거짓, `HomeLimit`=500, `HomeLoad`=440, `pre(RelayA)`=거짓, `pre(PausedA)`=참, `pre(RoomTimeA)`=0, `CarB`=NoCar, `SchedOnA`=거짓, `pre(UserA)`=7, `pre(LockA)`=참, `CardId`=0, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting, `RoomTimeA`=100 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S85 | 등록된 카드를 대어 둔 때: 커넥터 A의 예약이 꺼져 있을 때: 직전에 차례를 기다리던 것이 아닐 때, 집 한도 50A, 다른 전기 제품 45A라 5A만 남았을 때 충전을 요구하는 차에서 처음으로 시작을 누름 → 충전하지 않고 "기다리는 중"을 표시한다 (`CarA`=Request, `StopBtnA`=거짓, `StartBtnA`=참, `HomeLimit`=500, `HomeLoad`=450, `pre(RelayA)`=거짓, `pre(StartHeldA)`=거짓, `pre(PausedA)`=거짓, `pre(JoinLeftA)`=0, `SchedOnA`=거짓, `pre(UserA)`=0, `pre(OwnerA)`=0, `pre(LockA)`=거짓, `pre(CardWait)`=7, `pre(CardAge)`=1000, `CardId`=0, `pre(PendingA)`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting, `PausedA`=참 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S86 | 커넥터 A의 태양광 모드가 꺼져 있을 때: 커넥터 A에 고장이 없고 뜨겁지도 않을 때: 커넥터 A에 카드가 인증되어 잠겨 있는 때: 커넥터 A의 예약이 꺼져 있을 때: 커넥터 B에 차가 없을 때, 집 한도 50A, 다른 전기 제품 30A일 때 20A로 충전 중에 집 전류 센서가 이상한 값(-0.1A)을 냄 → 마지막 정상값 30A로 계산해 20A로 계속 충전한다 (`CarA`=Request, `StopBtnA`=거짓, `CableA`=320, `HomeLimit`=500, `HomeLoad`=-1, `MeasA`=200, `pre(OfferA)`=200, `pre(RelayA)`=참, `pre(LastLoad)`=300, `pre(BadTime)`=0, `CarB`=NoCar, `SchedOnA`=거짓, `pre(UserA)`=7, `pre(LockA)`=참, `CardId`=0, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatLowA)`=거짓, `SolarOnA`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=참, `OfferA`=200, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S87 | 커넥터 A에 카드가 인증되어 잠겨 있는 때: 커넥터 A의 예약이 꺼져 있을 때: 충전하다가 여유가 모자라 쉬던 차가 준비 안 됨으로 바뀜, 버튼은 누르지 않음 → 끝내지 않고 "기다리는 중"을 표시하며 요청을 기억한다 (`CarA`=NotReady, `StopBtnA`=거짓, `pre(RelayA)`=거짓, `pre(PausedA)`=참, `pre(BeenOnA)`=참, `StartBtnA`=거짓, `SchedOnA`=거짓, `pre(UserA)`=7, `pre(LockA)`=참, `CardId`=0, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting, `PausedA`=참 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S88 | 커넥터 A에 카드가 인증되어 있고 아직 잠기지 않은 때: 커넥터 A의 예약이 꺼져 있을 때: 아직 한 번도 충전하지 못하고 쉬는 중에 정지를 누름 → 기다림을 끝내고 "차가 꽂혀 있음"을 표시한다 (`CarA`=Request, `StopBtnA`=참, `StartBtnA`=거짓, `pre(RelayA)`=거짓, `pre(PausedA)`=참, `SchedOnA`=거짓, `pre(UserA)`=7, `pre(LockA)`=거짓, `CardId`=0, `pre(BeenOnA)`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=거짓, `OfferA`=0, `LampA`=Plugged, `PausedA`=거짓 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S89 | 커넥터 A에 카드가 인증되어 잠겨 있는 때: 커넥터 A의 예약이 꺼져 있을 때: 커넥터 B에 차가 없을 때, 집 한도 50A, 쉬던 중 여유 6A가 9.9초째 이어짐, 버튼은 누르지 않음 → 아직 잇지 않는다. 쉬기 전에 전류를 넘겨 쓴 시간은 남아 있지 않다 (`CarA`=Request, `StopBtnA`=거짓, `StartBtnA`=거짓, `HomeLimit`=500, `HomeLoad`=440, `pre(RelayA)`=거짓, `pre(PausedA)`=참, `pre(RoomTimeA)`=9800, `CarB`=NoCar, `SchedOnA`=거짓, `pre(UserA)`=7, `pre(LockA)`=참, `CardId`=0, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=거짓, `LampA`=Waiting, `RoomTimeA`=9900, `OverTimeA`=0 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S90 | 커넥터 A에 카드가 인증되어 있고 아직 잠기지 않은 때: 커넥터 A의 예약이 꺼져 있을 때: 아직 한 번도 충전하지 못하고 쉬던 중 시작을 계속 누른 채 정지를 누름 → 요청을 취소하고 "꽂혀 있음"을 표시하며, 누르고 있던 시작은 정지를 떼어도 쓰지 않는다 (`CarA`=Request, `StopBtnA`=참, `StartBtnA`=참, `pre(RelayA)`=거짓, `pre(PausedA)`=참, `pre(StartHeldA)`=참, `SchedOnA`=거짓, `pre(UserA)`=7, `pre(LockA)`=거짓, `CardId`=0, `pre(BeenOnA)`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=거짓, `OfferA`=0, `LampA`=Plugged, `PausedA`=거짓, `HoldLiveA`=거짓 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S201 | 커넥터 A의 태양광 모드가 꺼져 있을 때: 커넥터 A에 고장이 없고 뜨겁지도 않을 때: 커넥터 A에 카드가 인증되어 잠겨 있는 때: 커넥터 A의 예약이 꺼져 있을 때: 커넥터 B에 차가 없을 때, 집 한도 50A, 이번 1시간 안에 처음 쉬는 차에서 여유 6A가 10초 이어짐 → 저절로 6A로 충전을 잇는다 (`CarA`=Request, `StopBtnA`=거짓, `StartBtnA`=거짓, `HomeLimit`=500, `pre(RelayA)`=거짓, `pre(PausedA)`=참, `HomeLoad`=440, `pre(RoomTimeA)`=9900, `pre(LongRestA)`=거짓, `CarB`=NoCar, `SchedOnA`=거짓, `pre(UserA)`=7, `pre(LockA)`=참, `CardId`=0, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatLowA)`=거짓, `SolarOnA`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=참, `OfferA`=60, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S202 | 커넥터 A에 카드가 인증되어 잠겨 있는 때: 커넥터 A의 예약이 꺼져 있을 때: 1시간 안에 세 번째로 쉬는 차에서 여유 6A가 10초 넘게 이어졌지만 쉬기 시작한 지 4분 → 아직 잇지 않는다 (`CarA`=Request, `StopBtnA`=거짓, `StartBtnA`=거짓, `HomeLimit`=500, `pre(RelayA)`=거짓, `pre(PausedA)`=참, `HomeLoad`=440, `pre(RoomTimeA)`=10000, `pre(LongRestA)`=참, `pre(PauseAgeA)`=240000, `SchedOnA`=거짓, `pre(UserA)`=7, `pre(LockA)`=참, `CardId`=0, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S203 | 커넥터 A의 태양광 모드가 꺼져 있을 때: 커넥터 A에 고장이 없고 뜨겁지도 않을 때: 커넥터 A에 카드가 인증되어 잠겨 있는 때: 커넥터 A의 예약이 꺼져 있을 때: 커넥터 B에 차가 없을 때, 집 한도 50A, 10A로 충전 중에 다른 전기 제품이 줄어 여유가 32A가 됨 → 바로 32A로 올리지 않고 10.1A로 올리고, 0.1초마다 0.1A씩 더 올린다 (`CarA`=Request, `StopBtnA`=거짓, `CableA`=320, `HomeLimit`=500, `HomeLoad`=100, `MeasA`=100, `pre(OfferA)`=100, `pre(RelayA)`=참, `CarB`=NoCar, `SchedOnA`=거짓, `pre(UserA)`=7, `pre(LockA)`=참, `CardId`=0, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatLowA)`=거짓, `SolarOnA`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=참, `OfferA`=101, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S204 | 커넥터 A에 카드가 인증되어 잠겨 있는 때: 커넥터 A의 예약이 꺼져 있을 때: 충전 중에 집 전류 센서가 이상한 값을 낸 지 60초가 넘음 → 끊고 쉬며 "기다리는 중"을 표시한다 (`CarA`=Request, `StopBtnA`=거짓, `HomeLoad`=-1, `MeasA`=60, `pre(OfferA)`=60, `pre(RelayA)`=참, `pre(BadTime)`=60000, `SchedOnA`=거짓, `pre(UserA)`=7, `pre(LockA)`=참, `CardId`=0, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting, `PausedA`=참 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S205 | 커넥터 A의 태양광 모드가 꺼져 있을 때: 커넥터 A에 카드가 인증되어 있고 아직 잠기지 않은 때: 커넥터 A의 예약이 꺼져 있을 때: 여유가 없어 아직 한 번도 충전하지 못하고 기다리던 차가 준비 안 됨으로 바뀜, 버튼은 누르지 않음 → 끝내지 않고 "기다리는 중"을 표시하며 요청을 기억한다 (`CarA`=NotReady, `StopBtnA`=거짓, `StartBtnA`=거짓, `pre(RelayA)`=거짓, `pre(PausedA)`=참, `pre(BeenOnA)`=거짓, `pre(LampA)`=Waiting, `SchedOnA`=거짓, `pre(UserA)`=7, `pre(LockA)`=거짓, `CardId`=0, `SolarOnA`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting, `PausedA`=참 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S206 | 커넥터 A에 고장이 없고 뜨겁지도 않을 때: 커넥터 A에 카드가 인증되어 잠겨 있는 때: 충전하다가 쉬는 중에 여유가 막 6A가 된 때 누군가 시작을 새로 누름 → 요청을 취소하고, 아직 잠겨 있으므로 "기다리는 중"을 표시한다. 여유가 돌아와도 저절로 시작하지 않는다 (`CarA`=Request, `StopBtnA`=거짓, `StartBtnA`=참, `HomeLimit`=500, `pre(RelayA)`=거짓, `pre(PausedA)`=참, `HomeLoad`=440, `pre(RoomTimeA)`=0, `pre(StartHeldA)`=거짓, `pre(BeenOnA)`=참, `SchedOnA`=거짓, `pre(UserA)`=7, `pre(LockA)`=참, `CardId`=0, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatLowA)`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting, `PausedA`=거짓, `HoldLiveA`=거짓, `LockA`=참 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S207 | 커넥터 A의 태양광 모드가 꺼져 있을 때: 커넥터 A에 카드가 인증되어 있고 아직 잠기지 않은 때: 커넥터 A의 예약이 꺼져 있을 때: 커넥터 B에 차가 없을 때, 집 한도 50A, 아직 한 번도 충전하지 못하고 기다리는 중에 여유가 막 6A가 된 때 시작을 다시 누름 → 취소하지 않고 "기다리는 중"을 표시하며 10초를 센다 (`CarA`=Request, `StopBtnA`=거짓, `StartBtnA`=참, `HomeLimit`=500, `pre(RelayA)`=거짓, `pre(PausedA)`=참, `HomeLoad`=440, `pre(RoomTimeA)`=0, `pre(StartHeldA)`=거짓, `pre(BeenOnA)`=거짓, `CarB`=NoCar, `SchedOnA`=거짓, `pre(UserA)`=7, `pre(LockA)`=거짓, `CardId`=0, `SolarOnA`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting, `PausedA`=참, `RoomTimeA`=100 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S208 | 커넥터 A의 태양광 모드가 꺼져 있을 때: 커넥터 A에 고장이 없고 뜨겁지도 않을 때: 커넥터 A에 카드가 인증되어 잠겨 있는 때: 커넥터 A의 예약이 꺼져 있을 때: 직전에 차례를 기다리던 것이 아닐 때, 커넥터 B에 차가 없을 때, 집 한도 50A, 충전하다가 쉬는 중에 시작을 눌러 취소한 뒤 떼었다가 다시 누름, 여유는 6A → 기다리지 않고 바로 6A로 충전한다 (`CarA`=Request, `StopBtnA`=거짓, `StartBtnA`=참, `HomeLimit`=500, `HomeLoad`=440, `pre(RelayA)`=거짓, `pre(PausedA)`=거짓, `pre(StartHeldA)`=거짓, `CarB`=NoCar, `pre(JoinLeftA)`=0, `SchedOnA`=거짓, `pre(UserA)`=7, `pre(LockA)`=참, `CardId`=0, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatLowA)`=거짓, `SolarOnA`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=참, `OfferA`=60, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S301 | 두 커넥터에 우선이 걸려 있지 않고 우선 버튼도 누르지 않을 때: 두 커넥터의 태양광 모드가 꺼져 있을 때: 두 커넥터에 고장이 없고 뜨겁지도 않을 때: 커넥터 A에 카드가 인증되어 잠겨 있는, 커넥터 B에 카드가 인증되어 잠겨 있는 때: 커넥터 A의 예약이 꺼져 있을 때, 커넥터 B의 예약이 꺼져 있을 때: 집 한도 50A, A와 B가 6A씩 충전 중에 다른 전기 제품이 38.1A로 늘어 11.9A가 남음 → 둘 다 5.9A로 계속 충전한다 (`StopBtnA`=거짓, `StopBtnB`=거짓, `CarA`=Request, `CarB`=Request, `HomeLimit`=500, `HomeLoad`=381, `MeasA`=60, `MeasB`=60, `pre(RelayA)`=참, `pre(RelayB)`=참, `pre(OfferA)`=60, `pre(OfferB)`=60, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(UserA)`=7, `pre(LockA)`=참, `CardId`=0, `pre(UserB)`=8, `pre(LockB)`=참, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatLowA)`=거짓, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatLowB)`=거짓, `SolarOnA`=거짓, `SolarOnB`=거짓, `pre(PrioA)`=거짓, `PrioBtnA`=거짓, `pre(PrioB)`=거짓, `PrioBtnB`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=참, `RelayB`=참, `OfferA`=59, `OfferB`=59, `LampA`=Charging, `LampB`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S302 | 두 커넥터에 우선이 걸려 있지 않고 우선 버튼도 누르지 않을 때: 두 커넥터의 태양광 모드가 꺼져 있을 때: 두 커넥터에 고장이 없고 뜨겁지도 않을 때: 커넥터 A에 카드가 인증되어 잠겨 있는, B에 쓸 등록된 카드를 대어 둔 때: 커넥터 A의 예약이 꺼져 있을 때, 커넥터 B의 예약이 꺼져 있을 때, 커넥터 A의 차가 다 찼던 적이 없을 때, 커넥터 B의 차가 다 찼던 적이 없을 때: 집 한도 50A, 남는 전류 10A로 A만 10A로 충전 중에 B에서 시작을 누름 → 그 순간 A를 5A로 낮추고, B는 1초 뒤에 붙이려고 "기다리는 중"을 표시한다 (`StopBtnA`=거짓, `StopBtnB`=거짓, `CarA`=Request, `CarB`=Request, `HomeLimit`=500, `HomeLoad`=400, `MeasA`=100, `StartBtnB`=참, `pre(RelayA)`=참, `pre(OfferA)`=100, `pre(RelayB)`=거짓, `pre(PausedB)`=거짓, `pre(StartHeldB)`=거짓, `pre(JoinLeftB)`=0, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(BeenFullB)`=거짓, `pre(RefillLeftB)`=0, `pre(UserA)`=7, `pre(LockA)`=참, `CardId`=0, `pre(UserB)`=0, `pre(OwnerB)`=0, `pre(LockB)`=거짓, `pre(CardWait)`=8, `pre(CardAge)`=1000, `pre(PendingB)`=거짓, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatLowA)`=거짓, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatLowB)`=거짓, `SolarOnA`=거짓, `SolarOnB`=거짓, `pre(PrioA)`=거짓, `PrioBtnA`=거짓, `pre(PrioB)`=거짓, `PrioBtnB`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=참, `RelayB`=거짓, `OfferA`=50, `OfferB`=0, `LampA`=Charging, `LampB`=Waiting, `JoinLeftB`=1000 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S303 | 두 커넥터에 우선이 걸려 있지 않고 우선 버튼도 누르지 않을 때: 두 커넥터의 태양광 모드가 꺼져 있을 때: 두 커넥터에 고장이 없고 뜨겁지도 않을 때: 커넥터 A에 카드가 인증되어 잠겨 있는, B에 쓸 등록된 카드를 대어 둔 때: 커넥터 A의 예약이 꺼져 있을 때, 커넥터 B의 예약이 꺼져 있을 때, 커넥터 A의 차가 다 찼던 적이 없을 때, 커넥터 B의 차가 다 찼던 적이 없을 때: 집 한도 50A, 다른 전기 제품 10A, A가 32A로 충전 중에 32A 케이블을 꽂은 B에서 시작을 누름 → 그 순간 A를 20A로 낮추고, B는 1초 뒤에 붙이려고 "기다리는 중"을 표시한다 (`StopBtnA`=거짓, `StopBtnB`=거짓, `CarA`=Request, `CarB`=Request, `HomeLimit`=500, `HomeLoad`=100, `CableA`=320, `CableB`=320, `MeasA`=320, `StartBtnB`=참, `pre(RelayA)`=참, `pre(OfferA)`=320, `pre(OverTimeA)`=0, `pre(RelayB)`=거짓, `pre(PausedB)`=거짓, `pre(StartHeldB)`=거짓, `pre(JoinLeftB)`=0, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(BeenFullB)`=거짓, `pre(RefillLeftB)`=0, `pre(UserA)`=7, `pre(LockA)`=참, `CardId`=0, `pre(UserB)`=0, `pre(OwnerB)`=0, `pre(LockB)`=거짓, `pre(CardWait)`=8, `pre(CardAge)`=1000, `pre(PendingB)`=거짓, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatLowA)`=거짓, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatLowB)`=거짓, `SolarOnA`=거짓, `SolarOnB`=거짓, `pre(PrioA)`=거짓, `PrioBtnA`=거짓, `pre(PrioB)`=거짓, `PrioBtnB`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=참, `RelayB`=거짓, `OfferA`=200, `OfferB`=0, `LampA`=Charging, `LampB`=Waiting, `JoinLeftB`=1000 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S305 | 두 커넥터의 태양광 모드가 꺼져 있을 때: 두 커넥터에 고장이 없고 뜨겁지도 않을 때: 커넥터 A에 카드가 인증되어 잠겨 있는, 커넥터 B에 카드가 인증되어 잠겨 있는 때: 커넥터 A의 예약이 꺼져 있을 때, 커넥터 B의 예약이 꺼져 있을 때: 집 한도 50A, 다른 전기 제품 10A, 두 대가 함께 쉬던 중 여유가 막 10초 이어졌고, A만 1시간 안에 세 번째 쉬는 것이라 5분 중 4분이 지남, 버튼은 누르지 않음 → B는 바로 32A로 충전하고 A만 "기다리는 중"이다 (`StopBtnA`=거짓, `StopBtnB`=거짓, `CarA`=Request, `CarB`=Request, `HomeLimit`=500, `HomeLoad`=100, `StartBtnA`=거짓, `StartBtnB`=거짓, `pre(RelayA)`=거짓, `pre(RelayB)`=거짓, `pre(PausedA)`=참, `pre(PausedB)`=참, `pre(RoomTimeA)`=9900, `pre(RoomTimeB)`=9900, `pre(LongRestA)`=참, `pre(PauseAgeA)`=240000, `pre(LongRestB)`=거짓, `CableB`=320, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(UserA)`=7, `pre(LockA)`=참, `CardId`=0, `pre(UserB)`=8, `pre(LockB)`=참, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatLowA)`=거짓, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatLowB)`=거짓, `SolarOnA`=거짓, `SolarOnB`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=거짓, `RelayB`=참, `OfferA`=0, `OfferB`=320, `LampA`=Waiting, `LampB`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S306 | 두 커넥터의 태양광 모드가 꺼져 있을 때: 두 커넥터에 고장이 없고 뜨겁지도 않을 때: 커넥터 A에 카드가 인증되어 잠겨 있는, B에 쓸 등록된 카드를 대어 둔 때: 커넥터 A의 예약이 꺼져 있을 때, 커넥터 B의 예약이 꺼져 있을 때: 집 한도 50A, 다른 전기 제품 10A, A가 5분 쉬기 중 1분이 지났을 때 B에서 처음 시작을 누름 → B는 바로 32A로 충전하고 A만 "기다리는 중"이다 (`StopBtnA`=거짓, `StopBtnB`=거짓, `CarA`=Request, `CarB`=Request, `HomeLimit`=500, `HomeLoad`=100, `StartBtnA`=거짓, `StartBtnB`=참, `pre(RelayA)`=거짓, `pre(RelayB)`=거짓, `pre(PausedA)`=참, `pre(PausedB)`=거짓, `pre(StartHeldB)`=거짓, `pre(LongRestA)`=참, `pre(PauseAgeA)`=60000, `pre(JoinLeftB)`=0, `CableB`=320, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(UserA)`=7, `pre(LockA)`=참, `CardId`=0, `pre(UserB)`=0, `pre(OwnerB)`=0, `pre(LockB)`=거짓, `pre(CardWait)`=8, `pre(CardAge)`=1000, `pre(PendingB)`=거짓, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatLowA)`=거짓, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatLowB)`=거짓, `SolarOnA`=거짓, `SolarOnB`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=거짓, `RelayB`=참, `OfferA`=0, `OfferB`=320, `LampA`=Waiting, `LampB`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S307 | 두 커넥터에 우선이 걸려 있지 않고 우선 버튼도 누르지 않을 때: 두 커넥터의 태양광 모드가 꺼져 있을 때: 두 커넥터에 고장이 없고 뜨겁지도 않을 때: 커넥터 A에 카드가 인증되어 잠겨 있는, 커넥터 B에 카드가 인증되어 잠겨 있는 때: 커넥터 A의 예약이 꺼져 있을 때, 커넥터 B의 예약이 꺼져 있을 때: 집 한도 50A, 다른 전기 제품 10A, 32A 케이블 두 개로 20A씩 충전 중에 거의 다 찬 A가 3A만 씀 → 남는 전류를 B에 더 주지 않고 둘 다 20A 그대로이다 (`StopBtnA`=거짓, `StopBtnB`=거짓, `CarA`=Request, `CarB`=Request, `HomeLimit`=500, `HomeLoad`=100, `CableA`=320, `CableB`=320, `MeasA`=30, `MeasB`=200, `pre(RelayA)`=참, `pre(RelayB)`=참, `pre(OfferA)`=200, `pre(OfferB)`=200, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(UserA)`=7, `pre(LockA)`=참, `CardId`=0, `pre(UserB)`=8, `pre(LockB)`=참, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatLowA)`=거짓, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatLowB)`=거짓, `SolarOnA`=거짓, `SolarOnB`=거짓, `pre(PrioA)`=거짓, `PrioBtnA`=거짓, `pre(PrioB)`=거짓, `PrioBtnB`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=참, `RelayB`=참, `OfferA`=200, `OfferB`=200, `LampA`=Charging, `LampB`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S308 | 두 커넥터에 우선이 걸려 있지 않고 우선 버튼도 누르지 않을 때: 두 커넥터의 태양광 모드가 꺼져 있을 때: 두 커넥터에 고장이 없고 뜨겁지도 않을 때: 커넥터 A에 카드가 인증되어 잠겨 있는, 커넥터 B에 카드가 인증되어 잠겨 있는 때: 커넥터 A의 예약이 꺼져 있을 때, 커넥터 B의 예약이 꺼져 있을 때: 집 한도 50A, 다른 전기 제품 10A, 20A씩 충전 중에 두 차가 21A씩 씀(합계 52A) → 끊지 않고 둘 다 계속 충전한다 (`StopBtnA`=거짓, `StopBtnB`=거짓, `CarA`=Request, `CarB`=Request, `HomeLimit`=500, `HomeLoad`=100, `CableA`=320, `CableB`=320, `MeasA`=210, `MeasB`=210, `pre(RelayA)`=참, `pre(RelayB)`=참, `pre(OfferA)`=200, `pre(OfferB)`=200, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(UserA)`=7, `pre(LockA)`=참, `CardId`=0, `pre(UserB)`=8, `pre(LockB)`=참, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatLowA)`=거짓, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatLowB)`=거짓, `SolarOnA`=거짓, `SolarOnB`=거짓, `pre(PrioA)`=거짓, `PrioBtnA`=거짓, `pre(PrioB)`=거짓, `PrioBtnB`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=참, `RelayB`=참, `OfferA`=200, `OfferB`=200, `LampA`=Charging, `LampB`=Charging, `OverTimeA`=0, `OverTimeB`=0 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S309 | 두 커넥터에 우선이 걸려 있지 않고 우선 버튼도 누르지 않을 때: 두 커넥터의 태양광 모드가 꺼져 있을 때: 두 커넥터에 고장이 없고 뜨겁지도 않을 때: 커넥터 A에 카드가 인증되어 잠겨 있는, 커넥터 B에 카드가 인증되어 잠겨 있는 때: 커넥터 A의 예약이 꺼져 있을 때, 커넥터 B의 예약이 꺼져 있을 때: 집 한도 50A, 남는 전류 10A로 두 대가 5A씩 충전 중 → 쉬지 않고 둘 다 5A로 계속 충전한다 (`StopBtnA`=거짓, `StopBtnB`=거짓, `CarA`=Request, `CarB`=Request, `HomeLimit`=500, `HomeLoad`=400, `MeasA`=50, `MeasB`=50, `pre(RelayA)`=참, `pre(RelayB)`=참, `pre(OfferA)`=50, `pre(OfferB)`=50, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(UserA)`=7, `pre(LockA)`=참, `CardId`=0, `pre(UserB)`=8, `pre(LockB)`=참, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatLowA)`=거짓, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatLowB)`=거짓, `SolarOnA`=거짓, `SolarOnB`=거짓, `pre(PrioA)`=거짓, `PrioBtnA`=거짓, `pre(PrioB)`=거짓, `PrioBtnB`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=참, `RelayB`=참, `OfferA`=50, `OfferB`=50, `LampA`=Charging, `LampB`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S310 | 두 커넥터에 우선이 걸려 있지 않고 우선 버튼도 누르지 않을 때: 두 커넥터의 태양광 모드가 꺼져 있을 때: 두 커넥터에 고장이 없고 뜨겁지도 않을 때: 커넥터 A에 카드가 인증되어 잠겨 있는, 커넥터 B에 카드가 인증되어 잠겨 있는 때: 커넥터 A의 예약이 꺼져 있을 때, 커넥터 B의 예약이 꺼져 있을 때, 커넥터 A의 차가 다 찼던 적이 없을 때, 커넥터 B의 차가 다 찼던 적이 없을 때: 남는 전류 10A로 A만 충전 중에, 쉬다가 준비 안 됨이 되었던 B의 차가 버튼 없이 다시 충전을 요구하고 6A 이상이 10초 이어진 상태임 → A를 멈추지 않고 5A로 낮추고, B는 1초 뒤에 붙이려고 "기다리는 중"을 표시한다 (`StopBtnA`=거짓, `StopBtnB`=거짓, `CarA`=Request, `CarB`=Request, `HomeLimit`=500, `HomeLoad`=400, `MeasA`=100, `StartBtnB`=거짓, `pre(RelayA)`=참, `pre(OfferA)`=100, `pre(RelayB)`=거짓, `pre(PausedB)`=참, `pre(RoomTimeB)`=10000, `pre(LongRestB)`=거짓, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(BeenFullB)`=거짓, `pre(RefillLeftB)`=0, `pre(UserA)`=7, `pre(LockA)`=참, `CardId`=0, `pre(UserB)`=8, `pre(LockB)`=참, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatLowA)`=거짓, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatLowB)`=거짓, `SolarOnA`=거짓, `SolarOnB`=거짓, `pre(PrioA)`=거짓, `PrioBtnA`=거짓, `pre(PrioB)`=거짓, `PrioBtnB`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=참, `RelayB`=거짓, `OfferA`=50, `OfferB`=0, `LampA`=Charging, `LampB`=Waiting, `JoinLeftB`=1000 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S315 | 두 커넥터에 우선이 걸려 있지 않고 우선 버튼도 누르지 않을 때: 두 커넥터의 태양광 모드가 꺼져 있을 때: 두 커넥터에 고장이 없고 뜨겁지도 않을 때: 커넥터 A에 카드가 인증되어 잠겨 있는, 커넥터 B에 카드가 인증되어 잠겨 있는 때: 커넥터 A의 예약이 꺼져 있을 때, 커넥터 B의 예약이 꺼져 있을 때, 커넥터 A의 차가 다 찼던 적이 없을 때, 커넥터 B의 차가 다 찼던 적이 없을 때: 집 한도 50A, 다른 전기 제품 10A, 함께 쉬던 두 대의 여유 40A가 막 10초 이어짐 → A만 먼저 32A로 붙이고, B는 10초를 더 "기다리는 중"이다 (`StopBtnA`=거짓, `StopBtnB`=거짓, `CarA`=Request, `CarB`=Request, `HomeLimit`=500, `StartBtnA`=거짓, `StartBtnB`=거짓, `HomeLoad`=100, `CableA`=320, `CableB`=320, `pre(RelayA)`=거짓, `pre(RelayB)`=거짓, `pre(PausedA)`=참, `pre(PausedB)`=참, `pre(RoomTimeA)`=9900, `pre(RoomTimeB)`=9900, `pre(LongRestA)`=거짓, `pre(LongRestB)`=거짓, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(BeenFullB)`=거짓, `pre(RefillLeftB)`=0, `pre(UserA)`=7, `pre(LockA)`=참, `CardId`=0, `pre(UserB)`=8, `pre(LockB)`=참, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatLowA)`=거짓, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatLowB)`=거짓, `SolarOnA`=거짓, `SolarOnB`=거짓, `pre(PrioA)`=거짓, `PrioBtnA`=거짓, `pre(PrioB)`=거짓, `PrioBtnB`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=참, `RelayB`=거짓, `OfferA`=320, `OfferB`=0, `LampA`=Charging, `LampB`=Waiting, `JoinLeftB`=10000 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S316 | 두 커넥터에 우선이 걸려 있지 않고 우선 버튼도 누르지 않을 때: 두 커넥터의 태양광 모드가 꺼져 있을 때: 두 커넥터에 고장이 없고 뜨겁지도 않을 때: 커넥터 A에 카드가 인증되어 잠겨 있는, 커넥터 B에 카드가 인증되어 있고 아직 잠기지 않은 때: 커넥터 A의 예약이 꺼져 있을 때, 커넥터 B의 예약이 꺼져 있을 때: 위에서 A를 붙인 지 9초가 됨 → B를 붙이기 1초 전이므로 A를 32A에서 20A로 낮춘다 (`StopBtnA`=거짓, `StopBtnB`=거짓, `CarA`=Request, `CarB`=Request, `HomeLimit`=500, `StartBtnA`=거짓, `StartBtnB`=거짓, `HomeLoad`=100, `CableA`=320, `CableB`=320, `MeasA`=320, `pre(RelayA)`=참, `pre(OfferA)`=320, `pre(OverTimeA)`=0, `pre(RelayB)`=거짓, `pre(PausedB)`=거짓, `pre(JoinLeftB)`=1100, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(UserA)`=7, `pre(LockA)`=참, `CardId`=0, `pre(UserB)`=8, `pre(LockB)`=거짓, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatLowA)`=거짓, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatLowB)`=거짓, `SolarOnA`=거짓, `SolarOnB`=거짓, `pre(PrioA)`=거짓, `PrioBtnA`=거짓, `pre(PrioB)`=거짓, `PrioBtnB`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=참, `RelayB`=거짓, `OfferA`=200, `OfferB`=0, `LampA`=Charging, `LampB`=Waiting, `JoinLeftB`=1000 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S317 | 두 커넥터에 우선이 걸려 있지 않고 우선 버튼도 누르지 않을 때: 두 커넥터의 태양광 모드가 꺼져 있을 때: 두 커넥터에 고장이 없고 뜨겁지도 않을 때: 커넥터 A에 카드가 인증되어 잠겨 있는, 커넥터 B에 카드가 인증되어 잠겨 있는 때: 커넥터 A의 예약이 꺼져 있을 때, 커넥터 B의 예약이 꺼져 있을 때, 커넥터 A의 차가 다 찼던 적이 없을 때, 커넥터 B의 차가 다 찼던 적이 없을 때: 집 한도 50A, 다른 전기 제품 40A, 함께 쉬던 두 대의 여유 10A가 막 10초 이어짐 → 10초 간격을 두지 않고 둘 다 바로 5A로 충전한다 (`StopBtnA`=거짓, `StopBtnB`=거짓, `CarA`=Request, `CarB`=Request, `HomeLimit`=500, `StartBtnA`=거짓, `StartBtnB`=거짓, `HomeLoad`=400, `pre(RelayA)`=거짓, `pre(RelayB)`=거짓, `pre(PausedA)`=참, `pre(PausedB)`=참, `pre(RoomTimeA)`=9900, `pre(RoomTimeB)`=9900, `pre(LongRestA)`=거짓, `pre(LongRestB)`=거짓, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(BeenFullB)`=거짓, `pre(RefillLeftB)`=0, `pre(UserA)`=7, `pre(LockA)`=참, `CardId`=0, `pre(UserB)`=8, `pre(LockB)`=참, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatLowA)`=거짓, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatLowB)`=거짓, `SolarOnA`=거짓, `SolarOnB`=거짓, `pre(PrioA)`=거짓, `PrioBtnA`=거짓, `pre(PrioB)`=거짓, `PrioBtnB`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=참, `RelayB`=참, `OfferA`=50, `OfferB`=50, `LampA`=Charging, `LampB`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S318 | 두 커넥터의 태양광 모드가 꺼져 있을 때: 두 커넥터에 고장이 없고 뜨겁지도 않을 때: 커넥터 A에 카드가 인증되어 잠겨 있는, 커넥터 B에 카드가 인증되어 잠겨 있는 때: 남는 전류 10A로 A와 B가 5A씩 충전 중에 B에 인증된 카드를 댐 → B는 끊기고 풀리며, A는 5A에서 1초에 1A씩 10A까지 오른다 (`StopBtnA`=거짓, `StopBtnB`=거짓, `CarA`=Request, `CarB`=Request, `HomeLimit`=500, `HomeLoad`=400, `StartBtnB`=거짓, `CableA`=320, `MeasA`=50, `pre(RelayA)`=참, `pre(RelayB)`=참, `pre(OfferA)`=50, `pre(OfferB)`=50, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(UserA)`=7, `pre(LockA)`=참, `CardId`=8, `pre(UserB)`=8, `pre(LockB)`=참, `pre(CardHeld)`=0, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatLowA)`=거짓, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatLowB)`=거짓, `SolarOnA`=거짓, `SolarOnB`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=참, `OfferA`=51, `LampA`=Charging, `RelayB`=거짓, `OfferB`=0, `LampB`=Plugged, `LockB`=거짓 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S319 | 두 커넥터의 태양광 모드가 꺼져 있을 때: 두 커넥터에 고장이 없고 뜨겁지도 않을 때: 커넥터 A에 카드가 인증되어 잠겨 있는, 커넥터 B에 카드가 인증되어 잠겨 있는 때: 커넥터 A의 예약이 꺼져 있을 때, 커넥터 B의 예약이 꺼져 있을 때: 남는 전류 10A로 5A씩 충전 중에 집 사용이 줄어 40A가 남음, 두 케이블은 32A → 둘 다 5A에서 1초에 1A씩 20A까지 함께 오른다 (`StopBtnA`=거짓, `StopBtnB`=거짓, `CarA`=Request, `CarB`=Request, `HomeLimit`=500, `HomeLoad`=100, `CableA`=320, `CableB`=320, `MeasA`=50, `MeasB`=50, `pre(RelayA)`=참, `pre(RelayB)`=참, `pre(OfferA)`=50, `pre(OfferB)`=50, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(UserA)`=7, `pre(LockA)`=참, `CardId`=0, `pre(UserB)`=8, `pre(LockB)`=참, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatLowA)`=거짓, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatLowB)`=거짓, `SolarOnA`=거짓, `SolarOnB`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=참, `RelayB`=참, `OfferA`=51, `OfferB`=51, `LampA`=Charging, `LampB`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S320 | 두 커넥터에 우선이 걸려 있지 않고 우선 버튼도 누르지 않을 때: 두 커넥터의 태양광 모드가 꺼져 있을 때: 두 커넥터에 고장이 없고 뜨겁지도 않을 때: 커넥터 A에 카드가 인증되어 잠겨 있는, 커넥터 B에 카드가 인증되어 있고 아직 잠기지 않은 때: 커넥터 A의 예약이 꺼져 있을 때, 커넥터 B의 예약이 꺼져 있을 때: A를 32A에서 20A로 낮춘 지 1초가 되었는데 A의 차가 아직 32A를 씀, 집 한도 50A, 다른 전기 제품 10A → B를 미루지 않고 20A로 붙인다. A의 차가 줄일 때까지 몇 초는 한도를 넘을 수 있다 (`StopBtnA`=거짓, `StopBtnB`=거짓, `CarA`=Request, `CarB`=Request, `HomeLimit`=500, `HomeLoad`=100, `CableA`=320, `CableB`=320, `MeasA`=320, `pre(RelayA)`=참, `pre(OfferA)`=200, `pre(OverTimeA)`=900, `pre(RelayB)`=거짓, `pre(PausedB)`=거짓, `pre(JoinLeftB)`=100, `pre(BeenOnB)`=거짓, `pre(LowerAgeA)`=900, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(UserA)`=7, `pre(LockA)`=참, `CardId`=0, `pre(UserB)`=8, `pre(LockB)`=거짓, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatLowA)`=거짓, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatLowB)`=거짓, `SolarOnA`=거짓, `SolarOnB`=거짓, `pre(PrioA)`=거짓, `PrioBtnA`=거짓, `pre(PrioB)`=거짓, `PrioBtnB`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=참, `RelayB`=참, `OfferA`=200, `OfferB`=200, `LampA`=Charging, `LampB`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S321 | 두 커넥터에 고장이 없고 뜨겁지도 않을 때: 커넥터 A에 카드가 인증되어 잠겨 있는 때: 커넥터 A의 예약이 꺼져 있을 때: 남는 전류 10A로 5A씩 충전 중에 A의 차가 너무 적은 전류를 견디지 못하고 준비 안 됨으로 바뀜 → A의 충전을 끝내고, 아직 잠겨 있으므로 "기다리는 중"을 표시한다. 여유가 늘어도 시작을 새로 눌러야 한다 (`CarA`=NotReady, `StopBtnA`=거짓, `StartBtnA`=거짓, `HomeLimit`=500, `HomeLoad`=400, `pre(RelayA)`=참, `pre(RelayB)`=참, `pre(OfferA)`=50, `pre(OfferB)`=50, `SchedOnA`=거짓, `pre(UserA)`=7, `pre(LockA)`=참, `CardId`=0, `pre(SchedHoldA)`=거짓, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatLowA)`=거짓, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatLowB)`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting, `PausedA`=거짓, `PendingA`=거짓 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S322 | 두 커넥터에 고장이 없고 뜨겁지도 않을 때: 커넥터 B에 카드가 인증되어 잠겨 있는 때: 커넥터 A의 예약이 꺼져 있을 때, 커넥터 B의 예약이 꺼져 있을 때: 함께 쉬던 두 대가 이어 갈 때 B가 10초 차례를 기다리는 중에 B의 시작을 다시 누름 → B의 요청이 취소된다. 아직 잠겨 있으므로 표시는 "기다리는 중"이다 (`CarB`=Request, `StopBtnB`=거짓, `StartBtnB`=참, `pre(RelayB)`=거짓, `pre(PausedB)`=거짓, `pre(JoinLeftB)`=5000, `pre(BeenOnB)`=참, `pre(StartHeldB)`=거짓, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(UserB)`=8, `pre(LockB)`=참, `CardId`=0, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatLowA)`=거짓, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatLowB)`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayB`=거짓, `OfferB`=0, `LampB`=Waiting, `JoinLeftB`=0 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S324 | 두 커넥터에 우선이 걸려 있지 않고 우선 버튼도 누르지 않을 때: 두 커넥터의 태양광 모드가 꺼져 있을 때: 두 커넥터에 고장이 없고 뜨겁지도 않을 때: 커넥터 A에 카드가 인증되어 잠겨 있는, 커넥터 B에 카드가 인증되어 잠겨 있는 때: 커넥터 A의 예약이 꺼져 있을 때, 커넥터 B의 예약이 꺼져 있을 때: 남는 전류 10A로 5A씩 충전 중인데 두 차가 실제로는 전기를 쓰지 않음 → 둘 다 "충전 중"을 표시하고 5A씩 그대로 허용한다 (`StopBtnA`=거짓, `StopBtnB`=거짓, `CarA`=Request, `CarB`=Request, `HomeLimit`=500, `HomeLoad`=400, `MeasA`=0, `MeasB`=0, `pre(RelayA)`=참, `pre(RelayB)`=참, `pre(OfferA)`=50, `pre(OfferB)`=50, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(UserA)`=7, `pre(LockA)`=참, `CardId`=0, `pre(UserB)`=8, `pre(LockB)`=참, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatLowA)`=거짓, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatLowB)`=거짓, `SolarOnA`=거짓, `SolarOnB`=거짓, `pre(PrioA)`=거짓, `PrioBtnA`=거짓, `pre(PrioB)`=거짓, `PrioBtnB`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=참, `RelayB`=참, `OfferA`=50, `OfferB`=50, `LampA`=Charging, `LampB`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S323 | 두 커넥터에 우선이 걸려 있지 않고 우선 버튼도 누르지 않을 때: 두 커넥터에 고장이 없고 뜨겁지도 않을 때: 커넥터 A에 카드가 인증되어 잠겨 있는, 커넥터 B에 카드가 인증되어 잠겨 있는 때: 커넥터 A의 예약이 꺼져 있을 때, 커넥터 B의 예약이 꺼져 있을 때: 집 한도 50A, 남는 전류 8A로 4A씩 허용한 두 차가 전류를 낮춘 지 5초가 넘었는데 6A씩 쓰기 시작함(합계 54A) → 5초를 기다리지 않고 둘 다 바로 끊고, 아직 잠겨 있으므로 "기다리는 중"을 표시한다 (`StopBtnA`=거짓, `StopBtnB`=거짓, `CarA`=Request, `CarB`=Request, `HomeLimit`=500, `StartBtnA`=거짓, `StartBtnB`=거짓, `HomeLoad`=420, `MeasA`=60, `MeasB`=60, `pre(RelayA)`=참, `pre(RelayB)`=참, `pre(OfferA)`=40, `pre(OfferB)`=40, `pre(OverTimeA)`=0, `pre(OverTimeB)`=0, `pre(LowerAgeA)`=5100, `pre(LowerAgeB)`=5100, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(UserA)`=7, `pre(LockA)`=참, `CardId`=0, `pre(UserB)`=8, `pre(LockB)`=참, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatLowA)`=거짓, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatLowB)`=거짓, `pre(PrioA)`=거짓, `PrioBtnA`=거짓, `pre(PrioB)`=거짓, `PrioBtnB`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=거짓, `RelayB`=거짓, `OfferA`=0, `OfferB`=0, `LampA`=Waiting, `LampB`=Waiting | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S325 | 한쪽에만 걸렸던 우선이 풀린 지 1초가 지났을 때: 두 커넥터의 태양광 모드가 꺼져 있을 때: 두 커넥터에 고장이 없고 뜨겁지도 않을 때: 커넥터 A에 카드가 인증되어 잠겨 있는, B에 쓸 등록된 카드를 대어 둔 때: 커넥터 A의 예약이 꺼져 있을 때, 커넥터 B의 예약이 꺼져 있을 때, 커넥터 A의 차가 다 찼던 적이 없을 때, 커넥터 B의 차가 다 찼던 적이 없을 때: 집 한도 50A, 다른 전기 제품 10A, 집 사용이 잠깐 늘어 A를 15A로 낮춘 지 1초가 안 됐을 때 B에서 시작을 누름 → A의 전류가 몫보다 작아도 B를 바로 붙이지 않고 1초 뒤에 붙인다 (`StopBtnA`=거짓, `StopBtnB`=거짓, `CarA`=Request, `CarB`=Request, `HomeLimit`=500, `HomeLoad`=100, `CableA`=320, `CableB`=320, `MeasA`=320, `StartBtnB`=참, `pre(RelayA)`=참, `pre(OfferA)`=150, `pre(OverTimeA)`=800, `pre(LowerAgeA)`=800, `pre(RelayB)`=거짓, `pre(PausedB)`=거짓, `pre(JoinLeftB)`=0, `pre(StartHeldB)`=거짓, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(BeenFullB)`=거짓, `pre(RefillLeftB)`=0, `pre(UserA)`=7, `pre(LockA)`=참, `CardId`=0, `pre(UserB)`=0, `pre(OwnerB)`=0, `pre(LockB)`=거짓, `pre(CardWait)`=8, `pre(CardAge)`=1000, `pre(PendingB)`=거짓, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatLowA)`=거짓, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatLowB)`=거짓, `SolarOnA`=거짓, `SolarOnB`=거짓, `pre(EvenTime)`=1100, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=참, `RelayB`=거짓, `OfferA`=151, `OfferB`=0, `LampA`=Charging, `LampB`=Waiting, `JoinLeftB`=1000 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S311 | 커넥터 A의 태양광 모드가 꺼져 있을 때: 커넥터 A에 고장이 없고 뜨겁지도 않을 때: 커넥터 A에 카드가 인증되어 잠겨 있는 때: 커넥터 A의 예약이 꺼져 있을 때: 20A로 충전 중에 집 한도가 5A로 들어옴, 다른 전기 제품은 0A, B에는 차가 없음 → 한도를 20A로 보고 20A로 계속 충전한다 (`StopBtnA`=거짓, `CarA`=Request, `CarB`=NoCar, `CableA`=320, `HomeLoad`=0, `HomeLimit`=50, `MeasA`=200, `pre(RelayA)`=참, `pre(OfferA)`=200, `SchedOnA`=거짓, `pre(UserA)`=7, `pre(LockA)`=참, `CardId`=0, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatLowA)`=거짓, `SolarOnA`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=참, `OfferA`=200, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S312 | 커넥터 A의 태양광 모드가 꺼져 있을 때: 커넥터 A에 고장이 없고 뜨겁지도 않을 때: 커넥터 A에 카드가 인증되어 잠겨 있는 때: 커넥터 A의 예약이 꺼져 있을 때: 20A로 충전 중에 집 한도가 0으로 들어옴, 다른 전기 제품은 0A, B에는 차가 없음 → 한도를 20A로 보고 20A로 계속 충전한다 (`StopBtnA`=거짓, `CarA`=Request, `CarB`=NoCar, `CableA`=320, `HomeLoad`=0, `HomeLimit`=0, `MeasA`=200, `pre(RelayA)`=참, `pre(OfferA)`=200, `SchedOnA`=거짓, `pre(UserA)`=7, `pre(LockA)`=참, `CardId`=0, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatLowA)`=거짓, `SolarOnA`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=참, `OfferA`=200, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S313 | 커넥터 A의 태양광 모드가 꺼져 있을 때: 커넥터 A에 고장이 없고 뜨겁지도 않을 때: 커넥터 A에 카드가 인증되어 잠겨 있는 때: 커넥터 A의 예약이 꺼져 있을 때: 10A로 충전 중이고 집 한도가 딱 10.0A임, 다른 전기 제품은 0A, B에는 차가 없음 → 10A를 유지한다 (`StopBtnA`=거짓, `CarA`=Request, `CarB`=NoCar, `CableA`=320, `HomeLoad`=0, `HomeLimit`=100, `MeasA`=100, `pre(RelayA)`=참, `pre(OfferA)`=100, `SchedOnA`=거짓, `pre(UserA)`=7, `pre(LockA)`=참, `CardId`=0, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatLowA)`=거짓, `SolarOnA`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=참, `OfferA`=100, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S314 | 커넥터 A의 태양광 모드가 꺼져 있을 때: 커넥터 A에 고장이 없고 뜨겁지도 않을 때: 커넥터 A에 카드가 인증되어 잠겨 있는 때: 커넥터 A의 예약이 꺼져 있을 때: 10A로 충전 중에 집 한도가 9.9A로 들어옴, 다른 전기 제품은 0A, B에는 차가 없음 → 한도를 20A로 보고 0.1초마다 0.1A씩 20A까지 올린다 (`StopBtnA`=거짓, `CarA`=Request, `CarB`=NoCar, `CableA`=320, `HomeLoad`=0, `HomeLimit`=99, `MeasA`=100, `pre(RelayA)`=참, `pre(OfferA)`=100, `SchedOnA`=거짓, `pre(UserA)`=7, `pre(LockA)`=참, `CardId`=0, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatLowA)`=거짓, `SolarOnA`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=참, `OfferA`=101, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S304 | 두 커넥터에 우선이 걸려 있지 않고 우선 버튼도 누르지 않을 때: 두 커넥터의 태양광 모드가 꺼져 있을 때: 두 커넥터에 고장이 없고 뜨겁지도 않을 때: 커넥터 A에 카드가 인증되어 잠겨 있는, B에 쓸 등록된 카드를 대어 둔 때: 커넥터 A의 예약이 꺼져 있을 때, 커넥터 B의 예약이 꺼져 있을 때, 커넥터 A의 차가 다 찼던 적이 없을 때, 커넥터 B의 차가 다 찼던 적이 없을 때: 집 한도 50A, 다른 전기 제품 10A, A는 16A 케이블, B는 32A 케이블, A가 16A로 충전 중이고 5초 안에 전류를 낮춘 적이 없을 때 B에서 시작을 누름 → 40A가 남아도 둘 다 16A이다 (`StopBtnA`=거짓, `StopBtnB`=거짓, `CarA`=Request, `CarB`=Request, `HomeLimit`=500, `HomeLoad`=100, `CableA`=160, `CableB`=320, `MeasA`=160, `StartBtnB`=참, `pre(RelayA)`=참, `pre(OfferA)`=160, `pre(RelayB)`=거짓, `pre(PausedB)`=거짓, `pre(StartHeldB)`=거짓, `pre(JoinLeftB)`=0, `pre(LowerAgeA)`=5100, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(BeenFullB)`=거짓, `pre(RefillLeftB)`=0, `pre(UserA)`=7, `pre(LockA)`=참, `CardId`=0, `pre(UserB)`=0, `pre(OwnerB)`=0, `pre(LockB)`=거짓, `pre(CardWait)`=8, `pre(CardAge)`=1000, `pre(PendingB)`=거짓, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatLowA)`=거짓, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatLowB)`=거짓, `SolarOnA`=거짓, `SolarOnB`=거짓, `pre(PrioA)`=거짓, `PrioBtnA`=거짓, `pre(PrioB)`=거짓, `PrioBtnB`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=참, `RelayB`=참, `OfferA`=160, `OfferB`=160, `LampA`=Charging, `LampB`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S326 | 커넥터 A의 태양광 모드가 꺼져 있을 때: 커넥터 A에 고장이 없고 뜨겁지도 않을 때: 커넥터 A에 카드가 인증되어 잠겨 있는 때: 커넥터 A의 예약이 꺼져 있을 때: B에 차가 없음, 집 한도 50A, 다른 전기 제품 30A, 20A를 받은 지 5초가 넘은 A의 차가 21.1A를 쓰기 시작함(합계 51.1A) → 한 대뿐이므로 바로 끊지 않고 5초를 세기 시작한다 (`CarA`=Request, `CarB`=NoCar, `StopBtnA`=거짓, `StartBtnA`=거짓, `HomeLimit`=500, `HomeLoad`=300, `CableA`=320, `MeasA`=211, `pre(RelayA)`=참, `pre(OfferA)`=200, `pre(LowerAgeA)`=5100, `pre(OverTimeA)`=0, `pre(RelayB)`=거짓, `SchedOnA`=거짓, `pre(UserA)`=7, `pre(LockA)`=참, `CardId`=0, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatLowA)`=거짓, `SolarOnA`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=참, `OfferA`=200, `LampA`=Charging, `OverTimeA`=100 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S327 | 커넥터 A의 태양광 모드가 꺼져 있을 때: 커넥터 A에 고장이 없고 뜨겁지도 않을 때: 커넥터 A에 카드가 인증되어 잠겨 있는 때: 커넥터 A의 예약이 꺼져 있을 때: B에 차가 없음, 집 한도 50A, 다른 전기 제품 30A, 20A로 낮춘 지 3초 된 A의 차가 아직 25A를 씀(합계 55A) → 막 낮춘 것이라 아직 끊지 않는다 (`CarA`=Request, `CarB`=NoCar, `StopBtnA`=거짓, `StartBtnA`=거짓, `HomeLimit`=500, `HomeLoad`=300, `CableA`=320, `MeasA`=250, `pre(RelayA)`=참, `pre(OfferA)`=200, `pre(LowerAgeA)`=2900, `pre(OverTimeA)`=2800, `pre(RelayB)`=거짓, `SchedOnA`=거짓, `pre(UserA)`=7, `pre(LockA)`=참, `CardId`=0, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatLowA)`=거짓, `SolarOnA`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=참, `OfferA`=200, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S328 | 두 커넥터에 우선이 걸려 있지 않고 우선 버튼도 누르지 않을 때: 두 커넥터의 태양광 모드가 꺼져 있을 때: 두 커넥터에 고장이 없고 뜨겁지도 않을 때: 커넥터 A에 카드가 인증되어 잠겨 있는, 커넥터 B에 카드가 인증되어 잠겨 있는 때: 커넥터 A의 예약이 꺼져 있을 때, 커넥터 B의 예약이 꺼져 있을 때: 집 한도 50A, 다른 전기 제품 10A, 20A씩 받은 지 5초가 넘은 두 대 가운데 A만 22A를 씀(합계 52A) → A만 바로 끊고 B는 계속 충전한다. 아직 잠겨 있으므로 A의 표시는 "기다리는 중"이다 (`StopBtnA`=거짓, `StopBtnB`=거짓, `CarA`=Request, `CarB`=Request, `HomeLimit`=500, `StartBtnA`=거짓, `StartBtnB`=거짓, `HomeLoad`=100, `CableA`=320, `CableB`=320, `MeasA`=220, `MeasB`=200, `pre(RelayA)`=참, `pre(RelayB)`=참, `pre(OfferA)`=200, `pre(OfferB)`=200, `pre(OverTimeA)`=0, `pre(OverTimeB)`=0, `pre(LowerAgeA)`=5100, `pre(LowerAgeB)`=5100, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(UserA)`=7, `pre(LockA)`=참, `CardId`=0, `pre(UserB)`=8, `pre(LockB)`=참, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatLowA)`=거짓, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatLowB)`=거짓, `SolarOnA`=거짓, `SolarOnB`=거짓, `pre(PrioA)`=거짓, `PrioBtnA`=거짓, `pre(PrioB)`=거짓, `PrioBtnB`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting, `RelayB`=참, `OfferB`=201, `LampB`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S329 | 두 커넥터의 태양광 모드가 꺼져 있을 때: 두 커넥터에 고장이 없고 뜨겁지도 않을 때: 커넥터 A에 카드가 인증되어 잠겨 있는, 커넥터 B에 카드가 인증되어 잠겨 있는 때: 커넥터 A의 예약이 꺼져 있을 때, 커넥터 B의 예약이 꺼져 있을 때: 집 한도 50A, 남는 전류 8A로 A와 나누어 B를 4A로 막 붙였는데 B의 차가 바로 6A를 씀(합계 52A, A는 4A를 씀) → 5초를 주지 않고 B만 바로 끊고, 아직 잠겨 있으므로 "기다리는 중"을 표시한다. A는 계속 충전한다 (`StopBtnA`=거짓, `StopBtnB`=거짓, `CarA`=Request, `CarB`=Request, `HomeLimit`=500, `StartBtnA`=거짓, `StartBtnB`=거짓, `HomeLoad`=420, `CableA`=320, `MeasA`=40, `MeasB`=60, `pre(RelayA)`=참, `pre(RelayB)`=참, `pre(OfferA)`=40, `pre(OfferB)`=40, `pre(OverTimeA)`=0, `pre(OverTimeB)`=0, `pre(LowerAgeB)`=5100, `SchedOnA`=거짓, `SchedOnB`=거짓, `pre(UserA)`=7, `pre(LockA)`=참, `CardId`=0, `pre(UserB)`=8, `pre(LockB)`=참, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatLowA)`=거짓, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatLowB)`=거짓, `SolarOnA`=거짓, `SolarOnB`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayB`=거짓, `OfferB`=0, `LampB`=Waiting, `RelayA`=참, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S330 | 커넥터 A의 태양광 모드가 꺼져 있을 때: 커넥터 A에 고장이 없고 뜨겁지도 않을 때: 커넥터 A에 카드가 인증되어 잠겨 있는 때: 커넥터 A의 예약이 꺼져 있을 때: B에 차가 없음, 집 한도 50A, 집 사용이 30A에서 30.1A로 늘어 A를 20A에서 19.9A로 낮춘 지 1초 뒤, A의 차가 갑자기 32A를 씀(합계 62.1A) → 막 낮춘 것으로 보아 바로 끊지 않고 5초를 세기 시작한다 (`CarA`=Request, `CarB`=NoCar, `StopBtnA`=거짓, `StartBtnA`=거짓, `HomeLimit`=500, `HomeLoad`=301, `CableA`=320, `MeasA`=320, `pre(RelayA)`=참, `pre(OfferA)`=199, `pre(LowerAgeA)`=900, `pre(OverTimeA)`=0, `pre(RelayB)`=거짓, `SchedOnA`=거짓, `pre(UserA)`=7, `pre(LockA)`=참, `CardId`=0, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatLowA)`=거짓, `SolarOnA`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=참, `OfferA`=199, `LampA`=Charging, `OverTimeA`=100 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S331 | 커넥터 A에 고장이 없고 뜨겁지도 않을 때: 커넥터 A에 카드가 인증되어 잠겨 있는 때: 커넥터 A의 예약이 꺼져 있을 때: B에 차가 없음, 집 한도 50A, 다른 전기 제품 30A, 20A를 받은 A의 차가 21.1A를 쓴 것이 5.1초 이어짐(합계 51.1A) → 끊고, 아직 잠겨 있으므로 "기다리는 중"을 표시한다 (`CarA`=Request, `CarB`=NoCar, `StopBtnA`=거짓, `StartBtnA`=거짓, `HomeLimit`=500, `HomeLoad`=300, `CableA`=320, `MeasA`=211, `pre(RelayA)`=참, `pre(RelayB)`=거짓, `pre(OfferA)`=200, `pre(LowerAgeA)`=5100, `pre(OverTimeA)`=5000, `SchedOnA`=거짓, `pre(UserA)`=7, `pre(LockA)`=참, `CardId`=0, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatLowA)`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting, `LockA`=참 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S595 | 커넥터 A에 고장이 없고 뜨겁지도 않을 때: 커넥터 A에 카드가 인증되어 있고 아직 잠기지 않은 때: 예약 23시~7시, 옆 커넥터는 빔, 집에 40A가 남고 32A 케이블. 차를 꽂아 두고 버튼은 안 누른 채 23시가 됨 → 바로 32A로 충전 시작 (`SchedOnA`=참, `SchedStartA`=1380, `SchedEndA`=420, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CarB`=NoCar, `HomeLimit`=500, `HomeLoad`=100, `CableA`=320, `MeasA`=0, `pre(StopHeldA)`=거짓, `pre(SkipA)`=거짓, `pre(RelayA)`=거짓, `pre(PausedA)`=거짓, `pre(JoinLeftA)`=0, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(PendingA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(StartHeldA)`=거짓, `Clock`=1380, `pre(UserA)`=7, `pre(LockA)`=거짓, `CardId`=0, `pre(SchedHoldA)`=참, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatLowA)`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=참, `OfferA`=320, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S596 | 두 커넥터에 우선이 걸려 있지 않고 우선 버튼도 누르지 않을 때: 커넥터 A에 카드가 인증되어 잠겨 있는 때: 예약 23시~7시, 옆 커넥터는 빔, 집에 40A가 남고 32A 케이블. 충전하던 중 7시가 됨 → 차가 덜 찼어도 바로 끊고 "기다리는 중"을 표시(다음 밤을 기다림) (`SchedOnA`=참, `SchedStartA`=1380, `SchedEndA`=420, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CarB`=NoCar, `HomeLimit`=500, `HomeLoad`=100, `CableA`=320, `MeasA`=0, `pre(StopHeldA)`=거짓, `pre(SkipA)`=거짓, `pre(RelayA)`=참, `pre(PausedA)`=거짓, `pre(JoinLeftA)`=0, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(PendingA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(StartHeldA)`=거짓, `pre(OfferA)`=320, `pre(BeenOnA)`=참, `Clock`=420, `pre(UserA)`=7, `pre(LockA)`=참, `CardId`=0, `pre(PrioA)`=거짓, `PrioBtnA`=거짓, `pre(PrioB)`=거짓, `PrioBtnB`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S597 | 두 커넥터에 우선이 걸려 있지 않고 우선 버튼도 누르지 않을 때: 커넥터 A에 카드가 인증되어 있고 아직 잠기지 않은 때: 예약 23시~7시, 옆 커넥터는 빔, 집에 40A가 남고 32A 케이블. 오후 2시에 시작 버튼을 누름 → 충전하지 않고 "기다리는 중" 그대로 (`SchedOnA`=참, `SchedStartA`=1380, `SchedEndA`=420, `CarA`=Request, `StartBtnA`=참, `StopBtnA`=거짓, `CarB`=NoCar, `HomeLimit`=500, `HomeLoad`=100, `CableA`=320, `MeasA`=0, `pre(StopHeldA)`=거짓, `pre(SkipA)`=거짓, `pre(RelayA)`=거짓, `pre(PausedA)`=거짓, `pre(JoinLeftA)`=0, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(PendingA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(StartHeldA)`=거짓, `Clock`=840, `pre(UserA)`=7, `pre(LockA)`=거짓, `CardId`=0, `pre(SchedHoldA)`=참, `pre(PrioA)`=거짓, `PrioBtnA`=거짓, `pre(PrioB)`=거짓, `PrioBtnB`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S598 | 리셋을 기다리는 고장이 없을 때: 커넥터 A에 카드가 인증되어 있고 아직 잠기지 않은 때: 예약 23시~7시, 옆 커넥터는 빔, 집에 5.9A가 남고 32A 케이블. 23시 10분, 전류가 모자라 아직 한 번도 충전하지 못함 → 10분이 지났어도 충전하지 않고 "기다리는 중" (`SchedOnA`=참, `SchedStartA`=1380, `SchedEndA`=420, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CarB`=NoCar, `HomeLimit`=500, `HomeLoad`=441, `CableA`=320, `MeasA`=0, `pre(StopHeldA)`=거짓, `pre(SkipA)`=거짓, `pre(RelayA)`=거짓, `pre(PausedA)`=참, `pre(JoinLeftA)`=0, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(PendingA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(StartHeldA)`=거짓, `pre(BeenOnA)`=거짓, `Clock`=1390, `pre(UserA)`=7, `pre(LockA)`=거짓, `CardId`=0, `pre(NeedResetA)`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S599 | 예약 23시~7시, 옆 커넥터는 빔, 집에 40A가 남고 32A 케이블. 새벽 1시에 주인이 카드로 멈춘 차, 새벽 2시 → 저절로 시작하지 않고 "꽂혀 있음" (`SchedOnA`=참, `SchedStartA`=1380, `SchedEndA`=420, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CarB`=NoCar, `HomeLimit`=500, `HomeLoad`=100, `CableA`=320, `MeasA`=0, `pre(StopHeldA)`=거짓, `pre(SkipA)`=참, `pre(RelayA)`=거짓, `pre(PausedA)`=거짓, `pre(JoinLeftA)`=0, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(PendingA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(StartHeldA)`=거짓, `Clock`=120, `pre(UserA)`=0, `pre(OwnerA)`=7, `pre(LockA)`=거짓, `pre(CardWait)`=0, `pre(CardAge)`=0, `CardId`=0, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=거짓, `OfferA`=0, `LampA`=Plugged | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S600 | 커넥터 A에 고장이 없고 뜨겁지도 않을 때: 예약 23시~7시, 옆 커넥터는 빔, 집에 40A가 남고 32A 케이블. 새벽 1시에 주인이 카드로 멈춘 차, 새벽 2시에 카드를 대고 시작을 새로 누름 → 충전 시작 (`SchedOnA`=참, `SchedStartA`=1380, `SchedEndA`=420, `CarA`=Request, `StartBtnA`=참, `StopBtnA`=거짓, `CarB`=NoCar, `HomeLimit`=500, `HomeLoad`=100, `CableA`=320, `MeasA`=0, `pre(StopHeldA)`=거짓, `pre(SkipA)`=참, `pre(RelayA)`=거짓, `pre(PausedA)`=거짓, `pre(JoinLeftA)`=0, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(PendingA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(StartHeldA)`=거짓, `Clock`=120, `pre(UserA)`=0, `pre(OwnerA)`=7, `pre(LockA)`=거짓, `pre(CardWait)`=7, `pre(CardAge)`=1000, `CardId`=0, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatLowA)`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=참, `OfferA`=320, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S601 | 커넥터 A에 고장이 없고 뜨겁지도 않을 때: 커넥터 A에 카드가 인증되어 잠겨 있는 때: 예약 23시~7시, 옆 커넥터는 빔, 집에 40A가 남고 32A 케이블. 새벽 2시에 충전하던 차가 잠깐 준비 안 됨이 됨 → 끊고, 아직 잠겨 있으므로 "기다리는 중". 다시 요구해도 그 밤에는 저절로 시작하지 않음 (`SchedOnA`=참, `SchedStartA`=1380, `SchedEndA`=420, `CarA`=NotReady, `StartBtnA`=거짓, `StopBtnA`=거짓, `CarB`=NoCar, `HomeLimit`=500, `HomeLoad`=100, `CableA`=320, `MeasA`=0, `pre(StopHeldA)`=거짓, `pre(SkipA)`=거짓, `pre(RelayA)`=참, `pre(PausedA)`=거짓, `pre(JoinLeftA)`=0, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(PendingA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(StartHeldA)`=거짓, `pre(OfferA)`=320, `pre(BeenOnA)`=참, `Clock`=120, `pre(UserA)`=7, `pre(LockA)`=참, `CardId`=0, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatLowA)`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting, `SkipA`=참 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S602 | 예약 23시~7시, 옆 커넥터는 빔, 집에 40A가 남고 32A 케이블. 새벽 2시에 정전됐다가 전기가 막 돌아왔는데 정전 직전의 기록이 없음(깨짐) → 저절로 충전하지 않고 "꽂혀 있음". 등록된 카드를 대면 충전하고, 대지 않으면 다음 날 밤에도 충전하지 않음 (`SchedOnA`=참, `SchedStartA`=1380, `SchedEndA`=420, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CarB`=NoCar, `HomeLimit`=500, `HomeLoad`=100, `CableA`=320, `MeasA`=0, `pre(StopHeldA)`=거짓, `pre(SkipA)`=거짓, `pre(RelayA)`=거짓, `pre(PausedA)`=거짓, `pre(JoinLeftA)`=0, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(PendingA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(StartHeldA)`=참, `pre(LampA)`=Dark, `pre(BadTime)`=60100, `Clock`=120, `pre(UserA)`=0, `pre(OwnerA)`=0, `pre(LockA)`=거짓, `pre(CardWait)`=0, `CardId`=0, `pre(BackAge)`=-100, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0, `SavedOk`=거짓, `pre(PrioHeldA)`=참) | `RelayA`=거짓, `OfferA`=0, `LampA`=Plugged | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S603 | 두 커넥터에 우선이 걸려 있지 않고 우선 버튼도 누르지 않을 때: 두 커넥터에 고장이 없고 뜨겁지도 않을 때: 커넥터 A에 카드가 인증되어 있고 아직 잠기지 않은, 커넥터 B에 카드가 인증되어 있고 아직 잠기지 않은 때: 예약 23시~7시를 두 커넥터에 똑같이 켜 둠, 집에 40A가 남고 케이블은 둘 다 32A, 두 차 모두 기다리다가 23시가 됨 → A는 바로 32A로 시작, B는 "기다리는 중"으로 30초 뒤에 붙음 (`SchedOnA`=참, `SchedStartA`=1380, `SchedEndA`=420, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CarB`=Request, `HomeLimit`=500, `HomeLoad`=100, `CableA`=320, `MeasA`=0, `pre(StopHeldA)`=거짓, `pre(SkipA)`=거짓, `pre(RelayA)`=거짓, `pre(PausedA)`=거짓, `pre(JoinLeftA)`=0, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(PendingA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(StartHeldA)`=거짓, `Clock`=1380, `pre(StopHeldB)`=거짓, `pre(SkipB)`=거짓, `pre(RelayB)`=거짓, `pre(PausedB)`=거짓, `pre(JoinLeftB)`=0, `pre(BeenFullB)`=거짓, `pre(RefillLeftB)`=0, `pre(PendingB)`=거짓, `pre(HoldLiveB)`=거짓, `pre(StartHeldB)`=거짓, `SchedOnB`=참, `SchedStartB`=1380, `SchedEndB`=420, `StartBtnB`=거짓, `StopBtnB`=거짓, `CableB`=320, `MeasB`=0, `pre(UserA)`=7, `pre(LockA)`=거짓, `CardId`=0, `pre(UserB)`=8, `pre(LockB)`=거짓, `pre(SchedHoldA)`=참, `pre(SchedHoldB)`=참, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatLowA)`=거짓, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatLowB)`=거짓, `pre(PrioA)`=거짓, `PrioBtnA`=거짓, `pre(PrioB)`=거짓, `PrioBtnB`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=참, `OfferA`=320, `LampA`=Charging, `RelayB`=거짓, `LampB`=Waiting, `JoinLeftB`=30000 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S604 | 두 커넥터에 우선이 걸려 있지 않고 우선 버튼도 누르지 않을 때: 커넥터 A에 카드가 인증되어 있고 아직 잠기지 않은 때: 시작 시각과 끝 시각을 둘 다 23시로 맞추고 예약을 켬, 23시가 됨 → 충전하지 않고 "꽂혀 있음" (`SchedOnA`=참, `SchedStartA`=1380, `SchedEndA`=1380, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CarB`=NoCar, `HomeLimit`=500, `HomeLoad`=100, `CableA`=320, `MeasA`=0, `pre(StopHeldA)`=거짓, `pre(SkipA)`=거짓, `pre(RelayA)`=거짓, `pre(PausedA)`=거짓, `pre(JoinLeftA)`=0, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(PendingA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(StartHeldA)`=거짓, `Clock`=1380, `pre(UserA)`=7, `pre(LockA)`=거짓, `CardId`=0, `pre(PrioA)`=거짓, `PrioBtnA`=거짓, `pre(PrioB)`=거짓, `PrioBtnB`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=거짓, `OfferA`=0, `LampA`=Plugged | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S605 | 커넥터 A에 카드가 인증되어 있고 아직 잠기지 않은 때: 예약 23시~7시, 옆 커넥터는 빔, 집에 40A가 남음. 차를 꽂아 두고 "기다리는 중"이던 저녁 8시에 정지를 누름 → "꽂혀 있음"으로 바뀌고 오늘 밤 예약은 건너뜀 (`SchedOnA`=참, `SchedStartA`=1380, `SchedEndA`=420, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=참, `CarB`=NoCar, `HomeLimit`=500, `HomeLoad`=100, `CableA`=320, `MeasA`=0, `pre(StopHeldA)`=거짓, `pre(SkipA)`=거짓, `pre(RelayA)`=거짓, `pre(PausedA)`=거짓, `pre(JoinLeftA)`=0, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(PendingA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(StartHeldA)`=거짓, `Clock`=1200, `pre(WasOpenA)`=거짓, `pre(UserA)`=7, `pre(LockA)`=거짓, `CardId`=0, `pre(SchedHoldA)`=참, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=거짓, `OfferA`=0, `LampA`=Plugged, `SkipA`=참 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S606 | 커넥터 A에 카드가 인증되어 있고 아직 잠기지 않은 때: 예약 23시~7시, 옆 커넥터는 빔, 집에 40A가 남음. 저녁 8시에 정지를 눌러 두고 23시가 됨 → 충전하지 않고 "꽂혀 있음" (`SchedOnA`=참, `SchedStartA`=1380, `SchedEndA`=420, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CarB`=NoCar, `HomeLimit`=500, `HomeLoad`=100, `CableA`=320, `MeasA`=0, `pre(StopHeldA)`=거짓, `pre(SkipA)`=참, `pre(RelayA)`=거짓, `pre(PausedA)`=거짓, `pre(JoinLeftA)`=0, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(PendingA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(StartHeldA)`=거짓, `Clock`=1380, `pre(UserA)`=0, `pre(LockA)`=거짓, `CardId`=0, `pre(OwnerA)`=7, `pre(CardWait)`=0, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=거짓, `OfferA`=0, `LampA`=Plugged, `SkipA`=참 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S607 | 커넥터 A에 카드가 인증되어 있고 아직 잠기지 않은 때: 예약 23시~7시, 옆 커넥터는 빔, 집에 40A가 남음. 건너뛴 밤이 지나 아침 7시가 됨 → "기다리는 중"으로 돌아오고, 오늘 밤 23시에는 저절로 충전 (`SchedOnA`=참, `SchedStartA`=1380, `SchedEndA`=420, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CarB`=NoCar, `HomeLimit`=500, `HomeLoad`=100, `CableA`=320, `MeasA`=0, `pre(StopHeldA)`=거짓, `pre(SkipA)`=참, `pre(RelayA)`=거짓, `pre(PausedA)`=거짓, `pre(JoinLeftA)`=0, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(PendingA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(StartHeldA)`=거짓, `Clock`=420, `pre(WasOpenA)`=참, `pre(UserA)`=0, `pre(LockA)`=거짓, `CardId`=0, `pre(OwnerA)`=7, `pre(CardWait)`=0, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting, `SkipA`=거짓 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S609 | 예약 23시~7시, 저녁 8시에 누군가 정지를 눌러 오늘 밤을 건너뛰기로 함, 23시 30분에 주인이 카드 7만 다시 댐 → 충전하지 않고 "꽂혀 있음". 다음 날 23시에 저절로 충전 (`CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CarB`=NoCar, `HomeLimit`=500, `HomeLoad`=100, `CableA`=320, `MeasA`=0, `pre(OverTimeA)`=0, `pre(StopHeldA)`=거짓, `pre(StartHeldA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(PendingA)`=거짓, `pre(PausedA)`=거짓, `pre(JoinLeftA)`=0, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(SchedHoldA)`=거짓, `pre(RelayA)`=거짓, `pre(SkipA)`=참, `pre(CardHeld)`=0, `pre(CardWait)`=0, `pre(CardAge)`=0, `CardId`=7, `pre(LockA)`=거짓, `pre(UserA)`=0, `pre(OwnerA)`=7, `pre(StoppedA)`=거짓, `SchedOnA`=참, `pre(UserB)`=0, `pre(OwnerB)`=0, `pre(LockB)`=거짓, `SchedStartA`=1380, `SchedEndA`=420, `Clock`=1410, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=거짓, `LockA`=거짓, `UserA`=0, `LampA`=Plugged, `SkipA`=참 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S610 | 카드 7로 충전 중에 카드 7을 다시 댐(정지 버튼은 안 누름) → 바로 전기가 끊기고 잠금이 풀리며 "꽂혀 있음" (`CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CarB`=NoCar, `HomeLimit`=500, `HomeLoad`=100, `CableA`=320, `MeasA`=0, `pre(OverTimeA)`=0, `pre(StopHeldA)`=거짓, `pre(StartHeldA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(PendingA)`=거짓, `pre(PausedA)`=거짓, `pre(JoinLeftA)`=0, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(SchedHoldA)`=거짓, `pre(RelayA)`=참, `pre(SkipA)`=거짓, `pre(CardHeld)`=0, `pre(CardWait)`=0, `pre(CardAge)`=0, `CardId`=7, `pre(LockA)`=참, `pre(UserA)`=7, `pre(OwnerA)`=0, `pre(StoppedA)`=거짓, `SchedOnA`=거짓, `pre(UserB)`=0, `pre(OwnerB)`=0, `pre(LockB)`=거짓, `pre(OfferA)`=320, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=거짓, `OfferA`=0, `LockA`=거짓, `UserA`=0, `LampA`=Plugged | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S611 | 커넥터 A에 고장이 없고 뜨겁지도 않을 때: 카드 7로 충전하던 차가 다 참 → "완료"를 표시하고, 카드 7을 댈 때까지 잠겨 있다 (`CarA`=Full, `StartBtnA`=거짓, `StopBtnA`=거짓, `CarB`=NoCar, `HomeLimit`=500, `HomeLoad`=100, `CableA`=320, `MeasA`=0, `pre(OverTimeA)`=0, `pre(StopHeldA)`=거짓, `pre(StartHeldA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(PendingA)`=거짓, `pre(PausedA)`=거짓, `pre(JoinLeftA)`=0, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(SchedHoldA)`=거짓, `pre(RelayA)`=참, `pre(SkipA)`=거짓, `pre(CardHeld)`=0, `pre(CardWait)`=0, `pre(CardAge)`=0, `CardId`=0, `pre(LockA)`=참, `pre(UserA)`=7, `pre(OwnerA)`=0, `pre(StoppedA)`=거짓, `SchedOnA`=거짓, `pre(UserB)`=0, `pre(OwnerB)`=0, `pre(LockB)`=거짓, `pre(OfferA)`=320, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatLowA)`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=거짓, `LampA`=Done, `LockA`=참, `UserA`=7 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S612 | 카드를 댄 적 없는 차에서 시작 버튼만 누름 → 충전하지 않고 "꽂혀 있음" (`CarA`=Request, `StartBtnA`=참, `StopBtnA`=거짓, `CarB`=NoCar, `HomeLimit`=500, `HomeLoad`=100, `CableA`=320, `MeasA`=0, `pre(OverTimeA)`=0, `pre(StopHeldA)`=거짓, `pre(StartHeldA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(PendingA)`=거짓, `pre(PausedA)`=거짓, `pre(JoinLeftA)`=0, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(SchedHoldA)`=거짓, `pre(RelayA)`=거짓, `pre(SkipA)`=거짓, `pre(CardHeld)`=0, `pre(CardWait)`=0, `pre(CardAge)`=0, `CardId`=0, `pre(LockA)`=거짓, `pre(UserA)`=0, `pre(OwnerA)`=0, `pre(StoppedA)`=거짓, `SchedOnA`=거짓, `pre(UserB)`=0, `pre(OwnerB)`=0, `pre(LockB)`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=거짓, `LampA`=Plugged, `LockA`=거짓 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S613 | 카드 7로 충전 중에 차가 없다고 읽힘 → 전기를 끊고 표시등을 끄고 카드 인증을 지우고 잠금도 푼다 (`CarA`=NoCar, `StartBtnA`=거짓, `StopBtnA`=거짓, `CarB`=NoCar, `HomeLimit`=500, `HomeLoad`=100, `CableA`=320, `MeasA`=0, `pre(OverTimeA)`=0, `pre(StopHeldA)`=거짓, `pre(StartHeldA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(PendingA)`=거짓, `pre(PausedA)`=거짓, `pre(JoinLeftA)`=0, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(SchedHoldA)`=거짓, `pre(RelayA)`=참, `pre(SkipA)`=거짓, `pre(CardHeld)`=0, `pre(CardWait)`=0, `pre(CardAge)`=0, `CardId`=0, `pre(LockA)`=참, `pre(UserA)`=7, `pre(OwnerA)`=0, `pre(StoppedA)`=거짓, `SchedOnA`=거짓, `pre(UserB)`=0, `pre(OwnerB)`=0, `pre(LockB)`=거짓, `pre(OfferA)`=320, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=거짓, `LampA`=Dark, `LockA`=거짓, `UserA`=0 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S614 | 커넥터 A에 고장이 없고 뜨겁지도 않을 때: 예약 23시~7시, 새벽 1시에 차를 꽂고 카드 7만 댐(시작은 안 누름) → 바로 충전하고 잠근다 (`CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CarB`=NoCar, `HomeLimit`=500, `HomeLoad`=100, `CableA`=320, `MeasA`=0, `pre(OverTimeA)`=0, `pre(StopHeldA)`=거짓, `pre(StartHeldA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(PendingA)`=거짓, `pre(PausedA)`=거짓, `pre(JoinLeftA)`=0, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(SchedHoldA)`=거짓, `pre(RelayA)`=거짓, `pre(SkipA)`=거짓, `pre(CardHeld)`=0, `pre(CardWait)`=0, `pre(CardAge)`=0, `CardId`=7, `pre(LockA)`=거짓, `pre(UserA)`=0, `pre(OwnerA)`=0, `pre(StoppedA)`=거짓, `SchedOnA`=참, `pre(UserB)`=0, `pre(OwnerB)`=0, `pre(LockB)`=거짓, `SchedStartA`=1380, `SchedEndA`=420, `Clock`=60, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatLowA)`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=참, `LockA`=참, `UserA`=7, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S615 | 예약 23시~7시, 22시 45분에 카드만 대고 시작은 안 누른 채 23시가 됨(10분이 지나 카드가 없어짐) → 충전하지 않고 "꽂혀 있음" (`CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CarB`=NoCar, `HomeLimit`=500, `HomeLoad`=100, `CableA`=320, `MeasA`=0, `pre(OverTimeA)`=0, `pre(StopHeldA)`=거짓, `pre(StartHeldA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(PendingA)`=거짓, `pre(PausedA)`=거짓, `pre(JoinLeftA)`=0, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(SchedHoldA)`=거짓, `pre(RelayA)`=거짓, `pre(SkipA)`=거짓, `pre(CardHeld)`=0, `pre(CardWait)`=0, `pre(CardAge)`=0, `CardId`=0, `pre(LockA)`=거짓, `pre(UserA)`=0, `pre(OwnerA)`=0, `pre(StoppedA)`=거짓, `SchedOnA`=참, `pre(UserB)`=0, `pre(OwnerB)`=0, `pre(LockB)`=거짓, `SchedStartA`=1380, `SchedEndA`=420, `Clock`=1380, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=거짓, `LampA`=Plugged, `UserA`=0 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S616 | 커넥터 A에 고장이 없고 뜨겁지도 않을 때: 예약 23시~7시, 새벽 1시에 주인이 카드 7로 멈추고 차는 꽂아 둠, 다음 날 23시가 됨 → 카드도 버튼도 없이 충전하고 카드 7로 잠근다 (`CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CarB`=NoCar, `HomeLimit`=500, `HomeLoad`=100, `CableA`=320, `MeasA`=0, `pre(OverTimeA)`=0, `pre(StopHeldA)`=거짓, `pre(StartHeldA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(PendingA)`=거짓, `pre(PausedA)`=거짓, `pre(JoinLeftA)`=0, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(SchedHoldA)`=거짓, `pre(RelayA)`=거짓, `pre(SkipA)`=거짓, `pre(CardHeld)`=0, `pre(CardWait)`=0, `pre(CardAge)`=0, `CardId`=0, `pre(LockA)`=거짓, `pre(UserA)`=0, `pre(OwnerA)`=7, `pre(StoppedA)`=참, `SchedOnA`=참, `pre(UserB)`=0, `pre(OwnerB)`=0, `pre(LockB)`=거짓, `SchedStartA`=1380, `SchedEndA`=420, `Clock`=1380, `pre(ClockHeld)`=1379, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatLowA)`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=참, `LockA`=참, `UserA`=7, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S617 | 두 커넥터의 태양광 모드가 꺼져 있을 때: 두 커넥터에 고장이 없고 뜨겁지도 않을 때: 바로 위와 같은데 카드 7이 그때 B를 충전하는 중임 → 옆 차의 전류를 먼저 낮추고 1초 뒤에 A도 저절로 충전한다 (`CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CarB`=Request, `HomeLimit`=500, `HomeLoad`=100, `CableA`=320, `MeasA`=0, `pre(OverTimeA)`=0, `pre(StopHeldA)`=거짓, `pre(StartHeldA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(PendingA)`=거짓, `pre(PausedA)`=거짓, `pre(JoinLeftA)`=0, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(SchedHoldA)`=거짓, `pre(RelayA)`=거짓, `pre(SkipA)`=거짓, `pre(CardHeld)`=0, `pre(CardWait)`=0, `pre(CardAge)`=0, `CardId`=0, `pre(LockA)`=거짓, `pre(UserA)`=0, `pre(OwnerA)`=7, `pre(StoppedA)`=참, `SchedOnA`=참, `pre(UserB)`=7, `pre(OwnerB)`=0, `pre(LockB)`=참, `SchedStartA`=1380, `SchedEndA`=420, `StartBtnB`=거짓, `StopBtnB`=거짓, `CableB`=320, `MeasB`=0, `pre(OverTimeB)`=0, `pre(StopHeldB)`=거짓, `pre(StartHeldB)`=거짓, `pre(HoldLiveB)`=거짓, `pre(PendingB)`=거짓, `pre(PausedB)`=거짓, `pre(JoinLeftB)`=0, `pre(BeenFullB)`=거짓, `pre(RefillLeftB)`=0, `pre(SchedHoldB)`=거짓, `pre(RelayB)`=참, `pre(SkipB)`=거짓, `pre(StoppedB)`=거짓, `SchedOnB`=거짓, `Clock`=1380, `pre(ClockHeld)`=1379, `pre(OfferB)`=320, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatLowA)`=거짓, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatLowB)`=거짓, `SolarOnA`=거짓, `SolarOnB`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=거짓, `LampA`=Waiting, `UserA`=7, `JoinLeftA`=1000, `RelayB`=참, `UserB`=7 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S618 | 두 커넥터에 고장이 없고 뜨겁지도 않을 때: A와 B에 카드를 대지 않은 차가 꽂혀 있고 B만 예약 시간 안임, A에 쓰려고 카드 7을 댐 → 시작을 누르기 전에 B가 바로 충전하고 카드 7로 잠긴다 (`CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CarB`=Request, `HomeLimit`=500, `HomeLoad`=100, `CableA`=320, `MeasA`=0, `pre(OverTimeA)`=0, `pre(StopHeldA)`=거짓, `pre(StartHeldA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(PendingA)`=거짓, `pre(PausedA)`=거짓, `pre(JoinLeftA)`=0, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(SchedHoldA)`=거짓, `pre(RelayA)`=거짓, `pre(SkipA)`=거짓, `pre(CardHeld)`=0, `pre(CardWait)`=0, `pre(CardAge)`=0, `CardId`=7, `pre(LockA)`=거짓, `pre(UserA)`=0, `pre(OwnerA)`=0, `pre(StoppedA)`=거짓, `SchedOnA`=거짓, `pre(UserB)`=0, `pre(OwnerB)`=0, `pre(LockB)`=거짓, `StartBtnB`=거짓, `StopBtnB`=거짓, `CableB`=320, `MeasB`=0, `pre(OverTimeB)`=0, `pre(StopHeldB)`=거짓, `pre(StartHeldB)`=거짓, `pre(HoldLiveB)`=거짓, `pre(PendingB)`=거짓, `pre(PausedB)`=거짓, `pre(JoinLeftB)`=0, `pre(BeenFullB)`=거짓, `pre(RefillLeftB)`=0, `pre(SchedHoldB)`=거짓, `pre(RelayB)`=거짓, `pre(SkipB)`=거짓, `pre(StoppedB)`=거짓, `SchedOnB`=참, `SchedStartB`=1380, `SchedEndB`=420, `Clock`=60, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatLowA)`=거짓, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatLowB)`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayB`=참, `UserB`=7, `LockB`=참, `RelayA`=거짓, `UserA`=0 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S619 | 커넥터 A의 태양광 모드가 꺼져 있을 때: 커넥터 A에 고장이 없고 뜨겁지도 않을 때: 낮 2시에 23시 예약을 기다리던, 카드 7로 인증된 차의 예약을 끔 → 버튼을 누르지 않아도 바로 충전한다 (`CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CarB`=NoCar, `HomeLimit`=500, `HomeLoad`=100, `CableA`=320, `MeasA`=0, `pre(OverTimeA)`=0, `pre(StopHeldA)`=거짓, `pre(StartHeldA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(PendingA)`=거짓, `pre(PausedA)`=거짓, `pre(JoinLeftA)`=0, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(SchedHoldA)`=참, `pre(RelayA)`=거짓, `pre(SkipA)`=거짓, `pre(CardHeld)`=0, `pre(CardWait)`=0, `pre(CardAge)`=0, `CardId`=0, `pre(LockA)`=거짓, `pre(UserA)`=7, `pre(OwnerA)`=7, `pre(StoppedA)`=거짓, `SchedOnA`=거짓, `pre(UserB)`=0, `pre(OwnerB)`=0, `pre(LockB)`=거짓, `Clock`=840, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatLowA)`=거짓, `SolarOnA`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=참, `LockA`=참, `UserA`=7, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S621 | 커넥터 A의 태양광 모드가 꺼져 있을 때: 커넥터 A에 고장이 없고 뜨겁지도 않을 때: 카드 7로 충전을 막 시작한 뒤 카드를 뗐다가 0.5초 만에 7이 다시 읽힘 → 계속 댄 것으로 보아 멈추지 않는다 (`CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CarB`=NoCar, `HomeLimit`=500, `HomeLoad`=100, `CableA`=320, `MeasA`=0, `pre(OverTimeA)`=0, `pre(StopHeldA)`=거짓, `pre(StartHeldA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(PendingA)`=거짓, `pre(PausedA)`=거짓, `pre(JoinLeftA)`=0, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(SchedHoldA)`=거짓, `pre(RelayA)`=참, `pre(SkipA)`=거짓, `pre(CardHeld)`=7, `pre(CardWait)`=0, `pre(CardAge)`=0, `CardId`=7, `pre(LockA)`=참, `pre(UserA)`=7, `pre(OwnerA)`=0, `pre(StoppedA)`=거짓, `SchedOnA`=거짓, `pre(UserB)`=0, `pre(OwnerB)`=0, `pre(LockB)`=거짓, `pre(OfferA)`=320, `pre(CardOff)`=500, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatLowA)`=거짓, `SolarOnA`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=참, `LockA`=참, `UserA`=7, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S622 | 예약 23시~7시, 주인이 카드 7로 멈춘 차에서 새벽 2시에 예약을 다시 켬 → 충전하지 않고 "꽂혀 있음". 카드를 대고 시작을 누르거나 다음 23시가 되어야 충전한다 (`CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CarB`=NoCar, `HomeLimit`=500, `HomeLoad`=100, `CableA`=320, `MeasA`=0, `pre(OverTimeA)`=0, `pre(StopHeldA)`=거짓, `pre(StartHeldA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(PendingA)`=거짓, `pre(PausedA)`=거짓, `pre(JoinLeftA)`=0, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(SchedHoldA)`=거짓, `pre(RelayA)`=거짓, `pre(SkipA)`=거짓, `pre(CardHeld)`=0, `pre(CardWait)`=0, `pre(CardAge)`=0, `CardId`=0, `pre(LockA)`=거짓, `pre(UserA)`=0, `pre(OwnerA)`=7, `pre(StoppedA)`=참, `SchedOnA`=참, `pre(UserB)`=0, `pre(OwnerB)`=0, `pre(LockB)`=거짓, `SchedStartA`=1380, `SchedEndA`=420, `Clock`=120, `pre(ClockHeld)`=120, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=거짓, `LampA`=Plugged, `UserA`=0, `LockA`=거짓, `SkipA`=참 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S1201 | 두 커넥터에 우선이 걸려 있지 않고 우선 버튼도 누르지 않을 때: 두 커넥터의 태양광 모드가 꺼져 있을 때: 두 대가 20A씩 충전 중(집에 40A가 남음), A만 80.1도가 됨 → A는 10A로 낮추고 B는 20A 그대로, 둘 다 계속 충전한다 (`HomeLimit`=500, `HomeLoad`=100, `CardId`=0, `ResetBtn`=거짓, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=320, `MeasA`=0, `pre(OfferA)`=200, `pre(RelayA)`=참, `pre(PausedA)`=거짓, `pre(JoinLeftA)`=0, `pre(OverTimeA)`=0, `SchedOnA`=거짓, `pre(LockA)`=참, `pre(UserA)`=7, `LeakA`=거짓, `TempA`=801, `pre(FaultA)`=NoFault, `pre(HeatLowA)`=거짓, `CarB`=Request, `StartBtnB`=거짓, `StopBtnB`=거짓, `CableB`=320, `MeasB`=0, `pre(OfferB)`=200, `pre(RelayB)`=참, `pre(PausedB)`=거짓, `pre(JoinLeftB)`=0, `pre(OverTimeB)`=0, `SchedOnB`=거짓, `pre(LockB)`=참, `pre(UserB)`=9, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatLowB)`=거짓, `pre(HotA)`=거짓, `pre(HotCapA)`=320, `SolarOnA`=거짓, `SolarOnB`=거짓, `pre(PrioA)`=거짓, `PrioBtnA`=거짓, `pre(PrioB)`=거짓, `PrioBtnB`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=참, `RelayB`=참, `OfferA`=100, `OfferB`=200 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S1202 | 두 커넥터에 우선이 걸려 있지 않고 우선 버튼도 누르지 않을 때: 두 커넥터의 태양광 모드가 꺼져 있을 때: A가 뜨거워 10A, B는 20A로 충전하다가 A가 74.9도로 식음 → A는 10.1A부터 1초에 1A씩 올리고 B는 20A 그대로이다 (`HomeLimit`=500, `HomeLoad`=100, `CardId`=0, `ResetBtn`=거짓, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=320, `MeasA`=0, `pre(OfferA)`=100, `pre(RelayA)`=참, `pre(PausedA)`=거짓, `pre(JoinLeftA)`=0, `pre(OverTimeA)`=0, `SchedOnA`=거짓, `pre(LockA)`=참, `pre(UserA)`=7, `LeakA`=거짓, `TempA`=749, `pre(FaultA)`=NoFault, `pre(HeatLowA)`=참, `CarB`=Request, `StartBtnB`=거짓, `StopBtnB`=거짓, `CableB`=320, `MeasB`=0, `pre(OfferB)`=200, `pre(RelayB)`=참, `pre(PausedB)`=거짓, `pre(JoinLeftB)`=0, `pre(OverTimeB)`=0, `SchedOnB`=거짓, `pre(LockB)`=참, `pre(UserB)`=9, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatLowB)`=거짓, `pre(HotA)`=참, `pre(HotCapA)`=100, `SolarOnA`=거짓, `SolarOnB`=거짓, `pre(PrioA)`=거짓, `PrioBtnA`=거짓, `pre(PrioB)`=거짓, `PrioBtnB`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=참, `RelayB`=참, `OfferA`=101, `OfferB`=200 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S1203 | 커넥터 A의 태양광 모드가 꺼져 있을 때: 집에 남는 전류가 10A여서 A 혼자 10A로 충전 중에 80.1도가 됨 → 절반인 5A가 아니라 6A로 계속 충전한다 (`HomeLimit`=500, `HomeLoad`=400, `CardId`=0, `ResetBtn`=거짓, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=320, `MeasA`=0, `pre(OfferA)`=100, `pre(RelayA)`=참, `pre(PausedA)`=거짓, `pre(JoinLeftA)`=0, `pre(OverTimeA)`=0, `SchedOnA`=거짓, `pre(LockA)`=참, `pre(UserA)`=7, `LeakA`=거짓, `TempA`=801, `pre(FaultA)`=NoFault, `pre(HeatLowA)`=거짓, `CarB`=NoCar, `pre(HotA)`=거짓, `pre(HotCapA)`=320, `SolarOnA`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=참, `OfferA`=60 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S1204 | 두 커넥터의 태양광 모드가 꺼져 있을 때: 두 대가 충전 중에 A에서 첫 번째 누설이 잡힘 → A만 바로 끊고 잠금을 풀고 누설을 표시하며 표시등은 "기다리는 중"이다. B는 계속 충전한다 (`HomeLimit`=500, `HomeLoad`=100, `CardId`=0, `ResetBtn`=거짓, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=320, `MeasA`=0, `pre(OfferA)`=200, `pre(RelayA)`=참, `pre(PausedA)`=거짓, `pre(JoinLeftA)`=0, `pre(OverTimeA)`=0, `SchedOnA`=거짓, `pre(LockA)`=참, `pre(UserA)`=7, `LeakA`=참, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatLowA)`=거짓, `CarB`=Request, `StartBtnB`=거짓, `StopBtnB`=거짓, `CableB`=320, `MeasB`=0, `pre(OfferB)`=200, `pre(RelayB)`=참, `pre(PausedB)`=거짓, `pre(JoinLeftB)`=0, `pre(OverTimeB)`=0, `SchedOnB`=거짓, `pre(LockB)`=참, `pre(UserB)`=9, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatLowB)`=거짓, `pre(FaultCountA)`=0, `SolarOnA`=거짓, `SolarOnB`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=거짓, `OfferA`=0, `LockA`=거짓, `FaultA`=Leaking, `NeedResetA`=거짓, `LampA`=Waiting, `RelayB`=참 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S1205 | 커넥터 A의 태양광 모드가 꺼져 있을 때: 충전하다가 두 번째 누설로 멈춘 차가 그대로 꽂혀 있고, 누설이 없어진 지 1분이 지남(집의 여유는 넉넉함) → 카드도 버튼도 없이 고장 표시를 끄고 다시 충전하며 잠근다 (`HomeLimit`=500, `HomeLoad`=100, `CardId`=0, `ResetBtn`=거짓, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=320, `MeasA`=0, `pre(OfferA)`=0, `pre(RelayA)`=거짓, `pre(PausedA)`=참, `pre(JoinLeftA)`=0, `pre(OverTimeA)`=0, `SchedOnA`=거짓, `pre(LockA)`=거짓, `pre(UserA)`=7, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=Leaking, `pre(HeatLowA)`=거짓, `pre(BeenOnA)`=참, `pre(RoomTimeA)`=10000, `pre(LongRestA)`=거짓, `pre(HotA)`=거짓, `pre(HotCapA)`=320, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `CarB`=NoCar, `pre(ClearTimeA)`=60000, `pre(NeedResetA)`=거짓, `SolarOnA`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=참, `LockA`=참, `FaultA`=NoFault, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S1206 | 세 번째 누설로 멈춘 커넥터에서 누설이 없어진 지 1분이 넘었지만 리셋 버튼은 아무도 누르지 않음 → 계속 멈춰 누설을 표시하고 리셋을 기다린다 (`HomeLimit`=500, `HomeLoad`=100, `CardId`=0, `ResetBtn`=거짓, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=320, `MeasA`=0, `pre(OfferA)`=0, `pre(RelayA)`=거짓, `pre(PausedA)`=참, `pre(JoinLeftA)`=0, `pre(OverTimeA)`=0, `SchedOnA`=거짓, `pre(LockA)`=거짓, `pre(UserA)`=7, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=Leaking, `pre(HeatLowA)`=거짓, `pre(BeenOnA)`=참, `pre(RoomTimeA)`=10000, `pre(LongRestA)`=거짓, `pre(HotA)`=거짓, `pre(HotCapA)`=320, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `CarB`=NoCar, `pre(ClearTimeA)`=60000, `pre(NeedResetA)`=참, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=거짓, `LockA`=거짓, `FaultA`=Leaking, `NeedResetA`=참, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S1207 | 커넥터 A의 태양광 모드가 꺼져 있을 때: 세 번째 누설로 멈춘 커넥터에서, 누설이 없어진 지 20초 뒤에 리셋 버튼을 누름(하던 충전의 차가 그대로 꽂혀 있음) → 바로 고장 표시를 끄고 충전을 이으며 잠근다 (`HomeLimit`=500, `HomeLoad`=100, `CardId`=0, `ResetBtn`=참, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=320, `MeasA`=0, `pre(OfferA)`=0, `pre(RelayA)`=거짓, `pre(PausedA)`=참, `pre(JoinLeftA)`=0, `pre(OverTimeA)`=0, `SchedOnA`=거짓, `pre(LockA)`=거짓, `pre(UserA)`=7, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=Leaking, `pre(HeatLowA)`=거짓, `pre(BeenOnA)`=참, `pre(RoomTimeA)`=10000, `pre(LongRestA)`=거짓, `pre(HotA)`=거짓, `pre(HotCapA)`=320, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `CarB`=NoCar, `pre(ClearTimeA)`=20000, `pre(NeedResetA)`=참, `pre(ResetHeld)`=거짓, `SolarOnA`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=참, `LockA`=참, `FaultA`=NoFault, `NeedResetA`=거짓, `FaultCountA`=0 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S1208 | 충전하다가 누설로 멈춘 동안 누군가 카드 없이 정지 버튼을 누름 → 하던 충전이 취소되고 "꽂혀 있음"이 된다. 고장이 풀려도 저절로 충전하지 않는다 (`HomeLimit`=500, `HomeLoad`=100, `CardId`=0, `ResetBtn`=거짓, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=참, `CableA`=320, `MeasA`=0, `pre(OfferA)`=0, `pre(RelayA)`=거짓, `pre(PausedA)`=참, `pre(JoinLeftA)`=0, `pre(OverTimeA)`=0, `SchedOnA`=거짓, `pre(LockA)`=거짓, `pre(UserA)`=7, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=Leaking, `pre(HeatLowA)`=거짓, `pre(BeenOnA)`=참, `pre(RoomTimeA)`=10000, `pre(LongRestA)`=거짓, `pre(HotA)`=거짓, `pre(HotCapA)`=320, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `CarB`=NoCar, `pre(ClearTimeA)`=20000, `pre(NeedResetA)`=거짓, `pre(SchedHoldA)`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=거짓, `PausedA`=거짓, `FaultA`=Leaking, `LampA`=Plugged | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S1209 | 다 차서 잠긴 채 "완료"를 표시하던 커넥터가 90.1도가 됨 → 과열을 표시하고 카드 없이도 뺄 수 있게 잠금을 푼다. 표시등은 "완료" 그대로이다 (`CarA`=Full, `LeakA`=거짓, `TempA`=901, `pre(FaultA)`=NoFault, `pre(LockA)`=참, `pre(UserA)`=7, `CardId`=0, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=거짓, `LockA`=거짓, `FaultA`=Overheated, `LampA`=Done | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S1210 | 두 커넥터의 태양광 모드가 꺼져 있을 때: 등록된 카드 한 장을 대고 두 시작 버튼을 같은 순간에 누름(집에 40A가 남음) → A는 바로 32A로 충전하고, B는 30초 뒤에 충전하려고 "기다리는 중"을 표시한다. 두 커넥터 모두 그 카드로 인증된다 (`HomeLimit`=500, `HomeLoad`=100, `CardId`=0, `ResetBtn`=거짓, `pre(CardWait)`=7, `pre(CardAge)`=1000, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatLowA)`=거짓, `CarA`=Request, `StartBtnA`=참, `StopBtnA`=거짓, `CableA`=320, `pre(StartHeldA)`=거짓, `pre(UserA)`=0, `pre(OwnerA)`=0, `pre(LockA)`=거짓, `pre(RelayA)`=거짓, `pre(PendingA)`=거짓, `pre(PausedA)`=거짓, `pre(JoinLeftA)`=0, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `SchedOnA`=거짓, `pre(SchedHoldA)`=거짓, `LeakB`=거짓, `TempB`=250, `pre(FaultB)`=NoFault, `pre(HeatLowB)`=거짓, `CarB`=Request, `StartBtnB`=참, `StopBtnB`=거짓, `CableB`=320, `pre(StartHeldB)`=거짓, `pre(UserB)`=0, `pre(OwnerB)`=0, `pre(LockB)`=거짓, `pre(RelayB)`=거짓, `pre(PendingB)`=거짓, `pre(PausedB)`=거짓, `pre(JoinLeftB)`=0, `pre(BeenFullB)`=거짓, `pre(RefillLeftB)`=0, `SchedOnB`=거짓, `pre(SchedHoldB)`=거짓, `SolarOnA`=거짓, `SolarOnB`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=참, `OfferA`=320, `RelayB`=거짓, `LampB`=Waiting, `JoinLeftB`=30000, `UserA`=7, `UserB`=7 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S1211 | 충전하다가 누설로 멈춘 차의 고장이 풀렸지만 집에 남는 전류가 5.9A임 → 고장 표시를 끄고 잠그지 않은 채 "기다리는 중"을 표시한다. 릴레이가 붙을 때 잠근다 (`HomeLimit`=500, `HomeLoad`=441, `CardId`=0, `ResetBtn`=거짓, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=320, `MeasA`=0, `pre(OfferA)`=0, `pre(RelayA)`=거짓, `pre(PausedA)`=참, `pre(JoinLeftA)`=0, `pre(OverTimeA)`=0, `SchedOnA`=거짓, `pre(LockA)`=거짓, `pre(UserA)`=7, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=Leaking, `pre(HeatLowA)`=거짓, `pre(BeenOnA)`=참, `pre(RoomTimeA)`=10000, `pre(LongRestA)`=거짓, `pre(HotA)`=거짓, `pre(HotCapA)`=320, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `CarB`=NoCar, `pre(ClearTimeA)`=60000, `pre(NeedResetA)`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=거짓, `LockA`=거짓, `FaultA`=NoFault, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S1301 | 두 커넥터에 우선이 걸려 있지 않고 우선 버튼도 누르지 않을 때: 예약(23시~7시)을 기다리다가 세 번째 누설로 멈춘 커넥터에서 아무도 리셋하지 않은 채 23시가 됨 → 계속 멈춰 있고 표시등이 "꽂혀 있음"으로 바뀐다. 이 밤에는 저절로 충전하지 않는다 (`HomeLimit`=500, `HomeLoad`=100, `CardId`=0, `ResetBtn`=거짓, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=320, `MeasA`=0, `pre(OfferA)`=0, `pre(RelayA)`=거짓, `pre(PausedA)`=거짓, `pre(JoinLeftA)`=0, `pre(OverTimeA)`=0, `SchedOnA`=참, `pre(LockA)`=거짓, `pre(UserA)`=7, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=Leaking, `pre(HeatLowA)`=거짓, `pre(BeenOnA)`=거짓, `pre(RoomTimeA)`=10000, `pre(LongRestA)`=거짓, `pre(HotA)`=거짓, `pre(HotCapA)`=320, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `CarB`=NoCar, `SchedStartA`=1380, `SchedEndA`=420, `pre(PendingA)`=거짓, `pre(SchedHoldA)`=참, `pre(StartHeldA)`=거짓, `pre(StopHeldA)`=거짓, `pre(OwnerA)`=7, `pre(NeedResetA)`=참, `pre(ClearTimeA)`=60000, `pre(HoldLiveA)`=거짓, `pre(StoppedA)`=거짓, `pre(CardWait)`=0, `pre(WasOpenA)`=거짓, `pre(SkipA)`=거짓, `pre(MissedA)`=거짓, `pre(ClockHeld)`=1379, `Clock`=1380, `pre(PrioA)`=거짓, `PrioBtnA`=거짓, `pre(PrioB)`=거짓, `PrioBtnB`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=거짓, `NeedResetA`=참, `SkipA`=참, `MissedA`=참, `UserA`=7, `LampA`=Plugged | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S1302 | 그대로 23시 30분에 리셋 버튼을 누름 → 고장 표시와 리셋 대기는 바로 풀리지만 충전하지 않고 "꽂혀 있음"을 표시한다 (`HomeLimit`=500, `HomeLoad`=100, `CardId`=0, `ResetBtn`=참, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=320, `MeasA`=0, `pre(OfferA)`=0, `pre(RelayA)`=거짓, `pre(PausedA)`=거짓, `pre(JoinLeftA)`=0, `pre(OverTimeA)`=0, `SchedOnA`=참, `pre(LockA)`=거짓, `pre(UserA)`=7, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=Leaking, `pre(HeatLowA)`=거짓, `pre(BeenOnA)`=거짓, `pre(RoomTimeA)`=10000, `pre(LongRestA)`=거짓, `pre(HotA)`=거짓, `pre(HotCapA)`=320, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `CarB`=NoCar, `SchedStartA`=1380, `SchedEndA`=420, `pre(PendingA)`=거짓, `pre(SchedHoldA)`=거짓, `pre(StartHeldA)`=거짓, `pre(StopHeldA)`=거짓, `pre(OwnerA)`=7, `pre(NeedResetA)`=참, `pre(ClearTimeA)`=60000, `pre(HoldLiveA)`=거짓, `pre(StoppedA)`=거짓, `pre(CardWait)`=0, `pre(WasOpenA)`=참, `pre(SkipA)`=참, `pre(MissedA)`=참, `pre(ClockHeld)`=1410, `Clock`=1410, `pre(ResetHeld)`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=거짓, `FaultA`=NoFault, `NeedResetA`=거짓, `LampA`=Plugged, `UserA`=7 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S1303 | 리셋한 뒤 23시 40분에 카드 없이 시작 버튼을 누름 → 바로 충전하고 잠근다(7시에 끝난다) (`HomeLimit`=500, `HomeLoad`=100, `CardId`=0, `ResetBtn`=거짓, `CarA`=Request, `StartBtnA`=참, `StopBtnA`=거짓, `CableA`=320, `MeasA`=0, `pre(OfferA)`=0, `pre(RelayA)`=거짓, `pre(PausedA)`=거짓, `pre(JoinLeftA)`=0, `pre(OverTimeA)`=0, `SchedOnA`=참, `pre(LockA)`=거짓, `pre(UserA)`=7, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(HeatLowA)`=거짓, `pre(BeenOnA)`=거짓, `pre(RoomTimeA)`=10000, `pre(LongRestA)`=거짓, `pre(HotA)`=거짓, `pre(HotCapA)`=320, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `CarB`=NoCar, `SchedStartA`=1380, `SchedEndA`=420, `pre(PendingA)`=거짓, `pre(SchedHoldA)`=거짓, `pre(StartHeldA)`=거짓, `pre(StopHeldA)`=거짓, `pre(OwnerA)`=7, `pre(NeedResetA)`=거짓, `pre(ClearTimeA)`=0, `pre(HoldLiveA)`=거짓, `pre(StoppedA)`=거짓, `pre(CardWait)`=0, `pre(WasOpenA)`=참, `pre(SkipA)`=참, `pre(MissedA)`=참, `pre(ClockHeld)`=1420, `Clock`=1420, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=참, `LockA`=참, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S1304 | 23시부터 예약으로 충전하다가 새벽 1시에 세 번째 누설로 멈췄고 2시에 리셋 버튼을 누름(기다리는 동안 시작 시각이 지나지 않음) → 버튼과 카드 없이 바로 충전을 잇고 잠근다 (`HomeLimit`=500, `HomeLoad`=100, `CardId`=0, `ResetBtn`=참, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=320, `MeasA`=0, `pre(OfferA)`=0, `pre(RelayA)`=거짓, `pre(PausedA)`=참, `pre(JoinLeftA)`=0, `pre(OverTimeA)`=0, `SchedOnA`=참, `pre(LockA)`=거짓, `pre(UserA)`=7, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=Leaking, `pre(HeatLowA)`=거짓, `pre(BeenOnA)`=참, `pre(RoomTimeA)`=10000, `pre(LongRestA)`=거짓, `pre(HotA)`=거짓, `pre(HotCapA)`=320, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `CarB`=NoCar, `SchedStartA`=1380, `SchedEndA`=420, `pre(PendingA)`=거짓, `pre(SchedHoldA)`=거짓, `pre(StartHeldA)`=거짓, `pre(StopHeldA)`=거짓, `pre(OwnerA)`=7, `pre(NeedResetA)`=참, `pre(ClearTimeA)`=60000, `pre(HoldLiveA)`=거짓, `pre(StoppedA)`=거짓, `pre(CardWait)`=0, `pre(WasOpenA)`=참, `pre(SkipA)`=거짓, `pre(MissedA)`=거짓, `pre(ClockHeld)`=120, `Clock`=120, `pre(ResetHeld)`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=참, `LockA`=참, `FaultA`=NoFault | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S1306 | 세 번째 고장으로 리셋을 기다리는 커넥터에서 차를 뽑음 → 고장 표시와 리셋 대기가 그대로이고 표시등은 꺼진다 (`HomeLimit`=500, `HomeLoad`=100, `CardId`=0, `ResetBtn`=거짓, `CarA`=NoCar, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=320, `MeasA`=0, `pre(OfferA)`=0, `pre(RelayA)`=거짓, `pre(PausedA)`=참, `pre(JoinLeftA)`=0, `pre(OverTimeA)`=0, `SchedOnA`=거짓, `pre(LockA)`=거짓, `pre(UserA)`=7, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=Leaking, `pre(HeatLowA)`=거짓, `pre(BeenOnA)`=참, `pre(RoomTimeA)`=10000, `pre(LongRestA)`=거짓, `pre(HotA)`=거짓, `pre(HotCapA)`=320, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `CarB`=NoCar, `pre(ClearTimeA)`=60000, `pre(NeedResetA)`=참, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=거짓, `NeedResetA`=참, `FaultA`=Leaking, `LampA`=Dark, `UserA`=0 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S1307 | 같은 차에서 고장이 두 번 나고 모두 풀린 뒤 차를 뽑음 → 고장 횟수가 0이 되어 다음 차는 처음부터 센다 (`CarA`=NoCar, `LeakA`=거짓, `TempA`=250, `pre(FaultA)`=NoFault, `pre(FaultCountA)`=2, `pre(NeedResetA)`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `FaultCountA`=0, `NeedResetA`=거짓 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S1318 | A만 꽂힌 태양광 모드 차, 집 여유 40A, 남는 태양광 5.9A에서 카드를 대고 시작을 누름 → 충전하지 않고 "기다리는 중" (`HomeLimit`=500, `HomeLoad`=100, `CardId`=0, `ResetBtn`=거짓, `SolarSpare`=59, `CarA`=Request, `StartBtnA`=참, `StopBtnA`=거짓, `CableA`=320, `MeasA`=0, `SchedOnA`=거짓, `SolarOnA`=참, `LeakA`=거짓, `TempA`=250, `pre(UserA)`=0, `pre(OwnerA)`=0, `pre(LockA)`=거짓, `pre(RelayA)`=거짓, `pre(OfferA)`=0, `pre(PausedA)`=거짓, `pre(PendingA)`=거짓, `pre(JoinLeftA)`=0, `pre(OverTimeA)`=0, `pre(LowerAgeA)`=5100, `pre(BeenOnA)`=거짓, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(LongRestA)`=거짓, `pre(RoomTimeA)`=0, `pre(SunTimeA)`=0, `pre(ShortTimeA)`=0, `pre(StartHeldA)`=거짓, `pre(StopHeldA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(NeedPressA)`=거짓, `pre(SkipA)`=거짓, `pre(StoppedA)`=거짓, `pre(MissedA)`=거짓, `pre(SchedHoldA)`=거짓, `pre(FaultA)`=NoFault, `pre(NeedResetA)`=거짓, `pre(ClearTimeA)`=0, `pre(HeatLowA)`=거짓, `pre(HotA)`=거짓, `pre(HotCapA)`=320, `pre(LampA)`=Plugged, `CarB`=NoCar, `pre(CardWait)`=7, `pre(CardAge)`=1000, `pre(CardHeld)`=0, `pre(SunOnlyA)`=거짓, `pre(AuthAgeA)`=0, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=거짓, `LampA`=Waiting, `PausedA`=참 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S1319 | 두 커넥터에 우선이 걸려 있지 않고 우선 버튼도 누르지 않을 때: A만 꽂힌 태양광 모드 차, 집 여유 40A, 남는 태양광 10A로 충전 중 구름이 끼어 0A가 됨 → 6A로 낮춰 계속 충전한다 (`HomeLimit`=500, `HomeLoad`=100, `CardId`=0, `ResetBtn`=거짓, `SolarSpare`=0, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=320, `MeasA`=0, `SchedOnA`=거짓, `SolarOnA`=참, `LeakA`=거짓, `TempA`=250, `pre(UserA)`=7, `pre(OwnerA)`=7, `pre(LockA)`=참, `pre(RelayA)`=참, `pre(OfferA)`=100, `pre(PausedA)`=거짓, `pre(PendingA)`=거짓, `pre(JoinLeftA)`=0, `pre(OverTimeA)`=0, `pre(LowerAgeA)`=5100, `pre(BeenOnA)`=참, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(LongRestA)`=거짓, `pre(RoomTimeA)`=0, `pre(SunTimeA)`=0, `pre(ShortTimeA)`=0, `pre(StartHeldA)`=거짓, `pre(StopHeldA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(NeedPressA)`=거짓, `pre(SkipA)`=거짓, `pre(StoppedA)`=거짓, `pre(MissedA)`=거짓, `pre(SchedHoldA)`=거짓, `pre(FaultA)`=NoFault, `pre(NeedResetA)`=거짓, `pre(ClearTimeA)`=0, `pre(HeatLowA)`=거짓, `pre(HotA)`=거짓, `pre(HotCapA)`=320, `pre(LampA)`=Charging, `CarB`=NoCar, `pre(SunOnlyA)`=거짓, `pre(AuthAgeA)`=0, `pre(PrioA)`=거짓, `PrioBtnA`=거짓, `pre(PrioB)`=거짓, `PrioBtnB`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=참, `OfferA`=60, `LampA`=Charging, `ShortTimeA`=100 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S1320 | 두 커넥터에 우선이 걸려 있지 않고 우선 버튼도 누르지 않을 때: 그렇게 모자란 채 버틴 시간이 합쳐 10분이 된 다음 순간 → 전기를 끊고 "기다리는 중", 잠금은 그대로 (`HomeLimit`=500, `HomeLoad`=100, `CardId`=0, `ResetBtn`=거짓, `SolarSpare`=0, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=320, `MeasA`=0, `SchedOnA`=거짓, `SolarOnA`=참, `LeakA`=거짓, `TempA`=250, `pre(UserA)`=7, `pre(OwnerA)`=7, `pre(LockA)`=참, `pre(RelayA)`=참, `pre(OfferA)`=60, `pre(PausedA)`=거짓, `pre(PendingA)`=거짓, `pre(JoinLeftA)`=0, `pre(OverTimeA)`=0, `pre(LowerAgeA)`=5100, `pre(BeenOnA)`=참, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(LongRestA)`=거짓, `pre(RoomTimeA)`=0, `pre(SunTimeA)`=0, `pre(ShortTimeA)`=600000, `pre(StartHeldA)`=거짓, `pre(StopHeldA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(NeedPressA)`=거짓, `pre(SkipA)`=거짓, `pre(StoppedA)`=거짓, `pre(MissedA)`=거짓, `pre(SchedHoldA)`=거짓, `pre(FaultA)`=NoFault, `pre(NeedResetA)`=거짓, `pre(ClearTimeA)`=0, `pre(HeatLowA)`=거짓, `pre(HotA)`=거짓, `pre(HotCapA)`=320, `pre(LampA)`=Charging, `CarB`=NoCar, `pre(SunOnlyA)`=거짓, `pre(AuthAgeA)`=0, `pre(PrioA)`=거짓, `PrioBtnA`=거짓, `pre(PrioB)`=거짓, `PrioBtnB`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting, `LockA`=참 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S1321 | 두 커넥터에 우선이 걸려 있지 않고 우선 버튼도 누르지 않을 때: 버틴 지 9분에 남는 태양광이 6A로 돌아옴 → 6A로 계속 충전하고 버틴 9분은 그대로 남는다(1분 남음) (`HomeLimit`=500, `HomeLoad`=100, `CardId`=0, `ResetBtn`=거짓, `SolarSpare`=60, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=320, `MeasA`=0, `SchedOnA`=거짓, `SolarOnA`=참, `LeakA`=거짓, `TempA`=250, `pre(UserA)`=7, `pre(OwnerA)`=7, `pre(LockA)`=참, `pre(RelayA)`=참, `pre(OfferA)`=60, `pre(PausedA)`=거짓, `pre(PendingA)`=거짓, `pre(JoinLeftA)`=0, `pre(OverTimeA)`=0, `pre(LowerAgeA)`=5100, `pre(BeenOnA)`=참, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(LongRestA)`=거짓, `pre(RoomTimeA)`=0, `pre(SunTimeA)`=0, `pre(ShortTimeA)`=540000, `pre(StartHeldA)`=거짓, `pre(StopHeldA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(NeedPressA)`=거짓, `pre(SkipA)`=거짓, `pre(StoppedA)`=거짓, `pre(MissedA)`=거짓, `pre(SchedHoldA)`=거짓, `pre(FaultA)`=NoFault, `pre(NeedResetA)`=거짓, `pre(ClearTimeA)`=0, `pre(HeatLowA)`=거짓, `pre(HotA)`=거짓, `pre(HotCapA)`=320, `pre(LampA)`=Charging, `CarB`=NoCar, `pre(SunOnlyA)`=거짓, `pre(AuthAgeA)`=0, `pre(PrioA)`=거짓, `PrioBtnA`=거짓, `pre(PrioB)`=거짓, `PrioBtnB`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=참, `OfferA`=60, `ShortTimeA`=540000 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S1322 | 두 커넥터에 우선이 걸려 있지 않고 우선 버튼도 누르지 않을 때: 해를 기다리던 차에 남는 태양광 8A가 이어진 지 딱 60초 → 버튼 없이 8A로 충전을 잇는다 (`HomeLimit`=500, `HomeLoad`=100, `CardId`=0, `ResetBtn`=거짓, `SolarSpare`=80, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=320, `MeasA`=0, `SchedOnA`=거짓, `SolarOnA`=참, `LeakA`=거짓, `TempA`=250, `pre(UserA)`=7, `pre(OwnerA)`=7, `pre(LockA)`=참, `pre(RelayA)`=거짓, `pre(OfferA)`=0, `pre(PausedA)`=참, `pre(PendingA)`=거짓, `pre(JoinLeftA)`=0, `pre(OverTimeA)`=0, `pre(LowerAgeA)`=5100, `pre(BeenOnA)`=참, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(LongRestA)`=거짓, `pre(RoomTimeA)`=10000, `pre(SunTimeA)`=59900, `pre(ShortTimeA)`=0, `pre(StartHeldA)`=거짓, `pre(StopHeldA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(NeedPressA)`=거짓, `pre(SkipA)`=거짓, `pre(StoppedA)`=거짓, `pre(MissedA)`=거짓, `pre(SchedHoldA)`=거짓, `pre(FaultA)`=NoFault, `pre(NeedResetA)`=거짓, `pre(ClearTimeA)`=0, `pre(HeatLowA)`=거짓, `pre(HotA)`=거짓, `pre(HotCapA)`=320, `pre(LampA)`=Waiting, `CarB`=NoCar, `pre(SunOnlyA)`=거짓, `pre(AuthAgeA)`=0, `pre(PrioA)`=거짓, `PrioBtnA`=거짓, `pre(PrioB)`=거짓, `PrioBtnB`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=참, `OfferA`=80, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S1323 | 두 커넥터에 우선이 걸려 있지 않고 우선 버튼도 누르지 않을 때: A는 태양광 모드, B는 보통 모드로 두 대 충전, 집 여유 40A, 남는 태양광 10A → 둘 다 10A (`HomeLimit`=500, `HomeLoad`=100, `CardId`=0, `ResetBtn`=거짓, `SolarSpare`=100, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=320, `MeasA`=0, `SchedOnA`=거짓, `SolarOnA`=참, `LeakA`=거짓, `TempA`=250, `pre(UserA)`=7, `pre(OwnerA)`=7, `pre(LockA)`=참, `pre(RelayA)`=참, `pre(OfferA)`=100, `pre(PausedA)`=거짓, `pre(PendingA)`=거짓, `pre(JoinLeftA)`=0, `pre(OverTimeA)`=0, `pre(LowerAgeA)`=5100, `pre(BeenOnA)`=참, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(LongRestA)`=거짓, `pre(RoomTimeA)`=0, `pre(SunTimeA)`=0, `pre(ShortTimeA)`=0, `pre(StartHeldA)`=거짓, `pre(StopHeldA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(NeedPressA)`=거짓, `pre(SkipA)`=거짓, `pre(StoppedA)`=거짓, `pre(MissedA)`=거짓, `pre(SchedHoldA)`=거짓, `pre(FaultA)`=NoFault, `pre(NeedResetA)`=거짓, `pre(ClearTimeA)`=0, `pre(HeatLowA)`=거짓, `pre(HotA)`=거짓, `pre(HotCapA)`=320, `pre(LampA)`=Charging, `CarB`=Request, `StartBtnB`=거짓, `StopBtnB`=거짓, `CableB`=320, `MeasB`=0, `SchedOnB`=거짓, `SolarOnB`=거짓, `LeakB`=거짓, `TempB`=250, `pre(UserB)`=9, `pre(OwnerB)`=9, `pre(LockB)`=참, `pre(RelayB)`=참, `pre(OfferB)`=100, `pre(PausedB)`=거짓, `pre(PendingB)`=거짓, `pre(JoinLeftB)`=0, `pre(OverTimeB)`=0, `pre(LowerAgeB)`=5100, `pre(BeenOnB)`=참, `pre(BeenFullB)`=거짓, `pre(RefillLeftB)`=0, `pre(LongRestB)`=거짓, `pre(RoomTimeB)`=0, `pre(SunTimeB)`=0, `pre(ShortTimeB)`=0, `pre(StartHeldB)`=거짓, `pre(StopHeldB)`=거짓, `pre(HoldLiveB)`=거짓, `pre(NeedPressB)`=거짓, `pre(SkipB)`=거짓, `pre(StoppedB)`=거짓, `pre(MissedB)`=거짓, `pre(SchedHoldB)`=거짓, `pre(FaultB)`=NoFault, `pre(NeedResetB)`=거짓, `pre(ClearTimeB)`=0, `pre(HeatLowB)`=거짓, `pre(HotB)`=거짓, `pre(HotCapB)`=320, `pre(LampB)`=Charging, `pre(SunOnlyA)`=거짓, `pre(AuthAgeA)`=0, `pre(SunOnlyB)`=거짓, `pre(AuthAgeB)`=0, `pre(PrioA)`=거짓, `PrioBtnA`=거짓, `pre(PrioB)`=거짓, `PrioBtnB`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=참, `RelayB`=참, `OfferA`=100, `OfferB`=100 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S1324 | 두 커넥터에 우선이 걸려 있지 않고 우선 버튼도 누르지 않을 때: A는 태양광 모드로 6A로 버틴 시간이 합쳐 10분, B는 보통 모드로 함께 6A를 받던 중 → A만 기다리고 B는 6.1A부터 혼자 받을 수 있는 최대까지 올린다 (`HomeLimit`=500, `HomeLoad`=100, `CardId`=0, `ResetBtn`=거짓, `SolarSpare`=0, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=320, `MeasA`=0, `SchedOnA`=거짓, `SolarOnA`=참, `LeakA`=거짓, `TempA`=250, `pre(UserA)`=7, `pre(OwnerA)`=7, `pre(LockA)`=참, `pre(RelayA)`=참, `pre(OfferA)`=60, `pre(PausedA)`=거짓, `pre(PendingA)`=거짓, `pre(JoinLeftA)`=0, `pre(OverTimeA)`=0, `pre(LowerAgeA)`=5100, `pre(BeenOnA)`=참, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(LongRestA)`=거짓, `pre(RoomTimeA)`=0, `pre(SunTimeA)`=0, `pre(ShortTimeA)`=600000, `pre(StartHeldA)`=거짓, `pre(StopHeldA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(NeedPressA)`=거짓, `pre(SkipA)`=거짓, `pre(StoppedA)`=거짓, `pre(MissedA)`=거짓, `pre(SchedHoldA)`=거짓, `pre(FaultA)`=NoFault, `pre(NeedResetA)`=거짓, `pre(ClearTimeA)`=0, `pre(HeatLowA)`=거짓, `pre(HotA)`=거짓, `pre(HotCapA)`=320, `pre(LampA)`=Charging, `CarB`=Request, `StartBtnB`=거짓, `StopBtnB`=거짓, `CableB`=320, `MeasB`=0, `SchedOnB`=거짓, `SolarOnB`=거짓, `LeakB`=거짓, `TempB`=250, `pre(UserB)`=9, `pre(OwnerB)`=9, `pre(LockB)`=참, `pre(RelayB)`=참, `pre(OfferB)`=60, `pre(PausedB)`=거짓, `pre(PendingB)`=거짓, `pre(JoinLeftB)`=0, `pre(OverTimeB)`=0, `pre(LowerAgeB)`=5100, `pre(BeenOnB)`=참, `pre(BeenFullB)`=거짓, `pre(RefillLeftB)`=0, `pre(LongRestB)`=거짓, `pre(RoomTimeB)`=0, `pre(SunTimeB)`=0, `pre(ShortTimeB)`=0, `pre(StartHeldB)`=거짓, `pre(StopHeldB)`=거짓, `pre(HoldLiveB)`=거짓, `pre(NeedPressB)`=거짓, `pre(SkipB)`=거짓, `pre(StoppedB)`=거짓, `pre(MissedB)`=거짓, `pre(SchedHoldB)`=거짓, `pre(FaultB)`=NoFault, `pre(NeedResetB)`=거짓, `pre(ClearTimeB)`=0, `pre(HeatLowB)`=거짓, `pre(HotB)`=거짓, `pre(HotCapB)`=320, `pre(LampB)`=Charging, `pre(SunOnlyA)`=거짓, `pre(AuthAgeA)`=0, `pre(SunOnlyB)`=거짓, `pre(AuthAgeB)`=0, `pre(PrioA)`=거짓, `PrioBtnA`=거짓, `pre(PrioB)`=거짓, `PrioBtnB`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=거짓, `LampA`=Waiting, `RelayB`=참, `OfferB`=61 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S1325 | 예약 23시~7시와 태양광 모드를 함께 켠 차, 밤 11시가 됨, 남는 태양광 0A, 집 여유 40A → 32A로 충전을 시작한다 (`HomeLimit`=500, `HomeLoad`=100, `CardId`=0, `ResetBtn`=거짓, `SolarSpare`=0, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=320, `MeasA`=0, `SchedOnA`=참, `SolarOnA`=참, `LeakA`=거짓, `TempA`=250, `pre(UserA)`=7, `pre(OwnerA)`=7, `pre(LockA)`=거짓, `pre(RelayA)`=거짓, `pre(OfferA)`=0, `pre(PausedA)`=거짓, `pre(PendingA)`=거짓, `pre(JoinLeftA)`=0, `pre(OverTimeA)`=0, `pre(LowerAgeA)`=5100, `pre(BeenOnA)`=거짓, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(LongRestA)`=거짓, `pre(RoomTimeA)`=0, `pre(SunTimeA)`=0, `pre(ShortTimeA)`=0, `pre(StartHeldA)`=거짓, `pre(StopHeldA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(NeedPressA)`=거짓, `pre(SkipA)`=거짓, `pre(StoppedA)`=거짓, `pre(MissedA)`=거짓, `pre(SchedHoldA)`=참, `pre(FaultA)`=NoFault, `pre(NeedResetA)`=거짓, `pre(ClearTimeA)`=0, `pre(HeatLowA)`=거짓, `pre(HotA)`=거짓, `pre(HotCapA)`=320, `pre(LampA)`=Waiting, `SchedStartA`=1380, `SchedEndA`=420, `CarB`=NoCar, `Clock`=1380, `pre(ClockHeld)`=1379, `pre(SunOnlyA)`=거짓, `pre(AuthAgeA)`=0, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=참, `OfferA`=320, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S1326 | 두 커넥터에 우선이 걸려 있지 않고 우선 버튼도 누르지 않을 때: 같은 차, 낮 12시, 남는 태양광 20A → 예약 시간 밖이라 충전하지 않고 "기다리는 중" (`HomeLimit`=500, `HomeLoad`=100, `CardId`=0, `ResetBtn`=거짓, `SolarSpare`=200, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=320, `MeasA`=0, `SchedOnA`=참, `SolarOnA`=참, `LeakA`=거짓, `TempA`=250, `pre(UserA)`=7, `pre(OwnerA)`=7, `pre(LockA)`=거짓, `pre(RelayA)`=거짓, `pre(OfferA)`=0, `pre(PausedA)`=거짓, `pre(PendingA)`=거짓, `pre(JoinLeftA)`=0, `pre(OverTimeA)`=0, `pre(LowerAgeA)`=5100, `pre(BeenOnA)`=거짓, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(LongRestA)`=거짓, `pre(RoomTimeA)`=0, `pre(SunTimeA)`=0, `pre(ShortTimeA)`=0, `pre(StartHeldA)`=거짓, `pre(StopHeldA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(NeedPressA)`=거짓, `pre(SkipA)`=거짓, `pre(StoppedA)`=거짓, `pre(MissedA)`=거짓, `pre(SchedHoldA)`=참, `pre(FaultA)`=NoFault, `pre(NeedResetA)`=거짓, `pre(ClearTimeA)`=0, `pre(HeatLowA)`=거짓, `pre(HotA)`=거짓, `pre(HotCapA)`=320, `pre(LampA)`=Waiting, `SchedStartA`=1380, `SchedEndA`=420, `CarB`=NoCar, `Clock`=720, `pre(ClockHeld)`=720, `pre(SunOnlyA)`=거짓, `pre(AuthAgeA)`=0, `pre(PrioA)`=거짓, `PrioBtnA`=거짓, `pre(PrioB)`=거짓, `PrioBtnB`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=거짓, `OfferA`=0, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S1327 | 두 커넥터에 우선이 걸려 있지 않고 우선 버튼도 누르지 않을 때: 두 대 모두 태양광 모드로 10A씩 충전 중(집 여유 40A) 남는 태양광이 0A가 됨 → 6A씩 버틴다 (`HomeLimit`=500, `HomeLoad`=100, `CardId`=0, `ResetBtn`=거짓, `SolarSpare`=0, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=320, `MeasA`=0, `SchedOnA`=거짓, `SolarOnA`=참, `LeakA`=거짓, `TempA`=250, `pre(UserA)`=7, `pre(OwnerA)`=7, `pre(LockA)`=참, `pre(RelayA)`=참, `pre(OfferA)`=100, `pre(PausedA)`=거짓, `pre(PendingA)`=거짓, `pre(JoinLeftA)`=0, `pre(OverTimeA)`=0, `pre(LowerAgeA)`=5100, `pre(BeenOnA)`=참, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(LongRestA)`=거짓, `pre(RoomTimeA)`=0, `pre(SunTimeA)`=0, `pre(ShortTimeA)`=0, `pre(StartHeldA)`=거짓, `pre(StopHeldA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(NeedPressA)`=거짓, `pre(SkipA)`=거짓, `pre(StoppedA)`=거짓, `pre(MissedA)`=거짓, `pre(SchedHoldA)`=거짓, `pre(FaultA)`=NoFault, `pre(NeedResetA)`=거짓, `pre(ClearTimeA)`=0, `pre(HeatLowA)`=거짓, `pre(HotA)`=거짓, `pre(HotCapA)`=320, `pre(LampA)`=Charging, `CarB`=Request, `StartBtnB`=거짓, `StopBtnB`=거짓, `CableB`=320, `MeasB`=0, `SchedOnB`=거짓, `SolarOnB`=참, `LeakB`=거짓, `TempB`=250, `pre(UserB)`=9, `pre(OwnerB)`=9, `pre(LockB)`=참, `pre(RelayB)`=참, `pre(OfferB)`=100, `pre(PausedB)`=거짓, `pre(PendingB)`=거짓, `pre(JoinLeftB)`=0, `pre(OverTimeB)`=0, `pre(LowerAgeB)`=5100, `pre(BeenOnB)`=참, `pre(BeenFullB)`=거짓, `pre(RefillLeftB)`=0, `pre(LongRestB)`=거짓, `pre(RoomTimeB)`=0, `pre(SunTimeB)`=0, `pre(ShortTimeB)`=0, `pre(StartHeldB)`=거짓, `pre(StopHeldB)`=거짓, `pre(HoldLiveB)`=거짓, `pre(NeedPressB)`=거짓, `pre(SkipB)`=거짓, `pre(StoppedB)`=거짓, `pre(MissedB)`=거짓, `pre(SchedHoldB)`=거짓, `pre(FaultB)`=NoFault, `pre(NeedResetB)`=거짓, `pre(ClearTimeB)`=0, `pre(HeatLowB)`=거짓, `pre(HotB)`=거짓, `pre(HotCapB)`=320, `pre(LampB)`=Charging, `pre(SunOnlyA)`=거짓, `pre(AuthAgeA)`=0, `pre(SunOnlyB)`=거짓, `pre(AuthAgeB)`=0, `pre(PrioA)`=거짓, `PrioBtnA`=거짓, `pre(PrioB)`=거짓, `PrioBtnB`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=참, `RelayB`=참, `OfferA`=60, `OfferB`=60, `ShortTimeA`=100, `ShortTimeB`=100 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S1328 | 두 커넥터에 우선이 걸려 있지 않고 우선 버튼도 누르지 않을 때: 두 대 모두 태양광 모드(집 여유 40A, 남는 태양광 10A), A는 합쳐 10분을 버텼고 B는 5분을 버팀 → A만 쉬고 B는 계속 충전한다 (`HomeLimit`=500, `HomeLoad`=100, `CardId`=0, `ResetBtn`=거짓, `SolarSpare`=100, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=320, `MeasA`=0, `SchedOnA`=거짓, `SolarOnA`=참, `LeakA`=거짓, `TempA`=250, `pre(UserA)`=7, `pre(OwnerA)`=7, `pre(LockA)`=참, `pre(RelayA)`=참, `pre(OfferA)`=60, `pre(PausedA)`=거짓, `pre(PendingA)`=거짓, `pre(JoinLeftA)`=0, `pre(OverTimeA)`=0, `pre(LowerAgeA)`=5100, `pre(BeenOnA)`=참, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(LongRestA)`=거짓, `pre(RoomTimeA)`=0, `pre(SunTimeA)`=0, `pre(ShortTimeA)`=600000, `pre(StartHeldA)`=거짓, `pre(StopHeldA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(NeedPressA)`=거짓, `pre(SkipA)`=거짓, `pre(StoppedA)`=거짓, `pre(MissedA)`=거짓, `pre(SchedHoldA)`=거짓, `pre(FaultA)`=NoFault, `pre(NeedResetA)`=거짓, `pre(ClearTimeA)`=0, `pre(HeatLowA)`=거짓, `pre(HotA)`=거짓, `pre(HotCapA)`=320, `pre(LampA)`=Charging, `CarB`=Request, `StartBtnB`=거짓, `StopBtnB`=거짓, `CableB`=320, `MeasB`=0, `SchedOnB`=거짓, `SolarOnB`=참, `LeakB`=거짓, `TempB`=250, `pre(UserB)`=9, `pre(OwnerB)`=9, `pre(LockB)`=참, `pre(RelayB)`=참, `pre(OfferB)`=60, `pre(PausedB)`=거짓, `pre(PendingB)`=거짓, `pre(JoinLeftB)`=0, `pre(OverTimeB)`=0, `pre(LowerAgeB)`=5100, `pre(BeenOnB)`=참, `pre(BeenFullB)`=거짓, `pre(RefillLeftB)`=0, `pre(LongRestB)`=거짓, `pre(RoomTimeB)`=0, `pre(SunTimeB)`=0, `pre(ShortTimeB)`=300000, `pre(StartHeldB)`=거짓, `pre(StopHeldB)`=거짓, `pre(HoldLiveB)`=거짓, `pre(NeedPressB)`=거짓, `pre(SkipB)`=거짓, `pre(StoppedB)`=거짓, `pre(MissedB)`=거짓, `pre(SchedHoldB)`=거짓, `pre(FaultB)`=NoFault, `pre(NeedResetB)`=거짓, `pre(ClearTimeB)`=0, `pre(HeatLowB)`=거짓, `pre(HotB)`=거짓, `pre(HotCapB)`=320, `pre(LampB)`=Charging, `pre(SunOnlyA)`=거짓, `pre(AuthAgeA)`=0, `pre(SunOnlyB)`=거짓, `pre(AuthAgeB)`=0, `pre(PrioA)`=거짓, `PrioBtnA`=거짓, `pre(PrioB)`=거짓, `PrioBtnB`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=거짓, `LampA`=Waiting, `RelayB`=참, `OfferB`=61 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S1329 | 두 커넥터에 우선이 걸려 있지 않고 우선 버튼도 누르지 않을 때: A가 태양광 모드로 10A 충전 중(집 여유 40A, 남는 태양광 10A), 태양광 모드인 B에서 카드를 대고 시작을 누름 → A는 10A 그대로, B는 "기다리는 중" (`HomeLimit`=500, `HomeLoad`=100, `CardId`=0, `ResetBtn`=거짓, `SolarSpare`=100, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=320, `MeasA`=0, `SchedOnA`=거짓, `SolarOnA`=참, `LeakA`=거짓, `TempA`=250, `pre(UserA)`=7, `pre(OwnerA)`=7, `pre(LockA)`=참, `pre(RelayA)`=참, `pre(OfferA)`=100, `pre(PausedA)`=거짓, `pre(PendingA)`=거짓, `pre(JoinLeftA)`=0, `pre(OverTimeA)`=0, `pre(LowerAgeA)`=5100, `pre(BeenOnA)`=참, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(LongRestA)`=거짓, `pre(RoomTimeA)`=0, `pre(SunTimeA)`=0, `pre(ShortTimeA)`=0, `pre(StartHeldA)`=거짓, `pre(StopHeldA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(NeedPressA)`=거짓, `pre(SkipA)`=거짓, `pre(StoppedA)`=거짓, `pre(MissedA)`=거짓, `pre(SchedHoldA)`=거짓, `pre(FaultA)`=NoFault, `pre(NeedResetA)`=거짓, `pre(ClearTimeA)`=0, `pre(HeatLowA)`=거짓, `pre(HotA)`=거짓, `pre(HotCapA)`=320, `pre(LampA)`=Charging, `CarB`=Request, `StartBtnB`=참, `StopBtnB`=거짓, `CableB`=320, `MeasB`=0, `SchedOnB`=거짓, `SolarOnB`=참, `LeakB`=거짓, `TempB`=250, `pre(UserB)`=0, `pre(OwnerB)`=0, `pre(LockB)`=거짓, `pre(RelayB)`=거짓, `pre(OfferB)`=0, `pre(PausedB)`=거짓, `pre(PendingB)`=거짓, `pre(JoinLeftB)`=0, `pre(OverTimeB)`=0, `pre(LowerAgeB)`=5100, `pre(BeenOnB)`=거짓, `pre(BeenFullB)`=거짓, `pre(RefillLeftB)`=0, `pre(LongRestB)`=거짓, `pre(RoomTimeB)`=0, `pre(SunTimeB)`=0, `pre(ShortTimeB)`=0, `pre(StartHeldB)`=거짓, `pre(StopHeldB)`=거짓, `pre(HoldLiveB)`=거짓, `pre(NeedPressB)`=거짓, `pre(SkipB)`=거짓, `pre(StoppedB)`=거짓, `pre(MissedB)`=거짓, `pre(SchedHoldB)`=거짓, `pre(FaultB)`=NoFault, `pre(NeedResetB)`=거짓, `pre(ClearTimeB)`=0, `pre(HeatLowB)`=거짓, `pre(HotB)`=거짓, `pre(HotCapB)`=320, `pre(LampB)`=Plugged, `pre(CardWait)`=7, `pre(CardAge)`=1000, `pre(CardHeld)`=0, `pre(SunOnlyA)`=거짓, `pre(AuthAgeA)`=0, `pre(SunOnlyB)`=거짓, `pre(AuthAgeB)`=0, `pre(PrioA)`=거짓, `PrioBtnA`=거짓, `pre(PrioB)`=거짓, `PrioBtnB`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=참, `OfferA`=100, `RelayB`=거짓, `LampB`=Waiting | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S1330 | 두 커넥터에 우선이 걸려 있지 않고 우선 버튼도 누르지 않을 때: 집 여유 10A, 남는 태양광 8A. 보통 모드 B가 10A로 충전 중에 태양광 모드 A에서 카드를 대고 시작을 누름 → A가 8A로 시작하고 B는 "기다리는 중" (`HomeLimit`=500, `HomeLoad`=400, `CardId`=0, `ResetBtn`=거짓, `SolarSpare`=80, `CarA`=Request, `StartBtnA`=참, `StopBtnA`=거짓, `CableA`=320, `MeasA`=0, `SchedOnA`=거짓, `SolarOnA`=참, `LeakA`=거짓, `TempA`=250, `pre(UserA)`=0, `pre(OwnerA)`=0, `pre(LockA)`=거짓, `pre(RelayA)`=거짓, `pre(OfferA)`=0, `pre(PausedA)`=거짓, `pre(PendingA)`=거짓, `pre(JoinLeftA)`=0, `pre(OverTimeA)`=0, `pre(LowerAgeA)`=5100, `pre(BeenOnA)`=거짓, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(LongRestA)`=거짓, `pre(RoomTimeA)`=0, `pre(SunTimeA)`=0, `pre(ShortTimeA)`=0, `pre(StartHeldA)`=거짓, `pre(StopHeldA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(NeedPressA)`=거짓, `pre(SkipA)`=거짓, `pre(StoppedA)`=거짓, `pre(MissedA)`=거짓, `pre(SchedHoldA)`=거짓, `pre(FaultA)`=NoFault, `pre(NeedResetA)`=거짓, `pre(ClearTimeA)`=0, `pre(HeatLowA)`=거짓, `pre(HotA)`=거짓, `pre(HotCapA)`=320, `pre(LampA)`=Plugged, `CarB`=Request, `StartBtnB`=거짓, `StopBtnB`=거짓, `CableB`=320, `MeasB`=0, `SchedOnB`=거짓, `SolarOnB`=거짓, `LeakB`=거짓, `TempB`=250, `pre(UserB)`=9, `pre(OwnerB)`=9, `pre(LockB)`=참, `pre(RelayB)`=참, `pre(OfferB)`=100, `pre(PausedB)`=거짓, `pre(PendingB)`=거짓, `pre(JoinLeftB)`=0, `pre(OverTimeB)`=0, `pre(LowerAgeB)`=5100, `pre(BeenOnB)`=참, `pre(BeenFullB)`=거짓, `pre(RefillLeftB)`=0, `pre(LongRestB)`=거짓, `pre(RoomTimeB)`=0, `pre(SunTimeB)`=0, `pre(ShortTimeB)`=0, `pre(StartHeldB)`=거짓, `pre(StopHeldB)`=거짓, `pre(HoldLiveB)`=거짓, `pre(NeedPressB)`=거짓, `pre(SkipB)`=거짓, `pre(StoppedB)`=거짓, `pre(MissedB)`=거짓, `pre(SchedHoldB)`=거짓, `pre(FaultB)`=NoFault, `pre(NeedResetB)`=거짓, `pre(ClearTimeB)`=0, `pre(HeatLowB)`=거짓, `pre(HotB)`=거짓, `pre(HotCapB)`=320, `pre(LampB)`=Charging, `pre(CardWait)`=7, `pre(CardAge)`=1000, `pre(CardHeld)`=0, `pre(SunOnlyA)`=거짓, `pre(AuthAgeA)`=0, `pre(SunOnlyB)`=거짓, `pre(AuthAgeB)`=0, `pre(PrioA)`=거짓, `PrioBtnA`=거짓, `pre(PrioB)`=거짓, `PrioBtnB`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=참, `OfferA`=80, `RelayB`=거짓, `LampB`=Waiting, `LockB`=참 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S1331 | 두 커넥터에 우선이 걸려 있지 않고 우선 버튼도 누르지 않을 때: 집 여유 10A, 남는 태양광 0A. 태양광 모드 A가 버티는 중이고 보통 모드 B도 충전 중 → 전의 규칙대로 5A씩 (`HomeLimit`=500, `HomeLoad`=400, `CardId`=0, `ResetBtn`=거짓, `SolarSpare`=0, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=320, `MeasA`=0, `SchedOnA`=거짓, `SolarOnA`=참, `LeakA`=거짓, `TempA`=250, `pre(UserA)`=7, `pre(OwnerA)`=7, `pre(LockA)`=참, `pre(RelayA)`=참, `pre(OfferA)`=60, `pre(PausedA)`=거짓, `pre(PendingA)`=거짓, `pre(JoinLeftA)`=0, `pre(OverTimeA)`=0, `pre(LowerAgeA)`=5100, `pre(BeenOnA)`=참, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(LongRestA)`=거짓, `pre(RoomTimeA)`=0, `pre(SunTimeA)`=0, `pre(ShortTimeA)`=60000, `pre(StartHeldA)`=거짓, `pre(StopHeldA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(NeedPressA)`=거짓, `pre(SkipA)`=거짓, `pre(StoppedA)`=거짓, `pre(MissedA)`=거짓, `pre(SchedHoldA)`=거짓, `pre(FaultA)`=NoFault, `pre(NeedResetA)`=거짓, `pre(ClearTimeA)`=0, `pre(HeatLowA)`=거짓, `pre(HotA)`=거짓, `pre(HotCapA)`=320, `pre(LampA)`=Charging, `CarB`=Request, `StartBtnB`=거짓, `StopBtnB`=거짓, `CableB`=320, `MeasB`=0, `SchedOnB`=거짓, `SolarOnB`=거짓, `LeakB`=거짓, `TempB`=250, `pre(UserB)`=9, `pre(OwnerB)`=9, `pre(LockB)`=참, `pre(RelayB)`=참, `pre(OfferB)`=60, `pre(PausedB)`=거짓, `pre(PendingB)`=거짓, `pre(JoinLeftB)`=0, `pre(OverTimeB)`=0, `pre(LowerAgeB)`=5100, `pre(BeenOnB)`=참, `pre(BeenFullB)`=거짓, `pre(RefillLeftB)`=0, `pre(LongRestB)`=거짓, `pre(RoomTimeB)`=0, `pre(SunTimeB)`=0, `pre(ShortTimeB)`=0, `pre(StartHeldB)`=거짓, `pre(StopHeldB)`=거짓, `pre(HoldLiveB)`=거짓, `pre(NeedPressB)`=거짓, `pre(SkipB)`=거짓, `pre(StoppedB)`=거짓, `pre(MissedB)`=거짓, `pre(SchedHoldB)`=거짓, `pre(FaultB)`=NoFault, `pre(NeedResetB)`=거짓, `pre(ClearTimeB)`=0, `pre(HeatLowB)`=거짓, `pre(HotB)`=거짓, `pre(HotCapB)`=320, `pre(LampB)`=Charging, `pre(SunOnlyA)`=거짓, `pre(AuthAgeA)`=0, `pre(SunOnlyB)`=거짓, `pre(AuthAgeB)`=0, `pre(PrioA)`=거짓, `PrioBtnA`=거짓, `pre(PrioB)`=거짓, `PrioBtnB`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=참, `OfferA`=50, `RelayB`=참, `OfferB`=50 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S1332 | 두 커넥터에 우선이 걸려 있지 않고 우선 버튼도 누르지 않을 때: 집 여유 10A, 남는 태양광 8A. 태양광 모드 A가 충전 중, 예약 23시~7시 안(6시)인 B는 충전하려 함 → A가 8A를 받고, B는 쉬며 '기다리는 중' (`HomeLimit`=500, `HomeLoad`=400, `CardId`=0, `ResetBtn`=거짓, `SolarSpare`=80, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=320, `MeasA`=0, `SchedOnA`=거짓, `SolarOnA`=참, `LeakA`=거짓, `TempA`=250, `pre(UserA)`=7, `pre(OwnerA)`=7, `pre(LockA)`=참, `pre(RelayA)`=참, `pre(OfferA)`=80, `pre(PausedA)`=거짓, `pre(PendingA)`=거짓, `pre(JoinLeftA)`=0, `pre(OverTimeA)`=0, `pre(LowerAgeA)`=5100, `pre(BeenOnA)`=참, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(LongRestA)`=거짓, `pre(RoomTimeA)`=0, `pre(SunTimeA)`=0, `pre(ShortTimeA)`=0, `pre(StartHeldA)`=거짓, `pre(StopHeldA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(NeedPressA)`=거짓, `pre(SkipA)`=거짓, `pre(StoppedA)`=거짓, `pre(MissedA)`=거짓, `pre(SchedHoldA)`=거짓, `pre(FaultA)`=NoFault, `pre(NeedResetA)`=거짓, `pre(ClearTimeA)`=0, `pre(HeatLowA)`=거짓, `pre(HotA)`=거짓, `pre(HotCapA)`=320, `pre(LampA)`=Charging, `CarB`=Request, `StartBtnB`=거짓, `StopBtnB`=거짓, `CableB`=320, `MeasB`=0, `SchedOnB`=참, `SolarOnB`=거짓, `LeakB`=거짓, `TempB`=250, `pre(UserB)`=9, `pre(OwnerB)`=9, `pre(LockB)`=참, `pre(RelayB)`=거짓, `pre(OfferB)`=0, `pre(PausedB)`=참, `pre(PendingB)`=거짓, `pre(JoinLeftB)`=0, `pre(OverTimeB)`=0, `pre(LowerAgeB)`=5100, `pre(BeenOnB)`=참, `pre(BeenFullB)`=거짓, `pre(RefillLeftB)`=0, `pre(LongRestB)`=거짓, `pre(RoomTimeB)`=0, `pre(SunTimeB)`=0, `pre(ShortTimeB)`=0, `pre(StartHeldB)`=거짓, `pre(StopHeldB)`=거짓, `pre(HoldLiveB)`=거짓, `pre(NeedPressB)`=거짓, `pre(SkipB)`=거짓, `pre(StoppedB)`=거짓, `pre(MissedB)`=거짓, `pre(SchedHoldB)`=거짓, `pre(FaultB)`=NoFault, `pre(NeedResetB)`=거짓, `pre(ClearTimeB)`=0, `pre(HeatLowB)`=거짓, `pre(HotB)`=거짓, `pre(HotCapB)`=320, `pre(LampB)`=Waiting, `SchedStartB`=1380, `SchedEndB`=420, `Clock`=360, `pre(ClockHeld)`=360, `pre(SunOnlyA)`=거짓, `pre(AuthAgeA)`=0, `pre(SunOnlyB)`=거짓, `pre(AuthAgeB)`=0, `pre(PrioA)`=거짓, `PrioBtnA`=거짓, `pre(PrioB)`=거짓, `PrioBtnB`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=참, `OfferA`=80, `RelayB`=거짓, `LampB`=Waiting | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S1333 | 두 커넥터에 우선이 걸려 있지 않고 우선 버튼도 누르지 않을 때: 집 여유 40A, 남는 태양광 10A. 태양광 모드 A와, 예약 시간 안이라 충전하는 B → 둘 다 10A (`HomeLimit`=500, `HomeLoad`=100, `CardId`=0, `ResetBtn`=거짓, `SolarSpare`=100, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=320, `MeasA`=0, `SchedOnA`=거짓, `SolarOnA`=참, `LeakA`=거짓, `TempA`=250, `pre(UserA)`=7, `pre(OwnerA)`=7, `pre(LockA)`=참, `pre(RelayA)`=참, `pre(OfferA)`=100, `pre(PausedA)`=거짓, `pre(PendingA)`=거짓, `pre(JoinLeftA)`=0, `pre(OverTimeA)`=0, `pre(LowerAgeA)`=5100, `pre(BeenOnA)`=참, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(LongRestA)`=거짓, `pre(RoomTimeA)`=0, `pre(SunTimeA)`=0, `pre(ShortTimeA)`=0, `pre(StartHeldA)`=거짓, `pre(StopHeldA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(NeedPressA)`=거짓, `pre(SkipA)`=거짓, `pre(StoppedA)`=거짓, `pre(MissedA)`=거짓, `pre(SchedHoldA)`=거짓, `pre(FaultA)`=NoFault, `pre(NeedResetA)`=거짓, `pre(ClearTimeA)`=0, `pre(HeatLowA)`=거짓, `pre(HotA)`=거짓, `pre(HotCapA)`=320, `pre(LampA)`=Charging, `CarB`=Request, `StartBtnB`=거짓, `StopBtnB`=거짓, `CableB`=320, `MeasB`=0, `SchedOnB`=참, `SolarOnB`=거짓, `LeakB`=거짓, `TempB`=250, `pre(UserB)`=9, `pre(OwnerB)`=9, `pre(LockB)`=참, `pre(RelayB)`=참, `pre(OfferB)`=100, `pre(PausedB)`=거짓, `pre(PendingB)`=거짓, `pre(JoinLeftB)`=0, `pre(OverTimeB)`=0, `pre(LowerAgeB)`=5100, `pre(BeenOnB)`=참, `pre(BeenFullB)`=거짓, `pre(RefillLeftB)`=0, `pre(LongRestB)`=거짓, `pre(RoomTimeB)`=0, `pre(SunTimeB)`=0, `pre(ShortTimeB)`=0, `pre(StartHeldB)`=거짓, `pre(StopHeldB)`=거짓, `pre(HoldLiveB)`=거짓, `pre(NeedPressB)`=거짓, `pre(SkipB)`=거짓, `pre(StoppedB)`=거짓, `pre(MissedB)`=거짓, `pre(SchedHoldB)`=거짓, `pre(FaultB)`=NoFault, `pre(NeedResetB)`=거짓, `pre(ClearTimeB)`=0, `pre(HeatLowB)`=거짓, `pre(HotB)`=거짓, `pre(HotCapB)`=320, `pre(LampB)`=Charging, `SchedStartB`=1380, `SchedEndB`=420, `Clock`=360, `pre(ClockHeld)`=360, `pre(SunOnlyA)`=거짓, `pre(AuthAgeA)`=0, `pre(SunOnlyB)`=거짓, `pre(AuthAgeB)`=0, `pre(PrioA)`=거짓, `PrioBtnA`=거짓, `pre(PrioB)`=거짓, `PrioBtnB`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=참, `OfferA`=100, `RelayB`=참, `OfferB`=100 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S1334 | 예약을 켜지 않은 태양광 모드 차가 카드를 댄 뒤 태양광이 모자라 한 번도 충전하지 못하고 기다리기만 한 지 24시간이 지남 → 인증과 요청이 지워지고 "꽂혀 있음" (`HomeLimit`=500, `HomeLoad`=100, `CardId`=0, `ResetBtn`=거짓, `SolarSpare`=0, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=320, `MeasA`=0, `SchedOnA`=거짓, `SolarOnA`=참, `LeakA`=거짓, `TempA`=250, `pre(UserA)`=7, `pre(OwnerA)`=7, `pre(LockA)`=거짓, `pre(RelayA)`=거짓, `pre(OfferA)`=0, `pre(PausedA)`=참, `pre(PendingA)`=거짓, `pre(JoinLeftA)`=0, `pre(OverTimeA)`=0, `pre(LowerAgeA)`=5100, `pre(BeenOnA)`=거짓, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(LongRestA)`=거짓, `pre(RoomTimeA)`=10000, `pre(SunTimeA)`=0, `pre(ShortTimeA)`=0, `pre(StartHeldA)`=거짓, `pre(StopHeldA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(NeedPressA)`=거짓, `pre(SkipA)`=거짓, `pre(StoppedA)`=거짓, `pre(MissedA)`=거짓, `pre(SchedHoldA)`=거짓, `pre(FaultA)`=NoFault, `pre(NeedResetA)`=거짓, `pre(ClearTimeA)`=0, `pre(HeatLowA)`=거짓, `pre(HotA)`=거짓, `pre(HotCapA)`=320, `pre(LampA)`=Waiting, `CarB`=NoCar, `pre(SunOnlyA)`=참, `pre(AuthAgeA)`=1440, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=거짓, `LampA`=Plugged, `UserA`=0, `PausedA`=거짓 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S1335 | 카드 7로 A는 충전 중이고 B는 차례를 기다리는 중(3초 남음)에 카드 7을 댐, 집 여유 40A → A만 멈추고 풀리며, B는 취소되지 않고 바로 충전을 시작한다 (`HomeLimit`=500, `HomeLoad`=100, `CardId`=7, `ResetBtn`=거짓, `SolarSpare`=0, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=320, `MeasA`=0, `SchedOnA`=거짓, `SolarOnA`=거짓, `LeakA`=거짓, `TempA`=250, `pre(UserA)`=7, `pre(OwnerA)`=7, `pre(LockA)`=참, `pre(RelayA)`=참, `pre(OfferA)`=320, `pre(PausedA)`=거짓, `pre(PendingA)`=거짓, `pre(JoinLeftA)`=0, `pre(OverTimeA)`=0, `pre(LowerAgeA)`=5100, `pre(BeenOnA)`=참, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(LongRestA)`=거짓, `pre(RoomTimeA)`=0, `pre(SunTimeA)`=0, `pre(ShortTimeA)`=0, `pre(StartHeldA)`=거짓, `pre(StopHeldA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(NeedPressA)`=거짓, `pre(SkipA)`=거짓, `pre(StoppedA)`=거짓, `pre(MissedA)`=거짓, `pre(SchedHoldA)`=거짓, `pre(FaultA)`=NoFault, `pre(NeedResetA)`=거짓, `pre(ClearTimeA)`=0, `pre(HeatLowA)`=거짓, `pre(HotA)`=거짓, `pre(HotCapA)`=320, `pre(LampA)`=Charging, `CarB`=Request, `StartBtnB`=거짓, `StopBtnB`=거짓, `CableB`=320, `MeasB`=0, `SchedOnB`=거짓, `SolarOnB`=거짓, `LeakB`=거짓, `TempB`=250, `pre(UserB)`=7, `pre(OwnerB)`=7, `pre(LockB)`=거짓, `pre(RelayB)`=거짓, `pre(OfferB)`=0, `pre(PausedB)`=거짓, `pre(PendingB)`=거짓, `pre(JoinLeftB)`=3000, `pre(OverTimeB)`=0, `pre(LowerAgeB)`=5100, `pre(BeenOnB)`=거짓, `pre(BeenFullB)`=거짓, `pre(RefillLeftB)`=0, `pre(LongRestB)`=거짓, `pre(RoomTimeB)`=0, `pre(SunTimeB)`=0, `pre(ShortTimeB)`=0, `pre(StartHeldB)`=거짓, `pre(StopHeldB)`=거짓, `pre(HoldLiveB)`=거짓, `pre(NeedPressB)`=거짓, `pre(SkipB)`=거짓, `pre(StoppedB)`=거짓, `pre(MissedB)`=거짓, `pre(SchedHoldB)`=거짓, `pre(FaultB)`=NoFault, `pre(NeedResetB)`=거짓, `pre(ClearTimeB)`=0, `pre(HeatLowB)`=거짓, `pre(HotB)`=거짓, `pre(HotCapB)`=320, `pre(LampB)`=Waiting, `pre(CardHeld)`=0, `pre(CardOff)`=0, `pre(CardWait)`=0, `pre(SunOnlyA)`=거짓, `pre(AuthAgeA)`=0, `pre(SunOnlyB)`=거짓, `pre(AuthAgeB)`=0, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=거짓, `LockA`=거짓, `UserA`=0, `RelayB`=참, `UserB`=7, `OfferB`=320 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S1336 | 두 커넥터에 우선이 걸려 있지 않고 우선 버튼도 누르지 않을 때: 두 대가 20A씩 충전 중(집 한도 50A), A가 21.5A, B가 18A를 쓰던 중 집 사용이 10A에서 15A로 늘어 한도를 넘음 → 바로 끊지 않고 17.5A로 낮춘다 (`HomeLimit`=500, `HomeLoad`=150, `CardId`=0, `ResetBtn`=거짓, `SolarSpare`=0, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=320, `MeasA`=215, `SchedOnA`=거짓, `SolarOnA`=거짓, `LeakA`=거짓, `TempA`=250, `pre(UserA)`=7, `pre(OwnerA)`=7, `pre(LockA)`=참, `pre(RelayA)`=참, `pre(OfferA)`=200, `pre(PausedA)`=거짓, `pre(PendingA)`=거짓, `pre(JoinLeftA)`=0, `pre(OverTimeA)`=0, `pre(LowerAgeA)`=5100, `pre(BeenOnA)`=참, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(LongRestA)`=거짓, `pre(RoomTimeA)`=0, `pre(SunTimeA)`=0, `pre(ShortTimeA)`=0, `pre(StartHeldA)`=거짓, `pre(StopHeldA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(NeedPressA)`=거짓, `pre(SkipA)`=거짓, `pre(StoppedA)`=거짓, `pre(MissedA)`=거짓, `pre(SchedHoldA)`=거짓, `pre(FaultA)`=NoFault, `pre(NeedResetA)`=거짓, `pre(ClearTimeA)`=0, `pre(HeatLowA)`=거짓, `pre(HotA)`=거짓, `pre(HotCapA)`=320, `pre(LampA)`=Charging, `CarB`=Request, `StartBtnB`=거짓, `StopBtnB`=거짓, `CableB`=320, `MeasB`=180, `SchedOnB`=거짓, `SolarOnB`=거짓, `LeakB`=거짓, `TempB`=250, `pre(UserB)`=9, `pre(OwnerB)`=9, `pre(LockB)`=참, `pre(RelayB)`=참, `pre(OfferB)`=200, `pre(PausedB)`=거짓, `pre(PendingB)`=거짓, `pre(JoinLeftB)`=0, `pre(OverTimeB)`=0, `pre(LowerAgeB)`=5100, `pre(BeenOnB)`=참, `pre(BeenFullB)`=거짓, `pre(RefillLeftB)`=0, `pre(LongRestB)`=거짓, `pre(RoomTimeB)`=0, `pre(SunTimeB)`=0, `pre(ShortTimeB)`=0, `pre(StartHeldB)`=거짓, `pre(StopHeldB)`=거짓, `pre(HoldLiveB)`=거짓, `pre(NeedPressB)`=거짓, `pre(SkipB)`=거짓, `pre(StoppedB)`=거짓, `pre(MissedB)`=거짓, `pre(SchedHoldB)`=거짓, `pre(FaultB)`=NoFault, `pre(NeedResetB)`=거짓, `pre(ClearTimeB)`=0, `pre(HeatLowB)`=거짓, `pre(HotB)`=거짓, `pre(HotCapB)`=320, `pre(LampB)`=Charging, `pre(SunOnlyA)`=거짓, `pre(AuthAgeA)`=0, `pre(SunOnlyB)`=거짓, `pre(AuthAgeB)`=0, `pre(PrioA)`=거짓, `PrioBtnA`=거짓, `pre(PrioB)`=거짓, `PrioBtnB`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=참, `OfferA`=175, `RelayB`=참, `OfferB`=175 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S1552 | 예약을 켜지 않은 태양광 모드 차가 한 번도 충전하지 못하고 해를 기다리던 중(카드를 댄 지 10시간) 남는 태양광은 8A로 60초 이어졌지만 집 여유가 5A뿐임 → 계속 "기다리는 중"이고, 이때부터 24시간 제한을 쓰지 않는다 (`HomeLimit`=500, `HomeLoad`=450, `CardId`=0, `ResetBtn`=거짓, `SolarSpare`=80, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=320, `MeasA`=0, `SchedOnA`=거짓, `SolarOnA`=참, `LeakA`=거짓, `TempA`=250, `pre(UserA)`=7, `pre(OwnerA)`=7, `pre(LockA)`=거짓, `pre(RelayA)`=거짓, `pre(OfferA)`=0, `pre(PausedA)`=참, `pre(PendingA)`=거짓, `pre(JoinLeftA)`=0, `pre(OverTimeA)`=0, `pre(LowerAgeA)`=5100, `pre(BeenOnA)`=거짓, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(LongRestA)`=거짓, `pre(RoomTimeA)`=0, `pre(SunTimeA)`=59900, `pre(ShortTimeA)`=0, `pre(StartHeldA)`=거짓, `pre(StopHeldA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(NeedPressA)`=거짓, `pre(SkipA)`=거짓, `pre(StoppedA)`=거짓, `pre(MissedA)`=거짓, `pre(SchedHoldA)`=거짓, `pre(FaultA)`=NoFault, `pre(NeedResetA)`=거짓, `pre(ClearTimeA)`=0, `pre(HeatLowA)`=거짓, `pre(SunOnlyA)`=참, `pre(AuthAgeA)`=600, `pre(HotA)`=거짓, `pre(HotCapA)`=320, `pre(LampA)`=Waiting, `CarB`=NoCar, `Clock`=600, `pre(ClockHeld)`=600, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=거짓, `LampA`=Waiting, `PausedA`=참, `UserA`=7, `SunOnlyA`=거짓, `AuthAgeA`=0 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S1553 | 두 커넥터에 우선이 걸려 있지 않고 우선 버튼도 누르지 않을 때: 같은 차, 카드를 댄 지 23시간, 남는 태양광 0A, 집 여유도 5A뿐임 → 태양광이 모자란 것으로 보아 24시간을 계속 센다 (`HomeLimit`=500, `HomeLoad`=450, `CardId`=0, `ResetBtn`=거짓, `SolarSpare`=0, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `CableA`=320, `MeasA`=0, `SchedOnA`=거짓, `SolarOnA`=참, `LeakA`=거짓, `TempA`=250, `pre(UserA)`=7, `pre(OwnerA)`=7, `pre(LockA)`=거짓, `pre(RelayA)`=거짓, `pre(OfferA)`=0, `pre(PausedA)`=참, `pre(PendingA)`=거짓, `pre(JoinLeftA)`=0, `pre(OverTimeA)`=0, `pre(LowerAgeA)`=5100, `pre(BeenOnA)`=거짓, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(LongRestA)`=거짓, `pre(RoomTimeA)`=0, `pre(SunTimeA)`=0, `pre(ShortTimeA)`=0, `pre(StartHeldA)`=거짓, `pre(StopHeldA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(NeedPressA)`=거짓, `pre(SkipA)`=거짓, `pre(StoppedA)`=거짓, `pre(MissedA)`=거짓, `pre(SchedHoldA)`=거짓, `pre(FaultA)`=NoFault, `pre(NeedResetA)`=거짓, `pre(ClearTimeA)`=0, `pre(HeatLowA)`=거짓, `pre(SunOnlyA)`=참, `pre(AuthAgeA)`=1380, `pre(HotA)`=거짓, `pre(HotCapA)`=320, `pre(LampA)`=Waiting, `CarB`=NoCar, `Clock`=600, `pre(ClockHeld)`=600, `pre(PrioA)`=거짓, `PrioBtnA`=거짓, `pre(PrioB)`=거짓, `PrioBtnB`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=거짓, `LampA`=Waiting, `UserA`=7, `SunOnlyA`=참, `AuthAgeA`=1380 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S1554 | 집 여유 40A, 케이블이 둘 다 32A인 두 대가 20A씩 충전 중 A의 우선 버튼을 누름 → B는 바로 10A로 낮아지고, A는 20A 그대로 있다가 1초 뒤부터 1초에 1A씩 올라간다(8초쯤 뒤 A 26.7A, B 13.3A) (`HomeLimit`=500, `HomeLoad`=100, `Clock`=720, `CardId`=0, `ResetBtn`=거짓, `SolarSpare`=0, `pre(ClockHeld)`=720, `pre(EvenTime)`=1100, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `PrioBtnA`=참, `CableA`=320, `MeasA`=200, `SchedOnA`=거짓, `SolarOnA`=거짓, `LeakA`=거짓, `TempA`=250, `pre(UserA)`=7, `pre(OwnerA)`=7, `pre(LockA)`=참, `pre(RelayA)`=참, `pre(OfferA)`=200, `pre(PausedA)`=거짓, `pre(PendingA)`=거짓, `pre(JoinLeftA)`=0, `pre(OverTimeA)`=0, `pre(LowerAgeA)`=5100, `pre(BeenOnA)`=참, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(LongRestA)`=거짓, `pre(RoomTimeA)`=0, `pre(SunTimeA)`=0, `pre(ShortTimeA)`=0, `pre(StartHeldA)`=거짓, `pre(StopHeldA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(NeedPressA)`=거짓, `pre(SkipA)`=거짓, `pre(StoppedA)`=거짓, `pre(MissedA)`=거짓, `pre(SchedHoldA)`=거짓, `pre(FaultA)`=NoFault, `pre(NeedResetA)`=거짓, `pre(ClearTimeA)`=0, `pre(HeatLowA)`=거짓, `pre(HotA)`=거짓, `pre(HotCapA)`=320, `pre(LampA)`=Charging, `pre(SunOnlyA)`=거짓, `pre(AuthAgeA)`=0, `pre(PrioA)`=거짓, `pre(PrioHeldA)`=거짓, `CarB`=Request, `StartBtnB`=거짓, `StopBtnB`=거짓, `PrioBtnB`=거짓, `CableB`=320, `MeasB`=200, `SchedOnB`=거짓, `SolarOnB`=거짓, `LeakB`=거짓, `TempB`=250, `pre(UserB)`=9, `pre(OwnerB)`=9, `pre(LockB)`=참, `pre(RelayB)`=참, `pre(OfferB)`=200, `pre(PausedB)`=거짓, `pre(PendingB)`=거짓, `pre(JoinLeftB)`=0, `pre(OverTimeB)`=0, `pre(LowerAgeB)`=5100, `pre(BeenOnB)`=참, `pre(BeenFullB)`=거짓, `pre(RefillLeftB)`=0, `pre(LongRestB)`=거짓, `pre(RoomTimeB)`=0, `pre(SunTimeB)`=0, `pre(ShortTimeB)`=0, `pre(StartHeldB)`=거짓, `pre(StopHeldB)`=거짓, `pre(HoldLiveB)`=거짓, `pre(NeedPressB)`=거짓, `pre(SkipB)`=거짓, `pre(StoppedB)`=거짓, `pre(MissedB)`=거짓, `pre(SchedHoldB)`=거짓, `pre(FaultB)`=NoFault, `pre(NeedResetB)`=거짓, `pre(ClearTimeB)`=0, `pre(HeatLowB)`=거짓, `pre(HotB)`=거짓, `pre(HotCapB)`=320, `pre(LampB)`=Charging, `pre(SunOnlyB)`=거짓, `pre(AuthAgeB)`=0, `pre(PrioB)`=거짓, `pre(PrioHeldB)`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `PrioA`=참, `OfferA`=200, `OfferB`=100, `RelayA`=참, `RelayB`=참 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S1555 | A에 우선이 걸려 A 26.7A, B 13.3A로 충전 중(집 여유 40A) → 그대로 계속한다 (`HomeLimit`=500, `HomeLoad`=100, `Clock`=720, `CardId`=0, `ResetBtn`=거짓, `SolarSpare`=0, `pre(ClockHeld)`=720, `pre(EvenTime)`=1100, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `PrioBtnA`=거짓, `CableA`=320, `MeasA`=267, `SchedOnA`=거짓, `SolarOnA`=거짓, `LeakA`=거짓, `TempA`=250, `pre(UserA)`=7, `pre(OwnerA)`=7, `pre(LockA)`=참, `pre(RelayA)`=참, `pre(OfferA)`=267, `pre(PausedA)`=거짓, `pre(PendingA)`=거짓, `pre(JoinLeftA)`=0, `pre(OverTimeA)`=0, `pre(LowerAgeA)`=5100, `pre(BeenOnA)`=참, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(LongRestA)`=거짓, `pre(RoomTimeA)`=0, `pre(SunTimeA)`=0, `pre(ShortTimeA)`=0, `pre(StartHeldA)`=거짓, `pre(StopHeldA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(NeedPressA)`=거짓, `pre(SkipA)`=거짓, `pre(StoppedA)`=거짓, `pre(MissedA)`=거짓, `pre(SchedHoldA)`=거짓, `pre(FaultA)`=NoFault, `pre(NeedResetA)`=거짓, `pre(ClearTimeA)`=0, `pre(HeatLowA)`=거짓, `pre(HotA)`=거짓, `pre(HotCapA)`=320, `pre(LampA)`=Charging, `pre(SunOnlyA)`=거짓, `pre(AuthAgeA)`=0, `pre(PrioA)`=참, `pre(PrioHeldA)`=거짓, `CarB`=Request, `StartBtnB`=거짓, `StopBtnB`=거짓, `PrioBtnB`=거짓, `CableB`=320, `MeasB`=133, `SchedOnB`=거짓, `SolarOnB`=거짓, `LeakB`=거짓, `TempB`=250, `pre(UserB)`=9, `pre(OwnerB)`=9, `pre(LockB)`=참, `pre(RelayB)`=참, `pre(OfferB)`=133, `pre(PausedB)`=거짓, `pre(PendingB)`=거짓, `pre(JoinLeftB)`=0, `pre(OverTimeB)`=0, `pre(LowerAgeB)`=5100, `pre(BeenOnB)`=참, `pre(BeenFullB)`=거짓, `pre(RefillLeftB)`=0, `pre(LongRestB)`=거짓, `pre(RoomTimeB)`=0, `pre(SunTimeB)`=0, `pre(ShortTimeB)`=0, `pre(StartHeldB)`=거짓, `pre(StopHeldB)`=거짓, `pre(HoldLiveB)`=거짓, `pre(NeedPressB)`=거짓, `pre(SkipB)`=거짓, `pre(StoppedB)`=거짓, `pre(MissedB)`=거짓, `pre(SchedHoldB)`=거짓, `pre(FaultB)`=NoFault, `pre(NeedResetB)`=거짓, `pre(ClearTimeB)`=0, `pre(HeatLowB)`=거짓, `pre(HotB)`=거짓, `pre(HotCapB)`=320, `pre(LampB)`=Charging, `pre(SunOnlyB)`=거짓, `pre(AuthAgeB)`=0, `pre(PrioB)`=거짓, `pre(PrioHeldB)`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `PrioA`=참, `OfferA`=267, `OfferB`=133 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S1556 | 집 여유 40A, A는 16A 케이블, B는 32A 케이블이고 A에 우선이 걸려 16A씩 충전 중 → A는 케이블 때문에 16A 그대로이고 B는 16.1A로 올라간다(24A까지) (`HomeLimit`=500, `HomeLoad`=100, `Clock`=720, `CardId`=0, `ResetBtn`=거짓, `SolarSpare`=0, `pre(ClockHeld)`=720, `pre(EvenTime)`=1100, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `PrioBtnA`=거짓, `CableA`=160, `MeasA`=160, `SchedOnA`=거짓, `SolarOnA`=거짓, `LeakA`=거짓, `TempA`=250, `pre(UserA)`=7, `pre(OwnerA)`=7, `pre(LockA)`=참, `pre(RelayA)`=참, `pre(OfferA)`=160, `pre(PausedA)`=거짓, `pre(PendingA)`=거짓, `pre(JoinLeftA)`=0, `pre(OverTimeA)`=0, `pre(LowerAgeA)`=5100, `pre(BeenOnA)`=참, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(LongRestA)`=거짓, `pre(RoomTimeA)`=0, `pre(SunTimeA)`=0, `pre(ShortTimeA)`=0, `pre(StartHeldA)`=거짓, `pre(StopHeldA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(NeedPressA)`=거짓, `pre(SkipA)`=거짓, `pre(StoppedA)`=거짓, `pre(MissedA)`=거짓, `pre(SchedHoldA)`=거짓, `pre(FaultA)`=NoFault, `pre(NeedResetA)`=거짓, `pre(ClearTimeA)`=0, `pre(HeatLowA)`=거짓, `pre(HotA)`=거짓, `pre(HotCapA)`=320, `pre(LampA)`=Charging, `pre(SunOnlyA)`=거짓, `pre(AuthAgeA)`=0, `pre(PrioA)`=참, `pre(PrioHeldA)`=거짓, `CarB`=Request, `StartBtnB`=거짓, `StopBtnB`=거짓, `PrioBtnB`=거짓, `CableB`=320, `MeasB`=160, `SchedOnB`=거짓, `SolarOnB`=거짓, `LeakB`=거짓, `TempB`=250, `pre(UserB)`=9, `pre(OwnerB)`=9, `pre(LockB)`=참, `pre(RelayB)`=참, `pre(OfferB)`=160, `pre(PausedB)`=거짓, `pre(PendingB)`=거짓, `pre(JoinLeftB)`=0, `pre(OverTimeB)`=0, `pre(LowerAgeB)`=5100, `pre(BeenOnB)`=참, `pre(BeenFullB)`=거짓, `pre(RefillLeftB)`=0, `pre(LongRestB)`=거짓, `pre(RoomTimeB)`=0, `pre(SunTimeB)`=0, `pre(ShortTimeB)`=0, `pre(StartHeldB)`=거짓, `pre(StopHeldB)`=거짓, `pre(HoldLiveB)`=거짓, `pre(NeedPressB)`=거짓, `pre(SkipB)`=거짓, `pre(StoppedB)`=거짓, `pre(MissedB)`=거짓, `pre(SchedHoldB)`=거짓, `pre(FaultB)`=NoFault, `pre(NeedResetB)`=거짓, `pre(ClearTimeB)`=0, `pre(HeatLowB)`=거짓, `pre(HotB)`=거짓, `pre(HotCapB)`=320, `pre(LampB)`=Charging, `pre(SunOnlyB)`=거짓, `pre(AuthAgeB)`=0, `pre(PrioB)`=거짓, `pre(PrioHeldB)`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `PrioA`=참, `OfferA`=160, `OfferB`=161 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S1557 | 집 여유 17A로 두 대가 8.5A씩 충전 중 A의 우선 버튼을 누름 → B는 "기다리는 중"으로 쉬고(잠금은 그대로) A는 8.6A부터 17A까지 올라간다 (`HomeLimit`=500, `HomeLoad`=330, `Clock`=720, `CardId`=0, `ResetBtn`=거짓, `SolarSpare`=0, `pre(ClockHeld)`=720, `pre(EvenTime)`=1100, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `PrioBtnA`=참, `CableA`=320, `MeasA`=85, `SchedOnA`=거짓, `SolarOnA`=거짓, `LeakA`=거짓, `TempA`=250, `pre(UserA)`=7, `pre(OwnerA)`=7, `pre(LockA)`=참, `pre(RelayA)`=참, `pre(OfferA)`=85, `pre(PausedA)`=거짓, `pre(PendingA)`=거짓, `pre(JoinLeftA)`=0, `pre(OverTimeA)`=0, `pre(LowerAgeA)`=5100, `pre(BeenOnA)`=참, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(LongRestA)`=거짓, `pre(RoomTimeA)`=0, `pre(SunTimeA)`=0, `pre(ShortTimeA)`=0, `pre(StartHeldA)`=거짓, `pre(StopHeldA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(NeedPressA)`=거짓, `pre(SkipA)`=거짓, `pre(StoppedA)`=거짓, `pre(MissedA)`=거짓, `pre(SchedHoldA)`=거짓, `pre(FaultA)`=NoFault, `pre(NeedResetA)`=거짓, `pre(ClearTimeA)`=0, `pre(HeatLowA)`=거짓, `pre(HotA)`=거짓, `pre(HotCapA)`=320, `pre(LampA)`=Charging, `pre(SunOnlyA)`=거짓, `pre(AuthAgeA)`=0, `pre(PrioA)`=거짓, `pre(PrioHeldA)`=거짓, `CarB`=Request, `StartBtnB`=거짓, `StopBtnB`=거짓, `PrioBtnB`=거짓, `CableB`=320, `MeasB`=85, `SchedOnB`=거짓, `SolarOnB`=거짓, `LeakB`=거짓, `TempB`=250, `pre(UserB)`=9, `pre(OwnerB)`=9, `pre(LockB)`=참, `pre(RelayB)`=참, `pre(OfferB)`=85, `pre(PausedB)`=거짓, `pre(PendingB)`=거짓, `pre(JoinLeftB)`=0, `pre(OverTimeB)`=0, `pre(LowerAgeB)`=5100, `pre(BeenOnB)`=참, `pre(BeenFullB)`=거짓, `pre(RefillLeftB)`=0, `pre(LongRestB)`=거짓, `pre(RoomTimeB)`=0, `pre(SunTimeB)`=0, `pre(ShortTimeB)`=0, `pre(StartHeldB)`=거짓, `pre(StopHeldB)`=거짓, `pre(HoldLiveB)`=거짓, `pre(NeedPressB)`=거짓, `pre(SkipB)`=거짓, `pre(StoppedB)`=거짓, `pre(MissedB)`=거짓, `pre(SchedHoldB)`=거짓, `pre(FaultB)`=NoFault, `pre(NeedResetB)`=거짓, `pre(ClearTimeB)`=0, `pre(HeatLowB)`=거짓, `pre(HotB)`=거짓, `pre(HotCapB)`=320, `pre(LampB)`=Charging, `pre(SunOnlyB)`=거짓, `pre(AuthAgeB)`=0, `pre(PrioB)`=거짓, `pre(PrioHeldB)`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `PrioA`=참, `RelayA`=참, `OfferA`=86, `RelayB`=거짓, `LampB`=Waiting, `LockB`=참 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S1558 | 집 여유가 딱 18A이고 A에 우선이 걸려 A 12A, B 6A로 충전 중 → 둘 다 그대로 계속 충전한다 (`HomeLimit`=500, `HomeLoad`=320, `Clock`=720, `CardId`=0, `ResetBtn`=거짓, `SolarSpare`=0, `pre(ClockHeld)`=720, `pre(EvenTime)`=1100, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `PrioBtnA`=거짓, `CableA`=320, `MeasA`=120, `SchedOnA`=거짓, `SolarOnA`=거짓, `LeakA`=거짓, `TempA`=250, `pre(UserA)`=7, `pre(OwnerA)`=7, `pre(LockA)`=참, `pre(RelayA)`=참, `pre(OfferA)`=120, `pre(PausedA)`=거짓, `pre(PendingA)`=거짓, `pre(JoinLeftA)`=0, `pre(OverTimeA)`=0, `pre(LowerAgeA)`=5100, `pre(BeenOnA)`=참, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(LongRestA)`=거짓, `pre(RoomTimeA)`=0, `pre(SunTimeA)`=0, `pre(ShortTimeA)`=0, `pre(StartHeldA)`=거짓, `pre(StopHeldA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(NeedPressA)`=거짓, `pre(SkipA)`=거짓, `pre(StoppedA)`=거짓, `pre(MissedA)`=거짓, `pre(SchedHoldA)`=거짓, `pre(FaultA)`=NoFault, `pre(NeedResetA)`=거짓, `pre(ClearTimeA)`=0, `pre(HeatLowA)`=거짓, `pre(HotA)`=거짓, `pre(HotCapA)`=320, `pre(LampA)`=Charging, `pre(SunOnlyA)`=거짓, `pre(AuthAgeA)`=0, `pre(PrioA)`=참, `pre(PrioHeldA)`=거짓, `CarB`=Request, `StartBtnB`=거짓, `StopBtnB`=거짓, `PrioBtnB`=거짓, `CableB`=320, `MeasB`=60, `SchedOnB`=거짓, `SolarOnB`=거짓, `LeakB`=거짓, `TempB`=250, `pre(UserB)`=9, `pre(OwnerB)`=9, `pre(LockB)`=참, `pre(RelayB)`=참, `pre(OfferB)`=60, `pre(PausedB)`=거짓, `pre(PendingB)`=거짓, `pre(JoinLeftB)`=0, `pre(OverTimeB)`=0, `pre(LowerAgeB)`=5100, `pre(BeenOnB)`=참, `pre(BeenFullB)`=거짓, `pre(RefillLeftB)`=0, `pre(LongRestB)`=거짓, `pre(RoomTimeB)`=0, `pre(SunTimeB)`=0, `pre(ShortTimeB)`=0, `pre(StartHeldB)`=거짓, `pre(StopHeldB)`=거짓, `pre(HoldLiveB)`=거짓, `pre(NeedPressB)`=거짓, `pre(SkipB)`=거짓, `pre(StoppedB)`=거짓, `pre(MissedB)`=거짓, `pre(SchedHoldB)`=거짓, `pre(FaultB)`=NoFault, `pre(NeedResetB)`=거짓, `pre(ClearTimeB)`=0, `pre(HeatLowB)`=거짓, `pre(HotB)`=거짓, `pre(HotCapB)`=320, `pre(LampB)`=Charging, `pre(SunOnlyB)`=거짓, `pre(AuthAgeB)`=0, `pre(PrioB)`=거짓, `pre(PrioHeldB)`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `RelayA`=참, `OfferA`=120, `RelayB`=참, `OfferB`=60 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S1559 | 낮 12시, 예약(23시~7시)을 기다리던 차(카드 인증됨, 옆은 빔)의 우선 버튼을 카드 없이 누름 → 예약 시간 밖이어도 바로 32A로 충전을 시작하고 잠근다 (`HomeLimit`=500, `HomeLoad`=100, `Clock`=720, `CardId`=0, `ResetBtn`=거짓, `SolarSpare`=0, `pre(ClockHeld)`=720, `pre(EvenTime)`=1100, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `PrioBtnA`=참, `CableA`=320, `MeasA`=0, `SchedOnA`=참, `SolarOnA`=거짓, `LeakA`=거짓, `TempA`=250, `SchedStartA`=1380, `SchedEndA`=420, `pre(UserA)`=7, `pre(OwnerA)`=7, `pre(LockA)`=거짓, `pre(RelayA)`=거짓, `pre(OfferA)`=0, `pre(PausedA)`=거짓, `pre(PendingA)`=거짓, `pre(JoinLeftA)`=0, `pre(OverTimeA)`=0, `pre(LowerAgeA)`=5100, `pre(BeenOnA)`=거짓, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(LongRestA)`=거짓, `pre(RoomTimeA)`=0, `pre(SunTimeA)`=0, `pre(ShortTimeA)`=0, `pre(StartHeldA)`=거짓, `pre(StopHeldA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(NeedPressA)`=거짓, `pre(SkipA)`=거짓, `pre(StoppedA)`=거짓, `pre(MissedA)`=거짓, `pre(SchedHoldA)`=참, `pre(FaultA)`=NoFault, `pre(NeedResetA)`=거짓, `pre(ClearTimeA)`=0, `pre(HeatLowA)`=거짓, `pre(HotA)`=거짓, `pre(HotCapA)`=320, `pre(LampA)`=Waiting, `pre(SunOnlyA)`=거짓, `pre(AuthAgeA)`=0, `pre(PrioA)`=거짓, `pre(PrioHeldA)`=거짓, `CarB`=NoCar, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `PrioA`=참, `RelayA`=참, `OfferA`=320, `LampA`=Charging, `LockA`=참 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S1560 | 낮 12시, 예약 시간 밖에서 우선으로 충전 중인 차의 우선 버튼을 다시 누름 → 우선이 풀리고 바로 끊기며, 잠근 채 "기다리는 중"으로 23시를 기다린다 (`HomeLimit`=500, `HomeLoad`=100, `Clock`=720, `CardId`=0, `ResetBtn`=거짓, `SolarSpare`=0, `pre(ClockHeld)`=720, `pre(EvenTime)`=1100, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `PrioBtnA`=참, `CableA`=320, `MeasA`=320, `SchedOnA`=참, `SolarOnA`=거짓, `LeakA`=거짓, `TempA`=250, `SchedStartA`=1380, `SchedEndA`=420, `pre(UserA)`=7, `pre(OwnerA)`=7, `pre(LockA)`=참, `pre(RelayA)`=참, `pre(OfferA)`=320, `pre(PausedA)`=거짓, `pre(PendingA)`=거짓, `pre(JoinLeftA)`=0, `pre(OverTimeA)`=0, `pre(LowerAgeA)`=5100, `pre(BeenOnA)`=참, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(LongRestA)`=거짓, `pre(RoomTimeA)`=0, `pre(SunTimeA)`=0, `pre(ShortTimeA)`=0, `pre(StartHeldA)`=거짓, `pre(StopHeldA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(NeedPressA)`=거짓, `pre(SkipA)`=거짓, `pre(StoppedA)`=거짓, `pre(MissedA)`=거짓, `pre(SchedHoldA)`=거짓, `pre(FaultA)`=NoFault, `pre(NeedResetA)`=거짓, `pre(ClearTimeA)`=0, `pre(HeatLowA)`=거짓, `pre(HotA)`=거짓, `pre(HotCapA)`=320, `pre(LampA)`=Charging, `pre(SunOnlyA)`=거짓, `pre(AuthAgeA)`=0, `pre(PrioA)`=참, `pre(PrioHeldA)`=거짓, `CarB`=NoCar, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `PrioA`=거짓, `RelayA`=거짓, `LampA`=Waiting, `LockA`=참 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S1561 | A에 우선이 걸려 A 26.7A, B 13.3A로 충전 중(집 여유 40A) B의 우선 버튼을 누름 → 우선이 B로 옮겨 가고 A는 풀린다. A는 바로 6.6A로 낮아지고, B는 13.3A로 있다가 1초 뒤부터 올라간다(15초쯤 뒤 B 26.7A, A 13.3A) (`HomeLimit`=500, `HomeLoad`=100, `Clock`=720, `CardId`=0, `ResetBtn`=거짓, `SolarSpare`=0, `pre(ClockHeld)`=720, `pre(EvenTime)`=0, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `PrioBtnA`=거짓, `CableA`=320, `MeasA`=267, `SchedOnA`=거짓, `SolarOnA`=거짓, `LeakA`=거짓, `TempA`=250, `pre(UserA)`=7, `pre(OwnerA)`=7, `pre(LockA)`=참, `pre(RelayA)`=참, `pre(OfferA)`=267, `pre(PausedA)`=거짓, `pre(PendingA)`=거짓, `pre(JoinLeftA)`=0, `pre(OverTimeA)`=0, `pre(LowerAgeA)`=5100, `pre(BeenOnA)`=참, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(LongRestA)`=거짓, `pre(RoomTimeA)`=0, `pre(SunTimeA)`=0, `pre(ShortTimeA)`=0, `pre(StartHeldA)`=거짓, `pre(StopHeldA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(NeedPressA)`=거짓, `pre(SkipA)`=거짓, `pre(StoppedA)`=거짓, `pre(MissedA)`=거짓, `pre(SchedHoldA)`=거짓, `pre(FaultA)`=NoFault, `pre(NeedResetA)`=거짓, `pre(ClearTimeA)`=0, `pre(HeatLowA)`=거짓, `pre(HotA)`=거짓, `pre(HotCapA)`=320, `pre(LampA)`=Charging, `pre(SunOnlyA)`=거짓, `pre(AuthAgeA)`=0, `pre(PrioA)`=참, `pre(PrioHeldA)`=거짓, `CarB`=Request, `StartBtnB`=거짓, `StopBtnB`=거짓, `PrioBtnB`=참, `CableB`=320, `MeasB`=133, `SchedOnB`=거짓, `SolarOnB`=거짓, `LeakB`=거짓, `TempB`=250, `pre(UserB)`=9, `pre(OwnerB)`=9, `pre(LockB)`=참, `pre(RelayB)`=참, `pre(OfferB)`=133, `pre(PausedB)`=거짓, `pre(PendingB)`=거짓, `pre(JoinLeftB)`=0, `pre(OverTimeB)`=0, `pre(LowerAgeB)`=5100, `pre(BeenOnB)`=참, `pre(BeenFullB)`=거짓, `pre(RefillLeftB)`=0, `pre(LongRestB)`=거짓, `pre(RoomTimeB)`=0, `pre(SunTimeB)`=0, `pre(ShortTimeB)`=0, `pre(StartHeldB)`=거짓, `pre(StopHeldB)`=거짓, `pre(HoldLiveB)`=거짓, `pre(NeedPressB)`=거짓, `pre(SkipB)`=거짓, `pre(StoppedB)`=거짓, `pre(MissedB)`=거짓, `pre(SchedHoldB)`=거짓, `pre(FaultB)`=NoFault, `pre(NeedResetB)`=거짓, `pre(ClearTimeB)`=0, `pre(HeatLowB)`=거짓, `pre(HotB)`=거짓, `pre(HotCapB)`=320, `pre(LampB)`=Charging, `pre(SunOnlyB)`=거짓, `pre(AuthAgeB)`=0, `pre(PrioB)`=거짓, `pre(PrioHeldB)`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `PrioA`=거짓, `PrioB`=참, `OfferA`=66, `OfferB`=133 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S1562 | A에 우선이 걸려 A 26.7A, B 13.3A로 충전 중 A의 차가 다 참 → A의 우선이 저절로 풀리고 "완료"를 표시하며, B는 13.4A부터 올라간다 (`HomeLimit`=500, `HomeLoad`=100, `Clock`=720, `CardId`=0, `ResetBtn`=거짓, `SolarSpare`=0, `pre(ClockHeld)`=720, `pre(EvenTime)`=1100, `CarA`=Full, `StartBtnA`=거짓, `StopBtnA`=거짓, `PrioBtnA`=거짓, `CableA`=320, `MeasA`=267, `SchedOnA`=거짓, `SolarOnA`=거짓, `LeakA`=거짓, `TempA`=250, `pre(UserA)`=7, `pre(OwnerA)`=7, `pre(LockA)`=참, `pre(RelayA)`=참, `pre(OfferA)`=267, `pre(PausedA)`=거짓, `pre(PendingA)`=거짓, `pre(JoinLeftA)`=0, `pre(OverTimeA)`=0, `pre(LowerAgeA)`=5100, `pre(BeenOnA)`=참, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(LongRestA)`=거짓, `pre(RoomTimeA)`=0, `pre(SunTimeA)`=0, `pre(ShortTimeA)`=0, `pre(StartHeldA)`=거짓, `pre(StopHeldA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(NeedPressA)`=거짓, `pre(SkipA)`=거짓, `pre(StoppedA)`=거짓, `pre(MissedA)`=거짓, `pre(SchedHoldA)`=거짓, `pre(FaultA)`=NoFault, `pre(NeedResetA)`=거짓, `pre(ClearTimeA)`=0, `pre(HeatLowA)`=거짓, `pre(HotA)`=거짓, `pre(HotCapA)`=320, `pre(LampA)`=Charging, `pre(SunOnlyA)`=거짓, `pre(AuthAgeA)`=0, `pre(PrioA)`=참, `pre(PrioHeldA)`=거짓, `CarB`=Request, `StartBtnB`=거짓, `StopBtnB`=거짓, `PrioBtnB`=거짓, `CableB`=320, `MeasB`=133, `SchedOnB`=거짓, `SolarOnB`=거짓, `LeakB`=거짓, `TempB`=250, `pre(UserB)`=9, `pre(OwnerB)`=9, `pre(LockB)`=참, `pre(RelayB)`=참, `pre(OfferB)`=133, `pre(PausedB)`=거짓, `pre(PendingB)`=거짓, `pre(JoinLeftB)`=0, `pre(OverTimeB)`=0, `pre(LowerAgeB)`=5100, `pre(BeenOnB)`=참, `pre(BeenFullB)`=거짓, `pre(RefillLeftB)`=0, `pre(LongRestB)`=거짓, `pre(RoomTimeB)`=0, `pre(SunTimeB)`=0, `pre(ShortTimeB)`=0, `pre(StartHeldB)`=거짓, `pre(StopHeldB)`=거짓, `pre(HoldLiveB)`=거짓, `pre(NeedPressB)`=거짓, `pre(SkipB)`=거짓, `pre(StoppedB)`=거짓, `pre(MissedB)`=거짓, `pre(SchedHoldB)`=거짓, `pre(FaultB)`=NoFault, `pre(NeedResetB)`=거짓, `pre(ClearTimeB)`=0, `pre(HeatLowB)`=거짓, `pre(HotB)`=거짓, `pre(HotCapB)`=320, `pre(LampB)`=Charging, `pre(SunOnlyB)`=거짓, `pre(AuthAgeB)`=0, `pre(PrioB)`=거짓, `pre(PrioHeldB)`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `PrioA`=거짓, `RelayA`=거짓, `LampA`=Done, `OfferB`=134 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S1563 | 태양광 모드의 차가 해가 없어(남는 태양광 0A) 1분째 쉬는 중(집 여유 40A, 옆은 빔) 우선 버튼을 누름 → 해를 기다리지 않고 바로 32A로 충전한다 (`HomeLimit`=500, `HomeLoad`=100, `Clock`=720, `CardId`=0, `ResetBtn`=거짓, `SolarSpare`=0, `pre(ClockHeld)`=720, `pre(EvenTime)`=1100, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `PrioBtnA`=참, `CableA`=320, `MeasA`=0, `SchedOnA`=거짓, `SolarOnA`=참, `LeakA`=거짓, `TempA`=250, `pre(UserA)`=7, `pre(OwnerA)`=7, `pre(LockA)`=참, `pre(RelayA)`=거짓, `pre(OfferA)`=0, `pre(PausedA)`=참, `pre(PendingA)`=거짓, `pre(JoinLeftA)`=0, `pre(OverTimeA)`=0, `pre(LowerAgeA)`=5100, `pre(BeenOnA)`=참, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(LongRestA)`=거짓, `pre(RoomTimeA)`=10000, `pre(SunTimeA)`=0, `pre(ShortTimeA)`=600000, `pre(StartHeldA)`=거짓, `pre(StopHeldA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(NeedPressA)`=거짓, `pre(SkipA)`=거짓, `pre(StoppedA)`=거짓, `pre(MissedA)`=거짓, `pre(SchedHoldA)`=거짓, `pre(FaultA)`=NoFault, `pre(NeedResetA)`=거짓, `pre(ClearTimeA)`=0, `pre(HeatLowA)`=거짓, `pre(HotA)`=거짓, `pre(HotCapA)`=320, `pre(LampA)`=Waiting, `pre(SunOnlyA)`=거짓, `pre(AuthAgeA)`=0, `pre(PrioA)`=거짓, `pre(PrioHeldA)`=거짓, `CarB`=NoCar, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `PrioA`=참, `RelayA`=참, `OfferA`=320 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S1877 | 집 여유 17A라 A만 우선으로 17A로 충전하고 B는 쉬는 중(처음 쉼) B의 우선 버튼을 누름 → 우선은 바로 B로 옮겨 가고, A는 B가 이을 때까지 10초 동안 계속 충전한다 (`HomeLimit`=500, `HomeLoad`=330, `Clock`=720, `CardId`=0, `ResetBtn`=거짓, `SolarSpare`=0, `pre(ClockHeld)`=720, `pre(EvenTime)`=0, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `PrioBtnA`=거짓, `CableA`=320, `MeasA`=170, `SchedOnA`=거짓, `SolarOnA`=거짓, `LeakA`=거짓, `TempA`=250, `pre(UserA)`=7, `pre(OwnerA)`=7, `pre(LockA)`=참, `pre(RelayA)`=참, `pre(OfferA)`=170, `pre(PausedA)`=거짓, `pre(PendingA)`=거짓, `pre(JoinLeftA)`=0, `pre(OverTimeA)`=0, `pre(LowerAgeA)`=5100, `pre(BeenOnA)`=참, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(LongRestA)`=거짓, `pre(RoomTimeA)`=0, `pre(SunTimeA)`=0, `pre(ShortTimeA)`=0, `pre(StartHeldA)`=거짓, `pre(StopHeldA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(NeedPressA)`=거짓, `pre(SkipA)`=거짓, `pre(StoppedA)`=거짓, `pre(MissedA)`=거짓, `pre(SchedHoldA)`=거짓, `pre(FaultA)`=NoFault, `pre(NeedResetA)`=거짓, `pre(ClearTimeA)`=0, `pre(HeatLowA)`=거짓, `pre(HotA)`=거짓, `pre(HotCapA)`=320, `pre(LampA)`=Charging, `pre(SunOnlyA)`=거짓, `pre(AuthAgeA)`=0, `pre(PrioA)`=참, `pre(PrioHeldA)`=거짓, `CarB`=Request, `StartBtnB`=거짓, `StopBtnB`=거짓, `PrioBtnB`=참, `CableB`=320, `MeasB`=0, `SchedOnB`=거짓, `SolarOnB`=거짓, `LeakB`=거짓, `TempB`=250, `PauseAgeB`=60000, `PrevPauseAgeB`=3600100, `pre(UserB)`=9, `pre(OwnerB)`=9, `pre(LockB)`=참, `pre(RelayB)`=거짓, `pre(OfferB)`=0, `pre(PausedB)`=참, `pre(PendingB)`=거짓, `pre(JoinLeftB)`=0, `pre(OverTimeB)`=0, `pre(LowerAgeB)`=5100, `pre(BeenOnB)`=참, `pre(BeenFullB)`=거짓, `pre(RefillLeftB)`=0, `pre(LongRestB)`=거짓, `pre(RoomTimeB)`=0, `pre(SunTimeB)`=0, `pre(ShortTimeB)`=0, `pre(StartHeldB)`=거짓, `pre(StopHeldB)`=거짓, `pre(HoldLiveB)`=거짓, `pre(NeedPressB)`=거짓, `pre(SkipB)`=거짓, `pre(StoppedB)`=거짓, `pre(MissedB)`=거짓, `pre(SchedHoldB)`=거짓, `pre(FaultB)`=NoFault, `pre(NeedResetB)`=거짓, `pre(ClearTimeB)`=0, `pre(HeatLowB)`=거짓, `pre(HotB)`=거짓, `pre(HotCapB)`=320, `pre(LampB)`=Waiting, `pre(SunOnlyB)`=거짓, `pre(AuthAgeB)`=0, `pre(PrioB)`=거짓, `pre(PrioHeldB)`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `PrioA`=거짓, `PrioB`=참, `RelayA`=참, `OfferA`=170, `RelayB`=거짓, `LampB`=Waiting | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S1878 | 위에서 10초가 지남 → A는 잠긴 채 "기다리는 중"으로 쉬고 B가 17A로 충전한다 (`HomeLimit`=500, `HomeLoad`=330, `Clock`=720, `CardId`=0, `ResetBtn`=거짓, `SolarSpare`=0, `pre(ClockHeld)`=720, `pre(EvenTime)`=0, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `PrioBtnA`=거짓, `CableA`=320, `MeasA`=170, `SchedOnA`=거짓, `SolarOnA`=거짓, `LeakA`=거짓, `TempA`=250, `pre(UserA)`=7, `pre(OwnerA)`=7, `pre(LockA)`=참, `pre(RelayA)`=참, `pre(OfferA)`=170, `pre(PausedA)`=거짓, `pre(PendingA)`=거짓, `pre(JoinLeftA)`=0, `pre(OverTimeA)`=0, `pre(LowerAgeA)`=5100, `pre(BeenOnA)`=참, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(LongRestA)`=거짓, `pre(RoomTimeA)`=0, `pre(SunTimeA)`=0, `pre(ShortTimeA)`=0, `pre(StartHeldA)`=거짓, `pre(StopHeldA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(NeedPressA)`=거짓, `pre(SkipA)`=거짓, `pre(StoppedA)`=거짓, `pre(MissedA)`=거짓, `pre(SchedHoldA)`=거짓, `pre(FaultA)`=NoFault, `pre(NeedResetA)`=거짓, `pre(ClearTimeA)`=0, `pre(HeatLowA)`=거짓, `pre(HotA)`=거짓, `pre(HotCapA)`=320, `pre(LampA)`=Charging, `pre(SunOnlyA)`=거짓, `pre(AuthAgeA)`=0, `pre(PrioA)`=거짓, `pre(PrioHeldA)`=거짓, `CarB`=Request, `StartBtnB`=거짓, `StopBtnB`=거짓, `PrioBtnB`=거짓, `CableB`=320, `MeasB`=0, `SchedOnB`=거짓, `SolarOnB`=거짓, `LeakB`=거짓, `TempB`=250, `PauseAgeB`=70000, `PrevPauseAgeB`=3600100, `pre(UserB)`=9, `pre(OwnerB)`=9, `pre(LockB)`=참, `pre(RelayB)`=거짓, `pre(OfferB)`=0, `pre(PausedB)`=참, `pre(PendingB)`=거짓, `pre(JoinLeftB)`=0, `pre(OverTimeB)`=0, `pre(LowerAgeB)`=5100, `pre(BeenOnB)`=참, `pre(BeenFullB)`=거짓, `pre(RefillLeftB)`=0, `pre(LongRestB)`=거짓, `pre(RoomTimeB)`=9900, `pre(SunTimeB)`=0, `pre(ShortTimeB)`=0, `pre(StartHeldB)`=거짓, `pre(StopHeldB)`=거짓, `pre(HoldLiveB)`=거짓, `pre(NeedPressB)`=거짓, `pre(SkipB)`=거짓, `pre(StoppedB)`=거짓, `pre(MissedB)`=거짓, `pre(SchedHoldB)`=거짓, `pre(FaultB)`=NoFault, `pre(NeedResetB)`=거짓, `pre(ClearTimeB)`=0, `pre(HeatLowB)`=거짓, `pre(HotB)`=거짓, `pre(HotCapB)`=320, `pre(LampB)`=Waiting, `pre(SunOnlyB)`=거짓, `pre(AuthAgeB)`=0, `pre(PrioB)`=참, `pre(PrioHeldB)`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `PrioB`=참, `RelayA`=거짓, `LampA`=Waiting, `LockA`=참, `RelayB`=참, `OfferB`=170 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S1879 | 낮 12시, 예약(23시~7시)을 켠 A가 우선으로 26.7A, B가 13.3A로 충전 중(집 여유 40A) B의 우선 버튼을 누름 → A는 우선이 풀려 바로 끊기고 잠근 채 23시를 기다린다. B는 우선이 걸리고 13.4A부터 올라간다 (`HomeLimit`=500, `HomeLoad`=100, `Clock`=720, `CardId`=0, `ResetBtn`=거짓, `SolarSpare`=0, `pre(ClockHeld)`=720, `pre(EvenTime)`=0, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `PrioBtnA`=거짓, `CableA`=320, `MeasA`=267, `SchedOnA`=참, `SolarOnA`=거짓, `LeakA`=거짓, `TempA`=250, `SchedStartA`=1380, `SchedEndA`=420, `pre(UserA)`=7, `pre(OwnerA)`=7, `pre(LockA)`=참, `pre(RelayA)`=참, `pre(OfferA)`=267, `pre(PausedA)`=거짓, `pre(PendingA)`=거짓, `pre(JoinLeftA)`=0, `pre(OverTimeA)`=0, `pre(LowerAgeA)`=5100, `pre(BeenOnA)`=참, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(LongRestA)`=거짓, `pre(RoomTimeA)`=0, `pre(SunTimeA)`=0, `pre(ShortTimeA)`=0, `pre(StartHeldA)`=거짓, `pre(StopHeldA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(NeedPressA)`=거짓, `pre(SkipA)`=거짓, `pre(StoppedA)`=거짓, `pre(MissedA)`=거짓, `pre(SchedHoldA)`=거짓, `pre(FaultA)`=NoFault, `pre(NeedResetA)`=거짓, `pre(ClearTimeA)`=0, `pre(HeatLowA)`=거짓, `pre(HotA)`=거짓, `pre(HotCapA)`=320, `pre(LampA)`=Charging, `pre(SunOnlyA)`=거짓, `pre(AuthAgeA)`=0, `pre(PrioA)`=참, `pre(PrioHeldA)`=거짓, `CarB`=Request, `StartBtnB`=거짓, `StopBtnB`=거짓, `PrioBtnB`=참, `CableB`=320, `MeasB`=133, `SchedOnB`=거짓, `SolarOnB`=거짓, `LeakB`=거짓, `TempB`=250, `pre(UserB)`=9, `pre(OwnerB)`=9, `pre(LockB)`=참, `pre(RelayB)`=참, `pre(OfferB)`=133, `pre(PausedB)`=거짓, `pre(PendingB)`=거짓, `pre(JoinLeftB)`=0, `pre(OverTimeB)`=0, `pre(LowerAgeB)`=5100, `pre(BeenOnB)`=참, `pre(BeenFullB)`=거짓, `pre(RefillLeftB)`=0, `pre(LongRestB)`=거짓, `pre(RoomTimeB)`=0, `pre(SunTimeB)`=0, `pre(ShortTimeB)`=0, `pre(StartHeldB)`=거짓, `pre(StopHeldB)`=거짓, `pre(HoldLiveB)`=거짓, `pre(NeedPressB)`=거짓, `pre(SkipB)`=거짓, `pre(StoppedB)`=거짓, `pre(MissedB)`=거짓, `pre(SchedHoldB)`=거짓, `pre(FaultB)`=NoFault, `pre(NeedResetB)`=거짓, `pre(ClearTimeB)`=0, `pre(HeatLowB)`=거짓, `pre(HotB)`=거짓, `pre(HotCapB)`=320, `pre(LampB)`=Charging, `pre(SunOnlyB)`=거짓, `pre(AuthAgeB)`=0, `pre(PrioB)`=거짓, `pre(PrioHeldB)`=거짓, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `PrioA`=거짓, `PrioB`=참, `RelayA`=거짓, `LampA`=Waiting, `LockA`=참, `RelayB`=참, `OfferB`=134 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S1880 | 우선으로 충전 중인 차에 세 번째 고장(누설)이 남(예약 꺼짐) → 바로 끊기고 풀리며 리셋을 기다리고, 우선도 바로 풀린다 (`HomeLimit`=500, `HomeLoad`=100, `Clock`=720, `CardId`=0, `ResetBtn`=거짓, `SolarSpare`=0, `pre(ClockHeld)`=720, `pre(EvenTime)`=1100, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `PrioBtnA`=거짓, `CableA`=320, `MeasA`=320, `SchedOnA`=거짓, `SolarOnA`=거짓, `LeakA`=참, `TempA`=250, `pre(UserA)`=7, `pre(OwnerA)`=7, `pre(LockA)`=참, `pre(RelayA)`=참, `pre(OfferA)`=320, `pre(PausedA)`=거짓, `pre(PendingA)`=거짓, `pre(JoinLeftA)`=0, `pre(OverTimeA)`=0, `pre(LowerAgeA)`=5100, `pre(BeenOnA)`=참, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(LongRestA)`=거짓, `pre(RoomTimeA)`=0, `pre(SunTimeA)`=0, `pre(ShortTimeA)`=0, `pre(StartHeldA)`=거짓, `pre(StopHeldA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(NeedPressA)`=거짓, `pre(SkipA)`=거짓, `pre(StoppedA)`=거짓, `pre(MissedA)`=거짓, `pre(SchedHoldA)`=거짓, `pre(FaultA)`=NoFault, `pre(NeedResetA)`=거짓, `pre(ClearTimeA)`=0, `pre(HeatLowA)`=거짓, `pre(HotA)`=거짓, `pre(HotCapA)`=320, `pre(LampA)`=Charging, `pre(SunOnlyA)`=거짓, `pre(AuthAgeA)`=0, `pre(PrioA)`=참, `pre(PrioHeldA)`=거짓, `CarB`=NoCar, `pre(FaultCountA)`=2, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `PrioA`=거짓, `NeedResetA`=참, `FaultA`=Leaking, `RelayA`=거짓, `LockA`=거짓, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S1881 | 그 차의 누설이 없어진 뒤 리셋 버튼을 누름 → 하던 충전을 보통 충전으로 잇고, 우선은 걸려 있지 않다 (`HomeLimit`=500, `HomeLoad`=100, `Clock`=720, `CardId`=0, `ResetBtn`=참, `SolarSpare`=0, `pre(ClockHeld)`=720, `pre(EvenTime)`=1100, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `PrioBtnA`=거짓, `CableA`=320, `MeasA`=0, `SchedOnA`=거짓, `SolarOnA`=거짓, `LeakA`=거짓, `TempA`=250, `pre(UserA)`=7, `pre(OwnerA)`=7, `pre(LockA)`=거짓, `pre(RelayA)`=거짓, `pre(OfferA)`=0, `pre(PausedA)`=참, `pre(PendingA)`=거짓, `pre(JoinLeftA)`=0, `pre(OverTimeA)`=0, `pre(LowerAgeA)`=5100, `pre(BeenOnA)`=참, `pre(BeenFullA)`=거짓, `pre(RefillLeftA)`=0, `pre(LongRestA)`=거짓, `pre(RoomTimeA)`=10000, `pre(SunTimeA)`=0, `pre(ShortTimeA)`=0, `pre(StartHeldA)`=거짓, `pre(StopHeldA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(NeedPressA)`=거짓, `pre(SkipA)`=거짓, `pre(StoppedA)`=거짓, `pre(MissedA)`=거짓, `pre(SchedHoldA)`=거짓, `pre(FaultA)`=Leaking, `pre(NeedResetA)`=참, `pre(ClearTimeA)`=60000, `pre(HeatLowA)`=거짓, `pre(HotA)`=거짓, `pre(HotCapA)`=320, `pre(LampA)`=Waiting, `pre(SunOnlyA)`=거짓, `pre(AuthAgeA)`=0, `pre(PrioA)`=거짓, `pre(PrioHeldA)`=거짓, `CarB`=NoCar, `pre(ResetHeld)`=거짓, `pre(FaultCountA)`=3, `pre(BackAge)`=600000, `pre(BackA)`=거짓, `pre(BackB)`=거짓, `pre(ExtraA)`=0, `pre(ExtraB)`=0, `pre(GapLeft)`=0) | `PrioA`=거짓, `NeedResetA`=거짓, `FaultA`=NoFault, `RelayA`=참, `OfferA`=320 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S1882 | 예약 밤 11시~아침 7시, 카드 7로 32A를 받으며 충전하던 차가 새벽 2시에 정전됐다가 4시에 전기가 막 돌아옴 → 아직 충전하지 않고 바로 잠근 채 '기다리는 중'이며, 카드 7이 그대로이고 앞으로 5시간(아침 9시까지) 충전할 수 있다 (`HomeLimit`=500, `HomeLoad`=100, `Clock`=240, `CardId`=0, `ResetBtn`=거짓, `SolarSpare`=0, `pre(BackAge)`=-100, `pre(BadTime)`=60100, `pre(LastLoad)`=0, `pre(CardHeld)`=0, `pre(CardOff)`=0, `pre(CardWait)`=0, `pre(EvenTime)`=1100, `pre(GapLeft)`=0, `pre(ResetHeld)`=참, `SavedOk`=참, `OutageMin`=120, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `PrioBtnA`=거짓, `CableA`=320, `MeasA`=0, `SchedOnA`=참, `SolarOnA`=거짓, `LeakA`=거짓, `TempA`=250, `SchedStartA`=1380, `SchedEndA`=420, `pre(RelayA)`=거짓, `pre(OfferA)`=0, `pre(PendingA)`=거짓, `pre(JoinLeftA)`=0, `pre(StopHeldA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(NeedPressA)`=거짓, `pre(SchedHoldA)`=거짓, `pre(StoppedA)`=거짓, `pre(RefillLeftA)`=0, `pre(OverTimeA)`=0, `pre(LowerAgeA)`=5100, `pre(LongRestA)`=거짓, `pre(PauseAgeA)`=3600100, `pre(RoomTimeA)`=0, `pre(SunTimeA)`=0, `pre(ShortTimeA)`=0, `pre(HotA)`=거짓, `pre(HotCapA)`=320, `pre(HeatLowA)`=거짓, `pre(ClearTimeA)`=0, `pre(StartHeldA)`=참, `pre(PrioHeldA)`=참, `pre(SunOnlyA)`=거짓, `pre(AuthAgeA)`=0, `SavedLampA`=Charging, `SavedUserA`=7, `SavedFaultA`=NoFault, `SavedNeedResetA`=거짓, `SavedPrioA`=거짓, `CarB`=NoCar, `StartBtnB`=거짓, `StopBtnB`=거짓, `PrioBtnB`=거짓, `CableB`=320, `MeasB`=0, `SchedOnB`=거짓, `SolarOnB`=거짓, `LeakB`=거짓, `TempB`=250, `pre(RelayB)`=거짓, `pre(OfferB)`=0, `pre(PendingB)`=거짓, `pre(JoinLeftB)`=0, `pre(StopHeldB)`=거짓, `pre(HoldLiveB)`=거짓, `pre(NeedPressB)`=거짓, `pre(SchedHoldB)`=거짓, `pre(StoppedB)`=거짓, `pre(RefillLeftB)`=0, `pre(OverTimeB)`=0, `pre(LowerAgeB)`=5100, `pre(LongRestB)`=거짓, `pre(PauseAgeB)`=3600100, `pre(RoomTimeB)`=0, `pre(SunTimeB)`=0, `pre(ShortTimeB)`=0, `pre(HotB)`=거짓, `pre(HotCapB)`=320, `pre(HeatLowB)`=거짓, `pre(ClearTimeB)`=0, `pre(StartHeldB)`=참, `pre(PrioHeldB)`=참, `pre(SunOnlyB)`=거짓, `pre(AuthAgeB)`=0, `SavedLampB`=Dark, `SavedUserB`=0, `SavedFaultB`=NoFault, `SavedNeedResetB`=거짓, `SavedPrioB`=거짓) | `RelayA`=거짓, `LampA`=Waiting, `LockA`=참, `UserA`=7, `ExtraA`=300 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S1883 | 충전하던 차, 전기가 돌아온 지 4분 59.9초, 집에 40A가 남음 → 아직 기다린다 (`HomeLimit`=500, `HomeLoad`=100, `Clock`=240, `CardId`=0, `ResetBtn`=거짓, `SolarSpare`=0, `pre(BackAge)`=299800, `pre(BadTime)`=0, `pre(LastLoad)`=100, `pre(CardHeld)`=0, `pre(CardOff)`=0, `pre(CardWait)`=0, `pre(EvenTime)`=1100, `pre(GapLeft)`=0, `pre(ResetHeld)`=거짓, `pre(ClockHeld)`=240, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `PrioBtnA`=거짓, `CableA`=320, `MeasA`=0, `SchedOnA`=거짓, `SolarOnA`=거짓, `LeakA`=거짓, `TempA`=250, `pre(RelayA)`=거짓, `pre(OfferA)`=0, `pre(PendingA)`=거짓, `pre(JoinLeftA)`=0, `pre(StopHeldA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(NeedPressA)`=거짓, `pre(SchedHoldA)`=거짓, `pre(StoppedA)`=거짓, `pre(RefillLeftA)`=0, `pre(OverTimeA)`=0, `pre(LowerAgeA)`=5100, `pre(LongRestA)`=거짓, `pre(PauseAgeA)`=3600100, `pre(RoomTimeA)`=10000, `pre(SunTimeA)`=0, `pre(ShortTimeA)`=0, `pre(HotA)`=거짓, `pre(HotCapA)`=320, `pre(HeatLowA)`=거짓, `pre(ClearTimeA)`=0, `pre(StartHeldA)`=거짓, `pre(PrioHeldA)`=거짓, `pre(SunOnlyA)`=거짓, `pre(AuthAgeA)`=0, `pre(UserA)`=7, `pre(OwnerA)`=7, `pre(PausedA)`=참, `pre(BackA)`=참, `pre(BeenOnA)`=참, `pre(LockA)`=참, `pre(PrioA)`=거짓, `pre(FaultA)`=NoFault, `pre(NeedResetA)`=거짓, `pre(FaultCountA)`=0, `pre(LampA)`=Waiting, `pre(BeenFullA)`=거짓, `pre(MissedA)`=거짓, `pre(SkipA)`=거짓, `pre(WasOpenA)`=거짓, `pre(ExtraA)`=0, `CarB`=NoCar, `StartBtnB`=거짓, `StopBtnB`=거짓, `PrioBtnB`=거짓, `CableB`=320, `MeasB`=0, `SchedOnB`=거짓, `SolarOnB`=거짓, `LeakB`=거짓, `TempB`=250, `pre(RelayB)`=거짓, `pre(OfferB)`=0, `pre(PendingB)`=거짓, `pre(JoinLeftB)`=0, `pre(StopHeldB)`=거짓, `pre(HoldLiveB)`=거짓, `pre(NeedPressB)`=거짓, `pre(SchedHoldB)`=거짓, `pre(StoppedB)`=거짓, `pre(RefillLeftB)`=0, `pre(OverTimeB)`=0, `pre(LowerAgeB)`=5100, `pre(LongRestB)`=거짓, `pre(PauseAgeB)`=3600100, `pre(RoomTimeB)`=0, `pre(SunTimeB)`=0, `pre(ShortTimeB)`=0, `pre(HotB)`=거짓, `pre(HotCapB)`=320, `pre(HeatLowB)`=거짓, `pre(ClearTimeB)`=0, `pre(StartHeldB)`=거짓, `pre(PrioHeldB)`=거짓, `pre(SunOnlyB)`=거짓, `pre(AuthAgeB)`=0, `pre(UserB)`=0, `pre(OwnerB)`=0, `pre(PausedB)`=거짓, `pre(BackB)`=거짓, `pre(BeenOnB)`=거짓, `pre(LockB)`=거짓, `pre(PrioB)`=거짓, `pre(FaultB)`=NoFault, `pre(NeedResetB)`=거짓, `pre(FaultCountB)`=0, `pre(LampB)`=Dark, `pre(BeenFullB)`=거짓, `pre(MissedB)`=거짓, `pre(SkipB)`=거짓, `pre(WasOpenB)`=거짓, `pre(ExtraB)`=0) | `RelayA`=거짓, `LampA`=Waiting, `LockA`=참 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S1884 | 충전하던 차, 전기가 돌아온 지 5분, 집에 40A가 남음 → 카드를 대지 않아도 32A로 충전을 시작한다 (`HomeLimit`=500, `HomeLoad`=100, `Clock`=240, `CardId`=0, `ResetBtn`=거짓, `SolarSpare`=0, `pre(BackAge)`=299900, `pre(BadTime)`=0, `pre(LastLoad)`=100, `pre(CardHeld)`=0, `pre(CardOff)`=0, `pre(CardWait)`=0, `pre(EvenTime)`=1100, `pre(GapLeft)`=0, `pre(ResetHeld)`=거짓, `pre(ClockHeld)`=240, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `PrioBtnA`=거짓, `CableA`=320, `MeasA`=0, `SchedOnA`=거짓, `SolarOnA`=거짓, `LeakA`=거짓, `TempA`=250, `pre(RelayA)`=거짓, `pre(OfferA)`=0, `pre(PendingA)`=거짓, `pre(JoinLeftA)`=0, `pre(StopHeldA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(NeedPressA)`=거짓, `pre(SchedHoldA)`=거짓, `pre(StoppedA)`=거짓, `pre(RefillLeftA)`=0, `pre(OverTimeA)`=0, `pre(LowerAgeA)`=5100, `pre(LongRestA)`=거짓, `pre(PauseAgeA)`=3600100, `pre(RoomTimeA)`=10000, `pre(SunTimeA)`=0, `pre(ShortTimeA)`=0, `pre(HotA)`=거짓, `pre(HotCapA)`=320, `pre(HeatLowA)`=거짓, `pre(ClearTimeA)`=0, `pre(StartHeldA)`=거짓, `pre(PrioHeldA)`=거짓, `pre(SunOnlyA)`=거짓, `pre(AuthAgeA)`=0, `pre(UserA)`=7, `pre(OwnerA)`=7, `pre(PausedA)`=참, `pre(BackA)`=참, `pre(BeenOnA)`=참, `pre(LockA)`=참, `pre(PrioA)`=거짓, `pre(FaultA)`=NoFault, `pre(NeedResetA)`=거짓, `pre(FaultCountA)`=0, `pre(LampA)`=Waiting, `pre(BeenFullA)`=거짓, `pre(MissedA)`=거짓, `pre(SkipA)`=거짓, `pre(WasOpenA)`=거짓, `pre(ExtraA)`=0, `CarB`=NoCar, `StartBtnB`=거짓, `StopBtnB`=거짓, `PrioBtnB`=거짓, `CableB`=320, `MeasB`=0, `SchedOnB`=거짓, `SolarOnB`=거짓, `LeakB`=거짓, `TempB`=250, `pre(RelayB)`=거짓, `pre(OfferB)`=0, `pre(PendingB)`=거짓, `pre(JoinLeftB)`=0, `pre(StopHeldB)`=거짓, `pre(HoldLiveB)`=거짓, `pre(NeedPressB)`=거짓, `pre(SchedHoldB)`=거짓, `pre(StoppedB)`=거짓, `pre(RefillLeftB)`=0, `pre(OverTimeB)`=0, `pre(LowerAgeB)`=5100, `pre(LongRestB)`=거짓, `pre(PauseAgeB)`=3600100, `pre(RoomTimeB)`=0, `pre(SunTimeB)`=0, `pre(ShortTimeB)`=0, `pre(HotB)`=거짓, `pre(HotCapB)`=320, `pre(HeatLowB)`=거짓, `pre(ClearTimeB)`=0, `pre(StartHeldB)`=거짓, `pre(PrioHeldB)`=거짓, `pre(SunOnlyB)`=거짓, `pre(AuthAgeB)`=0, `pre(UserB)`=0, `pre(OwnerB)`=0, `pre(PausedB)`=거짓, `pre(BackB)`=거짓, `pre(BeenOnB)`=거짓, `pre(LockB)`=거짓, `pre(PrioB)`=거짓, `pre(FaultB)`=NoFault, `pre(NeedResetB)`=거짓, `pre(FaultCountB)`=0, `pre(LampB)`=Dark, `pre(BeenFullB)`=거짓, `pre(MissedB)`=거짓, `pre(SkipB)`=거짓, `pre(WasOpenB)`=거짓, `pre(ExtraB)`=0) | `RelayA`=참, `OfferA`=320, `LampA`=Charging, `LockA`=참 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S1885 | 우선도 예약도 없는 두 대가 함께 충전하다가 정전됨, 전기가 돌아온 지 5분, 집에 40A가 남음 → A가 먼저 시작하고 B는 1분을 기다린다 (`HomeLimit`=500, `HomeLoad`=100, `Clock`=240, `CardId`=0, `ResetBtn`=거짓, `SolarSpare`=0, `pre(BackAge)`=299900, `pre(BadTime)`=0, `pre(LastLoad)`=100, `pre(CardHeld)`=0, `pre(CardOff)`=0, `pre(CardWait)`=0, `pre(EvenTime)`=1100, `pre(GapLeft)`=0, `pre(ResetHeld)`=거짓, `pre(ClockHeld)`=240, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `PrioBtnA`=거짓, `CableA`=320, `MeasA`=0, `SchedOnA`=거짓, `SolarOnA`=거짓, `LeakA`=거짓, `TempA`=250, `pre(RelayA)`=거짓, `pre(OfferA)`=0, `pre(PendingA)`=거짓, `pre(JoinLeftA)`=0, `pre(StopHeldA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(NeedPressA)`=거짓, `pre(SchedHoldA)`=거짓, `pre(StoppedA)`=거짓, `pre(RefillLeftA)`=0, `pre(OverTimeA)`=0, `pre(LowerAgeA)`=5100, `pre(LongRestA)`=거짓, `pre(PauseAgeA)`=3600100, `pre(RoomTimeA)`=10000, `pre(SunTimeA)`=0, `pre(ShortTimeA)`=0, `pre(HotA)`=거짓, `pre(HotCapA)`=320, `pre(HeatLowA)`=거짓, `pre(ClearTimeA)`=0, `pre(StartHeldA)`=거짓, `pre(PrioHeldA)`=거짓, `pre(SunOnlyA)`=거짓, `pre(AuthAgeA)`=0, `pre(UserA)`=7, `pre(OwnerA)`=7, `pre(PausedA)`=참, `pre(BackA)`=참, `pre(BeenOnA)`=참, `pre(LockA)`=참, `pre(PrioA)`=거짓, `pre(FaultA)`=NoFault, `pre(NeedResetA)`=거짓, `pre(FaultCountA)`=0, `pre(LampA)`=Waiting, `pre(BeenFullA)`=거짓, `pre(MissedA)`=거짓, `pre(SkipA)`=거짓, `pre(WasOpenA)`=거짓, `pre(ExtraA)`=0, `CarB`=Request, `StartBtnB`=거짓, `StopBtnB`=거짓, `PrioBtnB`=거짓, `CableB`=320, `MeasB`=0, `SchedOnB`=거짓, `SolarOnB`=거짓, `LeakB`=거짓, `TempB`=250, `pre(RelayB)`=거짓, `pre(OfferB)`=0, `pre(PendingB)`=거짓, `pre(JoinLeftB)`=0, `pre(StopHeldB)`=거짓, `pre(HoldLiveB)`=거짓, `pre(NeedPressB)`=거짓, `pre(SchedHoldB)`=거짓, `pre(StoppedB)`=거짓, `pre(RefillLeftB)`=0, `pre(OverTimeB)`=0, `pre(LowerAgeB)`=5100, `pre(LongRestB)`=거짓, `pre(PauseAgeB)`=3600100, `pre(RoomTimeB)`=10000, `pre(SunTimeB)`=0, `pre(ShortTimeB)`=0, `pre(HotB)`=거짓, `pre(HotCapB)`=320, `pre(HeatLowB)`=거짓, `pre(ClearTimeB)`=0, `pre(StartHeldB)`=거짓, `pre(PrioHeldB)`=거짓, `pre(SunOnlyB)`=거짓, `pre(AuthAgeB)`=0, `pre(UserB)`=8, `pre(OwnerB)`=8, `pre(PausedB)`=참, `pre(BackB)`=참, `pre(BeenOnB)`=참, `pre(LockB)`=참, `pre(PrioB)`=거짓, `pre(FaultB)`=NoFault, `pre(NeedResetB)`=거짓, `pre(FaultCountB)`=0, `pre(LampB)`=Waiting, `pre(BeenFullB)`=거짓, `pre(MissedB)`=거짓, `pre(SkipB)`=거짓, `pre(WasOpenB)`=거짓, `pre(ExtraB)`=0) | `RelayA`=참, `RelayB`=거짓, `JoinLeftB`=60000, `LampB`=Waiting | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S1886 | 위의 예약 차가 이어서 충전하다가 아침 8시 59분에서 9시가 됨(정전된 2시간을 다 채움) → 바로 끊고 잠근 채 다음 밤 예약을 기다린다 (`HomeLimit`=500, `HomeLoad`=100, `Clock`=540, `CardId`=0, `ResetBtn`=거짓, `SolarSpare`=0, `pre(BackAge)`=600000, `pre(BadTime)`=0, `pre(LastLoad)`=100, `pre(CardHeld)`=0, `pre(CardOff)`=0, `pre(CardWait)`=0, `pre(EvenTime)`=1100, `pre(GapLeft)`=0, `pre(ResetHeld)`=거짓, `pre(ClockHeld)`=539, `pre(SchedStartA)`=1380, `pre(SchedEndA)`=420, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `PrioBtnA`=거짓, `CableA`=320, `MeasA`=0, `SchedOnA`=참, `SolarOnA`=거짓, `LeakA`=거짓, `TempA`=250, `SchedStartA`=1380, `SchedEndA`=420, `pre(RelayA)`=참, `pre(OfferA)`=320, `pre(PendingA)`=거짓, `pre(JoinLeftA)`=0, `pre(StopHeldA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(NeedPressA)`=거짓, `pre(SchedHoldA)`=거짓, `pre(StoppedA)`=거짓, `pre(RefillLeftA)`=0, `pre(OverTimeA)`=0, `pre(LowerAgeA)`=5100, `pre(LongRestA)`=거짓, `pre(PauseAgeA)`=3600100, `pre(RoomTimeA)`=0, `pre(SunTimeA)`=0, `pre(ShortTimeA)`=0, `pre(HotA)`=거짓, `pre(HotCapA)`=320, `pre(HeatLowA)`=거짓, `pre(ClearTimeA)`=0, `pre(StartHeldA)`=거짓, `pre(PrioHeldA)`=거짓, `pre(SunOnlyA)`=거짓, `pre(AuthAgeA)`=0, `pre(UserA)`=7, `pre(OwnerA)`=7, `pre(PausedA)`=거짓, `pre(BackA)`=거짓, `pre(BeenOnA)`=참, `pre(LockA)`=참, `pre(PrioA)`=거짓, `pre(FaultA)`=NoFault, `pre(NeedResetA)`=거짓, `pre(FaultCountA)`=0, `pre(LampA)`=Charging, `pre(BeenFullA)`=거짓, `pre(MissedA)`=거짓, `pre(SkipA)`=거짓, `pre(WasOpenA)`=참, `pre(ExtraA)`=1, `CarB`=NoCar, `StartBtnB`=거짓, `StopBtnB`=거짓, `PrioBtnB`=거짓, `CableB`=320, `MeasB`=0, `SchedOnB`=거짓, `SolarOnB`=거짓, `LeakB`=거짓, `TempB`=250, `pre(RelayB)`=거짓, `pre(OfferB)`=0, `pre(PendingB)`=거짓, `pre(JoinLeftB)`=0, `pre(StopHeldB)`=거짓, `pre(HoldLiveB)`=거짓, `pre(NeedPressB)`=거짓, `pre(SchedHoldB)`=거짓, `pre(StoppedB)`=거짓, `pre(RefillLeftB)`=0, `pre(OverTimeB)`=0, `pre(LowerAgeB)`=5100, `pre(LongRestB)`=거짓, `pre(PauseAgeB)`=3600100, `pre(RoomTimeB)`=0, `pre(SunTimeB)`=0, `pre(ShortTimeB)`=0, `pre(HotB)`=거짓, `pre(HotCapB)`=320, `pre(HeatLowB)`=거짓, `pre(ClearTimeB)`=0, `pre(StartHeldB)`=거짓, `pre(PrioHeldB)`=거짓, `pre(SunOnlyB)`=거짓, `pre(AuthAgeB)`=0, `pre(UserB)`=0, `pre(OwnerB)`=0, `pre(PausedB)`=거짓, `pre(BackB)`=거짓, `pre(BeenOnB)`=거짓, `pre(LockB)`=거짓, `pre(PrioB)`=거짓, `pre(FaultB)`=NoFault, `pre(NeedResetB)`=거짓, `pre(FaultCountB)`=0, `pre(LampB)`=Dark, `pre(BeenFullB)`=거짓, `pre(MissedB)`=거짓, `pre(SkipB)`=거짓, `pre(WasOpenB)`=거짓, `pre(ExtraB)`=0) | `RelayA`=거짓, `LampA`=Waiting, `LockA`=참 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S1887 | 위의 예약 차가 아침 7시가 됨(정전된 2시간이 남아 있음) → 계속 충전한다 (`HomeLimit`=500, `HomeLoad`=100, `Clock`=420, `CardId`=0, `ResetBtn`=거짓, `SolarSpare`=0, `pre(BackAge)`=600000, `pre(BadTime)`=0, `pre(LastLoad)`=100, `pre(CardHeld)`=0, `pre(CardOff)`=0, `pre(CardWait)`=0, `pre(EvenTime)`=1100, `pre(GapLeft)`=0, `pre(ResetHeld)`=거짓, `pre(ClockHeld)`=419, `pre(SchedStartA)`=1380, `pre(SchedEndA)`=420, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `PrioBtnA`=거짓, `CableA`=320, `MeasA`=0, `SchedOnA`=참, `SolarOnA`=거짓, `LeakA`=거짓, `TempA`=250, `SchedStartA`=1380, `SchedEndA`=420, `pre(RelayA)`=참, `pre(OfferA)`=320, `pre(PendingA)`=거짓, `pre(JoinLeftA)`=0, `pre(StopHeldA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(NeedPressA)`=거짓, `pre(SchedHoldA)`=거짓, `pre(StoppedA)`=거짓, `pre(RefillLeftA)`=0, `pre(OverTimeA)`=0, `pre(LowerAgeA)`=5100, `pre(LongRestA)`=거짓, `pre(PauseAgeA)`=3600100, `pre(RoomTimeA)`=0, `pre(SunTimeA)`=0, `pre(ShortTimeA)`=0, `pre(HotA)`=거짓, `pre(HotCapA)`=320, `pre(HeatLowA)`=거짓, `pre(ClearTimeA)`=0, `pre(StartHeldA)`=거짓, `pre(PrioHeldA)`=거짓, `pre(SunOnlyA)`=거짓, `pre(AuthAgeA)`=0, `pre(UserA)`=7, `pre(OwnerA)`=7, `pre(PausedA)`=거짓, `pre(BackA)`=거짓, `pre(BeenOnA)`=참, `pre(LockA)`=참, `pre(PrioA)`=거짓, `pre(FaultA)`=NoFault, `pre(NeedResetA)`=거짓, `pre(FaultCountA)`=0, `pre(LampA)`=Charging, `pre(BeenFullA)`=거짓, `pre(MissedA)`=거짓, `pre(SkipA)`=거짓, `pre(WasOpenA)`=참, `pre(ExtraA)`=121, `CarB`=NoCar, `StartBtnB`=거짓, `StopBtnB`=거짓, `PrioBtnB`=거짓, `CableB`=320, `MeasB`=0, `SchedOnB`=거짓, `SolarOnB`=거짓, `LeakB`=거짓, `TempB`=250, `pre(RelayB)`=거짓, `pre(OfferB)`=0, `pre(PendingB)`=거짓, `pre(JoinLeftB)`=0, `pre(StopHeldB)`=거짓, `pre(HoldLiveB)`=거짓, `pre(NeedPressB)`=거짓, `pre(SchedHoldB)`=거짓, `pre(StoppedB)`=거짓, `pre(RefillLeftB)`=0, `pre(OverTimeB)`=0, `pre(LowerAgeB)`=5100, `pre(LongRestB)`=거짓, `pre(PauseAgeB)`=3600100, `pre(RoomTimeB)`=0, `pre(SunTimeB)`=0, `pre(ShortTimeB)`=0, `pre(HotB)`=거짓, `pre(HotCapB)`=320, `pre(HeatLowB)`=거짓, `pre(ClearTimeB)`=0, `pre(StartHeldB)`=거짓, `pre(PrioHeldB)`=거짓, `pre(SunOnlyB)`=거짓, `pre(AuthAgeB)`=0, `pre(UserB)`=0, `pre(OwnerB)`=0, `pre(PausedB)`=거짓, `pre(BackB)`=거짓, `pre(BeenOnB)`=거짓, `pre(LockB)`=거짓, `pre(PrioB)`=거짓, `pre(FaultB)`=NoFault, `pre(NeedResetB)`=거짓, `pre(FaultCountB)`=0, `pre(LampB)`=Dark, `pre(BeenFullB)`=거짓, `pre(MissedB)`=거짓, `pre(SkipB)`=거짓, `pre(WasOpenB)`=거짓, `pre(ExtraB)`=0) | `RelayA`=참, `OfferA`=320, `LampA`=Charging | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S1888 | 충전하던 차, 전기가 돌아온 지 10분, 집에 남는 전류가 5.9A뿐임 → 충전하지 않고 기다린다 (`HomeLimit`=500, `HomeLoad`=441, `Clock`=240, `CardId`=0, `ResetBtn`=거짓, `SolarSpare`=0, `pre(BackAge)`=599900, `pre(BadTime)`=0, `pre(LastLoad)`=100, `pre(CardHeld)`=0, `pre(CardOff)`=0, `pre(CardWait)`=0, `pre(EvenTime)`=1100, `pre(GapLeft)`=0, `pre(ResetHeld)`=거짓, `pre(ClockHeld)`=240, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `PrioBtnA`=거짓, `CableA`=320, `MeasA`=0, `SchedOnA`=거짓, `SolarOnA`=거짓, `LeakA`=거짓, `TempA`=250, `pre(RelayA)`=거짓, `pre(OfferA)`=0, `pre(PendingA)`=거짓, `pre(JoinLeftA)`=0, `pre(StopHeldA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(NeedPressA)`=거짓, `pre(SchedHoldA)`=거짓, `pre(StoppedA)`=거짓, `pre(RefillLeftA)`=0, `pre(OverTimeA)`=0, `pre(LowerAgeA)`=5100, `pre(LongRestA)`=거짓, `pre(PauseAgeA)`=3600100, `pre(RoomTimeA)`=0, `pre(SunTimeA)`=0, `pre(ShortTimeA)`=0, `pre(HotA)`=거짓, `pre(HotCapA)`=320, `pre(HeatLowA)`=거짓, `pre(ClearTimeA)`=0, `pre(StartHeldA)`=거짓, `pre(PrioHeldA)`=거짓, `pre(SunOnlyA)`=거짓, `pre(AuthAgeA)`=0, `pre(UserA)`=7, `pre(OwnerA)`=7, `pre(PausedA)`=참, `pre(BackA)`=참, `pre(BeenOnA)`=참, `pre(LockA)`=참, `pre(PrioA)`=거짓, `pre(FaultA)`=NoFault, `pre(NeedResetA)`=거짓, `pre(FaultCountA)`=0, `pre(LampA)`=Waiting, `pre(BeenFullA)`=거짓, `pre(MissedA)`=거짓, `pre(SkipA)`=거짓, `pre(WasOpenA)`=거짓, `pre(ExtraA)`=0, `CarB`=NoCar, `StartBtnB`=거짓, `StopBtnB`=거짓, `PrioBtnB`=거짓, `CableB`=320, `MeasB`=0, `SchedOnB`=거짓, `SolarOnB`=거짓, `LeakB`=거짓, `TempB`=250, `pre(RelayB)`=거짓, `pre(OfferB)`=0, `pre(PendingB)`=거짓, `pre(JoinLeftB)`=0, `pre(StopHeldB)`=거짓, `pre(HoldLiveB)`=거짓, `pre(NeedPressB)`=거짓, `pre(SchedHoldB)`=거짓, `pre(StoppedB)`=거짓, `pre(RefillLeftB)`=0, `pre(OverTimeB)`=0, `pre(LowerAgeB)`=5100, `pre(LongRestB)`=거짓, `pre(PauseAgeB)`=3600100, `pre(RoomTimeB)`=0, `pre(SunTimeB)`=0, `pre(ShortTimeB)`=0, `pre(HotB)`=거짓, `pre(HotCapB)`=320, `pre(HeatLowB)`=거짓, `pre(ClearTimeB)`=0, `pre(StartHeldB)`=거짓, `pre(PrioHeldB)`=거짓, `pre(SunOnlyB)`=거짓, `pre(AuthAgeB)`=0, `pre(UserB)`=0, `pre(OwnerB)`=0, `pre(PausedB)`=거짓, `pre(BackB)`=거짓, `pre(BeenOnB)`=거짓, `pre(LockB)`=거짓, `pre(PrioB)`=거짓, `pre(FaultB)`=NoFault, `pre(NeedResetB)`=거짓, `pre(FaultCountB)`=0, `pre(LampB)`=Dark, `pre(BeenFullB)`=거짓, `pre(MissedB)`=거짓, `pre(SkipB)`=거짓, `pre(WasOpenB)`=거짓, `pre(ExtraB)`=0) | `RelayA`=거짓, `LampA`=Waiting, `LockA`=참 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S1889 | 충전하던 차, 전기가 돌아온 지 3분, 누군가 시작 버튼을 누름 → 취소되지 않고 그대로 기다린다 (`HomeLimit`=500, `HomeLoad`=100, `Clock`=240, `CardId`=0, `ResetBtn`=거짓, `SolarSpare`=0, `pre(BackAge)`=180000, `pre(BadTime)`=0, `pre(LastLoad)`=100, `pre(CardHeld)`=0, `pre(CardOff)`=0, `pre(CardWait)`=0, `pre(EvenTime)`=1100, `pre(GapLeft)`=0, `pre(ResetHeld)`=거짓, `pre(ClockHeld)`=240, `CarA`=Request, `StartBtnA`=참, `StopBtnA`=거짓, `PrioBtnA`=거짓, `CableA`=320, `MeasA`=0, `SchedOnA`=거짓, `SolarOnA`=거짓, `LeakA`=거짓, `TempA`=250, `pre(RelayA)`=거짓, `pre(OfferA)`=0, `pre(PendingA)`=거짓, `pre(JoinLeftA)`=0, `pre(StopHeldA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(NeedPressA)`=거짓, `pre(SchedHoldA)`=거짓, `pre(StoppedA)`=거짓, `pre(RefillLeftA)`=0, `pre(OverTimeA)`=0, `pre(LowerAgeA)`=5100, `pre(LongRestA)`=거짓, `pre(PauseAgeA)`=3600100, `pre(RoomTimeA)`=10000, `pre(SunTimeA)`=0, `pre(ShortTimeA)`=0, `pre(HotA)`=거짓, `pre(HotCapA)`=320, `pre(HeatLowA)`=거짓, `pre(ClearTimeA)`=0, `pre(StartHeldA)`=거짓, `pre(PrioHeldA)`=거짓, `pre(SunOnlyA)`=거짓, `pre(AuthAgeA)`=0, `pre(UserA)`=7, `pre(OwnerA)`=7, `pre(PausedA)`=참, `pre(BackA)`=참, `pre(BeenOnA)`=참, `pre(LockA)`=참, `pre(PrioA)`=거짓, `pre(FaultA)`=NoFault, `pre(NeedResetA)`=거짓, `pre(FaultCountA)`=0, `pre(LampA)`=Waiting, `pre(BeenFullA)`=거짓, `pre(MissedA)`=거짓, `pre(SkipA)`=거짓, `pre(WasOpenA)`=거짓, `pre(ExtraA)`=0, `CarB`=NoCar, `StartBtnB`=거짓, `StopBtnB`=거짓, `PrioBtnB`=거짓, `CableB`=320, `MeasB`=0, `SchedOnB`=거짓, `SolarOnB`=거짓, `LeakB`=거짓, `TempB`=250, `pre(RelayB)`=거짓, `pre(OfferB)`=0, `pre(PendingB)`=거짓, `pre(JoinLeftB)`=0, `pre(StopHeldB)`=거짓, `pre(HoldLiveB)`=거짓, `pre(NeedPressB)`=거짓, `pre(SchedHoldB)`=거짓, `pre(StoppedB)`=거짓, `pre(RefillLeftB)`=0, `pre(OverTimeB)`=0, `pre(LowerAgeB)`=5100, `pre(LongRestB)`=거짓, `pre(PauseAgeB)`=3600100, `pre(RoomTimeB)`=0, `pre(SunTimeB)`=0, `pre(ShortTimeB)`=0, `pre(HotB)`=거짓, `pre(HotCapB)`=320, `pre(HeatLowB)`=거짓, `pre(ClearTimeB)`=0, `pre(StartHeldB)`=거짓, `pre(PrioHeldB)`=거짓, `pre(SunOnlyB)`=거짓, `pre(AuthAgeB)`=0, `pre(UserB)`=0, `pre(OwnerB)`=0, `pre(PausedB)`=거짓, `pre(BackB)`=거짓, `pre(BeenOnB)`=거짓, `pre(LockB)`=거짓, `pre(PrioB)`=거짓, `pre(FaultB)`=NoFault, `pre(NeedResetB)`=거짓, `pre(FaultCountB)`=0, `pre(LampB)`=Dark, `pre(BeenFullB)`=거짓, `pre(MissedB)`=거짓, `pre(SkipB)`=거짓, `pre(WasOpenB)`=거짓, `pre(ExtraB)`=0) | `RelayA`=거짓, `LampA`=Waiting, `LockA`=참, `UserA`=7 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S1890 | 충전하던 차, 전기가 돌아온 지 3분, 주인이 카드 7을 댐 → 충전을 그만두고 잠금을 푼다 (`HomeLimit`=500, `HomeLoad`=100, `Clock`=240, `CardId`=7, `ResetBtn`=거짓, `SolarSpare`=0, `pre(BackAge)`=180000, `pre(BadTime)`=0, `pre(LastLoad)`=100, `pre(CardHeld)`=0, `pre(CardOff)`=0, `pre(CardWait)`=0, `pre(EvenTime)`=1100, `pre(GapLeft)`=0, `pre(ResetHeld)`=거짓, `pre(ClockHeld)`=240, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `PrioBtnA`=거짓, `CableA`=320, `MeasA`=0, `SchedOnA`=거짓, `SolarOnA`=거짓, `LeakA`=거짓, `TempA`=250, `pre(RelayA)`=거짓, `pre(OfferA)`=0, `pre(PendingA)`=거짓, `pre(JoinLeftA)`=0, `pre(StopHeldA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(NeedPressA)`=거짓, `pre(SchedHoldA)`=거짓, `pre(StoppedA)`=거짓, `pre(RefillLeftA)`=0, `pre(OverTimeA)`=0, `pre(LowerAgeA)`=5100, `pre(LongRestA)`=거짓, `pre(PauseAgeA)`=3600100, `pre(RoomTimeA)`=10000, `pre(SunTimeA)`=0, `pre(ShortTimeA)`=0, `pre(HotA)`=거짓, `pre(HotCapA)`=320, `pre(HeatLowA)`=거짓, `pre(ClearTimeA)`=0, `pre(StartHeldA)`=거짓, `pre(PrioHeldA)`=거짓, `pre(SunOnlyA)`=거짓, `pre(AuthAgeA)`=0, `pre(UserA)`=7, `pre(OwnerA)`=7, `pre(PausedA)`=참, `pre(BackA)`=참, `pre(BeenOnA)`=참, `pre(LockA)`=참, `pre(PrioA)`=거짓, `pre(FaultA)`=NoFault, `pre(NeedResetA)`=거짓, `pre(FaultCountA)`=0, `pre(LampA)`=Waiting, `pre(BeenFullA)`=거짓, `pre(MissedA)`=거짓, `pre(SkipA)`=거짓, `pre(WasOpenA)`=거짓, `pre(ExtraA)`=0, `CarB`=NoCar, `StartBtnB`=거짓, `StopBtnB`=거짓, `PrioBtnB`=거짓, `CableB`=320, `MeasB`=0, `SchedOnB`=거짓, `SolarOnB`=거짓, `LeakB`=거짓, `TempB`=250, `pre(RelayB)`=거짓, `pre(OfferB)`=0, `pre(PendingB)`=거짓, `pre(JoinLeftB)`=0, `pre(StopHeldB)`=거짓, `pre(HoldLiveB)`=거짓, `pre(NeedPressB)`=거짓, `pre(SchedHoldB)`=거짓, `pre(StoppedB)`=거짓, `pre(RefillLeftB)`=0, `pre(OverTimeB)`=0, `pre(LowerAgeB)`=5100, `pre(LongRestB)`=거짓, `pre(PauseAgeB)`=3600100, `pre(RoomTimeB)`=0, `pre(SunTimeB)`=0, `pre(ShortTimeB)`=0, `pre(HotB)`=거짓, `pre(HotCapB)`=320, `pre(HeatLowB)`=거짓, `pre(ClearTimeB)`=0, `pre(StartHeldB)`=거짓, `pre(PrioHeldB)`=거짓, `pre(SunOnlyB)`=거짓, `pre(AuthAgeB)`=0, `pre(UserB)`=0, `pre(OwnerB)`=0, `pre(PausedB)`=거짓, `pre(BackB)`=거짓, `pre(BeenOnB)`=거짓, `pre(LockB)`=거짓, `pre(PrioB)`=거짓, `pre(FaultB)`=NoFault, `pre(NeedResetB)`=거짓, `pre(FaultCountB)`=0, `pre(LampB)`=Dark, `pre(BeenFullB)`=거짓, `pre(MissedB)`=거짓, `pre(SkipB)`=거짓, `pre(WasOpenB)`=거짓, `pre(ExtraB)`=0) | `RelayA`=거짓, `LampA`=Plugged, `LockA`=거짓, `UserA`=0 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S1891 | 누설이 세 번 나 리셋을 기다리던 커넥터, 누설은 없어졌고 정전됐다가 전기가 막 돌아옴 → 누설 표시와 리셋 대기가 그대로이고 풀려 있다 (`HomeLimit`=500, `HomeLoad`=100, `Clock`=240, `CardId`=0, `ResetBtn`=거짓, `SolarSpare`=0, `pre(BackAge)`=-100, `pre(BadTime)`=60100, `pre(LastLoad)`=0, `pre(CardHeld)`=0, `pre(CardOff)`=0, `pre(CardWait)`=0, `pre(EvenTime)`=1100, `pre(GapLeft)`=0, `pre(ResetHeld)`=참, `SavedOk`=참, `OutageMin`=10, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `PrioBtnA`=거짓, `CableA`=320, `MeasA`=0, `SchedOnA`=거짓, `SolarOnA`=거짓, `LeakA`=거짓, `TempA`=250, `pre(RelayA)`=거짓, `pre(OfferA)`=0, `pre(PendingA)`=거짓, `pre(JoinLeftA)`=0, `pre(StopHeldA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(NeedPressA)`=거짓, `pre(SchedHoldA)`=거짓, `pre(StoppedA)`=거짓, `pre(RefillLeftA)`=0, `pre(OverTimeA)`=0, `pre(LowerAgeA)`=5100, `pre(LongRestA)`=거짓, `pre(PauseAgeA)`=3600100, `pre(RoomTimeA)`=0, `pre(SunTimeA)`=0, `pre(ShortTimeA)`=0, `pre(HotA)`=거짓, `pre(HotCapA)`=320, `pre(HeatLowA)`=거짓, `pre(ClearTimeA)`=0, `pre(StartHeldA)`=참, `pre(PrioHeldA)`=참, `pre(SunOnlyA)`=거짓, `pre(AuthAgeA)`=0, `SavedLampA`=Waiting, `SavedUserA`=7, `SavedFaultA`=Leaking, `SavedNeedResetA`=참, `SavedPrioA`=거짓, `CarB`=NoCar, `StartBtnB`=거짓, `StopBtnB`=거짓, `PrioBtnB`=거짓, `CableB`=320, `MeasB`=0, `SchedOnB`=거짓, `SolarOnB`=거짓, `LeakB`=거짓, `TempB`=250, `pre(RelayB)`=거짓, `pre(OfferB)`=0, `pre(PendingB)`=거짓, `pre(JoinLeftB)`=0, `pre(StopHeldB)`=거짓, `pre(HoldLiveB)`=거짓, `pre(NeedPressB)`=거짓, `pre(SchedHoldB)`=거짓, `pre(StoppedB)`=거짓, `pre(RefillLeftB)`=0, `pre(OverTimeB)`=0, `pre(LowerAgeB)`=5100, `pre(LongRestB)`=거짓, `pre(PauseAgeB)`=3600100, `pre(RoomTimeB)`=0, `pre(SunTimeB)`=0, `pre(ShortTimeB)`=0, `pre(HotB)`=거짓, `pre(HotCapB)`=320, `pre(HeatLowB)`=거짓, `pre(ClearTimeB)`=0, `pre(StartHeldB)`=참, `pre(PrioHeldB)`=참, `pre(SunOnlyB)`=거짓, `pre(AuthAgeB)`=0, `SavedLampB`=Dark, `SavedUserB`=0, `SavedFaultB`=NoFault, `SavedNeedResetB`=거짓, `SavedPrioB`=거짓) | `RelayA`=거짓, `FaultA`=Leaking, `NeedResetA`=참, `LockA`=거짓 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S1892 | 다 차서 완료를 표시하며 카드 7로 잠겨 있던 차, 정전됐다가 전기가 막 돌아옴 → 완료를 표시한 채 그대로 잠겨 있다 (`HomeLimit`=500, `HomeLoad`=100, `Clock`=240, `CardId`=0, `ResetBtn`=거짓, `SolarSpare`=0, `pre(BackAge)`=-100, `pre(BadTime)`=60100, `pre(LastLoad)`=0, `pre(CardHeld)`=0, `pre(CardOff)`=0, `pre(CardWait)`=0, `pre(EvenTime)`=1100, `pre(GapLeft)`=0, `pre(ResetHeld)`=참, `SavedOk`=참, `OutageMin`=10, `CarA`=Full, `StartBtnA`=거짓, `StopBtnA`=거짓, `PrioBtnA`=거짓, `CableA`=320, `MeasA`=0, `SchedOnA`=거짓, `SolarOnA`=거짓, `LeakA`=거짓, `TempA`=250, `pre(RelayA)`=거짓, `pre(OfferA)`=0, `pre(PendingA)`=거짓, `pre(JoinLeftA)`=0, `pre(StopHeldA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(NeedPressA)`=거짓, `pre(SchedHoldA)`=거짓, `pre(StoppedA)`=거짓, `pre(RefillLeftA)`=0, `pre(OverTimeA)`=0, `pre(LowerAgeA)`=5100, `pre(LongRestA)`=거짓, `pre(PauseAgeA)`=3600100, `pre(RoomTimeA)`=0, `pre(SunTimeA)`=0, `pre(ShortTimeA)`=0, `pre(HotA)`=거짓, `pre(HotCapA)`=320, `pre(HeatLowA)`=거짓, `pre(ClearTimeA)`=0, `pre(StartHeldA)`=참, `pre(PrioHeldA)`=참, `pre(SunOnlyA)`=거짓, `pre(AuthAgeA)`=0, `SavedLampA`=Done, `SavedUserA`=7, `SavedFaultA`=NoFault, `SavedNeedResetA`=거짓, `SavedPrioA`=거짓, `CarB`=NoCar, `StartBtnB`=거짓, `StopBtnB`=거짓, `PrioBtnB`=거짓, `CableB`=320, `MeasB`=0, `SchedOnB`=거짓, `SolarOnB`=거짓, `LeakB`=거짓, `TempB`=250, `pre(RelayB)`=거짓, `pre(OfferB)`=0, `pre(PendingB)`=거짓, `pre(JoinLeftB)`=0, `pre(StopHeldB)`=거짓, `pre(HoldLiveB)`=거짓, `pre(NeedPressB)`=거짓, `pre(SchedHoldB)`=거짓, `pre(StoppedB)`=거짓, `pre(RefillLeftB)`=0, `pre(OverTimeB)`=0, `pre(LowerAgeB)`=5100, `pre(LongRestB)`=거짓, `pre(PauseAgeB)`=3600100, `pre(RoomTimeB)`=0, `pre(SunTimeB)`=0, `pre(ShortTimeB)`=0, `pre(HotB)`=거짓, `pre(HotCapB)`=320, `pre(HeatLowB)`=거짓, `pre(ClearTimeB)`=0, `pre(StartHeldB)`=참, `pre(PrioHeldB)`=참, `pre(SunOnlyB)`=거짓, `pre(AuthAgeB)`=0, `SavedLampB`=Dark, `SavedUserB`=0, `SavedFaultB`=NoFault, `SavedNeedResetB`=거짓, `SavedPrioB`=거짓) | `RelayA`=거짓, `LampA`=Done, `LockA`=참, `UserA`=7 | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S1942 | 두 대가 함께 충전하다가 정전됨, A는 예약이 없고 B만 예약(밤 11시~아침 7시), 새벽 4시, 전기가 돌아온 지 5분 → B가 먼저 시작하고 A는 1분을 기다린다 (`HomeLimit`=500, `HomeLoad`=100, `Clock`=240, `CardId`=0, `ResetBtn`=거짓, `SolarSpare`=0, `pre(BackAge)`=299900, `pre(BadTime)`=0, `pre(LastLoad)`=100, `pre(CardHeld)`=0, `pre(CardOff)`=0, `pre(CardWait)`=0, `pre(EvenTime)`=1100, `pre(GapLeft)`=0, `pre(ResetHeld)`=거짓, `pre(ClockHeld)`=240, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `PrioBtnA`=거짓, `CableA`=320, `MeasA`=0, `SchedOnA`=거짓, `SolarOnA`=거짓, `LeakA`=거짓, `TempA`=250, `pre(RelayA)`=거짓, `pre(OfferA)`=0, `pre(PendingA)`=거짓, `pre(JoinLeftA)`=0, `pre(StopHeldA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(NeedPressA)`=거짓, `pre(SchedHoldA)`=거짓, `pre(StoppedA)`=거짓, `pre(RefillLeftA)`=0, `pre(OverTimeA)`=0, `pre(LowerAgeA)`=5100, `pre(LongRestA)`=거짓, `pre(PauseAgeA)`=3600100, `pre(RoomTimeA)`=10000, `pre(SunTimeA)`=0, `pre(ShortTimeA)`=0, `pre(HotA)`=거짓, `pre(HotCapA)`=320, `pre(HeatLowA)`=거짓, `pre(ClearTimeA)`=0, `pre(StartHeldA)`=거짓, `pre(PrioHeldA)`=거짓, `pre(SunOnlyA)`=거짓, `pre(AuthAgeA)`=0, `pre(UserA)`=7, `pre(OwnerA)`=7, `pre(PausedA)`=참, `pre(BackA)`=참, `pre(BeenOnA)`=참, `pre(LockA)`=참, `pre(PrioA)`=거짓, `pre(FaultA)`=NoFault, `pre(NeedResetA)`=거짓, `pre(FaultCountA)`=0, `pre(LampA)`=Waiting, `pre(BeenFullA)`=거짓, `pre(MissedA)`=거짓, `pre(SkipA)`=거짓, `pre(WasOpenA)`=거짓, `pre(ExtraA)`=0, `CarB`=Request, `StartBtnB`=거짓, `StopBtnB`=거짓, `PrioBtnB`=거짓, `CableB`=320, `MeasB`=0, `SchedOnB`=참, `SolarOnB`=거짓, `LeakB`=거짓, `TempB`=250, `pre(RelayB)`=거짓, `pre(OfferB)`=0, `pre(PendingB)`=거짓, `pre(JoinLeftB)`=0, `pre(StopHeldB)`=거짓, `pre(HoldLiveB)`=거짓, `pre(NeedPressB)`=거짓, `pre(SchedHoldB)`=거짓, `pre(StoppedB)`=거짓, `pre(RefillLeftB)`=0, `pre(OverTimeB)`=0, `pre(LowerAgeB)`=5100, `pre(LongRestB)`=거짓, `pre(PauseAgeB)`=3600100, `pre(RoomTimeB)`=10000, `pre(SunTimeB)`=0, `pre(ShortTimeB)`=0, `pre(HotB)`=거짓, `pre(HotCapB)`=320, `pre(HeatLowB)`=거짓, `pre(ClearTimeB)`=0, `pre(StartHeldB)`=거짓, `pre(PrioHeldB)`=거짓, `pre(SunOnlyB)`=거짓, `pre(AuthAgeB)`=0, `pre(UserB)`=8, `pre(OwnerB)`=8, `pre(PausedB)`=참, `pre(BackB)`=참, `pre(BeenOnB)`=참, `pre(LockB)`=참, `pre(PrioB)`=거짓, `pre(FaultB)`=NoFault, `pre(NeedResetB)`=거짓, `pre(FaultCountB)`=0, `pre(LampB)`=Waiting, `pre(BeenFullB)`=거짓, `pre(MissedB)`=거짓, `pre(SkipB)`=거짓, `pre(WasOpenB)`=참, `pre(ExtraB)`=300, `SchedStartB`=1380, `SchedEndB`=420, `pre(SchedStartB)`=1380, `pre(SchedEndB)`=420) | `RelayA`=거짓, `RelayB`=참, `JoinLeftA`=60000, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S1943 | 두 대가 함께 충전하다가 새벽 2시부터 정전됨, 예약이 A는 아침 7시, B는 새벽 5시까지, 새벽 4시, 전기가 돌아온 지 5분 → 먼저 끝나는 B가 먼저 시작하고 A는 1분을 기다린다 (`HomeLimit`=500, `HomeLoad`=100, `Clock`=240, `CardId`=0, `ResetBtn`=거짓, `SolarSpare`=0, `pre(BackAge)`=299900, `pre(BadTime)`=0, `pre(LastLoad)`=100, `pre(CardHeld)`=0, `pre(CardOff)`=0, `pre(CardWait)`=0, `pre(EvenTime)`=1100, `pre(GapLeft)`=0, `pre(ResetHeld)`=거짓, `pre(ClockHeld)`=240, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `PrioBtnA`=거짓, `CableA`=320, `MeasA`=0, `SchedOnA`=참, `SolarOnA`=거짓, `LeakA`=거짓, `TempA`=250, `pre(RelayA)`=거짓, `pre(OfferA)`=0, `pre(PendingA)`=거짓, `pre(JoinLeftA)`=0, `pre(StopHeldA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(NeedPressA)`=거짓, `pre(SchedHoldA)`=거짓, `pre(StoppedA)`=거짓, `pre(RefillLeftA)`=0, `pre(OverTimeA)`=0, `pre(LowerAgeA)`=5100, `pre(LongRestA)`=거짓, `pre(PauseAgeA)`=3600100, `pre(RoomTimeA)`=10000, `pre(SunTimeA)`=0, `pre(ShortTimeA)`=0, `pre(HotA)`=거짓, `pre(HotCapA)`=320, `pre(HeatLowA)`=거짓, `pre(ClearTimeA)`=0, `pre(StartHeldA)`=거짓, `pre(PrioHeldA)`=거짓, `pre(SunOnlyA)`=거짓, `pre(AuthAgeA)`=0, `pre(UserA)`=7, `pre(OwnerA)`=7, `pre(PausedA)`=참, `pre(BackA)`=참, `pre(BeenOnA)`=참, `pre(LockA)`=참, `pre(PrioA)`=거짓, `pre(FaultA)`=NoFault, `pre(NeedResetA)`=거짓, `pre(FaultCountA)`=0, `pre(LampA)`=Waiting, `pre(BeenFullA)`=거짓, `pre(MissedA)`=거짓, `pre(SkipA)`=거짓, `pre(WasOpenA)`=참, `pre(ExtraA)`=300, `CarB`=Request, `StartBtnB`=거짓, `StopBtnB`=거짓, `PrioBtnB`=거짓, `CableB`=320, `MeasB`=0, `SchedOnB`=참, `SolarOnB`=거짓, `LeakB`=거짓, `TempB`=250, `pre(RelayB)`=거짓, `pre(OfferB)`=0, `pre(PendingB)`=거짓, `pre(JoinLeftB)`=0, `pre(StopHeldB)`=거짓, `pre(HoldLiveB)`=거짓, `pre(NeedPressB)`=거짓, `pre(SchedHoldB)`=거짓, `pre(StoppedB)`=거짓, `pre(RefillLeftB)`=0, `pre(OverTimeB)`=0, `pre(LowerAgeB)`=5100, `pre(LongRestB)`=거짓, `pre(PauseAgeB)`=3600100, `pre(RoomTimeB)`=10000, `pre(SunTimeB)`=0, `pre(ShortTimeB)`=0, `pre(HotB)`=거짓, `pre(HotCapB)`=320, `pre(HeatLowB)`=거짓, `pre(ClearTimeB)`=0, `pre(StartHeldB)`=거짓, `pre(PrioHeldB)`=거짓, `pre(SunOnlyB)`=거짓, `pre(AuthAgeB)`=0, `pre(UserB)`=8, `pre(OwnerB)`=8, `pre(PausedB)`=참, `pre(BackB)`=참, `pre(BeenOnB)`=참, `pre(LockB)`=참, `pre(PrioB)`=거짓, `pre(FaultB)`=NoFault, `pre(NeedResetB)`=거짓, `pre(FaultCountB)`=0, `pre(LampB)`=Waiting, `pre(BeenFullB)`=거짓, `pre(MissedB)`=거짓, `pre(SkipB)`=거짓, `pre(WasOpenB)`=참, `pre(ExtraB)`=180, `SchedStartA`=1380, `SchedEndA`=420, `pre(SchedStartA)`=1380, `pre(SchedEndA)`=420, `SchedStartB`=1380, `SchedEndB`=300, `pre(SchedStartB)`=1380, `pre(SchedEndB)`=300) | `RelayA`=거짓, `RelayB`=참, `JoinLeftA`=60000, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S1944 | 위와 같은데 A에 우선이 걸려 있음 → A가 먼저 시작하고 B는 1분을 기다린다 (`HomeLimit`=500, `HomeLoad`=100, `Clock`=240, `CardId`=0, `ResetBtn`=거짓, `SolarSpare`=0, `pre(BackAge)`=299900, `pre(BadTime)`=0, `pre(LastLoad)`=100, `pre(CardHeld)`=0, `pre(CardOff)`=0, `pre(CardWait)`=0, `pre(EvenTime)`=1100, `pre(GapLeft)`=0, `pre(ResetHeld)`=거짓, `pre(ClockHeld)`=240, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `PrioBtnA`=거짓, `CableA`=320, `MeasA`=0, `SchedOnA`=참, `SolarOnA`=거짓, `LeakA`=거짓, `TempA`=250, `pre(RelayA)`=거짓, `pre(OfferA)`=0, `pre(PendingA)`=거짓, `pre(JoinLeftA)`=0, `pre(StopHeldA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(NeedPressA)`=거짓, `pre(SchedHoldA)`=거짓, `pre(StoppedA)`=거짓, `pre(RefillLeftA)`=0, `pre(OverTimeA)`=0, `pre(LowerAgeA)`=5100, `pre(LongRestA)`=거짓, `pre(PauseAgeA)`=3600100, `pre(RoomTimeA)`=10000, `pre(SunTimeA)`=0, `pre(ShortTimeA)`=0, `pre(HotA)`=거짓, `pre(HotCapA)`=320, `pre(HeatLowA)`=거짓, `pre(ClearTimeA)`=0, `pre(StartHeldA)`=거짓, `pre(PrioHeldA)`=거짓, `pre(SunOnlyA)`=거짓, `pre(AuthAgeA)`=0, `pre(UserA)`=7, `pre(OwnerA)`=7, `pre(PausedA)`=참, `pre(BackA)`=참, `pre(BeenOnA)`=참, `pre(LockA)`=참, `pre(PrioA)`=참, `pre(FaultA)`=NoFault, `pre(NeedResetA)`=거짓, `pre(FaultCountA)`=0, `pre(LampA)`=Waiting, `pre(BeenFullA)`=거짓, `pre(MissedA)`=거짓, `pre(SkipA)`=거짓, `pre(WasOpenA)`=참, `pre(ExtraA)`=300, `CarB`=Request, `StartBtnB`=거짓, `StopBtnB`=거짓, `PrioBtnB`=거짓, `CableB`=320, `MeasB`=0, `SchedOnB`=참, `SolarOnB`=거짓, `LeakB`=거짓, `TempB`=250, `pre(RelayB)`=거짓, `pre(OfferB)`=0, `pre(PendingB)`=거짓, `pre(JoinLeftB)`=0, `pre(StopHeldB)`=거짓, `pre(HoldLiveB)`=거짓, `pre(NeedPressB)`=거짓, `pre(SchedHoldB)`=거짓, `pre(StoppedB)`=거짓, `pre(RefillLeftB)`=0, `pre(OverTimeB)`=0, `pre(LowerAgeB)`=5100, `pre(LongRestB)`=거짓, `pre(PauseAgeB)`=3600100, `pre(RoomTimeB)`=10000, `pre(SunTimeB)`=0, `pre(ShortTimeB)`=0, `pre(HotB)`=거짓, `pre(HotCapB)`=320, `pre(HeatLowB)`=거짓, `pre(ClearTimeB)`=0, `pre(StartHeldB)`=거짓, `pre(PrioHeldB)`=거짓, `pre(SunOnlyB)`=거짓, `pre(AuthAgeB)`=0, `pre(UserB)`=8, `pre(OwnerB)`=8, `pre(PausedB)`=참, `pre(BackB)`=참, `pre(BeenOnB)`=참, `pre(LockB)`=참, `pre(PrioB)`=거짓, `pre(FaultB)`=NoFault, `pre(NeedResetB)`=거짓, `pre(FaultCountB)`=0, `pre(LampB)`=Waiting, `pre(BeenFullB)`=거짓, `pre(MissedB)`=거짓, `pre(SkipB)`=거짓, `pre(WasOpenB)`=참, `pre(ExtraB)`=180, `SchedStartA`=1380, `SchedEndA`=420, `pre(SchedStartA)`=1380, `pre(SchedEndA)`=420, `SchedStartB`=1380, `SchedEndB`=300, `pre(SchedStartB)`=1380, `pre(SchedEndB)`=300) | `RelayA`=참, `RelayB`=거짓, `JoinLeftB`=60000, `LampB`=Waiting | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S1946 | A는 밤 11시~아침 7시 예약으로 충전하다가 2시간 정전되어 끝이 9시로 늦춰졌고, B는 밤 11시~아침 8시 예약으로 기다리던 중이라 끝이 그대로 8시임, 새벽 4시, 전기가 돌아온 지 5분 → 원래 끝 시각이 먼저 오는 A가 먼저 시작하고 B는 1분을 기다린다 (`HomeLimit`=500, `HomeLoad`=100, `Clock`=240, `CardId`=0, `ResetBtn`=거짓, `SolarSpare`=0, `pre(BackAge)`=299900, `pre(BadTime)`=0, `pre(LastLoad)`=100, `pre(CardHeld)`=0, `pre(CardOff)`=0, `pre(CardWait)`=0, `pre(EvenTime)`=1100, `pre(GapLeft)`=0, `pre(ResetHeld)`=거짓, `pre(ClockHeld)`=240, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `PrioBtnA`=거짓, `CableA`=320, `MeasA`=0, `SchedOnA`=참, `SolarOnA`=거짓, `LeakA`=거짓, `TempA`=250, `pre(RelayA)`=거짓, `pre(OfferA)`=0, `pre(PendingA)`=거짓, `pre(JoinLeftA)`=0, `pre(StopHeldA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(NeedPressA)`=거짓, `pre(SchedHoldA)`=거짓, `pre(StoppedA)`=거짓, `pre(RefillLeftA)`=0, `pre(OverTimeA)`=0, `pre(LowerAgeA)`=5100, `pre(LongRestA)`=거짓, `pre(PauseAgeA)`=3600100, `pre(RoomTimeA)`=10000, `pre(SunTimeA)`=0, `pre(ShortTimeA)`=0, `pre(HotA)`=거짓, `pre(HotCapA)`=320, `pre(HeatLowA)`=거짓, `pre(ClearTimeA)`=0, `pre(StartHeldA)`=거짓, `pre(PrioHeldA)`=거짓, `pre(SunOnlyA)`=거짓, `pre(AuthAgeA)`=0, `pre(UserA)`=7, `pre(OwnerA)`=7, `pre(PausedA)`=참, `pre(BackA)`=참, `pre(BeenOnA)`=참, `pre(LockA)`=참, `pre(PrioA)`=거짓, `pre(FaultA)`=NoFault, `pre(NeedResetA)`=거짓, `pre(FaultCountA)`=0, `pre(LampA)`=Waiting, `pre(BeenFullA)`=거짓, `pre(MissedA)`=거짓, `pre(SkipA)`=거짓, `pre(WasOpenA)`=참, `pre(ExtraA)`=300, `CarB`=Request, `StartBtnB`=거짓, `StopBtnB`=거짓, `PrioBtnB`=거짓, `CableB`=320, `MeasB`=0, `SchedOnB`=참, `SolarOnB`=거짓, `LeakB`=거짓, `TempB`=250, `pre(RelayB)`=거짓, `pre(OfferB)`=0, `pre(PendingB)`=거짓, `pre(JoinLeftB)`=0, `pre(StopHeldB)`=거짓, `pre(HoldLiveB)`=거짓, `pre(NeedPressB)`=거짓, `pre(SchedHoldB)`=거짓, `pre(StoppedB)`=거짓, `pre(RefillLeftB)`=0, `pre(OverTimeB)`=0, `pre(LowerAgeB)`=5100, `pre(LongRestB)`=거짓, `pre(PauseAgeB)`=3600100, `pre(RoomTimeB)`=10000, `pre(SunTimeB)`=0, `pre(ShortTimeB)`=0, `pre(HotB)`=거짓, `pre(HotCapB)`=320, `pre(HeatLowB)`=거짓, `pre(ClearTimeB)`=0, `pre(StartHeldB)`=거짓, `pre(PrioHeldB)`=거짓, `pre(SunOnlyB)`=거짓, `pre(AuthAgeB)`=0, `pre(UserB)`=8, `pre(OwnerB)`=8, `pre(PausedB)`=참, `pre(BackB)`=참, `pre(BeenOnB)`=거짓, `pre(LockB)`=거짓, `pre(PrioB)`=거짓, `pre(FaultB)`=NoFault, `pre(NeedResetB)`=거짓, `pre(FaultCountB)`=0, `pre(LampB)`=Waiting, `pre(BeenFullB)`=거짓, `pre(MissedB)`=거짓, `pre(SkipB)`=거짓, `pre(WasOpenB)`=참, `pre(ExtraB)`=0, `SchedStartA`=1380, `SchedEndA`=420, `pre(SchedStartA)`=1380, `pre(SchedEndA)`=420, `SchedStartB`=1380, `SchedEndB`=480, `pre(SchedStartB)`=1380, `pre(SchedEndB)`=480) | `RelayA`=참, `RelayB`=거짓, `JoinLeftB`=60000, `LampB`=Waiting | 승인 · 담당자 · 2026-12-26 |
| EVC-CHG-S1947 | 두 대가 함께 충전하다가 아침 6시부터 8시까지 정전됨, 예약이 A는 7시까지, B는 10시까지였음, 8시 5분, 전기가 돌아온 지 5분 → A의 원래 끝 시각은 이미 지났으므로 B가 먼저 시작하고 A는 1분을 기다린다 (`HomeLimit`=500, `HomeLoad`=100, `Clock`=485, `CardId`=0, `ResetBtn`=거짓, `SolarSpare`=0, `pre(BackAge)`=299900, `pre(BadTime)`=0, `pre(LastLoad)`=100, `pre(CardHeld)`=0, `pre(CardOff)`=0, `pre(CardWait)`=0, `pre(EvenTime)`=1100, `pre(GapLeft)`=0, `pre(ResetHeld)`=거짓, `pre(ClockHeld)`=485, `CarA`=Request, `StartBtnA`=거짓, `StopBtnA`=거짓, `PrioBtnA`=거짓, `CableA`=320, `MeasA`=0, `SchedOnA`=참, `SolarOnA`=거짓, `LeakA`=거짓, `TempA`=250, `pre(RelayA)`=거짓, `pre(OfferA)`=0, `pre(PendingA)`=거짓, `pre(JoinLeftA)`=0, `pre(StopHeldA)`=거짓, `pre(HoldLiveA)`=거짓, `pre(NeedPressA)`=거짓, `pre(SchedHoldA)`=거짓, `pre(StoppedA)`=거짓, `pre(RefillLeftA)`=0, `pre(OverTimeA)`=0, `pre(LowerAgeA)`=5100, `pre(LongRestA)`=거짓, `pre(PauseAgeA)`=3600100, `pre(RoomTimeA)`=10000, `pre(SunTimeA)`=0, `pre(ShortTimeA)`=0, `pre(HotA)`=거짓, `pre(HotCapA)`=320, `pre(HeatLowA)`=거짓, `pre(ClearTimeA)`=0, `pre(StartHeldA)`=거짓, `pre(PrioHeldA)`=거짓, `pre(SunOnlyA)`=거짓, `pre(AuthAgeA)`=0, `pre(UserA)`=7, `pre(OwnerA)`=7, `pre(PausedA)`=참, `pre(BackA)`=참, `pre(BeenOnA)`=참, `pre(LockA)`=참, `pre(PrioA)`=거짓, `pre(FaultA)`=NoFault, `pre(NeedResetA)`=거짓, `pre(FaultCountA)`=0, `pre(LampA)`=Waiting, `pre(BeenFullA)`=거짓, `pre(MissedA)`=거짓, `pre(SkipA)`=거짓, `pre(WasOpenA)`=참, `pre(ExtraA)`=55, `CarB`=Request, `StartBtnB`=거짓, `StopBtnB`=거짓, `PrioBtnB`=거짓, `CableB`=320, `MeasB`=0, `SchedOnB`=참, `SolarOnB`=거짓, `LeakB`=거짓, `TempB`=250, `pre(RelayB)`=거짓, `pre(OfferB)`=0, `pre(PendingB)`=거짓, `pre(JoinLeftB)`=0, `pre(StopHeldB)`=거짓, `pre(HoldLiveB)`=거짓, `pre(NeedPressB)`=거짓, `pre(SchedHoldB)`=거짓, `pre(StoppedB)`=거짓, `pre(RefillLeftB)`=0, `pre(OverTimeB)`=0, `pre(LowerAgeB)`=5100, `pre(LongRestB)`=거짓, `pre(PauseAgeB)`=3600100, `pre(RoomTimeB)`=10000, `pre(SunTimeB)`=0, `pre(ShortTimeB)`=0, `pre(HotB)`=거짓, `pre(HotCapB)`=320, `pre(HeatLowB)`=거짓, `pre(ClearTimeB)`=0, `pre(StartHeldB)`=거짓, `pre(PrioHeldB)`=거짓, `pre(SunOnlyB)`=거짓, `pre(AuthAgeB)`=0, `pre(UserB)`=8, `pre(OwnerB)`=8, `pre(PausedB)`=참, `pre(BackB)`=참, `pre(BeenOnB)`=참, `pre(LockB)`=참, `pre(PrioB)`=거짓, `pre(FaultB)`=NoFault, `pre(NeedResetB)`=거짓, `pre(FaultCountB)`=0, `pre(LampB)`=Waiting, `pre(BeenFullB)`=거짓, `pre(MissedB)`=거짓, `pre(SkipB)`=거짓, `pre(WasOpenB)`=참, `pre(ExtraB)`=235, `SchedStartA`=1380, `SchedEndA`=420, `pre(SchedStartA)`=1380, `pre(SchedEndA)`=420, `SchedStartB`=1380, `SchedEndB`=600, `pre(SchedStartB)`=1380, `pre(SchedEndB)`=600) | `RelayA`=거짓, `RelayB`=참, `JoinLeftA`=60000, `LampA`=Waiting | 승인 · 담당자 · 2026-12-26 |

사람이 보지 않고 자동 보관한 상황 1449개는 `situations/EVC-CHG.yaml`에 있습니다. 결과가 바뀌면 빌드가 알려 줍니다.

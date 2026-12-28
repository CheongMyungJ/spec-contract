# SR-IOV와 Virtualization Management

가상 머신에 컨트롤러를 하나씩 넘겨줄 수 있게 부 컨트롤러를 두고 자원을 나누는 방법이다. [5.22, 8.5]

| 문서 | 내용 |
|---|---|
| 이 문서 | 구성, 자원 배정, 명령, Online과 Offline, 치명적 오류 |
| [secondary-controllers.md](secondary-controllers.md) | 부 컨트롤러가 보고하고 지원하는 것 |
| [secondary-offline.md](secondary-offline.md) | ACT=7h로 내릴 때 남은 쓰기 마치기와 저장된 Feature 값 지우기 |
| [secondary-write-share.md](secondary-write-share.md) | 부 컨트롤러 사이의 쓰기 처리량 나누기 |
| [secondary-allocation-log.md](secondary-allocation-log.md) | 주 컨트롤러가 리셋되기 전의 배정 기록(로그 D3h) |

`[결정]` SR-IOV와 Virtualization Enhancements를 지원한다. [부 컨트롤러 규칙](secondary-controllers.md)은 이 기능이 있어야 쓸 수 있다.

## 구성

`[결정]`

| 컨트롤러 | PCI Function | 역할 |
|---|---|---|
| I/O 컨트롤러 | SR-IOV capability가 있는 Physical Function(PF) | 주 컨트롤러. 규격이 반드시 그렇게 정한다 [8.5] |
| 부 컨트롤러 | 위 PF의 Virtual Function(VF) | I/O 컨트롤러. 자기 PF의 주 컨트롤러에 딸린다 |
| [관리 전용 컨트롤러](controller-types.md) | SR-IOV capability가 없는 PF | 주 컨트롤러도 부 컨트롤러도 아니다 |

- SR-IOV capability가 있는 PF인 컨트롤러는 모두 주 컨트롤러이고, VF인 컨트롤러는 모두 자기 PF의 부 컨트롤러이다. 예외를 두지 않는다. [8.5]
- 주 컨트롤러는 Virtualization Management 명령, CNS 14h와 15h, [Namespace Management](namespace-management.md)를 모두 지원하고 OACS 비트 7과 3을 1로 보고한다. 부 컨트롤러를 하나 이상 둔다. [8.5]
- PF마다 부 컨트롤러 32개를 둔다(TotalVFs=InitialVFs=32). VF가 8번 이후의 Function 번호를 쓰므로 ARI capability도 둔다.
- First VF Offset과 VF Stride는 고정값이다. VF의 번호가 같은 포트의 다른 Function과 겹치지 않고 255를 넘지 않게 정한다. [CNTLID](controller-id.md)도 이 번호로 만든다.
- 이미 출하한 제품은 펌웨어를 갱신해도 SR-IOV capability를 두지 않는다. PCI 구성과 [CNTLID](controller-id.md#바뀌지-않게-하기)를 그대로 유지하기 위해서다. 이때 OACS 비트 7은 0이고, 이 문서의 나머지와 부 컨트롤러 규칙은 적용할 대상이 없다.
- SR-IOV를 켜지 않은 호스트에서도 PF는 혼자 정상 동작해야 한다. [8.5.4]

### VF의 레지스터

- VF의 Class Code는 I/O 컨트롤러와 같고, 규격을 모두 지키는 컨트롤러여야 한다. [8.5.4]
- VF BAR0/BAR1의 배치는 [PF의 BAR0/BAR1](pci-interrupt-capabilities.md#표와-pba의-위치)과 같다. MSI-X 표와 PBA도 여기에 둔다.
- `[결정]` VF에는 CMB와 PMR을 두지 않는다. CAP.CMBS와 CAP.PMRS는 0이고 VF BAR2~BAR5는 0h이다. VF BAR2/BAR3을 메모리 공간으로 쓰면 MSI-X 표와 PBA만 둘 수 있기 때문이다. [8.5.4]
- VF BAR2로 Index/Data Pair를 지원하면 안 된다. [8.5.4]
- `[결정]` VF는 MSI-X만 지원한다. MSI capability를 두지 않고 INTx도 쓰지 않는다.
- VF MSE를 1에서 0으로 바꾸면 레지스터가 보이지 않을 뿐, 컨트롤러를 리셋하지 않고 값도 유지한다. [8.5.4]
- 구성 공간의 나머지는 PCI-SIG의 SR-IOV 규격을 따른다. Identify Controller의 VID와 SSVID는 PF의 값과 같다. `[결정]`

## 자원

`[결정]` VQ Resource(SQ와 CQ 한 쌍)와 VI Resource(MSI-X vector 하나)를 모두 지원한다. 따라서 부 컨트롤러의 큐와 vector는 **모두 Flexible Resource**여야 한다. Private Resource를 섞지 않는다. [8.5]

| 항목 | 값 `[결정]` |
|---|---|
| 부 컨트롤러 하나의 최대(VQFRSM, VIFRSM) | 각각 9. Admin 큐 하나와 I/O 큐 8쌍, vector 9개 |
| 주 컨트롤러마다의 Flexible 전체(VQFRT, VIFRT) | 각각 288. 32개에 모두 최대로 줄 수 있다 |
| 주 컨트롤러의 Private(VQPRT, VIPRT) | 하드웨어가 지원하는 수. 규격의 최소는 VQ 2, VI 1 [8.5.1, 8.5.2] |
| 주 컨트롤러에 준 Flexible(VQRFAP, VIRFAP)의 출하 값 | 0 |
| VQGRAN | 4. [큐 회로의 묶음](#큐-자원을-4개씩-배정하기)과 같다 |
| VIGRAN | 1 |

- 하드웨어 자원이 모자란 모델은 수를 줄여도 된다. 이때도 부 컨트롤러마다 최소한 VQ 2, VI 1을 줄 수 있어야 한다. 큐를 4개씩 배정한다고 최대치를 늘리지는 않는다. `[제품]`
- 주 컨트롤러마다 Private Resource로 큐 쌍을 2개 이상, vector를 1개 이상 둔다. vector 0은 늘 주 컨트롤러의 것이다. Private Resource가 0부터의 낮은 번호를 차지한다. [8.5, 8.5.1, 8.5.2]
- 모든 컨트롤러의 VI Resource는 **MSI-X vector**이다. 종류를 섞지 않는다. [8.5.2] 주 컨트롤러가 MSI도 지원하지만 MSI vector는 VI Resource로 다루지 않는다.
- Flexible Resource 하나는 주 컨트롤러 하나만 배정하고 뺄 수 있다. 주 컨트롤러끼리 나누어 쓰지 않는다. 한 번에 한 컨트롤러에만 배정한다. 컨트롤러가 받은 큐와 vector의 번호는 0부터 빈틈없이 이어진다. [8.5]
- 부 컨트롤러의 [Number of Queues](initialization.md#io-큐-수-정하기-fid-07h)와 MSIXCAP.MXC.TS는 배정받은 수에 맞춘다. 예: VQ 8, VI 8 → I/O 큐 7쌍, TS=7. TS는 Offline일 때만 바꾼다. [8.5.2] VI Resource가 없으면 TS는 예약이다.
- **새로 배정한 VI Resource의 MSI-X 표 항목은 기본값으로 되돌린다.** [8.5.2] `[결정]` VI를 배정할 때마다 그 부 컨트롤러의 모든 항목을 Message Address와 Message Data 0h, Mask 비트 1로 하고 PBA의 Pending 비트를 0으로 한다. 배정 명령을 완료하기 전에 마친다. 이전 가상 머신의 주소로 메시지를 보내지 않게 한다.

### 큐 자원을 4개씩 배정하기

`[제품]` 큐 회로가 4개씩 묶여 있다. 두 컨트롤러가 한 묶음을 나누어 쓰면 한쪽 부하 때문에 다른 쪽이 느려진다.

- `[제품]` 부 컨트롤러에 VQ Resource를 배정할 때(ACT=8h, RT=VQ) NR이 4의 배수가 아니면 **다음 4의 배수로 올려** 배정한다.
- `[제품]` 올린 수가 부 컨트롤러의 최대(VQFRSM)를 넘거나 남은 자원보다 많으면 **요청한 수만** 배정한다. 중간 수로 올리지 않는다. `[결정]` 요청한 수도 남아 있지 않으면 Invalid Resource Identifier로 중단한다.
- `[결정]` 실제로 배정한 수를 CQE Dword 0(NRM), CNS 15h의 NVQ, CNS 14h의 VQRFA에 넣는다. 규격은 NRM이 요청한 수보다 큰 것을 허용한다. [Figure 330] 호스트는 이 값으로 올라간 것을 안다.
- `[결정]` NR의 한도(VQFRSM)는 올리기 전의 값으로 검사한다. 요청한 수가 한도를 넘지 않으면 올린 수가 넘는다고 중단하지 않는다. NR=0h은 0개이다.
- `[결정]` 수뿐 아니라 실제 회로도 묶음에 맞춘다. 아무도 쓰지 않는 묶음부터 배정하고, 그런 묶음이 모자랄 때만 다른 컨트롤러와 나누어 쓴다. 4의 배수가 아니면 나머지를 묶음 하나에 모은다. 주 컨트롤러의 Private Resource는 Flexible Resource와 같은 묶음에 두지 않는다.
- `[결정]` 나누어 쓰던 묶음의 자원이 나중에 비어도 이미 배정한 것을 옮기거나 늘리지 않는다. 배정은 Offline일 때만 바꿀 수 있다. [8.5.3]
- `[결정]` VI Resource와, 주 컨트롤러에 주는 VQ Resource(ACT=1h)는 올리지 않는다. 요청이 부 컨트롤러의 큐 자원만 말했기 때문이다. 주 컨트롤러에도 4의 배수로 주기를 VQGRAN으로 권한다.

| 남은 VQ(대상의 것 포함) | NR | 배정 |
|---|---|---|
| 288 | 5 | 8 |
| 288 | 8 | 8 |
| 288 | 9 | 9. 12는 최대 9를 넘는다 |
| 6 | 5 | 5. 8개가 남아 있지 않다 |
| 7 | 2 | 4 |
| 3 | 4 | Invalid Resource Identifier |

## 조회

주 컨트롤러에서만 지원한다. `[결정]` 다른 컨트롤러에서는 Invalid Field in Command로 중단한다.

| CNS | 내용 |
|---|---|
| 14h | Primary Controller Capabilities. 형식은 Figure 256. PORTID는 PXLCAP.PN, CRT는 03h이고 나머지는 위의 값과 현재 배정된 수이다. **CRT에 표시한 자원의 종류는 딸린 부 컨트롤러가 모두 지원해야 한다.** [5.15.2.10] CNTID가 가리키는 주 컨트롤러의 값을 반환한다. `[결정]` 다른 주 컨트롤러도 가리킬 수 있고, 주 컨트롤러의 번호가 아니면 Invalid Field in Command로 중단한다 |
| 15h | Secondary Controller List. 형식은 Figure 257, 258. CNTID 이상의 번호를 가진 부 컨트롤러를 번호 순으로 넣는다. **Offline이거나 VF가 꺼진 것도 넣는다** |

## Virtualization Management 명령 (1Ch)

주 컨트롤러만 지원하고 OACS 비트 7을 1로 보고한다. 다른 컨트롤러는 Invalid Command Opcode로 중단한다. NSID는 쓰지 않고 데이터를 전송하지 않는다. [5.22]

CDW10의 비트 31:16이 대상 CNTLID, 10:08이 자원의 종류(RT. 000b VQ, 001b VI), 03:00이 동작(ACT)이다. CDW11 비트 15:00이 자원의 수(NR)이다.

| ACT | 동작 |
|---|---|
| 1h | 이 주 컨트롤러에 줄 Flexible Resource의 수를 정한다. **Controller Reset이 아닌** 다음 Controller Level Reset부터 적용한다. 전원 주기와 리셋에서 유지한다 |
| 7h | 부 컨트롤러를 Offline으로 하고 Flexible Resource를 모두 뺀다. [이미 가져온 쓰기를 매체에 기록하고, 저장된 Feature 값을 지운 뒤](secondary-offline.md) 완료한다 `[제품]` |
| 8h | Offline인 부 컨트롤러에 NR개를 배정한다. VQ는 [4의 배수로 올린다](#큐-자원을-4개씩-배정하기) `[제품]`. `[결정]` 이미 배정된 수에 더하지 않고 새 수로 바꾼다 |
| 9h | 부 컨트롤러를 Online으로 한다 |
| 나머지 | 예약. Invalid Field in Command로 중단 |

위에서부터 검사한다. `[결정]` 순서는 규격이 정하지 않는다. 중단하면 아무것도 바꾸지 않는다.

| 조건 | 상태 |
|---|---|
| ACT나, ACT=1h, 8h의 RT가 예약 값 | Invalid Field in Command |
| 1h: CNTLID가 이 주 컨트롤러가 아님. 7h~9h: 이 주 컨트롤러에 딸린 부 컨트롤러가 아님 | Invalid Controller Identifier |
| 8h: 대상이 Offline이 아님 | Invalid Secondary Controller State |
| 9h: VQ가 2보다 적거나 VI가 없음, 주 컨트롤러가 활성화되어 있지 않음(CC.EN과 CSTS.RDY가 모두 1이 아님), VF Enable이나 NumVFs 때문에 VF가 꺼져 있음 | Invalid Secondary Controller State |
| 1h: NR이 VQFRT(VIFRT)보다 큼. 8h: NR이 VQFRSM(VIFRSM)보다 큼 | Invalid Number of Controller Resources |
| 1h, 8h: NR이 남은 Flexible Resource보다 많음 | Invalid Resource Identifier |

- 남은 수에는 대상 컨트롤러에 이미 배정된 것도 넣는다. `[결정]` 배정을 줄이거나 같은 수로 다시 정하는 요청이 실패하지 않게 한다. ACT=1h로 예약한 수도 남은 것에서 뺀다.
- 1h와 8h는 CQE Dword 0 비트 15:00에 배정한 수를 넣는다. 8h의 VQ는 [실제로 배정한 수](#큐-자원을-4개씩-배정하기)이고 나머지는 요청한 수와 같다. `[결정]` 7h와 9h는 0h이다.
- `[결정]` 이미 Online인 것을 Online으로, 이미 Offline인 것을 Offline으로 하는 요청은 성공으로 완료한다. Offline 요청이면 남은 자원도 뺀다.
- `[결정]` 같은 부 컨트롤러에 대한 명령은 하나씩 처리한다. 대상이 다르면 함께 진행한다. 부 컨트롤러 하나의 쓰기를 기다리는 7h가 다른 명령을 막으면 안 된다. 남은 자원의 계산과 배정은 원자적으로 한다.
- 7h는 오래 걸릴 수 있으므로 뒤로 넘기고 [조회 명령](admin-commands.md#조회-명령을-바로-처리하기)을 계속 처리한다.

## Online과 Offline

| 상태 | 뜻 [8.5.3] |
|---|---|
| Online | 호스트가 쓸 수 있다. 필요한 자원이 배정되어 있다. CC.EN을 1로 써서 활성화할 수 있다 |
| Offline | 쓸 수 없다. **CSTS.CFS는 1이다.** 다른 레지스터 값은 정해지지 않으며, `[결정]` 0h로 읽히고 쓰기를 무시한다 |

부 컨트롤러는 언제나 둘 중 하나이다. 다음이면 명령이 없어도 Offline이 된다. [8.5.3]

- 딸린 주 컨트롤러가 꺼지거나(CC.EN=0) Controller Level Reset됨
- VF Enable이 0이 되거나, NumVFs가 그 VF를 켜지 않는 값이 됨

나머지 규칙

- Online에서 Offline이 되면 Flexible Resource를 모두 뺀다. [8.5.3] 주 컨트롤러가 리셋되거나 꺼지면 이미 Offline이던 부 컨트롤러에 배정해 둔 것도 뺀다. `[결정]` 리셋 뒤에는 배정된 수가 모두 0이다. 전원이 들어온 직후에는 모두 Offline이고 배정된 자원이 없다. `[결정]`
- Offline인 부 컨트롤러의 VF에 Function Level Reset이 일어나도 배정한 자원은 남는다. Online인 것의 리셋은 Online을 유지한다. `[결정]` 호스트가 Offline, 배정, FLR, Online의 순서로 켜기 때문이다. [8.5.3]
- 자원의 배정(8h)과 Offline에 따른 회수 말고는 배정된 수를 바꾸지 않는다. 배정은 Offline일 때만 한다. [8.5, 8.5.3]
- Offline이 될 때 남은 명령은 이유에 따라 다르게 다룬다. 7h이면 [가져온 쓰기를 마친 뒤](secondary-offline.md#순서) Offline으로 한다. `[제품]` 위의 두 이유이면 [기다리지 않는다](secondary-offline.md#다른-이유로-offline이-될-때). `[결정]`
- `[결정]` Offline이 되는 것은 그 부 컨트롤러의 Controller Level Reset처럼 다룬다. I/O 큐와 저장되지 않는 Feature 값이 없어지고, 성공으로 완료한 쓰기는 잃지 않는다. 그 뒤에는 호스트 메모리에 접근하지 않는다.
- 주 컨트롤러의 리셋으로 Offline이 되면 이전 배정을 [로그 D3h](secondary-allocation-log.md)에 남긴다. `[제품]`
- `[결정]` 네임스페이스 연결은 Offline에서도 유지하고, Offline인 컨트롤러에도 연결할 수 있다.
- `[결정]` Offline의 CFS=1은 고장이 아니다. 장애 표시등이나 텔레메트리 캡처의 원인으로 보지 않는다.

### 부 컨트롤러에 치명적 오류가 났을 때

`[제품]` 오류가 난 부 컨트롤러는 **CSTS.CFS만 1로 하고, 배정된 자원을 빼지 않는다.** 자원을 회수하면 가상 머신이 리셋만으로는 회복하지 못한다.

- `[결정]` CFS를 1로 하는 모든 원인에 적용한다. [Bus Master가 오래 꺼진 것](bus-master-disable.md#너무-오래-켜지지-않을-때)과 [Keep Alive 만료](keep-alive.md#만료했을-때)도 같다.
- `[결정]` 상태는 Online으로 남는다. CNS 15h의 SCS는 1이고 NVQ와 NVI도 그대로이다. 하이퍼바이저는 CFS가 아니라 SCS로 Offline과 고장을 구별한다.
- `[결정]` 가상 머신이 CC.EN을 끄거나 Function Level Reset을 하면 CFS가 0이 되고, 같은 수의 큐와 vector로 다시 활성화할 수 있다. 예외는 [캐시를 기록하지 못한 셧다운](shutdown.md#캐시를-매체에-기록하지-못할-때)뿐이며, 이때는 Function Level Reset으로 벗어난다.
- `[결정]` 부 컨트롤러 하나를 되살리려고 주 컨트롤러를 스스로 리셋하지 않는다. 그러면 딸린 부 컨트롤러가 모두 자원을 잃는다. 주 컨트롤러의 CFS가 1이 된 것만으로도 부 컨트롤러를 Offline으로 하지 않는다.
- CFS가 1인 동안에도 하이퍼바이저가 7h를 보내거나 주 컨트롤러가 리셋되면 규칙대로 Offline이 되고 자원을 뺀다. 오류가 이유가 아니기 때문이다.

### 호스트가 켜는 순서

규격의 권장이다. [8.5.3] 이 순서를 따르면 Online이 되기 전에 MSIXCAP.MXC.TS가 배정한 수로 바뀐다.

1. 7h로 부 컨트롤러를 Offline으로 한다.
2. 8h로 VQ Resource와 VI Resource를 배정한다.
3. Controller Level Reset을 한다. VF이면 VF의 Function Level Reset으로 한다.
4. 9h로 Online으로 한다.

`[결정]` 컨트롤러는 1이나 3을 건너뛰었다고 9h를 거절하지 않는다. 표의 조건만 검사한다.

예: 주 컨트롤러 A의 부 컨트롤러 V를 켜기

| 명령(A로 보냄) | 결과 |
|---|---|
| ACT=9h, V | Invalid Secondary Controller State. 자원이 없다 |
| ACT=8h, RT=VQ, NR=6, 이어서 RT=VI, NR=6 | 성공. Dword 0은 VQ 8, VI 6 |
| V에 FLR, 이어서 ACT=9h | 성공. V를 활성화할 수 있다 |
| ACT=8h, RT=VQ, NR=4 | Invalid Secondary Controller State. Online이다 |
| A에 Controller Reset | V는 Offline이 되고 자원이 빠진다. 로그 D3h에 V의 VQ 8, VI 6이 다시 Online이 될 때까지 남는다 |

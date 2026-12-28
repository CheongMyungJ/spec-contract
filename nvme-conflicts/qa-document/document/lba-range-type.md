# LBA Range Type (FID 03h)

네임스페이스 안의 LBA 범위마다 용도와 속성을 적어 두는 선택 기능이다. [5.21.1.3]

## 지원하지 않음

`[결정]` 지원하지 않는다. Set Features와 Get Features는 NSID와 관계없이 Invalid Field in Command로 중단한다. [7.8] 규격은 NSID=FFFFFFFFh인 Set Features도 같은 상태로 중단하게 하므로 어긋나지 않는다. [5.21.1.3]

- 이 기능은 호스트가 적어 둔 힌트를 보관해 돌려줄 뿐 컨트롤러의 동작을 바꾸지 않으므로, 선택 기능인 채로 둔다.

## 지원하게 되면 지킬 조건

아래는 지원하는 구성에서만 적용한다. [5.21.1.3]

- NSID=FFFFFFFFh인 Set Features는 Invalid Field in Command로 중단한다.
- 가장 최근에 성공한 Set Features의 내용만 유지한다. 저장할 수 없는 기능으로 두면 현재 값을 전원과 리셋을 거쳐 유지한다. [Figure 275]
- CDW11 비트 05:00이 NUM(범위의 수, 0's based)이다. Get Features에서는 무시하고, 유효한 범위의 수를 CQE Dword 0에 같은 형식으로 반환한다.
- 데이터는 4,096바이트이고 물리적으로 연속이어야 한다. 64바이트 항목이 최대 64개이다.

| 항목의 바이트 | 필드 | 값 |
|---|---|---|
| 00 | Type | 0h General Purpose, 1h Filesystem, 2h RAID, 3h Cache, 4h Page / swap file, 80h~FFh 공급사 고유, 나머지 예약 |
| 01 | Attributes | 비트 0: 1이면 덮어써도 된다. 0이면 덮어쓰지 않는 것이 권장된다. 비트 1: 1이면 OS/EFI/BIOS에 숨기고 0이면 보이게 하는 것이 권장된다. 비트 7:2는 예약 |
| 23:16 | SLBA | 시작 LBA |
| 31:24 | NLB | 블록 수. 0's based |
| 47:32 | GUID | 범위의 종류를 나타내는 식별자 |
| 15:02, 63:48 | 예약 | 0h |

- Set Features에서 NUM보다 뒤에 있는 쓰지 않는 항목은 반드시 무시한다. Get Features에서는 0으로 채울 수 있다.
- 필드의 내용을 검사할 의무는 없다. 범위의 순서는 자유롭다. 범위가 겹치는지 검사한다면, 겹쳤을 때 Overlapping Range를 반환하는 것이 권장된다.
- 권장하는 기본값은 NUM=0h, 항목 하나이다. Type 0h, Attributes 1h, SLBA 0h, NLB는 네임스페이스 전체, GUID는 0h나 세계에서 유일한 값이다.

호스트가 지키는 전제(권장): 범위를 서로 겹치지 않게 한다. 네임스페이스의 크기나 LBA 형식이 바뀌면 범위가 뜻한 위치를 가리키는지 다시 확인한다.

# 네임스페이스의 I/O 크기와 정렬 권장값

Identify Namespace의 NOIOB, NPWG, NPWA, NPDG, NPDA, NOWS를 정하는 방법이다. [5.15.2.1, 8.25] 나머지 필드는 [identify-namespace.md](identify-namespace.md)에, 스트림 쓰기의 단위(SWS, SGS)는 [streams.md](streams.md#sws와-sgs)에 있다.

- 모두 호스트에 주는 권장값이다. **맞지 않는 크기나 정렬의 명령도 올바르게 처리해야 한다.** 느려질 수는 있다. [8.25] 이 값을 이유로 명령을 중단하지 않는다. 맞지 않는 Write는 [횟수를 세고](write-hint-violation-log.md), 할당 해제는 [NPDG 단위를 통째로 덮는 부분만](dataset-management.md#npdg-단위로만-해제하기) 한다. `[제품]`
- 바이트를 블록 수로 바꿀 때는 논리 블록의 **데이터 크기**(2^LBADS)로 나눈다. 메타데이터는 이어 붙였더라도 넣지 않는다. `[결정]`
- NOIOB는 블록 수 그대로 적는다. 나머지 다섯은 **0's based**라 1을 뺀다.
- 포맷으로 블록 크기가 바뀌면 [포맷이 완료될 때](format-progress.md#0h로-바꾸는-때) 새 값으로 바꾼다. `[결정]`

## 형식마다의 값

| 바이트 | 필드 | 크기 | 512바이트 블록 | 4,096바이트 블록 |
|---|---|---|---|---|
| 47:46 | NOIOB | 256 KiB `[제품]` | 512 | 64 |
| 47:46 | NOIOB, 메타데이터를 이어 붙인 형식 | 보고하지 않음 `[제품]` | 0 | 0 |
| 65:64, 67:66 | NPWG, NPWA | 32 KiB | 63 | 7 |
| 69:68, 71:70 | NPDG, NPDA | 1 MiB | 2,047 | 255 |
| 73:72 | NOWS | 128 KiB | 255 | 31 |

## NOIOB

- `[제품]` 256 KiB에 해당하는 블록 수를 보고한다.
- `[제품]` 메타데이터를 블록에 이어 붙이는 형식으로 포맷된 네임스페이스에서는 0h로 한다. 매체 줄무늬 경계가 블록 한가운데에 걸려 호스트가 나눌 자리를 정할 수 없기 때문이다. 0h는 경계를 보고하지 않는다는 뜻이다.
- "이어 붙이는 형식"은 메타데이터 크기(MS)가 0이 아니고 FLBAS 비트 4가 1인 것이다. 메타데이터가 없으면 비트 4는 뜻이 없으므로 256 KiB로 보고한다. 메타데이터를 따로 된 버퍼로 보내는 형식도 256 KiB이다. `[결정]`
- `[결정]` 첫 경계는 LBA 0이다. 실제 매체 줄무늬도 여기에 맞춰 배치한다.

## 쓰기와 할당 해제의 단위

`[제품]` 형식을 바꿔도 바이트로 따진 단위가 같아야 호스트가 파티션과 파일 시스템의 배치를 그대로 쓸 수 있다.

- `[제품]` 어떤 LBA 형식으로 포맷하든 NPWG는 32 KiB, NPDG는 1 MiB에 해당하는 값이다. 메타데이터가 있거나 이어 붙여도 같다.
- `[결정]` 정렬인 NPWA는 NPWG와, NPDA는 NPDG와 같은 값이다. 규격은 NPWG가 NPWA의 배수, NPDG가 NPDA의 배수이기를 권장한다. 같은 값이면 늘 만족하고, 정렬도 형식과 관계없이 같다.
- `[결정]` LBA 형식을 더할 때 이 크기들이 블록 데이터 크기의 정수배인지 확인한다.
- NPWG는 MDTS 이하가 권장된다. 32 KiB는 가장 작은 MDTS([부 컨트롤러](secondary-controllers.md#최대-전송-크기)의 256 KiB)보다 작다.

## NOWS

- NVM Set에 속한 네임스페이스의 NOWS는 그 NVM Set의 [Optimal Write Size](nvm-sets.md#nvm-set-list-identify-cns-04h)와 **같은 크기여야 한다.** Optimal Write Size는 바이트 단위이다.
- `[결정]` 둘 다 128 KiB로 고정한다. 근거는 다음과 같다.
  - 지원하는 모든 형식이 나타낼 수 있어, NVM Set 안에 형식이 다른 네임스페이스가 섞여도 하나로 정할 수 있다.
  - NOWS는 NPWG(32 KiB)의 배수가 권장된다. [5.15.2.1, 8.25.1]
  - NOWS는 MDTS 이하가 권장된다. 256 KiB로 하면, 이어 붙인 메타데이터도 [전송 길이에 들어가므로](data-pointer-check.md#전송과의-순서) 부 컨트롤러에서 256 KiB 한도를 넘는다.

## 호스트가 지키는 전제 (권장)

[5.15.2.1, 8.25]

- Read, Compare, Verify, Write, Write Uncorrectable, Write Zeroes가 NOIOB 경계를 넘지 않게 한다. [8.25.1]
- Write, Write Uncorrectable, Write Zeroes는 블록 수를 NPWG의 배수로, SLBA를 NPWA에 맞춰 보낸다. 스트림 쓰기이면 블록 수를 [SWS](streams.md#sws와-sgs)의 배수로도 맞춘다. SWS는 NPWG의 배수이다. [8.25]
- 할당 해제하는 범위는 저마다 블록 수를 NPDG의 배수로, 시작을 NPDA에 맞춘다. 맞추지 않은 앞뒤 블록은 해제되지 않는다.
- Streams가 켜져 있고 스트림에 속한 블록을 해제할 때는 NPDG, NPDA나 NVM Set의 값보다 [SGS](streams.md#sws와-sgs)를 먼저 따른다. Streams가 꺼져 있거나 스트림에 속하지 않은 블록이면 NPDG와 NPDA를 따른다. [8.25.1]
- 쓰기는 적어도 NPWG와 NPWA에 맞추고, 가장 좋은 성능을 내려면 NOWS에 맞춘다. [8.25.1]
- NVM Set을 지원하므로 네임스페이스의 NOWS를 쓴다. NVM Set의 Optimal Write Size가 지정되지 않았어도 같다. NOWS가 정해지지 않은 네임스페이스(OPTPERF=0)이면 NVM Set의 Optimal Write Size를 쓴다. [8.25.1]

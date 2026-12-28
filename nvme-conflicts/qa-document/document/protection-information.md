# 보호 정보(Protection Information) 검사

보호 정보로 포맷된 네임스페이스에만 적용한다. 그 밖의 네임스페이스에서는 PRACT와 PRCHK를 무시한다. [6.5] 다만 [Verify](verify.md#필드)는 PRACT가 0이 아니면 언제나 중단한다. [6.14] Write에서 보호 정보를 만들어 넣는 방법은 [write.md](write.md#보호-정보)에, 검사에 실패한 Read가 호스트로 보내는 범위는 [read-verify.md](read-verify.md#보호-정보-오류와-전송)에 있다.

## 검사 항목

PRCHK에서 1로 설정된 비트의 필드를 검사한다. 0인 필드는 검사하지 않는다. [6.5, 8.3.2]

| PRCHK 비트 | 필드 | 비교 대상 |
|---|---|---|
| 2 | Guard | 논리 블록 데이터로 계산한 CRC-16 |
| 1 | Application Tag | 명령의 LBAT/ELBAT. LBATM/ELBATM에서 1인 비트만 비교 |
| 0 | Reference Tag | 계산된 reference tag (Type 1, 2) |

- 계산된 reference tag는 첫 블록이 ILBRT/EILBRT이고 블록마다 1씩 늘어난다. [8.3.2] `[결정]` FFFFFFFFh 다음은 0h이다.
- Type 3이면 [아래](#type-3에서-prchk-비트-01)를 따른다.
- Compare는 호스트가 보낸 보호 정보와 매체에서 읽은 보호 정보를 모두 검사한다. [8.3.1.4]
- 결합 명령에서는 Compare와 Write를 각각의 명령으로 보고 검사한다. [8.3.1.3]

### Type 1의 ILBRT와 EILBRT

- **PRCHK 비트 0=1이고 ILBRT(Write)나 EILBRT(Read, Verify, Compare)가 SLBA의 하위 4바이트와 다르면 Invalid Protection Information으로 완료한다.** [8.3.2]
- PRCHK 비트 0=0이면 이 비교를 하지 않는다. 규격이 비트 0=1일 때의 동작으로 정한 것이다. [8.3.2]
- `[결정]` 예외로 PRACT=1인 Write는 비트 0과 관계없이 비교한다. ILBRT로 만든 태그가 매체에 남아, 틀리면 나중의 읽기가 실패하기 때문이다. [Write Zeroes](write-zeroes.md#보호-정보)와 같다.
- `[결정]` 명령의 필드만 보는 검사이므로 데이터를 전송하거나 매체를 읽고 쓰기 전에 한다. 블록의 태그가 [검사를 건너뛰는 값](#검사를-건너뛰는-블록)이어도 면제하지 않는다.
- Type 2에서는 ILBRT/EILBRT가 SLBA와 달라도 된다.

### Type 3에서 PRCHK 비트 0=1

- 보호 정보의 Reference Tag를 계산된 reference tag와 **비교하지 않는다.** 규격의 권장이며 그대로 따른다. `[결정]` [8.3.2]
- `[결정]` Read, Verify, Compare, Write를 Invalid Protection Information으로 **중단한다.** 데이터를 전송하거나 매체를 읽고 쓰기 전에 하며, ILBRT/EILBRT의 값은 보지 않는다. 호스트가 켠 검사를 하지 않고 성공이라고 답하지 않기 위해서다.
- 규격은 중단할지, 비트를 무시하고 처리할지를 정하지 않는다. 중단할 때의 상태로는 Invalid Protection Information을 권장하고 Invalid Field in Command도 허용한다. 권장하는 상태를 쓴다. [8.3.2]
- [Write Zeroes](write-zeroes.md#필드)는 Type과 관계없이 PRCHK가 000b여야 하므로 그 문서를 따른다.

| Type | PRCHK 비트 0 | SLBA | ILBRT/EILBRT | 결과 |
|---|---|---|---|---|
| 1 | 1 | 1_00000010h | 10h | 정상 처리 |
| 1 | 1 | 1_00000010h | 11h | Invalid Protection Information |
| 1 | 0 | 1_00000010h | 11h | 정상 처리. PRACT=1인 Write이면 Invalid Protection Information |
| 2 | 1 | 1_00000010h | 11h | 정상 처리. 첫 블록의 태그를 11h와 비교 |
| 3 | 1 | 1_00000010h | 관계없음 | Invalid Protection Information |

## 검사를 건너뛰는 블록

보호 정보의 태그가 다음 값이면 PRCHK와 관계없이 그 블록의 모든 검사를 하지 않는다. [8.3.2]

| Type | 조건 |
|---|---|
| 1, 2 | Application Tag = FFFFh |
| 3 | Application Tag = FFFFh이고 Reference Tag = FFFFFFFFh |

## 여러 검사가 함께 실패했을 때

`[제품]` Reference Tag가 틀렸다는 것은 아예 다른 블록이 왔다는 뜻이고 그러면 다른 검사도 함께 실패하므로, 데이터 손상보다 먼저 알린다.

- 한 명령에서 여러 검사가 실패하면 상태를 다음 순서로 정한다.
  1. 검사에 실패한 블록 가운데 LBA가 가장 작은 블록을 고른다.
  2. 그 블록에서 실패한 검사만 놓고 End-to-end Reference Tag Check Error, End-to-end Guard Check Error, End-to-end Application Tag Check Error 순으로 가장 앞선 오류를 반환한다.
- LBA가 더 큰 블록에서 난 오류는 종류와 관계없이 상태에 영향을 주지 않는다.
- 블록을 순서대로 검사하지 않는 구현이라면, 실패한 블록보다 LBA가 작은 블록의 검사가 모두 끝난 뒤에 상태를 정한다.
- 고른 블록에서는 켜진 검사를 모두 마친 뒤 오류를 고른다. Compare는 호스트가 보낸 쪽과 매체에서 읽은 쪽의 실패를 합쳐서 본다.

| 실패한 검사 | 반환할 상태 |
|---|---|
| LBA 10: Guard, Reference Tag | Reference Tag 오류 |
| LBA 10: Application Tag, Guard | Guard 오류 |
| LBA 10: Guard / LBA 12: Reference Tag | Guard 오류 |

- PRCHK로 켠 검사만 대상이다.
- `[결정]` 한 Read에서 매체 오류와 보호 정보 오류가 함께 나면 종류와 관계없이 LBA가 가장 작은 블록의 오류를 반환한다. [Verify](verify.md#상태와-기록)와 같다. 읽지 못한 블록은 보호 정보를 검사하지 않는다.
- 보호 정보를 검사하는 모든 명령(Read, Verify, Compare, Write)에 적용한다.
- Error Information 로그의 LBA 필드에는 위에서 고른 블록의 LBA를 적는다. [5.14.1.1]

## 건너뛴 블록 수 (로그 DBh)

`[제품]` 명령이 성공해도 검사하지 않은 블록이 얼마나 되는지 호스트가 알 수 있게 한다.

- 대상: PRCHK가 000b가 아닌 Read, Verify, Compare에서, 위의 태그 값 조건 때문에 검사를 건너뛴 할당된 블록.
- 할당 해제되었거나 기록된 적 없는 블록은 태그가 FFFFh로 읽혀 검사를 건너뛰지만 세지 않는다.
- 그 블록 수를 제조사 고유 로그 페이지 DBh의 바이트 23:16(8바이트)에 누적한다. 다른 다중 바이트 필드처럼 little endian으로 둔다.
- 명령 하나에서 같은 블록은 한 번만 센다. 켜진 검사가 여러 개여도 1이다.
- `[결정]` Compare에서는 매체에서 읽은 보호 정보의 태그로 판단한다.
- 명령의 CQE를 올리기 전에 값을 반영한다. 완료 뒤에 제출된 Get Log Page는 갱신된 값을 봐야 한다. [4.13]
- 로그를 읽어도 값을 지우지 않는다. 전원을 껐다 켜거나 리셋해도 값을 유지한다.
- sanitize가 진행 중이거나 실패 상태이면 이 로그를 읽을 수 없다. [sanitize-operation.md](sanitize-operation.md#진행-중과-실패-상태의-명령-제한)를 따른다. [8.15.1] `[결정]` sanitize를 해도 누적값은 유지한다. 개수만 담고 있어 사용자 데이터가 드러나지 않는다.
- Write의 검사, 컨트롤러가 내부에서 하는 미리 읽기, 백그라운드 복구, [영구 보호된 데이터의 주기 점검](permanent-protection-scan.md)은 세지 않는다.
- `[결정]` 오류로 끝난 명령에서도 실제로 처리하면서 건너뛴 블록은 센다. 처리하지 않은 블록은 세지 않는다.
- `[결정]` 네임스페이스별로 집계한다. Get Log Page의 NSID로 네임스페이스를 고르며, NSID 검사는 [command-common.md](command-common.md#nsid-검사)를 따른다. 공유 네임스페이스는 어느 컨트롤러로 읽어도 모든 컨트롤러의 합계를 반환한다. 새로 만든 네임스페이스는 0에서 시작한다.
- `[결정]` 로그 페이지 크기는 512바이트이고 구성은 다음과 같다.

| 바이트 | 내용 |
|---|---|
| 15:00 | 예약. 0h |
| 23:16 | 검사를 건너뛴 블록의 누적 개수 |
| 511:24 | 예약. 0h |

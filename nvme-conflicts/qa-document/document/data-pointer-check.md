# 데이터 포인터의 검사 순서와 목록 읽기 실패

[PRP](prp.md)와 [SGL](sgl.md)에 공통인 규칙이다. "목록"은 PRP List와 SGL 세그먼트를 함께 이르는 말이다. "데이터 포인터"에는 DPTR과 MPTR, 이들이 가리키는 목록을 모두 넣는다. `[결정]`

## 오류가 여러 개일 때

`[제품]` I/O 명령에 오류가 겹치면 **NSID, 데이터 포인터, LBA 범위** 순으로 보아 가장 앞선 오류를 상태로 반환한다. 잘못된 포인터는 다른 메모리를 망가뜨릴 수 있으므로 범위 오류에 가려지면 안 된다. 다른 검사까지 포함한 순서는 [command-common.md](command-common.md#검사-순서)에 있다.

- 발견한 순서로 정하면 안 된다. LBA 범위 오류를 먼저 알았더라도, 목록을 끝까지 읽어 포인터에 오류가 없음을 확인한 뒤에 LBA Out of Range를 반환한다.
- `[결정]` 목록을 읽지 못한 것(아래의 타임아웃 등)도 데이터 포인터 오류로 본다.
- Admin 명령은 NSID를 먼저, 데이터 포인터를 그다음에 본다. `[결정]` LBA 범위가 있는 Admin 명령은 Get LBA Status뿐이며, I/O 명령처럼 [마지막에 범위를 본다](get-lba-status.md#검사-순서).

`[결정]` 데이터 포인터 오류로 치는 상태

- PRP Offset Invalid
- SGL 오류: Invalid SGL Segment Descriptor, Invalid Number of SGL Descriptors, Data SGL Length Invalid, Metadata SGL Length Invalid, SGL Descriptor Type Invalid
- PSDT나 정렬 때문에 난 Invalid Field in Command
- [CMB 사용 조건](cmb-use.md#조건을-어겼을-때) 위반, [PMR 사용 조건](pmr-registers.md#명령에서-pmr-쓰기) 위반
- 목록을 읽다가 난 Data Transfer Error와 Internal Error

포인터 오류끼리 겹치면 PSDT, DPTR, MPTR 순으로 보고, 각각은 앞에서부터 읽어 처음 만난 오류를 반환한다. `[결정]`

| 겹친 오류 | 반환할 상태 |
|---|---|
| inactive NSID, PRP List 항목의 오프셋, LBA 범위 초과 | Invalid Field in Command (NSID) |
| PRP List의 100번째 항목에 오프셋이 있음, LBA 범위 초과 | PRP Offset Invalid |
| SGL 두 번째 세그먼트를 읽지 못함, LBA 범위 초과 | Data Transfer Error |

### 전송과의 순서

`[결정]`

- 매체, 할당 상태, Feature 값을 바꾸는 명령은 바꾸기 전에 데이터 포인터 전체를 검사한다. ([cmb-use.md](cmb-use.md#조건을-어겼을-때)와 같다)
- 호스트로 보내는 명령은 목록을 다 검사하기 전에 전송을 시작해도 된다. 전송 중에 포인터 오류를 찾으면 더 전송하지 않고 그 오류로 중단한다. LBA 범위 오류가 있는 명령은 전송하지 않는다.
- 목록을 읽기 전에 명령의 전송 길이가 최대 전송 크기(Identify Controller의 MDTS)를 넘는지 검사하고, 넘으면 Invalid Field in Command로 중단한다. [5.15.2.2] 읽을 목록의 길이를 한정하기 위해서다.
- MDTS는 7h로 보고한다. [부 컨트롤러](secondary-controllers.md#최대-전송-크기)는 6h(256 KiB)이다. `[제품]` 단위가 CAP.MPSMIN(4 KiB)이므로 512 KiB이다. [5.15.2.2] 4 KiB 조각으로 된 최대 전송도 129개면 되므로 [SGL 서술자 한도](sgl.md#서술자-수-제한)에 걸리지 않는다. 512 KiB(부 컨트롤러는 256 KiB)까지는 허용하고 넘으면 중단한다.
- 전송 길이에는 논리 블록에 이어 붙인 메타데이터도 넣는다. 호스트로 보내는 명령에서는 [Bit Bucket](sgl.md#bit-bucket)의 길이도 넣고, 호스트에서 가져오는 명령에서는 넣지 않는다. [5.15.2.2]
- 호스트 메모리와 데이터를 주고받지 않는 명령(Verify, Write Uncorrectable, Write Zeroes)에는 적용하지 않는다. [5.15.2.2]

## 호스트 메모리에서 목록을 읽다가 타임아웃이 날 때

`[제품]` 링크가 잠깐 복구되는 동안의 실패는 넘기고, 응답 없는 호스트 때문에 자원을 오래 묶어 두지는 않는다.

1. 목록을 읽는 요청이 PCI Express의 Completion Timeout으로 실패하면 10 ms 기다린다.
2. 실패한 읽기 요청을 한 번만 다시 보낸다.
3. 다시 보낸 요청도 Completion Timeout으로 실패하면 명령을 Data Transfer Error로 중단한다.

- 타임아웃 시간을 따로 두지 않는다. PCI Express의 Completion Timeout 설정을 그대로 따른다.
- 횟수는 명령 전체가 아니라 읽기 요청마다 센다. 같은 명령의 다른 요청이 앞서 재시도로 성공했더라도, 새로 실패한 요청은 한 번 재시도한다.
- `[결정]` "읽기 요청"은 목록을 읽으려고 컨트롤러가 보낸 Memory Read Request 하나이다. 여러 요청이 함께 실패하면 각각 재시도하고, 그중 하나라도 두 번 실패하면 명령을 중단한다.

| 상황 (목록을 요청 A, B로 나누어 읽음) | 결과 |
|---|---|
| A 타임아웃 → 10 ms 뒤 재시도 성공 → B 타임아웃 → 10 ms 뒤 재시도 성공 | 정상 처리 |
| A 타임아웃 → 10 ms 뒤 재시도도 타임아웃 | Data Transfer Error |

나머지 규칙 `[결정]`

- 기다리는 동안 목록을 읽는 자원을 놓아 준다. 다른 명령의 처리를 막지 않는다.
- 타임아웃이 아닌 읽기 실패(재시도한 요청 포함. target abort, master abort 등 오류 응답)는 재시도하지 않고 바로 Data Transfer Error로 중단한다. [10.3]
- 목록이 아니라 데이터나 메타데이터를 읽다가 난 타임아웃은 횟수와 간격이 다르다. [host-memory-read.md](host-memory-read.md#명령-데이터-읽기의-타임아웃)를 따른다. `[제품]`
- 기다리는 동안 Bus Master가 꺼지면 [bus-master-disable.md](bus-master-disable.md)를 따른다.
- 쓰기였으면 매체를 바꾸지 않는다. DNR은 0으로 둔다. 링크가 복구되면 성공할 수 있다.
- 기다리는 동안 Controller Level Reset, 큐 삭제, Abort, 셧다운이 오면 재시도하지 않고 해당 규칙을 따른다. 다만 이미 [데이터를 받기 시작한 Write](abort.md#데이터를-받기-시작한-write)가 다음 목록을 읽던 중이면 Abort가 와도 재시도를 이어서 한다. `[제품]`
- CMB에 있는 목록에는 적용하지 않는다. [cmb-use.md](cmb-use.md#메모리-오류)를 따른다.

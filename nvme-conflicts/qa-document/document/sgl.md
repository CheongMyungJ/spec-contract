# SGL (Scatter Gather List)

CDW0.PSDT가 01b나 10b인 I/O 명령의 데이터 포인터이다. Admin 명령에는 쓸 수 없다. [4.2] 오류가 겹칠 때와 세그먼트를 읽지 못할 때는 [data-pointer-check.md](data-pointer-check.md)를 따른다.

## 지원 범위

`[결정]` Identify Controller의 SGLS(바이트 539:536)를 000D0002h로 보고한다. [5.15.2.2]

| 비트 | 값 | 의미 |
|---|---|---|
| 21 | 0 | Transport SGL Data Block을 지원하지 않음 |
| 20 | 0 | Address가 오프셋인 서술자를 지원하지 않음. PCIe에서는 예약이다 [4.4] |
| 19 | 1 | 서술자 하나를 담은 SGL 세그먼트를 가리키는 MPTR(PSDT=10b) 지원 |
| 18 | 1 | 전송할 양보다 긴 SGL 지원 |
| 17 | 0 | byte 정렬된 메타데이터 버퍼(PSDT=01b)를 지원하지 않음. dword 정렬 필요 |
| 16 | 1 | Bit Bucket 지원. [아래](#bit-bucket)의 제품 규칙에 필요하다 |
| 02 | 0 | Keyed SGL Data Block을 지원하지 않음 |
| 01:00 | 10b | SGL 지원. Data Block은 dword 정렬과 dword 단위 길이가 필요하다 |

나머지 비트는 예약이며 0이다.

## 구조

- SGL은 하나 이상의 세그먼트로 되어 있다. 세그먼트는 qword 정렬된 연속 메모리에 있는 16바이트 서술자의 배열이다. [4.4]
- 명령의 SGL1에 서술자 하나가 들어 있다. Data Block이면 그것이 전송 전체를 나타내고, 세그먼트가 더 필요하면 Segment나 Last Segment이다. [4.2] `[결정]` Bit Bucket이 SGL1에 바로 와도 받아들이고 전송 전체로 본다.
- Segment는 다음 세그먼트를, Last Segment는 마지막 세그먼트를 가리킨다. 이 둘은 세그먼트의 마지막 서술자로만 올 수 있다. 마지막 세그먼트에는 올 수 없다. [4.4]
- 모든 바이트가 0인 서술자는 길이가 0h인 Data Block이며 NULL 서술자로 쓸 수 있다. [4.4]

## 서술자

바이트 15의 비트 7:4가 Type, 비트 3:0이 Sub Type이다. [4.4]

| Type | 서술자 | Address (07:00) | Length (11:08) | 지원 |
|---|---|---|---|---|
| 0h | Data Block | 데이터의 주소 | 바이트 수. 0h이면 전송하지 않으며 정상이다 | 지원 |
| 1h | Bit Bucket | 예약 | 버리는 바이트 수. 0h도 정상이다 | 지원 |
| 2h | Segment | 다음 세그먼트의 주소 | 다음 세그먼트의 바이트 수 | 지원 |
| 3h | Last Segment | 마지막 세그먼트의 주소 | 마지막 세그먼트의 바이트 수 | 지원 |
| 4h | Keyed SGL Data Block | | | 지원하지 않음 |
| 5h | Transport SGL Data Block | | | 지원하지 않음 |
| 6h~Eh | 예약 | | | |
| Fh | 제조사 고유 | | | 지원하지 않음 |

- 지원하는 Sub Type은 0h뿐이다. Bit Bucket의 Sub Type도 0h여야 한다. [4.4] `[결정]` Ah~Fh(NVMe Transport 고유)도 지원하지 않는다.
- Keyed와 Transport 서술자의 길이, 정렬, 주소 규칙은 지원하지 않으므로 검사할 일이 없다. Type 때문에 먼저 중단한다.

## 오류 검사

컨트롤러는 다음 명령을 중단한다. DNR은 1로 둔다. `[결정]`

| 조건 | 상태 |
|---|---|
| Type이 예약 값이거나 지원하지 않는 값 | SGL Descriptor Type Invalid [4.4] |
| Sub Type이 예약 값이거나 지원하지 않는 값. 1h(오프셋)는 모든 Type에서 해당 | SGL Descriptor Type Invalid [4.4] |
| Segment나 Last Segment가 (마지막이 아닌) 세그먼트에서 마지막 서술자가 아닌 자리에 있음 | Invalid Number of SGL Descriptors [4.4, 4.6.1.2.1] |
| 마지막 세그먼트에 Segment나 Last Segment가 있음(자리와 관계없음) | Invalid SGL Segment Descriptor [4.4, 4.6.1.2.1] |
| Segment가 가리킨 세그먼트가 Segment나 Last Segment로 끝나지 않음 | Invalid SGL Segment Descriptor `[결정]` |
| Segment나 Last Segment의 Length가 0h이거나 16의 배수가 아님 | Invalid SGL Segment Descriptor [4.4, 4.6.1.2.1] |
| Segment나 Last Segment의 Address가 qword 정렬이 아님 | Invalid SGL Segment Descriptor [4.6.1.2.1] |
| Data Block, Segment, Last Segment의 Address + Length가 1_00000000_00000000h보다 큼 | 데이터 SGL이면 Data SGL Length Invalid, 메타데이터 SGL이면 Metadata SGL Length Invalid [4.4] |
| 전송할 양보다 SGL이 짧음 | 위와 같음 [4.4, 4.6.1.2.1] |
| Data Block의 Address나 Length가 dword 단위가 아님 | [아래](#data-block의-정렬) |
| 서술자가 너무 많음 | [아래](#서술자-수-제한) |

- Address + Length가 정확히 1_00000000_00000000h이면 정상이다. 64비트 덧셈의 자리 넘침을 놓치지 않게 계산한다.
- `[결정]` 전송할 양보다 길면 앞에서부터 필요한 만큼만 쓰고 남은 부분은 전송하지 않는다. 남은 서술자도 형식을 검사하고 서술자 수에 넣는다.

### Data Block의 정렬

`[제품]` Address나 Length의 비트 1:0이 00b가 아니면 읽기와 쓰기 모두 Invalid Field in Command로 중단한다.

- 4.4절은 dword 정렬만 지원하는 컨트롤러에게 반드시 중단하라고 한다. 같은 절의 Data Block 설명은 Invalid Field in Command를 보고하지 않으면 비트를 00b로 보고 동작하라고 한다. 이 상태로 중단하면 두 문장을 모두 지킨다.
- 따라서 SGL Data Block Granularity Invalid(1Eh)는 반환하지 않는다.

## 전송 길이

- Data Block과 Bit Bucket의 길이를 더한 값은 전송할 양과 같거나 커야 한다. [4.4]
- 호스트로 보내는 명령에서는 Bit Bucket의 길이도 전송할 양에 들어간다. NLB는 버리는 블록까지 포함한 수이다. 최대 전송 크기(MDTS)를 검사할 때도 포함한다. [4.4, 5.15.2.2]
- 호스트에서 가져오는 명령에서는 Bit Bucket을 길이 0h로 본다. NLB, SGL 길이의 합, MDTS 계산에 넣지 않는다. [4.4, 5.15.2.2]

## 서술자 수 제한

`[제품]` 잘게 쪼갠 목록 하나가 서술자 읽는 자원을 다 차지해 다른 큐의 명령까지 느려지는 것을 막는다.

- 한 명령의 데이터 SGL에 있는 서술자가 256개를 넘으면 Invalid Number of SGL Descriptors로 중단한다. 256개까지는 정상이다.
- Segment와 Last Segment는 세지 않는다. `[결정]` 나머지는 Bit Bucket과 길이가 0h인 서술자까지 모두 센다.
- `[결정]` 넘은 것을 안 순간 목록을 더 읽지 않는다. 끝까지 읽어 세면 목적에 어긋난다.
- `[결정]` DNR은 1로 둔다. 같은 목록을 다시 보내면 또 실패한다.

`[결정]` 위의 수에 들지 않는 것은 다음과 같이 제한한다. 넘으면 같은 상태로 중단하고 DNR을 1로 둔다.

| 대상 | 한도 |
|---|---|
| 데이터 SGL의 Segment와 Last Segment | 명령의 SGL1에 있는 것까지 합쳐 256개 |
| 메타데이터 SGL의 서술자(Segment와 Last Segment 제외) | 데이터 SGL과 따로 세어 256개 |
| 메타데이터 SGL의 Segment와 Last Segment | 따로 세어 256개 |

- Segment에 한도가 없으면, 자기 자신을 가리키는 Segment 목록을 끝없이 읽게 된다.
- 세그먼트마다 데이터 서술자가 하나 이상 있으면 서술자 256개를 담는 데 Segment가 256개보다 더 필요하지 않다. 정상적인 목록은 이 한도에 걸리지 않는다.

| 데이터 SGL | 결과 |
|---|---|
| Data Block 250개, Bit Bucket 6개, Segment 3개 | 정상 (256개) |
| Data Block 257개 | 중단 |
| Segment 하나만 담고 자기 자신을 가리키는 세그먼트 | Segment가 256개를 넘는 순간 중단 |

규격에는 PCIe 호스트에 이 한도를 알리는 필드가 없다. 한도는 제품 문서에 적어 드라이버가 지키게 한다.

## Bit Bucket

- 호스트로 보내는 명령(Read 등)에서는 Length만큼의 데이터를 전송하지 않고 버린다. [4.4]
- 호스트에서 가져오는 명령(Write, Compare 등)에서는 아무 효과가 없다. [4.4]

### 버리는 블록의 매체 오류

`[제품]` 데이터를 받지 않는 읽기로도 블록이 멀쩡한지 점검할 수 있게 한다.

- Read에서 버리는 블록에 매체 오류가 나면 그 오류로 명령을 완료한다. 전송하는 블록에서 난 것과 똑같이 처리한다.
- 버리는 블록이라고 읽기를 건너뛰면 안 된다. 일부 바이트만 버리는 블록과 데이터 전체를 버리는 Read도 같다.
- `[결정]` 나머지 동작도 보통 Read와 같다. 보호 정보 검사, 할당 해제된 블록의 오류(DULBE), LR, [백그라운드 복구](read-verify.md#백그라운드-복구), [DNR 규칙](read-verify.md#매체-오류와-dnr), Data Units Read 집계에 모두 넣는다. FUA=0이면 캐시에 있는 데이터로 확인해도 된다. 매체를 점검하려는 호스트는 FUA=1을 쓴다.

예: 8블록 Read에서 블록 0~3은 버리고 4~7은 전송하는데 블록 2를 읽을 수 없음 → Unrecovered Read Error로 완료한다.

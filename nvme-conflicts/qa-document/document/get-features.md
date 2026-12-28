# Get Features의 Select

Get Features 명령(0Ah)에서 어떤 값을 반환할지 정한다. [5.13, 7.8] Feature마다의 값과 형식은 각 문서에, Set Features의 공통 규칙은 [set-features.md](set-features.md)에 있다.

## Select (CDW10 비트 10:08)

| 값 | 반환할 값 [5.13.1] |
|---|---|
| 000b | 현재 값 |
| 001b | 기본값 |
| 010b | 저장된 값. 아래 참고 |
| 011b | 지원하는 기능(Supported Capabilities). CQE Dword 0에 반환한다 |
| 100b~111b | 예약. Invalid Field in Command로 중단 [4.6.1.2.1] |

- **010b인데 그 Feature가 저장을 지원하지 않거나 저장된 값이 없으면 001b와 똑같이 처리해 기본값을 반환한다.** 오류로 끝내지 않는다. [5.13]
- `[결정]` Identify Controller의 ONCS 비트 4를 1로 하여 Select와 Set Features의 SV를 지원한다고 알린다. [저장할 수 있는 Feature](set-features.md#저장-sv1)는 01h, 04h, 05h, 08h이다. 저장할 수 없는 Feature에서는 010b가 언제나 기본값을 반환하고, 저장을 시도하면(SV=1) Feature Identifier Not Saveable로 중단한다.
- 전원을 껐다 켜도 현재 값이 유지되는 Feature라도 saveable이 아니면 같다. 예: Software Progress Marker(FID 80h)의 현재 값이 3h일 때 000b는 3h, 010b는 기본값 0h를 반환한다. [7.8]
- Namespace Write Protection Config(FID 84h)에는 기본값이 없다. [5.21.1.29] `[결정]` 001b와 010b이면 새로 만든 네임스페이스의 상태인 000b(No Write Protect)를 반환한다.
- 지원하지 않는 FID이면 Select 값과 관계없이 Invalid Field in Command로 중단한다. [7.8]
- ANA Change나 ANA Persistent Loss이면 [일부 FID를 중단한다](ana-commands.md#쓸-수-없는-fid). [8.20.4] `[결정]` Select 값과 관계없고 NSID 검사 다음에 본다.

## 지원하는 기능의 형식 (Select = 011b)

CQE Dword 0 [5.13.2]

| 비트 | 뜻 |
|---|---|
| 31:03 | 예약. 0h |
| 02 | 1이면 바꿀 수 있음 |
| 01 | 1이면 네임스페이스마다 따로 있음 |
| 00 | 1이면 저장할 수 있음(saveable) |

| Feature | 비트 2:0 `[결정]` |
|---|---|
| 02h, 06h, 07h, 09h, 0Ah, 0Bh, 0Ch, 0Dh, 0Eh, 0Fh, 10h, 11h, 12h, 13h, 14h, 15h, 16h, 18h, 80h, 81h | 100b |
| 01h, 04h, 08h | 101b |
| 82h, 83h, 84h | 110b |
| 05h | 111b |

- 다른 Feature를 지원하면 실제 동작에 맞춰 보고한다. `[결정]`
- `[결정]` 011b이면 데이터 버퍼로는 아무것도 전송하지 않는다.

## NSID

- 컨트롤러에 적용되는 Feature이면 NSID가 0h, FFFFFFFFh, 1h~NN 중 무엇이든 컨트롤러의 값을 반환한다. [7.8]
- 네임스페이스마다 있는 Feature이면 active NSID의 값을 반환한다. FFFFFFFFh이면 Invalid Namespace or Format으로 중단하고(82h와 83h는 규격이 따로 권장하는 Invalid Field in Command로 중단한다 [5.21.1.27, 5.21.1.28]), 나머지는 [NSID 검사](command-common.md#nsid-검사)를 따른다. [7.8]

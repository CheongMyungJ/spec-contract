# Namespace Granularity List (CNS 16h)

## 지원하지 않음

`[결정]` 규격의 선택 기능이고 요청에 이를 쓰는 동작이 없으므로 지원하지 않는다.

| 대상 | 처리 |
|---|---|
| CTRATT 비트 7(Namespace Granularity) | [0](identify-controller.md#ctratt-바이트-9996) |
| Identify CNS 16h | [Invalid Field in Command로 중단](identify.md#공통-규칙) |

아래는 지원하게 되면 지킬 조건이다.

## 지원하게 되면

[5.15.2.12, Figure 259, 260] Namespace Management를 지원하는 컨트롤러만 CTRATT 비트 7을 1로 할 수 있다.

| 바이트 | 내용 |
|---|---|
| 03:00 | Namespace Granularity Attributes. 비트 0은 Granularity Descriptor Mapping, 31:1은 예약 |
| 04 | Number of Descriptors. 0's based |
| 31:05 | 예약 |
| 47:32부터 16바이트씩 | NG Descriptor 0~15. 바이트 07:00은 Namespace Size Granularity, 15:08은 Namespace Capacity Granularity. 단위는 바이트이고 0h는 보고하지 않음을 뜻한다 |

| Mapping | Descriptor의 적용 | Number of Descriptors |
|---|---|---|
| 1 | 번호가 같은 LBA 형식에 적용 | Identify Namespace의 Number of LBA Formats(NLBAF)와 **같아야 한다** |
| 0 | NG Descriptor 0을 모든 LBA 형식에 적용 | **0h여야 한다** |

- Number of Descriptors보다 번호가 큰 descriptor는 0h로 채운다. 예: 값이 1h이면 0과 1이 유효하고 2~15는 0h이다.
- 이 값은 힌트이다. 단위에 맞지 않는 크기라는 이유로 네임스페이스 생성을 중단하면 안 된다. [8.12.1] 이 규칙은 목록을 지원하지 않는 [지금도 지킨다](namespace-management.md#생성).

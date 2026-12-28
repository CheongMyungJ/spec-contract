# 인터럽트 마스크 (INTMS, INTMC)

## 인터럽트 방식의 구분

| 방식 | 조건 [7.5.1, 7.5.2] | 마스크 수단 |
|---|---|---|
| 핀 | MSI와 MSI-X가 모두 꺼짐 | INTMS, INTMC |
| MSI (단일, 다중) | MSICAP.MC.MSIE=1, MSI-X 꺼짐 | INTMS, INTMC |
| MSI-X | MSIXCAP.MXC.MXE=1, MSICAP.MC.MSIE=0 | MSI-X 표의 vector별 Mask 비트와 Function Mask |

MSI와 MSI-X의 레지스터, 둘 다 켜졌을 때의 처리는 [pci-interrupt-capabilities.md](pci-interrupt-capabilities.md), 인터럽트를 보내는 때와 순서는 [interrupts.md](interrupts.md)에 있다.

이 문서에서 "마스크 값"은 INTMS와 INTMC로 바꾸는 컨트롤러 내부의 32비트 값(INTM)이다. 비트마다 interrupt vector 하나에 해당한다.

## 핀과 MSI를 쓸 때

- INTMS에 1을 쓴 비트의 vector는 인터럽트를 막고, INTMC에 1을 쓴 비트의 vector는 푼다. 0을 쓴 비트는 아무 효과가 없다. [3.1.3, 3.1.4]
- 어느 쪽을 읽든 현재 마스크 값을 반환한다. 1이면 막힌 것이다. [3.1.3, 3.1.4]
- 막힌 vector의 인터럽트는 MSI Capability의 Pending 비트에도 나타나지 않는다. [7.5.1]
- MSI에서는 막힌 동안 처리되지 않은 CQE가 있는 vector를 풀면 메시지를 보낸다. [7.5.1]
- Controller Level Reset 뒤의 마스크 값은 0h이다. [3.1.3, 7.3.2]

## MSI-X를 쓸 때

`[제품]` 규격은 MSI-X를 쓰는 동안 이 레지스터에 접근한 결과를 정하지 않는다. [3.1.3, 3.1.4] 우리 제품은 드라이버의 잘못된 쓰기가 당장은 물론 나중에도 인터럽트에 영향을 주지 않게 한다.

- INTMS와 INTMC에 쓴 값을 완전히 버린다. 다음 중 어느 것도 하지 않는다.
  - MSI-X 인터럽트를 막거나 푸는 것
  - 마스크 값을 바꾸는 것
  - 쓴 값을 기억했다가 핀이나 MSI로 바뀐 뒤 적용하는 것
- MSI-X 인터럽트를 보낼지는 Function Mask와 vector별 Mask 비트로만 정한다. 마스크 값에 1이 남아 있어도 MSI-X 인터럽트를 막지 않는다. [7.5.2]
- `[결정]` 레지스터에 쓴 시점에 MSI-X를 쓰고 있었는지로 판단한다.
- 핀이나 MSI에서 정상적으로 설정한 마스크는 MSI-X를 켜기 직전의 값 그대로 보존하고, 돌아오면 다시 적용한다. 그 사이 Controller Level Reset이 일어났으면 규격대로 0h이다. [3.1.3, 7.3.2]
- `[결정]` 읽으면 보존된 마스크 값을 반환한다. 읽기는 아무것도 바꾸지 않는다.

| 순서 | MSI로 돌아온 뒤의 마스크 |
|---|---|
| 마스크 0h → MSI-X로 전환 → INTMS에 FFFFFFFFh를 씀 → MSI로 전환 | 0h. 인터럽트가 정상으로 온다 |
| MSI에서 vector 3을 막음 → MSI-X로 전환 → INTMC에 08h를 씀 → MSI로 전환 | 08h. vector 3은 여전히 막혀 있다 |

## 호스트가 지키는 전제

- MSI-X를 쓸 때는 INTMS와 INTMC에 접근하지 않고, MSI-X의 마스크 표를 쓴다. [3.1.3, 3.1.4]

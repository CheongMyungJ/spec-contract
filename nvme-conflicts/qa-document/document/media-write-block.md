# 매체 문제로 막은 쓰기

매체를 더 쓸 수 없게 되었을 때 컨트롤러가 스스로 쓰기를 막고, 다시 푸는 조건을 다룬다. 호스트가 거는 쓰기 보호(FID 84h)는 [write-protection-state.md](write-protection-state.md)에 있으며 이 문서의 상태와 따로 움직인다.

`[제품]` 임계값 근처에서 쓰기가 열렸다 막혔다 하면 호스트가 장치를 바꿀 때를 놓친다. 그래서 한 번 막으면 쉽게 풀지 않는다.

## 막는 조건

- 여유 용량([Available Spare](smart-log.md#형식))이 **쓰기 중지 값**보다 작아지면 막는다. 여유 용량과 관계없이 매체에 더 기록할 수 없게 되었을 때도 막는다. `[결정]`
- `[결정]` 여유 용량은 Endurance Group이 함께 쓰므로 그 그룹의 모든 네임스페이스를 한꺼번에 막는다. 우리 제품은 [그룹이 하나](nvm-sets.md#지원-범위와-구성)이다. 막힌 동안 새로 만든 네임스페이스도 막힌 상태이다.
- `[결정]` 막은 상태를 비휘발성으로 저장한다. 매체에 여유가 없을 때도 저장할 수 있도록 자리를 미리 잡아 둔다.

| 이름 | 값 |
|---|---|
| 쓰기 중지 값 | Available Spare 5% `[결정]`. 4% 이하이면 막는다 |
| 해제 기준 | Available Spare가 [Available Spare Threshold](smart-log.md#형식)보다 2%p 이상 높음 `[제품]`. Threshold가 10%이므로 **12% 이상**이다 |

- `[결정]` 쓰기 중지 값은 Available Spare Threshold(10%)보다 낮게 했다. Threshold는 교체를 준비하라고 경고하는 값이고, 그 아래에서도 쓰기를 [늦출 뿐 막지 않는다](identify-vendor-fields.md#쓰기-속도를-낮추는-이유-바이트-3076).
- `[결정]` 해제 기준은 쓰기 중지 값이 아니라 Available Spare Threshold에서 계산한다. Threshold를 바꾸면 함께 바뀐다. 풀릴 때는 예비 공간 부족 경고도 없는 상태이다.
- `[결정]` 두 판정 모두 SMART 로그에 보고하는 Available Spare의 정수 값으로 한다.

## 푸는 조건

- `[제품]` **여유 용량이 [해제 기준](#막는-조건)(지금 12%) 이상으로 올라온 상태에서 전원을 껐다 켰을 때만** 푼다. 임계값을 조금 넘었다고 풀지 않고, 기준을 넘었어도 전원이 켜져 있는 동안에는 풀지 않는다.
- `[결정]` 전원이 꺼지기 전에 기준 이상이었고, 다시 켰을 때도 기준 이상이어야 한다. 이를 위해 기준 이상으로 올라오거나 다시 내려간 것을 비휘발성으로 기록한다.
- `[결정]` 여유 용량이 아닌 매체 문제로 막았으면 그 문제도 없어져 있어야 한다.
- `[결정]` 켤 때 한 번 판정하고, 어느 컨트롤러든 RDY를 1로 올리기 전에 정한다.
- `[결정]` 다음으로는 풀지 않는다: Controller Level Reset, NVM Subsystem Reset, 펌웨어 갱신, 셧다운 알림, Sanitize, 네임스페이스 삭제, FID 84h를 No Write Protect로 바꾸기. 삭제나 Sanitize로 여유 용량이 회복되었어도 전원을 껐다 켜야 한다.

예 (Available Spare Threshold가 10%일 때)

| 순서 | 상태 |
|---|---|
| 4%로 내려감 | 막음 |
| 6%로 회복, 전원을 껐다 켬 | 막힌 그대로 |
| 11%로 회복, 전원을 껐다 켬 | 막힌 그대로. 임계값보다 1%p만 높다 |
| 12%로 회복 | 막힌 그대로. 전원을 아직 껐다 켜지 않았다 |
| Controller Reset이나 NVM Subsystem Reset | 막힌 그대로 |
| 12%인 채 전원을 껐다 켬 | 풀림 |
| 12%까지 올랐다가 11%로 내려간 뒤 전원을 껐다 켬 | 막힌 그대로 |

## 막힌 동안의 명령

- 네임스페이스에 대한 모든 쓰기는 실패해야 한다. [5.15.2.1]

| 명령 | 처리 `[결정]` |
|---|---|
| Write, Write Zeroes, Write Uncorrectable, Dataset Management(AD=1), 결합 명령의 Write, Format NVM | **Attempted Write to Read Only Range**로 중단 |
| Read, Verify, Compare, AD=0인 Dataset Management, 조회 명령 | 정상 처리 |
| Flush | [평소대로](flush.md) 처리. 매체에 기록할 캐시 데이터가 남아 있는데 기록하지 못하면 성공으로 완료하지 않는다 |
| Sanitize, Namespace Management의 삭제, Namespace Attachment | 이 상태를 이유로 거절하지 않는다 |

- Namespace is Write Protected를 쓰지 않는다. 그 상태 코드는 FID 84h로 보호했을 때만 쓴다. [4.6.1.2.1]
- 두 가지가 겹치면 FID 84h의 보호를 먼저 적용해 Namespace is Write Protected로 중단한다. 이때 Attempted Write to Read Only Range를 반환하면 안 된다. [6.7.2, 6.15] `[결정]` 검사하는 자리는 [쓰기 보호와 같다](command-common.md#검사-순서).
- RPMB는 네임스페이스에 속하지 않으므로 [인증 쓰기를 계속 받는다](rpmb.md#매체가-읽기-전용일-때). `[제품]` 이를 위한 자리를 남기고 막는다. `[결정]`
- `[결정]` 막기 전에 성공으로 완료한 쓰기의 데이터는 잃지 않는다. 캐시에 남은 것을 매체에 기록할 만큼의 여유를 남기고 막는다.

## 보고

| 위치 | 값 |
|---|---|
| Identify Namespace의 NSATTR 비트 0 | 1. 바뀔 때 [변경 알림](namespace-change-notice.md)을 보낸다 |
| Endurance Group 로그와 SMART 로그의 Critical Warning 비트 3 | 1. **막힌 동안 유지한다.** 여유 용량이 회복되었다고 먼저 0으로 하지 않는다 `[결정]` |
| [장애 표시등](fault-indicator.md) | 비트 3을 따라 계속 켠다 |
| Critical Warning 비트 0 | 이 상태와 관계없이 지금의 Available Spare로 정한다 |
| Get Features의 FID 84h | 호스트가 설정한 보호 상태 그대로. 이 상태를 반영하지 않는다 `[결정]` |

- 전원을 켠 뒤에도 막힌 상태이면 RDY를 1로 올리기 전부터 위와 같이 보고한다. `[결정]`

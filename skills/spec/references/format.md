# 파일 형식과 계약 언어

## 폴더

```
project.yaml            주체, 처리 순서, 단위
dictionary/*.yaml       신호, 열거형, 정의식, 용어 (이름마다 한 번만)
specs/*.yaml            요구사항, 계약, 성질
sources/requests.yaml   사람이 쓴 요청문과 답변
sources/inventory.json  규격 문서에서 뽑은 문장 목록 (있을 때)
sources/extra.yaml      규범 키워드가 없지만 동작을 정하는 문장의 위치
sources/exclusions.yaml 요구사항으로 만들지 않는 문장과 사유
goals.yaml              요청이 이루거나 막으려는 것과 그것을 증명하는 성질
decisions.yaml          해석이 갈려 선택한 내용
situations/*.yaml       사람에게 보여 준 구체적인 상황과 답 (specc situation-record가 작성)
reviews/*.yaml          역번역 검토 기록 (specc record가 작성)
audits/*.yaml           원문 문장마다 모든 의무가 옮겨졌는지 감사한 기록 (specc audit-record가 작성)
proof/, docs/           specc가 생성 (직접 수정 금지)
```

`extra`, `exclusions`, `goals`, `decisions`는 커지면 같은 이름의 폴더로 나눠 `exclusions/ch5.yaml`처럼 둘 수 있다.

## project.yaml

`order`는 한 단계 안에서 값이 정해지는 순서다. 뒤쪽 주체는 앞쪽 주체의 현재 값에 반응할 수 있고, 앞쪽 주체는 뒤쪽 주체의 `pre()` 값만 볼 수 있다. `constant_owners`의 신호는 실행 중 바뀌지 않는다. 마지막 주체가 개발 대상이다. 설정값은 지난 일에 반응할 수 없으므로, `pre()`로 지난 상태를 조건에 쓰면서 의무는 설정값에만 지우는 계약은 `contract-no-output` 오류이다.

`asking`에는 이 프로젝트의 사람이 무엇을 직접 정하고 싶은지를 그 사람의 말로 적는다. 결정의 `level`을 나눌 때 먼저 따른다. 도구는 읽지 않는다.

```yaml
asking:
  - 사람이 데거나 물이 넘칠 수 있는 것은 꼭 물어본다
  - 화면 표시와 몇 초 차이는 묻지 않는다
```

## 신호

```yaml
signals:
  Temp: {t: -40..150, unit: degC, owner: input, desc: 측정된 온도}
  Mode: {t: ['Off', Run, Fault], owner: ecu, cover: total, init: 'Off', desc: 동작 상태}
```

개발 대상이 소유한 신호에는 `cover`가 필요하다. 어떤 계약도 말하지 않는 상황에서의 동작을 뜻한다.

| 값 | 뜻 |
|---|---|
| `total` | 그런 상황이 없음을 증명한다 |
| `hold` | 이전 값을 유지한다 |
| `default=값` | 정해진 값이 된다 |
| `free` | 구현 재량이다. `why`가 필요하다 |

`init`은 처음 켰을 때의 값이다. 적으면 그 값에서 시작해도 모든 계약을 지킬 수 있음을 증명하고, 적지 않으면 만드는 쪽이 고를 수 있는 값으로 보고 계약을 지키는 첫 상태가 있는지만 증명한다. 출고 때의 값이 정해져 있으면 반드시 적는다.

다른 주체의 신호에는 `action: true`를 붙일 수 있다. 어떤 명령을 보낼지처럼 그 주체가 자유롭게 고르는 행동이라는 뜻이다. 이 표시가 있으면 "그 행동을 아예 안 하면 의무를 지킬 수 있다"는 식의 통과가 막히고, 적법한 모든 행동에 대해 의무를 지킬 수 있는지 증명한다.

`axioms`는 "한 단계에는 명령 하나만 처리한다"처럼 모델의 구조를 정한다. 모든 증명이 전제하므로 꼭 필요한 것만 두며, 개발 대상의 현재 출력은 제한할 수 없다.

```yaml
axioms:
  - {id: AX-1, expr: "cmd == 'None' or reset == 'None'", desc: 한 단계에는 명령과 리셋 중 하나만 일어난다}
```

`defs`는 반복되는 조건에 이름을 붙인다. `glossary`는 문장에만 나오는 용어를 정의한다.

## 요구사항

```yaml
- id: FAN-001
  title: 과열 시 팬 구동
  type: safety            # functional interface data performance constraint safety security reliability
  priority: must          # must=의무, should=권고, may=허용
  src: [REQ-1]
  where: …경우            # 선택 기능
  while: …동안            # 상태
  when: …하면             # 이벤트
  if: …이면               # 이상 상황
  actor: 팬 제어기
  shall: "`Fan`을 켜야 한다"   # 백틱으로 시작하는 문장은 따옴표로 감싼다
  why: 근거
  verify: {method: test, criteria: 합격 기준}
  contracts: [{when: 조건식, then: 보장식}]
```

문장 속 신호와 용어는 백틱으로 감싼다. 계약으로 쓸 수 없으면 `contracts` 대신 `noncontract: 이유`를 쓴다. 가볍게 다룬 요청(아래)에서만 나온 요구사항은 둘 다 없어도 된다.

출처와 다르게 적은 것이 있으면 `derived: 까닭`을 더한다. 다음은 까닭이 없으면 `gate`가 알린다.

- `strength-differs`(오류): 규격서에서 온 요구사항의 `priority`가 출처 문장들에 나오는 강도(`inventory.json`의 `says`)에 없다. 표에서 온 강도이면 어느 표인지 적는다.
- `derived-undecided`(경고): 요청에서 온 요구사항에 `derived`가 있는데 이 요구사항을 `affects`에 적은 결정이 없다. 스스로 정한 것이 사람에게 보이지 않는다는 뜻이다.
- `number-unsourced`(경고, `light` 요청이면 오류): 요청에서 온 요구사항의 `shall` 등에 단위가 있는 수치가 있는데 출처로 적은 요청과 답변에는 없다. 대개 답변(`REQ-1-A1`)을 `src`에 빠뜨린 것이다. `light` 요청이면 그 요구사항을 `affects`에 적은 결정의 `choice`에 있어도 된다.

## 요청문

```yaml
REQ-1: {date: 2026-01-02, text: 과열되면 팬을 켜 줘}
REQ-2: {date: 2026-02-03, text: 팬이 멈추면 알려 줘, light: true}
REQ-2-A1: {date: 2026-02-03, text: "모두 추천대로", by: 김담당}
```

`light: true`는 읽고 묻는 방식으로만 다룬 요청이라는 표시이다. 답변(`REQ-2-A1`)에도 함께 적용된다. 이 요청에는 목적, 원문 감사, 상황 기록이 없어도 되고, 이 요청에서만 나온 요구사항은 계약이 없어도 된다. 그 대신 실행 결과와 검증 보고서에 "증명하지 않고 읽어서만 비교함"으로 나온다. 계약을 쓴 요구사항은 이 표시와 관계없이 증명하고 역번역 검토를 요구한다.

증명도 검토자도 없으므로, `light` 요청은 답변, 결정, 요구사항이 서로 맞는지 `lint`와 `build`가 수치, 번호, 기록으로 대조한다. 문장의 뜻은 비교하지 못한다.

- `answer-unwritten`(오류): 답변의 단위 있는 수치가 그 요청의 요구사항(제목, 문장, 합격 기준)에도 결정에도 없다. 요구사항으로 적을 것이 아니면 `affects` 없는 결정에 그 수치와 까닭을 적는다.
- `decision-unwritten`(오류): 결정의 `choice`에 있는 수치가 `affects`의 요구사항에 없다. `choice`에는 적용한 것만 적는다.
- `approval-unheard`(오류): 결정이 `승인`이나 `맡김`인데 그 요청의 답변(`REQ-n-A1`)이 기록에 없다.
- `light-refined`(오류): 목적이나 원문 감사가 있는 요청에 `light`를 붙였다. 이미 있던 검사가 꺼진다.
- `light-beside-proof`(경고): 계약이 이미 정하는 출력을 말하는 문장이다. 솔버가 비교하지 않으므로 나온 규칙과 함께 읽고, 맞으면 결정의 `settles`에 이 요구사항을 적는다.
- `light-undecided`(경고): 답변을 받은 요청의 요구사항인데 어느 결정의 `affects`에도 없다.

다음은 모든 요구사항에서 본다: 문장이 없는 번호를 가리킴(`ref-unknown`), 한 항목에 같은 이름을 두 번 적음(`yaml-repeated`).

## 계약

- `{when: 조건, then: 보장}`: 조건이 참인 모든 단계에서 보장이 성립한다.
- `{when: 조건, raises: 코드}`: 오류 조건이다. 여러 오류가 겹치면 그중 하나를 보고하면 된다. `project.yaml`에 `arbiter_success: Success`처럼 성공 코드를 적으면, `raises: Success`는 "해당하는 오류가 없으면 성공"이 된다. 성공 코드는 다른 오류 의무를 면제하지 않는다.
- `{when: 조건, may: 식}`: 허용이다. 다른 의무가 이를 완전히 막지 않는지 증명한다. `may: status == '코드'`는 그 조건에서 보고해도 되는 오류를 하나 더한다. "X가 권고되지만 Y도 가능"은 권고 요구사항의 `raises: X`와 허용 요구사항의 `may: status == 'Y'`로 나눠 쓴다. `priority: may`인 요구사항의 계약은 모두 `may`여야 한다.
- `invariant: true`: 결과를 정하지 않고 제한만 하는 계약이다. 완전성 계산에서 제외된다.

## 식

`and or not`, `== != < <= > >=`, `in {'A','B'}`, `+ - *`, 상수로 나누는 `// %`, `a if c else b`, `implies(a,b)`, `iff(a,b)`, `min max count`, `pow2(x)`, 직전 값 `pre(x)`, 변화 `rise(x) fall(x) changed(x) stable(x)`. 단위가 있는 값은 `ms(500 * n)`처럼 단위를 붙여 비교한다.

'대상 네임스페이스'나 '살펴보는 로그 항목'처럼 하나를 골라 말하는 신호는 임의로 고른 하나에 대한 값이다. 고른 대상은 단계가 지나도 같으므로 `pre(x)`는 같은 대상의 직전 값이고, 그렇게 쓴 계약은 모든 대상에서 성립한다. 명령이 가리키는 것(명령이 지정한 스트림 식별자 등)은 단계마다 달라지므로 그 직전 상태를 `pre()`로 쓰지 않고 `이 명령을 처리하기 직전에 …`라는 입력 신호로 둔다.

## 성질

```yaml
properties:
  - {id: FAN-P1, text: 설명, expr: "implies(pre(Fault) and not Service, Fault)", why: 근거}
```

`init`에서 시작하는 모든 실행에서 성립함을 귀납법으로 증명한다. 다른 주체가 정하는 값(입력)이 나오는 성질은 첫 단계부터, 저장된 값만 나오는 성질은 시작 상태부터 성립해야 한다. 계약과 관계없이 늘 참이거나 조건이 절대 생기지 않는 성질은 `property-vacuous`로 거부된다.

## 목적

```yaml
goals:
  - {id: G-1, text: 과열로 장비가 손상되는 것을 막는다, src: [REQ-1], proved_by: [FAN-P2], status: 승인, by: 김담당, date: 2026-01-02}
  - {id: G-2, text: 소음이 거슬리지 않는다, src: [REQ-1], noproof: 사용자 평가로 확인, status: 확인 필요}
```

`sources/requests.yaml`의 요청마다 목적이 하나 이상 있어야 한다. 답변(`REQ-1-A1`)에는 필요 없다. `status`는 `확인 필요`나 `승인`이고, `승인`에는 `by`가 필요하다. `proved_by`에 적은 성질은 증명과 역번역 검토를 모두 통과해야 한다.

## 상황

```yaml
FAN-CTRL-S6:                # <Spec ID>-S<번호>
  text: 한계 80도, 지금 71도, 배터리 10%, 팬이 돌던 중 → 계속 돈다
  given: {TempLimit: 80, Temp: 71, Batt: 10, SensorOk: true, pre(Fan): true}
  expect: {Fan: true}       # 출력의 값, 또는 forbidden(허용 안 됨), allowed(허용됨)
  open: [Lamp]              # 이 상황에서 정해지지 않은 출력
```

`specc situations`가 아직 보여 주지 않은 경우를 이 형식으로 내고, `specc situation-record`가 답과 함께 저장한다. `given`에는 결과를 정하는 데 필요한 조건만 들어 있으므로, 적히지 않은 신호는 어떤 값이어도 결과가 같다. 모든 출력이 정해지지 않으면 `expect: {}`와 `open`을 함께 적고, 그래도 괜찮은지 묻는다. 'Off'처럼 YAML이 참·거짓으로 읽는 낱말은 따옴표로 감싼다.

`status`는 `승인`(사람이 답함), `확인 필요`(물으려고 골랐지만 아직 답이 없음), `자동 보관`(사람이 보지 않음)이다. `specc situations --keep`은 아직 기록되지 않은 상황을 모두 `자동 보관`으로 저장한다. 자동 보관한 상황의 결과가 바뀌면 `situation-broken`이 나오고, 다시 `--keep`을 실행하면 바뀐 것을 보여 준 뒤 새 결과로 바꾼다. 사람이 답한 상황은 이렇게 바뀌지 않는다.

요청문에서 나온 요구사항은 다음이 모두 상황으로 기록되어야 `gate`를 통과한다.

- 조건식의 각 조건이 참일 때와 거짓일 때. 매번 그 조건만으로 적용 여부가 갈리고, 수치 조건이면 경계 바로 안팎이어야 한다 (일어날 수 있는 경우만).
- 출력의 값을 정하지 않고 범위만 제한하는 계약은 한계 바로 안쪽과 바깥쪽.
- 유지나 기본값 규칙이 있는 출력에 아무 요구사항도 적용되지 않을 때.

## 결정 기록

```yaml
decisions:
  - {id: D-001, status: 확인 필요, topic: 무엇에 대한 것인지, question: 사람에게 물을 질문, choice: 지금 적용한 해석, affects: [FAN-001]}
  - {id: D-002, status: 보임, by: 김담당, level: 2, topic: ..., question: ..., choice: ..., affects: [FAN-002]}
  - {id: D-003, status: 확인 필요, level: 3, why: 몇 초 차이라 쓰는 사람이 알아채지 못한다, topic: ..., question: ..., choice: ..., affects: [FAN-003]}
```

`level`은 1(사람이 정해야 함), 2(정한 것을 사람에게 보여 줌), 3(기록만 함)이다. 적지 않으면 1이다. 3에는 묻지 않은 까닭을 `why`에 적는다.

| `status` | 뜻 |
|---|---|
| `확인 필요` | 아직 아무도 답하지 않았다. `level`이 3이면 기다리는 것으로 세지 않고 "사람이 보지 않음"으로 센다 |
| `승인` | 사람이 정했거나 맞다고 했다. `by`가 필요하다 |
| `맡김` | 사람이 질문을 보고 맡겼다. `by`가 필요하다 |
| `보임` | 사람에게 보여 주었고 다른 말이 없었다. `by`가 필요하고, `level` 1에는 쓸 수 없다 |

`settles`는 이 결정이 해결한 것을 적는 선택 항목이다. `CF-n`(솔버가 보고했다가 계약의 요구가 줄어 사라진 모순, `proof/conflicts.json`)이나 기존 규칙과 직접 비교한 요구사항의 ID를 적으면 보고서와 `PASS` 옆의 알림에서 빠진다. 무엇을 어떻게 정했는지는 `choice`에 적는다.

`specc ask`는 지금 사람에게 보여 줄 것을 순서대로 낸다: 사라진 모순, 비교하지 못한 요구사항, `level` 1, `level` 2, `level` 3 가운데 무작위 3개, 목적, 상황.

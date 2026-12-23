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
decisions.yaml          해석이 갈려 선택한 내용
reviews/*.yaml          역번역 검토 기록 (specc record가 작성)
audits/*.yaml           원문 문장마다 모든 의무가 옮겨졌는지 감사한 기록 (specc audit-record가 작성)
proof/, docs/           specc가 생성 (직접 수정 금지)
```

`extra`, `exclusions`, `decisions`는 커지면 같은 이름의 폴더로 나눠 `exclusions/ch5.yaml`처럼 둘 수 있다.

## project.yaml

`order`는 한 단계 안에서 값이 정해지는 순서다. 뒤쪽 주체는 앞쪽 주체의 현재 값에 반응할 수 있고, 앞쪽 주체는 뒤쪽 주체의 `pre()` 값만 볼 수 있다. `constant_owners`의 신호는 실행 중 바뀌지 않는다. 마지막 주체가 개발 대상이다.

## 신호

```yaml
signals:
  Temp: {t: -40..150, unit: degC, owner: input, desc: 측정된 온도}
  Mode: {t: [Off, Run, Fault], owner: ecu, cover: total, init: Off, desc: 동작 상태}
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
  shall: `Fan`을 켜야 한다
  why: 근거
  verify: {method: test, criteria: 합격 기준}
  contracts: [{when: 조건식, then: 보장식}]
```

문장 속 신호와 용어는 백틱으로 감싼다. 계약으로 쓸 수 없으면 `contracts` 대신 `noncontract: 이유`를 쓴다.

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

`init`에서 시작하는 모든 실행에서 성립함을 귀납법으로 증명한다.

## 결정 기록

```yaml
decisions:
  - {id: D-001, status: 확인 필요, topic: 무엇에 대한 것인지, question: 사람에게 물을 질문, choice: 지금 적용한 해석, affects: [FAN-001]}
```

사람이 승인하면 `status`를 `승인`으로 바꾼다.

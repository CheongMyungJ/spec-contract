# 파일 형식과 계약 언어

## 폴더

```
project.yaml            주체, 처리 순서, 단위
dictionary/*.yaml       신호, 열거형, 정의식, 용어 (이름마다 한 번만)
specs/*.yaml            요구사항, 계약, 성질
sources/requests.yaml   사람이 쓴 요청문과 답변
sources/inventory.json  규격 문서에서 뽑은 문장 목록 (있을 때)
sources/exclusions.yaml 요구사항으로 만들지 않는 문장과 사유
decisions.yaml          해석이 갈려 선택한 내용
reviews/*.yaml          역번역 검토 기록 (specc record가 작성)
proof/, docs/           specc가 생성 (직접 수정 금지)
```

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
- `{when: 조건, raises: 코드}`: 오류 조건이다. 여러 오류가 겹치면 그중 하나를 보고하면 된다.
- `{when: 조건, may: 식}`: 허용이다. 다른 의무가 이를 완전히 막지 않는지 증명한다.
- `invariant: true`: 결과를 정하지 않고 제한만 하는 계약이다. 완전성 계산에서 제외된다.

## 식

`and or not`, `== != < <= > >=`, `in {'A','B'}`, `+ - *`, 상수로 나누는 `// %`, `a if c else b`, `implies(a,b)`, `iff(a,b)`, `min max count`, `pow2(x)`, 직전 값 `pre(x)`, 변화 `rise(x) fall(x) changed(x) stable(x)`. 단위가 있는 값은 `ms(500 * n)`처럼 단위를 붙여 비교한다.

## 성질

```yaml
properties:
  - {id: FAN-P1, text: 설명, expr: "implies(pre(Fault) and not Service, Fault)", why: 근거}
```

`init`에서 시작하는 모든 실행에서 성립함을 귀납법으로 증명한다.

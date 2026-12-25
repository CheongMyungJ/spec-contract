# spec-contract

사람이 쓴 요청문을 **증명된 Spec**으로 바꾸는 Claude Code 플러그인과 검증 도구(`specc`)입니다.

1. 무엇을 이루거나 막으려는 요청인지 먼저 묻고, 그 목적을 증명할 성질로 적습니다.
2. 요청문을 SWE.1 수준의 요구사항으로 나누고 EARS 문형으로 정리합니다.
3. 각 요구사항을 조건과 보장으로 된 계약 식으로 옮깁니다.
4. 저장소에 쌓인 모든 Spec을 합쳐 충돌, 누락, 헛된 조건이 없고 목적이 지켜짐을 두 솔버(Z3, cvc5)로 증명합니다.
5. 솔버가 고른 경계 상황을 보여 주고 결과가 의도와 맞는지 확인받습니다. 확인한 결과는 이후 빌드마다 다시 증명합니다.
6. 요구사항, 계약, 증명 결과, 추적표를 담은 문서를 만듭니다.

충돌이나 빈틈을 찾으면 추측하지 않고 구체적인 반례를 들어 사람에게 묻습니다.

## 사용하기

Claude Code에서 설치합니다. 비공개 저장소이므로 GitHub 로그인이 되어 있어야 합니다. Python 3.10 이상이 필요하고, 솔버는 처음 실행할 때 자동으로 설치됩니다.

```
/plugin marketplace add CheongMyungJ/spec-contract
/plugin install spec-contract@spec-contract
/spec-contract:spec 온도가 한계를 넘으면 팬을 켜고 배터리가 10% 미만이면 꺼 줘
```

명령줄에서 직접 쓸 수도 있습니다.

```
scripts/specc -C examples/fan check             # 바뀐 부분만 증명
scripts/specc -C examples/fan build             # 전체 검사와 문서 생성
scripts/specc -C examples/fan gate --fresh      # CI용: 저장된 결과 없이 모두 다시 증명
scripts/specc -C examples/fan explain FAN-001   # 같은 출력을 다루는 계약 보기
scripts/specc -C examples/fan situations --all  # 사람에게 보여 줄 상황 고르기
```

## 무엇을 증명하나

| 검사 | 뜻 |
|---|---|
| 충돌 | 허용된 모든 입력에 대해, 적용되는 의무를 모두 만족하는 출력이 있는가 |
| 누락 | 모든 상황에서 출력이 결정되는가 |
| 회피 없음 | "그 행동을 안 하면 된다"로 빠져나가지 않고, 상대가 고를 수 있는 모든 적법한 행동에 대해 성립하는가 |
| 헛된 계약 | 다른 계약을 모두 지키면서도 조건이 생길 수 있고, 의무가 위반될 수 있는가 |
| 주체와 순서 | 자기가 제어하지 못하는 값이나 아직 모르는 값에 의무를 지지 않는가 |
| 시작 | 계약을 이미 지키는 첫 상태가 있는가. 초깃값(`init`)을 적은 신호는 그 값으로, 적지 않은 신호는 제품을 만드는 쪽이 고를 수 있는 값으로 본다 |
| 조건부 증명 | 다른 주체의 의무에 기대어야만 성립한다면 어떤 의무인가 |
| 성질 | 여러 단계를 거쳐도 핵심 의도가 깨지지 않는가 (귀납법) |
| 목적 | 요청마다 목적이 있고, 목적에 연결한 성질이 증명되며, 그 성질이 헛된 말이 아닌가 |
| 확인한 상황 | 사람에게 보여 준 상황에서 계약이 지금도 같은 결과를 내는가. 요청문에서 나온 요구사항의 모든 조건을 경계 안팎에서 보여 주었는가 |
| 추적성 | 원문의 모든 문장이 요구사항이나 사유 있는 제외로 처리됐는가 |
| 검토 기록 | 모든 요구사항의 역번역 검토와 모든 원문 문장의 감사가 지금 내용에 대해 끝나 있는가 |

**증명하지 못하는 것:** 계약이 사람의 의도와 같은지는 역번역 검토, 상황 확인, 사람의 승인으로 확인합니다. `PASS`는 사람이 승인했다는 뜻이 아니며, 남은 확인은 문서 첫머리에 `사람 확인 필요`로 나옵니다. 아무도 언급하지 않은 상황도 증명 범위 밖입니다.

## 구성

- [skills/spec](skills/spec/SKILL.md): 대화 흐름 · [파일 형식과 계약 언어](skills/spec/references/format.md)
- [agents](agents): 역번역 검토자, 원문 대조 감사자, 누락 탐색자
- [src/speccontract](src/speccontract): 검증 엔진과 문서 생성기
- [projects/nvme-1.4c](projects/nvme-1.4c/docs/README.md): NVMe Base Specification 1.4c의 규범 문장 전체를 요청문으로 보고 정제한 Spec
- [examples/fan](examples/fan/docs/README.md): 임베디드 예제 · [examples/account](examples/account/docs/README.md): 일반 소프트웨어 예제

증명은 입력에 대한 식으로 쓴 출력(증인)을 찾아 한정자 없는 질의로 바꾼 뒤 Z3로 판정하고, 같은 질의를 cvc5에 다시 묻습니다. 상황 하나하나는 Z3가 반박에 쓴 전제만 추려 cvc5에 묻고(전제가 적은 질문에서 불가능하면 전체에서도 불가능합니다), 답이 없으면 전체 질의로 다시 묻습니다. `specc -C <폴더> check --fresh --dump-smt <폴더>`로 판정에 쓴 질의를 SMT-LIB 파일로 받아 다른 도구로 재확인할 수 있습니다.

개발할 때는 `pip install -e '.[dev]'` 후 `pytest`를 실행합니다.

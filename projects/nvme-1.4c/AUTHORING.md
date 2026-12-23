# NVMe 1.4c 요구사항 작성 규칙

규격의 규범 문장 하나하나를 사람이 준 요청문으로 보고, 심사 품질의 요구사항과 증명 가능한 계약으로 바꿉니다.
기준 예시는 `specs/10-registers.yaml`, `specs/11-memory.yaml`, `specs/12-lifecycle.yaml`입니다. 형식과 밀도를 그대로 따릅니다.

## 1. 원칙

1. **원문을 확인하고 씁니다.** 추출된 문장만 보지 말고 그 쪽의 앞뒤 문단과 표를 읽습니다. 조건은 문장 밖에 있는 경우가 많습니다.
2. **번역하지 않습니다.** 규격 문장을 그대로 옮기지 말고 누가, 어떤 조건에서, 무엇을 해야 하는지로 다시 씁니다. 영어 원문을 저장소 파일에 남기지 않습니다.
3. **꾸미지 않습니다.** 원문에 없는 수치나 의무를 만들지 않습니다. 보완이 필요하면 `derived`에 근거를 적습니다.
4. **모호하거나 모순된 곳을 숨기지 않습니다.** `decisions/<글자>.yaml`에 질문과 임시 해석을 기록합니다.
5. **이름만 바꾼 계약을 쓰지 않습니다.** 문장 전체를 참/거짓 신호 하나로 만들어 `when: A, then: B`로 쓰면 증명할 내용이 없습니다. 값, 상태, 필드 관계로 표현되지 않으면 `noncontract`에 솔직한 이유를 적습니다.

## 2. 문장마다 결론 하나

모든 배정 문장은 다음 중 하나가 되어야 합니다. 빠지면 `trace-missing` 오류입니다.

- 요구사항의 `src`에 들어갑니다. 같은 의무를 반복하는 문장은 한 요구사항에 함께 넣습니다. 한 문장에 의무가 둘이면 요구사항도 둘이고 `src`는 같습니다.
- `sources/exclusions/<글자>.yaml`에 이유와 함께 제외합니다.
  `S1.2-03: {reason: duplicate, of: S1.2-01}` / `{reason: informative, note: …}` / `{reason: definition}` / `{reason: heading}` / `{reason: out-of-scope, note: …}` / `{reason: other-document, note: …}`
- 제외는 규범이 아닌 문장에만 씁니다. shall 문장을 informative로 빼려면 왜 의무가 아닌지 note로 설명해야 합니다.

키워드가 없지만 동작을 정하는 문장이나 표는 `sources/extra/<글자>.yaml`에 `X<절>-A: {section, page, note}`로 추가하고 `src`에 씁니다. 상태 전이를 완성하는 데 필요한 것만 추가합니다.

## 3. 요구사항 형식

`id, title, type, priority, src, (derived), (where|while|when|if), actor, shall, why, verify, contracts|noncontract`

- `type`: functional interface data performance constraint safety security reliability
- `priority`: shall과 mandatory는 `must`, should와 recommended는 `should`, may는 `may`
- 절 끝: `where` …경우 / `while` …동안, …상태에서 / `when` …면, …때 / `if` …면, …경우
- 서술 끝: must `…야 한다`, should `…것이 권고된다`, may `…수 있다`. `shall`에는 의무가 하나만 들어갑니다.
- `actor`: 컨트롤러, NVM 서브시스템, 호스트
- `why`: 지키지 않으면 무엇이 잘못되는지. 원문에 이유가 없으면 규격 문맥에서 분명한 것만 씁니다.
- `verify`: `{method: test|analysis|inspection|demonstration, criteria: 합격과 불합격을 가르는 구체적 조건}`. 경계값과 구체적인 상태 코드를 적습니다.
- 백틱에는 사전에 있는 이름, enum 값, 명령어 이름만 씁니다. 그 밖의 필드 약어는 백틱 없이 씁니다.
- 막연한 말(적절한, 충분한, 빠르게, 등), 대명사로 시작하는 문장, 번역투를 쓰지 않습니다.
- YAML: 값에 `: `, `{`, `,`(흐름 표기 안), 시작 백틱이 있으면 큰따옴표로 감쌉니다.

## 4. 계약

- 식: `and or not == != < <= in {'A','B'} + - * (상수배) // % (상수 또는 pow2) a if c else b, implies(a,b) iff min max count pow2(n) pre(x) rise fall changed stable ms(…) bytes(…)`
- `x`는 이 단계의 값, `pre(x)`는 앞 단계의 값입니다. 순서는 cfg → env → host → ctrl이며, 앞선 쪽은 뒤쪽의 현재 값을 볼 수 없습니다. 호스트 의무가 컨트롤러 상태를 보면 `pre(CSTS.RDY)`처럼 씁니다.
- **소유자 고르기**: `cfg`는 바뀌지 않는 능력과 Identify 값, `env`는 매체 오류나 시간처럼 아무도 정하지 않는 사실, `host`는 호스트가 쓰는 값과 명령 필드, `ctrl`은 컨트롤러의 출력과 상태입니다.
  컨트롤러의 의무(`then`)에는 ctrl 또는 cfg 신호가, 호스트의 의무에는 host 신호가 있어야 합니다.
- **명령 오류**는 `{when: 조건, raises: 상태}`로 씁니다. 여러 오류가 겹치면 규격 4.6.1.2절대로 그중 하나를 돌려주면 됩니다. 규격이 우선순위를 정한 경우에만 조건으로 표현합니다. 명령이 특정 상태로 끝나야 하면 오류도 `raises`를 씁니다(`then: cqe.status == …`는 다른 오류와 모순됩니다).
- 성공했을 때의 결과는 `when: cmd.op == 'X' and Done`으로 씁니다. `Done`은 `cqe.status == 'Success'`입니다.
- **허용**은 `{when, may}`로 씁니다. 금지로 바꾸지 않습니다.
- **상태 신호**(`cover: hold`)는 전이를 정한 요구사항만 값을 바꿉니다. 리셋(`AnyReset`) 때의 값도 빠뜨리지 않습니다. `hold`인 신호를 `then`에서 바꾸는 조건은 `when`에 분명히 드러나야 합니다.
- ctrl 신호의 `cover`: `total`(모든 상황에서 계약이 값을 정함을 증명) / `hold` / `default=값` / `free`(+ `why`). 상태에는 `hold`, 계산 결과에는 `total`, 정말로 구현이 정하는 값에만 `free`를 씁니다.
- 호스트 금지: "X인 동안 Y 명령을 보내지 않는다" → `{when: X, then: cmd.op != 'Y'}`
- 필드 관계: "비트가 0이면 필드는 0" → `{when: not IDC.비트, then: IDC.필드 == 0}`

## 5. 증명 결과 읽기

- `conflict`: 증인에 나온 상황에서 두 계약을 함께 지킬 수 없습니다. 조건을 빠뜨렸는지 원문을 다시 보고, 정말로 규격이 모순이면 결정 기록에 남긴 뒤 한쪽을 좁힙니다. **조건을 임의로 약하게 만들어 통과시키지 않습니다.**
- 증인에 `cqe.status=Success`가 있는 `conflict`: 그 상황에서도 명령이 성공으로 끝날 수 있게 되어 있다는 뜻입니다. 엔진은 허용되는 **모든** 완료 상태에 대해 나머지 출력이 가능한지 증명합니다. 대개 그 상황을 거부하는 오류(`raises`)를 빠뜨린 것이니 원문에서 상태 코드를 찾습니다. 규격이 정하지 않았으면 결정 기록에 남깁니다.
- `tautology`: 항상 참이라 요구하는 것이 없습니다. `vacuous`/`blocked`: 조건이 절대로 일어나지 않습니다.
- `incomplete`: `cover: total`인데 값을 정하지 않은 상황이 있습니다.
- `contract-owner`/`contract-causality`: 소유자나 순서가 틀렸습니다. 대개 `pre()`가 빠졌습니다.

## 6. 공용 사전

`dictionary/00-core.yaml`, `10-registers.yaml`, `11-memory.yaml`, `12-lifecycle.yaml`, `13-shared.yaml`의 이름을 먼저 찾아 씁니다. 같은 것을 새 이름으로 다시 선언하지 않습니다.
없는 것만 자기 사전 파일에 추가하고, 이름은 규격 약어를 따릅니다: `cmd.<필드>`, `IDC.<필드>[_비트]`, `IDNS.<필드>[_비트]`, `FEAT.<기능>_<필드>`, `LOG.<로그>_<필드>`.
공용 파일은 고치지 않습니다. 틀린 곳이 있으면 보고서에 적습니다.

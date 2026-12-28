# 네임스페이스 식별과 용량

## NSID 고유성

- 공유 네임스페이스의 NSID는 접근할 수 있는 모든 컨트롤러에서 같다. [1.4.1] 공유에 관한 나머지 규칙은 [shared-namespace.md](shared-namespace.md)에 있다.
- Namespace Management, ANA Reporting, NVM Sets 중 하나라도 지원하면 NSID는 NVM subsystem 안에서 고유해야 한다. 어느 컨트롤러로 접근하든 같은 NSID는 같은 물리 네임스페이스를 가리킨다. [6.1.6]
- 우리 제품은 [Namespace Management](namespace-management.md)와 [NVM Set](nvm-sets.md)을 지원하므로 위 규칙을 따른다. `[결정]` 새 네임스페이스에 줄 번호는 [NSID 고르기](namespace-management.md#nsid-고르기)에서 정한다.
- 셋 다 지원하지 않으면 공유 네임스페이스의 NSID는 고유해야 한다. 전용(private) 네임스페이스의 NSID는 고유하지 않아도 된다. [6.1.6]

## 크기, 용량, 사용량

항상 NSZE ≥ NCAP ≥ NUSE이다. [6.1.7]

| NSFEAT.THINP | NCAP | NUSE |
|---|---|---|
| 1 (씬 프로비저닝) | NSZE보다 작게 보고할 수 있다 | 할당된 블록 수를 추적해서 보고한다 |
| 0 | NSZE와 같게 보고한다 | 항상 NCAP과 같게 보고할 수 있다 |

- 다음 명령으로 기록된 논리 블록은 할당됨으로 표시한다. [6.1.7]
  - Write
  - Write Uncorrectable
  - 블록을 할당 해제하지 않는 Write Zeroes. [DEAC=0이면 언제나](write-zeroes.md#결과) 해당한다 `[제품]`
- sanitize가 성공해 해제된 블록은 할당 표시를 지운다. 해제하지 않는 sanitize가 성공하면 할당 표시를 바꾸지 않는다. 실패한 sanitize에서 Exit Failure Mode로 [회복하면](sanitize-operation.md#실패와-회복) 모두 지운다. [sanitize-operation.md](sanitize-operation.md#해제-여부) 참고. `[결정]`
- 포맷이 성공하면 모든 블록의 할당 표시를 지운다. 새 크기는 [format-nvm.md](format-nvm.md#포맷한-뒤의-네임스페이스)를 따른다. `[결정]`
- ANA Reporting을 지원하면, ANA Inaccessible 또는 ANA Persistent Loss 상태인 컨트롤러는 NUSE와 NVMCAP을 0h로 보고한다. [6.1.7] 우리 제품은 [ANA Persistent Loss에서](ana-commands.md#identify) 해당한다. 이때는 위의 NSZE ≥ NCAP ≥ NUSE와 THINP=0의 NUSE 규칙보다 앞선다. `[결정]`
- 쓰기 때문에 NUSE가 NCAP을 넘게 되면 Capacity Exceeded로 끝낸다. [4.6.1.2.1]

## 용량이 부족할 때의 Write

`[제품]` 캐시에만 있는 데이터를 성공으로 알린 뒤 공간이 바닥나면 그 데이터를 둘 곳이 없다. 이를 막기 위한 규칙이다.

- 적용 조건: 다음을 모두 만족하는 Write
  - 네임스페이스의 THINP=1이다.
  - Write를 성공으로 완료하는 시점에 NCAP − NUSE가 NCAP의 3%보다 작다.
  - Write 범위에 이 Write 전까지 할당되지 않았던 블록이 하나라도 있다.
- 이 조건에 맞는 Write는 할당되지 않았던 블록의 데이터와 메타데이터를 실제 매체에 기록한 뒤에 성공으로 완료한다. FUA 값과 관계없다. 캐시를 끈 컨트롤러가 있으면 할당 여부와 관계없이 [쓰기 완료 규칙](write-cache.md#쓰기-완료-규칙)도 지킨다.
- 남은 용량은 NCAP − NUSE 그대로 계산한다. 물리 공간의 여유를 따로 비교하지 않고, 캐시에만 있는 데이터의 양을 더 빼지도 않는다.
- 용량 조건은 처리를 시작할 때가 아니라 성공으로 완료하는 시점의 NUSE로 판단한다. 시작할 때는 여유가 있었더라도, 처리하는 동안 다른 쓰기 때문에 기준보다 적어졌으면 매체에 기록한 뒤에 완료한다.
- 이때의 NUSE에는 이 Write가 새로 할당한 블록도 넣는다.
- 전원이 끊겨도 캐시 내용이 보존되는 구성에서도 적용한다. 전원이 아니라 공간이 문제이기 때문이다.
- Write 범위에 할당된 블록과 할당되지 않은 블록이 섞여 있으면, 할당되지 않은 블록이 모두 매체에 기록될 때까지 명령 전체의 완료를 미룬다.
- 결합 명령의 Write에도 적용한다. Write Zeroes와 Write Uncorrectable에는 적용하지 않는다. 다만 Write Uncorrectable은 [언제나](write-uncorrectable.md#완료하는-때) 매체에 기록한 뒤 완료한다.

예: NCAP이 1,000,000블록이면 기준은 30,000블록이다. 할당되지 않은 블록 8개에 쓰는 Write의 결과는 다음과 같다.

| 시작할 때 남은 용량 | 완료 시점에 남은 용량(이 Write 포함) | 캐시에만 있을 때 성공으로 완료 |
|---|---|---|
| 30,008 | 30,000 | 가능 |
| 30,007 | 29,999 | 불가. 매체에 기록한 뒤 완료 |
| 50,000 | 29,000 (다른 쓰기가 그 사이 할당) | 불가. 매체에 기록한 뒤 완료 |

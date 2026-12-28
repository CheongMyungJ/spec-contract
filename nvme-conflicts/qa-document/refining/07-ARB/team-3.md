NVM Set 구성은 지금 문서대로 **NVM Set 1개, Endurance Group 1개**로 확정하겠습니다. 이미 `nvm-sets.md`에 `[결정]`으로 적혀 있어서 이번에 고친 파일은 없습니다.

나중에 여러 개로 나눠 팔기로 하면 `nvm-sets.md`에서 다음을 먼저 고쳐야 합니다.
- NVM Set과 Endurance Group의 수, 용량, 식별자
- 네임스페이스를 만들 때 식별자가 0h이면 어느 NVM Set을 고를지
- 지정한 NVM Set의 용량이 모자랄 때의 처리 (다른 NVM Set에 여유가 있어도 나누어 만들 수 없습니다)

더 여쭐 것은 없습니다. 답을 기다리는 항목도 남아 있지 않으니 `requirements/`를 개발자에게 넘기시면 됩니다. 목차와 표기 설명은 `requirements/README.md`에 있습니다.

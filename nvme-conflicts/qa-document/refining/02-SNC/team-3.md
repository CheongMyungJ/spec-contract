Sanitize 요구사항 정리를 마쳤습니다. 맡겨 주신 두 항목은 지난번에 정한 대로 확정하며, 문서에 이미 그렇게 적혀 있어 이번에 고친 파일은 없습니다. 더 여쭐 것도 없습니다.

- **기다리는 동안의 상태 변경:** 최대 750ms를 기다리는 동안 쓰기 보호 변경과 펌웨어 활성화 명령은 완료를 미루고, PMR은 켜지지 않게 합니다. sanitize가 시작되면 미뤄 둔 명령은 Sanitize In Progress로 중단합니다.
- **Crypto Erase:** 지원하지 않으며, 요청이 오면 Invalid Field in Command로 거절합니다. 지원하는 종류는 Block Erase와 Overwrite입니다.

두 항목 모두 `requirements/sanitize-command.md`에 `[결정]`으로 표시되어 있습니다. 나중에 바꾸려면 이 문서를 먼저 고치면 됩니다. Crypto Erase를 추가할 때는 `sanitize-operation.md`의 지우는 방법, 해제하지 않을 때 읽히는 값, 예상 시간도 함께 고쳐야 합니다.

이제 `requirements/`를 개발자에게 넘기셔도 됩니다. `README.md`의 목차부터 보면 됩니다.

답변을 모두 반영했습니다. 더 물을 것은 없습니다. `[확인 중]` 표시와 README의 확인 중 목록은 지웠고, 맡기신 사항은 `[결정]`으로 바꿨습니다.

## 답변대로 고친 것
- **3번:** CMB 주소가 바뀌면 이전 범위를 쓰던 명령은 전송을 다 마쳤어도 모두 InvalidCmbUse로 끝냅니다.
- **5번:** 오류를 직접 만난 명령만 InternalError이고, 그 뒤 막힌 명령은 InvalidCmbUse입니다. 호스트가 4 KiB 페이지 전체를 다시 쓰면 바로 풀리고, CMB를 비워도 풀리지 않습니다.
- **6번:** 탄력 버퍼와 겹치지 않는 PMR 읽기는 바로 끝냅니다.
- **규칙 1:** CFS는 활성화를 시작한 뒤 100 ms 안에 올립니다.
- **규칙 4:** 아직 안 쓴 위치는 FFh로 읽힙니다. 맞추기 위해 CMB가 꺼져 있을 때의 읽기 값과 sanitize 뒤의 CMB 내용도 FFh로 바꿨습니다.

## 답변을 지키느라 새로 정한 것
- **3번:** 이전 CMB 범위를 쓰는 AWUPF 크기 이하의 Write는 완료를 알릴 때까지 예전 데이터를 보관하고, 새 데이터를 다른 명령에 보이지 않습니다. InvalidCmbUse로 끝나면 규격상 예전 데이터가 읽혀야 하기 때문입니다. **CMB를 쓰는 작은 Write의 구현 부담이 커지므로** 개발자에게 미리 알려 주세요.
- **5번:** 호스트가 페이지를 여러 번에 나누어 써도 합쳐서 전체를 썼으면 풉니다. 막힌 상태는 리셋해도 남고, 전원이 끊기면 없어집니다.

## 맡기신 것을 정한 내용

| 항목 | 결정 |
|---|---|
| 크기 | Boot Partition은 하나에 16 MiB, CMB 64 MiB, PMR 64 MiB |
| 용도 | CMB는 데이터, PRP List/SGL, Submission Queue를 허용하고 Completion Queue는 막음. PMR은 데이터만 허용 |
| 큐가 이전 CMB 범위에 있을 때 | I/O Submission Queue는 그 큐만 멈춤. Admin Submission Queue나 Completion Queue이면 CFS를 올림 |
| 새 CMB 범위와 겹치게 된 명령 | 전송이 남았으면 InvalidCmbUse, 이미 마쳤으면 정상 완료 |
| 리셋 때 CMB | Controller Reset과 Function Level Reset에서도 비움 |
| PMR 보호 | 전원 차단 보호 회로로 지킴. 충전될 때까지 최대 15초 준비를 늦추고, 충전 실패나 고장이면 읽기 전용. 셧다운 뒤에도 회로로 지킴 |
| 처리 중에 PMR을 옮기거나 끌 때 | CMB와 같이 전송을 멈추고 Invalid Field in Command로 끝냄 |

크기는 하드웨어 자료 없이 정한 값입니다. 개발에 들어가기 전에 하드웨어 담당자에게 다음을 확인해 주세요.
- CMB와 PMR에 64 MiB씩 쓸 메모리가 있는지
- 보호 회로가 쓰기 캐시와 PMR 64 MiB를 함께 저장할 전력을 내는지

어렵다면 크기 값(BPSZ, CMBSZ, PMR의 BAR 크기)만 고치면 되고, 다른 규칙은 그대로입니다.

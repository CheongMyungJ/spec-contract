# Controller Memory Buffer: 명령과 큐에서 쓰기

호스트가 큐, PRP List/SGL, 데이터를 CMB에 둘 때의 조건과, 쓰는 중에 주소가 바뀌거나 메모리 오류가 났을 때의 처리를 다룬다. "CMB 범위"와 필드 값은 [cmb-registers.md](cmb-registers.md)에 있다.

이 문서에서 "InvalidCmbUse"는 상태 Invalid Use of Controller Memory Buffer(SCT 0h, SC 12h)이다.

## 사용 조건

"우리 제품" 열은 [CMBLOC과 CMBSZ의 값](cmb-registers.md#cmbloc-38h과-cmbsz-3ch)에 따른 결과이다. 데이터에는 메타데이터도 포함한다.

| 두는 것 | 조건 [3.1.11, 3.1.12, 4.7] | 우리 제품 |
|---|---|---|
| 호스트 → 컨트롤러 명령의 데이터 | WDS=0이면 CMB에서 가져올 수 없다 | 가능 |
| 컨트롤러 → 호스트 명령의 데이터 | RDS=0이면 CMB로 전송할 수 없다 | 가능 |
| PRP List, SGL | LISTS=0이면 둘 수 없다 | 가능 |
| Submission Queue | SQS=0이면 둘 수 없다 | 가능 |
| Completion Queue | CQS=0이면 둘 수 없다 | **불가** |
| 큐 하나의 전체 메모리 | CQMMS=0이면 모두 CMB 안이거나 모두 밖이어야 한다 | 제한 적용 |
| CMB 안의 큐 | CQPDS=0이면 물리적으로 연속이어야 한다 | 제한 적용 |
| 한 명령의 PRP List/SGL 전체 | CDPMLS=0이면 모두 CMB 안이거나 모두 밖이어야 한다 | 제한 적용 |
| CMB 안의 PRP List/SGL | CDPCILS=0이면 그 명령도 CMB 안의 Submission Queue에 있어야 한다 | 제한 적용 |
| 한 명령의 데이터와 메타데이터 전체 | CDMMMS=0이면 모두 CMB 안이거나 모두 밖이어야 한다 | 제한 적용 |

"우리 제품" 열의 값은 `[결정]`이다. 구현은 레지스터에 보고한 값에 따라 판단하게 만들어, 값이 바뀌어도 동작이 맞아야 한다. `[결정]`

## 조건을 어겼을 때

- 조건을 어긴 명령은 InvalidCmbUse로 실패시킨다. [4.7] I/O 명령에서 다른 오류와 겹치면 [데이터 포인터 오류](data-pointer-check.md#오류가-여러-개일-때)로 친다.
- `[결정]` 위반을 찾으면 더 전송하지 않는다. 매체, 할당 상태, Feature 값을 바꾸는 명령이면 아무것도 바꾸지 않는다. 바꾸기 전에 데이터 포인터 전체를 검사한다.
- 큐를 만드는 명령도 같다. CMB에 둘 수 없는 큐를 CMB에 만들려 하거나, 큐가 CMB 안팎에 걸치면 InvalidCmbUse로 중단하고 큐를 만들지 않는다.
- CMB에 있는 큐를 PC=0으로 만들려는 명령도 InvalidCmbUse로 중단한다. CAP.CQR=1이라 PC=0은 원래 Invalid Field in Command이지만 [controller-registers.md](controller-registers.md#cap), CMB 안의 큐는 규격이 이 상태를 필수로 정했다. [5.3, 5.4] `[결정]` PC=0이면 PRP1이 가리키는 PRP List의 항목 중 하나라도 CMB 범위 안이면 CMB에 있는 큐로 본다.
- 큐를 만드는 명령에서 이 조건을 검사하는 순서는 [queue-creation.md](queue-creation.md#검사-순서)에 있다.
- Admin Queue는 오류를 돌려줄 명령이 없으므로 [잘못된 설정으로 활성화할 때](controller-enable-reset.md#잘못된-설정으로-활성화할-때)에 따라 CFS로 알린다. `[제품]`
- CMB 범위가 꺼져 있으면(CMBSTS.CBAI=1인 경우 포함) 모든 주소를 CMB 밖으로 해석하므로 이 조건에 걸리지 않는다. [3.1.16]

## 처리 중에 CMB 범위가 바뀔 때

`[제품]` 남은 전송을 바뀐 주소 해석으로 이어 가면 데이터가 엉뚱한 호스트 메모리로 들어간다. 이를 막는다.

"범위가 바뀐다"는 켜져 있던 CMB 범위의 시작 주소가 바뀌거나 범위가 꺼지는 것이다. `[결정]` CMSE나 CRE를 0으로 쓰거나 유효하지 않은 CBA를 쓴 경우도 위험이 같으므로 포함한다. 같은 값을 다시 쓰면 바뀐 것이 아니다.

1. 이전 범위를 쓰던 명령의 전송을 모두 멈춘다. 새 해석으로든 이전 해석으로든 더 전송하지 않는다.
2. 새 CMBMSC 값에 따라 주소를 해석하기 시작한다.
3. 이전 범위를 쓰던 명령을 모두 InvalidCmbUse로 완료한다.

- "이전 범위를 쓰던 명령"은 Submission Queue에서 가져왔고 아직 CQE를 올리지 않은 Admin 명령과 I/O 명령 가운데 데이터, 메타데이터, PRP List/SGL 중 하나라도 이전 범위에 있는 것이다. 이전 범위 안의 Submission Queue에서 가져온 명령도 포함한다. `[결정]`
- 이전 범위와 관계없는 명령은 정상 처리한다.
- `[제품]` 전송을 이미 모두 마치고 CQE만 남은 명령도 정상 완료하지 않고 InvalidCmbUse로 끝낸다. 기준은 CMBMSC 쓰기를 받은 시점에 CQE를 올렸는지이다. 이미 CQE를 올린 명령에는 영향이 없다.
- 실패로 끝낸 Write에도 [원자성 규칙](atomicity.md#nawupf-크기-이하이고-nabspf-경계를-넘지-않는-쓰기)을 지킨다. AWUPF 크기 이하이면 이후 읽기는 예전 데이터를 반환해야 한다. [5.15.2.2] 이를 위해 `[결정]` 이전 범위를 쓰는 AWUPF 크기 이하의 Write는 CQE를 올릴 때까지 예전 데이터를 버리지 않고, 새 데이터를 다른 명령에 보이지 않는다. InvalidCmbUse로 끝나면 새 데이터를 버린다. 새 데이터를 매체에 이미 기록했더라도 같고, 그 뒤 전원이 끊겼다 들어와도 새 데이터가 나타나면 안 된다.
- `[결정]` 그 밖의 명령(예: 할당 해제, Set Features)이 이미 끝낸 변경은 되돌리지 않는다. 아직 하지 않은 변경은 하지 않는다.
- `[결정]` 호스트 메모리를 쓰던 명령이라도 그 주소가 새 범위 안으로 들어오게 되면 똑같이 멈추고 InvalidCmbUse로 끝낸다. 남은 전송이 CMB로 잘못 들어가기 때문이다. 이 경우는 전송이 남은 명령에만 적용한다. 이전 범위를 쓰지 않았고 전송을 이미 마친 명령은 정상 완료한다.
- `[결정]` 호스트가 CMBMSC나 CMBSTS를 읽어 새 설정을 확인했다면, 그 뒤로는 이전 해석에 따른 전송이 하나도 일어나지 않아야 한다.
- 범위가 바뀐 뒤 Submission Queue에서 가져온 명령은 새 해석으로 처리한다. 단, 아래에서 멈추게 한 큐에서는 가져오지 않는다.
- 결합 명령은 [compare-and-write.md](compare-and-write.md#compare-and-write-결합-명령)의 표를 따른다. Compare가 InvalidCmbUse로 끝나면 Write는 Command Aborted due to Failed Fused Command이다.

예: Read가 CMB로 64 KiB 가운데 32 KiB를 전송했을 때 호스트가 CBA를 바꿈 → 나머지 32 KiB는 이전 주소로도 새 주소로도 전송하지 않고 InvalidCmbUse로 완료한다.

예: CMB에서 데이터를 모두 가져온 4 KiB Write(AWUPF 크기 이하)의 CQE를 올리기 직전에 호스트가 CBA를 바꿈 → InvalidCmbUse로 완료하고, 이후 읽기는 예전 데이터를 반환한다.

### 큐가 이전 범위에 있을 때

`[결정]` 큐의 주소도 더는 그 큐를 가리키지 않는다. 이전 주소를 호스트 메모리로 해석해 명령을 가져오거나 CQE를 올리면 안 된다. 호스트 메모리에 있었지만 새 범위와 겹치게 된 큐도 똑같이 처리한다.

| 큐 | 처리 |
|---|---|
| I/O Submission Queue | 새 명령을 가져오지 않는다. 이미 가져온 명령은 InvalidCmbUse로 완료한다. 호스트는 큐를 지우고 다시 만들어야 한다 |
| Admin Submission Queue | 새 명령을 가져오지 않고 CSTS.CFS를 1로 한다 |
| Completion Queue(Admin, I/O) | CQE를 올릴 곳이 없으므로 그 큐에 아무것도 올리지 않고 CSTS.CFS를 1로 한다 |

## 메모리 오류

`[제품]` 깨진 데이터가 매체에 기록되는 것을 막으면서 CMB의 나머지는 계속 쓰게 한다.

| 명령 | 상태 |
|---|---|
| CMB에서 명령 데이터(메타데이터 포함)를 가져오다가 정정할 수 없는 메모리 오류를 직접 만난 명령 | Internal Error |
| 그 뒤로 막힌 페이지에서 데이터를 하나라도 가져와야 하는 명령 | InvalidCmbUse |

- 오류가 난 페이지를 막는다. 페이지는 CMB 시작부터 4 KiB 단위이며 CC.MPS와 관계없다. CMB 주소를 옮겨도 막힌 위치(CMB 안의 오프셋)는 같다.
- 막힌 페이지를 쓰는 명령은 데이터를 가져오지 않고 중단한다. 이미 처리 중이지만 그 페이지를 아직 다 가져오지 않은 명령도 같다.
- 깨진 데이터를 매체나 캐시에 새 데이터로 남기지 않는다. 다른 쓰기의 데이터에도 섞이지 않게 한다. AWUPF 크기 이하의 Write이면 [예전 데이터를 유지](atomicity.md#nawupf-크기-이하이고-nabspf-경계를-넘지-않는-쓰기)한다.
- 막히지 않은 페이지만 쓰는 명령은 정상 처리한다. 페이지를 막았다는 이유로 CSTS.CFS를 1로 하지 않는다. 단, 이 오류로 난 Internal Error도 [16개 쌓이면 CFS를 올리는 규칙](internal-error-limit.md#조건)에서 센다.

### 막힌 페이지 풀기

- `[제품]` 호스트가 그 4 KiB 페이지 전체를 다시 썼을 때 바로 푼다. 일부만 쓴 것으로는 풀지 않는다.
- `[제품]` CMB를 [비우는 것](cmb-registers.md#켠-뒤-쓰지-않은-위치-읽기)으로는 풀지 않는다. 리셋하거나 CMB를 껐다 켜도 막힌 상태를 유지한다.
- `[결정]` PCI Express 쓰기 하나로는 4 KiB를 다 쓰지 못하는 것이 보통이므로, 막힌 뒤의 쓰기를 합쳐서 모든 바이트가 한 번 이상 쓰였는지로 판단한다. 순서와 나눈 크기는 따지지 않는다. 막힌 뒤 CMB를 비우면 그때까지 쓴 것은 세지 않고 처음부터 다시 센다.
- `[결정]` 마지막 바이트를 쓴 뒤 Doorbell로 제출한 명령은 풀린 페이지를 써야 한다.
- `[결정]` 호스트의 PCI Express 쓰기만 센다. 컨트롤러가 데이터를 보낸 것(Read 등)이나 sanitize가 바꾼 것으로는 풀지 않는다.
- `[결정]` 일부만 쓸 때 같은 정정 단위의 깨진 나머지 바이트가 정상으로 보이게 만들지 않는다.
- `[결정]` 푼 페이지에서 다시 오류가 나면 처음처럼 그 명령을 Internal Error로 끝내고 다시 막는다.
- `[결정]` 막힌 상태는 저장하지 않는다. 전원이 끊겼다 들어오면 CMB 내용이 모두 새로 시작하므로 막힌 페이지도 없다.

| 순서 | 결과 |
|---|---|
| Write A가 페이지 3에서 오류를 만남 | A는 Internal Error. 페이지 3을 막음 |
| Write B가 페이지 3을 씀 | InvalidCmbUse |
| Write C가 페이지 4만 씀 | 정상 처리 |
| 호스트가 페이지 3의 앞 2 KiB만 다시 쓴 뒤 Write B를 다시 보냄 | InvalidCmbUse |
| 호스트가 나머지 2 KiB도 다시 쓴 뒤 Write B를 다시 보냄 | 정상 처리 |

### 그 밖의 경우

`[결정]`

- 오류를 직접 만난 명령과 막힌 명령 모두 DNR 비트를 1로 한다. 페이지를 다시 쓰지 않고 같은 명령을 그대로 보내면 또 실패한다.
- 명령이 Internal Error로 끝나면 그 명령마다 [internal-error.md](internal-error.md)에 따라 비동기 이벤트를 보낸다. 다른 Internal Error와 합쳐서 세며 `[제품]`, 최근 10분에 이번 것까지 3번 이하이면 Transient Internal Error(04h), 4번째부터는 Persistent Internal Error(03h)이다. 페이지를 막았다는 이유로 이벤트를 따로 더 보내지 않는다. [4.6.1.2.1, 5.2]
- Internal Error로 끝난 명령 없이 페이지를 새로 막으면(아래의 PCI Express 읽기, Submission Queue 항목 오류) Transient Internal Error를 한 번 보내고, 횟수에는 넣지 않는다.
- 컨트롤러가 막힌 페이지로 데이터를 보내는 명령(Read 등)은 막지 않는다.
- 호스트가 PCI Express로 읽는 위치에 정정할 수 없는 오류가 있으면 깨진 값을 정상으로 반환하지 않는다. poisoned TLP로 응답하고, 그 페이지도 막는다. CMB를 비운 뒤 쓰지 않은 위치이면 막힌 페이지라도 FFh를 반환한다.
- PRP List나 SGL을 가져오다 오류가 나면 그 명령을 Internal Error로 끝내고 페이지를 막는다. 막힌 페이지에 PRP List나 SGL을 둔 명령은 InvalidCmbUse로 중단한다.
- Submission Queue 항목을 가져오다 오류가 나면 어느 명령인지 알 수 없다. 페이지를 막고, I/O Submission Queue이면 그 큐에서 더 가져오지 않는다. Admin Submission Queue이면 CSTS.CFS를 1로 한다. 막힌 페이지라도 오류 없이 읽히는 Submission Queue 항목은 정상적으로 가져온다.

## 호스트가 지키는 전제

- 명령에 필요한 CMB 쓰기를 모두 보낸 뒤에 SQ Tail Doorbell을 쓴다. [4.7]
- SQ Tail Doorbell에 쓰는 Memory Write Request에는 Relaxed Ordering 비트를 1로 하지 않는다. 앞선 CMB 쓰기가 먼저 끝나게 하기 위해서다. [4.7] 컨트롤러는 Doorbell 쓰기를 앞서 도착한 CMB 쓰기보다 먼저 처리하지 않는다. `[결정]`

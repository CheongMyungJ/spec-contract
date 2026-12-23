<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# NVME-FEB 기능 0Dh 이후의 Set Features

Host Memory Buffer부터 Namespace Write Protection Config까지의 기능별 설정, 거부 조건, 리셋 값을 정합니다 (5.21.1.13~5.21.1.29).

상태: active · 요구사항 92개 · 계약이 있는 요구사항 91개

## 요구사항

### NVME-FEB-001 사용 중인 Host Memory Buffer의 쓰기 금지

**While** Host Memory Buffer가 켜져 있는 동안, 호스트는 Host Memory Descriptor List와 그 목록이 설명하는 메모리 영역에 쓰지 않아야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 두 영역은 컨트롤러가 독점해서 쓰는 메모리이므로 호스트가 바꾸면 컨트롤러의 내부 상태가 깨진다
- **검증:** 시험: 켜기 명령의 완료부터 끄기 명령의 완료까지 두 영역을 쓰기 감시해도 호스트의 쓰기가 한 번도 잡히지 않는다
- **출처:** S5.21.1.13-01, S8.9-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(FEAT.HMB_EHM)` | `Host.WritesHmb == 'None'` | 증명됨 |

### NVME-FEB-002 이미 켜진 Host Memory Buffer를 다시 켜는 요청

**While** Host Memory Buffer가 켜져 있는 동안, **If** `SF.EHM`이 1인 Host Memory Buffer 설정 명령을 받으면, 컨트롤러는 명령을 `SequenceError` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 사용 중인 버퍼를 끄지 않고 다른 버퍼로 바꾸면 이전 버퍼의 데이터를 잃는다
- **검증:** 시험: 켜기 명령을 연달아 두 번 보내면 두 번째가 0h/0Ch로 끝나고 Get Features로 읽은 버퍼의 크기와 목록 주소가 첫 명령의 값과 같다
- **출처:** S5.21.1.13-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SetF and cmd.FID == 'HMB' and SF.EHM and pre(FEAT.HMB_EHM)` | `cqe.status`로 `SequenceError` 보고 | 조건부 증명 |

### NVME-FEB-003 꺼져 있는 Host Memory Buffer를 끄는 요청

**While** Host Memory Buffer가 꺼져 있는 동안, **When** `SF.EHM`이 0인 Host Memory Buffer 설정 명령을 받으면, 컨트롤러는 상태를 바꾸지 않고 명령을 성공으로 완료해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 호스트가 현재 상태를 몰라도 안전하게 끌 수 있다
- **검증:** 시험: 리셋 직후에 보낸 끄기 명령과 끈 뒤에 다시 보낸 끄기 명령이 모두 0h/00h로 끝나고 EHM이 0으로 남는다
- **출처:** S5.21.1.13-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SetF and cmd.FID == 'HMB' and not SF.EHM and not pre(FEAT.HMB_EHM)` | `cqe.status`로 `Success` 보고 | 조건부 증명 |
| C2 | `SetF and cmd.FID == 'HMB' and not SF.EHM and not pre(FEAT.HMB_EHM)` | `not FEAT.HMB_EHM` | 증명됨 |

### NVME-FEB-004 꺼진 Host Memory Buffer의 접근 금지

**While** Host Memory Buffer가 꺼져 있는 동안, 컨트롤러는 Host Memory Buffer의 데이터를 읽거나 쓰지 않아야 한다

- **분류:** 안전 · 필수 · EARS 상태
- **근거:** 끄기가 완료되면 호스트가 그 메모리를 다른 용도로 다시 쓰므로 컨트롤러의 접근은 호스트 데이터를 손상시킨다
- **검증:** 시험: 끄기 명령의 완료 뒤 버퍼 영역을 IOMMU로 막고 I/O 부하를 10분 동안 주어도 그 영역을 향한 컨트롤러의 접근이 0건이다
- **출처:** S5.21.1.13-04, S5.21.1.13-08

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not pre(FEAT.HMB_EHM)` | `not HMB.CtrlAccess` | 증명됨 |

### NVME-FEB-005 끄기 완료 전의 데이터 회수

**When** Host Memory Buffer를 끄는 명령을 성공으로 완료하면, 컨트롤러는 완료를 게시하기 전에 필요한 데이터를 버퍼에서 모두 가져와 두는 것이 권고된다

- **분류:** 신뢰성 · 권고 · EARS 이벤트
- **근거:** 완료 뒤에는 버퍼에 접근할 수 없으므로 버퍼에만 있던 데이터를 잃는다
- **검증:** 시험: 쓰기 부하 중에 버퍼를 끄고 호스트가 영역을 FFh로 덮어쓴 뒤 전체 데이터를 읽어 비교하면 차이가 없다
- **출처:** S5.21.1.13-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SetFDone and cmd.FID == 'HMB' and not SF.EHM` | `HMB.OnlyCopy == 0` | 증명됨 |

### NVME-FEB-006 돌려주는 Host Memory Buffer의 동일성

**When** `SF.MR`과 `SF.EHM`이 1인 Host Memory Buffer 설정 명령을 제출하면, 호스트는 버퍼의 크기와 목록 주소와 목록 내용과 버퍼 내용을 버퍼가 꺼지기 전에 컨트롤러가 마지막으로 본 것과 똑같게 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** 컨트롤러는 Memory Return 비트를 보고 버퍼의 이전 내용을 그대로 이어서 쓴다
- **검증:** 시험: 절전에서 돌아온 드라이버가 보낸 CDW12~CDW15가 절전 전의 켜기 명령과 같고 목록과 버퍼의 해시가 끄기 직전과 같다
- **출처:** S5.21.1.13-06

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SetF and cmd.FID == 'HMB' and SF.EHM and SF.MR` | `SF.HSIZE == pre(FEAT.HMB_HSIZE) and SF.HMDLA == pre(FEAT.HMB_HMDLA) and SF.HMDLEC == pre(FEAT.HMB_HMDLEC) and SF.HMB_Unmodified` | 조건부 증명 |

### NVME-FEB-007 Host Memory Buffer 켜기

**When** `SF.EHM`이 1인 Host Memory Buffer 설정 명령을 성공으로 완료하면, 컨트롤러는 Host Memory Buffer를 켜고 명령이 지정한 크기와 항목 수를 보관해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** Get Features가 이 값을 호스트에 돌려준다
- **검증:** 시험: 켜기 명령 직후 Get Features의 EHM이 1이고 HSIZE와 HMDLEC가 지정한 값과 같다
- **출처:** S5.21.1.13-07

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SetFDone and cmd.FID == 'HMB' and SF.EHM` | `FEAT.HMB_EHM and FEAT.HMB_HSIZE == SF.HSIZE and FEAT.HMB_HMDLEC == SF.HMDLEC` | 증명됨 |

### NVME-FEB-008 켜진 Host Memory Buffer의 사용

**While** Host Memory Buffer가 켜져 있는 동안, 컨트롤러는 Host Memory Buffer의 데이터를 읽거나 쓸 수 있다

- **분류:** 기능 · 허용 · EARS 상태
- **근거:** 버퍼의 용도와 사용 시점은 공급사 고유이다
- **검증:** 검사: 시험 계획이 켜진 버퍼에 대한 컨트롤러의 접근을 불합격으로 처리하지 않음을 확인한다
- **출처:** S5.21.1.13-07

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(FEAT.HMB_EHM)` | `HMB.CtrlAccess` 허용 | 증명됨 |

### NVME-FEB-009 Host Memory Buffer 끄기

**When** `SF.EHM`이 0인 Host Memory Buffer 설정 명령을 성공으로 완료하면, 컨트롤러는 Host Memory Buffer를 꺼야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 호스트는 이 명령의 완료를 메모리를 다시 써도 된다는 확인으로 사용한다
- **검증:** 시험: 켜진 상태에서 끄기 명령이 완료된 직후 Get Features의 EHM이 0이다
- **출처:** S5.21.1.13-08

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SetFDone and cmd.FID == 'HMB' and not SF.EHM` | `not FEAT.HMB_EHM` | 증명됨 |

### NVME-FEB-010 끄기 명령의 나머지 필드 무시

**When** `SF.EHM`이 0인 Host Memory Buffer 설정 명령을 처리하면, 컨트롤러는 CDW12~CDW15의 값을 무시하고 보관 중인 크기와 목록 주소와 항목 수를 그대로 두어야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 호스트가 끄기 명령에서 이 필드들을 채우지 않아도 되게 한다
- **검증:** 시험: CDW12~CDW15를 모두 FFFFFFFFh로 채운 끄기 명령이 성공하고 이전에 준 버퍼를 MR 1로 돌려주는 명령도 성공한다
- **출처:** S5.21.1.13-09

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SetF and cmd.FID == 'HMB' and not SF.EHM` | `stable(FEAT.HMB_HSIZE) and stable(FEAT.HMB_HMDLA) and stable(FEAT.HMB_HMDLEC)` | 조건부 증명 |

### NVME-FEB-011 Host Memory Descriptor List 주소의 정렬

**When** `SF.EHM`이 1인 Host Memory Buffer 설정 명령을 제출하면, 호스트는 `SF.HMDLA`를 16의 배수로 지정해야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** 목록의 항목 하나가 16바이트이며 주소의 비트 3:0은 0으로 정해져 있다
- **검증:** 시험: 드라이버가 보낸 모든 켜기 명령에서 CDW13의 비트 3:0이 0h이다
- **출처:** S5.21.1.13-10

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SetF and cmd.FID == 'HMB' and SF.EHM` | `SF.HMDLA % 16 == 0` | 조건부 증명 |

### NVME-FEB-012 목록 주소 하위 비트의 처리

**When** `SF.EHM`이 1인 Host Memory Buffer 설정 명령을 성공으로 완료하면, 컨트롤러는 목록 주소의 비트 3:0을 0으로 보고 동작해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 검사하지 않고 받아들인 주소라도 목록의 시작 위치가 한 가지로 정해진다
- **검증:** 시험: 비트 3:0이 Fh인 주소로 켜기 명령이 성공한 경우 Get Features가 돌려준 목록 주소의 비트 3:0이 0h이고 목록을 그 주소에서 읽는다
- **출처:** S5.21.1.13-11

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SetFDone and cmd.FID == 'HMB' and SF.EHM` | `FEAT.HMB_HMDLA == SF.HMDLA - SF.HMDLA % 16` | 조건부 증명 |

### NVME-FEB-013 목록 주소 정렬 검사의 생략

**While** Host Memory Buffer가 꺼져 있는 동안, **If** 목록 주소의 비트 3:0이 0이 아닌 켜기 명령을 받으면, 컨트롤러는 명령을 성공으로 완료할 수 있다

- **분류:** 기능 · 허용 · EARS 복합
- **근거:** 컨트롤러에는 이 비트들을 검사할 의무가 없다
- **검증:** 검사: 시험 계획이 정렬되지 않은 주소의 성공 완료를 불합격으로 처리하지 않음을 확인한다
- **출처:** S5.21.1.13-12

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SetF and cmd.FID == 'HMB' and SF.EHM and not pre(FEAT.HMB_EHM) and SF.HMDLA % 16 != 0` | `Done` 허용 | 증명됨 |

### NVME-FEB-014 Host Memory Buffer 항목의 크기 단위

**When** `SF.EHM`이 1인 Host Memory Buffer 설정 명령을 제출하면, 호스트는 목록의 각 항목이 설명하는 영역의 크기를 메모리 페이지의 배수로 하고 그 페이지 수를 `SF.HMB_BSIZE`에 적어야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** BSIZE의 단위는 바이트가 아니라 CC.MPS가 정한 메모리 페이지이다
- **검증:** 시험: 메모리 페이지가 8KiB일 때 1MiB 영역 하나를 설명하는 항목의 BSIZE가 128이다
- **출처:** S5.21.1.13-13

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SetF and cmd.FID == 'HMB' and SF.EHM` | `SF.HMB_EntryBytes == SF.HMB_BSIZE * pow2(12 + CC.MPS)` | 조건부 증명 |

### NVME-FEB-015 Host Memory Buffer 항목의 주소 정렬

**When** `SF.EHM`이 1인 Host Memory Buffer 설정 명령을 제출하면, 호스트는 목록의 각 항목의 주소 `SF.HMB_BADD`를 메모리 페이지 크기의 배수로 지정해야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 컨트롤러는 버퍼를 메모리 페이지 단위로 다룬다
- **검증:** 시험: 메모리 페이지가 4KiB이면 모든 BADD의 비트 11:0이 0이고 8KiB이면 비트 12:0이 0이다
- **출처:** S5.21.1.13-14, S5.21.1.13-13

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SetF and cmd.FID == 'HMB' and SF.EHM` | `SF.HMB_BADD % pow2(12 + CC.MPS) == 0` | 조건부 증명 |

### NVME-FEB-016 돌려주는 목록 주소의 정렬

**When** Host Memory Buffer 기능의 현재 값을 요청한 Get Features를 성공으로 완료하면, 컨트롤러는 보관 중인 목록 주소를 하위 4비트가 0인 값으로 돌려주어야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 목록 주소는 16바이트로 정렬되어 있다
- **검증:** 시험: Get Features가 돌려준 자료 구조의 바이트 4의 비트 3:0이 0h이고 나머지 비트가 켜기 명령에 준 주소와 같다
- **출처:** S5.21.1.13-15, S5.21.1.13-16

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `GetFDone and cmd.FID == 'HMB' and cmd.SEL == 'Current'` | `GF.HMDLA % 16 == 0 and GF.HMDLA == pre(FEAT.HMB_HMDLA)` | 조건부 증명 |

### NVME-FEB-017 리셋에 따른 Host Memory Buffer 끄기

**When** Controller Level Reset이 일어나면, 컨트롤러는 Host Memory Buffer를 꺼야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 이 기능의 설정은 저장되지 않으므로 호스트가 리셋 뒤에 메모리를 다시 주어야 한다
- **검증:** 시험: 버퍼를 켠 상태에서 Controller Reset을 거친 뒤 읽은 EHM이 0이고 버퍼 영역을 향한 컨트롤러의 접근이 없다
- **출처:** X5.21.1.13-A, S5.21.1-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AnyReset` | `not FEAT.HMB_EHM` | 증명됨 |

### NVME-FEB-018 호스트가 지정한 시각의 적용

**When** Timestamp 기능의 Set Features를 성공으로 완료하면, 컨트롤러는 시각의 시작 값을 `SF.Timestamp`로 바꾸고 Timestamp Origin을 001b로 바꾸어야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** Origin은 시각이 호스트의 값에서 시작했는지 리셋에서 시작했는지 구분한다
- **검증:** 시험: 현재 시각을 설정한 직후에 읽은 값이 설정한 값보다 작지 않고 바이트 6의 비트 3:1이 001b이다
- **출처:** X5.21.1.14-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SetFDone and cmd.FID == 'Timestamp'` | `FEAT.Timestamp_Base == SF.Timestamp and FEAT.Timestamp_Origin == 'HostSet'` | 증명됨 |

### NVME-FEB-019 경과 시간을 더한 시각의 보고

**If** 시작 값과 컨트롤러가 센 시간의 합이 2의 48제곱보다 작으면, 컨트롤러는 Timestamp 기능의 현재 값을 요청한 Get Features에 그 합을 돌려주어야 한다

- **분류:** 데이터 · 필수 · EARS 이상 상황
- **근거:** 호스트는 이 값으로 컨트롤러 로그의 시각을 해석한다
- **검증:** 시험: 시각을 설정하고 60초 뒤에 읽은 값에서 설정한 값을 뺀 차이가 60000에서 측정 오차 100 이내이고 Synch가 0이다
- **출처:** X5.21.1.14-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `GetFDone and cmd.FID == 'Timestamp' and cmd.SEL == 'Current' and pre(FEAT.Timestamp_Base) + TS.Counted < ms(281474976710656)` | `GF.Timestamp == pre(FEAT.Timestamp_Base) + TS.Counted` | 증명됨 |

### NVME-FEB-020 시간을 세지 않은 구간의 표시

**If** 시각이 초기화된 뒤 컨트롤러가 시간을 세지 않은 구간이 있으면, 컨트롤러는 Timestamp 기능의 현재 값을 요청한 Get Features에 Synch 비트를 1로 돌려주어야 한다

- **분류:** 데이터 · 필수 · EARS 이상 상황
- **근거:** 호스트가 보고된 시각이 실제보다 늦을 수 있음을 알아야 한다
- **검증:** 시험: 비동작 전력 상태에서 시간을 세지 않는 장치를 그 상태에 10초 두었다가 읽으면 바이트 6의 비트 0이 1이다
- **출처:** S5.21.1.14-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `GetFDone and cmd.FID == 'Timestamp' and cmd.SEL == 'Current' and TS.CountStopped` | `GF.Synch` | 증명됨 |

### NVME-FEB-021 리셋을 넘어 유지한 시각의 출처 보존

**If** 컨트롤러가 Controller Level Reset 동안 시각을 계속 유지하면, 컨트롤러는 Timestamp Origin을 리셋 전의 값으로 보존해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 시각이 여전히 호스트의 값에서 이어지는지 호스트가 알 수 있어야 한다
- **검증:** 시험: 시각을 설정한 장치에서 네 종류의 Controller Level Reset을 각각 일으킨 뒤 시각이 이어진 경우마다 Origin이 001b이다
- **출처:** S5.21.1.14-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AnyReset and TS.KeptOverReset` | `stable(FEAT.Timestamp_Origin)` | 증명됨 |

### NVME-FEB-022 유지하지 않은 시각의 리셋 값

**Where** Timestamp 기능의 값을 저장할 수 없는 경우, **If** 컨트롤러가 Controller Level Reset 동안 시각을 유지하지 않으면, 컨트롤러는 시각의 시작 값을 0h로 바꾸고 Timestamp Origin을 000b로 바꾸어야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 호스트가 시각을 다시 설정해야 함을 알 수 있다. 저장할 수 있는 기능이면 저장 값에서 다시 시작한다
- **검증:** 시험: 전원 주기 뒤에 읽은 값이 리셋 뒤 지난 밀리초와 같고 바이트 6의 비트 3:1이 000b이다
- **출처:** X5.21.1.14-C

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AnyReset and not TS.KeptOverReset` | `FCAP.Timestamp_Saveable or (FEAT.Timestamp_Base == 0 and FEAT.Timestamp_Origin == 'ClearedByReset')` | 증명됨 |

### NVME-FEB-023 시각의 보안 용도 사용 금지

호스트는 Timestamp 값을 보안 기능의 판단 근거로 쓰지 않는 것이 권고된다

- **분류:** 보안 · 권고 · EARS 상시
- **근거:** 시각은 리셋이나 호스트의 설정으로 언제든 되돌아가거나 바뀔 수 있어 재전송 방지나 만료 검사에 쓸 수 없다
- **검증:** 검사: 호스트 소프트웨어의 인증서 검증과 재전송 방지와 접근 만료 검사 코드에 Timestamp 기능의 값을 읽는 경로가 없다
- **출처:** S5.21.1.14-03

**계약 없음 (증명 대상 아님):** 값을 어떤 용도로 쓰는지는 호스트 소프트웨어의 설계이며 컨트롤러와 주고받는 신호에 나타나지 않는다

### NVME-FEB-024 시각의 48비트 넘침 처리

**If** 시작 값과 컨트롤러가 센 시간의 합이 2의 48제곱 이상이면, 컨트롤러는 Timestamp 기능의 현재 값을 요청한 Get Features에 그 합을 2의 48제곱으로 나눈 나머지를 돌려주는 것이 권고된다

- **분류:** 데이터 · 권고 · EARS 이상 상황
- **근거:** 필드가 48비트이므로 넘친 값의 표현을 한 가지로 정한다
- **검증:** 시험: FFFFFFFFFF00h를 설정하고 1초 뒤에 읽은 값이 744에서 측정 오차 100 이내이다
- **출처:** S5.21.1.14-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `GetFDone and cmd.FID == 'Timestamp' and cmd.SEL == 'Current' and pre(FEAT.Timestamp_Base) + TS.Counted >= ms(281474976710656)` | `GF.Timestamp == pre(FEAT.Timestamp_Base) + TS.Counted - ms(281474976710656)` | 증명됨 |

### NVME-FEB-052 보관하는 목록 주소의 정렬

컨트롤러는 보관하는 Host Memory Descriptor List 주소의 비트 3:0을 항상 0h로 유지해야 한다

- **분류:** 데이터 · 필수 · EARS 상시
- **근거:** Get Features와 버퍼를 돌려주는 명령이 이 주소를 그대로 비교하거나 보고한다
- **검증:** 시험: 리셋 직후와 켜기 뒤와 끄기 뒤에 각각 Get Features로 읽은 목록 주소의 비트 3:0이 0h이다
- **출처:** S5.21.1.13-11, S5.21.1.13-16

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `FEAT.HMB_HMDLA % 16 == 0` | 조건부 증명 |

### NVME-FEB-025 첫째 열 관리 온도의 끄기

**While** `FEAT.HCTM_TMT1`이 0인 동안, 컨트롤러는 성능 영향을 줄이면서 온도를 낮추는 동작을 이 기능 때문에 하지 않아야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 0은 이 단계의 열 관리를 끄는 값이다. 하고 있던 동작도 값이 0이 되면 멈춘다
- **검증:** 시험: TMT1 0과 TMT2 360을 설정하고 종합 온도를 340~359K로 유지한 10분 동안 SMART 로그의 TMT1 전환 횟수가 늘지 않는다
- **출처:** S5.21.1.16-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(FEAT.HCTM_TMT1) == 0` | `HCTM.Action != 'Light'` | 증명됨 |

### NVME-FEB-026 둘째 열 관리 온도의 끄기

**While** `FEAT.HCTM_TMT2`가 0인 동안, 컨트롤러는 성능 영향과 관계없이 온도를 낮추는 동작을 이 기능 때문에 하지 않아야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 0은 이 단계의 열 관리를 끄는 값이다. 하고 있던 동작도 값이 0이 되면 멈춘다
- **검증:** 시험: TMT1 330과 TMT2 0을 설정하고 종합 온도를 MXTMT까지 올려도 SMART 로그의 TMT2 전환 횟수가 늘지 않는다
- **출처:** S5.21.1.16-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(FEAT.HCTM_TMT2) == 0` | `HCTM.Action != 'Heavy'` | 증명됨 |

### NVME-FEB-027 범위를 벗어난 첫째 열 관리 온도의 거부

**If** 0이 아닌 `SF.TMT1`이 `IDC.MNTMT`보다 작거나 보고된 `IDC.MXTMT`보다 큰 열 관리 설정 명령을 받으면, 컨트롤러는 명령을 `InvalidField` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 컨트롤러가 제어할 수 없는 온도에서는 열 관리가 동작하지 않는다
- **검증:** 시험: MNTMT보다 1 작은 값과 MXTMT보다 1 큰 값의 TMT1이 각각 0h/02h로 끝나고 MNTMT와 같은 값은 성공한다
- **출처:** S5.21.1.16-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SetF and cmd.FID == 'HCTM' and SF.TMT1 != 0 and (SF.TMT1 < IDC.MNTMT or (IDC.MXTMT != 0 and SF.TMT1 > IDC.MXTMT))` | `cqe.status`로 `InvalidField` 보고 | 조건부 증명 |

### NVME-FEB-028 범위를 벗어난 둘째 열 관리 온도의 거부

**If** 0이 아닌 `SF.TMT2`가 `IDC.MNTMT`보다 작거나 보고된 `IDC.MXTMT`보다 큰 열 관리 설정 명령을 받으면, 컨트롤러는 명령을 `InvalidField` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 컨트롤러가 제어할 수 없는 온도에서는 열 관리가 동작하지 않는다
- **검증:** 시험: MNTMT보다 1 작은 값과 MXTMT보다 1 큰 값의 TMT2가 각각 0h/02h로 끝나고 MXTMT와 같은 값은 성공한다
- **출처:** S5.21.1.16-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SetF and cmd.FID == 'HCTM' and SF.TMT2 != 0 and (SF.TMT2 < IDC.MNTMT or (IDC.MXTMT != 0 and SF.TMT2 > IDC.MXTMT))` | `cqe.status`로 `InvalidField` 보고 | 조건부 증명 |

### NVME-FEB-029 두 열 관리 온도의 순서

**If** `SF.TMT2`가 0이 아니고 `SF.TMT1`이 `SF.TMT2` 이상인 열 관리 설정 명령을 받으면, 컨트롤러는 명령을 `InvalidField` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 가벼운 열 관리가 강한 열 관리보다 낮은 온도에서 먼저 시작해야 한다. 두 원문은 같은 조건을 TMT1과 TMT2 쪽에서 각각 설명한다
- **검증:** 시험: TMT1과 TMT2가 같은 명령과 TMT1이 1 더 큰 명령이 0h/02h로 끝나고 TMT1이 1 더 작은 명령은 성공한다
- **출처:** S5.21.1.16-03, S5.21.1.16-06

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SetF and cmd.FID == 'HCTM' and SF.TMT2 != 0 and SF.TMT1 >= SF.TMT2` | `cqe.status`로 `InvalidField` 보고 | 조건부 증명 |

### NVME-FEB-030 허용 모드가 꺼졌을 때의 백그라운드 전력

**While** 비동작 전력 상태에 있고 `FEAT.NOPSC_NOPPME`가 0인 동안, **When** 컨트롤러가 스스로 시작한 백그라운드 동작을 수행하면, 컨트롤러는 소비 전력을 현재 비동작 전력 상태의 최대 전력 이하로 유지해야 한다

- **분류:** 성능 · 필수 · EARS 복합
- **근거:** 호스트는 절전 중의 전력 예산을 이 한도에 맞춘다
- **검증:** 시험: NOPPME 0으로 비동작 상태에 1시간 두고 잰 전력이 그 상태의 MP를 한 번도 넘지 않는다
- **출처:** S5.21.1.17-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(PWR.NonOp) and not pre(FEAT.NOPSC_NOPPME) and PWR.Serving == 'Background'` | `PWR.Consumed <= PWR.CurMaxPower` | 조건부 증명 |

### NVME-FEB-031 허용 모드에서의 일시적인 전력 초과

**While** 최대 전력이 가장 최근의 동작 전력 상태보다 작은 비동작 전력 상태에 있고 `FEAT.NOPSC_NOPPME`가 1인 동안, **When** 컨트롤러가 스스로 시작한 백그라운드 동작을 수행하면, 컨트롤러는 현재 비동작 전력 상태의 최대 전력을 일시적으로 넘을 수 있다

- **분류:** 성능 · 허용 · EARS 복합
- **근거:** 밀린 백그라운드 작업을 절전 중에 처리하면 돌아온 뒤의 성능이 유지된다. 상한은 가장 최근의 동작 상태의 최대 전력이며 8.4.1절의 요구사항이 다룬다
- **검증:** 검사: 시험 계획이 NOPPME가 1일 때 비동작 상태의 MP를 넘고 최근 동작 상태의 MP 이하인 전력을 불합격으로 처리하지 않음을 확인한다
- **출처:** X5.21.1.17-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(PWR.NonOp) and pre(FEAT.NOPSC_NOPPME) and PWR.Serving == 'Background' and PWR.CurMaxPower < PWR.LastOpMaxPower` | `PWR.Consumed > PWR.CurMaxPower` 허용 | 증명됨 |

### NVME-FEB-032 허용 모드가 꺼졌을 때의 냉각 중단

**While** 비동작 전력 상태에 있고 `FEAT.NOPSC_NOPPME`가 0인 동안, 컨트롤러는 냉각 팬처럼 전력이 필요한 열 관리 수단을 끌 수 있다

- **분류:** 기능 · 허용 · EARS 상태
- **근거:** 비동작 상태의 전력 한도 안에서는 냉각에 쓸 전력이 남지 않을 수 있다
- **검증:** 검사: 시험 계획이 이 상태에서 냉각 수단이 멈춘 장치를 불합격으로 처리하지 않음을 확인한다
- **출처:** S5.21.1.17-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(PWR.NonOp) and not pre(FEAT.NOPSC_NOPPME)` | `not Therm.ActiveCooling` 허용 | 증명됨 |

### NVME-FEB-033 허용 모드가 꺼졌을 때의 재개 직후 성능

**Where** `FEAT.NOPSC_NOPPME`가 0인 경우, **While** 비동작 전력 상태에서 미룬 백그라운드 작업이 남아 있는 동안, **When** 컨트롤러가 동작 전력 상태에서 명령을 처리하면, 컨트롤러는 평소보다 낮은 성능을 낼 수 있다

- **분류:** 성능 · 허용 · EARS 복합
- **근거:** 미룬 작업을 돌아온 뒤에 처리하느라 자원을 나누어 쓴다
- **검증:** 검사: 성능 시험 절차가 비동작 상태에서 돌아온 뒤 미룬 작업이 끝날 때까지의 구간을 측정에서 뺀다
- **출처:** S5.21.1.17-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not pre(PWR.NonOp) and not pre(FEAT.NOPSC_NOPPME) and PWR.WorkDeferred and cmd.op != 'None'` | `PWR.SlowAfterResume` 허용 | 증명됨 |

### NVME-FEB-034 지원하지 않는 허용 모드 켜기의 거부

**Where** `IDC.CTRATT_NOPPM`이 0인 경우, **If** `SF.NOPPME`가 1인 Non-Operational Power State Config 설정 명령을 받으면, 컨트롤러는 명령을 `InvalidField` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 호스트가 절전 중에도 백그라운드 작업이 처리된다고 잘못 믿지 않게 한다
- **검증:** 시험: CTRATT 비트 1이 0인 장치에서 NOPPME 1의 설정이 0h/02h로 끝난다
- **출처:** S5.21.1.17-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not IDC.CTRATT_NOPPM and SetF and cmd.FID == 'NOPSC' and SF.NOPPME` | `cqe.status`로 `InvalidField` 보고 | 조건부 증명 |

### NVME-FEB-035 예측 가능 지연 모드를 켠 직후의 구간

**When** Predictable Latency Enable이 1인 Predictable Latency Mode Config 설정 명령을 성공으로 완료하면, 컨트롤러는 명령이 지정한 NVM Set의 예측 가능 지연 모드를 켜고 그 NVM Set을 Non-Deterministic Window에 두어야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 호스트는 켠 직후의 구간을 알아야 Deterministic Window로 옮길 시점을 정한다
- **검증:** 시험: 모드를 켠 직후 기능 14h의 Get Features가 돌려준 Window Select가 010b이다
- **출처:** S5.21.1.19-01, X5.21.1.19-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SetFDone and cmd.FID == 'PLMConfig' and cmd.NVMSETID == PLM.SetObserved and SF.PLM_Enable` | `FEAT.PLMConfig_Enable and FEAT.PLMWindow_Window == 'NDWIN'` | 증명됨 |

### NVME-FEB-036 예측 가능 지연 모드 끄기

**When** Predictable Latency Enable이 0인 Predictable Latency Mode Config 설정 명령을 성공으로 완료하면, 컨트롤러는 명령이 지정한 NVM Set의 예측 가능 지연 모드를 끄고 그 NVM Set을 어느 구간에도 두지 않아야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 모드를 끄면 그 NVM Set에 구간의 구분이 없어진다
- **검증:** 시험: 모드를 끈 직후 기능 13h의 Get Features가 돌려준 비트 0이 0이고 기능 14h의 Get Features가 0h/02h로 끝난다
- **출처:** X5.21.1.19-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SetFDone and cmd.FID == 'PLMConfig' and cmd.NVMSETID == PLM.SetObserved and not SF.PLM_Enable` | `not FEAT.PLMConfig_Enable and FEAT.PLMWindow_Window == 'None'` | 증명됨 |

### NVME-FEB-037 켜 둔 예측 가능 지연 사건의 기록

**While** 대상 NVM Set의 항목이 집계 로그에 남아 있지 않은 동안, **When** 대상 NVM Set에서 Enable Event 비트가 1인 사건이 일어나면, 컨트롤러는 Predictable Latency Event Aggregate 로그에 그 NVM Set의 항목을 추가해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 호스트는 이 로그로 어느 NVM Set을 살펴야 하는지 안다
- **검증:** 시험: 비트 0만 1로 두고 DTWIN에서 남은 읽기 수가 임계값 아래로 내려가게 하면 로그 0Bh에 그 NVM Set 번호가 나타난다
- **출처:** S5.21.1.19-02, S5.21.1.19-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `PlmEventOn and not PLM.EntryPending` | `PLM.AddsEntry` | 증명됨 |

### NVME-FEB-038 꺼 둔 예측 가능 지연 사건의 기록 금지

**When** 대상 NVM Set에서 Enable Event 비트가 0인 사건이 일어나면, 컨트롤러는 Predictable Latency Event Aggregate 로그에 항목을 추가하지 않아야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 호스트가 관심 없는 사건 때문에 로그를 읽지 않게 한다
- **검증:** 시험: Enable Event를 0h로 두고 DTWIN의 한도를 넘겨 NDWIN으로 스스로 옮기게 해도 로그 0Bh의 항목 수가 0이다
- **출처:** S5.21.1.19-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `PLM.Event != 'None' and not PlmEventOn` | `not PLM.AddsEntry` | 증명됨 |

### NVME-FEB-039 모드가 꺼진 NVM Set의 구간 설정 거부

**While** 대상 NVM Set의 예측 가능 지연 모드가 꺼져 있는 동안, **If** 그 NVM Set을 지정한 Predictable Latency Mode Window의 Set Features를 받으면, 컨트롤러는 명령을 `InvalidField` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 모드가 꺼진 NVM Set에는 고를 구간이 없다
- **검증:** 시험: 모드를 켜지 않은 NVM Set에 Window Select 001b와 010b를 설정하면 모두 0h/02h로 끝난다
- **출처:** S5.21.1.20-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SetF and cmd.FID == 'PLMWindow' and cmd.NVMSETID == PLM.SetObserved and not pre(FEAT.PLMConfig_Enable)` | `cqe.status`로 `InvalidField` 보고 | 조건부 증명 |

### NVME-FEB-040 모드가 꺼진 NVM Set의 구간 읽기 거부

**While** 대상 NVM Set의 예측 가능 지연 모드가 꺼져 있는 동안, **If** 그 NVM Set을 지정한 Predictable Latency Mode Window의 Get Features를 받으면, 컨트롤러는 명령을 `InvalidField` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 돌려줄 구간이 없으므로 어떤 값도 호스트를 오해하게 한다
- **검증:** 시험: 모드를 켜지 않은 NVM Set을 지정한 기능 14h의 Get Features가 0h/02h로 끝난다
- **출처:** S5.21.1.20-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `GetF and cmd.FID == 'PLMWindow' and cmd.NVMSETID == PLM.SetObserved and not pre(FEAT.PLMConfig_Enable)` | `cqe.status`로 `InvalidField` 보고 | 조건부 증명 |

### NVME-FEB-041 선택한 구간으로의 전환

**When** Predictable Latency Mode Window의 Set Features를 성공으로 완료하면, 컨트롤러는 명령이 지정한 NVM Set을 `SF.PLM_Window`가 고른 구간에 두어야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 완료는 구간 전환이 끝났음을 뜻하므로 호스트는 완료를 확인하고 지연에 민감한 읽기를 시작한다
- **검증:** 시험: NDWIN에서 DTWIN 전환 명령이 완료된 직후 기능 14h의 Get Features가 돌려준 값이 001b이다
- **출처:** X5.21.1.20-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SetFDone and cmd.FID == 'PLMWindow' and cmd.NVMSETID == PLM.SetObserved` | `FEAT.PLMWindow_Window == SF.PLM_Window` | 증명됨 |

### NVME-FEB-042 LBA 상태 정보 로그의 읽기 간격

**While** RAE를 0으로 두고 마지막으로 다시 읽은 LBA Status Generation Counter가 RAE를 1로 두고 처음 읽은 값과 다르지 않은 동안, **When** Retain Asynchronous Event 비트가 0인 Get Log Page로 LBA Status Information 로그를 읽으면, 호스트는 같은 방식으로 마지막에 읽은 뒤 `LSI.LSIPI`가 정한 시간(100ms 단위) 이상 지난 뒤에 읽는 것이 권고된다

- **분류:** 성능 · 권고 · EARS 복합
- **근거:** 로그를 읽을 때마다 컨트롤러가 보고 간격을 다시 시작하므로 너무 자주 읽으면 새 정보가 모이지 않는다
- **검증:** 시험: LSIPI가 50인 장치에서 드라이버의 RAE 0인 로그 0Eh 읽기 사이의 간격이 모두 5초 이상이다
- **출처:** S5.21.1.21-01, S5.21.1.21-06, S8.22-08

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'GetLogPage' and cmd.LID == 'LbaStatus' and not cmd.RAE and not Host.LsiNewer` | `T.SinceLsiRead >= ms(100 * LSI.LSIPI)` | 조건부 증명 |

### NVME-FEB-043 LBA 상태 정보 이벤트의 보고 간격

**Where** Tracked LBA가 합계 임계값을 넘지 않고 부품 고장도 없는 경우, **While** LBA Status Information 통지가 켜져 있고 보고 간격이 시작된 뒤 `FEAT.LbaStatusInfo_LSIRI`가 정한 시간(100ms 단위)이 지나지 않은 동안, 컨트롤러는 LBA Status Information Alert 이벤트를 보내지 않아야 한다

- **분류:** 성능 · 필수 · EARS 복합
- **근거:** 이벤트가 몰려 호스트가 로그 처리에 매달리지 않게 한다
- **검증:** 시험: LSIRI를 100으로 설정하고 로그를 읽은 뒤 Tracked LBA를 하나씩 늘리면 알림 05h가 10초 이상 지난 뒤에 관찰된다
- **출처:** S5.21.1.21-02, S5.21.1.21-07

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `pre(FEAT.AsyncEventCfg_LbaStatusAlert) and T.LsiReport < ms(100 * pre(FEAT.LbaStatusInfo_LSIRI)) and not (LSI.Tracked > 0 and LSI.OverThreshold) and not LSI.ComponentFailed` | `AE.Reports != 'LbaStatusAlert'` | 조건부 증명 |

### NVME-FEB-044 LBA 상태 정보 보고 간격의 하한

**When** LBA Status Information 기능을 설정하면, 호스트는 `SF.LSIRI`를 `LSI.LSIPI` 이상으로 지정하는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 이벤트
- **근거:** 로그를 다시 읽을 수 있는 간격보다 자주 알림을 받아도 처리할 수 없다
- **검증:** 시험: 드라이버가 보낸 CDW11의 비트 15:00이 컨트롤러가 보고한 LSIPI 이상이다
- **출처:** S5.21.1.21-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SetF and cmd.FID == 'LbaStatusInfo'` | `SF.LSIRI >= LSI.LSIPI` | 조건부 증명 |

### NVME-FEB-045 지원하지 않는 보고 간격의 조정

**When** LBA Status Information 기능의 Set Features를 성공으로 완료하면, 컨트롤러는 지원하는 간격 가운데 `SF.LSIRI`에 가장 가까운 값을 현재 값으로 정하고 DW0의 LSIRI 필드로 돌려주어야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 호스트가 실제로 적용된 간격을 알아야 한다. 지원하는 값이면 요청한 값이 그대로 가장 가까운 값이다
- **검증:** 시험: 지원하는 간격이 10의 배수인 장치에 LSIRI 23을 설정하면 DW0의 비트 15:00이 20이고 Get Features로 읽은 값도 20이다
- **출처:** S5.21.1.21-04, X5.21.1.21-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SetFDone and cmd.FID == 'LbaStatusInfo'` | `GF.LSIRI == FEAT.LbaStatusInfo_LSIRI and LSI.AppliedSupported` | 조건부 증명 |
| C2 | `SetFDone and cmd.FID == 'LbaStatusInfo' and LSI.AnySupported >= SF.LSIRI` | `GF.LSIRI <= LSI.AnySupported and SF.LSIRI - GF.LSIRI <= LSI.AnySupported - SF.LSIRI` | 조건부 증명 |
| C3 | `SetFDone and cmd.FID == 'LbaStatusInfo' and LSI.AnySupported < SF.LSIRI` | `GF.LSIRI >= LSI.AnySupported and GF.LSIRI - SF.LSIRI <= SF.LSIRI - LSI.AnySupported` | 조건부 증명 |

### NVME-FEB-046 LBA 상태 정보 이벤트의 발생 조건

**If** `LsiReportable`이 거짓이면, 컨트롤러는 LBA Status Information Alert 이벤트를 보내지 않아야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 새 정보가 없는 알림은 호스트의 처리 시간을 낭비한다
- **검증:** 시험: Tracked LBA가 없는 상태와 간격만 지나고 세대 카운터가 그대로인 상태에서 각각 LSIRI의 3배를 기다려도 알림 05h가 관찰되지 않는다
- **출처:** S5.21.1.21-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not LsiReportable` | `AE.Reports != 'LbaStatusAlert'` | 조건부 증명 |

### NVME-FEB-047 LBA 상태 정보 보고 간격의 기본값

**Where** LBA Status Information 기능의 값을 저장할 수 없는 경우, **When** Controller Level Reset이 일어나면, 컨트롤러는 `FEAT.LbaStatusInfo_LSIRI`를 `LSI.LSIPI`와 같은 값으로 되돌려야 한다

- **분류:** 데이터 · 필수 · EARS 복합
- **근거:** 보고 간격의 기본값은 읽기 간격과 같다
- **검증:** 시험: LSIRI를 LSIPI의 두 배로 설정하고 리셋한 뒤 읽으면 두 필드의 값이 같다
- **출처:** X5.21.1.21-A, S5.21.1-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AnyReset` | `FCAP.LbaStatusInfo_Saveable or FEAT.LbaStatusInfo_LSIRI == LSI.LSIPI` | 조건부 증명 |

### NVME-FEB-048 현재 보고 간격의 읽기

**When** LBA Status Information 기능의 현재 값을 요청한 Get Features를 성공으로 완료하면, 컨트롤러는 DW0의 LSIRI 필드에 현재 보고 간격을 돌려주어야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 호스트가 다음 이벤트까지의 최소 시간을 알 수 있다
- **검증:** 시험: 설정 명령의 DW0과 바로 뒤의 Get Features의 DW0이 같다
- **출처:** X5.21.1.21-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `GetFDone and cmd.FID == 'LbaStatusInfo' and cmd.SEL == 'Current'` | `GF.LSIRI == pre(FEAT.LbaStatusInfo_LSIRI)` | 조건부 증명 |

### NVME-FEB-090 LBA 상태 정보 로그 읽기 간격의 보고

**When** LBA Status Information 기능의 Set Features나 현재 값을 요청한 Get Features를 성공으로 완료하면, 컨트롤러는 DW0의 LSIPI 필드에 `LSI.LSIPI`를 돌려주어야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 호스트가 바꿀 수 없는 값이며 이 필드가 호스트가 읽기 간격의 하한을 알 수 있는 곳이다
- **검증:** 시험: LSIPI가 50인 장치에서 LSIRI를 100으로 설정한 명령과 이어서 읽은 명령의 DW0 비트 31:16이 모두 50이다
- **출처:** X5.21.1.21-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `(SetFDone or (GetFDone and cmd.SEL == 'Current')) and cmd.FID == 'LbaStatusInfo'` | `GF.LSIPI == LSI.LSIPI` | 증명됨 |

### NVME-FEB-050 재시도를 지원하지 않는 호스트의 재시도 지연 필드

**While** `FEAT.HostBehavior_ACRE`가 0인 동안, 컨트롤러는 모든 완료 큐 항목의 `cqe.CRD`를 0h로 채워야 한다

- **분류:** 인터페이스 · 필수 · EARS 상태
- **근거:** 이 필드는 이전 규격에서 예약된 비트였으므로 모르는 호스트에게는 0이어야 한다
- **검증:** 시험: ACRE 0에서 오류로 끝나는 명령을 포함한 완료 10만 건의 CRD 필드가 모두 0이다
- **출처:** S5.21.1.22-01, S5.21.1.22-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not pre(FEAT.HostBehavior_ACRE)` | `cqe.CRD == 0` | 증명됨 |

### NVME-FEB-051 호스트 동작 지원 기능의 기본값

컨트롤러는 Host Behavior Support 기능의 기본값을 모든 바이트가 0h인 값으로 두어야 한다

- **분류:** 데이터 · 필수 · EARS 상시
- **근거:** 아무 동작도 지원한다고 알리지 않은 호스트를 기본으로 가정한다
- **검증:** 시험: Select 001b인 Get Features가 돌려준 512바이트가 모두 00h이다
- **출처:** S5.21.1.22-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `not FDEF.HostBehavior_ACRE and FDEF.HostBehavior_OtherByte == 0` | 증명됨 |

### NVME-FEB-053 호스트 동작 지원 기능의 리셋 값

**When** Controller Level Reset이 일어나면, 컨트롤러는 `FEAT.HostBehavior_ACRE`를 0으로 되돌려야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 리셋 뒤에는 재시도를 모르는 다른 호스트 소프트웨어가 실행될 수 있다. 이 기능은 저장할 수 없으므로 예외가 없다
- **검증:** 시험: ACRE를 1로 설정하고 리셋한 뒤 읽은 현재 값의 바이트 0이 00h이다
- **출처:** S5.21.1.22-02, S5.21.1-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AnyReset` | `not FEAT.HostBehavior_ACRE` | 증명됨 |

### NVME-FEB-054 저장할 수 없도록 정해진 기능

**Where** 기능이 `HMB`나 `HostBehavior`나 `NsWriteProtect`인 경우, 컨트롤러는 저장할 수 없는 기능(`FV.Saveable`이 0)으로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 세 기능은 리셋마다 호스트의 상황이나 네임스페이스의 보호 상태에 따라 다시 정해진다. 저장 요청의 거부는 모든 기능에 공통인 규칙이 다룬다
- **검증:** 시험: 기능 0Dh와 16h와 84h의 지원 능력에서 비트 0이 0이고 SV를 1로 둔 설정이 1h/0Dh로 끝난다
- **출처:** X5.21.1.22-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `FV.FID in {'HMB','HostBehavior','NsWriteProtect'}` | `not FV.Saveable` | 증명됨 |

### NVME-FEB-055 저장할 수 없는 Sanitize Config의 기본값

**Where** Sanitize Config 기능의 값을 저장할 수 없는 경우, 컨트롤러는 NODRM 비트의 기본값을 0으로 두어야 한다

- **분류:** 데이터 · 필수 · EARS 선택 기능
- **근거:** 기본으로는 지킬 수 없는 No-Deallocate 요청을 오류로 알려 호스트가 모르는 사이에 할당 해제가 일어나지 않게 한다
- **검증:** 시험: 지원 능력의 비트 0이 0인 장치에서 기능 17h를 Select 001b로 읽은 비트 0이 0이다
- **출처:** S5.21.1.23-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not FCAP.SanitizeConfig_Saveable` | `not FDEF.SanitizeConfig_NODRM` | 증명됨 |

### NVME-FEB-056 경고 방식에서 No-Deallocate 요청의 처리

**Where** `IDC.SANICAP_NDI`가 1인 경우, **While** `FEAT.SanitizeConfig_NODRM`이 1인 동안, **When** 중단할 다른 이유가 없고 No-Deallocate After Sanitize 비트가 1인 Sanitize 명령을 받으면, 컨트롤러는 명령을 중단하지 않고 성공으로 완료해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 이 방식에서는 할당 해제가 일어난다는 사실을 오류가 아니라 작업 뒤의 상태로 알린다
- **검증:** 시험: NDI가 1인 장치에서 NODRM 1을 설정하고 NDAS 1로 Block Erase를 요청하면 0h/00h로 끝나고 로그 81h가 진행 중을 보고한다
- **출처:** S5.21.1.23-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.SANICAP_NDI and pre(FEAT.SanitizeConfig_NODRM) and cmd.op == 'Sanitize' and cmd.NDAS and cmd.OtherwiseOk` | `cqe.status`로 `Success` 보고 | 조건부 증명 |

### NVME-FEB-057 할당 해제를 동반한 Sanitize 완료의 표시

**Where** `IDC.SANICAP_NDI`가 1인 경우, **When** No-Deallocate After Sanitize 비트가 1인 명령으로 시작한 Sanitize 작업이 성공으로 끝나면, 컨트롤러는 Sanitize Status 로그의 SSTAT 비트 2:0을 100b로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 복합
- **근거:** 호스트가 요청과 달리 논리 블록이 할당 해제되었음을 알아야 한다
- **검증:** 시험: NODRM 1과 NDAS 1로 시작한 작업이 끝난 뒤 로그 81h의 SSTAT 비트 2:0이 100b이고 NDAS 0으로 시작한 작업은 001b이다
- **출처:** S5.21.1.23-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.SANICAP_NDI and SanSucceeds and San.ReqNDAS` | `LOG.San_SSTAT == 'CompletedDealloc'` | 조건부 증명 |

### NVME-FEB-058 오류 방식에서 No-Deallocate 요청의 거부

**Where** `IDC.SANICAP_NDI`가 1인 경우, **While** `FEAT.SanitizeConfig_NODRM`이 0인 동안, **If** No-Deallocate After Sanitize 비트가 1인 Sanitize 명령을 받으면, 컨트롤러는 명령을 `InvalidField` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 지킬 수 없는 요청을 받아들이면 호스트가 데이터 검증에 쓸 블록이 할당 해제된다
- **검증:** 시험: NDI가 1인 장치에서 NODRM 0으로 두고 NDAS 1로 Sanitize를 요청하면 0h/02h로 끝나고 로그 81h의 내용이 바뀌지 않는다
- **출처:** S5.21.1.23-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `IDC.SANICAP_NDI and not pre(FEAT.SanitizeConfig_NODRM) and cmd.op == 'Sanitize' and cmd.NDAS` | `cqe.status`로 `InvalidField` 보고 | 조건부 증명 |

### NVME-FEB-059 예약된 Endurance Group 경고 비트의 거부

**If** 예약된 경고 비트가 1인 Endurance Group Event Configuration 설정 명령을 받으면, 컨트롤러는 명령을 `InvalidField` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 정의되지 않은 경고의 기록을 약속할 수 없다
- **검증:** 시험: 경고 필드의 비트 1과 비트 4~7을 하나씩 1로 둔 다섯 명령이 모두 0h/02h로 끝나고 비트 0과 2와 3은 성공한다
- **출처:** S5.21.1.24-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SetF and cmd.FID == 'EnduranceEvent' and EgcwReserved` | `cqe.status`로 `InvalidField` 보고 | 조건부 증명 |

### NVME-FEB-060 존재하지 않는 Endurance Group 지정의 거부

**If** `SF.ENDGID`가 0h가 아니면서 존재하지 않는 Endurance Group을 가리키는 Endurance Group Event Configuration의 Set Features나 Get Features를 받으면, 컨트롤러는 명령을 `InvalidField` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 호스트가 잘못된 번호로 설정했음을 알아야 한다
- **검증:** 시험: 로그나 Identify에 나타나지 않는 번호를 지정한 설정과 읽기가 모두 0h/02h로 끝난다
- **출처:** S5.21.1.24-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `(SetF or GetF) and cmd.FID == 'EnduranceEvent' and SF.ENDGID != 0 and not EG.TargetExists` | `cqe.status`로 `InvalidField` 보고 | 조건부 증명 |

### NVME-FEB-061 Endurance Group별 경고 설정의 적용

**When** Endurance Group Event Configuration의 Set Features를 성공으로 완료하면, 컨트롤러는 명령이 지정한 Endurance Group의 경고 비트만 `SF.EGCW`로 바꾸어야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 경고 설정은 Endurance Group마다 따로 보관된다
- **검증:** 시험: Endurance Group 1에 05h를 설정하고 2에 08h를 설정한 뒤 읽으면 각각 05h와 08h이다
- **출처:** S5.21.1-03, S5.21.2-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SetFDone and cmd.FID == 'EnduranceEvent' and SF.ENDGID == EG.Observed` | `FEAT.EnduranceEvent_EGCW == SF.EGCW` | 증명됨 |
| C2 | `SetFDone and cmd.FID == 'EnduranceEvent' and SF.ENDGID != EG.Observed` | `stable(FEAT.EnduranceEvent_EGCW)` | 증명됨 |

### NVME-FEB-062 부팅 전 소프트웨어의 적재 횟수 증가

**While** `FEAT.SwProgress_PBSLC`가 255보다 작은 동안, **When** 부팅 전 소프트웨어가 컨트롤러의 적재와 초기화를 마치면, 호스트는 적재 횟수를 이전 값보다 1 큰 값으로 설정하는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 복합
- **근거:** 운영체제 드라이버가 이 횟수로 부팅이 반복해서 실패했는지 판단한다
- **검증:** 시험: 운영체제를 적재하지 않고 세 번 부팅하면 기능 80h의 값이 3만큼 늘어난다
- **출처:** S5.21.1.25-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Host.Phase == 'PrebootReady' and pre(FEAT.SwProgress_PBSLC) < 255` | `SetF and cmd.FID == 'SwProgress' and SF.PBSLC == pre(FEAT.SwProgress_PBSLC) + 1` | 조건부 증명 |

### NVME-FEB-063 적재 횟수의 최댓값 유지

**While** `FEAT.SwProgress_PBSLC`가 255인 동안, **When** 부팅 전 소프트웨어가 컨트롤러의 적재와 초기화를 마치면, 호스트는 적재 횟수를 설정하지 않는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 복합
- **근거:** 0으로 되돌아가면 운영체제 드라이버가 부팅이 성공한 것으로 오해한다
- **검증:** 시험: 값이 255인 상태에서 다시 부팅해도 기능 80h의 값이 255이고 부팅 전 소프트웨어가 보낸 기능 80h의 설정 명령이 없다
- **출처:** S5.21.1.25-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Host.Phase == 'PrebootReady' and pre(FEAT.SwProgress_PBSLC) == 255` | `not (SetF and cmd.FID == 'SwProgress')` | 조건부 증명 |

### NVME-FEB-064 운영체제 초기화 뒤의 적재 횟수 지우기

**When** 운영체제가 초기화를 성공으로 마치면, 호스트는 적재 횟수를 0h로 설정하는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 이벤트
- **근거:** 횟수가 0이 아니면 마지막 부팅이 운영체제까지 이르지 못했음을 뜻한다
- **검증:** 시험: 운영체제가 정상 부팅한 뒤 읽은 기능 80h의 값이 0이다
- **출처:** S5.21.1.25-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Host.Phase == 'OsReady'` | `SetF and cmd.FID == 'SwProgress' and SF.PBSLC == 0` | 조건부 증명 |

### NVME-FEB-065 Fabrics 호스트의 128비트 식별자 사용

**Where** NVMe over Fabrics를 쓰는 경우, **When** Connect 명령으로 컨트롤러에 연결하면, 호스트는 128비트 Host Identifier를 사용해야 한다

- **분류:** 인터페이스 · 필수 · EARS 복합
- **근거:** Fabrics에서는 많은 호스트가 한 서브시스템을 공유하므로 충돌하지 않는 넓은 식별자가 필요하다
- **검증:** 시험: 포획한 모든 Connect 명령의 데이터에서 Host Identifier 필드가 16바이트이다
- **출처:** S5.21.1.26-01, S5.21.1.26.2-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.Transport == 'Fabrics' and Fab.Connects` | `Fab.HostIdBits == 'Bits128'` | 증명됨 |

### NVME-FEB-066 Fabrics 구현의 Host Identifier 지원

**Where** 구현이 NVMe over Fabrics를 따르는 경우, 컨트롤러는 Host Identifier 기능과 128비트 Host Identifier를 모두 지원해야 한다

- **분류:** 기능 · 필수 · EARS 선택 기능
- **근거:** PCIe 구현에서는 선택인 기능이지만 Fabrics에서는 연결할 때마다 식별자를 쓴다
- **검증:** 시험: Fabrics로 연결한 컨트롤러에서 CTRATT 비트 0이 1이고 기능 81h의 Get Features가 성공한다
- **출처:** S5.21.1.26.2-01, S5.21.1.26-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.Transport == 'Fabrics'` | `FCAP.HostId_Supported and IDC.CTRATT_HostId128` | 증명됨 |

### NVME-FEB-067 지원하지 않는 128비트 식별자의 거부

**Where** `IDC.CTRATT_HostId128`이 0인 경우, **If** `SF.EXHID`가 1인 Host Identifier 설정 명령을 받으면, 컨트롤러는 명령을 `InvalidField` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 식별자를 64비트로 잘라 받아들이면 서로 다른 호스트가 같은 호스트로 취급된다
- **검증:** 시험: CTRATT 비트 0이 0인 장치에서 EXHID 1의 설정이 0h/02h로 끝나고 등록된 식별자가 그대로이다
- **출처:** S5.21.1.26-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not IDC.CTRATT_HostId128 and SetF and cmd.FID == 'HostId' and SF.EXHID` | `cqe.status`로 `InvalidField` 보고 | 조건부 증명 |

### NVME-FEB-068 지원하지 않는 64비트 식별자의 거부

**Where** 컨트롤러가 64비트 Host Identifier를 지원하지 않는 경우, **If** `SF.EXHID`가 0인 Host Identifier 설정 명령을 받으면, 컨트롤러는 명령을 `InvalidField` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 호스트가 지원되는 크기로 다시 요청할 수 있다
- **검증:** 시험: 128비트만 지원하는 장치에서 EXHID 0의 설정이 0h/02h로 끝난다
- **출처:** S5.21.1.26-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not Impl.HostId64 and SetF and cmd.FID == 'HostId' and not SF.EXHID` | `cqe.status`로 `InvalidField` 보고 | 조건부 증명 |

### NVME-FEB-069 서로 다른 크기의 식별자 혼용 거부

**Where** NVM 서브시스템이 64비트와 128비트 Host Identifier를 모두 지원하는 경우, **If** 다른 컨트롤러가 0이 아닌 다른 크기의 식별자를 쓰는 중에 Host Identifier 설정 명령을 받으면, 컨트롤러는 명령을 `HostIdInconsistent` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 크기가 다른 식별자는 서로 비교할 수 없어 같은 호스트인지 판단할 수 없다
- **검증:** 시험: 컨트롤러 A에 64비트 식별자를 설정한 뒤 컨트롤러 B에 128비트 식별자를 설정하면 상태가 Host Identifier Inconsistent Format이다
- **출처:** S5.21.1.26-04

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Subsys.HostId64 and Subsys.HostId128 and HID.OtherSizeInUse and SetF and cmd.FID == 'HostId'` | `cqe.status`로 `HostIdInconsistent` 보고 | 조건부 증명 |

### NVME-FEB-070 Fabrics 연결의 0이 아닌 식별자

**Where** NVMe over Fabrics를 쓰는 경우, **When** Connect 명령으로 컨트롤러에 연결하면, 호스트는 Host Identifier를 0이 아닌 값으로 지정해야 한다

- **분류:** 인터페이스 · 필수 · EARS 복합
- **근거:** 0은 어떤 컨트롤러와도 연관되지 않은 호스트를 뜻하므로 예약과 등록을 이어 갈 수 없다
- **검증:** 시험: 포획한 모든 Connect 명령의 데이터에서 Host Identifier의 16바이트 가운데 하나 이상이 00h가 아니다
- **출처:** S5.21.1.26.2-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.Transport == 'Fabrics' and Fab.Connects` | `Fab.HOSTID != 0` | 증명됨 |

### NVME-FEB-071 Fabrics 연결의 식별자 등록과 고정

**Where** 구현이 NVMe over Fabrics를 따르는 경우, **When** Connect 명령으로 정해진 뒤의 Host Identifier를 다루면, 컨트롤러는 Connect 명령이 지정한 값을 등록하고 다음 연결 전까지 바꾸지 않아야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 연결 중에 호스트의 신원이 바뀌면 예약과 접근 권한이 다른 호스트로 넘어간다
- **검증:** 시험: 연결 직후와 Set Features 시도 뒤와 1시간의 I/O 뒤에 읽은 식별자가 모두 Connect 명령의 값과 같다
- **출처:** S5.21.1.26.2-04, S5.21.1.26.2-06

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.Transport == 'Fabrics' and Fab.Connects` | `FEAT.HostId_HOSTID == Fab.HOSTID` | 조건부 증명 |
| C2 | `Impl.Transport == 'Fabrics' and not Fab.Connects` | `stable(FEAT.HostId_HOSTID)` | 조건부 증명 |

### NVME-FEB-072 Fabrics에서 식별자 설정 명령의 거부

**Where** 구현이 NVMe over Fabrics를 따르는 경우, **If** Host Identifier 기능의 Set Features를 받으면, 컨트롤러는 명령을 `SequenceError` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** Fabrics의 식별자는 Connect 명령으로만 정한다
- **검증:** 시험: Fabrics로 연결한 컨트롤러에 EXHID 1로 현재 값과 같은 값과 다른 값을 각각 설정하면 두 명령이 모두 0h/0Ch로 끝난다
- **출처:** S5.21.1.26.2-05

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.Transport == 'Fabrics' and SetF and cmd.FID == 'HostId'` | `cqe.status`로 `SequenceError` 보고 | 조건부 증명 |

### NVME-FEB-073 등록된 식별자의 읽기

**When** Host Identifier 기능의 현재 값을 요청한 Get Features를 성공으로 완료하면, 컨트롤러는 등록된 `FEAT.HostId_HOSTID`를 돌려주어야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** Fabrics에서는 이 값이 Connect 명령이 지정한 식별자이고 PCIe에서는 마지막으로 설정한 식별자이다
- **검증:** 시험: Fabrics 연결에서 읽은 16바이트가 Connect 명령의 Host Identifier와 같다
- **출처:** S5.21.1.26.2-06

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `GetFDone and cmd.FID == 'HostId' and cmd.SEL == 'Current'` | `GF.HOSTID == pre(FEAT.HostId_HOSTID)` | 증명됨 |

### NVME-FEB-074 PCIe 구현의 식별자 등록

**Where** 구현이 NVMe over PCIe를 따르는 경우, **When** Host Identifier를 설정하거나 Controller Level Reset이 일어나면, 컨트롤러는 설정이 성공하면 `SF.HOSTID`를 등록하고 리셋이 일어나면 저장할 수 없는 식별자를 기본값으로 되돌려야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** PCIe에서는 호스트가 언제든 식별자를 바꿀 수 있고 리셋 뒤에는 다시 등록한다
- **검증:** 시험: 식별자를 설정한 직후에 읽으면 설정한 값이고 리셋한 뒤에 읽으면 Select 001b로 읽은 값과 같다
- **출처:** S5.21.1-03, S5.21.2-01, S5.21.1-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Impl.Transport == 'PCIe' and SetFDone and cmd.FID == 'HostId'` | `FEAT.HostId_HOSTID == SF.HOSTID` | 조건부 증명 |
| C2 | `Impl.Transport == 'PCIe' and AnyReset` | `FCAP.HostId_Saveable or FEAT.HostId_HOSTID == FDEF.HostId_HOSTID` | 조건부 증명 |

### NVME-FEB-076 전체 네임스페이스의 예약 설정 읽기 거부

**If** NSID가 FFFFFFFFh이고 `ResvNotMask`나 `ResvPersist`를 지정한 Get Features를 받으면, 컨트롤러는 명령을 `InvalidField` 상태로 중단하는 것이 권고된다

- **분류:** 기능 · 권고 · EARS 이상 상황
- **근거:** 네임스페이스마다 값이 다를 수 있어 한 값으로 돌려줄 수 없다
- **검증:** 시험: 기능 82h와 83h를 NSID FFFFFFFFh로 읽는 두 명령이 모두 0h/02h로 끝난다
- **출처:** S5.21.1.27-02, S5.21.1.28-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `GetF and cmd.FID in {'ResvNotMask','ResvPersist'} and cmd.NsidKind == 'Broadcast'` | `cqe.status`로 `InvalidField` 보고 | 조건부 증명 |

### NVME-FEB-077 예약을 지원하지 않는 네임스페이스의 예약 설정 거부

**Where** 대상 네임스페이스가 예약을 지원하지 않는 경우, **If** 그 네임스페이스를 지정하고 `ResvNotMask`나 `ResvPersist`를 지정한 Set Features나 Get Features를 받으면, 컨트롤러는 명령을 `InvalidField` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 예약이 없는 네임스페이스에는 가리거나 유지할 대상이 없다
- **검증:** 시험: RESCAP이 00h인 네임스페이스에 기능 82h와 83h를 설정하고 읽는 네 명령이 모두 0h/02h로 끝난다
- **출처:** X5.21.1.27-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not IDNS.RESCAP_Any and (SetF or GetF) and cmd.FID in {'ResvNotMask','ResvPersist'} and cmd.NsidKind == 'Active'` | `cqe.status`로 `InvalidField` 보고 | 조건부 증명 |

### NVME-FEB-091 유효하지 않은 네임스페이스의 예약 통지 설정 거부

**If** 유효하지 않은 NSID를 지정하고 `ResvNotMask`를 지정한 Set Features나 Get Features를 받으면, 컨트롤러는 명령을 `InvalidField` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 존재할 수 없는 네임스페이스에는 가릴 통지가 없다
- **검증:** 시험: NSID 0h와 NN보다 1 큰 NSID로 기능 82h를 설정하고 읽는 네 명령이 모두 0h/02h 또는 0h/0Bh로 끝난다
- **출처:** X5.21.1.27-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `(SetF or GetF) and cmd.FID == 'ResvNotMask' and cmd.NsidKind in {'Zero','Invalid'}` | `cqe.status`로 `InvalidField` 보고 | 조건부 증명 |

### NVME-FEB-078 예약 유지 기능의 저장 불가

컨트롤러는 Reservation Persistence 기능(83h)을 저장할 수 없는 기능으로 두는 것이 권고된다

- **분류:** 데이터 · 권고 · EARS 상시
- **근거:** 현재 값 자체가 전원 주기를 넘어 유지되므로 저장 값을 따로 두면 두 값이 어긋날 수 있다
- **검증:** 시험: 기능 83h의 지원 능력에서 비트 0이 0이다
- **출처:** S5.21.1.28-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `not FCAP.ResvPersist_Saveable` | 증명됨 |

### NVME-FEB-079 저장할 수 있는 예약 유지 설정의 일치

**Where** 컨트롤러가 Reservation Persistence 기능을 저장할 수 있다고 보고한 경우, **When** 그 기능을 설정하면, 호스트는 `cmd.SV`를 1로 지정하여 현재 값과 저장 값을 같게 하는 것이 권고된다

- **분류:** 인터페이스 · 권고 · EARS 복합
- **근거:** 두 값이 다르면 리셋 뒤에 예약의 유지 여부가 호스트의 예상과 달라진다
- **검증:** 시험: 저장할 수 있는 장치에서 드라이버가 보낸 기능 83h의 모든 설정 명령에 SV가 1이고 Select 000b와 010b로 읽은 값이 같다
- **출처:** S5.21.1.28-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Host.PtplSaveableSeen and SetF and cmd.FID == 'ResvPersist'` | `cmd.SV` | 조건부 증명 |

### NVME-FEB-080 고정된 쓰기 보호 상태의 변경 거부

**While** `NS.WPS`가 `UntilPowerCycle`이거나 `Permanent`인 동안, **If** 다른 쓰기 보호 상태를 지정한 Namespace Write Protection Config 설정 명령을 받으면, 컨트롤러는 명령을 `FeatNotChangeable` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 두 상태는 악성 소프트웨어가 보호를 풀지 못하도록 명령으로 바꿀 수 없게 정해져 있다
- **검증:** 시험: 010b 상태의 네임스페이스에 000b와 001b와 011b를 각각 설정하면 모두 1h/0Eh로 끝나고 읽은 상태가 010b이다
- **출처:** S5.21.1.29-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SetF and cmd.FID == 'NsWriteProtect' and pre(NS.WPS) in {'UntilPowerCycle','Permanent'} and cmd.WPS != pre(NS.WPS)` | `cqe.status`로 `FeatNotChangeable` 보고 | 조건부 증명 |

### NVME-FEB-082 쓰기 보호 전의 캐시 기록

**When** 네임스페이스를 쓰기 보호 상태로 바꾸는 설정 명령을 성공으로 완료하면, 컨트롤러는 그 네임스페이스의 데이터와 메타데이터를 휘발성 쓰기 캐시에 하나도 남기지 않고 비휘발성 매체에 기록해 두어야 한다

- **분류:** 신뢰성 · 필수 · EARS 이벤트
- **근거:** 보호된 뒤에는 매체에 쓸 수 없으므로 캐시에 남은 데이터를 잃는다
- **검증:** 시험: 캐시를 켠 채 쓰기를 마치고 001b를 설정한 완료 직후에 전원을 끊었다가 읽은 데이터가 쓴 데이터와 같다
- **출처:** S5.21.1.29-03

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SetFDone and cmd.FID == 'NsWriteProtect' and cmd.WPS != 'None' and pre(NS.WPS) != cmd.WPS` | `VWC.NsDirty == 0` | 조건부 증명 |

### NVME-FEB-083 기능 10h 이후의 속성별 설정 적용

**When** 열 관리(TMT1, TMT2), 비동작 전력 상태 구성(NOPPME), 예측 가능 지연 모드 구성(지정한 NVM Set의 Enable Event), 호스트 동작 지원(ACRE), Sanitize 구성(NODRM), 적재 횟수(PBSLC), 예약 통지 가리기(REGPRE, RESREL, RESPRE), 예약 유지(PTPL) 기능의 Set Features를 성공으로 완료하면, 컨트롤러는 괄호에 적은 각 속성의 현재 값(FEAT 신호)을 명령의 같은 속성 필드(SF 신호) 값으로 바꾸되, NSID가 FFFFFFFFh인 명령이면 예약 기능의 값은 이 컨트롤러에 연결되어 있고 예약을 지원하는 네임스페이스에서만 바꾸어야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 이 문서의 다른 요구사항이 속성별 현재 값에 따라 동작을 정한다
- **검증:** 시험: 각 기능의 모든 필드에 허용되는 최솟값과 최댓값을 설정하고 완료 직후 Get Features로 읽은 필드가 설정한 값과 같다
- **출처:** S5.21.1-03, S5.21.2-01

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `SetFDone and cmd.FID == 'HCTM'` | `FEAT.HCTM_TMT1 == SF.TMT1 and FEAT.HCTM_TMT2 == SF.TMT2` | 조건부 증명 |
| C2 | `SetFDone and cmd.FID == 'NOPSC'` | `FEAT.NOPSC_NOPPME == SF.NOPPME` | 조건부 증명 |
| C3 | `SetFDone and cmd.FID == 'PLMConfig' and cmd.NVMSETID == PLM.SetObserved` | `FEAT.PLMConfig_EnableEvent == SF.PLM_EnableEvent` | 증명됨 |
| C4 | `SetFDone and cmd.FID == 'HostBehavior'` | `FEAT.HostBehavior_ACRE == SF.ACRE` | 증명됨 |
| C5 | `SetFDone and cmd.FID == 'SanitizeConfig'` | `FEAT.SanitizeConfig_NODRM == SF.NODRM` | 조건부 증명 |
| C6 | `SetFDone and cmd.FID == 'SwProgress'` | `FEAT.SwProgress_PBSLC == SF.PBSLC` | 조건부 증명 |
| C7 | `SetFDone and cmd.FID == 'ResvNotMask' and SetReachesNs and (cmd.NsidKind != 'Broadcast' or IDNS.RESCAP_Any)` | `FEAT.ResvNotMask_REGPRE == SF.REGPRE and FEAT.ResvNotMask_RESREL == SF.RESREL and FEAT.ResvNotMask_RESPRE == SF.RESPRE` | 증명됨 |
| C8 | `SetFDone and cmd.FID == 'ResvPersist' and SetReachesNs and (cmd.NsidKind != 'Broadcast' or IDNS.RESCAP_Any)` | `FEAT.ResvPersist_PTPL == SF.PTPL` | 조건부 증명 |

### NVME-FEB-084 비동작 전력과 이벤트와 예약 통지 기능의 속성별 리셋 값

**Where** 비동작 전력 상태 구성(NOPPME), Endurance Group 이벤트 구성(경고 비트), 예약 통지 가리기(REGPRE, RESREL, RESPRE) 기능의 값을 저장할 수 없는 경우, **When** Controller Level Reset이 일어나면, 컨트롤러는 괄호에 적은 각 속성의 현재 값(FEAT 신호)을 그 속성의 기본값으로 되돌려야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** Figure 275와 Figure 276이 이 기능들의 현재 설정이 리셋을 넘어 유지되지 않는다고 표시한다.
- **검증:** 시험: 각 속성에 기본값과 다른 값을 설정하고 Controller Reset을 일으킨 뒤 읽으면 모두 기본값이다
- **출처:** S5.21.1-02

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AnyReset` | `FCAP.NOPSC_Saveable or FEAT.NOPSC_NOPPME == FDEF.NOPSC_NOPPME` | 조건부 증명 |
| C2 | `AnyReset` | `FCAP.EnduranceEvent_Saveable or FEAT.EnduranceEvent_EGCW == FDEF.EnduranceEvent_EGCW` | 증명됨 |
| C3 | `AnyReset` | `FCAP.ResvNotMask_Saveable or (FEAT.ResvNotMask_REGPRE == FDEF.ResvNotMask_REGPRE and FEAT.ResvNotMask_RESREL == FDEF.ResvNotMask_RESREL and FEAT.ResvNotMask_RESPRE == FDEF.ResvNotMask_RESPRE)` | 증명됨 |

### NVME-FEB-089 예측 가능 지연 모드 구성의 리셋 값

**Where** Predictable Latency Mode Config 기능의 값을 저장할 수 없는 경우, **When** Controller Level Reset이 일어나면, 컨트롤러는 예측 가능 지연 모드의 사용 여부와 Enable Event 필드를 기본값으로 되돌려야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 모드와 이벤트가 모두 꺼진 상태가 이 기능의 기본값이다
- **검증:** 시험: 모드를 켜고 Enable Event의 비트 0~2와 14와 15를 1로 설정한 뒤 리셋하고 읽으면 Predictable Latency Enable이 0이고 Enable Event가 0000h이다
- **출처:** S5.21.1-02, X5.21.1.19-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AnyReset` | `FCAP.PLMConfig_Saveable or (FEAT.PLMConfig_Enable == FDEF.PLMConfig_Enable and FEAT.PLMConfig_EnableEvent == FDEF.PLMConfig_EnableEvent)` | 증명됨 |

### NVME-FEB-095 예측 가능 지연 모드 구성의 기본값

컨트롤러는 Predictable Latency Mode Config 기능의 기본값에서 예측 가능 지연 모드를 끄고 Enable Event 필드의 모든 비트를 0으로 두어야 한다

- **분류:** 데이터 · 필수 · EARS 상시
- **근거:** 호스트가 구간을 관리하기 전에는 구간을 나누는 동작이 시작되지 않아야 한다
- **검증:** 시험: SEL 001b로 읽은 기능 13h의 기본값에서 사용 비트와 Enable Event가 모두 0이다
- **출처:** X5.21.1.19-B

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | 항상 | `not FDEF.PLMConfig_Enable and FDEF.PLMConfig_EnableEvent == 0` | 증명됨 |

### NVME-FEB-085 리셋을 넘어 유지되는 속성의 값

**Where** LBA 범위 종류(NUM), 열 관리(TMT1, TMT2), Sanitize 구성(NODRM), 적재 횟수(PBSLC), 예약 유지(PTPL) 기능의 값을 저장할 수 없는 경우, **When** Controller Level Reset이 일어나면, 컨트롤러는 괄호에 적은 각 속성의 현재 값(FEAT 신호)을 리셋 직전과 같게 유지해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** Figure 275와 Figure 276이 이 기능들의 현재 설정이 전원 주기와 리셋을 넘어 유지된다고 표시한다
- **검증:** 시험: 각 속성에 기본값과 다른 값을 설정하고 Controller Reset과 전원 주기를 각각 거친 뒤 읽으면 설정한 값이다
- **출처:** X5.21.1-A

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AnyReset` | `FCAP.LbaRange_Saveable or stable(FEAT.LbaRange_NUM)` | 증명됨 |
| C2 | `AnyReset` | `FCAP.HCTM_Saveable or (stable(FEAT.HCTM_TMT1) and stable(FEAT.HCTM_TMT2))` | 조건부 증명 |
| C3 | `AnyReset` | `FCAP.SanitizeConfig_Saveable or stable(FEAT.SanitizeConfig_NODRM)` | 조건부 증명 |
| C4 | `AnyReset` | `FCAP.SwProgress_Saveable or stable(FEAT.SwProgress_PBSLC)` | 조건부 증명 |
| C5 | `AnyReset` | `FCAP.ResvPersist_Saveable or stable(FEAT.ResvPersist_PTPL)` | 조건부 증명 |

### NVME-FEB-086 관계없는 컨트롤러를 지정한 가상화 관리 명령의 거부

**If** `PrimaryAlloc` 동작에 명령을 받은 주 컨트롤러 자신이 아닌 번호를 지정하거나 `ScOffline`, `ScAssign`, `ScOnline` 동작에 그 주 컨트롤러에 속하지 않은 컨트롤러의 번호를 지정한 Virtualization Management 명령을 받으면, 컨트롤러는 명령을 `InvalidCtrlId` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 주 컨트롤러 할당은 명령을 받은 주 컨트롤러 자신에게만 할 수 있고 부 컨트롤러 동작은 그 주 컨트롤러에 속한 부 컨트롤러에만 할 수 있다
- **검증:** 시험: 동작 1h에 부 컨트롤러의 번호를 지정한 명령과 동작 7h와 8h와 9h에 주 컨트롤러의 번호를 지정한 명령이 모두 1h/1Fh로 끝난다
- **출처:** X5.22-E

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'VirtMgmt' and cmd.ACT == 'PrimaryAlloc' and not cmd.CntlidIsSelf` | `cqe.status`로 `InvalidCtrlId` 보고 | 조건부 증명 |
| C2 | `cmd.op == 'VirtMgmt' and cmd.ACT in {'ScOffline','ScAssign','ScOnline'} and not cmd.CntlidIsOwnSc` | `cqe.status`로 `InvalidCtrlId` 보고 | 조건부 증명 |

### NVME-FEB-092 남은 양을 넘는 가변 자원 요청의 거부

**Where** 요청한 종류의 자원을 할당할 수 있도록 지원하는 경우, **If** 자원 수가 할당할 수 있게 남은 가변 자원보다 많은 `PrimaryAlloc`이나 `ScAssign` 동작의 Virtualization Management 명령을 받으면, 컨트롤러는 명령을 `InvalidResourceId` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 다른 컨트롤러가 쓰고 있는 자원을 다시 할당하면 두 컨트롤러가 같은 큐나 벡터를 쓰게 된다
- **검증:** 시험: VQFRT가 32이고 다른 부 컨트롤러가 28개를 쓰는 장치에서 큐 자원 5개를 요청하면 1h/22h로 끝나고 4개를 요청하면 성공한다. 인터럽트 자원의 결과도 같다
- **출처:** X5.22-G

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AllocatesFlex and cmd.RT == 'VQ' and PCC.CRT_VQ and cmd.NR > Flex.VqLeft` | `cqe.status`로 `InvalidResourceId` 보고 | 조건부 증명 |
| C2 | `AllocatesFlex and cmd.RT == 'VI' and PCC.CRT_VI and cmd.NR > Flex.ViLeft` | `cqe.status`로 `InvalidResourceId` 보고 | 조건부 증명 |

### NVME-FEB-093 가변 자원 총수를 넘는 요청의 거부

**Where** 요청한 종류의 자원을 할당할 수 있도록 지원하는 경우, **If** 자원 수가 그 종류의 가변 자원 총수(`PCC.VQFRT` 또는 `PCC.VIFRT`)보다 많은 `PrimaryAlloc`이나 `ScAssign` 동작의 Virtualization Management 명령을 받으면, 컨트롤러는 명령을 `InvalidResourceCount` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 장치에 있는 자원보다 많은 수는 다른 컨트롤러의 자원을 회수해도 할당할 수 없다
- **검증:** 시험: VQFRT보다 1 많은 큐 자원과 VIFRT보다 1 많은 인터럽트 자원을 두 동작으로 각각 요청하면 네 명령이 모두 1h/21h 또는 1h/22h로 끝난다
- **출처:** X5.22-H

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AllocatesFlex and cmd.RT == 'VQ' and PCC.CRT_VQ and cmd.NR > PCC.VQFRT` | `cqe.status`로 `InvalidResourceCount` 보고 | 조건부 증명 |
| C2 | `AllocatesFlex and cmd.RT == 'VI' and PCC.CRT_VI and cmd.NR > PCC.VIFRT` | `cqe.status`로 `InvalidResourceCount` 보고 | 조건부 증명 |

### NVME-FEB-094 부 컨트롤러의 최대 자원 수를 넘는 요청의 거부

**Where** 요청한 종류의 자원을 할당할 수 있도록 지원하는 경우, **If** 자원 수가 부 컨트롤러 하나의 최댓값(`PCC.VQFRSM` 또는 `PCC.VIFRSM`)보다 많은 `ScAssign` 동작의 Virtualization Management 명령을 받으면, 컨트롤러는 명령을 `InvalidResourceCount` 상태로 중단해야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 부 컨트롤러가 다룰 수 있는 큐와 벡터의 수에는 한도가 있다
- **검증:** 시험: 남은 큐 자원이 VQFRSM보다 많을 때 VQFRSM보다 1 많은 수를 요청하면 1h/21h로 끝나고 VQFRSM과 같은 수는 성공한다. VIFRSM의 결과도 같다
- **출처:** X5.22-H

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'VirtMgmt' and cmd.ACT == 'ScAssign' and cmd.RT == 'VQ' and PCC.CRT_VQ and cmd.NR > PCC.VQFRSM` | `cqe.status`로 `InvalidResourceCount` 보고 | 조건부 증명 |
| C2 | `cmd.op == 'VirtMgmt' and cmd.ACT == 'ScAssign' and cmd.RT == 'VI' and PCC.CRT_VI and cmd.NR > PCC.VIFRSM` | `cqe.status`로 `InvalidResourceCount` 보고 | 조건부 증명 |

### NVME-FEB-087 주 컨트롤러 가변 자원 요청의 보관

**When** 동작이 `PrimaryAlloc`인 Virtualization Management 명령을 성공으로 완료하면, 컨트롤러는 완료 큐 항목으로 알린 자원의 수를 `cmd.RT`가 고른 종류의 다음 할당 수(`PC.VqNext` 또는 `PC.ViNext`)로 보관해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 요청한 수는 다음 리셋 뒤에 적용되며 전원 주기를 지나도 남아 있어야 한다
- **검증:** 시험: 큐 자원 4개를 요청하고 전원 주기를 두 번 거친 뒤 읽은 VQRFAP가 두 번 모두 명령의 완료 큐 항목이 알린 수와 같다
- **출처:** X5.22-F

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `cmd.op == 'VirtMgmt' and cmd.ACT == 'PrimaryAlloc' and cmd.RT == 'VQ' and Done` | `PC.VqNext == cqe.NRM` | 조건부 증명 |
| C2 | `cmd.op == 'VirtMgmt' and cmd.ACT == 'PrimaryAlloc' and cmd.RT == 'VI' and Done` | `PC.ViNext == cqe.NRM` | 조건부 증명 |

### NVME-FEB-088 주 컨트롤러 가변 자원의 적용 시점

**When** Controller Reset이 아닌 Controller Level Reset이 일어나면, 컨트롤러는 보관한 다음 할당 수를 주 컨트롤러에 할당된 가변 자원의 수 `PCC.VQRFAP`와 `PCC.VIRFAP`에 적용해야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 사용 중인 큐와 벡터의 수가 동작 중에 바뀌지 않게 하고 CC.EN으로 일으킨 리셋에서는 호스트가 같은 자원을 계속 쓰게 한다
- **검증:** 시험: 할당 수를 바꾼 직후와 CC.EN을 지웠다가 다시 쓴 뒤에는 VQRFAP가 그대로이고 Function Level Reset 뒤에 새 값으로 바뀐다
- **출처:** X5.22-F

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AnyReset and not CtrlReset` | `PCC.VQRFAP == pre(PC.VqNext) and PCC.VIRFAP == pre(PC.ViNext)` | 조건부 증명 |

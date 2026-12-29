# NVME-AEC 비동기 이벤트의 설정과 발생

동시에 받아 두는 Asynchronous Event Request의 수, Telemetry Log Changed 이벤트가 생기는 컨트롤러, 이벤트를 켜고 끄는 설정(기능 0Bh)의 값과 설정을 바꿀 때 생기는 이벤트를 정합니다 (제품 규칙).

## 요구사항

### NVME-AEC-001 동시에 받아 두는 이벤트 요청의 수

컨트롤러는 컨트롤러마다 완료되지 않은 `AER` 명령을 동시에 4개까지 받아 두어야 한다

- **분류:** 성능 · 필수 · EARS 상시
- **근거:** 이벤트 유형마다 요청을 하나씩 걸어 두면 한 유형이 가려져도 다른 유형을 알릴 수 있다
- **검증:** 시험: 이벤트가 없을 때 보낸 요청 4개는 완료되지 않고 남고 다섯 번째 요청은 1h/05h로 끝난다

### NVME-AEC-002 이벤트 요청 수의 보고

컨트롤러는 `IDC.AERL`을 03h(0부터 세는 값이므로 4개)로 보고해야 한다

- **분류:** 데이터 · 필수 · EARS 상시
- **근거:** 호스트는 이 값으로 동시에 보낼 요청의 수를 정한다
- **검증:** 시험: Identify Controller의 바이트 259가 03h이다

### NVME-AEC-003 캡처를 저장한 컨트롤러의 Telemetry 이벤트

**While** Telemetry Log Changed 통지(`FEAT.AsyncEventCfg_TelemetryChanged`)가 켜져 있는 동안, **When** 컨트롤러가 스스로 캡처한 내부 상태를 자신의 Telemetry Controller-Initiated 로그에 저장하여 Data Available 필드가 0h에서 1h로 바뀌고, 이벤트를 지우는 Controller Level Reset이나 RAE가 0인 그 로그의 읽기가 겹치지 않으면, 컨트롤러는 그 컨트롤러에서 Telemetry Log Changed 이벤트(알림 유형 010b, 정보 02h, 로그 08h)를 발생시켜야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 로그가 컨트롤러마다 따로 있으므로 저장한 컨트롤러의 호스트만 그 캡처를 읽을 수 있다
- **검증:** 시험: 두 컨트롤러에서 비트 10을 켜고 컨트롤러 1이 캡처를 저장하게 하면 컨트롤러 1의 요청 하나가 Dword 0이 00080202h인 완료로 끝난다

### NVME-AEC-004 캡처를 저장하지 않은 컨트롤러의 Telemetry 이벤트 금지

**If** 컨트롤러가 스스로 캡처한 내부 상태를 자신의 로그에 저장하지 않았고, Asynchronous Event Configuration 기능의 Set Features를 성공으로 완료하는 단계도 아니면, 컨트롤러는 Telemetry Log Changed 이벤트를 발생시키지 않아야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 다른 컨트롤러의 캡처는 이 컨트롤러의 로그에 없으므로 알려도 호스트가 읽을 것이 없다
- **검증:** 시험: 두 컨트롤러에서 비트 10을 켜고 컨트롤러 1이 캡처를 저장하게 하면 컨트롤러 2의 요청은 남아 있다

### NVME-AEC-005 Critical Warning 통지 비트의 설정

**When** Asynchronous Event Configuration 기능(0Bh)의 Set Features를 성공으로 완료하면, 컨트롤러는 같은 번호의 Critical Warning 비트에 대응하는 설정 비트 0~5(FEAT 신호)를 명령이 지정한 같은 비트(SF 신호)의 값으로 바꾸어야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 호스트가 끈 경고를 보내지 않고 켠 경고를 보내려면 비트마다 현재 값이 있어야 한다
- **검증:** 시험: Command Dword 11의 비트 5:0을 15h와 2Ah로 설정하고 완료 직후 Get Features로 읽은 Dword 0의 비트 5:0이 각각 15h와 2Ah이다

### NVME-AEC-006 통지를 끈 온도 이벤트와 여분 용량 이벤트

**While** Asynchronous Event Configuration 기능의 비트 0(여분 용량 경고)이나 비트 1(온도 경고)이 0인 동안, 컨트롤러는 비트 0이 0이면 Spare Below Threshold 이벤트를, 비트 1이 0이면 Temperature Threshold 이벤트를 호스트에 보내지 않아야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 호스트가 끈 이벤트가 요청을 써 버리면 필요한 이벤트를 알릴 요청이 모자랄 수 있다
- **검증:** 시험: 비트 1만 0으로 설정하고 종합 온도를 과열 임계값까지 올려도 요청이 남아 있고 여분 용량을 임계값 아래로 낮추면 정보 02h인 이벤트가 온다

### NVME-AEC-007 통지를 끈 신뢰성 이벤트의 보고 금지

**While** Asynchronous Event Configuration 기능의 비트 2, 3, 4, 5가 모두 0인 동안, 컨트롤러는 NVM subsystem Reliability 이벤트를 호스트에 보내지 않아야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 이 이벤트 하나가 네 경고를 함께 나타내므로 네 비트가 모두 꺼졌을 때 보낼 까닭이 없다
- **검증:** 시험: 비트 5:2를 모두 0으로 설정하고 매체를 읽기 전용으로 만들어도 요청이 완료되지 않는다

### NVME-AEC-008 켜 둔 경고가 없을 때의 신뢰성 이벤트 발생 금지

**If** Critical Warning 비트 2, 3, 4, 5 가운데 1이면서 같은 번호의 Asynchronous Event Configuration 설정 비트도 1인 것이 하나도 없으면, 컨트롤러는 NVM subsystem Reliability 이벤트를 발생시키지 않아야 한다

- **분류:** 기능 · 필수 · EARS 이상 상황
- **근거:** 호스트가 끈 경고가 켜 둔 다른 경고의 이름으로 전달되면 호스트가 원인을 잘못 찾는다
- **검증:** 시험: 비트 2만 0으로 하고 비트 3과 4와 5를 1로 설정한 뒤 Critical Warning 비트 2만 1이 되게 하면 요청이 완료되지 않는다

### NVME-AEC-009 비동기 이벤트 설정의 저장 불가

컨트롤러는 Asynchronous Event Configuration 기능(0Bh)을 저장할 수 없는 기능으로 두어 `FCAP.AsyncEventCfg_Saveable`을 거짓으로 해야 한다

- **분류:** 데이터 · 필수 · EARS 상시
- **근거:** 이전 호스트의 설정이 남으면 새로 초기화한 호스트가 켜지 않은 이벤트를 받는다
- **검증:** 시험: Select가 011b인 Get Features의 Dword 0 비트 0이 0이고 SV를 1로 하여 설정하면 1h/0Dh로 끝난다

### NVME-AEC-010 Critical Warning 통지 비트의 리셋 값

**When** Controller Level Reset이 일어나면, 컨트롤러는 Asynchronous Event Configuration 기능의 비트 0~5를 모두 기본값인 1로 되돌려야 한다

- **분류:** 데이터 · 필수 · EARS 이벤트
- **근거:** 이 설정을 모르는 호스트도 매체 경고를 받을 수 있다
- **검증:** 시험: 모든 비트를 0으로 설정하고 리셋한 뒤 읽은 비트 5:0이 3Fh이고 비트 14:8이 모두 0이다

### NVME-AEC-011 켤 때 목록에 남아 있는 네임스페이스 변경의 알림

**When** Asynchronous Event Configuration 기능의 비트 8을 0에서 1로 바꾸는 Set Features를 성공으로 완료하면, **If** Changed Namespace List(로그 04h)가 비어 있지 않으면, 컨트롤러는 Namespace Attribute Changed 이벤트를 만들어 그 단계에 보고하거나 정보를 간직해 두어야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 통지를 꺼 둔 사이에 생긴 변화를 호스트가 놓치지 않게 한다
- **검증:** 시험: 비트 8이 0일 때 네임스페이스를 연결하고 비트 8을 켜면 남아 있던 요청이 정보 00h와 로그 04h로 완료된다. 로그 04h를 먼저 읽어 목록을 비우고 켜면 완료되지 않는다

### NVME-AEC-012 유예 시간에 켰을 때의 펌웨어 활성화 알림

**When** Asynchronous Event Configuration 기능의 비트 9를 0에서 1로 바꾸는 Set Features를 성공으로 완료하면, **If** 리셋 없는 펌웨어 활성화를 알린 이벤트의 완료 큐 항목을 게시한 때(여러 컨트롤러가 알렸으면 가장 늦은 때)부터 100ms가 지나지 않아 활성화 전의 유예 시간이 진행 중이고, 이 컨트롤러가 그 활성화를 아직 알리지 않았으면, 컨트롤러는 Firmware Activation Starting 이벤트를 만들어 그 단계에 보고하거나 정보를 간직해 두어야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 명령 처리가 곧 멈춘다는 것을 뒤늦게 통지를 켠 호스트도 알아야 I/O를 다른 경로로 옮길 수 있다
- **검증:** 시험: 컨트롤러 1이 활성화를 알린 뒤 50ms에 컨트롤러 2의 비트 9를 켜면 컨트롤러 2의 요청이 정보 01h와 로그 03h로 완료된다. 활성화가 없을 때 켜면 완료되지 않는다

### NVME-AEC-013 켤 때 읽지 않은 Telemetry 캡처의 알림

**When** Asynchronous Event Configuration 기능의 비트 10을 0에서 1로 바꾸는 Set Features를 성공으로 완료하면, **If** Telemetry Controller-Initiated Data Available 필드가 1h이면, 컨트롤러는 Telemetry Log Changed 이벤트를 만들어 그 단계에 보고하거나 정보를 간직해 두어야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 리셋 전에 저장한 캡처를 리셋 뒤의 호스트도 알 수 있다
- **검증:** 시험: 캡처가 저장된 상태에서 리셋한 뒤 비트 10을 켜면 요청이 정보 02h와 로그 08h로 완료된다. 로그 08h를 RAE 0으로 읽은 뒤에 켜면 완료되지 않는다

### NVME-AEC-014 켤 때 집계 로그에 남아 있는 항목의 알림

**When** Asynchronous Event Configuration 기능의 그 비트를 0에서 1로 바꾸는 Set Features를 성공으로 완료하면, **If** 비트 12를 켤 때 Predictable Latency Event Aggregate 로그(0Bh)에 항목이 있거나, 비트 14를 켤 때 Endurance Group Event Aggregate 로그(0Fh)에 항목이 있으면, 컨트롤러는 비트 12이면 Predictable Latency Event Aggregate Log Change 이벤트를, 비트 14이면 Endurance Group Event Aggregate Log Page Change 이벤트를 만들어 그 단계에 보고하거나 정보를 간직해 두어야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 통지를 꺼 둔 사이에 로그에 들어간 항목을 호스트가 놓치지 않게 한다
- **검증:** 시험: 로그 0Bh와 0Fh에 항목을 하나씩 만들고 비트 12와 14를 따로 켜면 정보 04h와 정보 06h인 이벤트가 각각 온다. 항목이 없을 때 켜면 오지 않는다

### NVME-AEC-015 켤 때 이미 채워진 LBA 상태 알림 조건

**When** Asynchronous Event Configuration 기능의 비트 13을 0에서 1로 바꾸는 Set Features를 성공으로 완료하면, **If** Tracked LBA가 있으면서 보고 간격이 시작된 뒤 지난 시간이 LSIRI(100 ms 단위)를 넘었고(같으면 아님) 마지막 이벤트 뒤로 LBA Status Generation Counter가 증가했거나, Tracked LBA의 합계가 임계값을 넘었거나, 매체를 읽지 못하게 할 수 있는 부품 고장이 있으면, 컨트롤러는 LBA Status Information Alert 이벤트를 만들어 그 단계에 보고하거나 정보를 간직해 두어야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 통지를 켜기 전에 찾은 의심 블록을 호스트가 바로 살펴볼 수 있다
- **검증:** 시험: Tracked LBA의 합계가 임계값을 넘은 뒤에 비트 13을 켜면 요청이 정보 05h와 로그 0Eh로 완료된다. 조건이 채워지지 않았을 때 켜면 완료되지 않는다

### NVME-AEC-016 ANA 변경 통지를 켤 때의 이벤트 없음

**When** Asynchronous Event Configuration 기능의 비트 11을 0에서 1로 바꾸는 Set Features를 성공으로 완료하면, **If** 같은 단계에 대상 네임스페이스의 ANA 상태나 ANA 그룹 번호가 바뀌거나 ANA 상태 전이가 실패하지 않았으면, 컨트롤러는 그 때문에 Asymmetric Namespace Access Change 이벤트를 만들거나 간직하지 않아야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** ANA 로그는 늘 현재 상태를 담고 있어 통지를 켜는 호스트가 바로 읽으면 되므로 따로 알릴 지난 변화가 없다
- **검증:** 시험: 비트 11이 0일 때 ANA 상태를 바꾸고 비트 11을 켜도 남아 있던 요청이 완료되지 않는다

### NVME-AEC-017 이미 켜진 비트를 다시 켤 때의 이벤트 없음

**When** 이미 1인 설정 비트에 다시 1을 쓰는 Asynchronous Event Configuration 기능의 Set Features를 성공으로 완료하면, **If** 같은 때에 그 비트에 대응하는 Critical Warning 비트가 새로 1이 되거나 컨트롤러가 스스로 캡처한 내부 상태를 자신의 로그에 저장하지 않았고 원인을 함께 나타내는 다른 설정 비트를 새로 켠 것도 아니면, 컨트롤러는 그 비트에 대응하는 이벤트를 만들지 않아야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 설정을 되풀이해 쓰는 호스트가 이미 처리한 이벤트를 다시 받지 않게 한다
- **검증:** 시험: 온도 경고를 보고받고 로그 02h를 RAE 0으로 읽은 뒤 비트 1이 1인 같은 설정을 다시 보내면 Critical Warning 비트 1이 1이어도 요청이 완료되지 않는다

### NVME-AEC-018 남아 있는 경고의 되풀이 금지

**While** Critical Warning 비트와 같은 번호의 Asynchronous Event Configuration 설정 비트가 모두 직전부터 1인 채로 남아 있고 Controller Level Reset이 일어나지 않는 동안, 컨트롤러는 비트 0이면 Spare Below Threshold 이벤트를, 비트 1이면 Temperature Threshold 이벤트를, 비트 2~5이면 그 가운데 새로 1이 되거나 새로 켠 것이 없는 한 NVM subsystem Reliability 이벤트를 다시 발생시키지 않아야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 같은 경고가 되풀이되면 호스트의 요청을 모두 써 버려 새로 생긴 이벤트를 알릴 수 없다
- **검증:** 시험: 온도 경고를 한 번 보고받고 로그 02h를 RAE 0으로 읽은 뒤 온도를 과열 임계값 위로 10분 유지해도 Temperature Threshold 이벤트가 다시 오지 않는다

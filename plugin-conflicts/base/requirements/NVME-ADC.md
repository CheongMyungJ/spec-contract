# NVME-ADC 제품의 Admin 명령 지원 보고와 오래 걸리는 명령

Doorbell Buffer Config의 지원 보고, Security Receive가 Security Send를 기다리는 한도, 오래 걸리는 Admin 명령이 있을 때 다른 명령을 계속 처리하는 방법을 제품에 맞게 정합니다.

## 요구사항

### NVME-ADC-001 컨트롤러 종류별 Doorbell Buffer Config 지원 보고

**Where** 컨트롤러가 I/O 컨트롤러이거나 관리 전용 컨트롤러인 경우, 컨트롤러는 Identify Controller의 OACS 비트 8(`IDC.OACS_DbBuf`)을 I/O 컨트롤러이면 1로 관리 전용 컨트롤러이면 0으로 보고해야 한다

- **분류:** 인터페이스 · 필수 · EARS 선택 기능
- **근거:** I/O 큐가 없는 관리 전용 컨트롤러는 Shadow Doorbell을 쓸 일이 없다
- **검증:** 시험: 바이트 257~256의 비트 8이 I/O 컨트롤러에서 1이고 관리 전용 컨트롤러에서 0이다

### NVME-ADC-002 먼저 온 Security Send를 기다리는 Security Receive

**While** 보안 프로토콜이 00h가 아닌 Security Receive보다 먼저 같은 컨트롤러가 가져왔고 SECP와 SPSP와 NSSF가 같은 Security Send가 끝나지 않았으며 기다린 시간이 5초 미만인 동안, 컨트롤러는 Security Receive를 성공으로 완료하지 않고 그 Security Send가 끝나기를 기다려야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 처리 도중의 상태로 답하면 호스트가 이전 결과를 새 결과로 믿는다
- **검증:** 시험: Security Send의 처리 중에 보낸 Security Receive가 40 ms 뒤 Send가 끝난 다음에 새 결과로 완료된다

### NVME-ADC-003 Security Receive가 기다리는 한도

**If** 보안 프로토콜이 00h가 아닌 Security Receive가 기다리기 시작한 때부터 5초가 지났는데 먼저 같은 컨트롤러가 가져온 SECP와 SPSP와 NSSF가 같은 Security Send가 끝나지 않았으면, 컨트롤러는 Security Receive를 `SequenceError` 상태로 중단해야 한다

- **분류:** 성능 · 필수 · EARS 이상 상황
- **근거:** Security Send가 오래 걸려도 Security Receive가 한없이 기다리지 않는다
- **검증:** 시험: Security Send가 6초 걸리게 하면 Security Receive가 기다린 지 5초에 0h/0Ch로 끝나고 Security Send는 계속 처리된다

### NVME-ADC-004 오래 걸리는 Admin 명령을 뒤로 넘기기

**When** 요청한 일이 아직 끝나지 않은 명령이 Format NVM, Namespace Management의 생성과 삭제, Namespace Attachment, 이미지를 저장하는 Firmware Commit, Sanitize, Device Self-test, 새 캡처를 요청한 Telemetry Host-Initiated 로그 읽기, ATYPE이 10h인 Get LBA Status, Host Memory Buffer 끄기나 쓰기 보호 전환이나 캐시 끄기처럼 기다림이나 매체 기록이 있는 Set Features, Streams를 끄거나 스트림 식별자를 해제하는 Directive Send, ACT가 7h인 Virtualization Management, 공급사 고유 Admin 명령 가운데 하나이면, 컨트롤러는 완료 큐 항목을 올리지 않은 채 그 명령을 뒤로 넘겨 두어야 한다

- **분류:** 기능 · 필수 · EARS 이벤트
- **근거:** 오래 걸리는 명령이 Admin 제출 큐의 앞을 막으면 뒤의 조회 명령이 답을 받지 못한다
- **검증:** 시험: 목록의 명령마다 처리 중에 뒤따라 보낸 Identify가 먼저 완료되고 그 명령의 완료 큐 항목은 일이 끝난 뒤에 올라온다

### NVME-ADC-005 오래 걸리는 명령이 있을 때의 다음 명령 가져오기

**While** `CC.EN`과 `CSTS.RDY`가 1이고 가져왔으나 완료 큐 항목을 올리지 않은 오래 걸리는 Admin 명령이 하나 이상 있는 동안, **When** Admin 제출 큐에 가져올 차례가 된 다음 명령이 있으면, 컨트롤러는 다음 명령을 계속 가져와야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 포맷이나 Sanitize를 하는 몇 시간 동안 조회가 막히면 감시 도구가 장치를 고장으로 판단한다
- **검증:** 시험: Format NVM이 처리 중일 때 보낸 Identify와 Get Log Page가 포맷이 끝나기 전에 완료된다

### NVME-ADC-006 조회 명령을 위해 남기는 자원

**While** 완료 큐 항목을 올리지 않은 오래 걸리는 Admin 명령이 하나 이상 쌓여 있는 동안, 컨트롤러는 쌓인 명령의 수와 관계없이 Identify나 Get Features나 Get Log Page를 가져와 처리할 자원을 하나 이상 남겨 두어야 한다

- **분류:** 신뢰성 · 필수 · EARS 상태
- **근거:** 오래 걸리는 명령이 자원을 다 쓰면 조회 명령이 그 명령들이 끝날 때까지 기다린다
- **검증:** 시험: Admin 제출 큐의 크기만큼 오래 걸리는 명령을 쌓은 뒤 보낸 Identify가 20 ms 안에 완료된다

### NVME-ADC-007 쌓인 오래 걸리는 명령의 차례

**While** 뒤로 넘겨 둔 오래 걸리는 Admin 명령의 차례가 되지 않은 동안, 컨트롤러는 그 명령을 수행하지 않고 차례를 기다리게 해야 한다

- **분류:** 기능 · 필수 · EARS 상태
- **근거:** 쌓인 명령을 한꺼번에 수행하면 조회 명령에 남겨 둔 자원까지 쓰게 된다
- **검증:** 시험: 오래 걸리는 명령 세 개를 쌓으면 앞의 명령이 끝나기 전에 뒤의 명령이 수행되지 않는다

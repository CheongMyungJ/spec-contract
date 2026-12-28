# NVMe SSD 컨트롤러 펌웨어 요구사항

기준 규격은 NVMe 1.4c입니다. 현재 범위는 공통 규칙(예약된 비트, ASCII 문자열)과 네임스페이스 공유, 쓰기 캐시 설정, 명령과 완료 항목의 공통 형식(PRP, SGL, 상태 필드), I/O 명령의 공통 규칙과 Read, Verify, Compare, Write, Write Uncorrectable, Write Zeroes, Dataset Management, Flush, Admin 명령의 공통 규칙과 Abort, 펌웨어 갱신, 네임스페이스 관리, Format NVM, Device Self-test, 공장 진단, 비동기 이벤트, Get Features의 Select, Get Log Page와 기본 로그 페이지, 온도 보고, Sanitize, 네임스페이스 쓰기 보호, RPMB와 Device Configuration Block(쓰기 보호와 Boot Partition 보호), Security Send와 Security Receive, Get LBA Status, 컨트롤러 레지스터(활성화와 리셋, 셧다운, 큐의 포인터와 Doorbell, 인터럽트 마스크), 명령 중재, 컨트롤러의 종류와 관리 전용 컨트롤러, 인터럽트, Set Features의 공통 규칙과 Feature 01h~0Ch(전원 상태, 온도 문턱값, 오류 복구, 자율 전원 상태 전환 포함)과 0Dh 이후(Host Memory Buffer, 절전 중의 백그라운드 작업, 예측 지연과 Read Recovery Level, LBA 상태 정보, Endurance Group 경고 통지 포함), 고유 식별자, Keep Alive, 섀도 도어벨, NVM Set과 Endurance Group(예비 공간이 부족할 때의 유지 관리 쓰기 제한 포함), Directive와 Streams, Telemetry, ANA, 장애 표시등, Persistent Event Log와 Timestamp, 예약(Reservation), 초기화 순서와 I/O 큐의 생성, 삭제, 리셋, 갑작스러운 전원 차단 뒤의 활성화, Boot Partition 읽기, Controller Memory Buffer(CMB), Persistent Memory Region(PMR), PCI와 PCI Express 레지스터, 링크와 버스의 오류 처리, 오류 보고와 복구(CFS와 호스트의 회복 순서 포함), Identify 명령과 자료 구조(Identify Controller, Identify Namespace, 네임스페이스 식별 서술자, 각종 목록), 공급사 고유 정보의 UUID 선택, 그리고 가상화(SR-IOV, 부 컨트롤러, 자원 배정과 쓰기 처리량 나누기), 호스트 제어 온도 관리, 전력 관리(슬롯 전력 한도와 깨어난 직후의 전력 제한 포함)입니다.

## 목차

| 파일 | 내용 |
|---|---|
| [spec-conventions.md](spec-conventions.md) | 규격 준수, ASCII 문자열, 레지스터 표의 약어 |
| [controller-types.md](controller-types.md) | I/O 컨트롤러와 관리 전용 컨트롤러, 종류마다 지원하는 명령과 로그와 Feature, 관리 명령이 겹칠 때 기다리기 |
| [identify.md](identify.md) | Identify 명령의 CNS마다의 지원, NSID 검사, 네임스페이스 목록과 Controller List |
| [identify-namespace.md](identify-namespace.md) | Identify Namespace의 필드마다 보고할 값과 조건, LBA 형식, 공통 능력(NSID=FFFFFFFFh) |
| [namespace-io-hints.md](namespace-io-hints.md) | I/O 경계(NOIOB), 쓰기와 할당 해제의 권장 단위(NPWG, NPDG), NOWS |
| [write-hint-violation-log.md](write-hint-violation-log.md) | 권장 정렬과 크기에 맞지 않는 Write를 네임스페이스별로 따로 센 횟수(로그 D6h) |
| [format-nvm.md](format-nvm.md) | Format NVM 명령의 필드와 범위, 검사 순서, 시작 전에 I/O 기다리기와 예약 다시 검사하기, 여러 네임스페이스를 NSID 순서로 포맷하기와 실패, 지우는 방법(키 바꾸기와 블록 지우기) |
| [format-progress.md](format-progress.md) | 포맷 진행률(FPI)의 5% 단위 보고와 0이 되는 때, 끝까지 가지 못한 포맷, 포맷된 횟수(바이트 387:384)와 이전 횟수를 모른다는 표시(바이트 388) |
| [identify-controller.md](identify-controller.md) | Identify Controller의 필드마다 보고할 값과 조건, 리셋 없이 활성화한 펌웨어의 능력 값 |
| [identify-vendor-fields.md](identify-vendor-fields.md) | Identify Controller의 공급사 고유 필드: 복구에 걸린 시간, 쓰기 속도를 낮추는 이유, 활성화를 기다리는 펌웨어 |
| [power-states.md](power-states.md) | Power State Descriptor의 필드와 조건, ACTP 재기, power state 바꾸기(FID 02h), I/O가 남았을 때의 절전 요청, non-operational 상태와 그때의 백그라운드 작업 한도(NOPPME, FID 11h) |
| [power-limits.md](power-limits.md) | 슬롯 전력 한도(CSPLV, CSPLS)에 맞춰 실제 전력 낮추기, 한도가 너무 낮을 때의 I/O 중단, 절전에서 깨어난 뒤 50 ms의 60% 한도와 컨트롤러끼리 나누기 |
| [autonomous-power-state.md](autonomous-power-state.md) | 자율 전원 상태 전환(APST, FID 0Ch)의 전환 표, 유휴 시간 재기, 설정을 바꾼 뒤 다시 재기 |
| [controller-id.md](controller-id.md) | 컨트롤러 번호(CNTLID)에 포트와 Function 번호 넣기 |
| [virtualization.md](virtualization.md) | SR-IOV와 주 컨트롤러, 큐와 vector의 배정(큐는 4개씩), Virtualization Management 명령, 부 컨트롤러의 Online과 Offline, 치명적 오류가 나도 자원을 빼지 않기 |
| [secondary-controllers.md](secondary-controllers.md) | 부 컨트롤러의 최대 전송 크기(256 KiB), 지원하지 않는 명령과 기능, Sanitize |
| [secondary-offline.md](secondary-offline.md) | 하이퍼바이저가 부 컨트롤러를 Offline으로 내릴 때 가져온 쓰기를 매체에 기록하기, 저장된 Feature 값 지우기, 다른 이유로 Offline이 될 때와의 차이 |
| [secondary-write-share.md](secondary-write-share.md) | 부 컨트롤러 사이의 쓰기 처리량을 큐 자원 수에 비례해 나누기 |
| [secondary-allocation-log.md](secondary-allocation-log.md) | 주 컨트롤러가 리셋되기 전에 부 컨트롤러마다 배정되어 있던 자원의 기록(로그 D3h) |
| [identifiers.md](identifiers.md) | NVM Subsystem NQN, NGUID의 구성과 만든 횟수, 식별자를 다시 쓰지 않기 |
| [namespace-id-descriptors.md](namespace-id-descriptors.md) | 네임스페이스 식별 서술자(CNS 03h)의 형식과 조건과 순서, 전원 차단 뒤의 복구 중에 바로 반환하기 |
| [reserved-fields.md](reserved-fields.md) | 예약된 비트와 예약 값, Admin 명령별로 검사하는 비트, I/O 명령과의 차이, 반환 데이터와 레지스터의 예약 필드 |
| [command-format.md](command-format.md) | 명령 항목의 필드, CID와 PSDT, NSID를 쓰지 않는 명령, 메타데이터의 전송 방법과 MPTR |
| [command-id-conflict.md](command-id-conflict.md) | 끝나지 않은 명령과 CID가 겹친 명령의 중단과 완료 순서 |
| [data-pointer-check.md](data-pointer-check.md) | 오류가 겹칠 때 데이터 포인터의 순서, 최대 전송 크기(MDTS), PRP List와 SGL 세그먼트를 읽다가 타임아웃이 날 때 |
| [prp.md](prp.md) | PRP 항목과 PRP List, 정렬 검사, PRP1의 맨 아래 비트가 0이 아닐 때 |
| [sgl.md](sgl.md) | SGLS 값, SGL 서술자와 오류, 서술자 수 제한, Bit Bucket |
| [completion-entry.md](completion-entry.md) | CQE의 형식, Phase Tag, DNR과 CRD, 상태 코드 고르기 |
| [command-interrupted.md](command-interrupted.md) | Command Interrupted의 원인별 재시도 지연(CRDT1~3), 명령을 끝내는 때 |
| [internal-error.md](internal-error.md) | Internal Error의 횟수에 따른 비동기 이벤트 |
| [internal-error-limit.md](internal-error-limit.md) | 짧은 시간에 Internal Error가 16개 쌓이면 가져오기를 멈추고, 내부 상태를 캡처한 뒤 CFS 올리기 |
| [host-error-handling.md](host-error-handling.md) | 오류가 났을 때 호스트가 할 일: 큐 다시 만들기, 실패한 명령의 데이터 무시하기, CFS가 1일 때의 리셋 순서 |
| [command-common.md](command-common.md) | I/O 명령의 검사 순서, NSID 검사, 명령 처리 순서, 완료 통지, Limited Retry, sanitize 중의 동작 |
| [admin-commands.md](admin-commands.md) | Admin 명령의 지원 보고, I/O 큐와의 독립, 전송 방향, 오래 걸리는 작업 중의 조회 명령 |
| [get-log-page.md](get-log-page.md) | Get Log Page의 필드와 검사 순서, 로그의 범위와 크기, 로그 끝을 넘는 요청, LPA |
| [error-information-log.md](error-information-log.md) | Error Information 로그(LID 01h)의 항목을 만드는 때, 형식, Error Count, 지우기 |
| [error-history-log.md](error-history-log.md) | 지우기 전에 옮겨 둔 최근 오류 16개(로그 D5h의 앞부분) |
| [telemetry.md](telemetry.md) | Telemetry 로그(LID 07h, 08h), 캡처 중의 I/O 멈춤 한도, 스스로 캡처하는 원인과 횟수, 읽어 가지 않은 캡처를 덮어쓰지 않기와 치명적 원인(CFS)의 예외, 건너뛴 횟수 |
| [smart-log.md](smart-log.md) | SMART / Health Information 로그(LID 02h)의 필드, Critical Warning, 읽고 쓴 양의 계산 |
| [temperature-reporting.md](temperature-reporting.md) | 종합 온도의 계산, 온도 센서가 측정에 실패할 때 |
| [temperature-threshold.md](temperature-threshold.md) | 온도 문턱값(FID 04h)의 대상과 기본값, 두 문턱값이 너무 가까운 요청의 거절 |
| [thermal-management.md](thermal-management.md) | 호스트 제어 온도 관리(FID 10h), 고를 수 있는 온도의 범위(MNTMT, MXTMT) |
| [firmware-slot-log.md](firmware-slot-log.md) | Firmware Slot Information 로그(LID 03h) |
| [commands-supported-log.md](commands-supported-log.md) | Commands Supported and Effects 로그(LID 05h), 명령별 영향, 리셋 없이 활성화한 펌웨어의 새 명령 |
| [abort.md](abort.md) | 중단할 수 있는 명령, 데이터를 받기 시작한 Write, 아직 가져오지 않은 대상 기다리기, ACL |
| [async-event-request.md](async-event-request.md) | Asynchronous Event Request, 보내는 이벤트의 목록, 이벤트를 켜고 끄는 설정(FID 0Bh), 호스트의 처리 순서 |
| [async-event-reporting.md](async-event-reporting.md) | 쌓인 이벤트를 알리는 순서, 마지막 AER 남겨 두기, 보관과 합치기, 해소 |
| [async-event-merge-log.md](async-event-merge-log.md) | 같은 이벤트를 합친 횟수(로그 D4h) |
| [namespace-change-notice.md](namespace-change-notice.md) | 네임스페이스 변경 알림을 보내는 변화, 모아서 보내기, Changed Namespace List 로그(LID 04h), 목록을 일부만 읽었을 때 |
| [get-features.md](get-features.md) | Select 값마다 반환할 값, 저장된 값이 없을 때 |
| [set-features.md](set-features.md) | 검사 순서, NSID 규칙, 모든 네임스페이스에 한꺼번에 적용하기, 적용하는 때, 예약된 비트, 저장(SV), 저장된 값이 깨졌을 때, 잦은 저장 늦추기 |
| [host-memory-buffer.md](host-memory-buffer.md) | Host Memory Buffer(FID 0Dh): 켜고 끄기, 끄는 동안 새 쓰기 붙들기, 깨지거나 덮인 버퍼를 그만 쓰기 |
| [error-recovery.md](error-recovery.md) | 오류 복구 설정(FID 05h): DULBE 켜기, 명령 하나에 한 번만 재는 복구 시간 한도(TLER) |
| [lba-range-type.md](lba-range-type.md) | LBA Range Type(FID 03h)을 지원하지 않는 범위, 지원하게 되면 지킬 조건 |
| [keep-alive.md](keep-alive.md) | Keep Alive 타이머, 펌웨어 활성화와 포맷 중의 만료 미루기, 만료할 때의 캐시 기록과 CFS, 간격 로그 |
| [firmware-update.md](firmware-update.md) | Firmware Image Download와 Firmware Commit, 먼저 성공한 컨트롤러만 남기고 다른 컨트롤러의 조각 버리기, 슬롯 고르기, 활성화와 그 전의 알림과 유예 시간, Boot Partition 갱신 |
| [firmware-load-failure.md](firmware-load-failure.md) | 펌웨어 실행 실패의 기준, 이전 이미지로 돌아가기, 같은 슬롯에서 두 번 연달아 실패한 이미지 막기 |
| [device-self-test.md](device-self-test.md) | 점검 범위와 NSID, STC마다의 처리, 점검이 겹칠 때, 중단하는 조건(Format NVM 포함) |
| [device-self-test-progress.md](device-self-test-progress.md) | 점검에 걸리는 시간과 EDSTT, 명령 때문에 멈추기, 리셋과 전원 차단 뒤에 이어 하기 |
| [device-self-test-known-defect.md](device-self-test-known-defect.md) | 지난 extended에서 실패한 LBA의 1 GiB 구간부터 읽기, 위치의 저장과 삭제, 알리기 |
| [device-self-test-vendor.md](device-self-test-vendor.md) | 전원 차단 보호 회로와 DRAM만 보는 공급사 고유 자체 시험(STC=Eh) |
| [device-self-test-log.md](device-self-test-log.md) | Device Self-test 로그(LID 06h), 결과 코드, 시험 중의 최고 온도와 멈춘 횟수 |
| [factory-diagnostics.md](factory-diagnostics.md) | 공장 진단 명령(D4h~D7h)을 막는 조건 |
| [doorbell-buffer-config.md](doorbell-buffer-config.md) | 섀도 도어벨의 버퍼, EventIdx를 바꾸는 때, 레지스터 쓰기의 처리 |
| [namespace-management.md](namespace-management.md) | 네임스페이스 생성과 삭제, 할당 단위에 맞지 않는 크기, NSID 고르기, 삭제하다가 전원이 끊겼을 때 |
| [namespace-attachment.md](namespace-attachment.md) | 연결과 분리, 분리할 때 남은 I/O 마치기, 알림 |
| [shared-namespace.md](shared-namespace.md) | PCI Function, 공유 네임스페이스의 NSID와 원자성, 컨트롤러 사이의 순서 |
| [write-cache.md](write-cache.md) | VWC와 WCE(FID 06h), 캐시를 끈 컨트롤러가 있을 때, ANA Non-Optimized 경로일 때, 온도가 CCTEMP 이상일 때의 쓰기 완료 시점 |
| [namespace-capacity.md](namespace-capacity.md) | NSID 고유성, NSZE/NCAP/NUSE, 할당 표시, 용량이 부족할 때의 Write 완료 시점 |
| [nvm-sets.md](nvm-sets.md) | NVM Set과 Endurance Group의 구성, 네임스페이스의 위치, NVM Set을 지정하지 않은 생성에서 마모와 용량으로 고르기, NVM Set Identifier 검사, 보고하는 필드 |
| [nvm-set-read-latency.md](nvm-set-read-latency.md) | NVM Set의 Random 4 KiB Read Typical: 수명을 많이 쓴 뒤 최근 하루의 중앙값으로 갱신하기 |
| [sq-associations.md](sq-associations.md) | 제출 큐와 NVM Set의 연결(SQ Associations)을 지원하지 않는 범위, 지원하게 되면 지킬 조건 |
| [namespace-granularity-list.md](namespace-granularity-list.md) | Namespace Granularity List(CNS 16h)를 지원하지 않는 범위, 지원하게 되면 지킬 조건 |
| [uuid-selection.md](uuid-selection.md) | 공급사 고유 정보의 정의를 UUID로 고르기, UUID List(CNS 17h), UUID를 지정하지 않은 명령, 목록을 고치는 규칙과 펌웨어 활성화 |
| [endurance-group-log.md](endurance-group-log.md) | Endurance Group Information 로그(LID 09h), Critical Warning과 SMART 로그의 관계, 여러 NVM Set의 수명 사용률, 경고 통지 켜기(FID 18h)와 Endurance Group Event Aggregate 로그(LID 0Fh) |
| [low-spare-maintenance.md](low-spare-maintenance.md) | 예비 공간이 부족한 Endurance Group에서 garbage collection 같은 유지 관리 쓰기의 양 묶기, 묶지 않는 쓰기 |
| [predictable-latency.md](predictable-latency.md) | 예측 지연(Predictable Latency Mode)의 켜기(FID 13h)와 구간 바꾸기(FID 14h), 스스로 NDWIN으로 바꿀 때 먼저 받은 읽기 끝내기, DTWIN의 최대 지연 시간(T_dt), 구간에 들어갈 때의 추정값, 로그 0Ah와 0Bh, Read Recovery Level(FID 12h) |
| [ana.md](ana.md) | ANA 상태와 그룹(4개), 네임스페이스의 그룹 정하기, 지원 보고, Asymmetric Namespace Access 로그(LID 0Ch)와 이벤트, 빠졌다가 다시 나타난 그룹의 Change Count |
| [ana-transition.md](ana-transition.md) | ANA 상태를 바꾸는 절차: I/O를 기다린 뒤 ANA Change로 들어가기, 한 그룹씩 바꾸는 순서, 실패한 뒤 쉬기, 되살아난 컨트롤러를 600초 연속 문제없을 때까지 Non-Optimized로 두기, 네 번 실패한 경로를 Persistent Loss로 바꾸기 |
| [ana-commands.md](ana-commands.md) | ANA Change와 Persistent Loss에서의 I/O와 Admin 명령, 쓸 수 없는 Feature, 상태 코드 |
| [ana-host.md](ana-host.md) | ANA를 쓰는 호스트가 컨트롤러를 고르고 다시 보내는 방법(권장) |
| [persistent-event-log.md](persistent-event-log.md) | Persistent Event Log(LID 0Dh)의 지원, 대표 컨트롤러, header 형식, 읽기와 reporting context |
| [persistent-event-retention.md](persistent-event-retention.md) | 이벤트의 저장과 순서, 공간이 모자랄 때 지우는 순서, 전원 차단을 넘긴 이벤트, sanitize 뒤의 내용 |
| [persistent-event-types.md](persistent-event-types.md) | 스냅샷, 펌웨어, 시각, 리셋(보조 전원 값), 네임스페이스, 포맷, sanitize, 텔레메트리, 온도 이벤트의 조건과 형식 |
| [persistent-event-hardware-error.md](persistent-event-hardware-error.md) | 하드웨어 오류 이벤트의 코드와 형식, 잦은 오류 생략 |
| [persistent-event-set-feature.md](persistent-event-set-feature.md) | Set Feature 이벤트의 대상과 형식, 잦은 변경 모으기 |
| [persistent-event-vendor.md](persistent-event-vendor.md) | 공급사 고유 이벤트: 생략한 오류(0310h), 온도 초과 정리(0311h), 놓친 예약 알림(0312h), 스스로 닫은 스트림(0313h), RPMB 쓰기 카운터 만료 임박(0314h), 장치 구성 변경(0315h) |
| [timestamp.md](timestamp.md) | Timestamp 기능(FID 0Eh)의 형식, 리셋이 짧을 때와 길 때의 유지, 공급사 고유 로그에 남기는 시각 |
| [lba-status-log.md](lba-status-log.md) | LBA 상태 정보: 의심 블록 추적과 추적 목록이 찼을 때, 보고 간격(FID 15h), 알림 이벤트와 두 배로 올리는 문턱값, 로그(LID 0Eh) |
| [get-lba-status.md](get-lba-status.md) | Get LBA Status 명령: 필드와 검사 순서, ATYPE마다의 동작, 스캔이 겹칠 때, 반환 데이터 |
| [reservation.md](reservation.md) | 예약의 지원 보고, Host Identifier(FID 81h), 종류와 접근 제한, 공급사 고유 명령의 충돌 판단, 풀리는 때와 알림, 전원과 리셋(FID 83h) |
| [reservation-commands.md](reservation-commands.md) | Reservation Register, Acquire(빼앗기, 중단할 대상과 완료 시점, 빼앗긴 호스트가 멈췄을 때의 10초 한도), Release, Report의 필드와 결과, 검사와 변경의 순서, Preempt and Abort 중에 온 예약 명령 미루기, Report 항목의 순서(보유자 먼저) |
| [reservation-write-wait.md](reservation-write-wait.md) | 등록 해제와 새 예약 전에 모든 컨트롤러의 먼저 보낸 쓰기 기다리기, 나중에 온 쓰기 붙들기, 한도 |
| [reservation-ignore-key-log.md](reservation-ignore-key-log.md) | IEKEY=1로 등록을 바꾼 호스트, 시각, 네임스페이스의 기록(로그 C7h) |
| [reservation-conflict-limit.md](reservation-conflict-limit.md) | 되풀이되는 예약 충돌의 Error Information 로그 제한, 네임스페이스별 충돌 횟수(로그 D5h의 뒷부분) |
| [reservation-notification.md](reservation-notification.md) | Reservation Notification 로그(LID 80h), 명령 완료 앞뒤로 알림을 만드는 순서, 마스크(FID 82h), 대기열이 꽉 찼을 때, Host Identifier가 바뀔 때 버리기, 이벤트 |
| [fault-indicator.md](fault-indicator.md) | 장애 표시등을 켜 두거나 깜빡이는 조건 |
| [atomicity.md](atomicity.md) | 원자성 필드의 값 조건, 원자 쓰기, 원자성을 다시 켤 때(FID 0Ah) 남은 쓰기 기다리기, 전원이 끊긴 쓰기의 결과, 쓰기 후 읽기 |
| [read-verify.md](read-verify.md) | Read, 보호 정보 오류가 난 블록 앞까지만 보내기, 읽지 못한 블록을 BDh로 채우고 나머지는 모두 보내기, 메타데이터를 따로 받는 Read의 전송 순서, 매체 오류의 DNR, 복구 한도나 Read Recovery Level 15로 실패한 블록의 백그라운드 복구 |
| [verify.md](verify.md) | Verify: 불량 블록이 있어도 끝까지 검사하고 추적 목록에 넣기, 상태 고르기 |
| [write.md](write.md) | Write의 필드, 완료하는 때, 보호 정보 넣기, Directive |
| [directives.md](directives.md) | Directive Send와 Directive Receive의 필드와 검사, Identify Directive, 호스트와 네임스페이스마다의 켜짐 상태, Write의 DTYPE과 DSPEC |
| [streams.md](streams.md) | Streams의 전용 자원과 공용 자원, Return Parameters(SWS 64 KiB, SGS 192 MiB), Get Status, Allocate Resources와 모자랄 때 절반만 주기 |
| [stream-lifecycle.md](stream-lifecycle.md) | 스트림을 열고 닫기, 자원이 모자랄 때 닫을 것 고르기와 횟수 세기, Release Identifier의 캐시 기록, Release Resources, Streams 끄기, 포맷 등으로 한꺼번에 해제하기 |
| [write-uncorrectable.md](write-uncorrectable.md) | Write Uncorrectable: 표시를 매체에 기록한 뒤 완료하기, 표시의 유지와 해제, 표시된 블록을 읽었을 때의 보고 |
| [write-zeroes.md](write-zeroes.md) | Write Zeroes: DEAC에 따른 할당 상태와 읽기 값, 보호 정보 |
| [compare-and-write.md](compare-and-write.md) | Compare, Compare and Write 결합 명령의 형식 검사와 결과, Abort, 오류 로그 제외, 컨트롤러 간 순서 |
| [protection-information.md](protection-information.md) | 보호 정보 검사, ILBRT/EILBRT가 틀렸을 때와 Type 3, 오류 우선순위, 검사를 건너뛴 블록 수(로그 DBh) |
| [dataset-management.md](dataset-management.md) | 속성 힌트, IDR 미리 읽기, NPDG 단위로만 하는 할당 해제, 해제된 블록의 읽기 값 |
| [flush.md](flush.md) | Flush 동작, 겹친 Flush 모아 처리하기 |
| [sanitize-command.md](sanitize-command.md) | Sanitize 명령의 필드, 거절 조건과 순서, 높은 온도, 시작 전에 I/O 기다리기와 예약 다시 검사하기 |
| [sanitize-operation.md](sanitize-operation.md) | sanitize 진행 중과 실패 상태의 명령 제한, Sanitize Status 로그와 예상 시간 갱신, 완료 이벤트, 회복 |
| [sanitize-resume.md](sanitize-resume.md) | 전원 차단과 리셋 뒤에 sanitize 이어서 하기, 진행률이 줄어드는 한도(SPROG 656), 비휘발성으로 저장할 상태 |
| [sanitize-bad-blocks.md](sanitize-bad-blocks.md) | Block Erase에서 지워지지 않는 블록을 영구히 빼고 계속하기, 64개 한도, 뺀 블록에 접근 막기 |
| [sanitize-thermal-pause.md](sanitize-thermal-pause.md) | sanitize 중에 온도가 높으면 멈췄다가 이어서 하기, 식지 않을 때 |
| [sanitize-indicator.md](sanitize-indicator.md) | sanitize의 진행 중과 실패를 활동 표시등으로 구분하기 |
| [write-protection-state.md](write-protection-state.md) | 쓰기 보호 상태, Set Features로 바꾸는 절차, 먼저 가져온 쓰기 마치기, 전환 전체의 10초 한도, 상태 보고 |
| [write-protection-commands.md](write-protection-commands.md) | 보호된 네임스페이스에서 허용하거나 중단하는 명령, Error Information 로그 제한 |
| [media-write-block.md](media-write-block.md) | 매체 문제로 쓰기를 막는 조건, 전원을 껐다 켤 때만 푸는 조건, 막힌 동안의 명령과 보고 |
| [permanent-protection-scan.md](permanent-protection-scan.md) | 영구 보호된 데이터의 주기 점검과 옮겨 적기 |
| [security-commands.md](security-commands.md) | Security Send와 Security Receive: 지원하는 프로토콜, 검사 순서, SECP=00h, 처리 중인 Send 기다리기 |
| [rpmb.md](rpmb.md) | RPMB target과 키를 넣는 순서, 명령과 데이터 형식, Address와 Sector Count, 쓰기와 읽기의 검사 순서와 Result, 실패한 응답, 호스트가 지키는 전제, Device Configuration Block(영구 보호 허용, Boot Partition 잠금), 인증 실패가 거듭될 때의 지연, 매체가 읽기 전용일 때의 쓰기, 쓰는 중인 Boot Partition 잠그기 |
| [controller-registers.md](controller-registers.md) | 레지스터 접근 방법과 목록, CAP, CC, CSTS, NSSR의 값과 쓰기 규칙 |
| [controller-enable-reset.md](controller-enable-reset.md) | CC.EN과 CSTS.RDY, Controller Reset, 리셋이 끝나기 전에 다시 켤 때, CAP.TO |
| [initialization.md](initialization.md) | 호스트의 초기화 순서, 리셋 뒤 다시 시작하기, I/O 큐 수, Software Progress Marker, 부팅 실패가 되풀이될 때의 캡처 |
| [power-loss-recovery.md](power-loss-recovery.md) | 갑자기 전원이 끊긴 뒤의 위치 정보 복구, 먼저 올리는 RDY, 복구 중의 Namespace Not Ready |
| [shutdown.md](shutdown.md) | 셧다운 알림(CC.SHN), 남은 명령을 잠깐 더 처리하고 버리기, 셧다운 중의 Admin 명령, 걸리는 시간과 RTD3E, EN을 끄면서 알림이 올 때의 캐시 기록과 RDY |
| [power-loss-protection.md](power-loss-protection.md) | 첫 활성화에서 보호 회로의 충전 기다리기, Critical Warning, 고장 중의 동작 |
| [queues-and-doorbells.md](queues-and-doorbells.md) | Admin Queue, I/O 큐의 항목 크기, Doorbell 쓰기와 읽기 |
| [queue-creation.md](queue-creation.md) | I/O 큐를 만드는 명령의 필드와 검사 순서, interrupt vector, 다른 큐와 메모리가 겹칠 때, 셧다운 중의 거절 |
| [queue-pointers.md](queue-pointers.md) | Head와 Tail 옮기기, 큐 끝에서 처음으로 돌아가기, Full과 Empty 판단 |
| [completion-queue-full.md](completion-queue-full.md) | Completion Queue가 꽉 찼을 때 CQE 미루기, 명령 가져오기를 멈추고 다시 시작하는 조건, CQE를 올리기 전의 쓰기 결과 |
| [invalid-doorbell.md](invalid-doorbell.md) | 잘못된 Doorbell 값의 판정, 비동기 이벤트, 오류가 난 Submission Queue 멈추기 |
| [arbitration.md](arbitration.md) | Round Robin과 WRR, 한 차례의 한도, 결합 명령 미루기, 새로 만든 큐, 가중치 변경 |
| [queue-reset.md](queue-reset.md) | I/O 큐 삭제와 다시 만들기, 가져온 명령의 중단과 CQE, 병합으로 못 보낸 인터럽트, 만들고 지우는 순서 |
| [interrupt-mask.md](interrupt-mask.md) | INTMS, INTMC, MSI-X를 쓸 때의 잘못된 쓰기 |
| [interrupts.md](interrupts.md) | 핀과 MSI의 인터럽트 조건, 병합(FID 08h, 09h), 매체 오류를 바로 알리기, 큐가 없어진 vector의 CD 되돌리기, 가벼운 부하에서 바로 보내기, MSI-X의 밀린 인터럽트 순서, 한 번 더 보내기 |
| [boot-partition.md](boot-partition.md) | BPINFO, BPRSEL, BPMBL, Boot Partition 읽기, 읽다가 실패했을 때의 버퍼 |
| [cmb-registers.md](cmb-registers.md) | CMBLOC, CMBSZ, CMBMSC, CMBSTS, CMB 주소, 켠 뒤의 내용 |
| [cmb-use.md](cmb-use.md) | 큐, PRP List/SGL, 데이터를 CMB에 둘 때의 조건, 처리 중의 주소 변경, 메모리 오류 |
| [pmr-registers.md](pmr-registers.md) | PMRCAP 등 PMR 레지스터, PMR 주소, 명령에서 PMR을 쓰는 조건 |
| [pmr-operation.md](pmr-operation.md) | PMR 켜고 끄기, 저장과 복원, 탄력 버퍼와 write barrier, 영속의 기준 |
| [pci-header.md](pci-header.md) | PCI 헤더(CMD, STS, Class Code, BAR, BIST 등), capability 목록, PCI Power Management |
| [pci-interrupt-capabilities.md](pci-interrupt-capabilities.md) | MSI와 MSI-X 레지스터, 인터럽트 방식의 선택, MSI-X 표와 PBA의 위치 |
| [pci-express-capability.md](pci-express-capability.md) | PCI Express Capability의 값, 요청과 payload의 크기 한도, Completion Timeout 설정 |
| [bus-master-disable.md](bus-master-disable.md) | Bus Master가 꺼졌을 때 명령을 들고 있다가 이어서 하기, 오래 꺼지면 CFS, D3hot |
| [function-level-reset.md](function-level-reset.md) | Function Level Reset, 다른 컨트롤러의 I/O에 영향을 주지 않는 조건 |
| [link-speed-reduction.md](link-speed-reduction.md) | 정정된 링크 오류가 쌓일 때 링크 속도 낮추기와 유지 |
| [host-memory-read.md](host-memory-read.md) | 제출 큐 항목을 가져오는 요청의 크기, 명령 데이터 읽기의 타임아웃 재시도 |

## 읽는 법

- "~한다", "~해야 한다"는 필수(shall)입니다. "권장"은 should, "할 수 있다"는 may입니다.
- `[6.7.1.1]`은 근거가 되는 규격 절 번호입니다. `[제품]`은 규격에 없는 우리 제품의 규칙입니다.
- `[결정]`은 제품 담당자가 따로 정하지 않고 맡긴 사항이라 요구사항을 쓰면서 정한 것입니다. 이대로 구현하되, 바꿀 이유가 있으면 이 문서를 먼저 고칩니다.
- **확인 필요**는 제품 담당자의 답을 기다리는 사항입니다. 적힌 임시 값이나 동작으로 구현하되 쉽게 바꿀 수 있게 하고, 답을 받으면 이 표시를 지웁니다.
- `0's based` 필드는 저장된 값에 1을 더한 것이 실제 개수입니다.

## 상태 코드

| 이름 | SCT | SC |
|---|---|---|
| Successful Completion | 0h | 00h |
| Invalid Command Opcode | 0h | 01h |
| Invalid Field in Command | 0h | 02h |
| Command ID Conflict | 0h | 03h |
| Data Transfer Error | 0h | 04h |
| Commands Aborted due to Power Loss Notification | 0h | 05h |
| Internal Error | 0h | 06h |
| Command Abort Requested | 0h | 07h |
| Command Aborted due to SQ Deletion | 0h | 08h |
| Command Aborted due to Failed Fused Command | 0h | 09h |
| Command Aborted due to Missing Fused Command | 0h | 0Ah |
| Invalid Namespace or Format | 0h | 0Bh |
| Command Sequence Error | 0h | 0Ch |
| Invalid SGL Segment Descriptor | 0h | 0Dh |
| Invalid Number of SGL Descriptors | 0h | 0Eh |
| Data SGL Length Invalid | 0h | 0Fh |
| Metadata SGL Length Invalid | 0h | 10h |
| SGL Descriptor Type Invalid | 0h | 11h |
| Invalid Use of Controller Memory Buffer | 0h | 12h |
| PRP Offset Invalid | 0h | 13h |
| Atomic Write Unit Exceeded | 0h | 14h |
| Operation Denied | 0h | 15h |
| Keep Alive Timer Expired | 0h | 19h |
| Keep Alive Timeout Invalid | 0h | 1Ah |
| Host Identifier Inconsistent Format | 0h | 18h |
| Command Aborted due to Preempt and Abort | 0h | 1Bh |
| Sanitize Failed | 0h | 1Ch |
| Sanitize In Progress | 0h | 1Dh |
| Command Not Supported for Queue in CMB | 0h | 1Fh |
| Namespace is Write Protected | 0h | 20h |
| Command Interrupted | 0h | 21h |
| LBA Out of Range | 0h | 80h |
| Capacity Exceeded | 0h | 81h |
| Namespace Not Ready | 0h | 82h |
| Reservation Conflict | 0h | 83h |
| Format In Progress | 0h | 84h |
| Completion Queue Invalid | 1h | 00h |
| Invalid Queue Identifier | 1h | 01h |
| Invalid Queue Size | 1h | 02h |
| Abort Command Limit Exceeded | 1h | 03h |
| Asynchronous Event Request Limit Exceeded | 1h | 05h |
| Invalid Firmware Slot | 1h | 06h |
| Invalid Firmware Image | 1h | 07h |
| Invalid Interrupt Vector | 1h | 08h |
| Invalid Log Page | 1h | 09h |
| Invalid Format | 1h | 0Ah |
| Firmware Activation Requires Conventional Reset | 1h | 0Bh |
| Invalid Queue Deletion | 1h | 0Ch |
| Feature Identifier Not Saveable | 1h | 0Dh |
| Feature Not Changeable | 1h | 0Eh |
| Feature Not Namespace Specific | 1h | 0Fh |
| Firmware Activation Requires NVM Subsystem Reset | 1h | 10h |
| Firmware Activation Requires Controller Level Reset | 1h | 11h |
| Firmware Activation Requires Maximum Time Violation | 1h | 12h |
| Firmware Activation Prohibited | 1h | 13h |
| Overlapping Range | 1h | 14h |
| Namespace Insufficient Capacity | 1h | 15h |
| Namespace Identifier Unavailable | 1h | 16h |
| Namespace Already Attached | 1h | 18h |
| Namespace Is Private | 1h | 19h |
| Namespace Not Attached | 1h | 1Ah |
| Controller List Invalid | 1h | 1Ch |
| Device Self-test in Progress | 1h | 1Dh |
| Boot Partition Write Prohibited | 1h | 1Eh |
| Invalid Controller Identifier | 1h | 1Fh |
| Invalid Secondary Controller State | 1h | 20h |
| Invalid Number of Controller Resources | 1h | 21h |
| Invalid Resource Identifier | 1h | 22h |
| Sanitize Prohibited While Persistent Memory Region is Enabled | 1h | 23h |
| 높은 온도로 Sanitize 거절 `[제품]` | 1h | C5h |
| ANA Group Identifier Invalid | 1h | 24h |
| ANA Attach Failed | 1h | 25h |
| Stream Resource Allocation Failed | 1h | 7Fh |
| Conflicting Attributes | 1h | 80h |
| Invalid Protection Information | 1h | 81h |
| Attempted Write to Read Only Range | 1h | 82h |
| Write Fault | 2h | 80h |
| Unrecovered Read Error | 2h | 81h |
| End-to-end Guard Check Error | 2h | 82h |
| End-to-end Application Tag Check Error | 2h | 83h |
| End-to-end Reference Tag Check Error | 2h | 84h |
| Compare Failure | 2h | 85h |
| Access Denied | 2h | 86h |
| Deallocated or Unwritten Logical Block | 2h | 87h |
| Asymmetric Access Persistent Loss | 3h | 01h |
| Asymmetric Access Inaccessible (쓰지 않음) | 3h | 02h |
| Asymmetric Access Transition | 3h | 03h |

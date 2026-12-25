<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# NVMe Base Specification 1.4c 정제 Spec

NVM Express Base Specification 1.4c(2021-03-09)의 규범 문장을 하나씩 요청문으로 보고 정제한 요구사항과 계약입니다. 원문 문장은 저장소에 넣지 않고 절, 쪽, 해시로만 가리킵니다. 원문 저작권: © 2007 to 2021 NVM Express, Inc. ALL RIGHTS RESERVED.

**판정: 합격** · 사람 확인 필요: 해석 결정 97건 · [검증 보고서](verification.md) · [신호 사전](dictionary.md) · [추적표](traceability.csv)

| Spec | 제목 | 요구사항 | 계약 있음 | 상태 |
|---|---|---:|---:|---|
| [NVME-REG](specs/NVME-REG.md) | 컨트롤러 레지스터 | 43 | 39 | active |
| [NVME-MEM](specs/NVME-MEM.md) | 부트 파티션, CMB, PMR 레지스터와 사용 조건 | 55 | 51 | active |
| [NVME-INIT](specs/NVME-INIT.md) | 리셋, 초기화, 셧다운 | 38 | 29 | active |
| [NVME-ARB](specs/NVME-ARB.md) | NVM Set과 결합 명령과 중재 | 18 | 17 | active |
| [NVME-CMD](specs/NVME-CMD.md) | 명령과 완료 항목의 공통 형식 | 62 | 62 | active |
| [NVME-GEN](specs/NVME-GEN.md) | 공통 규칙과 네임스페이스 공유 | 15 | 13 | active |
| [NVME-PCI](specs/NVME-PCI.md) | PCI Express 레지스터 | 35 | 35 | active |
| [NVME-QUE](specs/NVME-QUE.md) | 제출 큐와 완료 큐의 포인터와 순서 | 11 | 11 | active |
| [NVME-ADM](specs/NVME-ADM.md) | Admin 명령 | 74 | 74 | active |
| [NVME-AER](specs/NVME-AER.md) | 비동기 이벤트 요청과 처리 | 32 | 31 | active |
| [NVME-EXE](specs/NVME-EXE.md) | 컨트롤러 구조와 공통 동작 | 103 | 103 | active |
| [NVME-IOQ](specs/NVME-IOQ.md) | I/O 큐 생성과 삭제 명령 | 30 | 30 | active |
| [NVME-LOG](specs/NVME-LOG.md) | Get Log Page 명령과 기본 로그 페이지 | 48 | 47 | active |
| [NVME-LGA](specs/NVME-LGA.md) | Telemetry, Endurance Group, 예측 지연, ANA 로그 페이지 | 39 | 37 | active |
| [NVME-LGB](specs/NVME-LGB.md) | Persistent Event Log, LBA 상태, 예약 알림, Sanitize 로그 | 83 | 81 | active |
| [NVME-DST](specs/NVME-DST.md) | 자체 시험의 진행과 중단 | 18 | 18 | active |
| [NVME-IDC](specs/NVME-IDC.md) | Identify Controller 자료 구조 | 78 | 77 | active |
| [NVME-IDL](specs/NVME-IDL.md) | 그 밖의 Identify 자료 구조 | 18 | 18 | active |
| [NVME-IDN](specs/NVME-IDN.md) | Identify 명령과 Identify Namespace 자료 구조 | 48 | 48 | active |
| [NVME-NSM](specs/NVME-NSM.md) | 네임스페이스 관리 | 6 | 6 | active |
| [NVME-FEA](specs/NVME-FEA.md) | Set Features 공통 규칙과 기능 01h~0Ch | 77 | 76 | active |
| [NVME-FEB](specs/NVME-FEB.md) | 기능 0Dh 이후의 Set Features | 92 | 91 | active |
| [NVME-PWR](specs/NVME-PWR.md) | 전력 관리 | 33 | 33 | active |
| [NVME-FMT](specs/NVME-FMT.md) | Format NVM 명령 | 25 | 25 | active |
| [NVME-SNC](specs/NVME-SNC.md) | Sanitize 명령 | 25 | 25 | active |
| [NVME-SEC](specs/NVME-SEC.md) | Security Send와 Receive 그리고 Get LBA Status | 22 | 22 | active |
| [NVME-IOC](specs/NVME-IOC.md) | NVM Command Set의 공통 규칙과 읽기·비교·할당 해제·Flush | 77 | 77 | active |
| [NVME-IOD](specs/NVME-IOD.md) | 예약 명령과 Verify·Write·Write Uncorrectable·Write Zeroes | 35 | 35 | active |
| [NVME-DIR](specs/NVME-DIR.md) | 지시어와 스트림 | 49 | 49 | active |
| [NVME-FTB](specs/NVME-FTB.md) | Host Memory Buffer, 부트 파티션, Telemetry, 읽기 복구 수준 | 22 | 18 | active |
| [NVME-FWU](specs/NVME-FWU.md) | 펌웨어 갱신 | 27 | 27 | active |
| [NVME-PIN](specs/NVME-PIN.md) | 메타데이터와 보호 정보 | 8 | 8 | active |
| [NVME-RPMB](specs/NVME-RPMB.md) | 재전송 방지 메모리 블록 | 48 | 47 | active |
| [NVME-RSVCMD](specs/NVME-RSVCMD.md) | 예약 명령의 상태 전이 | 44 | 44 | active |
| [NVME-RSV](specs/NVME-RSV.md) | 예약의 지원과 명령별 충돌 | 23 | 22 | active |
| [NVME-SOP](specs/NVME-SOP.md) | Sanitize 작업 | 31 | 28 | active |
| [NVME-VRT](specs/NVME-VRT.md) | 가상화 기능 | 40 | 38 | active |
| [NVME-ANA](specs/NVME-ANA.md) | 비대칭 네임스페이스 접근 보고 | 46 | 46 | active |
| [NVME-EGN](specs/NVME-EGN.md) | Endurance Group과 Predictable Latency Mode | 21 | 20 | active |
| [NVME-FTC](specs/NVME-FTC.md) | LBA 상태와 제출 큐 연결과 공급사 고유 정보의 UUID와 I/O 크기 권고 | 40 | 40 | active |
| [NVME-PLT](specs/NVME-PLT.md) | 오류 보고와 복구 | 15 | 15 | active |
| [NVME-WPR](specs/NVME-WPR.md) | 네임스페이스 쓰기 보호 | 18 | 18 | active |

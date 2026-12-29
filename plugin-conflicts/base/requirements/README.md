# NVMe 컨트롤러 요구사항

장마다 파일 하나입니다.

| 장 | 제목 | 요구사항 수 |
|---|---|---:|
| [NVME-ADC](NVME-ADC.md) | 제품의 Admin 명령 지원 보고와 오래 걸리는 명령 | 7 |
| [NVME-ADM](NVME-ADM.md) | Admin 명령 | 74 |
| [NVME-AEC](NVME-AEC.md) | 비동기 이벤트의 설정과 발생 | 18 |
| [NVME-AER](NVME-AER.md) | 비동기 이벤트 요청과 처리 | 32 |
| [NVME-ANA](NVME-ANA.md) | 비대칭 네임스페이스 접근 보고 | 46 |
| [NVME-ANC](NVME-ANC.md) | ANA 상태마다의 명령 처리 | 11 |
| [NVME-ANT](NVME-ANT.md) | ANA 상태 전이의 실패와 ANA Persistent Loss | 11 |
| [NVME-ARB](NVME-ARB.md) | NVM Set과 결합 명령과 중재 | 18 |
| [NVME-CMD](NVME-CMD.md) | 명령과 완료 항목의 공통 형식 | 62 |
| [NVME-CQF](NVME-CQF.md) | 완료 큐에 자리가 없을 때의 밀린 명령 | 13 |
| [NVME-CTT](NVME-CTT.md) | 제품의 컨트롤러 종류별 지원과 관리 명령의 겹침 | 7 |
| [NVME-DIR](NVME-DIR.md) | 지시어와 스트림 | 49 |
| [NVME-DST](NVME-DST.md) | 자체 시험의 진행과 중단 | 18 |
| [NVME-EGN](NVME-EGN.md) | Endurance Group과 Predictable Latency Mode | 21 |
| [NVME-EXE](NVME-EXE.md) | 컨트롤러 구조와 공통 동작 | 103 |
| [NVME-FEA](NVME-FEA.md) | Set Features 공통 규칙과 기능 01h~0Ch | 77 |
| [NVME-FEB](NVME-FEB.md) | 기능 0Dh 이후의 Set Features | 92 |
| [NVME-FMT](NVME-FMT.md) | Format NVM 명령 | 25 |
| [NVME-FTB](NVME-FTB.md) | Host Memory Buffer, 부트 파티션, Telemetry, 읽기 복구 수준 | 22 |
| [NVME-FTC](NVME-FTC.md) | LBA 상태와 제출 큐 연결과 공급사 고유 정보의 UUID와 I/O 크기 권고 | 40 |
| [NVME-FWU](NVME-FWU.md) | 펌웨어 갱신 | 27 |
| [NVME-GEN](NVME-GEN.md) | 공통 규칙과 네임스페이스 공유 | 15 |
| [NVME-IDC](NVME-IDC.md) | Identify Controller 자료 구조 | 78 |
| [NVME-IDL](NVME-IDL.md) | 그 밖의 Identify 자료 구조 | 18 |
| [NVME-IDN](NVME-IDN.md) | Identify 명령과 Identify Namespace 자료 구조 | 48 |
| [NVME-IEL](NVME-IEL.md) | 제품의 Internal Error 한도와 치명 상태 | 9 |
| [NVME-IER](NVME-IER.md) | 제품의 Internal Error 횟수와 비동기 이벤트 | 10 |
| [NVME-INIT](NVME-INIT.md) | 리셋, 초기화, 셧다운 | 38 |
| [NVME-IOC](NVME-IOC.md) | NVM Command Set의 공통 규칙과 읽기·비교·할당 해제·Flush | 77 |
| [NVME-IOD](NVME-IOD.md) | 예약 명령과 Verify·Write·Write Uncorrectable·Write Zeroes | 35 |
| [NVME-IOQ](NVME-IOQ.md) | I/O 큐 생성과 삭제 명령 | 30 |
| [NVME-LGA](NVME-LGA.md) | Telemetry, Endurance Group, 예측 지연, ANA 로그 페이지 | 39 |
| [NVME-LGB](NVME-LGB.md) | Persistent Event Log, LBA 상태, 예약 알림, Sanitize 로그 | 83 |
| [NVME-LOG](NVME-LOG.md) | Get Log Page 명령과 기본 로그 페이지 | 48 |
| [NVME-MEM](NVME-MEM.md) | 부트 파티션, CMB, PMR 레지스터와 사용 조건 | 55 |
| [NVME-NAT](NVME-NAT.md) | 제품의 네임스페이스 연결과 분리 | 15 |
| [NVME-NMG](NVME-NMG.md) | 제품의 네임스페이스 생성 용량과 삭제의 확정 | 14 |
| [NVME-NSM](NVME-NSM.md) | 네임스페이스 관리 | 6 |
| [NVME-PCI](NVME-PCI.md) | PCI Express 레지스터 | 35 |
| [NVME-PER](NVME-PER.md) | 제품의 Persistent Event 보관과 순서 | 4 |
| [NVME-PET](NVME-PET.md) | 제품의 Persistent Event 기록 조건과 데이터 | 11 |
| [NVME-PIN](NVME-PIN.md) | 메타데이터와 보호 정보 | 8 |
| [NVME-PLR](NVME-PLR.md) | 전원 차단 뒤의 위치 정보 복구 | 22 |
| [NVME-PLT](NVME-PLT.md) | 오류 보고와 복구 | 15 |
| [NVME-PST](NVME-PST.md) | 제품의 전력 상태 보고와 비동작 상태로의 전환 | 9 |
| [NVME-PWR](NVME-PWR.md) | 전력 관리 | 33 |
| [NVME-QUE](NVME-QUE.md) | 제출 큐와 완료 큐의 포인터와 순서 | 11 |
| [NVME-REG](NVME-REG.md) | 컨트롤러 레지스터 | 43 |
| [NVME-RPMB](NVME-RPMB.md) | 재전송 방지 메모리 블록 | 48 |
| [NVME-RSV](NVME-RSV.md) | 예약의 지원과 명령별 충돌 | 23 |
| [NVME-RSVCMD](NVME-RSVCMD.md) | 예약 명령의 상태 전이 | 44 |
| [NVME-RWW](NVME-RWW.md) | 먼저 보낸 쓰기를 기다리는 예약 명령 | 15 |
| [NVME-SEC](NVME-SEC.md) | Security Send와 Receive 그리고 Get LBA Status | 22 |
| [NVME-SNC](NVME-SNC.md) | Sanitize 명령 | 25 |
| [NVME-SNS](NVME-SNS.md) | 제품의 Sanitize 거절과 시작 전의 보류 | 13 |
| [NVME-SOP](NVME-SOP.md) | Sanitize 작업 | 31 |
| [NVME-STL](NVME-STL.md) | 제품의 Streams 끄기 한도와 포맷에서의 자원 유지 | 7 |
| [NVME-STP](NVME-STP.md) | Sanitize 중의 온도와 멈춤 | 8 |
| [NVME-TEL](NVME-TEL.md) | 제품의 Telemetry 캡처와 유지 | 25 |
| [NVME-THM](NVME-THM.md) | 호스트 제어 온도 관리의 보고 | 3 |
| [NVME-TMP](NVME-TMP.md) | 온도 측정과 종합 온도 | 6 |
| [NVME-VRT](NVME-VRT.md) | 가상화 기능 | 40 |
| [NVME-WPR](NVME-WPR.md) | 네임스페이스 쓰기 보호 | 18 |
| [NVME-WPT](NVME-WPT.md) | 제품의 쓰기 보호 상태 변경 | 21 |

<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# 신호 사전

계약에 쓰이는 이름은 모두 여기서 한 번만 정의합니다.

값은 한 단계(레지스터 접근 하나, 명령 하나의 처리, 리셋 같은 사건 하나)가 끝났을 때의 값이고 `pre(x)`는 직전 단계의 값입니다. '대상 …'이나 '살펴보는 …'은 임의로 고른 하나를 뜻하며 단계가 지나도 같은 것을 가리킵니다. 그래서 그렇게 쓴 계약은 모든 대상에서 성립합니다.

## 소유자: cfg

| 이름 | 형 | 설명 | 출처 |
|---|---|---|---|
| `AE.Kind` | AeKind | 살펴보는 이벤트의 유형 |  |
| `AE.Watch` | AeEvent | 살펴보는 이벤트 하나. 임의의 값이므로 이 값으로 쓴 계약은 모든 이벤트에서 성립한다 |  |
| `BIST.BC` | bool | BIST 기능이 있음을 알리는 비트 7 | Figure 19 |
| `BLK.LBA` | 0..18446744073709551615 blocks | 살펴보는 논리 블록의 주소 (임의로 고른 하나) |  |
| `BPINFO.BPSZ` | 0..32767 | 부트 파티션 하나의 크기 (128KiB 단위) | Figure 86 |
| `Bar.OtherAt` | 0..4294967295 bytes | 그 레지스터나 자료 구조에 속한 임의의 바이트가 BAR 시작 주소에서 떨어진 오프셋 |  |
| `Bar.OtherBir` | 0..7 | MSI-X Table과 PBA가 아닌 임의의 레지스터나 자료 구조가 놓인 BAR의 번호 |  |
| `Blk.NvmSet` | 0..65535 | 대상 네임스페이스에 속한 임의의 논리 블록이 저장되는 NVM Set의 번호 |  |
| `CAP.AMS_VS` | bool | 공급사 고유 중재 지원 | Figure 69 |
| `CAP.AMS_WRR` | bool | Weighted Round Robin 중재 지원 | Figure 69 |
| `CAP.CMBS` | bool | CMB 지원 표시 | Figure 69 |
| `CAP.CQR` | bool | I/O 큐가 물리적으로 연속이어야 함을 알림 | Figure 69 |
| `CAP.CSS_AdminOnly` | bool | I/O 명령 집합을 지원하지 않음 (CAP.CSS 비트 44) | Figure 69 |
| `CAP.CSS_NVM` | bool | NVM Command Set 지원 (CAP.CSS 비트 37) | Figure 69 |
| `CAP.DSTRD` | 0..15 | Doorbell Stride. Doorbell 사이의 간격은 2의 (2 + DSTRD) 거듭제곱 바이트 | Figure 69 |
| `CAP.MPSMAX` | 0..15 | 지원하는 최대 메모리 페이지 크기의 지수 (2^(12+값) 바이트) | Figure 69 |
| `CAP.MPSMIN` | 0..15 | 지원하는 최소 메모리 페이지 크기의 지수 (2^(12+값) 바이트) | Figure 69 |
| `CAP.MQES` | 0..65535 | 큐 하나의 최대 항목 수 (0부터 세는 값) | Figure 69 |
| `CAP.NSSRS` | bool | 컨트롤러가 NVM Subsystem Reset을 지원함 (CAP 비트 36) | Figure 69 |
| `CAP.TO` | 0..255 | CSTS.RDY 전환의 최악 시간 (500ms 단위) | Figure 69 |
| `CMB.PciAddr` | 0..18446744073709551615 | CMB의 PCI Express 시작 주소 (BAR 주소와 CMBLOC.OFST가 정하는 위치) | Figure 84 |
| `CMB.Size` | 4096..281474976710655 bytes | CMB의 크기 | Figure 85 |
| `CMBLOC.CDMMMS` | bool | 명령 하나의 데이터를 CMB 안팎에 나누어 두는 것을 허용 | Figure 84 |
| `CMBLOC.CDPCILS` | bool | 명령이 CMB 밖에 있어도 PRP List와 SGL을 CMB에 두는 것을 허용 | Figure 84 |
| `CMBLOC.CDPMLS` | bool | PRP List나 SGL 하나를 CMB 안팎에 나누어 두는 것을 허용 | Figure 84 |
| `CMBLOC.CQDA` | bool | CMB 안의 연속 큐를 dword 단위로 정렬하는 것을 허용 | Figure 84 |
| `CMBLOC.CQMMS` | bool | 큐 하나를 CMB 안팎에 나누어 두는 것을 허용 | Figure 84 |
| `CMBLOC.CQPDS` | bool | CMB 안의 큐가 물리적으로 불연속인 것을 허용 | Figure 84 |
| `CMBSZ.CQS` | bool | CMB에 완료 큐를 두는 것을 지원 | Figure 85 |
| `CMBSZ.LISTS` | bool | CMB에 PRP List와 SGL을 두는 것을 지원 | Figure 85 |
| `CMBSZ.RDS` | bool | 컨트롤러에서 호스트로 보내는 데이터를 CMB에 두는 것을 지원 | Figure 85 |
| `CMBSZ.SQS` | bool | CMB에 제출 큐를 두는 것을 지원 | Figure 85 |
| `CMBSZ.WDS` | bool | 호스트에서 컨트롤러로 보내는 데이터를 CMB에 두는 것을 지원 | Figure 85 |
| `ClassCode.PI` | 0..255 | PCI Class Code의 Programming Interface 필드 | Figure 15 |
| `DIR.ObsIsIo` | bool | 임의로 고른 그 지시어가 I/O 명령에서 쓸 수 있는 지시어임 |  |
| `DIR.ObsType` | 0..255 | 컨트롤러가 지원하는 지시어 가운데 임의로 고른 하나의 유형 값 | Figure 510 |
| `EG.Observed` | 1..65535 | 살펴보는 임의의 Endurance Group 하나의 번호 |  |
| `FCAP.APST_Saveable` | bool | Autonomous Power State Transition 기능의 값을 저장할 수 있음 |  |
| `FCAP.Arbitration_Saveable` | bool | Arbitration 기능의 값을 저장할 수 있음 |  |
| `FCAP.AsyncEventCfg_Saveable` | bool | Asynchronous Event Configuration 기능의 값을 저장할 수 있음 |  |
| `FCAP.EnduranceEvent_Saveable` | bool | Endurance Group Event Configuration 기능의 값을 저장할 수 있음 |  |
| `FCAP.ErrorRecovery_Saveable` | bool | Error Recovery 기능의 값을 저장할 수 있음 |  |
| `FCAP.HCTM_Saveable` | bool | Host Controlled Thermal Management 기능의 값을 저장할 수 있음 |  |
| `FCAP.HCTM_Supported` | bool | Set Features와 Get Features가 기능 10h를 지원함 | 5.21.1.16 |
| `FCAP.HostId_Saveable` | bool | Host Identifier 기능의 값을 저장할 수 있음 |  |
| `FCAP.HostId_Supported` | bool | Host Identifier 기능을 지원함 |  |
| `FCAP.IntCoalescing_Saveable` | bool | Interrupt Coalescing 기능의 값을 저장할 수 있음 |  |
| `FCAP.IntVectorCfg_Saveable` | bool | Interrupt Vector Configuration 기능의 값을 저장할 수 있음 |  |
| `FCAP.LbaRange_Saveable` | bool | LBA Range Type 기능의 값을 저장할 수 있음 |  |
| `FCAP.LbaStatusInfo_Saveable` | bool | LBA Status Information 기능의 값을 저장할 수 있음 |  |
| `FCAP.LbaStatusInfo_Supported` | bool | Set Features와 Get Features가 기능 15h를 지원함 | 5.21.1.21 |
| `FCAP.NOPSC_Saveable` | bool | Non-Operational Power State Config 기능의 값을 저장할 수 있음 |  |
| `FCAP.NsWriteProtect_Supported` | bool | Set Features와 Get Features가 기능 84h를 지원함 | 5.21.1.29 |
| `FCAP.PLMConfig_Saveable` | bool | Predictable Latency Mode Config 기능의 값을 저장할 수 있음 |  |
| `FCAP.PLMConfig_Supported` | bool | Set Features와 Get Features가 기능 13h를 지원함 | 5.21.1.19 |
| `FCAP.PLMWindow_Supported` | bool | Set Features와 Get Features가 기능 14h를 지원함 | 5.21.1.20 |
| `FCAP.PowerMgmt_Saveable` | bool | Power Management 기능의 값을 저장할 수 있음 |  |
| `FCAP.RRL_Supported` | bool | Read Recovery Level Config 기능을 지원함 |  |
| `FCAP.ResvNotMask_Saveable` | bool | Reservation Notification Mask 기능의 값을 저장할 수 있음 |  |
| `FCAP.ResvNotMask_Supported` | bool | Reservation Notification Mask 기능을 지원함 |  |
| `FCAP.ResvPersist_Saveable` | bool | Reservation Persistence 기능의 값을 저장할 수 있음 |  |
| `FCAP.ResvPersist_Supported` | bool | Reservation Persistence 기능을 지원함 |  |
| `FCAP.SanitizeConfig_Saveable` | bool | Sanitize Config 기능의 값을 저장할 수 있음 |  |
| `FCAP.SanitizeConfig_Supported` | bool | Sanitize Config 기능을 지원함 |  |
| `FCAP.SwProgress_Saveable` | bool | Software Progress Marker 기능의 값을 저장할 수 있음 |  |
| `FCAP.TempOver_Composite` | bool | Composite Temperature의 과열 임계값을 구현함 |  |
| `FCAP.TempOver_Sensor` | bool | 살펴보는 온도 센서의 과열 임계값을 구현함 |  |
| `FCAP.TempThreshold_Saveable` | bool | Temperature Threshold 기능의 값을 저장할 수 있음 |  |
| `FCAP.TempUnder_Composite` | bool | Composite Temperature의 저온 임계값을 구현함 |  |
| `FCAP.TempUnder_Sensor` | bool | 살펴보는 온도 센서의 저온 임계값을 구현함 |  |
| `FCAP.Timestamp_Saveable` | bool | Timestamp 기능의 값을 저장할 수 있음 |  |
| `FCAP.Timestamp_Supported` | bool | Set Features와 Get Features가 기능 0Eh를 지원함 | 5.21.1.14 |
| `FCAP.VWC_Saveable` | bool | Volatile Write Cache 기능의 값을 저장할 수 있음 |  |
| `FCAP.VWC_Supported` | bool | Volatile Write Cache 기능을 지원함 |  |
| `FCAP.WriteAtomicity_Saveable` | bool | Write Atomicity Normal 기능의 값을 저장할 수 있음 |  |
| `FDEF.APST_APSTE` | bool | APSTE 비트의 기본값 |  |
| `FDEF.Arbitration_AB` | 0..7 | Arbitration Burst의 기본값 |  |
| `FDEF.Arbitration_HPW` | 0..255 | High Priority Weight의 기본값 |  |
| `FDEF.Arbitration_LPW` | 0..255 | Low Priority Weight의 기본값 |  |
| `FDEF.Arbitration_MPW` | 0..255 | Medium Priority Weight의 기본값 |  |
| `FDEF.EnduranceEvent_EGCW` | 0..255 | 살펴보는 Endurance Group의 경고 비트 기본값 |  |
| `FDEF.ErrorRecovery_DULBE` | bool | DULBE 비트의 기본값 |  |
| `FDEF.ErrorRecovery_TLER` | 0..65535 | TLER 필드의 기본값 |  |
| `FDEF.HostBehavior_ACRE` | bool | ACRE의 기본값 |  |
| `FDEF.HostBehavior_OtherByte` | 0..255 | Host Behavior Support 자료 구조의 바이트 1~511 가운데 임의로 고른 한 바이트의 기본값 | Figure 317 |
| `FDEF.HostId_HOSTID` | 0..340282366920938463463374607431768211455 | Host Identifier의 기본값 |  |
| `FDEF.LbaRange_Attributes` | 0..255 | 기본 범위의 Attributes 필드 |  |
| `FDEF.LbaRange_GUID` | {Zero, Unique, Other} | 기본 범위의 GUID 필드 (0h, 전역 고유 식별자, 그 밖의 값) |  |
| `FDEF.LbaRange_NLB` | 0..18446744073709551615 blocks | 기본 범위의 논리 블록 수 (0부터 세는 값) |  |
| `FDEF.LbaRange_NUM` | 0..63 | LBA Range Type 기능의 기본 범위 수 (0부터 세는 값) |  |
| `FDEF.LbaRange_SLBA` | 0..18446744073709551615 blocks | 기본 범위의 시작 LBA |  |
| `FDEF.LbaRange_Type` | 0..255 | 기본 범위의 Type 필드 |  |
| `FDEF.NOPSC_NOPPME` | bool | NOPPME 비트의 기본값 |  |
| `FDEF.PLMConfig_Enable` | bool | Predictable Latency Mode 사용 비트의 기본값 |  |
| `FDEF.PLMConfig_EnableEvent` | 0..65535 | Predictable Latency Mode Config 기능의 Enable Event 필드의 기본값 |  |
| `FDEF.RRL_Level` | 0..15 | Read Recovery Level Config 기능의 기본값 |  |
| `FDEF.ResvNotMask_REGPRE` | bool | 등록 선점 통지 가리기 비트의 기본값 |  |
| `FDEF.ResvNotMask_RESPRE` | bool | 예약 선점 통지 가리기 비트의 기본값 |  |
| `FDEF.ResvNotMask_RESREL` | bool | 예약 해제 통지 가리기 비트의 기본값 |  |
| `FDEF.SanitizeConfig_NODRM` | bool | NODRM 비트의 기본값 |  |
| `FDEF.TempThreshold_OverComposite` | 0..65535 kelvin | Composite Temperature 과열 임계값의 기본값 |  |
| `FDEF.TempThreshold_OverSensor` | 0..65535 kelvin | 살펴보는 온도 센서 과열 임계값의 기본값 |  |
| `FDEF.TempThreshold_UnderComposite` | 0..65535 kelvin | Composite Temperature 저온 임계값의 기본값 |  |
| `FDEF.TempThreshold_UnderSensor` | 0..65535 kelvin | 살펴보는 온도 센서 저온 임계값의 기본값 |  |
| `FDEF.VWC_WCE` | bool | WCE 비트의 기본값 |  |
| `FDEF.WriteAtomicity_DN` | bool | DN 비트의 기본값 |  |
| `FRU.Guid` | 0..340282366920938463463374607431768211455 | 컨트롤러가 들어 있는 교체 가능 부품(FRU) 하나에 정해진 전역 고유 식별자. 0이면 구현하지 않음 |  |
| `FV.Changeable` | bool | 살펴보는 기능의 값을 바꿀 수 있음 (Figure 188의 Changeable 비트) | Figure 188 |
| `FV.Default` | 0..4294967295 | 살펴보는 기능의 기본값 (모든 속성을 합친 하나의 값) | 7.8 |
| `FV.FID` | Fid | 살펴보는 임의의 기능 하나 | Figure 275 |
| `FV.Logged` | bool | 살펴보는 기능을 바꾼 Set Features를 Persistent Event Log에 기록하도록 지원함 | Figure 426 |
| `FV.NSID` | 1..4294967294 | 살펴보는 임의의 네임스페이스 하나의 NSID. 네임스페이스별 기능의 `FV.Current`는 이 네임스페이스의 값임 |  |
| `FV.NsResv` | bool | 살펴보는 네임스페이스가 예약을 지원함 |  |
| `FV.NsScope` | bool | 살펴보는 기능의 값이 컨트롤러가 아니라 네임스페이스마다 따로 있음 (Figure 188의 NS Specific 비트) | Figure 188 |
| `FV.Saveable` | bool | 살펴보는 기능의 값을 저장할 수 있음 (Figure 188의 Saveable 비트) | Figure 188 |
| `FV.Supported` | bool | 컨트롤러가 살펴보는 기능을 지원함 | Figure 426 |
| `Flex.Managers` | 0..65535 | 임의로 고른 가변 자원 하나를 할당하고 회수할 수 있는 주 컨트롤러의 수 |  |
| `FwNew.SlotIsAdded` | bool | 이후 이미지의 살펴보는 항목에 있는 UUID가 이전 이미지에서 지원하지 않던 유효한 UUID임 |  |
| `FwNew.Uuid` | 0..340282366920938463463374607431768211455 | 이후 펌웨어 이미지에서 살펴보는 항목의 UUID. 0이면 빈 항목 |  |
| `FwNew.UuidCount` | 0..127 | 이후 펌웨어 이미지의 UUID List에서 0h가 아닌 항목의 수 |  |
| `FwOld.Uuid` | 0..340282366920938463463374607431768211455 | 이전 펌웨어 이미지에서 살펴보는 항목의 UUID. 0이면 빈 항목 |  |
| `FwOld.UuidCount` | 0..127 | 이전 펌웨어 이미지의 UUID List에서 0h가 아닌 항목의 수 |  |
| `GF.APST_Entry` | 0..31 | Get Features가 돌려준 자료 구조에서 임의로 고른 항목의 전력 상태 번호 | Figure 293 |
| `Host.FirmwareFirst` | bool | 호스트 운영체제가 ACPI의 Firmware First Error Handling을 사용함 |  |
| `Host.LinkDownHarm` | bool | PCI Express 링크가 끊기면 호스트 소프트웨어에 바람직하지 않은 영향이 생김 |  |
| `IDC.ACL` | 0..255 | 동시에 처리하는 Abort 명령의 최대 수 (0부터 세는 값) | Figure 251 |
| `IDC.ACWU` | 0..65535 blocks | Compare and Write가 원자적으로 쓰는 크기 (0부터 세는 값) | Figure 251 |
| `IDC.AERL` | 0..255 | 동시에 남아 있을 수 있는 Asynchronous Event Request의 최대 수 (0부터 세는 값) | Figure 251 |
| `IDC.ANACAP_Change` | bool | ANA Change 상태를 보고할 수 있음 (ANACAP 비트 4) | Figure 251 |
| `IDC.ANACAP_GroupId` | bool | 네임스페이스를 생성할 때 0이 아닌 ANAGRPID를 지정할 수 있음 (ANACAP 비트 7) | Figure 251 |
| `IDC.ANACAP_GrpIdFixed` | bool | 연결된 동안 ANA 그룹 번호가 바뀌지 않음 (ANACAP 비트 6) | Figure 251 |
| `IDC.ANACAP_Inaccessible` | bool | ANA Inaccessible 상태를 보고할 수 있음 (ANACAP 비트 2) | Figure 251 |
| `IDC.ANACAP_NonOptimized` | bool | ANA Non-Optimized 상태를 보고할 수 있음 (ANACAP 비트 1) | Figure 251 |
| `IDC.ANACAP_Optimized` | bool | ANA Optimized 상태를 보고할 수 있음 (ANACAP 비트 0) | Figure 251 |
| `IDC.ANACAP_PersistentLoss` | bool | ANA Persistent Loss 상태를 보고할 수 있음 (ANACAP 비트 3) | Figure 251 |
| `IDC.ANAGRPMAX` | 0..4294967295 | 유효한 ANA 그룹 번호의 최댓값 | Figure 251 |
| `IDC.ANATT` | 0..255 | ANA 상태 전이의 최장 시간 (초) | Figure 251 |
| `IDC.AVSCC_Standard` | bool | 모든 공급사 고유 Admin 명령이 Figure 107의 형식을 씀 (AVSCC 비트 0) | Figure 251 |
| `IDC.AWUN` | 0..65535 blocks | 정상 동작에서 원자적으로 기록됨을 보장하는 쓰기 크기 (0부터 세는 값) | Figure 251 |
| `IDC.AWUPF` | 0..65535 blocks | 전원 차단이나 오류 중에도 원자적으로 쓰는 크기 (0부터 세는 값) | Figure 251 |
| `IDC.CCTEMP` | 0..65535 kelvin | 위험 온도 임계값. 0이면 보고하지 않음 | Figure 251 |
| `IDC.CMIC_ANA` | bool | ANA 보고 지원 | Figure 251 |
| `IDC.CNTLID` | 0..65535 | 컨트롤러의 번호 (CNTLID) | Figure 251 |
| `IDC.CNTRLTYPE` | CtrlType | 컨트롤러 종류 | Figure 251 |
| `IDC.CQES_Max` | 0..15 | 최대 완료 큐 항목 크기의 지수 (CQES 비트 7:4) | Figure 251 |
| `IDC.CQES_Min` | 0..15 | 필수 완료 큐 항목 크기의 지수 (CQES 비트 3:0) | Figure 251 |
| `IDC.CRDT1` | 0..65535 | Command Retry Delay Time 1 (100ms 단위) | Figure 251 |
| `IDC.CRDT2` | 0..65535 | Command Retry Delay Time 2 (100ms 단위) | Figure 251 |
| `IDC.CRDT3` | 0..65535 | Command Retry Delay Time 3 (100ms 단위) | Figure 251 |
| `IDC.CTRATT_EndGroups` | bool | Endurance Group 지원 | Figure 251 |
| `IDC.CTRATT_HostId128` | bool | 128비트 Host Identifier 지원 (CTRATT 비트 0) | Figure 251 |
| `IDC.CTRATT_NOPPM` | bool | Non-Operational Power State Permissive Mode 지원 (CTRATT 비트 1) | Figure 251 |
| `IDC.CTRATT_NsGranularity` | bool | 네임스페이스 입도 보고 지원 (CTRATT 비트 7) | Figure 251 |
| `IDC.CTRATT_NvmSets` | bool | NVM Set 지원 | Figure 251 |
| `IDC.CTRATT_PLM` | bool | Predictable Latency Mode 지원 | Figure 251 |
| `IDC.CTRATT_RRL` | bool | Read Recovery Level 지원 | Figure 251 |
| `IDC.CTRATT_SqAssoc` | bool | SQ Associations 지원 (CTRATT 비트 8) | Figure 251 |
| `IDC.CTRATT_TBKAS` | bool | 트래픽 기반 Keep Alive 지원 (CTRATT 비트 6) | Figure 251 |
| `IDC.CTRATT_UuidList` | bool | UUID List 보고 지원 (CTRATT 비트 9) | Figure 251 |
| `IDC.DSTO_One` | bool | NVM 서브시스템이 한 번에 자체 시험 하나만 지원함 (DSTO 비트 0). 거짓이면 컨트롤러마다 하나씩 지원함 | Figure 251 |
| `IDC.EDSTT` | 0..65535 | 긴 자체 시험의 공칭 시간 (1분 단위) | Figure 251 |
| `IDC.ELPE` | 0..255 | 저장하는 오류 항목의 최대 수 (0부터 세는 값) | Figure 251 |
| `IDC.ENDGIDMAX` | 0..65535 | 유효한 Endurance Group Identifier의 최댓값 | Figure 251 |
| `IDC.FGUID` | 0..340282366920938463463374607431768211455 | FRU의 전역 고유 식별자. 0이면 구현하지 않음 | Figure 251 |
| `IDC.FNA_Crypto` | bool | 보안 삭제의 한 방식으로 Cryptographic Erase를 지원함 (FNA 비트 2) | Figure 251 |
| `IDC.FNA_EraseAll` | bool | 보안 삭제가 모든 네임스페이스에 적용됨 (FNA 비트 1) | Figure 251 |
| `IDC.FNA_FormatAll` | bool | 보안 삭제가 아닌 포맷이 모든 네임스페이스에 적용됨 (FNA 비트 0) | Figure 251 |
| `IDC.FRMW_NoReset` | bool | 리셋 없는 펌웨어 활성화 지원 (FRMW 비트 4) | Figure 251 |
| `IDC.FRMW_Slot1RO` | bool | 펌웨어 슬롯 1이 읽기 전용임 (FRMW 비트 0). 기본 이미지를 두는 곳이다 | Figure 251 |
| `IDC.FRMW_Slots` | 0..7 | 펌웨어 슬롯 수 (FRMW 비트 3:1) | Figure 251 |
| `IDC.FUSES_CompareWrite` | bool | Compare and Write 결합 명령 지원 (FUSES 비트 0) | Figure 251 |
| `IDC.FWUG` | 0..255 | 펌웨어 이미지 조각의 크기와 정렬 단위 (4KiB 단위). 0이면 정보 없음 FFh이면 제한 없음 | Figure 251 |
| `IDC.HCTMA` | bool | 호스트 제어 열 관리 지원 (HCTMA 비트 0) | Figure 251 |
| `IDC.HMMIN` | 0..4294967295 | 최소 Host Memory Buffer 크기 (4KiB 단위) | Figure 251 |
| `IDC.HMPRE` | 0..4294967295 | 권장 Host Memory Buffer 크기 (4KiB 단위). 0이면 지원하지 않음 | Figure 251 |
| `IDC.KAS` | 0..65535 | Keep Alive 타이머의 단위 (100ms). 0이면 지원하지 않음 | Figure 251 |
| `IDC.LPA_CmdEffects` | bool | Commands Supported and Effects 로그를 지원함 (LPA 비트 1) | Figure 251 |
| `IDC.LPA_Extended` | bool | 32비트 dword 수와 로그 페이지 오프셋을 지원함 (LPA 비트 2) | Figure 251 |
| `IDC.LPA_PersistentEvent` | bool | Persistent Event Log를 지원함 (LPA 비트 4) | Figure 251 |
| `IDC.LPA_SmartPerNs` | bool | SMART 로그를 네임스페이스별로 지원함 (LPA 비트 0) | Figure 251 |
| `IDC.LPA_Telemetry` | bool | 두 Telemetry 로그를 지원함 (LPA 비트 3) | Figure 251 |
| `IDC.MAXCMD` | 0..65535 | 큐 하나에서 한꺼번에 처리하는 명령의 최대 수. 0이면 쓰지 않는 필드 | Figure 251 |
| `IDC.MDTS` | 0..255 | 최대 데이터 전송 크기 지수. 0이면 제한 없음 | Figure 251 |
| `IDC.MN` | 0..2135987035920910082395021706169552114602704522356652769947041607822219725780640550022962086936575 | NVM 서브시스템의 모델 번호 문자열 40바이트를 하나의 수로 나타낸 값 (MN) | Figure 251 |
| `IDC.MNAN` | 0..4294967295 | NVM 서브시스템이 지원하는 네임스페이스의 최대 수. 0이면 NN 이하라는 뜻 | Figure 251 |
| `IDC.MNTMT` | 0..65535 kelvin | 설정할 수 있는 최소 열 관리 온도. 0이면 보고하지 않음 | Figure 251 |
| `IDC.MTFA` | 0..65535 | 펌웨어 활성화 중 명령 처리를 멈추는 최대 시간 (100ms 단위). 0이면 최대 시간이 정의되지 않음 | Figure 251 |
| `IDC.MXTMT` | 0..65535 kelvin | 설정할 수 있는 최대 열 관리 온도. 0이면 보고하지 않음 | Figure 251 |
| `IDC.NANAGRPID` | 0..4294967295 | 컨트롤러가 지원하는 ANA 그룹의 수 | Figure 251 |
| `IDC.NN` | 1..4294967294 | 유효한 NSID의 최댓값 | Figure 251 |
| `IDC.NPSS` | 0..255 | 지원하는 전력 상태 수 (0부터 세는 값) | Figure 251 |
| `IDC.NSETIDMAX` | 0..65535 | 유효한 NVM Set Identifier의 최댓값 | Figure 251 |
| `IDC.NVSCC_Standard` | bool | 모든 공급사 고유 I/O 명령이 Figure 107의 형식을 씀 (NVSCC 비트 0) | Figure 251 |
| `IDC.NWPC_Permanent` | bool | 영구 쓰기 보호 상태 지원 (NWPC 비트 2) | Figure 251 |
| `IDC.NWPC_UntilPC` | bool | 전원 주기까지의 쓰기 보호 상태 지원 (NWPC 비트 1) | Figure 251 |
| `IDC.NWPC_WP` | bool | 네임스페이스 쓰기 보호 지원 | Figure 251 |
| `IDC.OACS_DbBuf` | bool | Doorbell Buffer Config 지원 | Figure 251 |
| `IDC.OACS_Directives` | bool | Directive Send와 Receive 지원 | Figure 251 |
| `IDC.OACS_Firmware` | bool | Firmware Commit과 Image Download 지원 | Figure 251 |
| `IDC.OACS_Format` | bool | Format NVM 지원 | Figure 251 |
| `IDC.OACS_LbaStatus` | bool | Get LBA Status 지원 | Figure 251 |
| `IDC.OACS_MI` | bool | NVMe-MI Send와 Receive 지원 | Figure 251 |
| `IDC.OACS_NsMgmt` | bool | Namespace Management와 Attachment 지원 | Figure 251 |
| `IDC.OACS_Security` | bool | Security Send와 Receive 지원 | Figure 251 |
| `IDC.OACS_SelfTest` | bool | Device Self-test 지원 | Figure 251 |
| `IDC.OACS_Virt` | bool | Virtualization Management 지원 | Figure 251 |
| `IDC.OAES_AnaChange` | bool | Asymmetric Namespace Access Change Notices 이벤트 지원 (OAES 비트 11) | Figure 251 |
| `IDC.OAES_EndGroupEvent` | bool | Endurance Group 이벤트 로그 변경 알림 지원 (OAES 비트 14) | Figure 251 |
| `IDC.OAES_FwActivation` | bool | Firmware Activation Notices 이벤트 지원 (OAES 비트 9) | Figure 251 |
| `IDC.OAES_LbaStatusAlert` | bool | LBA 상태 정보 알림 지원 (OAES 비트 13) | Figure 251 |
| `IDC.OAES_NsAttr` | bool | 네임스페이스 속성 변경 알림과 Changed Namespace List 로그 지원 (OAES 비트 8) | Figure 251 |
| `IDC.OAES_PredLatEvent` | bool | Predictable Latency 이벤트 로그 변경 알림 지원 (OAES 비트 12) | Figure 251 |
| `IDC.ONCS_Compare` | bool | Compare 지원 | Figure 251 |
| `IDC.ONCS_DSM` | bool | Dataset Management 지원 | Figure 251 |
| `IDC.ONCS_Resv` | bool | 예약 기능 지원 | Figure 251 |
| `IDC.ONCS_Save` | bool | Set Features의 Save와 Get Features의 Select 지원 | Figure 251 |
| `IDC.ONCS_Timestamp` | bool | Timestamp 기능 지원 | Figure 251 |
| `IDC.ONCS_Verify` | bool | Verify 지원 | Figure 251 |
| `IDC.ONCS_WriteUnc` | bool | Write Uncorrectable 지원 | Figure 251 |
| `IDC.ONCS_WriteZeroes` | bool | Write Zeroes 지원 | Figure 251 |
| `IDC.PELS` | 0..4294967295 | 지원하는 Persistent Event Log의 최대 크기 (64KiB 단위) | Figure 251 |
| `IDC.RAB` | 0..255 | 권장하는 Arbitration Burst의 지수 (명령 수를 2의 거듭제곱으로 나타냄) | Figure 251 |
| `IDC.RPMBS_AccessSize` | 0..255 | RPMB 접근 한 번의 최대 크기 (512바이트 단위이며 0부터 세는 값) | Figure 251 |
| `IDC.RPMBS_Auth` | 0..7 | 모든 RPMB 대상의 인증 방식 (RPMBS 비트 5:3). 000b는 HMAC SHA-256이고 나머지는 예약됨 | Figure 251 |
| `IDC.RPMBS_TotalSize` | 0..255 | RPMB 하나의 크기 (128KiB 단위이며 0부터 세는 값) | Figure 251 |
| `IDC.RPMBS_Units` | 0..7 | RPMB 대상의 수 (RPMBS 비트 2:0). 0이면 RPMB를 지원하지 않음 | Figure 251 |
| `IDC.RRLS` | 0..65535 | 지원하는 Read Recovery Level의 비트 모음. 비트 n이 1이면 수준 n을 지원함 | Figure 251 |
| `IDC.RTD3E` | 0..4294967295 us | RTD3 Entry Latency. 0이면 보고하지 않음 | Figure 251 |
| `IDC.RTD3R` | 0..4294967295 us | RTD3 Resume Latency. 0이면 보고하지 않음 | Figure 251 |
| `IDC.SANICAP_Block` | bool | Block Erase 방식의 Sanitize 지원 | Figure 251 |
| `IDC.SANICAP_Crypto` | bool | Crypto Erase 방식의 Sanitize 지원 | Figure 251 |
| `IDC.SANICAP_NDI` | bool | No-Deallocate 요청을 따르지 않음을 알리는 비트 | Figure 251 |
| `IDC.SANICAP_NODMMAS` | Nodmmas | Sanitize가 성공한 뒤 컨트롤러가 매체를 추가로 바꾸는지의 표시 | Figure 251 |
| `IDC.SANICAP_Overwrite` | bool | Overwrite 방식의 Sanitize 지원 | Figure 251 |
| `IDC.SGLS_BitBucket` | bool | SGL Bit Bucket 서술자 지원 (SGLS 비트 16) | Figure 251 |
| `IDC.SGLS_Keyed` | bool | Keyed SGL Data Block 서술자 지원 (SGLS 비트 2) | Figure 251 |
| `IDC.SGLS_LargerLength` | bool | 전송할 데이터보다 긴 SGL 허용 (SGLS 비트 18) | Figure 251 |
| `IDC.SGLS_Offset` | bool | 주소 필드에 오프셋을 넣은 서술자 지원 (SGLS 비트 20) | Figure 251 |
| `IDC.SGLS_Support` | SglSupport | SGL 지원과 정렬 조건 (SGLS 비트 1~0) | Figure 251 |
| `IDC.SGLS_Transport` | bool | Transport SGL Data Block 서술자 지원 (SGLS 비트 21) | Figure 251 |
| `IDC.SN` | 0..1461501637330902918203684832716283019655932542975 | NVM 서브시스템의 일련번호 문자열 20바이트를 하나의 수로 나타낸 값 (SN) | Figure 251 |
| `IDC.SQES_Max` | 0..15 | 최대 제출 큐 항목 크기의 지수 (SQES 비트 7:4) | Figure 251 |
| `IDC.SQES_Min` | 0..15 | 필수 제출 큐 항목 크기의 지수 (SQES 비트 3:0) | Figure 251 |
| `IDC.SSVID` | 0..65535 | PCI SIG가 서브시스템 업체에 부여한 번호 (SSVID) | Figure 251 |
| `IDC.SUBNQN_Dash` | bool | NVM 서브시스템 이름의 연도와 월 사이에 붙임표가 있음 |  |
| `IDC.SUBNQN_Encoding` | NqnEnc | NVM 서브시스템 이름의 부호화 |  |
| `IDC.SUBNQN_Form` | NqnForm | NVM 서브시스템 이름의 형식 | 7.9 |
| `IDC.SUBNQN_Length` | 0..256 bytes | 끝의 널 문자를 뺀 NVM Subsystem NVMe Qualified Name의 길이. 0이면 제공하지 않음 | Figure 251 |
| `IDC.SUBNQN_Month` | 0..119999 | NVM 서브시스템 이름에 든 날짜를 그레고리력의 연월로 읽은 값 (연도 × 12 + 월 − 1) |  |
| `IDC.SUBNQN_MonthDigits` | 0..8 | NVM 서브시스템 이름에 든 월의 자릿수 |  |
| `IDC.SUBNQN_NulAt` | 0..256 bytes | SUBNQN 필드에서 첫 널 문자의 바이트 위치. 256이면 널 문자가 없음 | Figure 251 |
| `IDC.SUBNQN_Owner` | NqnOwner | NVM 서브시스템 이름에 든 역순 도메인 이름 |  |
| `IDC.SUBNQN_Parts` | NqnParts | NVM 서브시스템 이름의 처음 네 바이트 뒤의 구성 | 7.9 |
| `IDC.SUBNQN_Prefix` | NqnPrefix | NVM 서브시스템 이름의 처음 네 바이트 |  |
| `IDC.SUBNQN_UuidAt` | 0..256 bytes | NVM 서브시스템 이름에서 16진수를 붙임표로 8과 4와 4와 4와 12자리로 나누어 쓴 UUID 문자열이 `:uuid:` 바로 뒤에서 시작하는 바이트 위치. 256이면 그런 문자열이 없음 |  |
| `IDC.SUBNQN_YearDigits` | 0..8 | NVM 서브시스템 이름에 든 연도의 자릿수 |  |
| `IDC.TNVMCAP` | 0..340282366920938463463374607431768211455 bytes | NVM 서브시스템의 전체 NVM 용량 | Figure 251 |
| `IDC.UNVMCAP` | 0..340282366920938463463374607431768211455 bytes | NVM 서브시스템에서 할당되지 않은 NVM 용량 | Figure 251 |
| `IDC.VER` | 0..4294967295 | 규격 개정판 (VER). 형식은 VS 레지스터와 같음 | Figure 251 |
| `IDC.VID` | 0..65535 | PCI SIG가 컨트롤러 업체에 부여한 번호 (VID) | Figure 251 |
| `IDC.VWC_FlushAll` | FlushAll | NSID가 FFFFFFFFh인 Flush의 지원 표시 (VWC 비트 2:1) | Figure 251 |
| `IDC.VWC_Present` | bool | 휘발성 쓰기 캐시가 있음 | Figure 251 |
| `IDC.WCTEMP` | 0..65535 kelvin | 경고 온도 임계값. 0이면 보고하지 않음 | Figure 251 |
| `IDNS.DLFEAT_GuardCrc` | bool | 할당 해제된 블록의 Guard가 CRC임을 알리는 비트 (DLFEAT 비트 4). 0이면 FFFFh | Figure 249 |
| `IDNS.DLFEAT_ReadValue` | DeallocValue | 할당 해제된 블록에서 읽는 값의 표시 (DLFEAT 비트 2:0) | Figure 249 |
| `IDNS.DLFEAT_WzDealloc` | bool | Write Zeroes의 Deallocate 비트 지원 (DLFEAT 비트 3) | Figure 249 |
| `IDNS.DPC_First8` | bool | 메타데이터의 처음 8바이트로 전송하는 보호 정보 지원 (DPC 비트 3) | Figure 249 |
| `IDNS.DPC_Last8` | bool | 메타데이터의 마지막 8바이트로 전송하는 보호 정보 지원 (DPC 비트 4) | Figure 249 |
| `IDNS.DPC_Type1` | bool | 보호 정보 Type 1 지원 (DPC 비트 0) | Figure 249 |
| `IDNS.DPC_Type2` | bool | 보호 정보 Type 2 지원 (DPC 비트 1) | Figure 249 |
| `IDNS.DPC_Type3` | bool | 보호 정보 Type 3 지원 (DPC 비트 2) | Figure 249 |
| `IDNS.DPS_First8` | bool | 켜진 보호 정보를 메타데이터의 처음 8바이트로 전송함 (DPS 비트 3). 0이면 마지막 8바이트로 전송함 | Figure 249 |
| `IDNS.ENDGID` | 0..65535 | 대상 네임스페이스가 속한 Endurance Group 번호. 0이면 없음 | Figure 249 |
| `IDNS.EUI64` | 0..18446744073709551615 | 네임스페이스의 64비트 확장 고유 식별자. 0이면 없음 | Figure 249 |
| `IDNS.FLBAS_Index` | 0..15 | 대상 네임스페이스를 포맷한 LBA 형식의 번호 (FLBAS 비트 3:0) | Figure 249 |
| `IDNS.FPI_Supported` | bool | 포맷 진행률 표시 지원 (FPI 비트 7) | Figure 249 |
| `IDNS.LBADS` | 9..31 | 대상 네임스페이스의 논리 블록 데이터 크기 지수 | Figure 250 |
| `IDNS.MC_Extended` | bool | 데이터에 이어 붙인 메타데이터 전송 지원 (MC 비트 0) | Figure 249 |
| `IDNS.MC_Separate` | bool | 별도 버퍼로 메타데이터 전송 지원 (MC 비트 1) | Figure 249 |
| `IDNS.MS` | 0..65535 bytes | 대상 네임스페이스의 블록당 메타데이터 크기 | Figure 250 |
| `IDNS.MetaExtended` | bool | 메타데이터를 데이터에 이어 붙여 전송함 (FLBAS 비트 4) | Figure 249 |
| `IDNS.NABO` | 0..65535 blocks | 첫 원자 경계의 시작 위치 | Figure 249 |
| `IDNS.NABSN` | 0..65535 blocks | 정상 동작의 원자 경계 크기. 0이면 경계 없음 | Figure 249 |
| `IDNS.NABSPF` | 0..65535 blocks | 전원 차단 때의 원자 경계 크기. 0이면 경계 없음 | Figure 249 |
| `IDNS.NACWU` | 0..65535 blocks | 네임스페이스별 Compare and Write 원자 크기 (ACWU와 같은 표기). 0이면 ACWU와 같음 | Figure 249 |
| `IDNS.NAWUN` | 0..65535 blocks | 네임스페이스별 정상 원자 쓰기 크기 (AWUN과 같은 표기). 0이면 AWUN과 같음 | Figure 249 |
| `IDNS.NAWUPF` | 0..65535 blocks | 네임스페이스별 전원 차단 원자 쓰기 크기 (AWUPF와 같은 표기). 0이면 AWUPF와 같음 | Figure 249 |
| `IDNS.NCAP` | 0..18446744073709551615 blocks | 대상 네임스페이스의 용량 | Figure 249 |
| `IDNS.NGUID` | 0..340282366920938463463374607431768211455 | 네임스페이스의 128비트 전역 고유 식별자. 0이면 없음 | Figure 249 |
| `IDNS.NLBAF` | 0..255 | 지원하는 LBA 형식의 수 (0부터 세는 값) | Figure 249 |
| `IDNS.NOIOB` | 0..65535 blocks | 최적 I/O 경계 간격. 0이면 보고하지 않음 | Figure 249 |
| `IDNS.NOWS` | 0..65535 | 최적 쓰기 크기 (논리 블록 수를 0부터 센 값) | Figure 249 |
| `IDNS.NOWS_RemNPWG` | 0..65535 | 최적 쓰기 크기(NOWS+1)를 권장 쓰기 크기 단위(NPWG+1)로 나눈 나머지 |  |
| `IDNS.NPDA` | 0..65535 | 권장 할당 해제 정렬 (논리 블록 수를 0부터 센 값) | Figure 249 |
| `IDNS.NPDG` | 0..65535 | 권장 할당 해제 크기 단위 (논리 블록 수를 0부터 센 값) | Figure 249 |
| `IDNS.NPDG_RemNPDA` | 0..65535 | 권장 할당 해제 크기 단위(NPDG+1)를 권장 할당 해제 정렬(NPDA+1)로 나눈 나머지 |  |
| `IDNS.NPWA` | 0..65535 | 권장 쓰기 정렬 (논리 블록 수를 0부터 센 값) | Figure 249 |
| `IDNS.NPWG` | 0..65535 | 권장 쓰기 크기 단위 (논리 블록 수를 0부터 센 값) | Figure 249 |
| `IDNS.NPWG_RemNPWA` | 0..65535 | 권장 쓰기 크기 단위(NPWG+1)를 권장 쓰기 정렬(NPWA+1)로 나눈 나머지 |  |
| `IDNS.NPWG_RemSWS` | 0..65535 blocks | 권장 쓰기 크기 단위(NPWG+1)를 Stream Write Size로 나눈 나머지 |  |
| `IDNS.NSFEAT_DAE` | bool | 할당 해제되었거나 쓰지 않은 블록의 오류 보고를 지원함 (NSFEAT 비트 2) | Figure 249 |
| `IDNS.NSFEAT_NSABP` | bool | 네임스페이스별 원자 쓰기 크기 필드가 정의됨 (NSFEAT 비트 1) | Figure 249 |
| `IDNS.NSFEAT_OPTPERF` | bool | 쓰기와 할당 해제의 권장 크기와 정렬 필드가 정의됨 (NSFEAT 비트 4) | Figure 249 |
| `IDNS.NSFEAT_THINP` | bool | 네임스페이스가 씬 프로비저닝을 지원함 (NSFEAT 비트 0) | Figure 249 |
| `IDNS.NSFEAT_UIDREUSE` | bool | 0이 아닌 NGUID와 EUI64를 다시 쓰지 않음 (NSFEAT 비트 3) | Figure 249 |
| `IDNS.NSZE` | 0..18446744073709551615 blocks | 대상 네임스페이스의 크기 | Figure 249 |
| `IDNS.NVMSETID` | 0..65535 | 대상 네임스페이스가 속한 NVM Set 번호. 0이면 없음 | Figure 249 |
| `IDNS.PI` | PiType | 대상 네임스페이스의 보호 정보 유형 | Figure 249 |
| `IDNS.RESCAP_Any` | bool | 대상 네임스페이스가 예약을 지원함 (RESCAP이 0이 아님) | Figure 249 |
| `IDNS.RESCAP_IEKEY` | bool | Ignore Existing Key를 1.3 이후의 정의로 씀 (RESCAP 비트 7) | Figure 249 |
| `IDNS.RESCAP_PTPL` | bool | 대상 네임스페이스가 전원 차단 뒤에도 예약을 유지하는 능력을 가짐 (RESCAP 비트 0) | Figure 249 |
| `IDNS.UUID` | 0..340282366920938463463374607431768211455 | 네임스페이스의 UUID (식별 서술자 유형 3h의 값). 0이면 없음 | Figure 253 |
| `Impl.AE_AnaChange` | bool | Asymmetric Namespace Access Change Notices 이벤트를 지원함 | Figure 150 |
| `Impl.AE_EndGroupEvent` | bool | Endurance Group Event Aggregate Log Page Change Notices 이벤트를 지원함 | Figure 150 |
| `Impl.AE_FwActivation` | bool | Firmware Activation Notices 이벤트를 지원함 | Figure 150 |
| `Impl.AE_LbaStatus` | bool | LBA Status Information Notices 이벤트를 지원함 | Figure 150 |
| `Impl.AE_NsAttr` | bool | Namespace Attribute Notices 이벤트와 Changed Namespace List 로그를 지원함 | Figure 150 |
| `Impl.AE_PredLatEvent` | bool | Predictable Latency Event Aggregate Log Change Notices 이벤트를 지원함 | Figure 150 |
| `Impl.AE_ResvLog` | bool | Reservation Log Page Available 비동기 이벤트를 지원함 |  |
| `Impl.AE_SanUnexpDealloc` | bool | 뜻하지 않은 할당 해제를 동반한 Sanitize 완료 이벤트를 지원함 | Figure 150 |
| `Impl.AE_Sanitize` | bool | Sanitize 완료 비동기 이벤트를 지원함 | Figure 150 |
| `Impl.ANA` | bool | NVM 서브시스템이 비대칭 네임스페이스 접근 보고를 지원함 | 8.20.1 |
| `Impl.AbortSlots` | 1..256 | 컨트롤러가 동시에 처리할 수 있는 Abort 명령의 최대 수 |  |
| `Impl.AcwuBlocks` | 0..65535 blocks | 구현이 모든 네임스페이스에서 Compare and Write에 보장하는 실제 원자 크기 (0부터 세는 값) |  |
| `Impl.AerSlots` | 1..256 | 컨트롤러가 동시에 받아 둘 수 있는 Asynchronous Event Request 명령의 최대 수 |  |
| `Impl.AnaDescCount` | bool | 살펴보는 ANA Group Descriptor의 Change Count를 보고하도록 구현함 |  |
| `Impl.AnaSettleMax` | 0..10000000 ms | 구현에서 ANA 상태 전이가 시작되어 새 상태를 알릴 때까지 걸리는 최장 시간 |  |
| `Impl.AnyUuidSel` | bool | UUID 선택을 지원하는 명령이 하나 이상 있음 |  |
| `Impl.AtomAcross` | bool | 컨트롤러가 원자 경계를 넘는 쓰기에도 원자성을 보장함 |  |
| `Impl.AtomBoundary` | bool | 대상 네임스페이스가 원자 경계를 지원함 |  |
| `Impl.Atomic32` | bool | 32비트 AtomicOp 요청을 처리하는 기능을 구현함 |  |
| `Impl.Atomic64` | bool | 64비트 AtomicOp 요청을 처리하는 기능을 구현함 |  |
| `Impl.AwunBlocks` | 0..65535 blocks | 구현이 모든 네임스페이스와 지원하는 모든 형식에서 정상 동작 중에 보장하는 실제 원자 쓰기 크기 (0부터 세는 값) |  |
| `Impl.AwupfBlocks` | 0..65535 blocks | 구현이 모든 네임스페이스와 지원하는 모든 형식에서 전원 차단이나 오류 중에 보장하는 실제 원자 쓰기 크기 (0부터 세는 값) |  |
| `Impl.BIST` | bool | BIST 레지스터를 구현함 |  |
| `Impl.BootPart` | bool | 컨트롤러가 부트 파티션을 지원함 |  |
| `Impl.BpProtect` | bool | 부트 파티션 보호를 지원함 | 8.13.3 |
| `Impl.CMB` | bool | 컨트롤러가 Controller Memory Buffer를 지원함 |  |
| `Impl.Cas128` | bool | 128비트 CAS 요청을 처리하는 기능을 구현함 |  |
| `Impl.ChecksLbaFields` | bool | 컨트롤러가 LBA Range Type 자료 구조의 필드 값을 검사함 |  |
| `Impl.ChecksLbaRange` | bool | 컨트롤러가 LBA Range Type 자료 구조의 범위 겹침을 검사함 |  |
| `Impl.CnsBasic` | bool | Identify의 CNS 00h와 01h와 02h와 03h를 모두 지원함 | Figure 248 |
| `Impl.CnsGranularity` | bool | Identify의 CNS 16h (Namespace Granularity List) 지원 | Figure 248 |
| `Impl.CnsNsMgmtLists` | bool | Identify의 CNS 10h와 11h와 12h와 13h (할당된 네임스페이스와 컨트롤러 목록) 지원 | Figure 248 |
| `Impl.CnsNvmSetList` | bool | Identify의 CNS 04h (NVM Set List) 지원 | Figure 248 |
| `Impl.CnsUuidList` | bool | Identify의 CNS 17h (UUID List) 지원 | Figure 248 |
| `Impl.CnsVirt` | bool | Identify의 CNS 14h와 15h (주 컨트롤러 능력과 부 컨트롤러 목록) 지원 | Figure 248 |
| `Impl.CompareWrite` | bool | Compare and Write 결합 명령을 처리함 | 6.2.1 |
| `Impl.CqesMax` | 4..15 | 구현이 쓸 수 있는 가장 큰 완료 큐 항목 크기의 지수 |  |
| `Impl.CritTemp` | 1..65535 kelvin | 정상 동작을 계속하지 못할 수 있는 위험한 과열로 보는 가장 낮은 Composite Temperature |  |
| `Impl.CtoDisable` | bool | Completion Timeout을 끄는 기능을 구현함 |  |
| `Impl.CtrlType` | CtrlType | 구현의 실제 컨트롤러 종류 |  |
| `Impl.DeallocZeroes` | bool | 대상 네임스페이스가 할당 해제된 블록의 데이터와 보호 정보를 뺀 메타데이터를 모두 0h로 읽게 하는 기능을 지원함 |  |
| `Impl.DirIdEnable` | bool | Identify 지시어의 Enable Directive 동작을 지원함 | Figure 512 |
| `Impl.DirIdReturn` | bool | Identify 지시어의 Return Parameters 동작을 지원함 | Figure 512 |
| `Impl.DirReceive` | bool | Directive Receive 명령을 지원함 |  |
| `Impl.DirSend` | bool | Directive Send 명령을 지원함 |  |
| `Impl.Directives` | bool | 컨트롤러가 지시어를 구현함 | 9 |
| `Impl.DomainFrom` | 0..119999 | NVM 서브시스템의 이름을 정한 기관이 도메인 이름을 소유하기 시작한 연월 |  |
| `Impl.DomainTo` | 0..119999 | NVM 서브시스템의 이름을 정한 기관이 도메인 이름을 소유한 마지막 연월 |  |
| `Impl.DtwinLatencyMax` | 1..4294967295 us | 구현이 대상 NVM Set의 DTWIN에서 I/O 명령에 대해 정한 지연 시간의 상한. 그 NVM Set의 모든 네임스페이스에 같은 값 |  |
| `Impl.EROM` | bool | Expansion ROM 레지스터를 구현함 |  |
| `Impl.EgSupport` | bool | 이 컨트롤러가 속한 NVM 서브시스템이 Endurance Group을 지원함 | 8.17 |
| `Impl.EndGroups` | 0..65535 | NVM 서브시스템에 있는 Endurance Group의 수 |  |
| `Impl.EraseAllNs` | bool | 포맷의 보안 삭제가 NVM 서브시스템의 모든 네임스페이스에 적용됨 |  |
| `Impl.ErrEntries` | 1..256 | 컨트롤러가 저장하는 Error Information 로그 항목의 최대 수 |  |
| `Impl.EstSlackReads` | 0..4294967295 | 동작 조건이 급격히 바뀌지 않았을 때 구현이 한 단계에 허용하는 읽기 추정값의 추가 감소량 |  |
| `Impl.EstSlackTime` | 0..4294967295 ms | 동작 조건이 급격히 바뀌지 않았을 때 구현이 한 단계에 허용하는 시간 추정값의 추가 감소량 |  |
| `Impl.EstSlackWrites` | 0..4294967295 | 동작 조건이 급격히 바뀌지 않았을 때 구현이 한 단계에 허용하는 쓰기 추정값의 추가 감소량 |  |
| `Impl.Eui64Unique` | bool | 컨트롤러가 전역 고유한 64비트 식별자를 제공할 수 있음 |  |
| `Impl.FeatSave` | bool | Set Features의 0이 아닌 Save와 Get Features의 0이 아닌 Select를 처리함 |  |
| `Impl.Flr` | bool | Function Level Reset을 구현함 |  |
| `Impl.FlushAll` | bool | NSID가 FFFFFFFFh인 Flush를 처리함 |  |
| `Impl.FmtAllNs` | bool | 보안 삭제가 아닌 포맷이 NVM 서브시스템의 모든 네임스페이스에 적용됨 |  |
| `Impl.FmtCrypto` | bool | Format NVM의 Cryptographic Erase를 수행함 |  |
| `Impl.FormFactorMinPower` | 0..6553500 | 장치가 따르는 폼 팩터 규격이 정한 가장 낮은 전력 값 (0.0001W 단위) |  |
| `Impl.FwAnyUnit` | bool | 펌웨어 이미지 조각의 크기와 정렬에 dword 외의 제한이 없음 |  |
| `Impl.FwNoReset` | bool | 컨트롤러가 리셋 없이 펌웨어를 활성화할 수 있음 |  |
| `Impl.FwPauseMax` | 0..10000000 ms | 리셋 없이 펌웨어를 활성화할 때 구현이 명령 처리를 멈추는 가장 긴 시간 |  |
| `Impl.FwSlot1RO` | bool | 펌웨어 슬롯 1에 쓸 수 없음 |  |
| `Impl.FwSlots` | 1..7 | 컨트롤러가 지원하는 펌웨어 슬롯의 수 | 8.1 |
| `Impl.FwUnitMin` | 1..255 | 구현이 실제로 받을 수 있는 가장 작은 이미지 조각의 크기와 정렬 단위 (4KiB 단위) |  |
| `Impl.FwugFits` | bool | 보고한 `IDC.FWUG`의 크기와 정렬을 지킨 조각이면 언제나 구현이 실제로 요구하는 단위에도 맞음. 보고한 값이 실제 단위의 배수라는 뜻이며 보고한 값이 0h나 FFh이면 의미가 없음 |  |
| `Impl.GetLbaStatus` | bool | NVM 서브시스템이 Get LBA Status 기능(8.22)을 지원함 | 8.22 |
| `Impl.HostId128` | bool | 128비트 Host Identifier를 지원함 |  |
| `Impl.HostId64` | bool | 컨트롤러가 64비트 Host Identifier를 지원함 |  |
| `Impl.IoQueues` | bool | 컨트롤러가 I/O 큐를 지원함 |  |
| `Impl.IopsAligned` | 0..4294967295 | 스트림을 쓰지 않고 네임스페이스가 보고한 성능 속성(권장 크기와 정렬, 최적 쓰기 크기, 최적 I/O 경계, 원자 경계)을 모두 지킨 작업 부하에서 잰 초당 처리 블록 수 |  |
| `Impl.IopsUnaligned` | 0..4294967295 | 스트림을 쓰지 않고 이 성능 속성을 지키지 않은 것만 다른 같은 작업 부하에서 잰 초당 처리 블록 수 |  |
| `Impl.KaHasMax` | bool | 전송 방식의 바인딩 규격이 Keep Alive Timeout의 최댓값을 정함. PCIe는 정하지 않음 | 7.12 |
| `Impl.KaMax` | 1..4294967295 ms | 전송 방식의 바인딩 규격이 정한 Keep Alive Timeout의 최댓값 |  |
| `Impl.KaMin` | 0..4294967295 ms | 전송 방식이나 구현이 지원하는 Keep Alive Timeout의 최솟값 |  |
| `Impl.KaRequired` | bool | 전송 방식의 바인딩 규격이 Keep Alive 기능을 필수로 요구함. PCIe는 요구하지 않음 | 7.12 |
| `Impl.KaSupport` | bool | 컨트롤러가 Keep Alive 기능을 지원함 | 7.12 |
| `Impl.KaTraffic` | bool | 명령 처리로도 Keep Alive 타이머를 다시 시작함 | 7.12.2 |
| `Impl.KaUnit` | 1..65535 | 구현이 쓰는 Keep Alive 타이머의 단위 (100ms). `Impl.KaSupport`가 1일 때만 의미가 있음 |  |
| `Impl.LID_ANA` | bool | Get Log Page가 로그 0Ch를 지원함 |  |
| `Impl.LID_ChangedNs` | bool | Get Log Page가 로그 04h를 지원함 |  |
| `Impl.LID_CmdEffects` | bool | Get Log Page가 로그 05h를 지원함 |  |
| `Impl.LID_Discovery` | bool | Get Log Page가 로그 70h를 지원함 |  |
| `Impl.LID_EnduranceEvent` | bool | Get Log Page가 로그 0Fh를 지원함 |  |
| `Impl.LID_EnduranceGroup` | bool | Get Log Page가 로그 09h를 지원함 |  |
| `Impl.LID_Error` | bool | Get Log Page가 로그 01h를 지원함 |  |
| `Impl.LID_FwSlot` | bool | Get Log Page가 로그 03h를 지원함 |  |
| `Impl.LID_LbaStatus` | bool | Get Log Page가 로그 0Eh를 지원함 |  |
| `Impl.LID_PersistentEvent` | bool | Get Log Page가 로그 0Dh를 지원함 |  |
| `Impl.LID_PredLatEvent` | bool | Get Log Page가 로그 0Bh를 지원함 |  |
| `Impl.LID_PredLatPerSet` | bool | Get Log Page가 로그 0Ah를 지원함 |  |
| `Impl.LID_ResvNotification` | bool | Get Log Page가 로그 80h를 지원함 |  |
| `Impl.LID_SanitizeStatus` | bool | Get Log Page가 로그 81h를 지원함 |  |
| `Impl.LID_SelfTest` | bool | Get Log Page가 로그 06h를 지원함 |  |
| `Impl.LID_Smart` | bool | Get Log Page가 로그 02h를 지원함 |  |
| `Impl.LID_Telemetry` | bool | Get Log Page가 로그 07h와 08h를 지원하고 Telemetry Log Notices 이벤트를 보낼 수 있음 |  |
| `Impl.LID_Vendor` | bool | Get Log Page가 이 명령이 요청할 공급사 고유 로그를 지원함 |  |
| `Impl.Lbaf0Rank` | 0..3 | 큐 깊이 32의 4 KiB 읽기로 비교했을 때 LBA 형식 0이 지원하는 다른 LBA 형식에 대해 실제로 갖는 성능 등급. 0이 가장 좋고 3이 떨어짐 |  |
| `Impl.LogExtended` | bool | Get Log Page가 32비트 dword 수와 로그 페이지 오프셋을 처리함 |  |
| `Impl.LrLimitRead` | 0..4294967295 ms | LR이 1인 Read가 매체 오류의 복구에 쓰는 시간의 한도 |  |
| `Impl.LrLimitVerify` | 0..4294967295 ms | LR이 1인 Verify가 매체 오류의 복구에 쓰는 시간의 한도 |  |
| `Impl.MSI` | bool | MSI Capability를 지원함 |  |
| `Impl.MSIX` | bool | MSI-X Capability를 지원함 |  |
| `Impl.MaxRegOffset` | 0..1073741823 dwords | 구현된 레지스터의 가장 큰 dword 오프셋 |  |
| `Impl.Msi64` | bool | 64비트 주소로 MSI 메시지를 보내는 기능을 구현함 |  |
| `Impl.MsiVectors` | 1..32 | 컨트롤러가 요청하려는 MSI 인터럽트 벡터의 수 |  |
| `Impl.NeedContigQ` | bool | 구현이 물리적으로 연속인 I/O 큐만 다룰 수 있음 |  |
| `Impl.NeedsDsi` | bool | 구현이 표준 초기화 외에 장치 고유의 초기화를 필요로 함 |  |
| `Impl.NguidUnique` | bool | 컨트롤러가 전역 고유한 128비트 식별자를 제공할 수 있음 |  |
| `Impl.NopsPermissive` | bool | 비동작 전력 상태의 전력을 잠시 넘겨도 되는지를 호스트가 정하는 기능을 지원함 | 5.21.1.17 |
| `Impl.NsEndGroup` | 1..65535 | 대상 네임스페이스가 속한 NVM Set이 실제로 연결된 Endurance Group의 번호 |  |
| `Impl.NsResv` | bool | 대상 네임스페이스가 예약 기능을 구현함 | 8.8 |
| `Impl.NvmSetCount` | 0..65535 | NVM 서브시스템에 있는 NVM Set의 수 |  |
| `Impl.NvmSetIdInCmds` | bool | NVM Set Identifier를 사용하는 모든 명령에서 그 필드를 해석하는 기능을 구현함 | Figure 136 |
| `Impl.NvmSets` | bool | 컨트롤러가 NVM Set을 지원함 | 4.9 |
| `Impl.OpNsAttach` | bool | 컨트롤러가 Namespace Attachment 명령을 지원함 |  |
| `Impl.OpNsMgmt` | bool | 컨트롤러가 Namespace Management 명령을 지원함 |  |
| `Impl.OtherReadLatency` | PerfOrder | 비교하려고 임의로 고른 지원하는 다른 전력 상태의 실제 읽기 지연을 대상 전력 상태와 견준 결과 |  |
| `Impl.OtherReadTput` | PerfOrder | 비교하려고 임의로 고른 지원하는 다른 전력 상태의 실제 읽기 처리량을 대상 전력 상태와 견준 결과 |  |
| `Impl.OtherWriteLatency` | PerfOrder | 비교하려고 임의로 고른 지원하는 다른 전력 상태의 실제 쓰기 지연을 대상 전력 상태와 견준 결과 |  |
| `Impl.OtherWriteTput` | PerfOrder | 비교하려고 임의로 고른 지원하는 다른 전력 상태의 실제 쓰기 처리량을 대상 전력 상태와 견준 결과 |  |
| `Impl.OwnClock` | bool | 커넥터의 기준 클록과 관계없는 독립 클록을 사용함 |  |
| `Impl.PLM` | bool | NVM 서브시스템이 Predictable Latency Mode를 지원함 | 8.18 |
| `Impl.PMR` | bool | 컨트롤러가 Persistent Memory Region을 지원함 |  |
| `Impl.PciFn` | PciFn | 이 컨트롤러가 속한 Function의 종류 |  |
| `Impl.PeerSubsysUid` | 0..340282366920938463463374607431768211455 | 같은 NVM 서브시스템에 있는 임의의 컨트롤러 하나가 알리는 NVM 서브시스템 고유 식별자의 바이트열을 대표하는 값 |  |
| `Impl.PelMaxEvents` | 0..4294967295 | Persistent Event Log가 저장할 수 있는 이벤트의 최대 수 |  |
| `Impl.PmrHostAddr` | bool | 호스트가 준 주소로 PMR을 참조하는 기능을 구현함 |  |
| `Impl.PowerStates` | 1..32 | 컨트롤러가 지원하는 전력 상태의 수 | 8.4 |
| `Impl.Ps0Active` | 1..65535 | 전력 상태 0에서 `PSD.APW`가 가리키는 작업 부하를 처리할 때 10초 구간의 가장 큰 평균 전력을 `PSD.APS`의 단위로 나타낸 값 | Figure 252 |
| `Impl.Ps0EnterMax` | 0..4294967295 us | 전력 상태 0으로 들어가는 데 걸리는 최대 시간 |  |
| `Impl.Ps0ExitMax` | 0..4294967295 us | 전력 상태 0에서 나오는 데 걸리는 최대 시간 |  |
| `Impl.Ps0Idle` | 1..65535 | 전력 상태 0에서 10초 동안 쉰 NVM 서브시스템이 그 뒤 30초 동안 쓰는 전형적인 평균 전력을 `PSD.IPS`의 단위로 나타낸 값 | Figure 252 |
| `Impl.Ps0MaxPower` | 1..6553500 | 전력 상태 0에서 NVM 서브시스템이 계속해서 쓰는 최대 전력 (0.0001W 단위) |  |
| `Impl.Ps0Nops` | bool | 전력 상태 0에서 컨트롤러가 I/O 명령을 처리하지 않음 |  |
| `Impl.QueueCmds` | 1..65535 | 컨트롤러가 큐 하나에서 한꺼번에 처리하는 명령의 최대 수 |  |
| `Impl.RPMB_WpAuth` | bool | RPMB 장치 구성 블록의 쓰기 보호 인증 제어 필드를 지원함 | Figure 467 |
| `Impl.RRL` | bool | 구현이 Read Recovery Level을 지원함 |  |
| `Impl.RabExp` | 0..255 | 구현이 권장하는 Arbitration Burst의 지수 |  |
| `Impl.RegCMBMSC` | bool | CMBMSC 레지스터를 구현함 |  |
| `Impl.RegCMBSTS` | bool | CMBSTS 레지스터를 구현함 |  |
| `Impl.RegMUA` | bool | MSI 메시지 상위 주소 레지스터(MUA)를 구현함 | Figure 38 |
| `Impl.RegPMRMSCL` | bool | PMRMSCL 레지스터를 구현함 |  |
| `Impl.RegPMRMSCU` | bool | PMRMSCU 레지스터를 구현함 |  |
| `Impl.Resv` | bool | 컨트롤러가 예약 기능을 구현함 | 8.8 |
| `Impl.RoleErrReport` | bool | 역할 기반 오류 보고를 구현함 |  |
| `Impl.RrlMask` | 0..65535 | 구현이 실제로 제공하는 Read Recovery Level의 비트 모음 | 8.16 |
| `Impl.Rtd3Enter` | 0..4294967295 us | 구현이 RTD3로 들어가는 데 보통 걸리는 시간 | 8.4.4 |
| `Impl.Rtd3Resume` | 0..4294967295 us | 구현이 RTD3에서 돌아오는 데 걸릴 것으로 예상하는 시간 | 8.4.4 |
| `Impl.SRIOV` | bool | NVM 서브시스템이 SR-IOV를 지원함 | 8.5.4 |
| `Impl.SanBlockErase` | bool | 컨트롤러가 Block Erase 방식의 작업을 수행할 수 있음 |  |
| `Impl.SanCryptoErase` | bool | 컨트롤러가 Crypto Erase 방식의 작업을 수행할 수 있음 |  |
| `Impl.SanOverwrite` | bool | 컨트롤러가 Overwrite 방식의 작업을 수행할 수 있음 |  |
| `Impl.Sanitize` | bool | 컨트롤러가 Sanitize 명령을 지원함 |  |
| `Impl.SanitizeInCmb` | bool | Admin 제출 큐나 Admin 완료 큐가 CMB에 있을 때 Sanitize 명령을 지원함 |  |
| `Impl.SglTransportSub` | bool | 구현이 전송 방식이 정의한 하위 종류(Ah~Fh)를 지원함 |  |
| `Impl.SglVendor` | bool | 구현이 공급사 고유 SGL 서술자를 지원함 |  |
| `Impl.SmartCritWarn` | bool | SMART / Health 로그의 Critical Warning을 지원함 |  |
| `Impl.SmartPerNs` | bool | SMART 로그를 네임스페이스별로 제공함 |  |
| `Impl.SqAssoc` | bool | 컨트롤러가 제출 큐와 NVM Set의 연결을 지원함 | 8.23 |
| `Impl.SqesMax` | 6..15 | 구현이 받을 수 있는 가장 큰 제출 큐 항목 크기의 지수 |  |
| `Impl.StOnePerSubsys` | bool | NVM 서브시스템이 자체 시험을 컨트롤러마다 하나씩이 아니라 전체에서 하나만 수행할 수 있음 |  |
| `Impl.StrAllocate` | bool | Streams의 Allocate Resources 동작(Receive 03h)을 지원함 | Figure 516 |
| `Impl.StrReleaseId` | bool | Streams의 Release Identifier 동작(Send 01h)을 지원함 | Figure 516 |
| `Impl.StrReleaseRes` | bool | Streams의 Release Resources 동작(Send 02h)을 지원함 | Figure 516 |
| `Impl.StrReturn` | bool | Streams의 Return Parameters 동작(Receive 01h)을 지원함 | Figure 516 |
| `Impl.StrStatus` | bool | Streams의 Get Status 동작(Receive 02h)을 지원함 | Figure 516 |
| `Impl.Streams` | bool | 컨트롤러가 Streams 지시어를 지원함 | 9.3 |
| `Impl.SubsysUid` | 0..340282366920938463463374607431768211455 | 컨트롤러가 알리는 NVM 서브시스템 고유 식별자의 바이트열을 대표하는 값. SUBNQN이 없으면 7.11절에 따라 만든 이름을 씀 | 7.11 |
| `Impl.ThinProv` | bool | 컨트롤러가 씬 프로비저닝을 지원함 |  |
| `Impl.TmtCounters` | bool | SMART 로그의 Thermal Management Temperature 전환 횟수와 누적 시간 필드를 구현함 |  |
| `Impl.Transport` | Transport | 구현이 따르는 전송 방식 |  |
| `Impl.Type3RefAborts` | bool | 유형 3 네임스페이스에서 PRCHK 비트 0이 1이라는 이유로 명령을 중단하는 구현임 |  |
| `Impl.UsesMaxcmd` | bool | 컨트롤러가 큐 하나에서 동시에 처리하는 명령의 최대 수를 MAXCMD로 보고함 |  |
| `Impl.Virt` | bool | NVM 서브시스템이 Virtualization Enhancements를 지원함 | 8.5 |
| `Impl.VirtRole` | VirtRole | 이 컨트롤러의 역할 |  |
| `Impl.VsAdminStandard` | bool | 모든 공급사 고유 Admin 명령이 실제로 Figure 107의 형식을 씀 |  |
| `Impl.VsIoStandard` | bool | 모든 공급사 고유 I/O 명령이 실제로 Figure 107의 형식을 씀 |  |
| `Impl.WP` | bool | 구현이 보호 안 함과 쓰기 보호 상태를 지원함 | 8.19 |
| `Impl.WarnTemp` | 1..65535 kelvin | 동작은 계속하지만 과열로 보는 가장 낮은 Composite Temperature |  |
| `Impl.WpPermanent` | bool | 구현이 영구 쓰기 보호 상태를 지원함 | 8.19 |
| `Impl.WpUntilPC` | bool | 구현이 전원 주기까지의 쓰기 보호 상태를 지원함 | 8.19 |
| `Impl.WriteCache` | bool | 컨트롤러에 휘발성 쓰기 캐시가 있음 |  |
| `Impl.XferExp` | 1..255 | 구현이 받을 수 있는 최대 데이터 전송 크기의 지수 (CAP.MPSMIN이 나타내는 최소 메모리 페이지 크기 단위). `Impl.XferLimited`가 1일 때만 의미가 있음 |  |
| `Impl.XferLimited` | bool | 구현이 데이터 전송 크기에 한계를 둠 |  |
| `Int.Vector` | 0..65535 | 살펴보는 임의의 인터럽트 벡터 하나의 번호 (I/O 완료 큐에 연결된 벡터) |  |
| `LBAF.AnyMS` | 0..65535 bytes | 네임스페이스가 지원하는 LBA 형식 가운데 임의로 고른 하나의 MS. 이 값으로 쓴 계약은 지원하는 모든 형식에서 성립한다 | Figure 250 |
| `LBAF.Count` | 1..16 | 네임스페이스가 지원하는 LBA 형식의 수 | Figure 249 |
| `LBAF.LastIndex` | 0..15 | 지원하는 LBA 형식이 들어 있는 가장 큰 표 번호 (LBAF0~LBAF15) | Figure 249 |
| `LBAF0.LBADS` | 0..255 | LBA 형식 0의 데이터 크기 지수. 0이면 지금 쓸 수 없는 형식 | Figure 250 |
| `LBAF0.MS` | 0..65535 bytes | LBA 형식 0의 블록당 메타데이터 크기 | Figure 250 |
| `LBAF0.RP` | 0..3 | LBA 형식 0의 상대 성능. 0이 가장 좋고 3이 떨어짐 | Figure 250 |
| `LOG.PEL_SEB_ChangeNs` | bool | Supported Events Bitmap 비트 6 | Figure 215 |
| `LOG.PEL_SEB_FormatDone` | bool | Supported Events Bitmap 비트 8 | Figure 215 |
| `LOG.PEL_SEB_FormatStart` | bool | Supported Events Bitmap 비트 7 | Figure 215 |
| `LOG.PEL_SEB_FwCommit` | bool | Supported Events Bitmap 비트 2 | Figure 215 |
| `LOG.PEL_SEB_HwError` | bool | Supported Events Bitmap 비트 5 | Figure 215 |
| `LOG.PEL_SEB_PowerOnReset` | bool | Supported Events Bitmap 비트 4 | Figure 215 |
| `LOG.PEL_SEB_SanitizeDone` | bool | Supported Events Bitmap 비트 10 | Figure 215 |
| `LOG.PEL_SEB_SanitizeStart` | bool | Supported Events Bitmap 비트 9 | Figure 215 |
| `LOG.PEL_SEB_SetFeature` | bool | Supported Events Bitmap 비트 11 | Figure 215 |
| `LOG.PEL_SEB_SmartSnapshot` | bool | Supported Events Bitmap 비트 1 | Figure 215 |
| `LOG.PEL_SEB_TCG` | bool | Supported Events Bitmap 비트 223 | Figure 215 |
| `LOG.PEL_SEB_TelemetryCreate` | bool | Supported Events Bitmap 비트 12 | Figure 215 |
| `LOG.PEL_SEB_Thermal` | bool | Supported Events Bitmap 비트 13 | Figure 215 |
| `LOG.PEL_SEB_TimestampChange` | bool | Supported Events Bitmap 비트 3 | Figure 215 |
| `LOG.PEL_SEB_Vendor` | bool | Supported Events Bitmap 비트 222 | Figure 215 |
| `LOG.PLPS_DtwinTimeMax` | 0..18446744073709551615 ms | DTWIN에 머물 수 있는 최장 시간 (DTWIN Time Maximum) | Figure 209 |
| `LOG.PLPS_NdwinTimeMinHigh` | 0..18446744073709551615 ms | DTWIN에 최장 시간 머문 뒤 NDWIN에 있어야 하는 최소 시간 (NDWIN Time Minimum High) | Figure 209 |
| `LOG.PLPS_ReadsTypical` | 0..18446744073709551615 | DTWIN 동안 할 수 있는 4KiB 임의 읽기의 대표 횟수 (DTWIN Reads Typical) | Figure 209 |
| `LOG.PLPS_WritesTypical` | 0..18446744073709551615 | DTWIN 동안 할 수 있는 최적 쓰기 크기 단위 쓰기의 대표 횟수 (DTWIN Writes Typical) | Figure 209 |
| `LSI.AnySupported` | 0..65535 | 컨트롤러가 지원하는 보고 간격 가운데 임의의 하나 (100ms 단위) |  |
| `LSI.LSIPI` | 0..65535 | LBA Status Information Poll Interval (100ms 단위. 호스트가 바꿀 수 없음) | Figure 316 |
| `Life.PelEvents` | 0..4294967295 | 사용 수명 동안 쌓일 이벤트의 수를 설계에서 추정한 값 |  |
| `Life.PelSize` | 0..4294967295 | 사용 수명 동안 쌓일 Persistent Event Log의 크기를 설계에서 추정한 값 (64KiB 단위) |  |
| `MC.C64` | bool | 64비트 주소의 MSI 메시지를 만들 수 있음을 알리는 비트 | Figure 36 |
| `MC.MMC` | 0..5 | 컨트롤러가 요청하는 MSI 메시지 수의 지수 (2^값개) | Figure 36 |
| `MLT.MLT` | 0..255 | Master Latency Timer 레지스터의 값 | Figure 17 |
| `MPBA.PBAO` | 0..4294967295 bytes | BAR 시작 주소에서 MSI-X PBA까지의 오프셋 | Figure 46 |
| `MPBA.PBIR` | 0..7 | MSI-X PBA가 놓인 BAR의 번호 | Figure 46 |
| `MTAB.TBIR` | 0..7 | MSI-X Table이 놓인 BAR의 번호 | Figure 45 |
| `MTAB.TO` | 0..4294967295 bytes | BAR 시작 주소에서 MSI-X Table까지의 오프셋 | Figure 45 |
| `MXC.TS` | 0..2047 | MSI-X Table의 항목 수에서 1을 뺀 값 | Figure 44 |
| `Mfr.SubsysVendorId` | 0..65535 | PCI SIG가 서브시스템 업체에 실제로 부여한 번호 |  |
| `Mfr.VendorId` | 0..65535 | PCI SIG가 컨트롤러 업체에 실제로 부여한 번호 |  |
| `NGL.DescOfFormat` | 0..15 | 고른 LBA 형식에 적용되는 디스크립터의 번호 |  |
| `NGL.Format` | 0..15 | 네임스페이스가 지원하는 LBA 형식 가운데 임의로 고른 하나의 번호 |  |
| `NGL.LastNonzero` | 0..15 | 값이 0h가 아닌 디스크립터의 가장 큰 번호. 모두 0h이면 0 | Figure 259 |
| `NGL.Mapping` | bool | 디스크립터마다 번호가 같은 LBA 형식에 적용됨 (Granularity Descriptor Mapping 비트) | Figure 259 |
| `NGL.NumDesc` | 0..255 | 유효한 디스크립터의 수 (0부터 세는 값) | Figure 259 |
| `NS.AllocBytes` | 1..340282366920938463463374607431768211455 bytes | 대상 네임스페이스에 실제로 할당된 NVM의 크기 |  |
| `NS.CapBlocks` | 0..18446744073709551615 blocks | 대상 네임스페이스에 한꺼번에 할당할 수 있는 논리 블록의 실제 최대 수. 예비 블록은 세지 않음 |  |
| `NS.Controllers` | 1..65535 | 대상 네임스페이스에 접근할 수 있는 컨트롤러의 최대 수 |  |
| `NS.DeallocError` | bool | 대상 네임스페이스가 할당 해제되었거나 쓰지 않은 블록의 오류를 낼 수 있음 | 6.7.1.1 |
| `NS.FormatExtended` | bool | 대상 네임스페이스를 메타데이터를 데이터에 이어 붙여 전송하도록 실제로 포맷함 |  |
| `NS.FormatIndex` | 0..15 | 대상 네임스페이스를 실제로 포맷한 LBA 형식의 번호 |  |
| `NS.FormatPi` | PiType | 대상 네임스페이스를 실제로 포맷한 보호 정보의 유형 |  |
| `NS.FormatPiFirst8` | bool | 대상 네임스페이스를 보호 정보를 메타데이터의 처음 8바이트로 전송하도록 실제로 포맷함 |  |
| `NS.HasAtomics` | bool | 대상 네임스페이스가 NAWUN과 NAWUPF와 NACWU를 정의함 | 6.4 |
| `NS.HasPerfHints` | bool | 대상 네임스페이스가 NPWG와 NPWA와 NPDG와 NPDA와 NOWS를 정의함 | 8.25 |
| `NS.IdsNeverReused` | bool | 대상 네임스페이스의 0이 아닌 NGUID와 EUI64를 컨트롤러가 다시 쓰지 않음 | 7.11 |
| `NS.NsidHere` | 1..4294967294 | 이 컨트롤러가 대상 네임스페이스에 쓰는 NSID |  |
| `NS.NsidPeer` | 1..4294967294 | 대상 네임스페이스를 공유하는 다른 컨트롤러가 그 네임스페이스에 쓰는 NSID |  |
| `NS.PeerShares` | bool | 대상 네임스페이스에 같은 NVM 서브시스템의 다른 컨트롤러도 접근할 수 있음 |  |
| `NS.SizeBlocks` | 0..18446744073709551615 blocks | 대상 네임스페이스에 실제로 있는 논리 블록의 수 |  |
| `NS.TakesMetaExtended` | bool | 대상 네임스페이스가 데이터에 이어 붙인 메타데이터의 전송을 실제로 지원함 |  |
| `NS.TakesMetaSeparate` | bool | 대상 네임스페이스가 별도 버퍼를 쓰는 메타데이터의 전송을 실제로 지원함 |  |
| `NS.TakesPi1` | bool | 대상 네임스페이스가 보호 정보 Type 1을 실제로 지원함 |  |
| `NS.TakesPi2` | bool | 대상 네임스페이스가 보호 정보 Type 2을 실제로 지원함 |  |
| `NS.TakesPi3` | bool | 대상 네임스페이스가 보호 정보 Type 3을 실제로 지원함 |  |
| `NS.TakesPiFirst8` | bool | 대상 네임스페이스가 메타데이터의 처음 8바이트로 보호 정보를 전송하는 방식을 실제로 지원함 |  |
| `NS.TakesPiLast8` | bool | 대상 네임스페이스가 메타데이터의 마지막 8바이트로 보호 정보를 전송하는 방식을 실제로 지원함 |  |
| `NS.ThinProv` | bool | 대상 네임스페이스가 씬 프로비저닝을 실제로 제공함 | 6.1.7 |
| `NVMSET.AnyId` | 1..65535 | NVM 서브시스템에 있는 NVM Set 가운데 임의로 고른 하나의 번호. 이 값으로 쓴 계약은 모든 NVM Set에서 성립한다 |  |
| `NVMSET.ENDGID` | 0..65535 | NVM Set List에 있는 임의의 NVM Set에 대해 보고하는 Endurance Group 번호. 0이면 없음 | Figure 255 |
| `NVMSET.MixedFormats` | bool | NVM Set 안의 네임스페이스들이 서로 다른 LBA 형식을 써서 하나의 최적 쓰기 크기를 정할 수 없음 |  |
| `NVMSET.OptWriteSize` | 0..4294967295 bytes | 대상 네임스페이스가 속한 NVM Set의 최적 쓰기 크기. 0이면 지정하지 않음 | Figure 255 |
| `NsPair.SameNs` | bool | 그렇게 고른 두 네임스페이스가 물리적으로 같은 네임스페이스임 |  |
| `NsPair.SameNsid` | bool | 같은 NVM 서브시스템의 두 컨트롤러에서 하나씩 임의로 고른 네임스페이스의 NSID가 같음 |  |
| `NsPair.Shared` | bool | 그렇게 고른 두 네임스페이스 가운데 하나 이상이 공유 네임스페이스임 |  |
| `OtherNs.RESCAP_Any` | bool | 같은 NVM 서브시스템에 있는 다른 네임스페이스가 예약을 지원함 |  |
| `PC.DSI` | bool | 장치 고유 초기화가 필요함을 알리는 비트 | Figure 32 |
| `PC.PMEC` | bool | PME#을 만드는 데 PCI 클록이 필요함을 알리는 비트 | Figure 32 |
| `PC.ViType` | VecType | 주 컨트롤러의 인터럽트 자원이 다루는 벡터의 종류 |  |
| `PCC.CRT_VI` | bool | 인터럽트 자원(VI)의 할당 지원 (CRT 비트 1) | Figure 256 |
| `PCC.CRT_VQ` | bool | 큐 자원(VQ)의 할당 지원 (CRT 비트 0) | Figure 256 |
| `PCC.VIFRSM` | 0..65535 | 부 컨트롤러 하나에 할당할 수 있는 가변 인터럽트 자원의 최댓값 | Figure 256 |
| `PCC.VIFRT` | 0..4294967295 | 주 컨트롤러와 부 컨트롤러가 나누어 쓰는 가변 인터럽트 자원의 총수 | Figure 256 |
| `PCC.VIPRT` | 0..65535 | 주 컨트롤러의 고정 인터럽트 자원 수 | Figure 256 |
| `PCC.VQFRSM` | 0..65535 | 부 컨트롤러 하나에 할당할 수 있는 가변 큐 자원의 최댓값 | Figure 256 |
| `PCC.VQFRT` | 0..4294967295 | 주 컨트롤러와 부 컨트롤러가 나누어 쓰는 가변 큐 자원의 총수 | Figure 256 |
| `PCC.VQPRT` | 0..65535 | 주 컨트롤러의 고정 큐 자원 수 | Figure 256 |
| `PCI.FuncCount` | 1..65536 | 컨트롤러가 있는 PCI Express 장치의 Function 수 (Virtual Function 포함) |  |
| `PCI.FuncNo` | 0..255 | 컨트롤러가 연결된 PCI Function 번호 |  |
| `PCI.SSVID` | 0..65535 | PCI 헤더의 SS 레지스터가 보고하는 Subsystem Vendor ID | 2.1.17 |
| `PCI.VID` | 0..65535 | PCI 헤더의 ID 레지스터가 보고하는 Vendor ID | 2.1.1 |
| `PEL.CtrlIsPrimary` | bool | NVM 서브시스템에서 살펴보는 컨트롤러가 주 컨트롤러임 (임의로 고른 하나) |  |
| `PLM.SetObserved` | 1..65535 | 살펴보는 임의의 NVM Set 하나의 번호 |  |
| `PMR.Size` | 4096..281474976710655 bytes | PMR의 크기 |  |
| `PMRCAP.CMSS` | bool | 호스트가 준 주소로 PMR을 참조하는 기능의 지원 표시 | Figure 91 |
| `PMRCAP.PMRTO` | 0..255 | PMR 준비 상태 전환을 기다릴 최소 시간 | Figure 91 |
| `PMRCAP.PMRTU` | Pmrtu | PMRTO의 단위 | Figure 91 |
| `PMRCAP.RDS` | bool | 컨트롤러에서 호스트로 보내는 데이터를 PMR에 두는 것을 지원 | Figure 91 |
| `PMRCAP.WBM_MemRead` | bool | PMR 메모리 읽기로 쓰기 완료를 보장하는 방식 지원 (PMRWBM 비트 0) | Figure 91 |
| `PMRCAP.WBM_StsRead` | bool | PMRSTS 읽기로 쓰기 완료를 보장하는 방식 지원 (PMRWBM 비트 1) | Figure 91 |
| `PMRCAP.WDS` | bool | 호스트에서 컨트롤러로 보내는 데이터를 PMR에 두는 것을 지원 | Figure 91 |
| `PMREBS.RBB` | bool | 겹치지 않는 읽기가 버퍼의 쓰기를 앞지름을 알리는 비트 | Figure 94 |
| `PSD.ACTP` | 0..65535 | 대상 전력 상태의 활성 전력 (APS 단위). 0이면 보고하지 않음 | Figure 252 |
| `PSD.APS` | PowerScale | 대상 전력 상태의 활성 전력 단위 | Figure 252 |
| `PSD.APW` | Apw | 대상 전력 상태의 활성 전력을 잰 작업 부하 | Figure 252 |
| `PSD.ActpWindow` | 1..100000000 ms | 보고한 활성 전력의 평균을 낸 구간의 길이 |  |
| `PSD.ActpWorkloadTime` | 1..100000000 ms | 활성 전력을 재는 작업 부하가 이 상태에서 끝나기까지 걸리는 시간 |  |
| `PSD.DefaultIndex` | 0..31 | 리셋 뒤의 기본 전력 상태 번호 | 8.4 |
| `PSD.DefaultMaxPower` | 0..6553500 | 기본 전력 상태의 최대 전력 (0.0001W 단위) |  |
| `PSD.DefaultNOPS` | bool | 기본 전력 상태가 비동작 상태임 |  |
| `PSD.ENLAT` | 0..4294967295 us | 대상 전력 상태의 최대 진입 지연. 0이면 보고하지 않음 | Figure 252 |
| `PSD.EXLAT` | 0..4294967295 us | 대상 전력 상태의 최대 이탈 지연. 0이면 보고하지 않음 | Figure 252 |
| `PSD.IDLP` | 0..65535 | 대상 전력 상태의 유휴 전력 (IPS 단위). 0이면 보고하지 않음 | Figure 252 |
| `PSD.IPS` | PowerScale | 대상 전력 상태의 유휴 전력 단위 | Figure 252 |
| `PSD.Index` | 0..31 | 대상 전력 상태의 번호 | Figure 252 |
| `PSD.MaxPower` | 0..6553500 | 대상 전력 상태의 최대 전력 (MP에 MXPS 단위를 적용해 0.0001W 단위로 바꾼 값) | Figure 252 |
| `PSD.NOPS` | bool | 대상 전력 상태가 비동작 상태임 | Figure 252 |
| `PSD.NextMaxPower` | 0..6553500 | 대상 전력 상태보다 번호가 하나 큰 전력 상태의 최대 전력 (0.0001W 단위) | Figure 252 |
| `PSD.NextRRL` | 0..31 | 대상 전력 상태보다 번호가 하나 큰 전력 상태의 상대 읽기 지연 순위 | Figure 252 |
| `PSD.NextRRT` | 0..31 | 대상 전력 상태보다 번호가 하나 큰 전력 상태의 상대 읽기 처리량 순위 | Figure 252 |
| `PSD.NextRWL` | 0..31 | 대상 전력 상태보다 번호가 하나 큰 전력 상태의 상대 쓰기 지연 순위 | Figure 252 |
| `PSD.NextRWT` | 0..31 | 대상 전력 상태보다 번호가 하나 큰 전력 상태의 상대 쓰기 처리량 순위 | Figure 252 |
| `PSD.OtherRRL` | 0..31 | 비교하려고 임의로 고른 지원하는 다른 전력 상태의 상대 읽기 지연 순위 | Figure 252 |
| `PSD.OtherRRT` | 0..31 | 비교하려고 임의로 고른 지원하는 다른 전력 상태의 상대 읽기 처리량 순위 | Figure 252 |
| `PSD.OtherRWL` | 0..31 | 비교하려고 임의로 고른 지원하는 다른 전력 상태의 상대 쓰기 지연 순위 | Figure 252 |
| `PSD.OtherRWT` | 0..31 | 비교하려고 임의로 고른 지원하는 다른 전력 상태의 상대 쓰기 처리량 순위 | Figure 252 |
| `PSD.RRL` | 0..31 | 대상 전력 상태의 상대 읽기 지연 순위 | Figure 252 |
| `PSD.RRT` | 0..31 | 대상 전력 상태의 상대 읽기 처리량 순위 | Figure 252 |
| `PSD.RWL` | 0..31 | 대상 전력 상태의 상대 쓰기 지연 순위 | Figure 252 |
| `PSD.RWT` | 0..31 | 대상 전력 상태의 상대 쓰기 처리량 순위 | Figure 252 |
| `PSD.WindowActp` | 0..65535 | 활성 전력을 재는 작업 부하 중 임의로 고른 10초 구간의 평균 전력 (ACTP와 같은 단위와 반올림) |  |
| `PXCAP.DPT` | 0..15 | PCI Express 장치 종류 필드. 0h는 PCI Express Endpoint | Figure 49 |
| `PXDCAP.FLRC` | bool | Function Level Reset 지원을 알리는 비트 | Figure 50 |
| `PXDCAP.RER` | bool | 역할 기반 오류 보고 지원을 알리는 비트 | Figure 50 |
| `PXDCAP2.AOCS32` | bool | 32비트 AtomicOp Completer 지원을 알리는 비트 | Figure 56 |
| `PXDCAP2.AOCS64` | bool | 64비트 AtomicOp Completer 지원을 알리는 비트 | Figure 56 |
| `PXDCAP2.CCS128` | bool | 128비트 CAS Completer 지원을 알리는 비트 | Figure 56 |
| `PXDCAP2.CTDS` | bool | Completion Timeout을 끄는 기능의 지원을 알리는 비트 | Figure 56 |
| `PXDCAP2.EETPS` | bool | End-End TLP Prefix를 받을 수 있음을 알리는 비트 | Figure 56 |
| `PXDCAP2.MEETP` | 1..4 | 지원하는 End-End TLP Prefix의 최대 수 (부호를 푼 값) | Figure 56 |
| `PXLCAP.CPM` | bool | L1과 L2/L3 Ready에서 기준 클록이 꺼져도 되는지를 알리는 비트 | Figure 53 |
| `PXLS.SCC` | bool | 커넥터가 주는 기준 클록을 사용함을 알리는 비트 | Figure 55 |
| `Pci.PmCap` | bool | Capability 목록에 PCI Power Management Capability(CID 1h)가 있음 | Figure 31 |
| `Peer.ACWU` | 0..65535 blocks | 대상 네임스페이스를 공유하는 다른 컨트롤러가 보고하는 ACWU |  |
| `Peer.AWUN` | 0..65535 blocks | 대상 네임스페이스를 공유하는 다른 컨트롤러가 보고하는 AWUN |  |
| `Peer.AWUPF` | 0..65535 blocks | 대상 네임스페이스를 공유하는 다른 컨트롤러가 보고하는 AWUPF |  |
| `Peer.CNTLID` | 0..65535 | NVM 서브시스템에서 임의로 고른 다른 컨트롤러의 번호 |  |
| `Peer.NSSC_Shared` | bool | 같은 NVM 서브시스템의 다른 컨트롤러가 보고한 NSSC 비트 0 |  |
| `Peer.ONCS_Resv` | bool | 같은 NVM 서브시스템에 있는 다른 컨트롤러가 표시한 예약 기능 지원 |  |
| `Peer.SANICAP_Block` | bool | 같은 NVM 서브시스템의 다른 컨트롤러가 표시한 Block Erase 지원 |  |
| `Peer.SANICAP_Crypto` | bool | 같은 NVM 서브시스템의 다른 컨트롤러가 표시한 Crypto Erase 지원 |  |
| `Peer.SANICAP_Overwrite` | bool | 같은 NVM 서브시스템의 다른 컨트롤러가 표시한 Overwrite 지원 |  |
| `RPMB.Obs` | 0..6 | 임의로 고른 관찰 대상 RPMB의 번호. 이 값으로 쓴 계약은 모든 대상에서 성립한다 |  |
| `RPMB.TargetAccessBytes` | 0..4294967295 bytes | 임의로 고른 RPMB 대상이 접근 한 번에 받는 최대 크기 |  |
| `RPMB.TargetAuth` | 0..7 | 임의로 고른 RPMB 대상이 실제로 쓰는 인증 방식. 값의 뜻은 `IDC.RPMBS_Auth`와 같음 |  |
| `RPMB.TargetBytes` | 0..4294967295 bytes | 지원하는 RPMB 대상 가운데 임의로 고른 하나의 크기 |  |
| `RRL.FastFailEffort` | 0..4294967295 us | 수준 15에서 읽기 하나의 오류 복구에 쓰는 최대 시간 |  |
| `RRL.Obs` | 0..15 | 임의로 고른 Read Recovery Level의 번호 |  |
| `RRL.ObsEffort` | 0..4294967295 us | 임의의 수준에서 읽기 하나의 오류 복구에 쓰는 최대 시간 |  |
| `Resv.Capacity` | 0..65535 | 대상 네임스페이스가 동시에 저장할 수 있는 등록의 수 |  |
| `Rst.Target` | RstTarget | 리셋의 결과를 살펴보는 임의의 대상 하나. 이 값으로 쓴 계약은 모든 대상에서 성립한다 |  |
| `SC.OfThisPrimary` | bool | 살펴보는 부 컨트롤러가 이 컨트롤러에 속함 (이 컨트롤러의 Secondary Controller List에 있음) | Figure 257 |
| `SC.SupportsVI` | bool | 주 컨트롤러에 속한 부 컨트롤러 가운데 임의로 고른 하나가 인터럽트 자원(VI)을 지원함 |  |
| `SC.SupportsVQ` | bool | 주 컨트롤러에 속한 부 컨트롤러 가운데 임의로 고른 하나가 큐 자원(VQ)을 지원함 |  |
| `SC.VfNo` | 0..65535 | 살펴보는 부 컨트롤러가 있는 Virtual Function의 번호 (1부터). 0이면 Virtual Function이 아님 |  |
| `SC.ViPrivate` | 0..65535 | 살펴보는 부 컨트롤러의 고정 인터럽트 자원 수 |  |
| `SC.ViType` | VecType | 살펴보는 부 컨트롤러의 인터럽트 자원이 다루는 벡터의 종류 |  |
| `SC.VqPrivate` | 0..65535 | 살펴보는 부 컨트롤러의 고정 큐 자원 수 |  |
| `SRIOV.VfBar0_RoBits` | 0..16383 | SR-IOV Capability의 VF BAR0에서 읽은 비트 13:0. 비트 2:1은 배치할 주소 공간의 종류이다 | Figure 20 |
| `SRIOV.VfBar0_RwMask` | 0..4294967295 | SR-IOV Capability의 VF BAR0에서 호스트가 쓸 수 있는 비트의 모음 | Figure 20 |
| `SRIOV.VfBar1_RwMask` | 0..4294967295 | SR-IOV Capability의 VF BAR1에서 호스트가 쓸 수 있는 비트의 모음 | Figure 21 |
| `SRIOV.VfBar2` | BarUse | SR-IOV Capability의 VF BAR2와 VF BAR3이 나타내는 공간의 용도 |  |
| `SRIOV.VfBar23_Pref64` | bool | VF BAR2와 VF BAR3을 합쳐 64비트 prefetchable 메모리 공간으로 구현함 |  |
| `STR.NSSC_Shared` | bool | 스트림 식별자를 여러 Host Identifier가 함께 씀 (NSSC 비트 0) | Figure 519 |
| `STR.SWS` | 0..4294967295 blocks | 대상 네임스페이스의 Stream Write Size | Figure 519 |
| `STR.SWS_RemNPWG` | 0..65535 blocks | Stream Write Size를 권장 쓰기 크기 단위(NPWG+1)로 나눈 나머지 |  |
| `STR.SgsBlocks` | 0..281474976710655 blocks | 대상 네임스페이스의 Stream Granularity Size를 논리 블록 수로 바꾼 값 (SGS와 SWS의 곱) | Figure 519 |
| `STS.CL` | bool | PCI 구성 공간에 Capability 목록이 있음을 알리는 비트 | Figure 13 |
| `San.TimeBlockErase` | 0..4294967294 s | Block Erase Sanitize 작업을 배경에서 끝내는 데 걸리는 시간. 0이면 명령이 완료될 때 끝남 |  |
| `San.TimeCryptoErase` | 0..4294967294 s | Crypto Erase Sanitize 작업을 배경에서 끝내는 데 걸리는 시간. 0이면 명령이 완료될 때 끝남 |  |
| `San.TimeExtra` | 0..4294967294 s | Sanitize 작업 뒤의 추가 매체 변경을 배경에서 끝내는 데 걸리는 시간 |  |
| `San.TimeOverwrite` | 0..4294967294 s | 16회 덮어쓰기 Sanitize 작업을 배경에서 끝내는 데 걸리는 시간. 0이면 명령이 완료될 때 끝남 |  |
| `Sec.ObsSupported` | bool | 임의로 고른 보안 프로토콜 하나를 컨트롤러가 지원함 |  |
| `Sh.Depth` | 2..65536 | 살펴보는 큐의 항목 수 |  |
| `Sh.IsSq` | bool | 살펴보는 Doorbell이 제출 큐의 Tail Doorbell임. 0이면 완료 큐의 Head Doorbell임 |  |
| `Sh.Qid` | 0..65535 | 살펴보는 큐의 번호 |  |
| `Str.Char` | 0..255 | ASCII 문자열 필드로 보고하는 문자열에서 살펴보는 글자의 코드 값 |  |
| `Str.Len` | 0..255 bytes | ASCII 문자열 필드로 보고하는 문자열의 글자 수 |  |
| `Subsys.FreeNvm` | 0..340282366920938463463374607431768211455 bytes | NVM 서브시스템에서 네임스페이스에 실제로 할당되지 않은 NVM 용량 |  |
| `Subsys.HostId128` | bool | NVM 서브시스템에 128비트 Host Identifier를 지원하는 컨트롤러가 있음 |  |
| `Subsys.HostId64` | bool | NVM 서브시스템에 64비트 Host Identifier를 지원하는 컨트롤러가 있음 |  |
| `Subsys.MaxNsCount` | 1..4294967294 | NVM 서브시스템이 실제로 지원하는 네임스페이스의 최대 수. 여러 비공개 네임스페이스가 같은 NSID를 쓸 수 있어 NSID의 최댓값과 다를 수 있다 |  |
| `Subsys.MaxNsid` | 1..4294967294 | NVM 서브시스템에서 실제로 유효한 NSID의 최댓값 |  |
| `Subsys.ModelNumber` | 0..2135987035920910082395021706169552114602704522356652769947041607822219725780640550022962086936575 | 업체가 NVM 서브시스템에 정한 모델 번호 문자열. 표기는 `IDC.MN`과 같음 |  |
| `Subsys.OtherCtrls` | 0..65535 | NVM 서브시스템에 있는 다른 컨트롤러의 수 |  |
| `Subsys.SerialNumber` | 0..1461501637330902918203684832716283019655932542975 | 업체가 NVM 서브시스템에 정한 일련번호 문자열. 표기는 `IDC.SN`과 같음 |  |
| `Subsys.TotalNvm` | 0..340282366920938463463374607431768211455 bytes | NVM 서브시스템에 실제로 있는 전체 NVM 용량 |  |
| `Subsys.WzDealloc` | bool | NVM 서브시스템이 Write Zeroes의 Deallocate 비트를 지원함 |  |
| `Temp.Sensor` | 1..8 | 살펴보는 임의의 온도 센서 하나의 번호 |  |
| `Temp.SensorPresent` | bool | 살펴보는 온도 센서가 구현되어 SMART 로그의 해당 필드가 0이 아님 |  |
| `UUIDL.LastNonzero` | 0..127 | UUID List에서 0h가 아닌 항목의 가장 큰 번호. 없으면 0 | Figure 261 |
| `UUIDL.Nonzero` | 0..127 | UUID List에서 0h가 아닌 항목의 수 | Figure 261 |
| `UUIDL.Slot` | 1..127 | 두 펌웨어 이미지에서 살펴보는 UUID List 항목의 번호 (임의로 고른 하나) |  |
| `UUIDL.Valid` | 0..127 | UUID List에 있는 유효한 UUID의 수. 0h와 NVMe Invalid UUID는 세지 않음 | 8.24 |
| `VCmd.Dir` | DataDir | 그 공급사 고유 명령이 데이터를 전송하는 방향 |  |
| `VCmd.OPC` | 192..255 | 공급사가 정의한 Admin 명령 하나의 opcode. 임의의 하나를 살펴봄 | Figure 141 |
| `VIoCmd.Dir` | DataDir | 그 공급사 고유 I/O 명령이 데이터를 전송하는 방향 |  |
| `VIoCmd.OPC` | 128..255 | 공급사가 정의한 I/O 명령 하나의 opcode. 임의의 하나를 살펴봄 | Figure 350 |
| `VS.Value` | 0..4294967295 | VS 레지스터가 보고하는 규격 개정판 (비트 31:16은 주 번호이고 15:08은 부 번호이고 07:00은 삼차 번호. 1.4는 10400h) | 3.1.2 |
| `Virt.PfId` | 0..65535 | 이 Virtual Function이 딸린 Physical Function에 있는 컨트롤러의 번호 |  |
| `Virt.Primaries` | 0..65535 | NVM 서브시스템에 있는 주 컨트롤러의 수 |  |
| `Virt.PrimaryId` | 0..65535 | 이 부 컨트롤러가 속한 주 컨트롤러의 컨트롤러 번호 (PCID) | Figure 258 |
| `Virt.Secondaries` | 0..65535 | 이 주 컨트롤러에 속한 부 컨트롤러의 수 |  |
| `WCt.IsAdmin` | bool | 살펴보는 컨트롤러가 Administrative 컨트롤러임 |  |
| `WNS.ID` | 1..4294967294 | 살펴보는 임의의 NSID 하나 |  |
| `WQ.ID` | 1..65535 | 살펴보는 I/O 큐 번호. 임의의 값이므로 이 값으로 쓴 계약은 모든 큐 번호에서 성립한다 |  |

## 소유자: env

| 이름 | 형 | 설명 | 출처 |
|---|---|---|---|
| `AE.CondPersists` | bool | 마지막으로 보고된 이벤트를 일으킨 상태가 그대로 지속됨 |  |
| `AE.Enabled` | bool | 유형이 알림이 아닌 살펴보는 이벤트의 보고가 켜져 있음 (Asynchronous Event Configuration 기능으로 켰거나 항상 켜져 있는 이벤트) |  |
| `AE.OtherRetained` | AeEvent | 컨트롤러가 간직해 둔 다른 이벤트 가운데 유형이 가려지지 않아 이번 요청의 응답으로 쓸 수 있는 이벤트. None이면 없음 |  |
| `AE.ReadDone` | bool | 이벤트의 로그를 읽으려고 보낸 Get Log Page의 완료를 호스트가 확인함 |  |
| `AE.RelCause` | RelCause | 이 단계에 생긴 신뢰성 관련 상황의 원인 |  |
| `AE.SetDone` | bool | 이벤트 보고를 끄려고 보낸 Set Features의 완료를 호스트가 확인함 |  |
| `AE.WatchInLog` | bool | 살펴보는 이벤트가 이번에 읽은 로그에 보고되어 있음. 로그를 함께 쓰는 이벤트 가운데 임의의 하나를 살펴봄 |  |
| `AE.WatchPersists` | bool | 살펴보는 이벤트가 호스트에게 보고되었고 그 이벤트를 일으킨 상태가 그대로 남아 있음 |  |
| `ANA.DescChanged` | bool | 이 단계에서 살펴보는 ANA Group Descriptor의 내용이 바뀜 |  |
| `ANA.EntryByAttach` | bool | 이 단계의 ANA 상태 진입이 네임스페이스 연결의 결과임 |  |
| `ANA.GroupMembers` | 0..4294967294 | 살펴보는 ANA Group에 속하면서 이 컨트롤러에 연결된 네임스페이스의 수 (임의로 고른 그룹 하나) |  |
| `ANA.GroupsWithNs` | 0..65535 | 이 컨트롤러에 연결된 네임스페이스가 하나 이상 있는 ANA Group의 수 |  |
| `ANA.LogChanged` | bool | 이 단계에서 ANA 로그에 담을 내용이 바뀜 |  |
| `ANA.NsInGroup` | bool | 살펴보는 네임스페이스가 이 컨트롤러에 연결되어 있고 살펴보는 ANA Group에 속함 (임의로 고른 하나) |  |
| `ANA.State` | AnaState | 대상 네임스페이스와 이 컨트롤러의 비대칭 접근 상태 (H) |  |
| `ANA.TransitionFailed` | bool | 시작된 ANA 상태 전이가 끝나지 못하고 이전 상태로 되돌아감 |  |
| `APST.CurITPS` | 0..31 | 설정된 자율 전환 자료 구조에서 현재 전력 상태 항목의 전환할 상태 번호 | Figure 293 |
| `APST.CurITPT` | 0..16777215 ms | 설정된 자율 전환 자료 구조에서 현재 전력 상태 항목의 전환 전 유휴 시간. 0이면 전환하지 않음 | Figure 293 |
| `APST.EntITPS` | 0..31 | 컨트롤러가 자율 전환에 쓰는 자료 구조에서 `GF.APST_Entry`번 항목의 전환할 상태 번호 | Figure 293 |
| `APST.EntITPT` | 0..16777215 ms | 컨트롤러가 자율 전환에 쓰는 자료 구조에서 `GF.APST_Entry`번 항목의 전환 전 유휴 시간 | Figure 293 |
| `APST.OpExceeds` | bool | 전환할 비동작 상태의 전력 한도를 넘게 만드는 동작(자체 시험 같은 동작)이 진행 중임 |  |
| `Admin.Serious` | bool | 이 단계에 Admin 명령에서 컨트롤러의 동작을 믿을 수 없게 하는 심각한 오류가 생김 |  |
| `AnaPair.Distinct` | bool | 임의로 고른 ANA 그룹 A와 B가 서로 다른 그룹임 |  |
| `Arb.AdminReady` | bool | Admin 제출 큐에 처리를 시작할 수 있는 명령이 있음 |  |
| `Arb.UrgentReady` | bool | Urgent 등급의 I/O 제출 큐에 처리를 시작할 수 있는 명령이 있음 |  |
| `BIST.CC` | 0..15 | BIST 완료 코드 (비트 3~0) | Figure 19 |
| `BIST.SB` | bool | BIST 진행 중을 나타내는 Start BIST 비트 6의 현재 값 | Figure 19 |
| `CQ.SlotP` | bool | 다음 항목을 게시할 완료 큐 슬롯에 지금 들어 있는 Phase Tag | Figure 125 |
| `CQ.Slots` | 2..65536 | 이 단계에서 다루는 완료 큐의 크기 (슬롯 수) | 4.1.3 |
| `CSTS.CFS` | bool | 컨트롤러 치명 오류가 발생해 있음 | Figure 79 |
| `Cmp.Differs` | bool | Compare가 매체에서 읽은 데이터나 보호 정보를 뺀 메타데이터가 비교 버퍼의 값과 다름 |  |
| `Create.AnaGrpMissing` | bool | 생성 명령이 지정한 0이 아닌 ANA 그룹이 존재하지 않거나 이 컨트롤러가 지원하지 않는 그룹임 |  |
| `Create.FmtUnusable` | bool | 번호는 유효하지만 요청한 형식을 현재 구성이나 보안 상태 때문에 쓸 수 없음 |  |
| `Create.SelMS` | 0..65535 bytes | 생성 명령이 고른 LBA 형식의 블록당 메타데이터 크기 | Figure 250 |
| `Ctrl.AttachedNs` | 0..4294967294 | 이 컨트롤러에 연결된 네임스페이스의 수 |  |
| `Ctrl.CanProcess` | bool | 활성화 후 내부 준비가 끝나 명령을 처리할 수 있음 |  |
| `Ctrl.CanReEnable` | bool | 비활성화 후 내부 정리가 끝나 다시 활성화할 수 있음 |  |
| `Ctrl.FetchDue` | bool | 중재 결과 이번 단계에 그 명령을 처리할 차례임 |  |
| `Ctrl.InternalFault` | bool | 이 명령을 처리하는 동안 DRAM 고장이나 전원 손실 알림 같은 컨트롤러 수준의 장애가 일어남 |  |
| `Ctrl.KaWaiting` | bool | 컨트롤러가 가져온 Keep Alive 명령이 처리를 기다리고 있고 이 단계에서 명령 하나의 처리를 시작할 수 있음 |  |
| `Ctrl.ShutdownDone` | bool | 컨트롤러가 셧다운에 필요한 내부 처리를 모두 마침 |  |
| `Ctrl.StateId` | 0..4294967295 | 이 단계의 컨트롤러 내부 상태를 대표하는 값 (상태가 다르면 값도 다름) |  |
| `Cw.CompareOk` | bool | 결합 명령의 Compare가 매체 오류나 다른 오류 없이 모든 블록을 비교했고 값이 모두 같음 | 6.2.1 |
| `Cw.WriteFailed` | bool | 이 Compare와 짝인 결합 명령의 Write가 실패함 | 6.2.1 |
| `DIR.PeerAllOn` | bool | 다른 컨트롤러가 받은 그 명령이 요청한 새 사용 상태 |  |
| `DIR.PeerSetsAll` | bool | 이 단계에서 NVM 서브시스템의 다른 컨트롤러가 받은 NSID FFFFFFFFh의 Enable Directive가 성공하여 Streams 사용 상태를 바꿈 |  |
| `Db.AddrUnusable` | bool | 두 버퍼 주소 가운데 컨트롤러가 접근할 수 없는 메모리를 가리키는 것이 있음 |  |
| `DelNs.EUI64` | 0..18446744073709551615 | 이전에 삭제된 네임스페이스 하나가 쓰던 EUI64 |  |
| `DelNs.NGUID` | 0..340282366920938463463374607431768211455 | 이전에 삭제된 네임스페이스 하나가 쓰던 NGUID |  |
| `DirRcv.StructBytes` | 0..1099511627775 bytes | Directive Receive가 요청한 동작이 돌려줄 자료 구조의 크기. 돌려줄 구조가 없는 동작이면 0 | 9 |
| `Dsc.Index` | 0..4294967295 | 살펴보는 LBA Status Descriptor의 순번. 0이 첫 번째 (임의로 고른 하나) | Figure 348 |
| `EG.EntryPending` | bool | 살펴보는 Endurance Group의 항목이 직전 단계까지 Endurance Group Event Aggregate 로그에 남아 있음 |  |
| `EG.Event` | EgEvent | 이 단계에 살펴보는 Endurance Group에서 일어난 경고 | Figure 208 |
| `EG.IsDegraded` | bool | 이 단계가 끝났을 때 살펴보는 Endurance Group의 신뢰성이 매체 오류나 내부 오류로 떨어져 있음 | Figure 208 |
| `EG.RoCause` | RoCause | 살펴보는 Endurance Group의 모든 네임스페이스가 읽기 전용이 된 원인 |  |
| `EG.SpareIsLow` | bool | 이 단계가 끝났을 때 살펴보는 Endurance Group의 남은 여분 용량이 임계값보다 낮음 | Figure 208 |
| `EG.TargetExists` | bool | 명령의 ENDGID가 존재하는 Endurance Group을 가리킴 |  |
| `Err.CmdCID` | 0..65535 | 새 오류와 관련된 명령의 Command Identifier |  |
| `Err.CmdSQID` | 0..65535 | 새 오류와 관련된 명령의 제출 큐 번호 |  |
| `Err.CmdSpecific` | bool | 새 오류가 특정 명령 하나와 관련됨 |  |
| `Err.Hit` | bool | 이 명령이 읽거나 쓰는 매체에서 첫 시도로 해결되지 않은 오류를 만남 |  |
| `Err.NewEntry` | bool | 이 단계에서 Error Information 로그에 기록할 새 오류가 생김 |  |
| `Err.NoAccess` | bool | 보안 설정 때문에 명령이 대상 영역에 접근할 권한이 없음 |  |
| `Err.TimeLimited` | bool | 시간이 제한된 오류 복구 안에 끝나지 않아 명령을 중단하게 됨 | 5.21.1.5 |
| `Err.Transport` | ErrTransport | 새 오류와 관련된 전송 계층 |  |
| `FV.HasSaved` | bool | 살펴보는 기능에 저장한 값이 있음 |  |
| `FV.NsAttached` | bool | 살펴보는 네임스페이스가 명령을 처리하는 컨트롤러에 연결되어 있음 |  |
| `FW.SlotRev` | 0..18446744073709551615 | 살펴보는 펌웨어 슬롯에 지금 들어 있는 이미지의 리비전 문자열 8바이트를 하나의 수로 나타낸 값. 이미지를 어느 컨트롤러가 커밋했는지와 관계없음 |  |
| `FW.SlotValid` | bool | 살펴보는 펌웨어 슬롯에 유효한 펌웨어 리비전이 있음 |  |
| `Fail.CRD` | 0..3 | 그 실패한 명령의 완료 항목에 있던 Command Retry Delay 필드 |  |
| `Fail.DNR` | bool | 그 실패한 명령의 완료 항목에 있던 Do Not Retry 비트 |  |
| `Fail.Decides` | bool | 호스트가 이 단계에서 그 실패한 명령의 처리 방법을 정해야 함 |  |
| `Fail.Elapsed` | 0..100000000 ms | 호스트가 그 실패한 명령의 완료 항목을 받은 뒤 지난 시간 |  |
| `Fail.OtherPath` | bool | 그 명령을 다른 컨트롤러를 거쳐 보낼 수 있는 경로가 있음 |  |
| `Fail.Status` | Status | 호스트가 처리 방법을 정해야 하는 실패한 명령이 받은 상태. 그런 명령이 없으면 None |  |
| `Fail.Transients` | 0..65535 | 그 명령이 같은 컨트롤러에서 Transient Transport Error로 실패한 횟수 |  |
| `Flex.ViLeft` | 0..4294967295 | 명령을 받을 때 대상 컨트롤러에 할당할 수 있게 남아 있는 가변 인터럽트 자원의 수 |  |
| `Flex.ViOthers` | 0..4294967295 | 이 단계를 시작할 때 이 주 컨트롤러에 속한 부 컨트롤러 가운데 살펴보는 부 컨트롤러를 뺀 나머지에 할당되어 있는 가변 인터럽트 자원 수의 합 |  |
| `Flex.VqLeft` | 0..4294967295 | 명령을 받을 때 대상 컨트롤러에 할당할 수 있게 남아 있는 가변 큐 자원의 수 |  |
| `Flex.VqOthers` | 0..4294967295 | 이 단계를 시작할 때 이 주 컨트롤러에 속한 부 컨트롤러 가운데 살펴보는 부 컨트롤러를 뺀 나머지에 할당되어 있는 가변 큐 자원 수의 합 |  |
| `Fmt.AllEncrypted` | bool | 포맷 범위에 있는 사용자 데이터가 모두 암호화되어 있음 |  |
| `Fmt.CqePosted` | bool | 살펴보는 이벤트와 관련된 Format NVM 명령의 완료 큐 항목이 게시됨 |  |
| `Fmt.FPI` | 0..127 percent | 네임스페이스의 Format Progress Indicator 비트 6~0 (Format에서 남은 비율) | Figure 249 |
| `Fmt.InProgress` | bool | 대상 네임스페이스에 Format 작업이 진행 중임 (F) |  |
| `Fmt.IoBusy` | bool | 이 Format NVM이 영향을 주는 네임스페이스에 처리 중인 I/O 명령이 있음 |  |
| `Fmt.Modified` | bool | 이 단계에서 완료되는 Format NVM 명령이 NVM의 내용을 바꿈 |  |
| `Fmt.ParamsValid` | bool | 처리 중인 Format NVM 명령의 파라미터가 모든 검사를 통과함 |  |
| `Fmt.SecBlocked` | bool | 보안 규격이 정한 상황(TCG 규격의 잘못된 보안 상태가 한 예) 때문에 이 Format NVM을 실행할 수 없음 | Figure 333 |
| `Fuse.BothRun` | bool | 결합 명령의 두 명령이 모두 실행됨 (첫 명령이 실패하지 않음) |  |
| `Fuse.Ended` | bool | 결합 명령 한 쌍의 처리가 오류로 끝난 경우를 포함하여 모두 끝남 |  |
| `Fuse.WantsAbort` | bool | 호스트가 제출한 결합 명령을 중단하려 함 |  |
| `Fw.ActivateTime` | 0..10000000 ms | 지정한 이미지를 리셋 없이 활성화하는 데 걸리는 시간 |  |
| `Fw.ChangesBehavior` | bool | 지정한 이미지를 활성화하면 호스트가 예상하지 못하는 컨트롤러 동작 변화가 생김 (예를 들어 UUID List의 호환되지 않는 변경) |  |
| `Fw.Downloads` | 0..65535 | 마지막 리셋 또는 Firmware Commit 완료 이후 이 단계 전까지 성공한 Firmware Image Download의 수 |  |
| `Fw.EarlierNUMD` | 0..268435455 dwords | 이미 보낸 그 조각의 dword 수 (0부터 세는 값). 이미지의 뒤에 다음 조각이 놓일 자리가 있는 범위로 한정함 |  |
| `Fw.EarlierOFST` | 0..2147483647 dwords | 이미 보낸 그 조각의 시작 위치 |  |
| `Fw.EarlierSent` | bool | 같은 이미지의 다른 조각을 이미 보냄. 그 조각들 가운데 임의의 하나를 살펴봄 |  |
| `Fw.HasOverlap` | bool | 커밋하려는 이미지를 이루는 조각들 가운데 dword 범위가 서로 겹치는 것이 있음 |  |
| `Fw.ImageValid` | bool | 내려받아 커밋하지 않은 조각들이 유효한 이미지 하나를 이룸. 조각이 하나도 없거나, 오프셋 0에서 시작하지 않거나, 빈 곳이나 겹친 곳이 있거나, 공급사 고유의 검사에 실패하면 거짓이다 | 8.1 |
| `Fw.LoadFails` | bool | 이 단계에서 새 펌웨어 이미지를 읽어 들여 실행하려다 실패함 |  |
| `Fw.Needs` | FwReset | 이 이미지를 활성화하는 데 필요한 리셋 |  |
| `Fw.PeerActivates` | bool | 이 단계에서 같은 NVM 서브시스템의 다른 컨트롤러가 Firmware Commit을 처리하여 `Fw.PeerSlot`의 이미지를 리셋 없이 활성화하는 데 성공함 |  |
| `Fw.PeerApplies` | bool | 활성화를 기다리던 이미지(`Fw.Pending`)에 필요한 리셋이 이 단계에서 같은 NVM 서브시스템의 다른 컨트롤러에만 일어남 |  |
| `Fw.PeerLoadFails` | bool | 이 단계에서 같은 NVM 서브시스템의 다른 컨트롤러가 이미지를 활성화하려다 읽어 들이는 데 실패함. 그 컨트롤러가 처리한 Firmware Commit의 리셋 없는 활성화이거나 `Fw.PeerApplies`의 리셋에서 일어난 활성화이다 |  |
| `Fw.PeerPending` | FwReset | 이 단계에서 같은 NVM 서브시스템의 다른 컨트롤러가 처리한 Firmware Commit이 `Fw.PeerSlot`의 이미지를 활성화하려고 기다리게 한 리셋. None이면 그런 커밋이 없었음 |  |
| `Fw.PeerReplaces` | bool | 이 단계에서 같은 NVM 서브시스템의 다른 컨트롤러가 처리한 Firmware Commit이 `Fw.PeerSlot`의 이미지를 새로 내려받은 이미지로 바꿈 |  |
| `Fw.PeerSlot` | 1..7 | 같은 NVM 서브시스템의 다른 컨트롤러가 이 단계에 처리한 Firmware Commit이 사용한 슬롯 |  |
| `Fw.Prohibited` | bool | 컨트롤러가 공급사 고유의 이유로 지정한 이미지의 활성화를 금지함 (예를 들어 낮은 리비전) |  |
| `Fw.SlotImageValid` | bool | 지정한 슬롯에 이미 저장된 이미지가 유효함 |  |
| `Fw.SlotOverwritten` | bool | 실행 중인 이미지가 온 슬롯이 그 이미지를 실행하기 시작한 뒤 이 단계 전까지 다른 이미지로 덮어써짐 | 8.1 |
| `FwDl.Uuid` | 0..340282366920938463463374607431768211455 | 활성화하려는 내려받은 이미지가 같은 항목에 보고하는 UUID. 0이면 빈 항목 |  |
| `FwRun.Uuid` | 0..340282366920938463463374607431768211455 | 살펴보는 컨트롤러가 실행 중인 이미지의 UUID List에서 임의로 고른 항목의 UUID. 0이면 빈 항목 |  |
| `HID.Form` | HidForm | 이 명령을 처리하기 전에 이 컨트롤러에 지정되어 있던 Host Identifier의 형식 | 5.21.1.26 |
| `HID.OtherSizeInUse` | bool | NVM 서브시스템의 다른 컨트롤러가 이 명령이 요청한 것과 크기가 다른 0이 아닌 Host Identifier를 이미 사용함 |  |
| `Host.AdminOutstanding` | 0..65535 | Asynchronous Event Request를 뺀 완료되지 않은 Admin 명령의 수 |  |
| `Host.BpBufferSet` | bool | 호스트가 다음 부트 파티션 읽기에 쓸 버퍼의 주소를 BPMBL에 이미 써 둠 |  |
| `Host.BpSent` | 0..4294967295 dwords | 호스트가 부트 파티션 이미지에서 처음부터 이어서 보낸 양 |  |
| `Host.BpVerified` | bool | 마지막으로 기록한 뒤 호스트가 대상 부트 파티션의 내용을 읽어 확인함 |  |
| `Host.BpWriting` | bool | 부트 파티션을 바꾸는 Firmware Commit이 제출되었고 아직 완료되지 않음 |  |
| `Host.CqesSeen` | 0..4294967295 | 호스트의 현재 구간이 시작된 뒤 호스트가 받은 Admin 명령과 I/O 명령의 완료 수 |  |
| `Host.ErrorRun` | 0..65535 | 이 단계 전까지 잇달아 오류로 완료된 명령의 수 |  |
| `Host.ExclAnyNs` | bool | CSE가 010b인 명령이 아직 완료되지 않음 |  |
| `Host.ExclSameNs` | bool | 다음에 제출하려는 명령이 향하는 네임스페이스에 CSE가 001b인 명령이 아직 완료되지 않음 |  |
| `Host.HmbUnchanged` | bool | 호스트가 다시 제공하는 영역이 리셋이나 Runtime D3 전에 컨트롤러가 쓰던 것과 같고 내용이 바뀌지 않음 |  |
| `Host.IoOutstanding` | 0..65535 | 호스트가 제출했으나 아직 완료되지 않은 I/O 명령의 수 |  |
| `Host.KnowsStreams` | bool | 호스트가 Identify 지시어로 이 컨트롤러가 Streams를 지원함을 확인함 |  |
| `Host.NextCSE` | Cse | Commands Supported and Effects 로그가 호스트가 다음에 제출하려는 명령의 opcode에 대해 알려 주는 제한 | Figure 202 |
| `Host.NextTargetsNs` | bool | 호스트가 다음에 제출하려는 명령이 네임스페이스를 대상으로 함 |  |
| `Host.NonOpRequested` | bool | 비동작 전력 상태로 바꾸는 Set Features를 제출했으나 아직 완료되지 않음 |  |
| `Host.OthersOutstanding` | 0..65535 | 이 명령을 뺀 완료되지 않은 명령의 수 |  |
| `Host.OutAnyNs` | 0..65535 | 네임스페이스를 대상으로 하는 완료되지 않은 명령의 수 |  |
| `Host.OutSameNs` | 0..65535 | 다음에 제출하려는 명령과 같은 네임스페이스를 대상으로 하는 완료되지 않은 명령의 수 |  |
| `Host.Phase` | SwPhase | 이 단계에서 컨트롤러를 다루는 호스트 소프트웨어의 단계. 초기화를 마친 뒤 Set Features를 처음 보낼 수 있는 단계에서만 PrebootReady 또는 OsReady이다 | 7.6.1.1 |
| `Host.PowerDownNext` | bool | 전원 차단 또는 PCI 전원 관리 상태 변경이 곧 일어남 |  |
| `Host.PtplSaveableSeen` | bool | 호스트가 읽은 기능 83h의 지원 능력(Get Features의 SEL 011b)에서 저장 가능 비트가 1임 | Figure 188 |
| `Host.QDeleteWaiting` | bool | 제출한 큐 삭제 명령의 완료를 호스트가 아직 받지 못함 |  |
| `Host.ReadsTelCtrl` | bool | 호스트가 Telemetry Controller-Initiated 로그를 읽기 시작했고 아직 다 읽지 않음 |  |
| `Host.RpmbLast` | RpmbLast | 호스트가 관찰 대상 RPMB에 보내 이 단계 전까지 성공으로 완료된 가장 최근의 Security Send나 Security Receive의 종류 |  |
| `Host.RpmbOutstanding` | 0..65535 | 호스트가 관찰 대상 RPMB에 보냈고 아직 완료되지 않은 Security Send와 Receive의 수 |  |
| `Host.RunsWorkload2` | bool | 활성 전력을 재기 위해 작업 부하 2를 실행하는 중임 |  |
| `Host.SharesLbas` | bool | 명령이 지정한 블록에 둘 이상의 호스트가 접근함 | 6.2.1 |
| `Host.StaticPower` | bool | 호스트가 전력을 동적으로 관리하지 않음 |  |
| `Host.StreamsWanted` | 1..65535 | 호스트가 대상 네임스페이스에서 동시에 쓰려는 스트림의 전체 수 |  |
| `Host.TelFromCtrl` | bool | 호스트가 지금 수집하는 로그가 Telemetry Controller-Initiated 로그임 |  |
| `Host.TelRead` | 0..65535 | 호스트가 지금 수집하는 Telemetry 로그에서 블록 1부터 이어서 읽은 블록의 수 |  |
| `Host.TimeoutSeen` | bool | 이 단계 전에 호스트가 제출한 명령이 제한 시간 안에 완료되지 않음 |  |
| `Host.WantsIntClear` | bool | 호스트가 살펴보는 벡터의 인터럽트를 해제하려 함 |  |
| `Host.WantsMassAbort` | bool | 호스트가 어떤 I/O 제출 큐의 모든 명령을 한꺼번에 중단하려 함 |  |
| `Host.WantsNewForAll` | bool | 호스트가 새 기능 값을 이후의 모든 명령에 빠짐없이 적용하려 함 |  |
| `Host.WatchCmdOut` | bool | 호스트가 제출한 임의의 명령 하나가 아직 완료를 받지 않은 상태임 |  |
| `Host.XferErr` | bool | 명령의 데이터를 호스트로 보내는 중에 컨트롤러가 오류를 발견함 |  |
| `HostNqn.OwnFrom` | 0..119999 | 호스트의 이름을 정한 기관이 도메인 이름을 소유하기 시작한 연월 |  |
| `HostNqn.OwnTo` | 0..119999 | 호스트의 이름을 정한 기관이 도메인 이름을 소유한 마지막 연월 |  |
| `HwErr.Code` | HwErrCode | 이 단계에서 감지된 하드웨어 오류의 코드 | Figure 224 |
| `HwErr.CodeSupported` | bool | 감지된 하드웨어 오류의 코드를 NVM 서브시스템이 지원함 |  |
| `HwErr.Detected` | bool | 이 단계에서 NVM 서브시스템의 하드웨어 오류가 감지됨 |  |
| `HwErr.FieldAvailable` | bool | 하드웨어 오류 이벤트에서 살펴보는 필드가 보고할 정보를 얻을 수 있음 (임의로 고른 필드 하나) |  |
| `HwErr.FieldException` | bool | 살펴보는 필드의 값을 이벤트 코드의 설명이 따로 정함 |  |
| `HwErr.GroupId` | 0..65535 | 경고가 생긴 Endurance Group의 식별자 |  |
| `HwErr.LinkStatus` | 0..65535 | 오류가 생긴 시점의 PCI Express Link Status 레지스터 값 | 2.5.8 |
| `IO.NlbRead` | 0..65536 blocks | 성공이 아닌 상태로 끝나거나 아직 완료되지 않은 Compare나 Read 명령이 이 단계에서 실제로 읽은 논리 블록의 수 |  |
| `IO.NlbWritten` | 0..65536 blocks | 성공이 아닌 상태로 끝나거나 아직 완료되지 않은 Write 명령이 이 단계에서 실제로 쓴 논리 블록의 수 |  |
| `IS.OtherCleared` | bool | 이 단계에서 살펴보는 벡터가 아닌 벡터의 IS 비트가 하나 이상 1에서 0으로 바뀜 | Figure 439 |
| `IV.TargetHasCq` | bool | 명령이 지정한 인터럽트 벡터에 연결된 I/O 완료 큐가 있음 |  |
| `Int.CqUnacked` | 0..4294967295 | 이 단계를 시작할 때 살펴보는 벡터에 연결된 모든 완료 큐에 게시되어 있으나 호스트가 확인하지 않은 항목의 수. 인터럽트를 켜지 않은 큐의 항목과 인터럽트 병합이 알림을 미루고 있는 항목도 셈 | 7.5.1 |
| `Int.Due` | bool | 완료 큐의 상태와 병합 설정에 따라 이 단계에서 살펴보는 벡터의 인터럽트를 새로 알려야 함 |  |
| `Int.Mode` | IntMode | 설정된 인터럽트 방식 |  |
| `Int.PendingCqes` | 0..65535 | 살펴보는 벡터를 쓰고 인터럽트를 켠(IEN이 1인) I/O 완료 큐들에서 아직 인터럽트로 알리지 않은 항목의 수 |  |
| `Int.Unacked` | 0..4294967295 | 이 단계를 시작할 때 살펴보는 벡터를 쓰고 인터럽트를 켠(IEN이 1인) 완료 큐들에 게시되어 있으나 호스트가 확인하지 않은 항목의 수. 인터럽트 병합이 알림을 미루고 있는 항목은 세지 않음 | 7.5.1 |
| `KA.AfterReset` | 0..4294967295 ms | 리셋 뒤에 적용되는 Keep Alive Timeout. 저장한 값이 있으면 그 값이고 없으면 기본값이며 Fabrics에서는 Connect 명령이 정한 값임 |  |
| `KA.CmdsSeen` | 0..4294967295 | 현재 구간이 시작된 뒤 컨트롤러로 전달된 Admin 명령과 I/O 명령의 수 |  |
| `LBAR.TargetHidden` | bool | 살펴보는 LBA 범위의 Attributes 비트 1 (숨김) | Figure 282 |
| `LBAR.TargetOverwritable` | bool | 명령이 향하는 LBA가 속한 범위의 Attributes 비트 0 (덮어쓰기 허용) | Figure 282 |
| `LOG.ANA_DescIdx` | 0..65535 | 살펴보는 이웃한 두 ANA Group Descriptor 중 앞의 것의 번호. 0부터 셈 (임의로 고른 하나) |  |
| `LOG.ANA_NsidIdx` | 0..4294967294 | 살펴보는 설명자 안에서 이웃한 두 Namespace Identifier 중 앞의 것의 번호. 0부터 셈 (임의로 고른 하나) |  |
| `LOG.ChangedNs_Idx` | 1..1024 | Changed Namespace List에서 살펴보는 항목의 순번 (임의로 고른 하나) |  |
| `LOG.EgEvent_Idx` | 1..65535 | Endurance Group 이벤트 모음 로그에서 살펴보는 이웃한 두 항목 중 앞의 것의 순번 (임의로 고른 하나) |  |
| `LOG.FwSlot_Idx` | 1..7 | 살펴보는 펌웨어 슬롯 번호 (임의로 고른 하나) |  |
| `LOG.PEL_Idx` | 0..4294967295 | 로그 데이터에서 살펴보는 이웃한 두 이벤트 중 앞의 것의 번호. 0부터 셈 (임의로 고른 하나) |  |
| `LOG.PredLatEvent_Idx` | 1..65535 | Predictable Latency 이벤트 모음 로그에서 살펴보는 이웃한 두 항목 중 앞의 것의 순번 (임의로 고른 하나) |  |
| `LOG.SelfTest_Idx` | 1..20 | 살펴보는 Self-test Result Data Structure의 순번. 1이 가장 최근 (임의로 고른 하나) |  |
| `LOG.VarSize` | 0..18446744073709551615 bytes | 요청된 로그가 크기가 고정되지 않은 종류일 때 그 로그의 현재 크기 |  |
| `LSI.AlertPending` | bool | 이전에 발생한 LBA Status Information Alert가 로그 읽기로 지워지지 않고 남아 있음 |  |
| `LSI.ComponentFailed` | bool | 다이나 채널 같은 부품의 고장으로 Unrecovered Read Error가 생길 수 있는 상태임 |  |
| `LSI.DescCount` | 0..4294967295 | 호스트가 읽은 로그 내용에 들어 있는 LBA Range Descriptor의 수 | Figure 239 |
| `LSI.GenIncreased` | bool | 마지막 LBA Status Information Alert 이후 LBA Status Generation Counter가 증가함 |  |
| `LSI.OverThreshold` | bool | Tracked LBA가 구현이 정한 합계 임계값을 넘음 (임계값이 없으면 항상 거짓) |  |
| `LSI.Tracked` | 0..4294967295 | Tracked LBA의 수 |  |
| `Lba.Addr` | 0..18446744073709551615 blocks | 명령의 대상 네임스페이스에서 임의로 고른 관찰 대상 LBA의 주소 |  |
| `Lba.IsDealloc` | bool | 이 명령을 처리하기 직전에 관찰 대상 LBA가 할당 해제되었거나 쓴 적이 없는 블록임 | 6.7.1.1 |
| `Lba.LastWriteUnc` | bool | 관찰 대상 LBA에 마지막으로 기록한 명령이 Write Uncorrectable임 |  |
| `Lba.PrevValue` | ByteFill | 그 앞선 읽기가 관찰 대상 LBA에서 돌려준 값 |  |
| `Lba.PuKind` | PuKind | 이 명령을 처리하기 직전에 관찰 대상 LBA가 속한 종류 | 5.27 |
| `Lba.ReadBefore` | bool | 관찰 대상 LBA를 마지막으로 할당 해제한 뒤나 쓴 적이 없는 채로 이 명령 전에 그 블록의 값을 돌려준 읽기가 있었음 |  |
| `Lba.Redetected` | bool | 다시 기록된 관찰 대상 LBA가 내부 자료 구조에서 빠진 뒤 이 명령을 처리하기 전에 복구할 수 없는 것으로 새로 발견됨 |  |
| `Lba.Rewritten` | bool | 관찰 대상 LBA가 복구할 수 없는 것으로 알려진 뒤 이 명령을 처리하기 전에 성공적으로 다시 기록됨 |  |
| `Lba.WzDeac` | bool | 관찰 대상 LBA를 마지막으로 기록한 Write Zeroes의 Deallocate 비트가 1이었음 | Figure 415 |
| `Lba.WzLast` | bool | 성공한 Write Zeroes가 관찰 대상 LBA를 기록한 뒤로 그 블록에 대한 쓰기 명령(실패한 것도 듦)과 다른 명령의 할당 해제와 포맷과 Sanitize와 캐시 손실이 없음 | 6.17 |
| `Lba.WzLbat` | 0..65535 | 관찰 대상 LBA를 마지막으로 기록한 Write Zeroes의 LBAT 필드 | Figure 417 |
| `Lba.WzPract` | bool | 관찰 대상 LBA를 마지막으로 기록한 Write Zeroes의 PRACT 비트가 1이었음 | Figure 415 |
| `Lba.WzRefTag` | 0..4294967295 | 관찰 대상 LBA를 마지막으로 기록한 Write Zeroes의 ILBRT 필드로 8.3.2절에 따라 계산한 그 블록의 참조 태그 | Figure 416 |
| `LbaSt.DescIdx` | 0..4294967294 | 살펴보는 네임스페이스 요소에서 살펴보는 범위 서술자의 번호. 0부터 셈 (임의로 고른 하나) |  |
| `LbaSt.NewFailure` | bool | 이 단계에서 추적되지 않는 LBA를 새로 만들 수 있는 부품 고장이 더 생김 |  |
| `LbaSt.NsAttached` | bool | 살펴보는 네임스페이스가 컨트롤러에 연결되어 있음 (임의로 고른 하나) |  |
| `LbaSt.Rewritten` | bool | 살펴보는 논리 블록에 호스트가 복구한 데이터를 다시 써서 성공함 |  |
| `LbaSt.RunLength` | 1..18446744073709551615 blocks | 범위 서술자의 시작 LBA부터 이어지는 복구 불가 가능 논리 블록의 수 |  |
| `Life.GroupUsedPct` | 0..1000000 percent | 공급사 방식으로 추정한 요청한 Endurance Group의 수명 사용률 |  |
| `Life.PohNow` | 0..18446744073709551615 | 이 단계까지 컨트롤러에 전원이 들어와 있던 시간의 시간(hour) 수. 전원이 들어와 있어도 저전력 상태였던 시간은 뺀다 |  |
| `Life.UsedPct` | 0..1000000 percent | 공급사 방식으로 추정한 NVM 서브시스템 수명 사용률 |  |
| `Link.State` | LinkState | PCI Express Link의 현재 전원 상태 |  |
| `Media.RoCause` | RoCause | 매체가 읽기 전용이 된 원인 |  |
| `NQ.EverCreated` | bool | 마지막 Controller Level Reset 뒤에 I/O 제출 큐나 I/O 완료 큐가 하나라도 생성된 적이 있음. 만든 큐를 모두 지워도 참이다 |  |
| `NS.AttachedAny` | bool | 대상 네임스페이스가 NVM 서브시스템의 컨트롤러 하나 이상에 연결되어 있음 |  |
| `NS.AttachedHere` | bool | 대상 네임스페이스가 이 컨트롤러에 연결되어 있음 |  |
| `NewHost.Holds` | bool | 컨트롤러에 새로 연관된 호스트가 보유자가 하나인 종류의 예약을 이미 보유함 |  |
| `NewHost.Key` | 0..18446744073709551615 | 컨트롤러에 새로 연관된 호스트가 이미 등록한 예약 키 |  |
| `NewHost.Registered` | bool | 컨트롤러에 새로 연관된 0이 아닌 Host Identifier의 호스트가 다른 컨트롤러를 통해 대상 네임스페이스에 이미 등록되어 있음 |  |
| `Nid.EntryKnown` | bool | 해석하는 서술자의 유형을 호스트가 지원함 |  |
| `Nid.EntryNIDL` | 0..255 bytes | 호스트가 해석하는 서술자 자리의 NIDL 값 | Figure 253 |
| `Nqn.CmpA` | 0..340282366920938463463374607431768211455 | 비교하는 첫 이름의 바이트열을 대표하는 값 (바이트열이 다르면 값도 다름) |  |
| `Nqn.CmpB` | 0..340282366920938463463374607431768211455 | 비교하는 둘째 이름의 바이트열을 대표하는 값 (바이트열이 다르면 값도 다름) |  |
| `Nqn.CtrlCompares` | bool | 이 단계에서 컨트롤러가 두 이름이 같은지 비교함 |  |
| `Nqn.CtrlReceives` | bool | 이 단계에서 컨트롤러가 호스트에서 이름을 받음 (Figure 440의 4번 지점) |  |
| `Nqn.HostCompares` | bool | 이 단계에서 호스트가 두 이름이 같은지 비교함 |  |
| `Nqn.HostReceives` | bool | 이 단계에서 호스트가 컨트롤러에서 이름을 받음 (Figure 440의 2번 지점) |  |
| `Nqn.SentByCtrl` | 0..340282366920938463463374607431768211455 | 컨트롤러가 보낸 이름의 바이트열을 대표하는 값 (바이트열이 다르면 값도 다름) |  |
| `Nqn.SentByHost` | 0..340282366920938463463374607431768211455 | 호스트가 보낸 이름의 바이트열을 대표하는 값 (바이트열이 다르면 값도 다름) |  |
| `Ns.AnyFree` | bool | 유효한 NSID 가운데 아직 할당되지 않은 번호가 있음 |  |
| `Ns.Existing` | 0..4294967295 | NVM 서브시스템에 만들어져 있는 네임스페이스의 수 |  |
| `Ns.NeededBytes` | 0..18446744073709551615 bytes | 요청한 네임스페이스를 생성하는 데 필요한 할당되지 않은 NVM 용량의 합계 |  |
| `NsChg.ByOther` | bool | 이 단계의 네임스페이스 변화가 이 컨트롤러에 연결되어 있던 네임스페이스에 대해 다른 컨트롤러가 처리한 명령 때문에 생김 |  |
| `NsChg.Cause` | NsCause | 이 단계에 네임스페이스 정보가 바뀐 원인 |  |
| `NsChg.Count` | 0..4294967295 | 이 컨트롤러에 연결된 네임스페이스 중 Changed Namespace List를 마지막으로 읽은 뒤 Identify Namespace 정보가 바뀌었거나 추가되었거나 삭제된 것의 수 |  |
| `NsChg.Listable` | bool | 살펴보는 네임스페이스가 이 컨트롤러에 연결된 것이고 Changed Namespace List를 마지막으로 읽은 뒤 Identify Namespace 정보가 바뀌었거나 추가되었거나 삭제됨 (임의로 고른 하나) |  |
| `Obs.Allocated` | bool | 임의로 고른 관찰 대상 네임스페이스가 NVM 서브시스템에 할당되어 있음 |  |
| `Obs.Attached` | bool | 관찰 대상 네임스페이스가 명령을 받은 컨트롤러에 연결되어 있음 |  |
| `Obs.Formats` | 0..4294967295 | 이 단계 전까지 관찰 대상 네임스페이스에 적용되어 성공한 Format NVM의 수 |  |
| `Obs.Named` | bool | 명령의 NSID가 관찰 대상 네임스페이스의 번호임 |  |
| `OldNs.EUI64` | 0..18446744073709551615 | 이미 있는 다른 네임스페이스 하나의 EUI64 |  |
| `OldNs.NGUID` | 0..340282366920938463463374607431768211455 | 이미 있는 다른 네임스페이스 하나의 NGUID |  |
| `OldNs.UUID` | 0..340282366920938463463374607431768211455 | 이미 있는 다른 네임스페이스 하나의 UUID |  |
| `Op.SelectsUuid` | bool | 살펴보는 opcode의 명령이 UUID 선택을 지원함 (임의로 고른 하나) |  |
| `Op.Supported` | bool | 살펴보는 opcode의 명령을 컨트롤러가 지원함 (임의로 고른 하나) |  |
| `Order.DependsOn` | bool | 제출하려는 명령이 같은 컨트롤러에 앞서 제출한 다른 명령보다 나중에 처리되어야 함 (한 쌍의 결합 명령은 제외) |  |
| `Order.EarlierDone` | bool | 호스트가 그 앞선 명령의 완료 큐 항목을 확인함 |  |
| `Order.NeedsPrior` | bool | 이번에 제출하려는 명령이 다른 컨트롤러에 제출한 앞선 명령보다 나중에 실행되어야 함 |  |
| `Order.PriorDone` | bool | 호스트가 그 앞선 명령의 완료를 확인함 |  |
| `OtherQ.Due` | bool | 가득 찬 완료 큐를 쓰지 않는 다른 제출 큐에 처리할 차례가 된 명령이 있음 |  |
| `PCI.DpaEnabled` | bool | 컨트롤러가 PCI Express의 Dynamic Power Allocation 기능을 구현하고 Substate Control Enable 비트가 1임 |  |
| `PCI.DpaMaxPower` | 0..100000000 | 현재 적용 중인 DPA 하위 상태가 정한 최대 전력 (0.0001W 단위) |  |
| `PCI.SlotPowerLimit` | 0..100000000 | PXDCAP의 CSPLV와 CSPLS가 나타내는 슬롯 전력 한도 (0.0001W 단위) |  |
| `PEL.CtxAge` | 0..281474976710655 ms | 보고 맥락을 만든 뒤 지난 시간 |  |
| `PEL.CtxReadTime` | 0..281474976710655 ms | 보고 맥락의 로그 데이터를 여러 명령으로 끝까지 가져가는 데 필요한 시간. 공급사가 정하는 유지 시간의 하한 |  |
| `PEL.EvBeforeCtx` | bool | 살펴보는 이벤트 항목이 지금 있는 보고 맥락을 만들기 전에 일어난 것임 |  |
| `PEL.EvVendor` | PelVendor | 살펴보는 이벤트 항목이 공급사 고유 이벤트이면 그 이벤트를 정의한 공급사 |  |
| `PEL.Full` | bool | 로그의 크기나 이벤트 수나 종류별 이벤트 수가 한계에 이르러 기존 이벤트를 지워야 함 |  |
| `PEL.HasVsi` | bool | 살펴보는 이벤트에 Vendor Specific Information이 있음 |  |
| `PEL.Kind` | PelKind | 살펴보는 이벤트의 종류 (임의로 고른 하나) |  |
| `PEL.MultiCtrl` | bool | 이 단계에서 살펴보는 종류의 이벤트 하나가 여러 컨트롤러에 함께 영향을 줌 |  |
| `PEL.NowLength` | 0..18446744073709551615 bytes | 이 단계까지 기록된 이벤트로 만들 로그 데이터의 전체 길이 (머리글 포함) |  |
| `PEL.NowSet` | 0..4294967295 | 이 단계에서 보고할 이벤트의 모음을 대표하는 값 (모음이 다르면 값도 다름) |  |
| `PEL.NowTime` | 0..281474976710655 ms | 이 단계에서 Timestamp 기능의 형식으로 읽은 시각 | Figure 304 |
| `PEL.Occurs` | bool | 이 단계에서 살펴보는 종류의 이벤트가 일어남 |  |
| `PEL.SfCmdDword` | 0..4294967295 | 기록하는 Set Features 명령에서 살펴보는 Command Dword의 값 |  |
| `PEL.SfIdx` | 10..15 | 기록하는 Set Features 명령에서 살펴보는 Command Dword의 번호 (임의로 고른 하나) |  |
| `PEL.SfLastDword` | 10..15 | 기록하는 Set Features 명령에서 예약되지 않은 마지막 Command Dword의 번호 |  |
| `PEL.TooFrequent` | bool | 살펴보는 종류의 같은 이벤트가 공급사가 정한 빈도 기준보다 자주 일어나고 있음 |  |
| `PEL.VsSameType` | bool | 살펴보는 두 공급사 고유 이벤트가 같은 유형의 이벤트를 나타냄 (임의로 고른 한 쌍) |  |
| `PLM.CondJump` | bool | 온도나 매체 상태처럼 추정의 근거인 동작 조건이 이 단계에 급격히 바뀜 |  |
| `PLM.EntryPending` | bool | 대상 NVM Set의 항목이 직전 단계까지 Predictable Latency Event Aggregate 로그에 남아 있음 |  |
| `PLM.Event` | PlmEvent | 이 단계에서 대상 NVM Set에 일어난 Predictable Latency 사건 | Figure 313 |
| `PLM.LastDtwinFull` | bool | 대상 NVM Set의 직전 DTWIN이 DTWIN Time Maximum만큼 이어졌음 |  |
| `PLM.StepReads` | 0..4294967295 | 이 단계에 대상 NVM Set에서 처리한 4KiB 임의 읽기의 횟수 |  |
| `PLM.StepTime` | 0..4294967295 ms | 이 단계 동안 지난 시간 |  |
| `PLM.StepWrites` | 0..4294967295 | 이 단계에 대상 NVM Set에서 처리한 최적 쓰기 크기 단위 쓰기의 횟수 |  |
| `PMR.ReadHitsBuffer` | bool | 읽는 주소가 탄력 버퍼에 남은 쓰기의 주소와 겹침 |  |
| `PMR.Settled` | bool | PMRCTL.EN을 바꾼 뒤의 내부 저장 또는 복원 작업이 끝남 |  |
| `PWR.CurMaxPower` | 0..6553500 | 이 단계 직전의 전력 상태가 알린 최대 전력 (0.0001W 단위) |  |
| `PWR.LastOpMaxPower` | 0..6553500 | 가장 최근의 동작 전력 상태가 알린 최대 전력 (0.0001W 단위) |  |
| `PWR.NewENLAT` | 0..4294967295 us | 가장 최근에 시작한 전환에서 새 전력 상태의 Entry Latency. 0이면 보고하지 않음 | Figure 252 |
| `PWR.OldEXLAT` | 0..4294967295 us | 가장 최근에 시작한 전환에서 이전 전력 상태의 Exit Latency. 0이면 보고하지 않음 | Figure 252 |
| `PWR.Serving` | ServeKind | 이 단계에서 컨트롤러가 처리하는 전력을 더 쓰는 일 |  |
| `PWR.TransitionPending` | bool | 앞서 요청한 전력 상태 전환이 아직 끝나지 않음 |  |
| `PWR.WorkDeferred` | bool | 비동작 상태에서 허용되지 않아 미룬 백그라운드 작업이 아직 끝나지 않음 |  |
| `Path.Count` | 0..65535 | 대상 네임스페이스에 접근을 제공하는 컨트롤러의 수 |  |
| `Path.HeldCmds` | bool | ANA 상태 때문에 호스트가 보내기를 멈춘 명령이 남아 있음 |  |
| `Path.LogsRead` | 0..65535 | ANA 상태 때문에 다시 보낸 명령이 마지막으로 오류로 끝난 뒤 호스트가 ANA 로그를 읽었거나 읽을 수 없다고 판정한 컨트롤러의 수 |  |
| `Path.LossAttached` | 0..65535 | 대상 ANA 그룹에서 이 컨트롤러에 아직 연결되어 있는 네임스페이스의 수 |  |
| `Path.NotLost` | 0..65535 | 대상 ANA 그룹에 이르는 컨트롤러 중 ANA Persistent Loss 상태가 아닌 것의 수 |  |
| `Path.OtherChange` | bool | 대상 네임스페이스에 대해 ANA Change 상태를 보고하는 다른 컨트롤러가 있음 |  |
| `Path.OtherInaccessible` | bool | 대상 네임스페이스에 대해 ANA Inaccessible 상태를 보고하는 다른 컨트롤러가 있음 |  |
| `Path.OtherLogRead` | bool | 직전 단계에 대상 네임스페이스에 접근을 제공하는 다른 컨트롤러에서 ANA 로그 읽기가 성공함 |  |
| `Path.OtherNonOptimized` | bool | 대상 네임스페이스에 대해 ANA Non-Optimized 상태를 보고하는 다른 컨트롤러가 있음 |  |
| `Path.OtherOptimized` | bool | 대상 네임스페이스에 대해 ANA Optimized 상태를 보고하는 다른 컨트롤러가 있음 |  |
| `Pci.ParityErr` | bool | 컨트롤러가 이 단계에서 데이터 패리티 오류를 감지함 |  |
| `Peer.AbortsLeft` | 0..65535 | 이 명령의 선점 때문에 중단을 요청받았고 아직 완료되지 않은 명령의 수 |  |
| `Peer.HitsUs` | bool | 다른 호스트의 선점이 이 호스트의 등록을 지움 (PRKEY가 이 호스트의 키와 같거나 모든 등록자 예약에서 0임) |  |
| `Peer.HolderKey` | 0..18446744073709551615 | 다른 호스트가 예약 보유자일 때 그 호스트의 예약 키 |  |
| `Peer.InFlightHere` | 0..65535 | 다른 컨트롤러가 받은 선점이 상태를 바꾼 순간 이 컨트롤러가 처리하고 있던 대상 네임스페이스에 보낸 명령의 수 | 4.13 |
| `Peer.LacksWide` | bool | 이 명령이 영향을 주는 네임스페이스 가운데 예약이 걸려 있고 이 호스트에 필요한 권한이 없는 것이 있음 |  |
| `Peer.PrkeyHits` | 0..65535 | 이 명령의 PRKEY와 같은 키로 등록한 다른 호스트의 수 |  |
| `Peer.RTYPE` | ResvType | 이 단계에서 다른 호스트가 새로 만든 예약의 종류 |  |
| `Peer.Resv` | PeerResv | 이 단계에서 다른 호스트의 예약 명령이 만든 변화 |  |
| `Peer.WithAbort` | bool | 이 단계에서 다른 컨트롤러가 받은 선점이 RACQA 010b(선점과 중단)로 요청됨 | Figure 382 |
| `Peer.ZeroIdRegs` | bool | 이 단계에서 Host Identifier가 0h인 다른 컨트롤러가 받은 예약 명령으로 그 컨트롤러와 연관된 호스트의 등록이 생기거나 없어짐 |  |
| `Pi.Escaped` | bool | 명령의 범위에 태그 값 때문에 8.3.2절에 따라 보호 정보 검사가 꺼지는 블록만 있음 | 8.3.2 |
| `Pi.StoredApp` | 0..65535 | 명령을 처리하기 직전에 그 임의의 블록에 저장되어 있던 Application Tag 값 | 8.3.2 |
| `Pi.StoredRef` | 0..4294967295 blocks | 명령을 처리하기 직전에 그 임의의 블록에 저장되어 있던 Reference Tag 값 | 8.3.2 |
| `Power.Cycle` | bool | 이 단계에서 NVM 서브시스템의 전원이 꺼졌다가 다시 들어옴 | 7.3.1 |
| `Prp.At` | 0..18446744073709551615 bytes | PRP List에서 살펴보는 임의의 항목이 놓인 메모리 주소 | Figure 110 |
| `Prp.Left` | 0..2097152 | 살펴보는 항목 앞의 항목들이 가리키지 않은 남은 데이터 페이지의 수 |  |
| `Q.Compromised` | bool | 이 단계에 Completion Queue Invalid 같은 심각한 오류로 I/O 큐의 동작이 손상됨 |  |
| `Q.NvmSetListed` | bool | 명령이 지정한 NVM Set 번호가 NVM Set List에 있음 | Figure 254 |
| `Q.Outstanding` | 0..65535 | 이 명령이 삭제하려는 I/O 큐에 관련된 완료되지 않은 명령의 수 |  |
| `Q.SqUsers` | 0..65535 | 이 명령이 대상으로 하는 I/O 완료 큐를 사용하는 I/O 제출 큐의 수 |  |
| `RPMB.AddrOk` | bool | 요청 프레임의 주소와 섹터 수가 RPMB 데이터 영역의 범위와 정렬에 맞음 |  |
| `RPMB.MacCalcOk` | bool | 컨트롤러가 이 읽기 요청의 응답에 넣을 MAC을 계산해 냄 | 8.10.4 |
| `RPMB.MacOk` | bool | 컨트롤러가 계산한 MAC이 요청 프레임의 MAC과 같음 | 8.10.1 |
| `RPMB.Media` | RpmbMedia | 검사를 통과한 이 RPMB 쓰기를 매체에 기록한 결과 |  |
| `RPMB.OpFinished` | bool | 이 명령이 요청한 RPMB 요청이나 응답의 처리가 성공이나 실패로 끝났음 |  |
| `RPMB.ReadMedia` | RpmbReadMedia | 이 RPMB 읽기 요청이 가리키는 데이터를 읽어 낸 결과 |  |
| `RPMB.ReplyTo` | RpmbReq | 이 Security Receive가 응답을 받으려는 요청의 종류. 결과 읽기 요청(0005h)을 거쳤으면 그보다 앞서 보낸 요청의 종류 |  |
| `RPMB.ReqAddr` | 0..4294967295 | 이 Security Receive가 응답을 받으려는 요청 프레임의 Address 필드 | Figure 471 |
| `RPMB.ReqNonce` | 0..340282366920938463463374607431768211455 | 이 Security Receive가 응답을 받으려는 요청 프레임의 Nonce 필드 | Figure 471 |
| `RPMB.ReqSectors` | 0..4294967295 | 이 Security Receive가 응답을 받으려는 요청 프레임의 Sector Count 필드 | Figure 471 |
| `Raw.CacheOn` | bool | 그 쓰기를 처리할 때 휘발성 쓰기 캐시가 켜져 있었음 |  |
| `Raw.Exists` | bool | 이 Read를 제출하기 전에 그 블록을 바꾸거나 지운 명령 가운데 마지막으로 완료된 것이 성공한 쓰기이고, 그 뒤로 이 Read가 끝날 때까지 실패하면서 그 블록을 바꾸거나 지운 명령이 없으며, 그 쓰기나 이 Read와 겹쳐 처리된 그 블록을 바꾸거나 지우는 다른 명령이 없음 |  |
| `Raw.Flushed` | bool | 그 쓰기가 완료된 뒤 컨트롤러가 종료되기 전에 같은 네임스페이스에 대한 Flush가 성공함 |  |
| `Raw.Fua` | bool | 그 쓰기의 FUA 비트가 1이었음 |  |
| `Raw.OnMedia` | bool | 그 쓰기의 데이터가 그 종료 전에 비휘발성 매체에 기록되어 있었음 | 6.4.2.1 |
| `Raw.Overlap` | bool | 이 Read를 제출하기 전에 그 블록을 바꾸거나 지운 명령 가운데 마지막으로 완료된 것이 성공한 쓰기이고, 그 뒤로 이 Read가 끝날 때까지 실패하면서 그 블록을 바꾸거나 지운 명령이 없으며, 그 쓰기나 이 Read와 겹쳐 처리된 그 블록을 바꾸거나 지우는 다른 명령이 있음 | 6.4.2.1 |
| `Raw.UncleanStop` | bool | 그 쓰기가 완료된 뒤 이 Read를 처리하기 전에 7.6.2절의 정상 종료나 급속 종료 절차를 끝내지 못한 컨트롤러 종료가 있었음 |  |
| `Read.AfterFailedWrite` | bool | 이 Read가 지정한 블록 가운데 마지막으로 보낸 쓰기 명령이 실패한 블록이 있음. 그런 쓰기 명령 하나를 임의로 골라 그 명령이 마지막 쓰기인 블록들만 살펴봄 |  |
| `Read.FailedCrosses` | bool | 고른 그 실패한 쓰기 명령이 전원 차단 때의 원자 경계(NABSPF)를 넘었음 | 6.4.3 |
| `Read.FailedNlb` | 0..65535 blocks | 고른 그 실패한 쓰기 명령의 블록 수 (0부터 세는 값) |  |
| `Reg.DbFaulted` | bool | 호스트가 다루는 Doorbell의 큐에 잘못된 Doorbell 값 오류가 보고된 뒤 그 큐를 아직 삭제하고 다시 생성하지 않음 |  |
| `Resv.NotifyLost` | bool | 이 단계에서 생긴 예약 알림을 큐의 크기 때문에 저장하지 못함 |  |
| `Resv.OtherNotifies` | bool | 대상 네임스페이스가 아니면서 이 컨트롤러에 연결된 다른 네임스페이스에서 가리지 않은 예약 알림이 이 단계에 생김 | 8.8.7 |
| `Resv.OwnInFlight` | 0..65535 | 이 Reservation Acquire가 상태를 바꾼 순간 이 컨트롤러가 처리하고 있던 대상 네임스페이스의 다른 명령의 수 | 4.13 |
| `Resv.PeerCounts` | bool | 이 단계에서 같은 네임스페이스에 연결된 다른 컨트롤러가 GEN을 올리는 예약 명령을 성공으로 완료함 | Figure 394 |
| `Rpt.Entry` | bool | Reservation Report가 돌려주는 자료 구조에 살펴보는 등록 컨트롤러 항목이 있음 (임의로 고른 하나) | Figure 396 |
| `Rpt.EntryAssoc` | bool | 살펴보는 항목이 설명하는 컨트롤러가 호스트와 연관되어 있음 |  |
| `Rpt.EntryCtrl` | 0..65535 | 살펴보는 항목이 설명하는 컨트롤러가 Identify Controller의 CNTLID로 보고하는 번호 |  |
| `Rpt.EntryDynamic` | bool | 살펴보는 항목이 설명하는 컨트롤러가 동적 컨트롤러임 |  |
| `Rpt.EntryHolds` | bool | 살펴보는 항목이 설명하는 컨트롤러와 연관된 호스트가 대상 네임스페이스의 예약을 보유함 |  |
| `Rpt.EntryHostId` | 0..340282366920938463463374607431768211455 | 살펴보는 항목이 설명하는 컨트롤러에 지정된 Host Identifier |  |
| `Rpt.EntryKey` | 0..18446744073709551615 | 살펴보는 항목이 설명하는 컨트롤러와 연관된 호스트가 등록한 예약 키 |  |
| `Rpt.RegisteredCtrls` | 0..65535 | 이 명령을 처리할 때 대상 네임스페이스의 등록자인 호스트와 연관된 컨트롤러의 수 | Figure 394 |
| `Rst.Ext` | ExtReset | 이 단계에서 일어난 Controller Reset 외의 Controller Level Reset | 7.3.2 |
| `SC.ResetSinceAssign` | bool | 마지막으로 자원을 할당한 뒤에 부 컨트롤러에 Controller Level Reset이 있었음 |  |
| `SC.VecIdx` | 0..2047 | 살펴보는 MSI-X 표 항목의 번호 |  |
| `SF.Adjusted` | 0..4294967295 | 이 Set Features가 지정한 값을 컨트롤러가 그 기능의 규칙대로 조정한 값. 요청 값을 조정하는 기능(`FvAdjusted`)이 아니면 의미가 없음 |  |
| `SQ.Slots` | 2..65536 | 이 단계에서 다루는 제출 큐의 크기 (슬롯 수) | 4.1.3 |
| `STR.DspecWasOpen` | bool | 이 명령을 처리하기 직전에 이 명령이 지정한 스트림 식별자가 이 호스트의 스트림으로 열려 있었음 |  |
| `STR.Enabled` | bool | 대상 네임스페이스에서 Streams Directive가 켜져 있음 | 9.3 |
| `STR.FallsBack` | bool | 전용으로 할당할 자원이 없고 공용 자원만 남은 이번 요청을 컨트롤러가 오류 대신 0개 할당의 성공으로 끝내기로 함. 규격은 두 방법을 모두 허용한다 | 9.3.1.3 |
| `STR.Grantable` | 0..65535 | 컨트롤러가 이 요청에 대해 전용으로 할당할 수 있는 스트림 자원의 수 |  |
| `STR.ObsPooledOpen` | bool | 임의로 고른 관찰 대상 식별자 값으로 전용이 아닌 자원을 쓰는 열린 스트림이 NVM 서브시스템에 하나 이상 있음 |  |
| `STR.SubsysAvail` | 0..65535 | 어떤 네임스페이스에도 전용으로 할당되지 않은 NVM 서브시스템 스트림 자원의 수. 열린 스트림이 쓰고 있는 자원도 포함한다 | Figure 519 |
| `STR.SubsysFree` | 0..65535 | 어떤 네임스페이스에도 전용으로 할당되지 않은 자원 가운데 열린 스트림이 쓰고 있지 않은 자원의 수 |  |
| `SameHost.DropsReg` | bool | 이 단계에서 같은 호스트가 다른 컨트롤러로 보낸 선점(RACQA 001b나 010b)이 예약을 새로 만들지 않으면서 자기 키를 지정하여 자신의 등록을 지움 |  |
| `SameHost.Enabled` | bool | 같은 0이 아닌 Host Identifier를 쓰고 대상 네임스페이스에 연결된 다른 컨트롤러가 활성화되어 있음 |  |
| `SameHost.Exists` | bool | 대상 네임스페이스에 연결되고 이 컨트롤러와 같은 0이 아닌 Host Identifier를 가진 다른 컨트롤러가 있음 |  |
| `SameHost.NewDirOn` | bool | 같은 호스트가 다른 컨트롤러로 바꾼 새 사용 상태 |  |
| `SameHost.SetsDir` | bool | 같은 호스트가 이 단계에서 다른 컨트롤러에서 Controller Level Reset이 아닌 방법으로 대상 네임스페이스의 Streams 사용 상태를 바꿈 |  |
| `San.EraseTime` | 0..4294967295 s | 진행 중인 Sanitize 작업에서 데이터를 지우는 데 걸리는 전체 시간 |  |
| `San.ExtraLeft` | 0..18446744073709551615 blocks | 진행 중인 Sanitize 작업에 딸린 추가 매체 변경에서 아직 처리하지 않은 블록의 수. 딸린 변경이 없으면 0 |  |
| `San.ExtraTime` | 0..4294967295 s | 진행 중인 Sanitize 작업에서 추가 매체 변경에 걸리는 전체 시간 |  |
| `San.LastFailed` | bool | 이 명령을 처리하기 직전에 NVM 서브시스템의 가장 최근 Sanitize 작업이 실패한 작업임. 실패한 뒤 Exit Failure Mode로 복구했어도 새 작업이 시작되기 전에는 참 |  |
| `San.MappedBlocks` | 0..18446744073709551615 blocks | Sanitize 작업이 끝나기 직전에 NVM 서브시스템에 할당되어 있던 논리 블록의 수 |  |
| `San.OVRPAT` | 0..4294967295 | 진행 중인 덮어쓰기 작업을 시작한 명령의 Overwrite Pattern | Figure 335 |
| `San.PassNo` | 0..16 | 컨트롤러가 이 단계에서 수행하는 덮어쓰기 패스의 순번. 0이면 덮어쓰기 패스를 수행하지 않음 |  |
| `San.PeerBegins` | bool | 같은 NVM 서브시스템의 다른 컨트롤러가 받은 명령이 이 단계에서 Sanitize 작업을 시작함 |  |
| `San.PeerCDW10` | 0..4294967295 | 이 단계에서 다른 컨트롤러가 시작한 작업의 Sanitize 명령에 들어 있던 Command Dword 10 | Figure 334 |
| `San.PrevPattern` | 0..4294967295 | 바로 앞 패스에서 매체에 쓴 32비트 패턴 |  |
| `San.Work` | SanWork | 진행 중인 Sanitize 작업에서 사용자 데이터를 바꾸는 부분의 상태 |  |
| `Sec.CmdSupported` | bool | 명령이 지정한 보안 프로토콜을 컨트롤러가 지원함 |  |
| `St.Elapsed` | 0..100000000000 ms | 진행 중인 자체 시험을 시작한 때부터 이 단계까지 지난 시간. 전원이 꺼져 있던 시간은 뺀다 |  |
| `St.Finishes` | bool | 진행 중인 자체 시험이 이 단계에서 마지막 segment까지 끝나거나 실패를 찾아 더 수행할 것이 없음 | Figure 478 |
| `St.FirstFailed` | 1..255 | 이 단계에서 끝나는 자체 시험에서 처음 실패한 segment의 번호. 실패한 segment를 모르거나 없으면 의미가 없음 | Figure 204 |
| `St.NeedsSuspend` | bool | 이 단계에서 받은 명령을 처리하려면 자체 시험을 잠시 멈춰야 함. 어떤 명령이 그런지는 공급사가 정한다 | 8.11 |
| `St.NsRemoved` | bool | 진행 중인 자체 시험이 지정한 네임스페이스가 이 단계에서 컨트롤러의 네임스페이스 목록에서 없어짐 |  |
| `St.OtherEnds` | bool | 같은 NVM 서브시스템의 다른 컨트롤러가 시작한 자체 시험이 이 단계에서 완료되거나 중단됨. Format NVM이나 Sanitize나 네임스페이스 제거처럼 이유와 그 이유가 생긴 컨트롤러를 가리지 않음 |  |
| `St.OthersRun` | bool | 이 단계를 시작할 때 같은 NVM 서브시스템의 다른 컨트롤러가 시작한 자체 시험이 진행 중임 |  |
| `St.Outcome` | StOutcome | 이 단계에서 스스로 끝나는 자체 시험의 결과. 끝나지 않으면 의미가 없음 | Figure 204 |
| `St.PeerAborts` | bool | 같은 NVM 서브시스템의 다른 컨트롤러가 받은 중단 명령(STC Fh)이 이 단계에서 이 컨트롤러가 시작한 시험을 대상으로 함 | Figure 169 |
| `St.PeerFormat` | StPeerFormat | 이 단계에서 같은 NVM 서브시스템의 다른 컨트롤러가 처리하여 성공했거나, 실패했더라도 NVM의 내용을 바꾼 Format NVM이 Figure 479에 따라 이 컨트롤러가 시작한 시험에 주는 영향 | Figure 479 |
| `Str.Pos` | 0..255 bytes | ASCII 문자열 필드에서 살펴보는 바이트의 위치 (첫 바이트가 0) |  |
| `Subsys.NsCount` | 0..4294967294 | NVM 서브시스템에 있는 네임스페이스의 수 |  |
| `Subsys.OtherPmrOn` | bool | 같은 NVM 서브시스템의 다른 컨트롤러에서 PMR이 활성화되어 있음 |  |
| `T.InDtwin` | 0..18446744073709551615 ms | 대상 NVM Set이 현재 DTWIN에 들어간 뒤 지난 시간 |  |
| `T.InNdwin` | 0..18446744073709551615 ms | 대상 NVM Set이 현재 NDWIN에 들어간 뒤 지난 시간 |  |
| `T.IoIdle` | 0..1000000000 ms | 모든 I/O 제출 큐에 완료되지 않은 명령이 없는 상태가 이어진 시간 |  |
| `T.LsiReport` | 0..10000000 ms | LBA Status Information 보고 간격이 마지막으로 시작된 뒤 지난 시간 |  |
| `T.NoPath` | 0..10000000 ms | 대상 ANA 그룹에 이르는 컨트롤러 중 Optimized나 Non-Optimized가 하나도 없는 상태로 지난 시간 |  |
| `T.PohTick` | bool | 이 단계에서 컨트롤러가 절전 상태가 아닌 전원 인가 시간이 1시간 단위 경계를 넘음 |  |
| `T.PowerMove` | 0..100000000000 us | 가장 최근의 전력 상태 전환이 시작된 뒤 지난 시간. 앞선 전환이 끝나기 전에 요청한 전환은 앞선 전환이 끝난 때에 시작한 것으로 센다 |  |
| `T.SinceAnaFail` | 0..10000000 ms | 명령이 ANA 상태 때문에 처음 실패한 뒤 지난 시간 |  |
| `T.SinceAnaTry` | 0..10000000 ms | 이 컨트롤러의 ANA 상태가 접근할 수 없거나 바뀌는 중임을 명령의 완료 상태나 ANA 로그로 마지막으로 알게 된 뒤 지난 시간 |  |
| `T.SinceCqe` | 0..1000000000 us | 살펴보는 벡터에서 아직 알리지 않은 가장 오래된 완료 큐 항목이 게시된 뒤 지난 시간 |  |
| `T.SinceEn` | 0..1000000 ms | CC.EN이 마지막으로 바뀐 뒤 지난 시간 |  |
| `T.SinceHostCmd` | 0..1099511627775 ms | 호스트가 Admin 명령이나 I/O 명령을 마지막으로 보낸 뒤 지난 시간 |  |
| `T.SinceHostKaStart` | 0..1099511627775 ms | 호스트의 Keep Alive 구간이 시작된 뒤 지난 시간 |  |
| `T.SinceKaCmd` | 0..1099511627775 ms | 호스트가 Keep Alive 명령이나 KATO를 0이 아닌 값으로 정하는 Set Features를 마지막으로 보낸 뒤 지난 시간. 이미 정해진 KATO로 컨트롤러가 준비되어 타이머가 켜졌으면 그때부터 잼 |  |
| `T.SinceKaStart` | 0..1099511627775 ms | 컨트롤러의 Keep Alive 구간이 시작된 뒤 지난 시간 |  |
| `T.SinceLsiRead` | 0..10000000 ms | 호스트가 RAE를 0으로 두고 LBA Status Information 로그를 마지막으로 읽은 뒤 지난 시간 |  |
| `T.SincePmrEn` | 0..100000000 ms | PMRCTL.EN이 마지막으로 바뀐 뒤 지난 시간 |  |
| `T.SinceQDelete` | 0..4294967295 ms | 완료를 기다리는 큐 삭제 명령을 제출한 뒤 지난 시간 |  |
| `T.SinceShn` | 0..10000000000 us | CC.SHN에 셧다운 알림을 쓴 뒤 지난 시간 |  |
| `TS.CountStopped` | bool | 시각이 초기화되거나 설정된 뒤 컨트롤러가 시간을 세지 않은 구간이 있음 |  |
| `TS.Counted` | 0..281474976710655 ms | 시각이 마지막으로 초기화되거나 설정된 뒤 컨트롤러가 실제로 센 시간. 세지 않은 구간이 없으면 지난 시간과 같다 |  |
| `TS.KeptOverReset` | bool | 이번 Controller Level Reset 동안 컨트롤러가 시각을 계속 유지함 |  |
| `Tel.CtrlArea1Blocks` | 0..65535 | Telemetry Controller-Initiated Data Area 1에 담긴 512바이트 블록의 수 |  |
| `Tel.HostArea1Blocks` | 0..65535 | Telemetry Host-Initiated Data Area 1에 담긴 512바이트 블록의 수 |  |
| `Temp.Composite` | 0..65535 kelvin | 현재 Composite Temperature |  |
| `Therm.Tmt1Secs` | 0..4294967295 s | 이 단계 동안 호스트 제어 열 관리 기능이 TMT1 때문에 열 관리 동작을 한 시간. 자체 보호용 열 관리 동작은 넣지 않음 | 8.4.5 |
| `Therm.Tmt2Secs` | 0..4294967295 s | 이 단계 동안 호스트 제어 열 관리 기능이 TMT2 때문에 열 관리 동작을 한 시간. 자체 보호용 열 관리 동작은 넣지 않음 | 8.4.5 |
| `Tlp.RxPayload` | 0..4096 bytes | 컨트롤러가 받은 TLP의 데이터 크기 |  |
| `Tlp.RxPrefixes` | 0..4 | 컨트롤러가 받은 TLP에 붙은 End-End TLP Prefix의 수 |  |
| `Tlp.RxValid` | bool | 이 단계에서 컨트롤러가 받은 TLP가 있고 크기와 Prefix 수 외에는 결함이 없음 |  |
| `UUIDL.Entry` | UuidEntry | UUID List에서 `cmd.UIDX`가 가리키는 항목의 종류 | Figure 261 |
| `UUIDL.HasDef` | bool | 컨트롤러가 요청된 공급사 고유 정보에 대해 `cmd.UIDX`가 가리키는 UUID의 정의를 지원함 |  |
| `Vfy.ReadFails` | bool | 같은 필드 값으로 Read를 보냈다면 매체나 데이터 무결성 오류가 반환될 상태임 |  |
| `WCt.AnaBlocks` | bool | ANA 조건 때문에 살펴보는 컨트롤러를 네임스페이스에 연결할 수 없음 (예를 들어 연결하면 ANA Persistent Loss 상태가 됨) | 8.20.3.4 |
| `WNS.Allocated` | bool | 이 단계를 시작할 때 살펴보는 NSID가 이미 있는 네임스페이스에 할당되어 있음 |  |
| `WNS.AttachedElse` | bool | 살펴보는 컨트롤러의 항목을 처리하는 시점에 살펴보는 네임스페이스가 다른 컨트롤러에 연결되어 있음 |  |
| `WNS.Shared` | bool | 살펴보는 네임스페이스를 둘 이상의 컨트롤러에 동시에 연결할 수 있음 (NMIC 비트 0). 거짓이면 private 네임스페이스 | Figure 249 |
| `WQ.Gen` | 1..4294967295 | 살펴보는 번호로 지금 있는 I/O 제출 큐가 그 번호로 몇 번째 생성된 큐인지 나타내는 순번 |  |
| `cmd.BadValue` | bool | opcode가 아닌 정의된 필드나 그 필드가 가리키는 자료 구조에 컨트롤러가 지원하지 않는 값이 있음 |  |
| `cmd.HitsOtherWp` | bool | 이 명령을 실행하면 명령에 지정되지 않은 쓰기 보호된 네임스페이스가 바뀌게 됨 |  |
| `cmd.ObsIndex` | 0..65535 blocks | 명령의 범위에서 임의로 고른 블록의 순번. 0이 첫 블록 |  |
| `cmd.OtherwiseOk` | bool | 요구사항이 조건으로 적은 필드와 상태를 빼면 컨트롤러가 이 명령을 중단할 이유가 없음 (지원하지 않는 값이나 데이터 전송 오류 같은 다른 오류가 없음) |  |
| `cmd.SqCqid` | 0..65535 | 이 명령이 제출된 제출 큐를 생성할 때 연결한 완료 큐의 번호 |  |
| `cmd.VsUsesNsid` | bool | 이번 공급사 고유 명령이 NSID를 사용하도록 공급사가 정의함 | Figure 107 |
| `cmd.VsZeroNsid` | bool | 이번 공급사 고유 명령에서 NSID 0h의 뜻을 공급사가 따로 정의함 | Figure 107 |

## 소유자: host

| 이름 | 형 | 설명 | 출처 |
|---|---|---|---|
| `ACQ.Addr` | 0..18446744073709551615 | Admin 완료 큐의 시작 주소 | Figure 83 |
| `AQ.Contig` | bool | Admin 제출 큐와 완료 큐가 각각 물리적으로 연속인 메모리에 있음 |  |
| `AQ.PhaseReady` | bool | Admin 완료 큐로 쓸 메모리의 모든 항목에서 Phase Tag가 0임 | Figure 125 |
| `AQA.ACQS` | 0..4095 | Admin 완료 큐 크기 (0부터 세는 값) | Figure 81 |
| `AQA.ASQS` | 0..4095 | Admin 제출 큐 크기 (0부터 세는 값) | Figure 81 |
| `ASQ.Addr` | 0..18446744073709551615 | Admin 제출 큐의 시작 주소 | Figure 82 |
| `Addr.Host` | 0..18446744073709551615 bytes | 호스트가 명령이나 큐 설정으로 컨트롤러에 준 주소 |  |
| `AdminQ.CqPlace` | Place | Admin 완료 큐의 메모리가 놓인 위치 |  |
| `AdminQ.SqPlace` | Place | Admin 제출 큐의 메모리가 놓인 위치 |  |
| `BPRSEL.BPROF` | 0..1048575 | 읽기 시작 위치 (4KiB 단위) | Figure 87 |
| `BPRSEL.BPRSZ` | 0..1023 | 읽기 크기 (4KiB 단위) | Figure 87 |
| `BuiltNqn.Length` | 0..255 bytes | 호스트가 만든 이름의 전체 길이 | Figure 452 |
| `BuiltNqn.MN` | 0..2135987035920910082395021706169552114602704522356652769947041607822219725780640550022962086936575 | 호스트가 만든 이름의 모델 번호 자리에 있는 ASCII 문자열 40바이트. 표기는 `IDC.MN`과 같음 | Figure 452 |
| `BuiltNqn.MnAt` | 0..255 | 호스트가 만든 이름에서 모델 번호가 시작하는 바이트 위치 | Figure 452 |
| `BuiltNqn.PadAt` | 0..255 | 호스트가 만든 이름에서 끝을 채우는 공백이 시작하는 바이트 위치 | Figure 452 |
| `BuiltNqn.SN` | 0..1461501637330902918203684832716283019655932542975 | 호스트가 만든 이름의 일련번호 자리에 있는 ASCII 문자열 20바이트. 표기는 `IDC.SN`과 같음 | Figure 452 |
| `BuiltNqn.SSVID` | 0..65535 | 호스트가 만든 이름의 PCI Subsystem Vendor ID 자리에 있는 네 글자를 16진수 ASCII 문자열로 읽은 값 | Figure 452 |
| `BuiltNqn.SnAt` | 0..255 | 호스트가 만든 이름에서 일련번호가 시작하는 바이트 위치 | Figure 452 |
| `BuiltNqn.SsvidAt` | 0..255 | 호스트가 만든 이름에서 PCI Subsystem Vendor ID가 시작하는 바이트 위치 | Figure 452 |
| `BuiltNqn.Start` | NqnStart | 호스트가 만든 이름의 시작 문자열 | Figure 452 |
| `BuiltNqn.VID` | 0..65535 | 호스트가 만든 이름의 PCI Vendor ID 자리에 있는 네 글자를 16진수 ASCII 문자열로 읽은 값 | Figure 452 |
| `BuiltNqn.VidAt` | 0..255 | 호스트가 만든 이름에서 PCI Vendor ID가 시작하는 바이트 위치 | Figure 452 |
| `CC.AMS` | Arb | 호스트가 CC에 써 둔 중재 방식 | Figure 78 |
| `CC.CSS` | Css | 호스트가 CC에 써 둔 I/O 명령 집합 | Figure 78 |
| `CC.EN` | bool | 컨트롤러 활성화 비트의 현재 값 (행동) | Figure 78 |
| `CC.IOCQES` | 0..15 | 호스트가 CC에 써 둔 I/O 완료 큐 항목 크기 지수 | Figure 78 |
| `CC.IOSQES` | 0..15 | 호스트가 CC에 써 둔 I/O 제출 큐 항목 크기 지수 | Figure 78 |
| `CC.MPS` | 0..15 | 호스트가 CC에 써 둔 메모리 페이지 크기 지수 | Figure 78 |
| `CC.SHN` | Shn | 호스트가 CC에 써 둔 셧다운 알림 | Figure 78 |
| `CList.BadAt` | 0..2046 | 컨트롤러 목록에서 처리할 수 없는 항목 가운데 처음 것의 번호 (0부터 셈). 그런 항목이 없으면 의미가 없음 | Figure 138 |
| `CList.HasBad` | bool | 형식이 올바른 컨트롤러 목록에 처리할 수 없는 항목이 있음 |  |
| `CMD.BME` | bool | 호스트가 PCI Command 레지스터에 써 둔 Bus Master 활성화 비트 | Figure 12 |
| `CMD.PEE` | bool | 호스트가 PCI Command 레지스터에 써 둔 패리티 오류 응답 활성화 비트 | Figure 12 |
| `Create.ANAGRPID` | 0..4294967295 | 생성 명령의 데이터에 호스트가 적은 ANA 그룹 번호. 0이면 컨트롤러에 맡김 | Figure 266 |
| `Create.CapRem` | 0..18446744073709551615 bytes | 생성 명령이 요청한 네임스페이스 용량(NCAP에 블록 데이터 크기를 곱한 값)을 용량 입도로 나눈 나머지. 입도를 보고하지 않으면 0 | 8.12.1 |
| `Create.LBAF` | 0..15 | 생성 명령이 요청한 LBA 형식의 번호 (FLBAS 비트 3:0) | Figure 266 |
| `Create.NCAP` | 0..18446744073709551615 blocks | 생성 명령이 요청한 네임스페이스 용량 | Figure 266 |
| `Create.NSZE` | 0..18446744073709551615 blocks | 생성 명령이 요청한 네임스페이스 크기 | Figure 266 |
| `Create.NVMSETID` | 0..65535 | 생성 명령의 데이터에 호스트가 적은 NVM Set 번호. 0이면 컨트롤러에 맡김 | Figure 266 |
| `Create.PI` | FmtPi | 생성 명령이 요청한 보호 정보 유형 (DPS 비트 2:0) | Figure 266 |
| `Create.SizeRem` | 0..18446744073709551615 bytes | 생성 명령이 요청한 네임스페이스 크기(NSZE에 블록 데이터 크기를 곱한 값)를 크기 입도로 나눈 나머지. 입도를 보고하지 않으면 0 | 8.12.1 |
| `CreateCQ.PC` | bool | Create I/O Completion Queue의 물리적 연속 비트 (CDW11.PC) | Figure 151 |
| `CreateSQ.PC` | bool | Create I/O Submission Queue의 물리적 연속 비트 (CDW11.PC) | Figure 155 |
| `Db.EventIdxBytes` | 0..2147483647 bytes | 호스트가 EventIdx 버퍼로 준비한 물리적으로 연속인 메모리의 크기 |  |
| `Db.RelaxedOrdering` | bool | Doorbell 쓰기 요청의 Relaxed Ordering 비트 |  |
| `Db.ShadowBytes` | 0..2147483647 bytes | 호스트가 Shadow Doorbell 버퍼로 준비한 물리적으로 연속인 메모리의 크기 |  |
| `DirRcv.ReqBytes` | 4..17179869184 bytes | Directive Receive가 요청한 전송 길이. `cmd.NUMD`에 1을 더한 dword 수를 바이트로 나타낸 값이다 | Figure 172 |
| `Fab.Connects` | bool | 호스트가 이 단계에서 Fabrics Connect 명령으로 연결함 |  |
| `Fab.HOSTID` | 0..340282366920938463463374607431768211455 | Fabrics Connect 명령이 지정한 Host Identifier |  |
| `Fab.HostIdBits` | {Bits64, Bits128} | Fabrics 호스트가 사용하는 Host Identifier의 크기 |  |
| `Fmt.SelMS` | 0..65535 bytes | Format NVM이 고른 LBA 형식의 블록당 메타데이터 크기 | Figure 250 |
| `Frame.Bp0Lock` | bool | 장치 구성 블록 쓰기의 데이터에 든 부트 파티션 0의 잠금 비트 | Figure 467 |
| `Frame.Bp1Lock` | bool | 장치 구성 블록 쓰기의 데이터에 든 부트 파티션 1의 잠금 비트 | Figure 467 |
| `Frame.BpProtect` | bool | 장치 구성 블록 쓰기의 데이터에 든 Boot Partition Protection Enable 비트 | Figure 467 |
| `Frame.Counter` | 0..4294967295 | 요청 프레임의 Write Counter 필드 | Figure 471 |
| `Frame.Key` | 0..18446744073709551615 | 키 프로그래밍 요청의 프레임에 든 인증 키를 대표하는 값 (키가 다르면 값도 다름) | Figure 472 |
| `Frame.Req` | RpmbReq | 명령에 딸린 RPMB 데이터 프레임의 요청 종류 | Figure 468 |
| `Frame.Target` | 0..255 | 명령에 딸린 RPMB 데이터 프레임의 RPMB Target 필드 | Figure 471 |
| `Frame.WpacPermanent` | bool | 장치 구성 블록 쓰기의 데이터에 든 Namespace Write Protection Authentication Control 비트 1 | Figure 467 |
| `Frame.WpacUntilPc` | bool | 장치 구성 블록 쓰기의 데이터에 든 Namespace Write Protection Authentication Control 비트 0 | Figure 467 |
| `Fuse.AbortsFirst` | 0..255 | 호스트가 첫 명령을 지정하여 제출한 Abort 명령의 수 |  |
| `Fuse.AbortsSecond` | 0..255 | 호스트가 둘째 명령을 지정하여 제출한 Abort 명령의 수 |  |
| `Fuse.FirstDb` | 0..4294967295 | 첫 명령을 컨트롤러에 알린 Tail Doorbell 쓰기의 일련번호 |  |
| `Fuse.FirstSlot` | 0..65535 | 그 쌍의 첫 명령을 넣은 슬롯 번호 |  |
| `Fuse.FirstSq` | 0..65535 | 그 쌍의 첫 명령을 넣은 제출 큐 번호 |  |
| `Fuse.PeerNLB` | 0..65535 blocks | 이 결합 명령의 짝이 되는 명령의 논리 블록 수 (0부터 세는 값) |  |
| `Fuse.PeerNSID` | 0..4294967295 | 이 결합 명령의 짝이 되는 명령의 NSID |  |
| `Fuse.PeerSLBA` | 0..18446744073709551615 blocks | 이 결합 명령의 짝이 되는 명령의 시작 논리 블록 주소 |  |
| `Fuse.SecondDb` | 0..4294967295 | 둘째 명령을 컨트롤러에 알린 Tail Doorbell 쓰기의 일련번호 |  |
| `Fuse.SecondSlot` | 0..65535 | 그 쌍의 둘째 명령을 넣은 슬롯 번호 |  |
| `Fuse.SecondSq` | 0..65535 | 그 쌍의 둘째 명령을 넣은 제출 큐 번호 |  |
| `Fuse.Submitted` | bool | 호스트가 이 단계에서 결합 명령 한 쌍을 제출함 |  |
| `Host.AbortsOut` | 0..65535 | 이 단계가 끝날 때 호스트가 제출하고 완료를 받지 않은 Abort 명령의 수 |  |
| `Host.AdminResetDue` | bool | Admin 명령에서 심각한 오류가 생긴 뒤 아직 컨트롤러 전체의 리셋이 없었음 |  |
| `Host.AeStep` | AeStep | 호스트가 보고받은 이벤트를 처리하는 단계 | 7.7 |
| `Host.AerGoal` | 1..256 | 호스트가 항상 남겨 두려는 Asynchronous Event Request의 수 (7.7절의 n) |  |
| `Host.AerOut` | 0..256 | 호스트가 제출하고 아직 완료를 받지 않은 Asynchronous Event Request의 수 |  |
| `Host.AnaAccepts` | bool | 호스트가 이 단계에서 ANA 로그 사본을 일관된 것으로 받아들임 |  |
| `Host.AnaChecksBy` | AnaCheck | 호스트가 이 단계에서 살펴보는 ANA Group Descriptor의 변화를 판단하는 방법 |  |
| `Host.AnaConfirmed` | bool | 호스트가 알고 있는 ANA 상태와 ANA 그룹에 든 NSID를 변화가 끝난 뒤의 새 내용으로 확인된 것으로 보고 사용함 |  |
| `Host.AnaCountFirst` | 0..18446744073709551615 | 호스트가 ANA 로그를 처음 읽을 때 본 Change Count |  |
| `Host.AnaCountLast` | 0..18446744073709551615 | 호스트가 ANA 로그 머리글을 다시 읽었을 때 본 Change Count |  |
| `Host.AnaHeaderReread` | bool | 호스트가 ANA 로그 사본을 다 읽은 뒤 머리글을 다시 읽음 |  |
| `Host.AnaNoticeOpen` | bool | 이 컨트롤러의 ANA 변경 알림을 받은 뒤 이 컨트롤러의 ANA 로그 읽기가 아직 성공하지 않음 |  |
| `Host.AnaReadCmds` | 0..65535 | 호스트가 지금 해석하는 ANA 로그 사본을 읽는 데 쓴 Get Log Page 명령의 수 |  |
| `Host.AnaRestarts` | bool | 호스트가 ANA 로그를 처음부터 다시 읽음 |  |
| `Host.AnaResumes` | bool | 호스트가 ANA 상태 때문에 멈추었던 명령 보내기를 이 단계에서 다시 시작함 |  |
| `Host.AnaRetryOpen` | bool | ANA 상태 때문에 다시 보낸 명령이 오류로 끝난 뒤 네임스페이스에 접근을 제공하는 모든 컨트롤러의 ANA 로그 읽기가 아직 끝나지 않음 |  |
| `Host.AnaSeen` | AnaState | 호스트가 ANA 로그나 완료 상태로 마지막에 알게 된 이 컨트롤러의 ANA 상태 |  |
| `Host.AtomCompareWrite` | 0..65535 blocks | 호스트가 Compare and Write에서 원자적이라고 보는 크기 (0부터 세는 값) |  |
| `Host.AtomNormal` | 0..65535 blocks | 호스트가 정상 동작 중 원자적이라고 보는 쓰기 크기 (0부터 세는 값) |  |
| `Host.AtomPowerFail` | 0..65535 blocks | 호스트가 전원 차단 중에도 원자적이라고 보는 쓰기 크기 (0부터 세는 값) |  |
| `Host.CapacityFrom` | AnaState | 호스트가 용량 정보로 쓰는 Identify Namespace 자료를 돌려준 컨트롤러가 그때 보고한 ANA 상태 |  |
| `Host.CbaHitsDma` | bool | 호스트가 CMBMSC에 쓰는 주소 범위가 호스트가 DMA에 쓸 주소와 겹침 |  |
| `Host.CfsConsulted` | bool | 시간 초과나 되풀이되는 오류를 겪은 뒤 호스트가 CSTS를 읽음 |  |
| `Host.CfsHandled` | bool | 호스트가 치명적 오류에 대한 복구를 이 단계에서 끝냄 (성공으로 끝내거나 포기함) |  |
| `Host.CfsResetTried` | bool | 현재의 치명적 오류 조건에 대해 Controller Reset을 이미 했으나 조건이 남아 있음 |  |
| `Host.CfsSeen` | bool | 호스트가 마지막으로 읽은 CSTS.CFS가 1이었음 |  |
| `Host.CheckedCqes` | bool | 호스트가 현재 구간에서 완료 큐에 새 항목이 있는지 확인함 |  |
| `Host.CmbWritesSent` | bool | 이번에 제출하는 명령에 필요한 CMB 쓰기를 모두 보냄 |  |
| `Host.CoolsDevice` | bool | 호스트 플랫폼이 추가 냉각이나 작업 부하 감소로 장치 온도를 낮추는 중임 |  |
| `Host.CqAcked` | 0..4294967295 | 호스트가 이 단계에서 Head Doorbell을 써서 확인해 준 항목 가운데 `Int.CqUnacked`에 드는 항목의 수 |  |
| `Host.CqHead` | 0..65535 | 호스트가 관리하는 완료 큐의 Head 포인터 |  |
| `Host.CqTakes` | bool | 호스트가 이 단계에서 완료 큐의 항목 하나를 꺼냄 |  |
| `Host.CreatesBadQ` | bool | 이 단계의 큐 생성 명령이 손상된 큐를 다시 만드는 것임 |  |
| `Host.CutsPower` | bool | 호스트가 이 단계에서 컨트롤러의 전원을 스스로 끊음 (예고 없이 전원이 사라지는 일은 들지 않음) |  |
| `Host.DeallocAlign` | 0..65536 blocks | 호스트가 할당 해제 범위의 시작 위치를 맞추는 정렬 |  |
| `Host.DeallocGran` | 0..65536 blocks | 호스트가 할당 해제 범위의 크기를 맞추는 단위 |  |
| `Host.DeclaresAllDown` | bool | 호스트가 대상 ANA 그룹에 이르는 모든 경로가 끊겼다고 판정함 |  |
| `Host.DeletesBadQ` | bool | 호스트가 오류 때문에 동작이 손상되었다고 보고 이 단계에서 I/O 큐를 삭제함 |  |
| `Host.DescsExamined` | 0..4294967295 | 읽어 둔 로그의 LBA Range Descriptor 중 호스트가 Get LBA Status 명령으로 범위를 조사한 것의 수 |  |
| `Host.DtwinPlanTime` | 0..18446744073709551615 ms | 호스트가 한 DTWIN에 머무르기로 계획한 시간 |  |
| `Host.DtwinReads` | 0..18446744073709551615 | 호스트가 현재 DTWIN에 들어간 뒤 대상 NVM Set에 보낸 4KiB 임의 읽기의 횟수 |  |
| `Host.DtwinWrites` | 0..18446744073709551615 | 호스트가 현재 DTWIN에 들어간 뒤 대상 NVM Set에 보낸 최적 쓰기 크기 단위 쓰기의 횟수 |  |
| `Host.EditsCqList` | bool | 호스트가 살펴보는 번호의 I/O 완료 큐를 설명하는 PRP List의 위치나 값을 바꿈 |  |
| `Host.EditsSqList` | bool | 호스트가 살펴보는 번호의 I/O 제출 큐를 설명하는 PRP List의 위치나 값을 바꿈 |  |
| `Host.EndsTelemetry` | bool | 호스트가 이 단계에서 Telemetry 수집을 마친 것으로 처리함 |  |
| `Host.ErrorRunLimit` | 2..65535 | 호스트가 오류가 되풀이된다고 판단하는 잇단 오류의 수 |  |
| `Host.FwImages` | 0..7 | 호스트가 다운로드를 시작하고 아직 Firmware Commit을 완료하지 않은 펌웨어 이미지의 수 |  |
| `Host.GivesUp` | bool | 호스트가 CSTS.RDY 전환을 더 기다리지 않고 실패로 처리함 |  |
| `Host.IntAcked` | 0..4294967295 | 호스트가 이 단계에서 Head Doorbell을 써서 확인해 준 항목 가운데 `Int.Unacked`에 드는 항목의 수 |  |
| `Host.IntStep` | IntStep | 호스트가 살펴보는 벡터의 인터럽트를 처리하는 단계 | 7.5.1.1 |
| `Host.IrqSetUp` | bool | 리셋 이후 큐 수에 맞춰 MSI 또는 MSI-X 레지스터를 설정함 |  |
| `Host.IsAnaRetry` | bool | 이 단계의 명령이 ANA 상태 때문에 실패한 명령을 다시 보낸 것임 |  |
| `Host.JudgesError` | bool | 호스트가 시간 초과나 되풀이되는 오류보다 심각한 오류가 있는지를 이 단계에서 판정함 |  |
| `Host.KaLeft` | 0..4294967295 ms | 이 단계가 끝났을 때 호스트의 Keep Alive 타이머가 만료되기까지 남은 시간 |  |
| `Host.KaTimedOut` | bool | 호스트가 이 단계에 Keep Alive Timeout이 일어났다고 판정함 |  |
| `Host.KnownLsiri` | 0..65535 | 호스트가 기능 15h를 마지막으로 읽거나 설정하여 알고 있는 보고 간격 (100ms 단위) |  |
| `Host.KnowsCtrl` | bool | 리셋 이후 Identify Controller 자료 구조를 읽음 |  |
| `Host.KnowsNs` | bool | 리셋 이후 컨트롤러에 연결된 네임스페이스마다 Identify Namespace 자료 구조를 읽음 |  |
| `Host.LbaDescScanned` | bool | 호스트가 살펴보는 범위 서술자가 가리키는 LBA 범위 전체를 Get LBA Status 명령으로 조사함 |  |
| `Host.LbaElementDone` | bool | 호스트가 이 단계에서 살펴보는 네임스페이스 요소의 조사를 마침 |  |
| `Host.LbaFromLog` | bool | 이 Get LBA Status 명령이 로그의 살펴보는 네임스페이스 요소에 있는 범위를 조사하려고 보낸 것임 |  |
| `Host.LbaScanPlan` | LbaScan | 호스트가 이 단계에서 정한 조사 범위 |  |
| `Host.LbaWholeNsScanned` | bool | 호스트가 살펴보는 요소의 네임스페이스에 있는 모든 LBA를 조사함 |  |
| `Host.LossHandled` | bool | 호스트가 ANA Persistent Loss 상태를 보고한 대상 ANA 그룹에 대한 조치를 이 단계에서 마침 |  |
| `Host.LsiAlertOpen` | bool | LBA Status Information Alert를 받은 뒤 호스트가 로그 0Eh의 처리를 아직 마치지 않음 |  |
| `Host.LsiCovered` | 0..4294967295 bytes | 마지막 알림을 받은 뒤 호스트가 RAE를 1로 두고 로그 0Eh를 처음부터 이어서 읽은 바이트 수 |  |
| `Host.LsiDone` | bool | 호스트가 읽어 둔 로그 0Eh의 처리를 이 단계에서 마침 |  |
| `Host.LsiFresh` | bool | 호스트가 읽어 둔 로그 0Eh의 내용을 최신이라고 보고 사용함 |  |
| `Host.LsiGen` | 0..65535 | 호스트가 RAE를 1로 두고 처음 읽은 LBA Status Generation Counter |  |
| `Host.LsiNewer` | bool | RAE를 0으로 두고 마지막으로 다시 읽은 LBA Status Generation Counter가 RAE를 1로 두고 처음 읽은 값과 달랐음 |  |
| `Host.LsiReadDue` | bool | 호스트가 로그 0Eh 전체를 RAE가 1인 명령으로 읽는 일을 남겨 두고 있음 |  |
| `Host.LsiriRead` | bool | 마지막 Controller Level Reset 뒤에 기능 15h의 Get Features가 성공한 적이 있음 |  |
| `Host.MetaAddr` | 0..18446744073709551615 bytes | 호스트가 이 명령의 메타데이터를 두거나 받으려고 준비한 버퍼의 시작 주소 |  |
| `Host.NeedsAtomic` | bool | 호스트가 이 쓰기 명령이나 Compare and Write 결합 명령의 전체가 다른 명령과 섞이지 않는다고 가정함 |  |
| `Host.NeedsPfAtomic` | bool | 호스트가 이 쓰기 명령이 전원 차단이나 오류로 중단되어도 이전 데이터 전체나 새 데이터 전체만 남는다고 가정함 | 6.4.2 |
| `Host.NidEnds` | bool | 호스트가 해석하는 자리를 목록의 끝으로 보고 읽기를 멈춤 |  |
| `Host.NidUses` | bool | 호스트가 해석하는 서술자의 값을 네임스페이스의 식별자로 사용함 |  |
| `Host.NqnSame` | bool | 호스트가 두 이름이 같다고 판정함 |  |
| `Host.NsDataRsvd` | 0..4294967295 | 네임스페이스 생성 자료 구조의 예약된 필드에 넣은 값 | Figure 269 |
| `Host.OptWriteSize` | 0..281474976710655 bytes | 호스트가 성능을 위해 목표로 삼는 쓰기 크기 |  |
| `Host.PathState` | AnaState | 호스트가 고른 컨트롤러가 보고한 ANA 상태 |  |
| `Host.PathsChecked` | 0..65535 | 호스트가 판정 전에 ANA 상태를 확인한 컨트롤러의 수 |  |
| `Host.PciSetUp` | bool | PCI 레지스터가 마지막으로 초기화된 뒤 PCI와 PCI Express 레지스터를 시스템 구성에 맞게 설정함 |  |
| `Host.PelReadsVsi` | bool | 호스트가 살펴보는 이벤트의 Vendor Specific Information 필드를 읽음 |  |
| `Host.PelVsiOffset` | 0..65535 bytes | 호스트가 Vendor Specific Information 필드의 시작으로 본 이벤트 안의 위치 |  |
| `Host.PicksPath` | bool | 호스트가 이 단계에서 대상 네임스페이스의 명령을 보낼 컨트롤러를 새로 고름 |  |
| `Host.PieceIsStart` | bool | 이번에 보내는 조각이 펌웨어 이미지의 첫 부분을 담고 있음 |  |
| `Host.PmrGivesUp` | bool | 호스트가 PMRSTS.NRDY 전환을 더 기다리지 않고 실패로 처리함 |  |
| `Host.QDeleteTimeout` | 1..4294967295 ms | 호스트가 큐 삭제 명령의 완료를 기다리는 한도 |  |
| `Host.QRepair` | QRepair | 손상된 I/O 큐를 되살리는 호스트의 단계. 심각한 오류로 큐가 손상되면 Delete가 되고 그 큐의 삭제가 성공하면 Create가 되며 다시 생성이 성공하거나 리셋이 일어나면 Normal이 된다 |  |
| `Host.ReadsNid` | bool | 호스트가 이 단계에서 식별 서술자 목록의 서술자 자리 하나를 해석함 |  |
| `Host.ReclaimsHmb` | bool | 호스트가 이 단계에서 컨트롤러에 빌려준 Host Memory Buffer 영역을 다른 용도로 돌림 |  |
| `Host.Recovery` | Recovery | 호스트가 보고받은 오류에 대해 수행하는 복구 |  |
| `Host.ReinitLeft` | bool | 치명적 오류 때문에 Controller Level Reset을 한 뒤 아직 CC.EN을 다시 1로 쓰지 않음 |  |
| `Host.ResetPlan` | ResetPlan | 호스트가 이 단계에서 NSSR이나 PCI Express의 수단으로 하는 리셋. Controller Reset은 `CC.EN`으로 나타난다 |  |
| `Host.RetryEvery` | 0..255000 ms | 같은 컨트롤러에 다시 보낼 때 호스트가 쓰는 시도 간격 |  |
| `Host.RetryRem` | 0..255000 ms | `IDC.ANATT`초를 `Host.RetryEvery`로 나눈 나머지 |  |
| `Host.RetryState` | AnaState | 호스트가 이 단계에서 실패한 명령을 다시 보내는 컨트롤러가 대상 네임스페이스에 대해 보고하는 ANA 상태. 다시 보내지 않으면 의미가 없음 |  |
| `Host.RetryVia` | RetryVia | 호스트가 이 단계에서 정한 실패한 명령의 처리 방법 |  |
| `Host.RpmbAccessBytes` | 0..4294967295 bytes | 호스트가 RPMB 접근 한 번의 최대 크기로 사용하는 값. 0이면 사용하지 않음 |  |
| `Host.RpmbTotalBytes` | 0..4294967295 bytes | 호스트가 RPMB 하나의 크기로 사용하는 값. 0이면 사용하지 않음 |  |
| `Host.ScReset` | ScReset | 호스트가 자원을 할당한 뒤 Online으로 바꾸기 전에 부 컨트롤러에 수행하는 리셋 |  |
| `Host.SendsBpImage` | bool | 이 Firmware Image Download가 부트 파티션에 기록할 이미지의 조각을 보냄 |  |
| `Host.SendsKa` | bool | 호스트가 이 단계에서 Keep Alive 명령을 제출함 |  |
| `Host.ShowsRange` | bool | 호스트가 살펴보는 LBA 범위를 운영체제, EFI, BIOS에 보이게 함 |  |
| `Host.SqAdds` | bool | 호스트가 이 단계에서 제출 큐에 새 항목 하나를 넣음 |  |
| `Host.SqAssocSet` | 0..65535 | 호스트가 이 명령의 I/O 제출 큐를 만들 때 연결한 NVM Set 번호. 0이면 연결하지 않음 |  |
| `Host.SqHead` | 0..65535 | 호스트가 완료 큐 항목의 SQHD로 알고 있는 제출 큐의 Head 포인터 | Figure 124 |
| `Host.SqSet` | 0..65536 | 이 명령의 I/O 제출 큐로 호스트가 이전에 보낸 I/O 명령이 향한 NVM Set 번호. 보낸 적이 없으면 0이고 둘 이상의 NVM Set으로 보냈으면 65536임 |  |
| `Host.SqTail` | 0..65535 | 호스트가 관리하는 제출 큐의 Tail 포인터 |  |
| `Host.SubsysIdBy` | SubsysIdBy | 호스트가 NVM 서브시스템을 구별하는 데 쓰는 값 |  |
| `Host.TempTarget` | 0..65535 kelvin | 호스트 플랫폼이 냉각과 작업 부하를 조절하여 넘지 않게 유지하려는 Composite Temperature |  |
| `Host.ThresholdMoved` | bool | 호스트가 보고된 상태에서 다시 이벤트가 생기지 않도록 임계값을 옮김 |  |
| `Host.TimedOutOp` | Op | 호스트가 완료가 늦다는 이유로 실패 처리하는 명령의 종류 |  |
| `Host.UpdatesBp` | bool | 호스트가 부트 파티션을 갱신하는 중임 |  |
| `Host.UpdatesFw` | bool | 호스트가 펌웨어 이미지를 갱신하는 중임 |  |
| `Host.UsesBadQ` | bool | 호스트가 이 단계에서 손상된 뒤 다시 생성되지 않은 I/O 큐를 새 명령에 사용함 |  |
| `Host.UsesCapacity` | bool | 호스트가 이 단계에서 네임스페이스의 용량 정보(NUSE와 NVMCAP)를 사용함 |  |
| `Host.UsesData` | bool | 호스트가 직전 단계에 완료된 명령이 메모리에 전송한 데이터를 사용함 |  |
| `Host.UsesResultRest` | bool | 호스트가 살펴보는 결과 구조에서 Device Self-test Status가 아닌 필드를 하나라도 사용함 |  |
| `Host.UsesSegNum` | bool | 호스트가 살펴보는 결과 구조의 Segment Number 필드를 사용함 |  |
| `Host.UsesSqAssoc` | bool | 호스트가 제출 큐와 NVM Set의 연결로 예측 가능한 지연을 더 좋게 하려 함 |  |
| `Host.WantsCqs` | 0..65536 | 호스트가 이 명령으로 요청하려는 I/O 완료 큐의 수 (1부터 세는 수) |  |
| `Host.WantsLsiAlert` | bool | 호스트가 LBA Status Information Alert를 받으려 함 |  |
| `Host.WantsSqs` | 0..65536 | 호스트가 이 명령으로 요청하려는 I/O 제출 큐의 수 (1부터 세는 수) |  |
| `Host.WantsWindow` | PlmWindow | 호스트가 대상 NVM Set에 대해 원하는 구간. 현재 구간과 다르면 Set Features(14h)로 전환을 요청함 |  |
| `Host.WatchCmdAs` | CmdView | 완료를 받지 않은 그 명령을 호스트가 이 단계에서 다루는 방법 |  |
| `Host.WatchEnabled` | bool | 호스트가 살펴보는 이벤트의 보고를 켜 둠 (Asynchronous Event Configuration 기능의 값) |  |
| `Host.WorkloadPending` | 0..65535 | 작업 부하 2의 측정 중에 완료되지 않고 처리를 기다리는 쓰기 명령의 수 |  |
| `Host.WorkloadSqRoom` | 0..4294967295 | 작업 부하 2에 쓰는 I/O 제출 큐들이 한꺼번에 담을 수 있는 명령 수의 합 |  |
| `Host.WriteAlign` | 0..65536 blocks | 호스트가 쓰기 시작 위치를 맞추는 정렬 |  |
| `Host.WriteGran` | 0..65536 blocks | 호스트가 쓰기 크기를 맞추는 단위 |  |
| `Host.WritesHmb` | HmbTarget | 호스트가 이 단계에서 내용을 바꾸는 Host Memory Buffer 관련 메모리 |  |
| `Host.WritesPciReg` | bool | 호스트가 이 단계에서 컨트롤러의 PCI Express 레지스터를 바꿈 | 2 |
| `HostNqn.Dash` | bool | 호스트 이름의 연도와 월 사이에 붙임표가 있음 |  |
| `HostNqn.Encoding` | NqnEnc | 호스트 이름의 부호화 |  |
| `HostNqn.Form` | NqnForm | 호스트 이름의 형식 | 7.9 |
| `HostNqn.Length` | 0..256 bytes | 끝의 널 문자를 뺀 호스트 이름의 길이 |  |
| `HostNqn.Month` | 0..119999 | 호스트 이름에 든 날짜를 그레고리력의 연월로 읽은 값 (연도 × 12 + 월 − 1) |  |
| `HostNqn.MonthDigits` | 0..8 | 호스트 이름에 든 월의 자릿수 |  |
| `HostNqn.NulAt` | 0..256 bytes | 호스트가 이름을 둔 256바이트 필드에서 첫 널 문자의 바이트 위치. 256이면 널 문자가 없음 |  |
| `HostNqn.Owner` | NqnOwner | 호스트 이름에 든 역순 도메인 이름 |  |
| `HostNqn.Parts` | NqnParts | 호스트 이름의 처음 네 바이트 뒤의 구성 | 7.9 |
| `HostNqn.Prefix` | NqnPrefix | 호스트 이름의 처음 네 바이트 |  |
| `HostNqn.UuidAt` | 0..256 bytes | 호스트 이름에서 16진수를 붙임표로 8과 4와 4와 4와 12자리로 나누어 쓴 UUID 문자열이 `:uuid:` 바로 뒤에서 시작하는 바이트 위치. 256이면 그런 문자열이 없음 |  |
| `HostNqn.YearDigits` | 0..8 | 호스트 이름에 든 연도의 자릿수 |  |
| `Int.MaskVia` | MaskWay | 호스트가 이 단계에서 인터럽트를 가리거나 푸는 수단 |  |
| `Int.Masked` | bool | 살펴보는 벡터의 INTM 비트. 호스트가 INTMS의 해당 비트에 1을 쓰면 1이 되고 INTMC의 해당 비트에 1을 쓰면 0이 됨 |  |
| `Int.VectorsUsed` | 1..2048 | 호스트가 사용하도록 설정한 인터럽트 벡터 수 |  |
| `Link.RefClk` | bool | 호스트 플랫폼이 장치에 기준 클록을 공급함 |  |
| `MC.MME` | 0..5 | 호스트가 할당한 MSI 메시지 수의 지수 (2^값개) | Figure 36 |
| `MC.MSIE` | bool | 호스트가 써 둔 MSI 활성화 비트 | Figure 36 |
| `MMASK.MASK` | bool | 호스트가 써 둔 대상 MSI 메시지의 마스크 비트 | Figure 40 |
| `MTAB.VectorMask` | bool | 호스트가 써 둔 MSI-X Table에서 살펴보는 벡터의 마스크 비트 | 7.5.2 |
| `MXC.FM` | bool | 호스트가 써 둔 MSI-X Function Mask 비트. 1이면 모든 벡터를 가림 | Figure 44 |
| `MXC.MXE` | bool | 호스트가 써 둔 MSI-X 활성화 비트 | Figure 44 |
| `Nqn.HostKept` | 0..340282366920938463463374607431768211455 | 호스트가 받은 이름으로 보관하고 비교하는 바이트열을 대표하는 값 |  |
| `PMR.HostReads` | bool | 호스트가 이 단계에서 PMR 메모리를 읽음 |  |
| `PMRCTL.EN` | bool | 호스트가 써 둔 PMR 활성화 비트 | Figure 92 |
| `PXDC.MPS` | 0..5 | 호스트가 정한 최대 TLP 데이터 크기의 지수 (128 × 2^값 바이트) | Figure 51 |
| `PXDC.MRRS` | 0..5 | 호스트가 정한 최대 읽기 요청 크기의 지수 (128 × 2^값 바이트) | Figure 51 |
| `PXDC.PFE` | bool | 호스트가 써 둔 Phantom Function 활성화 비트 | Figure 51 |
| `PXLC.ECPM` | bool | 호스트가 써 둔 클록 전원 관리 활성화 비트 | Figure 54 |
| `Prp.Kind` | PrpKind | 호스트가 PRP List에서 살펴보는 항목에 넣은 내용의 쓰임 (명령 안의 PRP1과 PRP2는 제외) |  |
| `Prp.PBAO` | 0..18446744073709551615 bytes | PRP List에서 살펴보는 항목에 넣은 페이지 주소와 오프셋 (PBAO) | Figure 109 |
| `Q.ListOffset` | 0..2147483647 bytes | 큐를 설명하는 PRP List의 항목들 가운데 가장 큰 페이지 내 오프셋 |  |
| `Q.PhaseReady` | bool | 생성하는 완료 큐의 메모리에서 Phase Tag가 모두 0으로 초기화됨 |  |
| `Q.Place` | Place | 생성하는 I/O 큐의 메모리가 놓인 위치 |  |
| `RNG.InStream` | bool | 살펴보는 범위의 논리 블록이 스트림에 연결되어 있음 |  |
| `RNG.Len` | 0..4294967295 blocks | 살펴보는 Dataset Management 범위의 논리 블록 수 (임의로 고른 하나) | Figure 370 |
| `RNG.Len_RemNPDG` | 0..65535 blocks | 살펴보는 범위의 논리 블록 수를 권장 할당 해제 크기 단위(NPDG+1)로 나눈 나머지 |  |
| `RNG.Len_RemSGS` | 0..281474976710655 blocks | 살펴보는 범위의 논리 블록 수를 `STR.SgsBlocks`로 나눈 나머지 |  |
| `RNG.SLBA` | 0..18446744073709551615 blocks | 살펴보는 Dataset Management 범위의 시작 LBA | Figure 370 |
| `RNG.SLBA_RemNPDA` | 0..65535 blocks | 살펴보는 범위의 시작 LBA를 권장 할당 해제 정렬(NPDA+1)로 나눈 나머지 |  |
| `RNG.SLBA_RemSGS` | 0..281474976710655 blocks | 살펴보는 범위의 시작 LBA를 `STR.SgsBlocks`로 나눈 나머지 |  |
| `Reg.Access` | {None, Read, Write} | 이 단계에서 호스트가 하는 레지스터 접근의 종류 (행동) |  |
| `Reg.DbQid` | 0..65535 | 호스트가 쓰는 Doorbell의 큐 번호 |  |
| `Reg.IDX` | 0..1073741823 dwords | Index 레지스터에 쓰는 dword 오프셋 | Figure 101 |
| `Reg.Locked` | bool | 잠금(locked) 접근임 |  |
| `Reg.Name` | RegName | 호스트가 접근하는 레지스터 (행동) | Figure 68 |
| `Reg.Offset` | 0..4294967295 | 접근 시작 위치 (레지스터 공간의 바이트 오프셋) |  |
| `Reg.RsvdWrite` | 0..4294967295 | 호스트가 레지스터에 쓰는 값에서 예약된 비트 부분 |  |
| `Reg.UsedMmio` | bool | 지금까지 메모리 직접 매핑으로 접근한 적이 있음 |  |
| `Reg.Value` | 0..4294967295 | 호스트가 쓰는 32비트 값 |  |
| `Reg.Via` | RegVia | 호스트가 레지스터에 접근하는 경로 | 3.2 |
| `Reg.Width` | 1..64 bytes | 접근 폭 |  |
| `SF.AB` | 0..7 | Set Features가 지정한 Arbitration Burst (2의 지수. 7은 제한 없음) | Figure 277 |
| `SF.ACRE` | bool | Set Features가 지정한 Advanced Command Retry Enable | Figure 317 |
| `SF.AE_AnaChange` | bool | Set Features가 지정한 비대칭 접근 변경 통지 비트 (비트 11) | Figure 291 |
| `SF.AE_EnduranceEvent` | bool | Set Features가 지정한 Endurance Group 이벤트 로그 변경 통지 비트 (비트 14) | Figure 291 |
| `SF.AE_FwActivationStarting` | bool | Set Features가 지정한 펌웨어 활성화 통지 비트 (비트 9) | Figure 291 |
| `SF.AE_LbaStatusAlert` | bool | Set Features가 지정한 LBA 상태 정보 통지 비트 (비트 13) | Figure 291 |
| `SF.AE_NsAttrChanged` | bool | Set Features가 지정한 네임스페이스 속성 통지 비트 (비트 8) | Figure 291 |
| `SF.AE_PredLatEvent` | bool | Set Features가 지정한 Predictable Latency 이벤트 로그 변경 통지 비트 (비트 12) | Figure 291 |
| `SF.AE_TelemetryChanged` | bool | Set Features가 지정한 Telemetry 로그 통지 비트 (비트 10) | Figure 291 |
| `SF.APSTE` | bool | Set Features가 지정한 자율 전력 상태 전환 사용 비트 | Figure 292 |
| `SF.APST_Entry` | 0..31 | 자료 구조에서 임의로 고른 항목의 전력 상태 번호 | Figure 293 |
| `SF.APST_ITPS` | 0..31 | 고른 항목의 전환할 전력 상태 번호 | Figure 293 |
| `SF.APST_ITPT` | 0..16777215 ms | 고른 항목의 전환 전 유휴 시간. 0이면 그 상태에서 전환하지 않음 | Figure 293 |
| `SF.APST_Reserved` | 0..34359738367 | 고른 항목에서 ITPT와 ITPS를 뺀 예약된 비트(63~32와 2~0)의 값 | Figure 293 |
| `SF.CD` | bool | Set Features가 지정한 병합 끄기 비트 | Figure 289 |
| `SF.DN` | bool | Set Features가 지정한 Disable Normal 비트 | Figure 290 |
| `SF.DULBE` | bool | Set Features가 지정한 할당 해제 블록 오류 사용 비트 | Figure 284 |
| `SF.EGCW` | 0..255 | Set Features가 지정한 Endurance Group Critical Warnings 필드 | Figure 319 |
| `SF.EHM` | bool | Set Features가 지정한 Enable Host Memory 비트 | Figure 295 |
| `SF.ENDGID` | 0..65535 | 명령이 지정한 Endurance Group 번호. 0이면 경고 필드를 쓰지 않음 | Figure 319 |
| `SF.EXHID` | bool | Set Features가 지정한 128비트 Host Identifier 사용 비트 | Figure 321 |
| `SF.Entry_IdlePower` | 0..6553500 | 고른 항목이 설명하는 전력 상태의 보고된 유휴 전력 (0.0001W 단위. 0은 보고하지 않음) | Figure 252 |
| `SF.HMB_BADD` | 0..18446744073709551615 bytes | 목록에서 임의로 고른 항목의 Buffer Address | Figure 301 |
| `SF.HMB_BSIZE` | 0..4294967295 | 고른 항목의 Buffer Size (CC.MPS가 정한 페이지 단위) | Figure 301 |
| `SF.HMB_EntryBytes` | 0..18446744073709551615 | 고른 항목의 주소에서 시작하는 연속된 버퍼 영역의 실제 크기 (바이트 수) |  |
| `SF.HMB_Unmodified` | bool | 목록과 버퍼의 내용이 컨트롤러가 마지막으로 본 그대로임 |  |
| `SF.HMDLA` | 0..18446744073709551615 bytes | Set Features가 지정한 Host Memory Descriptor List의 주소 (HMDLUA와 HMDLLA를 합친 값) | Figure 297 |
| `SF.HMDLEC` | 0..4294967295 | Set Features가 지정한 목록의 항목 수 | Figure 299 |
| `SF.HOSTID` | 0..340282366920938463463374607431768211455 | Set Features가 지정한 Host Identifier | Figure 322 |
| `SF.HPW` | 0..255 | Set Features가 지정한 High Priority Weight (0부터 세는 값) | Figure 277 |
| `SF.HSIZE` | 0..4294967295 | Set Features가 지정한 버퍼 크기 (CC.MPS가 정한 페이지 단위) | Figure 296 |
| `SF.ITPS_IdlePower` | 0..6553500 | 고른 항목의 ITPS가 가리키는 전력 상태의 보고된 유휴 전력 (0.0001W 단위. 0은 보고하지 않음) | Figure 252 |
| `SF.ITPS_NonOp` | bool | 고른 항목의 ITPS가 가리키는 전력 상태가 비동작 상태임 (NOPS 비트) | Figure 252 |
| `SF.IV` | 0..65535 | 명령이 지정한 인터럽트 벡터 번호 | Figure 289 |
| `SF.KATO` | 0..4294967295 ms | Set Features가 지정한 Keep Alive Timeout. 0이면 타이머를 끔 | Figure 306 |
| `SF.LBAR_BadField` | bool | 자료 구조의 유효한 항목 가운데 필드 값이 잘못된 항목이 있음 (예약된 Type이나 Attributes, 네임스페이스를 벗어난 범위) | Figure 282 |
| `SF.LPW` | 0..255 | Set Features가 지정한 Low Priority Weight (0부터 세는 값) | Figure 277 |
| `SF.LSIRI` | 0..65535 | Set Features가 지정한 보고 간격 (100ms 단위) | Figure 316 |
| `SF.MPW` | 0..255 | Set Features가 지정한 Medium Priority Weight (0부터 세는 값) | Figure 277 |
| `SF.MR` | bool | Set Features가 지정한 Memory Return 비트 (이전에 주었던 메모리를 돌려줌) | Figure 295 |
| `SF.NCQR` | 0..65535 | 요청하는 I/O 완료 큐 수 필드 (0부터 세는 값) | Figure 286 |
| `SF.NODRM` | bool | Set Features가 지정한 No-Deallocate Response Mode 비트 | Figure 318 |
| `SF.NOPPME` | bool | Set Features가 지정한 허용 모드 사용 비트 | Figure 308 |
| `SF.NSQR` | 0..65535 | 요청하는 I/O 제출 큐 수 필드 (0부터 세는 값) | Figure 286 |
| `SF.NUM` | 0..63 | Set Features가 지정한 LBA 범위의 수 (0부터 세는 값) | Figure 280 |
| `SF.PBSLC` | 0..255 | Set Features가 지정한 부팅 전 소프트웨어 적재 횟수 | Figure 320 |
| `SF.PLM_Enable` | bool | Set Features가 지정한 Predictable Latency Enable 비트 | Figure 312 |
| `SF.PLM_EnableEvent` | 0..65535 | Set Features가 지정한 Enable Event 필드 (사건마다 한 비트) | Figure 313 |
| `SF.PLM_Window` | PlmWindow | Set Features가 지정한 Window Select | Figure 315 |
| `SF.PS` | 0..31 | Set Features가 요청한 전력 상태 번호 | Figure 278 |
| `SF.PS_MaxPower` | 0..6553500 | 요청한 전력 상태의 최대 전력 (0.0001W 단위) | Figure 252 |
| `SF.PS_NonOp` | bool | 요청한 전력 상태가 비동작 상태임 (NOPS 비트) | Figure 252 |
| `SF.PTPL` | bool | Set Features가 지정한 전원 차단 후 예약 유지 비트 | Figure 324 |
| `SF.REGPRE` | bool | Set Features가 지정한 등록 선점 통지 가리기 비트 | Figure 323 |
| `SF.RESPRE` | bool | Set Features가 지정한 예약 선점 통지 가리기 비트 | Figure 323 |
| `SF.RESREL` | bool | Set Features가 지정한 예약 해제 통지 가리기 비트 | Figure 323 |
| `SF.RangeA_Index` | 0..63 | 자료 구조에서 임의로 고른 항목 A의 번호 |  |
| `SF.RangeA_NLB` | 0..18446744073709551615 blocks | 항목 A의 논리 블록 수 (0부터 세는 값) | Figure 282 |
| `SF.RangeA_SLBA` | 0..18446744073709551615 blocks | 항목 A의 시작 LBA | Figure 282 |
| `SF.RangeB_Index` | 0..63 | 자료 구조에서 임의로 고른 항목 B의 번호 |  |
| `SF.RangeB_NLB` | 0..18446744073709551615 blocks | 항목 B의 논리 블록 수 (0부터 세는 값) | Figure 282 |
| `SF.RangeB_SLBA` | 0..18446744073709551615 blocks | 항목 B의 시작 LBA | Figure 282 |
| `SF.THR` | 0..255 | Set Features가 지정한 병합 항목 수 (0부터 세는 값) | Figure 288 |
| `SF.THSEL` | TempKind | 명령이 고른 임계값의 종류 | Figure 283 |
| `SF.TIME` | 0..255 | Set Features가 지정한 병합 시간 (100us 단위) | Figure 288 |
| `SF.TLER` | 0..65535 | Set Features가 지정한 제한 재시도 시간 (100ms 단위. 0은 제한 없음) | Figure 284 |
| `SF.TMPSEL` | 0..15 | 명령이 고른 온도 (0은 Composite Temperature, 1~8은 센서, 15는 구현된 모든 센서) | Figure 283 |
| `SF.TMPTH` | 0..65535 kelvin | Set Features가 지정한 온도 임계값 | Figure 283 |
| `SF.TMT1` | 0..65535 kelvin | Set Features가 지정한 Thermal Management Temperature 1. 0이면 이 부분을 끔 | Figure 307 |
| `SF.TMT2` | 0..65535 kelvin | Set Features가 지정한 Thermal Management Temperature 2. 0이면 이 부분을 끔 | Figure 307 |
| `SF.Timestamp` | 0..281474976710655 ms | Set Features가 지정한 시각 (1970-01-01 UTC 이후의 시간) | Figure 304 |
| `SF.Value` | 0..4294967295 | Set Features가 지정한 속성 값 (모든 속성을 합친 하나의 값) |  |
| `SF.WCE` | bool | Set Features가 지정한 휘발성 쓰기 캐시 사용 비트 | Figure 285 |
| `SRIOV.NumVFs` | 0..65535 | SR-IOV Capability의 NumVFs 값 |  |
| `SRIOV.VfEnable` | bool | SR-IOV Capability의 VF Enable 비트 |  |
| `Sgl.Addr` | 0..18446744073709551615 bytes | 살펴보는 서술자의 Address 필드 | Figure 116 |
| `Sgl.BucketLen` | 0..1099511627775 bytes | 데이터 SGL에 있는 모든 Bit Bucket 서술자 길이의 합 |  |
| `Sgl.DataLen` | 0..1099511627775 bytes | 데이터 SGL에 있는 모든 Data Block 서술자 길이의 합 |  |
| `Sgl.For` | SglFor | 살펴보는 서술자가 속한 SGL이 나타내는 버퍼 |  |
| `Sgl.InLastSeg` | bool | 살펴보는 서술자가 Last Segment 서술자가 가리키는 마지막 세그먼트에 있음 |  |
| `Sgl.IsLast` | bool | 살펴보는 서술자가 그 세그먼트의 마지막 서술자임 |  |
| `Sgl.Len` | 0..4294967295 bytes | 살펴보는 서술자의 Length 필드 | Figure 116 |
| `Sgl.MetaBucketLen` | 0..1099511627775 bytes | 메타데이터 SGL에 있는 모든 Bit Bucket 서술자 길이의 합 |  |
| `Sgl.MetaDataLen` | 0..1099511627775 bytes | 메타데이터 SGL에 있는 모든 Data Block 서술자 길이의 합 |  |
| `Sgl.SubType` | SglSub | 살펴보는 서술자의 하위 종류 | Figure 115 |
| `Sgl.Type` | SglType | 명령의 SGL에 있는 임의의 서술자 하나의 종류 | Figure 114 |
| `Sh.At` | 0..1099511627775 bytes | 호스트가 살펴보는 큐의 Shadow Doorbell 항목을 쓰는 위치 (Shadow Doorbell 버퍼 시작에서의 오프셋) | Figure 164 |
| `Sh.Submits` | bool | 호스트가 이 단계에서 살펴보는 제출 큐에 명령을 넣어 제출함. 이 단계의 레지스터 접근은 이 제출을 위한 것임 |  |
| `Sh.Value` | 0..65535 | 살펴보는 큐의 Shadow Doorbell 항목에 든 값. 늘 큐의 항목 수보다 작음 | Figure 165 |
| `WCMBMSC.CBA` | 0..18446744073709551615 bytes | 호스트가 CMBMSC에 쓰는 시작 주소 |  |
| `WCMBMSC.CMSE` | bool | 호스트가 CMBMSC에 쓰는 CMSE 값 |  |
| `WCMBMSC.CRE` | bool | 호스트가 CMBMSC에 쓰는 CRE 값 |  |
| `WCt.At` | 0..2046 | 컨트롤러 목록에서 살펴보는 컨트롤러가 놓인 항목의 번호 (0부터 셈) | Figure 138 |
| `WCt.Listed` | bool | Namespace Attachment 명령의 컨트롤러 목록에 살펴보는 컨트롤러가 들어 있음. NVM 서브시스템의 컨트롤러 가운데 임의의 하나를 살펴봄 | Figure 138 |
| `WPMRMSC.CBA` | 0..18446744073709551615 bytes | 이번 쓰기를 반영한 PMR 시작 주소 |  |
| `WPMRMSC.CMSE` | bool | 호스트가 PMRMSCL에 쓰는 CMSE 값 |  |
| `cmd.ACT` | VirtAct | Virtualization Management가 요청하는 동작 | Figure 327 |
| `cmd.AD` | bool | Dataset Management의 Attribute - Deallocate 비트 | Figure 369 |
| `cmd.ATYPE` | Atype | Get LBA Status가 요청한 동작 | Figure 347 |
| `cmd.AUSE` | bool | Sanitize 명령의 Allow Unrestricted Sanitize Exit 비트. 1이면 비제한 완료 모드 | Figure 334 |
| `cmd.AfterSet` | bool | 이 명령이 살펴보는 기능의 마지막 Set Features가 성공한 뒤에 제출됨 |  |
| `cmd.AlFitsList` | bool | Security Receive의 Allocation Length가 지원하는 보안 프로토콜의 목록 전체를 담을 수 있음 | Figure 339 |
| `cmd.AsksVs` | bool | UUID 선택을 지원하는 명령으로 공급사 고유 정보를 다루려 함 |  |
| `cmd.AttachSel` | AttachSel | Namespace Attachment의 동작 (CDW10.SEL) | Figure 264 |
| `cmd.BPID` | 0..1 | Firmware Commit이 지정한 부트 파티션 번호 | Figure 178 |
| `cmd.BlocksToNabsn` | 1..65536 blocks | 명령의 시작 블록부터 정상 동작의 다음 원자 경계(NABO + y × NABSN 크기)까지 남은 논리 블록의 수. NABSN이 0이면 의미가 없음 | 6.4.3 |
| `cmd.BlocksToNabspf` | 1..65536 blocks | 명령의 시작 블록부터 전원 차단 때의 다음 원자 경계(NABO + y × NABSPF 크기)까지 남은 논리 블록의 수. NABSPF가 0이면 의미가 없음 | 6.4.3 |
| `cmd.BlocksToNoiob` | 0..65535 blocks | 명령의 SLBA부터 다음 최적 I/O 경계까지 남은 논리 블록 수. SLBA가 경계 위이면 NOIOB와 같음 |  |
| `cmd.BufBytes` | 0..4294967295 bytes | 명령의 데이터 버퍼 크기 |  |
| `cmd.BufContig` | bool | 명령의 데이터 버퍼가 물리적으로 연속임 |  |
| `cmd.CA` | 0..7 | Firmware Commit의 동작 (Commit Action) | Figure 178 |
| `cmd.CDW10` | 0..4294967295 | 명령의 Command Dword 10 전체 값 | Figure 106 |
| `cmd.CID` | 0..65535 | 명령 식별자 (CDW0.CID) | Figure 105 |
| `cmd.CNS` | Cns | Identify가 요청하는 자료 구조 |  |
| `cmd.CNTID` | 0..65535 | Identify가 지정하는 컨트롤러 번호 (CDW10의 CNTID) | Figure 245 |
| `cmd.CPTPL` | Cptpl | Reservation Register가 요청한 전원 차단 후 유지 상태의 변경 | Figure 386 |
| `cmd.CQID` | 0..65535 | 생성하는 제출 큐가 사용할 완료 큐 번호 (CDW11.CQID) | Figure 157 |
| `cmd.CRKEY` | 0..18446744073709551615 | 예약 명령이 담은 현재 예약 키 | Figure 387 |
| `cmd.CntlidIsOwnSc` | bool | Virtualization Management의 CNTLID가 명령을 받은 주 컨트롤러에 속한 부 컨트롤러의 번호임 | Figure 327 |
| `cmd.CntlidIsSelf` | bool | Virtualization Management의 CNTLID가 명령을 받은 주 컨트롤러 자신의 번호임 | Figure 327 |
| `cmd.CreateTelemetry` | bool | Telemetry Host-Initiated 로그 요청의 Create Telemetry Host-Initiated Data 비트 | Figure 205 |
| `cmd.DEAC` | bool | Write Zeroes의 Deallocate 비트 | Figure 415 |
| `cmd.DOPER` | 0..255 | Directive Send와 Receive의 동작 번호 | 9 |
| `cmd.DSPEC` | 0..65535 | 명령의 Directive Specific 필드. Streams에서는 스트림 식별자 | Figure 511 |
| `cmd.DTYPE` | DirType | Directive Send와 Directive Receive와 쓰기 명령이 지정한 지시어의 종류 | 9 |
| `cmd.DataPlace` | DataPlace | 명령의 데이터와 메타데이터가 놓인 위치 |  |
| `cmd.DataRsvd` | 0..4294967295 | 명령이 가리키는 메모리에 호스트가 둔 규격의 자료 구조(전송할 자료 구조와 SGL 서술자와 서술자 목록)에서 예약된 비트와 필드에 넣은 값 |  |
| `cmd.EDS` | bool | Reservation Report의 Extended Data Structure 비트. 1이면 128비트 식별자를 담는 확장 자료 구조를 요청함 | Figure 393 |
| `cmd.ENDIR` | bool | Enable Directive 동작의 Enable Directive 비트. 1이면 켜고 0이면 끔 | Figure 514 |
| `cmd.EnDtype` | DirType | Enable Directive 동작이 켜거나 끌 대상 지시어 종류 (Command Dword 12의 DTYPE) | Figure 514 |
| `cmd.FID` | Fid | Set Features와 Get Features가 대상으로 하는 기능 |  |
| `cmd.FS` | 0..7 | Firmware Commit이 지정한 슬롯. 0이면 컨트롤러가 고른다 | Figure 178 |
| `cmd.FUA` | bool | Force Unit Access 비트 |  |
| `cmd.FUSE` | Fuse | 결합 명령에서의 위치 |  |
| `cmd.FmtPI` | FmtPi | Format NVM이 요청한 보호 정보 유형 | Figure 332 |
| `cmd.ForSC` | bool | Virtualization Management의 CNTLID가 살펴보는 부 컨트롤러를 가리킴 | Figure 327 |
| `cmd.FwLenRem` | 0..1048575 dwords | 이미지 조각의 길이를 FWUG가 정한 단위로 나눈 나머지 |  |
| `cmd.FwOfstRem` | 0..1048575 dwords | 이미지 조각의 시작 오프셋(OFST)을 FWUG가 정한 단위로 나눈 나머지 |  |
| `cmd.HitsDealloc` | bool | 명령을 처리하기 직전에 명령의 범위에 할당 해제되었거나 쓴 적이 없는 블록이 하나 이상 있음 |  |
| `cmd.IDR` | bool | Dataset Management의 Integral Dataset for Read 비트 | Figure 369 |
| `cmd.IDW` | bool | Dataset Management의 Integral Dataset for Write 비트 | Figure 369 |
| `cmd.IEKEY` | bool | 예약 명령의 Ignore Existing Key 비트 | Figure 386 |
| `cmd.IV` | 0..65535 | 생성하는 완료 큐가 사용할 인터럽트 벡터 (CDW11.IV) | Figure 153 |
| `cmd.InitRefTag` | 0..4294967295 blocks | 명령의 첫 블록 참조 태그. 쓰기 계열은 ILBRT, 읽기 계열은 EILBRT | Figure 380 |
| `cmd.LBAF` | 0..15 | Format NVM이 고른 LBA 형식 번호 | Figure 332 |
| `cmd.LBAT` | 0..65535 | 쓰기 계열 명령의 Logical Block Application Tag 필드 | Figure 417 |
| `cmd.LID` | Lid | Get Log Page가 요청하는 로그 |  |
| `cmd.LPO` | 0..18446744073709551615 bytes | 로그 페이지에서 읽기 시작할 바이트 위치 (LPOU와 LPOL을 이은 값) | Figure 192 |
| `cmd.LR` | bool | Limited Retry 비트. 1이면 오류 복구에 시간 한도를 둘 것을 요청함 | Figure 376 |
| `cmd.LSI` | 0..65535 | 로그가 요구하는 식별자 (Log Specific Identifier) | Figure 191 |
| `cmd.Len_RemNPWG` | 0..65535 blocks | 명령의 논리 블록 수(NLB+1)를 권장 쓰기 크기 단위(NPWG+1)로 나눈 나머지 |  |
| `cmd.Len_RemSWS` | 0..65535 blocks | 명령의 논리 블록 수(NLB+1)를 Stream Write Size로 나눈 나머지 |  |
| `cmd.ListBad` | bool | Namespace Attachment 명령의 컨트롤러 목록이 Figure 138의 형식에 맞지 않음. 번호의 수가 2,047을 넘거나 번호가 커지는 차례로 놓이지 않은 경우이다 | Figure 138 |
| `cmd.ListHasAdmin` | bool | Namespace Attachment 명령의 컨트롤러 목록에 Administrative 컨트롤러가 들어 있음 | Figure 265 |
| `cmd.ListPlace` | ListPlace | 명령의 PRP List와 SGL이 놓인 위치 |  |
| `cmd.MNDW` | 0..4294967295 dwords | Get LBA Status가 돌려줄 최대 dword 수 (0부터 세는 값) | Figure 346 |
| `cmd.MPTR` | 0..18446744073709551615 bytes | 명령의 메타데이터 포인터 필드 (MPTR) | Figure 106 |
| `cmd.MSET` | bool | Format NVM의 Metadata Settings 비트. 1이면 메타데이터를 데이터에 이어 붙여 전송함 | Figure 332 |
| `cmd.MetaExtents` | 0..65535 | 별도 메타데이터 버퍼를 이루는 물리적으로 연속인 구간의 수. 전송할 메타데이터가 없으면 0 | Figure 106 |
| `cmd.MetaSegDescs` | 0..65535 | MPTR이 가리키는 SGL 세그먼트에 들어 있는 서술자의 수 | Figure 106 |
| `cmd.MetaXferLen` | 0..4294967295 bytes | 명령이 MPTR이 가리키는 별도 버퍼로 전송하도록 요구한 메타데이터의 크기 |  |
| `cmd.MiAllowedInSan` | bool | 이 NVMe-MI 명령이 Sanitize 중에 허용된다고 NVMe-MI 규격에 적혀 있음 | Figure 486 |
| `cmd.NDAS` | bool | Sanitize 명령의 No-Deallocate After Sanitize 비트 | Figure 334 |
| `cmd.NLB` | 0..65535 blocks | 논리 블록 수 (0부터 세는 값) |  |
| `cmd.NR` | 0..65535 | Virtualization Management가 요청하는 자원의 수 | Figure 328 |
| `cmd.NRKEY` | 0..18446744073709551615 | Reservation Register가 담은 새 예약 키 | Figure 387 |
| `cmd.NSID` | 0..4294967295 | 명령의 네임스페이스 식별자 (NSID) | Figure 105 |
| `cmd.NSR` | 0..65535 | Allocate Resources가 요청한 스트림 자원의 수 | Figure 521 |
| `cmd.NSSF` | 0..255 | Security Send와 Receive의 NVMe Security Specific Field. RPMB에서는 대상 번호 | Figure 338 |
| `cmd.NUMD` | 0..4294967295 dwords | 명령이 전송하는 dword 수 (0부터 세는 값) | Figure 181 |
| `cmd.NVMSETID` | 0..65535 | 명령이 지정하는 NVM Set 번호 | Figure 246 |
| `cmd.NsOp` | NsOp | Namespace Management의 동작 (CDW10.SEL) | Figure 268 |
| `cmd.NsidKind` | NsidKind | 명령의 NSID가 가리키는 대상의 분류 | 6.1 |
| `cmd.OFST` | 0..4294967295 dwords | Firmware Image Download가 보내는 조각의 이미지 안 시작 위치 | Figure 182 |
| `cmd.OPC` | 0..255 | 명령의 opcode (CDW0.OPC) | Figure 105 |
| `cmd.ObsCrc` | 0..65535 | 그 임의의 블록에 전송하는 데이터와 메타데이터 가운데 보호 정보 앞에 놓인 바이트로 계산한 CRC-16 값 | 8.3.1.1 |
| `cmd.ObsGuard` | 0..65535 | 호스트가 직접 전송하는 보호 정보 가운데 그 임의의 블록에 든 Guard 값 | Figure 455 |
| `cmd.ObsSentApp` | 0..65535 | 호스트가 직접 전송하는 보호 정보 가운데 그 임의의 블록에 든 Application Tag 값 | Figure 455 |
| `cmd.ObsSentAppDiff` | 0..16 | 그 임의의 블록에 전송하는 Application Tag와 명령의 태그(LBAT 또는 ELBAT)가 마스크의 비트가 1인 자리에서 서로 다른 비트의 수 | 8.3.2 |
| `cmd.ObsSentRef` | 0..4294967295 blocks | 호스트가 직접 전송하는 보호 정보 가운데 그 임의의 블록에 든 Reference Tag 값 | Figure 455 |
| `cmd.ObsStoredAppDiff` | 0..16 | 그 임의의 블록에 저장되어 있던 Application Tag와 명령의 ELBAT가 ELBATM의 비트가 1인 자리에서 서로 다른 비트의 수 | 8.3.2 |
| `cmd.OtherRsvdCode` | bool | `cmd.FUSE`와 `cmd.PSDT`가 아닌 정의된 필드에 예약된 값이 들어 있음 |  |
| `cmd.PIL` | bool | Format NVM의 Protection Information Location 비트. 1이면 메타데이터의 처음 8바이트이고 0이면 마지막 8바이트 | Figure 332 |
| `cmd.PRACT` | bool | 보호 정보 동작 비트 |  |
| `cmd.PRCHK_App` | bool | Application Tag 검사 요청 비트 |  |
| `cmd.PRCHK_Guard` | bool | Guard 검사 요청 비트 |  |
| `cmd.PRCHK_Ref` | bool | Reference Tag 검사 요청 비트 |  |
| `cmd.PRKEY` | 0..18446744073709551615 | 선점할 등록자의 예약 키 | Figure 383 |
| `cmd.PRP1` | 0..18446744073709551615 bytes | 명령의 첫 PRP 항목 (PRP1) | Figure 106 |
| `cmd.PRP2` | 0..18446744073709551615 bytes | 명령의 둘째 PRP 항목이나 PRP List 포인터 (PRP2) | Figure 106 |
| `cmd.PSDT` | Psdt | 명령의 데이터 전송 방식 필드 (CDW0.PSDT) | Figure 105 |
| `cmd.PelAct` | PelAct | Persistent Event Log 요청의 Action 필드 | Figure 214 |
| `cmd.QID` | 0..65535 | 큐 생성과 삭제 명령이 지정한 큐 번호 (CDW10.QID) | Figure 152 |
| `cmd.QSIZE` | 0..65535 | 생성하는 큐의 항목 수 (0부터 세는 값. CDW10.QSIZE) | Figure 152 |
| `cmd.RACQA` | Racqa | Reservation Acquire가 요청한 동작 | Figure 382 |
| `cmd.RAE` | bool | Get Log Page의 Retain Asynchronous Event 비트. 0이면 이벤트를 지움 | Figure 191 |
| `cmd.RGO` | bool | ANA 로그 요청의 Return Groups Only 비트 | Figure 211 |
| `cmd.RL` | 0..65535 blocks | Get LBA Status가 다룰 연속된 LBA의 수. 0이면 네임스페이스의 마지막 LBA까지 | Figure 347 |
| `cmd.RREGA` | Rrega | Reservation Register가 요청한 동작 | Figure 386 |
| `cmd.RRELA` | Rrela | Reservation Release가 요청한 동작 | Figure 389 |
| `cmd.RT` | VirtRt | Virtualization Management가 바꾸려는 자원의 종류 | Figure 327 |
| `cmd.RTYPE` | ResvType | 예약 명령이 지정한 예약의 종류. None은 0h와 7h~FFh의 예약된 값을 뜻함 | Figure 384 |
| `cmd.RangeHasLba` | bool | Dataset Management 명령의 범위 가운데 관찰 대상 LBA(`Lba.Addr`)를 포함하는 것이 있음 |  |
| `cmd.RangeSR` | bool | 임의로 고른 범위의 Sequential Read Range 속성 | Figure 371 |
| `cmd.RangeSW` | bool | 임의로 고른 범위의 Sequential Write Range 속성 | Figure 371 |
| `cmd.Rsvd` | 0..4294967295 | 제출 큐 항목의 예약된 비트와 필드에 넣은 값 |  |
| `cmd.SANACT` | Sanact | Sanitize 명령이 요청한 동작 | Figure 334 |
| `cmd.SECP` | Secp | Security Send와 Receive가 지정한 보안 프로토콜의 분류 | Figure 338 |
| `cmd.SEL` | GfSelect | Get Features가 요청하는 값의 종류 | Figure 185 |
| `cmd.SES` | Ses | Format NVM이 요청한 보안 삭제의 종류 | Figure 332 |
| `cmd.SLBA` | 0..18446744073709551615 blocks | 시작 논리 블록 주소 |  |
| `cmd.SLBA_RemNPWA` | 0..65535 blocks | 명령의 SLBA를 권장 쓰기 정렬(NPWA+1)로 나눈 나머지 |  |
| `cmd.SPSP` | 0..65535 | Security Receive와 Send의 SP Specific 필드 (SPSP1과 SPSP0) | Figure 338 |
| `cmd.SQID` | 0..65535 | 명령이 제출된 제출 큐 번호. 0은 Admin 제출 큐 | 3.1.8 |
| `cmd.STC` | 0..15 | Device Self-test의 동작 (1h 짧은 시험. 2h 긴 시험. Eh 공급사 고유. Fh 중단) | Figure 168 |
| `cmd.SV` | bool | Set Features의 Save 비트 |  |
| `cmd.SelLBADS` | 0..255 | Format NVM이 고른 LBA 형식의 논리 블록 데이터 크기 지수 (LBADS). 0이면 현재 구성에서 쓸 수 없는 형식 | Figure 250 |
| `cmd.SqInCmb` | bool | 명령이 CMB 안의 제출 큐에 있음 |  |
| `cmd.UIDX` | 0..127 | 명령의 UUID Index 필드. 0이면 UUID를 지정하지 않음 | Figure 502 |
| `cmd.VuTouchesUserData` | bool | 이 공급사 고유 명령이 사용자 데이터에 영향을 주거나 사용자 데이터를 읽음 | Figure 486 |
| `cmd.WPS` | WpState | Set Features(84h)가 요청하는 쓰기 보호 상태 | Figure 325 |
| `cmd.WritesMedia` | bool | 이 명령이 요청한 동작이 명령에 지정된 네임스페이스의 매체를 바꾸려 함 |  |
| `cmd.Xfer` | Xfer | 명령의 데이터 전송 방향 |  |
| `cmd.XferBytes` | 0..1099511627775 bytes | 명령이 호스트가 접근할 수 있는 메모리에서 읽거나 그 메모리에 쓰게 하는 데이터의 크기. 블록에 이어 붙인 메타데이터를 포함하고 Bit Bucket으로 버리는 양은 뺀다 |  |
| `cmd.XferLen` | 0..4294967295 bytes | 명령이 전송하도록 요구한 데이터의 크기 (별도 메타데이터는 제외) |  |
| `cmd.op` | Op | 이 단계에서 처리되는 명령의 종류 (행동) | 5 / 6 |

## 소유자: ctrl

| 이름 | 형 | 설명 | 출처 | 언급이 없을 때 |
|---|---|---|---|---|
| `AE.Blocking` | AeEvent | 살펴보는 유형에서 이미 보고했고 호스트가 아직 지우지 않은 이벤트. None이 아니면 그 유형은 가려진 상태임 |  | 이전 값 유지 |
| `AE.Raised` | AeEvent | 이 단계에서 새로 발생한 이벤트. 보고(`AE.Reports`)되기 전의 발생을 뜻함 |  | 구현 재량: 매체와 내부 상태에 따라 이벤트가 생기는 시점은 구현이 정한다 |
| `AE.Reports` | AeEvent | 이 단계에서 AER을 완료하여 보고하는 이벤트 (B) |  | 구현 재량: 여러 이벤트가 겹쳤을 때의 보고 순서와 시점은 구현이 정한다 |
| `AE.WatchRetained` | bool | 보고할 요청이 없어 살펴보는 이벤트의 정보를 간직해 둠 |  | 이전 값 유지 |
| `AER.CqesPosted` | 0..256 | 컨트롤러가 이 단계에서 이전부터 남아 있던 Asynchronous Event Request에 대해 게시한 완료 큐 항목의 수. 상태 코드와 관계없이 셈 |  | 구현 재량: 이벤트가 생기는 시점과 Abort의 대상에 따라 정해진다 |
| `AER.Outstanding` | 0..256 | 완료되지 않은 Asynchronous Event Request의 수. AERL이 0부터 세므로 최대 256이다 |  | 이전 값 유지 |
| `Abort.TargetAborted` | bool | 이 Abort 명령이 지정한 대상 명령을 컨트롤러가 중단함 |  | 구현 재량: 최선을 다하는 명령이므로 대상을 중단할지는 구현과 대상의 진행 상태가 정한다 |
| `Abort.TargetCqe` | Status | 이 단계까지 대상 명령의 완료 큐 항목에 게시한 상태. 게시하지 않았으면 None |  | 구현 재량: 대상 명령이 언제 어떻게 끝나는지는 구현이 정한다 |
| `Addr.Target` | MemTarget | 컨트롤러가 그 주소로 접근하는 메모리 |  | `Addr.Target == 'Other'` |
| `AnaPair.IdA` | 1..4294967295 | ANA 그룹 A의 번호 |  | 구현 재량: 번호의 값 자체는 구현이 정한다 |
| `AnaPair.IdB` | 1..4294967295 | ANA 그룹 B의 번호 |  | 구현 재량: 번호의 값 자체는 구현이 정한다 |
| `Arb.OtherPicks` | 0..65535 | 처리할 명령이 계속 남아 있는 임의의 제출 큐가 두 번 이어서 선택되는 사이에 임의의 다른 제출 큐 하나가 선택된 횟수. 두 큐에는 Admin 제출 큐도 포함한다 |  | 구현 재량: 라운드 로빈이 아닌 중재 방식에서는 가중치와 우선순위가 이 횟수를 정한다 |
| `Arb.Pick` | ArbPick | 이 단계에서 명령 처리를 새로 시작하는 제출 큐의 등급 |  | 구현 재량: 처리를 언제 시작할지와 같은 등급 안의 선택은 구현과 가중치가 정한다 |
| `Arb.Started` | 0..65535 | 중재로 고른 제출 큐에서 다음 중재 전까지 처리를 시작한 명령의 수. 결합 명령 한 쌍은 하나로 센다 |  | 구현 재량: 한도 안에서 몇 개를 시작할지는 구현이 정한다 |
| `Arb.Used` | Arb | 컨트롤러가 실제로 쓰는 중재 방식 |  | 구현 재량: 지원하지 않는 값을 고르면 동작이 정의되지 않는다 |
| `BIST.Read` | 0..255 | BIST 레지스터를 읽을 때 돌려주는 값 | Figure 19 | 없음 (항상 결정됨을 증명) |
| `BLK.Data` | 0..18446744073709551615 | 살펴보는 논리 블록을 읽으면 돌려줄 데이터를 대표하는 값 |  | 구현 재량: 성공한 쓰기와 할당 해제 뒤의 값은 6장이 정한다 |
| `BP.CommitTarget` | 0..1 | 이 Firmware Commit이 바꾸거나 활성으로 표시한 부트 파티션 번호 |  | 구현 재량: 부트 파티션을 다루지 않는 단계에서는 의미가 없다 |
| `BP.Replaced` | bool | 이 단계에서 `BP.CommitTarget`이 가리키는 부트 파티션의 내용을 마지막 리셋 또는 Firmware Commit 완료 이후에 내려받은 이미지로 모두 바꿈 | Figure 178 | 구현 재량: 부트 파티션을 바꾸지 않는 단계에서는 의미가 없다 |
| `BP.Transfers` | bool | 컨트롤러가 이 단계에서 부트 파티션 데이터를 호스트 메모리로 보냄 |  | 구현 재량: 정상 읽기에서 전송 시점은 구현이 정한다 |
| `BPINFO.ABPID` | 0..1 | 활성 부트 파티션의 번호 | Figure 86 | 이전 값 유지 |
| `BPINFO.BRS` | Brs | 부트 파티션 읽기 상태 | Figure 86 | 이전 값 유지 |
| `BPINFO.Read` | RegView | BPINFO를 읽을 때 보이는 내용 | Figure 86 | `BPINFO.Read == 'Value'` |
| `BPMBL.Read` | RegView | BPMBL을 읽을 때 보이는 내용 | Figure 88 | `BPMBL.Read == 'Value'` |
| `BPRSEL.Read` | RegView | BPRSEL을 읽을 때 보이는 내용 | Figure 87 | `BPRSEL.Read == 'Value'` |
| `Blk.DataNew` | bool | 쓰기 대상인 임의의 논리 블록을 지금 읽으면 그 쓰기의 새 데이터가 나옴 |  | 구현 재량: 쓰기를 언제 반영할지는 구현이 정한다 |
| `Blk.MetaNew` | bool | 같은 논리 블록의 메타데이터를 지금 읽으면 그 쓰기의 새 메타데이터가 나옴 |  | 구현 재량: 쓰기를 언제 반영할지는 구현이 정한다 |
| `CC.IOCQES_Read` | 0..15 | CC를 읽을 때 보이는 IOCQES 값 |  | 없음 (항상 결정됨을 증명) |
| `CC.IOSQES_Read` | 0..15 | CC를 읽을 때 보이는 IOSQES 값 |  | 없음 (항상 결정됨을 증명) |
| `CMB.SpaceOn` | bool | CMB의 컨트롤러 메모리 공간이 활성화됨 |  | 없음 (항상 결정됨을 증명) |
| `CMBLOC.Read` | RegView | CMBLOC을 읽을 때 보이는 내용 | Figure 84 | `CMBLOC.Read == 'Value'` |
| `CMBMSC.CBA` | 0..18446744073709551615 bytes | CMB 컨트롤러 주소 범위의 시작 주소 | Figure 89 | 이전 값 유지 |
| `CMBMSC.CMSE` | bool | CMB 컨트롤러 메모리 공간 활성화 비트의 현재 값 | Figure 89 | 이전 값 유지 |
| `CMBMSC.CRE` | bool | CMB 기능 레지스터 활성화 비트의 현재 값 | Figure 89 | 이전 값 유지 |
| `CMBSTS.CBAI` | bool | CMB 시작 주소가 유효하지 않음을 알리는 비트 | Figure 90 | 없음 (항상 결정됨을 증명) |
| `CMBSZ.Read` | RegView | CMBSZ를 읽을 때 보이는 내용 | Figure 85 | `CMBSZ.Read == 'Value'` |
| `CQ.Head` | 0..65535 | Doorbell 대상 완료 큐의 Head 포인터 | Figure 99 | 이전 값 유지 |
| `CQ.Posts` | bool | 컨트롤러가 이 단계에서 완료 큐에 항목 하나를 게시함 |  | 구현 재량: 상태가 정해진 완료를 언제 게시할지는 구현이 정한다 |
| `CQ.Tail` | 0..65535 | 컨트롤러가 내부에서 관리하는 완료 큐의 Tail 포인터 |  | 이전 값 유지 |
| `CSTS.RDY` | bool | 컨트롤러 준비 비트 | Figure 79 | 이전 값 유지 |
| `CSTS.SHST` | Shst | 셧다운 처리 상태 | Figure 79 | 이전 값 유지 |
| `Create.BlockedBy` | CreateBlock | 컨트롤러가 이 생성 명령을 중단한 이유 |  | 구현 재량: 다른 이유로 중단하는 조건은 5.20절이 정한다 |
| `Ctrl.AdminHeldByIoq` | 0..4294967295 us | 이 단계까지 Admin 명령 하나의 처리를 I/O 큐의 상태를 이유로 늦춘 시간. 다른 이유로 걸린 시간은 넣지 않는다 |  | 구현 재량: 상한을 권고로만 정하므로 값은 구현이 정한다 |
| `Ctrl.AttachedCount` | 0..4294967294 | 이 단계가 끝났을 때 이 컨트롤러에 연결되어 있는 네임스페이스의 수 |  | 구현 재량: Administrative 컨트롤러가 아니면 5.19절의 명령과 구현의 초기 구성이 정한다 |
| `Ctrl.DataAt` | 0..18446744073709551615 bytes | 컨트롤러가 PRP1이 가리키는 데이터의 시작으로 사용하는 주소 |  | 구현 재량: PRP로 데이터를 전송하지 않는 명령에서는 의미가 없다 |
| `Ctrl.Fetches` | bool | 컨트롤러가 이 단계에서 제출 큐의 명령을 가져와 처리함 |  | 구현 재량: 준비된 명령을 언제 처리할지는 중재와 구현이 정한다 |
| `Ctrl.MediaCause` | bool | 컨트롤러가 명령을 실패로 끝내며 알리기로 고른 이유가 매체 오류나 데이터 무결성 오류임 |  | 구현 재량: 실패 이유가 여럿이면 어느 것을 알릴지는 구현이 정한다 |
| `Ctrl.MetaAt` | 0..18446744073709551615 bytes | 컨트롤러가 MPTR이 가리키는 메타데이터 버퍼나 SGL 세그먼트의 시작으로 사용하는 주소 |  | 구현 재량: 별도 메타데이터가 없는 명령에서는 의미가 없다 |
| `Ctrl.NqnSame` | bool | 컨트롤러가 두 이름이 같다고 판정함 |  | 구현 재량: 비교하지 않는 단계에서는 의미가 없다 |
| `Ctrl.RunsOldCmd` | bool | 컨트롤러가 이 단계의 리셋 전에 받은 명령을 계속 처리함 |  | 구현 재량: 리셋이 없는 단계에서는 의미가 없다 |
| `Ctrl.SetsCfs` | bool | 컨트롤러가 이 단계에서 CSTS.CFS를 1로 함 | Figure 79 | 구현 재량: 그 밖의 치명 오류를 언제 알릴지는 구현이 정한다 |
| `Ctrl.SglAt` | 0..18446744073709551615 bytes | 컨트롤러가 살펴보는 Data Block 서술자의 주소로 사용하는 값 |  | 구현 재량: Data Block이 아닌 서술자에서는 의미가 없다 |
| `Ctrl.SglBytes` | 0..4294967295 bytes | 컨트롤러가 살펴보는 Data Block 서술자의 길이로 사용하는 값 |  | 구현 재량: Data Block이 아닌 서술자에서는 의미가 없다 |
| `Ctrl.SglSkip` | 0..4294967295 bytes | 컨트롤러가 살펴보는 서술자 때문에 호스트로 보내지 않고 버린 원본 데이터의 크기 |  | 구현 재량: Bit Bucket이 아닌 서술자에서는 의미가 없다 |
| `Ctrl.StartsOp` | Op | 컨트롤러가 이 단계에서 처리를 시작하는 명령의 종류 |  | 구현 재량: 기다리는 명령 가운데 무엇을 먼저 처리할지는 중재와 구현이 정한다 |
| `DCB.Bp0Lock` | bool | 부트 파티션 0이 잠겨 있음 | Figure 467 | 이전 값 유지 |
| `DCB.Bp1Lock` | bool | 부트 파티션 1이 잠겨 있음 | Figure 467 | 이전 값 유지 |
| `DCB.BpProtect` | bool | 장치 구성 블록에 저장된 Boot Partition Protection Enable 비트 | Figure 467 | 이전 값 유지 |
| `DCB.Counter` | 0..4294967295 | 장치 구성 블록의 쓰기 카운터. RPMB 대상 0의 쓰기 카운터와 별개임 | 8.10.3 | 이전 값 유지 |
| `DCB.WpacPermanent` | bool | Namespace Write Protection Authentication Control의 비트 1 (영구 보호 상태로의 전환 허용) | Figure 467 | 이전 값 유지 |
| `DCB.WpacUntilPc` | bool | Namespace Write Protection Authentication Control의 비트 0 (다음 전원 주기까지 보호하는 상태로의 전환 허용) | Figure 467 | 이전 값 유지 |
| `DIR.PeerOn` | bool | 이 단계가 끝났을 때 NVM 서브시스템에서 임의로 고른 다른 컨트롤러에서 대상 네임스페이스에 Streams 지시어가 켜져 있음 |  | 구현 재량: 다른 컨트롤러가 언제 리셋되거나 지시어를 바꾸는지는 이 컨트롤러가 정하지 않는다 |
| `DIR.RetIdEnabled` | bool | Return Parameters 자료 구조의 Directives Enabled에서 Identify 비트 | Figure 513 | 구현 재량: 이 동작을 처리하지 않는 단계에서는 의미가 없다 |
| `DIR.RetIdSupported` | bool | Return Parameters 자료 구조의 Directives Supported에서 Identify 비트 | Figure 513 | 구현 재량: 이 동작을 처리하지 않는 단계에서는 의미가 없다 |
| `DIR.RetStrEnabled` | bool | Return Parameters 자료 구조의 Directives Enabled에서 Streams 비트 | Figure 513 | 구현 재량: 이 동작을 처리하지 않는 단계에서는 의미가 없다 |
| `DIR.RetStrSupported` | bool | Return Parameters 자료 구조의 Directives Supported에서 Streams 비트 | Figure 513 | 구현 재량: 이 동작을 처리하지 않는 단계에서는 의미가 없다 |
| `DIR.StreamsOn` | bool | 이 컨트롤러에서 대상 네임스페이스에 Streams 지시어가 켜져 있음 | 9.2.2.1 | 이전 값 유지 |
| `DbBuf.On` | bool | Shadow Doorbell과 EventIdx 버퍼가 설정되어 있음 | 5.7 | 이전 값 유지 |
| `DirRcv.XferBytes` | 0..1099511627775 bytes | Directive Receive에서 컨트롤러가 호스트로 전송한 데이터의 크기 |  | 구현 재량: 명령이 성공한 단계에서만 의미가 있다 |
| `Dsc.CoversUnc` | bool | 살펴보는 서술자의 범위가 Write Uncorrectable로 기록된 LBA를 나타냄 |  | 구현 재량: 매체 상태에 따라 달라진다 |
| `Dsc.DSLBA` | 0..18446744073709551615 blocks | 살펴보는 서술자의 시작 LBA | Figure 349 | 구현 재량: 서술자를 돌려주지 않으면 의미가 없다 |
| `Dsc.FoundUre` | bool | 살펴보는 서술자의 범위에 있는 LBA마다 읽기나 검증이나 비교가 Unrecovered Read Error로 끝날 수 있음을 컨트롤러가 알아냄 |  | 구현 재량: 매체 상태에 따라 달라진다 |
| `Dsc.MaxRun` | 1..4294967296 blocks | 살펴보는 서술자의 시작 LBA부터 같은 상태로 끊기지 않고 이어지는 보고 대상 LBA의 수. 필드로 나타낼 수 있는 최댓값을 넘으면 그 최댓값 |  | 구현 재량: 매체 상태에 따라 달라진다 |
| `Dsc.NLB` | 0..4294967295 blocks | 살펴보는 서술자의 논리 블록 수 (0부터 세는 값) | Figure 349 | 구현 재량: 서술자를 돌려주지 않으면 의미가 없다 |
| `Dsc.PrevDSLBA` | 0..18446744073709551615 blocks | 살펴보는 서술자 바로 앞 서술자의 시작 LBA |  | 구현 재량: 첫 서술자에는 앞 서술자가 없다 |
| `Dsc.PrevNLB` | 0..4294967295 blocks | 살펴보는 서술자 바로 앞 서술자의 논리 블록 수 (0부터 세는 값) |  | 구현 재량: 첫 서술자에는 앞 서술자가 없다 |
| `Dsc.Status_Unc` | bool | 살펴보는 서술자의 Status 비트 1 | Figure 349 | 구현 재량: 서술자를 돌려주지 않으면 의미가 없다 |
| `Dsc.Status_Ure` | bool | 살펴보는 서술자의 Status 비트 0 | Figure 349 | 구현 재량: 서술자를 돌려주지 않으면 의미가 없다 |
| `Dsm.TunedIdr` | bool | 컨트롤러가 이 명령의 모든 범위를 한 번에 읽는 동작에 맞게 배치를 조정함 |  | 구현 재량: 따르지 않아도 되는 조언이다 |
| `Dsm.TunedIdw` | bool | 컨트롤러가 이 명령의 모든 범위를 한 번에 쓰는 동작에 맞게 배치를 조정함 |  | 구현 재량: 따르지 않아도 되는 조언이다 |
| `Dsm.TunedSr` | bool | 컨트롤러가 그 범위를 순차 읽기에 맞게 조정함 |  | 구현 재량: 따르지 않아도 되는 조언이다 |
| `Dsm.TunedSw` | bool | 컨트롤러가 그 범위를 순차 쓰기에 맞게 조정함 |  | 구현 재량: 따르지 않아도 되는 조언이다 |
| `EG.AddsEntry` | bool | 컨트롤러가 이 단계에서 Endurance Group Event Aggregate 로그에 살펴보는 Endurance Group의 항목을 추가함 | 5.14.1.15 | 구현 재량: 켜 두지 않은 경고에서 항목을 추가하지 않는 규칙은 5.21.1.24절이 정한다 |
| `EROM.Read` | 0..4294967295 | Expansion ROM 레지스터를 읽을 때 돌려주는 값 | Figure 25 | 구현 재량: 레지스터를 구현한 경우의 값은 구현과 시스템 구성이 정한다 |
| `Err.Effort` | RecEffort | 컨트롤러가 이 명령에서 만난 매체 오류에 적용한 복구의 정도 |  | 구현 재량: 오류를 만나지 않은 명령에서는 의미가 없다 |
| `FEAT.APST_APSTE` | bool | 자율 전력 상태 전환이 켜짐 | Figure 292 | 이전 값 유지 |
| `FEAT.Arbitration_AB` | 0..7 | Arbitration Burst의 현재 값 (2의 지수. 7은 제한 없음) | Figure 277 | 이전 값 유지 |
| `FEAT.Arbitration_HPW` | 0..255 | High Priority Weight의 현재 값 (0부터 세는 값) | Figure 277 | 이전 값 유지 |
| `FEAT.Arbitration_LPW` | 0..255 | Low Priority Weight의 현재 값 (0부터 세는 값) | Figure 277 | 이전 값 유지 |
| `FEAT.Arbitration_MPW` | 0..255 | Medium Priority Weight의 현재 값 (0부터 세는 값) | Figure 277 | 이전 값 유지 |
| `FEAT.AsyncEventCfg_AnaChange` | bool | 비대칭 접근 변경 통지가 켜짐 (비트 11) | Figure 291 | 이전 값 유지 |
| `FEAT.AsyncEventCfg_EnduranceEvent` | bool | Endurance Group 이벤트 로그 변경 통지가 켜짐 (비트 14) | Figure 291 | 이전 값 유지 |
| `FEAT.AsyncEventCfg_FwActivationStarting` | bool | 펌웨어 활성화 통지가 켜짐 (비트 9) | Figure 291 | 이전 값 유지 |
| `FEAT.AsyncEventCfg_LbaStatusAlert` | bool | LBA 상태 정보 통지가 켜짐 (비트 13) | Figure 291 | 이전 값 유지 |
| `FEAT.AsyncEventCfg_NsAttrChanged` | bool | 네임스페이스 속성 통지가 켜짐 (비트 8) | Figure 291 | 이전 값 유지 |
| `FEAT.AsyncEventCfg_PredLatEvent` | bool | Predictable Latency 이벤트 로그 변경 통지가 켜짐 (비트 12) | Figure 291 | 이전 값 유지 |
| `FEAT.AsyncEventCfg_TelemetryChanged` | bool | Telemetry 로그 통지가 켜짐 (비트 10) | Figure 291 | 이전 값 유지 |
| `FEAT.EnduranceEvent_EGCW` | 0..255 | 살펴보는 Endurance Group에서 로그 항목을 추가할 경고 (경고마다 한 비트) | Figure 319 | 이전 값 유지 |
| `FEAT.ErrorRecovery_DULBE` | bool | 대상 네임스페이스에서 할당 해제되었거나 쓰지 않은 블록의 오류 보고가 켜짐 | Figure 284 | 이전 값 유지 |
| `FEAT.ErrorRecovery_TLER` | 0..65535 | 대상 네임스페이스의 제한 재시도 시간 (100ms 단위. 0은 제한 없음) | Figure 284 | 이전 값 유지 |
| `FEAT.HCTM_TMT1` | 0..65535 kelvin | 현재 Thermal Management Temperature 1. 0이면 꺼짐 | Figure 307 | 이전 값 유지 |
| `FEAT.HCTM_TMT2` | 0..65535 kelvin | 현재 Thermal Management Temperature 2. 0이면 꺼짐 | Figure 307 | 이전 값 유지 |
| `FEAT.HMB_EHM` | bool | Host Memory Buffer가 켜짐 | Figure 302 | 이전 값 유지 |
| `FEAT.HMB_HMDLA` | 0..18446744073709551615 bytes | 컨트롤러가 마지막으로 받은 목록 주소 | Figure 303 | 이전 값 유지 |
| `FEAT.HMB_HMDLEC` | 0..4294967295 | 컨트롤러가 마지막으로 받은 목록의 항목 수 | Figure 303 | 이전 값 유지 |
| `FEAT.HMB_HSIZE` | 0..4294967295 | 컨트롤러가 마지막으로 받은 버퍼 크기 (페이지 단위) | Figure 303 | 이전 값 유지 |
| `FEAT.HostBehavior_ACRE` | bool | 호스트가 명령 재시도 동작을 지원한다고 알려 둠 | Figure 317 | 이전 값 유지 |
| `FEAT.HostId_HOSTID` | 0..340282366920938463463374607431768211455 | 컨트롤러에 등록된 Host Identifier. 0이면 다른 컨트롤러와 연관되지 않은 호스트 | Figure 322 | 이전 값 유지 |
| `FEAT.IntCoalescing_THR` | 0..255 | 현재 병합 항목 수 (0부터 세는 값) | Figure 288 | 이전 값 유지 |
| `FEAT.IntCoalescing_TIME` | 0..255 | 현재 병합 시간 (100us 단위. 0은 지연 없음) | Figure 288 | 이전 값 유지 |
| `FEAT.IntVectorCfg_CD` | bool | 살펴보는 벡터에서 인터럽트 병합이 꺼짐 | Figure 289 | 이전 값 유지 |
| `FEAT.LbaRange_NUM` | 0..63 | 보관 중인 LBA 범위의 수 (0부터 세는 값) | Figure 281 | 이전 값 유지 |
| `FEAT.LbaStatusInfo_LSIRI` | 0..65535 | 현재 LBA Status Information Report Interval (100ms 단위) | Figure 316 | 이전 값 유지 |
| `FEAT.NOPSC_NOPPME` | bool | 비동작 전력 상태의 허용 모드가 켜짐 | Figure 308 | 이전 값 유지 |
| `FEAT.PLMConfig_Enable` | bool | 대상 NVM Set의 Predictable Latency Mode가 켜짐 | Figure 312 | 이전 값 유지 |
| `FEAT.PLMConfig_EnableEvent` | 0..65535 | 대상 NVM Set에서 로그 항목을 추가할 사건 (사건마다 한 비트) | Figure 313 | 이전 값 유지 |
| `FEAT.PLMWindow_Window` | PlmWindow | 대상 NVM Set의 현재 구간 | Figure 315 | 구현 재량: 한도를 넘으면 컨트롤러가 스스로 NDWIN으로 옮기며 그 조건은 8.18절이 정한다 |
| `FEAT.PowerMgmt_PS` | 0..31 | 컨트롤러의 현재 전력 상태 번호 | Figure 279 | 구현 재량: 자율 전환과 열 관리 때문에 컨트롤러가 스스로 동작 상태를 바꾸는 시점은 구현이 정한다 |
| `FEAT.ResvNotMask_REGPRE` | bool | 대상 네임스페이스에서 등록 선점 통지를 가림 | Figure 323 | 이전 값 유지 |
| `FEAT.ResvNotMask_RESPRE` | bool | 대상 네임스페이스에서 예약 선점 통지를 가림 | Figure 323 | 이전 값 유지 |
| `FEAT.ResvNotMask_RESREL` | bool | 대상 네임스페이스에서 예약 해제 통지를 가림 | Figure 323 | 이전 값 유지 |
| `FEAT.ResvPersist_PTPL` | bool | 대상 네임스페이스의 예약과 등록이 전원 차단 뒤에도 유지됨 (PTPL 상태) | Figure 324 | 이전 값 유지 |
| `FEAT.SanitizeConfig_NODRM` | bool | No-Deallocate 요청에 경고로 응답하는 방식이 선택됨 | Figure 318 | 이전 값 유지 |
| `FEAT.SwProgress_PBSLC` | 0..255 | 부팅 전 소프트웨어 적재 횟수의 현재 값 | Figure 320 | 이전 값 유지 |
| `FEAT.TempThreshold_OverComposite` | 0..65535 kelvin | Composite Temperature의 현재 과열 임계값 | 5.21.1.4 | 이전 값 유지 |
| `FEAT.TempThreshold_OverSensor` | 0..65535 kelvin | 살펴보는 온도 센서의 현재 과열 임계값 | 5.21.1.4 | 이전 값 유지 |
| `FEAT.TempThreshold_UnderComposite` | 0..65535 kelvin | Composite Temperature의 현재 저온 임계값 | 5.21.1.4 | 이전 값 유지 |
| `FEAT.TempThreshold_UnderSensor` | 0..65535 kelvin | 살펴보는 온도 센서의 현재 저온 임계값 | 5.21.1.4 | 이전 값 유지 |
| `FEAT.Timestamp_Base` | 0..281474976710655 ms | 시각의 시작 값 (호스트가 마지막으로 설정한 값 또는 리셋이 만든 0) | Figure 305 | 이전 값 유지 |
| `FEAT.Timestamp_Origin` | TsOrigin | 시각의 시작 값이 어디에서 왔는지 (Timestamp Origin) | Figure 305 | 이전 값 유지 |
| `FEAT.VWC_WCE` | bool | 휘발성 쓰기 캐시가 켜짐 | Figure 285 | 이전 값 유지 |
| `FEAT.WriteAtomicity_DN` | bool | 호스트가 AWUN과 NAWUN을 필요로 하지 않음을 알려 둠 | Figure 290 | 이전 값 유지 |
| `FV.Current` | 0..4294967295 | 살펴보는 기능의 현재 값 (모든 속성을 합친 하나의 값). 명령과 리셋이 정하는 값만 나타내며 전력 상태처럼 스스로 바뀌는 값은 그 기능의 신호가 나타낸다 | 7.8 | 이전 값 유지 |
| `FV.Saved` | 0..4294967295 | 살펴보는 기능의 저장 값. 저장한 적이 없으면 기본값 | 7.8 | 이전 값 유지 |
| `FV.Shown` | 0..4294967295 | Get Features가 돌려주는 살펴보는 기능의 값 (모든 속성을 합친 하나의 값) |  | 구현 재량: Get Features가 성공한 단계에서만 의미가 있다 |
| `FV.Used` | 0..4294967295 | 컨트롤러가 이 단계의 명령을 처리하면서 실제로 적용한 살펴보는 기능의 값 |  | 구현 재량: 값이 바뀌기 전에 제출된 명령에는 이전 값과 새 값 중 어느 것을 적용해도 된다 |
| `Flex.Holders` | 0..65535 | 임의로 고른 가변 자원 하나를 할당받은 컨트롤러의 수 |  | 구현 재량: 어느 자원이 할당되어 있는지는 호스트의 요청에 달렸다 |
| `Flush.UnsavedAll` | 0..18446744073709551615 blocks | 이 단계가 끝났을 때 Flush를 제출하기 전에 완료된 연결된 모든 네임스페이스의 쓰기 가운데 비휘발성 매체에 아직 기록하지 않은 블록의 수. 그 뒤에 다른 명령이 바꾸거나 지운 블록과 비정상 종료로 이미 잃은 블록은 세지 않음 |  | 구현 재량: Flush가 성공하지 않은 단계에서는 의미가 없다 |
| `Flush.UnsavedNs` | 0..18446744073709551615 blocks | 이 단계가 끝났을 때 Flush를 제출하기 전에 완료된 대상 네임스페이스의 쓰기 가운데 비휘발성 매체에 아직 기록하지 않은 블록의 수. 그 뒤에 다른 명령이 바꾸거나 지운 블록과 비정상 종료로 이미 잃은 블록은 세지 않음 |  | 구현 재량: Flush가 성공하지 않은 단계에서는 의미가 없다 |
| `Flush.Written` | 0..18446744073709551615 blocks | 이 단계의 Flush 때문에 비휘발성 매체에 기록한 블록의 수 |  | 구현 재량: 캐시가 켜져 있으면 다른 데이터도 함께 기록할 수 있다 |
| `Fmt.AbortsForIo` | bool | 컨트롤러가 처리 중인 I/O 명령 때문에 이 Format NVM을 중단함 |  | 구현 재량: 중단할지는 구현이 정한다 |
| `Fmt.Affects` | bool | 이 단계에서 성공한 Format NVM이 관찰 대상 네임스페이스를 포맷함 |  | 구현 재량: 포맷이 성공하지 않은 단계에서는 의미가 없다 |
| `Fmt.BlocksLeftAtCqe` | 0..18446744073709551615 blocks | 이 단계의 완료 큐 항목을 게시하는 순간 포맷 범위에서 아직 새 형식으로 포맷하지 않은 논리 블록의 수 | 5.23.1 | 구현 재량: 포맷이 성공하지 않은 단계에서는 정하지 않는다 |
| `Fmt.EraseHow` | EraseHow | 컨트롤러가 이 Format NVM의 보안 삭제를 수행한 방법 |  | 구현 재량: 보안 삭제가 성공하지 않은 단계의 값은 정하지 않는다 |
| `Fmt.ModifiesMedia` | bool | 이 단계에서 Format NVM 작업이 NVM의 내용을 바꾸기 시작함 |  | 구현 재량: 작업을 시작하는 시점은 구현이 정한다 |
| `Fmt.ReadableOld` | 0..18446744073709551615 bytes | 이 단계가 끝났을 때 포맷 범위에 읽어 낼 수 있게 남은 이전 사용자 데이터의 크기. 노출된 논리 블록과 캐시와 할당 해제된 블록에 있는 것을 모두 센다 |  | 구현 재량: 보안 삭제가 성공하지 않은 단계의 값은 정하지 않는다 |
| `Fmt.RejectsIo` | bool | 컨트롤러가 진행 중인 포맷 때문에 이 I/O 명령을 중단함 |  | 구현 재량: 중단할지는 구현이 정한다 |
| `Fmt.RptLBAF` | 0..15 | 이 단계가 끝난 뒤 Identify Namespace가 관찰 대상 네임스페이스의 LBA 형식으로 보고하는 번호 (FLBAS 비트 3:0) | Figure 249 | 구현 재량: 포맷하지 않은 단계의 값은 이 절이 정하지 않는다 |
| `Fmt.RptMSET` | bool | 이 단계가 끝난 뒤 Identify Namespace가 관찰 대상 네임스페이스의 메타데이터 전송 방식으로 보고하는 비트 (FLBAS 비트 4) | Figure 249 | 구현 재량: 포맷하지 않은 단계의 값은 이 절이 정하지 않는다 |
| `Fmt.RptPI` | FmtPi | 이 단계가 끝난 뒤 Identify Namespace가 관찰 대상 네임스페이스의 보호 정보 유형으로 보고하는 값 (DPS 비트 2:0) | Figure 249 | 구현 재량: 포맷하지 않은 단계의 값은 이 절이 정하지 않는다 |
| `Fmt.RptPIL` | bool | 이 단계가 끝난 뒤 Identify Namespace가 관찰 대상 네임스페이스의 보호 정보 위치로 보고하는 비트 (DPS 비트 3) | Figure 249 | 구현 재량: 포맷하지 않은 단계의 값은 이 절이 정하지 않는다 |
| `Fua.PendingAtCqe` | 0..65536 blocks | 완료 큐 항목을 게시하는 순간 명령이 지정한 블록 가운데 이 명령의 데이터나 메타데이터가 비휘발성 매체에 아직 없는 블록의 수 |  | 구현 재량: FUA가 0이면 캐시에만 두고 완료할 수 있다 |
| `Fua.ReadFrom` | DataFrom | 이 명령이 돌려주거나 비교하거나 검증한 데이터와 메타데이터를 가져온 곳 |  | 구현 재량: FUA가 0이면 구현이 정한다 |
| `Fua.Unsaved` | 0..65536 blocks | 컨트롤러가 이 명령에 쓸 데이터를 읽기 시작할 때 명령이 지정한 블록 가운데 최신 데이터나 메타데이터가 비휘발성 매체에 아직 없는 블록의 수 |  | 구현 재량: FUA가 0이면 캐시에만 있는 데이터를 써도 된다 |
| `Fuse.CqesFirst` | 0..255 | 컨트롤러가 그 쌍의 첫 명령에 대해 게시한 완료 큐 항목의 수 |  | 구현 재량: 처리가 끝나기 전에 하나씩 게시하는 시점은 구현이 정한다 |
| `Fuse.CqesSecond` | 0..255 | 컨트롤러가 그 쌍의 둘째 명령에 대해 게시한 완료 큐 항목의 수 |  | 구현 재량: 처리가 끝나기 전에 하나씩 게시하는 시점은 구현이 정한다 |
| `Fuse.SecondRuns` | bool | 이 단계의 명령이 결합 명령의 둘째 명령일 때 그 명령의 요청대로 데이터나 상태를 바꾸기 시작함 |  | 구현 재량: 중단하지 않는 명령을 언제 실행할지는 구현이 정한다 |
| `Fuse.SeqFirst` | 0..4294967295 | 컨트롤러가 모든 명령의 효과를 드러낸 순서로 번호를 매겼을 때 첫 명령의 번호 |  | 구현 재량: 다른 명령과의 순서는 규격이 정하지 않는다 |
| `Fuse.SeqSecond` | 0..4294967296 | 같은 방식으로 매긴 둘째 명령의 번호 |  | 구현 재량: 두 명령이 모두 실행되지 않으면 의미가 없다 |
| `Fw.ActiveRev` | 0..18446744073709551615 | 이 단계에서 실행 중인 펌웨어의 리비전 문자열. 표기는 `Idfy.FR`과 같음 |  | 구현 재량: 새 이미지를 실행하거나 리셋 뒤에 이미지를 다시 읽어 들이면 그 이미지의 리비전이 된다 |
| `Fw.CommitSlot` | 1..7 | 이 Firmware Commit이 사용하는 슬롯 |  | 구현 재량: `cmd.FS`가 0이면 컨트롤러가 슬롯을 고른다 |
| `Fw.Pending` | FwReset | 커밋된 이미지의 활성화를 기다리게 하는 리셋 |  | 이전 값 유지 |
| `Fw.PendingSlot` | 1..7 | `Fw.Pending`이 가리키는 리셋에서 활성화할 슬롯 |  | 이전 값 유지 |
| `Fw.Pieces` | 0..65535 | 컨트롤러가 가지고 있는 커밋되지 않은 이미지 조각의 수 |  | 구현 재량: 커밋하고 남은 조각을 다음 다운로드 전까지 둘지는 구현이 정한다 |
| `Fw.ReplacesSlot` | bool | 이 단계에서 `Fw.CommitSlot`의 이미지를 새로 내려받은 이미지로 바꿈 |  | 구현 재량: 즉시 활성화가 아닌 동작의 슬롯 교체는 5.11절이 정한다 |
| `Fw.RunningSlot` | 1..7 | 실행 중인 이미지가 온 슬롯. 가장 최근에 활성화에 성공한 슬롯이다 |  | 이전 값 유지 |
| `Fw.RunsSlotImage` | bool | 이 단계가 끝났을 때 실행 중인 이미지가 `Fw.RunningSlot`의 슬롯에 그때 들어 있는 이미지임 | 8.1 | 구현 재량: 실행 중인 슬롯에 새 이미지를 두기만 하면 실행 중인 이미지와 슬롯의 이미지가 달라진다 |
| `Fw.StalePieces` | 0..65535 | 컨트롤러가 가지고 있는 커밋되지 않은 이미지 조각 가운데 마지막 리셋이나 Firmware Commit 완료보다 먼저 받은 것의 수 |  | 구현 재량: 커밋하고 남은 조각을 다음 다운로드 전까지 둘지는 구현이 정한다 |
| `GF.APST_ITPS` | 0..31 | 돌려준 자료 구조에서 고른 항목의 전환할 전력 상태 번호 | Figure 293 | 구현 재량: 자율 전력 상태 전환 기능을 읽는 단계에서만 의미가 있다 |
| `GF.APST_ITPT` | 0..16777215 ms | 돌려준 자료 구조에서 고른 항목의 전환 전 유휴 시간 | Figure 293 | 구현 재량: 자율 전력 상태 전환 기능을 읽는 단계에서만 의미가 있다 |
| `GF.APST_Reserved` | 0..34359738367 | 돌려준 자료 구조에서 고른 항목의 예약된 비트(63~32와 2~0)의 값 | Figure 293 | 구현 재량: 자율 전력 상태 전환 기능을 읽는 단계에서만 의미가 있다 |
| `GF.CapChangeable` | bool | SEL 011b의 Get Features가 완료 큐 항목 Dword 0의 비트 2에 담은 값 | Figure 188 | 구현 재량: 지원하는 기능 정보를 읽는 단계에서만 의미가 있다 |
| `GF.CapNsSpecific` | bool | SEL 011b의 Get Features가 완료 큐 항목 Dword 0의 비트 1에 담은 값 | Figure 188 | 구현 재량: 지원하는 기능 정보를 읽는 단계에서만 의미가 있다 |
| `GF.CapSaveable` | bool | SEL 011b의 Get Features가 완료 큐 항목 Dword 0의 비트 0에 담은 값 | Figure 188 | 구현 재량: 지원하는 기능 정보를 읽는 단계에서만 의미가 있다 |
| `GF.HMDLA` | 0..18446744073709551615 bytes | Get Features가 돌려주는 목록 주소 (HMDLAU와 HMDLAL을 합친 값) | Figure 303 | 구현 재량: Host Memory Buffer의 속성을 읽는 단계에서만 의미가 있다 |
| `GF.HOSTID` | 0..340282366920938463463374607431768211455 | Get Features가 돌려주는 Host Identifier | Figure 322 | 구현 재량: Host Identifier 기능을 읽는 단계에서만 의미가 있다 |
| `GF.LSIPI` | 0..65535 | 완료 큐 항목 DW0에 담은 로그 읽기 간격 (100ms 단위) | Figure 316 | 구현 재량: LBA Status Information 기능의 명령이 성공한 단계에서만 의미가 있다 |
| `GF.LSIRI` | 0..65535 | 완료 큐 항목 DW0에 담은 보고 간격 (100ms 단위) | Figure 316 | 구현 재량: LBA Status Information 기능의 명령이 성공한 단계에서만 의미가 있다 |
| `GF.NCQA` | 0..65535 | 완료 큐 항목 DW0에 담은 할당된 I/O 완료 큐의 수 (0부터 세는 값) | Figure 287 | 구현 재량: Number of Queues 명령이 성공한 단계에서만 의미가 있다 |
| `GF.NSQA` | 0..65535 | 완료 큐 항목 DW0에 담은 할당된 I/O 제출 큐의 수 (0부터 세는 값) | Figure 287 | 구현 재량: Number of Queues 명령이 성공한 단계에서만 의미가 있다 |
| `GF.Synch` | bool | Get Features가 돌려주는 Synch 비트 | Figure 305 | 구현 재량: 세기를 멈춘 적이 없을 때 이 비트를 1로 두는 것도 허용된다 |
| `GF.Timestamp` | 0..281474976710655 ms | Get Features가 돌려주는 시각 | Figure 305 | 구현 재량: Timestamp 기능을 읽는 단계에서만 의미가 있다 |
| `Gls.AddsTracked` | bool | 이 단계가 끝났을 때 스캔으로 찾은 관찰 대상 LBA가 추적 목록에 들어가 있음 |  | 구현 재량: 넣을지는 구현이 정한다 |
| `Gls.CMPC` | Cmpc | LBA Status Descriptor List의 완료 조건 필드 | Figure 348 | 구현 재량: 남은 항목이 있을 때 0h와 1h 가운데 무엇을 쓸지는 구현이 정한다 |
| `Gls.KeepsStale` | bool | 이 단계가 끝났을 때 내부 자료 구조에 다시 기록되기 전의 관찰 대상 LBA 항목이 남아 있음 |  | 구현 재량: Get LBA Status를 처리하지 않는 단계에는 정하지 않는다 |
| `Gls.LastLba` | 0..18446744073709551615 blocks | 이 명령이 돌려준 마지막 서술자가 나타내는 범위의 마지막 LBA |  | 구현 재량: 서술자를 돌려주지 않으면 의미가 없다 |
| `Gls.Left` | 0..18446744073709551615 | 지정한 범위에서 이 명령이 돌려주지 못하고 남은 LBA Status Descriptor의 수 |  | 구현 재량: 돌려주는 양은 MNDW에 따라 달라진다 |
| `Gls.Listed` | bool | Get LBA Status가 돌려준 LBA Status Descriptor 가운데 관찰 대상 LBA를 포함하는 것이 있음 |  | 구현 재량: MNDW 때문에 다 돌려주지 못하면 포함하지 않을 수 있다 |
| `Gls.NLSD` | 0..4294967295 | LBA Status Descriptor List의 서술자 수 필드 (NLSD) | Figure 348 | 구현 재량: 목록을 돌려주지 않으면 의미가 없다 |
| `Gls.Returned` | 0..4294967295 | 이 명령이 데이터 버퍼에 실제로 돌려준 LBA Status Descriptor의 수 | Figure 348 | 구현 재량: 돌려주는 수는 매체 상태와 MNDW에 따라 달라진다 |
| `Gls.Scans` | bool | 컨트롤러가 이 명령 때문에 복구할 수 없는 LBA를 찾는 포그라운드 스캔을 함 |  | 구현 재량: 스캔을 요청받은 명령에서 스캔하는 방법은 구현이 정한다 |
| `Gls.SentDwords` | 0..17179869185 dwords | 이 단계에서 Get LBA Status가 데이터 버퍼로 전송한 양 |  | 구현 재량: 돌려주는 양은 매체 상태에 따라 달라진다 |
| `HCTM.Action` | ThermAct | 호스트 제어 열 관리 때문에 컨트롤러가 하고 있는 동작 |  | 구현 재량: 두 온도 사이에서 언제 동작을 시작하고 끝낼지(이력 폭)는 공급사 고유이다 |
| `HMB.CtrlAccess` | bool | 컨트롤러가 이 단계에서 Host Memory Buffer의 데이터를 읽거나 씀 |  | 구현 재량: 켜져 있는 버퍼를 언제 쓸지는 공급사 고유이다 |
| `HMB.LostIfRemoved` | 0..18446744073709551615 bytes | 이 단계가 끝난 순간 장치가 예고 없이 제거되면 Host Memory Buffer의 내용을 잃어서 사라지거나 손상될 사용자 데이터의 양. 버퍼를 쓰지 않아도 잃었을 휘발성 쓰기 캐시의 데이터는 세지 않는다 |  | 구현 재량: 버퍼를 쓰지 않는 동안에는 의미가 없다 |
| `HMB.OnlyCopy` | 0..4294967295 bytes | 컨트롤러에 필요한 데이터 가운데 Host Memory Buffer에만 있고 아직 회수하지 않은 양 |  | 구현 재량: 버퍼에 무엇을 둘지는 공급사 고유이다 |
| `HwErr.CqeBytes` | 0..340282366920938463463374607431768211455 | 매체와 데이터 무결성 오류를 보고한 완료 큐 항목의 16바이트 |  | 구현 재량: 완료 큐 항목의 내용은 4.6절이 정한다 |
| `IO.AdviceRejected` | bool | 컨트롤러가 권장 크기나 정렬이나 최적 I/O 경계를 어겼다는 이유로 이 명령을 중단함 |  | 구현 재량: 권고를 지킨 명령에서는 의미가 없다 |
| `IO.BlocksDone` | 0..65536 blocks | 이 단계에 완료된 명령이 요청한 동작을 규격대로 마친 논리 블록의 수 |  | 구현 재량: 실패한 명령이 처리한 블록 수는 규격이 정하지 않는다 |
| `IO.Latency` | 0..4294967295 us | 이 단계에 완료된 I/O 명령을 컨트롤러가 가져온 뒤 완료할 때까지 걸린 시간 |  | 구현 재량: 예측 가능한 지연 모드가 꺼져 있을 때의 시간은 규격이 제한하지 않는다 |
| `IOCQ.Count` | 0..65535 | 현재 생성되어 있는 I/O 완료 큐의 수 |  | 이전 값 유지 |
| `IOSQ.Count` | 0..65535 | 현재 생성되어 있는 I/O 제출 큐의 수 |  | 이전 값 유지 |
| `IS.Bit` | bool | 컨트롤러 내부의 인터럽트 상태 레지스터(IS)에서 살펴보는 벡터에 해당하는 비트 | 7.5.1 | 구현 재량: MSI-X를 쓰는 동안에는 의미가 없다 |
| `Idfy.CNTID_Applied` | 0..65535 | 컨트롤러가 Identify 응답을 고를 때 적용한 CNTID 값. `Idfy.UsesCntid`가 1일 때만 의미가 있음 |  | 구현 재량: Identify가 아닌 단계에서는 의미가 없다 |
| `Idfy.FPI_Percent` | 0..127 percent | Identify Namespace 자료 구조의 FPI 비트 6:0으로 보고하는 남은 포맷 비율 | Figure 249 | 구현 재량: 포맷이 진행되는 속도는 구현이 정한다 |
| `Idfy.FR` | 0..18446744073709551615 | Identify Controller 자료 구조의 FR로 보고하는 펌웨어 리비전 문자열 8바이트를 하나의 수로 나타낸 값 | Figure 251 | 없음 (항상 결정됨을 증명) |
| `Idfy.NSATTR_WP` | bool | Identify Namespace 자료 구조의 NSATTR 비트 0으로 보고하는 현재 쓰기 보호 여부 | Figure 249 | 없음 (항상 결정됨을 증명) |
| `Idfy.NUSE` | 0..18446744073709551615 blocks | 대상 네임스페이스의 Identify Namespace가 보고하는 사용량 (NUSE) | Figure 249 | 구현 재량: 씬 프로비저닝을 지원하지 않을 때의 값은 구현이 정한다 |
| `Idfy.NVMCAP` | 0..340282366920938463463374607431768211455 bytes | Identify Namespace 자료 구조의 NVMCAP로 보고하는 값 | Figure 249 | 구현 재량: Namespace Management를 지원하지 않으면 필드의 지원 여부를 구현이 정한다 |
| `Idfy.UsesCntid` | bool | 컨트롤러가 Identify 응답을 고를 때 CNTID 필드의 값을 사용함 |  | 구현 재량: Identify가 아닌 단계에서는 의미가 없다 |
| `Int.AdminHeld` | 0..4294967295 us | Admin 완료 큐에 게시한 항목의 인터럽트를 보낼 수 있게 된 뒤 컨트롤러가 일부러 미룬 시간. 신호를 만들고 전달하는 데 걸린 시간은 세지 않음 |  | 구현 재량: 권고이므로 구현이 미룰 수도 있다 |
| `Int.Coalesced` | bool | 컨트롤러가 이 단계에서 병합 설정 때문에 살펴보는 벡터의 인터럽트를 늦춤 |  | 구현 재량: 병합 설정은 권고값이어서 늦출지 말지는 구현이 정한다 |
| `Int.LineActive` | bool | 컨트롤러가 PCI 인터럽트 선을 활성 상태로 구동함 |  | 구현 재량: 핀 기반 인터럽트를 쓸 때만 의미가 있다 |
| `Int.Sent` | IntSent | 컨트롤러가 이 단계에서 대상 벡터의 인터럽트를 알리는 데 쓴 수단 |  | 구현 재량: 인터럽트를 언제 보낼지는 완료 큐의 상태와 병합 설정에 따라 구현이 정한다 |
| `KA.KATO` | 0..4294967295 ms | 컨트롤러가 적용하고 있는 Keep Alive Timeout. 0이면 꺼짐 | Figure 306 | 이전 값 유지 |
| `KA.KATO_Rem` | 0..6553500 ms | `KA.KATO`를 `IDC.KAS`가 정한 단위로 나눈 나머지 |  | 구현 재량: Keep Alive Timer 기능을 설정하지 않은 단계에서는 정할 것이 없다 |
| `KA.Left` | 0..4294967295 ms | 이 단계가 끝났을 때 컨트롤러의 Keep Alive 타이머가 만료되기까지 남은 시간 |  | 구현 재량: 구간을 다시 시작하는 단계가 아니면 흐른 시간에 따라 줄어든다 |
| `KA.TimedOut` | bool | 컨트롤러가 이 단계에서 Keep Alive Timeout이 일어난 것으로 처리함 |  | 구현 재량: 만료 조건이 갖추어져도 언제 판정할지는 구현이 정한다 |
| `LBAR.TakesA` | bool | 컨트롤러가 항목 A를 유효한 LBA 범위로 받아들임 |  | 구현 재량: LBA Range Type을 설정하지 않는 단계에서는 의미가 없다 |
| `LOG.ANA_ChangeCount` | 0..18446744073709551615 | ANA 로그 머리글의 Change Count | Figure 212 | 이전 값 유지 |
| `LOG.ANA_Desc_ChangeCount` | 0..18446744073709551615 | 살펴보는 ANA Group Descriptor의 Change Count. 0h는 보고하지 않음 | Figure 213 | 이전 값 유지 |
| `LOG.ANA_Desc_HasNs` | bool | 살펴보는 네임스페이스의 NSID가 살펴보는 ANA Group의 설명자에 담겨 있음 | Figure 213 | 구현 재량: ANA 로그를 요청받지 않은 단계에서는 의미가 없다 |
| `LOG.ANA_Desc_Listed` | 0..4294967294 | 살펴보는 ANA Group Descriptor에 실제로 담긴 Namespace Identifier의 수 | Figure 213 | 구현 재량: ANA 로그를 요청받지 않은 단계에서는 의미가 없다 |
| `LOG.ANA_Desc_NumNsid` | 0..4294967294 | 살펴보는 ANA Group Descriptor의 Number of NSID Values | Figure 213 | 구현 재량: ANA 로그를 요청받지 않은 단계에서는 의미가 없다 |
| `LOG.ANA_GroupCur` | 0..4294967295 | 살펴보는 두 설명자 중 앞의 것의 ANA Group ID | Figure 213 | 구현 재량: 네임스페이스가 속한 그룹에 따라 달라진다 |
| `LOG.ANA_GroupDescs` | 0..65535 | ANA 로그에 담긴 설명자 가운데 ANA Group ID가 살펴보는 ANA Group의 것인 설명자의 수 | Figure 212 | 없음 (항상 결정됨을 증명) |
| `LOG.ANA_GroupNext` | 0..4294967295 | 살펴보는 두 설명자 중 뒤의 것의 ANA Group ID | Figure 213 | 구현 재량: 네임스페이스가 속한 그룹에 따라 달라진다 |
| `LOG.ANA_NsListings` | 0..65535 | 이 컨트롤러의 ANA 로그(RGO 0)에서 그 NSID를 담은 그룹 설명자의 수 | Figure 213 | 구현 재량: ANA를 보고하지 않거나 이 컨트롤러에 연결되지 않은 네임스페이스에서는 의미가 없다 |
| `LOG.ANA_NsidCur` | 0..4294967295 | 살펴보는 두 Namespace Identifier 중 앞의 값 | Figure 213 | 구현 재량: 연결된 네임스페이스에 따라 달라진다 |
| `LOG.ANA_NsidNext` | 0..4294967295 | 살펴보는 두 Namespace Identifier 중 뒤의 값 | Figure 213 | 구현 재량: 연결된 네임스페이스에 따라 달라진다 |
| `LOG.ANA_NumDesc` | 0..65535 | ANA 로그의 Number of ANA Group Descriptors | Figure 212 | 없음 (항상 결정됨을 증명) |
| `LOG.ANA_State` | AnaState | ANA 로그가 대상 네임스페이스의 ANA 그룹에 대해 보고하는 상태 | Figure 213 | 구현 재량: 보고할 수 없는 선택 상태에 있을 때 어느 상태로 나타낼지는 규격이 정하지 않는다 |
| `LOG.ChangedNs_Entry` | 0..4294967295 | Changed Namespace List에서 살펴보는 항목의 값 | 5.14.1.4 | 구현 재량: 목록이 넘치지 않을 때의 값은 바뀐 네임스페이스의 NSID에 따라 달라진다 |
| `LOG.ChangedNs_HasNs` | bool | 살펴보는 네임스페이스의 NSID가 Changed Namespace List에 있음 | 5.14.1.4 | 구현 재량: 목록이 넘치면 어떤 NSID도 담지 않는다 |
| `LOG.CmdEffects_CCC` | bool | 살펴보는 opcode의 Controller Capability Change 비트 | Figure 202 | 구현 재량: 지원하는 명령의 영향은 구현이 정한다 |
| `LOG.CmdEffects_CSE` | Cse | 살펴보는 opcode의 Command Submission and Execution 필드 | Figure 202 | 구현 재량: 지원하는 명령의 제한은 구현이 정한다 |
| `LOG.CmdEffects_CSUPP` | bool | 살펴보는 opcode의 Command Supported 비트 | Figure 202 | 없음 (항상 결정됨을 증명) |
| `LOG.CmdEffects_LBCC` | bool | 살펴보는 opcode의 Logical Block Content Change 비트 | Figure 202 | 구현 재량: 지원하는 명령의 영향은 구현이 정한다 |
| `LOG.CmdEffects_NCC` | bool | 살펴보는 opcode의 Namespace Capability Change 비트 | Figure 202 | 구현 재량: 지원하는 명령의 영향은 구현이 정한다 |
| `LOG.CmdEffects_NIC` | bool | 살펴보는 opcode의 Namespace Inventory Change 비트 | Figure 202 | 구현 재량: 지원하는 명령의 영향은 구현이 정한다 |
| `LOG.CmdEffects_UUID` | bool | 살펴보는 opcode의 UUID Selection Supported 비트 | Figure 202 | 구현 재량: 로그를 지원하지 않는 컨트롤러에서는 의미가 없다 |
| `LOG.EG_Degraded` | bool | 살펴보는 Endurance Group의 Endurance Group Information 로그에서 Critical Warning 비트 2 | Figure 208 | 구현 재량: Endurance Group을 지원하지 않으면 의미가 없다 |
| `LOG.EG_NumDegraded` | 0..65535 | Endurance Group Information 로그의 Critical Warning 비트 2가 1인 Endurance Group의 수 | Figure 208 | 구현 재량: 그룹마다 매체 상태에 따라 달라진다 |
| `LOG.EG_NumReadOnly` | 0..65535 | Endurance Group Information 로그의 Critical Warning 비트 3이 1인 Endurance Group의 수 | Figure 208 | 구현 재량: 그룹마다 매체 상태에 따라 달라진다 |
| `LOG.EG_NumSpareLow` | 0..65535 | Endurance Group Information 로그의 Critical Warning 비트 0이 1인 Endurance Group의 수 | Figure 208 | 구현 재량: 그룹마다 매체 상태에 따라 달라진다 |
| `LOG.EG_PercentUsed` | 0..255 percent | 요청한 Endurance Group Information 로그의 Percentage Used | Figure 208 | 이전 값 유지 |
| `LOG.EG_ReadOnly` | bool | 살펴보는 Endurance Group의 Endurance Group Information 로그에서 Critical Warning 비트 3 | Figure 208 | 구현 재량: Endurance Group을 지원하지 않으면 의미가 없다 |
| `LOG.EG_SpareLow` | bool | 살펴보는 Endurance Group의 Endurance Group Information 로그에서 Critical Warning 비트 0 | Figure 208 | 구현 재량: Endurance Group을 지원하지 않으면 의미가 없다 |
| `LOG.EgEvent_Cur` | 0..65535 | 살펴보는 두 항목 중 앞의 항목이 담은 Endurance Group Identifier | Figure 240 | 구현 재량: 이벤트가 남아 있는 Endurance Group에 따라 달라진다 |
| `LOG.EgEvent_Next` | 0..65535 | 살펴보는 두 항목 중 뒤의 항목이 담은 Endurance Group Identifier | Figure 240 | 구현 재량: 이벤트가 남아 있는 Endurance Group에 따라 달라진다 |
| `LOG.EgEvent_Num` | 0..65535 | Endurance Group Event Aggregate 로그의 Number of Entries | Figure 240 | 구현 재량: 이벤트가 남아 있는 Endurance Group의 수에 따라 달라진다 |
| `LOG.Error_CID` | 0..65535 | 가장 최근 오류 항목의 Command ID | Figure 197 | 이전 값 유지 |
| `LOG.Error_CSI` | 0..18446744073709551615 bytes | 이 명령의 오류 항목에 기록한 Command Specific Information 필드. 용량이나 바이트 위치를 기록하는 경우의 값으로 해석함 | Figure 197 | 구현 재량: 필드의 의미는 명령마다 다르다 |
| `LOG.Error_Count` | 0..4294967295 | 가장 최근에 기록한 오류 항목의 Error Count. 항목을 지워도 번호는 이어지며 0은 기록한 오류가 없었음을 뜻함. 필드는 64비트이지만 FFFFFFFFh 다음에 1h로 돌아가므로 이 범위만 쓰인다 | Figure 197 | 이전 값 유지 |
| `LOG.Error_Drops` | ErrDrop | 이 단계에서 컨트롤러가 Error Information 로그에서 밀어낸 항목 |  | `LOG.Error_Drops == 'None'` |
| `LOG.Error_Entries` | 0..256 | Error Information 로그에 들어 있는 유효한 항목의 수 |  | 이전 값 유지 |
| `LOG.Error_LBA` | 0..18446744073709551615 | 이 단계에 돌려준 Error Information 로그 항목의 LBA 필드. 임의의 항목 하나를 살펴봄 | Figure 197 | 구현 재량: Sanitize와 관계없는 때의 값은 5.14.1.1절이 정한다 |
| `LOG.Error_NewStatus` | Status | 컨트롤러가 이 단계에서 Error Information 로그에 새로 기록한 항목의 상태 코드. None이면 새로 기록한 항목이 없음 | Figure 197 | 구현 재량: 그 밖의 오류를 언제 기록할지는 5.14.1.1절과 구현이 정한다 |
| `LOG.Error_NsEntry` | bool | 오류 정보 로그에 대상 네임스페이스에 관한 항목이 들어 있음 | 5.14.1.1 | 구현 재량: 오류 항목이 언제 생기고 밀려나는지는 구현이 정한다 |
| `LOG.Error_PEL` | 0..65535 | 가장 최근 오류 항목의 Parameter Error Location | Figure 197 | 구현 재량: 명령과 관련된 오류에서는 파라미터 위치를 해당될 때만 적도록 되어 있어 구현이 정한다 |
| `LOG.Error_SQID` | 0..65535 | 가장 최근 오류 항목의 Submission Queue ID | Figure 197 | 이전 값 유지 |
| `LOG.Error_TRTYPE` | 0..255 | 가장 최근 오류 항목의 Transport Type | Figure 197 | 이전 값 유지 |
| `LOG.FwSlot_FRS` | 0..18446744073709551615 | 살펴보는 슬롯의 Firmware Revision for Slot 필드 (8바이트) | Figure 200 | 구현 재량: 유효한 펌웨어의 리비전 문자열은 공급사가 정한다 |
| `LOG.LbaSt_ESTULB` | 0..4294967295 | LBA Status Information 로그의 ESTULB (복구 불가 가능 논리 블록 수의 추정값). FFFFFFFFh는 정보 없음 | Figure 237 | 구현 재량: 추정 방법은 구현이 정한다 |
| `LOG.LbaSt_HasElement` | bool | 로그에 살펴보는 네임스페이스의 LBA Status Log Namespace Element가 있음 | Figure 238 | 구현 재량: 의심되는 논리 블록이 있는지에 달렸다 |
| `LOG.LbaSt_NLRD` | 0..4294967295 | 살펴보는 네임스페이스 요소의 NLRD (범위 서술자의 수). FFFFFFFFh는 위치 정보 없음 | Figure 238 | 구현 재량: 의심되는 논리 블록의 분포에 달렸다 |
| `LOG.LbaSt_NLSLNE` | 0..4294967295 | LBA Status Information 로그의 NLSLNE (네임스페이스 요소의 수) | Figure 237 | 구현 재량: 의심되는 논리 블록이 있는지에 달렸다 |
| `LOG.LbaSt_RATYPE` | Atype | 살펴보는 네임스페이스 요소의 Recommended Action Type | Figure 238 | 구현 재량: 권장 방법은 구현이 정한다 |
| `LOG.LbaSt_RNLB` | 0..4294967295 blocks | 살펴보는 범위 서술자의 Range Number of Logical Blocks (0부터 세는 값) | Figure 239 | 구현 재량: 최댓값을 돌려주는 것은 권고이다 |
| `LOG.LbaSt_Reported` | bool | 살펴보는 네임스페이스 요소와 같은 내용의 요소가 로그에 있음 (임의로 고른 요소 하나) | Figure 238 | 구현 재량: 의심되는 논리 블록이 있는지에 달렸다 |
| `LOG.LbaSt_Retired` | bool | 컨트롤러가 호스트의 로그 해제로 살펴보는 네임스페이스 요소의 보고를 멈춘 상태임 |  | 구현 재량: 추가 부품 고장이 생긴 뒤 다시 보고할지는 구현이 정한다 |
| `LOG.LbaStatus_Bytes` | 0..4294967295 bytes | LBA Status Information 로그 전체의 크기 | Figure 237 | 구현 재량: 기록된 범위의 수에 따라 달라진다 |
| `LOG.LbaStatus_Content` | 0..18446744073709551615 | LBA Status Information 로그의 내용을 대표하는 값. 내용이 바뀌면 이 값도 바뀜 | Figure 237 | 구현 재량: 어떤 범위를 언제 기록할지는 매체 상태와 구현이 정한다 |
| `LOG.LbaStatus_LSGC` | 0..65535 | LBA Status Information 로그의 LBA Status Generation Counter | Figure 237 | 구현 재량: 값을 올리는 규칙은 5.14.1.14절이 정한다 |
| `LOG.PEL_Ctx` | bool | 컨트롤러에 Persistent Event Log의 보고 맥락이 있음 | 5.14.1.13 | 구현 재량: 리셋이나 공급사가 정한 시간 뒤에 맥락이 남는지는 구현이 정한다 |
| `LOG.PEL_EHL` | 0..255 bytes | 살펴보는 이벤트의 Event Header Length | Figure 216 | 구현 재량: 머리글의 길이를 정한 의무 문장이 없다 |
| `LOG.PEL_EvReported` | bool | 살펴보는 이벤트 항목이 보고 맥락의 로그 데이터에 들어 있음 |  | 구현 재량: 요청과 저장된 이벤트에 따라 달라진다 |
| `LOG.PEL_EvRev` | 0..255 | 살펴보는 종류의 이벤트를 적을 때의 Event Type Revision 필드 | Figure 216 | 구현 재량: TCG Defined 이벤트의 값은 TCG가 정한다 |
| `LOG.PEL_EvStored` | bool | 살펴보는 이벤트 항목이 로그에 저장되어 있음 (임의로 고른 하나) |  | 구현 재량: 공간이 모자랄 때 지울 이벤트는 공급사가 정한다 |
| `LOG.PEL_EvType` | 0..255 | 살펴보는 종류의 이벤트를 적을 때의 Event Type 필드 | Figure 216 | 없음 (항상 결정됨을 증명) |
| `LOG.PEL_FmtStartMade` | bool | 처리 중인 Format NVM 명령의 Format NVM Start 이벤트가 로그에 기록되어 있음 |  | 구현 재량: 검사를 통과한 뒤 기록하는 정확한 시점은 구현이 정한다 |
| `LOG.PEL_Fmt_Error` | bool | Format NVM Completion 이벤트의 Format NVM Error 비트 | Figure 228 | 구현 재량: 작업의 결과에 따라 달라진다 |
| `LOG.PEL_Fmt_Incomplete` | bool | Format NVM Completion 이벤트의 Incomplete Format 비트 | Figure 228 | 구현 재량: 작업의 결과에 따라 달라진다 |
| `LOG.PEL_Fmt_Progress` | 0..255 | Format NVM Completion 이벤트의 Smallest Format Progress Indicator | Figure 228 | 구현 재량: 네임스페이스 하나를 포맷할 때의 값은 진행에 따라 달라진다 |
| `LOG.PEL_Fmt_Status` | 0..4294967295 | Format NVM Completion 이벤트의 Status Field | Figure 228 | 구현 재량: 완료 큐 항목의 상태에 따라 달라진다 |
| `LOG.PEL_HwErrField` | 0..340282366920938463463374607431768211455 | 하드웨어 오류 이벤트에서 살펴보는 필드의 값 | Figure 223 | 구현 재량: 얻은 정보는 오류에 따라 달라진다 |
| `LOG.PEL_HwErrInfo` | 0..340282366920938463463374607431768211455 | 이 단계에서 기록하는 하드웨어 오류 이벤트의 Additional Hardware Error Information 값 | Figure 223 | 구현 재량: PCIe 오류의 추가 정보는 Figure 225의 레지스터 값을 따른다 |
| `LOG.PEL_HwErrInfoLen` | 0..65535 bytes | 이 단계에서 기록하는 하드웨어 오류 이벤트의 Additional Hardware Error Information 길이 | Figure 223 | 구현 재량: 코드 07h 말고는 길이를 정한 의무 문장이 없다 |
| `LOG.PEL_LID` | 0..255 | Persistent Event Log의 Log Identifier 필드 | Figure 215 | 없음 (항상 결정됨을 증명) |
| `LOG.PEL_Length` | 0..18446744073709551615 bytes | 맥락이 보고하는 로그의 Total Log Length | Figure 215 | 이전 값 유지 |
| `LOG.PEL_NewEntries` | 0..65535 | 이 단계에서 NVM 서브시스템 전체가 로그에 추가한 살펴보는 종류의 이벤트 항목 수 |  | 구현 재량: 너무 잦은 이벤트를 억제하는 기준은 공급사가 정한다 |
| `LOG.PEL_Ns_ANAGRPID` | 0..4294967295 | Change Namespace 이벤트의 ANAGRPID | Figure 226 | 구현 재량: ANA를 지원할 때의 값은 명령이나 네임스페이스에 따라 달라진다 |
| `LOG.PEL_Num` | 0..4294967295 | Persistent Event Log의 Total Number of Events | Figure 215 | 구현 재량: 쌓인 이벤트에 따라 달라진다 |
| `LOG.PEL_OrderCur` | 0..18446744073709551615 | 살펴보는 두 이벤트 중 앞의 것의 발생 순번. 클수록 최근 |  | 구현 재량: 발생 순서를 판단하는 방법은 공급사가 정한다 |
| `LOG.PEL_OrderNext` | 0..18446744073709551615 | 살펴보는 두 이벤트 중 뒤의 것의 발생 순번. 클수록 최근 |  | 구현 재량: 발생 순서를 판단하는 방법은 공급사가 정한다 |
| `LOG.PEL_Rev` | 0..255 | Persistent Event Log의 Log Revision 필드 | Figure 215 | 없음 (항상 결정됨을 증명) |
| `LOG.PEL_RstListed` | bool | Power-on or Reset 이벤트의 Reset Information List에 살펴보는 컨트롤러의 설명자가 있음 | Figure 221 | 구현 재량: 가상화 관리를 지원할 때 부 컨트롤러의 설명자는 규격이 정하지 않는다 |
| `LOG.PEL_SF_Dword` | 0..4294967295 | Set Feature 이벤트의 Command Dwords 필드에서 살펴보는 번호의 자리에 적은 값 | Figure 231 | 구현 재량: Set Feature 이벤트를 기록하지 않는 단계에서는 의미가 없다 |
| `LOG.PEL_SF_DwordCount` | 0..7 | Set Feature 이벤트의 Dword Count | Figure 231 | 구현 재량: Set Feature 이벤트를 기록하지 않는 단계에서는 의미가 없다 |
| `LOG.PEL_SUBNQN_Used` | 0..256 bytes | 로그 머리글의 SUBNQN 필드에서 0h가 아닌 바이트의 수 | Figure 215 | 구현 재량: 이름을 제공할 때의 내용은 Identify Controller가 정한다 |
| `LOG.PEL_Set` | 0..4294967295 | 맥락이 보고하는 이벤트의 모음을 대표하는 값 |  | 이전 값 유지 |
| `LOG.PEL_SnapshotAge` | 0..4294967295 s | 살펴보는 컨트롤러의 마지막 SMART 스냅샷 이벤트 뒤에 흐른 전원 인가 시간 |  | 구현 재량: 스냅샷을 만드는 시점은 컨트롤러가 정한다 |
| `LOG.PEL_Timestamp` | 0..281474976710655 ms | Persistent Event Log 머리글의 Timestamp | Figure 215 | 구현 재량: 맥락이 없을 때는 의미가 없다 |
| `LOG.PEL_VSIL` | 0..65535 bytes | 살펴보는 이벤트의 Vendor Specific Information Length | Figure 216 | 구현 재량: 공급사 고유 정보의 길이는 공급사가 정한다 |
| `LOG.PEL_Vs_CodeA` | 0..65535 | 살펴보는 두 공급사 고유 이벤트 중 첫 번째의 Vendor Specific Event Code | Figure 235 | 구현 재량: 코드는 공급사가 정한다 |
| `LOG.PEL_Vs_CodeB` | 0..65535 | 살펴보는 두 공급사 고유 이벤트 중 두 번째의 Vendor Specific Event Code | Figure 235 | 구현 재량: 코드는 공급사가 정한다 |
| `LOG.PEL_Vs_NameA` | 0..4294967295 | 살펴보는 첫 번째 이벤트의 Event Name 문자열을 대표하는 값. 0이면 이름 서술자가 없음 | Figure 236 | 구현 재량: 이름은 공급사가 정한다 |
| `LOG.PEL_Vs_NameB` | 0..4294967295 | 살펴보는 두 번째 이벤트의 Event Name 문자열을 대표하는 값. 0이면 이름 서술자가 없음 | Figure 236 | 구현 재량: 이름은 공급사가 정한다 |
| `LOG.PEL_Vs_NamePos` | 0..65535 | 살펴보는 첫 번째 이벤트에서 Event Name 서술자의 순번. 0부터 셈 | Figure 234 | 구현 재량: 이름 서술자가 없으면 의미가 없다 |
| `LOG.PLPS_ReadsEstimate` | 0..18446744073709551615 | 현재 DTWIN에 남은 4KiB 임의 읽기 횟수의 추정값 (DTWIN Reads Estimate) | Figure 209 | 구현 재량: 추정 방법과 NDWIN에서의 변화는 구현이 정한다 |
| `LOG.PLPS_TimeEstimate` | 0..18446744073709551615 ms | 현재 DTWIN에 남은 시간의 추정값 (DTWIN Time Estimate) | Figure 209 | 구현 재량: 추정 방법과 NDWIN에서의 변화는 구현이 정한다 |
| `LOG.PLPS_WritesEstimate` | 0..18446744073709551615 | 현재 DTWIN에 남은 최적 쓰기 크기 단위 쓰기 횟수의 추정값 (DTWIN Writes Estimate) | Figure 209 | 구현 재량: 추정 방법과 NDWIN에서의 변화는 구현이 정한다 |
| `LOG.PredLatEvent_Cur` | 0..65535 | 살펴보는 두 항목 중 앞의 항목이 담은 NVM Set Identifier | Figure 210 | 구현 재량: 이벤트가 남아 있는 NVM Set에 따라 달라진다 |
| `LOG.PredLatEvent_Next` | 0..65535 | 살펴보는 두 항목 중 뒤의 항목이 담은 NVM Set Identifier | Figure 210 | 구현 재량: 이벤트가 남아 있는 NVM Set에 따라 달라진다 |
| `LOG.PredLatEvent_Num` | 0..65535 | Predictable Latency Event Aggregate 로그의 Number of Entries | Figure 210 | 구현 재량: 이벤트가 남아 있는 NVM Set의 수에 따라 달라진다 |
| `LOG.Resv_Avail` | 0..255 | 호스트에 돌려준 Reservation Notification 로그의 Number of Available Log Pages | Figure 241 | 구현 재량: 큐에 남은 로그 페이지에 따라 달라진다 |
| `LOG.Resv_Count` | 0..18446744073709551615 | 호스트에 돌려준 Reservation Notification 로그의 Log Page Count | Figure 241 | 구현 재량: 큐에서 꺼낸 로그 페이지에 따라 달라진다 |
| `LOG.Resv_LastCount` | 0..18446744073709551615 | 가장 최근 예약 알림에 붙인 번호 | Figure 241 | 이전 값 유지 |
| `LOG.Resv_NSID` | 0..4294967295 | 호스트에 돌려준 Reservation Notification 로그의 Namespace ID | Figure 241 | 구현 재량: 큐에서 꺼낸 로그 페이지에 따라 달라진다 |
| `LOG.Resv_Pages` | 0..4294967295 | 예약 알림 큐에 남아 있는 로그 페이지의 수 | 5.14.1.16.1 | 구현 재량: 큐의 크기는 구현이 정한다 |
| `LOG.Resv_TailCount` | 0..18446744073709551615 | 예약 알림 큐의 마지막 로그 페이지에 있는 Log Page Count | Figure 241 | 구현 재량: 큐가 비어 있으면 의미가 없다 |
| `LOG.Resv_Type` | 0..255 | 호스트에 돌려준 Reservation Notification 로그의 종류 필드 | Figure 241 | 구현 재량: 큐에서 꺼낸 로그 페이지에 따라 달라진다 |
| `LOG.San_AtCqe` | SanLog | 이 단계의 완료 큐 항목을 게시하는 순간 Sanitize Status 로그가 보고하는 상태 | Figure 242 | 구현 재량: 작업이 끝날 때의 갱신은 8.15절이 정한다 |
| `LOG.San_EstBlockErase` | 0..4294967295 s | Sanitize Status 로그의 Estimated Time For Block Erase. FFFFFFFFh는 보고하지 않음 | Figure 242 | 구현 재량: NODMMAS가 10b일 때의 값은 규격이 정하지 않는다 |
| `LOG.San_EstBlockEraseND` | 0..4294967295 s | Sanitize Status 로그의 Estimated Time For Block Erase With No-Deallocate Media Modification | Figure 242 | 구현 재량: NODMMAS가 10b가 아닐 때의 값은 규격이 정하지 않는다 |
| `LOG.San_EstCryptoErase` | 0..4294967295 s | Sanitize Status 로그의 Estimated Time For Crypto Erase. FFFFFFFFh는 보고하지 않음 | Figure 242 | 구현 재량: NODMMAS가 10b일 때의 값은 규격이 정하지 않는다 |
| `LOG.San_EstCryptoEraseND` | 0..4294967295 s | Sanitize Status 로그의 Estimated Time For Crypto Erase With No-Deallocate Media Modification | Figure 242 | 구현 재량: NODMMAS가 10b가 아닐 때의 값은 규격이 정하지 않는다 |
| `LOG.San_EstOverwrite` | 0..4294967295 s | Sanitize Status 로그의 Estimated Time For Overwrite. FFFFFFFFh는 보고하지 않음 | Figure 242 | 구현 재량: NODMMAS가 10b일 때의 값은 규격이 정하지 않는다 |
| `LOG.San_EstOverwriteND` | 0..4294967295 s | Sanitize Status 로그의 Estimated Time For Overwrite With No-Deallocate Media Modification | Figure 242 | 구현 재량: NODMMAS가 10b가 아닐 때의 값은 규격이 정하지 않는다 |
| `LOG.San_GDE` | bool | Sanitize Status 로그의 Global Data Erased 비트 | Figure 242 | 구현 재량: 성공 뒤에 쓰기가 일어나면 0이 되는 조건은 Figure 242가 정한다 |
| `LOG.San_Passes` | 0..31 | Sanitize Status 로그의 SSTAT 비트 7:3 (끝난 덮어쓰기 횟수) | Figure 242 | 구현 재량: 덮어쓰기의 진행에 따라 달라진다 |
| `LOG.San_ProgBase` | 0..281474976710655 s | SPROG를 계산할 때 전체로 본 작업 시간. SPROG는 이 시간 가운데 진행된 몫을 분모 65536으로 나타낸 분자이다 |  | 구현 재량: 진행률을 추정하는 방법은 구현이 정한다 |
| `LOG.San_SCDW10` | 0..4294967295 | Sanitize Status 로그의 SCDW10 (가장 최근 작업을 시작한 명령의 Command Dword 10) | Figure 242 | 구현 재량: 새 작업을 시작한 명령에 따라 달라진다 |
| `LOG.San_SPROG` | 0..65535 | Sanitize Status 로그의 SPROG (진행률의 분자. 분모는 65536) | Figure 242 | 구현 재량: 진행 중의 값은 작업의 진행에 따라 달라진다 |
| `LOG.San_SSTAT` | SanLog | 이 단계가 끝났을 때 Sanitize Status 로그의 SSTAT 비트 2:0이 보고하는 상태 | Figure 242 | 구현 재량: 다른 상황의 값은 8.15절이 정한다 |
| `LOG.SelfTest_Code` | 0..15 | 살펴보는 결과 구조의 Device Self-test Status 비트 7:4 (시험을 시작한 명령의 Self-test Code) | Figure 204 | 구현 재량: 담긴 시험의 종류에 따라 달라진다 |
| `LOG.SelfTest_FlbaTrue` | bool | 살펴보는 결과 구조의 Failing LBA가 그 시험을 실패하게 한 논리 블록 가운데 하나의 주소임 | Figure 204 | 구현 재량: 실패한 블록이 없는 시험에서는 의미가 없다 |
| `LOG.SelfTest_FlbaValid` | bool | 살펴보는 결과 구조의 Valid Diagnostic Information 비트 1 (FLBA Valid) | Figure 204 | 구현 재량: 어떤 진단 정보를 제공할지는 구현이 정한다 |
| `LOG.SelfTest_NsidTrue` | bool | 살펴보는 결과 구조의 Namespace Identifier가 그 시험을 실패하게 한 논리 블록이 있는 네임스페이스의 번호이며 Failing LBA가 유효하면 그 블록이 있는 네임스페이스임 | Figure 204 | 구현 재량: 실패한 블록이 없는 시험에서는 의미가 없다 |
| `LOG.SelfTest_NsidValid` | bool | 살펴보는 결과 구조의 Valid Diagnostic Information 비트 0 (NSID Valid) | Figure 204 | 구현 재량: 어떤 진단 정보를 제공할지는 구현이 정한다 |
| `LOG.SelfTest_POH` | 0..18446744073709551615 | 살펴보는 결과 구조의 Power On Hours | Figure 204 | 구현 재량: 시험이 끝난 시각에 따라 달라진다 |
| `LOG.SelfTest_Result` | 0..15 | 살펴보는 결과 구조의 Device Self-test Status 비트 3:0 | Figure 204 | 구현 재량: 시험 결과에 따라 달라진다 |
| `LOG.SelfTest_ResultMade` | bool | 가장 최근에 시작한 자체 시험의 결과 구조가 로그에 만들어져 있음 | Figure 203 | 구현 재량: 시험이 끝나는 시점은 이 신호로 정하지 않는다 |
| `LOG.SelfTest_Results` | 0..4294967295 | 지금까지 완료되거나 중단되어 로그에 결과를 남긴 자체 시험의 수 | 5.14.1.6 | 이전 값 유지 |
| `LOG.SelfTest_ScTrue` | bool | 살펴보는 결과 구조의 Status Code가 그 시험 중에 생긴 오류나 상태를 완료 큐 항목의 같은 필드 형식으로 나타냄 | Figure 204 | 구현 재량: 알릴 오류나 상태가 없는 시험에서는 의미가 없다 |
| `LOG.SelfTest_ScValid` | bool | 살펴보는 결과 구조의 Valid Diagnostic Information 비트 3 (SC Valid) | Figure 204 | 구현 재량: 어떤 진단 정보를 제공할지는 구현이 정한다 |
| `LOG.SelfTest_SctTrue` | bool | 살펴보는 결과 구조의 Status Code Type이 그 시험 중에 생긴 오류나 상태를 완료 큐 항목의 같은 필드 형식으로 나타냄 | Figure 204 | 구현 재량: 알릴 오류나 상태가 없는 시험에서는 의미가 없다 |
| `LOG.SelfTest_SctValid` | bool | 살펴보는 결과 구조의 Valid Diagnostic Information 비트 2 (SCT Valid) | Figure 204 | 구현 재량: 어떤 진단 정보를 제공할지는 구현이 정한다 |
| `LOG.SelfTest_Segment` | 0..255 | 살펴보는 결과 구조의 Segment Number | Figure 204 | 구현 재량: 비트 3:0이 7h가 아니면 의미가 없다 |
| `LOG.Smart_BackupFailed` | bool | SMART 로그의 Critical Warning 비트 4 (휘발성 메모리 백업 장치가 고장남) | Figure 198 | 구현 재량: 백업 장치의 고장은 구현이 판단한다 |
| `LOG.Smart_Degraded` | bool | SMART 로그의 Critical Warning 비트 2 (신뢰성이 떨어짐) | Figure 198 | 구현 재량: 신뢰성 저하를 판단하는 방법은 구현이 정한다 |
| `LOG.Smart_EGCW_Degraded` | bool | SMART 로그의 Endurance Group Critical Warning Summary 비트 2 | Figure 198 | 구현 재량: 경고가 있는 Endurance Group이 없을 때의 값을 정한 의무 문장이 없다 |
| `LOG.Smart_EGCW_ReadOnly` | bool | SMART 로그의 Endurance Group Critical Warning Summary 비트 3 | Figure 198 | 구현 재량: 경고가 있는 Endurance Group이 없을 때의 값을 정한 의무 문장이 없다 |
| `LOG.Smart_EGCW_SpareLow` | bool | SMART 로그의 Endurance Group Critical Warning Summary 비트 0 | Figure 198 | 구현 재량: 경고가 있는 Endurance Group이 없을 때의 값을 정한 의무 문장이 없다 |
| `LOG.Smart_PercentUsed` | 0..255 percent | SMART 로그의 Percentage Used | Figure 198 | 이전 값 유지 |
| `LOG.Smart_PmrDegraded` | bool | SMART 로그의 Critical Warning 비트 5 (PMR이 읽기 전용이거나 신뢰할 수 없음) | Figure 198 | 구현 재량: PMR의 상태는 구현이 판단한다 |
| `LOG.Smart_ReadAdded` | 0..281474976710655 blocks | 이 단계에서 SMART 로그의 Data Units Read 집계에 더한 양 (512바이트 단위의 수) | Figure 198 | 구현 재량: Compare, Read, Verify가 아닌 명령이 읽은 양을 셀지는 규격이 정하지 않는다 |
| `LOG.Smart_ReadOnly` | bool | SMART 로그의 Critical Warning 비트 3 (매체가 읽기 전용임) | Figure 198 | 구현 재량: 매체 오류로 읽기 전용이 되었을 때의 값은 5.14.1.2절이 정한다 |
| `LOG.Smart_SpareLow` | bool | SMART 로그의 Critical Warning 비트 0 (여분 용량이 임계값 아래임) | Figure 198 | 구현 재량: 여분 용량을 판단하는 방법은 구현이 정한다 |
| `LOG.Smart_TempOut` | bool | SMART 로그의 Critical Warning 비트 1 (온도가 임계값을 벗어남) | Figure 198 | 구현 재량: 온도 임계값과의 비교는 5.21.1.4절이 정한다 |
| `LOG.Smart_Tmt1Count` | 0..4294967295 | SMART 로그의 Thermal Management Temperature 1 Transition Count | Figure 198 | 이전 값 유지 |
| `LOG.Smart_Tmt1Time` | 0..4294967295 s | SMART 로그의 Total Time For Thermal Management Temperature 1 | Figure 198 | 이전 값 유지 |
| `LOG.Smart_Tmt2Count` | 0..4294967295 | SMART 로그의 Thermal Management Temperature 2 Transition Count | Figure 198 | 이전 값 유지 |
| `LOG.Smart_Tmt2Time` | 0..4294967295 s | SMART 로그의 Total Time For Thermal Management Temperature 2 | Figure 198 | 이전 값 유지 |
| `LOG.Smart_UnsafeShutdowns` | 0..340282366920938463463374607431768211455 | SMART 로그의 Unsafe Shutdowns | Figure 198 | 구현 재량: 세는 규칙은 셧다운 절차에 달렸다 |
| `LOG.Smart_WriteAdded` | 0..281474976710655 blocks | 이 단계에서 SMART 로그의 Data Units Written 집계에 더한 양 (512바이트 단위의 수) | Figure 198 | 구현 재량: Write, Write Uncorrectable, Write Zeroes가 아닌 명령이 쓴 양을 셀지는 규격이 정하지 않는다 |
| `LOG.StartOffset` | 0..18446744073709551615 bytes | 컨트롤러가 로그 페이지에서 데이터를 돌려주기 시작한 바이트 위치 |  | 구현 재량: 로그 데이터를 돌려주지 않는 단계에서는 의미가 없다 |
| `LOG.TelCtrl_Area1Last` | 0..65535 | Telemetry Controller-Initiated Data Area 1 Last Block 필드 | Figure 207 | 구현 재량: 캡처하는 데이터의 크기는 구현이 정한다 |
| `LOG.TelCtrl_Area2Last` | 0..65535 | Telemetry Controller-Initiated Data Area 2 Last Block 필드 | Figure 207 | 구현 재량: 캡처하는 데이터의 크기는 구현이 정한다 |
| `LOG.TelCtrl_Area3Last` | 0..65535 | Telemetry Controller-Initiated Data Area 3 Last Block 필드 | Figure 207 | 구현 재량: 캡처하는 데이터의 크기는 구현이 정한다 |
| `LOG.TelCtrl_Avail` | bool | Telemetry Controller-Initiated Data Available 필드가 1h임 | Figure 207 | 구현 재량: 새 데이터를 캡처하는 시점은 공급사가 정한다 |
| `LOG.TelCtrl_Captures` | bool | 이 단계에서 컨트롤러가 스스로 내부 상태를 Telemetry Controller-Initiated Data에 캡처함 | 5.14.1.8 | 구현 재량: 캡처하는 시점은 공급사가 정한다 |
| `LOG.TelCtrl_Data` | 0..4294967295 | Telemetry Controller-Initiated Data의 세 Data Area가 담고 있는 컨트롤러 내부 상태를 대표하는 값 | Figure 207 | 구현 재량: 컨트롤러가 스스로 캡처하는 시점은 공급사가 정한다 |
| `LOG.TelCtrl_Gen` | 0..255 | Telemetry Controller-Initiated Data Generation Number 필드 | Figure 207 | 이전 값 유지 |
| `LOG.TelCtrl_LID` | 0..255 | Telemetry Controller-Initiated 로그의 Log Identifier 필드 | Figure 207 | 없음 (항상 결정됨을 증명) |
| `LOG.TelHost_Area1Last` | 0..65535 | Telemetry Host-Initiated Data Area 1 Last Block 필드 | Figure 206 | 구현 재량: 캡처하는 데이터의 크기는 구현이 정한다 |
| `LOG.TelHost_Area2Last` | 0..65535 | Telemetry Host-Initiated Data Area 2 Last Block 필드 | Figure 206 | 구현 재량: 캡처하는 데이터의 크기는 구현이 정한다 |
| `LOG.TelHost_Area3Last` | 0..65535 | Telemetry Host-Initiated Data Area 3 Last Block 필드 | Figure 206 | 구현 재량: 캡처하는 데이터의 크기는 구현이 정한다 |
| `LOG.TelHost_Data` | 0..4294967295 | Telemetry Host-Initiated Data의 세 Data Area가 담고 있는 컨트롤러 내부 상태를 대표하는 값 | Figure 206 | 구현 재량: Firmware Commit과 전원 인가 리셋 뒤의 내용은 구현이 정한다 |
| `LOG.TelHost_LID` | 0..255 | Telemetry Host-Initiated 로그의 Log Identifier 필드 | Figure 206 | 없음 (항상 결정됨을 증명) |
| `LOG.XferDwords` | 0..4294967296 dwords | Get Log Page 명령 하나로 컨트롤러가 돌려준 dword 수 |  | 구현 재량: 로그 데이터를 돌려주지 않는 단계에서는 의미가 없다 |
| `LSI.AppliedSupported` | bool | 이 단계가 끝났을 때 적용된 보고 간격이 컨트롤러가 지원하는 간격 가운데 하나임 |  | 구현 재량: 간격을 설정하지 않은 단계의 값은 이 신호로 정하지 않는다 |
| `LSI.ReadOpen` | bool | 호스트가 RAE를 1로 두고 로그 0Eh를 읽기 시작했고 아직 RAE를 0으로 두고 다시 읽지 않음 |  | 이전 값 유지 |
| `Lba.Allocated` | bool | 이 단계가 끝났을 때 관찰 대상 LBA(`Lba.Addr`)가 할당된 것으로 표시되어 있음 | 6.1.7 | 구현 재량: 명령이 지정하지 않은 블록의 할당과 할당 해제는 구현이 정한다 |
| `Lba.Altered` | bool | 관찰 대상 LBA에서 읽히는 데이터나 메타데이터가 이 단계의 명령 때문에 달라짐 |  | 구현 재량: 쓰기와 할당 해제는 값을 바꾼다 |
| `Lba.DeallocAfter` | bool | 이 단계가 끝났을 때 관찰 대상 LBA가 할당 해제되었거나 쓴 적이 없는 블록임 | 6.7.1.1 | 구현 재량: 할당 해제를 요청한 명령의 결과는 구현이 정한다 |
| `Lba.Deallocs` | bool | 컨트롤러가 이 단계에 명령을 처리하거나 Sanitize 작업을 수행하면서 관찰 대상 LBA를 할당 해제함 | 6.7.1.1 | 구현 재량: 할당 해제를 요청받은 명령도 그 요청을 따르지 않을 수 있다 |
| `Lba.ReadApp` | 0..65535 | 이 명령이 관찰 대상 LBA에 대해 돌려준 Application Tag 필드의 값 |  | 구현 재량: 보호 정보를 돌려주지 않는 명령에서는 의미가 없다 |
| `Lba.ReadGuard` | GuardForm | 이 명령이 관찰 대상 LBA에 대해 돌려준 Guard 필드의 값 |  | 구현 재량: 보호 정보를 돌려주지 않는 명령에서는 의미가 없다 |
| `Lba.ReadRef` | 0..4294967295 | 이 명령이 관찰 대상 LBA에 대해 돌려준 Reference Tag 필드의 값 |  | 구현 재량: 보호 정보를 돌려주지 않는 명령에서는 의미가 없다 |
| `Lba.ReadValue` | ByteFill | 이 명령이 관찰 대상 LBA에 대해 돌려준 데이터와 보호 정보를 뺀 메타데이터의 값 |  | 구현 재량: 데이터가 쓰인 블록의 값은 쓴 데이터를 따른다 |
| `LbaSt.NewRanges` | bool | 이 단계에서 호스트가 마지막으로 읽은 로그의 어떤 범위에도 없던 복구 불가 가능 논리 블록이 로그의 범위 서술자에 들어옴 |  | 구현 재량: 찾아낸 블록을 언제 로그에 넣을지는 구현이 정한다 |
| `LbaSt.ReadFails` | bool | 살펴보는 논리 블록의 읽기가 복구할 수 없는 읽기 오류로 끝남 |  | 구현 재량: 다시 쓰지 않은 블록의 읽기 결과는 매체 상태에 달렸다 |
| `Link.CLKREQ` | PinLevel | 컨트롤러가 구동하는 CLKREQ# 신호의 수준 |  | 구현 재량: 클록 전원 관리가 켜졌을 때의 구동 시점은 구현이 정한다 |
| `MPBA.Pending` | bool | MSI-X PBA에서 살펴보는 벡터의 대기(pending) 비트 | 7.5.2 | 구현 재량: 리셋 뒤의 값과 MSI-X를 쓰지 않는 동안의 값은 PCI 규격이 정한다 |
| `Meta.ExtBytes` | 0..4294967295 bytes | 이 명령에서 논리 블록 데이터 뒤에 이어 붙여 전송한 메타데이터의 크기 |  | 구현 재량: 전송량은 명령의 블록 수와 보호 정보 동작에 따라 6장이 정한다 |
| `Meta.HostPerBlock` | 0..65535 bytes | 이 명령에서 블록마다 호스트와 컨트롤러 사이에 전송한 메타데이터의 크기 | Figure 359 | 구현 재량: 메타데이터를 다루지 않는 명령에서는 의미가 없다 |
| `Meta.KeptPerBlock` | 0..65535 bytes | 블록마다 보낸 쪽의 값 그대로 받은 쪽에 전달한 메타데이터의 크기. 쓰기이면 호스트에서 매체로 읽기이면 매체에서 호스트로 | Figure 359 | 구현 재량: 메타데이터를 다루지 않는 명령에서는 의미가 없다 |
| `Meta.PiStored` | PiOrigin | 이 Write가 매체에 기록한 보호 정보의 출처 | 8.3.1.1 | 구현 재량: 보호 정보가 없는 네임스페이스에서는 의미가 없다 |
| `Meta.PutApp` | 0..65535 | 이 Write가 관찰 대상 LBA에 기록한 Application Tag 필드의 값 | 8.3.2 | 구현 재량: PRACT가 0이면 호스트가 준 값을 기록한다 |
| `Meta.PutGuard` | GuardForm | 이 Write가 관찰 대상 LBA에 기록한 Guard 필드의 값 | 8.3.2 | 구현 재량: PRACT가 0이면 호스트가 준 값을 기록한다 |
| `Meta.PutRef` | 0..4294967295 blocks | 이 Write가 관찰 대상 LBA에 기록한 Reference Tag 필드의 값 | 8.3.2 | 구현 재량: 유형 3에서 넣는 값은 규격이 정하지 않는다 |
| `Meta.SepBytes` | 0..4294967295 bytes | 이 명령에서 MPTR이 가리키는 별도 버퍼로 전송한 메타데이터의 크기 |  | 구현 재량: 전송량은 명령의 블록 수와 보호 정보 동작에 따라 6장이 정한다 |
| `Msi.Messages` | 0..32 | 컨트롤러가 구분해 쓰는 MSI 메시지의 수 |  | 구현 재량: 할당된 범위 안에서 몇 개를 쓸지는 생성된 완료 큐와 구현이 정한다 |
| `NQ.CqAllocated` | 0..65535 | 컨트롤러가 할당한 I/O 완료 큐의 수 (Number of Queues 기능의 NCQA에 1을 더한 값. 아직 할당 전이면 0) | 5.21.1.7 | 이전 값 유지 |
| `NQ.SqAllocated` | 0..65535 | 컨트롤러가 할당한 I/O 제출 큐의 수 (Number of Queues 기능의 NSQA에 1을 더한 값. 아직 할당 전이면 0) | 5.21.1.7 | 이전 값 유지 |
| `NS.ANAGRPID` | 0..4294967295 | 대상 네임스페이스의 Identify Namespace가 현재 보고하는 ANA 그룹 번호 | Figure 249 | 구현 재량: 네임스페이스를 ANA 그룹에 배정하는 방법은 규격이 범위 밖이라고 밝혔다 (8.20.2절) |
| `NS.AllocBlocks` | 0..18446744073709551615 blocks | 대상 네임스페이스에서 할당된 것으로 표시된 논리 블록의 수 |  | 구현 재량: 쓰지 않은 블록을 함께 할당할지는 구현이 정한다 |
| `NS.DataChanged` | bool | 이 단계에서 대상 네임스페이스의 매체에 저장된 데이터가 바뀜 |  | 구현 재량: 보호되지 않은 네임스페이스의 데이터가 언제 바뀌는지는 이 신호로 정하지 않는다 |
| `NS.FormatAttr` | 0..511 | 대상 네임스페이스에 현재 적용된 포맷 속성을 합친 값 (FLBAS의 LBA 형식 번호와 메타데이터 위치 및 DPS의 보호 정보 유형과 위치) | Figure 249 | 구현 재량: 속성은 Format NVM과 네임스페이스 생성이 바꾼다 |
| `NS.OtherFormatAttr` | 0..511 | 같은 NVM 서브시스템에서 임의로 고른 다른 네임스페이스에 현재 적용된 포맷 속성을 합친 값 |  | 구현 재량: 속성은 Format NVM과 네임스페이스 생성이 바꾼다 |
| `NS.ReachSqs` | 0..65535 | 임의로 고른 활성 네임스페이스에 대한 I/O 명령을 받아 처리하는 I/O 제출 큐의 수 |  | 없음 (항상 결정됨을 증명) |
| `NS.WPS` | WpState | 대상 네임스페이스의 쓰기 보호 상태 (H) |  | 이전 값 유지 |
| `NSSR.Read` | 0..4294967295 | NSSR을 읽을 때 돌려주는 값 | Figure 80 | 없음 (항상 결정됨을 증명) |
| `NewNs.ANAGRPID` | 0..4294967295 | 이 단계에서 생성한 네임스페이스에 배정한 ANA 그룹 번호 |  | 구현 재량: 네임스페이스를 생성하지 않는 단계에서는 의미가 없다 |
| `NewNs.EUI64` | 0..18446744073709551615 | 이 명령이 생성한 네임스페이스에 준 EUI64. 0이면 없음 |  | 구현 재량: 생성이 성공한 단계에서만 의미가 있다 |
| `NewNs.IdKind` | UidKind | 컨트롤러가 이 명령이 생성한 네임스페이스에서 전역적으로 고유한 값을 준 식별자의 종류 |  | 구현 재량: 세 종류 가운데 무엇을 쓸지는 구현이 정한다 |
| `NewNs.NGUID` | 0..340282366920938463463374607431768211455 | 이 명령이 생성한 네임스페이스에 준 NGUID. 0이면 없음 |  | 구현 재량: 생성이 성공한 단계에서만 의미가 있다 |
| `NewNs.NVMSETID` | 0..65535 | 이 단계에서 생성한 네임스페이스를 할당한 NVM Set 번호 |  | 구현 재량: 네임스페이스를 생성하지 않는 단계에서는 의미가 없다 |
| `NewNs.UUID` | 0..340282366920938463463374607431768211455 | 이 명령이 생성한 네임스페이스에 준 UUID. 0이면 없음 |  | 구현 재량: 생성이 성공한 단계에서만 의미가 있다 |
| `Nid.EuiCount` | 0..255 | 이 단계에 돌려준 목록에서 유형 1h(EUI64)인 서술자의 수 | Figure 253 | 구현 재량: 목록을 돌려주지 않는 단계에서는 의미가 없다 |
| `Nid.NguidCount` | 0..255 | 이 단계에 돌려준 목록에서 유형 2h(NGUID)인 서술자의 수 | Figure 253 | 구현 재량: 목록을 돌려주지 않는 단계에서는 의미가 없다 |
| `Nid.TailByte` | 0..255 | 이 단계에 돌려준 4096바이트에서 마지막 서술자 뒤의 바이트 가운데 임의로 고른 하나의 값 |  | 구현 재량: 목록을 돌려주지 않는 단계에서는 의미가 없다 |
| `Nid.UuidCount` | 0..255 | 이 단계에 돌려준 목록에서 유형 3h(UUID)인 서술자의 수 | Figure 253 | 구현 재량: 목록을 돌려주지 않는 단계에서는 의미가 없다 |
| `Nqn.CtrlKept` | 0..340282366920938463463374607431768211455 | 컨트롤러가 받은 이름으로 보관하고 비교하는 바이트열을 대표하는 값 |  | 구현 재량: 이름을 받은 단계에서만 의미가 있다 |
| `NsChg.Notified` | bool | 이 단계의 네임스페이스 변화를 Namespace Attribute Changed 이벤트로 알림 |  | 구현 재량: 알림이 꺼져 있거나 가려져 있으면 보내지 않을 수 있다 |
| `Obs.DataFormats` | 0..4294967295 | 돌려준 사용자 데이터가 기록되던 때까지 관찰 대상 네임스페이스에 적용되어 성공한 Format NVM의 수 |  | 구현 재량: 데이터를 돌려주지 않는 단계에서는 의미가 없다 |
| `Obs.ReturnsData` | bool | 이 단계에서 컨트롤러가 관찰 대상 네임스페이스에 저장된 사용자 데이터를 돌려줌 |  | 구현 재량: 데이터를 돌려주는 시점은 명령마다 다르다 |
| `OtherQ.Fetches` | bool | 컨트롤러가 이 단계에서 그 다른 제출 큐의 명령을 처리함 |  | 구현 재량: 처리할 차례가 되기 전의 처리 시점은 중재와 구현이 정한다 |
| `PC.ViNext` | 0..65535 | 다음 Controller Level Reset 뒤에 주 컨트롤러가 쓰도록 보관하는 가변 인터럽트 자원의 수. 요청받은 적이 없으면 현재 할당 수와 같음 |  | 이전 값 유지 |
| `PC.VqNext` | 0..65535 | 다음 Controller Level Reset 뒤에 주 컨트롤러가 쓰도록 보관하는 가변 큐 자원의 수. 요청받은 적이 없으면 현재 할당 수와 같음 |  | 이전 값 유지 |
| `PCC.VIRFAP` | 0..65535 | 주 컨트롤러에 현재 할당된 가변 인터럽트 자원의 수 | Figure 256 | 이전 값 유지 |
| `PCC.VQRFAP` | 0..65535 | 주 컨트롤러에 현재 할당된 가변 큐 자원의 수 | Figure 256 | 이전 값 유지 |
| `PLM.AddsEntry` | bool | 컨트롤러가 이 단계에서 Predictable Latency Event Aggregate 로그에 대상 NVM Set의 항목을 추가함 |  | 구현 재량: 사건이 없는 단계에서는 의미가 없다 |
| `PMR.PriorPersistent` | bool | 이 단계 이전의 PMR 쓰기가 모두 완료되고 영속됨 |  | 구현 재량: 쓰기 장벽을 쓰지 않은 시점의 영속 여부는 구현이 정한다 |
| `PMR.ReadBypasses` | bool | PMR 읽기가 탄력 버퍼의 쓰기를 앞지름 |  | 구현 재량: RBB가 0이면 앞지를지를 구현이 정한다 |
| `PMR.SpaceOn` | bool | PMR의 컨트롤러 메모리 공간이 활성화됨 |  | 없음 (항상 결정됨을 증명) |
| `PMRCAP.Read` | RegView | PMRCAP을 읽을 때 보이는 내용 | Figure 91 | `PMRCAP.Read == 'Value'` |
| `PMRCTL.Read` | RegView | PMRCTL을 읽을 때 보이는 내용 | Figure 92 | `PMRCTL.Read == 'Value'` |
| `PMRMSC.CBA` | 0..18446744073709551615 bytes | PMR 컨트롤러 주소 범위의 시작 주소 (PMRMSCU와 PMRMSCL의 CBA를 이은 값) | Figure 96 | 이전 값 유지 |
| `PMRMSC.CMSE` | bool | PMR 컨트롤러 메모리 공간 활성화 비트의 현재 값 (PMRMSCL.CMSE) | Figure 96 | 이전 값 유지 |
| `PMRSTS.CBAI` | bool | PMR 시작 주소가 유효하지 않음을 알리는 비트 | Figure 93 | 없음 (항상 결정됨을 증명) |
| `PMRSTS.NRDY` | bool | PMR이 준비되지 않음을 알리는 비트 | Figure 93 | 이전 값 유지 |
| `PMRSTS.Read` | RegView | PMRSTS를 읽을 때 보이는 내용 | Figure 93 | `PMRSTS.Read == 'Value'` |
| `PWR.Consumed` | 0..6553500 | 이 단계에서 NVM 서브시스템이 지속해서 쓰는 전력 (0.0001W 단위) |  | 구현 재량: 한도 아래에서 실제로 쓰는 전력은 구현과 부하가 정한다 |
| `PWR.LastOperational` | 0..31 | 가장 최근의 동작 전력 상태 번호. 지금 동작 상태이면 현재 번호 |  | 없음 (항상 결정됨을 증명) |
| `PWR.MoveDone` | bool | 가장 최근에 시작한 전력 상태 전환이 끝났음 |  | 구현 재량: 상한보다 일찍 끝나는 시점은 구현이 정한다 |
| `PWR.NonOp` | bool | 현재 전력 상태가 비동작 상태임 |  | 구현 재량: 현재 전력 상태를 따라 바뀐다 |
| `PWR.SlowAfterResume` | bool | 비동작 상태에서 돌아온 뒤 성능이 평소보다 낮음 |  | 구현 재량: 미룬 작업이 성능에 주는 영향은 구현이 정한다 |
| `PXDC.IFLR_Read` | bool | Initiate Function Level Reset 비트를 읽을 때 돌려주는 값 | Figure 51 | 없음 (항상 결정됨을 증명) |
| `PXDS.TP` | bool | 완료되지 않은 non-posted 요청이 있음을 알리는 비트 | Figure 52 | 구현 재량: 리셋이 없을 때의 값은 보낸 요청의 완료 여부에 따라 바뀐다 |
| `Pci.PERR` | bool | 컨트롤러가 이 단계에서 PERR#을 발생시킴 |  | `Pci.PERR == false` |
| `Pi.ChecksApp` | bool | 컨트롤러가 이 명령에서 Application Tag 필드를 검사함 |  | 구현 재량: 보호 정보를 다루지 않는 명령에서는 의미가 없다 |
| `Pi.ChecksGuard` | bool | 컨트롤러가 이 명령에서 Guard 필드를 검사함 |  | 구현 재량: 보호 정보를 다루지 않는 명령에서는 의미가 없다 |
| `Pi.ChecksRef` | bool | 컨트롤러가 이 명령에서 Reference Tag 필드를 검사함 |  | 구현 재량: 유형 3에서 비교할지는 8.3.2절이 정한다 |
| `Pi.UsesAppMask` | bool | 컨트롤러가 이 명령의 처리 결과를 정할 때 Application Tag 마스크 필드(LBATM 또는 ELBATM)를 반영함 |  | 구현 재량: 보호 정보를 쓰는 네임스페이스에서는 PRINFO에 따라 반영한다 |
| `Pi.UsesAppTag` | bool | 컨트롤러가 이 명령의 처리 결과를 정할 때 Application Tag 필드(LBAT 또는 ELBAT)를 반영함 |  | 구현 재량: 보호 정보를 쓰는 네임스페이스에서는 PRINFO에 따라 반영한다 |
| `Pi.UsesRefTag` | bool | 컨트롤러가 이 명령의 처리 결과를 정할 때 첫 참조 태그 필드(ILBRT 또는 EILBRT)를 반영함 |  | 구현 재량: 보호 정보를 쓰는 네임스페이스에서는 PRINFO에 따라 반영한다 |
| `Q.Unsettled` | 0..65535 | 이 명령이 삭제하는 제출 큐의 명령 가운데 완료 항목이 게시되지도 않았고 암묵적으로 완료되지도 않은 명령의 수 |  | 구현 재량: 삭제가 성공하기 전에 앞선 명령을 언제 끝낼지는 구현이 정한다 |
| `RPMB.Counter` | 0..4294967295 | 관찰 대상 RPMB의 쓰기 카운터 | Figure 470 | 이전 값 유지 |
| `RPMB.DataChanged` | bool | 이 단계에서 관찰 대상 RPMB의 데이터 영역이 바뀜 |  | 구현 재량: 저장한 데이터가 이전과 같으면 바뀌지 않는다 |
| `RPMB.DataStored` | bool | 요청 프레임의 데이터가 관찰 대상 RPMB의 요청한 주소에 저장됨 |  | `RPMB.DataStored == false` |
| `RPMB.Key` | 0..18446744073709551615 | 관찰 대상 RPMB에 저장된 인증 키를 대표하는 값 (키가 다르면 값도 다름). 키가 프로그램되지 않았으면 의미가 없다 | Figure 470 | 이전 값 유지 |
| `RPMB.KeyBytesOut` | 0..65535 bytes | 이 단계에 컨트롤러가 명령의 응답이나 로그나 레지스터나 관리 인터페이스로 내보낸 데이터에 든 인증 키의 바이트 수 |  | 없음 (항상 결정됨을 증명) |
| `RPMB.KeySet` | bool | 관찰 대상 RPMB에 인증 키가 프로그램되어 있음 | Figure 470 | 이전 값 유지 |
| `RPMB.Result` | RpmbResult | 관찰 대상 RPMB의 가장 최근 동작의 결과 | Figure 469 | 구현 재량: 읽기 동작과 이미 프로그램된 키를 다시 쓰는 동작의 결과는 규격이 조건을 다 정하지 않는다 |
| `Read.Age` | ReadAge | 이 Read가 돌려준 데이터를 쓴 명령 |  | 구현 재량: 앞서 완료된 쓰기가 없는 블록의 읽기에서는 의미가 없다 |
| `Read.Origin` | ReadOrigin | 이 Read가 살펴보는 블록들에 대해 돌려준 데이터 전체의 출처 |  | 구현 재량: 실패한 쓰기와 관계없는 읽기의 데이터는 6.9절과 6.4절이 정한다 |
| `Reg.RsvdRead` | 0..4294967295 | 예약된 레지스터나 비트를 읽을 때 돌려주는 값 |  | 없음 (항상 결정됨을 증명) |
| `Reg.WriteApplied` | bool | 컨트롤러가 이 단계의 레지스터 쓰기에서 예약된 비트를 뺀 나머지 값을 받아들임 |  | 구현 재량: 레지스터마다 쓰기를 받아들이는 조건은 3장이 정한다 |
| `Resv.AbortsAsked` | 0..65535 | 이 단계에서 다른 컨트롤러가 받은 선점 때문에 이 컨트롤러가 중단을 시도하기 시작한 명령의 수 | 8.8.7 | `Resv.AbortsAsked == 0` |
| `Resv.GEN` | 0..4294967295 | 이 단계가 끝났을 때 Reservation Report가 GEN 필드로 돌려줄 값 | Figure 394 | 구현 재량: 전원 차단 뒤의 값은 규격이 정하지 않는다 |
| `Resv.HostHolds` | bool | 명령을 보낸 호스트가 예약 보유자임 (G) |  | 이전 값 유지 |
| `Resv.HostKey` | 0..18446744073709551615 | 명령을 보낸 호스트가 대상 네임스페이스에 등록한 예약 키. 등록자가 아니면 의미가 없다 |  | 이전 값 유지 |
| `Resv.HostRegistered` | bool | 명령을 보낸 호스트가 대상 네임스페이스의 등록자임 (G) |  | 이전 값 유지 |
| `Resv.Notice` | ResvNotice | 이 단계에서 이 컨트롤러에 생긴 예약 통지 | 8.8.1 | `Resv.Notice == 'None'` |
| `Resv.OtherRegs` | 0..65535 | 이 단계가 끝났을 때 대상 네임스페이스에 등록되어 있는 다른 호스트의 수 |  | 구현 재량: 다른 호스트가 언제든 등록하거나 등록을 해제할 수 있다 |
| `Resv.OwnAborts` | 0..65535 | 이 호스트의 선점과 중단이 자기 등록을 지웠기 때문에 이 컨트롤러가 중단을 시도한 명령의 수 | 8.8.7 | `Resv.OwnAborts == 0` |
| `Resv.Type` | ResvType | 대상 네임스페이스에 걸린 예약의 종류 (G) |  | 이전 값 유지 |
| `RpmbRsp.Addr` | 0..4294967295 | 응답 프레임의 Address 필드 | Figure 471 | 구현 재량: RPMB 응답을 돌려주는 명령이 아니면 의미가 없다 |
| `RpmbRsp.BadSectors` | 0..4294967295 | 응답 프레임의 Data 필드에 든 섹터 가운데 요청한 주소에 저장된 데이터나 저장된 장치 구성 블록과 내용이 다른 섹터의 수 | Figure 471 | 구현 재량: RPMB 응답을 돌려주는 명령이 아니면 의미가 없다 |
| `RpmbRsp.Counter` | 0..4294967295 | 응답 프레임의 Write Counter 필드 | Figure 471 | 구현 재량: RPMB 응답을 돌려주는 명령이 아니면 의미가 없다 |
| `RpmbRsp.Kind` | RpmbRspKind | 응답 프레임의 종류 | Figure 468 | 구현 재량: RPMB 응답을 돌려주는 명령이 아니면 의미가 없다 |
| `RpmbRsp.Mac` | RpmbRspMac | 응답 프레임의 MAC 필드에 든 값 | Figure 471 | 구현 재량: RPMB 응답을 돌려주는 명령이 아니면 의미가 없다 |
| `RpmbRsp.Nonce` | 0..340282366920938463463374607431768211455 | 응답 프레임의 Nonce 필드 | Figure 471 | 구현 재량: RPMB 응답을 돌려주는 명령이 아니면 의미가 없다 |
| `RpmbRsp.Result` | RpmbResult | 응답 프레임의 Result 필드 비트 6:0 | Figure 469 | 구현 재량: RPMB 응답을 돌려주는 명령이 아니면 의미가 없다 |
| `RpmbRsp.Sectors` | 0..4294967295 | 응답 프레임의 Sector Count 필드 | Figure 471 | 구현 재량: RPMB 응답을 돌려주는 명령이 아니면 의미가 없다 |
| `RpmbRsp.StuffByte` | 0..255 | 응답 프레임의 Stuff Bytes 가운데 임의로 고른 한 바이트. 이 값으로 쓴 계약은 모든 바이트에서 성립한다 | Figure 471 | 구현 재량: RPMB 응답을 돌려주는 명령이 아니면 의미가 없다 |
| `RpmbRsp.Target` | 0..255 | 응답 프레임의 RPMB Target 필드 | Figure 471 | 구현 재량: RPMB 응답을 돌려주는 명령이 아니면 의미가 없다 |
| `Rpt.CNTLID` | 0..65535 | 살펴보는 항목의 Controller ID 필드 | Figure 396 | 구현 재량: 항목을 돌려주지 않으면 의미가 없다 |
| `Rpt.HOSTID` | 0..340282366920938463463374607431768211455 | 살펴보는 항목의 Host Identifier 필드 | Figure 396 | 구현 재량: 항목을 돌려주지 않으면 의미가 없다 |
| `Rpt.PTPLS` | bool | Reservation Report가 돌려준 Persist Through Power Loss State 필드 | Figure 394 | 구현 재량: Reservation Report가 성공하지 않은 단계에서는 의미가 없다 |
| `Rpt.RCSTS_Holds` | bool | 살펴보는 항목의 RCSTS 비트 0 | Figure 396 | 구현 재량: 항목을 돌려주지 않으면 의미가 없다 |
| `Rpt.REGCTL` | 0..65535 | Reservation Report가 돌려준 Number of Registered Controllers 필드 | Figure 394 | 구현 재량: Reservation Report가 성공하지 않은 단계에서는 의미가 없다 |
| `Rpt.RKEY` | 0..18446744073709551615 | 살펴보는 항목의 Reservation Key 필드 | Figure 396 | 구현 재량: 항목을 돌려주지 않으면 의미가 없다 |
| `Rpt.RTYPE` | ResvType | Reservation Report가 돌려준 Reservation Type 필드 | Figure 394 | 구현 재량: Reservation Report가 성공하지 않은 단계에서는 의미가 없다 |
| `Rpt.SentDwords` | 0..1048576 dwords | Reservation Report가 호스트로 전송한 양. 예약 상태 자료 구조의 처음부터 빈 곳 없이 이어진 부분만 센다 | Figure 392 | 구현 재량: Reservation Report가 성공하지 않은 단계에서는 의미가 없다 |
| `Rpt.StructDwords` | 0..1048576 dwords | Reservation Report가 만든 예약 상태 자료 구조 전체의 크기 | 6.13 | 구현 재량: Reservation Report가 성공하지 않은 단계에서는 의미가 없다 |
| `Rst.TargetAfter` | {Kept, Default, Other} | 이 단계의 리셋 처리를 마쳤을 때 살펴보는 대상의 값. Kept는 리셋 전과 같음이고 Default는 각 표의 Reset 열이 정한 리셋 값임 |  | 구현 재량: 리셋이 없는 단계에서는 의미가 없다 |
| `SC.CFS` | bool | 살펴보는 부 컨트롤러의 CSTS.CFS 비트 |  | 구현 재량: Online 상태의 값은 3.1.6절의 치명적 오류 조건이 정한다 |
| `SC.MsixTS` | 0..2047 | 살펴보는 부 컨트롤러의 MSI-X 표 크기 필드 (MSIXCAP.MXC.TS) | 2.4.2 | 구현 재량: Offline 상태에서 값을 바꾸는 시점은 구현이 정한다 |
| `SC.RDY` | bool | 살펴보는 부 컨트롤러의 CSTS.RDY 비트 |  | 구현 재량: Online 상태의 값은 그 부 컨트롤러의 CC.EN에 따라 3.1.6절이 정한다 |
| `SC.State` | ScState | 살펴보는 부 컨트롤러의 상태 | 8.5.3 | 이전 값 유지 |
| `SC.VecIsDefault` | bool | 살펴보는 MSI-X 표 항목이 기본값임 |  | 구현 재량: 사용 중인 항목의 값은 부 컨트롤러의 호스트가 정한다 |
| `SC.ViFlex` | 0..65535 | 살펴보는 부 컨트롤러에 할당된 가변 인터럽트 자원의 수 |  | 이전 값 유지 |
| `SC.VqFlex` | 0..65535 | 살펴보는 부 컨트롤러에 할당된 가변 큐 자원의 수 |  | 이전 값 유지 |
| `SQ.Head` | 0..65535 | 컨트롤러가 관리하는 제출 큐의 Head 포인터 |  | 이전 값 유지 |
| `SQ.Tail` | 0..65535 | Doorbell 대상 제출 큐의 Tail 포인터 | Figure 98 | 이전 값 유지 |
| `STR.DspecOpen` | bool | 이 단계가 끝났을 때 명령이 지정한 스트림 식별자가 열려 있음 |  | 구현 재량: 쓰기로 여닫는 시점은 자원의 상태에 따라 달라진다 |
| `STR.HostOpen` | 0..65535 | 이 단계가 끝났을 때 이 호스트가 대상 네임스페이스에 열어 둔 스트림의 수 |  | 구현 재량: 같은 호스트가 다른 컨트롤러로도 스트림을 여닫을 수 있다 |
| `STR.NSA` | 0..65535 | 이 단계가 끝났을 때 이 호스트가 대상 네임스페이스에 전용으로 할당받은 스트림 자원의 수 | Figure 519 | 구현 재량: 같은 호스트가 다른 컨트롤러로도 할당하고 해제할 수 있다 |
| `STR.NsExclusive` | 0..65535 | 대상 네임스페이스에 전용으로 할당된 모든 호스트의 스트림 자원의 수 |  | 구현 재량: 다른 호스트도 할당하고 해제할 수 있다 |
| `STR.ObsListed` | 0..65535 | Get Status가 돌려준 목록에 관찰 대상 식별자 값이 나타난 횟수 | Figure 520 | 구현 재량: 이 동작을 처리하지 않는 단계에서는 의미가 없다 |
| `STR.PooledReleased` | 0..65535 | 이 Write의 새 스트림에 자원을 주려고 NVM 서브시스템이 해제한 스트림의 수. 전용 자원이 없는 네임스페이스의 스트림만 셈 |  | `STR.PooledReleased == 0` |
| `STR.RetNSA` | 0..65535 | Streams의 Return Parameters 자료 구조의 Namespace Streams Allocated 필드 | Figure 519 | 구현 재량: 이 동작을 처리하지 않는 단계에서는 의미가 없다 |
| `STR.WriteId` | 0..65535 | 컨트롤러가 이 Write의 데이터를 연결한 스트림의 식별자. 0이면 일반 쓰기로 처리함 |  | 구현 재량: Write를 처리하지 않는 단계에서는 의미가 없다 |
| `SameHost.DirOn` | bool | 같은 Host Identifier를 쓰는 다른 컨트롤러에서 대상 네임스페이스에 Streams 지시어가 켜져 있음 |  | 구현 재량: 그런 컨트롤러가 없으면 의미가 없다 |
| `SameHost.Key` | 0..18446744073709551615 | 같은 Host Identifier를 가진 다른 컨트롤러가 이 호스트의 예약 키로 쓰는 값 |  | 구현 재량: 그런 컨트롤러가 없으면 의미가 없다 |
| `SameHost.Registered` | bool | 같은 Host Identifier를 가진 다른 컨트롤러가 이 호스트를 대상 네임스페이스의 등록자로 다룸 |  | 구현 재량: 그런 컨트롤러가 없으면 의미가 없다 |
| `San.BegunHere` | bool | 가장 최근의 Sanitize 작업을 시작한 명령을 이 컨트롤러가 받았음 |  | 이전 값 유지 |
| `San.DataByCmd` | bool | 이 단계의 Sanitize 명령 때문에 NVM 서브시스템의 사용자 데이터가 바뀜 |  | 구현 재량: 작업을 시작하는 명령은 사용자 데이터를 바꾼다 |
| `San.DataWritten` | bool | 가장 최근에 성공한 Sanitize 작업 뒤로 (한 번도 하지 않았으면 제조된 뒤로) NVM 서브시스템에서 네임스페이스의 논리 블록이 쓰이거나 PMR이 활성화된 적이 있음 | Figure 242 | 구현 재량: Write가 아닌 명령이 논리 블록을 쓴 것인지는 명령과 구현에 달렸다 |
| `San.DeallocBlocks` | 0..18446744073709551615 blocks | 이 단계에서 Sanitize 작업이 성공한 결과로 할당 해제한 논리 블록의 수 |  | 구현 재량: 작업이 성공하지 않은 단계에서는 의미가 없다 |
| `San.OldReadable` | 0..18446744073709551615 bytes | 가장 최근에 성공한 Sanitize 작업보다 먼저 기록된 사용자 데이터 가운데 이 단계가 끝났을 때 어떤 경로로든 읽어 낼 수 있는 양. 할당되지 않은 영역을 포함한 매체와 캐시와 CMB와 PMR, 그리고 NVMe-MI 같은 관리 인터페이스를 모두 센다 |  | 구현 재량: 성공한 작업이 한 번도 없으면 의미가 없다 |
| `San.OpenStreams` | 0..65535 | 이 단계가 끝났을 때 대상 네임스페이스에 모든 호스트가 열어 둔 스트림 식별자의 수. 대상 네임스페이스는 임의의 하나이므로 모든 네임스페이스에서 성립한다 |  | 구현 재량: 스트림을 여닫는 조건은 9장이 정한다 |
| `San.OutOfScopeChanged` | 0..18446744073709551615 bytes | 이 단계에서 Sanitize 작업 때문에 RPMB와 부트 파티션을 비롯해 사용자 데이터를 담지 않는 매체와 캐시에서 바뀐 양. 로그 페이지의 변경은 세지 않음 | 8.15 | 구현 재량: 작업이 없는 동안에는 의미가 없다 |
| `San.PassPattern` | 0..4294967295 | 이 단계의 패스에서 매체의 사용자 데이터 자리(보호 정보 제외)에 쓰는 32비트 패턴 |  | 구현 재량: 첫 패스의 패턴은 8.15절이 정한다 |
| `San.PassPi` | 0..18446744073709551615 | 이 단계의 패스에서 메타데이터 안의 보호 정보 자리에 쓰는 64비트 값 | Figure 484 | 구현 재량: 덮어쓰기 패스를 수행하지 않는 단계에서는 의미가 없다 |
| `San.PassesDone` | 0..31 | 이 단계가 끝났을 때까지 가장 최근의 Sanitize 작업에서 매체 전체를 덮어쓰기를 마친 횟수 |  | 구현 재량: 작업이 진행되는 속도는 구현이 정한다 |
| `San.State` | SanState | NVM 서브시스템의 Sanitize 상태 (G) |  | 이전 값 유지 |
| `San.Unrestricted` | bool | 가장 최근에 시작한 Sanitize 작업이 비제한 완료 모드로 수행됨 | 5.24 | 이전 값 유지 |
| `San.UsesAUSE` | bool | 컨트롤러가 이 명령의 처리 결과를 정할 때 Allow Unrestricted Sanitize Exit 비트를 반영함 |  | 구현 재량: 작업을 시작하는 명령에서는 반영한다 |
| `San.UsesNDAS` | bool | 컨트롤러가 이 명령의 처리 결과를 정할 때 No-Deallocate After Sanitize 비트를 반영함 |  | 구현 재량: 작업을 시작하는 명령에서는 반영한다 |
| `San.UsesOIPBP` | bool | 컨트롤러가 이 명령의 처리 결과를 정할 때 Overwrite Invert Pattern Between Passes 비트를 반영함 |  | 구현 재량: 덮어쓰기 명령에서는 반영한다 |
| `San.UsesOVRPAT` | bool | 컨트롤러가 이 명령의 처리 결과를 정할 때 Overwrite Pattern 필드를 반영함 |  | 구현 재량: 덮어쓰기 명령에서는 반영한다 |
| `San.UsesOWPASS` | bool | 컨트롤러가 이 명령의 처리 결과를 정할 때 Overwrite Pass Count 필드를 반영함 |  | 구현 재량: 덮어쓰기 명령에서는 반영한다 |
| `Sec.ObsListed` | bool | Security Receive가 돌려준 정보에 그 임의의 보안 프로토콜이 지원하는 것으로 나타나 있음 |  | 구현 재량: 보안 프로토콜 00h의 응답에서만 의미가 있다 |
| `Sh.EventAt` | 0..1099511627775 bytes | 컨트롤러가 살펴보는 큐의 EventIdx 항목을 쓰는 위치 (EventIdx 버퍼 시작에서의 오프셋) | Figure 164 | 구현 재량: 버퍼를 설정하지 않은 동안에는 의미가 없다 |
| `Sh.EventIdx` | 0..65535 | 살펴보는 큐의 EventIdx 항목에 컨트롤러가 써 둔 값. 늘 큐의 항목 수보다 작음 | Figure 166 | 구현 재량: 컨트롤러는 언제든지 이 값을 바꿀 수 있다 |
| `Sh.ReadAt` | 0..1099511627775 bytes | 컨트롤러가 살펴보는 큐의 Shadow Doorbell 항목을 읽는 위치 (Shadow Doorbell 버퍼 시작에서의 오프셋) | Figure 164 | 구현 재량: 버퍼를 설정하지 않은 동안에는 의미가 없다 |
| `St.LogChanged` | bool | 이 단계에서 Device Self-test 로그의 내용을 바꿈 | Figure 203 | 구현 재량: 시험이 진행되는 동안 로그를 갱신하는 시점은 구현이 정한다 |
| `St.NSID` | 0..4294967295 | 가장 최근에 시작한 자체 시험이 지정한 NSID. 0h는 컨트롤러만 시험하고 FFFFFFFFh는 모든 활성 네임스페이스를 포함함 | Figure 167 | 이전 값 유지 |
| `St.OptAborts` | bool | 컨트롤러가 선택에 따라 진행 중인 자체 시험을 이 단계에서 중단하기로 함 |  | 구현 재량: 중단이 선택인 상황에서 어느 쪽을 고를지는 구현이 정한다 |
| `St.Scope` | StScope | 이 명령으로 시작한 자체 시험에 포함한 대상 |  | 구현 재량: 시험을 시작하지 않은 단계에서는 의미가 없다 |
| `St.ScopeNsid` | 0..4294967295 | 이 명령으로 시작한 자체 시험에 포함한 네임스페이스의 NSID |  | 구현 재량: 네임스페이스 하나를 포함한 시험에서만 의미가 있다 |
| `St.Segment` | 1..255 | 이 단계에서 수행하는 자체 시험의 segment 번호. 멈춘 시험은 다시 시작할 segment 번호 | Figure 204 | 구현 재량: segment가 넘어가는 시점은 구현이 정한다 |
| `St.State` | StState | 이 컨트롤러가 시작한 자체 시험의 진행 상태. Device Self-test 로그의 Current Device Self-Test Operation 필드가 이 값을 나타내며 서브시스템이 한 번에 시험 하나만 지원하면 다른 컨트롤러가 시작한 시험도 그 필드에 나타남 (D) |  | 이전 값 유지 |
| `St.StopsOther` | bool | 이 단계에서 받은 명령에 따라 NVM 서브시스템의 다른 컨트롤러가 시작한 자체 시험을 중단함 |  | 구현 재량: 다른 컨트롤러가 시작한 시험이 없으면 의미가 없다 |
| `St.Suspended` | bool | 이 단계에서 진행 중인 자체 시험의 수행을 잠시 멈춤 |  | 구현 재량: 시험이 진행 중이 아닌 단계에서는 의미가 없다 |
| `Str.Byte` | 0..255 | ASCII 문자열 필드에서 살펴보는 위치의 바이트 값 |  | 없음 (항상 결정됨을 증명) |
| `Therm.ActiveCooling` | bool | 컨트롤러가 냉각 팬처럼 전력이 필요한 열 관리 수단을 쓰고 있음 |  | 구현 재량: 열 관리 수단의 사용은 구현이 정한다 |
| `Tlp.Kind` | TlpKind | 컨트롤러가 이 단계에서 보내는 TLP의 종류 |  | 구현 재량: 언제 어떤 요청을 보낼지는 구현이 정한다 |
| `Tlp.Poisoned` | bool | 컨트롤러가 이 명령 때문에 보낸 TLP에 poison 표시를 함 |  | 구현 재량: 명령의 전송 오류가 아닌 원인으로 표시하는 경우는 PCI Express 규격이 정한다 |
| `Tlp.ReadSize` | 0..4096 bytes | 컨트롤러가 보내는 읽기 요청의 요청 크기 |  | 구현 재량: 한도 안에서 나누는 크기는 구현이 정한다 |
| `Tlp.ReqFunc` | 0..255 | 컨트롤러가 보내는 요청의 Requester ID에 넣은 Function 번호 |  | 구현 재량: Phantom Function이 허용되면 빈 번호 가운데 어느 것을 쓸지는 구현이 정한다 |
| `Tlp.RxResult` | TlpRx | 컨트롤러가 받은 TLP의 처리 결과 |  | 구현 재량: 그 밖의 결함이 있는 TLP의 처리는 PCI Express 규격이 정한다 |
| `Tlp.TxPayload` | 0..4096 bytes | 컨트롤러가 보내는 TLP의 데이터 크기 |  | 구현 재량: 한도 안에서 나누는 크기는 구현이 정한다 |
| `VS.DefIndex` | 0..127 | 명령을 처리할 때 쓴 공급사 고유 정보 정의가 속한 UUID의 목록 번호. 0이면 목록에 없는 정의 |  | 구현 재량: UUID를 지정하지 않은 명령에 어느 정의를 쓸지는 공급사가 정한다 |
| `VS.Processed` | bool | 이 명령을 공급사 고유 정보로 처리함 (데이터를 돌려주는 명령이면 그 정보를 돌려줌) |  | 구현 재량: 공급사 고유 정보를 다루지 않는 명령에서는 의미가 없다 |
| `VS.UuidRejected` | bool | 컨트롤러가 UUID Index를 이유로 이 명령을 중단함 |  | 구현 재량: 공급사 고유 정보를 다루지 않는 명령에서는 의미가 없다 |
| `VWC.NsDirty` | 0..18446744073709551615 blocks | 대상 네임스페이스의 데이터와 메타데이터 가운데 휘발성 쓰기 캐시에만 있는 논리 블록의 수 |  | 구현 재량: 언제 매체에 기록할지는 구현이 정한다 |
| `Vfy.CheckedBlocks` | 0..65536 blocks | 이 Verify가 매체에서 읽거나 무결성을 검사한 논리 블록의 수 |  | 구현 재량: 오류로 끝난 명령은 일부 블록만 검사할 수 있다 |
| `WCt.Attached` | bool | 살펴보는 컨트롤러가 살펴보는 네임스페이스에 연결되어 있음. 연결과 분리와 삭제 명령은 NVM 서브시스템의 어느 컨트롤러가 받았든 이 단계의 명령으로 본다 |  | 이전 값 유지 |
| `WNS.Remains` | bool | 이 단계가 끝난 뒤 살펴보는 NSID에 네임스페이스가 할당되어 있음 |  | 구현 재량: 삭제하지 않는 단계의 값은 시작할 때의 할당 상태와 생성 결과를 따른다 |
| `WQ.CQ` | bool | 살펴보는 번호의 I/O 완료 큐가 생성되어 있음 |  | 이전 값 유지 |
| `WQ.CqList` | bool | 살펴보는 번호의 I/O 완료 큐가 PRP List로 생성되어 아직 남아 있음 |  | 이전 값 유지 |
| `WQ.SQ` | bool | 살펴보는 번호의 I/O 제출 큐가 생성되어 있음 |  | 이전 값 유지 |
| `WQ.SqList` | bool | 살펴보는 번호의 I/O 제출 큐가 PRP List로 생성되어 아직 남아 있음 |  | 이전 값 유지 |
| `Write.CwSplit` | bool | 이 Compare and Write의 비교와 쓰기 사이에 같은 블록을 바꾸는 다른 명령이 처리됨 | 6.2.1 | 구현 재량: 원자성을 보장하지 않는 크기에서는 처리 순서에 달려 있다 |
| `Write.Mixed` | bool | 이 쓰기의 블록에 다른 명령의 데이터가 섞인 결과가 매체에 남거나 다른 읽기에 보임 | 6.4.1 | 구현 재량: 원자성을 보장하지 않는 크기의 쓰기에서 섞일지는 처리 순서에 달려 있다 |
| `Write.NewBlocks` | 0..65536 blocks | 이 단계가 끝났을 때 이 Write가 지정한 블록 가운데 이 명령이 전송한 데이터로 읽히는 블록의 수 | 6.2.1 | 구현 재량: 실패한 쓰기가 남기는 데이터는 6.4절이 정한다 |
| `Write.Torn` | bool | 이 쓰기가 전원 차단이나 오류로 중단되어 일부 블록만 새 데이터가 됨 | 6.4.2 | 구현 재량: 원자성을 보장하지 않는 크기의 쓰기가 중단되었을 때의 결과는 정해져 있지 않다 |
| `Wz.App` | 0..65535 | Write Zeroes가 관찰 대상 LBA에 기록한 Application Tag 필드의 값 |  | 구현 재량: 보호 정보가 없는 네임스페이스에서는 의미가 없다 |
| `Wz.Data` | ByteFill | Write Zeroes가 관찰 대상 LBA에 기록한 데이터와 보호 정보를 뺀 메타데이터의 값 |  | 구현 재량: Write Zeroes가 성공하지 않은 단계에서는 의미가 없다 |
| `Wz.Guard` | GuardForm | Write Zeroes가 관찰 대상 LBA에 기록한 Guard 필드의 값 |  | 구현 재량: 보호 정보가 없는 네임스페이스에서는 의미가 없다 |
| `Wz.Ref` | 0..4294967295 | Write Zeroes가 관찰 대상 LBA에 기록한 Reference Tag 필드의 값 |  | 구현 재량: 유형 3에서 넣는 값은 규격이 정하지 않는다 |
| `Xfer.Dir` | DataDir | 이 단계의 명령에서 컨트롤러가 실제로 데이터를 전송한 방향 |  | 구현 재량: 같은 명령이라도 옵션에 따라 전송하지 않을 수 있다 |
| `cmd.DecodedSet` | Css | 컨트롤러가 이 단계의 명령을 해석할 때 적용한 I/O 명령 집합 |  | 구현 재량: I/O 명령이 아니면 적용할 명령 집합이 없다 |
| `cqe.AbortFailed` | bool | Abort 명령의 완료 큐 항목 Dword 0의 비트 0. 1이면 대상을 중단하지 않음 | 5.1.1 | 구현 재량: Abort를 완료하는 단계에서만 의미가 있다 |
| `cqe.AeInfo` | 0..255 | Asynchronous Event Request의 완료 항목 Dword 0에 든 이벤트 정보 (비트 15~8) | Figure 146 | 구현 재량: 이벤트를 보고하지 않는 단계에서는 의미가 없다 |
| `cqe.AeLid` | Lid | Asynchronous Event Request의 완료 항목 Dword 0에 든 로그 식별자 (비트 23~16) | Figure 146 | 구현 재량: 이벤트를 보고하지 않는 단계에서는 의미가 없다 |
| `cqe.AeType` | 0..7 | Asynchronous Event Request의 완료 항목 Dword 0에 든 이벤트 유형 (비트 2~0) | Figure 146 | 구현 재량: 이벤트를 보고하지 않는 단계에서는 의미가 없다 |
| `cqe.CQID` | 0..65535 | 완료 큐 항목을 게시한 완료 큐 번호 |  | 구현 재량: 명령이 완료되지 않은 단계에서는 의미가 없다 |
| `cqe.CRD` | 0..3 | 완료 큐 항목의 Command Retry Delay 필드 | Figure 126 | 구현 재량: 재시도 지연을 알릴지와 그 값은 구현이 정한다 |
| `cqe.DNR` | bool | 완료 큐 항목의 Do Not Retry 비트 | Figure 126 | 구현 재량: 규격이 따로 정하지 않은 오류에서 재시도가 성공할지는 구현이 판단한다 |
| `cqe.NRM` | 0..65535 | 이 명령으로 할당된 자원의 수 (완료 큐 항목 Dword 0) | Figure 330 | 구현 재량: 요청한 수보다 작거나 클 수 있다고 규격이 허용한다 |
| `cqe.NSA` | 0..65535 | Allocate Resources의 완료 큐 항목 Dword 0이 담은 할당한 자원의 수 | Figure 522 | 구현 재량: 이 동작을 처리하지 않는 단계에서는 의미가 없다 |
| `cqe.NewNSID` | 0..4294967295 | Namespace Management의 완료 큐 항목 Dword 0에 담은 생성된 NSID | Figure 271 | 구현 재량: 생성이 성공한 단계에서만 의미가 있다 |
| `cqe.P` | bool | 게시하는 완료 큐 항목의 Phase Tag | Figure 125 | 구현 재량: 항목을 게시하지 않는 단계에서는 의미가 없다 |
| `cqe.PhaseWrite` | 1..16 | 그 메모리 쓰기 가운데 Phase Tag를 바꾼 쓰기의 순번 (1부터 셈) |  | 없음 (항상 결정됨을 증명) |
| `cqe.Rsvd` | 0..4294967295 | 완료 큐 항목과 컨트롤러가 돌려주는 자료 구조의 예약된 비트와 필드 값 |  | 없음 (항상 결정됨을 증명) |
| `cqe.SCT` | 0..7 | 완료 큐 항목의 Status Code Type 필드 | Figure 127 | 구현 재량: 매체 오류가 아닌 상태의 종류는 상태 코드의 정의를 따른다 |
| `cqe.SQID` | 0..65535 | 완료 큐 항목이 가리키는 제출 큐 번호 | Figure 124 | 구현 재량: 명령이 완료되지 않은 단계에서는 의미가 없다 |
| `cqe.SqGen` | 1..4294967295 | 완료 큐 항목이 가리키는 명령이 제출된 I/O 제출 큐가 같은 번호로 몇 번째 생성된 큐인지 나타내는 순번 |  | 구현 재량: 명령이 완료되지 않은 단계에서는 의미가 없다 |
| `cqe.Writes` | 1..16 | 완료 큐 항목 하나를 호스트 메모리에 기록하는 데 쓴 메모리 쓰기의 수 |  | 구현 재량: 나누어 쓰는 방식은 구현이 정한다 |
| `cqe.status` | Status | 처리한 명령의 완료 상태 | 4.6.1 | 구현 재량: 매체 오류나 내부 오류처럼 언제든 생길 수 있는 상태가 있어 규격이 하나로 정하지 않는다 |

## 정의 규칙

모든 증명이 항상 전제하는 모델의 구조입니다. 개발 대상의 현재 출력은 제한할 수 없습니다.

| ID | 식 | 설명 |
|---|---|---|
| AX-STEP | `(cmd.op == 'None' or (Reg.Access == 'None' and Rst.Ext == 'None')) and (Rst.Ext == 'None' or Reg.Access == 'None')` | 한 단계에는 명령 처리 레지스터 접근 외부 리셋 중 하나만 일어난다 |
| AX-REG | `(Reg.Access == 'None') == (Reg.Name == 'None')` | 레지스터 접근이 있을 때만 접근 대상이 있다 |
| AX-VIA | `(Reg.Access == 'None') == (Reg.Via == 'None')` | 레지스터 접근이 있을 때만 접근 경로가 있다 |
| AX-EN | `implies(changed(CC.EN), WritesCC or (Rst.Ext != 'None' and not CC.EN)) and implies(Rst.Ext != 'None', not CC.EN)` | CC.EN은 호스트가 CC를 쓰거나 외부 리셋이 지울 때만 바뀐다 |
| AX-CMD | `implies(cmd.op != 'None', CC.EN and pre(CSTS.RDY))` | 처리되는 명령은 정의상 활성화되어 이미 준비된 컨트롤러의 명령이다. 준비되기 전의 제출은 NVME-REG-028이 금지한다 |
| AX-NSID | `(cmd.NSID == 0) == (cmd.NsidKind == 'Zero') and (cmd.NSID == 0xFFFFFFFF) == (cmd.NsidKind == 'Broadcast') and implies(cmd.NsidKind in {'Active','Inactive','Unallocated'}, 1 <= cmd.NSID <= IDC.NN) and implies(cmd.NsidKind == 'Invalid', cmd.NSID > IDC.NN)` | NSID 분류의 정의 (6.1절) |
| AX-FABSTEP | `implies(Fab.Connects, cmd.op == 'None' and Reg.Access == 'None' and Rst.Ext == 'None' and Peer.Resv == 'None' and not Resv.PeerCounts and Host.Phase == 'Other')` | Fabrics Connect 명령의 처리는 다른 명령이나 리셋이나 다른 호스트의 예약 명령과 구분되는 단계이다 |
| AX-PHASEPEER | `implies(Host.Phase != 'Other', Peer.Resv == 'None' and not Resv.PeerCounts and not San.PeerBegins)` | 호스트 소프트웨어가 초기화를 마친 단계와 다른 호스트나 컨트롤러의 명령이 처리된 단계는 서로 다르다 |
| AX-OTHERNOTICE | `implies(Resv.OtherNotifies, Peer.Resv == 'None')` | 대상 네임스페이스와 다른 네임스페이스의 예약 알림은 서로 다른 단계에서 생긴다 |
| AX-ONEEVENT | `(1 if LsiAlertDue else 0) + (1 if PLM.Event != 'None' else 0) + (1 if EG.Event != 'None' else 0) + (1 if ANA.TransitionFailed or (changed(ANA.State) and not ANA.EntryByAttach) else 0) + (1 if changed(NS.AttachedAny) or (NsChg.ByOther and NsChg.Cause != 'None') else 0) + (1 if Fw.LoadFails else 0) + (1 if pre(San.State) == 'InProgress' and San.Work != 'Running' else 0) <= 1` | 비동기 이벤트의 원인이 되는 사건은 한 단계에 하나만 일어난다 |
| AX-EVENTSTEP | `implies(LsiAlertDue or NsChg.ByOther or PLM.Event != 'None' or EG.Event != 'None' or ANA.TransitionFailed or (changed(ANA.State) and not ANA.EntryByAttach), cmd.op == 'None' and Reg.Access == 'None')` | 컨트롤러가 스스로 알아채는 사건은 명령의 처리나 레지스터 접근과 구분되는 단계에 일어난다 |
| AX-EVENTPHASE | `implies(LsiAlertDue or NsChg.ByOther or PLM.Event != 'None' or EG.Event != 'None' or ANA.TransitionFailed or changed(ANA.State) or changed(NS.AttachedAny), Host.Phase == 'Other')` | 컨트롤러가 스스로 알아채는 사건과 네임스페이스 연결의 변화는 호스트 소프트웨어가 초기화를 마친 단계와 구분되는 단계에 일어난다 |
| AX-ATTACHSTEP | `implies(changed(NS.AttachedAny), cmd.op == 'None')` | 네임스페이스의 연결 상태는 연결이나 해제를 요청한 명령이 성공으로 끝난 뒤의 단계에 바뀐다 |
| AX-DELETED | `implies(NsChg.ByOther and NsChg.Cause == 'Delete', pre(NS.AttachedHere) and not NS.AttachedAny)` | 연결되어 있던 네임스페이스를 삭제하면 그 네임스페이스는 어느 컨트롤러에도 연결되어 있지 않다 |
| AX-FVSUPPORT | `implies(FV.FID == 'HCTM', FV.Supported == FCAP.HCTM_Supported) and implies(FV.FID == 'HostId', FV.Supported == FCAP.HostId_Supported) and implies(FV.FID == 'LbaStatusInfo', FV.Supported == FCAP.LbaStatusInfo_Supported) and implies(FV.FID == 'NsWriteProtect', FV.Supported == FCAP.NsWriteProtect_Supported) and implies(FV.FID == 'PLMConfig', FV.Supported == FCAP.PLMConfig_Supported) and implies(FV.FID == 'PLMWindow', FV.Supported == FCAP.PLMWindow_Supported) and implies(FV.FID == 'RRL', FV.Supported == FCAP.RRL_Supported) and implies(FV.FID == 'ResvNotMask', FV.Supported == FCAP.ResvNotMask_Supported) and implies(FV.FID == 'ResvPersist', FV.Supported == FCAP.ResvPersist_Supported) and implies(FV.FID == 'SanitizeConfig', FV.Supported == FCAP.SanitizeConfig_Supported) and implies(FV.FID == 'Timestamp', FV.Supported == FCAP.Timestamp_Supported) and implies(FV.FID == 'VWC', FV.Supported == FCAP.VWC_Supported)` | 살펴보는 기능의 지원 여부는 그 기능의 지원 여부이다 |
| AX-FVSAVE | `implies(FV.FID == 'APST', FV.Saveable == FCAP.APST_Saveable) and implies(FV.FID == 'Arbitration', FV.Saveable == FCAP.Arbitration_Saveable) and implies(FV.FID == 'AsyncEventCfg', FV.Saveable == FCAP.AsyncEventCfg_Saveable) and implies(FV.FID == 'EnduranceEvent', FV.Saveable == FCAP.EnduranceEvent_Saveable) and implies(FV.FID == 'ErrorRecovery', FV.Saveable == FCAP.ErrorRecovery_Saveable) and implies(FV.FID == 'HCTM', FV.Saveable == FCAP.HCTM_Saveable) and implies(FV.FID == 'HostId', FV.Saveable == FCAP.HostId_Saveable) and implies(FV.FID == 'IntCoalescing', FV.Saveable == FCAP.IntCoalescing_Saveable) and implies(FV.FID == 'IntVectorCfg', FV.Saveable == FCAP.IntVectorCfg_Saveable) and implies(FV.FID == 'LbaRange', FV.Saveable == FCAP.LbaRange_Saveable) and implies(FV.FID == 'LbaStatusInfo', FV.Saveable == FCAP.LbaStatusInfo_Saveable) and implies(FV.FID == 'NOPSC', FV.Saveable == FCAP.NOPSC_Saveable) and implies(FV.FID == 'PLMConfig', FV.Saveable == FCAP.PLMConfig_Saveable) and implies(FV.FID == 'PowerMgmt', FV.Saveable == FCAP.PowerMgmt_Saveable) and implies(FV.FID == 'ResvNotMask', FV.Saveable == FCAP.ResvNotMask_Saveable) and implies(FV.FID == 'ResvPersist', FV.Saveable == FCAP.ResvPersist_Saveable) and implies(FV.FID == 'SanitizeConfig', FV.Saveable == FCAP.SanitizeConfig_Saveable) and implies(FV.FID == 'SwProgress', FV.Saveable == FCAP.SwProgress_Saveable) and implies(FV.FID == 'TempThreshold', FV.Saveable == FCAP.TempThreshold_Saveable) and implies(FV.FID == 'Timestamp', FV.Saveable == FCAP.Timestamp_Saveable) and implies(FV.FID == 'VWC', FV.Saveable == FCAP.VWC_Saveable) and implies(FV.FID == 'WriteAtomicity', FV.Saveable == FCAP.WriteAtomicity_Saveable)` | 살펴보는 기능을 저장할 수 있는지는 그 기능을 저장할 수 있는지와 같다 |
| AX-APSTENTRY | `implies(GF.APST_Entry == pre(FEAT.PowerMgmt_PS), APST.EntITPT == APST.CurITPT and APST.EntITPS == APST.CurITPS)` | 살펴보는 항목이 현재 전력 상태의 항목이면 두 신호는 같은 항목을 가리킨다 |
| AX-EGSTATE | `((EG.Event == 'SpareLow') == rise(EG.SpareIsLow)) and ((EG.Event == 'Degraded') == rise(EG.IsDegraded)) and ((EG.Event == 'ReadOnly') == (EG.RoCause == 'Fault' and pre(EG.RoCause) != 'Fault'))` | 경고는 그 상태가 새로 생긴 단계에 일어난다. 한 단계에는 한 가지 상태만 새로 생긴다 |
| AX-FWCOUNT | `Fw.Downloads == (0 if not pre(CC.EN) or pre(Rst.Ext) != 'None' or (pre(cmd.op) == 'FwCommit' and pre(cqe.status) != 'None') else (min(pre(Fw.Downloads) + 1, 65535) if pre(cmd.op) == 'FwDownload' and pre(Done) else pre(Fw.Downloads)))` | 내려받기 횟수는 성공한 Firmware Image Download마다 하나씩 늘고 리셋이나 Firmware Commit의 완료 뒤에 0부터 다시 센다 |
| AX-FWPIECES | `implies(Fw.ImageValid, pre(Fw.Pieces) > 0)` | 컨트롤러가 가진 조각이 없으면 조각들이 유효한 이미지를 이룰 수 없다 |
| AX-FWSLOT | `implies(cmd.op == 'FwCommit' and cmd.FS == LOG.FwSlot_Idx and Fw.SlotImageValid, FW.SlotValid)` | 저장된 이미지가 유효한 슬롯에는 유효한 펌웨어 리비전이 있다 |
| AX-FWRUNSLOT | `implies(LOG.FwSlot_Idx == pre(Fw.RunningSlot), FW.SlotValid)` | 실행 중인 이미지가 온 슬롯에는 유효한 펌웨어 리비전이 있다 |
| AX-FWPEER | `implies(FwPeerActs, pre(San.State) == 'Idle' and not San.PeerBegins and Rst.Ext == 'None') and implies(FwPeerActs and not Fw.PeerApplies, Fw.PeerSlot <= IDC.FRMW_Slots) and (1 if Fw.PeerActivates else 0) + (1 if Fw.PeerPending != 'None' else 0) + (1 if Fw.PeerApplies else 0) <= 1 and implies(Fw.PeerLoadFails, not Fw.PeerActivates and Fw.PeerPending == 'None') and implies(Fw.PeerActivates or Fw.PeerLoadFails or Fw.PeerApplies, not Fw.LoadFails) and implies(Fw.PeerReplaces, not Fw.PeerApplies and not (IDC.FRMW_Slot1RO and Fw.PeerSlot == 1)) and implies(Fw.PeerApplies, pre(Fw.Pending) in {'CtrlReset','Conventional'})` | 다른 컨트롤러도 이 규격을 지키므로 Sanitize 작업 중이거나 실패한 뒤 복구되기 전에는 커밋을 받아들이지 않고 있는 슬롯만 쓰며 읽기 전용 슬롯을 바꾸지 않는다. 한 단계에는 다른 컨트롤러의 커밋이나 리셋 가운데 하나만 일어나고 두 컨트롤러가 따로 이미지를 읽어 들이지 않는다. NVM Subsystem Reset은 모든 컨트롤러에 일어나므로 다른 컨트롤러에만 일어날 수 없다 |
| AX-FWPEERSAN | `implies(San.PeerBegins, pre(Fw.Pending) == 'None')` | 펌웨어 슬롯은 NVM 서브시스템의 컨트롤러가 함께 쓰므로 활성화를 기다리는 이미지가 있으면 다른 컨트롤러도 Sanitize 작업을 시작하지 못한다 |
| AX-LSIPENDING | `implies(pre(AE.Blocking) == 'LbaStatusAlert', LSI.AlertPending) and implies(AE.Watch == 'LbaStatusAlert', LSI.AlertPending == (pre(AE.Blocking) == 'LbaStatusAlert' or pre(AE.WatchRetained)))` | 지워지지 않은 LBA Status Information Alert는 보고한 뒤 로그를 읽지 않아 그 유형을 가리고 있거나 보고를 기다리며 간직된 이벤트이다 |
| AX-LSIGEN | `LSI.GenIncreased == (pre(LbaSt.NewRanges) or (pre(LSI.GenIncreased) and pre(AE.Reports) != 'LbaStatusAlert'))` | 세대 번호는 새 범위가 로그에 들어온 단계에 늘며 알림을 보내면 그때부터 다시 살펴본다 |
| AX-LSIFAILURE | `implies(LbaSt.NewFailure, LSI.ComponentFailed)` | 부품 고장이 더 생긴 단계에는 고장 난 부품이 있다 |
| AX-EGCAUSE | `implies(EG.Event == 'ReadOnly', EG.RoCause == 'Fault')` | Endurance Group의 읽기 전용 경고는 쓰기 보호 상태의 변경이 아닌 원인으로 생긴 것만 가리킨다 |
| AX-EGENTRY | `implies(EG.EntryPending, pre(EG.AddsEntry) or (pre(EG.EntryPending) and not pre(EgLogRead))) and implies(pre(CC.EN) and pre(Rst.Ext) == 'None' and (pre(EG.AddsEntry) or (pre(EG.EntryPending) and not pre(EgLogRead))), EG.EntryPending)` | Endurance Group의 항목은 추가된 뒤 그 그룹의 Endurance Group Information 로그를 RAE 0으로 읽을 때까지 집계 로그에 남는다. 리셋 뒤에도 남는지는 정하지 않았다 |
| AX-PLMENTRY | `implies(PLM.EntryPending, pre(PLM.AddsEntry) or (pre(PLM.EntryPending) and not pre(PlmLogRead))) and implies(pre(CC.EN) and pre(Rst.Ext) == 'None' and (pre(PLM.AddsEntry) or (pre(PLM.EntryPending) and not pre(PlmLogRead))), PLM.EntryPending)` | NVM Set의 항목은 추가된 뒤 그 NVM Set의 Predictable Latency Per NVM Set 로그를 RAE 0으로 읽을 때까지 집계 로그에 남는다. 리셋 뒤에도 남는지는 정하지 않았다 |
| AX-PLMAUTO | `implies(PlmAutoLeaves, pre(FEAT.PLMWindow_Window) == 'DTWIN')` | 스스로 NDWIN으로 옮겨 가는 사건은 DTWIN에 있던 NVM Set에서만 일어난다 |
| AX-SANCDW | `implies(cmd.op == 'Sanitize', cmd.NDAS == (cmd.CDW10 // 512 % 2 == 1) and cmd.AUSE == (cmd.CDW10 // 8 % 2 == 1) and (cmd.SANACT == 'ExitFailure') == (cmd.CDW10 % 8 == 1) and (cmd.SANACT == 'BlockErase') == (cmd.CDW10 % 8 == 2) and (cmd.SANACT == 'Overwrite') == (cmd.CDW10 % 8 == 3) and (cmd.SANACT == 'CryptoErase') == (cmd.CDW10 % 8 == 4))` | Sanitize 명령의 필드가 Command Dword 10에서 차지하는 자리 (Figure 334) |
| AX-SANPEERCDW | `implies(San.PeerBegins, San.PeerCDW10 % 8 in {2,3,4})` | 다른 컨트롤러가 작업을 시작한 명령의 동작은 Block Erase나 Overwrite나 Crypto Erase이다 |
| AX-SANPATTERN | `San.PrevPattern == (pre(San.PassPattern) if pre(San.PassNo) >= 1 and San.PassNo != pre(San.PassNo) else pre(San.PrevPattern)) and implies(San.PassNo >= 2, San.OVRPAT == pre(San.OVRPAT))` | 바로 앞 패스의 패턴은 컨트롤러가 마지막으로 수행한 패스에서 쓴 패턴이고 한 작업의 모든 패스는 같은 명령의 Overwrite Pattern을 쓴다 |
| AX-PSDLINK | `implies(SF.PS == PSD.Index, SF.PS_NonOp == PSD.NOPS and SF.PS_MaxPower == PSD.MaxPower) and implies(SF.APST_ITPS == PSD.Index, SF.ITPS_NonOp == PSD.NOPS)` | 요청한 상태와 자율 전환 대상이 살펴보는 전력 상태와 같은 번호이면 속성도 그 상태의 설명자와 같다 |
| AX-PSDDEFAULT | `implies(PSD.DefaultIndex == PSD.Index, PSD.DefaultNOPS == PSD.NOPS and PSD.DefaultMaxPower == PSD.MaxPower)` | 기본 전력 상태가 살펴보는 전력 상태와 같은 번호이면 속성도 그 상태의 설명자와 같다 |
| AX-APSTTARGET | `implies(APST.CurITPS == PSD.Index and APST.CurITPT > 0, PSD.NOPS)` | 8.4.2절은 자율 전환의 대상으로 비동작 전력 상태만 허용하므로 설정된 자료 구조의 대상은 비동작 상태이다 |
| AX-PWRMAX | `implies(pre(FEAT.PowerMgmt_PS) == PSD.Index, PWR.CurMaxPower == PSD.MaxPower) and implies(pre(PWR.LastOperational) == PSD.Index, PWR.LastOpMaxPower == PSD.MaxPower) and implies(not pre(PWR.NonOp), PWR.LastOpMaxPower == PWR.CurMaxPower)` | 현재 상태와 마지막 동작 상태의 최대 전력은 그 번호의 전력 상태 설명자가 알린 값이고 동작 상태에 있으면 두 값이 같다 |
| AX-TMTSECS | `implies(pre(HCTM.Action) != 'Light', Therm.Tmt1Secs == 0) and implies(pre(HCTM.Action) != 'Heavy', Therm.Tmt2Secs == 0)` | 열 관리 동작을 하지 않고 있던 단계에는 그 동작을 한 시간이 쌓이지 않는다 |
| AX-EGMEDIA | `implies(Media.RoCause == 'WriteProtection', EG.RoCause != 'Fault')` | 매체가 읽기 전용이 된 원인이 쓰기 보호뿐이면 그 매체의 어떤 Endurance Group도 다른 원인으로 읽기 전용이 되지 않았다 |
| AX-HWERRGROUP | `implies(HwErr.Detected and HwErr.Code == 'GroupWarning' and HwErr.GroupId == EG.Observed, EG.Event != 'None')` | 살펴보는 Endurance Group의 경고를 알리는 하드웨어 오류는 그 그룹에 경고가 생긴 단계에 감지된다 |
| AX-ANALOG | `implies(ANA.DescChanged or changed(ANA.GroupMembers) or changed(ANA.GroupsWithNs) or (changed(ANA.State) and pre(NS.AttachedHere) and NS.AttachedHere), ANA.LogChanged) and implies(changed(ANA.GroupMembers) and pre(ANA.GroupMembers) >= 1 and ANA.GroupMembers >= 1, ANA.DescChanged)` | 설명자의 내용이나 그룹의 구성원이나 설명자의 수나 연결된 네임스페이스의 ANA 상태가 바뀌면 ANA 로그의 내용도 바뀌고 남아 있는 그룹의 구성원이 바뀌면 그 그룹의 설명자도 바뀐다 |
| AX-FVSUPPORT2 | `implies(FV.FID == 'KATO', FV.Supported == Impl.KaSupport) and implies(FV.FID == 'HMB', FV.Supported == (IDC.HMPRE != 0))` | Keep Alive Timer와 Host Memory Buffer 기능의 지원 여부는 Keep Alive 기능의 지원 여부와 권장 버퍼 크기가 0이 아닌지와 같다 |
| AX-FVSCOPE | `implies(FV.FID in {'VWC','NumQueues','KATO','HCTM','NOPSC','LbaStatusInfo','SanitizeConfig','SwProgress'}, not FV.NsScope) and implies(FV.FID in {'ResvPersist','NsWriteProtect'}, FV.NsScope)` | 이 기능들이 컨트롤러에 적용되는지 네임스페이스마다 적용되는지는 각 기능의 절이 정한다 |
| AX-FVDEFAULT | `implies(FV.FID == 'VWC', FV.Default % 2 == (1 if FDEF.VWC_WCE else 0)) and implies(FV.FID == 'NOPSC', FV.Default % 2 == (1 if FDEF.NOPSC_NOPPME else 0)) and implies(FV.FID == 'SanitizeConfig', FV.Default % 2 == (1 if FDEF.SanitizeConfig_NODRM else 0)) and implies(FV.FID == 'LbaStatusInfo', FV.Default == LSI.LSIPI * 65536 + LSI.LSIPI)` | 기능의 기본값은 각 속성의 기본값을 정해진 비트 자리에 둔 값이다. LSIRI의 기본값은 LSIPI와 같다 |
| AX-FVNS | `implies(FvIsTarget, FV.NsResv == IDNS.RESCAP_Any)` | 살펴보는 네임스페이스가 대상 네임스페이스이면 예약을 지원하는지도 같다 |
| AX-FVNSATTACHED | `implies(FvIsTarget, FV.NsAttached == NS.AttachedHere)` | 살펴보는 네임스페이스가 대상 네임스페이스이면 이 컨트롤러에 연결되어 있는지도 같다 |
| AX-FVTARGET | `implies(FV.FID in {'ResvPersist','NsWriteProtect'} and FvIsTarget and cmd.NsidKind in {'Active','Inactive'}, cmd.NSID == FV.NSID)` | `NS` 신호와 `FEAT` 신호가 말하는 대상 네임스페이스는 명령이 NSID로 지정한 네임스페이스이다 |
| AX-SFVALUE | `implies(SetsWatched, implies(FV.FID == 'KATO', ms(SF.Value) == SF.KATO) and implies(FV.FID == 'LbaStatusInfo', SF.Value % 65536 == SF.LSIRI) and implies(FV.FID == 'NumQueues', SF.Value == SF.NCQR * 65536 + SF.NSQR) and implies(FV.FID == 'VWC', SF.Value % 2 == (1 if SF.WCE else 0)) and implies(FV.FID == 'HCTM', kelvin(SF.Value // 65536) == SF.TMT1 and kelvin(SF.Value % 65536) == SF.TMT2) and implies(FV.FID == 'NOPSC', SF.Value % 2 == (1 if SF.NOPPME else 0)) and implies(FV.FID == 'SanitizeConfig', SF.Value % 2 == (1 if SF.NODRM else 0)) and implies(FV.FID == 'SwProgress', SF.Value % 256 == SF.PBSLC) and implies(FV.FID == 'ResvPersist', SF.Value % 2 == (1 if SF.PTPL else 0)) and implies(FV.FID == 'NsWriteProtect', SF.Value % 8 == (0 if cmd.WPS == 'None' else (1 if cmd.WPS == 'Protected' else (2 if cmd.WPS == 'UntilPowerCycle' else 3)))))` | 명령이 지정한 속성을 합친 값은 각 속성을 Command Dword 11의 정해진 비트 자리에 둔 값이다 |
| AX-KARESET | `implies(FV.FID == 'KATO' and Impl.Transport != 'Fabrics', KA.AfterReset == ms(pre(FV.Saved) if FV.Saveable else FV.Default))` | Fabrics가 아니면 리셋 뒤의 Keep Alive Timeout은 저장할 수 있으면 저장 값이고 아니면 기본값이다 |
| AX-FVSAVED | `implies(not FV.HasSaved, pre(FV.Saved) == FV.Default) and implies(pre(FV.HasSaved) or (IDC.ONCS_Save and pre(cmd.op) == 'SetFeatures' and pre(cmd.FID) == FV.FID and pre(cmd.SV) and pre(Done) and pre(FvTargeted)) or (FV.FID == 'ResvPersist' and FvIsTarget and FCAP.ResvPersist_Saveable and pre(cmd.op) == 'ResvRegister' and pre(Done) and pre(cmd.CPTPL) in {'Set','Clear'}), FV.HasSaved)` | 저장한 적이 없으면 저장 값은 기본값이고 Save 비트가 1인 Set Features나 PTPL을 바꾸는 Reservation Register가 성공한 뒤에는 저장한 값이 있다 |
| AX-LBASTATE | `implies(stable(Lba.Addr) and (pre(cmd.op) in {'Read','Verify'} or pre(Lba.Deallocs) or (pre(cmd.op) in {'Write','WriteUncorrectable','WriteZeroes'} and pre(Done) and pre(IoHasLba))), Lba.IsDealloc == pre(Lba.DeallocAfter))` | 같은 블록을 이어서 살펴보면 명령을 처리하기 직전의 할당 해제 상태는 바로 앞 단계가 남긴 상태이다 |
| AX-FMTCOUNT | `implies(pre(cmd.op) == 'FormatNVM' and pre(Done) and pre(Fmt.Affects) and pre(Obs.Formats) < 4294967295, Obs.Formats > pre(Obs.Formats)) and Obs.Formats >= pre(Obs.Formats)` | 관찰 대상 네임스페이스에 적용되어 성공한 포맷의 수는 포맷이 적용될 때마다 늘고 줄지 않는다 |
| AX-FMTPROGRESS | `implies(IDNS.FPI_Supported, (Fmt.FPI > 0) == Fmt.InProgress) and implies(not IDNS.FPI_Supported, Fmt.FPI == 0)` | 포맷 진행률 표시를 지원하면 남은 비율이 0인 것은 진행 중인 포맷이 없다는 뜻이고 지원하지 않으면 값은 늘 0이다 |
| AX-FPICHANGE | `implies(NsChg.Cause == 'FPI', changed(Fmt.FPI))` | Format Progress Indicator만 바뀐 단계에서는 그 값이 바뀐 것이다 |
| AX-FMTMODIFIED | `implies(Fmt.Modified, Fmt.ParamsValid)` | 파라미터 검사를 통과하지 못한 포맷은 시작하지 않으므로 NVM의 내용을 바꾸지 않는다 |
| AX-FMTSELMS | `implies(cmd.op == 'FormatNVM' and cmd.LBAF == IDNS.FLBAS_Index, Fmt.SelMS == IDNS.MS) and implies(cmd.op == 'FormatNVM' and cmd.LBAF == 0, Fmt.SelMS == LBAF0.MS)` | 고른 LBA 형식이 현재 형식이나 형식 0이면 메타데이터 크기도 그 형식의 값이다 |
| AX-HIDFORM | `implies(HID.Form == 'Bits64', Impl.HostId64) and implies(HID.Form == 'Bits128', IDC.CTRATT_HostId128) and implies(HID.Form == 'Unset' and (Impl.HostId64 or IDC.CTRATT_HostId128), pre(FEAT.HostId_HOSTID) in {0, FDEF.HostId_HOSTID}) and implies(pre(FEAT.HostId_HOSTID) >= 18446744073709551616 and IDC.CTRATT_HostId128, HID.Form != 'Bits64')` | 지정된 식별자의 형식은 컨트롤러가 지원하는 크기이다. 지정한 적이 없으면 값은 0이거나 기본값이고 64비트로 나타낼 수 없는 값은 64비트 형식이 아니다 |
| AX-PEERCOUNTS | `implies(Peer.Resv in {'Clears','PreemptsRegs','PreemptsResv'}, Resv.PeerCounts)` | 다른 호스트의 예약 제거와 선점은 GEN을 올리는 명령이고 다른 호스트는 다른 컨트롤러로 명령을 보낸다 |
| AX-FLEXUSED | `implies(cmd.op == 'VirtMgmt' and cmd.ACT == 'ScAssign', implies(pre(PCC.VQRFAP) <= PCC.VQFRT, Flex.VqLeft <= PCC.VQFRT - pre(PCC.VQRFAP)) and implies(pre(PCC.VIRFAP) <= PCC.VIFRT, Flex.ViLeft <= PCC.VIFRT - pre(PCC.VIRFAP))) and implies(cmd.op == 'VirtMgmt' and cmd.ACT == 'PrimaryAlloc' and SC.OfThisPrimary, implies(pre(SC.VqFlex) <= PCC.VQFRT, Flex.VqLeft <= PCC.VQFRT - pre(SC.VqFlex)) and implies(pre(SC.ViFlex) <= PCC.VIFRT, Flex.ViLeft <= PCC.VIFRT - pre(SC.ViFlex)))` | 남은 가변 자원에는 대상이 아닌 컨트롤러가 이미 할당받은 자원이 들지 않는다 |
| AX-FLEXOTHERS | `implies(pre(PCC.VQRFAP) + (pre(SC.VqFlex) if SC.OfThisPrimary else 0) <= PCC.VQFRT, pre(PCC.VQRFAP) + (pre(SC.VqFlex) if SC.OfThisPrimary else 0) + Flex.VqOthers <= PCC.VQFRT) and implies(pre(PC.VqNext) + (pre(SC.VqFlex) if SC.OfThisPrimary else 0) <= PCC.VQFRT, pre(PC.VqNext) + (pre(SC.VqFlex) if SC.OfThisPrimary else 0) + Flex.VqOthers <= PCC.VQFRT) and implies(pre(PCC.VIRFAP) + (pre(SC.ViFlex) if SC.OfThisPrimary else 0) <= PCC.VIFRT, pre(PCC.VIRFAP) + (pre(SC.ViFlex) if SC.OfThisPrimary else 0) + Flex.ViOthers <= PCC.VIFRT) and implies(pre(PC.ViNext) + (pre(SC.ViFlex) if SC.OfThisPrimary else 0) <= PCC.VIFRT, pre(PC.ViNext) + (pre(SC.ViFlex) if SC.OfThisPrimary else 0) + Flex.ViOthers <= PCC.VIFRT)` | 단계를 시작할 때 다른 부 컨트롤러에 할당되어 있던 수는 앞선 단계들이 NVME-VRT-040을 지키며 할당한 결과이므로 전체의 합이 총수를 넘지 않는다 (귀납의 가정) |
| AX-ROCAUSE | `implies(Media.RoCause == 'WriteProtection', pre(NS.WPS) != 'None') and implies(pre(NS.WPS) != 'None', Media.RoCause != 'None') and implies(AE.RelCause == 'ReadOnlyByWp', Media.RoCause == 'WriteProtection') and implies(AE.RelCause == 'ReadOnlyFault', Media.RoCause == 'Fault')` | 쓰기 보호가 원인인 읽기 전용은 네임스페이스가 실제로 보호되어 있을 때의 상태이고 신뢰성 상황의 원인도 같은 원인을 말한다 |
| AX-AEROUT | `implies(not AnyReset, Host.AerOut >= pre(AER.Outstanding))` | 컨트롤러가 가지고 있는 Asynchronous Event Request는 모두 호스트가 제출하고 아직 완료를 받지 않은 것이다 |
| AX-UUIDREUSE | `implies(UuidSlotReused, Fw.ChangesBehavior)` | UUID List의 항목을 다른 유효한 UUID로 바꾸는 이미지는 호스트가 예상하지 못하는 동작 변화를 만드는 이미지의 한 예이다 |
| AX-SANMAPPED | `implies(pre(San.State) == 'InProgress', San.MappedBlocks >= pre(NS.AllocBlocks))` | NVM 서브시스템에 할당되어 있던 블록에는 대상 네임스페이스에 할당되어 있던 블록이 모두 든다 |
| AX-RAWCACHE | `implies(Raw.CacheOn, IDC.VWC_Present)` | 휘발성 쓰기 캐시가 켜져 있었으면 그 캐시가 있는 컨트롤러이다 |
| AX-IOIDLE | `implies(Host.IoOutstanding > 0, T.IoIdle == ms(0))` | 완료되지 않은 I/O 명령이 있으면 유휴 시간이 흐르지 않는다 |
| AX-MOVEDONE | `implies(pre(PWR.MoveDone), not PWR.TransitionPending)` | 가장 최근에 시작한 전력 상태 전환이 끝났으면 끝나지 않은 전환이 없다 |
| AX-SERVING | `implies(Reg.Access != 'None', PWR.Serving == 'Mmio')` | 레지스터 접근이 있는 단계에서 전력을 더 쓰는 일은 그 접근의 처리이다 |
| AX-FUSEBOTH | `implies(FusedPair and pre(Failed), not Fuse.BothRun)` | 첫 명령이 실패한 결합 명령은 두 명령을 모두 실행한 것이 아니다 |
| AX-PELCDW10 | `implies(PEL.SfIdx == 10 and cmd.op == 'SetFeatures', PEL.SfCmdDword == cmd.CDW10)` | 기록하는 Set Features 명령의 Command Dword 10은 그 명령의 값이다 |
| AX-PELTIME | `implies(pre(FEAT.Timestamp_Base) + TS.Counted < ms(281474976710656), PEL.NowTime == pre(FEAT.Timestamp_Base) + TS.Counted)` | Timestamp 기능의 형식으로 읽은 시각은 시작 값에 컨트롤러가 센 시간을 더한 값이다 |
| AX-RPMBREPLY | `implies(Host.RpmbLast == 'KeyProgram', RPMB.ReplyTo == 'KeyProgram') and implies(Host.RpmbLast == 'ReadCounter', RPMB.ReplyTo == 'ReadCounter') and implies(Host.RpmbLast == 'DataWrite', RPMB.ReplyTo == 'DataWrite') and implies(Host.RpmbLast == 'DataRead', RPMB.ReplyTo == 'DataRead') and implies(Host.RpmbLast == 'DcbWrite', RPMB.ReplyTo == 'DcbWrite') and implies(Host.RpmbLast == 'DcbRead', RPMB.ReplyTo == 'DcbRead')` | 결과 읽기를 거치지 않았으면 Security Receive가 받으려는 응답은 호스트가 바로 앞에 보낸 요청의 것이다 |
| AX-INTCAP | `implies(Impl.Transport == 'PCIe', implies(Int.Mode == 'MSIX', Impl.MSIX) and implies(Int.Mode in {'MSI1','MSIn'}, Impl.MSI) and implies(Int.Mode == 'MSIn', MC.MMC >= 1))` | 인터럽트 방식은 컨트롤러가 가진 Capability 가운데서만 설정된다. 다중 메시지 MSI는 메시지를 두 개 이상 요청하는 컨트롤러에서만 설정된다 |
| AX-INTMODE | `implies(Impl.Transport == 'PCIe', MXC.MXE == (Int.Mode == 'MSIX') and MC.MSIE == (Int.Mode in {'MSI1','MSIn'}) and implies(Int.Mode == 'MSI1', MC.MME == 0) and implies(Int.Mode == 'MSIn', MC.MME >= 1))` | 설정된 인터럽트 방식은 호스트가 써 둔 MSI-X 활성화 비트와 MSI 활성화 비트와 할당한 메시지 수가 나타내는 방식이다. 두 활성화 비트를 함께 켜는 경우는 PCI 규격이 정하지 않으므로 다루지 않는다 |
| AX-IVCQ | `implies(IV.TargetHasCq, pre(IOCQ.Count) >= 1)` | 벡터에 연결된 I/O 완료 큐가 있으면 생성되어 있는 I/O 완료 큐가 하나 이상이다 |
| AX-OPC | `implies(cmd.op in {'DeleteIOSQ','DeleteIOCQ','Abort','AER','FwCommit','SelfTest','KeepAlive','VirtMgmt','FormatNVM','Sanitize','DbBufConfig','Flush','WriteUncorrectable','WriteZeroes','Verify'}, cmd.OPC % 4 == 0) and implies(cmd.op in {'CreateIOSQ','CreateIOCQ','SetFeatures','NsMgmt','FwDownload','NsAttach','DirSend','MiSend','SecSend','Write','Compare','DSM','ResvRegister','ResvAcquire','ResvRelease'}, cmd.OPC % 4 == 1 and cmd.Xfer in {'None','ToCtrl'}) and implies(cmd.op in {'GetLogPage','Identify','GetFeatures','DirReceive','MiReceive','SecReceive','GetLbaStatus','Read','ResvReport'}, cmd.OPC % 4 == 2 and cmd.Xfer in {'None','FromCtrl'})` | 명령마다 opcode가 정해져 있고 opcode의 비트 1~0이 데이터를 전송할 수 있는 방향을 나타낸다 (Figure 141과 Figure 142와 Figure 350) |
| AX-XFERLEN | `implies(cmd.op != 'None' and cmd.Xfer != 'None', cmd.XferLen == RequestedBytes) and implies(cmd.PSDT == 'PRP', Sgl.DataLen == 0 and Sgl.BucketLen == 0)` | 명령이 요구한 전송 크기는 메모리를 오가는 데이터의 크기에 받는 버퍼의 Bit Bucket 길이를 더한 값이다. PRP로 전송하는 명령에는 SGL 서술자가 없다 |
| AX-LISTPLACE | `implies(UsesPrp, Prp2IsList == (cmd.ListPlace != 'None'))` | PRP로 전송하는 명령에는 PRP2가 PRP List를 가리킬 때만 PRP List가 있다 |
| AX-ADMINSQ | `implies(cmd.op != 'None' and cmd.SQID == 0 and AdminQ.SqPlace != 'Mixed', cmd.SqInCmb == (AdminQ.SqPlace == 'CMB'))` | Admin 제출 큐에 넣은 명령이 CMB에 있는지는 Admin 제출 큐의 위치가 정한다. 큐의 일부만 CMB에 있으면 명령의 위치에 따라 다르다 |
| AX-SQUSERS | `Q.SqUsers <= pre(IOSQ.Count)` | 완료 큐를 사용하는 제출 큐의 수는 생성되어 있는 제출 큐의 수를 넘지 않는다 |
| AX-CUTSPOWER | `implies(Host.CutsPower, pre(Host.PowerDownNext))` | 호스트가 스스로 전원을 끊는 단계보다 앞선 단계에서 이미 전원 차단이 임박해 있다 |
| AX-CFSSEEN | `Host.CfsSeen == CfsRead` | `Host.CfsSeen`의 정의. CSTS를 읽으면 그때의 CFS 값이 되고 다시 읽기 전에는 바뀌지 않는다 |
| AX-KNOWSCTRL | `implies(rise(Host.KnowsCtrl), pre(cmd.op == 'Identify' and cmd.CNS == 'Controller' and Done))` | 호스트는 Identify Controller 자료 구조를 요청한 명령이 성공한 다음에야 그 자료 구조를 읽은 상태가 된다 |
| AX-ANAPATH | `implies(FailIsAna, Fail.OtherPath == OtherUsable)` | ANA 상태 때문에 실패한 명령을 보낼 수 있는 다른 경로는 대상 네임스페이스에 접근할 수 있는 상태를 보고하는 다른 컨트롤러이다 |
| AX-FORSC | `implies(cmd.op == 'VirtMgmt' and cmd.ForSC, cmd.CntlidIsOwnSc == SC.OfThisPrimary and not cmd.CntlidIsSelf)` | 살펴보는 부 컨트롤러를 가리키는 번호가 자신의 부 컨트롤러의 번호인지는 그 부 컨트롤러가 이 주 컨트롤러에 속하는지로 정해지며 주 컨트롤러 자신의 번호는 아니다 |
| AX-WINDOWREQ | `implies(cmd.op == 'SetFeatures' and cmd.FID == 'PLMWindow' and cmd.NVMSETID == PLM.SetObserved, SF.PLM_Window == Host.WantsWindow)` | 호스트는 원하는 구간을 Predictable Latency Mode Window 기능의 Set Features로 요청한다 |
| AX-UUIDENTRY | `implies(IDC.CTRATT_UuidList and cmd.UIDX > UUIDL.LastNonzero, UUIDL.Entry == 'Zero')` | 0h가 아닌 마지막 항목보다 뒤에 있는 UUID List 항목은 모두 0h이다 |
| AX-FWIMAGE | `implies(cmd.op == 'FwDownload', Host.UpdatesBp if Host.SendsBpImage else Host.UpdatesFw) and Host.UpdatesFw == (Host.FwImages > 0)` | 부트 파티션 이미지의 조각을 보내는 동안은 부트 파티션을 갱신하는 중이고 펌웨어 이미지의 조각을 보내는 동안은 펌웨어 이미지를 갱신하는 중이다. 펌웨어 갱신은 시작한 이미지의 Firmware Commit이 완료될 때까지 이어진다 |
| AX-BPSENT | `implies(cmd.op == 'FwDownload' and Host.SendsBpImage and Fw.EarlierSent, Fw.EarlierOFST + Fw.EarlierNUMD < Host.BpSent)` | 부트 파티션 이미지에서 이미 보낸 조각은 처음부터 이어서 보낸 양 안에 들어 있다. NUMD는 0부터 세는 값이다 |
| AX-PTPLSEEN | `implies(Host.PtplSaveableSeen, FCAP.ResvPersist_Saveable)` | 호스트가 읽은 지원 능력에서 저장 가능 비트가 1이면 컨트롤러가 그 기능을 저장할 수 있다 |
| AX-HMBSAME | `implies(Host.HmbUnchanged, SF.HMB_Unmodified)` | 컨트롤러가 쓰던 영역을 바꾸지 않고 다시 제공하면 목록과 버퍼의 내용도 컨트롤러가 마지막으로 본 그대로이다 |
| AX-IOQUEUES | `implies(IDC.CNTRLTYPE == 'IO', Impl.IoQueues) and implies(IDC.CNTRLTYPE in {'Admin','Discovery'}, not Impl.IoQueues)` | I/O 큐는 I/O 컨트롤러에만 있다. Administrative 컨트롤러와 Discovery 컨트롤러에는 I/O 큐가 없다 |
| AX-EGSUPPORT | `implies(Impl.EndGroups >= 1, Impl.EgSupport)` | Endurance Group이 있으면 Endurance Group을 지원하는 것이다. 지원하더라도 아직 만들어진 그룹이 없을 수 있다 |
| AX-CHANGEDNS | `implies(Impl.AE_NsAttr, Impl.LID_ChangedNs)` | 네임스페이스 속성 변경 알림을 지원하는 컨트롤러는 Changed Namespace List 로그도 지원한다 |
| AX-VIRTROLE | `implies(Impl.VirtRole != 'None', Impl.Virt)` | 주 컨트롤러나 부 컨트롤러가 있는 NVM 서브시스템은 Virtualization Enhancements를 지원한다 |
| AX-KAPCIE | `implies(Impl.Transport == 'PCIe', not Impl.KaRequired and not Impl.KaHasMax)` | PCI Express는 Keep Alive 기능을 필수로 요구하지 않고 제한 시간의 최댓값도 정하지 않는다 |
| AX-RPMBOBS | `implies(IDC.RPMBS_Units != 0, RPMB.Obs < IDC.RPMBS_Units)` | 살펴보는 RPMB 대상은 컨트롤러가 지원하는 대상 가운데 하나이다 |
| AX-LISTADMIN | `implies(WCt.Listed and WCt.IsAdmin, cmd.ListHasAdmin)` | 살펴보는 컨트롤러가 Administrative 컨트롤러이고 목록에 있으면 목록에는 Administrative 컨트롤러가 들어 있다 |
| AX-LISTBAD | `implies(AttachTurn, AttachEntryFails == (CList.HasBad and CList.BadAt == WCt.At)) and implies(cmd.ListBad, not CList.HasBad)` | 앞선 항목이 모두 처리된 뒤 살펴보는 컨트롤러의 항목을 처리할 수 없으면 그 항목이 처음으로 처리할 수 없는 항목이다. 형식이 잘못된 목록에는 처리할 항목이 없다 |
| AX-NSFREE | `implies(WNS.Allocated and WNS.ID == 1 and IDC.NN == 1, not Ns.AnyFree)` | 유효한 NSID가 하나뿐이고 그 번호가 이미 할당되어 있으면 남은 번호가 없다 |
| AX-AEWATCH | `AE.Watch != 'None' and (AE.Kind == 'Error') == (AE.Watch in {'InvalidRegister','InvalidDoorbell','DiagFailure','PersistentInternal','TransientInternal','FwLoadError'}) and (AE.Kind == 'Smart') == (AE.Watch in {'Reliability','TempThreshold','SpareBelow'}) and (AE.Kind == 'Notice') == (AE.Watch in {'NsAttrChanged','FwActivationStarting','TelemetryChanged','AnaChange','PredLatEvent','LbaStatusAlert','EnduranceEvent'}) and (AE.Kind == 'NvmCmd') == (AE.Watch in {'ResvLogAvail','SanitizeCompleted','SanitizeUnexpectedDealloc'}) and (AE.Kind == 'Vendor') == (AE.Watch == 'VendorEvent')` | 살펴보는 이벤트와 그 유형의 관계 (Figure 146~150) |
| AX-AEOTHER | `AE.OtherRetained != AE.Watch` | 살펴보는 이벤트는 다른 이벤트로 세지 않는다 |
| AX-UNACKED | `Int.Unacked <= Int.CqUnacked` | 알려야 하는 항목은 벡터에 연결된 완료 큐의 모든 항목의 일부이다 |
| AX-ACKED | `Host.IntAcked <= Int.Unacked and Host.CqAcked <= Int.CqUnacked and Host.IntAcked <= Host.CqAcked and Int.Unacked - Host.IntAcked <= Int.CqUnacked - Host.CqAcked` | 호스트가 확인한 항목은 확인하지 않았던 항목의 일부이다 |
| AX-CFS | `implies(pre(Ctrl.SetsCfs), CSTS.CFS)` | 앞 단계에서 컨트롤러가 CSTS.CFS를 1로 했으면 이 단계에서 1로 보인다 |
| AX-SHSQ | `implies(Sh.Submits, Sh.IsSq)` | 명령을 넣는 큐는 제출 큐이다 |
| AX-NQNFORM | `(IDC.SUBNQN_Form == 'None') == (IDC.SUBNQN_Length == 0)` | 이름의 형식은 이름을 제공할 때만 있다 |
| AX-FVNONE | `implies(FV.FID == 'None', not FV.Supported)` | 기능 식별자가 아닌 값은 지원하는 기능이 될 수 없다 |
| AX-NSCHG | `implies(NsChg.Listable, NsChg.Count >= 1)` | 목록에 넣을 네임스페이스가 있으면 그 수는 1 이상이다 |
| AX-PWR | `implies(Power.Cycle, Rst.Ext == 'Subsystem')` | NVM 서브시스템에 주 전원이 들어오면 NVM Subsystem Reset이 일어난다 (7.3.1절) |
| AX-ANAGRP | `implies(ANA.GroupMembers >= 1, ANA.GroupsWithNs >= 1)` | 살펴보는 ANA Group에 연결된 네임스페이스가 있으면 그런 그룹의 수는 1 이상이다 |
| AX-ANANS | `implies(ANA.NsInGroup, ANA.GroupMembers >= 1)` | 살펴보는 네임스페이스가 그룹의 구성원이면 구성원의 수는 1 이상이다 |
| AX-XFER | `implies(cmd.op in {'DeleteIOSQ','DeleteIOCQ','Abort','AER','FwCommit','SelfTest','KeepAlive','VirtMgmt','FormatNVM','Sanitize','DbBufConfig','Flush','WriteUncorrectable','WriteZeroes','Verify'}, cmd.Xfer == 'None')` | opcode의 비트 1:0이 00b인 명령은 데이터를 전송하지 않는다 (Figure 141과 Figure 142와 Figure 350) |
| AX-CNS | `(cmd.op == 'Identify') == (cmd.CNS != 'None')` | CNS는 Identify 명령에만 있는 필드이다 |
| AX-REM | `IDNS.NPWG_RemNPWA <= IDNS.NPWA and implies(IDNS.NPWG < IDNS.NPWA, IDNS.NPWG_RemNPWA == IDNS.NPWG + 1) and IDNS.NPDG_RemNPDA <= IDNS.NPDA and implies(IDNS.NPDG < IDNS.NPDA, IDNS.NPDG_RemNPDA == IDNS.NPDG + 1) and IDNS.NOWS_RemNPWG <= IDNS.NPWG and implies(IDNS.NOWS < IDNS.NPWG, IDNS.NOWS_RemNPWG == IDNS.NOWS + 1)` | 나머지는 나누는 값보다 작고 나뉘는 값이 더 작으면 그 값 자체이다 |
| AX-NOIOB | `implies(IDNS.NOIOB != 0, 1 <= cmd.BlocksToNoiob and cmd.BlocksToNoiob <= IDNS.NOIOB)` | 다음 경계까지 남은 블록 수는 1 이상이고 경계 간격 이하이다 |
| AX-NSOP | `(cmd.op == 'NsMgmt') == (cmd.NsOp != 'None')` | 동작 선택은 Namespace Management 명령에만 있는 필드이다 |
| AX-STONE | `implies(St.OtherEnds, St.OthersRun) and implies(IDC.DSTO_One and St.OthersRun, not StActive) and implies(St.PeerAborts, IDC.DSTO_One and StActive)` | 서브시스템이 한 번에 시험 하나만 지원하면 두 컨트롤러의 시험이 함께 진행되지 않으며 다른 컨트롤러의 중단 명령은 그런 서브시스템에서만 이 컨트롤러의 시험에 미친다 |
| AX-SWPHASE | `implies(Host.Phase != 'Other', pre(CC.EN) and pre(CSTS.RDY) and Rst.Ext == 'None' and Host.OthersOutstanding == 0)` | 초기화를 마친 단계의 정의. 컨트롤러가 이미 켜져 있고 외부 리셋과 다른 미완료 명령이 없어 호스트가 명령을 보낼 수 있다 |
| AX-QMADE | `implies(pre(IOSQ.Count) > 0 or pre(IOCQ.Count) > 0, NQ.EverCreated)` | 생성되어 있는 I/O 큐가 있으면 큐를 만든 적이 있다 |
| AX-HOSTIDSIZE | `implies(Impl.HostId64, Subsys.HostId64) and implies(IDC.CTRATT_HostId128, Subsys.HostId128)` | 이 컨트롤러가 지원하는 식별자 크기는 NVM 서브시스템이 지원하는 크기이다 |
| AX-FLEXLEFT | `Flex.VqLeft <= PCC.VQFRT and Flex.ViLeft <= PCC.VIFRT` | 남은 가변 자원은 가변 자원 전체의 일부이다 |
| AX-LASTFAILED | `implies(SanHasFailed, San.LastFailed)` | 실패하고 아직 복구되지 않은 작업은 가장 최근의 Sanitize 작업이다 |
| AX-NSCNT | `Ctrl.AttachedNs <= Subsys.NsCount and implies(Obs.Attached, Obs.Allocated and Ctrl.AttachedNs >= 1) and implies(Obs.Allocated, Subsys.NsCount >= 1)` | 연결된 네임스페이스는 할당된 네임스페이스의 일부이다 |
| AX-NSNAMED | `implies(cmd.NsidKind == 'Active', Ctrl.AttachedNs >= 1) and implies(cmd.NsidKind == 'Inactive', Subsys.NsCount >= 1)` | 명령이 가리키는 할당되거나 연결된 네임스페이스는 그 수에 포함된다 |
| AX-LBAHIST | `implies(Lba.LastWriteUnc, not Lba.Rewritten) and implies(Lba.Redetected, Lba.Rewritten and Lba.PuKind != 'None')` | 마지막 기록이 Write Uncorrectable이면 성공적으로 다시 기록된 것이 아니고 새로 발견된 LBA는 복구할 수 없는 종류에 속한다 |
| AX-DEALLOCREAD | `implies(Lba.ReadBefore, implies(IDNS.DLFEAT_ReadValue == 'Zeroes', Lba.PrevValue == 'Zeroes') and implies(IDNS.DLFEAT_ReadValue == 'Ones', Lba.PrevValue == 'Ones') and implies(IDNS.DLFEAT_ReadValue == 'NotReported', Lba.PrevValue != 'Other') and implies(Impl.DeallocZeroes, Lba.PrevValue == 'Zeroes'))` | 앞서 할당 해제된 블록을 읽은 결과도 DLFEAT가 알린 값이었다 |
| AX-HITSLBA | `implies(IoHasLba and Lba.IsDealloc, cmd.HitsDealloc)` | 범위 안의 관찰 대상 LBA가 할당 해제된 블록이면 명령의 범위에 할당 해제된 블록이 있는 것이다 |
| AX-DLFEAT | `implies(IDNS.DLFEAT_ReadValue == 'Zeroes', Impl.DeallocZeroes) and implies(IDNS.DLFEAT_ReadValue == 'Ones', not Impl.DeallocZeroes)` | DLFEAT가 알리는 값은 구현이 지원하는 동작과 맞는다 |
| AX-WZDEALLOC | `implies(Lba.WzLast and Lba.IsDealloc, Impl.DeallocZeroes)` | 0h로 읽게 할 수 없는 네임스페이스에서는 Write Zeroes가 블록을 할당 해제하지 않았다 (NVME-IOD-029) |
| AX-ADWRITES | `implies(cmd.op == 'DSM' and cmd.AD, cmd.WritesMedia)` | 할당 해제를 요청하는 Dataset Management 명령은 매체를 바꾸려는 명령이다 |
| AX-DIRPEERS | `implies(DIR.PeerSetsAll and SameHost.SetsDir, SameHost.NewDirOn == DIR.PeerAllOn)` | 한 단계에는 다른 컨트롤러의 명령 하나만 사용 상태를 바꾼다 |
| AX-STRON | `STR.Enabled == pre(DIR.StreamsOn)` | 명령을 보낼 때 호스트가 아는 Streams 사용 상태는 앞 단계가 끝났을 때의 상태이다 |
| AX-SAMEHOST | `implies(SameHost.Enabled, SameHost.Exists)` | 활성화된 다른 컨트롤러도 연결된 다른 컨트롤러이다 |
| AX-STROBS | `implies(STR.Grantable > 0, STR.SubsysAvail > 0)` | 전용으로 할당할 자원은 아직 할당되지 않은 NVM 서브시스템 자원에서 나온다 |
| AX-RPMBFIN | `implies(RPMB.Media != 'Ok', RPMB.OpFinished)` | 매체 기록의 실패도 요청의 처리가 끝난 것이다 |
| AX-SAMEDROPS | `implies(SameHost.DropsReg, SameHost.Exists and pre(FEAT.HostId_HOSTID) != 0 and PeerStep and Peer.Resv == 'None' and not Peer.ZeroIdRegs and pre(Resv.HostRegistered) and Resv.PeerCounts and not (pre(Resv.HostHolds) and pre(Resv.Type) in {'WE','EA','WERO','EARO'}))` | 한 단계에는 다른 컨트롤러의 예약 명령 하나만 처리되며 유일한 보유자가 자기 키로 요청한 선점은 등록을 지우지 않고 예약을 새로 만든다 |
| AX-PEERRESV | `implies(Peer.Resv == 'Acquires', pre(Resv.Type) == 'None') and implies(Peer.Resv in {'Acquires','PreemptsResv'}, Peer.RTYPE != 'None') and implies(Peer.Resv in {'Releases','PreemptsResv'}, pre(Resv.Type) != 'None')` | 예약은 없을 때만 새로 얻을 수 있고 있을 때만 해제하거나 빼앗을 수 있다 |
| AX-PEERHOLD | `implies(pre(Resv.HostHolds) and pre(Resv.Type) in {'WE','EA','WERO','EARO'}, Peer.Resv != 'Releases' and implies(Peer.Resv == 'PreemptsRegs', not Peer.HitsUs) and implies(Peer.Resv == 'PreemptsResv', Peer.HitsUs))` | 이 호스트가 유일한 보유자이면 다른 호스트는 예약을 해제할 수 없고 이 호스트의 키를 지정한 선점만 예약을 빼앗는다 |
| AX-HITS | `Peer.PrkeyHits <= pre(Resv.OtherRegs)` | PRKEY와 키가 같은 다른 등록자는 다른 등록자 전체의 일부이다 |
| AX-NEWHOST | `implies(NewHost.Holds, NewHost.Registered and pre(Resv.Type) in {'WE','EA','WERO','EARO'} and not pre(Resv.HostHolds)) and implies(pre(Resv.OtherRegs) == 0, not NewHost.Registered)` | 새로 연관된 호스트는 이전 호스트와 다른 호스트이므로 이미 등록했다면 다른 등록자에 포함되고 유일한 보유자가 둘일 수 없다 |
| AX-SANPEER | `implies(San.PeerBegins, pre(San.State) != 'InProgress' and Rst.Ext == 'None')` | 다른 컨트롤러가 작업을 시작하는 단계는 리셋과 구분되고 진행 중인 작업이 없을 때만 일어난다 |
| AX-SANPEERCMD | `implies(San.PeerBegins, cmd.op == 'None' and Reg.Access == 'None')` | 다른 컨트롤러가 받은 명령의 처리는 이 컨트롤러의 명령이나 레지스터 접근과 구분되는 단계이다 |
| AX-SANWORK | `implies(San.Work == 'Failed', San.ExtraLeft == 0)` | 추가 매체 변경은 사용자 데이터를 바꾸는 부분이 실패하지 않은 작업에만 딸린다 |
| AX-SANEXTRA | `implies(San.ExtraLeft > 0, San.ReqNDAS and IDC.SANICAP_NODMMAS == 'Modified')` | 추가 매체 변경은 NODMMAS가 10b이고 No-Deallocate After Sanitize를 요청한 작업에만 딸린다 |
| AX-SANPASS | `implies(San.PassNo >= 1, pre(San.State) == 'InProgress' and San.IsOverwrite and San.PassNo <= San.PassCount)` | 덮어쓰기 패스는 덮어쓰기 방식의 작업이 진행 중일 때에만 수행하며 패스의 순번은 전체 패스 수를 넘지 않는다 |
| AX-ANASEEN | `implies(not AnaLogRead and not pre(AnaError), stable(Host.AnaSeen))` | `Host.AnaSeen`은 마지막으로 알게 된 상태이므로 로그를 읽거나 ANA 상태 코드를 받지 않은 단계에서는 바뀌지 않는다 |
| AX-ANANOTICE | `Host.AnaNoticeOpen == (pre(AE.Reports) == 'AnaChange' or (pre(Host.AnaNoticeOpen) and not AnaLogRead))` | `Host.AnaNoticeOpen`의 정의. 알림을 받으면 참이 되고 ANA 로그 읽기가 성공하면 거짓이 된다 |
| AX-ANARETRY | `Host.AnaRetryOpen == (AnaRetryFailed or (pre(Host.AnaRetryOpen) and Path.LogsRead < Path.Count))` | `Host.AnaRetryOpen`의 정의. 재시도가 오류로 끝나면 참이 되고 모든 컨트롤러의 로그 읽기가 끝나면 거짓이 된다 |
| AX-ANAREAD | `(Path.LogsRead == 0) if AnaRetryFailed else (Path.LogsRead >= pre(Path.LogsRead))` | `Path.LogsRead`는 재시도가 오류로 끝날 때마다 0부터 다시 센다 |
| AX-ATTACHED | `implies(NS.AttachedHere, NS.AttachedAny)` | 이 컨트롤러에 연결된 네임스페이스는 컨트롤러 하나 이상에 연결되어 있다 |
| AX-UUIDOP | `implies(Op.SelectsUuid, Impl.AnyUuidSel)` | UUID 선택을 지원하는 명령이 하나라도 있으면 Impl.AnyUuidSel이 참이다 |
| AX-UUIDCMD | `implies(cmd.AsksVs, cmd.op in {'GetLogPage','Identify','GetFeatures','SetFeatures'})` | UUID Index 필드가 있는 명령은 네 가지이다 |
| AX-UUIDLIST | `(FwOld.Uuid != 0) == (UUIDL.Slot <= FwOld.UuidCount) and (FwNew.Uuid != 0) == (UUIDL.Slot <= FwNew.UuidCount)` | UUID List는 0h가 아닌 항목들 뒤에 0h 항목이 오는 목록이다 (8.24.2절) |
| AX-UUIDADD | `implies(FwNew.SlotIsAdded, UuidIsValid and FwNew.Uuid != FwOld.Uuid)` | 이전 이미지에서 지원하지 않던 유효한 UUID는 이전 이미지의 같은 항목과 값이 다르다 |
| AX-LSIRI | `Host.LsiriRead == (not AnyReset and LsiriWasRead)` | `Host.LsiriRead`의 정의. 기능 15h를 성공으로 읽으면 참이 되고 리셋이 일어나면 거짓이 된다 |
| AX-LSINEWER | `Host.LsiNewer == (LsiGenDiffers or (pre(Host.LsiNewer) and not pre(ReadsLbaStatusLog and Done and not cmd.RAE)))` | `Host.LsiNewer`의 정의. RAE를 0으로 둔 읽기가 끝날 때마다 새로 정해지고 다음 읽기까지 유지된다 |
| AX-LSIALERT | `Host.LsiAlertOpen == (pre(AE.Reports) == 'LbaStatusAlert' or (pre(Host.LsiAlertOpen) and not pre(Host.LsiDone)))` | `Host.LsiAlertOpen`의 정의. 알림을 받으면 참이 되고 로그의 처리를 마치면 거짓이 된다 |
| AX-QREPAIR | `Host.QRepair == ('Normal' if AnyReset else ('Delete' if pre(Q.Compromised) else ('Create' if BadQDeleted else ('Normal' if BadQRebuilt else pre(Host.QRepair)))))` | `Host.QRepair`의 정의. 손상이 생기면 삭제 단계가 되고 삭제가 성공하면 생성 단계가 되며 생성이 성공하거나 리셋이 일어나면 정상 단계가 된다 |
| AX-REINIT | `Host.ReinitLeft == ((pre(Host.CfsSeen) and AnyReset) or (pre(Host.ReinitLeft) and not rise(CC.EN)))` | `Host.ReinitLeft`의 정의. 치명적 오류를 본 뒤 리셋이 일어나면 참이 되고 CC.EN을 다시 1로 쓰면 거짓이 된다 |
| AX-ADMINDUE | `Host.AdminResetDue == ((pre(Host.AdminResetDue) or pre(Admin.Serious)) and not AnyReset)` | `Host.AdminResetDue`의 정의. 심각한 오류가 생기면 참이 되고 Controller Level Reset이 일어나면 거짓이 된다 |
| AX-CFSREAD | `Host.CfsConsulted == (CfsCheckNeeded and (pre(Host.CfsConsulted) or pre(CfsCheckNeeded and Reg.Access == 'Read' and Reg.Name == 'CSTS')))` | `Host.CfsConsulted`의 정의. 시간 초과나 되풀이되는 오류가 있는 동안 CSTS를 읽으면 참이 된다 |

## 정의식

| 이름 | 식 | 설명 |
|---|---|---|
| `APST.AutoSwitch` | `changed(FEAT.PowerMgmt_PS) and PWR.NonOp and not SetsPower and not AnyReset` | 컨트롤러가 이 단계에서 스스로 비동작 전력 상태로 옮김 |
| `AcqCmd` | `cmd.op == 'ResvAcquire' and cmd.NsidKind == 'Active'` | 대상 네임스페이스에 보낸 Reservation Acquire |
| `AddrInCmb` | `CMBMSC.CBA <= Addr.Host < CMBMSC.CBA + CMB.Size` | 호스트가 준 주소가 CMB의 컨트롤러 주소 범위 안에 있음 |
| `AddrInPmr` | `PMRMSC.CBA <= Addr.Host < PMRMSC.CBA + PMR.Size` | 호스트가 준 주소가 PMR의 컨트롤러 주소 범위 안에 있음 |
| `AdminNeedsAer` | `IDC.LPA_Telemetry or IDC.OACS_Firmware or Impl.SmartCritWarn` | Telemetry 로그나 Firmware Commit이나 SMART의 Critical Warning을 지원하여 비동기 이벤트가 필요함 |
| `AdminQ.InCmb` | `AdminQ.SqPlace in {'CMB','Mixed'} or AdminQ.CqPlace in {'CMB','Mixed'}` | Admin 제출 큐나 Admin 완료 큐가 CMB에 있음 |
| `AeClearsBlocking` | `AeLogRead and ((pre(AE.Blocking) in {'InvalidRegister','InvalidDoorbell','DiagFailure','PersistentInternal','TransientInternal','FwLoadError'} and cmd.LID == 'Error') or (pre(AE.Blocking) in {'Reliability','TempThreshold','SpareBelow'} and cmd.LID == 'Smart') or (pre(AE.Blocking) == 'NsAttrChanged' and cmd.LID == 'ChangedNs') or (pre(AE.Blocking) == 'FwActivationStarting' and cmd.LID == 'FwSlot') or (pre(AE.Blocking) == 'TelemetryChanged' and cmd.LID == 'TelemetryCtrl') or (pre(AE.Blocking) == 'AnaChange' and cmd.LID == 'ANA') or (pre(AE.Blocking) == 'PredLatEvent' and cmd.LID == 'PredLatEvent') or (pre(AE.Blocking) == 'LbaStatusAlert' and cmd.LID == 'LbaStatus') or (pre(AE.Blocking) == 'EnduranceEvent' and cmd.LID == 'EnduranceEvent') or (pre(AE.Blocking) == 'ResvLogAvail' and cmd.LID == 'ResvNotification') or (pre(AE.Blocking) in {'SanitizeCompleted','SanitizeUnexpectedDealloc'} and cmd.LID == 'SanitizeStatus') or (pre(AE.Blocking) == 'VendorEvent' and cmd.LID == 'VendorLid'))` | 유형을 가리고 있는 이벤트의 로그를 읽어 그 이벤트를 지움 |
| `AeClearsWatch` | `pre(AE.WatchRetained) and AeLogRead and AE.Raised != AE.Watch and ((AE.Watch in {'InvalidRegister','InvalidDoorbell','DiagFailure','PersistentInternal','TransientInternal','FwLoadError'} and cmd.LID == 'Error') or (AE.Watch in {'Reliability','TempThreshold','SpareBelow'} and cmd.LID == 'Smart') or (AE.Watch == 'NsAttrChanged' and cmd.LID == 'ChangedNs') or (AE.Watch == 'FwActivationStarting' and cmd.LID == 'FwSlot') or (AE.Watch == 'TelemetryChanged' and cmd.LID == 'TelemetryCtrl') or (AE.Watch == 'AnaChange' and cmd.LID == 'ANA') or (AE.Watch == 'PredLatEvent' and cmd.LID == 'PredLatEvent') or (AE.Watch == 'LbaStatusAlert' and cmd.LID == 'LbaStatus') or (AE.Watch == 'EnduranceEvent' and cmd.LID == 'EnduranceEvent') or (AE.Watch == 'ResvLogAvail' and cmd.LID == 'ResvNotification') or (AE.Watch in {'SanitizeCompleted','SanitizeUnexpectedDealloc'} and cmd.LID == 'SanitizeStatus') or (AE.Watch == 'VendorEvent' and cmd.LID == 'VendorLid'))` | 간직해 둔 이벤트의 로그를 읽어 보고하기 전에 그 이벤트를 지움. 읽는 단계에 새로 생긴 이벤트는 지우지 않음 |
| `AeLogRead` | `cmd.op == 'GetLogPage' and Done and not cmd.RAE` | 이벤트를 지우는 로그 읽기가 성공함 |
| `AeOn` | `(pre(FEAT.AsyncEventCfg_NsAttrChanged) if AE.Watch == 'NsAttrChanged' else (pre(FEAT.AsyncEventCfg_FwActivationStarting) if AE.Watch == 'FwActivationStarting' else (pre(FEAT.AsyncEventCfg_TelemetryChanged) if AE.Watch == 'TelemetryChanged' else (pre(FEAT.AsyncEventCfg_AnaChange) if AE.Watch == 'AnaChange' else (pre(FEAT.AsyncEventCfg_PredLatEvent) if AE.Watch == 'PredLatEvent' else (pre(FEAT.AsyncEventCfg_LbaStatusAlert) if AE.Watch == 'LbaStatusAlert' else (pre(FEAT.AsyncEventCfg_EnduranceEvent) if AE.Watch == 'EnduranceEvent' else AE.Enabled)))))))` | 살펴보는 이벤트의 보고가 켜져 있음. 알림 이벤트는 Asynchronous Event Configuration 기능의 해당 비트가 정함 (5.21.1.11절) |
| `AeOtherCause` | `LsiAlertDue or PLM.Event != 'None' or EG.Event != 'None' or ANA.TransitionFailed or (changed(ANA.State) and not ANA.EntryByAttach) or changed(NS.AttachedAny) or (NsChg.ByOther and NsChg.Cause != 'None') or Fw.LoadFails` | 이 단계에 펌웨어 활성화의 시작이 아닌 다른 비동기 이벤트의 원인(LBA 상태나 예측 지연이나 Endurance Group이나 ANA의 변화나 네임스페이스 연결의 변화나 펌웨어 이미지의 적재 실패)이 일어남 |
| `AeReportsHere` | `(AE.Kind == 'Error' and AE.Reports in {'InvalidRegister','InvalidDoorbell','DiagFailure','PersistentInternal','TransientInternal','FwLoadError'}) or (AE.Kind == 'Smart' and AE.Reports in {'Reliability','TempThreshold','SpareBelow'}) or (AE.Kind == 'Notice' and AE.Reports in {'NsAttrChanged','FwActivationStarting','TelemetryChanged','AnaChange','PredLatEvent','LbaStatusAlert','EnduranceEvent'}) or (AE.Kind == 'NvmCmd' and AE.Reports in {'ResvLogAvail','SanitizeCompleted','SanitizeUnexpectedDealloc'}) or (AE.Kind == 'Vendor' and AE.Reports == 'VendorEvent')` | 이 단계에 보고한 이벤트가 살펴보는 유형임 |
| `AerAccepted` | `cmd.op == 'AER' and cqe.status in {'None','Success'}` | Asynchronous Event Request가 오류 없이 받아들여짐 (이벤트가 있으면 바로 완료되고 없으면 남는다) |
| `AerRoom` | `pre(AER.Outstanding) > 0` | 이벤트를 보고할 요청이 남아 있음 |
| `AllocatesFlex` | `cmd.op == 'VirtMgmt' and cmd.ACT in {'PrimaryAlloc','ScAssign'}` | 주 컨트롤러나 부 컨트롤러에 가변 자원을 할당하는 Virtualization Management |
| `AllocatesStreams` | `cmd.op == 'DirReceive' and cmd.DTYPE == 'Streams' and cmd.DOPER == 3` | 스트림 자원을 할당하는 Directive Receive (동작 03h) |
| `AmsValid` | `CC.AMS == 'RR' or (CC.AMS == 'WRR' and CAP.AMS_WRR) or (CC.AMS == 'Vendor' and CAP.AMS_VS)` | 중재 방식이 지원되는 값임 |
| `AnaAimed` | `AnaGated or (cmd.NsidKind == 'Active' and cmd.op in {'SetFeatures','GetFeatures'})` | 연결된 네임스페이스를 지정한 명령 (ANA 상태 때문에 실패하지 않는 Identify와 Get Log Page 제외) |
| `AnaAllRead` | `(AnaLogRead or Path.OtherLogRead) and not Host.AnaNoticeOpen and not Host.AnaRetryOpen` | 직전 단계의 읽기로 새 ANA 상태를 확인하는 데 필요한 ANA 로그를 모두 읽음 |
| `AnaError` | `cqe.status in {'AnaInaccessible','AnaPersistentLoss','AnaTransition'}` | 명령이 ANA 상태 때문에 실패함 |
| `AnaFidBlocked` | `cmd.NsidKind in {'Active','Broadcast'} and cmd.FID in {'LbaRange','ErrorRecovery','WriteAtomicity','ResvNotMask','ResvPersist'}` | 접근할 수 없는 ANA 상태에서 쓸 수 없는 기능(03h, 05h, 0Ah, 82h, 83h)을 네임스페이스에 대해 지정함 |
| `AnaGated` | `cmd.NsidKind == 'Active' and (IsIO or cmd.op in {'NsMgmt','SelfTest','NsAttach','DirSend','DirReceive','VendorAdmin','FormatNVM','SecSend','SecReceive','GetLbaStatus'})` | 연결된 네임스페이스를 지정하며 Figure 498에 따로 정해지지 않은 명령 |
| `AnaHidden` | `IDC.CMIC_ANA and ANA.State in {'Inaccessible','PersistentLoss'}` | ANA 보고를 지원하는 컨트롤러에서 대상 네임스페이스가 ANA Inaccessible 또는 Persistent Loss 상태임 |
| `AnaInacc` | `IDC.CMIC_ANA and ANA.State == 'Inaccessible'` | ANA를 보고하는 컨트롤러와 대상 네임스페이스의 관계가 ANA Inaccessible 상태임 |
| `AnaLogRead` | `pre(cmd.op) == 'GetLogPage' and pre(cmd.LID) == 'ANA' and pre(cqe.status) == 'Success'` | 직전 단계에서 ANA 로그 읽기가 성공함 |
| `AnaLost` | `IDC.CMIC_ANA and ANA.State == 'PersistentLoss'` | ANA를 보고하는 컨트롤러와 대상 네임스페이스의 관계가 ANA Persistent Loss 상태임 |
| `AnaMoving` | `IDC.CMIC_ANA and ANA.State == 'Change'` | ANA를 보고하는 컨트롤러와 대상 네임스페이스의 관계가 ANA Change 상태임 |
| `AnaReportable` | `ANA.State == 'Optimized' or (ANA.State == 'NonOptimized' and IDC.ANACAP_NonOptimized) or (ANA.State == 'Inaccessible' and IDC.ANACAP_Inaccessible) or (ANA.State == 'PersistentLoss' and IDC.ANACAP_PersistentLoss)` | 현재 ANA 상태가 컨트롤러가 보고할 수 있는 상태임 (보이지 않아도 되는 Change 제외) |
| `AnaRetryFailed` | `pre(Host.IsAnaRetry) and pre(cqe.status) not in {'None','Success'}` | ANA 상태 때문에 다시 보낸 명령이 직전 단계에 오류로 끝남 |
| `AnaWindow` | `T.SinceAnaFail < ms(1000 * IDC.ANATT)` | 처음 실패한 뒤 지난 시간이 ANATT보다 짧음 |
| `AnyReset` | `CtrlReset or Rst.Ext != 'None'` | Controller Level Reset |
| `AnySanitizeType` | `IDC.SANICAP_Crypto or IDC.SANICAP_Block or IDC.SANICAP_Overwrite` | SANICAP 비트 2:0이 0이 아님 |
| `AttachEntryFails` | `WCt.IsAdmin or (cmd.AttachSel == 'Attach' and (pre(WCt.Attached) or AttachPrivate or WCt.AnaBlocks)) or (cmd.AttachSel == 'Detach' and not pre(WCt.Attached))` | 살펴보는 컨트롤러의 항목을 처리할 수 없음 |
| `AttachEntryStatus` | `cqe.status in {'NsAlreadyAttached','NsIsPrivate','NsNotAttached','AnaAttachFailed'}` | 목록의 어느 항목에서 연결이나 분리에 실패했음을 알리는 상태 |
| `AttachPrivate` | `not WNS.Shared and WNS.AttachedElse` | 살펴보는 네임스페이스가 private이고 이미 다른 컨트롤러에 연결되어 있음 |
| `AttachTurn` | `cmd.op == 'NsAttach' and cmd.NSID == WNS.ID and WCt.Listed and not (CList.HasBad and CList.BadAt < WCt.At) and not cmd.ListBad` | Namespace Attachment 명령이 앞선 항목에서 실패하지 않고 살펴보는 컨트롤러의 항목을 처리할 차례가 됨 |
| `BadQDeleted` | `pre(Host.QRepair) == 'Delete' and pre(Host.DeletesBadQ) and pre(cmd.op) in {'DeleteIOSQ','DeleteIOCQ'} and pre(cqe.status) == 'Success'` | 직전 단계에 손상된 큐의 삭제가 성공함 |
| `BadQRebuilt` | `pre(Host.QRepair) == 'Create' and pre(Host.CreatesBadQ) and pre(cmd.op) in {'CreateIOSQ','CreateIOCQ'} and pre(cqe.status) == 'Success'` | 직전 단계에 삭제한 큐의 다시 생성이 성공함 |
| `BreaksDeallocAdvice` | `(Deallocates and IDNS.NSFEAT_OPTPERF and (RNG.Len_RemNPDG != 0 or RNG.SLBA_RemNPDA != 0)) or (Deallocates and StreamRange and STR.SgsBlocks != 0 and (RNG.Len_RemSGS != 0 or RNG.SLBA_RemSGS != 0))` | 할당 해제 명령의 범위가 권장 크기나 정렬을 어김 |
| `BreaksIoAdvice` | `(WritesLba and IDNS.NSFEAT_OPTPERF and (cmd.Len_RemNPWG != 0 or cmd.SLBA_RemNPWA != 0)) or (StreamWrite and STR.SWS != 0 and cmd.Len_RemSWS != 0) or (LbaRangeOp and IDNS.NOIOB != 0 and cmd.NLB + 1 > cmd.BlocksToNoiob)` | 읽기나 쓰기 명령이 권장 크기나 정렬이나 최적 I/O 경계를 어김 |
| `BroadcastUnsupported` | `cmd.op in {'NsAttach','GetLbaStatus'} or (StdIO and cmd.op != 'Flush')` | NSID FFFFFFFFh를 지원하지 않는 명령 (Figure 141과 142와 350) |
| `CacheOn` | `IDC.VWC_Present and pre(FEAT.VWC_WCE)` | 휘발성 쓰기 캐시가 있고 켜져 있음 |
| `CapturesTelemetry` | `ReadsLog and cmd.LID == 'TelemetryHost' and cmd.CreateTelemetry` | 새 캡처를 요청하는 Telemetry Host-Initiated 로그 요청 |
| `CfsCheckNeeded` | `Host.TimeoutSeen or Host.ErrorRun >= Host.ErrorRunLimit` | 호스트가 시간 초과나 되풀이되는 오류를 겪음 |
| `CfsRead` | `pre(CSTS.CFS) if pre(Reg.Access == 'Read' and Reg.Name == 'CSTS') else pre(Host.CfsSeen)` | 호스트가 이 단계 전에 마지막으로 읽은 CSTS.CFS가 1이었음 |
| `ChecksPi` | `cmd.op in {'Read','Compare','Verify'} or (cmd.op == 'Write' and not cmd.PRACT)` | 매체나 호스트에서 온 보호 정보를 다루는 명령 |
| `ChecksRef` | `cmd.op in {'Read','Write','Compare','Verify'} and cmd.PRCHK_Ref` | 참조 태그 검사를 요청한 명령 |
| `CmbBaseValid` | `CMBMSC.CBA + CMB.Size <= 0x10000000000000000 and (not PMR.SpaceOn or RangesDisjoint)` | CMB 시작 주소가 유효함 |
| `CmdErrorOnly` | `pre(cqe.status) not in {'None','Success'} and not pre(Q.Compromised) and not pre(Admin.Serious) and not pre(Ctrl.InternalFault)` | 직전 단계의 명령이 큐나 컨트롤러의 문제가 아닌 오류로 완료됨 |
| `CmpWrite` | `(cmd.op == 'Compare' and cmd.FUSE == 'First') or (cmd.op == 'Write' and cmd.FUSE == 'Second')` | Compare and Write 결합 명령의 한쪽 |
| `CnsSupported` | `(cmd.CNS in {'Namespace','Controller','ActiveNsList','NsDescriptors'} and Impl.CnsBasic) or (cmd.CNS == 'NvmSetList' and Impl.CnsNvmSetList) or (cmd.CNS in {'AllocNsList','AllocNamespace','NsCtrlList','CtrlList'} and Impl.CnsNsMgmtLists) or (cmd.CNS in {'PrimaryCaps','SecondaryList'} and Impl.CnsVirt) or (cmd.CNS == 'GranularityList' and Impl.CnsGranularity) or (cmd.CNS == 'UuidList' and Impl.CnsUuidList)` | 요청한 CNS를 컨트롤러가 지원함 |
| `CnsUsesCntid` | `cmd.CNS in {'NsCtrlList','CtrlList','PrimaryCaps','SecondaryList'}` | CNTID 필드를 사용하는 Identify (Figure 248) |
| `CqFull` | `NextCqTail == CQ.Head` | 완료 큐가 가득 참 (Head가 Tail의 바로 다음 위치임) |
| `CreatesNamespace` | `cmd.op == 'NsMgmt' and cmd.NsOp == 'Create'` | 네임스페이스를 생성하는 Namespace Management 명령 |
| `CreatesNs` | `cmd.op == 'NsMgmt' and cmd.NsOp == 'Create'` | 네임스페이스를 생성하는 명령 |
| `CreatesQ` | `cmd.op in {'CreateIOSQ','CreateIOCQ'}` | I/O 큐 생성 명령 |
| `CrossesAny` | `CrossesNabsn or CrossesNabspf` | 명령의 범위가 정상 동작이나 전원 차단의 원자 경계 가운데 하나 이상을 넘음 |
| `CrossesNabsn` | `IDNS.NABSN != 0 and cmd.NLB >= cmd.BlocksToNabsn` | 명령의 범위가 정상 동작의 원자 경계를 넘음 |
| `CrossesNabspf` | `IDNS.NABSPF != 0 and cmd.NLB >= cmd.BlocksToNabspf` | 명령의 범위가 전원 차단 때의 원자 경계를 넘음 |
| `CssHides` | `CC.CSS == 'AdminOnly' and (IsIO or IsNvmAdmin)` | CC.CSS가 Admin 명령 전용이어서 I/O 명령과 NVM Command Set의 Admin 명령을 받지 않음 |
| `CssValid` | `(CC.CSS == 'NVM' and CAP.CSS_NVM) or (CC.CSS == 'AdminOnly' and CAP.CSS_AdminOnly)` | I/O 명령 집합 선택이 지원되는 값임 |
| `Ctrl.WorkPending` | `pre(SQ.Head) != pre(SQ.Tail)` | 살펴보는 제출 큐에 Doorbell로 알려진 처리하지 않은 명령이 있음. 단계를 시작할 때 제출 큐가 비어 있지 않은 것과 같음 |
| `CtrlReset` | `fall(CC.EN) and Rst.Ext == 'None'` | Controller Reset (호스트가 CC.EN을 1에서 0으로 바꿈) |
| `DataCmbMisuse` | `cmd.op != 'None' and ((cmd.DataPlace == 'CmbMixed' and not CMBLOC.CDMMMS) or (DataInCmb and cmd.Xfer == 'ToCtrl' and not CMBSZ.WDS) or (DataInCmb and cmd.Xfer == 'FromCtrl' and not CMBSZ.RDS))` | 데이터 배치가 CMB 사용 조건을 어김 |
| `DataInCmb` | `cmd.DataPlace in {'CMB','CmbMixed'}` | 데이터의 일부 또는 전부가 CMB에 있음 |
| `DataInPmr` | `cmd.DataPlace in {'PMR','PmrMixed'}` | 데이터의 일부 또는 전부가 PMR에 있음 |
| `DataWriteDone` | `DataWriteReq and Done and pre(RPMB.KeySet)` | 인증 키가 있는 대상에서 인증된 데이터 쓰기의 처리가 끝남 |
| `DataWriteReq` | `RpmbSend and Frame.Req == 'DataWrite'` | 인증된 데이터 쓰기 요청 |
| `DataWriteValid` | `pre(RPMB.Counter) < 0xFFFFFFFF and RPMB.AddrOk and RPMB.MacOk and Frame.Counter == pre(RPMB.Counter)` | 인증된 데이터 쓰기가 네 가지 검사를 모두 통과함 |
| `DbPageBytes` | `bytes(pow2(12 + pre(CC.MPS)))` | CC.MPS가 정해 둔 메모리 페이지의 크기 |
| `DbQueueLimit` | `pow2(max(10 + pre(CC.MPS) - CAP.DSTRD, 0))` | 5.7절의 부등식을 지키며 할당할 수 있는 큐의 최대 수. 페이지 크기 2^(12+MPS)바이트를 항목 크기 2^(2+DSTRD)바이트로 나눈 값 |
| `DcbWriteBad` | `not pre(RPMB.KeySet) or pre(DCB.Counter) == 0xFFFFFFFF or not RPMB.MacOk or DropsBpProtect` | 인증 키가 없거나 장치 구성 블록 쓰기가 카운터 만료와 MAC과 보호 해제의 세 검사 가운데 하나라도 통과하지 못함 |
| `DcbWriteDone` | `DcbWriteReq and Done and pre(RPMB.KeySet)` | 인증 키가 있는 대상 0에서 인증된 장치 구성 블록 쓰기의 처리가 끝남 |
| `DcbWriteOk` | `DcbWriteDone and pre(DCB.Counter) < 0xFFFFFFFF and RPMB.MacOk and not DropsBpProtect and Frame.Counter == pre(DCB.Counter) and RPMB.Media == 'Ok'` | 장치 구성 블록 쓰기가 검사를 모두 통과하고 매체에 기록됨 |
| `DcbWriteReq` | `RpmbSend and RPMB.Obs == 0 and Frame.Req == 'DcbWrite'` | RPMB 대상 0에 보낸 인증된 장치 구성 블록 쓰기 요청 |
| `Deallocates` | `cmd.op == 'DSM' and cmd.AD` | 할당 해제를 요청하는 Dataset Management 명령 |
| `DeletesNs` | `cmd.op == 'NsMgmt' and cmd.NsOp == 'Delete' and Done` | 삭제 동작의 명령이 성공함 |
| `DeletesQ` | `cmd.op in {'DeleteIOSQ','DeleteIOCQ'}` | I/O 큐 삭제 명령 |
| `DeletesWatched` | `DeletesNs and (cmd.NSID == WNS.ID or cmd.NsidKind == 'Broadcast')` | 살펴보는 네임스페이스를 대상에 포함한 삭제가 성공함 |
| `DirCmd` | `cmd.op in {'DirSend','DirReceive'} and IDC.OACS_Directives` | 지시어를 지원하는 컨트롤러에 보낸 Directive Send와 Directive Receive |
| `DirEnableOp` | `cmd.op == 'DirSend' and cmd.DTYPE == 'Identify' and cmd.DOPER == 1` | Identify 지시어의 Enable Directive 동작 |
| `DirReturnOp` | `cmd.op == 'DirReceive' and cmd.DTYPE == 'Identify' and cmd.DOPER == 1` | Identify 지시어의 Return Parameters 동작 |
| `Done` | `cqe.status == 'Success'` | 명령이 성공으로 완료됨 |
| `DropsBpProtect` | `pre(DCB.BpProtect) and not Frame.BpProtect` | 장치 구성 블록 쓰기가 켜져 있는 부트 파티션 보호를 끄려고 함 |
| `DscOut` | `Dsc.Index < Gls.Returned` | 이 명령이 임의의 순번(`Dsc.Index`)의 LBA Status Descriptor를 돌려줌 |
| `DwordAlignedQ` | `QueuePC and Q.Place == 'CMB' and CMBLOC.CQDA` | PRP Entry 1의 정렬 조건이 dword로 완화되는 큐 (CMB 안의 연속 큐이고 CQDA가 1) |
| `EgEventOn` | `(EG.Event == 'SpareLow' and pre(FEAT.EnduranceEvent_EGCW) % 2 == 1) or (EG.Event == 'Degraded' and (pre(FEAT.EnduranceEvent_EGCW) // 4) % 2 == 1) or (EG.Event == 'ReadOnly' and (pre(FEAT.EnduranceEvent_EGCW) // 8) % 2 == 1)` | 일어난 경고에 해당하는 Endurance Group Critical Warnings 비트가 1임 |
| `EgLogRead` | `cmd.op == 'GetLogPage' and cmd.LID == 'EnduranceGroup' and cmd.LSI == EG.Observed and not cmd.RAE and Done` | RAE를 0으로 두고 살펴보는 Endurance Group의 Endurance Group Information 로그를 읽는 데 성공함 |
| `EgcwReserved` | `(SF.EGCW // 2) % 2 == 1 or SF.EGCW >= 16` | Endurance Group Critical Warnings 필드의 예약된 비트(비트 1 또는 비트 4~7)가 1임 |
| `Erases` | `cmd.SES in {'UserData','Crypto'}` | Format NVM이 보안 삭제를 요청함 |
| `FailIsAna` | `Fail.Status in {'AnaInaccessible','AnaPersistentLoss','AnaTransition'}` | 호스트가 처리 방법을 정해야 하는 실패한 명령이 ANA 상태 때문에 실패함 |
| `FailIsPath` | `Fail.Status in {'InternalPathError','AnaPersistentLoss','AnaInaccessible','AnaTransition','CtrlPathingError','HostPathingError','AbortedByHost'}` | 경로에 관한 상태로 실패함 (Figure 134) |
| `Failed` | `cqe.status not in {'None','Success'}` | 명령이 오류 상태로 완료됨 |
| `FairArb` | `Arb.Used in {'RR','WRR'}` | 규격이 동작을 정의한 중재 방식을 사용 중임 |
| `FeatPerNs` | `cmd.op in {'SetFeatures','GetFeatures'} and cmd.FID in {'LbaRange','ErrorRecovery','ResvNotMask','ResvPersist','NsWriteProtect'}` | 네임스페이스에 적용되는 기능을 대상으로 하는 기능 명령 |
| `Flex.ViSecs` | `Flex.ViOthers + (SC.ViFlex if SC.OfThisPrimary else 0)` | 이 주 컨트롤러에 속한 부 컨트롤러 전체에 할당한 가변 인터럽트 자원 수의 합. 한 명령은 부 컨트롤러 하나의 할당만 바꾸므로 그 부 컨트롤러를 살펴보면 합이 정확하다 |
| `Flex.VqSecs` | `Flex.VqOthers + (SC.VqFlex if SC.OfThisPrimary else 0)` | 이 주 컨트롤러에 속한 부 컨트롤러 전체에 할당한 가변 큐 자원 수의 합. 한 명령은 부 컨트롤러 하나의 할당만 바꾸므로 그 부 컨트롤러를 살펴보면 합이 정확하다 |
| `FlipsPass` | `San.ReqOIPBP and (San.PassCount - San.PassNo) % 2 == 1` | 이 패스가 Overwrite Pattern을 반전하여 쓰는 패스임. 마지막 패스는 언제나 지정한 패턴을 그대로 씀 |
| `FlushTargets` | `cmd.op == 'Flush' and (cmd.NsidKind == 'Active' or (cmd.NsidKind == 'Broadcast' and IDC.VWC_FlushAll == 'Supported'))` | 활성 NSID나 컨트롤러가 지원하는 FFFFFFFFh를 지정하여 대상이 정해진 Flush |
| `Fmt.AllNs` | `cmd.op == 'FormatNVM' and cqe.status != 'None' and (FmtAll or (cmd.NsidKind == 'Broadcast' and Ctrl.AttachedNs == Subsys.NsCount))` | 이 단계에서 성공이든 실패든 완료된 Format NVM 명령이 NVM 서브시스템의 모든 네임스페이스를 대상으로 함. FNA가 모든 네임스페이스에 적용된다고 표시했거나, NSID가 FFFFFFFFh이고 모든 네임스페이스가 이 컨트롤러에 연결되어 있음 |
| `FmtAll` | `(Erases and IDC.FNA_EraseAll) or (cmd.SES == 'None' and IDC.FNA_FormatAll)` | 요청한 포맷이 FNA에 따라 모든 네임스페이스에 적용됨. 보안 삭제이면 FNA 비트 1로 정하고 아니면 비트 0으로 정한다 |
| `FmtEach` | `(Erases and not IDC.FNA_EraseAll) or (cmd.SES == 'None' and not IDC.FNA_FormatAll)` | 요청한 포맷이 FNA에 따라 네임스페이스별로 적용됨 |
| `FmtRan` | `cmd.op == 'FormatNVM' and (Done or (cqe.status != 'None' and Fmt.Modified))` | 이 단계에서 완료된 Format NVM이 성공했거나, 실패했더라도 NVM의 내용을 바꿈 |
| `FmtScope` | `Obs.Allocated and (FmtAll or (Obs.Attached if cmd.NsidKind == 'Broadcast' else Obs.Named))` | Figure 331에 따라 관찰 대상 네임스페이스가 포맷 범위에 듦 |
| `FullReset` | `Rst.Ext in {'Subsystem','Conventional'}` | Controller Reset과 Function Level Reset을 뺀 Controller Level Reset |
| `FullyProvisioned` | `Create.SizeRem == 0 and Create.CapRem == 0 and Create.NSZE == Create.NCAP` | 요청한 크기와 용량이 각각 입도의 배수이고 서로 같음 |
| `FuseUnsupported` | `IsFused and (not IDC.FUSES_CompareWrite or (cmd.FUSE == 'First' and cmd.op != 'Compare') or (cmd.FUSE == 'Second' and cmd.op != 'Write'))` | 컨트롤러가 지원하지 않는 결합 명령. 규격이 정의한 결합 명령은 Compare and Write뿐이다 |
| `FusedPair` | `cmd.op != 'None' and cmd.FUSE == 'Second' and pre(cmd.op) != 'None' and pre(cmd.FUSE) == 'First' and cmd.SQID == pre(cmd.SQID)` | 이 단계의 명령이 바로 앞 단계에서 처리한 첫 명령과 짝을 이루는 둘째 명령임 |
| `FvAdjusted` | `FV.FID in {'NumQueues','KATO','LbaStatusInfo'}` | 컨트롤러가 요청 값과 다른 값을 적용할 수 있다고 해당 기능의 절이 정한 기능 |
| `FvByConnect` | `FV.FID in {'HostId','KATO'} and Impl.Transport == 'Fabrics'` | Fabrics에서 Connect 명령이 값을 정하는 기능. Controller Level Reset이 저장 값이나 기본값으로 되돌리지 않음 |
| `FvIsTarget` | `FV.NSID == NS.NsidHere` | 살펴보는 네임스페이스가 `NS` 신호와 `FEAT` 신호가 말하는 대상 네임스페이스임 |
| `FvMoves` | `FV.FID in {'PowerMgmt','Timestamp','PLMWindow'}` | 전력 상태나 시각이나 시간 창처럼 명령이 없어도 값이 바뀌는 기능 |
| `FvPersists` | `FV.FID in {'LbaRange','HCTM','RRL','SanitizeConfig','SwProgress','ResvPersist'}` | 저장할 수 없어도 현재 값이 전원 주기와 리셋을 넘어 유지되는 기능 (Figure 275와 Figure 276의 표시가 Yes) |
| `FvResetByRule` | `FV.FID in {'Timestamp','NsWriteProtect','VendorFid','OtherFid','None'}` | 리셋 뒤의 값을 해당 기능의 절이나 공급사가 따로 정하는 기능 |
| `FvTargeted` | `not FV.NsScope or cmd.NSID == FV.NSID or (cmd.NsidKind == 'Broadcast' and FV.NsAttached and (FV.NsResv or FV.FID not in {'ResvNotMask','ResvPersist'}))` | 살펴보는 값이 명령의 대상임. 컨트롤러의 기능이거나 명령이 살펴보는 네임스페이스를 지정했거나 NSID가 FFFFFFFFh이고 그 네임스페이스가 연결되어 있음 (예약 기능이면 예약도 지원함) |
| `Fw.ActivatesNew` | `(FwApplies and not Fw.LoadFails) or (FwActivatesNow and Done)` | 이 단계에서 새 펌웨어 이미지의 실행을 시작함. 활성화를 기다리던 이미지에 필요한 리셋이 일어나 읽어 들였거나 리셋 없는 활성화를 요청한 Firmware Commit이 성공함 |
| `FwActivatesNow` | `cmd.op == 'FwCommit' and cmd.CA == 3` | 리셋 없이 바로 활성화하도록 요청한 Firmware Commit |
| `FwApplies` | `(pre(Fw.Pending) == 'CtrlReset' and AnyReset) or (pre(Fw.Pending) == 'Subsystem' and Rst.Ext == 'Subsystem') or (pre(Fw.Pending) == 'Conventional' and (Rst.Ext == 'Conventional' or Power.Cycle))` | 활성화를 기다리던 이미지에 필요한 리셋이 일어남. 전원 재투입은 Conventional Reset에 해당한다 |
| `FwAttempted` | `FwActivatesNow and not FwUnfit and Fw.Needs == 'None' and not Fw.ChangesBehavior and not UuidSlotReused and pre(San.State) == 'Idle' and (IDC.MTFA == 0 or Fw.ActivateTime <= ms(100 * IDC.MTFA)) and cmd.OtherwiseOk` | 리셋 없는 활성화를 요청받았고 거부할 이유가 없어 이미지를 읽어 들이기 시작함. 거부할 이유는 쓸 수 없는 이미지나 슬롯, 리셋이 필요한 이미지, 예상하지 못하는 동작 변화, UUID 항목의 교체, 진행 중이거나 실패한 뒤 복구되지 않은 Sanitize 작업, 최대 활성화 시간의 초과와 그 밖의 오류이다 |
| `FwCommitted` | `cmd.op == 'FwCommit' and cqe.status in {'Success','FwNeedsConvReset','FwNeedsSubsysReset','FwNeedsCtrlReset'}` | Firmware Commit의 커밋 자체가 성공함. 리셋이 필요하다는 세 상태도 커밋은 성공했다는 뜻이다 |
| `FwLoadFailed` | `Fw.LoadFails and (FwApplies or FwAttempted)` | 리셋이나 리셋 없는 활성화 명령에서 새 이미지를 실행하는 데 실패함 |
| `FwPeerActs` | `Fw.PeerActivates or Fw.PeerLoadFails or Fw.PeerReplaces or Fw.PeerApplies or Fw.PeerPending != 'None'` | 이 단계에서 같은 NVM 서브시스템의 다른 컨트롤러가 처리한 Firmware Commit이나 다른 컨트롤러에만 일어난 리셋이 함께 쓰는 슬롯이나 실행할 이미지나 활성화 대기에 영향을 줌 |
| `FwRunsSame` | `stable(Fw.RunningSlot) and not (FwSlotDiffers and Fw.RunsSlotImage)` | 이 단계를 시작할 때 실행하던 바로 그 이미지를 계속 실행함. 다른 슬롯의 이미지는 물론 실행 중이던 슬롯에 새로 들어간 이미지를 실행해도 거짓이다 |
| `FwSlotDiffers` | `Fw.SlotOverwritten or (Fw.ReplacesSlot and Fw.CommitSlot == pre(Fw.RunningSlot)) or (Fw.PeerReplaces and Fw.PeerSlot == pre(Fw.RunningSlot))` | 실행 중이던 이미지가 온 슬롯에 지금 다른 이미지가 들어 있음. 이 단계 전에 덮어써졌거나 이 단계에 이 컨트롤러나 같은 NVM 서브시스템의 다른 컨트롤러가 새로 내려받은 이미지로 바꿈 |
| `FwUnfit` | `cmd.op == 'FwCommit' and cmd.CA <= 3 and (cmd.FS > IDC.FRMW_Slots or ((cmd.CA in {0, 1} or (cmd.CA == 3 and Fw.Downloads > 0)) and ((cmd.FS == 1 and IDC.FRMW_Slot1RO) or not Fw.ImageValid)) or ((cmd.CA == 2 or (cmd.CA == 3 and Fw.Downloads == 0)) and not Fw.SlotImageValid) or (cmd.CA in {1, 2, 3} and Fw.Prohibited))` | 펌웨어 슬롯을 다루는 Firmware Commit으로서 지정한 슬롯이 없거나, 새 이미지를 둘 슬롯이 읽기 전용이거나, 저장하거나 활성화할 이미지가 유효하지 않거나, 활성화가 금지된 이미지를 활성화하도록 요청한 Firmware Commit |
| `GenSteps` | `(1 if OwnGenCount else 0) + (1 if Resv.PeerCounts else 0)` | 이 단계에서 이 컨트롤러와 다른 컨트롤러가 성공으로 완료한 GEN을 올리는 예약 명령의 수 |
| `GetF` | `cmd.op == 'GetFeatures'` | Get Features 명령을 처리함 |
| `GetFDone` | `GetF and Done` | Get Features가 성공으로 완료됨 |
| `GetsCurrent` | `IsGetF and Done and (cmd.SEL == 'Current' or not IDC.ONCS_Save)` | 살펴보는 기능의 현재 값을 읽는 Get Features가 성공함. Select 필드를 지원하지 않으면 늘 현재 값을 읽음 |
| `GlsCovers` | `Gls.Left == 0 or (Gls.Returned > 0 and Lba.Addr <= Gls.LastLba)` | 관찰 대상 LBA가 응답이 다룬 부분에 있음. 남은 서술자가 없으면 지정한 범위 전체이고 있으면 마지막으로 돌려준 서술자의 끝까지이다 |
| `GlsDone` | `cmd.op == 'GetLbaStatus' and cmd.ATYPE in {'Scan','TrackedOnly'} and Done` | 정의된 동작을 요청한 Get LBA Status가 성공함 |
| `GlsEnd` | `IDNS.NSZE if cmd.RL == 0 else cmd.SLBA + cmd.RL` | Get LBA Status가 다룰 범위의 끝 (마지막 LBA의 다음 주소). `cmd.RL`이 0이면 네임스페이스의 끝 |
| `GlsFull` | `dwords(2 + 4 * (Gls.Returned + 1)) > cmd.MNDW + 1` | 돌려준 목록에 서술자를 하나 더 담으면 `cmd.MNDW`가 허용하는 양을 넘음. 머리말이 2 dword이고 서술자가 4 dword이다 |
| `GroupWarningByte` | `(1 if LOG.EG_SpareLow else 0) + (4 if LOG.EG_Degraded else 0) + (8 if LOG.EG_ReadOnly else 0)` | 살펴보는 Endurance Group의 Critical Warning 필드 값 |
| `HasReservedCode` | `cmd.op != 'None' and (cmd.FUSE == 'Reserved' or cmd.PSDT == 'Reserved' or cmd.OtherRsvdCode)` | 명령의 정의된 필드 하나 이상에 예약된 값이 들어 있음 |
| `HasSepMeta` | `cmd.op in {'Read','Write','Compare'} and IDNS.MS > 0 and not IDNS.MetaExtended and cmd.MetaExtents > 0` | 별도 버퍼로 메타데이터를 전송하는 명령 |
| `Host.LbaLogAllRead` | `Host.LsiCovered >= pre(LOG.LbaStatus_Bytes)` | 호스트가 알림을 받은 뒤 로그 0Eh 전체를 읽음 |
| `Host.ResetsCtrl` | `Host.ResetPlan != 'None'` | 호스트가 이 단계에서 NSSR이나 PCI Express의 수단으로 컨트롤러를 리셋함 |
| `HostClearsEn` | `Rst.Ext == 'None' and pre(CC.EN) and not CC.EN` | 외부 리셋이 아닌데 호스트가 CC.EN을 0으로 바꿈 |
| `HostRemapped` | `FEAT.HostId_HOSTID != pre(FEAT.HostId_HOSTID)` | 이 단계에서 컨트롤러의 Host Identifier가 바뀌어 다른 호스트와 연관됨 |
| `HwErrLogged` | `HwErr.Detected and HwErr.CodeSupported and PEL.Kind == 'HwError' and PelDue` | 감지된 하드웨어 오류를 Persistent Event Log에 기록해야 하는 상황 |
| `IV.TargetValid` | `SF.IV < (Int.Messages if Int.Mode in {'MSIn','MSIX'} else 1)` | 명령이 지정한 인터럽트 벡터가 설정된 방식에서 쓸 수 있는 번호임. 핀 기반과 단일 메시지 MSI에는 0번 벡터만 있다 |
| `IdleDue` | `cmd.op == 'None' and Reg.Access == 'None' and not AnyReset and PWR.Serving == 'None' and pre(San.State) != 'InProgress' and pre(FEAT.APST_APSTE) and APST.CurITPT > 0 and T.IoIdle > APST.CurITPT` | 자율 전환이 켜져 있고 이 단계에 다른 처리가 없고 진행 중인 Sanitize 작업도 없으며, 모든 I/O 제출 큐에 완료되지 않은 명령이 없는 상태가 현재 전력 상태에 설정된 전환 전 유휴 시간보다 오래 이어짐 |
| `IgnoresCrkey` | `cmd.op == 'ResvRegister' and cmd.NsidKind == 'Active' and IDC.ONCS_Resv and cmd.IEKEY and (cmd.RREGA == 'Replace' or (cmd.RREGA == 'Unregister' and pre(Resv.HostRegistered)))` | CRKEY를 검사하지 않는 키 교체 요청이나 등록된 호스트의 등록 해제 요청 |
| `InDtwin` | `pre(FEAT.PLMConfig_Enable) and pre(FEAT.PLMWindow_Window) == 'DTWIN'` | Predictable Latency Mode가 켜진 NVM Set이 DTWIN에 있음 |
| `Int.Messages` | `(MXC.TS + 1) if Int.Mode == 'MSIX' else pow2(MC.MME)` | 설정된 인터럽트 방식에서 쓸 수 있는 메시지 수. MSI는 2의 MSICAP.MC.MME 거듭제곱이고 MSI-X는 MSIXCAP.MXC.TS에 1을 더한 값이다 |
| `Int.Signals` | `Int.Sent != 'None'` | 컨트롤러가 이 단계에서 살펴보는 벡터의 인터럽트를 보냄 |
| `IntPending` | `Int.Unacked > Host.IntAcked` | 호스트의 이번 확인을 반영한 뒤에도 살펴보는 벡터에 확인하지 않은 완료 큐 항목이 남아 있음 |
| `IntVecMasked` | `MsixMasked if Int.Mode == 'MSIX' else (Int.Masked or (Int.Mode in {'MSI1','MSIn'} and MMASK.MASK))` | 살펴보는 벡터의 인터럽트가 설정된 방식의 마스크로 가려져 있음 |
| `IoDoorbell` | `RegSubmits and Reg.DbQid != 0` | 호스트가 I/O 제출 큐의 Tail Doorbell을 씀 |
| `IoHasLba` | `cmd.SLBA <= Lba.Addr and Lba.Addr <= cmd.SLBA + cmd.NLB` | 관찰 대상 LBA가 I/O 명령이 지정한 범위에 있음 |
| `IsAdmin` | `cmd.op in {'DeleteIOSQ','CreateIOSQ','GetLogPage','DeleteIOCQ','CreateIOCQ','Identify','Abort','SetFeatures','GetFeatures','AER','NsMgmt','FwCommit','FwDownload','SelfTest','NsAttach','KeepAlive','DirSend','DirReceive','VirtMgmt','MiSend','MiReceive','DbBufConfig','FormatNVM','SecSend','SecReceive','Sanitize','GetLbaStatus','OtherAdmin','VendorAdmin'}` | Admin 명령 |
| `IsFused` | `cmd.op != 'None' and cmd.FUSE in {'First','Second'}` | 결합 명령의 한쪽인 명령 |
| `IsGetF` | `cmd.op == 'GetFeatures' and cmd.FID == FV.FID` | 살펴보는 기능에 대한 Get Features 명령 |
| `IsIO` | `cmd.op != 'None' and not IsAdmin` | I/O 명령 |
| `IsMediaStatus` | `cqe.status in {'WriteFault','UnrecoveredRead','GuardCheck','AppTagCheck','RefTagCheck','CompareFailure','AccessDenied','DeallocatedBlock'}` | Status Code Type이 2h인 상태 (Figure 132와 133) |
| `IsNvmAdmin` | `cmd.op in {'FormatNVM','SecSend','SecReceive','Sanitize','GetLbaStatus'}` | NVM Command Set 고유 Admin 명령 |
| `IsPrimary` | `Impl.VirtRole == 'Primary'` | 이 컨트롤러가 주 컨트롤러임 |
| `IsResvOp` | `cmd.op in {'ResvRegister','ResvReport','ResvAcquire','ResvRelease'}` | 예약 명령 |
| `IsVendorCmd` | `cmd.op in {'VendorAdmin','VendorIO'}` | 공급사 고유 명령 |
| `KaActive` | `CC.EN and CSTS.RDY and CC.SHN == 'None' and CSTS.SHST == 'Normal' and KA.KATO > 0` | Keep Alive 타이머가 활성임. 컨트롤러가 켜지고 준비되었으며 셧다운 중이 아니고 KATO가 0이 아님 (7.12절) |
| `KaHostOn` | `pre(KaActive)` | 호스트가 보기에 컨트롤러의 Keep Alive 타이머가 활성임 |
| `KeyMatches` | `pre(Resv.HostRegistered) and cmd.CRKEY == pre(Resv.HostKey)` | 명령을 보낸 호스트가 등록자이고 CRKEY가 등록한 키와 같음 |
| `KeyWrite` | `RpmbSend and Frame.Req == 'KeyProgram'` | 인증 키 프로그래밍 요청 |
| `LOG.San_ByCmd` | `cmd.op == 'Sanitize' and (changed(LOG.San_SSTAT) or changed(LOG.San_SCDW10) or (changed(LOG.San_GDE) and pre(CSTS.RDY) and not fall(PMRSTS.NRDY)) or (pre(San.State) != 'InProgress' and changed(LOG.San_Passes)))` | 이 단계의 Sanitize 명령 때문에 Sanitize Status 로그의 내용이 바뀜. 진행 중인 작업의 진행률과 패스 수, PMR의 활성화가 0으로 바꾸는 Global Data Erased 비트는 명령과 관계없이 바뀔 수 있어 뺐다 |
| `LbaCmd` | `cmd.op in {'Read','Write','Compare','Verify','WriteZeroes','WriteUncorrectable'}` | SLBA와 NLB로 범위를 지정하는 I/O 명령 |
| `LbaInRange` | `cmd.SLBA <= Lba.Addr and Lba.Addr < GlsEnd` | 관찰 대상 LBA가 Get LBA Status가 지정한 범위에 있음 |
| `LbaRangeOp` | `cmd.op in {'Read','Compare','Verify','Write','WriteUncorrectable','WriteZeroes'}` | SLBA와 NLB로 범위를 지정하는 I/O 명령 |
| `LbaRangesOverlap` | `SF.RangeA_Index != SF.RangeB_Index and SF.RangeA_Index <= SF.NUM and SF.RangeB_Index <= SF.NUM and SF.RangeA_SLBA <= SF.RangeB_SLBA + SF.RangeB_NLB and SF.RangeB_SLBA <= SF.RangeA_SLBA + SF.RangeA_NLB` | 유효한 서로 다른 두 항목의 LBA 범위가 겹침 |
| `LbaReportable` | `LbaInRange and not LbaStale and (Lba.LastWriteUnc or Lba.PuKind == 'Tracked' or (cmd.ATYPE == 'Scan' and Lba.PuKind == 'Untracked'))` | 관찰 대상 LBA가 지정한 범위에 있고 지정한 동작 종류가 돌려주어야 하는 LBA임 |
| `LbaStale` | `Lba.Rewritten and not Lba.Redetected` | 관찰 대상 LBA가 성공적으로 다시 기록되었고 그 뒤에 새로 발견되지 않음 |
| `LidSupported` | `(cmd.LID == 'Error' and Impl.LID_Error) or (cmd.LID == 'Smart' and Impl.LID_Smart) or (cmd.LID == 'FwSlot' and Impl.LID_FwSlot) or (cmd.LID == 'ChangedNs' and Impl.LID_ChangedNs) or (cmd.LID == 'CmdEffects' and IDC.LPA_CmdEffects) or (cmd.LID == 'SelfTest' and Impl.LID_SelfTest) or (cmd.LID in {'TelemetryHost','TelemetryCtrl'} and IDC.LPA_Telemetry) or (cmd.LID == 'EnduranceGroup' and Impl.LID_EnduranceGroup) or (cmd.LID == 'PredLatPerSet' and Impl.LID_PredLatPerSet) or (cmd.LID == 'PredLatEvent' and Impl.LID_PredLatEvent) or (cmd.LID == 'ANA' and Impl.LID_ANA) or (cmd.LID == 'PersistentEvent' and IDC.LPA_PersistentEvent) or (cmd.LID == 'LbaStatus' and Impl.LID_LbaStatus) or (cmd.LID == 'EnduranceEvent' and Impl.LID_EnduranceEvent) or (cmd.LID == 'Discovery' and Impl.LID_Discovery) or (cmd.LID == 'ResvNotification' and Impl.LID_ResvNotification) or (cmd.LID == 'SanitizeStatus' and Impl.LID_SanitizeStatus) or (cmd.LID == 'VendorLid' and Impl.LID_Vendor)` | 요청한 로그 페이지 식별자를 컨트롤러가 지원함 |
| `ListCmbMisuse` | `cmd.op != 'None' and ((cmd.ListPlace == 'Split' and not CMBLOC.CDPMLS) or (ListInCmb and not cmd.SqInCmb and not CMBLOC.CDPCILS) or (ListInCmb and not CMBSZ.LISTS))` | PRP List나 SGL의 배치가 CMB 사용 조건을 어김 |
| `ListInCmb` | `cmd.ListPlace in {'CMB','PerList','Split'}` | PRP List나 SGL의 일부 또는 전부가 CMB에 있음 |
| `LogIsGlobal` | `cmd.LID in {'Error','FwSlot','ChangedNs','CmdEffects','SelfTest','TelemetryHost','TelemetryCtrl','EnduranceGroup','PredLatPerSet','PredLatEvent','ANA','PersistentEvent','LbaStatus','EnduranceEvent','ResvNotification','SanitizeStatus'}` | 범위가 NVM 서브시스템이나 컨트롤러뿐인 로그 (Figure 195와 196) |
| `LogSize` | `bytes(64 * (IDC.ELPE + 1)) if cmd.LID == 'Error' else (512 if cmd.LID in {'Smart','FwSlot','EnduranceGroup','PredLatPerSet','SanitizeStatus'} else (4096 if cmd.LID in {'ChangedNs','CmdEffects'} else (564 if cmd.LID == 'SelfTest' else (64 if cmd.LID == 'ResvNotification' else (pre(LOG.LbaStatus_Bytes) if cmd.LID == 'LbaStatus' else (PEL.NowLength if cmd.LID == 'PersistentEvent' and cmd.PelAct == 'Establish' else (pre(LOG.PEL_Length) if cmd.LID == 'PersistentEvent' and pre(LOG.PEL_Ctx) else LOG.VarSize)))))))` | 요청한 로그 페이지의 크기. 규격이 크기를 정한 로그는 그 값이고 나머지는 현재 크기 |
| `LrCmd` | `cmd.op in {'Compare','Read','Verify','Write','WriteZeroes'}` | Limited Retry 비트가 있는 명령 |
| `LsiAlertDue` | `not LSI.AlertPending and ((LSI.Tracked > 0 and (LsiIntervalPast or LSI.OverThreshold)) or LsiNewFailure)` | LBA Status Information Alert를 새로 알릴 조건이 갖추어짐 |
| `LsiGenDiffers` | `pre(ReadsLbaStatusLog and Done and not cmd.RAE) and Host.LsiGen != pre(LOG.LbaStatus_LSGC)` | 직전 단계에 RAE를 0으로 두고 다시 읽은 LBA Status Generation Counter가 처음 읽은 값과 다름 |
| `LsiIntervalPast` | `T.LsiReport > ms(100 * pre(FEAT.LbaStatusInfo_LSIRI)) and LSI.GenIncreased` | 보고 간격이 지났고 마지막 알림 뒤에 LBA Status Generation Counter가 증가함 |
| `LsiNewFailure` | `LbaSt.NewFailure or (LSI.ComponentFailed and not pre(LSI.ComponentFailed))` | 읽기 오류를 일으킬 수 있는 부품 고장이 이 단계에 처음 생기거나 더 생김 |
| `LsiReportable` | `(LSI.Tracked > 0 and ((T.LsiReport > ms(100 * pre(FEAT.LbaStatusInfo_LSIRI)) and LSI.GenIncreased) or LSI.OverThreshold)) or LSI.ComponentFailed` | LBA Status Information Alert를 보낼 수 있는 조건이 채워짐. Tracked LBA가 있으면서 보고 간격이 지나고 마지막 이벤트 이후 세대 카운터가 증가했거나, Tracked LBA가 합계 임계값을 넘었거나, 읽기 오류를 일으킬 수 있는 부품 고장이 있음 |
| `LsiriWasRead` | `pre(Host.LsiriRead) or (pre(cmd.op) == 'GetFeatures' and pre(cmd.FID) == 'LbaStatusInfo' and pre(cqe.status) == 'Success')` | 이 단계 전에 기능 15h의 Get Features가 성공함 |
| `MaxPayload` | `bytes(128 * pow2(PXDC.MPS))` | 호스트가 정한 최대 TLP 데이터 크기 |
| `MaxPrefixes` | `PXDCAP2.MEETP if PXDCAP2.EETPS else 0` | 컨트롤러가 지원하는 End-End TLP Prefix의 최대 수 |
| `MaxReadReq` | `bytes(128 * pow2(PXDC.MRRS))` | 호스트가 정한 최대 읽기 요청 크기 |
| `MdtsBlocks` | `blocks(0 if MdtsExp < IDNS.LBADS else pow2(max(MdtsExp - IDNS.LBADS, 0)))` | 최대 데이터 전송 크기를 대상 네임스페이스의 논리 블록 데이터 수로 나타낸 값. IDC.MDTS가 0이 아닐 때만 한계로 쓴다 |
| `MdtsBytes` | `bytes(pow2(MdtsExp))` | 최대 데이터 전송 크기의 바이트 값. IDC.MDTS가 0이 아닐 때만 한계로 쓴다 |
| `MdtsExp` | `min(IDC.MDTS, 40) + 12 + CAP.MPSMIN` | 최대 데이터 전송 크기의 지수 (바이트의 2의 거듭제곱). 40을 넘는 MDTS는 필드로 나타낼 수 있는 모든 전송보다 커서 40으로 계산한다 |
| `MediaAccess` | `cmd.op in {'Read','Write','Compare','Verify','WriteZeroes','WriteUncorrectable','DSM'}` | 논리 블록 범위에 접근하는 명령 |
| `MediaReadCmd` | `cmd.op in {'Read','Verify','Compare'}` | 매체의 블록을 읽는 I/O 명령 |
| `MetaSglCounted` | `Sgl.MetaDataLen + (Sgl.MetaBucketLen if cmd.Xfer == 'FromCtrl' else 0)` | 메타데이터 전송 요구량과 비교하는 메타데이터 SGL의 길이. Bit Bucket은 목적지 버퍼일 때만 더한다 |
| `MpsValid` | `CAP.MPSMIN <= CC.MPS <= CAP.MPSMAX` | 메모리 페이지 크기가 지원 범위 안에 있음 |
| `MptrMisaligned` | `HasSepMeta and ((cmd.PSDT == 'PRP' and cmd.MPTR % 4 != 0) or (cmd.PSDT == 'SGLMeta' and cmd.MPTR % 8 != 0))` | 메타데이터 포인터가 전송 방식이 요구하는 경계에 정렬되지 않음 |
| `MsixMasked` | `MXC.FM or MTAB.VectorMask` | 살펴보는 벡터가 Function Mask나 벡터 마스크로 가려져 있음 |
| `MsixOn` | `Int.Mode == 'MSIX' and MXC.MXE and not MC.MSIE` | MSI-X를 켜고 MSI를 끈 상태로 MSI-X를 쓰는 중임 |
| `NamesAllocNs` | `cmd.op in {'FormatNVM','NsAttach'} or (cmd.op == 'NsMgmt' and cmd.NsOp == 'Delete') or (cmd.op == 'Identify' and cmd.CNS == 'NsCtrlList')` | NSID로 할당된 네임스페이스를 지정하며 컨트롤러에 연결되지 않은 네임스페이스도 대상으로 하는 명령 |
| `NamesAttachedNs` | `StdNvm or cmd.op in {'GetLbaStatus','SelfTest','DirSend','DirReceive'} or FeatPerNs or (cmd.op == 'GetLogPage' and cmd.LID == 'Smart') or (cmd.op == 'Identify' and cmd.CNS == 'NsDescriptors')` | NSID로 컨트롤러에 연결된 네임스페이스를 지정하는 명령. 연결되지 않은 네임스페이스에 대한 예외가 정해지지 않은 것만 든다 |
| `NamesNs` | `cmd.op != 'None' and cmd.NsidKind in {'Active','Inactive'}` | 명령이 네임스페이스 하나를 NSID로 지정함 |
| `NeedsNvmSet` | `IDC.CTRATT_NvmSets and cmd.op in {'SetFeatures','GetFeatures'} and cmd.FID in {'RRL','PLMConfig','PLMWindow'}` | NVM Set Identifier를 반드시 지정해야 하는 기능 명령 (Figure 136) |
| `NextCqHead` | `0 if pre(Host.CqHead) + 1 >= CQ.Slots else pre(Host.CqHead) + 1` | 큐 끝을 넘으면 0으로 돌아가는 다음 완료 큐 Head 위치 |
| `NextCqTail` | `0 if pre(CQ.Tail) + 1 >= CQ.Slots else pre(CQ.Tail) + 1` | 큐 끝을 넘으면 0으로 돌아가는 다음 완료 큐 Tail 위치 |
| `NextSqHead` | `0 if pre(SQ.Head) + 1 >= SQ.Slots else pre(SQ.Head) + 1` | 큐 끝을 넘으면 0으로 돌아가는 다음 제출 큐 Head 위치 |
| `NextSqTail` | `0 if pre(Host.SqTail) + 1 >= SQ.Slots else pre(Host.SqTail) + 1` | 큐 끝을 넘으면 0으로 돌아가는 다음 제출 큐 Tail 위치 |
| `NoDirInWrite` | `not StreamsUsable or cmd.DTYPE == 'Identify'` | 켜져 있는 I/O 지시어가 없거나 Write의 DTYPE이 00h임 |
| `NoNsidAdmin` | `cmd.op in {'DeleteIOSQ','CreateIOSQ','DeleteIOCQ','CreateIOCQ','Abort','AER','FwCommit','FwDownload','KeepAlive','VirtMgmt','MiSend','MiReceive','DbBufConfig'}` | NSID 필드를 쓰지 않는 공통 Admin 명령 (Figure 141) |
| `NormalUnit` | `IDNS.NAWUN if IDNS.NSFEAT_NSABP and IDNS.NAWUN != 0 else IDC.AWUN` | 대상 네임스페이스에 적용되는 정상 동작의 원자 쓰기 크기 (0부터 세는 값) |
| `NsAcwu` | `IDNS.NACWU if IDNS.NSFEAT_NSABP and IDNS.NACWU != 0 else IDC.ACWU` | 대상 네임스페이스에 적용되는 Compare and Write 원자 크기 (0부터 세는 값) |
| `NsAwun` | `IDNS.NAWUN if IDNS.NSFEAT_NSABP and IDNS.NAWUN != 0 else IDC.AWUN` | 대상 네임스페이스에 적용되는 정상 원자 쓰기 크기 (0부터 세는 값) |
| `NsAwupf` | `IDNS.NAWUPF if IDNS.NSFEAT_NSABP and IDNS.NAWUPF != 0 else IDC.AWUPF` | 대상 네임스페이스에 적용되는 전원 차단 원자 쓰기 크기 (0부터 세는 값) |
| `NsCreated` | `cmd.op == 'NsMgmt' and cmd.NsidKind == 'Zero' and Done` | 네임스페이스 생성이 성공함 (생성 명령만 NSID를 0h로 둔다) |
| `NsidNamesOne` | `cmd.NSID != 0 and cmd.NSID != 0xFFFFFFFF` | NSID가 0h도 FFFFFFFFh도 아님 |
| `NsidPicksActive` | `StdIO or cmd.op in {'SelfTest','FormatNVM','GetLbaStatus','DirSend','DirReceive'} or FeatPerNs or (cmd.op == 'GetLogPage' and cmd.LID == 'Smart')` | NSID가 이 컨트롤러에 연결된 네임스페이스를 가리켜야 하는 명령 |
| `NsidPicksAny` | `NsidPicksActive or cmd.op in {'NsAttach','SetFeatures','GetFeatures'} or (cmd.op == 'NsMgmt' and cmd.NsOp == 'Delete') or (cmd.op == 'Identify' and cmd.CNS in {'Namespace','NsDescriptors','AllocNamespace','NsCtrlList'})` | NSID가 네임스페이스 하나를 가리키는 명령. NSID를 목록의 시작 번호로 쓰는 Identify는 제외한다 |
| `NsidSubsysWide` | `IDC.OACS_NsMgmt or IDC.CMIC_ANA or IDC.CTRATT_NvmSets` | NSID가 NVM 서브시스템 전체에서 고유해야 하는 기능 가운데 하나 이상을 지원함 |
| `NsidUnused` | `cmd.op in {'DeleteIOSQ','CreateIOSQ','DeleteIOCQ','CreateIOCQ','Abort','AER','FwCommit','FwDownload','KeepAlive','VirtMgmt','MiSend','MiReceive','DbBufConfig','Sanitize'} or (cmd.op == 'Identify' and cmd.CNS in {'Controller','NvmSetList','CtrlList','PrimaryCaps','SecondaryList','GranularityList','UuidList'})` | NSID를 사용하지 않는 명령 (Figure 141과 142와 248) |
| `NssrHarmful` | `Host.LinkDownHarm or Host.FirmwareFirst` | NVM Subsystem Reset으로 PCI Express 링크가 끊기면 호스트 소프트웨어가 피해를 봄 |
| `NvmeInvalidUuid` | `0xFFFFFFFFFFFFFFFF7FFFFFFFFFFFFFFF` | NVMe Invalid UUID의 값 (8.24.2절) |
| `OptCmd` | `cmd.op in {'SecSend','SecReceive','FormatNVM','FwCommit','FwDownload','NsMgmt','NsAttach','SelfTest','DirSend','DirReceive','MiSend','MiReceive','VirtMgmt','DbBufConfig','GetLbaStatus','Compare','WriteUncorrectable','DSM','WriteZeroes','Verify'}` | OACS나 ONCS의 비트 하나가 지원 여부를 나타내는 명령. OACS는 비트 0부터 9까지 차례로 Security Send와 Receive - Format NVM - Firmware Commit과 Image Download - Namespace Management와 Attachment - Device Self-test - Directive Send와 Receive - NVMe-MI Send와 Receive - Virtualization Management - Doorbell Buffer Config - Get LBA Status이고 ONCS는 비트 0부터 3까지 Compare - Write Uncorrectable - Dataset Management - Write Zeroes이며 비트 7은 Verify이다 |
| `OptCmdBit` | `(cmd.op in {'SecSend','SecReceive'} and IDC.OACS_Security) or (cmd.op == 'FormatNVM' and IDC.OACS_Format) or (cmd.op in {'FwCommit','FwDownload'} and IDC.OACS_Firmware) or (cmd.op in {'NsMgmt','NsAttach'} and IDC.OACS_NsMgmt) or (cmd.op == 'SelfTest' and IDC.OACS_SelfTest) or (cmd.op in {'DirSend','DirReceive'} and IDC.OACS_Directives) or (cmd.op in {'MiSend','MiReceive'} and IDC.OACS_MI) or (cmd.op == 'VirtMgmt' and IDC.OACS_Virt) or (cmd.op == 'DbBufConfig' and IDC.OACS_DbBuf) or (cmd.op == 'GetLbaStatus' and IDC.OACS_LbaStatus) or (cmd.op == 'Compare' and IDC.ONCS_Compare) or (cmd.op == 'WriteUncorrectable' and IDC.ONCS_WriteUnc) or (cmd.op == 'DSM' and IDC.ONCS_DSM) or (cmd.op == 'WriteZeroes' and IDC.ONCS_WriteZeroes) or (cmd.op == 'Verify' and IDC.ONCS_Verify)` | 받은 선택 명령의 지원 여부를 나타내는 OACS나 ONCS의 비트가 1임 |
| `OtherUsable` | `Path.OtherOptimized or Path.OtherNonOptimized` | 대상 네임스페이스에 접근할 수 있는 다른 컨트롤러가 있음 |
| `OwnGenCount` | `Done and (cmd.op == 'ResvRegister' or (cmd.op == 'ResvRelease' and cmd.RRELA == 'Clear') or (cmd.op == 'ResvAcquire' and cmd.RACQA in {'Preempt','PreemptAbort'}))` | 이 컨트롤러가 이 단계에서 GEN을 올리는 예약 명령을 성공으로 완료함 (Figure 394) |
| `PageSize` | `bytes(pow2(12 + CC.MPS))` | 호스트가 정한 메모리 페이지 크기 |
| `PbaLastPage` | `(MPBA.PBAO + bytes(8 * ((MXC.TS + 64) // 64)) - 1) // 4096` | MSI-X PBA의 마지막 바이트가 있는 4KiB 페이지의 번호 (항목 64개마다 8바이트) |
| `PeerStep` | `cmd.op == 'None' and Reg.Access == 'None' and Rst.Ext == 'None'` | 이 컨트롤러의 명령과 레지스터 접근과 리셋이 없는 단계. 다른 호스트의 예약 명령은 이런 단계에서 처리된 것으로 본다 |
| `PelDue` | `IDC.LPA_PersistentEvent and PelKindSupported and not PEL.TooFrequent` | Persistent Event Log와 살펴보는 종류의 이벤트를 지원하며 그 이벤트가 공급사의 빈도 기준을 넘지 않음 |
| `PelKindSupported` | `(PEL.Kind == 'SmartSnapshot' and LOG.PEL_SEB_SmartSnapshot) or (PEL.Kind == 'FwCommit' and LOG.PEL_SEB_FwCommit) or (PEL.Kind == 'TimestampChange' and LOG.PEL_SEB_TimestampChange) or (PEL.Kind == 'PowerOnReset' and LOG.PEL_SEB_PowerOnReset) or (PEL.Kind == 'HwError' and LOG.PEL_SEB_HwError) or (PEL.Kind == 'ChangeNs' and LOG.PEL_SEB_ChangeNs) or (PEL.Kind == 'FormatStart' and LOG.PEL_SEB_FormatStart) or (PEL.Kind == 'FormatDone' and LOG.PEL_SEB_FormatDone) or (PEL.Kind == 'SanitizeStart' and LOG.PEL_SEB_SanitizeStart) or (PEL.Kind == 'SanitizeDone' and LOG.PEL_SEB_SanitizeDone) or (PEL.Kind == 'SetFeature' and LOG.PEL_SEB_SetFeature) or (PEL.Kind == 'TelemetryCreate' and LOG.PEL_SEB_TelemetryCreate) or (PEL.Kind == 'Thermal' and LOG.PEL_SEB_Thermal) or (PEL.Kind == 'Vendor' and LOG.PEL_SEB_Vendor) or (PEL.Kind == 'TCG' and LOG.PEL_SEB_TCG)` | 살펴보는 종류의 이벤트를 지원한다고 Supported Events Bitmap이 알림 |
| `PiReturned` | `IDNS.PI != 'None' and not (cmd.PRACT and IDNS.MS == 8)` | Read가 보호 정보를 호스트에 돌려줌. PRACT가 1이고 메타데이터가 8바이트이면 떼어 낸다 |
| `PlmAutoLeaves` | `PLM.Event in {'AutoLimit','AutoExcursion'}` | 이 단계에서 살펴보는 NVM Set이 스스로 DTWIN에서 NDWIN으로 옮겨 감 |
| `PlmEventOn` | `(PLM.Event == 'ReadsWarn' and pre(FEAT.PLMConfig_EnableEvent) % 2 == 1) or (PLM.Event == 'WritesWarn' and (pre(FEAT.PLMConfig_EnableEvent) // 2) % 2 == 1) or (PLM.Event == 'TimeWarn' and (pre(FEAT.PLMConfig_EnableEvent) // 4) % 2 == 1) or (PLM.Event == 'AutoLimit' and (pre(FEAT.PLMConfig_EnableEvent) // 16384) % 2 == 1) or (PLM.Event == 'AutoExcursion' and (pre(FEAT.PLMConfig_EnableEvent) // 32768) % 2 == 1)` | 일어난 사건에 해당하는 Enable Event 비트가 1임 |
| `PlmLogRead` | `cmd.op == 'GetLogPage' and cmd.LID == 'PredLatPerSet' and cmd.LSI == PLM.SetObserved and not cmd.RAE and Done` | RAE를 0으로 두고 살펴보는 NVM Set의 Predictable Latency Per NVM Set 로그를 읽는 데 성공함 |
| `PmrBaseValid` | `PMRMSC.CBA + PMR.Size <= 0x10000000000000000 and (not CMB.SpaceOn or RangesDisjoint)` | PMR 시작 주소가 유효함 |
| `PmrOnAny` | `(Impl.PMR and PMRCTL.EN) or Subsys.OtherPmrOn` | NVM 서브시스템에 활성화된 PMR이 있음 |
| `PmrTimeout` | `ms(500 * PMRCAP.PMRTO) if PMRCAP.PMRTU == 'Ms500' else ms(60000 * PMRCAP.PMRTO)` | PMR 준비 상태 전환을 기다릴 최소 시간 |
| `PowerFailUnit` | `IDNS.NAWUPF if IDNS.NSFEAT_NSABP and IDNS.NAWUPF != 0 else IDC.AWUPF` | 대상 네임스페이스에 적용되는 전원 차단 때의 원자 쓰기 크기 (0부터 세는 값) |
| `PreemptCmd` | `AcqCmd and cmd.RACQA in {'Preempt','PreemptAbort'}` | 선점을 요청한 Reservation Acquire |
| `PreemptTakes` | `PreemptCmd and ((pre(Resv.Type) in {'WE','EA','WERO','EARO'} and PrkeyIsHolder) or (ResvAllRegs and cmd.PRKEY == 0))` | 선점이 기존 예약을 풀고 이 호스트의 예약을 새로 만드는 경우 |
| `PrkeyIsHolder` | `cmd.PRKEY == (pre(Resv.HostKey) if pre(Resv.HostHolds) else Peer.HolderKey)` | PRKEY가 현재 예약 보유자의 키와 같음 |
| `Prp1Span` | `cmd.PRP1 % pow2(12 + CC.MPS) + cmd.XferLen` | PRP1이 가리키는 페이지의 시작부터 데이터 끝까지의 길이 |
| `Prp2IsData` | `UsesPrp and PageSize < Prp1Span <= 2 * PageSize` | 데이터가 페이지 경계를 한 번 넘어 PRP2가 둘째 데이터 페이지를 가리킴 |
| `Prp2IsList` | `UsesPrp and Prp1Span > 2 * PageSize` | 데이터가 페이지 경계를 두 번 이상 넘어 PRP2가 PRP List를 가리킴 |
| `PrpLastSlot` | `Prp.At % pow2(12 + CC.MPS) == PageSize - 8` | 살펴보는 PRP List 항목이 메모리 페이지의 마지막 8바이트에 있음 |
| `PtplLost` | `Power.Cycle and not pre(FEAT.ResvPersist_PTPL)` | 유지하지 않기로 한 예약과 등록이 전원 차단으로 사라짐 |
| `QDeleteOverdue` | `Host.QDeleteWaiting and T.SinceQDelete >= pre(Host.QDeleteTimeout)` | 큐 삭제 명령의 완료가 호스트의 한도 안에 오지 않음 |
| `QueueCmbMisuse` | `CreatesQ and ((Q.Place == 'Mixed' and not CMBLOC.CQMMS) or (QueueInCmb and not CMBLOC.CQPDS and not QueuePC) or (QueueInCmb and not (CMBSZ.SQS if cmd.op == 'CreateIOSQ' else CMBSZ.CQS)))` | 큐 배치가 CMB 사용 조건을 어김 |
| `QueueInCmb` | `Q.Place in {'CMB','Mixed'}` | 생성하는 큐의 일부 또는 전부가 CMB에 있음 |
| `QueueOffsetBad` | `CreatesQ and ((not DwordAlignedQ and cmd.PRP1 % pow2(12 + CC.MPS) != 0) or (not QueuePC and Q.ListOffset != 0))` | 큐를 설명하는 PRP Entry 가운데 페이지 내 오프셋이 0이 아닌 것이 있음 |
| `QueuePC` | `CreateSQ.PC if cmd.op == 'CreateIOSQ' else CreateCQ.PC` | 생성 명령의 물리적 연속 비트 |
| `QueuesAllocated` | `pre(NQ.SqAllocated) if cmd.op == 'CreateIOSQ' else pre(NQ.CqAllocated)` | 생성하려는 종류의 큐로 할당된 수 |
| `RangesDisjoint` | `CMBMSC.CBA + CMB.Size <= PMRMSC.CBA or PMRMSC.CBA + PMR.Size <= CMBMSC.CBA` | CMB와 PMR의 컨트롤러 주소 범위가 겹치지 않음 |
| `ReadBlocked` | `not pre(Resv.HostHolds) and (pre(Resv.Type) == 'EA' or (pre(Resv.Type) in {'EARO','EAAR'} and not pre(Resv.HostRegistered)))` | 예약 때문에 이 호스트의 읽기가 허용되지 않음 (Figure 466) |
| `ReadError` | `pre(cmd.op) in {'Read','Compare','Verify'} and pre(cqe.status) in {'UnrecoveredRead','GuardCheck','AppTagCheck','RefTagCheck'}` | 직전 단계에 읽기를 하는 명령이 읽기 오류로 완료됨 |
| `ReadsAna` | `ReadsLog and cmd.LID == 'ANA'` | ANA 로그를 요청하는 Get Log Page 명령 |
| `ReadsDealloc` | `cmd.op == 'Read' and Done and IoHasLba and Lba.IsDealloc` | 성공한 Read의 범위에 있는 관찰 대상 LBA가 할당 해제되었거나 쓴 적이 없는 블록임 |
| `ReadsForHost` | `(cmd.op == 'Read' and Done) or (cmd.op == 'Compare' and cqe.status in {'Success','CompareFailure'})` | 데이터를 돌려준 Read나 비교를 끝낸 Compare |
| `ReadsLbaStatusLog` | `cmd.op == 'GetLogPage' and cmd.LID == 'LbaStatus'` | LBA Status Information 로그(0Eh)를 요청하는 Get Log Page |
| `ReadsLog` | `cmd.op == 'GetLogPage'` | Get Log Page 명령 |
| `ReadsPel` | `ReadsLog and cmd.LID == 'PersistentEvent'` | Persistent Event Log를 요청하는 Get Log Page 명령 |
| `ReadsTelemetry` | `ReadsLog and cmd.LID in {'TelemetryHost','TelemetryCtrl'}` | 두 Telemetry 로그 중 하나를 요청하는 Get Log Page 명령 |
| `ReadsWz` | `cmd.op == 'Read' and Done and IoHasLba and Lba.WzLast` | 성공한 Read의 범위에 마지막으로 Write Zeroes가 기록한 관찰 대상 LBA가 있음 |
| `RegCmd` | `cmd.op == 'ResvRegister' and cmd.NsidKind == 'Active'` | 대상 네임스페이스에 보낸 Reservation Register |
| `RegKeyWrong` | `(cmd.RREGA == 'Register' and pre(Resv.HostRegistered) and cmd.NRKEY != pre(Resv.HostKey)) or (cmd.RREGA == 'Replace' and not cmd.IEKEY and not KeyMatches) or (cmd.RREGA == 'Unregister' and (not pre(Resv.HostRegistered) or (not cmd.IEKEY and not KeyMatches)))` | Reservation Register가 등록 여부나 예약 키에 대한 규칙을 어김 |
| `RegNative` | `bytes(8 if Reg.Name in {'CAP','ASQ','ACQ','BPMBL','CMBMSC'} else 4)` | 접근 대상 레지스터의 정의된 폭 |
| `RegSubmits` | `Reg.Access == 'Write' and Reg.Name == 'SQTDBL'` | 호스트가 제출 큐 Tail Doorbell 레지스터를 씀 |
| `RelCmd` | `cmd.op == 'ResvRelease' and cmd.NsidKind == 'Active'` | 대상 네임스페이스에 보낸 Reservation Release |
| `RequestedBytes` | `cmd.XferBytes + (Sgl.BucketLen if cmd.Xfer == 'FromCtrl' else 0)` | 명령이 전송을 요청한 전체 크기. 호스트가 받는 버퍼의 Bit Bucket 길이를 더하고 보내는 버퍼의 Bit Bucket 길이는 더하지 않는다 |
| `ResetExempt` | `(CtrlReset and Rst.Target in {'AdminQRegs','PMRMSC','CMBMSC'}) or (Rst.Ext == 'FLR' and Rst.Target == 'CMBMSC')` | 살펴보는 대상이 이 단계의 리셋에서 초기화하지 않는 레지스터임 |
| `Resv.Notifies` | `Resv.OtherNotifies or (Resv.Notice == 'RegPreempted' and not pre(FEAT.ResvNotMask_REGPRE)) or (Resv.Notice == 'ResvReleased' and not pre(FEAT.ResvNotMask_RESREL)) or (Resv.Notice == 'ResvPreempted' and not pre(FEAT.ResvNotMask_RESPRE))` | 이 단계에서 이 컨트롤러에 연결된 네임스페이스 하나에 가리지 않은 예약 알림이 생김 |
| `ResvAllRegs` | `pre(Resv.Type) in {'WEAR','EAAR'}` | 명령을 받을 때 모든 등록자가 보유자인 종류의 예약이 걸려 있음 |
| `ResvNamesNs` | `cmd.op != 'Sanitize' and cmd.NsidKind in {'Active','Inactive'}` | 명령이 대상 네임스페이스 하나를 지정함 |
| `ResvReads` | `cmd.op in {'Compare','Read','SecReceive','Verify'}` | 예약 규칙에서 읽기로 다루는 명령 (Figure 466) |
| `ResvSupported` | `IDC.ONCS_Resv and IDNS.RESCAP_Any` | 컨트롤러와 대상 네임스페이스가 모두 예약을 지원함 |
| `ResvWide` | `(ResvReads or ResvWrites) and (cmd.NsidKind == 'Broadcast' or cmd.op == 'Sanitize' or (cmd.op == 'FormatNVM' and FmtAll))` | 예약 규칙의 대상이면서 여러 네임스페이스에 영향을 주는 명령. NSID가 FFFFFFFFh인 명령, Sanitize, FNA에 따라 모든 네임스페이스에 적용되는 Format NVM이 든다 |
| `ResvWrites` | `cmd.op in {'DSM','Flush','FormatNVM','NsAttach','NsMgmt','Sanitize','SecSend','Write','WriteUncorrectable','WriteZeroes'}` | 예약 규칙에서 쓰기로 다루는 명령 (Figure 466) |
| `RetryDelay` | `ms(100 * (0 if Fail.DNR or not pre(FEAT.HostBehavior_ACRE) or Fail.CRD == 0 else (IDC.CRDT1 if Fail.CRD == 1 else (IDC.CRDT2 if Fail.CRD == 2 else IDC.CRDT3))))` | 실패한 명령의 CRD가 고른 재시도 지연 시간. CRD가 뜻을 갖지 않으면 0 |
| `Retryable` | `Fail.Decides and not Fail.DNR and Fail.Elapsed >= RetryDelay` | DNR이 0이고 재시도 지연이 지난 실패한 명령의 처리 방법을 정할 때임 |
| `RpmbAnyReply` | `RpmbObsCmd and cmd.op == 'SecReceive' and Frame.Target == cmd.NSSF and Done` | 관찰 대상 RPMB가 응답 프레임을 돌려주는 Security Receive를 성공으로 완료함. 인증 키가 없는 대상의 응답도 든다 |
| `RpmbCmd` | `cmd.op in {'SecSend','SecReceive'} and cmd.SECP == 'NvmeRpmb'` | RPMB에 접근하는 Security Send와 Security Receive |
| `RpmbKeyReply` | `RpmbObsCmd and cmd.op == 'SecReceive' and Frame.Target == cmd.NSSF and Done and RPMB.ReplyTo == 'KeyProgram'` | 관찰 대상 RPMB가 인증 키 프로그래밍의 응답 프레임을 돌려주는 Security Receive를 성공으로 완료함. 프로그래밍이 실패하여 키가 없는 경우도 든다 |
| `RpmbObsCmd` | `RpmbCmd and cmd.NSSF == RPMB.Obs` | 관찰 대상 RPMB에 보낸 명령 |
| `RpmbReply` | `RpmbObsCmd and cmd.op == 'SecReceive' and Frame.Target == cmd.NSSF and Done and pre(RPMB.KeySet)` | 인증 키가 있는 관찰 대상 RPMB가 응답 프레임을 돌려주는 Security Receive를 성공으로 완료함 |
| `RpmbSend` | `RpmbObsCmd and cmd.op == 'SecSend' and Frame.Target == cmd.NSSF` | 관찰 대상 RPMB에 요청 프레임을 바르게 보낸 Security Send |
| `RptEntryOut` | `RptOut and Rpt.Entry` | 성공한 Reservation Report가 살펴보는 항목을 돌려줌 |
| `RptOut` | `cmd.op == 'ResvReport' and cmd.NsidKind == 'Active' and Done` | 활성 네임스페이스에 대한 Reservation Report가 성공함 |
| `San.EventOutstanding` | `AE.Blocking in {'SanitizeCompleted','SanitizeUnexpectedDealloc'} or (AE.WatchRetained and AE.Watch in {'SanitizeCompleted','SanitizeUnexpectedDealloc'})` | 보고했지만 호스트가 아직 지우지 않았거나 보고를 기다리며 간직한 Sanitize 완료 비동기 이벤트(할당 해제를 동반한 완료 포함)가 있음 |
| `San.IsOverwrite` | `pre(LOG.San_SCDW10) % 8 == 3` | 진행 중인 Sanitize 작업이 덮어쓰기 방식임 |
| `San.PassCount` | `16 if San.ReqOWPASS == 0 else San.ReqOWPASS` | 진행 중인 덮어쓰기 작업의 전체 패스 수. 명령의 0h는 16을 뜻함 |
| `San.PeerAUSE` | `San.PeerCDW10 // 8 % 2 == 1` | 이 단계에서 다른 컨트롤러가 시작한 작업의 Allow Unrestricted Sanitize Exit 비트 |
| `San.ReqNDAS` | `pre(LOG.San_SCDW10) // 512 % 2 == 1` | 진행 중인 Sanitize 작업을 시작한 명령의 No-Deallocate After Sanitize 비트 (Command Dword 10의 비트 9) |
| `San.ReqOIPBP` | `pre(LOG.San_SCDW10) // 256 % 2 == 1` | 진행 중인 덮어쓰기 작업을 시작한 명령의 Overwrite Invert Pattern Between Passes 비트 (Command Dword 10의 비트 8) |
| `San.ReqOWPASS` | `pre(LOG.San_SCDW10) // 16 % 16` | 진행 중인 덮어쓰기 작업을 시작한 명령의 Overwrite Pass Count 필드 (Command Dword 10의 비트 7:4) |
| `SanBegins` | `(cmd.op == 'Sanitize' and StartsKind and Done and pre(San.State) != 'InProgress') or San.PeerBegins` | 이 컨트롤러가 성공으로 완료한 명령이나 같은 NVM 서브시스템의 다른 컨트롤러가 이 단계에서 Sanitize 작업을 시작함 |
| `SanFails` | `pre(San.State) == 'InProgress' and San.State in {'FailedRestricted','FailedUnrestricted'}` | 이 단계에서 Sanitize 작업이 실패로 끝남 |
| `SanHasFailed` | `pre(San.State) in {'FailedRestricted','FailedUnrestricted'}` | 가장 최근의 Sanitize 작업이 실패했고 아직 복구되지 않음 |
| `SanLogConsistent` | `SanLogMatches and (LOG.San_SCDW10 % 8 == 3 or LOG.San_Passes == 0) and LOG.San_GDE == (not San.DataWritten)` | Sanitize Status 로그의 SSTAT와 덮어쓰기 횟수와 Global Data Erased 비트가 실제 상태와 맞음 |
| `SanLogMatches` | `(LOG.San_SSTAT == 'InProgress') == (San.State == 'InProgress') and implies(San.State in {'FailedRestricted','FailedUnrestricted'}, LOG.San_SSTAT == 'Failed') and LOG.San_SSTAT != 'Reserved'` | Sanitize Status 로그의 SSTAT가 진행 중이거나 실패한 실제 Sanitize 상태와 일치하고 예약된 값이 아님 |
| `SanStarts` | `San.State == 'InProgress' and pre(San.State) != 'InProgress' and not San.PeerBegins` | 이 단계에서 다른 컨트롤러가 아니라 이 컨트롤러가 받은 명령으로 Sanitize 작업이 시작됨 |
| `SanSucceeds` | `pre(San.State) == 'InProgress' and San.State == 'Idle'` | 이 단계에서 Sanitize 작업이 성공으로 끝남 |
| `SanTimesValid` | `(LOG.San_EstOverwrite in {San.TimeOverwrite, 0xFFFFFFFF} or IDC.SANICAP_NODMMAS == 'Modified' or not IDC.SANICAP_Overwrite) and (LOG.San_EstBlockErase in {San.TimeBlockErase, 0xFFFFFFFF} or IDC.SANICAP_NODMMAS == 'Modified' or not IDC.SANICAP_Block) and (LOG.San_EstCryptoErase in {San.TimeCryptoErase, 0xFFFFFFFF} or IDC.SANICAP_NODMMAS == 'Modified' or not IDC.SANICAP_Crypto) and (LOG.San_EstOverwriteND in {San.TimeOverwrite + San.TimeExtra, 0xFFFFFFFF} or IDC.SANICAP_NODMMAS != 'Modified' or not IDC.SANICAP_Overwrite) and (LOG.San_EstBlockEraseND in {San.TimeBlockErase + San.TimeExtra, 0xFFFFFFFF} or IDC.SANICAP_NODMMAS != 'Modified' or not IDC.SANICAP_Block) and (LOG.San_EstCryptoEraseND in {San.TimeCryptoErase + San.TimeExtra, 0xFFFFFFFF} or IDC.SANICAP_NODMMAS != 'Modified' or not IDC.SANICAP_Crypto)` | 지원하는 방식의 예상 시간 필드가 실제 시간이거나 보고하지 않음을 뜻하는 FFFFFFFFh임 |
| `SanWorkLeft` | `pre(San.State) == 'InProgress' and (San.Work == 'Running' or San.ExtraLeft > 0)` | 진행 중인 Sanitize 작업이나 그에 딸린 추가 매체 변경이 아직 끝나지 않음 |
| `SanitizeAllows` | `cmd.op in {'Abort','AER','CreateIOCQ','CreateIOSQ','DeleteIOCQ','DeleteIOSQ','GetFeatures','Identify','KeepAlive'} or (cmd.op == 'GetLogPage' and cmd.LID in {'Error','Smart','ChangedNs','ResvNotification','SanitizeStatus','ANA'}) or (cmd.op == 'SetFeatures' and cmd.FID != 'NsWriteProtect') or (cmd.op in {'MiSend','MiReceive'} and cmd.MiAllowedInSan) or (cmd.op == 'VendorAdmin' and not cmd.VuTouchesUserData)` | Sanitize 작업 중과 실패 뒤에 허용되는 Admin 명령 (Figure 486) |
| `ScAct` | `cmd.op == 'VirtMgmt' and cmd.ForSC` | 살펴보는 부 컨트롤러를 대상으로 한 Virtualization Management |
| `ScHasMinimum` | `(not PCC.CRT_VQ or pre(SC.VqFlex) >= 2) and (not PCC.CRT_VI or pre(SC.ViFlex) >= 1)` | 명령을 받을 때 부 컨트롤러에 Online에 필요한 최소 자원(Admin 큐와 I/O 큐 하나씩 그리고 인터럽트 벡터 0)이 할당되어 있음 |
| `ScVfOff` | `SC.VfNo != 0 and (not SRIOV.VfEnable or SRIOV.NumVFs < SC.VfNo)` | SR-IOV 설정이 살펴보는 부 컨트롤러의 Virtual Function을 켜지 않음 |
| `SelectsSensor` | `SF.TMPSEL == Temp.Sensor or SF.TMPSEL == 15` | 명령이 살펴보는 온도 센서를 고름 |
| `SendsPi` | `cmd.op in {'Write','Compare'} and IDNS.PI != 'None' and not cmd.PRACT` | 호스트가 보호 정보를 블록마다 직접 전송하는 명령임 |
| `SentEscapes` | `cmd.ObsSentApp == 0xFFFF and (IDNS.PI != 'Type3' or cmd.ObsSentRef == 0xFFFFFFFF)` | 임의로 고른 블록에 전송하는 태그가 보호 정보 검사를 끄는 값임 (8.3.2절) |
| `SepMeta` | `cmd.op in {'Read','Write','Compare'} and IDNS.MS > 0 and not IDNS.MetaExtended` | 별도 버퍼로 메타데이터를 전송하는 명령 |
| `SetF` | `cmd.op == 'SetFeatures'` | Set Features 명령을 처리함 |
| `SetFDone` | `SetF and Done` | Set Features가 성공으로 완료됨 |
| `SetHmb` | `cmd.op == 'SetFeatures' and cmd.FID == 'HMB'` | Host Memory Buffer 기능의 Set Features |
| `SetReachesNs` | `cmd.NsidKind != 'Broadcast' or NS.AttachedHere` | 네임스페이스별 기능의 Set Features가 대상 네임스페이스에 적용됨. NSID가 FFFFFFFFh인 명령은 이 컨트롤러에 연결된 네임스페이스에만 적용함 |
| `SetsPower` | `cmd.op == 'SetFeatures' and cmd.FID == 'PowerMgmt'` | 전력 상태를 바꾸는 Set Features 명령 |
| `SetsWatched` | `cmd.op == 'SetFeatures' and cmd.FID == FV.FID` | 살펴보는 기능에 대한 Set Features 명령 |
| `SetsWps` | `cmd.op == 'SetFeatures' and cmd.FID == 'NsWriteProtect'` | 쓰기 보호 상태를 바꾸는 Set Features 명령 |
| `SfApplied` | `SF.Adjusted if FvAdjusted else SF.Value` | 이 Set Features가 성공하면 살펴보는 기능에 적용되는 값. 컨트롤러가 요청 값을 조정하는 기능이면 조정한 값이고 아니면 명령이 지정한 값 |
| `SglCounted` | `Sgl.DataLen + (Sgl.BucketLen if cmd.Xfer == 'FromCtrl' else 0)` | 전송 요구량과 비교하는 SGL의 길이. Bit Bucket은 목적지 버퍼일 때만 더한다 |
| `SglDword` | `UsesSgl and IDC.SGLS_Support == 'Dword' and Sgl.Type in {'DataBlock','Keyed'}` | dword 정렬과 단위를 요구하는 컨트롤러에 보낸 주소가 있는 Data Block 서술자 |
| `SglLinks` | `UsesSgl and Sgl.Type in {'Segment','LastSegment'}` | 살펴보는 서술자가 다음 세그먼트를 가리킴 |
| `SglMisaligned` | `UsesSgl and IDC.SGLS_Support == 'Dword' and ((Sgl.Type in {'DataBlock','Keyed'} and (Sgl.Addr % 4 != 0 or Sgl.Len % 4 != 0)) or (Sgl.Type == 'Transport' and Sgl.Len % 4 != 0))` | dword 정렬과 단위를 요구하는 컨트롤러에 보낸 Data Block 서술자의 주소나 길이가 4의 배수가 아님 |
| `SglSubBad` | `Sgl.SubType == 'Reserved' or (Sgl.SubType == 'Address' and Sgl.Type == 'Transport') or (Sgl.SubType == 'Offset' and Sgl.Type != 'Vendor' and (Sgl.Type not in {'DataBlock','Segment','LastSegment'} or Impl.Transport == 'PCIe' or not IDC.SGLS_Offset)) or (Sgl.SubType == 'TransportSpecific' and not Impl.SglTransportSub)` | 하위 종류가 그 서술자 종류와 전송 방식에서 예약된 값이거나 지원하지 않는 값임 (Figure 115) |
| `SglTypeBad` | `Sgl.Type == 'Reserved' or (Sgl.Type == 'BitBucket' and not IDC.SGLS_BitBucket) or (Sgl.Type == 'Keyed' and not IDC.SGLS_Keyed) or (Sgl.Type == 'Transport' and not IDC.SGLS_Transport) or (Sgl.Type == 'Vendor' and not Impl.SglVendor)` | 서술자 종류가 예약된 값이거나 지원하지 않는 값임 |
| `ShCrosses` | `ShToEvent < ShToNew` | Shadow Doorbell 항목의 갱신이 EventIdx 값을 넘어섬 (이전에는 이하였고 갱신 뒤에는 큼) |
| `ShSlot` | `(2 * Sh.Qid + (0 if Sh.IsSq else 1)) * pow2(2 + CAP.DSTRD)` | 살펴보는 큐의 항목이 놓이는 바이트 오프셋. 큐 번호마다 제출 큐와 완료 큐의 항목이 차례로 놓이고 항목 사이의 간격은 Doorbell 사이의 간격과 같음 (Figure 164) |
| `ShToEvent` | `(pre(Sh.EventIdx) - pre(Sh.Value) if pre(Sh.EventIdx) >= pre(Sh.Value) else pre(Sh.EventIdx) + Sh.Depth - pre(Sh.Value))` | 이전 Shadow Doorbell 값에서 EventIdx 값까지 큐의 순환 방향으로 잰 거리 |
| `ShToNew` | `(Sh.Value - pre(Sh.Value) if Sh.Value >= pre(Sh.Value) else Sh.Value + Sh.Depth - pre(Sh.Value))` | 이전 Shadow Doorbell 값에서 새 값까지 큐의 순환 방향으로 잰 거리 |
| `ShnRequested` | `changed(CC.SHN) and CC.SHN != 'None'` | 호스트가 셧다운 알림을 새로 씀 |
| `ShutdownWait` | `us(1000000) if IDC.RTD3E == 0 else IDC.RTD3E` | 셧다운 완료를 기다릴 최소 시간 |
| `SmartWarningByte` | `(1 if LOG.Smart_SpareLow else 0) + (2 if LOG.Smart_TempOut else 0) + (4 if LOG.Smart_Degraded else 0) + (8 if LOG.Smart_ReadOnly else 0) + (16 if LOG.Smart_BackupFailed else 0) + (32 if LOG.Smart_PmrDegraded else 0)` | SMART 로그의 Critical Warning 필드 값 |
| `SqFull` | `NextSqTail == Host.SqHead` | 제출 큐가 가득 참 (Head가 Tail의 바로 다음 위치임) |
| `StAbortCommand` | `cmd.op == 'SelfTest' and cmd.STC == 15 and Done` | 중단을 요청한 Device Self-test 명령이 성공함 |
| `StActive` | `pre(St.State) != 'Idle'` | 이 단계를 시작할 때 자체 시험이 진행 중임 |
| `StEnds` | `StActive and St.State == 'Idle' and LOG.SelfTest_Idx == 1` | 진행 중이던 자체 시험이 이 단계에서 끝났고 살펴보는 결과 구조가 그 시험의 결과를 담은 가장 최근 구조임 |
| `StFormatAborts` | `(FmtRan and (StFormatAll or (pre(St.NSID) != 0 and (cmd.NSID == 0xFFFFFFFF or cmd.NSID == pre(St.NSID))))) or St.PeerFormat == 'MustAbort'` | Figure 479에 따라 진행 중인 시험을 반드시 중단해야 하는 Format NVM을 이 컨트롤러나 같은 NVM 서브시스템의 다른 컨트롤러가 처리하여 성공했거나, 실패했더라도 NVM의 내용을 바꿈 |
| `StFormatAll` | `IDC.FNA_FormatAll if cmd.SES == 'None' else IDC.FNA_EraseAll` | Figure 479의 FNA 비트. 보안 삭제이면 비트 1이고 아니면 비트 0이다 |
| `StFormatHits` | `StFormatAborts or StFormatMayAbort` | Figure 479에서 진행 중인 시험을 반드시 중단하거나 중단할 수 있는 Format NVM이 성공함 |
| `StFormatMayAbort` | `(FmtRan and not StFormatAll and pre(St.NSID) == 0xFFFFFFFF and cmd.NSID != 0xFFFFFFFF) or St.PeerFormat == 'MayAbort'` | Figure 479에서 시험의 중단이 선택인 Format NVM을 이 컨트롤러나 같은 NVM 서브시스템의 다른 컨트롤러가 처리하여 성공했거나, 실패했더라도 NVM의 내용을 바꿈 |
| `StOthersBusy` | `IDC.DSTO_One and St.OthersRun` | NVM 서브시스템이 한 번에 자체 시험 하나만 지원하고 다른 컨트롤러가 시작한 시험이 진행 중임 |
| `StSharedEnds` | `IDC.DSTO_One and (St.OtherEnds or (St.OthersRun and StAbortCommand))` | 자체 시험 로그를 NVM 서브시스템이 함께 쓰고 다른 컨트롤러가 시작한 시험이 이 단계에서 끝나거나 이 컨트롤러가 받은 중단 명령으로 중단됨 |
| `StStandard` | `pre(St.State) in {'Short','Extended'}` | 이 단계를 시작할 때 짧은 시험이나 긴 시험이 진행 중임 |
| `StVendorEvent` | `pre(St.State) == 'Vendor' and (AnyReset or StFormatAborts or StFormatMayAbort)` | 규격이 결과를 정하지 않은 공급사 고유 시험 중에 리셋이나 포맷이 일어남 |
| `StaleAllowed` | `IDC.VWC_Present and Raw.CacheOn and not Raw.Fua and not Raw.Flushed and Raw.UncleanStop and not Raw.OnMedia` | 휘발성 쓰기 캐시의 데이터를 잃을 수 있는 다섯 조건이 모두 성립하고 그 쓰기의 데이터가 비휘발성 매체에 기록되지 못함 (6.4.2.1절) |
| `StartsKind` | `cmd.SANACT in {'BlockErase','Overwrite','CryptoErase'}` | Sanitize 명령이 작업의 시작을 요청함 |
| `StartsSt` | `cmd.op == 'SelfTest' and cmd.STC in {1, 2} and Done` | Device Self-test 명령으로 짧은 시험이나 긴 시험이 시작됨 |
| `StaysDtwin` | `pre(FEAT.PLMWindow_Window) == 'DTWIN' and FEAT.PLMWindow_Window == 'DTWIN'` | 대상 NVM Set이 이 단계의 앞뒤로 같은 DTWIN에 머묾 |
| `StdIO` | `cmd.op in {'Flush','Write','Read','WriteUncorrectable','Compare','WriteZeroes','DSM','Verify','ResvRegister','ResvReport','ResvAcquire','ResvRelease'}` | 규격이 정의한 NVM Command Set의 I/O 명령 (Figure 350) |
| `StdNvm` | `cmd.op in {'Flush','Write','Read','WriteUncorrectable','Compare','WriteZeroes','DSM','Verify','ResvRegister','ResvReport','ResvAcquire','ResvRelease'}` | Figure 350이 정의한 NVM Command Set의 명령 |
| `StoredEscapes` | `Pi.StoredApp == 0xFFFF and (IDNS.PI != 'Type3' or Pi.StoredRef == 0xFFFFFFFF)` | 임의로 고른 블록에 저장된 태그가 보호 정보 검사를 끄는 값임 (8.3.2절) |
| `StrAllocateOp` | `StrOp and cmd.op == 'DirReceive' and cmd.DOPER == 3` | 전용 스트림 자원의 할당 요청 |
| `StrOp` | `cmd.op in {'DirSend','DirReceive'} and cmd.DTYPE == 'Streams' and cmd.NsidKind == 'Active' and StreamsUsable` | 지시어가 켜진 네임스페이스에 보낸 Streams 지시어 동작 |
| `StrReleaseResOp` | `StrOp and cmd.op == 'DirSend' and cmd.DOPER == 2` | 전용 스트림 자원의 해제 요청 |
| `StreamConflict` | `StreamWrite and STR.SWS != 0 and STR.SWS_RemNPWG != 0 and IDNS.NPWG_RemSWS != 0` | 스트림을 지정한 쓰기에서 Stream Write Size와 권장 쓰기 크기 단위가 배수 관계가 아니어서 서로 어긋남 |
| `StreamRange` | `STR.Enabled and RNG.InStream` | 스트림에 연결된 논리 블록을 지정한 범위 |
| `StreamUnitFits` | `STR.SWS != 0 and STR.SWS <= 65536 and (IDNS.NOIOB == 0 or IDNS.NOIOB >= STR.SWS)` | Stream Write Size 하나가 명령 하나와 최적 I/O 경계 간격 안에 들어감 |
| `StreamWrite` | `WritesLba and STR.Enabled and cmd.DTYPE == 'Streams'` | 스트림을 지정한 쓰기 명령 |
| `StreamsLost` | `pre(DIR.StreamsOn) and not DIR.StreamsOn and not (SameHost.Enabled and SameHost.DirOn)` | 이 호스트가 대상 네임스페이스에서 Streams 지시어를 더는 쓸 수 없게 됨 |
| `StreamsSwitched` | `DirEnableOp and cmd.EnDtype == 'Streams' and cmd.NsidKind in {'Active','Broadcast'} and Done` | 대상 네임스페이스의 Streams 사용 상태를 바꾸는 명령이 성공함 |
| `StreamsUsable` | `IDC.OACS_Directives and Impl.Streams and pre(DIR.StreamsOn)` | 대상 네임스페이스에서 Streams 지시어를 쓸 수 있음 |
| `TableLastPage` | `(MTAB.TO + bytes(16 * (MXC.TS + 1)) - 1) // 4096` | MSI-X Table의 마지막 바이트가 있는 4KiB 페이지의 번호 (항목 하나는 16바이트) |
| `Therm.Tmt1Starts` | `HCTM.Action == 'Light' and pre(HCTM.Action) == 'None'` | 이 단계에서 호스트 제어 열 관리 기능이 성능 영향을 줄이는 열 관리 동작을 시작함. 성능 영향과 관계없는 동작에서 내려온 것은 온도가 TMT1을 넘어 오른 것이 아니므로 넣지 않음 |
| `Therm.Tmt2Starts` | `HCTM.Action == 'Heavy' and pre(HCTM.Action) != 'Heavy'` | 이 단계에서 호스트 제어 열 관리 기능이 성능 영향과 관계없는 열 관리 동작으로 전환함 |
| `UsesLbaStatus` | `ReadsLbaStatusLog or cmd.op == 'GetLbaStatus'` | Get LBA Status 기능을 사용하는 명령 |
| `UsesPrp` | `cmd.op != 'None' and cmd.Xfer != 'None' and cmd.PSDT == 'PRP' and not CreatesQ` | PRP로 데이터를 전송하는 명령. PRP1이 큐를 가리키는 큐 생성 명령은 제외한다 |
| `UsesSgl` | `cmd.op != 'None' and cmd.Xfer != 'None' and cmd.PSDT in {'SGL','SGLMeta'}` | SGL로 데이터를 전송하는 명령 |
| `UuidIsValid` | `FwNew.Uuid != 0 and FwNew.Uuid != NvmeInvalidUuid` | 이후 이미지의 살펴보는 항목에 유효한 UUID가 있음 |
| `UuidSlotReused` | `FwDl.Uuid != 0 and FwDl.Uuid != NvmeInvalidUuid and FwRun.Uuid != 0 and FwDl.Uuid != FwRun.Uuid` | 내려받은 이미지의 유효한 UUID가 실행 중인 이미지의 NVMe Invalid UUID나 다른 유효한 UUID를 대신함 |
| `VerifyRan` | `cmd.op == 'Verify' and cqe.status in {'Success','UnrecoveredRead','GuardCheck','AppTagCheck','RefTagCheck'}` | Verify가 매체의 블록을 검사하고 끝남 |
| `WireOrMsi` | `Int.Mode in {'Pin','MSI1','MSIn'}` | 핀 기반이나 단일 메시지 MSI나 다중 메시지 MSI를 쓰는 중임 (MSI-X가 아님) |
| `WpConditional` | `cmd.op in {'DirSend','SecReceive','SecSend','SetFeatures','VendorAdmin','DSM','VendorIO'}` | 매체를 바꾸지 않을 때만 허용되는 명령 (Figure 494의 주 1) |
| `WpListed` | `cmd.op in {'SelfTest','DirSend','DirReceive','GetFeatures','GetLogPage','Identify','NsAttach','SecReceive','SecSend','SetFeatures','VendorAdmin','Compare','DSM','Read','ResvRegister','ResvReport','ResvAcquire','ResvRelease','VendorIO','Flush','Verify'}` | 쓰기 보호된 네임스페이스를 지정해도 되는 명령 (Figure 494) |
| `WpProtected` | `pre(NS.WPS) != 'None'` | 명령을 받을 때 대상 네임스페이스가 쓰기 보호되어 있음 |
| `WriteBlocked` | `not pre(Resv.HostHolds) and (pre(Resv.Type) in {'WE','EA'} or (pre(Resv.Type) in {'WERO','EARO','WEAR','EAAR'} and not pre(Resv.HostRegistered)))` | 예약 때문에 이 호스트의 쓰기가 허용되지 않음 (Figure 466) |
| `WriteUnitFits` | `IDNS.NSFEAT_OPTPERF and (IDNS.NOIOB == 0 or IDNS.NOIOB > blocks(IDNS.NPWG))` | 권장 쓰기 단위 하나가 최적 I/O 경계 간격 안에 들어감 |
| `WritesBlocks` | `cmd.op in {'Write','WriteUncorrectable','WriteZeroes'}` | 지정한 블록의 내용을 바꾸는 I/O 명령 |
| `WritesBpRead` | `Reg.Access == 'Write' and Reg.Name == 'BPRSEL'` | 호스트가 BPRSEL을 써서 부트 파티션 읽기를 시작함 |
| `WritesCC` | `Reg.Access == 'Write' and Reg.Name == 'CC'` | 호스트가 CC를 씀 |
| `WritesLba` | `cmd.op in {'Write','WriteUncorrectable','WriteZeroes'}` | 권장 쓰기 크기와 정렬이 적용되는 명령 |
| `WritesNs` | `cmd.NsidKind == 'Active' and (cmd.op in {'Write','WriteUncorrectable','WriteZeroes','FormatNVM'} or (cmd.op in {'DSM','DirSend','SecReceive','SecSend','SetFeatures','VendorAdmin','VendorIO'} and cmd.WritesMedia and not (cmd.op == 'SetFeatures' and cmd.FID == 'HMB') and not (cmd.op == 'DirSend' and cmd.DTYPE in {'Identify','Streams'})))` | 대상 네임스페이스의 매체에 쓰는 명령. Write와 Write Uncorrectable과 Write Zeroes와 Format NVM은 언제나 해당하고 Dataset Management와 Directive Send와 Security Receive와 Security Send와 Set Features와 공급사 고유 명령은 요청한 동작이 매체를 바꾸려 할 때만 해당함 (Figure 494의 주 1). 호스트 메모리 버퍼의 설정과, 지시어를 켜고 끄거나 스트림의 식별자와 자원을 놓는 Directive Send는 네임스페이스의 매체에 쓰지 않으므로 제외함 |
| `WzDeallocForm` | `cmd.DEAC and Impl.DeallocZeroes` | Write Zeroes가 할당 해제를 요청했고 네임스페이스가 할당 해제된 블록을 0h로 읽게 할 수 있음 |
| `WzOnLba` | `cmd.op == 'WriteZeroes' and Done and IoHasLba` | 성공한 Write Zeroes의 범위에 관찰 대상 LBA가 있음 |
| `ZeroNsidOk` | `cmd.op == 'SelfTest' or cmd.op == 'GetLogPage' or (cmd.op in {'SetFeatures','GetFeatures'} and not FeatPerNs)` | NSID 0h가 컨트롤러 전체를 뜻하도록 따로 정해진 명령 |

## 열거형

### AeEvent

비동기 이벤트의 종류와 정보

| 값 | 설명 |
|---|---|
| `None` | 이 단계에서 보고하지 않음 |
| `InvalidRegister` | 오류 00h 잘못된 Doorbell 레지스터 쓰기 |
| `InvalidDoorbell` | 오류 01h 잘못된 Doorbell 값 |
| `DiagFailure` | 오류 02h |
| `PersistentInternal` | 오류 03h |
| `TransientInternal` | 오류 04h |
| `FwLoadError` | 오류 05h |
| `Reliability` | SMART 00h |
| `TempThreshold` | SMART 01h |
| `SpareBelow` | SMART 02h |
| `NsAttrChanged` | 알림 00h |
| `FwActivationStarting` | 알림 01h |
| `TelemetryChanged` | 알림 02h |
| `AnaChange` | 알림 03h |
| `PredLatEvent` | 알림 04h |
| `LbaStatusAlert` | 알림 05h |
| `EnduranceEvent` | 알림 06h |
| `ResvLogAvail` | NVM 00h |
| `SanitizeCompleted` | NVM 01h |
| `SanitizeUnexpectedDealloc` | NVM 02h |
| `VendorEvent` | 공급사 고유 |

### AeKind

비동기 이벤트 유형 (완료 큐 항목 Dword 0의 비트 2~0)

| 값 | 설명 |
|---|---|
| `Error` | 000b 오류 |
| `Smart` | 001b SMART / Health |
| `Notice` | 010b 알림 |
| `NvmCmd` | 110b NVM Command Set 고유 |
| `Vendor` | 111b 공급사 고유 |

### AeStep

호스트가 보고받은 이벤트를 처리하는 단계

| 값 | 설명 |
|---|---|
| `Idle` | 처리 중인 이벤트 없음 |
| `Disabling` | 보고를 끄는 Set Features의 완료를 기다림 |
| `Reading` | 로그를 읽는 Get Log Page의 완료를 기다림 |
| `Parsed` | 로그 분석을 마침 |

### AnaCheck

호스트가 ANA Group Descriptor의 변화를 판단하는 방법

| 값 | 설명 |
|---|---|
| `None` | 이 단계에서 판단하지 않음 |
| `ChangeCount` | 설명자의 Change Count를 비교함 |
| `Content` | 설명자의 내용을 비교함 |

### AnaState

네임스페이스와 컨트롤러 사이의 비대칭 접근 상태

| 값 | 설명 |
|---|---|
| `Optimized` | 01h |
| `NonOptimized` | 02h |
| `Inaccessible` | 03h |
| `PersistentLoss` | 04h |
| `Change` | 0Fh |

### Apw

활성 전력을 잰 작업 부하 (APW)

| 값 | 설명 |
|---|---|
| `NoWorkload` | 000b |
| `Workload1` | 001b |
| `Workload2` | 010b |
| `Reserved` | 011b~111b |

### Arb

중재 방식

| 값 | 설명 |
|---|---|
| `RR` | 000b Round Robin |
| `WRR` | 001b Weighted Round Robin with Urgent Priority Class |
| `Reserved` | 010b~110b |
| `Vendor` | 111b 공급사 고유 |

### ArbPick

중재가 고른 제출 큐의 우선순위 등급

| 값 | 설명 |
|---|---|
| `None` | 이 단계에서 고르지 않음 |
| `Admin` | Admin 제출 큐 |
| `Urgent` | Urgent 등급의 I/O 제출 큐 |
| `Weighted` | High나 Medium이나 Low 등급의 I/O 제출 큐 |

### AttachSel

Namespace Attachment의 동작 (SEL)

| 값 | 설명 |
|---|---|
| `None` | 해당 없음 |
| `Attach` | 0h 컨트롤러 연결 |
| `Detach` | 1h 컨트롤러 분리 |
| `Reserved` | 2h~Fh |

### Atype

Get LBA Status의 동작 종류 (ATYPE)

| 값 | 설명 |
|---|---|
| `Scan` | 10h 스캔을 하고 추적 목록에 없는 LBA와 있는 LBA를 돌려줌 |
| `TrackedOnly` | 11h 추적 목록에 있는 LBA만 돌려줌 |
| `Reserved` | 그 밖의 값 |

### BarUse

SR-IOV Capability의 VF BAR2가 나타내는 공간의 용도

| 값 | 설명 |
|---|---|
| `Unused` | 구현하지 않음 |
| `IndexData` | Index/Data Pair |
| `MsixOnly` | VF의 MSI-X 표와 PBA만 둠 |
| `Other` | 그 밖의 용도 |

### Brs

부트 읽기 상태 (BPINFO.BRS)

| 값 | 설명 |
|---|---|
| `None` | 00b 요청 없음 |
| `InProgress` | 01b 진행 중 |
| `Done` | 10b 성공 |
| `Error` | 11b 오류 |

### ByteFill

한 논리 블록에서 돌려준 데이터와 보호 정보를 뺀 메타데이터의 값

| 값 | 설명 |
|---|---|
| `Zeroes` | 모든 바이트가 0h |
| `Ones` | 모든 바이트가 FFh |
| `Other` | 그 밖의 값 |

### CmdView

완료를 받지 않은 명령을 호스트가 다루는 방법

| 값 | 설명 |
|---|---|
| `Waiting` | 완료를 계속 기다림 |
| `NotCompleted` | 완료되지 않은 것으로 처리함 |
| `Completed` | 완료된 것으로 처리함 |

### Cmpc

Get LBA Status의 완료 조건 (CMPC)

| 값 | 설명 |
|---|---|
| `NoIndication` | 0h 알리지 않음 |
| `LimitHit` | 1h MNDW가 정한 양을 전송하여 끝남 |
| `RangeDone` | 2h 지정한 범위 전체를 처리하여 끝남 |
| `Reserved` | 그 밖의 값 |

### Cns

Identify 명령이 요청하는 자료 구조 (CNS)

| 값 | 설명 |
|---|---|
| `None` | 해당 없음 |
| `Namespace` | 00h |
| `Controller` | 01h |
| `ActiveNsList` | 02h |
| `NsDescriptors` | 03h |
| `NvmSetList` | 04h |
| `AllocNsList` | 10h |
| `AllocNamespace` | 11h |
| `NsCtrlList` | 12h |
| `CtrlList` | 13h |
| `PrimaryCaps` | 14h |
| `SecondaryList` | 15h |
| `GranularityList` | 16h |
| `UuidList` | 17h |
| `OtherCns` | 그 밖의 값 |

### Cptpl

Reservation Register가 요청하는 전원 차단 후 유지 상태의 변경 (CPTPL)

| 값 | 설명 |
|---|---|
| `NoChange` | 00b |
| `Reserved` | 01b |
| `Clear` | 10b 유지하지 않음 |
| `Set` | 11b 유지함 |

### CreateBlock

네임스페이스 생성 명령을 중단한 이유

| 값 | 설명 |
|---|---|
| `None` | 중단하지 않음 |
| `Granularity` | 크기나 용량이 네임스페이스 입도의 배수가 아님 |
| `Other` | 그 밖의 이유 |

### Cse

명령 제출과 실행의 제한 (CSE)

| 값 | 설명 |
|---|---|
| `None` | 000b 제한 없음 |
| `SameNs` | 001b 같은 네임스페이스에 다른 명령이 없어야 함 |
| `AnyNs` | 010b 어떤 네임스페이스에도 다른 명령이 없어야 함 |

### Css

I/O 명령 집합 선택 (CC.CSS)

| 값 | 설명 |
|---|---|
| `NVM` | 000b NVM Command Set |
| `Reserved` | 001b~110b |
| `AdminOnly` | 111b Admin Command Set만 사용 |

### CtrlType

컨트롤러 종류 (CNTRLTYPE)

| 값 | 설명 |
|---|---|
| `NotReported` | 0h 보고하지 않음 |
| `IO` | 1h I/O 컨트롤러 |
| `Discovery` | 2h Discovery 컨트롤러 |
| `Admin` | 3h Administrative 컨트롤러 |

### DataDir

명령이 데이터를 전송하는 방향

| 값 | 설명 |
|---|---|
| `None` | 00b 전송 없음 |
| `ToCtrl` | 01b 호스트에서 컨트롤러로 |
| `FromCtrl` | 10b 컨트롤러에서 호스트로 |
| `Both` | 11b 양방향 |

### DataFrom

컨트롤러가 명령에 쓴 데이터를 가져온 곳

| 값 | 설명 |
|---|---|
| `Media` | 비휘발성 매체 |
| `Cache` | 휘발성 캐시 |

### DataPlace

명령의 데이터와 메타데이터가 놓인 위치

| 값 | 설명 |
|---|---|
| `None` | 전송할 데이터 없음 |
| `Host` | 전부 CMB와 PMR 밖 |
| `CMB` | 전부 CMB 안 |
| `CmbMixed` | 일부만 CMB 안 |
| `PMR` | 전부 PMR 안 |
| `PmrMixed` | 일부만 PMR 안 |

### DeallocValue

할당 해제된 블록에서 읽는 값의 표시 (DLFEAT 비트 2:0)

| 값 | 설명 |
|---|---|
| `NotReported` | 000b 알리지 않음 |
| `Zeroes` | 001b 모든 바이트가 0h |
| `Ones` | 010b 모든 바이트가 FFh |
| `Reserved` | 011b~111b |

### DirType

지시어 종류 (DTYPE)

| 값 | 설명 |
|---|---|
| `Identify` | 00h |
| `Streams` | 01h |
| `Other` | 그 밖의 값 |

### EgEvent

이 단계에 Endurance Group Information 로그의 Critical Warning에서 1로 바뀐 비트

| 값 | 설명 |
|---|---|
| `None` | 없음 |
| `SpareLow` | 비트 0 여분 용량이 임계값 아래임 |
| `Degraded` | 비트 2 신뢰성이 떨어짐 |
| `ReadOnly` | 비트 3 모든 네임스페이스가 읽기 전용이 됨 |

### EraseHow

보안 삭제를 수행한 방법

| 값 | 설명 |
|---|---|
| `None` | 삭제하지 않음 |
| `MediaErase` | 매체에 저장된 사용자 데이터를 직접 지움 |
| `KeyDelete` | 사용자 데이터를 암호화한 키를 지움 |

### ErrDrop

새 오류 항목을 넣으면서 버린 항목

| 값 | 설명 |
|---|---|
| `None` | 버린 항목 없음 |
| `Oldest` | 가장 오래된 항목 |
| `Other` | 가장 오래된 것이 아닌 항목 |

### ErrTransport

오류와 관련된 전송 계층

| 값 | 설명 |
|---|---|
| `None` | 전송 계층과 관계없는 오류 |
| `RDMA` | RDMA 전송 |
| `FC` | Fibre Channel 전송 |
| `TCP` | TCP 전송 |
| `Loopback` | 호스트 내부 전송 |

### ExtReset

Controller Reset 외의 Controller Level Reset 원인

| 값 | 설명 |
|---|---|
| `None` | 없음 |
| `Subsystem` | NVM Subsystem Reset |
| `Conventional` | PCI Express Conventional Reset |
| `FLR` | PCI Express Function Level Reset |

### Fid

기능 식별자 (Feature Identifier)

| 값 | 설명 |
|---|---|
| `None` | 해당 없음 |
| `Arbitration` | 01h |
| `PowerMgmt` | 02h |
| `LbaRange` | 03h |
| `TempThreshold` | 04h |
| `ErrorRecovery` | 05h |
| `VWC` | 06h |
| `NumQueues` | 07h |
| `IntCoalescing` | 08h |
| `IntVectorCfg` | 09h |
| `WriteAtomicity` | 0Ah |
| `AsyncEventCfg` | 0Bh |
| `APST` | 0Ch |
| `HMB` | 0Dh |
| `Timestamp` | 0Eh |
| `KATO` | 0Fh |
| `HCTM` | 10h |
| `NOPSC` | 11h |
| `RRL` | 12h |
| `PLMConfig` | 13h |
| `PLMWindow` | 14h |
| `LbaStatusInfo` | 15h |
| `HostBehavior` | 16h |
| `SanitizeConfig` | 17h |
| `EnduranceEvent` | 18h |
| `SwProgress` | 80h |
| `HostId` | 81h |
| `ResvNotMask` | 82h |
| `ResvPersist` | 83h |
| `NsWriteProtect` | 84h |
| `VendorFid` | C0h~FFh 공급사 고유 |
| `OtherFid` | 그 밖의 예약 또는 지원하지 않는 값 |

### FlushAll

NSID가 FFFFFFFFh인 Flush의 지원 표시 (VWC 비트 2:1)

| 값 | 설명 |
|---|---|
| `NotIndicated` | 00b 표시하지 않음 |
| `Reserved` | 01b |
| `Unsupported` | 10b 지원하지 않음 |
| `Supported` | 11b 지원함 |

### FmtPi

Format NVM이 요청하는 보호 정보 유형 (PI)

| 값 | 설명 |
|---|---|
| `None` | 000b 사용하지 않음 |
| `Type1` | 001b |
| `Type2` | 010b |
| `Type3` | 011b |
| `Reserved` | 100b~111b |

### Fuse

결합 명령에서의 위치 (FUSE)

| 값 | 설명 |
|---|---|
| `Normal` | 00b |
| `First` | 01b |
| `Second` | 10b |
| `Reserved` | 11b |

### FwReset

펌웨어 이미지를 활성화하는 데 필요한 리셋

| 값 | 설명 |
|---|---|
| `None` | 리셋이 필요하지 않거나 대기 중인 활성화가 없음 |
| `CtrlReset` | 모든 Controller Level Reset |
| `Subsystem` | NVM Subsystem Reset |
| `Conventional` | PCI Express Conventional Reset |

### GfSelect

Get Features가 요청하는 값의 종류 (SEL)

| 값 | 설명 |
|---|---|
| `Current` | 000b 현재 값 |
| `Default` | 001b 기본값 |
| `Saved` | 010b 저장 값 |
| `Capabilities` | 011b 지원하는 기능 정보 |
| `Reserved` | 100b~111b |

### GuardForm

돌려주거나 기록한 Guard 필드의 값

| 값 | 설명 |
|---|---|
| `Zero` | 0h |
| `AllOnes` | FFFFh |
| `Crc` | 데이터와 보호 대상 메타데이터로 계산한 CRC-16 |
| `Other` | 그 밖의 값 |

### HidForm

컨트롤러에 지정된 Host Identifier의 형식

| 값 | 설명 |
|---|---|
| `Unset` | 지정하지 않음 |
| `Bits64` | 64비트 |
| `Bits128` | 128비트 |

### HmbTarget

Host Memory Buffer와 관련된 메모리 영역

| 값 | 설명 |
|---|---|
| `None` | 접근 없음 |
| `List` | Host Memory Descriptor List |
| `Region` | 목록이 가리키는 호스트 메모리 영역 |

### HwErrCode

NVM Subsystem Hardware Error 이벤트의 코드 (Figure 224)

| 값 | 설명 |
|---|---|
| `Correctable` | 01h PCIe 정정 가능 오류 |
| `NonFatal` | 02h PCIe 정정 불가 비치명 오류 |
| `Fatal` | 03h PCIe 정정 불가 치명 오류 |
| `LinkStatus` | 04h PCIe Link Status 변경 |
| `LinkInactive` | 05h PCIe Link가 활성이 아님 |
| `SmartWarning` | 06h SMART Critical Warning |
| `GroupWarning` | 07h Endurance Group Critical Warning |
| `UnsafeShutdown` | 08h Unsafe Shutdown |
| `FatalStatus` | 09h CSTS.CFS 설정 |
| `DataIntegrity` | 0Ah 매체와 데이터 무결성 오류 상태 |

### IntMode

인터럽트 방식

| 값 | 설명 |
|---|---|
| `Pin` | 핀 기반 |
| `MSI1` | 단일 메시지 MSI |
| `MSIn` | 다중 메시지 MSI |
| `MSIX` | MSI-X |

### IntSent

컨트롤러가 호스트에 인터럽트를 알리는 데 쓴 수단

| 값 | 설명 |
|---|---|
| `None` | 보내지 않음 |
| `INTx` | INTx# 핀 |
| `MSI` | MSI 메시지 |
| `MSIX` | MSI-X 메시지 |

### IntStep

호스트가 살펴보는 벡터의 인터럽트를 처리하는 단계

| 값 | 설명 |
|---|---|
| `Idle` | 처리 중이 아님 |
| `Isr` | 인터럽트 서비스 루틴을 실행함 |
| `Deferred` | 지연 처리 루틴에서 완료 큐 항목을 처리하는 중 |
| `Finish` | 모든 항목을 처리하고 지연 처리 루틴을 끝냄 |

### LbaScan

호스트가 LBA Status Information 로그를 다 읽고 정한 조사 범위

| 값 | 설명 |
|---|---|
| `None` | 이 단계에서 정하지 않음 |
| `Nothing` | 조사하지 않음 |
| `Listed` | 로그의 설명자가 가리키는 범위 |
| `AllAttached` | 연결된 모든 네임스페이스의 전체 LBA 범위 |

### Lid

로그 페이지 식별자 (Log Page Identifier)

| 값 | 설명 |
|---|---|
| `None` | 해당 없음 |
| `Error` | 01h |
| `Smart` | 02h |
| `FwSlot` | 03h |
| `ChangedNs` | 04h |
| `CmdEffects` | 05h |
| `SelfTest` | 06h |
| `TelemetryHost` | 07h |
| `TelemetryCtrl` | 08h |
| `EnduranceGroup` | 09h |
| `PredLatPerSet` | 0Ah |
| `PredLatEvent` | 0Bh |
| `ANA` | 0Ch |
| `PersistentEvent` | 0Dh |
| `LbaStatus` | 0Eh |
| `EnduranceEvent` | 0Fh |
| `Discovery` | 70h |
| `ResvNotification` | 80h |
| `SanitizeStatus` | 81h |
| `VendorLid` | C0h~FFh 공급사 고유 |
| `OtherLid` | 그 밖의 예약 또는 지원하지 않는 값 |

### LinkState

PCI Express Link 전원 상태

| 값 | 설명 |
|---|---|
| `L0` | 정상 동작 |
| `L0s` |  |
| `L1` |  |
| `L2L3` | L2/L3 Ready |

### ListPlace

명령의 PRP List와 SGL이 놓인 위치

| 값 | 설명 |
|---|---|
| `None` | 목록 없음 |
| `Outside` | 모든 목록이 CMB 밖 |
| `CMB` | 모든 목록이 CMB 안 |
| `PerList` | 어떤 목록은 전부 CMB 안이고 다른 목록은 전부 밖이며 나뉜 목록은 없음 |
| `Split` | 목록 하나가 CMB 안팎에 나뉘어 있음 |

### MaskWay

호스트가 인터럽트를 가리거나 푸는 수단

| 값 | 설명 |
|---|---|
| `None` | 하지 않음 |
| `Register` | INTMS와 INTMC 레지스터 |
| `MsixTable` | MSI-X 인터럽트 마스크 표 |

### MemTarget

호스트가 준 주소가 가리키는 메모리

| 값 | 설명 |
|---|---|
| `Other` | CMB와 PMR이 아닌 메모리 |
| `CMB` | Controller Memory Buffer |
| `PMR` | Persistent Memory Region |

### Nidt

네임스페이스 식별 서술자의 유형 (NIDT)

| 값 | 설명 |
|---|---|
| `None` | 서술자 없음 |
| `EUI64` | 01h |
| `NGUID` | 02h |
| `UUID` | 03h |
| `Reserved` | 00h 또는 04h~FFh |

### Nodmmas

Sanitize 뒤의 추가 매체 변경 표시 (SANICAP.NODMMAS)

| 값 | 설명 |
|---|---|
| `NotDefined` | 00b 정의하지 않음 |
| `NotModified` | 01b 추가로 바꾸지 않음 |
| `Modified` | 10b 추가로 바꿈 |
| `Reserved` | 11b |

### NqnEnc

이름의 바이트열을 만든 부호화

| 값 | 설명 |
|---|---|
| `UTF8` | RFC 3629가 정한 UTF-8 |
| `Other` | 그 밖의 부호화 |

### NqnForm

NVMe Qualified Name의 형식

| 값 | 설명 |
|---|---|
| `None` | 이름을 제공하지 않음 |
| `Domain` | 날짜와 역순 도메인 이름을 쓰는 첫째 형식 |
| `Uuid` | UUID를 쓰는 둘째 형식 |

### NqnOwner

NVMe Qualified Name에 들어 있는 역순 도메인 이름

| 값 | 설명 |
|---|---|
| `NvmExpress` | org.nvmexpress |
| `Other` | 그 밖의 도메인 이름 |

### NqnParts

이름에서 nqn과 마침표 뒤의 구성

| 값 | 설명 |
|---|---|
| `Ordered` | 날짜와 마침표와 역순 도메인 이름과 콜론으로 시작하는 문자열이 이 차례로 빈틈없이 이어짐 |
| `Other` | 그 밖의 구성 |

### NqnPrefix

이름의 처음 네 바이트

| 값 | 설명 |
|---|---|
| `Nqn` | 문자열 nqn과 마침표 |
| `Other` | 그 밖의 바이트열 |

### NqnStart

호스트가 만든 이름의 처음 27바이트

| 값 | 설명 |
|---|---|
| `Dash` | 연월을 붙임표로 나눈 nqn.2014-08.org.nvmexpress와 쌍점 |
| `Dot` | 연월을 마침표로 나눈 nqn.2014.08.org.nvmexpress와 쌍점 |
| `Other` | 그 밖의 바이트열 |

### NsCause

이 단계에 네임스페이스 정보가 바뀐 원인

| 값 | 설명 |
|---|---|
| `None` | 바뀌지 않음 |
| `NUSE` | Namespace Utilization만 바뀜 |
| `ANAGRPID` | ANAGRPID 필드만 바뀜 |
| `CapacityByAna` | ANA 상태 변화 때문에 NUSE와 NVMCAP만 바뀜 |
| `FPI` | Format Progress Indicator만 바뀜 |
| `Attach` | 네임스페이스 연결 |
| `Detach` | 네임스페이스 분리 |
| `Delete` | 네임스페이스 삭제 |
| `Other` | 그 밖의 변화 |

### NsOp

Namespace Management의 동작 (SEL)

| 값 | 설명 |
|---|---|
| `None` | 해당 없음 |
| `Create` | 0h 생성 |
| `Delete` | 1h 삭제 |
| `Reserved` | 2h~Fh |

### NsidKind

명령의 NSID가 현재 가리키는 대상의 분류

| 값 | 설명 |
|---|---|
| `Zero` | 0h |
| `Active` | 이 컨트롤러에 연결된 네임스페이스 |
| `Inactive` | 할당되었으나 이 컨트롤러에 연결되지 않은 네임스페이스 |
| `Unallocated` | 유효 범위이나 할당되지 않은 번호 |
| `Invalid` | 유효 범위(1~NN) 밖의 번호 |
| `Broadcast` | FFFFFFFFh |

### Op

이 단계에서 컨트롤러가 처리하는 명령

| 값 | 설명 |
|---|---|
| `None` | 처리하는 명령 없음 |
| `DeleteIOSQ` | Admin 00h Delete I/O Submission Queue |
| `CreateIOSQ` | Admin 01h Create I/O Submission Queue |
| `GetLogPage` | Admin 02h Get Log Page |
| `DeleteIOCQ` | Admin 04h Delete I/O Completion Queue |
| `CreateIOCQ` | Admin 05h Create I/O Completion Queue |
| `Identify` | Admin 06h Identify |
| `Abort` | Admin 08h Abort |
| `SetFeatures` | Admin 09h Set Features |
| `GetFeatures` | Admin 0Ah Get Features |
| `AER` | Admin 0Ch Asynchronous Event Request |
| `NsMgmt` | Admin 0Dh Namespace Management |
| `FwCommit` | Admin 10h Firmware Commit |
| `FwDownload` | Admin 11h Firmware Image Download |
| `SelfTest` | Admin 14h Device Self-test |
| `NsAttach` | Admin 15h Namespace Attachment |
| `KeepAlive` | Admin 18h Keep Alive |
| `DirSend` | Admin 19h Directive Send |
| `DirReceive` | Admin 1Ah Directive Receive |
| `VirtMgmt` | Admin 1Ch Virtualization Management |
| `MiSend` | Admin 1Dh NVMe-MI Send |
| `MiReceive` | Admin 1Eh NVMe-MI Receive |
| `DbBufConfig` | Admin 7Ch Doorbell Buffer Config |
| `FormatNVM` | Admin 80h Format NVM (NVM Command Set) |
| `SecSend` | Admin 81h Security Send (NVM Command Set) |
| `SecReceive` | Admin 82h Security Receive (NVM Command Set) |
| `Sanitize` | Admin 84h Sanitize (NVM Command Set) |
| `GetLbaStatus` | Admin 86h Get LBA Status (NVM Command Set) |
| `OtherAdmin` | 예약되었거나 지원하지 않는 Admin opcode |
| `VendorAdmin` | 공급사 고유 Admin opcode (C0h~FFh) |
| `Flush` | I/O 00h Flush |
| `Write` | I/O 01h Write |
| `Read` | I/O 02h Read |
| `WriteUncorrectable` | I/O 04h Write Uncorrectable |
| `Compare` | I/O 05h Compare |
| `WriteZeroes` | I/O 08h Write Zeroes |
| `DSM` | I/O 09h Dataset Management |
| `Verify` | I/O 0Ch Verify |
| `ResvRegister` | I/O 0Dh Reservation Register |
| `ResvReport` | I/O 0Eh Reservation Report |
| `ResvAcquire` | I/O 11h Reservation Acquire |
| `ResvRelease` | I/O 15h Reservation Release |
| `OtherIO` | 예약되었거나 지원하지 않는 I/O opcode |
| `VendorIO` | 공급사 고유 I/O opcode (80h~FFh) |

### PciFn

컨트롤러가 속한 PCI Express Function의 종류

| 값 | 설명 |
|---|---|
| `Plain` | SR-IOV와 무관한 Function |
| `PF` | SR-IOV Physical Function |
| `VF` | SR-IOV Virtual Function |

### PeerResv

다른 호스트의 예약 명령이 성공하여 대상 네임스페이스에 생긴 변화

| 값 | 설명 |
|---|---|
| `None` | 없음 |
| `Acquires` | 다른 호스트가 예약을 얻음 |
| `Releases` | 다른 보유자의 해제나 등록 해제로 예약이 풀림 |
| `Clears` | 다른 호스트가 예약과 모든 등록을 제거함 |
| `PreemptsRegs` | 다른 호스트의 선점이 등록만 지움 |
| `PreemptsResv` | 다른 호스트의 선점이 예약을 새로 만듦 |

### PelAct

Persistent Event Log 요청의 Action 필드

| 값 | 설명 |
|---|---|
| `Read` | 00b 로그 데이터 읽기 |
| `Establish` | 01b 맥락을 만들고 로그 데이터 읽기 |
| `Release` | 10b 맥락 해제 |
| `Reserved` | 11b |

### PelKind

Persistent Event Log 이벤트의 종류 (Figure 217)

| 값 | 설명 |
|---|---|
| `SmartSnapshot` | 01h SMART / Health Log Snapshot |
| `FwCommit` | 02h Firmware Commit |
| `TimestampChange` | 03h Timestamp Change |
| `PowerOnReset` | 04h Power-on or Reset |
| `HwError` | 05h NVM Subsystem Hardware Error |
| `ChangeNs` | 06h Change Namespace |
| `FormatStart` | 07h Format NVM Start |
| `FormatDone` | 08h Format NVM Completion |
| `SanitizeStart` | 09h Sanitize Start |
| `SanitizeDone` | 0Ah Sanitize Completion |
| `SetFeature` | 0Bh Set Feature |
| `TelemetryCreate` | 0Ch Telemetry Log Create |
| `Thermal` | 0Dh Thermal Excursion |
| `Vendor` | DEh Vendor Specific Event |
| `TCG` | DFh TCG Defined Event |

### PelVendor

공급사 고유 이벤트를 정의한 공급사

| 값 | 설명 |
|---|---|
| `None` | 공급사 고유 이벤트가 아님 |
| `Selected` | 명령의 UUID Index가 가리키는 공급사 |
| `Manufacturer` | NVM 서브시스템 제조사 |
| `Other` | 그 밖의 공급사 |

### PerfOrder

비교할 전력 상태의 실제 성능을 대상 전력 상태와 견준 결과

| 값 | 설명 |
|---|---|
| `Better` | 더 좋음 (처리량이 더 높거나 지연이 더 낮음) |
| `Same` | 같음 (구현이 순위를 나누지 않을 만큼 차이가 작은 경우를 포함) |
| `Worse` | 더 나쁨 (처리량이 더 낮거나 지연이 더 높음) |

### PiOrigin

매체에 기록한 보호 정보의 출처

| 값 | 설명 |
|---|---|
| `None` | 보호 정보를 기록하지 않음 |
| `Host` | 호스트가 전송한 값 그대로 |
| `Generated` | 컨트롤러가 만든 값 |

### PiType

보호 정보 유형 (DPS)

| 값 | 설명 |
|---|---|
| `None` | 000b |
| `Type1` | 001b |
| `Type2` | 010b |
| `Type3` | 011b |

### PinLevel

신호선의 전압 수준

| 값 | 설명 |
|---|---|
| `Low` |  |
| `High` |  |

### Place

큐 메모리가 놓인 위치

| 값 | 설명 |
|---|---|
| `None` | 해당 없음 |
| `Outside` | 전부 CMB 밖 |
| `CMB` | 전부 CMB 안 |
| `Mixed` | 일부만 CMB 안 |

### PlmEvent

Predictable Latency Mode에서 일어난 사건

| 값 | 설명 |
|---|---|
| `None` | 없음 |
| `ReadsWarn` | 비트 0 DTWIN Reads Warning |
| `WritesWarn` | 비트 1 DTWIN Writes Warning |
| `TimeWarn` | 비트 2 DTWIN Time Warning |
| `AutoLimit` | 비트 14 한도 초과로 DTWIN에서 NDWIN으로 자율 전환 |
| `AutoExcursion` | 비트 15 Deterministic Excursion으로 DTWIN에서 NDWIN으로 자율 전환 |

### PlmWindow

Predictable Latency Mode의 구간

| 값 | 설명 |
|---|---|
| `None` | 모드가 꺼져 있음 |
| `DTWIN` | 001b Deterministic Window |
| `NDWIN` | 010b Non-Deterministic Window |

### Pmrtu

PMRTO의 시간 단위

| 값 | 설명 |
|---|---|
| `Ms500` | 00b 500밀리초 |
| `Minute` | 01b 1분 |

### PowerScale

활성 전력과 유휴 전력의 단위 (APS와 IPS)

| 값 | 설명 |
|---|---|
| `NotReported` | 00b 보고하지 않음 |
| `W0001` | 01b 0.0001W |
| `W01` | 10b 0.01W |
| `Reserved` | 11b |

### PrpKind

PRP List 항목의 쓰임

| 값 | 설명 |
|---|---|
| `None` | 사용하지 않음 |
| `Data` | 데이터가 있는 메모리 페이지 |
| `NextList` | 다음 PRP List 페이지 |

### Psdt

데이터 전송에 PRP를 쓰는지 SGL을 쓰는지 (PSDT)

| 값 | 설명 |
|---|---|
| `PRP` | 00b PRP 사용 |
| `SGL` | 01b SGL 사용. MPTR은 연속 버퍼의 주소 |
| `SGLMeta` | 10b SGL 사용. MPTR은 기술자 하나만 있는 SGL 세그먼트의 주소 |
| `Reserved` | 11b |

### PuKind

잠재적으로 복구할 수 없는 LBA의 종류

| 값 | 설명 |
|---|---|
| `None` | 복구할 수 없는 것으로 알려지지 않음 |
| `Tracked` | 컨트롤러의 추적 목록에 있음 |
| `Untracked` | 추적 목록에 없고 명령이 일으킨 스캔으로 찾아냄 |

### QRepair

동작이 손상된 I/O 큐를 되살리는 호스트의 단계

| 값 | 설명 |
|---|---|
| `Normal` | 손상된 큐가 없음 |
| `Delete` | 큐를 삭제해야 함 |
| `Create` | 큐를 다시 생성해야 함 |

### Racqa

Reservation Acquire의 동작 (RACQA)

| 값 | 설명 |
|---|---|
| `Acquire` | 000b 예약 획득 |
| `Preempt` | 001b 선점 |
| `PreemptAbort` | 010b 선점과 명령 중단 |
| `Reserved` | 011b~111b |

### ReadAge

읽기가 돌려준 데이터가 어느 명령의 결과인지

| 값 | 설명 |
|---|---|
| `Latest` | 읽기를 제출하기 전에 완료된 마지막 쓰기 |
| `Older` | 더 오래된 쓰기. 완료된 뒤에 시작된 다른 명령이 읽기를 제출하기 전에 그 블록을 바꾸거나 지우고 완료된 쓰기이다 |
| `Concurrent` | 마지막 쓰기나 읽기와 겹쳐 처리된 명령 가운데 더 오래된 쓰기가 아닌 것 (이런 명령 여럿의 데이터가 섞인 것도 여기에 든다) |
| `Other` | 어느 명령의 결과도 아닌 데이터 |

### ReadOrigin

Read가 돌려준 데이터가 어느 쓰기에서 왔는지

| 값 | 설명 |
|---|---|
| `None` | Read 데이터를 돌려주지 않음 |
| `Previous` | 실패한 쓰기보다 앞서 성공한 쓰기의 데이터 |
| `Failed` | 실패한 쓰기의 데이터 |
| `Mixed` | 둘이 섞이거나 어느 쪽도 아닌 데이터 |

### RecEffort

컨트롤러가 명령을 오류로 끝내기 전에 한 오류 복구의 정도

| 값 | 설명 |
|---|---|
| `None` | 복구를 시도하지 않음 |
| `Limited` | 정해 둔 한도 안에서만 시도함 |
| `Full` | 복구에 성공하거나 쓸 수 있는 복구 수단을 모두 쓸 때까지 시도함 |

### Recovery

호스트가 보고받은 오류에 대해 수행하는 복구

| 값 | 설명 |
|---|---|
| `None` | 복구하지 않음 |
| `Retry` | 명령만 다시 보냄 |
| `Reset` | 7.3절의 리셋 가운데 하나를 함 |

### RegName

접근 대상 컨트롤러 레지스터

| 값 | 설명 |
|---|---|
| `None` | 접근 없음 |
| `CAP` |  |
| `VS` |  |
| `INTMS` |  |
| `INTMC` |  |
| `CC` |  |
| `CSTS` |  |
| `NSSR` |  |
| `AQA` |  |
| `ASQ` |  |
| `ACQ` |  |
| `CMBLOC` |  |
| `CMBSZ` |  |
| `BPINFO` |  |
| `BPRSEL` |  |
| `BPMBL` |  |
| `CMBMSC` |  |
| `CMBSTS` |  |
| `PMRCAP` |  |
| `PMRCTL` |  |
| `PMRSTS` |  |
| `PMREBS` |  |
| `PMRSWTP` |  |
| `PMRMSCL` |  |
| `PMRMSCU` |  |
| `SQTDBL` | 제출 큐 Tail Doorbell |
| `CQHDBL` | 완료 큐 Head Doorbell |
| `Reserved` | 예약된 레지스터 |

### RegVia

레지스터 접근 경로

| 값 | 설명 |
|---|---|
| `None` | 접근 없음 |
| `Mmio` | 메모리 직접 매핑 |
| `IndexData` | Index/Data Pair |

### RegView

선택 레지스터를 읽을 때 보이는 내용

| 값 | 설명 |
|---|---|
| `Zero` | 전체가 0h |
| `Value` | 그 레지스터의 표에 정의된 필드 값 |

### RelCause

신뢰성 저하로 볼 수 있는 상황의 원인

| 값 | 설명 |
|---|---|
| `None` | 없음 |
| `MediaError` | 많은 매체 오류 |
| `InternalError` | 내부 오류 |
| `ReadOnlyFault` | 매체 이상으로 읽기 전용이 됨 |
| `ReadOnlyByWp` | 네임스페이스 쓰기 보호 상태가 바뀌어 읽기 전용이 됨 |
| `BackupFail` | 휘발성 메모리 백업 장치 고장 |

### ResetPlan

호스트가 NSSR이나 PCI Express의 수단으로 하는 리셋

| 값 | 설명 |
|---|---|
| `None` | 하지 않음 |
| `Subsystem` | NVM Subsystem Reset |
| `Other` | 그 밖의 Controller Level Reset |

### ResvNotice

이 컨트롤러에 생기는 예약 통지의 종류

| 값 | 설명 |
|---|---|
| `None` | 없음 |
| `RegPreempted` | 1h 등록 선점 |
| `ResvReleased` | 2h 예약 해제 |
| `ResvPreempted` | 3h 예약 선점 |

### ResvType

네임스페이스에 걸린 예약의 종류

| 값 | 설명 |
|---|---|
| `None` | 0h 예약 없음 |
| `WE` | 1h Write Exclusive |
| `EA` | 2h Exclusive Access |
| `WERO` | 3h Write Exclusive - Registrants Only |
| `EARO` | 4h Exclusive Access - Registrants Only |
| `WEAR` | 5h Write Exclusive - All Registrants |
| `EAAR` | 6h Exclusive Access - All Registrants |

### RetryVia

실패한 명령을 호스트가 처리하는 방법

| 값 | 설명 |
|---|---|
| `None` | 이 단계에서 정하지 않음 |
| `Same` | 같은 컨트롤러로 다시 제출함 |
| `Other` | 다른 컨트롤러를 거치는 경로로 다시 제출함 |
| `GiveUp` | 다시 제출하지 않고 실패로 처리함 |

### RoCause

매체가 읽기 전용이 된 원인

| 값 | 설명 |
|---|---|
| `None` | 읽기 전용이 아님 |
| `WriteProtection` | 네임스페이스 쓰기 보호 상태만이 원인임 |
| `Fault` | 매체 오류처럼 쓰기 보호가 아닌 원인이 있음 |

### RpmbLast

호스트가 어떤 RPMB 대상에 보내 성공으로 완료된 가장 최근의 명령

| 값 | 설명 |
|---|---|
| `None` | 아직 없음 |
| `KeyProgram` | 0001h를 담은 Security Send |
| `ReadCounter` | 0002h를 담은 Security Send |
| `DataWrite` | 0003h를 담은 Security Send |
| `DataRead` | 0004h를 담은 Security Send |
| `ResultRead` | 0005h를 담은 Security Send |
| `DcbWrite` | 0006h를 담은 Security Send |
| `DcbRead` | 0007h를 담은 Security Send |
| `Receive` | Security Receive |

### RpmbMedia

검사를 통과한 RPMB 쓰기를 매체에 기록한 결과

| 값 | 설명 |
|---|---|
| `Ok` | 기록함 |
| `WriteFails` | 데이터나 카운터나 결과를 기록하지 못함 |
| `OtherError` | 그 밖의 오류 |

### RpmbReadMedia

RPMB에서 요청한 데이터를 읽어 내는 동작의 결과

| 값 | 설명 |
|---|---|
| `Ok` | 모두 읽음 |
| `TransferFails` | 주소가 가리키는 자리에서 데이터를 옮기지 못함 |
| `OtherError` | 그 밖의 오류 |

### RpmbReq

RPMB 데이터 프레임의 요청 종류

| 값 | 설명 |
|---|---|
| `KeyProgram` | 0001h 인증 키 프로그래밍 |
| `ReadCounter` | 0002h 쓰기 카운터 읽기 |
| `DataWrite` | 0003h 인증된 데이터 쓰기 |
| `DataRead` | 0004h 인증된 데이터 읽기 |
| `ResultRead` | 0005h 결과 읽기 |
| `DcbWrite` | 0006h 인증된 장치 구성 블록 쓰기 |
| `DcbRead` | 0007h 인증된 장치 구성 블록 읽기 |
| `OtherReq` | 그 밖의 값 |

### RpmbResult

RPMB 동작의 결과 값 (Figure 469의 비트 6:0)

| 값 | 설명 |
|---|---|
| `Successful` | 00h |
| `GeneralFailure` | 01h |
| `AuthFailure` | 02h 인증 실패 |
| `CounterFailure` | 03h 카운터 불일치 |
| `AddrFailure` | 04h 주소 오류 |
| `WriteFailure` | 05h 쓰기 실패 또는 카운터 만료 |
| `ReadFailure` | 06h |
| `KeyNotSet` | 07h 인증 키가 아직 프로그램되지 않음 |
| `InvalidDcb` | 08h 잘못된 장치 구성 블록 |

### RpmbRspKind

RPMB 응답 프레임의 종류 (Figure 468)

| 값 | 설명 |
|---|---|
| `KeyProgrammed` | 0100h 인증 키 프로그래밍 응답 |
| `Counter` | 0200h 쓰기 카운터 읽기 응답 |
| `DataWritten` | 0300h 인증된 데이터 쓰기 응답 |
| `DataRead` | 0400h 인증된 데이터 읽기 응답 |
| `DcbWritten` | 0600h 장치 구성 블록 쓰기 응답 |
| `DcbRead` | 0700h 장치 구성 블록 읽기 응답 |
| `Other` | 그 밖의 값 |

### RpmbRspMac

RPMB 응답 프레임의 MAC 필드에 든 값

| 값 | 설명 |
|---|---|
| `Zero` | 모두 0 |
| `Computed` | 대상에 저장된 인증 키로 8.10.1절에 따라 계산한 MAC |
| `Wrong` | 그 밖의 값 |

### Rrega

Reservation Register의 동작 (RREGA)

| 값 | 설명 |
|---|---|
| `Register` | 000b 예약 키 등록 |
| `Unregister` | 001b 예약 키 등록 해제 |
| `Replace` | 010b 예약 키 교체 |
| `Reserved` | 011b~111b |

### Rrela

Reservation Release의 동작 (RRELA)

| 값 | 설명 |
|---|---|
| `Release` | 000b 예약 해제 |
| `Clear` | 001b 예약과 모든 등록 제거 |
| `Reserved` | 010b~111b |

### RstTarget

Controller Level Reset의 결과를 살펴볼 대상

| 값 | 설명 |
|---|---|
| `AdminQRegs` | AQA와 ASQ와 ACQ |
| `CMBMSC` | CMBMSC 레지스터 |
| `PMRMSC` | PMRMSCL과 PMRMSCU 레지스터 |
| `OtherRegs` | 3장이 정의한 그 밖의 컨트롤러 레지스터 |
| `Internal` | 기능 값 같은 내부 컨트롤러 상태 |

### SanLog

Sanitize Status 로그의 SSTAT 비트 2:0이 보고하는 상태

| 값 | 설명 |
|---|---|
| `Never` | 000b 한 번도 하지 않음 |
| `Completed` | 001b 성공으로 끝남 |
| `InProgress` | 010b 진행 중 |
| `Failed` | 011b 실패함 |
| `CompletedDealloc` | 100b 할당 해제를 동반하여 성공함 |
| `Reserved` | 101b~111b |

### SanState

NVM 서브시스템의 Sanitize 상태

| 값 | 설명 |
|---|---|
| `Idle` | 진행 중이거나 실패한 작업 없음 |
| `InProgress` | 진행 중 |
| `FailedRestricted` | 제한 모드 작업이 실패함 |
| `FailedUnrestricted` | 비제한 모드 작업이 실패함 |

### SanWork

진행 중인 Sanitize 작업에서 사용자 데이터를 바꾸는 부분의 진행 상태

| 값 | 설명 |
|---|---|
| `Running` | 수행 중 |
| `Succeeded` | 성공으로 끝남 |
| `Failed` | 실패함 |

### Sanact

Sanitize 명령이 요청하는 동작 (SANACT)

| 값 | 설명 |
|---|---|
| `ExitFailure` | 001b 실패 상태에서 벗어나기 |
| `BlockErase` | 010b |
| `Overwrite` | 011b |
| `CryptoErase` | 100b |
| `Reserved` | 000b 또는 101b~111b |

### ScReset

호스트가 부 컨트롤러에 수행하는 리셋

| 값 | 설명 |
|---|---|
| `None` | 리셋하지 않음 |
| `CtrlReset` | CC.EN을 0으로 지우는 Controller Reset |
| `FLR` | Function Level Reset |
| `Other` | 그 밖의 Controller Level Reset |

### ScState

부 컨트롤러의 상태

| 값 | 설명 |
|---|---|
| `Offline` | 호스트가 사용할 수 없음 |
| `Online` | 호스트가 사용할 수 있음 |

### Secp

보안 프로토콜 번호의 분류 (SECP)

| 값 | 설명 |
|---|---|
| `Discovery` | 00h 지원하는 보안 프로토콜의 정보 |
| `NvmeRpmb` | EAh NVMe 인터페이스용 |
| `Reserved` | SPC-4가 예약한 값 |
| `Other` | SPC-4가 정한 그 밖의 값 |

### ServeKind

비동작 전력 상태에서도 전력을 더 쓰는 처리

| 값 | 설명 |
|---|---|
| `None` | 없음 |
| `Mmio` | 메모리 매핑 레지스터나 구성 레지스터 접근의 처리 |
| `Admin` | Admin 명령과 그 명령이 시작한 백그라운드 동작의 처리 |
| `Background` | 컨트롤러가 스스로 시작한 백그라운드 동작 |

### Ses

Format NVM이 요청하는 보안 삭제의 종류 (SES)

| 값 | 설명 |
|---|---|
| `None` | 000b 요청하지 않음 |
| `UserData` | 001b User Data Erase |
| `Crypto` | 010b Cryptographic Erase |
| `Reserved` | 011b~111b |

### SglFor

SGL이 나타내는 버퍼

| 값 | 설명 |
|---|---|
| `Data` | 데이터 버퍼 |
| `Metadata` | 별도 메타데이터 버퍼 |

### SglSub

SGL 서술자의 하위 종류

| 값 | 설명 |
|---|---|
| `Address` | 0h 주소 필드가 메모리 주소 |
| `Offset` | 1h 주소 필드가 정해진 위치부터의 오프셋 |
| `TransportSpecific` | Ah~Fh 전송 방식이 정의함 |
| `Reserved` | 2h~9h |

### SglSupport

SGL 지원과 정렬 조건 (SGLS 비트 1~0)

| 값 | 설명 |
|---|---|
| `None` | 00b SGL을 지원하지 않음 |
| `Byte` | 01b 지원하며 정렬과 단위 조건 없음 |
| `Dword` | 10b 지원하며 Data Block의 주소와 길이에 dword 정렬과 단위를 요구함 |

### SglType

SGL 서술자의 종류

| 값 | 설명 |
|---|---|
| `DataBlock` | 0h Data Block |
| `BitBucket` | 1h Bit Bucket |
| `Segment` | 2h Segment |
| `LastSegment` | 3h Last Segment |
| `Keyed` | 4h Keyed Data Block |
| `Transport` | 5h Transport Data Block |
| `Reserved` | 6h~Eh |
| `Vendor` | Fh 공급사 고유 |

### Shn

셧다운 알림 (CC.SHN)

| 값 | 설명 |
|---|---|
| `None` | 00b |
| `Normal` | 01b |
| `Abrupt` | 10b |

### Shst

셧다운 상태 (CSTS.SHST)

| 값 | 설명 |
|---|---|
| `Normal` | 00b 정상 동작 |
| `Occurring` | 01b 처리 중 |
| `Complete` | 10b 완료 |

### StOutcome

자체 시험이 중단되지 않고 스스로 끝났을 때의 결과

| 값 | 설명 |
|---|---|
| `Passed` | 오류 없이 끝남 |
| `Fatal` | 치명적이거나 알 수 없는 오류로 끝까지 수행하지 못함 |
| `SegUnknown` | 실패한 segment가 있으나 어느 것인지 모름 |
| `SegKnown` | 실패한 segment가 있고 처음 실패한 segment를 앎 |

### StPeerFormat

다른 컨트롤러가 처리한 Format NVM이 진행 중인 자체 시험에 주는 영향 (Figure 479)

| 값 | 설명 |
|---|---|
| `None` | 그런 Format NVM이 없음 |
| `MustAbort` | 시험을 반드시 중단해야 함 |
| `MayAbort` | 시험을 중단할 수 있음 |

### StScope

자체 시험에 포함한 대상

| 값 | 설명 |
|---|---|
| `None` | 시작한 시험이 없음 |
| `ControllerOnly` | 컨트롤러만 |
| `OneNamespace` | 컨트롤러와 네임스페이스 하나 |
| `AllActive` | 컨트롤러와 시작할 때 활성인 모든 네임스페이스 |

### StState

자체 시험 진행 상태

| 값 | 설명 |
|---|---|
| `Idle` | 진행 중 아님 |
| `Short` | 짧은 시험 진행 중 |
| `Extended` | 긴 시험 진행 중 |
| `Vendor` | 공급사 고유 시험 진행 중 |

### Status

완료 큐 항목의 상태 (SCT와 SC의 조합)

| 값 | 설명 |
|---|---|
| `None` | 이 단계에서 명령이 완료되지 않음 |
| `Success` | 0h/00h Successful Completion |
| `InvalidOpcode` | 0h/01h Invalid Command Opcode |
| `InvalidField` | 0h/02h Invalid Field in Command |
| `CidConflict` | 0h/03h Command ID Conflict |
| `DataTransferError` | 0h/04h Data Transfer Error |
| `AbortedPowerLoss` | 0h/05h Commands Aborted due to Power Loss Notification |
| `InternalError` | 0h/06h Internal Error |
| `AbortRequested` | 0h/07h Command Abort Requested |
| `AbortedSqDeletion` | 0h/08h Command Aborted due to SQ Deletion |
| `FailedFused` | 0h/09h Command Aborted due to Failed Fused Command |
| `MissingFused` | 0h/0Ah Command Aborted due to Missing Fused Command |
| `InvalidNsOrFormat` | 0h/0Bh Invalid Namespace or Format |
| `SequenceError` | 0h/0Ch Command Sequence Error |
| `InvalidSglSegment` | 0h/0Dh Invalid SGL Segment Descriptor |
| `InvalidSglCount` | 0h/0Eh Invalid Number of SGL Descriptors |
| `DataSglLength` | 0h/0Fh Data SGL Length Invalid |
| `MetaSglLength` | 0h/10h Metadata SGL Length Invalid |
| `SglTypeInvalid` | 0h/11h SGL Descriptor Type Invalid |
| `InvalidCmbUse` | 0h/12h Invalid Use of Controller Memory Buffer |
| `PrpOffsetInvalid` | 0h/13h PRP Offset Invalid |
| `AtomicWriteExceeded` | 0h/14h Atomic Write Unit Exceeded |
| `OperationDenied` | 0h/15h Operation Denied |
| `SglOffsetInvalid` | 0h/16h SGL Offset Invalid |
| `HostIdInconsistent` | 0h/18h Host Identifier Inconsistent Format |
| `KeepAliveExpired` | 0h/19h Keep Alive Timer Expired |
| `KeepAliveInvalid` | 0h/1Ah Keep Alive Timeout Invalid |
| `AbortedPreempt` | 0h/1Bh Command Aborted due to Preempt and Abort |
| `SanitizeFailed` | 0h/1Ch Sanitize Failed |
| `SanitizeInProgress` | 0h/1Dh Sanitize In Progress |
| `SglGranularity` | 0h/1Eh SGL Data Block Granularity Invalid |
| `NotSupportedInCmb` | 0h/1Fh Command Not Supported for Queue in CMB |
| `NsWriteProtected` | 0h/20h Namespace is Write Protected |
| `CommandInterrupted` | 0h/21h Command Interrupted |
| `TransientTransport` | 0h/22h Transient Transport Error |
| `LbaOutOfRange` | 0h/80h LBA Out of Range |
| `CapacityExceeded` | 0h/81h Capacity Exceeded |
| `NsNotReady` | 0h/82h Namespace Not Ready |
| `ResvConflict` | 0h/83h Reservation Conflict |
| `FormatInProgress` | 0h/84h Format In Progress |
| `CqInvalid` | 1h/00h Completion Queue Invalid |
| `InvalidQid` | 1h/01h Invalid Queue Identifier |
| `InvalidQsize` | 1h/02h Invalid Queue Size |
| `AbortLimit` | 1h/03h Abort Command Limit Exceeded |
| `AerLimit` | 1h/05h Asynchronous Event Request Limit Exceeded |
| `InvalidFwSlot` | 1h/06h Invalid Firmware Slot |
| `InvalidFwImage` | 1h/07h Invalid Firmware Image |
| `InvalidVector` | 1h/08h Invalid Interrupt Vector |
| `InvalidLogPage` | 1h/09h Invalid Log Page |
| `InvalidFormat` | 1h/0Ah Invalid Format |
| `FwNeedsConvReset` | 1h/0Bh Firmware Activation Requires Conventional Reset |
| `InvalidQueueDeletion` | 1h/0Ch Invalid Queue Deletion |
| `FidNotSaveable` | 1h/0Dh Feature Identifier Not Saveable |
| `FeatNotChangeable` | 1h/0Eh Feature Not Changeable |
| `FeatNotNsSpecific` | 1h/0Fh Feature Not Namespace Specific |
| `FwNeedsSubsysReset` | 1h/10h Firmware Activation Requires NVM Subsystem Reset |
| `FwNeedsCtrlReset` | 1h/11h Firmware Activation Requires Controller Level Reset |
| `FwNeedsMaxTime` | 1h/12h Firmware Activation Requires Maximum Time Violation |
| `FwProhibited` | 1h/13h Firmware Activation Prohibited |
| `OverlappingRange` | 1h/14h Overlapping Range |
| `NsInsufficientCap` | 1h/15h Namespace Insufficient Capacity |
| `NsidUnavailable` | 1h/16h Namespace Identifier Unavailable |
| `NsAlreadyAttached` | 1h/18h Namespace Already Attached |
| `NsIsPrivate` | 1h/19h Namespace Is Private |
| `NsNotAttached` | 1h/1Ah Namespace Not Attached |
| `ThinProvUnsupported` | 1h/1Bh Thin Provisioning Not Supported |
| `CtrlListInvalid` | 1h/1Ch Controller List Invalid |
| `SelfTestInProgress` | 1h/1Dh Device Self-test In Progress |
| `BootPartWriteProhibited` | 1h/1Eh Boot Partition Write Prohibited |
| `InvalidCtrlId` | 1h/1Fh Invalid Controller Identifier |
| `InvalidSecCtrlState` | 1h/20h Invalid Secondary Controller State |
| `InvalidResourceCount` | 1h/21h Invalid Number of Controller Resources |
| `InvalidResourceId` | 1h/22h Invalid Resource Identifier |
| `SanitizePmrEnabled` | 1h/23h Sanitize Prohibited While Persistent Memory Region is Enabled |
| `AnaGroupInvalid` | 1h/24h ANA Group Identifier Invalid |
| `AnaAttachFailed` | 1h/25h ANA Attach Failed |
| `StreamResourceFailed` | 1h/7Fh Stream Resource Allocation Failed |
| `ConflictingAttributes` | 1h/80h Conflicting Attributes |
| `InvalidPI` | 1h/81h Invalid Protection Information |
| `WriteToReadOnly` | 1h/82h Attempted Write to Read Only Range |
| `WriteFault` | 2h/80h Write Fault |
| `UnrecoveredRead` | 2h/81h Unrecovered Read Error |
| `GuardCheck` | 2h/82h End-to-end Guard Check Error |
| `AppTagCheck` | 2h/83h End-to-end Application Tag Check Error |
| `RefTagCheck` | 2h/84h End-to-end Reference Tag Check Error |
| `CompareFailure` | 2h/85h Compare Failure |
| `AccessDenied` | 2h/86h Access Denied |
| `DeallocatedBlock` | 2h/87h Deallocated or Unwritten Logical Block |
| `InternalPathError` | 3h/00h Internal Path Error |
| `AnaPersistentLoss` | 3h/01h Asymmetric Access Persistent Loss |
| `AnaInaccessible` | 3h/02h Asymmetric Access Inaccessible |
| `AnaTransition` | 3h/03h Asymmetric Access Transition |
| `CtrlPathingError` | 3h/60h Controller Pathing Error |
| `HostPathingError` | 3h/70h Host Pathing Error |
| `AbortedByHost` | 3h/71h Command Aborted By Host |
| `OtherStatus` | 위 목록에 없는 상태 (공급사 고유 등) |

### SubsysIdBy

호스트가 NVM 서브시스템을 구별하는 데 쓰는 값

| 값 | 설명 |
|---|---|
| `None` | 구별하지 않음 |
| `SUBNQN` | Identify Controller의 SUBNQN 필드 |
| `Built` | 호스트가 다른 필드를 이어 붙여 만든 이름 |
| `Other` | 그 밖의 값 |

### SwPhase

컨트롤러를 다루는 호스트 소프트웨어의 단계

| 값 | 설명 |
|---|---|
| `Other` | 아래 두 경우가 아님 |
| `PrebootReady` | 부팅 전 소프트웨어가 컨트롤러의 적재와 초기화를 마침 |
| `OsReady` | 운영체제가 초기화를 마침 |

### TempKind

온도 임계값의 종류 (THSEL)

| 값 | 설명 |
|---|---|
| `Over` | 00b 과열 임계값 |
| `Under` | 01b 저온 임계값 |
| `Reserved` | 10b~11b |

### ThermAct

호스트 제어 열 관리 때문에 하고 있는 동작

| 값 | 설명 |
|---|---|
| `None` | 없음. 낮은 활성 전력 상태에 있었다면 그 이전의 활성 전력 상태로 돌아와 있음 |
| `Light` | 성능 영향을 줄이면서 온도를 낮추는 동작 |
| `Heavy` | 성능 영향과 관계없이 온도를 낮추는 동작 |

### TlpKind

컨트롤러가 보내는 PCI Express TLP의 종류

| 값 | 설명 |
|---|---|
| `None` | 보내지 않음 |
| `MemRead` | 메모리 읽기 요청 |
| `MemWrite` | 메모리 쓰기 요청 (MSI와 MSI-X 메시지 포함) |
| `IoReq` | I/O 요청 |
| `Completion` | 호스트의 요청에 대한 완료 |
| `Message` | 메시지 요청 |

### TlpRx

컨트롤러가 받은 TLP의 처리 결과

| 값 | 설명 |
|---|---|
| `None` | 받은 TLP 없음 |
| `Accepted` | 받아들여 처리함 |
| `Malformed` | Malformed TLP 오류로 처리함 |

### Transport

구현이 따르는 NVMe 전송 방식

| 값 | 설명 |
|---|---|
| `PCIe` | NVMe over PCIe |
| `Fabrics` | NVMe over Fabrics |

### TsOrigin

Timestamp Origin 필드의 값

| 값 | 설명 |
|---|---|
| `ClearedByReset` | 000b 리셋이 0으로 초기화함 |
| `HostSet` | 001b Set Features로 설정됨 |

### UidKind

네임스페이스를 구별하는 식별자의 종류

| 값 | 설명 |
|---|---|
| `EUI64` | Identify Namespace의 EUI64 필드 |
| `NGUID` | Identify Namespace의 NGUID 필드 |
| `UUID` | 유형 3h인 식별 서술자 |

### UuidEntry

UUID List 항목의 종류

| 값 | 설명 |
|---|---|
| `Zero` | 0h이며 목록의 끝을 나타냄 |
| `Invalid` | NVMe Invalid UUID |
| `Valid` | 0h도 NVMe Invalid UUID도 아닌 UUID |

### VecType

인터럽트 벡터의 종류

| 값 | 설명 |
|---|---|
| `INTx` | 핀 기반 |
| `MSI` |  |
| `MSIX` | MSI-X |

### VirtAct

Virtualization Management의 동작 (ACT)

| 값 | 설명 |
|---|---|
| `PrimaryAlloc` | 1h 주 컨트롤러 가변 자원 할당 |
| `ScOffline` | 7h 부 컨트롤러 Offline |
| `ScAssign` | 8h 부 컨트롤러 자원 할당 |
| `ScOnline` | 9h 부 컨트롤러 Online |
| `Reserved` | 그 밖의 값 |

### VirtRole

Virtualization Enhancements에서 이 컨트롤러의 역할

| 값 | 설명 |
|---|---|
| `None` | 해당 없음 |
| `Primary` | 주 컨트롤러 |
| `Secondary` | 부 컨트롤러 |

### VirtRt

Virtualization Management의 자원 종류 (RT)

| 값 | 설명 |
|---|---|
| `VQ` | 000b 큐 자원 |
| `VI` | 001b 인터럽트 자원 |
| `Reserved` | 그 밖의 값 |

### WpState

네임스페이스 쓰기 보호 상태

| 값 | 설명 |
|---|---|
| `None` | 000b 보호 안 함 |
| `Protected` | 001b |
| `UntilPowerCycle` | 010b |
| `Permanent` | 011b |

### Xfer

명령의 데이터 전송 방향

| 값 | 설명 |
|---|---|
| `None` | 전송 없음 |
| `ToCtrl` | 호스트에서 컨트롤러로 |
| `FromCtrl` | 컨트롤러에서 호스트로 |

## 용어

| 용어 | 뜻 |
|---|---|
| CMB | Controller Memory Buffer. 컨트롤러 안에 있는 범용 메모리 영역 (4.7절) |
| Composite Temperature | 컨트롤러와 연결된 네임스페이스의 현재 종합 온도 (Figure 198) |
| Controller Level Reset | 컨트롤러 하나를 초기 상태로 되돌리는 모든 리셋 (7.3.2절) |
| Controller Reset | CC.EN을 1에서 0으로 바꿔 일으키는 리셋 (7.3.2절) |
| Conventional Reset | PCI Express 규격의 Conventional Reset |
| Feature | Set Features와 Get Features가 다루는 컨트롤러 동작 설정 하나 (7.8절) |
| Function Level Reset | PCI Express Function 단위 리셋 |
| INTMC | 인터럽트 마스크 해제 레지스터 |
| INTMS | 인터럽트 마스크 설정 레지스터 |
| NVM Subsystem Reset | NVM 서브시스템 전체의 리셋 (7.3.1절) |
| PMR | Persistent Memory Region. PCI Express로 접근하는 영속 메모리 영역 (4.8절) |
| 가변 자원 | 주 컨트롤러와 부 컨트롤러 사이에서 할당을 바꿀 수 있는 컨트롤러 자원 (Flexible Resource, 8.5절) |
| 고정 자원 | 주 컨트롤러나 부 컨트롤러 하나에 영구히 할당된 컨트롤러 자원 (Private Resource, 8.5절) |
| 동작 전력 상태 | 컨트롤러가 I/O 명령을 처리하는 전력 상태 |
| 등록자 | 네임스페이스에 예약 키를 등록한 호스트 (Registrant, 8.8.2절) |
| 레지스터 공간 | BAR0과 BAR1이 가리키는 컨트롤러 레지스터의 메모리 영역 (3절) |
| 비동작 전력 상태 | 컨트롤러가 I/O 명령을 처리하지 않는 전력 상태 (8.4.1절) |
| 예약 보유자 | 예약이 걸린 네임스페이스에 모든 접근 권한을 가진 호스트 (Reservation Holder, Figure 465) |
| 탄력 버퍼 | PMR 쓰기를 비휘발성 매체로 옮기기 전에 담아 두는 버퍼 (3.1.21절) |

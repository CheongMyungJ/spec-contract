# Identify Controller 자료 구조 (CNS 01h)

컨트롤러의 구성과 능력을 알리는 4,096바이트 데이터이다. [5.15.2.2, Figure 251] 필드마다 보고할 값과 지켜야 하는 조건을 모았다. 기능의 동작은 "문서" 열을 따른다.

| 따로 있는 내용 | 문서 |
|---|---|
| Power State Descriptor(바이트 3071:2048) | [power-states.md](power-states.md) |
| 공급사 고유 영역(바이트 4095:3072) | [identify-vendor-fields.md](identify-vendor-fields.md) |
| CNTLID 매기는 방법 | [controller-id.md](controller-id.md) |
| 부 컨트롤러가 다르게 보고하는 값 | [secondary-controllers.md](secondary-controllers.md) |

## 공통 규칙

- 바이트 순서는 little endian이다. FGUID만 big endian이다. 문자열은 [spec-conventions.md](spec-conventions.md#ascii-문자열)를 따른다.
- 아래 표에 없는 바이트와 비트는 예약이며 [0h로 채운다](reserved-fields.md#컨트롤러가-반환하는-데이터). 바이트 255:240은 NVMe Management Interface 규격, 2047:1792는 NVMe over Fabrics 규격이 정한다. 우리 제품은 Fabrics를 지원하지 않으므로 2047:1792는 0h이다.
- 표의 값은 I/O 컨트롤러의 것이다. "관리 전용" 열은 [관리 전용 컨트롤러](controller-types.md)가 다르게 보고하는 값이고, 빈칸이면 같다.
- 보고한 능력과 실제 동작이 어긋나면 안 된다. 지원한다고 알린 명령을 [지원 명령 로그](commands-supported-log.md)에서 빼거나 Invalid Command Opcode로 중단하지 않는다. `[결정]`

## 식별과 컨트롤러의 특성 (바이트 255:00)

| 바이트 | 필드 | 값과 조건 | 관리 전용 | 문서 |
|---|---|---|---|---|
| 01:00, 03:02 | VID, SSVID | PCI 레지스터 ID, SS와 같은 값 | | [pci-header.md](pci-header.md) |
| 23:04, 63:24 | SN, MN | 제조할 때 정한 ASCII 문자열 | | [spec-conventions.md](spec-conventions.md#ascii-문자열) |
| 71:64 | FR | 실행 중인 펌웨어의 버전. 커밋만 된 펌웨어의 버전은 [바이트 3087:3080](identify-vendor-fields.md#활성화를-기다리는-펌웨어-바이트-30873080)에 있다 | | [firmware-slot-log.md](firmware-slot-log.md) |
| 72 | RAB | 3h | | [arbitration.md](arbitration.md#arbitration-기능-fid-01h) |
| 75:73 | IEEE | IEEE/RAC이 할당한 유효한 OUI여야 한다. 0h나 시험용 값으로 출하하지 않는다 `[결정]` | | [identifiers.md](identifiers.md#nguid의-구성) |
| 76 | CMIC | [아래](#cmic-바이트-76) | 비트 3은 0 | |
| 77 | MDTS | 7h(512 KiB). [부 컨트롤러](secondary-controllers.md#최대-전송-크기)는 6h(256 KiB) `[제품]` | | [data-pointer-check.md](data-pointer-check.md#전송과의-순서) |
| 79:78 | CNTLID | NVM subsystem 안에서 고유한 값 | | [controller-id.md](controller-id.md) |
| 83:80 | VER | 00010400h. VS 레지스터와 같은 값. **0h이면 안 된다** | | [controller-registers.md](controller-registers.md#레지스터-목록) |
| 87:84 | RTD3R | `[결정]` D3cold에서 돌아와 RDY=1이 될 때까지의 예상 시간(µs). 모델마다 재서 보고한다 | | |
| 91:88 | RTD3E | 14,600,000 | | [shutdown.md](shutdown.md#셧다운에-걸리는-시간과-rtd3e) |
| 95:92 | OAES | 00007B00h | 00005300h | [async-event-request.md](async-event-request.md#지원-보고-oaes) |
| 99:96 | CTRATT | [아래](#ctratt-바이트-9996) | 비트 1:0은 0 | |
| 101:100 | RRLS | 8010h `[결정]`. Level 4와 15. Read Recovery Level을 지원하면 두 비트는 반드시 1이다 | | [predictable-latency.md](predictable-latency.md#read-recovery-level-fid-12h) |
| 111 | CNTRLTYPE | 1h. **0h는 예약이며 쓰면 안 된다** | 3h | [controller-types.md](controller-types.md) |
| 127:112 | FGUID | [아래](#fguid-바이트-127112) | | |
| 129:128 | CRDT1 | 3(300 ms) `[제품]` | | [command-interrupted.md](command-interrupted.md) |
| 131:130 | CRDT2 | 20(2초) `[제품]` | | 위와 같음 |
| 133:132 | CRDT3 | 150(15초) `[제품]` | | 위와 같음 |

### CMIC (바이트 76)

| 비트 | 값 |
|---|---|
| 7:4 | 예약. 0 |
| 3 | ANA Reporting 지원. I/O 컨트롤러 1, 관리 전용 컨트롤러 0. [ana.md](ana.md#지원-보고) |
| 2 | SR-IOV Virtual Function이면 1, 아니면 0 |
| 1 | 1. 관리 전용 컨트롤러가 있으므로 컨트롤러는 늘 둘 이상이다 `[결정]` |
| 0 | NVM subsystem 포트가 둘 이상인 제품이면 1, 하나이면 0 |

### CTRATT (바이트 99:96)

I/O 컨트롤러는 0000027Fh, [부 컨트롤러](secondary-controllers.md)는 0000027Dh, 관리 전용 컨트롤러는 0000027Ch이다. `[결정]`

| 비트 | 필드 | 값 |
|---|---|---|
| 31:10 | 예약 | 0h |
| 9 | UUID List | [1](uuid-selection.md#지원) `[결정]` |
| 8 | SQ Associations | [0](sq-associations.md) `[결정]` |
| 5, 3 | Predictable Latency Mode, Read Recovery Levels | [1](predictable-latency.md#지원-보고) |
| 7 | Namespace Granularity | [0](namespace-granularity-list.md) `[결정]`. Namespace Management를 지원하지 않는 컨트롤러에서는 **반드시 0이다** |
| 6 | TBKAS | [1](keep-alive.md#지원) |
| 4, 2 | Endurance Groups, NVM Sets | [1](nvm-sets.md#보고) |
| 1 | Non-Operational Power State Permissive Mode | [1](power-states.md#절전-상태의-백그라운드-작업-fid-11h) `[결정]`. 부 컨트롤러, 관리 전용 컨트롤러, non-operational 상태가 없는 모델은 0 |
| 0 | 128비트 Host Identifier | [1](reservation.md#지원-보고). 관리 전용 컨트롤러는 FID 81h를 지원하지 않으므로 0 |

### FGUID (바이트 127:112)

드라이브(FRU)마다 세계에서 유일한 값이며 수명 동안 바뀌지 않는다. **같은 FRU의 모든 컨트롤러가 같은 값을 보고한다.** 관리 전용 컨트롤러와 부 컨트롤러도 같다.

`[결정]` 구현하고 다음과 같이 만든다. [NGUID](identifiers.md#nguid의-구성)의 만든 횟수는 1부터 시작하므로 겹치지 않는다.

| 바이트 | 내용 |
|---|---|
| 119:112 | Vendor specific extension identifier. 0h |
| 122:120 | IEEE 필드와 같은 OUI. big endian |
| 127:123 | NGUID에 쓰는 것과 같은, 드라이브마다 다른 Extension Identifier |

## Admin 명령과 관리 기능 (바이트 511:256)

| 바이트 | 필드 | 값과 조건 | 관리 전용 | 문서 |
|---|---|---|---|---|
| 257:256 | OACS | [admin-commands.md](admin-commands.md#지원-보고) | 비트 5, 7, 8은 0 | |
| 258 | ACL | 03h | | [abort.md](abort.md) |
| 259 | AERL | 03h | | [async-event-request.md](async-event-request.md) |
| 260 | FRMW | 19h. 슬롯 수(비트 3:1)는 **1~7이어야 한다** | | [firmware-update.md](firmware-update.md#슬롯과-지원-보고) |
| 261 | LPA | 1Eh | | [get-log-page.md](get-log-page.md#지원-보고-lpa) |
| 262 | ELPE | 3Fh | | [error-information-log.md](error-information-log.md) |
| 263 | NPSS | 지원하는 power state 수 − 1. 0~31 | | [power-states.md](power-states.md) |
| 264, 530 | AVSCC, NVSCC | 비트 0은 공급사 고유 명령이 모두 Figure 107의 형식을 쓰면 1, 아니면 0. 실제 형식대로 보고한다 `[결정]` | | |
| 265 | APSTA | 01h. 자율 전원 상태 전환을 지원한다 `[결정]`. non-operational 상태가 없는 모델이면 0h | 0h | [autonomous-power-state.md](autonomous-power-state.md#지원) |
| 267:266 | WCTEMP | 0157h(343 K) `[결정]`. 규격의 권장값이다. **0h이면 안 된다** | | [thermal-management.md](thermal-management.md) |
| 269:268 | CCTEMP | WCTEMP보다 4 K 이상 높은 설계값 `[결정]`([이유](sanitize-thermal-pause.md#멈추고-이어서-하는-온도)). **0h이면 안 된다** | | [smart-log.md](smart-log.md) |
| 271:270 | MTFA | 리셋 없는 활성화를 지원하므로 유효한 값이어야 한다. 실측값, 100 ms 단위 | | [firmware-update.md](firmware-update.md#mtfa에-넣는-시간) |
| 275:272, 279:276 | HMPRE, HMMIN | 00004000h, 00000800h `[결정]`. HMPRE ≥ HMMIN이어야 한다. 부 컨트롤러는 0h | 0h | [host-memory-buffer.md](host-memory-buffer.md#지원-보고) |
| 295:280 | TNVMCAP | NVM subsystem의 전체 용량(바이트). Namespace Management를 지원하면 필수이다. 네임스페이스를 만들거나 지워도 바뀌지 않는다. [Total NVM Set Capacity](nvm-sets.md#nvm-set-list-identify-cns-04h)와 같다 `[결정]` | | |
| 311:296 | UNVMCAP | 할당되지 않은 용량(바이트). Namespace Management를 지원하면 필수이다. 생성과 삭제를 완료하기 전에 갱신한다 `[결정]` | | [namespace-management.md](namespace-management.md#확정과-완료) |
| 315:312 | RPMBS | 00000002h([target 2개](rpmb.md#지원-범위)) `[결정]`. target 수가 0h가 아니므로 **Security Send와 Security Receive를 지원해야 한다**(OACS 비트 0=1). 모든 target의 능력은 같아야 한다. target 수가 0h인 모델이면 Access Size와 Total Size는 뜻이 없다 | | [rpmb.md](rpmb.md#지원-범위) |
| 317:316 | EDSTT | 전체 용량으로 계산. 1 TB마다 45분 `[제품]` | | [device-self-test-progress.md](device-self-test-progress.md#edstt-계산하기) |
| 318 | DSTO | 01h | | [device-self-test.md](device-self-test.md#명령-처리-cdw10-비트-30-stc) |
| 319 | FWUG | 01h | | [firmware-update.md](firmware-update.md#슬롯과-지원-보고) |
| 321:320 | KAS | 1h. Keep Alive는 Fabrics에서 필수, PCIe에서 선택이며 우리 제품은 지원한다 | | [keep-alive.md](keep-alive.md#지원) |
| 323:322 | HCTMA | 0001h `[제품]`. 1이므로 **FID 10h의 Set Features와 Get Features를 지원해야 한다** | 0h | [thermal-management.md](thermal-management.md) |
| 325:324 | MNTMT | WCTEMP − 30 K `[제품]` | 0h | 위와 같음 |
| 327:326 | MXTMT | WCTEMP − 2 K `[제품]` | 0h | 위와 같음 |
| 331:328 | SANICAP | 80000006h. 조건은 [아래](#sanicap의-조건) | | [sanitize-command.md](sanitize-command.md#지원-기능) |
| 335:332, 337:336 | HMMINDS, HMMAXD | 0h, 0080h `[결정]`. 부 컨트롤러는 0h | 0h | [host-memory-buffer.md](host-memory-buffer.md#지원-보고) |
| 339:338, 341:340 | NSETIDMAX, ENDGIDMAX | 1h | | [nvm-sets.md](nvm-sets.md#보고) |
| 342, 343, 347:344, 351:348 | ANATT, ANACAP, ANAGRPMAX, NANAGRPID | 14h, 5Bh, 4h, 4h. 조건은 [아래](#ana-필드의-조건) | 모두 0h | [ana.md](ana.md#지원-보고) |
| 355:352 | PELS | 100h | | [persistent-event-log.md](persistent-event-log.md) |

- Directives(OACS 비트 5)를 지원하는 컨트롤러는 Directive Send와 Directive Receive를 모두 지원해야 한다. [directives.md](directives.md#지원)
- Namespace Management(OACS 비트 3)를 지원하는 컨트롤러는 Namespace Management와 Namespace Attachment를 모두 지원해야 한다. [8.12]

### SANICAP의 조건

- Sanitize를 지원하면 0h가 아니어야 하고, 지원하지 않으면 0h여야 한다.
- 비트 2:0(지원하는 종류)이 000b이면 NODMMAS(비트 31:30)는 00b, NDI(비트 29)는 0이어야 한다.
- 비트 2:0이 000b가 아니면 1.4를 따르는 우리 제품은 NODMMAS를 00b로 보고할 수 없다.

### ANA 필드의 조건

| 필드 | ANA Reporting 지원 | 지원하지 않음 |
|---|---|---|
| ANATT, ANAGRPMAX | 0h가 아님 | 0h |
| NANAGRPID | 0h가 아니고 ANAGRPMAX 이하 | 0h |
| MNAN | 0h가 아니고 NN 이하 | |
| ANACAP 비트 7 | Namespace Management를 지원하지 않으면 0 | |

## NVM Command Set (바이트 1023:512)

| 바이트 | 필드 | 값과 조건 | 관리 전용 | 문서 |
|---|---|---|---|---|
| 512 | SQES | 66h. 비트 3:0은 **반드시 6**(64바이트) | 같은 값. I/O 큐가 없어 쓰이지 않는다 `[결정]` | [queues-and-doorbells.md](queues-and-doorbells.md#io-큐의-항목-크기) |
| 513 | CQES | 44h. 비트 3:0은 **반드시 4**(16바이트) | 위와 같음 | 위와 같음 |
| 515:514 | MAXCMD | 0h `[결정]`. Fabrics에서 필수, PCIe에서 선택이며 쓰지 않으면 0h여야 한다 | | |
| 519:516 | NN | 1,024 | | [namespace-management.md](namespace-management.md#지원) |
| 521:520 | ONCS | [아래](#oncs-바이트-521520) | 0050h | |
| 523:522 | FUSES | 0001h. 결합 명령에서는 **Compare가 첫째여야 한다** | 0h | [compare-and-write.md](compare-and-write.md#compare-and-write-결합-명령) |
| 524 | FNA | [아래](#fna-바이트-524) | | |
| 525 | VWC | 07h. 비트 2:1을 00b로 보고하면 안 된다(1.3 이하만 허용). 10b이면 NSID=FFFFFFFFh인 Flush를 Invalid Namespace or Format으로 실패시켜야 한다 | 00h `[결정]`. I/O 명령이 없다 | [write-cache.md](write-cache.md#지원-보고), [flush.md](flush.md#nsid--ffffffffh) |
| 527:526, 529:528 | AWUN, AWUPF | 00FFh, 0007h `[결정]`. AWUPF ≤ AWUN이어야 한다 | 0h `[결정]` | [atomicity.md](atomicity.md#보고하는-필드의-값-조건) |
| 531 | NWPC | 07h. 조건은 [아래](#nwpc의-조건) | 00h | [write-protection-state.md](write-protection-state.md#지원-보고) |
| 533:532 | ACWU | 0007h `[결정]`. Compare and Write를 지원하므로 유효한 값이어야 한다. 지원하지 않는 컨트롤러는 0h여야 한다 | 0h | [atomicity.md](atomicity.md#보고하는-필드의-값-조건) |
| 539:536 | SGLS | 000D0002h. 비트 18이 1이라 더 긴 SGL도 받는다. 0이면 SGL 길이가 전송할 양과 같아야 한다 | 0h `[결정]`. Admin 명령에는 SGL을 쓰지 않는다 | [sgl.md](sgl.md#지원-범위) |
| 543:540 | MNAN | 128 | | [namespace-management.md](namespace-management.md#지원) |
| 1023:768 | SUBNQN | 필수 | | [identifiers.md](identifiers.md#nvm-subsystem-nqn-subnqn) |

### ONCS (바이트 521:520)

| 비트 | 기능 | I/O | 관리 전용 |
|---|---|---|---|
| 15:8 | 예약 | 0h | 0h |
| 7, 2 | Verify, Dataset Management | 1 `[결정]` | 0 |
| 6 | [Timestamp](timestamp.md) | 1 | 1 |
| 5 | [예약(Reservation)](reservation.md#지원-보고) | 1 | 0 |
| 4 | [Save와 Select](get-features.md) | 1 | 1 |
| 3, 1 | [Write Zeroes](write-zeroes.md), [Write Uncorrectable](write-uncorrectable.md) | 1 `[결정]` | 0 |
| 0 | Compare. 결합 명령을 지원하므로 필요하다 | 1 | 0 |

### FNA (바이트 524)

| 비트 | 뜻 |
|---|---|
| 7:3 | 예약. 0 |
| 2 | 1이면 cryptographic erase 지원 |
| 1 | 1이면 secure erase가 NVM subsystem의 모든 네임스페이스에 적용됨 |
| 0 | 1이면 포맷(secure erase 제외)이 모든 네임스페이스에 적용됨. **이때는 모든 네임스페이스의 속성이 같아야 하고, 어느 하나를 포맷해도 전부 포맷된다** |

`[결정]` 실제 Format NVM의 동작대로 보고한다. cryptographic erase를 [지원하지 않으므로](format-nvm.md#암호화-지원) 비트 2는 0이다. 네임스페이스마다 포맷이 다를 수 있으므로 비트 0도 0이다. secure erase도 [지정한 네임스페이스에만](format-nvm.md#범위) 적용하므로 비트 1도 0이다. 따라서 FNA는 00h이다.

### NWPC의 조건

- 비트 0이 1이면 No Write Protect와 Write Protect 상태를 지원해야 한다. 0이면 비트 2:1도 00b여야 한다.
- 비트 1이나 2가 1이면 [RPMB의 Namespace Write Protection Authentication Control](rpmb.md#namespace-write-protection-authentication-control-바이트-02)을 지원해야 한다. [8.19.1]

## 리셋 없이 펌웨어를 활성화했을 때

`[제품]` 호스트는 초기화할 때 이 데이터를 한 번 읽고 다시 읽지 않는다. 쓰는 도중에 한도가 줄면 잘 보내던 명령이 실패한다. 그래서 활성화하기 전의 능력 값을 그대로 보고하고 지킨다.

- **다음 리셋 전까지** 바이트 3071:0을 활성화하기 전의 값으로 보고한다. 새 값이 더 크든 작든 같다. FR과 UNVMCAP만 예외이며 현재 값이다. 공급사 고유 영역도 [현재 값](identify-vendor-fields.md)이다. `[결정]`
- 보고만이 아니라 동작도 예전 값을 따른다. 예: MDTS가 512 KiB에서 256 KiB로 줄어든 펌웨어도 리셋 전까지 512 KiB 명령을 처리한다. 반대로 늘어났으면 리셋 전까지 예전 한도로 검사한다. `[제품]`
- `[결정]` 새 펌웨어가 예전 값대로 동작할 수 없으면 리셋 없이 활성화하지 않는다. [Firmware Activation Requires Conventional Reset](firmware-update.md#바로-활성화하기-ca011b)으로 완료한다. 포트가 둘 이상인 제품은 한 포트의 Conventional Reset으로 나머지 컨트롤러가 리셋되지 않으므로 Firmware Activation Requires NVM Subsystem Reset으로 한다.
- `[결정]` 다른 컨트롤러의 리셋으로 펌웨어가 바뀐, 자기는 리셋되지 않은 컨트롤러에도 똑같이 적용한다. 새 펌웨어가 예전 값대로 동작할 수 없으면 CA=001b, 010b도 Successful Completion 대신 Firmware Activation Requires NVM Subsystem Reset으로 완료해, 모든 컨트롤러가 함께 리셋될 때만 활성화한다.
- "다음 리셋"과 여러 번 활성화했을 때의 기준은 [지원 명령 로그](commands-supported-log.md#리셋-없이-펌웨어를-활성화했을-때)와 같다. 컨트롤러마다 자기에게 일어난 Controller Level Reset이다. `[제품]`

| 상황 | MDTS 보고 |
|---|---|
| MDTS=7h인 펌웨어에서 6h인 펌웨어로 리셋 없이 활성화 | 컨트롤러 A, B 모두 7h |
| 이어서 A에 Controller Reset | A는 6h, B는 7h |

## 호스트가 지키는 전제 (권장)

- MDTS를 넘는 명령을 보내지 않는다.
- 플랫폼은 종합 온도를 WCTEMP보다 낮게 유지하도록 애쓴다.
- 초기화한 뒤에도 바뀌는 [공급사 고유 필드](identify-vendor-fields.md)는 필요할 때 Identify를 다시 보내 읽는다.

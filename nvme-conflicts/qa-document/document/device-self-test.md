# Device Self-test 명령

컨트롤러와 매체를 백그라운드로 점검하는 명령(14h)이다. [5.8, 8.11] `[결정]` [부 컨트롤러](secondary-controllers.md#지원하지-않는-명령)를 뺀 모든 컨트롤러가 지원한다. [공장 진단 명령](factory-diagnostics.md)과는 다른 기능이며 사용자 데이터를 바꾸지 않는다.

## 점검 범위 (NSID)

| NSID | 범위 [5.8] |
|---|---|
| 0h | 네임스페이스를 넣지 않고 컨트롤러만 점검한다 |
| 1h~FFFFFFFEh | 지정한 네임스페이스를 넣는다 |
| 1h~FFFFFFFEh, invalid | Invalid Namespace or Format으로 중단 |
| 1h~FFFFFFFEh, inactive | Invalid Field in Command로 중단 |
| FFFFFFFFh | 점검을 **시작하는 시점**에 이 컨트롤러로 접근할 수 있는 모든 active 네임스페이스를 넣는다. 나중에 연결된 것은 넣지 않는다 |

- 0h는 이 명령에서 유효한 값이다. invalid NSID로 보고 중단하지 않는다.
- `[결정]` 그만두는 명령(STC=Fh)에서는 NSID를 검사하지 않는다.
- `[결정]` STC=Eh에서도 NSID를 위 표대로 검사하지만, 통과하면 값과 관계없이 컨트롤러만 점검한다. 도구가 기본값으로 FFFFFFFFh를 보내도 거절하지 않는다.

## 명령 처리 (CDW10 비트 3:0, STC)

[5.8, Figure 169]

| STC | 진행 중인 점검 없음 | 진행 중인 점검 있음 |
|---|---|---|
| 1h (short), 2h (extended) | 필드를 검사하고, 로그의 Current Device Self-test Operation을 STC 값으로 바꾸고, 점검을 시작한 뒤 성공으로 완료 | Device Self-test in Progress로 중단 |
| Fh (그만두기) | 로그를 바꾸지 않고 성공으로 완료 | 점검을 중단하고, 로그에 새 결과를 만들고, Current Device Self-test Operation을 0h로 바꾼 뒤 성공으로 완료 |
| Eh (제조사 고유) | 1h, 2h와 같은 순서로 [보호 회로와 DRAM 점검](device-self-test-vendor.md)을 시작한다. 로그의 값은 Eh `[제품]` | [아래](#점검이-겹칠-때) |
| 그 밖의 값 | 예약. Invalid Field in Command로 중단 | 왼쪽과 같음 |

- `[결정]` DSTO 비트 0을 1로 보고한다. 점검은 NVM subsystem에서 한 번에 하나만 하며, 진행 중인지도 subsystem 단위로 판단한다.
- 명령의 완료는 점검을 시작했다는 뜻이다. 결과는 [Device Self-test 로그](device-self-test-log.md)(LID 06h)로 알린다. [5.14.1.6]
- 걸리는 시간, 명령 때문에 멈추기, 리셋 뒤에 이어 하기는 [device-self-test-progress.md](device-self-test-progress.md)에 있다.
- 어떤 컨트롤러가 STC=Fh를 받았는지는 따지지 않는다. 다른 컨트롤러가 시작한 점검도 중단한다. `[결정]`

### 점검이 겹칠 때

- STC=Eh가 진행 중일 때 온 1h와 2h는 Device Self-test in Progress로 중단한다. [Figure 169]
- `[결정]` short나 extended가 진행 중일 때 온 Eh도 Device Self-test in Progress로 중단한다. 규격은 이 경우를 제조사에 맡긴다. DSTO 비트 0이 1이므로 둘을 함께 진행하지는 않는다. 진행 중인 점검은 그대로 계속하며, 호스트는 점검이 끝난 뒤 Eh를 다시 보낸다.

## 중단

"중단"은 점검을 그만두고, 결과를 로그에 넣고, Current Device Self-Test Operation을 0h로 바꾸는 것이다.

| 일 | short [8.11.1] | extended [8.11.2] | Eh `[결정]` | 결과 코드 |
|---|---|---|---|---|
| 점검하는 컨트롤러에 영향을 주는 Controller Level Reset | 중단 | [이어서 한다](device-self-test-progress.md#리셋과-전원-차단) | 중단 | 2h |
| 전원 차단 | 중단 | 이어서 한다 | 중단 | 2h |
| 다른 컨트롤러에만 영향을 주는 리셋 `[결정]` | 계속 | 계속 | 계속 | |
| sanitize 시작 [5.24] | 중단 | 중단 | 중단 | 9h |
| STC=Fh | 중단 | 중단 | 중단 | 1h |
| Format NVM | [아래](#format-nvm) | 왼쪽과 같음 | 계속 | 4h |
| 지정한 네임스페이스의 삭제나 분리 `[결정]` | 중단 | 중단 | 계속 | 3h |
| NSID=FFFFFFFFh로 시작한 뒤 일부 네임스페이스의 삭제나 분리 `[결정]` | 그 네임스페이스를 빼고 계속 | 왼쪽과 같음 | 계속 | |

- `[결정]` 거절된 명령으로는 중단하지 않는다. Sanitize는 실제로 시작할 때, Format NVM은 검사를 통과해 포맷을 시작하기 직전에 중단한다. 중단이 끝난 뒤에 지우기를 시작한다.
- `[결정]` 분리는 점검하는 컨트롤러에서 분리될 때만 해당한다.

### Format NVM

[Figure 479] FNA는 Identify Controller의 필드이다. secure erase를 하는 포맷은 FNA 비트 1을, 하지 않는 포맷은 비트 0을 본다.

| FNA 비트 | Format NVM의 NSID | Device Self-test의 NSID | 점검 |
|---|---|---|---|
| 0 | 할당된 NSID | active NSID | 두 값이 같으면 중단. 다르면 계속 `[결정]` |
| 0 | FFFFFFFFh | active NSID | 중단 |
| 0 | 할당된 NSID | FFFFFFFFh | 규격은 선택(Optional)이다. `[결정]` 중단하지 않고 그 네임스페이스를 빼고 계속 |
| 0 | FFFFFFFFh | FFFFFFFFh | 중단 |
| 0 | 모든 값 | 0h | 규격의 표에 없다. `[결정]` 네임스페이스를 점검하지 않으므로 계속 |
| 1 | 모든 값 | 모든 값(0h 포함) | 중단 |

- Optional을 계속으로 정한 것은 삭제할 때와 같게 하고, 몇 시간짜리 extended를 버리지 않기 위해서다.
- 계속하는 경우에는 포맷하는 동안 [멈췄다가](device-self-test-progress.md#명령-때문에-멈추기) 이어서 한다.

전원 차단 뒤의 복구 중에는 [power-loss-recovery.md](power-loss-recovery.md#복구-중의-admin-명령)를 따른다.

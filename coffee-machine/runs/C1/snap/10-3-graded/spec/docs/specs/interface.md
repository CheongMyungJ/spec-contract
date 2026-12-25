<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# interface 호출 방식과 시작 값

`controller.h`의 두 함수가 언제 무엇을 읽고 쓰는지 정한다. 다른 문서의 `주기`와 `직전 주기`는 여기서 정한 뜻이다.

상태: draft · 요구사항 2개 · 계약이 있는 요구사항 0개

## 요구사항

### IF-001 한 주기의 처리

**When** 100ms마다 `ctrl_step`이 불리면, 제어기는 그 호출의 `in`과 직전 주기의 값으로 이번 `주기`의 모든 값을 정해 같은 호출의 `out`에 써야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** 버튼과 스위치에 한 주기 안에 반응한다
- **검증:** 시험: 스위치 입력이 바뀐 호출의 출력에 결과가 바로 나온다
- **출처:** REQ-1

**계약 없음 (증명 대상 아님):** 함수 호출 규칙이며, 다른 모든 계약이 말하는 한 단계가 이 호출 하나이다

### IF-002 시작 값

**When** 전기가 들어와 `ctrl_init`이 불리면, 제어기는 `machine_state`는 0, `phase`는 Idle, `power_seen`, `espresso_seen`, `americano_seen`, `hot_water_seen`, `steam_seen`, `ack_seen`, `latte_seen`, `milk_clean_seen`, `descale_seen`, `cancel_seen`은 1, `pour`는 NoPour, `milk`는 NoMilk, `milk_line`은 Clean, `rinse`는 NoRinse, `descale`은 NoDescale, `queue1`과 `queue2`는 Empty, `pump_off_ms`는 2000, `heater_off_ms`는 1000, 나머지 출력과 내부 값은 모두 0으로 두고, 이 시작 값을 첫 `ctrl_step`의 직전 주기 값으로 써야 한다

- **분류:** 인터페이스 · 필수 · EARS 이벤트
- **근거:** 처음에는 꺼져 있고, 그때 이미 눌려 있던 버튼은 누른 것으로 치지 않는다
- **검증:** 시험: 첫 호출부터 전원 버튼이 1이면 꺼진 채 있고, 0이 된 뒤 다시 1이 된 주기에 켜진다
- **출처:** REQ-54, REQ-56-A1, REQ-1-A5, REQ-1-A1, REQ-10-A3, REQ-18-A6, REQ-26-A9, REQ-35-A3, REQ-35-A2, REQ-40-A4

**계약 없음 (증명 대상 아님):** 시작 값은 사전의 init에 있고, 그 값에서 시작하는 모든 실행에서 성질을 증명한다

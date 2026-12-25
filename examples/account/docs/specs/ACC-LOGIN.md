<!-- specc가 생성한 문서입니다. 직접 고치지 말고 specs/, dictionary/의 YAML을 고치세요. -->

# ACC-LOGIN 로그인과 계정 잠금

연속 실패 횟수에 따른 로그인 응답과 잠금 해제를 정합니다.

상태: active · 요구사항 5개 · 계약이 있는 요구사항 5개

## 요구사항

### ACC-001 잠긴 계정의 로그인 거부

**While** 관리자 해제 요청이 없고 직전 상태에서 `IsLocked`가 참인 동안, **When** 사용자가 로그인을 요청하면, 인증 서비스는 비밀번호 일치 여부와 관계없이 `Locked`로 응답하고 `Failures`를 유지해야 한다

- **분류:** 보안 · 필수 · EARS 복합
- **근거:** 잠금 이후의 추측 시도를 막는다
- **검증:** 시험: 잠긴 계정에 올바른 비밀번호를 보내도 거부된다
- **출처:** REQ-1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Login and pre(IsLocked) and not AdminUnlock` | `Result == 'Locked' and stable(Failures)` | 증명됨 |

### ACC-002 실패 횟수 증가

**While** 관리자 해제 요청이 없고 직전 상태에서 `IsLocked`가 거짓인 동안, **When** 일치하지 않는 비밀번호로 로그인을 요청하면, 인증 서비스는 `BadPassword`로 응답하고 `Failures`를 1 늘려야 한다

- **분류:** 보안 · 필수 · EARS 복합
- **근거:** 연속 실패를 세어 잠금 시점을 정한다
- **검증:** 시험: 틀린 비밀번호마다 횟수가 1씩 늘어난다
- **출처:** REQ-1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Login and not PasswordOk and not pre(IsLocked) and not AdminUnlock` | `Result == 'BadPassword' and Failures == pre(Failures) + 1` | 증명됨 |

### ACC-003 성공 시 횟수 초기화

**While** 관리자 해제 요청이 없고 직전 상태에서 `IsLocked`가 거짓인 동안, **When** 일치하는 비밀번호로 로그인을 요청하면, 인증 서비스는 `Ok`로 응답하고 `Failures`를 0으로 되돌려야 한다

- **분류:** 기능 · 필수 · EARS 복합
- **근거:** 연속 실패만 세기 위해서이다
- **검증:** 시험: 성공 직후 횟수가 0이다
- **출처:** REQ-1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `Login and PasswordOk and not pre(IsLocked) and not AdminUnlock` | `Result == 'Ok' and Failures == 0` | 증명됨 |

### ACC-004 관리자 잠금 해제

**When** 관리자가 잠금 해제를 요청하면, 인증 서비스는 같은 시점의 로그인 요청보다 먼저 처리해 `Failures`를 0으로 되돌려야 한다

- **분류:** 보안 · 필수 · EARS 이벤트
- **근거:** 잠금을 푸는 유일한 방법이다
- **검증:** 시험: 해제 요청 후 횟수가 0이다
- **출처:** REQ-1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `AdminUnlock` | `Failures == 0` | 증명됨 |

### ACC-005 응답이 없는 경우

**If** 로그인 요청이 없거나 관리자 해제 요청과 겹치면, 인증 서비스는 `Result`를 `None`으로 두어 다시 요청하게 해야 한다

- **분류:** 인터페이스 · 필수 · EARS 이상 상황
- **근거:** 해제와 로그인이 동시에 처리되어 결과가 갈리는 것을 막는다
- **검증:** 시험: 해제와 겹친 로그인 요청에는 성공이나 실패로 응답하지 않는다
- **출처:** REQ-1

| 계약 | 조건 | 보장 | 판정 |
|---|---|---|---|
| C1 | `not Login or AdminUnlock` | `Result == 'None'` | 증명됨 |

## 증명된 성질

| ID | 성질 | 식 | 판정 |
|---|---|---|---|
| ACC-P1 | 관리자 해제 없이는 잠긴 계정이 풀리지 않는다 | `implies(pre(IsLocked) and not AdminUnlock, IsLocked)` | 증명됨 (1단계 귀납) |
| ACC-P2 | 잠긴 계정은 로그인에 성공하지 못한다 | `implies(pre(IsLocked), Result != 'Ok')` | 증명됨 (1단계 귀납) |
| ACC-P3 | 실패 횟수는 허용 횟수를 넘지 않는다 | `Failures <= MaxFail` | 증명됨 (1단계 귀납) |

## 상황 예

솔버가 조건마다 경계의 안팎에서 고른 예이고, 마지막 칸은 사람이 확인했는지입니다. 빌드할 때마다 계약이 지금도 같은 결과를 내는지 다시 증명합니다.

| ID | 상황 | 결과 | 사람 확인 |
|---|---|---|---|
| ACC-LOGIN-S1 | 허용 횟수 6, 이미 6번 틀려 잠긴 계정에 틀린 비밀번호로 로그인 → 잠김으로 거부하고 횟수는 6 그대로 (`MaxFail`=6, `Login`=참, `PasswordOk`=거짓, `AdminUnlock`=거짓, `pre(Failures)`=6) | `Failures`=6, `Result`=Locked | 확인 필요 |
| ACC-LOGIN-S2 | 허용 횟수 6, 잠긴 계정에 아무 요청도 없음 → 응답이 없고 계속 잠겨 있다 (`MaxFail`=6, `Login`=거짓, `AdminUnlock`=거짓, `pre(Failures)`=6) | `Failures`=6, `Result`=None | 확인 필요 |
| ACC-LOGIN-S3 | 허용 횟수 6, 5번 틀린 계정에 또 틀린 비밀번호 → 비밀번호 불일치로 응답하고 횟수가 6이 되어 잠긴다 (`MaxFail`=6, `Login`=참, `PasswordOk`=거짓, `AdminUnlock`=거짓, `pre(Failures)`=5) | `Failures`=6, `Result`=BadPassword | 확인 필요 |
| ACC-LOGIN-S4 | 허용 횟수 6, 잠긴 계정에 로그인과 관리자 해제가 동시에 들어옴 → 해제만 처리해 횟수가 0이 되고, 로그인에는 답하지 않는다 (`MaxFail`=6, `Login`=참, `AdminUnlock`=참, `pre(Failures)`=6) | `Failures`=0, `Result`=None | 확인 필요 |
| ACC-LOGIN-S5 | 허용 횟수 6, 5번 틀린 계정에 아무 요청도 없음 (비밀번호 칸이 틀린 값) → 응답이 없고 횟수는 5 그대로 (`MaxFail`=6, `Login`=거짓, `PasswordOk`=거짓, `AdminUnlock`=거짓, `pre(Failures)`=5) | `Failures`=5, `Result`=None | 확인 필요 |
| ACC-LOGIN-S6 | 허용 횟수 6, 5번 틀린 계정에 올바른 비밀번호 → 로그인에 성공하고 횟수가 0이 된다 (`MaxFail`=6, `Login`=참, `PasswordOk`=참, `AdminUnlock`=거짓, `pre(Failures)`=5) | `Failures`=0, `Result`=Ok | 확인 필요 |
| ACC-LOGIN-S7 | 허용 횟수 6, 5번 틀린 계정에 틀린 비밀번호와 관리자 해제가 동시에 들어옴 → 횟수가 0이 되고, 로그인에는 답하지 않는다 (`MaxFail`=6, `Login`=참, `PasswordOk`=거짓, `AdminUnlock`=참, `pre(Failures)`=5) | `Failures`=0, `Result`=None | 확인 필요 |
| ACC-LOGIN-S8 | 허용 횟수 6, 5번 틀린 계정에 아무 요청도 없음 (비밀번호 칸이 올바른 값) → 응답이 없고 횟수는 5 그대로 (`MaxFail`=6, `Login`=거짓, `PasswordOk`=참, `AdminUnlock`=거짓, `pre(Failures)`=5) | `Failures`=5, `Result`=None | 확인 필요 |
| ACC-LOGIN-S9 | 허용 횟수 6, 잠긴 계정에 올바른 비밀번호 → 그래도 잠김으로 거부하고 횟수는 6 그대로 (`MaxFail`=6, `Login`=참, `PasswordOk`=참, `AdminUnlock`=거짓, `pre(Failures)`=6) | `Failures`=6, `Result`=Locked | 확인 필요 |
| ACC-LOGIN-S10 | 허용 횟수 6, 5번 틀린 계정에 올바른 비밀번호와 관리자 해제가 동시에 들어옴 → 횟수가 0이 되고, 로그인에는 답하지 않는다 (`MaxFail`=6, `Login`=참, `PasswordOk`=참, `AdminUnlock`=참, `pre(Failures)`=5) | `Failures`=0, `Result`=None | 확인 필요 |

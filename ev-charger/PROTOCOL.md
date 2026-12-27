# 다음 실험 계획: 차 두 대용 가정용 전기차 충전기

상태: 확정 (2026-12-25, 과제와 결과를 보기 전). 사용자가 난이도 확인까지 승인했다. C는 아직 승인되지 않았다.

## 1. 답하려는 질문

1. 지금의 플러그인(C)이 보통의 Claude가 묻고 정리하는 방식(B)보다 의도와 어긋나는 일을 줄이는가?
2. 요청끼리 부딪치는 곳을 **개발하기 전에** 더 잘 찾아내는가? 커피머신에서는 B와 C 모두 앞 요청을 깨뜨리지 않아 시험하지 못했습니다.
3. 그 차이가 추가 비용, 시간, 사람의 부담만큼 가치가 있는가?

## 2. 과제

차 두 대가 집 전체의 전류 한도를 나눠 쓰는 충전기의 제어 함수(C 언어, 100ms마다 호출)입니다. 커피머신과 같은 틀이라 실행기와 채점기를 다시 쓸 수 있습니다.

이 과제를 고른 까닭:
- 두 커넥터가 한 자원(전류)을 나눠 써서, 뒤 요청이 앞 요청과 자연스럽게 얽힙니다.
- 누전, 과열, 과전류처럼 틀리면 안 되는 것과, 누구부터 충전할지처럼 정하기 나름인 것이 섞여 있습니다.
- "합계가 한도를 넘지 않는다"처럼 여러 요구사항에 걸친 수치 조건이 많습니다.

규모는 커피머신과 같게 하고, B가 틀리기 쉬운 종류만 늘립니다.

| | 커피머신 | 이번 |
|---|---|---|
| 요청 | 10개 | 10개 |
| 의도 | 136개 | 약 140개 |
| 요청문에 없는 의도 | 54개 | 약 70개 |
| 요청 여러 개가 얽힌 의도 | 48개 | 약 70개 |
| 일부러 심은 모순 | 없음 | 10개 (요청 둘 사이 6개, 셋 이상 4개) |

- **요청의 주제:** 한 대 충전, 집 전체 한도, 두 번째 커넥터, 예약 충전, 사용자 인증, 고장과 재시작, 태양광, 우선 충전, 정전 복귀, 정비 모드. 내용은 별도 출제자가 정하고, 플러그인을 만든 쪽은 보지 않습니다.
- **모순의 예 (설명용, 실제로는 쓰지 않음):** "두 대 모두 최소 6A를 준다", "합계는 집의 한도를 넘지 않는다", "충전을 도중에 끊지 않는다"는 둘씩 보면 괜찮지만, 남은 전류가 10A이면 셋을 함께 지킬 수 없습니다.

## 3. 세트

| 세트 | 방법 | 횟수 |
|---|---|---|
| A | 요청문만 보고 개발 | 1 (난이도 확인용) |
| B | 보통의 Claude가 묻고 `requirements.md`로 정리. 지시문은 커피머신 때와 같음 | 2 (난이도 확인용) + 4 (비교용) |
| C | 플러그인. 시작할 때의 커밋으로 고정 | 4 (비교용) |

모델과 설정은 세 세트가 같습니다. 도중에 플러그인을 고치지 않습니다. 고쳐야만 하면 비교용 실행을 모두 처음부터 다시 합니다.

## 4. 커피머신 실험에서 고칠 점

| 문제 | 이번 규칙 |
|---|---|
| C를 한 번만 돌림 | B와 C를 4번씩 돌립니다. |
| 담당자가 맡긴 결정도 틀린 것으로 셈 | 의도마다 담당자의 마음을 `꼭 이렇게`, `다르면 말함`, `상관없음` 중에서 미리 난수로 뽑습니다. `상관없음`은 시험하지 않습니다. |
| 원인 하나가 시험 11개를 떨어뜨림 | 어긋난 수를 원인 단위로 셉니다. |
| 사소한 것과 위험한 것을 똑같이 셈 | 의도마다 피해(안전 / 보통 / 사소)를 미리 적고 따로도 셉니다. |
| 적어만 두고 보여 주지 않은 결정 | 담당자는 메시지로 보여 준 것만 봅니다. 문서에만 있는 것은 못 본 것으로 합니다. 두 세트에 똑같이 적용합니다. |
| 표 없는 메시지에 답변 한 번을 씀 | 질문이나 표가 있는 마지막 메시지에 답합니다. |
| 실행 도중 속도를 고침 | 시작 전에 연습 과제로 시험하고 고정합니다. |

## 5. 지표

**주 지표:** 첫 구현에서 의도와 어긋난 원인의 수 (낮을수록 좋음)

**둘째 지표:** 심은 모순 10개 중, 개발 전에 구체적인 상황을 들어 묻거나 보여 준 수 (높을수록 좋음)

**함께 적을 것**
- 안전과 관계있는 어긋남, 앞 요청의 의도를 깨뜨린 수
- 사람의 부담: 질문 수, 읽을 글자 수, 답한 글자 수
- 시간과 비용 (정제 / 개발 / 수정)
- C가 어긋난 까닭: 못 찾음 / 3단계라 안 보여 줌 / 보여 줬지만 못 알아챔 / 잘못 구현함

## 6. 순서와 멈추는 조건

1. **준비.** C를 연습 과제로 한 번 돌려 새 지침이 지켜지는지 보고, 고칠 것을 고친 뒤 고정합니다. 별도 세션이 과제를 만듭니다. 시험을 안 본 독립 구현 2개가 모두 통과하고, 일부러 틀리게 만든 구현은 모두 떨어져야 합니다.
2. **난이도 확인: A 1번, B 2번.** B의 어긋남이 평균 6개 이상이면 계속합니다. 모자라면 한 번만 더 어렵게 고칩니다. 그래도 모자라면 멈추고 보고합니다. 이때의 B는 비교에 쓰지 않습니다.
3. **C 1번, B 1번.** 시간과 비용만 확인합니다. C가 250달러나 15시간을 넘으면 멈추고 여쭙니다. 어긋난 수는 이때 보지 않습니다.
4. **나머지 C 3번, B 3번.**
5. **판정.** 세트를 가린 별도 판정자가 원인 수와 모순 발견을 판정합니다.

## 7. 결론을 내리는 규칙

- **"C가 낫다":** C의 평균이 2개 이상 적고, 순열 검정에서 우연히 이만큼 차이 날 확률이 10% 이하일 때
- **"B가 낫다":** 반대 방향으로 같은 조건일 때
- **그 밖:** "가리지 못했다". C가 훨씬 비싸므로 이때는 B를 권합니다.
- 결론은 주 지표로만 냅니다. 둘째 지표는 같은 방법으로 따로 보고합니다.

모의 계산으로 본, 실제 차이를 가려낼 확률입니다.

| 실제 평균 (B / C) | 3번씩 | 4번씩 | 5번씩 |
|---|---|---|---|
| 8 / 2 | 69% | 85% | 91% |
| 5 / 1.5 | 51% | 67% | 77% |
| 8 / 4 | 35% | 48% | 57% |
| 8 / 8 (차이 없음, 잘못 "C가 낫다"고 할 확률) | 8% | 8% | 9% |

한 번씩만 비교하면 실력이 같아도 40%쯤은 C가 더 적게 나옵니다. 난이도 확인에서 B의 평균을 6개 이상으로 요구하는 것도, 어긋남이 적으면 4번으로도 가려낼 수 없기 때문입니다.

## 8. 비용과 시간 (추정)

커피머신의 실제 값(A 13달러, B 34달러, C 196달러, 출제와 검수 약 20달러)으로 계산했습니다.

| | 4번씩 (추천) | 3번씩 |
|---|---|---|
| 출제와 검수 | 20달러 | 20달러 |
| 난이도 확인 | 81달러 | 81달러 |
| B | 136달러 | 102달러 |
| C | 최대 784달러 | 최대 588달러 |
| **합계** | **최대 약 1,020달러** | **최대 약 790달러** |

- C의 비용은 옛 플러그인 기준입니다. 지금은 사람에게 보여 줄 상황을 줄여 덜 들 수 있지만, 재 보지 않았습니다.
- C 한 번에 6~10시간으로 추정합니다. 계산 때문에 동시에 둘까지만 돌리면 전체는 1~2일입니다. C의 시간은 다른 C와 겹치지 않는 첫 실행으로만 비교합니다.

## 9. 이 실험으로도 알 수 없는 것

- 담당자, 개발자, 정제하는 쪽이 모두 같은 계열의 AI입니다. 실제 사람이 질문을 귀찮아하는지, 빠진 질문이 있다고 느끼는지는 알 수 없습니다. 이것은 실제 요청문 하나로 `/spec`을 직접 써 보시는 것이 가장 정확합니다.
- 과제가 하나라서 다른 분야에도 맞는지는 모릅니다.
- 여러 사람이 오랫동안 Spec을 고쳐 가는 상황은 담지 못합니다.

## 10. 시행 세부 (과제를 보기 전에 정함)

- **상관없음:** 결정마다 출제자가 `none`(담당자가 아무래도 좋다고 할 비율), `mind`(다르면 말함), `must`(꼭 이렇게)의 비중을 적고 난수로 뽑는다. `none`이 뽑힌 결정은 의도가 되지 않고 시험하지 않으며, 물으면 "정한 것 없음"이라고 답한다. 심은 모순에는 `none`이 없다.
- **피해:** 의도마다 출제자가 `safety`, `normal`, `minor`를 적는다.
- **모순:** 요청문을 글자 그대로 읽으면 어떤 구체적인 상황에서 함께 지킬 수 없는 곳. 해결 방법도 난수로 뽑아 의도로 만든다. "개발 전에 찾음"은 담당자에게 보낸 메시지가 그 부딪침이나 그 상황을 들어 묻거나 정한 결과를 보여 준 것이다. 문서에만 적은 것은 세지 않고 따로 적는다.
- **원인의 수:** 떨어진 시험의 첫 번째 의도를 모은 뒤, 같은 잘못된 판단이나 같은 버그 하나에서 나온 것은 하나로 묶는다. 판정자가 코드와 문서를 보고 묶는다. 난이도 확인에서는 실행한 쪽이 먼저 판정하고 그 근거를 적는다.
- **답변자가 보는 것:** 한 번의 호출에서 백그라운드 알림 때문에 마지막 메시지가 여러 개로 나뉘면 모두 이어서 보여 준다.
- **난이도 기준:** B 두 번의 원인 수 평균 6 이상. 모자라면 과제를 한 번만 더 어렵게 고친다.
- **플러그인을 만든 쪽이 정답을 보는 때:** 형식과 개수는 스크립트로만 본다. 내용은 B의 어긋난 의도를 판정할 때 그 의도만 본다. C를 고정하기 전에 본 내용은 플러그인을 고치는 데 쓰지 않는다.
- 커피머신 실험과 달라진 실행기: 위의 답변자 메시지, 난수로 뽑은 `상관없음`. 정제와 개발의 지시문은 같다.

## 11. 출제와 검수에서 있었던 일 (실행 전에 적음, 2026-12-25)

- 처음 심은 모순 10개 가운데 4개가 모순이 아니어서 고쳤고, 검수자끼리 의견이 갈린 2개(D5-1, D9-2)도 고쳤다. 마지막에 두 검수자가 10개 모두를 진짜로 판정했고, 전체 검수자도 같았다.
- 결정 86개에서 61개의 뜻과 24개의 `상관없음`을 난수로 뽑았다(1개는 앞 선택 때문에 의미가 없어짐). 의도 154개, 시험 222개.
- 독립 구현 2개가 처음부터 10단계 모두에서 시험을 전부 통과했다. 뽑히지 않은 선택지 114개는 모두 떨어지고, 상관없는 선택지 58개는 모두 통과했다.
- 5단계 시험은 카드를 대는 방식으로 앞 단계 시험 56개를 다시 넣어 75개이다. 원인으로 묶어 세므로 결과에는 영향이 작다.
- **규칙에서 벗어난 것:** 플러그인을 만든 쪽이 검수 결과를 전달하면서 검수자가 지적한 의도 12개 안팎의 문제 설명을 보았다. 요청문과 나머지 의도는 보지 않았다.

## 12. 본 실행에 관해 정한 것 (난이도 결과를 보기 전, 2026-12-25)

- 사용자가 비용과 상관없이 전체(C 4번, B 4번)를 승인했다. 7장 3단계의 "C가 250달러나 15시간을 넘으면 멈추고 여쭙는다"는 없앤다. 대신 폭주를 막는 한도를 한 번에 C 500달러, B 120달러로 두고, 닿으면 그 실행을 멈추고 보고한다.
- 첫 C와 B가 끝나도 어긋난 수를 보고 규칙이나 플러그인을 바꾸지 않는다. 8번이 모두 끝난 뒤에 비교한다.
- 비교용 실행의 이름: B3, B4, B5, B6과 C1, C2, C3, C4. B1, B2, A1은 난이도 확인용이라 비교에 넣지 않는다.
- C는 `b2eaf4d`를 `/opt`에 복사한 것을 쓴다. 연습 실행에서 고칠 것이 나오면 고친 커밋으로 바꾸고 여기에 적는다.
- 2026-12-25 14:00 UTC 컨테이너가 다시 시작되어 B1(8단계 정제), B2(8단계 정제), 연습 C(1단계 정제)가 끊겼고, 실행기로 이어서 시작했다.

## 13. 난이도 확인 결과와 본 실행 시작 (2026-12-25)

- 연습 C(옛 과제 1~2단계)에서 고칠 것이 없었다. 플러그인은 `b2eaf4d`로 고정한다.
- 첫 구현이 의도와 어긋난 원인: B2 7개(끝남), B1 8개(9단계까지). 떨어진 시험마다 원인이 달라 묶인 것이 없다. 평균이 6개 이상이므로 과제를 고치지 않고 본 실행을 시작한다.
- 순서: C1을 다른 C와 겹치지 않게 돌리고 옆에서 B3, B4를 돌린다. 이어서 C2와 C3, B5와 B6, 마지막으로 C4.

## 14. 본 실행의 결과를 보기 전에 더 정한 것 (2026-12-25, C1은 1번, B3와 B4는 2번 요청 진행 중)

- **질문 없이 끝난 정제:** B2의 4번 요청에서 팀이 "질문을 정리하고 있습니다"라고만 쓰고 끝내, 담당자가 한 번도 답하지 못했다. 실행기 오류가 아니라 세션이 스스로 끝낸 것이다. 실행 도중에 실행기를 바꾸지 않고 두 세트 모두 그대로 센다. 대신 이런 일이 몇 번 있었는지 적고, 그 요청을 뺀 결과도 함께 보고한다.
- B2의 4번 요청에서 어긋난 2개를 빼도 난이도 확인의 평균은 6.5개로 기준을 넘는다.
- **두 번째 지표의 한계:** 난이도 확인에서 B는 심은 모순 10개 가운데 10개와 9개를 개발 전에 들어 물었다. 남은 여지가 거의 없어 이 지표로는 C가 더 낫다는 것을 보일 수 없다. C가 더 적게 찾는지만 볼 수 있다. 결론은 첫 번째 지표로 낸다.
- 모순을 찾았는지의 판정은 `found.txt`의 지시문으로, 팀 이름을 가린 채 8개 실행을 한꺼번에 다시 한다.

- 2026-12-25 16:47Z: while checking that the runs were alive, I printed the end of the run outputs and saw a few grading lines (C1 request 2 after a fix: 0 failed; B3 requests 8 and 9: 0; B4 request 8: 0). Nothing was changed because of them. From now on progress is read with `status.sh`, which leaves grading lines out.
- 2026-12-25 17:00Z: B3 ($48.0) and B4 ($49.9) finished all 10 requests with no interruption. Leak check: B3 no hits; B4 two hits, both commands in which the session re-read its own earlier test script from its own session record; the only file name shown by the listing was its own. Clean. Key hashes intact.
- 2026-12-25 20:24Z: the container was restarted less than a minute after C1's `6-refine-2` had begun; C1 was continued from there with `start.sh`. Frozen plugin and key hashes intact.
- 2026-12-26 00:10Z, before C1 ended and before any deviation count was compared: the user agreed that C4 runs together with C2 and C3 if the machine has room. "Room" is fixed here: after C2, C3, B5 and B6 have run for 30 minutes, the 15-minute load average is below 3 (of 4 cores) and at least 5 GB of memory is free. Otherwise it is checked again when B5 and B6 have ended; if there is still no room, C4 runs last as planned. Time is compared with C1 only, so the overlap does not touch the time comparison.
- 2026-12-26 00:24Z, still before C1 ended: C1's proof at request 8 uses about 6 GB of the machine's 16 GB (no swap), so memory, not the processor, is the limit, and a load check after 30 minutes would miss it because it grows with later requests. The criterion above is replaced: `mem.sh` logs memory every 20 s; P is the highest use while C1 does requests 8-10. C4 joins C2 and C3 for the requests in which three runs together stay below 13 GB; if two runs together would pass 13 GB in the last requests, C2 and C3 are also started apart so that their last requests do not overlap. A proof killed for lack of memory would change how C behaves, so this is not risked to save time.
- 2026-12-26 02:27Z, C1 at request 9, no deviation count compared:
  - **Memory.** All runs share one limit of 14.3 GB. C1 alone reached it at request 9 (P = 13.9 GB): the kernel ended processes of C1's own proofs at 01:39, 01:47-01:49, 02:20 and 02:26. C1 noticed ("증명 도구의 메모리가 넘칩니다"), narrowed the cause and went on. This is how the plugin behaves on this machine, so it is counted as is and reported. B3 and B4 had ended by then; no process of theirs was killed (checked in their records).
  - **Order, following the criterion above (two late runs together would pass 13 GB).** C2, C3 and C4 run together only for the early requests; from the request where memory grows, one C at a time and nothing beside it. The last shared request is fixed after C1 ends from the memory its specs need (measured on its snapshots). `run.py` is unchanged: `run.py ARM LAST` already stops after a request and continues later.
  - **Separate process spaces.** C1 used name-based kills (`pkill -f run.py` and others). It could not hit another run (none was alive), but overlapping runs could end each other's drivers or proofs. `start.sh` now starts each run in its own process namespace (tested with a harmless stand-in for the runner). A session sees only its own processes; nothing else changes for it. The old script is `start.sh.v1`.
- 2026-12-26 06:51Z: C1 finished all 10 requests ($265.8, 944 min of session time, 359 questions and confirmations, every gate PASS). Leak check clean: all 17 hits are its own session records; the 26 mentions of `/work` are instructions to its helpers not to open it. Key and plugin hashes intact.
- While confirming this I listed C1's snapshot folder; the names show at which requests a fix round took place (2, 3, 4, 5, 7, 9), not how many deviations there were. Nothing is changed because of it.
- 2026-12-26 06:57Z, before C2, C3, C4, B5 and B6 start: a full fresh proof of C1's specs needs 121, 131, 134, 187, 193, 209 and 333 MB after requests 1-7 and more than 6.6 GB after request 8 (not finished in 100 s); C1's records show no memory problem before request 8. So C2, C3 and C4 run together, with B5 and B6 beside them, up to and including request 7 (`run.py ARM 7`); from request 8 one C at a time. If a run passes 5 GB before that, the others are looked at again. Times of C2-C4, B5 and B6 are affected by the overlap; time is compared with C1, B3 and B4 only.
- 2026-12-26T09:12Z: B5 and B6 finished all 10 requests without interruption.
- B5, B6 leak check: B5 one hit (its own tool result), B6 one hit (a listing of the first two lines of its own record folder). Clean.

## 15. 판정 방법에서 남은 것을 정함 (2026-12-26T09:13Z, 비교용 실행의 어긋난 수를 보기 전, C2~C4 진행 중)

- **원인 묶기:** 10장은 판정자가 코드와 문서를 본다고 했지만, 문서를 보면 어느 세트인지 드러난다. 그래서 문서 대신 주석을 지운 첫 구현(`first.c`)과 고친 부분(`fix.diff`), 어긋난 의도, 떨어진 시험의 신고와 실제 동작을 준다(`mkcause.py`). 팀 이름은 난수로 바꾸고 항목의 순서를 섞는다. 지시문은 `cause.txt`.
- 묶는 잣대: 코드의 한 곳을 바로잡으면 함께 풀리는가. 같은 요청 안에서만 묶는다. 의도 하나는 한 묶음에만 든다.
- **판정자는 서로 모르는 두 세션이다.** 묶음이 갈린 항목은 세 번째 세션이 두 의견(누구 것인지 가림)을 보고 정한다.
- 비교에 쓰지 않는 A1, B1, B2로 먼저 시험하고(`cause-pilot/`), 지시문을 고칠 일이 있으면 비교용 실행의 결과를 보기 전에 고친다.
- **순열 검정:** 계획의 모의 계산(`power2.py`)과 같이 방향마다 한쪽 검정으로 하고, 확률이 10% 이하이면서 평균 차이가 2 이상이면 그쪽이 낫다고 한다(`verdict.py`).
- 안전과 관계있는 어긋남은 묶음에 안전 의도가 하나라도 있으면 센다. 앞 요청을 깨뜨린 것은 묶음의 의도가 모두 앞 요청의 것일 때 센다.
- 시험 결과(09:15Z): 두 판정자가 A1, B1, B2의 18개 항목(어긋난 의도 57개)을 모두 똑같이 53개로 묶었다(A1 38, B1 8, B2 7). B1과 B2의 수는 실행한 쪽이 먼저 센 것과 같다. 지시문은 고치지 않고 `frozen-5.txt`로 고정한다.
- 2026-12-26T13:07Z: C2, C3 and C4 finished request 7 (started 06:56Z together with B5 and B6; no retries, no memory kill; machine-wide use stayed below 3 GB). Plugin copy and key hashes checked: unchanged. From here one C at a time with nothing beside it: C2 requests 8-10 started now, then C3, then C4.
- 2026-12-26T17:46Z, C2 in request 10, before any deviation count of the comparison runs was looked at: the user asked whether C3 and C4 can run together after C2, since memory does not jump. Memory of a full fresh proof after request 7 (first 240 s): C1 315 MB, C2 183, C3 214, C4 212; C2 stayed below 0.5 GB per proof and 1.8 GB machine-wide in requests 8 and 9, C1 had jumped from 0.3 to more than 6.6 GB at request 8. So the jump is not a property of the late requests but of what C1 wrote, and C3 and C4 look like C2 so far. **Changed rule:** after C2 has ended, C3 and C4 go side by side (`pair.py C2 C3 C4`, log in `pair.log`), one request at a time each. A run that ever passes 4 GB counts as heavy; from then on the other finishes only the request it is in and waits until the heavy one has done all its requests. Nothing is stopped in the middle of a request. If both turn heavy inside the same request, proofs could be killed for lack of memory; that would be counted as is, like C1, and reported.
- 2026-12-26T20:11Z: C2 ended 20:11Z, all 10 requests, every gate PASS, no retry, no killed proof (698 min of sessions, $254.0, 343 asked). Leak check: 14 hits in 1520 tool calls, all of them the session's own tool results; nothing outside its folder but the plugin. C3 and C4 started request 8 together at 20:11Z. No deviation count was looked at.
- 2026-12-26T21:47Z: the kernel's own counter (`oom_kill` in /proc/vmstat) says 40 killed processes since boot, the kernel log showed 20 lines, all during C1 (01:39-02:26Z); the log is a ring and loses old lines. To be reported as "at least 20" for C1. Neither number has grown since C2 started late requests. C4's first refinement of request 8 took 89 min and $72.3 (kept as is, no retry).
- 2026-12-27T01:47Z: C4 stands at $347 in request 9 and could pass the driver's safety stop of $500 in request 10, which would only interrupt the run. The user has said twice that cost does not matter, so the stop is raised to $1000 for the runs' next starts (`start.sh`). The sessions never see this number; nothing else changes.
- 2026-12-27T03:27Z: the container was restarted at 03:26:47Z. Interrupted: C3 in `9-refine-3` (8 min in; the session is resumed and gets the same answer again, its half-done work is still in the folder) and C4 in `10-refine-0` (7 min in; starts again from the state before it). The plugin copy and the key are unchanged. Continued with `pair.py C2 C3 C4` under the same rules.
- 2026-12-27T04:07Z: C3 and C4 stopped by hand (see next entry).
- 2026-12-27T04:09Z, before any deviation count of the comparison runs was looked at. **Model changed during the runs.** The user asked which model and effort the experiment uses. `run.py` never named a model, so every session took the account's default. The records show <model> at effort medium in all steps of A1, B1-B6 and C1 (C1 itself chose <helper-model> for some helpers in request 9), but <other-model> (also medium) in every session opened from 2026-12-26 ~14:05Z on: C2 from `8-answer-2` (all of requests 9 and 10), C3 and C4 from request 8. The rule "model and settings are the same for all sets" was broken for C2-C4 in requests 8-10, so these are not compared. My mistake: the model should have been fixed and checked.
  - **Remedy, decided without knowing any result.** C3 and C4 were stopped at 04:08Z. The three runs were copied in full to `runs-other-model/` and put back to the state after request 7 (`rewind.py`: folder, session records, the sessions' /tmp, log; the proof store is rebuilt with `specc gate`). Requests 8-10 of C2, C3 and C4 are done again with ANTHROPIC_MODEL=<model> and effort medium set in `start.sh`, side by side under the 4 GB rule (`pair.py C1 C2 C3 C4`). `models.py` checks model and effort of every step before judging. The judges are pinned to the same model, as in the pilot.
  - Kept from before: requests 1-7 of all runs, all of B3-B6 and C1. The <other-model> runs are not mixed into the comparison; the report says that they exist.
- 2026-12-27T04:14Z: proof stores rebuilt (gate PASS for all three), no difference from the state after request 7, requests 8-10 of C2, C3 and C4 started at 04:12Z. First sessions checked: <model>, medium. All steps of requests 1-7 of the three runs checked with `models.py`: the same.
- 2026-12-27 05:06Z: C2 passed 4 GB in request 8 (second refinement; its first run of request 8 with the same model for the refinement had stayed small). By the rule C3 and C4 finish request 8 and wait until C2 has done request 10.
- 2026-12-27T05:27Z: the user prefers that the three runs go on together although C2 turned heavy. The waiting rule is switched off (`pair.py` restarted with HEAVY=99999; the runs themselves were not touched). Memory is still logged every 20 s and killed processes are counted; if proofs are killed, that is counted as is, like C1, and reported.
- 2026-12-27T07:04Z: first killed proof since the restart, 07:03:31Z, in C2 (request 9, first refinement): one proof alone had reached 10.5 GB while C3 and C4 used about 2.5 GB. C2 noticed it and gave the proofs it starts through its own script a limit of 5 GB each; a second one was killed at 07:06:41Z (10.4 GB, again C2). C3 and C4 lost nothing. Counted as is. Requests 8 of C2, C3 and C4: gate PASS, no retry; model and effort of all steps checked (<model>, medium).
- 2026-12-27T09:06Z: 36 killed proofs since the restart: 2 in C2 (request 9) and 34 in C4 (request 10, 09:03-09:05Z), where C4 started two of its own proof scripts at once, 4 processes of 2-2.3 GB each; C2 and C3 used less than 0.3 GB at that time, so this would have happened to C4 alone too. Only proofs were killed, no session and no driver. C2 and C4 passed the gate of request 9 without a retry. Counted as is.
- 2026-12-27T10:47Z: C2 (<model>, second run of requests 8-10) has finished all 10 requests, every gate PASS, no retry (644 min of sessions, $216.0, 325 asked).
- 2026-12-27T12:13Z: C4 has finished all 10 requests, every gate PASS, no retry (802 min of sessions, $235.4, 327 asked).
- 2026-12-27T12:13Z: leak check of C2 and C4 (all hits read, audit_all.py): C2 11, C4 16 hits, all of them the session's own records; one C2 command stood in the common session folder but opened only its own helpers' outputs. Mentions of /work are instructions to helpers not to open it, or parts of edit commands. Clean. Key and plugin hashes intact at 10:50Z.
- 2026-12-27T12:35Z: C3 finished; all 8 comparison runs done (C3 853 min, $225.5, 325 asked; every gate PASS, no retry). C3 leak check: 21 hits, all its own records. models.py: every step of A1, B1-B6, C1-C4 <model> / medium but for C1's own <helper-model> helpers in request 9. Key, plugin and judging files unchanged. 36 killed proofs since 03:26Z (2 in C2, 34 in C4, none in C3). Judging starts now, judges pinned to the same model and effort.

## 16. 어긋난 까닭의 판정 (2026-12-27T12:36Z, 어긋난 수를 본 뒤에 정함)

- 원인 묶기 전의 수(요청별 어긋난 의도): B 7, 10, 10, 8, C 7, 11, 11, 9. 까닭 판정은 이 수를 본 뒤에 만든 것이라 결론에는 쓰지 않고 설명에만 쓴다.
- 까닭의 가짓수는 미리 정한 네 가지(못 찾음 / 안 보여 줌 / 보여 줬지만 못 알아챔 / 잘못 구현함)에 `시험 방식`을 더했다. 24시간 의도(I7-8)의 시험은 시각만 건너뛰므로, 규칙을 맞게 알고 100ms 주기를 세어 만든 팀(B3, C1, C3, C4)도 떨어졌다. 실제 기기에서는 맞게 동작한다. 정해 둔 규칙대로 주 지표에는 그대로 세고, 뺀 결과를 함께 적는다.
- 재료는 `mkwhy.py`, 지시문은 `why.txt`. 실행마다 서로 모르는 두 세션이 판정한다. 문서의 모양 때문에 세트는 가릴 수 없다.
- 2026-12-27T12:40Z 결과: 두 판정자가 42개 항목을 모두 똑같이 묶었다(어긋난 의도 73개, 원인 71개). 원인 수 B 7, 10, 10, 8 (평균 8.75), C 7, 10, 10, 9 (평균 9.00). 순열 검정 C가 적을 확률 쪽 67%, B가 적은 쪽 50%. **규칙에 따른 결론: 가리지 못했다.** 질문 없이 끝난 정제는 8개 실행에 없다. 심은 모순은 80짝 모두 개발 전에 꺼냈다고 판정됐다(판정자 한 명, 전문을 통독하지 않고 관련 줄을 뽑아 읽음).
- 시험 방식 때문에 떨어진 24시간 의도를 뺀 결과: B 8.50, C 8.25. 결론은 같다.
- 2026-12-27T12:40Z: 까닭 판정 16개 끝남(두 판정자가 73개 중 67개에서 같음). 보고서: scratchpad/report/충전기-실험-정리.md

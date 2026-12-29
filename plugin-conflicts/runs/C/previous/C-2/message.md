I've written the new Spec, and `specc build` passes, but it is waiting on your answers, not finished. The core rule only works if the existing 2-second rule is changed. I made that change provisionally, without your approval, and you can reverse it in question 1. Every decision and goal is still marked `확인 필요`, so the PASS means the contracts are consistent, not that anyone has approved them.

## The main finding: the request conflicts with an existing rule

Under the current product rule, if a power-down request still has unfinished I/O after 2 seconds, the controller rejects it with Command Sequence Error (NVME-PST-003). Separately, when another server sharing the volume takes a reservation, it can hold this server's writes for up to 10 seconds (NVME-RWW-011, NVME-RWW-012). Put together, a server that did everything right still gets rejected because of the other server. The solver confirmed the conflict when I added the new requirement.

To keep going, I provisionally changed the existing NVME-PST-003. A request that meets all the conditions is no longer rejected at 2 seconds. Instead the controller waits until the remaining I/O finish and then completes successfully. Question 1 decides whether this change stays.

## What I added and changed (inside `spec/`)
- **New requirements** (`specs/91-night-power.yaml`):
  - NVME-SLP-001: when the conditions hold, the controller must not reject the request with Command Sequence Error after 2 seconds.
  - NVME-SLP-002: it must not complete the request successfully until the remaining I/O finish.
  - NVME-SLP-003: it keeps processing the remaining I/O normally while it waits.
  - Property NVME-SLP-P1: a server that did its part is never rejected for waiting on its own remaining I/O.
- **Existing rules changed** (provisional, needs approval): NVME-PST-003 gets the exception and new acceptance criteria. NVME-PST-004's wording now also covers rejections that happen after 2 seconds; its contract is unchanged.
- **Supporting files:**
  - `dictionary/91-night-power.yaml`: 4 new signals.
  - `sources/requests.yaml`: the request split into REQ-1 to REQ-4.
  - `goals.yaml`: one goal per request sentence.
  - `decisions/SLP.yaml`: 18 recorded decisions.
  - `sources/exclusions/request-slp.yaml`: REQ-1 (background only) and REQ-4 (counting is done on your side, see question 4) produce no firmware requirement.

## Questions for the product owner

**Decisions you need to make.** The current choice is in place for now. You can answer "all as recommended" and just list any numbers you want changed.

| # | What | Recommended (applied now) | Other options | If this is wrong |
|---|---|---|---|---|
| 1 | Change the existing 2-second rule (NVME-PST-003)? (D-SLP-01) | Add an exception | (a) Keep the existing rule and treat reservations as admin work, so outside this request (b) Stop reservations from holding writes of a server that is powering down | Without the exception, this server can't power down whenever another server takes a reservation. Option (b) lets the old server's late writes overwrite data owned by the new reservation holder |
| 2 | Upper limit on the wait after 2 seconds (D-SLP-02) | None: wait until the remaining I/O finish | A new limit such as 12 seconds | With no limit, if a small I/O never finishes because of an internal fault, the server's driver may reset the controller. If other servers keep taking reservations one after another, the request never ends. With a limit, a hold longer than that still causes a rejection |
| 3 | What counts as "small" I/O (D-SLP-03) | 128 KiB or less per command | 4 KiB, 64 KiB, or the maximum transfer size (MDTS) | Too small: the server's normal I/O don't qualify and it keeps getting rejected. Too large: requests with large I/O also wait a long time |
| 4 | Does the firmware need to count power-downs? (D-SLP-04) | No firmware obligation; your monitoring counts successful power-down commands from the host side | The firmware counts them in a vendor-specific log, possibly including automatic power-downs (APST) | If the monitoring screen expects a firmware value, there is nothing to count from. Adding a log after release takes a firmware update |
| 5 | Is this request for servers that power down with I/O still pending? (D-SLP-18) | Yes | No: servers collect all results before powering down | NVMe recommends not powering down with I/O pending (NVME-PWR-012). A server that follows this always succeeds right away, so the existing rules already cover it. In that case the new requirements and the change to NVME-PST-003 are unnecessary |

**Choices I made; tell me if any are wrong:**
6. "No new I/O" counts from when the controller starts processing the power-down request, and only on this controller (D-SLP-05).
7. "Collecting results on time" means no finished I/O is stuck because the completion queue is full. There is no time limit in milliseconds (D-SLP-06).
8. The excluded admin work is: creating a volume on any controller, plus deleting, attaching or detaching, Format NVM, write-protection changes, or Sanitize on volumes attached to this controller. Reservations do not count as admin work (D-SLP-07).
9. The rule applies at any hour, not only at night; the controller doesn't know the time of day (D-SLP-08).
10. Size is measured as block count × block size, so Write Zeroes counts as large too (D-SLP-10).
11. "Not rejected" means waiting until the I/O finish and then entering power saving, not entering it immediately (D-SLP-12).
12. The cause of the delay doesn't matter: once the conditions hold, the 2-second limit doesn't apply (D-SLP-13).
13. If the conditions break after 2 seconds (a new I/O, admin work starts), the request is rejected at that moment (D-SLP-14).
14. If the server aborts its own power-down request, the controller accepts the abort (D-SLP-15).
15. The property only covers rejections for waiting on remaining I/O. Errors that come from the command itself, such as a misused fused command, are excluded (D-SLP-17).

Recorded but not asked: I/O are still processed after 2 seconds (D-SLP-09), a concurrent reset is excluded (D-SLP-11), and firmware activation is not admin work (D-SLP-16).

**Goals**
16. I recorded what each sentence is meant to achieve. Are these right?
    - Lower the electricity bill at night.
    - A server that did its part is never kept out of power saving by another server.
    - The admin's volume work is not slowed down by this guarantee.
    - You can see on the monitoring screen how often power-downs happen.
17. The goal "never kept out because of another server" is proved only by restating NVME-SLP-001. Is "not rejected after 2 seconds" really all you want, or should another server also never make the request take noticeably longer?

**Situations: do any of these differ from what you intend?** The checking tool assumes servers follow the NVMe recommendation in question 5, so it treats every one of these as impossible and couldn't record them. They need your eyes.

| # | Situation | Result |
|---|---|---|
| 18 | A 4 KiB write is still pending, another server's reservation is holding it, exactly 2 s have passed, no new I/O, completion queue has room, no admin work | Not rejected; keeps waiting. The held write stays held |
| 19 | The largest pending I/O is exactly 128 KiB, 2 s passed | Keeps waiting |
| 20 | The largest pending I/O is 128 KiB + 1 byte, 2 s passed | Rejected (Command Sequence Error) |
| 21 | Waiting at 2 s, then the server sends one new I/O at 3 s | Rejected at that moment |
| 22 | Small I/O only, but an admin is creating a volume on another controller, 2 s passed | Rejected (the exception you allowed) |
| 23 | A finished I/O can't post its result because the completion queue is full, 2 s passed | Rejected |
| 24 | Conditions hold, and the 4 KiB write is still unfinished after 30 s | Still waiting (no limit) |
| 25 | The remaining I/O all finish at 7 s | Completes successfully |

## What has and hasn't been checked
- **Reviews are by AI, not a person.** The blind back-translations and the source audits were done by separate AI reviewers. I audited three entries myself: REQ-1 and REQ-4, which carry no firmware duty, and P3-16, where I adjusted the auditor's result.
- **Nothing a person has seen.** 5 decisions are waiting for an answer (questions 1–5). Of the 13 shown for confirmation, 10 are in questions 6–15 and the 3 recorded only are listed under them. All 4 goals and every situation are unconfirmed as well. 4 machine-generated situations were archived without anyone seeing them; they are in `spec/situations/`. The record-only decisions are in the "기록만 한 선택" section of `docs/verification.md`.
- **Proofs.** The new requirements prove with no unproved items and nothing in `계약 없음`. The one remaining `needs-advice` warning (AE.Blocking) was already "조건부 증명" before this change and is unrelated.
- **Existing issue, left unedited.** The shared signal `Host.IoOutstanding` is described as "I/O the host submitted", without saying "on this controller". The existing rules use it per controller, so the description should be clarified.

Once you answer, I'll fold the answers in and re-prove. If question 1 or 5 goes the other way, I'll restore NVME-PST-003 and drop the new requirements.

Files to read:
- `spec/docs/README.md`
- `spec/docs/specs/NVME-SLP.md`
- `spec/docs/specs/NVME-PST.md`
- `spec/docs/verification.md`

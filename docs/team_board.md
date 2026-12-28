# Team Delivery Board (Kanban)

The board tracks each module, verification task, review, and pairing session
through completion (`To do → In progress → Reviewed & Tested → Done`) and links
every completed item to its repository commit or verification artifact.

| Status | Owner | Task | Evidence or completion check |
|---|---|---|---|
| Done | Enes | Shared C interfaces, validation, session limits, and `allowed()` analysis | [PR #1](https://github.com/eneskaraogluu/SQA-Banking-project/pull/1) (`28ba951`), `make test-enes` |
| Done | Eylül | Account management, UTF-8 CSV persistence, CRLF regression, and `EY-M01..M03` | [PR #2](https://github.com/eneskaraogluu/SQA-Banking-project/pull/2) (`8b86e23`), Enes pre-merge approval |
| Done | İrem | Transaction engine, CLI, PDF acceptance replay, CFG/data-flow, and `IR-M01..M03` | [PR #3](https://github.com/eneskaraogluu/SQA-Banking-project/pull/3) (`8b61236`), `make test-irem` |
| Done | İrem | Paybill company-before-amount precedence (`GR-06.05`, `IR-S23`) | [PR #4](https://github.com/eneskaraogluu/SQA-Banking-project/pull/4) (`a0dc2de`), [Eylül review](reviews/eylul_pr4.md) |
| Done | Enes | Admin cap exemption (`GR-04.06`, `EN-S01`) and session mutants (`EN-M01..M03`) | [PR #5](https://github.com/eneskaraogluu/SQA-Banking-project/pull/5) (`c60f26c`), [İrem review](reviews/irem_pr5.md) |
| Done | Eylül | Logout backup-retained and restore-failed CLI tests (`FS-01.08`, `EY-S01/S02`) | [PR #6](https://github.com/eneskaraogluu/SQA-Banking-project/pull/6) (`6ac129f`), Enes pre-merge approval |
| Done | Enes & İrem | Pair programming — `EN-S01` and session mutants (2026-12-25) | [Enes–İrem pairing record](pairing/enes-irem.md) |
| Done | Enes & Eylül | Pair programming — CRLF regression and `FS-01.08` save outcomes (2026-12-26) | [Enes–Eylül pairing record](pairing/enes-eylul.md) |
| Done | Eylül & İrem | Pair programming — `PR #4` `IR-S23` review and verification check (2026-12-27) | [Eylül–İrem pairing record](pairing/eylul-irem.md) |
| Done | İrem & Eylül | Documentation cleanup, gray-box/shotgun/Agile sections, and student Docker run | [PR #7](https://github.com/eneskaraogluu/SQA-Banking-project/pull/7), [PR #8](https://github.com/eneskaraogluu/SQA-Banking-project/pull/8), `clean-copy-eylul-student.log` |
| Done | Enes | Authorization & CLI edge-case tests (`IR-I08`, `IR-S24`–`IR-S27`), 94/94 RTM, 101-case test ledger, and final report. İrem and Eylül reviewed `IR-I08`, `IR-S24` and `IR-S25` on 2026-12-28. | [Final report](final_report.md), [verify.log](evidence/final/verify.log), [rtm-summary.txt](evidence/final/traceability/rtm-summary.txt) |
| To do | Enes, Eylül & İrem | In-class live demonstration and individual defense (2026-12-30) | Each member demonstrates the submitted build, explains modules, and runs a live test |

## Follow-up work

Track current status in the linked pull requests once opened. Keep historical
results separate from new runs. Record reviewer, approval URL, tested revision
and merge URL when closing each item.

| Initial status | Scope | Required review |
| --- | --- | --- |
| Proposed | [Plan addendum](irem_test_plan.md) | Check expected errors, limits and fee arithmetic |
| Proposed | #4 follow-up, IR-S28 | Check input isolation and file assertions. Also inspect IR-S26 and IR-S27 explicitly |
| Proposed | #5 follow-up, EN-S02 | Check cumulative limits, fees and event order |

## Completed follow-ups

The original written plan was incomplete when coding began. Checks for #4 and #5 followed their merges. The team prepared the follow-up plan and test drafts together, then merged the plan before integrating either test. Eylül Kalfa approved each revision below before merge on 28 December 2026. Times are UTC.

| Status | Scope | Reviewed | Approval | Merge |
|---|---|---|---|---|
| Done | [PR #11](https://github.com/eneskaraogluu/SQA-Banking-project/pull/11) · Test plan | b3e134d | [09:06:14](https://github.com/eneskaraogluu/SQA-Banking-project/pull/11#pullrequestreview-6528173539) | [a28aa5d](https://github.com/eneskaraogluu/SQA-Banking-project/commit/a28aa5d) · 09:08:41 |
| Done | [PR #12](https://github.com/eneskaraogluu/SQA-Banking-project/pull/12) · IR-S28 | aad20a7 | [09:14:31](https://github.com/eneskaraogluu/SQA-Banking-project/pull/12#pullrequestreview-6528266666) | [cd79f06](https://github.com/eneskaraogluu/SQA-Banking-project/commit/cd79f06) · 09:15:42 |
| Done | [PR #13](https://github.com/eneskaraogluu/SQA-Banking-project/pull/13) · EN-S02 | 4d412e4 | [09:18:59](https://github.com/eneskaraogluu/SQA-Banking-project/pull/13#pullrequestreview-6528313223) | [39883b6](https://github.com/eneskaraogluu/SQA-Banking-project/commit/39883b6) · 09:20:25 |

[Verification log](evidence/final/verify.log) · [Test ledger](evidence/final/test-cases.csv)

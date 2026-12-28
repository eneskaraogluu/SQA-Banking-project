# Banking System — SQA Final Report

Repository: [eneskaraogluu/SQA-Banking-project](https://github.com/eneskaraogluu/SQA-Banking-project) ·
Team: **Enes Karaoğlu**, **Eylül Kalfa**, **İrem Su Köse**.
The same report is available as [report.html](report.html) and [final_report.pdf](final_report.pdf).

## 1. Requirements and Design

We built a command-line banking simulator in C17. One run handles one session,
from login to logout. A standard user works on their own active accounts, and an
administrator can also create, delete and disable accounts and change plans. All
data is fictional and stays in two local CSV files, `data/accounts.csv` and
`data/transactions.csv`. We store money as integer kuruş to avoid rounding errors.

We kept the banking rules apart from console and file code so that we could test
them separately:

| Module | What it does | Owner |
|---|---|---|
| `src/validation.c` | Checks account IDs, UTF-8 owner names and amounts | Enes |
| `src/session.c` | Handles standard login and the session limits | Enes |
| `src/account.c` | Creates, deletes and disables accounts, changes plans | Eylül |
| `src/file_handler.c` | Loads the accounts and saves both files with a backup | Eylül |
| `src/transaction.c` | Checks funds and fees, then updates balances and counts | İrem |
| `src/main.c` | Reads commands, prints messages and sets the exit code | İrem |

A command changes nothing in memory until every check has passed. The files are
written only at logout. If the input ends earlier, the session is discarded.

## 2. Test Strategy and Results

Our [test plan](irem_test_plan.md) lists the risks, test levels, selection methods
and completion criteria. The [test ledger](evidence/final/test-cases.csv) describes
all 103 test cases with their inputs, expected results, evidence and verdicts.

| Result | Value |
|---|---|
| Test cases passed / failed | 103 / 0 |
| Requirement rules exercised | 94 of 94 (100%), see the [RTM](evidence/final/traceability/rtm-results.csv) |
| Memory and undefined behavior checks | No errors in the [sanitizer run](evidence/final/team-sanitizer.log) |

- **Functionality (§5.2):** We split FR, GR and FS into 94 small rules and linked
  each one to at least one test. For example, standard users are refused all four
  administrative commands both in the CLI (`IR-S01`, `IR-S24`) and inside
  `perform()` (`IR-I08`).
- **Gray-box selection (§5.1):** Knowing the code helped us choose tests. The five
  slots of `Session.totals[5]` led to separate limit tests (`EN-LIMIT`, `IR-I05`,
  `IR-I07`). The `'X'` mark on deleted accounts and the `fresh` flag led to
  `EY-A10`, `EY-A11`, `EY-A17` and `IR-I03`. The backup steps in `file_handler.c`
  led to the fault tests `EY-S01` and `EY-S02`.
- **Boundaries (§5.3):** We tested around each limit: name lengths 0, 1, 19, 20 and
  21, balances at 0.00 and 99,999.99 TL after fees, and the session limits one
  kuruş above the allowed total.
- **Random tests (§5.3):** We used Python's `random.Random` with fixed seeds.
  `IR-G01` (seed `260121`) sends 120 deposits, 56 accepted and 64 rejected.
  `IR-G02` (seed `260122`) sends 120 mixed deposits, withdrawals and bill payments,
  72 accepted and 48 rejected. A separate calculation in the test predicts every
  message, balance and history row. We had 0 failures in 240 requests.
- **Robustness (§5.3):** We also tried a 4096-zero amount (`IR-S07`), NUL bytes
  (`IR-S14`, `EY-F21`), CRLF input (`IR-S16`, `EY-F22`, `EY-F23`), overlong CLI
  commands and a final line without a trailing newline (`IR-S26`), and input that
  ends too early during login or mid-session (`IR-S03`, `IR-S20`, `IR-S27`).
- **Outputs (§5.4):** The CLI tests produce the success message of all ten commands
  and the `Malformed` and `Rule` errors. They also cover the incomplete session
  message and the file errors for a missing or bad accounts file, a busy backup and
  a failed restore. We tested the causes of two messages only below the CLI:
  `Rule counter overflow` (`EY-A16`, `IR-I04`) and `File error save` (`EY-F17`,
  `EY-F18`).
  The saved files cover both statuses, both plans, all eight history row types and
  an empty history.

**Assignment example (§4.3).** `IR-A01` replays the example session. The console
and both CSV files match the expected files byte for byte. Ahmet ends with
1149.85 TL and count 3, Mehmet with 400.00 TL and count 1, and Ayse is unchanged.

## 3. Clean-Copy Runs and Demo

We repeated the full verification in Linux Docker containers without network access:

| Date (UTC) | Run | Log | Result |
|---|---|---|---|
| 2026-12-26 | First clean copy, commit `c0ec0f5` | [clean-copy-eylul-first.log](evidence/final/clean-copy-eylul-first.log) | Passed, 90/90 rules |
| 2026-12-27 | Docker run started by Eylül | [clean-copy-eylul-student.log](evidence/final/clean-copy-eylul-student.log) | Passed, 90/90 rules |
| 2026-12-28 | After adding `IR-I08`, `IR-S24`–`IR-S27` | [verify-101.log](evidence/final/verify-101.log) | Passed, 94/94 rules, 101 tests |

One command builds the program and runs all tests: `make verify`. To try the
program by hand, first copy the sample accounts:

```sh
make build
mkdir -p demo/data
cp tests/fixtures/pdf/accounts.csv demo/data/
cd demo && ../build/bank
```

The steps to repeat our results are in [REPRODUCE.md](evidence/final/REPRODUCE.md),
and the commit history is in [git-history.txt](evidence/final/git-history.txt).

## 4. Structural and Data-Flow Coverage (§6)

We merged the Clang/LLVM profiles of all seven test programs
(`evidence/final/team-coverage/summary.txt`):

| Module | Lines | Branches | Functions |
|---|---:|---:|---:|
| `src/validation.c` | 38/38 (100.00%) | 26/26 (100.00%) | 3/3 |
| `src/session.c` | 18/18 (100.00%) | 10/10 (100.00%) | 2/2 |
| `src/account.c` | 43/43 (100.00%) | 56/56 (100.00%) | 2/2 |
| `src/transaction.c` | 100/103 (97.09%) | 134/148 (90.54%) | 6/6 |
| `src/main.c` | 145/156 (92.95%) | 97/106 (91.51%) | 4/4 |
| `src/file_handler.c` | 177/212 (83.49%) | 142/196 (72.45%) | 10/10 |
| **Total** | **521/570 (91.40%)** | **465/542 (85.79%)** | **27/27** |

- **Statements:** 394 of 434 (**90.78%**), listed in
  [statements.csv](evidence/final/team-coverage/statements.csv). The tool could not
  place one declaration at `transaction.c:49`, so we count it as not covered.
- **Decisions:** 267 of 301 outcomes (**88.70%**), listed in
  [decisions.csv](evidence/final/team-coverage/decisions.csv).

### Techniques, criteria and gaps

| Technique | How we selected and when we stopped | Achieved | Gaps |
|---|---|---|---|
| Statement and decision | All six modules. Done when every missed decision outcome is explained. | 90.78% and 88.70% | 34 outcomes, explained below. None in `validation.c`, `session.c` or `account.c`. |
| Basic block | `manage()` ([Eylül](analysis/eylul_account_file_analysis.md)), `resulting()` ([İrem](analysis/irem_resulting.md)) and `allowed()` ([Enes](analysis/enes_allowed_analysis.md)) | All blocks visited | None |
| Condition | The range check in `resulting()` and the target check in `perform()` ([analysis](analysis/irem_team_coverage.md)) | Each condition seen true and false. Skipped ones are marked separately. | None in these two decisions |
| Loop | Event writing (`file_handler.c:176`) and event cleanup (`main.c:167`) with 0, 1, 2 and more events | All four cases | The account scan always runs 99,999 times, so shorter runs are impossible |
| Path | Control flow graphs of `resulting()` (V(G) = 4) and `allowed()` (V(G) = 3) | All feasible independent paths | A withdrawal cannot push a valid balance above the maximum, so that path cannot run |
| Data flow | `next`, `amount` and `deposit` in `resulting()` ([analysis](analysis/irem_resulting.md)) | All-Defs 5/5, All-Uses 15/15, All C-Uses/Some P-Uses 7/7, All P-Uses/Some C-Uses 11/11, All P-Uses 9/9 | One infeasible pair, for the same reason |

### The 34 decision outcomes we did not reach

| Group | Count | Where | Why |
|---|---:|---|---|
| Disk and system call failures | 25 | `file_handler.c:20, 92, 94 (T/F), 100, 122, 137, 140, 148, 150, 152, 158, 168, 177, 195, 198, 201, 210, 212, 221, 222 (T/F), 225, 238, 240` | They need a full disk, a failing system call or a missing locale. We did not inject these. |
| Safety checks | 4 | `file_handler.c:164`, `transaction.c:22, 46, 78` | The program never passes such values, so normal use cannot reach them. |
| Memory, locale and input failures | 4 | `main.c:20, 64, 145, 163` | They need the operating system to fail. |
| Integration-tested only (not triggered at CLI) | 1 | `main.c:56` (`SAVE_FAILED`) | Verified directly via `save()` in `EY-F17` and `EY-F18`; all three previously open CLI stdin edge cases (`main.c:25, 36, 87`) are now covered by `IR-S26` and `IR-S27`. |

## 5. Mutation and Regression Testing (§7)

The project has three mutants per member: one value, one decision and one statement
change. We ran the same nine mutants against two test sets
([results](evidence/final/team-mutation/matrix.csv)):

- **Initial score, assignment example only (`IR-A01`):** 4 of 9 killed (**44.44%**).
  `EN-M02`, `EY-M01`, `EY-M02`, `EY-M03` and `IR-M02` survived.
- **Final score, full test suite:** 9 of 9 killed (**100%**). `EN-LIMIT`, `EY-A06`,
  `EY-A08`, `EY-A15` and `IR-U03` caught the five survivors.

All nine compiled and none was equivalent. The first set was small on purpose. The
higher score comes from the boundary and count tests in the full suite.

**Regression:** In a separate copy we changed the withdrawal limit from 500 TL to
600 TL, updated the affected tests, and then restored 500 TL. All three runs
passed (`evidence/final/regression/`).

## 6. Findings and Fixes

| Finding | What we did | Test we kept |
|---|---|---|
| Accounts files with Windows (CRLF) line endings were rejected | Fixed the loader in `8b86e23` ([before](evidence/eylul/crlf-regression-before.log), [after](evidence/eylul/crlf-regression-after.log)) | `EY-F22`, `EY-F23` |
| Exit codes for a kept backup and a failed restore had no test (89 of 90 rules) | Added fault tests. The code was correct. | `EY-S01`, `EY-S02` |
| Only `create` was tested as forbidden for standard users | Added tests for `delete`, `disable` and `changeplan`. The code was correct. | `IR-S24`, `IR-I08` |
| Some error messages never appeared in a CLI test | Added a case for these messages. The code was correct. | `IR-S25` |
| Three CLI stdin edge cases lacked automated tests (no trailing newline, overlong command, EOF mid-login) | Added automated CLI tests closing all three gaps. The code was correct. | `IR-S26`, `IR-S27` |

## 7. Limitations

- If the computer crashes between replacing the two files, they can disagree. The
  program also assumes that only one copy is running.
- It needs a POSIX system (Linux or macOS). It rejects an accounts file that starts
  with a UTF-8 byte order mark.
- The random tests cover deposits, withdrawals and bill payments, but not transfers.
- **Process timing (§1.2, §1.3, §5):** The team agreed on the shared C interfaces
  (`include/*.h`) and module boundaries before coding (`8789a6c`), but the written
  test plan (`docs/irem_test_plan.md`) was committed during PR #3 and expanded to
  all three members on 28 December rather than written in full prior to PR #1.
- **Review timing (§1.2):** PR #2 and PR #6 were reviewed before merging; PR #4,
  PR #5 and the tests added on 28 December were checked after they were already
  on `main`. `IR-S26` and `IR-S27` were the last addition. They passed the full
  test suite but have no separate review record.

## 8. Teamwork (§1.2 and §8.2)

We used a [Kanban board](team_board.md), short-lived Git branches and pull requests,
and ran the tests before merging.

- **Reviews before merging:** Enes reviewed
  [PR #2](https://github.com/eneskaraogluu/SQA-Banking-project/pull/2#pullrequestreview-6498792504) and
  [PR #6](https://github.com/eneskaraogluu/SQA-Banking-project/pull/6#pullrequestreview-6515449436).
- **Checks after merging:** [PR #4](reviews/eylul_pr4.md) and
  [PR #5](reviews/irem_pr5.md) each have a written technical check. İrem and Eylül
  also reviewed `IR-I08`, `IR-S24` and `IR-S25` before submission.

| Pair session | Driver and navigator | Topic |
|---|---|---|
| [2026-12-25](pairing/enes-irem.md) | Enes and İrem | Admin limit test `EN-S01` and session mutants |
| [2026-12-26](pairing/enes-eylul.md) | Enes and Eylül | CRLF tests and logout failure tests |
| [2026-12-27](pairing/eylul-irem.md) | Eylül and İrem | Error priority in `paybill` (`IR-S23`) |

| Member | Area of responsibility |
|---|---|
| [Enes Karaoğlu](contributions/enes.md) | Validation and session modules with their tests, `EN-S01`, `EN-M01`–`EN-M03`, `IR-I08`, `IR-S24`–`IR-S27` ([PR #1](https://github.com/eneskaraogluu/SQA-Banking-project/pull/1), [PR #5](https://github.com/eneskaraogluu/SQA-Banking-project/pull/5)) |
| [Eylül Kalfa](contributions/eylul.md) | Account and file modules with their tests, CRLF fix, `EY-S01`, `EY-S02`, `EY-M01`–`EY-M03`, clean-copy run ([PR #2](https://github.com/eneskaraogluu/SQA-Banking-project/pull/2), [PR #6](https://github.com/eneskaraogluu/SQA-Banking-project/pull/6), [PR #8](https://github.com/eneskaraogluu/SQA-Banking-project/pull/8)) |
| [İrem Su Köse](contributions/irem.md) | Transaction and CLI modules, system and random tests, control and data flow analysis, RTM, `IR-M01`–`IR-M03` ([PR #3](https://github.com/eneskaraogluu/SQA-Banking-project/pull/3), [PR #4](https://github.com/eneskaraogluu/SQA-Banking-project/pull/4), [PR #7](https://github.com/eneskaraogluu/SQA-Banking-project/pull/7)) |

## 9. Corrective actions and review evidence

The original written plan was incomplete when coding began. Checks for #4 and #5 followed their merges. The team prepared the follow-up plan and test drafts together, then merged the plan before integrating either test. Eylül Kalfa approved each revision below before merge on 28 December 2026. Times are UTC.

| Status | Scope | Reviewed | Approval | Merge |
|---|---|---|---|---|
| Done | [PR #11](https://github.com/eneskaraogluu/SQA-Banking-project/pull/11) · Test plan | b3e134d | [09:06:14](https://github.com/eneskaraogluu/SQA-Banking-project/pull/11#pullrequestreview-6528173539) | [a28aa5d](https://github.com/eneskaraogluu/SQA-Banking-project/commit/a28aa5d) · 09:08:41 |
| Done | [PR #12](https://github.com/eneskaraogluu/SQA-Banking-project/pull/12) · IR-S28 | aad20a7 | [09:14:31](https://github.com/eneskaraogluu/SQA-Banking-project/pull/12#pullrequestreview-6528266666) | [cd79f06](https://github.com/eneskaraogluu/SQA-Banking-project/commit/cd79f06) · 09:15:42 |
| Done | [PR #13](https://github.com/eneskaraogluu/SQA-Banking-project/pull/13) · EN-S02 | 4d412e4 | [09:18:59](https://github.com/eneskaraogluu/SQA-Banking-project/pull/13#pullrequestreview-6528313223) | [39883b6](https://github.com/eneskaraogluu/SQA-Banking-project/commit/39883b6) · 09:20:25 |

IR-S28 holds the amount at abc and changes only the company from XX to EC. The error changes from Malformed company to Malformed amount. Neither CSV changes.

EN-S02 crosses the withdrawal and EC payment limits by 0.01 each. Four accepted transactions and four 0.05 fees reduce the balance from 6000.00 to 3499.78.

After merge 39883b6, make verify passed on Linux. The ledger contains 103 passing cases. All 94 rules passed, including GR-06.05 and GR-04.06. The sanitizer run also passed. Earlier coverage and team mutation figures describe the prior run.

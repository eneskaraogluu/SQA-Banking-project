# Eylul contribution record

## Identity, dates and provenance

- Student: Eylül; supplied Git identity: `eylulkalfa <eylulkalfa28500@gmail.com>`.
- 2026-12-23 (Europe/Istanbul): cloned and pulled main, inspected shared headers
  and repository instructions; no AGENTS.md found. `src/validation.c` and
  `src/session.c` were absent, so implementation did not begin. No tests or
  commits were claimed for that day.
- 2026-12-24: pulled main after Enes's merge; verified all four prerequisite
  files. Created `feature/eylul-account-files` directly from
  `b70aa81cb01fcde40065bac70236812611485d0d`. Implemented the modules, wrote and
  ran tests, ran mutations and prepared this evidence with Codex assistance.
- Enes's existing validation/session code, headers, Makefile, tests and earlier
  commits are **not** Eylul's authorship. `include/bank.h` was not changed.
- The local `PROJECT_AUDIT/project/README.md` and selected interface/error/event
  format references were consulted for compatibility. Old audit tests, reports,
  dates and coverage figures were not used as results of this contribution.
- No human peer review or pair programming was performed during this work.

## Tasks, files and requirements

| Files | Actual work and requirements |
|---|---|
| `src/account.c`, `include/account.h` | Five-digit lookup; A/SP creation with count 1; cent bounds; fresh flag; duplicate/reserved ID checks; delete A/D with X tombstone; disable A; SP→NP once; exact owner; count increments and overflow rejection; caller contract comments |
| `src/file_handler.c`, `include/file_handler.h` | Atomic publication of validated in-memory load; exact six-field UTF-8 CSV; duplicates and field validation; sorted/two-decimal save; session-list-only history; exclusive staging/backup and rollback; documented caller and failure contracts |
| `tests/unit/eylul_account_test.c` | 20 Eylul account cases listed below |
| `tests/integration/eylul_file_test.c` | Initially 21 Eylul file cases; now 23 after the CRLF follow-up, each in its own real temporary directory |
| `scripts/test_eylul.sh` | Compiles/runs only Eylul tests with C17 and all required warning flags; returns nonzero on failure; prints PASS only after success |
| `scripts/test_eylul_mutations.py`, `mutations/EY-M01.patch`–`EY-M03.patch` | Reproducible isolated mutations; one intentional source edit each |
| `mutations/eylul_results.md`, `docs/evidence/eylul/` | Actual output, timestamps, source fingerprints and mutation results |
| `docs/analysis/eylul_account_file_analysis.md`, this file | White-box paths, traceability, limitations, provenance and commit records |

## Test environment and actual results

Colima/Docker were installed on this macOS host to execute tests in Linux.
Image `python:3.12-bookworm`, digest
`sha256:1881c05f01b230414fa4b1fc23f0ac4890a34d1ebdfddbf8e06324dc0bf02ff3`;
Linux/aarch64; Debian GCC 12.2.0. Tests used
`-std=c17 -D_POSIX_C_SOURCE=200809L -Wall -Wextra -Wpedantic -Werror`.
The repository was mounted read-only; binaries and test data lived in temporary
directories. Evidence logs were explicitly saved separately. No application
data files were added to or changed in the repository.

The following initial results are assertions verified by the executable tests,
not claims of manually observed numeric output. Each case has a PASS line in
[`../evidence/eylul/baseline-01.log`](../evidence/eylul/baseline-01.log).
That run was at **10:27:34 UTC on 2026-12-24**, exit 0.

| ID | Expected | Actual |
|---|---|---|
| EY-A01 | Lookup returns existing A/D slot | PASS; slot pointers matched |
| EY-A02 | Invalid, NULL, reserved-zero and absent IDs return NULL | PASS |
| EY-A03 | Unique create gives A/SP, 25.10, count 1, fresh | PASS; all asserted fields matched |
| EY-A04 | Duplicate create rejected; state preserved | PASS |
| EY-A05 | 0.00 accepted; count 1 | PASS |
| EY-A06 | 99999.99 accepted | PASS; 9999999 cents |
| EY-A07 | 100000.00 rejected; slot remains unused | PASS |
| EY-A08 | Disable A→D, count 7→8 | PASS |
| EY-A09 | Delete D→X, count 7→8; lookup NULL | PASS |
| EY-A10 | Delete A succeeds once; repeat rejected | PASS; count remains 8 |
| EY-A11 | Same-session deleted ID cannot be recreated | PASS; X/count retained |
| EY-A12 | A/SP→NP, count 7→8 | PASS |
| EY-A13 | Second changeplan rejected | PASS; count remains 8 |
| EY-A14 | Case, partial and trailing-space owner mismatches rejected | PASS; account bytes unchanged |
| EY-A15 | Successful changeplan/disable/delete counts 8,9,10 | PASS |
| EY-A16 | INT_MAX rejects all three changes, including disabled delete | PASS; state preserved |
| EY-A17 | New account retains fresh; management rejected this session | PASS; monetary caller still needs integration |
| EY-A18 | Disabled disable/changeplan rejected | PASS; count remains 7 |
| EY-A19 | Malformed requests, missing account, unknown command rejected | PASS |
| EY-A20 | INT_MAX-1 succeeds once, then rejects increment | PASS |
| EY-F01 | Valid UTF-8 A/D, SP/NP, bounds load without changing global locale | PASS; all account fields matched |
| EY-F02 | Missing account file rejects load/save; history unchanged | PASS |
| EY-F03 | Initially wrong/empty/CRLF header rejected | Initial PASS; valid CRLF acceptance supersedes that last expectation in the follow-up below |
| EY-F04 | Missing and extra columns rejected | PASS; memory/files preserved |
| EY-F05 | Duplicate ID rejected | PASS; memory/files preserved |
| EY-F06 | Invalid status rejected | PASS; memory/files preserved |
| EY-F07 | Invalid plan rejected | PASS; memory/files preserved |
| EY-F08 | Invalid money syntax and out-of-range value rejected | PASS; memory/files preserved |
| EY-F09 | Invalid/negative/overflowing count rejected | PASS; memory/files preserved |
| EY-F10 | Sorted five-digit IDs; two decimals; deleted row omitted | PASS; full file matched |
| EY-F11 | Zero events replaces old history with header | PASS; full files matched |
| EY-F12 | Five events in supplied order, replacing old history | PASS; full history matched |
| EY-F13 | Existing backup or dangling backup symlink blocks save | PASS; originals preserved |
| EY-F14 | One event written once | PASS; full history matched |
| EY-F15 | Two events in supplied order | PASS; full history matched |
| EY-F16 | Invalid ID/owner/UTF-8 rejected | PASS; memory/files preserved |
| EY-F17 | History-rename failure restores old accounts | PASS; SAVE_FAILED, old bytes and directory sentinel preserved |
| EY-F18 | Malformed event aborts staging before replacement | PASS; originals preserved |
| EY-F19 | Reload clears fresh/deleted reservations for next session | PASS |
| EY-F20 | Header-only account file loads/saves | PASS; both headers matched |
| EY-F21 | Embedded NUL rejected; save blocked | PASS |

Enes's unchanged `make test-enes` also ran in the first baseline container:
expected exit 0; actual exit 0 and `Enes validation/session tests passed.`
This is a regression run of Enes's tests, not authorship of those tests.

## Mutation work

Baseline: 41/41 Eylul cases passed, exit 0. Each independently patched mutant
compiled with the required flags and exited 1 because a test assertion failed:

| ID | Mutation | Representative killing test | Actual result |
|---|---|---|---|
| EY-M01 | Maximum create balance one cent lower | EY-A06 | Killed; legal maximum rejected |
| EY-M02 | Active-state guard comparison reversed | EY-A08 | Killed; active disable rejected |
| EY-M03 | Successful count increment removed | EY-A15 | Killed; count stayed 7 instead of 8 |

See [mutation details](../../mutations/eylul_results.md) and full raw logs under
`docs/evidence/eylul/mutations/`. These three outcomes do not establish a global
mutation score or 100% coverage.

## Commits already created

| Full commit ID | Actual subject |
|---|---|
| `016ef96da663f82677a6c6b2e26983888082b172` | Implement account and file handling |
| `ec5d9380b016b347716c6638ac0d62b5d2c0e3b2` | Add Eylul account and persistence tests |
| `c338658f637a41a796a97eedcd2f2e6b7a1da296` | Add Eylul analysis and mutation evidence |
| `77f4b12ac969f8913e55061957bf7bcdfc13e935` | Document Eylul commit IDs and final verification |

All four commits above have author and committer
`eylulkalfa <eylulkalfa28500@gmail.com>`.
Before each, the relevant tests passed and staged diff names/checks were
reviewed. No other student's implementation or `bank.h` was staged.
Later commit IDs are not predicted here; they are available in `git log`
after commit creation and in the PR update.

## Final validation before publication

At **2026-12-24 10:33:16 UTC**, Eylul's 20 account and 21 integration cases and
Enes's unchanged suite passed again in Linux (exit 0). The actual output and
the three existing commit identities are in
[`final-validation.log`](../evidence/eylul/final-validation.log).
The source/test fingerprints still match the mutation baseline. Git checks
confirmed the branch's merge base and unchanged local main are both
`b70aa81cb01fcde40065bac70236812611485d0d`, all contribution authors/committers
match the supplied identity, no build products are tracked, and Enes's files,
Makefile and `bank.h` are unchanged.

GitHub CLI authentication was confirmed by `gh api user` as `eylulkalfa`;
the repository API reports push permission for that account. No other account
will be used for publication. PR review and merge have not occurred in this
record; Enes is the intended reviewer.

## CRLF follow-up — 2026-12-24, Europe/Istanbul

At the user's request, Codex assisted with a narrowly scoped change to
`src/file_handler.c` and its header contract: accept LF and CRLF on input by
normalizing only a terminal CRLF pair. Header content and CSV validation stay
strict; saving continues to produce LF. No other student's source changed.

The integration suite gained EY-F22 (complete valid CRLF UTF-8 file) and EY-F23
(mixed LF/CRLF plus final unterminated data row). EY-F03's former valid-CRLF
rejection was replaced with malformed-header cases. EY-F16 now also rejects
embedded/bare CR. Expected and actual results:

| Run | Expected | Actual |
|---|---|---|
| 16:28:19 UTC, new tests with old loader | EY-F22/F23 expose missing CRLF support | Both failed at load(); other 41 cases passed; suite exit 1 |
| 16:28:43 UTC, fixed loader | All 43 Eylul cases pass; decoded fields correct; originals preserved | 20/20 account and 23/23 file cases PASS; suite exit 0 |
| Same fixed-code run, Enes regression | Existing validation/session suite passes | PASS, overall command exit 0 |
| Same fixed-code run, independent mutations | Baseline passes; all three mutants compile and are killed | Baseline exit 0; EY-M01/M02/M03 exit 1 with the same killing tests |

Raw logs: [before](../evidence/eylul/crlf-regression-before.log),
[after](../evidence/eylul/crlf-regression-after.log),
[updated mutation evidence](../evidence/eylul/crlf-mutations/results.json).
The initial logs and mutation results remain intact as historical evidence.
The implementation, test and header fingerprints for this follow-up are
recorded in the new mutation results. Existing cross-module and filesystem
failure limitations still apply. No new human review or pair session is claimed.

## Known gaps and AI assistance

The transaction module and CLI are missing from the starting main. Actual
`perform()` rejection of fresh accounts, successful-only event enqueueing,
and CLI stop-on-load-error remain cross-module integration obligations.
Tests validate the exposed `fresh`/Event/load contracts; they do not claim those
unavailable end-to-end commands ran. Save is single-process and not crash-atomic
across both output renames; rare allocation, flush, fsync, rollback and cleanup
failures were not injected. See the analysis for the full feasibility/gap list.

Codex AI assistance was used for repository inspection, implementation, test
design and execution, static control-flow analysis, mutation patch generation,
evidence recording, Git operations and documentation. The user supplied scope
and identity. This record does not present AI-generated work as independently
handwritten student work. No review approval, pair session or test was fabricated.

Initial clone/pull attempts hit sandbox DNS restrictions; authorized network
runs succeeded. Docker and GitHub CLI were initially absent and were installed.
The connected GitHub plugin showed a different account; it was not used to
publish. Publication must authenticate as `eylulkalfa`.

## FS-01.08 follow-up, 2026-12-26

Branch `test/eylul-cli-save-outcomes` started from
`41142fef1c17af5744231b3078ef3bd7065b4e2a`. The earlier CRLF change
[`8b86e23`](https://github.com/eneskaraogluu/SQA-Banking-project/commit/8b86e23e020536c5700b5e30eb4783951e5c2191)
was merged in [PR #2](https://github.com/eneskaraogluu/SQA-Banking-project/pull/2)
with [Enes's approval](https://github.com/eneskaraogluu/SQA-Banking-project/pull/2#pullrequestreview-6498792504).

At Eylül's request Codex added the test-only build in Makefile, the CLI
cases and backup fault wrappers in tests/system, ran the tests in Linux
Docker and updated the matrix and [final report](../final_report.md).
The production CLI and file handler are unchanged. Both cases use a
temporary directory and a real deposit that changes 10.00 to 10.95 after fees.

- EY-S01 expected and observed the retained-backup warning and exit 0.
  Accounts and history were published and the backup held the original 10.00.
- EY-S02 expected and observed the restore failure naming the backup and exit 1.
  A directory blocked history replacement. The injected backup rename failure
  left 10.95 in accounts and 10.00 in the backup.

Both [make test-eylul-cli](../evidence/eylul/fs-01.08/cli.log) and
[make test](../evidence/eylul/fs-01.08/make-test.log) exited 0.
The [existing file suite](../../tests/integration/eylul_file_test.c#L197)
separately checks successful rollback in EY-F17. The injected errors test
specific branches and leave crash recovery and concurrent writers outside scope.

Codex also [checked İrem's merged PR #4](../reviews/eylul_pr4.md) against
GR-06.05 and reran IR-S23. This was an AI-assisted check without a new
human review or pair-programming session.

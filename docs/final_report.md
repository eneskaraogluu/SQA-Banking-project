# Banking System — SQA Final Report

Repository: [eneskaraogluu/SQA-Banking-project](https://github.com/eneskaraogluu/SQA-Banking-project) ·
Team: **Enes Karaoğlu**, **Eylül Kalfa**, **İrem Su Köse**.
A rendered visual copy of this report with embedded CFG diagrams is also
included as [report.html](report.html) and [final_report.pdf](final_report.pdf).

The C17 banking simulator uses local UTF-8 CSV files (`data/accounts.csv` and
`data/transactions.csv`) and stores all monetary values as integer kuruş
(`1 TRY = 100 kuruş`). Validation checks account IDs, UTF-8 owner names, and
money syntax (`src/validation.c`); session logic enforces login and per-owner
quotas (`src/session.c`); account logic handles lifecycle state transitions
(`src/account.c`); persistence handles validated CSV loading and staged backup
saving (`src/file_handler.c`); the transaction engine validates balances, fees,
and atomic two-sided transfers (`src/transaction.c`); and the CLI dispatches
commands and handles EOF/logout exit codes (`src/main.c`).

## 1. Test Strategy and Functional Results

The [team test plan](irem_test_plan.md) covers all three team members’ modules,
quality risks, four test levels (Unit, Integration, System, Acceptance),
selection methods, and explicit completion criteria. The complete 99-case
[test ledger](evidence/final/test-cases.csv) maps every test ID to its
requirement(s), level, technique, preconditions, inputs, concrete expected
outcome, observed evidence, and verdict.

In the clean Linux Docker verification (`sqa-local-llvm:bookworm`, Debian 12,
GCC 12.2.0 / Clang 14.0.6, Python 3.12, `--network=none`), all **99 test cases**
passed (`verify_exit=0`), the regenerated [RTM](evidence/final/traceability/rtm-results.csv)
recorded **94/94 passing functional rules (100.00%)**, and the
[AddressSanitizer + UndefinedBehaviorSanitizer run](evidence/final/team-sanitizer.log)
exited `0` with zero memory leaks or undefined behavior.

- **Authorization coverage (§2.3):** Standard-mode rejection of all four
  administrative commands (`create`, `delete`, `disable`, `changeplan`) is
  verified both at the CLI dispatch layer (`IR-S01`, `IR-S24`) and directly
  inside `perform()` (`IR-I08`, asserting full state atomicity).
- **Gray-box test selection (§5.1):** Knowledge of internal data structures
  directly guided test selection: `Session.totals[5]` slots shaped `allowed()`
  boundary cases (`EN-LIMIT`, `IR-I05`, `IR-I07`); the fixed `accounts[100000]`
  array, `'X'` tombstones, and `fresh` flag drove `EY-A10/A11/A17` and
  `IR-I02/I03`; the `int64_t` intermediate in `resulting()` motivated `INT_MAX`
  overflow tests (`IR-U03`–`IR-U05`); and `file_handler.c` `rename`/`unlink`
  staging calls guided `EY-S01`/`EY-S02` fault injection.
- **Shotgun and robustness testing (§5.3):** `tests/system/irem_cli_test.py`
  uses Python’s `random.Random` (Mersenne Twister) with fixed seeds `260121`
  (`IR-G01`: 120 deposit requests, 56 accepted / 64 rejected) and `260122`
  (`IR-G02`: 120 mixed deposit/withdrawal/paybill requests, 72 accepted /
  48 rejected). All 240 randomized requests matched the independent
  integer-kuruş oracle with **0 reproducible failures**. Additional robustness
  cases test 4096-zero amounts (`IR-S07`), embedded NUL bytes (`IR-S14`,
  `EY-F21`), CRLF input (`IR-S16`, `EY-F22/F23`), and mid-session EOF
  (`IR-S03`, `IR-S20`).
- **Output coverage (§5.4):** All reachable console output classes are directly
  exercised in CLI system tests — `OK <command>` for all 10 commands,
  `Malformed mode/owner/command/account ID/company/amount`, `Rule login required`,
  `Rule already logged in`, `Rule no active account`, `Rule admin only` (all 4
  admin commands), `Rule positive amount`, `Rule source account unavailable`,
  `Rule source or owner`, `Rule target`, `Rule limit`, `Rule balance`,
  `Rule reserved number`, `Rule already NP`, `Rule unavailable`, `Incomplete session`,
  `File error accounts`, `OK logout (backup retained)`, and
  `File error restore failed; original retained in data/accounts.csv.bak`
  (`IR-A01`, `IR-S01`–`IR-S25`, `EN-S01`, `EY-S01`, `EY-S02`). `SAVE_FAILED`
  (`File error save`) is verified at integration level in `EY-F17` and `EY-F18`.
  Account CSV outputs cover both statuses (`A`/`D`), both plans (`SP`/`NP`),
  ascending 5-digit IDs, and exact two-decimal formatting; transaction CSV
  outputs cover all 8 command row layouts plus header-only empty sessions.

## 2. Clean-Copy Verification and Demo Note

Clean-copy verification was reproduced in network-disabled Linux Docker
containers (`python:3.12-bookworm` and `sqa-local-llvm:bookworm`):

| Date (UTC) | Scope | Log | Result |
|---|---|---|---|
| 2026-12-26 | Clean-copy `make verify` on `c0ec0f5` | [clean-copy-eylul-first.log](evidence/final/clean-copy-eylul-first.log) | `verify_exit=0` (90/90) |
| 2026-12-27 | Student-initiated Docker run by Eylül | [clean-copy-eylul-student.log](evidence/final/clean-copy-eylul-student.log) | `verify_exit=0` (90/90) |
| 2026-12-28 | Full verification after adding `IR-I08`, `IR-S24`, `IR-S25` | [verify.log](evidence/final/verify.log) · [rtm-summary.txt](evidence/final/traceability/rtm-summary.txt) | `verify_exit=0` (**94/94**) |

**Live demo note:** The archive intentionally omits a mutable root `data/`
directory so tests always operate on fresh temporary fixtures. To run the
interactive binary manually for demonstration:

```sh
make build
mkdir -p demo/data
cp tests/fixtures/pdf/accounts.csv demo/data/
cd demo && ../build/bank
```

## 3. CLI, PDF Acceptance Example, and Persistence

- **PDF Section 4.3 replay (`IR-A01`):** Console transcript, `accounts.csv`,
  and `transactions.csv` match `tests/fixtures/pdf/expected-*` byte for byte
  (exit `0`). Account `00001` (Ahmet) closes at `1149.85 TL` (`count = 3`),
  `00002` (Mehmet) closes at `400.00 TL` (`count = 1`), `00003` (Ayse) stays
  unchanged (`50.00 TL`, `D`, `count = 0`), and the rejected `300.01 TL`
  withdrawal is excluded from `transactions.csv`.
- **CSV loading, CRLF failure testing, and safe save:** All 23 integration
  cases (`EY-F01`–`EY-F23`) pass. During PR #2 review, Windows CRLF input was
  found to fail loading; `EY-F22` and `EY-F23` [failed before the fix](evidence/eylul/crlf-regression-before.log)
  and [passed after](evidence/eylul/crlf-regression-after.log). `EY-S01` and
  `EY-S02` verify `BACKUP_RETAINED` (exit `0`) and `RESTORE_FAILED` (exit `1`)
  through `tests/system/eylul_backup_faults.c`.

## 4. Structural and Data-Flow Coverage (§6)

The merged Clang/LLVM profile (`evidence/final/team-coverage/summary.txt`)
combines all seven instrumented test binaries across the six production C
modules in `src/`:

| Module | LLVM Lines | LLVM Branches | LLVM Functions |
|---|---:|---:|---:|
| `src/validation.c` | 38/38 (100.00%) | 26/26 (100.00%) | 3/3 (100%) |
| `src/session.c` | 18/18 (100.00%) | 10/10 (100.00%) | 2/2 (100%) |
| `src/account.c` | 43/43 (100.00%) | 56/56 (100.00%) | 2/2 (100%) |
| `src/transaction.c` | 100/103 (97.09%) | 134/148 (90.54%) | 6/6 (100%) |
| `src/main.c` | 143/156 (91.67%) | 94/106 (88.68%) | 4/4 (100%) |
| `src/file_handler.c` | 177/212 (83.49%) | 142/196 (72.45%) | 10/10 (100%) |
| **Total (all 6 modules)** | **519/570 (91.05%)** | **462/542 (85.24%)** | **27/27 (100%)** |

Additional Clang AST structural metrics (`evidence/final/team-coverage/`):
- **Executable statements ([statements.csv](evidence/final/team-coverage/statements.csv)):** `392/434` (**90.32%** confirmed; 1 declaration at `transaction.c:49` lacks a distinct LLVM region mapping and remains in the denominator).
- **Whole decision outcomes ([decisions.csv](evidence/final/team-coverage/decisions.csv)):** `264/301` (**87.71%**; 37 unobserved outcomes classified below).

### Coverage Techniques, Selection, Completion, and Gap Classification (§6)

| Technique | Selection & Completion Criterion | Achieved | Gaps / Exclusions |
|---|---|---|---|
| Statement & Decision | All 6 `src/` modules measured via merged LLVM + Clang AST probes; complete when all reachable banking rules execute and every missed outcome is classified. | 392/434 statements (90.32%); 264/301 decisions (87.71%) | 37 unobserved decisions classified in the table below (0 missed in `validation.c`, `session.c`, `account.c`). |
| Basic Block | Full decomposition of `manage()` ([eylul_account_file_analysis.md](analysis/eylul_account_file_analysis.md)), `resulting()` ([irem_resulting.md](analysis/irem_resulting.md)), and `allowed()` ([enes_allowed_analysis.md](analysis/enes_allowed_analysis.md)). | 100% of feasible blocks visited | Infeasible guard combinations documented in the linked analyses. |
| Condition (Short-Circuit) | Compound predicates in `resulting()` (`next < 0 \|\| next > MAX_BAL`) and `perform()` transfer target check ([irem_team_coverage.md](analysis/irem_team_coverage.md)). | All atomic true/false outcomes observed; skipped operands marked `—` | None on selected compound decisions. |
| Loop Coverage | `write_events()` (`file_handler.c:176`) and CLI cleanup (`main.c:167`) exercised at `0, 1, 2, many (3–5)` iterations (`EY-F11/14/15/12`, `IR-S01/07/09/A01`); fixed `1..99999` scan explained in `eylul_account_file_analysis.md`. | All feasible cardinalities covered | Fixed `1..99999` scan cannot run 0/1/2 loop iterations (by design). |
| Path Coverage (CFG) | Two CFGs drawn with basis paths: `resulting()` ($V(G)=4$, 5 feasible / 1 infeasible path) and `allowed()` ($M=3$, 3 feasible paths). Rendered as SVGs in [report.html](report.html) and [final_report.pdf](final_report.pdf). | 100% of feasible basis paths covered | `A→C→D→E→F→H` in `resulting()` is infeasible (a debit cannot exceed `MAX_BAL` from a valid balance). |
| Data-Flow Coverage | `resulting()` with `next` (multiple definitions), `amount`, and `deposit` across all five criteria ([irem_resulting.md](analysis/irem_resulting.md)). | All-Defs 5/5, All-Uses 15/15, All C-Uses/Some P-Uses 7/7, All P-Uses/Some C-Uses 11/11, All P-Uses 9/9 | `next@C → E(true)` infeasible on admissible debits. |

### Classification of All 37 Unobserved Decision Outcomes (`decisions.csv`)

| Category | Count | Locations | Classification & Justification |
|---|---:|---|---|
| OS / disk / `mkstemp` / `fflush` / `fsync` / `fclose` / `fputs` / `fprintf` / `link` / `rename` / `newlocale` faults | 25 | `file_handler.c:20, 92, 94 (T/F), 100, 122, 137, 140, 148, 150, 152, 158, 168, 177, 195, 198, 201, 210, 212, 221, 222 (T/F), 225, 238, 240` | **Host/OS fault (excluded):** Requires disk-full, read-only filesystem, `newlocale` failure, or mid-syscall failure injection outside normal CLI runs. |
| Internal invariant / defensive NULL & buffer guards | 4 | `file_handler.c:164`, `transaction.c:22, 46, 78` | **Infeasible via valid callers / defensive guard:** `write_accounts` only saves validated slots; CLI always supplies non-NULL `Session`, `Event`, `cmd`, `company`, and bounded row strings. |
| Host memory / `setlocale` / `stdin` read error | 4 | `main.c:20, 64, 145, 163` | **Host/OS fault (excluded):** Requires `malloc` OOM, missing UTF-8 locale on host, or OS `ferror(stdin)`. |
| Feasible CLI paths left untested at CLI level | 4 | `main.c:25` (EOF without trailing `\n`), `main.c:36` (`copy_field` >=256B truncation), `main.c:56` (`case SAVE_FAILED`), `main.c:87` (EOF during `login` prompts) | **Feasible, untested at CLI:** `SAVE_FAILED` is verified at integration level (`EY-F17`, `EY-F18`); the remaining three low-risk stdin edge cases are documented as explicit CLI gaps. |

## 5. Mutation and Regression Testing (§7)

The combined nine-mutant experiment (`evidence/final/team-mutation/matrix.csv`,
`summary.json`) runs three single-change mutants per team member (1 value,
1 decision, 1 statement) from the identical source baseline:

- **Initial score (PDF-only pilot `IR-A01`):** **4/9 (44.44%)** killed (`EN-M01`, `EN-M03`, `IR-M01`, `IR-M03` killed; `EN-M02`, `EY-M01`, `EY-M02`, `EY-M03`, `IR-M02` survived).
- **Final score (expanded team suite):** **9/9 (100.00%)** killed, `0` equivalent, `0` invalid/non-compiling mutants. Every pilot survivor was caught by its targeted unit assertion (`EN-LIMIT`, `EY-A06`, `EY-A08`, `EY-A15`, `IR-U03`).

**Regression and failure testing:** Automated regression logs
(`evidence/final/regression/`) verify the `500 TL` baseline, the temporary
`600 TL` withdrawal-policy variant (with updated boundary expectations and
unrelated cases passing), and the restored `500 TL` build. Defect regression
evidence for the CRLF loader bug is archived in `EY-F22`/`EY-F23`.

## 6. Agile Practices, Reviews, Pairing, and Contributions (§1.2 & §8.2)

The team followed a Kanban + XP workflow tracked in [team_board.md](team_board.md):
short-lived feature/fix/test branches (`feature/*`, `fix/*`, `test/*`),
Pull Requests with continuous `make verify` checks, pair programming, and code
reviews across all three members.

- **Pre-merge PR reviews:** Enes reviewed and approved [PR #2](https://github.com/eneskaraogluu/SQA-Banking-project/pull/2#pullrequestreview-6498792504) (catching the CRLF defect prior to merge) and [PR #6](https://github.com/eneskaraogluu/SQA-Banking-project/pull/6#pullrequestreview-6515449436).
- **Post-merge verification reviews:** Eylül reviewed and re-executed [PR #4 (`IR-S23`)](reviews/eylul_pr4.md), and İrem reviewed and re-executed [PR #5 (`EN-S01` and `EN-M01`–`EN-M03`)](reviews/irem_pr5.md).
- **Pair programming records (all three members):**
  - 2026-12-25: [Enes (Driver) & İrem (Navigator)](pairing/enes-irem.md) — `EN-S01` & session mutants (`PR #5`).
  - 2026-12-26: [Enes (Driver) & Eylül (Navigator)](pairing/enes-eylul.md) — CRLF regression & `FS-01.08` (`PR #2`, `PR #6`).
  - 2026-12-27: [Eylül (Driver) & İrem (Navigator)](pairing/eylul-irem.md) — `PR #4` `IR-S23` error precedence & verification check.

| Contributor | Modules & Merged Work |
|---|---|
| [Enes Karaoğlu](contributions/enes.md) | `src/validation.c`, `src/session.c`, `EN-M01`–`EN-M03`, `EN-S01`, `IR-I08`/`IR-S24`/`IR-S25` authorization & output updates ([PR #1](https://github.com/eneskaraogluu/SQA-Banking-project/pull/1), [PR #5](https://github.com/eneskaraogluu/SQA-Banking-project/pull/5)) |
| [Eylül Kalfa](contributions/eylul.md) | `src/account.c`, `src/file_handler.c`, `EY-A01`–`EY-A20`, `EY-F01`–`EY-F23`, `EY-S01`/`EY-S02`, `EY-M01`–`EY-M03`, CRLF fix & student Docker verification ([PR #2](https://github.com/eneskaraogluu/SQA-Banking-project/pull/2), [PR #6](https://github.com/eneskaraogluu/SQA-Banking-project/pull/6), [PR #8](https://github.com/eneskaraogluu/SQA-Banking-project/pull/8)) |
| [İrem Su Köse](contributions/irem.md) | `src/transaction.c`, `src/main.c`, `IR-A01`, `IR-U*`/`IR-I*`/`IR-S*`/`IR-G*`, `--case` filter, CFG & data-flow analysis, `IR-M01`–`IR-M03`, RTM & PR #5 review ([PR #3](https://github.com/eneskaraogluu/SQA-Banking-project/pull/3), [PR #4](https://github.com/eneskaraogluu/SQA-Banking-project/pull/4), [PR #7](https://github.com/eneskaraogluu/SQA-Banking-project/pull/7)) |

See [REPRODUCE.md](evidence/final/REPRODUCE.md) and [git-history.txt](evidence/final/git-history.txt) for exact reproduction commands and commit history.

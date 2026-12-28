# Team Test Plan — Banking System (C17)

## 1. Scope and Objectives

This test plan covers the modular C17 Banking System developed by Enes Karaoğlu,
Eylül Kalfa, and İrem Su Köse for the Software Quality Assurance course.
The goal is to verify every functional requirement (`FR-01`–`FR-10`), business
rule (`GR-01`–`GR-06`), and file-format/persistence requirement (`FS-01`–`FS-03`)
across all six production C modules (`src/validation.c`, `src/session.c`,
`src/account.c`, `src/file_handler.c`, `src/transaction.c`, `src/main.c`) and
produce reproducible verification evidence.

**Revision note.** An earlier prototype by İrem had its own
[test plan](early_test_plan.md), see the [comparison](early_plan_comparison.md). The first version of this plan (25 December 2026, commit
`8b61236`) covered the transaction and CLI work. It was expanded to all three
members' modules on 28 December 2026, after implementation (commit `0b1c0f9`).

## 2. Module Ownership and Risks

| Owner | Modules | Highest Quality Risks |
|---|---|---|
| Enes Karaoğlu | `src/validation.c`, `src/session.c` | Accepting malformed IDs, UTF-8 names, or money syntax; floating-point drift; off-by-one session cap boundaries (`<=` vs `<`); failing to reset session totals or copy owner on login. |
| Eylül Kalfa | `src/account.c`, `src/file_handler.c` | Reusing deleted IDs in the same session; operating on `fresh` accounts; counter overflow at `INT_MAX`; corrupting `accounts.csv` or `transactions.csv` on invalid load, CRLF input, or failed save/rollback. |
| İrem Su Köse | `src/transaction.c`, `src/main.c` | Partial transfer updates (debiting source without crediting target or vice versa); charging fees on rejected requests; allowing standard users to invoke admin commands; saving incomplete sessions on EOF; inconsistent error priority. |

## 3. Test Levels and Gray-Box Strategy

- **Unit testing:** Directly exercises pure C functions in isolation:
  `id_ok()`, `name_ok()`, `parse()`, `login()`, `allowed()` (`tests/unit/enes_validation_session_test.c`);
  `lookup()`, `manage()` (`tests/unit/eylul_account_test.c`);
  `fee()`, `resulting()` (`tests/unit/irem_transaction_test.c`).
- **Integration testing:** Exercises cross-module contracts in memory and on
  disposable temporary directories: `load()`/`save()` with `account.c` and
  `validation.c` (`tests/integration/eylul_file_test.c`), and `perform()` with
  `session.c`, `account.c`, and `validation.c` (`tests/integration/irem_transaction_integration_test.c`).
- **System testing:** Drives the compiled `build/bank` binary end-to-end via
  stdin/stdout pipes in isolated temporary directories (`tests/system/irem_cli_test.py`,
  `tests/system/eylul_cli_save_test.py`), comparing full console transcripts,
  empty stderr, exit status, and both saved CSV files byte for byte.
- **Acceptance testing:** Replays the exact worked customer session from
  Section 4.3 of the assignment specification (`IR-A01`, fixtures under
  `tests/fixtures/pdf/`) plus administrator lifecycle scenarios (`IR-S06`,
  `EN-S01`) against pre-calculated oracles.
- **Gray-box selection:** Knowledge of internal interfaces (`Session.totals[5]`,
  `accounts[100000]`, `'X'` tombstones, `fresh` flag, `int64_t` intermediate in
  `resulting()`, and `rename`/`unlink` staging calls in `file_handler.c`) guides
  targeted unit, integration, and fault-injection cases.

## 4. Test Techniques, Selection Criteria, and Completion Criteria

| Technique | Selection Method | Completion Criterion |
|---|---|---|
| Functionality coverage (RTM) | Decompose `FR-01`–`FR-10`, `GR-01`–`GR-06`, and `FS-01`–`FS-03` into atomic observable rules (`docs/irem_rtm_rules.tsv`), including positive and negative role/status/file rules. | Every identified rule linked to an executable test ID; 100% exercised and passing in a clean `make verify` run. |
| Equivalence partitioning | Partition commands, roles, account IDs, UTF-8 names, amounts, biller codes, account states, and CSV record shapes into valid and invalid classes; choose explicit representatives. | At least one positive and one negative witness executed per input domain. |
| Boundary value analysis (BVA) | Probe `B - 1`, `B`, `B + 1` on account IDs (`00000`/`00001`/`99999`/`100000`), UTF-8 name lengths (`0/1/19/20/21`), post-fee balances (`0.00`, `99999.99`), `INT_MAX` counts, and cumulative session limits. | All boundary points and inclusive/exclusive cutoffs asserted with exact expected outputs. |
| Robustness & shotgun testing | Feed malformed/extreme inputs (4096-zero amounts, embedded NUL, CRLF, mid-command EOF, corrupt CSV) plus >=100 deterministic seeded random requests (`Python random.Random`, seeds `260121` and `260122`, 240 total requests) checked against an independent integer-kuruş oracle. | Zero crashes, zero sanitizer errors, and 0 reproducible oracle mismatches across all generated requests. |
| Output coverage | Partition console responses (all `OK <cmd>`, `Malformed *`, `Rule *`, `File error *`), `accounts.csv` rows (`A`/`D`, `SP`/`NP`, two decimals, ascending order), and `transactions.csv` rows (all 8 command formats + header-only empty session). | Every reachable output class witnessed by at least one CLI or integration test; uninjected host I/O error classes explicitly documented. |
| White-box & data-flow coverage | Measure LLVM line/branch/function coverage and Clang AST executable statement and whole-decision coverage across all six modules in `src/`; trace basic blocks, compound short-circuit conditions, loop cardinalities (`0, 1, 2, many`), two CFGs (`resulting()`, `allowed()`), and all five data-flow criteria (`All-Defs`, `All-Uses`, `All C-Uses/Some P-Uses`, `All P-Uses/Some C-Uses`, `All P-Uses`) on `resulting()`. | All required structural artifacts generated from the submitted revision; every unexecuted statement and unobserved decision classified as either host-fault/infeasible or feasible-untested. |
| Mutation testing | Create 9 distinct single-change mutants (3 per member: 1 value, 1 decision, 1 statement) from the same baseline (`mutations/*.patch`). Measure initial score (PDF-only pilot `IR-A01`) and final score (expanded team suite) on the identical 9-mutant set. | Baseline passes; all 9 mutants compile cleanly; both mutation scores reported with killing test IDs and observable differences. |
| Regression & failure testing | Re-run full suite after every change; demonstrate a controlled policy change (`500 TL -> 600 TL -> 500 TL`) in isolated copies; retain reproducing regression tests for observed defects (`EY-F22`/`EY-F23` for CRLF). | Original, variant, and restored regression profiles all pass; all defect regression tests pass. |

## 5. Automation and Environment

A single command (`make verify`) builds all targets with
`-std=c17 -D_POSIX_C_SOURCE=200809L -Wall -Wextra -Wpedantic -Werror`, runs all
unit, integration, and system suites in fresh temporary directories, executes
the mutation and regression experiments, and produces logs for automated RTM
generation (`scripts/irem_traceability.py`). Team coverage, AST statement/decision
inventories, nine-mutant comparison, and ASan/UBSan checks are automated under
`scripts/delivery/` and reproduced in a clean Linux Docker container.

## Follow-up acceptance tests for PRs #4 and #5

These additions cover existing code. The original plan was committed during
PR #3 and expanded on 28 December. This addendum and draft tests were prepared
together. Review the plan before integrating the tests. The original merge
and review dates remain unchanged.

### IR-S28 · GR-06.05 · paybill diagnostics

Log in as Ahmet in standard mode using the PDF fixture. Pay from 00001
twice with amount abc. Change only the company from XX to EC. Expect
Malformed company, then Malformed amount. Start with header-only history.
Neither file may change after logout. Compare all prompts as well as errors.

### EN-S02 · GR-04.06 · cumulative admin limits

Start Ahmet's active SP account 00001 at 6000.00 with zero transactions.
In one admin session withdraw the standard cap (default 500.00), then 0.01.
Pay EC 2000.00, then EC 0.01. Each request is individually within the
standard limit, but each second request exceeds its cumulative limit.
Expect four successes and four ordered history entries. With four 0.05 fees,
the default final balance is 3499.78 and the count is 4.

Both sessions must exit 0 with empty stderr. Run make verify on Linux and
check the RTM witnesses. Require independent approval on the latest changes
before merging each PR. Link the decision and test run before marking Done.

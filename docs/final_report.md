# Banking System — SQA Final Report Draft

The C17 simulator uses local UTF-8 account and transaction files. Validation
checks account identifiers, owners, and integer-kuruş inputs. Session logic
applies per-owner quotas, account logic handles lifecycle changes, and
the transaction engine validates balances and fees before applying updates.
The CLI coordinates login, commands, and saving both CSV files at logout.

## Test strategy and functional results

The [test plan](irem_test_plan.md) covers unit, integration, system and
acceptance testing. The [RTM](irem_rtm.md) links requirements to observed
test cases. The [earlier verification](evidence/enes/verify.log) exercised
89 of 90 rules. On 2026-12-26, [make test on Linux](evidence/eylul/fs-01.08/make-test.log)
passed all three suites and the PDF example. The [updated matrix](irem_rtm_results.csv)
records 90 of 90 registered rules passing, including FS-01.08. Structural
coverage is measured separately.

**Gray-box test selection (§5.1).** Module interfaces and internal state
guided unit and integration test selection. The five slots in `Session.totals[5]`
separate withdrawals, transfers and three billers, so `allowed()` tests probe
each type of limit. In the fixed `accounts[100000]` array, the `'X'` tombstone
motivated repeat-deletion and ID-reuse tests (EY-A10/A11). The `fresh` flag
guided EY-A17 and IR-I03, while IR-I02 checks malformed and missing IDs.
The `int64_t` intermediate in `resulting()` prompted tests around zero and
`MAX_BAL`, including an `INT_MAX` deposit (IR-U03–U05). In `file_handler.c`,
EY-S01 injects a failed backup `unlink()` and EY-S02 a failed restore `rename()`.

**Shotgun and robustness testing (§5.3).** The [CLI tests](../tests/system/irem_cli_test.py)
used Python’s `random.Random` (Mersenne Twister). IR-G01 used seed `260121`
for 120 deposits (56 accepted, 64 rejected). IR-G02 used seed `260122` for
120 deposits, withdrawals and bill payments (72 accepted, 48 rejected).
Both runs matched the expected console output, balances and history, with
[0 reproducible failures](evidence/eylul/fs-01.08/make-test.log) across the 240 requests.

## CSV loading, saving and recovery

The [loader](../src/file_handler.c) checks the UTF-8 header, six fields and
unique IDs before publishing any accounts. Invalid input blocks saving.
Logout stages both files, writes active and disabled accounts in numeric ID
order with two decimal places, and replaces history with the session's
successful events. An empty history gets only the header. A hard link protects
the original accounts during replacement. A crash between the two renames
can still leave the files inconsistent.

**CRLF regression.** EY-F22 and EY-F23 [failed before the fix](evidence/eylul/crlf-regression-before.log)
and [passed afterward](evidence/eylul/crlf-regression-after.log). The loader
accepts LF, CRLF and mixed endings. It preserves field content, rejects stray
carriage returns and writes LF on save.

**File tests.** All 23 [integration cases](../tests/integration/eylul_file_test.c)
passed in temporary directories. EY-F13 protects an existing backup, EY-F17
checks successful rollback after a history rename failure, and EY-F18 checks
that a malformed event leaves both originals intact.

**Logout messages and exit codes (FS-01.08).** Two additional
[CLI cases](../tests/system/eylul_cli_save_test.py) run the real login, deposit,
save and logout paths. A [test-only wrapper](../tests/system/eylul_backup_faults.c)
returns EACCES for deleting or restoring the backup. The tests compare the
entire stdout, empty stderr, process exit and resulting files in separate
temporary directories. [Recorded output](evidence/eylul/fs-01.08/cli.log)
matches both expected outcomes.

| Test | Result from save | Observed logout message | Exit |
|---|---|---|---|
| EY-S01 | BACKUP_RETAINED | `OK logout (backup retained)` | 0 |
| EY-S02 | RESTORE_FAILED | `File error restore failed; original retained in data/accounts.csv.bak` | 1 |

In EY-S01 both new files and the original backup remained. In EY-S02 a
nonempty directory blocked history replacement. The injected restore error
left the updated accounts beside the original backup and the directory's
sentinel survived. These controlled failures do not simulate a power loss.

## Structural, mutation and regression evidence

- [Structural analysis](analysis/irem_team_coverage.md) documents the coverage
  measured so far and its limited test and statement scope.
- [Data-flow analysis](analysis/irem_resulting.md) links paths to witnesses.
- Mutation evidence is available for [Enes](../mutations/enes_results.md),
  [Eylül](../mutations/eylul_results.md) and [İrem](../mutations/irem_results.md).
  The same-team-set initial and expanded results are pending.
- The [Linux verification log](evidence/enes/verify.log) records successful
  original, changed-limit and restored-limit regression runs.

## Contributions and remaining evidence

**Agile, Kanban and XP practices (§§1.2 and 8.2).** The team used a
Kanban-style task board (`docs/team_board.md` in the delivery archive) to track work and link completed tasks to evidence.
Short-lived `feature/*`, `fix/*` and `test/*` branches supported continuous
integration through pull requests and repeated runs of the shared test suite.
For feature work, the team marked tasks done after implementation, testing,
review and documentation. Review records include Enes’s approvals on
[PR #2](https://github.com/eneskaraogluu/SQA-Banking-project/pull/2#pullrequestreview-6498792504)
and [PR #6](https://github.com/eneskaraogluu/SQA-Banking-project/pull/6#pullrequestreview-6515449436),
the [PR #4 technical check](reviews/eylul_pr4.md) and [İrem’s PR #5 review](https://github.com/eneskaraogluu/SQA-Banking-project/blob/8c6f26b816dd613158a65a8030b99a2f4f42de58/docs/reviews/irem_pr5.md).
The delivery archive keeps joint session notes under `docs/pairing/`.

| Contributor | Merged work |
|---|---|
| [Enes](contributions/enes.md) | [Validation and sessions](https://github.com/eneskaraogluu/SQA-Banking-project/pull/1), [admin limits and mutations](https://github.com/eneskaraogluu/SQA-Banking-project/pull/5) |
| [Eylül](contributions/eylul.md) | [Accounts, CSV and CRLF](https://github.com/eneskaraogluu/SQA-Banking-project/pull/2), [logout outcomes](https://github.com/eneskaraogluu/SQA-Banking-project/pull/6) |
| [İrem](contributions/irem.md) | [Transactions and CLI](https://github.com/eneskaraogluu/SQA-Banking-project/pull/3), [paybill error priority](https://github.com/eneskaraogluu/SQA-Banking-project/pull/4) |

Enes checked the CRLF change and test evidence for PR #2. The automated
PR #4 check verified error priority and reran IR-S23 in isolation.
The delivery archive includes the team board, session notes, combined
coverage, mutation results and clean-copy verification logs.

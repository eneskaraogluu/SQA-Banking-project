# Eylul: account and persistence white-box analysis

Work date: **2026-12-24**, Europe/Istanbul (logs use UTC).
Scope: `src/account.c`, `src/file_handler.c` and Eylul's tests. This is an
AI-assisted source analysis, not a peer review or a measured coverage report.
The initial tested source is in commit `016ef96da663f82677a6c6b2e26983888082b172`;
the initial tests are in `ec5d9380b016b347716c6638ac0d62b5d2c0e3b2`.
The CRLF follow-up below records the later source/test revision using its
actual run logs and file fingerprints; manage() is unchanged.

## 1. Basic blocks of manage()

The following is a C-level control-flow decomposition of `src/account.c:12–47`.
A block has one entry and no internal branch. For compound expressions, each
short-circuit operand below is a separate decision block, not one combined
basic block. Function calls (`id_ok`, `name_ok`, `parse`, `strcmp`) are treated
as calls; their internal graphs belong to Enes's module. No compiler-level
block count or cyclomatic-complexity measurement is claimed.

| Block | Statements / terminal predicate | Successor |
|---|---|---|
| B01a–e | Separately: `!r.cmd`, `!r.id`, `!r.owner`, `!id_ok(r.id)`, `!name_ok(r.owner)` (13) | Any true → E01; false → next operand, finally B02 |
| E01 | Return `Malformed account or name` (14) | Exit |
| B02 | Compute slot pointer; test command equals create (15–16) | True → B03; false → B08a |
| B03 | Test whether `r.amount` is non-NULL (17) | True → B04a; false → B04b |
| B04a | Assign parsed balance (17) | B05 |
| B04b | Assign balance = -1 (17) | B05 |
| B05 | Test balance < 0 (18) | True → E02; false → B06 |
| E02 | Return `Malformed amount` (19) | Exit |
| B06 | Test balance > MAX_BAL (20) | True → E03; false → B07 |
| E03 | Return `Rule balance` (21) | Exit |
| B07 | Test slot status is nonzero (22) | True → E04; false → C01 |
| E04 | Return `Rule reserved number` (23) | Exit |
| C01 | Initialize A/SP, balance, count=1, fresh=true; copy owner; return success (24–27) | Exit |
| B08a–c | Separately test command != delete, != disable, != changeplan (29) | Any false → B09a; all true → E05 |
| E05 | Return `Malformed command` (30) | Exit |
| B09a | Test status != A (31) | True → B09b; false → B09c |
| B09b | Test status != D (31) | True → E06; false → B09c |
| B09c | Test fresh (31) | True → E06; false → B09d |
| B09d | Test owner mismatch (32) | True → E06; false → B10a |
| E06 | Return `Rule unavailable or owner` (33) | Exit |
| B10a | Test command != delete (34) | True → B10b; false → B11a |
| B10b | Test status != A (34) | True → E07; false → B11a |
| E07 | Return `Rule unavailable` (35) | Exit |
| B11a | Test command == changeplan (36) | True → B11b; false → B12 |
| B11b | Test np (36) | True → E08; false → B12 |
| E08 | Return `Rule already NP` (37) | Exit |
| B12 | Test count == INT_MAX (38) | True → E09; false → B13 |
| E09 | Return `Rule counter overflow` (39) | Exit |
| B13 | Test command == delete (40) | True → D01; false → B14 |
| D01 | Set status X (41) | U01 |
| B14 | Test command == disable (42) | True → S01; false → P01 |
| S01 | Set status D (43) | U01 |
| P01 | Set np=true (45) | U01 |
| U01 | Increment count; return success (46–47) | Exit |

## 2. Executed paths

`V` means B01a–e all false. `M` means B02 false, command accepted through
B08a–c, existing A/D account, not fresh, exact owner through B09a–d.
Each abbreviation is only a path abbreviation; it does not collapse the
basic blocks defined above.

| Path | Route / outcome | Executed test IDs |
|---|---|---|
| Create success | V → B02 true → B03 true → B04a → B05 false → B06 false → B07 false → C01 | EY-A03, A05, A06 |
| Malformed create amount | V → create → B04a or B04b → B05 true → E02 | EY-A19 |
| Create above maximum | V → create → B05 false → B06 true → E03 | EY-A07 |
| Duplicate / reserved ID | V → create → valid balance → B07 true → E04 | EY-A04, A11 |
| Delete A | M (status A) → B10a false → B11a false → B12 false → B13 true → D01 → U01 | EY-A10, A11; EY-F10, F19 |
| Delete D | M (status D) → B10a false → B11a false → B12 false → B13 true → D01 → U01 | EY-A09, A15 |
| Disable A | M → B10a true → B10b false → B11a false → B12 false → B13 false → B14 true → S01 → U01 | EY-A08, A15, A20 |
| Changeplan A/SP | M → B10a true → B10b false → B11a true → B11b false → B12 false → B13 false → B14 false → P01 → U01 | EY-A12, A13, A15 |
| Second changeplan | M → B10a true → B10b false → B11a true → B11b true → E08 | EY-A13 |
| Missing / deleted account | M prefix → B09a true → B09b true → E06 | EY-A10, A19 |
| Fresh account | M prefix → B09c true → E06 | EY-A17 |
| Wrong exact owner | M prefix → B09d true → E06 | EY-A14 |
| Disabled disable/changeplan | M → B10a true → B10b true → E07 | EY-A18 |
| Counter overflow | M → eligible lifecycle/plan → B12 true → E09 | EY-A16 (A and D delete); EY-A20 |
| Bad parameters / unknown command | B01 true → E01; or V → B08a–c true → E05 | EY-A19 |

The unit tests check error-state preservation, exact owner matching, and count
changes as observable outputs, rather than merely checking that a function ran.
`lookup()` tests cover active/disabled lookup and invalid/missing IDs (EY-A01,
A02); tombstone invisibility is checked in EY-A09.

## 3. Account scanning in save()

`save()` delegates serialization to `write_accounts()` (`file_handler.c:157`).
After the header, the `for` loop visits numeric slots **1 through 99999** in
ascending order. Status 0 means unused and X means deleted in this session:
both are skipped. A/D accounts are checked and emitted with `%05d` IDs and
integer-cent formatting `%d.%02d`. Therefore sorting does not depend on input
row order and floating-point rounding is avoided.

On a successful save the scan has 99999 iterations, even with no accounts.
Zero *output rows* is not zero *scan iterations*. EY-F20 checks no output rows;
EY-F11 checks one; EY-F10 loads unsorted IDs 99999, 12345, 00001, deletes 12345,
and checks exactly 00001 then 99999. This covers unused slots, an X slot and
both retained statuses, including the first and last numeric IDs. These are
functional observations; no per-iteration execution trace was collected.

## 4. Event loop: zero, one, two, many

`write_events()` (`file_handler.c:176`) writes the header once, then traverses
`Event.next` and writes each newline-terminated row. It replaces old history;
it does not read or append a previous session. The caller supplies only its
current session's successful events.

| Iterations | Fixture and expected output | Executed test |
|---|---|---|
| 0 | NULL head; previous history replaced by header only | EY-F11 |
| 1 | One row with amount 1.00; header + 1 row | EY-F14 |
| 2 | Amounts 1.00, 2.00; header + 2 rows in that order | EY-F15 |
| Many (5) | Amounts 1.00 through 5.00; header + 5 rows in that order | EY-F12 |

These are synthetic event fixtures, not a claim that real monetary commands
were executed. All four tests compare full file contents. EY-F18 checks the
early error edge for a malformed event and verifies both originals survive.

## 5. Persistence paths and feasibility

Successful load parses into separate storage, selects a thread-local UTF-8
locale, and publishes account memory only after complete validation. A failed
load leaves prior memory intact, changes no data files and blocks save. The
CLI must still stop when load returns false; no CLI exists in this baseline.

Save stages both outputs using exclusive `mkstemp`, checks writing, flushing,
fsync and closing, then creates an exclusive hard-link backup of the original
accounts. Only then are outputs renamed. An existing backup, including a
dangling symlink, causes BACKUP_BUSY (EY-F13). A real history-rename failure is
caused by a nonempty directory at `data/transactions.csv` (EY-F17); the test
checks SAVE_FAILED, the old accounts, the directory's sentinel and backup
cleanup. All fixtures also check that no staging files remain.

Feasible and observed: normal save; empty data; invalid load followed by
blocked save; backup collision; malformed event; history rename failure with
successful account restoration. Feasible but **not executed**: allocation or
locale failure, disk full, fsync/fclose errors, failed account rename, failed
hard link due to filesystem limitations, failed rollback (RESTORE_FAILED),
and failed backup deletion after success (BACKUP_RETAINED).

Infeasible in the baseline control flow / documented valid-state assumptions:

- A single manage call takes both create and delete: create returns at C01.
- Evaluation reaches `id_ok(NULL)` from manage: the preceding NULL check exits.
- An unknown command reaches P01: B08 rejects it.
- A disabled account successfully changes plan: B10 rejects it first.
- A second NP changeplan reaches the count increment: B11b returns E08.
- A successful increment starts at INT_MAX: B12 returns E09 first.
- The successful account scan has zero, one or two iterations: its fixed
  numeric range forces 99999 iterations. Row count can be zero, one or two.
- Count == INT_MAX cannot be the rejection reached after an earlier bad-owner
  condition: control exits at that earlier check. It is not a separate tested
  overflow path for that input.

## 6. Selection method and completion criterion

Tests use equivalence partitions (valid/invalid fields, A/D/X/unused/fresh,
SP/NP, exact/mismatched owner), boundary values (0.00, 99999.99, 100000.00,
INT_MAX-1, INT_MAX), lifecycle sequences, and event-loop cardinalities.
Expected results are explicit state or byte-for-byte file assertions.

Completion for this contribution is: every requested account and file test
category has an executable test; the Linux C17 warning-as-error build passes;
all 20 account and 23 file tests pass; Enes's existing tests pass; all three
single-change mutants compile and are distinguished by a named test; the
remaining gaps are disclosed. The actual runs in
[`../evidence/eylul/baseline-01.log`](../evidence/eylul/baseline-01.log) and
[`../../mutations/eylul_results.md`](../../mutations/eylul_results.md) satisfy
the initial checks (21 file tests). The CRLF follow-up records the current
23-file-test run. No percentage for branch, path, statement or MC/DC coverage is
claimed, and exhaustive path coverage is not the completion criterion.

## 7. Remaining limitations

- Irem's transaction/CLI implementation is absent from the starting main.
  `fresh` is set and reset correctly (EY-A03/A17, EY-F19), but rejection by
  `perform()` and CLI termination on malformed files await cross-module tests.
- `save()` cannot determine whether a supplied event came from a successful
  command: successful-only, session-local enqueueing is the caller's contract.
- Save assumes one process and an acyclic event list. There is no concurrent
  writer lock, crash-atomic two-file commit or directory fsync guarantee.
- Cleanup failure can leave a backup or staging file for manual inspection.
  RESTORE_FAILED preserves the original account backup where possible.
- The exact header accepts LF or CRLF and no BOM. Data balances require two
  decimals; the final data-row terminator is optional. Bare CR is not a supported
  terminator. Invalid UTF-8 is rejected. Owner comparison
  performs no Unicode normalization. The full adversarial Unicode space and
  very large files have not been exhaustively tested.
- Fresh accounts also reject management changes until a subsequent load,
  following the supplied audit README's lifecycle contract.
- No human peer review or pair-programming session has occurred as part of
  this recorded work. Enes's review is a later PR step.

## 8. CRLF regression follow-up — 2026-12-24

`read_account_line()` normalizes only a terminal CRLF pair to LF before the
existing header/row checks. Both getline call sites use it, so the header and
all records accept LF or CRLF independently. It does not trim whitespace or
remove a CR inside a field. The writer continues to emit canonical LF output.

EY-F22 loads a complete CRLF file with a UTF-8 owner, active and disabled
accounts, both plans and numeric boundaries. It asserts decoded fields and
that loading leaves the original file bytes/history unchanged. EY-F23 checks
LF-header/CRLF-row and CRLF-header/LF-row combinations, retaining a final data
row without a terminator. EY-F03 now rejects malformed CRCRLF, trailing header
space and bare CR rather than rejecting valid CRLF. EY-F16 additionally checks
embedded CR and an unterminated row ending in bare CR.

At 16:28:19 UTC, both new tests failed against the pre-fix implementation,
exit 1 ([before log](../evidence/eylul/crlf-regression-before.log)). At 16:28:43
UTC, the fixed implementation passed all 20 account and 23 file tests plus
Enes's suite, exit 0 ([after log](../evidence/eylul/crlf-regression-after.log)).
All three existing mutants still compiled and were killed in independent
copies of this new baseline. Complete logs and fingerprints are under
[`crlf-mutations/`](../evidence/eylul/crlf-mutations/results.json).

# Eylul mutation evidence

## Initial run

Actual execution: **2026-12-24 10:28:58 UTC** (13:28:58 Europe/Istanbul).
Linux/aarch64, Debian GCC 12.2.0, Docker `python:3.12-bookworm`.
Image digest: `sha256:1881c05f01b230414fa4b1fc23f0ac4890a34d1ebdfddbf8e06324dc0bf02ff3`.
Flags: `-std=c17 -D_POSIX_C_SOURCE=200809L -Wall -Wextra -Wpedantic -Werror`.

## Baseline and isolation

Source: `016ef96da663f82677a6c6b2e26983888082b172`. Tests are the exact files
subsequently committed as `ec5d9380b016b347716c6638ac0d62b5d2c0e3b2`.
The independent baseline run compiled both binaries, passed 20 account and
21 file tests and exited **0**. The runner copied the same baseline files into
a new temporary directory for each mutant and applied exactly one patch.
Each patch contains one intentional edit in `src/account.c`. No mutant was
applied to the final working source. Per-file fingerprints and complete logs:
[`results.json`](../docs/evidence/eylul/mutations/results.json),
[`baseline.log`](../docs/evidence/eylul/mutations/baseline.log).

| Mutant | One intentional edit | Compilation | Test exit | Killing test / observable difference | Result |
|---|---|---|---|---|---|
| [EY-M01](EY-M01.patch), value | Create maximum becomes MAX_BAL-1, one cent lower | Both binaries compiled | 1 | EY-A06: baseline accepts 99999.99; mutant returns `Rule balance`, causing the success assertion to fail | Killed |
| [EY-M02](EY-M02.patch), decision | Non-delete lifecycle guard changes `status != 'A'` to `status == 'A'` | Both binaries compiled | 1 | EY-A08: baseline disables A to D; mutant rejects the active account. EY-A18 additionally detects acceptance of an already disabled account | Killed |
| [EY-M03](EY-M03.patch), statement | Remove the shared successful-management `a->count++` statement | Both binaries compiled | 1 | EY-A15: baseline count 7 becomes 8 after changeplan; mutant leaves 7, failing `count == 8` | Killed |

The observations above are supported by the failed assertions and PASS/FAIL
lines; the logs are not invented numeric traces.

Full observed failing test sets:

- EY-M01: EY-A06 ([log](../docs/evidence/eylul/mutations/EY-M01.log)).
- EY-M02: EY-A08, A12, A13, A15, A18, A20
  ([log](../docs/evidence/eylul/mutations/EY-M02.log)).
- EY-M03: EY-A08, A09, A10, A11, A12, A13, A15, A20
  ([log](../docs/evidence/eylul/mutations/EY-M03.log)).

All 21 file tests passed under each mutant. Killing the three selected mutants
does not establish exhaustive mutation or path coverage. A compilation failure
would have been classified as invalid, not killed; none of these failed to compile.

## Reproduction

In Linux with a C compiler, Git, Python 3 and a UTF-8 locale:

```sh
sh scripts/test_eylul.sh
python3 scripts/test_eylul_mutations.py /tmp/eylul-mutation-evidence
```

Use a separate output directory to preserve this run's committed evidence.
The runner checks that only `src/account.c` changes in each disposable copy,
records compiler/test output and exit status, rejects a failing baseline or a
noncompiling mutant, and verifies that original-file fingerprints remain intact.

## CRLF follow-up run — 2026-12-24 16:28:43 UTC

The loader and integration tests changed to accept LF/CRLF. The same three
patches were rerun from independent copies of that updated baseline. Baseline:
20 account + 23 file tests passed, exit 0. Each mutant compiled, exited 1 and
was killed by the same tests listed above; all 23 file tests passed under each
mutant. The account source and mutant patches themselves did not change.

The original evidence above is preserved. Updated source/test fingerprints,
compiler information and exact failure sets are in
[`crlf-mutations/results.json`](../docs/evidence/eylul/crlf-mutations/results.json).
Complete output is available for the
[baseline](../docs/evidence/eylul/crlf-mutations/baseline.log),
[EY-M01](../docs/evidence/eylul/crlf-mutations/EY-M01.log),
[EY-M02](../docs/evidence/eylul/crlf-mutations/EY-M02.log), and
[EY-M03](../docs/evidence/eylul/crlf-mutations/EY-M03.log).

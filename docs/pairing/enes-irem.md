# Enes and İrem — Pair Programming Record (`EN-S01`)

- **Date:** 2026-12-25
- **Written up:** 2026-12-28
- **Participants:** Enes Karaoğlu (**Driver**), İrem Su Köse (**Navigator**)
- **Scope:** `GR-04.06` — Admin exemption from standard withdrawal and bill-payment session limits (`EN-S01`) and session mutation suite (`EN-M01`–`EN-M03`).
- **Linked PR / Commit:** [PR #5](https://github.com/eneskaraogluu/SQA-Banking-project/pull/5) (`c60f26c`)

## Session Summary

Enes drove the implementation of the `EN-S01` system test in
`tests/system/irem_cli_test.py` and the three session mutants while İrem
navigated the CLI test harness conventions, oracle assertions, and RTM linkage.

- Designed `EN-S01` with Ahmet’s active `SP` account starting at `6000.00 TL`:
  admin withdraws `500.01 TL` (1 kuruş above the standard withdrawal cap) and
  pays `2000.01 TL` to `EC` (1 kuruş above the standard company cap).
- Verified that both operations succeed in admin mode, each charges `0.05 TL`
  (`SP` fee), the closing balance is `3499.88 TL` with transaction count `2`,
  and `transactions.csv` records both accepted rows in order.
- Reviewed the three single-change session mutants (`EN-M01`, `EN-M02`, `EN-M03`)
  to ensure each compiled cleanly and was killed by a targeted unit assertion.

## Verification

- Isolated run: `python3 tests/system/irem_cli_test.py build/bank build/evidence/enes-isolated --case EN-S01` → `PASS EN-S01` (exit 0).
- Combined run: `make verify` in Linux Docker passed (`docs/evidence/enes/gr-04.06.md`, `docs/evidence/final/verify.log`).

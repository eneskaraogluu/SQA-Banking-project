# Eylül and İrem — Pair Programming Record (`PR #4` `IR-S23` & Verification)

- **Date:** 2026-12-27
- **Written up:** 2026-12-28
- **Participants:** Eylül Kalfa (**Driver**), İrem Su Köse (**Navigator**)
- **Scope:** `GR-06.05` — Paybill error-priority verification (`IR-S23`) and cross-module regression check ahead of final packaging.
- **Linked PRs / Commits:** [PR #4](https://github.com/eneskaraogluu/SQA-Banking-project/pull/4) (`a0dc2de`), [PR #7](https://github.com/eneskaraogluu/SQA-Banking-project/pull/7) (`8c6f26b`)

## Session Summary

Eylül and İrem reviewed the validation precedence contract in `README.md` and
`src/transaction.c` (`perform()`) together and re-ran `IR-S23` in isolation and
within the full test suite:

- Confirmed that when a `paybill` request supplies both an invalid company code
  (`XX`) and a malformed amount (`abc`) on an otherwise valid account (`00001`),
  `perform()` returns `Malformed company` before calling `parse()`.
- Verified that `IR-S23` checks exact console prompts, empty stderr, exit status
  `0` on logout, and byte-identical `accounts.csv` and header-only
  `transactions.csv`.
- Cross-checked the updated RTM and coverage tables so `EY-S01`, `EY-S02`, and
  `IR-S23` were consistently linked across `docs/reviews/eylul_pr4.md` and
  `docs/analysis/irem_team_coverage.md`.

## Verification

- Isolated rerun: `docs/evidence/eylul/pr-4-ir-s23.log` (`PASS IR-S23`, exit `0`).
- Clean Linux Docker rerun: `docs/evidence/final/clean-copy-eylul-student.log` (`verify_exit=0`).

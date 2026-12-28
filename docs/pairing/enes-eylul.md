# Enes and Eylül — Pair Programming Record (`PR #2` CRLF & `PR #6` `FS-01.08`)

- **Date:** 2026-12-26
- **Written up:** 2026-12-28
- **Participants:** Enes Karaoğlu (**Driver**), Eylül Kalfa (**Navigator**)
- **Scope:** Review of `PR #2` LF/CRLF CSV regression tests (`EY-F22`, `EY-F23`) and verification of `PR #6` (`FS-01.08` logout backup retention `EY-S01` and restore failure `EY-S02`).
- **Linked PRs / Commits:** [PR #2](https://github.com/eneskaraogluu/SQA-Banking-project/pull/2) (`8b86e23`), [PR #6](https://github.com/eneskaraogluu/SQA-Banking-project/pull/6) (`6ac129f`)

## Session Summary

Enes and Eylül walked through the CSV loader and safe-save rollback logic
together to close the persistence requirements (`FS-01.06` and `FS-01.08`):

- Confirmed that `src/file_handler.c` strips only terminal CRLF pairs on input,
  rejects stray carriage returns, and continues writing LF on save (`EY-F22`
  and `EY-F23` failed before `8b86e23` and passed afterward).
- Verified the test-only `rename`/`unlink` fault wrapper
  (`tests/system/eylul_backup_faults.c`) so `EY-S01` triggers `BACKUP_RETAINED`
  (`OK logout (backup retained)`, exit `0`) and `EY-S02` triggers
  `RESTORE_FAILED` (`File error restore failed; original retained in data/accounts.csv.bak`,
  exit `1`) without modifying production sources.
- Re-ran the Linux Docker verification and approved PR #6 before merging to `main`.

## Verification

- `make test-eylul-cli` and `make test` exited `0` (`docs/evidence/eylul/fs-01.08/cli.log`, `docs/evidence/eylul/fs-01.08/make-test.log`).
- Both PR #2 and PR #6 were approved and merged into `main`.

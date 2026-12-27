# PR #5 technical verification

Reviewed change: [PR #5 — admin cap exemption and session mutants](https://github.com/eneskaraogluu/SQA-Banking-project/pull/5)
at [c60f26c](https://github.com/eneskaraogluu/SQA-Banking-project/commit/c60f26cd2293890766df2b035158c2e1ec7e2ed2).
Reproduction used main at `c943797`, which contains the merged change and the
same session source and three patches.

- EN-S01 starts Ahmet's SP account at 6000.00 TL and runs the CLI in admin mode.
  Withdrawal of 500.01 TL and payment of 2000.01 TL to EC both succeed. Each
  charges 0.05 TL. The observed row was `00001,Ahmet,A,3499.88,SP,2`.
  The two history rows contain the exact principal amounts in order.
- EN-M01 changes the withdrawal cap by one kuruş, EN-M02 changes the cap
  comparator, and EN-M03 removes the assignment of the session owner. Each
  patch makes one change to `src/session.c`. All three compiled and were
  detected by their designated assertions in isolated copies. No compilation
  failure was counted as a detection.
- `make test-enes` exited 0. `python3 scripts/test_enes_mutations.py --output
  <temporary-directory>` exited 0 with baseline passed and EN-M01, EN-M02
  and EN-M03 classified as killed. The subsequent `make test` exited 0 and
  reported EN-S01 as PASS.

**İrem Su Köse's review decision: Approve.** İrem confirmed this decision
after reviewing the technical summary and reproduced results above. This
records her decision in the repository. No GitHub review was submitted on
PR #5 as part of this change.

[EN-S01 evidence](../evidence/enes/gr-04.06.md) ·
[Session mutant results](../../mutations/enes_results.md)

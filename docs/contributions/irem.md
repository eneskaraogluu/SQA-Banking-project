# Irem contribution record

Scope approved by Irem: transaction module, CLI, integration, test automation, structural/data-flow analysis and transaction mutation study. Base: bc12386777f1f218a032b3d08ae4a3991170db87 on feature/irem-transactions-cli.

Codex implemented the changes and executed the recorded verification with the user's approval. Existing Enes validation/session code and Eylul account/file code and their tests remain attributed to the respective teammates. The separate reference archive served as a design reference. Its prior results were not reused as verification here. The course requires genuine student contribution and learner-created mutants. These AI-assisted examples and results should be reviewed and understood by Irem and do not serve as evidence of unaided authorship, pair programming or peer review.

Added src/transaction.c and src/main.c, tests/irem entry points under unit/integration/system, PDF fixtures, three independent IR mutant patches and automation. Updated Makefile and README for team commands, error order and Darwin compatibility. Produced docs/irem_test_plan.md, docs/irem_rtm.md and docs/analysis/irem_resulting.md.

No commit, push, merge, pairing session or review is claimed for this change. The planned review points are arithmetic and atomic state change, CLI and PDF replay, then coverage, traceability and mutation evidence. Record actual student changes and real review details when they occur.

## V2 implementation provenance

Codex added the new session, equivalence/boundary/robustness and model tests,
rule registry, coverage notes and evidence generator. The four prioritized
scenarios are AI-assisted additions.

## Irem's individual test contribution

Irem added IR-S22 in tests/system/irem_cli_test.py with AI assistance. In one
standard session, the test transfers 100.00 TL from Ahmet's SP account to
Ahmet's initially empty NP account and immediately withdraws 50.00 TL from
that recipient. The oracle checks both saved accounts and the two ordered
history rows. Irem reported that make test-irem passed, including IR-S22.
Irem also implemented the optional exact-ID case selector in the CLI test
driver with AI guidance. It leaves full runs unchanged, rejects selecting
one half of a paired session, and reports an unknown case ID. Irem reported
exit 0 for IR-S22 and exit 2 for IR-NOT-FOUND and IR-S10B. Codex reproduced all
three results and verified both paired sessions and IR-S22 in make verify
on macOS, exit 0. The RTM now links GR-03.04 to IR-S22. No peer review or
pair-programming activity is claimed for these contributions.

## GR-06.05 integration follow-up

Enes assigned the conflicting-input test to Irem. At Irem's direction,
Codex added IR-S23 and ran it in isolation and with make test on macOS. The
test checks the README's company-before-amount precedence without changing
production behavior. Both runs exited 0 and both CSVs matched their
initial bytes in the isolated case. This is AI-assisted follow-up work.

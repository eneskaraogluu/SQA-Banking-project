# Banking System — SQA Final Report Draft

The C17 simulator uses local UTF-8 account and transaction files. Validation
checks account identifiers, owners, and integer-kuruş inputs. Session logic
applies per-owner quotas, account logic handles lifecycle changes, and
the transaction engine validates balances and fees before applying updates.
The CLI coordinates login, commands, and saving both CSV files at logout.

## Test strategy and functional results

The [test plan](irem_test_plan.md) covers unit, integration, system and
acceptance testing. The [RTM](irem_rtm.md) links requirements to observed
test cases. The [Linux verification log](evidence/enes/verify.log) includes
all three member suites and the PDF example; 89 of 90 rules passed
(98.89%). FS-01.08, the CLI's backup-retention or restore-failure output,
is the remaining unexercised rule in this run.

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

See [Enes](contributions/enes.md), [Eylül](contributions/eylul.md) and
[İrem](contributions/irem.md) for individual scope and AI disclosure.
Before submission, link the actual task board, peer reviews and pairing
records, add the final complete coverage and mutation runs, and identify the
exact revision used for clean-copy verification and the live defense.

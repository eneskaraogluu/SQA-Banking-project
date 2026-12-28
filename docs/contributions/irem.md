# Irem contribution record

My workstream covered the transaction module, CLI, integration verification,
test automation, control-flow and data-flow analysis, and transaction mutation
testing. The implementation and follow-up were merged through [PR #3](https://github.com/eneskaraogluu/SQA-Banking-project/pull/3) and [PR #4](https://github.com/eneskaraogluu/SQA-Banking-project/pull/4). The contribution
history is preserved in the [original implementation record](https://github.com/eneskaraogluu/SQA-Banking-project/blob/8b612366ad915c578e1de3b3d0809e72255b427f/docs/contributions/irem.md)
and the [error-priority follow-up record](https://github.com/eneskaraogluu/SQA-Banking-project/blob/a0dc2ded41e116d23f7ab802f1190a214c51fbe3/docs/contributions/irem.md).
Enes owns the validation and session modules and their tests. Eylül owns the
account and file modules and their tests.

## Implementation and verification scope

- `src/transaction.c` handles balances, fees, quotas and transaction records.
  `src/main.c` handles CLI dispatch, session termination and CSV save outcomes.
- The verification suite includes IR-U and IR-I tests, system scenarios
  IR-S01 through IR-S23, randomized scenarios IR-G01 and IR-G02, and PDF
  acceptance replay IR-A01. The suite covers sessions, equivalence partitions,
  boundaries, robustness and state preservation.
- The IR-M01, IR-M02 and IR-M03 experiment detected two mutants in the PDF-only
  pilot (66.67%) and all three in the expanded suite (100%).
  See the [mutation results](../../mutations/irem_results.md).
- The [test plan](../irem_test_plan.md), [RTM](../irem_rtm.md) and
  [resulting() analysis](../analysis/irem_resulting.md) describe the tests,
  acceptance oracles and code-level evidence. All 90 RTM
  subrules passed at the time of this work. The registry later grew to 94 rules,
  and all 94 pass in the [final run](../irem_rtm_results.csv).

## Individual contributions

I added IR-S22 to exercise a withdrawal immediately after an internal transfer
to an initially empty account in the same standard session. The test transfers
100.00 TL from Ahmet's SP account to his NP account, then withdraws 50.00 TL
from the recipient and checks both saved accounts and the ordered history.
I also implemented the exact-ID `--case` filter. The observed exit codes
were 0 for IR-S22 and 2 for both the unknown ID IR-NOT-FOUND and the paired
session component IR-S10B. Full-suite verification also passed IR-S22 and
the paired sessions. IR-S22 is the witness for GR-03.04.

## GR-06.05 integration follow-up

IR-S23 supplies company `XX` and amount `abc` in one paybill request. The
observed response was `Malformed company`, consistent with the README.
Both CSVs remained byte-for-byte unchanged in the isolated case. The isolated
test and full `make test` exited 0. See the [execution record](../evidence/irem/gr-06.05.txt).

The [PR #5 technical verification](../reviews/irem_pr5.md) records the
reproduced results and the status of the student review.

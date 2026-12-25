# Requirements traceability

The versioned rule registry is [irem_rtm_rules.tsv](irem_rtm_rules.tsv). Each row has one observable obligation, a stable PDF identifier and a specific test witness or an explicit open marker. Enes aliases identify assertion groups in the unchanged Enes suite: EN-ID=test_account_ids, EN-NAME=test_owner_names, EN-PARSE=test_money_parser, EN-LOGIN=test_standard_login. Their common executable writes one success line after all groups return. EY and IR IDs are emitted by their own drivers. The CLI assertion ledger treats a completed process with a mismatching oracle as failed.

After a clean verification captured in a log, derive the results with:

```sh
python3 scripts/irem_traceability.py verify.log build/evidence/system/case-results.csv build/evidence/traceability
```

The CSV records Exercised or Not exercised, Pass/Fail/Partial/Not run and the evidence for each named test. Exercised coverage is exercised subrules divided by all identified subrules. It is neither a count of test IDs nor a replacement for the gap list. Keep unexercised rules in the denominator. Evidence comes from the same clean verification and its matching CLI ledger.

## Test techniques and oracles

- Equivalence partitions include malformed versus absent IDs, inactive or foreign accounts, malformed and valid amounts, company codes, fresh and reloaded accounts, invalid versus standard/admin login modes. IR-S02, IR-I02/03, IR-S14/19/21 and IR-I07 cover representatives.
- Boundaries include owner lengths 0/1 and 19/20/21 UTF-8 characters; exact recipient ceiling plus one cent; positive/zero transfer arithmetic and capped partial sums. IR-S11, IR-S15, IR-S17 and IR-U03/04/05 supply these witnesses.
- Robustness covers a 4096-zero amount prefix, NUL inside a money field, CRLF, EOF after successful changes and mid-transfer, and invalid account file handling. IR-G01 and IR-G02 add 120 deterministic requests each. The mixed script covers withdrawal, bill payment and deposits; it is not an independent randomized transfer model.
- Output evidence includes all eight history event types, fixed money formatting, empty history replacement, history order, both active and disabled account rows, meaningful error classes, and exit status. IR-A01, IR-S01/06/09/10/11/12/19 and IR-I01 compare the relevant artifacts.

The specialist and personal-work gaps are in irem_team_gaps.md and contributions/irem_student_tasks.md.

## Delivery verification

[irem_rtm_results.csv](irem_rtm_results.csv) records the latest macOS
make test run, exit 0. IR-S22 exercises GR-03.04 and IR-S23 exercises
GR-06.05. 88 of 90 identified rules were exercised (97.78%). All 88
exercised rows passed and two remain Not run. See the [GR-06.05 execution
record](evidence/irem/gr-06.05.txt) for the isolated run and both file
comparisons. The independent Linux
verification reported by the user was for the earlier audit snapshot. The
current snapshot has no new Linux run.

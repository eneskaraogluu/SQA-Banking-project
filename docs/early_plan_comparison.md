# Early test plan and the final project

[early_test_plan.md](early_test_plan.md) is the test plan of a prototype that İrem
prepared and shared with the team before the shared repository started on
23 December 2026. Our two copies of the file are dated 20 and 22 December. We added
the file to the repository, unchanged, on 28 December.

The first part of the file is the plan. Its last two sections, "Verification addendum
after implementation" and "Post-audit extension", were written after the prototype
was coded. The team used the prototype as a design reference. Its test results are
not used in this submission, and its test IDs are different from ours.

| Early plan | Final project |
|---|---|
| All ten commands, roles, exact arithmetic and saved files | 94 rules in the [RTM](irem_rtm.md) |
| Main risks: partial transfers, unauthorized debits, lost updates | `IR-I04`, `IR-I06`, `IR-I08`, `EY-F17`, `EY-S02` |
| Four levels: C functions, integration, piped sessions, acceptance stories | The same four levels in the [test plan](irem_test_plan.md) |
| Fee and limit boundaries | `EN-LIMIT`, `IR-U03`–`IR-U05`, `IR-R01`, `IR-S11` |
| Example results 1149.85 and 400.00 | `IR-A01` |
| 150 seeded trials | 240 requests in `IR-G01` and `IR-G02` |
| Another withdrawal limit, then the original restored | 500, 600 and 500 TL regression runs |
| Reviewed coverage gaps | 34 missed outcomes explained in the [report](final_report.md) |
| Twelve mutants | Nine, which is the minimum for a team of three |

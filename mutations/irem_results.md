# Transaction mutation experiment

Each IR patch changes exactly one source expression or statement. scripts/irem_experiments.py copies the same original, compiles each mutant independently and keeps the original source fingerprint. A failure to apply or compile is not counted as a kill. Logs and scores are generated under the chosen evidence directory.

| ID | Type | Change | PDF-only pilot | Full witness |
|---|---|---|---|---|
| IR-M01 | Value | Student fee 5 to 6 | Killed: wrong saved balance | IR-U01 rejects fee 6 |
| IR-M02 | Decision | Lower-bound condition < to <= | Survived: no exactly zero balance | IR-U03 expects exact zero to pass |
| IR-M03 | Statement | Remove target balance increment | Killed: wrong recipient balance | IR-I01 expects full principal credit |

MacOS verified the controlled PDF-only selection at 2/3 (66.67%) and the expanded suite at 3/3 (100%), with baseline acceptance and no equivalent or invalid mutants. Both runs used the same three patches. The subsets demonstrate test improvement and do not imply that IR-U03 was first written after the pilot. Student participation and review of this AI-assisted work must be recorded separately.

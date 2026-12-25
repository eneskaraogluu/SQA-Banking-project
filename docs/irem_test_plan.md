# Irem test plan

Baseline: bc12386777f1f218a032b3d08ae4a3991170db87. Scope: transactions, CLI and interaction with existing validation, session, account and file modules. Highest risks are partial transfer, incorrectly charged rejections, incorrect cumulative quotas and changes saved at EOF.

Use direct arithmetic tests, in-memory integration with real modules and isolated CLI directories. Separate syntax, unavailable account, authorization, quota, funds and count errors. Probe inclusive limits, nearby values, fees and successful/failed state changes. Check the official PDF fixture as an acceptance oracle. Compare exact events, both CSV files and exit status. Run Enes and Eylul's original tests as regression guards. Record unavailable platforms and untested rules explicitly.

Record executable test IDs, actual outcomes and commands. Measure structural coverage separately from source-level CFG and data-flow reasoning. Run three isolated single-change mutants and record baseline, valid kills and survivors. Complete only after a clean build and repeatable checks. Contribution, pairing and review evidence must come from actual work.

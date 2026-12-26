# Team gaps at verification

**2026-12-26 update.** The [FS-01.08 results](evidence/eylul/fs-01.08/cli.log)
close the two logout message and exit checks listed below. The table records
the earlier verification. See the [current matrix](irem_rtm.md) for rule results.

| Area | Available evidence | Owner decision or missing work |
|---|---|---|
| Enes validation and session | Existing unit suite and allowed analysis; supplemented by the Irem team coverage cross-reference | Enes needs to confirm case-level ownership and the team statement-count method. No three Enes executable patches or independently reproduced mutation results exist in this checkout. |
| Eylul accounts and CSV | Existing 20 account and 23 file tests, manage blocks, event-loop cardinalities, EY-M01/02/03 patches and historical evidence | Retain original evidence. Team statement count and direct CLI tests for injected backup retention and restore failure remain open. No new Eylul-authored work is claimed. |
| Irem transactions and CLI | Two CFGs in combined evidence, condition witnesses, regression and three IR mutants; exact source inventory is limited to resulting and allowed | Personal code and test tasks in irem_student_tasks.md, current Linux rerun and residual RTM gaps. |
| Team combined | Existing member analyses and AI-assisted cross-reference | Nine valid, genuinely authored mutants are not evidenced. Shared statement measurement, current cross-platform evidence, genuine review/pairing and individual demonstration remain open. |

No source or test files owned by Enes and Eylul were edited in this round.

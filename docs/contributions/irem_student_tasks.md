# Student work and completion status

The original V2 scenarios and analyses were AI-assisted. Irem subsequently completed the first two tasks below with AI support. IR-S22 and the case filter are recorded in [irem.md](irem.md). The remaining explanation, review and pairing tasks have no completion evidence.

| Task | Work to do | Evidence to keep |
|---|---|---|
| Write your own test — completed as IR-S22 | Add a separately named case where a standard owner uses two active accounts that belong to them. One account receives a transfer and then immediately funds a new debit in the same process. Select values and calculate both final balances, counts, limits and events yourself. | Your oracle before execution, new test diff, actual full output and exit. This is GR-03.04 in the RTM. |
| Make your own code contribution — completed as the case filter | Add an optional filter to the CLI test harness so an exact case ID can be run from a fresh fixture. Decide how to handle an unknown ID and dependent two-process cases. Leave current default behavior and all production sources intact. | Your design, patch, full run, single-case run, invalid-ID exit and evidence that dependent cases still work. |
| Explain and reproduce — open | Draw resulting() from memory, explain the false edge of the lower-bound condition, then apply the IR-M02 patch in a temporary copy and run the exact-zero witness yourself. | Real command output and explanation. Running an existing patch alone does not constitute authorship of that mutant. |
| Review and pair — open | Use actual teammates and discuss their real diffs. Record only sessions and repository actions that occurred. | Review link, commit, finding and retest. For pairing, both names, roles, task and resulting changes. |

The AI-added IR-S09 through IR-S21 and IR-G02 cases must not be attributed to independent student authorship.

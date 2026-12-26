# GR-06.05 — paybill error priority

On 2026-12-26, at Eylül's request, Codex inspected İrem's merged
[PR #4](https://github.com/eneskaraogluu/SQA-Banking-project/pull/4)
and reran IR-S23 from its [head commit](https://github.com/eneskaraogluu/SQA-Banking-project/commit/a0dc2ded41e116d23f7ab802f1190a214c51fbe3).
This record documents an AI-assisted technical check. No student approval
or pairing session is claimed.

**Finding.** The expected message and test agree with GR-06.05. The
[CLI contract](../../README.md#cli-fields-and-output) places company validation
before amount parsing. [perform()](../../src/transaction.c#L64-L73) returns
`Malformed company` for XX before it parses abc. Ahmet owns active account
00001 in the [fixture](../../tests/fixtures/pdf/accounts.csv), so the case
isolates two invalid fields on an otherwise valid request.

[IR-S23 at the reviewed revision](https://github.com/eneskaraogluu/SQA-Banking-project/blob/a0dc2ded41e116d23f7ab802f1190a214c51fbe3/tests/system/irem_cli_test.py#L372-L375)
checks the full console, including both prompts. Reversing validation order
would print `Malformed amount` and fail that comparison. The test also checks
empty stderr, successful logout and unchanged account and header-only history
bytes. Exit 0 describes logout, while the payment was rejected.

**Observed.** [Isolated Linux rerun](../evidence/eylul/pr-4-ir-s23.log)
from a temporary Git archive matched [İrem's record](../evidence/irem/gr-06.05.txt).
The CLI printed `Command> Account> Company> Amount> Malformed company`.
Both CSVs matched their starting bytes. The CLI and test runner exited 0.
IR-S23 also passed in the [team run](../evidence/eylul/fs-01.08/make-test.log).

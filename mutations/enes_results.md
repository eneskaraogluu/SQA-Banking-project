# Enes session mutation experiment

Run `python3 scripts/test_enes_mutations.py` from the repository root.
Each patch changes one source expression or statement. The runner compiles
the same original and mutated unit-test binaries in separate temporary
directories and saves the commands, outputs and exit statuses to
`build/evidence/enes-mutation`.

| ID | Type | Change | Killing assertion group and observed difference |
|---|---|---|---|
| EN-M01 | Value | Withdrawal cap 50000 → 50001 kuruş | `test_session_limits`: 50001 kuruş was accepted. |
| EN-M02 | Decision | Replace `<=` with `<` | `test_session_limits`: exactly 50000 kuruş was rejected. |
| EN-M03 | Statement | Remove the owner copy during successful login | `test_standard_login`: the session owner was not Ahmet after login. |

The baseline passed in Linux Docker. All three mutants compiled and their
tests terminated with the expected assertions (3/3 killed). See the
[machine-readable results](../docs/evidence/enes/mutation-results.json).
The result applies to these three patches and the Enes unit suite.
See the [contribution record](../docs/contributions/enes.md) for scope and
verification details.

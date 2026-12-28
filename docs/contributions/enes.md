# Enes - validation and session contribution

## Scope

- `src/validation.c`: account ID, UTF-8 owner-name and money validation.
- `src/session.c`: standard login and aggregate session limits.
- `tests/unit/enes_validation_session_test.c`: positive, negative and boundary tests for the owned functions.

The shared headers define the interface used by all three team modules.

## Requirements addressed

- FR-01 login behavior.
- GR-01 account number and owner-name rules.
- GR-02 money grammar and integer-kurus conversion.
- GR-04 withdrawal, transfer and per-company bill limits.

## Test selection

- Valid account boundaries: `00001` and `99999`.
- Invalid account partitions: zero, wrong length and non-digit input.
- Valid and invalid owner-name partitions.
- Accepted money forms and malformed decimal forms.
- Equality and one-kurus-over checks for all session-limit categories.
- Active versus disabled account login.

## Reproduction

```sh
make test-enes
```

Expected output:

```text
Enes validation/session tests passed.
```

## Combined verification follow-up

I implemented the EN-S01 system case and the three session mutation patches
(`EN-M01`, `EN-M02`, `EN-M03`) along with their runner
(`scripts/test_enes_mutations.py`). EN-S01 checks both admin limit exemptions
and SP fees against the same saved CSV files. The
[isolated evidence](../evidence/enes/gr-04.06.md),
[combined run](../evidence/enes/verify.log), and
[mutation results](../../mutations/enes_results.md) record the executed checks.

## Final additions, 28 December 2026

I added `IR-I08` and `IR-S24`, which check that a standard user cannot run any
administrative command, and `IR-S25`, which covers an invalid owner name at login
and four error messages that no CLI test had shown before. The production code did
not change. The [final run](../irem_rtm_results.csv) passed all 94 rules. İrem
and Eylül reviewed these additions on the same day.

Later that day I added `IR-S26`, for an overlong command and a last line without a
newline, and `IR-S27`, for input that ends during login.

I then opened [PR #11](https://github.com/eneskaraogluu/SQA-Banking-project/pull/11) for the follow-up plan, [PR #12](https://github.com/eneskaraogluu/SQA-Banking-project/pull/12)
for `IR-S28` and [PR #13](https://github.com/eneskaraogluu/SQA-Banking-project/pull/13) for `EN-S02`. Eylül approved all three
before I merged them.

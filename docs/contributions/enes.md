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

Codex prepared the EN-S01 system case and the three session mutation patches at
Enes's direction. EN-S01 checks both admin limit exemptions and the SP fees
against the same saved CSV files. The [isolated evidence](../evidence/enes/gr-04.06.md),
[combined run](../evidence/enes/verify.log), and
[mutation results](../../mutations/enes_results.md) record the executed checks.
These records describe AI-assisted work. Independent student authorship,
pair-programming, and human review are separate team records.

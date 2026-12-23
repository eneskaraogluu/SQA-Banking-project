# Enes - validation and session contribution

## Scope

- `src/validation.c`: account ID, UTF-8 owner-name and money validation.
- `src/session.c`: standard login and aggregate session limits.
- `tests/unit/enes_validation_session_test.c`: positive, negative and boundary tests for the owned functions.

The shared headers define the interface used by all three team modules. Other source implementations are intentionally not included in this branch.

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

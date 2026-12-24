/* Include bank.h before this header. lookup returns live (A/D) slots, including
 * fresh accounts. Monetary callers must require status A and !fresh.
 * NULL denotes an invalid, missing or deleted ID. */
Account *lookup(const char *id);
/* Caller enforces session/admin authorization and sets a UTF-8 LC_CTYPE.
 * NULL means success; errors leave account state unchanged. X is a deleted
 * slot, reserved until load starts a new session. Successful create sets fresh.
 * Other management operations reject fresh accounts. */
const char *manage(Request r);

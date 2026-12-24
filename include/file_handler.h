/* Include bank.h first. load reads data/accounts.csv with a UTF-8 locale.
 * LF and CRLF line endings are accepted; header content remains exact.
 * Failure preserves memory and files and blocks save; the caller must stop.
 * A successful load replaces memory and clears fresh/tombstone session state. */
bool load(void);
typedef enum {
  SAVED,
  SAVE_FAILED,
  BACKUP_BUSY,
  RESTORE_FAILED,
  BACKUP_RETAINED
} SaveResult;
/* Call only after a successful load, at logout. head is the current session's
 * successful-event list, in order, each row already CSV-encoded and newline
 * terminated. NULL writes only the header. Failed commands must not be queued.
 * Single-process use: two output renames are not a crash-atomic transaction.
 * RESTORE_FAILED / BACKUP_RETAINED require inspection of accounts.csv.bak. */
SaveResult save(Event *head);

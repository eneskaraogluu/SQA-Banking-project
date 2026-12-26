/* FS-01.08: keep the backup in place in the test executable only.
 * Successful publication reaches unlink. Failed history publication
 * reaches rename from the backup. All staging operations remain real. */
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

static const char backup[] = "data/accounts.csv.bak";

int ey_unlink(const char *path) {
  if (strcmp(path, backup) == 0) {
    errno = EACCES;
    return -1;
  }
  return unlink(path);
}

int ey_rename(const char *from, const char *to) {
  if (strcmp(from, backup) == 0 && strcmp(to, "data/accounts.csv") == 0) {
    errno = EACCES;
    return -1;
  }
  return rename(from, to);
}

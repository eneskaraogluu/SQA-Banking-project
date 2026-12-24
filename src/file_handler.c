#define _POSIX_C_SOURCE 200809L
#include "bank.h"

#include <errno.h>
#include <locale.h>
#include <sys/stat.h>
#include <unistd.h>

#define ACCOUNTS "data/accounts.csv"
#define HISTORY "data/transactions.csv"
#define BACKUP ACCOUNTS ".bak"
#define ACCOUNT_HEADER "account_id,owner,status,balance,plan,transaction_count\n"
#define EVENT_HEADER "command,account_id,target_id,owner,amount,company\n"

static bool loaded;

/* Do not change the application's process-wide locale. */
static locale_t utf8_locale(void) {
  locale_t locale = newlocale(LC_CTYPE_MASK, "C.UTF-8", (locale_t)0);
  if (!locale)
    locale = newlocale(LC_CTYPE_MASK, "en_US.UTF-8", (locale_t)0);
  return locale;
}

static bool count_value(const char *s, int *result) {
  if (!*s || strspn(s, "0123456789") != strlen(s))
    return false;
  errno = 0;
  char *end;
  long value = strtol(s, &end, 10);
  if (errno || *end || value > INT_MAX)
    return false;
  *result = (int)value;
  return true;
}

static bool decode_row(char *line, Account *next) {
  char *fields[6];
  char *cursor = line;
  for (int i = 0; i < 6; i++) {
    fields[i] = cursor;
    char *comma = strchr(cursor, ',');
    if (i == 5) {
      if (comma)
        return false;
    } else {
      if (!comma)
        return false;
      *comma = '\0';
      cursor = comma + 1;
    }
  }
  if (!id_ok(fields[0]) || !name_ok(fields[1]) ||
      (!EQ(fields[2], "A") && !EQ(fields[2], "D")) ||
      (!EQ(fields[4], "SP") && !EQ(fields[4], "NP")))
    return false;
  size_t n = strlen(fields[3]);
  if (n < 4 || fields[3][n - 3] != '.' ||
      strspn(fields[3], "0123456789") != n - 3 ||
      strspn(fields[3] + n - 2, "0123456789") != 2)
    return false;
  int balance = parse(fields[3]), count;
  if (balance < 0 || balance > MAX_BAL || !count_value(fields[5], &count))
    return false;
  Account *a = &next[atoi(fields[0])];
  if (a->status)
    return false;
  *a = (Account){.status = fields[2][0], .balance = balance,
                 .count = count, .np = EQ(fields[4], "NP")};
  strcpy(a->owner, fields[1]);
  return true;
}

/* Normalize only a terminal CRLF pair; leave field content and bare CR intact. */
static ssize_t read_account_line(char **line, size_t *capacity, FILE *input) {
  ssize_t length = getline(line, capacity, input);
  if (length >= 2 && (*line)[length - 2] == '\r' &&
      (*line)[length - 1] == '\n') {
    (*line)[length - 2] = '\n';
    (*line)[--length] = '\0';
  }
  return length;
}

bool load(void) {
  loaded = false;
  FILE *input = fopen(ACCOUNTS, "rb");
  if (!input)
    return false;
  Account *next = calloc(100000, sizeof *next);
  locale_t locale = utf8_locale();
  if (!next || !locale) {
    free(next);
    if (locale)
      freelocale(locale);
    fclose(input);
    return false;
  }
  locale_t previous = uselocale(locale);
  if (!previous) {
    free(next);
    freelocale(locale);
    fclose(input);
    return false;
  }
  char *line = NULL;
  size_t capacity = 0;
  ssize_t length = read_account_line(&line, &capacity, input);
  bool ok = length == (ssize_t)strlen(ACCOUNT_HEADER) &&
            memcmp(line, ACCOUNT_HEADER, strlen(ACCOUNT_HEADER)) == 0;
  while (ok && (length = read_account_line(&line, &capacity, input)) >= 0) {
    if (memchr(line, '\0', (size_t)length)) {
      ok = false;
      break;
    }
    if (length && line[length - 1] == '\n')
      line[--length] = '\0';
    ok = decode_row(line, next);
  }
  if (ferror(input) || !feof(input))
    ok = false;
  if (fclose(input))
    ok = false;
  uselocale(previous);
  freelocale(locale);
  free(line);
  if (ok) {
    memcpy(accounts, next, sizeof accounts);
    loaded = true;
  }
  free(next);
  return ok;
}

static FILE *stage(char *path) {
  int fd = mkstemp(path); /* Exclusive creation in the destination directory. */
  if (fd < 0)
    return NULL;
  FILE *stream = fdopen(fd, "w");
  if (!stream) {
    close(fd);
    unlink(path);
  }
  return stream;
}

static bool finish(FILE *stream, bool ok) {
  if (fflush(stream) || ferror(stream))
    ok = false;
  if (ok && fsync(fileno(stream)))
    ok = false;
  if (fclose(stream))
    ok = false;
  return ok;
}

static bool write_accounts(FILE *stream) {
  if (fputs(ACCOUNT_HEADER, stream) == EOF)
    return false;
  for (int id = 1; id <= 99999; id++) {
    const Account *a = &accounts[id];
    if (!a->status || a->status == 'X')
      continue;
    if ((a->status != 'A' && a->status != 'D') ||
        !memchr(a->owner, '\0', sizeof a->owner) || !name_ok(a->owner) ||
        a->balance < 0 || a->balance > MAX_BAL || a->count < 0)
      return false;
    if (fprintf(stream, "%05d,%s,%c,%d.%02d,%s,%d\n", id, a->owner,
                a->status, a->balance / 100, a->balance % 100,
                a->np ? "NP" : "SP", a->count) < 0)
      return false;
  }
  return true;
}

static bool write_events(FILE *stream, const Event *head) {
  if (fputs(EVENT_HEADER, stream) == EOF)
    return false;
  for (const Event *event = head; event; event = event->next) {
    size_t n = strnlen(event->row, sizeof event->row);
    if (!n || n == sizeof event->row || event->row[n - 1] != '\n' ||
        memchr(event->row, '\n', n - 1) || memchr(event->row, '\r', n) ||
        fputs(event->row, stream) == EOF)
      return false;
  }
  return true;
}

SaveResult save(Event *head) {
  if (!loaded)
    return SAVE_FAILED;
  struct stat info;
  if (lstat(BACKUP, &info) == 0)
    return BACKUP_BUSY;
  if (errno != ENOENT || lstat(ACCOUNTS, &info) || !S_ISREG(info.st_mode))
    return SAVE_FAILED;
  locale_t locale = utf8_locale();
  if (!locale)
    return SAVE_FAILED;
  locale_t previous = uselocale(locale);
  if (!previous) {
    freelocale(locale);
    return SAVE_FAILED;
  }
  char account_stage[] = ACCOUNTS ".tmp.XXXXXX";
  char event_stage[] = HISTORY ".tmp.XXXXXX";
  FILE *a = stage(account_stage);
  FILE *e = stage(event_stage);
  bool ok = a && e;
  if (a)
    ok = finish(a, ok && write_accounts(a)) && ok;
  if (e)
    ok = finish(e, ok && write_events(e, head)) && ok;
  uselocale(previous);
  freelocale(locale);
  SaveResult result = SAVE_FAILED;
  if (!ok)
    goto cleanup;
  /* link fails rather than replacing a pre-existing backup, including a
   * dangling symlink. Until both stages are complete no original is changed. */
  if (link(ACCOUNTS, BACKUP)) {
    result = errno == EEXIST ? BACKUP_BUSY : SAVE_FAILED;
    goto cleanup;
  }
  if (rename(account_stage, ACCOUNTS)) {
    /* The original is still in place even if backup cleanup fails. */
    unlink(BACKUP);
    goto cleanup;
  }
  if (rename(event_stage, HISTORY)) {
    if (rename(BACKUP, ACCOUNTS))
      result = RESTORE_FAILED;
    goto cleanup;
  }
  result = unlink(BACKUP) ? BACKUP_RETAINED : SAVED;
cleanup:
  /* Never unlink a name for which exclusive creation failed. */
  if (a)
    unlink(account_stage);
  if (e)
    unlink(event_stage);
  return result;
}

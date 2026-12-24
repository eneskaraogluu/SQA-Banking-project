#define _POSIX_C_SOURCE 200809L
#include "bank.h"
#include <dirent.h>
#include <locale.h>
#include <sys/stat.h>
#include <unistd.h>

#define AH "account_id,owner,status,balance,plan,transaction_count\n"
#define AH_CRLF "account_id,owner,status,balance,plan,transaction_count\r\n"
#define TH "command,account_id,target_id,owner,amount,company\n"
#define ROW "12345,Eylul Kalfa,A,12.34,SP,7\n"
#define A "data/accounts.csv"
#define T "data/transactions.csv"
#define CHECK(condition) do { \
  if (!(condition)) { \
    fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #condition); \
    return false; \
  } \
} while (0)

static bool put(const char *path, const char *text) {
  FILE *f = fopen(path, "wb");
  if (!f)
    return false;
  bool ok = fputs(text, f) != EOF;
  return fclose(f) == 0 && ok;
}

static bool equals(const char *path, const char *expected) {
  FILE *f = fopen(path, "rb");
  if (!f)
    return false;
  char actual[4096];
  size_t n = fread(actual, 1, sizeof actual, f);
  bool ok = !ferror(f) && n == strlen(expected) &&
            memcmp(actual, expected, n) == 0;
  return fclose(f) == 0 && ok;
}

static bool unchanged_rejection(const char *contents) {
  CHECK(put(A, contents));
  CHECK(put(T, "previous history\n"));
  accounts[12345] = (Account){.owner = "Before", .status = 'D', .count = 42};
  Account *before = malloc(sizeof accounts);
  CHECK(before != NULL);
  memcpy(before, accounts, sizeof accounts);
  bool rejected = !load();
  bool preserved = memcmp(before, accounts, sizeof accounts) == 0;
  free(before);
  CHECK(rejected && preserved);
  CHECK(save(NULL) == SAVE_FAILED);
  CHECK(equals(A, contents));
  CHECK(equals(T, "previous history\n"));
  return true;
}

static bool valid_load(void) {
  CHECK(put(A, AH "99999,Eylül Kalfa,D,99999.99,NP,2147483647\n"
                   "00001,Ali,A,0.00,SP,0\n"));
  CHECK(setlocale(LC_CTYPE, "C") != NULL);
  CHECK(load()); /* Loader selects its own UTF-8 locale. */
  CHECK(EQ(setlocale(LC_CTYPE, NULL), "C"));
  CHECK(accounts[99999].status == 'D' && accounts[99999].np);
  CHECK(EQ(accounts[99999].owner, "Eylül Kalfa"));
  CHECK(accounts[99999].balance == 9999999 && accounts[99999].count == INT_MAX);
  CHECK(accounts[1].balance == 0 && accounts[1].count == 0);
  CHECK(!accounts[1].fresh && !accounts[99999].fresh);
  return true;
}
static bool missing(void) {
  CHECK(put(T, "old\n"));
  CHECK(!load());
  CHECK(save(NULL) == SAVE_FAILED);
  CHECK(access(A, F_OK) != 0 && equals(T, "old\n"));
  return true;
}
static bool valid_crlf(void) {
  const char contents[] = AH_CRLF
      "99999,Eylül Kalfa,D,99999.99,NP,2147483647\r\n"
      "00001,Ali,A,0.00,SP,0\r\n";
  CHECK(put(A, contents) && put(T, "previous history\n"));
  CHECK(load());
  CHECK(EQ(accounts[99999].owner, "Eylül Kalfa"));
  CHECK(accounts[99999].status == 'D' && accounts[99999].np);
  CHECK(accounts[99999].balance == 9999999 && accounts[99999].count == INT_MAX);
  CHECK(EQ(accounts[1].owner, "Ali"));
  CHECK(accounts[1].status == 'A' && !accounts[1].np);
  CHECK(accounts[1].balance == 0 && accounts[1].count == 0);
  CHECK(!accounts[1].fresh && !accounts[99999].fresh);
  CHECK(equals(A, contents) && equals(T, "previous history\n"));
  return true;
}
static bool mixed_line_endings(void) {
  CHECK(put(A, AH "12345,Eylul Kalfa,A,12.34,SP,7\r\n"));
  CHECK(load());
  CHECK(accounts[12345].balance == 1234 && accounts[12345].count == 7);
  CHECK(put(A, AH_CRLF ROW "00001,Ali,D,0.00,NP,0"));
  CHECK(load()); /* Also retain support for an unterminated final data row. */
  CHECK(accounts[12345].count == 7 && accounts[1].status == 'D');
  CHECK(accounts[1].np && accounts[1].balance == 0 && accounts[1].count == 0);
  return true;
}
static bool header(void) {
  CHECK(unchanged_rejection("id,owner,status,balance,plan,transaction_count\n" ROW));
  CHECK(unchanged_rejection(""));
  CHECK(unchanged_rejection("account_id,owner,status,balance,plan,transaction_count\r\r\n" ROW));
  CHECK(unchanged_rejection("account_id,owner,status,balance,plan,transaction_count \r\n" ROW));
  CHECK(unchanged_rejection("account_id,owner,status,balance,plan,transaction_count\r"));
  return true;
}
static bool columns(void) {
  CHECK(unchanged_rejection(AH "12345,Eylul Kalfa,A,12.34,SP\n"));
  CHECK(unchanged_rejection(AH "12345,Eylul Kalfa,A,12.34,SP,7,extra\n"));
  return true;
}
static bool duplicate(void) { return unchanged_rejection(AH ROW ROW); }
static bool status(void) {
  CHECK(unchanged_rejection(AH "12345,Eylul Kalfa,X,12.34,SP,7\n"));
  CHECK(unchanged_rejection(AH "12345,Eylul Kalfa,AA,12.34,SP,7\n"));
  return true;
}
static bool plan(void) { return unchanged_rejection(AH "12345,Eylul Kalfa,A,12.34,sp,7\n"); }
static bool balance(void) {
  const char *values[] = {"12", "12.3", "12.345", "-1.00", "1e2", ".00", "100000.00"};
  for (size_t i = 0; i < sizeof values / sizeof *values; i++) {
    char contents[256];
    snprintf(contents, sizeof contents, AH "12345,Eylul Kalfa,A,%s,SP,7\n", values[i]);
    CHECK(unchanged_rejection(contents));
  }
  return true;
}
static bool count(void) {
  const char *values[] = {"-1", "+1", "1.0", "", "abc", "2147483648", "999999999999999999999999"};
  for (size_t i = 0; i < sizeof values / sizeof *values; i++) {
    char contents[256];
    snprintf(contents, sizeof contents, AH "12345,Eylul Kalfa,A,12.34,SP,%s\n", values[i]);
    CHECK(unchanged_rejection(contents));
  }
  return true;
}
static bool sorted_save(void) {
  CHECK(put(A, AH "99999,Zed,D,99999.99,NP,3\n" ROW "00001,Ali,A,0.00,SP,0\n"));
  CHECK(load());
  CHECK(manage((Request){.cmd = "delete", .id = "12345", .owner = "Eylul Kalfa"}) == NULL);
  CHECK(save(NULL) == SAVED);
  CHECK(equals(A, AH "00001,Ali,A,0.00,SP,0\n99999,Zed,D,99999.99,NP,3\n"));
  CHECK(access(A ".bak", F_OK) != 0);
  return true;
}
static bool empty_history(void) {
  CHECK(put(A, AH ROW) && put(T, "old session\n"));
  CHECK(load() && save(NULL) == SAVED);
  CHECK(equals(T, TH) && equals(A, AH ROW));
  return true;
}
static bool events(size_t number) {
  CHECK(put(A, AH ROW) && put(T, "old session\n"));
  CHECK(load());
  Event rows[5] = {0};
  char expected[2048] = TH;
  for (size_t i = 0; i < number; i++) {
    snprintf(rows[i].row, sizeof rows[i].row,
             "deposit,12345,,Eylul Kalfa,%zu.00,\n", i + 1);
    rows[i].next = i + 1 < number ? &rows[i + 1] : NULL;
    strcat(expected, rows[i].row);
  }
  CHECK(save(rows) == SAVED);
  CHECK(equals(T, expected));
  return true;
}
static bool many_events(void) { return events(5); }
static bool one_event(void) { return events(1); }
static bool two_events(void) { return events(2); }
static bool backup_busy(void) {
  CHECK(put(A, AH ROW) && put(T, "old\n") && put(A ".bak", "keep backup\n"));
  CHECK(load());
  accounts[12345].balance = 0;
  CHECK(save(NULL) == BACKUP_BUSY);
  CHECK(equals(A, AH ROW) && equals(T, "old\n") && equals(A ".bak", "keep backup\n"));
  CHECK(unlink(A ".bak") == 0);
  CHECK(symlink("missing", A ".bak") == 0);
  CHECK(save(NULL) == BACKUP_BUSY);
  CHECK(equals(A, AH ROW) && equals(T, "old\n"));
  return true;
}
static bool invalid_id_owner(void) {
  CHECK(unchanged_rejection(AH "00000,Eylul Kalfa,A,12.34,SP,7\n"));
  CHECK(unchanged_rejection(AH "1234,Eylul Kalfa,A,12.34,SP,7\n"));
  CHECK(unchanged_rejection(AH "12345, ,A,12.34,SP,7\n"));
  CHECK(unchanged_rejection(AH "12345,abcdefghijklmnopqrstu,A,12.34,SP,7\n"));
  CHECK(unchanged_rejection(AH "12345,\xFF,A,12.34,SP,7\n"));
  CHECK(unchanged_rejection(AH "12345,A\"B,A,12.34,SP,7\n"));
  CHECK(unchanged_rejection(AH "12345,Eylul\rKalfa,A,12.34,SP,7\n"));
  CHECK(unchanged_rejection(AH "12345,Eylul Kalfa,A,12.34,SP,7\r"));
  return true;
}
static bool rollback(void) {
  CHECK(put(A, AH ROW));
  CHECK(mkdir(T, 0700) == 0 && put(T "/sentinel", "keep\n"));
  CHECK(load());
  accounts[12345].balance = 0;
  CHECK(save(NULL) == SAVE_FAILED); /* Real rename failure: directory at T. */
  CHECK(equals(A, AH ROW) && equals(T "/sentinel", "keep\n"));
  CHECK(access(A ".bak", F_OK) != 0);
  return true;
}
static bool bad_event(void) {
  CHECK(put(A, AH ROW) && put(T, "old\n") && load());
  Event event = {.row = "not newline terminated"};
  CHECK(save(&event) == SAVE_FAILED);
  CHECK(equals(A, AH ROW) && equals(T, "old\n"));
  return true;
}
static bool reload_session(void) {
  CHECK(put(A, AH ROW) && load());
  CHECK(manage((Request){.cmd="delete", .id="12345", .owner="Eylul Kalfa"}) == NULL);
  CHECK(manage((Request){.cmd="create", .id="23456", .owner="Eylul Kalfa", .amount="0"}) == NULL);
  CHECK(accounts[23456].fresh);
  CHECK(save(NULL) == SAVED && load());
  CHECK(!accounts[23456].fresh && accounts[12345].status == 0);
  CHECK(manage((Request){.cmd="create", .id="12345", .owner="Eylul Kalfa", .amount="0"}) == NULL);
  return true;
}
static bool empty_accounts(void) {
  CHECK(put(A, AH) && load());
  CHECK(save(NULL) == SAVED);
  CHECK(equals(A, AH) && equals(T, TH));
  return true;
}
static bool embedded_nul(void) {
  const char contents[] = AH "12345,Eylul\0Kalfa,A,12.34,SP,7\n";
  FILE *f = fopen(A, "wb");
  CHECK(f != NULL);
  CHECK(fwrite(contents, 1, sizeof contents - 1, f) == sizeof contents - 1);
  CHECK(fclose(f) == 0);
  CHECK(!load() && save(NULL) == SAVE_FAILED);
  return true;
}

static bool cleanup(void) {
  DIR *dir = opendir("data");
  if (!dir)
    return false;
  bool ok = true;
  struct dirent *entry;
  while ((entry = readdir(dir))) {
    if (EQ(entry->d_name, ".") || EQ(entry->d_name, ".."))
      continue;
    char path[512];
    snprintf(path, sizeof path, "data/%s", entry->d_name);
    if (strstr(entry->d_name, ".tmp.")) {
      fprintf(stderr, "FAIL: leftover staging file %s\n", path);
      ok = false;
    }
    if (EQ(entry->d_name, "transactions.csv")) {
      /* Only the rollback fixture creates this known directory. */
      unlink(T "/sentinel");
      if (rmdir(T) == 0)
        continue;
    }
    if (unlink(path))
      ok = false;
  }
  if (closedir(dir) || rmdir("data"))
    ok = false;
  return ok;
}

int main(void) {
  struct { const char *id; bool (*run)(void); } tests[] = {
    {"EY-F01 valid UTF-8 load", valid_load},
    {"EY-F02 missing file", missing},
    {"EY-F03 exact header", header},
    {"EY-F04 six columns", columns},
    {"EY-F05 duplicate ID", duplicate},
    {"EY-F06 status", status},
    {"EY-F07 plan", plan},
    {"EY-F08 balance", balance},
    {"EY-F09 transaction count", count},
    {"EY-F10 sorted save", sorted_save},
    {"EY-F11 zero events", empty_history},
    {"EY-F12 five events", many_events},
    {"EY-F13 existing backup", backup_busy},
    {"EY-F14 one event", one_event},
    {"EY-F15 two events", two_events},
    {"EY-F16 invalid ID/owner/UTF-8", invalid_id_owner},
    {"EY-F17 real rename failure rollback", rollback},
    {"EY-F18 malformed event", bad_event},
    {"EY-F19 reload session state", reload_session},
    {"EY-F20 empty accounts", empty_accounts},
    {"EY-F21 embedded NUL", embedded_nul},
    {"EY-F22 valid CRLF UTF-8 load", valid_crlf},
    {"EY-F23 mixed LF/CRLF load", mixed_line_endings}
  };
  int failures = 0;
  for (size_t i = 0; i < sizeof tests / sizeof *tests; i++) {
    char scratch[] = "/tmp/eylul-file.XXXXXX";
    if (!mkdtemp(scratch) || chdir(scratch) || mkdir("data", 0700)) {
      perror("temporary fixture setup");
      return 1;
    }
    memset(accounts, 0, sizeof accounts);
    bool ok = tests[i].run();
    if (!cleanup())
      ok = false;
    if (chdir("/") || rmdir(scratch))
      ok = false;
    printf("%s %s\n", ok ? "PASS" : "FAIL", tests[i].id);
    failures += !ok;
  }
  printf("File tests: %d failed\n", failures);
  return failures ? 1 : 0;
}

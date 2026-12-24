#include "bank.h"
#include <locale.h>

#define CHECK(condition) do { \
  if (!(condition)) { \
    fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #condition); \
    return false; \
  } \
} while (0)

static Request request(const char *cmd, const char *id, const char *owner,
                       const char *amount) {
  return (Request){.cmd = cmd, .id = id, .owner = owner, .amount = amount};
}

static void reset(void) {
  memset(accounts, 0, sizeof accounts);
  accounts[12345] = (Account){.owner = "Eylul Kalfa", .status = 'A',
                             .balance = 12345, .count = 7};
}

static bool lookup_existing(void) {
  CHECK(lookup("12345") == &accounts[12345]);
  accounts[12345].status = 'D';
  CHECK(lookup("12345") == &accounts[12345]);
  return true;
}
static bool lookup_invalid(void) {
  const char *ids[] = {NULL, "", "1234", "123456", "12X45", "00000", "99999"};
  for (size_t i = 0; i < sizeof ids / sizeof *ids; i++)
    CHECK(lookup(ids[i]) == NULL);
  return true;
}
static bool create_unique(void) {
  CHECK(manage(request("create", "23456", "Eylul Kalfa", "25.10")) == NULL);
  Account *a = lookup("23456");
  CHECK(a && EQ(a->owner, "Eylul Kalfa") && a->status == 'A');
  CHECK(a->balance == 2510 && a->count == 1 && !a->np && a->fresh);
  return true;
}
static bool create_duplicate(void) {
  Account before = accounts[12345];
  CHECK(manage(request("create", "12345", "Eylul Kalfa", "10")) != NULL);
  CHECK(memcmp(&before, &accounts[12345], sizeof before) == 0);
  return true;
}
static bool create_zero(void) {
  CHECK(manage(request("create", "00001", "Eylul Kalfa", "0.00")) == NULL);
  CHECK(accounts[1].balance == 0 && accounts[1].count == 1);
  return true;
}
static bool create_max(void) {
  CHECK(manage(request("create", "99999", "Eylul Kalfa", "99999.99")) == NULL);
  CHECK(accounts[99999].balance == 9999999 && accounts[99999].count == 1);
  return true;
}
static bool create_over_max(void) {
  CHECK(manage(request("create", "99999", "Eylul Kalfa", "100000.00")) != NULL);
  CHECK(accounts[99999].status == 0);
  return true;
}
static bool disable_active(void) {
  CHECK(manage(request("disable", "12345", "Eylul Kalfa", NULL)) == NULL);
  CHECK(accounts[12345].status == 'D' && accounts[12345].count == 8);
  return true;
}
static bool delete_disabled(void) {
  accounts[12345].status = 'D';
  CHECK(manage(request("delete", "12345", "Eylul Kalfa", NULL)) == NULL);
  CHECK(accounts[12345].status == 'X' && accounts[12345].count == 8);
  CHECK(lookup("12345") == NULL);
  return true;
}
static bool delete_twice(void) {
  Request r = request("delete", "12345", "Eylul Kalfa", NULL);
  CHECK(manage(r) == NULL);
  CHECK(manage(r) != NULL);
  CHECK(accounts[12345].status == 'X' && accounts[12345].count == 8);
  return true;
}
static bool recreate_deleted(void) {
  CHECK(manage(request("delete", "12345", "Eylul Kalfa", NULL)) == NULL);
  CHECK(manage(request("create", "12345", "Eylul Kalfa", "0.00")) != NULL);
  CHECK(accounts[12345].status == 'X' && accounts[12345].count == 8);
  return true;
}
static bool changeplan(void) {
  CHECK(manage(request("changeplan", "12345", "Eylul Kalfa", NULL)) == NULL);
  CHECK(accounts[12345].np && accounts[12345].count == 8);
  return true;
}
static bool changeplan_twice(void) {
  Request r = request("changeplan", "12345", "Eylul Kalfa", NULL);
  CHECK(manage(r) == NULL);
  CHECK(manage(r) != NULL);
  CHECK(accounts[12345].np && accounts[12345].count == 8);
  return true;
}
static bool wrong_owner(void) {
  const char *names[] = {"eylul Kalfa", "Eylul", "Eylul Kalfa "};
  const char *commands[] = {"delete", "disable", "changeplan"};
  Account before = accounts[12345];
  for (size_t i = 0; i < 3; i++)
    for (size_t j = 0; j < 3; j++) {
      CHECK(manage(request(commands[i], "12345", names[j], NULL)) != NULL);
      CHECK(memcmp(&before, &accounts[12345], sizeof before) == 0);
    }
  return true;
}
static bool successful_counts(void) {
  CHECK(manage(request("changeplan", "12345", "Eylul Kalfa", NULL)) == NULL);
  CHECK(accounts[12345].count == 8);
  CHECK(manage(request("disable", "12345", "Eylul Kalfa", NULL)) == NULL);
  CHECK(accounts[12345].count == 9);
  CHECK(manage(request("delete", "12345", "Eylul Kalfa", NULL)) == NULL);
  CHECK(accounts[12345].count == 10);
  return true;
}
static bool overflow(void) {
  const char *commands[] = {"delete", "disable", "changeplan"};
  for (size_t i = 0; i < 3; i++) {
    reset();
    accounts[12345].count = INT_MAX;
    Account before = accounts[12345];
    CHECK(manage(request(commands[i], "12345", "Eylul Kalfa", NULL)) != NULL);
    CHECK(memcmp(&before, &accounts[12345], sizeof before) == 0);
  }
  accounts[12345].status = 'D';
  CHECK(manage(request("delete", "12345", "Eylul Kalfa", NULL)) != NULL);
  CHECK(accounts[12345].status == 'D' && accounts[12345].count == INT_MAX);
  return true;
}
static bool fresh_lifecycle(void) {
  CHECK(manage(request("create", "23456", "Eylul Kalfa", "1")) == NULL);
  const char *commands[] = {"delete", "disable", "changeplan"};
  for (size_t i = 0; i < 3; i++)
    CHECK(manage(request(commands[i], "23456", "Eylul Kalfa", NULL)) != NULL);
  CHECK(accounts[23456].fresh && accounts[23456].status == 'A');
  CHECK(accounts[23456].count == 1);
  return true;
}
static bool disabled_rejections(void) {
  accounts[12345].status = 'D';
  CHECK(manage(request("disable", "12345", "Eylul Kalfa", NULL)) != NULL);
  CHECK(manage(request("changeplan", "12345", "Eylul Kalfa", NULL)) != NULL);
  CHECK(accounts[12345].status == 'D' && accounts[12345].count == 7);
  return true;
}
static bool malformed(void) {
  const char *amounts[] = {NULL, "-0.01", "abc", "1.001", ""};
  for (size_t i = 0; i < sizeof amounts / sizeof *amounts; i++)
    CHECK(manage(request("create", "23456", "Eylul Kalfa", amounts[i])) != NULL);
  CHECK(manage(request("create", "00000", "Eylul Kalfa", "0")) != NULL);
  CHECK(manage(request("create", "23456", "A,B", "0")) != NULL);
  CHECK(manage(request("create", "23456", "", "0")) != NULL);
  CHECK(manage(request(NULL, "12345", "Eylul Kalfa", NULL)) != NULL);
  CHECK(manage(request("delete", NULL, "Eylul Kalfa", NULL)) != NULL);
  CHECK(manage(request("delete", "12345", NULL, NULL)) != NULL);
  CHECK(manage(request("unknown", "12345", "Eylul Kalfa", NULL)) != NULL);
  CHECK(manage(request("delete", "23456", "Eylul Kalfa", NULL)) != NULL);
  CHECK(accounts[23456].status == 0 && accounts[12345].count == 7);
  return true;
}
static bool near_overflow(void) {
  accounts[12345].count = INT_MAX - 1;
  CHECK(manage(request("disable", "12345", "Eylul Kalfa", NULL)) == NULL);
  CHECK(accounts[12345].count == INT_MAX);
  CHECK(manage(request("delete", "12345", "Eylul Kalfa", NULL)) != NULL);
  return true;
}

int main(void) {
  if (!setlocale(LC_CTYPE, "C.UTF-8") && !setlocale(LC_CTYPE, "en_US.UTF-8")) {
    fputs("FAIL: UTF-8 locale unavailable\n", stderr);
    return 1;
  }
  struct { const char *id; bool (*run)(void); } tests[] = {
    {"EY-A01 lookup existing", lookup_existing},
    {"EY-A02 lookup invalid/missing", lookup_invalid},
    {"EY-A03 create unique", create_unique},
    {"EY-A04 reject duplicate", create_duplicate},
    {"EY-A05 zero balance", create_zero},
    {"EY-A06 maximum balance", create_max},
    {"EY-A07 over maximum", create_over_max},
    {"EY-A08 disable active", disable_active},
    {"EY-A09 delete disabled", delete_disabled},
    {"EY-A10 delete active then reject repeat", delete_twice},
    {"EY-A11 reserve deleted ID", recreate_deleted},
    {"EY-A12 SP to NP", changeplan},
    {"EY-A13 reject second changeplan", changeplan_twice},
    {"EY-A14 exact owner", wrong_owner},
    {"EY-A15 successful counts", successful_counts},
    {"EY-A16 INT_MAX overflow", overflow},
    {"EY-A17 fresh lifecycle", fresh_lifecycle},
    {"EY-A18 disabled restrictions", disabled_rejections},
    {"EY-A19 malformed requests", malformed},
    {"EY-A20 INT_MAX minus one", near_overflow}
  };
  int failures = 0;
  for (size_t i = 0; i < sizeof tests / sizeof *tests; i++) {
    reset();
    bool ok = tests[i].run();
    printf("%s %s\n", ok ? "PASS" : "FAIL", tests[i].id);
    failures += !ok;
  }
  printf("Account tests: %d failed\n", failures);
  return failures ? 1 : 0;
}

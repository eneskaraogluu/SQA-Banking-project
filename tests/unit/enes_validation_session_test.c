#include "bank.h"

#include <assert.h>
#include <locale.h>
#include <stdio.h>

/* The session module reads the shared account index. The account
 * implementation is owned by another branch, so this unit test supplies the
 * shared storage directly. */
Account accounts[100000];

static void test_account_ids(void) {
  assert(id_ok("00001"));
  assert(id_ok("99999"));
  assert(!id_ok("00000"));
  assert(!id_ok("1234"));
  assert(!id_ok("123456"));
  assert(!id_ok("12X45"));
}

static void test_owner_names(void) {
  assert(name_ok("A"));
  assert(name_ok("Ahmet Kara"));
  assert(!name_ok(""));
  assert(!name_ok("   "));
  assert(!name_ok("A,B"));
  assert(!name_ok("A\"B"));
  assert(!name_ok("A\nB"));
}

static void test_money_parser(void) {
  assert(parse("1") == 100);
  assert(parse("1.1") == 110);
  assert(parse("1.01") == 101);
  assert(parse("999999999") > MAX_BAL);
  assert(parse("") < 0);
  assert(parse("1.") < 0);
  assert(parse("2.000") < 0);
  assert(parse("abc") < 0);
}

static void test_session_limits(void) {
  assert(allowed(0, 1, 49999));
  assert(!allowed(0, 1, 50000));
  assert(allowed(1, 0, 100000));
  assert(!allowed(1, 0, 100001));
  assert(allowed(2, 0, 200000));
  assert(!allowed(4, 0, 200001));
}

static void test_standard_login(void) {
  Session session = {.admin = true, .totals = {1, 2, 3, 4, 5}};
  accounts[1] = (Account){.status = 'A'};
  strcpy(accounts[1].owner, "Ahmet");

  assert(login(&session, "Ahmet"));
  assert(!session.admin);
  assert(EQ(session.owner, "Ahmet"));
  for (int i = 0; i < 5; i++)
    assert(session.totals[i] == 0);

  accounts[1].status = 'D';
  assert(!login(&session, "Ahmet"));
}

int main(void) {
  if (!setlocale(LC_CTYPE, "C.UTF-8"))
    assert(setlocale(LC_CTYPE, "en_US.UTF-8"));

  test_account_ids();
  test_owner_names();
  test_money_parser();
  test_session_limits();
  test_standard_login();

  puts("Enes validation/session tests passed.");
  return 0;
}

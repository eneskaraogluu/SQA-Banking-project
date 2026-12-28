#include "bank.h"
#include <assert.h>
#include <locale.h>

static const Request transfer = {"transfer", "00001", NULL, "00002", NULL, "1"};

static void reject(Session *s, Request r, const char *reason) {
  Account first, second;
  Session before;
  Event event = {.row = "unchanged"}, original;
  memcpy(&first, &accounts[1], sizeof first);
  memcpy(&second, &accounts[2], sizeof second);
  memcpy(&before, s, sizeof before);
  memcpy(&original, &event, sizeof original);
  const char *error = perform(s, r, &event);
  assert(error && EQ(error, reason));
  assert(!memcmp(&first, &accounts[1], sizeof first));
  assert(!memcmp(&second, &accounts[2], sizeof second));
  assert(!memcmp(&before, s, sizeof before));
  assert(!memcmp(&original, &event, sizeof original));
}

int main(void) {
  assert(setlocale(LC_CTYPE, "C.UTF-8") || setlocale(LC_CTYPE, "en_US.UTF-8"));
  accounts[1] = (Account){.owner="Ahmet", .status='A', .balance=150000};
  accounts[2] = (Account){.owner="Mehmet", .status='A', .balance=30000};
  Session s;
  Event event;
  assert(login(&s, "Ahmet"));
  assert(!perform(&s, transfer, &event));
  assert(accounts[1].balance == 149895 && accounts[2].balance == 30100);
  assert(accounts[1].count == 1 && accounts[2].count == 1 && s.totals[1] == 100);
  assert(EQ(event.row, "transfer,00001,00002,,1.00,\n"));
  puts("PASS IR-I01 transfer and exact event");

  Request r = transfer;
  r.id = "12X45";
  reject(&s, r, "Malformed account ID");
  r.id = "99999";
  reject(&s, r, "Rule source account unavailable");
  r = transfer;
  r.target = "99999";
  reject(&s, r, "Rule target");
  puts("PASS IR-I02 malformed and missing accounts");

  r.target = "00001";
  reject(&s, r, "Rule target");
  accounts[2].status = 'D';
  reject(&s, transfer, "Rule target");
  accounts[2].status = 'A';
  accounts[2].fresh = true;
  reject(&s, transfer, "Rule target");
  accounts[2].fresh = false;
  accounts[1].fresh = true;
  reject(&s, transfer, "Rule source or owner");
  accounts[1].fresh = false;
  accounts[1].status = 'D';
  reject(&s, transfer, "Rule source or owner");
  accounts[1].status = 'A';
  puts("PASS IR-I03 active, fresh and distinct accounts");

  accounts[2].balance = MAX_BAL;
  reject(&s, transfer, "Rule balance");
  accounts[2].balance = 30100;
  accounts[1].count = INT_MAX;
  reject(&s, transfer, "Rule counter overflow");
  accounts[1].count = 1;
  accounts[2].count = INT_MAX;
  reject(&s, transfer, "Rule counter overflow");
  accounts[2].count = 1;
  puts("PASS IR-I04 balance and counter overflow atomicity");

  strcpy(accounts[2].owner, "Ahmet");
  s.totals[1] = 99900;
  r = transfer;
  r.id = "00002";
  r.target = "00001";
  assert(!perform(&s, r, &event));
  assert(s.totals[1] == 100000);
  reject(&s, transfer, "Rule limit");
  puts("PASS IR-I05 aggregate limit across same-owner accounts");

  s = (Session){.admin=true};
  r = transfer;
  r.owner = "Wrong";
  reject(&s, r, "Rule source or owner");
  r.owner = "Ahmet";
  r.amount = "1001";
  accounts[1].np = true;
  int old = accounts[1].balance;
  assert(!perform(&s, r, &event));
  assert(old - accounts[1].balance == 100110 && s.totals[1] == 0);
  puts("PASS IR-I06 admin quota exemption and NP fee");

  assert(login(&s, "Ahmet"));
  accounts[1].balance = 700000;
  r = (Request){"paybill","00001",NULL,NULL,"EC","2000"};
  for (int i = 0; i < 3; ++i) {
    const char *codes[] = {"EC", "CQ", "FI"};
    r.company = codes[i];
    assert(!perform(&s, r, &event));
    assert(s.totals[i + 2] == 200000);
    reject(&s, r, "Rule limit");
  }
  r.company = "XX";
  reject(&s, r, "Malformed company");
  puts("PASS IR-I07 independent company quotas");

  const char *admin_cmds[] = {"create", "delete", "disable", "changeplan"};
  for (int i = 0; i < 4; ++i) {
    Request ar = {admin_cmds[i], "00001", "Ahmet", NULL, NULL, "10.00"};
    reject(&s, ar, "Rule admin only");
  }
  Request bad_cmd = {"unknown", "00001", "Ahmet", NULL, NULL, "1.00"};
  reject(&s, bad_cmd, "Malformed command");
  puts("PASS IR-I08 standard mode rejected on all four admin commands");
  return 0;
}

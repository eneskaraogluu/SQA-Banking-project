#include "bank.h"

Account accounts[100000];

Account *lookup(const char *id) {
  if (!id || !id_ok(id))
    return NULL;
  Account *a = &accounts[atoi(id)];
  return (a->status == 'A' || a->status == 'D') ? a : NULL;
}

const char *manage(Request r) {
  if (!r.cmd || !r.id || !r.owner || !id_ok(r.id) || !name_ok(r.owner))
    return "Malformed account or name";
  Account *a = &accounts[atoi(r.id)];
  if (EQ(r.cmd, "create")) {
    int balance = r.amount ? parse(r.amount) : -1;
    if (balance < 0)
      return "Malformed amount";
    if (balance > MAX_BAL)
      return "Rule balance";
    if (a->status != '\0')
      return "Rule reserved number";
    *a = (Account){.status = 'A', .balance = balance, .count = 1,
                   .np = false, .fresh = true};
    strcpy(a->owner, r.owner);
    return NULL;
  }
  if (!EQ(r.cmd, "delete") && !EQ(r.cmd, "disable") && !EQ(r.cmd, "changeplan"))
    return "Malformed command";
  if ((a->status != 'A' && a->status != 'D') || a->fresh ||
      !EQ(a->owner, r.owner))
    return "Rule unavailable or owner";
  if (!EQ(r.cmd, "delete") && a->status != 'A')
    return "Rule unavailable";
  if (EQ(r.cmd, "changeplan") && a->np)
    return "Rule already NP";
  if (a->count == INT_MAX)
    return "Rule counter overflow";
  if (EQ(r.cmd, "delete"))
    a->status = 'X'; /* Tombstone reserves this ID until the next load. */
  else if (EQ(r.cmd, "disable"))
    a->status = 'D';
  else
    a->np = true;
  a->count++;
  return NULL;
}

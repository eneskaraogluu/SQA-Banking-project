#include "bank.h"
bool login(Session *s, const char *owner) {
  for (int i = 1; i <= 99999; i++) {
    if (accounts[i].status == 'A' && EQ(accounts[i].owner, owner)) {
      *s = (Session){0};
      strcpy(s->owner, owner);
      return true;
    }
  }
  return false;
}
bool allowed(int slot, int used, int value) {
  int limit = 200000;
  if (slot == 0)
    limit = 50000;
  else if (slot == 1)
    limit = 100000;
  return used + value <= limit;
}

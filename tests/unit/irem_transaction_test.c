#include "bank.h"
#include <assert.h>

int main(void) {
  Account a = {0};
  assert(fee(&a) == 5);
  puts("PASS IR-U01 SP fee");
  a.np = true;
  assert(fee(&a) == 10);
  puts("PASS IR-U02 NP fee");
  assert(resulting(105, 101, 5, false) == -1);
  assert(resulting(105, 100, 5, false) == 0);
  assert(resulting(105, 99, 5, false) == 1);
  puts("PASS IR-U03 debit lower boundary");
  assert(resulting(0, 4, 5, true) == -1);
  assert(resulting(0, 5, 5, true) == 0);
  assert(resulting(0, 6, 5, true) == 1);
  puts("PASS IR-U04 deposit lower boundary");
  assert(resulting(MAX_BAL, 4, 5, true) == MAX_BAL - 1);
  assert(resulting(MAX_BAL, 5, 5, true) == MAX_BAL);
  assert(resulting(MAX_BAL, 6, 5, true) == -1);
  assert(resulting(MAX_BAL, INT_MAX, 5, true) == -1);
  puts("PASS IR-U05 upper boundary and wide intermediate");
  return 0;
}

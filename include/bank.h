#pragma once
#include <limits.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define MAX_BAL 9999999
#define EQ(a, b) (strcmp(a, b) == 0)
typedef struct {
  char owner[81], status;
  int balance, count;
  bool np, fresh;
} Account;
extern Account accounts[100000];
typedef struct {
  bool admin;
  char owner[81];
  int totals[5];
} Session;
typedef struct {
  const char *cmd, *id, *owner, *target, *company, *amount;
} Request;
typedef struct Event {
  char row[200];
  struct Event *next;
} Event;
#include "account.h"
#include "file_handler.h"
#include "session.h"
#include "transaction.h"
#include "validation.h"

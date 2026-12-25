#include "bank.h"
#include <locale.h>
#include <sys/types.h>

typedef enum { FIELD_OK, FIELD_EOF, FIELD_ERROR } ReadResult;

typedef struct {
  char *line;
  size_t capacity;
  ReadResult result;
} Input;

static const char *read_field(Input *input, const char *label) {
  if (input->result != FIELD_OK)
    return "";
  printf("%s> ", label);
  fflush(stdout);
  ssize_t n = getline(&input->line, &input->capacity, stdin);
  if (n < 0) {
    input->result = feof(stdin) ? FIELD_EOF : FIELD_ERROR;
    return "";
  }
  if (memchr(input->line, '\0', (size_t)n))
    return ",invalid";
  if (n && input->line[n - 1] == '\n') {
    input->line[--n] = '\0';
    if (n && input->line[n - 1] == '\r')
      input->line[--n] = '\0';
  }
  return input->line;
}

static void copy_field(Input *input, const char *label, char *dest, size_t size) {
  const char *value = read_field(input, label);
  size_t length = strlen(value);
  if (length >= size)
    strcpy(dest, ",invalid");
  else
    memcpy(dest, value, length + 1);
}

static int report_save(Event *events) {
  switch (save(events)) {
  case SAVED:
    puts("OK logout");
    return 0;
  case BACKUP_RETAINED:
    puts("OK logout (backup retained)");
    return 0;
  case BACKUP_BUSY:
    puts("File error backup unavailable; check data/accounts.csv.bak");
    break;
  case RESTORE_FAILED:
    puts("File error restore failed; original retained in data/accounts.csv.bak");
    break;
  case SAVE_FAILED:
    puts("File error save");
    break;
  }
  return 1;
}

int main(void) {
  if (!setlocale(LC_CTYPE, "C.UTF-8") && !setlocale(LC_CTYPE, "en_US.UTF-8")) {
    puts("Environment error: UTF-8 locale unavailable");
    return 1;
  }
  Input input = {0};
  Session session = {0};
  Event *head = NULL, **tail = &head;
  bool active = false;
  int status = 1;
  for (;;) {
    char cmd[32], id[16], owner[81] = "", target[16] = "", company[16] = "";
    copy_field(&input, "Command", cmd, sizeof cmd);
    if (input.result != FIELD_OK)
      break;
    if (EQ(cmd, "login")) {
      if (active) {
        puts("Rule already logged in");
        continue;
      }
      char mode[16];
      copy_field(&input, "Mode", mode, sizeof mode);
      if (EQ(mode, "standard"))
        copy_field(&input, "Owner", owner, sizeof owner);
      if (input.result != FIELD_OK)
        break;
      if (!EQ(mode, "standard") && !EQ(mode, "admin")) {
        puts("Malformed mode");
        continue;
      }
      if (EQ(mode, "standard") && !name_ok(owner)) {
        puts("Malformed owner");
        continue;
      }
      if (!load()) {
        puts("File error accounts");
        break;
      }
      if (EQ(mode, "admin")) {
        session = (Session){.admin = true};
        active = true;
      } else {
        active = login(&session, owner);
      }
      puts(active ? "OK login" : "Rule no active account");
      continue;
    }
    if (!active) {
      puts("Rule login required");
      continue;
    }
    if (EQ(cmd, "logout")) {
      status = report_save(head);
      session = (Session){0};
      break;
    }

    bool create = EQ(cmd, "create"), transfer = EQ(cmd, "transfer");
    bool bill = EQ(cmd, "paybill");
    bool admin = create || EQ(cmd, "delete") || EQ(cmd, "disable") ||
                 EQ(cmd, "changeplan");
    if (admin && !session.admin) {
      puts("Rule admin only");
      continue;
    }
    if (!admin && !transfer && !bill && !EQ(cmd, "deposit") &&
        !EQ(cmd, "withdrawal")) {
      puts("Malformed command");
      continue;
    }
    copy_field(&input, "Account", id, sizeof id);
    if (session.admin)
      copy_field(&input, "Owner", owner, sizeof owner);
    if (transfer)
      copy_field(&input, "Target", target, sizeof target);
    if (bill)
      copy_field(&input, "Company", company, sizeof company);
    const char *amount = !admin || create ? read_field(&input, "Amount") : "";
    if (input.result != FIELD_OK)
      break;

    Event *event = malloc(sizeof *event);
    if (!event) {
      puts("Insufficient memory - session discarded");
      break;
    }
    const char *error = perform(&session, (Request){cmd, id, owner, target, company,
                                                    amount}, event);
    if (error) {
      puts(error);
      free(event);
    } else {
      *tail = event;
      tail = &event->next;
      printf("OK %s\n", cmd);
    }
  }
  if (input.result == FIELD_EOF) {
    puts("Incomplete session");
    status = 2;
  } else if (input.result == FIELD_ERROR) {
    puts("Input error or insufficient memory");
  }
  free(input.line);
  while (head) {
    Event *next = head->next;
    free(head);
    head = next;
  }
  return status;
}

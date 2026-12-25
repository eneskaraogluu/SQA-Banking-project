#include "bank.h"

int fee(const Account *a) { return a->np ? 10 : 5; }

int resulting(int balance, int amount, int cost, bool deposit) {
  int64_t next = (int64_t)balance - cost;
  if (deposit)
    next += amount;
  else
    next -= amount;
  if (next < 0 || next > MAX_BAL)
    return -1;
  return (int)next;
}

static bool management(const char *cmd) {
  return EQ(cmd, "create") || EQ(cmd, "delete") || EQ(cmd, "disable") ||
         EQ(cmd, "changeplan");
}

static int bill_slot(const char *company) {
  if (!company)
    return -1;
  if (EQ(company, "EC"))
    return 2;
  if (EQ(company, "CQ"))
    return 3;
  if (EQ(company, "FI"))
    return 4;
  return -1;
}

/* Construct a candidate event without touching the caller's event. */
static bool format_event(Event *event, Request r, bool create, bool transfer,
                         bool bill, bool has_amount, int amount) {
  char decimal[32] = "";
  if (has_amount)
    snprintf(decimal, sizeof decimal, "%d.%02d", amount / 100, amount % 100);
  int length = snprintf(event->row, sizeof event->row, "%s,%s,%s,%s,%s,%s\n",
                        r.cmd, r.id, transfer ? r.target : "",
                        create ? r.owner : "", decimal, bill ? r.company : "");
  return length >= 0 && (size_t)length < sizeof event->row;
}

const char *perform(Session *s, Request r, Event *e) {
  if (!s || !e || !r.cmd)
    return "Malformed request";

  bool admin_command = management(r.cmd);
  bool create = EQ(r.cmd, "create"), deposit = EQ(r.cmd, "deposit");
  bool transfer = EQ(r.cmd, "transfer"), bill = EQ(r.cmd, "paybill");
  if (!admin_command && !deposit && !transfer && !bill && !EQ(r.cmd, "withdrawal"))
    return "Malformed command";
  if (admin_command && !s->admin)
    return "Rule admin only";

  if (!r.id || !id_ok(r.id) || (transfer && (!r.target || !id_ok(r.target))))
    return "Malformed account ID";
  const char *owner = s->admin ? r.owner : s->owner;
  if (!owner || !name_ok(owner))
    return "Malformed owner";
  r.owner = owner;

  int slot = transfer ? 1 : 0;
  if (bill) {
    slot = bill_slot(r.company);
    if (slot < 0)
      return "Malformed company";
  }
  bool has_amount = !admin_command || create;
  int amount = has_amount && r.amount ? parse(r.amount) : -1;
  if (has_amount && amount < 0)
    return "Malformed amount";
  if (!admin_command && amount == 0)
    return "Rule positive amount";

  Event candidate = {0};
  if (!format_event(&candidate, r, create, transfer, bill, has_amount, amount))
    return "Event encoding error";
  if (admin_command) {
    const char *error = manage(r);
    if (error)
      return error;
    *e = candidate;
    return NULL;
  }

  Account *source = lookup(r.id);
  if (!source)
    return "Rule source account unavailable";
  if (source->status != 'A' || source->fresh || !EQ(source->owner, owner))
    return "Rule source or owner";
  Account *target = transfer ? lookup(r.target) : NULL;
  if (transfer && (!target || target == source || target->status != 'A' ||
                   target->fresh))
    return "Rule target";

  bool limited = !s->admin && !deposit;
  if (limited && (s->totals[slot] < 0 ||
                  amount > INT_MAX - s->totals[slot] ||
                  !allowed(slot, s->totals[slot], amount)))
    return "Rule limit";
  int next = resulting(source->balance, amount, fee(source), deposit);
  if (next < 0 || (target && (int64_t)target->balance + amount > MAX_BAL))
    return "Rule balance";
  if (source->count == INT_MAX || (target && target->count == INT_MAX))
    return "Rule counter overflow";

  source->balance = next;
  source->count++;
  if (target) {
    target->balance += amount;
    target->count++;
  }
  if (limited)
    s->totals[slot] += amount;
  *e = candidate;
  return NULL;
}

"""Run CLI cases against independent expected messages and file contents."""
import argparse
import atexit
import csv
from pathlib import Path
import random
import subprocess
import tempfile

cli = argparse.ArgumentParser()
cli.add_argument("bank", type=Path)
cli.add_argument("evidence", type=Path)
cli.add_argument("--pdf-only", action="store_true")
cli.add_argument("--withdrawal-cap", type=int, default=500)
cli.add_argument("--case", default=None)
args = cli.parse_args()

if args.case and args.pdf_only:
    cli.error("--case cannot be used with --pdf-only")

if args.case in ("IR-S10A", "IR-S10B", "IR-S19A", "IR-S19B"):
    cli.error("This case requires a paired session")
bank = args.bank.resolve()
out = args.evidence.resolve()
fixture = Path(__file__).resolve().parents[1] / "fixtures" / "pdf"
accounts = (fixture / "accounts.csv").read_bytes()
history = b"command,account_id,target_id,owner,amount,company\n"
previous = history + b"deposit,00002,,,10.00,\n"


results = {}


@atexit.register
def record_cases():
    out.mkdir(parents=True, exist_ok=True)
    with (out / "case-results.csv").open("w", newline="") as stream:
        writer = csv.writer(stream)
        writer.writerow(["test_id", "verdict"])
        writer.writerows(results.items())


def check(test, script, console, end, events, status=0, start=accounts,
          old=previous, extras=None, disk=None):

    if args.case and args.case != test:
        return

    folder = out / test
    folder.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory() as tmp:
        data = Path(tmp) / "data" if disk is None else disk / "data"
        data.mkdir(exist_ok=True)
        if start is not None and disk is None:
            (data / "accounts.csv").write_bytes(start)
        if old is not None and disk is None:
            (data / "transactions.csv").write_bytes(old)
        for name, content in (extras or {}).items():
            (data / name).write_bytes(content)
        actual_before = {n: (data/n).read_bytes() if (data/n).exists() else None
                         for n in ("accounts.csv", "transactions.csv")}
        assert actual_before == {"accounts.csv": start, "transactions.csv": old}, test
        run = subprocess.run([bank], input=script.encode(), cwd=data.parent, timeout=10,
                             capture_output=True)
        for name, content in {
            "input.txt": script.encode(), "before-accounts.csv": start,
            "before-transactions.csv": old, "expected-stdout.txt": console.encode(),
            "actual-stdout.txt": run.stdout, "expected-stderr.txt": b"",
            "actual-stderr.txt": run.stderr, "expected-exit.txt": str(status).encode(),
            "actual-exit.txt": str(run.returncode).encode(),
        }.items():
            if content is not None:
                (folder / name).write_bytes(content)
        results[test] = "Fail"
        for name, expected in [("accounts.csv", end), ("transactions.csv", events)]:
            path = data / name
            actual = path.read_bytes() if path.is_file() else None
            for label, content in [("expected", expected), ("actual", actual)]:
                (folder / (label + "-" + name)).write_bytes(
                    content if content is not None else b"<missing>\n")
            assert actual == expected, (test, name, actual, expected)
        expected_names = {name for name, value in
                          [("accounts.csv", end), ("transactions.csv", events)]
                          if value is not None} | set(extras or {})
        assert {p.name for p in data.iterdir()} == expected_names, test
        for name, content in (extras or {}).items():
            assert (data / name).read_bytes() == content, (test, name)
        assert run.returncode == status and not run.stderr, (test, run)
        assert run.stdout == console.encode(), (test, run.stdout)
    results[test] = "Pass"
    print("PASS", test, flush=True)


standard = "login\nstandard\nAhmet\n"
std_out = "Command> Mode> Owner> OK login\n"
admin = "login\nadmin\n"
admin_out = "Command> Mode> OK login\n"
logout = "Command> OK logout\n"

if args.withdrawal_cap == 500:
    check("IR-A01", (fixture / "input.txt").read_text(),
          (fixture / "expected-console.txt").read_text(),
          (fixture / "expected-accounts.csv").read_bytes(),
          (fixture / "expected-transactions.csv").read_bytes())

if args.pdf_only:
    raise SystemExit(0)

check("IR-S01", "logout\nlogin\nstandard\nAyse\n" + standard +
      "login\nunknown\ncreate\nlogout\n",
      "Command> Rule login required\nCommand> Mode> Owner> Rule no active account\n"
      + std_out + "Command> Rule already logged in\nCommand> Malformed command\n"
      "Command> Rule admin only\n" + logout, accounts, history)

check("IR-S02", standard + "deposit\n12X45\n1\ndeposit\n99999\n1\n"
      "deposit\n00002\n1\ndeposit\n00001\n0\nlogout\n", std_out +
      "".join("Command> Account> Amount> " + message + "\n" for message in
              ["Malformed account ID", "Rule source account unavailable",
               "Rule source or owner", "Rule positive amount"]) + logout,
      accounts, history)

check("IR-S03", standard + "deposit\n00001\n1\ntransfer\n00001\n",
      std_out + "Command> Account> Amount> OK deposit\n"
      "Command> Account> Target> Incomplete session\n", accounts, previous, 2)

for label, start in [("IR-S04", None), ("IR-S05", b"bad header\n")]:
    check(label, admin, "Command> Mode> File error accounts\n", start, previous,
          1, start=start)

check("IR-S06", admin + "create\n00004\nNew Owner\n2\n"
      "deposit\n00004\nNew Owner\n1\nchangeplan\n00001\nAhmet\n"
      "disable\n00002\nMehmet\ndelete\n00002\nMehmet\n"
      "delete\n00002\nMehmet\nlogout\n",
      admin_out + "Command> Account> Owner> Amount> OK create\n"
      "Command> Account> Owner> Amount> Rule source or owner\n"
      "Command> Account> Owner> OK changeplan\nCommand> Account> Owner> OK disable\n"
      "Command> Account> Owner> OK delete\nCommand> Account> Owner> Rule unavailable or owner\n"
      + logout, accounts.replace(b"1500.00,SP,0", b"1500.00,NP,1")
      .replace(b"00002,Mehmet,A,300.00,NP,0\n", b"") + b"00004,New Owner,A,2.00,SP,1\n",
      history + b"create,00004,,New Owner,2.00,\nchangeplan,00001,,,,\n"
      b"disable,00002,,,,\ndelete,00002,,,,\n")

check("IR-S07", standard + "deposit\n00001\n" + "0" * 4096 + "1\nlogout\n",
      std_out + "Command> Account> Amount> OK deposit\n" + logout,
      accounts.replace(b"1500.00,SP,0", b"1500.95,SP,1"),
      history + b"deposit,00001,,,1.00,\n", old=None)

cap = args.withdrawal_cap
check("IR-R01", standard + f"withdrawal\n00001\n{cap}.00\nwithdrawal\n00001\n0.01\nlogout\n",
      std_out + "Command> Account> Amount> OK withdrawal\n"
      "Command> Account> Amount> Rule limit\n" + logout,
      accounts.replace(b"1500.00,SP,0", f"{1499-cap}.95,SP,1".encode()),
      history + f"withdrawal,00001,,,{cap}.00,\n".encode())

check("IR-S08", admin + "logout\n",
      admin_out + "Command> File error backup unavailable; check data/accounts.csv.bak\n",
      accounts, previous, 1, extras={"accounts.csv.bak": b"original backup\n"})

# Independent deposit-only model with deterministic valid and invalid partitions.
rng = random.Random(260121)
balance, count = 150000, 0
script, console = standard, std_out
events = history
for i in range(120):
    cents = rng.choice([0, 1, 5, 6, 9999999, rng.randint(1, 25000)])
    amount = f"{cents // 100}.{cents % 100:02d}"
    if i % 7 == 0:
        amount += "x"
        message = "Malformed amount"
    elif not cents:
        message = "Rule positive amount"
    elif not 0 <= balance + cents - 5 <= 9999999:
        message = "Rule balance"
    else:
        balance += cents - 5
        count += 1
        message = "OK deposit"
        events += f"deposit,00001,,,{amount},\n".encode()
    script += f"deposit\n00001\n{amount}\n"
    console += f"Command> Account> Amount> {message}\n"
check("IR-G01", script + "logout\n", console + logout,
      accounts.replace(b"1500.00,SP,0",
                       f"{balance // 100}.{balance % 100:02d},SP,{count}".encode()),
      events)
if args.case is None or args.case == "IR-G01":
    print(f"IR-G01 seed=260121 requests=120 accepted={count} rejected={120-count}")

def row(balance, plan="SP", count=0):
    return accounts.replace(b"1500.00,SP,0", f"{balance},{plan},{count}".encode())


def flow(command, fields, message):
    labels = ["Command", *[field[0] for field in fields]]
    return (command + "\n" + "".join(field[1] + "\n" for field in fields),
            "".join(label + "> " for label in labels) + message + "\n")


def session(test, requests, end, records=b"", start=accounts, as_admin=False):
    pairs = [flow(*req) for req in requests]
    check(test, (admin if as_admin else standard) + "".join(x[0] for x in pairs) + "logout\n",
          (admin_out if as_admin else std_out) + "".join(x[1] for x in pairs) + logout,
          end, history + records, start=start)


def money(cmd, amount, message=None, *, account="00001", owner=None, extra=None):
    fields = [("Account", account)]
    if owner is not None:
        fields.append(("Owner", owner))
    if extra is not None:
        fields.append(extra)
    fields.append(("Amount", amount))
    return cmd, fields, message or "OK " + cmd


session("IR-S09", [money("deposit", "1.10"), money("withdrawal", "1.00")],
        row("0.00", count=2), b"deposit,00001,,,1.10,\nwithdrawal,00001,,,1.00,\n",
        start=row("0.00"))

# Two processes use the same directory and the second observes the first save.
with tempfile.TemporaryDirectory() as temp:
    folder = Path(temp)
    data = folder / "data"
    data.mkdir()
    (data / "accounts.csv").write_bytes(accounts)
    (data / "transactions.csv").write_bytes(previous)
    event = history + f"withdrawal,00001,,,{cap}.00,\n".encode()
    first = row(f"{1499-cap}.95", count=1)
    second = row(f"{1499-2*cap}.90", count=2)
    check("IR-S10A", standard + f"withdrawal\n00001\n{cap}.00\nwithdrawal\n00001\n0.01\nlogout\n",
          std_out + "Command> Account> Amount> OK withdrawal\n" +
          "Command> Account> Amount> Rule limit\n" + logout, first, event, disk=folder)
    check("IR-S10B", standard + f"withdrawal\n00001\n{cap}.00\nlogout\n",
          std_out + "Command> Account> Amount> OK withdrawal\n" + logout,
          second, event, start=first, old=event, disk=folder)

ec, cq = ("Company", "EC"), ("Company", "CQ")
session("EN-S01", [money("withdrawal", f"{cap}.01", owner="Ahmet"),
                   money("paybill", "2000.01", owner="Ahmet", extra=ec)],
        row(f"{3999-cap}.88", count=2),
        f"withdrawal,00001,,,{cap}.01,\npaybill,00001,,,2000.01,EC\n".encode(),
        start=row("6000.00"), as_admin=True)

session("IR-S11", [money("paybill", "1999.99", extra=ec),
                   money("paybill", "0.02", "Rule limit", extra=ec),
                   money("paybill", "0.01", extra=ec),
                   money("paybill", "2000.00", extra=cq)],
        row("1999.85", count=3),
        b"paybill,00001,,,1999.99,EC\npaybill,00001,,,0.01,EC\npaybill,00001,,,2000.00,CQ\n",
        start=row("6000.00"))

session("IR-S12", [money("withdrawal", "1", owner="Ahmet"),
                   ("changeplan", [("Account", "00001"), ("Owner", "Ahmet")], "OK changeplan"),
                   money("withdrawal", "1", owner="Ahmet")],
        row("97.85", "NP", 3),
        b"withdrawal,00001,,,1.00,\nchangeplan,00001,,,,\nwithdrawal,00001,,,1.00,\n",
        start=row("100.00"), as_admin=True)

blocked = ("logout", "withdrawal", "deposit", "paybill", "transfer", "create",
           "delete", "disable", "changeplan")
check("IR-S13", "\n".join(blocked) + "\n" + admin + "logout\n",
      "Command> Rule login required\n" * len(blocked) + admin_out + logout, accounts, history)

# Mixed accepted syntax versus rejected binary input and other format classes.
bad_amounts = ("", "1.001", "-1", "+1", " 1", "1\0", "1.", "1e0")
session("IR-S14", [money("deposit", x, "Malformed amount") for x in bad_amounts] +
        [money("deposit", x) for x in ("1", "1.1", "1.01")],
        row("1502.96", count=3),
        b"deposit,00001,,,1.00,\ndeposit,00001,,,1.10,\ndeposit,00001,,,1.01,\n")

for size in (19, 20, 21):
    owner = "ç" * size
    accepted = size <= 20
    new = f"00004,{owner},A,0.00,SP,1\n".encode() if accepted else b""
    events = f"create,00004,,{owner},0.00,\n".encode() if accepted else b""
    session(f"IR-S15-{size}", [("create", [("Account", "00004"), ("Owner", owner),
                                          ("Amount", "0")],
                                "OK create" if accepted else "Malformed owner")],
            accounts + new, events, as_admin=True)

for size in (0, 1):
    name = "A" * size
    session(f"IR-S15-{size}", [("create", [("Account", "00004"), ("Owner", name),
                                          ("Amount", "0")],
                                "OK create" if size else "Malformed owner")],
            accounts + (b"00004,A,A,0.00,SP,1\n" if size else b""),
            b"create,00004,,A,0.00,\n" if size else b"", as_admin=True)

check("IR-S16", standard.replace("\n", "\r\n") + "logout\r\n",
      std_out + logout, accounts, history)

session("IR-S17", [money("transfer", "1", extra=("Target", "00002")),
                   money("transfer", "0.01", "Rule balance", extra=("Target", "00002"))],
        row("1498.95", count=1).replace(b"300.00,NP,0", b"99999.99,NP,1"),
        b"transfer,00001,00002,,1.00,\n",
        start=accounts.replace(b"300.00,NP,0", b"99998.99,NP,0"))


start = accounts.replace(
    b"00002,Mehmet,A,300.00,NP,0",
    b"00002,Ahmet,A,0.00,NP,0"
)

end = row("1399.95", count=1).replace(
    b"00002,Mehmet,A,300.00,NP,0",
    b"00002,Ahmet,A,49.90,NP,2"
)

session("IR-S22", [
    money("transfer", "100", extra=("Target", "00002")),
    money("withdrawal", "50", account="00002")
], end,
    b"transfer,00001,00002,,100.00,\n"
    b"withdrawal,00002,,,50.00,\n",
    start=start)

session("IR-S18", [money("deposit", "2001")], row("3500.95", count=1),
        b"deposit,00001,,,2001.00,\n")

with tempfile.TemporaryDirectory() as temp:
    folder = Path(temp)
    data = folder / "data"
    data.mkdir()
    (data / "accounts.csv").write_bytes(accounts)
    (data / "transactions.csv").write_bytes(previous)
    created = accounts + b"00004,Ahmet,A,2.00,SP,1\n"
    creation = history + b"create,00004,,Ahmet,2.00,\n"
    check("IR-S19A", admin + "create\n00004\nAhmet\n2\nlogout\n",
          admin_out + "Command> Account> Owner> Amount> OK create\n" + logout,
          created, creation, disk=folder)
    check("IR-S19B", standard + "withdrawal\n00004\n1\nlogout\n",
          std_out + "Command> Account> Amount> OK withdrawal\n" + logout,
          created.replace(b"00004,Ahmet,A,2.00,SP,1", b"00004,Ahmet,A,0.95,SP,2"),
          history + b"withdrawal,00004,,,1.00,\n", start=created, old=creation, disk=folder)

check("IR-S20", standard + "deposit\n00001\n1\n",
      std_out + "Command> Account> Amount> OK deposit\nCommand> Incomplete session\n",
      accounts, previous, status=2)

# A mixed campaign uses a separate integer-cent ledger for one SP account.
rng = random.Random(260122)
balance, count, paid, withdrawn = 150000, 0, 0, 0
events = []
requests = []
for i in range(120):
    cmd = rng.choice(("deposit", "withdrawal", "paybill"))
    cents = rng.choice((0, 1, 5, 20000, 65000, rng.randrange(1, 16000)))
    amount = f"{cents // 100}.{cents % 100:02d}"
    company = ("Company", "EC") if cmd == "paybill" else None
    candidate = balance + (cents if cmd == "deposit" else -cents) - 5
    if i % 11 == 0:
        amount += "x"
        error = "Malformed amount"
    elif not cents:
        error = "Rule positive amount"
    elif (cmd == "withdrawal" and withdrawn + cents > cap * 100 or
          cmd == "paybill" and paid + cents > 200000):
        error = "Rule limit"
    elif not 0 <= candidate <= 9999999:
        error = "Rule balance"
    else:
        error = None
        balance = candidate
        count += 1
        if cmd == "withdrawal":
            withdrawn += cents
        if company:
            paid += cents
        events.append(f"{cmd},00001,,,{amount},{'EC' if company else ''}\n")
    requests.append(money(cmd, amount, error, extra=company))
session("IR-G02", requests, row(f"{balance // 100}.{balance % 100:02d}", count=count),
        "".join(events).encode())
if args.case is None or args.case == "IR-G02":
    print(f"IR-G02 seed=260122 requests=120 accepted={count} rejected={120-count}")

check("IR-S21", "login\ninvalid\n" + standard + "logout\n",
      "Command> Mode> Malformed mode\n" + std_out + logout, accounts, history)

# GR-06.05: a valid source isolates company-versus-amount priority.
check("IR-S23", standard + "paybill\n00001\nXX\nabc\nlogout\n",
      std_out + "Command> Account> Company> Amount> Malformed company\n" + logout,
      accounts, history, old=history)

# FR-07.05, FR-08.04, FR-09.05: standard mode rejects delete, disable and changeplan at dispatch.
check("IR-S24", standard + "delete\ndisable\nchangeplan\nlogout\n",
      std_out + "Command> Rule admin only\n" * 3 + logout,
      accounts, history, old=history)

# FR-01.10 & Section 5.4 output coverage: malformed login owner and remaining CLI business-rule messages.
check("IR-S25",
      "login\nstandard\nAli,Veli\n"
      "login\nadmin\n"
      "transfer\n00001\nAhmet\n00003\n10\n"
      "create\n00001\nAhmet\n10\n"
      "changeplan\n00002\nMehmet\n"
      "disable\n00003\nAyse\n"
      "logout\n",
      "Command> Mode> Owner> Malformed owner\n"
      "Command> Mode> OK login\n"
      "Command> Account> Owner> Target> Amount> Rule target\n"
      "Command> Account> Owner> Amount> Rule reserved number\n"
      "Command> Account> Owner> Rule already NP\n"
      "Command> Account> Owner> Rule unavailable\n"
      + logout,
      accounts, history, old=history)

# Robustness CLI edge cases: overlong field truncation (copy_field) and final line without trailing LF.
check("IR-S26",
      standard + ("a" * 40) + "\nlogout",
      std_out + "Command> Malformed command\n" + logout,
      accounts, history, old=history)

# Robustness CLI edge case: EOF mid-login (before Owner input) exits 2 without modifying files.
check("IR-S27",
      "login\nstandard\n",
      "Command> Mode> Owner> Incomplete session\n",
      accounts, previous, status=2)

# GR-06.05: correcting only the company exposes the amount error.
check("IR-S28",
      standard + "paybill\n00001\nXX\nabc\npaybill\n00001\nEC\nabc\nlogout\n",
      std_out + "Command> Account> Company> Amount> Malformed company\n"
      "Command> Account> Company> Amount> Malformed amount\n" + logout,
      accounts, history, old=history)

# GR-04.06: exceed each cumulative limit using individually legal amounts.
session("EN-S02", [
    money("withdrawal", f"{cap}.00", owner="Ahmet"),
    money("withdrawal", "0.01", owner="Ahmet"),
    money("paybill", "2000.00", owner="Ahmet", extra=ec),
    money("paybill", "0.01", owner="Ahmet", extra=ec),
], row(f"{3999-cap}.78", count=4),
    f"withdrawal,00001,,,{cap}.00,\nwithdrawal,00001,,,0.01,\n"
    "paybill,00001,,,2000.00,EC\npaybill,00001,,,0.01,EC\n".encode(),
    start=row("6000.00"), as_admin=True)

if args.case and args.case not in results:
    cli.error(f"Unknown test case: {args.case}")

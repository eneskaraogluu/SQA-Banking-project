"""FS-01.08: run the real CLI with test-only backup operation failures."""
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory


HEADER = b"account_id,owner,status,balance,plan,transaction_count\n"
ORIGINAL = HEADER + b"00001,Ali,A,10.00,SP,0\n"
# Deposit 1.00 minus the SP fee of 0.05.
UPDATED = HEADER + b"00001,Ali,A,10.95,SP,1\n"
HISTORY = (b"command,account_id,target_id,owner,amount,company\n"
           b"deposit,00001,,,1.00,\n")
REQUEST = b"login\nstandard\nAli\ndeposit\n00001\n1.00\nlogout\n"
PREFIX = (b"Command> Mode> Owner> OK login\n"
          b"Command> Account> Amount> OK deposit\nCommand> ")


def expect(label, actual, expected):
    if actual != expected:
        raise AssertionError(f"{label}: expected {expected!r}, got {actual!r}")


def logout(bank, data, message, code):
    (data / "accounts.csv").write_bytes(ORIGINAL)
    run = subprocess.run([bank], cwd=data.parent, input=REQUEST,
                         capture_output=True, timeout=10)
    print(f"stdout={run.stdout!r}\nstderr={run.stderr!r}\nexit={run.returncode}")
    expect("stdout", run.stdout, PREFIX + message + b"\n")
    expect("stderr", run.stderr, b"")
    expect("CLI exit", run.returncode, code)
    expect("data files", {p.name for p in data.iterdir()},
           {"accounts.csv", "accounts.csv.bak", "transactions.csv"})
    expect("backup", (data / "accounts.csv.bak").read_bytes(), ORIGINAL)
    expect("published accounts", (data / "accounts.csv").read_bytes(), UPDATED)


def backup_retained(bank, data):
    history = data / "transactions.csv"
    history.write_bytes(b"previous history\n")
    logout(bank, data, b"OK logout (backup retained)", 0)
    expect("published history", history.read_bytes(), HISTORY)


def restore_failed(bank, data):
    # A nonempty directory prevents a real rename of the history file.
    history = data / "transactions.csv"
    history.mkdir()
    sentinel = history / "sentinel"
    sentinel.write_bytes(b"keep\n")
    logout(bank, data,
           b"File error restore failed; original retained in data/accounts.csv.bak", 1)
    expect("history sentinel", sentinel.read_bytes(), b"keep\n")


if __name__ == "__main__":
    bank = Path(sys.argv[1]).resolve()
    print(f"stdin={REQUEST!r}")
    for test_id, case in [("EY-S01", backup_retained), ("EY-S02", restore_failed)]:
        print(test_id, case.__name__)
        with TemporaryDirectory() as work:
            data = Path(work) / "data"
            data.mkdir()
            case(bank, data)
        print("PASS", test_id)

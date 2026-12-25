#!/usr/bin/env python3
"""Derive rule verdicts from real run logs and the CLI assertion ledger."""
import argparse
import collections
import csv
import re
from pathlib import Path

parser = argparse.ArgumentParser()
parser.add_argument("test_log", type=Path)
parser.add_argument("system_ledger", type=Path)
parser.add_argument("out", type=Path)
args = parser.parse_args()
rules = Path(__file__).resolve().parents[1] / "docs/irem_rtm_rules.tsv"
log = args.test_log.read_text()
verdicts = {}
for marker, test in re.findall(r"(?m)^(PASS|FAIL) ((?:IR|EY)-[\w-]+)\b", log):
    verdicts[test] = "Pass" if marker == "PASS" else "Fail"
if "Enes validation/session tests passed." in log:
    verdicts.update(dict.fromkeys(("EN-ID", "EN-NAME", "EN-PARSE", "EN-LOGIN"), "Pass"))
if args.system_ledger.is_file():
    with args.system_ledger.open() as ledger:
        for entry in csv.DictReader(ledger):
            verdicts[entry["test_id"]] = entry["verdict"]
with rules.open() as source:
    entries = list(csv.DictReader(source, delimiter="\t"))
assert len({r["ID"] for r in entries}) == len(entries)
args.out.mkdir(parents=True, exist_ok=True)
counts = collections.Counter()
with (args.out / "rtm-results.csv").open("w", newline="") as stream:
    writer = csv.writer(stream)
    writer.writerow(["ID", "Observable rule", "Test IDs", "Exercise", "Verdict", "Observed evidence"])
    for rule in entries:
        tests = [] if rule["Witness"] == "-" else rule["Witness"].split(",")
        results = [verdicts.get(t, "Not run") for t in tests]
        observed = any(v != "Not run" for v in results)
        verdict = ("Fail" if "Fail" in results else
                   "Pass" if tests and all(v == "Pass" for v in results) else
                   "Partial" if observed else "Not run")
        counts[verdict] += 1
        writer.writerow([rule["ID"], rule["Observable rule"], rule["Witness"],
                         "Exercised" if observed else "Not exercised", verdict,
                         "; ".join(f"{t}={v}" for t, v in zip(tests, results))])
total = len(entries)
covered = total - counts["Not run"]
summary = (f"Rules: {total}\nExercised: {covered}/{total} ({100*covered/total:.2f}%)\n"
           f"Pass: {counts['Pass']}\nFail: {counts['Fail']}\n"
           f"Partial: {counts['Partial']}\nNot run: {counts['Not run']}\n")
(args.out / "rtm-summary.txt").write_text(summary)
print(summary, end="")

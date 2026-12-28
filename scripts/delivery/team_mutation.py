"""Run the same nine source patches against a PDF pilot and the team suite."""

import csv
import hashlib
import json
import shutil
import subprocess
import sys
from pathlib import Path
from tempfile import TemporaryDirectory


WITNESSES = {
    "EN-M01": ("EN-LIMIT", "build/enes_check", "!allowed(0, 1, 50000)",
               "Accepted a withdrawal total of 50001 kurus."),
    "EN-M02": ("EN-LIMIT", "build/enes_check", "allowed(0, 1, 49999)",
               "Rejected a withdrawal total of exactly 50000 kurus."),
    "EN-M03": ("EN-LOGIN", "build/enes_check", 'EQ(session.owner, "Ahmet")',
               "Successful login failed to store the expected owner."),
    "EY-M01": ("EY-A06", "build/ey-account", "FAIL EY-A06",
               "Rejected the permitted maximum opening balance."),
    "EY-M02": ("EY-A08", "build/ey-account", "FAIL EY-A08",
               "Rejected disabling a live account."),
    "EY-M03": ("EY-A15", "build/ey-account", "FAIL EY-A15",
               "The transaction count did not increment after a valid change."),
    "IR-M01": ("IR-U01", "build/irem_unit", "fee(&a) == 5",
               "SP fee changed from 5 to 6 kurus."),
    "IR-M02": ("IR-U03", "build/irem_unit", "resulting(105, 100, 5, false) == 0",
               "Rejected a valid debit leaving exactly zero."),
    "IR-M03": ("IR-I01", "build/irem_integration", "accounts[2].balance == 30100",
               "Transfer did not credit the recipient."),
}


def run(work, out, name, args):
    result = subprocess.run(args, cwd=work, capture_output=True, text=True,
                            encoding="utf-8", errors="replace", timeout=120)
    (out / (name + ".log")).write_text(
        "$ " + " ".join(args) + "\n" + result.stdout + result.stderr
        + f"\nexit={result.returncode}\n", encoding="utf-8")
    return result


def check(result, stage, name):
    if result.returncode:
        raise SystemExit(f"{name}: {stage} failed (exit {result.returncode}); see logs")


def main(root, out):
    out.mkdir(parents=True, exist_ok=True)
    original = {f.name: hashlib.sha256(f.read_bytes()).hexdigest()
                for f in sorted((root / "src").glob("*.c"))}
    rows = []
    with TemporaryDirectory() as scratch:
        for name in ("baseline", *WITNESSES):
            work = Path(scratch) / name
            work.mkdir()
            for directory in ("src", "include", "tests", "scripts", "mutations"):
                shutil.copytree(root / directory, work / directory)
            shutil.copy2(root / "Makefile", work)
            if name != "baseline":
                patch = work / "mutations" / f"{name}.patch"
                check(run(work, out, name + "-apply", ["git", "apply", str(patch)]),
                      "patch application", name)
            build = ["make", "build", "build/enes_check", "build/irem_unit",
                     "build/irem_integration", "build/eylul_logout"]
            check(run(work, out, name + "-build", build), "compilation", name)
            ey = ["cc", "-std=c17", "-D_POSIX_C_SOURCE=200809L", "-Wall", "-Wextra",
                  "-Wpedantic", "-Werror", "-Iinclude", "src/validation.c", "src/account.c"]
            check(run(work, out, name + "-ey-build",
                      ey + ["tests/unit/eylul_account_test.c", "-o", "build/ey-account"]),
                  "Eylul account compilation", name)
            # No production source edits persist across mutants.
            pilot = run(work, out, name + "-pilot", [sys.executable,
                        "tests/system/irem_cli_test.py", "build/bank",
                        str(out / "pilot-cases" / name), "--pdf-only"])
            full = run(work, out, name + "-full", ["make", "test"])
            if name == "baseline":
                check(pilot, "PDF acceptance pilot", name)
                check(full, "team test suite", name)
                continue
            if pilot.returncode and not ("AssertionError" in pilot.stderr
                                         and "IR-A01" in pilot.stderr):
                raise SystemExit(f"{name}: pilot outcome unconfirmed")
            test_id, binary, marker, observable = WITNESSES[name]
            witness = run(work, out, name + "-witness", ["./" + binary])
            confirmed = bool(witness.returncode and marker in (witness.stdout + witness.stderr))
            if full.returncode and not confirmed:
                raise SystemExit(f"{name}: full-suite kill unconfirmed")
            if bool(full.returncode) != confirmed:
                raise SystemExit(f"{name}: targeted witness disagrees with suite")
            rows.append({"mutant": name, "compiled": True,
                         "pilot": "killed" if pilot.returncode else "survived",
                         "expanded": "killed" if confirmed else "survived",
                         "expanded_witness": test_id if confirmed else "",
                         "observed_difference": observable if confirmed else ""})
            print(name, rows[-1]["pilot"], rows[-1]["expanded"], test_id, flush=True)
    assert original == {f.name: hashlib.sha256(f.read_bytes()).hexdigest()
                        for f in sorted((root / "src").glob("*.c"))}
    with (out / "matrix.csv").open("w", newline="", encoding="utf-8") as f:
        writer = csv.DictWriter(f, fieldnames=rows[0])
        writer.writeheader()
        writer.writerows(rows)
    report = {"baseline_pilot": "passed", "baseline_expanded": "passed",
              "valid": len(rows), "equivalent": 0,
              "pilot_killed": sum(row["pilot"] == "killed" for row in rows),
              "expanded_killed": sum(row["expanded"] == "killed" for row in rows),
              "original_source_sha256": original}
    (out / "summary.json").write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(report, indent=2))


if __name__ == "__main__":
    main(Path(sys.argv[1]).resolve(), Path(sys.argv[2]).resolve())

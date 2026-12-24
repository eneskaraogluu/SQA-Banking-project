#!/usr/bin/env python3
"""Run independent single-change mutants in disposable copies; retain real logs."""
import datetime
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
OUT = Path(sys.argv[1]).resolve() if len(sys.argv) > 1 else ROOT / "docs/evidence/eylul/mutations"
OUT.mkdir(parents=True, exist_ok=True)
MUTANTS = {"EY-M01": "EY-A06", "EY-M02": "EY-A08", "EY-M03": "EY-A15"}


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def run(command, cwd):
    return subprocess.run(command, cwd=cwd, text=True, stdout=subprocess.PIPE,
                          stderr=subprocess.STDOUT, check=False)


def snapshot(destination):
    for name in ("src", "include", "tests", "scripts"):
        shutil.copytree(ROOT / name, destination / name)


def execute(label, mutant=None):
    with tempfile.TemporaryDirectory(prefix="eylul-mutation-") as directory:
        work = Path(directory)
        snapshot(work)
        original = (work / "src/account.c").read_bytes()
        if mutant:
            patch = ROOT / "mutations" / f"{mutant}.patch"
            application = run(["git", "apply", str(patch)], work)
            (OUT / f"{label}-apply.log").write_text(application.stdout, encoding="utf-8")
            if application.returncode:
                raise RuntimeError(f"{label}: patch failed (not a killed mutant)")
            changed = []
            for name in ("src", "include", "tests", "scripts"):
                for path in (work / name).rglob("*"):
                    if path.is_file() and path.read_bytes() != (ROOT / path.relative_to(work)).read_bytes():
                        changed.append(str(path.relative_to(work)))
            if changed != ["src/account.c"] or original == (work / "src/account.c").read_bytes():
                raise RuntimeError(f"{label}: expected exactly one changed source file")
        result = run(["sh", "scripts/test_eylul.sh"], work)
        compiled = "COMPILED: both Eylul test binaries" in result.stdout
        failed_tests = [line for line in result.stdout.splitlines() if line.startswith("FAIL EY-")]
        log = (f"UTC: {datetime.datetime.now(datetime.timezone.utc).isoformat()}\n"
               f"Command: sh scripts/test_eylul.sh\nExit code: {result.returncode}\n"
               f"Compiled both test binaries: {compiled}\n\n{result.stdout}")
        (OUT / f"{label}.log").write_text(log, encoding="utf-8")
        entry = {"exit_code": result.returncode, "compiled": compiled, "failed_tests": failed_tests}
        if mutant:
            entry["killed"] = compiled and result.returncode == 1 and any(
                line.startswith("FAIL " + MUTANTS[mutant] + " ") for line in failed_tests)
        print(label, json.dumps(entry), flush=True)
        return entry


def main():
    # Every run copies this same baseline; the checked-out source is never patched.
    fingerprints = {str(p.relative_to(ROOT)): digest(p)
                    for name in ("src", "include", "tests", "scripts")
                    for p in sorted((ROOT / name).rglob("*")) if p.is_file()}
    report = {
        "utc": datetime.datetime.now(datetime.timezone.utc).isoformat(),
        "platform": run(["uname", "-a"], ROOT).stdout.strip(),
        "compiler": run(["cc", "--version"], ROOT).stdout,
        "baseline_files_sha256": fingerprints,
        "baseline": execute("baseline"),
        "mutants": {},
    }
    if report["baseline"]["exit_code"] != 0 or not report["baseline"]["compiled"]:
        (OUT / "results.json").write_text(json.dumps(report, indent=2) + "\n")
        raise RuntimeError("baseline failed; no valid mutation comparison")
    for mutant in MUTANTS:
        report["mutants"][mutant] = execute(mutant, mutant)
    if any(digest(ROOT / name) != sha for name, sha in fingerprints.items()):
        raise RuntimeError("baseline files changed during mutation run")
    (OUT / "results.json").write_text(json.dumps(report, indent=2) + "\n")
    if not all(result["killed"] for result in report["mutants"].values()):
        raise RuntimeError("a mutant survived or did not compile")
    print("PASS: baseline passed; all three independently compiled mutants killed")


if __name__ == "__main__":
    main()

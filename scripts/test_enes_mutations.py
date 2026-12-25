"""Apply each Enes mutation to a fresh copy and run the same unit suite."""

import argparse
import hashlib
import json
import shutil
import subprocess
import tempfile
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
WITNESSES = {
    "EN-M01": ("test_session_limits", "!allowed(0, 1, 50000)"),
    "EN-M02": ("test_session_limits", "allowed(0, 1, 49999)"),
    "EN-M03": ("test_standard_login", 'EQ(session.owner, "Ahmet")'),
}


def run(command, work, log):
    result = subprocess.run(command, cwd=work, text=True, capture_output=True,
                            timeout=60)
    log.write_text(f"$ {' '.join(command)}\n{result.stdout}{result.stderr}"
                   f"exit={result.returncode}\n", encoding="utf-8")
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cc", default="cc")
    parser.add_argument("--output", type=Path,
                        default=ROOT / "build/evidence/enes-mutation")
    args = parser.parse_args()
    output = args.output.resolve()
    output.mkdir(parents=True, exist_ok=True)
    source = ROOT / "src/session.c"
    baseline = source.read_bytes()
    results = {}
    with tempfile.TemporaryDirectory() as scratch:
        for name in ("baseline", *WITNESSES):
            work = Path(scratch) / name
            work.mkdir()
            for directory in ("src", "include", "tests"):
                shutil.copytree(ROOT / directory, work / directory)
            if name != "baseline":
                apply = run(["git", "apply", str(ROOT / "mutations" / f"{name}.patch")],
                            work, output / f"{name}-apply.log")
                if apply.returncode:
                    results[name] = {"classification": "invalid", "stage": "apply"}
                    continue
            build = run([args.cc, "-std=c17", "-Wall", "-Wextra", "-Wpedantic",
                         "-Werror", "-Iinclude", "src/validation.c", "src/session.c",
                         "tests/unit/enes_validation_session_test.c", "-o", "enes-check"],
                        work, output / f"{name}-build.log")
            if build.returncode:
                if name == "baseline":
                    raise SystemExit("Baseline compilation failed")
                results[name] = {"classification": "invalid", "stage": "build"}
                continue
            test = run(["./enes-check"], work, output / f"{name}-test.log")
            if name == "baseline":
                if test.returncode:
                    raise SystemExit("Baseline unit suite failed")
                continue
            group, assertion = WITNESSES[name]
            if test.returncode == 0:
                classification = "survived"
            elif "assert" in test.stderr.lower() and group in test.stderr and assertion in test.stderr:
                classification = "killed"
            else:
                classification = "unconfirmed"
            results[name] = {"classification": classification, "group": group,
                             "assertion": assertion, "exit": test.returncode}
    if source.read_bytes() != baseline:
        raise SystemExit("Session source changed while the experiment ran")
    summary = {"source_sha256": hashlib.sha256(baseline).hexdigest(),
               "baseline": "passed", "mutants": results}
    report = json.dumps(summary, indent=2) + "\n"
    (output / "results.json").write_text(report, encoding="utf-8")
    print(report, end="")
    if any(result["classification"] != "killed" for result in results.values()):
        raise SystemExit("At least one expected kill was not confirmed")


if __name__ == "__main__":
    main()

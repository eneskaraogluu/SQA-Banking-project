"""Build isolated originals, transaction mutants and a temporary policy variant."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import resource
import shutil
import subprocess
import sys
import tempfile

parser = argparse.ArgumentParser()
parser.add_argument("mode", choices=["mutation", "regression"])
parser.add_argument("evidence", type=Path)
parser.add_argument("--cc", default="cc")
args = parser.parse_args()
ROOT = Path(__file__).resolve().parents[1]
OUT = args.evidence.resolve()
OUT.mkdir(parents=True, exist_ok=True)
resource.setrlimit(resource.RLIMIT_CORE, (0, 0))


def run(work, name, command):
    # Nested Make runs must use each snapshot's own build directory.
    env = {k: v for k, v in os.environ.items()
           if k not in {"MAKEFLAGS", "MFLAGS", "MAKEOVERRIDES", "BUILD", "EVIDENCE"}}
    env["LC_ALL"] = "C"
    result = subprocess.run(command, cwd=work, capture_output=True, text=True,
                            timeout=120, env=env)
    (OUT / f"{name}.log").write_text(
        "$ " + " ".join(map(str, command)) + "\n" + result.stdout + result.stderr
        + f"\nexit={result.returncode}\n", encoding="utf-8")
    print(name, f"exit={result.returncode}", flush=True)
    return result


def snapshot(work):
    for name in ("src", "include", "tests", "scripts", "mutations"):
        shutil.copytree(ROOT / name, work / name)
    shutil.copy2(ROOT / "Makefile", work)


def require(result):
    if result.returncode:
        raise SystemExit("Required baseline or build failed; see " + str(OUT))


def mutation():
    results = {}
    witnesses = {
        "IR-M01": ("irem_unit", "IR-U01", "fee(&a) == 5"),
        "IR-M02": ("irem_unit", "IR-U03", "resulting(105, 100, 5, false) == 0"),
        "IR-M03": ("irem_integration", "IR-I01", "accounts[2].balance == 30100"),
    }
    baseline = (ROOT / "src/transaction.c").read_bytes()
    suite = ["make", "test-irem", f"CC={args.cc}"]
    build = ["make", "build", "build/irem_unit", "build/irem_integration",
             f"CC={args.cc}"]
    pilots = {}
    def pdf_only(copy, name):
        return run(copy, name + "-pdf-only", [sys.executable,
                   "tests/system/irem_cli_test.py", "build/bank",
                   str(OUT / (name + "-pilot-cases")), "--pdf-only"])
    with tempfile.TemporaryDirectory() as temp:
        work = Path(temp)
        original = work / "original"
        original.mkdir()
        snapshot(original)
        require(run(original, "baseline", suite + [f"EVIDENCE={OUT / 'baseline-cases'}"]))
        require(pdf_only(original, "baseline"))
        for name, (binary, witness, marker) in witnesses.items():
            copy = work / name
            copy.mkdir()
            snapshot(copy)
            require(run(copy, name + "-patch", ["git", "apply",
                         f"mutations/{name}.patch"]))
            compiled = run(copy, name + "-build", build).returncode == 0
            classification = "invalid"
            if compiled:
                pilot = pdf_only(copy, name)
                pilots[name] = ("survived" if pilot.returncode == 0 else
                                "killed" if "AssertionError" in pilot.stderr else "invalid")
                # Reuse the same test entry point and oracle as on baseline.
                execution = run(copy, name + "-suite", suite)
                if execution.returncode == 0:
                    classification = "survived"
                else:
                    focused = run(copy, name + "-witness", [f"./build/{binary}"])
                    classification = ("killed" if focused.returncode and
                                      marker in focused.stderr else "unconfirmed")
            results[name] = {"classification": classification, "witness": witness}
    assert (ROOT / "src/transaction.c").read_bytes() == baseline
    killed = sum(r["classification"] == "killed" for r in results.values())
    valid = sum(r["classification"] != "invalid" for r in results.values())
    pilot_kills = sum(x == "killed" for x in pilots.values())
    report = {"pdf_only": pilots, "pdf_only_score": 100 * pilot_kills / valid if valid else None,
              "source_sha256": hashlib.sha256(baseline).hexdigest(), "mutants": results,
              "killed": killed, "valid": valid, "equivalent": 0,
              "score": 100 * killed / valid if valid else None}
    (OUT / "results.json").write_text(json.dumps(report, indent=2) + "\n")
    print(report)
    if killed != len(witnesses):
        raise SystemExit("Not all three intended witnesses killed their mutants")


def regression():
    with tempfile.TemporaryDirectory() as temp:
        original, variant = [Path(temp) / name for name in ("500", "600")]
        for work in (original, variant):
            work.mkdir()
            snapshot(work)
        source = variant / "src/session.c"
        text = source.read_text()
        assert text.count("limit = 50000;") == 1
        source.write_text(text.replace("limit = 50000;", "limit = 60000;"))
        for name, work, limit in [("before", original, "500"),
                                  ("variant", variant, "600"),
                                  ("restored", original, "500")]:
            require(run(work, name + "-build", ["make", "build", f"CC={args.cc}"]))
            require(run(work, name, [sys.executable, "tests/system/irem_cli_test.py",
                        "build/bank", str(OUT / name), "--withdrawal-cap", limit]))


if args.mode == "mutation":
    mutation()
else:
    regression()

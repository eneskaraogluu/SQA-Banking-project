The [source record](../../../SOURCE_REVISION.txt) identifies the packaged
`main` revision. The logs in this folder come from the 28 December run of the 94-rule
suite. The `clean-copy-eylul-*` files are the earlier 90-rule runs on
`c0ec0f5deb1466fbafcd49f1216cbce63358f620`. The production C code is the same in both,
and the later suite adds IR-I08, IR-S24 to IR-S28, EN-S02 and one parser assertion. Start from this archive extracted
to a fresh Linux directory, or check out the packaged revision on Linux and copy the
`scripts/delivery` helpers from the archive. Linux Docker and native Ubuntu
are both suitable. The supplied Dockerfile installs Clang, LLVM and their
profile runtime in a container. These local runs use no cloud billing setup.

Run from the project root after extracting on Linux:

```sh
# If the extraction tool discarded executable bits:
chmod +x scripts/irem_eylul_cc.sh
ulimit -c 0
mkdir -p build/final/team-coverage
make EVIDENCE="$PWD/build/final" verify > build/final/verify.log 2>&1
python3 scripts/irem_traceability.py build/final/verify.log \
  build/final/system/case-results.csv build/final/traceability
python3 scripts/delivery/team_mutation.py "$PWD" "$PWD/build/final/team-mutation"
sh scripts/delivery/team_coverage.sh "$PWD/build/final/team-coverage"
python3 scripts/delivery/source_coverage.py "$PWD" "$PWD/build/final/team-coverage"
sh scripts/delivery/sanitize.sh > build/final/team-sanitizer.log 2>&1
```

Optional Docker environment build, from the project root:

```sh
docker build -t sqa-local-llvm:bookworm -f scripts/delivery/Dockerfile .
```

For Docker on Windows, extract the archive inside the Linux container or
mount a copy that has preserved the LF fixture and shell script bytes.
Use the image for the commands above. Network access is only needed if
the image or the Debian tool packages must be downloaded. The two
`clean-copy-eylul-*` runs used network-disabled containers. The final run used
Ubuntu 24.04 without a container, see [environment.txt](environment.txt).

Check the [final report](../../final_report.md) and [source revision](../../../SOURCE_REVISION.txt)
before interpreting new results. The shared mutation phase uses PDF-only
IR-A01 for the pilot and all tests from `make test` for the expanded phase.
It starts each patch from the same clean source. The source-decision probe
build modifies a temporary copy and runs the full test suite against it.

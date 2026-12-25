# SQA Banking Project

Team project developed by Enes, Eylul and Irem for the Software Quality Assurance course.

## Team branches

- `feature/enes-validation-session`
- `feature/eylul-account-files`
- `feature/irem-transactions-cli`

The `main` branch begins with the shared C interfaces. Each team member adds implementation, tests, analysis and contribution evidence through their own branch and pull request.

## Build and verify

Use a POSIX host with a UTF-8 locale, a C17 compiler, Make, Git and Python 3.
Run `make build` and `make verify`. `make test` runs Enes, Eylul and Irem
suites. `sh scripts/test_irem.sh` runs Irem's suite alone. `make mutation`
and `make regression` produce isolated experimental logs. `make coverage`
uses Clang and LLVM tools and writes line and branch reports. Use
`BUILD=/absolute/path EVIDENCE=/absolute/path` to place artifacts elsewhere.
Darwin builds expose POSIX declarations with the platform-specific options in
the Makefile and the compiler wrapper for Eylul's unchanged script.

The bank reads `data/accounts.csv` relative to the current directory. To try
the PDF example on disposable data, create a separate directory, copy
`tests/fixtures/pdf/accounts.csv` there as `data/accounts.csv`, and run the
compiled `build/bank` from that directory. Redirect the fixture's input.txt
into stdin. The automated replay does this automatically.

## CLI fields and output

Each command and each field occupy one input line. Prompts end in `> `.
Commands and owner matches are case-sensitive. Account IDs use five ASCII
digits and monetary amounts use decimal TL without signs or spaces.

| Command | Fields in order |
|---|---|
| login | Mode (`standard` or `admin`), then owner for standard |
| withdrawal, deposit | Account, owner for admin, amount |
| transfer | Source account, source owner for admin, target account, amount |
| paybill | Account, owner for admin, company, amount |
| create | Account, owner, initial amount |
| delete, disable, changeplan | Account, owner |
| logout | None |

The CLI prints `OK <command>` for accepted commands. Commands rejected at
dispatch consume no parameters. In a dispatched request the remaining fields
are read before validation. Error precedence is session and command/role,
ID and owner syntax, company, amount syntax/positivity, account availability
and ownership, quota, resulting balances, then account counter overflow.
Valid-looking IDs that cannot be found produce a rule rejection. Successful
logout saves both CSV files and exits 0. Input ending before logout discards
in-memory changes and exits 2. File, environment and internal errors exit 1.
An existing backup is preserved. A restore-failed message requires inspecting
the kept backup. Persistence assumes one process and two file replacements
cannot guarantee recovery from a crash between the renames.

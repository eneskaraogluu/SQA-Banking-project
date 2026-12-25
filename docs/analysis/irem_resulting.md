# resulting() structural and data-flow analysis

Source: src/transaction.c:5–14. All balances and amounts are integer kuruş. The admissible model is a valid balance from 0 through MAX_BAL, a nonnegative amount for arithmetic analysis (positive in perform), and a positive plan fee. int64_t prevents signed overflow for any int operands before checking the result.

## Control flow

A computes next and tests deposit. B adds amount. C subtracts it. D tests next < 0. E tests next > MAX_BAL only when D is false. F returns -1. G returns the safe cast. H is the common exit.

```mermaid
flowchart TD
    A["A: next = balance - cost. Deposit?"]
    A -->|yes| B["B: next += amount"]
    A -->|no| C["C: next -= amount"]
    B --> D["D: next < 0?"]
    C --> D
    D -->|yes| F["F: return -1"]
    D -->|no| E["E: next > MAX_BAL?"]
    E -->|yes| F
    E -->|no| G["G: return next"]
    F --> H["H: exit"]
    G --> H
```

Eight nodes, ten edges and one connected component give V(G) = 10 - 8 + 2 = 4. The three predicates are the deposit branch and the two short-circuit comparisons. A basis with executed witnesses:

| Path | Witness | Effect |
|---|---|---|
| A C D E G H | IR-U03 | Exact zero debit accepted |
| A C D F H | IR-U03 | Negative debit rejected |
| A B D E G H | IR-U04, IR-U05 | Valid deposit, including exact maximum |
| A B D E F H | IR-U05 | Deposit above maximum |
| A B D F H | IR-U04 | Additional feasible path, amount less than fee |
| A C D E F H | Infeasible within admissible inputs | A debit cannot increase a valid initial balance |

Minimum result comparison is true and the upper comparison is skipped for negative results. For legal results both comparisons are evaluated and false. For the upper overflow result the lower comparison is false and the upper comparison true. The executed test witnesses traverse every real block. The table describes source-level coverage of this function.

## Definition-use pairs

Parameter definitions are at entry. A defines next, and both B and C use that definition and redefine next. amount is computationally used in B and C. deposit is a predicate use on both A edges. next is used on both D and E edges and in the return at G. No redefinition occurs between the updated definition and the listed predicate or return.

| Definition | Definition-clear uses | Witness |
|---|---|---|
| next at A | B and C computational reads | IR-U03, IR-U04 |
| next at B | D true, D false, E true, E false, G return | IR-U04, IR-U05 |
| next at C | D true, D false, E false, G return | IR-U03 |
| amount at entry | B and C computational reads | IR-U03, IR-U04 |
| deposit at entry | A true and false edges | IR-U03, IR-U04 |

The omitted next-at-C pair to E true is infeasible on legal debits. D true never reaches E. A's next definition cannot reach E or G directly because B/C overwrite it. Balance and cost are outside this selected variable set.

| Criterion | Feasible obligations witnessed |
|---|---|
| All-Defs | 5/5 |
| All-Uses | 15/15 |
| All C-Uses / Some P-Uses | 7/7 (6 computational pairs plus one deposit predicate witness) |
| All P-Uses / Some C-Uses | 11/11 (9 predicate edges plus one witness each for amount and initial next) |
| All P-Uses | 9/9 |

These are manual mappings from the actual code and passing test assertions. The separate LLVM report uses executable lines and atomic branch outcomes. A line can contain multiple statements or expressions, so the reported line metric is not an exact statement count.

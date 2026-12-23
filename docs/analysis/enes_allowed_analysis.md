# Enes - structural analysis of `allowed`

`allowed(slot, used, value)` selects an inclusive session cap and returns whether the new aggregate stays within it.

## Basic blocks and paths

1. Initialize the bill-payment limit to 200000 kurus.
2. If `slot == 0`, select the 50000-kurus withdrawal limit.
3. Otherwise, if `slot == 1`, select the 100000-kurus transfer limit.
4. Compare `used + value <= limit` and return the Boolean result.

The three independent selection paths are withdrawal, transfer and bill payment. The unit test reaches each path and observes both the accepted equality boundary and a rejected value above the applicable cap.

## Decision and boundary witnesses

| Path | Accepted witness | Rejected witness |
|---|---|---|
| Withdrawal (`slot 0`) | used 1 + value 49999 = 50000 | used 1 + value 50000 = 50001 |
| Transfer (`slot 1`) | 100000 | 100001 |
| Bill (`slot 2/4`) | 200000 | 200001 |

The equality cases demonstrate why the final comparison is inclusive (`<=`). Changing it to `<` creates a decision mutant detected by the equality witnesses.

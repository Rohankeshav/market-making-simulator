# M4 walkthrough: baseline strategy, inventory, cash, mark-to-market

M4 quotes a bid and an ask, tracks inventory, and reports cash and mark-to-market PnL after
maker fees. It is the baseline that M5 compares against.

## Strategy

After every snapshot, cancel both quotes and then place. M6 made that order explicit: the new
bid is not submitted while the previous ask is still resting.

- `bid = mid - spread/2`
- `ask = mid + spread - spread/2`

Default `spread_ticks = 10` (0.10 USDT) and `quantity_lots = 100` (0.1 ETH). If that bid would
cross the public ask, it is pulled back to `best_ask - 1`. Same idea for the ask.

Position limit: at `+max_inventory` we stop bidding; at `-max_inventory` we stop asking.
Default max is 1000 lots (1 ETH).

Refreshing on every snapshot loses queue priority. That is intentional for a simple baseline.

## Accounting

| Event | Inventory | Cash |
|---|---|---|
| Buy fill | `+qty` | `-price*qty - fee` |
| Sell fill | `-qty` | `+price*qty - fee` |

`mtm = cash + inventory * mark`, with `mark` equal to the last mid in ticks. Units are
`price_ticks * lots`. Fees are already in cash, so MTM is after fees.

The identity `mtm == cash + inventory * mark` is what M7 will stress with randomized fills.

## Files

| Path | Role |
|---|---|
| `include/mmsim/account.hpp`, `src/account.cpp` | Inventory, cash, fees, MTM |
| `include/mmsim/strategy.hpp`, `src/strategy.cpp` | Baseline quote intent |
| `include/mmsim/sim.hpp`, `src/sim.cpp` | Replay loop |
| `tools/run_baseline_main.cpp` | `mmsim_run_baseline` |
| `tests/account_test.cpp`, `tests/baseline_test.cpp` | Accounting and quoting tests |

## Interview questions

**Why refresh every snapshot?**  
Simplest baseline. It is pessimistic on queue position, which is better than silently keeping
stale quotes.

**Is MTM cash plus inventory times mid?**  
Yes, in tick-lot units, after fees already deducted from cash.

**Why pull quotes back from a cross?**  
M2 rejects crossing maker quotes. The strategy stays inside that rule.

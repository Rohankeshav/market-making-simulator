# M5 walkthrough: inventory skew and risk controls

M5 replaces the symmetric baseline with a linear inventory skew and adds a kill switch and
quote-refresh rules. It can be compared with M4 on the same `.mmr` file.

## Quoting

Reservation price:

```
reservation = mid - inventory_lots * skew_num / skew_den
```

Default `skew_num/skew_den = 1/100`: every +100 lots of inventory (0.1 ETH) lowers both quotes
by 1 tick. Long inventory therefore bids less aggressively and offers more aggressively.

Avellaneda-Stoikov is the textbook alternative. It needs a volatility estimate and a risk
aversion parameter. Linear skew is easier to explain and to test; AS can replace it later
without changing the exchange view.

## Risk

- Position limit: same as M4 (`max_inventory_lots`).
- Kill switch: if `mtm <= -max_loss_units`, cancel both quotes and stop. Default
  `max_loss_units = 50_000_000` tick-lot units, which is 500 USDT at the MMR scales
  `price_decimals=2` and `quantity_scale=1000`.
- Refresh: replace a side only when price or remaining size changed. Unchanged quotes keep
  queue position. The M4 baseline still cancel-replaces every snapshot. M6 limits that
  refresh to snapshots and to an event that produced a fill.

## Compare

```bash
./build/debug/mmsim_compare /tmp/sample.mmr
```

Prints baseline and inventory lines. Do not treat the tiny fixture as a performance result.

## Files

| Path | Role |
|---|---|
| `src/strategy.cpp` | `inventory_quotes` |
| `src/sim.cpp` | `run_inventory`, refresh-if-changed, kill switch |
| `tools/compare_main.cpp` | `mmsim_compare` |
| `tests/inventory_test.cpp` | Skew direction, kill switch, compare smoke |

## Interview questions

**Why skew the reservation price instead of only the side that reduces inventory?**  
Both quotes move, so the spread stays the same width while the centre leans against inventory.

**What does the kill switch use as the mark?**  
The last public mid, same as MTM.

**Why keep queue when the quote is unchanged?**  
Cancel-replace goes to the back. Refresh-if-changed is the M5 rule the brief asked for.

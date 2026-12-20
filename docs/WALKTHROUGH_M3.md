# M3 walkthrough: fill model, partial fills, maker fees

M3 decides when a resting quote is filled and charges the published maker fee. Inventory and
PnL accounting start in M4; M3 only produces `Fill` records.

## When we fill

Public trade against our side:

| Case | Rule |
|---|---|
| Trade price equals our quote | Consume `qty_ahead` first. Leftover trade size fills us, capped at our remaining size |
| Trade prints **through** our quote (sell below our bid, or buy above our ask) | Fill our remaining size in full |
| Trade on the other side, or worse than our quote | No fill |

Partial fills shrink the quote and `modify` the engine order down (size decrease keeps time
priority). A full fill cancels the engine order.

## Assumptions and limits

- The tape is historical. Our quotes were not on the real book. A through-price fill is a
  **counterfactual**: if we had been quoting better than the print, the aggressor would have
  hit us first. That can overstate fills when the print is a small trade at a worse price
  after the touch moved.
- Queue position is still the M2 model, not observed L3.
- Hidden liquidity and trades that print away from the visible five levels are not modeled
  beyond the through-price rule.
- Fees: Regular USDT-M maker 0.0200%, cited in [FEES.md](FEES.md). Truncation of integer fee
  units is documented there.

## Files

| Path | Role |
|---|---|
| `include/mmsim/fees.hpp` | Cited rates and integer fee helper |
| `include/mmsim/fill.hpp`, `src/fill.cpp` | Trade → fill against one quote |
| `src/exchange.cpp` | Apply fills on each trade; sync engine size |
| `tests/fill_test.cpp` | Queue, partial, through-price, fee arithmetic |
| `docs/FEES.md` | Source URLs and conversion |

## Interview questions

**Why fill through the price?**  
If our bid is 100.05 and a sell prints at 100.00, a real resting bid at 100.05 should have
traded first. The recording does not include our order, so we simulate that fill.

**Why maker fee on every fill?**  
We only rest quotes. A crossing quote is rejected in M2, so we do not take liquidity.

**Why not a rebate?**  
VIP 0 maker is a fee, not a rebate. Rebates are a separate program.

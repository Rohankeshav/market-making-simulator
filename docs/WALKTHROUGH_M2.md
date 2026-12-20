# M2 walkthrough: market replay and simulated exchange view

Read this next to the code. M2 rebuilds a public book from recorded snapshots, feeds trades, and
defines how our quotes sit in the queue. It does **not** fill our quotes, charge fees, or quote a
strategy.

## Design choice: public book beside the engine

M1 stuffed snapshot levels into the P4 matching engine as one synthetic order per level, then
sent public trades in as market orders. That proved the engine was linked. It is the wrong
model for quoting:

- Snapshots are aggregated size, not named orders.
- P4 `modify` that increases size loses time priority and requeues. Growing a synthetic public
  order would put that size **behind** our quote.
- Matching public trades through the engine would fill us whenever a trade hit our price,
  ignoring the size ahead of us.

M2 therefore keeps:

| Piece | Role |
|---|---|
| `PublicBook` | Top-5 bid/ask levels from the last snapshot; trades reduce displayed size |
| `MatchingEngine` | Holds **only our** resting quotes |
| `RestingQuote` | Price, remaining size, and `qty_ahead` under the queue model below |

Alternative considered: keep stuffing the engine. Rejected for the time-priority bug above.

## Queue model

The recording never shows who is in front of us. When we post at a price, we **join the back**
of the displayed size at that price (`qty_ahead = quantity_at(side, price)`). A new price
inside the spread has displayed size 0, so we are alone.

Updates:

1. Trade at our price: consume `qty_ahead` first. Leftover size reaches us but M2 does not fill.
2. Snapshot size increase: ignored for queue (new size assumed behind us).
3. Snapshot size decrease: `qty_ahead` is capped at the new displayed size if it fell below.

M2 quotes are **maker-only**: a bid at or through the public ask is rejected. Crossing would be
a taker order; that is not the quoting path.

## Files

| Path | Role |
|---|---|
| `include/mmsim/book_view.hpp`, `src/book_view.cpp` | Public top-5 book |
| `include/mmsim/queue.hpp` | Queue position for one resting quote |
| `include/mmsim/exchange.hpp`, `src/exchange.cpp` | Place/cancel quotes, apply events, replay |
| `tools/replay_market_main.cpp` | `mmsim_replay_market` |
| `tests/book_view_test.cpp`, `queue_test.cpp`, `exchange_test.cpp` | Unit tests |

## Limits (say these in interviews)

- Five levels only. A quote worse than the fifth level has unknown displayed size; `quantity_at`
  returns 0, so we would look alone. Strategies in later milestones quote at or near the touch.
- Between a trade and the next snapshot, displayed size is reduced by the trade. The next
  snapshot overwrites that estimate.
- Cancels ahead vs behind are unobservable. The model is conservative on size increases and
  uses a cap when displayed size collapses.

## Interview questions

**Why is our quote not in the same book as the public levels?**  
Because a one-order-per-price reconstruction cannot add size without breaking time priority in
this engine, and the recording has no true queue.

**Does a trade at our price fill us in M2?**  
No. It only advances `qty_ahead`. Fills are M3.

**Why reject a crossing quote?**  
A bid at the ask would take liquidity. Market making in this project is resting quotes.

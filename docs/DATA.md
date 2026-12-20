# Recorded data and the `.mmr` replay format

## Source files (Tardis.dev)

This project uses the same public Tardis.dev pins as
[ml-signal-backtest](https://github.com/Rohankeshav/ml-signal-backtest) (P5):

| Field | Value |
|---|---|
| Exchange | `binance-futures` |
| Symbol | `ETHUSDT` (USD-M perpetual) |
| Days | 1st of each month in 2024 (12 UTC days) |
| Types | `book_snapshot_5`, `trades` |
| Pin | size + SHA-256 in `python/mmsim/manifest.py` |
| Dataset version | `tardis-binance-futures-ETHUSDT-2024-monthly-v1` |

URL shape:

`https://datasets.tardis.dev/v1/{exchange}/{data_type}/{YYYY}/{MM}/{DD}/{SYMBOL}.csv.gz`

### What the files contain

- **`book_snapshot_5`**: one row whenever any of the top 5 bid or ask levels changes. Each
  row has exchange time, receive time, and price/size for five bid and five ask levels.
- **`trades`**: one row per public trade, with aggressor side (`buy` / `sell`), price, size,
  and a trade id.

### What the files do **not** contain

- Individual resting order ids
- Cancel or modify messages for specific orders
- Queue position inside a price level
- Depth beyond five levels
- A guarantee that every trade id is present (P5 measured gaps on these days)

Snapshots are **not** an order-by-order L3 feed. Any reconstruction of a limit order book from
them is synthetic.

## Integer scaling

| Quantity | Scale | Example |
|---|---|---|
| Price | `price_decimals=2` (tick = 0.01 USDT) | `100.02` → `10002` ticks |
| Size | `quantity_scale=1000` | `1.5` ETH → `1500` lots |

Prices are parsed exactly (extra non-zero decimals are rejected). Sizes are rounded to lots
with half-away-from-zero because the CSV values are decimal renderings of exchange floats.

## `.mmr` replay format (this repo)

An `.mmr` file is the converter output. Times are integer microseconds since the Unix epoch
(UTC). Blank lines and `#` comments are ignored. Header keys may appear as `# key=value`.

```
# price_decimals=2
# quantity_scale=1000
# exchange=binance-futures
# symbol=ETHUSDT
S <ts_exchange> <ts_local> B <p1> <q1> ... <p5> <q5> A <p1> <q1> ... <p5> <q5>
T <ts_exchange> <ts_local> <trade_id> <B|S> <price_ticks> <quantity_lots>
```

- `S`: top-5 snapshot. Level 1 is best bid / best ask. Prices are ticks; sizes are lots.
- `T`: public trade. `B` means the aggressor bought (lifted the ask); `S` means sold.

Events are merged by `ts_exchange`. At equal exchange timestamps, trades are written before
snapshots. That ordering is an assumption for causality, not something the files prove.

## Bridge to the P4 message format

`SyntheticBookConverter` (C++) turns `.mmr` events into the P4 engine's `A` / `C` / `K`
messages:

- Each snapshot cancels the previous synthetic resting orders and adds one limit order per
  non-empty level.
- Each trade becomes a market order on the aggressor side.

That bridge exists so M1 can prove the pinned engine is linked and accepts converted bytes.
It is **not** a fill model. M2 rebuilds a `PublicBook` from snapshots and keeps our quotes on
the engine separately; see [WALKTHROUGH_M2.md](WALKTHROUGH_M2.md). Queue position, partial
fills of real resting orders, and fees belong to later milestones. Feeding those synthetic
`K` messages into the rebuilt book will not reproduce exchange trade prices; treat M1 engine
trades from this path as a wiring check only.

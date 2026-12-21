# M6 walkthrough: held-out evaluation and quoting-loop latency

M6 measures the M4 baseline and the M5 inventory strategy on the 12 pinned days. Losing money
after fees is reported as measured. Units below are tick-lot units unless marked USDT.
`USDT = units / 100000` because `price_decimals=2` and `quantity_scale=1000`.

The raw tool output is [results/m6_eval.txt](results/m6_eval.txt) and
[results/m6_quote_bench.txt](results/m6_quote_bench.txt).

## What changed before the measurement

Two simulator bugs would have made the evaluation disagree with the strategy:

- Baseline cancel-replace placed the new bid while the previous ask was still resting. A mid
  jump could match our bid against our own ask inside the engine, and that trade was not
  recorded as a fill. Both sides are now cancelled before either new quote is placed.
- Inventory refresh used `seen > 0`, so after the first fill every later trade reconsidered
  quotes. Refresh now happens on a snapshot, and on an event that produced a fill.

`mmsim_eval` uses that same replay loop as `mmsim_compare`. A test checks that the two agree
on the sample fixture.

## Split and defaults

| Split | Days |
|---|---|
| Tuning | 2024-01-01, 2024-02-01, 2024-03-01, 2024-04-01, 2024-05-01, 2024-06-01, 2024-07-01, 2024-08-01 |
| Held-out | 2024-09-01, 2024-10-01, 2024-11-01, 2024-12-01 |

Default spread is 10 ticks, the M4 default chosen before these runs. It was not selected from
the held-out days. Default max inventory is 1000 lots. Default kill switch is
`max_loss_units = 50000000`, which is 500 USDT. Maker fee is 200 ppm, the cited VIP 0 rate in
[FEES.md](FEES.md). No BNB discount and no liquidity rebate.

Each day starts flat. Inventory is not carried to the next month.

## Metric definitions

- Fill rate: fill count divided by accepted quote placements.
- Mean absolute inventory: sum of absolute inventory on every snapshot, divided by the
  snapshot count. Snapshots after a kill switch are included. The position stays open after
  quoting stops.
- Max drawdown: largest peak-to-trough drop of mark-to-market, sampled on snapshots. The
  table reports the worst day in the split, not the sum of daily drawdowns.
- Adverse selection: 10 snapshots after a fill. A buy is adverse when mid falls. A sell is
  adverse when mid rises. The mean uses fills that saw 10 later snapshots.
- Position limit: quoting stops adding at the limit. The last fill can still overshoot it.

## Held-out result, default settings

Held-out days, spread 10, max inventory 1000, fee 200 ppm, kill switch on.

| Strategy | MTM units | MTM USDT | Fees USDT | Fills | Killed days |
|---|---:|---:|---:|---:|---:|
| Baseline | -2380415707 | -23804.15707 | 16176.81894 | 325506 | 0 |
| Inventory | -186402726 | -1864.02726 | 1275.36487 | 25736 | 4 |

Both strategies lose money after fees. The inventory kill switch fired on all 4 held-out days,
so the inventory MTM is the result after quoting stopped, not a full-day quoting result.

Other held-out default figures:

| Strategy | Filled lots | Quote updates | Fill rate | Mean abs inventory | Adverse sum / count | Worst day drawdown USDT | Inventory range |
|---|---:|---:|---|---|---|---:|---|
| Baseline | 29500386 | 10275211 | 325506/10275211 | 3261590572/5585134 lots | 8522229/325505 ticks | 7823.22261 | -1099 to 1099 |
| Inventory | 2304608 | 52751 | 25736/52751 | 3053559536/5585134 lots | 753487/25736 ticks | 553.53065 | -1099 to 1099 |

## Tuning result, same defaults

| Strategy | MTM units | MTM USDT | Fees USDT | Fills | Killed days |
|---|---:|---:|---:|---:|---:|
| Baseline | -4607309599 | -46073.09599 | 31449.28891 | 523340 | 0 |
| Inventory | -399077452 | -3990.77452 | 2588.62358 | 45435 | 8 |

The kill switch fired on all 8 tuning days as well.

## Kill switch off

Same spread, inventory limit, and fee, with `max_loss_units = 1000000000000000000` so the
inventory strategy quotes for the whole day.

| Split | Strategy | MTM units | MTM USDT | Fees USDT | Fills | Killed days |
|---|---|---:|---:|---:|---:|---:|
| Tuning | Inventory | -23045374025 | -230453.74025 | 154525.07416 | 2613754 | 0 |
| Held-out | Inventory | -12706442020 | -127064.42020 | 85960.59217 | 1710788 | 0 |

Baseline does not use the kill switch. Its kill-off MTM matches the default baseline MTM on
both splits. Full-day inventory quoting loses more than the kill-switch runs.

## Fee sensitivity

Measured reruns at 0 ppm and 400 ppm, default spread and inventory limit, kill switch on.

| Split | Fee ppm | Baseline MTM USDT | Inventory MTM USDT | Inventory fills |
|---|---:|---:|---:|---:|
| Tuning | 0 | -14623.80708 | -4038.57181 | 136627 |
| Tuning | 200 | -46073.09599 | -3990.77452 | 45435 |
| Tuning | 400 | -77525.00311 | -4084.95273 | 27661 |
| Held-out | 0 | -7627.33813 | -1881.66408 | 75078 |
| Held-out | 200 | -23804.15707 | -1864.02726 | 25736 |
| Held-out | 400 | -39982.60730 | -2094.91013 | 15769 |

At 0 ppm the baseline fill count matches the 200 ppm run, and baseline MTM equals the
200 ppm MTM plus the 200 ppm fees. The 400 ppm baseline MTM is a rerun. It is not exactly
the 200 ppm MTM minus the 200 ppm fees, because each fill fee truncates toward zero.

Inventory fill counts change with the fee, because the kill switch uses after-fee
mark-to-market. Zero-fee inventory still loses on both splits, and the kill switch still
fired on every day.

## Spread and inventory-limit sensitivity

Fee 200 ppm, kill switch on. MTM is in USDT.

| Split | Spread | Max inventory | Baseline MTM | Inventory MTM | Inventory killed days |
|---|---:|---:|---:|---:|---:|
| Tuning | 4 | 1000 | -52409.52802 | -3981.18397 | 8 |
| Tuning | 10 | 1000 | -46073.09599 | -3990.77452 | 8 |
| Tuning | 20 | 1000 | -35485.59532 | -4029.39283 | 8 |
| Tuning | 10 | 500 | -41649.84807 | -4037.96079 | 8 |
| Tuning | 10 | 2000 | -48478.19461 | -4338.00696 | 8 |
| Held-out | 4 | 1000 | -27543.15755 | -1911.50146 | 4 |
| Held-out | 10 | 1000 | -23804.15707 | -1864.02726 | 4 |
| Held-out | 20 | 1000 | -17596.73512 | -1837.20840 | 4 |
| Held-out | 10 | 500 | -21415.15638 | -2058.51405 | 4 |
| Held-out | 10 | 2000 | -25191.09185 | -1798.81403 | 4 |

On both splits, a wider baseline spread loses less and still loses. Inventory MTM stays near
the kill threshold because the switch fired on every day in this table.

## Per-day default MTM

Spread 10, max inventory 1000, fee 200 ppm, kill switch on. MTM units.

| Day | Split | Baseline | Inventory | Inventory killed |
|---|---|---:|---:|---:|
| 2024-01-01 | tuning | -163269780 | -46211059 | 1 |
| 2024-02-01 | tuning | -225032191 | -51477428 | 1 |
| 2024-03-01 | tuning | -672463941 | -55448468 | 1 |
| 2024-04-01 | tuning | -742018526 | -52705893 | 1 |
| 2024-05-01 | tuning | -1350099602 | -46191161 | 1 |
| 2024-06-01 | tuning | -224992969 | -44919802 | 1 |
| 2024-07-01 | tuning | -357036652 | -48827181 | 1 |
| 2024-08-01 | tuning | -872395938 | -53296460 | 1 |
| 2024-09-01 | held-out | -427336887 | -49394497 | 1 |
| 2024-10-01 | held-out | -782322261 | -39586681 | 1 |
| 2024-11-01 | held-out | -544555570 | -47959640 | 1 |
| 2024-12-01 | held-out | -626200989 | -49461908 | 1 |

## Latency

Hardware: Intel(R) Xeon(R) Processor, 4 CPUs, KVM guest. Compiler: g++ 13.3.0. Build:
Release `-O3`, sanitizers off. The process was not pinned to a core.

`mmsim_quote_bench` times `inventory_quotes` on the snapshots of 2024-03-01 after the file is
loaded. The account stays flat. It does not time file I/O or the fill loop.

| Run | Snapshots | Quote loop ns | ns per snapshot | Checksum |
|---|---:|---:|---:|---:|
| 1 | 1424443 | 87421134 | 61.3722 | 971128840324 |
| 2 | 1424443 | 86803454 | 60.9385 | 971128840324 |

Full replay time, default settings, including fills and metrics:

| Split | Strategy | Events | Replay ns |
|---|---|---:|---:|
| Tuning | Baseline | 36550064 | 228514104281 |
| Tuning | Inventory | 36550064 | 31254925127 |
| Held-out | Baseline | 22470464 | 126515273566 |
| Held-out | Inventory | 22470464 | 18069912407 |

Baseline replay is slower because it cancel-replaces both quotes on every snapshot.

## How to run

```bash
CXX=g++ cmake --preset release
cmake --build --preset release -j
PYTHONPATH=python python3 -m mmsim.convert --day 2024-03-01 -o /tmp/2024-03-01.mmr
./build/release/mmsim_eval /tmp/2024-03-01.mmr
./build/release/mmsim_quote_bench /tmp/2024-03-01.mmr
```

Optional arguments: `spread_ticks`, `max_inventory_lots`, `max_loss_units`, `maker_fee_ppm`.

## Files

| Path | Role |
|---|---|
| `include/mmsim/eval.hpp`, `src/eval.cpp` | Evaluation wrapper around the strategy loop |
| `src/sim.cpp` | Shared replay, metrics, cancel-both refresh |
| `tools/eval_main.cpp` | `mmsim_eval` |
| `tools/quote_bench_main.cpp` | `mmsim_quote_bench` |
| `docs/results/m6_eval.txt` | Measured day output |
| `tests/eval_test.cpp` | Identity and agreement with the simulator |

## Interview questions

**Why report held-out days separately?**
Spread 10 was fixed before these runs. The held-out months are the check that the same
defaults were not chosen after seeing those days.

**Why did the inventory strategy stop near -500 USDT?**
The kill switch uses mark-to-market. After it cancels quotes, inventory is still open, so the
end-of-day mark can move past -500 USDT.

**Does a wider spread make the baseline profitable here?**
On these days, spread 20 loses less than spread 10 and still loses after the 200 ppm maker
fee. The zero-fee baseline rerun also loses on both splits.

**What does the quoting benchmark exclude?**
It times the quote decision on recorded snapshots. It does not time download, conversion,
queue updates, or fills.

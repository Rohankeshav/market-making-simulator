# Interview prep

Resume bullets below use only the measured M6 numbers. Held-out days are 2024-09-01,
2024-10-01, 2024-11-01, and 2024-12-01. Default settings: spread 10 ticks, max inventory
1000 lots, maker fee 200 ppm. USDT = tick-lot units / 100000.

## Resume bullets

- Built a C++20 market-making simulator on a pinned matching engine and replayed 12 monthly
  Binance USD-M ETHUSDT days of top-5 snapshots and trades.
- Measured held-out mark-to-market of -23804.15707 USDT for the symmetric baseline and
  -1864.02726 USDT for inventory-skew quoting with the kill switch on. Both lost money after
  the 200 ppm maker fee.
- The inventory kill switch fired on all 4 held-out days. With the kill switch off, held-out
  inventory mark-to-market was -127064.42020 USDT.
- Timed the inventory quoting decision on 1424443 snapshots from 2024-03-01 at 87421134 ns
  and 86803454 ns. Hardware: Intel Xeon, 4 CPUs, KVM, g++ 13.3.0, Release `-O3`.

## What to say about the result

The baseline cancel-replaced both quotes on every snapshot and lost more on the held-out
days. Inventory skew plus a 500 USDT kill switch lost less, and the switch fired on every
held-out day. That smaller loss is not a full-day quoting result. Leaving the kill switch off
made the held-out inventory loss larger.

A wider baseline spread lost less on both the tuning split and the held-out split, and still
lost. The zero-fee rerun also lost on both splits.

## Limits to volunteer

- Snapshots are top-5 aggregated depth, not an order-by-order feed.
- Queue position is a model. Our quotes were not on the historical book.
- A through-price fill is a counterfactual.
- Each day starts flat. The 12 days are the first of each month in 2024, not a continuous
  year.
- Latency was measured on one KVM guest and was not core-pinned.

## Where the numbers live

- [WALKTHROUGH_M6.md](WALKTHROUGH_M6.md)
- [results/m6_eval.txt](results/m6_eval.txt)
- [results/m6_quote_bench.txt](results/m6_quote_bench.txt)

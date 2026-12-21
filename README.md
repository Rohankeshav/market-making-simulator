# market-making-simulator

A C++20 market-making simulator that will quote a bid and an ask on top of
[Rohan's order-book matching engine](https://github.com/Rohankeshav/order-book), replaying
recorded Binance USD-M ETHUSDT data from Tardis.dev.

**Status: M7 of 7.** Property tests, sanitizer CI, plots of the measured evaluation, and
interview notes. Both strategies lose money after the cited maker fee on the held-out days.
Numbers and hardware are in [docs/WALKTHROUGH_M6.md](docs/WALKTHROUGH_M6.md).

## M1 decision: new repo, pinned P4 dependency

P7 is a **new repository** that fetches the P4 engine at commit
`cac0dde9a4d6709fc221e6bd3510c7d252977d47` (archive SHA-256
`09345774bfb56c3181c3c98beddb63e18ce9b353298fde40640eca35e2e6c406`). Extending the P4 repo
would mix a finished matching-engine portfolio piece with strategy code; a pin keeps the
engine version explicit. Details in [docs/WALKTHROUGH_M1.md](docs/WALKTHROUGH_M1.md).

## Data (not in git)

Same Tardis.dev pins as [ml-signal-backtest](https://github.com/Rohankeshav/ml-signal-backtest):
12 monthly days of `binance-futures` / `ETHUSDT` `book_snapshot_5` + `trades` in 2024, each
file pinned by size and SHA-256 in `python/mmsim/manifest.py`.

Snapshots are top-5 depth updates, **not** order-by-order messages. See
[docs/DATA.md](docs/DATA.md).

## Quick start

Requirements: CMake 3.25+, a C++20 compiler (GCC 13 / Clang 18), Python 3.12+. GoogleTest and
the order-book engine are downloaded at configure time (pinned URL + SHA-256).

```bash
git clone https://github.com/Rohankeshav/market-making-simulator
cd market-making-simulator

# Debug: ASan + UBSan, warnings as errors
# Set CXX on the first configure if needed, e.g. CXX=g++ cmake --preset debug
cmake --preset debug
cmake --build --preset debug -j
ctest --preset debug

# Release
cmake --preset release
cmake --build --preset release -j
ctest --preset release

# Python unit tests (fixtures and committed M6 output; does not download the ~0.8 GB dataset)
PYTHONPATH=python python3 -m pytest -q tests/test_manifest.py tests/test_download.py tests/test_convert.py tests/test_analyze.py
```

### Download one pinned day and convert

```bash
PYTHONPATH=python python3 -m mmsim.download --days 2024-03-01
PYTHONPATH=python python3 -m mmsim.convert --day 2024-03-01 -o /tmp/2024-03-01.mmr

# Bridge to P4 message lines / smoke-replay through the pinned engine
./build/debug/mmsim_mmr_to_messages /tmp/2024-03-01.mmr | head
./build/debug/mmsim_replay_mmr /tmp/2024-03-01.mmr
```

Or convert the tiny fixtures (no download):

```bash
PYTHONPATH=python python3 -m mmsim.convert \
  --book tests/fixtures/book_snapshot_5.csv \
  --trades tests/fixtures/trades.csv \
  -o /tmp/sample.mmr
./build/debug/mmsim_replay_mmr /tmp/sample.mmr
./build/debug/mmsim_replay_market /tmp/sample.mmr
./build/debug/mmsim_run_baseline /tmp/sample.mmr
./build/debug/mmsim_compare /tmp/sample.mmr
./build/debug/mmsim_eval /tmp/sample.mmr
```

### Held-out result

Default spread 10 ticks, max inventory 1000 lots, maker fee 200 ppm, kill switch at
50000000 units (500 USDT). Held-out days are 2024-09-01, 2024-10-01, 2024-11-01, and
2024-12-01. USDT = tick-lot units / 100000.

| Strategy | Held-out MTM USDT | Fees USDT | Fills | Kill-switch days |
|---|---:|---:|---:|---:|
| Baseline | -23804.15707 | 16176.81894 | 325506 | 0 |
| Inventory, kill switch on | -1864.02726 | 1275.36487 | 25736 | 4 |
| Inventory, kill switch off | -127064.42020 | 85960.59217 | 1710788 | 0 |

The kill switch fired on every held-out inventory day. Full-day inventory quoting, with the
kill switch off, lost more. Tuning-day totals, sensitivity runs, and latency are in the M6
walkthrough. The quoting loop on 2024-03-01 took 87421134 ns and 86803454 ns for 1424443
snapshots on an Intel Xeon, 4 CPUs, KVM, g++ 13.3.0, Release `-O3`.

![Default mark-to-market by day](docs/results/m6_mtm_by_day.svg)

![Inventory mark-to-market by day](docs/results/m6_inventory_mtm_by_day.svg)

![Mean absolute inventory by day](docs/results/m6_inventory_by_day.svg)

## What is in the repo

| Path | What it is |
|---|---|
| `cmake/FetchOrderBook.cmake` | Pinned fetch of the P4 engine |
| `include/mmsim/`, `src/` | `.mmr` parser, M1 engine bridge, public book, exchange view |
| `tools/` | converters, replay tools, `mmsim_run_baseline`, `mmsim_eval`, `mmsim_quote_bench` |
| `python/mmsim/` | Manifest, download, Tardis → `.mmr` converter |
| `tests/` | GoogleTest + pytest; fixtures under `tests/fixtures/` |
| `docs/DATA.md` | Data format and limits |
| `docs/results/` | Measured M6 evaluation output |
| `docs/WALKTHROUGH_M1.md` … `docs/WALKTHROUGH_M7.md`, `docs/FEES.md`, `docs/INTERVIEW_PREP.md` | Design notes, fee source, interview prep |

## Roadmap

- [x] **M1** Repo skeleton, P4 engine at a pinned commit, pinned data download, converter, tests
- [x] **M2** Market replay and simulated exchange view (queue position for our quotes)
- [x] **M3** Fill model, partial fills, maker fees/rebates with cited schedule
- [x] **M4** Baseline symmetric quotes, inventory, cash and mark-to-market PnL
- [x] **M5** Inventory-aware quoting and risk controls; compare with baseline
- [x] **M6** Evaluation on held-out days; quoting-loop latency with hardware stated
- [x] **M7** Property tests, sanitizers in CI, Python plots, interview prep with measured numbers

Honest measurement: a strategy that loses money after fees is an acceptable result and is
reported as measured. No invented or rounded-up numbers. See
[docs/INTERVIEW_PREP.md](docs/INTERVIEW_PREP.md).

## License

MIT

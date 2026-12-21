# market-making-simulator

A C++20 market-making simulator that will quote a bid and an ask on top of
[Rohan's order-book matching engine](https://github.com/Rohankeshav/order-book), replaying
recorded Binance USD-M ETHUSDT data from Tardis.dev.

**Status: M5 of 7.** Inventory-skew quoting, kill switch, and refresh-if-changed quotes,
compared with the M4 baseline. Evaluation on held-out days is M6.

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

# Python unit tests (fixtures only; does not download the ~0.8 GB dataset)
PYTHONPATH=python python3 -m pytest -q tests/test_manifest.py tests/test_download.py tests/test_convert.py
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
```

## What is in the repo

| Path | What it is |
|---|---|
| `cmake/FetchOrderBook.cmake` | Pinned fetch of the P4 engine |
| `include/mmsim/`, `src/` | `.mmr` parser, M1 engine bridge, public book, exchange view |
| `tools/` | converters, replay tools, `mmsim_run_baseline` |
| `python/mmsim/` | Manifest, download, Tardis → `.mmr` converter |
| `tests/` | GoogleTest + pytest; fixtures under `tests/fixtures/` |
| `docs/DATA.md` | Data format and limits |
| `docs/WALKTHROUGH_M1.md` … `docs/WALKTHROUGH_M5.md`, `docs/FEES.md` | Design notes and fee source |

## Roadmap

- [x] **M1** Repo skeleton, P4 engine at a pinned commit, pinned data download, converter, tests
- [x] **M2** Market replay and simulated exchange view (queue position for our quotes)
- [x] **M3** Fill model, partial fills, maker fees/rebates with cited schedule
- [x] **M4** Baseline symmetric quotes, inventory, cash and mark-to-market PnL
- [x] **M5** Inventory-aware quoting and risk controls; compare with baseline
- [ ] **M6** Evaluation on held-out days; quoting-loop latency with hardware stated
- [ ] **M7** Property tests, sanitizers in CI, Python plots, interview prep with measured numbers

Honest measurement: a strategy that loses money after fees is an acceptable result and will be
reported as measured. No invented or rounded-up numbers.

## License

MIT

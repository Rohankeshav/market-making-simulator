# M1 walkthrough: skeleton, pinned engine, pinned data, converter

Read this next to the code. M1 does not quote, fill, or report PnL. It fixes **which engine
commit** and **which data bytes** later milestones will use, and it turns those bytes into a
documented replay format with tests.

## Decision: new repo depending on P4, not an extension of P4

The brief asked whether to vendor/fetch the P4 engine at a pinned commit or extend the P4
repo. M1 uses a **new repo** that fetches
[order-book](https://github.com/Rohankeshav/order-book) at commit
`cac0dde9a4d6709fc221e6bd3510c7d252977d47` (tarball SHA-256
`09345774bfb56c3181c3c98beddb63e18ce9b353298fde40640eca35e2e6c406`).

Why:

- P4 is a finished matching-engine portfolio piece. Extending it would mix engine internals
  with strategy/simulation code and blur what each repo proves in interviews.
- A pin makes the engine version explicit and reviewable. CMake `FetchContent` with URL +
  SHA-256 fails configure if the archive changes.
- Alternatives considered: git submodule (also fine; FetchContent avoids an extra clone step
  for contributors who only build this repo); copying sources into `third_party/` (forks the
  engine silently and drifts).

## Files

### Build

| Path | Role |
|---|---|
| `CMakeLists.txt` | `mmsim_core`, tools, tests; C++20 |
| `CMakePresets.json` | `debug` (ASan/UBSan, `-Werror`) and `release` (`-O3`) |
| `cmake/FetchOrderBook.cmake` | Downloads the pinned engine; disables its tests/tools |
| `cmake/MmCompilerWarnings.cmake`, `cmake/MmSanitizers.cmake` | Same discipline as P4 (namespaced so the engine's cmake modules still resolve) |

### Replay format and bridge

| Path | Role |
|---|---|
| `include/mmsim/mmr.hpp`, `src/mmr.cpp` | Parse/format `.mmr` |
| `include/mmsim/convert.hpp`, `src/convert.cpp` | `.mmr` → P4 `Message` list (synthetic book) |
| `tools/mmr_to_messages_main.cpp` | Print P4 message lines |
| `tools/replay_mmr_main.cpp` | Convert + `orderbook::replay` smoke binary |

### Data

| Path | Role |
|---|---|
| `python/mmsim/manifest.py` | 24 pinned files (size + SHA-256), scales |
| `python/mmsim/download.py` | Stream download; rename only after hash matches |
| `python/mmsim/convert.py` | Tardis CSV → `.mmr` |
| `docs/DATA.md` | What the data is and is not |
| `tests/fixtures/` | Tiny CSVs + expected `.mmr` (no real multi-MB files in git) |

### Tests and CI

| Path | Role |
|---|---|
| `tests/mmr_test.cpp` | Parse, round-trip, reject bad lines |
| `tests/convert_test.cpp` | Synthetic snapshot/trade → messages |
| `tests/engine_wire_test.cpp` | Pinned `MatchingEngine` accepts converted messages |
| `tests/test_*.py` | Manifest, local HTTP download, CSV→MMR |
| `.github/workflows/ci.yml` | Debug+sanitizers and Release; pytest on fixtures only |

## Design choices and alternatives

**Why `.mmr` instead of only P4 message files?**  
P4 messages have no timestamps and no notion of a top-of-book snapshot. M2 needs times and
snapshot structure to place the simulator's own quotes. `.mmr` keeps that information.
Converting to `A`/`C`/`K` is a separate, lossy bridge for engine wiring.

**Why synthetic one-order-per-level?**  
Snapshots do not name resting orders. Alternatives: (1) do not bridge to the engine until M2
(worse: M1 would not prove the pin works); (2) invent many small child orders per level
(implies a fake queue). One order per level is the simplest honest reconstruction.

**Why reuse P5's hashes?**  
Same bytes as the ML backtest means inventory/PnL work later can be discussed against the
same sessions P5 already summarized. If Tardis regenerates a file, both repos must re-pin.

**Why round sizes but exact prices?**  
ETHUSDT prices are a 0.01 tick. Sizes in the CSV are not a clean fixed decimal for every
row; rejecting them would drop real trades. The quantity scale is documented so lots stay
interpretable.

## Likely interview questions

**Why not commit the CSVs?**  
About 0.8 GB, and they are not this repository's to redistribute. The manifest re-fetches
the same bytes.

**Does replaying `.mmr` through the matching engine reproduce the exchange?**  
No. The synthetic book has unknown queue position, five levels only, and market orders from
the trade tape do not target the resting orders that actually filled on Binance. M1 proves
format + wiring. Fills and fees are later milestones.

**Why FetchContent instead of adding the engine as a submodule?**  
Either pins a commit. FetchContent stores the pin next to the hash in CMake and needs no
`git submodule update`. A submodule is a reasonable alternative if you prefer the engine
checkout to be visible as a directory.

**What is `quantity_scale=1000`?**  
`1.0` ETH becomes `1000` integer lots for the P4 `Quantity` type, which is an `int64`
count, not a float.

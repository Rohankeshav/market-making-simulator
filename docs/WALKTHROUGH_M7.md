# M7 walkthrough: property tests, sanitizers, plots, interview prep

M7 checks the accounting identities, keeps sanitizers in CI, plots the measured M6 output, and
records interview notes that use only those measurements.

## Property tests

`tests/property_account_test.cpp` applies 5000 randomized fills from a fixed seed. After every
fill it checks:

- `inventory = bought - sold`
- cash equals the signed notionals minus fees
- fees equal the sum of fill fees
- `mtm = cash + inventory * mark`

A second test replays the sample fixture through both strategies and checks the same
mark-to-market identity on the result.

## Sanitizers

The Debug preset builds with ASan and UBSan and treats warnings as errors. GitHub Actions runs
that Debug build and `ctest` on every pull request. Release stays without sanitizers so the
quoting-loop timing is not measuring sanitizer overhead.

## Plots

```bash
python3 -m pip install --user matplotlib
PYTHONPATH=python python3 -m mmsim.analyze
```

The script reads `docs/results/m6_eval.txt` and writes:

- `docs/results/m6_mtm_by_day.svg`
- `docs/results/m6_inventory_mtm_by_day.svg`
- `docs/results/m6_inventory_by_day.svg`

`tests/test_analyze.py` checks that the held-out sums in that file match the published M6
totals. CI runs that test. CI does not regenerate the plots.

## Files

| Path | Role |
|---|---|
| `tests/property_account_test.cpp` | Randomized accounting identities |
| `python/mmsim/analyze.py` | Held-out sums and plots |
| `tests/test_analyze.py` | Published held-out totals |
| `docs/INTERVIEW_PREP.md` | Resume bullets from measured numbers |
| `.github/workflows/ci.yml` | Debug sanitizers, Release tests, Python tests |

## Interview questions

**What identity does the property test protect?**
Mark-to-market is cash plus inventory times the mark, and inventory is bought lots minus sold
lots. Fees are already inside cash.

**Why is the random seed fixed?**
A failing case has to be reproducible. The seed is part of the test.

**Why not plot from a fresh replay in CI?**
The full dataset is not in git. The plots come from the committed M6 tool output.

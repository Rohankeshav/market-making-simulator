from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "python"))

from mmsim.analyze import held_out_totals, parse_eval  # noqa: E402


def test_held_out_totals_match_the_published_m6_sums():
    rows = parse_eval(Path(__file__).resolve().parents[1] / "docs/results/m6_eval.txt")
    baseline = held_out_totals(rows, "baseline")
    inventory = held_out_totals(rows, "inventory")
    assert baseline == {
        "days": 4,
        "mtm_units": -2380415707,
        "fees_units": 1617681894,
        "fills": 325506,
        "killed": 0,
    }
    assert inventory == {
        "days": 4,
        "mtm_units": -186402726,
        "fees_units": 127536487,
        "fills": 25736,
        "killed": 4,
    }

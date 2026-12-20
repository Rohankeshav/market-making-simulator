"""Plot measured M6 evaluation output.

Reads the committed tool output in docs/results/m6_eval.txt. It does not download
market data and it does not invent missing days.

Usage:
    PYTHONPATH=python python3 -m mmsim.analyze
"""

from __future__ import annotations

import argparse
import re
from pathlib import Path

UNIT = 100_000  # price_decimals=2, quantity_scale=1000
DEFAULT = ("10", "1000", "default", "200")
HOLD_START = "2024-09-01"

KV = re.compile(r"(\w+)=([^\s]+)")


def parse_eval(path: Path) -> list[dict[str, str]]:
    rows: list[dict[str, str]] = []
    header: dict[str, str] | None = None
    for line in path.read_text().splitlines():
        if line.startswith("DAY "):
            parts = line.split()
            header = {
                "day": parts[1],
                "spread": parts[3],
                "maxinv": parts[5],
                "maxloss": parts[7],
                "fee": parts[9],
            }
        elif line.startswith("strategy=") and header is not None:
            row = dict(KV.findall(line))
            row.update(header)
            rows.append(row)
    return rows


def default_rows(rows: list[dict[str, str]], strategy: str) -> list[dict[str, str]]:
    chosen = [
        row
        for row in rows
        if row["strategy"] == strategy
        and (row["spread"], row["maxinv"], row["maxloss"], row["fee"]) == DEFAULT
    ]
    return sorted(chosen, key=lambda row: row["day"])


def usdt(units: int) -> float:
    return units / UNIT


def write_plots(rows: list[dict[str, str]], out_dir: Path) -> None:
    import matplotlib

    matplotlib.use("Agg")
    import matplotlib.pyplot as plt

    out_dir.mkdir(parents=True, exist_ok=True)
    baseline = default_rows(rows, "baseline")
    inventory = default_rows(rows, "inventory")
    if len(baseline) != 12 or len(inventory) != 12:
        raise SystemExit(f"expected 12 default days, got {len(baseline)} baseline and {len(inventory)} inventory")

    days = [row["day"][5:] for row in baseline]
    fig, ax = plt.subplots(figsize=(9, 4.5))
    ax.axhline(0, color="black", linewidth=0.8)
    ax.plot(days, [usdt(int(row["mtm_units"])) for row in baseline], marker="o", label="baseline")
    ax.plot(days, [usdt(int(row["mtm_units"])) for row in inventory], marker="o", label="inventory")
    ax.axvline(7.5, color="gray", linestyle="--", linewidth=0.8)
    ax.set_title("Default mark-to-market by day")
    ax.set_xlabel("2024 day, held-out starts at 09-01")
    ax.set_ylabel("MTM USDT")
    ax.legend()
    fig.tight_layout()
    fig.savefig(out_dir / "m6_mtm_by_day.svg")
    plt.close(fig)

    fig, ax = plt.subplots(figsize=(9, 4.5))
    ax.plot(
        days,
        [int(row["inventory_sum_abs"]) / int(row["inventory_samples"]) for row in baseline],
        marker="o",
        label="baseline",
    )
    ax.plot(
        days,
        [int(row["inventory_sum_abs"]) / int(row["inventory_samples"]) for row in inventory],
        marker="o",
        label="inventory",
    )
    ax.axvline(7.5, color="gray", linestyle="--", linewidth=0.8)
    ax.set_title("Mean absolute inventory by day")
    ax.set_xlabel("2024 day, held-out starts at 09-01")
    ax.set_ylabel("lots")
    ax.legend()
    fig.tight_layout()
    fig.savefig(out_dir / "m6_inventory_by_day.svg")
    plt.close(fig)

    fig, ax = plt.subplots(figsize=(9, 4.5))
    ax.axhline(0, color="black", linewidth=0.8)
    ax.plot(days, [usdt(int(row["mtm_units"])) for row in inventory], marker="o", color="#ff7f0e")
    ax.axvline(7.5, color="gray", linestyle="--", linewidth=0.8)
    ax.set_title("Inventory mark-to-market by day, kill switch on")
    ax.set_xlabel("2024 day, held-out starts at 09-01")
    ax.set_ylabel("MTM USDT")
    fig.tight_layout()
    fig.savefig(out_dir / "m6_inventory_mtm_by_day.svg")
    plt.close(fig)


def held_out_totals(rows: list[dict[str, str]], strategy: str) -> dict[str, int]:
    chosen = [row for row in default_rows(rows, strategy) if row["day"] >= HOLD_START]
    return {
        "days": len(chosen),
        "mtm_units": sum(int(row["mtm_units"]) for row in chosen),
        "fees_units": sum(int(row["fees_units"]) for row in chosen),
        "fills": sum(int(row["fills"]) for row in chosen),
        "killed": sum(int(row["killed"]) for row in chosen),
    }


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--input", type=Path, default=Path("docs/results/m6_eval.txt"))
    parser.add_argument("--out-dir", type=Path, default=Path("docs/results"))
    args = parser.parse_args()
    rows = parse_eval(args.input)
    for strategy in ("baseline", "inventory"):
        totals = held_out_totals(rows, strategy)
        print(
            f"held-out {strategy} days={totals['days']} mtm_units={totals['mtm_units']} "
            f"fees_units={totals['fees_units']} fills={totals['fills']} killed={totals['killed']}"
        )
    write_plots(rows, args.out_dir)
    print(f"wrote plots in {args.out_dir}")


if __name__ == "__main__":
    main()

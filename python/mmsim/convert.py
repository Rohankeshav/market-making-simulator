"""Convert pinned Tardis book snapshots and trades into the `.mmr` replay format.

The MMR format keeps integer ticks and lots, both timestamps, and event order. It is the
input M2 will rebuild a book from. It is *not* an order-by-order exchange feed: see
docs/DATA.md.
"""

from __future__ import annotations

import argparse
import csv
import datetime as dt
import gzip
import math
import sys
from dataclasses import dataclass
from pathlib import Path

from mmsim.download import DEFAULT_DATA_DIR, ChecksumMismatchError, is_verified
from mmsim.manifest import EXCHANGE, PRICE_DECIMALS, QUANTITY_SCALE, SYMBOL, find_pinned

BOOK_LEVELS = 5


@dataclass(frozen=True)
class SnapshotRow:
    ts_exchange: int
    ts_local: int
    bids: tuple[tuple[int, int], ...]  # (price_ticks, qty_lots) best-first
    asks: tuple[tuple[int, int], ...]


@dataclass(frozen=True)
class TradeRow:
    ts_exchange: int
    ts_local: int
    trade_id: int
    side: str  # "B" or "S"
    price_ticks: int
    quantity_lots: int


class ConvertError(ValueError):
    """Input CSV could not be converted into a valid MMR event."""


def price_to_ticks(text: str, decimals: int = PRICE_DECIMALS) -> int:
    """Exact decimal string -> integer ticks. Rejects values that would need rounding."""
    text = text.strip()
    if not text or text[0] in "+ ":
        raise ConvertError(f"invalid price {text!r}")
    negative = text[0] == "-"
    if negative:
        text = text[1:]
    if "." in text:
        whole, frac = text.split(".", 1)
    else:
        whole, frac = text, ""
    if not whole.isdigit() or (frac and not frac.isdigit()):
        raise ConvertError(f"invalid price {text!r}")
    if len(frac) > decimals:
        if any(ch != "0" for ch in frac[decimals:]):
            raise ConvertError(f"price {text!r} has more than {decimals} decimals")
        frac = frac[:decimals]
    frac = frac.ljust(decimals, "0")
    ticks = int(whole) * (10**decimals) + (int(frac) if frac else 0)
    return -ticks if negative else ticks


def size_to_lots(text: str, scale: int = QUANTITY_SCALE) -> int:
    """Convert a decimal size to integer lots using round-half-away-from-zero.

    Tardis sizes are binary floating values written as decimals in CSV. Exact tick-style
    parsing would reject many real rows, so size uses rounding and the scale is documented.
    """
    value = float(text)
    if not math.isfinite(value) or value < 0:
        raise ConvertError(f"invalid size {text!r}")
    lots = int(math.copysign(math.floor(abs(value) * scale + 0.5), value if value != 0 else 1))
    if lots <= 0:
        raise ConvertError(f"size {text!r} rounds to non-positive lots with scale {scale}")
    return lots


def _open_text(path: Path):
    if path.suffix == ".gz" or path.name.endswith(".csv.gz"):
        return gzip.open(path, "rt", newline="")
    return path.open("rt", newline="")


def read_book_rows(path: Path) -> list[SnapshotRow]:
    rows: list[SnapshotRow] = []
    with _open_text(path) as f:
        reader = csv.DictReader(f)
        expected = [
            "exchange",
            "symbol",
            "timestamp",
            "local_timestamp",
            *[
                name
                for i in range(BOOK_LEVELS)
                for name in (
                    f"asks[{i}].price",
                    f"asks[{i}].amount",
                    f"bids[{i}].price",
                    f"bids[{i}].amount",
                )
            ],
        ]
        if reader.fieldnames != expected:
            raise ConvertError(
                f"{path}: unexpected header.\n  got:      {reader.fieldnames}\n  expected: {expected}"
            )
        for line_no, raw in enumerate(reader, start=2):
            if raw["exchange"] != EXCHANGE or raw["symbol"] != SYMBOL:
                raise ConvertError(
                    f"{path}:{line_no}: expected {EXCHANGE}/{SYMBOL}, "
                    f"got {raw['exchange']}/{raw['symbol']}"
                )
            bids = tuple(
                (
                    price_to_ticks(raw[f"bids[{i}].price"]),
                    size_to_lots(raw[f"bids[{i}].amount"]),
                )
                for i in range(BOOK_LEVELS)
            )
            asks = tuple(
                (
                    price_to_ticks(raw[f"asks[{i}].price"]),
                    size_to_lots(raw[f"asks[{i}].amount"]),
                )
                for i in range(BOOK_LEVELS)
            )
            rows.append(
                SnapshotRow(
                    ts_exchange=int(raw["timestamp"]),
                    ts_local=int(raw["local_timestamp"]),
                    bids=bids,
                    asks=asks,
                )
            )
    return rows


def read_trade_rows(path: Path) -> list[TradeRow]:
    rows: list[TradeRow] = []
    with _open_text(path) as f:
        reader = csv.DictReader(f)
        expected = [
            "exchange",
            "symbol",
            "timestamp",
            "local_timestamp",
            "id",
            "side",
            "price",
            "amount",
        ]
        if reader.fieldnames != expected:
            raise ConvertError(
                f"{path}: unexpected header.\n  got:      {reader.fieldnames}\n  expected: {expected}"
            )
        for line_no, raw in enumerate(reader, start=2):
            if raw["exchange"] != EXCHANGE or raw["symbol"] != SYMBOL:
                raise ConvertError(
                    f"{path}:{line_no}: expected {EXCHANGE}/{SYMBOL}, "
                    f"got {raw['exchange']}/{raw['symbol']}"
                )
            side_raw = raw["side"].strip().lower()
            if side_raw == "buy":
                side = "B"
            elif side_raw == "sell":
                side = "S"
            else:
                raise ConvertError(f"{path}:{line_no}: unknown side {raw['side']!r}")
            rows.append(
                TradeRow(
                    ts_exchange=int(raw["timestamp"]),
                    ts_local=int(raw["local_timestamp"]),
                    trade_id=int(raw["id"]),
                    side=side,
                    price_ticks=price_to_ticks(raw["price"]),
                    quantity_lots=size_to_lots(raw["amount"]),
                )
            )
    return rows


def merge_events(
    books: list[SnapshotRow], trades: list[TradeRow]
) -> list[SnapshotRow | TradeRow]:
    """Merge by exchange time. At equal timestamps, trades come before snapshots.

    A trade is the aggressor event; the next snapshot is the book after that trade (and any
    other updates). Putting trades first at a tied timestamp is the less-wrong default for
    reconstructing causality from these two feeds. It is still an assumption, not a fact the
    files prove.
    """
    events: list[tuple[int, int, int, SnapshotRow | TradeRow]] = []
    for i, book in enumerate(books):
        # kind 1 = snapshot
        events.append((book.ts_exchange, 1, i, book))
    for i, trade in enumerate(trades):
        # kind 0 = trade (sorts before snapshot)
        events.append((trade.ts_exchange, 0, i, trade))
    events.sort(key=lambda item: (item[0], item[1], item[2]))
    return [item[3] for item in events]


def format_mmr(events: list[SnapshotRow | TradeRow]) -> str:
    lines = [
        "# market-making-simulator replay format v1",
        f"# price_decimals={PRICE_DECIMALS}",
        f"# quantity_scale={QUANTITY_SCALE}",
        f"# exchange={EXCHANGE}",
        f"# symbol={SYMBOL}",
        "# times are integer microseconds since Unix epoch (UTC)",
        "# S = top-5 snapshot; T = public trade (aggressor side)",
    ]
    for event in events:
        if isinstance(event, SnapshotRow):
            bid_parts = " ".join(f"{px} {qty}" for px, qty in event.bids)
            ask_parts = " ".join(f"{px} {qty}" for px, qty in event.asks)
            lines.append(
                f"S {event.ts_exchange} {event.ts_local} B {bid_parts} A {ask_parts}"
            )
        else:
            lines.append(
                f"T {event.ts_exchange} {event.ts_local} {event.trade_id} "
                f"{event.side} {event.price_ticks} {event.quantity_lots}"
            )
    lines.append("")
    return "\n".join(lines)


def convert_files(book_path: Path, trades_path: Path) -> str:
    return format_mmr(merge_events(read_book_rows(book_path), read_trade_rows(trades_path)))


def convert_day(day: dt.date, data_dir: Path = DEFAULT_DATA_DIR) -> str:
    book_pin = find_pinned("book_snapshot_5", day)
    trade_pin = find_pinned("trades", day)
    book_path = Path(data_dir) / book_pin.relative_path
    trade_path = Path(data_dir) / trade_pin.relative_path
    for path, pin in ((book_path, book_pin), (trade_path, trade_pin)):
        if not path.exists():
            raise FileNotFoundError(
                f"{path} not found. Run `python3 -m mmsim.download --days {day.isoformat()}` first."
            )
        if not is_verified(path, pin):
            raise ChecksumMismatchError(
                f"{path} does not match the pinned size/SHA-256. "
                f"Re-run `python3 -m mmsim.download --days {day.isoformat()}`."
            )
    return convert_files(book_path, trade_path)


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        description="Convert Tardis book_snapshot_5 + trades CSVs into an .mmr replay file."
    )
    parser.add_argument("--book", type=Path, help="path to a book_snapshot_5 CSV (.csv or .csv.gz)")
    parser.add_argument("--trades", type=Path, help="path to a trades CSV (.csv or .csv.gz)")
    parser.add_argument(
        "--day",
        type=dt.date.fromisoformat,
        help="pinned day to convert from --data-dir (alternative to --book/--trades)",
    )
    parser.add_argument("--data-dir", type=Path, default=DEFAULT_DATA_DIR)
    parser.add_argument("-o", "--output", type=Path, required=True, help="output .mmr path")
    args = parser.parse_args(argv)

    if args.day is not None:
        text = convert_day(args.day, args.data_dir)
    elif args.book is not None and args.trades is not None:
        text = convert_files(args.book, args.trades)
    else:
        parser.error("provide either --day or both --book and --trades")

    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text(text, encoding="utf-8")
    print(f"wrote {args.output} ({args.output.stat().st_size} bytes)")
    return 0


if __name__ == "__main__":
    sys.exit(main())

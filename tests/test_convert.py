import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "python"))

from mmsim.convert import (  # noqa: E402
    ConvertError,
    convert_files,
    merge_events,
    price_to_ticks,
    read_book_rows,
    read_trade_rows,
    size_to_lots,
)

FIXTURES = Path(__file__).resolve().parent / "fixtures"


def test_price_to_ticks_exact():
    assert price_to_ticks("100.02") == 10002
    assert price_to_ticks("100.00") == 10000
    assert price_to_ticks("99.99") == 9999


def test_price_to_ticks_rejects_extra_precision():
    try:
        price_to_ticks("100.025")
    except ConvertError:
        pass
    else:
        raise AssertionError("expected ConvertError")


def test_size_to_lots_rounds():
    assert size_to_lots("1.5") == 1500
    assert size_to_lots("0.25") == 250
    assert size_to_lots("0.001") == 1


def test_convert_fixtures_match_committed_mmr(tmp_path):
    text = convert_files(FIXTURES / "book_snapshot_5.csv", FIXTURES / "trades.csv")
    expected = (FIXTURES / "sample.mmr").read_text(encoding="utf-8")
    # Compare event lines only; header comment wording may differ slightly.
    got_events = [line for line in text.splitlines() if line and not line.startswith("#")]
    exp_events = [line for line in expected.splitlines() if line and not line.startswith("#")]
    assert got_events == exp_events


def test_merge_puts_trades_before_snapshots_at_same_exchange_time():
    books = read_book_rows(FIXTURES / "book_snapshot_5.csv")
    trades = read_trade_rows(FIXTURES / "trades.csv")
    merged = merge_events(books, trades)
    # First two events are the early trades before any snapshot.
    assert getattr(merged[0], "trade_id") == 1001
    assert getattr(merged[1], "trade_id") == 1002
    assert hasattr(merged[2], "bids")

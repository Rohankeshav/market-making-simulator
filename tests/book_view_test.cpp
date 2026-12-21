#include <gtest/gtest.h>

#include "mmsim/book_view.hpp"

namespace {

mmsim::SnapshotEvent make_snap() {
    mmsim::SnapshotEvent snap;
    snap.bids[0] = {10000, 2000};
    snap.bids[1] = {9990, 400};
    snap.asks[0] = {10010, 1500};
    snap.asks[1] = {10020, 300};
    return snap;
}

TEST(PublicBookTest, SnapshotSetsBestAndMid) {
    mmsim::PublicBook book;
    EXPECT_FALSE(book.has_snapshot());
    book.apply_snapshot(make_snap());
    ASSERT_TRUE(book.best_bid_ticks().has_value());
    ASSERT_TRUE(book.best_ask_ticks().has_value());
    EXPECT_EQ(*book.best_bid_ticks(), 10000);
    EXPECT_EQ(*book.best_ask_ticks(), 10010);
    EXPECT_EQ(*book.mid_ticks(), 10005);
    EXPECT_EQ(book.quantity_at('B', 10000), 2000);
    EXPECT_EQ(book.quantity_at('S', 10010), 1500);
    EXPECT_EQ(book.quantity_at('B', 10010), 0);
}

TEST(PublicBookTest, SellTradeReducesBidSize) {
    mmsim::PublicBook book;
    book.apply_snapshot(make_snap());
    mmsim::TradeEvent trade;
    trade.side = 'S';
    trade.price_ticks = 10000;
    trade.quantity_lots = 500;
    book.apply_trade(trade);
    EXPECT_EQ(book.quantity_at('B', 10000), 1500);
}

TEST(PublicBookTest, BuyTradeReducesAskSizeAndClampsAtZero) {
    mmsim::PublicBook book;
    book.apply_snapshot(make_snap());
    mmsim::TradeEvent trade;
    trade.side = 'B';
    trade.price_ticks = 10010;
    trade.quantity_lots = 2000;
    book.apply_trade(trade);
    EXPECT_EQ(book.quantity_at('S', 10010), 0);
}

}  // namespace

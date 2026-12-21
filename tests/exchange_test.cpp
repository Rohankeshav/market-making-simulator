#include <string>

#include <gtest/gtest.h>

#include "mmsim/exchange.hpp"
#include "mmsim/mmr.hpp"

namespace {

mmsim::SnapshotEvent make_snap() {
    mmsim::SnapshotEvent snap;
    snap.ts_exchange = 1;
    snap.ts_local = 2;
    snap.bids[0] = {10000, 2000};
    snap.asks[0] = {10010, 1500};
    return snap;
}

TEST(ExchangeTest, QuoteJoinsBackOfDisplayedSize) {
    mmsim::SimulatedExchange ex;
    ex.apply(make_snap());

    const auto placed = ex.place_bid(10000, 100);
    ASSERT_TRUE(placed.accepted) << placed.reason;
    EXPECT_EQ(ex.bid_quote().qty_ahead, 2000);
    EXPECT_TRUE(ex.our_engine().book().contains(orderbook::OrderId{ex.bid_quote().order_id}));
}

TEST(ExchangeTest, QuoteInsideSpreadIsAlone) {
    mmsim::SimulatedExchange ex;
    ex.apply(make_snap());

    const auto placed = ex.place_bid(10005, 100);
    ASSERT_TRUE(placed.accepted) << placed.reason;
    EXPECT_EQ(ex.bid_quote().qty_ahead, 0);
}

TEST(ExchangeTest, CrossingQuoteIsRejected) {
    mmsim::SimulatedExchange ex;
    ex.apply(make_snap());
    const auto placed = ex.place_bid(10010, 100);
    EXPECT_FALSE(placed.accepted);
    EXPECT_FALSE(ex.bid_quote().live);
}

TEST(ExchangeTest, TradeAtOurPriceAdvancesQueueWithoutFilling) {
    mmsim::SimulatedExchange ex;
    ex.apply(make_snap());
    ASSERT_TRUE(ex.place_bid(10000, 100).accepted);

    mmsim::TradeEvent trade;
    trade.side = 'S';
    trade.price_ticks = 10000;
    trade.quantity_lots = 500;
    ex.apply(trade);

    EXPECT_EQ(ex.bid_quote().qty_ahead, 1500);
    EXPECT_EQ(ex.bid_quote().quantity_lots, 100);
    EXPECT_EQ(ex.public_book().quantity_at('B', 10000), 1500);
}

TEST(ExchangeTest, ReplaySampleFileRebuildsABook) {
    std::string error;
    const mmsim::MmrFile file = mmsim::load_mmr(std::string(MM_FIXTURE_DIR) + "/sample.mmr", error);
    ASSERT_TRUE(error.empty()) << error;

    mmsim::SimulatedExchange ex;
    const mmsim::ReplayStats stats = mmsim::replay_market(ex, file.events);
    EXPECT_EQ(stats.events, file.events.size());
    EXPECT_GT(stats.snapshots, 0u);
    EXPECT_GT(stats.trades, 0u);
    ASSERT_TRUE(ex.public_book().best_bid_ticks().has_value());
    ASSERT_TRUE(ex.public_book().best_ask_ticks().has_value());
    EXPECT_LT(*ex.public_book().best_bid_ticks(), *ex.public_book().best_ask_ticks());
}

}  // namespace

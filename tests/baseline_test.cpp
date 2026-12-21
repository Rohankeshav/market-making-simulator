#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "mmsim/exchange.hpp"
#include "mmsim/mmr.hpp"
#include "mmsim/sim.hpp"
#include "mmsim/strategy.hpp"

namespace {

TEST(BaselineTest, QuotesSymmetricAroundMid) {
    mmsim::PublicBook book;
    mmsim::SnapshotEvent snap;
    snap.bids[0] = {10000, 500};
    snap.asks[0] = {10010, 500};
    book.apply_snapshot(snap);

    mmsim::Account account;
    mmsim::BaselineConfig config;
    config.spread_ticks = 10;
    const mmsim::QuoteIntent intent = mmsim::baseline_quotes(book, account, config);
    EXPECT_TRUE(intent.quote_bid);
    EXPECT_TRUE(intent.quote_ask);
    EXPECT_EQ(intent.bid_ticks, 10000);  // mid 10005 - 5
    EXPECT_EQ(intent.ask_ticks, 10010);  // mid 10005 + 5
}

TEST(BaselineTest, PositionLimitStopsAdding) {
    mmsim::PublicBook book;
    mmsim::SnapshotEvent snap;
    snap.bids[0] = {10000, 500};
    snap.asks[0] = {10010, 500};
    book.apply_snapshot(snap);

    mmsim::Account account;
    mmsim::Fill buy;
    buy.side = 'B';
    buy.price_ticks = 10000;
    buy.quantity_lots = 1000;
    buy.fee_units = 0;
    account.apply(buy);

    mmsim::BaselineConfig config;
    config.max_inventory_lots = 1000;
    const mmsim::QuoteIntent intent = mmsim::baseline_quotes(book, account, config);
    EXPECT_FALSE(intent.quote_bid);
    EXPECT_TRUE(intent.quote_ask);
}

TEST(BaselineTest, MidJumpDoesNotTradeOurBidAgainstOurAsk) {
    // First snapshot: mid 10010, spread 10, quotes rest at 10005 and 10015.
    // Second snapshot jumps up so the new bid 10025 is through the old ask.
    // The old ask must be cancelled before the new bid is placed.
    std::vector<mmsim::Event> events;
    mmsim::SnapshotEvent first;
    first.bids[0] = {10000, 500};
    first.asks[0] = {10020, 500};
    mmsim::SnapshotEvent second;
    second.bids[0] = {10020, 500};
    second.asks[0] = {10040, 500};
    events.push_back(first);
    events.push_back(second);

    mmsim::BaselineConfig config;
    config.spread_ticks = 10;
    mmsim::ReplayMetrics metrics;
    const mmsim::SimResult result = mmsim::run_baseline(events, config, &metrics);
    EXPECT_EQ(result.fills, 0u);
    EXPECT_EQ(result.account.inventory_lots(), 0);
    EXPECT_EQ(result.account.cash_units(), 0);
    EXPECT_EQ(metrics.quote_updates, 4);
}

TEST(BaselineTest, SampleReplayProducesFiniteMtm) {
    std::string error;
    const mmsim::MmrFile file = mmsim::load_mmr(std::string(MM_FIXTURE_DIR) + "/sample.mmr", error);
    ASSERT_TRUE(error.empty()) << error;

    mmsim::BaselineConfig config;
    config.spread_ticks = 4;
    const mmsim::SimResult result = mmsim::run_baseline(file.events, config);
    EXPECT_EQ(result.events, file.events.size());
    EXPECT_EQ(result.mtm_units, result.account.mark_to_market(result.last_mark_ticks));
}

}  // namespace

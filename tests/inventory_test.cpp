#include <string>

#include <gtest/gtest.h>

#include "mmsim/mmr.hpp"
#include "mmsim/sim.hpp"
#include "mmsim/strategy.hpp"

namespace {

mmsim::PublicBook make_book() {
    mmsim::PublicBook book;
    mmsim::SnapshotEvent snap;
    snap.bids[0] = {10000, 500};
    snap.asks[0] = {10010, 500};
    book.apply_snapshot(snap);
    return book;
}

TEST(InventoryTest, LongInventorySkewsQuotesDown) {
    const mmsim::PublicBook book = make_book();
    mmsim::Account flat;
    mmsim::Account long_acct;
    mmsim::Fill buy;
    buy.side = 'B';
    buy.price_ticks = 10000;
    buy.quantity_lots = 200;
    long_acct.apply(buy);

    mmsim::InventoryConfig config;
    config.base.spread_ticks = 10;
    const auto flat_q = mmsim::inventory_quotes(book, flat, config);
    const auto long_q = mmsim::inventory_quotes(book, long_acct, config);
    EXPECT_LT(long_q.bid_ticks, flat_q.bid_ticks);
    EXPECT_LT(long_q.ask_ticks, flat_q.ask_ticks);
}

TEST(InventoryTest, KillSwitchQuotesNothing) {
    const mmsim::PublicBook book = make_book();
    mmsim::Account account;
    mmsim::Fill buy;
    buy.side = 'B';
    buy.price_ticks = 10000;
    buy.quantity_lots = 100;
    account.apply(buy);

    mmsim::InventoryConfig config;
    // Buy 100 lots at 10000 with a huge fee so MTM at mid 10005 is deeply negative.
    mmsim::Account loser;
    buy.fee_units = 1'000'000;
    loser.apply(buy);
    config.max_loss_units = 10;
    const auto intent = mmsim::inventory_quotes(book, loser, config);
    EXPECT_FALSE(intent.quote_bid);
    EXPECT_FALSE(intent.quote_ask);
}

TEST(InventoryTest, CompareRunsOnSample) {
    std::string error;
    const mmsim::MmrFile file = mmsim::load_mmr(std::string(MM_FIXTURE_DIR) + "/sample.mmr", error);
    ASSERT_TRUE(error.empty()) << error;
    const auto baseline = mmsim::run_baseline(file.events, mmsim::BaselineConfig{});
    const auto inventory = mmsim::run_inventory(file.events, mmsim::InventoryConfig{});
    EXPECT_EQ(baseline.events, inventory.events);
    EXPECT_EQ(baseline.mtm_units, baseline.account.mark_to_market(baseline.last_mark_ticks));
    EXPECT_EQ(inventory.mtm_units, inventory.account.mark_to_market(inventory.last_mark_ticks));
}

}  // namespace

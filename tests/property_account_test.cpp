#include <cstdint>
#include <random>
#include <string>

#include <gtest/gtest.h>

#include "mmsim/account.hpp"
#include "mmsim/fees.hpp"
#include "mmsim/mmr.hpp"
#include "mmsim/sim.hpp"

namespace {

mmsim::Fill random_fill(std::mt19937& rng) {
    std::uniform_int_distribution<int> side_dist(0, 1);
    std::uniform_int_distribution<std::int64_t> price_dist(1, 500000);
    std::uniform_int_distribution<std::int64_t> qty_dist(1, 500);
    mmsim::Fill fill;
    fill.side = side_dist(rng) == 0 ? 'B' : 'S';
    fill.price_ticks = price_dist(rng);
    fill.quantity_lots = qty_dist(rng);
    fill.fee_units = mmsim::maker_fee_units(fill.price_ticks, fill.quantity_lots);
    return fill;
}

TEST(PropertyAccountTest, RandomizedFillsKeepCashInventoryAndPnlIdentities) {
    std::mt19937 rng(20241201);
    mmsim::Account account;
    std::int64_t bought = 0;
    std::int64_t sold = 0;
    std::int64_t cash = 0;
    std::int64_t fees = 0;

    for (int i = 0; i < 5000; ++i) {
        const mmsim::Fill fill = random_fill(rng);
        const std::int64_t notional = fill.price_ticks * fill.quantity_lots;
        account.apply(fill);
        if (fill.side == 'B') {
            bought += fill.quantity_lots;
            cash -= notional;
        } else {
            sold += fill.quantity_lots;
            cash += notional;
        }
        cash -= fill.fee_units;
        fees += fill.fee_units;

        EXPECT_EQ(account.bought_lots(), bought);
        EXPECT_EQ(account.sold_lots(), sold);
        EXPECT_EQ(account.inventory_lots(), bought - sold);
        EXPECT_EQ(account.cash_units(), cash);
        EXPECT_EQ(account.fees_units(), fees);
        EXPECT_EQ(account.fill_count(), i + 1);

        const std::int64_t mark = fill.price_ticks;
        EXPECT_EQ(account.mark_to_market(mark), account.cash_units() + account.inventory_lots() * mark);
    }
}

TEST(PropertyAccountTest, ReplayResultsKeepTheMarkToMarketIdentity) {
    std::string error;
    const mmsim::MmrFile file = mmsim::load_mmr(std::string(MM_FIXTURE_DIR) + "/sample.mmr", error);
    ASSERT_TRUE(error.empty()) << error;

    const mmsim::SimResult baseline = mmsim::run_baseline(file.events, mmsim::BaselineConfig{});
    const mmsim::SimResult inventory = mmsim::run_inventory(file.events, mmsim::InventoryConfig{});
    EXPECT_EQ(baseline.account.inventory_lots(),
              baseline.account.bought_lots() - baseline.account.sold_lots());
    EXPECT_EQ(inventory.account.inventory_lots(),
              inventory.account.bought_lots() - inventory.account.sold_lots());
    EXPECT_EQ(baseline.mtm_units, baseline.account.mark_to_market(baseline.last_mark_ticks));
    EXPECT_EQ(inventory.mtm_units, inventory.account.mark_to_market(inventory.last_mark_ticks));
}

}  // namespace

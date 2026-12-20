#include <string>

#include <gtest/gtest.h>

#include "mmsim/eval.hpp"
#include "mmsim/mmr.hpp"

TEST(EvalTest, SampleFixtureReportsIdentities) {
    std::string error;
    const mmsim::MmrFile file = mmsim::load_mmr(std::string(MM_FIXTURE_DIR) + "/sample.mmr", error);
    ASSERT_TRUE(error.empty()) << error;
    const auto result = mmsim::evaluate_inventory(file.events, mmsim::InventoryConfig{});
    EXPECT_EQ(result.sim.events, file.events.size());
    EXPECT_EQ(result.sim.mtm_units, result.sim.account.mark_to_market(result.sim.last_mark_ticks));
    EXPECT_GE(result.max_drawdown_units, 0);
}

TEST(EvalTest, MatchesSimulatorOnSample) {
    std::string error;
    const mmsim::MmrFile file = mmsim::load_mmr(std::string(MM_FIXTURE_DIR) + "/sample.mmr", error);
    ASSERT_TRUE(error.empty()) << error;
    const auto baseline = mmsim::run_baseline(file.events, mmsim::BaselineConfig{});
    const auto inventory = mmsim::run_inventory(file.events, mmsim::InventoryConfig{});
    const auto eval_base = mmsim::evaluate_baseline(file.events, mmsim::BaselineConfig{});
    const auto eval_inv = mmsim::evaluate_inventory(file.events, mmsim::InventoryConfig{});
    EXPECT_EQ(eval_base.sim.fills, baseline.fills);
    EXPECT_EQ(eval_base.sim.mtm_units, baseline.mtm_units);
    EXPECT_EQ(eval_base.sim.account.fees_units(), baseline.account.fees_units());
    EXPECT_EQ(eval_inv.sim.fills, inventory.fills);
    EXPECT_EQ(eval_inv.sim.mtm_units, inventory.mtm_units);
    EXPECT_EQ(eval_inv.sim.killed, inventory.killed);
}

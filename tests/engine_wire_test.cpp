#include <string>

#include <gtest/gtest.h>

#include "mmsim/convert.hpp"
#include "mmsim/mmr.hpp"
#include "orderbook/matching.hpp"
#include "orderbook/replay.hpp"

namespace {

TEST(EngineWireTest, PinnedEngineReplaysSyntheticSnapshotBook) {
    // One uncrossed snapshot, no trades: the engine should rest both sides and
    // report the snapshot's best bid/ask. This is the M1 wiring check.
    const char* text = R"(
# price_decimals=2
# quantity_scale=1000
S 1 2 B 10000 500 9990 100 9980 100 9970 100 9960 100 A 10010 400 10020 100 10030 100 10040 100 10050 100
)";
    std::string error;
    const mmsim::MmrFile file = mmsim::parse_mmr(text, error);
    ASSERT_TRUE(error.empty()) << error;

    mmsim::SyntheticBookConverter converter;
    const auto messages = converter.convert_all(file.events);

    orderbook::MatchingEngine engine;
    const orderbook::ReplayResult result = orderbook::replay(engine, messages);
    EXPECT_EQ(result.rejected, 0u);
    EXPECT_EQ(result.applied, messages.size());
    EXPECT_TRUE(result.trades.empty());

    ASSERT_TRUE(engine.book().best_bid().has_value());
    ASSERT_TRUE(engine.book().best_ask().has_value());
    EXPECT_EQ(engine.book().best_bid()->ticks, 10000);
    EXPECT_EQ(engine.book().best_ask()->ticks, 10010);
    EXPECT_EQ(engine.book().order_count(), 10u);
}

TEST(EngineWireTest, SampleFixtureReplaysThroughPinnedEngine) {
    std::string error;
    const mmsim::MmrFile file = mmsim::load_mmr(std::string(MM_FIXTURE_DIR) + "/sample.mmr", error);
    ASSERT_TRUE(error.empty()) << error;

    mmsim::SyntheticBookConverter converter;
    const auto messages = converter.convert_all(file.events);

    orderbook::MatchingEngine engine;
    const orderbook::ReplayResult result = orderbook::replay(engine, messages);

    // Market orders against a synthetic book can fully fill resting ids, so a
    // later snapshot's cancel of those ids may be rejected. That is expected
    // with this naive bridge and is not a wiring failure.
    EXPECT_GT(result.applied, 0u);
    EXPECT_EQ(result.applied + result.rejected, messages.size());
    ASSERT_TRUE(engine.book().best_bid().has_value());
    ASSERT_TRUE(engine.book().best_ask().has_value());
    EXPECT_LT(engine.book().best_bid()->ticks, engine.book().best_ask()->ticks);
}

}  // namespace

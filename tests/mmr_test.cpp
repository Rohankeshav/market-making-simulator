#include <string>

#include <gtest/gtest.h>

#include "mmsim/mmr.hpp"

namespace {

TEST(MmrTest, ParsesSampleFixture) {
    std::string error;
    const mmsim::MmrFile file = mmsim::load_mmr(std::string(MM_FIXTURE_DIR) + "/sample.mmr", error);
    ASSERT_TRUE(error.empty()) << error;
    EXPECT_EQ(file.header.price_decimals, 2);
    EXPECT_EQ(file.header.quantity_scale, 1000);
    EXPECT_EQ(file.header.exchange, "binance-futures");
    EXPECT_EQ(file.header.symbol, "ETHUSDT");
    ASSERT_EQ(file.events.size(), 10u);

    const auto& first = std::get<mmsim::TradeEvent>(file.events.front());
    EXPECT_EQ(first.trade_id, 1001u);
    EXPECT_EQ(first.side, 'B');
    EXPECT_EQ(first.price_ticks, 10002);
    EXPECT_EQ(first.quantity_lots, 500);

    const auto& first_snap = std::get<mmsim::SnapshotEvent>(file.events[2]);
    EXPECT_EQ(first_snap.bids[0].price_ticks, 10000);
    EXPECT_EQ(first_snap.bids[0].quantity_lots, 2000);
    EXPECT_EQ(first_snap.asks[0].price_ticks, 10002);
    EXPECT_EQ(first_snap.asks[0].quantity_lots, 1500);
}

TEST(MmrTest, RoundTripFormat) {
    std::string error;
    const mmsim::MmrFile original =
        mmsim::load_mmr(std::string(MM_FIXTURE_DIR) + "/sample.mmr", error);
    ASSERT_TRUE(error.empty()) << error;

    const std::string text = mmsim::format_mmr(original);
    const mmsim::MmrFile again = mmsim::parse_mmr(text, error);
    ASSERT_TRUE(error.empty()) << error;
    EXPECT_EQ(again.header.price_decimals, original.header.price_decimals);
    EXPECT_EQ(again.header.quantity_scale, original.header.quantity_scale);
    ASSERT_EQ(again.events.size(), original.events.size());
    for (std::size_t i = 0; i < original.events.size(); ++i) {
        EXPECT_EQ(again.events[i], original.events[i]) << "event " << i;
    }
}

TEST(MmrTest, RejectsBadSide) {
    std::string error;
    const auto file = mmsim::parse_mmr("T 1 2 3 X 10000 10\n", error);
    EXPECT_TRUE(file.events.empty());
    EXPECT_NE(error.find("side"), std::string::npos);
}

TEST(MmrTest, RejectsUnknownEventType) {
    std::string error;
    const auto file = mmsim::parse_mmr("Z 1 2\n", error);
    EXPECT_TRUE(file.events.empty());
    EXPECT_NE(error.find("unknown event type"), std::string::npos);
}

}  // namespace

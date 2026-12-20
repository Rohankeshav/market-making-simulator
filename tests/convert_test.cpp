#include <string>

#include <gtest/gtest.h>

#include "mmsim/convert.hpp"
#include "mmsim/mmr.hpp"
#include "orderbook/message.hpp"

namespace {

TEST(ConvertTest, SnapshotBecomesCancelThenAdd) {
    mmsim::SnapshotEvent snap;
    snap.ts_exchange = 1;
    snap.ts_local = 2;
    snap.bids[0] = {10000, 500};
    snap.asks[0] = {10010, 700};

    mmsim::SyntheticBookConverter converter;
    const auto first = converter.convert_snapshot(snap);
    ASSERT_EQ(first.size(), 2u);
    EXPECT_EQ(first[0].type, orderbook::MessageType::Add);
    EXPECT_EQ(first[0].side, orderbook::Side::Buy);
    EXPECT_EQ(first[0].price.ticks, 10000);
    EXPECT_EQ(first[0].quantity.value, 500);
    EXPECT_EQ(first[1].type, orderbook::MessageType::Add);
    EXPECT_EQ(first[1].side, orderbook::Side::Sell);

    snap.bids[0] = {9990, 100};
    const auto second = converter.convert_snapshot(snap);
    ASSERT_GE(second.size(), 4u);
    EXPECT_EQ(second[0].type, orderbook::MessageType::Cancel);
    EXPECT_EQ(second[1].type, orderbook::MessageType::Cancel);
    EXPECT_EQ(second[2].type, orderbook::MessageType::Add);
    EXPECT_EQ(second[2].price.ticks, 9990);
}

TEST(ConvertTest, TradeBecomesMarketOrder) {
    mmsim::TradeEvent trade;
    trade.ts_exchange = 1;
    trade.ts_local = 2;
    trade.trade_id = 99;
    trade.side = 'S';
    trade.price_ticks = 10000;
    trade.quantity_lots = 25;

    mmsim::SyntheticBookConverter converter;
    const orderbook::Message msg = converter.convert_trade(trade);
    EXPECT_EQ(msg.type, orderbook::MessageType::Market);
    EXPECT_EQ(msg.side, orderbook::Side::Sell);
    EXPECT_EQ(msg.quantity.value, 25);
    EXPECT_EQ(msg.price.ticks, 0);
}

TEST(ConvertTest, SampleFixtureConvertsWithoutEmptyOutput) {
    std::string error;
    const mmsim::MmrFile file = mmsim::load_mmr(std::string(MM_FIXTURE_DIR) + "/sample.mmr", error);
    ASSERT_TRUE(error.empty()) << error;

    mmsim::SyntheticBookConverter converter;
    const auto messages = converter.convert_all(file.events);
    ASSERT_FALSE(messages.empty());

    std::size_t adds = 0;
    std::size_t cancels = 0;
    std::size_t markets = 0;
    for (const auto& msg : messages) {
        switch (msg.type) {
            case orderbook::MessageType::Add:
                ++adds;
                break;
            case orderbook::MessageType::Cancel:
                ++cancels;
                break;
            case orderbook::MessageType::Market:
                ++markets;
                break;
            case orderbook::MessageType::Modify:
                break;
        }
    }
    EXPECT_EQ(markets, 5u);   // five trades in the fixture
    EXPECT_EQ(adds, 50u);     // five snapshots × ten levels
    EXPECT_EQ(cancels, 40u);  // four replacements after the first snapshot
}

}  // namespace

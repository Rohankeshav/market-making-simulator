#include <gtest/gtest.h>

#include "mmsim/exchange.hpp"
#include "mmsim/fees.hpp"
#include "mmsim/fill.hpp"

namespace {

TEST(FeeTest, MakerFeeMatchesPublishedRate) {
    // 0.0200% of notional. 10002 ticks * 1000 lots * 200 / 1e6 = 2000.4 -> 2000
    EXPECT_EQ(mmsim::maker_fee_units(10002, 1000), 2000);
    EXPECT_EQ(mmsim::taker_fee_units(10002, 1000), 5001);
    EXPECT_EQ(mmsim::maker_fee_units(0, 1000), 0);
}

TEST(FillTest, TradeAheadDoesNotFill) {
    mmsim::RestingQuote quote;
    quote.join('B', 10000, 100, 500, 1);
    mmsim::TradeEvent trade;
    trade.side = 'S';
    trade.price_ticks = 10000;
    trade.quantity_lots = 200;
    const auto fills = mmsim::apply_trade_to_quote(quote, trade);
    EXPECT_TRUE(fills.empty());
    EXPECT_EQ(quote.qty_ahead, 300);
    EXPECT_EQ(quote.quantity_lots, 100);
}

TEST(FillTest, PartialFillAfterQueueClears) {
    mmsim::RestingQuote quote;
    quote.join('B', 10000, 100, 50, 1);
    mmsim::TradeEvent trade;
    trade.side = 'S';
    trade.price_ticks = 10000;
    trade.quantity_lots = 80;
    trade.trade_id = 7;
    const auto fills = mmsim::apply_trade_to_quote(quote, trade);
    ASSERT_EQ(fills.size(), 1u);
    EXPECT_EQ(fills[0].quantity_lots, 30);
    EXPECT_EQ(fills[0].price_ticks, 10000);
    EXPECT_EQ(fills[0].fee_units, mmsim::maker_fee_units(10000, 30));
    EXPECT_EQ(quote.quantity_lots, 70);
    EXPECT_TRUE(quote.live);
}

TEST(FillTest, ThroughPriceFillsRemainder) {
    mmsim::RestingQuote quote;
    quote.join('B', 10005, 40, 0, 1);
    mmsim::TradeEvent trade;
    trade.side = 'S';
    trade.price_ticks = 10000;
    trade.quantity_lots = 10;
    const auto fills = mmsim::apply_trade_to_quote(quote, trade);
    ASSERT_EQ(fills.size(), 1u);
    EXPECT_EQ(fills[0].quantity_lots, 40);
    EXPECT_FALSE(quote.live);
}

TEST(FillTest, ExchangeRecordsFillAndShrinksEngineOrder) {
    mmsim::SimulatedExchange ex;
    mmsim::SnapshotEvent snap;
    snap.bids[0] = {10000, 50};
    snap.asks[0] = {10010, 50};
    ex.apply(snap);
    ASSERT_TRUE(ex.place_bid(10000, 100).accepted);
    EXPECT_EQ(ex.bid_quote().qty_ahead, 50);

    mmsim::TradeEvent trade;
    trade.side = 'S';
    trade.price_ticks = 10000;
    trade.quantity_lots = 80;
    trade.trade_id = 9;
    ex.apply(trade);

    ASSERT_EQ(ex.fills().size(), 1u);
    EXPECT_EQ(ex.fills()[0].quantity_lots, 30);
    EXPECT_EQ(ex.bid_quote().quantity_lots, 70);
    const auto resting = ex.our_engine().book().find(orderbook::OrderId{ex.bid_quote().order_id});
    ASSERT_TRUE(resting.has_value());
    EXPECT_EQ(resting->quantity.value, 70);
}

}  // namespace

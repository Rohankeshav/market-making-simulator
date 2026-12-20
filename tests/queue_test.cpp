#include <gtest/gtest.h>

#include "mmsim/queue.hpp"

namespace {

TEST(QueueTest, JoinBackThenTradeConsumesAheadFirst) {
    mmsim::RestingQuote quote;
    quote.join('B', 10000, 100, 500, 1);
    EXPECT_EQ(quote.qty_ahead, 500);

    EXPECT_EQ(quote.advance_on_trade(200), 0);
    EXPECT_EQ(quote.qty_ahead, 300);

    EXPECT_EQ(quote.advance_on_trade(400), 100);
    EXPECT_EQ(quote.qty_ahead, 0);
}

TEST(QueueTest, SnapshotIncreaseLeavesQueueAlone) {
    mmsim::RestingQuote quote;
    quote.join('B', 10000, 100, 500, 1);
    quote.on_snapshot_size(800);
    EXPECT_EQ(quote.qty_ahead, 500);
}

TEST(QueueTest, SnapshotDropBelowAheadCapsQueue) {
    mmsim::RestingQuote quote;
    quote.join('B', 10000, 100, 500, 1);
    quote.on_snapshot_size(120);
    EXPECT_EQ(quote.qty_ahead, 120);
}

}  // namespace

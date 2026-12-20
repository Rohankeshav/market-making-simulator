#include <gtest/gtest.h>

#include "mmsim/account.hpp"

namespace {

TEST(AccountTest, BuyThenSellIdentity) {
    mmsim::Account account;
    mmsim::Fill buy;
    buy.side = 'B';
    buy.price_ticks = 10000;
    buy.quantity_lots = 100;
    buy.fee_units = 200;
    account.apply(buy);

    EXPECT_EQ(account.inventory_lots(), 100);
    EXPECT_EQ(account.cash_units(), -10000 * 100 - 200);
    EXPECT_EQ(account.fees_units(), 200);
    EXPECT_EQ(account.mark_to_market(10000), -200);

    mmsim::Fill sell;
    sell.side = 'S';
    sell.price_ticks = 10010;
    sell.quantity_lots = 100;
    sell.fee_units = 200;
    account.apply(sell);

    EXPECT_EQ(account.inventory_lots(), 0);
    EXPECT_EQ(account.bought_lots(), 100);
    EXPECT_EQ(account.sold_lots(), 100);
    // Round trip: +10 ticks * 100 lots, minus two fees.
    EXPECT_EQ(account.cash_units(), 10 * 100 - 400);
    EXPECT_EQ(account.mark_to_market(10010), account.cash_units());
}

}  // namespace

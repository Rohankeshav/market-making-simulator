#include "mmsim/fill.hpp"

#include "mmsim/fees.hpp"

namespace mmsim {
namespace {

[[nodiscard]] bool trades_against(const RestingQuote& quote, const TradeEvent& trade) {
    if (!quote.live) {
        return false;
    }
    if (quote.side == 'B') {
        return trade.side == 'S';
    }
    return trade.side == 'B';
}

[[nodiscard]] bool at_our_price(const RestingQuote& quote, const TradeEvent& trade) {
    return trade.price_ticks == quote.price_ticks;
}

[[nodiscard]] bool through_our_price(const RestingQuote& quote, const TradeEvent& trade) {
    if (quote.side == 'B') {
        return trade.price_ticks < quote.price_ticks;
    }
    return trade.price_ticks > quote.price_ticks;
}

void shrink_or_clear(RestingQuote& quote, std::int64_t filled) {
    quote.quantity_lots -= filled;
    if (quote.quantity_lots <= 0) {
        quote.clear();
    }
}

}  // namespace

std::vector<Fill> apply_trade_to_quote(RestingQuote& quote, const TradeEvent& trade,
                                      std::int64_t maker_fee_ppm) {
    std::vector<Fill> fills;
    if (!trades_against(quote, trade) || trade.quantity_lots <= 0) {
        return fills;
    }

    std::int64_t fill_qty = 0;
    if (at_our_price(quote, trade)) {
        const std::int64_t reaches_us = quote.advance_on_trade(trade.quantity_lots);
        fill_qty = reaches_us < quote.quantity_lots ? reaches_us : quote.quantity_lots;
    } else if (through_our_price(quote, trade)) {
        fill_qty = quote.quantity_lots;
    } else {
        return fills;
    }

    if (fill_qty <= 0) {
        return fills;
    }

    Fill fill;
    fill.side = quote.side;
    fill.price_ticks = quote.price_ticks;
    fill.quantity_lots = fill_qty;
    fill.fee_units = maker_fee_units_at_ppm(fill.price_ticks, fill.quantity_lots, maker_fee_ppm);
    fill.ts_exchange = trade.ts_exchange;
    fill.trade_id = trade.trade_id;
    fills.push_back(fill);
    shrink_or_clear(quote, fill_qty);
    return fills;
}

}  // namespace mmsim

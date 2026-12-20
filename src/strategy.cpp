#include "mmsim/strategy.hpp"

namespace mmsim {

QuoteIntent baseline_quotes(const PublicBook& book, const Account& account,
                            const BaselineConfig& config) {
    QuoteIntent intent;
    intent.quantity_lots = config.quantity_lots;
    const auto mid = book.mid_ticks();
    const auto best_bid = book.best_bid_ticks();
    const auto best_ask = book.best_ask_ticks();
    if (!mid.has_value() || !best_bid.has_value() || !best_ask.has_value()) {
        return intent;
    }
    if (config.spread_ticks <= 0 || config.quantity_lots <= 0) {
        return intent;
    }

    const std::int64_t half = config.spread_ticks / 2;
    std::int64_t bid = *mid - half;
    std::int64_t ask = *mid + (config.spread_ticks - half);

    // Stay maker: never bid at/through the public ask, never ask at/through the bid.
    if (bid >= *best_ask) {
        bid = *best_ask - 1;
    }
    if (ask <= *best_bid) {
        ask = *best_bid + 1;
    }
    if (bid <= 0 || ask <= bid) {
        return intent;
    }

    intent.bid_ticks = bid;
    intent.ask_ticks = ask;
    intent.quote_bid = account.inventory_lots() < config.max_inventory_lots;
    intent.quote_ask = account.inventory_lots() > -config.max_inventory_lots;
    return intent;
}

QuoteIntent inventory_quotes(const PublicBook& book, const Account& account,
                             const InventoryConfig& config) {
    QuoteIntent intent;
    intent.quantity_lots = config.base.quantity_lots;
    const auto mid = book.mid_ticks();
    const auto best_bid = book.best_bid_ticks();
    const auto best_ask = book.best_ask_ticks();
    if (!mid.has_value() || !best_bid.has_value() || !best_ask.has_value()) {
        return intent;
    }
    if (config.base.spread_ticks <= 0 || config.base.quantity_lots <= 0 || config.skew_den == 0) {
        return intent;
    }
    if (account.mark_to_market(*mid) <= -config.max_loss_units) {
        return intent;  // kill switch: both sides off
    }

    const std::int64_t skew =
        (account.inventory_lots() * config.skew_ticks_per_lot_num) / config.skew_den;
    const std::int64_t reservation = *mid - skew;
    const std::int64_t half = config.base.spread_ticks / 2;
    std::int64_t bid = reservation - half;
    std::int64_t ask = reservation + (config.base.spread_ticks - half);

    if (bid >= *best_ask) {
        bid = *best_ask - 1;
    }
    if (ask <= *best_bid) {
        ask = *best_bid + 1;
    }
    if (bid <= 0 || ask <= bid) {
        return intent;
    }

    intent.bid_ticks = bid;
    intent.ask_ticks = ask;
    intent.quote_bid = account.inventory_lots() < config.base.max_inventory_lots;
    intent.quote_ask = account.inventory_lots() > -config.base.max_inventory_lots;
    return intent;
}

}  // namespace mmsim

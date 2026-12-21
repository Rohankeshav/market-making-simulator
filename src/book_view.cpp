#include "mmsim/book_view.hpp"

#include <algorithm>
#include <stdexcept>

namespace mmsim {

void PublicBook::apply_snapshot(const SnapshotEvent& snap) {
    last_ = snap;
    has_snapshot_ = true;
}

void PublicBook::apply_trade(const TradeEvent& trade) {
    if (!has_snapshot_ || trade.quantity_lots <= 0) {
        return;
    }
    Level* levels = trade.side == 'S' ? last_.bids : last_.asks;
    for (int i = 0; i < kBookLevels; ++i) {
        if (levels[i].price_ticks == trade.price_ticks) {
            levels[i].quantity_lots =
                std::max<std::int64_t>(0, levels[i].quantity_lots - trade.quantity_lots);
            return;
        }
    }
}

const Level& PublicBook::bid(int level) const {
    if (level < 0 || level >= kBookLevels) {
        throw std::out_of_range("bid level");
    }
    return last_.bids[level];
}

const Level& PublicBook::ask(int level) const {
    if (level < 0 || level >= kBookLevels) {
        throw std::out_of_range("ask level");
    }
    return last_.asks[level];
}

std::optional<std::int64_t> PublicBook::best_bid_ticks() const {
    if (!has_snapshot_ || last_.bids[0].price_ticks <= 0) {
        return std::nullopt;
    }
    return last_.bids[0].price_ticks;
}

std::optional<std::int64_t> PublicBook::best_ask_ticks() const {
    if (!has_snapshot_ || last_.asks[0].price_ticks <= 0) {
        return std::nullopt;
    }
    return last_.asks[0].price_ticks;
}

std::optional<std::int64_t> PublicBook::mid_ticks() const {
    const auto bid_px = best_bid_ticks();
    const auto ask_px = best_ask_ticks();
    if (!bid_px.has_value() || !ask_px.has_value()) {
        return std::nullopt;
    }
    return (*bid_px + *ask_px) / 2;
}

std::int64_t PublicBook::quantity_at(char side, std::int64_t price_ticks) const {
    if (!has_snapshot_ || price_ticks <= 0) {
        return 0;
    }
    const Level* levels = side == 'B' ? last_.bids : last_.asks;
    for (int i = 0; i < kBookLevels; ++i) {
        if (levels[i].price_ticks == price_ticks) {
            return levels[i].quantity_lots;
        }
    }
    return 0;
}

}  // namespace mmsim

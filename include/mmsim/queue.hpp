#pragma once

#include <cstdint>

namespace mmsim {

// One of our resting quotes and the size we believe is ahead of it.
//
// The recording never names individual orders, so queue position is a model:
// we join the back of the displayed size at our price. Conservative rules:
//   - a trade at our price consumes size ahead of us first
//   - a snapshot size increase is treated as joining behind us
//   - a snapshot size decrease that is not explained by a trade is treated as
//     cancels behind us, unless displayed size falls below qty_ahead, in which
//     case qty_ahead is capped at the displayed size
//
// M2 updates this state. M3 turns leftover trade size into fills.
struct RestingQuote {
    char side{'B'};  // 'B' bid, 'S' ask
    std::int64_t price_ticks{0};
    std::int64_t quantity_lots{0};
    std::int64_t qty_ahead{0};
    std::uint64_t order_id{0};
    bool live{false};

    void join(char quote_side, std::int64_t price, std::int64_t qty, std::int64_t displayed_ahead,
              std::uint64_t id) {
        side = quote_side;
        price_ticks = price;
        quantity_lots = qty;
        qty_ahead = displayed_ahead < 0 ? 0 : displayed_ahead;
        order_id = id;
        live = qty > 0 && price > 0;
    }

    void clear() { *this = RestingQuote{}; }

    // Trade prints `trade_qty` at this quote's price. Returns the trade size
    // that reaches us after consuming qty_ahead. Does not fill the quote;
    // M3 does that. qty_ahead is reduced by the consumed amount.
    [[nodiscard]] std::int64_t advance_on_trade(std::int64_t trade_qty) {
        if (!live || trade_qty <= 0) {
            return 0;
        }
        if (trade_qty <= qty_ahead) {
            qty_ahead -= trade_qty;
            return 0;
        }
        const std::int64_t reaches_us = trade_qty - qty_ahead;
        qty_ahead = 0;
        return reaches_us;
    }

    void on_snapshot_size(std::int64_t displayed_qty) {
        if (!live) {
            return;
        }
        if (displayed_qty < 0) {
            displayed_qty = 0;
        }
        // Displayed size includes others only. If it drops below qty_ahead,
        // some of the size ahead of us must have left.
        if (displayed_qty < qty_ahead) {
            qty_ahead = displayed_qty;
        }
    }
};

}  // namespace mmsim

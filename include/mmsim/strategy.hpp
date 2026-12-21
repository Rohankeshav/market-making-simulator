#pragma once

#include <cstdint>

#include "mmsim/account.hpp"
#include "mmsim/book_view.hpp"

namespace mmsim {

struct QuoteIntent {
    bool quote_bid{false};
    bool quote_ask{false};
    std::int64_t bid_ticks{0};
    std::int64_t ask_ticks{0};
    std::int64_t quantity_lots{0};
};

struct BaselineConfig {
    std::int64_t spread_ticks{10};       // full quoted spread
    std::int64_t quantity_lots{100};     // 0.1 ETH at quantity_scale=1000
    std::int64_t max_inventory_lots{1000};
};

// Symmetric quotes around the mid with a fixed spread.
// Position limit: stop bidding at +max inventory, stop asking at -max.
[[nodiscard]] QuoteIntent baseline_quotes(const PublicBook& book, const Account& account,
                                          const BaselineConfig& config);

struct InventoryConfig {
    BaselineConfig base{};
    // Reservation price = mid - inventory_lots * skew_ticks_per_lot_num / skew_den.
    // Default: 1 tick of skew per 100 lots (0.1 ETH).
    std::int64_t skew_ticks_per_lot_num{1};
    std::int64_t skew_den{100};
    // Kill switch: if mark-to-market <= -max_loss_units, quote nothing.
    std::int64_t max_loss_units{50'000'000};  // tick-lot units; see walkthrough
};

// Linear inventory skew around a reservation price, plus position and loss limits.
[[nodiscard]] QuoteIntent inventory_quotes(const PublicBook& book, const Account& account,
                                           const InventoryConfig& config);

}  // namespace mmsim

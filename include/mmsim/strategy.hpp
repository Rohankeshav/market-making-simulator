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

}  // namespace mmsim

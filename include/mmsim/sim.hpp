#pragma once

#include <cstdint>
#include <vector>

#include "mmsim/account.hpp"
#include "mmsim/exchange.hpp"
#include "mmsim/mmr.hpp"
#include "mmsim/strategy.hpp"

namespace mmsim {

struct SimResult {
    Account account;
    std::int64_t last_mark_ticks{0};
    std::int64_t mtm_units{0};
    std::size_t events{0};
    std::size_t fills{0};
    bool killed{false};
};

// Replay `events`, apply fills to the account, and refresh baseline quotes
// after every snapshot. Quotes are cancelled and replaced on each snapshot
// (simple baseline; M5 adds refresh rules).
[[nodiscard]] SimResult run_baseline(const std::vector<Event>& events, const BaselineConfig& config);

// Inventory-skew strategy with kill switch and refresh-if-changed quotes.
[[nodiscard]] SimResult run_inventory(const std::vector<Event>& events, const InventoryConfig& config);

}  // namespace mmsim

#pragma once

#include <cstdint>
#include <vector>

#include "mmsim/account.hpp"
#include "mmsim/exchange.hpp"
#include "mmsim/fees.hpp"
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

// Metrics collected on the same replay loop the strategies use.
// Inventory and drawdown are sampled on every snapshot, including after a kill.
// Adverse selection waits `adverse_horizon_snapshots` later snapshots. A fill
// that does not see that many later snapshots is left out of the adverse mean.
struct ReplayMetrics {
    std::int64_t filled_lots{0};
    std::int64_t quote_updates{0};
    std::int64_t inventory_min{0};
    std::int64_t inventory_max{0};
    std::int64_t inventory_sum_abs{0};
    std::int64_t inventory_samples{0};
    std::int64_t max_drawdown_units{0};
    std::int64_t adverse_sum_ticks{0};
    std::int64_t adverse_count{0};
};

// Replay `events`, apply fills to the account, and refresh baseline quotes
// after every snapshot. Both sides are cancelled before either new quote is
// placed, so our bid cannot trade with our ask.
[[nodiscard]] SimResult run_baseline(const std::vector<Event>& events, const BaselineConfig& config,
                                     ReplayMetrics* metrics = nullptr,
                                     int adverse_horizon_snapshots = 10,
                                     std::int64_t maker_fee_ppm = kMakerFeePpm);

// Inventory-skew strategy with kill switch and refresh-if-changed quotes.
// Quotes are reconsidered on snapshots and on an event that produced a fill.
[[nodiscard]] SimResult run_inventory(const std::vector<Event>& events, const InventoryConfig& config,
                                      ReplayMetrics* metrics = nullptr,
                                      int adverse_horizon_snapshots = 10,
                                      std::int64_t maker_fee_ppm = kMakerFeePpm);

}  // namespace mmsim

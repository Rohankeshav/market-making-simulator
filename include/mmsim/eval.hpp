#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "mmsim/fees.hpp"
#include "mmsim/mmr.hpp"
#include "mmsim/sim.hpp"
#include "mmsim/strategy.hpp"

namespace mmsim {

struct EvalResult {
    std::string strategy;
    SimResult sim;
    std::int64_t filled_lots{0};
    std::int64_t quote_updates{0};
    std::int64_t inventory_min{0};
    std::int64_t inventory_max{0};
    std::int64_t inventory_sum_abs{0};
    std::int64_t inventory_samples{0};
    std::int64_t max_drawdown_units{0};
    std::int64_t adverse_sum_ticks{0};  // signed ticks; positive = adverse
    std::int64_t adverse_count{0};
};

// Run one strategy and collect evaluation metrics.
// Adverse selection: after each fill, wait `adverse_horizon_snapshots` snapshots
// and measure the mid move against our fill (buy: mid down is adverse).
[[nodiscard]] EvalResult evaluate_baseline(const std::vector<Event>& events,
                                           const BaselineConfig& config,
                                           int adverse_horizon_snapshots = 10,
                                           std::int64_t maker_fee_ppm = kMakerFeePpm);
[[nodiscard]] EvalResult evaluate_inventory(const std::vector<Event>& events,
                                            const InventoryConfig& config,
                                            int adverse_horizon_snapshots = 10,
                                            std::int64_t maker_fee_ppm = kMakerFeePpm);

}  // namespace mmsim

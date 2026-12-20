#include "mmsim/eval.hpp"

namespace mmsim {
namespace {

EvalResult from_replay(const char* name, const SimResult& sim, const ReplayMetrics& metrics) {
    EvalResult out;
    out.strategy = name;
    out.sim = sim;
    out.filled_lots = metrics.filled_lots;
    out.quote_updates = metrics.quote_updates;
    out.inventory_min = metrics.inventory_min;
    out.inventory_max = metrics.inventory_max;
    out.inventory_sum_abs = metrics.inventory_sum_abs;
    out.inventory_samples = metrics.inventory_samples;
    out.max_drawdown_units = metrics.max_drawdown_units;
    out.adverse_sum_ticks = metrics.adverse_sum_ticks;
    out.adverse_count = metrics.adverse_count;
    return out;
}

}  // namespace

EvalResult evaluate_baseline(const std::vector<Event>& events, const BaselineConfig& config,
                             int adverse_horizon_snapshots, std::int64_t maker_fee_ppm) {
    ReplayMetrics metrics;
    const SimResult sim =
        run_baseline(events, config, &metrics, adverse_horizon_snapshots, maker_fee_ppm);
    return from_replay("baseline", sim, metrics);
}

EvalResult evaluate_inventory(const std::vector<Event>& events, const InventoryConfig& config,
                              int adverse_horizon_snapshots, std::int64_t maker_fee_ppm) {
    ReplayMetrics metrics;
    const SimResult sim =
        run_inventory(events, config, &metrics, adverse_horizon_snapshots, maker_fee_ppm);
    return from_replay("inventory", sim, metrics);
}

}  // namespace mmsim

#include <chrono>
#include <iostream>
#include <string>

#include "mmsim/eval.hpp"
#include "mmsim/fees.hpp"
#include "mmsim/mmr.hpp"
#include "mmsim/strategy.hpp"

namespace {

void print_eval(const mmsim::EvalResult& r) {
    const double fill_rate =
        r.quote_updates == 0 ? 0.0
                             : static_cast<double>(r.sim.fills) / static_cast<double>(r.quote_updates);
    const double mean_abs_inv =
        r.inventory_samples == 0
            ? 0.0
            : static_cast<double>(r.inventory_sum_abs) / static_cast<double>(r.inventory_samples);
    const double mean_adverse =
        r.adverse_count == 0
            ? 0.0
            : static_cast<double>(r.adverse_sum_ticks) / static_cast<double>(r.adverse_count);
    std::cout << "strategy=" << r.strategy << " events=" << r.sim.events << " fills=" << r.sim.fills
              << " filled_lots=" << r.filled_lots << " quote_updates=" << r.quote_updates
              << " fill_rate=" << fill_rate << " inventory_lots=" << r.sim.account.inventory_lots()
              << " inventory_min=" << r.inventory_min << " inventory_max=" << r.inventory_max
              << " inventory_sum_abs=" << r.inventory_sum_abs
              << " inventory_samples=" << r.inventory_samples
              << " mean_abs_inventory=" << mean_abs_inv
              << " cash_units=" << r.sim.account.cash_units()
              << " fees_units=" << r.sim.account.fees_units()
              << " mtm_units=" << r.sim.mtm_units << " max_drawdown_units=" << r.max_drawdown_units
              << " adverse_sum_ticks=" << r.adverse_sum_ticks
              << " adverse_count=" << r.adverse_count << " mean_adverse_ticks=" << mean_adverse
              << " killed=" << (r.sim.killed ? 1 : 0) << '\n';
}

}  // namespace

int main(int argc, char** argv) {
    if (argc < 2 || argc > 6) {
        std::cerr << "usage: " << argv[0]
                  << " <file.mmr> [spread_ticks] [max_inventory_lots] [max_loss_units]"
                     " [maker_fee_ppm]\n";
        return 2;
    }

    std::string error;
    const mmsim::MmrFile file = mmsim::load_mmr(argv[1], error);
    if (!error.empty()) {
        std::cerr << error << '\n';
        return 1;
    }

    mmsim::BaselineConfig baseline;
    mmsim::InventoryConfig inventory;
    std::int64_t fee_ppm = mmsim::kMakerFeePpm;
    if (argc >= 3) {
        baseline.spread_ticks = std::stoll(argv[2]);
        inventory.base.spread_ticks = baseline.spread_ticks;
    }
    if (argc >= 4) {
        baseline.max_inventory_lots = std::stoll(argv[3]);
        inventory.base.max_inventory_lots = baseline.max_inventory_lots;
    }
    if (argc >= 5) {
        inventory.max_loss_units = std::stoll(argv[4]);
    }
    if (argc >= 6) {
        fee_ppm = std::stoll(argv[5]);
    }

    const auto t0 = std::chrono::steady_clock::now();
    const auto base = mmsim::evaluate_baseline(file.events, baseline, 10, fee_ppm);
    const auto t1 = std::chrono::steady_clock::now();
    const auto inv = mmsim::evaluate_inventory(file.events, inventory, 10, fee_ppm);
    const auto t2 = std::chrono::steady_clock::now();

    print_eval(base);
    print_eval(inv);

    const auto ns_base = std::chrono::duration_cast<std::chrono::nanoseconds>(t1 - t0).count();
    const auto ns_inv = std::chrono::duration_cast<std::chrono::nanoseconds>(t2 - t1).count();
    const double base_eps =
        file.events.empty() ? 0.0
                            : static_cast<double>(file.events.size()) * 1e9 / static_cast<double>(ns_base);
    const double inv_eps =
        file.events.empty() ? 0.0
                            : static_cast<double>(file.events.size()) * 1e9 / static_cast<double>(ns_inv);
    std::cout << "latency baseline_ns=" << ns_base << " baseline_events_per_sec=" << base_eps
              << " inventory_ns=" << ns_inv << " inventory_events_per_sec=" << inv_eps << '\n';
    return 0;
}

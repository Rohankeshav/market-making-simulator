#include <iostream>
#include <string>

#include "mmsim/mmr.hpp"
#include "mmsim/sim.hpp"

int main(int argc, char** argv) {
    if (argc != 2) {
        std::cerr << "usage: " << argv[0] << " <file.mmr>\n";
        return 2;
    }

    std::string error;
    const mmsim::MmrFile file = mmsim::load_mmr(argv[1], error);
    if (!error.empty()) {
        std::cerr << error << '\n';
        return 1;
    }

    mmsim::BaselineConfig config;
    const mmsim::SimResult result = mmsim::run_baseline(file.events, config);
    std::cout << "events=" << result.events << " fills=" << result.fills
              << " inventory_lots=" << result.account.inventory_lots()
              << " cash_units=" << result.account.cash_units()
              << " fees_units=" << result.account.fees_units()
              << " mark_ticks=" << result.last_mark_ticks << " mtm_units=" << result.mtm_units
              << '\n';
    return 0;
}

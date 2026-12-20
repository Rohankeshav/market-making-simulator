#include <iostream>
#include <string>

#include "mmsim/mmr.hpp"
#include "mmsim/sim.hpp"

namespace {

void print_result(const char* name, const mmsim::SimResult& result) {
    std::cout << name << " events=" << result.events << " fills=" << result.fills
              << " inventory_lots=" << result.account.inventory_lots()
              << " cash_units=" << result.account.cash_units()
              << " fees_units=" << result.account.fees_units()
              << " mark_ticks=" << result.last_mark_ticks << " mtm_units=" << result.mtm_units
              << " killed=" << (result.killed ? 1 : 0) << '\n';
}

}  // namespace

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

    mmsim::BaselineConfig baseline;
    mmsim::InventoryConfig inventory;
    print_result("baseline", mmsim::run_baseline(file.events, baseline));
    print_result("inventory", mmsim::run_inventory(file.events, inventory));
    return 0;
}

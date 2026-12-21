#include <iostream>
#include <string>

#include "mmsim/exchange.hpp"
#include "mmsim/mmr.hpp"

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

    mmsim::SimulatedExchange exchange;
    const mmsim::ReplayStats stats = mmsim::replay_market(exchange, file.events);

    std::cout << "events=" << stats.events << " snapshots=" << stats.snapshots
              << " trades=" << stats.trades;
    if (const auto bid = exchange.public_book().best_bid_ticks()) {
        std::cout << " best_bid=" << *bid;
    } else {
        std::cout << " best_bid=none";
    }
    if (const auto ask = exchange.public_book().best_ask_ticks()) {
        std::cout << " best_ask=" << *ask;
    } else {
        std::cout << " best_ask=none";
    }
    if (const auto mid = exchange.public_book().mid_ticks()) {
        std::cout << " mid=" << *mid;
    }
    std::cout << '\n';
    return 0;
}

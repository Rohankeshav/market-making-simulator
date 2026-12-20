#include <iostream>
#include <string>

#include "mmsim/convert.hpp"
#include "mmsim/mmr.hpp"
#include "orderbook/matching.hpp"
#include "orderbook/replay.hpp"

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

    mmsim::SyntheticBookConverter converter;
    const auto messages = converter.convert_all(file.events);

    orderbook::MatchingEngine engine;
    const orderbook::ReplayResult result = orderbook::replay(engine, messages);

    const auto best_bid = engine.book().best_bid();
    const auto best_ask = engine.book().best_ask();

    std::cout << "events=" << file.events.size() << " messages=" << messages.size()
              << " applied=" << result.applied << " rejected=" << result.rejected
              << " trades=" << result.trades.size();
    if (best_bid.has_value()) {
        std::cout << " best_bid=" << best_bid->ticks;
    } else {
        std::cout << " best_bid=none";
    }
    if (best_ask.has_value()) {
        std::cout << " best_ask=" << best_ask->ticks;
    } else {
        std::cout << " best_ask=none";
    }
    std::cout << '\n';
    return 0;
}

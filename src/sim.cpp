#include "mmsim/sim.hpp"

#include <variant>

namespace mmsim {
namespace {

void apply_new_fills(SimulatedExchange& exchange, Account& account, std::size_t& seen) {
    const auto& fills = exchange.fills();
    while (seen < fills.size()) {
        account.apply(fills[seen]);
        ++seen;
    }
}

void refresh_baseline(SimulatedExchange& exchange, const Account& account,
                      const BaselineConfig& config) {
    const QuoteIntent intent = baseline_quotes(exchange.public_book(), account, config);
    exchange.cancel_bid();
    exchange.cancel_ask();
    if (intent.quote_bid) {
        (void)exchange.place_bid(intent.bid_ticks, intent.quantity_lots);
    }
    if (intent.quote_ask) {
        (void)exchange.place_ask(intent.ask_ticks, intent.quantity_lots);
    }
}

}  // namespace

SimResult run_baseline(const std::vector<Event>& events, const BaselineConfig& config) {
    SimulatedExchange exchange;
    Account account;
    std::size_t seen = 0;
    SimResult result;

    for (const Event& event : events) {
        exchange.apply(event);
        apply_new_fills(exchange, account, seen);
        if (std::holds_alternative<SnapshotEvent>(event)) {
            refresh_baseline(exchange, account, config);
        }
        ++result.events;
    }

    result.account = account;
    result.fills = static_cast<std::size_t>(account.fill_count());
    if (const auto mid = exchange.public_book().mid_ticks()) {
        result.last_mark_ticks = *mid;
        result.mtm_units = account.mark_to_market(*mid);
    }
    return result;
}

}  // namespace mmsim

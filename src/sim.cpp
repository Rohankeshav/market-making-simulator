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

void place_intent(SimulatedExchange& exchange, const QuoteIntent& intent, bool replace_always) {
    const bool bid_same = exchange.bid_quote().live && intent.quote_bid &&
                          exchange.bid_quote().price_ticks == intent.bid_ticks &&
                          exchange.bid_quote().quantity_lots == intent.quantity_lots;
    const bool ask_same = exchange.ask_quote().live && intent.quote_ask &&
                          exchange.ask_quote().price_ticks == intent.ask_ticks &&
                          exchange.ask_quote().quantity_lots == intent.quantity_lots;

    if (replace_always || !bid_same) {
        exchange.cancel_bid();
        if (intent.quote_bid) {
            (void)exchange.place_bid(intent.bid_ticks, intent.quantity_lots);
        }
    }
    if (replace_always || !ask_same) {
        exchange.cancel_ask();
        if (intent.quote_ask) {
            (void)exchange.place_ask(intent.ask_ticks, intent.quantity_lots);
        }
    }
}

SimResult finish(SimulatedExchange& exchange, const Account& account, std::size_t events,
                 bool killed) {
    SimResult result;
    result.account = account;
    result.events = events;
    result.fills = static_cast<std::size_t>(account.fill_count());
    result.killed = killed;
    if (const auto mid = exchange.public_book().mid_ticks()) {
        result.last_mark_ticks = *mid;
        result.mtm_units = account.mark_to_market(*mid);
    }
    return result;
}

}  // namespace

SimResult run_baseline(const std::vector<Event>& events, const BaselineConfig& config) {
    SimulatedExchange exchange;
    Account account;
    std::size_t seen = 0;
    std::size_t n = 0;

    for (const Event& event : events) {
        exchange.apply(event);
        apply_new_fills(exchange, account, seen);
        if (std::holds_alternative<SnapshotEvent>(event)) {
            place_intent(exchange, baseline_quotes(exchange.public_book(), account, config), true);
        }
        ++n;
    }
    return finish(exchange, account, n, false);
}

SimResult run_inventory(const std::vector<Event>& events, const InventoryConfig& config) {
    SimulatedExchange exchange;
    Account account;
    std::size_t seen = 0;
    std::size_t n = 0;
    bool killed = false;

    for (const Event& event : events) {
        exchange.apply(event);
        apply_new_fills(exchange, account, seen);

        if (const auto mid = exchange.public_book().mid_ticks()) {
            if (account.mark_to_market(*mid) <= -config.max_loss_units) {
                killed = true;
            }
        }

        if (killed) {
            exchange.cancel_bid();
            exchange.cancel_ask();
        } else if (std::holds_alternative<SnapshotEvent>(event) || seen > 0) {
            // Refresh on snapshots, and after fills so a partial fill can resize.
            place_intent(exchange, inventory_quotes(exchange.public_book(), account, config),
                         false);
        }
        ++n;
    }
    return finish(exchange, account, n, killed);
}

}  // namespace mmsim

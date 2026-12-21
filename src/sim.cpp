#include "mmsim/sim.hpp"

#include <algorithm>
#include <variant>

namespace mmsim {
namespace {

struct PendingAdverse {
    char side{'B'};
    std::int64_t fill_mid{0};
    int snapshots_left{0};
};

void apply_new_fills(SimulatedExchange& exchange, Account& account, std::size_t& seen,
                     ReplayMetrics* metrics, std::vector<PendingAdverse>* pending, int horizon) {
    const auto& fills = exchange.fills();
    while (seen < fills.size()) {
        const Fill& fill = fills[seen];
        account.apply(fill);
        if (metrics != nullptr) {
            metrics->filled_lots += fill.quantity_lots;
        }
        if (pending != nullptr) {
            if (const auto mid = exchange.public_book().mid_ticks()) {
                pending->push_back(PendingAdverse{fill.side, *mid, horizon});
            }
        }
        ++seen;
    }
}

void cancel_both(SimulatedExchange& exchange) {
    exchange.cancel_bid();
    exchange.cancel_ask();
}

// Cancel every side that will change, then place. Cancelling first means a
// new bid is never submitted while our previous ask is still resting.
void refresh_quotes(SimulatedExchange& exchange, const QuoteIntent& intent, bool replace_always,
                    ReplayMetrics* metrics) {
    const bool bid_same = exchange.bid_quote().live && intent.quote_bid &&
                          exchange.bid_quote().price_ticks == intent.bid_ticks &&
                          exchange.bid_quote().quantity_lots == intent.quantity_lots;
    const bool ask_same = exchange.ask_quote().live && intent.quote_ask &&
                          exchange.ask_quote().price_ticks == intent.ask_ticks &&
                          exchange.ask_quote().quantity_lots == intent.quantity_lots;
    const bool replace_bid = replace_always || !bid_same;
    const bool replace_ask = replace_always || !ask_same;

    if (replace_bid) {
        exchange.cancel_bid();
    }
    if (replace_ask) {
        exchange.cancel_ask();
    }
    if (replace_bid && intent.quote_bid) {
        if (exchange.place_bid(intent.bid_ticks, intent.quantity_lots).accepted && metrics != nullptr) {
            ++metrics->quote_updates;
        }
    }
    if (replace_ask && intent.quote_ask) {
        if (exchange.place_ask(intent.ask_ticks, intent.quantity_lots).accepted && metrics != nullptr) {
            ++metrics->quote_updates;
        }
    }
}

void sample_snapshot(const SimulatedExchange& exchange, const Account& account, ReplayMetrics* metrics,
                     std::int64_t& peak_mtm, bool& have_peak, std::vector<PendingAdverse>* pending) {
    if (metrics == nullptr) {
        return;
    }
    const std::int64_t inv_lots = account.inventory_lots();
    metrics->inventory_min =
        metrics->inventory_samples == 0 ? inv_lots : std::min(metrics->inventory_min, inv_lots);
    metrics->inventory_max =
        metrics->inventory_samples == 0 ? inv_lots : std::max(metrics->inventory_max, inv_lots);
    metrics->inventory_sum_abs += inv_lots < 0 ? -inv_lots : inv_lots;
    ++metrics->inventory_samples;

    std::int64_t mtm = account.cash_units();
    if (const auto mid = exchange.public_book().mid_ticks()) {
        mtm = account.mark_to_market(*mid);
    }
    if (!have_peak || mtm > peak_mtm) {
        peak_mtm = mtm;
        have_peak = true;
    }
    const std::int64_t drawdown = peak_mtm - mtm;
    if (drawdown > metrics->max_drawdown_units) {
        metrics->max_drawdown_units = drawdown;
    }

    if (pending == nullptr) {
        return;
    }
    if (const auto mid = exchange.public_book().mid_ticks()) {
        for (PendingAdverse& item : *pending) {
            if (item.snapshots_left <= 0) {
                continue;
            }
            --item.snapshots_left;
            if (item.snapshots_left == 0) {
                const std::int64_t move = *mid - item.fill_mid;
                // Buy: adverse if mid falls. Sell: adverse if mid rises.
                metrics->adverse_sum_ticks += (item.side == 'B') ? -move : move;
                ++metrics->adverse_count;
            }
        }
    }
}

SimResult finish(SimulatedExchange& exchange, const Account& account, std::size_t events, bool killed) {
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

SimResult run_replay(const std::vector<Event>& events, bool inventory, const BaselineConfig& baseline,
                     const InventoryConfig& skew, ReplayMetrics* metrics, int horizon,
                     std::int64_t maker_fee_ppm) {
    SimulatedExchange exchange;
    exchange.set_maker_fee_ppm(maker_fee_ppm);
    Account account;
    std::size_t seen = 0;
    std::size_t n = 0;
    bool killed = false;
    std::int64_t peak_mtm = 0;
    bool have_peak = false;
    std::vector<PendingAdverse> pending;
    if (metrics != nullptr) {
        *metrics = ReplayMetrics{};
    }

    for (const Event& event : events) {
        exchange.apply(event);
        const std::size_t fills_before = seen;
        apply_new_fills(exchange, account, seen, metrics, metrics == nullptr ? nullptr : &pending,
                        horizon);
        const bool filled_now = seen > fills_before;

        if (inventory) {
            if (const auto mid = exchange.public_book().mid_ticks()) {
                if (account.mark_to_market(*mid) <= -skew.max_loss_units) {
                    killed = true;
                }
            }
        }

        if (inventory && killed) {
            cancel_both(exchange);
        } else if (!inventory && std::holds_alternative<SnapshotEvent>(event)) {
            refresh_quotes(exchange, baseline_quotes(exchange.public_book(), account, baseline), true,
                           metrics);
        } else if (inventory &&
                   (std::holds_alternative<SnapshotEvent>(event) || filled_now)) {
            refresh_quotes(exchange, inventory_quotes(exchange.public_book(), account, skew), false,
                           metrics);
        }

        if (std::holds_alternative<SnapshotEvent>(event)) {
            sample_snapshot(exchange, account, metrics, peak_mtm, have_peak,
                            metrics == nullptr ? nullptr : &pending);
        }
        ++n;
    }
    return finish(exchange, account, n, killed);
}

}  // namespace

SimResult run_baseline(const std::vector<Event>& events, const BaselineConfig& config,
                       ReplayMetrics* metrics, int adverse_horizon_snapshots,
                       std::int64_t maker_fee_ppm) {
    return run_replay(events, false, config, InventoryConfig{}, metrics, adverse_horizon_snapshots,
                      maker_fee_ppm);
}

SimResult run_inventory(const std::vector<Event>& events, const InventoryConfig& config,
                        ReplayMetrics* metrics, int adverse_horizon_snapshots,
                        std::int64_t maker_fee_ppm) {
    return run_replay(events, true, config.base, config, metrics, adverse_horizon_snapshots,
                      maker_fee_ppm);
}

}  // namespace mmsim

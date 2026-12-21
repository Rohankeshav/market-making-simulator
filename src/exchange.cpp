#include "mmsim/exchange.hpp"

#include <variant>

#include "mmsim/fill.hpp"

namespace mmsim {

void SimulatedExchange::apply(const Event& event) {
    if (const auto* snap = std::get_if<SnapshotEvent>(&event)) {
        on_snapshot(*snap);
    } else {
        on_trade(std::get<TradeEvent>(event));
    }
    ++events_applied_;
}

PlaceResult SimulatedExchange::place_bid(std::int64_t price_ticks, std::int64_t quantity_lots) {
    return place(bid_, 'B', price_ticks, quantity_lots);
}

PlaceResult SimulatedExchange::place_ask(std::int64_t price_ticks, std::int64_t quantity_lots) {
    return place(ask_, 'S', price_ticks, quantity_lots);
}

void SimulatedExchange::set_maker_fee_ppm(std::int64_t fee_ppm) noexcept {
    maker_fee_ppm_ = fee_ppm < 0 ? 0 : fee_ppm;
}

void SimulatedExchange::cancel_bid() { cancel(bid_); }

void SimulatedExchange::cancel_ask() { cancel(ask_); }

PlaceResult SimulatedExchange::place(RestingQuote& slot, char side, std::int64_t price_ticks,
                                     std::int64_t quantity_lots) {
    PlaceResult result;
    if (!book_.has_snapshot()) {
        result.reason = "no public snapshot yet";
        return result;
    }
    if (price_ticks <= 0 || quantity_lots <= 0) {
        result.reason = "price and quantity must be positive";
        return result;
    }

    const auto best_bid = book_.best_bid_ticks();
    const auto best_ask = book_.best_ask_ticks();
    if (side == 'B' && best_ask.has_value() && price_ticks >= *best_ask) {
        result.reason = "bid would cross the public ask; M2 quotes are maker-only";
        return result;
    }
    if (side == 'S' && best_bid.has_value() && price_ticks <= *best_bid) {
        result.reason = "ask would cross the public bid; M2 quotes are maker-only";
        return result;
    }

    cancel(slot);

    // Our bid and ask live in the same matching engine. If a new bid is priced
    // through our resting ask, the engine would match us against ourselves and
    // the fill model would not see that trade. Cancel the opposite quote first.
    if (side == 'B' && ask_.live && price_ticks >= ask_.price_ticks) {
        cancel(ask_);
    }
    if (side == 'S' && bid_.live && price_ticks <= bid_.price_ticks) {
        cancel(bid_);
    }

    const std::uint64_t id = next_our_id_++;
    const orderbook::Side ob_side = side == 'B' ? orderbook::Side::Buy : orderbook::Side::Sell;
    const orderbook::SubmitResult submitted = engine_.submit(
        orderbook::Order::limit(orderbook::OrderId{id}, ob_side, orderbook::Price{price_ticks},
                                orderbook::Quantity{quantity_lots}));
    if (!submitted.accepted() || !submitted.rested) {
        result.reason = "matching engine refused the quote";
        return result;
    }

    // Join the back of whatever the public book currently displays at this
    // price. A new price inside the spread shows 0 displayed size, so we are
    // alone at the front.
    const std::int64_t displayed = book_.quantity_at(side, price_ticks);
    slot.join(side, price_ticks, quantity_lots, displayed, id);
    result.accepted = true;
    return result;
}

void SimulatedExchange::cancel(RestingQuote& slot) {
    if (!slot.live) {
        return;
    }
    (void)engine_.cancel(orderbook::OrderId{slot.order_id});
    slot.clear();
}

void SimulatedExchange::on_snapshot(const SnapshotEvent& snap) {
    book_.apply_snapshot(snap);
    if (bid_.live) {
        bid_.on_snapshot_size(book_.quantity_at('B', bid_.price_ticks));
    }
    if (ask_.live) {
        ask_.on_snapshot_size(book_.quantity_at('S', ask_.price_ticks));
    }
}

void SimulatedExchange::sync_engine(const RestingQuote& before, const RestingQuote& after) {
    if (!before.live) {
        return;
    }
    if (!after.live) {
        (void)engine_.cancel(orderbook::OrderId{before.order_id});
        return;
    }
    if (after.quantity_lots != before.quantity_lots) {
        (void)engine_.modify(orderbook::OrderId{before.order_id},
                             orderbook::Price{after.price_ticks},
                             orderbook::Quantity{after.quantity_lots});
    }
}

void SimulatedExchange::on_trade(const TradeEvent& trade) {
    book_.apply_trade(trade);

    const RestingQuote bid_before = bid_;
    auto bid_fills = apply_trade_to_quote(bid_, trade, maker_fee_ppm_);
    sync_engine(bid_before, bid_);
    fills_.insert(fills_.end(), bid_fills.begin(), bid_fills.end());

    const RestingQuote ask_before = ask_;
    auto ask_fills = apply_trade_to_quote(ask_, trade, maker_fee_ppm_);
    sync_engine(ask_before, ask_);
    fills_.insert(fills_.end(), ask_fills.begin(), ask_fills.end());
}

ReplayStats replay_market(SimulatedExchange& exchange, const std::vector<Event>& events) {
    ReplayStats stats;
    for (const Event& event : events) {
        exchange.apply(event);
        ++stats.events;
        if (std::holds_alternative<SnapshotEvent>(event)) {
            ++stats.snapshots;
        } else {
            ++stats.trades;
        }
    }
    return stats;
}

}  // namespace mmsim

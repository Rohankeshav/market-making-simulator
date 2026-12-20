#include "mmsim/exchange.hpp"

#include <variant>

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

void SimulatedExchange::on_trade(const TradeEvent& trade) {
    book_.apply_trade(trade);
    // A sell aggressor trades against bids; a buy aggressor trades against asks.
    if (trade.side == 'S' && bid_.live && bid_.price_ticks == trade.price_ticks) {
        (void)bid_.advance_on_trade(trade.quantity_lots);
    }
    if (trade.side == 'B' && ask_.live && ask_.price_ticks == trade.price_ticks) {
        (void)ask_.advance_on_trade(trade.quantity_lots);
    }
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

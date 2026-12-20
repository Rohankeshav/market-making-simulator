#include "mmsim/convert.hpp"

namespace mmsim {
namespace {

[[nodiscard]] orderbook::Message make_cancel(std::uint64_t id) {
    orderbook::Message msg;
    msg.type = orderbook::MessageType::Cancel;
    msg.id = orderbook::OrderId{id};
    return msg;
}

[[nodiscard]] orderbook::Message make_add(std::uint64_t id, orderbook::Side side,
                                          std::int64_t price_ticks, std::int64_t qty_lots) {
    orderbook::Message msg;
    msg.type = orderbook::MessageType::Add;
    msg.id = orderbook::OrderId{id};
    msg.side = side;
    msg.price = orderbook::Price{price_ticks};
    msg.quantity = orderbook::Quantity{qty_lots};
    return msg;
}

void cancel_side(std::vector<orderbook::Message>& out, std::uint64_t* ids) {
    for (int i = 0; i < kBookLevels; ++i) {
        if (ids[i] != 0) {
            out.push_back(make_cancel(ids[i]));
            ids[i] = 0;
        }
    }
}

void add_side(std::vector<orderbook::Message>& out, std::uint64_t& next_id, std::uint64_t* ids,
              orderbook::Side side, const Level* levels) {
    for (int i = 0; i < kBookLevels; ++i) {
        if (levels[i].quantity_lots <= 0) {
            ids[i] = 0;
            continue;
        }
        const std::uint64_t id = next_id++;
        ids[i] = id;
        out.push_back(make_add(id, side, levels[i].price_ticks, levels[i].quantity_lots));
    }
}

}  // namespace

std::vector<orderbook::Message> SyntheticBookConverter::convert_snapshot(
    const SnapshotEvent& snap) {
    std::vector<orderbook::Message> out;
    out.reserve(static_cast<std::size_t>(kBookLevels) * 4);
    cancel_side(out, bid_ids);
    cancel_side(out, ask_ids);
    add_side(out, next_order_id, bid_ids, orderbook::Side::Buy, snap.bids);
    add_side(out, next_order_id, ask_ids, orderbook::Side::Sell, snap.asks);
    return out;
}

orderbook::Message SyntheticBookConverter::convert_trade(const TradeEvent& trade) {
    orderbook::Message msg;
    msg.type = orderbook::MessageType::Market;
    msg.id = orderbook::OrderId{next_order_id++};
    msg.side = trade.side == 'B' ? orderbook::Side::Buy : orderbook::Side::Sell;
    msg.price = orderbook::Price{0};
    msg.quantity = orderbook::Quantity{trade.quantity_lots};
    return msg;
}

std::vector<orderbook::Message> SyntheticBookConverter::convert_all(
    const std::vector<Event>& events) {
    std::vector<orderbook::Message> out;
    for (const Event& event : events) {
        if (const auto* snap = std::get_if<SnapshotEvent>(&event)) {
            auto msgs = convert_snapshot(*snap);
            out.insert(out.end(), msgs.begin(), msgs.end());
        } else {
            out.push_back(convert_trade(std::get<TradeEvent>(event)));
        }
    }
    return out;
}

}  // namespace mmsim

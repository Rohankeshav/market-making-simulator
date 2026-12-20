#pragma once

#include <cstdint>
#include <vector>

#include "mmsim/mmr.hpp"
#include "orderbook/message.hpp"

namespace mmsim {

// Turns MMR events into the P4 order-book message format.
//
// Snapshots are not order-by-order feeds. This converter builds a *synthetic*
// book: each snapshot cancels the previous synthetic resting orders and adds
// one resting limit order per non-empty level. Trades become market orders on
// the aggressor side.
//
// Limits (read before trusting fills from this path):
// - Queue position inside a price level is unknown; each level is one order.
// - Depth beyond five levels is absent.
// - Between snapshots the true book moved in ways we never see.
// - Feeding synthetic market orders into the rebuilt book does not reproduce
//   exchange trade prices or sizes; that fill model is M3's job. M1 only
//   proves the bytes convert and the engine accepts the messages.
struct SyntheticBookConverter {
    std::uint64_t next_order_id{1};

    // Active synthetic resting order ids from the last snapshot (0 = empty).
    std::uint64_t bid_ids[kBookLevels]{};
    std::uint64_t ask_ids[kBookLevels]{};

    [[nodiscard]] std::vector<orderbook::Message> convert_snapshot(const SnapshotEvent& snap);
    [[nodiscard]] orderbook::Message convert_trade(const TradeEvent& trade);
    [[nodiscard]] std::vector<orderbook::Message> convert_all(const std::vector<Event>& events);
};

}  // namespace mmsim

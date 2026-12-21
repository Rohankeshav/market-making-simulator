#pragma once

#include <cstdint>
#include <vector>

#include "mmsim/fees.hpp"
#include "mmsim/mmr.hpp"
#include "mmsim/queue.hpp"

namespace mmsim {

struct Fill {
    char side{'B'};  // our side: 'B' we bought, 'S' we sold
    std::int64_t price_ticks{0};
    std::int64_t quantity_lots{0};
    std::int64_t fee_units{0};  // maker fee in price_ticks * lots units
    TimestampUs ts_exchange{0};
    std::uint64_t trade_id{0};
};

// Apply one public trade to one of our resting quotes.
//
// At our price: queue model from M2. Size that remains after qty_ahead fills
// us, up to our remaining quantity (partial fills allowed).
// Through our price: a sell print below our bid, or a buy print above our ask,
// means the market traded worse than our quote. We fill the remaining quote
// in full. That is a counterfactual: the historical tape did not include us.
//
// Returns fills produced (0 or 1). Updates `quote` remaining size and
// qty_ahead. Does not touch the matching engine; the caller does.
[[nodiscard]] std::vector<Fill> apply_trade_to_quote(RestingQuote& quote, const TradeEvent& trade,
                                                     std::int64_t maker_fee_ppm = kMakerFeePpm);

}  // namespace mmsim

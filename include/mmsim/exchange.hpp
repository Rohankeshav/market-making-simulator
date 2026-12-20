#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "mmsim/book_view.hpp"
#include "mmsim/mmr.hpp"
#include "mmsim/queue.hpp"
#include "orderbook/matching.hpp"

namespace mmsim {

struct PlaceResult {
    bool accepted{false};
    std::string reason;
};

// Simulated exchange view for replay.
//
// PublicBook holds the recorded market. The pinned MatchingEngine holds only
// OUR resting quotes. Snapshot levels are not inserted into the engine: a
// single synthetic order per price cannot grow without losing time priority
// (P4 modify-up requeues), which would put public size behind us.
//
// Trades update the public book and advance queue position. They do not fill
// our quotes in M2; that is the M3 fill model.
class SimulatedExchange {
  public:
    void apply(const Event& event);

    [[nodiscard]] PlaceResult place_bid(std::int64_t price_ticks, std::int64_t quantity_lots);
    [[nodiscard]] PlaceResult place_ask(std::int64_t price_ticks, std::int64_t quantity_lots);
    void cancel_bid();
    void cancel_ask();

    [[nodiscard]] const PublicBook& public_book() const noexcept { return book_; }
    [[nodiscard]] const RestingQuote& bid_quote() const noexcept { return bid_; }
    [[nodiscard]] const RestingQuote& ask_quote() const noexcept { return ask_; }
    [[nodiscard]] const orderbook::MatchingEngine& our_engine() const noexcept { return engine_; }

    [[nodiscard]] std::size_t events_applied() const noexcept { return events_applied_; }

  private:
    PublicBook book_;
    orderbook::MatchingEngine engine_;
    RestingQuote bid_;
    RestingQuote ask_;
    std::uint64_t next_our_id_{1'000'000'000ULL};
    std::size_t events_applied_{0};

    PlaceResult place(RestingQuote& slot, char side, std::int64_t price_ticks,
                      std::int64_t quantity_lots);
    void cancel(RestingQuote& slot);
    void on_snapshot(const SnapshotEvent& snap);
    void on_trade(const TradeEvent& trade);
};

struct ReplayStats {
    std::size_t events{0};
    std::size_t snapshots{0};
    std::size_t trades{0};
};

[[nodiscard]] ReplayStats replay_market(SimulatedExchange& exchange, const std::vector<Event>& events);

}  // namespace mmsim

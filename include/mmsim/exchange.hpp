#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "mmsim/book_view.hpp"
#include "mmsim/fill.hpp"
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
// Trades update the public book, advance queue position, and may fill our
// quotes under the M3 fill model (at or through our price, partial fills,
// maker fees).
class SimulatedExchange {
  public:
    void apply(const Event& event);

    [[nodiscard]] PlaceResult place_bid(std::int64_t price_ticks, std::int64_t quantity_lots);
    [[nodiscard]] PlaceResult place_ask(std::int64_t price_ticks, std::int64_t quantity_lots);
    void cancel_bid();
    void cancel_ask();

    // Maker fee rate in parts per million of notional. Default is the cited
    // VIP 0 rate, 200 ppm. Sensitivity runs may set another non-negative rate.
    void set_maker_fee_ppm(std::int64_t fee_ppm) noexcept;
    [[nodiscard]] std::int64_t maker_fee_ppm() const noexcept { return maker_fee_ppm_; }

    [[nodiscard]] const PublicBook& public_book() const noexcept { return book_; }
    [[nodiscard]] const RestingQuote& bid_quote() const noexcept { return bid_; }
    [[nodiscard]] const RestingQuote& ask_quote() const noexcept { return ask_; }
    [[nodiscard]] const orderbook::MatchingEngine& our_engine() const noexcept { return engine_; }

    [[nodiscard]] std::size_t events_applied() const noexcept { return events_applied_; }
    [[nodiscard]] const std::vector<Fill>& fills() const noexcept { return fills_; }

  private:
    PublicBook book_;
    orderbook::MatchingEngine engine_;
    RestingQuote bid_;
    RestingQuote ask_;
    std::uint64_t next_our_id_{1'000'000'000ULL};
    std::size_t events_applied_{0};
    std::vector<Fill> fills_;
    std::int64_t maker_fee_ppm_{200};

    PlaceResult place(RestingQuote& slot, char side, std::int64_t price_ticks,
                      std::int64_t quantity_lots);
    void cancel(RestingQuote& slot);
    void on_snapshot(const SnapshotEvent& snap);
    void on_trade(const TradeEvent& trade);
    void sync_engine(const RestingQuote& before, const RestingQuote& after);
};

struct ReplayStats {
    std::size_t events{0};
    std::size_t snapshots{0};
    std::size_t trades{0};
};

[[nodiscard]] ReplayStats replay_market(SimulatedExchange& exchange, const std::vector<Event>& events);

}  // namespace mmsim

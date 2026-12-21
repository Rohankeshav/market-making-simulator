#pragma once

#include <cstdint>
#include <optional>

#include "mmsim/mmr.hpp"

namespace mmsim {

// Visible top-of-book reconstructed from Tardis `book_snapshot_5` rows.
//
// This is not an L3 book: each level is an aggregated size, not a queue of
// named orders. Depth beyond five levels is unknown. Between snapshots the
// true book can change in ways the recording never shows.
class PublicBook {
  public:
    void apply_snapshot(const SnapshotEvent& snap);

    // Reduce displayed size at the trade price on the resting side.
    // A sell aggressor hits bids; a buy aggressor lifts asks.
    // Size is clamped at 0: a trade can print against liquidity the last
    // snapshot no longer shows, or against hidden size.
    void apply_trade(const TradeEvent& trade);

    [[nodiscard]] bool has_snapshot() const noexcept { return has_snapshot_; }

    [[nodiscard]] const Level& bid(int level) const;  // 0 = best
    [[nodiscard]] const Level& ask(int level) const;

    [[nodiscard]] std::optional<std::int64_t> best_bid_ticks() const;
    [[nodiscard]] std::optional<std::int64_t> best_ask_ticks() const;

    // Mid in ticks. Present only when both sides have a positive best price.
    // Integer division truncates toward zero; quoting later uses this same mid.
    [[nodiscard]] std::optional<std::int64_t> mid_ticks() const;

    // Displayed size at an exact price on `side`. 0 if that price is not in
    // the five visible levels (including prices better than the touch, which
    // the snapshot would have shown if they existed).
    [[nodiscard]] std::int64_t quantity_at(char side, std::int64_t price_ticks) const;

    [[nodiscard]] const SnapshotEvent& last_snapshot() const { return last_; }

  private:
    bool has_snapshot_{false};
    SnapshotEvent last_{};
};

}  // namespace mmsim

#pragma once

#include <cstdint>

#include "mmsim/fill.hpp"

namespace mmsim {

// Cash, inventory, and mark-to-market PnL.
//
// Units: cash and fees are in price_ticks * quantity_lots. Inventory is lots.
// Convert to USDT with the MMR header scales when reporting.
//
// Identity checked by tests:
//   mtm = cash + inventory_lots * mark_ticks
// Fees are already subtracted from cash, so mtm is after fees.
class Account {
  public:
    void apply(const Fill& fill);

    [[nodiscard]] std::int64_t inventory_lots() const noexcept { return inventory_lots_; }
    [[nodiscard]] std::int64_t cash_units() const noexcept { return cash_units_; }
    [[nodiscard]] std::int64_t fees_units() const noexcept { return fees_units_; }
    [[nodiscard]] std::int64_t fill_count() const noexcept { return fill_count_; }
    [[nodiscard]] std::int64_t bought_lots() const noexcept { return bought_lots_; }
    [[nodiscard]] std::int64_t sold_lots() const noexcept { return sold_lots_; }

    [[nodiscard]] std::int64_t mark_to_market(std::int64_t mark_ticks) const noexcept {
        return cash_units_ + inventory_lots_ * mark_ticks;
    }

  private:
    std::int64_t inventory_lots_{0};
    std::int64_t cash_units_{0};
    std::int64_t fees_units_{0};
    std::int64_t fill_count_{0};
    std::int64_t bought_lots_{0};
    std::int64_t sold_lots_{0};
};

}  // namespace mmsim

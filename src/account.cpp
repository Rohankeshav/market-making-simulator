#include "mmsim/account.hpp"

namespace mmsim {

void Account::apply(const Fill& fill) {
    const std::int64_t notional = fill.price_ticks * fill.quantity_lots;
    if (fill.side == 'B') {
        inventory_lots_ += fill.quantity_lots;
        cash_units_ -= notional;
        bought_lots_ += fill.quantity_lots;
    } else {
        inventory_lots_ -= fill.quantity_lots;
        cash_units_ += notional;
        sold_lots_ += fill.quantity_lots;
    }
    cash_units_ -= fill.fee_units;
    fees_units_ += fill.fee_units;
    ++fill_count_;
}

}  // namespace mmsim

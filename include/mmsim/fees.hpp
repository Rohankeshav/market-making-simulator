#pragma once

#include <cstdint>

namespace mmsim {

// Binance USDⓈ-M futures, Regular User (VIP 0), USDT-margined contracts.
// Source: https://www.binance.com/en/fee/futureFee
// Also restated in Binance FAQ
// https://www.binance.com/en/support/faq/detail/360033544231
// Regular maker 0.0200%, taker 0.0500%. BNB 10% discount is not applied.
//
// Stored as parts-per-million of notional: 0.0200% = 200 ppm, 0.0500% = 500 ppm.
inline constexpr std::int64_t kMakerFeePpm = 200;
inline constexpr std::int64_t kTakerFeePpm = 500;

// Same truncation as maker_fee_units, at a caller-chosen rate. Used by fee
// sensitivity runs. Negative rates are treated as zero.
[[nodiscard]] constexpr std::int64_t maker_fee_units_at_ppm(std::int64_t price_ticks,
                                                            std::int64_t quantity_lots,
                                                            std::int64_t fee_ppm) noexcept {
    if (price_ticks <= 0 || quantity_lots <= 0 || fee_ppm <= 0) {
        return 0;
    }
    return (price_ticks * quantity_lots * fee_ppm) / 1'000'000;
}

// Notional in (price_ticks * quantity_lots). Fee uses integer division toward
// zero in those same units. Scale back to USDT with price_decimals and
// quantity_scale from the MMR header.
[[nodiscard]] constexpr std::int64_t maker_fee_units(std::int64_t price_ticks,
                                                     std::int64_t quantity_lots) noexcept {
    return maker_fee_units_at_ppm(price_ticks, quantity_lots, kMakerFeePpm);
}

[[nodiscard]] constexpr std::int64_t taker_fee_units(std::int64_t price_ticks,
                                                     std::int64_t quantity_lots) noexcept {
    if (price_ticks <= 0 || quantity_lots <= 0) {
        return 0;
    }
    return (price_ticks * quantity_lots * kTakerFeePpm) / 1'000'000;
}

}  // namespace mmsim

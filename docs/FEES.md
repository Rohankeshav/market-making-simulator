# Maker and taker fees

ETHUSDT in this project is a Binance **USDⓈ-M** perpetual margined in USDT.

Published schedule (read for this repo from the official pages):

- Fee table: https://www.binance.com/en/fee/futureFee
- Calculation notes: https://www.binance.com/en/support/faq/detail/360033544231

Regular User (VIP 0), USDT-margined:

| Role | Rate | ppm of notional |
|---|---|---|
| Maker | 0.0200% | 200 |
| Taker | 0.0500% | 500 |

This simulator quotes resting (maker) orders, so fills use the **maker** rate. The 10% BNB
discount is **not** applied. Liquidity-provider rebates are **not** applied: those require
program enrollment and volume tiers we do not assume.

Fee formula used in code:

```
fee_units = (price_ticks * quantity_lots * 200) / 1_000_000
```

Integer division truncates toward zero. `fee_units` is in the same units as
`price_ticks * quantity_lots`. Convert to USDT with the MMR header:
`usdt = fee_units / (10^price_decimals * quantity_scale)`.

Rates can change. If Binance updates the table, re-read the source and update `fees.hpp`.

M6 sensitivity runs used 0 ppm, 200 ppm, and 400 ppm. The default reported result is 200 ppm.
See [WALKTHROUGH_M6.md](WALKTHROUGH_M6.md).

#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace mmsim {

inline constexpr int kBookLevels = 5;

// Microseconds since the Unix epoch, UTC. Same unit Tardis uses in its CSVs.
using TimestampUs = std::int64_t;

struct Level {
    std::int64_t price_ticks{0};
    std::int64_t quantity_lots{0};

    friend constexpr bool operator==(const Level&, const Level&) = default;
};

// Top-of-book snapshot: five bid levels then five ask levels.
// Level 0 is the best price on each side.
struct SnapshotEvent {
    TimestampUs ts_exchange{0};
    TimestampUs ts_local{0};
    Level bids[kBookLevels]{};
    Level asks[kBookLevels]{};

    friend constexpr bool operator==(const SnapshotEvent&, const SnapshotEvent&) = default;
};

// One public trade. `side` is the aggressor: 'B' lifted the ask, 'S' hit the bid.
struct TradeEvent {
    TimestampUs ts_exchange{0};
    TimestampUs ts_local{0};
    std::uint64_t trade_id{0};
    char side{'B'};  // 'B' or 'S'
    std::int64_t price_ticks{0};
    std::int64_t quantity_lots{0};

    friend constexpr bool operator==(const TradeEvent&, const TradeEvent&) = default;
};

using Event = std::variant<SnapshotEvent, TradeEvent>;

struct MmrHeader {
    int price_decimals{2};
    std::int64_t quantity_scale{1000};  // 1.0 contract unit = this many lots
    std::string exchange;
    std::string symbol;
};

struct MmrFile {
    MmrHeader header;
    std::vector<Event> events;
};

// Parses one `.mmr` file. Blank lines and `#` comments are ignored.
//
// Header keys (optional, inside comments of the form `# key=value`):
//   price_decimals, quantity_scale, exchange, symbol
//
// Grammar, fields separated by spaces:
//   S <ts_exchange> <ts_local> B <p1> <q1> ... <p5> <q5> A <p1> <q1> ... <p5> <q5>
//   T <ts_exchange> <ts_local> <trade_id> <B|S> <price_ticks> <quantity_lots>
//
// Prices and sizes are already integers (ticks and lots). On failure, `error`
// names the line and the returned file has no events.
[[nodiscard]] MmrFile parse_mmr(std::string_view text, std::string& error);

[[nodiscard]] MmrFile load_mmr(const std::string& path, std::string& error);

[[nodiscard]] std::string format_mmr(const MmrFile& file);

}  // namespace mmsim

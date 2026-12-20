#include "mmsim/mmr.hpp"

#include <cctype>
#include <charconv>
#include <fstream>
#include <sstream>
#include <string>
#include <system_error>

namespace mmsim {
namespace {

[[nodiscard]] bool is_comment_or_blank(std::string_view line) {
    std::size_t i = 0;
    while (i < line.size() && std::isspace(static_cast<unsigned char>(line[i])) != 0) {
        ++i;
    }
    return i == line.size() || line[i] == '#';
}

[[nodiscard]] std::string_view trim(std::string_view line) {
    std::size_t begin = 0;
    while (begin < line.size() && std::isspace(static_cast<unsigned char>(line[begin])) != 0) {
        ++begin;
    }
    std::size_t end = line.size();
    while (end > begin && std::isspace(static_cast<unsigned char>(line[end - 1])) != 0) {
        --end;
    }
    return line.substr(begin, end - begin);
}

[[nodiscard]] bool parse_i64(std::string_view text, std::int64_t& out) {
    const char* first = text.data();
    const char* last = first + text.size();
    auto [ptr, ec] = std::from_chars(first, last, out);
    return ec == std::errc{} && ptr == last;
}

[[nodiscard]] bool parse_u64(std::string_view text, std::uint64_t& out) {
    const char* first = text.data();
    const char* last = first + text.size();
    auto [ptr, ec] = std::from_chars(first, last, out);
    return ec == std::errc{} && ptr == last;
}

[[nodiscard]] bool next_token(std::string_view& line, std::string_view& token) {
    std::size_t i = 0;
    while (i < line.size() && std::isspace(static_cast<unsigned char>(line[i])) != 0) {
        ++i;
    }
    if (i == line.size()) {
        return false;
    }
    std::size_t j = i;
    while (j < line.size() && std::isspace(static_cast<unsigned char>(line[j])) == 0) {
        ++j;
    }
    token = line.substr(i, j - i);
    line.remove_prefix(j);
    return true;
}

void maybe_parse_header_comment(std::string_view line, MmrHeader& header) {
    line = trim(line);
    if (line.empty() || line.front() != '#') {
        return;
    }
    line.remove_prefix(1);
    line = trim(line);
    const auto eq = line.find('=');
    if (eq == std::string_view::npos) {
        return;
    }
    const auto key = trim(line.substr(0, eq));
    const auto value = trim(line.substr(eq + 1));
    if (key == "price_decimals") {
        std::int64_t n = 0;
        if (parse_i64(value, n) && n >= 0 && n <= 18) {
            header.price_decimals = static_cast<int>(n);
        }
    } else if (key == "quantity_scale") {
        std::int64_t n = 0;
        if (parse_i64(value, n) && n > 0) {
            header.quantity_scale = n;
        }
    } else if (key == "exchange") {
        header.exchange = std::string(value);
    } else if (key == "symbol") {
        header.symbol = std::string(value);
    }
}

[[nodiscard]] bool parse_levels(std::string_view& rest, Level* levels, std::string& error,
                                int line_no) {
    for (int i = 0; i < kBookLevels; ++i) {
        std::string_view px_tok;
        std::string_view qty_tok;
        if (!next_token(rest, px_tok) || !next_token(rest, qty_tok)) {
            error = "line " + std::to_string(line_no) + ": expected 5 price/qty pairs";
            return false;
        }
        if (!parse_i64(px_tok, levels[i].price_ticks) ||
            !parse_i64(qty_tok, levels[i].quantity_lots)) {
            error = "line " + std::to_string(line_no) + ": invalid level integer";
            return false;
        }
    }
    return true;
}

[[nodiscard]] bool parse_snapshot_line(std::string_view rest, SnapshotEvent& out, std::string& error,
                                       int line_no) {
    std::string_view tok;
    if (!next_token(rest, tok) || !parse_i64(tok, out.ts_exchange)) {
        error = "line " + std::to_string(line_no) + ": bad S ts_exchange";
        return false;
    }
    if (!next_token(rest, tok) || !parse_i64(tok, out.ts_local)) {
        error = "line " + std::to_string(line_no) + ": bad S ts_local";
        return false;
    }
    if (!next_token(rest, tok) || tok != "B") {
        error = "line " + std::to_string(line_no) + ": expected B before bid levels";
        return false;
    }
    if (!parse_levels(rest, out.bids, error, line_no)) {
        return false;
    }
    if (!next_token(rest, tok) || tok != "A") {
        error = "line " + std::to_string(line_no) + ": expected A before ask levels";
        return false;
    }
    if (!parse_levels(rest, out.asks, error, line_no)) {
        return false;
    }
    if (next_token(rest, tok)) {
        error = "line " + std::to_string(line_no) + ": trailing tokens on S line";
        return false;
    }
    return true;
}

[[nodiscard]] bool parse_trade_line(std::string_view rest, TradeEvent& out, std::string& error,
                                    int line_no) {
    std::string_view tok;
    if (!next_token(rest, tok) || !parse_i64(tok, out.ts_exchange)) {
        error = "line " + std::to_string(line_no) + ": bad T ts_exchange";
        return false;
    }
    if (!next_token(rest, tok) || !parse_i64(tok, out.ts_local)) {
        error = "line " + std::to_string(line_no) + ": bad T ts_local";
        return false;
    }
    if (!next_token(rest, tok) || !parse_u64(tok, out.trade_id)) {
        error = "line " + std::to_string(line_no) + ": bad T trade_id";
        return false;
    }
    if (!next_token(rest, tok) || (tok != "B" && tok != "S")) {
        error = "line " + std::to_string(line_no) + ": T side must be B or S";
        return false;
    }
    out.side = tok.front();
    if (!next_token(rest, tok) || !parse_i64(tok, out.price_ticks)) {
        error = "line " + std::to_string(line_no) + ": bad T price";
        return false;
    }
    if (!next_token(rest, tok) || !parse_i64(tok, out.quantity_lots)) {
        error = "line " + std::to_string(line_no) + ": bad T quantity";
        return false;
    }
    if (next_token(rest, tok)) {
        error = "line " + std::to_string(line_no) + ": trailing tokens on T line";
        return false;
    }
    return true;
}

}  // namespace

MmrFile parse_mmr(std::string_view text, std::string& error) {
    MmrFile file;
    error.clear();
    int line_no = 0;
    std::size_t begin = 0;
    while (begin <= text.size()) {
        std::size_t end = text.find('\n', begin);
        if (end == std::string_view::npos) {
            end = text.size();
        }
        std::string_view line = text.substr(begin, end - begin);
        if (!line.empty() && line.back() == '\r') {
            line.remove_suffix(1);
        }
        ++line_no;
        begin = end + 1;

        if (is_comment_or_blank(line)) {
            maybe_parse_header_comment(line, file.header);
            if (begin > text.size()) {
                break;
            }
            continue;
        }

        line = trim(line);
        std::string_view rest = line;
        std::string_view kind;
        if (!next_token(rest, kind)) {
            continue;
        }
        if (kind == "S") {
            SnapshotEvent snap;
            if (!parse_snapshot_line(rest, snap, error, line_no)) {
                file.events.clear();
                return file;
            }
            file.events.emplace_back(snap);
        } else if (kind == "T") {
            TradeEvent trade;
            if (!parse_trade_line(rest, trade, error, line_no)) {
                file.events.clear();
                return file;
            }
            file.events.emplace_back(trade);
        } else {
            error = "line " + std::to_string(line_no) + ": unknown event type '" +
                    std::string(kind) + "'";
            file.events.clear();
            return file;
        }

        if (begin > text.size()) {
            break;
        }
    }
    return file;
}

MmrFile load_mmr(const std::string& path, std::string& error) {
    std::ifstream in(path);
    if (!in) {
        error = "failed to open " + path;
        return {};
    }
    std::ostringstream ss;
    ss << in.rdbuf();
    return parse_mmr(ss.str(), error);
}

std::string format_mmr(const MmrFile& file) {
    std::ostringstream out;
    out << "# market-making-simulator replay format v1\n";
    out << "# price_decimals=" << file.header.price_decimals << '\n';
    out << "# quantity_scale=" << file.header.quantity_scale << '\n';
    if (!file.header.exchange.empty()) {
        out << "# exchange=" << file.header.exchange << '\n';
    }
    if (!file.header.symbol.empty()) {
        out << "# symbol=" << file.header.symbol << '\n';
    }
    for (const Event& event : file.events) {
        if (const auto* snap = std::get_if<SnapshotEvent>(&event)) {
            out << "S " << snap->ts_exchange << ' ' << snap->ts_local << " B";
            for (const Level& level : snap->bids) {
                out << ' ' << level.price_ticks << ' ' << level.quantity_lots;
            }
            out << " A";
            for (const Level& level : snap->asks) {
                out << ' ' << level.price_ticks << ' ' << level.quantity_lots;
            }
            out << '\n';
        } else {
            const auto& trade = std::get<TradeEvent>(event);
            out << "T " << trade.ts_exchange << ' ' << trade.ts_local << ' ' << trade.trade_id << ' '
                << trade.side << ' ' << trade.price_ticks << ' ' << trade.quantity_lots << '\n';
        }
    }
    return out.str();
}

}  // namespace mmsim

#include <chrono>
#include <iostream>
#include <string>
#include <variant>

#include "mmsim/book_view.hpp"
#include "mmsim/mmr.hpp"
#include "mmsim/strategy.hpp"

// Times only the quoting decision on recorded snapshots, not file I/O.
int main(int argc, char** argv) {
    if (argc != 2) {
        std::cerr << "usage: " << argv[0] << " <file.mmr>\n";
        return 2;
    }
    std::string error;
    const mmsim::MmrFile file = mmsim::load_mmr(argv[1], error);
    if (!error.empty()) {
        std::cerr << error << '\n';
        return 1;
    }

    mmsim::PublicBook book;
    mmsim::Account account;
    mmsim::InventoryConfig config;
    std::size_t snapshots = 0;
    std::int64_t checksum = 0;

    const auto t0 = std::chrono::steady_clock::now();
    for (const mmsim::Event& event : file.events) {
        if (const auto* snap = std::get_if<mmsim::SnapshotEvent>(&event)) {
            book.apply_snapshot(*snap);
            const mmsim::QuoteIntent intent = mmsim::inventory_quotes(book, account, config);
            checksum += intent.bid_ticks + intent.ask_ticks + intent.quantity_lots;
            ++snapshots;
        }
    }
    const auto t1 = std::chrono::steady_clock::now();
    const auto ns = std::chrono::duration_cast<std::chrono::nanoseconds>(t1 - t0).count();
    const double per = snapshots == 0 ? 0.0 : static_cast<double>(ns) / static_cast<double>(snapshots);
    const double per_sec =
        ns == 0 ? 0.0 : static_cast<double>(snapshots) * 1e9 / static_cast<double>(ns);
    std::cout << "snapshots=" << snapshots << " quote_loop_ns=" << ns
              << " ns_per_snapshot=" << per << " snapshots_per_sec=" << per_sec
              << " checksum=" << checksum << '\n';
    return 0;
}

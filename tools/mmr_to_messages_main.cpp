#include <iostream>
#include <string>

#include "mmsim/convert.hpp"
#include "mmsim/mmr.hpp"
#include "orderbook/message.hpp"

namespace {

void write_messages(const std::vector<orderbook::Message>& messages) {
    for (const orderbook::Message& msg : messages) {
        switch (msg.type) {
            case orderbook::MessageType::Add:
                std::cout << "A " << msg.id.value << ' '
                          << (msg.side == orderbook::Side::Buy ? 'B' : 'S') << ' '
                          << msg.price.ticks << ' ' << msg.quantity.value << '\n';
                break;
            case orderbook::MessageType::Cancel:
                std::cout << "C " << msg.id.value << '\n';
                break;
            case orderbook::MessageType::Modify:
                std::cout << "M " << msg.id.value << ' ' << msg.price.ticks << ' '
                          << msg.quantity.value << '\n';
                break;
            case orderbook::MessageType::Market:
                std::cout << "K " << msg.id.value << ' '
                          << (msg.side == orderbook::Side::Buy ? 'B' : 'S') << ' '
                          << msg.quantity.value << '\n';
                break;
        }
    }
}

}  // namespace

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

    mmsim::SyntheticBookConverter converter;
    write_messages(converter.convert_all(file.events));
    return 0;
}

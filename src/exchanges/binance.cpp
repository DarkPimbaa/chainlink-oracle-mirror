#include "binance.hpp"

namespace chainlink_mirror {

void BinanceClient::parse_message(const std::string& msg) {
    try {
        auto json = nlohmann::json::parse(msg);

        if (json.contains("p")) {
            double price = std::stod(json["p"].get<std::string>());
            emit_price(price);
        }
    } catch (const std::exception& e) {
        LOG_DEBUG("Binance: Parse error: ", e.what());
    }
}

}

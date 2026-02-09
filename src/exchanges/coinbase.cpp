#include "coinbase.hpp"

namespace chainlink_mirror {

void CoinbaseClient::parse_message(const std::string& msg) {
    try {
        auto json = nlohmann::json::parse(msg);

        if (json.contains("type") && json["type"] == "ticker" && json.contains("price")) {
            double price = std::stod(json["price"].get<std::string>());
            emit_price(price);
        }
    } catch (const std::exception& e) {
        LOG_DEBUG("Coinbase: Parse error: ", e.what());
    }
}

}

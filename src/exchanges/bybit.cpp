#include "bybit.hpp"

namespace chainlink_mirror {

void BybitClient::parse_message(const std::string& msg) {
    try {
        auto json = nlohmann::json::parse(msg);

        if (json.contains("topic") && json["topic"] == "tickers.BTCUSDT" && json.contains("data")) {
            auto& data = json["data"];
            if (data.contains("lastPrice")) {
                double price = std::stod(data["lastPrice"].get<std::string>());
                emit_price(price);
            }
        }
    } catch (const std::exception& e) {
        LOG_DEBUG("Bybit: Parse error: ", e.what());
    }
}

}

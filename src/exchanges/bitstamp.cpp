#include "bitstamp.hpp"

namespace chainlink_mirror {

void BitstampClient::parse_message(const std::string& msg) {
    try {
        auto json = nlohmann::json::parse(msg);

        if (json.contains("event") && json["event"] == "trade" && json.contains("data")) {
            auto& data = json["data"];
            if (data.contains("price")) {
                double price = data["price"].get<double>();
                emit_price(price);
            }
        }
    } catch (const std::exception& e) {
        LOG_DEBUG("Bitstamp: Parse error: ", e.what());
    }
}

}

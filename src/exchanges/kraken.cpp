#include "kraken.hpp"

namespace chainlink_mirror {

void KrakenClient::parse_message(const std::string& msg) {
    try {
        auto json = nlohmann::json::parse(msg);

        if (json.contains("channel") && json["channel"] == "ticker" && json.contains("data")) {
            auto& data = json["data"];
            if (data.is_array() && !data.empty()) {
                auto& ticker = data[0];
                if (ticker.contains("last")) {
                    double price = ticker["last"].get<double>();
                    emit_price(price);
                }
            }
        }
    } catch (const std::exception& e) {
        LOG_DEBUG("Kraken: Parse error: ", e.what());
    }
}

}

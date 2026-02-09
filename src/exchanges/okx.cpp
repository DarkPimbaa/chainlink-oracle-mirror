#include "okx.hpp"

namespace chainlink_mirror {

void OkxClient::parse_message(const std::string& msg) {
    try {
        auto json = nlohmann::json::parse(msg);

        if (json.contains("data") && json["data"].is_array() && !json["data"].empty()) {
            auto& trade = json["data"][0];
            if (trade.contains("px")) {
                double price = std::stod(trade["px"].get<std::string>());
                emit_price(price);
            }
        }
    } catch (const std::exception& e) {
        LOG_DEBUG("OKX: Parse error: ", e.what());
    }
}

}

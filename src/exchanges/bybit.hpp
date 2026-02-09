#pragma once

#include "exchange_base.hpp"

namespace chainlink_mirror {

class BybitClient : public ExchangeBase<BybitClient> {
public:
    BybitClient(net::io_context& ioc, ssl::context& ctx)
        : ExchangeBase<BybitClient>(
            ioc, ctx,
            ExchangeId::BYBIT,
            config::bybit::HOST,
            config::bybit::PORT,
            config::bybit::PATH)
    {}

    std::string subscribe_message() {
        return R"({"op":"subscribe","args":["tickers.BTCUSDT"]})";
    }

    void parse_message(const std::string& msg);
};

}

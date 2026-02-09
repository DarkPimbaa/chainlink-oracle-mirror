#pragma once

#include "exchange_base.hpp"

namespace chainlink_mirror {

class BinanceClient : public ExchangeBase<BinanceClient> {
public:
    BinanceClient(net::io_context& ioc, ssl::context& ctx)
        : ExchangeBase<BinanceClient>(
            ioc, ctx,
            ExchangeId::BINANCE,
            config::binance::HOST,
            config::binance::PORT,
            config::binance::PATH)
    {}

    std::string subscribe_message() {
        return "";
    }

    void parse_message(const std::string& msg);
};

}

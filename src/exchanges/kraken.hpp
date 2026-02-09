#pragma once

#include "exchange_base.hpp"

namespace chainlink_mirror {

class KrakenClient : public ExchangeBase<KrakenClient> {
public:
    KrakenClient(net::io_context& ioc, ssl::context& ctx)
        : ExchangeBase<KrakenClient>(
            ioc, ctx,
            ExchangeId::KRAKEN,
            config::kraken::HOST,
            config::kraken::PORT,
            config::kraken::PATH)
    {}

    std::string subscribe_message() {
        return R"({"method":"subscribe","params":{"channel":"ticker","symbol":["BTC/USD"]}})";
    }

    void parse_message(const std::string& msg);
};

}

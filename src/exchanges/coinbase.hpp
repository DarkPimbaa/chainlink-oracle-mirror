#pragma once

#include "exchange_base.hpp"

namespace chainlink_mirror {

class CoinbaseClient : public ExchangeBase<CoinbaseClient> {
public:
    CoinbaseClient(net::io_context& ioc, ssl::context& ctx)
        : ExchangeBase<CoinbaseClient>(
            ioc, ctx,
            ExchangeId::COINBASE,
            config::coinbase::HOST,
            config::coinbase::PORT,
            config::coinbase::PATH)
    {}

    std::string subscribe_message() {
        return R"({"type":"subscribe","product_ids":["BTC-USD"],"channel":"ticker"})";
    }

    void parse_message(const std::string& msg);
};

}

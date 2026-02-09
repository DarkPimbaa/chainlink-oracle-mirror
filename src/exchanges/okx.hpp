#pragma once

#include "exchange_base.hpp"

namespace chainlink_mirror {

class OkxClient : public ExchangeBase<OkxClient> {
public:
    OkxClient(net::io_context& ioc, ssl::context& ctx)
        : ExchangeBase<OkxClient>(
            ioc, ctx,
            ExchangeId::OKX,
            config::okx::HOST,
            config::okx::PORT,
            config::okx::PATH)
    {}

    std::string subscribe_message() {
        return R"({"op":"subscribe","args":[{"channel":"trades","instId":"BTC-USDT"}]})";
    }

    void parse_message(const std::string& msg);
};

}

#pragma once

#include "exchange_base.hpp"

namespace chainlink_mirror {

class BitstampClient : public ExchangeBase<BitstampClient> {
public:
    BitstampClient(net::io_context& ioc, ssl::context& ctx)
        : ExchangeBase<BitstampClient>(
            ioc, ctx,
            ExchangeId::BITSTAMP,
            config::bitstamp::HOST,
            config::bitstamp::PORT,
            config::bitstamp::PATH)
    {}

    std::string subscribe_message() {
        return R"({"event":"bts:subscribe","data":{"channel":"live_trades_btcusd"}})";
    }

    void parse_message(const std::string& msg);
};

}

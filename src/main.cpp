#include <iostream>
#include <memory>
#include <csignal>
#include <string>
#include <cstring>

#include <boost/asio/io_context.hpp>
#include <boost/asio/signal_set.hpp>
#include <boost/asio/ssl/context.hpp>

#include "core/types.hpp"
#include "core/config.hpp"
#include "core/logger.hpp"
#include "exchanges/binance.hpp"
#include "exchanges/coinbase.hpp"
#include "exchanges/kraken.hpp"
#include "exchanges/okx.hpp"
#include "exchanges/bybit.hpp"
#include "exchanges/bitstamp.hpp"
#include "polymarket/client.hpp"
#include "price/aggregator.hpp"
#include "price/comparator.hpp"

namespace chainlink_mirror {

class ChainlinkMirror {
public:
    ChainlinkMirror()
        : ssl_ctx_(boost::asio::ssl::context::tlsv12_client)
    {
        ssl_ctx_.set_default_verify_paths();
        ssl_ctx_.set_verify_mode(boost::asio::ssl::verify_none);

        aggregator_.set_callback([this](double price) {
            comparator_.set_mirror_price(price);
        });

        binance_ = std::make_shared<BinanceClient>(ioc_, ssl_ctx_);
        coinbase_ = std::make_shared<CoinbaseClient>(ioc_, ssl_ctx_);
        kraken_ = std::make_shared<KrakenClient>(ioc_, ssl_ctx_);
        okx_ = std::make_shared<OkxClient>(ioc_, ssl_ctx_);
        bybit_ = std::make_shared<BybitClient>(ioc_, ssl_ctx_);
        bitstamp_ = std::make_shared<BitstampClient>(ioc_, ssl_ctx_);
        polymarket_ = std::make_shared<PolymarketClient>(ioc_, ssl_ctx_);

        auto price_handler = [this](const PriceUpdate& update) {
            aggregator_.update(update.source, update.price);
        };

        binance_->set_callback(price_handler);
        coinbase_->set_callback(price_handler);
        kraken_->set_callback(price_handler);
        okx_->set_callback(price_handler);
        bybit_->set_callback(price_handler);
        bitstamp_->set_callback(price_handler);

        polymarket_->set_callback([this](const ChainlinkPrice& cp) {
            comparator_.set_chainlink_price(cp.price);
        });
    }

    void run() {
        LOG_INFO("ChainlinkMirror starting...");
        LOG_INFO("Connecting to 6 exchanges + Polymarket");

        binance_->start();
        coinbase_->start();
        kraken_->start();
        okx_->start();
        bybit_->start();
        bitstamp_->start();
        polymarket_->start();

        boost::asio::signal_set signals(ioc_, SIGINT, SIGTERM);
        signals.async_wait([this](boost::system::error_code, int sig) {
            LOG_INFO("Received signal ", sig, ", shutting down...");
            stop();
        });

        LOG_INFO("Event loop starting");
        ioc_.run();

        print_stats();
        LOG_INFO("ChainlinkMirror stopped");
    }

    void stop() {
        binance_->stop();
        coinbase_->stop();
        kraken_->stop();
        okx_->stop();
        bybit_->stop();
        bitstamp_->stop();
        polymarket_->stop();
        ioc_.stop();
    }

private:
    void print_stats() {
        auto stats = comparator_.get_stats();
        LOG_INFO("=== Final Statistics ===");
        LOG_INFO("Samples: ", stats.sample_count);
        LOG_INFO("Average Similarity: ", stats.avg_similarity, "%");
        LOG_INFO("Hit Rate (>=99%): ", stats.hit_rate, "%");
        LOG_INFO("Average Lead Time: ", stats.avg_lead_time_ms, "ms");
    }

    boost::asio::io_context ioc_;
    boost::asio::ssl::context ssl_ctx_;

    PriceAggregator aggregator_;
    Comparator comparator_;

    std::shared_ptr<BinanceClient> binance_;
    std::shared_ptr<CoinbaseClient> coinbase_;
    std::shared_ptr<KrakenClient> kraken_;
    std::shared_ptr<OkxClient> okx_;
    std::shared_ptr<BybitClient> bybit_;
    std::shared_ptr<BitstampClient> bitstamp_;
    std::shared_ptr<PolymarketClient> polymarket_;
};

}

int main(int argc, char* argv[]) {
    try {
        if (argc > 1 && std::string(argv[1]) == "-d") {
            chainlink_mirror::Logger::instance().set_level(chainlink_mirror::LogLevel::DEBUG);
        }
        chainlink_mirror::ChainlinkMirror mirror;
        mirror.run();
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Fatal error: " << e.what() << std::endl;
        return 1;
    }
}

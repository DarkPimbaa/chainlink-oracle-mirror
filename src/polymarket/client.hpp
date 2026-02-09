#pragma once

#include <boost/beast/core.hpp>
#include <boost/beast/ssl.hpp>
#include <boost/beast/websocket.hpp>
#include <boost/beast/websocket/ssl.hpp>
#include <boost/asio/strand.hpp>
#include <boost/asio/steady_timer.hpp>
#include <functional>
#include <memory>
#include <string>

#include "core/types.hpp"
#include "core/config.hpp"
#include "core/logger.hpp"
#include "json.hpp"

namespace chainlink_mirror {

namespace beast = boost::beast;
namespace http = beast::http;
namespace websocket = beast::websocket;
namespace net = boost::asio;
namespace ssl = boost::asio::ssl;
using tcp = boost::asio::ip::tcp;

using ChainlinkCallback = std::function<void(const ChainlinkPrice&)>;

class PolymarketClient : public std::enable_shared_from_this<PolymarketClient> {
public:
    PolymarketClient(net::io_context& ioc, ssl::context& ctx)
        : ioc_(ioc)
        , ssl_ctx_(ctx)
        , resolver_(net::make_strand(ioc))
        , ping_timer_(net::make_strand(ioc))
        , reconnect_timer_(net::make_strand(ioc))
        , reconnect_delay_ms_(config::RECONNECT_INITIAL_MS)
        , connected_(false)
    {
        create_websocket();
    }

    void set_callback(ChainlinkCallback cb) {
        callback_ = std::move(cb);
    }

    void start() {
        do_resolve();
    }

    void stop() {
        connected_ = false;
        ping_timer_.cancel();
        reconnect_timer_.cancel();
        if (ws_ && ws_->is_open()) {
            beast::error_code ec;
            ws_->close(websocket::close_code::normal, ec);
        }
    }

    bool is_connected() const { return connected_; }

private:
    using WsStream = websocket::stream<beast::ssl_stream<beast::tcp_stream>>;

    void create_websocket() {
        ws_ = std::make_unique<WsStream>(net::make_strand(ioc_), ssl_ctx_);
    }

    void do_resolve() {
        LOG_DEBUG("Polymarket: Resolving ", config::polymarket::HOST);
        resolver_.async_resolve(
            config::polymarket::HOST, config::polymarket::PORT,
            beast::bind_front_handler(&PolymarketClient::on_resolve, shared_from_this()));
    }

    void on_resolve(beast::error_code ec, tcp::resolver::results_type results) {
        if (ec) {
            LOG_ERROR("Polymarket: Resolve failed: ", ec.message());
            schedule_reconnect();
            return;
        }

        beast::get_lowest_layer(*ws_).expires_after(std::chrono::seconds(30));
        beast::get_lowest_layer(*ws_).async_connect(
            results,
            beast::bind_front_handler(&PolymarketClient::on_connect, shared_from_this()));
    }

    void on_connect(beast::error_code ec, tcp::resolver::results_type::endpoint_type) {
        if (ec) {
            LOG_ERROR("Polymarket: Connect failed: ", ec.message());
            schedule_reconnect();
            return;
        }

        beast::get_lowest_layer(*ws_).expires_after(std::chrono::seconds(30));

        if (!SSL_set_tlsext_host_name(ws_->next_layer().native_handle(),
                                      config::polymarket::HOST.c_str())) {
            ec = beast::error_code(static_cast<int>(::ERR_get_error()),
                                   net::error::get_ssl_category());
            LOG_ERROR("Polymarket: SSL SNI failed: ", ec.message());
            schedule_reconnect();
            return;
        }

        ws_->next_layer().async_handshake(
            ssl::stream_base::client,
            beast::bind_front_handler(&PolymarketClient::on_ssl_handshake, shared_from_this()));
    }

    void on_ssl_handshake(beast::error_code ec) {
        if (ec) {
            LOG_ERROR("Polymarket: SSL handshake failed: ", ec.message());
            schedule_reconnect();
            return;
        }

        beast::get_lowest_layer(*ws_).expires_never();

        ws_->set_option(websocket::stream_base::timeout::suggested(beast::role_type::client));
        ws_->set_option(websocket::stream_base::decorator([](websocket::request_type& req) {
            req.set(http::field::user_agent, "ChainlinkMirror/1.0");
        }));

        ws_->async_handshake(config::polymarket::HOST, config::polymarket::PATH,
            beast::bind_front_handler(&PolymarketClient::on_handshake, shared_from_this()));
    }

    void on_handshake(beast::error_code ec) {
        if (ec) {
            LOG_ERROR("Polymarket: WebSocket handshake failed: ", ec.message());
            schedule_reconnect();
            return;
        }

        connected_ = true;
        reconnect_delay_ms_ = config::RECONNECT_INITIAL_MS;
        LOG_INFO("Polymarket: Connected");

        std::string sub_msg = R"({"action":"subscribe","subscriptions":[{"topic":"crypto_prices_chainlink","type":"*","filters":""}]})";
        ws_->async_write(
            net::buffer(sub_msg),
            beast::bind_front_handler(&PolymarketClient::on_write, shared_from_this()));

        start_ping_timer();
    }

    void on_write(beast::error_code ec, std::size_t) {
        if (ec) {
            LOG_ERROR("Polymarket: Write failed: ", ec.message());
            handle_disconnect();
            return;
        }
        do_read();
    }

    void do_read() {
        ws_->async_read(
            buffer_,
            beast::bind_front_handler(&PolymarketClient::on_read, shared_from_this()));
    }

    void on_read(beast::error_code ec, std::size_t bytes_transferred) {
        if (ec) {
            if (ec != websocket::error::closed) {
                LOG_ERROR("Polymarket: Read failed: ", ec.message());
            }
            handle_disconnect();
            return;
        }

        std::string msg = beast::buffers_to_string(buffer_.data());
        buffer_.consume(bytes_transferred);

        parse_message(msg);

        do_read();
    }

    void parse_message(const std::string& msg) {
        try {
            auto json = nlohmann::json::parse(msg);

            if (json.contains("topic")) {
                std::string topic = json["topic"].get<std::string>();
                if (topic == "crypto_prices_chainlink" && json.contains("payload")) {
                    auto& payload = json["payload"];
                    if (payload.contains("symbol") && payload["symbol"] == "btc/usd" &&
                        payload.contains("value")) {
                        double price = payload["value"].get<double>();
                        if (callback_) {
                            callback_(ChainlinkPrice(price, "btc/usd"));
                        }
                    }
                }
            }
        } catch (const std::exception&) {
        }
    }

    void start_ping_timer() {
        ping_timer_.expires_after(std::chrono::seconds(config::PING_INTERVAL_SEC));
        ping_timer_.async_wait(
            beast::bind_front_handler(&PolymarketClient::on_ping_timer, shared_from_this()));
    }

    void on_ping_timer(beast::error_code ec) {
        if (ec || !connected_) return;

        ws_->async_ping({},
            beast::bind_front_handler(&PolymarketClient::on_ping, shared_from_this()));
    }

    void on_ping(beast::error_code ec) {
        if (ec) {
            LOG_WARN("Polymarket: Ping failed: ", ec.message());
            return;
        }
        start_ping_timer();
    }

    void handle_disconnect() {
        connected_ = false;
        ping_timer_.cancel();
        schedule_reconnect();
    }

    void schedule_reconnect() {
        LOG_INFO("Polymarket: Reconnecting in ", reconnect_delay_ms_, "ms");

        reconnect_timer_.expires_after(std::chrono::milliseconds(reconnect_delay_ms_));
        reconnect_timer_.async_wait(
            beast::bind_front_handler(&PolymarketClient::on_reconnect_timer, shared_from_this()));

        reconnect_delay_ms_ = std::min(
            static_cast<int>(reconnect_delay_ms_ * config::RECONNECT_MULTIPLIER),
            config::RECONNECT_MAX_MS);
    }

    void on_reconnect_timer(beast::error_code ec) {
        if (ec) return;

        ws_.reset();
        buffer_.consume(buffer_.size());
        create_websocket();

        do_resolve();
    }

    net::io_context& ioc_;
    ssl::context& ssl_ctx_;
    tcp::resolver resolver_;
    std::unique_ptr<WsStream> ws_;
    beast::flat_buffer buffer_;
    net::steady_timer ping_timer_;
    net::steady_timer reconnect_timer_;
    ChainlinkCallback callback_;
    int reconnect_delay_ms_;
    bool connected_;
};

}

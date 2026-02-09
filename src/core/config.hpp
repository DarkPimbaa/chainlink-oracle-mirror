#pragma once

#include <string>
#include <cstdint>

namespace chainlink_mirror {
namespace config {

constexpr double USDT_USD_SPREAD = 0.001;

constexpr int64_t STALE_PRICE_MS = 2000;

constexpr double OUTLIER_STD_DEVS = 3.0;

constexpr int PRICE_DECIMALS = 8;

constexpr int RECONNECT_INITIAL_MS = 1000;
constexpr int RECONNECT_MAX_MS = 60000;
constexpr double RECONNECT_MULTIPLIER = 2.0;

constexpr int PING_INTERVAL_SEC = 30;

namespace binance {
    inline const std::string HOST = "stream.binance.com";
    inline const std::string PORT = "9443";
    inline const std::string PATH = "/ws/btcusdt@trade";
}

namespace coinbase {
    inline const std::string HOST = "advanced-trade-ws.coinbase.com";
    inline const std::string PORT = "443";
    inline const std::string PATH = "/";
}

namespace kraken {
    inline const std::string HOST = "ws.kraken.com";
    inline const std::string PORT = "443";
    inline const std::string PATH = "/v2";
}

namespace okx {
    inline const std::string HOST = "ws.okx.com";
    inline const std::string PORT = "8443";
    inline const std::string PATH = "/ws/v5/public";
}

namespace bybit {
    inline const std::string HOST = "stream.bybit.com";
    inline const std::string PORT = "443";
    inline const std::string PATH = "/v5/public/spot";
}

namespace bitstamp {
    inline const std::string HOST = "ws.bitstamp.net";
    inline const std::string PORT = "443";
    inline const std::string PATH = "/";
}

namespace polymarket {
    inline const std::string HOST = "ws-live-data.polymarket.com";
    inline const std::string PORT = "443";
    inline const std::string PATH = "/";
}

}
}
